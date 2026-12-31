#pragma once
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdint>
using emb_string = std::string;
constexpr unsigned FS_PRESETS_COUNT = 49;
namespace emb_printf {
inline void sprintf(std::string &path, const char *, unsigned i) {
    char name[16];
    std::snprintf(name, sizeof name, "/%02u", i);
    path = name;
}
}
