#include "novea_utility.h"
#include "novea_arena.h"

#ifdef _WIN32
#include <windows.h>
static void enable_ansi(void)
{
    SetConsoleOutputCP(CP_UTF8); // 让控制台按 UTF-8 显示中文/▌
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
#endif

char arr[16] = "    hello novea";
extern NOVEA_INFO noveaArenaMemSave(const char *name);

int main(void)
{
    enable_ansi();
    if (1)
    {
        noveaArenaApply(sizeof(char) * 1000, 10);
        noveaArenaOutput();
        noveaArenaMemSave("novea_arena.no");
        noveaArenaRelease();
        printf("\n[ OK ]\n");
        getchar();
    }
    else
    {
        noveaArenaAdd(10);
        printf("%s\n", arr);
        memcpy(arr, arr + 4, 11);
        arr[14] = ' ';
        arr[13] = ' ';
        arr[12] = ' ';
        arr[11] = ' ';
        printf("%s\n", arr);
        memcpy(arr + 4, arr, 11);
        arr[0] = ' ';
        arr[1] = ' ';
        arr[2] = ' ';
        arr[3] = ' ';
        printf("%s\n", arr);
    }
    getchar();
    return 0;
}
