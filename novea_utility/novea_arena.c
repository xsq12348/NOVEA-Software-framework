#include "novea_arena.h"

typedef struct
{
	uint32_t paragraph; // 使用的段起点
	uint32_t offect;	// 偏移
} NOVEA_MEM_PARAGRAPH;	// 内存段

// 内存块
typedef struct NOVEA_MEM_BLOCK
{
	struct
	{
		NOVEA_MEM_PARAGRAPH *paragraph; // 内存段
		uint32_t size;					// 数量
	} records;							// 段记录
	uint8_t *mem;						// 内容
} NOVEA_MEM_BLOCK;

typedef struct
{
	uint32_t paragraph;	   // 使用的段起点
	uint32_t size;		   // 总数
	uint16_t block_index;  // 内存块索引
} NOVEA_MEM_PARAGRAPH_HAS; // 申请拥有的段

// 申请记录的总内存
typedef struct
{
	uint64_t handle; // 句柄
	struct
	{
		NOVEA_MEM_PARAGRAPH_HAS *block_paragraph; // 使用了哪个段, 注意, 可能重复出现多个块, 但段唯一
		uint32_t count;							  // 段的数量
	} mem;										  // 使用的内存
	uint32_t size;								  // 大小
} NOVEA_RECORD;

// 区域内存分配器（Chunked Arena Allocator / Bump Allocator）
typedef struct
{
	struct
	{
		uint32_t mem_size;		// 大小
		NOVEA_MEM_BLOCK *block; // 内存块
		uint16_t size;			// 数量
	} blocks;					// 内存块

	struct
	{
		NOVEA_RECORD *record; // 申请表
		uint32_t size;		  // 数量
		uint32_t capacity;	  // 容量
	} records;				  // 申请记录
} NOVEA_ARENA;

static NOVEA_ARENA novea_arena; // 内存库
static bool novea_apply;		// 内存分配开关

// 申请初始内存池
// 返回实际申请到的内存块数量
extern uint16_t noveaArenaApply(
	uint32_t mem_size,	  // 块大小
	uint16_t block_count) // 块数量
{
	if (novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaApply] Please don't call noveaArenaApply repeatedly\n");
		return 0;
	}
	novea_apply = true;
	novea_arena.blocks.mem_size = mem_size;
	block_count = noveaArenaAdd(block_count);
	if(!block_count)
		novea_apply = false;
	return block_count;
}

// 输出内存状态
extern NOVEA_INFO noveaArenaOutput()
{
	if (!novea_arena.blocks.size)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaOutput] NO Block\n");
		return NOVEA_INFO_WARNING;
	}
	for (unsigned int index = 0; index < novea_arena.blocks.size; ++index)
	{
		printf("block mem[%d]\n", index);
		for (unsigned int index_2 = 0; index_2 < novea_arena.blocks.mem_size; ++index_2)
		{
			//novea_arena.blocks.block[index].mem[index_2] = rand() % 255; //测试数据
			if ((char)novea_arena.blocks.block[index].mem[index_2] > 0)
				printf("\033[91m▌\033[0m");
			else if ((char)novea_arena.blocks.block[index].mem[index_2] < 0)
				printf("\033[93m▌\033[0m");
			else
				printf("\033[94m▌\033[0m");
		}
		printf("\n");
	}
	return NOVEA_INFO_SUCCESS;
}

// 申请更多的块, 只能多不能少, 返回块的数量
extern uint16_t noveaArenaAdd(uint16_t block_count)
{
	if (!novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaAdd] Please call noveaArenaApply\n");
		return 0;
	}

	uint32_t mem_size = novea_arena.blocks.mem_size;
	block_count += novea_arena.blocks.size;
	{
		NOVEA_MEM_BLOCK *buffer = (NOVEA_MEM_BLOCK *)realloc(novea_arena.blocks.block, (size_t)(block_count * sizeof(NOVEA_MEM_BLOCK)));
		if (!buffer)
			return 0;
		novea_arena.blocks.block = buffer;
	}

	for (unsigned int index = novea_arena.blocks.size; index < block_count; ++index)
	{
		uint8_t *buffer = (uint8_t *)malloc((size_t)(mem_size * sizeof(uint8_t)));

		if (!buffer)
		{
			if (index == 0)
			{
				free(novea_arena.blocks.block);
				novea_arena.blocks.block = NOVEA_NULL;
				novea_arena.blocks.size = 0;
				return 0;
			}
			// 一般是原地缩容, 没事
			NOVEA_MEM_BLOCK *block_buffer = (NOVEA_MEM_BLOCK *)realloc(novea_arena.blocks.block, (size_t)(index * sizeof(NOVEA_MEM_BLOCK)));
			if (block_buffer)
				novea_arena.blocks.block = block_buffer;
			novea_arena.blocks.size = index;
			return novea_arena.blocks.size;
		}

		novea_arena.blocks.block[index].mem = buffer;
		novea_arena.blocks.block[index].records.paragraph = NOVEA_NULL;
		novea_arena.blocks.block[index].records.size = 0;
	}
	novea_arena.blocks.size = block_count;
	return block_count;
}

// 申请销毁内存池
extern NOVEA_INFO noveaArenaRelease()
{
	if (!novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaRelease] Please call noveaArenaApply\n");
		return NOVEA_INFO_WARNING;
	}
	novea_apply = false;
	for (unsigned int index = 0; index < novea_arena.blocks.size; ++index)
	{
		free(novea_arena.blocks.block[index].mem);
		free(novea_arena.blocks.block[index].records.paragraph);
	}
	free(novea_arena.blocks.block);
	novea_arena.blocks.block = NOVEA_NULL;
	novea_arena.blocks.mem_size = 0;
	novea_arena.blocks.size = 0;
	return NOVEA_INFO_SUCCESS;
}

//保存数据
extern NOVEA_INFO noveaArenaMemSave(const char* name)
{
	if (!novea_apply)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaMemSave] Please call noveaArenaApply\n");
		return NOVEA_INFO_WARNING;
	}
	FILE* fp = fopen(name, "wb");
	if(!fp)
	{
		printf("\033[93mWarning\033[0m | [noveaArenaMemSave] Failed to create file[%s]\n", name);
		return NOVEA_INFO_WARNING;
	}
	fwrite(&novea_arena.blocks.size, sizeof(uint16_t), 1, fp);
	fwrite(&novea_arena.blocks.mem_size, sizeof(uint32_t), 1, fp);	
	for(unsigned int index = 0; index < novea_arena.blocks.size; ++index)
	{
		uint32_t size = novea_arena.blocks.block[index].records.size;
		fwrite(&size, sizeof(uint32_t), 1, fp);
		for(unsigned int index_2 = 0; index_2 < size; ++index_2)
			fwrite(&novea_arena.blocks.block[index].records.paragraph[index_2], sizeof(NOVEA_MEM_PARAGRAPH), 1, fp);
		fwrite(novea_arena.blocks.block[index].mem, sizeof(uint8_t) * novea_arena.blocks.mem_size, 1, fp);
	}
	fclose(fp);
	return NOVEA_INFO_SUCCESS;
}

