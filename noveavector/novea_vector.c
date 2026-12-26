#include"novea_vector.h"
#include<math.h>

#define noveaMin min
#define noveaMax max

//初始化
extern NOVEA_INFO noveaVectorInit(NOVEA_VECTOR* vector, float* num, unsigned int num_size)
{
	if (!vector)
		return NOVEA_INFO_WARNING;

	//如果已有数据,那么不分配
	//同时如果已有数据,那必然有维度
	//这里就不检查维度了
	if (!vector->vector)
	{
		float* buffer = (float*)realloc(vector->vector, (size_t)(sizeof(float) * num_size));
		if (!buffer)
		{
			assert(false);
			return NOVEA_INFO_MEM_INS;
		}

		vector->vector = buffer;
	}

	for (unsigned int index = 0; index < num_size; ++index)
		vector->vector[index] = num[index];
	vector->dim = num_size;
		return NOVEA_INFO_SUCCESS;
}

//初始化
extern NOVEA_INFO noveaVectorFree(NOVEA_VECTOR* vector)
{
	if (!vector)
		return NOVEA_INFO_WARNING;

	vector->dim = 0;
	free(vector->vector);
	vector->vector = (float*)NOVEA_NULL;
	return NOVEA_INFO_SUCCESS;
}

//返回维度
extern unsigned int noveaVectorDim(NOVEA_VECTOR* vector)
{
	if (!vector)
		return 0;
	return vector->dim;
}

//获取元素
extern float noveaVectorGet(NOVEA_VECTOR* vector, unsigned int dim)
{
	//在高维度下, 值为0
	if (!vector || !dim || dim > vector->dim)
		return 0.f;
	else
		return vector->vector[dim - 1];
}

//扩容维度
extern NOVEA_INFO noveaVectorSetDim(NOVEA_VECTOR* vector, unsigned int dim)
{
	if (!vector || !dim)
		return NOVEA_INFO_WARNING;

	if (dim > vector->dim)
	{
		float* buffer = (float*)realloc(vector->vector, (size_t)(sizeof(float) * dim));
		if (!buffer)
		{
			assert(false);
			return NOVEA_INFO_MEM_INS;
		}

		vector->vector = buffer;
		memset(vector->vector + vector->dim, 0, (dim - vector->dim) * sizeof(float));
		vector->dim = dim;
	}
	return NOVEA_INFO_SUCCESS;
}

//设置元素
extern bool noveaVectorSetEle(NOVEA_VECTOR* vector, unsigned int dim, float num)
{
	if (noveaVectorSetDim(vector, dim) != NOVEA_INFO_SUCCESS)
		return false;
	vector->vector[dim - 1] = num;
	return true;
}

//获取模长
extern float noveaVectorNorm(NOVEA_VECTOR* vector)
{
	if (!vector || !vector->dim)
		return -1.f;
	float
		norm = 1.f,
		scale = 0.0f;
	for (unsigned int index = 0; index < vector->dim; ++index)
		if (vector->vector[index] != 0.f)
		{
			float num = fabsf(vector->vector[index]);
			if (scale < num)
			{
				norm = 1.f + norm * (scale / num) * (scale / num);
				scale = num;
			}
			else
				norm = norm + (num / scale) * (num / scale);
		}
	return scale * sqrtf(norm);
}

//归一化为单位向量
extern NOVEA_INFO noveaVectorNormSize(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector)
{
	if (!vector || !vector_out || !vector->dim)
	{
		if (!vector)
			printf("[noveaVectorNormSize]函数 vector空指针错误\n");
		else
			if (!vector_out)
				printf("[noveaVectorNormSize]函数 vector_out空指针错误\n");
		assert(false);
		return NOVEA_INFO_ERROR;
	}

	{
		float norm = noveaVectorNorm(vector);

		if (norm < 0.f)
		{
			printf("[noveaVectorNormSize]函数 Norm异常\n");
			assert(false);
			return NOVEA_INFO_ERROR_SERIOUS;
		}
		if (vector_out->dim < vector->dim)
			if (noveaVectorSetDim(vector_out, vector->dim) != NOVEA_INFO_SUCCESS)
			{
				assert(false);
				return NOVEA_INFO_ERROR_SERIOUS;
			}

		for (unsigned int index = 0; index < vector->dim; ++index)
			vector_out->vector[index] = vector->vector[index] / norm;
	}
	return NOVEA_INFO_SUCCESS;
}

//数乘
extern NOVEA_INFO noveaVectorScale(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector, float num)
{
	if (!vector || !vector_out || !vector->dim)
	{
		if (!vector)
			printf("[noveaVectorScale]函数 vector空指针错误\n");
		else
			if (!vector_out)
				printf("[noveaVectorScale]函数 vector_out空指针错误\n");
		assert(false);
		return NOVEA_INFO_ERROR;
	}

	{
		if (vector_out->dim < vector->dim)
			if (noveaVectorSetDim(vector_out, vector->dim) != NOVEA_INFO_SUCCESS)
			{
				assert(false);
				return NOVEA_INFO_ERROR_SERIOUS;
			}

		for (unsigned int index = 0; index < vector->dim; ++index)
			vector_out->vector[index] = vector->vector[index] * num;
	}
	return NOVEA_INFO_SUCCESS;
}

