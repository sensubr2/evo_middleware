
/***************************************************************************
 *     Copyright (c) 2003-2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: balvcr.c $ 
 * $brcm_Revision: 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/13 $ 
 * $brcm_Date: 6/18/08 2:39p $ 
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/vcr/balvcr.c $ 
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/13   6/18/08 2:39p agadre
 * CSP169490: Miinor debug print statment change.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/12   5/28/08 12:24p agadre
 * CSP168463: Add function balvcr_PlayPidSet.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_MX/1   5/16/08 1:00p cnovak
 * CSP165877: Support new audio PID types.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/10   5/15/08 4:27p agadre
 * CSP162906: Replace calls HARMONIZER_GetXConConfig ->
 * balvcr_GetXConConfig.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/9   5/15/08 11:54a agadre
 * CSP162906: 1) Add function balvcr_GetXConStreamConfig. Replaces all
 * calls to HARMONIZER_GetXConStreamConfig( with
 * balvcr_GetXConStreamConfig).
 * 2) CSP160542 - Add audio and video decoder mutex locks when configuring
 * the record and play drivers.
 * 3) Add function balvcr_SavePmtData. Also Report PMT data to the CORE by
 * calling the COREPmtTransferXt function.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/8   4/28/08 10:58a agadre
 * CSP163742: This implements the Eof/Bof state machine to accurately
 * report an end/begin of file event.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/6   4/17/08 1:57p agadre
 * CSP162906: Get the audio and video format information from HDI instead
 * of from the Harmonizer.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/5   4/16/08 3:16p agadre
 * CSP163141: Add code to set the PIDs on a record instance.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/4   4/14/08 1:36p agadre
 * CSP162087: Send beginning and end of file events to CORE.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/3   4/4/08 10:43a agadre
 * CSP161528: Remove and XL_ references.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/1   3/31/08 1:34p agadre
 * CSP160784: :
 * 
 * agadre_97454_NDS_HDI4/5   3/31/08 1:11p agadre
 * CSP160784: try to fix header for checkin comment
 * 
 ***************************************************************************/


#define HAS_740X 1

#include "brcm_live_xtv.h"
#include "brcm_live_magnum.h"

#include "brcm_pvr_record_xtv.h"
#include "brcm_pvr_record_magnum.h"

#include "brcm_pvr_play_xtv.h"
#include "brcm_pvr_play_magnum.h"

#include "brcm_inject_xtv.h"
#include "brcm_inject_magnum.h"

#include "brcm_av_trick_mode_config_magnum.h"

#include "brcm_atomic.h"
#include "brcm_event.h"
#include "brcm_memory.h"
#include "brcm_task.h"
#include "brcm_eventreporting.h"

#define BRCM_XTV_LITE_NO_DEBUG
//#define BRCM_XTV_LITE_ALLOW_ECM_PID_0

#include "brcm_fileops_xtvfs.h"
#include "xtvfsapi.h"

#include "bstd.h"
#include "berr.h"
#include "bkni.h"
#include "bkni_multi.h"

#include "xtvtypes.h"
#include "xtvliteextensions.h"

#include "magnumenv.h"
#include "balvcr.h"
#include "hx_vcr_priv.h"
#include "hdidemux_impl.h"
#include "hdifront_impl.h"

BDBG_MODULE( balvcr ) ;

//#define BRCM_XTV_LITE_AUDIO_DISABLED

#define BRCM_XTV_LITE_XL_X_TEST_FILE_NAME "xlrptstfile.txt"
#define BRCM_XTV_LITE_XL_X_TEST_FILE_PATH_AND_NAME \
    "a:/tgtsvr/" BRCM_XTV_LITE_XL_X_TEST_FILE_NAME

#define BRCM_XTV_LITE_SD_HD_CROSSOVER_BIT_RATE_PER_SECOND_C         10000000
#define BRCM_XTV_LITE_SD_PEAK_BIT_RATE_PER_SECOND_C                 15000000
#define BRCM_XTV_LITE_HD_PEAK_BIT_RATE_PER_SECOND_C                 20000000
#define BRCM_XTV_LITE_MAX_SYSTEM_THROUGHPUT_BIT_RATE_PER_SECOND_C   80000000

#define BRCM_XTV_LITE_SD_DESCRAMBLING_KEY_PERIOD_SECONDS_C 10
#define BRCM_XTV_LITE_SD_AVG_GOPS_PER_SECOND_C 2

#define BRCM_XTV_LITE_HD_DESCRAMBLING_KEY_PERIOD_SECONDS_C 10
#define BRCM_XTV_LITE_HD_AVG_GOPS_PER_SECOND_C 2

#define BRCM_XTV_LITE_STATUS_UNINITED 0x00000000
#define BRCM_XTV_LITE_STATUS_AUDIO    22
#define BRCM_XTV_LITE_STATUS_VIDEO    24
#define BRCM_XTV_LITE_STATUS_READY    0x1
#define BRCM_XTV_LITE_STATUS_IN_USE   0x2
#define BRCM_XTV_LITE_STATUS_MASK \
    ( BRCM_XTV_LITE_STATUS_READY \
      | BRCM_XTV_LITE_STATUS_IN_USE \
    )
#define BRCM_XTV_LITE_STATUS_WAIT  0x04000000
#define BRCM_XTV_LITE_STATUS_ERROR 0x10000000

typedef enum BrcmXtvLite_Status_e
{
    BrcmXtvLite_Status_eError = BRCM_XTV_LITE_STATUS_ERROR
    , BrcmXtvLite_Status_eUninited = BRCM_XTV_LITE_STATUS_UNINITED

    , BrcmXtvLite_Status_eAudioReady
        = BRCM_XTV_LITE_STATUS_READY << BRCM_XTV_LITE_STATUS_AUDIO
    , BrcmXtvLite_Status_eVideoReady
        = BRCM_XTV_LITE_STATUS_READY << BRCM_XTV_LITE_STATUS_VIDEO
    , BrcmXtvLite_Status_eReady
        = BrcmXtvLite_Status_eAudioReady
        | BrcmXtvLite_Status_eVideoReady

    , BrcmXtvLite_Status_eAudioStarted
        = BRCM_XTV_LITE_STATUS_IN_USE << BRCM_XTV_LITE_STATUS_AUDIO
    , BrcmXtvLite_Status_eVideoStarted
        = BRCM_XTV_LITE_STATUS_IN_USE << BRCM_XTV_LITE_STATUS_VIDEO
    , BrcmXtvLite_Status_eStarted
        = BrcmXtvLite_Status_eAudioStarted
        | BrcmXtvLite_Status_eVideoStarted

    , BrcmXtvLite_Status_eNotifyOpen
        = BRCM_XTV_LITE_STATUS_WAIT
        | BRCM_NOTIFYING_FUNCTION_OPEN_C
    , BrcmXtvLite_Status_eNotifyClose
        = BRCM_XTV_LITE_STATUS_WAIT
        | BRCM_NOTIFYING_FUNCTION_CLOSE_C
    , BrcmXtvLite_Status_eNotifyStart
        = BRCM_XTV_LITE_STATUS_WAIT
        | BRCM_NOTIFYING_FUNCTION_START_C
    , BrcmXtvLite_Status_eNotifyStop
        = BRCM_XTV_LITE_STATUS_WAIT
        | BRCM_NOTIFYING_FUNCTION_STOP_C

    , BrcmXtvLite_Status_eNotifyFlush
        = BRCM_XTV_LITE_STATUS_WAIT
        | BRCM_NOTIFYING_FUNCTION_TASK_C
        | BRCM_NOTIFYING_FUNCTION_FLUSH_C,

} BrcmXtvLite_Status_et ;

typedef struct BrcmXtvLite_State_AV_s
{
    void *pv_brcm_av_instance_state ;
    Brcm_Status_et e_brcm_status_av ;
    void *pv_custom ;
    unsigned int aui_brcm_av_operations[ 1 ] ;

} BrcmXtvLite_State_AV_st ;

typedef struct BrcmXtvLite_State_Live_s
{
    BrcmLive_InstanceState_ht h_brcm_live_instance_state ;
    BrcmLive_Status_et e_brcm_live_status ;
    void *pv_custom ;
    BrcmLive_Operations_st st_brcm_live_operations ;

} BrcmXtvLite_State_Live_st ;

typedef enum BrcmXtvLite_Status_Inject_e
{
    BrcmXtvLite_Status_Inject_eNotifySpeedSet
        = BRCM_XTV_LITE_STATUS_WAIT
        | BrcmInject_NotifyingFunction_eSpeedSet

    , BrcmXtvLite_Status_eNotifyInject
        = BRCM_XTV_LITE_STATUS_WAIT
        | BrcmInject_NotifyingFunction_eInject

} BrcmXtvLite_Status_Inject_et ;

typedef struct BrcmXtvLite_State_Inject_s
{
    BrcmInject_InstanceState_ht h_brcm_inject_instance_state ;
    BrcmInject_Status_et e_brcm_inject_status ;
    void *pv_custom ;
    BrcmInject_Operations_st st_brcm_inject_operations ;

} BrcmXtvLite_State_Inject_st ;

typedef enum BrcmXtvLite_Status_PvrRecord_e
{
    BrcmXtvLite_Status_PvrRecord_eNotifyDataSave
        = BRCM_XTV_LITE_STATUS_WAIT
        | ( unsigned int )BrcmPvrRecord_NotifyingFunction_eDataSave

} BrcmXtvLite_Status_PvrRecord_et ;

typedef struct BrcmXtvLite_State_PvrRecord_s
{
    BrcmPvrRecord_InstanceState_ht h_brcm_pvr_record_instance_state ;
    BrcmPvrRecord_Status_et e_brcm_pvr_record_status ;
    void *pv_custom ;
    BrcmPvrRecord_Operations_st st_brcm_pvr_record_operations ;

} BrcmXtvLite_State_PvrRecord_st ;

typedef enum BrcmXtvLite_Status_PvrPlay_e
{
    BrcmXtvLite_Status_PvrPlay_eNotifyResolutionSet
        = BRCM_XTV_LITE_STATUS_WAIT
        | BrcmPvrPlay_NotifyingFunction_eResolutionSet
    , BrcmXtvLite_Status_PvrPlay_eNotifyPositionSet
        = BRCM_XTV_LITE_STATUS_WAIT
        | BrcmPvrPlay_NotifyingFunction_eTimeSet
    , BrcmXtvLite_Status_PvrPlay_eNotifySpeedSet
        = BRCM_XTV_LITE_STATUS_WAIT
        | BrcmPvrPlay_NotifyingFunction_eSpeedSet

    , BrcmXtvLite_Status_PvrPlay_eNotifyDataRetrieve
        = BRCM_XTV_LITE_STATUS_WAIT
        | BrcmPvrPlay_NotifyingFunction_eDataRetrieve

} BrcmXtvLite_Status_PvrPlay_et ;

typedef struct BrcmXtvLite_State_PvrPlay_s
{
    BrcmPvrPlay_InstanceState_ht h_brcm_pvr_play_instance_state ;
    BrcmPvrPlay_Status_et e_brcm_pvr_play_status ;
    void *pv_custom ;
    BrcmPvrPlay_Operations_st st_brcm_pvr_play_operations ;

} BrcmXtvLite_State_PvrPlay_st ;

typedef struct BrcmXtvLite_State_DataPath_s
{
    BrcmXtvLite_Status_et e_brcm_xtv_x_status ;

    unsigned int ui_id ;

    unsigned long ul_tuner ;
    unsigned long ul_decoder ;
    unsigned long ul_demux ;

    unsigned int f_display_created ;
    unsigned int f_audio_created ;

    unsigned int ui_num_brcm_pid_list ;
    BrcmPid_st *pst_brcm_pid_list ;

} BrcmXtvLite_State_DataPath_st ;

#define BRCM_XTV_LITE_STATE_CONNECTION_LOCK_C       0x10000000
#define BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C  0xf0000000

typedef struct BrcmXtvLite_State_Connection_s
{
    unsigned int f_locked ;

    unsigned int f_ca_path_opened ;

    BrcmEvent_State_ht h_brcm_event_state ;

    BrcmXtvLite_State_DataPath_st st_brcm_xtv_lite_state_data_path ;

    union
    {
        BrcmXtvLite_State_AV_st st_brcm_xtv_lite_state_av ;

        BrcmXtvLite_State_Live_st st_brcm_xtv_lite_state_live ;
        BrcmXtvLite_State_Inject_st st_brcm_xtv_lite_state_inject ;
        BrcmXtvLite_State_PvrRecord_st st_brcm_xtv_lite_state_pvr_record ;
        BrcmXtvLite_State_PvrPlay_st st_brcm_xtv_lite_state_pvr_play ;

    } u_brcm_xtv_lite_state_av ;

} BrcmXtvLite_State_Connection_st ;

typedef struct BrcmXtvLite_State_s
{
    BrcmXtvLite_State_Connection_st
        *pst_brcm_xtv_lite_state_connection_live ;
    BrcmXtvLite_State_Connection_st
        *pst_brcm_xtv_lite_state_connection_inject ;
    BrcmXtvLite_State_Connection_st
        *pst_brcm_xtv_lite_state_connection_pvr_record ;
    BrcmXtvLite_State_Connection_st
        *pst_brcm_xtv_lite_state_connection_pvr_play ;

    XCONNECTION xconnection ;
    unsigned int ui_unique_id ;

    char *sz_path_to_files ;
    char *sz_file_name ;

    struct BrcmXtvLite_State_s
        *pst_brcm_xtv_lite_state_next ;

} BrcmXtvLite_State_st ;

typedef enum BrcmXtvLite_State_Type_e
{
    BrcmXtvLite_State_Type_eLive
    , BrcmXtvLite_State_Type_eInject
    , BrcmXtvLite_State_Type_ePvrRecord
    , BrcmXtvLite_State_Type_ePvrPlay


} BrcmXtvLite_State_Type_et ;

#define BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION  0x10000000
#define BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE           0x01000000
#define BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD         0x02000000
#define BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY           0x04000000
#define BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT         0x08000000
#define BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND      0x00000001
#define BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE    0x00000002
#define BRCM_XTV_LITE_STATE_OPERATION_OPERATION_UNLOCK    0x00000004
#define BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY   0x00000008
#define BRCM_XTV_LITE_STATE_OPERATION_OPERATION_READ_ONLY 0x80000000

typedef enum BrcmXtvLite_State_Operation_e
{
    BrcmXtvLite_State_Operation_eLiveFindMatchXConnection
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
    , BrcmXtvLite_State_Operation_ePvrRecordFindMatchXConnection
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
    , BrcmXtvLite_State_Operation_ePvrPlayFindMatchXConnection
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
    , BrcmXtvLite_State_Operation_eInjectFindMatchXConnection
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT

    , BrcmXtvLite_State_Operation_eLiveFindMatchXConnectionReadOnly
        = BrcmXtvLite_State_Operation_eLiveFindMatchXConnection
        | BRCM_XTV_LITE_STATE_OPERATION_OPERATION_READ_ONLY
    , BrcmXtvLite_State_Operation_ePvrRecordFindMatchXConnectionReadOnly
        = BrcmXtvLite_State_Operation_ePvrRecordFindMatchXConnection
        | BRCM_XTV_LITE_STATE_OPERATION_OPERATION_READ_ONLY
    , BrcmXtvLite_State_Operation_ePvrPlayFindMatchXConnectionReadOnly
        = BrcmXtvLite_State_Operation_ePvrPlayFindMatchXConnection
        | BRCM_XTV_LITE_STATE_OPERATION_OPERATION_READ_ONLY
    , BrcmXtvLite_State_Operation_eInjectFindMatchXConnectionReadOnly
        = BrcmXtvLite_State_Operation_eInjectFindMatchXConnection
        | BRCM_XTV_LITE_STATE_OPERATION_OPERATION_READ_ONLY

    , BrcmXtvLite_State_Operation_eLiveCreate
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
    , BrcmXtvLite_State_Operation_ePvrRecordCreate
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
    , BrcmXtvLite_State_Operation_ePvrPlayCreate
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
    , BrcmXtvLite_State_Operation_eInjectCreate
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT

    , BrcmXtvLite_State_Operation_eLiveUnlock
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_UNLOCK
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
    , BrcmXtvLite_State_Operation_ePvrRecordUnlock
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_UNLOCK
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
    , BrcmXtvLite_State_Operation_ePvrPlayUnlock
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_UNLOCK
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
    , BrcmXtvLite_State_Operation_eInjectUnlock
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_UNLOCK
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT

    , BrcmXtvLite_State_Operation_eLiveDestroy
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
    , BrcmXtvLite_State_Operation_ePvrRecordDestroy
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
    , BrcmXtvLite_State_Operation_ePvrPlayDestroy
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
    , BrcmXtvLite_State_Operation_eInjectDestroy
        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY
        | BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        | BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT

    , BrcmXtvLite_State_Operation_eLiveUnlockAndDestroy
        = BrcmXtvLite_State_Operation_eLiveUnlock
        | BrcmXtvLite_State_Operation_eLiveDestroy
    , BrcmXtvLite_State_Operation_ePvrRecordUnlockAndDestroy
        = BrcmXtvLite_State_Operation_ePvrRecordUnlock
        | BrcmXtvLite_State_Operation_ePvrRecordDestroy
    , BrcmXtvLite_State_Operation_ePvrPlayUnlockAndDestroy
        = BrcmXtvLite_State_Operation_ePvrPlayUnlock
        | BrcmXtvLite_State_Operation_ePvrPlayDestroy
    , BrcmXtvLite_State_Operation_eInjectUnlockAndDestroy
        = BrcmXtvLite_State_Operation_eInjectUnlock
        | BrcmXtvLite_State_Operation_eInjectDestroy

} BrcmXtvLite_State_Operation_et ;

#if defined( BRCM_EVENTREPORTING )
static BrcmEventReporting_EnumerationMapEntry_st
    s_ast_brcm_event_reporting_enumeraton_map_entry_play_notify[ ] =
{
    {
        BrcmPvrPlay_NotifyingFunction_eOpen
        , "BrcmPvrPlay_NotifyingFunction_eOpen"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eClose
        , "BrcmPvrPlay_NotifyingFunction_eClose"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eStart
        , "BrcmPvrPlay_NotifyingFunction_eStart"
    }
    , {
       BrcmPvrPlay_NotifyingFunction_ePlayTask
        , "BrcmPvrPlay_NotifyingFunction_ePlayTask"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eStop
        , "BrcmPvrPlay_NotifyingFunction_eStop"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eFlush
        , "BrcmPvrPlay_NotifyingFunction_eFlush"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eSpeedSet
        , "BrcmPvrPlay_NotifyingFunction_eSpeedSet"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eResolutionSet
        , "BrcmPvrPlay_NotifyingFunction_eResolutionSet"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_ePositionSet
        , "BrcmPvrPlay_NotifyingFunction_ePositionSet"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eTimeSet
        , "BrcmPvrPlay_NotifyingFunction_eTimeSet"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eDataRetrieve
        , "BrcmPvrPlay_NotifyingFunction_eDataRetrieve"
    }
    , {
        BrcmPvrPlay_NotifyingFunction_eUnspecified
        , "BrcmPvrPlay_NotifyingFunction_eUnspecified"
    }
    , { 0, 0 }
} ;

static BrcmEventReporting_EnumerationMap_st
    s_st_brcm_event_reporting_enumeration_map_play_notify =
{
    "BrcmPvrPlay_NotifyingFunction_et"
    , s_ast_brcm_event_reporting_enumeraton_map_entry_play_notify
} ;

static BrcmEventReporting_EnumerationMapEntry_st
    s_ast_brcm_event_reporting_enumeraton_map_entry_live_notify[ ] =
{
    {
        BrcmLive_NotifyingFunction_eOpen
        , "BrcmLive_NotifyingFunction_eOpen"
    }
    , {
        BrcmLive_NotifyingFunction_eClose
        , "BrcmLive_NotifyingFunction_eClose"
      }
    , {
        BrcmLive_NotifyingFunction_eStart
        , "BrcmLive_NotifyingFunction_eStart"
      }
    , {
        BrcmLive_NotifyingFunction_eLiveTask
        ,"BrcmLive_NotifyingFunction_eLiveTask"
      }
    , {
        BrcmLive_NotifyingFunction_eStop
        , "BrcmLive_NotifyingFunction_eStop"
      }
    , {
        BrcmLive_NotifyingFunction_eFlush
        , "BrcmLive_NotifyingFunction_eFlush"
      }
    , {
        BrcmLive_NotifyingFunction_eUnspecified
        , "BrcmLive_NotifyingFunction_eUnspecified"
      }
    , { 0, 0 }
} ;

static BrcmEventReporting_EnumerationMap_st
    s_st_brcm_event_reporting_enumeration_map_live_notify =
{
    "BrcmLive_NotifyingFunction_et"
    , s_ast_brcm_event_reporting_enumeraton_map_entry_live_notify
} ;

static BrcmEventReporting_EnumerationMapEntry_st
    s_ast_brcm_event_reporting_enumeraton_map_entry_record_notify[ ] =
{
    {
        BrcmPvrRecord_NotifyingFunction_eOpen
        , "BrcmPvrRecord_NotifyingFunction_eOpen"
    }
    , {
        BrcmPvrRecord_NotifyingFunction_eClose
        , "BrcmPvrRecord_NotifyingFunction_eClose"
      }
    , {
        BrcmPvrRecord_NotifyingFunction_eStart
        , "BrcmPvrRecord_NotifyingFunction_eStart"
      }
    , {
        BrcmPvrRecord_NotifyingFunction_eRecordTask
        ,"BrcmPvrRecord_NotifyingFunction_eRecordTask"
      }
    , {
        BrcmPvrRecord_NotifyingFunction_eStop
        , "BrcmPvrRecord_NotifyingFunction_eStop"
      }
    , {
        BrcmPvrRecord_NotifyingFunction_eFlush
        , "BrcmPvrRecord_NotifyingFunction_eFlush"
      }
    , {
        BrcmPvrRecord_NotifyingFunction_eDataSave
        , "BrcmPvrRecord_NotifyingFunction_eDataSave"
      }
    , {
        BrcmPvrRecord_NotifyingFunction_eUnspecified
        , "BrcmPvrRecord_NotifyingFunction_eUnspecified"
      }
    , { 0, 0 }
} ;

static BrcmEventReporting_EnumerationMap_st
    s_st_brcm_event_reporting_enumeration_map_record_notify =
{
    "BrcmPvrRecord_NotifyingFunction_et"
    , s_ast_brcm_event_reporting_enumeraton_map_entry_record_notify
} ;

static BrcmEventReporting_EnumerationMapEntry_st
    s_ast_brcm_event_reporting_enumeraton_map_entry_inject_notify[ ] =
{
    {
        BrcmInject_NotifyingFunction_eOpen
        , "BrcmInject_NotifyingFunction_eOpen"
    }
    , {
        BrcmInject_NotifyingFunction_eClose
        , "BrcmInject_NotifyingFunction_eClose"
      }
    , {
        BrcmInject_NotifyingFunction_eStart
        , "BrcmInject_NotifyingFunction_eStart"
      }
    , {
        BrcmInject_NotifyingFunction_eInjectTask
        ,"BrcmInject_NotifyingFunction_eInjectTask"
      }
    , {
        BrcmInject_NotifyingFunction_eFlush
        , "BrcmInject_NotifyingFunction_eFlush"
      }
    , {
        BrcmInject_NotifyingFunction_eSpeedSet
        , "BrcmInject_NotifyingFunction_eSpeedSet"
      }
    , {
        BrcmInject_NotifyingFunction_eInject
        , "BrcmInject_NotifyingFunction_eInject"
      }
    , {
        BrcmInject_NotifyingFunction_eUnspecified
        , "BrcmInject_NotifyingFunction_eUnspecified"
      }
    , { 0, 0 }
} ;

static BrcmEventReporting_EnumerationMap_st
    s_st_brcm_event_reporting_enumeration_map_inject_notify =
{
    "BrcmInject_NotifyingFunction_et"
    , s_ast_brcm_event_reporting_enumeraton_map_entry_inject_notify
} ;

#endif /* defined( BRCM_EVENTREPORTING ) */

#if defined( BRCM_EVENTREPORTING )
static BrcmEventReporting_EnumerationMapEntry_st
    s_ast_brcm_event_reporting_enumeration_map_entry_status[ ] =
{
    {
        Brcm_Status_eOK
        , "Brcm_Status_eOK"
    }
    , {
        Brcm_Status_eReserved
        , "Brcm_Status_eReserved"
    }
    , {
        Brcm_Status_eOpen
        , "Brcm_Status_eOpen"
    }
    , {
        Brcm_Status_eBegin
        , "Brcm_Status_eBegin"
    }
    , {
        Brcm_Status_eEnd
        , "Brcm_Status_eEnd"
    }
    , {
        Brcm_Status_eError
        , "Brcm_Status_eError"
    }
    , {
        Brcm_Status_eErrorNotOpen
        , "Brcm_Status_eErrorNotOpen"
    }
    , {
        Brcm_Status_eErrorClose
        , "Brcm_Status_eErrorClose"
    }
    , {
        Brcm_Status_eErrorNotStarted
        , "Brcm_Status_eErrorNotStarted"
    }
    , {
        Brcm_Status_eErrorAlreadyStarted
        , "Brcm_Status_eErrorAlreadyStarted"
    }
    , {
        Brcm_Status_eErrorOutOfMemory
        , "Brcm_Status_eErrorOutOfMemory"
    }
    , {
        Brcm_Status_eErrorBusy
        , "Brcm_Status_eErrorBusy"
    }
    , {
        Brcm_Status_eErrorOperation
        , "Brcm_Status_eErrorOperation"
    }
    , {
        Brcm_Status_eErrorPidChannel
        , "Brcm_Status_eErrorPidChannel"
    }
    , {
        Brcm_Status_eErrorNoFreeConnections
        , "Brcm_Status_eErrorNoFreeConnections"
    }
    , {
        Brcm_Status_eErrorNotInited
        , "Brcm_Status_eErrorNotInited"
    }
    , {
        Brcm_Status_eErrorCriticalFailure
        , "Brcm_Status_eErrorCriticalFailure"
    }
    , {
        Brcm_Status_eErrorUnknown
        , "Brcm_Status_eErrorUnknown"
    }
    , { 0, 0 }
} ;

static BrcmEventReporting_EnumerationMap_st
    s_st_brcm_event_reporting_enumeration_map_status =
{
    "Brcm_Status_et"
    , s_ast_brcm_event_reporting_enumeration_map_entry_status
} ;
#endif /* defined( BRCM_EVENTREPORTING ) */

static BOOLEAN balvcr_GetAudioFormat
	(
	XCONNECTION 			xconnection,
    BrcmAudio_Format_et 	*pe_brcm_audio_format,
    BRAP_DSPCHN_AudioType 	*pbrap_dspchn_audio_type
	);

static BOOLEAN balvcr_GetVideoFormat
	(
	XCONNECTION 			xconnection,
	BrcmVideo_Format_et 	*pe_brcm_video_format,
	BrcmVideo_Resolution_et	*pe_brcm_video_resolution,
	BrcmVideo_FrameRate_et 	*pe_brcm_video_frame_rate,
    BrcmVideo_FrameType_et 	*pe_brcm_video_frame_type
		);


static XL_STATUS balvcr_GetXConStreamConfig
	(
	XCONNECTION 		Xconn, 
	XL_STREAM_CONFIG 	*pxl_stream_config
	);

static XL_STATUS balvcr_GetXConConfig
( 
	XCONNECTION 			Xconn, 
	XL_XCON_DEVICE_CONFIG 	*pxl_xcon_device_config
	);

/*
 * map from demux number to parser band -
 * use lowest digit only as parser band, allowing many demuxes attached to one tuner
 */

static XL_STATUS BrcmXtvLite_GetParserBandFromDemux(
    XULONG ul_demux
    , unsigned long *pul_parser_band
    )
{
    if( !pul_parser_band )
    {
        return XL_ERROR ;
    }

	BCMDemuxGetParserBandFromDemux(ul_demux, pul_parser_band);

	BDBG_MSG(("Return parser band = %lu", *pul_parser_band));

    return XL_OK ;
}

static XL_STATUS BrcmXtvLite_GetInputBandFromTuner(
    XULONG ul_tuner
    , unsigned long *pul_input_band
    )
{
    if( !pul_input_band )
    {
        return XL_ERROR ;
    }

	BCMDemuxInputBandFromTuner(ul_tuner, pul_input_band);
	BDBG_MSG(("Return input band = %lu", *pul_input_band));

    return XL_OK ;
}

/*
 * map from demux number to playback channel -
 * use lowest digit only as playback channel, allowing many demuxes attached to one playback
 */

static XL_STATUS BrcmXtvLite_GetPlaybackChannelFromDemux(
    XULONG ul_demux
    , unsigned long *pul_channel_playback
    )
{
	/* We use a fixed playback channel number */

	*pul_channel_playback = BXPT_PB_PARSER (VCR_PLAYBACK_CHANNEL_NUMBER);

	BDBG_MSG(("return playback channel = %d", *pul_channel_playback));

    return XL_OK ;
}

