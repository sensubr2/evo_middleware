#include <stdio.h>
#include "malloc_3d.h"

extern "C" void* APIMalloc(size_t size);
extern "C"  void APIFree(void* ptr);

void* malloc_3d(size_t size)
{
	return APIMalloc(size);
}
void  free_3d(void* ptr)
{
	APIFree(ptr);
}
