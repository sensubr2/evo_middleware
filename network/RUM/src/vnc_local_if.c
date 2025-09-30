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
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_local_if.c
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

#include "vnc_if.h"
#include "vnc_common.h"
#include "vnc_interface.h"
#include "vnc_fb.h"
#include "vnc_config.h"
#include "vnc_debug.h"
#include "vnc_client.h"
#include "vnc_server.h"

extern VNC_ServerInfo g_vnc_server_data;

/* Acquire the semaphore and return it */
sem_t *vnc_get_pool_sem(void)
{
    sem_t *pool_sem = NULL;
    uint32_t idx =0;
    
    if (sem_wait(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        VNC_ERROR_MSG("sem_wait failed for server sem\n");
        return NULL;
    }
    
    for  (idx = 0;idx < g_vnc_server_data.nb_semaphores;idx++)
    {
        if (g_vnc_server_data.sem_pool[idx].isFree == TRUE)
        {
            g_vnc_server_data.sem_pool[idx].isFree = FALSE;
            pool_sem =  &g_vnc_server_data.sem_pool[idx].sem;
            break;
        }
    }
    
    if (sem_post(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        VNC_ERROR_MSG("sem_post failed for server sem\n");
    }
    
    if (pool_sem == NULL)
    {
        VNC_ERROR_MSG("unable to get pool sem\n");
    }
    else
    {
        VNC_DBG_LOW_MSG("pool sem : %p\n",pool_sem);
    }
    return pool_sem;
    
}

/* Release the semaphore back to the pool */
void vnc_release_pool_sem (sem_t *sem)
{
    uint32_t idx =0;
    if (sem_wait(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        VNC_FATAL_MSG("sem_wait failed for server sem\n");
        return ;
    }
    for  (idx = 0;idx < g_vnc_server_data.nb_semaphores;idx++)
    {
        if (sem == &g_vnc_server_data.sem_pool[idx].sem)
        {
            g_vnc_server_data.sem_pool[idx].isFree = TRUE;
            break;
        }
    }
    if (sem_post(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
    {
        VNC_FATAL_MSG("sem_post failed for server sem\n");
    }
    
    if (idx == g_vnc_server_data.nb_semaphores)
    {
        VNC_FATAL_MSG("unable to find pool sem\n");
    }
    return ;
}