static BrcmXtvLite_State_st *BrcmXtvLite_State(
    unsigned long ul_line
    , unsigned long ul_match
    , BrcmXtvLite_State_Operation_et e_brcm_xtv_lite_state_operation
    , unsigned int ui_id
    , const char *sz_file_name
    , unsigned long ul_sizeof_custom
    )
{
    static BrcmXtvLite_State_st *s_pst_brcm_xtv_lite_states = 0 ;
    unsigned int ui_brcm_xtv_lite_state_operation ;
    unsigned int ui_match_address_offset ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state_insert_after ;
    unsigned int ui_unique_id ;

    ui_brcm_xtv_lite_state_operation
        = ( unsigned int )e_brcm_xtv_lite_state_operation ;

    if( BRCM_XTV_LITE_STATE_OPERATION_MATCH_X_CONNECTION
        & ui_brcm_xtv_lite_state_operation
      )
    {
        ui_match_address_offset
            = ( unsigned int )&( ( ( BrcmXtvLite_State_st * )0x0 )->xconnection ) ;
    }
    else
    {
        /* match criteria not supported at present */
        return 0 ;
    }

    pst_brcm_xtv_lite_state = s_pst_brcm_xtv_lite_states ;
    pst_brcm_xtv_lite_state_insert_after = 0 ;
    ui_unique_id = 0 ;

    BrcmAtomic_Enter( ) ;

    /* get the last xtv Lite state in the list */
    while( pst_brcm_xtv_lite_state )
    {
        if( *( ( unsigned long * )( ( unsigned int )pst_brcm_xtv_lite_state
                                    + ui_match_address_offset
                                  )
             )
            == ul_match
          )
        {
            break ;
        }

        if( ui_unique_id == pst_brcm_xtv_lite_state->ui_unique_id )
        {
            ui_unique_id += 1 ;
        }

        pst_brcm_xtv_lite_state_insert_after = pst_brcm_xtv_lite_state ;

        pst_brcm_xtv_lite_state
            = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_next ;
    }

    BrcmAtomic_Leave( ) ;

    if( BRCM_XTV_LITE_STATE_OPERATION_OPERATION_UNLOCK
        & ui_brcm_xtv_lite_state_operation
      )
    {
        BrcmXtvLite_State_Connection_st
            *pst_brcm_xtv_lite_state_connection ;

        pst_brcm_xtv_lite_state_connection = 0 ;

        if( pst_brcm_xtv_lite_state )
        {
            if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
                & ui_brcm_xtv_lite_state_operation
              )
            {
                if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live )
                {
                    pst_brcm_xtv_lite_state_connection
                        = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live ;
                }
            }
            else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
                     & ui_brcm_xtv_lite_state_operation
                     )
            {
                if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject )
                {
                    pst_brcm_xtv_lite_state_connection
                        = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject ;
                    }
            }
            else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                     & ui_brcm_xtv_lite_state_operation
                   )
            {
                if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record )
                {
                    pst_brcm_xtv_lite_state_connection
                        = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record ;
                }
            }
            else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                     & ui_brcm_xtv_lite_state_operation
                   )
            {
                if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play )
                {
                    pst_brcm_xtv_lite_state_connection
                        = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play ;
                }
            }
        }

        if( pst_brcm_xtv_lite_state_connection )
        {
            if( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                & pst_brcm_xtv_lite_state_connection->f_locked
              )
            {
                if( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_C
                    == ( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                         & pst_brcm_xtv_lite_state_connection->f_locked
                       )
                  )
                {
                    /* single lock */
                    pst_brcm_xtv_lite_state_connection->f_locked
                        &= BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C ;

                    pst_brcm_xtv_lite_state_connection->f_locked
                        += ( ul_line
                             & ~BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                           ) ;
                }

                pst_brcm_xtv_lite_state_connection->f_locked
                    -= BRCM_XTV_LITE_STATE_CONNECTION_LOCK_C ;
            }
        }
    }

    if( BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND
        & ui_brcm_xtv_lite_state_operation
      )
    {
        BrcmXtvLite_State_Connection_st
            *pst_brcm_xtv_lite_state_connection ;

        if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
            & ui_brcm_xtv_lite_state_operation
          )
        {
            if( !pst_brcm_xtv_lite_state )
            {
                return 0 ;
            }

            if( !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live )
            {
                return 0 ;
            }

            pst_brcm_xtv_lite_state_connection
                = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live ;
        }
        else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
                 & ui_brcm_xtv_lite_state_operation
                 )
        {
            if( !pst_brcm_xtv_lite_state )
            {
                return 0 ;
            }

            if( !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject )
            {
                return 0 ;
            }

            pst_brcm_xtv_lite_state_connection
                = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject ;
        }
        else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                 & ui_brcm_xtv_lite_state_operation
               )
        {
            if( !pst_brcm_xtv_lite_state )
            {
                return 0 ;
            }

            if( !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record )
            {
                return 0 ;
            }

            pst_brcm_xtv_lite_state_connection
                = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record ;
        }
        else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                 & ui_brcm_xtv_lite_state_operation
               )
        {
            if( !pst_brcm_xtv_lite_state )
            {
                return 0 ;
            }

            if( !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play )
            {
                return 0 ;
            }

            pst_brcm_xtv_lite_state_connection
                = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play ;
        }
        else
        {
            pst_brcm_xtv_lite_state_connection = 0 ;
        }

        if( pst_brcm_xtv_lite_state_connection )
        {
            if( ( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                  & pst_brcm_xtv_lite_state_connection->f_locked
                )
                && !( BRCM_XTV_LITE_STATE_OPERATION_OPERATION_READ_ONLY
                      & ui_brcm_xtv_lite_state_operation
                    )
              )
            {
                /* locked, sleep then try again */
                BrcmTask_Sleep( 500 ) ;

                return BrcmXtvLite_State(
                        ul_line
                        , ul_match
                        , e_brcm_xtv_lite_state_operation
                        , ui_id
                        , sz_file_name
                        , ul_sizeof_custom
                        ) ;
            }

            pst_brcm_xtv_lite_state_connection->f_locked
                += BRCM_XTV_LITE_STATE_CONNECTION_LOCK_C ;

            if( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_C
                == ( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                     & pst_brcm_xtv_lite_state_connection->f_locked
                   )
              )
            {
                pst_brcm_xtv_lite_state_connection->f_locked
                    &= BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C ;

                pst_brcm_xtv_lite_state_connection->f_locked
                    += ( ul_line
                         & ~BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                       ) ;
            }
        }

        /* may, of course, be 0 */
        return pst_brcm_xtv_lite_state ;
    }

    if( !pst_brcm_xtv_lite_state
        && ( BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE
             & ui_brcm_xtv_lite_state_operation
           )
      )
    {
        BrcmXtvLite_State_st *pst_brcm_xtv_lite_state_compare_id ;
        unsigned int ui_state_size ;
        unsigned int ui_state_size_w_file_names ;
        unsigned int ui_file_name_length ;
        void *pv_brcm_xtv_lite_state_memory ;

        pst_brcm_xtv_lite_state_compare_id = s_pst_brcm_xtv_lite_states ;

        while( pst_brcm_xtv_lite_state_compare_id )
        {
            if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
                & ui_brcm_xtv_lite_state_operation
              )
            {
                if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_live )
                {
                    if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_live->st_brcm_xtv_lite_state_data_path.ui_id
                        == ui_id
                      )
                    {
                        /* id is already in use, cannot use it again */
                        return 0 ;
                    }
                }
            }
            else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
                     & ui_brcm_xtv_lite_state_operation
                   )
            {
                if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_inject )
                {
                    if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_inject->st_brcm_xtv_lite_state_data_path.ui_id
                        == ui_id
                        )
                    {
                        /* id is already in use, cannot use it again */
                        return 0 ;
                    }
                }
            }
            else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                     & ui_brcm_xtv_lite_state_operation
                   )
            {
                if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_pvr_record )
                {
                    if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_pvr_record->st_brcm_xtv_lite_state_data_path.ui_id
                        == ui_id
                      )
                    {
                        /* id is already in use, cannot use it again */
                        return 0 ;
                    }
                }
            }
            else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                     & ui_brcm_xtv_lite_state_operation
                   )
            {
                if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_pvr_play )
                {
                    if( pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_connection_pvr_play->st_brcm_xtv_lite_state_data_path.ui_id
                        == ui_id
                      )
                    {
                        /* id is already in use, cannot use it again */
                        return 0 ;
                    }
                }
            }

            pst_brcm_xtv_lite_state_compare_id
                = pst_brcm_xtv_lite_state_compare_id->pst_brcm_xtv_lite_state_next ;
        }

        ui_state_size = sizeof( BrcmXtvLite_State_st ) ;

        ui_state_size += 0x3 ;
        ui_state_size &= ~0x3 ;

        ui_state_size_w_file_names = ui_state_size ;

        if( sz_file_name )
        {
            ui_file_name_length = strlen( sz_file_name ) + 1 ;
            ui_state_size_w_file_names += ( 2 * ui_file_name_length ) ;
        }
        else
        {
            ui_file_name_length = 0 ;
        }

        ui_state_size_w_file_names += 0x3 ;
        ui_state_size_w_file_names &= ~0x3 ;

        if( BrcmMemory_Status_eError
            <= BrcmMemory_Allocate(
                ui_state_size_w_file_names
                , 1
                , 0
                , &pv_brcm_xtv_lite_state_memory
                )
          )
        {
            return 0 ;
        }

        pst_brcm_xtv_lite_state
            = ( BrcmXtvLite_State_st * )pv_brcm_xtv_lite_state_memory ;

        /* create matches against xconnection, so save match to the xconnection member */
        pst_brcm_xtv_lite_state->xconnection = ul_match ;
        pst_brcm_xtv_lite_state->ui_unique_id = ui_unique_id ;

        if( sz_file_name )
        {
            /* no longer than size of filename */
            pst_brcm_xtv_lite_state->sz_path_to_files
                = ( char * )pst_brcm_xtv_lite_state + ui_state_size ;
            pst_brcm_xtv_lite_state->sz_file_name
                = ( char * )pst_brcm_xtv_lite_state->sz_path_to_files
                + ui_file_name_length ;
        }
        else
        {
            pst_brcm_xtv_lite_state->sz_path_to_files = 0 ;
            pst_brcm_xtv_lite_state->sz_file_name = 0 ;
        }

        BrcmAtomic_Enter( ) ;

        /* insert new state at end of list */
        if( pst_brcm_xtv_lite_state_insert_after )
        {
            pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_next
                = pst_brcm_xtv_lite_state_insert_after->pst_brcm_xtv_lite_state_next ;
            pst_brcm_xtv_lite_state_insert_after->pst_brcm_xtv_lite_state_next
                = pst_brcm_xtv_lite_state ;
        }
        else
        {
            pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_next
                = s_pst_brcm_xtv_lite_states ;
            s_pst_brcm_xtv_lite_states
                = pst_brcm_xtv_lite_state ;
        }

        BrcmAtomic_Leave( ) ;

        if( sz_file_name )
        {
            char *sz_file_name_path ;

            strcpy( pst_brcm_xtv_lite_state->sz_file_name, sz_file_name ) ;

            /**
             * if memory is at a premium these elements can be removed and
             * determined each time they are needed
             * based on the filename that should always be saved
             */
            if( 0 == ( sz_file_name_path = strrchr( sz_file_name, '/' ) ) )
            {
                sz_file_name_path = strrchr( sz_file_name, '\\' ) ;
            }

            if( 0 != sz_file_name_path )
            {
                /* do something with the path */
                if( sz_file_name_path != sz_file_name )
                {
                    /* path is more than just root */
                    strcpy(
                        pst_brcm_xtv_lite_state->sz_path_to_files
                        , sz_file_name
                        ) ;

                    *( pst_brcm_xtv_lite_state->sz_path_to_files
                        + ( sz_file_name_path - sz_file_name )
                     )
                        = '\0' ;
                }
            }
        }
    }

    if( BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE
        & ui_brcm_xtv_lite_state_operation
      )
    {
        unsigned int ui_state_size ;
        BrcmXtvLite_State_Connection_st
            *pst_brcm_xtv_lite_state_connection ;

        if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
            & ui_brcm_xtv_lite_state_operation
          )
        {
            if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live )
            {
                ui_brcm_xtv_lite_state_operation
                    &= ~BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE ;
                ui_brcm_xtv_lite_state_operation
                    |= BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND ;

                return BrcmXtvLite_State(
                        ul_line
                        , ul_match
                        , ui_brcm_xtv_lite_state_operation
                        , ui_id
                        , sz_file_name
                        , ul_sizeof_custom
                        ) ;
            }
        }
        else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
                 & ui_brcm_xtv_lite_state_operation
                    )
        {
            if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject )
            {
                ui_brcm_xtv_lite_state_operation
                    &= ~BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE ;
                ui_brcm_xtv_lite_state_operation
                    |= BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND ;

                return BrcmXtvLite_State(
                    ul_line
                    , ul_match
                    , ui_brcm_xtv_lite_state_operation
                    , ui_id
                    , sz_file_name
                    , ul_sizeof_custom
                    ) ;
            }
        }
        else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                 & ui_brcm_xtv_lite_state_operation
               )
        {
            if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record )
            {
                ui_brcm_xtv_lite_state_operation
                    &= ~BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE ;
                ui_brcm_xtv_lite_state_operation
                    |= BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND ;

                return BrcmXtvLite_State(
                        ul_line
                        , ul_match
                        , ui_brcm_xtv_lite_state_operation
                        , ui_id
                        , sz_file_name
                        , ul_sizeof_custom
                        ) ;
            }

            if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play )
            {
                /**
                 * this has previously been opened for playback before
                 * record
                 *
                 * cannot record after play started
                 */
                return 0 ;
            }
        }
        else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                 & ui_brcm_xtv_lite_state_operation
               )
        {
            if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play )
            {
                ui_brcm_xtv_lite_state_operation
                    &= ~BRCM_XTV_LITE_STATE_OPERATION_OPERATION_CREATE ;
                ui_brcm_xtv_lite_state_operation
                    |= BRCM_XTV_LITE_STATE_OPERATION_OPERATION_FIND ;

                return BrcmXtvLite_State(
                        ul_line
                        , ul_match
                        , ui_brcm_xtv_lite_state_operation
                        , ui_id
                        , sz_file_name
                        , ul_sizeof_custom
                        ) ;
            }
        }

        ui_state_size = sizeof( BrcmXtvLite_State_Connection_st ) ;
        ui_state_size += ul_sizeof_custom ;
        ui_state_size += 0x3 ;
        ui_state_size &= ~0x3 ;

        if( ui_state_size )
        {
            void *pv_brcm_xtv_lite_state_connection ;

            if( BrcmMemory_Status_eError
                <= BrcmMemory_Allocate(
                    ui_state_size
                    , 1
                    , 0
                    , &pv_brcm_xtv_lite_state_connection
                    )
              )
            {
                pst_brcm_xtv_lite_state_connection = 0 ;

                if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
                    & ui_brcm_xtv_lite_state_operation
                  )
                {
                    if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live )
                    {
                        return 0 ;
                    }
                }
                else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
                         & ui_brcm_xtv_lite_state_operation
                         )
                {
                    if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject )
                    {
                        return 0 ;
                    }
                }
                else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                         & ui_brcm_xtv_lite_state_operation
                       )
                {
                    if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play )
                    {
                        return 0 ;
                    }
                }
                else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                         & ui_brcm_xtv_lite_state_operation
                       )
                {
                    if( pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record )
                    {
                        return 0 ;
                    }
                }

                ui_brcm_xtv_lite_state_operation
                    = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY ;
            }
            else
            {
                BrcmEvent_State_ht h_brcm_event_state ;

                pst_brcm_xtv_lite_state_connection
                    = ( BrcmXtvLite_State_Connection_st * )pv_brcm_xtv_lite_state_connection ;

                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_id
                    = ui_id ;

                if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
                    & ui_brcm_xtv_lite_state_operation
                  )
                {
                    pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live
                        = pst_brcm_xtv_lite_state_connection ;

                    if( ul_sizeof_custom )
                    {
                        pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.pv_custom
                            = ( char * )pst_brcm_xtv_lite_state_connection
                            + sizeof( BrcmXtvLite_State_Connection_st ) ;
                    }
                }
                else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
                         & ui_brcm_xtv_lite_state_operation
                         )
                {
                    pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject
                        = pst_brcm_xtv_lite_state_connection ;

                    if( ul_sizeof_custom )
                    {
                        pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.pv_custom
                            = ( char * )pst_brcm_xtv_lite_state_connection
                            + sizeof( BrcmXtvLite_State_Connection_st ) ;
                    }
                }
                else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                         & ui_brcm_xtv_lite_state_operation
                       )
                {
                    pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record
                        = pst_brcm_xtv_lite_state_connection ;

                    if( ul_sizeof_custom )
                    {
                        pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.pv_custom
                            = ( char * )pst_brcm_xtv_lite_state_connection
                            + sizeof( BrcmXtvLite_State_Connection_st ) ;
                    }
                }
                else if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                         & ui_brcm_xtv_lite_state_operation
                       )
                {
                    pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play
                        = pst_brcm_xtv_lite_state_connection ;

                    if( ul_sizeof_custom )
                    {
                        pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom
                            = ( char * )pst_brcm_xtv_lite_state_connection
                            + sizeof( BrcmXtvLite_State_Connection_st ) ;
                    }
                }

                if( BrcmEvent_Status_eError
                    <= BrcmEvent_Create(
                        &h_brcm_event_state
                        , 0 /* allocate function */
                        , 0 /* deallocate function */
                        )
                  )
                {
                    ui_brcm_xtv_lite_state_operation
                        = BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY ;
                }
                else
                {
                    pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                        = h_brcm_event_state ;
                }

                pst_brcm_xtv_lite_state_connection->f_locked
                    = ( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_C
                        | ( ul_line
                            & ~BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                          )
                      ) ;
                pst_brcm_xtv_lite_state_connection->f_ca_path_opened = 0 ;
            }
        }
    }

    if( pst_brcm_xtv_lite_state
        && ( BRCM_XTV_LITE_STATE_OPERATION_OPERATION_DESTROY
             & ui_brcm_xtv_lite_state_operation
           )
      )
    {
        BrcmXtvLite_State_Connection_st
            *pst_brcm_xtv_lite_state_connection ;

        do
        {
            BrcmXtvLite_State_Connection_st
                **ppst_brcm_xtv_lite_state_connection ;

            /**
             * allow all to be destroyed at the same time
             * so even if operation includes more than one state, after
             * first run through, one of the states will be destroyed and
             * so will be 0 second time around
             */

            pst_brcm_xtv_lite_state_connection = 0 ;
            ppst_brcm_xtv_lite_state_connection = 0 ;

            if( !pst_brcm_xtv_lite_state_connection )
            {
                if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_LIVE
                    & ui_brcm_xtv_lite_state_operation
                  )
                {
                    ppst_brcm_xtv_lite_state_connection
                        = &pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live ;
                    pst_brcm_xtv_lite_state_connection
                        = *ppst_brcm_xtv_lite_state_connection ;
                }
            }

			if( !pst_brcm_xtv_lite_state_connection )
			{
				if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_INJECT
					& ui_brcm_xtv_lite_state_operation
				  )
				{
					ppst_brcm_xtv_lite_state_connection
						= &pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject ;
					pst_brcm_xtv_lite_state_connection
						= *ppst_brcm_xtv_lite_state_connection ;
				}
			}

            if( !pst_brcm_xtv_lite_state_connection )
            {
                if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_RECORD
                    & ui_brcm_xtv_lite_state_operation
                  )
                {
                    ppst_brcm_xtv_lite_state_connection
                        = &pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record ;
                    pst_brcm_xtv_lite_state_connection
                        = *ppst_brcm_xtv_lite_state_connection ;
                }
            }

            if( !pst_brcm_xtv_lite_state_connection )
            {
                if( BRCM_XTV_LITE_STATE_OPERATION_TYPE_PLAY
                    & ui_brcm_xtv_lite_state_operation
                  )
                {
                    ppst_brcm_xtv_lite_state_connection
                        = &pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play ;
                    pst_brcm_xtv_lite_state_connection
                        = *ppst_brcm_xtv_lite_state_connection ;
                }
            }

            if( !pst_brcm_xtv_lite_state_connection )
            {
                break ;
            }

            if( BRCM_XTV_LITE_STATE_CONNECTION_LOCK_MASK_C
                & pst_brcm_xtv_lite_state_connection->f_locked
              )
            {
                BrcmTask_Sleep( 500 ) ;

                return BrcmXtvLite_State(
                        ul_line
                        , ul_match
                        , e_brcm_xtv_lite_state_operation
                        , ui_id
                        , sz_file_name
                        , ul_sizeof_custom
                        ) ;
            }

            /* clear reference in main state */
            *ppst_brcm_xtv_lite_state_connection = 0 ;

            if( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list )
            {
                BrcmMemory_Deallocate(
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                    ) ;

                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                    = 0 ;
            }

            if( pst_brcm_xtv_lite_state_connection->h_brcm_event_state )
            {
                BrcmEvent_Destroy(
                    pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                    ) ;

                pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                    = 0 ;
            }

            BrcmMemory_Deallocate( pst_brcm_xtv_lite_state_connection ) ;

        } while( pst_brcm_xtv_lite_state_connection ) ;

        if( !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_live
			&& !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_inject
            && !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_record
            && !pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_connection_pvr_play
          )
        {
            if( pst_brcm_xtv_lite_state_insert_after )
            {
                pst_brcm_xtv_lite_state_insert_after->pst_brcm_xtv_lite_state_next
                    = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_next ;
            }
            else
            {
                s_pst_brcm_xtv_lite_states
                    = pst_brcm_xtv_lite_state->pst_brcm_xtv_lite_state_next ;
            }

            BrcmMemory_Deallocate( ( void * )pst_brcm_xtv_lite_state ) ;

            pst_brcm_xtv_lite_state = 0 ;
        }
    }

    return pst_brcm_xtv_lite_state ;
}

#define BrcmXtvLite_State_Live_FindL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eLiveFindMatchXConnection, 0, 0, 0 )
#define BrcmXtvLite_State_PvrRecord_FindL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrRecordFindMatchXConnection, 0, 0, 0 )
#define BrcmXtvLite_State_PvrPlay_FindL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrPlayFindMatchXConnection, 0, 0, 0 )
#define BrcmXtvLite_State_Inject_FindL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eInjectFindMatchXConnection, 0, 0, 0 )

#define BrcmXtvLite_State_Live_Find( XCON ) \
    BrcmXtvLite_State_Live_FindL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrRecord_Find( XCON ) \
    BrcmXtvLite_State_PvrRecord_FindL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrPlay_Find( XCON ) \
    BrcmXtvLite_State_PvrPlay_FindL( __LINE__, XCON )
#define BrcmXtvLite_State_Inject_Find( XCON ) \
    BrcmXtvLite_State_Inject_FindL( __LINE__, XCON )

#define BrcmXtvLite_State_Live_FindReadOnlyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eLiveFindMatchXConnectionReadOnly, 0, 0, 0 )
#define BrcmXtvLite_State_PvrRecord_FindReadOnlyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrRecordFindMatchXConnectionReadOnly, 0, 0, 0 )
#define BrcmXtvLite_State_PvrPlay_FindReadOnlyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrPlayFindMatchXConnectionReadOnly, 0, 0, 0 )
#define BrcmXtvLite_State_Inject_FindReadOnlyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eInjectFindMatchXConnectionReadOnly, 0, 0, 0 )

#define BrcmXtvLite_State_Live_FindReadOnly( XCON ) \
    BrcmXtvLite_State_Live_FindReadOnlyL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrRecord_FindReadOnly( XCON ) \
    BrcmXtvLite_State_PvrRecord_FindReadOnlyL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrPlay_FindReadOnly( XCON ) \
    BrcmXtvLite_State_PvrPlay_FindReadOnlyL( __LINE__, XCON )
#define BrcmXtvLite_State_Inject_FindReadOnly( XCON ) \
    BrcmXtvLite_State_Inject_FindReadOnlyL( __LINE__, XCON )

#define BrcmXtvLite_State_Live_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eLiveCreate, UI_ID, FILE_NAME, UL_SIZEOF )
#define BrcmXtvLite_State_PvrRecord_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrRecordCreate, UI_ID, FILE_NAME, UL_SIZEOF )
#define BrcmXtvLite_State_PvrPlay_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrPlayCreate, UI_ID, FILE_NAME, UL_SIZEOF )
#define BrcmXtvLite_State_Inject_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eInjectCreate, UI_ID, FILE_NAME, UL_SIZEOF )

#define BrcmXtvLite_State_Live_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State_Live_CreateL( __LINE__, XCON, UI_ID, FILE_NAME, UL_SIZEOF )
#define BrcmXtvLite_State_PvrRecord_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State_PvrRecord_CreateL( __LINE__, XCON, UI_ID, FILE_NAME, UL_SIZEOF )
#define BrcmXtvLite_State_PvrPlay_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State_PvrPlay_CreateL( __LINE__, XCON, UI_ID, FILE_NAME, UL_SIZEOF )
#define BrcmXtvLite_State_Inject_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) \
    BrcmXtvLite_State_Inject_CreateL( __LINE__, XCON, UI_ID, FILE_NAME, UL_SIZEOF )

#define BrcmXtvLite_State_Live_UnlockL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eLiveUnlock, 0, 0, 0 )
#define BrcmXtvLite_State_PvrRecord_UnlockL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrRecordUnlock, 0, 0, 0 )
#define BrcmXtvLite_State_PvrPlay_UnlockL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrPlayUnlock, 0, 0, 0 )
#define BrcmXtvLite_State_Inject_UnlockL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eInjectUnlock, 0, 0, 0 )

#define BrcmXtvLite_State_Live_Unlock( XCON ) \
    BrcmXtvLite_State_Live_UnlockL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrRecord_Unlock( XCON ) \
    BrcmXtvLite_State_PvrRecord_UnlockL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrPlay_Unlock( XCON ) \
    BrcmXtvLite_State_PvrPlay_UnlockL( __LINE__, XCON )
#define BrcmXtvLite_State_Inject_Unlock( XCON ) \
    BrcmXtvLite_State_Inject_UnlockL( __LINE__, XCON )

#define BrcmXtvLite_State_Live_DestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eLiveDestroy, 0, 0, 0 )
#define BrcmXtvLite_State_PvrRecord_DestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrRecordDestroy, 0, 0, 0 )
#define BrcmXtvLite_State_PvrPlay_DestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrPlayDestroy, 0, 0, 0 )
#define BrcmXtvLite_State_Inject_DestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eInjectDestroy, 0, 0, 0 )

#define BrcmXtvLite_State_Live_Destroy( XCON ) \
    BrcmXtvLite_State_Live_DestroyL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrRecord_Destroy( XCON ) \
    BrcmXtvLite_State_PvrRecord_DestroyL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrPlay_Destroy( XCON ) \
    BrcmXtvLite_State_PvrPlay_DestroyL( __LINE__, XCON )
#define BrcmXtvLite_State_Inject_Destroy( XCON ) \
    BrcmXtvLite_State_Inject_DestroyL( __LINE__, XCON )

#define BrcmXtvLite_State_Live_UnlockAndDestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eLiveUnlockAndDestroy, 0, 0, 0 )
#define BrcmXtvLite_State_PvrRecord_UnlockAndDestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrRecordUnlockAndDestroy, 0, 0, 0 )
#define BrcmXtvLite_State_PvrPlay_UnlockAndDestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_ePvrPlayUnlockAndDestroy, 0, 0, 0 )
#define BrcmXtvLite_State_Inject_UnlockAndDestroyL( LINE, XCON ) \
    BrcmXtvLite_State( LINE, XCON, BrcmXtvLite_State_Operation_eInjectUnlockAndDestroy, 0, 0, 0 )

#define BrcmXtvLite_State_Live_UnlockAndDestroy( XCON ) \
    BrcmXtvLite_State_Live_UnlockAndDestroyL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrRecord_UnlockAndDestroy( XCON ) \
    BrcmXtvLite_State_PvrRecord_UnlockAndDestroyL( __LINE__, XCON )
#define BrcmXtvLite_State_PvrPlay_UnlockAndDestroy( XCON ) \
    BrcmXtvLite_State_PvrPlay_UnlockAndDestroyL( __LINE__, XCON )
#define BrcmXtvLite_State_Inject_UnlockAndDestroy( XCON ) \
    BrcmXtvLite_State_Inject_UnlockAndDestroyL( __LINE__, XCON )

#define BrcmXtvLite_State_X_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
          :  ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
             : ( BrcmXtvLite_State_PvrPlay_CreateL( LINE, XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
              ) \
         ) \
     )

#define BrcmXtvLite_State_X_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
          :  ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
             : ( BrcmXtvLite_State_PvrPlay_Create( XCON, UI_ID, FILE_NAME, UL_SIZEOF ) ) \
              ) \
         ) \
     )

#define BrcmXtvLite_State_X_FindL( LINE, XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_FindL( LINE, XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_FindL( LINE, XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_FindL( LINE, XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_FindL( LINE, XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_Find( XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_Find( XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_Find( XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_Find( XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_Find( XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_FindReadOnlyL( LINE, XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_FindReadOnlyL( LINE, XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_FindReadOnlyL( LINE, XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
                ( BrcmXtvLite_State_Inject_FindReadOnlyL( LINE, XCON ) ) \
                : ( BrcmXtvLite_State_PvrPlay_FindReadOnlyL( LINE, XCON ) ) \
            ) \
        ) \
    )

#define BrcmXtvLite_State_X_FindReadOnly( XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_FindReadOnly( XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_FindReadOnly( XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
                ( BrcmXtvLite_State_Inject_FindReadOnly( XCON ) ) \
                : ( BrcmXtvLite_State_PvrPlay_FindReadOnly( XCON ) ) \
            ) \
        ) \
    )

#define BrcmXtvLite_State_Connection_X_Get( STATE, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( ( BrcmXtvLite_State_Connection_st * )( STATE->pst_brcm_xtv_lite_state_connection_live ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( ( BrcmXtvLite_State_Connection_st * )( STATE->pst_brcm_xtv_lite_state_connection_pvr_record ) ) \
          :  ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( ( BrcmXtvLite_State_Connection_st * )( STATE->pst_brcm_xtv_lite_state_connection_inject ) ) \
             :  ( ( BrcmXtvLite_State_Connection_st * )( STATE->pst_brcm_xtv_lite_state_connection_pvr_play ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_Connection_X_GetL( LINE, STATE, X_TYPE ) \
    BrcmXtvLite_State_Connection_X_Get( STATE, X_TYPE )

#define BrcmXtvLite_State_X_UnlockL( LINE, XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_UnlockL( LINE, XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_UnlockL( LINE, XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_UnlockL( LINE, XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_UnlockL( LINE, XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_Unlock( XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_Unlock( XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_Unlock( XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_Unlock( XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_Unlock( XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_DestroyL( LINE, XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_DestroyL( LINE, XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_DestroyL( LINE, XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_DestroyL( LINE, XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_DestroyL( LINE, XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_Destroy( XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_Destroy( XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_Destroy( XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_Destroy( XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_Destroy( XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_UnlockAndDestroyL( LINE, XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_UnlockAndDestroyL( LINE, XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_UnlockAndDestroyL( LINE, XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_UnlockAndDestroyL( LINE, XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_UnlockAndDestroyL( LINE, XCON ) ) \
             ) \
        ) \
    )

#define BrcmXtvLite_State_X_UnlockAndDestroy( XCON, X_TYPE ) \
    ( ( BrcmXtvLite_State_Type_eLive == X_TYPE ) ? \
      ( BrcmXtvLite_State_Live_UnlockAndDestroy( XCON ) ) \
      : ( ( BrcmXtvLite_State_Type_ePvrRecord == X_TYPE ) ? \
          ( BrcmXtvLite_State_PvrRecord_UnlockAndDestroy( XCON ) ) \
          : ( ( BrcmXtvLite_State_Type_eInject == X_TYPE ) ? \
             ( BrcmXtvLite_State_Inject_UnlockAndDestroy( XCON ) ) \
             : ( BrcmXtvLite_State_PvrPlay_UnlockAndDestroy( XCON ) ) \
             ) \
        ) \
    )

/**
 * XONNECTION-based XTV Lite Callbacks
 */

#define XCONNECTION_INIT_VAL 0x80000000

#define XCONNECTION_SHIFT_BAND_INPUT 0
#define XCONNECTION_BITS_BAND_INPUT 4
#define XCONNECTION_BAND_INPUT_PLAYBACK 0xf

#define XCONNECTION_SHIFT_DECODER 4
#define XCONNECTION_BITS_DECODER 4
#define XCONNECTION_DECODER_NONE 0xf

#define XCONNECTION_SHIFT_BAND_PARSER 8
#define XCONNECTION_BITS_BAND_PARSER 4

#define XCONNECTION_SHIFT_VIDEO_ENCODING 12
#define XCONNECTION_BITS_VIDEO_ENCODING 4
#define XCONNECTION_VIDEO_ENCODING_NONE 0x0

#define XCONNECTION_SHIFT_VIDEO_RESOLUTION 16
#define XCONNECTION_BITS_VIDEO_RESOLUTION 4

#define XCONNECTION_SHIFT_AUDIO_ENCODING 20
#define XCONNECTION_BITS_AUDIO_ENCODING 4
#define XCONNECTION_AUDIO_ENCODING_NONE 0x0

#define XCONNECTION_SHIFT_CLASS 24
#define XCONNECTION_BITS_CLASS 7
#define XCONNECTION_CLASS_INTERNAL 0x7f

#define XCONNECTION_SHIFT_CUSTOM_FLAG 31
#define XCONNECTION_BITS_CUSTOM_FLAG 1
#define XCONNECTION_CUSTOM_FLAG 1

#define XCONNECTION_X_GET( XCONNECTION, X ) \
    ( ( XCONNECTION >> ( XCONNECTION_SHIFT_ ## X ) ) \
      & ( ( 1 << ( XCONNECTION_BITS_ ## X ) ) - 1 ) \
    )

#define XCONNECTION_BAND_INPUT_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, BAND_INPUT )

#define XCONNECTION_DECODER_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, DECODER )

#define XCONNECTION_BAND_PARSER_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, BAND_PARSER )

#define XCONNECTION_VIDEO_ENCODING_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, VIDEO_ENCODING )

#define XCONNECTION_VIDEO_RESOLUTION_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, VIDEO_RESOLUTION )

#define XCONNECTION_AUDIO_ENCODING_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, AUDIO_ENCODING )

#define XCONNECTION_CLASS_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, CLASS )

#define XCONNECTION_CUSTOM_FLAG_GET( XCONNECTION ) \
    XCONNECTION_X_GET( XCONNECTION, CUSTOM_FLAG )

#define XCONNECTION_X_SET( VALUE, X ) \
    ( ( VALUE & ( ( 1 << ( XCONNECTION_BITS_ ## X ) ) - 1 ) ) \
      << ( XCONNECTION_SHIFT_ ## X ) \
    )

#define XCONNECTION_BAND_INPUT_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, BAND_INPUT )

#define XCONNECTION_DECODER_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, DECODER )

#define XCONNECTION_BAND_PARSER_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, BAND_PARSER )

#define XCONNECTION_VIDEO_ENCODING_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, VIDEO_ENCODING )

#define XCONNECTION_VIDEO_RESOLUTION_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, VIDEO_RESOLUTION )

#define XCONNECTION_AUDIO_ENCODING_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, AUDIO_ENCODING )

#define XCONNECTION_CLASS_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, CLASS )

#define XCONNECTION_CUSTOM_FLAG_SET( VALUE ) \
    XCONNECTION_X_SET( VALUE, CUSTOM_FLAG )

typedef enum XL_RaspTestOp_e
{
    XL_RaspTestOp_eSet
    , XL_RaspTestOp_eGet

} XL_RaspTestOp_et ;

static XBOOL XL_RaspTest(
    XL_RaspTestOp_et e_xl_rasp_test_op
    , XBOOL xbool_rasp_test
    )
{
    static XBOOL s_xbool_rasp_test = XFALSE ;

    if( XL_RaspTestOp_eGet == e_xl_rasp_test_op )
    {
        return s_xbool_rasp_test ;
    }
    else if( XL_RaspTestOp_eSet == e_xl_rasp_test_op )
    {
        s_xbool_rasp_test = xbool_rasp_test ;

        return s_xbool_rasp_test ;
    }
    else
    {
        return XFALSE ;
    }
}

void XL_RaspTestSet( XBOOL xbool_rasp_test )
{
    XL_RaspTest( XL_RaspTestOp_eSet, xbool_rasp_test ) ;
}

static XBOOL XL_RaspTestGet( void )
{
    return XL_RaspTest( XL_RaspTestOp_eGet, 0 ) ;
}

typedef enum XL_AudioTypeOverrideOp_e
{
    XL_AudioTypeOverrideOp_eSet
    , XL_AudioTypeOverrideOp_eGet

} XL_AudioTypeOverrideOp_et ;

static XBOOL XL_AudioTypeOverride(
    XL_AudioTypeOverrideOp_et e_xl_audio_type_override_op
    , BrcmAudio_Format_et *pe_brcm_audio_format
    , BRAP_DSPCHN_AudioType *pbrap_dspchn_audio_type
    )
{
    static XBOOL s_xbool_override_set = XFALSE ;
    static BrcmAudio_Format_et s_e_brcm_audio_format
        = BrcmAudio_Format_eMPEG2 ;
    static BRAP_DSPCHN_AudioType s_brap_dspchn_audio_type
        = BRAP_DSPCHN_AudioType_eMpeg ;

    if( XL_AudioTypeOverrideOp_eGet == e_xl_audio_type_override_op )
    {
        if( s_xbool_override_set )
        {
            if( pe_brcm_audio_format )
            {
                *pe_brcm_audio_format = s_e_brcm_audio_format ;
            }
            if( pbrap_dspchn_audio_type )
            {
                *pbrap_dspchn_audio_type = s_brap_dspchn_audio_type ;
            }
            return XTRUE ;
        }
        else
        {
            return XFALSE ;
        }
    }
    else if( XL_AudioTypeOverrideOp_eSet == e_xl_audio_type_override_op )
    {
        if( pe_brcm_audio_format && pbrap_dspchn_audio_type )
        {
            s_e_brcm_audio_format = *pe_brcm_audio_format ;
            s_brap_dspchn_audio_type = *pbrap_dspchn_audio_type ;
            s_xbool_override_set = XTRUE ;
        }

        return XTRUE ;
    }
    else
    {
        return XFALSE ;
    }
}

void XL_AudioTypeOverrideSet(
    BrcmAudio_Format_et e_brcm_audio_format
    , BRAP_DSPCHN_AudioType e_brap_audio_type
    )
{
    XL_AudioTypeOverride(
        XL_AudioTypeOverrideOp_eSet
        , &e_brcm_audio_format
        , &e_brap_audio_type
        ) ;
}



static XBOOL XL_AudioFormatGet(
    XCONNECTION xconnection
    , BrcmAudio_Format_et *pe_brcm_audio_format
    , BRAP_DSPCHN_AudioType *pbrap_dspchn_audio_type
    )
{
    XBOOL xbool ;

    xbool = balvcr_GetAudioFormat(xconnection, pe_brcm_audio_format, pbrap_dspchn_audio_type)   ;

    return xbool ;
}


static XBOOL XL_VideoFormatGet(
    XCONNECTION xconnection
    , BrcmVideo_Format_et *pe_brcm_video_format
    , BrcmVideo_Resolution_et *pe_brcm_video_resolution
    , BrcmVideo_FrameRate_et *pe_brcm_video_frame_rate
    , BrcmVideo_FrameType_et *pe_brcm_video_frame_type
    )
{
    XBOOL xbool ;

	xbool = balvcr_GetVideoFormat(xconnection, pe_brcm_video_format,
		pe_brcm_video_resolution, pe_brcm_video_frame_rate,
		pe_brcm_video_frame_type);

    return xbool ;
}

typedef enum XL_AudioTsmOp_e
{
    XL_AudioTsmOp_eSet
    , XL_AudioTsmOp_eGet

} XL_AudioTsmOp_et ;

static XBOOL XL_AudioTsm(
    XL_AudioTsmOp_et e_xl_audio_tsm_op
    , XBOOL xbool_audio_tsm
    )
{
    static XBOOL s_xbool_audio_tsm = XTRUE ;

    if( XL_AudioTsmOp_eGet == e_xl_audio_tsm_op )
    {
        return s_xbool_audio_tsm ;
    }
    else if( XL_AudioTsmOp_eSet == e_xl_audio_tsm_op )
    {
        s_xbool_audio_tsm = xbool_audio_tsm ;

        return s_xbool_audio_tsm ;
    }
    else
    {
        return XFALSE ;
    }
}

void XL_AudioTsmSet( XBOOL xbool_audio_tsm )
{
    XL_AudioTsm( XL_AudioTsmOp_eSet, xbool_audio_tsm ) ;
}

static XBOOL XL_AudioTsmGet( void )
{
    return XL_AudioTsm( XL_AudioTsmOp_eGet, 0 ) ;
}

typedef enum XL_VideoTsmOp_e
{
    XL_VideoTsmOp_eSet
    , XL_VideoTsmOp_eGet

} XL_VideoTsmOp_et ;

static XBOOL XL_VideoTsm(
    XL_VideoTsmOp_et e_xl_video_tsm_op
    , XBOOL xbool_video_tsm
    )
{
    static XBOOL s_xbool_video_tsm = XTRUE ;

    if( XL_VideoTsmOp_eGet == e_xl_video_tsm_op )
    {
        return s_xbool_video_tsm ;
    }
    else if( XL_VideoTsmOp_eSet == e_xl_video_tsm_op )
    {
        s_xbool_video_tsm = xbool_video_tsm ;

        return s_xbool_video_tsm ;
    }
    else
    {
        return XFALSE ;
    }
}

void XL_VideoTsmSet( XBOOL xbool_video_tsm )
{
    XL_VideoTsm( XL_VideoTsmOp_eSet, xbool_video_tsm ) ;
}

static XBOOL XL_VideoTsmGet( void )
{
    return XL_VideoTsm( XL_VideoTsmOp_eGet, 0 ) ;
}

typedef enum XL_SyncMasterOp_e
{
    XL_SyncMasterOp_eSet
    , XL_SyncMasterOp_eGet

} XL_SyncMasterOp_et ;

static XL_SyncMaster_et XL_SyncMaster(
    XL_SyncMasterOp_et e_xl_sync_master_op
    , XL_SyncMaster_et e_xl_sync_master
    )
{
    static XL_SyncMaster_et s_e_xl_sync_master = XL_SyncMaster_Neither ;

    if( XL_SyncMasterOp_eGet == e_xl_sync_master_op )
    {
        return s_e_xl_sync_master ;
    }
    else if( XL_SyncMasterOp_eSet == e_xl_sync_master_op )
    {
        s_e_xl_sync_master = e_xl_sync_master ;

        return s_e_xl_sync_master ;
    }
    else
    {
        return XL_SyncMaster_Neither ;
    }
}

void XL_SyncMasterSet( XL_SyncMaster_et e_xl_sync_master )
{
    XL_SyncMaster( XL_SyncMasterOp_eSet, e_xl_sync_master ) ;
}

static XL_SyncMaster_et XL_SyncMasterGet( void )
{
    return XL_SyncMaster( XL_SyncMasterOp_eGet, 0 ) ;
}

typedef enum XL_CallbackFuncOp_e
{
    XL_CallbackFuncOp_eSet
    , XL_CallbackFuncOp_eGet
    , XL_CallbackFuncOp_eExecute

} XL_CallbackFuncOp_et ;

typedef enum XL_CallbackFuncType_e
{
    XL_CallbackFuncType_eDisplayCreate
    , XL_CallbackFuncType_eDisplayDestroy
    , XL_CallbackFuncType_eDisplayEndDetectorEvent
    , XL_CallbackFuncType_eAudioCreate
    , XL_CallbackFuncType_eAudioDestroy
    , XL_CallbackFuncType_eTune

} XL_CallbackFuncType_et ;

static XL_STATUS XL_CallbackFunc(
    XL_CallbackFuncOp_et e_xl_callback_func_op
    , XL_CallbackFuncType_et e_xl_callback_func_type
    , XL_ConfigFunc_ft *ppfn_xl_config_func
    , XCONNECTION xconnection
    )
{
    static XL_ConfigFunc_ft s_pfn_xl_config_func_display_create = 0 ;
    static XL_ConfigFunc_ft s_pfn_xl_config_func_display_destroy = 0 ;
    static XL_ConfigFunc_ft s_pfn_xl_config_func_display_end_detector_event = 0 ;
    static XL_ConfigFunc_ft s_pfn_xl_config_func_audio_create = 0 ;
    static XL_ConfigFunc_ft s_pfn_xl_config_func_audio_destroy = 0 ;
    static XL_ConfigFunc_ft s_pfn_xl_config_func_tune = 0 ;

    if( XL_CallbackFuncOp_eGet == e_xl_callback_func_op )
    {
        if( !ppfn_xl_config_func )
        {
            return XL_ERROR ;
        }

        if( XL_CallbackFuncType_eDisplayCreate == e_xl_callback_func_type )
        {
            *ppfn_xl_config_func = s_pfn_xl_config_func_display_create ;
        }
        else if( XL_CallbackFuncType_eDisplayDestroy
                 == e_xl_callback_func_type
               )
        {
            *ppfn_xl_config_func = s_pfn_xl_config_func_display_destroy ;
        }
        else if( XL_CallbackFuncType_eDisplayEndDetectorEvent
                 == e_xl_callback_func_type
               )
        {
            *ppfn_xl_config_func
                = s_pfn_xl_config_func_display_end_detector_event ;
        }
        else if( XL_CallbackFuncType_eAudioCreate
                 == e_xl_callback_func_type
               )
        {
            *ppfn_xl_config_func = s_pfn_xl_config_func_audio_create ;
        }
        else if( XL_CallbackFuncType_eAudioDestroy
                 == e_xl_callback_func_type
               )
        {
            *ppfn_xl_config_func = s_pfn_xl_config_func_audio_destroy ;
        }
        else if( XL_CallbackFuncType_eTune == e_xl_callback_func_type )
        {
            *ppfn_xl_config_func = s_pfn_xl_config_func_tune ;
        }
        else
        {
            return XL_ERROR ;
        }

        return XL_OK ;
    }
    else if( XL_CallbackFuncOp_eSet == e_xl_callback_func_op )
    {
        if( !ppfn_xl_config_func )
        {
            return XL_ERROR ;
        }

        if( XL_CallbackFuncType_eDisplayCreate
            == e_xl_callback_func_type
          )
        {
            s_pfn_xl_config_func_display_create = *ppfn_xl_config_func ;
        }
        else if( XL_CallbackFuncType_eDisplayDestroy
                 == e_xl_callback_func_type
               )
        {
            s_pfn_xl_config_func_display_destroy = *ppfn_xl_config_func ;
        }
        else if( XL_CallbackFuncType_eDisplayEndDetectorEvent
                 == e_xl_callback_func_type
               )
        {
            s_pfn_xl_config_func_display_end_detector_event
                = *ppfn_xl_config_func ;
        }
        else if( XL_CallbackFuncType_eAudioCreate
                 == e_xl_callback_func_type
               )
        {
            s_pfn_xl_config_func_audio_create = *ppfn_xl_config_func ;
        }
        else if( XL_CallbackFuncType_eAudioDestroy
                 == e_xl_callback_func_type
               )
        {
            s_pfn_xl_config_func_audio_destroy = *ppfn_xl_config_func ;
        }
        else if( XL_CallbackFuncType_eTune
                 == e_xl_callback_func_type
               )
        {
            s_pfn_xl_config_func_tune = *ppfn_xl_config_func ;
        }
        else
        {
            return XL_ERROR ;
        }

        return XL_OK ;
    }
    else if( XL_CallbackFuncOp_eExecute == e_xl_callback_func_op )
    {
        XL_STREAM_CONFIG xl_stream_config ;
        XL_XCON_DEVICE_CONFIG xl_xcon_device_config ;
        XL_STREAM_CONFIG *pxl_stream_config ;

        pxl_stream_config = &xl_stream_config ;

        if( XCONNECTION_CLASS_INTERNAL
            == XCONNECTION_CLASS_GET( xconnection )
          )
        {
            if( XCONNECTION_DECODER_NONE
                == XCONNECTION_DECODER_GET( xconnection )
              )
            {
                xl_xcon_device_config.consDevice = 0 ;
                xl_xcon_device_config.consType = XL_DEVICE_FILE ;
            }
            else
            {
                xl_xcon_device_config.consDevice
                    = XCONNECTION_DECODER_GET( xconnection ) ;
                xl_xcon_device_config.consType = XL_DEVICE_DECODER ;
            }

            xl_xcon_device_config.demux
                = XCONNECTION_BAND_PARSER_GET( xconnection ) ;

            if( XCONNECTION_BAND_INPUT_PLAYBACK
                == XCONNECTION_BAND_INPUT_GET( xconnection )
              )
            {
                xl_xcon_device_config.prodDevice = 0 ;
                xl_xcon_device_config.prodType = XL_DEVICE_FILE ;
            }
            else
            {
                xl_xcon_device_config.prodDevice
                    = XCONNECTION_BAND_INPUT_GET( xconnection ) ;
                xl_xcon_device_config.prodType = XL_DEVICE_TUNER ;
            }

            /* don't have any tuning parameters available */
            pxl_stream_config = 0 ;
        }
        else
        {
            if( XL_OK
                != balvcr_GetXConConfig(
                    xconnection
                    , &xl_xcon_device_config
                    )
              )
            {
                return XL_ERROR ;
            }

            if( XL_OK
                != balvcr_GetXConStreamConfig(
                     xconnection
                     , &xl_stream_config
                     )
              )
            {
                return XL_ERROR ;
            }
        }

        if( XL_CallbackFuncType_eDisplayCreate
            == e_xl_callback_func_type
          )
        {
            if( !s_pfn_xl_config_func_display_create )
            {
                return XL_ERROR ;
            }

            ( *s_pfn_xl_config_func_display_create )(
                xconnection
                , &xl_xcon_device_config
                , pxl_stream_config
                , 0
                ) ;
        }
        else if( XL_CallbackFuncType_eDisplayDestroy
                 == e_xl_callback_func_type
               )
        {
            if( !s_pfn_xl_config_func_display_destroy )
            {
                return XL_ERROR ;
            }

            ( *s_pfn_xl_config_func_display_destroy )(
                xconnection
                , &xl_xcon_device_config
                , pxl_stream_config
                , 0
                ) ;
        }
        else if( XL_CallbackFuncType_eDisplayEndDetectorEvent
                 == e_xl_callback_func_type
               )
        {
            if( !s_pfn_xl_config_func_display_end_detector_event )
            {
                return XL_ERROR ;
            }

            ( *s_pfn_xl_config_func_display_end_detector_event )(
                xconnection
                , &xl_xcon_device_config
                , pxl_stream_config
                , ( void * )( ( XL_DisplayEndDetectorEvent_et )ppfn_xl_config_func )
                ) ;
        }
        else if( XL_CallbackFuncType_eAudioCreate
                 == e_xl_callback_func_type
               )
        {
            BRAP_DSPCHN_AudioType brap_dspchn_audio_type ;

            if( !s_pfn_xl_config_func_audio_create )
            {
                return XL_ERROR ;
            }

            if( XL_AudioFormatGet(
                    xconnection
                    , 0
                    , &brap_dspchn_audio_type
                    )
              )
            {
                ( *s_pfn_xl_config_func_audio_create )(
                    xconnection
                    , &xl_xcon_device_config
                    , pxl_stream_config
                    , ( void * )brap_dspchn_audio_type
                    ) ;
            }
        }
        else if( XL_CallbackFuncType_eAudioDestroy
                 == e_xl_callback_func_type
               )
        {
            if( !s_pfn_xl_config_func_audio_destroy )
            {
                return XL_ERROR ;
            }

            ( *s_pfn_xl_config_func_audio_destroy )(
                xconnection
                , &xl_xcon_device_config
                , pxl_stream_config
                , 0
                ) ;
        }
        else if( XL_CallbackFuncType_eTune
                 == e_xl_callback_func_type
               )
        {
            if( !s_pfn_xl_config_func_tune )
            {
                return XL_ERROR ;
            }

            ( *s_pfn_xl_config_func_tune )(
                xconnection
                , &xl_xcon_device_config
                , pxl_stream_config
                , 0
                ) ;
        }
        else
        {
            return XL_ERROR ;
        }

        return XL_OK ;
    }

    return XL_ERROR ;
}

void XL_DisplayCreateGet( XL_ConfigFunc_ft *ppfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eGet
        , XL_CallbackFuncType_eDisplayCreate
        , ppfn_xl_config_func_display
        , 0
        ) ;
}

void XL_DisplayCreateSet( XL_ConfigFunc_ft pfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eDisplayCreate
        , &pfn_xl_config_func_display
        , 0
        ) ;
}

void XL_DisplayCreateExecute( XCONNECTION xconnection )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eExecute
        , XL_CallbackFuncType_eDisplayCreate
        , 0
        , xconnection
        ) ;
}

void XL_DisplayDestroyGet( XL_ConfigFunc_ft *ppfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eGet
        , XL_CallbackFuncType_eDisplayDestroy
        , ppfn_xl_config_func_display
        , 0
        ) ;
}

void XL_DisplayDestroySet( XL_ConfigFunc_ft pfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eDisplayDestroy
        , &pfn_xl_config_func_display
        , 0
        ) ;
}

void XL_DisplayDestroyExecute( XCONNECTION xconnection )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eExecute
        , XL_CallbackFuncType_eDisplayDestroy
        , 0
        , xconnection
        ) ;
}

void XL_DisplayEndDetectorEventGet(
    XL_ConfigFunc_ft *ppfn_xl_config_func_display_end_detector_event
    )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eGet
        , XL_CallbackFuncType_eDisplayEndDetectorEvent
        , ppfn_xl_config_func_display_end_detector_event
        , 0
        ) ;
}

