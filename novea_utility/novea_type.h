#ifndef NOVEA_TYPE_H
#define NOVEA_TYPE_H

#define _CRT_SECURE_NO_WARNINGS

#include<stdio.h> //文件/数据流操作
#include<stdlib.h> //内存分配/杂项工具
#include<string.h> //内存块操作
#include<stdarg.h> //可变参数列表
#include<assert.h> //断言
#include<stdint.h> //更多数据类型
#include<time.h> //时间
#include<math.h> //数学函数
#include <inttypes.h> //C99 定宽整数格式宏头文件
#include<locale.h> //描述格式

#define bool  _Bool
#define true  (1) //真
#define false (0) //假
#define NOVEA_NULL (0) //空
#define NOVEA_TRUE (1) //真
#define NOVEA_FALSE (0) //假	
#define NOVEA_BOOL_CONVERT(novea_bool) (!!(novea_bool)) //布尔值转换
#define NOVEA_STR(str) ""#str //转换字符串
#define NOVEA_CODE_ON if(1) //代码块开启
#define NOVEA_CODE_OFF if(0) //代码块关闭

typedef unsigned char NOVEA_BOOL;

/*
* NOVEA_INFO
*  用于提示信息,或当作函数返回值
* 修改于
*  2026-11-12 00:05 创建枚举
*  2026-12-25 22:56 修改枚举值
*/
typedef enum
{
	NOVEA_INFO_SUCCESS = 0, //成功
	NOVEA_INFO_ERROR = -1, //错误
	NOVEA_INFO_ERROR_AVERAGE = -2, //一般错误
	NOVEA_INFO_ERROR_SERIOUS = -3, //严重错误
	NOVEA_INFO_ERROR_FATAL = -4, //致命错误
	NOVEA_INFO_WARNING = -5, //警告
	//NOVEA_INFO, //信息
	NOVEA_INFO_PROMPT = -6, //提示
	NOVEA_INFO_MEM_QUESTION = -7, //内存问题
	NOVEA_INFO_MEM_INS = -8, //内存不足
	NOVEA_INFO_PLACEHOLDER = -9, //占位符
}NOVEA_INFO;

#endif
