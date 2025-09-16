/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: General utilities that are common to all con types

  ===========================================================================
  VSS file:    $Workfile: PvP_gen.c $    $Revision: 55 $
  VSS last change:    $Author: Rnimrod $    $Date: 8/30/04 1:10p $    $Modtime: 8/30/04 1:10p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_play.h"
#include "pvp_vodplay.h"
#include "pvp_rec.h"
#include "pvp_fsm.h"
#include "pvr_type2str.h"
#include "type2str.h"
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#include "play.h"
#endif
#include "record.h"
#include "pvr.h"
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT)|| defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
#include "apicommon.h"
#endif

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
#include "transcode.h"
#include "pvp_transcode.h"
#endif

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT)|| defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT)|| defined(XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)|| defined(XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
#include "uplayer.h"
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
#include "cstreaming.h"
#endif
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
#include "transfer.h"
#include "pvp_transfer.h"
#endif
#include "live.h"
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
#include "httpplay.h"
#endif

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#include "pplay.h"
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
#include "cs_playtohor_notc.h"
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
#include "playhttp.h"
#include "pvp_playhttp.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "pvp_httpplay.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_review_buffer_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_GEN", PVR)


#define PANEL_MSG_EVENT_MSG_TYPE(msg)       (msg)->info.s[3]


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static PANEL_NotifyFunc *notify_func_array[PANEL_MAX_NOTIFY];       /* Notification functions */

static void *pPanel_sem=NULL;                       /* The panel semaphore handle */

static struct {                                     /* Tuner information */
    PANEL_SIGNAL_STATUS status;
    PANEL_TUNER         tuner;
} signal_info [MAX_TUNERS];

/* Struct for drives handles */
typedef struct XPVR_DRIVE_HANDLE_DATA_ {
    XUCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]; // for searching phLDevice in the XDEVMAN
    XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevice; // for XDEVMAN to know which drive
    XSHORT driveUsageCounter[E_XPVR_DRIVE_USER_LAST]; // how many times each user need the drive.
} XPVR_DRIVE_HANDLE_DATA;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
#define XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES 2
#else
#define XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES 1 //TODO talk with Igor S. about it
#endif

/* Array of drives used, unsorted! (order is transient) */
static XPVR_DRIVE_HANDLE_DATA driveHandles[XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES];

/* The user handles (for using XDEVMAN's API) for representing all the subcomponents/modules that should use drives */
static XDEVMAN_USER_HANDLE phDeviceUser[E_XPVR_DRIVE_USER_LAST];

/* Globals */
PANEL_CON cons[PANEL_MAX_XCONNECTIONS];             /* The connection array */

XTIME     invalid_time;                             /* Variable representing an invalid time */

XDEVMAN_USER_HANDLE pvp_phDeviceUser;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


PUBFUNC void PANEL_HandleInternalLivePositionMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PUBFUNC void PANEL_HandleInternalLiveSpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PRVFUNC XSTATUS PANEL_InitLock(void);

PRVFUNC PANEL_SIGNAL_STATUS PANEL_IsStateTuned(_in_ PANEL_STATE state);

PRVFUNC void PANEL_NotifyEvent (_in_  unsigned short            con_entry,
                                _in_  PANEL_MSG_TYPE        msg_type);

PRVFUNC void PANEL_NotifyUsers (_in_ PANEL_MESSAGE *pMsg);

PRVFUNC void PANEL_HandleInternalConnectMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PRVFUNC void PANEL_HandleInternalRunMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PRVFUNC void PANEL_HandleInternalStopMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PRVFUNC void PANEL_HandleInternalDisconnectMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

PRVFUNC void PANEL_HandleInternalSendEventMsg(_in_ XMSG *pMsg, _in_ XUSHORT con_entry);


#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT)|| defined (XTVSER_FEATURE_CSTREAMING_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT)|| defined(XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
PRVFUNC PLAYER_ERROR_REASON PANEL_ConvertConnectResultToUPErrorCode (XCONN_CONNECT_RESULT connect_result );

PRVFUNC PLAYER_ERROR_REASON PANEL_ConvertRunResultToUPErrorCode (XCONN_RUN_RESULT run_result);

PRVFUNC PLAYER_ERROR_REASON PANEL_ConvertStopResultToUPErrorCode (XCONN_STOP_RESULT stop_result);
#endif

PRVFUNC XRECORD_REASON PANEL_ConvertConnectResult(XCONN_CONNECT_RESULT connect_result);

PRVFUNC XRECORD_REASON PANEL_ConvertRunResult(XCONN_RUN_RESULT run_result);

PRVFUNC XRECORD_REASON PANEL_ConvertStopResult(XCONN_STOP_RESULT stop_result);

PRVFUNC XBOOL PANEL_IsSharingResource(XCONNID con_id_1,XULONG tuner_id1,XLOCATOR *p_src_loc1,
                                      XCONNID con_id_2,XULONG tuner_id2,XLOCATOR *p_src_loc2);

PRVFUNC PANEL_TUNER PANEL_GetTunerByConId(_in_ XCONNID con_id);

PRVFUNC PANEL_XCON_TYPE PANEL_GetXconTypeByConId(_in_ XCONNID con_id);

PRVFUNC unsigned int PANEL_GetTunerIndexByTuner(_in_ PANEL_TUNER tuner);

PRVFUNC XSTATUS PANEL_PowerDeviceInit(void);

PRVFUNC XSTATUS PANEL_PowerDeviceTerm(void);

PRVFUNC void PANEL_MdiCloseFilesCallback(
                        XCONNECTION           connectionHandle,
                        unsigned int          contextMode);
PRVFUNC void PANEL_ConvertUPErrorToSystemError (
                                _in_ XULONG UpErrorCode,
                                _out_ XULONG *pSystemErrorCode );

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
PRVFUNC XSTATUS PANEL_CONN_Notify_Event(_in_ XCONNECTION connection,
                                              _in_ XCONN_EVENT_RESULT event_state);
#endif

