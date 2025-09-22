/*****************************************************************************\
\Include files
\*****************************************************************************/
/*include files*/
#include <string.h>
#include <stdio.h>

#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "harmonizer.h"
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xporting.h"
#include "devmgr.h"
#include "harmutil.h"
#include "xtvfsapi.h"

#include "shimmessageparser.h"



XDEBUG_DEFINE_VAR(SHIM_MESSAGE_PARSER)
XDEBUG_DEFINE_FILE(__FILE__, SHIM_MESSAGE_PARSER)

/*****************************************************************************\
\Constants
\*****************************************************************************/
static const char *SHIM_MESSAGE_PARSER_VersionString = "@(#) " __FILE__ " " __DATE__ "@" __TIME__ " ";

/*public variables*/
XULONG ShimMessageParserHandle;

/*private variables*/
static MESSAGE_QUEUE messagesQueue [MAX_PLAY_XCONN];
static XBOOL handleMessagesFlag = XTRUE;
static ULONG timeTickPerSecond ;


/*private function */
static XBOOL GetNextFreeCell(_in_ XCONNECTION xconnection, _out_ int* messageQueueIndex);
static void InitializeMessageQueue(_in_out_ MESSAGE_QUEUE* messageQueue);
char * Convert_LLT_File_Status_To_String(LLT_FILE_STATUS status);
void ShimMessageParser_Task(void *v)
{
	int myIndex = 0 ;
	int res = 9 ;
	EOF_BOF_MESSAGE message;
	message.fileStatus = 0;
	message.xconnection = 0;
	int messageQueueIndex = 0;
	ULONG currTime = 0;

	//register to XDEBUG
    (void) XDEBUG_REGISTER(SHIM_MESSAGE_PARSER, XTRUE, EXTRA_DEBUG, SHIM_MESSAGE_PARSER_VersionString, XDEBUG_UNIT_TEST_NONE);
	XDEBUG_DEFINE_FUNC(ShimMessageParser_Task);


	timeTickPerSecond = X_NDS_OS_Time_Tick_Per_Sec();

	//initialization
	for (myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex++)
	{
		InitializeMessageQueue(&messagesQueue[myIndex]);
	}

	while (1)
	{
		message.fileStatus = 0;
		message.xconnection = 0;
		res = X_NDS_OS_Get_MessageEx(ShimMessageParserHandle,(void *)&message,sizeof(EOF_BOF_MESSAGE));

		if (XSTATUS_OK != res)
		{
			XDEBUG_ERROR_0(0u, "Encountered an error upon calling X_NDS_OS_Get_MessageEx");
		}
		else
		{
			currTime = X_NDS_OS_Get_Time_In_Ticks();
			if ( handleMessagesFlag == XTRUE )
			{
				XDEBUG_MILESTONE_4(0u, "INFO: Got new message: xconnection = %d, fileStatus = %d (%s), time = %lu",message.xconnection,message.fileStatus,Convert_LLT_File_Status_To_String(message.fileStatus),currTime);
				if( XTRUE == GetNextFreeCell(message.xconnection,&messageQueueIndex) )
				{

/*
    FILE_EOF = 1,
    NOT_FOUND = 2,
    CREATE_FAILURE = 3,
    DELETE_FAILURE = 4,
    READ_ERROR = 5,
    WRITE_ERROR = 6,
    SHARE_ERROR = 7,
    RESOURCE_ERROR = 8,
    FILE_START_OF_FILE = 9,
*/
					messagesQueue[messageQueueIndex].messages[messagesQueue[messageQueueIndex].nextFreeCell] = message.fileStatus;
					messagesQueue[messageQueueIndex].messagesDirtyFlag[messagesQueue[messageQueueIndex].nextFreeCell] = 1;
					messagesQueue[messageQueueIndex].messageArrivalTime[messagesQueue[messageQueueIndex].nextFreeCell] = currTime;
					messagesQueue[messageQueueIndex].nextFreeCell++;
					messagesQueue[messageQueueIndex].nextFreeCell = messagesQueue[messageQueueIndex].nextFreeCell%MESSAGE_QUEUE_LENGTH;
				}
				else
				{
					XDEBUG_ERROR_0(0u, "ERROR: encountered some kind of error upon call to GetNextFreeCell function");
				}
			}
			else
			{
				XDEBUG_HIGH_REPORT_0(0u,"handleMessagesFlag is set to XFALSE therefor ignoring new messages");
			}
		}
	}
}
void HandleShimMessages(_in_ XBOOL flag)
{
	XDEBUG_DEFINE_FUNC(HandleShimMessages);
//	XDEBUG_APIENTER_1(0u,"flag = %d",flag);
	handleMessagesFlag = flag;
}
XSTATUS CreateMessageQueue(_in_ XCONNECTION xconnection)
{
	int myIndex = 0;
	int freeCell = -1;

	XDEBUG_DEFINE_FUNC(CreateMessageQueue);
//	XDEBUG_APIENTER_1(0u,"xconnection = %d",xconnection);

	//first check if this connection is not already present in the DB -> return error
	for (myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex ++)
	{
		if( messagesQueue[myIndex].xconnection == MY_EMPTY_XCON_FLAG)
		{
			if( freeCell == -1 )
			{
				freeCell = myIndex;
			}
		}
		else if( messagesQueue[myIndex].xconnection == xconnection)
		{
			XDEBUG_ERROR_1(0u,"ERROR: xconnection %d already present in the DB",xconnection);
			return XSTATUS_PARAM_ERROR;
		}
	}
	if (freeCell == -1)
	{
		XDEBUG_ERROR_1(0u, "ERROR: There is no more free space in the DB for new xconnection = %d",xconnection);
		return XSTATUS_ERROR;
	}
	InitializeMessageQueue(&messagesQueue[freeCell]);
	messagesQueue[freeCell].xconnection = xconnection;
	XDEBUG_HIGH_REPORT_0(0u,"CreateMessageQueue finished with success");
	return XSTATUS_OK;
}
XSTATUS FreeMessageQueue( _in_ XCONNECTION xconnection)  //can call free without calling clean
{
	int myIndex = 0;

	XDEBUG_DEFINE_FUNC(FreeMessageQueue);
//	XDEBUG_APIENTER_1(0u,"xconnection = %d",xconnection);

	for (myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex ++)
	{
		if( messagesQueue[myIndex].xconnection == xconnection)
		{
			messagesQueue[myIndex].xconnection = MY_EMPTY_XCON_FLAG;
			XDEBUG_MILESTONE_1(0u,"xconnection %d was successfuly freed from the DB",xconnection);
			return XSTATUS_OK;
		}
	}
	XDEBUG_ERROR_1(0u, "ERROR: could not find xconnection %d in the DB",xconnection);
	return XSTATUS_PARAM_ERROR;

}
void InitializeMessageQueue( _in_out_ MESSAGE_QUEUE* messageQueue)
{
	int myIndex = 0 ;
	XDEBUG_DEFINE_FUNC(InitializeMessageQueue);

	for (myIndex = 0 ; myIndex < MESSAGE_QUEUE_LENGTH; myIndex++)
	{
		messageQueue->messages[myIndex] = 0;
		messageQueue->messagesDirtyFlag[myIndex] = 0 ;
		messageQueue->messageArrivalTime[myIndex] = 0 ;
	}
	messageQueue->nextFreeCell = 0 ;
	messageQueue->nextReportedMessage = 0 ;
	messageQueue->xconnection = MY_EMPTY_XCON_FLAG ;
}
static XBOOL GetNextFreeCell( _in_ XCONNECTION xconnection, _out_ int* messageQueueIndex)
{
	int localMessageQueueIndex = 0;
	int counter = 0 ;
	XBOOL found = XFALSE;

	XDEBUG_DEFINE_FUNC(GetNextFreeCell);

//	XDEBUG_APIENTER_2(0u,"ARGUMENTS: xconnection = %d, messageQueueIndex = %d",xconnection,(*messageQueueIndex));

	for ( localMessageQueueIndex = 0 ; localMessageQueueIndex < MAX_PLAY_XCONN; localMessageQueueIndex++)
	{
		if (messagesQueue[localMessageQueueIndex].xconnection == xconnection)
		{
			XDEBUG_MILESTONE_1(0u,"INFO: localMessageQueueIndex = %d ",localMessageQueueIndex);

			*messageQueueIndex = localMessageQueueIndex;
			found = XTRUE;
			break;
		}
		else
		{
			XDEBUG_MILESTONE_3(0u,"messagesQueue[%d].xconnection = %d did not match xconnection %d",localMessageQueueIndex,messagesQueue[localMessageQueueIndex].xconnection,xconnection);
		}
	}
	//this is an error case. we could not allocate the propper xconnection and neither a free cell
	if ( XFALSE == found )
	{
		XDEBUG_ERROR_1(0u,"ERROR: Given xconnection %d doesn't exist in the messageQueue DB, neither there is a free cell to hold the new xconnection",xconnection);
		return XFALSE;
	}

 	for(counter = 1 ;  ( (counter <= MESSAGE_QUEUE_LENGTH) &&  ( (messagesQueue[*messageQueueIndex].messagesDirtyFlag[messagesQueue[*messageQueueIndex].nextFreeCell]) !=0 )  )  ; counter++)
	{
		XDEBUG_MILESTONE_1(0u,"INFO: counter = %d ",counter);

		messagesQueue[*messageQueueIndex].nextFreeCell++;
		messagesQueue[*messageQueueIndex].nextFreeCell = messagesQueue[*messageQueueIndex].nextFreeCell%MESSAGE_QUEUE_LENGTH;

		XDEBUG_MILESTONE_1(0u,"INFO: messagesQueue[*messageQueueIndex].nextFreeCell = %d ",messagesQueue[*messageQueueIndex].nextFreeCell);
 	}
	if (counter <= MESSAGE_QUEUE_LENGTH)
	{
		XDEBUG_MILESTONE_2(0u,"INFO: NextFreeCell (For Xcon %d) was set to %d",xconnection,messagesQueue[*messageQueueIndex].nextFreeCell);
		return XTRUE;

	}
	else
	{
		XDEBUG_ERROR_0(0u,"ERROR: could not allocat a freeCell to hold the new message");
		return XFALSE;
	}

}

