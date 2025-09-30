/*****************************************************************************
*  Copyright (c) Synamedia Limited 2019
*
*  P R O P R I E T A R Y & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Synamedia Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with Synamedia Limited.
*  Use of this material without an express license from Synamedia Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_planner_plugin.c
*  Author                 : ShardaB/Madhusudhan Nagaraju
*  Originated             :
*
*  Description            :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"
#include "xt_t048.h"
#include "systemtime.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "api_upnp.h"
#include "api_cmm.h"
#include "apixdbg.h"

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif

#include "coredbg.h"
#include "enqutils.h"
#include "coretask.h"
#include "upnp_mgr.h"
#include "descutils.h"

#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "ums_cds.h"
#ifdef ENABLE_SYNC_AND_GO
#include "ums_tfm.h"
#endif
#include "ums_cds_callbacks.h"
#include "ums_fmt.h"
#include "ums_scp_tree.h"
#include "ums_scp_tree_stack.h"
#include "ums_srs.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs_dm.h"
#include "content_util.h"
#include "ums_dm_mw_if.h"

#include "ums_dm.h"
#include "ums_dm_init_handler.h"
#include "ums_dm_plugin_common_utils.h"
#ifdef ENABLE_SYNC_AND_GO
#include "ums_tfm_dm_plugin.h"
#include "ums_dm_cds_opt_actions.h"
#endif
#include "ums_dm_planner_plugin.h"
#include "ums_dm_planner_plugin_int.h"
#include "ums_dm_planner_callbacks.h"
#include "ums_dm_planner_plugin_if.h"
#include "ums_dm_db_util.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

#define UNUSED_PARAMETER(x) (x = x)

#define PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS (1)

#define SORT_STRING_START_CHAR         (0x86u) /**< Sort string start == DVB EMPHASIS ON */
#define SORT_STRING_END_CHAR           (0x87u) /**< Sort string end == DVB EMPHASIS OFF */
#define MAX_SORT_STRING_LEN            (32 + 1)

#define ULONG_BYTES (4u)
#define UBYTE_BYTES (1u) /* CQ 1262685 */

/* Destroy Obj Descriptor data includes Private Data(4bytes) + ProgramId(4bytes) + Reserved(1Byte) */
#define DESTROY_OBJECT_DESC_DATA_SIZE (4u + 4u + 1u)

/* Destroy Obj Descriptor data includes ActionId(4bytes) + Length(2bytes) + DESTROY_OBJECT_DESC_DATA_SIZE) */
#define DESTROY_OBJECT_DESC_SIZE (4u + 2u + DESTROY_OBJECT_DESC_DATA_SIZE)

/* Update Obj Descriptor header ActionId(2bytes) + Length(2bytes) + Private Data(4bytes) +
   ProgramId(4bytes) + Num of props (1Byte) */
#define UPDATE_OBJECT_DESC_HEADER_SIZE (2u + 2u + 4u + 4u + 1u)

/* Update object Property descriptor header size Property Id (2bytes) + Length (2bytes) + Instance (1Byte)*/
#define UPDATE_OBJ_PROP_DESC_HEADER_SIZE ( 2u + 2u + 1u)

/* CQ 1262685 : Length field should be 2 Bytes */
/* Instance (1Byte) + Event_name_len (2 Bytes) */
#define EVENT_NAME_DESC_LEN (1u + 2u)

/* Instance (1Byte) + Event_name_len (2 Bytes) */
#define REPORTED_VIEWED_DESC_LEN (1u + 2u)

/* Instance (1Byte) + Booking Type(4 bytes) */
#define BOOKING_TYPE_DESC_LEN (1u + 4u)

/* Instance (1Byte) + Position (4 bytes) */
#define LAST_PLAYBACK_POS_DESC_LEN (1u + 4u)

/* Instance (1Byte) + Playback status(1 byte) */
#define PLAYBACK_STATUS_DESC_LEN (1u + 1u)

/* Instance (1Byte) + Booking Keep Status(1 byte) */
#define BOOKING_KEEP_STATUS_DESC_LEN (1u + 1u)

/* private data(4 Bytes) + prog id(4Bytes) + key length (4 Byte) */
#define X_NDS_DESTROY_OBJECT_DATA_SIZE (4u + 4u + 4u)

/* payload size for the destroy object excluding security key length */
#define X_NDS_DESTROY_OBJECT_DESC_SIZE  (2u + 2u + X_NDS_DESTROY_OBJECT_DATA_SIZE)

/* private data(4 Bytes) + friendly name length(2Bytes) */
#define X_NDS_SET_DEVICE_INFORMATION_DATA_SIZE (4u + 2u)

/* payload size for the device information */
#define X_NDS_SET_DEVICE_INFORMATION_DESC_SIZE (2u + 2u + X_NDS_SET_DEVICE_INFORMATION_DATA_SIZE)

/* private data(4 Bytes) */
#define  X_NDS_SET_PLAYBACK_PIN_DATA_SIZE (4u + 1u)

/* payload size for the playback pin information */
#define  X_NDS_SET_PLAYBACK_PIN_DESC_SIZE (2u + 2u + X_NDS_SET_PLAYBACK_PIN_DATA_SIZE)

#define MAX_PLAYBACK_PIN_LEN (4)

/* Update Secured Object Descriptor header */
/* ActionId(2bytes) + Length(2bytes) + Private Data(4bytes) + ProgramId(4bytes)
+ SecureKey(4 Bytes) + Num of props (1Byte), excluded SecureKey */
#define X_NDS_UPDATE_OBJECT_DESC_SIZE (2u + 2u + 4u + 4u + 4u+ 1u)

/* Secure Key Descriptor Data Size, excluded SecureKey length */
#define X_NDS_ACTION_ID_AND_DESC_LEN_BYTES (2u + 2u)

/* private data(4 Bytes) + offer id length(2Bytes) + program code length (2Byte) */
#define X_NDS_GET_OFFER_DETAILS_DATA_SIZE (4u + 2u + 2u)

/* payload size for the get offer details object excluding offer id length, program code length */
#define X_NDS_GET_OFFER_DETAILS_DESC_SIZE  (2u + 2u + X_NDS_GET_OFFER_DETAILS_DATA_SIZE)

/* private data(4 Bytes) + device type length (2Bytes) */
#define X_NDS_GET_DEVICE_INFO_DATA_SIZE (4u + 2u)

/* payload size for the get device information object excluding device type length */
#define X_NDS_GET_DEVICE_INFO_DESC_SIZE  (2u + 2u + X_NDS_GET_DEVICE_INFO_DATA_SIZE)

/* Maximum offer id length */
#define MAX_OFFER_ID_LEN        (64)

/* Maximum program code length */
#define MAX_PROGRAM_CODE_LEN    (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)

/* Max size of FECM buffer will be 1024.
 * Since FECM will be sent in Base64  encoded string it needs 1.3 the size of
 * actual buffer length
 */
#define MAX_FECM_STRING_LENGTH  (1536)

/* Priv data (4 Bytes) + Requested action (2 Bytes) + Status (1 Byte) */
#define ACTION_REPLY_DESC_SIZE (4u + 2u + 1u)

#define SHIFT_4_BITS    (4u)

/* Program ID Type for delete resource action
0 = TRANSCODED_ITEM and 1 = RECORDED_ITEM */
#define UMS_DM_TRANSCODED_ITEM           (0)
#define UMS_DM_RECORDED_ITEM             (1)

#define CURRENCY_CODE_STR_LEN            (3)

/* used to parse asset id and catalogue id from PDL URI */
#define SRS_PDL_URI_SCHEMA_STR          (const char *)"cid://"
#define SRS_PDL_URI_SCHEMA_PREFIX_LEN   (6)
#define SRS_DVB_URI_SCHEMA_STR          (const char *)"dvb://"

#define UMS_DM_CDS_SERVICE_NAMESPACE_URI_2    "urn:schemas-upnp-org:service:ContentDirectory:2"
#define RECORD_TASK_ID_PREFIX                 "RT:"
#define RECORD_TASK_ID_PREFIX_LENGTH          (3)
#define RECORD_TASK_ID_FORMAT_SPECIFIER       RECORD_TASK_ID_PREFIX"%08X"
#define NUM_OF_INPUTS_READ                    (1)

static bool f_planner_plugin_initialised = false;

/* ULive01717899-[Companion device] X_NDS_GetUpdateData support for PVR Container */
static void InitialiseListHandles(UMS_DM_PLANNER_LIST_HANDLE *list_handle);
static void InitialiseObjectHandles(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle);
static void InitialiseSearchSessions(UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *search_sessions);
static void InitialiseSortOrder(UMS_DM_PLANNER_SORT_ORDER *sort_order);
static void InitialiseSearchFilters(UMS_DM_PLANNER_SEARCH_FILTER *search_filters);
static void PopulateBatchUpdateProgList(PCDB_RESULT_SYSTEM_DLIST pcdb_d_list,
                    XUSHORT prog_count, UMS_DM_BATCH_UPDATE_LIST *update_list);

static STATUS PopulateBatchUpdateListWithProgNPropIds(
                            PCDB_SESSION_HANDLE         session_handle,
                            PCDB_RESULT_SYSTEM_DLIST    pcdb_d_list,
                            XUSHORT                     prog_count,
                            PCDB_UPDATE_SEQ_NO          update_seq_no,
                            UMS_DM_BATCH_UPDATE_LIST    *update_list);
#ifdef ENABLE_SYNC_AND_GO
static STATUS PopulateBatchUpdateTransListWithProgNPropIds(
                            PCDB_SESSION_HANDLE         session_handle,
                            PCDB_RESULT_SYSTEM_DLIST    pcdb_d_list,
                            XUSHORT                     prog_count,
                            PCDB_UPDATE_SEQ_NO          update_seq_no,
                            UMS_DM_BATCH_UPDATE_LIST    *update_list);
#endif
static STATUS GetUpdatedList(PCDB_SESSION_HANDLE session_handle,
                        PCDB_EVENT_TYPE event_type, PCDB_UPDATE_SEQ_NO update_seq_no);

static STATUS GetUpdateListOfPropIds(PCDB_SESSION_HANDLE session_handle,
                        PCDB_EVENT_TYPE event_type, PCDB_UPDATE_SEQ_NO update_seq_no,
                        XULONG prog_id, PCDB_RESULT_SYSTEM_DLIST *pcdb_d_list, XUSHORT *prop_count);
static void ConvertEngineToUpnpErrCode(UBYTE err_code, uint32_t *upnp_error_code);
#ifdef ENABLE_SYNC_AND_GO
static bool IsTranscodeActionResponse(USHORT req_action);
#endif

/* CQ 1482892 */
static STATUS UMS_DM_PLANNER_PLUGIN_Container_Init(void);
static STATUS UMS_DM_PLANNER_PLUGIN_RegisterContainerProps(void);
static STATUS UMS_DM_PLANNER_PLUGIN_RegisterItemProperties(void);
static STATUS UMS_DM_PLANNER_PLUGIN_PCDB_Init(void);
static STATUS UMS_DM_PLANNER_PLUGIN_PCDB_Term(void);
static STATUS UMS_DM_PLANNER_PLUGIN_Err_Text_Init(void);
static STATUS UMS_DM_PLANNER_PLUGIN_Update_PVR_Mode(ULONG val);
static STATUS GetProgIdFromRecordTaskId(char    *record_task_id,
                                        ULONG   *program_id);

#ifdef ENABLE_SYNC_AND_GO
static PCDB_PROP f_transform_info_props[]={
                        E_PCDB_PROP_TRANSCODE_PROFILE_ID,
                        E_PCDB_PROP_TRANSCODED_SIZE,
                        E_PCDB_PROP_TRANSCODE_LIST_POSITION,
                        E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS,
                        E_PCDB_PROP_TRANSCODE_PROGRAM_ID,
                        E_PCDB_PROP_TRANSCODE_SESSION_STATE,
                        E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR,
                        E_PCDB_PROP_TRANSCODE_BOOKING_STATUS
};
#endif
static UMS_DM_SUB_MODULE f_sub_modules[] =
{
    {"Container Init", UMS_DM_PLANNER_PLUGIN_Container_Init, NULL},
    {"Container Prop Init",UMS_DM_PLANNER_PLUGIN_RegisterContainerProps ,NULL},
    {"Item Props Init", UMS_DM_PLANNER_PLUGIN_RegisterItemProperties, NULL},
    {"PCDB Init", UMS_DM_PLANNER_PLUGIN_PCDB_Init, UMS_DM_PLANNER_PLUGIN_PCDB_Term},
    {"Error Text Init", UMS_DM_PLANNER_PLUGIN_Err_Text_Init, NULL},
};