void XL_DisplayEndDetectorEventSet(
    XL_ConfigFunc_ft pfn_xl_config_func_display_end_detector_event
    )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eDisplayEndDetectorEvent
        , &pfn_xl_config_func_display_end_detector_event
        , 0
        ) ;
}

void XL_DisplayEndDetectorEventExecute(
    XCONNECTION xconnection
    , XL_DisplayEndDetectorEvent_et e_xl_display_end_detector_event
    )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eExecute
        , XL_CallbackFuncType_eDisplayEndDetectorEvent
        , ( XL_ConfigFunc_ft * )e_xl_display_end_detector_event
        , xconnection
        ) ;
}

void XL_AudioCreateGet( XL_ConfigFunc_ft *ppfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eGet
        , XL_CallbackFuncType_eAudioCreate
        , ppfn_xl_config_func_display
        , 0
        ) ;
}

void XL_AudioCreateSet( XL_ConfigFunc_ft pfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eAudioCreate
        , &pfn_xl_config_func_display
        , 0
        ) ;
}

void XL_AudioCreateExecute( XCONNECTION xconnection )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eExecute
        , XL_CallbackFuncType_eAudioCreate
        , 0
        , xconnection
        ) ;
}

void XL_AudioDestroyGet( XL_ConfigFunc_ft *ppfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eGet
        , XL_CallbackFuncType_eAudioDestroy
        , ppfn_xl_config_func_display
        , 0
        ) ;
}

void XL_AudioDestroySet( XL_ConfigFunc_ft pfn_xl_config_func_display )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eAudioDestroy
        , &pfn_xl_config_func_display
        , 0
        ) ;
}

void XL_AudioDestroyExecute( XCONNECTION xconnection )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eExecute
        , XL_CallbackFuncType_eAudioDestroy
        , 0
        , xconnection
        ) ;
}

void XL_TuneGet( XL_ConfigFunc_ft *ppfn_xl_config_func_tune )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eTune
        , ppfn_xl_config_func_tune
        , 0
        ) ;
}

void XL_TuneSet( XL_ConfigFunc_ft pfn_xl_config_func_tune )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eSet
        , XL_CallbackFuncType_eTune
        , &pfn_xl_config_func_tune
        , 0
        ) ;
}

void XL_TuneExecute( XCONNECTION xconnection )
{
    XL_CallbackFunc(
        XL_CallbackFuncOp_eExecute
        , XL_CallbackFuncType_eTune
        , 0
        , xconnection
        ) ;
}

static XL_STATUS XL_CaCallbackFunc(
    XL_CallbackFuncOp_et e_xl_callback_func_op
    , XCONNECTION xconnection
    , XL_PathType_et e_xl_path_type
    , unsigned int f_open
    , unsigned long ul_input_band
    , unsigned long ul_parser_band
    , XL_CaOpenCloseFunc_ft *ppfn_xl_ca_open_close_func
    )
{
    static XL_CaOpenCloseFunc_ft s_pfn_xl_ca_open_close_func = 0 ;

    switch( e_xl_callback_func_op )
    {
        case XL_CallbackFuncOp_eSet :
            s_pfn_xl_ca_open_close_func = *ppfn_xl_ca_open_close_func ;
            break ;

        case XL_CallbackFuncOp_eGet :
            *ppfn_xl_ca_open_close_func = s_pfn_xl_ca_open_close_func ;
            break ;

        case XL_CallbackFuncOp_eExecute :
            if( s_pfn_xl_ca_open_close_func )
            {
                BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
                BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
                BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
                XL_STATUS xl_status ;

                e_brcm_xtv_lite_state_type
                    = BrcmXtvLite_State_Type_eLive ;

                switch( e_xl_path_type )
                {
                    case XL_PathType_Live :
                        e_brcm_xtv_lite_state_type
                            = BrcmXtvLite_State_Type_eLive ;
                        break ;
                    case XL_PathType_Record :
                        e_brcm_xtv_lite_state_type
                            = BrcmXtvLite_State_Type_ePvrRecord ;
                        break ;
                    case XL_PathType_Play :
                        e_brcm_xtv_lite_state_type
                            = BrcmXtvLite_State_Type_ePvrPlay ;
                        break ;
                    default:
                        return XL_ERROR ;
                }

                /* It's already locked, so we don't need to lock again */
                if( 0
                    == ( pst_brcm_xtv_lite_state
                         = BrcmXtvLite_State_X_FindReadOnly(
                             xconnection
                             , e_brcm_xtv_lite_state_type
                             )
                        )
                  )
                {
                    return XL_ERROR ;
                }

                pst_brcm_xtv_lite_state_connection
                    = BrcmXtvLite_State_Connection_X_Get(
                        pst_brcm_xtv_lite_state
                        , e_brcm_xtv_lite_state_type
                        ) ;

                if( ( f_open && pst_brcm_xtv_lite_state_connection->f_ca_path_opened )
                    || ( !f_open && !pst_brcm_xtv_lite_state_connection->f_ca_path_opened )
                  )
                {
                    BrcmXtvLite_State_X_Unlock(
                        xconnection
                        , e_brcm_xtv_lite_state_type
                        ) ;

                    return XL_OK ;
                }

                xl_status
                    = ( *s_pfn_xl_ca_open_close_func )(
                        xconnection
                        , f_open
                        , ul_input_band
                        , ul_parser_band
                        , e_xl_path_type
                        ) ;

                if( XL_OK == xl_status )
                {
                    pst_brcm_xtv_lite_state_connection->f_ca_path_opened = f_open ;
                }

                BrcmXtvLite_State_X_Unlock(
                    xconnection
                    , e_brcm_xtv_lite_state_type
                    ) ;
            }
            break ;
    }

    return XL_OK ;
}

void XL_CaOpenCloseSet( XL_CaOpenCloseFunc_ft pfn_xl_ca_open_func )
{
    XL_CaCallbackFunc(
        XL_CallbackFuncOp_eSet
        , 0
        , 0
        , 0
        , 0
        , 0
        , &pfn_xl_ca_open_func
        ) ;
}

XL_STATUS XL_CaOpenCloseExecute(
    XCONNECTION xconnection
    , unsigned int f_open
    , unsigned long ul_input_band
    , unsigned long ul_parser_band
    , XL_PathType_et e_xl_path_type
    )
{
    return XL_CaCallbackFunc(
        XL_CallbackFuncOp_eExecute
        , xconnection
        , e_xl_path_type
        , f_open
        , ul_input_band
        , ul_parser_band
        , 0
        ) ;
}

XL_STATUS XL_CaOpenExecute(
    XCONNECTION xconnection
    , unsigned long ul_input_band
    , unsigned long ul_parser_band
    , XL_PathType_et e_xl_path_type
    )
{
    if( XL_PathType_Play == e_xl_path_type )
    {
        ul_parser_band &= ~BXPT_PB_PARSER( 0 ) ; /* ensure Playback bit cleared */
    }

    return XL_CaCallbackFunc(
        XL_CallbackFuncOp_eExecute
        , xconnection
        , e_xl_path_type
        , 1
        , ul_input_band
        , ul_parser_band
        , 0
        ) ;
}

XL_STATUS XL_CaCloseExecute(
    XCONNECTION xconnection
    , XL_PathType_et e_xl_path_type
    )
{
    return XL_CaCallbackFunc(
        XL_CallbackFuncOp_eExecute
        , xconnection
        , e_xl_path_type
        , 0
        , 0
        , 0
        , 0
        ) ;
}

/**
 * Internal functions
 */

typedef enum BrcmXtvLite_PidListProcess_e
{
    BrcmXtvLite_PidListProcess_eSet
    , BrcmXtvLite_PidListProcess_eValidate
    , BrcmXtvLite_PidListProcess_eClear

} BrcmXtvLite_PidListProcess_et ;

typedef unsigned int ( * BrcmX_PidProcess_XtvLite_ft )(
    BrcmXtvLite_PidListProcess_et e_brcm_xtv_lite_pid_list_process
    , const BrcmPid_st *pkst_brcm_pid
    , void *pv_brcm_xtv_lite_pid_process_state
    ) ;

static Brcm_Status_et BrcmXtvLite_WaitForNotification(
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    Brcm_Status_et e_brcm_status ;

    if( BrcmEvent_Status_eError
        <= ( e_brcm_status
             = BrcmEvent_BlockUntilSet(
                pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                )
           )
     )
    {
        /* what to do here?  it's all in a terrible state of affairs */
        BDBG_ERR( ( "%s: Failed to wait for event", __FUNCTION__ ) ) ;

        return e_brcm_status ;
    }

    if( BRCM_XTV_LITE_STATUS_WAIT
        & ( unsigned int )pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        return Brcm_Status_eErrorCriticalFailure ;
    }

    return pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.e_brcm_status_av ;
}

//#define BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS

static XL_STATUS BrcmXtvLite_PidListProcess(
    BrcmXtvLite_PidListProcess_et e_brcm_xtv_lite_pid_list_process
    , unsigned int *pui_num_brcm_pid_list
    , BrcmPid_st **ppst_brcm_pid_list
    , unsigned int ui_num_xl_pid_list
    , XL_PID *xl_pid_list
    , BrcmX_PidProcess_XtvLite_ft pfn_brcm_x_pid_process_xtv_lite
    , void *pv_brcm_x_pid_process_xtv_lite_state
    )
{
    unsigned int ui_num_brcm_pid_list ;
    BrcmPid_st *pst_brcm_pid_list ;
    unsigned int ui_i ;

    if( !pui_num_brcm_pid_list )
    {
        return XL_ERROR ;
    }

    if( !ppst_brcm_pid_list )
    {
        return XL_ERROR ;
    }

    if( ui_num_xl_pid_list && !xl_pid_list )
    {
        return XL_ERROR ;
    }

    if( BrcmXtvLite_PidListProcess_eValidate
        == e_brcm_xtv_lite_pid_list_process
      )
    {
        ui_num_brcm_pid_list = *pui_num_brcm_pid_list ;
        pst_brcm_pid_list = *ppst_brcm_pid_list ;

        for( ui_i = 0 ; ui_i < ui_num_xl_pid_list ; ui_i += 1 )
        {
            unsigned int f_found ;
            unsigned int ui_j ;

            f_found = 0 ;

            switch( xl_pid_list->pidType )
            {
                case XL_PID_TYPE_VIDEO :
                    for( ui_j = 0 ;
                         ui_j < ui_num_brcm_pid_list ;
                         ui_j += 1
                       )
                    {
                        if( BrcmPid_Type_eVideo
                            == pst_brcm_pid_list[ ui_j ].e_brcm_pid_type
                          )
                        {
                            if( pst_brcm_pid_list[ ui_j ].us_pid
                                == xl_pid_list[ ui_i ].pid
                              )
                            {
                                f_found = 1 ;
                                break ;
                            }
                        }
                    }
                    if( !f_found )
                    {
                        return XL_ERROR ;
                    }
                    break ;
                case XL_PID_TYPE_AUDIO :
                    for( ui_j = 0 ;
                         ui_j < ui_num_brcm_pid_list ;
                         ui_j += 1
                       )
                    {
                        if( BrcmPid_Type_eAudio
                            == pst_brcm_pid_list[ ui_j ].e_brcm_pid_type
                          )
                        {
                            if( pst_brcm_pid_list[ ui_j ].us_pid
                                == xl_pid_list[ ui_i ].pid
                              )
                            {
                                f_found = 1 ;
                                break ;
                            }
                        }
                    }
                    if( !f_found )
                    {
                        return XL_ERROR ;
                    }
                    break ;
                case XL_PID_TYPE_PCR :
                    for( ui_j = 0 ;
                         ui_j < ui_num_brcm_pid_list ;
                         ui_j += 1
                       )
                    {
                        if( BrcmPid_Type_ePCR
                            == pst_brcm_pid_list[ ui_j ].e_brcm_pid_type
                          )
                        {
                            if( pst_brcm_pid_list[ ui_j ].us_pid
                                == xl_pid_list[ ui_i ].pid
                              )
                            {
                                f_found = 1 ;
                                break ;
                            }
                        }
                    }
                    if( !f_found )
                    {
                        return XL_ERROR ;
                    }
                    break ;
                case XL_PID_TYPE_DATA :
                    for( ui_j = 0 ;
                         ui_j < ui_num_brcm_pid_list ;
                         ui_j += 1
                       )
                    {
                        if( BrcmPid_Type_eData
                            == pst_brcm_pid_list[ ui_j ].e_brcm_pid_type
                          )
                        {
                            if( pst_brcm_pid_list[ ui_j ].us_pid
                                == xl_pid_list[ ui_i ].pid
                              )
                            {
                                f_found = 1 ;
                                break ;
                            }
                        }
                    }
                    if( !f_found )
                    {
                        return XL_ERROR ;
                    }
                    break ;
            }
        }
    }
    else if( BrcmXtvLite_PidListProcess_eSet
             == e_brcm_xtv_lite_pid_list_process
           )
    {
        unsigned int ui_num_duplicate_pid_list ;
        unsigned int ui_num_ecm_pid_list ;

        pst_brcm_pid_list = *ppst_brcm_pid_list ;

        if( !pst_brcm_pid_list )
        {
            *pui_num_brcm_pid_list = 0 ;
        }

        if( !*pui_num_brcm_pid_list )
        {
            if( pst_brcm_pid_list )
            {
                BrcmMemory_Deallocate( pst_brcm_pid_list ) ;

                *ppst_brcm_pid_list = 0 ;
                pst_brcm_pid_list = 0 ;
            }
        }

        ui_num_duplicate_pid_list = 0 ;
        ui_num_ecm_pid_list = 0 ;

        for( ui_i = 0 ; ui_i < ui_num_xl_pid_list ; ui_i += 1 )
        {
#if defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS )
            if( *ppst_brcm_pid_list && *pui_num_brcm_pid_list )
            {
                BrcmPid_Type_et e_brcm_pid_type ;
                unsigned int ui_j ;

                switch( xl_pid_list[ ui_i ].pidType )
                {
                    case XL_PID_TYPE_VIDEO :
                        e_brcm_pid_type = BrcmPid_Type_eVideo ;
                        break ;
                    case XL_PID_TYPE_AUDIO :
                        e_brcm_pid_type = BrcmPid_Type_eAudio ;
                        break ;
                    case XL_PID_TYPE_PCR :
                        e_brcm_pid_type = BrcmPid_Type_ePCR ;
                        break ;
                    case XL_PID_TYPE_DATA :
                        e_brcm_pid_type = BrcmPid_Type_eData ;
                        break ;
                }

                for( ui_j = 0 ; ui_j < *pui_num_brcm_pid_list ; ui_j += 1 )
                {
                    /* check if PID already in list */
                    if( e_brcm_pid_type
                        != ( *ppst_brcm_pid_list )[ ui_j ].e_brcm_pid_type
                      )
                    {
                        continue ;
                    }

                    if( ( *ppst_brcm_pid_list )[ ui_j ].us_pid
                        != xl_pid_list[ ui_i ].pid
                      )
                    {
                        continue ;
                    }

                    ui_num_duplicate_pid_list += 1 ;
                    break ;
                }
            }
#endif /* defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS ) */

            if( ( BRCM_PID_VALID_RANGE_MAX
                  >= xl_pid_list[ ui_i ].ecmPid
                )
#if !defined( BRCM_XTV_LITE_ALLOW_ECM_PID_0 )
                && ( 0 != xl_pid_list[ ui_i ].ecmPid )
#endif /* !defined( BRCM_XTV_LITE_ALLOW_ECM_PID_0 ) */
              )
            {
                ui_num_ecm_pid_list += 1 ;

#if defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS )
                if( *ppst_brcm_pid_list && *pui_num_brcm_pid_list )
                {
                    unsigned int ui_j ;

                    for( ui_j = 0 ; ui_j < *pui_num_brcm_pid_list ; ui_j += 1 )
                    {
                        /* check if PID already in list */
                        if( BrcmPid_Type_eECM
                            != ( *ppst_brcm_pid_list )[ ui_j ].e_brcm_pid_type
                          )
                        {
                            continue ;
                        }

                        if( ( *ppst_brcm_pid_list )[ ui_j ].us_pid
                            != xl_pid_list[ ui_i ].ecmPid
                          )
                        {
                            continue ;
                        }

                        ui_num_duplicate_pid_list += 1 ;
                        break ;
                    }
                }
#endif /* defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS ) */
            }
        }

        if( 0
            == ( ui_num_xl_pid_list
                 + ui_num_ecm_pid_list
                 - ui_num_duplicate_pid_list
               )
          )
        {
            /* all PIDs already handled */
            return XL_OK ;
        }

        if( ui_num_xl_pid_list || ui_num_ecm_pid_list )
        {
            /* combined must be > ui_num_duplicate_pid_list */
            void *pv_brcm_pid_list_memory ;

            if( BrcmMemory_Status_eError
                <= BrcmMemory_Allocate(
                    ( ui_num_xl_pid_list + ui_num_ecm_pid_list
                      - ui_num_duplicate_pid_list
                      + *pui_num_brcm_pid_list
                    ) * sizeof( BrcmPid_st )
                    , 1
                    , 0
                    , &pv_brcm_pid_list_memory
                    )
              )
            {
                return XL_ERROR ;
            }

            pst_brcm_pid_list = ( BrcmPid_st * )pv_brcm_pid_list_memory ;

            if( *ppst_brcm_pid_list && *pui_num_brcm_pid_list )
            {
                /* transfer old entries to new storage */
                BrcmMemory_Copy(
                    pst_brcm_pid_list
                    , *ppst_brcm_pid_list
                    , sizeof( BrcmPid_st ) * ( *pui_num_brcm_pid_list )
                    ) ;

                /* remove previous allocation */
                BrcmMemory_Deallocate( *ppst_brcm_pid_list ) ;

                *ppst_brcm_pid_list = 0 ;
            }

            *ppst_brcm_pid_list = pst_brcm_pid_list ;

            /* advance over any existing pids */
            pst_brcm_pid_list += *pui_num_brcm_pid_list ;
        }
        else
        {
            pst_brcm_pid_list = *ppst_brcm_pid_list ;
        }

        ui_num_brcm_pid_list = 0 ;

        for( ui_i = 0 ; ui_i < ui_num_xl_pid_list ; ui_i += 1 )
        {
            BrcmPid_Type_et e_brcm_pid_type ;
            unsigned int f_duplicate_pid ;

            switch( xl_pid_list[ ui_i ].pidType )
            {
                case XL_PID_TYPE_VIDEO :
                    e_brcm_pid_type = BrcmPid_Type_eVideo ;
                    break ;
                case XL_PID_TYPE_AUDIO :
                    e_brcm_pid_type = BrcmPid_Type_eAudio ;
                    break ;
                case XL_PID_TYPE_PCR :
                    e_brcm_pid_type = BrcmPid_Type_ePCR ;
                    break ;
                case XL_PID_TYPE_DATA :
                default :
                    e_brcm_pid_type = BrcmPid_Type_eData ;
                    break ;
            }

            f_duplicate_pid = 0 ;

#if defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS )
            if( ui_num_duplicate_pid_list )
            {
                unsigned int ui_j ;

                for( ui_j = 0 ; ui_j < *pui_num_brcm_pid_list ; ui_j += 1 )
                {
                    /* check if PID already in list */
                    if( e_brcm_pid_type
                        != ( *ppst_brcm_pid_list )[ ui_j ].e_brcm_pid_type
                      )
                    {
                        continue ;
                    }

                    if( ( *ppst_brcm_pid_list )[ ui_j ].us_pid
                        != xl_pid_list[ ui_i ].pid
                      )
                    {
                        continue ;
                    }

                    f_duplicate_pid = 1 ;
                    ui_num_duplicate_pid_list -= 1 ;
                    break ;
                }
            }
#endif /* defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS ) */

            if( !f_duplicate_pid )
            {
                pst_brcm_pid_list[ ui_num_brcm_pid_list ].e_brcm_pid_type
                    = e_brcm_pid_type ;
                pst_brcm_pid_list[ ui_num_brcm_pid_list ].us_pid
                    = xl_pid_list[ ui_i ].pid ;

                if( pfn_brcm_x_pid_process_xtv_lite )
                {
                    ( *pfn_brcm_x_pid_process_xtv_lite )(
                        e_brcm_xtv_lite_pid_list_process
                        , &pst_brcm_pid_list[ ui_num_brcm_pid_list ]
                        , pv_brcm_x_pid_process_xtv_lite_state
                        ) ;
                }

                ui_num_brcm_pid_list += 1 ;
            }

            if( ui_num_ecm_pid_list )
            {
                if( ( BRCM_PID_VALID_RANGE_MAX
                      >= xl_pid_list[ ui_i ].ecmPid
                    )
#if !defined( BRCM_XTV_LITE_ALLOW_ECM_PID_0 )
                    && ( 0 != xl_pid_list[ ui_i ].ecmPid )
#endif /* !defined( BRCM_XTV_LITE_ALLOW_ECM_PID_0 ) */
                  )
                {
                    f_duplicate_pid = 0 ;

#if defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS )
                    if( ui_num_duplicate_pid_list )
                    {
                        unsigned int ui_j ;

                        for( ui_j = 0 ; ui_j < *pui_num_brcm_pid_list ; ui_j += 1 )
                        {
                            /* check if PID already in list */
                            if( BrcmPid_Type_eECM
                                != ( *ppst_brcm_pid_list )[ ui_j ].e_brcm_pid_type
                              )
                            {
                                continue ;
                            }

                            if( ( *ppst_brcm_pid_list )[ ui_j ].us_pid
                                != xl_pid_list[ ui_i ].ecmPid
                              )
                            {
                                continue ;
                            }

                            f_duplicate_pid = 1 ;
                            ui_num_duplicate_pid_list -= 1 ;
                            break ;
                        }
                    }
#endif /* defined( BRCM_XTV_LITE_REMOVE_DUPLICATE_PIDS ) */

                    if( !f_duplicate_pid )
                    {
                        pst_brcm_pid_list[ ui_num_brcm_pid_list ].us_pid
                            = xl_pid_list[ ui_i ].ecmPid ;
                        pst_brcm_pid_list[ ui_num_brcm_pid_list ].e_brcm_pid_type
                            = BrcmPid_Type_eECM ;

                        if( pfn_brcm_x_pid_process_xtv_lite )
                        {
                            ( *pfn_brcm_x_pid_process_xtv_lite )(
                                e_brcm_xtv_lite_pid_list_process
                                , &pst_brcm_pid_list[ ui_num_brcm_pid_list ]
                                , pv_brcm_x_pid_process_xtv_lite_state
                                ) ;
                        }

                        ui_num_brcm_pid_list += 1 ;
                    }

                    ui_num_ecm_pid_list -= 1 ;
                }
            }
        }

        /* increase count by number of new pids */
        *pui_num_brcm_pid_list += ui_num_brcm_pid_list ;
    }
    else if( BrcmXtvLite_PidListProcess_eClear
             == e_brcm_xtv_lite_pid_list_process
           )
    {
        ui_num_brcm_pid_list = *pui_num_brcm_pid_list ;
        pst_brcm_pid_list = *ppst_brcm_pid_list ;

        if( pst_brcm_pid_list && ui_num_brcm_pid_list )
        {
            if( !ui_num_xl_pid_list )
            {
                if( pfn_brcm_x_pid_process_xtv_lite )
                {
                    for( ui_i = 0 ; ui_i < ui_num_brcm_pid_list ; ui_i += 1 )
                    {
                        ( *pfn_brcm_x_pid_process_xtv_lite )(
                            e_brcm_xtv_lite_pid_list_process
                            , &pst_brcm_pid_list[ ui_i ]
                            , pv_brcm_x_pid_process_xtv_lite_state
                            ) ;
                    }
                }

                ui_num_brcm_pid_list = 0 ;
            }
            else
            {
                /* clear only given PIDs */
                for( ui_i = 0 ; ui_i < ui_num_xl_pid_list ; ui_i += 1 )
                {
                    BrcmPid_Type_et e_brcm_pid_type ;
                    unsigned short us_pid ;
                    unsigned int ui_loop_over_pids ;

                    switch( xl_pid_list[ ui_i ].pidType )
                    {
                        case XL_PID_TYPE_VIDEO :
                            e_brcm_pid_type = BrcmPid_Type_eVideo ;
                            break ;
                        case XL_PID_TYPE_AUDIO :
                            e_brcm_pid_type = BrcmPid_Type_eAudio ;
                            break ;
                        case XL_PID_TYPE_PCR :
                            e_brcm_pid_type = BrcmPid_Type_ePCR ;
                            break ;
                        case XL_PID_TYPE_DATA :
                        default :
                            e_brcm_pid_type = BrcmPid_Type_eData ;
                            break ;
                    }

                    us_pid = xl_pid_list[ ui_i ].pid ;

                    for( ui_loop_over_pids = 0 ;
                         ui_loop_over_pids < 2 ;
                         ui_loop_over_pids += 1
                       )
                    {
                        unsigned int ui_j ;

                        for( ui_j = 0 ; ui_j < ui_num_brcm_pid_list ; ui_j += 1 )
                        {
                            if( e_brcm_pid_type
                                != pst_brcm_pid_list[ ui_j ].e_brcm_pid_type
                              )
                            {
                                continue ;
                            }

                            if( pst_brcm_pid_list[ ui_j ].us_pid != us_pid )
                            {
                                continue ;
                            }

                            if( pfn_brcm_x_pid_process_xtv_lite )
                            {
                                ( *pfn_brcm_x_pid_process_xtv_lite )(
                                    e_brcm_xtv_lite_pid_list_process
                                    , &pst_brcm_pid_list[ ui_j ]
                                    , pv_brcm_x_pid_process_xtv_lite_state
                                    ) ;
                            }

                            if( ui_num_brcm_pid_list - ( ui_j + 1 ) )
                            {
                                /* there are entries at the end of the list */
                                BrcmMemory_Copy(
                                    &pst_brcm_pid_list[ ui_j ]
                                    , &pst_brcm_pid_list[ ui_j + 1 ]
                                    , ( sizeof( BrcmPid_st )
                                        * ( ui_num_brcm_pid_list
                                            - ( ui_j + 1 )
                                          )
                                      )
                                    ) ;
                            }

                            ui_num_brcm_pid_list -= 1 ;

                            break ;
                        }

                        us_pid = xl_pid_list[ ui_i ].ecmPid ;

                        if( ( 0 == us_pid )
                            || ( BRCM_PID_VALID_RANGE_MAX
                                 <= us_pid
                               )
                          )
                        {
                            break ;
                        }

                        e_brcm_pid_type = BrcmPid_Type_eECM ;
                    }
                }
            }
        }

        if( !ui_num_brcm_pid_list )
        {
            if( pst_brcm_pid_list )
            {
                BrcmMemory_Deallocate( pst_brcm_pid_list ) ;
            }

            *ppst_brcm_pid_list = 0 ;
        }

        *pui_num_brcm_pid_list = ui_num_brcm_pid_list ;
    }
    else
    {
        return XL_ERROR ;
    }

    return XL_OK ;
}

#define BrcmXtvLite_PidListProcess_Set( \
            P_NUM_BRCM_PID_LIST \
            , PP_BRCM_PID_LIST \
            , UI_NUM_XL_PID_LIST \
            , P_XL_PID_LIST \
            , BRCM_X_PID_PROCESS_XTV_LITE_FN_SET \
            , BRCM_X_PID_PROCESS_XTV_LITE_STATE \
            ) \
                BrcmXtvLite_PidListProcess( \
                    BrcmXtvLite_PidListProcess_eSet \
                    , P_NUM_BRCM_PID_LIST \
                    , PP_BRCM_PID_LIST \
                    , UI_NUM_XL_PID_LIST \
                    , P_XL_PID_LIST \
                    , ( BrcmX_PidProcess_XtvLite_ft )BRCM_X_PID_PROCESS_XTV_LITE_FN_SET \
                    , BRCM_X_PID_PROCESS_XTV_LITE_STATE \
                    )

#define BrcmXtvLite_PidListProcess_Validate( \
            P_NUM_BRCM_PID_LIST \
            , PP_BRCM_PID_LIST \
            , UI_NUM_XL_PID_LIST \
            , P_XL_PID_LIST \
            ) \
                BrcmXtvLite_PidListProcess( \
                    BrcmXtvLite_PidListProcess_eValidate \
                    , P_NUM_BRCM_PID_LIST \
                    , PP_BRCM_PID_LIST \
                    , UI_NUM_XL_PID_LIST \
                    , P_XL_PID_LIST \
                    , 0 \
                    , 0 \
                    )