XSTATUS CleanMessageQueue(_in_ XCONNECTION xconnection)
{
	int myIndex = 0;
	int counter = 0 ;

	XDEBUG_DEFINE_FUNC(CleanMessageQueue);

//	XDEBUG_APIENTER_1(0u,"ARGUMENTS: xconnection = %d",xconnection);

 	for(myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex ++)
 	{
 		if( (messagesQueue[myIndex].xconnection != MY_EMPTY_XCON_FLAG) && (messagesQueue[myIndex].xconnection == xconnection) )
		{
			for (counter = 0 ; counter < MESSAGE_QUEUE_LENGTH; counter++)
			{
				messagesQueue[myIndex].messages[counter] = 0;
				messagesQueue[myIndex].messagesDirtyFlag[counter] = 0 ;
				messagesQueue[myIndex].messageArrivalTime[counter] = 0;
			}
			XDEBUG_LOW_REPORT_1(0u, "INFO: xconnection %d queue was cleaned",xconnection);
			return XSTATUS_OK;
 		}
	}
	XDEBUG_ERROR_1(0u, "ERROR: could not find xconnection %d in the DB",xconnection);
	return XSTATUS_ERROR;

}
XSTATUS ReadMessage(_in_ XCONNECTION xconnection, _in_ LLT_FILE_STATUS fileStatus, _in_ ULONG arrivalTimeDiffInMilli)
{
	int myIndex = 0;
	int counter = 0 ;
	ULONG timeNow = X_NDS_OS_Get_Time_In_Ticks();
	ULONG temp = 0;
	XBOOL flag = XFALSE;
	XSTATUS status = XSTATUS_ERROR;

	XDEBUG_DEFINE_FUNC(ReadMessage);

//	XDEBUG_APIENTER_3(0u,"ARGUMENTS: xconnection = %d, fileStatus = %d, arrivalTimeDiffInMilli = %lu",xconnection,fileStatus,arrivalTimeDiffInMilli);

	for(myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex ++)
 	{
 		if( (messagesQueue[myIndex].xconnection != MY_EMPTY_XCON_FLAG) && (messagesQueue[myIndex].xconnection == xconnection) )
 		{
			for (counter = 0 ; counter <  MESSAGE_QUEUE_LENGTH; counter ++)
			{
				if( messagesQueue[myIndex].messagesDirtyFlag[messagesQueue[myIndex].nextReportedMessage] == 0 )
				{
					messagesQueue[myIndex].nextReportedMessage++;
					messagesQueue[myIndex].nextReportedMessage = messagesQueue[myIndex].nextReportedMessage%MESSAGE_QUEUE_LENGTH;
				}
				else //if current cell contain a message
				{
					flag= XTRUE;
					temp = messagesQueue[myIndex].nextReportedMessage;
					if (messagesQueue[myIndex].messages[temp] == fileStatus &&
						((timeNow - messagesQueue[myIndex].messageArrivalTime[temp]) < arrivalTimeDiffInMilli) )
					{
						messagesQueue[myIndex].messagesDirtyFlag[temp] = 0;
						temp++;
						messagesQueue[myIndex].nextReportedMessage = temp%MESSAGE_QUEUE_LENGTH;
						XDEBUG_MILESTONE_4(0u,"Found the requested message! xcon = %d, message = %s, requested time = %lu arrivalTime = %lu",xconnection,Convert_LLT_File_Status_To_String(fileStatus),timeNow,messagesQueue[myIndex].messageArrivalTime[temp-1]);
						return XSTATUS_OK;
					}
					else
					{
						XDEBUG_ERROR_2(0u,"Found an unread messages with following parameters: fileStatus = %s message arrival time = %d",Convert_LLT_File_Status_To_String(messagesQueue[myIndex].messages[temp]),messagesQueue[myIndex].messageArrivalTime[temp]);
						messagesQueue[myIndex].messagesDirtyFlag[temp] = 0;
						temp++;
						messagesQueue[myIndex].nextReportedMessage = temp%MESSAGE_QUEUE_LENGTH;
						XDEBUG_ERROR_0(0u,"Message was read and removed from the queue!");
						status = XSTATUS_ERROR;
					}
				}
			}
 		}
	}
	if (flag == XFALSE)
	{
		XDEBUG_WARNING_0(0u,"could not find any message in the queue!");
	}
	return status;
}
XBOOL CheckNextMessage( _in_ XCONNECTION xconnection, _in_ LLT_FILE_STATUS fileStatus, _in_ ULONG arrivalTimeDiffInMilli)
{

	int myIndex = 0;
	ULONG timeNow = X_NDS_OS_Get_Time_In_Ticks();
	ULONG temp = 0;
	int counter = 0 ;

	XDEBUG_DEFINE_FUNC(CheckNextMessage);

//	XDEBUG_APIENTER_3(0u,"ARGUMENTS: xconnection = %d, fileStatus = %d, arrivalTimeDiffInMilli = %lu",xconnection,fileStatus,arrivalTimeDiffInMilli);

 	for(myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex ++)
 	{
 		if( (messagesQueue[myIndex].xconnection != MY_EMPTY_XCON_FLAG) && (messagesQueue[myIndex].xconnection == xconnection) )
 		{
 			while ( messagesQueue[myIndex].messagesDirtyFlag[messagesQueue[myIndex].nextReportedMessage] != 1 && counter < MESSAGE_QUEUE_LENGTH )
			{
				XDEBUG_HIGH_REPORT_0(0u,"Next reported message indicates that there is no message. going over entire queue just to make sure");
				messagesQueue[myIndex].nextReportedMessage++;
				messagesQueue[myIndex].nextReportedMessage = messagesQueue[myIndex].nextReportedMessage%MESSAGE_QUEUE_LENGTH;
				counter ++;
			}

			if( messagesQueue[myIndex].messagesDirtyFlag[messagesQueue[myIndex].nextReportedMessage] == 1)
			{
				if ( messagesQueue[myIndex].messages[messagesQueue[myIndex].nextReportedMessage] ==  fileStatus)
		 		{
 					temp = timeNow - messagesQueue[myIndex].messageArrivalTime[messagesQueue[myIndex].nextReportedMessage];
					if( temp > arrivalTimeDiffInMilli )
		 			{
						XDEBUG_ERROR_2(0u, "error: message arival time %d doesn't match the expected time %d",messagesQueue[myIndex].messageArrivalTime[messagesQueue[myIndex].nextReportedMessage],timeNow - arrivalTimeDiffInMilli);
						return XFALSE;
					}
					else
					{
						XDEBUG_MILESTONE_0(0u,"Found the requested message");
			 			return XTRUE;
					}
				}
				else
				{
					XDEBUG_ERROR_2(0u,"Next message found was of type %s instead of %s",Convert_LLT_File_Status_To_String(messagesQueue[myIndex].messages[messagesQueue[myIndex].nextReportedMessage]),Convert_LLT_File_Status_To_String(fileStatus));
					return XFALSE;
				}
			}
			else
			{
				XDEBUG_ERROR_0(0u,"Did not find any message in the queue!");
				return XFALSE;
			}
 		}
 	}
	XDEBUG_ERROR_0(0u,"Did not find any message in the queue!");
	return XFALSE;
}
XSTATUS GetNextMessage( _in_ XCONNECTION xconnection, _out_ LLT_FILE_STATUS* fileStatus, _out_ ULONG* arrivalTimeDiffInMilli)
{
	int myIndex = 0 ;
	int counter = 0 ;

	XDEBUG_DEFINE_FUNC(GetNextMessage);

//	XDEBUG_APIENTER_1(0u,"ARGUMENTS: xconnection = %d",xconnection);

 	for(myIndex = 0 ; myIndex < MAX_PLAY_XCONN; myIndex ++)
 	{
 		if( (messagesQueue[myIndex].xconnection != MY_EMPTY_XCON_FLAG) && (messagesQueue[myIndex].xconnection == xconnection) )
 		{
			while ( messagesQueue[myIndex].messagesDirtyFlag[messagesQueue[myIndex].nextReportedMessage] != 1 && counter < MESSAGE_QUEUE_LENGTH )
			{
				XDEBUG_HIGH_REPORT_0(0u,"Next reported message indicates that there is no message. going over entire queue just to make sure");
				messagesQueue[myIndex].nextReportedMessage++;
				messagesQueue[myIndex].nextReportedMessage = messagesQueue[myIndex].nextReportedMessage%MESSAGE_QUEUE_LENGTH;
				counter++;
			}
			if(messagesQueue[myIndex].messagesDirtyFlag[messagesQueue[myIndex].nextReportedMessage] == 1)
			{
				XDEBUG_HIGH_REPORT_2(0u,"Found an un read message xconnection = %d fileStatus = %d",messagesQueue[myIndex].xconnection,messagesQueue[myIndex].messages[messagesQueue[myIndex].nextReportedMessage]);
				*fileStatus = messagesQueue[myIndex].messages[messagesQueue[myIndex].nextReportedMessage];
				*arrivalTimeDiffInMilli = messagesQueue[myIndex].messageArrivalTime[messagesQueue[myIndex].nextReportedMessage];
				messagesQueue[myIndex].messagesDirtyFlag[messagesQueue[myIndex].nextReportedMessage] = 0;
				messagesQueue[myIndex].nextReportedMessage++;
				messagesQueue[myIndex].nextReportedMessage = messagesQueue[myIndex].nextReportedMessage%MESSAGE_QUEUE_LENGTH;
				return XSTATUS_OK;
			}
			else
			{
				XDEBUG_ERROR_0(0u,"Did not find any message in the queue!");
				return XSTATUS_ERROR;
			}
 		}
 	}
	XDEBUG_ERROR_1(0u,"Could not find xconnection = %d in the DB",xconnection);
	return XSTATUS_ERROR;
}
char * Convert_LLT_File_Status_To_String(LLT_FILE_STATUS status)
{  
 switch(status)
 {
	case LLT_FILE_OK:
	 return "LLT_FILE_OK";
	break;

	case LLT_FILE_EOF:
	  return "LLT_FILE_EOF";
	break;
	
	case LLT_NOT_FOUND:
		return "LLT_NOT_FOUND"; 
	break;
	
	case LLT_CREATE_FAILURE:
		return "LLT_CREATE_FAILURE";  
	break;
	
	case LLT_DELETE_FAILURE:
		 return "LLT_DELETE_FAILURE";
	break;
	
	case LLT_READ_ERROR:
		  return "LLT_READ_ERROR";
	break;
	
	case LLT_WRITE_ERROR:
		 return "LLT_WRITE_ERROR";

	break;
	
	case LLT_SHARE_ERROR:
		  return "LLT_SHARE_ERROR";
	break;
	case LLT_RESOURCE_ERROR:
		  return "LLT_RESOURCE_ERROR";
	break;
	
	case LLT_FILE_START_OF_FILE:
		  return "LLT_FILE_START_OF_FILE";
    break;
	
	case LLT_WRITE_DELAY:
		  return "LLT_WRITE_DELAY";
    break;
	
	case LLT_FIRST_FRAME:
		  return "LLT_FIRST_FRAME";
	break;

	case LLT_SPEED_SET:
		  return "LLT_SPEED_SET";
    break;
	case LLT_UNDERFLOW:
		  return "LLT_UNDERFLOW";
    break;
	case LLT_UNDERFLOW_RECOVERED:
		  return "LLT_UNDERFLOW_RECOVERED";
    break;
	case LLT_SET_POSITION:
		  return "LLT_SET_POSITION";
    break;
	case LLT_DURATION:
		  return "LLT_DURATION";
    break;
	default:
	    return "NOT_DEFINED!!!";
    break;		
		
 }	 
}
    
