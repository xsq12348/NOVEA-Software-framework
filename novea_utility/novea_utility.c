#include "novea_utility.h"

/*
	noveaRandomFloat：返回 [0,1) 的 double。用 (next_u64() >> 11) * 0x1.0p-53，比 rand()/RAND_MAX 精度高。
	noveaRandomBool：next_u64() & 1。
	noveaRandomRangeF：[lo, hi) 浮点范围。
	noveaRandomGaussian：Box-Muller 或 Marsaglia，正态分布。游戏/模拟常用。
	noveaRandomShuffle：Fisher-Yates 洗牌，void* base, size_t n, size_t elem_size。
	noveaRandomPick：从数组随机取一个。
	noveaRandomWeighted：按权重取，累积和 + 二分。
	noveaRandomBytes：填充 n 字节随机缓冲，用于密钥/盐/临时名。
	noveaHashFNV1a32：32 位版本，0x811c9dc5 / 0x01000193。
	noveaHashBytes：带种子的哈希，防哈希表碰撞攻击。
	noveaHashCombine：把两个哈希合并，h1 ^ (h2 + 0x9e3779b9 + (h1<<6) + (h1>>2))，哈希表常用。
	noveaHashInt：对 int64_t/uint64_t 直接哈希，避免 memcpy 到 buffer。
	noveaClamp / noveaLerp / noveaMap：数值钳制、插值、区间映射。
	noveaMin/noveaMax/noveaAbs：宏或内联，避免 std 依赖。
	noveaSwap：void* 泛型交换，配 elem_size。
	noveaContains：线性查找。
	noveaBinarySearch：有序数组查找。
	noveaFormatSize：字节数转 "1.5 MB" 之类。
	noveaStrTrim：去首尾空白。
	noveaStrSplit：按分隔符切分，返回数组。
	noveaStrToI64 / noveaStrToF64：带错误码的解析。
	noveaStartsWith/noveaEndsWith：前缀/后缀判断。
	noveaStrLower/noveaStrUpper：大小写转换。
	noveaNowMs：单调毫秒时间戳，跨平台（QueryPerformanceCounter / clock_gettime）。
	noveaNowUs：微秒版。
	noveaFileExists：存在性检查。
	noveaPathJoin：跨平台路径拼接（\ vs /）。
	noveaDynArray：动态数组，push/pop/reserve。
	noveaHashMap：开放寻址哈希表，配 FNV-1a。
	noveaRingBuffer：环形缓冲。
	noveaPopcount / noveaClz / noveaCtz：跨平台，MSVC 用 __popcnt64/_BitScanReverse64。
	noveaRotateLeft/noveaRotateRight：循环移位，写 PRNG 常用。
	noveaBase64Encode/Decode：编码工具。
	noveaRandomShuffle（洗牌，游戏/模拟常用）
*/

#undef NOVEA_ABS_TEMPLATE
#define NOVEA_ABS_TEMPLATE(type, fun) \
extern inline type fun(type num)\
{\
	return num < 0 ? -num : num;\
}

//绝对值函数
NOVEA_ABS_TEMPLATE(int8_t, noveaAbsI8)
NOVEA_ABS_TEMPLATE(int16_t, noveaAbsI16)
NOVEA_ABS_TEMPLATE(int32_t, noveaAbsI32)
NOVEA_ABS_TEMPLATE(int64_t, noveaAbsI64)
NOVEA_ABS_TEMPLATE(float, noveaAbsf)
NOVEA_ABS_TEMPLATE(double, noveaAbsd)
extern inline _Bool noveaAbsBool(_Bool num) 
{
	return !num;
}

#undef NOVEA_CTZ_TEMPLATE
#define NOVEA_CTZ_TEMPLATE(type, fun) extern type fun(type value)
#define NOVEA_CTZ_BITS(type) const type static bits = (type)sizeof(type) * 8
#define NOVEA_CTZ_STATE(type) type count = 0, buffer;
#define NOVEA_CTZ_RETURN \
count += !(value & 0x1);\
return value ? count : count + 1;
#define NOVEA_CTZ_BISECTION(bise, num) \
buffer = (bits / bise) * !(value & num);\
count += buffer;\
value >>= buffer;

