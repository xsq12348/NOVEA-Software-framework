#ifndef NOVEA_UTILITY_H
#define NOVEA_UTILITY_H

#include "novea_type.h"

#undef noveaClamp
#define noveaClamp(alpha, alpha_min, alpha_max) (min(max(alpha, alpha_min), alpha_max)) //限制范围

#undef noveaLerpf
#define noveaLerpf(alpha, beta, t) ((1.f - (t)) * (alpha) + (t) * (beta)) //单精度线性插值

#undef noveaLerpd
#define noveaLerpd(alpha, beta, t) ((1.0 - (t)) * (alpha) + (t) * (beta)) //双精度线性插值

#undef noveaMap
#define noveaMap(value, fun) ((fun)(value)) //映射函数

//绝对值函数
#undef NOVEA_ABS_TEMPLATE
#define NOVEA_ABS_TEMPLATE(type, fun) extern inline type fun(type num);

//绝对值函数
NOVEA_ABS_TEMPLATE(int8_t, noveaAbsI8)
NOVEA_ABS_TEMPLATE(int16_t, noveaAbsI16)
NOVEA_ABS_TEMPLATE(int32_t, noveaAbsI32)
NOVEA_ABS_TEMPLATE(int64_t, noveaAbsI64)
NOVEA_ABS_TEMPLATE(bool, noveaAbsBool)
NOVEA_ABS_TEMPLATE(float, noveaAbsf)
NOVEA_ABS_TEMPLATE(double, noveaAbsd)

#define NOVEA_CTZ_TEMPLATE(type, fun) extern type fun(type value);
NOVEA_CTZ_TEMPLATE(uint64_t, noveaCtzUi64)
NOVEA_CTZ_TEMPLATE(uint32_t, noveaCtzUi32)
NOVEA_CTZ_TEMPLATE(uint16_t, noveaCtzUi16)
NOVEA_CTZ_TEMPLATE(uint8_t, noveaCtzUi8)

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

//简单加密解密
//明文调用一次,加密
//密文调用一次,解密
//兼容noveaHashFNV1a64, noveaRandomSeed的返回值,您可以直接用这些函数生成密钥
extern NOVEA_INFO noveaEnDecrypt(uint8_t* data, size_t size, uint64_t key);

#endif // !NOVEA_UTILITY_H