#ifdef PANEL_CONFIG_DEBUG_ON
#endif
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
PRVFUNC XSTATUS PVR_GetFusionVfileLocator(_in_  XCONNECTION xconnection,
                _out_ XCONN_EXT_INFO *xconn_ext_info);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC void PANEL_SendMsgInternal(_in_ XMSG *pMsg)
{
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC("PANEL_SendMsgInternal")

    /* no warn.! */
    status = XTV_SendMessage( pMsg );
    XDEBUG_ASSERT( status == X_OK );
    status = status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllocXConEntry(_out_ XUSHORT *pCon_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_AllocXConEntry")
    for ( *pCon_entry=0; (*pCon_entry)<PANEL_MAX_XCONNECTIONS; (*pCon_entry)++)
    {
        if (!cons[*pCon_entry].in_use)
        {
            cons[*pCon_entry].in_use = XTRUE;
            XDEBUG_HIGH_REPORT_1(0u,"allocated xcon entry (%d)", *pCon_entry);
            return X_OK;
        }
    }
    XDEBUG_ERROR_0(0u,"Failed to allocated XCONNECTION ENTRY (all entries in use?)");
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_FreeXConEntry(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_FreeXConEntry")
    XDEBUG_ASSERT(cons[con_entry].in_use);

    memset(&cons[con_entry], 0, sizeof(cons[con_entry]));
    cons[con_entry].in_use = XFALSE;

    XDEBUG_HIGH_REPORT_1(0u,"xcon entry freed (%d)", con_entry);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsInUse(_in_ unsigned short con_entry)
{
    return cons[con_entry].in_use;
}

/*===========================================================================*/
PUBFUNC void PANEL_InitEntry(_in_ unsigned short con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_InitEntry")

    cons[con_entry].xcon                =   XCONNECTION_INVALID;
    cons[con_entry].actual_start_time   =   invalid_time;
    cons[con_entry].actual_end_time     =   invalid_time;
    cons[con_entry].state               =   PANEL_STATE_IDLE;

    if (XSTATUS_OK != XMW_LOCATOR_MakeNull(&(cons[con_entry].src_locator)))
    {
        XDEBUG_FATAL_0(0u, "XMW_LOCATOR_MakeNull() failed");
    }

    cons[con_entry].last_stream_err     = E_REC_ERR_REASON_OKAY;

    cons[con_entry].allow_run           = XFALSE;
    cons[con_entry].allow_release       = XFALSE;
    cons[con_entry].has_been_active     = XFALSE;
    cons[con_entry].has_been_connected  = XFALSE;

    cons[con_entry].meta_context_handle_valid   =   XFALSE;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetEntryByXCon(_in_ XCONNECTION xcon, _out_ XUSHORT* pCon_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetEntryByXCon")
    XUSHORT i;

    for (i=0;i<PANEL_MAX_XCONNECTIONS;i++) {
            if(PANEL_IsInUse(i) && cons[i].xcon==xcon)
            {
                *pCon_entry = i;
                return X_OK;
            }
    }

    XDEBUG_WARNING_1(0u,"Could'nt find entry for xcon (%d)", xcon);
    return XSTATUS_ERROR;
}

/*============================================================================================*/
PUBFUNC XSTATUS PANEL_GetEntryByMetadataXCon (_in_  XCONNECTION metadata_xcon,
                                              _out_ unsigned short *pCon_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetEntryByMetadataXCon")
    XSTATUS status;
    XCONNECTION xcon;

    XDEBUG_EXTBEFORE_1(0u, "XMW_CONN_GetFromTag. MD xcon:%u", metadata_xcon);

    status = XMW_CONN_GetFromTag(metadata_xcon, &xcon);

    XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetFromTag. status:%d, xcon:%u", status, xcon);

    if (status == X_OK)
    {
        return PANEL_GetEntryByXCon(xcon, pCon_entry);
    }

    return status;
}


/*===========================================================================*/
PUBFUNC void PANEL_SetAllowRun(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_SetAllowRun")
    cons[con_entry].allow_run = XTRUE;
    XDEBUG_HIGH_REPORT_0(0u,"set run -> allowed");
}

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsRunAllowed(_in_ XUSHORT con_entry)
{
    return cons[con_entry].allow_run;
}

/*===========================================================================*/
PUBFUNC void PANEL_SetAllowRelease(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_SetAllowRelease")

    cons[con_entry].allow_release = XTRUE;
    XDEBUG_HIGH_REPORT_0(0u,"set release -> allowed");
}

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsReleaseAllowed(_in_ XUSHORT con_entry)
{
    return cons[con_entry].allow_release;
}

/*===========================================================================*/

PUBFUNC unsigned short PANEL_GetSharingXConIndex(_in_ XCONNID con_id,
                                                 _in_ XULONG tuner_id,
                                                 _in_ XLOCATOR *p_src)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetSharingXConIndex")
    XUSHORT con_entry;
    for (con_entry=0;con_entry<PANEL_MAX_XCONNECTIONS;con_entry++)
    {
        /* Make sure that :
           1. The entry contains an xconnection (in use)
           2. The xconnection was not signaled for release
           3. The xconnection shares the resource defined by the con_id
        */
        if (PANEL_IsInUse(con_entry) &&
            !PANEL_IsReleaseAllowed(con_entry) &&
            PANEL_IsSharingResource (con_id,tuner_id,p_src,
                                     cons[con_entry].con_id,
                                     cons[con_entry].Tuner_num,
                                     &(cons[con_entry].src_locator)))
        {
            return con_entry;
        }
    }
    return CON_ENTRY_INVALID;
}


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RunCon(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_RunCon")

    XSTATUS status = X_OK;
    PANEL_XCON_TYPE xcontype;
    xcontype = PANEL_GetXConTypeInternal(con_entry);

    /* Specific code for PLAY and VOD Play - need to set speed & position */
    switch (xcontype) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        case PANEL_XCON_TYPE_PLAY:
#else
        case PANEL_XCON_TYPE_UPLAY:
#endif
        XDEBUG_HIGH_REPORT_1(0u,"Executing pre run calls for play xcon(%d)", cons[con_entry].xcon);
        status = PANEL_PlayPreRunCon(con_entry);
            break;
        case PANEL_XCON_TYPE_VOD_PLAY:
            XDEBUG_HIGH_REPORT_1(0u,"Executing pre run calls for VODPlay xcon(%d)", cons[con_entry].xcon);
            status = PANEL_VODPlayPreRunCon(con_entry);
            break;
        case PANEL_XCON_TYPE_LIVE:
            XDEBUG_HIGH_REPORT_1(0u,"Executing pre run calls for Live xcon(%d)", cons[con_entry].xcon);
            status = PANEL_LivePreRunCon(con_entry);
            break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
        case PANEL_XCON_TYPE_TRANSCODE:
            XDEBUG_HIGH_REPORT_1(0u,"Executing pre run calls for Transcode xcon(%d)", cons[con_entry].xcon);
            status = PANEL_TranscodePreRunCon(con_entry);
            break;

#endif

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
        case PANEL_XCON_TYPE_ABRCONTENT:
            status = PANEL_AbrcontPreRunCon(con_entry);
            break;
#endif


#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
        case PANEL_XCON_TYPE_TRANSFER:
            status = PANEL_TransferPreRunCon(con_entry);
            break;
#endif
        default:
            break;
    }

    if (status == X_OK)
    {
        XDEBUG_EXTBEFORE_1(0u,"XMW_CONN_Run. xcon:%u", cons[con_entry].xcon);

        status = XMW_CONN_Run (cons[con_entry].xcon);

        XDEBUG_EXTAFTER_1(0u,"XMW_CONN_Run. status:%d", status);
    }

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StopCon(_in_ XUSHORT con_entry,
                              _in_ XSTOP_MODE stop_mode)
{
    XDEBUG_DEFINE_FUNC("PANEL_StopCon")
    XSTATUS status = X_OK;
    XULONG  SystemErrorCode=0;
    XDEBUG_EXTBEFORE_1(0u,"XMW_CONN_Stop. xcon:%u", cons[con_entry].xcon);
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
    if(cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)
    {
        PANEL_ConvertUPErrorToSystemError(cons[con_entry].specific.transfer.stop_reason, &SystemErrorCode );
        status = XMW_CONN_StopEx(cons[con_entry].xcon,stop_mode,SystemErrorCode);
    }
    else
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
    if ( cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING )
    {
        PANEL_ConvertUPErrorToSystemError(cons[con_entry].specific.cstreaming.stop_reason, &SystemErrorCode );
        status = XMW_CONN_StopEx(cons[con_entry].xcon,stop_mode,SystemErrorCode);
    }
    else
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
   if (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)
    {
        PANEL_ConvertUPErrorToSystemError(cons[con_entry].specific.playhttp.stop_reason, &SystemErrorCode );
        status = XMW_CONN_StopEx(cons[con_entry].xcon,stop_mode,SystemErrorCode);
    }
   else
#endif
    {
        status = XMW_CONN_Stop (cons[con_entry].xcon, stop_mode);
    }
    XDEBUG_EXTAFTER_1(0u,"XMW_CONN_Stop. status:%d", status);

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_ReleaseCon(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_ReleaseCon")
    XSTATUS status;
    XULONG  SystemErrorCode=0;

    XDEBUG_EXTBEFORE_1(0u,"XMW_CONN_FreeConn. xcon:%u", cons[con_entry].xcon);
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
    if(cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)
    {
        PANEL_ConvertUPErrorToSystemError(cons[con_entry].specific.transfer.stop_reason, &SystemErrorCode );
        status = XMW_CONN_SetXconError(cons[con_entry].xcon,SystemErrorCode);
    }
    #endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
    if(cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)
    {
        PANEL_ConvertUPErrorToSystemError(cons[con_entry].specific.cstreaming.stop_reason, &SystemErrorCode );
        status = XMW_CONN_SetXconError(cons[con_entry].xcon,SystemErrorCode);
    }
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
if (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)
    {
        PANEL_ConvertUPErrorToSystemError(cons[con_entry].specific.playhttp.stop_reason, &SystemErrorCode );
        status = XMW_CONN_SetXconError(cons[con_entry].xcon,SystemErrorCode);
    }
#endif

    status = XMW_CONN_FreeConn (cons[con_entry].xcon);

    XDEBUG_EXTAFTER_1(0u,"XMW_CONN_FreeConn. status:%d", status);
    return status;
}


/*===========================================================================*/
PUBFUNC PANEL_XCON_TYPE PANEL_GetXConTypeInternal (_in_  unsigned short con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXConTypeInternal")
    return cons[con_entry].con_type;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetTunerNumByConnId( _in_ XCONNID con_id, _out_ PANEL_TUNER *pTuner )
{
    XDEBUG_DEFINE_FUNC("PANEL_GetTunerNumByConnId")
    *pTuner = PANEL_GetTunerByConId( con_id );
    return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_InitLock(void)
/*!<
  \Description: Inits the panel's semaphore & Locks (!) - Must call unlock to release the semaphore
  \Parameters:
  \Returns:
      X_OK is succeeded, otherwise if an error has occured during allocation
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_InitLock")
    int portingStatus;

    if (!pPanel_sem)
    {
#ifndef SEM_DEBUG
        portingStatus = X_NDS_OS_CreateSemaphore ( &pPanel_sem, 0 );
#else
        portingStatus = X_NDS_OS_CreateSemaphore ( &pPanel_sem, 0, "PANEL_Sem" );
#endif
        if (XDEBUG_CHECK_ABORT(portingStatus == X_NDS_OS_STATUS_OK))
        {
            XDEBUG_HIGH_REPORT_0(0u,"panel semaphore inited");
            return X_OK;
        }
        else
        {
            XDEBUG_HIGH_REPORT_1(0u,"panel semaphore failed init(%d)", portingStatus);
            return XSTATUS_ERROR;
        }
    }
    else /* we already have an initialized semaphore */
    {
        PANEL_Lock();
        return X_OK;
    }
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Lock(void)
{
    XDEBUG_DEFINE_FUNC("PANEL_Lock")
    int portingStatus;

    portingStatus = X_NDS_OS_RequestSemaphore (pPanel_sem);

    if (XDEBUG_CHECK_ABORT(portingStatus == X_NDS_OS_STATUS_OK))
    {
        return X_OK;
    }
    else
    {
        return X_ERROR;
    }
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Unlock(void)
{
    XDEBUG_DEFINE_FUNC("PANEL_Unlock")
    int portingStatus;

    portingStatus = X_NDS_OS_ReleaseSemaphore (pPanel_sem);

    if (XDEBUG_CHECK_ABORT(portingStatus == X_NDS_OS_STATUS_OK))
    {
        return X_OK;
    }
    else
    {
        return X_ERROR;
    }
}
/*===========================================================================*/
PRVFUNC PANEL_XCON_TYPE PANEL_GetXconTypeByConId(_in_ XCONNID con_id)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXconTypeByConId")
    PANEL_XCON_TYPE type = PANEL_XCON_TYPE_UNDEFINED;

    switch (con_id)
    {
        /* New XCONNID s */

        case E_XCONNID_T1_LIVE1:
        case E_XCONNID_T2_LIVE1:
        case E_XCONNID_T3_LIVE1:
        case E_XCONNID_T4_LIVE1:
        /* We don't make any diffrence between live1 and live2 */
        case E_XCONNID_T1_LIVE2:
        case E_XCONNID_T2_LIVE2:
        case E_XCONNID_T3_LIVE2:
        case E_XCONNID_T4_LIVE2:
            type = PANEL_XCON_TYPE_LIVE;
            break;

        case E_XCONNID_T1_RECORD:
        case E_XCONNID_T2_RECORD:
        case E_XCONNID_T3_RECORD:
        case E_XCONNID_T4_RECORD:
            type = PANEL_XCON_TYPE_RECORD;
            break;
        case E_XCONNID_PLAY1:
        case E_XCONNID_PLAY2:
        case E_XCONNID_ABR_VOD_PLAY:
        /* We don't make a distinction between play1 and play2 */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            type = PANEL_XCON_TYPE_PLAY;
#else
            type = PANEL_XCON_TYPE_UPLAY;
#endif
            break;

        case E_XCONNID_VOD_PLAY1:
        case E_XCONNID_VOD_PLAY2:
            type = PANEL_XCON_TYPE_VOD_PLAY;
            break;

        case E_XCONNID_T1_LIVEHTTP:
        case E_XCONNID_T2_LIVEHTTP:
        case E_XCONNID_T3_LIVEHTTP:
        case E_XCONNID_T4_LIVEHTTP:
        case E_XCONNID_T5_LIVEHTTP:
        case E_XCONNID_T6_LIVEHTTP:
        case E_XCONNID_T7_LIVEHTTP:
        case E_XCONNID_T8_LIVEHTTP:
        case E_XCONNID_T9_LIVEHTTP:
        case E_XCONNID_T10_LIVEHTTP:
        case E_XCONNID_T11_LIVEHTTP:
        case E_XCONNID_T12_LIVEHTTP:
        case E_XCONNID_T13_LIVEHTTP:
        case E_XCONNID_T14_LIVEHTTP:
        case E_XCONNID_T15_LIVEHTTP:
        case E_XCONNID_T16_LIVEHTTP:
            type = PANEL_XCON_TYPE_LIVEHTTP;
            break;
#ifdef FEATURE_USB_CAM
    case E_XCONNID_USB_CAM:
        type = PANEL_XCON_TYPE_USB_CAM_LIVE;
        break;
#endif

        default:
            type = PANEL_XCON_TYPE_UNDEFINED;
            XDEBUG_ASSERT_ZERO("undefined XCONNID");
            break;
    }
    return type;
}

/*===========================================================================*/
PRVFUNC PANEL_TUNER PANEL_GetTunerByConId(_in_ XCONNID con_id)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetTunerByConId")
    PANEL_TUNER tuner = PANEL_TUNER_UNDEFINED;

    switch (con_id)
    {
        /* New XCONNID s */
        case E_XCONNID_T1_LIVE1:
            tuner = PANEL_TUNER_1;
            break;
        case E_XCONNID_T2_LIVE1:
            tuner = PANEL_TUNER_2;
            break;
        case E_XCONNID_T3_LIVE1:
            tuner = PANEL_TUNER_3;
            break;
        case E_XCONNID_T4_LIVE1:
            tuner = PANEL_TUNER_4;
            break;

        case E_XCONNID_T1_LIVE2:
            tuner = PANEL_TUNER_1;
            break;
        case E_XCONNID_T2_LIVE2:
            tuner = PANEL_TUNER_2;
            break;
        case E_XCONNID_T3_LIVE2:
            tuner = PANEL_TUNER_3;
            break;
        case E_XCONNID_T4_LIVE2:
            tuner = PANEL_TUNER_4;
            break;

        case E_XCONNID_T1_RECORD:
            tuner = PANEL_TUNER_1;
            break;
        case E_XCONNID_T2_RECORD:
            tuner = PANEL_TUNER_2;
            break;
        case E_XCONNID_T3_RECORD:
            tuner = PANEL_TUNER_3;
            break;
        case E_XCONNID_T4_RECORD:
            tuner = PANEL_TUNER_4;
            break;

        case E_XCONNID_PLAY1:
            tuner = PANEL_TUNER_UNDEFINED;
            break;

        case E_XCONNID_PLAY2:
            tuner = PANEL_TUNER_UNDEFINED;
            break;
        case E_XCONNID_VOD_PLAY1:
            tuner = PANEL_TUNER_UNDEFINED;
            break;
        case E_XCONNID_VOD_PLAY2:
            tuner = PANEL_TUNER_UNDEFINED;
            break;
        case E_XCONNID_T1_LIVEHTTP:
            tuner = PANEL_TUNER_1;
            break;
        case E_XCONNID_T2_LIVEHTTP:
            tuner = PANEL_TUNER_2;
            break;
        case E_XCONNID_T3_LIVEHTTP:
            tuner = PANEL_TUNER_3;
            break;
        case E_XCONNID_T4_LIVEHTTP:
            tuner = PANEL_TUNER_4;
            break;
        case E_XCONNID_T5_LIVEHTTP:
            tuner = PANEL_TUNER_5;
            break;
        case E_XCONNID_T6_LIVEHTTP:
            tuner = PANEL_TUNER_6;
            break;
        case E_XCONNID_T7_LIVEHTTP:
            tuner = PANEL_TUNER_7;
            break;
        case E_XCONNID_T8_LIVEHTTP:
            tuner = PANEL_TUNER_8;
            break;
        case E_XCONNID_T9_LIVEHTTP:
            tuner = PANEL_TUNER_9;
            break;
        case E_XCONNID_T10_LIVEHTTP:
            tuner = PANEL_TUNER_10;
            break;
        case E_XCONNID_T11_LIVEHTTP:
            tuner = PANEL_TUNER_11;
            break;
        case E_XCONNID_T12_LIVEHTTP:
            tuner = PANEL_TUNER_12;
            break;
        case E_XCONNID_T13_LIVEHTTP:
            tuner = PANEL_TUNER_13;
            break;
        case E_XCONNID_T14_LIVEHTTP:
            tuner = PANEL_TUNER_14;
            break;
        case E_XCONNID_T15_LIVEHTTP:
            tuner = PANEL_TUNER_15;
            break;
        case E_XCONNID_T16_LIVEHTTP:
            tuner = PANEL_TUNER_16;
            break;


        default:
            tuner = PANEL_TUNER_UNDEFINED;
            /* XDEBUG_ASSERT_ZERO("undefined XCONNID"); */
            break;
    }
    return tuner;
}

/*===========================================================================*/
PRVFUNC unsigned int PANEL_GetTunerIndexByTuner(_in_ PANEL_TUNER tuner)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetTunerIndexByTuner")

    unsigned int tuner_index = MAX_TUNERS; /* initialize to an invalid value */

                    /*  In order to be able to "run" over the tuners in a
                        for loop we must start indexing the tuners at 0,
                        and for each tuner increment by one till (MAX_TUNERS-1).
                        The MAX_TUNERS is an invalid index value.
                        Example:
                            for (i=0; i< MAX_TUNERS; i++)
                                signal_info[i].status = "blah...";
                    */
    switch (tuner)
    {
        case PANEL_TUNER_1: /* the first tuner must be index 0 */
            tuner_index = 0;
            break;
        case PANEL_TUNER_2: /* the second tuner must be index 1 */
            tuner_index = 1;
            break;
        case PANEL_TUNER_3: /* the third tuner must be index 2 */
            tuner_index = 2;
            break;
        case PANEL_TUNER_4: /* the forth tuner must be index 3 */
            tuner_index = 3;
            break;

        case PANEL_TUNER_UNDEFINED:
        default:
            tuner_index = MAX_TUNERS; /* an invalid value */
            XDEBUG_ASSERT_ZERO("undefined PANEL_TUNER");
            break;

    }
    return tuner_index;
}

/*===========================================================================*/
PRVFUNC XBOOL PANEL_IsSharingResource(XCONNID con_id_1,XULONG tuner_id1,XLOCATOR *p_src_loc1,
                                      XCONNID con_id_2,XULONG tuner_id2,XLOCATOR *p_src_loc2)
{
    /*  We check here the sharing of a tuner in the two XCONNIDs.
        The purpuse of knowing that is to tell the MW to allow me
        live viewing and recording on the same tuner and not pending me.
        We should return true only if the two con_id's are on the same tuner
        and with diffrent types - one is live and the second one is record,
        (if one is play the tuner will be PANEL_TUNER_UNDEFINED, and return XFALSE anyway),
        otherwise return false.

        - We don't allow sharing of decoder (=TV) -> returns XFALSE.
        - We don't allow viewing with the same tuner on both TV
            e.g. E_XCONNID_T1_LIVE1 and E_XCONNID_T1_LIVE2
            is not allowed -> returns XFALSE.
        - We don't check sharing of file - we asume it's allways
            allowed by deafult (anyway, htis function return XFALSE,
            although it's allowed).
    */

    XDEBUG_DEFINE_FUNC("PANEL_IsSharingResource")
    XBOOL IsSharing = XFALSE;
    XUSHORT tuner_id;
    XUSHORT xconntype1;
    XUSHORT xconntype2;

    tuner_id = PANEL_GetTunerByConId(con_id_1);
    xconntype1 = PANEL_GetXconTypeByConId(con_id_1);
    xconntype2 = PANEL_GetXconTypeByConId(con_id_2);

    XDEBUG_HIGH_REPORT_3(0u,"Tunerid: %d, xconntype1:%d, xconntype2:%d\n",
             tuner_id, xconntype1, xconntype2);

#ifdef ENABLE_TUNER_SHARING_IPCLIENT
     if ( (xconntype1 == PANEL_XCON_TYPE_LIVEHTTP)
         && (xconntype2 == PANEL_XCON_TYPE_LIVEHTTP)
         && (tuner_id != PANEL_TUNER_UNDEFINED)
         && (tuner_id1 == tuner_id2) )
     {
         XDEBUG_HIGH_REPORT_0(0u, "Tuner Sharing between IPClients");
         IsSharing = XTRUE;
         return IsSharing;
     }
#endif

    if ( (tuner_id != PANEL_TUNER_UNDEFINED)
        && (tuner_id1 == tuner_id2)
        && ((xconntype1 != xconntype2)
#ifdef XTVSER_LDAI_TUNER_SHARING
            /* When XTVSER_LDAI_TUNER_SHARING is enabled, multiple recording connections
               can have the same tuner if they are recording services on the same transport
               stream (validated by XMW_LOCATOR_IsSameTransportStream check below) */
            || (xconntype1 == PANEL_XCON_TYPE_RECORD)
#endif
           )
       )
    {
        IsSharing = XTRUE;
    }
    else
    {
        IsSharing = XFALSE;
    }

#ifdef XTVSER_LDAI_TUNER_SHARING
    /* On projects where BDL is allowed to share tuner with LIVE jobs on the same transport
     * stream, if new LIVE on different transport stream is started, then RCM will provide
     * permission to configure new LIVE in parallel to BDL releasing.
     * In this case, PANEL will not yet know that the BDL is releasing which leads to new
     * LIVE incorrectly signalled as sharing with releasing BDL since they have same tuner
     * and different XCONNID. CORE then fails the XCONNECTION since source is not same.
     * To avoid this issue, we also check that the jobs are on same transport stream to
     * determine whether two xconnections are sharing tuner.
     */
    if (IsSharing == XTRUE)
    {
        XLOCATOR_EVENT events[2];

        IsSharing = XFALSE;

        if (XSTATUS_OK != XMW_LOCATOR_EVENT_MakeFromLocator(p_src_loc1, &events[0]))
        {
            XDEBUG_ERROR_0(0u, "XMW_LOCATOR_EVENT_MakeFromLocator failed");
        }
        else if (XSTATUS_OK != XMW_LOCATOR_EVENT_MakeFromLocator(p_src_loc2, &events[1]))
        {
            XDEBUG_ERROR_0(0u, "XMW_LOCATOR_EVENT_MakeFromLocator failed");
        }
        else if (XSTATUS_OK != XMW_LOCATOR_IsSameTransportStream(&events[0], &events[1], &IsSharing))
        {
            XDEBUG_ERROR_0(0u, "XMW_LOCATOR_IsSameTransportStream failed");
        }
        else
        {
            XDEBUG_LOW_REPORT_1(0u, "Tuner sharing %s allowed by same transport stream check",
                                ((IsSharing == XTRUE) ? "" : "NOT"));
        }
    }
#endif /* XTVSER_LDAI_TUNER_SHARING */

    return IsSharing;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_ReceiveMessage ( _in_ XMSG * pMsg)
{
    XDEBUG_DEFINE_FUNC("PANEL_ReceiveMessage")

    XSTATUS             stat = X_OK;
    unsigned short      con_entry;
    PANEL_INTERNAL_MSG  panel_msg_type;

    PANEL_Lock();

    if (PANEL_MSG_CLASS(pMsg) == PSC_MSG_CLASS)
    {
        /* Messages to the Panel come from the panel as PANEL_INTERNAL_MSG... */
        panel_msg_type = (PANEL_INTERNAL_MSG) PANEL_MSG_TYPE(pMsg);

        /* If NOT an alarm, the message includes an Xconnection.     */
        /* The con_entry is needed to handle the message properly. */
        if ((panel_msg_type != PANEL_INTERNAL_MSG_PLAY_ALARM) &&
            (panel_msg_type != PANEL_INTERNAL_MSG_VOD_PLAY_ALARM)
                        && (panel_msg_type != PANEL_INTERNAL_MSG_LIVE_ALARM)
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                        && (panel_msg_type != PANEL_INTERNAL_MSG_TRANSCODE_ALARM)
#endif

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                        && (panel_msg_type != PANEL_INTERNAL_MSG_ABRCONT_PLAY_ALARM)
#endif
                        ) {
            stat = PANEL_GetEntryByXCon(PANEL_MSG_XCON(pMsg), &con_entry);
        }

        if (stat == X_OK)
        {
            switch (panel_msg_type)
            {
            case PANEL_INTERNAL_MSG_48_CONNECT:
                PANEL_HandleInternalConnectMsg(pMsg, con_entry);
                break;

            case PANEL_INTERNAL_MSG_48_RUN:
                PANEL_HandleInternalRunMsg(pMsg, con_entry);
                break;

            case PANEL_INTERNAL_MSG_48_STOP:
                PANEL_HandleInternalStopMsg(pMsg, con_entry);
                break;

            case PANEL_INTERNAL_MSG_48_DISCONNECT:
                PANEL_HandleInternalDisconnectMsg(pMsg, con_entry);
                break;

            case PANEL_INTERNAL_MSG_48_EOF:
                switch (cons[con_entry].con_type) {
                    case PANEL_XCON_TYPE_LIVE:
                        PANEL_HandleInternalLiveEofMsg(pMsg, con_entry);
                        break;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_PLAY:
#else
                    case PANEL_XCON_TYPE_UPLAY:
#endif
                        PANEL_HandleInternalPlayEofMsg(pMsg, con_entry);
                        break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        PANEL_HandleInternalTranscodeEofMsg(pMsg, con_entry);
                        break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        PANEL_HandleInternalTransferEofMsg(pMsg, con_entry);
                        break;
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                    case PANEL_XCON_TYPE_CSTREAMING:
                        PANEL_HandleInternalCstreamingEofMsg(pMsg,con_entry);
                        break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                    case PANEL_XCON_TYPE_PLAYHTTP:
                        PANEL_HandleInternalPlayHttpEofMsg(pMsg,con_entry);
                        break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
                    case PANEL_XCON_TYPE_HTTPPLAY:
                        PANEL_HandleInternalHttpPlayEofMsg(pMsg,con_entry);
                        break;
#endif
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT

                    case PANEL_XCON_TYPE_ABRCONTENT:
                        PANEL_HandleInternalAbrcontEofMsg(pMsg,con_entry);
                        break;
#endif

                    case PANEL_XCON_TYPE_VOD_PLAY:
                        PANEL_HandleInternalVODPlayEofMsg(pMsg, con_entry);
                        break;
                    default:
                        break;
                }
                break;

            case PANEL_INTERNAL_MSG_48_SET_DURATION:
            case PANEL_INTERNAL_MSG_48_GET_DURATION:
            case PANEL_INTERNAL_MSG_48_UNSO_DURATION:
                switch (cons[con_entry].con_type) {
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT

                    case PANEL_XCON_TYPE_ABRCONTENT:
                        PANEL_HandleInternalAbrcontDurationMsg(pMsg,con_entry);
                        break;
#endif
                    default:
                        break;
                }
                break;

            case PANEL_INTERNAL_MSG_48_SET_SPEED:
            case PANEL_INTERNAL_MSG_48_GET_SPEED:
            case PANEL_INTERNAL_MSG_48_UNSO_SPEED:
                switch (cons[con_entry].con_type) {
                    case PANEL_XCON_TYPE_LIVE:
                        PANEL_HandleInternalLiveSpeedMsg(pMsg, con_entry);
                        break;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_PLAY:
#else
                    case PANEL_XCON_TYPE_UPLAY:
#endif
                        PANEL_HandleInternalPlaySpeedMsg(pMsg, con_entry);
                        break;
                    case PANEL_XCON_TYPE_VOD_PLAY:
                        PANEL_HandleInternalVODPlaySpeedMsg(pMsg, con_entry);
                        break;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
                    case PANEL_XCON_TYPE_HTTPPLAY:
                        PANEL_HandleInternalHTTPPlaySpeedMsg(pMsg, con_entry);
                        break;
#endif
                    default:
                        break;
                }
                break;

            case PANEL_INTERNAL_MSG_48_SET_POS:
            case PANEL_INTERNAL_MSG_48_GET_POS:
            case PANEL_INTERNAL_MSG_48_UNSO_POS:
                switch (cons[con_entry].con_type) {

                    case PANEL_XCON_TYPE_LIVE:
                        PANEL_HandleInternalLivePositionMsg(pMsg, con_entry);
                        break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_PLAY:
#else
                    case PANEL_XCON_TYPE_UPLAY:
#endif
                        PANEL_HandleInternalPlayPositionMsg(pMsg, con_entry);
                        break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        PANEL_HandleInternalTranscodePositionMsg(pMsg, con_entry);
                        break;
#endif
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        PANEL_HandleInternalTransferPositionMsg(pMsg, con_entry);
                        break;
#endif
                    case PANEL_XCON_TYPE_VOD_PLAY:
                        PANEL_HandleInternalVODPlayPositionMsg(pMsg, con_entry);
                        break;
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        PANEL_HandleInternalAbrcontPosMsg(pMsg,con_entry);
                        break;
#endif
                    default:
                        break;
                }
                break;

            case PANEL_INTERNAL_MSG_SEND_EVENT_MSG:
                PANEL_HandleInternalSendEventMsg(pMsg, con_entry);
                break;

            case PANEL_INTERNAL_MSG_LIVE_ALARM:
                PANEL_HandleInternalLiveAlarm(pMsg);
                break;

            case PANEL_INTERNAL_MSG_PLAY_ALARM:
                PANEL_HandleInternalPlayAlarm(pMsg);
                break;

            case PANEL_INTERNAL_MSG_VOD_PLAY_ALARM:
                PANEL_HandleInternalVODPlayAlarm(pMsg);
                break;

             case PANEL_INTERNAL_MSG_MDI_CLOSED_FILES:
                PANEL_HandleInternalMdiClosedFile(pMsg, con_entry);
                break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
            case PANEL_INTERNAL_MSG_TRANSCODE_ALARM:
                PANEL_HandleInternalTranscodeAlarm(pMsg);
                break;
#endif

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
            case PANEL_INTERNAL_MSG_ABRCONT_PLAY_ALARM:
                PANEL_HandleInternalAbrcontAlarm(pMsg);
#endif

            default:
                break;
            }
        }
        else
        {
            XDEBUG_ERROR_1(0u,"Got message with an invalid XCON(%d), may be OK", PANEL_MSG_XCON(pMsg));
        }

    }

    PANEL_Unlock();
    return X_OK;
}


/*
** APIS
*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Init(XSYSTEM_MODE_BITMASK mode)
{
    XDEBUG_DEFINE_FUNC("PANEL_Init")

    XUSHORT con_entry;
    XSTATUS status = X_OK;
    unsigned int i;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    static RegCallBkDone=XFALSE;
#endif
    XDEBUG_HIGH_REPORT_0(0u,"Starting panel init");

    /* Init our semaphore & LOCK it*/
    status = PANEL_InitLock();

    switch(mode)
    {

      case SYSTEM_MODE_LIVE_ONLY:

        if (status == X_OK)
        {
            /* Initialize the invalid time marker */
            invalid_time.milli = 0;
            invalid_time.time  = 0;

            /* Sanity checks for enum ranges */
        //            XDEBUG_ASSERT(E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_INTERNAL_RANGE_START > PANEL_MSG_LAST);

            /* Init the cons array */
            for (con_entry=0;con_entry<PANEL_MAX_XCONNECTIONS;con_entry++)  {
                memset(&cons[con_entry], 0, sizeof(cons[con_entry]));
                cons[con_entry].in_use = XFALSE;
            }

            /* Init the notification clients array */
            for (con_entry=0; con_entry<PANEL_MAX_NOTIFY; con_entry++) {
                notify_func_array[con_entry] = NULL;
            }

            /* Init the tuner info */
            switch( MAX_TUNERS )
            {
            case 4:
                signal_info[PANEL_GetTunerIndexByTuner(PANEL_TUNER_4)].tuner = PANEL_TUNER_4; //index: 3
            case 3:
                signal_info[PANEL_GetTunerIndexByTuner(PANEL_TUNER_3)].tuner = PANEL_TUNER_3; //index: 2
                /* don't break!!! */
            case 2:
                signal_info[PANEL_GetTunerIndexByTuner(PANEL_TUNER_2)].tuner = PANEL_TUNER_2; //index: 1
                signal_info[PANEL_GetTunerIndexByTuner(PANEL_TUNER_1)].tuner = PANEL_TUNER_1; //index: 0
                break;
            default:
                signal_info[PANEL_GetTunerIndexByTuner(PANEL_TUNER_1)].tuner = PANEL_TUNER_1; //index: 0

                XDEBUG_HIGH_REPORT_0(0u,"( MAX_TUNERS != 2 ) && ( MAX_TUNERS != 4 ) && && ( MAX_TUNERS != 3 )");


                break;
            }

            for (i=0; i< MAX_TUNERS; i++)
            {
                signal_info[i].status = PANEL_SIGNAL_STATUS_LOST;
            }

        }


        XDEBUG_LOW_REPORT_1(0u,"panel init done in DIGIBOX mode. status(%d)", status);
    break;

    case SYSTEM_MODE_FULL_PVR:

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    if (RegCallBkDone==XFALSE){
#endif
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    /* Register callback function to metadata */
    if (status==X_OK) {
        status=MetaSrvRegRecStartData(PANEL_StoreStartRecordDataInterruption,
                                      PANEL_PlayReachedMetadataPosition,
                                      PSC_APP_ID); /* do not change this value without
                                                        consulting Metadata group */
    }
    if (status==X_OK) {
        status=MetaSrvRegRecStartData(PANEL_StoreStartRecordDataEvent,
                                      PANEL_PlayReachedMetadataPosition,
                                      PSC_REVIEW_BUFFER_ID); /* do not change this
                                                            value without consulting
                                                            Metadata group */
    }
    if (status==X_OK) {
        status=MetaSrvRegRecStartData(PANEL_StoreStartRecordDataEvent,
                                      PANEL_PlayReachedMetadataPosition,
                                      PSC_CONTENT_INFO); /* do not change this
                                                            value without consulting
                                                            Metadata group */
    }
    if (status==X_OK) {
        status=MetaSrvRegRecStartData(PANEL_StoreStartRecordDataEvent,
                                      PANEL_PlayReachedMetadataPosition,
                                      PSC_PR_INFO); /* do not change this
                                                          value without consulting
                                                          Metadata group */
    }
    if (status==X_OK) {
        status=MetaSrvRegRecStartData(PANEL_StoreStartRecordDataEvent,
                                      PANEL_PlayReachedMetadataPosition,
                                      PSC_FP_INFO); /* do not change this
                                                          value without consulting
                                                          Metadata group */
    }
#endif
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    }
#endif
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    if(status==X_OK)
    {
        status = MetaSrvRegFilesClosedNotify(
                        PANEL_MdiCloseFilesCallback,
                        META_SRV_RECORD_MODE );
        #ifdef XTVSER_FEATURE_SAFE_REMOVAL
        RegCallBkDone = XTRUE;
                #endif
        XDEBUG_LOW_REPORT_1 (0u,"registered callback with MDI status:%d", status);
    }
#endif

    XDEVMAN_AddDevicesUser((XCHAR *)"PVR_PANEL", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &pvp_phDeviceUser);
    XDEBUG_LOW_REPORT_1(0u,"Added user PVR_PANEL to XDEVMAN, pvp_phDeviceUser=%d",pvp_phDeviceUser);

    PANEL_PowerDeviceInit();

    XDEBUG_ASSERT(status == X_OK);
            XDEBUG_LOW_REPORT_1(0u,"panel init done in PVR mode. status(%d)", status);


    break;

    default:
    break;
    }


            PANEL_Unlock();

    return (status);
}

/*=========================================================================*/
PUBFUNC XSTATUS PANEL_Shut(void)
{
    XDEBUG_DEFINE_FUNC("PANEL_Shut")
    XSTATUS status = X_OK;

    PANEL_PowerDeviceTerm();

    /* Currently nothing to be done */
    XDEBUG_HIGH_REPORT_1(0u,"panel shut done. status(%d)", status);
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXConStatus(_in_ XCONNECTION xcon,
                                    _out_ PANEL_XCON_STATUS *pXcon_status)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXConStatus")

    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    *pXcon_status = PANEL_XCON_STATUS_UNDEFINED;

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        switch (cons[con_entry].state)
        {
            case PANEL_STATE_IDLE:
                XDEBUG_ASSERT_ZERO("Unexpected case");
                *pXcon_status = PANEL_XCON_STATUS_UNDEFINED;
                status = XSTATUS_ERROR;
                break;

            case PANEL_STATE_CONNECTING:
                *pXcon_status = PANEL_XCON_STATUS_CONFIGURING;
                break;

            case PANEL_STATE_SUSPENDED_CONFIGURE:
                if (cons[con_entry].has_been_active)
                {
                    *pXcon_status = PANEL_XCON_STATUS_ACTIVE;
                }
                else if (cons[con_entry].has_been_connected)
                {
                    if (PANEL_IsRunAllowed(con_entry))
                    {
                        *pXcon_status = PANEL_XCON_STATUS_ACTIVATING;
                    }
                    else
                    {
                        *pXcon_status = PANEL_XCON_STATUS_CONFIGURED;
                    }
                }
                else
                {
                    *pXcon_status = PANEL_XCON_STATUS_CONFIGURING;
                }
                break;

            case PANEL_STATE_RESETING:/* "reset" same as suspended run */
            case PANEL_STATE_SUSPENDED_RUN:
                if (cons[con_entry].has_been_active)
                {
                    *pXcon_status = PANEL_XCON_STATUS_ACTIVE;
                }
                else
                {
                    *pXcon_status = PANEL_XCON_STATUS_ACTIVATING;
                }
                break;

            case PANEL_STATE_PENDING:
                *pXcon_status = PANEL_XCON_STATUS_CONFIGURING;
                break;

            case PANEL_STATE_CONNECTED:
                if (cons[con_entry].has_been_active)
                {
                    *pXcon_status = PANEL_XCON_STATUS_ACTIVE;
                }
                else
                {
                    *pXcon_status = PANEL_XCON_STATUS_CONFIGURED;
                }
                break;

            case PANEL_STATE_ACTIVATING:
                if (cons[con_entry].has_been_active)
                {
                    *pXcon_status = PANEL_XCON_STATUS_ACTIVE;
                }
                else
                {
                    *pXcon_status = PANEL_XCON_STATUS_ACTIVATING;
                }
                break;

            case PANEL_STATE_ACTIVE:
                *pXcon_status = PANEL_XCON_STATUS_ACTIVE;
                break;

            case PANEL_STATE_STOPPING:
                *pXcon_status = PANEL_XCON_STATUS_STOPPING;
                break;

            case PANEL_STATE_WAIT_USER_RELEASE:
                *pXcon_status = PANEL_XCON_STATUS_STOPPED;
                break;

            case PANEL_STATE_DISCONNECTING:
                *pXcon_status = PANEL_XCON_STATUS_RELEASING;
                break;
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
            case PANEL_STATE_RECONFIGURE:
                /*Check what should be the exact state required*/
                *pXcon_status = PANEL_XCON_STATUS_ACTIVATING;
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

            default:
                status = XSTATUS_ERROR;
                XDEBUG_ASSERT_ZERO("Unknown state");
                break;
        }
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_2(0u,"API ret xcon_state(%s) status(%d)",
        TYPE2STR_PanelXconStatus(*pXcon_status), status);

    PANEL_Unlock();

    return status;

}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
/*===========================================================================*/
/*PANEL_IsLiveXconReUsable
    Checks whether the Xcon can be used to start another live on it */
/*===========================================================================*/

PUBFUNC XBOOL PANEL_IsLiveXconReUsable(_in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC("PANEL_IsLiveXconReUsable")

    unsigned short con_entry;
    XSTATUS status;
    XBOOL rtn = XFALSE;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if(status == X_OK)
    {
        if(cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)
        {
            XDEBUG_HIGH_REPORT_1(0u,"State %s", PANEL_STATE_2_STR(cons[con_entry].state));
            /* In PANEL_STATE_WAIT_USER_RELEASE state
            we can check last_stream_err to find out whether the connection has been stop by an error or not
            But it may not be relaiable since we donot reset last stream error as every thing become ok*/
            switch (cons[con_entry].state)
            {
                case PANEL_STATE_ACTIVATING:
                case PANEL_STATE_ACTIVE:
                case PANEL_STATE_CONNECTED:
                case PANEL_STATE_SUSPENDED_CONFIGURE:
                case PANEL_STATE_STOPPING:
                case PANEL_STATE_RESETING:
                case PANEL_STATE_SUSPENDED_RUN:
                    rtn = XTRUE;
                    break;

                case PANEL_STATE_IDLE:
                case PANEL_STATE_CONNECTING:
                case PANEL_STATE_DISCONNECTING:
                case PANEL_STATE_PENDING:
                case PANEL_STATE_WAIT_USER_RELEASE:
                default:
                        rtn = XFALSE;
                        break;
            }
        }
        else
        {
            XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
        }
    }

    PANEL_Unlock();

    XDEBUG_HIGH_REPORT_1(0u,"API ret (%d)",rtn);

    return rtn;

}

#endif

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXconByConId(_in_  XCONNID      con_id,
                                     _out_ XCONNECTION  *pXcon_active,
                                     _out_ XCONNECTION  *pXcon_pending)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXconByConId")

    unsigned short con_entry;
    unsigned short active_entry;
    unsigned short pending_entry;
    unsigned short temp_entry;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call con_id(%s)", TYPE2STR_XConnID(con_id) );

    active_entry  = CON_ENTRY_INVALID;
    pending_entry = CON_ENTRY_INVALID;

    /* Loop through the xconnection and find the ones that have the same con_id */

    for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
    {
        if (PANEL_IsInUse(con_entry) && (con_id == cons[con_entry].con_id))
        {
            if (active_entry == CON_ENTRY_INVALID)
            {
                active_entry = con_entry;
            }
            else if (XDEBUG_CHECK1(pending_entry == XCONNECTION_INVALID))
            {
                pending_entry = con_entry;
            }
        }
    }

    /* This code does it's best to make sure that we didn't switch between the active and
       pending */

    if (active_entry != CON_ENTRY_INVALID && pending_entry != CON_ENTRY_INVALID)
    {
        if (cons[active_entry].state == PANEL_STATE_PENDING ||
            cons[pending_entry].has_been_connected)
        {
            /* swap active_entry <--> pending_entry */
            temp_entry = active_entry;
            active_entry = pending_entry;
            pending_entry = temp_entry;
        }
    }

    /* Set the corrosponding returned XCONNECTIONS values */

    if (active_entry != CON_ENTRY_INVALID)
    {
        *pXcon_active  = cons[active_entry].xcon;
    }
    else
    {
        *pXcon_active  = XCONNECTION_INVALID;
    }

    if (pending_entry != CON_ENTRY_INVALID)
    {
        *pXcon_pending = cons[pending_entry].xcon;
    }
    else
    {
        *pXcon_pending = XCONNECTION_INVALID;
    }

    XDEBUG_HIGH_REPORT_3(0u,"API ret active(%d) pending(%d) status(%d)",
        *pXcon_active, *pXcon_pending, X_OK);

    PANEL_Unlock();

    return X_OK;
}



/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetConIdByXcon(_in_  XCONNECTION  xcon,
                                        _out_ XCONNID   *pCon_id)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetConIdByXcon")
    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    *pCon_id = E_XCONNID_UNDEF;     /* Invalid con id */

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        *pCon_id = cons[con_entry].con_id;
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_2(0u,"API ret  con_id(%s) status(%d)",
                    TYPE2STR_XConnID(*pCon_id), status);

    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AddNotifyClient (_in_  PANEL_NotifyFunc *func)
{
    XDEBUG_DEFINE_FUNC("PANEL_AddNotifyClient")

    XSTATUS status = XSTATUS_ERROR;
    XBOOL found = XFALSE;
    unsigned short i;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call client_func(%x)", func);

    /* Add the function at the next available space */
    for (i=0; i<PANEL_MAX_NOTIFY && !found; i++)
    {
        if (notify_func_array[i] == NULL)
        {
            notify_func_array[i] = func;
            found = XTRUE;
            status = X_OK;
        }
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

    PANEL_Unlock();
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllowRun(_in_  XCONNECTION     xcon)
{
    XDEBUG_DEFINE_FUNC("PANEL_AllowRun")

    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        PANEL_Fsm(con_entry, PANEL_EVENT_USER_ALLOW_RUN, 0);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Stop(_in_  XCONNECTION    xcon,
                           _in_  XSTOP_MODE   stop_mode)
{
    XDEBUG_DEFINE_FUNC("PANEL_Stop")

    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_2(0u,"API call xcon(%d) stop_mode(%d)", xcon, stop_mode);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        /* Save the stop mode so down the road when the stop is actually requested from
           48, we'll know which stop mode to use */
        cons[con_entry].stop_mode = stop_mode;

        PANEL_Fsm(con_entry, PANEL_EVENT_USER_STOP, 0);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

    PANEL_Unlock();

    return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllowRelease(_in_  XCONNECTION    xcon)
{
    XDEBUG_DEFINE_FUNC("PANEL_AllowRelease")

    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        PANEL_Fsm(con_entry, PANEL_EVENT_USER_ALLOW_RELEASE, 0);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

    PANEL_Unlock();

    return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXConsByType(_in_  PANEL_XCON_TYPE xcon_type,
                                     _in_  unsigned short  max_array_size,
                                     _out_ XCONNECTION    *pXcon_array,
                                     _out_ unsigned short *pReturned_array_size)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXConsByType")

    unsigned short con_entry;
    XSTATUS         status = X_OK;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_2(0u,"API call type(%s) max_array_size(%d)",
                    TYPE2STR_PanelXconType(xcon_type), max_array_size);

    *pReturned_array_size = 0;

    for (con_entry=0;
         con_entry< PANEL_MAX_XCONNECTIONS;
         con_entry++)
    {
         if (PANEL_IsInUse(con_entry) && PANEL_GetXConTypeInternal(con_entry) == xcon_type)
         {
             if (*pReturned_array_size < max_array_size)
             {
                pXcon_array[*pReturned_array_size] = cons[con_entry].xcon;
                (*pReturned_array_size)++;
             }
             else
             {
                 status = XSTATUS_ERROR;
             }
         }
    }

#ifdef PANEL_CONFIG_DEBUG_ON
    {
        int i;
        for (i=0; i< *pReturned_array_size; i++)
        {
            XDEBUG_HIGH_REPORT_2(0u,"returning xcon%d(%d)",i, pXcon_array[i]);
        }

    }
#endif

    XDEBUG_HIGH_REPORT_2(0u,"API ret ret_array_size(%d) status(%d)",(*pReturned_array_size), status);


    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXConType (_in_  XCONNECTION      xcon,
                                   _out_ PANEL_XCON_TYPE *pXcon_type)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXConType")

    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon, &con_entry);

    if (status == X_OK)
    {
        *pXcon_type = PANEL_GetXConTypeInternal(con_entry);
    }
    else
    {
        *pXcon_type = PANEL_XCON_TYPE_UNDEFINED;
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_2(0u,"API ret type(%s) status(%d)",
                    TYPE2STR_PanelXconType(*pXcon_type), status);

    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetSignalStatus(_in_  PANEL_TUNER tuner,
                                      _out_ PANEL_SIGNAL_STATUS *pSignal_status)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetSignalStatus")

    unsigned short i;
    XSTATUS status = XSTATUS_ERROR;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call tuner(%s)", TYPE2STR_PanelTuner(tuner));

    *pSignal_status = PANEL_SIGNAL_STATUS_UNDEFINED;

    for (i=0; i<MAX_TUNERS; i++)
    {
        if (signal_info[i].tuner == tuner)
        {
            *pSignal_status = signal_info[i].status;
            status = X_OK;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"API ret sig_status(%s) status(%d)", TYPE2STR_PanelSignalStatus(*pSignal_status), status);

    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsTunerUsed(_in_  PANEL_TUNER tuner)
{
    XDEBUG_DEFINE_FUNC("PANEL_IsTunerUsed")

    unsigned short con_entry;
    PANEL_TUNER entry_tuner;
    XBOOL   is_tuner_used;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call tuner(%s)", TYPE2STR_PanelTuner(tuner));
    is_tuner_used = XFALSE;

    for( con_entry = 0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++ )
    {
        if( PANEL_IsInUse( con_entry ) )
        {
            /* find the tuner_index of this con_entry */
            entry_tuner = PANEL_GetTunerByConId( cons[ con_entry ].con_id );
            if( PANEL_TUNER_UNDEFINED == entry_tuner )
            {
                continue;
            }
            if( tuner != entry_tuner )
            {
                continue;
            }
            switch (PANEL_IsStateTuned(cons[con_entry].state))
            {
            case PANEL_SIGNAL_STATUS_GAINED:
            case PANEL_SIGNAL_STATUS_LOST:
                is_tuner_used = XTRUE;
                break;
            case PANEL_SIGNAL_STATUS_UNDEFINED:
                break;
            default:
                break;
            }
        }
        if( XTRUE == is_tuner_used )
        {
            break;
        }
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret pIs_tuner_used(%s)", is_tuner_used ? "XTRUE" : "XFALSE");

    PANEL_Unlock();

    return is_tuner_used;
}
/*
** API's that are Pass through to 48
*/


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXconMWInfo (_in_  XCONNECTION       xcon,
                                     _out_ MW_XCONN_INFO    *pMw_xconn_info)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetXconMWInfo")

    unsigned short dummy;
    XSTATUS status;

    PANEL_Lock();

    status = PANEL_GetEntryByXCon(xcon, &dummy);

    if (status == X_OK)
    {
        XDEBUG_EXTBEFORE_1(0u, "XMW_CONN_GetMWInfo. xcon:%u", xcon);

        status = XMW_CONN_GetMWInfo (xcon, pMw_xconn_info);

        XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetMWInfo. status:%d, mw_info:0x%p", status, pMw_xconn_info);
    }
    else
    {
        memset(pMw_xconn_info, 0, sizeof (*pMw_xconn_info));
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetStreamComponentInfo (_in_  XCONNECTION xcon,
                                        _in_  MW_STREAM_COMPONENT_REF   *component_ref,
                                        _out_ XBOOL *pIs_running,
                                        _out_ MW_STREAM_COMPONENT_DATA  *pComponent_data)
{
    XDEBUG_DEFINE_FUNC("PANEL_GetStreamComponentInfo")

    unsigned short dummy;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon, &dummy);

    if (status == X_OK)
    {
        XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_QueryStreamComponent. xcon:%u, component_ref:0x%p",
            xcon, component_ref);

        status = XMW_CONN_QueryStreamComponent (xcon,
                                        component_ref,
                                        pIs_running,
                                        pComponent_data);
        XDEBUG_EXTAFTER_3(0u, "XMW_CONN_QueryStreamComponent. status:%d, is_running:%s, component_data:0x%p",
            status, XBOOL_TO_STRING(*pIs_running), pComponent_data);
    }
    else
    {
        memset(pComponent_data, 0, sizeof (*pComponent_data));
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d)", status);

    PANEL_Unlock();

    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllowMWStop ( _in_ XCONNECTION xcon,  _in_ XBOOL is_stop_allowed)
{
    XDEBUG_DEFINE_FUNC("PANEL_AllowMWStop")

    unsigned short dummy;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_2(0u,"API call xcon(%d) allowStop(%s)", xcon,
                    TYPE2STR_XBOOL(is_stop_allowed));

    status = PANEL_GetEntryByXCon(xcon, &dummy);

    if (status == X_OK)
    {
        XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_AllowMWStop. xcon:%u, is_stop_allowed:%s",
            xcon, XBOOL_TO_STRING(is_stop_allowed));

        status = XMW_CONN_AllowMWStop (xcon, is_stop_allowed);

        XDEBUG_EXTAFTER_1(0u, "XMW_CONN_AllowMWStop. status:%d", status);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d) ", status);

    PANEL_Unlock();

    return status;
}


/*
** Tuning related API
*/

/*---------------------------------------------------------------------------*/
PRVFUNC PANEL_SIGNAL_STATUS PANEL_IsStateTuned(_in_ PANEL_STATE state)
/*!<
  \Description: Determines whether a certain state means that the XConnection has a signal
  \Parameters:
      \- state : The state in question
  \Returns: PANEL_SIGNAL_STATUS_GAINED - If signal is "active" in this state
            PANEL_SIGNAL_STATUS_LOST   - If there is a loss of signal in this state
            PANEL_SIGNAL_STATUS_UNDEFINED - If the state has no relavence to the signal status
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_IsStateTuned")

    switch (state)
    {

        case PANEL_STATE_CONNECTED:
        case PANEL_STATE_ACTIVATING:
        case PANEL_STATE_ACTIVE:
        case PANEL_STATE_RESETING:/* in "reset" we don't want the higher levels to be aware */
            return PANEL_SIGNAL_STATUS_GAINED;

        case PANEL_STATE_SUSPENDED_CONFIGURE:
        case PANEL_STATE_SUSPENDED_RUN:
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_STATE_RECONFIGURE:
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
            return PANEL_SIGNAL_STATUS_LOST;

        case PANEL_STATE_IDLE:
        case PANEL_STATE_CONNECTING:
        case PANEL_STATE_PENDING:
        case PANEL_STATE_STOPPING:
        case PANEL_STATE_WAIT_USER_RELEASE:
        case PANEL_STATE_DISCONNECTING:
            return PANEL_SIGNAL_STATUS_UNDEFINED;
        default:
            break;

    }

    XDEBUG_ASSERT_ZERO("Unknown state");
    return PANEL_SIGNAL_STATUS_UNDEFINED;
}

/*===========================================================================*/
PUBFUNC void PANEL_ProcessSignalChange(_in_  unsigned short con_entry)
{

    /* Explaination for the logic of this function:

        Some definitions:

        Each XCON state has at a given time one of the following properties:
            "gained", "lost" or "Undefined"
            (These properties denote the state of the tuner used by the xcon)

        A TUNER has one of two states according to the following rules:

        1) "Signal gained" state occurs when :
                At least one xconnection using the tuner is in a "Gained" state

        2) "Signal lost" state occurs happens when :
                At least one xconnection using the tuner is in a "Lost" state AND there
                is no xconnection using the tuner in a "Gained" state.

        3) If rules 1 & 2 don't apply to the tuner, the previous state is kept (The initial
           state is "Signal lost"

       "Signal state change" happens when a tuner changes its state from "Signal Gained" to
            "Signal lost" or vice versa. A notification is sent to the panel clients when this
            occures.

        The function...is divided in to three parts.
            a) Initialize internal variables i.e, set the temporary tuner status to "undefined"
            b) Loop through the xconnections, and determine the current state of each tuner.
            c) Check if there was a change in state and notify the clients if so
    */

    XDEBUG_DEFINE_FUNC("PANEL_ProcessSignalChange")

    int i;
    unsigned int tuner_index;
    PANEL_TUNER tuner;
    PANEL_SIGNAL_STATUS tuner_status[MAX_TUNERS];

    /* Initialize the tuner status array */
    for (i=0; i < MAX_TUNERS; i++)
    {
        tuner_status[i] = PANEL_SIGNAL_STATUS_UNDEFINED;
    }

    /* For each tuner gather the information */
    for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
    {
        if (PANEL_IsInUse(con_entry))
        {
            /* initialize to an invalid value */
            tuner_index = MAX_TUNERS;

            /* find the tuner_index of this con_entry */
            tuner = PANEL_GetTunerByConId(cons[con_entry].con_id);
            if ( tuner == PANEL_TUNER_UNDEFINED )
            {
                tuner_index = MAX_TUNERS; /* an invalid value */
            }
            else
            {
                tuner_index = PANEL_GetTunerIndexByTuner ( tuner );
            }

            /* If we have a connection that involves one of the tuners */
            if (tuner_index != MAX_TUNERS)
            {
                switch (PANEL_IsStateTuned(cons[con_entry].state))
                {
                    case PANEL_SIGNAL_STATUS_GAINED:
                        tuner_status[tuner_index] = PANEL_SIGNAL_STATUS_GAINED;
                        break;

                    case PANEL_SIGNAL_STATUS_LOST:
                        if (tuner_status[tuner_index] != PANEL_SIGNAL_STATUS_GAINED)
                            tuner_status[tuner_index] = PANEL_SIGNAL_STATUS_LOST;
                        break;
                    case PANEL_SIGNAL_STATUS_UNDEFINED:
                        /* nothing */
                        break;
                    default:
                        break;
                }
            }
        }
    } /* end of "for con_entry ++ .. " */

    /* Go through the tuners to find if any of them changed status */
    for (tuner_index=0; tuner_index < MAX_TUNERS; tuner_index++)
    {
        if (tuner_status[tuner_index] != PANEL_SIGNAL_STATUS_UNDEFINED &&
            tuner_status[tuner_index] != signal_info[tuner_index].status)
        {
            /* Save the new value */
            signal_info[tuner_index].status = tuner_status[tuner_index];

            /* Notify of the change */
            PANEL_NotifySignalStatus(signal_info[tuner_index].tuner,
                                     signal_info[tuner_index].status);
        }
    }
}


/*
** User notification functions
*/

/*===========================================================================*/
PUBFUNC void PANEL_NotifySpeed (_in_ unsigned short con_entry,
                                _in_ XULONG         speed)
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifySpeed")

    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;

    switch (cons[con_entry].con_type) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        case PANEL_XCON_TYPE_PLAY:
#else
        case PANEL_XCON_TYPE_UPLAY:
#endif
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_PLAY_SPEED_CHANGED;
            break;
        case PANEL_XCON_TYPE_VOD_PLAY:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_VOD_PLAY_SPEED_CHANGED;
            break;
        case PANEL_XCON_TYPE_LIVE:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_LIVE_SPEED_CHANGED;
            break;
#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
        case PANEL_XCON_TYPE_ABRCONTENT:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_ABRCONTPLAY_SPEED_CHANGED;
                        break;
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
        case PANEL_XCON_TYPE_HTTPPLAY:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_HTTPPLAY_SPEED_CHANGED;
            break;
#endif
        default:
            break;
    }

    PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;
    PANEL_MSG_SPEED(&msg)   = speed;

    XDEBUG_HIGH_REPORT_3(0u,"UserNotify %s xcon(%d) speed(%d)", TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)), PANEL_MSG_XCON(&msg), speed);

    PANEL_NotifyUsers (&msg);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if (IsEMSReviewBufferHandlingRequested())
    {
        EMS_SRV_MSG             msg={0};
        XDEBUG_LOW_REPORT_1 (0u, "Sending Message to EMS PB Speed [%d]",speed);
        msg.msg_class =E_EMS_SRV_CLASS_REVIEW_BUFFER_PLAYBACK_STATUS;
        msg.type = E_EMS_SRV_MSG_CLASS_TYPE_RB_PLAY_SPEED;
        msg.info.ems_rb_playback_info.speed=speed;
        EMS_SRV_SendMessage(&msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

}

/*===========================================================================*/
PUBFUNC void PANEL_NotifyOffset (_in_ unsigned short con_entry,
                                   _in_ XDURATION      offset)
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifyPosition")

    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (cons[con_entry].con_type==PANEL_XCON_TYPE_PLAY)
#else
    if (cons[con_entry].con_type==PANEL_XCON_TYPE_UPLAY)
#endif
    {
        PANEL_MSG_TYPE(&msg)    = PANEL_MSG_PLAY_OFFSET_REACHED;
        PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;
        PANEL_MSG_OFFSET(&msg)   = offset;
    }

    XDEBUG_LOW_REPORT_3(0u,"UserNotify %s xcon(%d) offset(%d)", TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)), PANEL_MSG_XCON(&msg), offset);

    PANEL_NotifyUsers (&msg);
}


/*===========================================================================*/
PUBFUNC void PANEL_NotifyPosition (_in_ unsigned short con_entry,
                                   _in_ XDURATION      offset)
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifyPosition")

    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;
    switch (cons[con_entry].con_type) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        case PANEL_XCON_TYPE_PLAY:
#else
        case PANEL_XCON_TYPE_UPLAY:
#endif
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_PLAY_OFFSET_CHANGED;
            break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
        case PANEL_XCON_TYPE_TRANSCODE:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_TRANSCODE_OFFSET_CHANGED;
            break;
#endif
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
        case PANEL_XCON_TYPE_TRANSFER:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_TRANSFER_OFFSET_CHANGED;
            break;
#endif
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
        case PANEL_XCON_TYPE_ABRCONTENT:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_ABRCONTPLAY_POSITION_CHANGED;
            break;
#endif
        case PANEL_XCON_TYPE_VOD_PLAY:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_VOD_PLAY_OFFSET_CHANGED;
            break;
        case PANEL_XCON_TYPE_LIVE:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_LIVE_OFFSET_CHANGED;
            break;
        default:
            break;
    }

    PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;
    PANEL_MSG_OFFSET(&msg)   = offset;

    XDEBUG_HIGH_REPORT_3(0u,"UserNotify %s xcon(%d) offset(%d)", TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)), PANEL_MSG_XCON(&msg), offset);

    PANEL_NotifyUsers (&msg);
}

