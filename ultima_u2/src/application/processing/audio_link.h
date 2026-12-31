#pragma once
#include <stdint.h>

// Single producer and single consumer per direction. The transport switches
// streams with the DSP task excluded. No USB calls, locks or allocation in DSP.
class AudioLink
{
public:
    struct Frame { int16_t left, right; };
    static_assert(sizeof(Frame) == 4);
    static constexpr unsigned nominal = 48;
    static constexpr unsigned maxPacket = nominal + 1;

    void setCapture(bool on) { capture.reset(); recording = on; }
    void setPlayback(bool on) {
        playback.reset();
        playing = on;
        primed = false;
        feedback = nominal << 16;
    }

    // DSP side, normalized output after preset gain, before master.
    void process(float &left, float &right)
    {
        if (recording) capture.push({pcm(left), pcm(right)});
        if (!playing) return;
        if (!primed && playback.size() < 3 * nominal) return;
        Frame f;
        primed = playback.pop(f);
        if (!primed) return;
        left = limit(left + f.left * (1.f / 32768.f));
        right = limit(right + f.right * (1.f / 32768.f));
    }

    // USB side. Vary IN packet length to track the codec clock. Keep
    // two ms in reserve and pad starvation with silence, never stale audio.
    unsigned transmit(Frame *out)
    {
        const unsigned queued = capture.size();
        const unsigned frames = queued > 3 * nominal + 16 ? nominal + 1 :
                                queued < 3 * nominal - 16 ? nominal - 1 : nominal;
        for (unsigned i = 0; i < frames; ++i)
            if (queued < 2 * nominal || !capture.pop(out[i])) out[i] = {};
        return frames;
    }

    void receive(const Frame *data, unsigned n)
    {
        if (!playing) return;
        for (unsigned i = 0; i < n; ++i) playback.push(data[i]);
        // Negative feedback (16.16 frames/ms), filtered over ~16 packets.
        // Bound to 47..49 frames to respect the FS endpoint size.
        int error = int(3 * nominal) - int(playback.size());
        if (error > 64) error = 64;
        if (error < -64) error = -64;
        feedback += ((int(nominal) << 16) + error * 1024 - feedback) / 16;
    }
    uint32_t rate() const { return feedback; }
private:
    struct Ring {
        Frame data[256];
        unsigned head = 0, tail = 0;
        void reset() { head = tail = 0; }
        unsigned size() const {
            return __atomic_load_n(&head, __ATOMIC_ACQUIRE) - __atomic_load_n(&tail, __ATOMIC_ACQUIRE);
        }
        void push(Frame f) {
            if (size() >= 256) return;
            data[head & 255] = f;
            __atomic_store_n(&head, head + 1, __ATOMIC_RELEASE);
        }
        bool pop(Frame &f) {
            if (!size()) return false;
            f = data[tail & 255];
            __atomic_store_n(&tail, tail + 1, __ATOMIC_RELEASE);
            return true;
        }
    } capture, playback;
    static float limit(float f) { return f < -1.f ? -1.f : f > 1.f ? 1.f : f; }
    static int16_t pcm(float f) { return int16_t(limit(f) * 32767.f); }
    int feedback = nominal << 16;
    bool recording = false, playing = false, primed = false;
};

extern AudioLink audioLink;
