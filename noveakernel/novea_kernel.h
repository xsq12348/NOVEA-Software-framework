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
* 0.0.1 2026.11.29 创建内核基础框架
* 0.0.1 2026.12.13 完成任务调度全流程分发与运行
* 0.0.1 2026.12.21 完成任务注册、调整任务数据结构并补全公开函数
* 0.0.1 2026.12.23 删除 noveaOwnerRegister/noveaOwnerUnegister，统一所有者接口
* 0.1.0 2026.12.25 完成任务包游标调度、IDLE/WAIT 状态分离和线程退出同步
* 0.1.1 2026.12.25 补充所有者注册回调、生命周期及边界处理
* 1.0.0 2026.12.25 内核任务调度第一版完成，发布 1.0.0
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

[2]
	内部行为
		生命周期
		[2.1]
			NOVEA_STAGE_NULL     初始/未初始化
		[2.2]
			NOVEA_STAGE_START    noveaKernelInit 期间,允许在 OwnerRegister 中注册所有者
		[2.3]
			NOVEA_STAGE_STARTEND Init 完成,等待 noveaKernelRun
		[2.4]
			NOVEA_STAGE_RUN      noveaKernelRun 运行中
		[2.5]
			NOVEA_STAGE_RUNEND   noveaKernelRun 结束,等待 noveaKernelOver
		[2.6]
			NOVEA_STAGE_OVER     noveaKernelOver 中,等待所有所有者退出并释放
		[2.7]
			NOVEA_STAGE_END      已结束,可以再次调用 noveaKernelInit

[3]
	外部行为
		[3.1] 所有者(owner)
			0 号所有者由 noveaKernelInit 自动创建,固定在主线程执行任务
			用户在 noveaKernelInit 的 OwnerRegister 回调中调用 noveaKernelOwnerApply(false) 注册其他所有者
			用户注册的所有者从 1 号开始,任务中的 thread_id 对应所有者编号
		[3.2] 任务注册
			用户只能在 noveaKernelRun 的 TaskRegister 回调中调用 noveaKernelTaskRegister
			每帧注册的任务会按注册顺序追加到当前帧任务链表
		[3.3] 任务执行
			同一所有者的任务按注册顺序执行,不同所有者的任务并行执行
			任务函数 fun(data) 返回非 0 时,才会继续调用 fun_copy(data)
			任务函数返回 0 时,不调用 fun_copy

[4]
	公开函数标准行为
		[4.1]
			int noveaKernelInit(const char* name, int x, int y, int w, int h, int (*OwnerRegister)())
				只允许在 NULL 或 END 阶段调用,否则返回 1
				初始化 内核
				自动创建 0 号主所有者,再调用 OwnerRegister(如果存在)
				成功后进入 STARTEND 阶段并返回 0
				返回值: 0 成功, 1 阶段不对, 2 glfwInit 失败, 3 窗口失败, 4 OpenGL 失败, 5 主所有者创建失败
		[4.2]
			int noveaKernelRun(int (*TaskRegister)())
				只允许在 STARTEND 阶段调用,否则返回 1
				切换为 RUN 阶段
				为 1..N-1 号所有者创建工作线程,0 号由主线程执行
				等待所有所有者进入 IDLE 后进入主循环
				每帧调用 TaskRegister 注册任务,执行任务链表,释放任务节点
				窗口关闭或阶段离开 RUN 后,主所有者置 STOP,进入 RUNEND 并返回 0
				返回值: 0 正常, 1 阶段不对, 6 创建线程失败
		[4.3]
			int noveaKernelOver()
				只允许在 RUNEND 阶段调用,否则返回 1
				切换为 OVER 阶段,等待所有所有者进入 STOP
				释放 novea_owner 并将所有者计数清零
				关闭 GLFW/SDL,进入 END 阶段并返回 0
		[4.4]
			int noveaKernelOwnerApply(bool get_len)
				get_len 为 true 时返回当前所有者总数,任何阶段都可以查询
				get_len 为 false 时:
					START 阶段: 在 OwnerRegister 回调中注册新所有者,返回新的所有者总数
					OVER 阶段: 释放所有所有者并清零,返回 0
					RUN 阶段: 不注册,返回当前所有者总数
					其他阶段: 不注册,返回 0
				用户注册所有者必须在 noveaKernelInit 的 OwnerRegister 回调中进行
		[4.5]
			int noveaKernelTaskRegister(unsigned int thread_id, int (*fun)(void*), int (*fun_copy)(void*), unsigned int round, bool next_task, void* data)
				thread_id: 目标所有者编号,0 为主线程;超过当前所有者总数时归到 0
				fun: 主任务函数
				fun_copy: 副任务函数,可为 NULL
				round: 当前任务包的执行次数
				next_task: 为 true 时,当前任务作为下一个任务包的起点
				data: 用户数据指针,内核不负责释放
				只能在 noveaKernelRun 的 TaskRegister 回调中调用,否则返回 3
				没有所有者时返回 2,内存分配失败返回 1,成功返回 0
		[4.6]
			int noveaTaskPrint()
				打印当前帧任务链表信息,仅用于调试,返回 0

