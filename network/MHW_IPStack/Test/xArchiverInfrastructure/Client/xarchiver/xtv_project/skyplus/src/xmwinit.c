/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

  ===========================================================================
  VSS file:    $Workfile: XMWInit.c $    $Revision: 45 $
  VSS last change:    $Author: Bbabai $    $Date: 9/07/04 5:12p $    $Modtime: 9/07/04 5:12p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "opentvx.h"

#include "xtvser_common.h"

#include "tdate.h"
#include "alarm.h"
#include "fsm.h"
#include "const.h"
#include "xstring.h"
#include "xmalloc.h"
#include "xporting.h"
#include "xdebug.h"

#include "deviceman.h"
#include "xdb.h"

#include "xt_t048.h"
#include "xtv1_037.h"

#include "pscser_common.h"
#include "psc_main.h"
#include "bridge.h"

/*** commented out because they are defined in the makefile
#define OPENTV
#define NATIVE
#define MLC_IN_NATIVE
***/
#include "mlc2api.h"
#include "bdomapi.h"
#include "bdomoglue.h"


#include "xca.h"
#include "ema.h"
#include "emh.h"

#include "bgtask.h"
#include "dl_man.h"
#include "rembook.h"

#include "xmwinit.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef PSC_DEBUG_ON
#define PSC_MSG_DEBUG_ON
#endif


/* Internal messages */
#define XMW_MSG_CLASS OPTV_USER_CLASS

#define XMW_NOTIFY_TIME_ARRIVED 4000 /* time is available in the STB */
#define XMW_NOTIFY_CHECK_SVL_READY  (XMW_NOTIFY_TIME_ARRIVED+1) /* check if SVL is ready */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* timer for polling until SVL is ready */
static ALARM_REL svl_notify;

#ifdef PSC_MSG_DEBUG_ON
static XULONG queued_msgs_counter=0; /* Counter for all queued messages */
static XULONG queued_msgs_by_type [202]; /* Counters for PSC queued messages by type */
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

extern void XPSC_DBG_On (_in_ int on);
extern XSTATUS XWL_Init(void);
extern void  XWL_MessageHandler(XMSG *msg);

extern void XChannelInit(void); /* OCode-Native bridge init */
extern int XmallocInit(void);

void XTVServicesMWTimed (void);
void XTVServicesMWTuned (void);

static XSTATUS PollTODReady(_in_out_ ALARM_REL *pTimer);
static XSTATUS PollSVLReady(_in_out_ ALARM_REL *timer);
static void XTVServicesMWTimeArrived(void) ;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void X48_Notify_Application_Starting (_in_ const MW_APPLICATION_DESC *pMW_appl_desc){return;}
void X48_Notify_Application_Stopped (_in_ const MW_APPLICATION_DESC *pMW_appl_desc){return;}

/*===========================================================================*/
void X48_Notify_Record_Permitted (void)
{
    PSCMAIN_RecordingAvailable();
}

/*---------------------------------------------------------------------------*/
void XTVServicesMWRun(void)
/*!<
  \Description: XTVServices initialization and run - called by OpenTV during box init
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS status = X_OK;
    static ALARM_REL    tod_poll; /* TOD polling timer */

//  XPSC_DBG_On (1);
    if (status == X_OK)
        ALARM_Init();

    if (status == X_OK)
        status = DEVICEMAN_Init();

    if (status == X_OK)
        status = XmallocInit();

    if (status == X_OK)
        status = XDB_Init();  /* NEW DB */

    XWL_Init();                         /*TSL,trec,and play initlizations*/

#ifdef XTVSER_CONFIG_PSC_ON
    PSCMAIN_Init();                       /* PSC Initialization */
    BRIDGE_Init();
    PSCMAIN_Run();                        /* PSC Run */
#endif

    EMH_Init();                           /*EMA and SEMS init*/

    /* set TOD polling timer */
    tod_poll.milli        = 1000;
    tod_poll.repeat       = XTRUE;
    tod_poll.timer_proc   = PollTODReady;
    tod_poll.userdata     = 0;
    if (status == X_OK)
        status = ALARM_SetREL(&tod_poll);

    mlc2_init();
    bDOM_init (2);/*num docs :1 sl, 2 bns*/
