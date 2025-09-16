/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
    Set of functions for converting of variable different types to string.
  ===========================================================================
  \File       : pvr_type2str.c
  \Created    : October 10, 2007
  \Author     : D.Feldstern
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "pvr_common.h"
#include "pscser_common.h"

#include "pvr_type2str.h"
#include "xinfo.h"
#include "ctlg.h"
#include "live.h"
#include "tv_core.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVR_TYPE2STR", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
#define  BUF_SIZE  256U
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( static ) */



/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */
#ifdef TYPE_TO_STRING_ON

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC char *TYPE2STR_XlocatorFile(_in_ const XLOCATOR_FILE *xlocatorFile,
                                        _out_ XSTRING str )
{
    XDEBUG_DEFINE_FUNC("TYPE2STR_XlocatorFile")

    int len = 0;

    UNUSED_ARG(len)

    str[0] = '\0'; /* clear output string */

    len = sprintf(  (char *)str,
                "[file locator:%s][xlocator tag:%d]",
                (char*)xlocatorFile -> file_name,
                xlocatorFile -> tag);

     XDEBUG_ASSERT(len < PSCTYPE_MAX_LOCATOR_STRING_LEN);

     return (char*)str;
}

/* === from live.c === */
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_LiveState( _in_ /*LIVE_STATE*/int value )
{
    LIVE_STATE state = (LIVE_STATE)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_LiveState")
    switch( state )
    {
    case E_LIVE_STATE_NONE:
        return "E_LIVE_STATE_NONE";
    case E_LIVE_STATE_STARTING:
        return "E_LIVE_STATE_STARTING";
    case E_LIVE_STATE_RESOURCES_QUERIED:
        return "E_LIVE_STATE_RESOURCES_QUERIED";
    case E_LIVE_STATE_ALLOCATED:
        return "E_LIVE_STATE_ALLOCATED";
    case E_LIVE_STATE_WAIT_CONFIG:
        return "E_LIVE_STATE_WAIT_CONFIG";
    case E_LIVE_STATE_CONFIGURED:
        return "E_LIVE_STATE_CONFIGURED";
    case E_LIVE_STATE_WAIT_RUN:
        return "E_LIVE_STATE_WAIT_RUN";
    case E_LIVE_STATE_RUN:
        return "E_LIVE_STATE_RUN";
    case E_LIVE_STATE_WAIT_STOP:
        return "E_LIVE_STATE_WAIT_STOP";
    case E_LIVE_STATE_STOPPED:
        return "E_LIVE_STATE_STOPPED";
    default:
        break;
    }
    return "E_LIVE_STATE_INVALID_VALUE";
}

/* === new function === */
/*-------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_RecordInternalState( _in_ /*E_INTERNAL_REC*/ int value ) /* as in E_XCATALOG_PROP_INTERNAL_RECORD_STATUS */
{
    E_INTERNAL_REC state = (E_INTERNAL_REC)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_RecordInternalState")
    switch( state )
    {
        case E_INTERNAL_REC_NONE:
            return "E_INTERNAL_REC_NONE";
        case E_INTERNAL_REC_TO_RECORD:
            return "E_INTERNAL_REC_TO_RECORD";
        case E_INTERNAL_REC_START_REQ:
            return "E_INTERNAL_REC_START_REQ";
        case E_INTERNAL_REC_RECORDING:
            return "E_INTERNAL_REC_RECORDING";
        case E_INTERNAL_REC_STOP_REQ:
            return "E_INTERNAL_REC_STOP_REQ";
        case E_INTERNAL_REC_RECORDED:
            return "E_INTERNAL_REC_RECORDED";
        case E_INTERNAL_LIVE_CHANNEL:
            return "E_INTERNAL_LIVE_CHANNEL";
        default:
            break;

    }
    return "E_INTERNAL_REC_INVALID !!";
}

/*------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_RecordState( _in_ /*RECORD_STATE*/ int value ) /* as in E_XCATALOG_PROP_RECORD_STATE */
{
    RECORD_STATE state = (RECORD_STATE)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_RecordState")

    switch( state )
    {
        case E_RECORD_STATE_UNDEF:
            return "E_RECORD_STATE_UNDEF";
        case E_RECORD_STATE_PRE_TUNE:
            return "E_RECORD_STATE_PRE_TUNE";
        case E_RECORD_STATE_SGT:
            return "E_RECORD_STATE_SGT";
        case E_RECORD_STATE_SREX:
            return "E_RECORD_STATE_SREX";
        case E_RECORD_STATE_BODY:
            return "E_RECORD_STATE_BODY";
        case E_RECORD_STATE_EREX:
            return "E_RECORD_STATE_EREX";
        case E_RECORD_STATE_EGT:
            return "E_RECORD_STATE_EGT";
        case E_RECORD_STATE_PAST_EGT:
            return "E_RECORD_STATE_PAST_EGT";
        case E_RECORD_STATE_STOPPING:
            return "E_RECORD_STATE_STOPPING";
        case E_RECORD_STATE_STOPPED:
            return "E_RECORD_STATE_STOPPED";
        case E_RECORD_STATE_LAST:
            return "E_RECORD_STATE_LAST";
        default:
            break;

    }
    return "E_REOCRD_STATE_INVALID_VALUE !!";
}
/*------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XpvrXconType( _in_ /*XPVR_XCON_TYPE*/ int value )
{
    XPVR_XCON_TYPE state = (XPVR_XCON_TYPE)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_XpvrXconType")

    switch( state )
    {
        case XPVR_XCON_TYPE_UNDEFINED:
            return "XPVR_XCON_TYPE_UNDEFINED";
        case XPVR_XCON_TYPE_RECORD:
            return "XPVR_XCON_TYPE_RECORD";
        case XPVR_XCON_TYPE_LIVE:
            return "XPVR_XCON_TYPE_LIVE";
        case XPVR_XCON_TYPE_PLAY:
            return "XPVR_XCON_TYPE_PLAY";
        case XPVR_XCON_TYPE_VOD_PLAY:
            return "XPVR_XCON_TYPE_VOD_PLAY";
        case XPVR_XCON_TYPE_LAST:
            return "XPVR_XCON_TYPE_LAST";
        default:
            break;

    }
    return "XPVR_XCON_TYPE_INVALID_VALUE !!";
}