/* THE PLANNER PLUG IN MASTER */
UMS_DM_PLANNER_PLUGIN_MASTER  g_planner_plugin_master =
{
    /* Item Properties */
    {
        /* Indx 0*/
        {
            /* dc:title */
             E_PCDB_PROP_EVENT_NAME,
             PROP_INDEX_TITLE,
             UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 1 */
        {
            /* upnp:class */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_CLASS,
            UMS_DM_PLANNER_PLUGIN_ReadClass
        },
        /* Indx 2 */
        {
            /* upnp:channelID */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_CHANNEL_ID,
            UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB
        },
        /* Indx 3 */
        {
            /* upnp:channelID@type */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_CHANNEL_ID_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadConstantString
        },
        /* Indx 4 */
        {
            /* upnp:programID */
            E_PCDB_PROP_LOCATOR_EVENT,
            PROP_INDEX_PROGRAM_ID,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB/* CQ1277031 */
        },
        /* Indx 5 */
        {
            /* upnp:programID@type */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_PROGRAM_ID_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadConstantString
        },
        /* Indx 6 */
        {
            /* upnp:seriesID */
            E_PCDB_PROP_SERIES_ID,
            PROP_INDEX_SERIES_ID,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 7 */
        {
            /* upnp:seriesID@type */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_SERIES_ID_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadConstantString
        },
        /* Indx 8 */
        {
            /* upnp:rating */
            E_PCDB_PROP_RATING,
            PROP_INDEX_RATING,
            UMS_DM_PLANNER_PLUGIN_ReadShortCB
        },
        /* Indx 9 */
        {
            /* upnp:rating@type */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_RATING_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadConstantString
        },
        /* Indx 10 */
        {
            /* upnp:recordedStartDateTime */
            E_PCDB_PROP_RECORDED_START_TIME,
            PROP_INDEX_REC_START_DATE_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 11 */
        {
            /* res */
            E_PCDB_PROP_FOLDER_NAME,
            PROP_INDEX_RES,
            UMS_DM_PLANNER_PLUGIN_ReadResCB
        },
        /* Indx 12 */
        {
            /* res@id */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_RES_ID,
            UMS_DM_PLANNER_PLUGIN_ReadResIdCB
        },
        /* Indx 13 */
        {
            /* res@size */
            E_PCDB_PROP_PROGRAM_SIZE_KB,
            PROP_INDEX_RES_SIZE,
            UMS_DM_PLANNER_PLUGIN_ReadResSizeCB
        },
        /* Indx 14 */
        {
            /* res@duration */
            E_PCDB_PROP_DURATION_REAL,
            PROP_INDEX_RES_DURATION,
            UMS_DM_PLANNER_PLUGIN_ReadDurationCB
        },
        /* Indx 15 */
        {
            /* res@protocolInfo */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_RES_PROTOCOL_INFO,
            UMS_DM_PLANNER_PLUGIN_ReadPropProtocolInfo
        },
       /* Indx 16 */
       {
            /* res@bitrate */
            TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE,
            PROP_INDEX_RES_BITRATE,
            UMS_DM_PLANNER_PLUGIN_ReadPropBitRate
       },
        /* Indx 17 */
        {
            /* res@resolution */
            TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_RESOLUTION,
            PROP_INDEX_RES_RESOLUTION,
            UMS_DM_PLANNER_PLUGIN_ReadPropResolution
        },
        /* Indx 18 */
        {
            /* res@sampleFrequency */
            TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_SAMPLE_RATE,
            PROP_INDEX_RES_SAMPLE_FREQ,
            UMS_DM_PLANNER_PLUGIN_ReadPropSampleFreq
        },
        /* Indx 19 */
        {
            /* res@usageInfo */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_RES_USAGE_INFO,
            UMS_DM_PLANNER_PLUGIN_ReadPropUsageInfo
        },
        /* Indx 20 */
        {
            /* upnp:longDescription */
            E_PCDB_PROP_EXT_EVENT_INFO,
            PROP_INDEX_LONG_DESCRIPTION,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 21 */
        {
            /* upnp:channelNr */
            E_PCDB_PROP_LOGICAL_CHANNEL,
            PROP_INDEX_CHANNEL_NR,
            UMS_DM_PLANNER_PLUGIN_ReadShortCB
        },
        /* Indx 22 */
        {
            /* upnp:channelName */
            E_PCDB_PROP_CHANNEL_NAME,
            PROP_INDEX_CHANNEL_NAME,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 23 */
        {
            /* dc:description */
            E_PCDB_PROP_EXT_EVENT_DESCR,
            PROP_INDEX_DESCRIPTION,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 24 */
        {
            /* upnp:scheduledStartTime */
            E_PCDB_PROP_START_TIME,
            PROP_INDEX_SCHD_START_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 25 */
        {
            /* upnp:scheduledEndTime */
            E_PCDB_PROP_END_TIME,
            PROP_INDEX_SCHD_END_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 26 */
        {
            /* upnp:scheduledDuration */
            E_PCDB_PROP_DURATION,
            PROP_INDEX_SCHD_DURATION,
            UMS_DM_PLANNER_PLUGIN_ReadDurationCB
        },
        /* Indx 27 */
        {
            /* upnp:payPerView */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_PAY_PERVIEW,
            UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB
        },
        /* Indx 28 */
        {
            /* upnp:recordedDuration */
            E_PCDB_PROP_DURATION_REAL,
            PROP_INDEX_REC_DURATION,
            UMS_DM_PLANNER_PLUGIN_ReadDurationCB
        },
        /* Indx 29 */
        {
            /* upnp:srsRecordScheduleID */
            E_PCDB_PROP_UNDEF, /* Realised by Container plugin */
            PROP_INDEX_SRS_REC_SCHD_ID,
            UMS_DM_PLANNER_PLUGIN_ReadRecSchId
        },
        /* Indx 30 */
        {
            /* upnp:srsRecordTaskID */
            E_PCDB_PROP_PROGRAM_ID,
            PROP_INDEX_SRS_REC_TASK_ID,
            UMS_DM_PLANNER_PLUGIN_ReadRecTaskId
        },
        /* Indx 31 */
        {
            /* vx:X_genre */
            E_PCDB_PROP_GENRE,
            PROP_INDEX_GENRE,
            UMS_DM_PLANNER_PLUGIN_ReadCharCB
        },
        /* Indx 32 */
        {
            /* vx:X_genre@extended */
            E_PCDB_PROP_SUBGENRE,
            PROP_INDEX_GENRE_EXTENDED,
            UMS_DM_PLANNER_PLUGIN_ReadCharCB
        },
        /* Indx 33 */
        {
            /* vx:X_lastPlaybackPosition */
            E_PCDB_PROP_LAST_POSITION,
            PROP_INDEX_LAST_PLAYBACK_POS,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 34 */
        {
            /* vx:X_serviceType */
            E_PCDB_PROP_SERVICE_TYPE,
            PROP_INDEX_SERVICE_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB/* CQ1277031 */
        },
        /* Indx 35 */
        {
            /* vx:X_parentServiceLocator */
            E_PCDB_PROP_LOCATOR_EVENT, /* Same as upnp:channelID */
            PROP_INDEX_PARENT_SERV_LOCATOR,
            UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB
        },
        /* Indx 36 */
        {
            /* vx:X_flags */
            E_PCDB_PROP_PROP_FLAGS,
            PROP_INDEX_FLAGS,
            UMS_DM_PLANNER_PLUGIN_ReadCharCB
        },
        /* Indx 37 */
        {
            /* vx:X_flags@hd */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_HD,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        },
        /* Indx 38 */
        {
            /* vx:X_flags@isLinked */
            E_PCDB_PROP_ADDED_AS_LINKED,
            PROP_INDEX_FLAGS_IS_LINKED,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 39 */
        {
            /* vx:X_flags@ippv */
            E_PCDB_PROP_IPPV,
            PROP_INDEX_FLAGS_IPPV,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 40 */
        {
            /* vx:X_flags@oppv */
            E_PCDB_PROP_OPPV,
            PROP_INDEX_FLAGS_OPPV,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 41 */
        {
            /* vx:X_flags@hep_purchased */
            E_PCDB_PROP_HEP_PURCHASED,
            PROP_INDEX_FLAGS_IS_HEP_PURCHASED,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 42 */
        {
            /* vx:X_flags@subscription */
            E_PCDB_PROP_SUBSCRIPTION,
            PROP_INDEX_FLAGS_IS_SUBSCRIPTION,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 43 */
        {
            /* vx:X_flags@clear */
            E_PCDB_PROP_CLEAR,
            PROP_INDEX_FLAGS_IS_CLEAR,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 44 */
        {
            /* vx:X_baseType */
            E_PCDB_PROP_BASE_BOOKING_TYPE,
            PROP_INDEX_BASE_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 45 */
        {
            /* vx:X_bookingTime */
            E_PCDB_PROP_BOOKING_TIME,
            PROP_INDEX_BOOKING_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 46 */
        {
            /* vx:X_bookingType */
            E_PCDB_PROP_BOOKING_TYPE,
            PROP_INDEX_BOOKING_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 47 */
        {
            /* vx:X_bookingDiskQuotaName */
            E_PCDB_PROP_DISK_QUOTA_ID,
            PROP_INDEX_BOOKING_DISK_QUOTA_NAME,
            UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB/* CQ1277031 */
        },
        /* Indx 48 */
        {
            /* vx:X_bookingActive */
            E_PCDB_PROP_UNDEF, /* Realised by Container plugin */
            PROP_INDEX_BOOKING_ACTIVE,
            UMS_DM_PLANNER_PLUGIN_ReadBookingActiveFlag
        },
        /* Indx 49 */
        {
            /* vx:X_bookingKeep */
            E_PCDB_PROP_KEEP,
            PROP_INDEX_BOOKING_KEEP,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 50 */
        {
            /* vx:X_bookingLock */
            E_PCDB_PROP_LOCK_STATUS,
            PROP_INDEX_BOOKING_LOCK,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 51 */
        {
            /* vx:X_extensionStartDur */
            E_PCDB_PROP_START_TIME_EXTENSION,
            PROP_INDEX_EXTENSION_START_DURATION,
            UMS_DM_PLANNER_PLUGIN_ReadDurationCB
        },
        /* Indx 52 */
        {
            /* vx:X_recStatus */
            E_PCDB_PROP_RECORD_STATUS,
            PROP_INDEX_REC_STATUS,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 53*/
        {
            /* vx:X_recStatus@contentStatus */
            E_PCDB_PROP_CONTENT_STATUS,
            PROP_INDEX_REC_CONTENT_STATUS,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 54 */
        {
            /* vx:X_recStatus@failed */
            E_PCDB_PROP_UNDEF, /* Realised by Container plugin based on Record reason E_PCDB_PROP_RECORD_REASON */
            PROP_INDEX_REC_FAILED,
            UMS_DM_PLANNER_PLUGIN_ReadRecFailedFlag
        },
        /* Indx 55 */
        {
            /* vx:X_recStatus@exception */
            E_PCDB_PROP_RECORD_REASON,
            PROP_INDEX_REC_EXCEPTION,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 56 */
        {
            /* vx:X_recStatus@recState */
            E_PCDB_PROP_RECORD_STATE,
            PROP_INDEX_REC_STATE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 57 */
        {
            /* vx:X_reminderStatus */
            E_PCDB_PROP_REMINDER_STATUS,
            PROP_INDEX_REMINDER_STATUS,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 58 */
        {
            /* vx:X_bookingSource */
            E_PCDB_PROP_BOOKING_SOURCE,
            PROP_INDEX_BOOKING_SOURCE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 59 */
        {
            /* vx:X_canonicalName */
            E_PCDB_PROP_UNDEF,/* Realised by Container plugin */
            PROP_INDEX_CANONICAL_NAME,
            UMS_DM_PLANNER_PLUGIN_ReadSortStringCB
        },
        /* Indx 60 */
        {
            /* vx:X_isSeriesLinked */
            E_PCDB_PROP_STRATEGY_SERIES,
            PROP_INDEX_IS_SERIES_LINKED,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 61 */
        {
            /* vx:X_isViewed */
            E_PCDB_PROP_VIEWED,
            PROP_INDEX_IS_VIEWED,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 62 */
        {
            /* vx:X_pdlDownloadStatus */
            E_PCDB_PROP_PDL_DOWNLOAD_STATUS,
            PROP_INDEX_PDL_DOWNLOAD_STATUS,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 63 */
        {
            /* vx:X_pushLocator */
            E_PCDB_PROP_UCRID,
            PROP_INDEX_PUSH_LOCATOR,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 64 */
        {
            /* vx:X_systemShareable */
            E_PCDB_PROP_SYSTEM_SHAREABLE,
            PROP_INDEX_SYSTEM_SHAREABLE,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 65 */
        {
            /* vx:X_ContentFlags */
            E_PCDB_PROP_PROP_FLAGS,
            PROP_INDEX_CONTENT_FLAGS,
            UMS_DM_PLANNER_PLUGIN_ReadCharCB
        },
        /* Indx 66 */
        {
            /* vx:X_FinalExpiryDate */
            E_PCDB_PROP_FED,
            PROP_INDEX_FINAL_EXPIRY_DATE,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 67 */
        {
            /* vx:X_FECMID */
            E_PCDB_PROP_FECM_ID,
            PROP_INDEX_FECM_ID,
            UMS_DM_PLANNER_PLUGIN_ReadShortCB
        },
        /* Indx 68 */
        {
            /* vx:X_PurchasePacket */
            E_PCDB_PROP_PURCHASE_PACKET,
            PROP_INDEX_PURCHASE_PACKET,
            UMS_DM_PLANNER_PLUGIN_ReadHexStringCB /* CQ 1296894 */
        },
        /* Indx 69 */
        {
            /* vx:X_PurchasePacket@Valid */
            E_PCDB_PROP_PURCHASE_PACKET_VALID,
            PROP_INDEX_PURCHASE_PACKET_VALID,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 70 */
        {
            /* vx:X_bookingTimeOffset */
            E_PCDB_PROP_UTC_OFFSET,
            PROP_INDEX_BOOKING_TIME_OFFSET,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 71 */
        {
            /* vx:X_isPlaying */
            E_PCDB_PROP_IS_PLAYING,
            PROP_INDEX_IS_PLAYING,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 72 */
        {
            /* vx:X_isCollapsed */
            E_PCDB_PROP_IS_COLLAPSED,
            PROP_INDEX_IS_COLLAPSED,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 73 */
        {
            /* vx:X_SignupID */
            E_PCDB_PROP_SIGNUP_ID,
            PROP_INDEX_SIGNUP_ID,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 74 */
        {
            /* vx:X_isFullyViewed */
            E_PCDB_PROP_FULLY_VIEWED,
            PROP_INDEX_IS_FULLY_VIEWED,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 75 */
        {
            /* vx:X_EpgInfoBits */
            E_PCDB_PROP_EPG_PRIVATE_DATA,
            PROP_INDEX_EPG_INFO_BITS,
            UMS_DM_PLANNER_PLUGIN_ReadHexStringCB /* CQ 1296894 */
        },
        /* Indx 76 */
        {
            /* vx:X_ContentSourceURL */
            E_PCDB_PROP_CONTENT_SRC_URL,
            PROP_INDEX_CONTENT_SRC_URL,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 77 */
        {
            /* vx:X_UCRID  */
            E_PCDB_PROP_UCRID,
            PROP_INDEX_UCRID,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 78 */
        {
            /* vx:X_assetID */
            E_PCDB_PROP_ASSET_ID,
            PROP_INDEX_XTV_ASSET_ID,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB /* CQ 1931643 */
        },
        /* Indx 79 */
        {
            /* vx:X_groupID */
            E_PCDB_PROP_GROUP_PROGRAM_ID,
            PROP_INDEX_GROUP_PROG_ID,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 80 */
        {
            /* vx:X_PDLContentType */
            E_PCDB_PROP_PDL_CONTENT_TYPE,
            PROP_INDEX_PDL_CONTENT_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 81 */
        {
            /* vx:X_DiskEstimatedSize */
            E_PCDB_PROP_DISK_ESTIMATED_SIZE,
            PROP_INDEX_DISK_ESTIMATED_SIZE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 82 */
        {
            /* upnp:seriesTitle */
            E_PCDB_PROP_SERIES_NAME,
            PROP_INDEX_SERIES_TITLE,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 83 */
        {
            /* vx:X_MED */
            E_PCDB_PROP_MED,
            PROP_INDEX_MAX_ENTITLEMENT_DATE,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 84 */
        {
            /* vx:X_IPVODExpiryTime */
            E_PCDB_PROP_IPVOD_EXP_DATE,
            PROP_INDEX_IPVOD_EXPIRY_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 85 */
        {
            /* vx:X_OPPVCode */
            E_PCDB_PROP_OPPV_CODE,
            PROP_INDEX_OPPV_CODE,
            UMS_DM_PLANNER_PLUGIN_ReadDataCB
        },
        /* Indx 86 */
        {
            /* vx:X_SignupBookingSave */
            E_PCDB_PROP_SIGNUP_BOOKING_SAVE,
            PROP_INDEX_SIGNUP_BOOKING_SAVE,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB /*CQ 1489840*/
        },
        /* Indx 87 */
        {
            /* vx:X_pdlDownloadCompletionTime */ /* CQ 1488686 */
            E_PCDB_PROP_DOWNLOAD_END_TIME,
            PROP_INDEX_PDL_DOWNLOAD_END_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },

        /*CQ1723942 - Added new PDL properties Idx 83-87*/
        /* Indx 88 */
        {
            /* vx:X_pdlDownloadedSize */
            E_PCDB_PROP_PDL_DOWNLOADED_SIZE,
            PROP_INDEX_PDL_DOWNLOADED_SIZE,
            UMS_DM_PLANNER_PLUGIN_ReadLongLongCB
        },
        /* Indx 89 */
        {
            /* vx:X_pdlListPosition */
            E_PCDB_PROP_PDL_LIST_POSITION,
            PROP_INDEX_PDL_LIST_POSITION,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 90 */
        {
            /* vx:X_pdlResumeOrder */
            E_PCDB_PROP_PDL_RESUME_ORDER,
            PROP_INDEX_PDL_RESUME_ORDER,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 91 */
        {
            /* vx:X_pdlSessionState */
            E_PCDB_PROP_PDL_SESSION_STATE,
            PROP_INDEX_PDL_SESSION_STATE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 92 */
        {
            /* vx:X_pdlSuspendReason */
            E_PCDB_PROP_PDL_SUSPENSION_REASON,
            PROP_INDEX_PDL_SUSPEND_REASON,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 93 */
        {
            /* vx:X_pdlPlaybackAvailable */
            E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED,
            PROP_INDEX_PDL_PLAYBACK_AVAILABLE,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 94 */
        {/*CQ1479441*/
            /* vx:X_expirationTime */
            E_PCDB_PROP_EXPIRATION_TIME,
            PROP_INDEX_EXPIRATION_TIME,
            UMS_DM_PLANNER_PLUGIN_ReadTimeCB
        },
        /* Indx 95 */
        {/*CQ1479441*/
            /* vx:X_groupType */
            E_PCDB_PROP_GROUP_TYPE,
            PROP_INDEX_GROUP_TYPE,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 96 */
        {/*CQ1739035*/
            /* vx:X_pdlCatalogueID */
            E_PCDB_PROP_PDL_CATALOGUE_ID,
            PROP_INDEX_PDL_CATALOGUE_ID,
            UMS_DM_PLANNER_PLUGIN_ReadShortCB
        },
        /* Indx 97*/
        {
            /* vx:X_offerId */ /* CQ1717004 */
            E_PCDB_PROP_OFFER_ID,
            PROP_INDEX_OFFER_ID,
            UMS_DM_PLANNER_PLUGIN_ReadLongCB
        },
        /* Indx 98*/
        {
            /* vx:X_reportedViewed */ /* CQ1717004 */
            E_PCDB_PROP_HEP_VIEWED_STATUS,
            PROP_INDEX_REPORTED_VIEWED,
            UMS_DM_PLANNER_PLUGIN_ReadHexStringCB
        },
         /* Indx 99*/
        {
            /* upnp:price */
            E_PCDB_PROP_PRICE_INFO,
            PROP_INDEX_PRICE,
            UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB
        },
         /* Indx 100 */
        {
            /* upnp:price@currency */
            E_PCDB_PROP_PRICE_INFO,
            PROP_INDEX_PRICE_CURRENCY,
            UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB
        },
        /* Indx 101 */
        {
            /* upnp:resExt */
            E_PCDB_PROP_UNDEF, /* Realised by Planner Plugin */
            PROP_INDEX_RES_EXT,
            UMS_DM_PLANNER_PLUGIN_ReadResExtCB
        },
        /* Indx 102 */
        {
            /* upnp:resExt@id */
            E_PCDB_PROP_UNDEF,
            PROP_INDEX_RES_EXT_ID,
            UMS_DM_PLANNER_PLUGIN_ReadResExtIdCB
        },
        /* Indx 103 */
        {
            /* vx:X_transformInfo */
            E_PCDB_PROP_TRANSCODE_PROFILE_ID,
            PROP_INDEX_TRANSFORM_INFO,
            UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB
        },
        /* Indx 104 */
        {
            /* vx:X_transformInfo@transformPercentage */
            E_PCDB_PROP_TRANSCODED_SIZE,
            PROP_INDEX_TRANSFORM_INFO_TFM_PERCENTAGE,
            UMS_DM_PLANNER_PLUGIN_ReadTfmPercentageCB
        },
        /* Indx 105 */
        {
            /* vx:X_transformInfo@listPosition */
            E_PCDB_PROP_TRANSCODE_LIST_POSITION,
            PROP_INDEX_TRANSFORM_INFO_LIST_POSITION,
            UMS_DM_PLANNER_PLUGIN_ReadLongExCB
        },
        /* Indx 106 */
        {
            /* vx:X_transformInfo@contentStatus */
            E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS, //E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS,
            PROP_INDEX_TRANSFORM_INFO_CONTENT_STATUS,
            UMS_DM_PLANNER_PLUGIN_ReadLongExCB
        },
        /* Indx 107*/
        {
            /* vx:X_transformInfo@transformTaskID */
            E_PCDB_PROP_TRANSCODE_PROGRAM_ID,
            PROP_INDEX_TRANSFORM_INFO_TASK_ID,
            UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB
        },
        /* Indx 108*/
        {
            /* vx:X_transformInfo@transformTaskState */
            E_PCDB_PROP_TRANSCODE_SESSION_STATE,
            PROP_INDEX_TRANSFORM_INFO_TASK_STATE,
            UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskStateCB
        },
        /*Indx 109*/
        {
            /* vx:X_transformInfo@progressMessage */
            E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR, /* Mapped this way to support X_NDS_GetUpdateData */
            PROP_INDEX_TRANSFORM_INFO_PROGRESS_MSG,
            UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB
        },
        /* Indx 110 */
        {
            /* vx:X_transformInfo@bookingStatus */
            E_PCDB_PROP_TRANSCODE_BOOKING_STATUS,
            PROP_INDEX_TRANSFORM_INFO_BOOKING_STATUS,
            UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB
        },
        /* Indx 111 */
        {
            /* vx:X_XtvPhyAssetId */
            E_PCDB_PROP_XTV_PHY_ASSET_ID,
            PROP_INDEX_XTV_PHY_ASSET_ID,
            UMS_DM_PLANNER_PLUGIN_ReadStringCB
        },
        /* Indx 112 */
        {
            /* vx:X_transcodingProfiles */
            E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS,
            PROP_INDEX_TRANSCODING_PROFILES,
            UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB
        },
        /* Indx 113 */
        {
            /* vx:X_flags@streamable*/
            E_PCDB_PROP_IS_STREAMABLE,
            PROP_INDEX_FLAGS_IS_STREAMABLE,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 114 */
        {
            /* vx:X_flags@sideloadable*/
            E_PCDB_PROP_IS_SIDELOADABLE,
            PROP_INDEX_FLAGS_IS_SIDELOADABLE,
            UMS_DM_PLANNER_PLUGIN_ReadBoolCB
        },
        /* Indx 115 */
        {
            /* vx:X_flags@sd */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_SD,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        },
        /* Indx 116 */
        {
            /* vx:X_flags@uhd */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_UHD,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        },
        /* Indx 117 */
        {
            /* vx:X_flags@is3D */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_IS_3D,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        },
        /* Indx 118 */
        {
            /* vx:X_flags@uhdHdr10 */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_UHD_HDR10,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        },
        /* Indx 119 */
        {
            /* vx:X_flags@uhdHdr10Plus */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_UHD_HDR10_PLUS,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        },
        /* Indx 120 */
        {
            /* vx:X_flags@uhdHlg */
            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
            PROP_INDEX_FLAGS_UHD_HLG,
            UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag
        }

        /* Increase UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY
           when indx exceeds 120 */
    },
    /* PCDB Client */
    {
        PCDB_INVALID_CLIENT_HANDLE,/* PCDB Client Handle */
        {
            UMS_DM_PLANNER_PLUGIN_PCDB_CLIENT_NAME,
            UMS_DM_PLANNER_PLUGIN_MAX_PCDB_SEARCH_SESSIONS,
            UMS_DM_PLANNER_PLUGIN_MAX_PCDB_UPDATE_SESSIONS,
            UMS_DM_PLANNER_PLUGIN_MAX_PCDB_RETRIEVE_SESSIONS,
            UMS_DM_PLANNER_PLUGIN_PCDBNotifyUpdateCB,
            UMS_DM_PLANNER_PLUGIN_PCDBSearchStatusCB,
            UMS_DM_PLANNER_PLUGIN_PCDBStopSearchCB,
            NULL,
            UMS_DM_PLANNER_PLUGIN_PCDBDbStatus,
            UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB
        }
    },
    /* PCDB Search Info */
    {
        {
            0,
            PCDB_SEARCH_STATUS_UNDEF,
            PCDB_INVALID_SESSION_HANDLE
        }
    },
    /* Planner Sort Order */
    {
        {
            {
                {{PCDB_RESULT_SORT_FIELD_UNDEF,
                  PCDB_SORT_ORDER_UNDEF}},
                0
            },
            false
        }
    },
    /* Planner Search FIlter */
    {
         {
             NULL,
             0
         }
    },
    /* Planner Object List Handles */
    {
         {
             PCDB_INVALID_SESSION_HANDLE,
             0,
             0,
             UMS_DM_LIST_TYPE_UNDEFINED,
             {NULL}
         }
    },

    /* Planner Object Handles */
    {
         {
             PCDB_INVALID_SESSION_HANDLE,
             0xFFFF,
             UMS_DM_OBJECT_TYPE_UNDEFINED,
             {{0, NULL, NULL}},
             UMS_DM_PVR_URI_TYPE_INVALID
         }
    },
    /* UMS CDS Container Info */
    {
        NULL,
        UMS_CDS_INVALID_CONT_TYPE,
        UMS_CDS_ROOT_CONTAINER_ID,
        UMS_CDS_INVALID_ITEM_TYPE,
        NULL,
        false,
        true,
    },
    /* UMS CDS Container Callbacks */
    {
        UMS_DM_PLANNER_PLUGIN_BrowseStartCB,
        UMS_DM_PLANNER_PLUGIN_BrowseEndCB,
        UMS_DM_PLANNER_PLUGIN_SearchStartCB,
        UMS_DM_PLANNER_PLUGIN_SearchEndCB,
        UMS_DM_PLANNER_PLUGIN_UpdateObjStartCB,
        UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB,
        UMS_DM_PLANNER_PLUGIN_IsDBAvailableCB,
        UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB,
        UMS_DM_PLANNER_PLUGIN_FreeSortOrderCB,
        NULL, /* update_cds_filter_cb */
        UMS_DM_PLANNER_PLUGIN_GetListCB,
        UMS_DM_PLANNER_PLUGIN_FreeListCB,
        UMS_DM_PLANNER_PLUGIN_NumOfListObjs,
        UMS_DM_PLANNER_PLUGIN_GetListObjectCB,
        UMS_DM_PLANNER_PLUGIN_FreeObjectCB,
        UMS_DM_PLANNER_PLUGIN_NumOfObjProps,
        UMS_DM_PLANNER_PLUGIN_GetObjPropCb,
        UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB,
        UMS_DM_PLANNER_PLUGIN_GetItemRefCB,
        UMS_DM_PLANNER_PLUGIN_GetItemRestrictedCB,
        UMS_DM_PLANNER_PLUGIN_GetItemLocatorCB,
        NULL, /* get_ext_container_obj */
        NULL, /* get_ext_container_info */
        NULL, /* free_ext_container_info */
        NULL, /* get_ext_cont_update_id_cb */
        NULL, /* get_updated_ext_conts_cb */
        NULL, /* free_updated_ext_conts_cb */
        UMS_DM_PLANNER_PLUGIN_DestroyObjectCB,
        UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB,
        UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB,
        UMS_DM_PLANNER_PLUGIN_DestroyObjectFilterCB
    },
    /* UMS CDS Item Cbs*/
    {
        NULL /* handle_cds_id_cb */
    },
    UMS_CDS_INVALID_CONTAINER_ID, /* pvr_container_id */
    UMS_DM_PLANNER_PLUGIN_CONTAINER_DEFAULT_ROOT, /* root_container_id */
    NULL, /* async search response semaphore */
    /* Update monitor session */
    {
        PCDB_INVALID_SESSION_HANDLE, /* Update session handle */
    },
    /* Update Object Information */
    {
        false, /* Is update object in progress */
        NULL,  /* Update obj semaphore */
        NULL, /* secure key */
        0, /* secure key length */
        false, /* secure key update validity check */
        0xFF,  /* Error code */
        /* Update object props list */
        {
            {
                PROP_INDEX_UNDEF,
                NULL,
                0,
                0
            }
        }
    }
};

/* CQ 1482892 */
static UMS_DM_PLANNER_PLUGIN_CONT_PROP f_pvr_cont_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        UMS_DM_PLANNER_PLUGIN_ReadContProp
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        UMS_DM_PLANNER_PLUGIN_ReadContClassProp
    },
    {
        /* upnp:storageTotal */
        PROP_INDEX_STORAGE_TOTAL,
        UMS_DM_PLANNER_PLUGIN_ReadContStorageProp
    },

    {
        /* upnp:storageUsed */
        PROP_INDEX_STORAGE_USED,
        UMS_DM_PLANNER_PLUGIN_ReadContStorageProp
    },
    {
        /* upnp:storageFree */
        PROP_INDEX_STORAGE_FREE,
        UMS_DM_PLANNER_PLUGIN_ReadContStorageProp
    },
    {
        /* vx:X_NDS_PVRMode */
        PROP_INDEX_PVR_MODE_STATUS,
        UMS_DM_PLANNER_PLUGIN_ReadContStorageProp
    }
};

/* The below table has the global table indexes of all the properties supported
   by PVR plugin . If any new property to be added here it should be added in the
   same order as added in g_planner_plugin_master */

static UMS_DM_PROPERTY_TABLE_INDEX g_property_index_list[] = {
             PROP_INDEX_TITLE,          /* dc:title */
             PROP_INDEX_CLASS,          /* upnp:class */
             PROP_INDEX_STORAGE_TOTAL,  /* upnp:storageTotal */
             PROP_INDEX_STORAGE_USED,   /* upnp:storageused */
             PROP_INDEX_STORAGE_FREE,   /* upnp:storageFree */
             PROP_INDEX_CHANNEL_ID,     /* upnp:channelID */
             PROP_INDEX_CHANNEL_ID_TYPE,/* upnp:channelID@type */
             PROP_INDEX_PROGRAM_ID,     /* upnp:programID */
             PROP_INDEX_PROGRAM_ID_TYPE,/* upnp:programID@type */
             PROP_INDEX_SERIES_ID,      /* upnp:seriesID */
             PROP_INDEX_SERIES_ID_TYPE, /* upnp:seriesID@type */
             PROP_INDEX_RATING,         /* upnp:rating */
             PROP_INDEX_RATING_TYPE,    /* upnp:rating@type */
             PROP_INDEX_REC_START_DATE_TIME, /* upnp:recordedStartDateTime */
             PROP_INDEX_RES,            /* res */
             PROP_INDEX_RES_ID,            /*res@id*/
             PROP_INDEX_RES_SIZE,       /* res@size */
             PROP_INDEX_RES_DURATION,   /* res@duration */
             PROP_INDEX_RES_PROTOCOL_INFO, /* res@protocolInfo */
             PROP_INDEX_RES_BITRATE,      /* res@bitrate */
             PROP_INDEX_RES_RESOLUTION,    /* res@resolution */
             PROP_INDEX_RES_SAMPLE_FREQ,   /* res@sampleFrequency */
             PROP_INDEX_RES_USAGE_INFO,   /* res@usageInfo */
             PROP_INDEX_LONG_DESCRIPTION,/* upnp:longDescription */
             PROP_INDEX_CHANNEL_NR,     /* upnp:channelNr */
             PROP_INDEX_CHANNEL_NAME,   /* upnp:channelName */
             PROP_INDEX_DESCRIPTION,    /* dc:description */
             PROP_INDEX_SCHD_START_TIME,/* upnp:scheduledStartTime */
             PROP_INDEX_SCHD_END_TIME,  /* upnp:scheduledEndTime */
             PROP_INDEX_SCHD_DURATION,  /* upnp:scheduledDuration */
             PROP_INDEX_PAY_PERVIEW,    /* upnp:payPerView */
             PROP_INDEX_REC_DURATION,   /* upnp:recordedDuration */
             PROP_INDEX_SRS_REC_SCHD_ID,/* upnp:srsRecordScheduleID */
             PROP_INDEX_SRS_REC_TASK_ID,/* upnp:srsRecordTaskID */
             PROP_INDEX_GENRE,          /* vx:X_genre */
             PROP_INDEX_GENRE_EXTENDED, /* vx:X_genre@extended */
             PROP_INDEX_LAST_PLAYBACK_POS,/* vx:X_lastPlaybackPosition */
             PROP_INDEX_SERVICE_TYPE,   /* vx:X_serviceType */
             PROP_INDEX_PARENT_SERV_LOCATOR,/* vx:X_parentServiceLocator */
             PROP_INDEX_FLAGS,          /* vx:X_flags */
             PROP_INDEX_FLAGS_SD,       /* vx:X_flags@sd */
             PROP_INDEX_FLAGS_HD,       /* vx:X_flags@hd */
             PROP_INDEX_FLAGS_UHD,      /* vx:X_flags@uhd */
             PROP_INDEX_FLAGS_IS_LINKED,/* vx:X_flags@isLinked */
             PROP_INDEX_FLAGS_IPPV,     /* vx:X_flags@ippv */
             PROP_INDEX_FLAGS_OPPV,     /* vx:X_flags@oppv */
             PROP_INDEX_FLAGS_IS_HEP_PURCHASED, /*vx:X_flags@hep_purchased*/
             PROP_INDEX_FLAGS_IS_SUBSCRIPTION, /* vx:X_flags@subscription */
             PROP_INDEX_FLAGS_IS_CLEAR, /* vx:X_flags@clear */
             PROP_INDEX_FLAGS_IS_STREAMABLE,             /* vx:X_flags@Streamable*/
             PROP_INDEX_FLAGS_IS_SIDELOADABLE,           /* vx:X_flags@Sideloadable*/
             PROP_INDEX_BASE_TYPE,      /* vx:X_baseType */
             PROP_INDEX_BOOKING_TIME,   /* vx:X_bookingTimeOffset */
             PROP_INDEX_BOOKING_TYPE,   /* vx:X_bookingType */
             PROP_INDEX_BOOKING_DISK_QUOTA_NAME, /* vx:X_bookingDiskQuotaName */
             PROP_INDEX_BOOKING_ACTIVE, /* vx:X_bookingActive */
             PROP_INDEX_BOOKING_KEEP,   /* vx:X_bookingKeep */
             PROP_INDEX_BOOKING_LOCK,   /* vx:X_bookingLock */
             PROP_INDEX_EXTENSION_START_DURATION, /* vx:X_extensionStartDur */
             PROP_INDEX_REC_STATUS,     /* vx:X_recStatus */
             PROP_INDEX_REC_CONTENT_STATUS, /* vx:X_recStatus@contentStatus */
             PROP_INDEX_REC_FAILED,     /* vx:X_recStatus@failed */
             PROP_INDEX_REC_EXCEPTION,  /* vx:X_recStatus@exception */
             PROP_INDEX_REC_STATE,      /* vx:X_recStatus@recState */
             PROP_INDEX_REMINDER_STATUS,/* vx:X_reminderStatus */
             PROP_INDEX_BOOKING_SOURCE, /* vx:X_bookingSource */
             PROP_INDEX_CANONICAL_NAME, /* vx:X_canonicalName */
             PROP_INDEX_IS_SERIES_LINKED, /* vx:X_isSeriesLinked */
             PROP_INDEX_IS_VIEWED,      /* vx:X_isViewed */
             PROP_INDEX_PDL_DOWNLOAD_STATUS, /* vx:X_pdlDownloadStatus */
             PROP_INDEX_PUSH_LOCATOR,   /* vx:X_pushLocator */
             PROP_INDEX_SYSTEM_SHAREABLE,  /* vx:X_systemShareable */
             PROP_INDEX_CONTENT_FLAGS,  /* vx:X_ContentFlags */
             PROP_INDEX_FINAL_EXPIRY_DATE, /* vx:X_FinalExpiryDate */
             PROP_INDEX_FECM_ID,        /* vx:X_FECMID */
             PROP_INDEX_PURCHASE_PACKET, /* vx:X_PurchasePacket@Valid */
             PROP_INDEX_PURCHASE_PACKET_VALID, /* vx:X_PurchasePacket@Valid */
             PROP_INDEX_BOOKING_TIME_OFFSET, /* vx:X_bookingTimeOffset */
             PROP_INDEX_IS_PLAYING,          /* vx:X_isPlaying */
             PROP_INDEX_IS_COLLAPSED,        /* vx:X_isCollapsed */
             PROP_INDEX_SIGNUP_ID,            /* vx:X_SignupID */
             PROP_INDEX_IS_FULLY_VIEWED,        /* vx:X_isFullyViewed */
             PROP_INDEX_EPG_INFO_BITS,          /* vx:X_EpgInfoBits */
             PROP_INDEX_CONTENT_SRC_URL,        /* vx:X_ContentSourceURL */
             PROP_INDEX_UCRID,                  /* vx:X_UCRID */
             PROP_INDEX_XTV_ASSET_ID,           /* vx:X_assetID */
             PROP_INDEX_GROUP_PROG_ID,          /* vx:X_groupID */
             PROP_INDEX_PDL_CONTENT_TYPE,       /* vx:X_PDLContentType */
             PROP_INDEX_DISK_ESTIMATED_SIZE,    /* vx:X_DiskEstimatedSize */
             PROP_INDEX_SERIES_TITLE,           /* upnp:seriesTitle */
             PROP_INDEX_MAX_ENTITLEMENT_DATE,   /* vx:X_MED */
             PROP_INDEX_IPVOD_EXPIRY_TIME,      /* vx:X_IPVODExpiryTime */
             PROP_INDEX_OPPV_CODE,              /* vx:X_OPPVCode */
             PROP_INDEX_SIGNUP_BOOKING_SAVE,    /* vx:X_SignupBookingSave */
             PROP_INDEX_PDL_DOWNLOAD_END_TIME,   /* vx:X_pdlDownloadCompletionTime */
             PROP_INDEX_PDL_DOWNLOADED_SIZE,     /* vx:X_pdlDownloadedSize */
             PROP_INDEX_PDL_LIST_POSITION,       /* vx:X_pdlListPosition */
             PROP_INDEX_PDL_RESUME_ORDER,        /* vx:X_pdlResumeOrder */
             PROP_INDEX_PDL_SESSION_STATE,       /* vx:X_pdlSessionState */
             PROP_INDEX_PDL_SUSPEND_REASON,           /* vx:X_pdlSuspendReason */
             PROP_INDEX_PDL_PLAYBACK_AVAILABLE,  /* vx:X_pdlPlaybackAvailable */
             PROP_INDEX_EXPIRATION_TIME,        /* vx:X_expirationTime *//*CQ1479441*/
             PROP_INDEX_GROUP_TYPE,              /* vx:X_groupType *//*CQ1479441*/
             PROP_INDEX_PDL_CATALOGUE_ID,       /* vx:X_pdlCatalogueID *//*CQ1739035*/
             PROP_INDEX_OFFER_ID,               /* vx:X_offerId */
             PROP_INDEX_REPORTED_VIEWED,        /* vx:X_reportedViewed */
             PROP_INDEX_PRICE,                   /*upnp:price*/ /*CQ1744146*/
             PROP_INDEX_PRICE_CURRENCY,           /*upnp:price@currency*/ /*CQ1744146*/
             PROP_INDEX_RES_EXT,                /* upnp:resExt */
             PROP_INDEX_RES_EXT_ID,             /* upnp:resExt@id */
             PROP_INDEX_TRANSCODING_PROFILES,   /* vx:X_transcodingProfiles */
             PROP_INDEX_TRANSFORM_INFO,                 /* vx:X_transformInfo */
             PROP_INDEX_TRANSFORM_INFO_TFM_PERCENTAGE,  /* vx:X_transformInfo@transformPercentage */
             PROP_INDEX_TRANSFORM_INFO_LIST_POSITION,   /* vx:X_transformInfo@listPosition */
             PROP_INDEX_TRANSFORM_INFO_CONTENT_STATUS,   /* vx:X_transformInfo@contentStatus */
             PROP_INDEX_TRANSFORM_INFO_TASK_ID,         /* vx:X_transformInfo@transformTaskID */
             PROP_INDEX_TRANSFORM_INFO_TASK_STATE,      /*vx:X_transformInfo@transformTaskState*/
             PROP_INDEX_TRANSFORM_INFO_PROGRESS_MSG,    /*vx:X_transformInfo@progressMessage*/
             PROP_INDEX_TRANSFORM_INFO_BOOKING_STATUS,  /* vx:X_transformInfo@BookingStatus */
             PROP_INDEX_XTV_PHY_ASSET_ID,               /* vx:X_XtvPhyAssetId */
             PROP_INDEX_PVR_MODE_STATUS,                 /* vx:X_NDS_PVRMode */
             PROP_INDEX_FLAGS_UHD_HDR10,                 /* vx:X_flags@uhdHdr10 */
             PROP_INDEX_FLAGS_UHD_HDR10_PLUS,            /* vx:X_flags@uhdHdr10Plus */
             PROP_INDEX_FLAGS_UHD_HLG                    /* vx:X_flags@uhdHlg */
};

/* Error code list used by PVR plugin */
static UMS_DM_CDS_ERROR_INFO f_cds_error_list [] =
{
    {UPNP_ERROR_ACTION_FAILED, "Action Failed"},
    {UPNP_ERROR_OBJECT_RESTRICTED, "Restricted object"},
    {UPNP_ERROR_NO_SUCH_RESOURCE, "No such resource"},
    {UPNP_ERROR_ACCESS_DENIED, "Source resource access denied"},
    {UPNP_ERROR_PIN_VALIDATION_FAILED, "Pin Validation Failed"},
    {UPNP_ERROR_CODE_CARD_NOT_CONFIGURED, "Card Not Configured"},
    {UPNP_ERROR_CODE_PURCHASE_IN_PROGRESS, "Purchase is in progress"},
    {UPNP_ERROR_CODE_SYSTEM_BUSY, "System is busy"},
    {UPNP_ERROR_CODE_ACTION_NOT_ALLOWED, "Action not allowed"}

};

static UMS_DM_CDS_CONTAINER_UPDATE f_cds_cont_update = {UMS_PVR_MODE_LAST};

#ifdef PLANNER_TEST_USED
STATUS PostDestroyActionReply(void *params);
STATUS PostSKDestroyActionReply(void *params);
STATUS PostUpdateObjReply(void *params);
STATUS PostSKUpdateObjReply(void *params);
static void PrintDesc(void *payload, UBYTE payload_size);
#endif

/*******************************************************************************
 *
 *  Function Name : ConvertPCDBPropIdToType
 *  Description   : Converts the PCDB prop to the PCDB search param type
 *
 *  Parameters    : In : pcdb_prop_id - PCDB prop id
 *
 *
 *  Changes       : NONE
 *  Returns       : PCDB_PARAM_TYPE - Corresponding PCDB search param type
 *
 *
 ******************************************************************************/

static PCDB_PARAM_TYPE ConvertPCDBPropIdToType(PCDB_PROP pcdb_prop_id)
{
    PCDB_PARAM_TYPE param_type =  PCDB_PARAM_TYPE_UNDEF;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "ConvertPCDBPropIdToType",
                      "pcdb_prop_id = %u", pcdb_prop_id));

    switch(pcdb_prop_id)
    {
        case E_PCDB_PROP_EVENT_NAME:
             param_type = PCDB_PARAM_TYPE_EVENT_NAME;
             break;
        case E_PCDB_PROP_EXT_EVENT_DESCR:
             param_type = PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
             break;
       case E_PCDB_PROP_SERIES_ID:
             param_type = PCDB_PARAM_TYPE_SERIES_ID;
             break;
       case E_PCDB_PROP_LOGICAL_CHANNEL:
             param_type = PCDB_PARAM_TYPE_LOGICAL_CHANNEL;
             break;
       case E_PCDB_PROP_FED:
             param_type = PCDB_PARAM_TYPE_FED;
             break;
       case E_PCDB_PROP_GENRE:
             param_type = PCDB_PARAM_TYPE_GENRE;
             break;
       case E_PCDB_PROP_SUBGENRE:
             param_type = PCDB_PARAM_TYPE_SUB_GENRE;
             break;
       case E_PCDB_PROP_START_TIME:
             param_type = PCDB_PARAM_TYPE_START_TIME;
             break;
       case E_PCDB_PROP_END_TIME:
             param_type = PCDB_PARAM_TYPE_END_TIME;
             break;
       case E_PCDB_PROP_RATING:
             param_type = PCDB_PARAM_TYPE_PARENTAL_RATING;
             break;
       case E_PCDB_PROP_IPPV:
       case E_PCDB_PROP_OPPV:
             param_type =  PCDB_PARAM_TYPE_PPV_STAT;
             break;
       case E_PCDB_PROP_VIEWED:
             param_type =  PCDB_PARAM_TYPE_IS_VIEWED;
             break;
       case E_PCDB_PROP_LOCK_STATUS:
             param_type =  PCDB_PARAM_TYPE_IS_EVENT_LOCKED;
             break;
       case E_PCDB_PROP_KEEP:
            param_type = PCDB_PARAM_TYPE_KEEP;
            break;
       case E_PCDB_PROP_SYSTEM_SHAREABLE:
             param_type =  PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE;
             break;
       case E_PCDB_PROP_STREAM_DEFINITION_TYPE:
             param_type = PCDB_PARAM_TYPE_STREAM_DEFINITION;
             break;
       case E_PCDB_PROP_RECORD_STATUS:
             param_type =  PCDB_PARAM_TYPE_RECORD_STATUS;
             break;
       case E_PCDB_PROP_PDL_DOWNLOAD_STATUS:
             param_type =  PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
             break;
       case E_PCDB_PROP_CONTENT_STATUS:/* CQ1277031 */
             param_type =  PCDB_PARAM_TYPE_CONTENT_STATUS;
             break;
       case E_PCDB_PROP_REMINDER_STATUS:
             param_type =  PCDB_PARAM_TYPE_REMINDER_STATUS;
             break;
       case E_PCDB_PROP_LOCATOR_EVENT:
             param_type = PCDB_PARAM_TYPE_LOCATOR_EVENT;
             break;
       case E_PCDB_PROP_PROGRAM_ID:
             param_type = PCDB_PARAM_TYPE_PROGRAM_ID;
             break;
       case E_PCDB_PROP_PDL_CONTENT_TYPE:
             param_type = PCDB_PARAM_TYPE_PDL_CONTENT_TYPE;
             break;
       case E_PCDB_PROP_BOOKING_TYPE:
             param_type = PCDB_PARAM_TYPE_BOOKING_TYPE;
             break;
       case E_PCDB_PROP_BASE_BOOKING_TYPE:
             param_type = PCDB_PARAM_TYPE_BASE_BOOKING_TYPE;
             break;
       case E_PCDB_PROP_BOOKING_SOURCE:
             param_type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
             break;
       case E_PCDB_PROP_IS_COLLAPSED:
             param_type = PCDB_PARAM_TYPE_DO_COLLAPSE;
             break;
       case E_PCDB_PROP_PROP_FLAGS:
             param_type = PCDB_PARAM_TYPE_PROP_FLAGS;
             break;
       case E_PCDB_PROP_HEP_PURCHASED:
             param_type = PCDB_PARAM_TYPE_IS_HEP_PURCHASED;
             break;
       case E_PCDB_PROP_SUBSCRIPTION:
             param_type = PCDB_PARAM_TYPE_IS_SUBSCRIPTION;
             break;
       case E_PCDB_PROP_CLEAR:
             param_type = PCDB_PARAM_TYPE_IS_CLEAR;
             break;
       case E_PCDB_PROP_DOWNLOAD_END_TIME: /* CQ 1488686 */
             param_type = PCDB_PARAM_TYPE_DOWNLOAD_END_TIME;
             break;
       case E_PCDB_PROP_SIGNUP_BOOKING_SAVE: /*CQ 1489840*/
             param_type = PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE;
             break;
       case E_PCDB_PROP_SIGNUP_ID: /* CQ 1490143 */
             param_type = PCDB_PARAM_TYPE_SIGNUP_ID;
              break;
       case E_PCDB_PROP_STRATEGY_SERIES:
             param_type = PCDB_PARAM_TYPE_STRATEGY_SERIES;
              break;
       case E_PCDB_PROP_GROUP_TYPE:/*CQ1479441*/
            param_type = PCDB_PARAM_TYPE_GROUP_TYPE;
            break;
#ifdef ENABLE_SYNC_AND_GO
       case E_PCDB_PROP_TRANSCODE_PROGRAM_ID:
            param_type = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;
            break;
        case E_PCDB_PROP_TRANSCODE_BOOKING_STATUS:
             param_type = PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS;
             break;
       case E_PCDB_PROP_IS_STREAMABLE:
            param_type = PCDB_PARAM_TYPE_IS_STREAMABLE;
            break;
       case E_PCDB_PROP_IS_SIDELOADABLE:
           param_type = PCDB_PARAM_TYPE_IS_SIDELOADABLE;
           break;
#endif /* ENABLE_SYNC_AND_GO */
       default:
             break;
    }
    return param_type;
}

/*******************************************************************************
 *
 *  Function Name : ConvertXServTypeToUpnp
 *  Description   : Converts the XCATALOG service type values to
 *                  the UPNP values defined for service type
 *
 *  Parameters    : In : x_serv_type - X_SERVICE_TYPE value
 *
 *
 *  Changes       : NONE
 *  Returns       : ULONG - corresponding UPNP service type values
 *
 *
 ******************************************************************************/
ULONG ConvertXServTypeToUpnp(ULONG x_serv_type)
{
    ULONG upnp_serv_type = 0;

    switch(x_serv_type)
    {
        case E_XSERVICE_DIGITAL_TV:
            upnp_serv_type = UPNP_SERV_TYPE_DIGITAL_TV;
            break;
        case E_XSERVICE_DIGITAL_RADIO:
            upnp_serv_type = UPNP_SERV_TYPE_DIGITAL_RADIO;
            break;
        case E_XSERVICE_TELETEXT:
            upnp_serv_type = UPNP_SERV_TYPE_TELETEXT;
            break;
        case E_XSERVICE_NVOD_REFERENCE:
            upnp_serv_type = UPNP_SERV_TYPE_NVOD_REFERENCE;
            break;
        case E_XSERVICE_NVOD_TIME_SHIFT:
            upnp_serv_type = UPNP_SERV_TYPE_NVOD_TIME_SHIFT;
            break;
        case E_XSERVICE_MOSAIC:
            upnp_serv_type = UPNP_SERV_TYPE_MOSAIC;
            break;
        case E_XSERVICE_PAL_CODED:
            upnp_serv_type = UPNP_SERV_TYPE_PAL_CODED;
            break;
        case E_XSERVICE_SECAM_CODED:
            upnp_serv_type = UPNP_SERV_TYPE_SECAM_CODED;
            break;
        case E_XSERVICE_D_D2_MAC_CODED:
            upnp_serv_type = UPNP_SERV_TYPE_D_D2_MAC_CODED;
            break;
        case E_XSERVICE_FM_RADIO:
            upnp_serv_type = UPNP_SERV_TYPE_FM_RADIO;
            break;
        case E_XSERVICE_NTSC_CODED:
            upnp_serv_type = UPNP_SERV_TYPE_NTSC_CODED;
            break;
        case E_XSERVICE_DATA_BROADCAST:
            upnp_serv_type = UPNP_SERV_TYPE_DATA_BROADCAST;
            break;
        case E_XSERVICE_RCS_MAP:
            upnp_serv_type = UPNP_SERV_TYPE_RCS_MAP;
            break;
        case E_XSERVICE_RCS_FLS:
            upnp_serv_type = UPNP_SERV_TYPE_RCS_FLS;
            break;
        case E_XSERVICE_DVB_MHP:
            upnp_serv_type = UPNP_SERV_TYPE_DVB_MHP;
            break;
        case E_XSERVICE_MPEG2_HD_DIGITAL_TV:
        case E_XSERVICE_AVC_HD_DIGITAL_TV:
            upnp_serv_type = UPNP_SERV_TYPE_HD_DIGITAL_TV;
            break;
        case E_XSERVICE_AVC_HD_NVOD_TIME_SHIFTED:
            upnp_serv_type = UPNP_SERV_TYPE_HD_NVOD_TIME_SHIFTED;
            break;
        case E_XSERVICE_AVC_HD_NVOD_REFERENCE:
            upnp_serv_type = UPNP_SERV_TYPE_HD_NVOD_REFERENCE;
            break;
        case E_XSERVICE_PURE_INTERACTIVE:
            upnp_serv_type = UPNP_SERV_TYPE_PURE_INTERACTIVE;
            break;
        default:
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "ConvertXServTypeToUpnp",
                              "UnIdentified Service type = %u", x_serv_type));
            break;
    }
    return upnp_serv_type;
}
/*******************************************************************************
 *
 *  Function Name : SetBasicNodeParamBagData
 *  Description   : sets the basic node value into the parambag
 *  Parameters    : In/Out : param_bag - Param bag to be filled with data
 *                  In : pNode - UMS parse tree node corresponding to which
 *                               the param bag has to be filled
 *
 *  Changes       : NONE
 *  Returns       : OK - If successful
 *                  NOT_OK - If node is invalid
 *                  ERROR - IF search is not supported on the requested property
 *
 ******************************************************************************/
static STATUS SetBasicNodeParamBagData(PCDB_PARAMETER_BAG_PARAMETER *param_bag,
                                       struct UMS_SCP_Node *pNode)
{
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *client_prop = NULL;
    ULONG str_len = 0;
    STATUS status = OK;
    UBYTE temp = 0;
    SYSTEMTIME_TIMEDATE timedate;

    UMS_CDS_UmsPropToItemProp(g_planner_plugin_master.cds_container.bound_item_type,
                              pNode->operation.relOp.ums_prop_id,
                              (void **)&client_prop);

    if ((client_prop != NULL) &&
        (client_prop >= &(g_planner_plugin_master.property[0])) &&
        (client_prop <= &(g_planner_plugin_master.property[UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY-1])))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "SetBasicNodeParamBagData",
                          "client_prop->db_prob_id = %u",
                          client_prop->db_prob_id));

        /*To put the data in the dat union*/
        switch(client_prop->db_prob_id)
        {
            case E_PCDB_PROP_RATING:
            case E_PCDB_PROP_GENRE:
            case E_PCDB_PROP_SUBGENRE:
            case E_PCDB_PROP_RECORD_STATUS:
            case E_PCDB_PROP_SERIES_ID:
            case E_PCDB_PROP_LOGICAL_CHANNEL:
            case E_PCDB_PROP_PDL_DOWNLOAD_STATUS:/* CQ1277031 */
            case E_PCDB_PROP_CONTENT_STATUS:
            case E_PCDB_PROP_REMINDER_STATUS:
            case E_PCDB_PROP_PDL_CONTENT_TYPE:
            case E_PCDB_PROP_BOOKING_TYPE:
            case E_PCDB_PROP_BASE_BOOKING_TYPE:
            case E_PCDB_PROP_BOOKING_SOURCE:
            case E_PCDB_PROP_PROP_FLAGS:
            case E_PCDB_PROP_IS_COLLAPSED:
            case E_PCDB_PROP_GROUP_TYPE:/*CQ1479441*/
            case E_PCDB_PROP_SIGNUP_ID: /* CQ 1490143  */
#ifdef ENABLE_SYNC_AND_GO
            case E_PCDB_PROP_TRANSCODE_BOOKING_STATUS:
#endif /*ENABLE_SYNC_GO*/
            {
                 param_bag->data.int_value = atoi(pNode->operation.relOp.value);

                 UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                   "SetBasicNodeParamBagData",
                                   "setting integer value = %u to param bag",
                                   param_bag->data.int_value));
            }
            break;

            case E_PCDB_PROP_STREAM_DEFINITION_TYPE:
            {
                if (PROP_INDEX_FLAGS_UHD_HDR10 == client_prop->global_table_prop_id)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT;
                }
                else if (PROP_INDEX_FLAGS_UHD_HDR10_PLUS == client_prop->global_table_prop_id)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT;
                }
                else if (PROP_INDEX_FLAGS_UHD_HLG == client_prop->global_table_prop_id)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT;
                }
                else if (PROP_INDEX_FLAGS_UHD == client_prop->global_table_prop_id)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT;
                }
                else if (PROP_INDEX_FLAGS_HD == client_prop->global_table_prop_id)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_HD_EVENT;
                }
                else if (PROP_INDEX_FLAGS_SD == client_prop->global_table_prop_id)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_SD_EVENT;
                }
                else
                {
                    /* Will not come here */
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "SetBasicNodeParamBagData",
                                      "setting unknown integer value = %u to param bag",
                                      param_bag->data.int_value));
                }

                temp = (UBYTE)atoi(pNode->operation.relOp.value);

                if (temp == 0)
                {
                    if (param_bag->mOperator == PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO)
                    {
                        param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                    }
                    else if(param_bag->mOperator == PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO)
                    {
                        param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                    }
                }
            }
            break;

            case E_PCDB_PROP_IPPV:
            case E_PCDB_PROP_OPPV:
            case E_PCDB_PROP_VIEWED:
            case E_PCDB_PROP_LOCK_STATUS:
            case E_PCDB_PROP_SYSTEM_SHAREABLE:
            case E_PCDB_PROP_KEEP:
            case E_PCDB_PROP_HEP_PURCHASED:
            case E_PCDB_PROP_SUBSCRIPTION:
            case E_PCDB_PROP_CLEAR:
            case E_PCDB_PROP_SIGNUP_BOOKING_SAVE: /*CQ 1489840*/
            case E_PCDB_PROP_STRATEGY_SERIES:     /* CQ 1490143 */
#ifdef ENABLE_SYNC_AND_GO
            case E_PCDB_PROP_IS_STREAMABLE:
            case E_PCDB_PROP_IS_SIDELOADABLE:
#endif /*ENABLE_SYNC_AND_GO*/
            {
                if (client_prop->db_prob_id == E_PCDB_PROP_IPPV)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IPPV;
                }
                else if (client_prop->db_prob_id == E_PCDB_PROP_OPPV)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_OPPV;
                }
                else if (client_prop->db_prob_id == E_PCDB_PROP_VIEWED)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_VIEWED;
                }
                else if (client_prop->db_prob_id == E_PCDB_PROP_LOCK_STATUS)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_LOCKED;
                }
                else if (client_prop->db_prob_id == E_PCDB_PROP_SYSTEM_SHAREABLE)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_KEEP)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_KEEP;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_HEP_PURCHASED)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_HEP_PURCHASED;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_SUBSCRIPTION)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_SUBSCRIPTION;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_CLEAR)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_CLEAR;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_SIGNUP_BOOKING_SAVE) /*CQ 1489840*/
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_SIGNUP_BOOKING_SAVE;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_STRATEGY_SERIES) /* CQ 1490143 */
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP;
                }
#ifdef ENABLE_SYNC_AND_GO
                else if(client_prop->db_prob_id == E_PCDB_PROP_IS_STREAMABLE)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_STREAMABLE;
                }
                else if(client_prop->db_prob_id == E_PCDB_PROP_IS_SIDELOADABLE)
                {
                    param_bag->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_SIDELOADABLE;
                }
#endif /* ENABLE_SYNC_AND_GO */
                else
                {
                    /* Will not come here */
                }

                temp = (UBYTE)atoi(pNode->operation.relOp.value);

                /* PCDB doesn't support */
                if (temp == 0)
                {
                    if (param_bag->mOperator == PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO)
                    {
                        param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                    }
                    else if(param_bag->mOperator == PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO)
                    {
                        param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                    }
                }
            }
            break;

            case E_PCDB_PROP_START_TIME:
            case E_PCDB_PROP_END_TIME:
            case E_PCDB_PROP_FED:
            case E_PCDB_PROP_DOWNLOAD_END_TIME: /* CQ 1488686 */
            {
                UMS_FMT_ParseUtcTime((UMS_String)pNode->operation.relOp.value,
                                     true, &timedate);

                param_bag->data.int_value = (XULONG)timedate;

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SetBasicNodeParamBagData",
                                  "setting integer value = %u to param bag",
                                  param_bag->data.int_value));
            }
            break;
            case E_PCDB_PROP_EVENT_NAME:
            case E_PCDB_PROP_EXT_EVENT_DESCR:
            case E_PCDB_PROP_LOCATOR_EVENT:
            {

               param_bag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
               str_len = strlen(pNode->operation.relOp.value);
               param_bag->data.string_data.string.plain_string.pString = UPNP_MGR_MemoryAllocate(str_len + 1);

               strcpy((char *)param_bag->data.string_data.string.plain_string.pString,
                      pNode->operation.relOp.value);
               param_bag->data.string_data.string.plain_string.string_len = str_len;

               UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "SetBasicNodeParamBagData",
                                 "setting string value = %s to param bag",
                                 param_bag->data.string_data.string.plain_string.pString));
            }
            break;
#ifdef ENABLE_SYNC_AND_GO
            case E_PCDB_PROP_TRANSCODE_PROGRAM_ID:
            {
                UMS_TFM_DM_GetProgIDFromTfmTaskID(pNode->operation.relOp.value,&param_bag->data.int_value);
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SetBasicNodeParamBagData",
                                  "setting integer value = %u to param bag",
                                   param_bag->data.int_value));
                break;
            }
#endif /* ENABLE_SYNC_AND_GO */
            case E_PCDB_PROP_PROGRAM_ID:
            {
                status = GetProgIdFromRecordTaskId(pNode->operation.relOp.value,
                                &param_bag->data.int_value);
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SetBasicNodeParamBagData",
                                  "setting integer value = %u to program id "
                                  "param bag, status[%d]",
                                  param_bag->data.int_value, status));
                break;
            }

            default:
            {
              UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "SetBasicNodeParamBagData",
                                "Search not supported on PCDB prop id = %u",
                                client_prop->db_prob_id));
               status = ERROR;
               break;
            }
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "SetBasicNodeParamBagData",
                          "Invalid client prop id "));
         status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateBasicNodeParamBag
 *  Description   : Creates the param bag having the search criteria info
 *                  for a basic node from the UMS parse tree.
 *                  Please refer #FormPCDBSearchCriteria for the rules applied in this function
 *  Parameters    : In/Out : param_bag - Param bag to be filled with details
 *                  In : pNode - UMS parse tree node corresponding to which
 *                               the param bag has to be filled
 *
 *  Changes       : NONE
 *  Returns       : OK - If successful
 *                  NOT_OK - If node is invalid or not supported
 *
 ******************************************************************************/
static STATUS CreateBasicNodeParamBag(PCDB_PARAMETER_BAG_PARAMETER *param_bag,
                                      struct UMS_SCP_Node *pNode)
{
    STATUS status = OK;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *client_prop = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "CreateBasicNodeParamBag",
                      "Entered"));

    if(UMS_CDS_UmsPropToItemProp(g_planner_plugin_master.cds_container.bound_item_type,
                              pNode->operation.relOp.ums_prop_id,
                              (void **)&client_prop) == UMS_CDS_STATUS_OK)
    {
        /* to be filled later if associated with logical operator when parsing binary operand case UMS_SCP_BINARY */
        param_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

        switch(pNode->operation.relOp.cds_op)
        {
            case UMS_SCP_OP_EQ:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                break;
            case UMS_SCP_OP_NEQ:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                break;
            case UMS_SCP_OP_LT:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN;
                break;
            case UMS_SCP_OP_GT:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN;
                break;
            case UMS_SCP_OP_LTE:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN_OR_EQUALS_TO;
                break;
            case UMS_SCP_OP_GTE:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO;
                break;
            case UMS_SCP_OP_CONTAINS:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
                break;
            case UMS_SCP_OP_NCONTAINS:
                param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN;
                break;
            case UMS_SCP_OP_DERIVED_FROM:
            default:
                 status = NOT_OK;
                break;
        }

        if (status == OK)
        {
            param_bag->type = ConvertPCDBPropIdToType(client_prop->db_prob_id);
            status = SetBasicNodeParamBagData(param_bag, pNode);
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                          "CreateBasicNodeParamBag",
                          "UMS_CDS_UmsPropToItemProp failed for UMS prop id %u",
                          pNode->operation.relOp.ums_prop_id));

    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateParamBag
 *  Description   : Creates a parameter for the specified node of the parse tree passed by UMS
 *                  Please refer #FormPCDBSearchCriteria for the rules applied in this function
 *  Parameters    :   [In/out] : param_bag - Pointer to an array of param bags
 *                    [In] : entry_index - Index in the list of param bag to be filled
 *                    [In] : max_index - Max Index in the list of param bags passed
 *                    [In] : pNode - Node in the parse tree to be filled in param bag
 *  Changes       : param_bag
 *  Returns       : OK - if successfull
 *                  NOT_OK - On Failure
 *                  ERROR - If search is not supported
 *
 ******************************************************************************/
static STATUS CreateParamBag(PCDB_PARAMETER_BAG_PARAMETER *param_bag, UBYTE entry_index,
                      UBYTE max_index, struct UMS_SCP_Node *pNode)
{
    STATUS status = OK;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "CreateParamBag",
                      "Entered entry_index = %u max_index = %u",
                      entry_index,max_index ));

    if(entry_index < max_index)
    {
        switch(pNode->opType)
        {
            case UMS_SCP_BINARY:
            {
                if(pNode->operation.binaryOp.cds_op == UMS_SCP_OP_AND)
                {
                    param_bag[entry_index].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "CreateParamBag",
                                      "Setting PCDB_PARAMETER_LOGIC_OPERATOR_AND at index = %u",
                                      entry_index));
                }
                else if(pNode->operation.binaryOp.cds_op == UMS_SCP_OP_OR)
                {
                    param_bag[entry_index].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "CreateParamBag",
                                      "Setting PCDB_PARAMETER_LOGIC_OPERATOR_OR at index = %u",
                                      entry_index));
                }
                break;
            }
            case UMS_SCP_UNARY:
            {
                if(pNode->operation.unaryOp.cds_op == (int)PCDB_PARAM_TYPE_OPEN_PARANTHESIS)
                {
                    param_bag[entry_index].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;
                    param_bag[entry_index].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE; /* always none */

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "CreateParamBag",
                                      "Setting PCDB_PARAM_TYPE_OPEN_PARANTHESIS at index = %u",
                                      entry_index));
                }
                else
                {
                    param_bag[entry_index].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
                    /* to be filled later if associated with logical operator when parsing binary operand case UMS_SCP_BINARY */
                    param_bag[entry_index].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "CreateParamBag",
                                      "Setting PCDB_PARAM_TYPE_CLOSE_PARANTHESIS at index = %u",
                                      entry_index));
                }
                param_bag[entry_index].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[entry_index].data.int_value = 0;
                break;
            }
            case UMS_SCP_BASIC:
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "CreateParamBag",
                                  "Creating Basic Node at index = %u",
                                  entry_index));

                status = CreateBasicNodeParamBag(&(param_bag[entry_index]), pNode);
                if (status != OK)
                {
                    break;
                }
            }
            break;
            default:
                status = NOT_OK;
                break;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "CreateParamBag",
                          "Invalid index passed"));
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ReleaseSearchParamBagMemory
 *  Description   : Releases the memmory allocated to hold the search string in the param bag
 *  Parameters    : In : sch_param_bag - pointer to the list of param bags
 *
 *                  In : num_of_parambag - Num of param bags in sch_param_bag
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void ReleaseSearchParamBagMemory(PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag,
                                         UBYTE num_of_parambag)
{
    UBYTE indx;
    PCDB_PARAMETER_BAG_PARAMETER *temp_sch_bag;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "ReleaseSearchParamBagMemory",
                     "Entered"));

    if (sch_param_bag != NULL)
    {
        for(indx = 0; indx < num_of_parambag; indx++)
        {
            temp_sch_bag = &(sch_param_bag[indx]);
            switch(temp_sch_bag->type)
            {
               /* Only these two search properties carry string data any new properties
                  supported must be handle here */
               case PCDB_PARAM_TYPE_EVENT_NAME:
               case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
               case PCDB_PARAM_TYPE_LOCATOR_EVENT:
                    {
                        if (temp_sch_bag->data.string_data.string_type == PCDB_STRING_TYPE_PLAIN_STRING)
                        {
                            if (NULL != temp_sch_bag->data.string_data.string.plain_string.pString)
                            {
                                UPNP_MGR_MemoryFree(temp_sch_bag->data.string_data.string.plain_string.pString);
                            }
                        }
                    }
                    break;
               default:
                    break;
            }
        }
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : FormatDestroyObjectDesc
 *  Description   : Formats the descriptor to send a destroy object request
 *                  the descriptor is of the form
 *
 *                  2 bytes   2 bytes   4 bytes      4 bytes
 *                 _ _ _ _ _ _ _ _ __ _ _ _ _ _ _ _ _ _ _ _ _ _
 *                |          |        |           |             |
 *                |Action Id | Length | Priv data | Program-Id  |
 *                |_ _ _ _ _ |_ _ _ _ |_ _ _ _ _ _|_ _ _ _ _ _ _|
 *
 *  Parameters    :   [In/out] : desc - pointer to hold the descriptor
 *                    [In] : program_id - XTV program Id
 *                    [priv_data] : priv data to be added to descriptor
 *
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/
static void FormatDestroyObjectDesc(UBYTE *desc,
                                    XPROGRAM_ID program_id, ULONG priv_data)
{
    USHORT i = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "FormatDestroyObjectDesc",
                     "program_id = %u priv_data = %u", program_id, priv_data));


    /* Action Id */
    /*lint -e572*/
    desc[i++] = MSB_ONLY(CDS_ACTION_DESTROY_CATALOG_OBJECT);
    desc[i++] = LSB_ONLY(CDS_ACTION_DESTROY_CATALOG_OBJECT);

    /* Descriptor Length */
    desc[i++] = MSB_ONLY(DESTROY_OBJECT_DESC_DATA_SIZE);
    desc[i++] = LSB_ONLY(DESTROY_OBJECT_DESC_DATA_SIZE);
    /*lint +e572*/

    /* Request handle as Priv data */
    desc[i++] = (UBYTE)((priv_data & 0xFF000000 )>> 24);
    desc[i++] = (UBYTE)((priv_data & 0x00FF0000 )>> 16);
    desc[i++] = (UBYTE)((priv_data & 0x0000FF00 )>> 8);
    desc[i++] = (UBYTE) (priv_data & 0x000000FF);

    /* Program id  */
    desc[i++] = (UBYTE)((program_id & 0xFF000000 )>> 24);
    desc[i++] = (UBYTE)((program_id & 0x00FF0000 )>> 16);
    desc[i++] = (UBYTE)((program_id & 0x0000FF00 )>> 8);
    desc[i++] = (UBYTE) (program_id & 0x000000FF);

    return;
}
/*******************************************************************************
 *
 *  Function Name : PostCDSActionReq
 *  Description   : Posts an CDS action request event to APP
 *
 *  Parameters    : [In] : event - event to be posted
 *                  [In] : payload - payload
 *                  [In] : payload_size - size of payload
 *
 *  Changes       :
 *  Returns       : OK - if event was posted successfully
 *                  NOT_OK - If failed to post the event
 *
 *
 ******************************************************************************/
