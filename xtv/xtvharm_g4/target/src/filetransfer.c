/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : FileTransfer.c
*  Author              : Omer Ben-Tal
*  Originated          : 01/07/06
*
*  Description         : Responsable for file transferring management
*                      :
******************************************************************************/



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: filetransfer.c $"
#define FILE_REVISION       "$Revision:  $"
#define FILE_DATE           "$Date:  $"

#define	_GROUP_ID_       XDEBUG_G_HARM
#define	_FILE_NAME_     "filetransfer.c"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;


/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xcom.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "priorities.h"
#include "xhdebug.h"
#include "xtvtypes.h"
#include "filetransfer.h"

//static XULONG chunksCounter;
//static XULONG blocksIndex;	/*the location in the file in units of HARM_MSG_DATA_LEN*HARM_TASK_QUEUE_SIZE for re-seeking.*/
//static xtvfsFile FThandle;

/* Add by Omer  - Temp */
#define IRD_OK      0
#define IRD_ERROR   1


#define TRANS_NULL     0x0000
#define TRANS_FIRST    0x1000
#define TRANS_MID      0x2000
#define TRANS_LAST     0x4000


#define APP_ID_FILETRANSFER     4

/* Receive IDs*/
#define TF_OPEN_CONNECTION      501
#define TF_CLOSE_CONNECTION     502
#define TF_OPEN_READ            503
#define TF_CREATE_WRITE         504
#define TF_CLOSE_READ           505
#define TF_CLOSE_WRITE          506
#define TF_FILE_WRITE           507
#define TF_FILE_READ_START      508
#define TF_GET_FIRST            509
#define TF_GET_NEXT             510
#define TF_GET_DONE             511
#define TF_GET_INFO             512
#define TF_RMDIR                513
#define TF_DELETE               514
#define TF_RENAME               515
#define TF_MKDIR                516


/* Response IDs*/
#define TF_LONG_MSG_DIR_ITEMS   500
#define TF_LONG_MSG_FILE		510
#define TF_ACK                  550
//#define TF_DIR_INFO             551
//#define TF_FILE_INFO            552
//#define TF_FILE_SEND            553




#define FT_DOT                  1
#define FT_DOTDOT               2
#define FT_FILE                 3
#define FT_FOLDER               4

#define FOLDER_ITEM_SIZE        24
#define MAX_ITEMS_IN_PATH       200

#define LONG_MSG_BUFFER_SIZE    1024

/* Finish */

typedef enum actions{						/* Actions. */
	GET_FILE=0,								/* Get a file from the host to the client. */
	PUT_FILE,                               /* Put a file from the client to the host. */
	CLOSE_SOCKET
} XACTION;

#define DATA			0x0001
#define MPEG			0x0002


#define LONG_MESSAGE_END_RECEIVE     0x01



/*=============================================================*/
/* ST workaround without TCP/IP */
#define BUFFSIZE 4000


/*=============================================================*/

unsigned long					 ServerSocket_Handle;
unsigned long                    SendFile_Handle;
X_NDS_OS_MAIN_FUNCTION           ServerSocket_Task;
X_NDS_OS_MAIN_FUNCTION			 SendFile_Task;

/*IPAddress ip_address;*/
unsigned char IP_1;
unsigned char IP_2;
unsigned char IP_3;
unsigned char IP_4;

#define PORTNUM 5000

/*--------------------------- serial read/write variables ------------*/
//#define RW_BUFF_SIZE				(HARM_MSG_DATA_LEN*HARM_TASK_QUEUE_SIZE)
//#define LBA_UNIT_SIZE				0x200U
//#define NUM_OF_LBA_UNITS			(RW_BUFF_SIZE/LBA_UNIT_SIZE)
/*SWaksman 9/7/03 when dss project was born.*/
/*PYastreb 2/23/05 when a3 project was born.*/

/*
#ifdef DSS_PLATFORM
#ifdef ST5528
#define MAGIC_NUM_FREE_LBA			(4224*512)
#else
#define MAGIC_NUM_FREE_LBA			(4160*512)
#endif
#else

#ifdef A3_PLATFORM
#ifdef ST5528
#define MAGIC_NUM_FREE_LBA			(4224*512)
#else
#define MAGIC_NUM_FREE_LBA          (6110*512)
#endif
#else
#define MAGIC_NUM_FREE_LBA			(3008*512)
#endif

#endif*/


//static LBA lba;
//static char RWBuffer[RW_BUFF_SIZE];

int mpeg_or_data;

/* OMER New..*/

#if defined(A3_PLATFORM)
	#define STREAM_ALLOCATION_UNIT (6110)
#elif defined(DVB_PLATFORM)
    #define STREAM_ALLOCATION_UNIT (3008)
#elif defined(DSS_PLATFORM)
    #ifdef ST5528
        #define STREAM_ALLOCATION_UNIT (4224)
    #else
        #define STREAM_ALLOCATION_UNIT (4160)
	#endif
#else
#error STREAM_ALLOCATION_UNIT not defined !!!
#endif


