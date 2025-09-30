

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
*  File Name           		: vnc_config.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: function definitions for reading and providing
*                             of configuration for VNC Server
******************************************************************************/

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <poll.h>
#include <netinet/in.h>
#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "vnc_if.h"
#include "vnc_interface.h"
#include "vnc_config.h"
#include "vnc_common.h"
#include "vnc_debug.h"

/* Reads the config file and returns the configuration thats read */
SYSTEM_STATUS  vnc_read_configuration_file(VNC_ConfigurationParams *vnc_config)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;

    SYSTEMCONFIG_HANDLE config_handle = {0};
    uint32_t buff_len = 0;


    do
    {
        /* Initialise System Config */
        sys_status = SYSTEMCONFIG_Init ();

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("Failed to initialise SYSTEMCONFIG, error :%#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("SYSTEMCONFIG initialised\n");

        /* Open the cfg file */
        sys_status = SYSTEMCONFIG_OpenFile (VNC_SERVER_CONFIG_FILENAME,&config_handle);
        if(SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("Failed to Open the VNC server config file %s, status :%#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("SYSTEMCONFIG_OpenFile initialised\n");

        /* Read the pool name */
        buff_len = sizeof (vnc_config->vncpoolname) - 1;
        sys_status = SYSTEMCONFIG_GetStringValue(config_handle,"VNC_CONFIGURATION", "VNC_MEM_POOL_NAME",
                                                 &buff_len, vnc_config->vncpoolname);

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_MEM_POOL_NAME not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("VNC_MEM_POOL_NAME : %s\n",vnc_config->vncpoolname);

        buff_len = sizeof (vnc_config->vnc_server_name) - 1;
        sys_status = SYSTEMCONFIG_GetStringValue(config_handle, "VNC_CONFIGURATION", "VNC_SERVER_NAME",
                                                &buff_len, vnc_config->vnc_server_name);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_SERVER_NAME not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("VNC_SERVER_NAME : %s\n",vnc_config->vnc_server_name);

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"VNC_CONFIGURATION", "VNC_MEM_POOL_SIZE",
                                                    &vnc_config->vnc_poolsize);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_MEM_POOL_SIZE not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("VNC_MEM_POOL_SIZE : %u Bytes\n",vnc_config->vnc_poolsize);
        if (vnc_config->vnc_poolsize < VNC_SERVER_MIN_MEMPOOL_SIZE )
        {
            VNC_DBG_HIGH_MSG("vnc_poolsize is configured less than minimum (%u bytes)\r\n",VNC_SERVER_MIN_MEMPOOL_SIZE);
            vnc_config->vnc_poolsize = VNC_SERVER_MIN_MEMPOOL_SIZE;
        }


        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"VNC_CONFIGURATION", "VNC_SEM_POOL_SIZE",
                                                    &vnc_config->vnc_sempoolsize);

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_SEM_POOL_SIZE not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("VNC_SEM_POOL_SIZE : %u Bytes\n",vnc_config->vnc_sempoolsize);

        if ( vnc_config->vnc_sempoolsize < VNC_SERVER_MIN_SEMPOOL_SIZE )
        {
            VNC_DBG_HIGH_MSG("vnc_poolsize is configured less than minimum (%u bytes)\r\n",VNC_SERVER_MIN_SEMPOOL_SIZE);
            vnc_config->vnc_sempoolsize = VNC_SERVER_MIN_SEMPOOL_SIZE;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"VNC_CONFIGURATION", "VNC_SERVER_THREAD_PRIORITY",
                                                &vnc_config->vnc_server_prio);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_SERVER_THREAD_PRIORITY not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("VNC_SERVER_THREAD_PRIORITY : %u \n",vnc_config->vnc_server_prio);

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"VNC_CONFIGURATION", "VNC_SERVER_THREAD_STACK_SIZE",
                                                    &vnc_config->vnc_server_stack_size);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_SERVER_THREAD_STACK_SIZE not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        VNC_DBG_LOW_MSG("VNC_SERVER_THREAD_STACK_SIZE : %u bytes\n",vnc_config->vnc_server_stack_size);
        if ( vnc_config->vnc_server_stack_size < VNC_SERVER_MIN_STACK_SIZE )
        {
            VNC_DBG_HIGH_MSG("VNC_SERVER_THREAD_STACK_SIZE is configured less than VNC_SERVER_MIN_STACK_SIZE\n");
            vnc_config->vnc_server_stack_size = VNC_SERVER_MIN_STACK_SIZE;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"VNC_CUSTOMIZATION", "VNC_MAX_KEY_EVENT_BUFFER",
                                                    &vnc_config->vnc_max_key_buffer);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG("VNC_MAX_KEY_EVENT_BUFFER not configured in file %s, Error : %#x\n",
                            VNC_SERVER_CONFIG_FILENAME,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("VNC_MAX_KEY_EVENT_BUFFER : %u bytes\n",vnc_config->vnc_max_key_buffer);
    }while (0);

    return vnc_status;
}