static STATUS PostCDSActionReq(ULONG event, void *payload, UBYTE payload_size)
{
    STATUS status = NOT_OK;
    PL_CDS_ACTION_REQUEST cds_payload;

#ifdef PLANNER_TEST_USED
    PrintDesc(payload, payload_size);
#endif

    cds_payload.desc_buffer = (UBYTE *)payload;

    if ((OSQEasyPost(&cds_payload, sizeof(cds_payload), APP_EV_QUEUE,
                    OSGetTaskID(), APP_TASK, event)) == OS_NO_ERR)
    {
        status = OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "PostCDSActionReq",
                         "OSQEasyPost failed !!! "));
    }

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    if (PPM_API_STATUS_OK !=
        PPM_API_PostExtEvent(event, &cds_payload, (ULONG)sizeof(cds_payload)))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "PostCDSActionReq",
                         "PPM_API_PostExtEvent failed !!! "));
        status = ERROR;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AddPropetyToDesc
 *  Description   : Adds the requested property to the descriptor for a update object erquest
 *                  Adds the length as well as the property data to the descriptor
 *  Parameters    : [In] : desc - pointer to the descriptor buffer
 *                  [In] : index - Index within the descriptor buffer to start processing
 *                  [In] : prop - pointer to the update object prop to be added to descriptor
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 *
 *
 ******************************************************************************/