/*------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XpvrXconStatus( _in_ /*XPVR_XCON_STATUS*/ int value )
{
    XPVR_XCON_STATUS state = (XPVR_XCON_STATUS)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_XpvrXconStatus")

    switch( state )
    {
        case XPVR_XCON_STATUS_UNDEFINED:
            return "XPVR_XCON_STATUS_UNDEFINED";
        case XPVR_XCON_STATUS_CONFIG_ONLY:
            return "XPVR_XCON_STATUS_CONFIG_ONLY";
        case XPVR_XCON_STATUS_ACTIVE:
            return "XPVR_XCON_STATUS_ACTIVE";
        case XPVR_XCON_STATUS_STOPPED:
            return "XPVR_XCON_STATUS_STOPPED";
        case XPVR_XCON_STATUS_LAST:
            return "XPVR_XCON_STATUS_LAST";
        default:
            break;

    }
    return "XPVR_XCON_STATUS_INVALID_VALUE !!";
}


/* ============= from pvp_fsm.c =================== */

/* problem! PANEL_EVENT and PANEL_STATE defined in PvP_common.h file
PUBFUNC char *PANEL_STATE_2_STR( _in_ int value )
{
    PANEL_STATE state = value;
    return "kuku";
}

PUBFUNC char *PANEL_EVENT_2_STR( _in_ int value )
{
    PANEL_EVENT event = value;
    return "kuku";
}
*/

