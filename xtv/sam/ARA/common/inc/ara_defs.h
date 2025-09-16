#ifndef __MYDEFS_H__
#define __MYDEFS_H__

#ifdef WIN32 
#include <winsock.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#endif
#include "xtvtypes.h"
#include "xdebug_ng.h"


#define READ_SIZE					128
#define MAX_FILE_NAME_LEN			255
#define MAX_DGRAM_LEN				60000
#define NDS_ARA_SRVR_TCP_PORT		38767
#define MAX_TASKS_LIMIT				(8)
#define MAX_TCP_WINDOW_SIZE 		(128 * 1024) /* 128 kilobytes */
#define TCP_KEEPALIVE_PROBES		2
#define TCP_KEEPALIVE_IDLE			10
#define TCP_KEEPALIVE_INTERVAL		5
#define ARAS_MAX_CONNECTED_CIENTS 	1
#define TCP_CLIENT_TIMEOUT_SECS	 	1
#define TCP_CLIENT_TIMEOUT_MSECS 	0
#define MAX_RETRY_ON_ERROR			5

#ifdef ARA_MAX_RETRY_ON_EAGAIN
#define MAX_RETRY_ON_EAGAIN  (ARA_MAX_RETRY_ON_EAGAIN)
#else   /* ARA_MAX_RETRY_ON_EAGAIN */
#define MAX_RETRY_ON_EAGAIN  (0)
#endif   /* ARA_MAX_RETRY_ON_EAGAIN */

#ifdef WIN32 
#define MAX_CHUNK_SIZE 				1024
#else
#define MAX_CHUNK_SIZE 				770048
#endif
#define NDS_ARA_SERVER_IP 			"10.201.126.136"

/*Not used defines*/
#if 0
#define NDS_ARA_SERVER_IP 			"10.201.126.43"
#define MAX_CLIENT_DATA_SIZE 		1540096 /*5000000*/
#endif /* 0 */



#if 0
#define NDS_ARA_DEBUG_ENABLED 0
#ifdef NDS_ARA_DEBUG_ENABLED
#define NDS_ARA_DEBUG printf
#else
#define NDS_ARA_DEBUG print_debugs
#endif
#endif /* 0 */

typedef struct _client_t 
{
	struct sockaddr_in addr;
	XLONG    fd;
} client_t;


#endif
