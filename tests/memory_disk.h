#pragma once
#include <map>
#include <string>
#include <vector>
#include <cstring>
#include <cstdint>

struct MemoryDisk
{
	enum { Absent = -1, Failed = -2, TooLarge = -3 };
	std::map<std::string,std::vector<uint8_t>> files;
	bool interrupt = false;
	bool unreadable = false;
	int readImage(const char *path, uint8_t *out, unsigned capacity)
	{
		if(unreadable) return Failed;
		if(!files.count(path)) return Absent;
		auto &data = files[path];
		if(data.size() > capacity) return TooLarge;
		if(!data.empty()) memcpy(out, data.data(), data.size());
		return data.size();
	}
	bool replaceImage(const char *path, const uint8_t *data, unsigned length)
	{
		files[path].assign(data, data + (interrupt ? length/2 : length));
		return !interrupt;
	}
	size_t read(const char *path, unsigned offset, unsigned n, void *out)
	{
		if(!files.count(path) || offset+n > files[path].size()) return 0;
		memcpy(out, files[path].data()+offset, n);
		return n;
	}
	int check_wave(char *path, size_t)
	{
		if(!files.count(std::string(path)+"/test.wav")) return false;
		strcat(path,"/test.wav");
		return true;
	}
};
