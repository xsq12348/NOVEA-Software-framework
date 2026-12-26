#include"novea_kernel.h"
#include<Windows.h> //系统工具包,如果您不需要,那么可以换成其他的

//核心状态
typedef enum
{
	NOVEA_STAGE_NULL,
	NOVEA_STAGE_START,
	NOVEA_STAGE_STARTEND,
	NOVEA_STAGE_RUN,
	NOVEA_STAGE_RUNEND,
	NOVEA_STAGE_OVER,
	NOVEA_STAGE_END,
}NOVEA_STAGE;

typedef enum
{
	NOVEA_OWNER_STATE_NOST = 0, //线程未启用
	NOVEA_OWNER_STATE_IDLE, //空闲状态
	NOVEA_OWNER_STATE_WORK, //工作状态
	NOVEA_OWNER_STATE_WAIT, //完毕状态
	NOVEA_OWNER_STATE_STOP, //线程退出
}NOVEA_OWNER_STATE;

typedef struct
{
	int (*fun)(void*); //主节点函数指针,如果返回值为真,则执行副函数节点,如果返回值为假,则继续执行下一个主函数节点
	int (*fun_copy)(void*); //副函数节点
	unsigned int round; //执行次数
	void* data; //数据
	bool next_task; //是否开启下一个任务包
	//为假：当前任务加入当前任务包，与包内其他任务并列调度
	//不同所有者的任务可并行执行，同一线程上的任务由该所有者依次执行
	//为真：当前任务进入下一个任务包，等待上一个任务包的全部任务执行完毕后再执行
	/*
		a1 -> b -> a2  -> c -> d -> a3,假设a3不阻塞那么执行顺序就是
		{A:[a1,a2;a3], B:[b], C:[c], D:[d]}
		a1 → b → a2  → c → d → a3,假设a3阻塞那么执行顺序就是
		{A:[a1,a2], B:[b], C:[c], D:[d]} {A:[a3]}

		假定注册顺序
		a1 a2 a3 a4(next_task) a5 b1 b2 wait b3 c1 c2 b4 wait a6
		翻译成上述则是
		{A:[a1, a2, a3; a4, a5] B:[b1, b2]} {B:[b3, b4] C:[c1, c2]} {A:[a6]}
	*/
}NOVEA_TASK_FUN;

typedef struct NOVEA_TASK
{
	NOVEA_TASK_FUN fun; //需要执行的函数节点
	unsigned int owner_id; //分配的工作所有者id,默认0为主线程,1为第一个所有者,2为第二个所有者,以此类推,如果id不存在则还给主线程执行
	struct NOVEA_TASK* next; //指向下一个函数
}NOVEA_TASK;

typedef struct
{
	unsigned int id; //所有者id
	struct
	{
		NOVEA_TASK_FUN* task; //任务组
		unsigned int group_size; //任务组大小
	}tasks;
	volatile NOVEA_OWNER_STATE type; //状态
}NOVEA_OWNER_ID;;

static NOVEA_OWNER_ID* novea_owner;

//阶段
static volatile int novea_stage = NOVEA_STAGE_NULL;

//初始任务头
static NOVEA_TASK* novea_task;

//所有者空闲
static volatile bool novea_owner_idle = true;

//注册任务
static volatile bool task_register;

//版本号
static unsigned char novea_kernel_vsn[3] = { 1,2,0 };

//线程分配器
//根据id分配函数给线程,用于执行
static NOVEA_TASK* noveaFunAssign(NOVEA_TASK* fun);

//询问所有的所有者,如果全员空闲,则返回真
static bool noveaCallAllOwnerIdle(NOVEA_OWNER_ID* owner);

//询问所有的所有者,如果全员完成,则返回真
static bool noveaCallAllOwnerWait(NOVEA_OWNER_ID* owner);

//完毕暂停节点
static int noveaOwnerWait(void* data);

//空闲暂停节点
static int noveaOwnerIdle(NOVEA_OWNER_ID* owner);

//运行所有任务
//group_main是特殊的,因为是库保证group_main一定存在
static int noveaTaskRun(NOVEA_OWNER_ID* group_main, NOVEA_TASK* task);

//其他所有者线程
static int noveaOwnerGroup(void* lparam);

//创建线程
static NOVEA_INFO noveaThreadCreate(int (*fuction)(void* lparam), const char* name, void* resource);

extern NOVEA_INFO noveaKernelDead()
{
	novea_stage = NOVEA_STAGE_RUNEND;
	return NOVEA_INFO_SUCCESS;
}