#define BrcmXtvLite_PidListProcess_Clear( \
            P_NUM_BRCM_PID_LIST \
            , PP_BRCM_PID_LIST \
            , UI_NUM_XL_PID_LIST \
            , P_XL_PID_LIST \
            , BRCM_XTV_PID_PROCESS_FN_CLEAR \
            , BRCM_X_PID_PROCESS_XTV_LITE_STATE \
            ) \
                BrcmXtvLite_PidListProcess( \
                    BrcmXtvLite_PidListProcess_eClear \
                    , P_NUM_BRCM_PID_LIST \
                    , PP_BRCM_PID_LIST \
                    , UI_NUM_XL_PID_LIST \
                    , P_XL_PID_LIST \
                    , ( BrcmX_PidProcess_XtvLite_ft )BRCM_XTV_PID_PROCESS_FN_CLEAR \
                    , BRCM_X_PID_PROCESS_XTV_LITE_STATE \
                    )

#define BrcmXtvLite_PidListProcess_ClearAll( \
            P_NUM_BRCM_PID_LIST \
            , PP_BRCM_PID_LIST \
            , BRCM_XTV_PID_PROCESS_FN_CLEAR \
            , BRCM_X_PID_PROCESS_XTV_LITE_STATE \
            ) \
                BrcmXtvLite_PidListProcess_Clear( \
                    P_NUM_BRCM_PID_LIST \
                    , PP_BRCM_PID_LIST \
                    , 0 \
                    , 0 \
                    , BRCM_XTV_PID_PROCESS_FN_CLEAR \
                    , BRCM_X_PID_PROCESS_XTV_LITE_STATE \
                    )

/**
 * This function fills in the audio decode parameters
 *
 * It does not fill in the xpt context map - this is filled in by the
 * stack.
 */
static XL_STATUS BrcmXtvLite_AudioParametersSet(
    BRAP_ChannelHandle brap_channel_handle
    , unsigned int f_passthru
    , BRAP_DSPCHN_AudioType brap_dspchn_audio_type
    , unsigned int f_live
    , BAVC_Timebase bavc_timebase
    , BRAP_DEC_AudioParams *p_brap_dec_audio_params
    )
{
    BRAP_DEC_AudioParams brap_dec_audio_params ;
#if ( HAS_740X )
    BRAP_DEC_ConfigParams brap_dec_config_params ;
#endif /* HAS_740X */

    if( !p_brap_dec_audio_params )
    {
        return XL_ERROR ;
    }

    /* this should really lock RAP channel before use, but since it's
     * used in the Data Resolve callback, it's assumed it is OK not to
     * bother, so removing the need for XTV Lite to allocate a lock
     */
    BRAP_DEC_GetDefaultAudioParams(
        brap_channel_handle
        , &brap_dec_audio_params
        ) ;

    brap_dec_audio_params.sDspChParams.eType = brap_dspchn_audio_type ;
#if ( HAS_740X )
    BRAP_DEC_GetDefaultConfig(
        brap_channel_handle
        , brap_dspchn_audio_type
        , &brap_dec_config_params
        ) ;

    /* default is not multichannel */
    BRAP_DEC_SetConfig( brap_channel_handle, &brap_dec_config_params ) ;
#else /* !HAS_740X */
    brap_dec_audio_params.eOutputMode = BRAP_OutputMode_eStereo ;
#endif /* HAS_740X */
    brap_dec_audio_params.eTimebase = bavc_timebase ;
    brap_dec_audio_params.bPlayback = !f_live ;
    brap_dec_audio_params.sDspChParams.eDecodeMode
        = ( f_passthru ?
                BRAP_DSPCHN_DecodeMode_ePassThru
                : ( ( BRAP_DSPCHN_AudioType_eAc3Plus
                      == brap_dspchn_audio_type
                    )
                    ? BRAP_DSPCHN_DecodeMode_eSimulMode
                      : BRAP_DSPCHN_DecodeMode_eDecode
                  )
          ) ;
    brap_dec_audio_params.sDspChParams.i32AVOffset = 0 ;
    brap_dec_audio_params.sDspChParams.eStreamType
        = BAVC_StreamType_eTsMpeg ;

    if( BRAP_DSPCHN_DecodeMode_eDecode
        == brap_dec_audio_params.sDspChParams.eDecodeMode
      )
    {
        /* for uncompressed: 24 bits/sample */
        brap_dec_audio_params.sAudioOutputParams.uiOutputBitsPerSample
            = 24 ;
    }
    else if( BRAP_DSPCHN_DecodeMode_ePassThru
             == brap_dec_audio_params.sDspChParams.eDecodeMode
           )
    {
        /* for compressed data: 16 bits/sample */
        brap_dec_audio_params.sAudioOutputParams.uiOutputBitsPerSample
            = 16 ;
    }
    else if( BRAP_DSPCHN_DecodeMode_eSimulMode
             == brap_dec_audio_params.sDspChParams.eDecodeMode
           )
    {
        /* for uncompressed: 24 bits/sample */
        brap_dec_audio_params.sAudioOutputParams.uiOutputBitsPerSample
            = 24 ;
        /* for compressed data: 16 bits/sample */
        brap_dec_audio_params.sSimulPtAudioOutputParams.uiOutputBitsPerSample
            = 16 ;
        /* copy the mixer and Spdif FM params from the corresponding
         * params of first context
         */
        brap_dec_audio_params.sSimulPtAudioOutputParams.sMixerParams
            = brap_dec_audio_params.sAudioOutputParams.sMixerParams ;
        brap_dec_audio_params.sSimulPtAudioOutputParams.sSpdifFmParams
            = brap_dec_audio_params.sAudioOutputParams.sSpdifFmParams ;
    }

    *p_brap_dec_audio_params = brap_dec_audio_params ;

    return XL_OK ;
}

#define BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET( STRUCTURE, ELEMENT ) \
    ( unsigned int )( &( ( ( STRUCTURE * )0x00000000 )->ELEMENT ) )

typedef unsigned int ( * BrcmX_Function_XtvLite_ft )(
    void *pv_brcm_av_instance_state
    , void *pv_param_1
    , void *pv_param_2
    , void *pv_param3
    ) ;

static Brcm_Status_et XL_XFunc_State(
    unsigned long ul_line
    , XCONNECTION xconnection
    , BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type
    , unsigned int ui_brcm_av_notifying_function
    , BrcmXtvLite_Status_et e_brcm_xtv_x_status_required_initial_state
    , BrcmXtvLite_Status_et e_brcm_xtv_x_status_notify
    , BrcmXtvLite_Status_et e_brcm_xtv_x_status_notified
    , unsigned int ui_brcm_x_function_xtv_lite_offset
    , void *pv_param_1
    , void *pv_param_2
    , void *pv_param_3
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmX_Function_XtvLite_ft *ppfn_brcm_x_function_xtv_lite ;
    BrcmX_Function_XtvLite_ft pfn_brcm_x_function_xtv_lite ;
    Brcm_Status_et e_brcm_status ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_FindL(
                 ul_line
                 , xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return Brcm_Status_eErrorCriticalFailure ;
    }

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, ui_brcm_av_notifying_function ) ) ;

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_GetL(
            ul_line
            , pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;


    ppfn_brcm_x_function_xtv_lite
        = ( BrcmX_Function_XtvLite_ft * )(
             ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
             + ui_brcm_x_function_xtv_lite_offset
             ) ;
    pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

    if( !pfn_brcm_x_function_xtv_lite )
    {
        BrcmXtvLite_State_X_UnlockL(
            ul_line
            , xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return Brcm_Status_eErrorParam ;
    }

    if( BRCM_NOTIFYING_FUNCTION_START_C == ui_brcm_av_notifying_function )
    {
        if( BrcmXtvLite_State_Type_ePvrRecord != e_brcm_xtv_lite_state_type )
        {
            if( ( BRCM_XTV_LITE_STATUS_MASK << BRCM_XTV_LITE_STATUS_VIDEO )
                & e_brcm_xtv_x_status_notified
              )
            {
                if( !pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created )
                {
                    XL_DisplayCreateExecute( xconnection ) ;

                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created
                        = 1 ;
                }
            }

            if( ( BRCM_XTV_LITE_STATUS_MASK << BRCM_XTV_LITE_STATUS_AUDIO )
                & e_brcm_xtv_x_status_notified
              )
            {
                if( !pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created )
                {
                    XL_AudioCreateExecute( xconnection ) ;

                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created
                        = 1 ;
                }
            }
        }
    }

    if( BrcmXtvLite_Status_eUninited
        == e_brcm_xtv_x_status_required_initial_state
      )
    {
        e_brcm_xtv_x_status_notified
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;
    }

    if( BrcmXtvLite_Status_eUninited
        == e_brcm_xtv_x_status_notified
      )
    {
        e_brcm_xtv_x_status_notified
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        &= ~e_brcm_xtv_x_status_required_initial_state ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        |= e_brcm_xtv_x_status_notify ;

    if( Brcm_Status_eError
        <= ( e_brcm_status
                = ( *pfn_brcm_x_function_xtv_lite )(
                    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
                    , pv_param_1
                    , pv_param_2
                    , pv_param_3
                    )
           )
      )
    {
        /* TBD: state of error or leave doing operation? */
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockL(
            ul_line
            , xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return e_brcm_status ;
    }

    if( Brcm_Status_eError
        <= ( e_brcm_status
             = BrcmXtvLite_WaitForNotification(
               pst_brcm_xtv_lite_state_connection
               )
           )
       )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockL(
            ul_line
            , xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return e_brcm_status ;
    }

    if( BRCM_NOTIFYING_FUNCTION_STOP_C == ui_brcm_av_notifying_function )
    {
        if( BrcmXtvLite_State_Type_ePvrRecord != e_brcm_xtv_lite_state_type )
        {
            if( ( BRCM_XTV_LITE_STATUS_MASK << BRCM_XTV_LITE_STATUS_VIDEO )
                & e_brcm_xtv_x_status_notified
              )
            {
                if( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created )
                {
                    XL_DisplayDestroyExecute( xconnection ) ;

                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created
                        = 0 ;
                }
            }

            if( ( BRCM_XTV_LITE_STATUS_MASK << BRCM_XTV_LITE_STATUS_AUDIO )
                & e_brcm_xtv_x_status_notified
              )
            {
                if( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created )
                {
                    XL_AudioDestroyExecute( xconnection ) ;

                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created
                        = 0 ;
                }
            }
        }
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        &= ~e_brcm_xtv_x_status_notify ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        |= e_brcm_xtv_x_status_notified ;

    BrcmXtvLite_State_X_UnlockL(
        ul_line
        , xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return e_brcm_status ;
}

#define XL_XFunc( \
    XCON \
    , XTYPE \
    , NOTIFY_FUNC \
    , STATUS_INIT_STATE \
    , STATUS_NOTIFY \
    , STATUS_NOTIFIED \
    , FUNC_OFFSET \
    , PARAM_1 \
    , PARAM_2 \
    , PARAM_3 \
    ) \
    XL_XFunc_State( \
        __LINE__ \
        , XCON \
        , XTYPE \
        , NOTIFY_FUNC \
        , STATUS_INIT_STATE \
        , STATUS_NOTIFY \
        , STATUS_NOTIFIED \
        , FUNC_OFFSET \
        , PARAM_1 \
        , PARAM_2 \
        , PARAM_3 \
        )

static XL_STATUS BrcmXtvLite_OperationsInit_BrcmInject(
    BrcmInject_Operations_st *pst_brcm_inject_operations
    )
{
    BrcmAV_Handles_System_Magnum_st st_brcm_av_handles_system_magnum ;
    BrcmAV_Handles_Transport_Magnum_st st_brcm_av_handles_transport_magnum ;
    BrcmAV_Handles_PCR_Magnum_st st_brcm_av_handles_pcr_magnum ;
    BrcmInject_OperationsInitParams_Magnum_st
        st_brcm_inject_operations_init_params_magnum ;
    BrcmInject_OperationsInitParams_Magnum_st
        *pst_brcm_inject_operations_init_params_magnum ;
    BrcmInject_OperationsInitParams_Xtv_st
        st_brcm_inject_operations_init_params_xtv ;
    BrcmInject_OperationsInitParams_Xtv_st
        *pst_brcm_inject_operations_init_params_xtv ;

    /* XTV Lite doesn't require access to Magnum so don't allocate mutexes */

    if( pst_brcm_inject_operations->h_brcm_inject_operations_state )
    {
        return XL_OK ;
    }

    BrcmMemory_Set(
        &st_brcm_av_handles_system_magnum
        , 0
        , sizeof( BrcmAV_Handles_System_Magnum_st )
        ) ;

    st_brcm_av_handles_system_magnum.bint_handle = GetBINT( ) ;
    st_brcm_av_handles_system_magnum.bmem_handle = GetBMEM( ) ;
    st_brcm_av_handles_system_magnum.breg_handle = GetBREG( ) ;

    BrcmMemory_Set(
        &st_brcm_av_handles_transport_magnum
        , 0
        , sizeof( BrcmAV_Handles_Transport_Magnum_st )
        ) ;

    st_brcm_av_handles_transport_magnum.bxpt_handle = GetBXPT( ) ;
    st_brcm_av_handles_transport_magnum.bxpt_rave_handle = GetBXPT_Rave( ) ;

    BrcmMemory_Set(
        &st_brcm_av_handles_pcr_magnum
        , 0
        , sizeof( BrcmAV_Handles_PCR_Magnum_st )
        ) ;

    st_brcm_av_handles_pcr_magnum.bpcrlib_handle = GetBPCRlib( ) ;

    BrcmMemory_Set(
        &st_brcm_inject_operations_init_params_magnum
        , 0
        , sizeof( BrcmInject_OperationsInitParams_Magnum_st )
        ) ;

    st_brcm_inject_operations_init_params_magnum.st_brcm_av_handles_system_magnum
        = st_brcm_av_handles_system_magnum ;
    st_brcm_inject_operations_init_params_magnum.st_brcm_av_handles_transport_magnum
        = st_brcm_av_handles_transport_magnum ;
    st_brcm_inject_operations_init_params_magnum.st_brcm_av_handles_pcr_magnum
        = st_brcm_av_handles_pcr_magnum ;

    pst_brcm_inject_operations_init_params_magnum
        = &st_brcm_inject_operations_init_params_magnum ;

    st_brcm_inject_operations_init_params_xtv.h_brcm_inject_operations_init_params_driver
        = ( BrcmInject_OperationsInitParams_ht )pst_brcm_inject_operations_init_params_magnum ;
    st_brcm_inject_operations_init_params_xtv.pfn_brcm_inject_operations_init_driver
        = ( BrcmInject_OperationsInit_ft )&BrcmInject_OperationsInit_Magnum ;

    pst_brcm_inject_operations_init_params_xtv
        = &st_brcm_inject_operations_init_params_xtv ;

    if( BrcmInject_Status_eError
        <= BrcmInject_OperationsInit_Xtv(
                pst_brcm_inject_operations
                , pst_brcm_inject_operations_init_params_xtv
                )
     )
    {
        return XL_ERROR ;
    }

    if( !pst_brcm_inject_operations->pfn_brcm_inject_open )
    {
        return XL_ERROR ;
    }

    return XL_OK ;
}

/**
 * XTV Lite
 */

static XL_STATUS BrcmXtvLite_OperationsInit_BrcmLive(
    BrcmLive_Operations_st *pst_brcm_live_operations
    )
{
    BrcmAV_Handles_System_Magnum_st st_brcm_av_handles_system_magnum ;
    BrcmAV_Handles_Transport_Magnum_st st_brcm_av_handles_transport_magnum ;
    BrcmAV_Handles_PCR_Magnum_st st_brcm_av_handles_pcr_magnum ;
    BrcmLive_OperationsInitParams_Magnum_st
        st_brcm_live_operations_init_params_magnum ;
    BrcmLive_OperationsInitParams_Magnum_st
        *pst_brcm_live_operations_init_params_magnum ;
    BrcmLive_OperationsInitParams_Xtv_st
        st_brcm_live_operations_init_params_xtv ;
    BrcmLive_OperationsInitParams_Xtv_st
        *pst_brcm_live_operations_init_params_xtv ;

	BDBG_ENTER(BrcmXtvLite_OperationsInit_BrcmLive);

    /* XTV Lite doesn't require access to Magnum so don't allocate mutexes */

    if( pst_brcm_live_operations->h_brcm_live_operations_state )
    {
        return XL_OK ;
    }

    BrcmMemory_Set(
        &st_brcm_av_handles_system_magnum
        , 0
        , sizeof( BrcmAV_Handles_System_Magnum_st )
        ) ;

    st_brcm_av_handles_system_magnum.bint_handle = GetBINT( ) ;
    st_brcm_av_handles_system_magnum.bmem_handle = GetBMEM( ) ;
    st_brcm_av_handles_system_magnum.breg_handle = GetBREG( ) ;

    BrcmMemory_Set(
        &st_brcm_av_handles_transport_magnum
        , 0
        , sizeof( BrcmAV_Handles_Transport_Magnum_st )
        ) ;

    st_brcm_av_handles_transport_magnum.bxpt_handle = GetBXPT( ) ;
#if ( HAS_740X )
    st_brcm_av_handles_transport_magnum.bxpt_rave_handle = GetBXPT_Rave( ) ;
#endif /* HAS_740X */

    BrcmMemory_Set(
        &st_brcm_av_handles_pcr_magnum
        , 0
        , sizeof( BrcmAV_Handles_PCR_Magnum_st )
        ) ;

    st_brcm_av_handles_pcr_magnum.bpcrlib_handle = GetBPCRlib( ) ;

    BrcmMemory_Set(
        &st_brcm_live_operations_init_params_magnum
        , 0
        , sizeof( BrcmLive_OperationsInitParams_Magnum_st )
        ) ;

    st_brcm_live_operations_init_params_magnum.st_brcm_av_handles_system_magnum
        = st_brcm_av_handles_system_magnum ;
    st_brcm_live_operations_init_params_magnum.st_brcm_av_handles_transport_magnum
        = st_brcm_av_handles_transport_magnum ;
    st_brcm_live_operations_init_params_magnum.st_brcm_av_handles_pcr_magnum
        = st_brcm_av_handles_pcr_magnum ;

    pst_brcm_live_operations_init_params_magnum
        = &st_brcm_live_operations_init_params_magnum ;

    st_brcm_live_operations_init_params_xtv.h_brcm_live_operations_init_params_driver
        = ( BrcmLive_OperationsInitParams_ht )pst_brcm_live_operations_init_params_magnum ;
    st_brcm_live_operations_init_params_xtv.pfn_brcm_live_operations_init_driver
        = ( BrcmLive_OperationsInit_ft )&BrcmLive_OperationsInit_Magnum ;

    pst_brcm_live_operations_init_params_xtv
        = &st_brcm_live_operations_init_params_xtv ;

    if( BrcmLive_Status_eError
        <= BrcmLive_OperationsInit_Xtv(
                pst_brcm_live_operations
                , pst_brcm_live_operations_init_params_xtv
                )
     )
    {
        return XL_ERROR ;
    }

    if( !pst_brcm_live_operations->pfn_brcm_live_open )
    {
        return XL_ERROR ;
    }
	BDBG_LEAVE(BrcmXtvLite_OperationsInit_BrcmLive);

    return XL_OK ;
}

static XL_STATUS BrcmXtvLite_OperationsInit_BrcmPvrRecord(
    BrcmPvrRecord_Operations_st *pst_brcm_pvr_record_operations
    )
{
    BrcmAV_Handles_System_Magnum_st st_brcm_av_handles_system_magnum ;
    BrcmAV_Handles_Transport_Magnum_st st_brcm_av_handles_transport_magnum ;
    BrcmPvrRecord_OperationsInitParams_Magnum_st
        st_brcm_pvr_record_operations_init_params_magnum ;
    BrcmPvrRecord_OperationsInitParams_Magnum_st
        *pst_brcm_pvr_record_operations_init_params_magnum ;
    BrcmPvrRecord_OperationsInitParams_Xtv_st
        st_brcm_pvr_record_operations_init_params_xtv ;
    BrcmPvrRecord_OperationsInitParams_Xtv_st
        *pst_brcm_pvr_record_operations_init_params_xtv ;

	BDBG_ENTER(BrcmXtvLite_OperationsInit_BrcmPvrRecord);

    if( pst_brcm_pvr_record_operations->h_brcm_pvr_record_operations_state )
    {
        return XL_OK ;
    }

    /* XTV Lite doesn't require access to Magnum so don't allocate mutexes */

    BrcmMemory_Set(
        &st_brcm_av_handles_system_magnum
        , 0
        , sizeof( BrcmAV_Handles_System_Magnum_st )
        ) ;

    st_brcm_av_handles_system_magnum.bint_handle = GetBINT( ) ;
    st_brcm_av_handles_system_magnum.bmem_handle = GetBMEM( ) ;
    st_brcm_av_handles_system_magnum.breg_handle = GetBREG( ) ;

    BrcmMemory_Set(
        &st_brcm_av_handles_transport_magnum
        , 0
        , sizeof( BrcmAV_Handles_Transport_Magnum_st )
        ) ;

    st_brcm_av_handles_transport_magnum.bxpt_handle = GetBXPT( ) ;
#if ( HAS_740X )
    st_brcm_av_handles_transport_magnum.bxpt_rave_handle = GetBXPT_Rave( ) ;
#endif /* HAS_740X */

    BrcmMemory_Set(
        &st_brcm_pvr_record_operations_init_params_magnum
        , 0
        , sizeof( BrcmPvrRecord_OperationsInitParams_Magnum_st )
        ) ;

    st_brcm_pvr_record_operations_init_params_magnum.st_brcm_av_handles_system_magnum
        = st_brcm_av_handles_system_magnum ;
    st_brcm_pvr_record_operations_init_params_magnum.st_brcm_av_handles_transport_magnum
        = st_brcm_av_handles_transport_magnum ;

    pst_brcm_pvr_record_operations_init_params_magnum
        = &st_brcm_pvr_record_operations_init_params_magnum ;

    st_brcm_pvr_record_operations_init_params_xtv.h_brcm_pvr_record_operations_init_params_driver
        = ( BrcmPvrRecord_OperationsInitParams_ht )pst_brcm_pvr_record_operations_init_params_magnum ;
    st_brcm_pvr_record_operations_init_params_xtv.pfn_brcm_pvr_record_operations_init_driver
        = ( BrcmPvrRecord_OperationsInit_ft )&BrcmPvrRecord_OperationsInit_Magnum ;

    pst_brcm_pvr_record_operations_init_params_xtv
        = &st_brcm_pvr_record_operations_init_params_xtv ;

    if( BrcmPvrRecord_Status_eError
        <= BrcmPvrRecord_OperationsInit_Xtv(
            pst_brcm_pvr_record_operations
            , pst_brcm_pvr_record_operations_init_params_xtv
            )
     )
    {
        return XL_ERROR ;
    }

    if( !pst_brcm_pvr_record_operations->pfn_brcm_pvr_record_open )
    {
        return XL_ERROR ;
    }
	BDBG_LEAVE(BrcmXtvLite_OperationsInit_BrcmPvrRecord);

    return XL_OK ;
}

static XL_STATUS BrcmXtvLite_OperationsInit_BrcmPvrPlay(
    BrcmPvrPlay_Operations_st *pst_brcm_pvr_play_operations
    )
{
    BrcmAV_Handles_System_Magnum_st st_brcm_av_handles_system_magnum ;
    BrcmAV_Handles_Transport_Magnum_st st_brcm_av_handles_transport_magnum ;
    BrcmAV_Handles_PCR_Magnum_st st_brcm_av_handles_pcr_magnum ;
    BrcmPvrPlay_OperationsInitParams_Magnum_st
        st_brcm_pvr_play_operations_init_params_magnum ;
    BrcmPvrPlay_OperationsInitParams_Magnum_st
        *pst_brcm_pvr_play_operations_init_params_magnum ;
    BrcmPvrPlay_OperationsInitParams_Xtv_st
        st_brcm_pvr_play_operations_init_params_xtv ;
    BrcmPvrPlay_OperationsInitParams_Xtv_st
        *pst_brcm_pvr_play_operations_init_params_xtv ;

	BDBG_ENTER(BrcmXtvLite_OperationsInit_BrcmPvrPlay);

    if( pst_brcm_pvr_play_operations->h_brcm_pvr_play_operations_state )
    {
        return XL_OK ;
    }

    /* XTV Lite doesn't require access to Magnum so don't allocate mutexes */

    BrcmMemory_Set(
        &st_brcm_av_handles_system_magnum
        , 0
        , sizeof( BrcmAV_Handles_System_Magnum_st )
        ) ;

    st_brcm_av_handles_system_magnum.bint_handle = GetBINT( ) ;
    st_brcm_av_handles_system_magnum.bmem_handle = GetBMEM( ) ;
    st_brcm_av_handles_system_magnum.breg_handle = GetBREG( ) ;

    BrcmMemory_Set(
        &st_brcm_av_handles_transport_magnum
        , 0
        , sizeof( BrcmAV_Handles_Transport_Magnum_st )
        ) ;

    st_brcm_av_handles_transport_magnum.bxpt_handle = GetBXPT( ) ;
#if ( HAS_740X )
    st_brcm_av_handles_transport_magnum.bxpt_rave_handle = GetBXPT_Rave( ) ;
#endif /* HAS_740X */

    BrcmMemory_Set(
        &st_brcm_av_handles_pcr_magnum
        , 0
        , sizeof( BrcmAV_Handles_PCR_Magnum_st )
        ) ;

    st_brcm_av_handles_pcr_magnum.bpcrlib_handle = GetBPCRlib( ) ;

    BrcmMemory_Set(
        &st_brcm_pvr_play_operations_init_params_magnum
        , 0
        , sizeof( BrcmPvrPlay_OperationsInitParams_Magnum_st )
        ) ;

    st_brcm_pvr_play_operations_init_params_magnum.st_brcm_av_handles_system_magnum
        = st_brcm_av_handles_system_magnum ;
    st_brcm_pvr_play_operations_init_params_magnum.st_brcm_av_handles_transport_magnum
        = st_brcm_av_handles_transport_magnum ;
    st_brcm_pvr_play_operations_init_params_magnum.st_brcm_av_handles_pcr_magnum
        = st_brcm_av_handles_pcr_magnum ;

    st_brcm_pvr_play_operations_init_params_magnum.ul_max_system_throughput_bit_rate_per_second
        = BRCM_XTV_LITE_MAX_SYSTEM_THROUGHPUT_BIT_RATE_PER_SECOND_C ;

    if( Brcm_Status_eError
        <= BrcmAV_TrickModeConfig_Magnum(
            &st_brcm_pvr_play_operations_init_params_magnum.ui_count_pst_brcm_av_trick_mode_configs_magnum
            , &st_brcm_pvr_play_operations_init_params_magnum.apkst_brcm_av_trick_mode_configs_magnum
            )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_pvr_play_operations_init_params_magnum
        = &st_brcm_pvr_play_operations_init_params_magnum ;

    BrcmMemory_Set(
        &st_brcm_pvr_play_operations_init_params_xtv
        , 0
        , sizeof( BrcmPvrPlay_OperationsInitParams_Xtv_st )
        ) ;

    st_brcm_pvr_play_operations_init_params_xtv.h_brcm_pvr_play_operations_init_params_driver
        = ( BrcmPvrPlay_OperationsInitParams_ht )pst_brcm_pvr_play_operations_init_params_magnum ;
    st_brcm_pvr_play_operations_init_params_xtv.pfn_brcm_pvr_play_operations_init_driver
        = ( BrcmPvrPlay_OperationsInit_ft )&BrcmPvrPlay_OperationsInit_Magnum ;

    pst_brcm_pvr_play_operations_init_params_xtv
        = &st_brcm_pvr_play_operations_init_params_xtv ;

    if( BrcmPvrPlay_Status_eError
        <= ( unsigned int )BrcmPvrPlay_OperationsInit_Xtv(
            pst_brcm_pvr_play_operations
            , pst_brcm_pvr_play_operations_init_params_xtv
            )
     )
    {
        return XL_ERROR ;
    }

    if( !pst_brcm_pvr_play_operations->pfn_brcm_pvr_play_open )
    {
        return XL_ERROR ;
    }

#if defined( BRCM_EVENTREPORTING )
    BrcmEventReporting_Register_Enumeration(
        &s_st_brcm_event_reporting_enumeration_map_play_notify
        ) ;
    BrcmEventReporting_Register_Enumeration(
        &s_st_brcm_event_reporting_enumeration_map_live_notify
        ) ;
    BrcmEventReporting_Register_Enumeration(
        &s_st_brcm_event_reporting_enumeration_map_record_notify
        ) ;
    BrcmEventReporting_Register_Enumeration(
        &s_st_brcm_event_reporting_enumeration_map_inject_notify
        ) ;
    BrcmEventReporting_Register_Enumeration(
        &s_st_brcm_event_reporting_enumeration_map_status
        ) ;
#endif /* defined( BRCM_EVENTREPORTING ) */

	BDBG_LEAVE(BrcmXtvLite_OperationsInit_BrcmPvrPlay);

    return XL_OK ;
}

typedef struct BrcmXtvLite_BrcmOperations_s
{
    BrcmLive_Operations_st st_brcm_live_operations ;
    BrcmPvrRecord_Operations_st st_brcm_pvr_record_operations ;
    BrcmPvrPlay_Operations_st st_brcm_pvr_play_operations ;
    BrcmInject_Operations_st st_brcm_inject_operations ;

} BrcmXtvLite_BrcmOperations_st ;

static BrcmXtvLite_BrcmOperations_st sg_st_brcm_xtv_lite_brcm_operations ;

static XL_STATUS BrcmXtvLite_Operations_BrcmLive_Get(
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return XL_ERROR ;
    }

    if( !sg_st_brcm_xtv_lite_brcm_operations.st_brcm_live_operations.h_brcm_live_operations_state )
    {
        BDBG_ERR( ( "%s: not inited!!!", __FUNCTION__ ) ) ;

        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations
        = sg_st_brcm_xtv_lite_brcm_operations.st_brcm_live_operations ;

    return XL_OK ;
}

static XL_STATUS BrcmXtvLite_Operations_BrcmPvrRecord_Get(
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return XL_ERROR ;
    }

    if( !sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_record_operations.h_brcm_pvr_record_operations_state )
    {
        BDBG_ERR( ( "%s: not inited!!!", __FUNCTION__ ) ) ;

        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations
        = sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_record_operations ;

    return XL_OK ;
}

static XL_STATUS BrcmXtvLite_Operations_BrcmPvrPlay_Get(
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return XL_ERROR ;
    }

    if( !sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_play_operations.h_brcm_pvr_play_operations_state )
    {
        BDBG_ERR( ( "%s: not inited!!!", __FUNCTION__ ) ) ;

        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations
        = sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_play_operations ;

    return XL_OK ;
}

static XL_STATUS BrcmXtvLite_Operations_BrcmInject_Get(
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return XL_ERROR ;
    }

    if( !sg_st_brcm_xtv_lite_brcm_operations.st_brcm_inject_operations.h_brcm_inject_operations_state )
    {
        BDBG_MSG( ( "%s: not inited!!!", __FUNCTION__ ) ) ;

        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations
        = sg_st_brcm_xtv_lite_brcm_operations.st_brcm_inject_operations ;

    return XL_OK ;
}

XL_STATUS XL_Term(
    void
    )
{
    if( sg_st_brcm_xtv_lite_brcm_operations.st_brcm_live_operations.pfn_brcm_live_operations_shutdown )
    {
        ( *sg_st_brcm_xtv_lite_brcm_operations.st_brcm_live_operations.pfn_brcm_live_operations_shutdown )(
            &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_live_operations
            ) ;
    }

    if( sg_st_brcm_xtv_lite_brcm_operations.st_brcm_inject_operations.pfn_brcm_inject_operations_shutdown )
    {
        ( *sg_st_brcm_xtv_lite_brcm_operations.st_brcm_inject_operations.pfn_brcm_inject_operations_shutdown )(
            &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_inject_operations
            ) ;
    }

    if( sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_operations_shutdown )
    {
        ( *sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_operations_shutdown )(
            &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_record_operations
            ) ;
    }

    if( sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_operations_shutdown )
    {
        ( *sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_operations_shutdown )(
            &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_play_operations
            ) ;
    }

    BrcmMemory_Set(
        &sg_st_brcm_xtv_lite_brcm_operations
        , 0
        , sizeof( BrcmXtvLite_BrcmOperations_st )
        ) ;

    return XL_OK ;
}

XL_STATUS balvcr_Init(
    void
    )
{
    static unsigned int s_f_inited = 0 ;
    XL_STATUS xl_status ;

	BDBG_ENTER(balvcr_Init);

    /*
    if( XTVFS_SUCCEED != XTVFS_Init( ) )
    {
        return XL_ERROR ;
    }
    */

    /**
     * create the operations data for the Live, Record and Play
     */

    if( !s_f_inited ) 
    {
        BrcmMemory_Set(
            &sg_st_brcm_xtv_lite_brcm_operations
            , 0
            , sizeof( BrcmXtvLite_BrcmOperations_st )
            ) ;

        s_f_inited = 1 ;
    }

    xl_status = XL_OK ;

    if( XL_OK == xl_status )
    {
        xl_status
            = BrcmXtvLite_OperationsInit_BrcmLive(
                &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_live_operations
                ) ;
    }

    if( XL_OK == xl_status )
    {
        xl_status
            = BrcmXtvLite_OperationsInit_BrcmPvrRecord(
                &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_record_operations
                ) ;
    }
	
    if( XL_OK == xl_status )
    {
        xl_status
            = BrcmXtvLite_OperationsInit_BrcmPvrPlay(
                &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_pvr_play_operations
                ) ;
    }
	
    if( XL_OK == xl_status )
    {
        xl_status
            = BrcmXtvLite_OperationsInit_BrcmInject(
                &sg_st_brcm_xtv_lite_brcm_operations.st_brcm_inject_operations
                ) ;
    }
	

    if( XL_OK != xl_status )
    {
        XL_Term( ) ;
    }
	BDBG_LEAVE(balvcr_Init);

    return xl_status ;
}

/**
 * XTV Lite - Live
 */

static unsigned int BrcmLive_PidProcess_XtvLite(
    BrcmXtvLite_PidListProcess_et e_brcm_xtv_lite_pid_list_process
    , const BrcmPid_st *pkst_brcm_pid
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return 0 ;
    }

    if( !pkst_brcm_pid )
    {
        return 0 ;
    }

    if( BrcmXtvLite_PidListProcess_eSet
        == e_brcm_xtv_lite_pid_list_process
      )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.pfn_brcm_live_pid_set )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.h_brcm_live_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else if( BrcmXtvLite_PidListProcess_eClear
             == e_brcm_xtv_lite_pid_list_process
           )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.pfn_brcm_live_pid_clear )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.h_brcm_live_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else
    {
        return 0 ;
    }

    return 1 ;
}

#if BDBG_DEBUG_BUILD
static const char *BrcmAV_DataResolve_Magnum_Type_Name(
    BrcmAV_DataResolve_Magnum_et e_brcm_av_data_resolve_magnum
    )
{
    switch( e_brcm_av_data_resolve_magnum )
    {
        case BrcmAV_DataResolve_Magnum_eInfo_Connections :
            return "Info: Connections" ;

        case BrcmAV_DataResolve_Magnum_eChannel_PCR :
            return "Channel: PCR" ;

        case BrcmAV_DataResolve_Magnum_eChannel_Decoder_Audio :
            return "Channel: Decoder: Audio" ;

        case BrcmAV_DataResolve_Magnum_eChannel_Decoder_Video :
            return "Channel: Decoder: Video" ;

        case BrcmAV_DataResolve_Magnum_eInfo_Audio :
            return "Info: Audio" ;

        case BrcmAV_DataResolve_Magnum_eInfo_Video :
            return "Info: Video" ;

        case BrcmPvr_DataResolve_Magnum_eChannel_Playback :
            return "Channel: Playback" ;

        default:
            break ;
    }

    return "?" ;
}
#endif /* BDBG_DEBUG_BUILD */

static Brcm_Status_et BrcmX_DataResolve_Audio_XtvLite(
    XCONNECTION xconnection
    , BrcmAV_DataResolve_Magnum_st *pst_brcm_av_data_resolve_magnum
    , unsigned long ul_decoder
    , unsigned int f_live
    , unsigned int f_tsm_on
    )
{
    BrcmAV_Handles_Channel_Decoder_Magnum_et
        e_brcm_av_handles_channel_decoder_magnum ;
    BrcmAV_Info_Audio_Magnum_st st_brcm_av_info_audio_magnum ;
    BRAP_DSPCHN_AudioType brap_dspchn_audio_type ;
    unsigned int f_passthru ;
    Brcm_Status_et e_brcm_status ;

    if( !pst_brcm_av_data_resolve_magnum )
    {
        return Brcm_Status_eErrorParam ;
    }

    e_brcm_av_handles_channel_decoder_magnum
        = BrcmAV_Handles_Channel_Decoder_Magnum_eAny ;

    if( BrcmAV_DataResolve_Magnum_eChannel_Decoder_Audio
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Handles_Channel_Decoder_Audio_Magnum_st
            *pst_brcm_av_handles_channel_decoder_audio_magnum ;

        pst_brcm_av_handles_channel_decoder_audio_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_handles_channel_decoder_audio_magnum ;

        e_brcm_av_handles_channel_decoder_magnum
            = pst_brcm_av_handles_channel_decoder_audio_magnum->e_brcm_av_handles_channel_decoder_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_handles_channel_decoder_audio_magnum
            , 0
            , sizeof( BrcmAV_Handles_Channel_Decoder_Audio_Magnum_st )
            ) ;

        pst_brcm_av_handles_channel_decoder_audio_magnum->e_brcm_av_handles_channel_decoder_magnum
            = e_brcm_av_handles_channel_decoder_magnum ;
    }

    if( BrcmAV_DataResolve_Magnum_eInfo_Audio
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Info_Audio_Magnum_st *pst_brcm_av_info_audio_magnum ;

        pst_brcm_av_info_audio_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_info_audio_magnum ;

        e_brcm_av_handles_channel_decoder_magnum
            = pst_brcm_av_info_audio_magnum->e_brcm_av_handles_channel_decoder_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_info_audio_magnum
            , 0
            , sizeof( BrcmAV_Info_Audio_Magnum_st )
            ) ;

        pst_brcm_av_info_audio_magnum->e_brcm_av_handles_channel_decoder_magnum
            = e_brcm_av_handles_channel_decoder_magnum ;

        pst_brcm_av_info_audio_magnum->e_brcm_av_handles_channel_enable_magnum
            = BrcmAV_Handles_Channel_Enable_Magnum_eDisable ;
    }

    BrcmMemory_Set(
        &st_brcm_av_info_audio_magnum
        , 0
        , sizeof( BrcmAV_Info_Audio_Magnum_st )
        ) ;

    st_brcm_av_info_audio_magnum.e_brcm_av_handles_channel_decoder_magnum
        = e_brcm_av_handles_channel_decoder_magnum ;

    brap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eMpeg ;

    f_passthru = 0 ;

    e_brcm_status = Brcm_Status_eOK ;

    if( ( BrcmAV_Handles_Channel_Decoder_Magnum_ePrimary
          == e_brcm_av_handles_channel_decoder_magnum
        )
        || ( BrcmAV_Handles_Channel_Decoder_Magnum_eSecondary
             == e_brcm_av_handles_channel_decoder_magnum
           )
      )
    {
        if( !XL_AudioFormatGet(
                xconnection
                , &st_brcm_av_info_audio_magnum.e_brcm_audio_format
                , &brap_dspchn_audio_type
                )
          )
        {
            e_brcm_status = Brcm_Status_eErrorParam ;
        }

        switch( brap_dspchn_audio_type )
        {
            case BRAP_DSPCHN_AudioType_eAc3 :
                if( BrcmAV_Handles_Channel_Decoder_Magnum_eSecondary
                    == e_brcm_av_handles_channel_decoder_magnum
                  )
                {
                    f_passthru = 1 ;
                    break ;
                }
                /* else drop through to continue processing */

            default :
                break ;
        }
    }

    if( BrcmAV_DataResolve_Magnum_eChannel_Decoder_Audio
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Handles_Channel_Decoder_Audio_Magnum_st
            *pst_brcm_av_handles_channel_decoder_audio_magnum ;

        pst_brcm_av_handles_channel_decoder_audio_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_handles_channel_decoder_audio_magnum ;


		pst_brcm_av_handles_channel_decoder_audio_magnum->ph_brcm_lock_state_brap
			= BCMVcrGetAudioDecoderLock();

        if( ( BrcmAV_Handles_Channel_Decoder_Magnum_ePrimary
              == e_brcm_av_handles_channel_decoder_magnum
            )
            || f_passthru
          )
        {
#if ( HAS_740X )
#if !defined( BRCM_XTV_LITE_AUDIO_DISABLED )
            pst_brcm_av_handles_channel_decoder_audio_magnum->brap_handle
                = GetBRAP( ) ;
            pst_brcm_av_handles_channel_decoder_audio_magnum->brap_channel_handle
                = GetBRAP_Channel(
                    ul_decoder
                    , f_passthru
                    ) ;
#endif /* !defined( BRCM_XTV_LITE_AUDIO_DISABLED ) */
#endif /* HAS_740X */
        }
    }

    if( BrcmAV_DataResolve_Magnum_eInfo_Audio
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Info_Audio_Magnum_st
            *pst_brcm_av_info_audio_magnum ;

        pst_brcm_av_info_audio_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_info_audio_magnum ;

        if( ( BrcmAV_Handles_Channel_Decoder_Magnum_ePrimary
              == e_brcm_av_handles_channel_decoder_magnum
            )
            || f_passthru
          )
        {
            if( Brcm_Status_eError > e_brcm_status )
            {
                if( XL_OK
                    != BrcmXtvLite_AudioParametersSet(
                        GetBRAP_Channel(
                            ul_decoder
                            , f_passthru
                            )
                        , f_passthru
                        , brap_dspchn_audio_type
                        , f_live
                        , BAVC_Timebase_e0 + ul_decoder
                        , &st_brcm_av_info_audio_magnum.brap_dec_audio_params
                        )
                  )
                {
                    e_brcm_status = Brcm_Status_eErrorParam ;
                }
            }

            if( Brcm_Status_eError > e_brcm_status )
            {
                *pst_brcm_av_info_audio_magnum
                    = st_brcm_av_info_audio_magnum ;

                pst_brcm_av_info_audio_magnum->e_brcm_av_handles_channel_enable_magnum
                    = BrcmAV_Handles_Channel_Enable_Magnum_eEnable ;

                pst_brcm_av_info_audio_magnum->f_tsm_on
                    = f_tsm_on && XL_AudioTsmGet( ) ;

                pst_brcm_av_info_audio_magnum->e_brcm_av_info_sync_master_magnum
                    = ( BrcmAV_Info_Sync_Master_Magnum_et )XL_SyncMasterGet( ) ;
            }
        }
        else
        {
            e_brcm_status = Brcm_Status_eErrorParam ;
        }
    }

    return e_brcm_status ;
}

