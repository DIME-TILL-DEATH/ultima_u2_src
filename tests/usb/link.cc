#include <initializer_list>
#include "processing/audio_link.h"
#include <cassert>
#include <cstdio>
#include <cmath>

int main()
{
    AudioLink link;
    AudioLink::Frame samples[49]{};
    float l = 0.25f, r = -0.5f;
    link.process(l, r);
    assert(l == .25f && r == -.5f);
    link.setPlayback(true);
    link.setCapture(true);
    for (auto &s : samples) s = {8192,-24576};
    for (int i = 0; i < 3; ++i) link.receive(samples, 48);
    for (int i=0; i<144; ++i) {
        l = .25f; r = -.5f;
        link.process(l, r);
        assert(l == .5f && r == -1.f);
    }
    assert(link.transmit(samples) == 48);
    for (int i=0; i<48; ++i) assert(samples[i].left == 8191 && samples[i].right == -16383);
    link.setPlayback(false);
    link.setCapture(false);
    link.transmit(samples);
    assert(!samples[0].left && !samples[0].right);
    for (double codec : {47.867, 48., 48.14}) {
        link.setPlayback(true);
        link.setCapture(true);
        double host = 0, clock = 0;
        int captured = 0, processed = 0;
        for (int ms=0; ms<20000; ++ms) {
            host += double(link.rate()) / 65536;
            unsigned n = unsigned(host);
            assert(n >= 47 && n <= 49);
            host -= n;
            for (auto &s : samples) s = {8192,0};
            link.receive(samples, n);
            clock += codec;
            while (clock >= 16) {
                for (int i=0; i<16; ++i) {
                    l = .25f; r = 0;
                    link.process(l, r);
                    if (ms > 10) assert(l == .5f && !r);
                }
                processed += 16;
                clock -= 16;
            }
            n = link.transmit(samples);
            if (ms > 10) for (unsigned i=0; i<n; ++i) assert(samples[i].left == 8191);
            captured += n;
        }
        assert(std::abs(captured - processed) < 180);
    }
    puts("Duplex audio, saturation, capture isolation, drift OK");
}