//版本号
extern unsigned int noveaGpuVsn();

//游戏初始化函数
extern NOVEA_INFO noveaKernelInit(int (*OwnerRegister)())
{
	if (novea_stage != NOVEA_STAGE_NULL 
		&& novea_stage != NOVEA_STAGE_END)
	{
		printf("\033[93mWarning\033[0m | [noveaKernelInit] Please don't run noveaKernelInit again\n");
		return NOVEA_INFO_WARNING;
	}

	novea_stage = NOVEA_STAGE_START;
	novea_owner_idle = true;

	printf("\033[97mInfo\033[0m | [noveaKernelInit] Enter noveaKernelInit\n");
	printf("\033[97mInfo\033[0m | [noveaKernelInit] Init ok\n");

	{
		//申请一个所有者,用于主线程
		if (!noveaKernelOwnerApply(false))
		{
			printf("\033[31mError\033[0m | [noveaKernelRun] Failed to create noveaMain\n");
			novea_stage = NOVEA_STAGE_NULL;
			return NOVEA_INFO_ERROR;
		}
		//执行用户的申请
		if (OwnerRegister)
   			OwnerRegister();
	}

	novea_stage = NOVEA_STAGE_STARTEND;
	return NOVEA_INFO_SUCCESS;
}

static int noveaMainOwnerRun(NOVEA_OWNER_ID* group_fun)
{
	group_fun->type = NOVEA_OWNER_STATE_WORK;

	//执行任务
	if (group_fun->tasks.task)
	{
		//开始分配任务
		for (unsigned int index_group = 0; index_group < group_fun->tasks.group_size;)
		{
			unsigned int round = group_fun->tasks.task[index_group].round;
			unsigned int index_group_solw = group_fun->tasks.group_size;
			//任务组执行
			for (unsigned int index_round = 0; index_round < round; ++index_round)
				for (unsigned int index_group_2 = index_group; index_group_2 < group_fun->tasks.group_size; ++index_group_2)
				{
					if (group_fun->tasks.task[index_group_2].next_task)
					{
						index_group_solw = index_group_2;
						break;
					}

					void* data = group_fun->tasks.task[index_group_2].data;
					int(*fun)(void*) = group_fun->tasks.task[index_group_2].fun;
					int(*fun_copy)(void*) = group_fun->tasks.task[index_group_2].fun_copy;
					if (fun && fun(data))
						if (fun_copy)
							fun_copy(data);
				}

			if (index_group_solw < group_fun->tasks.group_size)
				group_fun->tasks.task[index_group_solw].next_task = false;
			index_group = index_group_solw;
		}
		//计算完毕回收任务
		free(group_fun->tasks.task);
		group_fun->tasks.task = NOVEA_NULL;
		group_fun->tasks.group_size = 0;
	}

	group_fun->type = NOVEA_OWNER_STATE_WAIT;
	return NOVEA_INFO_SUCCESS;
}

static NOVEA_INFO noveaTaskRun(NOVEA_OWNER_ID* group_main, NOVEA_TASK* task)
{
	//不存在任务即返回
	if (task == NOVEA_NULL)
		return 1;

	while(novea_stage == NOVEA_STAGE_RUN)
	{
		NOVEA_TASK* task_temp = noveaFunAssign(task);
		group_main->type = NOVEA_OWNER_STATE_IDLE;
		noveaOwnerIdle(novea_owner);
		novea_owner_idle = false;
		noveaMainOwnerRun(group_main);
		noveaOwnerWait(novea_owner);
		novea_owner_idle = true;
		if(task_temp == NOVEA_NULL)
			return NOVEA_INFO_SUCCESS;
		task = task_temp->next;
	}
	return NOVEA_INFO_SUCCESS;
}

