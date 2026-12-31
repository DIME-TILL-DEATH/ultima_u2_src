#include "device.h"
#include "tinyusb_sdk.h"
#include "usb_layout.h"

#include "processing/audio_link.h"

namespace {
bool playbackOpen;
static_assert(AudioLink::maxPacket * sizeof(AudioLink::Frame) == CP_USB_AUDIO_PACKET);

void stream(unsigned itf, bool enabled)
{
    taskENTER_CRITICAL();
    if (itf == CP_USB_AUDIO_PLAYBACK) {
        playbackOpen = enabled;
        audioLink.setPlayback(enabled);
    } else if (itf == CP_USB_AUDIO_CAPTURE) audioLink.setCapture(enabled);
    taskEXIT_CRITICAL();
}
}

namespace Usb {
void audioReset()
{
    stream(CP_USB_AUDIO_CAPTURE, false);
    stream(CP_USB_AUDIO_PLAYBACK, false);
}

void audioService()
{
    if (playbackOpen && tud_ready()) tud_audio_fb_set(audioLink.rate());
}
}

extern "C" bool tud_audio_get_req_entity_cb(uint8_t rhport, tusb_control_request_t const* req)
{
    const unsigned entity = req->wIndex >> 8;
    const unsigned itf = req->wIndex & 255;
    const unsigned control = req->wValue >> 8;
    if (entity != CP_USB_CLOCK_ID || itf != CP_USB_AUDIO_CONTROL || (req->wValue & 255))
        return false;

    if (control == AUDIO_CS_CTRL_SAM_FREQ) {
        if (req->bRequest == AUDIO_CS_REQ_CUR) {
            uint32_t rate = CP_USB_RATE;
            return tud_audio_buffer_and_schedule_control_xfer(rhport, req, &rate, sizeof rate);
        }
        if (req->bRequest == AUDIO_CS_REQ_RANGE) {
            // UAC2 RANGE: one little-endian subrange, MIN=MAX, RES=0.
            uint8_t range[] = {1, 0, 0x80, 0xbb, 0, 0, 0x80, 0xbb, 0, 0, 0, 0, 0, 0};
            return tud_audio_buffer_and_schedule_control_xfer(rhport, req, range, sizeof range);
        }
    }

    if (control == AUDIO_CS_CTRL_CLK_VALID && req->bRequest == AUDIO_CS_REQ_CUR) {
        uint8_t valid = 1;
        return tud_audio_buffer_and_schedule_control_xfer(rhport, req, &valid, sizeof valid);
    }

    return false;
}

extern "C" bool tud_audio_set_itf_cb(uint8_t, tusb_control_request_t const* req)
{
    stream(req->wIndex & 255, (req->wValue & 255) != 0);
    return true;
}

extern "C" bool tud_audio_set_itf_close_EP_cb(uint8_t, tusb_control_request_t const* req)
{
    stream(req->wIndex & 255, false);
    return true;
}

extern "C" void tud_audio_feedback_params_cb(uint8_t, uint8_t, audio_feedback_params_t* p)
{
    p->method = AUDIO_FEEDBACK_METHOD_DISABLED;
    p->sample_freq = CP_USB_RATE;
}

extern "C" bool tud_audio_tx_done_pre_load_cb(uint8_t, uint8_t, uint8_t, uint8_t alt)
{
    if (!alt) return true;
    AudioLink::Frame packet[AudioLink::maxPacket];
    const unsigned bytes = audioLink.transmit(packet) * sizeof(*packet);
    return tud_audio_write(packet, bytes) == bytes;
}

extern "C" bool tud_audio_rx_done_post_read_cb(uint8_t, uint16_t, uint8_t, uint8_t, uint8_t)
{
    AudioLink::Frame packet[AudioLink::maxPacket];
    while (tud_audio_available()) {
        const unsigned bytes = tud_audio_read(packet, sizeof packet);
        if (!bytes) break;
        if (!(bytes % sizeof(*packet))) audioLink.receive(packet, bytes / sizeof(*packet));
    }
    return true;
}