[5]
	内部行为
		[5.1] 任务分配
			noveaFunAssign 按 owner_id 把任务分到各所有者的 tasks.task 数组
			遇到 noveaOwnerWait 时停止当前批次分配,进入同步流程
			同一个 owner 的任务数组可以包含多个任务包
		[5.2] 任务包与 round
			next_task 为 true 的任务属于下一个任务包,不是当前包成员
			每包按包首任务的 round 将整个任务包重复执行 round 次
			示例: a1, a2, a3, a4(next_task=true), a5
				包 1 为 [a1, a2, a3],包 2 为 [a4, a5],a4 不会被跳过
		[5.3] 所有者状态
			IDLE: 等待任务派发
			WORK: 正在执行任务
			WAIT: 本轮执行完毕,等待同步
			STOP: 线程退出
		[5.4] 同步流程
			每批任务开始前,主线程等所有所有者进入 IDLE
			主线程将 novea_owner_idle 置 false,放行工作线程
			主线程执行 0 号任务,工作线程执行各自任务
			主线程执行完进入 WAIT,等所有所有者都进入 WAIT
			将 novea_owner_idle 置 true,放行工作线程回到 IDLE
		[5.5] 线程退出
			管理器状态和 novea_owner_idle/novea_stage 都使用 volatile 修饰
			shared 状态读取都带阶段检查,窗口关闭后线程可以进入 STOP
			同步方式为轮询加 noveaSleep(1),不是原子变量或条件变量

[6]
	使用步骤
		[6.1]
			第一步: 编写 OwnerRegister 并在其中调用 noveaKernelOwnerApply(false) 注册子所有者
		[6.2]
			第二步: 调用 noveaKernelInit(..., OwnerRegister),确认返回 0
		[6.3]
			第三步: 编写 TaskRegister 并在其中调用 noveaKernelTaskRegister 注册任务
		[6.4]
			第四步: 调用 noveaKernelRun(TaskRegister),它会阻塞运行主循环直到窗口关闭
		[6.5]
			第五步: 调用 noveaKernelOver() 释放所有者和窗口资源

[7]
	注意事项
		[7.1]
			noveaKernelOwnerApply(false) 用于注册所有者,只能写在 noveaKernelInit 的 OwnerRegister 回调里
		[7.2]
			noveaKernelTaskRegister 只能写在 noveaKernelRun 的 TaskRegister 回调里
		[7.3]
			任务函数应尽量短,不要在任务中长时间阻塞,否则会卡住对应所有者
		[7.4]
			fun / fun_copy / data 指向的资源由用户自己管理生命周期
		[7.5]
			round 定义在任务包首任务上,重复执行的是整个任务包,不要每个任务重复设置
		[7.6]
			noveaKernelOver 后可以重新 noveaKernelInit,但用户侧数据需要自行清理
*/

//游戏初始化函数
extern NOVEA_INFO noveaKernelInit(const char* name, //名字
	int x, int y, //坐标,如果任意一个参数为负数,那么设置为置中
	int w, int h,//大小,如果任意一个参数小于等于0,那么设置为全屏
	int (*OwnerRegister)()); //所有者注册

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
extern NOVEA_INFO noveaTaskPrint();

//外部申请所有者
//返回新的总数,表示注册成功对象,如果返回0,则表示注册失败
//如果get_len为true,则返回当前所有者总数
//必须在指定回调函数入口OwnerRegister注册
//内部行为: 如果是结束,则将总数改写为0,释放所有者并返回0
extern NOVEA_INFO noveaKernelOwnerApply(bool get_len);

#endif // !NOVEA_CORE_H