extern uint8_t noveaCtzUi8(uint8_t value)
{
	NOVEA_CTZ_BITS(uint8_t);
	NOVEA_CTZ_STATE(uint8_t);
	NOVEA_CTZ_BISECTION(2, 0xf);
	NOVEA_CTZ_BISECTION(4, 0x3);
	NOVEA_CTZ_RETURN;
}

NOVEA_CTZ_TEMPLATE(uint16_t, noveaCtzUi16)
{
	NOVEA_CTZ_BITS(uint16_t);
	NOVEA_CTZ_STATE(uint16_t);
	NOVEA_CTZ_BISECTION(2, 0xff);
	NOVEA_CTZ_BISECTION(4, 0xf);
	NOVEA_CTZ_BISECTION(8, 0x3);
	NOVEA_CTZ_RETURN;
}

NOVEA_CTZ_TEMPLATE(uint32_t, noveaCtzUi32)
{
	NOVEA_CTZ_BITS(uint32_t);
	NOVEA_CTZ_STATE(uint32_t);
	NOVEA_CTZ_BISECTION(2, 0xffff);
	NOVEA_CTZ_BISECTION(4, 0xff);
	NOVEA_CTZ_BISECTION(8, 0xf);
	NOVEA_CTZ_BISECTION(16, 0x3);
	NOVEA_CTZ_RETURN;
}

NOVEA_CTZ_TEMPLATE(uint64_t, noveaCtzUi64)
{
	NOVEA_CTZ_BITS(uint64_t);
	NOVEA_CTZ_STATE(uint64_t);
	NOVEA_CTZ_BISECTION(2, 0xffffffff);
	NOVEA_CTZ_BISECTION(4, 0xffff);
	NOVEA_CTZ_BISECTION(8, 0xff);
	NOVEA_CTZ_BISECTION(16, 0xf);
	NOVEA_CTZ_BISECTION(32, 0x3);
	NOVEA_CTZ_RETURN;
}

// FNV-1a算法的hash函数,计算任意类型的数据
extern uint64_t noveaHashFNV1a64(const void *data, size_t size)
{
	const uint8_t *p = (const uint8_t *)data;
	uint64_t h = 14695981039346656037ull;
	for (size_t index = 0; index < size; ++index)
		h = (h ^ p[index]) * 1099511628211ull;
	return h;
}

// FNV-1a算法的hash函数,主要是计算字符串
extern uint64_t noveaHashFNV1a64String(const char *str)
{
	const uint8_t *p = (const uint8_t *)str;
	uint64_t h = 14695981039346656037ull;
	while (*p)
	{
		h = (h ^ *p) * 1099511628211ull;
		p++;
	}
	return h;
}

// 返回uint64, 这是纯函数, 内部无状态
extern int64_t noveaRandomSeed(uint64_t seed, int64_t start, int64_t end)
{
	if (start >= end)
		return start;
	seed = seed * 6364136223846793005ull + 1442695040888963407ull;
	int64_t rand_out = (int64_t)(seed % (uint64_t)((uint64_t)end - (uint64_t)start) + (uint64_t)start);
	return rand_out;
}

//随机函数,存在内部状态,线程不安全
extern int64_t noveaRandom(uint64_t seed, int64_t start, int64_t end)
{
	static uint64_t normal_seed, old_seed;
	if (old_seed != seed)
	{
		old_seed = seed;
		normal_seed = seed;
	}
	normal_seed = noveaRandomSeed(normal_seed, start, end);
	int64_t rand_out = (int64_t)normal_seed;
	return rand_out;
}


// 返回[0, 1.f)的float,存在内部状态,线程不安全
extern float noveaRandomFloat(uint64_t seed)
{
	int64_t f = noveaRandom(seed, 0, INT64_MAX);
	float out = f * 1.f / INT64_MAX;
	return out;
}

