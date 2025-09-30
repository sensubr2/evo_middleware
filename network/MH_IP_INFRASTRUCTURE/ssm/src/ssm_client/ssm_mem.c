/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the memory checking functions used by
                    the SSM Client, search and search criteria functions.

    Change History

    Date        Author      Description
    11/03/06    N. Garbett  Initial File
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/


#include <stdlib.h>
#include <semaphore.h>

#include "ssm_CommonPrivateHeader.h"
#include "ssm_mem.h"
#include "diag_log.h"
#include "ssm_debug.h"
#include "memman_api.h"
#include "ssm_client.h"
#include "systemconfig.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/*madhu*/
//#include "ipc_diag.h"

/* ########################## GLOBAL DECLARATION ######################################### */
uint8_t * g_SSM_UPNP_CLIENT_StoC_shm_mem      = NULL;
uint8_t * g_SSM_UPNP_CLIENT_CtoS_shm_mem      = NULL;
uint8_t * g_SSM_UPNP_CLIENT_CtoS_shm_mem_sem  = NULL;
sem_t * g_CtoS_shm_sem = NULL;

uint32_t  g_SSM_CLIENT_shm_mem_size = 0U;

/* ########################## STATIC DECLARATIONS######################################### */

/* ########################## PRIVATE FUNCTIONS ########################################## */

/** @brief malloc memory and record memory range for SSM
  * @param[in] size of memory block to malloc
  * @return pointer to memory block allocated or NULL if unsuccessful
  *
  */
void * SSM_malloc(size_t size)
{
    return MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U, (uint32_t)size);
}


/** @brief free memory block previousl allocated by Malloc
  * @param[in] pointer to memory block to free
  * @return Nothing
  *
  */
void SSM_free(void * memPtr)
{

    DIAG_DECLARE_FUNCTION("SSM_free");

    /* Added free for symetry */

    if (MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, memPtr))
    {
        SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStatic"));
    }

}