/*===========================================================================*/
PUBFUNC void PANEL_NotifyMetadataMsgs(_in_ unsigned short con_entry,
                                      _in_ unsigned short msg_type,
                                      _in_ unsigned long  reason,
                                      _in_ unsigned long  duration)
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifyMetadataMsgs")

    PANEL_MESSAGE msg;
    PANEL_MSG_TYPE part2=PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2;

    switch (msg_type)
    {
        case E_PSC_BOOKMARK_REACHED_INTERRUPTION:
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_1;
            part2                   = PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2;
            break;

        case E_PSC_BOOKMARK_REACHED_NEW_EVENT :
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_1;
            part2                   = PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_2;
            break;

        case E_PSC_BOOKMARK_REACHED_CONTENT_INFO :
            PANEL_MSG_TYPE(&msg)    = PANEL_MSG_PLAY_CONTENT_INFO_REACHED;
            break;

        default:
            /* for forward compatibility we will ignore any unknown msg_type's */
            return;
    }

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;
    PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;
    PANEL_MSG_REASON(&msg)  = reason;

    XDEBUG_HIGH_REPORT_3(0u,"UserNotify %s xcon(%d) long(%d)",
        TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)),
        PANEL_MSG_XCON(&msg),
        reason);

    PANEL_NotifyUsers (&msg);

    /* second Message */
    if (msg_type != E_PSC_BOOKMARK_REACHED_CONTENT_INFO) {
       PANEL_MSG_DURATION(&msg) = duration;
       PANEL_MSG_TYPE(&msg) = part2;

       XDEBUG_HIGH_REPORT_3(0u,"UserNotify %s xcon(%d) duration(%d)",
        TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)),
        PANEL_MSG_XCON(&msg),
        duration);

       PANEL_NotifyUsers (&msg);
       }
}

/*===========================================================================*/
PUBFUNC void PANEL_NotifySignalStatus (_in_  PANEL_TUNER tuner,
                                       _in_  PANEL_SIGNAL_STATUS tuner_status)
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifySignalStatus")

    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;
    PANEL_MSG_TYPE(&msg)    = PANEL_MSG_SIGNAL_CHANGE;
    PANEL_MSG_TUNER(&msg)   = tuner;
    PANEL_MSG_SIGNAL(&msg)  = tuner_status;

    XDEBUG_HIGH_REPORT_3(0u,"UserNotify %s tuner(%s) tuner_status(%s)",
        TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)),
        TYPE2STR_PanelTuner(tuner),
        TYPE2STR_PanelSignalStatus(tuner_status));

    PANEL_NotifyUsers (&msg);
}

/*===========================================================================*/
PUBFUNC void PANEL_NotifyConState (_in_  unsigned short         con_entry,
                                   _in_  PANEL_MSG_TYPE     msg_type)
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifyConState")

    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;
    PANEL_MSG_TYPE(&msg)    = msg_type;
    PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;
    PANEL_MSG_XCON_TYPE(&msg)   = PANEL_GetXConTypeInternal(con_entry);

    XDEBUG_HIGH_REPORT_3(0u,"UserNotify %s xcon(%d) xcon_type(%s)",
        TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)),
        PANEL_MSG_XCON(&msg),
        TYPE2STR_PanelXconType((PANEL_XCON_TYPE) PANEL_MSG_XCON_TYPE(&msg)) );

    PANEL_NotifyUsers (&msg);
}

/*===========================================================================*/
PUBFUNC void PANEL_NotifyEventAsync (_in_  unsigned short           con_entry,
                                     _in_  PANEL_MSG_TYPE       msg_type)
{
    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_SEND_EVENT_MSG;
    PANEL_MSG_XCON      (&msg) = cons[con_entry].xcon;
    PANEL_MSG_EVENT_MSG_TYPE    (&msg) = msg_type;

    PANEL_SendMsgInternal   (&msg);
}


/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_NotifyEvent (_in_  unsigned short            con_entry,
                                _in_  PANEL_MSG_TYPE        msg_type)
/*!<
  \Description: Notifies the panel clients of an event related msg
  \Parameters:
      \- con_entry : The xcn entry related to the message
      \- msg_type : The event message type
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    PANEL_NotifyConAndType(con_entry, msg_type);
}


/*===========================================================================*/
PUBFUNC void PANEL_NotifyResult (_in_  unsigned short           con_entry,
                                 _in_  PANEL_MSG_TYPE       msg_type,
                                 _in_  unsigned long            result)
{
    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;
    PANEL_MSG_TYPE(&msg)    = msg_type;
    PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;
    PANEL_MSG_REASON(&msg)   = result;

    PANEL_NotifyUsers (&msg);
}