#define SECTOR_SIZE 512
#define DATA_ALLOCATION_UNIT   64

#define IO_BUFFER_SIZE     SECTOR_SIZE * 32
#define LOW_BUFFER_SIZE    (SECTOR_SIZE * STREAM_ALLOCATION_UNIT * 2)

#define XTVFS_FILE_TYPE_NONE         0
#define XTVFS_FILE_TYPE_DATA_WRITE   1
#define XTVFS_FILE_TYPE_DATA_READ    2
#define XTVFS_FILE_TYPE_STREAM_READ  3
#define XTVFS_FILE_TYPE_STREAM_WRITE 4

typedef int read_func(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);


/* Private functions */
int CreateFile (const char* Path, int type, void** handle);
int CloseFile  (const void* handle);
int ReadData   (const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
int WriteData  (const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
int ReadStream (const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
int WriteStream(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
int flushStream(xtvfsFile handle);
int SendDirItems(const char* PathName);
int SendLongMsg2PC(XULONG add1,XULONG length,XUCHAR *Msg);
int GetLongMessage(char* OutBuffer,XULONG MaxLength,HARM_MSG *item);
int OpenFile(const char* pathBuffer, void** handle);
int SendFile(const void* handle);
XSTATUS NDS_get_connection(void);
XSTATUS NDS_server_up(unsigned char ip_1,unsigned char ip_2,unsigned char ip_3,unsigned char ip_4,int portNum);
XSTATUS NDS_commit_action(void);

/* Private global members */
static unsigned int g_isConnectionOpen  = 0;
static unsigned int g_SendFileTask_running = 0;
static unsigned int g_SendDelayTicks = 0;
static char         g_CopyBuffer[IO_BUFFER_SIZE];
static unsigned int g_isFileOpen        = XFALSE;
static unsigned int g_FileType          = 0;
static unsigned int g_CopyBufferCounter = 0;
static unsigned int g_CopyBufferLength  = 0;
static unsigned int g_LowBuffer_RemainCounter = 0;
static LBA          g_LowBuffer_lba     = 0;
static XI64         g_LowBuffer_Size;
static XI64         g_FileOffset;
static void*        g_fileHandle;
XTVFSFileStatus     g_FileInfo;

/*-------------------------------------------------------------------------*/

/* ================= STUBS ===============*/

XSTATUS NDS_server_up(unsigned char ip_1,unsigned char ip_2,unsigned char ip_3,unsigned char ip_4,int portNum)
{
#ifdef WIN32    
        DUMMY_USE(((void*)(portNum,
		           ip_1,
		           ip_2,
		           ip_3,
		           ip_4,
                           portNum)));
#endif   
    
	return X_OK;
}

XSTATUS NDS_get_connection(void)
{
	return X_OK;
}

XSTATUS NDS_commit_action(void)
{
	return X_OK;
}


/*----------------------------------------------------------------------------*/
void FTPrintVer(void)
{
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s", HelloString);
}



/* =======================================*/

/******************************************************************************
*   Function :		FileTransferMessageParser
* -----------------------------------------------------------------------------
*	Description :	A parser for the file transfer application.
*
*******************************************************************************
*	Parameters -
*		Input:		item	- message item directed for the specific application.
*
*		Output:		None
*
*******************************************************************************
*	Return Value:	XSTATUS
*						X_OK or X_ERROR
*
*******************************************************************************/
XSTATUS FileTransferMessageParser(HARM_MSG *item)
{
	XTVFSSTATUS   fs;                      /* XTVFS Result */ 
	XUCHAR		  res[HARM_MSG_DATA_LEN];  /* Result Message  */
	XUCHAR		  data[HARM_MSG_DATA_LEN]; /* Recieve Message */
	int           i = 0;                   
	int			  result;                  
	unsigned int  out_size; 
	XULONG        DelayTime;               /* Delay time on SendFile Task */

    //static int  pBuffer;
    char          LongBuffer[LONG_MSG_BUFFER_SIZE];  /* Long buffer send buffer */

	memset(data,0,HARM_MSG_DATA_LEN);
	memset(res ,0,HARM_MSG_DATA_LEN);

	switch(item->add1)
	{

	case 20:
		IP_1=(unsigned char)item->data[0];
		IP_2=(unsigned char)item->data[1];
		IP_3=(unsigned char)item->data[2];
		IP_4=(unsigned char)item->data[3];

        if(X_NDS_OS_CreateProcess("ServerSocket",
							ServerSocket_Task,
                            XTVHARMONIZER_PRIORITY_4,
							HARM_TASK_STACK_SIZE,
							HARM_TASK_QUEUE_SIZE,
							sizeof(unsigned long),
							&ServerSocket_Handle))
			SendMsg2PC(4,2,20,0,NULL);
		break;

    case TF_OPEN_CONNECTION:

		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Open Connection to PC");
       	
		// Get Delay Time
		DelayTime = cutol(item->data, 4);

		// Set Global Delay Time
		g_SendDelayTicks = (X_NDS_OS_Time_Tick_Per_Sec() * DelayTime) / 1000;

		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"File Transfer Send delay %d ms",DelayTime);

		/* Init Send File task */
		if (g_SendFileTask_running == XFALSE)
		{

			result = X_NDS_OS_CreateProcess("SendFileTask",
							SendFile_Task,
                            XTVHARMONIZER_PRIORITY_4,
							HARM_TASK_STACK_SIZE,
							HARM_TASK_QUEUE_SIZE,
							sizeof(unsigned long),
							&SendFile_Handle);
			if (result != X_NDS_OS_STATUS_OK)
			{
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Failed to create Send File Task");
			}
			else
			{
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Create Send File Task");
				g_SendFileTask_running = XTRUE;
			}
		}
		else
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG,"Send File Task all ready running");
		}
	
		g_isConnectionOpen = 1;

        /* Send Ack */
        res[0] = IRD_OK;
        SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);

        break;


    case TF_CLOSE_CONNECTION:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Close Connection to PC");

		g_isConnectionOpen = 0;

        /* Send Ack */
		res[0] = IRD_OK;
        SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        break;

    case TF_OPEN_READ:   /* Open file for reading */
        
		/* Check if Connection is Open */
		if (g_isConnectionOpen == 0)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Connection is closed");  
			
			res[0] = IRD_ERROR;
    
            /* Send N-Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
			break;
		}
		
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Open file for reading");

        if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
            if( OpenFile(LongBuffer,&g_fileHandle) == 0)
			{
		    	res[0] = IRD_OK;
				ltoc((XULONG)g_fileHandle,&res[1]);
			}
		    else
			{
			    res[0] = IRD_ERROR;
				ltoc(0,&res[1]);
			}
    
            /* Send Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        }
        break;

    case TF_CREATE_WRITE:

		/* Check if Connection is Open */
		if (g_isConnectionOpen == 0)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Connection is closed");  
			
			res[0] = IRD_ERROR;
    
            /* Send N-Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
			break;
		}

		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Create File for writing");
		
		if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
            result = CreateFile(LongBuffer,0, &g_fileHandle);
	    	if(result == 0)
			{
		    	res[0] = IRD_OK;
			    ltoc((XULONG)g_fileHandle,&res[1]);
			}
		    else
			{
			    res[0] = IRD_ERROR;
			    ltoc(0,&res[1]);
			}
    
            /* Send Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        }
        break;


    case TF_CLOSE_READ:
    case TF_CLOSE_WRITE:  /* Close file */

		/* Check if Connection is Open */
		if (g_isConnectionOpen == 0)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Connection is closed");  
			
			res[0] = IRD_ERROR;
			    
            /* Send N-Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
			break;
		}
		
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Closing file Handle(%d)",g_fileHandle);
		result = CloseFile(g_fileHandle);  
		if(result == 0)
			res[0] = IRD_OK;
		else
			res[0] = IRD_ERROR;

		/* Send Ack */
		SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        break;

    case TF_FILE_WRITE:
            
		result   = 0;
		out_size = 0;

		if (g_FileType == XTVFS_FILE_TYPE_DATA_WRITE)
        result = WriteData(g_fileHandle, (char*)item->data, item->length, &out_size);

		if (g_FileType == XTVFS_FILE_TYPE_STREAM_WRITE)
        result = WriteStream(g_fileHandle,(char*)item->data, item->length, &out_size); 
		if((result!=0) || (out_size != item->length))
		{
			 /* error*/
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Write file failed");  

			res[0] = IRD_ERROR;
			/* Send NAck */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
		}
        break;

    case TF_FILE_READ_START:

		if (g_SendFileTask_running == XFALSE)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Send File Tast is not running");  
			break;
		}

		if (g_isConnectionOpen == 0)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Connection is closed");  
			break;
		}

		/* Send message - Start Transfer */
		if (X_NDS_OS_Send_Message(SendFile_Handle,ctol((char*)item->data,4)) == X_NDS_OS_STATUS_FAIL)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Failed to send message to Send File Task");  

		}
 
        break;
  
    case TF_GET_FIRST: /* Send Directory */
        
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Send Dir info");
        
		if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
            /* Send dir */
            if (SendDirItems(LongBuffer) != 0)
				res[0] = IRD_OK;
		    else
			    res[0] = IRD_ERROR;

			 /* Send Ack */
            /* SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res); */
        }

        break;

    case TF_GET_INFO:
        break;


    case TF_RMDIR:   /* Remove directory */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Remove Directory");
        
        if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
			/* Remove directory */
            fs=XTVFS_RmDir(LongBuffer);
	    	if(fs==XTVFS_SUCCEED)
		    	res[0] = IRD_OK;
		    else
			    res[0] = IRD_ERROR;
    
            /* Send Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        }
        break;



    case TF_DELETE:  /* Delete file */

		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Delete file");

		if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
            /* Delete file */
            fs=XTVFS_Delete(LongBuffer);
	    	if(fs==XTVFS_SUCCEED)
		    	res[0] = IRD_OK;
		    else
			    res[0] = IRD_ERROR;
    
            /* Send Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        }
        break;

    case TF_RENAME:   /* Rename file name */

		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Rename file");

        
        if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
            // Search for the second file name
            for (i=0; i<EMAXPATH*2+2;i++)
            {
                if (LongBuffer[i] == 0)
                    break;
            }
           
			/* Rename file name */
            fs=XTVFS_Rename(LongBuffer,LongBuffer+i);
	    	if(fs==XTVFS_SUCCEED)
		    	res[0] = IRD_OK;
		    else
			    res[0] = IRD_ERROR;
    
            /* Send Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
        }
        break;

    case TF_MKDIR:  /* Make Directory */

		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Make directory");
        

		if (GetLongMessage(LongBuffer,LONG_MSG_BUFFER_SIZE,item) == LONG_MESSAGE_END_RECEIVE)
		{
			/* Make Dir */
            fs=XTVFS_MkDir(LongBuffer);
	    	if(fs==XTVFS_SUCCEED)
		    	res[0] = IRD_OK;
		    else
			    res[0] = IRD_ERROR;
    
            /* Send Ack */
            SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,res);
		}
        break;

	default:
		break;
	}

	return X_OK;
}

