#ifndef _SHIM_MESSAGE_PARSER_H_
#define _SHIM_MESSAGE_PARSER_H_

#include "xtvtypes.h"
#include "type.h"

#define HDI_EV_OFFSET   		0x80000000UL
#define HDI_EV_FILE_ERROR_XT    (HDI_EV_OFFSET + 0x0024)
#define MESSAGE_QUEUE_LENGTH 	500
#define MAX_PLAY_XCONN			2
#define MY_EMPTY_XCON_FLAG		999


typedef enum llt_file_status
{
    LLT_FILE_OK = 0,
    LLT_FILE_EOF = 1,
    LLT_NOT_FOUND = 2,
    LLT_CREATE_FAILURE = 3,
    LLT_DELETE_FAILURE = 4,
    LLT_READ_ERROR = 5,
    LLT_WRITE_ERROR = 6,
    LLT_SHARE_ERROR = 7,
    LLT_RESOURCE_ERROR = 8,
    LLT_FILE_START_OF_FILE = 9,
    LLT_WRITE_DELAY = 10,
	LLT_FIRST_FRAME=11,
	LLT_SPEED_SET=12,
	LLT_UNDERFLOW=13,
	LLT_UNDERFLOW_RECOVERED=14,
	LLT_SET_POSITION=15,
	LLT_DURATION=16
} LLT_FILE_STATUS;

typedef struct _HDI_PL_FILE_ERROR_XT
{
	XCONNECTION xconnection;
    FILE_STATUS error;
}HDI_PL_FILE_ERROR_XT;


extern XULONG ShimMessageParserHandle;


typedef struct _EOF_BOF_MESSAGE
{
	XCONNECTION xconnection;
	LLT_FILE_STATUS fileStatus;
}EOF_BOF_MESSAGE;

typedef struct _MESSAGE_QUEUE
{
	LLT_FILE_STATUS	    messages[MESSAGE_QUEUE_LENGTH];
	ULONG			messageArrivalTime[MESSAGE_QUEUE_LENGTH];
	XBOOL  			messagesDirtyFlag[MESSAGE_QUEUE_LENGTH];
	int 			nextFreeCell ;
	int 			nextReportedMessage ;		
	XCONNECTION 	xconnection;
}MESSAGE_QUEUE;


void ShimMessageParser_Task(void *v);

XSTATUS FreeMessageQueue(_in_ XCONNECTION xconnection);  
XSTATUS CreateMessageQueue(_in_ XCONNECTION xconnection);
XSTATUS CleanMessageQueue(_in_ XCONNECTION xconnection);
void HandleShimMessages(_in_ XBOOL flag);
XSTATUS GetNextMessage(_in_ XCONNECTION xconnection, _out_ LLT_FILE_STATUS* fileStatus, _out_ ULONG* arrivalTimeDiffInMill);
XSTATUS ReadMessage(_in_ XCONNECTION xconnection, _in_ LLT_FILE_STATUS fileStatus, _in_ ULONG arrivalTimeDiffInMilli);
XBOOL CheckNextMessage(_in_ XCONNECTION xconnection, _in_ LLT_FILE_STATUS fileStatus, _in_ ULONG arrivalTimeDiffInMilli);

#endif