static void AddPropetyToDesc(UBYTE *desc, USHORT byte_index,
                             UBYTE prop_count)
{
    ULONG temp_prop;
    USHORT len = 0;
    USHORT indx = byte_index;
    USHORT app_prop = 0;
    UBYTE j = 0;
    UMS_DM_PLANNER_UPDATE_OBJECT_PROP *prop = NULL;

    /* Property descriptor loop */
    for(j=0; j < prop_count; j++)
    {
        prop = &(g_planner_plugin_master.update_obj_info.update_obj_props[j]);

        switch(prop->prop_id)
        {
            case PROP_INDEX_TITLE:
            {
                /* CQ 1486286 */
                /* Property Id */
                AddShortToDescriptor(desc, CDS_UPDATE_PROP_EVENT_NAME,&indx);

                len = EVENT_NAME_DESC_LEN + prop->prop_val_len;

                /* Length */
                AddShortToDescriptor(desc, len,&indx);

                /* Instance */
                AddByteToDescriptor(desc, prop->instance, &indx);

                /* Event name len */
                AddShortToDescriptor(desc, prop->prop_val_len,&indx);

                /* Copy the event name */
                AddByteStreamToDescriptor(desc, prop->prop_val,
                                          prop->prop_val_len,
                                          &indx);
            }
            break;

            case PROP_INDEX_BOOKING_TYPE:
            case PROP_INDEX_LAST_PLAYBACK_POS:
            {
                if (prop->prop_id == PROP_INDEX_BOOKING_TYPE)
                {
                    app_prop = CDS_UPDATE_PROP_BOOKING_TYPE;
                }
                else
                {
                    app_prop = CDS_UPDATE_PROP_LAST_PLAYBACK_POSITION;
                }

                /* Property Id */
                AddShortToDescriptor(desc, app_prop, &indx);

                /* Length */
                AddShortToDescriptor(desc, BOOKING_TYPE_DESC_LEN, &indx);

                /* Instance */
                AddByteToDescriptor(desc, prop->instance, &indx);

                temp_prop = (ULONG)atoi((char *)prop->prop_val);

                 /* Copy the property value */
                 AddLongToDescriptor(desc, temp_prop, &indx);
            }
            break;

            case PROP_INDEX_IS_PLAYING:
            case PROP_INDEX_BOOKING_KEEP:
            case PROP_INDEX_IS_VIEWED:
            case PROP_INDEX_IS_FULLY_VIEWED:
            case PROP_INDEX_SIGNUP_BOOKING_SAVE:
            {
                /* CQ 1262685 */
                if (prop->prop_id == PROP_INDEX_IS_PLAYING)
                {
                    app_prop = CDS_UPDATE_PROP_PLAYBACK_STATUS;
                }
                else if(prop->prop_id == PROP_INDEX_BOOKING_KEEP)
                {
                    app_prop = CDS_UPDATE_PROP_BOOKING_KEEP_STATUS;
                }
                else if(prop->prop_id == PROP_INDEX_IS_VIEWED)/* CQ 1486286 */
                {
                    app_prop = CDS_UPDATE_PROP_VIEWED_STATUS;
                }
                else if(prop->prop_id == PROP_INDEX_IS_FULLY_VIEWED)
                {
                    app_prop = CDS_UPDATE_PROP_FULLY_VIEWED_STATUS;
                }
                else if(prop->prop_id == PROP_INDEX_SIGNUP_BOOKING_SAVE)
                {
                    app_prop = CDS_UPDATE_PROP_SIGNUP_BOOKING_SAVE;
                }
                else
                {
                    /* Do nothing */
                }

                /* Property Id */
                AddShortToDescriptor(desc, app_prop, &indx);

                /* Length */
                AddShortToDescriptor(desc, BOOKING_KEEP_STATUS_DESC_LEN, &indx);

                /* Instance */
                AddByteToDescriptor(desc, prop->instance, &indx);

                /* Copy the property value */
                AddByteToDescriptor(desc, (UBYTE)atoi((char *)prop->prop_val) ,
                                    &indx);
            }
            break;

            case PROP_INDEX_REPORTED_VIEWED:
            {
                    /* Property Id */
                    AddShortToDescriptor(desc, CDS_UPDATE_PROP_VIEWED_REPORTED,&indx);

                    len = REPORTED_VIEWED_DESC_LEN + prop->prop_val_len;

                    /* Length */
                    AddShortToDescriptor(desc, len,&indx);

                    /* Instance */
                    AddByteToDescriptor(desc, prop->instance, &indx);

                    /* Event name len */
                    AddShortToDescriptor(desc, prop->prop_val_len,&indx);

                    /* Copy the event name */
                    AddByteStreamToDescriptor(desc, prop->prop_val,
                                              prop->prop_val_len,
                                              &indx);
            }
            break;

            default :
                 break;
        }
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : GetUpdateObjDescProps
 *  Description   : Gets the update object descriptor properties such as its length
 *                  and total no. of properties
 *
 *  Parameters    : [Out] : prop_count - No of prpperties to be added to descriptor
 *                  [Out] : total_len - Total length of all the properties in descriptor
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 *
 *
 ******************************************************************************/
static STATUS GetUpdateObjDescProps(UBYTE *prop_count, USHORT *total_len)
{
    USHORT desc_data_size = 0;
    UBYTE count = 0;
    STATUS status = OK;
    UBYTE i = 0;
    UMS_DM_PLANNER_UPDATE_OBJECT_PROP *prop = NULL;

    /* Calculate the total descriptor data length based on the param type */
    for (i = 0; i < MAX_UPDATE_OBJECT_PROPS; i++)
    {
        prop = &(g_planner_plugin_master.update_obj_info.update_obj_props[i]);

        switch(prop->prop_id)
        {
            case PROP_INDEX_TITLE:
            {
                /* Descriptor header */
                desc_data_size+= UPDATE_OBJ_PROP_DESC_HEADER_SIZE;
                /* 2bytes to hold the data length */
                desc_data_size+= 2;
                /* Data length */
                desc_data_size+= prop->prop_val_len;
                count++;
            }
            break;

            case PROP_INDEX_BOOKING_TYPE:
            case PROP_INDEX_LAST_PLAYBACK_POS:
            {
                /* Descriptor header */
                desc_data_size+= UPDATE_OBJ_PROP_DESC_HEADER_SIZE;
                /* Data length */
                desc_data_size+= ULONG_BYTES;
                count++;
            }
            break;

            case PROP_INDEX_IS_PLAYING:
            case PROP_INDEX_BOOKING_KEEP:
            case PROP_INDEX_IS_VIEWED:      /* CQ 1486286 */
            case PROP_INDEX_IS_FULLY_VIEWED:
            case PROP_INDEX_SIGNUP_BOOKING_SAVE:
            {
                /* Descriptor header */
                desc_data_size+= UPDATE_OBJ_PROP_DESC_HEADER_SIZE;
                /* Data length */
                desc_data_size+= UBYTE_BYTES;
                count++;
            }
            break;

            case PROP_INDEX_REPORTED_VIEWED:
                {
                    /* Descriptor header */
                    desc_data_size+= UPDATE_OBJ_PROP_DESC_HEADER_SIZE;
                    /* 2bytes to hold the data length */
                    desc_data_size+= 2;
                    /* Data length */
                    desc_data_size+= prop->prop_val_len;
                    count++;
            }
            break;

            default:
                break;
        }
    }

    *prop_count = count;
    *total_len = desc_data_size;

    return status;

}

/*******************************************************************************
 *
 *  Function Name : StartPCDBMonitorSession
 *  Description   : Creates and starts a monitor session with
 *                  PCDB which will be active to receive update notifications from PCDB
 *  Parameters    : None
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
static STATUS StartPCDBMonitorSession(void)
{
    STATUS status = NOT_OK;
    XSTATUS pcdb_stat;
    PCDB_SESSION_DATA session_data;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "StartPCDBMonitorSession",
                      "Entered"));

    if (g_planner_plugin_master.update_session_info.update_session_handle == PCDB_INVALID_SESSION_HANDLE)
    {
        session_data.session_type = PCDB_SESSION_TYPE_UPDATE;
        pcdb_stat = PCDB_CreateSessionEx(g_planner_plugin_master.pcdb_client.handle,
                                         session_data,
                                          &g_planner_plugin_master.update_session_info.update_session_handle);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "StartPCDBMonitorSession",
                    "update_session_handle = 0x%X",
                    g_planner_plugin_master.update_session_info.update_session_handle));

       if (pcdb_stat != XSTATUS_OK)
       {
           UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "StartPCDBMonitorSession",
                    "PCDB_CreateSessionEx failed pcdb_stat = %u", pcdb_stat));
       }
       else
       {
           status = OK;
       }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "StartPCDBMonitorSession",
                      "Exit status = %u",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : StopPCDBMonitorSession
 *  Description   : Stops the search session created with PCDB to receive
 *                  update notifications
 *  Parameters    : None
 *
 *
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void StopPCDBMonitorSession(void)
{
    if (g_planner_plugin_master.update_session_info.update_session_handle != PCDB_INVALID_SESSION_HANDLE)
    {
        (void)PCDB_ReleaseSession(g_planner_plugin_master.update_session_info.update_session_handle);
        g_planner_plugin_master.update_session_info.update_session_handle = PCDB_INVALID_SESSION_HANDLE;
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : FormPCDBSortCriteria
 *  Description   : Forms the PCDB sort criteria from UMS sort criteria
 *
 *  Parameters    :   In : sort_criteria - UMS sort criteria
 *              OUT: pcdb_sort_criteria - PCDB sort criteria
 *
 *  Changes       : NONE
 *  Returns       :  OK - Successful
 *              NOT_OK - failure
 *
 ******************************************************************************/
STATUS FormPCDBSortCriteria(PCDB_SORT_CRITERIA_LIST *pcdb_sort_criteria,
                            const struct UMS_CDS_SortCriteria *sort_criteria)
{
    STATUS ret_status = OK;
    ULONG itr = 0;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *property = NULL;
    void *client_prop = NULL;

    for(itr = 0; ((itr < PCDB_MAX_SORT_CRITERIA) &&
                  (itr < sort_criteria->num_criterion) && (ret_status == OK)); itr++)
    {
        pcdb_sort_criteria->criteria[itr].order_type =
                        (sort_criteria->criterion[itr].ascending == true) ? PCDB_SORT_ORDER_ASCENDING : PCDB_SORT_ORDER_DESCENDING;

        /* CQ 1482892 */
        UMS_CDS_UmsPropToItemProp(g_planner_plugin_master.cds_container.bound_item_type,
                                  sort_criteria->criterion[itr].ums_prop_id,
                                  &client_prop);

        if (NULL != client_prop )
        {
            property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop;

            switch(property->global_table_prop_id)
            {
                case PROP_INDEX_TITLE:    /*!< @brief Sort on Result Name. */
                    pcdb_sort_criteria->criteria[itr].field_type =
                                            PCDB_RESULT_SORT_FIELD_RESULT_NAME;
                    break;

                case PROP_INDEX_SCHD_START_TIME:   /*!< @brief Sort on Start Time of result. */
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_START_TIME;
                    break;

                case PROP_INDEX_CHANNEL_NR:        /*!< @brief Sort on Channel Nr of result*//*CQ1479441*/
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER;
                    break;

                case PROP_INDEX_PDL_DOWNLOAD_END_TIME: /* CQ 1488686 */
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME;
                    break;

                case PROP_INDEX_IS_SERIES_LINKED: /*CQ1479441*/
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_EVENT_GROUP;
                    break;

                case PROP_INDEX_EXPIRATION_TIME: /*CQ1479441*/
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME;
                    break;
                /*CQ1723942*/
                case PROP_INDEX_PDL_RESUME_ORDER:
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER;
                    break;

                case PROP_INDEX_TRANSFORM_INFO_LIST_POSITION:
                    pcdb_sort_criteria->criteria[itr].field_type =
                                                PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN;
                    break;

                default:
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "FormPCDBSortCriteria",
                                "Sort not supported by PCDB for prop = %u",
                                property->global_table_prop_id));

                    ret_status = NOT_OK;
                    break;
            }
        }
        else
        {
            ret_status = NOT_OK;
        }

        if (OK == ret_status)
        {
            pcdb_sort_criteria->num_sort_criterion++;
        }
    }

    return ret_status;

}

/*******************************************************************************
 *
 *  Function Name : GetNumberofParamBags
 *  Description   : Calculates the no. of param bags necessary to hold the PCDB search criteria.
 *                  Please refer #FormPCDBSearchCriteria for the rules applied in this function
 *  Parameters    :   In : tree - UMS search criteria tree
 *
 *
 *  Changes       : NONE
 *  Returns       : UBYTE : Num of param bags required
 *
 *
 ******************************************************************************/
UBYTE GetNumberofParamBags(struct UMS_SCP_Tree *tree)
{
    UBYTE num_of_parambags_req = 0;
    struct UMS_SCP_Node * p_node;
    UMS_SCP_TsHandle stack_handle = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "GetNumberofParamBags",
                      "Entered"));

    /* Create stack handle to start parsing the tree */
    stack_handle = UMS_SCP_TsCreate();

    if (stack_handle != 0)
    {
        p_node = tree->pNode;

        /* Push the root node on to stack */
        UMS_SCP_TsPush(stack_handle,p_node);

        while(UMS_SCP_TsIsEmpty(stack_handle) == false)
        {
            p_node = UMS_SCP_TsPeek(stack_handle);

            /* Inorder traversal of the Binary tree is fallowed */
            if(p_node->opType == UMS_SCP_BINARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
                    /* Mark the left node as visited ans pust the left node on to stack */
                    UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH,true);
                    UMS_SCP_TsPush(stack_handle,p_node->operation.binaryOp.lNode);
                }
                else if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_RIGHT_BRANCH) == false)
                {
                    /* Mark the right node as visited ans pust the right node on to stack */
                    UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_RIGHT_BRANCH,true);
                    UMS_SCP_TsPush(stack_handle,p_node->operation.binaryOp.rNode);
                }
                else
                {
                    /*All branchs are visited. To make the stack empty pop the last item from the stack*/
                    UMS_SCP_TsPop(stack_handle);
                }
            }
            else if(p_node->opType == UMS_SCP_UNARY)
            {
                /* Only valid unary operator is a paranthesis so increement by 2 */
                num_of_parambags_req += 2;

                (void)UMS_SCP_TsPop(stack_handle);

                UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
            }
            else
            {
                /* The operators UMS_SCP_OP_EXISTS and UMS_SCP_OP_DERIVED_FROM
                   are not supported so ignore them here */
                if ((p_node->operation.relOp.cds_op != UMS_SCP_OP_EXISTS) &&
                    (p_node->operation.relOp.cds_op != UMS_SCP_OP_DERIVED_FROM))
                {
                    num_of_parambags_req++;
                }
                (void)UMS_SCP_TsPop(stack_handle);
            }
        }

        /* Delete the stack handle */
        UMS_SCP_TsDelete(stack_handle);
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "GetNumberofParamBags",
                          "Failed to create Stack Handle "));

    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "GetNumberofParamBags",
                      "num_of_parambags_req = %u", num_of_parambags_req));

    return num_of_parambags_req;
}


bool IsUMSPropertyFound(struct UMS_SCP_Tree *tree, uint32_t ums_client_property_index)
{
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *client_prop = NULL;
    struct UMS_SCP_Node * p_node;
    struct UMS_SCP_Node *popped_node = NULL;
    UMS_SCP_TsHandle stack_handle = 0;
    bool isFound = false;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "IsUMSPropertyFound",
                      "Entered"));

    /* Create stack handle to start parsing the tree */
    stack_handle = UMS_SCP_TsCreate();

    if (stack_handle != 0)
    {
        p_node = tree->pNode;

        /* Push the root node on to stack */
        UMS_SCP_TsPush(stack_handle,p_node);

        while(UMS_SCP_TsIsEmpty(stack_handle) == false)
        {

            p_node = UMS_SCP_TsPeek(stack_handle);

            if(p_node->opType == UMS_SCP_BINARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
                    UMS_SCP_TsSetBranchVisited(stack_handle,
                                           UMS_SCP_TS_LEFT_BRANCH,true);

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "IsUMSPropertyFound",
                                     "Pushing Left child on to stack"));

                    UMS_SCP_TsPush(stack_handle,
                                   p_node->operation.binaryOp.lNode);
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "IsUMSPropertyFound",
                                     "Popping node from stack"));

                    popped_node = UMS_SCP_TsPop(stack_handle);

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "Pushing Right child on to stack"));

                    UMS_SCP_TsPush(stack_handle,
                                  popped_node->operation.binaryOp.rNode);
                }
            }
            else if(p_node->opType == UMS_SCP_UNARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
                    UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH,true);

                    /* UMS gives only one node UMS_SCP_UNARY for a parenthesis but PCDB expects open and
                       close parenthesis seperately so below operator is is modified to have open parenthesis while pushing the node and close parenthesis
                       will be realised while popping the same node */
                    p_node->operation.unaryOp.cds_op = (int)PCDB_PARAM_TYPE_OPEN_PARANTHESIS;

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "IsUMSPropertyFound",
                                     "Pushing unary expr on to stack"));

                    UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "IsUMSPropertyFound",
                                     "Popping node from stack"));

                    popped_node = UMS_SCP_TsPop(stack_handle);
                }
            }
            else
            {
                UMS_CDS_UmsPropToItemProp(g_planner_plugin_master.cds_container.bound_item_type,
                                          p_node->operation.relOp.ums_prop_id,
                                          (void **)&client_prop);
                if ((NULL != client_prop) && (client_prop->global_table_prop_id == ums_client_property_index))
                {
                    isFound = true;
                    break;
                }
                (void)UMS_SCP_TsPop(stack_handle);
            }
        }

        /* Delete the stack handle */
        UMS_SCP_TsDelete(stack_handle);
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "IsUMSPropertyFound",
                          "Failed to create Stack Handle "));
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "IsUMSPropertyFound",
                      "isFound = %u", isFound));

    return isFound;
}



/*******************************************************************************
 *
 *  Function Name : FormPCDBSearchCriteria
 *  Description   : Forms the PCDB search criteris from UMS parse tree
 *    The rules applied are as explained below.
 *
 *    If title matches "BATMAN" or "SUPERMAN" and parental rating is greater than 8 we would need to support parenthesis to mention the precedence of comparison operation.
 *    For the above search request we need to fill the param bag structure as follows:
 *    Num of param bag required would be 5
 *    1st param type would be PCDB_PARAM_TYPE_OPEN_PARANTHESIS with no operators filled.
 *    2nd param type would be PCDB_PARAM_TYPE_EVENT_NAME with math operator PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO and logical operator PCDB_PARAMETER_LOGIC_OPERATOR_OR. The data field will have string_data filled to BATMAN.
 *    3rd param type would also be PCDB_PARAM_TYPE_EVENT_NAME with the same math operator as previous param and logical operator PCDB_PARAMETER_LOGIC_OPERATOR_NONE. The data field will have string_data filled with SUPERMAN
 *    4th param type would be PCDB_PARAM_TYPE_CLOSE_PARANTHESIS with only logical operator filled as PCDB_PARAMETER_LOGIC_OPERATOR_AND.
 *    5th param type would be PCDB_PARAM_TYPE_PARENTAL_RATING with math operator PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN and data field will have int_value filled as 8.
 *    It would look as below mathematical expression:
 *    (A|B)&C
 *  Parameters    : In/Out : sch_param_bag - Array of Param bag to be filled with details
 *                  In : tree - UMS parse tree  corresponding to which
 *                               the param bag has to be filled
 *                  In : num_of_parambag - Num of param bags in sch_param_bag
 *
 *  Changes       : NONE
 *  Returns       : OK - If successful
 *                  NOT_OK - If node is invalid
 *                  ERROR - If search is not supported
 *
 ******************************************************************************/
STATUS FormPCDBSearchCriteria(PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag,
                                     struct UMS_SCP_Tree *tree,
                                     UBYTE num_of_parambag)
{
    STATUS status = NOT_OK;
    UMS_SCP_TsHandle stack_handle = 0;
    struct UMS_SCP_Node *p_node = NULL;
    struct UMS_SCP_Node *popped_node = NULL;
    UBYTE parambag_idx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "FormPCDBSearchCriteria",
                     "Entered"));

    stack_handle = UMS_SCP_TsCreate();

    if (stack_handle != 0)
    {
        p_node = tree->pNode;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "FormPCDBSearchCriteria",
                         "Pushing Root Node on to stack"));

        UMS_SCP_TsPush(stack_handle, p_node);

        while(UMS_SCP_TsIsEmpty(stack_handle) == false)
        {
            p_node = UMS_SCP_TsPeek(stack_handle);

            if(p_node->opType == UMS_SCP_BINARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
                    UMS_SCP_TsSetBranchVisited(stack_handle,
                                           UMS_SCP_TS_LEFT_BRANCH,true);

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "Pushing Left child on to stack"));

                    UMS_SCP_TsPush(stack_handle,
                                   p_node->operation.binaryOp.lNode);
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "Popping node from stack"));

                    popped_node = UMS_SCP_TsPop(stack_handle);

                    status = CreateParamBag(sch_param_bag,(parambag_idx-1),
                                            num_of_parambag,popped_node);
                    if (status != OK)
                    {
                        break;
                    }

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "Pushing Right child on to stack"));

                    UMS_SCP_TsPush(stack_handle,
                                  popped_node->operation.binaryOp.rNode);
                }
            }
            else if(p_node->opType == UMS_SCP_UNARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
                    UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH,true);

                    /* UMS gives only one node UMS_SCP_UNARY for a parenthesis but PCDB expects open and
                       close parenthesis seperately so below operator is is modified to have open parenthesis while pushing the node and close parenthesis
                       will be realised while popping the same node */
                    p_node->operation.unaryOp.cds_op = (int)PCDB_PARAM_TYPE_OPEN_PARANTHESIS;

                    status = CreateParamBag(sch_param_bag, parambag_idx++,
                                            num_of_parambag, p_node);

                    if (status != OK)
                    {
                        break;
                    }

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "Pushing unary expr on to stack"));

                    UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "Popping node from stack"));

                    popped_node = UMS_SCP_TsPop(stack_handle);

                    /* Modify the operator so that PCDB close parenthesis shall be added to param bag
                       This is because UMS provides only one node for parenthesis UMS_SCP_UNARY
                       not a seperate node for open and close parenthesis */
                    popped_node->operation.unaryOp.cds_op = (int)PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;

                    status = CreateParamBag(sch_param_bag,
                                            parambag_idx++,
                                            num_of_parambag,
                                            popped_node);
                    if (status != OK)
                    {
                        break;
                    }
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "FormPCDBSearchCriteria",
                                 "Popping node from stack"));

                popped_node = UMS_SCP_TsPop(stack_handle);

                /* UMS_SCP_OP_DERIVED_FROM and UMS_SCP_OP_EXISTSis not supported so throw error */
                if ((popped_node->operation.relOp.cds_op == UMS_SCP_OP_DERIVED_FROM) ||
                    (popped_node->operation.relOp.cds_op == UMS_SCP_OP_EXISTS))
                {

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "FormPCDBSearchCriteria",
                                      "Operator %u is not supported",
                                      popped_node->operation.relOp.cds_op));
                    status = NOT_OK;
                    break;
                }

                status = CreateParamBag(sch_param_bag, parambag_idx++,
                                        num_of_parambag, popped_node);
                if (status != OK)
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                     "FormPCDBSearchCriteria",
                                     "CreateParamBag failed"));
                    break;
                }
            }
        }
        UMS_SCP_TsDelete(stack_handle);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "FormPCDBSearchCriteria",
                     "Return status = %u", status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : GetFreeSearchSessionHandle
 *  Description   : Get a free search session handle from the list
 *
 *  Parameters    : [In/out] : handle - Search session handle
 *
 *
 *
 *  Changes       :
 *  Returns       : OK - if successfull
 *                  NOT_OK - On Failure
 *
 *
 ******************************************************************************/

