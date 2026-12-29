#ifndef NOVEA_UTILITY_H
#define NOVEA_UTILITY_H

#include "novea_type.h"

// FNV-1a算法的hash函数
extern uint64_t noveaHashFNV1a64(const void *data, size_t size);

// 随机函数,存在内部状态,线程不安全
extern int64_t noveaRandom(uint64_t seed, int64_t start, int64_t end);

extern NOVEA_INFO noveaArrayReverse(void *arr, size_t arr_size, size_t byte_size);
extern int64_t noveaRandom(uint64_t seed, int64_t start, int64_t end);
extern void *noveaMemdup(void *arr, size_t size);
extern char *noveaStrdup(const char *str);
extern int noveaIntToStr(const char *num_str);
extern size_t noveaFileLoad(const char *file_name, uint8_t **out_text);

#endif // !NOVEA_UTILITY_H