static Brcm_Status_et BrcmX_DataResolve_Video_XtvLite(
    XCONNECTION xconnection
    , BrcmAV_DataResolve_Magnum_st *pst_brcm_av_data_resolve_magnum
    , unsigned long ul_decoder
    , unsigned int f_live
    , unsigned int f_tsm_on
    )
{
    BrcmAV_Handles_Channel_Decoder_Magnum_et
        e_brcm_av_handles_channel_decoder_magnum ;
    BrcmAV_Info_Video_Magnum_st st_brcm_av_info_video_magnum ;
    Brcm_Status_et e_brcm_status ;

    if( !pst_brcm_av_data_resolve_magnum )
    {
        return Brcm_Status_eErrorParam ;
    }

    e_brcm_av_handles_channel_decoder_magnum
        = BrcmAV_Handles_Channel_Decoder_Magnum_eAny ;

    if( BrcmAV_DataResolve_Magnum_eChannel_Decoder_Video
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Handles_Channel_Decoder_Video_Magnum_st
            *pst_brcm_av_handles_channel_decoder_video_magnum ;

        pst_brcm_av_handles_channel_decoder_video_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_handles_channel_decoder_video_magnum ;

        e_brcm_av_handles_channel_decoder_magnum
            = pst_brcm_av_handles_channel_decoder_video_magnum->e_brcm_av_handles_channel_decoder_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_handles_channel_decoder_video_magnum
            , 0
            , sizeof( BrcmAV_Handles_Channel_Decoder_Video_Magnum_st )
            ) ;

        pst_brcm_av_handles_channel_decoder_video_magnum->e_brcm_av_handles_channel_decoder_magnum
            = e_brcm_av_handles_channel_decoder_magnum ;
    }

    if( BrcmAV_DataResolve_Magnum_eInfo_Video
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Info_Video_Magnum_st *pst_brcm_av_info_video_magnum ;

        pst_brcm_av_info_video_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_info_video_magnum ;

        e_brcm_av_handles_channel_decoder_magnum
            = pst_brcm_av_info_video_magnum->e_brcm_av_handles_channel_decoder_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_info_video_magnum
            , 0
            , sizeof( BrcmAV_Info_Video_Magnum_st )
            ) ;

        pst_brcm_av_info_video_magnum->e_brcm_av_handles_channel_decoder_magnum
            = e_brcm_av_handles_channel_decoder_magnum ;

        pst_brcm_av_info_video_magnum->e_brcm_av_handles_channel_enable_magnum
            = BrcmAV_Handles_Channel_Enable_Magnum_eDisable ;
    }

    BrcmMemory_Set(
        &st_brcm_av_info_video_magnum
        , 0
        , sizeof( BrcmAV_Info_Video_Magnum_st )
        ) ;

    st_brcm_av_info_video_magnum.e_brcm_av_handles_channel_decoder_magnum
        = e_brcm_av_handles_channel_decoder_magnum ;

    e_brcm_status = Brcm_Status_eOK ;

    if( ( BrcmAV_Handles_Channel_Decoder_Magnum_ePrimary
          == e_brcm_av_handles_channel_decoder_magnum
        )
        || ( BrcmAV_Handles_Channel_Decoder_Magnum_eSecondary
             == e_brcm_av_handles_channel_decoder_magnum
           )
      )
    {
        if( !XL_VideoFormatGet(
                xconnection
                , &st_brcm_av_info_video_magnum.e_brcm_video_format
                , &st_brcm_av_info_video_magnum.e_brcm_video_resolution
                , &st_brcm_av_info_video_magnum.e_brcm_video_frame_rate
                , &st_brcm_av_info_video_magnum.e_brcm_video_frame_type
                )
          )
        {
            e_brcm_status = Brcm_Status_eErrorParam ;
        }
    }

    if( BrcmAV_DataResolve_Magnum_eChannel_Decoder_Video
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Handles_Channel_Decoder_Video_Magnum_st
            *pst_brcm_av_handles_channel_decoder_video_magnum ;

        pst_brcm_av_handles_channel_decoder_video_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_handles_channel_decoder_video_magnum ;

		pst_brcm_av_handles_channel_decoder_video_magnum->ph_brcm_lock_state_bxvd
			= BCMVcrGetVideoDecoderLock();

        if( BrcmAV_Handles_Channel_Decoder_Magnum_ePrimary
            == e_brcm_av_handles_channel_decoder_magnum
          )
        {
#if ( HAS_740X )
            pst_brcm_av_handles_channel_decoder_video_magnum->bxvd_handle
                = GetBXVD(
                    ul_decoder
                    ) ;
            pst_brcm_av_handles_channel_decoder_video_magnum->bxvd_channel_handle
                = GetBXVD_Channel(
                    ul_decoder
                    ) ;
#endif /* HAS_740X */
        }
    }

    if( BrcmAV_DataResolve_Magnum_eInfo_Video
        == pst_brcm_av_data_resolve_magnum->e_brcm_av_data_resolve_magnum
      )
    {
        BrcmAV_Info_Video_Magnum_st *pst_brcm_av_info_video_magnum ;

        pst_brcm_av_info_video_magnum
            = &pst_brcm_av_data_resolve_magnum->u_brcm_av_data_resolve_magnum.st_brcm_av_info_video_magnum ;

        if( BrcmAV_Handles_Channel_Decoder_Magnum_ePrimary
            == e_brcm_av_handles_channel_decoder_magnum
          )
        {
            if( Brcm_Status_eError > e_brcm_status )
            {
                *pst_brcm_av_info_video_magnum
                    = st_brcm_av_info_video_magnum ;

                pst_brcm_av_info_video_magnum->e_brcm_av_handles_channel_enable_magnum
                    = BrcmAV_Handles_Channel_Enable_Magnum_eEnable ;

                pst_brcm_av_info_video_magnum->f_tsm_on
                    = f_tsm_on && XL_VideoTsmGet( ) ;

                pst_brcm_av_info_video_magnum->f_display_last_frame_on_stop
                    = 0 /* f_live */ ;

                pst_brcm_av_info_video_magnum->e_brcm_av_info_sync_master_magnum
                    = ( BrcmAV_Info_Sync_Master_Magnum_et )XL_SyncMasterGet( ) ;

                pst_brcm_av_info_video_magnum->ul_sd_hd_crossover_bit_rate_per_second
                    = BRCM_XTV_LITE_SD_HD_CROSSOVER_BIT_RATE_PER_SECOND_C ;

                pst_brcm_av_info_video_magnum->st_brcm_av_info_video_rate_magnum_sd.ul_descrambling_key_period_seconds
                    = BRCM_XTV_LITE_SD_DESCRAMBLING_KEY_PERIOD_SECONDS_C ;
                pst_brcm_av_info_video_magnum->st_brcm_av_info_video_rate_magnum_sd.ul_average_gops_per_second
                    = BRCM_XTV_LITE_SD_AVG_GOPS_PER_SECOND_C ;
                pst_brcm_av_info_video_magnum->st_brcm_av_info_video_rate_magnum_sd.ul_peak_bit_rate_per_second
                    = BRCM_XTV_LITE_SD_PEAK_BIT_RATE_PER_SECOND_C ;

                pst_brcm_av_info_video_magnum->st_brcm_av_info_video_rate_magnum_hd.ul_descrambling_key_period_seconds
                    = BRCM_XTV_LITE_HD_DESCRAMBLING_KEY_PERIOD_SECONDS_C ;
                pst_brcm_av_info_video_magnum->st_brcm_av_info_video_rate_magnum_hd.ul_average_gops_per_second
                    = BRCM_XTV_LITE_HD_AVG_GOPS_PER_SECOND_C ;
                pst_brcm_av_info_video_magnum->st_brcm_av_info_video_rate_magnum_hd.ul_peak_bit_rate_per_second
                    = BRCM_XTV_LITE_HD_PEAK_BIT_RATE_PER_SECOND_C ;
            }
        }
        else
        {
            e_brcm_status = Brcm_Status_eErrorParam ;
        }
    }

    return e_brcm_status ;
}

static BrcmLive_Status_et BrcmLive_DataResolve_XtvLite(
    XCONNECTION xconnection
    , BrcmLive_DataResolve_Xtv_st *pst_brcm_live_data_resolve_xtv
    , BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmLive_DataResolve_Magnum_st *pst_brcm_live_data_resolve_magnum ;
    BrcmLive_Status_et e_brcm_live_status ;

    if( BrcmLive_DataResolve_Xtv_eDriver
        != pst_brcm_live_data_resolve_xtv->e_brcm_live_data_resolve_xtv
      )
    {
        return BrcmLive_Status_eErrorParam ;
    }

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_FindReadOnly(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return BrcmLive_Status_eErrorParam ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    pst_brcm_live_data_resolve_magnum
        = ( BrcmLive_DataResolve_Magnum_st * )pst_brcm_live_data_resolve_xtv->u_brcm_live_data_resolve_xtv.h_brcm_live_data_resolve_driver ;

    BDBG_MSG( ( "%s(xconn:0x%08x, type:%s)"
              , __FUNCTION__
              , xconnection
              , BrcmAV_DataResolve_Magnum_Type_Name(
                  pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
                  )
              ) ) ;

    if( BrcmLive_DataResolve_Magnum_eInfo_Connections
        == pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
      )
    {
        BrcmAV_Info_Connections_Magnum_st *pst_brcm_av_info_connections_magnum ;

        pst_brcm_av_info_connections_magnum
            = &pst_brcm_live_data_resolve_magnum->u_brcm_live_data_resolve_magnum.st_brcm_av_info_connections_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_info_connections_magnum
            , 0
            , sizeof( BrcmAV_Info_Connections_Magnum_st )
            ) ;

        pst_brcm_av_info_connections_magnum->ul_producer_device
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_tuner ;
        pst_brcm_av_info_connections_magnum->ul_consumer_device
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ;

        if( XL_OK
            != BrcmXtvLite_GetParserBandFromDemux(
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
                , &pst_brcm_av_info_connections_magnum->ul_parser_band_audio
                )
          )
        {
            e_brcm_live_status = BrcmLive_Status_eError ;
        }
        else
        {
            pst_brcm_av_info_connections_magnum->ul_parser_band_video
                = pst_brcm_av_info_connections_magnum->ul_parser_band_audio ;

            BDBG_MSG( ( "%s(0x%08x, %s) prod=%d cons=%d audiopb=%d videopb=%d"
                      , __FUNCTION__
                      , xconnection
                      , BrcmAV_DataResolve_Magnum_Type_Name(
                          pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
                          )
                      , pst_brcm_av_info_connections_magnum->ul_producer_device
                      , pst_brcm_av_info_connections_magnum->ul_consumer_device
                      , pst_brcm_av_info_connections_magnum->ul_parser_band_audio
                      , pst_brcm_av_info_connections_magnum->ul_parser_band_video
                      ) ) ;

            e_brcm_live_status = BrcmLive_Status_eOK ;
        }
    }
    else if( BrcmLive_DataResolve_Magnum_eChannel_PCR
             == pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
           )
    {
        BrcmAV_Handles_Channel_PCR_Magnum_st
            *pst_brcm_av_handles_channel_pcr_magnum ;

        pst_brcm_av_handles_channel_pcr_magnum
            = &pst_brcm_live_data_resolve_magnum->u_brcm_live_data_resolve_magnum.st_brcm_av_handles_channel_pcr_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_handles_channel_pcr_magnum
            , 0
            , sizeof( BrcmAV_Handles_Channel_PCR_Magnum_st )
            ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_offset_handle
            = GetBXPT_PcrOffset( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_handle
            = GetBXPT_PCR( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bpcrlib_channel
            = GetBPCRlib_Channel( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        BDBG_MSG( ( "%s(0x%08x, %s) pcrlibchan=0x%.8lx pcroffset=0x%.8lx (decoder %d)"
                  , __FUNCTION__
                  , xconnection
                  , BrcmAV_DataResolve_Magnum_Type_Name(
                      pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
                      )
                  , pst_brcm_av_handles_channel_pcr_magnum->bpcrlib_channel
                  , pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_offset_handle
                  , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                  ) ) ;

        e_brcm_live_status = BrcmLive_Status_eOK ;
    }
    else if( BRCM_AV_DATA_RESOLVE_MAGNUM_SPECIFIER_AUDIO_C
             & pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
           )
    {
        e_brcm_live_status
            = BrcmX_DataResolve_Audio_XtvLite(
                xconnection
                , ( BrcmAV_DataResolve_Magnum_st * )pst_brcm_live_data_resolve_magnum
                , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                , 1 /* f_live */
                , 1 /* f_tsm_on */
                ) ;
    }
    else if( BRCM_AV_DATA_RESOLVE_MAGNUM_SPECIFIER_VIDEO_C
             & pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum
           )
    {
        e_brcm_live_status
            = BrcmX_DataResolve_Video_XtvLite(
                xconnection
                , ( BrcmAV_DataResolve_Magnum_st * )pst_brcm_live_data_resolve_magnum
                , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                , 1 /* f_live */
                , 1 /* f_tsm_on */
                ) ;
    }
    else
    {
        BDBG_ERR( ( "%s: Unrecognised 0x%x", __FUNCTION__, pst_brcm_live_data_resolve_magnum->e_brcm_live_data_resolve_magnum ) ) ;

        e_brcm_live_status = BrcmLive_Status_eErrorParam ;
    }

    BrcmXtvLite_State_X_Unlock( xconnection, e_brcm_xtv_lite_state_type ) ;

    return e_brcm_live_status ;
}

/* safe to have state as notified during operation when still locked? */
static BrcmLive_Status_et BrcmLive_StatusNotify_XtvLite(
    BrcmLive_InstanceState_ht h_brcm_live_instance_state
    , BrcmLive_NotifyingFunction_et e_brcm_live_notifying_function
    , BrcmLive_Status_et e_brcm_live_status
    , void *pv_brcm_live_status_data
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    , XCONNECTION xconnection
    )
{
    /* TBD: do something else with error code and additional data? */

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, e_brcm_live_notifying_function ) ) ;

    ( void )xconnection ;

    if( !pst_brcm_xtv_lite_state_connection )
    {
        return BrcmLive_Status_eError ;
    }

    if( BrcmLive_NotifyingFunction_eOpen == e_brcm_live_notifying_function )
    {
        if( ( 0 != pv_brcm_live_status_data )
            && ( BrcmLive_Status_eError > e_brcm_live_status )
          )
        {
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.h_brcm_live_instance_state
                = pv_brcm_live_status_data ;
        }
    }
    else if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.h_brcm_live_instance_state
             != h_brcm_live_instance_state
           )
    {
        return BrcmLive_Status_eErrorParam ;
    }

#if defined( BRCM_EVENTREPORTING )
{
    uint32_t ui32_ms ;
    char z_buffer[ 128 ] ;

    BKNI_GetTime( &ui32_ms ) ;

    BKNI_Snprintf(
        z_buffer
        , sizeof( z_buffer )
        , "(xtvlite_live (ts #%x#) (xcon #%x#) (func #%x#) (status #%x#))"
        , ui32_ms
        , xconnection
        , e_brcm_live_notifying_function
        , e_brcm_live_status
        ) ;

    SimpleEventReportString( z_buffer ) ;
}
#endif /* defined( BRCM_EVENTREPORTING ) */

    switch( e_brcm_live_notifying_function )
    {
        case BrcmLive_NotifyingFunction_eOpen :
        case BrcmLive_NotifyingFunction_eClose :
        case BrcmLive_NotifyingFunction_eStart :
        case BrcmLive_NotifyingFunction_eStop :
        case BrcmLive_NotifyingFunction_eFlush :
            if( e_brcm_live_notifying_function
                == ( e_brcm_live_notifying_function
                     & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                   )
              )
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    &= ~( BRCM_XTV_LITE_STATUS_WAIT
                          | ( unsigned int )e_brcm_live_notifying_function
                        ) ;

                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.e_brcm_live_status
                    = e_brcm_live_status ;

                BrcmEvent_Set(
                    pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                    ) ;
            }
            break ;

        default :
            return BrcmLive_Status_eErrorParam ;
    }

    return BrcmLive_Status_eOK ;
}

XL_STATUS balvcr_LiveOpen(
    XCONNECTION xconnection
    , XULONG ul_tuner
    , XULONG ul_decoder
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
    )
{
    unsigned long ul_input_band ;
    unsigned long ul_parser_band ;
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    unsigned long ul_sizeof_custom ;
    unsigned long ul_id ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_STATUS xl_status ;
    BrcmLive_OpenParams_st st_brcm_live_open_params ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eOpen ) ) ;

    if( XL_OK
        != BrcmXtvLite_GetInputBandFromTuner( ul_tuner, &ul_input_band )
      )
    {
        return XL_ERROR ;
    }

    if( XL_OK
        != BrcmXtvLite_GetParserBandFromDemux( ul_demux, &ul_parser_band )
      )
    {
        return XL_ERROR ;
    }

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eLive ;
    ul_sizeof_custom = 0 ;
    ul_id = ul_demux ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Create(
                 xconnection
                 , ul_id
                 , ( const char * )0
                 , ul_sizeof_custom
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eError
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* this XCONNECTION has previously been opened */
        xl_status
            = BrcmXtvLite_PidListProcess_Validate(
                &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                , us_num_pid_list
                , xl_pid_list
                ) ;

        /* is this still an error, should it be closed before open again? */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return xl_status ;
    }

    xl_status
        = BrcmXtvLite_Operations_BrcmLive_Get(
            pst_brcm_xtv_lite_state_connection
            ) ;
    if( XL_OK != xl_status )
    {
        return xl_status ;
    }

    XL_TuneExecute( xconnection ) ;

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_tuner
        = ul_tuner ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
        = ul_decoder ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
        = ul_demux ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created
        = 0 ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created
        = 0 ;

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        |= BrcmXtvLite_Status_eNotifyOpen ;

    BrcmMemory_Set(
        &st_brcm_live_open_params
        , 0
        , sizeof( BrcmLive_OpenParams_st )
        ) ;

    st_brcm_live_open_params.pfn_brcm_live_data_resolve
        = ( BrcmLive_DataResolve_ft )&BrcmLive_DataResolve_XtvLite ;
    st_brcm_live_open_params.pv_brcm_live_data_resolve_state
        = ( void * )e_brcm_xtv_lite_state_type ;

    st_brcm_live_open_params.pfn_brcm_live_status_notify
        = ( BrcmLive_StatusNotify_ft )&BrcmLive_StatusNotify_XtvLite ;
    st_brcm_live_open_params.pv_brcm_live_status_notify_state
        = pst_brcm_xtv_lite_state_connection ;

    if( BrcmLive_Status_eError
        <= ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.pfn_brcm_live_open )(
                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.h_brcm_live_operations_state
                , ( void * )xconnection
                , &st_brcm_live_open_params
                )
     )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( BrcmLive_Status_eError
        <= BrcmXtvLite_WaitForNotification(
               pst_brcm_xtv_lite_state_connection
               )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( XL_OK
        != BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , us_num_pid_list
            , xl_pid_list
            , &BrcmLive_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        balvcr_LiveClose( xconnection ) ;

        return XL_ERROR ;
    }

    if( XL_OK
        != XL_CaOpenExecute(
            xconnection
            , ul_input_band
            , ul_parser_band
            , XL_PathType_Live
            )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        balvcr_LiveClose( xconnection ) ;

        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        = BrcmXtvLite_Status_eReady ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

XL_STATUS balvcr_LiveClose(
    XCONNECTION xconnection
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eClose ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eLive ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eStarted
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* relinquish control of the state */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        if( XL_OK != balvcr_LiveStop( xconnection ) )
        {
            return XL_ERROR ;
        }

        /* restart to get a correct state (of affairs) */
        return balvcr_LiveClose( xconnection ) ;
    }

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.h_brcm_live_operations_state )
        {
            if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.h_brcm_live_instance_state
                && pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.pfn_brcm_live_close
              )
            {
                BrcmXtvLite_PidListProcess_ClearAll(
                    &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                    , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                    , &BrcmLive_PidProcess_XtvLite
                    , pst_brcm_xtv_lite_state_connection
                    ) ;

                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    |= BrcmXtvLite_Status_eNotifyClose ;

                ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.st_brcm_live_operations.pfn_brcm_live_close )(
                    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_live.h_brcm_live_instance_state
                    , BrcmLive_Close_eDirect
                    ) ;

                if( BrcmLive_Status_eError
                    <= BrcmXtvLite_WaitForNotification(
                           pst_brcm_xtv_lite_state_connection
                           )
                  )
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        |= BrcmXtvLite_Status_eError ;
                }
                else
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        = BrcmXtvLite_Status_eUninited ;
                }
            }
            else
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    = BrcmXtvLite_Status_eUninited ;
            }
        }
        else
        {
            pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                = BrcmXtvLite_Status_eUninited ;
        }
    }

    XL_CaCloseExecute( xconnection, XL_PathType_Live ) ;

    BrcmXtvLite_State_X_UnlockAndDestroy(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

XL_STATUS XL_LiveAudioStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eLive
            , BrcmLive_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eAudioReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eAudioStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmLive_Operations_st
                , pfn_brcm_live_audio_start
                )
            , ( void * )BrcmLive_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmLive_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    return xl_status ;
}

XL_STATUS XL_LiveAudioStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eLive
            , BrcmLive_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eAudioStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eAudioReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmLive_Operations_st
                , pfn_brcm_live_audio_stop
                )
            , ( void * )BrcmLive_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmLive_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    return xl_status ;
}

XL_STATUS XL_LiveVideoStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eLive
            , BrcmLive_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eVideoReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eVideoStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmLive_Operations_st
                , pfn_brcm_live_video_start
                )
            , ( void * )BrcmLive_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmLive_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    return xl_status ;
}

XL_STATUS XL_LiveVideoStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eLive
            , BrcmLive_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eVideoStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eVideoReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmLive_Operations_st
                , pfn_brcm_live_video_stop
                )
            , ( void * )BrcmLive_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmLive_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    return xl_status ;
}

#if BDBG_DEBUG_BUILD
unsigned int gf_xtvlite_start_video_before_audio ;
#endif /* BDBG_DEBUG_BUILD */

XL_STATUS balvcr_LiveStart(
    XCONNECTION xconnection
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    unsigned int f_audio ;
    unsigned int f_video ;
    unsigned int ui ;
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eStart ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eLive ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    /* assume by default that there is neither audio nor video */
    f_audio = 0 ;
    f_video = 0 ;

    for( ui = 0 ;
         ui < pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list ;
         ui += 1
       )
    {
        switch( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list[ ui ].e_brcm_pid_type )
        {
            case BrcmPid_Type_eAudio :
                if( 0
                    != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list[ ui ].us_pid
                  )
                {
                    f_audio = 1 ;
                }
                break ;

            case BrcmPid_Type_eVideo :
                if( 0
                    != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list[ ui ].us_pid
                  )
                {
                    f_video = 1 ;
                }
                break ;

            default :
                break ;
        }
    }

    BrcmXtvLite_State_X_Unlock( xconnection, e_brcm_xtv_lite_state_type ) ;

    if( !f_audio && !f_video )
    {
        /* no audio and no video, nothing to do */
        return XL_ERROR ;
    }

#if BDBG_DEBUG_BUILD
    if( f_audio && f_video && gf_xtvlite_start_video_before_audio )
    {
        xl_status = XL_LiveVideoStart( xconnection ) ;

        if( XL_OK != xl_status )
        {
            return xl_status ;
        }

        return XL_LiveAudioStart( xconnection ) ;
    }
#endif /* BDBG_DEBUG_BUILD */

    if( f_audio && !f_video )
    {
        /* audio only */
        return XL_LiveAudioStart( xconnection ) ;
    }

    if( !f_audio && f_video )
    {
        /* video only */
        return XL_LiveVideoStart( xconnection ) ;
    }

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eLive
            , BrcmLive_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmLive_Operations_st
                , pfn_brcm_live_start
                )
            , ( void * )BrcmLive_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmLive_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS balvcr_LiveStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmLive_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eLive
            , BrcmLive_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmLive_Operations_st
                , pfn_brcm_live_stop
                )
            , ( void * )BrcmLive_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmLive_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_LivePidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s(0x%08x: 0x%x;%d)", __FUNCTION__, xconnection, ui_pid, xl_pid_type ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_eLive )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_eLive
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmLive_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , BrcmXtvLite_State_Type_eLive
        ) ;

    return xl_status ;
}

XL_STATUS XL_LivePidClear(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s(0x%08x: 0x%x;%d)", __FUNCTION__, xconnection, ui_pid, xl_pid_type ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_eLive )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_eLive
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Clear(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmLive_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , BrcmXtvLite_State_Type_eLive
        ) ;

    return xl_status ;
}

XCONNECTION XL_LiveXconnection(
    BrcmVideo_Format_et e_brcm_video_format
    , BrcmVideo_Resolution_et e_brcm_video_resolution
    , BrcmAudio_Format_et e_brcm_audio_format
    , unsigned int ui_band_input
    , unsigned int ui_decoder
    , unsigned int ui_band_parser
    )
{
    XCONNECTION xconnection ;

    xconnection = 0 ;
    xconnection += XCONNECTION_CLASS_SET( XCONNECTION_CLASS_INTERNAL ) ;
    xconnection += XCONNECTION_BAND_INPUT_SET( ui_band_input ) ;
    xconnection += XCONNECTION_DECODER_SET( ui_decoder ) ;
    xconnection += XCONNECTION_BAND_PARSER_SET( ui_band_parser ) ;
    xconnection += XCONNECTION_VIDEO_ENCODING_SET( e_brcm_video_format ) ;
    xconnection += XCONNECTION_VIDEO_RESOLUTION_SET(
                    e_brcm_video_resolution
                    ) ;
    xconnection += XCONNECTION_AUDIO_ENCODING_SET( e_brcm_audio_format ) ;

    return xconnection ;
}

/**
 * XTV Lite - Inject
 */

static unsigned int BrcmInject_PidProcess_XtvLite(
    BrcmXtvLite_PidListProcess_et e_brcm_xtv_lite_pid_list_process
    , const BrcmPid_st *pkst_brcm_pid
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return 0 ;
    }

    if( !pkst_brcm_pid )
    {
        return 0 ;
    }

    if( BrcmXtvLite_PidListProcess_eSet
        == e_brcm_xtv_lite_pid_list_process
        )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.pfn_brcm_inject_pid_set )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.h_brcm_inject_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else if( BrcmXtvLite_PidListProcess_eClear
             == e_brcm_xtv_lite_pid_list_process
             )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.pfn_brcm_inject_pid_clear )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.h_brcm_inject_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else
    {
        return 0 ;
    }

    return 1 ;
}

static BrcmInject_Status_et BrcmInject_DataResolve_XtvLite(
    XCONNECTION xconnection
    , BrcmInject_DataResolve_Xtv_st *pst_brcm_inject_data_resolve_xtv
    , BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmInject_DataResolve_Magnum_st *pst_brcm_inject_data_resolve_magnum ;
    unsigned int ui_channel_playback_count ;
    unsigned long ul_channel_playback ;
    unsigned long ul_channel_playback_video ;
    BrcmInject_Status_et e_brcm_inject_status ;

    if( BrcmInject_DataResolve_Xtv_eDriver
        != pst_brcm_inject_data_resolve_xtv->e_brcm_inject_data_resolve_xtv
      )
    {
        return BrcmInject_Status_eErrorParam ;
    }

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_FindReadOnly(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return BrcmInject_Status_eErrorParam ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    pst_brcm_inject_data_resolve_magnum
        = ( BrcmInject_DataResolve_Magnum_st * )pst_brcm_inject_data_resolve_xtv->u_brcm_inject_data_resolve_xtv.h_brcm_inject_data_resolve_driver ;

    BXPT_Playback_GetTotalChannels(
        GetBXPT( )
        , &ui_channel_playback_count
        ) ;

    ul_channel_playback = 0 ;
    ul_channel_playback_video = 0 ;

    e_brcm_inject_status = BrcmInject_Status_eOK ;

    if( XL_OK
        != BrcmXtvLite_GetPlaybackChannelFromDemux(
            pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
            , &ul_channel_playback
            )
      )
    {
        e_brcm_inject_status = BrcmInject_Status_eError ;
    }
    else
    {
        /* if Started (both audio and video) use same Playback */
        unsigned int f_playback_av ;

        ul_channel_playback_video = ul_channel_playback ;

        f_playback_av = XCONNECTION_CUSTOM_FLAG_GET( xconnection ) ;

        if( ( !f_playback_av )
            && ( BrcmXtvLite_Status_eStarted
                 != ( BrcmXtvLite_Status_eStarted
                      & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    )
               )
          )
        {
            if( ( ul_channel_playback + 1 )
                == BXPT_PB_PARSER( ui_channel_playback_count )
              )
            {
                ul_channel_playback_video = ul_channel_playback - 1 ;
            }
            else
            {
                ul_channel_playback_video = ul_channel_playback + 1 ;
            }
        }
    }

    BDBG_MSG( ( "%s(x:0x%08x, %s, a:0x%x, v:0x%x)"
              , __FUNCTION__
              , xconnection
              , BrcmAV_DataResolve_Magnum_Type_Name(
                  pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum
                  )
              , ul_channel_playback
              , ul_channel_playback_video
              ) ) ;

    if( BrcmInject_DataResolve_Magnum_eInfo_Connections
        == pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum
      )
    {
        BrcmAV_Info_Connections_Magnum_st *pst_brcm_av_info_connections_magnum ;

        pst_brcm_av_info_connections_magnum
            = &pst_brcm_inject_data_resolve_magnum->u_brcm_inject_data_resolve_magnum.st_brcm_av_info_connections_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_info_connections_magnum
            , 0
            , sizeof( BrcmAV_Info_Connections_Magnum_st )
            ) ;

        pst_brcm_av_info_connections_magnum->ul_producer_device
            = 0 ;
        pst_brcm_av_info_connections_magnum->ul_consumer_device
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ;
        pst_brcm_av_info_connections_magnum->ul_parser_band_audio
            = ul_channel_playback ;
        pst_brcm_av_info_connections_magnum->ul_parser_band_video
            = ul_channel_playback_video ;
    }
    else if( BrcmInject_DataResolve_Magnum_eChannel_Playback
             == pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum
             )
    {
        BrcmPvr_Handles_Channel_Playback_Magnum_st
            *pst_brcm_pvr_handles_channel_playback_magnum ;

        pst_brcm_pvr_handles_channel_playback_magnum
            = &( ( BrcmInject_DataResolve_Magnum_st * )pst_brcm_inject_data_resolve_magnum )->u_brcm_inject_data_resolve_magnum.st_brcm_pvr_handles_channel_playback_magnum ;

        if( ( BrcmPvr_Handles_Channel_Playback_Magnum_eAudio
              == pst_brcm_pvr_handles_channel_playback_magnum->e_brcm_pvr_handles_channel_playback_magnum
            )
            || ( BrcmPvr_Handles_Channel_Playback_Magnum_eVideo
                 == pst_brcm_pvr_handles_channel_playback_magnum->e_brcm_pvr_handles_channel_playback_magnum
               )
          )
        {
            if( BrcmPvr_Handles_Channel_Playback_Magnum_eVideo
                == pst_brcm_pvr_handles_channel_playback_magnum->e_brcm_pvr_handles_channel_playback_magnum
              )
            {
                ul_channel_playback = ul_channel_playback_video ;
            }

            pst_brcm_pvr_handles_channel_playback_magnum->bxpt_playback_handle
                = GetBXPT_Playback( ul_channel_playback ) ;
            pst_brcm_pvr_handles_channel_playback_magnum->ph_brcm_lock_state_bxpt_playback
                = 0 ;
            pst_brcm_pvr_handles_channel_playback_magnum->ul_parser_band_bxpt_playback
                = ul_channel_playback ;
        }
        else
        {
            e_brcm_inject_status = BrcmInject_Status_eErrorParam ;
        }
    }
    else if( BrcmInject_DataResolve_Magnum_eChannel_PCR
             == pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum
           )
    {
        BrcmAV_Handles_Channel_PCR_Magnum_st
            *pst_brcm_av_handles_channel_pcr_magnum ;

        pst_brcm_av_handles_channel_pcr_magnum
            = &pst_brcm_inject_data_resolve_magnum->u_brcm_inject_data_resolve_magnum.st_brcm_av_handles_channel_pcr_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_handles_channel_pcr_magnum
            , 0
            , sizeof( BrcmAV_Handles_Channel_PCR_Magnum_st )
            ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_offset_handle
            = GetBXPT_PcrOffset( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_handle
            = GetBXPT_PCR( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bpcrlib_channel
            = GetBPCRlib_Channel( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;
    }
    else if( BRCM_AV_DATA_RESOLVE_MAGNUM_SPECIFIER_AUDIO_C
             & pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum
           )
    {
        e_brcm_inject_status
            = BrcmX_DataResolve_Audio_XtvLite(
                xconnection
                , ( BrcmAV_DataResolve_Magnum_st * )pst_brcm_inject_data_resolve_magnum
                , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                , 0 /* f_live */
                , 0 /* f_tsm_on */
                ) ;
    }
    else if( BRCM_AV_DATA_RESOLVE_MAGNUM_SPECIFIER_VIDEO_C
             & pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum
           )
    {
        e_brcm_inject_status
            = BrcmX_DataResolve_Video_XtvLite(
                xconnection
                , ( BrcmAV_DataResolve_Magnum_st * )pst_brcm_inject_data_resolve_magnum
                , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                , 0 /* f_live */
                , 0 /* f_tsm_on */
                ) ;
    }
    else
    {
        BDBG_MSG( ( "%s: Unrecognised 0x%x", __FUNCTION__, pst_brcm_inject_data_resolve_magnum->e_brcm_inject_data_resolve_magnum ) ) ;

        e_brcm_inject_status = BrcmInject_Status_eErrorParam ;
    }

    BrcmXtvLite_State_X_Unlock( xconnection, e_brcm_xtv_lite_state_type ) ;

    return e_brcm_inject_status ;
}

/* safe to have state as notified during operation when still locked? */
static BrcmInject_Status_et BrcmInject_StatusNotify_XtvLite(
    BrcmInject_InstanceState_ht h_brcm_inject_instance_state,
    BrcmInject_NotifyingFunction_et e_brcm_inject_notifying_function,
    BrcmInject_Status_et e_brcm_inject_status,
    void *pv_brcm_inject_status_data,
	BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection,
	XCONNECTION xconnection
    )
{
	/* TBD: do something else with error code and additional data? */

	BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, e_brcm_inject_notifying_function ) ) ;

	( void )xconnection ;

	if( !pst_brcm_xtv_lite_state_connection )
	{
		return BrcmInject_Status_eError ;
	}

	if( BrcmInject_NotifyingFunction_eOpen
        == e_brcm_inject_notifying_function
      )
	{
		if( ( 0 != pv_brcm_inject_status_data )
			&& ( BrcmInject_Status_eError > e_brcm_inject_status )
		  )
		{
			pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.h_brcm_inject_instance_state
				= pv_brcm_inject_status_data ;
		}
	}
	else if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.h_brcm_inject_instance_state
			 != h_brcm_inject_instance_state
		   )
	{
		return BrcmInject_Status_eErrorParam ;
	}

#if defined( BRCM_EVENTREPORTING )
{
    uint32_t ui32_ms ;
    char z_buffer[ 128 ] ;

    BKNI_GetTime( &ui32_ms ) ;

    BKNI_Snprintf(
        z_buffer
        , sizeof( z_buffer )
        , "(xtvlite_inject (ts #%x#) (xcon #%x#) (func #%x#) (status #%x#))"
        , ui32_ms
        , xconnection
        , e_brcm_inject_notifying_function
        , e_brcm_inject_status
        ) ;

    SimpleEventReportString( z_buffer ) ;
}
#endif /* defined( BRCM_EVENTREPORTING ) */

	switch( e_brcm_inject_notifying_function )
	{
		case BrcmInject_NotifyingFunction_eOpen :
		case BrcmInject_NotifyingFunction_eClose :
		case BrcmInject_NotifyingFunction_eStart :
		case BrcmInject_NotifyingFunction_eStop :
        case BrcmInject_NotifyingFunction_eFlush :
        case BrcmInject_NotifyingFunction_eSpeedSet :
		case BrcmInject_NotifyingFunction_eInject :
			if( e_brcm_inject_notifying_function
				== ( e_brcm_inject_notifying_function
					 & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
				   )
			  )
			{
				pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
					&= ~( BRCM_XTV_LITE_STATUS_WAIT
						  | ( unsigned int )e_brcm_inject_notifying_function
						) ;

				pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.e_brcm_inject_status
					= e_brcm_inject_status ;

				BrcmEvent_Set(
					pst_brcm_xtv_lite_state_connection->h_brcm_event_state
					) ;
			}
			break ;

		default :
			return BrcmInject_Status_eErrorParam ;
	}

    return BrcmInject_Status_eOK ;
}