STATUS GetFreeSearchSessionHandle(UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO **handle)
{
    STATUS status = NOT_OK;
    UBYTE i = 0;

    *handle = NULL;

    for(i=0; i<UMS_DM_PLANNER_PLUGIN_MAX_PCDB_SEARCH_SESSIONS; i++)
    {
        if(PCDB_INVALID_SESSION_HANDLE ==
                              g_planner_plugin_master.search[i].search_handle)
        {
            *handle = &(g_planner_plugin_master.search[i]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeSearchSessionHandle
 *  Description   : Frees a search session handle from the list
 *
 *  Parameters    : [In] : handle - Search session handle
 *
 *
 *
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/
void FreeSearchSessionHandle(UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *handle)
{
    handle->search_handle = PCDB_INVALID_SESSION_HANDLE;
    handle->actual_num_results = 0;
    handle->search_status = PCDB_SEARCH_STATUS_UNDEF;
}

/*******************************************************************************
 *
 *  Function Name : GetFreeObjectHandle
 *  Description   : Get a free object handle from the list
 *
 *  Parameters    :   [In/out] : object_handle - Object handle
 *
 *
 *
 *  Changes       :
 *  Returns       : OK - if successfull
 *                           NOT_OK - On Failure
 *
 *
 ******************************************************************************/
STATUS GetFreeObjectHandle(UMS_DM_PLANNER_PLUGIN_OBJECT **object_handle)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    *object_handle = NULL;

    for (indx = 0; indx < MAX_NUM_OF_OBJECT_HANDLES; indx++)
    {
        if (g_planner_plugin_master.planner_cont_object_handle[indx].session_handle
                                           == PCDB_INVALID_SESSION_HANDLE)
        {
            *object_handle = &(g_planner_plugin_master.planner_cont_object_handle[indx]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeObjectHandle
 *  Description   : Frees a object handle from the list
 *
 *  Parameters    : [In] : handle - Search session handle
 *
 *
 *
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/
void FreeObjectHandle(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle)
{
    object_handle->session_handle = PCDB_INVALID_SESSION_HANDLE;
    object_handle->program_id = XPROGRAM_ID_ILLEGAL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "FreeObjectHandle","Object Type: %d",
                      object_handle->ums_dm_object_type));

    if(UMS_DM_OBJECT_TYPE_BATCH_UPDATE == object_handle->ums_dm_object_type)
    {
        object_handle->object_list.object_data_list.num_of_prop = 0;

        if(NULL != object_handle->object_list.object_data_list.pcdb_props)
        {
            UPNP_MGR_MemoryFree(object_handle->object_list.object_data_list.pcdb_props);
            object_handle->object_list.object_data_list.pcdb_props  = NULL;
        }
        if(NULL != object_handle->object_list.object_data_list.ums_dm_props)
        {
            UPNP_MGR_MemoryFree(object_handle->object_list.object_data_list.ums_dm_props);
            object_handle->object_list.object_data_list.ums_dm_props  = NULL;
        }
    }
    object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_UNDEFINED;
    object_handle->uris_required    = UMS_DM_PVR_URI_TYPE_INVALID;
}

/*******************************************************************************
 *
 *  Function Name : GetFreeListHandle
 *  Description   : Get a free list handle from the list
 *
 *  Parameters    :   [In/out] : object_handle - List handle
 *
 *
 *
 *  Changes       :
 *  Returns       : OK - if successfull
 *                           NOT_OK - On Failure
 *
 *
 ******************************************************************************/
STATUS GetFreeListHandle(UMS_DM_PLANNER_LIST_HANDLE **list_handle)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    *list_handle = NULL;

    for (indx = 0; indx < MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if (g_planner_plugin_master.planner_list_handles[indx].PcdbSessionHandle
                                           == PCDB_INVALID_SESSION_HANDLE)
        {
            *list_handle = &(g_planner_plugin_master.planner_list_handles[indx]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeListHandle
 *  Description   : Frees a list handle from the list
 *
 *  Parameters    : [In] : handle - object list handle
 *
 *
 *
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/
void FreeListHandle(UMS_DM_PLANNER_LIST_HANDLE *list_handle)
{
    ULONG indx_i = 0;
    UMS_DM_BATCH_UPDATE_LIST *list = list_handle->list.batch_update_list;

    list_handle->PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    list_handle->start_index = 0;

    /* GetUpdateList Changes */
    if(((list_handle->list_type >= UMS_DM_LIST_TYPE_UPDATED) &&
       (list_handle->list_type <= UMS_DM_LIST_TYPE_ADDED))&&
       (list != NULL))
    {
        /* run through the loop to free the property list */
        for(indx_i = 0;indx_i < list_handle->total_num_items;indx_i++)
        {
            list[indx_i].prog_id     = 0;
            list[indx_i].object_data_list.num_of_prop = 0;

            if(NULL != list[indx_i].object_data_list.pcdb_props)
            {
                UPNP_MGR_MemoryFree(list[indx_i].object_data_list.pcdb_props);
                list[indx_i].object_data_list.pcdb_props = NULL;
            }
            if(NULL != list[indx_i].object_data_list.ums_dm_props)
            {
                UPNP_MGR_MemoryFree(list[indx_i].object_data_list.ums_dm_props);
                list[indx_i].object_data_list.ums_dm_props = NULL;
            }
        }
        UPNP_MGR_MemoryFree(list);
        list_handle->list.batch_update_list = NULL;
    }
    list_handle->list_type  = UMS_DM_LIST_TYPE_UNDEFINED;
    list_handle->total_num_items = 0;
}

/*******************************************************************************
 *
 *  Function Name : GetFreeSortOrder
 *  Description   : Get a free sort orderfrom the list
 *
 *  Parameters    :   [In/out] : sort_order - sort order
 *
 *
 *
 *  Changes       :
 *  Returns       : OK - if successfull
 *                           NOT_OK - On Failure
 *
 *
 ******************************************************************************/
STATUS GetFreeSortOrder(UMS_DM_PLANNER_SORT_ORDER **sort_order)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    *sort_order = NULL;

    for (indx = 0; indx < MAX_NUM_OF_SORT_ORDERS; indx++)
    {
        if (g_planner_plugin_master.planner_cont_sort_order[indx].in_use
                                           == false)
        {
            *sort_order = &(g_planner_plugin_master.planner_cont_sort_order[indx]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeSortOrder
 *  Description   : Frees a sort order from the list
 *
 *  Parameters    : [In] : sort_order - sort order to be freed
 *
 *
 *
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/
void FreeSortOrder(UMS_DM_PLANNER_SORT_ORDER *sort_order)
{
    sort_order->in_use = false;
    memset(&sort_order->sort_order, 0 , sizeof(sort_order->sort_order));
}

/*******************************************************************************
 *
 *  Function Name : GetFreeSearchFilter
 *  Description   : Get a free Search filter from the list
 *
 *  Parameters    :   [In/out] : search_filter - Search Filter
 *
 *
 *
 *  Changes       :
 *  Returns       : OK - if successfull
 *                           NOT_OK - On Failure
 *
 *
 ******************************************************************************/
STATUS GetFreeSearchFilter(UMS_DM_PLANNER_SEARCH_FILTER **search_filter)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    *search_filter = NULL;

    for (indx = 0; indx < MAX_NUM_OF_SEARCH_FILTERS; indx++)
    {
        if (g_planner_plugin_master.planner_cont_search_filter[indx].sch_param_bag
                                           == NULL)
        {
            *search_filter = &(g_planner_plugin_master.planner_cont_search_filter[indx]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeSearchFilter
 *  Description   : Frees a search filter from the list
 *
 *  Parameters    : [In] : search_filter - search filter to be freed
 *
 *
 *
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/
void FreeSearchFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter)
{
    if (search_filter->sch_param_bag != NULL)
    {
        ReleaseSearchParamBagMemory(search_filter->sch_param_bag, search_filter->num_of_params);
        UPNP_MGR_MemoryFree(search_filter->sch_param_bag);
    }
    search_filter->sch_param_bag = NULL;
    search_filter->num_of_params = 0;
}

/*******************************************************************************
 *
 *  Function Name : IsValidListHandle
 *  Description   : Checks whether the passed list handle is valid or not
 *
 *  Parameters    :   [In] : list_handle - Search Filter
 *
 *
 *
 *  Changes       :
 *  Returns       : true - if list handle is valid
 *                           false -if list handle is not valid
 *
 *
 ******************************************************************************/

bool IsValidListHandle(UMS_DM_PLANNER_LIST_HANDLE *list_handle)
{
    bool status = false;
    UBYTE indx = 0;

    for(indx= 0; indx < MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if (list_handle == &(g_planner_plugin_master.planner_list_handles[indx]))
        {
            status = true;
            break;
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "IsValidListHandle",
                     "Return status = %u", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsValidObjectHandle
 *  Description   : Checks whether the passed object handle is valid or not
 *
 *  Parameters    :   [In] : object_handle - Object Filter
 *
 *
 *
 *  Changes       :
 *  Returns       : true - if object handle is valid
 *                           false -if object handle is not valid
 *
 *
 ******************************************************************************/
bool IsValidObjectHandle(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle)
{
    bool status = false;

    /* This function shall be called while reading every property for an
       object hence to optimize we just compare that the address lies in
       the valid object hanlde address range */
    if ((object_handle >= &(g_planner_plugin_master.planner_cont_object_handle[0])) &&
        ((object_handle <= &(g_planner_plugin_master.planner_cont_object_handle[MAX_NUM_OF_OBJECT_HANDLES-1]))))
    {
        status = true;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "IsValidObjectHandle",
                     "Return status = %u", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsValidSearchFilter
 *  Description   : Checks whether the passed search filter is valid or not
 *
 *  Parameters    :   [In] : search_handle - Search Filter
 *
 *
 *
 *  Changes       : None
 *  Returns       : true - if Search Filter is valid
 *                           false -if Search Filter is not valid
 *
 *
 ******************************************************************************/
bool IsValidSearchFIlter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter)
{
    bool status = false;
    UBYTE indx = 0;

    for(indx= 0; indx <MAX_NUM_OF_SEARCH_FILTERS; indx++)
    {
        if (search_filter == &(g_planner_plugin_master.planner_cont_search_filter[indx]))
        {
            status = true;
            break;
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "IsValidSearchFIlter",
                     "Return status = %u", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsValidSortOrder
 *  Description   : Checks whether the passed sort order is valid or not
 *
 *  Parameters    :   [In] : sort_order - Sort Order
 *
 *
 *
 *  Changes       :
 *  Returns       : true - if sort order is valid
 *                           false -if sort order is not valid
 *
 *
 ******************************************************************************/
bool IsValidSortOrder(UMS_DM_PLANNER_SORT_ORDER *sort_order)
{
    bool status = false;
    UBYTE indx = 0;

    for(indx= 0; indx <MAX_NUM_OF_SORT_ORDERS; indx++)
    {
        if (sort_order == &(g_planner_plugin_master.planner_cont_sort_order[indx]))
        {
            status = true;
            break;
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "IsValidSortOrder",
                     "Return status = %u", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendDestroyObjectReq
 *  Description   : Sends a destroy object request to APP
 *
 *  Parameters    : [In] : program_id - program id of the event to be destroyed
 *                  [In] : req_handle - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 *
 *
 ******************************************************************************/
STATUS SendDestroyObjectReq(XPROGRAM_ID program_id, void *req_handle)
{
    UBYTE *desc = NULL;
    SYSTEM_STATUS status = NOT_OK;
    ULONG prv_data = (ULONG)req_handle;

    desc = UPNP_MGR_MemoryAllocate(DESTROY_OBJECT_DESC_SIZE);

    if (NULL != desc)
    {
        memset(desc, 0 ,DESTROY_OBJECT_DESC_SIZE);
        FormatDestroyObjectDesc(desc, program_id, prv_data);

        status = PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                  desc,
                                  DESTROY_OBJECT_DESC_SIZE);
        if (status != OK)
        {
            (void)UPNP_MGR_MemoryFree(desc);
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "SendDestroyObjectReq",
                         "UPNP_MGR_MemoryAllocate failed for bytes %u",DESTROY_OBJECT_DESC_SIZE ));
    }

#ifdef PLANNER_TEST_USED
    EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, PostDestroyActionReply, desc, DESTROY_OBJECT_DESC_SIZE);
#endif

    return status;
}

/*******************************************************************************
 *  Function Name : ConvertHexToAscii
 *  Description   : convert string of hex encoded characters to ACII values
 *
 *  Parameters    : [in] : key_byte - security password by which content is protected
 *                  [out]: ascii_value- ascii byte value
 *
 *  Changes       :
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
static STATUS ConvertHexToAscii(UBYTE key_byte, UBYTE *ascii_value)
{
    STATUS status = OK;
    UBYTE base = 16u; /* hex */
    UBYTE left_nibble = 0;
    UBYTE byte_value = 0;

    /* Hex to Decimal  */
    left_nibble = (key_byte >> SHIFT_4_BITS) * base; /* Left Nibble value */
    byte_value = left_nibble + (key_byte & 0x0F); /* Total Byte Value */

    /* Decimal to ASCII */
    if((byte_value == 0u) || ((byte_value >= 1u) && (byte_value <= 9u))) /* decimal digit */
    {
        /* seperated above condition to remove lint error */
        *ascii_value = byte_value + (UBYTE)'0';
    }
    else
    {
        status = NOT_OK;
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ConvertHexToAscii", "Invalid code"));
    }

    return (status);
}

/*******************************************************************************
 *  Function Name : FormatSecurityKey
 *  Description   : read the key and convert it to ascii bytes
 *
 *  Parameters    : [in] : security_key - security password by which content is protected
 *                  [in] : sk_length - key length
 *                  [out] : sec_key_buffer - security password by which content is protected
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/
static STATUS FormatSecurityKey(const char *security_key, ULONG sk_length, UBYTE *sec_key_buffer)
{
    STATUS status = OK;
    ULONG indx = 0u;

    for(indx = 0; indx < sk_length; indx++)
    {
        /* read each char and convert, then save value in to BYTE array */
         if(NOT_OK == ConvertHexToAscii((UBYTE)*security_key++, sec_key_buffer++))
         {
            status = NOT_OK;
            break;
         }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : Format_X_NDS_DestroyRequestDescriptor
 *  Description   : prepare the action request
 *
 *  Parameters    : [in] : desc, descriptor to be passed to engine
 *                  [in] : payload_size, total descriptor length
 *                  [In] : program_id - program id of the event to be destroyed
 *                  [in] : prv_data - private date will be passed back in the response
 *                  [in] : sec_key_buffer - security password by which content is protected
 *                  [in] : sk_length - key length
 *
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void Format_X_NDS_DestroyRequestDescriptor(UBYTE *desc,
                                                USHORT desc_len,
                                                ULONG program_id,
                                                void *prv_data,
                                                UBYTE *sec_key_buffer,
                                                ULONG sk_length)
{
    USHORT bytes_added = 0u;

    /* Action Id */
    AddShortToDescriptor(desc, CDS_ACTION_SK_DESTROY_CATALOG_OBJECT, &bytes_added);

    /* desc len */
    AddShortToDescriptor(desc, desc_len, &bytes_added);

    /* private data */
    AddLongToDescriptor(desc, (ULONG)prv_data, &bytes_added);

    /* prog id */
    AddLongToDescriptor(desc, program_id, &bytes_added);

    /* key length */
    AddLongToDescriptor(desc, sk_length, &bytes_added);

    /* security key */
    AddByteStreamToDescriptor(desc, sec_key_buffer, sk_length, &bytes_added);
}

/*******************************************************************************
 *
 *  Function Name : Format_X_NDS_SetFriendlyNameDescriptor
 *  Description   : prepare the action request
 *
 *  Parameters    : [in] : desc, descriptor to be passed to engine
 *                  [in] : desc_len, total descriptor length
 *                  [in] : friendly_name - friendly name
 *                  [in] : friendly_name_len - friendly name length
 *                  [in] : prv_data - private date will be passed back in the response
 *
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void Format_X_NDS_SetFriendlyNameDescriptor(UBYTE *desc,
                                                USHORT desc_len,
                                                UBYTE *friendly_name,
                                                USHORT friendly_name_len,
                                                void *prv_data)
{
    USHORT bytes_added = 0u;

    /* Action Id */
    AddShortToDescriptor(desc, CDS_ACTION_UPDATE_FRIENDLY_NAME, &bytes_added);

    /* desc len */
    AddShortToDescriptor(desc, desc_len, &bytes_added);

    /* private data */
    AddLongToDescriptor(desc, (ULONG)prv_data, &bytes_added);

    /* device value length */
    AddShortToDescriptor(desc, friendly_name_len, &bytes_added);

    /* device value */
    AddByteStreamToDescriptor(desc, friendly_name, friendly_name_len, &bytes_added);
}

/*******************************************************************************
 *
 *  Function Name : Format_X_NDS_SendSetPlaybackPinDescriptor
 *  Description   : prepare the action request
 *
 *  Parameters    : [in] : desc, descriptor to be passed to engine
 *                  [in] : desc_len, total descriptor length
 *                  [in] : playback_pin - playback pin
 *                  [in] : pin_length - playback pin length
 *                  [in] : prv_data - private date will be passed back in the response
 *
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void Format_X_NDS_SendSetPlaybackPinDescriptor(UBYTE *desc,
                                                USHORT desc_len,
                                                UBYTE *playback_pin,
                                                UBYTE pin_length,
                                                void *prv_data)
{
    USHORT bytes_added = 0u;

    /* Action Id */
    AddShortToDescriptor(desc, CDS_ACTION_SET_PLAYBACK_PIN, &bytes_added);

    /* desc len */
    AddShortToDescriptor(desc, desc_len, &bytes_added);

    /* private data */
    AddLongToDescriptor(desc, (ULONG)prv_data, &bytes_added);

    /* pin length */
    AddByteToDescriptor(desc, pin_length, &bytes_added);

    /* playback pin value */
    AddByteStreamToDescriptor(desc, playback_pin, pin_length, &bytes_added);
}

/*******************************************************************************
 *
 *  Function Name : X_NDS_SendDestroyObjectReq
 *  Description   : Sends a destroy object request to APP
 *
 *  Parameters    : [In] : program_id - program id of the event to be destroyed
 *                  [in] : security_key - security password by which content is protected
 *                  [in] : sk_length - key length
 *                  [In] : req_handle - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS X_NDS_SendDestroyObjectReq(XPROGRAM_ID program_id,
                                const char *security_key,
                                ULONG sk_length,
                                void *request_handle)
{
    STATUS status = NOT_OK;
    UBYTE *sec_key_buffer = NULL;
    UBYTE *desc = NULL;
    ULONG payload_size = (X_NDS_DESTROY_OBJECT_DESC_SIZE + sk_length);
    USHORT desc_len = (USHORT)(X_NDS_DESTROY_OBJECT_DATA_SIZE + sk_length); /* byte truncation happens here */

    /* allocate memory for the sk buffer */
    sec_key_buffer = UPNP_MGR_MemoryAllocate(sk_length);
    if(NULL != sec_key_buffer)
    {
        memset(sec_key_buffer, 0u, (size_t)sk_length);
        /* input key is in Hex encoded string, Read and convert key to decimal digits */
        if(OK == FormatSecurityKey(security_key, sk_length, sec_key_buffer))
        {

            /* allocate memory for the desc */
            desc = UPNP_MGR_MemoryAllocate(payload_size);

            if(NULL != desc)
            {
                /* Form the Delete Object descriptor */
                Format_X_NDS_DestroyRequestDescriptor(desc,
                                                    desc_len,
                                                    program_id,
                                                    request_handle,
                                                    sec_key_buffer,
                                                    sk_length);
                /* send the request to Engine */
                if(OK == PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                        desc,
                                        payload_size))
                {
                    /* successfully posted event to Engine */
                    status = OK;
                }
                else
                {
                    /* free descriptor memory */
                    (void)UPNP_MGR_MemoryFree(desc);
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                         "X_NDS_SendDestroyObjectReq",
                                         "UPNP_MGR_MemoryAllocate failed"));
            }
        }

        /* free the sk buffer allocated */
        (void)UPNP_MGR_MemoryFree(sec_key_buffer);
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendDestroyObjectReq",
                                 "UPNP_MGR_MemoryAllocate failed"));
    }

#ifdef PLANNER_TEST_USED
        EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, PostSKDestroyActionReply, desc, (X_NDS_DESTROY_OBJECT_DESC_SIZE + sk_length));
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : X_NDS_SendSetFriendlyNameDescriptor
 *  Description   : Sends Friendly name to APPEngine
 *
 *  Parameters    : [In] : friendly_name - friendly name
 *                  [In] : priv - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS X_NDS_SendSetFriendlyNameDescriptor(UBYTE *friendly_name, void *priv)
{
    STATUS status = NOT_OK;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    USHORT  desc_len = 0u;
    USHORT  friendly_name_len = 0u;
    ULONG   payload_size = 0u;
    UBYTE   *dvb_string = NULL;
    ULONG   dvb_string_length = 0;

    friendly_name_len = strnlen_s((const char *)friendly_name, MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);
    if (friendly_name_len == 0 || friendly_name_len > MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE)
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendSetDeviceInformationDescriptor",
                                 "invalid friendly name length"));
    }
    else
    {
        desc_len = (USHORT)(X_NDS_SET_DEVICE_INFORMATION_DATA_SIZE + friendly_name_len);
        payload_size = (X_NDS_SET_DEVICE_INFORMATION_DESC_SIZE + friendly_name_len);

        if ((OK == UMS_DM_Util_GetDvbStringFromUtf8String(friendly_name, friendly_name_len,
            &dvb_string, &dvb_string_length)) && (NULL != dvb_string))
        {
            /* Allocate memory for descriptor */
            desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(payload_size);
            if (NULL != desc.desc_buffer)
            {
                memset_s(desc.desc_buffer, payload_size, 0, payload_size);

                Format_X_NDS_SetFriendlyNameDescriptor(desc.desc_buffer,
                                                       desc_len,
                                                       dvb_string,
                                                       dvb_string_length,
                                                       priv);

                /* send the request to Engine */
                if(OK == PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                          desc.desc_buffer,
                                          payload_size))
                 {
                    /* successfully posted event to Engine */
                    status = OK;
                 }
                 else
                 {
                    /* free descriptor memory */
                    (void)UPNP_MGR_MemoryFree(desc.desc_buffer);
                 }

                (void)UPNP_MGR_MemoryFree(dvb_string);
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                     "X_NDS_SendSetDeviceInformationDescriptor",
                                     "UPNP_MGR_MemoryAllocate failed"));
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "X_NDS_SendSetDeviceInformationDescriptor",
                 "UMS_DM_Util_GetDvbStringFromUtf8String failed"));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : X_NDS_SendSetPlaybackPinDescriptor
 *  Description   : Sends Playback Pin to APPEngine
 *
 *  Parameters    : [In] : playback_pin - playback pin
 *                  [In] : priv - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS X_NDS_SendSetPlaybackPinDescriptor(UBYTE *playback_pin, void *priv)
{
    STATUS status = NOT_OK;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    USHORT desc_len = 0u;
    ULONG payload_size = 0u;

    if (playback_pin == NULL)
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendSetDeviceInformationDescriptor",
                                 "playback pin is null"));
    }
    else
    {
        payload_size = (X_NDS_SET_PLAYBACK_PIN_DESC_SIZE + MAX_PLAYBACK_PIN_LEN);
        desc_len = (USHORT)(X_NDS_SET_PLAYBACK_PIN_DATA_SIZE + MAX_PLAYBACK_PIN_LEN);
        /* Allocate memory for descriptor */
        desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(payload_size);
        if (NULL != desc.desc_buffer)
        {
            memset_s(desc.desc_buffer, payload_size, 0, payload_size);
            Format_X_NDS_SendSetPlaybackPinDescriptor(desc.desc_buffer,
                                                   desc_len,
                                                   playback_pin,
                                                   MAX_PLAYBACK_PIN_LEN,
                                                   priv);
            /* send the request to Engine */
            if(OK == PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                      desc.desc_buffer,
                                      payload_size))
             {
                  /* successfully posted event to Engine */
                status = OK;
             }
             else
             {
                /* free descriptor memory */
                (void)UPNP_MGR_MemoryFree(desc.desc_buffer);
             }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendSetDeviceInformationDescriptor",
                                 "UPNP_MGR_MemoryAllocate failed"));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Format_X_NDS_GetOfferDetailsDescriptor
 *  Description   : prepare the action request
 *
 *  Parameters    : [in] : desc, descriptor to be passed to engine
 *                  [in] : desc_len, total descriptor length
 *                  [in] : offer_id - offer id
 *                  [in] : offer_id_len - offer id length
 *                  [in] : content_identifier - content identifier
 *                  [in] : content_id_len - content identifier length
 *                  [in] : fecm_string - FECM string
 *                  [in] : fecm_length - FECM string length
 *                  [in] : request_handle - handle will be passed back in the response
 *
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void Format_X_NDS_GetOfferDetailsDescriptor(UBYTE *desc,
                                                   USHORT desc_len,
                                                   UBYTE *offer_id,
                                                   USHORT offer_id_len,
                                                   UBYTE *content_identifier,
                                                   USHORT content_id_len,
                                                   UBYTE *fecm_string,
                                                   ULONG fecm_length,
                                                   void *request_handle)
{
    USHORT bytes_added = 0u;

    /* Action Id */
    AddShortToDescriptor(desc, CDS_ACTION_GET_OFFER_DETAILS, &bytes_added);

    /* desc len */
    AddShortToDescriptor(desc, desc_len, &bytes_added);

    /* private data */
    AddLongToDescriptor(desc, (ULONG)request_handle, &bytes_added);

    /* offer id length */
    AddShortToDescriptor(desc, offer_id_len, &bytes_added);

    /* offer id */
    AddByteStreamToDescriptor(desc, offer_id, offer_id_len, &bytes_added);

    /* content identifier length */
    AddShortToDescriptor(desc, content_id_len, &bytes_added);

    /* content identifier */
    AddByteStreamToDescriptor(desc, content_identifier, content_id_len, &bytes_added);

    /* fecm length */
    AddShortToDescriptor(desc, fecm_length, &bytes_added);

    /* fecm */
    if (fecm_length > 0)
    {
        AddByteStreamToDescriptor(desc, fecm_string, fecm_length, &bytes_added);
    }
}

/*******************************************************************************
 *
 *  Function Name : Format_X_NDS_GetDeviceInformationDescriptor
 *  Description   : prepare the action request
 *
 *  Parameters    : [in] : desc, descriptor to be passed to engine
 *                  [in] : desc_len, total descriptor length
 *                  [in] : device_type - device type
 *                  [in] : device_type_len - device type length
 *                  [in] : request_handle - handle will be passed back in the response
 *
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void Format_X_NDS_GetDeviceInformationDescriptor(UBYTE *desc,
                                                        USHORT desc_len,
                                                        UBYTE *device_type,
                                                        USHORT device_type_len,
                                                        void *request_handle)
{
    USHORT bytes_added = 0u;

    /* Action Id */
    AddShortToDescriptor(desc, CDS_ACTION_GET_DEVICE_INFORMATION, &bytes_added);

    /* desc len */
    AddShortToDescriptor(desc, desc_len, &bytes_added);

    /* private data */
    AddLongToDescriptor(desc, (ULONG)request_handle, &bytes_added);

    /* device type length */
    AddShortToDescriptor(desc, device_type_len, &bytes_added);

    /* device type */
    AddByteStreamToDescriptor(desc, device_type, device_type_len, &bytes_added);

}

/*******************************************************************************
 *  Function Name : GetContentIdentifierFromProgCode
 *  Description   : Parses the content ID and content Instance ID as strings from PDL URI Schema
 *                  program code string and generate a single content identifier string using
 *                  content utility.
 *                  "cid://contentID~contentInstanceID"
 *  Parameters    : [in] pdl_dvb_uri_schema => DVB URI Schema string
 *                  [out] content_identifier => content identifier string
 *                  [in,out] content_identifier_length => content identifier string length
 *
 *  Changes       : None
 *  Returns       : OK on success
 *                  NOT_OK on failure to parse
 ******************************************************************************/
static STATUS GetContentIdentifierFromProgCode(const UBYTE *pdl_dvb_uri_schema,
                                               UBYTE *content_identifier,
                                               ULONG *content_identifier_length)
{
    STATUS status = NOT_OK;
    UBYTE *schema_buffer = NULL;
    UBYTE *ptr = NULL;
    CU_CONTENT_REFERENCE content_ref = {0};

    schema_buffer = UPNP_MGR_MemoryAllocate(*content_identifier_length);
    if (NULL != schema_buffer)
    {
        memcpy(schema_buffer,pdl_dvb_uri_schema,*content_identifier_length);

        ptr = (UBYTE *)strchr((const char *)&schema_buffer[SRS_PDL_URI_SCHEMA_PREFIX_LEN], '~');
        if (NULL != ptr)
        {
            *ptr = '\0';

            content_ref.content_id = (unsigned char *)&schema_buffer[SRS_PDL_URI_SCHEMA_PREFIX_LEN];
            content_ref.content_instance_id= (ptr + 1);
            content_ref.other_identifier = NULL;

            status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                            CU_CONTENT_TYPE_VOD,
                            &content_ref,
                            content_identifier,
                            *content_identifier_length);

            if (status == OK)
            {
                *content_identifier_length = strlen((const char *)content_identifier);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "GetContentIdentifierFromProgCode",
                                "content identifier: %s, content_identifier_length: %u", \
                                content_identifier,*content_identifier_length));
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                "GetContentIdentifierFromProgCode",
                                "Failed creation of content identifier: status: %u", \
                                status));
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                "GetContentIdentifierFromProgCode",
                                "Failed creation of content identifier: status %u", \
                                status));
        }
        UPNP_MGR_MemoryFree((void *)schema_buffer);
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                            "GetContentIdentifierFromProgCode",
                            "UPNP_MGR_MemoryAllocate failed"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : X_NDS_SendGetOfferDetails
 *  Description   : Sends Get Offer details to APPEngine
 *
 *  Parameters    : [In] : offer_id - offer id string
 *                  [In] : program_code - schedule program code string
 *                  [In] : fecm_string - FECM string
 *                  [In] : priv - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS X_NDS_SendGetOfferDetails(UBYTE *offer_id,
                                 UBYTE *program_code,
                                 UBYTE *fecm_string,
                                 void *request_handle)
{
    STATUS status = NOT_OK;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    ULONG payload_size = 0u;
    USHORT desc_len = 0u;
    USHORT offer_id_len = 0u;
    USHORT program_code_len = 0u;
    USHORT fecm_length = 0u;
    UBYTE *content_identifier = NULL;
    ULONG content_id_length= MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "X_NDS_SendGetOfferDetails",
                 "offer_id[%s] program_code[%s] fecm_string[%s]",
                 offer_id, program_code, fecm_string));

    offer_id_len = strnlen_s((const char *)offer_id, MAX_OFFER_ID_LEN);
    program_code_len = strnlen_s((const char *)program_code, MAX_PROGRAM_CODE_LEN);
    fecm_length = strnlen_s((const char *)fecm_string, MAX_FECM_STRING_LENGTH);
    if ((0u == offer_id_len) || (0u == program_code_len) || (0u == fecm_length))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "X_NDS_SendGetOfferDetails", "invalid length received, "
                 "offer_id_len[%d] program_code_len[%d] fecm_length[%d]",
                 offer_id_len, program_code_len, fecm_length));
    }
    else
    {
        payload_size = (X_NDS_GET_OFFER_DETAILS_DESC_SIZE + offer_id_len
                            + program_code_len + fecm_length);
        desc_len = (USHORT)(X_NDS_GET_OFFER_DETAILS_DATA_SIZE + offer_id_len
                            + program_code_len + fecm_length);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "X_NDS_SendGetOfferDetails",
                                 "payload_size[%d]", payload_size));

        /* Allocate memory for descriptor */
        desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(payload_size);
        if (NULL != desc.desc_buffer)
        {
            memset_s(desc.desc_buffer, payload_size, 0, payload_size);

            content_identifier = UPNP_MGR_MemoryAllocate(content_id_length);
            if (NULL != content_identifier)
            {
                memset(content_identifier,0,content_id_length);

                status = GetContentIdentifierFromProgCode(program_code,
                                content_identifier, &content_id_length);
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "X_NDS_SendGetOfferDetails",
                                 "GetContentIdentifierFromProgCode: status[%d] "
                                 "content_id_length[%d]", status, content_id_length));
                if (OK == status)
                {
                    Format_X_NDS_GetOfferDetailsDescriptor(desc.desc_buffer,
                                                           desc_len,
                                                           offer_id,
                                                           offer_id_len,
                                                           content_identifier,
                                                           content_id_length,
                                                           fecm_string,
                                                           fecm_length,
                                                           request_handle);
                }
                UPNP_MGR_MemoryFree((void *)content_identifier);

                /* send the request to Engine */
                if (OK == PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                          desc.desc_buffer,
                                          payload_size))
                {
                    /* successfully posted event to Engine */
                    status = OK;
                }
                else
                {
                    /* free descriptor memory */
                    (void)UPNP_MGR_MemoryFree(desc.desc_buffer);

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                     "X_NDS_SendGetOfferDetails",
                                     "EV_UMS_CDS_ACTION_REQUEST failed"));
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                     "X_NDS_SendGetOfferDetails",
                                     "UPNP_MGR_MemoryAllocate failed"));

                /* free descriptor memory */
                (void)UPNP_MGR_MemoryFree(desc.desc_buffer);
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendGetOfferDetails",
                                 "UPNP_MGR_MemoryAllocate failed"));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : X_NDS_SendGetDeviceInformation
 *  Description   : Sends Get Device Information to APPEngine
 *
 *  Parameters    : [In] : device_type - device type string
 *                  [In] : priv - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/

STATUS X_NDS_SendGetDeviceInformation(UBYTE *device_type, void *request_handle)
{
    STATUS status = NOT_OK;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    ULONG payload_size = 0u;
    USHORT desc_len = 0u;
    USHORT device_type_len = 0u;

    if (NULL == device_type)
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendGetDeviceInformation",
                                 "invalid input received"));
    }
    else
    {
        device_type_len = strnlen_s((const char *)device_type, MAX_UPNP_GET_DEVICE_INFORMATION_TYPE_SIZE);
        payload_size = (X_NDS_GET_DEVICE_INFO_DESC_SIZE + device_type_len);
        desc_len = (USHORT)(X_NDS_GET_DEVICE_INFO_DATA_SIZE + device_type_len);

        /* Allocate memory for descriptor */
        desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(payload_size);
        if (NULL != desc.desc_buffer)
        {
            memzero_s(desc.desc_buffer, payload_size);

            Format_X_NDS_GetDeviceInformationDescriptor(desc.desc_buffer,
                                                        desc_len,
                                                        device_type,
                                                        device_type_len,
                                                        request_handle);

            /* send the request to Engine */
            if (OK == PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                      desc.desc_buffer,
                                      payload_size))
            {
                /* successfully posted event to Engine */
                status = OK;
            }
            else
            {
                /* free descriptor memory */
                (void)UPNP_MGR_MemoryFree(desc.desc_buffer);
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendGetDeviceInformation",
                                 "UPNP_MGR_MemoryAllocate failed"));
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : X_NDS_SendUpdateObjectReqToApp
 *  Description   : Sends a update object request which is protected by a Secure
                    Key to APP
 *
 *  Parameters    : [In] : program_id - program id of the event to be destroyed
 *                  [In] : priv - priv data associated with the request
 *                  [in] : security_key - security password by which content is protected
 *                  [in] : sk_length - key length
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS X_NDS_SendUpdateObjectReqToApp(XPROGRAM_ID program_id,
                                            void *priv,
                                            const char *security_key,
                                            ULONG sec_key_len)
{
    STATUS status = NOT_OK;
    UBYTE *desc = NULL;
    ULONG desc_size = 0;
    USHORT desc_data_size = 0;
    USHORT bytes_added = 0;
    UBYTE prop_count = 0;
    ULONG priv_data = (ULONG)priv;
    UBYTE *sec_key_buffer = NULL;

    /* allocate memory for the sk buffer */
    sec_key_buffer = UPNP_MGR_MemoryAllocate(sec_key_len);
    if(NULL != sec_key_buffer)
    {
        /* descriptor size without Security key lentgh */
        desc_size+= (X_NDS_UPDATE_OBJECT_DESC_SIZE + sec_key_len);

        /* input key is in Hex encoded string, Read and convert key to decimal digits */
        if(OK == FormatSecurityKey(security_key, sec_key_len, sec_key_buffer))
        {
            /* only KEEP_STATUS property is supported under Secured UpdateObject now */
            status = GetUpdateObjDescProps(&prop_count, &desc_data_size);

            if (prop_count > 0)
            {
                /* Add property descriptor length */
                desc_size+= desc_data_size;

                /* Allocate memory for descriptor */
                desc = UPNP_MGR_MemoryAllocate(desc_size);

                if (NULL != desc)
                {
                    /* Action Id */
                    AddShortToDescriptor(desc, CDS_ACTION_SK_UPDATE_CATALOG_OBJECT, &bytes_added);

                    /* Descriptor Length */
                    AddShortToDescriptor(desc, (desc_size - X_NDS_ACTION_ID_AND_DESC_LEN_BYTES), &bytes_added);

                    /* Priv data */
                    AddLongToDescriptor(desc, priv_data, &bytes_added);

                    /* Program id  */
                    AddLongToDescriptor(desc, program_id, &bytes_added);

                    /* secure key length  */
                    AddLongToDescriptor(desc, sec_key_len, &bytes_added);

                    /* secure key butes */
                    AddByteStreamToDescriptor(desc, sec_key_buffer, sec_key_len, &bytes_added);

                    /* Property count */
                    AddByteToDescriptor(desc, prop_count, &bytes_added);

                    /* Add all the property descriptors */
                    AddPropetyToDesc(desc, bytes_added, prop_count);

                    status = PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                              desc,
                                              desc_size);
                    if (status != OK)
                    {
                        (void)UPNP_MGR_MemoryFree(desc);
                    }


#ifdef PLANNER_TEST_USED
                    status = EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, PostSKUpdateObjReply, desc, desc_size);
#endif
                }
            }
        }

        /* free the sk buffer allocated */
        (void)UPNP_MGR_MemoryFree(sec_key_buffer);
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                 "X_NDS_SendUpdateObjectReqToApp",
                                 "UPNP_MGR_MemoryAllocate failed"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendUpdateObjectReqToApp
 *  Description   : Sends a update object request to APP
 *
 *  Parameters    : [In] : program_id - program id of the event to be destroyed
 *                  [In] : priv - priv data associated with the request
 *
 *  Changes       :
 *  Returns       : OK - if successful
 *                  NOT_OK - On failure
 *
 *
 ******************************************************************************/