//运行函数
extern NOVEA_INFO noveaKernelRun(int(*TaskRegister)())
{
	if (novea_stage != NOVEA_STAGE_STARTEND)
	{
		printf("\033[93mWarning\033[0m | [noveaKernelRun] The novea isn't in the startup phase, please call noveaKernelInit\n");
		return NOVEA_INFO_WARNING;
	}

	novea_stage = NOVEA_STAGE_RUN;

	printf("\033[97mInfo\033[0m | [noveaKernelRun] Enter noveaKernelRun\n");

	//从1开始,跳过主所有者
	for (unsigned int index = 1; index < (unsigned int)noveaKernelOwnerApply(true); ++index)
	{
		int error = noveaThreadCreate(noveaOwnerGroup, "NOVEA_OWNER", &novea_owner[index]);
		if (error == NOVEA_INFO_ERROR_AVERAGE)
		{
			printf("\033[31mError\033[0m | [noveaKernelOwnerApply] Failed to create thread\n");
			assert(error);
			return NOVEA_INFO_ERROR_AVERAGE;
		}
	}

	{
		unsigned int all = (unsigned int)noveaKernelOwnerApply(true);
		//等待所有所有者开始
		while (true)
		{
			//noveaSleep(1);
			unsigned int wait_owner_end = 0;
			for (unsigned int index = 0; index < all; ++index)
				if (novea_owner[index].type != NOVEA_OWNER_STATE_IDLE)
					++wait_owner_end;
			if (!wait_owner_end)
				break;
		}
	}


	while (novea_stage == NOVEA_STAGE_RUN)
	{
		//注册任务
		{
			task_register = true;
			TaskRegister();
			task_register = false;
		}

		if (novea_task)
		{
			noveaTaskRun(&novea_owner[0], novea_task);

			//清理任务
			while (novea_task)
			{
				NOVEA_TASK* novea_task_temp = novea_task->next;
				free(novea_task);
				novea_task = novea_task_temp;
			}
			novea_task = NOVEA_NULL;
		}
		//noveaSleep(1);
	}
	novea_owner[0].type = NOVEA_OWNER_STATE_STOP;
	novea_stage = NOVEA_STAGE_RUNEND;
	printf("\033[97mInfo\033[0m | [noveaKernelRun] Run ok\n");
	return NOVEA_INFO_SUCCESS;
}

//游戏结束函数
extern NOVEA_INFO noveaKernelOver()
{
	if (novea_stage != NOVEA_STAGE_RUNEND)
	{
		printf("\033[93mWarning\033[0m | [noveaKernelOver] The novea isn't over yet, please call noveaKernelRun\n");
		return NOVEA_INFO_WARNING;
	}

	novea_stage = NOVEA_STAGE_OVER;
	novea_owner_idle = true;
	{
		unsigned int all = (unsigned int)noveaKernelOwnerApply(true);
		//等待所有所有者结束
		while(true)
		{
			//noveaSleep(1);
			unsigned int wait_owner_end = 0;
			for(unsigned int index = 0; index < all; ++ index)
				if(novea_owner[index].type != NOVEA_OWNER_STATE_STOP)
					++wait_owner_end;
			if(!wait_owner_end)
				break;
		}
	}

	printf("\033[97mInfo\033[0m | [noveaKernelOver] Enter noveaKernelOver\n");

	novea_owner_idle = false;
	noveaKernelOwnerApply(false);
	printf("\033[97mInfo\033[0m | [noveaKernelOver] Over ok\n");
	novea_stage = NOVEA_STAGE_END;
	return NOVEA_INFO_SUCCESS;
}

//注册任务
extern NOVEA_INFO noveaKernelTaskRegister(unsigned int thread_id,
	int (*fun)(void*),
	int (*fun_copy)(void*),
	unsigned int round,
	bool next_task,
	void* data)
{
	//必须在合法地区才可以注册
	if (!task_register)
	{
		printf("\033[31mError\033[0m | [noveaKernelTaskRegister] Illegal place\n");
		return NOVEA_INFO_ERROR;
	}

	//必须有所有者存在才可以注册
	if (!novea_owner)
	{
		printf("\033[31mError\033[0m | [noveaKernelTaskRegister] No owner\n");
		return NOVEA_INFO_ERROR;
	}

	NOVEA_TASK* novea_task_buffer = (NOVEA_TASK*)malloc(sizeof(NOVEA_TASK));
	if(!novea_task_buffer)
	{
		printf("\033[31mError\033[0m | [noveaKernelTaskRegister] malloc failed\n");
		assert(false);
		return NOVEA_INFO_MEM_INS;
	}

	{
		novea_task_buffer->fun.fun = fun;
		novea_task_buffer->fun.fun_copy = fun_copy;
		novea_task_buffer->fun.round = (round ? round : 1);
		novea_task_buffer->fun.data = data;
		novea_task_buffer->fun.next_task = next_task;
		novea_task_buffer->owner_id = thread_id;
		novea_task_buffer->next = NOVEA_NULL;
	
		if (!novea_task_buffer->fun.fun
			&& !novea_task_buffer->owner_id
			&& !novea_task_buffer->fun.fun_copy)
			novea_task_buffer->fun.fun = noveaOwnerWait;
	}

	//追加到链表末尾
	NOVEA_TASK* novea_task_temp = novea_task;
	if(novea_task == NOVEA_NULL)
		novea_task = novea_task_buffer;
	else
	{
		while (novea_task_temp->next)
			novea_task_temp = novea_task_temp->next;
		novea_task_temp->next = novea_task_buffer;
	}

	return NOVEA_INFO_SUCCESS;
}

