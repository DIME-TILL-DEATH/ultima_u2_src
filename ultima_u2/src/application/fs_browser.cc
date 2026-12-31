#include "fs_browser.h"
#include "diskio.h"
#include "libqflash/medium.h"

FileSystem& files()
{
    static FileSystem *const volume = new FileSystem{};
    return *volume;
}

namespace {
bool ensureDirectory(const char *path)
{
    FILINFO info{};
    auto result = f_stat(path, &info);
    if (result == FR_NO_FILE || result == FR_NO_PATH) return f_mkdir(path) == FR_OK;
    return result == FR_OK && (info.fattrib & AM_DIR);
}
}

bool FileSystem::mount()
{
    if (Medium::exported()) return false;
    if (local) return true;
    if (f_mount(&fs, "", 1) != FR_OK) return false;
    emb_string path;
    for (unsigned i = 1; i <= FS_PRESETS_COUNT; ++i) {
        emb_printf::sprintf(path, "/%2", i);
        if (!ensureDirectory(path.c_str())) return false;
    }
    local = ensureDirectory("/Impulses") && enter_dir("/Impulses", "");
    return local;
}

bool FileSystem::exported() const { return Medium::exported(); }

bool FileSystem::beginExport()
{
    if (local && disk_ioctl(0, CTRL_SYNC, nullptr) != RES_OK) return false;
    if (!closeBrowser()) return false;
    if (f_mount(nullptr, "", 0) != FR_OK) {
        if (local) enter_dir("/Impulses", "");
        return false;
    }
    local = false;
    if (Medium::exportVolume()) return true;
    mount();
    return false;
}

bool FileSystem::endExport()
{
    Medium::releaseVolume();
    return mount();
}

size_t FileSystem::read(const char *path, const size_t offset, const size_t size, void *buf)
{
	if(!local || (f_open(&file0, path, FA_READ)) != FR_OK)
	{
		return 0;
	}
	UINT bytes_readed = 0;
	if((f_lseek(&file0, offset)) != FR_OK)
	{
		f_close(&file0);
		return 0;
	}

	if((f_read(&file0, buf, size, &bytes_readed)) != FR_OK)
	{
		f_close(&file0);
		return 0;
	}

	return f_close(&file0) == FR_OK ? bytes_readed : 0;

}

int FileSystem::readImage(const char *path, uint8_t *out, unsigned capacity)
{
	if(!local) return Failed;
	const auto result = f_open(&file0, path, FA_READ);
	if(result == FR_NO_FILE) return Absent;
	if(result != FR_OK) return Failed;
	const auto size = f_size(&file0);
	UINT count = 0;
	const bool ok = size <= capacity && f_read(&file0, out, size, &count) == FR_OK && count == size;
	if(f_close(&file0) != FR_OK) return Failed;
	if(size > capacity) return TooLarge;
	return ok ? int(count) : Failed;
}

bool FileSystem::replaceImage(const char *path, const uint8_t *data, unsigned length)
{
	if(!local || f_open(&file0, path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) return false;
	UINT written = 0;
	const bool ok = f_write(&file0, data, length, &written) == FR_OK && written == length
		&& f_sync(&file0) == FR_OK;
	return f_close(&file0) == FR_OK && ok;
}

int FileSystem::check_wave(char *path, size_t capacity)
{
	if(!local) return Failed;
	FILINFO entry{};
	if(f_findfirst(&dir, &entry, path, "*.wav") != FR_OK) return Failed;
	if(f_closedir(&dir) != FR_OK) return Failed;
	if(!entry.fname[0]) return 0;
	if(strlen(path) + 2 + strlen(entry.fname) > capacity) return TooLarge;
	strcat(path, "/");
	strcat(path, entry.fname);
	return 1;
}

bool FileSystem::closeBrowser()
{
    if (opened && f_closedir(&browser.dir) != FR_OK) return false;
    opened = false;
    browser.fno = {};
    return true;
}

void FileSystem::curr_path(emb_string &dst)
{
    dst = opened && f_getcwd(browser.buf, sizeof browser.buf) == FR_OK ? browser.buf : "";
}

bool FileSystem::enter_dir(const char *name, const char *selected)
{
    if (!closeBrowser() || f_opendir(&browser.dir, name) != FR_OK) return false;
    opened = true;
    if (f_chdir(name) == FR_OK) {
        while (f_readdir(&browser.dir, &browser.fno) == FR_OK) {
            if (!*selected || !browser.fno.fname[0] || !strcmp(selected, browser.fno.fname)) return true;
        }
    }
    closeBrowser();
    return false;
}

void FileSystem::action()
{
    if (!local || !opened || !status_path()) return;
    emb_string name = browser.fno.fname;
    emb_string selected;
    if (name == "..") {
        curr_path(browser.tmp);
        if (!browser.tmp.length() || browser.tmp == "/Impulses") return;
        selected = browser.tmp.substr(browser.tmp.find_last_of('/') + 1, browser.tmp.length());
    }
    if (!enter_dir(name.c_str(), selected.c_str())) enter_dir("/Impulses", "");
}

void FileSystem::next()
{
    if (!opened) return;
    DIR saved = browser.dir;
    FILINFO entry{};
    if (f_readdir(&browser.dir, &entry) == FR_OK && entry.fname[0]) browser.fno = entry;
    else browser.dir = saved;
}

void FileSystem::prev()
{
    if (!opened) return;
    DIR scan = browser.dir;
    if (f_readdir(&scan, nullptr) != FR_OK) return;
    FILINFO entry{}, previous{};
    DIR before{};
    while (f_readdir(&scan, &entry) == FR_OK && entry.fname[0]) {
        if (!strcmp(entry.fname, browser.fno.fname)) {
            if (previous.fname[0]) {
                browser.dir = before;
                browser.fno = previous;
            }
            return;
        }
        previous = entry;
        before = scan;
    }
}