/*===========================================================================*/
PUBFUNC void PANEL_NotifyConAndType (_in_  unsigned short           con_entry,
                                     _in_  PANEL_MSG_TYPE       msg_type)

{
    XDEBUG_DEFINE_FUNC("PANEL_NotifyConAndType")

    PANEL_MESSAGE msg;

    PANEL_MSG_CLASS(&msg)   = PSC_MSG_CLASS;
    PANEL_MSG_TYPE(&msg)    = msg_type;
    PANEL_MSG_XCON(&msg)    = cons[con_entry].xcon;

    XDEBUG_HIGH_REPORT_2(0u,"UserNotify %s xcon(%d)", TYPE2STR_PanelMsgType(PANEL_MSG_TYPE(&msg)), PANEL_MSG_XCON(&msg));

    PANEL_NotifyUsers (&msg);
}



/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_NotifyUsers (_in_ PANEL_MESSAGE *pMsg)
/*!<
  \Description: Actually notifies the users of a message
  \Parameters:
      \- pMsg : The message (Dough!)
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_NotifyUsers")
    XUSHORT i;

    for (i=0; i<PANEL_MAX_NOTIFY; i++) {
        if (notify_func_array[i] != NULL) {
            XDEBUG_HIGH_REPORT_1(0u,"Notifying user #%d", i);
            notify_func_array[i] (pMsg);
        }
    }
}

/*
** Panel internal message handeling functions
*/

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_HandleInternalSendEventMsg(_in_ XMSG *pMsg, _in_ XUSHORT con_entry)
/*!<
  \Description: Handles the internal message requesting to send an event msg
  \Parameters:
      \- pMsg : The message received
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalSendEventMsg")

        PANEL_NotifyEvent(con_entry, (PANEL_MSG_TYPE) PANEL_MSG_EVENT_MSG_TYPE(pMsg));
    }

/*
** Panel internal message handeling functions regarding 48 notifications
*/

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_HandleInternalConnectMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
/*!<
  \Description: Handles the internal panel msg 'CONNECT' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalConnectMsg")

    XDEBUG_HIGH_REPORT_2(0u,"Handling connect msg for xcon(%d) reason(%d)",
        PANEL_MSG_XCON(pMsg), PANEL_MSG_REASON(pMsg));

    if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
        cons[con_entry].specific.record.is_connct_recvd = XFALSE;/*This flag is made TRUE below if msg recvd is XCONN_CONNECT_RESULT_OKAY */
    }
        switch (PANEL_MSG_REASON(pMsg))
        {
            case XCONN_CONNECT_RESULT_OKAY:                   /* No error */

                if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
                    cons[con_entry].specific.record.is_connct_recvd = XTRUE;
                }
                PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_OK, pMsg);
                break;

            case XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE: /* One or more devices was not available. */
            case XCONN_CONNECT_RESULT_ERROR_FILE_FAILED:     /* The file handling failed (e.g. file corrupted or file not found), when attempted to configure an xconnection.*/
            case XCONN_CONNECT_RESULT_ERROR_UNKNOWN:         /* An unknown error was encountered when attempted to configure an xconnection.*/
            case XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE:   /* No disk space to record.*/
            case XCONN_CONNECT_RESULT_ERROR_CA:              /* CA error occurred - specific message sent up through CA interface? */
            case XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND:    /* TS was not found in the current tuned  */
                /*ip related errors added during Viasat OTT*/
            case XCONN_CONNECT_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_BAD_SYNTAX:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED:
            case XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED:
            case XCONN_CONNECT_RESULT_ERROR_CONTENT_NOT_FOUND:
            case XCONN_CONNECT_RESULT_ERROR_INVALID_URL:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_OBJECT_REDIRECTED:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_INTERNAL:
            case XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN:
            case XCONN_CONNECT_RESULT_ERROR_CONNECTION_REFUSED:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN:
            case XCONN_CONNECT_RESULT_ERROR_NAME_LOOKUP_FAILED:
            case XCONN_CONNECT_RESULT_ERROR_HTTP_CONTENT_GONE:
            case XCONN_CONNECT_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            case XCONN_CONNECT_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED:
            case XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            case XCONN_CONNECT_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            case XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            case XCONN_CONNECT_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE:
            case XCONN_CONNECT_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE:
            case XCONN_CONNECT_RESULT_ERROR_MAX_SESSION_REACHED:
            case XCONN_CONNECT_RESULT_ERROR_DECODER_CONFIG_FAIL:
            case XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL:
            case XCONN_CONNECT_RESULT_ERROR_FILEPRODUCER_CONFIG_FAIL:
            case XCONN_CONNECT_RESULT_ERROR_DEMUX_INIT_FAIL:

            /*Added during transcode*/
            case XCONN_CONNECT_RESULT_ERROR_PROGRAM_FAILED:
            case XCONN_CONNECT_RESULT_ERROR_MDI_CORRUPTED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_NOT_ENTITLED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_EXPIRED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED:
            case XCONN_CONNECT_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            case XCONN_CONNECT_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_CONCURRENCY_ERROR:
            case XCONN_CONNECT_RESULT_ERROR_DRM_ACCESS_DENIED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_DOMAIN_RESTRICTED:
            case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR:
            case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            case XCONN_CONNECT_RESULT_ERROR_DRM_SUBLICENSE_MISSING:
            case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING:
            case XCONN_CONNECT_RESULT_ERROR_NETWORK:
            case XCONN_CONNECT_RESULT_ERROR_WRITE_DELAY:
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)) || \
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVEHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT))
                {
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) \
    || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) \
    || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT) \
    || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) \
    || defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) \
    || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) \
    || defined (XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)\
    || defined (XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) \
    || defined (XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) \
    || defined (XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT) \

                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertConnectResultToUPErrorCode(
                                                        (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );
#endif
                }
                else
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertConnectResult(
                                                        (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );
                }
                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_FATAL, pMsg);
                break;

            case XCONN_CONNECT_RESULT_OKAY_CONFIGURED:
                PANEL_NotifyEvent(con_entry, (PANEL_MSG_TYPE) PANEL_MSG_LIVE_XCONN_FULLY_CONFIGURED);
                break;

            case XCONN_CONNECT_RESULT_WARN_PENDING:          /* The required resources are currently unavailable, but the MW will keep trying to configure this xconnection.*/
                PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_PENDING, pMsg);
                break;

            case XCONN_CONNECT_RESULT_WARN_TUNE_FAILED:      /* The tuning action has failed.*/
#if defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined (XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                                            if((cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                                                (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                                                (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                                                (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT)||\
                                                (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                                                ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)) || \
                                                (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVEHTTP))
#else
                                            if((cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                                                (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT)||\
                                                ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)))
#endif

                            {
                                cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertConnectResultToUPErrorCode(
                                                                    (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );

                            }
                            else
#endif
                            {
                                cons[con_entry].last_stream_err = PANEL_ConvertConnectResult(
                                                                    (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );
                            }
#if 0
                            XUSHORT         sharing_con_entry;
                            sharing_con_entry = PANEL_GetSharingXConIndex(cons[con_entry].con_id);
                            if(sharing_con_entry != CON_ENTRY_INVALID)
                            {
                                printf("[MHK]PANEL_HandleInternalConnectMsg:: con_entry.xcon[%u] sharing_con_entry.xcon[%u]\n", cons[con_entry].xcon, cons[sharing_con_entry].xcon);
                                printf("[MHK]PANEL_HandleInternalConnectMsg:: con_entry.con_type[%d] sharing_con_entry.con_type[%d]\n", cons[con_entry].con_type, cons[sharing_con_entry].con_type);
                            }
#endif
                            PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
                            if(cons[con_entry].state != PANEL_STATE_RECONFIGURE)
                            {
                                PANEL_Fsm(con_entry, PANEL_EVENT_RECONFIGURE, pMsg);
                            }
                            else
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
                            {
                                PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_WARN, pMsg);
                            }
                            break;


            case XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED:   /* Failed to retrieve PMT information for this program.*/
                /*  Following code is not valid
                    Still done because the MHC state machine handles according
                    correction needs multiple components (core/mhc) so doing it in xpvr
                */
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT) ||  defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING))

                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertConnectResultToUPErrorCode(
                                                        (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );
                    PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
                    PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_FATAL, pMsg);
                    break;
                }
#endif
            case XCONN_CONNECT_RESULT_WARNING:
            case XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED:   /* The attempt to configure to this service failed.*/
            case XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE:/*failed to find the specified service*/
            case XCONN_CONNECT_RESULT_WARN_STREAM_FAILED:    /* Failed to retrieve one of the essential streams.*/
            case XCONN_CONNECT_RESULT_WARN_CA:               /* A CA warning was received */
            case XCONN_CONNECT_RESULT_WARN_SYSTEM_SIGNAL_LOSS: /* Signal was "stolen" by the system for other uses (e.g. PIP acquisition) */
            case XCONN_CONNECT_RESULT_WARN_SVL_FAILURE:             /* Failed to obtain SVL handle  */
            case XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE:   /* Failed to obtain index for the service in the SVL */
            case XCONN_CONNECT_RESULT_WARN_REALIZE_FAILURE:         /* Failed to allocate resources for the connection */
            case XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE:
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT)|| defined(XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)) || \
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVEHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP))
                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertConnectResultToUPErrorCode(
                                                        (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );

                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertConnectResult(
                                                        (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );
                }

                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_WARN, pMsg);
                break;
            case XCONN_CONNECT_RESULT_WARN_UNEXPECTED_RUN:
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_UNEXPECTED_ACTIVE);
                break;

            default:
                XDEBUG_ASSERT_ZERO("Unkonwn connect msg");
        }
    }

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_HandleInternalRunMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
/*!<
  \Description: Handles the internal panel msg 'RUN' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalRunMsg")

    XDEBUG_HIGH_REPORT_2(0u,"Handling run msg for xcon(%d) reason(%d)",
        PANEL_MSG_XCON(pMsg), PANEL_MSG_REASON(pMsg));


        switch (PANEL_MSG_REASON(pMsg))
        {
            case XCONN_RUN_RESULT_OKAY:                   /* No error */
            case XCONN_RUN_RESULT_EVENT_UNDERFLOW_RECOVERED :
                PANEL_Fsm(con_entry, PANEL_EVENT_RUN_OK, pMsg);
                break;

            case XCONN_RUN_RESULT_ERROR_UNKNOWN:             /* An unknown error was encountered when attempted to run an xconnection.*/
            case XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE:       /* Unable to run, no disk space to record.*/
            case XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED:      /* Failed to retrieve PMT information for this program.*/
            case XCONN_RUN_RESULT_ERROR_STREAM_FAILED:       /* Failed to retrieve one of the essential streams.*/
            case XCONN_RUN_RESULT_ERROR_CA:                  /* A CA error was received. Details sent through normat CA interface.*/
            case XCONN_RUN_RESULT_ERROR_FILE_FAILED:         /* The file handling failed (e.g. record cannot start), when attempted to run an xconnection.*/
            case XCONN_RUN_RESULT_ERROR_VOD_401_UNAUTHORIZED:
            case XCONN_RUN_RESULT_ERROR_VOD_402_PAYMENT_REQUIRED:
            case XCONN_RUN_RESULT_ERROR_VOD_404_NOT_FOUND:
            case XCONN_RUN_RESULT_ERROR_VOD_414_URI_TOO_LONG:
            case XCONN_RUN_RESULT_ERROR_VOD_451_INVALID_PARAMETER:
            case XCONN_RUN_RESULT_ERROR_VOD_453_NO_BANDWIDTH:
            case XCONN_RUN_RESULT_ERROR_VOD_457_INVALID_RANGE:
            case XCONN_RUN_RESULT_ERROR_VOD_462_DESTINATION_UNREACH:
            case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_CLIENT_ERROR:
            case XCONN_RUN_RESULT_ERROR_VOD_500_INTERNAL_SERVER_ERROR:
            case XCONN_RUN_RESULT_ERROR_VOD_501_NOT_IMPLEMENTED:
            case XCONN_RUN_RESULT_ERROR_VOD_502_BAD_GATEWAY:
            case XCONN_RUN_RESULT_ERROR_VOD_503_SERVICE_UNAVAILABLE:
            case XCONN_RUN_RESULT_ERROR_VOD_504_GATEWAY_TIMEOUT:
            case XCONN_RUN_RESULT_ERROR_VOD_505_RTSP_VERSION_NOT_SUPPORT:
            case XCONN_RUN_RESULT_ERROR_VOD_551_OPTION_NOT_SUPPORT:
            case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_SERVER_ERROR:
            case XCONN_RUN_RESULT_ERROR_VOD_2401_TICKET_EXPIRED:  /* SRM server indicated that the client is not authorized (anymore) to view the content.*/
            case XCONN_RUN_RESULT_ERROR_VOD_4400_ERROR_READING_CONTENT:
            case XCONN_RUN_RESULT_ERROR_VOD_5200_RESOURCE_UNAVAILABLE:
            case XCONN_RUN_RESULT_ERROR_VOD_5402_CLIENT_TERMINATED:
            case XCONN_RUN_RESULT_ERROR_VOD_5403_SERVER_SHUTDOWN:
            case XCONN_RUN_RESULT_ERROR_VOD_5502_INTERNAL_SERVER_ERROR:
            case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_ANNOUNCE_CODE:
            case XCONN_RUN_RESULT_ERROR_VOD_HEART_BEAT_TIMEOUT:
            case XCONN_RUN_RESULT_ERROR_VOD_HEART_BEAT_ERROR:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INVALID_REQUEST_SIGNATURE:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_1:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_2:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_3:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_4:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_5:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_6:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_7:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_8:
            case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_9:
            case XCONN_RUN_RESULT_ERROR_PLAYBACK_START_FAIL:
            case XCONN_RUN_RESULT_ERROR_START_RECORD_FAIL:
            case XCONN_RUN_RESULT_ERROR_CONTENT_NOT_AUTHORISED:
            case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
            case XCONN_RUN_RESULT_ERROR_FILE_READ_FAILED:
            case XCONN_RUN_RESULT_ERROR_FILE_WRITE_FAILED:
            case XCONN_RUN_RESULT_ERROR_CDI_DEVICE_ERROR:
            case XCONN_RUN_RESULT_ERROR_HTTP_NETWORK_DOWN:
            case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            case XCONN_RUN_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED:
            case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING:
            case XCONN_RUN_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED:
            case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR:
            case XCONN_RUN_RESULT_ERROR_DRM_NOT_ENTITLED:
            case XCONN_RUN_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED:
            case XCONN_RUN_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED :
            case XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED:
            case XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            case XCONN_RUN_RESULT_ERROR_DRM_CONCURRENCY_ERROR:
            case XCONN_RUN_RESULT_ERROR_DRM_ACCESS_DENIED:
            case XCONN_RUN_RESULT_ERROR_DRM_DOMAIN_RESTRICTED:
            case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            case XCONN_RUN_RESULT_ERROR_DRM_SUBLICENSE_MISSING:

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined (XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)))
                {

                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertRunResultToUPErrorCode(
                                                        (XCONN_RUN_RESULT) PANEL_MSG_REASON(pMsg) );

                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertRunResult(
                                                    (XCONN_RUN_RESULT) PANEL_MSG_REASON(pMsg) );
                }

                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_RUN_FATAL, pMsg);
                break;

            case XCONN_RUN_RESULT_WARNING:
            case XCONN_RUN_RESULT_WARN_TUNE_FAILED:
            case XCONN_RUN_RESULT_WARN_CA:                   /* A CA warning was received. */
            case XCONN_RUN_RESULT_WARN_TUNER_DEVICE:
            case XCONN_RUN_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            case XCONN_RUN_RESULT_WARN_DRM_NOT_ENTITLED:
            case XCONN_RUN_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED:
            case XCONN_RUN_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED:
            case XCONN_RUN_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
            case XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED:
            case XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            case XCONN_RUN_RESULT_WARN_DRM_CONCURRENCY_ERROR:
            case XCONN_RUN_RESULT_WARN_DRM_ACCESS_DENIED:
            case XCONN_RUN_RESULT_WARN_DRM_DOMAIN_RESTRICTED:
            case XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR:
            case XCONN_RUN_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            case XCONN_RUN_RESULT_WARN_DRM_SUBLICENSE_MISSING:
            case XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING :
            case XCONN_RUN_RESULT_WARN_EVENT_UNDERFLOW:
            case XCONN_RUN_RESULT_WARN_DRM_SEC_DEVICE_ERROR:
            case XCONN_RUN_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL:
            case XCONN_RUN_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA:
            case XCONN_RUN_RESULT_WARN_DRM_NO_DEVICE_ERROR:
        case XCONN_RUN_RESULT_WARN_UNKNOWN_CAS:

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT)  || defined (XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)  || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)) ||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_HTTPPLAY))
                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertRunResultToUPErrorCode(
                                                        (XCONN_RUN_RESULT) PANEL_MSG_REASON(pMsg) );

                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertRunResult(
                                                    (XCONN_RUN_RESULT) PANEL_MSG_REASON(pMsg) );
                }

                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_RUN_WARN, pMsg);
                break;

            case XCONN_RUN_RESULT_OKAY_TO_RESUME:
#ifdef FEATURE_USB_CAM
                if (cons[con_entry].con_type == PANEL_XCON_TYPE_USB_CAM_LIVE)
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertRunResult(
                                                (XCONN_RUN_RESULT) PANEL_MSG_REASON(pMsg) );

                    PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
                    PANEL_Fsm(con_entry, PANEL_EVENT_RUN_WARN, pMsg);
                }
                else
#endif  /* FEATURE_USB_CAM */
                {
                    cons[con_entry].specific.record.is_remux_solved = XTRUE;
                    PANEL_Fsm(con_entry, PANEL_EVENT_RUN_OKAY_TO_RESUME, pMsg);
                }
                break;

            default:
                XDEBUG_ASSERT_ZERO("Unkonwn RUN msg");
        }
    }

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_HandleInternalStopMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
/*!<
  \Description: Handles the internal panel msg 'STOP' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalStopMsg")

    XDEBUG_HIGH_REPORT_2(0u,"Handling stop msg for xcon(%d) reason(%d)",
        PANEL_MSG_XCON(pMsg), PANEL_MSG_REASON(pMsg));

    if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
        cons[con_entry].specific.record.is_connct_recvd = XFALSE;
    }
        switch (PANEL_MSG_REASON(pMsg))
        {
            case XCONN_STOP_RESULT_OKAY:                  /* No error, streaming has stopped as requested.*/
                PANEL_Fsm(con_entry, PANEL_EVENT_STOP_OK, pMsg);
                break;

            case XCONN_STOP_RESULT_ERROR_UNABLE_TO_STOP:     /* The request to stop streaming has failed.*/
                PANEL_Fsm(con_entry, PANEL_EVENT_STOP_FATAL, pMsg);
                break;

            /* the following can occur without a stop being requested. */
            case XCONN_STOP_RESULT_ERROR_UNKNOWN:            /* Streaming on an xconnection has fatally stopped due to unknown reason. */
            case XCONN_STOP_RESULT_ERROR_FILE_FAILED:        /* File System failing to continue working with file (e.g. file corrupted)*/
            case XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE:      /* While recording, disk space has run out.*/
            case XCONN_STOP_RESULT_ERROR_CA:                 /* A CA error occurred */
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)))
                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertStopResultToUPErrorCode(
                                                        (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertStopResult(
                                                    (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }

                /* Do not assert if reason is NO_DISK_SPACE. This case is possible - see ULive00399254 */
                if (PANEL_MSG_REASON(pMsg) != XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE)
                  XDEBUG_ASSERT_ZERO("Unsolicted stop messages shouldn't occur");
                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_STOP_UNSOLICITED_FATAL, pMsg);
                break;

            case XCONN_STOP_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT:/*Errors related to IP(added during Viasat OTT)*/
            case XCONN_STOP_RESULT_ERROR_HTTP_BAD_SYNTAX:
            case XCONN_STOP_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED:
            case XCONN_STOP_RESULT_ERROR_IP_CONNECT_REQ_FAILED:
            case XCONN_STOP_RESULT_ERROR_CONTENT_NOT_FOUND:
            case XCONN_STOP_RESULT_ERROR_INVALID_URL:
            case XCONN_STOP_RESULT_ERROR_HTTP_OBJECT_REDIRECTED:
            case XCONN_STOP_RESULT_ERROR_HTTP_INTERNAL:
            case XCONN_STOP_RESULT_HTTP_SERVER_ERROR:
            case XCONN_STOP_RESULT_ERROR_HTTP_NETWORK_DOWN:
            case XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED:
            case XCONN_STOP_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN:
            case XCONN_STOP_RESULT_ERROR_NAME_LOOKUP_FAILED:
            case XCONN_STOP_RESULT_ERROR_HTTP_CONTENT_GONE:
            case XCONN_STOP_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            case XCONN_STOP_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED:
            case XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            case XCONN_STOP_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            case XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            case XCONN_STOP_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE:
            case XCONN_STOP_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE:

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)))
                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertStopResultToUPErrorCode(
                                                        (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertStopResult(
                                                    (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }
                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_STOP_UNSOLICITED_FATAL, pMsg);
                break;

            case XCONN_STOP_RESULT_WARN_TUNE_FAILED:         /* The tuning action has failed.*/
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)  || defined (XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)))

                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertStopResultToUPErrorCode(
                                                        (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );

                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertStopResult(
                                                    (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }
                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
                if(cons[con_entry].state != PANEL_STATE_RECONFIGURE)
                {
                    PANEL_Fsm(con_entry, PANEL_EVENT_RECONFIGURE, pMsg);
                }
                else
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
                {
                    PANEL_Fsm(con_entry, PANEL_EVENT_STOP_UNSOLICITED_WARN, pMsg);
                }
                if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
                    PANEL_CheckMdiFilesState(con_entry);
                    XDEBUG_HIGH_REPORT_1(0u,"Handling stop msg for xcon(%d)Set conct_recvd to FALSE",PANEL_MSG_XCON(pMsg));
                }
            break;


            case XCONN_STOP_RESULT_WARNING:
            case XCONN_STOP_RESULT_WARN_SERVICE_FAILED:      /* The attempt to configure to this service failed.*/
            case XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE:/*failed to find the specified service*/
            case XCONN_STOP_RESULT_WARN_PROGRAM_FAILED:      /* Failed to retrieve PMT information for this program.*/
            case XCONN_STOP_RESULT_WARN_STREAM_FAILED:       /* Failed to retrieve one of the essential streams.*/
            case XCONN_STOP_RESULT_WARN_UNKNOWN:             /* Streaming on an xconnection has stopped due to unknown reason, Tv Core will attempt to recover.*/
            case XCONN_STOP_RESULT_WARN_CA:                   /* A CA warning was received. */
            case XCONN_STOP_RESULT_WARN_SYSTEM_SIGNAL_LOSS:
            case XCONN_STOP_RESULT_WARN_EVENT_UNDERFLOW :       /*Added during Viasat OTT*/
            case XCONN_STOP_RESULT_WARN_TUNER_DEVICE:
            case XCONN_STOP_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            case XCONN_STOP_RESULT_WARN_DRM_NOT_ENTITLED:
            case XCONN_STOP_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED:
            case XCONN_STOP_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED:
            case XCONN_STOP_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
            case XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED:
            case XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            case XCONN_STOP_RESULT_WARN_DRM_CONCURRENCY_ERROR:
            case XCONN_STOP_RESULT_WARN_DRM_ACCESS_DENIED:
            case XCONN_STOP_RESULT_WARN_DRM_DOMAIN_RESTRICTED:
            case XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR:
            case XCONN_STOP_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            case XCONN_STOP_RESULT_WARN_DRM_SUBLICENSE_MISSING:
            case XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING:
            case XCONN_STOP_RESULT_WARN_DRM_SEC_DEVICE_ERROR:
            case XCONN_STOP_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL:
            case XCONN_STOP_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA:
            case XCONN_STOP_RESULT_WARN_DRM_NO_DEVICE_ERROR:



#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY)||\
                    ((cons[con_entry].con_type == PANEL_XCON_TYPE_LIVE)&&(cons[con_entry].specific.live.is_uplive==XTRUE)))
                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertStopResultToUPErrorCode(
                                                        (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }
                else
#endif
                {
                    cons[con_entry].last_stream_err = PANEL_ConvertStopResult(
                                                    (XCONN_STOP_RESULT) PANEL_MSG_REASON(pMsg) );
                }

                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
                PANEL_Fsm(con_entry, PANEL_EVENT_STOP_UNSOLICITED_WARN, pMsg);
                if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
                    PANEL_CheckMdiFilesState(con_entry);
                    XDEBUG_HIGH_REPORT_1(0u,"Handling stop msg for xcon(%d)Set conct_recvd to FALSE",PANEL_MSG_XCON(pMsg));
                }
                break;

            case XCONN_STOP_RESULT_WARN_NEED_RESET:
            case XCONN_STOP_RESULT_WARN_PMT_CHANGE:
                PANEL_Fsm(con_entry, PANEL_EVENT_STOP_NEED_RESET, pMsg);
                break;

            default:
                XDEBUG_ASSERT_ZERO("Unkonwn STOP msg");
        }
    }

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_HandleInternalDisconnectMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
/*!<
  \Description: Handles the internal panel msg 'DISCONNECT' (originated from 48 api)
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalDisconnectMsg")

    XDEBUG_HIGH_REPORT_2(0u,"Handling disconnect msg for xcon(%d) reason(%d)",
        PANEL_MSG_XCON(pMsg), PANEL_MSG_REASON(pMsg));

        switch (PANEL_MSG_REASON(pMsg))
        {

            case XCONN_DISCONNECT_RESULT_OKAY:
                /* Following code is not valid
                Still done because the MHC state machine handles according
                correction needs multiple components (core/mhc) so doing it in xpvr
                */