//打印目前注册的任务
extern NOVEA_INFO noveaKernelTaskPrint()
{
	NOVEA_TASK* novea_task_temp = novea_task;
	while (novea_task_temp)
	{
		printf("\033[97mInfo\033[0m | [noveaTaskPrint]\nTask owner_id: %u\nTask %p\nTask copy %p\nNext task %d\n-----------------------------\n", novea_task_temp->owner_id, novea_task_temp->fun.fun, novea_task_temp->fun.fun_copy, novea_task_temp->fun.next_task);
		novea_task_temp = novea_task_temp->next;
	}
	return NOVEA_INFO_SUCCESS;
}

static int noveaOwnerGroup(void* lparam)
{
	NOVEA_OWNER_ID* group_fun = (NOVEA_OWNER_ID*)lparam;
	group_fun->type = NOVEA_OWNER_STATE_IDLE;
	while (novea_stage == NOVEA_STAGE_RUN)
	{
		//等候任务派发
		while (novea_owner_idle && novea_stage == NOVEA_STAGE_RUN)
		{
			group_fun->type = NOVEA_OWNER_STATE_IDLE;
			//noveaSleep(1);
		}

		group_fun->type = NOVEA_OWNER_STATE_WORK;

		//执行任务
		if(group_fun->tasks.task)
		{
			for (unsigned int index_group = 0; index_group < group_fun->tasks.group_size;)
			{
				unsigned int round = group_fun->tasks.task[index_group].round;
				unsigned int index_group_solw = group_fun->tasks.group_size;
				for (unsigned int index_round = 0; index_round < round; ++index_round)
					for (unsigned int index_group_2 = index_group; index_group_2 < group_fun->tasks.group_size; ++index_group_2)
					{
						if (group_fun->tasks.task[index_group_2].next_task)
						{
							index_group_solw = index_group_2;
							break;
						}

						void* data = group_fun->tasks.task[index_group_2].data;
						int(*fun)(void*) = group_fun->tasks.task[index_group_2].fun;
						int(*fun_copy)(void*) = group_fun->tasks.task[index_group_2].fun_copy;
						if (fun && fun(data))
							if (fun_copy)
								fun_copy(data);
					}

				if (index_group_solw < group_fun->tasks.group_size)
					group_fun->tasks.task[index_group_solw].next_task = false;
				index_group = index_group_solw;
			}

			//计算完毕回收任务
			free(group_fun->tasks.task);
			group_fun->tasks.task = NOVEA_NULL;
			group_fun->tasks.group_size = 0;
		}

		//等候其他所有者做完,
		while (!novea_owner_idle && novea_stage == NOVEA_STAGE_RUN)
		{
			group_fun->type = NOVEA_OWNER_STATE_WAIT;
			//noveaSleep(1);
		}

	}
	group_fun->type = NOVEA_OWNER_STATE_STOP;
	return NOVEA_INFO_SUCCESS;
}

//创建线程
static NOVEA_INFO noveaThreadCreate(int (*fuction)(void* lparam), const char* name, void* resource)
{
	//这里您可以替换多个库用的线程函数,比如SDL的SDL_CreateThreadRuntime
	HANDLE handle = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)fuction, (LPVOID)resource, 0, NOVEA_NULL);
	if (!handle)
	{
		printf("\033[31mError\033[0m | [noveaThreadCreate] Failed to create thread\n");
		//虽然前面调用是Warning,但是对于函数本身来说,是严重错误
		return NOVEA_INFO_ERROR_AVERAGE;
	}
	CloseHandle(handle);
	return NOVEA_INFO_SUCCESS;
}

//询问所有的所有者,如果全员空闲,则返回真
static bool noveaCallAllOwnerIdle(NOVEA_OWNER_ID* owner)
{
	//noveaSleep(1);
	unsigned int all_owner = (unsigned int)noveaKernelOwnerApply(true);
	for (unsigned int index = 0; index < all_owner; ++index)
		if (owner[index].type != NOVEA_OWNER_STATE_IDLE)
			return false;
	return true;
}

