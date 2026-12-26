#ifndef NOVEA_VECTOR_H
#define NOVEA_VECTOR_H

#include"novea_type.h"

/*
* x.y.z
* x 大版本
* y 更新
* z 修复问题,重构
* 不稳定版为-后缀
* core.h
* 0.0.0  2026.12.26 创建项目文件
* 1.0.0  2026.12.26 完成项目基本功能
*/

typedef struct
{
	float* vector;			//具体数值
	unsigned int dim;		//维度
}NOVEA_VECTOR;

/*
* 函數 noveaVectorInit
* 作用 初始化向量
* 使用方法
* noveaVectorInit(vector, arr, 2);
*/
extern NOVEA_INFO noveaVectorInit(NOVEA_VECTOR* vector, float* num, unsigned int num_size);

/*
* 函數 noveaVectorFree
* 作用 释放向量
* 使用方法
* noveaVectorFree(vector);
*/
extern NOVEA_INFO noveaVectorFree(NOVEA_VECTOR* vector);

/*
* 函數 noveaVectorDim
* 作用 返回向量的维度（元素个数）
* 使用方法
* unsigned int dim = noveaVectorDim(&vector);
*/
extern unsigned int noveaVectorDim(NOVEA_VECTOR* vector);

/*
* 函數 noveaVectorGet
* 作用 获取向量中指定维度的元素值（维度从1开始计数），若维度越界则返回0.f
* 使用方法
* float val = noveaVectorGet(&vector, 2);   // 获取第2个元素
*/
extern float noveaVectorGet(NOVEA_VECTOR* vector, unsigned int dim);

/*
* 函數 noveaVectorSetDim
* 作用 重新设置向量的维度（只能扩容，不能缩容），新增维度自动初始化为0
* 使用方法
* noveaVectorSetDim(&vector, 5);   // 将向量扩容到5维
*/
extern NOVEA_INFO noveaVectorSetDim(NOVEA_VECTOR* vector, unsigned int dim);

/*
* 函數 noveaVectorSetEle
* 作用 设置向量中指定维度的值，若维度超出当前范围则自动扩容
* 使用方法
* noveaVectorSetEle(&vector, 3, 9.9f);   // 将第3维设为9.9
*/
extern bool noveaVectorSetEle(NOVEA_VECTOR* vector, unsigned int dim, float num);

/*
* 函數 noveaVectorNorm
* 作用 计算向量的L2范数（模长），若向量为空或空指针则返回-1.f
* 使用方法
* float length = noveaVectorNorm(&vector);
*/
extern float noveaVectorNorm(NOVEA_VECTOR* vector);

/*
* 函數 noveaVectorNormSize
* 作用 将输入向量归一化为单位向量，结果输出到vector_out中（自动管理内存）
* 使用方法
* noveaVectorNormSize(&out, &in);
*/
extern NOVEA_INFO noveaVectorNormSize(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector);

/*
* 函數 noveaVectorAdd
* 作用 向量加法：vector_out = vector_1 + vector_2，结果维度自动取两者最大值，短向量缺失部分视为0
* 使用方法
* noveaVectorAdd(&result, &v1, &v2);
*/
extern NOVEA_INFO noveaVectorAdd(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2);

/*
* 函數 noveaVectorSub
* 作用 向量减法：vector_out = vector_1 - vector_2，结果维度自动取两者最大值，短向量缺失部分视为0
* 使用方法
* noveaVectorSub(&result, &v1, &v2);
*/
extern NOVEA_INFO noveaVectorSub(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2);

/*
* 函數 noveaVectorScale
* 作用 向量的数乘：vector_out = vector * num，维度保持不变
* 使用方法
* noveaVectorScale(&result, &v, 2.5f);
*/
extern NOVEA_INFO noveaVectorScale(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector, float num);

/*
* 函數 noveaVectorHadamard
* 作用 哈达玛积（逐元素相乘）：vector_out[i] = vector_1[i] * vector_2[i]，结果维度取最大值，短向量缺失部分视为0
* 使用方法
* noveaVectorHadamard(&result, &v1, &v2);
*/
extern NOVEA_INFO noveaVectorHadamard(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2);

/*
* 函數 noveaVectorDot
* 作用 计算两个向量的点积（内积），只计算共同维度部分，短向量的溢出部分忽略
* 使用方法
* float dot = noveaVectorDot(&v1, &v2);
*/
extern float noveaVectorDot(NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2);

/*
* 函數 noveaVectorCopy
* 作用 复制向量，返回新分配的向量指针
* 使用方法
* NOVEA_VECTOR* copy = noveaVectorCopy(&v1);
*/
extern NOVEA_VECTOR noveaVectorCopy(NOVEA_VECTOR* vector);

#endif // !NOVEA_VECTOR_H