#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)
                if(((cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSCODE)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_TRANSFER)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LIVETOHORIZONTAL)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_LTOHRB_NOTC)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_CSTREAMING)||\
                    (cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP))\
                    &&(cons[con_entry].state== PANEL_STATE_CONNECTING))

                {
                    cons[con_entry].last_stream_err = (XRECORD_REASON)PANEL_ConvertConnectResultToUPErrorCode(
                                                        (XCONN_CONNECT_RESULT) PANEL_MSG_REASON(pMsg) );
                    PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
                    PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_FATAL, pMsg);
                }
                else
#endif
                {
                /* The request to free the xconnection resources has complete successfully.*/
                PANEL_Fsm(con_entry, PANEL_EVENT_DISCONNECTED_OK, pMsg);
                }

                break;

            case XCONN_DISCONNECT_RESULT_WARN_UNKNOWN:
                /* The request to free the xconnection resources has failed.*/
                PANEL_Fsm(con_entry, PANEL_EVENT_DISCONNECTED_WARN, pMsg);
                break;

            case XCONN_DISCONNECT_RESULT_ERROR_UNKNOWN:
                /* The request to free the xconnection resources has fatally failed.*/
                PANEL_Fsm(con_entry, PANEL_EVENT_DISCONNECTED_FATAL, pMsg);
                break;

            default:
                XDEBUG_ASSERT_ZERO("Unknown DISCONNECT msg");
    }
}

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT)|| defined(XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING)
/*---------------------------------------------------------------------------*/
PRVFUNC PLAYER_ERROR_REASON PANEL_ConvertConnectResultToUPErrorCode (XCONN_CONNECT_RESULT connect_result )
/*!<
  \Description: Converts an 48 CONNECT result to Unfied player error reason
  \Parameters:
        \- connect_result : The 48 CONNECT result
  \Returns:
      Unfied player error reason
\*---------------------------------------------------------------------------*/
{
    PLAYER_ERROR_REASON pReason;

    switch(connect_result)
    {
        case XCONN_CONNECT_RESULT_OKAY:
            pReason = PLAYER_ERROR_REASON_OK;
            break;

        case XCONN_CONNECT_RESULT_WARN_TUNE_FAILED:
            pReason = PLAYER_ERROR_REASON_TUNE_FAILED;;
            break;

        case XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE:
            pReason = PLAYER_ERROR_REASON_SERVICE_NON_AVAILABLE;
            break;
        case XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED:
            pReason = PLAYER_ERROR_REASON_SERVICE_FAILED;
            break;

        case XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE:
            pReason = PLAYER_ERROR_REASON_SVL_INDEX_FAIL;
            break;
        case XCONN_CONNECT_RESULT_WARN_STREAM_FAILED:
            pReason =PLAYER_ERROR_REASON_SVL_FAIL;
            break;

        case XCONN_CONNECT_RESULT_WARN_CA:
        case XCONN_CONNECT_RESULT_ERROR_CA:
            pReason = PLAYER_ERROR_REASON_CA_UNKNOWN;
            break;

        case XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE:
            pReason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
            break;

        case XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND:
            pReason = PLAYER_ERROR_REASON_CONNECTION_ERROR;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_REQUEST_TIMED_OUT;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_BAD_SYNTAX:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_BAD_REQUEST;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_PROTOCOL_ERR;
            break;
        case XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED:
            pReason = PLAYER_ERROR_REASON_IP_CONNECT_REQ_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_CONTENT_NOT_FOUND:
            pReason = PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND;
            break;
        case XCONN_CONNECT_RESULT_ERROR_INVALID_URL:
            pReason = PLAYER_ERROR_REASON_IP_INVALID_URL;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_OBJECT_REDIRECTED:
            pReason = PLAYER_ERROR_REASON_IP_OBJECT_REDIRECTED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_INTERNAL:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_INTERNAL_ERROR;
            break;
        case XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR:
            pReason = PLAYER_ERROR_REASON_IP_SERVER_ERROR;
            break;

        case XCONN_CONNECT_RESULT_ERROR_CONNECTION_REFUSED:
            pReason = PLAYER_ERROR_REASON_IP_CONNECTION_REFUSED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN:
            pReason = PLAYER_ERROR_REASON_IP_ACCESS_DENIED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_NAME_LOOKUP_FAILED:
            pReason = PLAYER_ERROR_REASON_IP_DNS_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_CONTENT_GONE:
            pReason = PLAYER_ERROR_REASON_IP_CONTENT_GONE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            pReason = PLAYER_ERROR_REASON_IP_ERROR_UNSPECIFIED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED:
            pReason = PLAYER_ERROR_REASON_IP_PROTOCOL_NOT_SUPPORTED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            pReason = PLAYER_ERROR_REASON_ABR_POINTER_FILE_ACQUISITION_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            pReason =PLAYER_ERROR_REASON_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            pReason = PLAYER_ERROR_REASON_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE:
            pReason = PLAYER_ERROR_REASON_ABR_META_DATA_IS_NOT_AVAILABLE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE:
            pReason = PLAYER_ERROR_REASON_PMT_IS_NOT_AVAILABLE;
            break;
            /*end of ip related errors added during Viasat OTT*/
        case XCONN_CONNECT_RESULT_ERROR_MAX_SESSION_REACHED:
            pReason = PLAYER_ERROR_REASON_IP_MAX_SESSION_REACHED;
            break;
        case XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE:
            pReason = PLAYER_ERROR_REASON_TUNER_DEVICE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL:
            pReason = PLAYER_ERROR_REASON_TUNER_CONFIG_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_FILEPRODUCER_CONFIG_FAIL:
            pReason = PLAYER_ERROR_REASON_FILE_SRC_CONFIG_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_DEMUX_INIT_FAIL:
            pReason = PLAYER_ERROR_REASON_DEMUX_INIT_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_FILE_FAILED:
            pReason = PLAYER_ERROR_REASON_FILE_FAILED;
            break;

        case XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED:
        case XCONN_CONNECT_RESULT_ERROR_PROGRAM_FAILED:
            pReason = PLAYER_ERROR_REASON_PROGRAM_FAILED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_MDI_CORRUPTED:
            pReason = PLAYER_ERROR_REASON_MDI_CORRUPTED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_NOT_ENTITLED:
            pReason = PLAYER_ERROR_REASON_DRM_NOT_ENTITLED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED:
            pReason = PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_EXPIRED:
            pReason = PLAYER_ERROR_REASON_DRM_ONLINE_REQUIRED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED:
            pReason = PLAYER_ERROR_REASON_DRM_ONLINE_REQUIRED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED:
            pReason = PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED:
            pReason = PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            pReason = PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED:
            pReason = PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_CONCURRENCY_ERROR:
            pReason = PLAYER_ERROR_REASON_DRM_CONCURRENCY_ERROR;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_ACCESS_DENIED:
            pReason = PLAYER_ERROR_REASON_DRM_ACCESS_DENIED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_DOMAIN_RESTRICTED:
            pReason = PLAYER_ERROR_REASON_DRM_DOMAIN_RESTRICTED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_SUBLICENSE_MISSING:
            pReason = PLAYER_ERROR_REASON_DRM_SUBLICENSE_MISSING;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DRM_SECURE_DEVICE_ERROR:
            pReason = PLAYER_ERROR_REASON_DRM_SECURITY_DEVICE_ERROR;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE:
            pReason = PLAYER_ERROR_REASON_DEVICES_UNAVAILABLE;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DECODER_CONFIG_FAIL:
            pReason = PLAYER_ERROR_REASON_DEVICE_CONFIG_FAILED;
            break;

        case XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN:
            pReason = PLAYER_ERROR_REASON_HTTP_NETWORK_DOWN;
            break;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
        case XCONN_CONNECT_RESULT_ERROR_NETWORK:
            pReason = PLAYER_ERROR_REASON_MGW_NETWORK_ERROR;
            break;
        case XCONN_CONNECT_RESULT_ERROR_WRITE_DELAY:
            pReason = PLAYER_ERROR_REASON_MGW_WRITE_DELAY_ERROR;
            break;
#endif
        case XCONN_CONNECT_RESULT_ERROR_UNKNOWN:
        default:
            pReason = PLAYER_ERROR_REASON_UNKNOWN;
    }

    return pReason;
}

/*---------------------------------------------------------------------------*/
PRVFUNC PLAYER_ERROR_REASON PANEL_ConvertRunResultToUPErrorCode (XCONN_RUN_RESULT run_result )
/*!<
  \Description: Converts an 48 RUN result to Unfied player error reason
  \Parameters:
        \- run_result : The 48 RUN result
  \Returns:
      Unfied player error reason
\*---------------------------------------------------------------------------*/
{
    PLAYER_ERROR_REASON pReason;

    switch(run_result)
    {
        case XCONN_RUN_RESULT_OKAY:
        case XCONN_RUN_RESULT_EVENT_UNDERFLOW_RECOVERED:
            pReason = PLAYER_ERROR_REASON_OK;
            break;
        case XCONN_RUN_RESULT_WARNING:
            pReason = PLAYER_ERROR_REASON_UNKNOWN;
            break;

        case XCONN_RUN_RESULT_WARN_CA:
        case XCONN_RUN_RESULT_ERROR_CA:
            pReason = PLAYER_ERROR_REASON_CA_UNKNOWN;
            break;

        case XCONN_RUN_RESULT_WARN_TUNE_FAILED:
            pReason = PLAYER_ERROR_REASON_TUNE_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE:
            pReason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
            break;

        case XCONN_RUN_RESULT_ERROR_STREAM_FAILED:
            pReason = PLAYER_ERROR_REASON_SVL_FAIL;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_401_UNAUTHORIZED:
            pReason = PLAYER_ERROR_REASON_VOD_401_UNAUTHORIZED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_402_PAYMENT_REQUIRED:
            pReason = PLAYER_ERROR_REASON_VOD_402_PAYMENT_REQUIRED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_404_NOT_FOUND:
            pReason = PLAYER_ERROR_REASON_VOD_404_NOT_FOUND;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_414_URI_TOO_LONG:
            pReason = PLAYER_ERROR_REASON_VOD_414_URI_TOO_LONG;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_451_INVALID_PARAMETER:
            pReason = PLAYER_ERROR_REASON_VOD_451_INVALID_PARAMETER;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_453_NO_BANDWIDTH:
            pReason = PLAYER_ERROR_REASON_VOD_453_NO_BANDWIDTH;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_457_INVALID_RANGE:
            pReason = PLAYER_ERROR_REASON_VOD_457_INVALID_RANGE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_462_DESTINATION_UNREACH:
            pReason = PLAYER_ERROR_REASON_VOD_462_DESTINATION_UNREACH;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_CLIENT_ERROR:
            pReason = PLAYER_ERROR_REASON_VOD_UNEXPECTED_CLIENT_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_500_INTERNAL_SERVER_ERROR:
            pReason = PLAYER_ERROR_REASON_VOD_500_INTERNAL_SERVER_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_501_NOT_IMPLEMENTED:
            pReason = PLAYER_ERROR_REASON_VOD_501_NOT_IMPLEMENTED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_502_BAD_GATEWAY:
            pReason = PLAYER_ERROR_REASON_VOD_502_BAD_GATEWAY;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_503_SERVICE_UNAVAILABLE:
            pReason = PLAYER_ERROR_REASON_VOD_503_SERVICE_UNAVAILABLE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_504_GATEWAY_TIMEOUT:
            pReason = PLAYER_ERROR_REASON_VOD_504_GATEWAY_TIMEOUT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_505_RTSP_VERSION_NOT_SUPPORT:
            pReason = PLAYER_ERROR_REASON_VOD_505_RTSP_VERSION_NOT_SUPPORT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_551_OPTION_NOT_SUPPORT:
            pReason = PLAYER_ERROR_REASON_VOD_551_OPTION_NOT_SUPPORT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_SERVER_ERROR:
            pReason = PLAYER_ERROR_REASON_VOD_UNEXPECTED_SERVER_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_2401_TICKET_EXPIRED:
            pReason = PLAYER_ERROR_REASON_VOD_2401_TICKET_EXPIRED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_4400_ERROR_READING_CONTENT:
            pReason = PLAYER_ERROR_REASON_VOD_4400_ERROR_READING_CONTENT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_5200_RESOURCE_UNAVAILABLE:
            pReason = PLAYER_ERROR_REASON_VOD_5200_RESOURCE_UNAVAILABLE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_5402_CLIENT_TERMINATED:
            pReason = PLAYER_ERROR_REASON_VOD_5402_CLIENT_TERMINATED;
            break;

        case XCONN_RUN_RESULT_ERROR_CONTENT_NOT_AUTHORISED:
            pReason = PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT;
            break;

        case XCONN_RUN_RESULT_ERROR_FILE_READ_FAILED:
            pReason = PLAYER_ERROR_REASON_FILE_READ_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_FILE_WRITE_FAILED:
            pReason = PLAYER_ERROR_REASON_FILE_WRITE_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_CDI_DEVICE_ERROR:
            pReason = PLAYER_ERROR_REASON_CDI_DEVICE_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_NOT_ENTITLED:
            pReason = PLAYER_ERROR_REASON_DRM_NOT_ENTITLED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED:
            pReason = PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED;
            break;

        case XCONN_RUN_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED:
            pReason = PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED:
            pReason = PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            pReason = PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED:
            pReason = PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_CONCURRENCY_ERROR:
            pReason = PLAYER_ERROR_REASON_DRM_CONCURRENCY_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_ACCESS_DENIED:
            pReason = PLAYER_ERROR_REASON_DRM_ACCESS_DENIED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_DOMAIN_RESTRICTED:
            pReason = PLAYER_ERROR_REASON_DRM_DOMAIN_RESTRICTED;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_SUBLICENSE_MISSING:
            pReason = PLAYER_ERROR_REASON_DRM_SUBLICENSE_MISSING;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING:
            pReason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING;
            break;

        case XCONN_RUN_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED:
            pReason = PLAYER_ERROR_REASON_DRM_IDENTITY_RENEWAL_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED:
            pReason = PLAYER_ERROR_REASON_PROGRAM_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_HTTP_NETWORK_DOWN:
            pReason = PLAYER_ERROR_REASON_HTTP_NETWORK_DOWN;
            break;


        case XCONN_RUN_RESULT_WARN_EVENT_UNDERFLOW:
            pReason = PLAYER_ERROR_REASON_UNDERFLOW;
            break;

        case XCONN_RUN_RESULT_ERROR_UNKNOWN:
        default:
            pReason = PLAYER_ERROR_REASON_UNKNOWN;
    }

    return pReason;
}

/*---------------------------------------------------------------------------*/
PRVFUNC PLAYER_ERROR_REASON PANEL_ConvertStopResultToUPErrorCode (XCONN_STOP_RESULT stop_result )
/*!<
  \Description: Converts an 48 STOP result to Unfied player error reason
  \Parameters:
        \- stop_result : The 48 STOP result
  \Returns:
      Unfied player error reason
\*---------------------------------------------------------------------------*/
{
    PLAYER_ERROR_REASON pReason;

    switch (stop_result)
    {
        case XCONN_STOP_RESULT_OKAY:
            pReason = PLAYER_ERROR_REASON_OK;
            break;

        case XCONN_STOP_RESULT_WARN_TUNE_FAILED:
            pReason = PLAYER_ERROR_REASON_TUNE_FAILED;
            break;

        case XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE:
            pReason = PLAYER_ERROR_REASON_SERVICE_NON_AVAILABLE;
            break;

        case XCONN_STOP_RESULT_WARN_SERVICE_FAILED:
            pReason = PLAYER_ERROR_REASON_SERVICE_FAILED;
            break;

        case XCONN_STOP_RESULT_WARN_PROGRAM_FAILED:
            pReason = PLAYER_ERROR_REASON_PROGRAM_FAILED;
            break;

        case XCONN_STOP_RESULT_WARN_STREAM_FAILED:
            pReason = PLAYER_ERROR_REASON_SVL_FAIL;
            break;

        case XCONN_STOP_RESULT_WARNING:
        case XCONN_STOP_RESULT_WARN_UNKNOWN:
            pReason = PLAYER_ERROR_REASON_UNKNOWN;
            break;

        case XCONN_STOP_RESULT_WARN_CA:
        case XCONN_STOP_RESULT_ERROR_CA:
             pReason = PLAYER_ERROR_REASON_CA_UNKNOWN;
             break;

        case XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE:
            pReason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
            break;

        case XCONN_STOP_RESULT_ERROR_FILE_FAILED:
             pReason =  PLAYER_ERROR_REASON_FILE_FAILED;
            break;
        /*Errors related to IP(added during Viasat OTT)*/
        case XCONN_STOP_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_REQUEST_TIMED_OUT;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_BAD_SYNTAX:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_BAD_REQUEST;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_PROTOCOL_ERR;
            break;
        case XCONN_STOP_RESULT_ERROR_IP_CONNECT_REQ_FAILED:
            pReason = PLAYER_ERROR_REASON_IP_CONNECT_REQ_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_CONTENT_NOT_FOUND:
            pReason = PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND;
            break;
        case XCONN_STOP_RESULT_ERROR_INVALID_URL:
            pReason = PLAYER_ERROR_REASON_IP_INVALID_URL;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_OBJECT_REDIRECTED:
            pReason = PLAYER_ERROR_REASON_IP_OBJECT_REDIRECTED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_INTERNAL:
            pReason = PLAYER_ERROR_REASON_IP_HTTP_INTERNAL_ERROR;
            break;
        case XCONN_STOP_RESULT_HTTP_SERVER_ERROR:
            pReason = PLAYER_ERROR_REASON_IP_SERVER_ERROR;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_NETWORK_DOWN:
            pReason = PLAYER_ERROR_REASON_IP_NETWORK_DOWN;
            break;
        case XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED:
            pReason = PLAYER_ERROR_REASON_IP_CONNECTION_REFUSED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN:
            pReason = PLAYER_ERROR_REASON_IP_ACCESS_DENIED;
            break;
        case XCONN_STOP_RESULT_ERROR_NAME_LOOKUP_FAILED:
            pReason = PLAYER_ERROR_REASON_IP_DNS_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_CONTENT_GONE:
            pReason = PLAYER_ERROR_REASON_IP_CONTENT_GONE;
            break;
        case XCONN_STOP_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            pReason = PLAYER_ERROR_REASON_IP_ERROR_UNSPECIFIED;
            break;
        case XCONN_STOP_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED:
            pReason = PLAYER_ERROR_REASON_IP_PROTOCOL_NOT_SUPPORTED;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            pReason = PLAYER_ERROR_REASON_ABR_POINTER_FILE_ACQUISITION_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            pReason = PLAYER_ERROR_REASON_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            pReason = PLAYER_ERROR_REASON_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE:
            pReason = PLAYER_ERROR_REASON_ABR_META_DATA_IS_NOT_AVAILABLE;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE:
            pReason = PLAYER_ERROR_REASON_PMT_IS_NOT_AVAILABLE;
            break;
        case XCONN_STOP_RESULT_WARN_EVENT_UNDERFLOW :
            pReason = PLAYER_ERROR_REASON_UNDERFLOW;
            break;
        /*end of errors related to IP(added during Viasat OTT)*/
        case XCONN_STOP_RESULT_WARN_TUNER_DEVICE:
            pReason = PLAYER_ERROR_REASON_TUNER_DEVICE;
            break;
        case XCONN_STOP_RESULT_ERROR_UNKNOWN:
        default:
            pReason = PLAYER_ERROR_REASON_UNKNOWN;
            break;
}

    return pReason;
}

#endif