/*----------------------------------------------------------------------------*/
int GetLongMessage(char* OutBuffer,XULONG MaxLength,HARM_MSG *item)
{
	static int  pBuffer;
	char        res[2];

	/* reset pointer on first receive */
	if ((item->add2&TRANS_FIRST) == TRANS_FIRST)
    {
        pBuffer = 0;
    }

	/* Check if message is not too long */
	if ((pBuffer + item->length) > MaxLength)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Receive long message fail - message is too long");
		res[0] = IRD_ERROR;
		res[1] = 0;
		/* Send N-Ack */
        SendMsg2PC(APP_ID_FILETRANSFER,1,TF_ACK,0,(XUCHAR*)res);
		return 0;
	}

	/* copy message */
	memcpy(OutBuffer+pBuffer,item->data,item->length);
    pBuffer += item->length;

	/* on last receive... */
	if ((item->add2&TRANS_LAST) == TRANS_LAST)
    {
		/* Set null-terminator */
		*(OutBuffer+pBuffer)=0;

		return LONG_MESSAGE_END_RECEIVE;
    }

	return 0;
}


/*----------------------------------------------------------------------------*/
int SendDirItems(const char* PathName)
{
    char path[EMAXPATH];
	char FullName[EMAXPATH];
    xtvfsStatusObject	statobj;
    XTVFSSTATUS			fs;
    char longMsg[FOLDER_ITEM_SIZE * MAX_ITEMS_IN_PATH];
    XLONG  fsHigh;
    XULONG fsLow;
    int   pMsg = 0;
    int   b_dir = 0;
    char   type;

    if (strlen(PathName) > EMAXPATH)
    {
        return 1;
    }
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Start send dir-info %s",PathName);

    /* Copy to internal buffer - remove 'const' */
    memcpy((void *)path,PathName,EMAXPATH);

    /* Set Null Terminator */
    path[strlen(path)] = 0;

    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Start sending Folder info");

    fs=XTVFS_GFirst( &statobj,path);
    if(fs!=XTVFS_SUCCEED)
    {
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XTVFS_GetFirst() failed(%d) ",fs);
		return 1;
    }

	// remove the "*.*" from the path
	path[strlen(path)-3] = 0;

    pMsg = 0;

    // Fill the buffer with items from folder
    do 
    {
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Dir-info: %s",statobj.filename);
        
        // set file name
        memcpy(&longMsg[pMsg + 0],statobj.filename,15);
        
        // set file size
        XI64GetLong(&statobj.fsize,&fsHigh,&fsLow);
        ltoc(fsHigh,(XUCHAR*)&longMsg[pMsg + 15]);
        ltoc(fsLow ,(XUCHAR*)&longMsg[pMsg + 19]);

        // Set type
	    if(statobj.filename[0] == '.')
	    {
		    if(statobj.filename[1] == '.')
		    {
			    type = FT_DOTDOT; // is double dots
		    }
		    else
		    {	
			    type = FT_DOT;  // is NOT TO DISPLAY
		    }
	    }
	    else // is file or folder
	    {
		    // check if this is dir or file
			sprintf(FullName,"%s%s",path,statobj.filename);
		    fs=XFS_IsDir(FullName,&b_dir);
		    if(fs!=XTVFS_SUCCEED)
			    return 1;
		    if(b_dir)
			    type =  FT_FOLDER;    // is directory
		    else 
			    type =  FT_FILE;      // is file
}

        longMsg[pMsg+23] = type;

        pMsg += FOLDER_ITEM_SIZE;


    } while(XTVFS_GNext(&statobj) == XTVFS_SUCCEED);

    // send Long message
    SendLongMsg2PC(TF_LONG_MSG_DIR_ITEMS,pMsg,(XUCHAR*)longMsg);

    return 0;

}