static BrcmInject_Status_et BrcmInject_DescriptorsComplete_XtvLite(
    BrcmInject_InstanceState_ht h_brcm_inject_instance_state
    , const void *pkv_buffer
    , unsigned long ul_buffer_length
    , unsigned int f_free_buffer
    , void *pv_instance_id
    )
{
	BDBG_MSG( ( "%s", __FUNCTION__ ) ) ;

    if( f_free_buffer )
    {
        BMEM_Free(
             GetBMEM( )
             , ( char * )pkv_buffer
             ) ;
    }

    return BrcmInject_Status_eOK ;
}

XL_STATUS XL_InjectOpen(
    XCONNECTION xconnection
    , XULONG ul_tuner
    , XULONG ul_decoder
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
    )
{
    unsigned long ul_channel_playback ;
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    unsigned long ul_sizeof_custom ;
    unsigned long ul_id ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_STATUS xl_status ;
    BrcmInject_OpenParams_st st_brcm_inject_open_params ;
    BrcmInject_Descriptor_st st_brcm_inject_descriptor ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eOpen ) ) ;

    if( XL_OK
        != BrcmXtvLite_GetPlaybackChannelFromDemux(
            ul_demux
            , &ul_channel_playback
            )
      )
    {
        return XL_ERROR ;
    }

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eInject ;
    ul_sizeof_custom = 0 ;
    ul_id = ul_demux ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Create(
                 xconnection
                 , ul_id
                 , ( const char * )0
                 , ul_sizeof_custom
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eError
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    xl_status
        = BrcmXtvLite_Operations_BrcmInject_Get(
            pst_brcm_xtv_lite_state_connection
            ) ;

    if( XL_OK != xl_status )
    {
        return xl_status ;
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
        = ul_decoder ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
        = ul_demux ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created
        = 0 ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created
        = 0 ;

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        |= BrcmXtvLite_Status_eNotifyOpen ;

    BrcmMemory_Set(
        &st_brcm_inject_open_params
        , 0
        , sizeof( BrcmInject_OpenParams_st )
        ) ;

    st_brcm_inject_open_params.pfn_brcm_inject_data_resolve
        = ( BrcmInject_DataResolve_ft )&BrcmInject_DataResolve_XtvLite ;
    st_brcm_inject_open_params.pv_brcm_inject_data_resolve_state
        = ( void * )e_brcm_xtv_lite_state_type ;

    st_brcm_inject_open_params.pfn_brcm_inject_status_notify
        = ( BrcmInject_StatusNotify_ft )&BrcmInject_StatusNotify_XtvLite ;
    st_brcm_inject_open_params.pv_brcm_inject_status_notify_state
        = pst_brcm_xtv_lite_state_connection ;

    st_brcm_inject_descriptor.ul_descriptor_count = 10 ;
    st_brcm_inject_descriptor.pfn_brcm_inject_descriptors_complete
        = ( BrcmInject_DescriptorsComplete_ft )&BrcmInject_DescriptorsComplete_XtvLite ;
    st_brcm_inject_descriptor.pv_brcm_inject_descriptors_complete_state
        = 0 ;

	st_brcm_inject_open_params.pst_brcm_inject_descriptor
        = &st_brcm_inject_descriptor ;

    if( BrcmInject_Status_eError
        <= ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.pfn_brcm_inject_open )(
                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.h_brcm_inject_operations_state
                , ( void * )xconnection
                , &st_brcm_inject_open_params
                )
     )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }


    if( BrcmInject_Status_eError
        <= BrcmXtvLite_WaitForNotification(
               pst_brcm_xtv_lite_state_connection
               )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }


    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        = BrcmXtvLite_Status_eReady ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

XL_STATUS XL_InjectPidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eInject ;

    if( 0
        == ( pst_brcm_xtv_lite_state
              = BrcmXtvLite_State_X_Find(
                  xconnection
                  , e_brcm_xtv_lite_state_type
                  )
             )
        )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmInject_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return xl_status ;
}

XL_STATUS XL_InjectPidClear(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eInject ;

    if( 0
        == ( pst_brcm_xtv_lite_state
              = BrcmXtvLite_State_X_Find(
                  xconnection
                  , e_brcm_xtv_lite_state_type
                  )
             )
        )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Clear(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmInject_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return xl_status ;
}

XL_STATUS XL_InjectStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_stop
                )
            , ( void * )BrcmInject_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectFlush(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eFlush ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eFlush
            , BrcmXtvLite_Status_eStarted
            , BrcmXtvLite_Status_eNotifyFlush
            , BrcmXtvLite_Status_eReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_flush
                )
            , 0
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectClose(
    XCONNECTION xconnection
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eClose ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_eInject ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eStarted
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* relinquish control of the state */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        if( XL_OK != XL_InjectStop( xconnection ) )
        {
            return XL_ERROR ;
        }

        /* restart to get a correct state (of affairs) */
        return XL_InjectClose( xconnection ) ;
    }

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.h_brcm_inject_operations_state )
        {
            if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.h_brcm_inject_instance_state
                && pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.pfn_brcm_inject_close
              )
            {
                BrcmXtvLite_PidListProcess_ClearAll(
                    &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                    , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                    , &BrcmInject_PidProcess_XtvLite
                    , pst_brcm_xtv_lite_state_connection
                    ) ;

                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    |= BrcmXtvLite_Status_eNotifyClose ;

                ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.st_brcm_inject_operations.pfn_brcm_inject_close )(
                    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_inject.h_brcm_inject_instance_state
                    , BrcmInject_Close_eDirect
                    ) ;

                if( BrcmInject_Status_eError
                    <= BrcmXtvLite_WaitForNotification(
                           pst_brcm_xtv_lite_state_connection
                           )
                  )
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        |= BrcmXtvLite_Status_eError ;
                }
                else
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        = BrcmXtvLite_Status_eUninited ;
                }
            }
            else
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    = BrcmXtvLite_Status_eUninited ;
            }
        }
        else
        {
            pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                = BrcmXtvLite_Status_eUninited ;
        }
    }

    BrcmXtvLite_State_X_UnlockAndDestroy(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

XL_STATUS XL_InjectStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_start
                )
            , ( void * )BrcmInject_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectTransportInject(
    XCONNECTION xconnection,
    char* buffer,
    unsigned long ul_sizeof_buffer
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eInject ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eInject
            , BrcmXtvLite_Status_eStarted
            , BrcmXtvLite_Status_eNotifyInject
            , BrcmXtvLite_Status_eStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_inject
                )
            , ( void * )buffer
            , ( void * )ul_sizeof_buffer
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectAudioStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eAudioReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eAudioStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_audio_start
                )
            , ( void * )BrcmInject_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}


XL_STATUS XL_InjectAudioInject(
    XCONNECTION xconnection,
    char* buffer,
    unsigned long ul_sizeof_buffer
    )
{

    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eInject ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eInject
            , BrcmXtvLite_Status_eAudioStarted
            , BrcmXtvLite_Status_eNotifyInject
            , BrcmXtvLite_Status_eAudioStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_audio_inject
                )
            , ( void * )buffer
            , ( void * )ul_sizeof_buffer
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;

}

XL_STATUS XL_InjectSetSpeed(
	XCONNECTION xconnection
    , XLONG l_speed
	)
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmSpeed_st st_brcm_speed ;
    BrcmX_Function_XtvLite_ft *ppfn_brcm_x_function_xtv_lite ;
    BrcmX_Function_XtvLite_ft pfn_brcm_x_function_xtv_lite ;
    BrcmSpeed_st st_brcm_speed_current ;
    BrcmXtvLite_Status_et e_brcm_xtv_x_status_notified ;
    XULONG ul_speed ;
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eSpeedSet ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_eInject )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_eInject
            ) ;

    e_brcm_xtv_x_status_notified
        = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;

    ppfn_brcm_x_function_xtv_lite
        = ( BrcmX_Function_XtvLite_ft * )(
             ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
             + BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                 BrcmInject_Operations_st
                 , pfn_brcm_inject_speed_get
                 )
             ) ;

    pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )&st_brcm_speed_current
            , 0
            , 0
            ) ;

    BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_eInject ) ;

    if( l_speed < 0 )
    {
        st_brcm_speed.e_brcm_speed_direction
            = BrcmSpeed_Direction_eReverse ;

        /* direction handle by Speed Direction */
        ul_speed = -l_speed ;
    }
    else
    {
        st_brcm_speed.e_brcm_speed_direction
            = BrcmSpeed_Direction_eForward ;

        ul_speed = l_speed ;
    }

    if( ( XL_SPEED_NORMAL == ul_speed )
        && ( BrcmSpeed_Direction_eForward
             == st_brcm_speed.e_brcm_speed_direction
           )
      )
    {
        st_brcm_speed.ul_brcm_speed
            = BRCM_SPEED_NORMAL_C ;
    }
    else if( XL_SPEED_PAUSE == ul_speed )
    {
        st_brcm_speed.ul_brcm_speed
            = BRCM_SPEED_PAUSE_C ;
    }
    else
    {
        BDBG_ERR( ( "%s: Speed (%d, dir:0x%x) Unsupported", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;

        return XL_ERROR ;
    }

    if( ( ( st_brcm_speed_current.e_brcm_speed_direction
            == st_brcm_speed.e_brcm_speed_direction
          )
          && ( st_brcm_speed.ul_brcm_speed
               == st_brcm_speed_current.ul_brcm_speed
             )
        )
       || ( ( BrcmSpeed_Direction_eHardPause
              == st_brcm_speed_current.e_brcm_speed_direction
            )
            && ( BRCM_SPEED_PAUSE_C == st_brcm_speed.ul_brcm_speed )
          )
      )
    {
        /* requesting to set the same speed is an error condition
         * but we need to return success
         */
        BDBG_ERR( ( "%s: Speed (%d, dir:0x%x) Same As Current", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;

        xl_status
            = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

        return xl_status ;
    }

	e_brcm_status
		= XL_XFunc(
			xconnection
			, BrcmXtvLite_State_Type_eInject
			, BrcmInject_NotifyingFunction_eSpeedSet
			, e_brcm_xtv_x_status_notified
			, BrcmXtvLite_Status_Inject_eNotifySpeedSet
			, e_brcm_xtv_x_status_notified
			, BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
				BrcmInject_Operations_st
				, pfn_brcm_inject_speed_set
				)
			, ( void * )&st_brcm_speed
			, 0
            , 0
			) ;


    if( ( BrcmInject_Status_eErrorInjectSpeedUnsupported == e_brcm_status )
        || ( Brcm_Status_eErrorNotSupported == e_brcm_status )
      )
    {
        BDBG_ERR( ( "%s: Speed (%d, dir:0x%x) Unsupported", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;
    }
    else if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed for Speed (%d, dir:0x%x)", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectAudioStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eAudioStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eAudioReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_audio_stop
                )
            , ( void * )BrcmInject_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_MSG( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectVideoStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eVideoReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eVideoStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_video_start
                )
            , ( void * )BrcmInject_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectVideoInject(
    XCONNECTION xconnection,
    char* buffer,
    unsigned long ul_sizeof_buffer
    )
{

    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eInject ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eInject
            , BrcmXtvLite_Status_eVideoStarted
            , BrcmXtvLite_Status_eNotifyInject
            , BrcmXtvLite_Status_eVideoStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_video_inject
                )
            , ( void * )buffer
            , ( void * )ul_sizeof_buffer
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_InjectVideoStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmInject_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_eInject
            , BrcmInject_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eVideoStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eVideoReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmInject_Operations_st
                , pfn_brcm_inject_video_stop
                )
            , ( void * )BrcmInject_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmInject_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XCONNECTION XL_InjectXconnection(
    BrcmVideo_Format_et e_brcm_video_format
    , BrcmVideo_Resolution_et e_brcm_video_resolution
    , BrcmAudio_Format_et e_brcm_audio_format
    , unsigned int ui_decoder
    , unsigned int ui_band_parser
    )
{
    XCONNECTION xconnection ;

    xconnection = 0 ;
    if( XCONNECTION_CUSTOM_FLAG_SET( XCONNECTION_CUSTOM_FLAG )
        & ui_band_parser
      )
    {
        xconnection += XCONNECTION_CUSTOM_FLAG_SET( XCONNECTION_CUSTOM_FLAG ) ;

        ui_band_parser
            &= ~( XCONNECTION_CUSTOM_FLAG_SET( XCONNECTION_CUSTOM_FLAG ) ) ;
    }
    xconnection += XCONNECTION_CLASS_SET( XCONNECTION_CLASS_INTERNAL ) ;
    xconnection += XCONNECTION_DECODER_SET( ui_decoder ) ;
    xconnection += XCONNECTION_BAND_PARSER_SET( ui_band_parser ) ;
    xconnection += XCONNECTION_BAND_INPUT_SET(
                    XCONNECTION_BAND_INPUT_PLAYBACK
                    ) ;
    xconnection += XCONNECTION_VIDEO_ENCODING_SET( e_brcm_video_format ) ;
    xconnection += XCONNECTION_VIDEO_RESOLUTION_SET(
                    e_brcm_video_resolution
                    ) ;
    xconnection += XCONNECTION_AUDIO_ENCODING_SET( e_brcm_audio_format ) ;

    return xconnection ;
}

/**
 * XTV Lite - Record
 */

static unsigned int BrcmPvrRecord_PidProcess_XtvLite(
    BrcmXtvLite_PidListProcess_et e_brcm_xtv_lite_pid_list_process
    , const BrcmPid_st *pkst_brcm_pid
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return 0 ;
    }

    if( !pkst_brcm_pid )
    {
        return 0 ;
    }

    if( BrcmXtvLite_PidListProcess_eSet
        == e_brcm_xtv_lite_pid_list_process
      )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_pid_set )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else if( BrcmXtvLite_PidListProcess_eClear
             == e_brcm_xtv_lite_pid_list_process
           )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_pid_clear )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else
    {
        return 0 ;
    }

    return 1 ;
}

static BrcmPvrRecord_Status_et BrcmPvrRecord_DataResolve_XtvLite(
    XCONNECTION xconnection
    , BrcmPvrRecord_DataResolve_Xtv_st *pst_brcm_pvr_record_data_resolve_xtv
    , BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmPvrRecord_DataResolve_Magnum_st
        *pst_brcm_pvr_record_data_resolve_magnum ;
    BrcmPvrRecord_Status_et e_brcm_pvr_record_status ;

    if( BrcmPvrRecord_DataResolve_Xtv_eDriver
        != pst_brcm_pvr_record_data_resolve_xtv->e_brcm_pvr_record_data_resolve_xtv
      )
    {
        return BrcmPvrRecord_Status_eErrorParam ;
    }

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_FindReadOnly(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return BrcmPvrRecord_Status_eErrorParam ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    pst_brcm_pvr_record_data_resolve_magnum
        = ( BrcmPvrRecord_DataResolve_Magnum_st * )pst_brcm_pvr_record_data_resolve_xtv->u_brcm_pvr_record_data_resolve_xtv.h_brcm_pvr_record_data_resolve_driver ;

    BDBG_MSG( ( "%s(xconn:0x%08x, type:%s)"
              , __FUNCTION__
              , xconnection
              , BrcmAV_DataResolve_Magnum_Type_Name(
                  pst_brcm_pvr_record_data_resolve_magnum->e_brcm_pvr_record_data_resolve_magnum
                  )
              ) ) ;

    if( BrcmPvrRecord_DataResolve_Magnum_eInfo_Connections
        == pst_brcm_pvr_record_data_resolve_magnum->e_brcm_pvr_record_data_resolve_magnum )
    {
        BrcmAV_Info_Connections_Magnum_st *pst_brcm_av_info_connections_magnum ;

        pst_brcm_av_info_connections_magnum
            = &pst_brcm_pvr_record_data_resolve_magnum->u_brcm_pvr_record_data_resolve_magnum.st_brcm_av_info_connections_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_info_connections_magnum
            , 0
            , sizeof( BrcmAV_Info_Connections_Magnum_st )
            ) ;

        pst_brcm_av_info_connections_magnum->ul_producer_device
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_tuner ;
        pst_brcm_av_info_connections_magnum->ul_consumer_device = 0 ;

        if( XL_OK
            != BrcmXtvLite_GetParserBandFromDemux(
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
                , &pst_brcm_av_info_connections_magnum->ul_parser_band_audio
                )
          )
        {
            e_brcm_pvr_record_status = BrcmPvrRecord_Status_eError ;
        }
        else
        {
            pst_brcm_av_info_connections_magnum->ul_parser_band_video
                = pst_brcm_av_info_connections_magnum->ul_parser_band_audio ;

            e_brcm_pvr_record_status = BrcmPvrRecord_Status_eOK ;
        }
    }
    else
    {
        BDBG_ERR( ( "%s: Unrecognised 0x%x", __FUNCTION__, pst_brcm_pvr_record_data_resolve_magnum->e_brcm_pvr_record_data_resolve_magnum ) ) ;

        e_brcm_pvr_record_status = BrcmPvrRecord_Status_eErrorParam ;
    }

	if (e_brcm_pvr_record_status != BrcmPvrRecord_Status_eOK)
	{
		BDBG_ERR( ( "%s(xconn:0x%08x, status = %d)"
					, __FUNCTION__, xconnection, e_brcm_pvr_record_status));

	}

    BrcmXtvLite_State_X_Unlock( xconnection, e_brcm_xtv_lite_state_type ) ;

    return e_brcm_pvr_record_status ;
}

/* safe to have state as notified during operation when still locked? */
static BrcmPvrRecord_Status_et BrcmPvrRecord_StatusNotify_XtvLite(
    BrcmPvrRecord_InstanceState_ht h_brcm_pvr_record_instance_state
    , BrcmPvrRecord_NotifyingFunction_et e_brcm_pvr_record_notifying_function
    , BrcmPvrRecord_Status_et e_brcm_pvr_record_status
    , void *pv_brcm_pvr_record_status_data
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    , XCONNECTION xconnection
    )
{
    /* TBD: do something else with error code and additional data? */

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, e_brcm_pvr_record_notifying_function ) ) ;

    ( void )xconnection ;

    if( !pst_brcm_xtv_lite_state_connection )
    {
        return BrcmPvrRecord_Status_eError ;
    }

    if( BrcmPvrRecord_NotifyingFunction_eOpen
        == e_brcm_pvr_record_notifying_function
      )
    {
        if( ( 0 != pv_brcm_pvr_record_status_data )
            && ( BrcmPvrRecord_Status_eError > e_brcm_pvr_record_status )
          )
        {
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
                = pv_brcm_pvr_record_status_data ;
        }
    }
    else if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
             != h_brcm_pvr_record_instance_state
           )
    {
        return BrcmPvrRecord_Status_eErrorParam ;
    }

#if defined( BRCM_EVENTREPORTING )
{
    uint32_t ui32_ms ;
    char z_buffer[ 128 ] ;

    BKNI_GetTime( &ui32_ms ) ;

    BKNI_Snprintf(
        z_buffer
        , sizeof( z_buffer )
        , "(xtvlite_record (ts #%x#) (xcon #%x#) (func #%x#) (status #%x#))"
        , ui32_ms
        , xconnection
        , e_brcm_pvr_record_notifying_function
        , e_brcm_pvr_record_status
        ) ;

    SimpleEventReportString( z_buffer ) ;
}
#endif /* defined( BRCM_EVENTREPORTING ) */

    switch( e_brcm_pvr_record_notifying_function )
    {
        case BrcmPvrRecord_NotifyingFunction_eOpen :
        case BrcmPvrRecord_NotifyingFunction_eClose :
        case BrcmPvrRecord_NotifyingFunction_eStart :
        case BrcmPvrRecord_NotifyingFunction_eStop :
        case BrcmPvrRecord_NotifyingFunction_eFlush :
        case BrcmPvrRecord_NotifyingFunction_eDataSave :
            if( e_brcm_pvr_record_notifying_function
                == ( e_brcm_pvr_record_notifying_function
                     & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                   )
              )
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    &= ~( BRCM_XTV_LITE_STATUS_WAIT
                          | ( unsigned int )e_brcm_pvr_record_notifying_function
                        ) ;

                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.e_brcm_pvr_record_status
                    = e_brcm_pvr_record_status ;

                BrcmEvent_Set(
                    pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                    ) ;
            }

            break ;

        case BrcmPvrRecord_NotifyingFunction_eRecordTask :
            if( BrcmPvrRecord_Status_eError <= e_brcm_pvr_record_status )
            {
                /* failed in recording task, stop and shut it down */
                /* but how? can't call balvcr_RecordStop/Close from here */
                if( BrcmPvrRecord_Status_eErrorRecordEndOfFile
                    == e_brcm_pvr_record_status
                  )
                {
                    BDBG_ERR( ( "%s: Disk Full", __FUNCTION__ ) ) ;
                }
                else
                {
                    BDBG_ERR( ( "%s: Record Failed (0x%08x)", __FUNCTION__, e_brcm_pvr_record_status ) ) ;
                }
            }
            else
            {
                BDBG_ERR( ( "%s: Record Task notified 0x%08x status", __FUNCTION__, e_brcm_pvr_record_status ) ) ;
            }

            break ;

        default :
            return BrcmPvrRecord_Status_eErrorParam ;
    }

    return BrcmPvrRecord_Status_eOK ;
}

XL_STATUS balvcr_RecordOpen(
    XCONNECTION xconnection
    , XULONG ul_tuner
    , XUCHAR *sz_file_name
    , XULONG *pul_file_tag
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
    , XBOOL f_append
    )
{
    unsigned long ul_input_band ;
    unsigned long ul_parser_band ;
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    unsigned long ul_sizeof_custom ;
    unsigned long ul_id ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_STATUS xl_status ;
    BrcmFile_OperationsInitParams_XtvFs_st
        st_brcm_file_ops_init_params_xtvfs ;
    BrcmFile_OperationsInitParams_XtvFs_st
        *pst_brcm_file_ops_init_params_xtvfs ;
    BrcmPvrRecord_OpenParams_st st_brcm_pvr_record_open_params ;
    BrcmPvrRecord_Open_File_st st_brcm_pvr_record_open_file ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrRecord_NotifyingFunction_eOpen ) ) ;

    ( void )pul_file_tag ;

    if( XL_OK
        != BrcmXtvLite_GetInputBandFromTuner( ul_tuner, &ul_input_band )
      )
    {
        return XL_ERROR ;
    }

    if( XL_OK
        != BrcmXtvLite_GetParserBandFromDemux( ul_demux, &ul_parser_band )
      )
    {
        return XL_ERROR ;
    }

    XL_TuneExecute( xconnection ) ;

    if( XL_RaspTestGet( ) )
    {
        unsigned int ui ;

        /* the RASP test does not clear ecmPid, so make it an invalid pid */
        for( ui = 0 ; ui < us_num_pid_list ; ui += 1 )
        {
            xl_pid_list[ ui ].ecmPid = BRCM_PID_VALID_RANGE_MAX + 1 ;
        }
    }

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrRecord ;
    ul_sizeof_custom = 0 ;
    ul_id = ul_demux ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Create(
                 xconnection
                 , ul_id
                 , ( const char * )sz_file_name
                 , ul_sizeof_custom
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eError
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* this XCONNECTION has previously been opened */
        xl_status
            = BrcmXtvLite_PidListProcess_Validate(
                &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                , us_num_pid_list
                , xl_pid_list
                ) ;

        if( sz_file_name )
        {
            if( 0
                != strcmp(
                    pst_brcm_xtv_lite_state->sz_file_name
                    , ( const char * )sz_file_name
                    )
              )
            {
                xl_status = XL_ERROR ;
            }
        }

        /* is this still an error, should it be closed before open again? */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return xl_status ;
    }

    xl_status
        = BrcmXtvLite_Operations_BrcmPvrRecord_Get(
            pst_brcm_xtv_lite_state_connection
            ) ;
    if( XL_OK != xl_status )
    {
        return xl_status ;
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_tuner
        = ul_tuner ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
        = 0 ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
        = ul_demux ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created
        = 0 ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created
        = 0 ;

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        |= BrcmXtvLite_Status_eNotifyOpen ;

    BrcmMemory_Set(
        &st_brcm_pvr_record_open_params
        , 0
        , sizeof( BrcmPvrRecord_OpenParams_st )
        ) ;

    st_brcm_pvr_record_open_params.pfn_brcm_pvr_record_data_resolve
        = ( BrcmPvrRecord_DataResolve_ft )&BrcmPvrRecord_DataResolve_XtvLite ;
    st_brcm_pvr_record_open_params.pv_brcm_pvr_record_data_resolve_state
        = ( void * )e_brcm_xtv_lite_state_type ;

    st_brcm_pvr_record_open_params.pfn_brcm_pvr_record_status_notify
        = ( BrcmPvrRecord_StatusNotify_ft )&BrcmPvrRecord_StatusNotify_XtvLite ;
    st_brcm_pvr_record_open_params.pv_brcm_pvr_record_status_notify_state
        = pst_brcm_xtv_lite_state_connection ;

    if( f_append )
    {
        st_brcm_pvr_record_open_file.e_brcm_pvr_record_file_mode
            = BrcmPvrRecord_FileMode_eAppend ;
    }
    else
    {
        st_brcm_pvr_record_open_file.e_brcm_pvr_record_file_mode
            = BrcmPvrRecord_FileMode_eTruncate ;
    }
    st_brcm_pvr_record_open_file.pv_file_id = sz_file_name ;
    st_brcm_pvr_record_open_file.ul_max_duration = 0 ;

    st_brcm_file_ops_init_params_xtvfs.f_xtvfs_init = 0 ;

    st_brcm_pvr_record_open_file.pfn_brcm_file_operations_init
        = ( BrcmFile_OperationsInit_ft )&BrcmFile_OperationsInit_XtvFs ;

    pst_brcm_file_ops_init_params_xtvfs = &st_brcm_file_ops_init_params_xtvfs ;
    st_brcm_pvr_record_open_file.h_brcm_file_operations_init_params
        = ( BrcmFile_OperationsInitParams_ht )pst_brcm_file_ops_init_params_xtvfs ;

    st_brcm_pvr_record_open_params.pst_brcm_pvr_record_open_file
        = &st_brcm_pvr_record_open_file ;

    if( BrcmPvrRecord_Status_eError
        <= ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_open )(
                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.h_brcm_pvr_record_operations_state
                , ( void * )xconnection
                , &st_brcm_pvr_record_open_params
                )
     )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( BrcmPvrRecord_Status_eError
        <= BrcmXtvLite_WaitForNotification(
               pst_brcm_xtv_lite_state_connection
               )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( XL_OK
        != BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , us_num_pid_list
            , xl_pid_list
            , &BrcmPvrRecord_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        balvcr_RecordClose( xconnection ) ;

        return XL_ERROR ;
    }



    if( XL_OK
        != XL_CaOpenExecute(
            xconnection
            , ul_input_band
            , ul_parser_band
            , XL_PathType_Record
            )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        balvcr_RecordClose( xconnection ) ;

        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        = BrcmXtvLite_Status_eReady ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

XL_STATUS balvcr_RecordClose(
    XCONNECTION xconnection
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrRecord_NotifyingFunction_eClose ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrRecord ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eStarted
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* relinquish control of the state */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        if( XL_OK != balvcr_RecordStop( xconnection ) )
        {
            return XL_ERROR ;
        }

        /* restart to get a correct state (of affairs) */
        return balvcr_RecordClose( xconnection ) ;
    }

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.h_brcm_pvr_record_operations_state )
        {
            if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
                && pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_close
              )
            {
                BrcmXtvLite_PidListProcess_ClearAll(
                    &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                    , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                    , &BrcmPvrRecord_PidProcess_XtvLite
                    , pst_brcm_xtv_lite_state_connection
                    ) ;

                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    |= BrcmXtvLite_Status_eNotifyClose ;

                ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_close )(
                    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
                    , BrcmPvrRecord_Close_eDirect
                    ) ;

                if( BrcmPvrRecord_Status_eError
                    <= BrcmXtvLite_WaitForNotification(
                           pst_brcm_xtv_lite_state_connection
                           )
                  )
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        |= BrcmXtvLite_Status_eError ;
                }
                else
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        = BrcmXtvLite_Status_eUninited ;
                }
            }
            else
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    = BrcmXtvLite_Status_eUninited ;
            }
        }
        else
        {
            pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                = BrcmXtvLite_Status_eUninited ;
        }
    }

    XL_CaCloseExecute( xconnection, XL_PathType_Record ) ;

    BrcmXtvLite_State_X_UnlockAndDestroy(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

#if !defined( BRCM_XTV_LITE_NO_DEBUG )
static BrcmBuffer_Status_et BrcmBuffer_Notify_BrcmPvrRecord_XtvLite(
    XCONNECTION xconnection
    , BrcmBuffer_st *pst_brcm_buffer
    , BrcmBuffer_State_ht h_brcm_buffer_state
    , void *pv_brcm_buffer_notify_state
    )
{
    ( void )h_brcm_buffer_state ;
    ( void )pv_brcm_buffer_notify_state ;

    if( !pst_brcm_buffer )
    {
        return BrcmBuffer_Status_eErrorParam ;
    }

    if( BrcmBuffer_Notify_eStart
        == pst_brcm_buffer->e_brcm_buffer_notify
      )
    {
        BDBG_MSG( ( "%s: Start!", __FUNCTION__ ) ) ;
    }
    else if( BrcmBuffer_Notify_eStop
             == pst_brcm_buffer->e_brcm_buffer_notify
           )
    {
        BDBG_MSG( ( "%s: Stop!", __FUNCTION__ ) ) ;
    }
    else if( BrcmBuffer_Notify_eBufferIndex
             == pst_brcm_buffer->e_brcm_buffer_notify
           )
    {
        if( !pst_brcm_buffer->pv_buffer )
        {
            BDBG_MSG( ( "%s: Index Tick!", __FUNCTION__ ) ) ;
        }
        else
        {
            BDBG_MSG( ( "%s: Index!", __FUNCTION__ ) ) ;
        }
    }
    else if( BrcmBuffer_Notify_eBufferData
             == pst_brcm_buffer->e_brcm_buffer_notify
           )
    {
        if( !pst_brcm_buffer->pv_buffer )
        {
            BDBG_MSG( ( "%s: Data Tick!", __FUNCTION__ ) ) ;
        }
        else
        {
            BDBG_MSG( ( "%s: Data!", __FUNCTION__ ) ) ;
        }
    }
    else
    {
        return BrcmBuffer_Status_eErrorParam ;
    }

    return BrcmBuffer_Status_eOK ;
}
#endif /* !defined( BRCM_XTV_LITE_NO_DEBUG ) */

XL_STATUS balvcr_RecordStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrRecord_NotifyingFunction_eStart ) ) ;

#if !defined( BRCM_XTV_LITE_NO_DEBUG )
    BrcmBuffer_Notify_Register_BrcmPvrRecord_Magnum(
        ( void * )xconnection
        , BrcmBuffer_Notify_eBufferData
        , 1000 /* timeout */
        , ( BrcmBuffer_Notify_ft )&BrcmBuffer_Notify_BrcmPvrRecord_XtvLite
        , 0 /* no state required */
        ) ;

    BrcmBuffer_Notify_Register_BrcmPvrRecord_Magnum(
        ( void * )xconnection
        , BrcmBuffer_Notify_eBufferIndex
        , 250 /* timeout */
        , ( BrcmBuffer_Notify_ft )&BrcmBuffer_Notify_BrcmPvrRecord_XtvLite
        , 0 /* no state required */
        ) ;

    BrcmBuffer_Notify_Register_BrcmPvrRecord_Magnum(
        ( void * )xconnection
        , BrcmBuffer_Notify_eBufferTick
        , 0 /* no timeout */
        , ( BrcmBuffer_Notify_ft )&BrcmBuffer_Notify_BrcmPvrRecord_XtvLite
        , 0 /* no state required */
        ) ;
#endif /* !defined( BRCM_XTV_LITE_NO_DEBUG ) */

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrRecord
            , BrcmPvrRecord_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrRecord_Operations_st
                , pfn_brcm_pvr_record_start
                )
            , ( void * )BrcmPvrRecord_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrRecord_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS balvcr_RecordStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrRecord_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrRecord
            , BrcmPvrRecord_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrRecord_Operations_st
                , pfn_brcm_pvr_record_stop
                )
            , ( void * )BrcmPvrRecord_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrRecord_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

