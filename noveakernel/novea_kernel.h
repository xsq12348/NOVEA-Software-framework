#ifndef NOVEA_CORE_H
#define NOVEA_CORE_H
#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 4996)

#include"novea_type.h"

/*
* x.y.z
* x 大版本
* y 更新
* z 修复问题,重构
* 不稳定版为-后缀
* core.h
* 0.0.1  2026.11.29 创建内核基础框架
* 0.0.1  2026.12.13 完成任务调度全流程分发与运行
* 0.0.1  2026.12.21 完成任务注册、调整任务数据结构并补全公开函数
* 0.0.1  2026.12.23 删除 noveaOwnerRegister/noveaOwnerUnegister，统一所有者接口
* 0.1.0  2026.12.25 完成任务包游标调度、IDLE/WAIT 状态分离和线程退出同步
* 0.1.1  2026.12.25 补充所有者注册回调、生命周期及边界处理
* 1.0.0  2026.12.25 内核任务调度第一版完成，发布 1.0.0
* 1.0.1  2026.12.26 处理微不足道的线程句柄泄露问题
* 1.1.0- 2026.12.26 优化了内部的逻辑,可能导致不稳定,但实测下来没有发现不稳定的情况
*                   性能上,1.0.0的问题在于WinAPI的Sleep完全不稳定
*                     实测下来最小睡眠时间是约16ms,如果使用SDL的睡眠函数或者其他更精确的睡眠函数会更好
*                   因此1.0内核标准速度(轻负载)实际上是每秒31~32轮
*                   内部Sleep已经去除,现在1.1版本的标准速度已经无法计算了,准确来说您的CPU能跑多快就有多快
*                   不过对于调度内核来说,只要相对顺序正确就有意义
*					noveaTaskPrint 修正名字为 noveaKernelTaskPrint
* 1.2.0 2026.12.26 新添加了函数noveaKernelVsn, 用于版本号
*/

