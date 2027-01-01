#ifndef NOVEA_ARENA_H
#define NOVEA_ARENA_H
#include "novea_type.h"

#define NOVEA_MEM_BLOCK_MIN (1024 * sizeof(uint8_t)) //您修改这个是无用的,因为内部仍然保存了正确的宏副本

/*
* x.y.z
* x 大版本
* y 更新
* z 修复问题,重构
* 不稳定版为-后缀
* 0.0.0  2026.12.29 创建项目文件
* 0.0.0  2026.12.29 添加了
*                     noveaArenaRelease
*                     noveaArenaAdd
*                     noveaArenaOutput
*                     noveaArenaApply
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

//输出内存状态
extern NOVEA_INFO noveaArenaOutput();

//申请更多的块, 只能多不能少, 返回块的数量
extern uint16_t noveaArenaAdd(uint16_t block_count);

//申请销毁内存池
extern NOVEA_INFO noveaArenaRelease();

//保存数据
extern NOVEA_INFO noveaArenaMemSave(const char* name);

//加载数据,此函数可以替代noveaArenaApply
extern NOVEA_INFO noveaArenaMemLoad(const char* name);

#endif
