#include "avcu_av.fff.h"
#define GENERATE_FAKES 1
#include "avcu_av.fff.h"

void * AVCU_MEM_malloc(unsigned int size)
{
    return malloc(size);
}

void AVCU_MEM_free(void * mem)
{
    free(mem);
}
