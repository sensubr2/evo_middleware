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
*  Task/Module Name    :  BgBook - Background Booking
*  File Name           :  bgbook.c
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :  Handles the background bookings task
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xporting.h"
#include "xtvser_common.h"

/* project include files */
#include "bgtask.h"
#include "bgt_ref.h"
#include "bgtask_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(BGT)
XDEBUG_DEFINE_FILE(__FILE__, BGT)

#define BGTASK_TASK_NAME                "BGTASK"
#define BGTASK_TASK_STACK_SIZE          16384
#define BGTASK_TASK_MAX_MSGS_IN_QUEUE   40
#define BGTASK_TASK_MSG_SIZE            sizeof(XMSG)

#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */

typedef struct _BGTASK
{
    XULONG  task_handle;
    XBOOL   task_is_running;
    XSTATUS xstatus;
} BGTASK;

extern XPUSHSEQ_ReceiveMsg (XMSG *msg);

#ifdef BGTASK_CONFIG_DEBUG_ON
    #define BGTASK_ACTION_SEND 1
    #define BGTASK_ACTION_RECEIVE -1
    #define BGTASK_MAX_MODULES 10
    #define BGTASK_TASK_MSG_THRESHOLD 30
    #define BGTASK_MODULE_MSG_THRESHOLD 15

PRVFUNC void BGTASK_QueueDebug(_in_ XMSG* const msg,
                                  _in_ int action );

#endif /*BGTASK_CONFIG_DEBUG_ON*/


#define XPORTING_XERR_OK_GO(nds_status, xstatus) \
        { \
            if (nds_status != X_NDS_OS_STATUS_OK) \
            { \
                xstatus = XSTATUS_ERROR; \
            } \
            XERR_OK_GO( xstatus ); \
        }

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
#ifdef XTVSER_CONFIG_BGTASK_ON
static const char *XBGT_VersionString  = XTVSER_VERSION_STRING("BGTask", BGTASK_VERSION);
#else
    static const char *XBGT_VersionString  = XTVSER_VERSION_STRING("BGTask", "Disabled");
#endif /* XTVSER_CONFIG_BGTASK_ON */

#ifdef BGTASK_CONFIG_DEBUG_ON
static char *bgtask_msg_class[]={"BGTASK_MSG_CLASS_???????",
                                 "BGTASK_MSG_CLASS_REMBOOK",
                                 "BGTASK_MSG_CLASS_SERIES",
                                 "BGTASK_MSG_CLASS_XPUSH",
                                 "BGTASK_MSG_CLASS_CRIDRES",
                                 "BGTASK_MSG_CLASS_EVNTLST",
								 "BGTASK_MSG_CLASS_XUTILS",
                                 "BGTASK_MSG_CLASS_TESTS",
                                 "BGTASK_MSG_CLASS_XARCHIVEMAN",
								 "BGTASK_MSG_CLASS_MSPP",
                                 "-----????"};/*from here it is just to be coordinated with BGTASK_MAX_MODULES*/
#endif /*BGTASK_CONFIG_DEBUG_ON*/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static BGTASK BgbookTask;

