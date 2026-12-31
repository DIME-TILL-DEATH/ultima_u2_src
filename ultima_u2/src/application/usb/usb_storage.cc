#include "device.h"
#include "tinyusb_sdk.h"
#include "libqflash/medium.h"

namespace {
static_assert(CFG_TUD_MSC_EP_BUFSIZE == Medium::sectorSize);
bool ejected;
bool ready(uint8_t lun)
{
    return !lun && usb_storage_mode() && Medium::exported() && !ejected;
}

int32_t transfer(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *data, uint32_t size, bool write)
{
    if (!tud_msc_test_unit_ready_cb(lun)) return -1;
    if (offset || size != Medium::sectorSize || lba >= Medium::sectors()) {
        tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x21, 0);
        return -1;
    }
    if (write ? Medium::writeHost(lba, data) : Medium::readHost(lba, data)) return size;
    tud_msc_set_sense(lun, SCSI_SENSE_MEDIUM_ERROR, write ? 0x0c : 0x11, 0);
    return -1;
}
}
namespace Usb {
void storageReset() { ejected = false; }
}

extern "C" void tud_msc_inquiry_cb(uint8_t, uint8_t vendor[8], uint8_t product[16], uint8_t rev[4])
{
    memcpy(vendor, "AMT     ", 8);
    memcpy(product, "Ultima U2       ", 16);
    memcpy(rev, "1.00", 4);
}

extern "C" uint8_t tud_msc_get_maxlun_cb()
{
    return 1; // TinyUSB converts count to max index
}

extern "C" bool tud_msc_test_unit_ready_cb(uint8_t lun)
{
    if (ready(lun)) return true;
    tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3a, 0);
    return false;
}

extern "C" void tud_msc_capacity_cb(uint8_t lun, uint32_t* count, uint16_t* size)
{
    *count = ready(lun) ? Medium::sectors() : 0;
    *size = uint16_t(Medium::sectorSize);
}

extern "C" bool tud_msc_is_writable_cb(uint8_t lun) { return ready(lun); }

extern "C" bool tud_msc_start_stop_cb(uint8_t lun, uint8_t, bool start, bool loadEject)
{
    if (lun || !usb_storage_mode() || !Medium::exported()) return false;
    if (loadEject) ejected = !start;
    return true;
}

extern "C" int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset,
                                      void* data, uint32_t size)
{
    return transfer(lun, lba, offset, static_cast<uint8_t*>(data), size, false);
}

extern "C" int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset,
                                       uint8_t* data, uint32_t size)
{
    return transfer(lun, lba, offset, data, size, true);
}

extern "C" int32_t tud_msc_scsi_cb(uint8_t lun, uint8_t const cmd[16], void*, uint16_t)
{
    // SYNCHRONIZE CACHE: the existing QSPI write API is synchronous.
    if (cmd[0] == 0x35 && ready(lun)) return 0;
    tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0);
    return -1;
}