// 返回[0, 1.f)的float,这是纯函数,内部无状态
extern float noveaRandomFloatSeed(uint64_t seed)
{
	int64_t f = noveaRandomSeed(seed, 0, INT64_MAX);
	float out = f * 1.f / INT64_MAX;
	return out;
}

// 返回[0, 1.f)的double,存在内部状态,线程不安全
extern double noveaRandomDouble(uint64_t seed)
{
	int64_t f = noveaRandom(seed, 0, INT64_MAX);
	double out = f * 1.0 / INT64_MAX;
	return out;
}

// 返回[0, 1.f)的double,这是纯函数,内部无状态
extern double noveaRandomDoubleSeed(uint64_t seed)
{
	int64_t f = noveaRandomSeed(seed, 0, INT64_MAX);
	double out = f * 1.0 / INT64_MAX;
	return out;
}

// 任意类型数组反转
extern NOVEA_INFO noveaArrayReverse(void *arr, size_t arr_size, size_t byte_size)
{
	if (!arr)
	{
		printf("\033[93mWarning\033[0m | [noveaArrayReverse] array is nullptr\n");
		return NOVEA_INFO_WARNING;
	}

	if (!byte_size || !arr_size)
	{
		printf("\033[93mWarning\033[0m | [noveaArrayReverse] byte_size or arr_size is zero\n");
		return NOVEA_INFO_WARNING;
	}

	uint64_t len = arr_size * byte_size;
	uint8_t *arr_temp = (uint8_t *)arr,
			*end_temp = arr_temp + len - byte_size,
			*buffer = (unsigned char *)malloc(byte_size);
	if (!buffer)
	{
		printf("\033[93mError\033[0m | [noveaArrayReverse] malloc failed\n");
		return NOVEA_INFO_MEM_INS;
	}

	for (size_t index = 0; index < arr_size / 2; ++index)
	{
		memcpy(buffer, arr_temp, byte_size);
		memmove(arr_temp, end_temp, byte_size);
		memcpy(end_temp, buffer, byte_size);
		arr_temp += byte_size;
		end_temp -= byte_size;
	}
	free(buffer);
	return NOVEA_INFO_SUCCESS;
}

//快速排序
extern void noveaSort(void *base, size_t nitems, size_t size, int (*compar)(const void *, const void *))
{
	qsort(base, nitems, size, compar);
}

//malloc + memcpy，返回副本。
extern void* noveaMemdup(void *arr, size_t size)
{
	void* temp = malloc(size);
	if (!temp)
		return NOVEA_NULL;
	memcpy(temp, arr, size);
	return temp;
}

//noveaStrdup：字符串副本，跨平台（MSVC 的 _strdup）。
extern char* noveaStrdup(const char* str)
{
	size_t len = strlen(str) + 1;
	char* str_buffer = (char*)noveaMemdup((void*)str, len);
	str_buffer[len - 1] = '\0';
	return str_buffer;
}

//安全整数转字符串
extern int noveaIntToStr(const char* num_str)
{
	return atoi(num_str);
}

//加载文件全部内容到内存,返回长度
extern size_t noveaFileLoad(const char* file_name, uint8_t** out_text)
{
	FILE* fp = fopen(file_name, "rb");
	if (fp == NULL)
	{
		printf("\033[93mWarning\033[0m | [noveaFileLoad] Failed to read file[%s]\n", file_name);
		goto error;
	}
	fseek(fp, 0, SEEK_END);
	size_t size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (size < 0)
		goto error;
	(*out_text) = (uint8_t*)malloc(size);
	if (!*out_text)
		goto error;
	size_t len = fread((void*)(*out_text), sizeof(uint8_t), size, fp);
	fclose(fp);
	return len;
error:
	*out_text = NOVEA_NULL;
	return 0;
}

