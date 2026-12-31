#include "appdefs.h"
#include "flash/qspi/sst26.h"
#include "ff.h"
#include "diskio.h"
#include "medium.h"

namespace {
using Flash = sst26_t<sqi, QSPI_CHIP, QSPI_PRESCALER>;
using Medium::sectorSize;
static_assert(FF_MIN_SS == sectorSize && FF_MAX_SS == sectorSize);
Flash flash;
size_t capacity;
bool host;
alignas(4) uint8_t page[256];

DSTATUS initialize()
{
    if (host) return STA_NOINIT;
    if (!capacity) flash.init(capacity);
    return capacity ? 0 : STA_NOINIT;
}

bool valid(uint32_t sector, uint32_t count)
{
    return count && sector < capacity && count <= capacity - sector;
}

DRESULT readBlocks(uint8_t *out, uint32_t sector, uint32_t count)
{
    if (!out || !valid(sector, count)) return RES_PARERR;
    if (!(uintptr_t(out) & 3)) {
        flash.read_memory_high_speed_word(sector * sectorSize, count * sectorSize, out);
    } else {
        for (unsigned i = 0; i < count * sectorSize; i += sizeof page) {
            flash.read_memory_high_speed_word(sector * sectorSize + i, sizeof page, page);
            memcpy(out + i, page, sizeof page);
        }
    }
    return RES_OK;
}

DRESULT writeBlocks(const uint8_t *src, uint32_t sector, uint32_t count)
{
    if (!src || !valid(sector, count)) return RES_PARERR;
    while (count--) {
        const unsigned base = sector++ * sectorSize;
        flash.erase_4k_memry_array(base);
        for (unsigned i = 0; i < sectorSize; i += sizeof page) {
            memcpy(page, src + i, sizeof page);
            flash.page_programm_word(base + i, sizeof page, page);
        }
        for (unsigned i = 0; i < sectorSize; i += sizeof page) {
            flash.read_memory_high_speed_word(base + i, sizeof page, page);
            if (memcmp(src + i, page, sizeof page)) return RES_ERROR;
        }
        src += sectorSize;
    }
    return RES_OK;
}

DRESULT control(uint8_t cmd, void *out)
{
    if (host) return RES_NOTRDY;
    if (cmd == CTRL_SYNC) return RES_OK; // page writes complete synchronously
    if (!out) return RES_PARERR;
    switch (cmd) {
    case GET_SECTOR_COUNT: *static_cast<DWORD*>(out) = capacity; break;
    case GET_SECTOR_SIZE: *static_cast<WORD*>(out) = sectorSize; break;
    case GET_BLOCK_SIZE: *static_cast<DWORD*>(out) = 1; break;
    default: return RES_PARERR;
    }
    return RES_OK;
}
}

// Ownership crosses tasks only through UsbTask's release/acquire handshake.
namespace Medium {
bool exportVolume()
{
    if (initialize()) return false;
    host = true;
    return true;
}
void releaseVolume() { host = false; }
bool exported() { return host; }
unsigned sectors() { return capacity; }
bool readHost(uint32_t lba, uint8_t *data) { return host && readBlocks(data, lba, 1) == RES_OK; }
bool writeHost(uint32_t lba, const uint8_t *data) { return host && writeBlocks(data, lba, 1) == RES_OK; }
}

extern "C" DSTATUS storage_init(BYTE drive, storage_fn_t *ops)
{
    if (drive || !ops) return STA_NOINIT;
    ops->storage_initialize = initialize;
    ops->storage_deinitialize = []() -> DSTATUS { return STA_NOINIT; };
    ops->storage_get_status = []() -> DSTATUS { return host || !capacity ? STA_NOINIT : 0; };
    ops->storage_read = [](uint8_t *buf, uint32_t sector, uint32_t count) {
        return host ? RES_NOTRDY : readBlocks(buf, sector, count);
    };
    ops->storage_write = [](const uint8_t *buf, uint32_t sector, uint32_t count) {
        return host ? RES_NOTRDY : writeBlocks(buf, sector, count);
    };
    ops->storage_ioctl = control;
    return initialize();
}
#if FF_FS_REENTRANT
   extern "C" int  ff_cre_syncobj (BYTE vol,FF_SYNC_t* sobj) { *sobj = xSemaphoreCreateMutex(); return (int)(*sobj != NULL); }
   extern "C" int  ff_del_syncobj (FF_SYNC_t sobj)           { vSemaphoreDelete(sobj);  return 1; }
   extern "C" int  ff_req_grant   (FF_SYNC_t sobj)           { return (int)(xSemaphoreTake(sobj, FF_FS_TIMEOUT) == pdTRUE);}
   extern "C" void ff_rel_grant (FF_SYNC_t sobj)             { xSemaphoreGive(sobj);}
#endif