int SendLongMsg2PC(XULONG add1,XULONG length,XUCHAR *Msg)
{
    int len = 0;
    char *pMsg = (char*)Msg;
    int remain = length;
    int trans_type = TRANS_FIRST;

    while (remain>0)
    {
        if (remain>HARM_MSG_DATA_LEN)
        {
            len = HARM_MSG_DATA_LEN;
        }
        else
        {
            len = remain;
            trans_type |= TRANS_LAST;
        }

        SendMsg2PC(APP_ID_FILETRANSFER,len,add1,trans_type,(XUCHAR*)pMsg);
      
        trans_type = 0;

        remain -=len;
		pMsg += len;
    }
    
    return 0;
}



/*----------------------------------------------------------------------------*/

void SendFile_Task (void *dummy)
{
	unsigned long fileHandle;
	unsigned long alwaysRuning = 1;
#ifdef WIN32    
    DUMMY_USE((dummy));
#endif

	while(alwaysRuning)
	{
		/* wait for start "Start Send File message" */
		X_NDS_OS_Get_Message(SendFile_Handle,&fileHandle);

		/* Send with g_fileHandle - TEMP */
		SendFile((void*)g_fileHandle);
	}


	return;
}


/*=============================================================================
======================== The IP Socket Server Task ============================
=============================================================================*/