/* Sets up the memman and allocates the necessary buffers */
SYSTEM_STATUS  vnc_memman_setup(VNC_ConfigurationParams *vnc_config,MEMMAN_API_MemoryPoolHandle **pool_handle)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;

    do
    {
        /*MemMan should be initialzed before using MemMan for the first time*/
        sys_status = MEMMAN_API_Init();
        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG ("MEMMAN_API_Init failed ... ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("MEMMAN_API_Init Succeded\n");

        sys_status = MEMMAN_API_MemoryPoolCreateFixedSizeP  (pool_handle,
                                                            vnc_config->vncpoolname,
                                                            NULL, /*If base address is null memman will allocate the pool memory*/
                                                            vnc_config->vnc_poolsize);

        if ( MEMMAN_API_STATUS_OK != sys_status)
        {
            VNC_FATAL_MSG ("MEMMAN_API_MemoryPoolCreateFixedSizeP failed. PoolName : %s, PoolSize : %u, \
                            ErrorCode : %#x\n",vnc_config->vncpoolname,vnc_config->vnc_poolsize,sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("MEMMAN_API_MemoryPoolCreateFixedSizeP Succeded.. PoolName : %s, PoolSize : %u\n",
                        vnc_config->vncpoolname,vnc_config->vnc_poolsize);
    }while(0);

    return vnc_status;
}

/* Creates a queue for communication with the VNC server task */
SYSTEM_STATUS  vnc_itc_setup(SYSTEMITC_API_QUEUE *vnc_queue)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;

    do
    {
        /* Initialise the systemitc module */
        sys_status = SYSTEMITC_API_Init ();
        if (SYSTEMITC_OK  != sys_status)
        {
            VNC_FATAL_MSG ("SYSTEMITC_API_Init failed. ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        VNC_DBG_LOW_MSG("SYSTEMITC_API_Init Succeded..\r\n");

        sys_status = SYSTEMITC_API_CreateEventQueue (vnc_queue);
        if (SYSTEMITC_OK != sys_status)
        {
            VNC_FATAL_MSG("SYSTEMITC_API_CreateEventQueue failed, ErrorCode : %#x\n",sys_status);
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("SYSTEMITC_API_CreateEventQueue Succeded..\r\n");
    }while (0);

    return vnc_status;
}

/* Creates a pool of semaphore */
SYSTEM_STATUS vnc_semaphore_setup(MEMMAN_API_MemoryPoolHandle *pool_handle,
                                sem_t *server_sem, VNC_Sempool **pool_sem, uint32_t nb_sem)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    uint32_t idx = 0;

    do
    {
        if (SYSTEM_STATUS_OK != sem_init(server_sem,0,1))
        {
            VNC_FATAL_MSG("Server Sem creation failed\n");
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Server Sem Creation Succeded..\r\n");

        *pool_sem = MEMMAN_API_AllocStaticP(pool_handle,(sizeof (VNC_Sempool) * nb_sem));

        if ( NULL == *pool_sem )
        {
            VNC_FATAL_MSG("Mem allocation failed for Pool sem , size : %u bytes\n", (sizeof (VNC_Sempool) * nb_sem));
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }

        for (idx=0;idx<nb_sem;idx++)
        {
            if (SYSTEM_STATUS_OK != sem_init(&(*pool_sem)[idx].sem,0,0))
            {
                VNC_FATAL_MSG("Pool Sem creation failed\n");
                vnc_status =  VNC_IF_RESOURCE_ERROR;
                break;
            }
            (*pool_sem)[idx].isFree = TRUE;
        }

        if (idx == nb_sem)
        {
            VNC_DBG_LOW_MSG("Pool Sem Creation Succeded..\r\n");
        }
    }while (0);

    return vnc_status;
}

/* Create VNC Server task */
SYSTEM_STATUS vnc_create_task(MEMMAN_API_MemoryPoolHandle *mempool,VNC_ConfigurationParams *vnc_config,
                              void *(*start_routine)(void *arg))
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t  thread;

    memset(&thread, 0, sizeof(thread));

    do
    {
        /*Setting the priority of the thread first*/
        sys_status = SYSTEMUTIL_THR_SetPriority ( &thread, vnc_config->vnc_server_prio);
        if (SYSTEMUTIL_STATUS_OK  != sys_status)
        {
            VNC_FATAL_MSG("SYSTEMUTIL_THR_SetPriority failed\n");
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("SYSTEMUTIL_THR_SetPriority Succeded.. Priority : %u\n",vnc_config->vnc_server_prio);

        /*Setting the stack size of the thread */
        sys_status = SYSTEMUTIL_THR_SetStackSize ( &thread, vnc_config->vnc_server_stack_size);
        if (SYSTEMUTIL_STATUS_OK  != sys_status)
        {
            VNC_FATAL_MSG("SYSTEMUTIL_THR_SetStackSize failed\n");
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("SYSTEMUTIL_THR_SetStackSize Succeded.. StackSize : %u\n",vnc_config->vnc_server_stack_size);

        thread.stackbase  = MEMMAN_API_AllocStaticP(mempool,vnc_config->vnc_server_stack_size);
        if (NULL == thread.stackbase)
        {
            VNC_FATAL_MSG("MEMMAN_API_AllocStaticP failed for thread .stackbase, size : %u\n",mempool,vnc_config->vnc_server_stack_size);
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("MEMMAN_API_AllocStaticP Succeded.. Stack base : %#x\n",thread.stackbase);

        sys_status = SYSTEMUTIL_THR_Create (&thread,
                                            "VNC_LISTENER",
                                            start_routine,
                                            (void*) NULL,
                                             (SYSTEMUTIL_CTX_Context) NULL );
        if (SYSTEMUTIL_STATUS_OK  != sys_status)
        {
            VNC_FATAL_MSG("SYSTEMUTIL_THR_Create failed, ErrorCode : %#x\n",sys_status);
            vnc_status =  VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("SYSTEMUTIL_THR_Create Succeded.. \n",thread.stackbase);
    }while (0);
    return vnc_status;
}