STATUS SendUpdateObjectReqToApp(XPROGRAM_ID program_id, void *priv)
{
    UBYTE *desc = NULL;
    ULONG desc_size = 0;
    USHORT desc_data_size = 0;
    USHORT bytes_added = 0;
    STATUS status = NOT_OK;
    UBYTE prop_count = 0;
    ULONG priv_data = (ULONG)priv;

    desc_size+= UPDATE_OBJECT_DESC_HEADER_SIZE;

    status = GetUpdateObjDescProps(&prop_count, &desc_data_size);

    if (prop_count > 0)
    {
        desc_size+= desc_data_size;

        desc = UPNP_MGR_MemoryAllocate(desc_size);

        if (NULL != desc)
        {
            /* CQ 1486286 */
            /* Action Id */
            AddShortToDescriptor(desc, CDS_ACTION_UPDATE_CATALOG_OBJECT, &bytes_added);

            /* CQ 1262685 */
            /* Descriptor Length */
            AddShortToDescriptor(desc, desc_size, &bytes_added);

            /* Priv data */
            AddLongToDescriptor(desc, priv_data, &bytes_added);

            /* Program id  */
            AddLongToDescriptor(desc, program_id, &bytes_added);

            /* Property count */
            AddByteToDescriptor(desc, prop_count, &bytes_added);

            /* Add all the property descriptors */
            AddPropetyToDesc(desc, bytes_added, prop_count);

            status = PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,
                                      desc,
                                      desc_size);
            if (status != OK)
            {
                (void)UPNP_MGR_MemoryFree(desc);
            }
        }
    }

#ifdef PLANNER_TEST_USED
    EXECCONTEXT_Request(UTIL_TASK, UTIL_EV_QUEUE, PostUpdateObjReply, desc, desc_size);
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateProgIdBasedSearchFilter
 *  Description   : Creates the search filter to search based on the program - Id
 *  Parameters    : In/Out : search_filter - Search filter to be formed
 *
 *                  In : prog_id - Program id
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS CreateProgIdBasedSearchFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter,
                                     ULONG prog_id)
{
    ULONG req_size;
    STATUS status = NOT_OK;

    search_filter->num_of_params = 1;

    req_size = sizeof(PCDB_PARAMETER_BAG_PARAMETER);

    search_filter->sch_param_bag = UPNP_MGR_MemoryAllocate(req_size);

    if (search_filter->sch_param_bag != NULL)
    {
        memset(search_filter->sch_param_bag, 0 ,
                           req_size);

        search_filter->sch_param_bag[0].type = PCDB_PARAM_TYPE_PROGRAM_ID;
        search_filter->sch_param_bag[0].mOperator =
                                PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
        search_filter->sch_param_bag[0].lOperator =
                                    PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
        search_filter->sch_param_bag[0].data.int_value = prog_id;

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultObjectFilter
 *  Description   : Creates the default search filter to filter all objects
 *  Parameters    : In/Out : search_filter - Search filter to be formed
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS CreateDefaultObjectFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter)
{
    STATUS status = NOT_OK;
    ULONG req_size;
    PCDB_SEARCH_PARAM p_searchParam;
    XSTATUS pcdb_status;
    UBYTE param_bag_index = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "CreateDefaultObjectFilter",
                       "Entered"));

    memset(&p_searchParam, 0 , sizeof(p_searchParam));

    if (search_filter != NULL)
    {
        search_filter->num_of_params = PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS;

        req_size = (PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS *
                                        sizeof(PCDB_PARAMETER_BAG_PARAMETER));

        search_filter->sch_param_bag = UPNP_MGR_MemoryAllocate(req_size);

        if (search_filter->sch_param_bag != NULL)
        {
            memset(search_filter->sch_param_bag, 0 ,
                               req_size);
            /* CQ1277031 */
            search_filter->sch_param_bag[param_bag_index].type = PCDB_PARAM_TYPE_PROGRAM_ID;
            search_filter->sch_param_bag[param_bag_index].mOperator =
                                    PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
            search_filter->sch_param_bag[param_bag_index].data.int_value = 0;

            search_filter->sch_param_bag[param_bag_index].lOperator =
                                    PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

            p_searchParam.num_of_params = PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS;
            p_searchParam.pParam_bag = search_filter->sch_param_bag;

            pcdb_status = PCDB_ValidateParam(&p_searchParam);

            if (pcdb_status == XSTATUS_OK)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "CreateDefaultObjectFilter",
                                   "Success"));

                status = OK;
            }
            else
            {
                UPNP_MGR_MemoryFree(search_filter->sch_param_bag);
                search_filter->sch_param_bag = NULL;
                search_filter->num_of_params = 0;

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "CreateDefaultObjectFilter",
                                   "PCDB_ValidateParam failed "));
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "CreateDefaultObjectFilter",
                               "UPNP_MGR_MemoryAllocate failed "));

                search_filter->sch_param_bag = NULL;
                search_filter->num_of_params = 0;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "CreateDefaultObjectFilter",
                    "Invalid Input passed "));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : IsPropertyUpdatable
 *  Description   : Checks whether a property is supported to be updated by UpdateObject action
 *                  or not
 *  Parameters    : prop_id - Global property index
 *
 *
 *
 *  Changes       : None
 *  Returns       : true - If updatable
 *                  false - If not updatable
 ******************************************************************************/
bool IsPropertyUpdatable(UMS_DM_PROPERTY_TABLE_INDEX prop_id)
{
    bool status = false;

    switch (prop_id)
    {
        case PROP_INDEX_LAST_PLAYBACK_POS:
        case PROP_INDEX_IS_PLAYING:
        case PROP_INDEX_TITLE:
        case PROP_INDEX_BOOKING_TYPE:
        case PROP_INDEX_BOOKING_KEEP:
        case PROP_INDEX_IS_VIEWED:      /* CQ 1486286 */
        case PROP_INDEX_IS_FULLY_VIEWED:
        case PROP_INDEX_SIGNUP_BOOKING_SAVE:
        case PROP_INDEX_REPORTED_VIEWED:
             status = true;
             break;
        default:
             break;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : AddPropertyToUpdateList
 *  Description   : Adds a property to the list of properties that has to be updated
 *  Parameters    : [In] prop_id - Global property index
 *                  [In] instance - property instance
 *                  [In] prop_value_str - new value of the property to be updated
 *
 *  Changes       : None
 *  Returns       : OK - If successfully added to the list
 *                  NOT_OK - On failure to add to the list
 ******************************************************************************/
STATUS AddPropertyToUpdateList(UMS_DM_PROPERTY_TABLE_INDEX prop_id,
                               uint32_t instance,
                               const UMS_String prop_value_str)
{
    STATUS status = NOT_OK;
    UBYTE indx = 0;
    UMS_DM_PLANNER_UPDATE_OBJECT_PROP *prop = NULL;
    ULONG size = 0;
    ULONG sz = 0;

    for (; indx < MAX_UPDATE_OBJECT_PROPS; indx++)
    {
        if (g_planner_plugin_master.update_obj_info.update_obj_props[indx].prop_id == PROP_INDEX_UNDEF)
        {
            prop = &g_planner_plugin_master.update_obj_info.update_obj_props[indx];
            /* CQ 1262685 : Strings in Desc will not have NULL char included */
            if(prop_id == PROP_INDEX_REPORTED_VIEWED)
            {
                if(OK == ParseHexString((UBYTE *)prop_value_str, &(prop->prop_val), &(sz)))
                {
                prop->prop_val_len = sz;
                    prop->prop_id = prop_id;
                    prop->instance = (uint8_t)instance;
                    status = OK;
                }
            }
            else
            {
                size = strlen((char *)prop_value_str);

                prop->prop_val = UPNP_MGR_MemoryAllocate(size);

                if (NULL != prop->prop_val)
                {
                    strcpy((char *)prop->prop_val, (char *)prop_value_str);
                    prop->prop_id = prop_id;
                    prop->prop_val_len = size;
                    prop->instance = (UBYTE)instance;
                    status = OK;
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL,
                                      INS_FILE_LINE,
                                      "AddPropertyToUpdateList",
                                      "UPNP_MGR_MemoryAllocate for size = %u ",
                                      size));
                }
            }
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ResetUpdateObjPropList
 *  Description   : Rests the contents in the list of update object properties
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
void ResetUpdateObjPropList(void)
{
    UBYTE indx = 0;
    UMS_DM_PLANNER_UPDATE_OBJECT_PROP *prop = NULL;

    for (; indx < MAX_UPDATE_OBJECT_PROPS; indx++)
    {
        if (g_planner_plugin_master.update_obj_info.update_obj_props[indx].prop_id != PROP_INDEX_UNDEF)
        {
            prop = &g_planner_plugin_master.update_obj_info.update_obj_props[indx];
            if (prop->prop_val != NULL)
            {
                (void)UPNP_MGR_MemoryFree(prop->prop_val);
            }
            prop->prop_id = PROP_INDEX_UNDEF;
        }
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : GetSortString
 *  Description   : Creates the sort string out of the title
 *                  which will be used as vx:X_canonicalName property
 *  Parameters    : In - p_title - Actual title
 *                  In - p_title_len - The length of the title
 *                  In/Out - sort_string- poiner to hold the sort string
 *                  In - length of the sort_string
 *
 *  Changes       : sort_string
 *  Returns       : None
 ******************************************************************************/
void GetSortString(UBYTE *p_title,
                   ULONG p_title_len,
                   UBYTE *sort_string,
                   ULONG sort_string_len)
{
    ULONG ii;
    ULONG sort_title_length = 0u;
    ULONG sort_string_start_char_offset = 0u;
    ULONG sort_string_stop_char_offset = p_title_len;
    UBYTE *orig_title_bytes = p_title;
    UBYTE *title_bytes = NULL;
    bool found_sort_string = false;
    bool emphasis_on_found = false;

    /* Make a note of where the sort start and end characters are and then
       strip them out from p_title */
    for (ii = 0u; ii < p_title_len; ii++)
    {
        if (SORT_STRING_START_CHAR == *orig_title_bytes)
        {
            emphasis_on_found = true;
            sort_string_start_char_offset = ii + 1;
            orig_title_bytes++;
        }
        else if (SORT_STRING_END_CHAR == *orig_title_bytes)
        {
            sort_string_stop_char_offset = ii - 1u;
            orig_title_bytes++;

            if (true == emphasis_on_found)
            {
                found_sort_string = true;
                break;
            }
        }
        else
        {
            /* Do nothing just iterate */
        }
    }

    if (true == found_sort_string)
    {
        /* Limit the length of the Sorting title */
        sort_title_length = sort_string_stop_char_offset - sort_string_start_char_offset;
        if (sort_title_length > (sort_string_len - 1u))
        {
            sort_title_length = sort_string_len - 1u;
        }

        /* point title_bytes at the sort sub string */
        title_bytes = &p_title[sort_string_start_char_offset];
        /* Assemble the case-insensitive sort title string, i.e. all upper case */
        for (ii = 0u; ii < sort_title_length; ii++)
        {
            *sort_string++ = (UBYTE)toupper((int)*title_bytes++);
        }
    }

    /* Terminate the sorting title string */
    *sort_string = (UBYTE)0;
}

/*******************************************************************************
 *
 *  Function Name : ConvertBytesToHexString
 *  Description   : This function converts a stream of bytes to a HEX string equivalent
 *  Parameters    : [IN]from_bytes - Pointer to the stream of bytes.
 *                  [IN]from_bytes_len - No of bytes to be converted .
 *                  [IN/OUT]to_bytes - Pointer to store the converted HEX string.
 *                  [IN]to_bytes_len - No. of bytes pointed by to_bytes
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
void ConvertBytesToHexString(UBYTE *from_bytes, ULONG from_bytes_len,
                             UBYTE *to_bytes, ULONG to_bytes_len)
{
    ULONG i, j = 0;
    ULONG max_write = 0;

    /* CQ 1296894 : Additional check to ensure there is enough space for encoding
       atleast one byte else no need to do anything */
    if (from_bytes_len > 0 && (to_bytes_len > 2))
    {
        memset(to_bytes, 0 , sizeof(to_bytes_len));

        max_write = to_bytes_len - 2;
        for(i = 0; ((i < from_bytes_len) && (j < max_write)); i++)
        {
            sprintf(((char *)&to_bytes[j]),"%02x", from_bytes[i]);
            j = j + 2;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetPCDBPropMaxSize
 *  Description   : Returns the max sizeof the PCDB property based on the prop type s
 *  Parameters    : [IN]pcdb_prop - PCDB property for which the max size has to be returned.
 *
 *
 *  Changes       : None
 *  Returns       : ULONG - max size of the property as defined by PCDB
 ******************************************************************************/
ULONG GetPCDBPropMaxSize(PCDB_PROP pcdb_prop)
{
    ULONG prop_size = 0;

    switch(pcdb_prop)
    {
        case E_PCDB_PROP_EPG_PRIVATE_DATA:
            prop_size = PCDB_EPG_PRIVATE_DATA_MAX_SIZE;
            break;

        case E_PCDB_PROP_PURCHASE_PACKET:
            prop_size = PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE;
            break;

        case E_PCDB_PROP_HEP_VIEWED_STATUS:
                prop_size = PCDB_MAX_HEP_VIEWED_STAT_LENGTH;
                break;

        default:
            break;
    }
    return prop_size;
}

/*******************************************************************************
 *
 *  Function Name : GetWritePropCb
 *  Description   : This function returns the Write_prop_cb to be registered with UMS
 *                  if the passed property is updatable
 *  Parameters    : global_table_index - Global property table index
 *  Changes       : None
 *  Returns       : UMS_CDS_WritePropVal - Write_prop_cb function pointer if property is writable
 *                  NULL - If property is not writable
 ******************************************************************************/
static UMS_CDS_WritePropVal GetWritePropCb(UMS_DM_PROPERTY_TABLE_INDEX global_table_index)
{
    UMS_CDS_WritePropVal write_cb = NULL;

    switch(global_table_index)
    {
        case PROP_INDEX_LAST_PLAYBACK_POS:
        case PROP_INDEX_IS_PLAYING:
        case PROP_INDEX_TITLE:
        case PROP_INDEX_BOOKING_TYPE:
        case PROP_INDEX_BOOKING_KEEP:
        case PROP_INDEX_IS_VIEWED:
        case PROP_INDEX_IS_FULLY_VIEWED:
        case PROP_INDEX_SIGNUP_BOOKING_SAVE:
        case PROP_INDEX_REPORTED_VIEWED:
             write_cb = UMS_DM_PLANNER_PLUGIN_WritePropVal;
             break;
        default:
             break;
    }

    return write_cb;
}

/*******************************************************************************
 *
 *  Function Name : IsPropertyRequired
 *  Description   : This function returns whether the passed property is a "REQUIRED" UPnP property or not
 *  Parameters    : global_table_index - Global property table index
 *  Changes       : None
 *  Returns       : true - If the property is "REQUIRED"
 *                  fals - If the property is not a "REQUIRED" property
 ******************************************************************************/
static bool IsPropertyRequired(UMS_DM_PROPERTY_TABLE_INDEX global_table_index)
{
    bool is_required = false;

    switch(global_table_index)
    {
        case PROP_INDEX_TITLE:
        case PROP_INDEX_CLASS:
        case PROP_INDEX_CHANNEL_ID_TYPE:
        case PROP_INDEX_PROGRAM_ID_TYPE:
        case PROP_INDEX_SERIES_ID_TYPE:
        case PROP_INDEX_RATING_TYPE:
        case PROP_INDEX_RES_PROTOCOL_INFO:
             is_required = true;
             break;
        default :
             break;
    }

    return is_required;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_GetPVRItemType
 *  Description   : fecthes pvr item type stored in plugin master structure
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : type of item
 ******************************************************************************/
uint32_t UMS_DM_PLANNER_GetPVRItemType(void)
{
    return (g_planner_plugin_master.cds_container.bound_item_type);
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_Initialise
 *  Description   : Initialises the Planner Plugin
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If initialisation was successful
 *                  NOT_OK - If failed to initialise
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_Initialise(void)
{
    STATUS  ret_status = NOT_OK;
    bool loop_control = false;

    do
    {
        /* UMS DM PVR Planner Plugin should be initialized only once */
        if (f_planner_plugin_initialised == true)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_Initialise",
                             "PVR Planner Container is already initialized"));
            ret_status = OK;
            break;
        }

        /* CQ 1482892 */
        ret_status = UMS_DM_Init_Handler(f_sub_modules,
                                          ARRAY_SIZE(f_sub_modules));

        if(ret_status != OK)
        {
            break;
        }

        /* Search response Semaphore initialization */
        if (g_planner_plugin_master.async_response == NULL)
        {
            g_planner_plugin_master.async_response = OSSemCreate(0);
        }

        if (g_planner_plugin_master.async_response == NULL)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_Initialise",
                              "Failed to create search resp Semaphore..."));
            ret_status = NOT_OK;
            break;
        }

        /* Update Object response Semaphore initialization */
        if (g_planner_plugin_master.update_obj_info.update_obj_sem == NULL)
        {
            g_planner_plugin_master.update_obj_info.update_obj_sem = OSSemCreate(0);
        }

        if (g_planner_plugin_master.update_obj_info.update_obj_sem == NULL)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_Initialise",
                              "Failed to create update obj resp Semaphore..."));
            ret_status = NOT_OK;
            break;
        }

        /* The mode change request might have reached before module completely initialized */
        if (UMS_PVR_MODE_LAST == GetPVRModeStatus())
        {
            SetPVRModeStatus(UMS_PVR_MODE_LIVE);
        }
        else
        {
            /* Update the current mode */
            ret_status = UMS_DM_PLANNER_PLUGIN_Update_PVR_Mode(GetPVRModeStatus());
        }
        f_planner_plugin_initialised = true;

    }while(loop_control);

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "UMS_DM_PLANNER_PLUGIN_Initialise",
                     "Returing from Initialization [ret status = %u]", ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_Term
 *  Description   : Terminates the Planner Plugin
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If Termination was successful
 *                  NOT_OK - If failed to terminate
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_Term(void)
{
    STATUS status = OK;
    UBYTE indx = 0;

    if(f_planner_plugin_initialised == true)
    {
        /* CQ 1482892 */
        status = UMS_DM_Term_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));

        /* Free the search session handles */
        for (indx = 0; indx < UMS_DM_PLANNER_PLUGIN_MAX_PCDB_SEARCH_SESSIONS; indx++)
        {
            FreeSearchSessionHandle(&g_planner_plugin_master.search[indx]);
        }

        /* Free the list handles */
        for (indx = 0; indx < MAX_NUM_OF_LIST_HANDLES; indx++)
        {
            FreeListHandle(&g_planner_plugin_master.planner_list_handles[indx]);
        }

        /* Free the object handles */
        for (indx = 0; indx < MAX_NUM_OF_OBJECT_HANDLES; indx++)
        {
            FreeObjectHandle(&g_planner_plugin_master.planner_cont_object_handle[indx]);
        }

        /* Free the sort orders */
        for (indx = 0; indx < MAX_NUM_OF_SORT_ORDERS; indx++)
        {
            FreeSortOrder(&g_planner_plugin_master.planner_cont_sort_order[indx]);
        }

        /* Free the search filters */
        for (indx = 0; indx < MAX_NUM_OF_SEARCH_FILTERS; indx++)
        {
            FreeSearchFilter(&g_planner_plugin_master.planner_cont_search_filter[indx]);
        }

        f_planner_plugin_initialised = false;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_RegisterContainer
 *  Description   : Registers the PVR container with UMS
 *  Parameters    : In/Out - pContainerID  - container id of the PVR container
 *
 *  Changes       : None
 *  Returns       : OK - If  successful
 *                  NOT_OK - If failed to register the container
 ******************************************************************************/
static STATUS UMS_DM_PLANNER_PLUGIN_Container_Init()
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_CDS_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_MASTER *plugin_master = &g_planner_plugin_master;

    do
    {
        /* CQ 1482892 */
        /* First register the container type for PVR container */
        sys_status = UMS_CDS_RegisterContainerType(&plugin_master->cont_cbs,
                             &(plugin_master->cds_container.container_type));

        if(sys_status != UMS_CDS_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_Container_Init",
                             "UMS_CDS_RegisterContainerType failed status = %u",
                             sys_status));
            break;
        }

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_Container_Init",
                          "PVR Container Type = %u",
                          plugin_master->cds_container.container_type));

        sys_status = UMS_CDS_RegisterItemType(
                         (UMS_String)UMS_DM_PLANNER_PLUGIN_CONTAINER_CDS_ID_PREFIX,
                         &plugin_master->item_cbs,
                         &plugin_master->cds_container.bound_item_type);

        if(sys_status != UMS_CDS_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_Container_Init",
                             "UMS_CDS_RegisterItemType failed status = %u",
                             sys_status));
            break;
        }

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_Container_Init",
                          "PVR Container Item Type = %u",
                          plugin_master->cds_container.bound_item_type));

        plugin_master->cds_container.priv = plugin_master;

        /* Register PVR Container with UMS */
        sys_status = UMS_CDS_RegisterContainer(&(plugin_master->cds_container),
                                               UMS_DM_PLANNER_PLUGIN_REQ_CONT_ID,
                                               &(plugin_master->pvr_container_id));

        if(sys_status != UMS_CDS_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_Container_Init",
                             "UMS_CDS_RegisterContainer failed status = %u",
                             sys_status));
            break;
        }

        /* Initialise the planner list handles */
        InitialiseSearchSessions(plugin_master->search);
        InitialiseSortOrder(plugin_master->planner_cont_sort_order);
        InitialiseSearchFilters(plugin_master->planner_cont_search_filter);
        InitialiseListHandles(plugin_master->planner_list_handles);
        InitialiseObjectHandles(plugin_master->planner_cont_object_handle);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_Container_Init",
                          "PVR Container ID = %u",
                          plugin_master->pvr_container_id));
        status  = OK;
    }while(0);

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UMS_DM_PLANNER_PLUGIN_Container_Init",
                      "[status:%d - UMS Status:%d]", status, sys_status));
    return status;
}

static void InitialiseListHandles(UMS_DM_PLANNER_LIST_HANDLE *list_handle)
{
    UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "InitialiseListHandles", "entry"));

    for(indx = 0;indx < MAX_NUM_OF_LIST_HANDLES;indx++)
    {
        list_handle[indx].PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitialiseListHandles", "exit"));
}

static void InitialiseObjectHandles(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle)
{
    UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "InitialiseObjectHandles", "entry"));

    for(indx = 0;indx < MAX_NUM_OF_OBJECT_HANDLES;indx++)
    {
        object_handle[indx].session_handle = PCDB_INVALID_SESSION_HANDLE;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitialiseObjectHandles", "exit"));
}

static void InitialiseSearchSessions(UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *search_sessions)
{
    UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "InitialiseSearchSessions", "entry"));

    for(indx = 0;indx < UMS_DM_PLANNER_PLUGIN_MAX_PCDB_SEARCH_SESSIONS;indx++)
    {
        search_sessions[indx].search_handle = PCDB_INVALID_SESSION_HANDLE;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitialiseSearchSessions", "exit"));
}

static void InitialiseSortOrder(UMS_DM_PLANNER_SORT_ORDER *sort_order)
{
    UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "InitialiseSortOrder", "entry"));

    for(indx = 0;indx < MAX_NUM_OF_SORT_ORDERS;indx++)
    {
        sort_order[indx].in_use= false;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitialiseSortOrder", "exit"));
}

static void InitialiseSearchFilters(UMS_DM_PLANNER_SEARCH_FILTER *search_filters)
{
     UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "InitialiseSearchFilters", "entry"));

    for(indx = 0;indx < MAX_NUM_OF_SEARCH_FILTERS;indx++)
    {
        search_filters[indx].sch_param_bag = NULL;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitialiseSearchFilters", "exit"));
}

static STATUS UMS_DM_PLANNER_PLUGIN_RegisterContainerProps()
{
    STATUS status = OK;
    const struct UMS_CDS_Container_Props *gp_table_instance = NULL;
    struct UMS_CDS_PropertyCbs prop_cbs = {UMS_DM_PLANNER_PLUGIN_ContGetNumInst,
                                           NULL,
                                           NULL,
                                           NULL};
    bool required_property = true;
    USHORT indx = 0;
    USHORT max_size = ARRAY_SIZE(f_pvr_cont_props);
    SYSTEM_STATUS sys_status;
    uint32_t cont_type = g_planner_plugin_master.cds_container.container_type;
    UMS_DM_PLANNER_PLUGIN_CONT_PROP *prop_table = f_pvr_cont_props;

    for (indx = 0; indx<max_size; prop_table++, indx++)
    {
        gp_table_instance = UMS_DM_GetGlobalPropertyInstance(prop_table->global_table_prop_id);
        prop_cbs.read_prop_cb = prop_table->read_prop_cb;

        if(gp_table_instance->enabled & UMS_DM_PVR_BMASK)
        {
            sys_status = UMS_CDS_RegisterContainerProp(cont_type,
                                                       gp_table_instance->ums_property_id,
                                                       required_property,
                                                       prop_table,
                                                       &prop_cbs);
            if(sys_status != UMS_CDS_STATUS_OK)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL,
                                 INS_FILE_LINE,
                                "UMS_DM_PLANNER_PLUGIN_RegisterContainerProps",
                                "Failed to register Container prop global_table_prop_id = %u status = %u",\
                                prop_table->global_table_prop_id, sys_status));

                status = NOT_OK;
                break;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_RegisterItemProperties
 *  Description   : Registers the PVR container item propeties with UMS
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If  successful
 *                  NOT_OK - If failed to register the item properties
 ******************************************************************************/
static STATUS UMS_DM_PLANNER_PLUGIN_RegisterItemProperties(void)
{
    int loop_index = 0;
    STATUS ret_status = OK;
    SYSTEM_STATUS sys_status;
    UMS_DM_PROPERTY_TABLE_INDEX global_table_index = PROP_INDEX_UNDEF;
    const struct UMS_CDS_Container_Props * gp_table_instance = NULL;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *table_entry = NULL;
    struct UMS_CDS_PropertyCbs prop_cbs = {UMS_DM_PLANNER_PLUGIN_GetNumInst,
                                           NULL,
                                           NULL,
                                           NULL};
    bool required_property = false;
    ULONG item_type = g_planner_plugin_master.cds_container.bound_item_type;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_RegisterItemProperties",
                      "Entered"));

    for (loop_index = 0; loop_index < UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY; loop_index++)
    {
        table_entry = &(g_planner_plugin_master.property[loop_index]);

        if (table_entry->global_table_prop_id != PROP_INDEX_UNDEF)
        {
            /* CQ 1270290  */
            global_table_index = table_entry->global_table_prop_id;
            gp_table_instance = UMS_DM_GetGlobalPropertyInstance(global_table_index);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_RegisterItemProperties",
                              "global_table_index = %u UMS prop id = %u Enabled = %u",
                              global_table_index, gp_table_instance->ums_property_id,
                              gp_table_instance->enabled));

            if (gp_table_instance != NULL)
            {
                if (gp_table_instance->enabled & UMS_DM_PVR_BMASK)
                {
                    /* CQ 1270290 */
                    prop_cbs.read_prop_cb = table_entry->read_prop_cb;
                    prop_cbs.write_prop_cb = GetWritePropCb(table_entry->global_table_prop_id);
                    required_property = IsPropertyRequired(table_entry->global_table_prop_id);

                    sys_status = UMS_CDS_RegisterItemProp(item_type,
                                                          gp_table_instance->ums_property_id,
                                                          required_property,
                                                          (void *)table_entry,
                                                           &prop_cbs);

                    if (sys_status != UMS_CDS_STATUS_OK)
                    {
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                          "UMS_DM_PLANNER_PLUGIN_RegisterItemProperties",
                                          "UMS_CDS_RegisterItemProp failed for prop indx = %u status = %u for property",
                                          global_table_index, sys_status));

                        ret_status = NOT_OK;
                        break;
                    }
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "UMS_DM_PLANNER_PLUGIN_RegisterItemProperties",
                                      "Property with global prop id %u is disabled",
                                      global_table_index));
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_RegisterItemProperties",
                                  "UMS_DM_GetGlobalPropertyInstance failed for ",
                                  global_table_index));
            }
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_RegisterItemProperties",
                      "Exit status = %u", ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_PCDB_Init
 *  Description   : Registers the PVR container as a client with PCDB and starts the Monitor session
 *                  If PCDB DB is ready else registers with XINIT for PVR ready notification
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If  successful
 *                  NOT_OK - If failed
 ******************************************************************************/

