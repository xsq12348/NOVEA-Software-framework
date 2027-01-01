#include "novea_arena.h"

#undef NOVEA_MEM_BLOCK_MIN
#define NOVEA_MEM_BLOCK_MIN (1024 * sizeof(uint8_t))

typedef struct
{
	uint32_t paragraph; // 使用的段起点
	uint32_t size; // 总数
	uint16_t block_index; // 内存块索引
} NOVEA_MEM_PARAGRAPH_HAS; // 申请拥有的段

// 申请记录的总内存
typedef struct
{
	uint64_t handle; // 句柄
	uint32_t block; //块
	uint32_t paragraph; //段起点
	uint32_t offect; // 偏移
} NOVEA_RECORD;

// 内存块
typedef uint8_t* NOVEA_MEM_BLOCK;

// 区域内存分配器（Chunked Arena Allocator / Bump Allocator）
typedef struct
{
	struct
	{
		uint32_t mem_size; // 大小
		NOVEA_MEM_BLOCK *block; // 内存块
		uint16_t count; // 数量
	} blocks; // 内存块

	struct
	{
		NOVEA_RECORD *record; // 申请表
		uint32_t count; // 数量
	} records; // 申请记录
} NOVEA_ARENA;

static NOVEA_ARENA novea_arena; // 内存库
static bool novea_apply; // 内存分配开关

// 申请初始内存池
// 返回实际申请到的内存块数量
extern uint16_t noveaArenaApply(
	uint32_t mem_size, // 块大小
	uint16_t block_count) // 块数量
{
	if (novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaApply] Please don't call noveaArenaApply repeatedly\n");
		return 0;
	}
	novea_apply = true;
	novea_arena.blocks.mem_size = mem_size >= mem_size ? mem_size : NOVEA_MEM_BLOCK_MIN;
	block_count = noveaArenaAdd(block_count);
	if(!block_count)
		novea_apply = false;
	return block_count;
}

// 输出内存状态
extern NOVEA_INFO noveaArenaOutput()
{
	if (!novea_arena.blocks.count)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaOutput] NO Block\n");
		return NOVEA_INFO_WARNING;
	}
	for (unsigned int index = 0; index < novea_arena.blocks.count; ++index)
	{
		printf("block mem[%d]\n", index);
		for (unsigned int index_2 = 0; index_2 < novea_arena.blocks.mem_size; ++index_2)
		{
			//novea_arena.blocks.block[index][index_2] = rand() % 2; //测试数据
			if (novea_arena.blocks.block[index][index_2])
				putchar('#');
			else
				putchar(' ');
		}
		putchar('\n');
	}
	return NOVEA_INFO_SUCCESS;
}

//申请更多的块, 只能多不能少, 返回块的数量
extern uint16_t noveaArenaAdd(uint16_t block_count)
{
	if (!novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaAdd] Please call noveaArenaApply\n");
		return 0;
	}

	uint32_t mem_size = novea_arena.blocks.mem_size;
	block_count += novea_arena.blocks.count;
	{
		NOVEA_MEM_BLOCK *buffer = (NOVEA_MEM_BLOCK *)realloc(novea_arena.blocks.block, (size_t)(block_count * sizeof(NOVEA_MEM_BLOCK)));
		if (!buffer)
			return 0;
		novea_arena.blocks.block = buffer;
	}

	for (unsigned int index = novea_arena.blocks.count; index < block_count; ++index)
	{
		novea_arena.blocks.block[index] = NOVEA_NULL;
		uint8_t *buffer = (uint8_t *)malloc((size_t)(mem_size * sizeof(uint8_t)));

		if (!buffer)
		{
			if (index == 0)
			{
				free(novea_arena.blocks.block);
				novea_arena.blocks.block = NOVEA_NULL;
				novea_arena.blocks.count = 0;
				return 0;
			}
			// 一般是原地缩容, 没事
			//NOVEA_MEM_BLOCK *block_buffer = (NOVEA_MEM_BLOCK *)realloc(novea_arena.blocks.block, (size_t)(index * sizeof(NOVEA_MEM_BLOCK)));
			//if (block_buffer)
			//	novea_arena.blocks.block = block_buffer;
			novea_arena.blocks.count = index;
			return novea_arena.blocks.count;
		}

		novea_arena.blocks.block[index] = buffer;
	}
	novea_arena.blocks.count = block_count;
	return block_count;
}

