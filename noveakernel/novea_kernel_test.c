#include"novea_kernel.h"

/*
	这个文件用于测试
	您如果运行这个文件
	将会看到如下输出
	那么代表逻辑正确
		Info | [noveaKernelInit] Enter noveaKernelInit
		Info | [noveaKernelInit] Init ok
		Info | [noveaKernelRun] Enter noveaKernelRun
		alpha: 0
		beta: 0
		gamma: 0
		gamma: 1
		gamma: 2
		delta: 0
		delta: 1
		delta: 2
		alpha: 1
		beta: 1
		gamma: 3
		gamma: 4
		gamma: 5
		delta: 3
		delta: 4
		delta: 5
		Info | [noveaKernelRun] Run ok
		Info | [noveaKernelOver] Enter noveaKernelOver
		Info | [noveaKernelOver] Over ok
*/

int alpha(void* data)
{
	static int a;
	printf("alpha: %d\n", a++);;
	return 0;
}

int beta(void* data)
{
	static int b;
	printf("beta: %d\n", b++);;
	return 0;
}

int gamma(void* data)
{
	static int g;
	printf("gamma: %d\n", g++);;
	return 0;
}

int delta(void* data)
{
	static int d;
	printf("delta: %d\n", d++);;
	return 0;
}

int p()
{
	return 0;
}

int task()
{
	/*
		这一段代表伪代码
		{0:[alpha, beta]} {1:[gamma; delta]}
	*/
	static int index;
	noveaKernelTaskRegister(0, alpha, NOVEA_NULL, 1, false, NOVEA_NULL);
	noveaKernelTaskRegister(0, beta, NOVEA_NULL, 1, false, NOVEA_NULL);
	noveaKernelTaskRegister(0, NOVEA_NULL, NOVEA_NULL, 0, false, NOVEA_NULL);
	noveaKernelTaskRegister(1, gamma, NOVEA_NULL, 3, false, NOVEA_NULL);
	noveaKernelTaskRegister(1, delta, NOVEA_NULL, 3, true, NOVEA_NULL);
	if (index++ == 2)
		noveaKernelDead();
	return 0;
}

int owner()
{
	noveaKernelOwnerApply(false);
	return 0;
}

int main()
{
	noveaKernelInit(owner);
	noveaKernelRun(task);
	noveaKernelOver();
	return 0;
}