void ServerSocket_Task(void				   *dummy)
{
	XSTATUS			stat;
	int flag=1;

#ifdef WIN32    
    DUMMY_USE((dummy));
#endif

	stat = NDS_server_up(IP_1,IP_2,IP_3,IP_4,PORTNUM);
	if(stat != X_OK)
	{
		SendMsg2PC(4,2,20,0,NULL);
		return;
	}
	SendMsg2PC(4,2,20,1,NULL);
	while(flag)
	{
		if(stat == X_OK)
			stat = NDS_get_connection();
		else
			flag=0;
		if(stat == X_OK)
			stat = NDS_commit_action();
		else
			flag=0;
	}
	/* ?????????????????
	shutdown (ClientSock, 0x00);
	closesocket (ClientSock);	*/
}





/* Open file for writing (stream or data)
   Always create new file, delete old file

   Return file handle, or zero if fail
*/
int CreateFile(const char* Path, int type, void** handle)
{
    XTVFSSTATUS		stat = XTVFS_SUCCEED;
    xtvfsMode       mode = 0;
    int str = 0;
    char FileName[EMAXPATH+1];
	int i = 0;

	/* Dummy use */
	type =0;

	/* loose 'Const' */
    strncpy(FileName,Path,EMAXPATH);
	
	/* Set null terminator */
	FileName[EMAXPATH] = 0;

	//if (g_isFileOpen == XTRUE)
    //    return 1;


    str |=  !(strcmp(&Path[strlen(Path)-4],".STR"));
    str |=  !(strcmp(&Path[strlen(Path)-4],".str"));

    if (str)
    {
        g_FileType =  XTVFS_FILE_TYPE_STREAM_WRITE;
        mode = XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ + XFS_MODE_TRUNCATE + XFS_MODE_VFS ;
    }
    else
    {
        g_FileType =  XTVFS_FILE_TYPE_DATA_WRITE;
        mode = XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ + XFS_MODE_TRUNCATE;
    }

	
	/* find first '\' from the end. */
	for (i=strlen(Path)-1;i>=0;i--)
	{
		if (Path[i] == '\\')
			break;
	}

	// Make filename 8.3
	if (strlen(Path+i)>12)
	{
		memcpy(FileName+i+9,&Path[strlen(Path)-4],5);		
	}

    // open file on target size
	stat = XTVFS_Open(FileName,mode,0,(xtvfsFile*)handle);
	if(stat != XTVFS_SUCCEED)
		return 1;

    g_isFileOpen = XTRUE;
    g_CopyBufferCounter = 0;
    g_CopyBufferLength = IO_BUFFER_SIZE;
    g_LowBuffer_RemainCounter  = 0;
    XI64SetLong(&g_LowBuffer_Size,0,LOW_BUFFER_SIZE);

	return 0;
}

int WriteStream(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{
    unsigned int write_size = 0;
    unsigned int remain  = in_size;
    unsigned int written = 0;
	static unsigned int i =0;

    if (g_isFileOpen == XFALSE)
        return 1;

    if (g_FileType != XTVFS_FILE_TYPE_STREAM_WRITE)
        return 1;

	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"WriteStream(%d) size_in: %d ",i++,in_size); 


    while (remain!=0)
    {

        // Check if we have enough space in the buffer
        if ((g_CopyBufferLength-g_CopyBufferCounter)<remain)
        {
            // if not, we write only how much that we can
            write_size = g_CopyBufferLength-g_CopyBufferCounter;
        }
        else
        {
            write_size = remain;
        }        

        // Copy from user buffer
        memcpy(g_CopyBuffer+g_CopyBufferCounter,buffer+written,write_size);
        g_CopyBufferCounter += write_size;
        written += write_size;
        remain  -= write_size;


         // if the buffer is full - flush
        if (g_CopyBufferLength == g_CopyBufferCounter)
        {
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"flushStream(%u bytes)",g_CopyBufferCounter); 

            if (flushStream((xtvfsFile)handle) != 0)
			{
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"\n flushStream failed");  
                return 1;
			}
        }
    }

    /* at this point remain is always zero */
    *out_size = in_size-remain;    

    return 0;
}