/*---------------------------------------------------------------------------*/
PRVFUNC XRECORD_REASON PANEL_ConvertConnectResult(XCONN_CONNECT_RESULT connect_result)
/*!<
  \Description: Converts an 48 CONNECT result to a PSC result type
  \Parameters:
        \- run_result : The 48 CONNECT result
  \Returns:
      The PSC result
\*---------------------------------------------------------------------------*/
{
    XRECORD_REASON reason;
    switch (connect_result)
    {
        case XCONN_CONNECT_RESULT_OKAY:
            reason = E_REC_ERR_REASON_OKAY;
            break;

        case XCONN_CONNECT_RESULT_WARN_TUNE_FAILED:
            reason = E_REC_WARN_REASON_TUNE_FAILED;
            break;

        case XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE:
            reason = E_REC_WARN_REASON_SERVICE_NON_AVAILABLE;
            break;

        case XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED:
            reason = E_REC_WARN_REASON_SERVICE_FAILED;
            break;

        case XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED:  /* Yair: Why return err if it's a warning ? */
        case XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE:
            reason = E_REC_ERR_SVL_INDEX_FAIL;
            break;

        case XCONN_CONNECT_RESULT_WARN_STREAM_FAILED:
            reason = E_REC_ERR_SVL_FAIL;
            break;

        case XCONN_CONNECT_RESULT_WARNING:
        case XCONN_CONNECT_RESULT_WARN_PENDING:
            reason = E_REC_WARN_REASON_UNKNOWN;
            break;

        case XCONN_CONNECT_RESULT_WARN_CA:
    case XCONN_CONNECT_RESULT_ERROR_CA:
            reason = E_REC_WARN_REASON_CA_UNKNOWN;
            break;

        case XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE:
            reason = E_REC_ERR_REALIZE_FAIL;
            break;

        case XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE:
            reason = E_REC_ERR_REASON_NO_DISK;
            break;

        case XCONN_CONNECT_RESULT_ERROR_FILE_FAILED:
            reason = E_XREC_ERR_REASON_FILE_ERROR;
            break;

        case XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND:
            reason = E_XREC_ERR_REASON_CONNECTION_ERROR;
            break;
            /*ip related errors added during Viasat OTT*/
        case XCONN_CONNECT_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT:
            reason = E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_BAD_SYNTAX:
            reason = E_XREC_ERR_IP_HTTP_BAD_REQUEST;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED:
            reason = E_XREC_ERR_IP_HTTP_PROTOCOL_ERR;
            break;
        case XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED:
            reason = E_XREC_ERR_IP_CONNECT_REQ_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_CONTENT_NOT_FOUND:
            reason = E_XREC_ERR_IP_CONTENT_NOT_FOUND;
            break;
        case XCONN_CONNECT_RESULT_ERROR_INVALID_URL:
            reason = E_XREC_ERR_IP_INVALID_URL;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_OBJECT_REDIRECTED:
            reason = E_XREC_ERR_IP_OBJECT_REDIRECTED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_INTERNAL:
            reason = E_XREC_ERR_IP_HTTP_INTERNAL_ERROR;
            break;
        case XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR:
            reason = E_XREC_ERR_IP_SERVER_ERROR;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN:
            reason = E_XREC_ERR_IP_NETWORK_DOWN;
            break;
        case XCONN_CONNECT_RESULT_ERROR_CONNECTION_REFUSED:
            reason = E_XREC_ERR_IP_CONNECTION_REFUSED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN:
            reason = E_XREC_ERR_IP_ACCESS_DENIED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_NAME_LOOKUP_FAILED:
            reason = E_XREC_ERR_IP_DNS_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_HTTP_CONTENT_GONE:
            reason = E_XREC_ERR_IP_CONTENT_GONE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            reason = E_XREC_ERR_IP_ERROR_UNSPECIFIED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED:
            reason = E_XREC_ERR_IP_PROTOCOL_NOT_SUPPORTED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            reason = E_XREC_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            reason = E_XREC_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            reason = E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE:
            reason = E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE:
            reason = E_XREC_ERR_PMT_IS_NOT_AVAILABLE;
            break;
            /*end of ip related errors added during Viasat OTT*/
        case XCONN_CONNECT_RESULT_ERROR_MAX_SESSION_REACHED:
            reason = E_XREC_ERR_IP_MAX_SESSION_REACHED;
            break;
        case XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE:
            reason = E_XREC_WARN_REASON_TUNER_DEVICE;
            break;
        case XCONN_CONNECT_RESULT_ERROR_DECODER_CONFIG_FAIL:
            reason = E_XREC_ERR_REASON_CODEC_CONFIG_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL:
            reason = E_XREC_ERR_REASON_TUNER_CONFIG_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_FILEPRODUCER_CONFIG_FAIL:
            reason = E_XREC_ERR_REASON_FILE_SRC_CONFIG_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_DEMUX_INIT_FAIL:
            reason = E_XREC_ERR_REASON_DEMUX_INIT_FAILED;
            break;
        case XCONN_CONNECT_RESULT_ERROR_UNKNOWN:
        default:
            reason = E_REC_ERR_REASON_UNKNOWN;
            break;

    }
    return reason;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XRECORD_REASON PANEL_ConvertRunResult(XCONN_RUN_RESULT run_result)
/*!<
  \Description: Converts an 48 RUN result to a PSC result type
  \Parameters:
        \- run_result : The 48 RUN result
  \Returns:
      The PSC result
\*---------------------------------------------------------------------------*/
{
    XRECORD_REASON reason;
    switch (run_result)
    {
        case XCONN_RUN_RESULT_OKAY:
        case XCONN_RUN_RESULT_EVENT_UNDERFLOW_RECOVERED:
            reason = E_REC_ERR_REASON_OKAY;
            break;

        case XCONN_RUN_RESULT_WARNING:
            reason = E_REC_WARN_REASON_UNKNOWN;
            break;

        case XCONN_RUN_RESULT_WARN_CA:
        case XCONN_RUN_RESULT_ERROR_CA:
            reason = E_XREC_WARN_REASON_CA_NORUN;
            break;

        case XCONN_RUN_RESULT_ERROR_FILE_FAILED:
            reason = E_XREC_ERR_REASON_FILE_ERROR;
            break;

        case XCONN_RUN_RESULT_WARN_TUNE_FAILED:
            reason = E_REC_WARN_REASON_TUNE_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE:
            reason = E_REC_ERR_REASON_NO_DISK;
            break;

        case XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED:
            reason = E_REC_ERR_SVL_INDEX_FAIL;
            break;

        case XCONN_RUN_RESULT_ERROR_STREAM_FAILED:
            reason = E_REC_ERR_SVL_FAIL;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_401_UNAUTHORIZED:
            reason = E_XREC_ERR_VOD_401_UNAUTHORIZED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_402_PAYMENT_REQUIRED:
            reason = E_XREC_ERR_VOD_402_PAYMENT_REQUIRED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_404_NOT_FOUND:
            reason = E_XREC_ERR_VOD_404_NOT_FOUND;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_414_URI_TOO_LONG:
            reason = E_XREC_ERR_VOD_414_URI_TOO_LONG;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_451_INVALID_PARAMETER:
            reason = E_XREC_ERR_VOD_451_INVALID_PARAMETER;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_453_NO_BANDWIDTH:
            reason = E_XREC_ERR_VOD_453_NO_BANDWIDTH;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_457_INVALID_RANGE:
            reason = E_XREC_ERR_VOD_457_INVALID_RANGE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_462_DESTINATION_UNREACH:
            reason = E_XREC_ERR_VOD_462_DESTINATION_UNREACH;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_CLIENT_ERROR:
            reason = E_XREC_ERR_VOD_UNEXPECTED_CLIENT_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_500_INTERNAL_SERVER_ERROR:
            reason = E_XREC_ERR_VOD_500_INTERNAL_SERVER_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_501_NOT_IMPLEMENTED:
            reason = E_XREC_ERR_VOD_501_NOT_IMPLEMENTED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_502_BAD_GATEWAY:
            reason = E_XREC_ERR_VOD_502_BAD_GATEWAY;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_503_SERVICE_UNAVAILABLE:
            reason = E_XREC_ERR_VOD_503_SERVICE_UNAVAILABLE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_504_GATEWAY_TIMEOUT:
            reason = E_XREC_ERR_VOD_504_GATEWAY_TIMEOUT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_505_RTSP_VERSION_NOT_SUPPORT:
            reason = E_XREC_ERR_VOD_505_RTSP_VERSION_NOT_SUPPORT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_551_OPTION_NOT_SUPPORT:
            reason = E_XREC_ERR_VOD_551_OPTION_NOT_SUPPORT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_SERVER_ERROR:
            reason = E_XREC_ERR_VOD_UNEXPECTED_SERVER_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_2401_TICKET_EXPIRED:
            reason = E_XREC_ERR_VOD_2401_TICKET_EXPIRED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_4400_ERROR_READING_CONTENT:
            reason = E_XREC_ERR_VOD_4400_ERROR_READING_CONTENT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_5200_RESOURCE_UNAVAILABLE:
            reason = E_XREC_ERR_VOD_5200_RESOURCE_UNAVAILABLE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_5402_CLIENT_TERMINATED:
            reason = E_XREC_ERR_VOD_5402_CLIENT_TERMINATED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_5403_SERVER_SHUTDOWN:
            reason = E_XREC_ERR_VOD_5403_SERVER_SHUTDOWN;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_5502_INTERNAL_SERVER_ERROR:
            reason = E_XREC_ERR_VOD_5502_INTERNAL_SERVER_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_ANNOUNCE_CODE:
            reason = E_XREC_ERR_VOD_UNEXPECTED_ANNOUNCE_CODE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_HEART_BEAT_TIMEOUT:
            reason = E_XREC_ERR_VOD_HEART_BEAT_TIMEOUT;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_HEART_BEAT_ERROR:
            reason = E_XREC_ERR_VOD_HEART_BEAT_ERROR;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INVALID_REQUEST_SIGNATURE:
            reason = E_XREC_ERR_VOD_CA_INVALID_REQUEST_SIGNATURE;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED:
            reason = E_XREC_ERR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_1:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_1;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_2:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_2;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_3:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_3;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_4:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_4;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_5:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_5;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_6:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_6;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_7:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_7;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_8:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_8;
            break;

        case XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_9:
            reason = E_XREC_ERR_VOD_CA_INTERNAL_ERROR_9;
            break;

        case XCONN_RUN_RESULT_WARN_TUNER_DEVICE:
            reason = E_XREC_WARN_REASON_TUNER_DEVICE;
            break;

        case XCONN_RUN_RESULT_ERROR_PLAYBACK_START_FAIL:
            reason = E_XREC_ERR_REASON_START_FAILED;
            break;

        case XCONN_RUN_RESULT_ERROR_START_RECORD_FAIL:
            reason = E_XREC_ERR_REASON_START_FAILED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            reason = E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_NOT_ENTITLED:
            reason = E_XREC_WARN_DRM_NOT_ENTITLED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED:
            reason = E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED:
            reason = E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
            reason = E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED:
            reason = E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            reason = E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_CONCURRENCY_ERROR:
            reason = E_XREC_WARN_DRM_CONCURRENCY_ERROR;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_ACCESS_DENIED:
            reason = E_XREC_WARN_DRM_ACCESS_DENIED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_DOMAIN_RESTRICTED:
            reason = E_XREC_WARN_DRM_DOMAIN_RESTRICTED;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR:
            reason = E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            reason = E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_SUBLICENSE_MISSING:
            reason = E_XREC_WARN_DRM_SUBLICENSE_MISSING;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING :
            reason = E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING;
            break;


        case XCONN_RUN_RESULT_WARN_DRM_SEC_DEVICE_ERROR:
            reason = E_XREC_WARN_DRM_SEC_DEVICE_ERROR;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL:
            reason = E_XREC_WARN_DRM_LAUNCH_SDLL_FAIL;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA:
            reason = E_XREC_WARN_DRM_MISSING_ACTIVATION_DATA;
            break;

        case XCONN_RUN_RESULT_WARN_DRM_NO_DEVICE_ERROR:
            reason = E_XREC_WARN_DRM_NO_DEVICE_ERROR;
            break;
    case XCONN_RUN_RESULT_WARN_UNKNOWN_CAS:
        reason = E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE;
        break;

#ifdef FEATURE_USB_CAM
        case XCONN_RUN_RESULT_OKAY_TO_RESUME:
            reason = E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE;
            break;
#endif /* FEATURE_USB_CAM */

        case XCONN_RUN_RESULT_ERROR_UNKNOWN:
        default:
            reason = E_REC_ERR_REASON_UNKNOWN;
            break;
    }
    return reason;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XRECORD_REASON PANEL_ConvertStopResult(XCONN_STOP_RESULT stop_result)
/*!<
  \Description: Converts an 48 STOP result to a PSC result type
  \Parameters:
        \- stop_result : The 48 STOP result
  \Returns:
      The PSC result
\*---------------------------------------------------------------------------*/
{
    XRECORD_REASON reason;
    switch (stop_result)
    {
        case XCONN_STOP_RESULT_OKAY:
            reason = E_REC_ERR_REASON_OKAY;
            break;

        case XCONN_STOP_RESULT_WARN_TUNE_FAILED:
            reason = E_REC_WARN_REASON_TUNE_FAILED;
            break;

        case XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE:
            reason = E_REC_WARN_REASON_SERVICE_NON_AVAILABLE;
            break;

        case XCONN_STOP_RESULT_WARN_SERVICE_FAILED:
            reason = E_REC_WARN_REASON_SERVICE_FAILED;
            break;

        case XCONN_STOP_RESULT_WARN_PROGRAM_FAILED:
            reason = E_REC_ERR_SVL_INDEX_FAIL;
            break;

        case XCONN_STOP_RESULT_WARN_STREAM_FAILED:
            reason = E_REC_ERR_SVL_FAIL;
            break;

        case XCONN_STOP_RESULT_WARNING:
        case XCONN_STOP_RESULT_WARN_UNKNOWN:
            reason = E_REC_WARN_REASON_UNKNOWN;
            break;

        case XCONN_STOP_RESULT_WARN_CA:
        case XCONN_STOP_RESULT_ERROR_CA:
             reason = E_XREC_WARN_REASON_CA_STOPPED;
             break;

        case XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE:
            reason = E_REC_ERR_REASON_NO_DISK;
            break;

        case XCONN_STOP_RESULT_ERROR_FILE_FAILED:
          reason =  E_XREC_ERR_REASON_FILE_ERROR;
            break;
        /*Errors related to IP(added during Viasat OTT)*/
        case XCONN_STOP_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT:
            reason = E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_BAD_SYNTAX:
            reason = E_XREC_ERR_IP_HTTP_BAD_REQUEST;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED:
            reason = E_XREC_ERR_IP_HTTP_PROTOCOL_ERR;
            break;
        case XCONN_STOP_RESULT_ERROR_IP_CONNECT_REQ_FAILED:
            reason = E_XREC_ERR_IP_CONNECT_REQ_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_CONTENT_NOT_FOUND:
            reason = E_XREC_ERR_IP_CONTENT_NOT_FOUND;
            break;
        case XCONN_STOP_RESULT_ERROR_INVALID_URL:
            reason = E_XREC_ERR_IP_INVALID_URL;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_OBJECT_REDIRECTED:
            reason = E_XREC_ERR_IP_OBJECT_REDIRECTED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_INTERNAL:
            reason = E_XREC_ERR_IP_HTTP_INTERNAL_ERROR;
            break;
        case XCONN_STOP_RESULT_HTTP_SERVER_ERROR:
            reason = E_XREC_ERR_IP_SERVER_ERROR;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_NETWORK_DOWN:
            reason = E_XREC_ERR_IP_NETWORK_DOWN;
            break;
        case XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED:
            reason = E_XREC_ERR_IP_CONNECTION_REFUSED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN:
            reason = E_XREC_ERR_IP_ACCESS_DENIED;
            break;
        case XCONN_STOP_RESULT_ERROR_NAME_LOOKUP_FAILED:
            reason = E_XREC_ERR_IP_DNS_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_CONTENT_GONE:
            reason = E_XREC_ERR_IP_CONTENT_GONE;
            break;
        case XCONN_STOP_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            reason = E_XREC_ERR_IP_ERROR_UNSPECIFIED;
            break;
        case XCONN_STOP_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED:
            reason = E_XREC_ERR_IP_PROTOCOL_NOT_SUPPORTED;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            reason = E_XREC_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            reason = E_XREC_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            reason = E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE:
            reason = E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE;
            break;
        case XCONN_STOP_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE:
            reason = E_XREC_ERR_PMT_IS_NOT_AVAILABLE;
            break;
        case XCONN_STOP_RESULT_WARN_EVENT_UNDERFLOW :
            reason = E_XREC_ERR_EVENT_UNDERFLOW;
            break;
        /*end of errors related to IP(added during Viasat OTT)*/
        case XCONN_STOP_RESULT_WARN_TUNER_DEVICE:
            reason = E_XREC_WARN_REASON_TUNER_DEVICE;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            reason = E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_NOT_ENTITLED:
            reason = E_XREC_WARN_DRM_NOT_ENTITLED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED:
            reason = E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED:
            reason = E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
            reason = E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED:
            reason = E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            reason = E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_CONCURRENCY_ERROR:
            reason = E_XREC_WARN_DRM_CONCURRENCY_ERROR ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_ACCESS_DENIED:
            reason = E_XREC_WARN_DRM_ACCESS_DENIED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_DOMAIN_RESTRICTED:
            reason = E_XREC_WARN_DRM_DOMAIN_RESTRICTED ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR:
            reason = E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            reason = E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_SUBLICENSE_MISSING:
            reason = E_XREC_WARN_DRM_SUBLICENSE_MISSING ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING :
            reason = E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING ;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_SEC_DEVICE_ERROR:
            reason = E_XREC_WARN_DRM_SEC_DEVICE_ERROR;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL:
            reason = E_XREC_WARN_DRM_LAUNCH_SDLL_FAIL;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA:
            reason = E_XREC_WARN_DRM_MISSING_ACTIVATION_DATA;
            break;

        case XCONN_STOP_RESULT_WARN_DRM_NO_DEVICE_ERROR:
            reason = E_XREC_WARN_DRM_NO_DEVICE_ERROR;
            break;

        case XCONN_STOP_RESULT_ERROR_UNKNOWN:
        default:
            reason = E_REC_ERR_REASON_UNKNOWN;
            break;
    }
    return reason;
}


/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Connected
(
    _in_ XCONNECTION connection,
    _in_ XCONN_CONNECT_RESULT reason
)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Connected")
    PANEL_MESSAGE msg;


    XDEBUG_LOW_REPORT_2 (0u, "connection:%d reason:%d", connection, reason );
    XDEBUG_EAPIENTER_2(0u,"xcon:%u, reason:%d",connection, reason);

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_CONNECT;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_REASON    (&msg) = reason;

    PANEL_SendMsgInternal   (&msg);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Running (
                    _in_ XCONNECTION connection,
                    _in_ XCONN_RUN_RESULT reason
)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Running")
    PANEL_MESSAGE msg;

    XDEBUG_EAPIENTER_2(0u,"xcon:%u, reason:%d",connection, reason);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d reason:%d", connection, reason );

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_RUN;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_REASON    (&msg) = reason;

    PANEL_SendMsgInternal   (&msg);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Stopped (_in_ XCONNECTION connection, _in_ XCONN_STOP_RESULT reason)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Stopped")
    PANEL_MESSAGE msg;

    XDEBUG_EAPIENTER_2(0u,"xcon:%u, reason:%d",connection, reason);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d reason:%d", connection, reason );

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_STOP;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_REASON    (&msg) = reason;

    PANEL_SendMsgInternal   (&msg);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Disconnected
(
    _in_ XCONNECTION connection,
    _in_ XCONN_DISCONNECT_RESULT reason
)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Disconnected")
    PANEL_MESSAGE msg;

    XDEBUG_EAPIENTER_2(0u,"xcon:%u, reason:%d",connection, reason);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d reason:%d", connection, reason );

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_DISCONNECT;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_REASON    (&msg) = reason;

    PANEL_SendMsgInternal   (&msg);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Eof (_in_ XCONNECTION connection, _in_ XEOF_POSITION position)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Eof")
    PANEL_MESSAGE msg;

    XDEBUG_EAPIENTER_2(0u,"xcon:%u, position:%d",connection, position);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d position:%d", connection, position );

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_EOF;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_EOF_POSITION  (&msg) = position;

    PANEL_SendMsgInternal   (&msg);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if (IsEMSReviewBufferHandlingRequested())
    {
        EMS_SRV_MSG             msg={0};
        XDEBUG_LOW_REPORT_1 (0u, "Sending Message to EMS PB position [%d]",position);
        msg.msg_class =E_EMS_SRV_CLASS_REVIEW_BUFFER_PLAYBACK_STATUS;
        msg.type = E_EMS_SRV_MSG_CLASS_TYPE_RB_PLAY_SPEED;
        msg.info.ems_rb_playback_info.EOF_Position=position;
        EMS_SRV_SendMessage(&msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Speed (_in_ XCONNECTION connection,
                                       _in_ XLONG speed,
                                       _in_ XULONG      request_tag)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Speed")
    PANEL_MESSAGE msg;

    XDEBUG_EAPIENTER_3(0u,"xcon:%u, speed:%d, req_tag:%u",connection, speed, request_tag);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d speed:%d", connection, speed );

    /* Let's handle this message from the panel's task .. */

    switch (request_tag)
    {
        case PANEL_SPEED_SET_TAG:
            PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_SET_SPEED;
            break;

        case PANEL_SPEED_GET_TAG:
            PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_GET_SPEED;
            break;

        case PANEL_SPEED_UNSOLICITED_TAG:
            PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_UNSO_SPEED;
            break;

        default:
            XDEBUG_ASSERT_ZERO("Unknown request tag");

    }

    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_SPEED     (&msg) = speed;

    PANEL_SendMsgInternal   (&msg);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Duration (_in_ XCONNECTION connection,
                                          _in_ XULONG duration,
                                          _in_ XULONG      request_tag)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Duration")
    PANEL_MESSAGE msg;
    XDEBUG_EAPIENTER_3(0u,"xcon:%u, duration:%d, req_tag:%u",connection, duration, request_tag);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d duration:%d", connection, duration);

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_SET_DURATION;
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_XCON      (&msg) = connection;
    PANEL_MSG_DURATION     (&msg) = duration;

    PANEL_SendMsgInternal   (&msg);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_Position (_in_ XCONNECTION  connection,
                                          _in_ XDURATION  /*of type XLONG*/     pos_milli,
                                          _in_ XULONG       request_tag)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_Position")
    PANEL_MESSAGE msg;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_3(0u,"xcon:%u, pos_milli:%d, req_tag:%u",connection, pos_milli, request_tag);
    XDEBUG_LOW_REPORT_2 (0u, "connection:%d pos_milli:%d", connection, pos_milli );

    /* Let's handle this message from the panel's task .. */

    switch (request_tag)
    {
        case PANEL_OFFSET_SET_TAG:
            PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_SET_POS;
            break;

        case PANEL_OFFSET_GET_TAG:
            PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_GET_POS;
            break;

        case PANEL_OFFSET_UNSOLICITED_TAG:
            PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_48_UNSO_POS;
            break;

        default:
            stat = XSTATUS_ERROR;
            break;

    }

    if(stat == X_OK)
    {
        PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
        PANEL_MSG_XCON      (&msg) = connection;
        PANEL_MSG_OFFSET    (&msg) = pos_milli;
        PANEL_SendMsgInternal   (&msg);
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS PANEL_PowerDeviceInit (void){
    XDEBUG_DEFINE_FUNC("PANEL_PowerDeviceInit")

    XSTATUS stat = X_OK;
    int i,j;

    /* - init drives struct (empty at start) */
    for (i=0;i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;++i){
        driveHandles[i].phLDevice=XDEVMAN_ILLEGAL_HANDLE;
        for (j=0;j<E_XPVR_DRIVE_USER_LAST;++j)
            driveHandles[i].driveUsageCounter[j]=0;
    }

    /* - init Device Users handles (for XDEVMAN's API) */
    XDEVMAN_AddDevicesUser((XCHAR *)"PVR_RECORD & PVR_RB_CAS & PVP_DISK", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &phDeviceUser[E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK]);
    XDEBUG_LOW_REPORT_1(0u,"Added user PVR_RECORD & PVR_RB_CAS & PVP_DISK to XDEVMAN, phDeviceUser=%d",phDeviceUser[E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK]);
    XDEVMAN_AddDevicesUser((XCHAR *)"PVP_PLAY", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &phDeviceUser[E_XPVR_DRIVE_USER_PLAY]);
    XDEBUG_LOW_REPORT_1(0u,"Added user PVP_PLAY to XDEVMAN, phDeviceUser=%d",&phDeviceUser[E_XPVR_DRIVE_USER_PLAY]);
    return stat;
        }

/*===========================================================================*/
PRVFUNC XSTATUS PANEL_PowerDeviceTerm (void){
    XDEVMAN_RemoveDevicesUser(phDeviceUser[E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK], E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
    XDEVMAN_RemoveDevicesUser(phDeviceUser[E_XPVR_DRIVE_USER_PLAY], E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
    return X_OK;
    }

/*===========================================================================*/
PKGFUNC XSTATUS PANEL_PowerDeviceON (_in_ XPVR_DRIVE_USER deviceUserIndex,
                         _in_ XPVR_DRIVE_HANDLE driveHandle){
    XDEBUG_DEFINE_FUNC("PANEL_PowerDeviceON")
    XSTATUS stat = X_OK;
    XBOOL needToON = XFALSE;

    XDEBUG_LOW_REPORT_2(0u,"On. deviceUserIndex=%d driveHandle=%d",deviceUserIndex,driveHandle);
    XDEBUG_ASSERT(driveHandle<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES); /* TBD: Change/Merge with External */
    XDEBUG_ASSERT(driveHandle>=0);

    PANEL_Lock();
    /* - update counter */
    needToON = I2XBOOL(driveHandles[driveHandle].driveUsageCounter[deviceUserIndex] == 0);
    ++driveHandles[driveHandle].driveUsageCounter[deviceUserIndex];
    /* - if counter was 0, turn ON (will turn ON if was OFF) */
    if (needToON == XTRUE){
        /* -- turning ON*/
        stat = XDEVMAN_SetDeviceNeed(phDeviceUser[deviceUserIndex],
            driveHandles[driveHandle].phLDevice, XDEVMAN_DEVICE_NEED_SHARE);
        if (stat == X_OK){
            /* -- wait for device to be ready */
            stat = XDEVMAN_WaitForDeviceIsReadyForUser(phDeviceUser[deviceUserIndex], driveHandles[driveHandle].phLDevice, PANEL_WAIT_DEVICE_TIMEOUT);
            if(stat!=X_OK){
            XDEBUG_ERROR_2(0u,"ERROR - XDEVMAN_WaitForDeviceIsReadyForUser() for phLDevice=%d failed! stat=%d\n",
                driveHandles[driveHandle].phLDevice
                ,stat);
        }
    }
    }
    PANEL_Unlock();

    XDEBUG_LOW_REPORT_2(0u,"On. counter=%d,stat=%d",(unsigned short)driveHandles[driveHandle].driveUsageCounter[deviceUserIndex],stat);

    return stat;
} /* powerDeviceON */

/*===========================================================================*/
PKGFUNC XSTATUS PANEL_PowerDeviceOFF (_in_ XPVR_DRIVE_USER deviceUserIndex,
                         _in_ XPVR_DRIVE_HANDLE driveHandle){
    XDEBUG_DEFINE_FUNC("PANEL_PowerDeviceOFF")
    XSTATUS stat = X_OK;
    XBOOL needToOFF = XTRUE;

    if (driveHandle>=0){ /* if there was no ON, no need for OFF */
        XDEBUG_LOW_REPORT_2(0u,"Off. deviceUserIndex=%d driveHandle=%d",deviceUserIndex,driveHandle);
        XDEBUG_ASSERT(driveHandle<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES); /* TBD: Change/Merge with External */
        XDEBUG_ASSERT(driveHandles[driveHandle].driveUsageCounter[deviceUserIndex] > 0);

        PANEL_Lock();

        /* - update counter */
        --driveHandles[driveHandle].driveUsageCounter[deviceUserIndex];
        needToOFF = I2XBOOL(driveHandles[driveHandle].driveUsageCounter[deviceUserIndex] == 0);

        /* - if counter becomes 0, turn OFF */
        if (needToOFF==XTRUE){
            stat = XDEVMAN_SetDeviceNeed(phDeviceUser[deviceUserIndex],
                    driveHandles[driveHandle].phLDevice,
                    XDEVMAN_DEVICE_NEED_NONE);
        }
        PANEL_Unlock();
        XDEBUG_LOW_REPORT_2(0u,"Off. counter=%d,stat=%d",driveHandles[driveHandle].driveUsageCounter[deviceUserIndex],stat);
}
    return stat;
} /* powerDeviceOFF */

/*===========================================================================*/
PKGFUNC XSTATUS PANEL_FindDriveHandle( _in_ XUCHAR* driveLetter,
                                      _out_ XPVR_DRIVE_HANDLE* driveHandle){
    XDEBUG_DEFINE_FUNC("PANEL_FindDriveHandle")
    XSTATUS stat = X_OK;
    XBOOL found=XFALSE;

    XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevice = XDEVMAN_ILLEGAL_HANDLE;
    XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO dev_info;
    PANEL_Lock();
    /* Abstract: Find the driveHandle of the given driveLetter.
    look in driveHandles, if not found, get it from XDEVMAN (and insert it to driveHandle). */

    /* - Searching the needed XDEVMAN_LOGICAL_DEVICE_HANDLE in driveHandles
     * if not found (in the driveHandles array), it should always arrive to empty
     * hanlde in the array (driveHandles[driveHandle].phLDevice==XDEVMAN_ILLEGAL_HANDLE)
     */
    for (*driveHandle = 0;driveHandles[*driveHandle].phLDevice!=XDEVMAN_ILLEGAL_HANDLE && found==XFALSE &&
         *driveHandle<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES ;++(*driveHandle)){
        if (strcmp((const char *)driveHandles[*driveHandle].driveLetter,(const char *)driveLetter)==0){
            found = XTRUE;
            break;
        }
    }
    /* bugs can cause overflow.
    TBD - to change when is merged with external disk code */
    if (*driveHandle>=XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES){
        XDEBUG_ASSERT(*driveHandle<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES);
    }
    /*
     *  - if not found in driveHandles,
     * Searching the needed XDEVMAN_LOGICAL_DEVICE_HANDLE in XDEVMAN
     * (code copied from 29.0.10's PANEL_PowerDeviceON)
     */
    if (found == XFALSE){
    dev_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER;
    /* TBD - to change when is merged with external disk code */
    strcpy((char *)(dev_info.value.driveLetter), (char *)driveLetter);
        /* -- the search itself */
    stat = XDEVMAN_FindLogicalDeviceHandle(&dev_info, &phLDevice);
        if(stat!=X_OK){
        XDEBUG_ERROR_2(0u,"ERROR - XDEVMAN_FindLogicalDeviceHandle(phLDevice=%d) failed with stat=%d \n",
                phLDevice,stat);
    }
        /* - Adding the found handle */
        if(stat==X_OK){
            driveHandles[*driveHandle].phLDevice=phLDevice;
            strcpy((char *)driveHandles[*driveHandle].driveLetter,(char *)driveLetter);
        }
    }
    PANEL_Unlock();
    return stat;
}




#ifdef PANEL_CONFIG_DEBUG_ON

/* Debug functions */
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PANEL_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC("")
    unsigned short con_entry;
    unsigned short tuner_index;

    XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG , "---------- Panel Debug Display ---------");

    XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG, "%-4s %-9s %-27s", "XCon", "Con Id", "State");
    XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG, "%-4s %-9s %-27s", "----", "------", "-----");

    for (con_entry = 0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
    {
        if (!PANEL_IsInUse(con_entry))
            continue;

        XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG,"%-4d %-9s %-27s",
            cons[con_entry].xcon,
            TYPE2STR_XConnID(cons[con_entry].con_id) + 8,
            PANEL_STATE_2_STR(cons[con_entry].state) + 12);
    }

    XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG,"---------------------------------------------");

    XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG,"%-8s %-10s", "Tuner", "Status");
    XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG,"%-8s %-10s", "-----", "------");

    for (tuner_index = 0; tuner_index < MAX_TUNERS; tuner_index++)
    {
            XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG,"%-8s %-10s",
            TYPE2STR_PanelTuner(signal_info[tuner_index].tuner) + 6,
            TYPE2STR_PanelSignalStatus(signal_info[tuner_index].status)+20);
    }

    return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetDebugString(_in_  int countRequested,
                                     _out_ char *str)
{
    unsigned short con_entry;
    int count = 0;

    for (con_entry=0; con_entry<PANEL_MAX_XCONNECTIONS; con_entry++)
    {
        if (PANEL_IsInUse(con_entry))
        {
            if (countRequested == count)
            {
                sprintf(str, "%-4ld %-9s %-27s",
                        cons[con_entry].xcon,
                        TYPE2STR_XConnID(cons[con_entry].con_id) + 8,
                        PANEL_STATE_2_STR(cons[con_entry].state) + 12);

                return X_OK;
            }

            count++;
        }
    }
    return XSTATUS_ERROR;
}

