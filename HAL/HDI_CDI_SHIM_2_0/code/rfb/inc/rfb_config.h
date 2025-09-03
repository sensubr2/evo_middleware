#ifndef __RFB_CONFIG_H__
#define __RFB_CONFIG_H__


#include "rfb_if.h"
#include "rfb_interface.h"
#define RFB_RFB_PROTOCOL_TIMEOUT (2000) /*unit in millisec. 2 sec timeout*/


 
#define RFB_SERVER_MIN_SEMPOOL_SIZE 5  /* Minimum nb of semaphores needed to be in pool - Configurable */
#define MAX_NB_KEYDOWN_EVENTS       4  /* Max nb of key down events that can be buffered - configurable */
#define RFB_SERVER_MIN_MEMPOOL_SIZE 4096 /* Min memory pool size -configurable */
#define RFB_SERVER_MIN_STACK_SIZE   2048 /* Min stack size requirement - Configurable*/

#define RFB_SERVER_CONFIG_FILENAME  "rfb.cfg"  /* Configuration file where the RFB config is available */
#define RFB_SERVER_NAME_LENGTH      20         /* Length of the server name */
#define RFB_FIFO_NAME_LENGTH        50
#define RFB_POOL_NAME_LENGTH        30         /* Length of the memory pool name */

#define MAX_NB_FB_UPDATE_REQUEST    20         /* max nb of FB Update requests */
#define MAX_NB_DIRTY_RECTANGLES     10         /* Max nb of dirty rectangles */


#define RFB_SERVER_PROTOCOL_MAJOR_NB     3     /* Major nb of supported RFB protocol */
#define RFB_SERVER_PROTOCOL_MINOR_NB     8     /* Minor nb of supported RFB Protocol */
#define RFB_SERVER_SUPPORTED_ENCODING    0   /* No encoding supported */



/* Structure holding all the configurable entities read from the config file */
typedef struct RFB_ConfigurationParams_t
{
    char        rfbpoolname[RFB_POOL_NAME_LENGTH];  /* Memory Pool Name */
    char        rfb_server_name[RFB_SERVER_NAME_LENGTH]; /* Server name , which will be sent to the cllients during serverinit message */
    char        rfb_fifo_name[RFB_FIFO_NAME_LENGTH];
    uint32_t    rfb_poolsize; /* Memory pool size */
    uint32_t    rfb_sempoolsize; /* Nb of semaphores in sem pool */
    uint32_t    rfb_server_prio; /* RFB Server task priority */
    uint32_t    rfb_server_stack_size; /* Server stack size */
    uint32_t    rfb_max_clients; /* Max possible clients  */
    uint32_t    rfb_session_port_nb; /* Socket communication port number */
    uint32_t    auto_refresh_period;  /* auto refresh period */
}RFB_ConfigurationParams;

/* Reads the config file and returns the configuration thats read */
SYSTEM_STATUS  rfb_read_configuration_file(RFB_ConfigurationParams *rfb_config);

/* Sets up the memman and allocates the necessary buffers */
SYSTEM_STATUS  rfb_memman_setup(RFB_ConfigurationParams *rfb_config,MEMMAN_API_MemoryPoolHandle **pool_handle);

/* Creates a queue for communication with the RFB server task */
SYSTEM_STATUS  rfb_itc_setup(SYSTEMITC_API_QUEUE *rfb_queue);

/* Creates a pool of semaphore */
SYSTEM_STATUS  rfb_semaphore_setup(MEMMAN_API_MemoryPoolHandle *pool_handle,
                                sem_t *server_sem, RFB_Sempool **pool_sem, uint32_t nb_sem);

/* Create RFB Server task */
SYSTEM_STATUS  rfb_create_task(MEMMAN_API_MemoryPoolHandle *mempool,RFB_ConfigurationParams *rfb_config,
                              void *(*start_routine)(void *arg));

#endif

