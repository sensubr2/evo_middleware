/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: MS_PORT_MEM implementation through Fusion 2 Memory
                           Manager.
   Note: Assumes that is only called from one thead context (event manager)
         Assumes only one allocation will be done and that allocation
         will be done at init.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: Ybarros $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/


/* system include files */
#include <string.h> /* for strcpy */
#include "memman_api.h"

/* project include files */
#include "ms_port_mem.h"

#include "ms_xdebug.h"

#include "systemconfig.h"

#include "config_mgr.h"
/* Config variable name for the name of the memory pool */
#define MS_CONFIG_VAR_POOL_NAME "TotalMemoryPoolName"

/* Config variable name for the name of the memory pool */
#define MS_CONFIG_VAR_POOL_FLAGS "TotalMemoryPoolFlags"

/* NOTE: pool name should be less then 64 characters */
#define MS_MEMORY_POOL_DEFAULT_NAME   ("MS_MEMORY_POOL_DEFAULT")

/** @brief Defines the maximum lenght for the pool name*/
#define MS_MEMMAN_MAX_POOL_NAME_LENGTH        64u

/* Default flags for creation of the memory pool */
#define	MS_MEMORY_POOL_DEFAULT_FLAGS  (0u)

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_MEM_FUSION2_FILE_ID, "MS_PORT_MEM_FUSION2");


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MEMMAN_API_MemoryPoolHandle  *p_mem_pool_handle;
static int                           num_allocs = 0   ;



/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void* MS_PORT_MEM_Alloc(XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_MEM_Alloc");
    MS_STATUS           msStatus = MS_STATUS_OK;
    uint32_t            flags                 ;
    char                poolName[MS_MEMMAN_MAX_POOL_NAME_LENGTH + 1U] = {'\0',};
    XULONG              poolNameLength = 0 ;

    if (num_allocs > 0)
    {
	XDEBUG_TRACE1_0("num_allocs > 0 ");

	XERR_RAISE(msStatus, MS_STATUS_OS_ERROR);
    }

    ++num_allocs;

    /* Get pool name */
    msStatus = CONFIG_MGR_GetValueStr(MS_CONFIG_VAR_POOL_NAME,
				      MS_MEMMAN_MAX_POOL_NAME_LENGTH,
				      poolName,
				      &poolNameLength);

    if (MS_STATUS_OK != msStatus)
    {
	XDEBUG_TRACE1_1("Unable to read from CONFIG_MGR , Variable: %s. Using Default",
			MS_CONFIG_VAR_POOL_NAME);
	strcpy(poolName, MS_MEMORY_POOL_DEFAULT_NAME);
    }

    /* Get pool creation flags*/
    msStatus = CONFIG_MGR_GetValueUnsignedInt32(MS_CONFIG_VAR_POOL_FLAGS,
						(XULONG*) &flags);

    if (MS_STATUS_OK != msStatus)
    {
	XDEBUG_TRACE1_1("Unable read from CONFIG_MGR ,Key: %s . Using Default",
			MS_CONFIG_VAR_POOL_FLAGS);
	flags = MS_MEMORY_POOL_DEFAULT_FLAGS;
    }


    /*
       TODO: when poll size is the given size, memman cannot allocate
       this size because it also needs space for management.
       To work around this we request additional 4096 bytes
    */

    /* TODO: change the hard-coded 4096 with MEMMAN_API_BYTE_OVERHEAD(1)
       currently it returns 0 because the default memory pool was not
       initialized
    */

    XDEBUG_TRACE1_2("before request to allocate : pool name = %s , pool flags = %d",
		    poolName , flags);


    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolCreateP(
	    &p_mem_pool_handle,      	     /* Mem pool handle */
	    poolName,                        /* name of memory pool */
	    flags,                           /* flags (reserved for future use */
	    NULL,                    	     /* Let MemMan decide address */
	    size+4096,                       /* chunk size is given size */
 	    MEMMAN_API_MEMORY_POOL_NO_CHUNK, /* no need to grow */
	    size)))                          /* given size is max size */
    {

	XDEBUG_TRACE1_0("failed to create pool ");

	XERR_RAISE(msStatus, MS_STATUS_OS_ERROR);
    }
XDEBUG_EXIT_POINT:
    if(msStatus == MS_STATUS_ERROR)
    {
	XDEBUG_TRACE1_0("failed on create MS_PORT_MEM_Alloc");
	return NULL;
    }
    return MEMMAN_API_AllocStaticP(p_mem_pool_handle, size);

}


/*===========================================================================*/
PUBFUNC void MS_PORT_MEM_Free(void *ptr)
{
    MEMMAN_API_FreeStaticP(p_mem_pool_handle, ptr);
    MEMMAN_API_MemoryPoolDestroyP(p_mem_pool_handle);

    --num_allocs;
}