//申请销毁内存池
extern NOVEA_INFO noveaArenaRelease()
{
	if (!novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaRelease] Please call noveaArenaApply\n");
		return NOVEA_INFO_WARNING;
	}
	novea_apply = false;
	for (unsigned int index = 0; index < novea_arena.blocks.count; ++index)
		free(novea_arena.blocks.block[index]);
	free(novea_arena.blocks.block);
	novea_arena.blocks.block = NOVEA_NULL;
	novea_arena.blocks.mem_size = 0;
	novea_arena.blocks.count = 0;
	return NOVEA_INFO_SUCCESS;
}

//保存数据
extern NOVEA_INFO noveaArenaMemSave(const char* name)
{
	/*
	* 保存文件数据结构
	* uint16_t block数量
	* uint32_t mem大小
	* uint32_t 申请表数量
	* uint32_t 申请表 * n
	* 块内容 * n
	*/
	if (!novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaMemSave] Please call noveaArenaApply\n");
		return NOVEA_INFO_WARNING;
	}
	FILE* fp = fopen(name, "wb");
	if (!fp)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaMemSave] Failed to create file[%s]\n", name);
		return NOVEA_INFO_WARNING;
	}
	fwrite(&novea_arena.blocks.count, sizeof(uint16_t), 1, fp);
	fwrite(&novea_arena.blocks.mem_size, sizeof(uint32_t), 1, fp);
	fwrite(&novea_arena.records.count, sizeof(uint32_t), 1, fp);

	for (unsigned int index = 0; index < novea_arena.records.count; ++index)
		fwrite(novea_arena.records.record, sizeof(NOVEA_RECORD), 1, fp);

	for (unsigned int index = 0; index < novea_arena.blocks.count; ++index)
		fwrite(novea_arena.blocks.block[index], sizeof(uint8_t) * novea_arena.blocks.mem_size, 1, fp);
	fclose(fp);
	return NOVEA_INFO_SUCCESS;
}

extern NOVEA_INFO noveaArenaMemLoad(const char* name)
{
	FILE* fp = fopen(name, "rb");
	uint16_t block_count = 0;
	uint32_t mem_size = 0,
		rocord_count = 0;

	fread(&block_count, sizeof(uint16_t), 1, fp);
	fread(&mem_size, sizeof(uint32_t), 1, fp);
	fread(&rocord_count, sizeof(uint32_t), 1, fp);
	block_count = noveaArenaApply(mem_size, block_count);
	printf("\033[97mInfo\033[0m | [noveaArenaMemLoad] Load mem of %d", block_count);
	if (!block_count)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaMemLoad] Failed to load mem of %d", block_count);
		noveaArenaRelease();
		return NOVEA_INFO_WARNING;
	}

	//填充申请表
	{
		NOVEA_RECORD* buffer = (NOVEA_RECORD*)malloc(sizeof(NOVEA_RECORD) * rocord_count);
		if (!buffer)
		{
			printf("\033[93mWarning\033[0m | [noveaArenaMemLoad] rocord malloc failed");
			noveaArenaRelease();
			return NOVEA_INFO_WARNING;
		}
		novea_arena.records.count = rocord_count;
		novea_arena.records.record = buffer;
	}
	
	//填充缓冲区
	for (uint32_t index = 0; index < novea_arena.blocks.count; ++index)
		fwrite(&novea_arena.blocks.block[index], sizeof(uint8_t) * novea_arena.blocks.mem_size, 1, fp);

	fclose(fp);
	return NOVEA_INFO_SUCCESS;
}