/*
	typedef enum
	{
		NOVEA_CORE_MESSAGE_TYPE_NULL = 0, //空
		NOVEA_CORE_MESSAGE_TYPE_REG, //注册函数
		NOVEA_CORE_MESSAGE_TYPE_WAIT, //申请暂停
		NOVEA_CORE_MESSAGE_TYPE_OVER, //申请结束
	}NOVEA_CORE_MESSAGE_TYPE;

	typedef struct
	{
		NOVEA_CORE_MESSAGE_TYPE type; //消息类型
		void* data; //附加数据
	}NOVEA_CORE_MESSAGE;
*/
/*
[1]
	概述
	core 是NOVEA项目的内核调度模块,管理主线程和若干所有者(owner),
	并在每一帧按任务包调度用户注册的任务

[2]	内部行为
		生命周期
			NOVEA_STAGE_NULL     初始/未初始化
			NOVEA_STAGE_START    noveaKernelInit 期间,允许在 OwnerRegister 中注册所有者
			NOVEA_STAGE_STARTEND Init 完成,等待 noveaKernelRun
			NOVEA_STAGE_RUN      noveaKernelRun 运行中
			NOVEA_STAGE_RUNEND   noveaKernelRun 结束,等待 noveaKernelOver
			NOVEA_STAGE_OVER     noveaKernelOver 中,等待所有所有者退出并释放
			NOVEA_STAGE_END      已结束,可以再次调用 noveaKernelInit

[3]	外部行为
		[3.1] 所有者(owner)
			0 号所有者由 noveaKernelInit 自动创建,固定在主线程执行任务
			用户在 noveaKernelInit 的 OwnerRegister 回调中调用 noveaKernelOwnerApply(false) 注册其他所有者
			用户注册的所有者从 1 号开始,任务中的 thread_id 对应所有者编号
			不存在的所有者编号将交由主所有者处理

		[3.2] 任务注册
			用户只能在 noveaKernelRun 的 TaskRegister 回调中调用 noveaKernelTaskRegister
			每帧注册的任务会按注册顺序追加到当前帧任务链表

		[3.3] 任务执行
			同一所有者的任务按注册顺序执行,不同所有者的任务并行执行
			任务函数 fun(data) 返回非 0 时,才会继续调用 fun_copy(data)
			任务函数返回 0 时,不调用 fun_copy

[4]	公开函数标准行为
		[4.1] noveaKernelInit
				初始化 内核
				成功后进入 STARTEND 阶段
				必须在最开始调用

		[4.2] noveaKernelRun
				只允许在 Init 之后调用
				切换为 RUN 阶段
				每帧调用 TaskRegister 注册任务,执行任务链表,释放任务节点
				窗口关闭或阶段离开 RUN 后,主所有者置 STOP,进入 RUNEND

		[4.3] noveaKernelOver
				只允许在 Run 之后调用
				切换为 OVER 阶段

		[4.4] noveaKernelOwnerApply
				get_len 为 true 时返回当前所有者总数,任何阶段都可以查询
				get_len 为 false 时:
					START 阶段: 在 OwnerRegister 回调中注册新所有者,返回新的所有者总数
					OVER 阶段: 释放所有所有者并清零
					RUN 阶段: 不注册,返回当前所有者总数
					其他阶段: 不注册\
				用户注册所有者必须在 noveaKernelInit 的 OwnerRegister 回调中进行

		[4.5] noveaKernelTaskRegister
				如果thread_id fun fun_copy均空,则被视为wait
				thread_id: 目标所有者编号,0 为主线程, 超过当前所有者总数时归到 0
				fun: 主任务函数
				fun_copy: 副任务函数,可为 NULL
				round: 当前任务包的执行次数,保证至少执行一次
				next_task: 为 true 时,当前任务作为下一个任务包的起点
				data: 用户数据指针,内核不负责释放
				只能在 noveaKernelRun 的 TaskRegister 回调中调用

		[4.6] noveaKernelTaskPrint
				打印当前帧任务链表信息,仅用于调试

		[4.7] noveaKernelVsn
              向标准输出打印形如 "NOVEA KERNEL | x,y,z" 的版本信息
              将三个分量打包为一个 32 位无符号整数返回：
                (z << 16) | (y << 8) | x


[5] 任务分配
		假定注册顺序
			a1 a2 a3 a4(next_task) a5 b1 b2 wait b3 c1 c2 b4 wait a6
		
		翻译成上述则是
			{A:[a1, a2, a3; a4, a5] B:[b1, b2]} {B:[b3, b4] C:[c1, c2]} {A:[a6]}
			大括号内部组都是并行,一个大括号称为一个任务包
			大括号之间串行
			方括号内部称为任务组,由分号切割
				A:[a1, a2, a3; a4, a5]的语义是
				执行a1的round次轮
					a1 a2 a3执行round轮
					a4 a5执行round轮
[6]	使用步骤
		1, 编写 OwnerRegister 并在其中调用 noveaKernelOwnerApply(false) 注册子所有者
		2, 调用 noveaKernelInit(..., OwnerRegister)
		3, 编写 TaskRegister 并在其中调用 noveaKernelTaskRegister 注册任务
		4, 调用 noveaKernelRun(TaskRegister),它会阻塞运行主循环直到窗口关闭
		5, 调用 noveaKernelOver() 释放所有者和窗口资源

[7]	注意事项
		noveaKernelOwnerApply(false) 用于注册所有者,只能写在 noveaKernelInit 的 OwnerRegister 回调里
		noveaKernelTaskRegister 只能写在 noveaKernelRun 的 TaskRegister 回调里
		任务函数应尽量短,不要在任务中长时间阻塞,否则会卡住对应所有者
		fun / fun_copy / data 指向的资源由用户自己管理生命周期
		round 定义在任务包首任务上,重复执行的是整个任务包,不要每个任务重复设置
		noveaKernelOver 后可以重新 noveaKernelInit,但用户侧数据需要自行清理

[8] 退出内核
		您只需在TaskRegister调用noveaKernelDead即可
*/

//游戏初始化函数
extern NOVEA_INFO noveaKernelInit(int (*OwnerRegister)()); //所有者注册

//游戏运行函数
extern NOVEA_INFO noveaKernelRun(int(*TaskRegister)());

//游戏结束函数
extern NOVEA_INFO noveaKernelOver();

//注册任务
extern NOVEA_INFO noveaKernelTaskRegister(unsigned int thread_id,  //函数分配的线程id,默认0为主线程,1为第一个子线程,2为第二个子线程,以此类推
	int (*fun)(void*), //主函数节点
	int (*fun_copy)(void*), //副函数节点
	unsigned int round, //运行次数
	bool next_task, //是否开启下一组
	void* data); //附加数据

//结束内核
extern NOVEA_INFO noveaKernelDead();

//打印目前注册的任务
extern NOVEA_INFO noveaKernelTaskPrint();

//外部申请所有者
//返回新的总数,表示注册成功对象,如果返回0,则表示注册失败
//如果get_len为true,则返回当前所有者总数
//必须在指定回调函数入口OwnerRegister注册
//内部行为: 如果是结束,则将总数改写为0,释放所有者并返回0
extern NOVEA_INFO noveaKernelOwnerApply(bool get_len);

//返回版本号
extern unsigned int noveaKernelVsn();

#endif // !NOVEA_CORE_H
