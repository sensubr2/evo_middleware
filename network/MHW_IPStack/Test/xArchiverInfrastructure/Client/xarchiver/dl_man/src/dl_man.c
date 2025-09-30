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
*  Task/Module Name    :  DL_man
*  File Name           :  dl_man.c
*  Author              :  Yigal Ben-natan
*  Originated          :  22/06/04
*  Description         :
******************************************************************************/
/* This file is responsible for all the tasks that involve downloading/ uploading files
 * It give services to the following activities :
 * 1. Backup and resore of files    (in xarc.c)
 * 2. P2P download and play of pics/ songs   (in p2p.c)
 * 3. Downloading of PC created content(Xspace)  (in xspace.c)
 * Each activity has its onw c file )
 * */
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

/* project include files */
#include <xtvfsapi.h>
#include "dl_man.h"
#include "tftp.h"
#include "xspace.h"
#include "xarc.h"
#include "p2p.h"
#include "dump_rec.h"


XDEBUG_DEFINE_GROUP_INFO(2, "DLMTask");

typedef enum BGTASK_FILE_ID_ {
    E_XDEBUG_BGTASK_BGTASK_FILE_ID = 1
} BGTASK_FILE_ID;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_BGTASK_BGTASK_FILE_ID, "DLM");
/*TODO : Add separate client ID */

#define MP3TASK_TASK_NAME                "MP3TASK" /* MG: config */
#define MP3TASK_TASK_NAME2                "MP3TASK2" /* MG: config */
#define MP3TASK_TASK_STACK_SIZE          1024
#define MP3TASK_TASK_MAX_MSGS_IN_QUEUE   40
#define MP3TASK_TASK_MSG_SIZE            sizeof(XMSG)
#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */

typedef struct _MP3TASK
{
    XULONG  task_handle;
    XULONG  task_handle2;
    XBOOL   task_is_running;
    XSTATUS xstatus;
} MP3TASK;

/**/
extern char *ackbuf_ptr ;
XBOOL volatile task_fro_receive_process = XFALSE ;
struct sockaddr_in from_send;

static  secure_attb register_client_attributes;