int WriteData(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{
    unsigned int res =0;
    unsigned int write_size =0;
    unsigned int remain = in_size;
    unsigned int written = 0;
	static unsigned int i=0;

    if (g_isFileOpen == XFALSE)
        return 1;

    if (g_FileType != XTVFS_FILE_TYPE_DATA_WRITE)
        return 1;

	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"WriteData size_in(%d): %d bytes",i++,in_size); 

    while (remain != 0)
    {

         // Check if we have enough space in the buffer
        if ((g_CopyBufferLength-g_CopyBufferCounter)<remain)
        {
            // if not, we write only how much that we can
            write_size = g_CopyBufferLength-g_CopyBufferCounter;
        }
        else
        {
            write_size = remain;

        }

		// XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"copy to buffer : %d ",write_size); 


        // Copy from user buffer
        memcpy(g_CopyBuffer+g_CopyBufferCounter,buffer+written,write_size);
        //*out_size = write_size;
        g_CopyBufferCounter += write_size;

        written += write_size;
        remain  -= write_size;


        // if the buffer is full - flush
        if (g_CopyBufferLength == g_CopyBufferCounter)
        { 
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XTVFS_Write Write %d ",g_CopyBufferCounter); 
            res = XTVFS_Write ((xtvfsFile)handle, g_CopyBuffer, g_CopyBufferCounter, 0);
            if((res != g_CopyBufferCounter) || (res == 0))
            {
		        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"\n XTVFS_Write failed");  
		        return 1;
            }
            g_CopyBufferCounter = 0;
        }   
    }

    /* at this point remain is always zero */
    *out_size = in_size-remain;

	return 0;
}




int flushStream(xtvfsFile handle)
{
    XTVFSSTATUS		stat = XTVFS_SUCCEED; 
    XSTATUS         xStat = X_OK;
    unsigned int    remain_size;
    unsigned int    write_size;


    /**************************************************************/
    /* Note: g_CopyBufferCounter must be multiply of SECTOR_SIZE  */
    /**************************************************************/
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Flush(Handle-%d)",handle);

    remain_size = g_CopyBufferCounter;

    while (remain_size != 0)
    {
        // Check if allocated buffer is empty
        if (g_LowBuffer_RemainCounter == 0)
        {
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XTVFS_GetFreeContiguousBlocks() Called");
			
            stat = XTVFS_GetFreeContiguousBlocks (handle, &g_LowBuffer_Size, &g_LowBuffer_lba, 0);
            if(stat)
            {
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_GetFreeContiguousBlocks failed"); 
                return 1;
	        }
	        if(g_LowBuffer_lba <= 0)
		        return 1;

            g_LowBuffer_RemainCounter = LOW_BUFFER_SIZE;

        }
   
    
        // if we have in the allocated buffer less than we want - we write only how much we can
        if (g_LowBuffer_RemainCounter > remain_size)
        {
            write_size = remain_size;
            remain_size = 0;
        }
        else
        {
            write_size = g_LowBuffer_RemainCounter;
            remain_size -= g_LowBuffer_RemainCounter;
        }
   
        // Direct driver writing

		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XHddLowWrite(%d sectors) Called",(write_size / SECTOR_SIZE));
        xStat = XHddLowWrite(0, g_LowBuffer_lba, g_CopyBuffer, (XUSHORT)(write_size / SECTOR_SIZE));
	    if(xStat != X_OK)
        {
            printf("\n WriteFile failed"); 
            return 1;
	    }

        // Set next lba
        g_LowBuffer_lba += (write_size / SECTOR_SIZE);

        // update low buffer counter
        g_LowBuffer_RemainCounter -= write_size;
    }

    // reset counter
    g_CopyBufferCounter = 0;

    
    return 0;
}

