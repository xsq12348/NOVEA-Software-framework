#include "novea_arena.h"

typedef struct
{
	uint32_t paragraph; //使用的段起点
	uint32_t offect; //偏移
}NOVEA_MEM_PARAGRAPH; //内存段

//内存块
typedef struct NOVEA_MEM_BLOCK
{
	struct
	{
		NOVEA_MEM_PARAGRAPH* paragraph; //内存段
		uint32_t size; //数量
	}records; //段记录
	uint32_t mem_size; //大小
	uint8_t *mem; //内容
}NOVEA_MEM_BLOCK;

typedef struct
{
	uint32_t paragraph; //使用的段起点
	uint32_t size; //总数
	uint16_t block_index; //内存块索引
}NOVEA_MEM_PARAGRAPH_HAS; //申请拥有的段

//申请记录的总内存
typedef struct
{
	uint64_t handle; //句柄
	struct
	{
		NOVEA_MEM_PARAGRAPH_HAS* block_paragraph; //使用了哪个段, 注意, 可能重复出现多个块, 但段唯一
		uint32_t count; //段的数量
	}mem; //使用的内存
	uint32_t size; //大小
}NOVEA_RECORD;

//区域内存分配器（Chunked Arena Allocator / Bump Allocator）
typedef struct
{
	struct
	{
		NOVEA_MEM_BLOCK* block; //内存块
		uint16_t size; //数量
	}blocks; //内存块
	
	struct
	{
		NOVEA_RECORD* record; //申请表
		uint32_t size; //数量
		uint32_t capacity; // 容量
	}records; //申请记录	
}NOVEA_ARENA;

static NOVEA_ARENA novea_arena;

//申请初始内存池
//返回实际申请到的内存块数量
extern uint16_t noveaArenaApply(
	uint32_t mem_size, //块大小
	uint16_t block_count) //块数量
{
	{
		NOVEA_MEM_BLOCK* buffer = (NOVEA_MEM_BLOCK*)malloc((size_t)(block_count * sizeof(NOVEA_MEM_BLOCK)));
		if(!buffer)
			return 0;
		novea_arena.blocks.block = buffer;
	}

	for(unsigned int index = 0; index < block_count; ++index)
	{
		uint8_t* buffer = (uint8_t*)malloc((size_t)(mem_size * sizeof(uint8_t)));
		novea_arena.blocks.block.mem_size = mem_size;
		
		if(!buffer)
		{
			//一般是原地缩容, 没事
			NOVEA_MEM_BLOCK* block_buffer = (NOVEA_MEM_BLOCK*)realloc(novea_arena.blocks.block, (size_t)(index * sizeof(NOVEA_MEM_BLOCK)));
			novea_arena.blocks.block = block_buffer;
			novea_arena.blocks.size = index;
			return index;			
		}
		
		novea_arena.blocks.block.mem = buffer;
		novea_arena.blocks.block.records.paragraph = 0;
		novea_arena.blocks.block.records.size = 0;
	}	
	novea_arena.blocks.size = block_size;
	return block_size;
}