#if !defined( BRCM_XTV_LITE_NO_DEBUG )
    BrcmBuffer_Notify_Cancel_BrcmPvrRecord_Magnum(
        ( void * )xconnection
        , BrcmBuffer_Notify_eBufferTick
        , ( BrcmBuffer_Notify_ft )&BrcmBuffer_Notify_BrcmPvrRecord_XtvLite
        ) ;

    BrcmBuffer_Notify_Cancel_BrcmPvrRecord_Magnum(
        ( void * )xconnection
        , BrcmBuffer_Notify_eBufferIndex
        , ( BrcmBuffer_Notify_ft )&BrcmBuffer_Notify_BrcmPvrRecord_XtvLite
        ) ;

    BrcmBuffer_Notify_Cancel_BrcmPvrRecord_Magnum(
        ( void * )xconnection
        , BrcmBuffer_Notify_eBufferData
        , ( BrcmBuffer_Notify_ft )&BrcmBuffer_Notify_BrcmPvrRecord_XtvLite
        ) ;
#endif /* !defined( BRCM_XTV_LITE_NO_DEBUG ) */

    return xl_status ;
}

XCONNECTION XL_Record_Test(
    const char *skz_file_name
    , unsigned int ui_pid_video
    , unsigned int ui_pid_audio
    , unsigned int ui_pid_pcr
    , unsigned int ui_band_input
    , unsigned int ui_band_parser
    , unsigned int ui_duration_sec
    )
{
    XL_PID a_xl_pid[ 3 ] ;
    XCONNECTION xconnection ;

    if( 0 == ui_pid_pcr )
    {
        if( 0 != ui_pid_video )
        {
            ui_pid_pcr = ui_pid_video ;
        }
        else if( 0 != ui_pid_audio )
        {
            ui_pid_pcr = ui_pid_audio ;
        }
    }

    a_xl_pid[ 0 ].pidType = XL_PID_TYPE_VIDEO ;
    a_xl_pid[ 0 ].pid = ui_pid_video ;
    a_xl_pid[ 0 ].ecmPid = BRCM_PID_VALID_RANGE_MAX + 1 ;

    BDBG_MSG( ( "%s: video PID 0x%x", __FUNCTION__, ui_pid_video ) ) ;

    a_xl_pid[ 1 ].pidType = XL_PID_TYPE_AUDIO ;
    a_xl_pid[ 1 ].pid = ui_pid_audio ;
    a_xl_pid[ 1 ].ecmPid = BRCM_PID_VALID_RANGE_MAX + 1 ;

    BDBG_MSG( ( "%s: audio PID 0x%x", __FUNCTION__, ui_pid_audio ) ) ;

    a_xl_pid[ 2 ].pidType = XL_PID_TYPE_PCR ;
    a_xl_pid[ 2 ].pid = ui_pid_pcr ;
    a_xl_pid[ 2 ].ecmPid = BRCM_PID_VALID_RANGE_MAX + 1 ;

    BDBG_MSG( ( "%s: PCR PID 0x%x", __FUNCTION__, ui_pid_pcr ) ) ;

    xconnection = 0 ;
    xconnection += XCONNECTION_CLASS_SET( XCONNECTION_CLASS_INTERNAL ) ;
    xconnection += XCONNECTION_DECODER_SET( XCONNECTION_DECODER_NONE ) ;
    xconnection += XCONNECTION_BAND_INPUT_SET( ui_band_input ) ;
    xconnection += XCONNECTION_BAND_PARSER_SET( ui_band_parser ) ;
    xconnection += XCONNECTION_VIDEO_ENCODING_SET(
                    XCONNECTION_VIDEO_ENCODING_NONE
                    ) ;
    xconnection += XCONNECTION_AUDIO_ENCODING_SET(
                    XCONNECTION_AUDIO_ENCODING_NONE
                    ) ;

    if( !skz_file_name )
    {
        skz_file_name = BRCM_XTV_LITE_XL_X_TEST_FILE_PATH_AND_NAME ;
    }

    if( XL_OK
        != balvcr_RecordOpen(
            xconnection
            , ui_band_input
            , ( XUCHAR * )skz_file_name
            , 0
            , ui_band_parser
            , sizeof( a_xl_pid ) / sizeof( a_xl_pid[ 0 ] )
            , a_xl_pid
            , 0
            )
      )
    {
        BKNI_Printf( "Failed to open Recording, aborting\n" ) ;

        return -1 ;
    }

    if( XL_OK == balvcr_RecordStart( xconnection ) )
    {
        if( ui_duration_sec )
        {
            BrcmTask_Sleep( ui_duration_sec * 1000 ) ;

            balvcr_RecordStop( xconnection ) ;

            balvcr_RecordClose( xconnection  ) ;

            return -1 ;
        }
    }
    else
    {
        BKNI_Printf( "Failed to start Recording\n" ) ;

        balvcr_RecordClose( xconnection  ) ;

        return -1 ;
    }

    return xconnection ;
}

/**
 * XTV Lite - Play
 */

static unsigned int BrcmPvrPlay_PidProcess_XtvLite(
    BrcmXtvLite_PidListProcess_et e_brcm_xtv_lite_pid_list_process
    , const BrcmPid_st *pkst_brcm_pid
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    if( !pst_brcm_xtv_lite_state_connection )
    {
        return 0 ;
    }

    if( !pkst_brcm_pid )
    {
        return 0 ;
    }

    if( BrcmXtvLite_PidListProcess_eSet
        == e_brcm_xtv_lite_pid_list_process
      )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_pid_set )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else if( BrcmXtvLite_PidListProcess_eClear
             == e_brcm_xtv_lite_pid_list_process
           )
    {
        ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_pid_clear )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
            , pkst_brcm_pid
            ) ;
    }
    else
    {
        return 0 ;
    }

    return 1 ;
}

static BrcmPvrPlay_Status_et BrcmPvrPlay_DataResolve_XtvLite(
    XCONNECTION xconnection
    , BrcmPvrPlay_DataResolve_Xtv_st *pst_brcm_pvr_play_data_resolve_xtv
    , BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmPvrPlay_DataResolve_Magnum_st *pst_brcm_pvr_play_data_resolve_magnum ;
    BrcmPvrPlay_Status_et e_brcm_pvr_play_status ;




    if( BrcmPvrPlay_DataResolve_Xtv_eDriver
        != pst_brcm_pvr_play_data_resolve_xtv->e_brcm_pvr_play_data_resolve_xtv
      )
    {
        return BrcmPvrPlay_Status_eErrorParam ;
    }

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_FindReadOnly(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return BrcmPvrPlay_Status_eErrorParam ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    pst_brcm_pvr_play_data_resolve_magnum
        = ( BrcmPvrPlay_DataResolve_Magnum_st * )pst_brcm_pvr_play_data_resolve_xtv->u_brcm_pvr_play_data_resolve_xtv.h_brcm_pvr_play_data_resolve_driver ;

    BDBG_MSG( ( "%s(xconn:0x%08x, type:%s)"
              , __FUNCTION__
              , xconnection
              , BrcmAV_DataResolve_Magnum_Type_Name(
                  pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum
                  )
              ) ) ;

    if( BrcmPvrPlay_DataResolve_Magnum_eInfo_Connections
        == pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum
      )
    {
        BrcmAV_Info_Connections_Magnum_st *pst_brcm_av_info_connections_magnum ;

        pst_brcm_av_info_connections_magnum
            = &pst_brcm_pvr_play_data_resolve_magnum->u_brcm_pvr_play_data_resolve_magnum.st_brcm_av_info_connections_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_info_connections_magnum
            , 0
            , sizeof( BrcmAV_Info_Connections_Magnum_st )
            ) ;

        pst_brcm_av_info_connections_magnum->ul_producer_device
            = 0 ;
        pst_brcm_av_info_connections_magnum->ul_consumer_device
            = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ;
        if( XL_OK
            != BrcmXtvLite_GetPlaybackChannelFromDemux(
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
                    , &pst_brcm_av_info_connections_magnum->ul_parser_band_audio
                    )
          )
        {
            e_brcm_pvr_play_status = BrcmPvrPlay_Status_eError ;
        }
        else
        {
            pst_brcm_av_info_connections_magnum->ul_parser_band_video
                = pst_brcm_av_info_connections_magnum->ul_parser_band_audio ;

            e_brcm_pvr_play_status = BrcmPvrPlay_Status_eOK ;
        }
    }
    else if( BrcmPvrPlay_DataResolve_Magnum_eChannel_PCR
             == pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum
           )
    {
        BrcmAV_Handles_Channel_PCR_Magnum_st
            *pst_brcm_av_handles_channel_pcr_magnum ;

        pst_brcm_av_handles_channel_pcr_magnum
            = &pst_brcm_pvr_play_data_resolve_magnum->u_brcm_pvr_play_data_resolve_magnum.st_brcm_av_handles_channel_pcr_magnum ;

        BrcmMemory_Set(
            pst_brcm_av_handles_channel_pcr_magnum
            , 0
            , sizeof( BrcmAV_Handles_Channel_PCR_Magnum_st )
            ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_offset_handle
            = GetBXPT_PcrOffset( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bxpt_pcr_handle
            = GetBXPT_PCR( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        pst_brcm_av_handles_channel_pcr_magnum->bpcrlib_channel
            = GetBPCRlib_Channel( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder ) ;

        e_brcm_pvr_play_status = BrcmPvrPlay_Status_eOK ;
    }
    else if( BRCM_AV_DATA_RESOLVE_MAGNUM_SPECIFIER_AUDIO_C
             & pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum
           )
    {
        e_brcm_pvr_play_status
            = BrcmX_DataResolve_Audio_XtvLite(
                xconnection
                , ( BrcmAV_DataResolve_Magnum_st * )pst_brcm_pvr_play_data_resolve_magnum
                , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                , 0 /* f_live */
                , 1 /* f_tsm_on */
                ) ;
    }
    else if( BRCM_AV_DATA_RESOLVE_MAGNUM_SPECIFIER_VIDEO_C
             & pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum
           )
    {
        e_brcm_pvr_play_status
            = BrcmX_DataResolve_Video_XtvLite(
                xconnection
                , ( BrcmAV_DataResolve_Magnum_st * )pst_brcm_pvr_play_data_resolve_magnum
                , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
                , 0 /* f_live */
                , 1 /* f_tsm_on */
                ) ;
    }
    else if( BrcmPvrPlay_DataResolve_Magnum_eChannel_Playback
             == pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum
           )
    {
        if( BrcmXtvLite_State_Type_ePvrPlay == e_brcm_xtv_lite_state_type )
        {
            BrcmPvr_Handles_Channel_Playback_Magnum_st
                *pst_brcm_pvr_handles_channel_playback_magnum ;
            unsigned long ul_channel_playback ;

            pst_brcm_pvr_handles_channel_playback_magnum
                = &( ( BrcmPvrPlay_DataResolve_Magnum_st * )pst_brcm_pvr_play_data_resolve_magnum )->u_brcm_pvr_play_data_resolve_magnum.st_brcm_pvr_handles_channel_playback_magnum ;

            e_brcm_pvr_play_status = BrcmPvrPlay_Status_eOK ;

            if( XL_OK
                != BrcmXtvLite_GetPlaybackChannelFromDemux(
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
                    , &ul_channel_playback
                    )
              )
            {
                e_brcm_pvr_play_status = BrcmPvrPlay_Status_eError ;
            }
            else
            {
                if( BrcmPvr_Handles_Channel_Playback_Magnum_eSource
                    == pst_brcm_pvr_handles_channel_playback_magnum->e_brcm_pvr_handles_channel_playback_magnum
                  )
                {
                    /* this must be the first playback for scrambled playback */
                    pst_brcm_pvr_handles_channel_playback_magnum->bxpt_playback_handle
                        = GetBXPT_Playback( ul_channel_playback ) ;
                    pst_brcm_pvr_handles_channel_playback_magnum->ph_brcm_lock_state_bxpt_playback
                        = 0 ;
                    pst_brcm_pvr_handles_channel_playback_magnum->ul_parser_band_bxpt_playback
                        = ul_channel_playback ;
                }
                else if( BrcmPvr_Handles_Channel_Playback_Magnum_eTrickMode
                         == pst_brcm_pvr_handles_channel_playback_magnum->e_brcm_pvr_handles_channel_playback_magnum
                       )
                {
                    unsigned int ui_channel_playback_count ;

                    ul_channel_playback += 1 ;

                    BXPT_Playback_GetTotalChannels(
                        GetBXPT( )
                        , &ui_channel_playback_count
                        ) ;

                    if( ul_channel_playback
                        >= BXPT_PB_PARSER( ui_channel_playback_count )
                      )
                    {
                        e_brcm_pvr_play_status = BrcmPvrPlay_Status_eError ;
                    }
                    else
                    {
                        pst_brcm_pvr_handles_channel_playback_magnum->bxpt_playback_handle
                            = GetBXPT_Playback( ul_channel_playback ) ;
                        pst_brcm_pvr_handles_channel_playback_magnum->ph_brcm_lock_state_bxpt_playback
                            = 0 ;
                        pst_brcm_pvr_handles_channel_playback_magnum->ul_parser_band_bxpt_playback
                            = ul_channel_playback ;
                    }
                }
                else
                {
                    e_brcm_pvr_play_status = BrcmPvrPlay_Status_eErrorParam ;
                }
            }
        }
        else
        {
            e_brcm_pvr_play_status = BrcmPvrPlay_Status_eErrorParam ;
        }
    }
    else
    {
        BDBG_ERR( ( "%s: Unrecognised 0x%x", __FUNCTION__, pst_brcm_pvr_play_data_resolve_magnum->e_brcm_pvr_play_data_resolve_magnum ) ) ;

        e_brcm_pvr_play_status = BrcmPvrPlay_Status_eErrorParam ;
    }

    BrcmXtvLite_State_X_Unlock( xconnection, e_brcm_xtv_lite_state_type ) ;

    return e_brcm_pvr_play_status ;
}

static BrcmPvrPlay_Status_et BrcmXtvLite_BrcmPvrPlay_ValidateDataRetrieved(
    XCONNECTION xconnection
    , const Brcm_Data_st *pst_brcm_data
    , unsigned int ui_num_brcm_pid_list
    , BrcmPid_st *pst_brcm_pid_list
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    )
{
    BrcmPvrPlay_Status_et e_brcm_pvr_play_status ;
    BrcmPvrPlay_Operations_st *pst_brcm_pvr_play_operations ;

    if( !pst_brcm_data )
    {
        return BrcmPvrPlay_Status_eErrorParam ;
    }

    if( !ui_num_brcm_pid_list )
    {
        return BrcmPvrPlay_Status_eOK ;
    }

    if( !pst_brcm_pid_list )
    {
        return BrcmPvrPlay_Status_eErrorParam ;
    }

    e_brcm_pvr_play_status = BrcmPvrPlay_Status_eOK ;

    if( XCONNECTION_CLASS_INTERNAL
        == XCONNECTION_CLASS_GET( xconnection )
      )
    {
        unsigned int ui_num_brcm_pid_list_retrieved ;
        BrcmPid_st *pst_brcm_pid_list_retrieved ;
        unsigned int ui ;

        ui_num_brcm_pid_list_retrieved
            = pst_brcm_data->ul_data_size / sizeof( BrcmPid_st ) ;

        BDBG_MSG( ( "%s: retrieved %d PIDs", __FUNCTION__, ui_num_brcm_pid_list_retrieved ) ) ;

        pst_brcm_pid_list_retrieved
            = ( BrcmPid_st * )pst_brcm_data->pv_data ;

        for( ui = 0 ; ui < ui_num_brcm_pid_list ; ui += 1 )
        {
            unsigned int ui_r ;

            for( ui_r = 0 ; ui_r < ui_num_brcm_pid_list_retrieved ; ui_r += 1 )
            {
                if( pst_brcm_pid_list_retrieved[ ui_r ].e_brcm_pid_type
                    == pst_brcm_pid_list[ ui ].e_brcm_pid_type
                  )
                {
                    if( pst_brcm_pid_list_retrieved[ ui_r ].us_pid
                        == pst_brcm_pid_list[ ui ].us_pid
                      )
                    {
                        BDBG_MSG( ( "%s: playback PID matches recorded PID 0x%x (%d)", __FUNCTION__, pst_brcm_pid_list[ ui ].us_pid, pst_brcm_pid_list[ ui ].e_brcm_pid_type ) ) ;

                        break ;
                    }
                }
            }

            if( ui_r == ui_num_brcm_pid_list_retrieved )
            {
                BKNI_Printf( "ERROR: %s: playback PID does NOT match recorded PIDs 0x%x\n", __FUNCTION__, pst_brcm_pid_list[ ui ].us_pid ) ;

                e_brcm_pvr_play_status = BrcmPvrPlay_Status_eError ;

                break ;
            }
        }

        if( ui == ui_num_brcm_pid_list )
        {
            BDBG_MSG( ( "%s: matched all %d playback PIDs", __FUNCTION__, ui_num_brcm_pid_list ) ) ;
        }
    }

    pst_brcm_pvr_play_operations
        = &pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations ;

    if( pst_brcm_pvr_play_operations->pfn_brcm_pvr_play_data_retrieved_free )
    {
        BrcmPvrPlay_Status_et e_brcm_pvr_play_status_data_retrieved_free ;

        if( BrcmPvrPlay_Status_eError
            <= ( e_brcm_pvr_play_status_data_retrieved_free
                 = ( *pst_brcm_pvr_play_operations->pfn_brcm_pvr_play_data_retrieved_free )(
                    ( BrcmPvrPlay_InstanceState_ht )pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
                    , ( Brcm_Data_st * )pst_brcm_data
                    )
               )
          )
        {
            if( BrcmPvrPlay_Status_eError > e_brcm_pvr_play_status )
            {
                e_brcm_pvr_play_status
                    = e_brcm_pvr_play_status_data_retrieved_free ;
            }
        }
    }

    return e_brcm_pvr_play_status ;
}

/* safe to have state as notified during operation when still locked? */
static BrcmPvrPlay_Status_et BrcmPvrPlay_StatusNotify_XtvLite(
    BrcmPvrPlay_InstanceState_ht h_brcm_pvr_play_instance_state
    , BrcmPvrPlay_NotifyingFunction_et e_brcm_pvr_play_notifying_function
    , BrcmPvrPlay_Status_et e_brcm_pvr_play_status
    , void *pv_brcm_pvr_play_status_data
    , BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection
    , XCONNECTION xconnection
    )
{
    /* TBD: do something else with error code and additional data? */

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;

    if( !pst_brcm_xtv_lite_state_connection )
    {
        return BrcmPvrPlay_Status_eError ;
    }

    if( BrcmPvrPlay_NotifyingFunction_eOpen
        == e_brcm_pvr_play_notifying_function
      )
    {
        if( ( 0 != pv_brcm_pvr_play_status_data )
            && ( BrcmPvrPlay_Status_eError > e_brcm_pvr_play_status )
           )
        {
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
                = pv_brcm_pvr_play_status_data ;
        }
    }
    else if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
             != h_brcm_pvr_play_instance_state
           )
    {
        return BrcmPvrPlay_Status_eErrorParam ;
    }

#if defined( BRCM_EVENTREPORTING )
{
    uint32_t ui32_ms ;
    char z_buffer[ 128 ] ;

    BKNI_GetTime( &ui32_ms ) ;

    BKNI_Snprintf(
        z_buffer
        , sizeof( z_buffer )
        , "(xtvlite_play (ts #%x#) (xcon #%x#) (func #%x#) (status #%x#))"
        , ui32_ms
        , xconnection
        , e_brcm_pvr_play_notifying_function
        , e_brcm_pvr_play_status
        ) ;

    SimpleEventReportString( z_buffer ) ;
}
#endif /* defined( BRCM_EVENTREPORTING ) */

    switch( e_brcm_pvr_play_notifying_function )
    {
        case BrcmPvrPlay_NotifyingFunction_eDataRetrieve :
        {
            BDBG_MSG( ( "%s (0x%x) Data Retrieved Size = %lu", __FUNCTION__, 
						e_brcm_pvr_play_notifying_function, 
						((Brcm_Data_st *) pv_brcm_pvr_play_status_data)->ul_data_size) ) ;
			
			/* Report data back to CORE */
			COREPmtTransferXt(xconnection, 
				((Brcm_Data_st *) pv_brcm_pvr_play_status_data)->ul_data_size, 
				((Brcm_Data_st *) pv_brcm_pvr_play_status_data)->pv_data);
							
            break ;
        }

        case BrcmPvrPlay_NotifyingFunction_eResolutionSet :
            if( BrcmPvrPlay_Status_ePlayResolutionSet
                != e_brcm_pvr_play_status
              )
            {
                BDBG_WRN( ( "%s (0x%x) ResolutionSet() possibly failed (0x%08x)", __FUNCTION__, e_brcm_pvr_play_notifying_function, e_brcm_pvr_play_status ) ) ;
            }
            break ;

        case BrcmPvrPlay_NotifyingFunction_eTimeSet :
            if( BrcmPvrPlay_Status_ePlayTimeSet
                != e_brcm_pvr_play_status
              )
            {
                BDBG_WRN( ( "%s (0x%x) TimeSet() possibly failed (0x%08x)", __FUNCTION__, e_brcm_pvr_play_notifying_function, e_brcm_pvr_play_status ) ) ;
            }
            break ;

        case BrcmPvrPlay_NotifyingFunction_eSpeedSet :
            if( BrcmPvrPlay_Status_ePlaySpeedSet
                != e_brcm_pvr_play_status
              )
            {
                BDBG_WRN( ( "%s (0x%x) SpeedSet() possibly failed (0x%08x)", __FUNCTION__, e_brcm_pvr_play_notifying_function, e_brcm_pvr_play_status ) ) ;
            }
            break ;

        case BrcmPvrPlay_NotifyingFunction_ePlayTask :
            if( BrcmPvrPlay_Status_ePlayEndOfFile
                == e_brcm_pvr_play_status
              )
            {
                /* reached the end of file on a playback */
                XL_DisplayEndDetectorEventExecute(
                    xconnection
                    , XL_DisplayEndDetectorEvent_Eof
                    ) ;

                BDBG_WRN( ( "%s (0x%x) End of file (off disk)", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;
				BCMEndOfDiskFile(xconnection);
            }
            else if( BrcmPvrPlay_Status_ePlayEndRecordChase
                     == e_brcm_pvr_play_status
                   )
            {
                XL_DisplayEndDetectorEventExecute(
                    xconnection
                    , XL_DisplayEndDetectorEvent_Eoc
                    ) ;
				BCMEndOfDiskFile(xconnection);
                BDBG_WRN( ( "%s (0x%x) End of chase (off disk)", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;
            }
            else if( BrcmPvrPlay_Status_ePlayBeginOfFile
                     == e_brcm_pvr_play_status
                   )
            {
                XL_DisplayEndDetectorEventExecute(
                    xconnection
                    , XL_DisplayEndDetectorEvent_Bof
                    ) ;

                BDBG_WRN( ( "%s (0x%x) Beginning of file (off disk)", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;
				BCMBeginOfDiskFile(xconnection);

            }
            else if( BrcmPvrPlay_Status_eErrorPlayFileReadFailure
                     == e_brcm_pvr_play_status
                   )
            {
                BDBG_ERR( ( "\n\n%s (0x%x) ERROR: Failure to read data off disk\n", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;
            }
            else if( BrcmPvrPlay_Status_eError
                     <= e_brcm_pvr_play_status
                   )
            {
                BDBG_ERR( ( "\n\n%s (0x%x) An error has occurred during playback 0x%08x\n", __FUNCTION__, e_brcm_pvr_play_notifying_function, e_brcm_pvr_play_status ) ) ;
            }
            break ;

        default :
            break ;
    }

    switch( e_brcm_pvr_play_notifying_function )
    {
        case BrcmPvrPlay_NotifyingFunction_eDataRetrieve :
        case BrcmPvrPlay_NotifyingFunction_eOpen :
        case BrcmPvrPlay_NotifyingFunction_eClose :
        case BrcmPvrPlay_NotifyingFunction_eStart :
        case BrcmPvrPlay_NotifyingFunction_eStop :
        case BrcmPvrPlay_NotifyingFunction_eFlush :
        case BrcmPvrPlay_NotifyingFunction_eResolutionSet :
        case BrcmPvrPlay_NotifyingFunction_eTimeSet :
        case BrcmPvrPlay_NotifyingFunction_eSpeedSet :
            if( e_brcm_pvr_play_notifying_function
                == ( e_brcm_pvr_play_notifying_function
                     & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                   )
              )
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    &= ~( BRCM_XTV_LITE_STATUS_WAIT
                          | ( unsigned int )e_brcm_pvr_play_notifying_function
                        ) ;

                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.e_brcm_pvr_play_status
                    = e_brcm_pvr_play_status ;

                BrcmEvent_Set(
                    pst_brcm_xtv_lite_state_connection->h_brcm_event_state
                    ) ;
            }

            break ;

        case BrcmPvrPlay_NotifyingFunction_ePlayTask :
            break ;

        case BrcmPvrPlay_NotifyingFunction_ePositionSet :
            /* this isn't called by XTV Lite */
            BDBG_ERR( ( "%s (0x%x) PositionSet() unexpected notification", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;
            return BrcmPvrPlay_Status_eErrorParam ;

        default :
            BDBG_ERR( ( "%s (0x%x) Unrecognised notification", __FUNCTION__, e_brcm_pvr_play_notifying_function ) ) ;
            return BrcmPvrPlay_Status_eErrorParam ;
    }

    return BrcmPvrPlay_Status_eOK ;
}

XL_STATUS balvcr_PlayOpen(
    XCONNECTION xconnection
    , XUCHAR *sz_file_name
    , XULONG *pul_file_tag
    , XULONG ul_decoder
    , XULONG ul_demux
    , XUSHORT us_num_pid_list
    , XL_PID *xl_pid_list
)
{
    unsigned long ul_channel_playback ;
    unsigned int ui_channel_playback_count ;
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    unsigned long ul_sizeof_custom ;
    unsigned long ul_id ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_STATUS xl_status ;
    BrcmFile_OperationsInitParams_XtvFs_st
        st_brcm_file_ops_init_params_xtvfs ;
    BrcmPvrPlay_OpenParams_st st_brcm_pvr_play_open_params ;
    BrcmPvrPlay_Open_File_st st_brcm_pvr_play_open_file ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eOpen ) ) ;

    ( void )pul_file_tag ;

	
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 10));

    if( XL_OK
        != BrcmXtvLite_GetPlaybackChannelFromDemux(
            ul_demux
            , &ul_channel_playback
            )
      )
    {
		BDBG_MSG( ( "%s (%d)", __FUNCTION__, 15));
        return XL_ERROR ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 20));

    BXPT_Playback_GetTotalChannels(
        GetBXPT( )
        , &ui_channel_playback_count
        ) ;
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 30));

    if( ( ul_channel_playback + 1 )
        >= BXPT_PB_PARSER( ui_channel_playback_count )
      )
    {
        BDBG_ERR( ( "%s: Invalid playback channel for trick mode=0x%x", __FUNCTION__, ul_channel_playback + 1 ) ) ;

        return XL_ERROR ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 40));

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrPlay ;
    ul_sizeof_custom = 0 ;
    ul_id = ul_demux ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Create(
                 xconnection
                 , ul_id
                 , ( const char * )sz_file_name
                 , ul_sizeof_custom
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 50));

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eError
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 60));

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* this XCONNECTION has previously been opened */
        xl_status
            = BrcmXtvLite_PidListProcess_Validate(
                &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                , us_num_pid_list
                , xl_pid_list
                ) ;

		BDBG_ERR(("xl_status = %d", xl_status));

        if( sz_file_name )
        {
            if( 0
                != strcmp(
                    pst_brcm_xtv_lite_state->sz_file_name
                    , ( const char * )sz_file_name
                    )
              )
            {
                xl_status = XL_ERROR ;
            }
        }

        /* is this still an error, should it be closed before open again? */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;
		BDBG_ERR(("%s (%d)", __FUNCTION__, 65));
        return xl_status ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 70));

    xl_status
        = BrcmXtvLite_Operations_BrcmPvrPlay_Get(
            pst_brcm_xtv_lite_state_connection
            ) ;
    if( XL_OK != xl_status )
    {
        return xl_status ;
    }

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_tuner
        = 0 ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_decoder
        = ul_decoder ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ul_demux
        = ul_demux ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_display_created
        = 0 ;
    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.f_audio_created
        = 0 ;

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        |= BrcmXtvLite_Status_eNotifyOpen ;

    BrcmMemory_Set(
        &st_brcm_pvr_play_open_params
        , 0
        , sizeof( BrcmPvrPlay_OpenParams_st )
        ) ;

    st_brcm_pvr_play_open_params.pfn_brcm_pvr_play_data_resolve
        = ( BrcmPvrPlay_DataResolve_ft )&BrcmPvrPlay_DataResolve_XtvLite ;
    st_brcm_pvr_play_open_params.pv_brcm_pvr_play_data_resolve_state
        = ( void * )e_brcm_xtv_lite_state_type ;

    st_brcm_pvr_play_open_params.pfn_brcm_pvr_play_status_notify
        = ( BrcmPvrPlay_StatusNotify_ft )&BrcmPvrPlay_StatusNotify_XtvLite ;
    st_brcm_pvr_play_open_params.pv_brcm_pvr_play_status_notify_state
        = pst_brcm_xtv_lite_state_connection ;

    st_brcm_pvr_play_open_file.e_brcm_pvr_play_file_mode
        = BrcmPvrPlay_FileMode_eSingle ;
    st_brcm_pvr_play_open_file.pv_file_id = sz_file_name ;
    st_brcm_pvr_play_open_file.ul_max_duration = 0 ;

    st_brcm_file_ops_init_params_xtvfs.f_xtvfs_init = 0 ;

    st_brcm_pvr_play_open_file.pfn_brcm_file_operations_init
        = ( BrcmFile_OperationsInit_ft )&BrcmFile_OperationsInit_XtvFs ;
    st_brcm_pvr_play_open_file.h_brcm_file_operations_init_params
        = ( BrcmFile_OperationsInitParams_ht )0 ;

    st_brcm_pvr_play_open_params.pst_brcm_pvr_play_open_file
        = &st_brcm_pvr_play_open_file ;
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 80));

    if( BrcmPvrPlay_Status_eError
        <= ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_open )(
                pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.h_brcm_pvr_play_operations_state
                , ( void * )xconnection
                , &st_brcm_pvr_play_open_params
                )
     )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }

    if( BrcmPvrPlay_Status_eError
        <= BrcmXtvLite_WaitForNotification(
               pst_brcm_xtv_lite_state_connection
               )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_UnlockAndDestroy(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        return XL_ERROR ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 90));

    if( XL_OK
        != BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , us_num_pid_list
            , xl_pid_list
            , &BrcmPvrPlay_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        balvcr_PlayClose( xconnection ) ;

        return XL_ERROR ;
    }

    if( XL_OK
        != XL_CaOpenExecute(
            xconnection
            , 0 /* don't care */
            , ul_channel_playback
            , XL_PathType_Play
            )
      )
    {
        pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
            |= BrcmXtvLite_Status_eError ;

        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        balvcr_PlayClose( xconnection ) ;

        return XL_ERROR ;
    }
	BDBG_MSG( ( "%s (%d)", __FUNCTION__, 90));

    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
        = BrcmXtvLite_Status_eReady ;

    if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom )
    {
        BrcmXtvLite_BrcmPvrPlay_ValidateDataRetrieved(
            xconnection
            , ( Brcm_Data_st * )pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom
            , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , pst_brcm_xtv_lite_state_connection
            ) ;

        pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom
            = 0 ;
    }

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    BDBG_MSG( ( "%s complete (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eOpen ) ) ;

    return XL_OK ;
}

XL_STATUS balvcr_PlayClose(
    XCONNECTION xconnection
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eClose ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrPlay ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    if( BrcmXtvLite_Status_eStarted
        & pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        /* relinquish control of the state */
        BrcmXtvLite_State_X_Unlock(
            xconnection
            , e_brcm_xtv_lite_state_type
            ) ;

        if( XL_OK != balvcr_PlayStop( xconnection ) )
        {
            return XL_ERROR ;
        }

        /* restart to get a correct state (of affairs) */
        return balvcr_PlayClose( xconnection ) ;
    }

    if( BrcmXtvLite_Status_eUninited
        != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
      )
    {
        if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.h_brcm_pvr_play_operations_state )
        {
            if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
                && pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_close
              )
            {
                BrcmXtvLite_PidListProcess_ClearAll(
                    &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
                    , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
                    , &BrcmPvrPlay_PidProcess_XtvLite
                    , pst_brcm_xtv_lite_state_connection
                    ) ;

                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    |= BrcmXtvLite_Status_eNotifyClose ;

                ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.st_brcm_pvr_play_operations.pfn_brcm_pvr_play_close )(
                    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.h_brcm_pvr_play_instance_state
                    , BrcmPvrPlay_Close_eDirect
                    , BrcmPvrPlay_FreeRetrievedDataOnClose_eImplicitly
                    ) ;

                if( BrcmPvrPlay_Status_eError
                    <= BrcmXtvLite_WaitForNotification(
                           pst_brcm_xtv_lite_state_connection
                           )
                  )
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        |= BrcmXtvLite_Status_eError ;
                }
                else
                {
                    pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                        = BrcmXtvLite_Status_eUninited ;
                }
            }
            else
            {
                pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                    = BrcmXtvLite_Status_eUninited ;
            }
        }
        else
        {
            pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status
                = BrcmXtvLite_Status_eUninited ;
        }
    }

    XL_CaCloseExecute( xconnection, XL_PathType_Play ) ;

    BrcmXtvLite_State_X_UnlockAndDestroy(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return XL_OK ;
}

XL_STATUS XL_PlayAudioStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eAudioReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eAudioStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_audio_start
                )
            , ( void * )BrcmPvrPlay_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    return xl_status ;
}

XL_STATUS XL_PlayVideoStart(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eStart ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eVideoReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eVideoStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_video_start
                )
            , ( void * )BrcmPvrPlay_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    return xl_status ;
}

XL_STATUS balvcr_PlayStart(
    XCONNECTION xconnection
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    unsigned int f_audio ;
    unsigned int f_video ;
    unsigned int ui ;
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eStart ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrPlay )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_ePvrPlay
            ) ;

    /* assume by default that there is neither audio nor video */
    f_audio = 0 ;
    f_video = 0 ;

    for( ui = 0 ;
         ui < pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list ;
         ui += 1
       )
    {
        switch( pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list[ ui ].e_brcm_pid_type )
        {
            case BrcmPid_Type_eAudio :
                if( 0
                    != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list[ ui ].us_pid
                  )
                {
                    f_audio = 1 ;
                }
                break ;

            case BrcmPid_Type_eVideo :
                if( 0
                    != pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list[ ui ].us_pid
                  )
                {
                    f_video = 1 ;
                }
                break ;

            default :
                break ;
        }
    }

    BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_ePvrPlay ) ;

    if( !f_audio && !f_video )
    {
        /* no audio and no video, nothing to do */
        return XL_ERROR ;
    }

    if( f_audio && !f_video )
    {
        /* audio only */
        return XL_PlayAudioStart( xconnection ) ;
    }

    if( !f_audio && f_video )
    {
        /* video only */
        return XL_PlayVideoStart( xconnection ) ;
    }

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eStart
            , BrcmXtvLite_Status_eReady
            , BrcmXtvLite_Status_eNotifyStart
            , BrcmXtvLite_Status_eStarted
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_start
                )
            , ( void * )BrcmPvrPlay_Start_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eErrorPlayVideoInfoUnsupported
        == e_brcm_status
      )
    {
        BDBG_ERR( ( "%s: Video Info Unsupported", __FUNCTION__ ) ) ;
    }
    else if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( Brcm_Status_eError <= e_brcm_status )
    {
        return xl_status ;
    }

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrPlay )
           )
      )
    {
        return xl_status ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_ePvrPlay
            ) ;

    if( pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom )
    {
        BrcmXtvLite_BrcmPvrPlay_ValidateDataRetrieved(
            xconnection
            , ( Brcm_Data_st * )pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom
            , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , pst_brcm_xtv_lite_state_connection
            ) ;

        pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_play.pv_custom
            = 0 ;
    }

    BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_ePvrPlay ) ;

    BDBG_MSG( ( "%s complete (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eOpen ) ) ;

    return xl_status ;
}

XL_STATUS balvcr_PlayStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_stop
                )
            , ( void * )BrcmPvrPlay_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( XL_OK == xl_status )
    {
        XL_DisplayEndDetectorEventExecute(
            xconnection
            , XL_DisplayEndDetectorEvent_Stop
            ) ;
    }

    return xl_status ;
}

XL_STATUS XL_PlayAudioStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eAudioStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eAudioReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_audio_stop
                )
            , ( void * )BrcmPvrPlay_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS XL_PlayVideoStop(
    XCONNECTION xconnection
    )
{
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eStop ) ) ;

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eStop
            , BrcmXtvLite_Status_eVideoStarted
            , BrcmXtvLite_Status_eNotifyStop
            , BrcmXtvLite_Status_eVideoReady
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_video_stop
                )
            , ( void * )BrcmPvrPlay_Stop_eDirect
            , 0
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed", __FUNCTION__ ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS balvcr_PlaySetPosition(
    XCONNECTION xconnection
    , XLONG l_time_offset
    , XL_SEEK_MODE xl_seek_mode
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmX_Function_XtvLite_ft *ppfn_brcm_x_function_xtv_lite ;
    BrcmX_Function_XtvLite_ft pfn_brcm_x_function_xtv_lite ;
    XULONG xulong_time_offset_start ;
    XULONG xulong_time_offset_end ;
    XULONG xulong_time_offset_display ;
    BrcmPacketNumber_st st_brcm_packet_number_start ;
    BrcmPacketNumber_st st_brcm_packet_number_end ;
    BrcmPacketNumber_st st_brcm_packet_number_display ;
    BrcmPvrPlay_SeekMode_et e_brcm_pvr_play_seek_mode ;
    BrcmXtvLite_Status_et e_brcm_xtv_x_status_notified ;
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;
#if !defined( OLD_XTVLITE )
    XLONG ul_time_offset ;
