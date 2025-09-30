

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
*  File Name           		: vnc_config.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Macros, structures and function declaration for reading and providing
*                             of configuration for VNC Server
******************************************************************************/
#ifndef __VNC_CONFIG_H__
#define __VNC_CONFIG_H__


#define VNC_RFB_PROTOCOL_TIMEOUT (2000) /*unit in millisec. 2 sec timeout*/



#define VNC_SERVER_MIN_SEMPOOL_SIZE 5  /* Minimum nb of semaphores needed to be in pool - Configurable */
#define MAX_NB_KEYDOWN_EVENTS       4  /* Max nb of key down events that can be buffered - configurable */
#define VNC_SERVER_MIN_MEMPOOL_SIZE 4096 /* Min memory pool size -configurable */
#define VNC_SERVER_MIN_STACK_SIZE   2048 /* Min stack size requirement - Configurable*/

#define VNC_SERVER_CONFIG_FILENAME  "rum.cfg"  /* Configuration file where the VNC config is available */
#define VNC_SERVER_NAME_LENGTH      20         /* Length of the server name */
#define VNC_POOL_NAME_LENGTH        30         /* Length of the memory pool name */

#define MAX_NB_FB_UPDATE_REQUEST    20         /* max nb of FB Update requests */
#define MAX_NB_DIRTY_RECTANGLES     10         /* Max nb of dirty rectangles */


#define VNC_SERVER_PROTOCOL_MAJOR_NB     3     /* Major nb of supported RFB protocol */
#define VNC_SERVER_PROTOCOL_MINOR_NB     8     /* Minor nb of supported RFB Protocol */
#define VNC_SERVER_SUPPORTED_ENCODING    0   /* No encoding supported */



/* Structure holding all the configurable entities read from the config file */
typedef struct VNC_ConfigurationParams_t
{
    char        vncpoolname[VNC_POOL_NAME_LENGTH];  /* Memory Pool Name */
    char        vnc_server_name[VNC_SERVER_NAME_LENGTH]; /* Server name , which will be sent to the cllients during serverinit message */
    uint32_t    vnc_poolsize; /* Memory pool size */
    uint32_t    vnc_sempoolsize; /* Nb of semaphores in sem pool */
    uint32_t    vnc_server_prio; /* VNC Server task priority */
    uint32_t    vnc_server_stack_size; /* Server stack size */
    uint32_t    vnc_max_key_buffer;  /* nb of key down events to be hold */
}VNC_ConfigurationParams;

/* Reads the config file and returns the configuration thats read */
SYSTEM_STATUS  vnc_read_configuration_file(VNC_ConfigurationParams *vnc_config);

/* Sets up the memman and allocates the necessary buffers */
SYSTEM_STATUS  vnc_memman_setup(VNC_ConfigurationParams *vnc_config,MEMMAN_API_MemoryPoolHandle **pool_handle);

/* Creates a queue for communication with the VNC server task */
SYSTEM_STATUS  vnc_itc_setup(SYSTEMITC_API_QUEUE *vnc_queue);

/* Creates a pool of semaphore */
SYSTEM_STATUS  vnc_semaphore_setup(MEMMAN_API_MemoryPoolHandle *pool_handle,
                                sem_t *server_sem, VNC_Sempool **pool_sem, uint32_t nb_sem);

/* Create VNC Server task */
SYSTEM_STATUS  vnc_create_task(MEMMAN_API_MemoryPoolHandle *mempool,VNC_ConfigurationParams *vnc_config,
                              void *(*start_routine)(void *arg));

#endif

