#include <stdio.h>
#include <stdlib.h>

int global_initialized = 1;
int global_uninitialized;

static int static_initialized = 2;
static int static_uninitialized;

void show(const char *name, const void *address)
{
    printf("%-24s %p\n", name, address);
}

int main(void)
{
    const char *literal = "memory map";
    int local = 3;
    int *dynamic = malloc(sizeof(int));

    if (dynamic == NULL) {
        return 1;
    }

    *dynamic = 4;

    show("Code/function:", (void *)show);
    show("Global initialized:", &global_initialized);
    show("Global uninitialized:", &global_uninitialized);
    show("Static initialized:", &static_initialized);
    show("Static uninitialized:", &static_uninitialized);
    show("String literal:", literal);
    show("Heap allocation:", dynamic);
    show("Stack/local:", &local);

    free(dynamic);

    return 0;
}
