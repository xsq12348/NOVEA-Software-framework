#include "novea_utility.h"

extern NOVEA_INFO noveaArrayReverse(void *arr, size_t arr_size, size_t byte_size);

static int failures = 0;
static int checks = 0;

static void check_int_array(const char *name, int *arr, size_t n, const int *expect)
{
    ++checks;
    NOVEA_INFO info = noveaArrayReverse(arr, n, sizeof(int));
    int ok = (info == NOVEA_INFO_SUCCESS);
    for (size_t i = 0; ok && i < n; ++i)
        if (arr[i] != expect[i])
            ok = 0;
    printf("%s: %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok)
    {
        ++failures;
        printf("  got: ");
        for (size_t i = 0; i < n; ++i)
            printf("%d ", arr[i]);
        printf("\n");
    }
}

struct Item
{
    int id;
    char tag[4];
};

extern int64_t noveaRandom(uint64_t seed, int64_t start, int64_t end);
extern void *noveaMemdup(void *arr, size_t size);
extern char *noveaStrdup(const char *str);

int main(void)
{
    int a1[] = {1, 2, 3, 4, 5};
    int e1[] = {5, 4, 3, 2, 1};
    check_int_array("int odd 5", a1, 5, e1);

    int a2[] = {1, 2, 3, 4};
    int e2[] = {4, 3, 2, 1};
    check_int_array("int even 4", a2, 4, e2);

    int a3[] = {42};
    int e3[] = {42};
    check_int_array("int single", a3, 1, e3);

    char str[] = "Hello";
    ++checks;
    noveaArrayReverse(str, 5, 1);
    int ok = strcmp(str, "olleH") == 0;
    printf("char string 'Hello': %s (got %s)\n", ok ? "PASS" : "FAIL", str);
    if (!ok)
        ++failures;

    unsigned short u16[] = {10, 20, 30, 40};
    unsigned short e16[] = {40, 30, 20, 10};
    ++checks;
    noveaArrayReverse(u16, 4, sizeof(unsigned short));
    ok = 1;
    for (int i = 0; i < 4; ++i)
        if (u16[i] != e16[i])
            ok = 0;
    printf("uint16 array: %s\n", ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;

    double d[] = {1.5, 2.5, 3.5};
    double ed[] = {3.5, 2.5, 1.5};
    ++checks;
    noveaArrayReverse(d, 3, sizeof(double));
    ok = 1;
    for (int i = 0; i < 3; ++i)
        if (d[i] != ed[i])
            ok = 0;
    printf("double array: %s\n", ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;

    struct Item items[3] = {{1, "A"}, {2, "B"}, {3, "C"}};
    ++checks;
    noveaArrayReverse(items, 3, sizeof(struct Item));
    ok = items[0].id == 3 && strcmp(items[0].tag, "C") == 0 &&
         items[1].id == 2 && strcmp(items[1].tag, "B") == 0 &&
         items[2].id == 1 && strcmp(items[2].tag, "A") == 0;
    printf("struct array: %s\n", ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;

    const char *words[] = {"one", "two", "three"};
    ++checks;
    noveaArrayReverse(words, 3, sizeof(const char *));
    ok = strcmp(words[0], "three") == 0 &&
         strcmp(words[1], "two") == 0 &&
         strcmp(words[2], "one") == 0;
    printf("pointer array: %s\n", ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;

    int twice[] = {1, 2, 3, 4};
    int orig[] = {1, 2, 3, 4};
    ++checks;
    noveaArrayReverse(twice, 4, sizeof(int));
    noveaArrayReverse(twice, 4, sizeof(int));
    ok = memcmp(twice, orig, sizeof(twice)) == 0;
    printf("reverse twice: %s\n", ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;

    ++checks;
info_check:;
    NOVEA_INFO empty_info = noveaArrayReverse(NULL, 0, sizeof(int));
    ok = (empty_info == NOVEA_INFO_SUCCESS);
    printf("empty array (NULL,0): %s\n", ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;

    printf("\n%u checks, %d failures\n", (unsigned)checks, failures);

    for (unsigned int index = 0; index < 100; ++index)
        printf("%lld\n", noveaRandom(12323422124, 0, 23123218284612));
    char *app = noveaMemdup("hello novea", sizeof("hello novea\n"));
    char *ss = noveaStrdup(app);
    printf("app: %s\n", app);
    printf("ss: %s\n", ss);
    free(app);
    free(ss);
    getchar();
    return failures ? 1 : 0;
}