/* === from pvp_gen.c === */
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelXconStatus( _in_ /*PANEL_XCON_STATUS*/int value )
{
    PANEL_XCON_STATUS status = (PANEL_XCON_STATUS)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_PanelXconStatus")
    switch( status )
    {
    case PANEL_XCON_STATUS_UNDEFINED:
        return "PANEL_XCON_STATUS_UNDEFINED";
    case PANEL_XCON_STATUS_CONFIGURING:
        return "PANEL_XCON_STATUS_CONFIGURING";
    case PANEL_XCON_STATUS_CONFIGURED:
        return "PANEL_XCON_STATUS_CONFIGURED";
    case PANEL_XCON_STATUS_ACTIVATING:
        return "PANEL_XCON_STATUS_ACTIVATING";
    case PANEL_XCON_STATUS_ACTIVE:
        return "PANEL_XCON_STATUS_ACTIVE";
    case PANEL_XCON_STATUS_STOPPING:
        return "PANEL_XCON_STATUS_STOPPING";
    case PANEL_XCON_STATUS_STOPPED:
        return "PANEL_XCON_STATUS_STOPPED";
    case PANEL_XCON_STATUS_RELEASING:
        return "PANEL_XCON_STATUS_RELEASING";
    default:
        break;

    }
    return "PANEL_XCON_STATUS_INVALID_VALUE";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelSignalStatus( _in_ /*PANEL_SIGNAL_STATUS*/int value )
{
    PANEL_SIGNAL_STATUS status = (PANEL_SIGNAL_STATUS)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_PanelSignalStatus")
    switch( status )
    {
    case PANEL_SIGNAL_STATUS_UNDEFINED:
        return "PANEL_SIGNAL_STATUS_UNDEFINED";
    case PANEL_SIGNAL_STATUS_LOST:
        return "PANEL_SIGNAL_STATUS_LOST";
    case PANEL_SIGNAL_STATUS_GAINED:
        return "PANEL_SIGNAL_STATUS_GAINED";
    default:
        break;
    }
    return "PANEL_SIGNAL_STATUS_INVALID_VALUE";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelTuner( _in_ /*PANEL_TUNER*/int value )
{
    PANEL_TUNER tuner = (PANEL_TUNER)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_PanelTuner")
    switch( tuner )
    {
    case PANEL_TUNER_UNDEFINED:
        return "PANEL_TUNER_UNDEFINED";
    case PANEL_TUNER_1:
        return "PANEL_TUNER_1";
    case PANEL_TUNER_2:
        return "PANEL_TUNER_2";
    case PANEL_TUNER_3:
        return "PANEL_TUNER_3";
    case PANEL_TUNER_4:
        return "PANEL_TUNER_4";
    default:
        break;
    }
    return "PANEL_TUNER_INVALID_VALUE";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelXconType( _in_ /*PANEL_XCON_TYPE*/int value )
{
    PANEL_XCON_TYPE type = (PANEL_XCON_TYPE)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_PanelXconType")
    switch( type )
    {
    case PANEL_XCON_TYPE_UNDEFINED:
        return "PANEL_XCON_TYPE_UNDEFINED";
    case PANEL_XCON_TYPE_RECORD:
        return "PANEL_XCON_TYPE_RECORD";
    case PANEL_XCON_TYPE_LIVE:
        return "PANEL_XCON_TYPE_LIVE";
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
    case PANEL_XCON_TYPE_PLAY:
        return "PANEL_XCON_TYPE_PLAY";
#else
	case PANEL_XCON_TYPE_UPLAY:
		return "PANEL_XCON_TYPE_UPLAY";
#endif
    case PANEL_XCON_TYPE_VOD_PLAY:
        return "PANEL_XCON_TYPE_VOD_PLAY";
#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
    case PANEL_XCON_TYPE_ABRCONTENT:
        return "PANEL_XCON_TYPE_ABRCONTENT";
#endif
#ifdef FEATURE_USB_CAM
    case PANEL_XCON_TYPE_USB_CAM_LIVE:
        return "PANEL_XCON_TYPE_USB_CAM_LIVE";
#endif
    default:
        break;
    }
    return "PANEL_XCON_TYPE_INVALID_VALUE";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelMsgType( _in_ /*PANEL_MSG_TYPE*/int value )
{
    XDEBUG_DEFINE_FUNC("TYPE2STR_PanelMsgType")
    switch (value)
    {
    case PANEL_MSG_XCON_CONFIGURED:
        return "PANEL_MSG_XCON_CONFIGURED";
    case PANEL_MSG_XCON_ACTIVE:
        return "PANEL_MSG_XCON_ACTIVE";
    case PANEL_MSG_XCON_UNEXPECTED_ACTIVE:
        return "PANEL_MSG_XCON_UNEXPECTED_ACTIVE";
    case PANEL_MSG_XCON_STOPPED:
        return "PANEL_MSG_XCON_STOPPED";
    case PANEL_MSG_XCON_RELEASED:
        return "PANEL_MSG_XCON_RELEASED";
    case PANEL_MSG_XCON_ERROR:
        return "PANEL_MSG_XCON_ERROR";
    case PANEL_MSG_XCON_WARNING:
        return "PANEL_MSG_XCON_WARNING";
    case PANEL_MSG_SIGNAL_CHANGE:
        return "PANEL_MSG_SIGNAL_CHANGE";
    case PANEL_MSG_PLAY_SPEED_CHANGED:
        return "PANEL_MSG_PLAY_SPEED_CHANGED";
    case PANEL_MSG_PLAY_OFFSET_CHANGED:
        return "PANEL_MSG_PLAY_OFFSET_CHANGED";
    case PANEL_MSG_VOD_PLAY_SPEED_CHANGED:
        return "PANEL_MSG_VOD_PLAY_SPEED_CHANGED";
    case PANEL_MSG_VOD_PLAY_OFFSET_CHANGED:
        return "PANEL_MSG_VOD_PLAY_OFFSET_CHANGED";
#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
    case PANEL_MSG_ABRCONTPLAY_SPEED_CHANGED:
        return "PANEL_MSG_ABRCONTPLAY_SPEED_CHANGED";
    case PANEL_MSG_ABRCONTPLAY_POSITION_CHANGED:
        return "PANEL_MSG_ABRCONTPLAY_POSITION_CHANGED";
    case PANEL_MSG_ABRCONTPLAY_EOF_REACHED:
        return "PANEL_MSG_ABRCONTPLAY_EOF_REACHED";
    case PANEL_MSG_ABRCONTPLAY_BOF_REACHED:
        return "PANEL_MSG_ABRCONTPLAY_BOF_REACHED";
    case PANEL_MSG_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED:
        return "PANEL_MSG_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED";
    case PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW:
        return "PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW";
    case PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED:
        return "PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED";
#endif
    case PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_1:
        return "PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_1";
    case PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2:
        return "PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2";
    case PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_1:
        return "PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_1";
    case PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_2:
        return "PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_2";
    case PANEL_MSG_PLAY_CONTENT_INFO_REACHED:
        return "PANEL_MSG_PLAY_CONTENT_INFO_REACHED";
    case PANEL_MSG_PLAY_BOF_REACHED:
        return "PANEL_MSG_PLAY_BOF_REACHED";
    case PANEL_MSG_PLAY_EOF_REACHED:
        return "PANEL_MSG_PLAY_EOF_REACHED";
    case PANEL_MSG_VOD_PLAY_BOF_REACHED:
        return "PANEL_MSG_VOD_PLAY_BOF_REACHED";
    case PANEL_MSG_VOD_PLAY_EOF_REACHED:
        return "PANEL_MSG_VOD_PLAY_EOF_REACHED";
    case PANEL_MSG_RECORD_EVENT_UPDATED:
        return "PANEL_MSG_RECORD_EVENT_UPDATED";
    case PANEL_MSG_RECORD_EVENT_NEW:
        return "PANEL_MSG_RECORD_EVENT_NEW";
    case PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE:
        return "PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE";
    case PANEL_MSG_RECORD_EVENT_UNAVAILABLE:
        return "PANEL_MSG_RECORD_EVENT_UNAVAILABLE";
    case PANEL_MSG_LIVE_SPEED_CHANGED:                  /*Introduced for Viasat OTT ABR */
        return "PANEL_MSG_LIVE_SPEED_CHANGED";
    case PANEL_MSG_LIVE_OFFSET_CHANGED:                 /*Introduced for Viasat OTT ABR */
        return "PANEL_MSG_LIVE_OFFSET_CHANGED";
    case PANEL_MSG_LIVE_BOF_REACHED:                    /*Introduced for Viasat OTT ABR */
        return "PANEL_MSG_LIVE_BOF_REACHED";
    case PANEL_MSG_LIVE_EOF_REACHED:                    /*Introduced for Viasat OTT ABR */
        return "PANEL_MSG_LIVE_EOF_REACHED";
    case PANEL_MSG_LIVE_SERVER_BUFFER_DEPTH_EXPIRED:    /*Introduced for Viasat OTT ABR */
        return "PANEL_MSG_LIVE_SERVER_BUFFER_DEPTH_EXPIRED";
    case PANEL_MSG_NETWORK_PLAY_EOB_REACHED:
        return "PANEL_MSG_NETWORK_PLAY_EOB_REACHED";
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
    case PANEL_MSG_TRANSCODE_EOF_REACHED:
        return "PANEL_MSG_TRANSCODE_EOF_REACHED";
    case PANEL_MSG_TRANSCODE_OFFSET_CHANGED:
        return "PANEL_MSG_TRANSCODE_OFFSET_CHANGED";
#endif
    case PANEL_MSG_PLAY_OFFSET_REACHED:
        return "PANEL_MSG_PLAY_OFFSET_REACHED";
    case PANEL_MSG_LIVE_XCONN_FULLY_CONFIGURED:
        return "PANEL_MSG_LIVE_XCONN_FULLY_CONFIGURED";
    default:
        break;
    }
    return "PANEL_MSG_INVALID_VALUE";
}
/*---------------------------------------------------------------------------*/
/* === from pvp_rec.c === */
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelEventStatus( _in_ /*PANEL_EVENT_STATUS*/int value )
{
    PANEL_EVENT_STATUS event_status = (PANEL_EVENT_STATUS)value;
    XDEBUG_DEFINE_FUNC("TYPE2STR_PanelEventStatus")
    switch( event_status )
    {
        case PANEL_EVENT_UNDEF:
            return "PANEL_EVENT_UNDEF";
        case PANEL_EVENT_AVAILABLE:
            return "PANEL_EVENT_AVAILABLE";
        case PANEL_EVENT_NOT_AVAILABLE:
            return "PANEL_EVENT_NOT_AVAILABLE";
        default:
            break;
    }
    return "PANEL_EVENT_INVALID_VALUE";
}

/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_Xmsg( _in_ const XMSG *msg )
{
    XDEBUG_DEFINE_FUNC("TYPE2STR_Xmsg")

    if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_START ) &&
        ( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_END ) )
    {
        return "E_PSC_NOTIFY_RECORD_MSG";
    }
    if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_START ) &&
        ( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_END ) )
    {
        return "E_PSC_NOTIFY_PLAY_MSG";
    }
    if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_START ) &&
        ( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_END ) )
    {
        return "E_PSC_NOTIFY_VOD_PLAY_MSG";
    }
    if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_START ) &&
        ( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_END ) )
    {
        return "E_PSC_NOTIFY_RB_MSG";
    }
    if( ( msg->XTYPE >= PANEL_MSG_FIRST ) &&
        ( msg->XTYPE <= PANEL_MSG_LAST ) )
    {
        return "E_PSC_NOTIFY_PVR_MSG";
    }
    if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_START ) &&
        ( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_END ) )
    {
        return "E_PSC_NOTIFY_INTERNAL_LIVE_MSG";
    }
    if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_START ) &&
        ( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_END ) )
    {
        return "E_PSC_NOTIFY_INTERNAL_DTUNE_MSG";
    }

    switch( msg->XTYPE )
    {
    case E_XCONFLICT_NOTIFY_OCCURRED:
        return "E_XCONFLICT_NOTIFY_OCCURRED";
    case E_XCONFLICT_NOTIFY_RESOLVED:
        return "E_XCONFLICT_NOTIFY_RESOLVED";
    case E_XPVR_NOTIFY_CREATED_LIVE:
        return "E_XPVR_NOTIFY_CREATED_LIVE";
    case E_XPVR_NOTIFY_START_LIVE:
        return "E_XPVR_NOTIFY_START_LIVE";
    case E_XPVR_NOTIFY_STOP_LIVE:
        return "E_XPVR_NOTIFY_STOP_LIVE";
    case E_XPVR_NOTIFY_DESTROYED_LIVE:
        return "E_XPVR_NOTIFY_DESTROYED_LIVE";
    case E_XPVR_NOTIFY_LIVE_SNATCHED:
        return "E_XPVR_NOTIFY_LIVE_SNATCHED";
    case E_XPVR_NOTIFY_END_LIVE:
        return "E_XPVR_NOTIFY_END_LIVE";
    case E_XPVR_NOTIFY_WARN_LIVE:
        return "E_XPVR_NOTIFY_WARN_LIVE";
    case E_XPVR_NOTIFY_CREATED_DTUNE:
        return "E_XPVR_NOTIFY_CREATED_DTUNE";
    case E_XPVR_NOTIFY_START_DTUNE:
        return "E_XPVR_NOTIFY_START_DTUNE";
    case E_XPVR_NOTIFY_STOP_DTUNE:
        return "E_XPVR_NOTIFY_STOP_DTUNE";
    case E_XPVR_NOTIFY_DESTROYED_DTUNE:
        return "E_XPVR_NOTIFY_DESTROYED_DTUNE";
    case E_XPVR_NOTIFY_DTUNE_SNATCHED:
        return "E_XPVR_NOTIFY_DTUNE_SNATCHED";
    case E_XPVR_NOTIFY_WARN_DTUNE:
        return "E_XPVR_NOTIFY_WARN_DTUNE";
    case E_XPVR_NOTIFY_CREATED_RECORD:
        return "E_XPVR_NOTIFY_CREATED_RECORD";
    case E_XPVR_NOTIFY_START_RECORD:
        return "E_XPVR_NOTIFY_START_RECORD";
    case E_XPVR_NOTIFY_STOP_RECORD:
        return "E_XPVR_NOTIFY_STOP_RECORD";
    case E_XPVR_NOTIFY_DESTROYED_RECORD:
        return "E_XPVR_NOTIFY_DESTROYED_RECORD";
    case E_XPVR_NOTIFY_CREATED_PLAY:
        return "E_XPVR_NOTIFY_CREATED_PLAY";
    case E_XPVR_NOTIFY_START_PLAY:
        return "E_XPVR_NOTIFY_START_PLAY";
    case E_XPVR_NOTIFY_STOP_PLAY:
        return "E_XPVR_NOTIFY_STOP_PLAY";
    case E_XPVR_NOTIFY_DESTROYED_PLAY:
        return "E_XPVR_NOTIFY_DESTROYED_PLAY";
    case E_XPVR_NOTIFY_SPEED:
        return "E_XPVR_NOTIFY_SPEED";
    case E_XPVR_NOTIFY_OFFSET:
        return "E_XPVR_NOTIFY_OFFSET";
    case E_XPVR_NOTIFY_REACHED_BEGIN:
        return "E_XPVR_NOTIFY_REACHED_BEGIN";
    case E_XPVR_NOTIFY_REACHED_END:
        return "E_XPVR_NOTIFY_REACHED_END";
    case E_XPVR_NOTIFY_WARN_PLAY:
        return "E_XPVR_NOTIFY_WARN_PLAY";
    case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
        return "E_XPVR_NOTIFY_REACHED_INTERRUPTION";
    case E_XPVR_NOTIFY_REACHED_NEW_EVENT: /*NEW_RB*/
        return "E_XPVR_NOTIFY_REACHED_NEW_EVENT";
    case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
        return "E_XCATALOG_NOTIFY_PROGRAM_DELETED";
    /*internal notifications (inside PSC)*/
    case E_PSC_NOTIFY_INTERNAL_SCHEDULER:
        return "E_PSC_NOTIFY_INTERNAL_SCHEDULER";
    case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_TIMER:
        return "E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_TIMER";
    case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_DISK_POWER_CHANGE:
        return "E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_DISK_POWER_CHANGE";
    case E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE:
        return "E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE";
    case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
        return "E_XCATALOG_NOTIFY_PROGRAM_REMINDER";
    case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
        return "E_XCATALOG_NOTIFY_PROGRAM_ADDED";
    case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
        return "E_XCATALOG_NOTIFY_PROGRAM_UPDATED";
    case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
        return "E_XPVR_NOTIFY_TUNING_STATE_CHANGED";
    /* to end the notifications */
    case E_XNOTIFY_TYPE_EXTERNAL_LAST:
        return "E_XNOTIFY_TYPE_EXTERNAL_LAST";
    default:
        break;
    }
    return "XNOTIFY_TYPE UKNOWN";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XeventStatus( _in_ const XEVENT_STATUS event_stat )
{
    XDEBUG_DEFINE_FUNC("TYPE2STR_XeventStatus")

    switch( event_stat )
    {
    case E_XEVENT_STAT_RECORD: return "RECORD";
    case E_XEVENT_STAT_RECORDING: return "RECORDING";
    case E_XEVENT_STAT_PARTIAL_RECORDING: return "PART-ING";
    case E_XEVENT_STAT_FAILED_RECORDING: return "FAILED";
    case E_XEVENT_STAT_RECORDED: return "RECORDED";
    case E_XEVENT_STAT_PARTIAL_RECORDED: return "PARTIAL";
    case E_XEVENT_STAT_REMIND: return "REMIND";
    case E_XEVENT_STAT_REMINDED: return "REMINDED";
    default:
        break;
    }
    return "UNKNOWN EVENT STATUS";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XrecordReason( _in_ const XRECORD_REASON reason )
{
    XDEBUG_DEFINE_FUNC("TYPE2STR_XrecordReason")

    switch( reason )
    {
    case E_XREC_ERR_REASON_OK:              return "REC_OKAY     ";
    case E_XREC_ERR_REASON_REQUESTED:       return "REC_REQUESTED";
    case E_XREC_ERR_REASON_RESTARTED:       return "REC_PRORAM_RESTARTED";
    case E_XREC_ERR_REASON_TIME_PASSED:     return "REC_TIME_PASSED";

    case E_XREC_ERR_REASON_NO_DISK:             return "REC_NO_DISK";
    case E_XREC_ERR_REASON_RESERVED_1:          return "REC_REASON_RESERVED_1";
    case E_XREC_ERR_REASON_RECORD_NEVER_ENDED:  return "REC_NEVER_END";
    case E_XREC_ERR_REASON_RESERVED_2:          return "REC_REASON_RESERVED_2";
    case E_XREC_ERR_REASON_RESERVED_3:          return "REC_REASON_RESERVED_3";
    case E_XREC_ERR_REASON_TIMEOUT:             return "REC_TIMEOUT";
    case E_XREC_ERR_REASON_TUNER_NOT_RELEASED:  return "TUNER_NOT_RELEASED";

    case E_XREC_ERR_REASON_RESERVED_4:          return "REC_REASON_RESERVED_4";
    case E_XREC_ERR_UNREALIZE_FAIL:             return "UNREALIZE_FAILED";
    case E_XREC_ERR_REALIZE_FAIL:               return "REALIZE_FAILED";
    case E_XREC_ERR_SVL_FAIL:                   return "SVL_FAILED";
    case E_XREC_ERR_SVL_INDEX_FAIL:             return "SVL_INDEX_FAILED";
    case E_XREC_ERR_CURRENT_EVENT_IS_LATER:     return "CURRENT_EVENT_AFTER";
    case E_XREC_WARN_REASON_CA_NORUN:           return "REC_CA_NORUN";
    case E_XREC_WARN_REASON_CA_STOPPED:         return "REC_CA_STOPPED";
    case E_XREC_ERR_REASON_FILE_ERROR:          return "E_XREC_ERR_REASON_FILE_ERROR";
    case E_XREC_WARN_REASON_WRONG_TIMING:       return "REC_WRONG_TIMING";
    case E_XREC_WARN_REASON_TUNE_FAILED:        return "REC_TUNE_FAILED";
    case E_XREC_WARN_REASON_SERVICE_FAILED:     return "REC_SERVICE_FAILED";
    case E_XREC_ERR_REASON_MW_SHUTDOWN:         return "E_XREC_ERR_REASON_MW_SHUTDOWN";
    case E_XREC_WARN_REASON_RECORD_FAILED:      return "REC_RECORD_FAILED";
    case E_XREC_WARN_REASON_PROGRAM_FAILED:     return "REC_PROGRAM_FAILED";
    case E_XREC_WARN_REASON_STREAM_FAILED:      return "REC_STREAM_FAILED";
    case E_XREC_WARN_REASON_CONFLICT_USER_REQUEST:  return "REC_USER_REQUEST";
    case E_XREC_WARN_REASON_RECORD_STOPPED:     return "REC_STOPPED";
    case E_XREC_WARN_REASON_CA_NEED_CARD:       return "REC_CA_NEED_CARD";
    case E_XREC_WARN_REASON_CA_NO_ALLOW:        return "REC_CA_NO_ALLOW";
    case E_XREC_WARN_REASON_CA_UNKNOWN:         return "REC_CA_UNKNOWN";
    case E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS:          return "REC_SYSTEM_SIGNAL_LOSS";
    case E_XREC_WARN_REASON_CONFLICT:                   return "REC_CONFLICT";
    case E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE:   return "REC_SCHEDULE_CHANGE";
    case E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE:      return "REC_NON_AVAILABLE";
    case E_XREC_ERR_FILE_LOST:                          return "REC_FILE_LOST";
    case E_XREC_ERR_FILE_CHOP:                          return "REC_FILE_CHOP";
    case E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE:     return "UNSUPPORTED_STREAM";
    case E_XREC_ERR_REASON_DISK_CHECK:                  return "REC_DISK_CHECK";
    case E_XREC_ERR_REASON_UNKNOWN:                     return "REC_ERR_REASON_UNKNOWN";
    case E_XREC_WARN_REASON_UNKNOWN:                    return "REC_WARN_REASON_UNKNOWN";
    case E_XREC_WARN_REASON_WRONG_TIER_TABLE:           return "WRONG_TIER_TABLE";
    case E_XREC_WARN_REASON_CA_NO_PERMISSIONS:  return "CA_NO_PERMISSIONS";
    case E_XREC_ERR_REASON_WRONG_CONTENT_GROUP: return "WRONG_CONTENT_GROUP";
    case E_XREC_ERR_REASON_DISAPPEARED:         return "DISAPPEARED";
    case E_XREC_ERR_VOD_401_UNAUTHORIZED: return "VOD_401_UNAUTHORIZED";
    case E_XREC_ERR_VOD_402_PAYMENT_REQUIRED: return "VOD_402_PAYMENT_REQUIRED";
    case E_XREC_ERR_VOD_404_NOT_FOUND: return "VOD_404_NOT_FOUND";
    case E_XREC_ERR_VOD_414_URI_TOO_LONG: return "VOD_414_URI_TOO_LONG";
    case E_XREC_ERR_VOD_451_INVALID_PARAMETER: return "VOD_451_INVALID_PARAMETER";
    case E_XREC_ERR_VOD_453_NO_BANDWIDTH: return "VOD_453_NO_BANDWIDTH";
    case E_XREC_ERR_VOD_457_INVALID_RANGE: return "VOD_457_INVALID_RANGE";
    case E_XREC_ERR_VOD_462_DESTINATION_UNREACH: return "VOD_462_DESTINATION_UNREACH";
    case E_XREC_ERR_VOD_UNEXPECTED_CLIENT_ERROR: return "VOD_UNEXPECTED_CLIENT_ERROR";
    case E_XREC_ERR_VOD_500_INTERNAL_SERVER_ERROR: return "VOD_500_INTERNAL_SERVER_ERROR";
    case E_XREC_ERR_VOD_501_NOT_IMPLEMENTED: return "VOD_501_NOT_IMPLEMENTED";
    case E_XREC_ERR_VOD_502_BAD_GATEWAY: return "VOD_502_BAD_GATEWAY";
    case E_XREC_ERR_VOD_503_SERVICE_UNAVAILABLE: return "VOD_503_SERVICE_UNAVAILABLE";
    case E_XREC_ERR_VOD_504_GATEWAY_TIMEOUT: return "VOD_504_GATEWAY_TIMEOUT";
    case E_XREC_ERR_VOD_505_RTSP_VERSION_NOT_SUPPORT: return "VOD_505_RTSP_VERSION_NOT_SUPPORT";
    case E_XREC_ERR_VOD_551_OPTION_NOT_SUPPORT: return "VOD_551_OPTION_NOT_SUPPORT";
    case E_XREC_ERR_VOD_UNEXPECTED_SERVER_ERROR: return "VOD_UNEXPECTED_SERVER_ERROR";
    case E_XREC_ERR_VOD_2401_TICKET_EXPIRED: return "VOD_2401_TICKET_EXPIRED";
    case E_XREC_ERR_VOD_4400_ERROR_READING_CONTENT: return "VOD_4400_ERROR_READING_CONTENT";
    case E_XREC_ERR_VOD_5200_RESOURCE_UNAVAILABLE: return "VOD_5200_RESOURCE_UNAVAILABLE";
    case E_XREC_ERR_VOD_5402_CLIENT_TERMINATED: return "VOD_5402_CLIENT_TERMINATED";
    case E_XREC_ERR_VOD_5403_SERVER_SHUTDOWN: return "VOD_5403_SERVER_SHUTDOWN";
    case E_XREC_ERR_VOD_5502_INTERNAL_SERVER_ERROR: return "VOD_5502_INTERNAL_SERVER_ERROR";
    case E_XREC_ERR_VOD_UNEXPECTED_ANNOUNCE_CODE: return "VOD_UNEXPECTED_ANNOUNCE_CODE";
    case E_XREC_ERR_VOD_HEART_BEAT_TIMEOUT: return "VOD_HEART_BEAT_TIMEOUT";
    case E_XREC_ERR_VOD_HEART_BEAT_ERROR: return "VOD_HEART_BEAT_ERROR";
    case E_XREC_ERR_VOD_CA_INVALID_REQUEST_SIGNATURE: return "VOD_CA_INVALID_REQUEST_SIGNATURE";
    case E_XREC_ERR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED: return "VOD_CA_CARD_PURCHASE_NOT_VALIDATED";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_1: return "VOD_CA_INTERNAL_ERROR_1";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_2: return "VOD_CA_INTERNAL_ERROR_2";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_3: return "VOD_CA_INTERNAL_ERROR_3";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_4: return "VOD_CA_INTERNAL_ERROR_4";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_5: return "VOD_CA_INTERNAL_ERROR_5";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_6: return "VOD_CA_INTERNAL_ERROR_6";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_7: return "VOD_CA_INTERNAL_ERROR_7";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_8: return "VOD_CA_INTERNAL_ERROR_8";
    case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_9: return "VOD_CA_INTERNAL_ERROR_9";
    case E_XREC_WARN_REASON_THERMAL_SHUTDOWN:return "REC_THERMAL_SHUTDOWN";
    case E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT:      return "E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT";
    case E_XREC_ERR_IP_HTTP_BAD_REQUEST:            return "E_XREC_ERR_IP_HTTP_BAD_REQUEST";
    case E_XREC_ERR_IP_HTTP_PROTOCOL_ERR:           return "E_XREC_ERR_IP_HTTP_PROTOCOL_ERR";
    case E_XREC_ERR_IP_CONNECT_REQ_FAILED:          return "E_XREC_ERR_IP_CONNECT_REQ_FAILED";
    case E_XREC_ERR_IP_CONTENT_NOT_FOUND:           return "E_XREC_ERR_IP_CONTENT_NOT_FOUND";
    case E_XREC_ERR_IP_INVALID_URL:                 return "E_XREC_ERR_IP_INVALID_URL";
    case E_XREC_ERR_IP_OBJECT_REDIRECTED:           return "E_XREC_ERR_IP_OBJECT_REDIRECTED";
    case E_XREC_ERR_IP_HTTP_INTERNAL_ERROR:         return "E_XREC_ERR_IP_HTTP_INTERNAL_ERROR";
    case E_XREC_ERR_IP_SERVER_ERROR:                return "E_XREC_ERR_IP_SERVER_ERROR";
    case E_XREC_ERR_IP_NETWORK_DOWN:                return "E_XREC_ERR_IP_NETWORK_DOWN";
    case E_XREC_ERR_IP_CONNECTION_REFUSED:          return "E_XREC_ERR_IP_CONNECTION_REFUSED";
    case E_XREC_ERR_IP_ACCESS_DENIED:               return "E_XREC_ERR_IP_ACCESS_DENIED";
    case E_XREC_ERR_IP_DNS_FAILED:                  return "E_XREC_ERR_IP_DNS_FAILED";
    case E_XREC_ERR_IP_CONTENT_GONE:                return "E_XREC_ERR_IP_CONTENT_GONE";
    case E_XREC_ERR_IP_ERROR_UNSPECIFIED:           return "E_XREC_ERR_IP_ERROR_UNSPECIFIED";
    case E_XREC_ERR_IP_PROTOCOL_NOT_SUPPORTED:      return "E_XREC_ERR_IP_PROTOCOL_NOT_SUPPORTED";
    case E_XREC_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED:    return "E_XREC_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED";
    case E_XREC_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:    return "E_XREC_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED";
    case E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:  return "E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE";
    case E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE:         return "E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE";
    case E_XREC_ERR_PMT_IS_NOT_AVAILABLE:                   return "E_XREC_ERR_PMT_IS_NOT_AVAILABLE";
    case E_XREC_ERR_EVENT_UNDERFLOW:                        return "E_XREC_ERR_EVENT_UNDERFLOW";
    case E_XREC_ERR_IP_MAX_SESSION_REACHED:         return "E_XREC_ERR_IP_MAX_SESSION_REACHED";
    case E_XREC_WARN_REASON_TUNER_DEVICE:           return "E_XREC_WARN_REASON_TUNER_DEVICE";
    case E_XREC_ERR_REASON_MOVED_TO_PAST:           return "E_XREC_ERR_REASON_MOVED_TO_PAST";
    case E_XREC_ERR_IP_CA_BAD_CARD:                  return "E_XREC_ERR_IP_CA_BAD_CARD";
    case E_XREC_ERR_IP_CA_CONTENT_ERROR:             return "E_XREC_ERR_IP_CA_CONTENT_ERROR";
    case E_XREC_ERR_IP_CA_CONTENT_NOT_FOUND:         return "E_XREC_ERR_IP_CA_CONTENT_NOT_FOUND";
    case E_XREC_ERR_IP_IMPORT_BAD_FILE:              return "E_XREC_ERR_IP_IMPORT_BAD_FILE";
    case E_XREC_ERR_IP_ERR_CA_INTERNAL:              return "E_XREC_ERR_IP_ERR_CA_INTERNAL";
    case E_XREC_ERR_REASON_CONNECTION_ERROR:         return "E_XREC_ERR_REASON_CONNECTION_ERROR";
    case E_XREC_ERR_FILE_METADATA_WRONG_EVENT:       return "E_XREC_ERR_FILE_METADATA_WRONG_EVENT";
    case E_XREC_ERR_FILE_METADATA_WRONG_PACKET:      return "E_XREC_ERR_FILE_METADATA_WRONG_PACKET";
    case E_XREC_ERR_FILE_METADATA_WRONG_TIME:        return "E_XREC_ERR_FILE_METADATA_WRONG_TIME";
    case E_XREC_ERR_FILE_METADATA_OUT_OF_ORDER:      return "E_XREC_ERR_FILE_METADATA_OUT_OF_ORDER";
    case E_XREC_ERR_FILE_METADATA_MISSING_EVENT:     return "E_XREC_ERR_FILE_METADATA_MISSING_EVENT";
    case E_XREC_ERR_FILE_METADATA_UNEXPECTED_EVENT:  return "E_XREC_ERR_FILE_METADATA_UNEXPECTED_EVENT";
    case E_XREC_ERR_FILE_METADATA_INVALID_PARAM:     return "E_XREC_ERR_FILE_METADATA_INVALID_PARAM";
    case E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED: return "E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED";
    case E_XREC_ERR_IP_CA_SCRAMBLING_INFO:           return "E_XREC_ERR_IP_CA_SCRAMBLING_INFO";
    case E_XREC_ERR_REASON_PFR_FAILURE:              return "E_XREC_ERR_REASON_PFR_FAILURE";
    case E_XREC_ERR_REASON_PFR_SUCCESS:              return "E_XREC_ERR_REASON_PFR_SUCCESS";

    case E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:              return "E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED";
    case E_XREC_WARN_DRM_NOT_ENTITLED:                                  return "E_XREC_WARN_DRM_NOT_ENTITLED";
    case E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED:                           return "E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED";
    case E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED:                       return "E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED";
    case E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED:                   return "E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED";
    case E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:                 return "E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT";
    case E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:                   return "E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED";
    case E_XREC_WARN_DRM_DOMAIN_RESTRICTED:                             return "E_XREC_WARN_DRM_DOMAIN_RESTRICTED";
    case E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:             return "E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME";
    case E_XREC_WARN_DRM_SUBLICENSE_MISSING:                            return "E_XREC_WARN_DRM_SUBLICENSE_MISSING";
    case E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR:                        return "E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR";
    case E_XREC_WARN_DRM_ACCESS_DENIED:                                 return "E_XREC_WARN_DRM_ACCESS_DENIED";
    case E_XREC_WARN_DRM_CONCURRENCY_ERROR:                             return "E_XREC_WARN_DRM_CONCURRENCY_ERROR";
    case E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING:                      return "E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING";
    default:
        break;
    }
    return "RECORD UNKNOWN REASON";
}

#endif /* TYPE_TO_STRING_ON */

/* EOF */