#endif


/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_MdiCloseFilesCallback(
                        XCONNECTION           connectionHandle,
                        unsigned int          contextMode)
/*!<
  \Description: MDI callback to notify that files have been closed.
  \Parameters:
      \- directoryHandle : The file name
      \- contextMode :     Record / Play
      \- cookie :          Xconnection was stored in the unser data.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_MdiCloseFilesCallback")

    PANEL_MESSAGE msg;

    XDEBUG_HIGH_REPORT_2(0u,"PANEL_MdiCloseFilesCallback called. xcon:%u, context_mode:%d",
        connectionHandle, contextMode);

    if (contextMode == META_SRV_RECORD_MODE) {

        /* Let's handle this message from the panel's task .. */
        PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
        PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_MDI_CLOSED_FILES;
        PANEL_MSG_XCON      (&msg) = (XCONNECTION)connectionHandle;

        PANEL_SendMsgInternal   (&msg);
    }
}

//==================================================================================================

XSTATUS X48_GetXconnExtendedInfo (
                _in_  XCONNECTION xconnection,
                _in_  XCONN_EXT_INFO_TYPE xcon_ext_info_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info) {


    XDEBUG_DEFINE_FUNC("X48_GetXconnExtendedInfo")


    XSTATUS stat = X_OK;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    PLAY_HANDLE   play_handle   = PLAY_HANDLE_ILLEGAL;
#endif
    XBOOL isManRec = XFALSE, is_to_be_stored = XFALSE, isRB = XFALSE, isMRDVR = XFALSE, isAppended = XFALSE, isResumed = XFALSE;
    RECORD_HANDLE rec_handle;
    XUSHORT con_entry;
    LIVE_HANDLE Live_handle;
    PANEL_XCON_TYPE pxcon_type;
    XDURATION position_in_ms;
#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    PPLAY_HANDLE  pplay_handle   = PPLAY_HANDLE_ILLEGAL;
#endif
    XSTREAM_DEFINITION_TYPE streamDefinitionType = XSTREAM_DEFINITION_TYPE_UNDEF;

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
    HTTPPLAY_HANDLE httpPlay_handle;
    XULONG hnspSession_Hdl;
    XLONG hnspConID;
    XCON_CONTENT_TYPE hnspContentType = CONTENT_TYPE_LAST;
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XBOOL   is_boundary_is_set = XFALSE;
#endif
    XDECODER_TYPE decoder_type = XDECODER_TYPE_DEFAULT;
    XLOCATOR *src_locator;
    XDEBUG_HIGH_REPORT_2(0u,"X48_GetXconnExtendedInfo called. xcon:%u, xcon_type:%d",
        xconnection, xcon_ext_info_type);

    stat = PANEL_GetXConType( xconnection,&pxcon_type);

#ifdef XTVSER_FEATURE_DRM_ABR_VOD

    if(xcon_ext_info_type == ABR_VOD_CONFIG_INFO)
    {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        if(pxcon_type == PANEL_XCON_TYPE_PLAY)
        {
            stat = Play_FindByXcon(xconnection,PLAY_HANDLE_ILLEGAL,&play_handle);
            if(stat == X_OK)
            {
                stat =  Play_GetABRconfigParams(play_handle, xconn_ext_info);
            }
        }
#else
        if(pxcon_type == PANEL_XCON_TYPE_UPLAY)
        {
            stat = PPlay_FindByXcon(xconnection,PPLAY_HANDLE_ILLEGAL,&pplay_handle);
            if(stat == X_OK)
            {
                stat =  PPlay_GetABRconfigParams(pplay_handle, xconn_ext_info);
            }
        }
#endif
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
        /* Need to get the config info from ABR Session */
        else if(pxcon_type == PANEL_XCON_TYPE_ABRCONTENT )
        {
            stat = AbrcontGetVODXconInfo(xconnection,xconn_ext_info);
        }
#endif
    }
    else
#else /* Clear Content */
    if(xcon_ext_info_type == ABR_VOD_CONFIG_INFO)
    {
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
        /* Need to get the config info from ABR Session */
         if(pxcon_type == PANEL_XCON_TYPE_ABRCONTENT )
        {
            stat = AbrcontGetVODXconInfo(xconnection,xconn_ext_info);
        }
#endif
    }
    else
#endif


#ifdef XTVSER_FEATURE_HTTP_NONTS_PLAYBACK
    if(xcon_ext_info_type==NON_TS_PLAYBACK_INFO)
    {
        stat = HTTPNonTSPlay_GetPlayackInfo(xconnection, xconn_ext_info);
    }
    else
#endif
    if(xcon_ext_info_type == PLAYBACK_EXT_INFO)
    {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        if(pxcon_type == PANEL_XCON_TYPE_PLAY)
        {
            stat = Play_FindByXcon(xconnection,PLAY_HANDLE_ILLEGAL,&play_handle);
            if(stat == X_OK)
            {
                stat = Play_sessionisRB(play_handle,&isRB);
            }
            else
            {
                return XSTATUS_NO_MATCH;
            }
            if(stat == X_OK)
            {
                stat = Play_GetStreamDefinitionType(play_handle, &streamDefinitionType);
                if (stat == X_OK)
                {
                    xconn_ext_info->INFO.playback.stream_video_type = streamDefinitionType;
                }
            }
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            if(stat == X_OK)
            {
                stat = play_IsResumed(play_handle, &isResumed);
                xconn_ext_info->INFO.playback.is_resume = isResumed;
            }

            if(stat == X_OK)
            {
                if(isResumed)
                {
                    stat = Play_GetInitialPosition(play_handle, &position_in_ms);
                    xconn_ext_info->INFO.playback.position = position_in_ms;
                }
            }
#endif /*XTVSER_FEATURE_PVR_WITH_DRM*/

            if(stat == X_OK)
            {
                if(isRB == XTRUE)
                {
                    xconn_ext_info->INFO.playback.playback_content_type= CONTENT_TYPE_RB;
                    return XSTATUS_OK;
                }
            }

            if(stat == X_OK)
            {
                stat = play_sessionisMRDVR(play_handle, &isMRDVR);
            }

            if(stat == X_OK)
            {
                stat = play_sessionisMANREC(play_handle, &isManRec);
            }

            if(stat == X_OK)
            {
                if(isMRDVR)
                {
                    if(isManRec)
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_MRDVR_TBR;
                    }
                    else
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_MRDVR_EBR;
                    }
                }
                else
                {
                    if(isManRec == XTRUE)
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_TBR;
                    }
                    else
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_EBR;
                    }
                }
            }
        }
#else
        if(pxcon_type == PANEL_XCON_TYPE_UPLAY)
        {
            stat = PPlay_FindByXcon(xconnection,PPLAY_HANDLE_ILLEGAL,&pplay_handle);
            if(stat == X_OK)
            {
                stat = PPlay_GetInitialPosition(pplay_handle,&isResumed,&position_in_ms);
                if(stat == X_OK)
                {
                    xconn_ext_info->INFO.playback.is_resume = isResumed;
                    if(isResumed)
                    {
                        xconn_ext_info->INFO.playback.position = position_in_ms;
                    }
                }
            }

            if(stat == X_OK)
            {
                stat = PPlay_GetStreamDefinitionType(pplay_handle, &streamDefinitionType);
                if (stat == X_OK)
                {
                    xconn_ext_info->INFO.playback.stream_video_type = streamDefinitionType;
                }
            }

            if(stat == X_OK)
            {
                stat = PPlay_sessionisRB(pplay_handle, &isRB);
                if(isRB == XTRUE)
                {
                    xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_RB;
                    return XSTATUS_OK;
                }
            }

            if(stat == X_OK)
            {
                stat = PPlay_IsMRDVR(pplay_handle, &isMRDVR);
            }

            if(stat == X_OK)
            {
                stat = PPlay_isMANREC(pplay_handle, &isManRec);
            }

            if(stat == X_OK)
            {
                if(isMRDVR)
                {
                    if(isManRec)
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_MRDVR_TBR;
                    }
                    else
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_MRDVR_EBR;
                    }
                }
                else
                {
                    if(isManRec == XTRUE)
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_TBR;
                    }
                    else
                    {
                        xconn_ext_info->INFO.playback.playback_content_type = CONTENT_TYPE_EBR;
                    }
                }
            }
        }
#endif
    }
    else if (xcon_ext_info_type == RECORD_EXT_INFO)
    {
        stat = Record_FindByXcon(xconnection,RECORD_HANDLE_ILLEGAL,&rec_handle);

        if(stat == X_OK)
        {
            stat = Record_PROG_is_to_be_stored(rec_handle, &is_to_be_stored);
        }
        else
        {
            return XSTATUS_NO_MATCH;
        }

        if(stat == X_OK)
        {
            stat = Record_PROGisMANREC(rec_handle, &isManRec);
        }

        if(stat == X_OK)
        {
            if(is_to_be_stored)
            {
                if(isManRec)
                {
                    xconn_ext_info->INFO.record.recording_con_type = CONTENT_TYPE_TBR;
                }
                else
                {
                    xconn_ext_info->INFO.record.recording_con_type = CONTENT_TYPE_EBR;
                }

            }
            else
            {
                xconn_ext_info->INFO.record.recording_con_type = CONTENT_TYPE_RB;
            }

        }

        if(stat == X_OK)
        {
            stat = Record_PROGisappended(rec_handle, &isAppended);
        }
        if(stat == X_OK)
        {
            xconn_ext_info->INFO.record.is_appended = isAppended;
        }
    }
    else if (xcon_ext_info_type == DECODER_EXT_INFO)
    {
        if(xconnection == XCONNECTION_INVALID)
        {
           src_locator = &(xconn_ext_info->INFO.decoder_type_info.src_locator);
           if((src_locator->type.event.tag & 0xF0) == XLOCATOR_TYPE_FILE)
           {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
              stat = Play_GetDecoderType_BySrcLoc(src_locator,&decoder_type);
#endif
           }
           else
           {
              decoder_type = DECODER_TYPE_DEFAULT;
              stat = X_OK;
           }
           if((stat == X_OK) &&( (decoder_type>=XDECODER_TYPE_DEFAULT)&&
                                  (decoder_type <= XDECODER_TYPE_4K)))
           {
              xconn_ext_info->INFO.decoder_type_info.decoder_type =(DECODER_TYPE) decoder_type ;
           }
        }
        else if(pxcon_type == PANEL_XCON_TYPE_LIVE)
        {
            if( X_OK == PANEL_GetEntryByXCon(xconnection, &con_entry) )
            {
                if( X_OK == LIVE_FindByConId(cons[con_entry].con_id, &Live_handle) )
                {
                    stat = LIVE_GetDecoderType(Live_handle,&decoder_type );
                    if(stat == X_OK && (( decoder_type >= XDECODER_TYPE_DEFAULT) && (decoder_type <= XDECODER_TYPE_4K)))
                    {
                        xconn_ext_info->INFO.decoder_type_info.decoder_type =(DECODER_TYPE) decoder_type ;
                    }
                }
            }
        }
    }
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
    else if (xcon_ext_info_type == LIVESTREAMING_IPC_INFO)
    {
        stat = HttpPlay_FindByXcon(xconnection,PLAY_HANDLE_ILLEGAL,&httpPlay_handle);

        if (stat == X_OK)
        {
            stat = HttpPlay_GetHNSPSessionHdl(httpPlay_handle,&hnspSession_Hdl);
        }

        if (stat == X_OK)
        {
            stat = HttpPlay_GetHNSPConnnectionID(httpPlay_handle,&hnspConID);
        }

        if (stat == X_OK)
        {
            stat = HttpPlay_GetHNSPContentType(httpPlay_handle,&hnspContentType);
        }

        if(stat == X_OK)
        {
            xconn_ext_info->INFO.ipc_param.cm_con_id = hnspConID;
            xconn_ext_info->INFO.ipc_param.http_sesion_id=hnspSession_Hdl;
            xconn_ext_info->INFO.ipc_param.ipc_streaming_content_type=hnspContentType;
        }
    }
#endif
    else if (xcon_ext_info_type == DRM_LICENSE_EXT_INFO)
    {
        stat = PVR_GetDRM_LicenseInfo(xconnection,xcon_ext_info_type,xconn_ext_info);
    }
    else if(xcon_ext_info_type == TRANSCODE_EXT_INFO)
    {
        stat = PANEL_GetEntryByXCon(xconnection, &con_entry);

        if(stat==X_OK)
        {
            if(cons[con_entry].con_type==PANEL_XCON_TYPE_CSTREAMING)
            {
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                if(Cstreaming_IsInUse(xconnection))
                {
                    stat = Cstreaming_GetInfo(xconnection,xcon_ext_info_type,xconn_ext_info);
                }
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                if(RBStreaming_IsInUse(xconnection))
                {
                    stat = RBStreaming_GetInfo(xconnection,xcon_ext_info_type,xconn_ext_info);
                }
#endif
            }
            else if(cons[con_entry].con_type==PANEL_XCON_TYPE_TRANSCODE)
            {
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
                stat = TRANSCODE_GetInfo(xconnection,xcon_ext_info_type,xconn_ext_info);
#endif
            }
        }
    }
    else if (xcon_ext_info_type == ABR_LIVE_INFO )
    {
          #ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
             if(pxcon_type == PANEL_XCON_TYPE_ABRCONTENT)
             {
              stat = AbrcontGetLiveXconInfo(xconnection, xconn_ext_info);
             }
             else
          #endif
             {
        stat = LIVE_FindByXcon(xconnection, &Live_handle );
        if(stat==XSTATUS_OK)
        {
            stat = LIVE_GetStartOffsetAndPosition(\
                                    Live_handle, \
                                    &xconn_ext_info->INFO.abr_live_param.offset_type,
                                    &xconn_ext_info->INFO.abr_live_param.offset_in_ms );
        }
        if(xconn_ext_info->INFO.abr_live_param.offset_in_ms==XPVR_IP_LIVE_OFFSET_ILLEGAL)
        {
            stat = XSTATUS_NOT_INITIALIZED;
        }
    }
    }
        else if(xcon_ext_info_type == PROGRAM_EXT_INFO)
        {
            if((xconn_ext_info->INFO.program.prog_info_type)&PROGRAM_INFO_ENCRYPTION_TYPE)
        {
                if(stat == X_OK)
                {
                    stat = PVR_GetEncryptionType(xconnection,xconn_ext_info);
                }

                if(stat == X_OK)
                {
                     XDEBUG_HIGH_REPORT_1(0u,"PVR_GetEncryptionType called. encryption_type:%u",
                            xconn_ext_info->INFO.program.prog_info.encryption_type);
                }
            }
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
            else if((xconn_ext_info->INFO.program.prog_info_type)&PROGRAM_INFO_FUSION_VFILE_LOCATOR)
            {
                if(xconn_ext_info->INFO.program.prog_info.fusion_vfile_locator)
                {
                    stat = PVR_GetFusionVfileLocator(xconnection,xconn_ext_info);
                }
                if(stat == X_OK)
                {
                    XDEBUG_LOW_REPORT_1(0u,"PVR_GetFusionVfileLocator called. vfile:%s",
                        xconn_ext_info->INFO.program.prog_info.fusion_vfile_locator);
                }
            }
#endif
         }
        else if(xcon_ext_info_type == ABR_SM_INFO)
        {
            xconn_ext_info->INFO.abr_sm_enabled = XFALSE;
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
            stat = AbrcontGetSessionManagementStatus(xconn_ext_info);
#endif
        }
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        else if(xcon_ext_info_type==PB_FILE_VIRTUAL_BOUNDARY_INFO)
        {
            stat = PANEL_GetEntryByXCon(xconnection, &con_entry);

            stat = XSTATUS_NOT_SUPPORTED;

            if(cons[con_entry].con_type==PANEL_XCON_TYPE_CSTREAMING)
            {
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                XDEBUG_LOW_REPORT_1(0u, "<PARTIALSTREAMING> is_partial_streaming:%d", cons[con_entry].specific.cstreaming.is_partial_streaming );
                if(cons[con_entry].specific.cstreaming.is_partial_streaming==XTRUE)
                {
                    xconn_ext_info->INFO.boundary_info.start_position_in_ms = cons[con_entry].specific.cstreaming.start_offset_in_ms;
                    xconn_ext_info->INFO.boundary_info.end_position_in_ms = cons[con_entry].specific.cstreaming.end_offset_in_ms;
                    stat = X_OK;
                    XDEBUG_LOW_REPORT_2 (
                                    0u,
                                    "<PARTIALSTREAMING> passing boundary info (%d,%d)",
                                    cons[con_entry].specific.cstreaming.start_offset_in_ms,
                                    cons[con_entry].specific.cstreaming.end_offset_in_ms);
                }
#endif
            }
            if(cons[con_entry].con_type==PANEL_XCON_TYPE_PLAYHTTP)
            {
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                XDEBUG_LOW_REPORT_1(0u, "<PARTIALSTREAMING> is_partial_streaming:%d", cons[con_entry].specific.playhttp.is_partial_streaming );
                if(cons[con_entry].specific.playhttp.is_partial_streaming==XTRUE)
                {
                    xconn_ext_info->INFO.boundary_info.start_position_in_ms = cons[con_entry].specific.playhttp.start_offset_in_ms;
                    xconn_ext_info->INFO.boundary_info.end_position_in_ms = cons[con_entry].specific.playhttp.end_offset_in_ms;
                    stat = X_OK;
                    XDEBUG_LOW_REPORT_2 (
                                    0u,
                                    "<PARTIALSTREAMING> passing boundary info (%d,%d)",
                                    cons[con_entry].specific.playhttp.start_offset_in_ms,
                                    cons[con_entry].specific.playhttp.end_offset_in_ms);
                }
#endif
            }
            else if(cons[con_entry].con_type==PANEL_XCON_TYPE_TRANSCODE)
            {
                XDEBUG_LOW_REPORT_1(0u, "<PARTIALTRANSCODING> is_partial_transcoding:%d", cons[con_entry].specific.transcode.is_partial_transcoding);
                if(cons[con_entry].specific.transcode.is_partial_transcoding==XTRUE)
                {
                    xconn_ext_info->INFO.boundary_info.start_position_in_ms = cons[con_entry].specific.transcode.start_offset_in_ms;
                    xconn_ext_info->INFO.boundary_info.end_position_in_ms = cons[con_entry].specific.transcode.end_offset_in_ms;
                    stat = X_OK;
                    XDEBUG_LOW_REPORT_2 (
                                    0u,
                                    "<PARTIALTRANSCODING> passing boundary info (%d,%d)",
                                    cons[con_entry].specific.transcode.start_offset_in_ms,
                                    cons[con_entry].specific.transcode.end_offset_in_ms);
                }
            }
            if(pxcon_type==PANEL_XCON_TYPE_PLAY)
            {
                stat = Play_FindByXcon(xconnection,PLAY_HANDLE_ILLEGAL,&play_handle);

                if(stat==X_OK)
                {
                    stat = PLAY_GetBoundaryInfo(
                                play_handle,
                                &is_boundary_is_set,
                                &(xconn_ext_info->INFO.boundary_info.start_position_in_ms),
                                &(xconn_ext_info->INFO.boundary_info.end_position_in_ms) );
                    if(is_boundary_is_set==XFALSE)
                    {
                        stat = XSTATUS_NOT_SUPPORTED;
                    }
                }
            }

        }
