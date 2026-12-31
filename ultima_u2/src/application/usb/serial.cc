#include "device.h"
#include "tinyusb_sdk.h"

// Read-only diagnostic terminal. Leave space for the whole reply before
// consuming the next command. A slow host must not block the USB task.
namespace {
char line[32];
unsigned used;
bool overflow;
}

void Usb::serialReset()
{
    used = 0;
    overflow = false;
}

void Usb::serialService()
{
    if (!tud_cdc_connected()) return serialReset();
    for (unsigned budget = 64; budget && tud_cdc_write_available() >= 64; --budget) {
        char c;
        if (!tud_cdc_read(&c, 1)) break;
        if (c != '\r' && c != '\n') {
            if (used < sizeof line - 1 && c >= ' ' && c <= '~') line[used++] = c;
            else overflow = true;
            continue;
        }
        if (!used && !overflow) continue;
        line[used] = 0;
        const char *reply = "ERR try help\r\n";
        if (!overflow && !strcmp(line, "version")) reply = "AMT Ultima U2 " FIRMWARE_VER "\r\n";
        if (!overflow && !strcmp(line, "help")) reply = "help version\r\n";
        tud_cdc_write(reply, strlen(reply));
        tud_cdc_write_flush();
        serialReset();
    }
}
