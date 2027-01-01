#include "novea_utility.h"
#include "novea_arena.h"

#ifdef _WIN32
#include <windows.h>
static void enable_ansi(void)
{
	SetConsoleOutputCP(CP_UTF8); // 让控制台按 UTF-8 显示中文/▌
	HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	if (GetConsoleMode(h, &mode))
		SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
#endif

char arr[16] = "    hello novea";
extern NOVEA_INFO noveaArenaMemSave(const char *name);
extern NOVEA_INFO noveaEnDecrypt(uint8_t* data, size_t size, uint64_t key);
extern int64_t noveaRandomSeed(uint64_t seed, int64_t start, int64_t end);
extern NOVEA_INFO noveaLogCreate(FILE* output, char* text);

#define noveaAbsb(num) ((num) * (-((num) < 0))) //映射函数


int main(void)
{
	//enable_ansi();
	const char* text = "123456789";
	int limit = 5;
	printf("%.*s\n", limit, text);
	if (0)
	{
		noveaArenaApply(sizeof(uint8_t) * NOVEA_MEM_BLOCK_MIN, 10);
		noveaArenaOutput();
		//noveaArenaMemSave("novea_arena.no");
		noveaArenaRelease();
		printf("\n[ OK ]\n");
		getchar();
	}
	else
	{
		noveaArenaAdd(10);
		printf("%s\n", arr);
		memcpy(arr, arr + 4, 11);
		arr[14] = ' ';
		arr[13] = ' ';
		arr[12] = ' ';
		arr[11] = ' ';
		printf("%s\n", arr);
		memcpy(arr + 4, arr, 11);
		arr[0] = ' ';
		arr[1] = ' ';
		arr[2] = ' ';
		arr[3] = ' ';
		printf("%s\n", arr);
		
		{
			uint64_t key = noveaHashFNV1a64(arr, 16);
			noveaEnDecrypt((uint8_t*)arr, 15, key);
			noveaLogCreate(stdout, "noveaEnDecrypt");
			printf(": %s\n", arr);
			noveaEnDecrypt((uint8_t*)arr, 15, key);
			noveaLogCreate(stdout, "noveaEnDecrypt");
			printf(": %s\n", arr);
		}
		
		{
			uint8_t* test = 0;
			size_t size = noveaFileLoad("novea_utility_test.c", &test);
			if (size)
			{
				uint64_t code_hash = noveaHashFNV1a64(test, size);
				free(test);
				printf("code_hash: %llu|%llu\n", size, code_hash);
			}
		}
		
		{
			uint64_t key = 0;
			{
				uint8_t* test = 0;
				size_t size = noveaFileLoad("s.txt", &test);
				key = noveaHashFNV1a64(test, size);
				if (size)
				{
					printf("原文\n%s\n", test);
					noveaEnDecrypt(test, size, key);
					FILE* fp = fopen("s1.txt", "wb");
					if (fp)
					{
						fwrite(test, sizeof(uint8_t), size, fp);
						fclose(fp);
					}
				}
				free(test);
			}

			{
				uint8_t* test = 0;
				size_t size = noveaFileLoad("s1.txt", &test);
				if (size)
				{
					noveaEnDecrypt(test, size, key);
					printf("解密后\n%s\n直接读取\n", test);
					if (test) 
						fwrite(test, 1, size, stdout); 
					printf("\n");
				}
				free(test);
			}
		
		}
	}

	{
		printf("\nnum:%d|%d", 10, noveaAbsI8(-10));
		printf("ctz8:%d\n", noveaCtzUi8(0x0));
		printf("ctz16:%d\n", noveaCtzUi16(0x0));
		printf("ctz32:%d\n", noveaCtzUi32(0x0));
		printf("ctz64:%lld\n", noveaCtzUi64(0x0));
	}

	getchar();
	return 0;
}
