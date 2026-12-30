#!/usr/bin/env python3
"""Extract the three verified private Lite weight arrays, without oracle data."""
import argparse
import math
from pathlib import Path
import re
import struct
import zlib

MODELS = (("clean", 0x6bd479a6), ("crunch", 0x50543eb1), ("highgain", 0x62a397d1))


def make_header(directory):
    lines = ["/* Private weights from the verified NAM regression fixtures. Do not commit. */",
             "#ifndef U2_NAM_LISTEN_WEIGHTS_H", "#define U2_NAM_LISTEN_WEIGHTS_H"]
    for tag, expected in MODELS:
        text = (directory / (tag + ".h")).read_text()
        match = re.search(r"static const float nam_real_weights\[1871\]\s*=\s*\{(.*?)\};", text, re.S)
        if match is None:
            raise ValueError(f"{tag}: missing weight array")
        tokens = [s.strip() for s in match[1].split(",") if s.strip()]
        if len(tokens) != 1871:
            raise ValueError(f"{tag}: unexpected weight count")
        vals = [float.fromhex(t[:-1]) if "0x" in t.lower() else float(t[:-1]) for t in tokens]
        if not all(math.isfinite(v) for v in vals):
            raise ValueError(f"{tag}: nonfinite weight")
        packed = struct.pack("<1871f", *vals)
        crc = zlib.crc32(packed)
        if crc != expected:
            raise ValueError(f"{tag}: unexpected CRC {crc:08x}, expected {expected:08x}")
        vals = struct.unpack("<1871f", packed)
        literals = []
        for v in vals:
            token = format(v, ".9g")
            if "." not in token and "e" not in token:
                token += ".0"
            if struct.pack("<f", float(token)) != struct.pack("<f", v):
                raise ValueError("FP32 literal roundtrip failed")
            literals.append(token + "f")
        lines += [f"static const float nam_listen_{tag}[1871] = {{"]
        for i in range(0, len(literals), 8):
            lines.append("    " + ", ".join(literals[i:i+8]) + ",")
        lines += ["};", f"#define NAM_LISTEN_{tag.upper()}_CRC 0x{crc:08x}u"]
    lines += ["#endif", ""]
    return "\n".join(lines)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--fixtures", type=Path, default=Path(__file__).resolve().parent / "real_fixtures")
    args = p.parse_args()
    output = args.fixtures / "listen_weights.h"
    output.write_text(make_header(args.fixtures))
    print(output)


if __name__ == "__main__":
    main()