/*The main socket for the tftp sessions*/
int socket;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
const char *MP3TASK_VersionString = XTVSER_VERSION_STRING("DLTask", "1.0.0");
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static MP3TASK Mp3taskTask;
static xtvfsFile df_handle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void    MP3TASK_main( _in_ void*);
PRVFUNC void    MP3TASK_main2( _in_ void*);
PRVFUNC XSTATUS MP3TASK_InitModules(void);
PRVFUNC XSTATUS MP3TASK_DispatchMessage( _in_ XMSG* const);
static XSTATUS dlm_Register_client();


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS MP3TASK_Init(void)
{
    static XBOOL initialized = XFALSE;

    printf ("Mp3 init %i\n", 3);

    if ( !initialized )
    {
        initialized = XTRUE;

        /* Init the task's variables */
        Mp3taskTask.task_handle     = ILLEGAL_TASK_HANDLE;
        Mp3taskTask.task_handle2     = ILLEGAL_TASK_HANDLE;
        Mp3taskTask.task_is_running = XFALSE;
        Mp3taskTask.xstatus         = XSTATUS_OK;
    }


    return Mp3taskTask.xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS MP3TASK_Run(void)
{
    int     task_state = X_NDS_OS_STATUS_OK;
    int     task_state2 = X_NDS_OS_STATUS_OK;
    XULONG  task_handle,task_handle2 ;

    /* If task's state is not OK, exit */
    //XERR_OK_GO(Mp3taskTask.xstatus);

    printf ("Mp3 task running %i\n", Mp3taskTask.task_is_running);

    /* Create the task if it wasn't already created */
    if ( !Mp3taskTask.task_is_running )
    {
        task_state = X_NDS_OS_CreateProcess(MP3TASK_TASK_NAME,
                                            MP3TASK_main,
                                            X_NDS_OS_PRIORITY_80,
                                            MP3TASK_TASK_STACK_SIZE,
                                            MP3TASK_TASK_MAX_MSGS_IN_QUEUE,
                                            MP3TASK_TASK_MSG_SIZE,
                                            &(task_handle));
        //XPORTING_XERR_OK_GO(task_state, Mp3taskTask.xstatus);


        task_state2 = X_NDS_OS_CreateProcess(MP3TASK_TASK_NAME2,
                                            MP3TASK_main2,
                                            X_NDS_OS_PRIORITY_80,
                                            1024,
                                            10,
                                            MP3TASK_TASK_MSG_SIZE,
                                            &(task_handle2));
        //XPORTING_XERR_OK_GO(task_state, Mp3taskTask.xstatus);
        Mp3taskTask.task_handle = task_handle;
        Mp3taskTask.task_handle2 = task_handle2;
        Mp3taskTask.task_is_running = XTRUE;
    }


    return Mp3taskTask.xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS MP3TASK_SendMessage( _in_ XMSG* msg)
{
    XSTATUS xstatus     = Mp3taskTask.xstatus;
    int     os_state    = X_NDS_OS_STATUS_OK;

    /* If task's state is not OK, exit */
    //XERR_OK_GO(Mp3taskTask.xstatus);

    if ( Mp3taskTask.task_handle != ILLEGAL_TASK_HANDLE)
    {
        os_state = X_NDS_OS_Send_MessageEx(Mp3taskTask.task_handle, msg, sizeof(XMSG));
        //XPORTING_XERR_OK_GO(os_state, xstatus);
    }


    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void MP3TASK_main( _in_ void* data)
/*!<
 * This main task function perform the required DLM tasks
\*---------------------------------------------------------------------------*/
{
    int     task_state;

    /*XSTATUS xstatus = Mp3taskTask.xstatus; */

    printf ("Mp3 start %i\n", 3);

    /* If task's state is not OK, exit */
    //XERR_OK_GO(Mp3taskTask.xstatus);

    dlm_Register_client();


    /* Wait till the task is ready */
    while (Mp3taskTask.task_handle == ILLEGAL_TASK_HANDLE)
    {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    }

    /* Init modules */
    Mp3taskTask.xstatus = MP3TASK_InitModules();
    //XERR_OK_GO(Mp3taskTask.xstatus);

    /*Open the main tftp socket*/
    socket = mhw_socket(AF_INET, SOCK_DGRAM, 0);
    printf ("Mp3 downloader open socket %i\n", socket);
    /*err = mhw_setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, (caddr_t)&timeout, sizeof (net_timeval__));
    printf("setsockopt(SO_RCVTIMEO)%d\n", err);*/

    /* This is the task's main message loop */
    while ( XTRUE )
    {
        /* Get a message from the queue */
        /*task_state = X_NDS_OS_Get_MessageEx(Mp3taskTask.task_handle, (void *)&msg, sizeof(XMSG));
        XPORTING_XERR_OK_GO(task_state, Mp3taskTask.xstatus); */

        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/20);
        if (Xarc_RestoreWork2Do()== TRUE)
        {
            DLM_RestorePlannerEntryActual(NULL);
        }

        if (Xarc_BackupWork2Do()== TRUE)
        {
            DLM_BackupPlannerEntryActual();
        }

        if (XSPACE_Work2Do() == TRUE)
        {
            DLM_RestoreNewFileActual(GetXspaceCatHanlde());
        }

        PerformDownloadOperations();
        /* Dispatch the message */
        /*xstatus = MP3TASK_DispatchMessage(&msg);*/
    }


    /* Do not terminate modules.
     * The assumption is that since a module was initiated it is always alive */
}

/*---------------------------------------------------------------------------*/
/*  \Description: Dispatches the messages to the relevant module
  \Parameters:
      \- msg : The message to be dispatched
  \Returns: None.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MP3TASK_DispatchMessage( _in_ XMSG* const msg)
{

    XSTATUS xstatus = Mp3taskTask.xstatus;

    /* If task's state is not OK, exit */
    //XERR_OK_GO(Mp3taskTask.xstatus);

    switch ( msg->XCLASS )
    {
  /*      case MP3TASK_MSG_CLASS_REMBOOK:
            xstatus = REMBOOK_ProcessMsg(msg);
            break;

        case MP3TASK_MSG_CLASS_SERIES:
            xstatus = SEQ_receiveMsg(msg);
            break; */

        default:
            /*XERR_RAISE(xstatus, XSTATUS_ILLEGAL_MP3TASK_MSG);*/
            break;
    }
    /* When a module fails to process a message or an illegal message was recieved,
     * the task should not stop but to recover and try the next message. */
    if ( xstatus != XSTATUS_OK)
    {
        //XERR_RECOVER(xstatus);
    }
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MP3TASK_InitModules(void)
/*!<
  \Description: Init all the relevant module
  \Parameters:  None.
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XSTATUS xstatus = Mp3taskTask.xstatus;

    printf ("Mp3 init2 %i\n", 3);

    /* If task's state is not OK, exit */
    /*XERR_OK_GO(Mp3taskTask.xstatus);*/
    xstatus = MP3_LIST_Init();

    return xstatus;
}



/*-----------------5/4/2006 10:38AM-----------------
 * This function (and task) is a temporary patch to the
 * fact that I didn't succeed to control the recvfrom timeout
 * (i.e. to make it assynchronious).
 * --------------------------------------------------*/
PRVFUNC void MP3TASK_main2( _in_ void* data)
/*!<
  \Description: This is the main function of the task
  \Parameters:
      \- data : not used
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    int fromlen,n;

    /*XSTATUS xstatus = Mp3taskTask.xstatus; */

    printf ("Mp3-2 start %i\n", 3);

    /* If task's state is not OK, exit */
    /*XERR_OK_GO(Mp3taskTask.xstatus);*/

    /* Wait till the task is ready */
    while (Mp3taskTask.task_handle2 == ILLEGAL_TASK_HANDLE)
    {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    }

    while ( 1) {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/200);
        if (task_fro_receive_process)
        {
            do {
                fromlen = sizeof (from_send);
                n = mhw_recvfrom(socket, ackbuf_ptr, PKTSIZE-8, 0,
                         (struct sockaddr *)&from_send,
                         &fromlen);
            } while (n <= 0);
            task_fro_receive_process = XFALSE ;
        } /*if*/
    } /*while*/
} /*MP3TASK_main2*/


static XSTATUS dlm_Register_client()
{
    XSTATUS stat;

    static char buff1[10]="NDS XSG";
    static char buff2[10]="IEPG";

    register_client_attributes.prod_name = F_make(char,0,buff1);
    register_client_attributes.appl_name = F_make(char,0,buff2);
    register_client_attributes.prodid = 0x01;
    register_client_attributes.applid = 0x10;
    register_client_attributes.expiration_date = 0x7fffffff;
    register_client_attributes.authorization_flags = /*0x28cd8*/0x7fffffff;
    register_client_attributes.file_usage = 0xffffffff;
    register_client_attributes.file_limits = 0xffffffff;

    stat = o_fs_register_client( &register_client_attributes, NULLF (char) );
    return stat;
}

