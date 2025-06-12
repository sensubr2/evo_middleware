#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
#include <string.h>
extern "C" {
#include "avcu_common.h"
#include "avcu_cdm_mem.h"
}

SYSTEM_STATUS AVCU_CDM_MEM_Init(void)
{
	return AVCU_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_CDM_MEM_Term(void)
{
	return AVCU_API_STATUS_OK;
}


void* AVCU_CDM_MEM_malloc(unsigned int size)
{
	return (void *) new uint8_t[size];
}

void* AVCU_CDM_MEM_calloc(unsigned int num_elements, unsigned int size_each_element)
{
	void* ptr = malloc(num_elements * size_each_element);

	if (ptr != NULL)
	{
		memset(ptr, 0, (num_elements * size_each_element));
	}

	return ptr;
}

SYSTEM_STATUS AVCU_CDM_MEM_free(void *ptr)
{
	uint8_t *tmp = (uint8_t *) ptr;

	delete [] tmp;

	return AVCU_API_STATUS_OK;
}
