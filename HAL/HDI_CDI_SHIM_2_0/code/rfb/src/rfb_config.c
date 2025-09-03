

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
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_config.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : function definitions for reading and providing
*                             of configuration for RFB Server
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

#include "rfb_if.h"
#include "rfb_interface.h"
#include "rfb_config.h"
#include "rfb_common.h"
#include "rfb_debug.h"

/* Reads the config file and returns the configuration thats read */
SYSTEM_STATUS  rfb_read_configuration_file(RFB_ConfigurationParams *rfb_config)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;

    SYSTEMCONFIG_HANDLE config_handle = {0};
    uint32_t buff_len = 0;


    do
    {
        /* Initialise System Config */
        sys_status = SYSTEMCONFIG_Init ();

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("Failed to initialise SYSTEMCONFIG, error :%#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("SYSTEMCONFIG initialised\n");

        /* Open the cfg file */
        sys_status = SYSTEMCONFIG_OpenFile (RFB_SERVER_CONFIG_FILENAME,&config_handle);
        if(SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("Failed to Open the RFB server config file %s, status :%#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("SYSTEMCONFIG_OpenFile initialised\n");

        /* Read the pool name */
        buff_len = sizeof (rfb_config->rfbpoolname) - 1;
        sys_status = SYSTEMCONFIG_GetStringValue(config_handle,"RFB_CONFIGURATION", "RFB_MEM_POOL_NAME",
                                                 &buff_len, rfb_config->rfbpoolname);

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_MEM_POOL_NAME not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_MEM_POOL_NAME : %s\n",rfb_config->rfbpoolname);

        buff_len = sizeof (rfb_config->rfb_server_name) - 1;
        sys_status = SYSTEMCONFIG_GetStringValue(config_handle, "RFB_CONFIGURATION", "RFB_SERVER_NAME",
                                                &buff_len, rfb_config->rfb_server_name);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_SERVER_NAME not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_SERVER_NAME : %s\n",rfb_config->rfb_server_name);

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_MEM_POOL_SIZE",
                                                    &rfb_config->rfb_poolsize);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_MEM_POOL_SIZE not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_MEM_POOL_SIZE : %u Bytes\n",rfb_config->rfb_poolsize);
        if (rfb_config->rfb_poolsize < RFB_SERVER_MIN_MEMPOOL_SIZE )
        {
            RFB_DBG_HIGH_MSG("rfb_poolsize is configured less than minimum (%u bytes)\r\n",RFB_SERVER_MIN_MEMPOOL_SIZE);
            rfb_config->rfb_poolsize = RFB_SERVER_MIN_MEMPOOL_SIZE;
        }


        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_SEM_POOL_SIZE",
                                                    &rfb_config->rfb_sempoolsize);

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_SEM_POOL_SIZE not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_SEM_POOL_SIZE : %u Bytes\n",rfb_config->rfb_sempoolsize);

        if ( rfb_config->rfb_sempoolsize < RFB_SERVER_MIN_SEMPOOL_SIZE )
        {
            RFB_DBG_HIGH_MSG("rfb_poolsize is configured less than minimum (%u bytes)\r\n",RFB_SERVER_MIN_SEMPOOL_SIZE);
            rfb_config->rfb_sempoolsize = RFB_SERVER_MIN_SEMPOOL_SIZE;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_SERVER_THREAD_PRIORITY",
                                                &rfb_config->rfb_server_prio);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_SERVER_THREAD_PRIORITY not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_SERVER_THREAD_PRIORITY : %u \n",rfb_config->rfb_server_prio);


        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_SERVER_THREAD_STACK_SIZE",
                                                    &rfb_config->rfb_server_stack_size);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_SERVER_THREAD_STACK_SIZE not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        

        RFB_DBG_LOW_MSG("RFB_SERVER_THREAD_STACK_SIZE : %u bytes\n",rfb_config->rfb_server_stack_size);
        if ( rfb_config->rfb_server_stack_size < RFB_SERVER_MIN_STACK_SIZE )
        {
            RFB_DBG_HIGH_MSG("RFB_SERVER_THREAD_STACK_SIZE is configured less than RFB_SERVER_MIN_STACK_SIZE\n");
            rfb_config->rfb_server_stack_size = RFB_SERVER_MIN_STACK_SIZE;
        }


        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_MAX_CLIENTS",
                                                &rfb_config->rfb_max_clients);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_MAX_CLIENTS not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_MAX_CLIENTS : %u \n",rfb_config->rfb_max_clients);


        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_SESSION_PORT_NUMBER",
                                                &rfb_config->rfb_session_port_nb);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_SESSION_PORT_NUMBER not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_SESSION_PORT_NUMBER : %u \n",rfb_config->rfb_session_port_nb);

        buff_len = sizeof (rfb_config->rfb_fifo_name) - 1;
        sys_status = SYSTEMCONFIG_GetStringValue(config_handle, "RFB_CONFIGURATION", "RFB_KEY_FIFO_NAME",
                                                &buff_len, rfb_config->rfb_fifo_name);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_KEY_FIFO_NAME not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_KEY_FIFO_NAME : %s\n",rfb_config->rfb_fifo_name);


        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,"RFB_CONFIGURATION", "RFB_AUTO_REFRESH_PERIOD",
                                                    &rfb_config->auto_refresh_period);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG("RFB_AUTO_REFRESH_PERIOD not configured in file %s, Error : %#x\n",
                            RFB_SERVER_CONFIG_FILENAME,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("RFB_AUTO_REFRESH_PERIOD : %u millisec\n",rfb_config->auto_refresh_period);

        if (rfb_generate_key_map(config_handle) < 0)
        {
            RFB_FATAL_MSG("RFB Key mapping is not configured in file %s\n",
                            RFB_SERVER_CONFIG_FILENAME);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
    }while (0);

    return rfb_status;
}

