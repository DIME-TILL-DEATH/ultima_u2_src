#pragma once
#include "sdk.h"
#include "ff.h"

// GuiTask is the sole FatFS client. Each call finishes before dispatch resumes.
class FileSystem
{
public:
    bool mount();
    bool beginExport();
    bool endExport();
    bool exported() const;
    bool available() const { return local; }
    enum { Absent = -1, Failed = -2, TooLarge = -3 };
    size_t read(const char *path, size_t offset, size_t size, void *buf);
    int readImage(const char *path, uint8_t *out, unsigned capacity);
    bool replaceImage(const char *path, const uint8_t *data, unsigned length);
    int check_wave(char *path, size_t capacity);

    void next();
    void prev();
    void action();
    void curr_path(emb_string &dst);
    bool status_path() const { return browser.fno.fattrib & AM_DIR; }
    void browser_name(emb_string &dst) const { dst = browser.fno.fname; }
private:
    bool enter_dir(const char *name, const char *selected);
    bool closeBrowser();
    bool local = false, opened = false;
    FATFS fs{};
    FIL file0{};
    DIR dir{};
    struct {
        DIR dir{};
        FILINFO fno{};
        char buf[FF_MAX_LFN + 4]{};
        emb_string tmp;
    } browser;
};
FileSystem& files();
