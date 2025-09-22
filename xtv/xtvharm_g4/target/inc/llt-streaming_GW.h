#ifndef _LLT_STREAMING_GW_H_
#define _LLT_STREAMING_GW_H_


#include <stdarg.h>
#include <ctype.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h> 
#include <errno.h>

#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "type.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "llt_vgc.h"

/*Command to be set for MESSAGE_TYPE_COMMAND (Test case from 101 - 199, Common cases 201 - 299)*/
#define CMD_START_SIMPLE_LIVE_TEST		 		101
#define CMD_START_SIMPLE_PLAYBACK_TEST 		102

#define GW_IP  "10.197.43.235"     /*  REVISIT to make it project configurable */

#define COMMAND_OK						200
#define COMMAND_ERROR					201
#define CMD_LLT_TEST_START_OK 			202
#define CMD_LLT_TEST_START_ERROR 		203
#define CMD_LLT_TEST_START_CLEANUP		204
#define CMD_LLT_TEST_CLEANUP_OK 		205
#define CMD_LLT_TEST_CLEANUP_ERROR 		206
#define CMD_DESTROY_CONNECTION			207

//Command to be set for MESSAGE_TYPE_DATA
#define DATA_TYPE_STREAM				301
#define DATA_TYPE_MESSAGE				302

//Command to be set for other MESSAGE_TYPE_*
#define COMMAND_NOT_VALID				401


#define TCP_PORT 5000
#define MAX_CLIENT_SUPPORTED 1


/*Message type for Message Queue*/
#define MESSAGE_FROM_SERVER 1
#define MESSAGE_FROM_CLIENT 2
#define MESSAGE_TEST_RESULT 3
#define MESSAGE_TEST_START  4


#define MSG_START_TEST "start test"
#define MSG_RECEIVE_OK "OK"

#define GW_TEST_PASSED 1
#define GW_TEST_FAILED 2


#define TEST_SIMPLE_LIVE 1
#define TEST_PLAYBACK_CONNECTION 2


typedef struct _CLIENT_INFO_
{
	int is_used;
	int client_id;
	int msgQid;
	pthread_t thread_id;
}CLIENT_INFO;



typedef struct _TEST_PARAMS_
{
	int 	test_to_run;
	int 	streamtype;
}TEST_PARAMS;


typedef union _MSG_TYPE_UNION_
{    
	char message[1024];    
	int  result;    
	TEST_PARAMS test_param;
}MSG_TYPE_UNION;


typedef struct _MESSAGE_QUEUE_BUFFER_
{
	long    msg_type;
	MSG_TYPE_UNION u;	
}MESSAGE_QUEUE_BUFFER;


typedef struct _GW_TEST_PARAM_
{
	int client;
	int type_of_test;
	int streamtype;
}GW_TEST_PARAM;

typedef struct _PMT_DATA_
{   
	int video_pid;   
	int audio_pid;
	int pcr_pid;
	XL_ENCODING_TYPE video_enc_type;   
	XL_AUDIO_TYPE audio_enc_type;
}PMT_DATA;

typedef struct _IDENTIFIER_DATA_
{   
	int udn_id;   
	int cm_id;
	char http_request_id[128];
}IDENTIFIER_DATA;

typedef union _MESSAGE_DATA_UNION_
{    
	char message[1024];    
	PMT_DATA pmt;    
	IDENTIFIER_DATA identifer;
	uint32_t sessionId;
	LLT_DRM_LicenseData LicensData;
	
}MESSAGE_DATA_UNION;

typedef enum _MESSAGE_TYPE_
{   
	MESSAGE_TYPE_INVALID = 0,
	MESSAGE_TYPE_COMMAND, 		/*Send Acknowledgement etc.*/
	MESSAGE_TYPE_DATA,   		/*Send only data like lincense blob, stream data */
	MESSAGE_TYPE_PMT_DATA,  	/*Send PMT data*/
	MESSAGE_TYPE_IDENTIFIER,	/*Send Identifier*/   
	MESSAGE_TYPE_SESSION_ID,	/*Send Client SAC 4 session Id*/ 
	MESSAGE_TYPE_LICENSE_DATA,	/*Send License data to client*/ 
	MESSAGE_TYPE_LAST
	
}MESSAGE_TYPE;

typedef struct _MESSAGE_
{        
	MESSAGE_TYPE mgs_type;		
	int cmd;        
	int payload_length;       
	MESSAGE_DATA_UNION data;
}MESSAGE;


XSTATUS LLT_GW_TEST(GW_TEST_PARAM *test_param,int number_of_client);
XSTATUS client_init(int streamtype);
XSTATUS getSessionId (int client_fd,uint32_t * SesId);
XSTATUS sendSessionId (int client_fd,uint32_t SesId);


#endif