static int noveaOwnerIdle(NOVEA_OWNER_ID* owner)
{
	while (!noveaCallAllOwnerIdle(owner));
	return NOVEA_INFO_SUCCESS;
}

//询问所有的所有者,如果全员完成,则返回真
static bool noveaCallAllOwnerWait(NOVEA_OWNER_ID* owner)
{
	//noveaSleep(1);
	unsigned int all_owner = (unsigned int)noveaKernelOwnerApply(true);
	for (unsigned int index = 0; index < all_owner; ++index)
		if (owner[index].type != NOVEA_OWNER_STATE_WAIT)
			return false;
	return true;
}

static int noveaOwnerWait(void* data)
{
	//printf("Info | [noveaOwnerWait] Wait\n");
	NOVEA_OWNER_ID* owner = data;
	while (!noveaCallAllOwnerWait(owner));
	return NOVEA_INFO_SUCCESS;
}

//外部申请所有者
//返回新的总数,表示注册成功对象,如果返回0,则表示注册失败
//如果get_len为true,则返回当前所有者总数
//必须在指定回调函数入口OwnerRegister注册
//内部行为: 如果是结束,则将总数改写为0,释放所有者并返回0
extern NOVEA_INFO noveaKernelOwnerApply(bool get_len)
{
	static int id;
	if (get_len || novea_stage == NOVEA_STAGE_RUN)
        return id;

	if (novea_stage == NOVEA_STAGE_OVER)
	{
		id = 0;
		//注销所有者
		free(novea_owner);
		novea_owner = NOVEA_NULL;
		return id;
	}
	//必须在回调函数中注册
	else if(novea_stage != NOVEA_STAGE_START)
	{
		printf("\033[93mWarning\033[0m | [noveaKernelInit] Please don't run noveaKernelInit again\n");
		return NOVEA_INFO_WARNING;
	}

	NOVEA_OWNER_ID* novea_owner_buffer = (NOVEA_OWNER_ID*)realloc(novea_owner, sizeof(NOVEA_OWNER_ID) * (id + 1));
	if(!novea_owner_buffer)
	{
		printf("\033[31mError\033[0m | [noveaKernelOwnerApply] realloc failed\n");
		assert(false);
		return NOVEA_INFO_ERROR_SERIOUS;
	}
	novea_owner = novea_owner_buffer;
	novea_owner[id].type = NOVEA_OWNER_STATE_IDLE;
	novea_owner[id].tasks.task = NOVEA_NULL;
	novea_owner[id].tasks.group_size = 0;
	novea_owner[id].id = id;
	id++;
	return id;
}

//线程分配器
//根据id分配函数给线程,用于执行
static NOVEA_TASK* noveaFunAssign(NOVEA_TASK* fun)
{
	unsigned int all_owner = (unsigned int)noveaKernelOwnerApply(true);
	while (fun)
	{
		if (fun->fun.fun == noveaOwnerWait)
			return fun;

		if (fun->owner_id >= all_owner)
            fun->owner_id = 0;

		for (unsigned int id_index = 0; id_index < all_owner; ++id_index)
			if (fun->owner_id == id_index)
			{
				unsigned int group_size = novea_owner[id_index].tasks.group_size;
				NOVEA_TASK_FUN* fun_owner = (NOVEA_TASK_FUN*)realloc(novea_owner[id_index].tasks.task, sizeof(NOVEA_TASK_FUN) * (group_size + 1));
				//如果分配失败, 这里只是一处失败, 下次指不定可以成功, 所以不算是很严重的错误
				if (!fun_owner)
					printf("\033[31mError\033[0m | [noveaFunAssign] realloc failed\n");
				//如果分配成功
				else
				{
					novea_owner[id_index].tasks.task = fun_owner;
					novea_owner[id_index].tasks.task[group_size] = fun->fun;
					novea_owner[id_index].tasks.group_size++;
				}
				break;
			}

		fun = fun->next;
	}

	return fun;
}

extern unsigned int noveaKernelVsn()
{
	printf("NOVEA KERNEL | %d,%d,%d\n", novea_kernel_vsn[0], novea_kernel_vsn[1], novea_kernel_vsn[2]);
	return (novea_kernel_vsn[0] << 16) | (novea_kernel_vsn[1] << 8) | novea_kernel_vsn[2];
}
