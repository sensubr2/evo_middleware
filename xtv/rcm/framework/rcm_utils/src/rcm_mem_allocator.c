/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: Implementation of memory allocator module

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

#include <string.h>
#include <stdio.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rcm_mem_allocator.h"
#include "fw_configurator_funcs.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("rcm_mem_allocator.c", RCM)
#define _FILE_NAME_		"rcm_mem_allocator"

/*****************************************************************************\
\Variables
\*****************************************************************************/

static char *p_pool = NULL;
static int pool_size = 0;
static int allocated_size = 0;
#ifdef ENABLE_LP64_SUPPORT
static intptr_t alignment_waste = 0;
#else
static int alignment_waste = 0;
#endif

/*****************************************************************************\
\Public Function Implementations
\*****************************************************************************/

PUBFUNC XSTATUS RCM_MEM_ALLOCATOR_Init(void)
{
	XDEBUG_DEFINE_FUNC(RCM_MEM_ALLOCATOR_Init)
	XSTATUS stat = X_ERROR;
	FW_CONFIG_FUNCS *p_cfg_funcs;
#ifdef ENABLE_LP64_SUPPORT
	intptr_t alignment_fix;
#else
	int alignment_fix;
#endif
	if(NULL != p_pool)
	{
		XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG , 
		"re-initializing pool");
	}
	
	stat = FW_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_OK_AB(stat);
	
	stat = p_cfg_funcs->get_mem_buffer((void**)(&p_pool), &pool_size);
	XERR_OK_AB(stat);

	/* align base address to 8 factor */
#ifdef ENABLE_LP64_SUPPORT
	alignment_fix = (((intptr_t)p_pool) & 0x7);
#else
	alignment_fix = (((int)p_pool) & 0x7);
#endif

	if(0 != alignment_fix) 
	{
		alignment_fix = 8 - alignment_fix;
	}
	
	alignment_waste = alignment_fix;
	p_pool += alignment_fix;
	allocated_size = 0;
	
	stat = X_OK;
	
	XDEBUG_EXIT_POINT;
	
	if(stat != X_OK)
	{
		p_pool = NULL;
	}
	
	return stat;	
}

PUBFUNC void* RCM_Malloc(_in_ int size)
{
	XDEBUG_DEFINE_FUNC(RCM_Malloc)
	XSTATUS stat = X_ERROR;
	void *p_result = NULL;
	int alignment_fix = 0;
	int alignment_factor = 8;
	
	XERR_AB(NULL != p_pool);
	
	/* Find the maximal alignment factor */
	while(alignment_factor > 1)
	{
		if((size & (alignment_factor - 1)) == 0)
		{
			break;
		}
		
		/* by shifting the factor to right it becomes its half: 8 -> 4 -> 2 */
		alignment_factor >>= 1;
	}
	
	/* note that if alignment_factor is 1 then alignment fix will be 0 */
	alignment_fix = (allocated_size & (alignment_factor - 1));
		
	/* If alignment_fix is 0, no fix is required. If not then alignment_fix 
	is the deviation from aligned offset, therefore the allocating point
	is alignment_factor - alignment_fix bytes ahead */
	if(0 != alignment_fix)
	{
		alignment_fix = alignment_factor - alignment_fix;
	}
	
	XERR_GO(alignment_fix + allocated_size + size <= pool_size);
	
	allocated_size += alignment_fix;
	p_result = (void*)&(p_pool[allocated_size]);
	alignment_waste += alignment_fix;
	allocated_size += size;
	
	stat = X_OK;
	
	XDEBUG_EXIT_POINT;
	
	if(stat != X_OK)
	{
		p_result = NULL;
	}
	
	return p_result;
}

PUBFUNC void* RCM_Malloc_NoAlign(_in_ int size)
{
	XDEBUG_DEFINE_FUNC(RCM_Malloc_NoAlign)
	XSTATUS stat = X_ERROR;
	void *p_result = NULL;
	
	XERR_AB(NULL != p_pool);
	
	XERR_GO(allocated_size + size <= pool_size);
	
	p_result = (void*)&(p_pool[allocated_size]);
	allocated_size += size;
	
	stat = X_OK;
	
	XDEBUG_EXIT_POINT;
	
	if(stat != X_OK)
	{
		p_result = NULL;
	}
	
	return p_result;
}

PUBFUNC void RCM_MEM_ALLOCATOR_Dump(void)
{
	XDEBUG_DEFINE_FUNC(RCM_MEM_ALLOCATOR_Dump)
	
	if(NULL == p_pool)
	{
		XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG , 
			"pool uninitialized");
	}
	else
	{
		XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG , 
			"size=%d : used=%d : alignment waste=%d", 
			pool_size, allocated_size, alignment_waste);
	}
}

