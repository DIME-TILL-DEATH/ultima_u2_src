#include "fs_browser.h"
#include "diskio.h"
#include "flash/qspi/sst26.h"
#include "libqflash/medium.h"
#include "usb/device.h"
#include "usb/tinyusb_sdk.h"
#include <cassert>

extern "C" bool usb_storage_mode() { return true; }
extern "C" bool tud_msc_set_sense(uint8_t, uint8_t, uint8_t, uint8_t) { return true; }

int main()
{
    auto &fs = files();
    uint8_t sector[4096]{}, output[4096]{};
    assert(!fs.mount()); // no formatting on mount error
    assert(fs.beginExport());
    assert(!fs.mount());
    assert(fs.readImage("/system.ult", output, sizeof output) == FileSystem::Failed);
    assert(!fs.endExport());
    assert(f_mkfs("", FM_FAT | FM_SFD, 0, sector, sizeof sector) == FR_OK);
    assert(fs.mount());
    assert(fs.replaceImage("/01/test.wav", sector, sizeof sector));
    assert(fs.readImage("/01/test.wav", output, sizeof output) == 4096);
    assert(fs.readImage("/01/test.wav", output, 1) == FileSystem::TooLarge);
    assert(fs.readImage("/01/missing.wav", output, 1) == FileSystem::Absent);
    assert(f_mkdir("/Impulses/test") == FR_OK);
    assert(fs.beginExport());
    Usb::storageReset();
    assert(disk_read(0, output, 0, 1) == RES_NOTRDY);
    assert(!fs.replaceImage("/01/test.wav", sector, sizeof sector));
    assert(tud_msc_read10_cb(0, 0, 0, sector, 4096) == 4096);
    assert(tud_msc_write10_cb(0, 0, 0, sector, 4096) == 4096);
    assert(tud_msc_write10_cb(0, 0, 1, sector, 4096) < 0);
    assert(tud_msc_write10_cb(0, 0, 0, sector, 512) < 0);
    assert(tud_msc_read10_cb(0, Medium::sectors(), 0, sector, 4096) < 0);
    assert(tud_msc_start_stop_cb(0, 0, false, true));
    assert(!tud_msc_test_unit_ready_cb(0));
    assert(tud_msc_start_stop_cb(0, 0, true, true));
    writeFault = true;
    assert(tud_msc_write10_cb(0, 0, 0, sector, 4096) < 0);
    writeFault = false;
    assert(tud_msc_write10_cb(0, 0, 0, sector, 4096) == 4096);
    assert(fs.endExport());
    assert(tud_msc_read10_cb(0, 0, 0, sector, 4096) < 0);
    assert(fs.readImage("/01/test.wav", output, sizeof output) == 4096);
    std::string path;
    fs.curr_path(path);
    assert(path == "/Impulses");
    fs.next();
    fs.action();
    fs.curr_path(path);
    assert(path == "/Impulses/test");
    fs.action();
    fs.curr_path(path);
    assert(path == "/Impulses");
    for (int i=0; i<10; ++i) assert(fs.beginExport() && fs.endExport());
    puts("FatFS + mock SST26 + MSC OK");
}
