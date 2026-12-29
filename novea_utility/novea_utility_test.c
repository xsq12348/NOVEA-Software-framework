#include "novea_utility.h"
#include "novea_arena.h"


int main(void)
{
    noveaArenaAdd(10);
    getchar();

    noveaArenaApply(sizeof(int) * 1000, 10);
    noveaArenaApply(sizeof(int) * 1000, 10);
    noveaArenaOutput();
    getchar();
    noveaArenaAdd(10);
    noveaArenaOutput();
    getchar();
    noveaArenaAdd(10);
    printf("\n[ free ]\n");
    getchar();
    noveaArenaRelease();
    noveaArenaOutput();
    printf("\n[ OK ]\n");
    getchar();
    return 0;
}
