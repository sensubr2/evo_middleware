/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Review buffer module API

  ===========================================================================
  VSS file:    $Workfile: RB.c $    $Revision: 135 $
  VSS last change:    $Author: Rnimrod $    $Date: 9/09/04 8:33p $    $Modtime: 9/09/04 8:33p $

\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "pvr_common.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "event.h"
#include "xsched.h"
#include "appfunc.h"
#include "pvr.h"
#include "xclient.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "pplay.h"
#include "play.h"
#include "playhttp.h"
#include "live.h"
#include "rb.h"
#include "rb_common.h"
#include "psc_rcm.h"
#include "pvr_type2str.h"
#include "pvr_recover.h"
#include "type2str.h"
#include "xutil_disk.h"
#include "appfunc.h"
#include "xutils.h"
#include "xquota.h"
#include "play_pbag.h"
#include "pvr_utils.h"
#include "xinit_int.h"
#include "x37_psched.h"
#include "x37_xdevman.h"
#include "alarm.h"
#include "rb_streaming.h"
#include "meta_def.h"
#include "pvp_rec.h"
#include "rb_pbag.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include"dp_xtvutil.h"
#endif

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
#include "transcode.h"
#endif
#include "apisienq.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

// RB files names definitions
#define ReviewBufferFileNameE       'R'



#define RB_CLIENT_PROFILE_STR_LEN           (50)

/*2 clients for streaming from RB; 1 for local playback/record;
2 additional client needed for transcode if it goes to suspended state*/
#define REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS  (1+ \
                            MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS\
                            + MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS\
                            + MAX_NUMBER_OF_TRANSCODER_SESSIONS)

#define REVIEW_BUFFER(rbHandle)             ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)]
#define CLEAR_STRING(string)                memset(string,0x00,sizeof(string))
#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)

#define IS_FOREGROUND_CLIENT(clientProfile) (((clientProfile == XPVR_RB_CLIENT_PROFILE_NATIVE) || \
                                               (clientProfile == XPVR_RB_CLIENT_PROFILE_CD) || \
                                               (clientProfile == XPVR_RB_CLIENT_PROFILE_IPC)) == XTRUE ? XTRUE : XFALSE)

#define MAX_RB_TIME                 (150*MILI_PER_MIN)      /* max RB size in case using EIT failed */

#define REVIEW_BUFFER_CUT_LIMIT         (30*MILI_PER_SEC) /* 30 seconds - min diff between cut postion & play postion */
#define REVIEW_BUFFER_CUT_MIN_GAP       (10*MILI_PER_SEC) /* 10 seconds - min cut gap between prev cut and next cut */
#define REVIEW_BUFFER_BACK_TO_BACK_DIFF (15*MILI_PER_SEC)
#define REVIEW_BUFFER_MAX_FILES         (2)

#define RB_MIN_FILE_DURATION            (10*MILI_PER_SEC)

#define XCONNECTION_2_XCONNID_CAST(XCONN) ((XCONNID)XCONN)

#define RB_CLIENT_PROFILE_BIT_CD        0x00000001
#define RB_CLIENT_PROFILE_BIT_IPC       0x00000002
#define RB_CLIENT_PROFILE_BIT_NATIVE    0x00000008

#define XINIT_BG_MSG_CLASS PSC_MSG_CLASS

#define XLOCATOR_IS_NULL(loc)       (loc->type._null.tag == XLOCATOR_TYPE_NULL)

/*#define RB_IS_RECORDING_CLIENT(clnt, rb_indx, clnt_indx)    ((clnt != XPVR_RB_CLIENT_PROFILE_TRANSCODE) \
    && (!((clnt == XPVR_RB_CLIENT_PROFILE_INVALID) && (ReviewBuffer[rb_indx].rb_playback_instance[clnt_indx].IsPlaying == XTRUE)))\
    && !((clnt == XPVR_RB_CLIENT_PROFILE_CD) && (ReviewBuffer[rb_indx].rb_playback_instance[clnt_indx].access_mode == XPVR_RB_ACCESS_MODE_PLAYBACK)))?XTRUE:XFALSE
*/


#define RB_IS_RECORDING_CLIENT(clnt, rb_indx, clnt_indx)    (ReviewBuffer[rb_indx].rb_playback_instance[clnt_indx].access_mode != XPVR_RB_ACCESS_MODE_PLAYBACK)?XTRUE:XFALSE

#define RB_IS_CLIENT_SLOT_UNUSED(rb_indx, clnt_indx)  ((ReviewBuffer[rb_indx].rb_playback_instance[clnt_indx].ClientProfile  == XPVR_RB_CLIENT_PROFILE_INVALID) \
                                                        && (ReviewBuffer[rb_indx].rb_playback_instance[clnt_indx].viewingXconn == XCONNECTION_INVALID))? XTRUE:XFALSE

typedef enum XINIT_BG_MSGS_
{
    XINIT_BG_NOTIFY_FIRST = (1100),
    XINIT_BG_NOTIFY_RECORD_PERMITTED,
    XINIT_BG_NOTIFY_TIME_AVAILABLE,
    XINIT_BG_NOTIFY_PVR_ENABLED,
    XINIT_BG_NOTIFY_DISK_AVAILABLE,
    XINIT_BG_NOTIFY_DISK_UNAVAILABLE,
    XINIT_BG_NOTIFY_CLIENT_ENTERED_MODE,
    XINIT_BG_NOTIFY_CLIENT_STOPPED_DEVICE,
    XINIT_BG_NOTIFY_START_LOW_RECOVERY,
    XINIT_BG_NOTIFY_START_HIGH_RECOVERY,
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XINIT_BG_NOTIFY_EXTERNAL_HDD_ENABLED,
    XINIT_BG_NOTIFY_eHDDMGR_ACTIVATION,
    XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_START,
    XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_NEXT,
    XTV_BG_NOTIFY_EXTERNAL_GHOST_CLEAN_COMPLETED,
#endif /* XTVSER_FEATURE_HARDDISK_EXTENDER */
    XINIT_BG_NOTIFY_RB_TRIMMING,
    XINIT_BG_NOTIFY_LAST
} XINIT_BG_MSGS;


typedef enum _E_RB_PROP {
    E_RB_PROP_ILLEGAL                   = 0,
    E_RB_PROP_FIRST                     = 1,
    E_RB_PROP_DESTINATION               = E_RB_PROP_FIRST + 1,
    E_RB_PROP_CATALOG_PROG_ID           = E_RB_PROP_FIRST + 2,
    E_RB_PROP_PVR_RB_HANDLE             = E_RB_PROP_FIRST + 3,
    E_RB_PROP_PSC_RCM_JOB_HANDLE        = E_RB_PROP_FIRST + 4,
    E_RB_PROP_RECORD_XCON               = E_RB_PROP_FIRST + 5,
    E_RB_PROP_PLAY_XCON                 = E_RB_PROP_FIRST + 6,
    E_RB_PROP_IS_STOP_FOR_SPLIT         = E_RB_PROP_FIRST + 7,
    E_RB_PROP_IS_STOPPING_PLAYBACK      = E_RB_PROP_FIRST + 8,
    E_RB_PROP_STOP_RB_XCONID            = E_RB_PROP_FIRST + 9,
    E_RB_PROP_IS_IN_SPLIT               = E_RB_PROP_FIRST + 10,
    E_RB_PROP_LAST_CUT_POSITION         = E_RB_PROP_FIRST + 11,
    E_RB_PROP_LAST_SPLIT_CUT_POSITION   = E_RB_PROP_FIRST + 12,
    E_RB_PROP_REFERENCE_COUNTER         = E_RB_PROP_FIRST + 13,
    E_RB_PROP_EXT_FILE_NAME             = E_RB_PROP_FIRST + 14,
    E_RB_PROP_PLAY_FILE_NAME            = E_RB_PROP_FIRST + 15,
    E_RB_PROP_NEW_PLAY_PROG_ID          = E_RB_PROP_FIRST + 16,
    E_RB_PROP_IS_TO_SEND_START_MSG      = E_RB_PROP_FIRST + 17,
    E_RB_PROP_RB_ITEMS_CAT_HANDLE       = E_RB_PROP_FIRST + 18,
    E_RB_PROP_RB_CAT_HANDLE             = E_RB_PROP_FIRST + 19,
    E_RB_PROP_STOP_PLAY_RB_XCON_ID      = E_RB_PROP_FIRST + 20,
    E_RB_PROP_STOP_RECORD_RB_XCON_ID    = E_RB_PROP_FIRST + 21,
    E_RB_PROP_DEFAULT_FILE_NAME0        = E_RB_PROP_FIRST + 22,
    E_RB_PROP_DEFAULT_FILE_NAME1        = E_RB_PROP_FIRST + 22,
    E_RB_PROP_DEFAULT_FILE_NAME2        = E_RB_PROP_FIRST + 23,
    E_RB_PROP_SIZE                      = E_RB_PROP_FIRST + 24,
    E_RB_PROP_INSTRUCTION               = E_RB_PROP_FIRST + 25,
    E_RB_PROP_INSTRUCTION_REASON        = E_RB_PROP_FIRST + 26,
  E_RB_PROP_DISK_LABEL    = E_RB_PROP_FIRST + 27,
  E_RB_PROP_DRIVE_LETTER  = E_RB_PROP_FIRST + 28,
    E_RB_PROP_ALL                       = E_RB_PROP_FIRST + 29,
    E_RB_PROP_LAST                      = E_RB_PROP_FIRST + 30
} E_RB_PROP;

typedef int RB_PROPERTY;


typedef struct _ReviewBufferViewingInfo {

    XLOCATOR                destination;                        /* Where the playback is going on */

    XCONNECTION             viewingXconn;                       /* RB Play or live connection */

    XULONG                  PlayHandle;                         /* PLAY_HANDLE or CSTREAMING_HANDLE */

    XLONG                   LastSpeed;

    XDURATION               LastPosition;

    XCONNECTION             stopPlayRbXconnId;

    XBOOL                   IsPlaying;                          /* TRUE : RB playback is going on. FALSE:Live is going on */

    XBOOL                   isStoppingPlayback;                 /* if we are in stopping playback process */

    XUCHAR                  RbFileUnderUse[XFILE_NAME_MAX_LEN];     /* play file name (in case not default file) */ //??? receive from record SM

    XPROGRAM_ID             newPlayProgId;                      /* handle passing play prog id in XCON_NEW_EVENT_REACHED_1 & XCON_NEW_EVENT_REACHED_2  messages*/

    XPVR_RB_HANDLE          pvr_rb_handle;                      /* PVR generated handle for this playback instance in review  buffer */

    XUCHAR                  playFileName[XFILE_NAME_MAX_LEN];

    XBOOL                   isToSendStartMsg;                   /* Send RB start record msg only on first recording event  */

    XULONG                  DivideRangeIndex;

    XPVR_RB_CLIENT_PROFILE  ClientProfile;
    XBOOL                   isStoppingRB;               /* this is set to true when RB stop is triggered for particular RB client */
    XPVR_RB_ACCESS_MODE     access_mode;

} ReviewBufferViewingInfo;


typedef struct _RangeInfo
{

    XDURATION       start;

    XDURATION       end;

    XULONG          ClientIndex;

    XUCHAR          NewFileName[XFILE_NAME_MAX_LEN];

} RangeInfo;

typedef struct _ReviewBufferStruct{


    ReviewBufferViewingInfo rb_playback_instance[REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS];

    XLOCATOR                src;                    /*locator of service where record is initiated*/

    XPROGRAM_ID     catalogProgId;                      /* Program id of the event currently being recorded */

    XCONNECTION     recordXconn;                        /* RB Record connection */

    XBOOL           isStopForSplit;                     /* if we are in stop recording of RB (not playBack - for split issue) */

    XUCHAR          RecFileName [XFILE_NAME_MAX_LEN];   /*RB record file name (in case not default file) */ //??? receive from record SM

    XCHAR           extFileName [XFILE_NAME_MAX_LEN];

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XUCHAR          rbDiskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
#else
    XUCHAR          rbDiskLabel[XTV_DISK_LABEL_LENGTH];
#endif

    XUCHAR          rbDriveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH + 1];

    PSC_RCM_JOB_HANDLE  pscRcmJobHandle;

    XCONNID         stopRB_xconnId;                     /* If isInStopProcess=true contain the RB last connection */

    XCONNECTION     stopRecordRbXconnId;

    XBOOL           isInSplit;                          /* is RB in split stat */

    XDURATION       lastCutPositionCalculated;

    XDURATION       lastCutPosition;                    /* The last cut position */

    XDURATION       lastSplitCutPosition;               /* The last cut position of the file which is in playback, in case of split */

    XUSHORT         referenceCounter;                   /* No of playbacks/live instances sharing RB */

    XCATHANDLE      rb_items_cat_handle;                /* catalog handle which filter out non RB item & non same client ID */

    XCATHANDLE      rb_cat_handle;                      /* catalog handle which filter out non same client ID */

    XDURATION       rbSize;                             /* Review Buffer Duration */

    XDURATION       splitTime ;                         /* time before split*/

    XDURATION       timerOffset;                        /*time interval for RB timer*/

    ALARM_REL       timer;                              /*the timer for RB*/

    XNOTIFY_TYPE    instruction_to_send;                /* RCM instruction to send to the RB client when the RB starts */

    XRECORD_REASON  instruction_reason;                 /* reason for the instruction - to be sent together with the instruction */

    XRECORD_REASON  record_reason;                      /* error or warning reason during recording */

    XBOOL           is_rb_started_by_cd;                            /* is RB stated on CD's behalf */

    XBOOL           is_rb_stopped_by_cd;

    RB_HANDLE       stopping_rb_handle;
    XCONNID         ConnID;

    RangeInfo       FinalRange[REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS];

    XDURATION       LastPlayPosition;

    XBOOL           is_rb_stop_initiated;           /*flag indicates if stop has already been initiated on this
                                                    review buffer; if so: decision may be made to not share this RB */


    /*
        MADHU(11/05/2015) - Each client will have their own pvr_rb_handle, which is used to identified uniquely them.
        It will be part of rb_playback_instance. But the following pvr_rb_handle stores the pvr_rb_handle of the first client.
        E_XCATALOG_PROP_RB_ID of each rb entry contains this handle. This is used to idenfity all the entries that belongs
        to the particular client.

    */



    XPVR_RB_HANDLE  rec_pvr_rb_handle;

} ReviewBufferStruct;



static ReviewBufferStruct   ReviewBuffer[RB_MAX_HANDLE];

/* Handle to catalog of RB events. */
static  XCATHANDLE  rb_all_items_cat_handle = XCATHANDLE_ILLEGAL;


/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"               */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/* definitions for debug printouts */
/* file name */
XDEBUG_DEFINE_FILE("RB", PVR)

#if defined PSCSER_CONFIG_RB_4_MIN                              /* Split position definition */
    #define RB_TIME_BEFORE_SPLIT        (4*MILI_PER_MIN)
    #ifdef PSC_DEBUG_ON
        static char RBsplitConfig[] = "RB TIME BEFORE SPLIT 04";
    #endif
#elif defined XTVSER_CONFIG_PROJECT_DIRECTV
    #define RB_TIME_BEFORE_SPLIT        (90*MILI_PER_MIN)
    #ifdef PSC_DEBUG_ON
        static char RBsplitConfig[] = "RB TIME BEFORE SPLIT 90";
        static char RBduration[] = "RB DURATION 90";
    #endif
#else
    #define RB_TIME_BEFORE_SPLIT        (30*MILI_PER_MIN)
    #ifdef PSC_DEBUG_ON
        static char RBsplitConfig[] = "RB TIME BEFORE SPLIT 30";
    #endif
#endif

#define DEFAULT_RB_TIMER (30 * MILI_PER_SEC) /* milli seconds*/

int RB_time_before_split = RB_TIME_BEFORE_SPLIT;

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

extern STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);
/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        PUBFUNC XSTATUS CATALOG_AddItemInternalEx (_in_ XCATHANDLE cat_handle,
                                                    _in_ XPROGRAM_ID prog_id,
                                                    _out_ XPROGHANDLE *pProg_handle,
                                                    _in_ XLOCATOR_EVENT *pEvent_ref,
                                                    _in_ XTIME *pTime,
                                                    _in_ XDURATION duration,
                                                    _in_ XBOOKING_STRATEGY strategy,
                                                    _in_ XPVR_RB_HANDLE pvrRbHandle);
#endif

/*===========================================================================*/

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RbGetNewHandle(
                _in_ XLOCATOR   *pSrcLocator,
                _in_ XPVR_RB_CLIENT_PROFILE ClientProfile,
                _in_ XPVR_RB_ACCESS_MODE rb_access_mode,
                _in_ RB_HANDLE  *rbHandle,
                _in_ XBOOL *pIsRbRecExists);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetHandleByIndex( _in_    unsigned int    pvr_index,
                                    _out_   RB_HANDLE       *rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSendMessage (XMSG *msg);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSendXconnMessage (   _in_ XCONNECTION        xconn,
                                        _in_ XPROGRAM_ID        progId,
                                        _in_ XUSHORT            event);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleXconnRecordPlayStoped( _in_ E_PSC_EVENT        event,
                                                _in_ PSC_EVENT_DATA *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleRecordPlayEnded(   _in_ E_PSC_EVENT        event,
                                            _in_ PSC_EVENT_DATA *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleRecordSFRBEnded(    _in_ PSC_EVENT_DATA *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePlayStopping(_in_ PSC_EVENT_DATA    *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleRecordStarted(_in_ PSC_EVENT_DATA   *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePropStartTimeOffsetChanged( _in_ XPROGRAM_ID        prog_id);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleEITnewEvent(_in_ PSC_EVENT_DATA *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleXconNewEventReached(   _in_ E_PSC_EVENT        event,
                                                _in_ PSC_EVENT_DATA *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePropChanged(_in_ PSC_EVENT_DATA     *eventData);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRebootCleanFiles(void);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCleanCatalog( _in_ RB_HANDLE          rbHandle,
                                _in_ XPROGRAM_ID        prog_id);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInitStructures(void);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInitStruct(_in_ RB_HANDLE           rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBGetCurrentEventForService(  _in_ SERVICE_REF service_info,
                                        _out_ XLOCATOR        *RBRecSrc);
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleStopRecordMsg(  _in_ XCONNECTION        xconn,
                                        _in_ XPROGRAM_ID        prog_id,
                                        _in_ XBOOL              busyStopRB);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleStopPlayMsg(    _in_ XCONNECTION        xconn,
                                        _in_ XPROGRAM_ID        prog_id,
                                        _in_ XBOOL              busyStopRB);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbAddNextItem( _in_ XCONNECTION        xconn,
                                _in_ XPROGRAM_ID        event_id);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbAddCatalogNextEvent (     _in_ RB_HANDLE                  rbHandle,
                                            _in_ XCATHANDLE                 cat_handle,
                                            _in_ XPROGHANDLE                prog_handle_head,
                                            _in_ PANEL_EVENT_INFO           *info,
                                            _in_ XBOOL                      LP_Rule,
                                            _out_ XPROGRAM_ID               *next_prog_id);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateStartSavePoint(  _in_ RB_HANDLE          rbHandle,
                                            _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _out_   XDURATION       *end_save_point);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateEndSavePoint(    _in_ RB_HANDLE          rbHandle,
                                            _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _out_   XDURATION       *start_save_point);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbMarkPlayReviewBufferItems(_in_ RB_HANDLE              rbHandle);


/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbAddReviewBufferFilter (     _in_ XCATHANDLE     cat_handle,
                                            _in_ XPROGHANDLE prog_handle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbIsReviewBufferOnSameChannel(  _in_ RB_HANDLE          rbHandle,
                                                _in_ XCATHANDLE         cat_handle,
                                                _in_ XPROGHANDLE        prog_handle,
                                                _out_ XBOOL             *bSameChannelAsRB);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbIsXconnsReleased (    _in_ XCONNECTION        xconn,
                                        _out_ XBOOL             *b_IsRbXconnsReleased);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetPrevProgramInfo (  _in_ RB_HANDLE      rbHandle,
                                        _in_ XCATHANDLE     cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XBOOL          *pbCanCutPrevEvent,
                                            _in_ XDURATION      *pxdPrevEnd );

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetPrevReviewBufferProgID (   _in_ XCATHANDLE     cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XPROGRAM_ID    *prog_id);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbUpdateEventBookingStatus(_in_ XCATHANDLE  cat_handle,
                                           _in_ XPROGHANDLE prog_handle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbStopPreviousRecord (  _in_ RB_HANDLE          rbHandle,
                                        _in_ XCATHANDLE         cat_handle,
                                        _in_ XPROGHANDLE        prog_handle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbReceivedReachedNewEventPart1Msg(  _in_ XCONNECTION        xconn,
                                                    _in_ XPROGRAM_ID        prog_id);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbReceivedReachedNewEventPart2Msg(  _in_ XCONNECTION        xconn,
                                                    _in_ XDURATION          position);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbPlayNewEvent (    _in_ XCONNECTION        xconn,
                                    _in_ XCATHANDLE         cat_handle,
                                    _in_ XPROGRAM_ID        prog_id,
                                    _in_ XDURATION          position,
                                    _in_ RB_HANDLE          rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbWaitPlayStop(_in_ RB_HANDLE          rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRecordXcon(    _in_ RB_HANDLE          rbHandle,
                                    _in_ XCONNECTION        xconn);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetEventDurationInternal(_in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE prog_handle,
                                    _out_ XDURATION *pDuration,
                                    _out_ XBOOL *user_still_recording,
                                    _out_ XDURATION *entire_rb_duration);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStopping(    _in_ RB_HANDLE      rbHandle,
                                    _in_ XBOOL          IsInStopRB_Process,
                                    _in_ XCONNECTION    xconn);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStopInitiated(_in_ RB_HANDLE          rbHandle,
                                    _in_ XBOOL              bVal);
PRVFUNC XSTATUS RbGetStopRB_xconnId(   _in_ RB_HANDLE          rbHandle,
                                        _out_ XCONNID           *xconnId);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetStopRB_xconnId(    _in_ RB_HANDLE          rbHandle,
                                        _in_ XCONNID            xconnId);

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbGetIsStopForSplit( _in_ RB_HANDLE          rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStopForSplit(    _in_ RB_HANDLE          rbHandle,
                                        _in_ XBOOL              bVal);
/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbGetIsStoppingPlay( _in_ RB_HANDLE          rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStoppingPlay(    _in_ RB_HANDLE          rbHandle,
                                        _in_ XBOOL              bVal);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindFileName( _in_ RB_HANDLE          rbHandle,
                                _out_ XUCHAR            *fileName);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetSourceByRecord(    _in_ RB_HANDLE          rbHandle,
                                        _out_ XLOCATOR_EVENT    *src);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetSourceByPlay(  _in_ RB_HANDLE          rbHandle,
                                    _out_ XLOCATOR_EVENT    *src);


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetExtFileName(   _in_ RB_HANDLE          rbHandle,
                                    _in_ XUCHAR             *fileName);


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRecordingFileName( _in_ RB_HANDLE         rbHandle,
                                        _in_ XUCHAR             *fileName);


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetNewPlayProgId(     _in_ RB_HANDLE          rbHandle,
                                        _out_ XPROGRAM_ID       *progId);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetNewPlayProgId( _in_ RB_HANDLE          rbHandle,
                                    _in_ XPROGRAM_ID        progId);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetIsToSendStartMsg(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XBOOL             *isToSendMsg);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsToSendStartMsg(  _in_ RB_HANDLE          rbHandle,
                                        _in_ XBOOL              isToSendMsg);

/*----------------------------------------------------------------------------*/


PRVFUNC XSTATUS RbGetNoOfUsers( _in_ RB_HANDLE          rbHandle,
                                _out_ XUSHORT *pNoOfUsers );

PRVFUNC XSTATUS RbFreeUser( _in_ RB_HANDLE      rbHandle );

PRVFUNC XSTATUS RbGetDestination( _in_ RB_HANDLE rbHandle, _out_ XLOCATOR * pDest );


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsInSplit(    _in_ RB_HANDLE          rbHandle,
                                    _in_ XBOOL              bVal);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetPscRcmJob(     _in_ RB_HANDLE          rbHandle,
                                    _in_ PSC_RCM_JOB_HANDLE psc_rcm_job_handle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbLock(void);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RB_IsExistSFRBEvents( _in_ RB_HANDLE            rbHandle,
                                    _out_ XBOOL         *pSFRB_exist);


#ifdef RB_LOCK_DEBUG
PRVFUNC XSTATUS DEBUG_RbLock(_in_ char       *File,_in_ XLONG      Line);

#define RbLock() DEBUG_RbLock(__FILE__, __LINE__)
#endif /* RB_LOCK_DEBUG */

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbUnlock(void);

#ifdef RB_LOCK_DEBUG
PRVFUNC XSTATUS DEBUG_RbUnlock(_in_ char       *File,_in_ XLONG      Line);

#define RbUnlock() DEBUG_RbUnlock(__FILE__, __LINE__)
static int rb_lock_counter=0;
#endif /* RB_LOCK_DEBUG */

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbIsLegalHandle(_in_ RB_HANDLE            rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrRbHandle(_in_ RB_HANDLE           rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrRecordRbHandle(_in_ RB_HANDLE           rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrRbJob(_in_ RB_HANDLE           rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbReleaseRcmTuner(_in_ RB_HANDLE           rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrPlayRbHandle(_in_ RB_HANDLE           rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetCatalogHandle(_in_ RB_HANDLE           rbHandle,
                                   _out_ XCATHANDLE        *pCat_handle);

// Util
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbMakeEventLocator(     _in_ XLOCATOR               *pLoc,
                                        _out_ XLOCATOR_EVENT        *pEveLoc);


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetCurrentSFRB(   _in_ RB_HANDLE      rbHandle,
                                    _out_ XPROGRAM_ID   *prog_id);


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbIsRecordRB(   _in_ RB_HANDLE          rbHandle,
                                _in_ RECORD_HANDLE      recHandle,
                                _out_ XBOOL             *isRB,
                                _out_ XBOOL             *isSRB);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCompareRecordsByTime( _in_ RB_HANDLE          rbHandle,
                                        _in_ RECORD_HANDLE      recHandle1,
                                        _in_ RECORD_HANDLE      recHandle2,
                                        _out_ XLONG             *diff);


/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RbUnMarkEarlyEITEntries(_in_ RB_HANDLE rbHandle);


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetSRecAndStopOthersRB_Records(   _in_ RB_HANDLE      rbHandle,
                                                    _out_ XPROGRAM_ID   *recProgId,
                                                    _in_  XBOOL   isSplit);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetStartCatalogEntry( _in_ RB_HANDLE      rbHandle,
                                        _in_ XCATHANDLE     cat_handle,
                                        _out_ XPROGHANDLE   *prog_handle,
                                        _in_ XLOCATOR_EVENT *eventRef,
                                        _out_ XBOOL         *isNew);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetFileName(  _in_ RB_HANDLE      rbHandle,
                                _in_ XCATHANDLE     cat_handle,
                                _in_ XPROGHANDLE    prog_handle,
                                _in_ XBOOL          newRbItem,
                                _out_ XUCHAR        *rb_file_name);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetEventPositionValue (
                XCATHANDLE cat_handle,   XPROGHANDLE prog_handle,
                XDURATION real_duration, XDURATION time_base_offset,
                XCATALOG_PROP property,  XDURATION beginning_value);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbUpdateSecondaryRecord(    _in_ RB_HANDLE      rbHandle,
                                            _in_ XCATHANDLE     cat_handle,
                                            _in_ RECORD_HANDLE  secRbRecHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRecord_FindByService( _in_ RB_HANDLE          rbHandle,
                                        _in_ XLOCATOR_EVENT     eventRef,
                                        _in_ RECORD_HANDLE      currRecHandle,
                                        _out_ RECORD_HANDLE     *nextRecHandle,
                    _out_ XUCHAR          *diskLabel);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindLastRecordByXcon( _in_  RB_HANDLE     rbHandle,
                                        _in_  XCONNECTION   xcon,
                                        _out_ RECORD_HANDLE * pRec_handle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDefaultFileName0(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XUCHAR            *fileName);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDefaultFileName1(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XUCHAR            *fileName);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDefaultFileName2(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XUCHAR            *fileName);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetStopRecordXconnId( _in_ RB_HANDLE          rbHandle,
                                        _in_ XCONNID            xconnId);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetDestination(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XLOCATOR           *pDestLocator);
/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RbSetSrcDestinationPvrRbHandle(
                            _in_ RB_HANDLE   rbHandle,
                            _in_ XLOCATOR *pSrc,
                            _in_ XLOCATOR   *pDestLocator,
                            _in_ XPVR_RB_HANDLE   rbPvrHandle,
                            _in_ XPVR_RB_CLIENT_PROFILE ClientProfile,
                            _in_ XPVR_RB_ACCESS_MODE rb_access_mode);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbDeleteFiles(_in_ RB_HANDLE    rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePropChange( _in_ RB_HANDLE          rbHandle,
                                    _in_ RB_PROPERTY        rbProp);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetPvrHandle( _in_ XCATHANDLE         cat_handle,
                                _in_ XPROGHANDLE        prog_handle,
                                _out_ XPVR_RB_HANDLE    *pvrRbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRbSize(    _in_ RB_HANDLE          rbHandle,
                                _in_ XDURATION          rbSize);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetTimer (    _in_ RB_HANDLE          rbHandle,
                            _out_ ALARM_REL **timer);

/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbNotifyTimer(ALARM_REL *timer);
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSendSavedInstruction( _in_ RB_HANDLE          rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBGetInstructionToSend( _in_ RB_HANDLE          rbHandle,
                                _out_ XNOTIFY_TYPE          *pInstuction_to_send,
                                _out_ XRECORD_REASON        *pInstruction_reason);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetInstructionToSend( _in_ RB_HANDLE          rbHandle,
                                        _in_ XNOTIFY_TYPE       instruction_to_send,
                                        _in_ XRECORD_REASON     instruction_reason);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCancelTempSFRBevents(_in_ RB_HANDLE rbHandle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetRecInPreTuneState( _in_    RB_HANDLE       rbHandle,
                                        _out_   RECORD_HANDLE   *rec_handle);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetDiskLabel(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XUCHAR             *diskLabel);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetDriveLetter(  _in_ RB_HANDLE rbHandle, _in_ XUCHAR *driveLetter);

/*----------------------------------------------------------------------------*/
PRVFUNC void RbConvertHandleToIndex ( _in_ RB_HANDLE rbHandle, _out_ XULONG *pRbIndex, _out_ XULONG *pInstanceIndex );

/*----------------------------------------------------------------------------*/
PRVFUNC void RbConvertIndexToHandle ( _in_ XULONG RbIndex, _in_ XULONG InstanceIndex, _out_ RB_HANDLE *pRbHandle );

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RbHandleWarn(_in_ E_PSC_EVENT input_event,_in_ PSC_EVENT_DATA *eventData);
/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RbHandleSplit(_in_ PSC_EVENT_DATA *eventData);
/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RB_IsPlayingCurrentRBFile ( _in_ RB_HANDLE rbHandle, _out_ XBOOL *pIsPlayingCurRBFile );

PRVFUNC void RbStopPlaybackInstance( _in_ RB_HANDLE rbHandle );

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PRVFUNC XSTATUS RbCopyLicenseBlobandSLI(_in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE src_prog_handle,_in_ XPROGHANDLE dest_prog_handle);
#endif

#ifdef XTVSER_FEATURE_METADATA
PRVFUNC XSTATUS RbCopyAudioSubtitleLanguages( _in_ XCATHANDLE cat_handle, _in_ XPROGRAM_ID src_prog_id, _in_ XPROGRAM_ID dest_prog_id );
#endif /* XTVSER_FEATURE_METADATA */

PUBFUNC XSTATUS Rb_Pbag_GetClientProfile (_in_ PBAG_HANDLE handle, _out_ XPVR_RB_CLIENT_PROFILE *pClientProfile);
PRVFUNC XSTATUS RbStopRecord( _in_ RB_HANDLE rbHandle);

PRVFUNC XSTATUS RbUpdateForeGroundProperty(_in_ RB_HANDLE rbHandle, XBOOL isRBStop);

PRVFUNC XBOOL RbIsAssociatedWithForeGroundClient( _in_ RB_HANDLE rbHandle);

PRVFUNC void RB_CheckClientsonRB(ULONG rbHandle, ULONG* pRec_clients, ULONG* pPlayback_clients);


/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS RB_Init(void)   /*ENABLE_RB_SHARING*/
{
    XDEBUG_DEFINE_FUNC("RB_Init")

    XSTATUS         stat = X_OK;
    filterFUNC      filterRB;
    sortFUNC        timeSort;
#ifdef PSC_DEBUG_ON
    int             i=0;
    XDURATION       duration;
#endif
    if (stat==X_OK)
        stat=RbInitStructures ();

    if (stat == X_OK)
        stat = APPFUNC_GetSortByType(E_XSORT_TIME_EXTENDED, &timeSort);

    if (stat==X_OK)
        stat = APPFUNC_GetFilterByType(E_XFILTER_REVIEW_BUFFER, &filterRB);

    if (stat==X_OK)
        stat = CATALOG_OpenPSCCatalog (&rb_all_items_cat_handle, filterRB, timeSort, (XUCHAR *)"RB_Items_Handle");

    if (stat == X_OK)
        stat = XCATALOG_SetFilterData(rb_all_items_cat_handle,(XULONG)RB_HANDLE_ILLEGAL);

#ifdef PSC_DEBUG_ON

    i = atoi(RBsplitConfig + 21);
    if (i > 0)
        RB_time_before_split = i*MILI_PER_MIN;

    #if defined XTVSER_CONFIG_PROJECT_DIRECTV
        i = atoi(RBduration + 12);
        if (i > 0)
            XSETUP_SetReviewBufferDuration (i*MILI_PER_MIN);
    #endif

    XSETUP_GetReviewBufferDuration (&duration);
    XDEBUG_LOW_REPORT_2(0u,"split=%d, duration=%lu\n", RB_time_before_split, duration);
#endif

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_Term(void) /*ENABLE_RB_SHARING*/
{
    XDEBUG_DEFINE_FUNC("RB_Term")
    XSTATUS stat=X_OK;

    return RB_STAT(stat);
}

/* ===========================================================================*/
PUBFUNC XSTATUS RB_GetHandleByPvrRbHandle(  _in_ XPVR_RB_HANDLE rbPvrHandle,        /*ENABLE_RB_SHARING */
                                            _out_ RB_HANDLE     *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_GetHandleByPvrRbHandle")
    XSTATUS     stat=RB_ERR_NOT_FOUND;

    unsigned int i, j;

    *rbHandle = RB_HANDLE_ILLEGAL;

    /* Search in the existing client's list for given XPVR_RB_HANDLE */
    for (i=0; ((i<RB_MAX_HANDLE)&&(*rbHandle==RB_HANDLE_ILLEGAL)); i++)
    {
        for (j=0;((j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS)&&(*rbHandle==RB_HANDLE_ILLEGAL));j++)
        {

            if(ReviewBuffer[i].rb_playback_instance[j].pvr_rb_handle==rbPvrHandle)
            {
                RbConvertIndexToHandle(i, j, rbHandle );
                stat = X_OK;
                break;

            }
        }
    }

    /*
        if the requested XPVR_RB_HANDLE is not found in client's list, than check in recording part
        because the client who initiated the recording might have left already
    */
    if(*rbHandle==RB_HANDLE_ILLEGAL)
    {
        /* Search in the existing client's list for given XPVR_RB_HANDLE */
        for (i=0; ((i<RB_MAX_HANDLE)&&(*rbHandle==RB_HANDLE_ILLEGAL)); i++)
        {
            if(ReviewBuffer[i].rec_pvr_rb_handle==rbPvrHandle)
            {
                RbConvertIndexToHandle(i, 0, rbHandle );
                stat = X_OK;
                break;
            }
        }
    }

    XDEBUG_LOW_REPORT_3(0u, "pvr_rb_handle:%d rbHandle:%d stat:%d", rbPvrHandle, *rbHandle, stat );

    return stat;

}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbGetRecordingPvrRbHandle(
                            _in_ RB_HANDLE   rbHandle,
                            _out_ XPVR_RB_HANDLE   *prbPvrHandle )
{

    XDEBUG_DEFINE_FUNC("RbGetRecordingPvrRbHandle")

    XSTATUS         stat=X_OK;


    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0 (0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    *prbPvrHandle  = ReviewBuffer[UPPER_16(rbHandle)].rec_pvr_rb_handle;

    XDEBUG_LOW_REPORT_2 (0u, "getting recording PVR rb handle for RB [%d] is %d", UPPER_16(rbHandle), *prbPvrHandle );

    return RB_STAT(stat);
}


PUBFUNC XSTATUS Rb_GetMainRbHandle( _in_ RB_HANDLE   rbHandle,
                                            _out_ RB_HANDLE   *prbMainHandle)
{
    XDEBUG_DEFINE_FUNC("Rb_GetMainRbHandle")
    XSTATUS stat = X_OK;
    XSTATUS rb_lock_stat = X_ERROR;

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK && !RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0 (0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    *prbMainHandle  = UPPER_16(rbHandle);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    XDEBUG_LOW_REPORT_1 (0u, "getting main rb handle for RB [%x]", *prbMainHandle );
    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPvrRbHandle(  _in_ RB_HANDLE          rbHandle,   /* ENABLE_RB_SHARING */
                                    _out_ XPVR_RB_HANDLE    *rbPvrHandle)
{
    XDEBUG_DEFINE_FUNC("RB_GetPvrRbHandle")
    XSTATUS stat=X_OK;
    XULONG  rbIndex;
    XULONG  instanceIndex;

    RbConvertHandleToIndex(rbHandle, &rbIndex,&instanceIndex );
    *rbPvrHandle = ReviewBuffer[rbIndex].rb_playback_instance[instanceIndex].pvr_rb_handle;
    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RbSetPvrRbHandle(   _in_ RB_HANDLE          rbHandle,       /* ENABLE_RB_SHARING */
                                    _in_ XPVR_RB_HANDLE     rbPvrHandle)
/*!<
  \Description: Set the PvrRbHandle
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbSetPvrRbHandle")
    XSTATUS stat=X_OK;

    XULONG  rbIndex;
    XULONG  instanceIndex;

    RbConvertHandleToIndex(rbHandle, &rbIndex,&instanceIndex );

    XDEBUG_LOW_REPORT_3 (0u, "rbIndex:%d instanceIndex:%d rbPvrHandle:%d", rbIndex, instanceIndex, rbPvrHandle);

    ReviewBuffer[rbIndex].rb_playback_instance[instanceIndex].pvr_rb_handle=rbPvrHandle;
    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_PVR_RB_HANDLE);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRBCatalog (   _in_ RB_HANDLE      rbHandle,       /* ENABLE_RB_SHARING */
                                    _out_ XCATHANDLE    *cat_handle)
{
    XDEBUG_DEFINE_FUNC("RB_GetRBCatalog")

    XSTATUS stat = X_OK;
    XSTATUS rb_lock_stat = X_ERROR;


    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }


    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {

        if (ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle != XCATHANDLE_ILLEGAL)
        {
            XDEBUG_LOW_REPORT_2 ( 0u , "rbHandle:%d rb_items_cat_handle:%d", rbHandle, cat_handle );
            *cat_handle =  ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle;
        }
        else
        {
            stat = E_CATALOG_NULL_POINTER;
        }
    }
    else if (stat==X_OK && rbHandle==RB_HANDLE_ILLEGAL )
    {
        if (rb_all_items_cat_handle != XCATHANDLE_ILLEGAL)
        {
            XDEBUG_LOW_REPORT_2 ( 0u , "rbHandle:%d rb_all_items_cat_handle:%d", rbHandle, cat_handle );
            *cat_handle =  rb_all_items_cat_handle;
        }
        else
        {
            stat = E_CATALOG_NULL_POINTER;
        }
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "stat:%d cat_handle:%d", stat, *cat_handle );

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbAddReviewBufferFilter (     _in_ XCATHANDLE     cat_handle, /* ENABLE_RB_SHARING */
                                            _in_ XPROGHANDLE    prog_handle){
/*!<
  \Description: Filter for add RB item process
  \Parameters:
      \- XCATHANDLE : cat_handle
      \- XPROGHANDLE : prog_handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbAddReviewBufferFilter")

    return APPFUNC_filterReviewBufferAndFG(cat_handle, prog_handle);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_Notify(_in_ E_PSC_EVENT      event,          /* ENABLE_RB_SHARING */
                          _in_ PSC_EVENT_DATA   *eventData)
{
    XDEBUG_DEFINE_FUNC("RB_Notify")

    XSTATUS             stat=X_OK;
    XSTATUS             rb_lock_stat = X_ERROR;
    extern void resume_playback( void );

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XDEBUG_LOW_REPORT_1 (0u, "event:%d", event );

    if (stat==X_OK){
        switch (event){
            case E_PSC_EVENT_XCON_RECORD_STOPPED:
            case E_PSC_EVENT_XCON_PLAY_STOPPED:
                stat=RbHandleXconnRecordPlayStoped(event,eventData);
                break;
            case E_PSC_EVENT_RECORD_ENDED:
                stat=RbHandleRecordSFRBEnded(eventData);
            case E_PSC_EVENT_PLAY_ENDED:
                stat=RbHandleRecordPlayEnded(event,eventData);
                break;
            case E_PSC_EVENT_PLAY_STOPPING:
                stat=RbHandlePlayStopping(eventData);
                break;
            case E_PSC_EVENT_RECORD_STARTED:
                stat=RbHandleRecordStarted(eventData);
                break;
            case E_PSC_EVENT_XCON_EIT_NEW_EVENT:
                stat=RbHandleEITnewEvent(eventData);
                break;
            case E_PSC_EVENT_XCON_NEW_EVENT_REACHED_1:
            case E_PSC_EVENT_XCON_NEW_EVENT_REACHED_2:
                stat=RbHandleXconNewEventReached(event,eventData);
                break;
            case  E_PSC_EVENT_CATALOG_PROP_CHANGED:
                stat = RbHandlePropChanged(eventData);
                break;
            case E_PSC_EVENT_RECORD_START_WARNING:
            case E_PSC_EVENT_RECORD_PLAY_WARNING:
                stat = RbHandleWarn(event,eventData);
                break;
            case E_PSC_EVENT_EVENT_END_TIME_ARRIVED:
                stat = RbHandleSplit(eventData);
                break;
            default:
                break;
        }
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSendMessage (XMSG *msg){      /* ENABLE_RB_SHARING */
/*!<
  \Description: Send message via XTV_SendMessage
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XSTATUS stat=X_OK;

    stat=XTV_SendMessage (msg);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSendXconnMessage (   _in_ XCONNECTION        xconn,       /* ENABLE_RB_SHARING */
                                        _in_ XPROGRAM_ID        progId,
                                        _in_ XUSHORT            event){
/*!<
  \Description: Send message via XTV_SendMessage
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbSendXconnMessage")

    XSTATUS     stat=X_OK;
    XMSG        msg;

    /* Send message */
    msg.XCLASS=PSC_MSG_CLASS;
    msg.XTYPE=event;
    msg.PVR_MSG_CONNECTION_ID=xconn;
    msg.PVR_MSG_REASON=progId;

    stat=RbSendMessage (&msg);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_ReceiveMsg (_in_ XMSG *msg)  /* ENABLE_RB_SHARING */
{
    XDEBUG_DEFINE_FUNC("RB_ReceiveMsg")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XCONNECTION     xconn=XCONNECTION_INVALID;
    XPROGRAM_ID     progId=XPROGRAM_ID_ILLEGAL;
    RB_HANDLE       rb_handle;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    switch (msg->XCLASS){
        case PSC_MSG_CLASS:
            switch (msg->XTYPE){
                case E_PSC_NOTIFY_INTERNAL_RB_PLAY_STOP:
                    xconn=(XCONNECTION) msg->PVR_MSG_CONNECTION_ID;
                    progId=(XPROGRAM_ID) msg->PVR_MSG_REASON;
                    XDEBUG_LOW_REPORT_2(0u,"E_PSC_NOTIFY_INTERNAL_RB_PLAY_STOP Play prog=%d,xconn=%d\n",progId,xconn);
                    stat=RbHandleStopPlayMsg(xconn,progId,XFALSE);
                    break;
                case E_PSC_NOTIFY_INTERNAL_RB_REC_STOP:
                    xconn=(XCONNECTION) msg->PVR_MSG_CONNECTION_ID;
                    progId=(XPROGRAM_ID) msg->PVR_MSG_REASON;
                    XDEBUG_LOW_REPORT_2(0u,"E_PSC_NOTIFY_INTERNAL_RB_REC_STOP Record prog=%d,xconn=%d\n",progId,xconn);
                    stat=RbHandleStopRecordMsg(xconn,progId,XFALSE);
                    break;
                case E_PSC_NOTIFY_INTERNAL_RB_PROP_START_OFFSET_CHANGED:
                    xconn=(XCONNECTION) msg->PVR_MSG_CONNECTION_ID;
                    progId=(XPROGRAM_ID) msg->PVR_MSG_REASON;
                    XDEBUG_LOW_REPORT_2(0u,"E_PSC_NOTIFY_INTERNAL_RB_PROP_START_OFFSET_CHANGED Record prog=%d,xconn=%d\n",progId,xconn);
                    stat=RbHandlePropStartTimeOffsetChanged(progId);
                    break;
                case E_PSC_NOTIFY_INTERNAL_RB_CLEAN_FILE_REQUEST:
                    rb_handle = (RB_HANDLE)msg->info.l[0];
                    XDEBUG_LOW_REPORT_1(0u, "E_PSC_NOTIFY_INTERNAL_RB_CLEAN_FILE_REQUEST rb_handle=%d\n",rb_handle);
                    RbcleanupRBfile( rb_handle, XTRUE);
                    break;

                case E_PSC_NOTIFY_INTERNAL_RB_TIMER :
                    rb_handle = (RB_HANDLE)msg->info.l[0];
                    XDEBUG_LOW_REPORT_1(0u,"(RBLC_1000)E_PSC_NOTIFY_INTERNAL_RB_TIMER. Calling RbSetTimer with rb_handle=%d\n", rb_handle);
                    if(ReviewBuffer[UPPER_16(rb_handle)].rec_pvr_rb_handle==XPVR_RB_HANDLE_ILLEGAL)
                    {
                        XDEBUG_WARNING_1(0u,"[rb_handle=%d] E_PSC_NOTIFY_INTERNAL_RB_TIMER arrived for illegal RB! Ignoring...", rb_handle);
                    }
                    else
                    {
                        stat = RB_ReEvaluateTrimmingByRB(rb_handle,XFALSE);
                        if(stat!=XSTATUS_OK)
                        {
                            XDEBUG_LOW_REPORT_2 (0u, "rb_handle:%d RB_ReEvaluateTrimmingByRB failed with status %d", rb_handle, stat );
                        }
                        stat = RB_DeleteReviewBufferFilesEx(rb_handle);
                        if(stat!=XSTATUS_OK)
                        {
                            XDEBUG_LOW_REPORT_2 (0u, "rb_handle:%d RB_DeleteReviewBufferFilesEx failed with status %d", rb_handle, stat );
                        }
                        stat = RbSetTimer(rb_handle);
                        if(stat!=XSTATUS_OK)
                        {
                            XDEBUG_LOW_REPORT_2 (0u, "rb_handle:%d RbSetTimer failed with status %d", rb_handle, stat );
                        }
                    }
                    break;

                default:
                    XDEBUG_LOW_REPORT_2(0u,"MSG:%d,%d unknown\n",msg->XCLASS,msg->XTYPE);
                    break;
            }/*switch type*/
            break;
        default:
            XDEBUG_LOW_REPORT_2(0u,"MSG:%d,%d unknown\n",msg->XCLASS,msg->XTYPE);
            break;
    }/* switch class*/

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/* ===========================================================================*/
PUBFUNC XSTATUS RB_DebugDisplay(void)   /* ENABLE_RB_SHARING */
{
    XDEBUG_DEFINE_FUNC("RB_DebugDisplay")

    XSTATUS         stat                    = X_OK;

#ifdef PSC_DEBUG_ON
    XSTATUS         rb_lock_stat            = X_ERROR;
    XUCHAR          src_str1 [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    unsigned int    i = 0;
    XUSHORT         client_index=0;
    XBOOL           start_auto_guard_time   = XFALSE;
    XBOOL           end_auto_guard_time     = XFALSE;
    XCHAR           client_profile_string[RB_CLIENT_PROFILE_STR_LEN];
    XDURATION       RB_Size                 = 0;
    XDURATION       start_guard_time        = 0;
    XDURATION       end_guard_time          = 0 ;

    char            start_guard_time_str [11] = "Auto";
    char            end_guard_time_str [11]   = "Auto";

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XPVR_GO(stat == X_OK);

    XPVR_STAT_GO(   XSETUP_GetReviewBufferDuration (&RB_Size)                   );
    XPVR_STAT_GO(   XSETUP_GetStartAutoRecordGuardTime (&start_auto_guard_time) );
    XPVR_STAT_GO(   XSETUP_GetStartRecordGuardTime(&start_guard_time)           );
    XPVR_STAT_GO(   XSETUP_GetEndAutoRecordGuardTime (&end_auto_guard_time)     );
    XPVR_STAT_GO(   XSETUP_GetEndRecordGuardTime(&end_guard_time)               );

    if (start_auto_guard_time == XFALSE) {
        sprintf (start_guard_time_str, "%ld", start_guard_time);
    }

    if (end_auto_guard_time == XFALSE) {
        sprintf (end_guard_time_str, "%ld", end_guard_time);
    }

    XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG, " ======= Begin:RB_DISPLAY ========\n");

    XDEBUG_LOW_REPORT_4(
        XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG,
        "RB size:%d, SGT:%s, EGT:%s, stat:%d \n",
        RB_Size, start_guard_time_str, end_guard_time_str, stat);

    for (i = 0; ((i < RB_MAX_HANDLE)&&(stat == X_OK)); i++)
    {
        TYPE2STR_EAPI_XLOCATOR (&ReviewBuffer[i].src, src_str1);
        if(ReviewBuffer[i].catalogProgId != XPROGRAM_ID_ILLEGAL)
        {
            XDEBUG_LOW_REPORT_6(
                        0u,
                        "%d) Recording Program:%5d xcon:%d file_name:[%s] src[%s], referenceCounter[%d]",
                        i,
                        ReviewBuffer[i].catalogProgId,
                        ReviewBuffer[i].recordXconn,
                        ReviewBuffer[i].RecFileName,
                        src_str1,
                        ReviewBuffer[i].referenceCounter);

            XDEBUG_LOW_REPORT_4(
                        0u,
                        "stopRBXconnID[%d], stopRecordRbXconnId[%d], rb_cat_handle[%d], rec_pvr_rb_handle[%d]",
                        ReviewBuffer[i].stopRB_xconnId,
                        ReviewBuffer[i].stopRecordRbXconnId,
                        ReviewBuffer[i].rb_cat_handle,
                        ReviewBuffer[i].rec_pvr_rb_handle);

            for(client_index=0;client_index<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;client_index++)
            {
                /*TODO: seperate out the client printing part so that the funciton can be used in other places as well*/
                if(ReviewBuffer[i].rb_playback_instance[client_index].ClientProfile==XPVR_RB_CLIENT_PROFILE_CD)
                {
                    strcpy((char*)client_profile_string, "     CD");
                }
                else if(ReviewBuffer[i].rb_playback_instance[client_index].ClientProfile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                {
                    strcpy((char*)client_profile_string, "    STB");
                }
                else if(ReviewBuffer[i].rb_playback_instance[client_index].ClientProfile==XPVR_RB_CLIENT_PROFILE_IPC)
                {
                    strcpy((char*)client_profile_string, "    IPC");
                }
                else if(ReviewBuffer[i].rb_playback_instance[client_index].ClientProfile == XPVR_RB_CLIENT_PROFILE_BACKGROUND)
                {
                    strcpy((char*)client_profile_string, "    BACKGROUND");
                }
                else if(ReviewBuffer[i].rb_playback_instance[client_index].ClientProfile == XPVR_RB_CLIENT_PROFILE_TRANSCODE)
                {
                    strcpy((char*)client_profile_string, "    TRANS");
                }
                else
                {
                    strcpy((char*)client_profile_string, "   FREE");
                }
                XDEBUG_LOW_REPORT_5(
                        0u,
                        " %2d)client: %s playxcon:%d PlayHandle:%d file_name:%s",
                        client_index,
                        client_profile_string,
                        ReviewBuffer[i].rb_playback_instance[client_index].viewingXconn,
                        ReviewBuffer[i].rb_playback_instance[client_index].PlayHandle,
                        ReviewBuffer[i].rb_playback_instance[client_index].playFileName);
            }
        }

    }

XPVR_EXIT_POINT;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
    " ======= End:RB_DISPLAY == stat:%d ======\n", stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }
#endif /* PSC_DEBUG_ON */

    return RB_STAT(stat);
}



/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleXconnRecordPlayStoped(      _in_ E_PSC_EVENT        event,  /* ENABLE_RB_SHARING */
                                                    _in_ PSC_EVENT_DATA *eventData){
/*!<
  \Description: Handle Play/Record xcon stoped
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandleXconnRecordPlayStoped")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog;
    XPROGHANDLE         hProgram;
    XBOOL               isTempPlayedRb=XFALSE;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XCONNID             stoppingXconnId=E_XCONNID_UNDEF;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    RECORD_HANDLE       recHandle=RECORD_HANDLE_ILLEGAL;
    PPLAY_HANDLE         playHandle=PPLAY_HANDLE_ILLEGAL;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    if (stat==X_OK){
        switch (event){
            case E_PSC_EVENT_XCON_RECORD_STOPPED:
                xconn=(eventData->xcon_data).xcon;
                stat=RbRecordFindByXcon(RB_HANDLE_ILLEGAL,xconn,RECORD_HANDLE_ILLEGAL,&recHandle);
                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
                if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL)
                    stat=Record_GetProgram(recHandle,&progId);
                break;
            case E_PSC_EVENT_XCON_PLAY_STOPPED:
                xconn=(eventData->xcon_data).xcon;

                stat=PPlay_FindByXcon(xconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
                if (stat==X_OK && playHandle!=PPLAY_HANDLE_ILLEGAL)
                {
                    stat=PPlay_GetProgram(playHandle,&progId);
                }
                break;
            default:
                XDEBUG_LOW_REPORT_1(0u,"Notify:%d unknown\n",event);
                break;
        }
    }

    if (stat==X_OK){
        stat=RB_FindByXconn(xconn,&rbHandle);
        if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
    }

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat = RB_GetRBCatalog(rbHandle, &hCatalog);

        if (stat==X_OK) {
            lock_stat=XCATALOG_Lock(hCatalog);
            stat=lock_stat;
        }

        if (stat == X_OK)
            handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
        if (handle_stat == X_OK){
            if (stat == X_OK)
                stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);

            if (stat==X_OK && (CATALOG_IsReviewBuffer(hCatalog, hProgram) || isTempPlayedRb)){
                switch (event){
                    case E_PSC_EVENT_XCON_RECORD_STOPPED:
                        stat=PANEL_GetConIdByXcon(xconn,&stoppingXconnId);
                        if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
                            stat=RbSetStopRecordXconnId(rbHandle,stoppingXconnId);
                        }
                        XDEBUG_LOW_REPORT_4(0u,"E_PSC_EVENT_XCON_RECORD_STOPPED xcon=%d, conId=%d, prog=%d, stat=%d\n",xconn,stoppingXconnId,progId,stat);
                        break;
                    case E_PSC_EVENT_XCON_PLAY_STOPPED:
                        stat=PANEL_GetConIdByXcon(xconn,&stoppingXconnId);
                        if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
                            stat=RbSetStopPlayXconnId(rbHandle,stoppingXconnId);
                        XDEBUG_LOW_REPORT_4(0u,"E_PSC_EVENT_XCON_PLAY_STOPPED xcon=%d, conId=%d, prog=%d, stat=%d\n",xconn,stoppingXconnId,progId,stat);
                        break;
                    default:
                        XDEBUG_LOW_REPORT_1(0u,"Notify:%d unknown\n",event);
                        break;
                }/*switch type*/
            }

            if (handle_stat==X_OK)
                handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
            if (stat==X_OK)
                stat=handle_stat;
        }

        if (lock_stat==X_OK) {
            lock_stat=XCATALOG_Unlock(hCatalog);
        }
        if (stat==X_OK) {
            stat=lock_stat;
        }
    }   /* if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL) */
    ASSERT_STAT

    return RB_STAT(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleRecordPlayEnded(_in_ E_PSC_EVENT        event,  /* ENABLE_RB_SHARING */
                                        _in_ PSC_EVENT_DATA *eventData){
/*!<
  \Description: Handle Play/Record PSC SM stoped
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandleRecordPlayEnded")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
  XCATHANDLE            hCatalog;
  XPROGHANDLE           hProgram=XPROGHANDLE_ILLEGAL;
    XBOOL               isTempPlayedRb=XFALSE;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    XRECORD_REASON      reason;
        XLOCATOR            destlocator;
XBOOL               b_IsInDepth=XFALSE;

    memset(&destlocator,0, sizeof ( XLOCATOR ) );

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();
    XDEBUG_LOW_REPORT_2 (0u, "event(%d) received stat:%d", event, stat );

    if (stat==X_OK && (eventData->play_record_data).is_another_on_xcon==XFALSE)
    {
        xconn=(eventData->play_record_data).xcon;
        progId=(eventData->play_record_data).prog_id;
        reason=(eventData->play_record_data).reason;
        XDEBUG_LOW_REPORT_2 (0u, "xconn:%d progId:%lu", xconn, progId );
        if (stat == X_OK)
            stat=RB_FindByXconn(xconn,&rbHandle);

        if (stat==RB_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
            stat=X_OK;
        }

        XDEBUG_LOW_REPORT_2 (0u, "stat:%d rbHandle:%d", stat, rbHandle );

        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
        {

            if (stat==X_OK)
            {
                stat = RB_GetRBCatalog(rbHandle, &hCatalog);
            }

            if (stat==X_OK)
            {
                lock_stat=XCATALOG_Lock(hCatalog);
                stat=lock_stat;
            }

            XDEBUG_LOW_REPORT_2 (0u, "stat:%d hCatalog:%d", stat, hCatalog );

            if (stat == X_OK)
            {
                if(progId!=XPROGRAM_ID_ILLEGAL)
                {
                    handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
                }
                else
                {
                    handle_stat = X_OK;
                }
            }
            XDEBUG_LOW_REPORT_1 (0u, "handle_stat:%d", handle_stat );
            if (handle_stat == X_OK)
            {
                if (stat == X_OK)
                {
                    if(hProgram!=XPROGHANDLE_ILLEGAL)
                    {
                        stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);
                    }
                }
                if(stat==X_OK)
                {

                    if (stat==X_OK)
                        stat=RB_IsInDepth(xconn,&b_IsInDepth);

                    XDEBUG_LOW_REPORT_2 (0u, "xcon:%d b_IsInDepth:%d", xconn, b_IsInDepth );

                    switch (event)
                    {
                        case E_PSC_EVENT_RECORD_ENDED:
                        {
                            /* CSCuz61650-After multiple signal loss and regain, streaming of the service tuned in STB fails */
                            /* In this case we are getting E_XREC_ERR_REASON_FILE_ERROR. So we initiate cleanup of RB */
                            if (stat==X_OK)
                            {
                                stat=RB_SetRecordReason(rbHandle, reason);
                            }

                            if(hProgram!=XPROGHANDLE_ILLEGAL)
                            {
                                if (stat==X_OK && b_IsInDepth==XTRUE)
                                {
                                    XDEBUG_LOW_REPORT_0 (0u, "E_PSC_NOTIFY_INTERNAL_RB_REC_STOP posted" );
                                    stat=RbSendXconnMessage(xconn,progId,E_PSC_NOTIFY_INTERNAL_RB_REC_STOP);
                                }
                                else
                                {
                                stat = RbHandleStopRecordMsg(xconn, progId, XTRUE );
                                }
                            }
                        }
                        break;

                        case E_PSC_EVENT_PLAY_ENDED:
                        {
                            XDEBUG_LOW_REPORT_1 ( 0u, "Handling end of playback:%d", progId );

                            stat=RbHandleStopPlayMsg(xconn,progId,XTRUE);

                            if (stat==X_OK)
                                stat=XPVR_StopLiveOnDestination ( &destlocator );
                        }
                        break;

                        default:
                            /* Do nothing */
                            break;
                    }
                }

                if (handle_stat==X_OK)
                {
                    if(hProgram!=XPROGHANDLE_ILLEGAL)
                    {
                        handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
                    }
                }
                if (stat==X_OK)
                    stat=handle_stat;
            }

            if (lock_stat==X_OK) {
                lock_stat=XCATALOG_Unlock(hCatalog);
            }
            if (stat==X_OK) {
                stat=lock_stat;
            }
        }   /* if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL) */
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleRecordSFRBEnded(_in_ PSC_EVENT_DATA *eventData){    /* ENABLE_RB_SHARING */
/*!<
  \Description: Handle a Record that has been stopped.
                Check   if this event is a RB event
                    and if this RB recording has been already stopped
                    and then if this event is SFRB
                If all of these are true, the event is unSFRB.
  \Parameters:
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandleRecordSFRBEnded")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         hProgram;
    XBOOL               isSFRB=XFALSE;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    XPVR_RB_HANDLE      rbPvrHandle = XPVR_RB_HANDLE_ILLEGAL;
    XCONNECTION         rbRecXconn=XCONNECTION_INVALID;

    /* if fatal error occur, don't get into any public function */
    stat = PSC_GetFatalError();

    /* Retrieve the xconn and prog id of the stopped event */
    if (stat==X_OK) {
        xconn = (eventData->play_record_data).xcon;
        progId = (eventData->play_record_data).prog_id;
    }

    /* Get the RB all items catalog */
    if (stat == X_OK) {
        stat = RbGetCatalogHandle(RB_HANDLE_ILLEGAL, &hCatalog);
    }

    /* Lock the catalog */
    if (stat == X_OK) {
        lock_stat = XCATALOG_Lock(hCatalog);
        stat = lock_stat;
    }

    /* Retrieve the prog handle for this event */
    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
    }

    XDEBUG_LOW_REPORT_2(0u,"Find by Id return stat: %d, prog Id: %d", handle_stat, progId);

    /* Continue only if this event is a RB event */
    if ((handle_stat == X_OK) && (stat == X_OK) && (CATALOG_IsReviewBuffer(hCatalog, hProgram))) {

        /* Get the PVR RB Handle */
        if (stat == X_OK) {
            stat = RbGetPvrHandle(hCatalog, hProgram, &rbPvrHandle);
        }

        /* Get the RB handle */
        if (stat == X_OK) {
            stat = RB_GetHandleByPvrRbHandle(rbPvrHandle, &rbHandle);
        }

        /* Get the record xcon for this RB handle */
        if ((stat == X_OK) && (rbHandle!=RB_HANDLE_ILLEGAL)) {
            stat = RB_GetRecordXcon(rbHandle, &rbRecXconn);
        }

        /* if the RB xconn is not the same as the record xconn */
        /* it means that the RB xconn is illegal ! And a the record of this RB event */
        /* has been stopped after the RB recording */
        if (rbRecXconn != xconn) {

            /* Get the SFRB flag */
            if(stat == X_OK) {
                stat = XCATALOG_GetPropBool(hCatalog, hProgram, E_XCATALOG_PROP_SAVE_FROM_RB, &isSFRB);
            }

            XDEBUG_LOW_REPORT_0(0u,"The event is SFRB and RB recording is stopped, unsigning SFRB");

            /* If the SFRB flag is on, remove it */
            if ((stat == X_OK) && (isSFRB == XTRUE)) {
                stat = RB_SetSaveItemFromRBInternal (hCatalog, hProgram, XFALSE);
            }
        }
    }

    /* Free the program handle */
    if (handle_stat == X_OK) {
        handle_stat = XCATALOG_FreeProgramHandle(hCatalog, hProgram);
    }

    /* Unlock the Catalog */
    if (lock_stat == X_OK) {
        lock_stat = XCATALOG_Unlock(hCatalog);
    }

    if (stat == X_OK) {
        stat = lock_stat;
    }

    ASSERT_STAT

    return RB_STAT(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePlayStopping(_in_ PSC_EVENT_DATA    *eventData){    /* ENABLE_RB_SHARING */
/*!<
  \Description: Handle sign that Playback of RB is in process, use for prevents other operation like, RB_Stop
  \Parameters:
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandlePlayStopping")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog;
    XPROGHANDLE         hProgram;
    XBOOL               isTempPlayedRb=XFALSE;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    if (stat==X_OK && (eventData->play_record_data).is_another_on_xcon==XFALSE){
        xconn=(eventData->play_record_data).xcon;
        progId=(eventData->play_record_data).prog_id;

        if (stat == X_OK)
            stat=RB_FindByXconn(xconn,&rbHandle);
        if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
            stat = RB_GetRBCatalog(rbHandle, &hCatalog);

            if (stat==X_OK) {
                lock_stat=XCATALOG_Lock(hCatalog);
                stat=lock_stat;
            }

            if (stat == X_OK)
                handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
            if (handle_stat == X_OK){
                if (stat == X_OK)
                    stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);

                if (stat==X_OK && (CATALOG_IsReviewBuffer(hCatalog, hProgram) || isTempPlayedRb)){

                    stat=RbSetIsStoppingPlay(rbHandle,XTRUE);
                    RB_DebugDisplay();
                    Record_DebugDisplay();
                    PPlay_DebugDisplay();
                }

                if (handle_stat==X_OK)
                    handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
                if (stat==X_OK)
                    stat=handle_stat;
            }

            if (lock_stat==X_OK) {
                lock_stat=XCATALOG_Unlock(hCatalog);
            }
            if (stat==X_OK) {
                stat=lock_stat;
            }
        }   /* if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL) */
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleRecordStarted(_in_ PSC_EVENT_DATA   *eventData){    /* ENABLE_RB_SHARING */
/*!<
\Description: Handle Record Started
\Parameters:
  \- eventData : event data
\Returns: XSTATUS_OK on successful completion
    other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandleRecordStarted")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         hProgram;
    XBOOL               isTempPlayedRb=XFALSE;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    XBOOL               isToSendStartMsg=XFALSE;
    XLOCATOR            destLocator;
    XBOOL               isInSplit=XFALSE;
    PSC_EVENT_DATA      EventData;
    XULONG clnt_indx;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if (stat==X_OK)
    {
        xconn=(eventData->play_record_data).xcon;

        progId=(eventData->play_record_data).prog_id;

        /*retrieve the rbhandle of the client interested in record started notification*/
        stat=RB_FindByXconn(xconn,&rbHandle);

        /*notification is not meant for any record or playback associated with RB*/
        if (stat==RB_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
            stat=X_OK;
        }
#if 0
        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
        {
            /*whether to notify the client or not*/
            stat=RbGetIsToSendStartMsg(rbHandle,&isToSendStartMsg);

            if (stat==X_OK && isToSendStartMsg==XTRUE)
            {
                progId=(eventData->play_record_data).prog_id;
            }
        }
#endif
    }

    XDEBUG_LOW_REPORT_4(0u,
        "stat:%d rbHandle:%d xconn:%d progId:%d",
        stat,
        rbHandle,
        xconn,
        progId );

    if (stat==X_OK && rbHandle != RB_HANDLE_ILLEGAL /*&& isToSendStartMsg==XTRUE*/)
    {
        stat = RB_GetRBCatalog(rbHandle, &hCatalog);

        if (stat == X_OK)
        {
            lock_stat=XCATALOG_Lock(hCatalog);
            stat=lock_stat;
        }

        if (stat == X_OK)
            handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);


        XDEBUG_LOW_REPORT_2 (0u, "stat:%d handle_stat:%d", stat, handle_stat );

        if (handle_stat == X_OK)
        {
            if (stat == X_OK)
                stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);

            XDEBUG_LOW_REPORT_3 (0u,
                "stat:%d isTempPlayedRb:%d IsRB:%d",
                stat,
                isTempPlayedRb,
                CATALOG_IsReviewBuffer(hCatalog, hProgram) );

            if (stat==X_OK
                && (CATALOG_IsReviewBuffer(hCatalog, hProgram) || isTempPlayedRb))
            {
                stat=RbGetIsInSplit(rbHandle,&isInSplit);

                XDEBUG_LOW_REPORT_3 (0u,
                    "stat:%d isInSplit:%d is_rb_started_by_cd:%d",
                    stat,
                    isInSplit,
                    ReviewBuffer[UPPER_16(rbHandle)].is_rb_started_by_cd );

                /*find all the interested clients for notification*/
                for (clnt_indx = 0; (clnt_indx < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS); clnt_indx++)
                {
                    RbConvertIndexToHandle(UPPER_16(rbHandle), clnt_indx, &rbHandle);

                    /*whether to notify the client or not*/
                    stat=RbGetIsToSendStartMsg(rbHandle, &isToSendStartMsg);

                    if (stat==X_OK && isToSendStartMsg==XTRUE)
                    {
                        EventData.rb_data.rb_handle = rbHandle;
                        EventData.rb_data.reason = ReviewBuffer[UPPER_16(rbHandle)].record_reason;

                        XDEBUG_LOW_REPORT_0 ( 0u , "Handling of recording started" );

                        XTV_Notify(E_PSC_EVENT_RB_STARTED,&EventData);

                        if (stat==X_OK)
                        {
                            stat=RB_GetDestination(rbHandle, &destLocator);

                            if(isInSplit == XTRUE)
                            {
                                stat=XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,xconn,E_XREC_ERR_REASON_RESTARTED,XCLIENT_ILLEGAL_ID,&destLocator);
                            }
                            else
                            {
                                if(!(ReviewBuffer[UPPER_16(rbHandle)].is_rb_started_by_cd))
                                {
                                    stat=XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,xconn,E_REC_ERR_REASON_OKAY,XCLIENT_ILLEGAL_ID,&destLocator);
                                }
                            }

                            XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD prog_id:%d, xcon:%d \n", progId, xconn);
                        }

                        if (stat==X_OK)
                        {
                            stat = RbSendSavedInstruction (rbHandle);
                        }

                        if (stat==X_OK)
                            stat=RbSetIsToSendStartMsg(rbHandle,XFALSE);

                        MIL_LOG_2(stat, STARTED_RB__PROG_ID_d_REC_XCON_d, progId, xconn);
                    }
                }

                RB_DebugDisplay();
                Record_DebugDisplay();
                PPlay_DebugDisplay();
            }

            if (handle_stat==X_OK)
                handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);

            if (stat==X_OK)
                stat=handle_stat;
        }

        if (lock_stat==X_OK) {
            lock_stat=XCATALOG_Unlock(hCatalog);
        }
        if (stat==X_OK) {
            stat=lock_stat;
        }

        ASSERT_STAT
    }

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL && isToSendStartMsg==XFALSE)
    {
        XUSHORT idx;
        /*
         * When signal is lost,E_XREC_WARN_REASON_TUNE_FAILED will be stored in record_reason.
         * On signal regain, same function will be called. Reset the record reason once signal is regained.
         */
        ReviewBuffer[UPPER_16(rbHandle)].record_reason = E_XREC_ERR_LAST;

        for(idx = 0;idx < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;idx++)
        {
            /* Notify clients that RB has started after signal loss */
            if((ReviewBuffer[UPPER_16(rbHandle)].record_reason == E_XREC_WARN_REASON_TUNE_FAILED)
                && ((ReviewBuffer[UPPER_16(rbHandle)].is_rb_started_by_cd==XTRUE)
                ||(ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[idx].ClientProfile == XPVR_RB_CLIENT_PROFILE_CD)))
            {
                RbConvertIndexToHandle(UPPER_16(rbHandle),idx,&rbHandle);
                EventData.rb_data.rb_handle = rbHandle;
                EventData.rb_data.reason = ReviewBuffer[UPPER_16(rbHandle)].record_reason;

                XDEBUG_LOW_REPORT_1 ( 0u , "Handling of recording started rbHandle=%d",rbHandle );

                XTV_Notify(E_PSC_EVENT_RB_STARTED,&EventData);
            }
        }
    }
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleEITnewEvent(_in_ PSC_EVENT_DATA     *eventData){    /* ENABLE_RB_SHARING */
/*!<
  \Description: Handle new EIT arrived, need to book/sign next RB entry in DB & retrieve info
  \Parameters:
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandleEITnewEvent")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog;
    XPROGHANDLE         hProgram;
    XBOOL               isTempPlayedRb=XFALSE;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    RECORD_HANDLE       recHandle=RECORD_HANDLE_ILLEGAL;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    XBOOL               IsInStopRB_Process = XFALSE;
    XCONNID             rbStopRecXconnId = E_XCONNID_UNDEF;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    if (stat == X_OK)
        xconn=(eventData->xcon_data).xcon;
    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);
    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        stat=RB_GetProgram(rbHandle, &progId);

        if (stat==X_OK)
            stat=Record_FindByProgram(progId,&recHandle);

        if (stat==RECORD_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");
            stat=X_OK;
        }
        if (stat==X_OK && recHandle==RECORD_HANDLE_ILLEGAL)
        {
            progId=XPROGRAM_ID_ILLEGAL;
        }
        if (stat==X_OK)
        {
            stat = RB_GetRBCatalog(rbHandle, &hCatalog);
        }

        if (stat==X_OK) {
            lock_stat=XCATALOG_Lock(hCatalog);
            stat=lock_stat;
        }

        if (stat == X_OK)
            handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);

        if (handle_stat == X_OK)
        {
            if (stat == X_OK)
                stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);

            if (stat==X_OK && (CATALOG_IsReviewBuffer(hCatalog, hProgram) || isTempPlayedRb))
            {
                if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
                {
                    IsInStopRB_Process=RB_IsStopping(rbHandle, &rbStopRecXconnId);
                    if (stat==X_OK && IsInStopRB_Process==XFALSE)
                    {
                        XDEBUG_LOW_REPORT_2(0u,"<TAG1> E_PSC_EVENT_XCON_EIT_CHANGED prog=%d,xconn=%d\n",progId,xconn);
                        stat=RbAddNextItem(xconn,progId);
                    }
                }

                RB_DebugDisplay();
                Record_DebugDisplay();
                PPlay_DebugDisplay();
            }

            if (handle_stat==X_OK)
                handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
            if (stat==X_OK)
                stat=handle_stat;
        }

        if (lock_stat==X_OK)
        {
            lock_stat=XCATALOG_Unlock(hCatalog);
        }
        if (stat==X_OK)
        {
            stat=lock_stat;
        }
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleXconNewEventReached(   _in_ E_PSC_EVENT        event,           /* ENABLE_RB_SHARING */
                                                _in_ PSC_EVENT_DATA *eventData){
/*!<
  \Description: Handle reach in event while play back (transitions between two events in RB play)
                Handling is separate to 2 message cause of the big payload.
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandleXconNewEventReached")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog;
    XPROGHANDLE         hProgram;
    XBOOL               isTempPlayedRb=XFALSE;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    XDURATION           offset=XDURATION_NULL;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    if (stat==X_OK){
        switch (event){
            case E_PSC_EVENT_XCON_NEW_EVENT_REACHED_1:
                xconn=(eventData->xcon_data).xcon;
                progId=(XPROGRAM_ID)((eventData->xcon_data).extra);
                break;
            case E_PSC_EVENT_XCON_NEW_EVENT_REACHED_2:
                xconn=(eventData->xcon_data).xcon;
                stat=RB_FindByXconn(xconn,&rbHandle);
                if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
                if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
                    stat=RbGetNewPlayProgId(rbHandle,&progId);
                offset=(XDURATION)((eventData->xcon_data).extra);
                break;
            default:
                XDEBUG_LOW_REPORT_1(0u,"Notify:%d unknown\n",event);
                break;
        }
    }

    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);
    if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat = RB_GetRBCatalog(rbHandle, &hCatalog);

        if (stat==X_OK) {
            lock_stat=XCATALOG_Lock(hCatalog);
            stat=lock_stat;
        }

        if (stat == X_OK)
            handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
        if (handle_stat == X_OK){
            if (stat == X_OK)
                stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);

            if (stat==X_OK && (CATALOG_IsReviewBuffer(hCatalog, hProgram) || isTempPlayedRb)){

                switch (event){
                    case E_PSC_EVENT_XCON_NEW_EVENT_REACHED_1:
                        XDEBUG_LOW_REPORT_2(0u,"E_PSC_EVENT_XCON_NEW_EVENT_REACHED_1 prog=%d,offset=%d\n",progId,offset);
                        stat=RbReceivedReachedNewEventPart1Msg(xconn,progId);
                        break;
                    case E_PSC_EVENT_XCON_NEW_EVENT_REACHED_2:
                        XDEBUG_LOW_REPORT_2(0u,"E_PSC_EVENT_XCON_NEW_EVENT_REACHED_2 prog=%d,offset=%d\n",progId,offset);
                        stat=RbReceivedReachedNewEventPart2Msg(xconn,offset);
                        /* fix Sky CQ98035 In case playback connection is in stopping state
                        RbReceivedReachedNewEventPart2Msg could return PLAY_ERR_ALREADY_PLAYING*/
                        if (stat==PPLAY_ERR_ALREADY_PLAYING) {XDEBUG_LOW_REPORT_0(0u,"!! stat = PLAY_ERR_ALREADY_PLAYING \n");stat=X_OK;}
                        if (stat==PPLAY_ERR_IN_TRANSITION) {XDEBUG_LOW_REPORT_0(0u,"!! stat = PLAY_ERR_IN_TRANSITION \n");stat=X_OK;}
                        break;
                    default:
                        XDEBUG_LOW_REPORT_1(0u,"Notify:%d unknown\n",event);
                        break;
                }/*switch type*/

                RB_DebugDisplay();
                Record_DebugDisplay();
                PPlay_DebugDisplay();
            }

            if (handle_stat==X_OK)
                handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
            if (stat==X_OK)
                stat=handle_stat;
        }

        if (lock_stat==X_OK) {
            lock_stat=XCATALOG_Unlock(hCatalog);
        }
        if (stat==X_OK) {
            stat=lock_stat;
        }
    }   /* if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL) */

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePropChanged(_in_ PSC_EVENT_DATA     *eventData){    /*ENABLE_RB_SHARING*/
/*!<
  \Description: Handle changes to catalog properties
  \Parameters:
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbHandlePropChanged")

    XSTATUS             stat=X_OK;
    XSTATUS             handle_stat=X_ERROR;
    XSTATUS             lock_stat=X_ERROR;
    XCATHANDLE          hCatalog;
    XPROGHANDLE         hProgram;
    XPROGRAM_ID         progId=XPROGRAM_ID_ILLEGAL;
    XDURATION           start_skevt_time = XDURATION_MAX;

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    if (stat==X_OK){
        stat = RB_GetRBCatalog(RB_HANDLE_ILLEGAL,&hCatalog);
    }

    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(hCatalog);
        stat=lock_stat;
    }

    if (stat==X_OK){
        switch ((eventData->catalog_data).prop_num){
            case E_XCATALOG_PROP_SCHEDULED_START_OFFSET:
                progId=(eventData->catalog_data).prog_id;

                if (stat == X_OK)
                    handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
                if (handle_stat == X_OK){
                    if (stat==X_OK && CATALOG_IsReviewBuffer(hCatalog, hProgram)){
                        if (stat==X_OK) {
                            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)& start_skevt_time);
                        }
                        if (stat==X_OK && RB_IS_DURATION_VALID(start_skevt_time) ) {
                            stat=RbSendXconnMessage(XCONNECTION_INVALID,progId,E_PSC_NOTIFY_INTERNAL_RB_PROP_START_OFFSET_CHANGED);
                        }
                    }

                    if (handle_stat==X_OK)
                        handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
                    if (stat==X_OK)
                        stat=handle_stat;
                }

                break;
            /* update RB_BOOKING_STATUS */
            case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:
            case E_XCATALOG_PROP_SAVE_FROM_RB:
            case E_XCATALOG_PROP_REVIEW_BUFFER:
                XDEBUG_LOW_REPORT_0(0u,"Got Notify for RbUpdateEventBookingStatus");
                progId = (eventData->catalog_data).prog_id;
                handle_stat = XCATALOG_FindById (hCatalog, &hProgram, progId);
                if (handle_stat == XSTATUS_OK) {
                    XDEBUG_LOW_REPORT_0(0u,"Calling RbUpdateEventBookingStatus");
                    RbUpdateEventBookingStatus(hCatalog, hProgram);
                }
                break;
            default:
                /* Nothing to do */
                break;
        }
    }

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(hCatalog);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

PRVFUNC XSTATUS RbHandleWarn(_in_ E_PSC_EVENT input_event,_in_ PSC_EVENT_DATA *eventData)
{
    XSTATUS             stat=X_OK;
    XCONNECTION         xconn=XCONNECTION_INVALID;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    XRECORD_REASON      reason;
    E_PSC_EVENT         event = E_PSC_EVENT_NULL;

    XDEBUG_DEFINE_FUNC("RbHandleWarn")

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();
    XDEBUG_LOW_REPORT_2 (0u, "event(%d) received stat:%d", event, stat);

    if (stat==X_OK )
    {
        xconn=(eventData->record_failure_data).xcon;
        reason = (eventData->record_failure_data).reason;

            stat=RB_FindByXconn(xconn,&rbHandle);

        if (stat==RB_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
            stat=X_OK;
        }
        XDEBUG_LOW_REPORT_2 (0u, "stat:%d rbHandle:%d", stat, rbHandle );

        switch (input_event){
            case E_PSC_EVENT_RECORD_START_WARNING :
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
                event = E_PSC_EVENT_RB_START_WARNING;
#endif
                break;
            case E_PSC_EVENT_RECORD_PLAY_WARNING :
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
                event = E_PSC_EVENT_RB_PLAY_WARNING;
#endif
                break;
            default :
                stat = XSTATUS_ERROR;
                break;
        }

        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
        {
            memset(eventData ,0x00, sizeof(PSC_EVENT_DATA));
            eventData->rb_data.rb_handle = rbHandle;
            eventData->rb_data.reason = reason;
            ReviewBuffer[UPPER_16(rbHandle)].record_reason=reason;
            stat = PVR_Notify(event,eventData);
        }
    }

    XDEBUG_LOW_REPORT_3(0u," stat %d Event: %d reason %d", stat, event, reason);
    return stat;
}

PRVFUNC XSTATUS RbHandleSplit(_in_ PSC_EVENT_DATA *eventData)
{

    XSTATUS             stat=X_OK;
    XPROGRAM_ID         prog_id;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;

    XDEBUG_DEFINE_FUNC("RbHandleSplit")

    /*if fatal error occur, don't get into any public function*/
    stat=PSC_GetFatalError ();

    if(stat == X_OK)
    {

        prog_id=(eventData->record_state_data).prog_id;

        stat=RbFindByProgId(prog_id,&rbHandle);

        if (stat==RB_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
            stat=X_OK;
        }
        if(stat==X_OK && rbHandle != RB_HANDLE_ILLEGAL )
        {
           stat = RB_ReEvaluateTrimmingByRB(rbHandle,XTRUE);
            if(stat!=XSTATUS_OK)
            {
                XDEBUG_LOW_REPORT_2 (0u, "rb_handle:%d RB_ReEvaluateTrimmingByRB failed with status %d", rbHandle, stat );
            }
            stat = RB_DeleteReviewBufferFilesEx(rbHandle);
            if(stat!=XSTATUS_OK)
            {
                XDEBUG_LOW_REPORT_2 (0u, "rb_handle:%d RB_DeleteReviewBufferFilesEx failed with status %d", rbHandle, stat );
            }
        }
    }

    return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS RB_CleanReviewBufferFilesAndItems(  _in_ XCATHANDLE         cat_handle) /*ENABLE_RB_SHARING*/
{
    XDEBUG_DEFINE_FUNC("RB_CleanReviewBufferFilesAndItems")

    XSTATUS     stat=X_OK;
    XSTATUS     rb_lock_stat = X_ERROR;

    UNUSED_ARG(cat_handle)

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK) {
        stat=RbRebootCleanFiles();
    }

    /* Delete files */
    if (stat==X_OK) {
        stat=RB_DeleteReviewBufferFilesEx(RB_HANDLE_ILLEGAL);
    }
    /* Remove all items */
    if (stat==X_OK)
        stat=RbDeleteReviewBufferItems(RB_HANDLE_ILLEGAL);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRebootCleanFiles(void){           /* ENABLE_RB_SHARING */
/*!<
  \Description: Handle clean RB items from Catalog.
  \Parameters:
      \- XCATHANDLE : cat_handle
      \- XPROGRAM_ID : prog_id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbRebootCleanFiles")

    XSTATUS     stat=X_OK;
    XULONG      size = 0;       /*num of items in catalog*/
    int         i = 0;          /*pvr_index in catalog*/
    XPROGHANDLE prog_handle;    /*program handel*/
    XCATHANDLE  cat_handle;
    XPROGRAM_ID prog_id;        /*prog_id of program*/
    XBOOL       is_reviewBuffer = XFALSE;       /*is program marked as Review Buffer*/
    XSTATUS     handle_stat = X_ERROR;          /*program handle status*/
    XSTATUS     cat_lock_stat = X_ERROR;        /*catalog lock*/
    XUCHAR      file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR      last_file_name[XFILE_NAME_MAX_LEN]="";
  XUCHAR                full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";

    if (stat==X_OK){
        stat = RB_GetRBCatalog(RB_HANDLE_ILLEGAL, &cat_handle);
    }

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*get num items*/
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle, & size);

    /*pass on all programs and do cleanup for each program. */
    if (stat == X_OK) {
        for (i = 0;i < size;i++) {
            /*get program handle*/
            if (stat == X_OK) {
                handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
                stat = handle_stat;
            }
            if (stat == X_OK)
                stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);

            if (stat == X_OK)
                stat = CATALOG_IsReviewBufferItem (cat_handle, prog_handle, &is_reviewBuffer);  //RB_SAVE

            if (stat==X_OK && is_reviewBuffer==XTRUE){
                stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
                if (strncmp((char *)file_name,(char *)last_file_name,PSC_MAX_FILE_NAME) && (stat==X_OK)){
          stat=XPVR_GetFileNameProperty(cat_handle,prog_handle,full_file_name);
          if (stat == X_OK)
                      stat=PANEL_DeleteFile((XCHAR *)full_file_name);
                    XDEBUG_LOW_REPORT_3(0u,"Delete File prog_handle=%d, file=%s lastfile=%s \n",prog_handle,file_name,last_file_name);
                    stat=X_OK;  /* Ignore Deletion Error */

                    strncpy((char *)last_file_name,(char *)file_name,PSC_MAX_FILE_NAME);
                }
            }

            /*free program handle*/
            if (handle_stat == X_OK){
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            }
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        } /*for*/
    } /*if lock*/

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCleanCatalog( _in_ RB_HANDLE          rbHandle,       /*ENABLE_RB_SHARING*/
                                _in_ XPROGRAM_ID        prog_id){
/*!<
  \Description: Handle clean RB items from Catalog.
  \Parameters:
      \- XCATHANDLE : cat_handle
      \- XPROGRAM_ID : prog_id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbCleanCatalog")

    XSTATUS         stat=X_OK;
    XSTATUS         lock_stat=X_ERROR;
    XSTATUS         handle_stat=X_ERROR;
    XSTATUS         check_stat = X_OK;
    XPROGHANDLE     prog_handle;
    XPROGRAM_ID     item_prog_id=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     tmpProgId=XPROGRAM_ID_ILLEGAL;
    /*CQ643574*/
    XBOOL           isRbFailed = XFALSE;
    XULONG          i=0,j=0;
    XULONG          size=0;
    XBOOL           is_saveRB=XFALSE;
    XBOOL           IsToKeepTheEvent=XFALSE;
    PPLAY_HANDLE     playHandle=PPLAY_HANDLE_ILLEGAL;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    RB_HANDLE       itemRbHandle=RB_HANDLE_ILLEGAL;
    XPVR_RB_HANDLE  rbPvrHandle = XPVR_RB_HANDLE_ILLEGAL;
    XCATHANDLE      cat_handle;

    XDEBUG_LOW_REPORT_0(0u,"Starting\n");

    if (stat==X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }

    if (stat==X_OK)  {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    if (stat==X_OK) {
        stat=XCATALOG_GetNumItems(cat_handle,&size);
    }

    j = 0; /*real counter since delete decrease size*/


    for ( i=0;i<size;i++) {
        if (stat==X_OK) {
            handle_stat=XCATALOG_GetItem(cat_handle,&prog_handle,j);
            stat=handle_stat;
        }

        playHandle    =PPLAY_HANDLE_ILLEGAL;
        recHandle     =RECORD_HANDLE_ILLEGAL;
        IsToKeepTheEvent = XFALSE;

        if (stat==X_OK)
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, &isRbFailed);
        if (stat==X_OK)
            stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&item_prog_id);
        if (stat==X_OK)
            stat=CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,prog_handle,&is_saveRB);

        XDEBUG_LOW_REPORT_2(0u," item_prog_id %d isSFRB %d ",item_prog_id,is_saveRB);

        /* Don't delete the event to set to failed, should be set to failed */
        if ((isRbFailed == XTRUE) || (is_saveRB == XTRUE))
            IsToKeepTheEvent = XTRUE;

        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
            stat = RbGetPvrHandle(cat_handle, prog_handle, &rbPvrHandle);
            if (stat==X_OK){
                stat = RB_GetHandleByPvrRbHandle(rbPvrHandle, &itemRbHandle);
                stat = X_OK; /* ignore error - use itemRbHandle=RB_HANDLE_ILLEGAL */
            }

            if (rbHandle!=itemRbHandle) {
                j++;

                if (handle_stat==X_OK) {
                    handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
                }
                if (stat==X_OK) {
                    stat=handle_stat;
                }

                continue;
            }
        }

        XDEBUG_LOW_REPORT_1(0u,"Event: %d, cleaning... \n", item_prog_id);

        /* If event is SFRB or LSP set it to FAILED */
        /* else delete it */
        if ( (stat==X_OK) && (CATALOG_IsReviewBuffer(cat_handle,prog_handle) && item_prog_id != prog_id && (IsToKeepTheEvent == XFALSE)) ){
            stat=PPlay_FindByProgram(item_prog_id,PPLAY_HANDLE_ILLEGAL,&playHandle);   //In case there is split and item is in the playing review buffer
            if (stat==PPLAY_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");stat=X_OK;}
            stat=Record_FindByProgram(item_prog_id,&recHandle);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
            if (playHandle==PPLAY_HANDLE_ILLEGAL && recHandle==RECORD_HANDLE_ILLEGAL){
                XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n",prog_handle);
                stat=CATALOG_CommitDeleteItemInternal(cat_handle,prog_handle,
                        E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
            }
            /*might be that we need to wait to stop play or record*/
            if (stat == X_OK) {
                check_stat = XCATALOG_GetProgramId(
                    cat_handle, prog_handle, &tmpProgId);
                if (check_stat != X_OK){/*Event has been removed from catalog*/
                    j--; /*counter get down in one*/
                }
                else if (check_stat == X_OK) {
                    handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
                }
            }
        } else if ( (stat==X_OK) && (CATALOG_IsReviewBuffer(cat_handle,prog_handle) && item_prog_id != prog_id) ){
           stat=PPlay_FindByProgram(item_prog_id,PPLAY_HANDLE_ILLEGAL,&playHandle);   //In case there is split and item is in the playing review buffer
            if (stat==PPLAY_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");stat=X_OK;}
            stat=Record_FindByProgram(item_prog_id,&recHandle);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
            if (playHandle==PPLAY_HANDLE_ILLEGAL && recHandle==RECORD_HANDLE_ILLEGAL){

                if (stat==X_OK)
                    stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_SHOW_ITEM,(XULONG) XTRUE, XTRUE);

                if (stat==X_OK)
                    stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,(XULONG) 0,XTRUE);

                if (stat==X_OK)
                    stat = CATALOG_SetFailedEvent(cat_handle,prog_handle,E_XREC_ERR_FILE_CHOP, E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK);

                if (stat == X_OK)
                    stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME,   (XUCHAR *)"", XTRUE);

                if (stat==X_OK)
                    stat = CATALOG_SetIsReviewBuffer(cat_handle,prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);

                XDEBUG_LOW_REPORT_3(0u,"Set to Failed progId=%d, prog_handle=%d, stat = %d \n",item_prog_id, prog_handle, stat);
            }
        }

        /*increase counter*/
        j++;

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }
        if (stat==X_OK) {
            stat=XCATALOG_GetNumItems(cat_handle,&size);
        }
    }

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    return RB_STAT(stat);
}

PKGFUNC void RB_GetDefaultRBConfigValues(_out_ XPVR_RB_CONFIG *pRb_config)      /*ENABLE_RB_SHARING*/
{
    XSETUP_GetReviewBufferDuration(&pRb_config->buffer_size);
    pRb_config->split_duration= RB_TIME_BEFORE_SPLIT;
    pRb_config->timer_cut_duration= DEFAULT_RB_TIMER;
    pRb_config->ClientProfile = XPVR_RB_CLIENT_PROFILE_NATIVE;
    pRb_config->rb_access_mode = XPVR_RB_ACCESS_MODE_RECORD;
}



/*===========================================================================*/
PUBFUNC XSTATUS RB_Start(   _in_ XLOCATOR       *pSrc,                  /* ENABLE_RB_SHARING */
                            _in_ XLOCATOR       *pDest,
                            _in_ PBAG_HANDLE        hRbPbag,
                            _in_out_ RB_HANDLE     *pRb_Handle)
{
    XDEBUG_DEFINE_FUNC("RB_Start")

    XSTATUS         stat=X_OK;                                  //function status
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;                      //catalog lock
    XSTATUS         handle_stat=X_ERROR;
    XCATHANDLE      cat_handle=XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle;                                //program handle
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   regRecHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   preRecHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   secRbRecHandle=RECORD_HANDLE_ILLEGAL;
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    RECORD_STATE    recState=E_RECORD_STATE_UNDEF;
    XUCHAR          file_name [XFILE_NAME_MAX_LEN];
    XUCHAR          save_file_name [XFILE_FULL_PATH_NAME_MAX_LEN];
    XBOOL           newRbItem=XFALSE; /*if it is a new catalog entry*/
    XBOOL           bIsReviewBufferDefaultFile=XFALSE;
    XBOOL           isRecording=XFALSE;
    XBOOL           isCurrPartRec=XFALSE;
    XBOOL           isInSplit=XFALSE;
    XBOOL           isPVREnabled = XTRUE;
    XPVR_ENABLED_INFO enabledInfo;      /* which PVR activity is enabled/disabled */
    XDURATION       file_duration = XDURATION_NULL;
    XULONG          rec_file_size=0;
    XLOCATOR_EVENT  eventRef;
    XPVR_STREAM_STATUS streamStatus=E_XPVR_STREAM_STATUS_IDLE;
    XPVR_RB_HANDLE  rbPvrHandle = XPVR_RB_HANDLE_ILLEGAL;
    XLOCATOR        destLocator;
    RB_HANDLE       stopRbHandle=RB_HANDLE_ILLEGAL;
    XDURATION       rbSize;
    PSC_RCM_JOB_HANDLE psc_rcm_job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;
    XBOOL           is_wait;
    XBOOL           is_disk_available;
    XBOOL           is_record_allowed = XTRUE;
    XBOOL           is_time = XTRUE;
    XCONNID         conn_id = E_XCONNID_UNDEF;
    PSC_EVENT_DATA  event_data;
    XPVR_RB_CLIENT_PROFILE ClientProfile = XPVR_RB_CLIENT_PROFILE_INVALID;
    XPVR_RB_ACCESS_MODE rb_access_mode = XPVR_RB_ACCESS_MODE_INVALID;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XUCHAR                          rbDiskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN]="";
    XDATA                           device_data;
#else
    XUCHAR                          rbDiskLabel[XTV_DISK_LABEL_LENGTH] = "";
#endif
    XQUOTA_PART_HANDLE              part_handle = XQUOTA_PART_ILLEGAL;
    XDEVMAN_LOGICAL_DEVICE_INFO     logical_device_info;
    XDEVMAN_LOGICAL_DEVICE_HANDLE   logical_device_handle;
    XBOOL                           specificPartRequired = XFALSE;
    XBOOL                           IsRBAlreadyExists = XFALSE;
    XBOOL                           record_restart = XFALSE;
    XTIME                           current_time;

    /* For debugging: */
    XUCHAR          src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XUCHAR          dest_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];

    PSC_EVENT_DATA      EventData;
    XBOOL   is_exist=XTRUE;

    TYPE2STR_Xlocator( pSrc, src_xloc_str );
    TYPE2STR_Xlocator( pDest, dest_xloc_str );

    XDEBUG_LOW_REPORT_1 (0u, "(RBLC_1001) RB start requested for src %s", src_xloc_str );

    /*Step 1 : Check iftime is available or not. If not available return failure */
    if (stat == X_OK)
    {
        stat = XUTIL_IsTimeAvailable (&is_time);
    }

    if ((stat == X_OK) && (is_time == XFALSE))
    {
        XDEBUG_ERROR_2(0u,"Time is not yet available! is_time=%d, stat=%d \n",is_time,stat);
        stat = XSTATUS_TIME_NOT_AVAILABLE;
    }

    /* Step 2: Check if xutil allowed recording. If not allowed return failure */
    if (stat == X_OK)
    {
        stat = XUTIL_IsRecordingAvailable (&is_record_allowed);
    }
    XDEBUG_LOW_REPORT_2 (0u, "stat:%d is_record_allowed:%d", stat, is_record_allowed );

    if ((stat == X_OK) && (is_record_allowed == XFALSE))
    {
        XDEBUG_ERROR_2(0u,"SVL is not yet available! is_record_allowed=%d, stat=%d \n",is_record_allowed,stat);
        stat = X_ERROR;
    }

    /* Step 3: check if pvr is disabled by user. If so return failure */
    if (stat == X_OK)
        stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);

    if (stat == X_OK && isPVREnabled == XFALSE &&
        (enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
         enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY) )
    {
        stat = XSTATUS_PVR_NOT_ENABLED;
        XDEBUG_WARNING_2(0u,"PVR IS NOT ENABLED! prog_id=%d, stat=%d \n",prog_id,stat);
    }

    if( X_OK != stat )
    {
        return stat;
    }

    /*
     * Step 4:
     * Check if there is an RB is already existing in the given destination
     * if it exists, check if it is in stopping process. If it is, wait till
     * stop completed
    */

    if(stat ==  X_OK)
    {
        /* Check if the RB is started as a part of split */
        if(RbIsLegalHandle(*pRb_Handle))
        {
            stat=RbGetIsInSplit(*pRb_Handle,&isInSplit);
            XDEBUG_LOW_REPORT_3(0u, "RbGetIsInSplit returned stat:%d for rb_handle[%d]. isInSplit[%d]",
                stat,
                *pRb_Handle,
                isInSplit);

            if((stat == X_OK) && (isInSplit == XTRUE))
            {
                stopRbHandle = *pRb_Handle;
                XDEBUG_LOW_REPORT_1(0u,"!! RB is started as a part of split. stopRbHandle = %d \n", stopRbHandle);

                rb_access_mode = XPVR_RB_ACCESS_MODE_RECORD;
            }
        }
        else
        {
            Rb_Pbag_GetClientProfile( hRbPbag, &ClientProfile);

            Rb_Pbag_GetRBAccessMode( hRbPbag, &rb_access_mode);

            XDEBUG_LOW_REPORT_3(0u, "stat:%d, client profile[%d], accessmode[%d]",
                stat,
                ClientProfile,
                rb_access_mode);

            /* we do not need existing RB handle in case of Background & transcode clients */
            if ((stat==X_OK)
                && (ClientProfile != XPVR_RB_CLIENT_PROFILE_BACKGROUND)
                && (ClientProfile != XPVR_RB_CLIENT_PROFILE_TRANSCODE))
            {
                /* TO DO: RB_FindByDestinationEx() has to be reworked if client_profile of local playback is changed to XPVR_RB_CLIENT_PROFILE_NATIVE */
                stat = RB_FindByDestinationEx(pDest,ClientProfile,&stopRbHandle);

                if (stat==RB_ERR_NOT_FOUND)
                {
                    XDEBUG_LOW_REPORT_0(0u,"!! There is no rb running on given destination\n");
                    stat=X_OK;
                }
            }
        }
        XDEBUG_LOW_REPORT_2(0u,"stat:%d stopRbHandle:%x\n",stat,stopRbHandle);
    }

    if (stat==X_OK && stopRbHandle!=RB_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1 (
                0u,
                "RB already exists on given destination (handle:%d), Checking if it is in stopping process. If so wait util stopped",
                stopRbHandle );

        stat = RB_WaitStop(stopRbHandle);
    }

    /* lock the record module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /* Step 5: If RB exists already on the same destination, just reuse it. Otherwise create new rb handle */
    if (stat==X_OK && stopRbHandle!=RB_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "(RBLC_1001)RB already exists[%d] so assigning same rb handle", stopRbHandle );

        *pRb_Handle = stopRbHandle;
        rbPvrHandle = ReviewBuffer[UPPER_16(*pRb_Handle)].rec_pvr_rb_handle;
    }
    else if (stat==X_OK)
    {
        stat = RbGetNewHandle(pSrc, ClientProfile, rb_access_mode, pRb_Handle, &IsRBAlreadyExists);

        if(stat == RB_ERR_CANT_SHARE)
        {
            if (rb_lock_stat == X_OK)
            {
                rb_lock_stat = RbUnlock ();
            }
            return RB_STAT(stat);
        }

        /*if some client wants only playback, access mode is set to playback*/
        if((rb_access_mode != XPVR_RB_ACCESS_MODE_PLAYBACK)
            && (IsRBAlreadyExists == XTRUE)
            && ((ReviewBuffer[UPPER_16(*pRb_Handle)].recordXconn == XCONNECTION_INVALID)))
        {
            record_restart = XTRUE;
        }

        /*TODO: RB should exist for transcode profile; return error otherwise;
        split this function into 2 parts: when RB exists and when RB doesnot exist*/

        /* Note: Need to add code to handle the following scenario  */
        /* User 1 started and stopped rb, there is no RB after that */
        /* User 2 moved to same service after some time             */

        if (stat == X_OK)
            stat = XPVR_GetNewPvrRbHandle(&rbPvrHandle);

        if((IsRBAlreadyExists==XFALSE) || (record_restart == XTRUE))
        {
            stat = RbSetRecordingPvrRbHandle(*pRb_Handle,rbPvrHandle);
            XDEBUG_LOW_REPORT_1 (0u, "Fresh RB, setting rec rb handle to %d", rbPvrHandle );
        }

        if(stat==X_OK)
        {
            RbSetSrcDestinationPvrRbHandle (*pRb_Handle, pSrc, pDest, rbPvrHandle, ClientProfile, rb_access_mode);
        }

        if(IsRBAlreadyExists)
        {
            if(record_restart == XTRUE)
            {
                XDEBUG_LOW_REPORT_3( 0u,
                    "Rb exists already on given destination But record restart is required [internal rb hande:%d, pvr_rb_handle:%d] stat:%d",
                    *pRb_Handle,
                    rbPvrHandle,
                    stat);
            }
            else
            {
            XDEBUG_LOW_REPORT_3( 0u,
                    "Rb exists already on given destination, Sharing RB [internal rb hande:%d, pvr_rb_handle:%d] stat:%d",
                    *pRb_Handle,
                    rbPvrHandle,
                    stat);
    }
        }
        else
        {
            XDEBUG_LOW_REPORT_3( 0u,
                    "There is no RB running already on given destination, Creating new RB [internal rb hande:%d, pvr_rb_handle:%d] stat:%d",
                    *pRb_Handle,
                    rbPvrHandle,
                    stat);
    }
    }



    /* Step 6: Load other parameter from param bag */
    if (stat==X_OK)
    {
        //ReviewBuffer[UPPER_16(*pRb_Handle)].rb_playback_instance[LOWER_16(*pRb_Handle)].ClientProfile = ClientProfile;
        if(IsRBAlreadyExists==XFALSE)
        {
            Rb_Pbag_GetBufferSize(
                                hRbPbag,
                                &(ReviewBuffer[UPPER_16(*pRb_Handle)].rbSize));
            Rb_Pbag_GetSplitDuration(
                                hRbPbag,
                                &(ReviewBuffer[UPPER_16(*pRb_Handle)].splitTime));

            Rb_Pbag_GetTimerCutDuration(
                                hRbPbag,
                                &(ReviewBuffer[UPPER_16(*pRb_Handle)].timerOffset));
        }
        XDEBUG_LOW_REPORT_4(0u,"Pbag_handle=%d contains rbSize=%ld splitTime=%ld timerOffset=%ld\n",
                            hRbPbag,
                            ReviewBuffer[UPPER_16(*pRb_Handle)].rbSize,
                            ReviewBuffer[UPPER_16(*pRb_Handle)].splitTime,
                            ReviewBuffer[UPPER_16(*pRb_Handle)].timerOffset);

    }


    /*
     * If there is no RB recording existing already for the current event requested
     * start to add a new entry in to catalog and initialize recording part of RB structure
     */
    if (stat==X_OK)
    {
            stat=RbGetCatalogHandle (*pRb_Handle, &cat_handle);
    }


     /*lock catalog*/
    if (stat==X_OK)
    {
            cat_lock_stat=XCATALOG_Lock (cat_handle);
            stat=cat_lock_stat;
    }

    if (stat==X_OK)
    {
        stat=RbMakeEventLocator(pSrc, &eventRef);
    }
    if((IsRBAlreadyExists==XFALSE)|| (record_restart == XTRUE))
    {

        /* Step 7: Create new entry in to the catalog and update other properties */
        if (stat == X_OK)
        {
            handle_stat=RbGetStartCatalogEntry(*pRb_Handle,cat_handle,&prog_handle,&eventRef,&newRbItem);
            if ((handle_stat!=X_OK)&&(stat==X_OK))
                stat=handle_stat;
        }
        XDEBUG_LOW_REPORT_3 (
                        0u,
                        "prog_handle:%d newRbItem:%d stat:%d",
                        prog_handle,
                        newRbItem,
                        stat );

        /* when new event is added start process is called automatically */
        if (stat == X_OK && newRbItem == XFALSE)
        {
            stat = XCATALOG_StartProcess(cat_handle, prog_handle);
        }


        /* Set entry as RB item */
        if (stat == X_OK)
        {
            stat = CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, rbPvrHandle, XTRUE);
        }
        XDEBUG_LOW_REPORT_2 ( 0u, "Program %d is updated as REVIEW BUFFER ITEM stat=%d", prog_handle, stat );
        if (stat==X_OK)
        {
            stat=XCATALOG_GetProgramId (cat_handle,prog_handle,&prog_id);
        }


        XDEBUG_LOW_REPORT_3(0u,"Start on prog_id=%d, prog_handle=%d, stat=%d \n",prog_id,prog_handle,stat);

        if (stat==X_OK && isInSplit==XTRUE)
        {
            /* Clear start record properties on the split entry */
            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET,(XULONG) XDURATION_MAX, XTRUE); /*Duration from start recording to start EIT of the event*/
            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET,(XULONG) XDURATION_MAX, XTRUE);   /*Duration from start recording to start SKEVT of the event*/

            XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_SCHEDULED_START_OFFSET prog_handle: %d offset: %d (0x%08x) stat: %d\n",
                prog_handle, (XULONG)XDURATION_MAX, (XULONG)XDURATION_MAX, stat);

            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET,(XULONG) XDURATION_MAX, XTRUE);   /*Duration from start GT of the event*/

            XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_RECORD_START_GT_OFFSET prog_handle: %d offset: %d (0x%08x) stat: %d\n",
                prog_handle, (XULONG)XDURATION_MAX, (XULONG)XDURATION_MAX, stat);

            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_REX_OFFSET,(XULONG) XDURATION_MAX, XTRUE);  /*Duration from start REX of the event*/

            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION,(XULONG) XDURATION_MAX, XTRUE); /*start offset of the program within the file*/
        }
        else
        {
            if (stat==X_OK)
            {
                stat = XSETUP_GetReviewBufferDuration(&rbSize);
                XDEBUG_LOW_REPORT_2(0u,"XSETUP_GetReviewBufferDuration returned stat=%d, rbSize=%ld\n",
                stat, rbSize);

            }
            /* This Review Buffer Duration is set here and kept */
            if (stat==X_OK)
                stat = RbSetRbSize(*pRb_Handle, rbSize);
                XDEBUG_LOW_REPORT_2 (0u, "Updated review buffer size:%d stat:%d", rbSize, stat );
            }


        /* Looking for a currently recording event */
        if (stat==X_OK)
            stat=Record_FindByProgram(prog_id,&preRecHandle);

        XDEBUG_LOW_REPORT_3 (
            0u,
            "checking if any recording is already in progress for the program:%d stat:%d rec_handle:%d",
            prog_id,
            stat,
            preRecHandle );

        if (stat==RECORD_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"There is no recording found for the new rb event \n");
            stat=X_OK;
        }


        /* Step 8 : Check if recording is already going in for the event. It it is going, set sfrb flag */
        if (stat==X_OK && preRecHandle!=RECORD_HANDLE_ILLEGAL)
        {

            XDEBUG_LOW_REPORT_0 ( 0u, "Recording already exists" );
            isRecording=XTRUE;

            stat=Record_GetState(preRecHandle,&recState);


            XDEBUG_LOW_REPORT_2 (0u, "stat:%d rec_state:%d", stat, recState );

            if (stat==X_OK && (recState==E_RECORD_STATE_UNDEF || recState==E_RECORD_STATE_STOPPED))
            {
                isRecording=XFALSE;
            }
            else if (stat==X_OK && recState==E_RECORD_STATE_STOPPING)
            {
                stat = XCATALOG_FinishProcess (cat_handle,prog_handle,XFALSE);
                if (stat == X_OK)
                {
                    stat=RB_ERR_CANT_RECORD;
                }
                XDEBUG_LOW_REPORT_2(0u,"RB can not start due to recording in stopping process prog_id=%d, stat=%d \n",prog_id,stat);
            }

            if (stat == X_OK && isRecording==XTRUE)
            {
                /* Is it possible for a new catalog entry, recording exists already*/
                if (newRbItem == XTRUE)
                {
                    stat = RB_SetSaveItemFromRBInternal (cat_handle, prog_handle, XTRUE) ;
                }
                else
                {
                    stat = RB_SetBookedToSaveFromRB (cat_handle, prog_handle);
                    /* in this case we need to start the RB on the same part as the recording that already started */
                }
                /*if there is a recording on the same prog_id it means that a specific part id should be given to RCM*/
                if (stat == X_OK)
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
                    stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,rbDiskLabel);
#else
                    stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_DISK_LABEL,rbDiskLabel);
#endif

                XDEBUG_HIGH_REPORT_2(0u,"disk label = %s, stat = %d\n", rbDiskLabel, stat);
                specificPartRequired = XTRUE;

            }
        }
#if 0
        else if (stat == X_OK && EVENT_InToRecordState(cat_handle,prog_handle)==XTRUE && newRbItem==XFALSE)
        {
            stat = RB_SetBookedToSaveFromRB (cat_handle, prog_handle) ;     /* case of event is current by EIT and future by SKEVT */
            XDEBUG_LOW_REPORT_2(0u,"SRB future SKEVT event prog_handle=%d, stat=%d \n",prog_handle,stat);   /* we should sign it as SRB */
        }
#endif

        /*
         * Step 9 : Check if the event is already recorded partially and stopped explictly by user
         * if so store the durataion of the file as the last save point offset of the event
        */
        /* Case of PartRec event which are saved from RB -  should set off the SFRB */
        if (stat == X_OK \
            && (isRecording==XFALSE \
            && EVENT_InToRecordState(cat_handle,prog_handle)==XFALSE) \
            && newRbItem==XFALSE \
            && isInSplit==XFALSE)
        {
            stat = RB_SetSaveItemFromRBInternal (cat_handle, prog_handle, XFALSE) ;


            if (stat==X_OK)
                stat=XPVR_GetFileNameProperty(cat_handle,prog_handle,save_file_name);

            if (stat == X_OK)
            {
                stat = PANEL_GetFileDuration(save_file_name, &file_duration);
            }
            if (stat==X_OK)
            {
                stat = CATALOG_SetPropNumberInternal (\
                    cat_handle, \
                    prog_handle, \
                    E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,\
                    (XULONG) file_duration,XTRUE);
            }
            else if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST)
            {
                /* if event is failed there may not be a file */
                stat = X_OK;
            }

            /* if the RB starts on an existing event FAILED it should when stopping set it to FAILED if it was not resumed */
            /* if the RB starts on an existing event PARTREC, if this event is deleted for some reasons, should set it as FAILED */
            /*CQ643574*/
            //stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, XTRUE);

            XDEBUG_LOW_REPORT_1(0u,"Setting to set to FAILED should be needed at the stopping process event: %d\n", prog_id);
            /* in this case we need to start the RB on the same part sonce it is a resume of a part rec */
            if (stat == X_OK)
        #ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
                stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,rbDiskLabel);
        #else
                 stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_DISK_LABEL,rbDiskLabel);
        #endif
            XDEBUG_HIGH_REPORT_2(0u,"disk label = %s, stat = %d\n", rbDiskLabel, stat);
            specificPartRequired = XTRUE;
            isCurrPartRec=XTRUE;
        }

        switch (stat)
        {
            /*change in CQ622902, avoiding crash on failure*/
            case RB_ERR_CANT_RECORD:
            case X_OK:
            break;
            default:
             XDEBUG_LOW_REPORT_1(0u,"stat != X_OK, stat= %d\n", stat);
            break;
        }

        /* Looking for recording events which are in same service (Body or GT) */
        if (stat==X_OK)
            stat=RbRecord_FindByService(*pRb_Handle,eventRef,RECORD_HANDLE_ILLEGAL,&regRecHandle,rbDiskLabel);

        /*
         * if there is some recording going on on the service where RB has to be started
         * and if it is in SGT state, it means from scheduler information it started the recording even earlier
         * as per SGT start time
         */

        if (stat==X_OK && regRecHandle!=RECORD_HANDLE_ILLEGAL)
        {
        /* Need to give specific part id to RCM when there is a recording event on the same serivce */
            specificPartRequired = XTRUE;

            stat=Record_GetState(regRecHandle,&recState);

#ifdef RECORD_EXTENSIONS
            if (isCurrPartRec==XTRUE && (recState==E_RECORD_STATE_PRE_TUNE || recState==E_RECORD_STATE_SGT || recState==E_RECORD_STATE_SREX))
#else
            if (isCurrPartRec==XTRUE && (recState==E_RECORD_STATE_PRE_TUNE || recState==E_RECORD_STATE_SGT) )
#endif
            {
                /* who to deal with REX */
                /* case we need to stop recording in oredr to start part rec */
                XDEBUG_LOW_REPORT_1(0u,"stopping SGT event stat=%d \n",stat);
                stat=Record_Stop(regRecHandle,XTRUE);        /* Taking care of Edge Case which start RB  when current event is part rec and there is future event in SGT (recording) */
                XDEBUG_LOW_REPORT_2(0u,"3.5 %d 0x%x", stat, regRecHandle);
                regRecHandle = RECORD_HANDLE_ILLEGAL;
            }
            else if (stat == X_OK)
            {
                stat=Record_GetXcon(regRecHandle,&recRbXconn);  /* In case we have recording xcon */
                if (stat==X_OK)
                    stat=RbSetRecordXcon(*pRb_Handle,recRbXconn);
            }
            stat=RbDeleteFiles(*pRb_Handle);
        }


        if (stat==X_OK && regRecHandle==RECORD_HANDLE_ILLEGAL && isRecording==XFALSE)
        {
            /* Need to start new recording - resume new RB / part rec / split */
            stat=RbSetFileName(*pRb_Handle,cat_handle,prog_handle,newRbItem,file_name);
            XDEBUG_LOW_REPORT_2 ( 0u , "setting new file name:%s stat:%d", file_name, stat );

        }

        /*
         * When RB is started by STB, live must exists already, when playback is stated the following param is set explictly
         * When RB is started by CD, streaming is associated with that, so setting the file name here is mandatory
         */
        if(stat==X_OK &&
                (
                    XPVR_RB_CLIENT_PROFILE_CD==ClientProfile || \
                    XPVR_RB_CLIENT_PROFILE_BACKGROUND==ClientProfile ))
        {
            stat = RbSetViewingFileName (*pRb_Handle, file_name );
        }

        switch (stat)
        {
            /*change in CQ622902, avoiding crash on failure*/
            case RB_ERR_CANT_RECORD:
            case X_OK:
            break;
            default:
                XDEBUG_LOW_REPORT_1(0u,"stat != X_OK, stat= %d\n", stat);
            break;
        }


        if (specificPartRequired == XTRUE)
        {
            if (stat == X_OK)
                stat = RbSetDiskLabel(*pRb_Handle, rbDiskLabel);
            if (stat == X_OK)
                stat = XPVR_GetPartHandleFromDiskLabel(rbDiskLabel, XQUOTA_FOR_REVIEW_BUFFER ,&part_handle);

            XDEBUG_LOW_REPORT_2(0u,"Specific part handle needed: disk label = %s, part_handle = %ld\n", rbDiskLabel, part_handle);
        }

        if (stat==X_OK && newRbItem==XTRUE)
        {
            stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_SHOW_ITEM,(XULONG) XFALSE, XTRUE);
        }


        if (stat==X_OK)
            stat=XCATALOG_FinishProcess (cat_handle,prog_handle,XTRUE);


        /* Step 10: Update the current program as the RB program */


        if (stat==X_OK)
            stat=RB_SetProgram(*pRb_Handle, prog_id);

        if (stat==X_OK)
            stat=RbSetIsToSendStartMsg(*pRb_Handle, XTRUE);    /* message should be send in the start record handling */

        XDEBUG_LOW_REPORT_2 ( 0u, "updating RB program:%d and is to send message to TRUE stat:%d", prog_id, stat);


        /* Step 11: Create RCM job if the RB start is not for split */
        if (stat==X_OK && isInSplit==XTRUE)
        {
            stat = RB_GetPscRcmJob(*pRb_Handle, &psc_rcm_job_handle);

            if (stat == X_OK)
            {
                stat = PSC_RCM_AssignTuner (psc_rcm_job_handle, &conn_id, &is_wait);
            }


        }
        else if (stat==X_OK)
        {

            stat = PSC_RCM_CreateRBJob (rbPvrHandle, ClientProfile, &psc_rcm_job_handle);

            XDEBUG_LOW_REPORT_2 (0u, "RCM job handle:%d stat:%d", psc_rcm_job_handle, stat );

            if (stat == X_OK)
            {
                stat = RbSetPscRcmJob (*pRb_Handle, psc_rcm_job_handle);
            }

            if (stat == X_OK)
            {
                stat = PSC_RCM_AssignTuner (psc_rcm_job_handle, &conn_id, &is_wait);
            }


            XDEBUG_LOW_REPORT_3 (0u, "PSC_RCM_AssignTuner returns (conn_id:%d is_wait:%d) stat:%d", conn_id, is_wait, stat );

            if (stat == X_OK)
            {
                stat = PSC_RCM_AssignDisk (psc_rcm_job_handle, &is_disk_available, &part_handle);
            }

            XDEBUG_LOW_REPORT_3 (0u, "PSC_RCM_AssignDisk returns (is_disk_available:%d part_handle:%d) stat:%d", is_disk_available, part_handle, stat );

            if (stat == X_OK)
            {
                stat = XQUOTA_GetPartDeviceHandle(part_handle,&logical_device_handle);

#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
                if (stat == X_OK)
                  stat = XDEVMAN_GetDeviceInfo(logical_device_handle, &logical_device_info);
                if (stat == X_OK)
                  stat = RbSetDiskLabel(*pRb_Handle, (XUCHAR*)logical_device_info.deviceSpec.diskInfo.diskLabel);
                if (stat == X_OK)
                    stat = RbSetDriveLetter(*pRb_Handle,(XUCHAR*)logical_device_info.deviceSpec.diskInfo.driveLetter);
                XDEBUG_LOW_REPORT_3(0u,"After AssignDisk: disk label = %s, drive letter = %s part_handle = %ld\n",
                    logical_device_info.deviceSpec.diskInfo.diskLabel, logical_device_info.deviceSpec.diskInfo.driveLetter, part_handle);
#endif

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
                device_data.data = rbDiskLabel;
                device_data.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
                stat = XDEVMAN_GetLogicalDeviceProp(logical_device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&device_data);
                if(stat == X_OK)
                    stat = RbSetDiskLabel(*pRb_Handle, (XUCHAR*)rbDiskLabel);
                if(stat == X_OK)
                    stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID,
                                                      (XUCHAR*)rbDiskLabel, XTRUE);
                if (stat == X_OK)
                  stat = XDEVMAN_GetDeviceInfo(logical_device_handle, &logical_device_info);
                if (stat == X_OK)
                stat = RbSetDriveLetter(*pRb_Handle,(XUCHAR*)logical_device_info.deviceSpec.diskInfo.driveLetter);

                XDEBUG_LOW_REPORT_3(0u,"After AssignDisk: disk label = %s, drive letter = %s part_handle = %ld\n",
                        rbDiskLabel, logical_device_info.deviceSpec.diskInfo.driveLetter, part_handle);
#else
#if 0
                if (stat == X_OK)
                    stat = CATALOG_SetPropStringInternal (
                                        cat_handle,
                                        prog_handle,
                                        E_XCATALOG_PROP_DISK_LABEL,
                                        (XUCHAR *)logical_device_info.deviceSpec.diskInfo.diskLabel,
                                        XTRUE);
#endif
#endif
            }
        }

        if (stat==X_OK)
            stat = Record_Start(prog_id, &recHandle);   /* Record can fail with async err */

        XDEBUG_LOW_REPORT_2 (0u, "Record_Start returns stat:%d rec_handle:%d", stat, recHandle );

            /* handling RB_Start failure*/
        switch (stat)
        {
            case RECORD_ERR_XTV_NOT_ENTITLED:
            case RECORD_ERR_ALREADY_RECORDING:
            case W_CATALOG_WAIT_STOP_RECORD:
                PSC_RCM_ReleaseDisk(psc_rcm_job_handle);
            case PSC_RCM_ERR_NO_DISK:
                PSC_RCM_ReleaseTuner(psc_rcm_job_handle);
            case XSTATUS_TUNER_CONFLICT:
                PSC_RCM_DestroyJob(psc_rcm_job_handle);
            case RB_ERR_CANT_RECORD:
                /*in case the we are working as non debug we need to clear RB flag which set a few line before*/
                /* or if we just created this catalog entry, we should remove it. */
                if (newRbItem==XTRUE)
                {
                    CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
                        E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
                }
                else
                {
                    CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);
                }

                stat = RbClrRbJob(*pRb_Handle);
                if(stat == X_OK)
                {
                    RbClrRbHandle(*pRb_Handle);
                }

                if(stat==X_OK)
                {
                    stat = XTV_Notify(E_PSC_EVENT_RB_CLEANED_UP, &event_data);
                }

                XDEBUG_LOW_REPORT_1(0u,"Handle stat err %d", stat);
                break;

            default:/*change in CQ622902, handle ILLEGAL handles cases*/
                if (stat != X_OK)
                {

                    XDEBUG_LOW_REPORT_1(0u,"Handle stat err %d", stat);

                    /*in case the we are working as non debug we need to clear RB flag which set a few line before*/
                    /* or if we just created this catalog entry, we should remove it. */
                    if (newRbItem==XTRUE)
                    {
                        CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
                            E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
                    }
                    else
                    {
                        if (cat_handle != XCATHANDLE_ILLEGAL)
                        {
                            CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);
                        }
                    }
                    if (*pRb_Handle != RB_HANDLE_ILLEGAL)
                    {
                        stat = RbClrRbJob(*pRb_Handle);
                        if(stat == X_OK)
                        {
                            RbClrRbHandle(*pRb_Handle);
                        }

                        XTV_Notify(E_PSC_EVENT_RB_CLEANED_UP, &event_data);
                    }

                    /* Release the RCM job in case it's needed */
                    if (psc_rcm_job_handle != PSC_RCM_JOB_HANDLE_ILLEGAL)
                    {
                        PSC_RCM_ReleaseDisk(psc_rcm_job_handle);
                        PSC_RCM_ReleaseTuner(psc_rcm_job_handle);
                        PSC_RCM_DestroyJob(psc_rcm_job_handle);
                    }
                }
                break;
        }


        if (stat==X_OK)
            stat=Record_GetXcon(recHandle, &recRbXconn);


        if(stat==X_OK)
        {
            ReviewBuffer[UPPER_16(*pRb_Handle)].is_rb_started_by_cd =(ClientProfile==XPVR_RB_CLIENT_PROFILE_CD
                                                || ClientProfile==XPVR_RB_CLIENT_PROFILE_BACKGROUND
                                                || ClientProfile==XPVR_RB_CLIENT_PROFILE_TRANSCODE)?XTRUE : XFALSE;
        }

        XDEBUG_LOW_REPORT_4(0u,"Start record prog_id=%d, ,xcon=%d, is_rb_started_by_cd:%d stat=%d \n",
            prog_id, recRbXconn, ReviewBuffer[UPPER_16(*pRb_Handle)].is_rb_started_by_cd,stat);

        if (stat==X_OK)
            stat=RbSetRecordXcon(*pRb_Handle,recRbXconn);

        if (stat==X_OK)
            stat=Record_GetFileName(recHandle,file_name);

        if (stat==X_OK)
            stat=RB_IsDefaultFile (file_name, &bIsReviewBufferDefaultFile);

        if (stat==X_OK && bIsReviewBufferDefaultFile==XFALSE)
            stat=RbSetExtFileName(*pRb_Handle,file_name);

        if (stat == X_OK)
            stat = RbSetRecordingFileName(*pRb_Handle, file_name);


        XDEBUG_LOW_REPORT_2(0u,"File name=%s, stat=%d \n", file_name, stat);


        if (stat==X_OK)
            stat=RB_GetDestination(*pRb_Handle, &destLocator);

        if (stat==X_OK && isInSplit==XTRUE)
        {
            stat = XPVR_XCLIENT_NotifyEventByDestination(
                            E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT,
                            recRbXconn,
                            E_REC_ERR_REASON_OKAY,
                            XCLIENT_ILLEGAL_ID,
                            &destLocator);
            XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT prog_id:%d, xcon:%d \n", prog_id, recRbXconn);
            MIL_LOG_2(stat, RB_SPLIT__PROG_ID_d_REC_XCON_d, prog_id, recRbXconn);
        }

        // Handle & Update other record in the same service
        if (stat==X_OK)
            stat=RbRecordFindByXcon(*pRb_Handle,recRbXconn,recHandle,&secRbRecHandle);
        if (stat==RECORD_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");
            stat=X_OK;
        }

        if (stat==X_OK && secRbRecHandle!=RECORD_HANDLE_ILLEGAL)
        {
            stat=RbUpdateSecondaryRecord(*pRb_Handle, cat_handle,secRbRecHandle);
            XDEBUG_LOW_REPORT_2 (0u, "updating sec rec handle:%d stat:%d", secRbRecHandle, stat );
        }

        if (stat==X_OK && (isRecording==XTRUE || secRbRecHandle!=RECORD_HANDLE_ILLEGAL))
        {
            stat=XPVR_GetCurrentStream (recRbXconn, &streamStatus);

            if (stat==X_OK && isRecording==XTRUE && streamStatus==E_XPVR_STREAM_STATUS_RECORD_ACTIVE)
            {
                if(isInSplit == XTRUE)
                {
                    stat=XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,recRbXconn,E_XREC_ERR_REASON_RESTARTED,XCLIENT_ILLEGAL_ID,&destLocator);
                }
                else
                {
#if 0
                    stat=XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,recRbXconn,E_REC_ERR_REASON_OKAY,XCLIENT_ILLEGAL_ID,&destLocator);
#else
                    if(ClientProfile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                    {
                        stat = RbGetRecordingFileName(*pRb_Handle, file_name );

                        XDEBUG_LOW_REPORT_2 ( 0u, "Recording file name : %s stat:%d", file_name, stat );

                        /*
                         * When RB is started by STB, live must exists already, when playback is stated the following param is set explictly
                         * When RB is started by CD, streaming is associated with that, so setting the file name here is mandatory
                         */
                        /*
                        if(stat==X_OK)
                        {
                            stat = RbSetViewingFileName(*pRb_Handle, file_name);
                        }
                        */
                        XDEBUG_LOW_REPORT_2 (0u, "after updating file name to rb:%d stat:%d", *pRb_Handle, stat );
                        if(stat==X_OK)
                        {
                            stat=XPVR_XCLIENT_NotifyEventByDestination(
                                                E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,
                                                ReviewBuffer[UPPER_16(*pRb_Handle)].recordXconn,
                                                E_REC_ERR_REASON_OKAY,XCLIENT_ILLEGAL_ID,
                                                pDest);
                        }
                    }
                    else
                    {
                        if(stat==X_OK)
                        {
                            stat = RbSetViewingFileName(*pRb_Handle, file_name);
                        }
                        XDEBUG_LOW_REPORT_2 (0u, "after updating file name to rb:%d stat:%d", *pRb_Handle, stat );

                        EventData.rb_data.rb_handle = *pRb_Handle;

                        XDEBUG_LOW_REPORT_1 ( 0u, "Notifying E_PSC_EVENT_RB_STARTED to RB_Streaming module stat:%d", stat );

                        XTV_Notify(E_PSC_EVENT_RB_STARTED,&EventData);
                    }
#endif
                }
                XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD prog_id:%d, xcon:%d \n", prog_id, recRbXconn);

                if (stat==X_OK)
                {
                    stat = RbSendSavedInstruction (*pRb_Handle);
                }
                if (stat==X_OK)
                    stat=RbSetIsToSendStartMsg(*pRb_Handle,XFALSE);   /* message will be send in this procedure */

                XDEBUG_LOW_REPORT_1(0u,"RB - currently recording program is set to save - message sent to application. stat = %d \n",stat);
            }
        }

        /* Clean RB files */
        if (stat==X_OK)
        {
            stat=RbDeleteFiles(*pRb_Handle);
        }


        if(stat==X_OK)
        {
            stat = RbGetRecordingFileName(*pRb_Handle, file_name );
        }


        /*
         * When RB is started by STB, live must exists already, when playback is stated the following param is set explictly
         * When RB is started by CD, streaming is associated with that, so setting the file name here is mandatory
         */
        if((stat==X_OK)&&(XPVR_RB_CLIENT_PROFILE_CD==ClientProfile || XPVR_RB_CLIENT_PROFILE_BACKGROUND==ClientProfile))
        {
            stat = RbSetViewingFileName(*pRb_Handle, file_name);
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "Recording already exists for the same source stat:%d", stat );

        if(stat==X_OK)
        {

           /* Add/Find RB entry in DataBase */
           if (stat == X_OK)
           {
               stat=TDATE_GetCurrent(&current_time);
           }
           if(stat == X_OK)
           {
                if(X_OK == (handle_stat = XCATALOG_FindByRef(cat_handle, &prog_handle, &eventRef, &current_time)))
                {
                    XDEBUG_LOW_REPORT_1 ( 0u, "XCATALOG_FindByRef is sucessfull, prog_handle:%ld", prog_handle);
                }
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
                else
                {
                    handle_stat = XCATALOG_FindByTime(cat_handle, &prog_handle, &eventRef, &current_time);
                    XDEBUG_LOW_REPORT_1 ( 0u, "Fallback to XCATALOG_FindBytime, prog_handle:%ld", prog_handle);
                }
#endif
           }
           if(handle_stat==X_OK && stat == X_OK)
           {
             stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name);
           }
        }

        //stat = RbGetRecordingFileName(*pRb_Handle, file_name );

        if(ClientProfile==XPVR_RB_CLIENT_PROFILE_NATIVE)
        {
            XDEBUG_LOW_REPORT_2 ( 0u, "Recording file name : %s stat:%d", file_name, stat );

            /*
             * When RB is started by STB, live must exists already, when playback is stated the following param is set explictly
             * When RB is started by CD, streaming is associated with that, so setting the file name here is mandatory
             */
            /*
            if(stat==X_OK)
            {
                stat = RbSetViewingFileName(*pRb_Handle, file_name);
            }
            */
            XDEBUG_LOW_REPORT_2 (0u, "after updating file name to rb:%d stat:%d", *pRb_Handle, stat );

            recRbXconn = ReviewBuffer[UPPER_16(*pRb_Handle)].recordXconn;
            prog_id = ReviewBuffer[UPPER_16(*pRb_Handle)].catalogProgId;

            if(stat==X_OK)
            {
                stat=XPVR_XCLIENT_NotifyEventByDestination(
                                    E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,
                                    ReviewBuffer[UPPER_16(*pRb_Handle)].recordXconn,
                                    E_REC_ERR_REASON_OKAY,XCLIENT_ILLEGAL_ID,
                                    pDest);
            }
        }
        else
        {
            if(stat==X_OK)
            {
                stat = RbSetViewingFileName(*pRb_Handle, file_name);
            }
            XDEBUG_LOW_REPORT_3 (0u, "after updating file name %s to rb:%d stat:%d", file_name, *pRb_Handle, stat );

            /*check if recording has actually begin; there is a possibility that record file
            is created but record is not yet started; check again the file duration*/
            if ((stat == X_OK) && (IsRBAlreadyExists == XTRUE))
            {
                if (ReviewBuffer[UPPER_16(*pRb_Handle)].catalogProgId != XPROGRAM_ID_ILLEGAL)
                {
                    PANEL_IsFileExist(file_name, &is_exist);
                    PANEL_GetFileSize (file_name, &rec_file_size);
                    if(is_exist == XFALSE || rec_file_size == 0)
                    {
                        /*recording file is in the process of creation. wait
                        for recording to start*/
                        /*wait for rb started notification from other client*/

                        /*this usecase should not appear for transcode client since transcode starts only
                        afte the end time of record;*/
                        stat=RbSetIsToSendStartMsg(*pRb_Handle,XTRUE);   /* message will be send in this procedure */

                        XDEBUG_LOW_REPORT_0 ( 0u, "File still doesnot exist; wait to rb started notfiatoipn ");
                    }
                    else
                    {
                        /*proper file alreayd exists so can directly post rb started event to RBstreaming
                        module*/

                        /*
                         * Notify any existing warning available on RB while notifying E_PSC_EVENT_RB_STARTED.
                         * Plugins can decide whether to take action on the warning or not. (Eg: Signal loss)
                         */
                        EventData.rb_data.rb_handle = *pRb_Handle;
                        EventData.rb_data.reason = ReviewBuffer[UPPER_16(*pRb_Handle)].record_reason;

                        XDEBUG_LOW_REPORT_1 ( 0u, "Notifying E_PSC_EVENT_RB_STARTED to RB_Streaming module stat:%d", stat );

                        XTV_Notify(E_PSC_EVENT_RB_STARTED,&EventData);
                    }
                }
            }
            else
            {
                /*
                 * Notify any existing warning available on RB while notifying E_PSC_EVENT_RB_STARTED.
                 * Plugins can decide whether to take action on the warning or not. (Eg: Signal loss)
                 */
                EventData.rb_data.rb_handle = *pRb_Handle;
                EventData.rb_data.reason = ReviewBuffer[UPPER_16(*pRb_Handle)].record_reason;

                XDEBUG_LOW_REPORT_1 ( 0u, "Notifying E_PSC_EVENT_RB_STARTED to RB_Streaming module stat:%d", stat );

                XTV_Notify(E_PSC_EVENT_RB_STARTED,&EventData);
            }
        }
    }

    if(*pRb_Handle != RB_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1(0u,"RbUpdateForeGroundProperty *pRb_Handle:%x", *pRb_Handle);

        RbUpdateForeGroundProperty(*pRb_Handle, XFALSE);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"*pRb_Handle:%x", *pRb_Handle);
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    XDEBUG_LOW_REPORT_1(0u,"RB finished. stat = %d \n",stat);

    TYPE2STR_Xlocator( pSrc, src_xloc_str );
    TYPE2STR_Xlocator( pDest, dest_xloc_str );

    if (stat == X_OK)
    {
        XDEBUG_LOW_REPORT_1 (0u, "(RB DEPTHMGMT) RB started (XCON:%d)", recRbXconn );

        XDEBUG_LOW_REPORT_5( 0u, "rb started prog_id:%d, xcon:%d, src=%s, dest=%s, stat=%d \n",
                prog_id, recRbXconn, src_xloc_str, dest_xloc_str, stat);
    }
    else
    {
        XDEBUG_LOW_REPORT_4( 0u, "rb started prog_id:%d, src=%s, dest=%s, stat=%d \n",
                prog_id, src_xloc_str, dest_xloc_str, stat);
    }

#ifdef XDEBUG_MILESTONES
    TYPE2STR_Xlocator( pSrc, src_xloc_str );
    TYPE2STR_Xlocator( pDest, dest_xloc_str );
    MIL_LOG_4(
        stat,
        START_RB_REQUEST__PROG_ID_d_REC_XCON_d_SRC_s_DEST_s,
        prog_id, recRbXconn, src_xloc_str, dest_xloc_str);
#endif /* XDEBUG_MILESTONES */
    if (stat==X_OK)
    {
        if(IsRBAlreadyExists==XFALSE)
        {
            XDEBUG_LOW_REPORT_1(0u, "<RBS> Calling RbSetTimer for RB[%d]\n", UPPER_16(*pRb_Handle));
            stat=RbSetTimer(*pRb_Handle);
        }
    }

    //free program handle
    if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
    if ((handle_stat !=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    //unlock catalog
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetStartCatalogEntry( _in_ RB_HANDLE      rbHandle,           /* ENABLE_RB_SHARING */
                                        _in_ XCATHANDLE     cat_handle,
                                        _out_ XPROGHANDLE   *prog_handle,
                                        _in_ XLOCATOR_EVENT  *eventRef,
                                        _out_ XBOOL         *isNew){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbGetStartCatalogEntry")

    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;
    XSTATUS             handle_stat=X_ERROR;
    XTIME               current_time;
    XBOOL               is_temp=XFALSE;
    XBOOL               is_deleted=XFALSE;
    XPROGRAM_ID         prog_id = XPROGRAM_ID_ILLEGAL;
    XPVR_RB_HANDLE      pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;
    XBOOL               strategy_record = XFALSE;


    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    /* Add/Find RB entry in DataBase */
    if (stat == X_OK)
        stat=TDATE_GetCurrent(&current_time);

    if (stat == X_OK)
    {
        if((eventRef->event_id[0]==0xFF)&&(eventRef->event_id[1]==0xFF))
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1> Trying to add new entry in to RB. Invalid event ID" );
            handle_stat = XCATALOG_FindByTime(cat_handle, prog_handle, eventRef, &current_time);
            XDEBUG_LOW_REPORT_2 (0u, "<TAG1> handle_stat:%d prog_handle:%d", handle_stat, *prog_handle );
        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1>Trying to add new entry in to RB. Event ID is valid");
            handle_stat = XCATALOG_FindByRef(cat_handle, prog_handle, eventRef, &current_time);
            XDEBUG_LOW_REPORT_2 (0u, "<TAG1> handle_stat:%d prog_handle:%d", handle_stat, *prog_handle );
        }
    }
    if (stat==X_OK && handle_stat==X_OK){
        /* If there is Temp entry in DB, should be delete */
        stat=CATALOG_IsTempItem(cat_handle,*prog_handle,&is_temp);
        if (stat==X_OK && is_temp==XTRUE){
           stat = XCATALOG_GetPropBool (cat_handle, *prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, &strategy_record);/*MSCQ612182*/
            if((X_OK == stat) && (XTRUE == strategy_record))
            {
                XDEBUG_LOW_REPORT_0(0u,"Event is temporary, but it has been booked for recording... DO NOT DELETE!!!");
            }
             else
             {
                stat=CATALOG_CommitDeleteItemInternal(cat_handle,*prog_handle,
                    E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
                XDEBUG_LOW_REPORT_1(0u,"1 %d", stat);
            }
        }
        ASSERT_STAT
    }
    if (stat==X_OK && handle_stat==X_OK)
        stat=CATALOG_IsToBeDeletedItem(cat_handle,*prog_handle,&is_deleted);

    if (stat==X_OK && handle_stat==X_OK)
        stat = RB_GetPvrRbHandle(rbHandle, &pvrRbHandle);

    if (stat==X_OK && (handle_stat!=X_OK || is_deleted==XTRUE)){
        /* Add new RB enrty in DB */
        handle_stat=CATALOG_AddReviewBuffer(cat_handle, prog_handle, eventRef, pvrRbHandle);   //Case EPG is not booking first RB event
        *isNew=XTRUE;


        XDEBUG_LOW_REPORT_3(0u, "<TAG1> prog_handle:%d event_id[0]:%d event_id[1]:%d", *prog_handle, eventRef->event_id[0], eventRef->event_id[1] );

/* DEFINED_QUOTAS */
        if (handle_stat == X_OK)
        {
            stat = CATALOG_SetPropNumberInternal(cat_handle, *prog_handle,
                E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_FOR_REVIEW_BUFFER, XTRUE);
        }
    }

    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle, *prog_handle, &prog_id);
    if (stat == X_OK)
        stat = RB_SetProgram(rbHandle, prog_id);
    if (stat == X_OK)
        stat = CATALOG_CommitItem (cat_handle, *prog_handle, E_COMMIT_ADD);

    if ((handle_stat!=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    ASSERT_STAT

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetFileName(  _in_ RB_HANDLE      rbHandle,           /*ENABLE_RB_SHARING*/
                                _in_ XCATHANDLE     cat_handle,
                                _in_ XPROGHANDLE    prog_handle,
                                _in_ XBOOL          newRbItem,
                                _out_ XUCHAR        *rb_file_name)
{
    /*!<
    \Description: Notify the module about a received message
    \Parameters:
    \- msg :
    \Returns: XSTATUS_OK on successful completion
    other XSTATUS value if error occured
    \*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbSetFileName")

    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;
    XBOOL               isInSplit=XFALSE;
    XBOOL               newFile=XFALSE;
    XUCHAR              file_name [XFILE_NAME_MAX_LEN];
    XUCHAR              file_name_id[XFILE_NAME_MAX_LEN];
    XUCHAR              full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR              full_file_name_id[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR        drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    //XDURATION         file_duration = 0;
    XPROGRAM_ID         prog_id = XPROGRAM_ID_ILLEGAL;

    /*lock catalog*/
    if (stat==X_OK)
    {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);

    if (stat==X_OK)
        stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

    if (stat==X_OK)
        stat=RbGetIsInSplit(rbHandle,&isInSplit);

    XDEBUG_LOW_REPORT_4( 0u, "stat:%d prog_id:%d newRbItem:%d isInSplit:%d", stat, prog_id, newRbItem, isInSplit );

    /* Need to start new recording - resume new RB / part rec / split */
    if (stat==X_OK && (newRbItem==XTRUE || isInSplit==XTRUE))
    {
        /* get file name for new review buffer - recording / split */
        stat=RB_getNewFileName (rbHandle, file_name);

        /* Added the following assert to catche the scenario where this could happen */
        ASSERT_STAT

        if (stat==RB_ERR_NOT_FOUND)
        {
            stat=CATALOG_ConvertProgramIdToFileName(prog_id, file_name_id);

            if (stat==X_OK)
            stat=RB_GetGlobalNewFileName(cat_handle, prog_handle, file_name_id, file_name);  //??? should change to %s%l6c

        }

        if (stat==X_OK)
            stat=RbDeleteFiles(rbHandle);

        if(stat==X_OK)
            stat = RbSetRecordingFileName (rbHandle, file_name);

        if (stat==X_OK)
            stat = CATALOG_SetPropStringInternal(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name,XTRUE);
        XDEBUG_LOW_REPORT_3 ( 0u, "stat:%d updated file name: %s to program :%d", stat, file_name, prog_handle );

    }
    else if (stat==X_OK)
    {
        /* get file name for new review buffer - resume part rec */
        stat=CATALOG_GetProgramFileName(cat_handle,prog_handle,file_name_id);
        if (stat==XCATALOG_ERR_FILE_DOESNT_EXIST)
        {
            newFile=XTRUE;
            stat = CATALOG_ConvertProgramIdToFileName(prog_id, file_name_id);
        }
        XDEBUG_LOW_REPORT_1(0u,"Current file name = %s \n",file_name_id);

        if (stat==X_OK)
        {
            stat=RB_getNewFileName (rbHandle, file_name);

            /* Added the following assert to catch the scneario where this could happen */
            ASSERT_STAT
        }

        if (stat == X_OK && newFile==XFALSE)
        {
            stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name_id, full_file_name_id);
            if (stat == X_OK)
                stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, full_file_name);
            if (stat == X_OK)
                stat=PANEL_RenameFile(full_file_name_id, full_file_name);
            if (stat!=X_OK)
            {
                strncpy((char*)file_name,(char*)file_name_id,XFILE_NAME_MAX_LEN);
                stat=X_OK;
            }

        }
        if (stat==X_OK)
            stat=RbSetExtFileName(rbHandle,file_name);

        if (stat==X_OK)
            stat=CATALOG_SetPropStringInternal(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name, XTRUE);
        XDEBUG_LOW_REPORT_3 ( 0u, "stat:%d updated file name: %s to program :%d", stat, file_name, prog_handle );
    }

    if (stat==X_OK)
        stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,rb_file_name);

    ASSERT_STAT

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
    cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
    stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_2(0u,"New file name = %s stat:%d\n",rb_file_name, stat);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetEventPositionValue (                                   /*ENABLE_RB_SHARING*/
                XCATHANDLE cat_handle,   XPROGHANDLE prog_handle,
                XDURATION real_duration, XDURATION time_base_offset,
                XCATALOG_PROP property,  XDURATION beginning_value)
/*!<
  \Description: * Update and fix offset property value.
  \Parameters:
    \- cat_handle : catalog handle
    \- prog_handle : program handle
    \- real_duration: real duration of the event
    \- time_base_offset : adjustment to make to the specified property value
    \- property : the property to adjust
    \- beginning_value : adjusted value in case the calculation produces a negative result.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/{
    XDEBUG_DEFINE_FUNC("RbSetEventPositionValue")
    XSTATUS     stat    = X_OK;
    XDURATION   offset  = XDURATION_NULL;       /* offset to update */
    XULONG scheduled_start_offset = XDURATION_NULL;
    XULONG start_gt_offset = XDURATION_NULL;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, property, (XULONG *) &offset);
    XPVR_GO(stat == X_OK);

    /* Do update only if current value had been set for this event. */
    if (RB_IS_DURATION_VALID(offset)) {
        offset -= time_base_offset;

        if (offset < 0) {
            offset = beginning_value;
        }

        /* If the offset is after the end of the file then set the value */
        /* to XDURATION_MAX because the offset is not in the file. */
        if (offset > real_duration) {
            offset = XDURATION_MAX;
        }
        if (stat == X_OK) {
            switch (property)
            {
            case E_XCATALOG_PROP_RECORD_START_GT_OFFSET:
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, &scheduled_start_offset);
                if ((stat == X_OK) &&
                    (scheduled_start_offset != XDURATION_MAX) &&
                    (offset > (XDURATION)(scheduled_start_offset)))
                {
                    XDEBUG_LOW_REPORT_2(0u,"START_GT_OFFSET (%d) > START_OFFSET (%d), setting to START_OFFSET",
                        offset, scheduled_start_offset);
                    offset = scheduled_start_offset;
                }
                break;

            case E_XCATALOG_PROP_SCHEDULED_START_OFFSET:
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET, &start_gt_offset);
                if ((stat == X_OK) &&
                    (start_gt_offset != XDURATION_MAX) &&
                    (offset < (XDURATION)(start_gt_offset)))
                {
                    XDEBUG_LOW_REPORT_2(0u,"START_OFFSET (%d) < START_GT_OFFSET (%d) , setting to START_GT_OFFSET",
                        offset, start_gt_offset);
                    offset = start_gt_offset;
                }
            default:
                break;
            }

            if (property == E_XCATALOG_PROP_RECORD_START_GT_OFFSET)
            {
                XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_RECORD_START_GT_OFFSET prog_handle: %d offset: %d (0x%08x) stat: %d\n",
                    prog_handle, (XULONG)offset, (XULONG)offset, stat);
            }

            if (property == E_XCATALOG_PROP_SCHEDULED_START_OFFSET)
            {
                XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_SCHEDULED_START_OFFSET prog_handle: %d offset: %d (0x%08x) stat: %d\n",
                    prog_handle, (XULONG)offset, (XULONG)offset, stat);
            }

            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, property, offset, XTRUE);
        }
    }

XPVR_EXIT_POINT;
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbUpdateSecondaryRecord(    _in_ RB_HANDLE          rbHandle,           /*ENABLE_RB_SHARING*/
                                            _in_ XCATHANDLE         cat_handle,
                                            _in_ RECORD_HANDLE      secRbRecHandle){
/*!<
  \Description: To Add same content events in the RB.
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbUpdateSecondaryRecord")

    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;
    XSTATUS             handle_stat=X_ERROR;
    XPROGRAM_ID         sec_prog_id=XPROGRAM_ID_ILLEGAL;
    XPROGHANDLE         sec_prog_handle;
    RECORD_STATE        secRecState=E_RECORD_STATE_UNDEF;
    XPVR_RB_HANDLE      pvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    stat=Record_GetState(secRbRecHandle,&secRecState);

    if (stat==X_OK) /* Update secondary recording on same xcon */
        switch (secRecState){
            case E_RECORD_STATE_SGT:
            case E_RECORD_STATE_BODY:
            case E_RECORD_STATE_EGT:
#ifdef RECORD_EXTENSIONS
            case E_RECORD_STATE_SREX:
            case E_RECORD_STATE_EREX:
#endif
                stat=Record_GetProgram(secRbRecHandle,&sec_prog_id);
                if (stat==X_OK)
                    handle_stat=XCATALOG_FindById (cat_handle,&sec_prog_handle,sec_prog_id);
                if ((handle_stat !=X_OK)&&(stat==X_OK))
                    stat=handle_stat;

                if (stat == X_OK) {
                    stat = XCATALOG_StartProcess(cat_handle, sec_prog_handle);
                }

                if (stat == X_OK)
                    stat = RB_GetPvrRbHandle(rbHandle, &pvrRbHandle);

                if (stat==X_OK)
                    stat = CATALOG_SetIsReviewBuffer (cat_handle, sec_prog_handle, pvrRbHandle, XTRUE);

                if (stat == X_OK)
                    stat = RB_SetBookedToSaveFromRB (cat_handle, sec_prog_handle) ;

                /*fix END*/

                if (stat==X_OK)
                    stat=XCATALOG_FinishProcess (cat_handle,sec_prog_handle,XTRUE);

                //free program handle
                if (handle_stat==X_OK)
                    handle_stat=XCATALOG_FreeProgramHandle (cat_handle,sec_prog_handle);
                if ((handle_stat !=X_OK)&&(stat==X_OK))
                    stat=handle_stat;

                break;
            default:
                break;
        }

    ASSERT_STAT

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRecord_FindByService( _in_ RB_HANDLE          rbHandle,           /*ENABLE_RB_SHARING*/
                                        _in_ XLOCATOR_EVENT     eventRef,
                                        _in_ RECORD_HANDLE      currRecHandle,
                                        _out_ RECORD_HANDLE     *nextRecHandle,
                    _out_ XUCHAR          *diskLabel){
/*!<
  \Description: Get other recordings which are in gaurd time in the same service
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbRecord_FindByService")

    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;
    XSTATUS             handle_stat=X_ERROR;
    XPROGRAM_ID         rec_prog_id=XPROGRAM_ID_ILLEGAL;
    XBOOL               isBG=XFALSE;
    RECORD_HANDLE       tmpRecHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE       tmpRecHandle2=RECORD_HANDLE_ILLEGAL;
    XCATHANDLE          cat_handle;
    XPROGHANDLE         prog_handle;    /*program handle*/

    *nextRecHandle = RECORD_HANDLE_ILLEGAL;

    if (stat==X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    /* Looking for recording events which are in GT and in same service */
    if (stat==X_OK){
        stat=Record_FindByService(eventRef,currRecHandle,&tmpRecHandle);
        if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
    }

    /* In case we have currently recording on same service check if it is sharable (not exclusive) */
    while ((stat == X_OK) && (tmpRecHandle != RECORD_HANDLE_ILLEGAL)) {
        stat = Record_GetProgram (tmpRecHandle, &rec_prog_id);

        /* get program handle */
        if (stat == X_OK) {
            handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, rec_prog_id);
            stat = handle_stat;
        }

        isBG        =   XFALSE;

        if (stat == X_OK)
            stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BACKGROUND, &isBG);

        /* The catalog handle should be filtered out progams by destination and BG flag */
        if (stat == X_OK && isBG==XFALSE){
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
      stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,diskLabel);
#else
      stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_DISK_LABEL,diskLabel);
#endif
      XDEBUG_HIGH_REPORT_2(0u,"disk label = %s, stat = %d\n", diskLabel, stat);
            *nextRecHandle = tmpRecHandle;
            break;
        }
        else if (stat==X_OK || stat==XCATALOG_WARN_DIDNT_FIND_BY_ID){
            tmpRecHandle2 = tmpRecHandle;
            stat=Record_FindByService(eventRef,tmpRecHandle2,&tmpRecHandle);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
        }


        /* Free program handle */
        if (handle_stat == X_OK) {
            handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
        }
    }

    ASSERT_STAT

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

PRVFUNC void RBNotifyRBStoppedToClient( _in_ RB_HANDLE rbHandle, XBOOL isInSplit, XCONNECTION xconn)
{
    XSTATUS             stat=X_OK;
    XPVR_RB_CLIENT_PROFILE clientProfile;
    PSC_EVENT_DATA  event_data;
    XLOCATOR                    destLocator;

    XDEBUG_DEFINE_FUNC("RBNotifyRBStoppedToClient")

    /*Get client porfile of stopping rb handle*/
    stat = RB_GetClientProfile(rbHandle, &clientProfile);

    /* Send RB stopped notification to engine */
    if (stat==X_OK)
    {
        if(clientProfile == XPVR_RB_CLIENT_PROFILE_NATIVE)
        {
            if(stat == X_OK)
            {
                stat = RbGetDestination(rbHandle, &destLocator);
            }

            if(isInSplit)
            {
                stat = XPVR_XCLIENT_NotifyEventByDestination(
                                    E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,
                                    xconn,
                                    E_XREC_ERR_REASON_RESTARTED,
                                    XCLIENT_ILLEGAL_ID,
                                    &destLocator);

                XDEBUG_LOW_REPORT_2(
                    0u,
                    "notifying E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD handle%d xconn[%d] to EPG on split condition",
                    rbHandle,
                    xconn);
            }
            else
            {
                stat=XPVR_XCLIENT_NotifyEventByDestination(
                                    E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,
                                    XCONNECTION_INVALID,
                                    E_REC_ERR_REASON_OKAY,
                                    XCLIENT_ILLEGAL_ID,
                                    &destLocator);

                XDEBUG_LOW_REPORT_1( 0u, "notifying E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD handle%d to EPG",
                    rbHandle);
            }
        }
        else
        {
            event_data.rb_data.rb_handle = rbHandle;

            XTV_Notify(E_PSC_EVENT_RB_STOPPED, &event_data);

            XDEBUG_LOW_REPORT_1 ( 0u, "notifying E_PSC_EVENT_RB_STOPPED %d to PVR modules", rbHandle );
        }
    }
}


PRVFUNC XSTATUS RbStopRecord( _in_ RB_HANDLE rbHandle)
{
    XSTATUS             stat=X_OK;                                  /*function status*/
    XSTATUS             cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XSTATUS             handle_stat=X_ERROR;
    XCATHANDLE          cat_handle;
    XPROGHANDLE         prog_handle;                            /*program handle*/
    XPROGRAM_ID         rb_prog_id=XPROGRAM_ID_ILLEGAL;             /*live program id*/
    XPROGRAM_ID         recProgId=XPROGRAM_ID_ILLEGAL;
    XUCHAR              file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR              play_file_name[XFILE_NAME_MAX_LEN]="";
    XDURATION           dPrevEnd = 0;
    XDURATION           TimeBaseOffset=0;
    XBOOL               bCanCutPrevEvent=XFALSE;
    XBOOL               is_file_exist=XFALSE;
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    RECORD_HANDLE       recCurrHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_STATE        recState=E_RECORD_STATE_UNDEF;
    XUCHAR                  drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XUCHAR              rb_full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
#ifdef XTVSER_FEATURE_XADS
    DSM_FileName                dsm_filename;
#endif

    XDEBUG_DEFINE_FUNC("RbStopRecord")

    /*retrieve the recording connection*/
    stat = RB_GetRecordXcon(rbHandle, &recRbXconn);

    /*if recording is ongoing*/
    if(recRbXconn != XCONNECTION_INVALID)
    {
        /*lock catalog*/
        stat = RbGetCatalogHandle (rbHandle, &cat_handle);

        if (stat==X_OK)
        {
            cat_lock_stat = XCATALOG_Lock (cat_handle);
            stat = cat_lock_stat;
        }

        /*retrieve the RB rpogram ID associate with rb handle*/
        if (stat==X_OK)
            stat = RB_GetProgram(rbHandle, &rb_prog_id);

        XDEBUG_LOW_REPORT_3(0u,
            "Going to stop the record ProgId = %d, recRbXconn [%d] stat = %d \n",
            rb_prog_id, recRbXconn, stat);

        if (stat==X_OK)
            stat = RbSetIsStopForSplit(rbHandle,XFALSE);

        ReviewBuffer[UPPER_16(rbHandle)].stopping_rb_handle = rbHandle;

        XDEBUG_LOW_REPORT_3 (0u, "rbHandle:%d recRbXconn:%d stat:%d", rbHandle, recRbXconn,stat );

        if (stat==X_OK)
            stat=RbSetIsStopping(rbHandle,XTRUE,recRbXconn);

        if (stat==X_OK)
            stat=RbSetIsStopInitiated(rbHandle, XTRUE);

        /* Cancel the Temp SFRB events */
        if (stat==X_OK)
            stat=RbCancelTempSFRBevents(rbHandle);

        if (stat==X_OK)
            stat = RbUnMarkEarlyEITEntries(rbHandle);

        if (stat==X_OK)
            stat=RbGetSRecAndStopOthersRB_Records(rbHandle, &recProgId, XFALSE);    //NEW_EIT

        XDEBUG_LOW_REPORT_2 (0u, "recProgId:%d stat:%d", recProgId, stat );

        if (stat==X_OK)
            stat=RB_GetProgram(rbHandle, &rb_prog_id);  /* can change by the RbGetSRecAndStopOthersRB_Records function */

        XDEBUG_LOW_REPORT_2 (0u, "rb_prog_id:%d stat:%d", rb_prog_id, stat );                                                       /* cases of early EIT or Pre Tune*/

        if (stat==X_OK && recProgId!=XPROGRAM_ID_ILLEGAL)
        {
            stat=Record_FindByProgram(recProgId, &recCurrHandle);
        }

        XDEBUG_LOW_REPORT_3 (0u, "recProgId:%d recCurrHandle:%d stat:%d", recProgId, recCurrHandle, stat );

        if (stat==X_OK && recCurrHandle!=RECORD_HANDLE_ILLEGAL)
        {
            stat=Record_GetState(recCurrHandle, &recState);

            if (stat==X_OK)
            {
                switch (recState)
                {
                    case E_RECORD_STATE_PRE_TUNE:
                        XDEBUG_LOW_REPORT_2(0u,"PreTune NextSaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                        break;
                    case E_RECORD_STATE_SGT:
                        XDEBUG_LOW_REPORT_2(0u,"SGT SaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                        break;
                    case E_RECORD_STATE_EGT:
                        XDEBUG_LOW_REPORT_2(0u,"EGT SaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                        break;
                    case E_RECORD_STATE_BODY:
                        XDEBUG_LOW_REPORT_2(0u,"Current SaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                        break;
                    default:
                        break;
                }
            }

            if (stat==X_OK)
                handle_stat=XCATALOG_FindById (cat_handle, &prog_handle, recProgId);

            if ((handle_stat !=X_OK)&&(stat==X_OK))
                stat=handle_stat;

            if (stat==X_OK)
            {
                stat=RbFindFileName(rbHandle,file_name);
            }

            if (stat == X_OK)
                stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

            if (stat == X_OK)
                stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, rb_full_file_name);

            if (stat == X_OK)
                stat=RbGetPlayFileName(rbHandle,play_file_name);

            if (stat==X_OK)
                stat=RbGetPrevProgramInfo (rbHandle, cat_handle, prog_handle, &bCanCutPrevEvent, &dPrevEnd);   //??? NEW_EIT should check

            XDEBUG_LOW_REPORT_3(0u,"file_name=%s, play_file_name=%s, stat = %d \n",file_name,play_file_name,stat);

            /*********ASK MADHU: what should be the decision on the below code*/
            if ( (stat == X_OK) && (strncmp((char *)file_name,(char *)play_file_name,XFILE_NAME_MAX_LEN)!=0)
                    && (strncmp((char *)file_name,(char *)"",XFILE_NAME_MAX_LEN)!=0) )
            {
                stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &is_file_exist);

                if(stat == X_OK && is_file_exist==XTRUE)
                {
                    stat=PANEL_ResetMetaDataTimeBase(rb_full_file_name,(XULONG *)&TimeBaseOffset);

                    XDEBUG_LOW_REPORT_3(0u,"ResetMetaDataTimeBase file_name=%s, TimeBaseOffset=%d, stat = %d \n",rb_full_file_name,TimeBaseOffset,stat);
#ifdef XTVSER_FEATURE_XADS
                    if (stat == X_OK)
                    {
                        strncpy ((char *)dsm_filename.file_name, (char *)file_name, PSC_MAX_FILE_NAME);

                        stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_RESET_TIMEBASE,
                                                (DSM_Connection_Id)(recRbXconn),
                                                &dsm_filename,
                                                &dsm_filename,
                                                (unsigned long)(TimeBaseOffset),
                                                (unsigned long)(XDURATION_NULL));


                        XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyRBFileModify called for RB DSM_EVENT_TYPE_RB_FILE_RESET_TIMEBASE xconn:%d, cut:%d",
                                recRbXconn, TimeBaseOffset);

                    }
#endif
                    if (stat == X_OK)
                    {
                        stat = RbSetEventPositionValues (recRbXconn,cat_handle,prog_handle,TimeBaseOffset);
                    }
                    else
                    {
                        XDEBUG_ERROR_2(0u,"ResetMetaDataTimeBase FAILED!!!!! file_name=%s, stat = %d \n",file_name,stat);
                        TimeBaseOffset = 0;
                        stat = X_OK;
                    }
                }
                else if (stat!=X_OK)
                    stat=X_OK;          //case there is no file
            }

            if (stat == X_OK)
                stat=RbSetIsStopping(rbHandle, XFALSE, XCONNECTION_INVALID);

            if (stat==X_OK && recState==E_RECORD_STATE_PRE_TUNE)
            {
                stat=Record_Stop(recCurrHandle,XTRUE);

                XDEBUG_LOW_REPORT_2(0u,"Cancel Pre Tune next recording prog=%d, stat = %d \n",recProgId,stat);

                ASSERT_STAT
            }

            /*free program handle*/
            if (handle_stat==X_OK)
                handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);

            if ((handle_stat !=X_OK)&&(stat==X_OK))
                stat=handle_stat;

            ASSERT_STAT
        }
        else
        {
            XDEBUG_LOW_REPORT_2 (0u, "No scheduled recording in progress on this rb handle[%d] stat:%d",
                    rbHandle, stat );
        }

        /*record is stopped; clear the record parameterz*/
        if (stat==X_OK)
        {
            stat=RbClrRecordRbHandle(rbHandle);

            if(stat==X_OK)
                stat= RbReleaseRcmTuner(rbHandle);

            PANEL_RecordAllowRelease(recRbXconn);
        }

        /* This check should really use "record_stat", not "stat". */
        if (stat != X_OK)
        {
            stat = RbSetIsStopping(rbHandle, XFALSE, XCONNECTION_INVALID);
        }

        /* unlock catalog */
        if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);

        if ((cat_lock_stat != X_OK) && (stat == X_OK))
            stat = cat_lock_stat;
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,
            "Record has been already stopped on rbhandle [%d] \n",
            rbHandle);
    }

    return stat;
}

/*
STB: can be
    1. RECORD client(when starts RB)
    2. PLAYBACK client(when starts playback on RB recording content and record has ended)(Client porfile = invalid)
    3. RECORD+PLAYBACK client (when performs playback on RB event still recording/ while playing back the recording event of the RB started by CD)
        (Client porfile = invalid)

TRANSCODE can be
    1. PLAYBACK client

CD can be
    1. PLAYBACK client (when performs playback on recording content and content recording has ended)
    2. RECORD+PLAYBACK client(during live streaming or recording content streamign while recording is still in progress)

RETAINER can be
    1. RECORD client
*/
PRVFUNC void RB_CheckClientsonRB(ULONG rbHandle, ULONG* pRec_clients, ULONG* pPlayback_clients)
{
    XDEBUG_DEFINE_FUNC("RB_CheckClientsonRB")

    XUSHORT             clnt_indx;
    XPVR_RB_CLIENT_PROFILE currentProfile;
    XBOOL is_recording_client = XFALSE;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    RbDisplayReviewBufferStruct();
#endif

    for(clnt_indx = 0; clnt_indx < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS; clnt_indx++)
    {
        currentProfile = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].ClientProfile;

        /*consider only valid slots; for STB local playback, STB profile is invalid*/
        if((currentProfile != XPVR_RB_CLIENT_PROFILE_INVALID)
            || ((ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].access_mode != XPVR_RB_ACCESS_MODE_INVALID)))
        {
            XDEBUG_LOW_REPORT_3(0u, "currentProfile[%d], playing[%d], accessmode[%d]",
                currentProfile,
                ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].IsPlaying,
                ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].access_mode);

            if(XTRUE == (is_recording_client = RB_IS_RECORDING_CLIENT(currentProfile, UPPER_16(rbHandle), clnt_indx)))
            {
                (*pRec_clients)++;
            }
            else
            {
                (*pPlayback_clients)++;
            }
        }
    }

    XDEBUG_LOW_REPORT_2(0u, "recording clients[%d], playback clients[%d]",
        *pRec_clients,
        *pPlayback_clients);

}


PRVFUNC void RB_CheckOtherClientsonRB(ULONG rbHandle, ULONG* pRec_clients, ULONG* pPlayback_clients)
{
    XDEBUG_DEFINE_FUNC("RB_CheckOtherClientsonRB")

    XUSHORT             clnt_indx;
    XPVR_RB_CLIENT_PROFILE currentProfile;
    XBOOL is_recording_client = XFALSE;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    RbDisplayReviewBufferStruct();
#endif

    for(clnt_indx = 0; clnt_indx < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS; clnt_indx++)
    {
        currentProfile = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].ClientProfile;

        /*consider only valid slots; for STB local playback, STB profile is invalid*/
        if(((currentProfile != XPVR_RB_CLIENT_PROFILE_INVALID)
            || ((ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].access_mode != XPVR_RB_ACCESS_MODE_INVALID)))
            /*donot consider the currently rpovided slot*/
            && (clnt_indx != LOWER_16(rbHandle)))
        {
            XDEBUG_LOW_REPORT_3(0u, "currentProfile[%d], playing[%d], accessmode[%d]",
                currentProfile,
                ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].IsPlaying,
                ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[clnt_indx].access_mode);

            if(XTRUE == (is_recording_client = RB_IS_RECORDING_CLIENT(currentProfile, UPPER_16(rbHandle), clnt_indx)))
            {
                (*pRec_clients)++;
            }
            else
            {
                (*pPlayback_clients)++;
            }
        }
    }
#if 0
    currentProfile = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].ClientProfile;

    XDEBUG_LOW_REPORT_2(0u, "Profile in consideration:[%d], viewing xconn[%d]",currentProfile, ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn);

    if((currentProfile == XPVR_RB_CLIENT_PROFILE_NATIVE)
        && (ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn != XCONNECTION_INVALID))
    {
        XDEBUG_LOW_REPORT_0(0u, "This is RB playback getting stopped; donot consider this");
        (*pRec_clients)++;
        ReviewBuffer[UPPER_16(rbHandle)].referenceCounter++;
    }
#endif
    XDEBUG_LOW_REPORT_2(0u, "Other than this handle recording clients[%d], playback clients[%d]",
        *pRec_clients,
        *pPlayback_clients);


}


/*===========================================================================*/
PUBFUNC XSTATUS   RB_Stop(  _in_ RB_HANDLE          rbHandle)   /*ENABLE_RB_SHARING*/
{
    XDEBUG_DEFINE_FUNC("RB_Stop")

    XSTATUS             stat=X_OK;                                  /*function status*/
    XSTATUS             rb_lock_stat = X_ERROR;
    XSTATUS             cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XSTATUS             handle_stat=X_ERROR;
    XCATHANDLE          cat_handle;
    XPROGHANDLE         prog_handle;                            /*program handle*/
    XPROGRAM_ID         rb_prog_id=XPROGRAM_ID_ILLEGAL;             /*live program id*/
    XPROGRAM_ID         recProgId=XPROGRAM_ID_ILLEGAL;
    XUCHAR              file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR              play_file_name[XFILE_NAME_MAX_LEN]="";
    XDURATION           dPrevEnd = 0;
    XDURATION           TimeBaseOffset=0;
    XBOOL               bCanCutPrevEvent=XFALSE;
    XBOOL               is_file_exist=XFALSE;
    XBOOL               isActive = XFALSE;
    XBOOL               isStopforSplit = XFALSE;
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    XCONNECTION     playRbXconn=XCONNECTION_INVALID;
    RECORD_HANDLE       recCurrHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_STATE        recState=E_RECORD_STATE_UNDEF;
    XLOCATOR                    destLocator;
    XUCHAR                  drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XUCHAR              rb_full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XULONG              body_start_time;
    PSC_EVENT_DATA  event_data;
    XPVR_RB_CLIENT_PROFILE  ClientProfile;
    XUSHORT             RbReferenceCount = 0;
#ifdef XTVSER_FEATURE_XADS
    DSM_FileName                dsm_filename;
#endif
    XBOOL is_save_rec = XFALSE;

    ULONG rec_clients = 0;
    ULONG playback_clients = 0;

    /*TODO: need to clean up the sottping part*/
    if (stat==X_OK)
        stat=RbWaitPlayStop(rbHandle);

    if (stat==X_OK)
        stat=RB_WaitStop(rbHandle);

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XDEBUG_LOW_REPORT_1 (0u,"Called RB_Stop RB handle : %d", rbHandle);

    /*Update the number of playback instance on this RB*/
    RbStopPlaybackInstance(rbHandle);

    //no_of_rec_clients = RbGetNumberOfRecordingCLients(rbHandle);
    RB_CheckOtherClientsonRB(rbHandle, &rec_clients, &playback_clients);

    if(stat==X_OK)
    {
        stat = RbGetNoOfUsers(rbHandle,&RbReferenceCount);
    }

    if(stat==X_OK)
    {
        stat = RB_GetClientProfile(rbHandle, &ClientProfile);
    }

    if(stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].is_rb_stopped_by_cd =
                                        (ClientProfile==XPVR_RB_CLIENT_PROFILE_CD
                                        || ClientProfile==XPVR_RB_CLIENT_PROFILE_BACKGROUND
                                        || ClientProfile==XPVR_RB_CLIENT_PROFILE_TRANSCODE)? XTRUE : XFALSE;

        if(RbReferenceCount>0)
        {
            if(rec_clients > 0)
            {
                 XDEBUG_LOW_REPORT_4 (
                                0u,
                                "Since RB is also used by other client, clearing only playback part RB:%x no_of_rec_clients:%d ClientProfile:%d RbReferenceCount:%d",
                                rbHandle,
                                rec_clients,
                                ClientProfile,
                                RbReferenceCount);

                if(stat==X_OK)
                {
                    stat = RbGetDestination(rbHandle, &destLocator);
                }

                XDEBUG_LOW_REPORT_3(0u, "destLocator: Type:%x tag:%x context_id:%x",
                    destLocator.type,
                    destLocator.type.context.tag,
                    destLocator.type.context.context_id);

                /* Send RB stopped notification to engine */
                if (stat==X_OK)
                {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                event_data.rb_data.rb_handle = rbHandle;
                stat = XTV_Notify(E_PSC_EVENT_RB_STOPPED,&event_data);
#endif
                if(ClientProfile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                {
                    stat=XPVR_XCLIENT_NotifyEventByDestination(
                            E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,
                            XCONNECTION_INVALID,
                            E_REC_ERR_REASON_OKAY,
                            XCLIENT_ILLEGAL_ID,
                            &destLocator);

                XDEBUG_MILESTONE_3( 0u, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD prog_id:%d, xcon:%d stat:%d\n", rb_prog_id, recRbXconn, stat);
                }
            }
         }
        else
        {
                stat = RbGetCatalogHandle (rbHandle, &cat_handle);

                /*make sure the current event is not getting recorded; otherwise donot stop the record*/
                if((stat == X_OK) && (ReviewBuffer[UPPER_16(rbHandle)].catalogProgId != XPROGRAM_ID_ILLEGAL))
                {
                    handle_stat=XCATALOG_FindById (cat_handle,&prog_handle, ReviewBuffer[UPPER_16(rbHandle)].catalogProgId);

                    CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle, &is_save_rec);
                }
                if(is_save_rec == XTRUE)
                {
                    XDEBUG_LOW_REPORT_2(0u,"ProgId = %d,currently getting manually recorded stat:%d \n", ReviewBuffer[UPPER_16(rbHandle)].catalogProgId, stat);
                }
                else
                {
                    XDEBUG_LOW_REPORT_2(0u,"ProgId = %d, not getting manually recorded stat:%d \n", ReviewBuffer[UPPER_16(rbHandle)].catalogProgId, stat);

                    stat = RbStopRecord(rbHandle);

                    /* Reset the parameter */
                    if(stat==X_OK)
                    {
                        /*TODO:below funciton should be moved to the playback clearing part*/
                        stat = RbClrPlayRbHandle(rbHandle);
                    }

                }

                if(stat == X_OK)
                {
                    RBNotifyRBStoppedToClient(rbHandle, FALSE, XCONNECTION_INVALID);
                }
            }
        }
        else
        {
            stat=RB_GetRecordXcon(rbHandle, &recRbXconn);

            if(recRbXconn != XCONNECTION_INVALID)
            {
            /*lock catalog*/
            if (stat==X_OK)
            {
                stat = RbGetCatalogHandle (rbHandle, &cat_handle);
            }
            if (stat==X_OK)
            {
                cat_lock_stat=XCATALOG_Lock (cat_handle);
                stat=cat_lock_stat;
            }


            if (stat==X_OK)
                stat=RB_GetProgram(rbHandle, &rb_prog_id);

            XDEBUG_LOW_REPORT_2(0u,"Start ProgId = %d, stat = %d \n", rb_prog_id, stat);

			//if (stat==X_OK)
		        //stat=RB_GetRecordXcon(rbHandle,&recRbXconn);

            isStopforSplit = RbGetIsStopForSplit(rbHandle);

            if (stat==X_OK)
                stat=RbSetIsStopForSplit(rbHandle,XFALSE);

            ReviewBuffer[UPPER_16(rbHandle)].stopping_rb_handle=rbHandle;

            XDEBUG_LOW_REPORT_3 (0u, "rbHandle:%d recRbXconn:%d stat:%d", rbHandle, recRbXconn,stat );

            if (stat==X_OK)
                stat=RbSetIsStopping(rbHandle,XTRUE,recRbXconn);

            if (stat==X_OK)
                stat=RbSetIsStopInitiated(rbHandle,XTRUE);
            /* Cancel the Temp SFRB events */
            if (stat==X_OK)
                stat=RbCancelTempSFRBevents(rbHandle);

            if (stat==X_OK)
                stat = RbUnMarkEarlyEITEntries(rbHandle);

            if (stat==X_OK)
                stat=RbGetSRecAndStopOthersRB_Records(rbHandle, &recProgId, XFALSE);    //NEW_EIT

            XDEBUG_LOW_REPORT_2 (0u, "recProgId:%d stat:%d", recProgId, stat );

            if (stat==X_OK)
                stat=RB_GetProgram(rbHandle, &rb_prog_id);  /* can change by the RbGetSRecAndStopOthersRB_Records function */

            XDEBUG_LOW_REPORT_2 (0u, "rb_prog_id:%d stat:%d", rb_prog_id, stat );                                                       /* cases of early EIT or Pre Tune*/

            if (stat==X_OK && recProgId!=XPROGRAM_ID_ILLEGAL)
            {
                stat=Record_FindByProgram(recProgId, &recCurrHandle);
            }

            XDEBUG_LOW_REPORT_3 (0u, "recProgId:%d recCurrHandle:%d stat:%d", recProgId, recCurrHandle, stat );

            if (stat==X_OK && recCurrHandle!=RECORD_HANDLE_ILLEGAL)
            {
                stat=Record_GetState(recCurrHandle, &recState);

                if (stat==X_OK)
                {
                    switch (recState)
                    {
                        case E_RECORD_STATE_PRE_TUNE:
                            XDEBUG_LOW_REPORT_2(0u,"PreTune NextSaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                            break;
                        case E_RECORD_STATE_SGT:
                            XDEBUG_LOW_REPORT_2(0u,"SGT SaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                            break;
                        case E_RECORD_STATE_EGT:
                            XDEBUG_LOW_REPORT_2(0u,"EGT SaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                            break;
                        case E_RECORD_STATE_BODY:
                            XDEBUG_LOW_REPORT_2(0u,"Current SaveReviewBuffer=%d, stat = %d \n",recProgId,stat);
                            break;
                        default:
                            break;
                    }
                }

                if (stat==X_OK)
                    handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,recProgId);

                if ((handle_stat !=X_OK)&&(stat==X_OK))
                    stat=handle_stat;

                if (stat==X_OK)
                {
                    stat=RbFindFileName(rbHandle,file_name);
                }

                if (stat == X_OK)
                    stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

                if (stat == X_OK)
                    stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, rb_full_file_name);

                if (stat==X_OK)
                    stat=RB_GetPlayXcon(rbHandle,&playRbXconn);

                if (stat == X_OK)
                    stat=RbGetPlayFileName(rbHandle,play_file_name);

                if ((stat == X_OK) && (playRbXconn!=XCONNECTION_INVALID))
                    stat = RB_IsXconnActive(playRbXconn, &isActive);

                if (stat==X_OK)
                    stat=RbGetPrevProgramInfo (rbHandle,cat_handle,prog_handle,&bCanCutPrevEvent,&dPrevEnd );   //??? NEW_EIT should check

                if (stat==X_OK && bCanCutPrevEvent && dPrevEnd > 0 &&
                    ((strncmp((char *)file_name,(char *)play_file_name,XFILE_NAME_MAX_LEN)!=0) || isActive==XFALSE) )
                {
                    XDEBUG_LOW_REPORT_4(0u,"RB_SaveEvents file=%s, xcon=%d, cupPoint=%d, stat=%d \n",file_name,recRbXconn,dPrevEnd,stat);

                    XDEBUG_LOW_REPORT_1(0u, "RB_SaveEvents called from RB_Stop with current cut point as %d ", dPrevEnd );

                    stat=RB_SaveEvents (        rbHandle,
                                                file_name,
                                                recRbXconn ,
                                                dPrevEnd,
                                                XTRUE,
                                                XTRUE,
                                                XFALSE);

                    /* Get current programs body start */
                    stat = XCATALOG_GetPropNumber(
                                cat_handle,
                                prog_handle,
                                E_XCATALOG_PROP_SCHEDULED_START_OFFSET,
                                &body_start_time );

                    /* If body start is < previous event cut point, then current should go with body start */
                    if(stat==X_OK)
                    {
                        if(RB_IS_SAME_OFFSET(dPrevEnd,body_start_time))
                        {
                            XDEBUG_LOW_REPORT_2(0u,"PrevEvent End:%d BodySt %d start of current is Body", dPrevEnd, body_start_time );
                            stat = RbUpdateStartingPoint(cat_handle, recProgId, E_RECORD_STATE_BODY );
                        }
                        else
                        {
                            XDEBUG_LOW_REPORT_2(0u,"PrevEvent End:%d BodySt %d\n start of current is SGT", dPrevEnd, body_start_time );
                            /*stat = RbUpdateStartingPoint(cat_handle, recProgId, E_RECORD_STATE_SGT );*/
                        }
                    }
                }

                /* CQ690368: In case of rb stop due to disk full we do want to set the sfrb to false to shift current rec to BG */
                if ( stat == X_OK  && (playRbXconn==XCONNECTION_INVALID || isActive==XFALSE || isStopforSplit == XFALSE) )
                {
                    stat=CATALOG_SetIsReviewBuffer(cat_handle,prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);
                }

                XDEBUG_LOW_REPORT_3(0u,"file_name=%s, play_file_name=%s, stat = %d \n",file_name,play_file_name,stat);
                if ( (stat == X_OK) && (strncmp((char *)file_name,(char *)play_file_name,XFILE_NAME_MAX_LEN)!=0)
                        && (strncmp((char *)file_name,(char *)"",XFILE_NAME_MAX_LEN)!=0) )
                {
                    stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &is_file_exist);
                    if(stat == X_OK && is_file_exist==XTRUE)
                    {
                        stat=PANEL_ResetMetaDataTimeBase(rb_full_file_name,(XULONG *)&TimeBaseOffset);

                        XDEBUG_LOW_REPORT_3(0u,"ResetMetaDataTimeBase file_name=%s, TimeBaseOffset=%d, stat = %d \n",rb_full_file_name,TimeBaseOffset,stat);
#ifdef XTVSER_FEATURE_XADS
                        if (stat == X_OK)
                        {
                            strncpy ((char *)dsm_filename.file_name, (char *)file_name, PSC_MAX_FILE_NAME);

                            stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_RESET_TIMEBASE,
                                                    (DSM_Connection_Id)(recRbXconn),
                                                    &dsm_filename,
                                                    &dsm_filename,
                                                    (unsigned long)(TimeBaseOffset),
                                                    (unsigned long)(XDURATION_NULL));


                            XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyRBFileModify called for RB DSM_EVENT_TYPE_RB_FILE_RESET_TIMEBASE xconn:%d, cut:%d",
                                    recRbXconn, TimeBaseOffset);

                        }
#endif
                        if (stat == X_OK)
                        {
                            stat = RbSetEventPositionValues (recRbXconn,cat_handle,prog_handle,TimeBaseOffset);
                        }
                        else
                        {
                            XDEBUG_ERROR_2(0u,"ResetMetaDataTimeBase FAILED!!!!! file_name=%s, stat = %d \n",file_name,stat);
                            TimeBaseOffset = 0;
                            stat = X_OK;
                        }
                    } else if (stat!=X_OK)
                        stat=X_OK;          //case there is no file
                }

                if (stat == X_OK)
                    stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);

                if (stat == X_OK)
                    stat=RbDeleteFiles(rbHandle);

                if (stat == X_OK)
                    stat=RB_GetPlayXcon(rbHandle,&playRbXconn);

                if (stat == X_OK)
                    stat=RB_IsXconnActive(playRbXconn, &isActive);

                if ( stat == X_OK  && playRbXconn != XCONNECTION_INVALID && isActive == XTRUE )
                {
                    stat=RbClrRecordRbHandle(rbHandle);

                    if (stat == X_OK)
                        stat= RbReleaseRcmTuner(rbHandle);
                }
                else if (stat == X_OK)
                {
                    stat = RbClrRbJob(rbHandle);

                    if (stat == X_OK)
                        stat=RbCleanCatalog(rbHandle,XPROGRAM_ID_ILLEGAL);

                    if (stat == X_OK)
                        stat=RbClrRbHandle(rbHandle);

                    if(stat==X_OK)
                    {
                        stat = XTV_Notify(E_PSC_EVENT_RB_CLEANED_UP, &event_data);
                    }


                    MIL_LOG_3(
                        stat,
                        STOPPED_RB__PROG_ID_d_REC_XCON_d_PLAY_XCON_d,
                        rb_prog_id,
                        recRbXconn,
                        playRbXconn);

                }

                if (stat==X_OK && recState==E_RECORD_STATE_PRE_TUNE)
                {
                    stat=Record_Stop(recCurrHandle,XTRUE);
                    XDEBUG_LOW_REPORT_2(0u,"Cancel Pre Tune next recording prog=%d, stat = %d \n",recProgId,stat);
                    ASSERT_STAT
                }

                if (stat==X_OK)
                {
                    stat=RbDeleteReviewBufferItems(rbHandle);
                }

                /*send application message*/
                if (stat==X_OK)
                    stat=RB_GetDestination(rbHandle, &destLocator);

                if (stat==X_OK)
                {
                    if(ClientProfile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                    {
                        XDEBUG_LOW_REPORT_1 (
                                    0u,
                                    "Going to notify the stop RBto native client for  RB:%d",
                                    rbHandle );

                        if(stat==X_OK)
                        {
                            stat = RbGetDestination(rbHandle, &destLocator);
                        }

                        /* Send RB stopped notification to engine */
                        if (stat==X_OK)
                        {
                            stat=XPVR_XCLIENT_NotifyEventByDestination(
                                    E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,
                                    recRbXconn,
                                    E_REC_ERR_REASON_OKAY,
                                    XCLIENT_ILLEGAL_ID,
                                    &destLocator);

                            XDEBUG_MILESTONE_3( 0u, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD prog_id:%d, xcon:%d stat:%d\n", rb_prog_id, recRbXconn, stat);
                        }
                        /* Reset the parameter */
                        if(stat==X_OK)
                        {
                            stat = RbClrPlayRbHandle(rbHandle);
                        }

                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_1 (
                                    0u,
                                    "Since companion device also using the same RB, just clearing only the playback part. RB:%d",
                                    rbHandle );

                        if(stat==X_OK)
                        {
                            stat = RbGetDestination(rbHandle, &destLocator);
                        }

                        event_data.rb_data.rb_handle = rbHandle;

                        XTV_Notify(E_PSC_EVENT_RB_STOPPED,&event_data);

                        XDEBUG_LOW_REPORT_1 ( 0u, "notifying E_PSC_EVENT_RB_STOPPED %d to PVR", rbHandle );

                        /* Reset the parameter */
                        if(stat==X_OK)
                        {
                            stat = RbClrPlayRbHandle(rbHandle);
                        }
                    }
                    XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD prog_id:%d, xcon:%d \n", rb_prog_id, recRbXconn);
                }

                /*free program handle*/
                if (handle_stat==X_OK)
                    handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);

                if ((handle_stat !=X_OK)&&(stat==X_OK))
                    stat=handle_stat;

                ASSERT_STAT
            }
                else
                {
                    /*should clear rb handle irrespective of current recording handle*/
                    stat = RbClrPlayRbHandle(rbHandle);
                }

#ifdef XDEBUG_MILESTONES
            /* If the recording is not found, the stop request is considered successful. */
            if (record_stat == RECORD_ERR_NOT_FOUND)
                milestone_stat = 0;
            else
                milestone_stat = stat;
            MIL_LOG_3(
                milestone_stat,
                STOP_RB_REQUEST__PROG_ID_d_REC_XCON_d_PLAY_XCON_d,
                rb_prog_id, recRbXconn, playRbXconn);
#endif

            /* This check should really use "record_stat", not "stat". */
            if (stat != X_OK)
            {
                stat = RbSetIsStopping(rbHandle, XFALSE, XCONNECTION_INVALID);
            }
            else
            {
                MIL_LOG_3(
                    0,
                    STOPPED_RB__PROG_ID_d_REC_XCON_d_PLAY_XCON_d,
                    rb_prog_id,
                    recRbXconn,
                    playRbXconn);
            }

            /* unlock catalog */
            if (cat_lock_stat == X_OK)
                cat_lock_stat = XCATALOG_Unlock (cat_handle);

            if ((cat_lock_stat != X_OK) && (stat == X_OK))
                stat = cat_lock_stat;
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"Record has been alreayd stopped = %d \n",stat);
                RBNotifyRBStoppedToClient(rbHandle, FALSE, XCONNECTION_INVALID);
            }
        }
    }


    if(rbHandle != RB_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_0(0u,"RbUpdateForeGroundProperty");

        RbUpdateForeGroundProperty(rbHandle, XTRUE);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"rbHandle=RB_HANDLE_ILLEGAL!!");
    }

    XDEBUG_LOW_REPORT_1(0u," - End stat = %d \n",stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }
    if (stat == X_OK)
    {
        XDEBUG_MILESTONE_3( 0u, "rb stopped prog_id:%d, xcon:%d, stat:%d", rb_prog_id, recRbXconn, stat);
    }
    else
    {
        XDEBUG_MILESTONE_1( 0u, "rb stopped stat:%d", stat);
    }
    ASSERT_STAT

    return RB_STAT(stat);
}

PRVFUNC XSTATUS RbUpdateForeGroundProperty(_in_ RB_HANDLE rbHandle, XBOOL isRBStop)
{
    XDEBUG_DEFINE_FUNC("RbUpdateForeGroundProperty")

    XSTATUS stat = X_ERROR;
    XBOOL isForeground = XFALSE;
    XBOOL isCompare = XFALSE;
    XULONG rbIndex = 0;
    XULONG instanceIndex = 0;
    int j = 0;

    XDEBUG_LOW_REPORT_2 (0u,"Called RbUpdateForeGroundProperty RB handle : %d, isRBStop:%d", rbHandle, isRBStop);

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }
    else
    {
        RbConvertHandleToIndex(rbHandle, &rbIndex, &instanceIndex );
        XDEBUG_ERROR_3(0u,"rbHandle:%x rbIndex:%d instanceIndex:%d\n",rbHandle,rbIndex,instanceIndex);

        ReviewBuffer[rbIndex].rb_playback_instance[instanceIndex].isStoppingRB = XTRUE;

        for(j = 0; j < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS ; j++ )
        {
            /* Condition added to avoid client profile of current play back instance
            it shall be checked only if API is called from RB_Start and for RB_Stop current index client profile
            shall not be checked as it will be updated on notification*/
            isCompare = ((isRBStop == XTRUE) && (j == instanceIndex )) ? XFALSE: XTRUE;
            XDEBUG_ERROR_3(0u,"instance:%d isCompare:%d ClientProfile:%d\n",j, isCompare,ReviewBuffer[rbIndex].rb_playback_instance[j].ClientProfile);

            if ((isCompare == XTRUE)
                && (IS_FOREGROUND_CLIENT(ReviewBuffer[rbIndex].rb_playback_instance[j].ClientProfile)))
            {
                isForeground = XTRUE;
                XDEBUG_LOW_REPORT_2 (0u,"Setting Foreground to XTRUE, j:%d, ClientProfile: %d", j, ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[j].ClientProfile);
                break;
            }
        }

        if(ReviewBuffer[rbIndex].pscRcmJobHandle != PSC_RCM_JOB_HANDLE_ILLEGAL)
        {
            stat = PSC_RCM_SetForeground(ReviewBuffer[rbIndex].pscRcmJobHandle, isForeground);

            XDEBUG_LOW_REPORT_3 (0u,"called PSC_RCM_SetForeground  xstatus:%ld, is_foreground:%d, pscRcmJobHandle: %ld", stat, isForeground, ReviewBuffer[UPPER_16(rbHandle)].pscRcmJobHandle);
        }
        else
        {
           XDEBUG_LOW_REPORT_0 (0u,"PSC_RCM_JOB_HANDLE_ILLEGAL!");
        }
    }

    XDEBUG_LOW_REPORT_1 (0u,"Return xstatus:%ld, ", stat);
    return stat;
}

/*----------------------------------------------------------------------------
During early EIT scenarios, there might be a case where EIT comes way too early like 10 mins early.
In that case the next event will be added to catalog by RbAddNextItem & scheduler will
schedule it to start at event start time. Now before the event could actually start recording by record module,
if channel change is done & RB stop invoked , then such an event iff is SFRB  needs to be marked as
non SFRB so that it continues as background recording. Below API marks such an event as non SFRB
Example:
EVENT "A" schedule is 10:00 - 10:30
But EIT for event "A "comes at 9:50. So RbAddNextItem adds the event to RB catalog
& scheduler will schedule event to recoding for 9:57 (if SGT =0). Now between 9:50 to 9:57
is we do a channel change & RB_stop is invoked ,then such an event iff is SFRB  we have to mark as non SFRB
so that it continues in background
*/

PRVFUNC XSTATUS RbUnMarkEarlyEITEntries(_in_ RB_HANDLE rbHandle)            /*ENABLE_RB_SHARING*/
{
    XDEBUG_DEFINE_FUNC("RbUnMarkEarlyEITEntries")


    XCATHANDLE          cat_handle;
    XPROGHANDLE         prog_handle;
    XSTATUS             handle_stat=X_ERROR;/*program handle status*/
    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;
    XULONG              size=0;
    XULONG              i=0;
    XBOOL               is_SaveRB = XFALSE;
    E_INTERNAL_REC      rec_stat = E_INTERNAL_REC_NONE;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#if 0
    XTIME       start_time = XTIME_NULL;        /*program start time*/
    XTIME               current_time = XTIME_NULL;
#endif
    XBOOL           is_TempsaveRB = XFALSE;

    if (stat == X_OK)
        stat = RB_GetRBCatalog(rbHandle, &cat_handle);

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat==X_OK)
        stat=XCATALOG_GetNumItems(cat_handle,&size);

    XDEBUG_LOW_REPORT_1(0u,"No:of RB items %d ",size);


    for ( i=0;i<size;i++) {

        if (stat==X_OK) {
            handle_stat=XCATALOG_GetItem(cat_handle,&prog_handle,i);
            stat=handle_stat;
        }

        if(stat == X_OK)
            stat = CATALOG_IsSaveRequestFromRB (cat_handle,prog_handle, &is_SaveRB);

        if (stat == X_OK)
            stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
            XDEBUG_LOW_REPORT_2(0u,"prog_id %d is_SFRB %d ",prog_id,is_SaveRB);

        if((stat == X_OK) && (is_SaveRB == XTRUE)){
            stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *)&rec_stat);

            XDEBUG_LOW_REPORT_2(0u,"prog_id %d rec_stat %d ",prog_id,rec_stat);
            if((stat == X_OK) && (rec_stat == E_INTERNAL_REC_TO_RECORD)){
                /*TO DO: Might have to check for record trigger time than event start time*/
                 /*stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,  E_XCATALOG_PROP_START_TIME,(XULONG *) & (start_time.time));
                 start_time.milli = 0;
                 if (stat == X_OK)
                    stat=TDATE_GetCurrent(&current_time);
                 XDEBUG_LOW_REPORT_2(0u,"current time %d start time %d ",current_time.time,start_time.time);


                 if((stat == X_OK) && (TDATE_Compare (current_time,start_time) < 0)){
                 */
                    XDEBUG_LOW_REPORT_1(0u,"Unsetting RB properties for early EIT prog_id %d ",prog_id);

                    if (stat==X_OK)
                        stat=CATALOG_IsTempSRBInternal (cat_handle,prog_handle,&is_TempsaveRB);

                    if (stat==X_OK && is_TempsaveRB==XTRUE){
                        stat=RB_ClearSaveItem(cat_handle,prog_handle);
                        XDEBUG_LOW_REPORT_0(0u,"TEMP_SFRB");
                    }
                    else{
                        stat=CATALOG_SetIsReviewBuffer(cat_handle,prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);
                    }
                /*
                 }
                 */
            }
        }

            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            if (handle_stat != X_OK && stat == X_OK)
                stat = handle_stat;

    }


    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat=cat_lock_stat;

    return stat;

}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetSRecAndStopOthersRB_Records(   _in_ RB_HANDLE      rbHandle,       /*ENABLE_RB_SHARING*/
                                                    _out_ XPROGRAM_ID   *recProgId,
                                                    _in_  XBOOL isSplit) {
/*!<
  \Description: Stop all recordings running in the given RB xconnection, other than the onlyone forground recordings. But in
                case of split scenario stop all recordings.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetSRecAndStopOthersRB_Records")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         handle_stat=X_ERROR;/*program handle status*/
    XSTATUS         lock_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    XPROGRAM_ID     saveProgId[RECORD_MAX_HANDLES_NUM];
    RECORD_HANDLE   recHandlesTmp[RECORD_MAX_HANDLES_NUM];
    RECORD_HANDLE   recCurrHandleRB=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   recCurrHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   recTmHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   recCurrHandle2=RECORD_HANDLE_ILLEGAL;
    RECORD_STATE    recState=E_RECORD_STATE_UNDEF;
    XPROGRAM_ID     recCurrProgId=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     rbProgId=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     FG_ProgId=XPROGRAM_ID_ILLEGAL;
    //XPROGRAM_ID       Save_ProgId=XPROGRAM_ID_ILLEGAL;
    XCONNECTION     xconn=XCONNECTION_INVALID;
    XBOOL           is_SavingRB=XFALSE;
    XBOOL           is_RB=XFALSE;
    XBOOL           is_savedRB=XFALSE;
    XLONG           timeDiff=0;
    XLONG           timeDiffTm=0;
    int             i = 0;
    int             j = 0;
    XULONG          num=0;
    XULONG          numSaved=0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }
    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
        recHandles[i] = RECORD_HANDLE_ILLEGAL;
        recHandlesTmp[i] = RECORD_HANDLE_ILLEGAL;
    }/*for loop*/

    if (stat==X_OK)
        stat=RB_GetRecordXcon(rbHandle,&xconn);

    if (stat==X_OK)
        stat=RbGetCurrentSFRB(rbHandle, &FG_ProgId);

    if (stat==X_OK)
        stat=RB_GetProgram(rbHandle,&rbProgId);

    XDEBUG_LOW_REPORT_3(0u,"Fg_ProgId=%d, rbProgId=%d, stat = %d \n", FG_ProgId, rbProgId, stat);

    if (stat==X_OK)
        recCurrProgId = rbProgId;

    if (stat==X_OK && recCurrProgId!=XPROGRAM_ID_ILLEGAL)
    {
        stat=Record_FindByProgram(recCurrProgId,&recCurrHandle);
        if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle 1 not found \n");stat=X_OK;}

        if (stat==X_OK && xconn!=XCONNECTION_INVALID && recCurrHandle==RECORD_HANDLE_ILLEGAL){
            stat = RbFindLastRecordByXcon(rbHandle, xconn, &recCurrHandle);
            if (stat==X_OK)
                stat=Record_GetProgram(recCurrHandle,&rbProgId);
            if (stat==X_OK)
                stat=RB_SetProgram(rbHandle,rbProgId);

            XDEBUG_LOW_REPORT_2(0u,"Set new RB prog ID cause there is no record for the last one progId=%d, stat = %d \n", rbProgId, stat);
        }

        if (stat==X_OK)
            recCurrHandleRB = recCurrHandle;

        XDEBUG_LOW_REPORT_2 (0u, "recCurrHandleRB:%d recCurrHandle:%d", recCurrHandleRB, recCurrHandle );

        if (stat==X_OK && recCurrHandle!=RECORD_HANDLE_ILLEGAL)
        {
            stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM,recHandlesTmp,&num);
            for (i = 0; (stat == X_OK) && (i < (int)(num)); i++) { /* for each record connection */
                if (stat==X_OK)
                    stat=RbRecordFindByXcon(rbHandle,xconn,recCurrHandle,&recCurrHandle2);

                XDEBUG_LOW_REPORT_2 (0u, "recCurrHandle:%d recCurrHandle2:%d", recCurrHandle, recCurrHandle2 );


                /* search whether the handle isn't already stored - if it is, that means we got to the end of the loop */
                if (stat == X_OK)
                {
                    for (j=0; j<i; j++)
                    {
                        if (recCurrHandle2 == recHandles[j]) {
                            recCurrHandle2 = RECORD_HANDLE_ILLEGAL;
                            break;
                        }
                    }
                }

                XDEBUG_LOW_REPORT_2 (0u, "recCurrHandle:%d recCurrHandle2:%d", recCurrHandle, recCurrHandle2 );

                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle 2 not found \n");stat=X_OK;}
                if (stat==X_OK && recCurrHandle2!=RECORD_HANDLE_ILLEGAL && recCurrHandle2!=recCurrHandleRB){
                    recHandles[i] = recCurrHandle2;
                    recCurrHandle = recCurrHandle2;
                    recCurrHandle2=RECORD_HANDLE_ILLEGAL;
                }
                else{
                    recHandles[i] = recCurrHandleRB;
                    break;
                }
            }/*for loop*/
        }

        for (i = 0; (stat == X_OK) && (i < (int)(num)) && (recHandles[i] != RECORD_HANDLE_ILLEGAL); i++)
        {
            XDEBUG_LOW_REPORT_2 (0u, "i:%d recHandles[i]:%d", i, recHandles[i] );
            /* for each record connection */
            if (stat==X_OK)
                recCurrHandle = recHandles[i];

            if (stat==X_OK)
                stat=RbIsRecordRB(rbHandle,recCurrHandle,&is_RB,&is_SavingRB);

            if (stat==X_OK)
                stat=Record_GetProgram(recCurrHandle,&recCurrProgId);
            if (stat==X_OK)
                stat=Record_GetState(recCurrHandle,&recState);
            if(isSplit == XTRUE)
            {
                XDEBUG_LOW_REPORT_2(0u,"regular Stop Rec 1 progId=%d, stat = %d \n",recCurrProgId, stat);
                if (stat==X_OK)
                {
                    stat=Record_Stop(recCurrHandle,XFALSE);
                }
            }
            else if (stat==X_OK && is_SavingRB==XFALSE && FG_ProgId!=recCurrProgId){
                /*Stop Record of events which are not the highest FG */

                if (stat==X_OK && recCurrHandle!=RECORD_HANDLE_ILLEGAL){
                    stat=RbCompareRecordsByTime(rbHandle, recCurrHandleRB, recCurrHandle,&timeDiff);
                    XDEBUG_LOW_REPORT_4(0u,"progId=%d, recState=%d, timeDiff=%d, stat = %d \n",recCurrProgId, recState, timeDiff, stat);

                    if (stat==X_OK){
           if ( (recState == E_RECORD_STATE_PRE_TUNE) && (timeDiff < 0) ) {
                            /* Cancel event record which is in pre Tune and is aAfter the current RB event */
                            /* RB flag is need to be clear */

                            XDEBUG_LOW_REPORT_2(0u,"regular Cancel Rec 1 progId=%d, stat = %d \n",recCurrProgId, stat);

                            /*if (stat==X_OK)
                                stat=RB_SetProgram(rbHandle,FG_ProgId);*/

                            if (stat==X_OK)
                                stat=Record_Stop(recCurrHandle,XTRUE);

                            /*find program*/
                            if (stat==X_OK)
                                handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,recCurrProgId);
                            if ((handle_stat!=X_OK)&&(stat==X_OK))
                                stat=handle_stat;

                            if (stat==X_OK)
                                stat=CATALOG_SetIsReviewBuffer(cat_handle,prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);

                            XDEBUG_LOW_REPORT_3(0u,"clean RB flag  progId=%d, prog_handle=%, stat = %d \n",recCurrProgId, prog_handle, stat);

                            /*free program handle*/
                            if (handle_stat==X_OK)
                                handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
                            if ((handle_stat!=X_OK)&&(stat==X_OK))
                                stat=handle_stat;
                        }
            else { /* Stop the recording in all other cases(i.e.,if timeDiff >= 0 || recState != E_RECORD_STATE_PRE_TUNE */
                            timeDiffTm = 0;
                            if (stat==X_OK && FG_ProgId != XPROGRAM_ID_ILLEGAL){
                                stat=Record_FindByProgram(FG_ProgId,&recTmHandle);
                                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
                                if (stat==X_OK && recTmHandle!=RECORD_HANDLE_ILLEGAL)
                                    stat=RbCompareRecordsByTime(rbHandle, recTmHandle, recCurrHandle,&timeDiffTm);
                            }

                            /* Stop event record which is not in pre Tune and is before the current RB event */
                            XDEBUG_LOW_REPORT_2(0u,"regular Stop Rec 1 progId=%d, stat = %d \n",recCurrProgId, stat);
                            if (stat==X_OK)
                                stat=Record_Stop(recCurrHandle,XFALSE);

                            if (stat==X_OK && FG_ProgId != XPROGRAM_ID_ILLEGAL && timeDiffTm < 0){
                                /* In case of event is after current recording and it is not the FG_ProgId should clear Save from rb flag */
                                /*find program*/
                                if (stat==X_OK)
                                    handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,recCurrProgId);
                                if ((handle_stat!=X_OK)&&(stat==X_OK))
                                    stat=handle_stat;

                                if (stat==X_OK){
                                    stat=CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,prog_handle,&is_savedRB);
                                }

                                if (stat==X_OK && is_savedRB==XTRUE){
                                    stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,(XULONG) 0,XTRUE);

                                    if (stat==X_OK)
                                        stat=CATALOG_SetFailedEvent(cat_handle,prog_handle,E_XREC_ERR_FILE_CHOP, E_XREC_REASON_POLICY_OVERRIDE);
                                    if (stat == X_OK)
                                        stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME,   (XUCHAR *)"", XTRUE);

                                    if (stat==X_OK)
                                        stat=CATALOG_SetIsReviewBuffer(cat_handle,prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);

                                    XDEBUG_LOW_REPORT_3(0u,"Set to fail progId=%d, prog_handle=%d, stat = %d \n",recCurrProgId, prog_handle, stat);
                                }

                                /*free program handle*/
                                if (handle_stat==X_OK)
                                    handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
                                if ((handle_stat!=X_OK)&&(stat==X_OK))
                                    stat=handle_stat;
                            }

                        }

                        ASSERT_STAT
                    }
                }
            }
            else if (stat==X_OK && is_SavingRB==XTRUE && FG_ProgId!=recCurrProgId){
                saveProgId [numSaved] = recCurrProgId;
                numSaved ++;
                XDEBUG_LOW_REPORT_3(0u,"progId:%d, numSaved=%d, stat = %d \n",recCurrProgId, numSaved, stat);
                /*Save_ProgId = recCurrProgId; */
                /* XDEBUG_LOW_REPORT_2(0u,"Save_ProgId=%d, stat = %d \n", Save_ProgId, stat); */
            }
        }
    }

    if (stat==X_OK) {
        recCurrHandle = RECORD_HANDLE_ILLEGAL;
        recCurrHandle2 = RECORD_HANDLE_ILLEGAL;
    }

    XDEBUG_LOW_REPORT_2 (0u, "stat:%d ", stat, numSaved );

    for (i = 0; (stat == X_OK) && (i < (int)(numSaved)); i++)
    { /* for each record connection */
        /* The FG currently recording should stay, If the saved is prior to the FG so stop recording,
        If the saved is after to the TM so cancel recording */
        if (stat==X_OK && FG_ProgId!=XPROGRAM_ID_ILLEGAL && saveProgId [i]!=XPROGRAM_ID_ILLEGAL){
            if (stat==X_OK)
                stat=Record_FindByProgram(saveProgId [i],&recCurrHandle);
            if (stat==X_OK)
                stat=Record_FindByProgram(FG_ProgId,&recCurrHandle2);
        }
        if (stat==X_OK && recCurrHandle!=RECORD_HANDLE_ILLEGAL && recCurrHandle2!=RECORD_HANDLE_ILLEGAL){
            /* In case we are handling two events - one in TM and other is SRB */
            /* we should check which event to stop/cancel */

            stat=RbCompareRecordsByTime(rbHandle, recCurrHandle,recCurrHandle2,&timeDiff);
            if (stat==X_OK && timeDiff < 0){
                stat=Record_Stop(recCurrHandle,XFALSE);
                XDEBUG_LOW_REPORT_2(0u,"regular Stop Rec 2 progId=%d, stat = %d \n",saveProgId [i], stat);
            }
            else if (stat==X_OK && timeDiff >= 0){
                stat=RB_SetProgram(rbHandle,FG_ProgId);
                if (stat==X_OK)
                    stat=Record_Stop(recCurrHandle,XTRUE);

                XDEBUG_LOW_REPORT_2(0u,"regular Cancel Rec 2 progId=%d, stat = %d \n",saveProgId [i], stat);

                /*find program*/
                if (stat==X_OK)
                    handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,saveProgId [i]);
                if ((handle_stat!=X_OK)&&(stat==X_OK))
                    stat=handle_stat;

                if (stat==X_OK)
                    stat=CATALOG_SetIsReviewBuffer(cat_handle,prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);

                XDEBUG_LOW_REPORT_3(0u,"clean RB flag  progId=%d, prog_handle=%, stat = %d \n",saveProgId [i], prog_handle, stat);

                /*free program handle*/
                if (handle_stat==X_OK)
                    handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
                if ((handle_stat!=X_OK)&&(stat==X_OK))
                    stat=handle_stat;
            }
        }
    }

    if (stat==X_OK)
        *recProgId = FG_ProgId;

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_Play(
#ifdef    XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                            _in_ XLOCATOR          *pSrc,
#endif
                            _in_ RB_HANDLE          rbHandle,           /* ENABLE_RB_SHARING - Not applicable for live streaming, should do the same for live streaming module */
                            _in_ XLOCATOR           *pDest,
                            _in_ XLONG              speed,
                            _in_ XPOSITION_OFFSET   origin,
                            _in_ XDURATION          position_in_ms
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                            ,_in_ XDURATION         user_last_viewed_position_in_ms
                            ,_in_ XDURATION          end_position,
                            _in_ XBOOL              is_playback_of_content_from_rb
#endif
                             )
{
    XDEBUG_DEFINE_FUNC("RB_Play")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         handle_stat=X_ERROR;/*program handle status*/
    XSTATUS         lock_stat=X_ERROR;

    XCATHANDLE      cat_handle;
    XPROGHANDLE prog_handle;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    PPLAY_HANDLE     playHandle=PPLAY_HANDLE_ILLEGAL;
    XCONNECTION     playXconn=XCONNECTION_INVALID;
    XUCHAR          fileName [XFILE_NAME_MAX_LEN] = "";
    XCONNID         rbStopRecXconnId = E_XCONNID_UNDEF;
    XBOOL           IsInStopRB_Process = XFALSE;
    XUCHAR          dest_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XUCHAR          src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XLOCATOR_EVENT  srcLocator;
    XLOCATOR        dest;
    PBAG_HANDLE     pbag_handle = PBAG_HANDLE_ILLEGAL;
    XSTATUS         pbag_stat = X_OK;
    XTIME           current_time;
    XLOCATOR_EVENT  eventRef;

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    TYPE2STR_Xlocator( pDest, dest_xloc_str );

    XDEBUG_LOW_REPORT_3 ( 0u, "stat:%d rbHandle:%d dest:%s", stat, rbHandle, dest_xloc_str );

    if (stat==X_OK)
    {
        stat = RB_GetRBCatalog (rbHandle, &cat_handle);
    }

    if (stat == X_OK)
    {
        lock_stat = XCATALOG_Lock(cat_handle);
        stat = lock_stat;
    }

    /* search for the RB object */
    if (stat == X_OK)
    {
        stat = RB_GetSource(rbHandle, &srcLocator);
    }
    TYPE2STR_Xlocator ((XLOCATOR*)&srcLocator, src_xloc_str);

    XDEBUG_LOW_REPORT_3 (0u, "stat:%d rbHandle:%d src:%s", stat, rbHandle, src_xloc_str );

    /* Get the destination */
    if (stat == X_OK)
    {
        stat = RB_GetDestination(rbHandle, &dest);
    }

    TYPE2STR_Xlocator( &dest, dest_xloc_str );

    XDEBUG_LOW_REPORT_3 ( 0u, "stat:%d rbHandle:%d current destination:%s", stat, rbHandle, dest_xloc_str );


    if (stat == X_OK)
        IsInStopRB_Process = RB_IsStopping(rbHandle, &rbStopRecXconnId);

    if ((stat == X_OK) && (IsInStopRB_Process == XTRUE))
        stat = RB_ERR_CANT_PLAY;

    /*if (stat == X_OK)
        //stat = RB_GetProgram(rbHandle, &prog_id);*/

    if (stat==X_OK)
    {
        stat=RbMakeEventLocator(pSrc, &eventRef);
    }

    if (stat == X_OK)
    {
       stat=TDATE_GetCurrent(&current_time);
    }
    if(stat == X_OK)
    {
       handle_stat = XCATALOG_FindByRef(cat_handle, &prog_handle, &eventRef, &current_time);
    }
    if ((handle_stat != X_OK) && (stat == X_OK))
    {
       stat=handle_stat;
    }
    if(stat == X_OK)
    {
       stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "stat:%d current_rb_prog_id:%d prog_handle:%d", stat, prog_id, prog_handle );

    /*find program*/
   /* if (stat == X_OK)
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat=handle_stat;*/

    XDEBUG_LOW_REPORT_3 (0u, "ProgramID of RB :%d stat:%d user_last_viewed_position_in_ms:%d", prog_id, stat,user_last_viewed_position_in_ms );

    if (stat == X_OK && (CATALOG_IsReviewBuffer(cat_handle,prog_handle)))
    {
        if (stat == X_OK)
        {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            pbag_stat = Play_Pbag_CreateFullPbag(
                                &pbag_handle,
                                speed,
                                origin,
                                position_in_ms,
                                user_last_viewed_position_in_ms,
                                end_position,
                                XFALSE,
                                E_XLED_MODE_NORMAL,
                                XSTOP_MODE_DEFAULT,
                                rbHandle,
                                is_playback_of_content_from_rb );
#else
            pbag_stat = Play_Pbag_CreateFullPbag(
                                &pbag_handle,
                                speed,
                                origin,
                                position_in_ms,
                                XFALSE,
                                E_XLED_MODE_NORMAL,
                                XSTOP_MODE_DEFAULT );
#endif
            stat = pbag_stat;
        }

        XDEBUG_LOW_REPORT_1 (0u, "Before starting playback stat:%d", stat );

        if (stat == X_OK)
        {
            stat = Play_Start(prog_id, pDest, pbag_handle, XTRUE, &playHandle);
            XDEBUG_LOW_REPORT_2 (0u, "stat:%d starting playback of prog:%d", stat, prog_id );
            if (stat != PLAY_ERR_PARAM_ERROR)
                ASSERT_STAT
        }

        if (pbag_stat == X_OK)
            pbag_stat = Play_Pbag_Destroy(pbag_handle);
        if (stat == X_OK)
            stat = Play_GetXcon(playHandle, &playXconn);
        if (stat == X_OK)
            stat = Play_GetFileName(playHandle, fileName);

        XDEBUG_LOW_REPORT_3 ( 0u, "play xcon:%d play file name:%s stat:%d", playXconn, fileName, stat );

        if (stat == X_OK)
            stat = RbSetPlayParams(rbHandle, playXconn, playHandle);
        if (stat == X_OK)
            stat = RbSetPlayFileName(rbHandle, (XUCHAR*)fileName);
        if ((pbag_stat != X_OK) && (stat == X_OK))
            stat = pbag_stat;
    }


    /*free program handle*/
    if (handle_stat == X_OK)
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    XDEBUG_LOW_REPORT_5(0u,"playXconn:%d,prog_id:%d,speed:%d,position:%d,user_last_viewed_position_in_ms:%d\n",playXconn,prog_id,speed,position_in_ms,user_last_viewed_position_in_ms);

    if (lock_stat == X_OK)
    {
        lock_stat = XCATALOG_Unlock(cat_handle);
    }

    if (stat == X_OK)
    {
        stat = lock_stat;
    }

#ifdef XDEBUG_FLD_COMPILE_LEVEL
    if (stat == X_OK) {

        XDEBUG_MILESTONE_8( 0u, "RB Playback Started:pid:%d, speed:%d, offset:%d, user_last_viewed_position_in_ms:%d origin:%d, xcon:%d, dest:%s, stat:0x%x \n",
            prog_id, speed, position_in_ms, user_last_viewed_position_in_ms,origin, playXconn, dest_xloc_str, stat);
    }
    else {
        XDEBUG_MILESTONE_4( 0u, "RB Playback Started:pid:%d, speed:%d, offset:%d, stat:0x%x\n",prog_id,speed,position_in_ms,stat);
    }
#endif

#ifdef XDEBUG_MILESTONES
    TYPE2STR_Xlocator( pDest, dest_xloc_str );
    MIL_LOG_6(
        stat,
        RB_PLAY__PROG_ID_d_PLAY_XCON_d_DEST_s_SPEED_d_ORIGIN_d_OFFSET_IN_MS_d,
        prog_id, playXconn, dest_xloc_str, speed, origin, position_in_ms);
#endif
    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    if (stat!=RB_ERR_CANT_PLAY && stat!=PLAY_ERR_PARAM_ERROR)
        ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetNumSaveItems( _in_ RB_HANDLE          rbHandle,
                                    _out_ int32_t           *pNum_SFRB_items,
                                    _out_ int32_t           *pNum_RB_items)
{
    XDEBUG_DEFINE_FUNC("RB_GetNumSaveItems")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat = X_ERROR;
    XSTATUS         handle_stat = X_ERROR;
    XULONG          i=0;        /*pvr_index of connection*/
    XUCHAR          recFileName[XFILE_NAME_MAX_LEN] = "";
    XUCHAR          playFileName[XFILE_NAME_MAX_LEN] = "";
    XUCHAR          ItemFileName [XFILE_NAME_MAX_LEN] = "";
    XBOOL           is_saveRB = XFALSE;
    XBOOL           is_RB = XFALSE;
    XBOOL           is_CatSaveRB = XFALSE;
    XULONG          catalog_size ;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle ;
    PPLAY_HANDLE    playHandle=PPLAY_HANDLE_ILLEGAL;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE playHttpHandle=PLAYHTTP_HANDLE_ILLEGAL;
#endif
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    XCONNECTION     playXconn=XCONNECTION_INVALID;
    XCONNECTION     recXconn=XCONNECTION_INVALID;
    PANEL_XCON_TYPE xconnType=PANEL_XCON_TYPE_UNDEFINED;

    *pNum_SFRB_items = 0;
    *pNum_RB_items = 0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat == X_OK) {
        stat = RB_GetRBCatalog (rbHandle, &cat_handle );
    }

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        stat=RB_GetPlayXcon(rbHandle,&playXconn);
    }

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        stat=RB_GetRecordXcon(rbHandle,&recXconn);
    }

    if (stat==X_OK && playXconn!=XCONNECTION_INVALID)
    {
        stat = RbGetXconType(playXconn, &xconnType);
        if(stat == X_OK)
        {
            if(xconnType == PANEL_XCON_TYPE_UPLAY)
            {
                stat=PPlay_FindByXcon(playXconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
                if (stat==X_OK)
                    stat=PPlay_GetFileName(playHandle,playFileName);
                if (stat==PPLAY_ERR_NOT_FOUND)
                {
                    XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");
                    stat=X_OK;
                }
            }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            else if(xconnType == PANEL_XCON_TYPE_PLAYHTTP)
            {
                stat=PlayHttp_FindByXcon(playXconn,PLAYHTTP_HANDLE_ILLEGAL,&playHttpHandle);
                if (stat==X_OK)
                    stat=PlayHttp_GetFileName(playHttpHandle,playFileName);
                if (stat==PLAYHTTP_ERR_NOT_FOUND)
                {
                    XDEBUG_LOW_REPORT_0(0u,"!! PlayHttp Handle not found \n");
                    stat=X_OK;
                }
            }
#endif
        }
    }
    else if (stat==X_OK && recXconn!=XCONNECTION_INVALID)
    {
        stat=RbRecordFindByXcon(rbHandle,recXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
        if (stat==X_OK)
            stat=Record_GetFileName(recHandle,recFileName);
        if (stat==RECORD_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");
            stat=X_OK;
        }
    }

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat==X_OK && \
        (strncmp((char *)recFileName,(char *)"",XFILE_NAME_MAX_LEN)!=0 \
        || strncmp((char *)playFileName,(char *)"",XFILE_NAME_MAX_LEN)!=0) )
    {
        stat = XCATALOG_GetNumItems (cat_handle, &catalog_size);

        for ( i = 0 ; i<catalog_size && stat==X_OK ; i++)
        {
            handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
            stat = handle_stat;

            if (stat==X_OK)
                stat=CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,prog_handle,&is_saveRB);
            if (stat==X_OK)
                is_RB=CATALOG_IsReviewBuffer(cat_handle, prog_handle);

            if (stat==X_OK && is_RB==XTRUE){
                (*pNum_RB_items)++;

                if (is_saveRB == XTRUE)
                {
                    if (stat==X_OK)
                        stat=CATALOG_IsSaveRequestFromRB (cat_handle,prog_handle,&is_CatSaveRB);

                    if (stat==X_OK && (EVENT_IsRecording(cat_handle,prog_handle)==XFALSE || is_CatSaveRB==XFALSE) ){
                        stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,ItemFileName);
                        if ( (stat==X_OK) && (strcmp((const char *)playFileName,(char*)ItemFileName)==0 ||
                                              strcmp((const char *)recFileName,(char*)ItemFileName)==0) ) {
                            (*pNum_SFRB_items)++;
                        }
                    }
                }

                if (handle_stat == X_OK)
                    handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
                if (handle_stat != X_OK && stat == X_OK)
                    stat = handle_stat;
            }
        }
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_5(0u,"recFileName=%s, playFileName=%s, pNum_SFRB_items=%d, pNum_RB_items=%d, stat = %d  \n",
                            recFileName, playFileName, *pNum_SFRB_items, *pNum_RB_items, stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbAddNextItem( _in_ XCONNECTION        xconn,               /* ENABLE_RB_SHARING */
                                _in_ XPROGRAM_ID        event_id){
/*!<
  \Description: Add next to the Review Buffer
  \Parameters:
      \- XCONNECTION : xconn
      \- XPROGRAM_ID : event_id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbAddNextItem")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         handle_stat=X_OK;/*program handle status*/
    XSTATUS         cat_lock_stat=X_ERROR;  /*catalog lock*/

    XCATHANDLE      cat_handle;/*catalog handle*/
    XPROGHANDLE     prog_head_handle = XPROGHANDLE_ILLEGAL;/*program handle*/
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;/*program id of program*/
    XPROGRAM_ID     next_prog_id=XPROGRAM_ID_ILLEGAL;
    PANEL_EVENT_INFO    ext_info;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    RECORD_HANDLE   nextRecHandle=RECORD_HANDLE_ILLEGAL;
    XCONNECTION     recXconn=XCONNECTION_INVALID;
    XBOOL           LP_Rule = XTRUE;
    E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;
    XBOOL               IsRbEventInfoIncomplete=XFALSE;
    XBOOL               IsValidEvent;
    MW_EVENT_REF        mw_event_ref;

    XDEBUG_LOW_REPORT_2(0u,"Start xconn=%d, event_id=%d", xconn, event_id);
    UNUSED_ARG(event_id)

    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }

    if (stat == X_OK)
    {
        stat = RbGetCatalogHandle (rbHandle, &cat_handle);
    }

    /*lock catalog*/
    if (stat==X_OK)
    {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
        stat=RB_GetProgram(rbHandle, &prog_id);

    if (stat==X_OK)
        stat=Record_FindByProgram(prog_id,&recHandle);

    if (stat==RECORD_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");
        stat=X_OK;
    }
    if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL)
    {
        stat=Record_GetXcon(recHandle,&recXconn);
    }

    if (recXconn!=xconn)
    {
        ASSERT_ERROR;
    }

    XDEBUG_LOW_REPORT_2(0u," prog_id = %d, stat = %d \n", prog_id, stat);

    /*find program*/
    if (stat==X_OK)
        handle_stat=XCATALOG_FindById (cat_handle,&prog_head_handle,prog_id);

    if ((handle_stat!=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    if (stat==X_OK)
        stat=PANEL_RecordGetEventInfo(xconn,&ext_info);

    if (stat==X_OK)
        stat=RbGetRecInPreTuneState(rbHandle, &nextRecHandle);

    if (stat==X_OK && nextRecHandle!=RECORD_HANDLE_ILLEGAL)
    {
            LP_Rule = XFALSE;
    }

    if (stat==X_OK)
    {
        stat = XMW_LOCATOR_EVENT_Read(\
                        &(ReviewBuffer[UPPER_16(rbHandle)].src.type.event),\
                        &IsValidEvent,
                        &mw_event_ref);

        XDEBUG_LOW_REPORT_3 (0u, "<TAG1> stat:%d IsValidEvent:%d event_id:%d", stat, IsValidEvent, mw_event_ref.event_id );
        if((stat==X_OK)&&(IsValidEvent==XTRUE)&&(mw_event_ref.event_id==0xFFFF))
        {
            IsRbEventInfoIncomplete = XTRUE;
        }
    }
    XDEBUG_LOW_REPORT_2 (0u, "stat:%d IsRbEventInfoIncomplete:%d", stat, IsRbEventInfoIncomplete );

    if (stat==X_OK)
    {
        if(IsRbEventInfoIncomplete==XTRUE)
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1> RB contains invalid event information. So copying locator info in to rb" );

            stat = XMW_LOCATOR_EVENT_Copy(
                            &(ReviewBuffer[UPPER_16(rbHandle)].src.type.event),
                            &ext_info.event );

            XDEBUG_LOW_REPORT_1 (0u, "<TAG1> stat:%d", stat );
        }
        else
        {
            stat=RbAddCatalogNextEvent(rbHandle, cat_handle,prog_head_handle,&ext_info,LP_Rule,&next_prog_id);
            XDEBUG_LOW_REPORT_2(0u,"Next progId = %d, stat = %d \n", next_prog_id, stat);
        }
    }
    if (stat==X_OK && prog_id != next_prog_id)
    {
        XDEBUG_LOW_REPORT_3(0u,"RB prog_id = %d, next_prog_id = %d, stat = %d \n", prog_id, next_prog_id, stat);

        stat=XCATALOG_FindById (cat_handle,&prog_head_handle,next_prog_id);

        stat = XCATALOG_GetPropNumber (cat_handle, prog_head_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *)&rec_stat);

        XDEBUG_LOW_REPORT_2(0u," prog_hdl %d rec status %d ",prog_head_handle,rec_stat);

        if((stat == X_OK) && (EVENT_InRecordedState (cat_handle,prog_head_handle) == XTRUE))
        {
            XDEBUG_LOW_REPORT_0(0u,"Set record status to TO_REC so that sched can trigger the recording ");
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_head_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_TO_RECORD,XTRUE);
        }

#ifdef XTVSER_FEATURE_METADATA
        if(X_OK == stat)
        {
            stat = RbCopyAudioSubtitleLanguages(cat_handle, prog_id, next_prog_id);
        }
#endif /* XTVSER_FEATURE_METADATA */
    }
    else if (stat==RB_ERR_NO_NEW_RECORD)
    {
        stat=X_OK;  //If program already in DB & LP mode & next not save just do not add to Catalog
        if (stat==X_OK && (RB_isLP_Mode(rbHandle) == XTRUE))
        {
            XDEBUG_LOW_REPORT_0(0u,"RB Stop called");
            stat=Record_Stop(recHandle,XFALSE);
    }
    }

        /*free program handle*/
    if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_head_handle);

    if ((handle_stat!=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_1(0u,"RB - end stat = %d \n",stat);
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbAddCatalogNextEvent (     _in_ RB_HANDLE                  rbHandle,           /* ENABLE_RB_SHARING */
                                            _in_ XCATHANDLE                 cat_handle,
                                            _in_ XPROGHANDLE                prog_handle_head,
                                            _in_ PANEL_EVENT_INFO           *info,
                                            _in_ XBOOL                      LP_Rule,
                                            _out_ XPROGRAM_ID               *next_prog_id){
/*!<
  \Description: Add next RB event to the catalog
                Handle searching for existing event in the catalog
                Handle work flow of LP mode
  \Parameters:
      \- prog_handle_head : current RB program handle.
      \- info : Panle event info structue of the next event
      \- next_prog_id : return prog id of the next event in the RB which should start recording.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbAddCatalogNextEvent")

    XSTATUS                 stat = X_OK;                        /*function status*/
    XSTATUS                 handle_stat = X_OK;                 /*program handle status*/
    XSTATUS                 cat_lock_stat = X_ERROR;
    XPROGHANDLE             prog_handle_next = XPROGHANDLE_ILLEGAL;
    XBOOKING_STRATEGY       strategy = 0;                       /*strategy of linked event*/

    XBOOL                   strategy_record;

    XBOOL                   is_hide = XTRUE;                    /*is program hidden*/
    XBOOL                   NewEntryEvent = XFALSE;
    XBOOL                   isRB=XFALSE;
    XBOOL                   bNextRecordRequested=XFALSE;
    XUCHAR                  event_ref_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    /* XBOOL                    is_entitled = XTRUE;            in sky+ project we set the entitlement to be
                                                                true and we do not check with the verifier for entitlement
    */
    XPROGRAM_ID             prevProgId=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID             head_prog_id=XPROGRAM_ID_ILLEGAL;
    XTIME                   current_time = XTIME_NULL;
    XTIME                   next_prog_schedule_start_time = XTIME_NULL;
    XDURATION               next_prog_schedule_start_offset = XDURATION_NULL;
    XPVR_RB_HANDLE          pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;
    XDURATION               prev_evt_duration=XDURATION_NULL;
    XTIME                   prev_evt_endtime=XTIME_NULL;
    XBOOL                   isConsecutive=XFALSE;
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
        XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
#endif

    TYPE2STR_XlocatorEvent( &(info->event), event_ref_str );

    XDEBUG_LOW_REPORT_2(0u,"Locator %s rbHandle:%d\n",event_ref_str, rbHandle);

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK) {
        STRATEGY_SET_XTV(strategy);
    }

    if (stat == X_OK) {
        stat = CATALOG_getDefaultFG(&strategy);
    }

    XDEBUG_LOW_REPORT_1 (0u,"stat:%d", stat);
    // Search for program in existing DB (SFRB)
    if (stat == X_OK) {
        if (stat == X_OK) {
            handle_stat = XCATALOG_FindByRef(cat_handle, &prog_handle_next, &(info->event), &(info->start_time));
        }
        if (handle_stat == X_OK) {
            stat = XCATALOG_GetProgramId (cat_handle,prog_handle_next, next_prog_id);
            XDEBUG_LOW_REPORT_1(0u,"RB next item is exist prog_id=%d\n",*next_prog_id);
        }
    }

    if (stat==X_OK && (RB_isLP_Mode(rbHandle) == XTRUE) && LP_Rule==XTRUE && prog_handle_next == XPROGHANDLE_ILLEGAL){
        /* In case of LP mode, RB module should stop adding new program handle when there is no booked event */
        /* so the record module will stop recording in the correct time of the event */
        stat=CATALOG_IsSavedOrSaveingItemFromRB(cat_handle,prog_handle_head,&bNextRecordRequested);
        /* stop recording LP mode in the event after the last saved event */
        if (stat==X_OK && bNextRecordRequested==XFALSE) {
            stat=RbGetPrevReviewBufferProgID(cat_handle, prog_handle_head, &prevProgId);
            /* If there are not previous events and this current is not Saved Requested */
            /* No need to add the next event */
            /* Adding the two next lines and the next event will not be added in the LP */
            /*if (prevProgId == XPROGRAM_ID_ILLEGAL)
                stat = XCATALOG_GetProgramId (cat_handle,prog_handle_head, &prevProgId);*/
        }
        /* In case this is not the first event in the LP */
        if (stat==X_OK && prevProgId!=XPROGRAM_ID_ILLEGAL)
            stat=RB_ERR_NO_NEW_RECORD;
    }

    if (stat == X_OK) {

        stat = RbGetRecordingPvrRbHandle(rbHandle, &pvrRbHandle);

        XDEBUG_LOW_REPORT_2 (0u, "RbGetRecordingPvrRbHandle stat:%d pvrRbHandle:%d", stat, pvrRbHandle);


        //stat = RB_GetPvrRbHandle (rbHandle, &pvrRbHandle);

         //XDEBUG_LOW_REPORT_2 (0u, "RB_GetPvrRbHandlestat:%d pvrRbHandle:%d", stat, pvrRbHandle);



        XDEBUG_ASSERT (pvrRbHandle != XPVR_RB_HANDLE_ILLEGAL);
    }
     XDEBUG_LOW_REPORT_2 (0u, "stat:%d pvrRbHandle:%d", stat, pvrRbHandle);
    if (prog_handle_next == XPROGHANDLE_ILLEGAL) {
        /*sabitha:need change for emd here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
        /*Get the program id from ppvr db*/
        /*Add the entry to ppvr db*/
        XULONG ppvrProgID;
        /*Get the program id from ppvr db*/
        /*Add the entry to ppvr db*/
        XULONG noOfEntriesAdded = 1;
        DBP_DB_TYPE db_type = PVRDB_DB_TYPE_PLANNER;
        /*Get the signup id from the ppvr database*/
        if (stat == X_OK)
        {
            stat =  DBP_GetPlannerProgramID(&ppvrProgID);
        }

        if (stat == X_OK)
            stat=DBP_AddProgram(db_type,noOfEntriesAdded,&ppvrProgID);

        /*add item*/
        if (stat == X_OK) {
            handle_stat = CATALOG_AddItemInternalEx (
                    cat_handle,
                    ppvrProgID,
                    &prog_handle_next,
                    &(info->event),
                    &(info->start_time),
                    info->duration,
                    strategy,
                    pvrRbHandle);
        }


#else
        if (stat == X_OK)
            handle_stat = CATALOG_AddItemInternal (
                                                    cat_handle,
                                                    &prog_handle_next,
                                                    &(info->event),
                                                    &(info->start_time),
                                                    info->duration,
                                                    strategy,
                                                    pvrRbHandle);

#endif
        NewEntryEvent = XTRUE;
    }
    else
    {
        stat = XCATALOG_SetPropBool(
                        cat_handle,
                        prog_handle_next,
                        E_XCATALOG_PROP_RB_FAILED_EVENT,
                        EVENT_IsFailed (cat_handle, prog_handle_next));

        NewEntryEvent = XFALSE;
    }

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    if (stat == X_OK)
        isRB=CATALOG_IsReviewBuffer(cat_handle, prog_handle_next);

    if (stat == X_OK)

        stat = XCATALOG_GetPropBool (cat_handle, prog_handle_next, E_XCATALOG_PROP_STRATEGY_RECORD, &strategy_record);

    //set at head event , next program event id
    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle_next, next_prog_id);

    if ((info->is_cached_valid)==XTRUE)
    {
        if(stat == X_OK)
        {
        stat = XCATALOG_SetCachedData(cat_handle, prog_handle_next, &(info->cached));
        }

        if(stat == X_OK)
        {
            stat = XCATALOG_SetPropBool(cat_handle, prog_handle_next, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
        }
    }

    if (stat == X_OK && (info->is_extended_valid)==XTRUE)
        stat = XCATALOG_SetExtendedData(cat_handle, prog_handle_next, &(info->extended));
    if (stat == X_OK) {
        /* Set the record replay descriptor from 'record restrictions' field of XCONN_EVENT_INFO to be used by EPGE*/
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle_next, E_XCATALOG_PROP_RECORD_REPLAY_DESC, info->record_restrictions, XFALSE);
    }
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
        prevProgId = XPROGRAM_ID_ILLEGAL;
        if((stat==X_OK)&&(prog_handle_next!= XPROGHANDLE_ILLEGAL))
        {
            stat=RbGetPrevReviewBufferProgID(cat_handle, prog_handle_next, &prevProgId);
            if((stat==X_OK)&&(prevProgId != XPROGRAM_ID_ILLEGAL))
            {
                stat=XCATALOG_FindById (cat_handle,&src_prog_handle,prevProgId);
            }
            XDEBUG_LOW_REPORT_3( 0u, "stat:%d prev_prog_id :%d src_prog_handle:%d", stat,prevProgId, src_prog_handle);
        }

#endif

    if (stat == X_OK)
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle_next, E_XCATALOG_PROP_DURATION, info->duration, XTRUE);
    if (stat == X_OK && NewEntryEvent == XTRUE)
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle_next, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XFALSE, XTRUE);

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d setting is review buffer to XTRUE", stat );

    if (stat == X_OK)
        stat = CATALOG_SetIsReviewBuffer(cat_handle, prog_handle_next, pvrRbHandle, XTRUE);

    if (stat==X_OK && (NewEntryEvent == XFALSE) && (strategy_record == XTRUE))
    {
        stat = CATALOG_IsHiddenItem (cat_handle, prog_handle_next, &is_hide);

        /* Case of add Review Buffer find item which is hide==true  */
        if (!((RB_isLP_Mode(rbHandle) == XTRUE) && is_hide == XTRUE) && isRB==XFALSE)
            stat = CATALOG_SetSaveRequestFromRB (cat_handle, prog_handle_next, XTRUE) ;
    }

#ifdef SKY_TEMPORARY_PROPERTIES
    if (stat == X_OK)
        stat = CATALOG_SetLinkedNetworkIDs(cat_handle, prog_handle_head, prog_handle_next);
#endif

/* DEFINED_QUOTAS*/
    if ((stat == X_OK)&&(NewEntryEvent))
    {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle_next,
            E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_FOR_REVIEW_BUFFER, XTRUE);
    }

    if (stat == X_OK && NewEntryEvent==XTRUE)
        stat = XCATALOG_FinishProcess (cat_handle, prog_handle_next, XTRUE);
    else if (stat == X_OK)
        stat = CATALOG_CommitItem (cat_handle, prog_handle_next, E_COMMIT_ADD);

    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle_head, &head_prog_id);

    if (stat == X_OK && head_prog_id!=*next_prog_id){
        /*get current time and next prog schedule start time:*/
        if (stat==X_OK)
            stat = TDATE_GetCurrent (&current_time);
        if (stat==X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle, prog_handle_next,  E_XCATALOG_PROP_START_TIME, &(next_prog_schedule_start_time.time));
            next_prog_schedule_start_time.milli = 0;
        }
        if ((stat==X_OK) && (TDATE_Compare (next_prog_schedule_start_time, current_time) < 0)) {
            /*the next event has past its SKEVT start time, initialize its E_XCATALOG_PROP_SCHEDULED_START_OFFSET-
               property to the E_XCATALOG_PROP_SCHEDULED_END_OFFSET property of the the current event: */

            /*check that E_XCATALOG_PROP_SCHEDULED_START_OFFSET is not already initialized: */
            stat = XCATALOG_GetPropNumber (cat_handle, prog_handle_next, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)(&next_prog_schedule_start_offset));

            if ((stat == X_OK) && ( !RB_IS_DURATION_VALID(next_prog_schedule_start_offset) )){

                /* Get start time of the current event according to EIT*/
                if(stat==X_OK)
                {
                    stat = XCATALOG_GetPropNumber (
                                        cat_handle,
                                        prog_handle_head,
                                        E_XCATALOG_PROP_START_TIME,
                                        (XULONG *) &prev_evt_endtime.time);

                    XDEBUG_LOW_REPORT_1(0u, "PrevEvtSttime:%ld", prev_evt_endtime.time );
                }

                /* Get event duration */
                if(stat==X_OK)
                {
                    stat = XCATALOG_GetPropNumber (
                                        cat_handle,
                                        prog_handle_head,
                                        E_XCATALOG_PROP_DURATION,
                                        (XULONG *)&prev_evt_duration );
                    XDEBUG_LOW_REPORT_1(0u, "PrevEvtDuration:%ld", prev_evt_duration );
                }

                /* Calcuate end time of event */
                if(stat==X_OK)
                {
                    prev_evt_endtime = TDATE_Add(prev_evt_endtime, prev_evt_duration);
                    prev_evt_endtime.milli=0;
                    XDEBUG_LOW_REPORT_1(0u, "PrevEvtendTime:%ld", prev_evt_endtime );
                }

                /* If prev event end time == New event's start time, allow to updated start offset */
                if(TDATE_Compare(prev_evt_endtime,next_prog_schedule_start_time)==0)
                {
                    XDEBUG_LOW_REPORT_2 ( 0u, "Events are consecutive %ld %ld", prev_evt_endtime.time, next_prog_schedule_start_time.time);
                    isConsecutive = XTRUE;
                }
                else
                {
                    XDEBUG_LOW_REPORT_2 ( 0u, "Events are not consecutive %ld %ld", prev_evt_endtime.time, next_prog_schedule_start_time.time);
                }

                if(isConsecutive==XTRUE)
                {
                /*initialize the E_XCATALOG_PROP_SCHEDULED_START_OFFSET property:*/
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle_head, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)(&next_prog_schedule_start_offset));
                if ((stat == X_OK) && (RB_IS_DURATION_VALID(next_prog_schedule_start_offset)))
                    stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle_next, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG)next_prog_schedule_start_offset, XTRUE);

            XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_SCHEDULED_START_OFFSET prog_handle: %d offset: %d (0x%08x) stat: %d\n",
                    prog_handle_next, (XULONG)next_prog_schedule_start_offset, (XULONG)next_prog_schedule_start_offset, stat);

                XDEBUG_LOW_REPORT_2(0u,"next prog start offset stored. offset = %d prog_id = %d\n", next_prog_schedule_start_offset, *next_prog_id);
            }
        }
    }
    }

    if (handle_stat == X_OK)
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle_next);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return RB_STAT(stat);
}

PRVFUNC XSTATUS RB_IsPlayingCurrentRBFile ( _in_ RB_HANDLE rbHandle, _out_ XBOOL *pIsPlayingCurRBFile )
{
    XDEBUG_DEFINE_FUNC("RB_IsPlayingCurrentRBFile")
    XSTATUS         stat=X_OK;

    *pIsPlayingCurRBFile = XFALSE;

    /*if recording file is same as playing file or else recording file name is different but STB is playing a different file locally
    (as in split scenario)*/
    if((strcmp((char*)ReviewBuffer[UPPER_16(rbHandle)].RecFileName,\
               (char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].playFileName)==0)
       || (!strcmp((char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].playFileName,"\0")
            && ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].ClientProfile == XPVR_RB_CLIENT_PROFILE_NATIVE))
    {
        *pIsPlayingCurRBFile = XTRUE;
    }

    ASSERT_STAT
    return RB_STAT(stat);
}


PUBFUNC XSTATUS RB_ReEvaluateTrimmingByRB (_in_ RB_HANDLE   rbHandle,_in_ XBOOL  isSplit )

/*!<
  \Description: Calculate the playback range of each user in the RB
                Decide a common cut and split point
  \Parameters:
      \- rbHandle : Index of the RB instance (not playback instance).
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RB_ReEvaluateTrimmingByRB")
    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    RangeInfo       ClientsAccessRange[REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS];
    RangeInfo       TempRange;
    XSHORT          NoOfClients=0;
    XSHORT          FinalNoOfRanges=0;
    XULONG          ClientIndex;
    XULONG          ClientIndexJ=0;
    XLOCATOR        TempNullLocator;
    XBOOL           IsUnused;
    XDURATION       CutPosition=0;
    XDURATION       SplitPosition=0;
    XDURATION       TempMaxValue=0;
    RB_HANDLE       InternalRbHandle=RB_HANDLE_ILLEGAL;
    XBOOL           IsRecoringAlsoExists = XFALSE;
    RECORD_HANDLE       recNextHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE       recHandle=RECORD_HANDLE_ILLEGAL;
    XCONNECTION         recXconn=XCONNECTION_INVALID;
    XUCHAR           RbRecFileName[XFILE_NAME_MAX_LEN];
    XUCHAR           RbPlayFileName[XFILE_NAME_MAX_LEN];
    XPROGRAM_ID     recProgId =XPROGRAM_ID_ILLEGAL;
    XULONG          rb_index;


    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XDEBUG_LOW_REPORT_0 ( 0u, "<RBDEPTHMGMT> =======================================================" );
    XDEBUG_LOW_REPORT_1 (0u, "<RBDEPTHMGMT> rbHandle:%d", rbHandle );

    XMW_LOCATOR_MakeNull (&TempNullLocator);

    XDEBUG_LOW_REPORT_0 ( 0u, "(RBLC_1000) Individual client positions" );

    rb_index = UPPER_16(rbHandle);

    for(ClientIndex=0; ClientIndex<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;ClientIndex++)
    {
        ReviewBuffer[rb_index].FinalRange[0].start = 0;
        ReviewBuffer[rb_index].FinalRange[0].end = 0x7FFFFFFF;
    }

    /* STEP1: Evaluate (X,Y) points of all clients */
    for(ClientIndex=0; ClientIndex<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;ClientIndex++)
    {
        IsUnused=XFALSE;
        CutPosition=0;
        SplitPosition=0;

        IsUnused = RB_IS_CLIENT_SLOT_UNUSED(rb_index, ClientIndex);

        RbConvertIndexToHandle( rb_index, ClientIndex, &InternalRbHandle);

        if(stat==X_OK)
        {
            RB_IsPlayingCurrentRBFile( InternalRbHandle, &IsRecoringAlsoExists );
        }

        /*ignore the clients not the the recording rb file*/
        if(IsRecoringAlsoExists==XFALSE)
        {
            RbGetRecordingFileName(rbHandle, RbRecFileName);
            RbGetPlayFileName(rbHandle, RbPlayFileName);
            XDEBUG_LOW_REPORT_2(0u, "(RBLC_1000)RecFile %s PlayFile %s. Current client is not playing the recording RB file", RbRecFileName, RbPlayFileName );
            continue;
        }

        XDEBUG_LOW_REPORT_4 (\
            0u, \
            "(RBLC_1000) Evaluate the range of client %d stat:%d IsUnused:%d InternalRbHandle:%d", \
            ClientIndex, \
            stat, \
            IsUnused, \
            InternalRbHandle );

        if(stat==X_OK)
        {
            if(IsUnused == XFALSE)
            {
                stat = RbFindCutAndSplitPoints(
                                            InternalRbHandle,
                                            &CutPosition,
                                            &SplitPosition,
                                            isSplit);
            }
            else
            {
                /*ignore the empty client slots*/
                continue;
            }
        }

        if(stat==X_OK)
        {
            if(SplitPosition==0)
            {
                XDEBUG_LOW_REPORT_1 (0u, "(RBLC_1000) Client %d is in live position", ClientIndex );
                SplitPosition=FILE_POSITION_EOF;
            }
        }

        XDEBUG_LOW_REPORT_4 (0u, "(RBLC_1000) stat:%d client %d start:%d end:%d", stat, ClientIndex, CutPosition, SplitPosition );
        ClientsAccessRange[NoOfClients].ClientIndex = ClientIndex;
        ClientsAccessRange[NoOfClients].start=CutPosition;
        ClientsAccessRange[NoOfClients].end=SplitPosition;

        NoOfClients++;
    }

    XDEBUG_LOW_REPORT_0 ( 0u, "<RBS> ===========================" );

    /* There are no clients in recording file */
    if(NoOfClients!=0)
    {
        /* STEP2: Sort it based on position */
        for (ClientIndex=0;ClientIndex<NoOfClients;ClientIndex++)
        {
            for(ClientIndexJ=ClientIndex+1;ClientIndexJ<NoOfClients;ClientIndexJ++)
            {
                if(ClientsAccessRange[ClientIndex].start>ClientsAccessRange[ClientIndexJ].start)
                {
                    TempRange=ClientsAccessRange[ClientIndexJ];
                    ClientsAccessRange[ClientIndexJ] = ClientsAccessRange[ClientIndex];
                    ClientsAccessRange[ClientIndex]=TempRange;
                }
            }
        }

        XDEBUG_LOW_REPORT_1 (0u, "NoOfClients:%d", NoOfClients );
        for (ClientIndex = 0;
                ClientIndex < NoOfClients;
                ClientIndex++)
        {
            XDEBUG_LOW_REPORT_3(\
                        0u,
                        "%d) start:%d end:%d",
                        ClientIndex,
                        ClientsAccessRange[ClientIndex].start,
                        ClientsAccessRange[ClientIndex].end );
        }



        /* STEP3: Merge the overlapping ranges */
        for(ClientIndex=0;ClientIndex<NoOfClients;ClientIndex++)
        {
            ReviewBuffer[rb_index].FinalRange[FinalNoOfRanges].start=ClientsAccessRange[ClientIndex].start;

            TempMaxValue=ClientsAccessRange[ClientIndex].end;

            XDEBUG_LOW_REPORT_1 (0u, "TempMaxValue:%d", TempMaxValue );

            for(ClientIndexJ=ClientIndex+1;ClientIndexJ<NoOfClients;ClientIndexJ++)
            {
                if(ClientsAccessRange[ClientIndexJ].start>TempMaxValue)
                {
                    break;
                }

                if(ClientsAccessRange[ClientIndexJ].end<=TempMaxValue)
                {
                    continue;
                }
                TempMaxValue=ClientsAccessRange[ClientIndexJ].end;
            }
            ClientIndex=ClientIndexJ-1;
            ReviewBuffer[rb_index].FinalRange[FinalNoOfRanges].end=TempMaxValue;
            XDEBUG_LOW_REPORT_1 (0u, "TempMaxValue:%d", TempMaxValue );
            FinalNoOfRanges++;
        }

        if(stat==X_OK)
        {
            XDEBUG_LOW_REPORT_1(0u,"(RBLC_1000) Final No Of Ranges :%d",FinalNoOfRanges );
            for(ClientIndex=0;
                    ClientIndex<FinalNoOfRanges;
                    ClientIndex++)
            {
                XDEBUG_LOW_REPORT_3(
                            0u,
                            "(RBLC_1000) %d) %10d %10d",
                            ClientIndex,
                            ReviewBuffer[rb_index].FinalRange[ClientIndex].start,
                            ReviewBuffer[rb_index].FinalRange[ClientIndex].end);
            }
        }
    }
    else
    {

        XDEBUG_LOW_REPORT_0 (0u, "(RBLC_1000) No user at recording RB part" );

        RbConvertIndexToHandle( rb_index, 0xFFFF, &InternalRbHandle);

        stat = RbFindCutAndSplitPoints(
                                    InternalRbHandle,
                                    &CutPosition,
                                    &SplitPosition,
                                    isSplit);
        if(SplitPosition==0)
        {
            SplitPosition=FILE_POSITION_EOF;
        }

        ReviewBuffer[rb_index].FinalRange[0].start = CutPosition;
        ReviewBuffer[rb_index].FinalRange[0].end = SplitPosition;

        XDEBUG_LOW_REPORT_2(0u, "(RBLC_1000) CutPosition:%d SplitPosition:%d", CutPosition, SplitPosition );

    }

    /* Step 5: Trim condition. When first range start (x) contains non zero value */
    if((stat==X_OK) && ReviewBuffer[rb_index].FinalRange[0].start!=0)
    {
        XDEBUG_LOW_REPORT_1(0u,
                "(RBLC_1001) Trim condition occurred (Trim point:%d)",
                ReviewBuffer[rb_index].FinalRange[0].start);

        stat = RB_SaveEvents (
                        rbHandle,
                        ReviewBuffer[rb_index].RecFileName,
                        ReviewBuffer[rb_index].recordXconn,
                        ReviewBuffer[rb_index].FinalRange[0].start,
                        XFALSE,
                        XTRUE,
                        XFALSE);

        XDEBUG_LOW_REPORT_2(0u, "rbHandle:%d stat:%d", rbHandle, stat );

        RbSetLasCalculatedtCutPosition(rbHandle,ReviewBuffer[rb_index].FinalRange[0].start);
    }

    XDEBUG_LOW_REPORT_2 (\
                0u,
                "(<RBDEPTHMGMT> FinalNoOfRanges:%d ReviewBuffer[rbHandle].FinalRange[0].end:%d",
                FinalNoOfRanges,
                ReviewBuffer[rb_index].FinalRange[0].end );

    XDEBUG_LOW_REPORT_0 ( 0u, "<RBDEPTHMGMT> =======================================================" );

    /* Step 6: Split condition : When there are more then one range or only one range but the range ends based on depth calculation */
    if((stat==X_OK) && ((FinalNoOfRanges>1)||(ReviewBuffer[rb_index].FinalRange[0].end!=FILE_POSITION_EOF)))
    {
        stat = RbMarkPlayReviewBufferItems(rbHandle);

        if (stat == X_OK)
            stat=RB_GetRecordXcon(rbHandle,&recXconn);

        if (stat==X_OK)
            stat=RbRecordFindByXcon(rbHandle,recXconn,RECORD_HANDLE_ILLEGAL,&recHandle);

        if (stat==X_OK)
            stat=RbSetIsStopForSplit(rbHandle,XTRUE);

        if (stat==X_OK)
            stat=RbGetRecInPreTuneState(rbHandle, &recNextHandle);

        XDEBUG_LOW_REPORT_1 (0u, "(RBLC_1001) Split condition occurred (Split point:%d). Stopping first RB", ReviewBuffer[rb_index].FinalRange[0].end );

        if (stat==X_OK && recNextHandle!=RECORD_HANDLE_ILLEGAL)
        {
            XDEBUG_LOW_REPORT_2(0u,"Cancel record pre tune recHandle=%d, stat = %d \n",  recNextHandle, stat);
            stat = Record_Stop(recNextHandle,XTRUE);
        }

        if(stat==X_OK)
        {
            stat = RbGetSRecAndStopOthersRB_Records(rbHandle, &recProgId, isSplit);
        }


        if (stat==X_OK)
            stat = Record_Stop( recHandle ,XFALSE);

        XDEBUG_LOW_REPORT_1(0u,"PVR_cutReviewBuffer call to PVR_stopRecordInternal. Status = 0x%X\n",stat);
        ASSERT_STAT
    }




    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }


    ASSERT_STAT

    return RB_STAT(stat);


}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleStopPlayMsg(    _in_ XCONNECTION        xconn,
                                        _in_ XPROGRAM_ID        prog_id,
                                        _in_ XBOOL              busyStopRB){
/*!<
  \Description: Do the required stuff when Review Buffer record/playback was stopped.
                After channel change or end of playback of split file
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbHandleStopPlayMsg")

    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR;
    XSTATUS         lock_stat=X_ERROR;
    XCATHANDLE      hCatalog;
    XPROGHANDLE     hProgram=XPROGHANDLE_ILLEGAL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XBOOL           is_stoppedfile_used_byothers=XFALSE;
    XBOOL           b_IsAllRbXconnsReleased = XFALSE;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    XCONNECTION     usedXconn=XCONNECTION_INVALID;
    XCONNECTION     rbRecXconn=XCONNECTION_INVALID;
    XUCHAR          drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    PSC_EVENT_DATA  event_data;
#ifdef XTVSER_ENBL_INTERNAL_RB_CLEANUP_NOTFICATION
        XLOCATOR        destLocator;
#endif /*XTVSER_ENBL_INTERNAL_RB_CLEANUP_NOTFICATION*/
    if (stat == X_OK)
        stat=RB_FindByXconn(xconn, &rbHandle);

    XDEBUG_LOW_REPORT_4 (0u,
        "(RBLC_1001)end of playback xcon:%d handled by RB:%d stat:%d prog_id:%d",
        xconn, rbHandle, stat, prog_id );

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }

    if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        stat = RbGetCatalogHandle(rbHandle, &hCatalog);

        if (stat==X_OK)
        {
            lock_stat=XCATALOG_Lock(hCatalog);
            stat=lock_stat;
        }

        if (stat == X_OK)
        {
            if(prog_id!=XPROGRAM_ID_ILLEGAL)
            {
                handle_stat = XCATALOG_FindById (hCatalog, &hProgram, prog_id);
            }
            else
            {
                handle_stat = XSTATUS_OK;
            }
        }

        XDEBUG_LOW_REPORT_3 (0u, "RB stopped on prog_handle:%d prog_id:%d stat:%d", hProgram, prog_id, stat );

        if ((handle_stat != X_OK) && (stat == X_OK))
        {
            stat = handle_stat;
        }

        if (stat==X_OK)
        {
            if (stat==X_OK)
            {
                stat = RbGetPlayFileName(rbHandle,file_name);
            }

            XDEBUG_LOW_REPORT_2 ( 0u, "Playback file name:%s stat:%d", file_name, stat );

            if (stat==X_OK)
                stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

            if (stat==X_OK)
                stat = RbSetIsStopping(rbHandle,XTRUE,xconn);

            if (stat==X_OK)
                stat = PVR_isFileUsedByXcon(\
                                xconn,
                                file_name,
                                &is_stoppedfile_used_byothers,
                                &usedXconn);

            /*If recording is still in progress on the same RB */
            if (stat==X_OK)
                stat=RbIsXconnsReleased(xconn,&b_IsAllRbXconnsReleased);

            XDEBUG_LOW_REPORT_4 (0u, "(RBLC_1001)xconn:%d file_name:%s is_stoppedfile_used_byothers:%d usexXcon:%d", xconn, file_name, is_stoppedfile_used_byothers, usedXconn );

            if (stat==X_OK)
                stat=RB_GetRecordXcon(rbHandle,&rbRecXconn);


            /* Recording is stopped already but playback alone was existing and that also stopped */
            if ((stat==X_OK)&&(is_stoppedfile_used_byothers==XFALSE))
            {
                /* Do cleanup of played file alone */
                XDEBUG_LOW_REPORT_1(0u, "(RBLC_1001)RB playback is stopped %s but the file is not currently accessed by anybody else", file_name );
                XDEBUG_LOW_REPORT_0(0u, "(RBLC_1001)so it is free to clean it up" );

                stat = RB_SaveEvents (
                                    rbHandle,
                                    file_name,
                                    xconn,
                                    0,
                                    XTRUE,
                                    busyStopRB,
                                    XFALSE);

                XDEBUG_LOW_REPORT_2 (0u, "(RBLC_1001)RB_Chop&Save on file %s returns %d", file_name, stat );

                if (stat == X_OK)
                    stat=RbDeleteReviewBufferItems(rbHandle);

                if (stat == X_OK)
                    stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);

                if (stat == X_OK)
                    stat=RbDeleteFiles(rbHandle);

                /*

                 * If all xconnections associated with the stopped file is freed,
                 *      free the complete RB
                 * otherwise
                 *      free the playback part alone
                 */
                if((stat==X_OK)&&(b_IsAllRbXconnsReleased))
                {
                    XDEBUG_LOW_REPORT_1 ( 0u, "(RBLC_1001)Record also not exists. Now playback also ended. So it is free to clean whole RB stat:%d", stat );

                    stat=RbClrRbJob(rbHandle);

                    /* NOTE: When CD RB is stopped, we may not get valid program id */
                    if ( (stat == X_OK )&&(hProgram!=XPROGHANDLE_ILLEGAL))
                        stat=CATALOG_SetIsReviewBuffer(hCatalog,hProgram,XPVR_RB_HANDLE_ILLEGAL,XFALSE);

                    if (stat == X_OK)
                        stat=RbCleanCatalog(rbHandle,XPROGRAM_ID_ILLEGAL);

                    if ( stat == X_OK )
                        stat=RbClrPlayRbHandle(rbHandle);

                    if (stat == X_OK)
                        stat = RbClrRbHandle(rbHandle);
#ifdef XTVSER_ENBL_INTERNAL_RB_CLEANUP_NOTFICATION

                    if(stat==X_OK)
                    {
                        if (stat==X_OK)
                            stat=RB_GetDestination(rbHandle, &destLocator);

                        if(stat==X_OK)
                            stat=XPVR_XCLIENT_NotifyEventByDestination(
                                                E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE,
                                                xconn,
                                                XSTATUS_OK,
                                                XCLIENT_ILLEGAL_ID,
                                                &destLocator);

                        XDEBUG_LOW_REPORT_2(XDEBUG_LEVEL_MILESTONE,"E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE prog_id:%d stat:%d\n", prog_id, stat);
                    }
#endif


                    if(stat==X_OK)
                    {
                        stat = XTV_Notify(E_PSC_EVENT_RB_CLEANED_UP, &event_data);
                        XDEBUG_LOW_REPORT_1 ( 0u, "(RBLC_1001)Notifying E_PSC_EVENT_RB_CLEANED_UP to XTV stat:%d", stat );
                    }


                }
                else if(stat==X_OK)
                {
                    XDEBUG_LOW_REPORT_0 (0u, "(RBLC_1001)since stopped RB playback file is used by somebody else, just reevaluating trimming"  );

                    //stat=RB_ReEvaluateTrimmingByRB(rbHandle);
                    stat=RbClrPlayRbHandle(rbHandle);
                }
            }
            else if (stat==X_OK && is_stoppedfile_used_byothers && rbRecXconn==usedXconn)
            {
                XDEBUG_LOW_REPORT_1 ( 0u, "(RBLC_1001)Cleaning playback instance alone stat:%d", stat );
                /* Clean the playback specific part */
                //stat=RB_ReEvaluateTrimmingByRB(rbHandle);
                stat=RbClrPlayRbHandle(rbHandle);
            }
            else if (stat==X_OK && is_stoppedfile_used_byothers && rbRecXconn!=usedXconn)
            {
                XDEBUG_LOW_REPORT_1 ( 0u, "(RBLC_1001)Other than recoridng some other instance is also using same file stat:%d", stat );
                /* Clean the playback specific part */
                //stat=RB_ReEvaluateTrimmingByRB(rbHandle);
                stat=RbClrPlayRbHandle(rbHandle);
            }

            if (rbHandle!=RB_HANDLE_ILLEGAL)
            {
                stat=RbSetIsStopForSplit(rbHandle,XFALSE);
                stat=RbSetIsInSplit(rbHandle,XFALSE);
            }
            stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);
        }

        if (stat == X_OK)
            stat=RbDeleteFiles(rbHandle);

        if (stat == X_OK)
            stat=SCHEDULER_Update();

        if (handle_stat==X_OK)
        {
            if(hProgram!=XPROGHANDLE_ILLEGAL)
            {
                handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
            }
        }
        if (stat==X_OK)
            stat=handle_stat;
        if (lock_stat==X_OK) {
            lock_stat=XCATALOG_Unlock(hCatalog);
        }
        if (stat==X_OK) {
            stat=lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_1(0u,"RB  end stat=%d \n",stat);

    ASSERT_STAT

    return RB_STAT(stat);
} /* RbHandleStopPlayMsg */


/*===========================================================================*/
PRVFUNC XSTATUS RB_IsExistSFRBEvents( _in_ RB_HANDLE            rbHandle,
                                    _out_ XBOOL         *pSFRB_exist)
{
    XDEBUG_DEFINE_FUNC("RB_IsExistSFRBEvents")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat = X_ERROR;
    XSTATUS         handle_stat = X_ERROR;
    XULONG          i=0;        /*index of connection*/
    XBOOL           is_saveRB = XFALSE;
    XBOOL           is_TempsaveRB = XFALSE;
    XBOOL           is_RB = XFALSE;
    XULONG          catalog_size ;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle ;

    *pSFRB_exist = XFALSE;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat == X_OK) {
        stat = RB_GetRBCatalog (rbHandle, &cat_handle );
    }

    if (stat==RB_ERR_NOT_FOUND) {
        XDEBUG_HIGH_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    stat = XCATALOG_GetNumItems (cat_handle, &catalog_size);

     XDEBUG_HIGH_REPORT_3(0u,"cat_handle:%x catalog_size:%d stat:%d\n", cat_handle, catalog_size, stat);

    for ( i = 0 ; (i<catalog_size) && (stat==X_OK) && (*pSFRB_exist == XFALSE); i++)
    {
        handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
        stat = handle_stat;

        if (stat==X_OK)
            is_RB=CATALOG_IsReviewBuffer(cat_handle, prog_handle);

        if (stat==X_OK && is_RB==XTRUE){
            if (stat==X_OK)
                stat=CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,prog_handle,&is_saveRB);

            is_TempsaveRB = XFALSE;
            if (stat==X_OK)
                stat = CATALOG_IsTempSRBInternal(cat_handle, prog_handle, &is_TempsaveRB);

            if (((stat  == X_OK)) && ((is_saveRB == XTRUE) || (is_TempsaveRB == XTRUE)))
            {
                *pSFRB_exist = XTRUE;
            }

            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            if (handle_stat != X_OK && stat == X_OK)
                stat = handle_stat;
        }
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat=cat_lock_stat;

    XDEBUG_HIGH_REPORT_2(0u,"*pSFRB_exist:%d stat = %d  \n", *pSFRB_exist, stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBGetCurrentEventForService(  _in_ SERVICE_REF service_info,
                                        _out_ XLOCATOR        *RBRecSrc
                                        )
{

    XDEBUG_DEFINE_FUNC("RBGetCurrentEventForService")

    XSTATUS         stat=X_OK;
    MW_EVENT_REF        event_ref;
    GENRE_SCH_GRID_EVENT    event_info={0};
    XLOCATOR_EVENT  event_locator;
    XUCHAR                  max_events=1;
    NDS_TIME                current_time;

    if(stat==XSTATUS_OK)
    {
        stat = GetUtcNdsCurrentTime(&current_time);
    }

    if(stat==XSTATUS_OK)
    {
        event_info.event_start_day = current_time.mjd;
        event_info.event_start_time = current_time.mutc;

         if ( APISchEventServiceGroup(
                                &service_info,
                                0,
                                0,
                                &event_info,
                                &max_events,
                                XTRUE)!=X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1>schedule information is not ready yet. Proceeding with invalid event ID" );
            event_info.event_id = 0xFFFF;

        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1>schedule information is available" );
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if(stat==XSTATUS_OK)
    {
        event_ref.service_id = service_info.service_id;
        event_ref.transport_stream_id = service_info.transport_stream_id;
        event_ref.original_network_id = service_info.original_network_id;
        event_ref.event_id = event_info.event_id;

        XDEBUG_LOW_REPORT_4 (
            0u,
            "<TAG1> service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
            event_ref.service_id,
            event_ref.transport_stream_id,
            event_ref.original_network_id,
            event_ref.event_id );


        stat = XMW_LOCATOR_EVENT_Make(
                            XTRUE,
                            event_ref,
                            &event_locator);

        XDEBUG_LOW_REPORT_2 (0u, "After creating locator event_id=%x%x ",
            event_locator.event_id[0],
            event_locator.event_id[1]);

    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );


    if(stat==X_OK)
    {
        if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                    &event_locator,
                                    RBRecSrc)==XNULL )
        {
            stat = XSTATUS_ERROR;
        }
    }
    XDEBUG_LOW_REPORT_1(0u,"RB  end stat=%d \n",stat);

    ASSERT_STAT

    return RB_STAT(stat);

}//RBGetCurrentEventForService


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandleStopRecordMsg(  _in_ XCONNECTION        xconn,
                                        _in_ XPROGRAM_ID        prog_id,
                                        _in_ XBOOL              busyStopRB){
/*!<
  \Description: Do the required stuff when Review Buffer record/playback was stopped.
                After channel change or end of playback of split file
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbHandleStopRecordMsg")

    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR;
    XSTATUS         lock_stat=X_ERROR;
    XCATHANDLE      hCatalog;
    XPROGHANDLE     hProgram;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR          drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XDURATION       end_time=XDURATION_NULL;
    XDURATION       lastCutPosition=XDURATION_NULL;
    XBOOL           is_used=XFALSE;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    XLOCATOR_EVENT  RB_event_ref;
    XLOCATOR        temp_locator1;
    XLOCATOR        destLocator;
    XCONNECTION     usedXconn=XCONNECTION_INVALID;
    XBOOL           isPVREnabled = XTRUE;
    XPVR_ENABLED_INFO   enabledInfo;        /* which PVR activity is enabled/disabled */
    XBOOL           isInSplit=XFALSE;
    XBOOL           IsCDTriggeredStop=XFALSE;
    PSC_EVENT_DATA  EventData;
    XRECORD_REASON  reason;
    XBOOL           force_cleanup=XFALSE;
    XBOOL           is_stopped_for_split = XTRUE;

    SERVICE_REF     service_info={0};
    MW_EVENT_REF    mw_event_ref;
    XLOCATOR_EVENT  event_locator;
    XDATA           data = {NULL};
    XLOCATOR        RBRecSrc;
    XBOOL           valid_event_id = XFALSE;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
    XUSHORT             NoOfUsers = 0;


    XDEBUG_LOW_REPORT_0 (0u,"Inside RbHandleStopRecordMsg" );

    if (stat == X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);

    RbGetNoOfUsers(rbHandle, &NoOfUsers);

    XDEBUG_LOW_REPORT_3 (0u, "(RBLC_1001)stopped xcon:%d rbHandle:%d stat:%d", xconn, rbHandle, stat );
    if(RbGetIsStopForSplit(rbHandle)==XFALSE)
    {
        is_stopped_for_split = XFALSE;
        rbHandle = ReviewBuffer[UPPER_16(rbHandle)].stopping_rb_handle;
        XDEBUG_LOW_REPORT_1 (0u, "After processing, rbHandle:%d", rbHandle );
    }

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }

    /* if there is some RB associated with the recording stopped */
    if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        stat = RbGetCatalogHandle(rbHandle, &hCatalog);

        if (stat==X_OK)
        {
            lock_stat=XCATALOG_Lock(hCatalog);
            stat=lock_stat;
        }
        if (stat == X_OK)
            handle_stat = XCATALOG_FindById (hCatalog, &hProgram, prog_id);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        XDEBUG_LOW_REPORT_3 (0u, "Current Program of RB is %d handle %d stat:%d", prog_id, hProgram, stat );

        if (stat==X_OK && CATALOG_IsReviewBuffer(hCatalog, hProgram))
        {
            if (stat==X_OK)
                stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

            if (stat==X_OK)
                stat=RbSetIsInSplit(rbHandle,XFALSE);

            if (stat==X_OK)
                stat=XCATALOG_GetPropString (hCatalog ,hProgram ,E_XCATALOG_PROP_FILE_NAME, file_name);

            if (stat==X_OK)
                stat=RbSetIsStopping(rbHandle,XTRUE,xconn);

            XDEBUG_LOW_REPORT_2 ( 0u, "(RBLC_1001)FileName of RB recording being stopped is :%s stat:%d", file_name, stat );
            if (stat==X_OK)
                stat=RB_GetRecordReason(rbHandle,&reason);

            if ((stat == X_OK) && (reason == E_XREC_ERR_REASON_FILE_ERROR))
                force_cleanup=XTRUE;

            if (stat==X_OK)
                stat=PVR_isFileUsedByXcon(xconn,file_name,&is_used,&usedXconn);

            if (stat==X_OK)
                stat = XCATALOG_GetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RB_END_TIME_EVENT, (XULONG *) &end_time);

            XDEBUG_LOW_REPORT_5(0u, "(RBLC_1001)FileName:%s is_used:%d usedXconn:%d end_time:%d stat:%d", file_name, is_used, usedXconn, end_time, stat );


            if (stat==X_OK && end_time == 0)
            {
                stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, full_file_name);

                if (stat == X_OK)
                      stat = PANEL_GetFileDuration(full_file_name, &end_time);

                XDEBUG_LOW_REPORT_2 ( 0u, "stat:%d end_time:%d", stat, end_time );

                if (stat == X_OK)
                    stat = CATALOG_SetPropNumberInternal (hCatalog, hProgram,E_XCATALOG_PROP_RB_END_TIME_EVENT, end_time,XTRUE);
            }

            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (hCatalog, hProgram,E_XCATALOG_PROP_EIT_END_OFFSET, end_time,XTRUE);

            if(stat == X_OK)
                stat=RbGetIsInSplit(rbHandle,&isInSplit);

            if(stat == X_OK )
                IsCDTriggeredStop = ReviewBuffer[UPPER_16(rbHandle)].is_rb_stopped_by_cd;

            XDEBUG_LOW_REPORT_2 (0u, "IsCDTriggeredStop:%d stat:%d", IsCDTriggeredStop, stat );

            if ((stat==X_OK) && (!is_used))
            {
                XDEBUG_LOW_REPORT_1 (0u,"(RBLC_1001)The stopped file %s is not being used by playback", file_name );
                {
                    XDEBUG_LOW_REPORT_0 (0u,"Playback doesn't exists. So cleanup will be done by EPG" );
                }

                /* not updating the RB record xconnection to XCONNECTION_INVALID since we need it in RbcleanupRBfile() unless rb stop is due to PVR disabled */
                if (stat == X_OK){
                    stat = RbReleaseRcmTuner(rbHandle);
                }
                if (stat == X_OK) {
                    stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
                }

                XDEBUG_LOW_REPORT_3 (0u, "isPvrEnabled:%d enable_type:%d stat:%d", isPVREnabled, enabledInfo.enabled_type, stat );

                if ((stat == X_OK) && (((isPVREnabled == XFALSE) &&
                    (enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL || enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY)) || force_cleanup == XTRUE))
                {
                    if((isPVREnabled == XFALSE) && (force_cleanup != XTRUE))
                        XDEBUG_LOW_REPORT_1 ( 0u, "Since RB is stopped as a part of XPVR_SetEnable (XFALSE) PVR itself cleans up the RB %d", rbHandle );
                    else if(force_cleanup == XTRUE)
                        XDEBUG_LOW_REPORT_1 ( 0u, "Cleaning up the RB since there was an error  %d", rbHandle );
                    RbcleanupRBfile(rbHandle, XTRUE);
                }
                ASSERT_STAT
            }
            else
            {
                XDEBUG_LOW_REPORT_1 (0u,"(RBLC_1001)The stopped file %s is being used by playback", file_name );

                if (stat==X_OK)
                {
                    if (RbGetIsStopForSplit(rbHandle)==XTRUE)
                    {
                        XDEBUG_LOW_REPORT_1 (0u, "(RBLC_1001)Rb %d is stopped as a part of split operation", rbHandle );

                        stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);

                        if (stat==X_OK)
                            stat=RbSetRecordXcon(rbHandle,XCONNECTION_INVALID);

                        if (stat==X_OK && (RB_isLP_Mode(rbHandle) == XFALSE))
                        {
                            stat=RbGetLastCutPosition(rbHandle,&lastCutPosition);

                            if (stat==X_OK)
                                stat=RbSetLastSplitCutPosition(rbHandle,lastCutPosition);

                            if (stat==X_OK)
                                stat=RbSetLastCutPosition(rbHandle,XDURATION_NULL);

                            XDEBUG_LOW_REPORT_0(0u,"RB -> start a new Review Buffer \n");

                            stat=RbSetIsInSplit(rbHandle,XTRUE);

                            if (stat==X_OK)
                            {
                                stat=RB_GetDestination(rbHandle,&destLocator);
                            }
                            /*After split Starting RB in Current Event with same rbHandle as that of stopping rbHandle*/
                            if(stat == X_OK)
                            {
                                data.data=(XUCHAR*)&event_locator;
                                data.length=sizeof(event_locator);

                                if(stat == X_OK)
                                {
                                    stat = XCATALOG_GetPropData(hCatalog,hProgram,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
                                }

                                if(stat==X_OK)
                                {
                                    stat = XMW_LOCATOR_ReadEvent((const XLOCATOR  *)&event_locator, &valid_event_id, &mw_event_ref );
                                }

                                service_info.service_id=mw_event_ref.service_id;
                                service_info.transport_stream_id= mw_event_ref.transport_stream_id ;
                                service_info.original_network_id= mw_event_ref.original_network_id;

                                if(stat == X_OK)
                                {
                                    stat=RBGetCurrentEventForService(service_info,&RBRecSrc);
                                }


                                if(stat==X_OK)
                                {
                                    EventData.rb_data.rb_handle = rbHandle;

                                    stat = XTV_Notify(
                                                E_PSC_EVENT_SPLIT_OCCURRED,
                                                &EventData );

                                    XDEBUG_LOW_REPORT_1 (
                                                0u,
                                                "notified E_PSC_EVENT_SPLIT_OCCURRED for rb:%d",
                                                rbHandle );
                                }

                                XDEBUG_LOW_REPORT_0 (0u,"(RBLC_1001) Starting second RB file after split");

                                XDEBUG_LOW_REPORT_1 (0u,"rbHandle %d",rbHandle);


                                /* Since in case of split, we stop and restart the record on the same src,
                                    RB_Start() will return the same rbHandle as that of stopping rbHandle */
                                if(stat==X_OK)
                                {
                                    stat = RB_Start(
                                                &RBRecSrc,
                                                &destLocator,
                                                XCONNECTION_INVALID,
                                                &rbHandle);
                                }

                                XDEBUG_LOW_REPORT_2 (0u,"RB_Start returned stat %d rbHandle %d",stat, rbHandle);
                            }
                        }
                    }
                    else if (stat==X_OK)
                    {
                        XDEBUG_LOW_REPORT_1 (0u, "(RBLC_1001)RB %d is stopped as a part of normal RB stop", rbHandle );

                        stat=RbClrRecordRbHandle(rbHandle);

                        if (stat == X_OK)
                            stat= RbReleaseRcmTuner(rbHandle);

                        XDEBUG_LOW_REPORT_0(0u,"RB -> stop rb while play but do not start new one \n");
                    }
                }
                ASSERT_STAT
            }

            stat=RbSetIsStopForSplit(rbHandle,XFALSE);

            stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);

            stat=SCHEDULER_Update();

            if(is_stopped_for_split==XFALSE)
            {
                if(IsCDTriggeredStop)
                {
                    EventData.rb_data.rb_handle = rbHandle;
                    XTV_Notify(E_PSC_EVENT_RB_STOPPED,&EventData);
                    XDEBUG_LOW_REPORT_1 ( 0u, "notifying E_PSC_EVENT_RB_STOPPED %d to PVR", rbHandle );

                }
                else
                {
                    EventData.rb_data.rb_handle = rbHandle;
                    XTV_Notify(E_PSC_EVENT_RB_STOPPED,&EventData);
                    XDEBUG_LOW_REPORT_1 ( 0u, "notifying E_PSC_EVENT_RB_STOPPED %d to PVR", rbHandle );
                    if(isInSplit == XTRUE)
                    {
                        stat=XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,xconn,E_XREC_ERR_REASON_RESTARTED,XCLIENT_ILLEGAL_ID,&destLocator);
                    }
                    else
                    {
                        stat=XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,xconn,E_REC_ERR_REASON_OKAY,XCLIENT_ILLEGAL_ID,&destLocator);
                    }
                    XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD prog_id:%d, xcon:%d \n", prog_id, xconn);
                }
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u, "stopped program is not an RB program stat:%d", stat );
        }

        if (handle_stat==X_OK)
            handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);

        if (stat==X_OK)
            stat=handle_stat;

        if (lock_stat==X_OK)
        {
            lock_stat=XCATALOG_Unlock(hCatalog);
        }
        if (stat==X_OK) {
            stat=lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_1(0u,"RB  end stat=%d \n",stat);

    ASSERT_STAT

    return RB_STAT(stat);
} // RbHandleStopRecordMsg


/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbcleanupRBfile(    _in_ RB_HANDLE      rbHandle,
                                    _in_ XBOOL          busyStopRB)
{
/*!<
  \Description: Cleans up a stopped RB's file( Saves the SFRB & deletes the temp RB events).
  \Parameters:
  \ - rbHandle : Stopped RB handle whoes file need to be cleaned up.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbcleanupRBfile")

    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR;
    XSTATUS         lock_stat=X_ERROR;
    XSTATUS         RB_cleanup_status= XSTATUS_OK;
    XCATHANDLE      hCatalog;
    XPROGHANDLE     hProgram;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XBOOL           is_used=XFALSE;
    XBOOL           b_IsRbXconnsReleased=XFALSE;
    XBOOL           recXconnActive=XFALSE;
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    XCONNECTION     usedXconn=XCONNECTION_INVALID;
    XPROGRAM_ID     prog_id = XPROGRAM_ID_ILLEGAL;
    XLOCATOR        destLocator;
    XBOOL           SFRB_Exist = XFALSE;
    XCONNECTION     curXconn = XCONNECTION_INVALID;
    XBOOL           IsCDTerminatedRB = XFALSE;
    PSC_EVENT_DATA  event_data;
    /* check is the input RB handle valid*/
    if (stat == X_OK && rbHandle==RB_HANDLE_ILLEGAL){
        stat = XSTATUS_INVALID_PARAMS;
    }

    XDEBUG_LOW_REPORT_1 (0u,"RbcleanupRBfile is called rb:%ld", rbHandle );

    if (stat==X_OK){
        stat = RbGetCatalogHandle(rbHandle, &hCatalog);
    }

    if (stat==X_OK){
        lock_stat=XCATALOG_Lock(hCatalog);
        stat=lock_stat;
    }

    /* Retrieve the last program which was recording when RB was stopped */
    /*TODO: put the reason as to why the check on prog id is requirwd; i still feel this check is not required*/
    if (stat==X_OK)
    {
        stat=RB_GetProgram(rbHandle, &prog_id);
    }

    IsCDTerminatedRB = RB_IsCDTerminatedRB(rbHandle);

    XDEBUG_LOW_REPORT_3 (0u, "stat:%d current_rb_program:%d IsCDTerminatedRB:%d", stat, prog_id, IsCDTerminatedRB );

    if(prog_id!=XPROGRAM_ID_ILLEGAL)
    {
        if (stat == X_OK)
        {
            handle_stat = XCATALOG_FindById (hCatalog, &hProgram, prog_id);
            if ((handle_stat != X_OK) && (stat == X_OK))
            {
                stat = handle_stat;
            }
        }
        if (stat==X_OK)
        {
            stat=XCATALOG_GetPropString (hCatalog ,hProgram ,E_XCATALOG_PROP_FILE_NAME, file_name);
        }
        if (stat==X_OK)
        {
            stat=PVR_isFileUsedByXcon(recRbXconn,file_name,&is_used,&usedXconn);
        }
        XDEBUG_LOW_REPORT_7(0u,"stat:%d rbHandle:%d prog_id:%d hProgram:%d filename:%s is_used:%d usedXconn:%d",
                        stat, rbHandle, prog_id, hProgram, file_name, is_used, usedXconn);

        if (stat==X_OK)
            stat=RbSetIsStopping(rbHandle,XTRUE,recRbXconn);
        if (stat==X_OK)
            stat=RB_GetRecordXcon(rbHandle,&recRbXconn);

        if ((stat==X_OK) && (recRbXconn != XCONNECTION_INVALID))
            stat=RB_IsXconnActive(recRbXconn, &recXconnActive);

           // stat=RbIsXconnsReleased(recRbXconn,&b_IsRbXconnsReleased);
            if(recRbXconn == XCONNECTION_INVALID)
                curXconn = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn;
            else
                curXconn =  recRbXconn;

            stat=RbIsXconnsReleased(curXconn, &b_IsRbXconnsReleased);

        XDEBUG_LOW_REPORT_4(0u,"stat:%d Xconn:%d record XconnActive:%d b_IsRbXconnsReleased:%d",
                        stat, curXconn,recXconnActive, b_IsRbXconnsReleased);

        /* At this stage, file should not be used by any any xconnection so that it can be cleaned up &
         * RB should have no active xconnection so that RB handle can be freed */
        if ((stat==X_OK) && (!is_used) && (!recXconnActive) && (b_IsRbXconnsReleased))
        {
            /*CQ464325*/
            if (stat == X_OK)
                stat = RB_IsExistSFRBEvents(rbHandle, &SFRB_Exist);

            XDEBUG_LOW_REPORT_1 (0u,"RbcleanupRBfile file_name %s is being not in use. So cleanup done", file_name );

            /* file is not used. Save marked events and delete others.*/
            if ((stat==X_OK) && (SFRB_Exist == XTRUE))
            {
                XDEBUG_LOW_REPORT_0(0u, "RB_SaveEvents called from RbcleanupRBfile" );

                stat = RB_SaveEvents (  rbHandle,
                                        file_name,
                                        recRbXconn,
                                        0,
                                        XTRUE,
                                        busyStopRB,
                                        XFALSE); /* bScanWholeRbFile */
            }

            if (stat == X_OK)
                stat=RbDeleteReviewBufferItems(rbHandle);

            XDEBUG_LOW_REPORT_2 (0u, "Deleting review buffer items for RB %d returns %d", rbHandle, stat );

            if (stat == X_OK)
                stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);

            if (stat == X_OK)
                stat=RbDeleteFiles(rbHandle);

            if (stat==X_OK)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Calling RbClrRbJob rbHandle:%d", rbHandle );

                stat=RbClrRbJob(rbHandle);

                if(stat==X_OK)
                {
                    RB_SetClientProfile(rbHandle, XPVR_RB_CLIENT_PROFILE_INVALID);
                }

                if (stat == X_OK)
                    stat=RbCleanCatalog(rbHandle,XPROGRAM_ID_ILLEGAL);

                if (stat == X_OK)
                    stat=RbClrRbHandle(rbHandle);


                if((stat==X_OK)&&(IsCDTerminatedRB==XFALSE))
                {
                    if (stat==X_OK)
                        stat=RB_GetDestination(rbHandle, &destLocator);

                    if(stat==X_OK)
                        stat=XPVR_XCLIENT_NotifyEventByDestination(
                                            E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE,
                                            recRbXconn,
                                            XSTATUS_OK,
                                            XCLIENT_ILLEGAL_ID,
                                            &destLocator);

                    XDEBUG_LOW_REPORT_3(0u,"E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE prog_id:%d, xcon:%d stat:%d\n", prog_id, recRbXconn, stat);
                }

                if(stat==X_OK)
                {
                    stat = XTV_Notify(E_PSC_EVENT_RB_CLEANED_UP, &event_data);
                }

                MIL_LOG_3(
                    stat,
                    STOPPED_RB__PROG_ID_d_REC_XCON_d_PLAY_XCON_d,
                    prog_id,
                    recRbXconn,
                    XCONNECTION_INVALID);
            }
            ASSERT_STAT
        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u,"RbcleanupRBfile file_name %s is being in use", file_name );

            /* File is in use/RB xconn is still active, but should not be at this stage. */
            /* MSCQ602006:Coding error corrected*/
            if(stat == X_OK)
            {
                RB_cleanup_status = XSTATUS_IN_USE;
            }
            else
            {
                RB_cleanup_status = stat;
            }

            /*
            * This part of code will be executed when
            *       1)  In multi user environment, when one user stopped the RB and clean's RB file.
            *           Action required : Only his session should be cleaned
            *
            *       2)  In single user environment, RB cleanup is requested but still RB is in progress
            *           Action required : No clean is needed
            */


            if((stat==X_OK)&&(IsCDTerminatedRB==XFALSE))
            {
                if (stat==X_OK)
                    stat=RB_GetDestination(rbHandle, &destLocator);
                if (stat==X_OK)
                    stat=RB_GetRecordXcon(rbHandle,&recRbXconn);

                XDEBUG_LOW_REPORT_2 (
                    0u,
                    "stat:%d recRbXConn:%d sending E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE",
                    stat,
                    recRbXconn );

                if(stat==X_OK)
                    stat=XPVR_XCLIENT_NotifyEventByDestination(
                                        E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE,
                                        recRbXconn,
                                        RB_cleanup_status,
                                        XCLIENT_ILLEGAL_ID,
                                        &destLocator);
            }

            //if(stat==X_OK)
            {
                //RB_SetClientProfile(rbHandle, XPVR_RB_CLIENT_PROFILE_INVALID);
            }
            if(stat==X_OK)
            {
                stat = RbClrPlayRbHandle(rbHandle);
            }
            RbFreeUser(rbHandle);
        }

        if(stat==X_OK){
            stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);
        }


        if (stat == X_OK)
            stat=RbDeleteFiles(rbHandle);

        if (stat == X_OK){
            stat=SCHEDULER_Update();
        }
        /* Commented ss per EPG's requirement posting the notification only on success case */



        if(stat==X_OK)
        {
            stat = XTV_Notify(E_PSC_EVENT_RB_CLEANED_UP, &event_data);
        }



        if (handle_stat==X_OK){
            handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);
        }

        if (stat==X_OK){
            stat=handle_stat;
        }
    }

    if (lock_stat==X_OK){
        lock_stat=XCATALOG_Unlock(hCatalog);
    }

    if (stat==X_OK){
        stat=lock_stat;
    }

     XDEBUG_LOW_REPORT_1(0u,"end stat=%d \n",stat);

    ASSERT_STAT

    return RB_STAT(stat);
} // RbcleanupRBfile


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePropStartTimeOffsetChanged( _in_ XPROGRAM_ID        prog_id){
/*!<
  \Description: Do the required stuff when Review Buffer record/playback was stopped.
                After channel change or end of playback of split file
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbHandlePropStartTimeOffsetChanged")

    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR, prev_handle_stat = X_ERROR;
    XSTATUS         lock_stat=X_ERROR;
    XCATHANDLE      hCatalog;
    XPROGHANDLE     hProgram;
    XPROGHANDLE     prev_hProgram;
    XPROGRAM_ID     prevProgId=XPROGRAM_ID_ILLEGAL;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    XCONNECTION     eventXconn=XCONNECTION_INVALID;
    XDURATION       start_skevt_time = XDURATION_MAX;
    XDURATION       end_skevt_time = XDURATION_MAX;

    if (stat == X_OK) {
        stat = RbGetCatalogHandle(RB_HANDLE_ILLEGAL, &hCatalog);
    }
    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(hCatalog);
        stat=lock_stat;
    }
    if (stat == X_OK)
        handle_stat = XCATALOG_FindById (hCatalog, &hProgram, prog_id);

    if (handle_stat==X_OK && stat==X_OK && CATALOG_IsReviewBuffer(hCatalog, hProgram)){

        if (stat==X_OK)
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)& start_skevt_time);
        if (stat==X_OK)
            stat=Record_FindByProgram(prog_id,&recHandle);
        if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}

        if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL){
            stat=Record_GetXcon(recHandle,&eventXconn);
            if (stat==X_OK)
                stat=RB_FindByXconn(eventXconn,&rbHandle);
            if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
        }
        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
            stat=RbGetPrevReviewBufferProgID(hCatalog, hProgram, &prevProgId);
            if (stat==X_OK && prevProgId!=XPROGRAM_ID_ILLEGAL){
                prev_handle_stat=XCATALOG_FindById (hCatalog,&prev_hProgram,prevProgId);
                if ((prev_handle_stat!=X_OK)&&(stat==X_OK))
                    stat=prev_handle_stat;
                if (stat==X_OK && RB_IS_DURATION_VALID(start_skevt_time)) {
                    stat = XCATALOG_GetPropNumber (hCatalog, prev_hProgram, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)& end_skevt_time);
                    if (stat == X_OK && !RB_IS_DURATION_VALID(end_skevt_time) )
                        stat = CATALOG_SetPropNumberInternal (hCatalog, prev_hProgram, E_XCATALOG_PROP_SCHEDULED_END_OFFSET,(XULONG) start_skevt_time, XTRUE);
                }
                if (prev_handle_stat==X_OK)
                    prev_handle_stat=XCATALOG_FreeProgramHandle(hCatalog,prev_hProgram);
            }
        }
    }

    if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle(hCatalog, hProgram);

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(hCatalog);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    XDEBUG_LOW_REPORT_1(0u,"RB  end stat=%d \n",stat);

    ASSERT_STAT

    return RB_STAT(stat);
} // RbHandleStopRecordMsg

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateStartSavePoint(  _in_ RB_HANDLE          rbHandle,
                                            _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _out_   XDURATION       *start_save_point)
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbCalculateStartSavePoint")

    XSTATUS         stat = X_OK; /*function status*/
    XSTATUS         cat_lock_stat=X_ERROR;
    XBOOL           start_auto_guard_time = XFALSE;

    XDURATION       curr_start_skevt_time = XDURATION_MAX;
    XDURATION       curr_start_eit_time = XDURATION_MAX;
    XDURATION       curr_start_ext_time = XDURATION_NULL;
    XDURATION       curr_start_min_time = XDURATION_NULL;
    XDURATION       curr_record_start_pos = XDURATION_MAX;

    UNUSED_ARG(rbHandle)

    *start_save_point = XDURATION_NULL;

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK)
        stat=XSETUP_GetStartAutoRecordGuardTime(&start_auto_guard_time);


    if (stat == X_OK)
        stat = RbGetProgramExtStartTime (cat_handle, prog_handle, &curr_start_ext_time);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)& curr_start_eit_time);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)& curr_start_skevt_time);
    if (stat==X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *) & curr_record_start_pos);

    XDEBUG_LOW_REPORT_6(0u,"prog_handle=%d, skevt_t=%d, eit_t=%d, ext_t=%d, record_start_pos=%d, stat=%d\n",prog_handle,curr_start_skevt_time,curr_start_eit_time,curr_start_ext_time,curr_record_start_pos,stat);

    if (stat == X_OK && RB_IS_DURATION_VALID(curr_start_eit_time) && RB_IS_DURATION_VALID(curr_start_skevt_time)){
        if (stat == X_OK && start_auto_guard_time == XTRUE){
            curr_start_min_time = min((curr_start_skevt_time - curr_start_ext_time),curr_start_eit_time);
        }
        else if (stat == X_OK && start_auto_guard_time == XFALSE){
            curr_start_min_time = curr_start_skevt_time - curr_start_ext_time;
        }
    }
    else if (stat == X_OK && !RB_IS_DURATION_VALID(curr_start_eit_time) && RB_IS_DURATION_VALID(curr_start_skevt_time)){
        curr_start_min_time = curr_start_skevt_time - curr_start_ext_time;
    }
    else if (stat == X_OK){ /* curr_start_eit_time default == XDURATION_MAX, curr_record_start_pos default == XDURATION_MAX */
        curr_start_min_time = min(curr_start_eit_time,curr_record_start_pos);
    }

    if (stat == X_OK)
        *start_save_point = curr_start_min_time;

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_7(0u,"prog_handle=%d, auto_SGT=%d, skevt_t=%d, eit_t=%d, ext_t=%d, start_save_point=%d, stat=%d\n",prog_handle,start_auto_guard_time,curr_start_skevt_time,curr_start_eit_time,curr_start_ext_time,*start_save_point,stat);

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateEndSavePoint(    _in_ RB_HANDLE          rbHandle,
                                            _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _out_   XDURATION       *end_save_point)
/*!<
  \Description: Calculate
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbCalculateEndSavePoint")

    XSTATUS         stat = X_OK; /*function status*/
    XSTATUS         tmp_handle_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE     tmp_prog_handle;
    XULONG          catalog_size;
    XULONG          i=0, j=0;
    int             prioritiesDiff = 0;
    XBOOL           next_is_RBsave = XFALSE;
    XBOOL           is_CatSaveRB = XFALSE;
    XBOOL           end_auto_guard_time = XFALSE;
    XBOOL           start_auto_guard_time = XFALSE;
    XBOOL           isBackToBack = XFALSE;
    XBOOL           isSameFile = XFALSE;
    XDURATION       next_start_ext_time = XDURATION_NULL;
    XDURATION       next_start_skevt_time = XDURATION_MAX;
    XDURATION       next_start_eit_time = XDURATION_MAX;
    XDURATION       next_record_start_pos = XDURATION_MAX;

    XDURATION       curr_end_ext_time = XDURATION_NULL;
    XDURATION       curr_end_skevt_time = XDURATION_MAX;
    XDURATION       curr_start_skevt_time = XDURATION_MAX;
    XDURATION       curr_end_eit_time = XDURATION_MAX;
    XDURATION       curr_start_eit_time = XDURATION_MAX;
    XDURATION       curr_duration = XDURATION_NULL;
    XDURATION       curr_last_save_record = XDURATION_NULL;
    XDURATION       curr_record_start_pos = XDURATION_MAX;

    XDURATION       next_start_min_time = XDURATION_NULL, curr_end_max_time = XDURATION_NULL;

    XDURATION       file_duration = XDURATION_NULL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          tmp_file_name[XFILE_NAME_MAX_LEN];
  XUCHAR                full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR        drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     tmp_prog_id=XPROGRAM_ID_ILLEGAL;

    *end_save_point = XDURATION_NULL;

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK)
    {
#ifdef XTVSER_FEATURE_EGT_EXTENSION
        stat=CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &end_auto_guard_time);
#else
        stat=XSETUP_GetEndAutoRecordGuardTime (&end_auto_guard_time);
#endif /* XTVSER_FEATURE_EGT_EXTENSION */
    }
    if (stat == X_OK)
        stat=XSETUP_GetStartAutoRecordGuardTime (&start_auto_guard_time);

    XDEBUG_LOW_REPORT_3(0u,"-1- end_auto_guard_time=%d,  start_auto_guard_time=%d, stat=%d\n",
                    end_auto_guard_time,start_auto_guard_time,stat);

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & prog_id);
    if (stat == X_OK)
        stat = RbGetProgramExtEndTime (cat_handle, prog_handle, &curr_end_ext_time);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)& curr_start_eit_time);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *)& curr_end_eit_time);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)& curr_start_skevt_time);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)& curr_end_skevt_time);
    if (stat==X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *) & curr_record_start_pos);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *)& curr_duration);
    if (stat==X_OK)
        stat=CATALOG_IsSaveRequestFromRB (cat_handle,prog_handle,&is_CatSaveRB);
    if (stat==X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *) & curr_last_save_record);


    if (stat==X_OK)
        stat = CATALOG_GetProgramFileName(cat_handle,prog_handle,file_name);
    if (stat == X_OK)
    stat = RB_GetRbDriveLetter(rbHandle, drive_letter);
    if (stat == X_OK)
      stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, full_file_name);
  if (stat == X_OK)
        stat=PANEL_GetFileDuration(full_file_name, &file_duration);

    XDEBUG_LOW_REPORT_6(0u,"-2- prog_handle=%d, end_ext_t=%d, end_eit_t=%d, end_skevt_t=%d, record_start_pos=%d, stat=%d\n",
                    prog_handle,curr_end_ext_time,curr_start_eit_time,curr_end_skevt_time,curr_record_start_pos,stat);

    if (stat==X_OK && !RB_IS_DURATION_VALID(curr_end_eit_time) ){
        curr_end_eit_time = file_duration;
        XDEBUG_LOW_REPORT_1(0u,"curr_end_eit_time = file_duration = %d\n",curr_end_eit_time);
    }
    if (stat==X_OK && !RB_IS_DURATION_VALID(curr_end_skevt_time) ){
        curr_end_skevt_time = file_duration;
        XDEBUG_LOW_REPORT_1(0u,"curr_end_skevt_time = file_duration = %d\n",curr_end_skevt_time);
    }

    /* Handle max end time of current event with no limitation of next event */
    if (stat==X_OK && end_auto_guard_time==XTRUE){  /* case of auto GT */
        curr_end_max_time = max ((curr_end_skevt_time+curr_end_ext_time),curr_end_eit_time);
    }
    else if (stat==X_OK && end_auto_guard_time==XFALSE){    /* case of manual GT */
        curr_end_max_time = curr_end_skevt_time+curr_end_ext_time;
    }

    if (stat == X_OK)   /* default value of *end_save_point */
        *end_save_point = min(curr_end_max_time, file_duration);

    if (stat == X_OK && curr_last_save_record > XDURATION_NULL && is_CatSaveRB == XFALSE){
        *end_save_point = min(*end_save_point,curr_last_save_record);
    }

    XDEBUG_LOW_REPORT_7(0u,"-3- prog_handle=%d, end_ext_t=%d, end_eit_t=%d, end_skevt_t=%d, record_start_pos=%d, end_save_point=%d, stat=%d\n",
                    prog_handle,curr_end_ext_time,curr_end_eit_time,curr_end_skevt_time,curr_record_start_pos,*end_save_point,stat);

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, & catalog_size);

    if (stat == X_OK)
        stat = XCATALOG_GetIndex(cat_handle, prog_handle, &i);

    for(j=(i+ 1) ; j < catalog_size && stat == X_OK ; j++)
    {
        tmp_handle_stat = XCATALOG_GetItem(cat_handle, &tmp_prog_handle, j);

        if (tmp_handle_stat == X_OK)
            stat = XCATALOG_GetPropNumber (cat_handle, tmp_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & tmp_prog_id);

        if (tmp_handle_stat==X_OK && tmp_prog_id!=prog_id && CATALOG_IsReviewBuffer(cat_handle, tmp_prog_handle)){

            if (stat==X_OK)
                stat=CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,tmp_prog_handle,&next_is_RBsave);

            if (stat==X_OK)
                stat = CATALOG_GetProgramFileName(cat_handle,tmp_prog_handle,tmp_file_name);
            if (stat==XCATALOG_ERR_FILE_DOESNT_EXIST) { /* Should check if to ignore error or just assert */
                XDEBUG_LOW_REPORT_2(0u,"!!!!! ERROR there is no File Name event prog_handle=%d, stat=%d \n",prog_handle,stat);
                /*ASSERT_STAT*/
                stat = X_OK;    /* Ignore Error */
            }

            if (stat==X_OK && ( (strncmp((char *)file_name,(char *)tmp_file_name,XFILE_NAME_MAX_LEN)==0)
                                || (strncmp((char *)file_name,(char *)"",XFILE_NAME_MAX_LEN)==0) ) )
                isSameFile=XTRUE;
            else
                isSameFile=XFALSE;

            if (stat==X_OK && next_is_RBsave==XTRUE && isSameFile==XTRUE){
                if (stat == X_OK)
                    stat = RbGetProgramExtStartTime (cat_handle, tmp_prog_handle, &next_start_ext_time);
                if (stat == X_OK)
                    stat = XCATALOG_GetPropNumber (cat_handle, tmp_prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)& next_start_eit_time);
                if (stat == X_OK)
                    stat = XCATALOG_GetPropNumber (cat_handle, tmp_prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)& next_start_skevt_time);
                if (stat==X_OK)
                    stat = XCATALOG_GetPropNumber (cat_handle, tmp_prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *) & next_record_start_pos);

                    /* the next event has not started yet in body */
                XDEBUG_LOW_REPORT_6(0u,"-4- tmp_prog_handle=%d, start_ext_t=%d, start_eit_t=%d, start_skevt_t=%d, record_start_pos=%d, stat=%d\n",
                                    tmp_prog_handle,next_start_ext_time,next_start_eit_time,next_start_skevt_time,next_record_start_pos,stat);

                if (stat==X_OK && !RB_IS_DURATION_VALID(next_start_eit_time) ){
                    next_start_eit_time = file_duration;
                    XDEBUG_LOW_REPORT_1(0u,"next_start_eit_time = file_duration = %d\n",next_start_eit_time);
                }
                if (stat==X_OK && !RB_IS_DURATION_VALID(next_start_skevt_time) ){
                    next_start_skevt_time = file_duration;
                    XDEBUG_LOW_REPORT_1(0u,"next_start_skevt_time = file_duration = %d\n",next_start_skevt_time);
                }

                if (stat == X_OK)
                    stat = RbCalculateStartSavePoint(rbHandle,cat_handle,tmp_prog_handle,&next_start_min_time);

                    XDEBUG_LOW_REPORT_3(0u,"-5- next_start_min_time=%d, end_save_point=%d, stat=%d\n",
                    next_start_min_time,*end_save_point,stat);

                if (stat == X_OK && next_start_min_time < *end_save_point){

                    stat = PSC_RCM_ComparePriority( prog_id, E_RECORD_STATE_BODY, tmp_prog_id,  E_RECORD_STATE_BODY, &prioritiesDiff);

                    if (stat == X_OK)
                        stat = RbIsEventsBackToBack(cat_handle,prog_handle,tmp_prog_handle,&isBackToBack);

                    XDEBUG_LOW_REPORT_5(0u,"-6- prog_handle=%d, tmp_prog_handle=%d, prioritiesDiff=%d, isBackToBack=%d, stat=%d\n",prog_handle,tmp_prog_handle,prioritiesDiff,isBackToBack,stat);

                    if (stat == X_OK && isBackToBack ==XTRUE){
                        if (start_auto_guard_time ==XTRUE){
                            next_start_min_time = min(next_start_skevt_time, next_start_eit_time);
                        }
                        else {  /* if (start_auto_guard_time ==XFALSE) */
                            next_start_min_time = next_start_skevt_time;
                        }

                        if (end_auto_guard_time ==XTRUE){
                            curr_end_max_time = max(curr_end_skevt_time, curr_end_eit_time);
                        }
                        else {  /* if (end_auto_guard_time ==XFALSE) */
                            curr_end_max_time = curr_end_skevt_time;
                        }

                        if (prioritiesDiff >= 0){   /* prog_handle >= tmp_prog_handle */
                            *end_save_point = max(curr_end_max_time, next_start_min_time);

                            XDEBUG_LOW_REPORT_4(0u,"-7- max(curr_end_max_time=%d, next_start_min_time=%d) = %d, stat=%d\n",
                                                curr_end_max_time,next_start_min_time,*end_save_point,stat);
                        }
                        else {  /* (prioritiesDiff < 0) */
                            *end_save_point = min(curr_end_max_time, next_start_min_time);

                            XDEBUG_LOW_REPORT_4(0u,"-7- min(curr_end_max_time=%d, next_start_min_time=%d) = %d, stat=%d\n",
                                                curr_end_max_time,next_start_min_time,*end_save_point,stat);
                        }
                    }
                    else if (stat == X_OK && isBackToBack ==XFALSE){
                        if (start_auto_guard_time ==XTRUE){
                            if (prioritiesDiff >= 0){
                                next_start_min_time = min(next_start_skevt_time, next_start_eit_time);
                            }
                            else {  /* (prioritiesDiff < 0) */
                                next_start_min_time = min((next_start_skevt_time - next_start_ext_time), next_start_eit_time);
                            }
                        }
                        else {  /* (start_auto_guard_time ==XTRUE) */
                            if (prioritiesDiff >= 0){
                                next_start_min_time = next_start_skevt_time;
                            }
                            else {  /* (prioritiesDiff < 0) */
                                next_start_min_time = next_start_skevt_time - next_start_ext_time ;
                            }
                        }
                        if (end_auto_guard_time ==XTRUE){
                            if (prioritiesDiff >= 0){
                                curr_end_max_time = max((curr_end_skevt_time + curr_end_ext_time), curr_end_eit_time);
                            }
                            else {  /* (prioritiesDiff < 0) */
                                curr_end_max_time = max(curr_end_skevt_time, curr_end_eit_time);
                            }
                        }
                        else {  /* (end_auto_guard_time ==XTRUE) */
                            if (prioritiesDiff >= 0){
                                curr_end_max_time = curr_end_skevt_time + curr_end_ext_time;
                            }
                            else {  /* (prioritiesDiff < 0) */
                                curr_end_max_time = curr_end_skevt_time;
                            }
                        }
                        if (prioritiesDiff >= 0){   /* prog_handle >= tmp_prog_handle */
                            *end_save_point = min(curr_end_max_time, next_start_min_time);
                            XDEBUG_LOW_REPORT_4(0u,"-8- min(curr_end_max_time=%d, next_start_min_time=%d) = %d, stat=%d\n",
                                            curr_end_max_time,next_start_min_time,*end_save_point,stat);
                        }
                        else /* (prioritiesDiff < 0) */ {
                            *end_save_point = max(curr_end_max_time, next_start_min_time);
                            XDEBUG_LOW_REPORT_4(0u,"-8- max(curr_end_max_time=%d, next_start_min_time=%d) = %d, stat=%d\n",
                                            curr_end_max_time,next_start_min_time,*end_save_point,stat);
                        }
                    }

                    XDEBUG_LOW_REPORT_5(0u,"-9- prog_handle=%d, tmp_prog_handle=%d, prioritiesDiff=%d, isBackToBack=%d, stat=%d\n",prog_handle,tmp_prog_handle,prioritiesDiff,isBackToBack,stat);

                    if (tmp_handle_stat == X_OK){
                        tmp_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, tmp_prog_handle);
                    }

                    break;
                }
            }
        }

        if (tmp_handle_stat == X_OK){
            tmp_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, tmp_prog_handle);
        }
    }

    if (curr_last_save_record > XDURATION_NULL && is_CatSaveRB == XFALSE){
        *end_save_point = min(*end_save_point,curr_last_save_record);
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_5(0u,"-10- prog_handle=%d, curr_end_skevt_time=%d, next_start_skevt_time=%d, end_save_point=%d, stat=%d\n",prog_handle,curr_end_skevt_time,next_start_skevt_time,*end_save_point,stat);

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_isEventInReviewBuffer (  _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _out_   XBOOL           *isExist)
{
    XDEBUG_DEFINE_FUNC("RB_isEventInReviewBuffer")

    XCATHANDLE      rb_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     tmp_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XSTATUS         stat = X_OK; /*function status*/
    XSTATUS         cat_lock_stat = X_ERROR; /*catalog lock*/
    XSTATUS         handle_stat = X_ERROR;

    *isExist = XFALSE;

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);

    if (stat == X_OK) {
        stat = RB_GetRBCatalog (RB_HANDLE_ILLEGAL, &rb_cat_handle);
        if (stat == X_OK) {
            handle_stat = XCATALOG_FindById (rb_cat_handle,&tmp_prog_handle, prog_id);

            XDEBUG_LOW_REPORT_2(0u,"XCATALOG_FindById in RB prog_id=%d, stat=%d\n", prog_id, stat);
        }
    }
    if (stat == X_OK && tmp_prog_handle != XPROGHANDLE_ILLEGAL) {

        *isExist = XTRUE;

        /*free program handle*/
        if (handle_stat == X_OK)
            handle_stat = XCATALOG_FreeProgramHandle (rb_cat_handle, tmp_prog_handle);
        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

            XDEBUG_LOW_REPORT_0(0u,"RB item is exist.\n");
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbDeleteReviewBufferItems( _in_ RB_HANDLE              rbHandle){
                                                /*ENABLE_RB_SHARING (Code to be changed to delete the catalog entries that falls in cut range)*/

    XDEBUG_DEFINE_FUNC("RbDeleteReviewBufferItems")

    XSTATUS         stat=X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;
    XSTATUS         handle_stat=X_ERROR,check_stat=X_ERROR;
    XCATHANDLE      cat_handle=0;
    XPROGHANDLE     prog_handle;
    XPROGHANDLE     check_prog_handle;
    XULONG          i=0;
    XULONG          size=0;
    XDURATION       RB_eventDuration=0;
    XPROGRAM_ID     iProgId=XPROGRAM_ID_ILLEGAL;
    XULONG			isShownEvent=XFALSE;
    XBOOL           isRbFailed = XFALSE;
    XBOOL           is_TempPlayedRb=XFALSE;
    XBOOL           still_in_use=XFALSE;
    XDURATION       last_cut_position=XDURATION_NULL;
    XBOOL           is_RBsave=XFALSE;
    XBOOL           bSameChannelAsRB=XTRUE;
    XBOOL           isInSplit=XFALSE;
    XBOOL           isActive=XFALSE;
    XBOOL           isPlayActive=XFALSE;
    XBOOL           isRecActive = XFALSE;
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    XCONNECTION     playRbXconn=XCONNECTION_INVALID;
    XUCHAR          ifile_name[XFILE_NAME_MAX_LEN];
    XUCHAR          rec_file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          play_file_name[XFILE_NAME_MAX_LEN];
    RECORD_STATE    iRecState=E_RECORD_STATE_UNDEF;
    RECORD_HANDLE   iRecHandle=RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    PPLAY_HANDLE     playHandle=PPLAY_HANDLE_ILLEGAL;
    /*Added to fix CQ 267071*/
    XCLIENT_ID      RB_clientID;    /* RB's registered client ID with CATALOG module */
    XULONG          RB_defaultBookingpriority; /* RB's default booking priority */
    XULONG          priority;       /* current prog's booking priority */
    XEVENT_STATUS   event_status;   /* current prog's event status */
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE playHttpHandle=PLAYHTTP_HANDLE_ILLEGAL;
#endif
    PANEL_XCON_TYPE xconnType=PANEL_XCON_TYPE_UNDEFINED;

#ifndef XTVSER_CONFIG_RB_STOP_IN_TWO_STEPS
    if (stat == X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }
#else
    /*CQ464183:channel change improvement*/
    if (stat == X_OK) {
    stat=RB_GetRBCatalog(rbHandle, &cat_handle);
    }
#endif


    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock(cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=XCATALOG_GetNumItems(cat_handle,&size);


    /* Is the RB split? */
    if ((stat == XSTATUS_OK) && (rbHandle != RB_HANDLE_ILLEGAL)) {
        stat = RbGetIsInSplit(rbHandle,&isInSplit);
        ASSERT_STAT
    }

    /* Main loop over all events in RB view */

    for ( i=0;i<size;i++) {
        is_RBsave   =XFALSE;
        still_in_use=XFALSE;

        if (stat==X_OK) {
            handle_stat=XCATALOG_GetItem(cat_handle,&prog_handle,i);
            stat=handle_stat;
        }


        stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_SHOW_ITEM, &isShownEvent);

        /* Don't delete the event to set to failed, should be set to failed by RbCleanCatalog function*/
        if(stat == X_OK)
            stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, &isRbFailed);

        if (stat != X_OK || (!CATALOG_IsReviewBuffer(cat_handle,prog_handle) && (isShownEvent == XTRUE)))
        {
            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            if (handle_stat != X_OK && stat == X_OK)
                stat = handle_stat;

            continue;
        }

        if (stat==X_OK)
            stat=XCATALOG_GetProgramId (cat_handle,prog_handle,&iProgId);

        if (stat==X_OK){
            iRecHandle=RECORD_HANDLE_ILLEGAL;
            stat=Record_FindByProgram(iProgId,&iRecHandle);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
            if (stat==X_OK && iRecHandle!=RECORD_HANDLE_ILLEGAL){
                stat=Record_GetState(iRecHandle,&iRecState);
                if (stat==X_OK && iRecState==E_RECORD_STATE_STOPPED)
                    iRecHandle=RECORD_HANDLE_ILLEGAL;                   //??? Ask sara is can be sync Record_stop for RB_stop in SGT or EGT
            }

            ASSERT_STAT
        }
        if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
#if 0
        if (stat==X_OK){
            iPlayHandle=PLAY_HANDLE_ILLEGAL;
            stat=Play_FindByProgram(iProgId,PLAY_HANDLE_ILLEGAL,&iPlayHandle);
            if (stat==PLAY_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");stat=X_OK;}
            if (stat==X_OK && iPlayHandle!=PLAY_HANDLE_ILLEGAL){
                stat=Play_GetState(iPlayHandle,&play_state);
                if (stat==X_OK && play_state==E_PLAY_STATE_STOPPED)
                    iPlayHandle=PLAY_HANDLE_ILLEGAL;
            }

            ASSERT_STAT
        }
        if (stat==PLAY_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");stat=X_OK;}
#endif
        if (stat==X_OK)
            stat=CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,prog_handle,&is_RBsave);


        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
            stat=RbIsReviewBufferOnSameChannel(rbHandle,cat_handle,prog_handle,&bSameChannelAsRB);  //RB_SAVE
            if (stat != X_OK){
                bSameChannelAsRB = XTRUE;
                stat = X_OK;
            }
        }
        /*fix CQ 267071*/
        if (stat == X_OK)
        {
            stat = XCATALOG_GetClient(cat_handle, &RB_clientID);
        }

        /* Get the RB's default booking priority */
        if (stat == X_OK)
        {
            stat = XCLIENT_GetPropNumber(RB_clientID, E_XCLIENT_PROP_BOOKING_PRIORITY, (XULONG *) &RB_defaultBookingpriority);
        }

        if (stat==X_OK)
        {
            stat=XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
        }

        /* Get event's priority */
        if (stat == X_OK)
        {
            XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PRIORITY, (XULONG *) &priority);
        }

         XDEBUG_HIGH_REPORT_7 (0u,"prog_handle=%d, event_status=%d, priority=0x%08x, RB_clientID=%d, RB_defaultBookingpriority=0x%08x, bSameChannelAsRB:%d stat=%d.\n",
                         prog_handle, event_status, priority, RB_clientID, RB_defaultBookingpriority, bSameChannelAsRB, stat);

        if (stat != X_OK || bSameChannelAsRB==XFALSE || is_RBsave ||
            !CATALOG_IsReviewBuffer(cat_handle,prog_handle) ||
            iRecHandle!=RECORD_HANDLE_ILLEGAL ||
            ((RB_defaultBookingpriority != priority) && (event_status == E_XEVENT_STAT_FAILED_RECORDING)))
        {
            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            if (handle_stat != X_OK && stat == X_OK)
                stat = handle_stat;

            continue;
        }

        if(stat==X_OK)
            stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULED_END_OFFSET,(XULONG *)&RB_eventDuration);
        if(stat==X_OK)
            stat=CATALOG_IsTempPlayedRbItem (cat_handle,prog_handle,&is_TempPlayedRb);
        if(stat==X_OK)
            stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,ifile_name);

        if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
            stat=RB_isActive(rbHandle,&isActive);
        else
            isActive = XFALSE;

        if ((stat==X_OK) && (isActive==XTRUE)){
            stat=RB_GetRecordXcon(rbHandle,&recRbXconn);
            if ((stat==X_OK) && (recRbXconn!=XCONNECTION_INVALID))
                stat = RB_IsXconnActive(recRbXconn,&isRecActive);
            if ((stat==X_OK) && (recRbXconn!=XCONNECTION_INVALID) && (isRecActive==XTRUE)){
                stat=RbRecordFindByXcon(rbHandle,recRbXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
                if ((stat==X_OK) && (recHandle!=RECORD_HANDLE_ILLEGAL)){
                    stat=Record_GetFileName(recHandle,rec_file_name);
                    if (stat==X_OK && (strncmp((const char *)ifile_name,(const char *)rec_file_name,XFILE_NAME_MAX_LEN)==0) ){
                        stat=RB_GetLastCutPositionByXcon(recRbXconn,&last_cut_position);
                        XDEBUG_LOW_REPORT_2(0u,"RB_eventDuration = %d last_cut_position:%d \n", RB_eventDuration,last_cut_position);
                        if (stat==X_OK && RB_eventDuration >= last_cut_position && ((RB_eventDuration-last_cut_position)> RB_MIN_FILE_DURATION)){
                                    still_in_use = XTRUE;
                        }
                        else if (isInSplit==XTRUE && is_TempPlayedRb==XTRUE){
                                    still_in_use = XTRUE;
                        }
                    }
                }
            }
            stat=RB_GetPlayXcon(rbHandle,&playRbXconn);
            if ((stat==X_OK) && (playRbXconn!=XCONNECTION_INVALID))
                stat = RB_IsXconnActive(playRbXconn,&isPlayActive);

            if ((stat==X_OK) && (playRbXconn!=XCONNECTION_INVALID) && (isPlayActive==XTRUE)){

                stat = RbGetXconType(playRbXconn, &xconnType);

                if((stat == X_OK) && (xconnType == PANEL_XCON_TYPE_UPLAY))
                {
                    stat=PPlay_FindByXcon(playRbXconn,PPLAY_HANDLE_ILLEGAL,&playHandle);

                    if (stat==PPLAY_ERR_NOT_FOUND)
                    {
                        XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");
                        stat=X_OK;
                    }

                    if (stat==X_OK && playHandle!=PPLAY_HANDLE_ILLEGAL)
                    {
                        stat=PPlay_GetFileName(playHandle,play_file_name);

                        if (stat==X_OK && (strncmp((const char *)ifile_name,(const char *)play_file_name,XFILE_NAME_MAX_LEN)==0)
                            && (isInSplit==XTRUE) && is_TempPlayedRb==XTRUE)
                        {
                            stat=RbGetLastSplitCutPosition(rbHandle,&last_cut_position);

                            if (stat==X_OK && RB_eventDuration >= last_cut_position && ((RB_eventDuration-last_cut_position)> RB_MIN_FILE_DURATION))
                            {
                                still_in_use = XTRUE;
                                XDEBUG_LOW_REPORT_1(0u,"Still in use, No deletion, prog_id = %d, \n", iProgId);
                            }
                        }
                    }
                }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                else if((stat == X_OK) && (xconnType == PANEL_XCON_TYPE_PLAYHTTP))
                {
                    stat=PlayHttp_FindByXcon(playRbXconn,PLAYHTTP_HANDLE_ILLEGAL,&playHttpHandle);

                    if (stat==PLAYHTTP_ERR_NOT_FOUND)
                    {
                        XDEBUG_LOW_REPORT_0(0u,"!! PlayHttp Handle not found \n");
                        stat=X_OK;
                    }

                    if (stat==X_OK && playHttpHandle!=PLAYHTTP_HANDLE_ILLEGAL)
                    {
                        stat=PlayHttp_GetFileName(playHttpHandle,play_file_name);

                        if (stat==X_OK && (strncmp((const char *)ifile_name,(const char *)play_file_name,XFILE_NAME_MAX_LEN)==0)
                            && (isInSplit==XTRUE) && is_TempPlayedRb==XTRUE)
                        {
                            stat=RbGetLastSplitCutPosition(rbHandle,&last_cut_position);

                            if (stat==X_OK && RB_eventDuration >= last_cut_position && ((RB_eventDuration-last_cut_position)> RB_MIN_FILE_DURATION))
                            {
                                still_in_use = XTRUE;
                                XDEBUG_LOW_REPORT_1(0u,"Still in use, No deletion, prog_id = %d, \n", iProgId);
                            }
                        }
                    }
                }
#endif
            }
            ASSERT_STAT
        }

        /* Don't delete the event to set to failed, should be set to failed by RbCleanCatalog function*/
        if ((isRbFailed == XTRUE) && (isShownEvent == XTRUE)) {
            XDEBUG_LOW_REPORT_1(0u,"To set to Failed, No deletion, prog_id = %d, \n", iProgId);
            still_in_use = XTRUE;
        }

        if (stat==X_OK && still_in_use==XFALSE){
            XDEBUG_LOW_REPORT_1(0u,"CATALOG_CommitDeleteItem -  prog_id = %d, \n", iProgId);
            XDEBUG_LOW_REPORT_2(0u,"current_duration = %u, last_cut_position= %u\n",RB_eventDuration,last_cut_position);
            /* this will not remove item from catalog because actual removal is done in a different context, and db is locked */
            stat=CATALOG_CommitDeleteItemInternal(cat_handle,prog_handle,
                    E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
            if (stat==W_CATALOG_WAIT_STOP_PLAY || stat==W_CATALOG_WAIT_STOP_RECORD ||
                (stat == XCATALOG_WARN_WAIT_STOP_CONVERSION)){
                XDEBUG_LOW_REPORT_2(0u,"CATALOG_CommitDeleteItem - prog_id = %d is busy - deletion is delayed stat=%d \n", iProgId, stat);
                stat=X_OK;
            }
            if (stat == X_OK) {
                check_stat=XCATALOG_FindById (cat_handle,&check_prog_handle,iProgId);
                if (check_stat != X_OK){/*Event has been removed from catalog*/
                    i--; /*counter get down in one*/
                    if (stat==X_OK)
                        stat=XCATALOG_GetNumItems(cat_handle,&size);
                }
                else if (check_stat == X_OK) {
                    check_stat=XCATALOG_FreeProgramHandle(cat_handle,check_prog_handle);
                }
            }


            ASSERT_STAT
        }

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }

        strncpy((char*)rec_file_name,(char*)"",XFILE_NAME_MAX_LEN);

        ASSERT_STAT

    } /* for */

    if (cat_lock_stat==X_OK) {
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=cat_lock_stat;
    }

    return RB_STAT(stat);
}
/*===========================================================================*/
PKGFUNC XSTATUS RB_DeleteReviewBufferFiles(_in_ RB_HANDLE   rbHandle){
/*!<
  \Description: Delete all review buffer items that end before "file_offset".
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

    XDEBUG_DEFINE_FUNC("RB_DeleteReviewBufferFiles")

    XDEBUG_WARNING_0(0u,"This function call is obsolete! RB timer is activated inside PVR now.\n");

    UNUSED_ARG(rbHandle)

    return XSTATUS_OK;

}

/*===========================================================================*/
PKGFUNC XSTATUS RB_DeleteReviewBufferFilesEx(_in_ RB_HANDLE rbHandle){
/*!<
  \Description: Delete all review buffer items that end before "file_offset".
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

    XDEBUG_DEFINE_FUNC("RB_DeleteReviewBufferFilesEx")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XULONG          i=0;        /*pvr_index of connection*/
    RB_HANDLE       internal_rb_handle;
    XDEBUG_LOW_REPORT_1(0u,"Start. rbHandle=%d\n", rbHandle);

    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat = RbDeleteFiles(rbHandle);
    }
    else if (stat==X_OK)
    {
        for (i=0 ; i < RB_MAX_HANDLE && stat==X_OK ; i++)
        {
            RbConvertIndexToHandle(i, 0, &internal_rb_handle);
            stat = RbDeleteFiles(i);
        }
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

PRVFUNC XSTATUS RbIsFileIsUsedForRecOrPlay (_in_ XUCHAR *FileName, _out_ XBOOL *pIsFileUsed )
{
    XDEBUG_DEFINE_FUNC("RbIsFileIsUsedForRecOrPlay")

    XSTATUS         stat=X_OK;
    XUCHAR           TempFileName[XFILE_NAME_MAX_LEN] = "";
    RECORD_HANDLE   RecHandles[RECORD_MAX_HANDLES_NUM];
    PPLAY_HANDLE     playHandles[PPLAY_MAX_HANDLES_NUM];
    XULONG          NoOfInstances=0;
    XULONG          Index=0;
    XCONNECTION     TmpXconn=XCONNECTION_INVALID;
    XBOOL           IsActive=XFALSE;
    XCONNECTION     tmpXconn=XCONNECTION_INVALID;

    *pIsFileUsed = XFALSE;

    stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM, RecHandles, &NoOfInstances);

    XDEBUG_LOW_REPORT_2 (0u, "NoOf ongoing Recordings:%d stat:%d", NoOfInstances, stat );

    if(stat == X_OK)
    {
        for (Index=0 ; Index < NoOfInstances && Index < RECORD_MAX_HANDLES_NUM ; Index++)
        {
            stat=Record_GetXcon(RecHandles[Index],&TmpXconn);

            if (stat==X_OK)
            {
                stat=RB_IsXconnActive(TmpXconn,&IsActive);
            }

            if ((stat==X_OK) && IsActive)
            {
                stat=Record_GetFileName(RecHandles[Index],TempFileName);
            }

            if((stat==X_OK)&&(strcmp((char*)TempFileName,(char*)FileName)==0)&&IsActive)
            {
                *pIsFileUsed  = XTRUE;
            }

            XDEBUG_LOW_REPORT_6(0u, "Recording ibdex[%d] TempFileName[%s] FileName [%s] rec xconn [%d] IsActive[%d] stat:%d",
                Index, TempFileName, FileName, TmpXconn, IsActive, stat);
    }

        XDEBUG_LOW_REPORT_2(0u,
            "After checking local record FileName:%s is used[%d]",
            FileName, *pIsFileUsed);
    }

    if (stat==X_OK && *pIsFileUsed == XFALSE)
    {
            stat=PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM,playHandles,&NoOfInstances);

        XDEBUG_LOW_REPORT_2 (0u, "NoOf ongoing local Playbacks:%d stat:%d", NoOfInstances, stat );

        for (Index=0 ; Index < NoOfInstances && Index < PPLAY_MAX_HANDLES_NUM ; Index++)
        {
            stat=PPlay_GetXcon(playHandles[Index],&tmpXconn);

            if (stat==X_OK)
                stat=RB_IsXconnActive(tmpXconn,&IsActive);

            if ((stat==X_OK) && IsActive)
                stat=PPlay_GetFileName(playHandles[Index],TempFileName);

            if((stat==X_OK)&&(strcmp((char*)TempFileName,(char*)FileName)==0)&&IsActive)
            {
                *pIsFileUsed  = XTRUE;
            }

            XDEBUG_LOW_REPORT_6(0u,
                "Playback index[%d]TempFileName:%s FileName:%s playback xconn[%d] IsActive:%d  stat:%d ",
                Index, TempFileName, FileName, tmpXconn, IsActive, stat);
        }

        XDEBUG_LOW_REPORT_2(0u,
            "After checking local playback FileName:%s is used[%d]",
            FileName, *pIsFileUsed);
     }


#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER

     if(stat==X_OK && *pIsFileUsed==XFALSE)
     {
        stat = PlayHttpIsFileUsedByAnyOtherActiveXcon(XCONNECTION_INVALID, (XCHAR*)FileName, pIsFileUsed, &tmpXconn );
        XDEBUG_LOW_REPORT_2(0u,
            "After checking PlayHttp FileName:%s is used[%d]",
            FileName, *pIsFileUsed);
     }
#endif


#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT

    if(stat==X_OK && *pIsFileUsed==XFALSE)
    {
        stat = RBstreamingIsFileUsedByAnyOtherActiveXcon(
                                    XCONNECTION_INVALID,
                                    (XCHAR*)FileName,
                                    pIsFileUsed,
                                    &tmpXconn );

        XDEBUG_LOW_REPORT_2(0u,
            "After checking Rbstreaming FileName:%s is used[%d]",
            FileName, *pIsFileUsed);
    }
#endif
#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO

    if((stat==X_OK) && (*pIsFileUsed == XFALSE))
    {
        stat = TranscodeIsFileUsedByAnyOtherActiveXcon(
                                        XCONNECTION_INVALID,
                                        (XCHAR*)FileName,
                                        pIsFileUsed,
                                        &tmpXconn);

        XDEBUG_LOW_REPORT_2(0u,
            "After checking Transcode FileName:%s is used[%d]",
            FileName, *pIsFileUsed);
    }
#endif

    XDEBUG_LOW_REPORT_3(0u, "File %s is %s stat:%d", FileName, ((*pIsFileUsed)?"used":"not used"), stat );

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbDeleteFiles(_in_ RB_HANDLE    rbHandle)
{
/* ENABLE_RB_SHARING (code to be changed to delete the files in shared RB environment )*/
/*!<
  \Description:  Mark existing review buffer items as belonging to the playback file.
  \Parameters:
  \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbDeleteFiles")

    XSTATUS         stat=X_OK;
    XUCHAR           recFileName[XFILE_NAME_MAX_LEN]="";
    XUCHAR          FullFileName[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR          DriveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XBOOL           isFileUsed=XFALSE;
    XUSHORT         Index=0;

    /*recording filename*/
    /* Following code should be changed later, the cleanup should be done for each and every file of RB*/
    stat = RbGetRecordingFileName(rbHandle, recFileName);

    XDEBUG_LOW_REPORT_2 (0u, "stat:%d RbRecFile:%s", stat, recFileName );

    if(recFileName[0] != '\0')
    {
    if(stat==X_OK)
        stat = RbIsFileIsUsedForRecOrPlay(recFileName, &isFileUsed );

    if((isFileUsed==XFALSE)&&(stat==X_OK))
    {

        stat = RB_GetRbDriveLetter(rbHandle, DriveLetter );

        if(stat==X_OK)
            stat = RB_ADDRbDriveLetterToFileName(DriveLetter, recFileName, FullFileName);

        if (stat == X_OK)
                stat=PANEL_DeleteFile((XCHAR *)FullFileName);

        XDEBUG_LOW_REPORT_2 (0u, "DeletionOfFile %s returns %d", FullFileName, stat );
    }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "Rbhandle %d; no recording file exists", rbHandle);
    }

    for (Index=0;(Index<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS)&&(stat==X_OK);Index++)
    {
        if(ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[Index].playFileName[0]!=0)
        {
            strcpy((char*)recFileName, (char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[Index].playFileName);

            stat = RbIsFileIsUsedForRecOrPlay( recFileName, &isFileUsed );

            if((isFileUsed==XFALSE)&&(stat==X_OK))
            {
                stat = RB_GetRbDriveLetter(rbHandle, DriveLetter );

                if(stat==X_OK)
                    stat = RB_ADDRbDriveLetterToFileName(DriveLetter, recFileName, FullFileName);

                if (stat == X_OK)
                        stat=PANEL_DeleteFile((XCHAR *)FullFileName);

                XDEBUG_LOW_REPORT_2 (0u, "DeletionOf play fileFile %s returns %d", FullFileName, stat );
            }
        }
    }


    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    return RB_STAT(stat);
}





/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbMarkPlayReviewBufferItems(_in_ RB_HANDLE              rbHandle){
/*!<
  \Description:  Mark existing review buffer items as belonging to the playback file.
  \Parameters:
  \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbMarkPlayReviewBufferItems")

    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;
    XULONG          i=0;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    XULONG          size=0;

    if (stat == X_OK) {
        stat = RB_GetRBCatalog(rbHandle, &cat_handle);
    }
    if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;


    if (stat==X_OK) {
        stat=XCATALOG_GetNumItems(cat_handle,&size);
    }
    for ( i=0;i<size;i++) {
        if (stat==X_OK) {
            handle_stat=XCATALOG_GetItem(cat_handle,&prog_handle,i);
            stat=handle_stat;
        }
        if ((stat==X_OK) && (CATALOG_IsReviewBuffer(cat_handle,prog_handle))) {
            XDEBUG_LOW_REPORT_2 (0u, "setting program (catHandle:%d prog_handle:%d to tempplay rb item:%d", cat_handle,prog_handle );
            stat=CATALOG_SetTempPlayedRbItem (cat_handle,prog_handle,XTRUE);
        }
        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }

        if (stat==X_OK) {
            stat=handle_stat;
        }
    }
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PKGFUNC XSTATUS RbUpdateItemsRealDuration(  _in_ RB_HANDLE          rbHandle,
                                            _in_ XCONNECTION        xconn,
                                            _in_ XDURATION          latest_cut_offset,
                                            _in_ XDURATION          file_offset,
                                            _in_ XDURATION          previous_cut_offset,
                                            _in_ XSTRING            rbFileName){

    XDEBUG_DEFINE_FUNC("RbUpdateItemsRealDuration")

    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    int             i=0;
    XPROGHANDLE     prog_handle;
    XULONG          size=0;
    XDURATION       real_duration=XDURATION_NULL;
    XDURATION       file_duration=XDURATION_NULL;
#ifdef PSC_DEBUG_ON
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
#endif
    XBOOL           update_duration = XFALSE;
    XBOOL           update_time = XFALSE;

    XBOOL           is_TempPlayedRb=XFALSE;
    XBOOL           b_IsInDepth=XFALSE;

    XDURATION       record_start_position = XDURATION_NULL;
    XUCHAR          event_file_name[XFILE_NAME_MAX_LEN];/* File name of the event */
    XBOOL           isSameFile = XTRUE;/* If the event is in the same file as the RB */
    XTIME           record_start_time = XTIME_NULL;
    XDURATION       cut_offset_to_add = 0;
#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
    XTIME           event_start_time = XTIME_NULL;

#endif

#ifdef PSC_DEBUG_ON
    XUCHAR time_str [20] = "";
#endif

    if (stat==X_OK) {
        stat = RB_GetRBCatalog(rbHandle, &cat_handle);
    }
    if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    if (stat==X_OK) {
        stat=XCATALOG_GetNumItems(cat_handle,&size);
        XDEBUG_LOW_REPORT_1(0u,"No of items in RB catalog =%d\n", size);
    }

    XDEBUG_LOW_REPORT_5(0u,"xcon =%d latest_cut_offset %d file_offset %d previous_cut_offset %d file %s \n",xconn,latest_cut_offset,file_offset,previous_cut_offset,rbFileName);


    for ( i=0;(i<(int)(size)) && !update_time && (previous_cut_offset != XDURATION_MAX);i++) {
        if (stat==X_OK) {
            handle_stat=XCATALOG_GetItem(cat_handle,&prog_handle,i);
            stat=handle_stat;
        }
        if ( (stat==X_OK) && CATALOG_IsReviewBuffer(cat_handle,prog_handle) ) {

#ifdef PSC_DEBUG_ON
                if (stat==X_OK)
                     stat=XCATALOG_GetProgramId (cat_handle,prog_handle,&prog_id);
#endif

            if (stat == X_OK)
                stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, event_file_name);

            /* Check id the event is in the same file as the RB */
            if (stat==X_OK && !(strncmp((char *)event_file_name,(char *)rbFileName,XFILE_NAME_MAX_LEN)) )
                isSameFile=XTRUE;
            else
                isSameFile=XFALSE;

            if ((stat == X_OK) && (isSameFile == XTRUE))
            {

            /*ULive00881073 :Update the record start time of the event when cut happens.During split scenarios the event for which cut has happened will be in file after the split.For events in file before RB split
            isSameFile will be FALSE*/
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *)&record_start_position);
                XDEBUG_LOW_REPORT_2(0u,"record start position of  prog_id %d = %d  \n",prog_id,record_start_position);

                if((latest_cut_offset != XDURATION_MAX)&&(previous_cut_offset != XDURATION_MAX )&& ( record_start_position < file_offset))
                {
                    if(previous_cut_offset <= record_start_position ){
                        cut_offset_to_add = file_offset - record_start_position;/*If cut has happened b/w two events*/
                    }
                    else
                    {
                        cut_offset_to_add = file_offset - previous_cut_offset;/*if cut has happened on single event*/
                    }

                    if((cut_offset_to_add != XDURATION_MAX) && (cut_offset_to_add > 0) )
                    {

                        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,  E_XCATALOG_PROP_RECORD_TIME, &record_start_time.time);
#ifdef PSC_DEBUG_ON
                        TYPE2STR_Xtime (record_start_time, time_str);
#endif
                        XDEBUG_LOW_REPORT_4(0u,"record start time %s of prog_id %d record_start_time.time %d record_start_time.milli %d  \n", time_str,prog_id,record_start_time.time,record_start_time.milli);

                        record_start_time = TDATE_Add(record_start_time,cut_offset_to_add);
#ifdef PSC_DEBUG_ON
                        TYPE2STR_Xtime (record_start_time, time_str);
#endif
                        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,(XULONG)(record_start_time.time), XTRUE);
                        update_time = XTRUE;
                        XDEBUG_LOW_REPORT_5(0u," Record start time updated to %d milli %d record time string %s for prog_id %d  cut offset added %d \n",record_start_time.time,record_start_time.milli,time_str,prog_id,cut_offset_to_add);
                    }

                }

            }

        }
        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }

    }


    for ( i=0;i<(int)(size) && !update_duration ;i++) {
        if (stat==X_OK) {
            handle_stat=XCATALOG_GetItem(cat_handle,&prog_handle,i);
            stat=handle_stat;
        }
 if ( (stat==X_OK) && CATALOG_IsReviewBuffer(cat_handle,prog_handle) ) {
            if (!EVENT_InRecordingState(cat_handle,prog_handle)){
                if(stat==X_OK){
                    stat=CATALOG_IsTempPlayedRbItem (cat_handle,prog_handle,&is_TempPlayedRb);
                }

                if(stat==X_OK && xconn!=XCONNECTION_INVALID)
                    stat=RB_IsInDepth(xconn,&b_IsInDepth);

                if (stat==X_OK && (is_TempPlayedRb==XFALSE || b_IsInDepth==XTRUE)) {
                    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG *)&real_duration);
                    if (stat==X_OK) {
                        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RB_END_TIME_EVENT,(XULONG *)&file_duration);
                    }
                }
                if ((stat==X_OK) && (is_TempPlayedRb==XFALSE) && (file_duration > file_offset) && (file_duration - real_duration < file_offset)) {
                    real_duration = real_duration - (file_offset - latest_cut_offset);
                    stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,real_duration,XTRUE);

                    update_duration = XTRUE;

/*CQ464180*/
#ifdef PSC_DEBUG_ON
                    if (stat==X_OK)
                        stat=XCATALOG_GetProgramId (cat_handle,prog_handle,&prog_id);
#endif

                    XDEBUG_LOW_REPORT_3(0u,"RB -> prog_id = %d, old_duration = %d, current_duration = %d, \n", prog_id, real_duration + (file_offset - latest_cut_offset), real_duration);
                }
            }
#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
            else /*event is in recording state. Update recoridng start time according to the last cut offset*/
            {
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *)&record_start_position);
                XDEBUG_LOW_REPORT_1(0u,"record start position of on going SFRB = %d \n", record_start_position);

                /*To fix DBS issue of partial events: 280776, identify if there was a cut*/
                if((latest_cut_offset != XDURATION_MAX)&&(record_start_position < latest_cut_offset))
                {
                    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,  E_XCATALOG_PROP_START_TIME, &event_start_time.time);
                    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,  E_XCATALOG_PROP_RECORD_TIME, &record_start_time.time);

                    /*To check the case where we tune to an event in the middle and RB chop occurs after RB depth
                    In this case, we should not reset record start time to event start time*/
                    if(TDATE_Diff(event_start_time,record_start_time) > 0)
                    {
                        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,(XULONG)(event_start_time.time), XTRUE);

                        XDEBUG_LOW_REPORT_0(0u," RECORD TIME SET TO EVENT START TIME ");
                    }
                }
            }
#endif
        }
        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }

    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetSaveItemFromRBInternal (  _in_ XCATHANDLE         cat_handle,
                                                _in_ XPROGHANDLE        prog_handle,
                                                _in_ XBOOL              bRecordSaveRequested)
{
    XDEBUG_DEFINE_FUNC("RB_SetSaveItemFromRBInternal")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;          /*catalog lock*/
    XDURATION       file_duration=0;
    XUCHAR          full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XBOOL           bTempSaveReviewBuffer=XFALSE;
    XBOOL           is_SavedRB = XFALSE;
    XBOOL           is_SaveReqRB = XFALSE;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /* lock catalog */
    if (stat==X_OK)
    {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_IsSaveItem(cat_handle,prog_handle,&is_SavedRB);

    if (stat==X_OK && bRecordSaveRequested==XFALSE && is_SavedRB==XTRUE)
    {
        if (stat==X_OK)
            stat=CATALOG_IsTempSRBInternal (cat_handle,prog_handle,&bTempSaveReviewBuffer);

        if (stat==X_OK && bTempSaveReviewBuffer==XTRUE)
        {
            stat=RB_ClearSaveItem(cat_handle,prog_handle);
        }
        else if (stat==X_OK)
        {
            stat=CATALOG_IsSaveRequestFromRBInternal(cat_handle,prog_handle,&is_SaveReqRB);
            /* if it's an old SFRB need to update the lsp */
            /* if it's an old failed SFRB no need to update the lsp */
            if (stat==X_OK && is_SaveReqRB==XTRUE)
            {
        if (stat==X_OK)
          stat=XPVR_GetFileNameProperty(cat_handle,prog_handle,full_file_name);
                if (stat==X_OK)
                    stat=PANEL_GetFileDuration(full_file_name,&file_duration);

                if (stat==X_OK)
                {
                    stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,(XULONG) file_duration,XTRUE);  //RB_SAVE - Duration from start RB to last stop Rec

                    if (file_duration <= 0)
                    {
                        /* Catch toggling SFRB off because event should be failed and not because user wanted */
                        stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, XTRUE); /* See 529856 */
                            }
                }
                else if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST)
                {
                    /* if event is failed there may not be a file */
                        stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, XTRUE); /* See 529856 */
                }
            }
        }
        if (stat == X_OK)
            stat = CATALOG_SetSaveRequestFromRB (cat_handle, prog_handle,bRecordSaveRequested);
    }
    else if (stat==X_OK && bRecordSaveRequested==XTRUE)
    {

        /* In this case, the user know the event was failed,
         * no longer need to set it to failed later in RbCleanCatalog
         * (it will be deleted normally if SFRB will be toggled off manually later)
         * for more details see MSCQ643574 */
        //stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, XFALSE);

        if (stat == X_OK)
            stat = CATALOG_SetTempSRBInternal (cat_handle, prog_handle, XTRUE);

        if (stat == X_OK)
            stat = RB_SetBookedToSaveFromRB (cat_handle, prog_handle);

    }

    /* unlock catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_4(0u,"cat_handle=%x,prog_handle=%d,bRecordSaveRequested=%d,stat=%d\n",cat_handle,prog_handle,bRecordSaveRequested,stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
} // CATALOG_SetSaveItemFromRB

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetBookedToSaveFromRB (  _in_ XCATHANDLE         cat_handle,         /*ENABLE_RB_SHARIN*/
                                                _in_ XPROGHANDLE        prog_handle)
{
    XDEBUG_DEFINE_FUNC("RB_SetBookedToSaveFromRB")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;          /*catalog lock*/
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
#if defined(XTVSER_FEATURE_PVR_WITH_DRM) || defined(XTVSER_FEATURE_METADATA)
    XPROGRAM_ID     prevProgId=XPROGRAM_ID_ILLEGAL;
    XPROGHANDLE dest_prog_handle = XPROGHANDLE_ILLEGAL;
#endif
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
#endif

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /* lock catalog */
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }
    /* set to save without setting temp srb because event already booked so we don't need to make it temp srb */
    if (stat==X_OK)
        stat = XCATALOG_GetProgramId (cat_handle,prog_handle,&prog_id);

    if (stat == X_OK)
        stat = CATALOG_SetSaveRequestFromRB (cat_handle, prog_handle,XTRUE);

    if (stat == X_OK)
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XTRUE, XTRUE);
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
    if(stat==X_OK)
    {
        stat=XCATALOG_FindById (cat_handle,&dest_prog_handle,prog_id);
    }
    prevProgId = XPROGRAM_ID_ILLEGAL;
    stat=RbGetPrevReviewBufferProgID(cat_handle, dest_prog_handle, &prevProgId);
    if((stat==X_OK)&&(prevProgId != XPROGRAM_ID_ILLEGAL))
    {
        stat=XCATALOG_FindById (cat_handle,&src_prog_handle,prevProgId);
    }
    XDEBUG_LOW_REPORT_3( 0u, "stat:%d prev_prog_id :%d prev_prog_hdl:%d", stat,prevProgId, src_prog_handle);
    if((stat == X_OK)&&(src_prog_handle != XPROGHANDLE_ILLEGAL))
    {
        stat = RbCopyLicenseBlobandSLI(cat_handle,src_prog_handle,dest_prog_handle);
    }
#endif

#ifdef XTVSER_FEATURE_METADATA
    if(X_OK == stat)
    {
        stat = XCATALOG_FindById(cat_handle,&dest_prog_handle,prog_id);

        if(X_OK == stat)
        {
            prevProgId = XPROGRAM_ID_ILLEGAL;
            stat = RbGetPrevReviewBufferProgID(cat_handle, dest_prog_handle, &prevProgId);

            if((X_OK == stat) && (XPROGRAM_ID_ILLEGAL != prevProgId))
            {
                stat = RbCopyAudioSubtitleLanguages(cat_handle, prevProgId, prog_id);
            }
        }
    }
#endif /* XTVSER_FEATURE_METADATA */

    if (stat==X_OK)
        stat = RbFindByProgId(prog_id,&rbHandle);

    if (stat == X_OK)
        stat=RbStopPreviousRecord (rbHandle, cat_handle, prog_handle);

    /* unlock catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_3(0u,"cat_handle=%x,prog_handle=%d,stat=%d\n",cat_handle,prog_handle,stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
/*
 * This function is used to cancel an attempt to SFRB which is abandoned
 */
PUBFUNC XSTATUS RB_ClearSaveItem (  _in_ XCATHANDLE         cat_handle,
                                    _in_ XPROGHANDLE        prog_handle)
{
    XDEBUG_DEFINE_FUNC("RB_ClearSaveItem")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;          /*catalog lock*/
    XDURATION       last_stop_record = 0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /* lock catalog */
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *) & last_stop_record);

    if (stat == X_OK)
        stat = CATALOG_SetSaveRequestFromRB (cat_handle, prog_handle,XFALSE);
    if (stat==X_OK && last_stop_record == 0)    // CATALOG_SetSaveRequestFromRB is set duration in E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT cuase Property update.
        stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,(XULONG) 0,XTRUE);
    if (stat == X_OK)
        stat = CATALOG_SetTempSRBInternal (cat_handle, prog_handle, XFALSE);
    if (stat == X_OK && last_stop_record == 0)
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XFALSE, XTRUE);

    /* unlock catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_3(0u,"cat_handle=%x,prog_handle=%d,stat=%d\n",cat_handle,prog_handle,stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbStopPreviousRecord (  _in_ RB_HANDLE          rbHandle,
                                        _in_ XCATHANDLE         cat_handle,
                                        _in_ XPROGHANDLE        prog_handle){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;          /*catalog lock*/
    XSTATUS         handle_stat=X_ERROR;
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    XPROGHANDLE     rec_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     rec_prog_id=XPROGRAM_ID_ILLEGAL;
    XTIME           pvr_time = XTIME_NULL; /* updated time of the event */
    XTIME           rec_time = XTIME_NULL; /* updated time of the event */
    XCONNECTION     recXconn=XCONNECTION_INVALID;
    XCONNECTION     rbXconn=XCONNECTION_INVALID;
    XULONG          num=0;
    int             i=0;
    XBOOL           is_CatSaveRB=XFALSE;

    XDEBUG_DEFINE_FUNC("RbStopPreviousRecord")

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /* lock catalog */
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(pvr_time.time));

    if (stat==X_OK)
        stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);

    if (stat==X_OK)
        stat=Record_FindByProgram(prog_id,&recHandle);
    if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}

    XDEBUG_LOW_REPORT_3(0u,"prog_handle=%d, progId=%d, stat=%d \n",prog_handle,prog_id,stat);

    /* In case of event is past and there is no Record SM active for it, */
    /* need to stop other recording on same xcon */
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL && recHandle==RECORD_HANDLE_ILLEGAL && EVENT_IsPast(cat_handle,prog_handle))
        stat=RB_GetRecordXcon(rbHandle,&rbXconn);

    if (stat==X_OK && rbXconn!=XCONNECTION_INVALID){
        stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM,recHandles,&num);

        for (i = 0; (i < (int)(num)) && (stat == X_OK); i++) { /* for each record connection */
            stat=Record_GetXcon(recHandles[i],&recXconn);
            if (stat==X_OK && rbXconn==recXconn) {
                stat=Record_GetProgram(recHandles[i],&rec_prog_id);

                if (stat == X_OK) {
                    handle_stat = XCATALOG_FindById (cat_handle, &rec_prog_handle, rec_prog_id);
                }

                if (stat==X_OK && handle_stat==X_OK){
                    stat = XCATALOG_GetPropNumber (cat_handle, rec_prog_handle, E_XCATALOG_PROP_START_TIME, &(rec_time.time));
                    if (stat==X_OK)
                        stat=CATALOG_IsSaveRequestFromRB (cat_handle,rec_prog_handle,&is_CatSaveRB);
                }

                /* free program handle */
                if (handle_stat == X_OK) {
                    XCATALOG_FreeProgramHandle (cat_handle, rec_prog_handle);
                }

                if (stat==X_OK && handle_stat==X_OK && is_CatSaveRB==XTRUE){
                    if (TDATE_Diff (pvr_time, rec_time) > 0){
                        stat = Record_Stop(recHandles[i],XFALSE);
                        XDEBUG_LOW_REPORT_5(0u,"stop record rec_prog_handle=%d, progId=%d, xconn=%d, stat=%d, handle_stat=%d \n",rec_prog_handle,rec_prog_id,recXconn,stat,handle_stat);
                    }
                }

                rec_time.time = 0;
                is_CatSaveRB = XFALSE;
            }
        }/*for loop*/
    }

    /* unlock catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbReceivedReachedNewEventPart1Msg(  _in_ XCONNECTION        xconn,          /*ENABLE_RB_SHARING*/
                                                    _in_ XPROGRAM_ID        prog_id){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbReceivedReachedNewEventPart1Msg")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         cat_lock_stat=X_ERROR;
    XSTATUS         handle_stat=X_ERROR;
    XCATHANDLE      rb_cat_handle;
    XPROGHANDLE     prog_handle;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    XBOOL           b_ReviewBuffer=XFALSE;

    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);

    XDEBUG_LOW_REPORT_3 (0u, "xcon:%d rbHandle:%d stat:%d", xconn, rbHandle, stat );

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        if (stat==X_OK)
        {
            stat = RB_GetRBCatalog(rbHandle, &rb_cat_handle);
        }

        if (stat==X_OK)
        {
            cat_lock_stat=XCATALOG_Lock (rb_cat_handle);
            stat=cat_lock_stat;
        }

        /* Handle new playing program */
            /*find program*/
        if (stat==X_OK)
            handle_stat=XCATALOG_FindById (rb_cat_handle,&prog_handle,prog_id);

        if ((handle_stat!=X_OK)&&(stat==X_OK))
            stat=handle_stat;

        if (stat==X_OK)
            stat=CATALOG_IsReviewBufferItem(rb_cat_handle,prog_handle,&b_ReviewBuffer);


        XDEBUG_LOW_REPORT_2 (0u, "stat:%d b_ReviewBuffer:%d", stat, b_ReviewBuffer );

        if (stat==X_OK && b_ReviewBuffer==XTRUE)
        {
            stat=RbSetNewPlayProgId(rbHandle,prog_id);
        }

        if (handle_stat==X_OK)
        {
            handle_stat=XCATALOG_FreeProgramHandle(rb_cat_handle,prog_handle);
        }
        else
        {
            stat=X_OK;
        }

        /*unlock*/
        if  (cat_lock_stat==X_OK)
            cat_lock_stat=XCATALOG_Unlock(rb_cat_handle);

        if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
            stat=cat_lock_stat;

        XDEBUG_LOW_REPORT_3(0u,"MK@NDS:QC:Playback reached new event part1 xconn=%d, progId=%d, stat=%d \n",xconn,prog_id,stat);
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbReceivedReachedNewEventPart2Msg(  _in_ XCONNECTION        xconn,          /* ENABLE_RB_SHARING */
                                                    _in_ XDURATION          position){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbReceivedReachedNewEventPart2Msg")

    XSTATUS                 stat=X_OK;/*function status*/
    XSTATUS                 cat_lock_stat=X_ERROR;
    XSTATUS                 handle_stat=X_ERROR;
    XSTATUS                 current_handle_stat=X_ERROR;
    XCATHANDLE              rb_cat_handle;
    XPROGHANDLE             prog_handle;
    XPROGHANDLE             current_prog_handle;
    XPROGRAM_ID             currentProgId=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID             prog_id=XPROGRAM_ID_ILLEGAL;
    XBOOL                   b_ReviewBuffer=XFALSE;
    XBOOL                   b_CurrentReviewBuffer=XFALSE;
    XBOOL                   isActive=XFALSE;
    PPLAY_HANDLE             playHandle=PPLAY_HANDLE_ILLEGAL;
    XULONG                  rbstreamingHandle=RBSTREAMING_HANDLE_ILLEGAL;
    RB_HANDLE               rbHandle=RB_HANDLE_ILLEGAL;
    XCONNECTION             playXconn=XCONNECTION_INVALID;
    XCONNECTION             playNewXconn=XCONNECTION_INVALID;
    XLOCATOR                destLocator;
    XPVR_RB_CLIENT_PROFILE  client_profile;
    PANEL_XCON_TYPE         xconnType=PANEL_XCON_TYPE_UNDEFINED;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE         playHttpHandle=PLAYHTTP_HANDLE_ILLEGAL;
#endif

    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
    {
        stat=RbGetNewPlayProgId(rbHandle,&prog_id);

        XDEBUG_LOW_REPORT_2 (0u, "new play prog id:%d stat:%d", prog_id, stat );

        if (stat==X_OK)
            stat=RbSetNewPlayProgId(rbHandle,XPROGRAM_ID_ILLEGAL);

        if (stat==X_OK)
            stat=RB_GetPlayXcon(rbHandle,&playXconn);

        if (stat==X_OK && prog_id!=XPROGRAM_ID_ILLEGAL && playXconn!=XCONNECTION_INVALID)
        {
            if (stat==X_OK)
                stat = RB_GetClientProfile(rbHandle, &client_profile );

            XDEBUG_LOW_REPORT_3 (0u, "stat:%d rbHandle:%d client_profile:%d", stat, rbHandle, client_profile );

            if(stat==X_OK)
            {
                if(client_profile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                {
                    stat=PPlay_FindByXcon(playXconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
                }
                else if(client_profile==XPVR_RB_CLIENT_PROFILE_CD)
                {
                    stat = PANEL_GetXConType(playXconn, &xconnType);

                    switch(xconnType)
                    {
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                        case PANEL_XCON_TYPE_PLAYHTTP :
                            stat=PlayHttp_FindByXcon(playXconn,PLAYHTTP_HANDLE_ILLEGAL,&playHttpHandle);
                            break;
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                        case PANEL_XCON_TYPE_CSTREAMING:
                            stat=RBStreaming_FindByXcon(playXconn, &rbstreamingHandle );
                            break;
#endif
#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                        case PANEL_XCON_TYPE_LTOHRB_NOTC:
                            stat = Ltohrb_NotcFindByXcon(playXconn, &rbstreamingHandle );
                            break;
#endif
                        default:
                            stat= X_OK;
                            break;
                    }
                    XDEBUG_LOW_REPORT_3(0u,"RB - playXconn = %d, xconnType = %d stat:%d\n", playXconn, xconnType, stat);
                }
                else
                {
                    stat = XSTATUS_ERROR;
                }
            }

            if (stat==X_OK)
                stat=RB_IsXconnActive(xconn,&isActive);

            if (stat==X_OK)
            {
                stat = RB_GetRBCatalog(rbHandle, &rb_cat_handle);
            }

            if (stat==X_OK)
            {
                cat_lock_stat=XCATALOG_Lock (rb_cat_handle);
                stat=cat_lock_stat;
            }

            /* Handle new playing program */
                /*find program*/
            if (stat==X_OK)
                handle_stat=XCATALOG_FindById (rb_cat_handle,&prog_handle,prog_id);

            if ((handle_stat==X_OK)&&(stat==X_OK))
            {
                stat=CATALOG_IsReviewBufferItem(rb_cat_handle,prog_handle,&b_ReviewBuffer);

                XDEBUG_LOW_REPORT_2 (0u, "stat:%d b_ReviewBuffer:%d", stat, b_ReviewBuffer );

                if (stat==X_OK)
                {
                    if(client_profile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                    {
                        stat=PPlay_GetProgram(playHandle,&currentProgId);
                    }
                    else if(client_profile==XPVR_RB_CLIENT_PROFILE_CD)
                    {
                        switch(xconnType)
                        {
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                            case PANEL_XCON_TYPE_PLAYHTTP :
                                stat=PlayHttp_GetProgram(playHttpHandle,&currentProgId);
                                break;
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                            case PANEL_XCON_TYPE_CSTREAMING:
                                stat=RBStreaming_GetPlayingProgid(rbstreamingHandle, &currentProgId);;
                                break;
#endif
#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                            case PANEL_XCON_TYPE_LTOHRB_NOTC:
                                stat = Ltohrb_NotcGetPlayingProgid(rbstreamingHandle, &currentProgId);
                                break;
#endif
                            default:
                                stat= X_OK;
                                break;
                        }
                    }
                    else
                    {
                        stat = XSTATUS_ERROR;
                    }
                }

                XDEBUG_LOW_REPORT_2 (0u, "rbstreamingHandle:%d currentProgId:%d", rbstreamingHandle, currentProgId );

                if (stat==X_OK)
                    current_handle_stat=XCATALOG_FindById (rb_cat_handle,&current_prog_handle,currentProgId);

                if ((current_handle_stat==X_OK)&&(stat==X_OK))
                {
                    if (stat==X_OK)
                        stat=CATALOG_IsReviewBufferItem(rb_cat_handle,current_prog_handle,&b_CurrentReviewBuffer);

                    if (stat==X_OK && b_ReviewBuffer==XTRUE && b_CurrentReviewBuffer==XTRUE)
                    {
                        /* Set proper status in catalog */
                        if (stat==X_OK)
                        {
                            if(client_profile==XPVR_RB_CLIENT_PROFILE_NATIVE)
                            {
                                stat=RbPlayNewEvent (xconn,rb_cat_handle,prog_id,position,rbHandle);
                            }
                            else if(client_profile==XPVR_RB_CLIENT_PROFILE_CD)
                            {
                                switch(xconnType)
                                {
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                                    case PANEL_XCON_TYPE_PLAYHTTP :
                                        stat=PlayHttp_GetProgram(playHttpHandle,&currentProgId);
                                        break;
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                                    case PANEL_XCON_TYPE_CSTREAMING:
                                        stat = RBStreaming_SetPlayingProgid(rbstreamingHandle, prog_id);
                                        break;
#endif
#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                                    case PANEL_XCON_TYPE_LTOHRB_NOTC:
                                        stat = Ltohrb_NotcSetPlayingProgid(rbstreamingHandle, prog_id);
                                        break;
#endif
                                    default:
                                        stat= X_OK;
                                        break;
                                }
                            }
                        }
                        XDEBUG_LOW_REPORT_3(0u,"Playback reached new event:pid:%d,offset:%d,status:0x%x\n",prog_id,position,stat);
                    }

                    current_handle_stat=XCATALOG_FreeProgramHandle(rb_cat_handle,current_prog_handle);
                }

                if (handle_stat==X_OK)
                {
                    handle_stat=XCATALOG_FreeProgramHandle(rb_cat_handle,prog_handle);
                }

                if (stat==X_OK)
                {
                    stat=handle_stat;
                }

                if (current_handle_stat==X_OK && stat==X_OK && b_ReviewBuffer==XTRUE)
                {
                    if (stat==X_OK)
                        stat=PPlay_FindByProgram(prog_id,PPLAY_HANDLE_ILLEGAL,&playHandle);

                    if (stat==PPLAY_ERR_NOT_FOUND)
                    {
                        XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");
                        stat=X_OK;
                    }

                    if ( (stat==X_OK) && ( playHandle!=PPLAY_HANDLE_ILLEGAL )&& (client_profile ==  XPVR_RB_CLIENT_PROFILE_NATIVE ))
                    {
                        stat=PPlay_GetXcon(playHandle,&playNewXconn);

                        if (stat == X_OK)
                            stat = RbSetPlayParams(rbHandle,playNewXconn, playHandle);

                        XDEBUG_LOW_REPORT_3(0u,"Set Play xconn=%d, rbHandle=%d, stat=0x%x\n",playNewXconn,rbHandle,stat);

                        if (stat == X_OK)
                        {
                            stat = RB_GetDestination(rbHandle, &destLocator);

                            if (stat == X_OK)
                            {
                                stat = XPVR_XCLIENT_NotifyEventByDestination(\
                                                        E_XPVR_NOTIFY_REACHED_NEW_EVENT,\
                                                        xconn,\
                                                        position,\
                                                        XCLIENT_ILLEGAL_ID,\
                                                        &destLocator);

                                XDEBUG_MILESTONE_3( 0u, "E_XPVR_NOTIFY_REACHED_NEW_EVENT prog_id:%d, xcon:%d, position: %d \n", prog_id, xconn, position);

                                MIL_LOG_3(
                                    stat,
                                    NOTIFY_PLAY_NEW_EVENT_REACHED__PROG_ID_d_XCON_d_OFFSET_IN_MS_d,
                                    prog_id, xconn, position);
                            }
                        }
                    }
                }
            }

                /*unlock*/
            if  (cat_lock_stat==X_OK)
                cat_lock_stat=XCATALOG_Unlock(rb_cat_handle);
            if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
                stat=cat_lock_stat;

        }   /* end if (stat==X_OK && prog_id!=XPROGRAM_ID_ILLEGAL && playXconn!=XCONNECTION_INVALID) */
    }   /* end if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL) */

    /* bug if reaching a new event but the current one is not visible */
    if (current_handle_stat != X_OK) {
        XDEBUG_LOW_REPORT_1(0u,"A new event is reached but the old one is not visible by RB : %d\n",current_handle_stat);
    } else {
    XDEBUG_LOW_REPORT_3(0u,"Playback reached new event:xconn:%d,offset:%d,status:0x%x\n",xconn,position,stat);
    }
    /* In case playback connection is in stopping state
     RbPlayNewEvent could return PLAY_ERR_ALREADY_PLAYING */
    XDEBUG_ASSERT ((stat == X_OK) || (stat == PPLAY_ERR_ALREADY_PLAYING) ||
        (stat == PPLAY_ERR_IN_TRANSITION));

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbPlayNewEvent (    _in_ XCONNECTION        xconn,          /*ENABLE_RB_SHARING (all play related calls should be changed to content streaming releated calls*/
                                    _in_ XCATHANDLE         cat_handle,
                                    _in_ XPROGRAM_ID        prog_id,
                                    _in_ XDURATION          position,
                                    _in_ RB_HANDLE          rbHandle){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbPlayNewEvent")

    XSTATUS             stat=X_OK;
    XSTATUS             old_handle_stat=X_ERROR;
    XSTATUS             cat_lock_stat=X_ERROR;
    XSTATUS             pbag_stat = X_OK;

    XPROGHANDLE         old_prog_handle;
    XPROGRAM_ID         oldProgId=XPROGRAM_ID_ILLEGAL;
    PPLAY_HANDLE        playHandle=PPLAY_HANDLE_ILLEGAL;
    XLOCATOR            playDest;
    PBAG_HANDLE         pbag_handle = PBAG_HANDLE_ILLEGAL;
    PANEL_XCON_TYPE     xconnType = PANEL_XCON_TYPE_UNDEFINED;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE     playHttpHandle = PLAYHTTP_HANDLE_ILLEGAL;
#endif
    XDEBUG_LOW_REPORT_2(0u,"RB - end prog_id = %d, xconn = %d\n", prog_id, xconn);

    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    stat = PANEL_GetXConType(xconn, &xconnType);
    if (stat==X_OK)
    {
        if(xconnType == PANEL_XCON_TYPE_UPLAY)
        {
            if (stat==X_OK)
                stat=PPlay_FindByXcon(xconn,PPLAY_HANDLE_ILLEGAL,&playHandle);

            if (stat==PPLAY_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");stat=X_OK;}

            if (stat==X_OK)
                stat=PPlay_GetProgram(playHandle,&oldProgId);

            if (stat==X_OK)
                stat=PPlay_GetDest(playHandle,&playDest);
        }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
        else if(xconnType == PANEL_XCON_TYPE_PLAYHTTP)
        {
            if (stat==X_OK)
                stat=PlayHttp_FindByXcon(xconn,PLAYHTTP_HANDLE_ILLEGAL,&playHttpHandle);

            if (stat==PLAYHTTP_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHttp Handle not found \n");stat=X_OK;}

            if (stat==X_OK)
                stat=PlayHttp_GetProgram(playHttpHandle,&oldProgId);

        }
#endif
    }

    if (prog_id != oldProgId) {
        if (stat == X_OK) {

           /* Update the new program id with PPLAY module. */
           if(xconnType == PANEL_XCON_TYPE_UPLAY)
           {
               stat = PPlay_UpdateRBProgId(playHandle, prog_id);
               XDEBUG_LOW_REPORT_1(0u,"Updated prog_id with PPLAY. stat: %d \n", stat);
           }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
           else  if(xconnType == PANEL_XCON_TYPE_PLAYHTTP)
           {
               stat = PlayHttp_UpdateRBProgId(playHttpHandle, prog_id);
               XDEBUG_LOW_REPORT_1(0u,"Updated prog_id with PLAYHTTP. stat: %d \n", stat);
           }
#endif
            if (stat == X_OK) {
                old_handle_stat = XCATALOG_FindById (cat_handle, &old_prog_handle, oldProgId);
                stat = old_handle_stat;
            }

            if (stat == X_OK)
                stat = pbag_stat;
        }

        if (old_handle_stat == X_OK) {
            old_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, old_prog_handle);
        }

        if (stat == X_OK) {
            stat = old_handle_stat;
        }
    }

    /*unlock*/
    if  (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock(cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_LOW_REPORT_4(0u,"finished old_event=%d, new_event=%d, position=%d, stat=0x%x\n",oldProgId,prog_id,position,stat);
    UNUSED_ARG(position)

    /* fix Sky CQ98035 In case playback connection is in stopping state
    Play_Start could return PLAY_ERR_ALREADY_PLAYING*/
    XDEBUG_ASSERT ((stat == X_OK) || (stat == PPLAY_ERR_ALREADY_PLAYING)
                    || (stat == PPLAY_ERR_IN_TRANSITION));

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsInDepth(   _in_ XCONNECTION        xconn,
                                _out_ XBOOL             *pIs_in_depth)
{
    XDEBUG_DEFINE_FUNC("RB_IsInDepth")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         rb_lock_stat = X_ERROR;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    PPLAY_HANDLE     playHandle=PPLAY_HANDLE_ILLEGAL;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE playhttpHandle=PLAYHTTP_HANDLE_ILLEGAL;
#endif
    PANEL_XCON_TYPE xconnType=PANEL_XCON_TYPE_UNDEFINED;
    XCONNECTION     tmpXconn=XCONNECTION_INVALID;
    XUCHAR          rbFileName[XFILE_NAME_MAX_LEN]="";
    XUCHAR          tmpFileName[XFILE_NAME_MAX_LEN]="";
    RB_HANDLE       tmpRbHandle=RB_HANDLE_ILLEGAL;
    XULONG          rbstreamingHandle=RBSTREAMING_HANDLE_ILLEGAL;
    XSHORT          index;
    *pIs_in_depth=XFALSE;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);
    if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat=RbFindFileName(rbHandle,rbFileName);
        if (stat==X_OK)
            stat=RbGetXconType(xconn,&xconnType);

		XDEBUG_LOW_REPORT_3(0u,"Xcon %d Xcon Type %d status %u\n", xconn, xconnType, stat);

        if (stat==X_OK && xconnType==PANEL_XCON_TYPE_RECORD)
        {
            stat=RbRecordFindByXcon(rbHandle,xconn,RECORD_HANDLE_ILLEGAL,&recHandle);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
            if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL)
                stat=Record_GetFileName(recHandle,rbFileName);

            for(index = 0; index < PPLAY_MAX_NUM_OF_HANDLES_PER_DEST; index++)
            {
                RbConvertIndexToHandle(UPPER_16(rbHandle),index, &tmpRbHandle);

                if (stat==X_OK)
                        stat=RB_GetPlayXcon(tmpRbHandle,&tmpXconn);
                if (stat==X_OK && tmpXconn!=XCONNECTION_INVALID)
                {
                    stat=RbGetXconType(tmpXconn,&xconnType);
                    if(stat==X_OK)
                    {   if(xconnType==PANEL_XCON_TYPE_UPLAY)
                        {
                            stat=PPlay_FindByXcon(tmpXconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
                            if (stat==PPLAY_ERR_NOT_FOUND)
                            {
                                XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");
                                stat=X_OK;
                            }
                            if (stat==X_OK && playHandle!=PPLAY_HANDLE_ILLEGAL)
                                stat=PPlay_GetFileName(playHandle,tmpFileName);
                            XDEBUG_LOW_REPORT_5(0u,"tmpRbHandle = %lu, playHandle = %d, tmpFileName = %s tmpXconn = %d stat = %d\n",tmpRbHandle,playHandle,tmpFileName,tmpXconn,stat);
                        }
                        else if(xconnType==PANEL_XCON_TYPE_CSTREAMING)
                        {
                            stat=RBStreaming_FindByXcon(tmpXconn, &rbstreamingHandle );
                            if (stat==XSTATUS_NOT_AVAILABLE)
                            {
                                XDEBUG_LOW_REPORT_0(0u,"!! RbStreamingHandle not found \n");
                                stat=X_OK;
                            }
                            if (stat==X_OK && rbstreamingHandle!=RBSTREAMING_HANDLE_ILLEGAL)
                            {
                                stat=RBStreaming_GetFileName(rbstreamingHandle,tmpFileName);
                            }
                            XDEBUG_LOW_REPORT_5(0u,"tmpRbHandle = %lu, rbstreamingHandle = %d, tmpFileName = %s tmpXconn = %d stat = %d\n",tmpRbHandle,rbstreamingHandle,tmpFileName,tmpXconn,stat);
                        }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                        else if(xconnType==PANEL_XCON_TYPE_PLAYHTTP)
                        {
                            stat=PlayHttp_FindByXcon(tmpXconn,PLAYHTTP_HANDLE_ILLEGAL,&playhttpHandle);
                            if (stat==PLAYHTTP_ERR_NOT_FOUND)
                            {
                                XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");
                                stat=X_OK;
                            }
                            if (stat==X_OK && playhttpHandle!=PLAYHTTP_HANDLE_ILLEGAL)
                                stat=PlayHttp_GetFileName(playhttpHandle,tmpFileName);
                            XDEBUG_LOW_REPORT_5(0u,"tmpRbHandle = %lu, playHandle = %d, tmpFileName = %s tmpXconn = %d stat = %d\n",tmpRbHandle,playhttpHandle,tmpFileName,tmpXconn,stat);

                        }
#endif
                    }
                }
                if (stat==X_OK && (strncmp((const char *)rbFileName,(const char *)tmpFileName,XFILE_NAME_MAX_LEN)==0) &&
                    strncmp((const char *)rbFileName,(const char *)"",XFILE_NAME_MAX_LEN) &&
                    strncmp((const char *)tmpFileName,(const char *)"",XFILE_NAME_MAX_LEN))
                {
                    *pIs_in_depth=XTRUE;
                    break;
                }
            }
        }
        else if (stat==X_OK)
        {
            if (xconnType==PANEL_XCON_TYPE_UPLAY)
            {
                stat=PPlay_FindByXcon(xconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
                if (stat==PPLAY_ERR_NOT_FOUND)
                {
                    XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");
                    stat=X_OK;
                }
                if (stat==X_OK && playHandle!=PPLAY_HANDLE_ILLEGAL)
                    stat=PPlay_GetFileName(playHandle,rbFileName);
            }
            else if (xconnType==PANEL_XCON_TYPE_CSTREAMING)
            {
                stat=RBStreaming_FindByXcon(xconn, &rbstreamingHandle );
                if (stat==XSTATUS_NOT_AVAILABLE)
                {
                    XDEBUG_LOW_REPORT_0(0u,"!! RbStreamingHandle not found \n");
                    stat=X_OK;
                }
                if (stat==X_OK && rbstreamingHandle!=RBSTREAMING_HANDLE_ILLEGAL)
                {
                    stat=RBStreaming_GetFileName(rbstreamingHandle,rbFileName);
                }
            }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            else if(xconnType==PANEL_XCON_TYPE_PLAYHTTP)
            {
                stat=PlayHttp_FindByXcon(xconn,PLAYHTTP_HANDLE_ILLEGAL,&playhttpHandle);
                if (stat==PLAYHTTP_ERR_NOT_FOUND)
                {
                    XDEBUG_LOW_REPORT_0(0u,"!! Playhttp Handle not found \n");
                    stat=X_OK;
                }
                if (stat==X_OK && playhttpHandle!=PLAYHTTP_HANDLE_ILLEGAL)
                    stat=PlayHttp_GetFileName(playhttpHandle,rbFileName);
                XDEBUG_LOW_REPORT_5(0u,"tmpRbHandle = %lu, playHandle = %d, tmpFileName = %s tmpXconn = %d stat = %d\n",tmpRbHandle,playhttpHandle,tmpFileName,tmpXconn,stat);

            }
#endif
            if (stat==X_OK)
                stat=RB_GetRecordXcon(rbHandle,&tmpXconn);
            if (stat==X_OK && tmpXconn!=XCONNECTION_INVALID){
                stat=RbRecordFindByXcon(rbHandle,tmpXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
                if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL)
                    stat=Record_GetFileName(recHandle,tmpFileName);
            }
            if (stat==X_OK)
                *pIs_in_depth=XTRUE;

            XDEBUG_LOW_REPORT_3(0u,"tmpFileName = %s tmpXconn = %d stat = %d\n",tmpFileName,tmpXconn,stat);

            if (stat==X_OK && strncmp((const char *)rbFileName,(const char *)tmpFileName,XFILE_NAME_MAX_LEN) &&
                strncmp((const char *)rbFileName,(const char *)"",XFILE_NAME_MAX_LEN) &&
                strncmp((const char *)tmpFileName,(const char *)"",XFILE_NAME_MAX_LEN))
                *pIs_in_depth=XFALSE;
        }

    }

    XDEBUG_LOW_REPORT_4(0u,"RB: rbFileName=%s, tmpFileName=%s, pIs_in_depth=%d, stat = %d  \n",
                                        rbFileName,tmpFileName,*pIs_in_depth, stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbIsXconnsReleased (   _in_ XCONNECTION        xconn,
                                        _out_ XBOOL             *b_IsAllRbXconnsReleased)
{
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbIsXconnsReleased")

    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;
    PANEL_XCON_TYPE     xconnType=PANEL_XCON_TYPE_UNDEFINED;
    XUSHORT             i,j;
    XSTATUS             stat=X_OK;/*function status*/

    *b_IsAllRbXconnsReleased = XTRUE;

    if (stat==X_OK)
    {
        stat=RB_FindByXconn(xconn,&rbHandle);
    }

    if (stat==RB_ERR_NOT_FOUND)
    {
        XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");
        stat=X_OK;
    }

    if (stat==X_OK)
    {
        stat=RbGetXconType(xconn,&xconnType);
    }


    XDEBUG_LOW_REPORT_4(0u,"rbHandle:%d xconn:%d xconnType:%d stat:%d", rbHandle, xconn,  xconnType, stat );

    /*record xconn is going to get released; check if any playback is active on this RB*/
    if (stat==X_OK && xconnType==PANEL_XCON_TYPE_RECORD )
    {
        i = UPPER_16(rbHandle);
        for ( j=0; (j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS);j++)
        {
            if(ReviewBuffer[i].rb_playback_instance[j].viewingXconn != XCONNECTION_INVALID )
            {
                XDEBUG_LOW_REPORT_3 (0u, "(%d,%d) pb xcon:%d", i, j, ReviewBuffer[i].rb_playback_instance[j].viewingXconn );
                *b_IsAllRbXconnsReleased = XFALSE;
                break;
            }
        }
    }
    /*playback(local/rbstreaming/transcode xconn is going to get released;
    check if any record or other playback is active on this RB*/
    else if(stat==X_OK && ((xconnType==PANEL_XCON_TYPE_UPLAY)
                        ||(xconnType==PANEL_XCON_TYPE_CSTREAMING)
                        || (xconnType==PANEL_XCON_TYPE_TRANSCODE)
                        || (xconnType==PANEL_XCON_TYPE_PLAYHTTP)))
    {
        /*check if rec ord is active*/
        if(ReviewBuffer[UPPER_16(rbHandle)].recordXconn != XCONNECTION_INVALID )
        {
            XDEBUG_LOW_REPORT_1 (0u, " rec xcon:%d", ReviewBuffer[UPPER_16(rbHandle)].recordXconn );
            *b_IsAllRbXconnsReleased = XFALSE;
        }
        else
        {
            /*check if any other playback apart from the current one is active*/
            i = UPPER_16(rbHandle);

            for ( j=0; (j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS);j++)
            {
                if((ReviewBuffer[i].rb_playback_instance[j].viewingXconn!=xconn)\
                    &&(ReviewBuffer[i].rb_playback_instance[j].viewingXconn != XCONNECTION_INVALID ))
                {
                XDEBUG_LOW_REPORT_3 (0u, "(%d,%d) pb xcon:%d", i, j, ReviewBuffer[i].rb_playback_instance[j].viewingXconn );
                    *b_IsAllRbXconnsReleased = XFALSE;
                    break;
                }

            }
        }
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsDefaultFile (  _in_ XUCHAR             *FileName,
                                    _out_ XBOOL             *b_IsReviewBufferDefaultFile)
{
    XDEBUG_DEFINE_FUNC("RB_IsDefaultFile")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         rb_lock_stat = X_ERROR;
    XUCHAR          default_file_name0[XFILE_NAME_MAX_LEN]="";
    XUCHAR          default_file_name1[XFILE_NAME_MAX_LEN]="";
    XUCHAR          default_file_name2[XFILE_NAME_MAX_LEN]="";
    XLONG           File0_Diff=0;
    XLONG           File1_Diff=0;
    XLONG           File2_Diff=0;
    unsigned int    i=0;        /*pvr_index of connection*/
    RB_HANDLE       rbHandle;   /* Handle corresponding to pvr_index (i) */

    *b_IsReviewBufferDefaultFile = XFALSE;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    for (i=0 ; i < RB_MAX_HANDLE ; i++){
        stat = RbGetHandleByIndex(i, &rbHandle);
        stat=RbGetDefaultFileName0(rbHandle,default_file_name0);
        stat=RbGetDefaultFileName1(rbHandle,default_file_name1);
        stat=RbGetDefaultFileName2(rbHandle,default_file_name2);
        if (stat==X_OK){
            File0_Diff = strcmp((const char *)FileName,(const char *)default_file_name0);
            File1_Diff = strcmp((const char *)FileName,(const char *)default_file_name1);
            File2_Diff = strcmp((const char *)FileName,(const char *)default_file_name2);
            if (File0_Diff==0 || File1_Diff==0 || File2_Diff==0){
                *b_IsReviewBufferDefaultFile = XTRUE;

                break;
            }
        }
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetGlobalNewFileName(    _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _in_ XUCHAR             *source_file_name,
                                            _out_ XUCHAR            *file_name)
{
    XDEBUG_DEFINE_FUNC("RB_GetGlobalNewFileName")

    XSTATUS     stat=X_OK;
    XSTATUS     rb_lock_stat = X_ERROR;
    XSTATUS     cat_lock_stat=X_ERROR;
    XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
    XBOOL       b_IsReviewBufferDefaultFile=XFALSE;
    XUCHAR      event_file_name[XFILE_NAME_MAX_LEN];
    XLONG       NameLen=0;
    XLONG       position=0;
    const XLONG minFileName = XFILE_NAME_MAX_LEN - 1;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_IsDefaultFile (source_file_name, &b_IsReviewBufferDefaultFile);

    if (stat==X_OK && b_IsReviewBufferDefaultFile){

        stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);

        if (stat==X_OK)
            stat = CATALOG_ConvertProgramIdToFileName (prog_id, event_file_name) ;

        NameLen=strlen((char *)event_file_name);
        if (NameLen > minFileName)
            position = NameLen - minFileName;

        sprintf ((char *)file_name,"%c%s",ReviewBufferFileNameE,&event_file_name[position]);        //RB_SAVE_TEMP should change to %s%l6c
    }
    else if (stat==X_OK && ((XUCHAR)source_file_name[0]!=(XUCHAR)ReviewBufferFileNameE)) {
        NameLen=strlen((char *)source_file_name);
        if (NameLen > minFileName)
            position = NameLen - minFileName;

            sprintf ((char *)file_name,"%c%s",ReviewBufferFileNameE,&source_file_name[position]);       //RB_SAVE_TEMP should change to %s%l6c
    }
    else{
        strncpy((char*)file_name,(char*)source_file_name,XFILE_NAME_MAX_LEN);
    }

        /*unlock*/
    if  (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    XDEBUG_LOW_REPORT_3(0u,"RB- source file=%s, out file=%s, stat=%d \n",source_file_name,file_name,stat);

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbIsReviewBufferOnSameChannel(  _in_ RB_HANDLE          rbHandle,
                                                _in_ XCATHANDLE         cat_handle,
                                                _in_ XPROGHANDLE        prog_handle,
                                                _out_ XBOOL             *bSameChannelAsRB){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbIsReviewBufferOnSameChannel")

    XSTATUS         stat=X_OK;              /*function status*/
    XSTATUS         cat_lock_stat=X_ERROR;          /*catalog lock*/
    XLOCATOR_EVENT  RB_event_ref;
    XLOCATOR_EVENT  event_ref;
    XUCHAR          event_ref_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XBOOL           isSameService=XFALSE;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_GetSource(rbHandle, &RB_event_ref);     /*NEW_RB*/

    if (stat==X_OK)
        stat=CATALOG_GetEventRef (cat_handle ,prog_handle , &event_ref );

    if (stat==X_OK) {
        TYPE2STR_EAPI_XLOCATOR_EVENT(&RB_event_ref, src_str);
        TYPE2STR_EAPI_XLOCATOR_EVENT(&event_ref, dest_str);
        XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSameService. first:%s, second:%s", src_str, dest_str);

        stat=XMW_LOCATOR_IsSameService( &RB_event_ref, &event_ref, &isSameService );

        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSameService. status:%d, is_same:%s", stat, XBOOL_TO_STRING(isSameService));
    }
    if (stat==X_OK && isSameService){

        *bSameChannelAsRB=XTRUE;
    }
    else{
        *bSameChannelAsRB=XFALSE;
    }
    TYPE2STR_XlocatorEvent( &event_ref, event_ref_str );

        /*unlock*/
    if  (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_5(0u,"cat_handle=%x,prog_handle=%d,event_ref=%s,bSameChannelAsRB=%d,stat=%d\n",cat_handle,prog_handle,event_ref_str,*bSameChannelAsRB,stat);

    return RB_STAT(stat);
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetPrevProgramInfo (  _in_ RB_HANDLE      rbHandle,
                                        _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE    prog_handle,
                                        _in_ XBOOL          *pbCanCutPrevEvent,
                                        _in_ XDURATION      *pxdPrevEnd )
{
/*!<
  \Description: Retrieve info of prev RB item in Catalog.
  \Parameters:
      \- XCATHANDLE : cat_handle
      \- XPROGHANDLE : prog_handle
      \- XBOOL : *pbCanCutPrevEvent
      \- XDURATION : *pxdPrevEnd
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetPrevProgramInfo")

    XSTATUS         stat =X_OK;
    XSTATUS         handle_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE     prev_prog_handle;
    XULONG          pvr_index=0;
    int             i=0;
    int             prev_RB_index = -1;
    int             prev_SFRB_index = -1;
    XBOOL           bSaveRequested = XFALSE;
    XBOOL           found = XFALSE;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          prev_file_name[XFILE_NAME_MAX_LEN]="";
    XDURATION       prev_end_save_point = XDURATION_NULL;
    XDURATION       curr_start_save_point = XDURATION_NULL;

    *pbCanCutPrevEvent = XFALSE ;  // Allow chopping of GT
    *pxdPrevEnd = 0;

    if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    if (stat == X_OK)
        stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name);

    if (stat==X_OK) {
        stat=XCATALOG_GetIndex (cat_handle,prog_handle,&pvr_index);
    }

    for (i = (int)(pvr_index-1) ; stat==X_OK && i >=0 ; i--){
        handle_stat = XCATALOG_GetItem (cat_handle, &prev_prog_handle, i);
        stat=handle_stat;

        if (stat==X_OK && CATALOG_IsReviewBuffer(cat_handle, prev_prog_handle)){

            if (stat == X_OK)
                stat=XCATALOG_GetPropString (cat_handle,prev_prog_handle,E_XCATALOG_PROP_FILE_NAME,prev_file_name);

            if (stat==X_OK && strncmp((char *)file_name,(char *)prev_file_name,XFILE_NAME_MAX_LEN)==0){
                stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle, prev_prog_handle,&bSaveRequested) ;

                if (stat==X_OK && found==XFALSE){
                    prev_RB_index=i;
                    found = XTRUE;
                }
                if (stat==X_OK && bSaveRequested==XTRUE){
                    prev_SFRB_index=i;
                    break;
                }
            }
        }

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prev_prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }
    }

    if ( stat == X_OK && prev_RB_index >= 0 ) {

        stat = RbCalculateStartSavePoint(rbHandle,cat_handle,prog_handle,&curr_start_save_point);
        if ( stat==X_OK && curr_start_save_point > XDURATION_NULL && RB_IS_DURATION_VALID(curr_start_save_point) ){
            *pxdPrevEnd = curr_start_save_point;

            *pbCanCutPrevEvent = XTRUE ;
        }

        if ( stat==X_OK && prev_SFRB_index >= 0 ){

            handle_stat = XCATALOG_GetItem (cat_handle, &prev_prog_handle, prev_SFRB_index);
            stat=handle_stat;

            if ( stat==X_OK )
                stat = RbCalculateEndSavePoint( rbHandle,cat_handle,prev_prog_handle,&prev_end_save_point);

            if ( stat==X_OK && prev_end_save_point > XDURATION_NULL ){
                if (RB_IS_DURATION_VALID(curr_start_save_point)) {
                *pxdPrevEnd = max (curr_start_save_point,prev_end_save_point);
                } else {
                    *pxdPrevEnd = prev_end_save_point;
                }

                *pbCanCutPrevEvent = XTRUE ;
            }

            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle,prev_prog_handle);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;

        }
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    XDEBUG_LOW_REPORT_4(0u,"prog_handle=%d,CanCutPrevEvent=%d,PrevEnd=%d,stat=%d\n",prog_handle,*pbCanCutPrevEvent,*pxdPrevEnd,stat);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetPrevReviewBufferProgID (   _in_ XCATHANDLE     cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XPROGRAM_ID    *prog_id)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetPrevReviewBufferProgID")

    XSTATUS         stat = X_OK;
    XSTATUS         handle_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE item_prog_handle;
    XULONG          pvr_index=0;
    int             i =0;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          item_file_name[XFILE_NAME_MAX_LEN];

    *prog_id=XPROGRAM_ID_ILLEGAL;

    if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    if (stat==X_OK)
        stat=CATALOG_GetProgramFileName(cat_handle,prog_handle,file_name);
    if (stat==XCATALOG_ERR_FILE_DOESNT_EXIST)
        stat=X_OK; //in this case file_name = "" (ignore this error)

    if (stat == X_OK)
        stat = XCATALOG_GetIndex(cat_handle ,prog_handle, &pvr_index);

    if ( stat == X_OK && pvr_index > 0 )
    {   // search for next RB event
        for ( i = (int)(pvr_index-1) ; i >= 0 && *prog_id==XPROGRAM_ID_ILLEGAL ; i-- )
        {
            handle_stat = XCATALOG_GetItem(cat_handle, &item_prog_handle, i);
            stat = handle_stat;

            if (stat == X_OK && CATALOG_IsReviewBuffer(cat_handle, item_prog_handle))
            {
                    stat=CATALOG_GetProgramFileName(cat_handle,item_prog_handle,item_file_name);
                if (stat==XCATALOG_ERR_FILE_DOESNT_EXIST)
                    stat=X_OK; //in this case item_file_name = "" (ignore this error)

                if ( stat==X_OK && ((!strncmp((char *)file_name,(char *)"",XFILE_NAME_MAX_LEN)) ||
                                    (!strncmp((char *)item_file_name,(char *)"",XFILE_NAME_MAX_LEN)) ||
                                    (!strncmp((char *)file_name,(char *)item_file_name,XFILE_NAME_MAX_LEN))))

                    stat=XCATALOG_GetProgramId(cat_handle,item_prog_handle,prog_id);
            }

            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, item_prog_handle);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        }
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_ReviewBufferActionFailed (   _in_ XCONNECTION        xconn,
                                                _in_ XPROGRAM_ID        prog_id,
                                                _in_ XBOOL              is_record)
{
    XDEBUG_DEFINE_FUNC("RB_ReviewBufferActionFailed")

    XSTATUS         rb_lock_stat = X_ERROR;
    RB_HANDLE   rbHandle=RB_HANDLE_ILLEGAL;
    XSTATUS stat=X_OK;                  /*function status*/

    UNUSED_ARG(prog_id)

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (is_record==XFALSE){
        XDEBUG_LOW_REPORT_1(0u,"MK@NDS:PVR_actionFailed:Review Buffer program play fail prog_id:%d.\n",prog_id);
    }
    /*if record faild,find play connection to close it*/
    else {
        if (stat==X_OK){
            stat=RB_FindByXconn(xconn,&rbHandle);
            if (stat==RB_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RbHandle not found \n");stat=X_OK;}
            XDEBUG_LOW_REPORT_1(0u,"MK@NDS:PVR_actionFailed:Review Buffer record fail, stopping review buffer [%d]\n",prog_id);
            if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
                stat=RB_Stop(rbHandle);
        }
    }

    XDEBUG_LOW_REPORT_2(0u,"RB - end prog_id = %d, stat = %d \n", prog_id, stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetEventStopRecordStatus (    _in_ XCONNECTION        xconn,
                                                _in_ XCATHANDLE         cat_handle,
                                                _in_ XPROGHANDLE        prog_handle,
                                                _in_ XDURATION          event_saved_end_position){

    XDEBUG_DEFINE_FUNC("RbSetEventStopRecordStatus")

    XEVENT_STATUS   event_status;       /*event status of program*/
    XSTATUS         stat=X_OK;              /*function status*/
    XSTATUS         cat_lock_stat=X_ERROR;
    XBOOL           is_file_exist;
    XBOOL           end_auto_guard_time=XFALSE;
    XRECORD_REASON  rec_reason = E_XREC_ERR_REASON_OK;
    XULONG          size;
    XDURATION       latency = XDURATION_NULL; /* permitted latency at end of recording */
    XDURATION       duration = XDURATION_NULL;
    XDURATION       real_duration = XDURATION_NULL;
    XDURATION       end_skevt_time = XDURATION_MAX;
    XDURATION       end_eit_time = XDURATION_MAX;
    XRECORD_REASON      reason = E_REC_ERR_REASON_OKAY;
    XREC_REASON_POLICY  policy = E_XREC_REASON_POLICY_DEFAULT;
#ifdef RECORD_EXTENSIONS
    XULONG          end_extension = 0;
    XDURATION       gt_duration = XDURATION_NULL;
#endif
    XULONG          start_skevt_time = XDURATION_MAX;

    XBOOL           strategy_record;

#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
    XBOOL           start_auto_guard_time=XFALSE;
    XULONG          start_eit_time = XDURATION_MAX;
#endif

    UNUSED_ARG(xconn)


    if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    /*get status*/
    if (stat==X_OK)
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
    /*get the real duration*/
    if (stat==X_OK)
     stat=XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG *)&real_duration);

    if (stat==X_OK){
        if ((event_status==E_XEVENT_STAT_FAILED_RECORDING) || (event_status==E_XEVENT_STAT_RECORD)){
            event_status=E_XEVENT_STAT_FAILED_RECORDING;
        }
    }
    if ( (stat==X_OK) && (event_status!=E_XEVENT_STAT_FAILED_RECORDING)){
        stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &is_file_exist);
        if ( is_file_exist== XFALSE ) {
            event_status=E_XEVENT_STAT_FAILED_RECORDING;
            rec_reason = E_XREC_ERR_FILE_CHOP;
        }
/* Adding requirements of CQ 267009 */
#if((defined (XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH)) || (defined (XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH)))
        else if (stat==X_OK &&
            (event_status == E_XEVENT_STAT_RECORDED || event_status == E_XEVENT_STAT_PARTIAL_RECORDING ||
            event_status == E_XEVENT_STAT_RECORDING )) {
#else
        else if (stat==X_OK && event_status==E_XEVENT_STAT_RECORDED){
#endif

            if (stat==X_OK)
                stat=XSETUP_GetAllowedLatency (&latency);
            if (stat==X_OK)
                stat=XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_DURATION_EXTENDED,(XULONG *)&duration);
            if (stat == X_OK)
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *) &end_eit_time);
            if (stat == X_OK)
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)&end_skevt_time);
            if (stat==X_OK)
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)&start_skevt_time);
            if (stat==X_OK)
            {
#ifdef XTVSER_FEATURE_EGT_EXTENSION
                stat=CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &end_auto_guard_time);
#else
                stat=XSETUP_GetEndAutoRecordGuardTime (&end_auto_guard_time);
#endif /* XTVSER_FEATURE_EGT_EXTENSION */
            }
#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
            if (stat==X_OK)
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)&start_eit_time);
            if (stat==X_OK)
                stat=XSETUP_GetStartAutoRecordGuardTime(&start_auto_guard_time);
#endif

            XDEBUG_LOW_REPORT_1(0u,"real_duration before correcting for guard times=%d\n", real_duration);

            /* Calculate Real Duration with out Guard Time duration  */
#ifdef RECORD_EXTENSIONS

            /* if there is the event with the end extension,
            then the extension should be consideerd as body of the event */
            if (stat == X_OK)
            {
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION, &end_extension);
            }

            if (stat==X_OK && (end_eit_time != XDURATION_MAX || end_skevt_time != XDURATION_MAX) ){
                if (end_eit_time!=XDURATION_MAX  && (end_auto_guard_time || end_skevt_time==XDURATION_MAX) && (event_saved_end_position > end_eit_time) ){
                    gt_duration = event_saved_end_position - end_eit_time - end_extension;
                    if(gt_duration > 0)
                    {
                        real_duration -= gt_duration;
                    }
                    XDEBUG_LOW_REPORT_4(0u,"real_duration=%d,  event_saved_end_position=%d, end_eit_time=%d, end extension=%d \n",
                        real_duration, event_saved_end_position, end_eit_time, end_extension);
                }
                else if (end_skevt_time!=XDURATION_MAX && (event_saved_end_position > end_skevt_time) ){
                    gt_duration = event_saved_end_position - end_skevt_time - end_extension;
                    if(gt_duration > 0)
                    {
                        real_duration -= gt_duration;
                    }
                    XDEBUG_LOW_REPORT_4(0u,"real_duration=%d,  event_saved_end_position=%d, end_skevt_time=%d, end extension=%d \n",
                        real_duration, event_saved_end_position, end_skevt_time, end_extension);
                }
            }

#else
#if defined (XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH)
            if (stat==X_OK && (start_eit_time != XDURATION_MAX || start_skevt_time != XDURATION_MAX) ){
                if (start_eit_time!=XDURATION_MAX  && (start_auto_guard_time || start_skevt_time==XDURATION_MAX)){
                    real_duration -= start_eit_time;
                    XDEBUG_LOW_REPORT_2(0u,"real_duration=%d, start_eit_time=%d \n", real_duration, start_eit_time);

                }
                else if (start_skevt_time!=XDURATION_MAX){
                    real_duration -= start_skevt_time;
                    XDEBUG_LOW_REPORT_2(0u,"real_duration=%d, start_skevt_time=%d \n", real_duration, start_skevt_time);

                }
            }
#else /* else is required to avoid repeated decrement of start_skevt_time from real_dur*/
            if((stat == X_OK) && (RB_IS_DURATION_VALID(start_skevt_time)))
            {
                real_duration -= start_skevt_time;
                XDEBUG_LOW_REPORT_2(0u,"real_duration=%d,  start_skevt_time=%d\n", real_duration, start_skevt_time);
                }
#endif
#if 0
            if (RB_IS_DURATION_VALID(end_skevt_time) && (event_saved_end_position > end_skevt_time) )
            {
                    real_duration -= event_saved_end_position - end_skevt_time;
                    XDEBUG_LOW_REPORT_3(0u,"real_duration=%d,  event_saved_end_position=%d, end_skevt_time=%d \n", real_duration, event_saved_end_position, end_skevt_time);
                }
#endif

#endif
            XDEBUG_LOW_REPORT_3(0u,"duration=%d, real_duration=%d, stat=%d \n", duration, real_duration, stat);

#ifdef XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH

            latency = XTVSER_CONFIG_DIRECTV_PART_REC_ALLOWED_MISS_TOTAL;

#elif defined (XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH)

            latency = XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_RB;
#endif

            if((stat==X_OK) && ((duration - real_duration) > latency))
            {
                event_status=E_XEVENT_STAT_PARTIAL_RECORDED;
                if (stat==X_OK){
                    reason = E_REC_WARN_REASON_WRONG_TIMING;
                    /* set reason only if there is no other error */
                    policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;

                    stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, reason, policy, XTRUE);
                }
            }
        }
    }

   /* if the event was already in PART-REC and without reason, it must have been cancelled */
    if ((stat == X_OK) && (event_status == E_XEVENT_STAT_PARTIAL_RECORDED) && (reason == E_REC_ERR_REASON_OKAY)) {
        reason = E_REC_ERR_REASON_REQUESTED;
        /* Force the new reason */
        policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
        stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, reason, policy, XTRUE);
    }

    if (stat==X_OK)
        stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &strategy_record);

    if ((stat==X_OK) && (strategy_record == XTRUE)) {

        /*check for minimum real duration*/
        if(real_duration < PVR_MIN_FILE_DURATION) {
            event_status=E_XEVENT_STAT_FAILED_RECORDING;
        }
          /*delete failed programs*/
        if ( event_status==E_XEVENT_STAT_FAILED_RECORDING ) {
            stat=CATALOG_deleteRecordFile (cat_handle,prog_handle, XFALSE);
            if (stat==X_OK)  {
                stat=CATALOG_SetFailedEvent(cat_handle,prog_handle,rec_reason, E_XREC_REASON_POLICY_DEFAULT);
            }
        }
        if (stat==X_OK){
            stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG) event_status,XFALSE);
            XDEBUG_LOW_REPORT_3(0u,"Set E_XCATALOG_PROP_EVENT_STATUS prog_handle=%d,  event_status=%d, stat=%d \n", prog_handle, event_status, stat);
        }
        if (stat==X_OK){
            /* for CQ01498706 :Reset the event position in RB to be set accordingly incase RB restart on the same event*/
            stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_RECORD_START_POSITION,(XULONG) XDURATION_MAX,XFALSE);
            XDEBUG_LOW_REPORT_3(0u,"Set E_XCATALOG_PROP_RB_RECORD_START_POSITION prog_handle=%d,  event_status=%d, stat=%d \n", prog_handle, event_status, stat);
        }


    }

    if (stat==X_OK && CATALOG_IsReviewBuffer(cat_handle,prog_handle)){  //NEW_SPACE_AVE
        stat=CATALOG_GetProgramSizeInKB (cat_handle,prog_handle,&size);
        if (stat==X_OK)
            stat=CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG)size, XTRUE);
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetEventPositionValues (  _in_ XCONNECTION        xconn,
                                            _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _in_ XDURATION          time_base_offset) {

    XDEBUG_DEFINE_FUNC("RbSetEventPositionValues")

    XSTATUS         stat = X_OK;                    /* status */
    XSTATUS         cat_lock_stat = X_ERROR;        /* status for lock */
    XDURATION       real_duration = XDURATION_NULL; /* real duration of recorded file */

    UNUSED_ARG(xconn)

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* get real duration - use special function for the case when the connection is still running */
    if (stat == X_OK)
        stat = XCATALOG_GetRealDuration (cat_handle, prog_handle, &real_duration);

    /* if EIT start offset is beyond the beginning of the file - set it to 1, but not to 0, */
    /* to indicate that the beginning is at the start of the file */
    /* If EIT start offset is after the end of the file (e.g. stop during G.T.) then set the value */
    /* to XDURATION_MAX because the start is not in the file */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                    E_XCATALOG_PROP_EIT_START_OFFSET, 1);

    /* If EIT end offset is after the end of the file (e.g. stop during G.T.) then set the value to 0 - */
    /* indicating EIT didn't end during the file recording */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_EIT_END_OFFSET, 0);

    /* if SKEVT end offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
    {
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
            E_XCATALOG_PROP_RECORD_START_GT_OFFSET, 0);

        XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_RECORD_START_GT_OFFSET prog_handle: %d real_duration: %d offset: %d stat: %d\n",
            prog_handle, real_duration, time_base_offset, stat);
    }
    /* if SKEVT start offset is beyond the beginning of the file - set it to 0 */
    /* if SKEVT start offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
    {
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_SCHEDULED_START_OFFSET, 0);

        XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_SCHEDULED_START_OFFSET prog_handle: %d real_duration: %d offset: %d stat: %d\n",
            prog_handle, real_duration, time_base_offset, stat);
    }
    /* if SKEVT end offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_SCHEDULED_END_OFFSET, 0);

    /* if SKEVT end offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_RECORD_START_GT_OFFSET, 0);

    /* if SKEVT end offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_RECORD_END_GT_OFFSET, 0);

    /* if SKEVT end offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_RECORD_START_REX_OFFSET, 0);

    /* if SKEVT end offset is after the end of the file then set the value to XDURATION_MAX */
    if (stat == X_OK)
        stat = RbSetEventPositionValue(cat_handle, prog_handle, real_duration, time_base_offset,
                E_XCATALOG_PROP_RECORD_END_REX_OFFSET, 0);

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if (stat == X_OK)
        stat = cat_lock_stat;

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_getNewFileName(  _in_ RB_HANDLE  rbHandle,
                                    _out_ XUCHAR    *file_name)
{
    XDEBUG_DEFINE_FUNC("RB_getNewFileName")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XBOOL           is_used = XFALSE;
    XCONNECTION     usedXconn=XCONNECTION_INVALID;
    XBOOL           does_file_exist = XFALSE;

    XULONG          TempIndex=0;
    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XDEBUG_LOW_REPORT_0 ( 0u, "Check for valid file name for RB" );

    if(stat==X_OK)
    {
        do
        {
            sprintf ((char*)file_name,"RBS%d", (int)TempIndex);
            stat = PANEL_IsFileExist(file_name,&does_file_exist);
            stat |= PVR_isFileUsedByXcon(XCONNECTION_INVALID, (XUCHAR*)file_name,&is_used,&usedXconn);
            if((stat==X_OK)&&(is_used==XFALSE)&&(does_file_exist == XFALSE))
            {
                XDEBUG_LOW_REPORT_1 ( 0u, "File Name :%s is available", file_name );
                break;
            }
            TempIndex = (TempIndex + 1)%255;

        } while (XTRUE);
    }
    XDEBUG_LOW_REPORT_3(0u,"RB-  file_name=%s,  is_used=%d, stat=%d \n", file_name, is_used, stat);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetLastCutPositionByXcon(_in_ XCONNECTION        xconn,
                                            _out_ XDURATION         *last_cut_position)
{
    XDEBUG_DEFINE_FUNC("RB_GetLastCutPositionByXcon")

    XSTATUS         stat=X_OK;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;

        stat=RB_FindByXconn(xconn,&rbHandle);

    XDEBUG_ASSERT (rbHandle!=RB_HANDLE_ILLEGAL);

    if (stat==X_OK)
        stat=RbGetLastCutPosition(rbHandle,last_cut_position);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetLastSplitCutPositionByXcon(   _in_ XCONNECTION        xconn,
                                                    _out_ XDURATION         *last_split_cut_position)
{
    XDEBUG_DEFINE_FUNC("RB_GetLastCutPositionByXcon")

    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         stat=X_OK;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_FindByXconn(xconn,&rbHandle);

    XDEBUG_ASSERT (rbHandle!=RB_HANDLE_ILLEGAL);

    if (stat==X_OK)
        stat=RbGetLastSplitCutPosition(rbHandle,last_split_cut_position);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetSaveFromRBSize(_in_ RB_HANDLE rbHandle,
                                     _out_ XULONG   *   size)
{
    XDEBUG_DEFINE_FUNC("RB_GetSaveFromRBSize")

    XSTATUS     stat=X_OK;
    XSTATUS         cat_lock_stat = X_ERROR, handle_stat = X_ERROR;
    XSTATUS         rb_lock_stat = X_ERROR;
    int             i=0, j=0;
    XPROGRAM_ID     prog_id = XPROGRAM_ID_ILLEGAL;
    XULONG          catalog_size ;
    //XBOOL         isRecording = XFALSE ;
    XBOOL           isSaveRequested = XFALSE;
    XBOOL           isTempSRB = XFALSE;
    XBOOL           isSameFile = XFALSE;
    XPROGHANDLE     hProgram ;
    XCATHANDLE      hCatalog;
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          event_file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          rec_file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          play_file_name[XFILE_NAME_MAX_LEN]="";
  XUCHAR                  full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR          drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XDURATION       start_time_extra = XDURATION_NULL, end_time_extra = XDURATION_NULL ;
    XDURATION       end_eit_time = XDURATION_NULL ;
    XDURATION       start_rec_time =XDURATION_MAX;

    XDURATION       start_save_time =XDURATION_NULL, end_save_time = XDURATION_NULL ;
    XDURATION       prev_end_save_time = XDURATION_NULL ;
    XDURATION       file_saved_duration[REVIEW_BUFFER_MAX_FILES] = {XDURATION_NULL,XDURATION_NULL};
    XDURATION       last_stop_record = XDURATION_NULL, end_time = XDURATION_NULL;
    XDURATION       real_cut_position = XDURATION_NULL;
    XDURATION       file_duration = XDURATION_NULL;
    XDURATION       total_duration = XDURATION_NULL;
    XBOOL           isInSplit=XFALSE;
    XULONG          AvrBitrate=0;

    *size = 0;
    end_eit_time    = 0;

    /* lock the record module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat == X_OK) {
        stat = RB_GetRBCatalog(rbHandle, &hCatalog);
    }
    /* SARA_: Added lock here from non-internal function. */
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (hCatalog);
        stat=cat_lock_stat;
    }

  if (stat == X_OK)
    stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

    for ( j = 0 ; j < REVIEW_BUFFER_MAX_FILES && stat == X_OK; j++ ){

        if (stat==X_OK)
            stat=RbGetIsInSplit(rbHandle,&isInSplit);

        strncpy((char*)file_name,(char*)"",XFILE_NAME_MAX_LEN);

        if (stat==X_OK && j==0){
            stat=RB_GetRecordXcon(rbHandle,&recRbXconn);
            if (stat==X_OK && recRbXconn!=XCONNECTION_INVALID){
                stat=RbRecordFindByXcon(rbHandle,recRbXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
                if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
                if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL)
                    stat=Record_GetFileName(recHandle,rec_file_name);
            }
            if (stat==X_OK){
                strncpy((char*)file_name,(char*)rec_file_name,XFILE_NAME_MAX_LEN);
                stat = RbGetLastCutPosition(rbHandle, &real_cut_position);
            }
        }
        else if (stat==X_OK && isInSplit==XTRUE){
            stat=RbGetPlayFileName(rbHandle,play_file_name);
            if (stat==X_OK)
                stat = RbGetLastSplitCutPosition(rbHandle, &real_cut_position);
            if (stat==X_OK)
                strncpy((char*)file_name,(char*)play_file_name,XFILE_NAME_MAX_LEN);
        }

        if (stat==X_OK && strncmp((char *)file_name,(char *)"",XFILE_NAME_MAX_LEN)!=0){
      stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, full_file_name);
      if (stat == X_OK)
              stat=PANEL_GetFileDuration(full_file_name,&file_duration);
            if (stat==X_OK)
                file_saved_duration[j] = file_duration;

            if (stat == X_OK)
                stat = XCATALOG_GetNumItems(hCatalog, &catalog_size);

            for ( i = 0 ; (X_OK == XCATALOG_GetNumItems(hCatalog, &catalog_size)) && (i < (int)(catalog_size)) && (stat == X_OK); i++ )
            {
                handle_stat = XCATALOG_GetItem(hCatalog, &hProgram, i);
                stat = handle_stat;

                if (!CATALOG_IsReviewBuffer(hCatalog, hProgram) )
                {
                    if (handle_stat == X_OK)
                        handle_stat = XCATALOG_FreeProgramHandle (hCatalog, hProgram);
                    if (handle_stat != X_OK && stat == X_OK)
                        stat = handle_stat;
                    continue;
                }

                // init flags
                isSaveRequested = XFALSE;
                isTempSRB = XFALSE;
                //isRecording = XFALSE;
                last_stop_record = 0;
                end_time = 0;

                // get the status of this program
                if (stat == X_OK)
                    stat = CATALOG_IsSaveRequestFromRB (hCatalog, hProgram, &isSaveRequested);

                if (stat == X_OK)
                {
                    stat = XCATALOG_GetPropBool(hCatalog, hProgram, E_XCATALOG_PROP_TEMP_SRB, &isTempSRB);
                }

                //if (stat == X_OK)
                //  isRecording = EVENT_IsRecording(hCatalog, hProgram);

                if (stat == X_OK && !isSaveRequested) // check if part of the event was marked to save
                    stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *) & last_stop_record);

                // Get the offset from the RB start
                if (stat == X_OK)
                    stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_RB_END_TIME_EVENT, (XULONG *) &end_time);

                if (stat==X_OK)
                    stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *) &start_rec_time);

                if (stat==X_OK)
                    stat = RbGetProgramExtStartTime (hCatalog, hProgram, & start_time_extra);
                if (stat==X_OK)
                    stat = RbGetProgramExtEndTime (hCatalog, hProgram, & end_time_extra);

                if (stat == X_OK)
                    stat = XCATALOG_GetProgramId (hCatalog, hProgram, &prog_id);

                if (stat==X_OK)
                    stat=XCATALOG_GetPropString (hCatalog ,hProgram ,E_XCATALOG_PROP_FILE_NAME, event_file_name);

                if (stat==X_OK && (strncmp((char *)file_name,(char *)event_file_name,XFILE_NAME_MAX_LEN)==0) )
                    isSameFile=XTRUE;
                else
                    isSameFile=XFALSE;

                if (stat != X_OK || isSameFile==XFALSE ||
                    (last_stop_record==0 && (isSaveRequested==XFALSE || isTempSRB == XTRUE)))
                {
                    if (stat == X_OK){
                        stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *) &end_eit_time);
                    }


                    if (handle_stat == X_OK)
                        handle_stat = XCATALOG_FreeProgramHandle (hCatalog, hProgram);
                    if (handle_stat != X_OK && stat == X_OK)
                        stat = handle_stat;

                    if ( isSameFile==XFALSE ) {
                        break;
                    }

                    continue;
                }

                if(stat == X_OK)
                {
                    stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *) &end_eit_time);
                }

                if (stat == X_OK){
                    if (RB_IS_DURATION_VALID(start_rec_time)){
                        start_save_time = max(real_cut_position, start_rec_time);
                    }
                    else{
                        start_save_time = real_cut_position;
                    }

                    if ((isSaveRequested==XTRUE) && (isTempSRB == XFALSE)){
                        if (end_eit_time > 0){
                            end_save_time = min(file_duration,(end_eit_time + end_time_extra));
                        }
                        else if (end_eit_time == 0){
                            end_save_time = file_duration;
                        }
                    }
                    else{
                        end_save_time = last_stop_record;
                    }
                }

                XDEBUG_LOW_REPORT_3(0u,"hProgram = %d, start_save_time %d, end_save_time %d",
                    hProgram,start_save_time, end_save_time);

                if (start_save_time > prev_end_save_time)
                    file_saved_duration[j] -= (start_save_time - prev_end_save_time);

                if (stat == X_OK){
                    prev_end_save_time = end_save_time;
                }

                if (handle_stat == X_OK)
                    handle_stat = XCATALOG_FreeProgramHandle (hCatalog, hProgram);
                if ((handle_stat != X_OK) && (stat == X_OK))
                    stat = handle_stat;

            } // "for" loop end

            if (stat == X_OK && (file_saved_duration[j] > (file_duration - end_save_time)) && (file_duration >= end_save_time) )
                file_saved_duration[j] -= file_duration - end_save_time;
            else if (stat == X_OK)
                file_saved_duration[j] = 0;
        }
        else{
            file_saved_duration[j] = 0;
        }
    }

    if (cat_lock_stat==X_OK) {
        cat_lock_stat=XCATALOG_Unlock(hCatalog);
    }
    if (stat==X_OK) {
        stat=cat_lock_stat;
    }

    for ( j = 0 ; j < REVIEW_BUFFER_MAX_FILES && stat == X_OK; j++ ){
        total_duration += file_saved_duration[j];
        XDEBUG_LOW_REPORT_2(0u,"file_saved_duration #%d = %d \n",j,file_saved_duration[j]);
    }

    if (stat==X_OK)
        stat = RB_GetAverageBitrate(rbHandle, XPROGRAM_ID_ILLEGAL, &AvrBitrate);

    if (stat==X_OK)
        *size = ((AvrBitrate / (BIT_PER_BYTE*BYTE_PER_KILO_BYTE)) * (total_duration / MILI_PER_SEC)); /*AvrBitrate is  in KBIT Per Sec*/

    XDEBUG_LOW_REPORT_1(0u,"ret size = %d \n",*size);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_UseRbEventStatus(_in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE prog_handle,
                                    _out_ XBOOL *useRbEventStatus)
{
    XDEBUG_DEFINE_FUNC("RB_UseRbEventStatus")

    XBOOL           isRB = XFALSE; /* is this event an RB event? */
    XBOOL           isSFRB = XFALSE; /* is the event marked by the user to be saved? */
    XBOOL           isRbFailed = XFALSE;
    XSTATUS         stat = XSTATUS_OK;
    XSTATUS         lock_stat = XSTATUS_OK;
    XDURATION       last_save_point = XDURATION_MAX; /* the point where save was toggled off */

    /* by default, we will return XFALSE */
    *useRbEventStatus = XFALSE;

    /* Lock the catalog, exit if failed */
    lock_stat = XCATALOG_Lock(cat_handle);
    XPVR_GO(lock_stat == XSTATUS_OK);

    /* We want to use the RB_BOOKING_STATUS only for toggled off RB events */
    stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isRB);
    XPVR_GO(stat == XSTATUS_OK);

    if (isRB == XFALSE) {
        XDEBUG_LOW_REPORT_0(0u,"Non-RB event! RB_BOOKING_STATUS won't be used");
        XPVR_GO(0);
    }

    stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle, &isSFRB);
    XPVR_GO(stat == XSTATUS_OK);

    if (isSFRB == XTRUE) {
        XDEBUG_LOW_REPORT_0(0u,"SFRB event! RB_BOOKING_STATUS won't be used");
        XPVR_GO(0);
    }

         /*CQ62851 fix*/
    /* Get the LAST_SAVE_POINT (LSP) */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                  E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                  (XULONG *) &last_save_point);
    XPVR_GO(stat == XSTATUS_OK);

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, &isRbFailed);
    XPVR_GO(stat == XSTATUS_OK);
    if (last_save_point == 0 && isRbFailed == XFALSE)
    {
        XDEBUG_LOW_REPORT_0(0u,"non SFRB and not toggled off event! RB_BOOKING_STATUS won't be used");
        XPVR_GO(0);
    }

    /* If we got to this point, it means (isRB == XTRUE && isSFRB == XFALSE),
     * i.e., this is a toggled off event. */
    XDEBUG_LOW_REPORT_0(0u,"Toggled off RB event! using RB_BOOKING_STATUS");
    *useRbEventStatus = XTRUE;

    XPVR_EXIT_POINT;

    /* Unlock the catalog */
    if (lock_stat == XSTATUS_OK) {
        lock_stat = XCATALOG_Unlock (cat_handle);
    }
    if (stat == XSTATUS_OK) {
        stat = lock_stat;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbUpdateEventBookingStatus(_in_ XCATHANDLE cat_handle,
                                           _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Update the RB_BOOKING_STATUS of the given program.
        Note thet we only guarantee that this property has a correct value
        if the event is a toggled-off RB event. If it is not, the property's
        value will not be updated.
  \Parameters:
  \Returns:
  \see RB_UseRbEventStatus
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbUpdateEventBookingStatus")

    XBOOL           isRB = XFALSE; /* is this event an RB event? */
    XBOOL           isSFRB = XFALSE; /* is the event marked by the user to be saved? */
    XEVENT_STATUS   booking_status = E_XEVENT_STAT_ILLEGAL; /* the value to which we'll set
                                                               the booking status */
    XDURATION       last_save_point = XDURATION_MAX; /* the point where save was toggled off */
    XDURATION       duration = XDURATION_MAX; /* the event's duration */
    XBOOL           user_still_recording = XFALSE; /* is user interested in recording
                                                      the rest of the event? */
    XBOOL           isRbFailed = XFALSE;    /* is this event was failed before the RB started recording it?
                                        see 643574 for more info */
    XBOOL           is_long_enough = XFALSE; /* is duration long enough to not fail? */
    XDURATION       skevt_duration = XDURATION_MAX; /* event's scheduled duration */
    XDURATION       latency = XDURATION_MAX; /* the duration we're allowed to miss at the
                                                beginning or the end of an event */
    XSTATUS         stat = XSTATUS_OK;
    XSTATUS         lock_stat = XSTATUS_OK;

    /* Lock the catalog, exit if failed */
    lock_stat = XCATALOG_Lock(cat_handle);
    XPVR_GO(lock_stat == XSTATUS_OK);

    /*
     * This function is based on the algorithm described in XT-T892,
     * Section 6.2.2, Figure 1. Please keep the document and the algorithm
     * in sync!
     */

    /* Make sure this is a RB event */
    stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isRB);
    XPVR_GO(stat == XSTATUS_OK);

    if (isRB == XFALSE) {
        XDEBUG_LOW_REPORT_0(0u,"Non-RB event! RB_BOOKING_STATUS won't be set");
        XPVR_GO(0);
    }

    /* Make sure this is a toggled off event */
    stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle, &isSFRB);
    XPVR_GO(stat == XSTATUS_OK);

    if (isSFRB == XTRUE) {
        XDEBUG_LOW_REPORT_0(0u,"SFRB event! RB_BOOKING_STATUS won't be set");
        XPVR_GO(0);
    }

    /* Get the LAST_SAVE_POINT (LSP) */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                  E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                  (XULONG *) &last_save_point);
    XPVR_GO(stat == XSTATUS_OK);
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, &isRbFailed);
    XPVR_GO(stat == XSTATUS_OK);


    /* If the LSP is invalid or 0, set the event status to FAILED */
    if ((last_save_point == 0 && isRbFailed == XTRUE)|| !PVR_IS_VALID_DURATION(last_save_point)) {
        booking_status = E_XEVENT_STAT_FAILED_RECORDING;
        XDEBUG_LOW_REPORT_0(0u,"EventToSetoToBeFailed! Setting RB_BOOKING_STATUS to FAILED");
    }
    /* Otherwise, if LSP > 0 ... */
    else {
        /* Collect the rest of the information we'll need ... */
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                      E_XCATALOG_PROP_DURATION,
                                      (XULONG *) &skevt_duration);
        XPVR_GO(stat == XSTATUS_OK);

        if (!PVR_IS_VALID_DURATION(skevt_duration)) {
            skevt_duration = 0;
        }

        stat = RB_GetEventDuration(cat_handle, prog_handle, &duration,
                                   &user_still_recording);
        XPVR_GO(stat == XSTATUS_OK);

        stat = PVR_IsFileExist(cat_handle, prog_handle,
                               duration, &is_long_enough);
        XPVR_GO(stat == XSTATUS_OK);

        stat = XSETUP_GetAllowedLatency(&latency);
        XPVR_GO(stat == XSTATUS_OK);

        /* ... and calculate the status */

        if (is_long_enough == XFALSE && user_still_recording == XFALSE) {
            XDEBUG_LOW_REPORT_1(0u,"Setting RB_BOOKING_STATUS to FAILED "
                            "(event's duration %d is too short)", duration);
            booking_status = E_XEVENT_STAT_FAILED_RECORDING;
        } else if (duration < skevt_duration - latency) {
            XDEBUG_LOW_REPORT_3(0u,"Setting RB_BOOKING_STATUS to PARTREC "
                            "(duration: %d, skevt_duration: %d, latency: "
                            "%d)", duration, skevt_duration, latency);
            booking_status = E_XEVENT_STAT_PARTIAL_RECORDED;
        } else {
            XDEBUG_LOW_REPORT_0(0u,"Setting RB_BOOKING_STATUS to RECORDED");
            booking_status = E_XEVENT_STAT_RECORDED;
        }
    }

    /* Finally, write the booking status to the catalog */
    stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_RB_BOOKING_STATUS,
            (XULONG) booking_status, XTRUE);

    XPVR_EXIT_POINT;

    /* Unlock the catalog */
    if (lock_stat == XSTATUS_OK) {
        lock_stat = XCATALOG_Unlock (cat_handle);
    }
    if (stat == XSTATUS_OK) {
        stat = lock_stat;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetEventDuration(_in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE prog_handle,
                                    _out_ XDURATION *pDuration,
                                    _out_ XBOOL *user_still_recording)
{
    XDEBUG_DEFINE_FUNC("RB_GetEventDuration")

    XSTATUS         stat = XSTATUS_OK; /* function status */
    XSTATUS         lock_stat = XSTATUS_OK; /* locking status */

    /* Lock the catalog */
    lock_stat = XCATALOG_Lock(cat_handle);
    stat = lock_stat;

    /* The actual calculation is perfromed by an internal function */
    stat = RbGetEventDurationInternal(cat_handle, prog_handle, pDuration,
                                      user_still_recording, NULL);

    /* Unlock catalog */
    if (lock_stat == XSTATUS_OK) {
        lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == XSTATUS_OK) {
        stat = lock_stat;
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetEventDurationInternal(_in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE prog_handle,
                                    _out_ XDURATION *pDuration,
                                    _out_ XBOOL *user_still_recording,
                                    _out_ XDURATION *entire_rb_duration)
/*!<
  \Description: Get the estimated duration of the given RB event.
        As opposed to PVR_GetFileDuration, which returns the duration
        of the entire file to which the given event belongs (and hence
        will probably be wrong for an RB event, whose file may include
        multiple events), this function returns the estimated duration
        of only the single event.

        Note, however, that this estimation does not take into account
        program priorites, EITs, guard times, etc. When the event is
        finally saved (at RB termination, or during cut-and-save), its
        duration may be different because of this.

        In addition, a flag is returned, specifying whether or not the user
        is still interested in having the rest of the event recorded: a file
        which has been toggled off, for example, will return false, even though
        the program is still being recorded by the RB. Conversely, and event
        which is SFRB, has not been toggled off, and is still within the
        skevt time of the event --- but which is not recording because, say,
        the disk is full --- will return true.

        This function should only be called for RB events. Calling it for
        a non-RB event will cause an assertion! (In non-debug, it will call
        PVR_GetFileDuration(), and user_still_recording will be false.)

  \Parameters:
        cat_handle - catalog handle for the program to obtain duration for.
        prog_handle - program handle for the program to obtain duration for.
        pDuration - the file duration of that program
        user_still_recording - a flag which is true if the user is still
                recording the event, false if not.
        entire_rb_duration - will be set iff non-NULL; the duration of the
                entire rb file, as returned by PVR_GetFileDuration. This is
                only provided for efficiency reasons, since calling
                PVR_GetFileDuration is relatively expensive, and there are
                situations in which the caller of this function may also need
                the result of PVR_GetFileDuration.

  \Note The cat_handle should be locked before entering this function!!!

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
  \see RB_GetEventDuration, PVR_GetFileDuration
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetEventDurationInternal")

    XBOOL           isRB = XFALSE;  /* is the event an RB event? */
    XBOOL           isSFRB = XFALSE; /* is the event marked by the user to be saved? */
    XDURATION       last_save_point = XDURATION_MAX; /* the point where save was toggled off */
    XDURATION       sched_start_offset = XDURATION_MAX; /* offset within the file of the skevt
                                                           start time */
    XDURATION       sched_end_offset = XDURATION_MAX; /* offset within the file of the skevt
                                                         end time */
    /* the following offset represents the earliest available offset within the
     * recording file, which is within the given event's skevt time. This is
     * normally the sched_start_offset, but it may be a later point if the
     * event was cut or split. */
    XDURATION       min_avail_skevt_offset = XDURATION_MAX;
    XDURATION       current_offset = XDURATION_MAX; /* the current offset within the file */
    XDURATION       last_cut_position = XDURATION_MAX; /* the position at which the file was
                                          last cut and saved */

    XSTATUS         stat = XSTATUS_OK; /* function status */

    /* We'll return duration 0, user_still_recording false, if anything goes wrong */
    *pDuration = 0;
    *user_still_recording = XFALSE;

    /* Collect the information we will be needing */

    if (stat == XSTATUS_OK) {
        stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isRB);
    }
    if (stat == XSTATUS_OK) {
        stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle, &isSFRB);
    }
    if (stat == XSTATUS_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                      E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                      (XULONG *) &last_save_point);
    }
    if (stat == XSTATUS_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                      E_XCATALOG_PROP_SCHEDULED_START_OFFSET,
                                      (XULONG *) &sched_start_offset);
    }
    if (stat == XSTATUS_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                      E_XCATALOG_PROP_SCHEDULED_END_OFFSET,
                                      (XULONG *) &sched_end_offset);
    }
    if ((stat == XSTATUS_OK) &&
            ((isSFRB == XTRUE) || (entire_rb_duration != NULL))) {
        stat = PVR_GetFileDuration(cat_handle, prog_handle,
                                   &current_offset);
        if (stat == XSTATUS_OK && (current_offset == 0)) {
            XDEBUG_ERROR_0(0u,"Current offset is 0! Returning duration 0");
            XPVR_GO(0);
        }
        if (entire_rb_duration != NULL) {
            *entire_rb_duration = current_offset;
        }
    }
    XDEBUG_LOW_REPORT_6(0u,"Collected info: isRB=%d, isSFRB=%d, LSP=%d, "
                    "sched_start_offset=%d, sched_end_offset=%d, "
                    "current_offset=%d", isRB, isSFRB,
                    last_save_point, sched_start_offset, sched_end_offset,
                    current_offset);

    /*
     * The following is based on the design in XT-T892, Section 7.2.2.
     * Please keep the code and the document (and especially the diagrams)
     * synchronized! Before updating the code, you should consult the
     * diagrams, and you should update them if you update the code.
     */

    if ((stat == XSTATUS_OK) && (isRB == XFALSE)) {
        XDEBUG_ASSERT_ZERO("This function should only be called for RB events!");
        /* for non-debug: */
        stat = PVR_GetFileDuration(cat_handle, prog_handle, pDuration);
    }
    else if (stat == XSTATUS_OK) {
        /*
         * Determining min_avail_skevt_offset.
         *
         * See Figure 3 in XT-T892
         */

        if (PVR_IS_VALID_DURATION(sched_start_offset) == XFALSE) {
            XDEBUG_LOW_REPORT_0(0u,"invalid sched_start_offset -> "
                            "min_avail_skevt_offset set to invalid");
            min_avail_skevt_offset = XDURATION_MAX;
        }
        else {
            stat = RB_GetLastSplitOrCutPositionByProgHandle(cat_handle,
                    prog_handle, &last_cut_position);
            /*
             * If RB_GetLastSplitOrCutPositionByProgHandle returned
             * RB_ERR_NOT_FOUND, assume l.c.p = 0. (This shouldn't normally
             * happen at all, but it happens, for example, when the RB is just
             * starting on a previous PART_REC: in this case, the event is
             * already marked as RB, but is not yet recording or playing; so
             * GetLastSplitOrCutPosition can't determine whether to use l.c.p or
             * l.s.c.p, and therefore returns an error. Of course, in this case
             * the cut point is not an issue at all --- the file isn't yet being
             * cut --- and therefore the assumption that we can just use the
             * sched_start_offset seems safe.)
             */
            if (stat == RB_ERR_NOT_FOUND) {
                stat = XSTATUS_OK;
                last_cut_position = 0;
            }

            if (stat == XSTATUS_OK && (last_cut_position > sched_start_offset)) {
                XDEBUG_LOW_REPORT_0(0u,"File's head has been cut; using L.(S.)C.P.");
                min_avail_skevt_offset = last_cut_position;
            } else if (stat == XSTATUS_OK) {
                XDEBUG_LOW_REPORT_0(0u,"Using sched_start_offset as "
                                "min_avail_skevt_offset");
                min_avail_skevt_offset = sched_start_offset;
            }
        }

        /*
         * Estimating the duration.
         *
         * See Figure 2 in XT-T892
         */

        /* We already made sure that isRB is true */
        if (stat == XSTATUS_OK) {
            if (isSFRB == XTRUE) {
                if (PVR_IS_VALID_DURATION(sched_end_offset)) {
                    /*
                     * If min_avail_skevt_offset isn't valid, even though
                     * obviously sched_end_offset *is*, something's wrong!
                     */
                    if (!PVR_IS_VALID_DURATION(min_avail_skevt_offset)) {
                        /*XDEBUG_ASSERT_ZERO("sched_end_offset is valid, but "
                                           "sched_start_offset is not!");*/
            XDEBUG_ERROR_0(0u,"sched_end_offset is valid, but sched_start_offset is not!");
                        /* for non-debug mode: */
                        min_avail_skevt_offset = 0;
                    }
                    XDEBUG_LOW_REPORT_1(0u,"SFRB, but past skevt end. Set duration "
                                    "to %d", sched_end_offset - min_avail_skevt_offset);
#if defined (XDEBUG_FLD_COMPILE_LEVEL)
                    /* The following assertion is not true for the split event: after
                     * the split event has been cut out of the recording file, the
                     * catalog entry still remains, but it's pointing to offsets which
                     * do not exist anymore, and thus the sched_end_offset is less than
                     * the min_avail_skevt_offset (which is the cut_point), and the
                     * assertion triggers. So, we will not assert in this case.
                     * I'd rather see a solution which would not leave the catalog entry
                     * with "dangling pointers" --- but that will take a little looking
                     * into. So this is an interim solution. If a more comprehensive
                     * solution is implemented, just get rid of this entire #ifdef, and
                     * only leave the #else part of it.
                     */
                    {
                        XBOOL ASRT_is_split_event;
                        XSTATUS ASRT_stat;
                        /* RB_isProgramSplit actually returns XTRUE for *all* TempPlayed
                           items --- but never mind; this is just for an assert, after all... */
                        ASRT_stat = RB_isProgramSplit(cat_handle, prog_handle, &ASRT_is_split_event);
            /* This assert is changed to warning in order to see how this state
               (when sched_end_offset <= min_avail_skevt_offset) affects the system, e.g.,
                if it creates a phatom recording.
            */
                        if (ASRT_stat == XSTATUS_OK && ASRT_is_split_event == XFALSE)
              if (sched_end_offset <= min_avail_skevt_offset)
                XDEBUG_ERROR_2(0u,"sched_end_offset (%d) <= min_avail_skevt_offset (%d) \n",
                               sched_end_offset,min_avail_skevt_offset);
                            /*XDEBUG_ASSERT(sched_end_offset > min_avail_skevt_offset);*/
                    }
#else
                    /*XDEBUG_ASSERT(sched_end_offset > min_avail_skevt_offset);*/
          /* This assert is changed to warning in order to see how this state
             (when sched_end_offset <= min_avail_skevt_offset) affects the system, e.g.,
             if it creates a phatom recording.
          */
                    if (sched_end_offset <= min_avail_skevt_offset) {
              XDEBUG_ERROR_2(0u,"sched_end_offset (%d) <= min_avail_skevt_offset (%d) \n",
                             sched_end_offset,min_avail_skevt_offset);
              UNUSED_ARG(sched_end_offset)
              }
#endif
                    *pDuration = sched_end_offset - min_avail_skevt_offset;
                }
                else { /* sched_end_offset invalid */
                    if (!PVR_IS_VALID_DURATION(min_avail_skevt_offset)) {
                        XDEBUG_LOW_REPORT_0(0u,"Invalid min_avail_skevt_offset; "
                                        "setting duration to 0");
                        *pDuration = 0;
                        *user_still_recording = XTRUE;
                    }
                    else {
                        /*XDEBUG_ASSERT(current_offset >= min_avail_skevt_offset);*/
            if (current_offset < min_avail_skevt_offset) {
              XDEBUG_ERROR_2(0u,"current_offset (%d) < min_avail_skevt_offset (%d)",current_offset,min_avail_skevt_offset);
                        *pDuration = current_offset - min_avail_skevt_offset;
                        *user_still_recording = XTRUE;
                        XDEBUG_LOW_REPORT_1(0u,"Duration so far is %d", *pDuration);
                        UNUSED_ARG(min_avail_skevt_offset)
                        }
                    }
                }
            }
            else { /* isSFRB == XFALSE */
                if (last_save_point == 0 ||
                    !PVR_IS_VALID_DURATION(last_save_point) ||
                    !PVR_IS_VALID_DURATION(min_avail_skevt_offset) ||
                    min_avail_skevt_offset >= last_save_point) {
                    XDEBUG_LOW_REPORT_0(0u,"Toggled off before skevt start; "
                                    "Setting duration to 0");
                    *pDuration = 0;
                }
                else if (PVR_IS_VALID_DURATION(sched_end_offset) &&
                         (sched_end_offset < last_save_point)) {
                    XDEBUG_LOW_REPORT_1(0u,"Toggled off after skevt end. Set duration to %d",
                                    sched_end_offset - min_avail_skevt_offset);
                    *pDuration = sched_end_offset - min_avail_skevt_offset;
                }
                else {
                    *pDuration = last_save_point - min_avail_skevt_offset;
                    XDEBUG_LOW_REPORT_1(0u,"Toggled off. Setting duration to %d",
                                    *pDuration);
                }
            }
        }
    }

    XPVR_EXIT_POINT;

    /* XXX If duration is < 0, return 0 */
    if (*pDuration < 0) {
        *pDuration = 0;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetEventApproxFileSize(_in_ XCATHANDLE       cat_handle,
                                          _in_ XPROGHANDLE      prog_handle,
                                          _out_ XULONG          *size)
{
    XDEBUG_DEFINE_FUNC("RB_GetEventApproxFileSize")

    XBOOL           isRB = XFALSE;  /* is the event an RB event? */
    XTIME           current_time = XTIME_NULL;
    XTIME           skevt_start_time = XTIME_NULL; /* scheduled start time of this event */
    XTIME           skevt_end_time = XTIME_NULL; /* the scheduled end time of this event */
    XDURATION       skevt_duration = XDURATION_MAX; /* the scheduled duration of this event */
    XDURATION       duration = XDURATION_MAX; /* this event's estimated duration */
    XBOOL           user_still_recording = XFALSE; /* is the user interested in recording
                                             the rest of the event? */
    XDURATION       entire_rb_duration = XDURATION_MAX; /* duration of the entire RB file */
    XULONG          entire_rb_filesize = 0; /* filesize of the entire RB file */
    XBOOL           is_long_enough = XFALSE; /* is duration long enough to not fail? */
    XDURATION       last_cut_position = XDURATION_MAX; /* last cut (or
                                    split_cut) position of entire RB file */
    XULONG          max_bitrate = 0; /* used for duration->filesize conversion */
    XULONG          avg_bitrate = 0; /* used for duration->filesize conversion */

    XUCHAR          cur_time_str [20] = ""; /* for debug prints */
    XUCHAR          start_time_str [20] = ""; /* for debug prints */
    XUCHAR          end_time_str [20] = ""; /* for debug prints */

    XSTATUS         stat = XSTATUS_OK;
    XSTATUS         lock_stat = XSTATUS_OK;

    /* We'll return 0 if anything goes wrong on the way... */
    *size = 0;

    /* Lock the catalog */
    lock_stat = XCATALOG_Lock(cat_handle);
    stat = lock_stat;

    /* Collect the information we will be needing */

    if (stat == XSTATUS_OK) {
        stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isRB);
    }
    if (stat == XSTATUS_OK) {
        stat = TDATE_GetCurrent(&current_time);
    }
    if (stat == XSTATUS_OK) {
        skevt_start_time.milli = 0; //XXX not really necessary, now that initialized
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                                      E_XCATALOG_PROP_START_TIME,
                                      (XULONG *) &(skevt_start_time.time));
    }
    if (stat == XSTATUS_OK && isRB) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
                                       E_XCATALOG_PROP_DURATION,
                                       (XULONG *) &skevt_duration);
        if (stat == XSTATUS_OK && !PVR_IS_VALID_DURATION(skevt_duration)) {
            /* XXX We really want to assert here: this function should not be
             * called for an event whose duration has not yet been set.
             * However, this function is called (via XCATALOG_GetProgramSize)
             * during a debug print from RB_Start, before all of the event's
             * information has been input. So for now, we just report an error.
             */
            XDEBUG_ERROR_0(0u,"skevt_duration is invalid! Filesize will be 0.");
            /* for non-debug: */
            XPVR_GO(0);
        }
    }
    if (stat == XSTATUS_OK && isRB) {
        skevt_end_time = TDATE_Add(skevt_start_time, skevt_duration);
    }

    /*
     * In order to understand the flow in this function, please refer to
     * XT-T892, Figure 4. Any changes made to the code should be reflected
     * there, and vice-versa!
     */

    if (stat == XSTATUS_OK && isRB == XFALSE) {
        XDEBUG_ASSERT_ZERO("This function should only be called for RB events");
        /* for non-debug: */
        stat = XCATALOG_GetProgramSize(cat_handle, prog_handle, size);
    }
    else if (stat == XSTATUS_OK) {

        /* Get the event's estimated duration */
        stat = RbGetEventDurationInternal(cat_handle, prog_handle,
                &duration, &user_still_recording, &entire_rb_duration);

        XDEBUG_LOW_REPORT_3(0u,"Got duration: %ld, user_still_recording: %d, stat: %d",
                        duration, user_still_recording, stat);
        /*
         * If the event is still recording (and not yet past the skevt
         * end time), and the user is also interested in the rest of the
         * recording (and hasn't toggled off, for example), then add the
         * remaining recording time (but only starting at
         * the skevt_start_time!).
         */
        TYPE2STR_Xtime(current_time, cur_time_str);
        TYPE2STR_Xtime(skevt_start_time, start_time_str);
        TYPE2STR_Xtime(skevt_end_time, end_time_str);
        XDEBUG_LOW_REPORT_3(0u,"Add estimate? cur: [%s] start: [%s] end: [%s]",
                        cur_time_str, start_time_str, end_time_str);
        if ((stat == XSTATUS_OK) && user_still_recording &&
            (TDATE_Compare(current_time, skevt_end_time) < 0) &&
             EVENT_InRecordingState(cat_handle, prog_handle)) {
            if (TDATE_Compare(current_time, skevt_start_time) < 0) {
                duration += TDATE_Diff(skevt_end_time, skevt_start_time);
            } else {
                duration += TDATE_Diff(skevt_end_time, current_time);
            }
        }
        XDEBUG_LOW_REPORT_1(0u,"Duration with estimate: %ld", duration);

        /* Return the size if the event is long enough to not fail */
        if (stat == XSTATUS_OK) {
            stat = PVR_IsFileExist(cat_handle, prog_handle,
                                   duration, &is_long_enough);
        }

        if (stat == XSTATUS_OK && is_long_enough) {
            /*
             * Convert duration to filesize. If possible, do this based on the
             * actual conversion rate observed so far on the entire RB file.
             * Otherwise, use a more generalized algorithm (from the catalog)
             * for the conversion.
             */

            /* We already got the current offset within the RB file from
             * RB_GetEventDuration, it's stored in entire_rb_duration. */

            /* we need to subtract the cutpoint in order to get the actual
             * duration of what's written to disk */
            if (stat == XSTATUS_OK) {
                stat = RB_GetLastSplitOrCutPositionByProgHandle(
                        cat_handle, prog_handle, &last_cut_position);
            }

            if (stat == XSTATUS_OK) {
                stat = CATALOG_GetProgramSizeInKB(cat_handle, prog_handle,
                                                  &entire_rb_filesize);
            }

            /* If we are unable to calculate a conversion rate from the RB
             * file, we'll use a generalized conversion */
            if ((stat == XSTATUS_OK) &&
                     (entire_rb_duration - last_cut_position) <= 0) {
                XDEBUG_ASSERT_ZERO("last_cut_position >= entire_rb_duration!");
                /* for non-debug, we'll use the genralized conversion.
                 * set last_cut_position to XDURATION_MAX, so that we enter
                 * the next block */
                last_cut_position = XDURATION_MAX;
            }
            if (stat == XSTATUS_OK && ((last_cut_position == XDURATION_MAX) ||
                (entire_rb_duration == 0) || (entire_rb_filesize == 0))) {
                XDEBUG_LOW_REPORT_3(0u,"last_cut_position = %ld, "
                                "entire_rb_duration = %ld, "
                                "entire_rb_filesize = %ld; using generalized "
                                "conversion",
                                last_cut_position, entire_rb_duration,
                                entire_rb_filesize);
                stat = CATALOG_ComputeBitrates(cat_handle, prog_handle,
                                               &max_bitrate, &avg_bitrate);
                if (stat == XSTATUS_OK) {
                    stat = XUTIL_DISK_ComputeApproxSizeByBitrate(
                        (duration / MILI_PER_SEC), max_bitrate,
                        avg_bitrate, size);
                }
            }
            else if (stat == XSTATUS_OK) {
                XDEBUG_LOW_REPORT_3(0u,"entire_rb_filesize: %ld, entire_rb_duration: "
                                "%ld, event_duration: %ld", entire_rb_filesize,
                                entire_rb_duration, duration);
                *size = (XULONG)( (double)duration *
                    (double)entire_rb_filesize /
                     ((double)entire_rb_duration - (double)last_cut_position));
            }
            XDEBUG_LOW_REPORT_1(0u,"estimated file size: %ld", *size);
        }
    }

    XPVR_EXIT_POINT;

    /* Unlock the catalog */
    if (lock_stat == XSTATUS_OK) {
        lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == XSTATUS_OK) {
        stat = lock_stat;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetAverageBitrate(   _in_ RB_HANDLE          rbHandle,
                                        _in_ XPROGRAM_ID        prog_id,
                                        _out_ XULONG    *       pAverageBitrate)
{
    XDEBUG_DEFINE_FUNC("RB_GetAverageBitrate")

    XSTATUS         stat=X_OK;
    XSTATUS         lock_stat=X_ERROR;
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         handle_stat = X_ERROR;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          rec_file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          play_file_name[XFILE_NAME_MAX_LEN]="";
  XUCHAR                full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR        drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XCONNECTION     recRbXconn=XCONNECTION_INVALID;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    XDURATION       rec_file_duration=XDURATION_NULL;
    XDURATION       play_file_duration=XDURATION_NULL;
    XDURATION       last_cut_position=XDURATION_NULL;
    XDURATION       last_split_cut_position=XDURATION_NULL;
    XULONG          AvrBitrate=0;
    XULONG          rec_file_size=1;
    XULONG          play_file_size=1;
    XBOOL           is_file_exist=XFALSE;

    *pAverageBitrate=0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }
    if (stat==X_OK){
        stat = RB_GetRBCatalog(rbHandle, &cat_handle);
    }
    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    if (rbHandle!=RB_HANDLE_ILLEGAL){
        stat=RB_GetRecordXcon(rbHandle,&recRbXconn);

    if (stat == X_OK)
      stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

        if (recRbXconn!=XCONNECTION_INVALID){
            stat=RbRecordFindByXcon(rbHandle,recRbXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}
        }
        if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL){
            stat=Record_GetFileName(recHandle,rec_file_name);
        }

        if ((stat == X_OK) && (strncmp((char *)"",(char *)rec_file_name,XFILE_NAME_MAX_LEN)!=0) ){
            stat=RbGetLastCutPosition(rbHandle,&last_cut_position);
            if (stat==X_OK)
        stat = RB_ADDRbDriveLetterToFileName(drive_letter, rec_file_name, full_file_name);
            if (stat==X_OK)
                stat=PANEL_GetFileDuration(full_file_name, &rec_file_duration);
            if (stat==X_OK)
                stat = PANEL_GetFileSize (full_file_name, &rec_file_size);

            if (stat==X_OK)
                rec_file_duration-=last_cut_position;
        }
        if (stat==X_OK)
            stat=RbGetPlayFileName(rbHandle,play_file_name);

        if ((stat == X_OK) && (strncmp((char *)"",(char *)play_file_name,XFILE_NAME_MAX_LEN)!=0) &&
            (strncmp((char *)rec_file_name,(char *)play_file_name,XFILE_NAME_MAX_LEN)!=0)){
            stat=RbGetLastSplitCutPosition(rbHandle,&last_split_cut_position);  //??? should take last cut position from MD, in cases of stop recording not in split
            if (stat==X_OK)
        stat = RB_ADDRbDriveLetterToFileName(drive_letter, play_file_name, full_file_name);
            if (stat==X_OK)
                stat=PANEL_GetFileDuration(full_file_name, &play_file_duration);
            if (stat==X_OK)
                stat = PANEL_GetFileSize (full_file_name, &play_file_size);

            if (stat==X_OK)
                play_file_duration-=last_split_cut_position;
        }

        if (stat==X_OK && (rec_file_duration > 0 || play_file_duration > 0))
            AvrBitrate = ( (rec_file_size + play_file_size) / (((rec_file_duration + play_file_duration)/MILI_PER_SEC)+1)); /*Byte Per Sec - round up for zero case*/

            AvrBitrate = AvrBitrate* BYTE_PER_KILO_BYTE * BIT_PER_BYTE; /*BIT Per Sec*/
    }
    if ( (stat == X_OK) && (prog_id != XPROGRAM_ID_ILLEGAL) ){
        AvrBitrate = 0;

        if (stat==X_OK)
            handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
        if ((handle_stat!=X_OK)&&(stat==X_OK))
            stat=handle_stat;

        if (stat==X_OK)
            stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &is_file_exist);
        if (stat==X_OK && is_file_exist==XTRUE){
            stat=CATALOG_GetProgramFileName(cat_handle,prog_handle,file_name);
        if (stat==XCATALOG_ERR_FILE_DOESNT_EXIST) { /* Should check if to ignore error or just assert */
            XDEBUG_LOW_REPORT_2(0u,"!!!!! ERROR there is no File Name event prog_handle=%d, stat=%d \n",prog_handle,stat);
            /*ASSERT_STAT*/
            stat = X_OK;    /* Ignore Error */
        }

            if ((stat == X_OK) && (strncmp((char *)file_name,(char *)"",XFILE_NAME_MAX_LEN)!=0) ){
                if ((stat == X_OK) && (strncmp((char *)file_name,(char *)rec_file_name,XFILE_NAME_MAX_LEN)==0) ){
                    AvrBitrate=(rec_file_size / ((rec_file_duration/MILI_PER_SEC)+1));  /*Byte Per Sec - round up for zero case*/
                }
                else if ((stat == X_OK) && (strncmp((char *)file_name,(char *)play_file_name,XFILE_NAME_MAX_LEN)==0) ){
                    AvrBitrate=(play_file_size / ((play_file_duration/MILI_PER_SEC)+1));    /*Byte Per Sec - round up for zero case*/
                }
            }
            AvrBitrate = AvrBitrate* BYTE_PER_KILO_BYTE * BIT_PER_BYTE; /*BIT Per Sec*/
        }
        else if (stat==X_OK){
            stat = XSETUP_GetDefaultAverageBitrate(&AvrBitrate);
        }

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }
        if (stat==X_OK){
            stat=handle_stat;
        }
    }

    if (stat==X_OK && (play_file_duration < RB_MIN_FILE_DURATION && rec_file_duration < RB_MIN_FILE_DURATION)){
        stat = XSETUP_GetDefaultAverageBitrate(&AvrBitrate);
    }

    if (stat==X_OK)
        *pAverageBitrate = AvrBitrate;

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    XDEBUG_LOW_REPORT_2(0u,"prog_handle %d, pAverageBitrate %d",prog_handle, *pAverageBitrate);

    ASSERT_STAT

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsSaveItem(  _in_ XCATHANDLE         hCatalog,
                                _in_ XPROGHANDLE        hProgram,
                                _out_ XBOOL             *pbRecordRequested)
{
    XDEBUG_DEFINE_FUNC("RB_IsSaveItem")

    XSTATUS     stat = X_OK;
    XSTATUS     rb_lock_stat = X_ERROR;
    XSTATUS     cat_lock_stat=X_ERROR;          /*catalog lock*/
    XDURATION   FileDuration = 0;

    XBOOL       save_from_rb;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /* lock catalog */
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (hCatalog);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat = XCATALOG_GetPropBool(
                            hCatalog,
                            hProgram,
                            E_XCATALOG_PROP_SAVE_FROM_RB,
                            &save_from_rb);

    if (stat==X_OK)
        *pbRecordRequested =  save_from_rb;

    if (*pbRecordRequested == XFALSE)
    {
        stat = XCATALOG_GetPropNumber(
                        hCatalog,
                        hProgram,
                        E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                        (XULONG *)&FileDuration);

        if (stat==X_OK && FileDuration > 0)
            *pbRecordRequested = XTRUE;
    }

    /* unlock catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (hCatalog);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
} // RB_IsSaveItem

/*===========================================================================*/
PUBFUNC XBOOL RB_IsStopping(_in_ RB_HANDLE      rbHandle,
                            _out_ XCONNID       *xconnId)
{
    XDEBUG_DEFINE_FUNC("RB_IsStopping")

    XSTATUS         stat=X_OK;              /*function status*/
    XBOOL           isInStopPrecess=XFALSE; /*function status*/
    XULONG          num = 0;
    XUSHORT         i = 0;
    RB_HANDLE       rb_handles[RB_MAX_HANDLE];

    stat=PSC_GetFatalError ();

    *xconnId=E_XCONNID_UNDEF;

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat=RbGetStopRB_xconnId(rbHandle,xconnId);

        if (*xconnId==E_XCONNID_UNDEF)
            isInStopPrecess=XFALSE;
        else
            isInStopPrecess=XTRUE;
    }
    else if (stat==X_OK && rbHandle==RB_HANDLE_ILLEGAL){
        stat = RB_GetHandles(RB_MAX_HANDLE, rb_handles, &num);

        if (stat == X_OK) {
            for (i=0 ; isInStopPrecess==XFALSE && i<num && i<RB_MAX_HANDLE ; i++) {
                if (stat == X_OK) {
                    stat=RbGetStopRB_xconnId(rb_handles[i],xconnId);

                    if (*xconnId==E_XCONNID_UNDEF)
                        isInStopPrecess=XFALSE;
                    else
                        isInStopPrecess=XTRUE;
               }
            }
        }
    }

    return isInStopPrecess;
}

/*===========================================================================*/
PUBFUNC XBOOL RB_IsStopped(_in_ RB_HANDLE      rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_IsStopped")

    XSTATUS         stat=X_OK;              /*function status*/
    XBOOL           is_rb_stopped = XFALSE; /*function status*/

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
    {
        if((ReviewBuffer[UPPER_16(rbHandle)].stopRecordRbXconnId != E_XCONNID_UNDEF) && (ReviewBuffer[UPPER_16(rbHandle)].isInSplit == XFALSE))
        {
            is_rb_stopped = XTRUE;
        }
    }

    return is_rb_stopped;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStopInitiated(_in_ RB_HANDLE          rbHandle,
                                    _in_ XBOOL              bVal){
    XDEBUG_DEFINE_FUNC("RbSetIsStopInitiated")
    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }
    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].is_rb_stop_initiated=bVal;
    XDEBUG_LOW_REPORT_2(0u,"RbSetIsStopInitiated for RBhandle[%d] is[%d]\n",rbHandle, bVal);
    return RB_STAT(stat);
}
PRVFUNC XSTATUS RbSetIsStopping(_in_ RB_HANDLE      rbHandle,
                                _in_out_ XBOOL          IsInStopRB_Process,
                                _out_ XCONNECTION   xconn)
{
/*!<
  \Description: Set if any RB is in its asynchronous stop process
  \Parameters:
      \- IsInStopRB_Process : is in stop process
      \- Xconn : xconnection which review buffer is stopping on
  \Returns: XTRUE if in stop review buffer stopping process
        other XFALSE
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetIsStopping")

    XSTATUS         stat=X_OK;/*function status*/
    int             i=0;
    XCONNID         xconnId=E_XCONNID_UNDEF;
    XULONG          num = 0;
    RB_HANDLE       rb_handles[RB_MAX_HANDLE];
    /*if fatal error occur, don't get into any public function*/

    stat=PSC_GetFatalError ();

    if( RB_HANDLE_ILLEGAL != rbHandle )
    {
        if (stat==X_OK && IsInStopRB_Process==XTRUE)
        {
            if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
            {
                stat=PANEL_GetConIdByXcon(xconn,&xconnId);
                if (stat==X_OK && xconnId!=E_XCONNID_UNDEF)
                {
                    stat=RbSetStopRB_xconnId(rbHandle,xconnId);
                }
                else
                {
                    stat=RbSetStopRB_xconnId(rbHandle,XCONNECTION_2_XCONNID_CAST(xconn)); /* legal in this line!!! */
                }
            }
        }
        else if (stat==X_OK)
        {
            stat=RbSetStopRB_xconnId(rbHandle,E_XCONNID_UNDEF);
        }
    }
    /* Bug NDSqc00061643 correction */
    else
    {
        stat = RB_GetHandles(RB_MAX_HANDLE, rb_handles, &num);
        if (stat == X_OK)
        {
            for (i=0 ; i<(int)(num) && i<RB_MAX_HANDLE ; i++)
            {
                stat = RbSetIsStopping( rb_handles[ i ],
                                        IsInStopRB_Process,
                                        XCONNECTION_INVALID );
            }
        }
    }
    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_WaitStop(_in_ RB_HANDLE      rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_WaitStop")

    XSTATUS     stat=X_OK;
    XULONG      ticks_per_sec;
    XBOOL       shw = XTRUE;
    XBOOL       IsInStopRB_Process = XFALSE;
    int         pvr_index = 0;
    XCONNID     rbStopRecXconnId=E_XCONNID_UNDEF;

    if (stat==X_OK)
        IsInStopRB_Process=RB_IsStopping(rbHandle, &rbStopRecXconnId);

    ticks_per_sec=X_NDS_OS_Time_Tick_Per_Sec();
    while(IsInStopRB_Process==XTRUE && stat==X_OK){
        if (shw){
            XDEBUG_LOW_REPORT_1(0u,"wait IsInStopRB_Process=False, -%d-\n",pvr_index);

            shw=XFALSE;
        }
        else{
            shw=XTRUE;
        }

        X_NDS_OS_Time_Delay(ticks_per_sec/10);
        IsInStopRB_Process=RB_IsStopping(rbHandle, &rbStopRecXconnId);

        if (pvr_index > 100){
            stat=RbSetIsStopping(rbHandle,XFALSE,XCONNECTION_INVALID);
            XDEBUG_ERROR_1(0u,"!!!!! ERROR wait for 10 sec - break -%d-\n",pvr_index);
            ASSERT_ERROR;
            break;
        }
        else{
            pvr_index++;
        }
    }

    XDEBUG_LOW_REPORT_1(0u,"stat = %d \n", stat);

    return RB_STAT(stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS RbWaitPlayStop(_in_ RB_HANDLE          rbHandle){
/*!<
  \Description: wait for all RBs to finish their asynchronous stop process
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

    XDEBUG_DEFINE_FUNC("RbWaitPlayStop")

    XSTATUS             stat=X_OK;
    XULONG              ticks_per_sec=0;
    int                 pvr_index = 0;


    ticks_per_sec=X_NDS_OS_Time_Tick_Per_Sec();

    while(RbGetIsStoppingPlay(rbHandle)==XTRUE && stat==X_OK){

        XDEBUG_LOW_REPORT_1(0u,"wait Play stop stat=%d \n",stat);


        if (stat==X_OK){
            X_NDS_OS_Time_Delay(ticks_per_sec/10);
            if (pvr_index > 200){
                ASSERT_ERROR;
                break;
            }
            else{
                pvr_index++;
            }
        }
    }

    XDEBUG_LOW_REPORT_1(0u,"stat = %d \n", stat);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbFindByProgId( _in_ XPROGRAM_ID        prog_id,
                                _out_ RB_HANDLE          *rbHandle)
/*!<
  \Description: Send message via XTV_SendMessage
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbFindByProgId")

    XSTATUS         stat=X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XSTATUS         handle_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    XLOCATOR        xloc_temp;
    XLOCATOR_EVENT  src;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    *rbHandle=RB_HANDLE_ILLEGAL;

    if (stat == X_OK)
        stat = RB_GetRBCatalog(RB_HANDLE_ILLEGAL,&cat_handle);

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK && prog_id!=XPROGRAM_ID_ILLEGAL) {
        handle_stat=XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        stat=handle_stat;

        if (stat==X_OK)
            stat=CATALOG_GetEventRef (cat_handle ,prog_handle , &src );

        if (stat == X_OK) {
            TYPE2STR_EAPI_XLOCATOR_EVENT(&src, src_str);
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeFromLocatorEvent. event_loc:%s", src_str);

            XMW_LOCATOR_MakeFromLocatorEvent (&src, &xloc_temp);

            TYPE2STR_EAPI_XLOCATOR(&xloc_temp, dest_str);
            XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeFromLocatorEvent. xlocator:%s", dest_str);

            stat = RB_FindBySrc (&xloc_temp, rbHandle);
        }

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }
    }
    else {
        stat=X_ERROR;
    }

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindBySrc(   _in_ XLOCATOR           *pSrc,
                                _out_ RB_HANDLE         *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindBySrc")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    unsigned int    i=0;
    RB_HANDLE       tmpRbHandle = RB_HANDLE_ILLEGAL;
    XLOCATOR_EVENT  src;
    XBOOL           isSameService=XFALSE;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    for (i=0 ; i < RB_MAX_HANDLE && *rbHandle==RB_HANDLE_ILLEGAL ; i++){
        stat = RbGetHandleByIndex(i, &tmpRbHandle);
        if (stat == X_OK)
        {
            RbConvertIndexToHandle((XULONG)i, 0, &tmpRbHandle);
            stat=RB_GetSource(tmpRbHandle,&src);
        }
        if (stat==X_OK) {
            TYPE2STR_EAPI_XLOCATOR_EVENT(&src, src_str);
            TYPE2STR_EAPI_XLOCATOR_EVENT((XLOCATOR_EVENT*)pSrc, dest_str);
            XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSameService. first:%s, second:%s", src_str, dest_str);

            stat=XMW_LOCATOR_IsSameService(&src,(XLOCATOR_EVENT*)pSrc,&isSameService);

            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSameService. status:%d, is_same:%s", stat, XBOOL_TO_STRING(isSameService));
        }
        if (stat==X_OK && isSameService){
            *rbHandle = tmpRbHandle;
        }
    }
    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RB_FindByProgram(   _in_ XPROGRAM_ID        progId,
                                    _out_ RB_HANDLE         *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RbFindByProgram")

    XSTATUS         stat=X_OK;
    unsigned int    i=0;
    XSTATUS         rb_lock_stat = X_ERROR;

    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    for (i=0 ; i < RB_MAX_HANDLE && *rbHandle==RB_HANDLE_ILLEGAL ; i++){
        if (ReviewBuffer[i].catalogProgId==progId){
            //stat = RbGetHandleByIndex(i, rbHandle);
            RbConvertIndexToHandle(i, 0,rbHandle);
        }
    }
    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByXconn( _in_ XCONNECTION        xconn,              /*ENABLE_RB_SHARING*/
                                _out_ RB_HANDLE         *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindByXconn")

    XSTATUS         stat=X_OK;
    unsigned int    i,j;

    *rbHandle=RB_HANDLE_ILLEGAL;

    if(stat==X_OK)
    {
        for (i=0;((i<RB_MAX_HANDLE)&&(*rbHandle==RB_HANDLE_ILLEGAL));i++)
        {
            if(ReviewBuffer[i].recordXconn == xconn )
            {
                RbConvertIndexToHandle(i, 0, rbHandle);
                break;
            }
            for ( j=0; ((j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS)&&(*rbHandle==RB_HANDLE_ILLEGAL));j++)
            {
                if(ReviewBuffer[i].rb_playback_instance[j].viewingXconn == xconn )
                {
                    RbConvertIndexToHandle(i, j, rbHandle);
                    break;
                }

            }
        }
    }

    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByDestination(   _in_ XLOCATOR           *pDestLocator,
                                        _out_ RB_HANDLE         *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindByDestination")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XBOOL           is_same_locator = XFALSE;
    unsigned int    j=0;
    unsigned int    i=0;

    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }
    for (i=0 ; ((i < RB_MAX_HANDLE)&&(*rbHandle==RB_HANDLE_ILLEGAL)) ; i++)
    {
        for (j=0; ((j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS)&&(*rbHandle==RB_HANDLE_ILLEGAL)); j++)
        {
            stat = XMW_LOCATOR_IsSame (&(ReviewBuffer[i].rb_playback_instance[j].destination), pDestLocator,&is_same_locator);

            if((stat==X_OK)
                &&(is_same_locator==XTRUE))
            {
                RbConvertIndexToHandle(i,j,rbHandle);
            }

        }
    }

    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}
/*===========================================================================*/

PUBFUNC XSTATUS RB_FindByDestinationEx(_in_ XLOCATOR *pDestLocator,
                                                _in_ XPVR_RB_CLIENT_PROFILE clientProfile,
                                                _out_ RB_HANDLE *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindByDestinationEx")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XBOOL           is_same_locator = XFALSE;
    unsigned int    j=0;
    unsigned int    i=0;

    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }
    for (i=0 ; ((i < RB_MAX_HANDLE)&&(*rbHandle==RB_HANDLE_ILLEGAL)) ; i++)
    {
        for (j=0; ((j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS)&&(*rbHandle==RB_HANDLE_ILLEGAL)); j++)
        {
            stat = XMW_LOCATOR_IsSame (&(ReviewBuffer[i].rb_playback_instance[j].destination), pDestLocator,&is_same_locator);

            if((stat==X_OK)
                &&(is_same_locator==XTRUE))
            {
                XDEBUG_LOW_REPORT_5 (0u, "RB_Start: i:%d j:%d is_same_locator:%d ClientProfile:%d pvr_rb_handle:%x",
                        i, j, is_same_locator,ReviewBuffer[i].rb_playback_instance[j].ClientProfile,
                        ReviewBuffer[i].rb_playback_instance[j].pvr_rb_handle);

                XDEBUG_LOW_REPORT_6 (0u, "RB_Start: dest_loc: Type:%x tag:%x context_id:%x -----pDestLocator--Type:%x tag:%x context_id:%x",
                    ReviewBuffer[i].rb_playback_instance[j].destination.type,
                    ReviewBuffer[i].rb_playback_instance[j].destination.type.context.tag,
                    ReviewBuffer[i].rb_playback_instance[j].destination.type.context.context_id,
                    pDestLocator->type,
                    pDestLocator->type.context.tag,
                    pDestLocator->type.context.context_id);

                /* when RB exists for the same locator and for the same client provide the existing instance */
                if(clientProfile == ReviewBuffer[i].rb_playback_instance[j].ClientProfile)
                {
                    RbConvertIndexToHandle(i,j,rbHandle);
                }
            }

        }
    }

    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByRecordXcon(    _in_ XCONNECTION        xconn,
                                        _out_ RB_HANDLE         *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindByRecordXcon")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    unsigned int    i=0;

    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat == X_OK && xconn != XCONNECTION_INVALID){
        for (i=0 ; i < RB_MAX_HANDLE && *rbHandle==RB_HANDLE_ILLEGAL ; i++){
            if (ReviewBuffer[i].recordXconn==xconn){
                //stat = RbGetHandleByIndex(i, rbHandle);
                RbConvertIndexToHandle(i, 0,rbHandle);
            }
        }
    }

    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByPlayXcon(  _in_ XCONNECTION        xconn,
                                    _out_ RB_HANDLE         *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindByPlayXcon")
    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;

    unsigned int    i=0;

    unsigned int    j=0;
    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if(stat==X_OK)
    {
        for ( i=0 ; ((i < RB_MAX_HANDLE)&&(*rbHandle==RB_HANDLE_ILLEGAL)); i++)
        {
            for ( j=0; ((j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS)&&(*rbHandle==RB_HANDLE_ILLEGAL)); j++)
            {
                if(ReviewBuffer[i].rb_playback_instance[j].viewingXconn==xconn)
                {
                    RbConvertIndexToHandle( i, j, rbHandle);
                }
            }
        }
    }


    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }
    return RB_STAT(stat);
}

/*============================================================================*/

PUBFUNC XSTATUS RB_FindByFileName(_in_  XUCHAR      *filename,
                                  _out_ RB_HANDLE   *rbHandle,
                                  _out_ XBOOL       *isRecording)
{
    XDEBUG_DEFINE_FUNC("RB_FindByFileName")

    XUCHAR      rb_filename[XFILE_NAME_MAX_LEN] = ""; /* the filename the RB is using */
    int         i = 0;  /* loop variable (for looping over RB_HANDLEs) */
    XSTATUS     stat = XSTATUS_OK;
    XSTATUS     lock_stat = XSTATUS_OK;

    /* Set initial return values */
    *isRecording = XFALSE;
    *rbHandle    = RB_HANDLE_ILLEGAL;

    /* Lock the RB */
    lock_stat = RbLock();
    stat = lock_stat;

    if (stat == XSTATUS_OK) {
        /* For each RB in the system, check the following: */
        for (i = 0; i < RB_MAX_HANDLE; i++) {

            /* If it's recording to the given file --- we're done! */
            stat = RbFindRecFileName(i, rb_filename);
            XDEBUG_LOW_REPORT_2(0u,"Recording filename = %s, rb_handle = %d", rb_filename, i);
            if (stat == RB_ERR_PARAM_ERROR) {
                XDEBUG_ERROR_1(0u,"rbHandle = %d", i);
                XDEBUG_ASSERT_ZERO("rbHandle unrecognized, despite "
                                   "rbHandle < RB_MAX_HANDLE!");
                /* non-debug: just skip this handle */
                stat = XSTATUS_OK;
                continue;
            }
            /* If status is OK and the filename isn't empty... */
            if ((stat == XSTATUS_OK) && (rb_filename[0] != '\0') &&
            /* ... and the given filename matches the RB's recording filename */
                      (strncmp((const char *)filename,
                               (const char *)rb_filename,
                               XFILE_NAME_MAX_LEN) == 0) ) {
                *isRecording = XTRUE;
                *rbHandle    = i;
                break;
            }

            /* The current RB is not recording to the given file. Maybe
             * it's playing from it? If so, keep track of the fact... */
            stat = RbGetPlayFileName(i, rb_filename);
            XDEBUG_LOW_REPORT_2(0u,"Playing filename = %s, rb_handle = %d", rb_filename, i);
            if (stat == RB_ERR_PARAM_ERROR) {
                XDEBUG_ERROR_1(0u,"rbHandle = %d", i);
                XDEBUG_ASSERT_ZERO("Something is really wrong! "
                                   "handle was okay a minute ago!");
                /* non-debug: just continue to the next handle */
                stat = XSTATUS_OK;
                continue;
            }
            else if (stat != XSTATUS_OK) {
                XDEBUG_ASSERT_ZERO("A new return status has been added to "
                                   "RbGetExtFileName --- deal with it! ");
                /* for non-debug: just skip to the next handle */
                stat = XSTATUS_OK;
                continue;
            }
            /* If status is OK and the filename isn't empty... */
            else if ((stat == XSTATUS_OK) && (rb_filename[0] != '\0') &&
            /* ... and the given filename matches the RB's playing filename */
                     (strncmp((const char *)filename,
                              (const char *)rb_filename,
                              XFILE_NAME_MAX_LEN) == 0) ) {
                *rbHandle    = i;
                /* no break! we want to keep looking, maybe we'll still find
                 * an RB which is recording to this file */
            }
        }
    }

    XDEBUG_LOW_REPORT_2(0u,"exiting RB_FindByFileName, isRecording = %d, rbHandle = %d", *isRecording, *rbHandle);

    /* Unlock the RB */
    if (lock_stat == XSTATUS_OK) {
        lock_stat = RbUnlock();
    }
    if (stat == XSTATUS_OK) {
        stat = lock_stat;
    }

    /* If we didn't find a matching handle, return RB_ERR_NOT_FOUND */
    if ((stat == XSTATUS_OK) && (*rbHandle == RB_HANDLE_ILLEGAL)) {
        stat = RB_ERR_NOT_FOUND;
    }
    return stat;
}
/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetLastCalculatedCutPosition(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XDURATION         *last_cut_position){


    XDEBUG_DEFINE_FUNC("RbGetLastCalculatedCutPosition")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *last_cut_position=ReviewBuffer[UPPER_16(rbHandle)].lastCutPosition;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetLasCalculatedtCutPosition( _in_ RB_HANDLE          rbHandle,
                                        _in_ XDURATION          last_cut_position){


    XDEBUG_DEFINE_FUNC("RbSetLasCalculatedtCutPosition")

    XSTATUS         stat=X_OK;

    XDEBUG_LOW_REPORT_2(0u,"rbHandle:%d,last_cut_position:%d",rbHandle,last_cut_position);
    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].lastCutPosition=last_cut_position;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_LAST_CUT_POSITION);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetLastCutPosition(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XDURATION         *last_cut_position){


    XDEBUG_DEFINE_FUNC("RbGetLastCutPosition")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *last_cut_position=ReviewBuffer[UPPER_16(rbHandle)].lastCutPosition;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetLastCutPosition(   _in_ RB_HANDLE          rbHandle,
                                        _in_ XDURATION          last_cut_position){


    XDEBUG_DEFINE_FUNC("RbSetLastCutPosition")

    XSTATUS         stat=X_OK;

    XDEBUG_LOW_REPORT_2(0u,"rbHandle:%d,last_cut_position:%d",rbHandle,last_cut_position);
    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].lastCutPosition=last_cut_position;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_LAST_CUT_POSITION);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetLastSplitCutPosition( _in_ RB_HANDLE          rbHandle,
                                            _out_ XDURATION         *last_split_cut_position){


    XDEBUG_DEFINE_FUNC("RbGetLastSplitCutPosition")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *last_split_cut_position=ReviewBuffer[UPPER_16(rbHandle)].lastSplitCutPosition;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetLastSplitCutPosition(  _in_ RB_HANDLE          rbHandle,
                                            _in_ XDURATION          last_split_cut_position){


    XDEBUG_DEFINE_FUNC("RbSetLastSplitCutPosition")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].lastSplitCutPosition=last_split_cut_position;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_LAST_SPLIT_CUT_POSITION);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetLastSplitOrCutPositionByProgHandle (
                                            _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _out_ XDURATION *last_cut_position)
{
    XDEBUG_DEFINE_FUNC("RB_GetLastSplitOrCutPositionByProgHandle")

    XUCHAR          prog_filename[XFILE_NAME_MAX_LEN] = ""; /* event's file */
    RB_HANDLE       rbHandle = RB_HANDLE_ILLEGAL; /* an RB handle */
    XBOOL           isRecording = XFALSE; /* is the RB recording to the event's
                                             file, or just playing it? */
    XBOOL           isInSplit = XFALSE; /* is the RB in split? */
    XSTATUS         stat = XSTATUS_OK; /* return status */
    XSTATUS         lock_stat = XSTATUS_OK; /* catalog lock status */
#ifdef XTVSER_FEATURE_EGT_EXTENSION
    XBOOL           end_auto_guard_time     = XFALSE;
    XDURATION       end_guard_time          = 0 ;
#endif /* XTVSER_FEATURE_EGT_EXTENSION */

    /* Lock the catalog */
    lock_stat = XCATALOG_Lock(cat_handle);
    stat = lock_stat;

    /* If anything goes wrong, we return XDURATION_MAX */
    *last_cut_position = XDURATION_MAX;

    /* Get the program's filename */
    if (stat == XSTATUS_OK) {
        stat = CATALOG_GetProgramFileName(cat_handle, prog_handle,
                                          prog_filename);
        if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST) {
            XDEBUG_ERROR_1(0u,"GetProgramFileName returned stat = %d", stat);
            stat = RB_ERR_NOT_FOUND;
        }
    }

#ifdef XTVSER_FEATURE_EGT_EXTENSION
    stat=CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &end_auto_guard_time);
    stat=CATALOG_GetProgStopGuardTime (cat_handle, prog_handle, &end_guard_time);
    XDEBUG_LOW_REPORT_3(0u,"prog_handle=%d isAUTOEndGuardTime=%d end_guard_time=(%ld)",
        prog_handle, end_auto_guard_time, end_guard_time);
#endif /* XTVSER_FEATURE_EGT_EXTENSION */

    /* find the rbHandle, and whether it is recording or only playing */
    if (stat == XSTATUS_OK) {
        stat = RB_FindByFileName(prog_filename, &rbHandle, &isRecording);
        if ((stat == XSTATUS_OK) && (rbHandle == RB_HANDLE_ILLEGAL)) {
            stat = RB_ERR_NOT_FOUND;
        }
    }

    /* If RB is not in split, use the LCP, even if it's a playing connection.
     * (this can happen if the recording connection was closed, but the playing
     * connection is still open) */
    if (stat == XSTATUS_OK) {
        stat = RbGetIsInSplit(rbHandle, &isInSplit);
    }

    if (stat == XSTATUS_OK && (isRecording == XTRUE || isInSplit == XFALSE)) {
        stat = RbGetLastCutPosition(rbHandle, last_cut_position);
        XDEBUG_LOW_REPORT_1(0u,"isRecording is True; using LastCutPosition (%ld)",
                        *last_cut_position);
    }
    else if (stat == XSTATUS_OK) {
        stat = RbGetLastSplitCutPosition(rbHandle, last_cut_position);
        XDEBUG_LOW_REPORT_1(0u,"isRecording is False; using LastSplitCutPosition (%ld)",
                        *last_cut_position);
    }

    /* Unlock catalog */
    if (lock_stat == XSTATUS_OK) {
        lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == XSTATUS_OK) {
        stat = lock_stat;
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPlayXcon( _in_ RB_HANDLE          rbHandle,
                                _out_ XCONNECTION       *pPlay_xcon)
{
    XDEBUG_DEFINE_FUNC("RB_GetPlayXcon")

    XSTATUS         stat=X_OK;

    *pPlay_xcon = XCONNECTION_INVALID;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if ((stat==X_OK)
        && (ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].IsPlaying == XTRUE))
    {
        *pPlay_xcon = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn;
        XDEBUG_LOW_REPORT_3 (0u, "Returing xcon:%d for RB(%d,%d)", *pPlay_xcon, UPPER_16(rbHandle), LOWER_16(rbHandle));
    }
    else
    {
        XDEBUG_LOW_REPORT_2 ( 0u, "RB(%d,%d) is not in playing state", UPPER_16(rbHandle), LOWER_16(rbHandle));
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbSetPlayParams(        _in_ RB_HANDLE          rbHandle,
                                    _in_ XCONNECTION        xconn,
                                    _in_ XULONG PlayHandle )
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetPlayParams")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].IsPlaying = XTRUE;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn = xconn;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].PlayHandle = PlayHandle;
        XDEBUG_LOW_REPORT_3 (
                        0u,
                        "Updating playback instance of RB %d,%d with xcon:%d",
                        UPPER_16(rbHandle),
                        LOWER_16(rbHandle),
                        xconn );
    }


    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_PLAY_XCON);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRecordXcon(   _in_ RB_HANDLE          rbHandle,
                                    _out_ XCONNECTION       *pRec_xcon)
{
    XDEBUG_DEFINE_FUNC("RB_GetRecordXcon")

    XSTATUS         stat=X_OK;

    *pRec_xcon = XCONNECTION_INVALID;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }
    if (stat==X_OK)
    {
        *pRec_xcon=ReviewBuffer[UPPER_16(rbHandle)].recordXconn;
        XDEBUG_LOW_REPORT_2 (0u, "xcon:%d for RB(%d)", *pRec_xcon, UPPER_16(rbHandle ));
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRecordXcon(    _in_ RB_HANDLE          rbHandle,
                                    _in_ XCONNECTION        xconn){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetRecordXcon")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].recordXconn=xconn;
        XDEBUG_LOW_REPORT_2 (0u, "Updating recording xcon of RB(%d) to %d", UPPER_16(rbHandle),xconn);
    }

    if (stat == X_OK)
    {
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_RECORD_XCON);
    }
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetStopRB_xconnId(    _in_ RB_HANDLE          rbHandle,
                                        _out_ XCONNID           *xconnId){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetStopRB_xconnId")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *xconnId=ReviewBuffer[UPPER_16(rbHandle)].stopRB_xconnId;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetStopRB_xconnId(    _in_ RB_HANDLE          rbHandle,
                                        _in_ XCONNID            xconnId)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetStopRB_xconnId")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].stopRB_xconnId=xconnId;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_STOP_RB_XCONID);

    XDEBUG_LOW_REPORT_3 (0u, "setting stopping xcon id for RB %d to %d stat:%d", xconnId, UPPER_16(rbHandle), stat );

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbGetIsStopForSplit( _in_ RB_HANDLE          rbHandle)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetIsStopForSplit")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        return ReviewBuffer[UPPER_16(rbHandle)].isStopForSplit;

    return XFALSE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStopForSplit(    _in_ RB_HANDLE          rbHandle,
                                        _in_ XBOOL              bVal)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetIsStopForSplit")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].isStopForSplit=bVal;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_IS_STOP_FOR_SPLIT);

    return RB_STAT(stat);
}

PRVFUNC XBOOL RbGetIsStoppingPlay( _in_ RB_HANDLE          rbHandle){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetIsStoppingPlay")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        return ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].isStoppingPlayback;

    return XFALSE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsStoppingPlay(    _in_ RB_HANDLE          rbHandle,
                                        _in_ XBOOL              bVal){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetIsStoppingPlay")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].isStoppingPlayback=bVal;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_IS_STOPPING_PLAYBACK);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindFileName( _in_ RB_HANDLE          rbHandle,
                                _out_ XUCHAR            *fileName)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbFindFileName")

    XSTATUS         stat=X_OK;
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    PPLAY_HANDLE    playHandle=PPLAY_HANDLE_ILLEGAL;
    PANEL_XCON_TYPE xconnType=PANEL_XCON_TYPE_UNDEFINED;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE playHttpHandle=PLAYHTTP_HANDLE_ILLEGAL;
#endif
    XCONNECTION     xconn = PANEL_XCON_TYPE_UNDEFINED;
    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        stat=RbRecordFindByXcon(rbHandle,ReviewBuffer[UPPER_16(rbHandle)].recordXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
    if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}

    if (stat==X_OK && recHandle!=RECORD_HANDLE_ILLEGAL)
    {
        stat=Record_GetFileName(recHandle,fileName);
    }
    else if (stat!=X_OK || recHandle==RECORD_HANDLE_ILLEGAL)
    {
        stat=X_OK;
        xconn = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn;
        stat = PANEL_GetXConType(xconn, &xconnType);
        if(xconnType == PANEL_XCON_TYPE_UPLAY)
        {
            stat=PPlay_FindByXcon(xconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
            if (stat==PPLAY_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHandle not found \n");stat=X_OK;}
            if (stat==X_OK && playHandle!=PPLAY_HANDLE_ILLEGAL)
            stat=PPlay_GetFileName(playHandle,fileName);
        }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
        else if(xconnType == PANEL_XCON_TYPE_PLAYHTTP)
        {
            stat=PlayHttp_FindByXcon(xconn,PLAYHTTP_HANDLE_ILLEGAL,&playHttpHandle);
            if (stat==PLAYHTTP_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! PlayHttp Handle not found \n");stat=X_OK;}
            if (stat==X_OK && playHttpHandle!=PLAYHTTP_HANDLE_ILLEGAL)
            stat=PlayHttp_GetFileName(playHttpHandle,fileName);
        }
#endif
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetProgram(  _in_ RB_HANDLE          rbHandle,
                                _out_ XPROGRAM_ID       *progId)
{
    XDEBUG_DEFINE_FUNC("RB_GetProgram")

    XSTATUS         stat=X_OK;

    *progId=XPROGRAM_ID_ILLEGAL;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *progId=ReviewBuffer[UPPER_16(rbHandle)].catalogProgId;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetProgram(  _in_ RB_HANDLE          rbHandle,
                                _in_ XPROGRAM_ID        progId)
{
    XDEBUG_DEFINE_FUNC("RB_SetProgram")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");

        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat == X_OK)
    {
        XDEBUG_LOW_REPORT_2(0u,"prev progId=%d, curr progId=%d \n",
            ReviewBuffer[UPPER_16(rbHandle)].catalogProgId, progId);

        ReviewBuffer[UPPER_16(rbHandle)].catalogProgId=progId;
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPvrRbHandleByRbId(_in_ XUCHAR             rbId,
                                        _out_ XPVR_RB_HANDLE    *pvrRbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_GetPvrRbHandleByRbId")

    XSTATUS         stat=X_OK;

    *pvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;
    *pvrRbHandle = rbId;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetDestination(  _in_ RB_HANDLE          rbHandle,           /* ENABLE_RB_SHARING */
                                    _out_ XLOCATOR          *pDestLocator)
{
    XDEBUG_DEFINE_FUNC("RB_GetDestination")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;


    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat == X_OK)
    {
        stat = XMW_LOCATOR_MakeNull(pDestLocator);
    }

    if (stat == X_OK)
    {
        stat = XMW_LOCATOR_Copy( \
                        pDestLocator \
                        , &ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].destination );
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    XDEBUG_LOW_REPORT_1 ( 0u, "stat:%d", stat );
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetDestination(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XLOCATOR           *pDestLocator)
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RB_SetDestination")

    XSTATUS         stat=X_OK;
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

    XULONG          decoder_id=0xFFFFFFFF;
#endif


#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK){
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

        TYPE2STR_EAPI_XLOCATOR(pDestLocator , src_str);
        XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_ReadDecoder. xloc:%s", src_str);

        stat = XMW_LOCATOR_ReadDecoder(pDestLocator,&decoder_id);

        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_ReadDecoder. status:%d, decoder_id:%u", stat, decoder_id);

        if (stat==X_OK) {
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", decoder_id);

            stat = XMW_LOCATOR_MakeDecoder(decoder_id,&(ReviewBuffer[UPPER_16(rbHandle)].destination));

            TYPE2STR_EAPI_XLOCATOR(&(ReviewBuffer[UPPER_16(rbHandle)].destination), src_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeDecoder. status:%d, xlocator:%s", stat, src_str);
        }
#else
        REVIEW_BUFFER(rbHandle).destination = *pDestLocator;
        XDEBUG_LOW_REPORT_0 (0u, "Copying the decoder inside RbSetDestination" );
#endif

    }

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_DESTINATION);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetSource(   _in_ RB_HANDLE          rbHandle,
                                _out_ XLOCATOR_EVENT    *pSrc)
{
    XDEBUG_DEFINE_FUNC("RB_GetSource")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    memset (pSrc, 0, sizeof(XLOCATOR_EVENT));

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        stat=RbGetSourceByRecord(rbHandle,pSrc);
    if (stat!=X_OK)
        stat=RbGetSourceByPlay(rbHandle,pSrc);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetSourceByRecord(    _in_ RB_HANDLE          rbHandle,
                                        _out_ XLOCATOR_EVENT    *src){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetSourceByRecord")

    XSTATUS         stat=X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XSTATUS         handle_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;

    memset (src, 0, sizeof(XLOCATOR_EVENT));

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_GetProgram(rbHandle,&prog_id);

    if (stat==X_OK && prog_id!=XPROGRAM_ID_ILLEGAL) {
        handle_stat=XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        stat=handle_stat;

        if (stat==X_OK)
            stat=CATALOG_GetEventRef (cat_handle ,prog_handle , src );

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }
    }
    else {
        stat=X_ERROR;
    }

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetSourceByPlay(  _in_ RB_HANDLE          rbHandle,
                                    _out_ XLOCATOR_EVENT    *src){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetSourceByPlay")

    XSTATUS         stat=X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XSTATUS         handle_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    PPLAY_HANDLE     playHandle=PPLAY_HANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle;
    XCONNECTION     xconn=XCONNECTION_INVALID;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    PANEL_XCON_TYPE xconnType=PANEL_XCON_TYPE_UNDEFINED;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PLAYHTTP_HANDLE playHttpHandle=PLAYHTTP_HANDLE_ILLEGAL;
#endif

    memset (src, 0, sizeof(XLOCATOR_EVENT));

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK) {
        stat=RB_GetRBCatalog (rbHandle, &cat_handle);
    }

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK){
        stat=RB_GetPlayXcon(rbHandle,&xconn);
        if (stat==X_OK && xconn!=XCONNECTION_INVALID)
        {
            stat = PANEL_GetXConType(xconn,&xconnType);
            if(xconnType == PANEL_XCON_TYPE_UPLAY)
            {
                stat=PPlay_FindByXcon(xconn,PPLAY_HANDLE_ILLEGAL,&playHandle);
                if (stat==X_OK)
                    stat=PPlay_GetProgram(playHandle,&prog_id);
            }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            else if(xconnType == PANEL_XCON_TYPE_PLAYHTTP)
            {
                stat=PlayHttp_FindByXcon(xconn,PLAYHTTP_HANDLE_ILLEGAL,&playHttpHandle);
                if (stat==X_OK)
                    stat=PlayHttp_GetProgram(playHttpHandle,&prog_id);
            }
#endif
        }
    }

    if (stat==X_OK && prog_id!=XPROGRAM_ID_ILLEGAL) {
        handle_stat=XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        stat=handle_stat;

        if (stat==X_OK)
            stat=CATALOG_GetEventRef (cat_handle ,prog_handle , src );

        if (handle_stat==X_OK) {
            handle_stat=XCATALOG_FreeProgramHandle(cat_handle,prog_handle);
        }
        if (stat==X_OK) {
            stat=handle_stat;
        }
    }
    else{
        stat=X_ERROR;
    }

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRecordingFileName(         /*ENABLE_RB_SHARING*/
                                    _in_ RB_HANDLE         rbHandle,
                                    _in_ XUCHAR             *fileName){
/*!<
  \Description: Set the recording rb file name to the recording structure of RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetRecordingFileName")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    XDEBUG_LOW_REPORT_1 (0u, "(RB DEPTHMGMT) Seting RB file Name %s", fileName );


    if (stat==X_OK)
        strncpy((char*)ReviewBuffer[UPPER_16(rbHandle)].RecFileName,(char*)fileName,XFILE_NAME_MAX_LEN);

    XDEBUG_LOW_REPORT_3 ( 0u, "Updating recording file name in to RB[%d] file name:%s stat:%d", UPPER_16(rbHandle), ReviewBuffer[UPPER_16(rbHandle)].RecFileName, stat );


    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_EXT_FILE_NAME);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbGetRecordingFileName(         /*ENABLE_RB_SHARING*/
                                    _in_ RB_HANDLE         rbHandle,
                                    _in_ XUCHAR             *fileName){
/*!<
  \Description: Set the recording rb file name to the recording structure of RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetRecordingFileName")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        strncpy((char*)fileName,(char*)ReviewBuffer[UPPER_16(rbHandle)].RecFileName,XFILE_NAME_MAX_LEN);

    return RB_STAT(stat);
}





/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbSetViewingFileName(                                   /*ENABLE_RB_SHARING*/
                                    _in_ RB_HANDLE         rbHandle,
                                    _in_ XUCHAR             *fileName){
/*!<
  \Description: Set the viewing rb file name to the viewing instance structure of RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetViewingFileName")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }


    XDEBUG_LOW_REPORT_2 (0u, "(RBLC_1001)rbHandle:0x%08x filename:%s", rbHandle, fileName );


    if (stat==X_OK)
        strncpy((char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].playFileName,(char*)fileName,XFILE_NAME_MAX_LEN);

    return RB_STAT(stat);
}




/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetExtFileName(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XUCHAR             *fileName){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetExtFileName")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        strncpy((char*)ReviewBuffer[LOWER_16(rbHandle)].extFileName,(char*)fileName,XFILE_NAME_MAX_LEN);

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_EXT_FILE_NAME);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetNewPlayProgId(     _in_ RB_HANDLE          rbHandle,/*ENABLE_RB_SHARING*/
                                        _out_ XPROGRAM_ID       *progId){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetNewPlayProgId")

    XSTATUS         stat=X_OK;

    *progId=XPROGRAM_ID_ILLEGAL;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *progId=ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].newPlayProgId;

     return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetNewPlayProgId( _in_ RB_HANDLE          rbHandle,       /*ENABLE_RB_SHARING*/
                                    _in_ XPROGRAM_ID        progId){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetNewPlayProgId")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if(stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].newPlayProgId = progId;
    }

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_NEW_PLAY_PROG_ID);

    XDEBUG_LOW_REPORT_3 (0u, "stat:%d rbHandle:%d progId:%d", stat, rbHandle, progId );


    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetIsToSendStartMsg(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XBOOL             *isToSendMsg){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetIsToSendStartMsg")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }
    if (stat==X_OK)
        *isToSendMsg=ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].isToSendStartMsg;
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsToSendStartMsg(  _in_ RB_HANDLE          rbHandle,
                                        _in_ XBOOL              isToSendMsg){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetIsToSendStartMsg")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].isToSendStartMsg=isToSendMsg;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_IS_TO_SEND_START_MSG);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RB_SetRecordReason (  _in_ RB_HANDLE          rbHandle,
                                      _in_ XRECORD_REASON     reason)
{
    XDEBUG_DEFINE_FUNC("RB_SetRecordStopReason")
    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].record_reason=reason;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RB_GetRecordReason (  _in_ RB_HANDLE          rbHandle,
                                      _out_ XRECORD_REASON    *reason)
{
    XDEBUG_DEFINE_FUNC("RB_GetRecordStopReason")
    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *reason=ReviewBuffer[UPPER_16(rbHandle)].record_reason;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS RbGetFullFileName( _in_ RB_HANDLE          rbHandle,
                                    _out_ XUCHAR            *fileName,
                                    _out_ XUCHAR            *full_file_name)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XUCHAR          drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XSTATUS         stat=X_OK;

    XDEBUG_DEFINE_FUNC("RbGetFullFileName")

    if (stat==X_OK)
        stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

    if (stat == X_OK)
    {
        stat = RB_ADDRbDriveLetterToFileName(drive_letter, fileName, full_file_name);
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS RbGetPlayFileName( _in_ RB_HANDLE          rbHandle,
                                    _out_ XUCHAR            *fileName)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetPlayFileName")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        strncpy((char*)fileName,
                (char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].playFileName,
                XFILE_NAME_MAX_LEN);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbSetPlayFileName(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XUCHAR             *fileName){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetPlayFileName")


    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    XDEBUG_LOW_REPORT_2 (0u, "(RBLC_1001)rbHandle:0x%08x filename:%s", rbHandle, fileName );
    if (stat==X_OK)
        strncpy((char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].playFileName,(char*)fileName,XFILE_NAME_MAX_LEN);

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_PLAY_FILE_NAME);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbFindRecFileName(  _in_  XULONG         rbHandle,
                                    _out_ XUCHAR             *fileName)
{


/*!<
  \Description: Given an rbHandle, find the filename to which that RB
                is recording. If the RB is not recording (e.g., split),
                the filename will be set to the empty string ("").
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion;
            RB_STAT(RB_ERR_PARAM_ERROR) if the given rbHandle is not legal;
            other XSTATUS value if error occurred
\*----------------------------------------------------------------------------*/

    RECORD_HANDLE   recHandle = RECORD_HANDLE_ILLEGAL;
    XSTATUS         stat = XSTATUS_OK;

    XDEBUG_DEFINE_FUNC("RbFindRecFileName")

    /* Return the empty string if no recording file is found */
    fileName[0] = '\0';

    //XXX ASSERT here! or get rid of this altogether
    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat = RB_ERR_PARAM_ERROR;
    }

    if (stat == XSTATUS_OK)
    {
        stat = RbRecordFindByXcon(rbHandle, ReviewBuffer[UPPER_16(rbHandle)].recordXconn,
                                  RECORD_HANDLE_ILLEGAL, &recHandle);
    }

    if (stat == RECORD_ERR_NOT_FOUND) {
        XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");
        stat = XSTATUS_OK;
    }
    else if (stat == X_OK && recHandle != RECORD_HANDLE_ILLEGAL) {
        stat = Record_GetFileName(recHandle, fileName);
        XDEBUG_LOW_REPORT_1(0u,"Found RbRecFileName: %s", fileName);
    }

    return RB_STAT(stat);
}

#if 0
/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbFindRecFullFileName(  _in_  XULONG         rbHandle,
                                    _out_ XUCHAR             *fileName)
{


/*!<
  \Description: Given an rbHandle, find the filename to which that RB
                is recording. If the RB is not recording (e.g., split),
                the filename will be set to the empty string ("").
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion;
            RB_STAT(RB_ERR_PARAM_ERROR) if the given rbHandle is not legal;
            other XSTATUS value if error occurred
\*----------------------------------------------------------------------------*/

    RECORD_HANDLE   recHandle = RECORD_HANDLE_ILLEGAL;
    XSTATUS         stat = XSTATUS_OK;

    XDEBUG_DEFINE_FUNC("RbFindRecFullFileName")

    /* Return the empty string if no recording file is found */
    fileName[0] = '\0';

    //XXX ASSERT here! or get rid of this altogether
    if (!RbIsLegalHandle(rbHandle)) {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat = RB_ERR_PARAM_ERROR;
    }

    if (stat == XSTATUS_OK) {
        stat = RbRecordFindByXcon(rbHandle, ReviewBuffer[UPPER_16(rbHandle)].recordXconn,
                                  RECORD_HANDLE_ILLEGAL, &recHandle);
    }

    if (stat == RECORD_ERR_NOT_FOUND) {
        XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");
        stat = XSTATUS_OK;
    }
    else if (stat == X_OK && recHandle != RECORD_HANDLE_ILLEGAL) {
        stat = Record_GetFullFilePath(recHandle, fileName);
        XDEBUG_LOW_REPORT_1(0u,"Found RbRecFileName: %s", fileName);
    }

    return RB_STAT(stat);
}
#endif
/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetIsInSplit(     _in_ RB_HANDLE          rbHandle,
                                    _out_ XBOOL             *bVal){

    XDEBUG_DEFINE_FUNC("RbGetIsInSplit")

    XSTATUS         stat=X_OK;

    *bVal=XFALSE;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *bVal=ReviewBuffer[UPPER_16(rbHandle)].isInSplit;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetIsInSplit(     _in_ RB_HANDLE          rbHandle,
                                    _in_ XBOOL              bVal){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetIsInSplit")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].isInSplit=bVal;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_IS_IN_SPLIT);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RB_GetPscRcmJob(    _in_ RB_HANDLE          rbHandle,
                                    _out_ PSC_RCM_JOB_HANDLE *psc_rcm_job_handle)
{
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RB_GetPscRcmJob")

    XSTATUS         stat=X_OK;

    *psc_rcm_job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        *psc_rcm_job_handle=ReviewBuffer[UPPER_16(rbHandle)].pscRcmJobHandle;

    XDEBUG_LOW_REPORT_2(0u,"stat %d pscRcmJobHandle %d",stat,*psc_rcm_job_handle);

    return RB_STAT(stat);
}

PUBFUNC XBOOL RB_IsCDInitiatedRB ( _in_ RB_HANDLE rbHandle )
{
    XDEBUG_DEFINE_FUNC("RB_IsCDInitiatedRB")
    XBOOL IsCDRB;
    XSTATUS         rb_lock_stat = X_ERROR;

    /* lock the RB module data */
    rb_lock_stat = RbLock ();

    if ( ReviewBuffer[UPPER_16(rbHandle)].is_rb_started_by_cd )
        IsCDRB = XTRUE;
    else
        IsCDRB = XFALSE;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    return IsCDRB;
}

PUBFUNC XBOOL RB_IsCDTerminatedRB ( _in_ RB_HANDLE rbHandle )
{
    XDEBUG_DEFINE_FUNC("RB_IsCDTerminatedRB")
    XBOOL IsCDRB;
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         stat=X_OK;
    XPVR_RB_CLIENT_PROFILE  ClientProfile = XPVR_RB_CLIENT_PROFILE_INVALID;

    /* lock the RB module data */
    rb_lock_stat = RbLock ();

    stat = RB_GetClientProfile(rbHandle, &ClientProfile);

    /* CSCvm59658:
     * When both client and MGW starts RB on same service one after another,
     * and if Rb stop was first called by MGW and then client(IPC) called Rb stop.
     * If now Rbcleanup is called by MGW then MGW won't get cleanup nofification
     * as is_rb_stopped_by_cd is true;
     * So now we are first getting profile of user of Rb handle
     * and updating below member as per client's profile.
    */
    if(stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].is_rb_stopped_by_cd =
                                        (ClientProfile==XPVR_RB_CLIENT_PROFILE_CD
                                        || ClientProfile==XPVR_RB_CLIENT_PROFILE_BACKGROUND
                                        || ClientProfile==XPVR_RB_CLIENT_PROFILE_TRANSCODE)? XTRUE : XFALSE;
    }

    if ( ReviewBuffer[UPPER_16(rbHandle)].is_rb_stopped_by_cd )
        IsCDRB = XTRUE;
    else
        IsCDRB = XFALSE;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    return IsCDRB;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetPscRcmJob(     _in_ RB_HANDLE          rbHandle,
                                    _in_ PSC_RCM_JOB_HANDLE psc_rcm_job_handle){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetPscRcmJob")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].pscRcmJobHandle=psc_rcm_job_handle;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_PSC_RCM_JOB_HANDLE);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByPscRcmJob( _in_ PSC_RCM_JOB_HANDLE     psc_rcm_job_handle,
                                    _out_ RB_HANDLE             *rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_FindByPscRcmJob")

    XSTATUS         stat=X_OK;
    unsigned int    i=0;
    XSTATUS         rb_lock_stat = X_ERROR;

    *rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    for (i=0 ; i < RB_MAX_HANDLE && *rbHandle==RB_HANDLE_ILLEGAL ; i++){
        if (ReviewBuffer[i].pscRcmJobHandle==psc_rcm_job_handle){
            stat = RbGetHandleByIndex(i, rbHandle);
        }
    }
    if (stat==X_OK && *rbHandle==RB_HANDLE_ILLEGAL)
        stat=RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XBOOL RB_isLP_Mode(RB_HANDLE rbHandle)
{
    XDEBUG_DEFINE_FUNC("RB_isLP_Mode")

    XSTATUS         stat=X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XDURATION       RB_Size=0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK)
        stat=RB_GetRbSize (rbHandle, &RB_Size);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    if (stat==X_OK && RB_Size==0)
        return XTRUE;

    return XFALSE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetNewHandle(
                _in_ XLOCATOR   *pSrcLocator,
                _in_ XPVR_RB_CLIENT_PROFILE ClientProfile,
                _in_ XPVR_RB_ACCESS_MODE rb_access_mode,
                _in_ RB_HANDLE  *rbHandle,
                _in_ XBOOL *pIsRbRecExists)
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetNewHandle")

    XSTATUS         stat = X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    unsigned int    i=0,j=0;
    RB_HANDLE       rbTmpHandle=RB_HANDLE_ILLEGAL;
    XLOCATOR        nullLocator;
    XBOOL           is_null_locator = XFALSE;
    XBOOL           is_matching = XFALSE;
    XBOOL           is_stop_initiated = XFALSE;
    XLONG           matching_index=-1;
    XLONG           free_index=-1;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR          src_str1 [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR          src_str2 [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }
    XDEBUG_LOW_REPORT_1 ( 0u, "stat:%d", stat );

    if (stat == X_OK)
    {
        XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");

        stat = XMW_LOCATOR_MakeNull(&nullLocator);

        TYPE2STR_EAPI_XLOCATOR(&nullLocator , src_str);
        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeNull. status:%d, xlocator:%s", stat, src_str);
    }

    /*
    * Loop through RB instance array. Find a free entry and checkif there is any entry matching with the given source
    * If there is a match with the source locator, it means there is some RB already running on the same source
    * we need to add one more destination
    */

    for ( i=0; ((i<RB_MAX_HANDLE)&&(rbTmpHandle==RB_HANDLE_ILLEGAL)); i++)
    {
        is_null_locator = XFALSE;

        /*source set to null defines free slot in review buffer array*/
        stat=XMW_LOCATOR_IsSame(
                        &(ReviewBuffer[i].src),
                        &nullLocator,
                        &is_null_locator);

        if(free_index==-1)
        {
            if((stat==X_OK)&&(is_null_locator==XTRUE) && (ReviewBuffer[i].referenceCounter == 0))
            {
                free_index = i;
                XDEBUG_LOW_REPORT_1 ( 0u, "Free index is :%d", free_index );
            }
        }


        if(matching_index==-1)
        {
            /*valid RB running on this slot*/
            if(is_null_locator==XFALSE)
            {
                TYPE2STR_EAPI_XLOCATOR (&ReviewBuffer[i].src, src_str1);
                TYPE2STR_EAPI_XLOCATOR (pSrcLocator, src_str2);

                #ifdef XDEBUG_LEVEL_EAPI_ENABLED
                XDEBUG_LOW_REPORT_2(0u, "comparing(%s,%s)", src_str1, src_str2);
                #endif /* XDEBUG_LEVEL_EAPI_ENABLED */

                /*checking if RB exists for the same source*/
                stat = XMW_LOCATOR_IsSameService(
                                (XLOCATOR_EVENT*)&(ReviewBuffer[i].src),
                                (XLOCATOR_EVENT*)pSrcLocator,
                                &is_matching);

                if((stat==X_OK)&&(is_matching==XTRUE))
                {
                    /*even though rb running; make sure it is not getting stoppefd*/
                    is_stop_initiated = ReviewBuffer[i].is_rb_stop_initiated;

                    if(is_stop_initiated==XTRUE)
                    {
                        XDEBUG_LOW_REPORT_2 (0u, "CANNOT SHARE :%d RB instance %d is running on the same source:%d", stat, i );
                        free_index = -1;    /*defer the request; donot assign any free slot*/
                        stat = RB_ERR_CANT_SHARE;
                        break;
                    }
                    else
                    {
                        /*RB running and not stopping; make sure the slot matched client requirements*/

                        XDEBUG_LOW_REPORT_2 (0u, "stat:%d RB instance %d is running on the same source:%d", stat, i );

                        if(is_matching == XTRUE)
                        {
                            *pIsRbRecExists = XTRUE;

                            matching_index=i;

                            XDEBUG_LOW_REPORT_2 (0u, "stat:%d RB instance %d is running on the same source:%d", stat, i );

                            for (j=0;j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;j++)
                            {
                                    /*TODO: correct this; some is_used to be used*/
                                if (XTRUE == RB_IS_CLIENT_SLOT_UNUSED(i, j))
                                {
                                    XDEBUG_LOW_REPORT_2 (0u, "Found a free slot for RB client. RB[%d] Client[%d]", i,j);
                                    RbConvertIndexToHandle(i,j, rbHandle);
                                    ReviewBuffer[i].referenceCounter += 1;
                                    break;
                                }
                            }
                            break;
                        }
                        else
                        {
                            XDEBUG_LOW_REPORT_1(0u,
                                "RB instance %d is running on the same source:%d but record has been stopped on this; dont share this sloet",
                                i);
                            /*continuing searching in other rb slots*/
                        }
                    }
            }
        }
        }
        is_null_locator = XFALSE;
    }

    is_null_locator = XFALSE;

    /*
     *  There is no RB running on given source, find a free RB and add the new client as the first client
     *
     */
    XDEBUG_LOW_REPORT_3 (0u, "stat:%d matching_index:%d free_index:%d", stat, matching_index, free_index );
    if((matching_index==-1)&&(free_index!=-1))
    {
        RbConvertIndexToHandle(free_index,0,rbHandle);
        XDEBUG_LOW_REPORT_2 (0u, "free_index:%d rbHandle:%d", free_index, *rbHandle );
        ReviewBuffer[free_index].referenceCounter += 1;
    }

    if ((stat != RB_ERR_CANT_SHARE) && (*rbHandle==RB_HANDLE_ILLEGAL))
        stat = RB_ERR_NOT_FOUND;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }
    XDEBUG_LOW_REPORT_3 ( 0u, "stat:%d,rbHandle:%d,pIsRbRecExists=%d", stat,*rbHandle,*pIsRbRecExists );

    ASSERT_STAT

    return RB_STAT(stat);
}

PUBFUNC XSTATUS RbIsValidRb ( _in_ RB_HANDLE RbHandle, _out_ XBOOL *pIsValidRB )
{
    XDEBUG_DEFINE_FUNC("RbIsValidRb")
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         stat = X_OK;
    XLOCATOR        nullLocator;
    XBOOL           is_same_locator;

    *pIsValidRB = XFALSE;

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if(stat==X_OK)
    {
        stat = XMW_LOCATOR_MakeNull(&nullLocator);
    }

    if(stat==X_OK)
    {
        stat = XMW_LOCATOR_IsSame (
                    &(ReviewBuffer[UPPER_16(RbHandle)].src),
                    &nullLocator,
                    &is_same_locator);
    }

    *pIsValidRB = (is_same_locator==XFALSE);

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetNoOfUsers(
                    _in_ RB_HANDLE          rbHandle,
                    _out_ XUSHORT *pNoOfUsers )     /* ENABLE_RB_SHARING */
/*!<
  \Description: Retrieve number of users (viewers) sharing given RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetNoOfUsers")
    XSTATUS         stat = X_OK;

    *pNoOfUsers = 0;

    if(stat==X_OK)
    {
        *pNoOfUsers = ReviewBuffer[UPPER_16(rbHandle)].referenceCounter;
    }

    ASSERT_STAT

    return RB_STAT(stat);

}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFreeUser( _in_ RB_HANDLE      rbHandle )      /* ENABLE_RB_SHARING */
/*!<
  \Description: Retrieve number of users (viewers) sharing given RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbFreeUser")
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         stat = X_OK;


    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }


    XDEBUG_LOW_REPORT_4 (0u, "stat %d. FreeingRB %d (%d,%d)", stat, rbHandle, UPPER_16(rbHandle), LOWER_16(rbHandle));

    if(stat==X_OK)
    {
        XMW_LOCATOR_MakeNull (&(REVIEW_BUFFER(rbHandle).destination));
        REVIEW_BUFFER(rbHandle).viewingXconn = XCONNECTION_INVALID;
        REVIEW_BUFFER(rbHandle).stopPlayRbXconnId = XCONNECTION_INVALID;
        REVIEW_BUFFER(rbHandle).IsPlaying = XFALSE;
        REVIEW_BUFFER(rbHandle).isStoppingPlayback = XFALSE;
        REVIEW_BUFFER(rbHandle).newPlayProgId = XPROGRAM_ID_ILLEGAL;
        REVIEW_BUFFER(rbHandle).pvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;

        CLEAR_STRING(REVIEW_BUFFER(rbHandle).RbFileUnderUse);
        CLEAR_STRING(REVIEW_BUFFER(rbHandle).playFileName);


        REVIEW_BUFFER(rbHandle).ClientProfile = XPVR_RB_CLIENT_PROFILE_INVALID;
        REVIEW_BUFFER(rbHandle).access_mode = XPVR_RB_ACCESS_MODE_INVALID;

        REVIEW_BUFFER(rbHandle).isToSendStartMsg = XFALSE;



    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);

}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDestination( _in_ RB_HANDLE rbHandle, _out_ XLOCATOR * pDest )     /* ENABLE_RB_SHARING */
/*!<
  \Description: Retrieve the destination from the given rb instance
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetDestination")
    XSTATUS         rb_lock_stat = X_ERROR;
    XSTATUS         stat = X_OK;


    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if(stat==X_OK)
    {
        if(pDest==NULL)
        {
            stat = XSTATUS_INVALID_PARAMS;
        }
    }


    if(stat==X_OK)
    {
        memcpy (
            pDest,
            &ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].destination,
            sizeof(XLOCATOR));
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);

}

PUBFUNC XSTATUS RB_GetRecHandles(    _in_  XULONG max_num,
                                    _out_ RB_HANDLE * pRb_handles,
                                    _out_ XULONG *pNum_handles)
{
    XDEBUG_DEFINE_FUNC("RB_GetHandles")

    XSTATUS stat = X_OK;
    XSTATUS rb_lock_stat = X_ERROR;
    unsigned int i = 0;
    int array_index = 0;  /* current pvr_index inside the return record handles array */
    XLOCATOR nullLocator;
    XBOOL       is_unused;

    *pNum_handles = 0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XMW_LOCATOR_MakeNull(&nullLocator);

    /* look for all valid entries */
    if (stat == X_OK)
    {
        for (i=0; i < RB_MAX_HANDLE; i++)
        {
            is_unused = XTRUE;

            stat = XMW_LOCATOR_IsSame (
                        &(ReviewBuffer[i].src),
                        &nullLocator,
                        &is_unused);

            if ((stat==X_OK)&&(is_unused==XFALSE)&&(ReviewBuffer[i].recordXconn != XCONNECTION_INVALID))
            {
                XDEBUG_LOW_REPORT_2 (0u, "i[%d] j[%d] is active", i,0 );
                /* if past the return array size - stop and return error */
                if (*pNum_handles >=  max_num)
                {
                    XDEBUG_LOW_REPORT_0 (0u, "Error!!!" );
                    stat = XSTATUS_ERROR;
                    break;
                }
                /* place the record handle in the return array */
                RbConvertIndexToHandle(i, 0, &pRb_handles[array_index]);

                if (stat == X_OK)
                {
                    (*pNum_handles)++;
                    array_index++;
                }
                else
                {
                    break;
                }
            }
        }
    }
    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetHandles(    _in_  XULONG max_num,
                                    _out_ RB_HANDLE * pRb_handles,
                                    _out_ XULONG *pNum_handles)
{
    XDEBUG_DEFINE_FUNC("RB_GetHandles")

    XSTATUS stat = X_OK;
    XSTATUS rb_lock_stat = X_ERROR;
    unsigned int i = 0, j=0;
    int array_index = 0;  /* current pvr_index inside the return record handles array */
    XLOCATOR nullLocator;
    XBOOL       is_unused;

    *pNum_handles = 0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    XMW_LOCATOR_MakeNull(&nullLocator);

    /* look for all valid entries */
    if (stat == X_OK)
    {
        for (i=0; i < RB_MAX_HANDLE; i++)
        {
            for (j=0;j<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;j++)
            {
                is_unused = XTRUE;

                stat = XMW_LOCATOR_IsSame (
                            &(ReviewBuffer[i].rb_playback_instance[j].destination),
                            &nullLocator,
                            &is_unused);

                if ((stat==X_OK)&&(is_unused==XFALSE))
                {
                    XDEBUG_LOW_REPORT_2 (0u, "i[%d] j[%d] is active", i, j );
                    /* if past the return array size - stop and return error */
                    if (*pNum_handles >=  max_num)
                    {
                        XDEBUG_LOW_REPORT_0 (0u, "Error!!!" );
                        stat = XSTATUS_ERROR;
                        break;
                    }
                    /* place the record handle in the return array */
                    RbConvertIndexToHandle(i, j, &pRb_handles[array_index]);

                    if (stat == X_OK)
                    {
                        (*pNum_handles)++;
                        array_index++;
                    }
                    else
                    {
                        break;
                    }
                }
            }
        }
    }
    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInitStructures(void)  /*ENABLE_RB_SHARING */
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbInitStructures")

    XSTATUS         stat = X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    unsigned int    i=0;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    for (i=0 ; i < RB_MAX_HANDLE ; i++)
    {
        RbConvertIndexToHandle(i, 0, &rbHandle);

            stat=RbInitStruct(rbHandle);

        if (stat == X_OK)
            stat=RbClrRbHandle(rbHandle);
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK)
    {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInitStruct(_in_ RB_HANDLE           rbHandle)
{
/* ENABLE_RB_SHARING */
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbInitStruct")
    XSTATUS         stat = X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    sortFUNC        timeSort;
    filterFUNC      filterRB;
    filterFUNC      tempRBfilter;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }
    if (stat == X_OK)
        stat = APPFUNC_GetSortByType(E_XSORT_TIME_EXTENDED, &timeSort);

    if (stat==X_OK)
        stat = APPFUNC_GetFilterByType(E_XFILTER_REVIEW_BUFFER, &filterRB);

    if (stat==X_OK)
        stat = APPFUNC_GetFilterByType(E_XFILTER_BROADCAST, &tempRBfilter);


    if (stat==X_OK)
        stat = CATALOG_OpenPSCCatalog (&(ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle), tempRBfilter, timeSort, (XUCHAR *)"RB_Items_Handle");

    if (stat==X_OK)
        stat = CATALOG_OpenPSCCatalog (&(ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle), tempRBfilter, timeSort, (XUCHAR *)"RB_Handle");


    if (stat == X_OK)
        stat = XCATALOG_SetFilterData(ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle,(XULONG)rbHandle);

    if (stat == X_OK)
        stat = XCATALOG_SetFilterData(ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle,(XULONG)rbHandle);

    XDEBUG_LOW_REPORT_2 (
                0u,
                "<SPECIAL> initializing cat_handle:%d data:%d",
                ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle,
                (XULONG)rbHandle );

    if (stat == X_OK)
        stat = CATALOG_FilterSort(ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle, filterRB, timeSort);

#ifndef XTVSER_FEATURE_DB_OVER_SQLITE
    if (stat==X_OK)
        stat = CATALOG_FilterSort(ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle, (XDB_FILTER)RbAddReviewBufferFilter, timeSort);
#else
    if (stat==X_OK)
        stat = XCATALOG_FilterSortType(ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle, E_XFILTER_RB_AND_FG, E_XSORT_TIME_EXTENDED);
#endif

    if (stat==X_OK)
        stat = XMW_LOCATOR_MakeNull(&(ReviewBuffer[UPPER_16(rbHandle)].src));

    ReviewBuffer[UPPER_16(rbHandle)].referenceCounter = 0;

    XDEBUG_LOW_REPORT_2 ( 0u, "stat:%d initializing ReviewBuffer[%d]", stat, UPPER_16(rbHandle));

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_ALL);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrRbHandle(_in_ RB_HANDLE           rbHandle)
{
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbClrRbHandle")

    XSTATUS         stat = X_OK;
    XUSHORT         ClientIndex=0;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    stat=ALARM_ClearREL( &ReviewBuffer[UPPER_16(rbHandle)].timer);

    XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");

    XDEBUG_LOW_REPORT_1 (0u, "Cleaning of RB %d", UPPER_16(rbHandle) );

    for(ClientIndex=0;
            ClientIndex<REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;
            ++ClientIndex)
    {
        XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeNull destination for rbhandle[%d]", rbHandle);

        XMW_LOCATOR_MakeNull (&ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].destination);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
        TYPE2STR_EAPI_XLOCATOR(&(ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].destination) , src_str);
        XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeNull. destination xlocator:%s", src_str);
#endif

        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].viewingXconn = XCONNECTION_INVALID;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].stopPlayRbXconnId = XCONNECTION_INVALID;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].IsPlaying = XFALSE;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].isStoppingPlayback = XFALSE;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].newPlayProgId = XPROGRAM_ID_ILLEGAL;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].pvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;

        CLEAR_STRING(ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].RbFileUnderUse);
        CLEAR_STRING(ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].playFileName);

        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].ClientProfile = XPVR_RB_CLIENT_PROFILE_INVALID;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].access_mode = XPVR_RB_ACCESS_MODE_INVALID;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].isToSendStartMsg = XFALSE;
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[ClientIndex].PlayHandle = PPLAY_HANDLE_ILLEGAL;

    }
    XMW_LOCATOR_MakeNull (&ReviewBuffer[UPPER_16(rbHandle)].src);
    ReviewBuffer[UPPER_16(rbHandle)].catalogProgId = XPROGRAM_ID_ILLEGAL;
    ReviewBuffer[UPPER_16(rbHandle)].rec_pvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
    ReviewBuffer[UPPER_16(rbHandle)].recordXconn = XCONNECTION_INVALID;
    ReviewBuffer[UPPER_16(rbHandle)].isStopForSplit = XFALSE;
    CLEAR_STRING(ReviewBuffer[UPPER_16(rbHandle)].RecFileName);
    CLEAR_STRING(ReviewBuffer[UPPER_16(rbHandle)].extFileName);
    ReviewBuffer[UPPER_16(rbHandle)].pscRcmJobHandle = XRCM_JOB_HANDLE_ILLEGAL;
    ReviewBuffer[UPPER_16(rbHandle)].stopRB_xconnId = E_XCONNID_UNDEF;
    ReviewBuffer[UPPER_16(rbHandle)].stopRecordRbXconnId = XCONNECTION_INVALID;
    ReviewBuffer[UPPER_16(rbHandle)].isInSplit=XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].lastCutPosition = XDURATION_NULL;
    ReviewBuffer[UPPER_16(rbHandle)].lastSplitCutPosition = XDURATION_NULL;
    ReviewBuffer[UPPER_16(rbHandle)].referenceCounter = 0;
    ReviewBuffer[UPPER_16(rbHandle)].is_rb_started_by_cd = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].is_rb_stopped_by_cd = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].is_rb_stop_initiated = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].ConnID = E_XCONNID_UNDEF;
    ReviewBuffer[UPPER_16(rbHandle)].record_reason = E_XREC_ERR_LAST;
    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_ALL);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrRbJob(_in_ RB_HANDLE           rbHandle)
{
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbClrRbJob")

    XSTATUS         stat = X_OK;
    PSC_RCM_JOB_HANDLE  psc_rcm_job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;

    if (stat == X_OK)
        stat = RB_GetPscRcmJob(rbHandle, &psc_rcm_job_handle);

    if (stat == X_OK)
        stat = PSC_RCM_ReleaseTuner(psc_rcm_job_handle);

    if (stat == X_OK)
        stat = PSC_RCM_ReleaseDisk(psc_rcm_job_handle);

    if (stat == X_OK)
        stat = PSC_RCM_DestroyJob(psc_rcm_job_handle);

    XDEBUG_LOW_REPORT_1(0u,"stat %d ",stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbReleaseRcmTuner(_in_ RB_HANDLE           rbHandle){
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbReleaseRcmTuner")

    XSTATUS         stat = X_OK;
    PSC_RCM_JOB_HANDLE  psc_rcm_job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;

    if (stat == X_OK)
        stat = RB_GetPscRcmJob(rbHandle, &psc_rcm_job_handle);

    if (stat == X_OK)
        stat = PSC_RCM_ReleaseTuner(psc_rcm_job_handle);

    XDEBUG_LOW_REPORT_2(0u,"psc_rcm_job_handle %d stat %d",psc_rcm_job_handle,stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrRecordRbHandle(_in_ RB_HANDLE           rbHandle){
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbClrRecordRbHandle")

    XSTATUS         stat = X_OK;

    XDEBUG_LOW_REPORT_1 (0u, "Cleanup Called for rb:%d", rbHandle );

    ReviewBuffer[UPPER_16(rbHandle)].recordXconn = XCONNECTION_INVALID;
    ReviewBuffer[UPPER_16(rbHandle)].isStopForSplit = XFALSE;
    /*TODO: many decisions based on this recording filename; this should ideally be cleant*/
    CLEAR_STRING(ReviewBuffer[UPPER_16(rbHandle)].extFileName);
    ReviewBuffer[UPPER_16(rbHandle)].stopRB_xconnId = E_XCONNID_UNDEF;
    ReviewBuffer[UPPER_16(rbHandle)].stopRecordRbXconnId = XCONNECTION_INVALID;
    ReviewBuffer[UPPER_16(rbHandle)].isInSplit=XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].lastCutPosition = XDURATION_NULL;
    ReviewBuffer[UPPER_16(rbHandle)].lastSplitCutPosition = XDURATION_NULL;
    ReviewBuffer[UPPER_16(rbHandle)].is_rb_started_by_cd = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].is_rb_stop_initiated = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].ConnID = E_XCONNID_UNDEF;
    ReviewBuffer[UPPER_16(rbHandle)].rec_pvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_ALL);

    return RB_STAT(stat);
}

PRVFUNC void RbStopPlaybackInstance( _in_ RB_HANDLE rbHandle)
{
    XDEBUG_DEFINE_FUNC("RbStopPlaybackInstance")

    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].IsPlaying = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].referenceCounter -= 1;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbClrPlayRbHandle(_in_ RB_HANDLE           rbHandle){
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbClrPlayRbHandle")

    XSTATUS         stat = X_OK;

    XDEBUG_LOW_REPORT_1(0u," ENTER RbClrPlayRbHandle rbHandle:%d", rbHandle);
    //commented following code because this API is called during inside RB stop also (when it is shared with other users)
    //but during cleanup we need to identify the user who requested clean
    //So resetting the profile information alone done in seperate API after cleanup
    //Please check cleanup API in the same file
#if 0
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].ClientProfile=XPVR_RB_CLIENT_PROFILE_INVALID;
#endif
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].viewingXconn = XCONNECTION_INVALID;
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].stopPlayRbXconnId = XCONNECTION_INVALID;
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].IsPlaying = XFALSE;
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].isStoppingPlayback = XFALSE;
    strcpy((char*)ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].playFileName,"");
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].PlayHandle = PPLAY_HANDLE_ILLEGAL;
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].newPlayProgId = XPROGRAM_ID_ILLEGAL;

    XDEBUG_LOW_REPORT_2 (0u, "NoOfUsersOfRB %d is %d", UPPER_16(rbHandle),ReviewBuffer[UPPER_16(rbHandle)].referenceCounter );

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_ALL);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RbIsLegalHandle(_in_ RB_HANDLE            rbHandle){
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbIsLegalHandle")

    if((UPPER_16(rbHandle)>= RB_MAX_HANDLE)||\
        (LOWER_16(rbHandle)>= REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS ))
    {
        return XFALSE;
    }
    return XTRUE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetCatalogHandle(_in_ RB_HANDLE           rbHandle,
                                   _out_ XCATHANDLE        *pCat_handle)
{
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbGetCatalogHandle")

    XSTATUS stat = X_OK;

    if (rbHandle!=RB_HANDLE_ILLEGAL)
    {
        if ((ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle) != XCATHANDLE_ILLEGAL)
        {
            *pCat_handle = (ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle);
        }
        else
        {
            stat = E_CATALOG_NULL_POINTER;
        }
    }
    else
    {
        if (rb_all_items_cat_handle != XCATHANDLE_ILLEGAL)
        {
            *pCat_handle = rb_all_items_cat_handle;
        }
        else
        {
            stat = E_CATALOG_NULL_POINTER;
        }
    }

    return RB_STAT(stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS RB_isActive(_in_ RB_HANDLE          rbHandle,
                            _out_ XBOOL             *val)
{
    XDEBUG_DEFINE_FUNC("RB_isActive")

    XSTATUS         stat = X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XCONNECTION     playXconn=XCONNECTION_INVALID;


    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    *val = XFALSE;

    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat=RB_GetProgram(rbHandle,&prog_id);
        if (stat==X_OK)
            stat=RB_GetPlayXcon(rbHandle,&playXconn);
    }

    if (stat==X_OK && (prog_id!=XPROGRAM_ID_ILLEGAL || playXconn!=XCONNECTION_INVALID))
        *val = XTRUE;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetHandleByIndex( _in_    unsigned int    pvr_index,
                                    _out_   RB_HANDLE       *rbHandle)
/*!<
  \Description: RbGetHandleIndex
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetHandleByIndex")

    *rbHandle = pvr_index;
    return X_OK;
}

// Util


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetTotalDiskSize(    _in_ RB_HANDLE              rbHandle,
                                        _in_ XULONG                 *rbDiskSize)
{
    XDEBUG_DEFINE_FUNC("RB_GetTotalDiskSize")

    XSTATUS         stat = X_OK;
    XSTATUS         rb_lock_stat = X_ERROR;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          play_file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          one_file_name[XFILE_NAME_MAX_LEN]="";
    XUCHAR          full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR          drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
    XULONG          size=0;
    XCATHANDLE      cat_handle;
    XULONG          cat_size = 0;
    int             i = 0;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID     prog_id = XPROGRAM_ID_ILLEGAL;
    XSTATUS         handle_stat = X_ERROR;
    XSTATUS         lock_stat=X_ERROR;
    XUCHAR *rbFiles[REVIEW_BUFFER_MAX_FILES];
    XBOOL is_rb = XFALSE;
    int rbFilesLength = 0;
    int             j = 0;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    *rbDiskSize=0;

    if (stat==X_OK)
    stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

    if (stat==X_OK) {
        stat=CATALOG_GetHandle(&cat_handle);
    }

    if (stat == X_OK) {
        lock_stat = XCATALOG_Lock(cat_handle);
        stat = lock_stat;
    }


    if (stat==X_OK){
        stat=RB_GetProgram(rbHandle, &prog_id);
    }
    if(stat == X_OK && prog_id!=XPROGRAM_ID_ILLEGAL){
    if (stat == X_OK) {
            stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);
          XDEBUG_LOW_REPORT_3(0u,"pro handle %d prog_id %d stat %d",prog_handle, prog_id,stat);
        }

    if (stat==X_OK)
        {
            stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &is_rb);
            XDEBUG_LOW_REPORT_3(0u,"impt pro handle %d prog_id %d is item is RB %d",prog_handle, prog_id, is_rb);
        }


    if(stat == X_OK && is_rb)
    {
        XDEBUG_LOW_REPORT_2(0u,"rbhandle %d program id %d ",rbHandle,prog_id);

        if (stat == X_OK)
        {
            stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
        }

        if (stat == X_OK)
        {
            stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, full_file_name);
        }

        if (stat == X_OK)
              stat = PANEL_GetFileSize (full_file_name, &size);
                    if (stat == X_OK){
                        *rbDiskSize+=size;
                rbFiles[rbFilesLength++] = file_name;
        XDEBUG_LOW_REPORT_3(0u,"rbDiskSize = %d, file name = %s, full file name %s \n",*rbDiskSize,file_name,full_file_name);
                    }
            else
            {
                        stat=X_OK;
                    }
                }
            }
    /*unlock catalog*/
    if (lock_stat == X_OK)
        lock_stat = XCATALOG_Unlock (cat_handle);
    if ((lock_stat!=X_OK)&&(stat==X_OK))
        stat=lock_stat;


        if (stat==X_OK)
            stat=RbGetPlayFileName(rbHandle,play_file_name);

        if (stat == X_OK && strcmp((const char *)play_file_name,"") &&
            strncmp((const char *)play_file_name,(const char *)file_name,XFILE_NAME_MAX_LEN))
        {
    stat = RB_ADDRbDriveLetterToFileName(drive_letter, play_file_name, full_file_name);
    if (stat == X_OK)
      stat = PANEL_GetFileSize (full_file_name, &size);
            if (stat == X_OK){
                *rbDiskSize+=size;
                rbFiles[rbFilesLength++] = play_file_name;
        XDEBUG_LOW_REPORT_2(0u,"rbDiskSize = %d, play file name = %s\n",*rbDiskSize,full_file_name);
            }
            else{
                stat=X_OK;
            }
        }


    /* Set all RB events property E_XCATALOG_PROP_RB_SIZE_COUNTED to XTRUE to allow xquota to filter these events */
    /* if entry has same file name as RB file, size has been counted for and should be marked for
           Xquota to skip. Otherwise, don't mark */
    if (stat==X_OK) {
        stat=CATALOG_GetHandle(&cat_handle);
    }

    if (stat == X_OK) {
        lock_stat = XCATALOG_Lock(cat_handle);
        stat = lock_stat;
    }

    if (stat == X_OK) {
        stat = XCATALOG_GetNumItems(cat_handle, &cat_size);
    }

    for (i=0; i<(int)(cat_size); i++) {

        if (stat == X_OK) {
            handle_stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);
            stat = handle_stat;
        }

        if (stat == X_OK) {
            stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, one_file_name);
        }

        for (j=0; j<rbFilesLength; j++) {
            if (0 == strncmp((char *)one_file_name,(char *)rbFiles[j], XFILE_NAME_MAX_LEN)) {

                if(stat == X_OK) {
                    stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_SIZE_COUNTED, XTRUE);
                }

                XDEBUG_LOW_REPORT_3(0u," E_XCATALOG_PROP_RB_SIZE_COUNTED set for prog_handle = %d, file = %s, rb_file = %s\n",
                    prog_handle, one_file_name, rbFiles[j]);
            }
        }

        if (handle_stat == X_OK) {
            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        }
    }

    /*unlock catalog*/
    if (lock_stat == X_OK)
        lock_stat = XCATALOG_Unlock (cat_handle);
    if ((lock_stat!=X_OK)&&(stat==X_OK))
        stat=lock_stat;

  XDEBUG_LOW_REPORT_1(0u,"total rbDiskSize = %d \n",*rbDiskSize);
    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetProgramExtStartTime (  _in_ XCATHANDLE     cat_handle,
                                            _in_ XPROGHANDLE    prog_handle,
                                            _out_ XDURATION *   ExtTime){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbGetProgramExtStartTime")

    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;

#ifdef RECORD_EXTENSIONS
    XDURATION           start_extension = XDURATION_NULL;
#endif

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat = CATALOG_GetProgStartGuardTime(cat_handle,prog_handle,ExtTime);

#ifdef RECORD_EXTENSIONS
    if (stat == X_OK) {
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME_EXTENSION,(XULONG *)&start_extension);
    }

    if (stat == X_OK) {
        *ExtTime += start_extension;
    }
#endif

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetProgramExtEndTime (    _in_ XCATHANDLE     cat_handle,
                                            _in_ XPROGHANDLE    prog_handle,
                                            _out_ XDURATION *   ExtTime){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbGetProgramExtEndTime")

    XSTATUS             stat = X_OK;
    XSTATUS             cat_lock_stat=X_ERROR;

#ifdef RECORD_EXTENSIONS
    XDURATION           end_extension = XDURATION_NULL;
#endif

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK)
        stat = CATALOG_GetProgStopGuardTime(cat_handle,prog_handle,ExtTime);

#ifdef RECORD_EXTENSIONS
    if (stat == X_OK) {
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_END_TIME_EXTENSION,(XULONG *)&end_extension);
    }

    if (stat == X_OK) {
        *ExtTime += end_extension;
    }
#endif

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_isProgramSplit ( _in_ XCATHANDLE     cat_handle,
                                    _in_ XPROGHANDLE    prog_handle,
                                    _out_ XBOOL         *isProgSplit)
{
    XDEBUG_DEFINE_FUNC("RB_isProgramSplit")

    XSTATUS         stat = X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;
    XSTATUS         rb_lock_stat = X_ERROR;
    XBOOL           isTempPlayedRb=XFALSE;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat == X_OK)
        stat=CATALOG_IsTempPlayedRbItem (cat_handle,prog_handle,&isTempPlayedRb);

    if (stat == X_OK)
        *isProgSplit = isTempPlayedRb;

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbMakeEventLocator(     _in_ XLOCATOR               *pLoc,
                                        _out_ XLOCATOR_EVENT        *pEveLoc){
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbMakeEventLocator")

    XSTATUS             stat = X_OK;
    XBOOL               isValid=XFALSE;
    MW_EVENT_REF        mw_event_ref;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    if (stat==X_OK) {
        TYPE2STR_EAPI_XLOCATOR(pLoc, dest_str);
        XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_ReadEvent. xloc:%s", dest_str);

        stat=XMW_LOCATOR_ReadEvent(pLoc,&isValid,&mw_event_ref);

        XDEBUG_EXTAFTER_3(0u, "XMW_LOCATOR_ReadEvent. status:%d, is_valid:%s, mw_ref:0x%p",
            stat, XBOOL_TO_STRING(isValid), &mw_event_ref);

    }
    if (stat==X_OK) {
        XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_EVENT_Make. is_valid:%s, mw_ref:0x%p", XBOOL_TO_STRING(isValid), &mw_event_ref);

        stat=XMW_LOCATOR_EVENT_Make(isValid,mw_event_ref,pEveLoc);

        TYPE2STR_EAPI_XLOCATOR_EVENT(pEveLoc, dest_str);
        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_Make. status:%d, xloc:%s", stat, dest_str);
    }

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsXconnActive(   _in_ XCONNECTION        xcon,
                                    _out_ XBOOL             *bVal)
{
    XDEBUG_DEFINE_FUNC("RB_IsXconnActive")

    XSTATUS             stat = X_OK;
    XSTATUS             rb_lock_stat = X_ERROR;
    PANEL_XCON_STATUS   eXconStatus=PANEL_XCON_STATUS_UNDEFINED;

    *bVal=XFALSE;

    /* lock the RB module data */
    if (stat == X_OK) {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat==X_OK){
        stat=PANEL_GetXConStatus(xcon,&eXconStatus);
        stat=X_OK;  //In case xconn is released ignore returned err
    }

    if (stat==X_OK)
        switch (eXconStatus){
            case PANEL_XCON_STATUS_CONFIGURING:
            case PANEL_XCON_STATUS_CONFIGURED:
            case PANEL_XCON_STATUS_ACTIVATING :
            case PANEL_XCON_STATUS_ACTIVE:
            case PANEL_XCON_STATUS_STOPPING:
                *bVal=XTRUE;
                break;
            default:
                *bVal=XFALSE;
                break;
        }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetXconType(  _in_ XCONNECTION        xcon,
                                _out_ PANEL_XCON_TYPE   *eXconType){

    XDEBUG_DEFINE_FUNC("RbGetXconType")

    XSTATUS             stat = X_OK;
    XCONNECTION         playXconn=XCONNECTION_INVALID;
    XCONNECTION         recXconn=XCONNECTION_INVALID;
    RB_HANDLE           rbHandle=RB_HANDLE_ILLEGAL;

    *eXconType=PANEL_XCON_TYPE_UNDEFINED;

    if (stat==X_OK){
        stat=PANEL_GetXConType(xcon,eXconType);
        stat=X_OK;      //in case xcon released
    }

    if (*eXconType==PANEL_XCON_TYPE_UNDEFINED)
        stat=RB_FindByXconn(xcon,&rbHandle);
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
        stat=RB_GetPlayXcon(rbHandle,&playXconn);
    if (stat==X_OK && playXconn==xcon)
        *eXconType=PANEL_XCON_TYPE_UPLAY;
    else if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL){
        stat=RB_GetRecordXcon(rbHandle,&recXconn);
        if (stat==X_OK && recXconn==xcon)
            *eXconType=PANEL_XCON_TYPE_RECORD;
    }

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetRecInPreTuneState( _in_    RB_HANDLE       rbHandle,
                                        _out_   RECORD_HANDLE   *rec_handle)
/*!<
  \Description: Check if a current recording is in pretune state
                on the same xconn that the RB.
  \Parameters:
      \- RB_HANDLE : the RB handle of the requested RB.
      \- RECORD_HANDLE : the record handle of this recording.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetRecInPreTuneState")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    XCONNECTION         rb_xcon = XCONNECTION_INVALID;
    XCONNECTION         rec_xcon = XCONNECTION_INVALID;
    RECORD_HANDLE       rec_handles[RECORD_MAX_HANDLES_NUM];
    RECORD_STATE        rec_state = E_RECORD_STATE_UNDEF;
    XULONG              num = 0;
    int                 i = 0;
    XCATHANDLE          cat_handle;

    *rec_handle = RECORD_HANDLE_ILLEGAL;


    if (stat == X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }

    if (stat == X_OK) {
        lock_stat = XCATALOG_Lock(cat_handle);
        stat = lock_stat;
    }

    if (stat == X_OK) {
        stat = RB_GetRecordXcon(rbHandle, &rb_xcon);
    }

    if (stat == X_OK) {
        stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, rec_handles, &num);
    }

    for (i  =0 ; (i < (int)(num)) && (stat == X_OK) ; i++) { /* for each record connection */

        stat = Record_GetXcon(rec_handles[i], &rec_xcon);

        /* the recording is on the same xcon that the RB */
        if ((stat == X_OK) && (rec_xcon == rb_xcon)) {
            /* find if the record is in Pre Tune State */
            stat = Record_GetState(rec_handles[i], &rec_state);
            if (rec_state == E_RECORD_STATE_PRE_TUNE) {
                *rec_handle = rec_handles[i];
                break;
            }
        }
    }

    if (lock_stat == X_OK) {
        lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == X_OK) {
        stat = lock_stat;
    }

    XDEBUG_LOW_REPORT_2(0u,"Find record in pretune record_handle=%d, stat=%d \n",*rec_handle , stat);

    ASSERT_STAT

    return RB_STAT(stat);

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetCurrentSFRB( _in_ RB_HANDLE    rbHandle,
                                 _out_ XPROGRAM_ID  *prog_id){
/*!<
  \Description: Get the xconn type by RB handle -
                not using panel cause the xconn could be already released
  \Parameters:
      \- rbHandle : The RB HANDLE of the RB
      \- isForegroundNeeded : If the current FG is asked for or the current SFRB progid
      \- prog_id : The found prog id.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbGetCurrentSFRB")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    XSTATUS             handle_stat = X_ERROR;
    XCONNECTION         rb_xcon = XCONNECTION_INVALID;
    XCONNECTION         rec_xcon = XCONNECTION_INVALID;
    RECORD_HANDLE       rec_handle_temp = RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE       rec_handle_next = RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE       rec_handles[RECORD_MAX_HANDLES_NUM];
    RECORD_STATE        rec_state_next = E_RECORD_STATE_UNDEF;
    RECORD_STATE        rec_state_temp = E_RECORD_STATE_UNDEF;
    XULONG              num = 0;
    int                 i = 0;
    XBOOL               is_needed = XFALSE;
    XPROGRAM_ID         prog_id_temp = XPROGRAM_ID_ILLEGAL;
    XCATHANDLE          cat_handle;
    XPROGHANDLE         prog_handle_temp = XPROGHANDLE_ILLEGAL;
    int                 rec_priority = 0;

    *prog_id = XPROGRAM_ID_ILLEGAL;
    rec_handle_next = RECORD_HANDLE_ILLEGAL;
    rec_handle_temp = RECORD_HANDLE_ILLEGAL;

    if (stat == X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }

    if (stat == X_OK) {
        lock_stat = XCATALOG_Lock(cat_handle);
        stat = lock_stat;
    }

    if (stat == X_OK) {
        stat = RB_GetRecordXcon(rbHandle, &rb_xcon);
    }

    if (stat == X_OK) {
        stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, rec_handles, &num);
    }

    for (i = 0; (i < (int)(num)) && (stat == X_OK); i++) { /* for each record connection */

        stat = Record_GetXcon(rec_handles[i], &rec_xcon);

        if ((stat == X_OK) && (rec_xcon == rb_xcon)) { /* find the correct recordings on the RB xcon */

            stat = Record_GetProgram(rec_handles[i], &prog_id_temp); /* find the prog_id */

            if (stat == X_OK) {
                handle_stat = XCATALOG_FindById (cat_handle, &prog_handle_temp, prog_id_temp); /* find the prog_handle */
            }

            if ((handle_stat !=X_OK) && (stat == X_OK)) {
                stat = handle_stat;
            }

            if (stat == X_OK) {
                stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle_temp, &is_needed); /* is it a current recording event */
            }

            if (handle_stat == X_OK) {
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle_temp);
            }

            if ((handle_stat != X_OK) && (stat == X_OK)) {
                stat = handle_stat;
            }

            if ((stat == X_OK) && (is_needed == XTRUE) && (rec_handle_temp == RECORD_HANDLE_ILLEGAL) ) {
                /* if it's a FG and the first to be chosen */

                rec_handle_temp = rec_handles[i];

                *prog_id = prog_id_temp;

                stat = Record_GetState(rec_handle_temp, &rec_state_temp);

            } else if ((stat == X_OK) && (is_needed == XTRUE) && (rec_handle_temp != RECORD_HANDLE_ILLEGAL) ) {

                rec_handle_next = rec_handles[i];

                stat = Record_GetState(rec_handle_next, &rec_state_next);

                stat = PSC_RCM_ComparePriority(*prog_id, rec_state_temp,
                                            prog_id_temp, rec_state_next,
                                            &rec_priority);

                XDEBUG_LOW_REPORT_5(0u,"After Comparing prog_id=%d in state=%d and prog_id=%d in state=%d, result =%d , stat=%d\n"
                                , *prog_id, rec_state_temp, prog_id_temp, rec_state_next, rec_priority);

                if ((stat == X_OK) && (rec_priority < 0)) {
                    /* TEMP has a lower priority than NEXT */
                    rec_handle_temp = rec_handle_next;
                    rec_state_temp = rec_state_next;
                    *prog_id = prog_id_temp;
                }
            }
        } /* end rb_xcon == rec_xcon */
    } /* end for */

    if (lock_stat == X_OK) {
        lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == X_OK) {
        stat = lock_stat;
    }

    XDEBUG_LOW_REPORT_2(0u,"prog_id=%d, stat=%d\n", *prog_id, stat);

/*  if ((*prog_id == XPROGRAM_ID_ILLEGAL) && (stat != X_OK) ){
        XDEBUG_LOW_REPORT_0(0u,"WARNING: PROGRAM ID ILLEGAL AND STAT ILLEGAL, INSTABILITY !!!!!!!!!\n");
        XDEBUG_LOW_REPORT_0(0u,"Let the RB continues to stop\n ");
        stat = X_OK
    }*/

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbRecordFindByXcon( _in_  RB_HANDLE     rbHandle,
                                    _in_  XCONNECTION   xcon,
                                    _in_  RECORD_HANDLE prev_rec_handle,
                                    _out_ RECORD_HANDLE * pRec_handle){
    XDEBUG_DEFINE_FUNC("RbRecordFindByXcon")

    XSTATUS         stat=X_OK;/*function status*/
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     rec_prog_id=XPROGRAM_ID_ILLEGAL;
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    RECORD_STATE    recState=E_RECORD_STATE_UNDEF;
    XCONNECTION     recXconn=XCONNECTION_INVALID;
    XULONG          num=0;
    int             i=0;

    *pRec_handle = RECORD_HANDLE_ILLEGAL;

    if ((stat == X_OK) && (rbHandle != RB_HANDLE_ILLEGAL))
        stat = RB_GetProgram(rbHandle, &prog_id);

    if (stat == X_OK) {
        if ((prog_id == XPROGRAM_ID_ILLEGAL) || (prev_rec_handle != RECORD_HANDLE_ILLEGAL)) {
            stat = Record_FindByXcon(xcon, prev_rec_handle, pRec_handle);
        }
        else {
            stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, recHandles, &num);

            if (stat == X_OK) {
                for (i = 0; i < (int)(num); i++) { /* for each record connection */
                    stat = Record_GetXcon(recHandles[i], &recXconn);
                    if ((stat == X_OK) && (xcon == recXconn)) {
                        stat = Record_GetProgram(recHandles[i], &rec_prog_id);
                        if (stat == X_OK)
                            stat = Record_GetState(recHandles[i], &recState);

                        if ((stat == X_OK) && (rec_prog_id == prog_id)) {
                            *pRec_handle = recHandles[i];
                            break;
                        }
                        else if ((stat == X_OK) && (recState == E_RECORD_STATE_BODY)) {
                            *pRec_handle = recHandles[i];
                        }
                        else if ((stat == X_OK) && (*pRec_handle == RECORD_HANDLE_ILLEGAL)) {
                            *pRec_handle = recHandles[i];
                        }
                    }
                } /* for loop */
            } /* if stat */

            if (*pRec_handle == RECORD_HANDLE_ILLEGAL)
                stat = Record_FindByXcon(xcon, prev_rec_handle, pRec_handle);
        }
    }

    XDEBUG_LOW_REPORT_4(0u,"xcon=%d, prev_rec_handle=%d, pRec_handle=%d, stat=%d\n",
                    xcon, prev_rec_handle, *pRec_handle, stat);

    if (stat != RECORD_ERR_NOT_FOUND) {
        ASSERT_STAT
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC int RbGetTimeBeforeSplit(_in_ RB_HANDLE          rbHandle){
    UNUSED_ARG(rbHandle)
    return RB_time_before_split;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindLastRecordByXcon( _in_  RB_HANDLE     rbHandle,
                                        _in_  XCONNECTION   xcon,
                                        _out_ RECORD_HANDLE * pRec_handle){
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFindLastRecordByXcon")

    XSTATUS         stat=X_OK;/*function status*/
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    RECORD_HANDLE   recHandle = RECORD_HANDLE_ILLEGAL;
    RECORD_HANDLE   recHandleNext = RECORD_HANDLE_ILLEGAL;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XULONG          num=0;
    int             i=0;
    XLONG           timeDiff=0;

    *pRec_handle = RECORD_HANDLE_ILLEGAL;

    if (stat==X_OK){
        stat=Record_FindByXcon(xcon,RECORD_HANDLE_ILLEGAL,&recHandle);
        if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}

        *pRec_handle = recHandle;
    }

    if (stat==X_OK && *pRec_handle != RECORD_HANDLE_ILLEGAL){
        stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM,recHandles,&num);
        for (i=0 ; i<(int)num && stat==X_OK ; i++){ /* for each record connection */
            stat=Record_FindByXcon(xcon,recHandle,&recHandleNext);
            if (stat==RECORD_ERR_NOT_FOUND) {XDEBUG_LOW_REPORT_0(0u,"!! RecHandle not found \n");stat=X_OK;}

            if (recHandle != RECORD_HANDLE_ILLEGAL && recHandleNext != RECORD_HANDLE_ILLEGAL){
                stat=RbCompareRecordsByTime(rbHandle, recHandle, recHandleNext,&timeDiff);
                if (stat==X_OK && timeDiff >= 0){
                    *pRec_handle = recHandle;
                }
            }
            else{
                break;
            }
            recHandle = recHandleNext;
            recHandleNext = RECORD_HANDLE_ILLEGAL;
        }
    }

    if (stat==X_OK  && *pRec_handle != RECORD_HANDLE_ILLEGAL)
        stat=Record_GetProgram(*pRec_handle,&prog_id);

    XDEBUG_LOW_REPORT_4(0u,"xcon=%d, pRec_handle=%d, prog_id=%d, stat=%d\n",xcon,*pRec_handle,prog_id,stat);

    return X_OK;    /* Ignore err */
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbIsRecordRB(   _in_ RB_HANDLE          rbHandle,
                                _in_ RECORD_HANDLE      recHandle,
                                _out_ XBOOL             *isRB,
                                _out_ XBOOL             *isSRB){
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbIsRecordSRB")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         handle_stat=X_ERROR;/*program handle status*/
    XSTATUS         lock_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;


    *isSRB=XFALSE;

    if (stat==X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }
    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    if (stat==X_OK)
        stat=Record_GetProgram(recHandle,&prog_id);

    /*find program handle*/
    if (stat==X_OK)
        handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
    if ((handle_stat !=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    if (stat==X_OK)
        stat=CATALOG_IsSaveRequestFromRB(cat_handle,prog_handle,isSRB);
    if (stat==X_OK)
        *isRB=CATALOG_IsReviewBuffer(cat_handle, prog_handle);

    /*free program handle*/
    if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
    if ((handle_stat!=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    XDEBUG_LOW_REPORT_4(0u,"prog_id=%d, isRB=%d, isSRB=%d, stat=%d\n",prog_id,*isRB,*isSRB,stat);

    ASSERT_STAT

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCompareRecordsByTime( _in_ RB_HANDLE          rbHandle,
                                        _in_ RECORD_HANDLE      recHandle1,
                                        _in_ RECORD_HANDLE      recHandle2,
                                        _out_ XLONG             *diff){
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbCompareRecordsByTime")

    XSTATUS         stat=X_OK;/*function status*/
    XSTATUS         handle_stat=X_ERROR;/*program handle status*/
    XSTATUS         lock_stat=X_ERROR;
    XCATHANDLE      cat_handle;
    XPROGHANDLE     prog_handle;
    XPROGRAM_ID     prog_id1=XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     prog_id2=XPROGRAM_ID_ILLEGAL;
    XTIME           time1 = XTIME_NULL;             /*start time*/
    XTIME           time2 = XTIME_NULL;             /*start time*/


    *diff = 0;

    if (stat==X_OK) {
        stat=RbGetCatalogHandle (rbHandle, &cat_handle);
    }
    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    if (stat==X_OK)
        stat=Record_GetProgram(recHandle1,&prog_id1);

    /*find program handle*/
    if (stat==X_OK)
        handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id1);
    if ((handle_stat !=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    /*compare according to scheduled time*/
    if (stat==X_OK){
        time1.milli = 0;
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_START_TIME, &(time1.time));
    }

    /*free program handle*/
    if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
    if ((handle_stat!=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    if (stat==X_OK)
        stat=Record_GetProgram(recHandle2,&prog_id2);

    /*find program handle*/
    if (stat==X_OK)
        handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id2);
    if ((handle_stat !=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    /*compare according to scheduled time*/
    if (stat==X_OK){
        time2.milli = 0;
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_START_TIME, &(time2.time));
    }

    /*free program handle*/
    if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
    if ((handle_stat!=X_OK)&&(stat==X_OK))
        stat=handle_stat;

    if (stat==X_OK && prog_id1!=prog_id2)
        *diff = TDATE_Compare (time1, time2);

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    XDEBUG_LOW_REPORT_4(0u,"prog_id1=%d, prog_id2=%d, diff=%d, stat=%d\n",prog_id1,prog_id2,*diff,stat);

    ASSERT_STAT

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbIsEventsBackToBack(   _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE    prog_handle_1,
                                        _in_ XPROGHANDLE    prog_handle_2,
                                        _out_ XBOOL *       isBackToBack)

{
    XDEBUG_DEFINE_FUNC("RbIsEventsBackToBack")

    XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;     /*programs id's*/
    XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;      /*programs id's*/
    XSTATUS     stat1, stat2 ;
    XTIME       time1 = XTIME_NULL;     /*program start time*/
    XTIME       end_time1 = XTIME_NULL;     /*program start time*/
    XTIME       time2 = XTIME_NULL;     /*program start time*/
    XDURATION   duration1=XDURATION_NULL;
    XLONG       diff = 0;

    *isBackToBack = XFALSE;

    stat1 = XCATALOG_GetPropNumber (cat_handle,
        prog_handle_1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
        prog_handle_2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 != progId2){ /*same program*/
        stat1 = XCATALOG_GetPropNumber (cat_handle, prog_handle_1, E_XCATALOG_PROP_START_TIME,(XULONG *) & (time1.time));
        stat2 = XCATALOG_GetPropNumber (cat_handle, prog_handle_2, E_XCATALOG_PROP_START_TIME,(XULONG *) & (time2.time));

        XDEBUG_ASSERT ((!stat1) && (!stat2));

        stat1 = XCATALOG_GetPropNumber (cat_handle, prog_handle_1, E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *) & duration1);

        XDEBUG_ASSERT ((!stat1) && (!stat2));

        end_time1 = TDATE_Add (time1, (duration1 + REVIEW_BUFFER_BACK_TO_BACK_DIFF));

        diff = TDATE_Diff (time2, end_time1);

        if ( diff<= 0 )
            *isBackToBack = XTRUE;
    }

    XDEBUG_LOW_REPORT_4(0u,"progId1=%d, progId2=%d, diff=%d, stat=%d\n",progId1,progId2,diff,(stat1 && stat2));

    return stat1 && stat2;
}

/*----------------------------------------------------------------------------*/
#ifndef RB_LOCK_DEBUG
PRVFUNC XSTATUS RbLock(void)
#else
PRVFUNC XSTATUS DEBUG_RbLock(char * File,XLONG Line)
#endif
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbLock")

    XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    // obtain a catalog handle
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

#ifdef RB_LOCK_DEBUG
    rb_lock_counter++;
    XDEBUG_HIGH_REPORT_4(0u," ***RB_LOCKED at %s,%d, counter %d, handle %x***, \n", File, Line, rb_lock_counter, X_NDS_OS_Get_Task_Handle());
#endif

    // do the actual lock
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
#ifndef RB_LOCK_DEBUG
PRVFUNC XSTATUS RbUnlock(void)
#else
PRVFUNC XSTATUS DEBUG_RbUnlock(char * File,XLONG Line)
#endif
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC("RbUnlock")

    XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    // obtain a catalog handle
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }


#ifdef RB_LOCK_DEBUG
    rb_lock_counter--;
    XDEBUG_HIGH_REPORT_4(0u," ***RB_UNLOCKED at %s,%d, counter %d, handle %x***, \n",   File, Line, rb_lock_counter, X_NDS_OS_Get_Task_Handle());
#endif

    // do the actual unlock
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDefaultFileName0(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XUCHAR            *fileName){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetDefaultFileName0")

    XSTATUS         stat=X_OK;
#if 0

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        strncpy((char*)fileName,(char*)ReviewBuffer[rbHandle].defaultFileName0,XFILE_NAME_MAX_LEN);
#endif
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDefaultFileName1(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XUCHAR            *fileName){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetDefaultFileName1")

    XSTATUS         stat=X_OK;
#if 0
    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        strncpy((char*)fileName,(char*)ReviewBuffer[rbHandle].defaultFileName1,XFILE_NAME_MAX_LEN);
#endif
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetDefaultFileName2(  _in_ RB_HANDLE          rbHandle,
                                        _out_ XUCHAR            *fileName){
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbGetDefaultFileName2")

    XSTATUS         stat=X_OK;
#if 0
    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        strncpy((char*)fileName,(char*)ReviewBuffer[rbHandle].defaultFileName2,XFILE_NAME_MAX_LEN);
#endif
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbSetStopPlayXconnId(   _in_ RB_HANDLE          rbHandle,
                                        _in_ XCONNID            xconnId){
/*!<
  \Description:  Set the stopPlayRbXconnId property in the RB struct to xconnId
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetStopPlayXconnId")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].stopPlayRbXconnId=xconnId;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_STOP_PLAY_RB_XCON_ID);

    return RB_STAT(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetStopRecordXconnId( _in_ RB_HANDLE          rbHandle,
                                        _in_ XCONNID            xconnId){
/*!<
  \Description: Set the stopRecordRbXconnId property in the RB struct to xconnId
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetStopRecordXconnId")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
        ReviewBuffer[UPPER_16(rbHandle)].stopRecordRbXconnId=xconnId;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_STOP_RECORD_RB_XCON_ID);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RB_SetPropHandleID (_in_ XCATHANDLE     cat_handle,
                                    _in_ XPROGHANDLE    prog_handle,
                                    _in_ XPVR_RB_HANDLE pvrRbHandle)
{
    XDEBUG_DEFINE_FUNC("RbSetPropHandleID")

    XSTATUS         stat=X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;
    XUCHAR          chRB_ID = RB_ID_ILLEGAL;


    // do the actual lock
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        chRB_ID = (XUCHAR)pvrRbHandle;
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_RB_ID, (XULONG)chRB_ID, XTRUE);
    }

    XDEBUG_LOW_REPORT_2(0u,"Set Prog_handle: %d, RB_ID: %d", prog_handle, (XULONG)chRB_ID);

    // do the actual unlock
    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == X_OK) {
        stat = cat_lock_stat;
    }



    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetPvrHandle( _in_ XCATHANDLE         cat_handle,
                                _in_ XPROGHANDLE        prog_handle,
                                _out_ XPVR_RB_HANDLE    *pvrRbHandle)
/*!<
  \Description: Retrieve the Review Buffer XPVR handle
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbGetPvrHandle")

    XSTATUS         stat          = X_OK;
    XSTATUS         cat_lock_stat = X_ERROR;
    XUCHAR          chRB_ID =RB_ID_ILLEGAL;

    *pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;

    if (stat == X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    if (stat == X_OK) {
        stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, &chRB_ID);
        *pvrRbHandle = chRB_ID;
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPropHandleID( _in_ XCATHANDLE         cat_handle,
                                    _in_ XPROGHANDLE        prog_handle,
                                    _out_ XUCHAR            *rbId)

{
    XDEBUG_DEFINE_FUNC("RB_GetPropHandleID")

    XSTATUS     stat          = X_OK;
    XSTATUS     cat_lock_stat = X_ERROR;

    *rbId = RB_ID_ILLEGAL;

    if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    if (stat==X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, (XULONG*)rbId);
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbSize(   _in_ RB_HANDLE          rbHandle,
                                _out_ XDURATION         *rbSize)
{
    XSTATUS stat = X_OK;

    *rbSize = ReviewBuffer[UPPER_16(rbHandle)].rbSize;
    if(*rbSize==0)
       *rbSize=(1000*60*30);

    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbDiskLabel(  _in_ RB_HANDLE          rbHandle,
                                  _out_ XUCHAR          *rbDiskLabel)
{
    XDEBUG_DEFINE_FUNC("RB_GetRbDiskLabel")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    if (stat==X_OK)
        strncpy((char*)rbDiskLabel,(char*)ReviewBuffer[UPPER_16(rbHandle)].rbDiskLabel,XDEVMAN_MAX_UNIQUE_DISK_ID_LEN);
#else
    if (stat==X_OK)
        strncpy((char*)rbDiskLabel,(char*)ReviewBuffer[UPPER_16(rbHandle)].rbDiskLabel,XTV_DISK_LABEL_LENGTH);
#endif
    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbDriveLetter(    _in_ RB_HANDLE          rbHandle,
                                  _out_ XUCHAR          *rbDriveLetter)
{
    XDEBUG_DEFINE_FUNC("RB_GetRbDriveLetter")

  XSTATUS           stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
    {
#ifdef XTVSER_FEATURE_HDD_EXTENDER

        if(ReviewBuffer[UPPER_16(rbHandle)].rbDriveLetter[0] == '\0')
        {
            XDEBUG_LOW_REPORT_0(0u,"!!!!! Warning - using default drive letter..");
            strncpy((char*)rbDriveLetter,"A:\\",XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
        }
        else
#endif
        {
            strncpy((char*)rbDriveLetter,(char*)ReviewBuffer[UPPER_16(rbHandle)].rbDriveLetter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
        }
    }

  return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_ADDRbDriveLetterToFileName( _in_ XUCHAR          *rbDriveLetter,
                                               _in_ XUCHAR          *fileName,
                                               _out_ XUCHAR      *fullPathName)
{
    XDEBUG_DEFINE_FUNC("RB_ADDRbDriveLetterToFileName")

  XSTATUS           stat=X_OK;
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    strncpy((char*)fullPathName, (const char*)rbDriveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
    strcat((char*)fullPathName,(const char*)fileName);
#else
  strncpy((char*)fullPathName,(const char*)fileName,XFILE_NAME_MAX_LEN);
  UNUSED_ARG(*rbDriveLetter)
#endif
  return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetClientProfile(
                        _in_    RB_HANDLE rbHandle,
                        _out_   XPVR_RB_CLIENT_PROFILE *pClientProfile)
{
    XDEBUG_DEFINE_FUNC("RB_GetClientProfile")

    XSTATUS         stat=X_OK;


    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if(stat==X_OK)
    {
        *pClientProfile = ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].ClientProfile;
    }
    XDEBUG_LOW_REPORT_4(0u, "(%d, %d) client_profile:%d stat:%d", UPPER_16(rbHandle), LOWER_16(rbHandle), *pClientProfile, stat );

    return RB_STAT(stat);
}

PRVFUNC void RB_HandleAccessModeChange(_in_    RB_HANDLE rbHandle)
{
    ULONG rec_clients = 0;
    ULONG playback_clients = 0;

    /*Access mode is changed by one of the clients; check if the record is to be stopped if all clients are in
    the playback mode*/
    if(rbHandle!=RB_HANDLE_ILLEGAL)
    {
        RB_CheckClientsonRB(rbHandle, &rec_clients, &playback_clients);

        if(rec_clients == 0)
        {
            RbStopRecord(rbHandle);
        }
    }
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetAccessMode(
                        _in_    RB_HANDLE rbHandle,
                        _out_   XPVR_RB_ACCESS_MODE access_mode)
{
    XDEBUG_DEFINE_FUNC("RB_SetAccessMode")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if(stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].access_mode = access_mode;

        RB_HandleAccessModeChange(rbHandle);
    }
    XDEBUG_LOW_REPORT_4(0u, "(%d, %d) access_mode:%d stat:%d", UPPER_16(rbHandle), LOWER_16(rbHandle), access_mode, stat );


    return RB_STAT(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetClientProfile(
                        _in_    RB_HANDLE rbHandle,
                        _out_   XPVR_RB_CLIENT_PROFILE ClientProfile)
{
    XDEBUG_DEFINE_FUNC("RB_SetClientProfile")

    XSTATUS         stat=X_OK;


    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if(stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].ClientProfile = ClientProfile;
    }
    XDEBUG_LOW_REPORT_4(0u, "(%d, %d) client_profile:%d stat:%d", UPPER_16(rbHandle), LOWER_16(rbHandle), ClientProfile, stat );

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetDiskLabel(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XUCHAR             *diskLabel){
/*!<
  \Description: sets RB disk label
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetDiskLabel")

    XSTATUS         stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    XDEBUG_LOW_REPORT_3 (0u, "rbHandle:%d diskLable:%s", rbHandle, diskLabel, stat );

    if (stat==X_OK)
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        strncpy((char*)ReviewBuffer[UPPER_16(rbHandle)].rbDiskLabel,(char*)diskLabel,XDEVMAN_MAX_UNIQUE_DISK_ID_LEN);
#else
        strncpy((char*)ReviewBuffer[UPPER_16(rbHandle)].rbDiskLabel,(char*)diskLabel,XTV_DISK_LABEL_LENGTH);
#endif
    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_DISK_LABEL);

  return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetDriveLetter(  _in_ RB_HANDLE          rbHandle,
                                 _in_ XUCHAR                *driveLetter){
/*!<
  \Description: sets RB drive letter
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbSetDriveLetter")

  XSTATUS           stat=X_OK;

    if (!RbIsLegalHandle(rbHandle)){
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK){
        strncpy((char*)ReviewBuffer[UPPER_16(rbHandle)].rbDriveLetter,(char*)driveLetter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
    strcat((char*)ReviewBuffer[UPPER_16(rbHandle)].rbDriveLetter,(const char*)"\\");
  }

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle,E_RB_PROP_DRIVE_LETTER);

  return RB_STAT(stat);
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRbSize(    _in_ RB_HANDLE          rbHandle,
                                _in_ XDURATION          rbSize)
/*!<
  \Description: Set the RB Size.
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XSTATUS stat = X_OK;

    ReviewBuffer[UPPER_16(rbHandle)].rbSize = rbSize;

    if (stat == X_OK)
        stat = RbHandlePropChange(rbHandle, E_RB_PROP_SIZE);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetTimer (    _in_ RB_HANDLE          rbHandle,
                            _out_ ALARM_REL **timer)
{
    *timer = &ReviewBuffer[UPPER_16(rbHandle)].timer;

    return RB_STAT(X_OK);
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbSetTimer(RB_HANDLE rb_handle)
/*!<
\Description: Set the timer for another time
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
XDEBUG_DEFINE_FUNC("RbSetTimer")

    ALARM_REL *pTimer;

    XSTATUS stat = X_OK;

    XDEBUG_LOW_REPORT_1(0u,"<RBS> Start. rb_handle=%d\n", rb_handle);

    RbGetTimer(rb_handle, &pTimer);
    ALARM_ClearREL( pTimer);

    if (stat == X_OK) {
        pTimer->milli = (XLONG)ReviewBuffer[UPPER_16(rb_handle)].timerOffset;
        pTimer->timer_proc = RbNotifyTimer;
        pTimer->userdata =  (void *)rb_handle;
        pTimer->repeat = XFALSE; /* NO REPEATS - to avoid message overload if the diskmon operations take long time */
        stat = ALARM_SetREL(pTimer);
        XDEBUG_LOW_REPORT_1(0u,"<RBS> After setting rb alarm stat=%d\n", stat);
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_SendRcmMsg(  _in_  RB_HANDLE             rbHandle,
                                _in_  XNOTIFY_TYPE instruction,
                                _in_  XRECORD_REASON instruction_reason)
{
    XDEBUG_DEFINE_FUNC("RB_SendRcmMsg")

    XSTATUS stat = X_OK;
    XBOOL               isToSendStartMsg=XFALSE;
    PSC_EVENT_DATA      EventData;

    if(RbIsAssociatedWithForeGroundClient(rbHandle) == XTRUE)
    {
        /* store the instruction in the rb structure so that we can use the send saved function */
        if (stat == X_OK){
            stat = RbSetInstructionToSend(rbHandle, instruction, instruction_reason);
        }
        /* if start msg already send - send message immediately */
        if (stat == X_OK) {
            stat=RbGetIsToSendStartMsg(rbHandle,&isToSendStartMsg);
        }
        if ((stat == X_OK) && (isToSendStartMsg == XFALSE)) {
            stat = RbSendSavedInstruction (rbHandle);
        }
        /* in case of an error - reset instruction to none - to avoid sending wrong instruction */
        if (stat != X_OK) {
            RbSetInstructionToSend(rbHandle, E_XNOTIFY_TYPE_UNDEF, E_XREC_ERR_REASON_OK);
        }
        XDEBUG_LOW_REPORT_5(0u,"finished. rbHandle = %d, instruction = %d, reason = %d, isToSendStartMsg = %d. stat = %d \n",
                            rbHandle, instruction, instruction_reason, isToSendStartMsg, stat);
    }
    else
    {
        EventData.rb_data.rb_handle = rbHandle;
        XDEBUG_LOW_REPORT_0 ( 0u , "Sending E_PSC_EVENT_RB_CONFLICT_RAISED");

        XTV_Notify(E_PSC_EVENT_RB_CONFLICT_RAISED,&EventData);
    }
    return stat;
}


PRVFUNC XBOOL RbIsAssociatedWithForeGroundClient( _in_ RB_HANDLE rbHandle)
{
    XDEBUG_DEFINE_FUNC("RbIsAssociatedWithForeGroundClient")

    XBOOL isForeground = XFALSE;
    XULONG rbIndex = 0;
    XULONG instanceIndex = 0;
    int j = 0;

    XDEBUG_LOW_REPORT_1 (0u,"RB handle : %d", rbHandle);

    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0(0u,"!!!!! ERROR - illegal rb handle... \n");
    }
    else
    {
        for(j = 0;j < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS ; j++ )
        {
            if (IS_FOREGROUND_CLIENT(ReviewBuffer[rbHandle].rb_playback_instance[j].ClientProfile)
                && (ReviewBuffer[rbIndex].rb_playback_instance[instanceIndex].isStoppingRB == XFALSE))
            {
                isForeground = XTRUE;
                XDEBUG_LOW_REPORT_2 (0u,"Setting Foreground to XTRUE, j:%d, ClientProfile: %d",
                    j, ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[j].ClientProfile);
                break;
            }
        }
    }
    XDEBUG_LOW_REPORT_1 (0u,"isForeground : %d", isForeground);

    return isForeground;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSendSavedInstruction( _in_ RB_HANDLE          rbHandle)
/*!<
  \Description: Send the RCM instruction stored.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbSendSavedInstruction")

    XSTATUS stat = X_OK;
    XNOTIFY_TYPE        instruction_to_send = E_XNOTIFY_TYPE_UNDEF;
    XRECORD_REASON      instruction_reason = E_XREC_ERR_REASON_OK;
    XCONNECTION    recRbXconn = XCONNECTION_INVALID;
    XLOCATOR destLocator;

    /* obtain instruction to send */
    if (stat == X_OK)
    {
        stat = RBGetInstructionToSend(rbHandle, &instruction_to_send, &instruction_reason);
    }
    /* if there is a valid instruction ready to be sent then send it */
    if ((stat == X_OK) && (instruction_to_send != E_XNOTIFY_TYPE_UNDEF)) {
        stat=RB_GetRecordXcon(rbHandle,&recRbXconn);
        if (stat == X_OK)
        {
            stat=RB_GetDestination(rbHandle, &destLocator);
        }
        if (stat == X_OK)
        {
            stat = XPVR_XCLIENT_NotifyEventByDestination ((XUSHORT)instruction_to_send, recRbXconn, instruction_reason, XCLIENT_ILLEGAL_ID, &destLocator);
        }

        XDEBUG_LOW_REPORT_5(0u,"instruction sent. rbHandle = %d, instruction = %d, reason = %d, recRbXconn = %d. stat = %d \n",
                        rbHandle, instruction_to_send, instruction_reason, recRbXconn, stat);
    }
    /* regardless of status, reset values of instruction*/
    RbSetInstructionToSend(rbHandle, E_XNOTIFY_TYPE_UNDEF, E_XREC_ERR_REASON_OK);

    return RB_STAT(stat);
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBGetInstructionToSend( _in_ RB_HANDLE          rbHandle,
                                _out_ XNOTIFY_TYPE          *pInstuction_to_send,
                                _out_ XRECORD_REASON        *pInstruction_reason)
/*!<
  \Description: Get the RB instruction to be sent.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RBGetInstructionToSend")

    XSTATUS stat = X_OK;

    *pInstuction_to_send = ReviewBuffer[UPPER_16(rbHandle)].instruction_to_send;
    *pInstruction_reason = ReviewBuffer[UPPER_16(rbHandle)].instruction_reason;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetInstructionToSend( _in_ RB_HANDLE          rbHandle,
                                        _in_ XNOTIFY_TYPE       instruction_to_send,
                                        _in_ XRECORD_REASON     instruction_reason)
/*!<
  \Description: Set the RB instruction to be sent.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbSetInstructionToSend")

    XSTATUS stat = X_OK;

    ReviewBuffer[UPPER_16(rbHandle)].instruction_to_send = instruction_to_send;
    if (stat == X_OK) {
        stat = RbHandlePropChange(rbHandle, E_RB_PROP_INSTRUCTION);
    }
    ReviewBuffer[UPPER_16(rbHandle)].instruction_reason = instruction_reason;
    if (stat == X_OK) {
        stat = RbHandlePropChange(rbHandle, E_RB_PROP_INSTRUCTION_REASON);
    }
    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbHandlePropChange( _in_ RB_HANDLE          rbHandle,
                                    _in_ RB_PROPERTY        rbProp)
/*!<
  \Description: Handle review buffer structure property change
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbHandlePropChange")

    XSTATUS         stat=X_OK;

    if (rbProp <= E_RB_PROP_FIRST || rbProp >= E_RB_PROP_LAST)
    {
        ASSERT_ERROR;
    }
    else
    {
        switch (rbProp)
        {
            case E_RB_PROP_ALL:
            case E_RB_PROP_DESTINATION:
            case E_RB_PROP_PVR_RB_HANDLE:
                stat = CATALOG_FilterSort(ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle, XNULL, XNULL);
                stat = CATALOG_FilterSort(ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle, XNULL, XNULL);
                break;
        }
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCancelTempSFRBevents(_in_ RB_HANDLE rbHandle)

/*!<
  \Description: Cancel Temp SFRB that are not finished.
  \Parameters:
      \- rbHandle : the RB Handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbCancelTempSFRBevents")

    XSTATUS         stat = X_OK;
    XSTATUS         handle_stat = X_OK;
    XSTATUS         rb_lock_stat = X_OK;
    XCATHANDLE      cat_handle;
    XCONNECTION     recRbXconn = XCONNECTION_INVALID;
    XCONNECTION     recXconn = XCONNECTION_INVALID;
    XPROGRAM_ID     progId = XPROGRAM_ID_ILLEGAL;
    XPROGHANDLE     prog_handle;
    XBOOL           isSaveReq = XFALSE;
    XBOOL           isTmpSFRB = XFALSE;
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    int             i = 0;
    XULONG          num = 0;

    /* lock the RB module data */
    if (stat == X_OK)
    {
        rb_lock_stat = RbLock ();
        stat = rb_lock_stat;
    }

    if (stat == X_OK)
    {
        stat = RbGetCatalogHandle(rbHandle, &cat_handle);
    }

    if (stat == X_OK)
    {
        stat = RB_GetRecordXcon(rbHandle, &recRbXconn);
    }


    if ((stat==X_OK) && (recRbXconn != XCONNECTION_INVALID))
    {
        stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, recHandles, &num);
    }

    for (i = 0; i<(int)(num) && stat==X_OK ; i++)
    {
        if (stat == X_OK)
            stat = Record_GetXcon(recHandles[i], &recXconn);

        /* check if recording xcon the same as rb recording xcon */
        if ((stat == X_OK) && (recXconn == recRbXconn))
        {
            /* get the progId */
            if (stat == X_OK)
            {
                stat = Record_GetProgram(recHandles[i], &progId);
            }

            /* find program handle */
            if (stat == X_OK)
                handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, progId);

            /*
             * Only handle events which are in the RB's view (a recording in
             * Pre-Tune, for example, is *not* in the RB's view)
             */
            if (stat==XSTATUS_OK && handle_stat==XSTATUS_OK)
            {
                /* is this event a save requested event */
                if (stat == X_OK) {
                    stat = CATALOG_IsSaveRequestFromRBInternal(cat_handle, prog_handle, &isSaveReq);
                }

                if ((stat == X_OK) && (isSaveReq == XTRUE))
                {
                    /* is this event is temp SFRB */
                    if (stat == X_OK) {
                        stat = CATALOG_IsTempSRBInternal(cat_handle, prog_handle, &isTmpSFRB);
                    }

                    /* if it's a temp SFRB, PSC did not receive a FinishProcess, remove the SFRB flag */
                    if (isTmpSFRB == XTRUE)
                    {
                        stat = RB_SetSaveItemFromRBInternal (cat_handle, prog_handle, XFALSE) ;
                        XDEBUG_LOW_REPORT_1(0u,"WARNING !! Event prog Id %d is unSFRB : it's a tempSFRB  \n", progId);
                    }
                }

                handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);

                if (stat == X_OK) {
                    stat = handle_stat;
                }
            }
        }
    }

    /* unlock the RB module data */
    if (rb_lock_stat == X_OK) {
        rb_lock_stat = RbUnlock ();
    }

    ASSERT_STAT

    return RB_STAT(stat);
}

#if 0
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetRBEventToSetToFailed(  _in_ RB_HANDLE          rbHandle,
                                            _in_ XPROGHANDLE        prog_handle,
                                            _in_ XPROGRAM_ID        progId)

/*!<
  \Description: Set the event in the RB that should be set to failed when
                stopping RB and if not resumed meanwhile.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XSTATUS stat = X_OK;
    XCATHANDLE hCatalog;
    XBOOL is_temp;
    XBOOL isTmpSFRB;

    stat = RbGetCatalogHandle(rbHandle, &hCatalog);
    if (stat == X_OK) {
        stat = XCATALOG_GetPropBool(hCatalog, prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);
        if (stat == X_OK) {
            if(is_temp == XTRUE){
                stat = CATALOG_SetPropBooleanInternal(hCatalog,prog_handle,E_XCATALOG_PROP_TEMP,XFALSE,XTRUE);
            }
        }
        if (stat == X_OK) {
            stat = CATALOG_IsTempSRBInternal(hCatalog, prog_handle, &isTmpSFRB);
        }
        if(stat == X_OK){
            if(isTmpSFRB == XTRUE){
                stat = CATALOG_SetTempSRBInternal(hCatalog, prog_handle,XFALSE);
            }
        }
    }

    ReviewBuffer[rbHandle].eventToSetToFailed = progId;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetRBEventToSetToFailed(  _in_ RB_HANDLE          rbHandle,
                                            _in_ XPROGRAM_ID        *progId)

/*!<
  \Description: Get the event in the RB that should be set to failed when
                stopping RB and if not resumed meanwhile.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XSTATUS stat = X_OK;

  if (rbHandle!=RB_HANDLE_ILLEGAL)
      *progId = ReviewBuffer[rbHandle].eventToSetToFailed;
  else
    *progId = XPROGRAM_ID_ILLEGAL;
    /* return X_OK even in the case of RB_HANDLE_ILLEGAL. callers of this function does not expect error */
    return RB_STAT(stat);
}
#endif

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RB_UpdateRbStuctForRecovery(    _in_ RB_HANDLE  rbHandle,
                                                _in_ XDURATION  lastCutPosition,
                                                _in_ XUCHAR* drive_letter)
/*!<
\Description: Set RB params to recovery process
\Parameters:
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occurred
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RB_UpdateRbStuctForRecovery")

    XSTATUS stat = X_OK;
    XLOCATOR dest_locator;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    RbSetLastCutPosition(rbHandle, lastCutPosition);
#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
        XMW_LOCATOR_MakeNull(&dest_locator);
        XMW_LOCATOR_MakeContext(0, &dest_locator);
        XDEBUG_LOW_REPORT_0 (0u, "Resetting RB destination to NULL inside RB_UpdateRbStuctForRecovery" );
#else

    XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", 0);

    XMW_LOCATOR_MakeDecoder (0, &dest_locator);

    TYPE2STR_EAPI_XLOCATOR(&dest_locator, src_str);
    XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeDecoder. xlocator:%s", src_str);

#endif

        RbSetDestination(rbHandle, &dest_locator);

        RbSetDriveLetter(rbHandle, drive_letter);

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
/*this funciton is part of pvr recovery*/
PUBFUNC XSTATUS RB_ClearRbStuct(RB_HANDLE rb_handle)
{
    XDEBUG_DEFINE_FUNC("RB_ClearRbStuct")
    XSTATUS stat = X_OK;

    stat = RbClrRbJob(rb_handle);

XDEBUG_LOW_REPORT_1 (0u, "rb_handle:%d", rb_handle );

    stat = X_OK;

    if(stat == X_OK)
    {
        stat = RbClrRbHandle(rb_handle);
    }

    return RB_STAT(stat);

}

/*----------------------------------------------------------------------------*/
PUBFUNC XBOOL RB_isPrevDelAndCurrentSFRB(   _in_ XCATHANDLE         cat_handle,
                                            _in_ XPROGHANDLE        prog_handle)
/*  \Description: check if the event was previously deleted during ongoing recording and reinitiated again by user.
  \Parameters:
    \- cat_handle - catalog handle for the program .
    \- prog_handle - program handle for the program
  \Returns: XFALSE on condition fails or XTRUE
----------------------------------------------------------------------------*/
{
    XSTATUS stat = X_OK;
    XBOOL is_CutSaveRB= XFALSE,is_del= XFALSE;

    XDEBUG_DEFINE_FUNC("RB_isPrevDelAndCurrentSFRB")


    stat = XCATALOG_GetPropBool (cat_handle,
                                  prog_handle,
                                  E_XCATALOG_PROP_CLIENT_BOOKING_DELETED,
                                  &is_del);
    if(stat==X_OK)
    stat=CATALOG_IsSaveRequestFromRB (cat_handle,prog_handle,&is_CutSaveRB);

    if(is_del && is_CutSaveRB)
    {
        return XTRUE;
    }

    return XFALSE;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbNotifyTimer(ALARM_REL *timer)
/*!<
\Description: Notify function to be called by the timer
\Parameters:
\- timer :
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RbNotifyTimer")
    XMSG        msg;
    RB_HANDLE   rbHandle;

    rbHandle        =   (RB_HANDLE)timer->userdata;
    XDEBUG_LOW_REPORT_1 (0u, "<RBS> Timer callback triggered. rbHandle %d", rbHandle );

    msg.info.l[0] = rbHandle;
    msg.XCLASS = PSC_MSG_CLASS;
    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_RB_TIMER;
    RbSendMessage(&msg);

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RbSetRecordingPvrRbHandle(
                            _in_ RB_HANDLE   rbHandle,
                            _in_ XPVR_RB_HANDLE   rbPvrHandle )
{

    XDEBUG_DEFINE_FUNC("RbSetRecordingPvrRbHandle")

    XSTATUS         stat=X_OK;


    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0 (0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }
    else
    {
        ReviewBuffer[UPPER_16(rbHandle)].rec_pvr_rb_handle = rbPvrHandle;
        XDEBUG_LOW_REPORT_2 (0u, "Updating recording PVR rb handle for RB [%d] to %d", UPPER_16(rbHandle), rbPvrHandle );
    }

    return RB_STAT(stat);
}




/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbSetSrcDestinationPvrRbHandle(
                            _in_ RB_HANDLE   rbHandle,
                            _in_ XLOCATOR *pSrc,
                            _in_ XLOCATOR   *pDestLocator,
                            _in_ XPVR_RB_HANDLE   rbPvrHandle,
                            _in_ XPVR_RB_CLIENT_PROFILE ClientProfile,
                            _in_ XPVR_RB_ACCESS_MODE rb_access_mode)
{

    XDEBUG_DEFINE_FUNC("RbSetSrcDestinationPvrRbHandle")

    XSTATUS         stat=X_OK;
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
    XULONG          decoder_id=0xFFFFFFFF;
#endif


    if (!RbIsLegalHandle(rbHandle))
    {
        XDEBUG_ERROR_0 (0u,"!!!!! ERROR - illegal rb handle... \n");
        stat=RB_ERR_PARAM_ERROR;
    }

    if (stat==X_OK)
    {
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
        stat = XMW_LOCATOR_ReadDecoder(pDestLocator,&decoder_id);

        if (stat==X_OK)
            stat = XMW_LOCATOR_MakeDecoder(decoder_id,&(ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].destination));
#else
        XMW_LOCATOR_Copy(
                &ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].destination,
                pDestLocator );

        //TODO ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].destination = *pDestLocator;

        XDEBUG_LOW_REPORT_3 (0u, "ReviewBuffer rb_playback_instance destination Type:%x tag:%x,context_id:%x",
            pDestLocator->type,
            pDestLocator->type.context.tag,
            pDestLocator->type.context.context_id);

        XDEBUG_LOW_REPORT_0 (0u, "MY_DEBUG=> Inside RbSetDestinationPvrRbHandle assigning decoder");

#endif

    }

    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].pvr_rb_handle = rbPvrHandle;
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].ClientProfile = ClientProfile;
    ReviewBuffer[UPPER_16(rbHandle)].rb_playback_instance[LOWER_16(rbHandle)].access_mode = rb_access_mode;

    XDEBUG_LOW_REPORT_5 (0u, "rbHandle:%x (%d, %d) clientprofile:%d rbPvrHandle:%x",rbHandle, UPPER_16(rbHandle), LOWER_16(rbHandle), ClientProfile, rbPvrHandle );

    if(stat==X_OK)
    {
        stat = CATALOG_FilterSort(ReviewBuffer[UPPER_16(rbHandle)].rb_items_cat_handle, XNULL, XNULL);
    }

    if(stat == X_OK)
    {
        stat = CATALOG_FilterSort(ReviewBuffer[UPPER_16(rbHandle)].rb_cat_handle, XNULL, XNULL);
    }

    if(stat==X_OK)
    {
        ReviewBuffer[UPPER_16(rbHandle)].src = *pSrc;

    }



    return RB_STAT(stat);
}

PRVFUNC void RbConvertHandleToIndex ( _in_ RB_HANDLE rbHandle, _out_ XULONG *pRbIndex, _out_ XULONG *pInstanceIndex )
{
    *pInstanceIndex = 0;
    *pRbIndex = 0;
    *pInstanceIndex = (rbHandle & 0x0000ffff);
    *pRbIndex = ((rbHandle>> 16) & 0x0000ffff);
}

void RbConvertIndexToHandle ( _in_ XULONG RbIndex, _in_ XULONG InstanceIndex, _out_ RB_HANDLE *pRbHandle )
{
    *pRbHandle = 0;
    *pRbHandle = (InstanceIndex & 0x0000ffff)|((RbIndex << 16 )& 0xffff0000);

}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PRVFUNC XSTATUS RbCopyLicenseBlobandSLI(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE src_prog_handle,_in_ XPROGHANDLE dest_prog_handle)
/*----------------------------------------------------------------------------*/
/*  \Description: copy  license blob and sublicense index from the catalog entry of previous entry in RB.
     \Parameters:
     \- cat_handle - catalog handle for the program .
     \- src_prog_handle - program handle for the previous program in RB
     \-dest_prog_handle -program handle for the program to which license blob has to be copied
     \Returns: XFALSE on condition fails or XTRUE
    ----------------------------------------------------------------------------*/

{
        XDEBUG_DEFINE_FUNC("RbCopyLicenseBlobandSLI")

        XSTATUS     ret_stat=X_OK;
        XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
        XCDATA       licenseData;


        licenseData.data = sub_license;
        licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
        ret_stat = XCATALOG_GetPropData(cat_handle,src_prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB, (XDATA*)&licenseData);
        XDEBUG_LOW_REPORT_3( 0u, "SUB_LICENSE_BLOB stat:%d len:%d prog_hdl:%d", ret_stat, licenseData.length,src_prog_handle);

        if(licenseData.length > MAX_DRM_SUB_LICENSE_LEN)
        {
            XDEBUG_LOW_REPORT_0( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
            licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
        }
        if((ret_stat == X_OK)&&(licenseData.length!=0))
        {
            ret_stat = XCATALOG_SetPropData(cat_handle,dest_prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&licenseData);
            XDEBUG_LOW_REPORT_2( 0u, "setting SUBLICENSE INDEX to prog_hdl%d returned stat:%d", dest_prog_handle,ret_stat);
        }
        return ret_stat;
}

#endif

#ifdef XTVSER_FEATURE_METADATA
/* Description : This is to copy the previous event record's audio and subtitle language to current event record's catalog property and Evo-DB.
                 Then only audio languages and subtitle languages will be retained in back to back recording in RB.
   Parameters  : cat_handle - catalog handle for the program
                 src_prog_id - source program id
                 dest_prog_id - destination program id
   Returns : XFALSE on failure case. XTRUE on success case.
*/
PRVFUNC XSTATUS RbCopyAudioSubtitleLanguages( _in_ XCATHANDLE cat_handle, _in_ XPROGRAM_ID src_prog_id, _in_ XPROGRAM_ID dest_prog_id )
{
    XDEBUG_DEFINE_FUNC("RbCopyAudioSubtitleLanguages")

    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE dest_prog_handle = XPROGHANDLE_ILLEGAL;
    RECORD_AUDIO_LANGS audio_langs = {0};
    RECORD_SUBTITLE_LANGS subtitle_langs = {0};
    XDATA xcatalog_data = {0};
    XSTATUS stat = X_OK;

    stat = XCATALOG_FindById(cat_handle,&src_prog_handle,src_prog_id);

    if(X_OK == stat)
    {
        stat = XCATALOG_FindById(cat_handle,&dest_prog_handle,dest_prog_id);
    }

    XDEBUG_LOW_REPORT_5( 0u, "LANGUAGES_COPY stat:%d src_prog_id:%d dest_prog_id:%d src_prog_handle:%d dest_prog_handle:%d", stat, src_prog_id, dest_prog_id, src_prog_handle, dest_prog_handle);

    if(X_OK == stat)
    {
        xcatalog_data.data = (XUCHAR *)&audio_langs;
        xcatalog_data.length = sizeof(RECORD_AUDIO_LANGS);

        stat = XCATALOG_GetPropData(cat_handle,src_prog_handle,E_XCATALOG_PROP_AUDIO_LANGUAGE,(XDATA *)&xcatalog_data);

        if(X_OK == stat)
        {
            stat = XCATALOG_SetPropData(cat_handle,dest_prog_handle,E_XCATALOG_PROP_AUDIO_LANGUAGE,(XCDATA *)&xcatalog_data);

            XDEBUG_LOW_REPORT_1( 0u, "LANGUAGES_COPY audio stat:%d", stat);
        }
    }

    if(X_OK == stat)
    {
        xcatalog_data.data = (XUCHAR *)&subtitle_langs;
        xcatalog_data.length = sizeof(RECORD_SUBTITLE_LANGS);

        stat = XCATALOG_GetPropData(cat_handle,src_prog_handle,E_XCATALOG_PROP_SUBTITLE_LANGUAGE,(XDATA *)&xcatalog_data);

        if(X_OK == stat)
        {
            stat = XCATALOG_SetPropData(cat_handle,dest_prog_handle,E_XCATALOG_PROP_SUBTITLE_LANGUAGE,(XCDATA *)&xcatalog_data);

            XDEBUG_LOW_REPORT_1( 0u, "LANGUAGES_COPY subtitle stat:%d", stat);
        }
    }

    XDEBUG_LOW_REPORT_1( 0u, "LANGUAGES_COPY return stat:%d", stat);

    return stat;
}
#endif /* XTVSER_FEATURE_METADATA */


/*******************DEBUG DISPLAY FUNCITONS****************************/
#ifdef XDEBUG_LEVEL_EAPI_ENABLED

PRVFUNC XSTATUS RbDebugDisplay (ReviewBufferStruct *pRbInstance )   /* ENABLE_RB_SHARING */
{
    XDEBUG_DEFINE_FUNC ("RbDebugDisplay" )

    XSTATUS stat=X_OK;

    XDEBUG_LOW_REPORT_0 (0u, "==================================================================" );
    XDEBUG_LOW_REPORT_0 (0u, "                      RB debug display                            " );
    XDEBUG_LOW_REPORT_0 (0u, "==================================================================" );
    XDEBUG_LOW_REPORT_1 (0u, "Current Recording program     : %d", pRbInstance ->catalogProgId);
    XDEBUG_LOW_REPORT_1 (0u, "No of clients sharing the RB  : %d", pRbInstance ->referenceCounter);
    XDEBUG_LOW_REPORT_0 (0u, "==================================================================" );

    return stat;
}

PUBFUNC void RbDisplayReviewBufferStruct()
{
    XDEBUG_DEFINE_FUNC("RbDisplayReviewBufferStruct")

    XUCHAR          src_str1 [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    int i, j;
    XPROGHANDLE        prog_handle;
    XBOOL display_once = XFALSE;
    XSTATUS stat = X_ERROR;

    XCATHANDLE hCatalog;
    XBOOL is_manual_rec = XFALSE;
    XBOOL is_save_rec = XFALSE;
    XLOCATOR nullLocator;
    XBOOL           is_null_locator = XFALSE;

    XMW_LOCATOR_MakeNull(&nullLocator);

    for(i = 0; i < RB_MAX_HANDLE; i++)
    {
        hCatalog = (ReviewBuffer[i].rb_cat_handle);
#if 0
        if ((hCatalog != XCATHANDLE_ILLEGAL) && (display_once == XFALSE))
        {
            display_once = XTRUE;
            CATALOG_DEBUG_Display(hCatalog, 0, XPROGRAM_ID_ILLEGAL); /* Show full debug every 5 minutes */
        }

        if((ReviewBuffer[i].catalogProgId != XPROGRAM_ID_ILLEGAL))
        {
            XCATALOG_FindById (hCatalog, &prog_handle, ReviewBuffer[i].catalogProgId);
            CATALOG_IsManualRecordingItem(hCatalog, prog_handle, &is_manual_rec);
            CATALOG_IsSaveRequestFromRB(hCatalog, prog_handle, &is_save_rec);
        }

        XDEBUG_LOW_REPORT_3(0u,"[RBDEBUG]ProgId = %d,currently  manually recorded = %d, save req[%d] \n", ReviewBuffer[i].catalogProgId, is_manual_rec, is_save_rec);
#endif
        is_null_locator = XFALSE;

        /*source set to null defines free slot in review buffer array*/
        XMW_LOCATOR_IsSame(
                        &(ReviewBuffer[i].src),
                        &nullLocator,
                        &is_null_locator);

        if(is_null_locator == XFALSE)
        {
        TYPE2STR_EAPI_XLOCATOR (&ReviewBuffer[i].src, src_str1);

        stat = XCATALOG_FindById (hCatalog, &prog_handle, ReviewBuffer[i].catalogProgId);

            XDEBUG_LOW_REPORT_7(0u," [PVRDEBUG]Display RB contentsindex[%d] src[%s] recordxconn:%d, catalogprogid[%d],\
                proghandke[%d], recfilename[%s]\
            referenceCounter[%d]",
            i,
            src_str1,
            ReviewBuffer[i].recordXconn, ReviewBuffer[i].catalogProgId, prog_handle, ReviewBuffer[i].RecFileName,
            ReviewBuffer[i].referenceCounter);

        XDEBUG_LOW_REPORT_4(0u," [PVRDEBUG] stopRBXconnID[%d], stopRecordRbXconnId[%d], rb_cat_handle[%d] \
                    rec_pvr_rb_handle[%d], stat[%d]",
                    ReviewBuffer[i].stopRB_xconnId, ReviewBuffer[i].stopRecordRbXconnId,
            ReviewBuffer[i].rb_cat_handle, ReviewBuffer[i].rec_pvr_rb_handle);

        for(j = 0; j < REVIEW_BUFFER_MAX_NO_OF_RB_CLIENTS;j++)
        {
                XDEBUG_LOW_REPORT_5(0u,"[PVRDEBUG] Playback instances viewingxconn:%d, playhandle[%d], playfilename[%s], client profile[%d], accessmode[%d]",
                ReviewBuffer[i].rb_playback_instance[j].viewingXconn,
                ReviewBuffer[i].rb_playback_instance[j].PlayHandle,
                ReviewBuffer[i].rb_playback_instance[j].playFileName,
                ReviewBuffer[i].rb_playback_instance[j].ClientProfile,
                ReviewBuffer[i].rb_playback_instance[j].access_mode);
            }
        }
    }
}
#endif