static STATUS UMS_DM_PLANNER_PLUGIN_PCDB_Init()
{
    XSTATUS xstatus= XSTATUS_ERROR;
    XBOOL pIs_db_ready;
    STATUS  ret_status = OK;

    do
    {
        /* Register with PCDB */
        xstatus = PCDB_RegisterClient( &(g_planner_plugin_master.pcdb_client.info),
                                       &(g_planner_plugin_master.pcdb_client.handle));
        if (XSTATUS_OK != xstatus)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_PLANNER_PLUGIN_PCDB_Init",
                              "PCDB_RegisterClient failed status = %u", xstatus));
            ret_status = NOT_OK;
            break;
        }

        /* CQ 1288593 :PCDB Init is seperated from Run so we don't have to
           check for DB Ready for registering client and creating a session.
           But For monitor session we need to do a search for which DB should be ready
           so the below check */
        if ((PCDB_IsDBReady(&pIs_db_ready) == XSTATUS_OK) &&
            (pIs_db_ready == XTRUE))
        {
            if (StartPCDBMonitorSession() != OK)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_PCDB_Init",
                                  "StartPCDBMonitirSession failed "));
                ret_status = NOT_OK;
                break;
            }
        }

    }while(0);

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_PCDB_Term
 *  Description   : UnRegisters the PVR container as a client with PCDB
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If  successful
 *                  NOT_OK - If failed
 ******************************************************************************/

static STATUS UMS_DM_PLANNER_PLUGIN_PCDB_Term()
{
    XSTATUS pcdb_stat;
    STATUS status = OK;

    StopPCDBMonitorSession();

    if (g_planner_plugin_master.pcdb_client.handle != PCDB_INVALID_CLIENT_HANDLE)
    {
        pcdb_stat = PCDB_UnRegisterClient(g_planner_plugin_master.pcdb_client.handle);

        if (pcdb_stat != XSTATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_Term",
                              "PCDB_UnRegisterClient failed pcdb_stat = %u", pcdb_stat));
            status = NOT_OK;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_Err_Text_Init
 *  Description   : Registers the UPNP error text used by PVR plugin with UMS
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If  successful
 *                  NOT_OK - If failed
 ******************************************************************************/

static STATUS UMS_DM_PLANNER_PLUGIN_Err_Text_Init()
{
    UBYTE indx = 0;

    /* register the error code and text used by PVR plugin with UMS */
    for(indx = 0; indx < ARRAY_SIZE(f_cds_error_list); indx++)
    {
        /* Ignore the status here because UMS might already have the same
           standard error code in its list */
        (void)UMS_CDS_SetUpnpErrorText(f_cds_error_list[indx].error_code,
                                       (const UMS_String)f_cds_error_list[indx].upnp_error_text);
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_RegisterFeature
 *  Description   : Registers the PVR feature with UMS
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK - If  successful
 *                  NOT_OK - If failed to register the feature
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_RegisterFeature(void)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status = UMS_CDS_STATUS_FAILED;
    uint8_t container_str[STR_FORMATTED_UINT_STORAGE] = {0};

    /* Convert Container ID format representation to String */
    sprintf((char *)container_str, "%u",
            g_planner_plugin_master.pvr_container_id);

    /* Register Container supported features with UMS */
    sys_status = UMS_CDS_RegisterFeature((UMS_String)UMS_DM_PLANNER_PLUGIN_FEATURE_NAME,
                                         container_str,
                                         UMS_DM_PLANNER_PLUGIN_FEATURE_VERSION);

    if(UMS_CDS_STATUS_OK != sys_status)
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_RegisterFeature",
                    "UMS_CDS_RegisterFeature Failed UMS CDS status:%u",
                    sys_status));
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_GetContainerIndexList
 *  Description   : Returns the pointer to the property table having the
 *                  index of properties supported by PVR plugin
 *  Parameters    : In/Out - prop_count  - Size of the list returned
 *
 *  Changes       : None
 *  Returns       : Pointer to UMS_DM_PROPERTY_TABLE_INDEX if successful
 *                  NULL on failure
 ******************************************************************************/
UMS_DM_PROPERTY_TABLE_INDEX * UMS_DM_PLANNER_PLUGIN_GetContainerIndexList(uint32_t * prop_count)
{
    UMS_DM_PROPERTY_TABLE_INDEX * prop_list = NULL;

    if(NULL != prop_count)
    {
        *prop_count = ARRAY_SIZE(g_property_index_list);
         prop_list = g_property_index_list;
    }

    return prop_list;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_GetContainerID
 *  Description   : Returns the container id of the PVR container
 *  Parameters    : In/Out - pvr_container_id
 *
 *  Changes       : None
 *  Returns       : OK if successful
 *                  NOT_OK on failure
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_GetContainerID(uint32_t *pvr_container_id)
{
    STATUS   ret_status = NOT_OK;

    if ((NULL != pvr_container_id) &&
        (f_planner_plugin_initialised == true))
    {
        *pvr_container_id = g_planner_plugin_master.pvr_container_id;
        ret_status = OK;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "UMS_DM_PLANNER_PLUGIN_GetContainerID",
             "Exit ret status = %u", ret_status));

    return ret_status;
}

/* PCDB callbacks */
/*******************************************************************************
 *  PCDB Callback registered for for receiving the update notification
 *
 *  param[in] session_handle - PCDB search session handle
 *  param[in] event - event defining the type of update
 *  param[in] user_data - user data that was passed while creating a session
 *
 *  Returns #XSTATUS_OK - If successful
 *  Returns #X_ERROR - If failed
 *
 ******************************************************************************/
XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBNotifyUpdateCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_NOTIFY_EVENT event,
                                        PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS pcdbStat = XSTATUS_OK;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_PCDBNotifyUpdateCB",
                      "session_handle = %u , event_type = %u , user_data = 0X%x",
                       session_handle, event.event_type, user_data));

    /* The callback registered will be same for normal search session as well as
       one used for monitoring updates so notify UMS only if it is for monitor session */
    if (session_handle == g_planner_plugin_master.update_session_info.update_session_handle)
    {
        if (!SYSTEM_STATUS_IS_OK(UMS_CDS_ContainerUpdate(g_planner_plugin_master.pvr_container_id)))
        {
            pcdbStat = X_ERROR;
        }
    }

    return pcdbStat;
}

/*******************************************************************************
 *  PCDB Callback registered for for search status notification
 *
 *  param[in] session_handle - PCDB search session handle
 *  param[in] search_status - current search status
 *  param[in] num_results - num of results returned in the result
 *  param[in] user_data - user data passed in PCDB_StartSearch
 *  Returns #XSTATUS_OK - If successful
 *  Returns #X_ERROR - If failed
 *
 ******************************************************************************/
XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBSearchStatusCB (
                                            PCDB_SESSION_HANDLE session_handle,
                                            PCDB_SEARCH_STATUS search_status,
                                            XULONG num_results,
                                            PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS pcdbStat = XSTATUS_OK;
    UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *handle =
                        (UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *)user_data;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_PCDBSearchStatusCB",
                      "session_handle = %u , search_status = %u num_results = %u",
                       session_handle, search_status, num_results));

    /* Now update session is created seperately, so condition check to differentiate
     * between search session and update session is not required
     */

        if (handle->search_handle == session_handle)
        {
            switch(search_status)
            {
                case PCDB_SEARCH_STATUS_INITIATED:
                {
                    handle->actual_num_results = 0;   /* initialized */
                }
                break;
                case PCDB_SEARCH_STATUS_COMPLETED:
                case PCDB_SEARCH_STATUS_PARTIAL:
                {
                    handle->search_status = search_status;
                    handle->actual_num_results = num_results;
                    OSSemPost(g_planner_plugin_master.async_response);
                }
                break;
                case PCDB_SEARCH_STATUS_INTERRUPTED:
                case PCDB_SEARCH_STATUS_FAILED:
                {
                    handle->search_status = search_status;
                    OSSemPost(g_planner_plugin_master.async_response);
                }
                break;
                case PCDB_SEARCH_STATUS_CLOSED:
                {
                    /* This status is posted only once call PCDB_CloseSearch which
                       will happen after the semaphore is posted on one of the
                       above cases . Hence no sempost is necessary here.
                       So Just Release the search handle if the search closed */
                    FreeSearchSessionHandle(handle);
                }
                break;
                default:
                break;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBSearchStatusCB",
                              "Invalid session "));
        }
    return pcdbStat;
}


XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBStopSearchCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_SEARCH_STATUS search_status,
                                        PCDB_CLIENT_USER_DATA user_data)
{
    UNUSED_PARAMETER(session_handle);
    UNUSED_PARAMETER(search_status);
    UNUSED_PARAMETER(user_data);

    /* Currently UMS does not provide interface to stop/cancel an ongoing session , so no callbacks from PCDB*/
    return XSTATUS_OK;
}

/*******************************************************************************
 *  PCDB Callback registered for for DB status notification
 *
 *  param[in] db_status - Status of the DB maintained by PCDB
 *  Returns #XSTATUS_OK - If successful
 *  Returns #XSTATUS_ERROR - If failed
 *
 ******************************************************************************/
XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBDbStatus(PCDB_DB_STATUS db_status)
{
    XSTATUS status = XSTATUS_OK;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_PCDBDbStatus",
                      "entry db_status = 0x%x", db_status));

    switch(db_status)
    {
        case PCDB_DB_STATUS_REBUILDING_DB:
            StopPCDBMonitorSession();
            break;
        case PCDB_DB_STATUS_POPULATED_LIVE_DB:
        case PCDB_DB_STATUS_POPULATED_PVR_DB:
            StartPCDBMonitorSession();
            break;
        case PCDB_DB_STATUS_POPULATING_LIVE_DB:
        case PCDB_DB_STATUS_POPULATING_PVR_DB:
            status = XSTATUS_OK;
            break;
        case PCDB_DB_STATUS_UNDEF:
        case PCDB_DB_STATUS_LAST_VALUE:
        default:
            status = XSTATUS_ERROR;
            break;
    }
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_PCDBDbStatus",
                      "exit status = 0x%x", status));
    return status;
}

/*******************************************************************************
 *  PCDB Callback registered for for update status notification
 *
 *  param[in] session_handle - PCDB update session handle
 *  param[in] update_seq_no  - sequence number of the updates
 *  Returns #XSTATUS_OK      - If successful
 *
 ******************************************************************************/
XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB (
                                         PCDB_SESSION_HANDLE session_handle,
                                         PCDB_UPDATE_SEQ_NO update_seq_no)
{
    XSTATUS pcdbStat   = XSTATUS_OK;
    STATUS  status     = NOT_OK;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                      "session_handle = 0x%x , update_seq_no = 0x%x",
                       session_handle, update_seq_no));

    /* validate the session handle */
    if(session_handle == g_planner_plugin_master.update_session_info.update_session_handle)
    {
        /* populate the batch update list for PCDB_EVENT_TYPE_DELETED event type */
        status = GetUpdatedList(session_handle, PCDB_EVENT_TYPE_DELETED, update_seq_no);

        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                              "GetUpdatedList status = 0x%x", status));
        }

        /* populate the batch update list for PCDB_EVENT_TYPE_ADDED event type */
        status = GetUpdatedList(session_handle, PCDB_EVENT_TYPE_ADDED, update_seq_no);

        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                              "GetUpdatedList status = 0x%x", status));
        }

        /* populate the batch update list for PCDB_EVENT_TYPE_UPDATED event type */
        status = GetUpdatedList(session_handle, PCDB_EVENT_TYPE_UPDATED, update_seq_no);
        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                              "GetUpdatedList status = 0x%x", status));
        }
#if ENABLE_SYNC_AND_GO
        /* populate the batch update list for PCDB_EVENT_TYPE_TRANSCODE_DELETED event type */
        status = GetUpdatedList(session_handle, PCDB_EVENT_TYPE_TRANSCODE_DELETED, update_seq_no);

        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                              "GetUpdatedList status = 0x%x", status));
        }

        /* populate the batch update list for PCDB_EVENT_TYPE_TRANSCODE_ADDED event type */
        status = GetUpdatedList(session_handle, PCDB_EVENT_TYPE_TRANSCODE_ADDED, update_seq_no);

        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                              "GetUpdatedList status = 0x%x", status));
        }

        /* populate the batch update list for PCDB_EVENT_TYPE_TRANSCODE_UPDATED event type */
        status = GetUpdatedList(session_handle, PCDB_EVENT_TYPE_TRANSCODE_UPDATED, update_seq_no);
        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB",
                              "GetUpdatedList status = 0x%x", status));
        }
#endif
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB", "session_handle is invalid"));
    }

    return (pcdbStat);
}

/*******************************************************************************
 *  This will populate the updated ums property list for add/del event type
 *
 *  param[in]  pcdb_d_list    - d_list of program id
 *  param[in]  count          - total number of program ids
 *  param[out] update_list    - ums property list
 *  Returns #XSTATUS_OK       - If successful
 *  Returns #X_ERROR          - If failed
 *
 ******************************************************************************/
static void PopulateBatchUpdateProgList(PCDB_RESULT_SYSTEM_DLIST pcdb_d_list,
                    XUSHORT prog_count, UMS_DM_BATCH_UPDATE_LIST *update_list)
{
    PCDB_RESULT_LIST_DATA    *resultListData = NULL;
    XUSHORT                  indx_i          = 0;
    SYSTEMUTIL_DLIST_ListNode_t node         = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"PopulateBatchUpdateProgList",
                      "entry prog_count : %d\n", prog_count));

    /* Fectch the first node of pcdb program d list */
    node = SYSTEMUTIL_DLIST_First(pcdb_d_list);

    /* Fetch all nodes information one by one till end of d_list*/
    for(indx_i = 0;(indx_i < prog_count && node != NULL);indx_i ++)
    {
        resultListData = (PCDB_RESULT_LIST_DATA *)SYSTEMUTIL_DLIST_NodeGet(node);
        /* Number of properties is 0 for added and deleted types */
        update_list[indx_i].object_data_list.num_of_prop = 0;
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PopulateBatchUpdateProgList",
                          "Prog Id[%d]: %u", indx_i, resultListData->list_data.prog_id));

        update_list[indx_i].prog_id = resultListData->list_data.prog_id;
        /* properties is NULL for added and deleted types */
        update_list[indx_i].object_data_list.pcdb_props   = NULL;
        update_list[indx_i].object_data_list.ums_dm_props = NULL;

        node = SYSTEMUTIL_DLIST_Next(pcdb_d_list, node);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PopulateBatchUpdateProgList", "exit"));

    return;
}

/*******************************************************************************
 *  This will populate the updated ums property list for update event type
 *
 *  param[in]  session_handle - PCDB update session handle
 *  param[in]  pcdb_d_list    - d_list of program id
 *  param[in]  count          - total number of program ids
 *  param[in]  update_seq_no  - sequence number of the updates
 *  param[out] *update_list    - ums property list
 *  Returns #XSTATUS_OK       - If successful
 *  Returns #X_ERROR          - If failed
 *
 ******************************************************************************/
static STATUS PopulateBatchUpdateListWithProgNPropIds(
                            PCDB_SESSION_HANDLE         session_handle,
                            PCDB_RESULT_SYSTEM_DLIST    pcdb_d_list,
                            XUSHORT                     prog_count,
                            PCDB_UPDATE_SEQ_NO          update_seq_no,
                            UMS_DM_BATCH_UPDATE_LIST    *update_list)
{
    STATUS                   ret_status       = OK;
    PCDB_RESULT_LIST_DATA    *resultListData  = NULL;
    XUSHORT                  prop_indx        = 0;
    XUSHORT                  prog_indx        = 0;
    XUSHORT                  prop_count       = 0;
    PCDB_RESULT_SYSTEM_DLIST prop_update_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node          = NULL;
    SYSTEMUTIL_DLIST_ListNode_t propListNode  = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "PopulateBatchUpdateListWithProgNPropIds", "entry"));

    /* Fetch first node of the pcdb_d_list of prog_id for update event */
    node = SYSTEMUTIL_DLIST_First(pcdb_d_list);

    /* In case of PCDB_EVENT_TYPE_UPDATED for each prog id need to fetch
     * the updated property list. After fetching the pcdb d list for updated event
     * need to populate the ums list
     */
    for(prog_indx = 0;((prog_indx < prog_count) && (OK == ret_status) && (NULL != node));prog_indx ++)
    {
        /* typecast the node to PCDB_RESULT_LIST_DATA */
        resultListData  =  (PCDB_RESULT_LIST_DATA *)SYSTEMUTIL_DLIST_NodeGet(node);

        update_list[prog_indx].prog_id = resultListData->list_data.prog_id;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "PopulateBatchUpdateListWithProgNPropIds",
                      "prog_id [%d] = %u", prog_indx, resultListData->list_data.prog_id));

        /* fetch the property list */
        ret_status = GetUpdateListOfPropIds(session_handle, PCDB_EVENT_TYPE_UPDATED,
                               update_seq_no, resultListData->list_data.prog_id,
                               &prop_update_list, &prop_count);
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "PopulateBatchUpdateListWithProgNPropIds",
                      "GetUpdateListOfPropIds prop_count : %d, ret_status : 0x%x",
                      prop_count, ret_status));

        if((OK == ret_status) && (0 < prop_count) && (NULL != prop_update_list))
        {
            /* Allocate the memory for property list
             * number of nodes equal to number of properties
             */
            update_list[prog_indx].object_data_list.pcdb_props =
                            (PCDB_PROP *)UPNP_MGR_MemoryAllocate(sizeof(PCDB_PROP) * prop_count);

            if(NULL != update_list[prog_indx].object_data_list.pcdb_props)
            {
                update_list[prog_indx].object_data_list.num_of_prop = prop_count;

                /* Fetch the first node of pcdb property d list */
                propListNode = SYSTEMUTIL_DLIST_First(prop_update_list);

                for(prop_indx = 0;((prop_indx < prop_count) && (propListNode != NULL));prop_indx++)
                {
                    resultListData  = (PCDB_RESULT_LIST_DATA *)SYSTEMUTIL_DLIST_NodeGet(propListNode);
                    update_list[prog_indx].object_data_list.pcdb_props[prop_indx] =
                                                resultListData->list_data.prop_id;
                    /* Fetch the next node of the pcdb property d list */
                    propListNode = SYSTEMUTIL_DLIST_Next(prop_update_list, propListNode);
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "PopulateBatchUpdateListWithProgNPropIds",
                                  "UPNP_MGR_MemoryAllocate failed"));
                ret_status = NOT_OK;
            }
            PCDB_ResultList_Free(prop_update_list);
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "PopulateBatchUpdateListWithProgNPropIds",
                              "ret_status : 0x%x prop_count = 0x%x pcdb_prop_d_list : 0x%x",
                              ret_status, prop_count, prop_update_list));
        }
        /* Fetch the next node of the pcdb program d list */
        node = SYSTEMUTIL_DLIST_Next(pcdb_d_list, node);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "PopulateBatchUpdateListWithProgNPropIds",
                      "exit ret_status : 0x%x", ret_status));
    return ret_status;
}

/*******************************************************************************
 *  This will populate the updated ums property list for update event type
 *
 *  param[in]  session_handle - PCDB update session handle
 *  param[in]  pcdb_d_list    - d_list of program id
 *  param[in]  count          - total number of program ids
 *  param[in]  update_seq_no  - sequence number of the updates
 *  param[out] *update_list    - ums property list
 *  Returns #XSTATUS_OK       - If successful
 *  Returns #X_ERROR          - If failed
 *
 ******************************************************************************/
 #ifdef ENABLE_SYNC_AND_GO
static STATUS PopulateBatchUpdateTransListWithProgNPropIds(
                            PCDB_SESSION_HANDLE         session_handle,
                            PCDB_RESULT_SYSTEM_DLIST    pcdb_d_list,
                            XUSHORT                     prog_count,
                            PCDB_UPDATE_SEQ_NO          update_seq_no,
                            UMS_DM_BATCH_UPDATE_LIST    *update_list)
{
    STATUS                   ret_status       = OK;
    PCDB_RESULT_LIST_DATA    *resultListData  = NULL;
    XUSHORT                  prog_indx        = 0;
    SYSTEMUTIL_DLIST_ListNode_t node          = NULL;
    ULONG transInfoPropLen = ARRAY_SIZE(f_transform_info_props);
    ULONG buff_size = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "PopulateBatchUpdateListWithProgNPropIds", "entry"));

    /* In case of PCDB_EVENT_TYPE_UPDATED for each prog id need to fetch
     * the updated property list. After fetching the pcdb d list for updated event
     * need to populate the ums list
     */
    /* Fetch first node of the pcdb_d_list of prog_id for update event */
    node = SYSTEMUTIL_DLIST_First(pcdb_d_list);

    for(prog_indx = 0;((prog_indx < prog_count) && (OK == ret_status) && (NULL != node));prog_indx ++)
    {
        /* typecast the node to PCDB_RESULT_LIST_DATA */
        resultListData  =  (PCDB_RESULT_LIST_DATA *)SYSTEMUTIL_DLIST_NodeGet(node);

        update_list[prog_indx].prog_id = resultListData->list_data.prog_id;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "PopulateBatchUpdateTransListWithProgNPropIds",
                  "prog_id [%d] = %u", prog_indx, resultListData->list_data.prog_id));

        buff_size = (sizeof(PCDB_PROP) * transInfoPropLen);

        update_list[prog_indx].object_data_list.pcdb_props =
                        (PCDB_PROP *)UPNP_MGR_MemoryAllocate(buff_size);

        if(NULL != update_list[prog_indx].object_data_list.pcdb_props)
        {
            update_list[prog_indx].object_data_list.num_of_prop = transInfoPropLen;
            memcpy(update_list[prog_indx].object_data_list.pcdb_props,
                   &f_transform_info_props, buff_size);
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "PopulateBatchUpdateTransListWithProgNPropIds",
                              "UPNP_MGR_MemoryAllocate failed"));
            ret_status = NOT_OK;
        }

        /* Fetch the next node of the pcdb program d list */
        node = SYSTEMUTIL_DLIST_Next(pcdb_d_list, node);
    }
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "PopulateBatchUpdateTransListWithProgNPropIds",
                      "exit ret_status : 0x%x", ret_status));
    return ret_status;
}
#endif
/*******************************************************************************
 *  This will get the batch update list
 *
 *  param[in]  session_handle - PCDB update session handle
 *  param[in]  event_type     - type of the event [add/update/del]
 *  param[in]  update_seq_no  - sequence number of the updates
 *  Returns    OK             - If successful
 *  Returns    NOT_OK         - If failed
 *
 ******************************************************************************/
static STATUS GetUpdatedList(PCDB_SESSION_HANDLE  session_handle,
                     PCDB_EVENT_TYPE event_type, PCDB_UPDATE_SEQ_NO update_seq_no)
{
    STATUS                   ret_status      = NOT_OK;
    XUSHORT                  prog_count      = 0;
    PCDB_RESULT_SYSTEM_DLIST pcdb_list       = NULL;
    UMS_DM_PLANNER_LIST_HANDLE  *update_list = NULL;
    SYSTEM_STATUS            sys_status      = NOT_OK;
    struct UMS_CDS_Update    container_upd;
    ULONG size = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetUpdatedList",
                      "entry event_type : %d", event_type));

    /* get a free list handle */
    ret_status = GetFreeListHandle(&update_list);

    if(OK == ret_status)
    {
        container_upd.is_reg_container   = TRUE;
        container_upd.u.reg_container_id = g_planner_plugin_master.pvr_container_id;

        /* fetch pcdb list of batch update */
        ret_status = RetrieveUpdatedProgramIds(session_handle, event_type, update_seq_no,
                                            &pcdb_list, &prog_count);
        if((OK == ret_status) && (0 < prog_count) && (NULL != pcdb_list))
        {
            size = (sizeof(UMS_DM_BATCH_UPDATE_LIST) * prog_count);
            /* Allocate the memory */
            update_list->list.batch_update_list =\
                        (UMS_DM_BATCH_UPDATE_LIST *)UPNP_MGR_MemoryAllocate(size);

            if(NULL != update_list->list.batch_update_list)
            {
                memset(update_list->list.batch_update_list , 0, size);

                update_list->PcdbSessionHandle = session_handle;
                update_list->start_index       = 0;
                update_list->total_num_items   = prog_count;

                if(PCDB_EVENT_TYPE_UPDATED == event_type)
                {
                    ret_status = PopulateBatchUpdateListWithProgNPropIds(
                                        session_handle, pcdb_list, prog_count,
                                        update_seq_no, update_list->list.batch_update_list);

                    if(OK == ret_status)
                    {
                        update_list->list_type = UMS_DM_LIST_TYPE_UPDATED;
                        /* Notify the batch updated event to UMS */
                        sys_status = UMS_CDS_UpdateObjNotify(&container_upd,
                                                             (UMS_CDS_LIST_HANDLE)update_list);
                        if(UMS_CDS_STATUS_OK != sys_status)
                        {
                            ret_status = NOT_OK;
                            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "GetUpdatedList",
                                  "UMS_CDS_UpdateObjNotify sys_status : 0x%x", sys_status));
                        }
                    }
                }
                else if(PCDB_EVENT_TYPE_DELETED == event_type)
                {
                    PopulateBatchUpdateProgList(pcdb_list, prog_count,
                                update_list->list.batch_update_list);
                    update_list->list_type = UMS_DM_LIST_TYPE_DELETED;

                    /* Notify the batch delete event to UMS */

                    sys_status = UMS_CDS_DeleteObjNotify(&container_upd,
                                                         (UMS_CDS_LIST_HANDLE)update_list);
                    if(UMS_CDS_STATUS_OK != sys_status)
                    {
                        ret_status = NOT_OK;
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "GetUpdatedList",
                              "UMS_CDS_DeleteObjNotify sys_status : 0x%x", sys_status));
                    }
                }
                else if(PCDB_EVENT_TYPE_ADDED == event_type)
                {
                    PopulateBatchUpdateProgList(pcdb_list, prog_count,
                                update_list->list.batch_update_list);
                    update_list->list_type = UMS_DM_LIST_TYPE_ADDED;

                    /* Notify the batch added event to UMS */

                    sys_status = UMS_CDS_InsertObjNotify(
                                            &container_upd,
                                            (UMS_CDS_LIST_HANDLE)update_list);
                    if(UMS_CDS_STATUS_OK != sys_status)
                    {
                        ret_status = NOT_OK;
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "GetUpdatedList",
                              "UMS_CDS_InsertObjNotify sys_status : 0x%x", sys_status));
                    }
                }
#ifdef ENABLE_SYNC_AND_GO
                else if(PCDB_EVENT_TYPE_TRANSCODE_DELETED == event_type||
                        PCDB_EVENT_TYPE_TRANSCODE_ADDED == event_type  ||
                        PCDB_EVENT_TYPE_TRANSCODE_UPDATED == event_type)
                {
                    if(PCDB_EVENT_TYPE_TRANSCODE_UPDATED == event_type ||
                       PCDB_EVENT_TYPE_TRANSCODE_ADDED == event_type)
                    {
                        ret_status = PopulateBatchUpdateTransListWithProgNPropIds(
                                            session_handle, pcdb_list, prog_count,
                                            update_seq_no, update_list->list.batch_update_list);
                    }
                    else
                    {
                        PopulateBatchUpdateProgList(pcdb_list, prog_count,
                                update_list->list.batch_update_list);
                        ret_status = OK;
                    }
                    if(ret_status == OK)
                    {
                        update_list->list_type = UMS_DM_LIST_TYPE_UPDATED;
                        /* Notify the batch updated event to UMS */
                        sys_status = UMS_CDS_UpdateObjNotify(&container_upd,(UMS_CDS_LIST_HANDLE)update_list);
                        if(UMS_CDS_STATUS_OK != sys_status)
                        {
                            ret_status = NOT_OK;
                            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "GetUpdatedList",
                                      "UMS_CDS_UpdateObjNotify sys_status : 0x%x", sys_status));
                        }
                    }
                }
#endif
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "GetUpdatedList", "UPNP_MGR_MemoryAllocate failed"));
                ret_status = NOT_OK;
            }
            /* freeing the pcdb list handle */
            PCDB_ResultList_Free(pcdb_list);
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetUpdatedList",
                              "PopulateBatchUpdateProgList ret_status = 0x%x prog_count : 0x%x pcdb_list : 0x%x",
                              ret_status, prog_count, pcdb_list));
            ret_status = NOT_OK;
        }
        if(NOT_OK == ret_status)
        {
            /* Free the list handle in case of failure of any call */
            FreeListHandle(update_list);
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetUpdatedList",
                      "exit ret_status : 0x%x", ret_status));

    return ret_status;
}

