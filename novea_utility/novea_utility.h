#ifndef NOVEA_UTILITY_H
#define NOVEA_UTILITY_H

#include "novea_type.h"

/*
* x.y.z
* x 大版本
* y 更新
* z 修复问题,重构
* 不稳定版为-后缀
* utility.h
* 0.1.0  2026.12.28 创建工具模块,提供FNV-1a哈希,伪随机数,数组反转,排序,内存和字符串副本
* 0.2.0  2026.12.29 新增noveaIntToStr,noveaFileLoad;noveaMemdup分配失败返回NOVEA_NULL;修正单精度随机数的除法常量
* 0.2.1  2026.12.29 修正noveaFileLoad的输出参数为uint8_t**
* 0.3.0  2027.01.01 新增按类型的abs和ctz,clamp/lerp/map宏,简单加解密noveaEnDecrypt和日志noveaLogCreate
* 0.3.1  2027.01.02 更新随机算法,去除noveaRandomSeed的双向移位折叠,noveaRandom改用noveaRandomSeed
* 0.4.0  2027.01.02 新增noveaStrPre,noveaStrPreIgnore,noveaStrPreIgnoreStr,noveaStrStr;移除noveaRandom的冗余区间判断
*/

/*
[1]	概述
	novea_utility是NOVEA的通用基础工具模块,不依赖内核或其它业务模块.
	提供哈希,随机数,数值与位操作,数组与内存,字符串,文件读取,简单加解密和日志写入.

[2]	已实现的功能
	哈希
		noveaHashFNV1a64:任意内存块的FNV-1a哈希
		noveaHashFNV1a64String:NUL结尾字符串的FNV-1a哈希

	随机数
		noveaRandomSeed:纯函数,根据seed和区间返回随机整数
		noveaRandom:带内部状态的随机整数,线程不安全
		noveaRandomFloat:带内部状态的[0,1)float
		noveaRandomFloatSeed:无内部状态的[0,1)float
		noveaRandomDouble:带内部状态的[0,1)double
		noveaRandomDoubleSeed:无内部状态的[0,1)double

	数值与位操作
		noveaAbsI8/I16/I32/I64/noveaAbsf/noveaAbsd:分类型绝对值
		noveaAbsBool:bool类型的逻辑取反
		noveaCtzUi8/Ui16/Ui32/Ui64:低位连续0的个数,参数为0时返回位宽
		noveaClamp/noveaLerpf/noveaLerpd/noveaMap:数值宏

	数组与内存
		noveaArrayReverse:任意类型数组原地反转
		noveaSort:qsort的薄封装
		noveaMemdup:分配并复制内存,返回副本
		noveaStrdup:字符串副本

	字符串
		noveaIntToStr:字符串转整数,atoi的封装
		noveaStrPre:公共前缀长度
		noveaStrPreIgnore:忽略指定字符的公共前缀长度
		noveaStrPreIgnoreStr:忽略字符集合的公共前缀长度
		noveaStrStr:strstr的封装,返回首次出现的下标

	文件与日志
		noveaFileLoad:读取整个文件到malloc缓冲
		noveaLogCreate:向指定FILE写入带时间戳的一行日志

	加解密
		noveaEnDecrypt:原地简单加解密,同一调用加密或解密

[3]	约定
	返回NOVEA_INFO的函数以NOVEA_INFO_SUCCESS为成功,其余负值按NOVEA_INFO的定义区分.
	返回堆指针的函数由调用方free.
	带Seed后缀的随机函数没有内部状态,不带Seed的随机函数使用静态状态,线程不安全.
	noveaEnDecrypt不改变数据长度,不提供完整性校验,仅适用于简单文件保护.
*/

#undef noveaClamp
#define noveaClamp(alpha, alpha_min, alpha_max) (min(max(alpha, alpha_min), alpha_max)) //限制范围

#undef noveaLerpf
#define noveaLerpf(alpha, beta, t) ((1.f - (t)) * (alpha) + (t) * (beta)) //单精度线性插值

#undef noveaLerpd
#define noveaLerpd(alpha, beta, t) ((1.0 - (t)) * (alpha) + (t) * (beta)) //双精度线性插值

#undef noveaMap
#define noveaMap(value, fun) ((fun)(value)) //映射函数

#undef NOVEA_ABS_TEMPLATE
#define NOVEA_ABS_TEMPLATE(type, fun) extern inline type fun(type num);

//有符号类型的绝对值函数,类型由函数名后缀明确
NOVEA_ABS_TEMPLATE(int8_t, noveaAbsI8)
NOVEA_ABS_TEMPLATE(int16_t, noveaAbsI16)
NOVEA_ABS_TEMPLATE(int32_t, noveaAbsI32)
NOVEA_ABS_TEMPLATE(int64_t, noveaAbsI64)
NOVEA_ABS_TEMPLATE(float, noveaAbsf)
NOVEA_ABS_TEMPLATE(double, noveaAbsd)
//bool版本沿用abs命名,实际语义是逻辑取反
NOVEA_ABS_TEMPLATE(bool, noveaAbsBool)