#endif
        else if(xcon_ext_info_type==EXT_INFO_GROWING_STATUS)
        {
            stat = PANEL_GetEntryByXCon(xconnection, &con_entry);
            stat = XSTATUS_NOT_SUPPORTED;
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
            if(cons[con_entry].con_type==PANEL_XCON_TYPE_CSTREAMING)
            {
                XDEBUG_LOW_REPORT_1(0u, "is_growing:%d", cons[con_entry].specific.cstreaming.is_growing );
                xconn_ext_info->INFO.growing_status = cons[con_entry].specific.cstreaming.is_growing;
                stat = X_OK;
            }
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            if(cons[con_entry].con_type == PANEL_XCON_TYPE_PLAYHTTP)
            {
                XDEBUG_LOW_REPORT_1(0u, "is_growing:%d", cons[con_entry].specific.playhttp.is_growing );
                xconn_ext_info->INFO.growing_status = cons[con_entry].specific.playhttp.is_growing;
                stat = X_OK;
            }
#endif
        }

    else
    {
        stat = XSTATUS_INCOMPATIBLE;
    }

    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);

    return stat;
}

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
PRVFUNC XSTATUS PANEL_CONN_Notify_Event(_in_ XCONNECTION connection,
                                              _in_ XCONN_EVENT_RESULT event_state)
{
    XDEBUG_DEFINE_FUNC("PANEL_CONN_Notify_Event")
    XSTATUS stat = X_OK;
    PANEL_MESSAGE msg;
    if(event_state == XCONN_EVENT_SIGNAL_LOSS){
    PANEL_MSG_CLASS(&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE(&msg) = PANEL_MSG_XCON_EVENT;
    PANEL_MSG_REASON(&msg)  = event_state;
    PANEL_MSG_XCON(&msg) = connection;
    PANEL_NotifyUsers (&msg);
    }
    return stat;
}
#endif
PUBFUNC XSTATUS X48_SetXconnExtendedInfo (_in_  XCONNECTION xconnection,_in_  XCONN_EXT_INFO_TYPE xcon_type,
                                                                        _in_ XCONN_EXT_INFO *xconn_ext_info)
    {

    XDEBUG_DEFINE_FUNC("X48_SetXconnExtendedInfo")
    XSTATUS stat = X_OK;
    XUSHORT con_entry;
    PANEL_XCON_TYPE xconnection_type = PANEL_XCON_TYPE_UNDEFINED;
    XDEBUG_HIGH_REPORT_2(0u,"X48_SetXconnExtendedInfo called. xcon:%u, xcon_type:%d",xconnection, xcon_type);

        switch(xcon_type){

            case DRM_LICENSE_EXT_INFO:
                stat = PVR_SetDRM_LicenseInfo(xconnection,xcon_type,xconn_ext_info);
                break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
            case TRANSCODE_EXT_INFO:
                stat = TRANSCODE_SetInfo(xconnection,xcon_type,xconn_ext_info);
                break;
#endif
            case PROGRAM_EXT_INFO:
                stat = Record_SetProgInfo(xconnection,xconn_ext_info);
                break;
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
            case XCONN_EVENT_EXT_INFO:
                stat = PANEL_CONN_Notify_Event(xconnection,xconn_ext_info->INFO.evt_result);
            break;
#endif
#if defined(XTVSER_FEATURE_DRM_ABR_VOD) || defined(XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT)
            case ABR_VOD_CONFIG_INFO:
                if(xconn_ext_info->INFO.abrvod_param.last_viewed_position)
                {
                    /* Store the last viewed position*/
                    stat = PANEL_GetEntryByXCon(xconnection,&con_entry);
                    if(stat == X_OK)
                    {
                        cons[con_entry].specific.play.current_offset = xconn_ext_info->INFO.abrvod_param.last_viewed_position;
                    }

                }

            break;
#endif


            case FINGER_PRINT_INFO:
                stat = PVR_SetFingerPrinting(xconnection,xconn_ext_info);
                break;
             case PARENTAL_RATING_INFO:
                XDEBUG_LOW_REPORT_3 (0u, "PARENTAL_RATING_INFO>  xconnection :%d stat %d "
                    "rating %d",xconnection, stat, xconn_ext_info->INFO.parental_rating_info.parental_rating);
                stat = PVR_SetParentalRating(xconnection,xconn_ext_info);
                break;
            default:
                stat = X_ERROR;
                break;
        }

        XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
        return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS X48_CONN_Notify_PMTVersionChange(_in_ XCONNECTION    connection,
                                                            _in_ XI64    packet_num,
                                                            _in_ void *reserved)
{
    XDEBUG_DEFINE_FUNC("X48_CONN_Notify_PMTVersionChange")

    XSTATUS stat = X_OK;
    PANEL_XCON_TYPE xcon_type = PANEL_XCON_TYPE_UNDEFINED;

    XDEBUG_EAPIENTER_1(0u,"xcon:%u",connection);

    stat = PANEL_GetXConType(connection,&xcon_type);

    if(stat == X_OK)
    {
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
        if(xcon_type == PANEL_XCON_TYPE_TRANSCODE)
        {
            stat = Transcode_HandlePMTChange(connection,packet_num);
        }
        else
#endif
        {
            stat = XSTATUS_INCOMPATIBLE;
        }
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

PUBFUNC XSTATUS PVR_GetDRM_LicenseInfo(
                _in_  XCONNECTION xconnection,
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info)

{

    XDEBUG_DEFINE_FUNC("PVR_GetDRM_LicenseInfo")

    XSTATUS stat = X_OK;
    XCONNID con_id = E_XCONNID_UNDEF;

    stat = PANEL_GetConIdByXcon(xconnection,&con_id);

    switch(con_id)
    {
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
            case E_XCONNID_TRANSFER:
                stat = TRANSFER_GetLicense(xconnection,xconn_ext_info);
            break;
#endif

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
            case E_XCONNID_TRANSCODING:
                stat = TRANSCODE_GetLicense(xconnection,xconn_ext_info);
            break;
#endif

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
         case E_XCONNID_CONTENT_STREAMING:
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            if(RBStreaming_IsInUse(xconnection))
            {
                stat = RBstreaming_GetLicense(xconnection, xconn_ext_info );
            }
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
            if(Cstreaming_IsInUse(xconnection))
            {
          stat = Cstreaming_GetLicense(xconnection,xconn_ext_info);
            }
#endif

         break;
        case E_XCONNID_PLAY_TO_VERTICAL:
#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)
            if(PlayHttp_IsInUse(xconnection))
            {
                stat = PlayHttp_GetLicense(xconnection, xconn_ext_info);
            }
#endif
            break;
         case E_XCONNID_PLAY_TO_HORIZONTAL:
#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
         if (CS_Play2Hor_NoTranscoding_IsInUse(xconnection))
         {
          stat = CS_Play2Hor_NoTranscoding_GetLicense(xconnection,xconn_ext_info);
         }
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
          if (Ltohrb_Notc_IsInUse(xconnection))
         {
            stat = Ltohrb_Notc_GetLicense(xconnection,xconn_ext_info);
         }
#endif
         break;


            case E_XCONNID_PLAY1:
            case E_XCONNID_PLAY2:
                #ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    stat = Play_GetLicense(xconnection,xconn_ext_info);
                #else
                    stat = PPlay_GetLicense(xconnection,xconn_ext_info);
                #endif
            break;

                case E_XCONNID_T1_RECORD:
                case E_XCONNID_T2_RECORD:
                case E_XCONNID_T3_RECORD:
                case E_XCONNID_T4_RECORD:
                        stat = RECORD_GetLicense(xconnection,xconn_ext_info);
                    break;
#endif /*XTVSER_FEATURE_PVR_WITH_DRM*/

            default:
                stat = X_ERROR;
                break;
        }
    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
    return stat;
}

PUBFUNC XSTATUS PVR_SetDRM_LicenseInfo(
                _in_  XCONNECTION xconnection,
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info)

{
    XDEBUG_DEFINE_FUNC("PVR_SetDRM_LicenseInfo")
    XSTATUS stat = X_OK;
    XCONNID con_id = E_XCONNID_UNDEF;

    stat = PANEL_GetConIdByXcon(xconnection,&con_id);
        switch(con_id){
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
            case E_XCONNID_TRANSFER:
                stat = TRANSFER_SetLicense(xconnection,xconn_ext_info);
            break;
#endif

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
            case E_XCONNID_TRANSCODING:
                stat = TRANSCODE_SetLicense(xconnection,xconn_ext_info);
            break;
#endif

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            case E_XCONNID_T1_RECORD:
            case E_XCONNID_T2_RECORD:
            case E_XCONNID_T3_RECORD:
            case E_XCONNID_T4_RECORD:
                stat = RECORD_SetLicense(xconnection,xconn_ext_info);
            break;
#endif
            default:
                stat = X_ERROR;
                break;
        }
    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
    return stat;
}

PUBFUNC XSTATUS PVR_SetFingerPrinting( _in_  XCONNECTION xconnection,
                                        _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("PVR_SetFingerPrinting")
    XSTATUS stat = X_OK;
    PANEL_XCON_TYPE xconnection_type = PANEL_XCON_TYPE_UNDEFINED;
    unsigned short con_entry;

    stat = PANEL_GetXConType(xconnection ,&xconnection_type);
    XDEBUG_HIGH_REPORT_1(0u,"PANEL_GetXConType stat. %d", stat);

    XDEBUG_LOW_REPORT_6 ( \
                 0u,
                 "MY_DEBUG_FINGERPRINT> FINGER_PRINT_INFO xconnection %d xconnection_type %d ofp_active %d text %s text_length %d region_data %s\n",
                 xconnection,
                 xconnection_type,
                 xconn_ext_info->INFO.fingerprint_info.ofp_active,
                 &xconn_ext_info->INFO.fingerprint_info.text,
                 xconn_ext_info->INFO.fingerprint_info.text_length,
                 &xconn_ext_info->INFO.fingerprint_info.region_data);

    XDEBUG_LOW_REPORT_10(\
                 0u,
                 "MY_DEBUG_FINGERPRINT> VGCOFP: region_data %d %d %d %d %d %d %d %d %d %d\n",
                 xconn_ext_info->INFO.fingerprint_info.region_data[0],
                 xconn_ext_info->INFO.fingerprint_info.region_data[1],
                 xconn_ext_info->INFO.fingerprint_info.region_data[2],
                 xconn_ext_info->INFO.fingerprint_info.region_data[3],
                 xconn_ext_info->INFO.fingerprint_info.region_data[4],
                 xconn_ext_info->INFO.fingerprint_info.region_data[5],
                 xconn_ext_info->INFO.fingerprint_info.region_data[6],
                 xconn_ext_info->INFO.fingerprint_info.region_data[7],
                 xconn_ext_info->INFO.fingerprint_info.region_data[8],
                 xconn_ext_info->INFO.fingerprint_info.region_data[9]);

    if ((stat==X_OK) && (xconnection_type==PANEL_XCON_TYPE_RECORD))
    {
        stat = PANEL_StoreMetadataBlob(
                            xconnection,
                            E_PSC_BOOKMARK_REACHED_NEW_FINGERPRINT,
                            &xconn_ext_info->INFO.fingerprint_info,
                            sizeof(xconn_ext_info->INFO.fingerprint_info),
                            XTRUE);
        XDEBUG_LOW_REPORT_2 (0u, "MY_DEBUG_FINGERPRINT>   storemetadatablob returns stat:%d "
            "last byte:%d", stat, xconn_ext_info->INFO.fingerprint_info.region_data[9]);

        if(stat!=XSTATUS_OK)
        {
            PANEL_Lock();

            stat = PANEL_GetEntryByXCon(xconnection,&con_entry);
            if (stat == X_OK)
            {
                cons[con_entry].specific.record.fp_info=(PANEL_FP_INFO){0};
                cons[con_entry].specific.record.fp_info.ofp_active = xconn_ext_info->INFO.fingerprint_info.ofp_active;
                /* do memcpy only if it is active. Else let it go with all 0 */
                if(xconn_ext_info->INFO.fingerprint_info.ofp_active == XTRUE)
                {
                    memcpy(
                    cons[con_entry].specific.record.fp_info.text,
                    xconn_ext_info->INFO.fingerprint_info.text,
                    MAX_TEXT_LENGTH);

                    cons[con_entry].specific.record.fp_info.text_length = xconn_ext_info->INFO.fingerprint_info.text_length;

                    memcpy(
                    cons[con_entry].specific.record.fp_info.region_data,
                    xconn_ext_info->INFO.fingerprint_info.region_data,
                    OFP_REGION_DATA_LENGTH);
                }
                cons[con_entry].specific.record.is_fp_valid = XTRUE;
                XDEBUG_LOW_REPORT_1 (0u, "MY_DEBUG_FINGERPRINT>  CACHE in panel "
                "last byte:%d",
                xconn_ext_info->INFO.fingerprint_info.region_data[9]);
            }
            PANEL_Unlock();

        }

    }

    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
    return stat;
}

PUBFUNC XSTATUS PVR_SetParentalRating( _in_  XCONNECTION xconnection,
                                        _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("PVR_SetParentalRating")
    XSTATUS stat = X_OK;
    PANEL_XCON_TYPE xconnection_type = PANEL_XCON_TYPE_UNDEFINED;
    unsigned short con_entry;

    stat = PANEL_GetXConType(xconnection ,&xconnection_type);
    XDEBUG_HIGH_REPORT_1(0u,"PANEL_GetXConType stat. %d", stat);

    if ((stat==X_OK) && (xconnection_type==PANEL_XCON_TYPE_RECORD))
    {
        stat = PANEL_StoreMetadataBlob( xconnection,
                                E_PSC_BOOKMARK_REACHED_PARENTAL_RATING,
                                &xconn_ext_info->INFO.parental_rating_info.parental_rating,
                                sizeof(xconn_ext_info->INFO.parental_rating_info.parental_rating), XTRUE);
        XDEBUG_LOW_REPORT_2 (0u, "PARENTAL_RATING_INFO>   storemetadatablob returns stat:%d "
            "parental_rating %d", stat, xconn_ext_info->INFO.parental_rating_info.parental_rating);
        if(stat != XSTATUS_OK)
        {
            PANEL_Lock();
            stat = PANEL_GetEntryByXCon(xconnection,&con_entry);
            if (stat == X_OK)
            {
                cons[con_entry].specific.record.event_rating = xconn_ext_info->INFO.parental_rating_info.parental_rating;
                cons[con_entry].specific.record.is_pr_valid = XTRUE;
                XDEBUG_LOW_REPORT_1 (0u, "PARENTAL_RATING_INFO>  CACHE in panel "
                    "xconn_ext_info->INFO.parental_ratings  %d",
                    xconn_ext_info->INFO.parental_rating_info.parental_rating);
            }
            PANEL_Unlock();
        }
    }

    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
    return stat;
}

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_TRANSFER_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)|| defined (XTVSER_FEATURE_LIVEPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT) || defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING) || defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT)

PRVFUNC void PANEL_ConvertUPErrorToSystemError (
                                _in_ XULONG UpErrorCode,
                                _out_ XULONG *pSystemErrorCode )
{
    XDEBUG_DEFINE_FUNC ("PANEL_ConvertUPErrorToSystemError")
    switch (UpErrorCode)
    {
        case PLAYER_ERROR_REASON_DEVICES_UNAVAILABLE:
            *pSystemErrorCode = XCON_STOP_REASON_RESOURCE_NOT_AVAILABLE;
            break;

        case PLAYER_ERROR_REASON_FILE_FAILED:
        case PLAYER_ERROR_REASON_FILE_READ_FAILED:
        case PLAYER_ERROR_REASON_FILE_WRITE_FAILED:
            *pSystemErrorCode = XCON_STOP_REASON_FILE_ERROR;
            break;

        case PLAYER_ERROR_REASON_PROGRAM_FAILED:
            *pSystemErrorCode = XCON_STOP_REASON_PROGRAM_FAILED;
            break;

        case PLAYER_ERROR_REASON_MDI_CORRUPTED:
            *pSystemErrorCode = XCON_STOP_REASON_META_DATA_CORRUPTED;
            break;

        case PLAYER_ERROR_REASON_DEVICE_CONFIG_FAILED:
            *pSystemErrorCode = XCON_STOP_REASON_DEVICE_CONFIGURATION_FAILED;
            break;

        case PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED:
            *pSystemErrorCode = XCON_STOP_REASON_CONTENT_NOT_AUTHORISED;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
            break;

        case PLAYER_ERROR_REASON_DRM_NOT_ENTITLED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_NOT_ENTITLED;
            break;

        case PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_ENTITLEMENT_EXPIRED;
            break;
        case PLAYER_ERROR_REASON_AUTHORIZATION_FAILED:
            *pSystemErrorCode = XCON_STOP_REASON_FEATURE_DISABLED;
            break;
        case PLAYER_ERROR_REASON_DRM_IDENTITY_RENEWAL_FAILED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_IDENTITY_RENEWAL_FAILED;
            break;

        case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_SERVER_COMMUNICATION_FAILED;
            break;

        case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT;
            break;

        case PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_PLAYBACK_NOT_ALLOWED;
            break;

        case PLAYER_ERROR_REASON_DRM_CONCURRENCY_ERROR:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_CONCURRENCY_ERROR;
            break;

        case PLAYER_ERROR_REASON_DRM_ACCESS_DENIED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_ACCESS_DENIED;
            break;

        case PLAYER_ERROR_REASON_DRM_DOMAIN_RESTRICTED:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_DOMAIN_RESTRICTED;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_LICENSE_TEMPLATE_ERROR;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
            break;

        case PLAYER_ERROR_REASON_DRM_SUBLICENSE_MISSING:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_SUBLICENSE_MISSING;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
            *pSystemErrorCode = XCON_STOP_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT;
            break;

        case PLAYER_ERROR_REASON_HTTP_NETWORK_DOWN:
            *pSystemErrorCode = XCON_STOP_REASON_NETWORK_DOWN;
            break;

        case PLAYER_ERROR_REASON_CDI_DEVICE_ERROR:
            *pSystemErrorCode = XCON_STOP_REASON_RUNTIME_DEVICE_ERROR;
            break;

        case PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED:
            *pSystemErrorCode = XCON_STOP_REASON_HDD_DOWN;
            break;

        case PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE:
            *pSystemErrorCode = XCON_STOP_REASON_STOPPED_FOR_SOFTWARE_UPDATE;
            break;

        case PLAYER_ERROR_REASON_THERMAL_SHUTDOWN:
            *pSystemErrorCode = XCON_STOP_REASON_THERMAL_SHUTDOWN;
            break;

        case PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING:
            *pSystemErrorCode = XCON_STOP_REASON_STOPPED_FOR_SCANNING;
            break;

        case PLAYER_ERROR_REASON_CARD_REMOVED:
            *pSystemErrorCode = XCON_STOP_REASON_CARD_REMOVED;
            break;

        case PLAYER_ERROR_REASON_FEATURE_DISABLED:
            *pSystemErrorCode = XCON_STOP_REASON_FEATURE_DISABLED;
            break;
        case PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED:
            *pSystemErrorCode = XCON_STOP_REASON_CA_DESCRAMBLING_NOT_ALLOWED;
            break;

        default :
            *pSystemErrorCode = UpErrorCode;

    }

    XDEBUG_LOW_REPORT_2 (0u, "UpErrorCode:%d *pSystemErrorCode:%d", UpErrorCode, *pSystemErrorCode );

}
#endif

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
PUBFUNC XSTATUS PANEL_ReConfigResources ( _in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_ReConfigResources")
    XSTATUS stat = X_ERROR;
    XFRONTEND_TYPE current_frontend_type , alternate_frontend_type, default_frontend_type = XINVALID_FRONTEND;

        stat = XMW_LOCATOR_GetXconFrontEndType(cons[con_entry].xcon, &current_frontend_type);
        if(stat == X_OK)
        {
            stat = XMW_GetDefaultFrontEndTypeHybridService(&default_frontend_type);
            if((stat == X_OK) && (current_frontend_type == default_frontend_type))
            {
                stat = XMW_LOCATOR_GetPrefLevelFrontEndType(cons[con_entry].xcon, (XFRONTEND_TYPE_PREF_LEVEL)XFRONTEND_TYPE_PREF_LEVEL_SECONDARY, &alternate_frontend_type);
                if((stat == X_OK) && (current_frontend_type != alternate_frontend_type))
                {
                    stat = XMW_CONN_ReConfigResources(cons[con_entry].xcon, alternate_frontend_type, XRESOURCE_TYPE_TUNER);
                }
            }
        }

return stat;
}
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

/*Interface for getting the content encryption type property value for the catalog enteries while playback*/
PUBFUNC XSTATUS PVR_GetEncryptionType(_in_  XCONNECTION xconnection,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("PVR_GetEncryptionType")

    XSTATUS stat = X_OK;
    XCONNID con_id = E_XCONNID_UNDEF;

    stat = PANEL_GetConIdByXcon(xconnection,&con_id);

    XDEBUG_HIGH_REPORT_3(0u,"PANEL_GetConIdByXcon xconn= %d, con_id = %d, stat = %d\n",xconnection,con_id,stat);

    if(stat == X_OK)
    {
     switch(con_id)
        {
            case E_XCONNID_PLAY1:
            case E_XCONNID_PLAY2:
                #ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    stat = Play_GetEncryptionType(xconnection,xconn_ext_info);
                #else
                    stat = PPlay_GetEncryptionType(xconnection,xconn_ext_info);
                #endif
            break;

                case E_XCONNID_T1_RECORD:
                case E_XCONNID_T2_RECORD:
                case E_XCONNID_T3_RECORD:
                case E_XCONNID_T4_RECORD:
                    stat = Record_GetEncryptionType(xconnection,xconn_ext_info);
                    break;

            case E_XCONNID_CONTENT_STREAMING:
#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)
                if(Cstreaming_IsInUse(xconnection))
                {
                    stat = Cstreaming_GetEncryptionType(xconnection,xconn_ext_info);
                }
#endif
#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT)
                if(RBStreaming_IsInUse(xconnection))
                {
                    stat = RBstreaming_GetEncryptionType(xconnection,xconn_ext_info);
                }
#endif
                break;
                case E_XCONNID_PLAY_TO_VERTICAL:
#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_MEDIA_GATEWAY_SERVER)
                if(PlayHttp_IsInUse(xconnection))
                {
                    stat = PlayHttp_GetEncryptionType(xconnection,xconn_ext_info);
                }
#endif
                break;
            case E_XCONNID_PLAY_TO_HORIZONTAL:
#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING)
            if (CS_Play2Hor_NoTranscoding_IsInUse(xconnection))
                 {
                stat = CS_Play2Hor_NoTranscoding_GetEncryptionType(xconnection,xconn_ext_info);
             }
#endif
#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT)
          if (Ltohrb_Notc_IsInUse(xconnection))
             {
                   stat = Ltohrb_Notc_GetEncryptionType(xconnection,xconn_ext_info);
             }
#endif

#if defined (XTVSER_FEATURE_PVR_WITH_DRM ) && defined (XTVSER_FEATURE_TRANSCODE_SUPPORT)
            case E_XCONNID_TRANSCODING:
                    stat = TRANSCODE_GetEncryptionType(xconnection,xconn_ext_info);
                    break;
#endif
        default:
            break;
        }
    }

    XDEBUG_HIGH_REPORT_1(0u,"return stat:%d",stat);

    return stat;

}

/* Interface to get Information for MS relating to the requests pending to be processed */
PUBFUNC XSTATUS XPVR_QueryExtendedInfo (
                _in_  XCONNECTION xconnection,
                _in_  XPVR_QUERY_INFO_TYPE  xpvr_query_info_type,
                _out_ XPVR_EXT_INFO *xpvr_ext_info) {

    XDEBUG_DEFINE_FUNC("XPVR_QueryExtendedInfo")


    XSTATUS stat = X_OK;
    PANEL_XCON_TYPE pxcon_type;

    stat = PANEL_GetXConType( xconnection,&pxcon_type);
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
        /* Need to get the config info from ABR Session */
    if(xpvr_query_info_type == XPVR_QUERY_IS_STOP_REQUESTED)
    {
        if(pxcon_type == PANEL_XCON_TYPE_ABRCONTENT )
        {
            stat = AbrcontQueryPlayStatus(xconnection,xpvr_ext_info);
        }
    }
#endif

    XDEBUG_HIGH_REPORT_1(0u,"return stat:%d",stat);
    return stat;
}
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
PRVFUNC XSTATUS PVR_GetFusionVfileLocator(_in_  XCONNECTION xconnection,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("PVR_GetFusionVfileLocator")

    XSTATUS stat = X_OK;
    XCONNID con_id = E_XCONNID_UNDEF;
    if(NULL == xconn_ext_info)
    {
        stat = XSTATUS_PARAM_ERROR;
    }
    if(stat == X_OK)
    {
        stat = PANEL_GetConIdByXcon(xconnection,&con_id);
    }
    if(stat == X_OK)
    {
     switch(con_id)
        {
            case E_XCONNID_PLAY1:
            case E_XCONNID_PLAY2:
            #ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    stat = PPlay_GetFusionVfileLocator(xconnection,xconn_ext_info);
            #endif
            break;
            default:
                break;
        }
    }
    XDEBUG_LOW_REPORT_1(0u,"return stat:%d",stat);
    return stat;
}
#endif
