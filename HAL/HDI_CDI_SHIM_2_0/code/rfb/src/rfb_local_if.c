/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	    : RFB Server
*  File Name           		: rfb_local_if.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides functions to get/free a pool semaphore
******************************************************************************/

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "rfb_if.h"
#include "rfb_common.h"
#include "rfb_interface.h"
#include "rfb_fb.h"
#include "rfb_config.h"
#include "rfb_debug.h"
#include "rfb_client.h"
#include "rfb_server.h"

extern RFB_ServerInfo g_rfb_server_data;

/* Acquire the semaphore and return it */
sem_t *rfb_get_pool_sem(void)
{
    sem_t *pool_sem = NULL;
    uint32_t idx =0;
    
    if (sem_wait(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        RFB_ERROR_MSG("sem_wait failed for server sem\n");
        return NULL;
    }
    
    for  (idx = 0;idx < g_rfb_server_data.nb_semaphores;idx++)
    {
        if (g_rfb_server_data.sem_pool[idx].isFree == TRUE)
        {
            g_rfb_server_data.sem_pool[idx].isFree = FALSE;
            pool_sem =  &g_rfb_server_data.sem_pool[idx].sem;
            break;
        }
    }
    
    if (sem_post(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        RFB_ERROR_MSG("sem_post failed for server sem\n");
    }
    
    if (pool_sem == NULL)
    {
        RFB_ERROR_MSG("unable to get pool sem\n");
    }
    else
    {
        RFB_DBG_LOW_MSG("pool sem : %p\n",pool_sem);
    }
    return pool_sem;
    
}

/* Release the semaphore back to the pool */
void rfb_release_pool_sem (sem_t *sem)
{
    uint32_t idx =0;
    if (sem_wait(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        RFB_FATAL_MSG("sem_wait failed for server sem\n");
        return ;
    }
    for  (idx = 0;idx < g_rfb_server_data.nb_semaphores;idx++)
    {
        if (sem == &g_rfb_server_data.sem_pool[idx].sem)
        {
            g_rfb_server_data.sem_pool[idx].isFree = TRUE;
            break;
        }
    }
    if (sem_post(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        RFB_FATAL_MSG("sem_post failed for server sem\n");
    }
    
    if (idx == g_rfb_server_data.nb_semaphores)
    {
        RFB_FATAL_MSG("unable to find pool sem\n");
    }
    return ;
}

