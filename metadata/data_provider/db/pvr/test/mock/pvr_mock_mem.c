#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>


void* PVRMalloc(uint32_t size)
{
    return malloc(size);
}

/* TODO: Move to CMCF Memory Manager */
void PVRFree(void *ptr)
{
    if (ptr)
    free(ptr);
}