#ifdef XTVSER_CONFIG_XVOD_ON
    XVOD_Init ();
#endif
    /* P2PTASK_Init(); */
    /* MP3TASK_Init(); */
    REMBOOK_Init();
    BGTASK_Init();
    XARTASK_Init();

#ifdef XTVSER_CONFIG_HARMONIZER_ON
    CommunicationInit();   /* Harmonizer Initialization */
#endif

    /* after init of all components enable the device manager power control of devices */
    if (status == X_OK)
        status = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
}


/*---------------------------------------------------------------------------*/
void XTVServicesMWAppInit(void)
/*!<
  \Description: called by OpenTV whenever an application initializes
    NOTE: currently called via XTVServicesMWInit to avoid changes in OpenTv
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    MW_APPLICATION_DESC    mwAppDesc;

    /* re-initialize the XTV MW O-Native bridge */
    XChannelInit();                     /* Bridge function initialization */
    FUNCTION_TABLE_SET(ONC_lib);         /* Table registration */
    BRIDGE_ReleaseLock();

    mwAppDesc.app_id = 0;
    X48_Notify_Application_Starting(&mwAppDesc);
}


/*---------------------------------------------------------------------------*/
void XTVServicesMWInit(void)
/*!<
  \Description: called by OpenTV whenever an application initializes
    NOTE: The correct name should be XTVServicesMWAppInit - but to avoid changes in OpenTv
    the name was not changed.
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XTVServicesMWAppInit();
}


/*---------------------------------------------------------------------------*/
void XTVServicesMWAppExit(void)
/*!<
  \Description: called by OpenTV whenever an application exits
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    MW_APPLICATION_DESC    mwAppDesc;

    mwAppDesc.app_id = 0;
    X48_Notify_Application_Stopped(&mwAppDesc);

    BRIDGE_ReleaseLock();

    BDOMOGLUE_cleanup();
}


/*---------------------------------------------------------------------------*/
int XTVServicesMWHook(XMSG * msg)
/*!<
  \Description: called by OpenTV to pass messages
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XBOOL msg_used;
    XBOOL           svl_ready;
    XSTATUS         status;

#ifdef PSC_MSG_DEBUG_ON
/* Count only msgs of PSC class */
    if (msg->class==PSC_MSG_CLASS) {
        queued_msgs_counter--;
        if  ((msg->type >=300) && (msg->type < 500)) {
            queued_msgs_by_type[(msg->type)-300]--;
        }
    }
#endif
    if (msg->class==XMW_MSG_CLASS) {
        switch (msg->type) {
        case XMW_NOTIFY_TIME_ARRIVED:
            XTVServicesMWTimeArrived();
            break;
            case XMW_NOTIFY_CHECK_SVL_READY:
                /* Check whether svl exists */
                status = EMA_IsSvlExist(&svl_ready);
                if ((status == X_OK) && (svl_ready == XTRUE)) {
                    X48_Notify_Record_Permitted();
                } else {
                    /* if svl is not yet ready, then reset timer */
                    ALARM_SetREL(&svl_notify);
                }
            break;
        default :
            break;
        }
    }

#ifdef XTVSER_CONFIG_PSC_ON
    PSCMAIN_ReceiveMessage (msg,&msg_used);
#endif

    EMA_ReceiveMessage(msg);
    EMH_ReceiveMessage (msg);
    XWL_MessageHandler(msg);

    return X_OK;
}


/*---------------------------------------------------------------------------*/
void XTVServicesCAHook(XMSG * msg)
/*!<
  \Description: hook for CA messages
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XMSG psc_msg; /* use internal variable to avoid changing original message */

    /* Sara changed to set msg type and class and call general send message instead of XCA function */
    psc_msg.class = PSC_MSG_CLASS;
    psc_msg.type = E_PSC_NOTIFY_INTERNAL_CA;
    psc_msg.info.l[0] = msg -> info.l[0];
    psc_msg.info.l[1] = msg -> info.l[1];
    XTVServicesMWSendMsg(&psc_msg);

    return;
}


