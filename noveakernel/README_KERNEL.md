# noveakernel

NOVEA 的调度内核，当前版本 1.2.0。

它只负责一件事：管理主线程和若干所有者（owner）线程，并在每一轮把用户注册的任务按任务包、任务组分发执行。窗口、输入、渲染、音频、资源、消息队列和帧率控制都不属于内核。

## 核心概念

- **owner（所有者）**：0 号固定是主线程所有者；1、2、3……是 `noveaKernelRun` 创建的工作线程所有者。
- **一轮 / 一帧**：内核调用一次 `TaskRegister`，执行本次注册的全部任务包，然后进入下一轮。
- **任务包**：由 `wait` 分隔。同一个任务包内，不同 owner 的任务并行，同一个 owner 的任务按注册顺序串行；不同任务包之间串行。
- **任务组**：单个 owner 内部，由 `next_task = true` 的任务开启下一组。任务组不是跨 owner 屏障，也不划分任务包。
- **wait**：跨 owner 的任务包屏障。调用方注册一个特殊空任务作为分界，所有 owner 都完成前一个任务包后，才会开始下一个任务包。

## 生命周期

内部阶段依次为：

```text
NULL → START → STARTEND → RUN → RUNEND → OVER → END
```

对外标准调用顺序：

```c
noveaKernelInit(OwnerRegister);   // 初始化内核，注册所有者；成功后身份为 STARTEND
noveaKernelRun(TaskRegister);     // 阻塞运行调度循环，直到 noveaKernelDead；结束后为 RUNEND
noveaKernelOver();                // 等待所有所有者退出并释放内核资源；结束后为 END
```

- `noveaKernelInit` 只能从初始状态或 `END` 调用；`END` 后可以再次 `Init`，支持多轮生命周期，用户侧数据由用户自行清理。
- `noveaKernelRun` 只能在 `Init` 之后调用。
- `noveaKernelOver` 只能在 `Run` 返回之后调用。
- `noveaKernelDead` 用于请求结束运行。标准用法是在 `TaskRegister` 中调用后立即返回，不再注册本帧的任务；当前帧未执行的任务不再执行。`Run` 返回 `NOVEA_INFO_SUCCESS` 后调用 `Over`。

## 所有者的标准行为

- `noveaKernelInit` 自动创建 0 号主线程所有者，固定在主线程执行任务，不需要用户申请。
- 用户只能在 `OwnerRegister` 回调里调用 `noveaKernelOwnerApply(false)` 注册子所有者；每调用一次增加一个所有者，返回新的所有者总数。0 号已经存在，所以第一次申请返回 2，对应 1 号所有者；之后再申请返回 3、4……
- `noveaKernelOwnerApply(true)` 用于查询当前所有者总数，任何阶段都可以调用。
- `noveaKernelRun` 为 1 号及之后的每个所有者创建工作线程。
- `noveaKernelTaskRegister` 的 `thread_id` 是所有者编号：0 为主线程，1 为第一个工作所有者，依此类推。不存在的编号会归到 0 号主线程处理。
- 所有工作线程在 `Run` 中都会参与每一轮调度；本轮没有任务的 owner 也要经过 `IDLE → WORK → WAIT`，屏障要等所有 owner 到齐。

## 任务注册的标准行为

`noveaKernelTaskRegister` 只能在 `noveaKernelRun` 的 `TaskRegister` 回调中调用。参数依次是：

```c
noveaKernelTaskRegister(
    unsigned int thread_id,   // 目标所有者编号
    int (*fun)(void*),        // 主任务函数
    int (*fun_copy)(void*),   // 辅任务函数，可为 NULL
    unsigned int round,       // 当前任务组重复执行次数，0 会按 1 处理
    bool next_task,           // 当前任务是否开启该 owner 的下一任务组
    void* data);              // 传给 fun / fun_copy 的用户数据
```

- 每轮调用 `TaskRegister` 注册的任务按注册顺序追加到本次帧任务链表。
- `data` 由用户管理生命周期，内核只原样传给任务函数，不负责释放。
- 任务函数应尽量短。内核不会抢占任务，任务阻塞会卡住所属 owner，若它在任务包中还会卡住整个屏障。
- 任务注册顺序是调度顺序的一部分；同一 owner 永远按注册顺序执行。

## 任务执行的标准行为

同一 owner 的多个任务按注册顺序依次执行，不同 owner 的任务在同一个任务包内并行。

对单个任务：

- `fun(data)` 返回非 0：如果 `fun_copy` 非空，继续调用 `fun_copy(data)`。
- `fun(data)` 返回 0：不调用 `fun_copy`。
- `fun` 为空时不会执行 `fun_copy`。

### round

- `round` 定义在**每个任务组的第一个任务**上，表示整个任务组重复执行多少轮；该组后续任务自己的 `round` 不参与控制。
- 注册时 `round == 0` 会存为 1，因此任务组至少执行一次。
- 同一组重复执行时，组内所有任务按顺序一起重复，不是每个任务各自重复自己的次数。

### next_task（任务组）

- `next_task = true` 的任务是**该 owner 下一个任务组的第一个任务**，它自己也属于下一组并会被执行。
- 任务组只在单个 owner 的任务数组内切分；不同 owner 的任务组互不等待，也没有全局屏障语义。
- 不能用 `next_task` 来代替 `wait` 分任务包。

