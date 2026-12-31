#include "usb/tinyusb_sdk.h"
#include "usb/device.h"
#include "processing/audio_link.h"
#include <cassert>
#include <string>

AudioLink audioLink;
static std::string input, output;
static bool connected = true;
static uint32_t room = 256, feedback;
static AudioLink::Frame capture[49], playback[49];
static uint16_t incoming, outgoing;

extern "C" {
bool tud_cdc_n_connected(uint8_t) { return connected; }
uint32_t tud_cdc_n_write_available(uint8_t) { return room; }
uint32_t tud_cdc_n_read(uint8_t, void *data, uint32_t n) {
    if (input.empty()) return 0;
    assert(n == 1);
    *static_cast<char*>(data) = input[0];
    input.erase(0, 1);
    return 1;
}
uint32_t tud_cdc_n_write(uint8_t, const void *data, uint32_t n) {
    output.append(static_cast<const char*>(data), n);
    return n;
}
uint32_t tud_cdc_n_write_flush(uint8_t) { return 0; }
bool tud_mounted() { return true; }
bool tud_suspended() { return false; }
bool tud_audio_n_fb_set(uint8_t, uint32_t f) { feedback = f; return true; }
uint16_t tud_audio_n_available(uint8_t) { return incoming; }
uint16_t tud_audio_n_read(uint8_t, void *p, uint16_t n) {
    assert(n >= incoming);
    auto bytes = incoming;
    memcpy(p, playback, bytes);
    incoming = 0;
    return bytes;
}
uint16_t tud_audio_n_write(uint8_t, const void *p, uint16_t n) {
    assert(n <= sizeof capture);
    memcpy(capture, p, n);
    return outgoing = n;
}
bool tud_audio_buffer_and_schedule_control_xfer(uint8_t, tusb_control_request_t const*, void *p, uint16_t n) {
    return n == 4 && *static_cast<uint32_t*>(p) == 48000;
}
}

int main()
{
    input = "help\r\nvers";
    Usb::serialService();
    assert(output == "help version\r\n");
    room = 0;
    input = "ion\n";
    Usb::serialService();
    assert(!input.empty());
    room = 256;
    Usb::serialService();
    assert(output == "help version\r\nAMT Ultima U2 test\r\n");
    input = std::string(45, 'x') + "\n";
    Usb::serialService();
    assert(output.find("ERR") != std::string::npos);

    tusb_control_request_t req{};
    req.wIndex = CP_USB_CLOCK_ID << 8;
    req.wValue = AUDIO_CS_CTRL_SAM_FREQ << 8;
    req.bRequest = AUDIO_CS_REQ_CUR;
    assert(tud_audio_get_req_entity_cb(0, &req));
    req.wValue = 1;
    req.wIndex = CP_USB_AUDIO_PLAYBACK;
    assert(tud_audio_set_itf_cb(0, &req));
    req.wIndex = CP_USB_AUDIO_CAPTURE;
    assert(tud_audio_set_itf_cb(0, &req));
    for (auto &s : playback) s = {8192,-8192};
    for (int i=0; i<3; ++i) {
        incoming = 192;
        assert(tud_audio_rx_done_post_read_cb(0, incoming, 0, CP_USB_PLAYBACK_OUT, 1));
    }
    Usb::audioService();
    assert(feedback >= (47u << 16) && feedback <= (49u << 16));
    for (int i=0; i<144; ++i) {
        float l = 0.25f, r = -0.5f;
        audioLink.process(l, r);
        assert(l == .5f && r == -.75f);
    }
    assert(tud_audio_tx_done_pre_load_cb(0,0,CP_USB_CAPTURE_IN,1));
    assert(outgoing == 192 && capture[0].left == 8191 && capture[0].right == -16383);
    assert(tud_audio_set_itf_close_EP_cb(0, &req));
    Usb::audioReset();
    puts("CDC and UAC2 callbacks OK");
}