int OpenFile(const char* pathBuffer, void** handle)
{
	XTVFSSTATUS		 stat = XTVFS_SUCCEED;
	XI64             xiSize;
	char             FileName[EMAXPATH];
    xtvfsMode        mode = 0;
    int              str  = 0;
	XLONG			 fsHigh      = 0;
	XULONG			 fsLow       = 0;


	*handle = 0;
	XI64SetLong(&xiSize,0,0);


	/* Copy file name - loose 'const' */
    strncpy(FileName,pathBuffer,EMAXPATH);

	/* Get file Size */
	stat = XTVFS_stat(FileName,&g_FileInfo);
	if(stat != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_stat(%s) failed",FileName);  
		return 1;
	}
				
	/* Is Stream or Data */
    str |=  !(strcmp(&pathBuffer[strlen(pathBuffer)-4],".STR"));
    str |=  !(strcmp(&pathBuffer[strlen(pathBuffer)-4],".str"));

    if (str)
    {
        g_FileType =  XTVFS_FILE_TYPE_STREAM_READ;
        mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;
    }
    else
    {
        g_FileType =  XTVFS_FILE_TYPE_DATA_READ;
        mode = XFS_MODE_READ + XFS_MODE_RD_ONLY;
    }
   
    // open file on target size
	stat = XTVFS_Open(FileName,mode,0,(xtvfsFile*)handle);
	if(stat != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_Open(%s) failed",FileName);  
		return 1;
	}


	/* Set global parameters */
    g_isFileOpen = XTRUE;
    g_CopyBufferCounter = 0;
    g_CopyBufferLength = 0;
    XI64SetLong(&g_FileOffset,0,0);
    g_LowBuffer_RemainCounter  = 0;

	
	/* For Stream file - seek to BOF */
	if (str)
	{
		/* Seek to begin of file */
		stat = XTVFS_GetMinOffset(*(xtvfsFile*)handle,&xiSize);
		if(stat != XTVFS_SUCCEED)
		{
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_GetMinOffset(handle %u) failed",*handle);  
			return 1;
		}

		// If the result is not zero - update global pointer 
		if (!XI64Equal0(&xiSize))
		{
			// Set File Size
			XI64GetLong(&xiSize,&fsHigh,&fsLow);
			XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"This is a RB File - Seek to BOF(%d,%u)",fsHigh,fsLow);  
			
			// Set next offset to read
			XI64Set(&g_FileOffset,&xiSize);
		}
	}

	return 0;
}



int SendFile(const void* handle)
{
	XLONG			 fsHigh      = 0;
	XULONG			 fsLow       = 0;
	XULONG           i           = 0;
	XULONG           remainBytes = 0;
	XULONG           in_size     = 0;
	XULONG           out_size    = 0;
	char             buffer[HARM_MSG_DATA_LEN];
	int              trans_type = TRANS_FIRST;
	read_func        *pRead;
//	int				 delay = 0;
	XULONG			 msgCounter  = 0;


	// Set File Size
	XI64GetLong(&g_FileInfo.st_size,&fsHigh,&fsLow);

	if (fsHigh!=0)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Send File: File is too big - send only part of the file");  
	}

	/* Get Read file type */
	if (g_FileType ==  XTVFS_FILE_TYPE_STREAM_READ)
    {
		pRead = ReadStream;
    }
    else if (g_FileType ==  XTVFS_FILE_TYPE_DATA_READ)
    {
		pRead = ReadData;
    }
	else
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Send File failed - file is not open for reading");  
		return 1;
	}

	remainBytes = fsLow;    /* Set number of bytes to send (ignore fsHigh) */
	i=1;

	/* Main loop, send file until EOF, or file is close from remote */ 
	while ((remainBytes>0) && (g_isFileOpen == XTRUE))
	{
		if (remainBytes<HARM_MSG_DATA_LEN)
		{
			in_size = remainBytes;
		}
		else
		{
			in_size = HARM_MSG_DATA_LEN;
		}

		/* Read */
		if (pRead(handle,buffer,in_size,(unsigned int*)&out_size) != 0)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Send File - Read failed");  
			break;
		}

		if (out_size == 0)
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"Send File failed: 'out_size' = 0");  
			break;
		}

		if (remainBytes <= out_size)
		{
			/* This is our last transfer */
			trans_type |= TRANS_LAST;
		}

		/* update message counter */
		msgCounter++;
		trans_type |= ((msgCounter)&0xff);

		/* Send */
    	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Send File: Send(%d) %d bytes",i++,out_size);  

		SendMsg2PC(APP_ID_FILETRANSFER,out_size,TF_LONG_MSG_FILE,trans_type,(XUCHAR*)buffer);

		remainBytes -= out_size;

		trans_type = 0;

		X_NDS_OS_Time_Delay(g_SendDelayTicks);

	}

	/* End */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Read file: Toatl Send %d bytes - ",fsLow-remainBytes);  

	
    return 0;
}