//简单加密解密
//明文调用一次,加密
//密文调用一次,解密
//兼容noveaHashFNV1a64, noveaRandomSeed的返回值,您可以直接用这些函数生成密钥
extern NOVEA_INFO noveaEnDecrypt(uint8_t* data, size_t size, uint64_t key)
{
	if (!data || !size)
	{
		printf("\033[93mWarning\033[0m | [noveaEnDecrypt] Invalid data or size\n");
		return NOVEA_INFO_WARNING;
	}
	for (size_t index = 0; index < size; ++index)
	{
		key = noveaRandomSeed(key, 0, INT64_MAX);
		key ^= key >> 30;
		key *= 0xbf58476d1ce4e5b9ull;
		key ^= key >> 27;
		key *= 0x94d049bb133111ebull;
		key ^= key >> 31;
		data[index] ^= (uint8_t)((key >> 56) & 0xff);
	}
	return NOVEA_INFO_SUCCESS;
}

//打印日志
extern NOVEA_INFO noveaLogCreate(FILE* output,const char* log)
{
	if (!output)
	{
		printf("\033[93mWarning\033[0m | [noveaLogCreate] output is nullptr\n");
		return NOVEA_INFO_WARNING;
	}

	time_t now_time;
	struct tm* info;
	char buffer[255];
	time(&now_time);
	info = localtime(&now_time);
	strftime(buffer, sizeof(buffer), "[%Y-%m-%d]%H:%M:%S", info);
	fprintf(output, "%s|%s\n", buffer, log);
	return NOVEA_INFO_SUCCESS;
}

//字符串前缀匹配,返回长度
extern uint32_t noveaStrPre(const char* str_1, const char* str_2)
{
	if (!str_1 || !str_2)
	{
		printf("\033[93mWarning\033[0m | [noveaStrPre] str_1 or str_2 is nullptr\n");
		return 0;
	}

	uint32_t index = 0;
	while (str_1[index]
		&& str_1[index] == str_2[index])
		index++;
	return index;
}

//字符串前缀匹配,忽略特定字符
extern uint32_t noveaStrPreIgnore(const char* str_1, const char* str_2, char ch)
{
	if (!str_1 || !str_2)
	{
		printf("\033[93mWarning\033[0m | [noveaStrPre] str_1 or str_2 is nullptr\n");
		return 0;
	}

	uint32_t index_1 = 0,
		index_2 = 0,
		index_all = 0;
	while (str_1[index_1] && str_2[index_2])
	{
		while (str_1[index_1]
			&& str_1[index_1] == ch)
			index_1++;
		while (str_2[index_2]
			&& str_2[index_2] == ch)
			index_2++;
		if ((!str_1[index_1] || !str_2[index_2])
			|| str_1[index_1] != str_2[index_2])
			break;
		index_all++;
		index_1++;
		index_2++;
	}
	return index_all;
}

//忽略字符,比较时忽略 igno_str 中出现的任意字符
extern uint32_t noveaStrPreIgnoreStr(const char* str_1, const char* str_2, const char* igno_str)
{
	if (!str_1 || !str_2)
	{
		printf("\033[93mWarning\033[0m | [noveaStrPre] str_1 or str_2 is nullptr\n");
		return 0;
	}

	uint32_t
		index_1 = 0,
		index_2 = 0,
		index_all = 0;
	size_t igno_str_len = strlen(igno_str);

	while (str_1[index_1] && str_2[index_2])
	{
		while (str_1[index_1])
		{
			int alpha = 0;
			for (unsigned int index = 0; index < igno_str_len; index++)
				if (str_1[index_1] == igno_str[index])
					alpha = 1;
			if (alpha)
				index_1++;
			else
				break;
		}

		while (str_2[index_2])
		{
			int alpha = 0;
			for (unsigned int index = 0; index < igno_str_len; index++)
				if (str_2[index_2] == igno_str[index])
					alpha = 1;

			if (alpha)
				index_2++;
			else
				break;
		}

		if ((!str_1[index_1] || !str_2[index_2])
			|| str_1[index_1] != str_2[index_2])
			break;
		index_all++;
		index_1++;
		index_2++;
	}
	return index_all;
}

//匹配字段出现位置,返回索引
extern int32_t noveaStrStr(const char* str_scource, const char* str)
{
	char* index = strstr(str_scource, str);
	if (index)
		return (int32_t)(index - str_scource);
	else
		return NOVEA_INFO_PROMPT;
}
