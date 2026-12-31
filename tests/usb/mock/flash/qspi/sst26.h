#pragma once
constexpr int sqi = 0, QSPI_CHIP = 0, QSPI_PRESCALER = 0;
inline uint8_t chip[2 * 1024 * 1024];
inline bool writeFault;
template<int, int, int> struct sst26_t {
    void init(size_t &n) { n = sizeof chip / 4096; }
    void read_memory_high_speed_word(unsigned a, size_t n, void *out) { memcpy(out, chip+a, n); }
    void erase_4k_memry_array(unsigned a) { memset(chip+a, 255, 4096); }
    void page_programm_word(unsigned a, size_t n, uint8_t *in) {
        if (!writeFault) memcpy(chip+a, in, n);
    }
};