//ctz:统计低位连续0的个数,参数为0时返回对应类型的位宽
#define NOVEA_CTZ_TEMPLATE(type, fun) extern type fun(type value);
NOVEA_CTZ_TEMPLATE(uint64_t, noveaCtzUi64)
NOVEA_CTZ_TEMPLATE(uint32_t, noveaCtzUi32)
NOVEA_CTZ_TEMPLATE(uint16_t, noveaCtzUi16)
NOVEA_CTZ_TEMPLATE(uint8_t, noveaCtzUi8)

//计算任意内存块的FNV-1a64位哈希
//data:数据首地址,size:数据字节数
extern uint64_t noveaHashFNV1a64(const void *data, size_t size);

//计算NUL结尾字符串的FNV-1a64位哈希
extern uint64_t noveaHashFNV1a64String(const char *str);

//返回int64_t,纯函数,内部无状态
//返回[start,end)内的伪随机整数,start>=end时直接返回start
extern int64_t noveaRandomSeed(uint64_t seed, int64_t start, int64_t end);

//带内部状态的伪随机整数,线程不安全
//seed改变时重置内部状态
extern int64_t noveaRandom(uint64_t seed, int64_t start, int64_t end);

//返回[0,1.f)的float,存在内部状态,线程不安全
extern float noveaRandomFloat(uint64_t seed);

//返回[0,1.f)的float,这是纯函数,内部无状态
extern float noveaRandomFloatSeed(uint64_t seed);

//返回[0,1)的double,存在内部状态,线程不安全
extern double noveaRandomDouble(uint64_t seed);

//返回[0,1)的double,这是纯函数,内部无状态
extern double noveaRandomDoubleSeed(uint64_t seed);

//原地反转任意类型数组
//arr:数组首地址,arr_size:元素个数,byte_size:单个元素的字节数
//参数无效返回NOVEA_INFO_WARNING,临时缓冲分配失败返回NOVEA_INFO_MEM_INS
extern NOVEA_INFO noveaArrayReverse(void *arr, size_t arr_size, size_t byte_size);

//快速排序,直接封装标准库qsort,比较函数由调用方提供
extern void noveaSort(void *base, size_t nitems, size_t size, int (*compar)(const void *, const void *));

//分配size字节并复制arr的内容,返回由调用方free的副本
//分配失败返回NOVEA_NULL
extern void* noveaMemdup(void *arr, size_t size);

//复制NUL结尾字符串到新分配的缓冲,返回由调用方free的副本
extern char* noveaStrdup(const char* str);

//字符串转整数,封装标准库atoi,不检查非法输入和溢出
extern int noveaIntToStr(const char* num_str);

//读取整个文件到新分配的缓冲
//out_text:输出缓冲指针的地址,成功时由函数分配,调用方负责free
//返回实际读取的字节数,失败时置空并返回0
extern size_t noveaFileLoad(const char* file_name, uint8_t** out_text);

//简单加解密,原地修改data,加密和解密使用同一操作
//每字节异或由key派生的密钥流,同一key再调用一次即还原
//兼容noveaHashFNV1a64和noveaRandomSeed的返回值作为密钥
//data:数据首地址,size:字节数,key:64位密钥
//data为空或size为0时返回NOVEA_INFO_WARNING
//不改变数据长度,不提供完整性校验,仅适合简单文件保护
extern NOVEA_INFO noveaEnDecrypt(uint8_t* data, size_t size, uint64_t key);

//向output写入一行带时间戳的日志
//output:已打开的文件流,log:日志文本,output为空时打印警告并返回NOVEA_INFO_WARNING
extern NOVEA_INFO noveaLogCreate(FILE* output,const char* log);

//返回两个字符串的公共前缀字节数,按字节比较,遇NUL停止
//任一参数为空时打印警告并返回0
extern uint32_t noveaStrPre(const char* str_1, const char* str_2);

//返回忽略字符ch后的公共前缀字节数,两侧出现的ch不参与比较和计数
//任一参数为空时打印警告并返回0
extern uint32_t noveaStrPreIgnore(const char* str_1, const char* str_2, char ch);

//返回忽略igno_str中任意字符后的公共前缀字节数
//两侧出现在igno_str中的字符不参与比较和计数
extern uint32_t noveaStrPreIgnoreStr(const char* str_1, const char* str_2, const char* igno_str);

//返回str在str_scource中首次出现的下标,封装strstr
//未找到返回NOVEA_INFO_PROMPT
extern int32_t noveaStrStr(const char* str_scource, const char* str);

#endif //!NOVEA_UTILITY_H
