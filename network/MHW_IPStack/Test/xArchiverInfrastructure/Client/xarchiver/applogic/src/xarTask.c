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
*  Project Name        :  xArchiver
*  Task/Module Name    :  xArch
*  File Name           :  xarTask.c
*  Author              :  Mark Goldshmidt
*  Originated          :  13/06/06
*  Description         :
******************************************************************************/
/* This file is responsible xArchiver application protocol handling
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
#include "xarRunner.h"
#include "tftp_hpa.h"

XDEBUG_DEFINE_GROUP_INFO(2, "XARTask");

typedef enum BGTASK_FILE_ID_ {
    E_XDEBUG_BGTASK_BGTASK_FILE_ID = 1
} BGTASK_FILE_ID;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_BGTASK_BGTASK_FILE_ID, "XAR");
/*TODO : Add separate client ID */

#define XARTASK_TASK_NAME                "XARTASK" /* MG: config */
#define XARTASK_TASK_NAME2                "XARTASK2" /* MG: config */
#define XARTASK_TASK_STACK_SIZE          1024
#define XARTASK_TASK_MAX_MSGS_IN_QUEUE   40
#define XARTASK_TASK_MSG_SIZE            sizeof(XMSG)
#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */

typedef struct _XARTASK
{
    XULONG  task_handle;
    XULONG  task_handle2;
    XBOOL   task_is_running;
    XSTATUS xstatus;
} XARTASK;

/**/

static  secure_attb register_client_attributes;

extern char *ackbuf_ptr ;
XBOOL volatile task_fro_receive_process = XFALSE ;
struct sockaddr_in from_send;

/*The main socket for the tftp sessions*/
int socket;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
const char *XARTASK_VersionString = XTVSER_VERSION_STRING("XARTask", "1.0.0");
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XARTASK XARtaskTask;
//static xtvfsFile df_handle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void    XARTASK_main( _in_ void*);
PRVFUNC XSTATUS XARTASK_InitModules(void);
static XSTATUS xar_Register_client();


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XARTASK_Init(void)
{
    static XBOOL initialized = XFALSE;

    printf ("XAR init");

    if ( !initialized )
    {
        initialized = XTRUE;

        /* Init the task's variables */
        XARtaskTask.task_handle     = ILLEGAL_TASK_HANDLE;
        XARtaskTask.task_handle2     = ILLEGAL_TASK_HANDLE;
        XARtaskTask.task_is_running = XFALSE;
        XARtaskTask.xstatus         = XSTATUS_OK;
    }


    return XARtaskTask.xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS XARTASK_Run(void)
{
    int     task_state = X_NDS_OS_STATUS_OK;
    int     task_state2 = X_NDS_OS_STATUS_OK;
    XULONG  task_handle,task_handle2 ;

    /* If task's state is not OK, exit */
    //XERR_OK_GO(XARtaskTask.xstatus);

    printf ("XAR task running %i\n", XARtaskTask.task_is_running);

    /* Create the task if it wasn't already created */
    if ( !XARtaskTask.task_is_running )
    {
        task_state = X_NDS_OS_CreateProcess(XARTASK_TASK_NAME,
                                            XARTASK_main,
                                            X_NDS_OS_PRIORITY_80,
                                            XARTASK_TASK_STACK_SIZE,
                                            XARTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            XARTASK_TASK_MSG_SIZE,
                                            &(task_handle));
        //XPORTING_XERR_OK_GO(task_state, XARtaskTask.xstatus);


        XARtaskTask.task_handle = task_handle;
        //XARtaskTask.task_handle2 = task_handle2;
        XARtaskTask.task_is_running = XTRUE;
    }


    return XARtaskTask.xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS XARTASK_SendMessage( _in_ XMSG* msg)
{
    XSTATUS xstatus     = XARtaskTask.xstatus;
    int     os_state    = X_NDS_OS_STATUS_OK;

    /* If task's state is not OK, exit */
    //XERR_OK_GO(XARtaskTask.xstatus);

    if ( XARtaskTask.task_handle != ILLEGAL_TASK_HANDLE)
    {
        os_state = X_NDS_OS_Send_MessageEx(XARtaskTask.task_handle, msg, sizeof(XMSG));
        //XPORTING_XERR_OK_GO(os_state, xstatus);
    }


    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XARTASK_main( _in_ void* data)
/*!<
 * This main task function perform the required DLM tasks
\*---------------------------------------------------------------------------*/
{
    //int     task_state;

    /*XSTATUS xstatus = XARtaskTask.xstatus; */

    printf ("XAR start\n");

    /* If task's state is not OK, exit */
    //XERR_OK_GO(XARtaskTask.xstatus);

    xar_Register_client();


    /* Wait till the task is ready */
    while (XARtaskTask.task_handle == ILLEGAL_TASK_HANDLE)
    {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    }

    /* Init modules */
    XARtaskTask.xstatus = XARTASK_InitModules();
    //XERR_OK_GO(XARtaskTask.xstatus);


    /* This is the task's main message loop */
    while ( XTRUE )
    {
        /* Get a message from the queue */
        /*task_state = X_NDS_OS_Get_MessageEx(XARtaskTask.task_handle, (void *)&msg, sizeof(XMSG));
        XPORTING_XERR_OK_GO(task_state, XARtaskTask.xstatus); */

        /* Dispatch the message */
        /*xstatus = XARTASK_DispatchMessage(&msg);*/

        XAR_run();
    }


    /* Do not terminate modules.
     * The assumption is that since a module was initiated it is always alive */
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XARTASK_InitModules(void)
/*!<
  \Description: Init all the relevant module
  \Parameters:  None.
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    printf ("XAR init\n");

    return XSTATUS_OK;
}



static XSTATUS xar_Register_client()
{
    XSTATUS stat;

    static char buff1[10]="NDS XAR";
    static char buff2[10]="XARC";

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


