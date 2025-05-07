#include<stdlib.h>
#include "navitypes.h"


void NAV_PORT_free(void *mem_addr)
{
	free(mem_addr);
}

void* NAV_PORT_malloc(NAV_ULONG num_of_bytes)
{
	return malloc(num_of_bytes);
}