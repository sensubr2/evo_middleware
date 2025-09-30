/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Peer to peer
*  File Name           :  p2p.c
*  Author              :  Yigal Ben-natan
*  Originated          :  22/06/04
*  Description         :
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xerror.h"
#include "xporting.h"
#include "xtvser_common.h"
#include "port\types.h"
#include "mhwsys\socket.h"
#include "port\mhwnettime.h"
#include "mhwcore\netinet\in.h"
#include "PSCSer_common.h"
#include "xgeneral.h"
#include "xdb.h"
#include "xinfo.h"
#include "tftp.h"

/* project include files */
#include <xtvfsapi.h>
#include "dl_man.h"

XDEBUG_DEFINE_GROUP_INFO(2, "DLTask");

typedef enum BGTASK_FILE_ID_ {
    E_XDEBUG_BGTASK_BGTASK_FILE_ID = 1
} BGTASK_FILE_ID;

int first_time = 1;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_BGTASK_BGTASK_FILE_ID, "BgBook");

/*TODO : Add separate client ID */

#define STRMTASK_TASK_NAME                "STRMTASK"
#define STRMTASK_TASK_STACK_SIZE          1024
#define STRMTASK_TASK_MAX_MSGS_IN_QUEUE   40
#define STRMTASK_TASK_MSG_SIZE            sizeof(XMSG)
#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */


typedef struct _STRMTASK
{
    XULONG  task_handle;
    XBOOL   task_is_running;
    XSTATUS xstatus;
} STRMTASK;

XBOOL stream_task_on;

char *streaming_buffer_1;
char my_buffer[2000]="";
int streaming_len;
int actual_streaming_len;
int buffer_1_is_ready = 0  ;
int reading_too_slow = 0 ;
float play_write_ratio = 1.0 ;

static char tempdirname[]="TMP";
struct sockaddr_in streaming_sin ;
int streaming_socket;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
const char *STRMTASK_VersionString = XTVSER_VERSION_STRING("BGTask", "1.0.0");
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static STRMTASK STRMTASKTask;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void    STRMTASK_main( _in_ void*);
PRVFUNC XSTATUS STRMTASK_InitModules(void);
PRVFUNC XSTATUS STRMTASK_DispatchMessage( _in_ XMSG* const);
static XSTATUS STRM_Init(void);
static int cpy_to_buf_with_ratio(char *target, char *source , int size);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*external API functions*/
XSTATUS DLM_StartStreamToBuffers(char *buffer_1, int len)
{
    if(len)
    {
        //o_sprintf(record[9].name,"Stop streaming   ");
        if(buffer_1 != NULL)
            streaming_buffer_1 = buffer_1;
        streaming_len = len;
        stream_task_on = XTRUE;
    }
    else
    {
        //o_sprintf(record[9].name,"Start streaming   ");
    }
	return 0;
}

XSTATUS DLM_ReportPlayWriteRatio(float ratio)
{
    play_write_ratio = ratio ;
    if (buffer_1_is_ready > 80)
       reading_too_slow = 300;
    return 0;
}


XSTATUS DLM_WhichBufferIsReady(int *ready , int *size)
{
    *ready = buffer_1_is_ready ;
    *size = actual_streaming_len ;
	return 0;
}

/*===========================================================================*/
PUBFUNC XSTATUS STRMTASK_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("STRMTASK_Init");

    static XBOOL initialized = XFALSE;

    printf ("STRMTASK_Init %i\n", 3);

    if ( !initialized )
    {
        initialized = XTRUE;

        /* Init the task's variables */
        STRMTASKTask.task_handle     = ILLEGAL_TASK_HANDLE;
        STRMTASKTask.task_is_running = XFALSE;
        STRMTASKTask.xstatus         = XSTATUS_OK;
    }

