#include <stdlib.h>

void *APIPseudoMalloc(size_t size)
{
    return(malloc(size));
}

void *APIPseudoRealloc(void *oldptr, size_t size)
{
    return (realloc(oldptr, size));
}
void APIPseudoFree(void *ptr )
{
    free(ptr);
}

unsigned int sleep(unsigned int seconds)
{
    return 0;
}

unsigned int usleep(unsigned int seconds)
{
    return 0;
}