int ReadStream(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{

    XI64 xi64Temp;
    XUSHORT xStat;
    XTVFSSTATUS fs;
    XULONG   pLow  = 0;
    XLONG    pHigh = 0;
    unsigned int LowReadSize;

    if (g_isFileOpen == XFALSE)
        return 1;

    // if we read all from the buffer - fill the buffer from disk
    if (g_CopyBufferCounter == g_CopyBufferLength)
    {
        // Get LBA Pointer
        if (g_LowBuffer_RemainCounter == 0)
        {
            // set how much to read (2 Clusters)
            XI64SetLong(&g_LowBuffer_Size,0,LOW_BUFFER_SIZE);

			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XTVFS_GetContiguousAllocatedBlocks(%d bytes)", LOW_BUFFER_SIZE);  
  
            fs = XTVFS_GetContiguousAllocatedBlocks((xtvfsFile)handle,&g_FileOffset,&g_LowBuffer_Size,&g_LowBuffer_lba,0);
         
            if ((fs != XTVFS_SUCCEED) & ((g_LowBuffer_lba == 0) || (g_LowBuffer_lba == -1)))
		    {
                /* error*/
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_GetContiguousAllocatedBlocks failed");  
                *out_size = 0;
                return 1;
		    }
            else  /* Normal - no error */
            {
                // get how much bytes we read
                XI64GetLong(&g_LowBuffer_Size,&pHigh,&pLow);
                 g_LowBuffer_RemainCounter = pLow;

                // Set next offset to read
                XI64Set(&xi64Temp,&g_FileOffset);
                XI64Add(&g_FileOffset,&xi64Temp,&g_LowBuffer_Size);
                
            }

        }

        if (g_LowBuffer_RemainCounter<IO_BUFFER_SIZE)
        {
            LowReadSize = g_LowBuffer_RemainCounter;
        }
        else
        {
            LowReadSize = IO_BUFFER_SIZE;
        }


		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XHddLowRead(%d Sectors)", (LowReadSize/ SECTOR_SIZE));  
        xStat =XHddLowRead(0, g_LowBuffer_lba, g_CopyBuffer, (XUSHORT)(LowReadSize/ SECTOR_SIZE));
	    if(xStat != X_OK)
        { 
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XHddLowRead failed");  
            return 1;
	    }
        g_CopyBufferLength  = LowReadSize;
        g_LowBuffer_lba += (LowReadSize/ SECTOR_SIZE);
        g_LowBuffer_RemainCounter -= g_CopyBufferLength;
        g_CopyBufferCounter = 0;
        
    }


    // if we have in the buffer less than we ask for, we give only what we have got
    if ((g_CopyBufferLength-g_CopyBufferCounter)<in_size)
    {
        in_size = g_CopyBufferLength-g_CopyBufferCounter;
    }


    // Copy to user buffer
    memcpy(buffer,g_CopyBuffer+g_CopyBufferCounter,in_size);
    g_CopyBufferCounter += in_size;
    *out_size = in_size;

    return 0;
}

int ReadData(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{
    if (g_isFileOpen == XFALSE)
        return 1;

    if (g_CopyBufferCounter == g_CopyBufferLength)
    {
        // read from source 
	    g_CopyBufferLength  = XTVFS_Read((xtvfsFile)handle, g_CopyBuffer, IO_BUFFER_SIZE);
        g_CopyBufferCounter = 0;

		XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XTVFS_Read(handle %d) = %d bytes - ",handle,g_CopyBufferLength);  

    }

    // if we have in the buffer less than we ask for, we give only what we have got
    if ((g_CopyBufferLength-g_CopyBufferCounter)<in_size)
    {
        in_size = g_CopyBufferLength-g_CopyBufferCounter;
    }

    // Copy to user buffer
    memcpy(buffer,g_CopyBuffer+g_CopyBufferCounter,in_size);
    
    g_CopyBufferCounter += in_size;
    *out_size = in_size;

	return 0;
}




int CloseFile(const void* handle)
{
    XI64 xiSize,newSize,xiOffset;
    unsigned int res =0;
    int ret = 0; // return value

    if (g_FileType == XTVFS_FILE_TYPE_DATA_WRITE)
    {
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Closing Data file - flush");
        // Flush Data;

		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XTVFS_Write Write %d bytes",g_CopyBufferCounter);
        res = XTVFS_Write ((xtvfsFile)handle, g_CopyBuffer, g_CopyBufferCounter, 0);
		if((res != g_CopyBufferCounter) || (res == 0))
        {
		    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_Write failed (%d)",res);
		    ret = 1;
        }

    }

    if (g_FileType == XTVFS_FILE_TYPE_STREAM_WRITE)
    {
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Closing Stream file - flush");
        // flush
        if (flushStream((xtvfsFile)handle) != 0)
            ret = 1;

        // SetSize
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Closing Stream file - Set size");
		//XTVFS_Seek((xtvfsFile)handle, 0, XFS_SEEK_MODE_END, &xiSize);	
		res = XTVFS_GetSize((xtvfsFile)handle,&xiSize);
        if(res != XTVFS_SUCCEED)
        {
		    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_GetSize failed");
		    ret = 1;
        }
        XI64SetLong(&xiOffset,0,g_LowBuffer_RemainCounter);
        XI64Sub(&newSize,&xiSize,&xiOffset);
        res = XTVFS_SetSize((xtvfsFile)handle,&newSize);
        if(res != XTVFS_SUCCEED)
        {
		    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_SetSize failed");
		    ret = 1;
        }
    }

    res = XTVFS_Close((xtvfsFile)handle);
	if(res != XTVFS_SUCCEED)
    {
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_Close failed");
		ret = 1;
    }

    g_isFileOpen = XFALSE;

	return ret;
}