XDEBUG_EXIT_POINT;
    return STRMTASKTask.xstatus;
}
/*===========================================================================*/
PUBFUNC XSTATUS STRMTASK_Run(void)
{
    XDEBUG_DEFINE_FUNC_INFO("STRMTASK_Run");

    int     task_state = X_NDS_OS_STATUS_OK;
    XULONG  task_handle;
    printf ("Mp3 task1 running %i\n", STRMTASKTask.xstatus);

    /* If task's state is not OK, exit */
    XERR_OK_GO(STRMTASKTask.xstatus);

    printf ("Mp3 task running %i\n", STRMTASKTask.task_is_running);

    /* Create the task if it wasn't already created */
    if ( !STRMTASKTask.task_is_running )
    {
        task_state = X_NDS_OS_CreateProcess(STRMTASK_TASK_NAME,
                                            STRMTASK_main,
                                            X_NDS_OS_PRIORITY_81,
                                            STRMTASK_TASK_STACK_SIZE,
                                            STRMTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            STRMTASK_TASK_MSG_SIZE,
                                            &(task_handle));
        XPORTING_XERR_OK_GO(task_state, STRMTASKTask.xstatus);

        XPORTING_XERR_OK_GO(task_state, STRMTASKTask.xstatus);

        STRMTASKTask.task_handle = task_handle;
        STRMTASKTask.task_is_running = XTRUE;
    }

XDEBUG_EXIT_POINT;
    return STRMTASKTask.xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS STRMTASK_SendMessage( _in_ XMSG* msg)
{
    XDEBUG_DEFINE_FUNC_INFO("STRMTASK_SendMessage");

    XSTATUS xstatus     = STRMTASKTask.xstatus;
    int     os_state    = X_NDS_OS_STATUS_OK;

    /* If task's state is not OK, exit */
    XERR_OK_GO(STRMTASKTask.xstatus);

    if ( STRMTASKTask.task_handle != ILLEGAL_TASK_HANDLE)
    {
        os_state = X_NDS_OS_Send_MessageEx(STRMTASKTask.task_handle, msg, sizeof(XMSG));
        XPORTING_XERR_OK_GO(os_state, xstatus);
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS STRMTASK_DispatchMessage( _in_ XMSG* const msg)
/*!<
  \Description: Dispatches the messages to the relevant module
  \Parameters:
      \- msg : The message to be dispatched
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("STRMTASK_DispatchMessage");

    XSTATUS xstatus = STRMTASKTask.xstatus;

    /* If task's state is not OK, exit */
    XERR_OK_GO(STRMTASKTask.xstatus);

    switch ( msg->XCLASS )
    {
        default:
            /*XERR_RAISE(xstatus, XSTATUS_ILLEGAL_STRMTASK_MSG);*/
            break;
    }
    /* When a module fails to process a message or an illegal message was recieved,
     * the task should not stop but to recover and try the next message. */
    if ( xstatus != XSTATUS_OK)
    {
        XERR_RECOVER(xstatus);
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS STRMTASK_InitModules(void)
/*!<
  \Description: Init all the relevant module
  \Parameters:  None.
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("STRMTASK_InitModules");

    XSTATUS xstatus = STRMTASKTask.xstatus;

	printf ("Mp3 init2 %i\n", 3);

    /* If task's state is not OK, exit */
    /*XERR_OK_GO(STRMTASKTask.xstatus);*/
    xstatus = STRM_Init();
XDEBUG_EXIT_POINT;
    return xstatus;
}


static XSTATUS STRM_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("STRM_Init");

	int	 	AddressLen = sizeof(struct sockaddr_in);

	/*XTVFS_OpenContext(&xtvfs_Context); */
	Nboolean is_dir = 0 ;
    char filename[]="DLM\\mp3list.dat";
	int stat;

	char	sin_zero[8];

	o_memset((char *)&streaming_sin, 0, AddressLen);
	streaming_sin.sin_family = AF_INET;
    streaming_sin.sin_addr.s_addr = (unsigned long)inet_addr("10.63.57.218");
	streaming_sin.sin_port = htons((unsigned short)23456);
XDEBUG_EXIT_POINT;
	 return XSTATUS_OK;
}




		/*TODO : Explain the need for the recive process*/
/*---------------------------------------------------------------------------*/
PRVFUNC void STRMTASK_main( _in_ void* data)
/*!<
  \Description: This is the main function of the task
  \Parameters:
      \- data : not used
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("STRMTASK_main");

    unsigned int n;
    int ret_val;
    struct sockaddr_in from_send;
    int fromlen;
    int temp_len;
    /*XSTATUS xstatus = STRMTASKTask.xstatus; */

	printf ("Mp3-2 start %i\n", 3);

    /* If task's state is not OK, exit */
    XERR_OK_GO(STRMTASKTask.xstatus);

    /* Wait till the task is ready */
    while (STRMTASKTask.task_handle == ILLEGAL_TASK_HANDLE)
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	while ( stream_task_on == XFALSE)
	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()/2 );
		printf ("p2p2 Do nothing\n");
	}
	streaming_socket = mhw_socket(AF_INET, SOCK_DGRAM, 0);
    printf("Mp3 downloader open streaming socket %i\n", streaming_socket);
    ret_val=mhw_bind(streaming_socket, &streaming_sin, sizeof(streaming_sin));
    printf("Mp3 downloader bind streaming socket %i\n", ret_val);
	while(1)
	{
        temp_len = 0 ;
        int buf_prog = 0 ;
        int time_of_getting;

        printf("time when starting the cycle = %d\n", X_NDS_OS_Get_Time_In_Ticks());
        buffer_1_is_ready = 0;
        while (streaming_len-temp_len > 2000)
        {
             printf("temp_len=%d\n", temp_len);

             do  {
                fromlen = sizeof (from_send);
                n = mhw_recvfrom(streaming_socket, my_buffer , 2000 , 0,
                    (struct sockaddr *)&from_send,
                             &fromlen);
            } while (n <= 0);
            /*I made some trials to solve differences in the speed :
             * 1. To cut from the recorded stream - but this won't work in zipped content
             * 2. Sleep before reading to slow down the reading from IP
             * 3. Dropping packets when we are too much after
             * none of them worked perfectly*/
            if(reading_too_slow)
            {
                /*ignoring some packets*/
                buf_prog = 0;
                reading_too_slow-- ;
            }
            else
            {
                  /*This is coming to solve the fact that the mpeg audio header is sent only in the first sent packet */
                  if (first_time == 1 && temp_len == 0 )
                  {
                      o_memcpy(streaming_buffer_1+temp_len, my_buffer , n);
                      buf_prog = n;
                  }
                  else if (first_time == 1 || temp_len != 0 )
                      buf_prog = cpy_to_buf_with_ratio(streaming_buffer_1+temp_len, my_buffer , n);
                  else
                      buf_prog = n;
            }

            printf("we reproduce %d at of %d ratio is %f\n", buf_prog, n , play_write_ratio);


            first_time = 0 ;
            temp_len+=buf_prog;
            actual_streaming_len = streaming_len - (streaming_len%n);
            buffer_1_is_ready = (temp_len * 100) /  streaming_len ;
            printf("we are in the location %d\n", (temp_len * 100) /  streaming_len);
            /*third solution*/
            if (play_write_ratio > 1.0  )
            {
                float packet_from_total;
                float time_to_wait_in_secs ;
                packet_from_total =(float)buf_prog / (float)actual_streaming_len ;
                time_to_wait_in_secs = packet_from_total * play_write_ratio ;
                /*X_NDS_OS_Time_Delay((int)(time_to_wait_in_secs * 1000.0));*/
            }

        }
	}

XDEBUG_EXIT_POINT;
}


static int cpy_to_buf_with_ratio(char *target, char *source ,int  size)
{

    o_memcpy(target, source , size);
    return size;
#if 0
/*first solution*/
    int index = 0 ;

    index =(int)((float)size / play_write_ratio) ;
    o_memcpy(target, source , index);
    return index ;

/*second solution*/
    int source_index = 0;
    while ( source_index <size  )
    {
        if(((float)(source_index+1) / (float)(index+1)) >  )
        {
            *(target+index)= *(source+source_index);
            *(target+index)= *(source+source_index);

            index+=2;
            source_index+=2;
        }
        else
        {
            source_index+=2;
        }
    } /*while*/
    return index ;
#endif
}