/*---------------------------------------------------------------------------*/
XSTATUS XTVServicesMWSendMsg (XMSG *msg)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifdef PSC_MSG_DEBUG_ON
    int i;
#endif
    XSTATUS stat;
    stat=X_OK;

#ifdef PSC_MSG_DEBUG_ON
/* Count when inserting msg of PSC class */
    if (msg->class==PSC_MSG_CLASS) {
        queued_msgs_counter++;
        if ((msg->type >=300) && (msg->type < 500)) {
            queued_msgs_by_type[(msg->type)-300]++;
        }
    }
    /* Print warnings when there are too many queued messages. */
    if (queued_msgs_counter > 100) {
        o_printf("\n!!!! PSC QUEUED MESSAGES: %d\n",queued_msgs_counter);
        for ( i=0;i<200;i++) {
            if (queued_msgs_by_type[i] > 5) {
                o_printf("!!!! msgs of type %d: %d\n",300+i,queued_msgs_by_type[i]);
            }
        }
    }
#endif

    ctl_post_message ((optv_message *)msg);

    return stat;
}


/*---------------------------------------------------------------------------*/
void XTVServicesMWTimed (void)
/*!<
  \Description: function that is called when time becomes available in the STB
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XMSG            msg;

    msg.class=XMW_MSG_CLASS;
    msg.type= XMW_NOTIFY_TIME_ARRIVED;
    XTVServicesMWSendMsg(&msg);
}


/*---------------------------------------------------------------------------*/
static void XTVServicesMWTimeArrived(void)
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifdef XTVSER_CONFIG_PSC_ON
    PSCMAIN_TimeArrived ();
#endif

    XTVServicesMWTuned ();
}


/*---------------------------------------------------------------------------*/
void XTVServicesMWTuned (void)
/*!<
  \Description: function that is called when tune info (tsl+svl) becomes available in the STB
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifdef XTVSER_CONFIG_PSC_ON
    PSCMAIN_TuneInfoArrived();
#endif

#ifdef XTVSER_CONFIG_XVOD_ON
/*    XVOD_Run ();*/
#endif
    /* P2PTASK_Run(); */
    /* MP3TASK_Run(); */
    XARTASK_Run();
    BGTASK_Run();

#ifdef  TEST_APP
    TESTAPP_DebugStart ();
#elif EP2TESTAPP
    TREC_DebugStart ();
#endif

    /* Start SVL polling timer */
    svl_notify.milli        = 1000;
    svl_notify.repeat       = XFALSE;
    svl_notify.timer_proc   = PollSVLReady;
    svl_notify.userdata     = 0;

    ALARM_SetREL(&svl_notify);
}


/*---------------------------------------------------------------------------*/
static XSTATUS PollTODReady(_in_out_ ALARM_REL *pTimer)
/*!<
  \Description:
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XTIME  date_time;
    XSTATUS     status;

    status = TDATE_GetCurrent(&date_time);

    if (status == X_OK) {
        ALARM_ClearREL(pTimer);
        XTVServicesMWTimed () ;
    }

    return (X_OK);
}


/*----------------------------------------------------------------------------*/
static XSTATUS PollSVLReady(_in_out_ ALARM_REL *timer)
/*!<
  \Description: Timer notify function that checks whether SVL is available.
  \Parameters:
    \- timer - the timer that triggered this function.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XMSG            msg;

    ALARM_ClearREL(timer);

    msg.class=XMW_MSG_CLASS;
    msg.type= XMW_NOTIFY_CHECK_SVL_READY;
    XTVServicesMWSendMsg(&msg);

    return (X_OK);
}


/*---------------------------------------------------------------------------*/
void UIMS_MessageHandler(_in_ optv_message *msg)
/*!<
  \Description: function to handle user interface
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
#ifdef TEST_APP
    TESTAPP_UimsMessageHandler(msg);
#elif EP2TESTAPP
    EP2TESTAPP_UimsMessageHandler(msg);
#endif
}