/* Sets up the memman and allocates the necessary buffers */
SYSTEM_STATUS  rfb_memman_setup(RFB_ConfigurationParams *rfb_config,MEMMAN_API_MemoryPoolHandle **pool_handle)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;

    do
    {
        /*MemMan should be initialzed before using MemMan for the first time*/
        sys_status = MEMMAN_API_Init();
        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG ("MEMMAN_API_Init failed ... ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("MEMMAN_API_Init Succeded\n");

        sys_status = MEMMAN_API_MemoryPoolCreateFixedSizeP  (pool_handle,
                                                            rfb_config->rfbpoolname,
                                                            NULL, /*If base address is null memman will allocate the pool memory*/
                                                            rfb_config->rfb_poolsize);

        if ( MEMMAN_API_STATUS_OK != sys_status)
        {
            RFB_FATAL_MSG ("MEMMAN_API_MemoryPoolCreateFixedSizeP failed. PoolName : %s, PoolSize : %u, \
                            ErrorCode : %#x\n",rfb_config->rfbpoolname,rfb_config->rfb_poolsize,sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("MEMMAN_API_MemoryPoolCreateFixedSizeP Succeded.. PoolName : %s, PoolSize : %u\n",
                        rfb_config->rfbpoolname,rfb_config->rfb_poolsize);
    }while(0);

    return rfb_status;
}


/* Creates a queue for communication with the RFB server task */
SYSTEM_STATUS  rfb_itc_setup(SYSTEMITC_API_QUEUE *rfb_queue)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;

    do
    {
        /* Initialise the systemitc module */
        sys_status = SYSTEMITC_API_Init ();
        if (SYSTEMITC_OK  != sys_status)
        {
            RFB_FATAL_MSG ("SYSTEMITC_API_Init failed. ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }

        RFB_DBG_LOW_MSG("SYSTEMITC_API_Init Succeded..\r\n");

        sys_status = SYSTEMITC_API_CreateEventQueue (rfb_queue);
        if (SYSTEMITC_OK != sys_status)
        {
            RFB_FATAL_MSG("SYSTEMITC_API_CreateEventQueue failed, ErrorCode : %#x\n",sys_status);
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("SYSTEMITC_API_CreateEventQueue Succeded..\r\n");
    }while (0);

    return rfb_status;
}

/* Creates a pool of semaphore */
SYSTEM_STATUS rfb_semaphore_setup(MEMMAN_API_MemoryPoolHandle *pool_handle,
                                sem_t *server_sem, RFB_Sempool **pool_sem, uint32_t nb_sem)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    uint32_t idx = 0;

    do
    {
        if (SYSTEM_STATUS_OK != sem_init(server_sem,0,1))
        {
            RFB_FATAL_MSG("Server Sem creation failed\n");
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Server Sem Creation Succeded..\r\n");

        *pool_sem = MEMMAN_API_AllocStaticP(pool_handle,(sizeof (RFB_Sempool) * nb_sem));

        if ( NULL == *pool_sem )
        {
            RFB_FATAL_MSG("Mem allocation failed for Pool sem , size : %u bytes\n", (sizeof (RFB_Sempool) * nb_sem));
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }

        for (idx=0;idx<nb_sem;idx++)
        {
            if (SYSTEM_STATUS_OK != sem_init(&(*pool_sem)[idx].sem,0,0))
            {
                RFB_FATAL_MSG("Pool Sem creation failed\n");
                rfb_status =  RFB_IF_RESOURCE_ERROR;
                break;
            }
            (*pool_sem)[idx].isFree = TRUE;
        }

        if (idx == nb_sem)
        {
            RFB_DBG_LOW_MSG("Pool Sem Creation Succeded..\r\n");
        }
    }while (0);

    return rfb_status;
}

/* Create RFB Server task */
SYSTEM_STATUS rfb_create_task(MEMMAN_API_MemoryPoolHandle *mempool,RFB_ConfigurationParams *rfb_config,
                              void *(*start_routine)(void *arg))
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t  thread;

    memset(&thread, 0, sizeof(thread));

    do
    {
    RFB_DBG_LOW_MSG("StackSize : %u priority:%lu\n",rfb_config->rfb_server_stack_size,rfb_config->rfb_server_prio);
        /*Setting the priority of the thread first*/
        sys_status = SYSTEMUTIL_THR_SetPriority ( &thread, rfb_config->rfb_server_prio);
        if (SYSTEMUTIL_STATUS_OK  != sys_status)
        {
            RFB_FATAL_MSG("SYSTEMUTIL_THR_SetPriority failed\n");
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("SYSTEMUTIL_THR_SetPriority Succeded.. Priority : %u\n",rfb_config->rfb_server_prio);

        /*Setting the stack size of the thread */
        sys_status = SYSTEMUTIL_THR_SetStackSize ( &thread, rfb_config->rfb_server_stack_size);
        if (SYSTEMUTIL_STATUS_OK  != sys_status)
        {
            RFB_FATAL_MSG("SYSTEMUTIL_THR_SetStackSize failed\n");
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("SYSTEMUTIL_THR_SetStackSize Succeded.. StackSize : %u\n",rfb_config->rfb_server_stack_size);

        thread.stackbase  = MEMMAN_API_AllocStaticP(mempool,rfb_config->rfb_server_stack_size);
        if (NULL == thread.stackbase)
        {
            RFB_FATAL_MSG("MEMMAN_API_AllocStaticP failed for thread .stackbase, size , %d\n",rfb_config->rfb_server_stack_size);
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("MEMMAN_API_AllocStaticP Succeded.. Stack base : %#x\n",thread.stackbase);

        sys_status = SYSTEMUTIL_THR_Create (&thread,
                                            "RFB_LISTENER",
                                            start_routine,
                                            (void*) NULL,
                                             (SYSTEMUTIL_CTX_Context) NULL );
        if (SYSTEMUTIL_STATUS_OK  != sys_status)
        {
            RFB_FATAL_MSG("SYSTEMUTIL_THR_Create failed, ErrorCode : %#x\n",sys_status);
            rfb_status =  RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("SYSTEMUTIL_THR_Create Succeded.. \n",thread.stackbase);
    }while (0);
    return rfb_status;
}