static secure_attb register_client_attributes;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void    BGTASK_main( _in_ void*);
PRVFUNC XSTATUS BGTASK_InitModules(void);
PRVFUNC XSTATUS BGTASK_DispatchMessage( _in_ XMSG* const);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS BGTASK_Init(void)
{
    XDEBUG_DEFINE_FUNC(BGTASK_Init)

    static XBOOL initialized = XFALSE;
	XSTATUS status;

	status = XDEBUG_REGISTER(BGT, XTRUE, NORMAL_DEBUG, XBGT_VersionString, XDEBUG_UNIT_TEST_NONE);
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "BGTASK_Init: XDEBUG_REGISTER failed (status = %d)", status);
	}

	XDEBUG_APIENTER_0(0u,"(void)");
    if ( !initialized )
    {
        initialized = XTRUE;

        /* Init the task's variables */
        BgbookTask.task_handle     = ILLEGAL_TASK_HANDLE;
        BgbookTask.task_is_running = XFALSE;
        BgbookTask.xstatus         = XSTATUS_OK;
    }

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", BgbookTask.xstatus);
    return BgbookTask.xstatus;
}
/*===========================================================================*/
PUBFUNC XSTATUS BGTASK_Run(void)
{
    XDEBUG_DEFINE_FUNC(BGTASK_Run)
    int     task_state = X_NDS_OS_STATUS_OK;
    XULONG  task_handle;

	XDEBUG_APIENTER_0(0u,"(void)");
	XERR_OK_GO(BgbookTask.xstatus);		/* If task's state is not OK, exit */

    if ( !BgbookTask.task_is_running )
    {	/* Create the task if it wasn't already created */
        task_state = X_NDS_OS_CreateProcess(BGTASK_TASK_NAME,
                                            BGTASK_main,
                                            E_XTV_BGTASK_TASK_PRIORITY,
                                            BGTASK_TASK_STACK_SIZE,
                                            BGTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            BGTASK_TASK_MSG_SIZE,
                                            &(task_handle));
        XPORTING_XERR_OK_GO(task_state, BgbookTask.xstatus);

        BgbookTask.task_handle = task_handle;
        BgbookTask.task_is_running = XTRUE;
    }

XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,"(XSTATUS:%d)", BgbookTask.xstatus);
    return BgbookTask.xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS BGTASK_SendMessage( _in_ XMSG* msg)
{
    XDEBUG_DEFINE_FUNC(BGTASK_SendMessage)
    XSTATUS xstatus     = BgbookTask.xstatus;
    int     os_state    = X_NDS_OS_STATUS_OK;

	XDEBUG_APIENTER_4(0u,"(XMSG:[msg_class:%d, type:%d, info:[l[0]:0x%x, l[1]:0x%x]])", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);
    XERR_OK_GO(BgbookTask.xstatus);		/* If task's state is not OK, exit */

    if ( BgbookTask.task_handle != ILLEGAL_TASK_HANDLE)
    {
        os_state = X_NDS_OS_Send_MessageEx(BgbookTask.task_handle, msg, sizeof(XMSG));
        XPORTING_XERR_OK_GO(os_state, xstatus);

#ifdef BGTASK_CONFIG_DEBUG_ON
        BGTASK_QueueDebug(msg,BGTASK_ACTION_SEND);
#endif /*BGTASK_CONFIG_DEBUG_ON*/
    }

XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,"(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void BGTASK_main( _in_ void* data)
/*!<
  \Description: This is the main function of the task
  \Parameters:
      \- data : not used
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(BGTASK_main)

    int     task_state;
    XMSG    msg;
    XSTATUS xstatus = BgbookTask.xstatus;

	static char buff1[10]="NDS XSG";
	static char buff2[10]="IEPG";


    /* If task's state is not OK, exit */
    XERR_OK_GO(BgbookTask.xstatus);

    /* Wait till the task is ready */
    while (BgbookTask.task_handle == ILLEGAL_TASK_HANDLE)
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

    /* Init modules */
    BgbookTask.xstatus = BGTASK_InitModules();
    XERR_OK_GO(BgbookTask.xstatus);

/*The following lines were added by Barak Babai, based on Jonahtan Pollen note (Mika Friedman re-wrote note):
PVOD had a problem,where o_file_remove fails. 
A possible reason is because the remove is been called froma task other than the control task.
To avoid the problem bgtask registered as a client, based on code taken from DD.
  where the slave register as a client and possibly avoids the problem 
  */
	register_client_attributes.prod_name = F_make(char,0,buff1);
	register_client_attributes.appl_name = F_make(char,0,buff2);
	register_client_attributes.prodid = 0x01;
	register_client_attributes.applid = 0x10;
	register_client_attributes.expiration_date = 0x7fffffff;
	register_client_attributes.authorization_flags = 0x28cd8;
	register_client_attributes.file_usage = 0xffffffff;
	register_client_attributes.file_limits = 0xffffffff;

	XDEBUG_CHECK_ABORT(!o_fs_register_client( &register_client_attributes, NULLF (char) ));

    /* This is the task's main message loop */
    while ( XTRUE )
	{
        /* Get a message from the queue */
        task_state = X_NDS_OS_Get_MessageEx(BgbookTask.task_handle, (void *)&msg, sizeof(XMSG));
        XPORTING_XERR_OK_GO(task_state, BgbookTask.xstatus);

        /* Dispatch the message */
        xstatus = BGTASK_DispatchMessage(&msg);
        if ( xstatus == (XSTATUS)XSTATUS_ILLEGAL_BGTASK_MSG )
        {
            /* If the problem is that an unknown message was recieved,
             * recover and try the next messages */
            XERR_RECOVER(xstatus);
        }
        else
        {
            XERR_OK_GO( xstatus );
        }
	}

XDEBUG_EXIT_POINT;
    /* Do not terminate modules.
     * The assumption is that since a module was initiated it is always alive */
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BGTASK_DispatchMessage( _in_ XMSG* const msg)
/*!<
  \Description: Dispatches the messages to the relevant module
  \Parameters:
      \- msg : The message to be dispatched
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(BGTASK_DispatchMessage)

    XSTATUS xstatus = BgbookTask.xstatus;
	XBOOL	dummy;

    /* If task's state is not OK, exit */
    XERR_OK_GO(BgbookTask.xstatus);

#ifdef BGTASK_CONFIG_DEBUG_ON
        BGTASK_QueueDebug(msg,BGTASK_ACTION_RECEIVE);
#endif /*BGTASK_CONFIG_DEBUG_ON*/

    switch ( msg->XCLASS )
    {

#ifdef XTVSER_CONFIG_REMBOOK_ON
		case BGTASK_MSG_CLASS_REMBOOK:
            xstatus = REMBOOK_ProcessMsg(msg);
            break;
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
		case BGTASK_MSG_CLASS_SERIES:
            xstatus = SEQ_receiveMsg(msg);
            break;
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_XPUSH_ON
        case BGTASK_MSG_CLASS_XPUSH:
            xstatus = XPUSHSEQ_ReceiveMsg(msg);
            break;
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_CRIDRES_ON
        case BGTASK_MSG_CLASS_CRIDRES:
            xstatus = CRIDRES_HandleMsg(msg);
            break;
#endif /*XTVSER_CONFIG_CRIDRES_ON*/

		case BGTASK_MSG_CLASS_XUTILS:
            xstatus = XUTIL_ReceiveMessage(msg, &dummy);
            break;
			
#ifdef XTVSER_FEATURE_XSB
        case BGTASK_MSG_CLASS_XARCHIVEMAN:
            xstatus = XARCMAN_ReceiveMessage(msg);
            break;

		case BGTASK_MSG_CLASS_MSPP:
			xstatus = MSPP_ReceiveMessage(msg);
			break;
#endif /*XTVSER_FEATURE_XSB*/

		default:
            XERR_RAISE(xstatus, (XUSHORT)XSTATUS_ILLEGAL_BGTASK_MSG);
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
PRVFUNC XSTATUS BGTASK_InitModules(void)
/*!<
  \Description: Init all the relevant module
  \Parameters:  None.
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(BGTASK_InitModules)

    XSTATUS xstatus = BgbookTask.xstatus;
    XSTATUS rembook_state = XSTATUS_OK;
    XSTATUS series_state = XSTATUS_OK;
    XSTATUS xpush_state = XSTATUS_OK;
    XSTATUS cridres_state = XSTATUS_OK;
    XSTATUS arcman_state = XSTATUS_OK;


    /* If task's state is not OK, exit */
    XERR_OK_GO(BgbookTask.xstatus);

#ifdef XTVSER_CONFIG_REMBOOK_ON
    rembook_state = REMBOOK_Start();
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
    series_state  = SEQ_Start();
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_XPUSH_ON
    xpush_state = XPUSHSEQ_Start();
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_CRIDRES_ON
    cridres_state = CRIDRES_Init();
#endif /* XTVSER_CONFIG_CRIDRES_ON */

#ifdef XTVSER_FEATURE_XSB
	arcman_state = XARCMAN_Start();
#endif /* XTVSER_FEATURE_XSB */

    /* If all modules initializations failed, raise an error */
    if ( (rembook_state != XSTATUS_OK)&&
         (series_state  != XSTATUS_OK)&&
         (xpush_state	!= XSTATUS_OK)&&
         (cridres_state != XSTATUS_OK)&&
         (arcman_state  != XSTATUS_OK) )
    {
        XERR_RAISE(xstatus, XSTATUS_ERROR);
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}


#ifdef BGTASK_CONFIG_DEBUG_ON
/*---------------------------------------------------------------------------*/
PRVFUNC void BGTASK_QueueDebug(_in_ XMSG* const msg,
                                  _in_ int action )
/*!<
  \Description: Dispatches the messages to the relevant module
  \Parameters:
      \- msg : The message to be dispatched
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(BGTASK_QueueDebug)

    static int calls_sum=0;
    static int module_info[BGTASK_MAX_MODULES];
    static int last_processed_recieved;
    int i;

    if(action == BGTASK_ACTION_RECEIVE)last_processed_recieved=msg->XCLASS;
    /*Calculate all the message calls*/
    calls_sum=calls_sum+action;

    XDEBUG_ASSERT( msg->XCLASS < BGTASK_MAX_MODULES );

    /*Count the messages for each module*/
    module_info[msg->XCLASS]=module_info[msg->XCLASS]+action;

    XDEBUG_HIGH_REPORT_4(0u, "BGTask queue report module:%s, action:%d! message_counter per module:%d message sum:%d ",bgtask_msg_class[msg->XCLASS],action,module_info[msg->XCLASS],calls_sum);
    /*Print the report*/
    for(i=0;i<BGTASK_MAX_MODULES;i++)
    {
        if(module_info[i] > BGTASK_MODULE_MSG_THRESHOLD)
            XDEBUG_WARNING_5(0u, "The module:%s have too much messages:%d, last action:%d! number of messages:%d last module:%s ",bgtask_msg_class[msg->XCLASS],module_info[msg->XCLASS],action,calls_sum,bgtask_msg_class[last_processed_recieved]);
    }

    if(calls_sum > BGTASK_TASK_MSG_THRESHOLD)
            XDEBUG_WARNING_1(0u, "TOO MUCH MESSAGES:%d!!! ",calls_sum);

    XDEBUG_ASSERT(calls_sum < BGTASK_TASK_MAX_MSGS_IN_QUEUE);
}
#endif /*BGTASK_CONFIG_DEBUG_ON*/