/*******************************************************************************
 *  This will fetch the updated program id list
 *
 *  param[in]  session_handle - PCDB update session handle
 *  param[in]  event_type     - type of the event [add/update/del]
 *  param[in]  update_seq_no  - sequence number of the updates
 *  param[out] d_list         - d_list of program id
 *  param[out] prog_count     - total number of program id
 *  Returns    OK             - If successful
 *  Returns    NOT_OK         - If failed
 *
 ******************************************************************************/
STATUS RetrieveUpdatedProgramIds(PCDB_SESSION_HANDLE session_handle,
                                     PCDB_EVENT_TYPE event_type,
                                     PCDB_UPDATE_SEQ_NO update_seq_no,
                                     PCDB_RESULT_SYSTEM_DLIST *prog_id_list,
                                     XUSHORT *prog_count)
{
    XSTATUS pcdbStat  = XSTATUS_OK;
    STATUS  ret_status    = NOT_OK;
    PCDB_RETRIEVE_COUNT retrieve_count;
    PCDB_RETRIEVE_RESULT retrieve_result;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RetrieveUpdatedProgramIds", "entry"));

    retrieve_count.retrieve_data.update_data.event_type = event_type;
    /* program id is not required for PCDB_RESULT_TYPE_PROGRAM_ID result_type */
    retrieve_count.retrieve_data.update_data.prog_id         = 0;
    retrieve_count.retrieve_data.update_data.result_type     = PCDB_RESULT_TYPE_PROGRAM_ID;
    retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;

    /* get prog_id_list count */
    pcdbStat = PCDB_GetResultCount(session_handle, retrieve_count, prog_count);

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveUpdatedProgramIds",
              "PCDB_GetResultCount prog_count : %d, pcdbStat : 0x%x", *prog_count, pcdbStat));

    if((XSTATUS_OK == pcdbStat) && (*prog_count > 0))
    {
        retrieve_result.num_elems      = *prog_count;
        retrieve_result.retrivel_index = 0; /* this field is valid only for search */
        retrieve_result.retrieve_data.update_data = retrieve_count.retrieve_data.update_data;

        /* get the prog id list */
        pcdbStat = PCDB_GetResultList(session_handle, retrieve_result, prog_id_list);
    }

    if(XSTATUS_OK == pcdbStat)
    {
        ret_status = OK;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RetrieveUpdatedProgramIds",
                      "exit ret_status : %d", ret_status));

    return (ret_status);
}

/*******************************************************************************
 *  This will fetch the updated property ids list for a program id
 *
 *  param[in]  session_handle - PCDB update session handle
 *  param[in]  event_type     - type of the event [add/update/del]
 *  param[in]  update_seq_no  - sequence number of the updates
 *  param[in]  prog_id        - program id
 *  param[out] pcdb_d_list    - d_list of program id
 *  param[out] prop_count     - total number of property id of a program
 *  Returns #XSTATUS_OK       - If successful
 *  Returns #X_ERROR          - If failed
 *
 ******************************************************************************/
static STATUS GetUpdateListOfPropIds(PCDB_SESSION_HANDLE session_handle,
                            PCDB_EVENT_TYPE event_type, PCDB_UPDATE_SEQ_NO update_seq_no,
                            XULONG prog_id, PCDB_RESULT_SYSTEM_DLIST *pcdb_d_list,
                            XUSHORT *prop_count)
{
    XSTATUS pcdbStat = XSTATUS_OK;
    STATUS  ret_status   = NOT_OK;
    PCDB_RETRIEVE_RESULT retrieve_result;
    PCDB_RETRIEVE_COUNT retrieve_count;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "GetUpdateListOfPropIds", "entry"));

    retrieve_count.retrieve_data.update_data.event_type      = event_type;
    /* program id is not required for PCDB_RESULT_TYPE_PROGRAM_ID result_type */
    retrieve_count.retrieve_data.update_data.prog_id         = prog_id;
    retrieve_count.retrieve_data.update_data.result_type     = PCDB_RESULT_TYPE_PROP_ID;
    retrieve_count.retrieve_data.update_data.sequence_number = update_seq_no;

    pcdbStat = PCDB_GetResultCount(session_handle, retrieve_count, prop_count);

    if((*prop_count > 0) && (XSTATUS_OK == pcdbStat))
    {
        retrieve_result.num_elems      = *prop_count;
        retrieve_result.retrivel_index = 0; /* this field is valid only for search */
        retrieve_result.retrieve_data.update_data = retrieve_count.retrieve_data.update_data;
        pcdbStat = PCDB_GetResultList(session_handle, retrieve_result, pcdb_d_list);
    }
    if(XSTATUS_OK == pcdbStat)
    {
        ret_status = OK;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetUpdateListOfPropIds",
                      "exit ret_status : 0x%x, prop_count : %d", ret_status, *prop_count));

    return (ret_status);
}

/*  */
/*******************************************************************************
 *  Function Name : ConvertEngineToUpnpErrCode
 *  Description   : converting Application error code to UPNP error code
 *
 *  Parameters    : [in] : err_code - Error code to be mapped
 *                  [out]: upnp_error_code- UPNP error value
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

static void ConvertEngineToUpnpErrCode(UBYTE err_code, uint32_t *upnp_error_code)
{
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "ConvertEngineToUpnpErrCode", "entry err_code = 0x%x", err_code));

    switch(err_code)
    {
        case ACTION_FAILED:
             *upnp_error_code = UPNP_ERROR_ACTION_FAILED;
             break;
        case NO_SUCH_RESOURCE:
             *upnp_error_code = UPNP_ERROR_NO_SUCH_RESOURCE;
             break;
        case RESOURCE_ACCESS_DENIED:
            *upnp_error_code = UPNP_ERROR_ACCESS_DENIED;
            break;
        case RESTRICTED_OBJECT:
            *upnp_error_code = UPNP_ERROR_OBJECT_RESTRICTED;
            break;
        case PIN_VALIDATION_FAILED:
            *upnp_error_code = UPNP_ERROR_PIN_VALIDATION_FAILED;
            break;
#ifdef ENABLE_SYNC_AND_GO
        case INVALID_REQUEST:
            *upnp_error_code = UPNP_ERROR_TRANSCODE_INVALID_REQUEST;
            break;

        case INVALID_PARAM:
            *upnp_error_code = UMS_DM_SOAP_E_INVALID_ARGS;
            break;

        case MAX_BOOKING_LIMIT_REACHED:
            *upnp_error_code = UPNP_ERROR_TOO_MANY_TRANSOFRM_TASKS;
            break;

        case QUEUE_FULL:
            *upnp_error_code = UPNP_ERROR_TRANSCODE_QUEUE_FULL;
            break;

        case AWAITING_SOURCE_COMPLETION:
            *upnp_error_code = UPNP_ERROR_AWAITING_SOURCE_COMPLETION;
            break;

        case CANNOT_PROCESS_THE_REQUEST:
        case BUSY_ERROR:
            *upnp_error_code = UPNP_ERROR_CANNOT_PROCESS_THE_REQUEST;
            break;

        case TIME_NOT_AVAILABLE:
            *upnp_error_code = UPNP_ERROR_TIME_NOT_AVAILABLE;
            break;

#endif
        default:
            /* success */
            break;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "ConvertEngineToUpnpErrCode", "Exit: upnp_error_code = %u", *upnp_error_code));
}
#ifdef ENABLE_SYNC_AND_GO

/*******************************************************************************
 *
 *  Function Name : IsTranscodeActionResponse
 *  Description   : function check whether the response is of transcode action requested
 *  Parameters    : [in]req_action - action id of the action requested
 *
 *  Changes       : None
 *  Returns       : true/false
 ******************************************************************************/
static bool IsTranscodeActionResponse(USHORT req_action)
{
    bool is_trasnscode_resp = false;

    switch(req_action)
    {
        case CDS_ACTION_TFM_TRANSCODE_OBJECT:
        case CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT:
        case CDS_ACTION_TFM_GET_TRANSCODE_POSITION:
        case CDS_ACTION_TFM_SET_TRANSCODE_POSITION:
            is_trasnscode_resp = true;
            break;

        default:
            break;
    }

    return (is_trasnscode_resp);
}
#endif
/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_HandleCDSResp
 *  Description   : Handles the response of a updateobject/destroyobject request
 *  Parameters    : [In]response_desc - The pointer holding the response descriptor
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_HandleCDSResp(UBYTE *response_desc)
{
    USHORT req_action = 0;
    STATUS status = NOT_OK;
    ULONG priv_data = 0;
    USHORT action_id = 0;
    USHORT bits_processed = 0;
    USHORT desc_len = 0;
    UBYTE error_code = 0;
    uint32_t upnp_error_code = 0;
    UMS_DM_PLANNER_UPDATE_OBJECT_INFO *update_obj_info = NULL;
    UBYTE currency_code[CURRENCY_CODE_STR_LEN + 1] = {0};
    UBYTE entitlement_type = 0;
    UBYTE entitlement_status = 0;
    UBYTE price_str_len = 0;
    UBYTE problem_array_len_in_bytes = 0;
    UBYTE pin_required = 0;
    ULONG user_problem = 0;
    UBYTE *price_str = NULL;
    UBYTE *problem_array = NULL;
    UBYTE loop_idx = 0;
    UBYTE str_buffer[UMS_FMT_STR_FORMATTED_UINT_STORAGE] = {0};
    SYSTEMUTIL_XML_Element_t resp_element = {0};
    SYSTEMUTIL_XML_Node_t action_result = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    ULONG device_info_value = 0;

    action_id = RetrieveShortFromSection(response_desc, &bits_processed);
    desc_len = RetrieveShortFromSection(response_desc, &bits_processed);

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                      "action_id = %u desc_len = %u", action_id ,desc_len));

    if ((action_id == CDS_ACTION_REPLY) &&
        (desc_len >= ACTION_REPLY_DESC_SIZE))
    {
        priv_data = RetrieveLongFromSection(response_desc, &bits_processed);
        req_action = RetrieveShortFromSection(response_desc, &bits_processed);
        error_code = RetrieveByteFromSection(response_desc, &bits_processed);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                          "priv_data = 0x%x req_action = %u error_code = %u",
                          priv_data, req_action, error_code));

        /* converts engine error code to UPNP error code */
        ConvertEngineToUpnpErrCode(error_code, &upnp_error_code);

        if ((req_action == CDS_ACTION_DESTROY_CATALOG_OBJECT) ||
                (req_action == CDS_ACTION_SK_DESTROY_CATALOG_OBJECT))
        {

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                              "upnp_error_code = %d", upnp_error_code ));

            (void)UMS_CDS_SendDestroyObjResp((void *)priv_data,
                                              upnp_error_code);
            status = OK;
        }
        else if ((req_action == CDS_ACTION_UPDATE_CATALOG_OBJECT) ||
                (req_action == CDS_ACTION_SK_UPDATE_CATALOG_OBJECT))
        {
            update_obj_info = (UMS_DM_PLANNER_UPDATE_OBJECT_INFO *)priv_data;

            if (update_obj_info->is_update_in_progress == true)
            {
                /* If the req is not timed out yet then store the error code
                   and post the semaphore which is pending in UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB*/
                update_obj_info->error_code = upnp_error_code;
                OSSemPost(update_obj_info->update_obj_sem);
            }
            else
            {
                /* The request might have already timed out so just ignore the response */
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                                  "request has timed out so ignoring the resp" ));
            }
            status = OK;
        }
#ifdef ENABLE_SYNC_AND_GO
        else if(true == IsTranscodeActionResponse(req_action))
        {
            /* Handle Transforms Related Response */
            status = UMS_TFM_DM_HandleTransformResponse(req_action, priv_data, response_desc,
                                    bits_processed, upnp_error_code);
        }
        else if(CDS_ACTION_DELETE_RESOURCE == req_action)
        {
            /* Send response to CDS DeleteResource action */
            if (UMS_CDS_STATUS_OK == UMS_CDS_SendDeleteResResp((void*)priv_data,upnp_error_code))
            {
                status = OK;
            }
        }
#endif
        else if(CDS_ACTION_SET_PLAYBACK_PIN == req_action)
        {
            if((!SYSTEM_STATUS_IS_OK(UMS_CDS_GetResponseNode((void*)priv_data, &action_result)))
                    || (action_result == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                    "Failed to get action result"));
            }
            else if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_result,
                                       (uint8_t*)"vx:X_NDS_SetPlaybackPinResponse",
                                       (uint8_t*)"xmlns:vx",
                                       (uint8_t*)UMS_DM_CDS_SERVICE_NAMESPACE_URI_2,
                                       &resp_element)))
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                    " UMS_DM_Vactions Failed to create <X_NDS_SetPlaybackPinResponse> element.\n"));
            }
            else if (UMS_CDS_STATUS_OK == UMS_CDS_SendVendorActionResp(
                            (void*)priv_data, action_result, upnp_error_code))
            {
                status = OK;
            }
        }
        else if (req_action == CDS_ACTION_GET_OFFER_DETAILS)
        {
            ConvertAppSrsToUpnpErrCode(error_code, &upnp_error_code);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                              "srs_error_code = %d upnp_error_code = %d",
                              error_code, upnp_error_code));

            if (0U == upnp_error_code)
            {
                entitlement_type = RetrieveByteFromSection(response_desc, &bits_processed);
                entitlement_status = RetrieveByteFromSection(response_desc, &bits_processed);

                currency_code[0] = RetrieveByteFromSection(response_desc, &bits_processed);
                currency_code[1] = RetrieveByteFromSection(response_desc, &bits_processed);
                currency_code[2] = RetrieveByteFromSection(response_desc, &bits_processed);

                price_str_len = RetrieveByteFromSection(response_desc, &bits_processed);
                price_str = UPNP_MGR_MemoryAllocate(price_str_len + 1);
                if (NULL != price_str)
                {
                    memzero_s(price_str, price_str_len);
                    for (loop_idx = 0; loop_idx < price_str_len; loop_idx ++)
                    {
                        price_str[loop_idx] = RetrieveByteFromSection(response_desc, &bits_processed);
                    }
                }

                problem_array_len_in_bytes = RetrieveByteFromSection(response_desc, &bits_processed);
                problem_array = (UBYTE *)UPNP_MGR_MemoryAllocate(problem_array_len_in_bytes);
                if (NULL != problem_array)
                {
                    memzero_s(problem_array, problem_array_len_in_bytes);
                    for (loop_idx = 0; loop_idx < problem_array_len_in_bytes; loop_idx ++)
                    {
                        problem_array[loop_idx] = RetrieveByteFromSection(response_desc, &bits_processed);
                    }
                }
            }

            pin_required = RetrieveByteFromSection(response_desc, &bits_processed);
            user_problem = RetrieveLongFromSection(response_desc, &bits_processed);

            if (UMS_STATUS_OK == UMS_CDS_SendGetOfferDetailsResp(
                                                (void *)priv_data,
                                                upnp_error_code,
                                                entitlement_type,
                                                entitlement_status,
                                                currency_code,
                                                price_str_len,
                                                price_str,
                                                (problem_array_len_in_bytes / sizeof(ULONG)),
                                                (uint32_t *)problem_array,
                                                user_problem,
                                                (bool)pin_required))
            {
                status = OK;
            }

            if (NULL != price_str)
            {
                UPNP_MGR_MemoryFree(price_str);
            }
            if (NULL != problem_array)
            {
                UPNP_MGR_MemoryFree(problem_array);
            }
        }
        else if (req_action == CDS_ACTION_GET_DEVICE_INFORMATION)
        {
            ConvertAppSrsToUpnpErrCode(error_code, &upnp_error_code);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                              "srs_error_code = %d upnp_error_code = %d",
                              error_code, upnp_error_code));

            if((!SYSTEM_STATUS_IS_OK(UMS_CDS_GetResponseNode((void*)priv_data, &action_result)))
                    || (action_result == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                    "Failed to get action result"));
            }
            else if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_result,
                                       (uint8_t*)"vx:X_NDS_GetDeviceInformationResponse",
                                       (uint8_t*)"xmlns:vx",
                                       (uint8_t*)UMS_DM_CDS_SERVICE_NAMESPACE_URI_2,
                                       &resp_element)))
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                    " UMS_DM_Vactions Failed to create <X_NDS_GetDeviceInformationResponse> element.\n"));
            }
            else
            {
                device_info_value = RetrieveLongFromSection(response_desc, &bits_processed);

                UMS_FormatUint32(device_info_value, str_buffer);
                if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                                      (uint8_t*)"X_DeviceInfoValue",
                                                                      str_buffer,
                                                                      NULL)))
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                       "Failed to append new child element"));
                }
                else if (UMS_CDS_STATUS_OK == UMS_CDS_SendVendorActionResp(
                            (void*)priv_data, action_result, upnp_error_code))
                {
                    status = OK;
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_HandleCDSResp", "status [%d]",
                      status));
                }
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                              "Invalid response"));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_HandleCDSResp",
                          "Illegal parameter passed "));
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_HandleCDSUpdate
 *  Description   : Handles the response of a updateobject/destroyobject request
 *  Parameters    : [In]update_type - holds update type
                    [In]val : Holds the value of the update type
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_HandleCDSUpdate(UMS_CDS_UPDATE update_type, ULONG *val)
{
    STATUS status = NOT_OK;

    if (NULL != val)
    {
        switch(update_type)
        {
            case UMS_CDS_UPDATE_PVR_MODE:
                /*Before updating the PVR mode checking if the last updated PVR mode
                and the new PVR mode (*Val) are different.
                Note:- In DVRLite/PDLLite box, At very first time the PVR mode will
                be LIVE (val = 0) and the GetPVRModeStatus() also be LIVE(0)
                hence the mode will not be updated. This should be fine as the CD would
                have already read the PVR mode as LIVE before this.*/
                if (GetPVRModeStatus() != *val)
                {
                    status = UMS_DM_PLANNER_PLUGIN_Update_PVR_Mode(*val);
                }
                else
                {
                    status = OK;
                }
            break;

            default:
            break;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_PLANNER_PLUGIN_Update_PVR_Mode
 *  Description   : Populates the updated PVR mode property
 *  Parameters    : [In]val : Holds the value of the update PVR mode
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/
static STATUS UMS_DM_PLANNER_PLUGIN_Update_PVR_Mode(ULONG val)
{
    UMS_DM_PLANNER_LIST_HANDLE  *update_list_hndl = NULL;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_CDS_STATUS_OK;
    USHORT total_items = 0;
    USHORT num_of_dm_props = 0;
    struct UMS_CDS_Update container_upd;
    ULONG size = 0;

    SetPVRModeStatus(val);

    /* PVR mode property may get updated by Engine even plugin is not initialised */
    if(false == f_planner_plugin_initialised)
    {
        UMS_DM_MSG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Planner plugin is not initialised"));
        return OK;
    }

    /* get a free list handle */
    ret_status = GetFreeListHandle(&update_list_hndl);

    if(OK == ret_status)
    {
        container_upd.is_reg_container   = TRUE;
        container_upd.u.reg_container_id = g_planner_plugin_master.pvr_container_id;

        /* XTV always gives single mode update only */
        total_items = 1;
        update_list_hndl->start_index       = 0;
        update_list_hndl->total_num_items   = total_items;

        /* Allocate the memory */
        /*Check where moemory is freed for both the cases*/
        size = (sizeof(UMS_DM_BATCH_UPDATE_LIST) * total_items);
        update_list_hndl->list.batch_update_list =\
                (UMS_DM_BATCH_UPDATE_LIST *)UPNP_MGR_MemoryAllocate(size);

        if(NULL != update_list_hndl->list.batch_update_list)
        {
            memset(update_list_hndl->list.batch_update_list , 0, size);
            num_of_dm_props = 1;

            update_list_hndl->list_type = UMS_DM_LIST_TYPE_UPDATED;
            update_list_hndl->list.batch_update_list[0].object_data_list.ums_dm_props =
                (UMS_DM_PROPERTY_TABLE_INDEX *)UPNP_MGR_MemoryAllocate(sizeof(UMS_DM_PROPERTY_TABLE_INDEX) * num_of_dm_props);

            if ( update_list_hndl->list.batch_update_list[0].object_data_list.ums_dm_props != NULL)
            {
                update_list_hndl->list.batch_update_list[0].object_data_list.ums_dm_props[0] =
                    PROP_INDEX_PVR_MODE_STATUS;
                update_list_hndl->list.batch_update_list[0].object_data_list.num_of_prop =
                    num_of_dm_props;
            }
            /* Notify the batch updated event to UMS */
            sys_status = UMS_CDS_UpdateObjNotify(&container_upd,(UMS_CDS_LIST_HANDLE)update_list_hndl);
                if (sys_status != UMS_CDS_STATUS_OK)
            {
                ret_status = NOT_OK;
            }
        }
    }
    return ret_status;
}

#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name : PrepareDeleteResourceReq
 *  Description   : This function parse URI to extract program ID
 *  Parameters    : [In]resource_uri  - URI of the item to be deleted.
 *  Parameters....: [In]request_handle
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS PrepareAndSendDeleteResReq(const UMS_String resource_uri,
                                         void *request_handle)
{
    STATUS ret_status = NOT_OK;
    UMS_DM_URI_EXTRACT uri_extract = {0u,0u};
    UBYTE prog_id_type=0xff;


    /* parameter validation */
    if(OK == UMS_DM_MW_IF_ParseUri((UBYTE *)resource_uri, &uri_extract))
    {
        /* Allow Deletion only if Program Type is Trancoded */
        if(UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER == uri_extract.uri_type)
        {
            /* Prepare an event and send it o Engine */
            /* 0 = TRANSCODED_ITEM and 1 = RECORDED_ITEM */
            prog_id_type = UMS_DM_TRANSCODED_ITEM;
            if(OK != PostDeleteResourceReq(uri_extract.extract.content_transfer.program_id,prog_id_type, request_handle))
            {
                UMS_DM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Sending DeleteResource event to enge failed !"));
                ret_status = NOT_OK;
            }
            else
            {
                /* delete transcode request posting to engine is success */
                ret_status = OK;
            }
        }
        else
        {
            ret_status = NOT_OK;
        }
    }
    else
    {
        ret_status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"invalid parameter !"));
    }

    return (ret_status);

}




/*******************************************************************************
 *
 *  Function Name : PostDeleteResourceReq
 *  Description   : Handles delete transcoded object descriptor post event to Engine
 *  Parameters    : [In]program_id  - Event ID to be deleted.
 *  Parameters....: [In]prog_id_type..- 1= Transcoded item and 0= Normal PVR recorded
 *  Parameters....: [In]private_data..- Private data used in response
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/

STATUS PostDeleteResourceReq(ULONG program_id,
                                      UBYTE prog_id_type,
                                      void* private_data)
{
    STATUS status = NOT_OK;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    USHORT bytes_added = 0u;
    USHORT desc_len = 0u;


    /* delete transcoding desc_len */
    desc_len = (DELETE_RESOURCE_DESC_SIZE - (DELETE_RESOURCE_ACTION_ID_SIZE + DELETE_RESOURCE_ACTION_DESC_LEN_SIZE));

    /* Allocate memory for descriptor */
    desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(DELETE_RESOURCE_DESC_SIZE);
    if(NULL != (desc.desc_buffer))
    {
        memset(desc.desc_buffer, 0, DELETE_RESOURCE_DESC_SIZE);

        /* Add action ID */
        AddShortToDescriptor(desc.desc_buffer, CDS_ACTION_DELETE_RESOURCE, &bytes_added);

        /* desc_len */
        AddShortToDescriptor(desc.desc_buffer, desc_len, &bytes_added);

        /* private data(request handle) */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)private_data, &bytes_added);

        /* program id  TYPE */
        AddByteToDescriptor(desc.desc_buffer, prog_id_type, &bytes_added);

        /* program id */
        AddLongToDescriptor(desc.desc_buffer, program_id, &bytes_added);

        /* Post the descriptor to Engine */
        status = PostCDSActionReq(EV_UMS_CDS_ACTION_REQUEST,desc.desc_buffer,DELETE_RESOURCE_DESC_SIZE);
        if(OK != status )
        {
            /* Freeing descriptor memory */
           UPNP_MGR_MemoryFree((void *)desc.desc_buffer);
        }
    }
    else
    {
        UMS_DM_MSG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    return (status);

}
#endif /*ENABLE_SYNC_AND_GO*/

#ifdef PLANNER_TEST_USED

STATUS PostDestroyActionReply(void *params)
{
    UBYTE result[13] = {0};
    UBYTE i = 0;
    ULONG priv;
    UBYTE *req = (UBYTE *)params;

    PrintDesc(params, DESTROY_OBJECT_DESC_SIZE);

    result[i++] = MSB_ONLY(CDS_ACTION_REPLY);
    result[i++] = LSB_ONLY(CDS_ACTION_REPLY);

    result[i++] = MSB_ONLY(0x0007u);
    result[i++] = LSB_ONLY(0x0007u);

    result[i++] = req[4];
    result[i++] = req[5];
    result[i++] = req[6];
    result[i++] = req[7];

    result[i++] = MSB_ONLY(CDS_ACTION_DESTROY_CATALOG_OBJECT);
    result[i++] = LSB_ONLY(CDS_ACTION_DESTROY_CATALOG_OBJECT);

    result[i++] = 3;

    PrintDesc(result, 13);

    APIUmsCdsSendActionReply(result);

    return OK;
}

STATUS PostSKDestroyActionReply(void *params)
{
    UBYTE result[13] = {0};
    UBYTE i = 0;
    ULONG priv;
    UBYTE *req = params;

    PrintDesc(params, X_NDS_DESTROY_OBJECT_DESC_SIZE + 4);

    result[i++] = MSB_ONLY(CDS_ACTION_REPLY);
    result[i++] = LSB_ONLY(CDS_ACTION_REPLY);

    result[i++] = MSB_ONLY(0x0007u);
    result[i++] = LSB_ONLY(0x0007u);

    result[i++] = req[6];
    result[i++] = req[7];
    result[i++] = req[8];
    result[i++] = req[9];

    result[i++] = MSB_ONLY(CDS_ACTION_SK_DESTROY_CATALOG_OBJECT);
    result[i++] = LSB_ONLY(CDS_ACTION_SK_DESTROY_CATALOG_OBJECT);

    result[i++] = PIN_VALIDATION_FAILED;

    APIUmsCdsSendActionReply(result);

    return OK;
}

STATUS PostUpdateObjReply(void *params)
{
    UBYTE result[13] = {0};
    UBYTE i = 0;
    ULONG priv;
    UBYTE *req = (UBYTE *)params;

    sleep(15);

    result[i++] = MSB_ONLY(CDS_ACTION_REPLY);
    result[i++] = LSB_ONLY(CDS_ACTION_REPLY);

    result[i++] = MSB_ONLY(0x0007u);
    result[i++] = LSB_ONLY(0x0007u);

    result[i++] = req[4];
    result[i++] = req[5];
    result[i++] = req[6];
    result[i++] = req[7];

    result[i++] = MSB_ONLY(CDS_ACTION_UPDATE_CATALOG_OBJECT);
    result[i++] = LSB_ONLY(CDS_ACTION_UPDATE_CATALOG_OBJECT);

    result[i++] = (UBYTE)RESOURCE_ACCESS_DENIED;

    APIUmsCdsSendActionReply(result);
    return OK;

}

STATUS PostSKUpdateObjReply(void *params)
{
    UBYTE result[13] = {0};
    UBYTE i = 0;
    ULONG priv;
    UBYTE *req = (UBYTE *)params;

    result[i++] = MSB_ONLY(CDS_ACTION_REPLY);
    result[i++] = LSB_ONLY(CDS_ACTION_REPLY);

    result[i++] = MSB_ONLY(0x0007u);
    result[i++] = LSB_ONLY(0x0007u);

    result[i++] = req[4];
    result[i++] = req[5];
    result[i++] = req[6];
    result[i++] = req[7];

    result[i++] = MSB_ONLY(CDS_ACTION_SK_UPDATE_CATALOG_OBJECT);
    result[i++] = LSB_ONLY(CDS_ACTION_SK_UPDATE_CATALOG_OBJECT);

    result[i++] = (UBYTE)RESOURCE_ACCESS_DENIED;

    APIUmsCdsSendActionReply(result);
    return OK;

}

static void PrintDesc(void *payload, UBYTE payload_size)
{
    UBYTE indx = 0;
    UBYTE *desc = (UBYTE *)payload;

    printf("\n payload_size = %u \n", payload_size);

    for(; indx < payload_size; indx++)
    {
        printf("Desc 0x%x \t", desc[indx]);
        if(((indx+1) % 4) == 0)
        {
            printf("\n");
        }
    }
}


#endif

ULONG GetPVRModeStatus(void)
{
    return f_cds_cont_update.pvr_mode;
}

void SetPVRModeStatus(ULONG pvr_mode)
{
    f_cds_cont_update.pvr_mode = pvr_mode;
    /* Update the PVR mode status to UMS SRS */
    UMS_SRS_UpdatePVRMode(pvr_mode);
}

static STATUS GetProgIdFromRecordTaskId(char    *record_task_id,
                                        ULONG   *program_id)
{
    STATUS  status = ERROR;
    char    *substring = NULL;

    if ((EOK == strstr_s(record_task_id, UMS_SRS_OBJ_ID_BUFF_LEN,
        RECORD_TASK_ID_PREFIX, RECORD_TASK_ID_PREFIX_LENGTH, &substring)) && (NULL != substring))
    {
        if (NUM_OF_INPUTS_READ == sscanf(record_task_id, RECORD_TASK_ID_FORMAT_SPECIFIER, program_id))
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "GetProgIdFromRecordTaskId",
                              "program_id = %u",
                              program_id));
            status = OK;
        }
    }
    return status;
}

