#!/usr/bin/env python3
"""Regenerate the deterministic FP64 oracle, or compile/test the vendored C path.

No third-party Python packages. Requires a native C compiler for --host-test.
This checks the synthetic model, not the ARM asm or trained model quality.
"""
import argparse
import ctypes
import math
import os
from pathlib import Path
import re
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
N = 48000
BLOCK = 16
DILATIONS = [1, 3, 7, 17, 41, 101, 239] * 2 + [1, 13] + [1, 3, 7, 17, 41, 101, 239]
INDICES = [0, 1, 15, 16, 31, 32, 63, 127, 255, 511, 1023, 2047, 4095, 6346, 6347, 8191, 12000, 24000, 47999]
WEIGHTS = [(((i * 37 + 13) % 127) - 63) / 512.0 for i in range(1870)] + [0.5]
TOL = 5e-5


def sample(i):
    return (((i * 29 + 17) % 257) - 128) / 256.0


def reference():
    """Scalar Core-order model, exact-length causal rings, Python float64."""
    layers = []
    o = 3
    for l, d in enumerate(DILATIONS):
        k = 15 if l in (14, 15) else 6
        length = (k - 1) * d + 1
        layers.append((k, d, o, length, [[0.0] * 3 for _ in range(length)]))
        o += 9 * k + 18
    assert o == 1821
    positions = [0] * 23
    head = [[0.0] * 3 for _ in range(16)]
    hp = 0

    def frame(u):
        nonlocal hp
        w = WEIGHTS
        x = [w[j] * u for j in range(3)]
        hs = [0.0, 0.0, 0.0]
        for l, (k, d, o, length, ring) in enumerate(layers):
            p = positions[l]
            ring[p] = x[:]
            a = [0.0] * 3
            for i in range(3):
                s = w[o + 9*k + i] + w[o + 9*k + 3 + i] * u
                for j in range(3):
                    for t in range(k):
                        s += w[o + (3*i+j)*k+t] * ring[(p-(k-1-t)*d) % length][j]
                a[i] = s if s >= 0 else s * 0.01
                hs[i] += a[i]
            if l != 22:
                y = []
                for i in range(3):
                    r = w[o + 9*k + 15 + i]
                    for j in range(3):
                        r += w[o + 9*k + 6 + 3*i+j] * a[j]
                    y.append(x[i] + r)
                x = y
            positions[l] = (p+1) % length
        head[hp] = hs
        y = w[1869]
        for j in range(3):
            for t in range(16):
                y += w[1821+j*16+t] * head[(hp+1+t) % 16][j]
        hp = (hp+1) % 16
        return y * w[1870]

    for _ in range(6347):
        frame(0.0)
    return [frame(sample(i)) for i in range(N)]


def golden_header(expected):
    rows = "\n".join(f"    {{{i}u, {expected[i]:.10e}f}}," for i in INDICES)
    return ("/* Independent Core-order scalar float64 oracle, generated for the synthetic fixture.\n"
            " * Chronological causal taps, 6347 silent frames before input. Not trained weights. */\n"
            "static const struct { uint32_t index; float value; } golden[] = {\n"
            + rows + "\n};\n")


def check_header(expected):
    rows = re.findall(r"\{(\d+)u,\s*([-+\d.eE]+)f\}", (HERE / "nam_bench_golden.h").read_text())
    assert [int(i) for i, _ in rows] == INDICES
    for i, v in rows:
        assert abs(float(v) - expected[int(i)]) < 1e-10
    print("Golden header: PASS")


def host_test(expected, cc):
    # C wrapper owns correctly aligned engine storage; ctypes only passes arrays.
    shim = r"""
#include "nam_a2lite.h"
static nam_a2lite_weights_t weights;
static nam_a2lite_state_t state;
static nam_a2lite_t engine;
int setup(const float *w) {
    if (nam_a2lite_load_weights(&weights,w,1871)) return -1;
    nam_a2lite_init(&engine,&weights,&state);
    nam_a2lite_prewarm(&engine);
    return 0;
}
void run(const float *in,float *out) {
    const float *ip[]={in}; float *op[]={out};
    nam_a2lite_process(&engine,ip,op,16);
}
"""
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "shim.c").write_text(shim)
        lib = tmp / "nam_test.so"
        subprocess.run([cc, "-std=c99", "-O2", "-fPIC", "-shared",
                        "-DNAM_M7_ASM=0", "-I", str(HERE),
                        str(HERE / "nam_a2lite.c"), str(tmp / "shim.c"),
                        "-lm", "-o", str(lib)], check=True)
        dll = ctypes.CDLL(str(lib))
        fp = ctypes.POINTER(ctypes.c_float)
        dll.setup.argtypes = [fp]
        dll.setup.restype = ctypes.c_int
        dll.run.argtypes = [fp, fp]
        dll.run.restype = None
        w = (ctypes.c_float * len(WEIGHTS))(*WEIGHTS)
        assert dll.setup(w) == 0
        err2 = ref2 = maxerr = 0.0
        for offset in range(0, N, BLOCK):
            inp = (ctypes.c_float * BLOCK)(*(sample(offset+i) for i in range(BLOCK)))
            out = (ctypes.c_float * BLOCK)()
            dll.run(inp, out)
            for i, value in enumerate(out):
                assert math.isfinite(value)
                ref = expected[offset+i]
                e = value-ref
                maxerr = max(maxerr, abs(e))
                err2 += e*e
                ref2 += ref*ref
        print(f"Host C: max abs error={maxerr:.9g}, ESR={err2/ref2:.9g}")
        if maxerr > TOL:
            raise SystemExit("Host C: FAIL")
        print("Host C: PASS")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--regenerate", action="store_true")
    parser.add_argument("--host-test", action="store_true")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    args = parser.parse_args()
    expected = reference()
    if args.regenerate:
        (HERE / "nam_bench_golden.h").write_text(golden_header(expected))
    check_header(expected)
    if args.host_test:
        host_test(expected, args.cc)


if __name__ == "__main__":
    main()