#endif /* !defined( OLD_XTVLITE ) */

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eTimeSet ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrPlay )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_ePvrPlay
            ) ;

    e_brcm_xtv_x_status_notified
        = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;

    ppfn_brcm_x_function_xtv_lite
        = ( BrcmX_Function_XtvLite_ft * )(
             ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
             + BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                 BrcmPvrPlay_Operations_st
                 , pfn_brcm_pvr_play_time_get
                 )
             ) ;

    pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eStart
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&xulong_time_offset_start
            ) ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eEnd
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&xulong_time_offset_end
            ) ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eCurrent
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&xulong_time_offset_display
            ) ;

    ppfn_brcm_x_function_xtv_lite
        = ( BrcmX_Function_XtvLite_ft * )(
             ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
             + BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                 BrcmPvrPlay_Operations_st
                 , pfn_brcm_pvr_play_position_get
                 )
             ) ;

    pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eStart
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&st_brcm_packet_number_start
            ) ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eEnd
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&st_brcm_packet_number_end
            ) ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eCurrent
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&st_brcm_packet_number_display
            ) ;

    BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_ePvrPlay ) ;

    BDBG_MSG( (
               "%s (0x%x): start: time=%dmsecs; packet=0x%08x_%08x"
               , __FUNCTION__
               , BrcmPvrPlay_NotifyingFunction_eTimeSet
               , xulong_time_offset_start
               , Brcm64_Unsigned_GetHigh( &st_brcm_packet_number_start )
               , Brcm64_Unsigned_GetLow( &st_brcm_packet_number_start )
               ) ) ;

    BDBG_MSG( (
               "%s (0x%x): end: time=%dmsecs; packet=0x%08x_%08x"
               , __FUNCTION__
               , BrcmPvrPlay_NotifyingFunction_eTimeSet
               , xulong_time_offset_end
               , Brcm64_Unsigned_GetHigh( &st_brcm_packet_number_end )
               , Brcm64_Unsigned_GetLow( &st_brcm_packet_number_end )
               ) ) ;

    Brcm64_Unsigned_Subtract(
        &st_brcm_packet_number_end
        , &st_brcm_packet_number_end
        , &st_brcm_packet_number_start
        ) ;

    BDBG_MSG( (
               "%s (0x%x): duration: time=%dmsecs; packet=0x%08x_%08x"
               , __FUNCTION__
               , BrcmPvrPlay_NotifyingFunction_eTimeSet
               , xulong_time_offset_end - xulong_time_offset_start
               , Brcm64_Unsigned_GetHigh( &st_brcm_packet_number_end )
               , Brcm64_Unsigned_GetLow( &st_brcm_packet_number_end )
               ) ) ;

    BDBG_MSG( (
               "%s (0x%x): display: time=%dmsecs; packet=0x%08x_%08x"
               , __FUNCTION__
               , BrcmPvrPlay_NotifyingFunction_eTimeSet
               , st_brcm_packet_number_display
               , Brcm64_Unsigned_GetHigh( &st_brcm_packet_number_display )
               , Brcm64_Unsigned_GetLow( &st_brcm_packet_number_display )
               ) ) ;

#if defined( OLD_XTVLITE )
    switch( xl_seek_mode )
    {
        case XL_SEEK_ABSOLUTE :
            e_brcm_pvr_play_seek_mode = BrcmPvrPlay_SeekMode_eAbsolute ;
            break ;
        case XL_SEEK_FORWARD :
            e_brcm_pvr_play_seek_mode = BrcmPvrPlay_SeekMode_eForward ;
            break ;
        case XL_SEEK_BACKWARD :
            e_brcm_pvr_play_seek_mode = BrcmPvrPlay_SeekMode_eBackward ;
            break ;
        default :
            return XL_ERROR ;
    }
#else /* !defined( OLD_XTVLITE ) */
    if( 0 > l_time_offset )
    {
        if( XL_SEEK_START == xl_seek_mode )
        {
            /* See IMS110001 - cannot go backwards before start!
            *  Agreed that although the logic of a successful
            *  set position before start is wrong there is a NDS requirement
            *  to succeed. Change the logic here in xtvlite rather than
            *  change the stack.
            */
            l_time_offset = 0 ;
            /* return XL_ERROR ; */
        }

        /* direction handled by Seek Mode */
        ul_time_offset = -l_time_offset ;
    }
    else
    {
        if( ( XL_SEEK_END == xl_seek_mode ) && ( l_time_offset ) )
        {
            /* See IMS110001 - cannot go forwards from end!!
            *  Agreed that although the logic of a successful
            *  set position after end is wrong there is a NDS requirement
            *  to succeed. Change the logic here in xtvlite rather than
            *  change the stack.
            */
            l_time_offset = 0 ;
            /* return XL_ERROR ; */
        }

        ul_time_offset = l_time_offset ;
    }

    switch( xl_seek_mode )
    {
        case XL_SEEK_START :
            e_brcm_pvr_play_seek_mode = BrcmPvrPlay_SeekMode_eStart ;
            break ;
        case XL_SEEK_CURRENT :
            if( 0 > l_time_offset )
            {
                e_brcm_pvr_play_seek_mode
                    = BrcmPvrPlay_SeekMode_eBackward ;
            }
            else
            {
                e_brcm_pvr_play_seek_mode
                    = BrcmPvrPlay_SeekMode_eForward ;
            }
            break ;
        case XL_SEEK_END :
            e_brcm_pvr_play_seek_mode = BrcmPvrPlay_SeekMode_eEnd ;
            break ;
        default :
            return XL_ERROR ;
    }
#endif /* defined( OLD_XTVLITE ) */

    if( ( ( BrcmPvrPlay_SeekMode_eAbsolute
            == e_brcm_pvr_play_seek_mode
          )
          || ( BrcmPvrPlay_SeekMode_eStart
               == e_brcm_pvr_play_seek_mode
             )
        )
        && ( xulong_time_offset_display == ul_time_offset )
      )
    {
        BDBG_MSG( (
                   "%s (0x%x): TimeSet(display=%d)==current; nothing to do"
                   , __FUNCTION__
                   , BrcmPvrPlay_NotifyingFunction_eTimeSet
                   , ul_time_offset
                   ) ) ;

        return XL_OK ;
    }

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eTimeSet
            , e_brcm_xtv_x_status_notified
            , BrcmXtvLite_Status_PvrPlay_eNotifyPositionSet
            , e_brcm_xtv_x_status_notified
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_time_set
                )
            , ( void * )e_brcm_pvr_play_seek_mode
            , ( void * )ul_time_offset
            , 0
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed for Time (0x%08x, mode:%d)", __FUNCTION__, ul_time_offset, e_brcm_pvr_play_seek_mode ) ) ;
    }
    else
    {
        if( 0
            != ( pst_brcm_xtv_lite_state
                 = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrPlay )
               )
          )
        {
            pst_brcm_xtv_lite_state_connection
                = BrcmXtvLite_State_Connection_X_Get(
                    pst_brcm_xtv_lite_state
                    , BrcmXtvLite_State_Type_ePvrPlay
                    ) ;

            e_brcm_xtv_x_status_notified
                = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;

            ppfn_brcm_x_function_xtv_lite
                = ( BrcmX_Function_XtvLite_ft * )(
                     ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
                     + BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                         BrcmPvrPlay_Operations_st
                         , pfn_brcm_pvr_play_time_get
                         )
                     ) ;

            pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

            e_brcm_status
                = ( *pfn_brcm_x_function_xtv_lite )(
                    pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
                    , ( void * )BrcmPvrPlay_SeekMode_eCurrent
                    , ( void * )BrcmPvrPlay_PositionType_eDisplay
                    , ( void * )&xulong_time_offset_display
                    ) ;

            BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_ePvrPlay ) ;

            BDBG_MSG( (
                       "%s (0x%x): TimeGet(display=%d)"
                       , __FUNCTION__
                       , BrcmPvrPlay_NotifyingFunction_eTimeSet
                       , xulong_time_offset_display
                       ) ) ;
        }
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XL_STATUS balvcr_PlaySetSpeed(
    XCONNECTION xconnection
#if defined( OLD_XTVLITE )
    , XULONG ul_speed
    , XL_SEEK_MODE xl_seek_mode_direction
#else /* !defined( OLD_XTVLITE ) */
    , XLONG l_speed
#endif /* defined( OLD_XTVLITE ) */
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmSpeed_st st_brcm_speed ;
    BrcmX_Function_XtvLite_ft *ppfn_brcm_x_function_xtv_lite ;
    BrcmX_Function_XtvLite_ft pfn_brcm_x_function_xtv_lite ;
    BrcmSpeed_st st_brcm_speed_current ;
    BrcmXtvLite_Status_et e_brcm_xtv_x_status_notified ;
#if !defined( OLD_XTVLITE )
    XULONG ul_speed ;
#endif /* !defined( OLD_XTVLITE ) */
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eSpeedSet ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrPlay )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_ePvrPlay
            ) ;

    e_brcm_xtv_x_status_notified
        = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;

    ppfn_brcm_x_function_xtv_lite
        = ( BrcmX_Function_XtvLite_ft * )(
             ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
             + BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                 BrcmPvrPlay_Operations_st
                 , pfn_brcm_pvr_play_speed_get
                 )
             ) ;

    pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )&st_brcm_speed_current
            , 0
            , 0
            ) ;

    BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_ePvrPlay ) ;

#if defined( OLD_XTVLITE )
    if( XL_SEEK_BACKWARD == xl_seek_mode_direction )
    {
        st_brcm_speed.e_brcm_speed_direction
            = BrcmSpeed_Direction_eReverse ;
    }
    else
    {
        st_brcm_speed.e_brcm_speed_direction
            = BrcmSpeed_Direction_eForward ;
    }
#else /* !defined( OLD_XTVLITE ) */
    if( l_speed < 0 )
    {
        st_brcm_speed.e_brcm_speed_direction
            = BrcmSpeed_Direction_eReverse ;

        /* direction handle by Speed Direction */
        ul_speed = -l_speed ;
    }
    else
    {
        st_brcm_speed.e_brcm_speed_direction
            = BrcmSpeed_Direction_eForward ;

        ul_speed = l_speed ;
    }
#endif /* defined( OLD_XTVLITE ) */

    if( ( XL_SPEED_NORMAL == ul_speed )
        && ( BrcmSpeed_Direction_eForward
             == st_brcm_speed.e_brcm_speed_direction
           )
      )
    {
        st_brcm_speed.ul_brcm_speed
            = BRCM_SPEED_NORMAL_C ;
    }
    else if( XL_SPEED_PAUSE == ul_speed )
    {
        st_brcm_speed.ul_brcm_speed
            = BRCM_SPEED_PAUSE_C ;
    }
    else
    {
        st_brcm_speed.ul_brcm_speed
            = ( ul_speed * BRCM_SPEED_x1_C ) / XL_SPEED_NORMAL ;
    }

    if( ( ( st_brcm_speed_current.e_brcm_speed_direction
            == st_brcm_speed.e_brcm_speed_direction
          )
          && ( st_brcm_speed.ul_brcm_speed
               == st_brcm_speed_current.ul_brcm_speed
             )
        )
       || ( ( BrcmSpeed_Direction_eHardPause
              == st_brcm_speed_current.e_brcm_speed_direction
            )
            && ( BRCM_SPEED_PAUSE_C == st_brcm_speed.ul_brcm_speed )
          )
      )
    {
        /* requesting to set the same speed is an error condition
         * but we need to return success
         */
        BDBG_ERR( ( "%s: Speed (%d, dir:0x%x) Same As Current", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;

        xl_status
            = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

        return xl_status ;
    }

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eSpeedSet
            , e_brcm_xtv_x_status_notified
            , BrcmXtvLite_Status_PvrPlay_eNotifySpeedSet
            , e_brcm_xtv_x_status_notified
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_speed_set
                )
            , &st_brcm_speed
            , 0
            , 0
            ) ;

    if( ( BrcmPvrPlay_Status_eErrorPlaySpeedUnsupported == e_brcm_status )
        || ( Brcm_Status_eErrorNotSupported == e_brcm_status )
      )
    {
        BDBG_ERR( ( "%s: Speed (%d, dir:0x%x) Unsupported", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;
    }
    else if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed for Speed (%d, dir:0x%x)", __FUNCTION__, ul_speed, st_brcm_speed.e_brcm_speed_direction ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    if( ( XL_OK == xl_status )
        && ( BRCM_SPEED_PAUSE_C != st_brcm_speed.ul_brcm_speed )
      )
    {
        XL_DisplayEndDetectorEventExecute(
            xconnection
            , XL_DisplayEndDetectorEvent_Start
            ) ;
    }

    return xl_status ;
}


XL_STATUS balvcr_PlayPidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s(0x%08x: 0x%x;%d)", __FUNCTION__, xconnection, ui_pid, xl_pid_type ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrPlay ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmPvrPlay_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return xl_status ;
}



XL_STATUS balvcr_RecordPidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    BDBG_ERR( ( "%s(0x%08x: 0x%x:0x%x;%d)", __FUNCTION__, xconnection, ui_pid, ui_ecm_pid, xl_pid_type ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrRecord )
           )
      )
    {
		BDBG_ERR(("%s : 10", __FUNCTION__));
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_ePvrRecord
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmLive_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , BrcmXtvLite_State_Type_ePvrRecord
        ) ;

    return xl_status ;
}


#define XTV_LITE_PLAY_AUDIO_ONLY 0x1
#define XTV_LITE_PLAY_VIDEO_ONLY 0x2
#define XTV_LITE_PLAY_BOTH_AUDIO_AND_VIDEO \
    ( XTV_LITE_PLAY_AUDIO_ONLY | XTV_LITE_PLAY_VIDEO_ONLY )

XL_STATUS XL_PlayPidSet(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s(0x%08x: 0x%x;%d)", __FUNCTION__, xconnection, ui_pid, xl_pid_type ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrPlay ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Set(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmPvrPlay_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return xl_status ;
}

XL_STATUS XL_PlayPidClear(
    XCONNECTION xconnection
    , unsigned int ui_pid
    , unsigned int ui_ecm_pid
    , XL_PID_TYPE xl_pid_type
    )
{
    BrcmXtvLite_State_Type_et e_brcm_xtv_lite_state_type ;
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_PID xl_pid ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s(0x%08x: 0x%x;%d)", __FUNCTION__, xconnection, ui_pid, xl_pid_type ) ) ;

    e_brcm_xtv_lite_state_type = BrcmXtvLite_State_Type_ePvrPlay ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find(
                 xconnection
                 , e_brcm_xtv_lite_state_type
                 )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , e_brcm_xtv_lite_state_type
            ) ;

    xl_pid.pid = ui_pid ;
    xl_pid.ecmPid = ui_ecm_pid ;
    xl_pid.pidType = xl_pid_type ;

    xl_status
        = BrcmXtvLite_PidListProcess_Clear(
            &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.ui_num_brcm_pid_list
            , &pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.pst_brcm_pid_list
            , 1
            , &xl_pid
            , &BrcmPvrPlay_PidProcess_XtvLite
            , pst_brcm_xtv_lite_state_connection
            ) ;

    BrcmXtvLite_State_X_Unlock(
        xconnection
        , e_brcm_xtv_lite_state_type
        ) ;

    return xl_status ;
}

XL_STATUS XL_PlaySetResolution(
    XCONNECTION xconnection
    , XL_ENCODING_TYPE xl_encoding_type
    , XL_FRAME_RATE xl_frame_rate
    )
{
    BrcmVideo_Resolution_et e_brcm_video_resolution ;
    BrcmVideo_FrameRate_et e_brcm_video_frame_rate ;
    BrcmVideo_FrameType_et e_brcm_video_frame_type ;
    Brcm_Status_et e_brcm_status ;
    XL_STATUS xl_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eResolutionSet ) ) ;

    e_brcm_video_resolution
        = ( ( xl_encoding_type == XL_ENCODING_MPEG2_SD )
            || ( xl_encoding_type == XL_ENCODING_AVC_SD )
          )
          ? BrcmVideo_Resolution_eSD : BrcmVideo_Resolution_eHD ;

    e_brcm_video_frame_rate = BrcmVideo_FrameRate_eUnknown ;
    e_brcm_video_frame_type = BrcmVideo_FrameType_eUnknown ;

    switch( xl_frame_rate )
    {
        case XL_FRAME_RATE_UNKNOWN :
            break ;

        case XL_FRAME_RATE_23_976 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e23_976 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eInterlaced ;
            break ;

        case XL_FRAME_RATE_24 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e24 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eInterlaced ;
            break ;

        case XL_FRAME_RATE_25 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e25 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eInterlaced ;
            break ;

        case XL_FRAME_RATE_29_97 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e29_97 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eInterlaced ;
            break ;

        case XL_FRAME_RATE_30 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e30 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eInterlaced ;
            break ;

        case XL_FRAME_RATE_50 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e50 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eProgressive ;
            break ;

        case XL_FRAME_RATE_59_94 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e59_94 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eProgressive ;
            break ;

        case XL_FRAME_RATE_60 :
            e_brcm_video_frame_rate = BrcmVideo_FrameRate_e60 ;
            e_brcm_video_frame_type = BrcmVideo_FrameType_eProgressive ;
            break ;

        default :
            return XL_ERROR ;
    }

    e_brcm_status
        = XL_XFunc(
            xconnection
            , BrcmXtvLite_State_Type_ePvrPlay
            , BrcmPvrPlay_NotifyingFunction_eResolutionSet
            , BrcmXtvLite_Status_eUninited
            , BrcmXtvLite_Status_PvrPlay_eNotifyResolutionSet
            , BrcmXtvLite_Status_eUninited
            , BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                BrcmPvrPlay_Operations_st
                , pfn_brcm_pvr_play_video_resolution_set
                )
            , ( void * )e_brcm_video_resolution
            , ( void * )e_brcm_video_frame_rate
            , ( void * )e_brcm_video_frame_type
            ) ;

    if( BrcmPvrPlay_Status_eError <= e_brcm_status )
    {
        BDBG_ERR( ( "%s: Failed for Resolution %d", __FUNCTION__, e_brcm_video_resolution ) ) ;
    }

    xl_status
        = ( Brcm_Status_eError <= e_brcm_status ) ? XL_ERROR : XL_OK ;

    return xl_status ;
}

XCONNECTION XL_PlayXconnection(
    BrcmVideo_Format_et e_brcm_video_format
    , BrcmVideo_Resolution_et e_brcm_video_resolution
    , BrcmAudio_Format_et e_brcm_audio_format
    , unsigned int ui_decoder
    , unsigned int ui_band_parser
    )
{
    XCONNECTION xconnection ;

    xconnection = 0 ;
    xconnection += XCONNECTION_CLASS_SET( XCONNECTION_CLASS_INTERNAL ) ;
    xconnection += XCONNECTION_DECODER_SET( ui_decoder ) ;
    xconnection += XCONNECTION_BAND_PARSER_SET( ui_band_parser ) ;
    xconnection += XCONNECTION_BAND_INPUT_SET(
                    XCONNECTION_BAND_INPUT_PLAYBACK
                    ) ;
    xconnection += XCONNECTION_VIDEO_ENCODING_SET( e_brcm_video_format ) ;
    xconnection += XCONNECTION_VIDEO_RESOLUTION_SET(
                    e_brcm_video_resolution
                    ) ;
    xconnection += XCONNECTION_AUDIO_ENCODING_SET( e_brcm_audio_format ) ;

    return xconnection ;
}


XL_STATUS balvcr_PlayGetPosition
	(
	XCONNECTION 	xconnection,
    XL_SEEK_MODE 	xl_seek_mode,
	XULONG 			*pTimePositionMsec
	)
{
    BrcmXtvLite_State_st *pst_brcm_xtv_lite_state ;
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    BrcmX_Function_XtvLite_ft *ppfn_brcm_x_function_xtv_lite ;
    BrcmX_Function_XtvLite_ft pfn_brcm_x_function_xtv_lite ;
    XULONG xulong_time_offset_start ;
    XULONG xulong_time_offset_end ;
    XULONG xulong_time_offset_display ;
    BrcmXtvLite_Status_et e_brcm_xtv_x_status_notified ;
    Brcm_Status_et e_brcm_status ;

    BDBG_MSG( ( "%s (0x%x)", __FUNCTION__, BrcmPvrPlay_NotifyingFunction_eTimeSet ) ) ;

    if( 0
        == ( pst_brcm_xtv_lite_state
             = BrcmXtvLite_State_X_Find( xconnection, BrcmXtvLite_State_Type_ePvrPlay )
           )
      )
    {
        return XL_ERROR ;
    }

    pst_brcm_xtv_lite_state_connection
        = BrcmXtvLite_State_Connection_X_Get(
            pst_brcm_xtv_lite_state
            , BrcmXtvLite_State_Type_ePvrPlay
            ) ;

    e_brcm_xtv_x_status_notified
        = pst_brcm_xtv_lite_state_connection->st_brcm_xtv_lite_state_data_path.e_brcm_xtv_x_status ;

    ppfn_brcm_x_function_xtv_lite
        = ( BrcmX_Function_XtvLite_ft * )(
             ( char * )&pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.aui_brcm_av_operations[ 0 ]
             + BRCM_XTV_LITE_STRUCTURE_ELEMENT_OFFSET(
                 BrcmPvrPlay_Operations_st
                 , pfn_brcm_pvr_play_time_get
                 )
             ) ;

    pfn_brcm_x_function_xtv_lite = *ppfn_brcm_x_function_xtv_lite ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eStart
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&xulong_time_offset_start
            ) ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eEnd
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&xulong_time_offset_end
            ) ;

    e_brcm_status
        = ( *pfn_brcm_x_function_xtv_lite )(
            pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_av.pv_brcm_av_instance_state
            , ( void * )BrcmPvrPlay_SeekMode_eCurrent
            , ( void * )BrcmPvrPlay_PositionType_eDisplay
            , ( void * )&xulong_time_offset_display
            ) ;

    BrcmXtvLite_State_X_Unlock( xconnection, BrcmXtvLite_State_Type_ePvrPlay ) ;


	if (e_brcm_status == Brcm_Status_eOK)
	{
    	switch( xl_seek_mode )
    	{
        	case XL_SEEK_START :
            	*pTimePositionMsec = xulong_time_offset_start;
            	break ;
        	case XL_SEEK_CURRENT :
  				*pTimePositionMsec = xulong_time_offset_display;
            	break ;
        	case XL_SEEK_END :
				*pTimePositionMsec = xulong_time_offset_end;
            	break ;
        	default :
            	return XL_ERROR ;
		}
		return XL_OK;
    }	   	
	else
	{
		BDBG_ERR(("Error %08lx", e_brcm_status));
		return XL_ERROR;

	}
}


/****************************************************************************
 ****************************************************************************/

static BOOLEAN balvcr_GetAudioFormat
	(
	XCONNECTION 			xconnection,
    BrcmAudio_Format_et 	*pe_brcm_audio_format,
    BRAP_DSPCHN_AudioType 	*pbrap_dspchn_audio_type
	)
{
	USHORT		AudioPid;
	UBYTE		AudioPidType;
	BOOLEAN		FullyDefined;
	ULONG		PidCh;
	tDemuxPidStruct	DemuxPids[cMaxPids];
	USHORT	Count;

	BDBG_ENTER(balvcr_GetAudioFormat);

   	*pe_brcm_audio_format = BrcmAudio_Format_eReserved ;
    *pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eMpeg ;
	FullyDefined = FALSE;

	if (BCMDemuxGetAudioPid(xconnection, &Count, &DemuxPids[0]))
	{
		AudioPidType = DemuxPids[0].Type;
		AudioPid = DemuxPids[0].Pid;
		PidCh = DemuxPids[0].PidCh;
		
		switch(AudioPidType)
		{
			case ESD_AUDIO:
			{
			*pe_brcm_audio_format = BrcmAudio_Format_eMPEG2;
			*pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eMpeg ;
			FullyDefined = TRUE;
			};
			break;

			case ESD_AUDIO_AC3:
			{
			*pe_brcm_audio_format = BrcmAudio_Format_eAC3;
			*pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eAc3 ;
			FullyDefined = TRUE;
			};
			break;
	
			case ESD_AUDIO_DOLBY_PLUS:
			{
			*pe_brcm_audio_format = BrcmAudio_Format_eAC3Plus;
			*pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eAc3Plus ;
			FullyDefined = TRUE;
			};
			break;

			case ESD_AUDIO_MPEG4:
			{
			*pe_brcm_audio_format = BrcmAudio_Format_eAAC;
			*pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eAac ;
			FullyDefined = TRUE;
			};
			break;

			case ESD_AUDIO_MPEG4_HE_AAC:
			case ESD_AUDIO_MPEG4_HE_AAC_V2:
			{
			*pe_brcm_audio_format = BrcmAudio_Format_eAAC;
			*pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eAacSbr ;
			FullyDefined = TRUE;
			};
			break;

			case ESD_AUDIO_MPEG2_AAC:
			{
			*pe_brcm_audio_format = BrcmAudio_Format_eAAC;
			*pbrap_dspchn_audio_type = BRAP_DSPCHN_AudioType_eAacSbr ;
			FullyDefined = TRUE;
			};
			break;

			default:
				BDBG_ERR(("Unknown Audio pid type %d", AudioPidType));			
		}
	}
	else
	{
		BDBG_ERR(("balvcr_GetAudioFormat : Audio PID not set. Returning defaults."));

	}

	BDBG_ERR(("Audio format = %d DSP format = %d", *pe_brcm_audio_format,
			  *pbrap_dspchn_audio_type));

	return(FullyDefined);
}


/****************************************************************************
 ****************************************************************************/

static BOOLEAN balvcr_GetVideoFormat
	(
	XCONNECTION 			xconnection,
	BrcmVideo_Format_et 	*pe_brcm_video_format,
	BrcmVideo_Resolution_et	*pe_brcm_video_resolution,
	BrcmVideo_FrameRate_et 	*pe_brcm_video_frame_rate,
    BrcmVideo_FrameType_et 	*pe_brcm_video_frame_type
	)	
{

#define VideoFormatToStr(x) ((x == BrcmVideo_Format_eMPEG2) ? "MPEG2" : "AVC")
#define VideoResToStr(x) ((x == BrcmVideo_Resolution_eSD) ? "SD" : "HD")

	USHORT		VideoPid;
	UBYTE		VideoPidType;
	BOOLEAN		FullyDefined;
	ULONG		PidCh;		
	tDemuxPidStruct	DemuxPids[cMaxPids];
	USHORT			Count;

	BDBG_ENTER(balvcr_GetVideoFormat);

	/* Set eveything to unknown */
	*pe_brcm_video_format     = BrcmVideo_Format_eReserved;
	*pe_brcm_video_resolution = BrcmVideo_Resolution_eUnknown;
	*pe_brcm_video_frame_rate = BrcmVideo_FrameRate_eUnknown;
	*pe_brcm_video_frame_type = BrcmVideo_FrameType_eUnknown;
	FullyDefined = FALSE;

	/* Get the video pid from the Demux */
	if (BCMDemuxGetVideoPid(xconnection, &Count, &DemuxPids[0]))
	{
		VideoPidType = DemuxPids[0].Type;
		VideoPid = DemuxPids[0].Pid;
		PidCh = DemuxPids[0].PidCh;

		switch(VideoPidType)
		{
			case ESD_VIDEO:
			{
             	*pe_brcm_video_format 		= BrcmVideo_Format_eMPEG2 ;
				*pe_brcm_video_resolution 	= BrcmVideo_Resolution_eSD ;
				BDBG_MSG(("Video format = %s Res = %s",  
						VideoFormatToStr(*pe_brcm_video_format),
						VideoResToStr(*pe_brcm_video_resolution)));
				FullyDefined = TRUE;
				
			}
			break;

			case ESD_VIDEO_MPEG4:
			{
            	*pe_brcm_video_format 		= BrcmVideo_Format_eAVC ;
				*pe_brcm_video_resolution 	= BrcmVideo_Resolution_eSD ;
				BDBG_MSG(("Video format = %s Res = %s",  
						VideoFormatToStr(*pe_brcm_video_format),
						VideoResToStr(*pe_brcm_video_resolution)));
				FullyDefined = TRUE;
			}
			break;

			case ESD_VIDEO_MPEG4_HD:
			{
            	*pe_brcm_video_format 		= BrcmVideo_Format_eAVC ;
				*pe_brcm_video_resolution 	= BrcmVideo_Resolution_eHD ;
				BDBG_MSG(("Video format = %s Res = %s",  
						VideoFormatToStr(*pe_brcm_video_format),
						VideoResToStr(*pe_brcm_video_resolution)));
				FullyDefined = TRUE;
			}
			break;

			default:
				BDBG_ERR(("Unknown Video pid type %d", VideoPidType));
		}
	}
	else
	{
		BDBG_ERR(("balvcr_GetAudioFormat : Video PID not set. Returning defaults."));
	}

	BDBG_LEAVE(balvcr_GetVideoFormat);

	return(FullyDefined);
}


/****************************************************************************
 ****************************************************************************/

static XL_STATUS balvcr_GetXConStreamConfig
	(
	XCONNECTION 		Xconn, 
	XL_STREAM_CONFIG 	*pxl_stream_config
	)
{
	USHORT					VideoPid;
	UBYTE					VideoPidType;
	ULONG					PidCh;		
	RATE_PARAMS          	*pRateParams;
	MODULATION_PARAMS_EX 	*pModParams;
	POLARISATION			*pPolar;
	DEVICE_NO 				DemuxNumber;
	DEVICE_NO       		prod_dev; 
	PRODUCER_DEV_TYPE 		prod_type;
	DEVICE_NO         		cons_dev;  
	CONSUMER_DEV_TYPE 		cons_type;
	tDemuxPidStruct	DemuxPids[cMaxPids];
	USHORT			Count;
	
	/* Get the video pid type from the Demux */
	if (BCMDemuxGetVideoPid(Xconn, &Count, &DemuxPids[0]))
	{
		VideoPidType = DemuxPids[0].Type;
		VideoPid = DemuxPids[0].Pid;
		PidCh = DemuxPids[0].PidCh;

		/* Use the video pid type to decide encoding */
		switch(VideoPidType)
		{
			case ESD_VIDEO:
			{
				pxl_stream_config->coding = XL_ENCODING_MPEG2_SD;				
			}
			break;

			case ESD_VIDEO_MPEG4:
			{
 				pxl_stream_config->coding = XL_ENCODING_AVC_SD;				
			}
			break;

			case ESD_VIDEO_MPEG4_HD:
			{
  				pxl_stream_config->coding = XL_ENCODING_AVC_HD;				
			}
			break;

			default:
			{
				BDBG_ERR(("Unknown Video pid type %d", VideoPidType));
			}
		}
		BDBG_ERR(("pxl_stream_config->coding = %d", pxl_stream_config->coding));
	}

	/* We are dealing with MPEG2 transport only */
	pxl_stream_config->transport = XL_TRANSPORT_MPEG2;

	if (BCMDemuxGetDemuxFromXconn(Xconn, &DemuxNumber, &prod_dev, &prod_type, &cons_dev, &cons_type) == 
		BERR_SUCCESS)
	{

		BCMFrontEndGetTuningParams(prod_dev, &pRateParams, &pModParams, &pPolar);

		pxl_stream_config->tuningConfig.frequency = pModParams->frequency;
		pxl_stream_config->tuningConfig.symbol_rate = pRateParams->symbol_rate;

		switch(*pPolar)
		{
			case VERTICAL:
			{
				pxl_stream_config->tuningConfig.polarity = XL_POLARITY_VERTICAL;

			}
			break;

			case HORIZONTAL:
			{
				pxl_stream_config->tuningConfig.polarity = XL_POLARITY_HORIZONTAL;
			}
			break;

			case LHCP:
			{
				pxl_stream_config->tuningConfig.polarity = XL_POLARITY_LHCP;
			}
			break;

			case RHCP:
			{
				pxl_stream_config->tuningConfig.polarity = XL_POLARITY_RHCP;
			}
			break;

			default:
				pxl_stream_config->tuningConfig.polarity = XL_POLARITY_NONE;
		}

		switch(pRateParams->code_rate)
		{
			case FEC_1_2:
			{
				pxl_stream_config->tuningConfig.FEC = XL_FEC_1_2;

			}
			break;

			case FEC_2_3:
			{
				pxl_stream_config->tuningConfig.FEC = XL_FEC_2_3;

			}
			break;

			case FEC_3_4:
			{
				pxl_stream_config->tuningConfig.FEC = XL_FEC_3_4;

			}
			break;

			case FEC_5_6:
			{
				pxl_stream_config->tuningConfig.FEC = XL_FEC_5_6;

			}
			break;

			case FEC_7_8:
			{
				pxl_stream_config->tuningConfig.FEC = XL_FEC_7_8;

			}
			break;

			default :
			{
				pxl_stream_config->tuningConfig.FEC = XL_FEC_NONE;

			}
			break;
		}

		return XL_OK;
	}
	else
	{
		return XL_ERROR;
	}
}



/****************************************************************************
 ****************************************************************************/

XL_STATUS balvcr_SavePmtData
(
	XCONNECTION 	xconnection, 
	USHORT 			data_length, 
	UBYTE 			*pPmtData
)
{
    BrcmXtvLite_State_Connection_st *pst_brcm_xtv_lite_state_connection ;
    XL_STATUS 		xl_status ;
	BERR_Code		RetCode;
    Brcm_Data_st 	st_brcm_data ;

	RetCode = BERR_SUCCESS;
	pst_brcm_xtv_lite_state_connection = NULL;

    xl_status
        = BrcmXtvLite_Operations_BrcmPvrRecord_Get(
            pst_brcm_xtv_lite_state_connection
            ) ;
    if( XL_OK != xl_status )
    {
		BDBG_ERR(("Error getting record state for Xcon %lu", xconnection));
        return XL_ERROR;
    }


	/* Setup the data */
    st_brcm_data.pv_data = pPmtData;
    st_brcm_data.ul_data_size = data_length;
    Brcm64_Unsigned_Set32(
        &st_brcm_data.st_brcm_packet_number
        , ( unsigned long )-1
        ) ; ;	
	
	/* Save it */
    if( BrcmPvrRecord_Status_eError
        <= ( *pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.st_brcm_pvr_record_operations.pfn_brcm_pvr_record_data_save )(
         pst_brcm_xtv_lite_state_connection->u_brcm_xtv_lite_state_av.st_brcm_xtv_lite_state_pvr_record.h_brcm_pvr_record_instance_state
        , &st_brcm_data
        )
     )
    {
        return XL_ERROR;
    }

	return XL_OK;
}


/****************************************************************************
 ****************************************************************************/

static XL_STATUS balvcr_GetXConConfig
( 
	XCONNECTION 			Xconn, 
	XL_XCON_DEVICE_CONFIG 	*pxl_xcon_device_config
)
{
	DEVICE_NO 				DemuxNumber;
	DEVICE_NO       		prod_dev; 
	PRODUCER_DEV_TYPE 		prod_type;
	DEVICE_NO         		cons_dev;  
	CONSUMER_DEV_TYPE 		cons_type;


	/* Get the Xcon info from the Demux */
	if (BCMDemuxGetDemuxFromXconn(Xconn, &DemuxNumber, &prod_dev, &prod_type, &cons_dev, &cons_type) == 
		BERR_SUCCESS)
	{
		pxl_xcon_device_config->demux = DemuxNumber;
		pxl_xcon_device_config->prodDevice = prod_dev;
		switch(prod_type)
		{
			case PDT_SATFRONTEND:
			{
				pxl_xcon_device_config->prodType = XL_DEVICE_TUNER;
			};
			break;

			case PDT_FILE:
			{
				pxl_xcon_device_config->prodType = XL_DEVICE_FILE;
			};
			break;

			default:
			{
				pxl_xcon_device_config->prodType = XL_DEVICE_UNSPECIFIED;
			}
			break;
		}

		pxl_xcon_device_config->consDevice = cons_dev;
		switch(cons_type)
		{
			case CDT_DECODER:
			{
				pxl_xcon_device_config->consType = XL_DEVICE_DECODER;
			}
			break;

			case CDT_FILE:
			{
				pxl_xcon_device_config->consType = XL_DEVICE_FILE;
			}
			break;
			
			default:
			{
				pxl_xcon_device_config->consType = XL_DEVICE_UNSPECIFIED;
			}
			break;
		}
	
		BDBG_MSG(("Xconn = %d Demux = %d Producer = %d/%d Consumer = %d/%d",
			Xconn, pxl_xcon_device_config->demux, 
			pxl_xcon_device_config->prodDevice,pxl_xcon_device_config->prodType,
			pxl_xcon_device_config->consDevice, pxl_xcon_device_config->consType));
				

		return XL_OK;

	}
	else
	{
		return XL_ERROR;
	}

}
