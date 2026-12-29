#ifndef NOVEA_ARENA_H
#define NOVEA_ARENA_H
#include "novea_type.h"

/*
* x.y.z
* x 大版本
* y 更新
* z 修复问题,重构
* 不稳定版为-后缀
* 0.0.0  2026.12.29 创建项目文件
*/

typedef struct
{
	uint32_t handle; //申请到的句柄
	uint32_t mem_size;//申请到的大小
}NOVEA_MEM_ARENA;

//申请初始内存池
//返回实际申请到的内存块数量
extern uint16_t noveaArenaApply(
	uint32_t mem_size, //块大小
	uint16_t block_size); //块数量

//申请更多的块, 只能多不能少
extern NOVEA_INFO noveaArenaApply(uint64_t block_size);

//申请销毁内存池
extern NOVEA_INFO noveaArenaRelease(uint64_t mem_size);
#endif