//向量加法
extern NOVEA_INFO noveaVectorAdd(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2)
{
	if (!vector_1 || !vector_2 || !vector_out)
	{
		if (!vector_1)
			printf("[noveaVectorAdd]函数 vector_1空指针错误\n");
		else
			if (!vector_2)
				printf("[noveaVectorAdd]函数 vector_2空指针错误\n");
			else
				printf("[noveaVectorAdd]函数 vector_out空指针错误\n");
		assert(false);
		return NOVEA_INFO_ERROR;
	}

	{
		unsigned int
			dim_max = noveaMax(vector_1->dim, vector_2->dim),
			dim_min = noveaMin(vector_1->dim, vector_2->dim);
		if (vector_out->dim != dim_max)
			if (noveaVectorSetDim(vector_out, dim_max) != NOVEA_INFO_SUCCESS)
			{
				assert(false);
				return NOVEA_INFO_ERROR_SERIOUS;
			}

		for (unsigned int index = 0; index < dim_min; ++index)
			vector_out->vector[index] = vector_1->vector[index] + vector_2->vector[index];

		if (dim_max == dim_min)
			return NOVEA_INFO_SUCCESS;

		if (vector_1->dim > vector_2->dim)
			for (unsigned int index = dim_min; index < dim_max; ++index)
				vector_out->vector[index] = vector_1->vector[index];
		else
			for (unsigned int index = dim_min; index < dim_max; ++index)
				vector_out->vector[index] = vector_2->vector[index];
	}
	return NOVEA_INFO_SUCCESS;
}

//向量减法
extern NOVEA_INFO noveaVectorSub(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2)
{
	if (!vector_1 || !vector_2 || !vector_out)
	{
		if (!vector_1)
			printf("[noveaVectorSub]函数 vector_1空指针错误\n");
		else
			if (!vector_2)
				printf("[noveaVectorSub]函数 vector_2空指针错误\n");
			else
				printf("[noveaVectorSub]函数 vector_out空指针错误\n");
		assert(false);
		return NOVEA_INFO_ERROR;
	}

	{
		unsigned int
			dim_max = noveaMax(vector_1->dim, vector_2->dim),
			dim_min = noveaMin(vector_1->dim, vector_2->dim);
		if (vector_out->dim != dim_max)
			if (noveaVectorSetDim(vector_out, dim_max) != NOVEA_INFO_SUCCESS)
			{
				assert(false);
				return NOVEA_INFO_ERROR_SERIOUS;
			}

		for (unsigned int index = 0; index < dim_min; ++index)
			vector_out->vector[index] = vector_1->vector[index] - vector_2->vector[index];

		if (dim_max == dim_min)
			return NOVEA_INFO_SUCCESS;

		if (vector_1->dim > vector_2->dim)
			for (unsigned int index = dim_min; index < dim_max; ++index)
				vector_out->vector[index] = vector_1->vector[index];
		else
			for (unsigned int index = dim_min; index < dim_max; ++index)
				vector_out->vector[index] = -vector_2->vector[index];
	}
	return NOVEA_INFO_SUCCESS;
}

//哈达玛积
extern NOVEA_INFO noveaVectorHadamard(NOVEA_VECTOR* vector_out, NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2)
{
	if (!vector_1 || !vector_2 || !vector_out)
	{
		if (!vector_1)
			printf("[noveaVectorHadamard]函数 vector_1空指针错误\n");
		else
			if (!vector_2)
				printf("[noveaVectorHadamard]函数 vector_2空指针错误\n");
			else
				printf("[noveaVectorHadamard]函数 vector_out空指针错误\n");
		assert(false);
		return NOVEA_INFO_ERROR;
	}

	{
		unsigned int
			dim_max = noveaMax(vector_1->dim, vector_2->dim),
			dim_min = noveaMin(vector_1->dim, vector_2->dim);
		if (vector_out->dim != dim_max)
			if (noveaVectorSetDim(vector_out, dim_max) != NOVEA_INFO_SUCCESS)
			{
				assert(false);
				return NOVEA_INFO_ERROR_SERIOUS;
			}

		for (unsigned int index = 0; index < dim_min; ++index)
			vector_out->vector[index] = vector_1->vector[index] * vector_2->vector[index];
		if (dim_max > dim_min)
			memset(vector_out->vector + dim_min, 0, (dim_max - dim_min) * sizeof(float));
	}
	return NOVEA_INFO_SUCCESS;
}

//点积
extern float noveaVectorDot(NOVEA_VECTOR* vector_1, NOVEA_VECTOR* vector_2)
{
	if (!vector_1 || !vector_2)
	{
		//因为无法分清合法与非法,故报错
		if (!vector_1)
			printf("[noveaVectorDot]函数 vector_1为空指针\n");
		else
			printf("[noveaVectorDot]函数 vector_2为空指针\n");
		assert(false);
		return NOVEA_INFO_ERROR;
	}
	float dot = 0;
	if (!vector_1->dim || !vector_2->dim)
		return 0.f;
	{
		unsigned int dim_min = noveaMin(vector_1->dim, vector_2->dim);
		for (unsigned int index = 0; index < dim_min; ++index)
			dot += vector_1->vector[index] * vector_2->vector[index];
	}
	return dot;
}

extern NOVEA_VECTOR noveaVectorCopy(NOVEA_VECTOR* vector)
{
	NOVEA_VECTOR vector_out = { 0 };
	if (!vector || !vector->dim)
		return vector_out;
	vector_out.vector = (float*)malloc(vector->dim * sizeof(float));
	if (!vector_out.vector)
		return vector_out;
	vector_out.dim = vector->dim;
	memcpy(vector_out.vector, vector->vector, vector->dim * sizeof(float));
	return vector_out;
}