### wait（任务包）

标准注册方式：

```c
noveaKernelTaskRegister(0, NOVEA_NULL, NOVEA_NULL, 0, false, NOVEA_NULL);
```

即 `thread_id`、`fun`、`fun_copy` 全为空时，内核把该节点识别为 `wait`。

- `wait` 之前的任务属于当前任务包，`wait` 之后的任务属于下一个任务包。
- 当前任务包内所有 owner 都完成后，`wait` 才放行；不同任务包之间串行。
- 没有 `wait` 时，本帧所有任务属于同一个任务包。
- `next_task` 与 `wait` 是两套独立的分组：`next_task` 只管单个 owner 内部，`wait` 才是全局任务包边界。

## 调度语义示例

注册顺序：

```text
a1 a2 a3 a4(next_task) a5 b1 b2
wait
b3 c1 c2 b4
wait
a6
```

等价语义：

```text
任务包1: A:[a1, a2, a3 ; a4, a5]   B:[b1, b2]
wait
任务包2: B:[b3, b4]                C:[c1, c2]
wait
任务包3: A:[a6]
```

- `A:[a1,a2,a3 ; a4,a5]` 表示 A 先执行第一组 `a1,a2,a3`（重复次数取 `a1.round`），再执行第二组 `a4,a5`（重复次数取 `a4.round`）。
- 任务包1内 A、B 并行，但 A 内第一组与第二组串行；任务包1全部完成后才开始任务包2。
- 一个大括号内不同 owner 的完成先后可以交错，这是并发；不同大括号之间的顺序必须严格成立。

## 关键设计约定

- **内核不让出时间，不内置 `Sleep`。** 主线程和小所有者都属于忙等调度：内核只保证顺序和状态转换的正确性，调度速度取决于 CPU 和用户任务本身，轻负载下可能占满参与线程对应的核心。
- 如果宿主需要限帧或降低 CPU 占用，应由宿主的 `TaskRegister` 或任务函数自己 `Sleep`/等待；这不是内核的职责。
- 所有者状态机为 `NOST → IDLE（待命）→ WORK（执行）→ WAIT（本轮完成）→ IDLE`，退出后为 `STOP`。主线程只有当所有 owner 都进入 `WAIT` 才结束当前任务包；下一包开始前会等待所有 owner 回到 `IDLE`。
- 工作线程的创建句柄在创建成功后立即关闭；`Over` 会等所有所有者到达 `STOP` 后再释放所有者数组。
- 内核不提供窗口、渲染、输入、消息队列、动态任务注销、优先级、抢占或工作窃取。

## 公开函数

| 函数 | 作用 |
|---|---|
| `noveaKernelInit(OwnerRegister)` | 初始化，创建 0 号 owner，并调用 `OwnerRegister` 供用户申请其他 owner |
| `noveaKernelRun(TaskRegister)` | 进入调度循环，每轮调用 `TaskRegister`，直到 `noveaKernelDead` 或离开 RUN |
| `noveaKernelOver()` | 等待全部 owner 结束，释放内核资源 |
| `noveaKernelDead()` | 请求结束 `Run`，标准在 `TaskRegister` 中调用 |
| `noveaKernelTaskRegister(...)` | 仅在 `TaskRegister` 中注册本帧任务、任务组或 `wait` |
| `noveaKernelOwnerApply(get_len)` | `false` 仅在 `OwnerRegister` 中申请子 owner；`true` 查询 owner 总数 |
| `noveaKernelTaskPrint()` | 调试打印当前帧任务链表 |
| `noveaKernelVsn()` | 打印 `NOVEA KERNEL | x,y,z` 并返回压缩版本号 |

当前版本号打包规则：`(z << 16) | (y << 8) | x`，版本 1.2.0 返回 `0x00000201`。

## 最小用法

```c
#include "novea_kernel.h"

int OwnerRegister(void)
{
    noveaKernelOwnerApply(false);  // 申请 1 号工作所有者
    return 0;
}

int TaskRegister(void)
{
    static int frame = 0;

    if (frame >= 1)
    {
        // 请求结束；本帧不再注册任务
        noveaKernelDead();
        return 0;
    }
    ++frame;

    // 第 1 轮由 1 号 worker 执行 my_task 3 次
    noveaKernelTaskRegister(1, my_task, my_task_copy, 3, false, my_data);
    return 0;
}

int main(void)
{
    noveaKernelInit(OwnerRegister);
    noveaKernelRun(TaskRegister);
    noveaKernelOver();
    return 0;
}
```

上例第 1 轮注册并执行任务，第 2 轮在注册前调用 `noveaKernelDead` 请求退出。如果希望持续运行，只在需要退出时才调用 `noveaKernelDead`；`TaskRegister` 每轮都会被调用，可以按需注册每轮的任务。

## 构建环境

- 当前实现直接使用 `<Windows.h>` 的线程与等待接口（`CreateThread`、`CloseHandle` 等），面向 Windows / MSVC。
- 不需要额外第三方库；将 `novea_kernel.c` 与你的程序一起编译，并包含仓库根目录和 `noveakernel` 目录即可。

```powershell
cl /nologo /W3 /MD /utf-8 /I.. /Inoveakernel noveakernel\novea_kernel.c your_app.c
```

## 许可

MIT，见仓库根目录 `LICENSE`。
