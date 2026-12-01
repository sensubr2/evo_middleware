/*********************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems                *
*                                                                                *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                 *
**********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.          *
* without whose prior written permission its contents must not be published,     *
* adapted or reproduced in any form or disclosed or issued to any third party.   *
******************************************************************************   *
*                                                                                *
*  Project Name             :  AppEngine                                         *
*  Task/Module Name         :  Profile Parser for channel segmentation           *
*  File Name                :  csprofile.c                                       *
*  Author                   :  Basavantakumar                                    *
*  Originated               :                                                    *
*                                                                                *
*  Description              :   Parser interface for channel segmentation module *
*                                                                                *
**********************************************************************************
*                                                                                *
*  Last Modification  (Ref. PVCS for Modification History)                       *
*  -------------------------------------------------------                       * 
*                                                                                *
**********************************************************************************/
/* General Includes */

#include <time.h>
#include <stdint.h>
#include "type.h"
#include "device.h"

#include<stdio.h> 
#include <string.h> 

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "appevent.h"
#include "apigui.h"
#include "locator.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicontext.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "context.h"
#include "client_cfg.h"

/* Appengine specific headers */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "mhcclient.h"
#include "csutil.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params) //printf params; printf("\n")
#endif

/************ Enums definations ******************************/

typedef enum _CS_PROFILE_DATA_STATUS
{
    CS_PROFILE_DATA_STATUS_NOT_AVAILABLE,   /* No completed result available. */
    CS_PROFILE_DATA_STATUS_READY,           /* After valid data from NVRAM, on AP list creation with new data (new file or attribute update) */
    CS_PROFILE_DATA_STATUS_LAST
}CS_PROFILE_DATA_STATUS;

typedef enum _CS_PROFILE_UPDATE_STATUS
{
    CS_PROFILE_STATUS_NONE,                         /* default state on bootup when profile file not present */
    CS_PROFILE_STATUS_PARSING,                      /* this status will be set on start parsing the file from FFS */
    CS_PROFILE_STATUS_PARSING_FAILED,               /* Reserved; rejected replacements preserve the previous evaluation state. */
    CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED,      /* On populating all required attributes*/
    CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE, /* Smart card not present*/
    CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS,        /* Iterative applicability; unchanged/rejected deliveries leave it running. */
    CS_PROFILE_STATUS_AP_UPDATE_COMPLETE,           /* Iterative Profile Applicability in Completed. update profile DATA status as Available (it could be already in same state also) */ 
    CS_PROFILE_STATUS_LAST
}CS_PROFILE_UPDATE_STATUS;

typedef enum _CS_PROFILE_UPDATE_RESULT
{
    CS_PROFILE_UPDATE_REJECTED,
    CS_PROFILE_UPDATE_UNCHANGED,
    CS_PROFILE_UPDATE_UPDATED
}CS_PROFILE_UPDATE_RESULT;

typedef enum _CS_PROFILE_STATE
{
    CS_PROFILE_STATE_IDLE,
    CS_PROFILE_STATE_ACQ_COMPLETED,
    CS_PROFILE_STATE_HEADER_PARSING,
    CS_PROFILE_STATE_PRF_NODE_PARSING,
    CS_PROFILE_STATE_POP_STB_ATTRIBUTES,
    CS_PROFILE_STATE_COMPARE_ATTRIBUTES,
    CS_PROFILE_STATE_STORE_APPL_PROFILES,
    CS_PROFILE_STATE_PARSE_PROMO_TEXT,
    CS_PROFILE_STATE_ALL_DONE,
    CS_PROFILE_STATE_ABORTED,
    CS_PROFILE_STATE_LAST
}CS_PROFILE_STATE;

typedef enum _CS_PROFILE_NODE_STATE
{
    CS_PROFILE_NODE_STATE_IDLE,
    CS_PROFILE_NODE_STATE_NEW_NODE,
    CS_PROFILE_NODE_STATE_PRF_ENTRY,
    CS_PROFILE_NODE_STATE_ATTRIBUTE_PARSING,
    CS_PROFILE_NODE_STATE_ATTRIBUTE_ERROR,
    CS_PROFILE_NODE_STATE_ATTRIBUTE_PARSING_HALTED,//reserved for future use
    CS_PROFILE_NODE_STATE_ALL_NODE_DONE,
    CS_PROFILE_NODE_STATE_LAST
}CS_PROFILE_NODE_STATE;

typedef enum _PROFILE_HEADER_FIELD
{
    PROFILE_HEADER_FIELD_RECORD_TYPE,
    PROFILE_HEADER_FIELD_VERSION,
    PROFILE_HEADER_FIELD_CREATION_DATE,
    PROFILE_HEADER_FIELD_SCHEMA,
}PROFILE_HEADER_FIELD;

#define BYTE_SIZE                   (1)
#define SHORT_SIZE                  (2)
#define LONG_SIZE                   (4)
#define ZIP_CODE_SIZE               (6)
#define STB_PLATFORM_LEN            (4)

#define PROFILE_SCHEMA_VERSION      (0x01)
#define PROFILE_RCOERD_TYPE         (0xFA)

#define BOX_RESOLUTION_MASK         (0x03)
#define DUNNING_STATE_MASK          (0x0C)
#define BOX_DEACTIVATION_STATE_MASK (0x30)
#define BOX_TYPE_MASK               (0xC0)

#define ATTRIBUTE_HANDLE_WAIT_TIME          (5 * 60)        /* seconds */
#define CS_PROFILE_PAUSE_DELAY              (20)            /* Milliseconds between continuations. */

#define INVALID_PROFILE_VERSION     (0xFFFF)
#define COMBINE_IDS(identity) ((int)((identity.hardware_id << 8) | identity.manufacturer_id))

/* BREAK exits the caller's nearest loop or switch, not a macro-local loop. */
#define CSPROFILE_EOF_BREAK(data_size, offset, bytes_needed, status) \
    if (1) { \
        const ULONG csprofile_guard_size_ = (data_size); \
        const ULONG csprofile_guard_offset_ = (offset); \
        const ULONG csprofile_guard_need_ = (bytes_needed); \
        if (FALSE == CSUTIL_HAS_BYTES(csprofile_guard_size_, csprofile_guard_offset_, csprofile_guard_need_)) { \
            EPGE_ERROR_DBG(("%s:%d insufficient bytes offset=%lu size=%lu need=%lu", \
                __func__, __LINE__, (unsigned long)csprofile_guard_offset_, \
                (unsigned long)csprofile_guard_size_, (unsigned long)csprofile_guard_need_)); \
            (status) = NOT_OK; \
            break; \
        } \
    } else (void)0

#define CSPROFILE_EOF_RETURN(data_size, offset, bytes_needed, failure_value) \
    do { \
        const ULONG csprofile_guard_size_ = (data_size); \
        const ULONG csprofile_guard_offset_ = (offset); \
        const ULONG csprofile_guard_need_ = (bytes_needed); \
        if (FALSE == CSUTIL_HAS_BYTES(csprofile_guard_size_, csprofile_guard_offset_, csprofile_guard_need_)) { \
            EPGE_ERROR_DBG(("%s:%d insufficient bytes offset=%lu size=%lu need=%lu", \
                __func__, __LINE__, (unsigned long)csprofile_guard_offset_, \
                (unsigned long)csprofile_guard_size_, (unsigned long)csprofile_guard_need_)); \
            return (failure_value); \
        } \
    } while (0)

#define APPLICABLE_PROFILE(record_type, schema) \
           ((PROFILE_RCOERD_TYPE == record_type)  && (PROFILE_SCHEMA_VERSION == schema))

#define GET_BOX_RESOLUTION(value, mask) \
    (((value) & (mask)) == BOX_RESOLUTION_UNDEF ? BOX_RESOLUTION_UNDEF : \
     (((value) & (mask)) == BOX_RESOLUTION_SD ? BOX_RESOLUTION_SD : BOX_RESOLUTION_HD))

#define GET_DUNNING_STATE(value, mask) \
    (((value) & (mask)) == DUNNING_STATE_UNDEF ? DUNNING_STATE_UNDEF : \
     (((value) & (mask)) == DUNNING_STATE_INACTIVE ? DUNNING_STATE_INACTIVE : DUNNING_STATE_ACTIVE))

#define GET_SUBSCRIPTION_STATE(value, mask) (value & mask) == SUBSCRIPTION_STATE_UNDEF ? SUBSCRIPTION_STATE_UNDEF : \
    ((value & mask) == SUBSCRIPTION_STATE_ACTIVE ? SUBSCRIPTION_STATE_ACTIVE : SUBSCRIPTION_STATE_DEACTIVE)

#define GET_BOX_TYPE(value, mask) (value & mask) == BOX_TYPE_UNDEF ? BOX_TYPE_UNDEF : \
    ((value & mask) == BOX_TYPE_ZAPPER ? BOX_TYPE_ZAPPER : BOX_TYPE_PVR)

#define READ_2_BYTES(array, index) \
    ((unsigned int)(array[index + 1]) | \
    ((unsigned int)(array[index]) << 8))

#define SIGN_BIT(x) (((x) >> 15) & 0x1)

#define INVALID_TIMER_ID (0xFFFFFFFF) 

/********************* structures *****************************/
typedef struct _PROFILE_HEADER
{
    UBYTE record_type;
    UBYTE schema;
    USHORT version;
}PROFILE_HEADER;

typedef struct _PROFILE_USER_DATA
{
    CS_PROFILE_STATE prf_state;
    CS_PROFILE_NODE_STATE node_state;
    CS_PROFILE_UPDATE_RESULT parse_result;
    BOOLEAN stb_attr_changed;
    BOOLEAN new_vers_pending;
    CS_PROFILE_DATA *head;
    CS_PROFILE_DATA *tail;
    USHORT num_prf_parsed;
    USHORT num_prf_compared; //only for dbg purpose
}PROFILE_USER_DATA;

CS_PROFILE_DATA * f_eval_curs_ptr;
#define GET_EVAL_CURSER_PTR() f_eval_curs_ptr

typedef struct _APPLICABLE_PROFILES
{
    USHORT completed_version;
    CS_PROFILE_ID_LIST ids;
}APPLICABLE_PROFILES;

typedef struct _PROFILE_TIMERS
{
    TIMEUTIL_TIMER stb_attr_update;
    ULONG pfprc_timer_hndl; /* continuation_pending, not the ID value, denotes ownership. */
    ULONG user_ref_id; /* Preserve across jobs; each registration advances this reference. */
}PROFILE_TIMERS;

typedef struct _PROFILE_BUFFER_INFO
{
    UBYTE *binary_data; /* Owned full-file allocation; parsers borrow a const view. */
    ULONG binary_data_size;
    ULONG bytes_read;
}PROFILE_BUFFER_INFO;

typedef struct _PROFILE_DATA
{
    PROFILE_HEADER header;
    USHORT num_profiles;
    CS_PROFILE_DATA *prf_list;
    BOOLEAN ready_to_use;
}PROFILE_DATA;

//move all these declaration to a new internal header file
typedef struct _PROFILE_CONTEXT
{
    PROFILE_DATA prf_master;     //cache
    PROFILE_DATA prf_current;   //candidate
    PROFILE_USER_DATA user_data;
    PROFILE_TIMERS timers;
    PROFILE_BUFFER_INFO buffer_info;
    CS_PROFILE_ID_LIST appl_ids_temp;
}PROFILE_CONTEXT;

/* Scratch storage only; logical groups do not share traversal state. */
typedef struct _PROFILE_OPPV_TABLE_DATA
{
    UBYTE oppv_data[256];
    ULONG oppv_data_size;
}PROFILE_OPPV_TABLE_DATA;

typedef enum _PROFILE_ELEMENT_TYPE
{
    PROFILE_ELEMENT_TYPE_PRF_DATA_LIST,
    PROFILE_ELEMENT_TYPE_PRF_ATTRIBUTE_DATA,
    PROFILE_ELEMENT_TYPE_BOUQUET_ID_LIST,
    PROFILE_ELEMENT_TYPE_ZIP_CODE_LIST,
    PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
    PROFILE_ELEMENT_TYPE_PLATFORM_LIST,
    PROFILE_ELEMENT_TYPE_PBIT_DATA,
    PROFILE_ELEMENT_TYPE_PBIT_POSITION_INFO,
    PROFILE_ELEMENT_TYPE_PBIT_VALUES
}PROFILE_ELEMENT_TYPE;

/************ Module state ***********************************/
static PROFILE_CONTEXT f_profile_context =
{
    {{0, 0, INVALID_PROFILE_VERSION}, 0, NULL, FALSE},
    {{0, 0, INVALID_PROFILE_VERSION}, 0, NULL, FALSE},
    {CS_PROFILE_STATE_IDLE, CS_PROFILE_NODE_STATE_IDLE, CS_PROFILE_UPDATE_REJECTED,
        FALSE, FALSE, NULL, NULL, 0, 0},
    {{0, NULL, NULL}, INVALID_TIMER_ID, 0},
    {NULL, 0, 0},
    {0}
};

#define CSPROFILE_GET_CONTEXT() (&f_profile_context)
static CS_STB_ATTRIBUTE_INFO f_stb_attributes = {0};
#define GET_STB_ATTRIBUTES_INFO() (&f_stb_attributes)
APPLICABLE_PROFILES f_applicable_profiles = {INVALID_PROFILE_VERSION, {0}};
#define GET_APPLICABLE_PROFILES() (&f_applicable_profiles)
PROFILE_OPPV_TABLE_DATA vg_tbl = {0};

/***************************static function declarations ***********************/
static STATUS CompareAndPopulateApplicableProfiles(BOOLEAN *completed);
static STATUS ParseProfileHeader(void);
static STATUS ParseProfiletAttributes(_out_ CS_PROFILE_DATA *profile);
static STATUS RejectDuplicateProfileAttribute(UBYTE attribute_type);
static STATUS ParseProfileIdAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseBouquetIdAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseZipCodeAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseCAServiceIdAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseCAServiceIdAndAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParsePlatformTypeAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseOtherAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParsePersonalBitAttribute(CS_PROFILE_DATA *profile);
static BOOLEAN ContainsOPPVService(const CA_SERVICE_DATA *services, UBYTE count);
static BOOLEAN CompareAttributes(_in_ CS_PROFILE_ATTRIBUTE_DATA *attribute);
static BOOLEAN CompareBouquetIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute);
static BOOLEAN CompareZipCodeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute);
static BOOLEAN ComparePersonalBitAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute, UBYTE attribute_type);
static BOOLEAN CompareCAServiceIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute);
static BOOLEAN CompareCAServiceIdAndAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute);
static BOOLEAN ComparePlatformTypeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute);
static BOOLEAN CompareOtherAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute);
static void GetBoxResolution(_out_ UBYTE *box_resolution);
static void GetBoxType(_out_ UBYTE *box_type);
static STATUS GetSTBIdentity(_out_ USHORT *stb_identity);
static STATUS GetBoxDunningState(_out_ UBYTE *dunning_state);
static STATUS PopulateStbAttributeInfo(void);
static STATUS GetSubscriptionState(UBYTE *subscription_state);
static STATUS GetCAPersonalBitStatus(_in_ UBYTE region_block_index ,
    _in_ USHORT region_bit_location, _out_ BOOLEAN *bit_set, _out_ BOOLEAN *value_valid);
static BOOLEAN MatchZipCode(const UBYTE *str, const UBYTE *pattern);
static STATUS GetAreaAndRelativeBitFromAbsoluteBit(_in_ USHORT abs_num, 
    _out_ UBYTE *area, _out_ USHORT *rel_bit);
static BOOLEAN HandleOtherAttributeUpdate(BOOLEAN update_snapshot);
static STATUS ReleaseProfileData(CS_PROFILE_DATA **list);
static STATUS PauseProfileProcessing(void);
static STATUS PauseProfileTimeoutProc(TAG user_data);
static STATUS ProcessProfileBinaryData(void);
static void AttributeUpdateTimer(void);
static STATUS AttributeUpdateTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);
static STATUS StoreApplicableProfiles(void);
static STATUS ParseProfileNodes(void);
static STATUS AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE type,USHORT num_elements, void **ptr);
static STATUS DeAllocateMemoryForProfileElements(void **ptr);

/***********************Interface implemenation ***************************/

/* Called from CSHandleMHCModuleAcquire() on profile.bin version update &
    card inserted */
STATUS CSPROFILE_ProcessAcquiredProfileData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("CSPROFILE_GenerateProfileIdList"));
    EPGE_DBG(("CSPROFILE_ProcessAcquiredProfileData: state=%d", pprf_ctx->user_data.prf_state));

    PRINT_START_TIMESTAMP(__func__);

    if ((CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.prf_state) &&
        (NULL == pprf_ctx->buffer_info.binary_data) &&
        (NULL == pprf_ctx->prf_current.prf_list))
    {
        pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_REJECTED;
        pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ACQ_COMPLETED;
        status = ProcessProfileBinaryData();
    }
    else
    {
        status = NOT_OK;
        EPGE_ERROR_DBG(("CSPROFILE_ProcessAcquiredProfileData: not ready, "
                        "state=%d input_held=%d candidate_held=%d",
                        pprf_ctx->user_data.prf_state,
                        (NULL != pprf_ctx->buffer_info.binary_data),
                        (NULL != pprf_ctx->prf_current.prf_list)));
    }

    PRINT_END_TIMESTAMP(__func__);
    EPGE_DBG(("CSPROFILE_GenerateProfileIdList: Exit"));
    EPGE_EXIT_DBG(("CSPROFILE_GenerateProfileIdList"));

    return status;
}

BOOLEAN CSPROFILE_IsProcessing(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();

    return ((CS_PROFILE_STATE_IDLE != context->user_data.prf_state) &&
           (CS_PROFILE_STATE_ALL_DONE != context->user_data.prf_state)&&
           (CS_PROFILE_STATE_ABORTED != context->user_data.prf_state));
}

STATUS CSPROFILE_UpdateNewVersion(void)
{
    CSPROFILE_GET_CONTEXT()->user_data.new_vers_pending = TRUE;
    return OK;
}

/* Called on Bootup (NIT & TDT Acquired). Will be called once only. */
void CSPROFILE_LoadApplicableProfileList(void)
{
    APPLICABLE_PROFILES *applicable = GET_APPLICABLE_PROFILES();
    STATUS status = NOT_OK;
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};

    EPGE_ENTRY_DBG(("CSPROFILE_LoadApplicableProfileList"));
    status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);
    if ((OK == status) && (channel_seg_info.profiles_count <= EPGE_NV_MAX_CS_APPLICABLE_PROFILES))
    {
        applicable->completed_version = channel_seg_info.profile_version;
        applicable->ids.num_profiles = channel_seg_info.profiles_count;
        memcpy_s(applicable->ids.profile_ids, EPGE_NV_MAX_CS_APPLICABLE_PROFILES,
            channel_seg_info.profile_ids_list, channel_seg_info.profiles_count);
        EPGE_DBG(("CSPROFILE_LoadApplicableProfileList: num_profiles = %d",applicable->ids.num_profiles));
    }
    EPGE_EXIT_DBG(("CSPROFILE_LoadApplicableProfileList"));
}

/* Called on STB attribute updates from other Modules (VG, caservicemapping) */
void CSPROFILE_HandleStbAttributeUpdate(_in_ CS_PROFILE_ATTRIBUTE changed_attribute)
{
    const APPLICABLE_PROFILES *applicable = GET_APPLICABLE_PROFILES();
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    BOOLEAN update_flag = FALSE;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = {0};
    USHORT bouquet_id = 0;
    UBYTE card_status = CA_CARD_REMOVED;
    int32_t memdiff = 0;
    BOOLEAN busy = CSPROFILE_IsProcessing();
    STATUS status = OK;

    EPGE_ENTRY_DBG(("CSPROFILE_HandleStbAttributeUpdate"));
    EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: changed_attribute = %d",changed_attribute));

    status = ENGAPIVideoguardGetCardStatus(&card_status);
    if (OK != status)
    {
        EPGE_ERROR_DBG(("CSPROFILE_HandleStbAttributeUpdate: card status unavailable, status=%d", status));
        return;
    }

    if ((CA_CARD_READY == card_status) &&
        ((INVALID_PROFILE_VERSION != applicable->completed_version) ||
         ((NULL != pprf_ctx->prf_master.prf_list) && (0 != pprf_ctx->prf_master.num_profiles)) || busy))
    {
        switch(changed_attribute)
        {
            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                if ((OK == ENGAPIVideoguardGetBouquetID(&bouquet_id)) &&
                    (bouquet_id != pstb_attr->bouquet_id))
                {
                    if (!busy)
                    {
                        pstb_attr->bouquet_id = bouquet_id;
                    }
                    update_flag = TRUE;
                }
                break;

            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                if (OK == ENGAPIVideoguardGetZipCode(zip_code))
                {
#ifdef SAFEC_LIB_SUPPORT
                    if (EOK != memcmp_s(zip_code, sizeof(zip_code), pstb_attr->zip_code,
                        MAX_ZIPCODE_STRING_LENGTH, &memdiff))
                    {
                        EPGE_ERROR_DBG(("CSPROFILE_HandleStbAttributeUpdate: ZIP comparison failed"));
                        break;
                    }
#else
                    memdiff = memcmp(zip_code, pstb_attr->zip_code, MAX_ZIPCODE_STRING_LENGTH);
#endif
                    if (0 != memdiff)
                    {
                        if (!busy)
                        {
                            memcpy_s(pstb_attr->zip_code, (rsize_t)MAX_ZIPCODE_STRING_LENGTH,
                                zip_code, (rsize_t)MAX_ZIPCODE_STRING_LENGTH);
                        }
                        update_flag = TRUE;
                    }
                }
                break;

            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR: /*same case is applicable for any personal bit update*/
                update_flag = TRUE;
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                update_flag = TRUE;
                break;

            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE: /*Nothing to handle as this attribute will not change*/
                break;

            case CS_PROFILE_ATTRIBUTE_OTHER: /* handle only dunning and deactivated, remaining will not change */
                update_flag = HandleOtherAttributeUpdate(!busy);
                break;
            default:
                EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: unhandled type"));
        }

        if (update_flag)
        {
            pprf_ctx->user_data.stb_attr_changed = TRUE;

            if (!busy)
            {
                AttributeUpdateTimer();
            }
        }

    }
    EPGE_EXIT_DBG(("CSPROFILE_HandleStbAttributeUpdate"));
}

static BOOLEAN HasPendingCachedAttributeUpdate(const PROFILE_CONTEXT *context)
{
    return (context->user_data.stb_attr_changed &&
            (NULL != context->prf_master.prf_list) &&
            (0 != context->prf_master.num_profiles));
}

/* Called on Event AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT after VG attribute updates & wait time complete */
void CSPROFILE_HandleAttributeUpdate(void *payload)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    EPGE_ENTRY_DBG(("CSPROFILE_HandleAttributeUpdate"));

    if (HasPendingCachedAttributeUpdate(pprf_ctx))
    {
        if (CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.prf_state)
        {
            STATUS status;
            pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_POP_STB_ATTRIBUTES;
            status = ProcessProfileBinaryData();
            if (OK != status)
            {
                EPGE_ERROR_DBG(("CSPROFILE_HandleAttributeUpdate: processing failed, status=%d",
                    status));
            }
        }
        else if (CSPROFILE_IsProcessing())
        {
            AttributeUpdateTimer();
        }
    }

    EPGE_EXIT_DBG(("CSPROFILE_HandleAttributeUpdate"));
}

STATUS CSPROFILE_GetApplicableProfiles(_out_ CS_PROFILE_ID_LIST *list)
{
    const APPLICABLE_PROFILES *applicable = GET_APPLICABLE_PROFILES();
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("CSPROFILE_GetApplicableProfiles"));

    if (NULL == list)
    {
        EPGE_DBG(("CSPROFILE_GetApplicableProfiles: list is NULL"));
        return ERROR;
    }

    if(INVALID_PROFILE_VERSION != applicable->completed_version)
    {
        if (applicable->ids.num_profiles <= EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
        {
            list->num_profiles = applicable->ids.num_profiles;
            memcpy_s(list->profile_ids, sizeof(list->profile_ids),
                applicable->ids.profile_ids, applicable->ids.num_profiles);
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("CSPROFILE_GetApplicableProfiles: num_profiles exceeds buffer capacity [max=%d]", EPGE_NV_MAX_CS_APPLICABLE_PROFILES));
        }
    }
    EPGE_DBG(("CSPROFILE_GetApplicableProfiles: status = %d",status));
    EPGE_EXIT_DBG(("CSPROFILE_GetApplicableProfiles"));
    return status;
}

STATUS CSPROFILE_GetProfileFileInfo(_out_ USHORT *version,
    _out_ UBYTE *file_name)
{
    const APPLICABLE_PROFILES *applicable = GET_APPLICABLE_PROFILES();
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;
    UBYTE profile_file[] = PROFILE_BINARY_FILE;

    EPGE_ENTRY_DBG(("CSPROFILE_GetProfileFileInfo"));
    if ((NULL != version) && (NULL != file_name))
    {
        *version = 0xFFFF;
        EPGE_DBG(("CSPROFILE_GetProfileFileInfo: num_profiles = %d",applicable->ids.num_profiles));
        if(applicable->completed_version != INVALID_PROFILE_VERSION) // AP data available
        {
            *version = applicable->completed_version;
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, profile_file);
        }
        else if (NULL != pprf_ctx->prf_master.prf_list)
        {
            // AP data not available. If profile file available in FFS return file name. No version data 
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, profile_file);
        }
        else
        {
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, "NA");
        }
    }
    else
    {
        status = NOT_OK;
    }
    EPGE_DBG(("CSPROFILE_GetProfileFileInfo: status = %d, version = %d",status, (NULL != version) ? *version : 0xFFFF));
    EPGE_EXIT_DBG(("CSPROFILE_GetProfileFileInfo"));
    return status;
}

void CSPROFILE_HandleCardStatus(UBYTE card_status)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    EPGE_ENTRY_DBG(("CSPROFILE_HandleCardStatus"));

    if (CA_CARD_READY == card_status)
    {
        pprf_ctx->user_data.stb_attr_changed = TRUE;
        if (CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.prf_state)
        {
            CSPROFILE_HandleAttributeUpdate(NULL);
        }
    }

    EPGE_EXIT_DBG(("CSPROFILE_HandleCardStatus"));
}

/*********************** static function implementation *******************/

static STATUS AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE type,
    USHORT num_elements, void **ptr)
{
    ULONG element_size = 0;
    STATUS status = ERROR;

    if ((NULL != ptr) && (0 != num_elements))
    {
        switch (type)
        {
            case PROFILE_ELEMENT_TYPE_PRF_DATA_LIST:
                element_size = sizeof(CS_PROFILE_DATA);
                break;

            case PROFILE_ELEMENT_TYPE_PRF_ATTRIBUTE_DATA:
                element_size = sizeof(CS_PROFILE_ATTRIBUTE_DATA);
                break;

            case PROFILE_ELEMENT_TYPE_BOUQUET_ID_LIST:
            /* fall through here is intensional */
            case PROFILE_ELEMENT_TYPE_PBIT_VALUES:
                element_size = sizeof(USHORT);
                break;

            case PROFILE_ELEMENT_TYPE_ZIP_CODE_LIST:
                element_size = sizeof(UBYTE) * MAX_ZIPCODE_LENGTH;
                break;

            case PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST:
                element_size = sizeof(CA_SERVICE_DATA);
                break;

            case PROFILE_ELEMENT_TYPE_PLATFORM_LIST:
                element_size = sizeof(UBYTE) * MAX_PLATFORM_TYPE_LENGTH;
                break;

            case PROFILE_ELEMENT_TYPE_PBIT_DATA:
                element_size = sizeof(PERSONAL_BIT_DATA);
                break;

            case PROFILE_ELEMENT_TYPE_PBIT_POSITION_INFO:
                element_size = sizeof(PBIT_POSITION_INFO);
                break;

            default:
                EPGE_ERROR_DBG(("AllocateMemoryForProfileElements: invalid type=%d", (int)type));
                return NOT_OK;
        }

        status = APPBASE_Malloc(num_elements * element_size, ptr);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("AllocateMemoryForProfileElements: allocation failed, type=%d count=%u status=%d",
                (int)type, num_elements, status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AllocateMemoryForProfileElements: invalid output/count, type=%d count=%u",
            (int)type, num_elements));
    }
    return status;
}

static STATUS DeAllocateMemoryForProfileElements(void **ptr)
{
    STATUS status = OK;

    if (NULL == ptr)
    {
        EPGE_ERROR_DBG(("DeAllocateMemoryForProfileElements: output pointer is NULL"));
        return NOT_OK;
    }
    if (NULL != *ptr)
    {
        status = APPBASE_Free(ptr);
        if (OK == status)
        {
            *ptr = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("DeAllocateMemoryForProfileElements: free failed, status=%d", status));
        }
    }
    return status;
}


static STATUS ReleaseProfileDataMemory(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_HEADER empty_header = {0,0,INVALID_PROFILE_VERSION};
    STATUS status = OK;

    /* first release the memory allocated for binary data buffer by the APPBASE_Malloc from LOAD_PROFILE_DATA_FROM_RAM */
    if(NULL != pprf_ctx->buffer_info.binary_data)
    {
        status = APPBASE_Free((void**)&pprf_ctx->buffer_info.binary_data);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ReleaseProfileDataMemory: binary free failed, status=%d", status));
        }
    }

    /* now release the memory holded by data structure */
    if (OK == status)
    {
        pprf_ctx->buffer_info.binary_data_size = 0;
        pprf_ctx->buffer_info.bytes_read = 0;
        if (NULL != pprf_ctx->prf_current.prf_list)
        {
            status = ReleaseProfileData(&pprf_ctx->prf_current.prf_list);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("ReleaseProfileData: free failed, status=%d", status));
            }
        }
    }

    if (OK == status)
    {
        pprf_ctx->prf_current.header = empty_header;
        pprf_ctx->prf_current.num_profiles = 0;
        pprf_ctx->user_data.num_prf_parsed = 0;
        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_IDLE;
        pprf_ctx->user_data.head = NULL;
        pprf_ctx->user_data.tail = NULL;
    }

    return status;
}


static STATUS ValidateProfileHeader(BOOLEAN *is_changed)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_DATA *cur_prf = &pprf_ctx->prf_current;
    PROFILE_DATA *prev_prf = &pprf_ctx->prf_master;
    STATUS status = ERROR;

    if (NULL != is_changed)
    {
        *is_changed = FALSE;
        if (INVALID_PROFILE_VERSION == cur_prf->header.version)
        {
            EPGE_ERROR_DBG(("ValidateProfileHeader: received reserved version 0xFFFF"));
            status = NOT_OK;
        }
        else if (APPLICABLE_PROFILE(cur_prf->header.record_type, cur_prf->header.schema))
        {
            if (cur_prf->header.version != prev_prf->header.version)
            {
                *is_changed = TRUE;
                EPGE_DBG(("ValidateProfileHeader: new version profile received"));
            }
            status = OK;
        }
        else
        {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ValidateProfileHeader: invalid record type/schema"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ValidateProfileHeader: unchanged output is NULL"));
    }

    return status;
}

static STATUS ParseProfileNodes(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_DATA *prf_current = &pprf_ctx->prf_current;
    CS_PROFILE_DATA *profile = NULL;
    STATUS status = ERROR;

    do
    {
        status = AllocateMemoryForProfileElements(
            PROFILE_ELEMENT_TYPE_PRF_DATA_LIST,
            1,
            ((void **)&profile));

        if (OK != status)
        {
            break;
        }

        memset_s(profile, sizeof(*profile), 0, sizeof(*profile));
        if (NULL == pprf_ctx->user_data.tail)
        {
            prf_current->prf_list = profile;
            pprf_ctx->user_data.head = profile;
        }
        else
        {
            pprf_ctx->user_data.tail->next = profile; //check whether this assignment right??
        }

        pprf_ctx->user_data.tail = profile;
        status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PRF_ATTRIBUTE_DATA,
            1, (void **)&profile->prf_attr);
        if (OK != status)
        {
            break;
        }
        memset_s(profile->prf_attr, sizeof(*profile->prf_attr),
            0, sizeof(*profile->prf_attr));

        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_ATTRIBUTE_PARSING;
        /* The existing parser consumes entry counts and all attributes once. */
        status = ParseProfiletAttributes(profile);
        if (OK != status)
        {
            break;
        }
        pprf_ctx->user_data.num_prf_parsed++;
        if(pprf_ctx->user_data.num_prf_parsed == prf_current->num_profiles)
        {
            pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_ALL_NODE_DONE;
        }
    }while(FALSE);

    if (OK != status)
    {
        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_ATTRIBUTE_ERROR;
    }
    return status;
}

static STATUS CommitParsedProfileData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    CS_PROFILE_DATA *previous = pprf_ctx->prf_master.prf_list;
    PROFILE_BUFFER_INFO *buffer = &pprf_ctx->buffer_info;
    STATUS status = ERROR;

    if (buffer->bytes_read == buffer->binary_data_size)
    {
        f_eval_curs_ptr = NULL;
        pprf_ctx->prf_master.prf_list = pprf_ctx->prf_current.prf_list;
        pprf_ctx->prf_master.num_profiles = pprf_ctx->prf_current.num_profiles;
        pprf_ctx->prf_master.header = pprf_ctx->prf_current.header;
        pprf_ctx->prf_master.ready_to_use = TRUE;

        /* Retired definitions remain cleanup-owned if releasing them fails. */
        pprf_ctx->prf_current.prf_list = previous;
        pprf_ctx->user_data.head = NULL;
        pprf_ctx->user_data.tail = NULL;
        status = OK;
        EPGE_DBG(("CommitParsedProfileData: parsed successfully: offset=%lu file_size=%lu profile_count=%u",
                    buffer->bytes_read, buffer->binary_data_size, pprf_ctx->prf_current.num_profiles));
    }
    else
    {
        EPGE_ERROR_DBG(("CommitParsedProfileData: unexpected trailing profile data: offset=%lu file_size=%lu profile_count=%u",
            buffer->bytes_read, buffer->binary_data_size, pprf_ctx->prf_current.num_profiles));
    }
    return status;
}

static STATUS InitializeProfileCompare(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = ERROR;

    if ((NULL != pprf_ctx->prf_master.prf_list) 
            && (0 != pprf_ctx->prf_master.num_profiles))
    {
        memset_s(&pprf_ctx->appl_ids_temp, sizeof(pprf_ctx->appl_ids_temp),
            0, sizeof(pprf_ctx->appl_ids_temp));

        pprf_ctx->user_data.num_prf_compared = 0;
        f_eval_curs_ptr = pprf_ctx->prf_master.prf_list; //change to GET/SET function macro
        //pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS;
        status = OK;
    }

    return status;
}

static STATUS CompareAndPopulateApplicableProfiles(BOOLEAN *completed)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    CS_PROFILE_DATA *profile = f_eval_curs_ptr; //change to GET_EVAL_CURSER();
    STATUS status = ERROR;

    if (NULL == completed)
    {
        EPGE_ERROR_DBG(("CompareAndPopulateApplicableProfiles: completed is NULL"));
    }
    else
    {
        *completed = FALSE;

        if (pprf_ctx->appl_ids_temp.num_profiles > EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
        {
            EPGE_ERROR_DBG(("CompareAndPopulateApplicableProfiles: invalid applicable ID count"));
        }
        else if (pprf_ctx->appl_ids_temp.num_profiles == EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
        {
            *completed = TRUE;
            status = OK;
        }
        else if ((NULL != profile) && (NULL != profile->prf_attr))
        {
            if (CompareAttributes(profile->prf_attr))
            {
                pprf_ctx->appl_ids_temp.profile_ids[pprf_ctx->appl_ids_temp.num_profiles] =
                    profile->prf_attr->profile_id;
                pprf_ctx->appl_ids_temp.num_profiles++;
            }

            pprf_ctx->user_data.num_prf_compared++;
            f_eval_curs_ptr = profile->next;
            status = OK;

            if((pprf_ctx->appl_ids_temp.num_profiles == EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
                || (pprf_ctx->user_data.num_prf_compared == pprf_ctx->prf_master.num_profiles)
                || (NULL == f_eval_curs_ptr))
            {
                *completed = TRUE;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CompareAndPopulateApplicableProfiles: missing Profile or attributes"));
        }
    }

    return status;
}

static STATUS CopyApplProfilesToMaster(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    APPLICABLE_PROFILES *appl_master = GET_APPLICABLE_PROFILES();

    appl_master->ids = pprf_ctx->appl_ids_temp;
    appl_master->completed_version = pprf_ctx->prf_master.header.version;

    /* compare result copied successfully, reset the user data flags for next cycle */
    pprf_ctx->user_data.num_prf_compared = 0;
    f_eval_curs_ptr = NULL; //change to UPDATE_EVAL_CURSER()
    return OK;
}

static STATUS PauseProfileProcessing(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status;

    if (!CSPROFILE_IsProcessing())
    {
        status = NOT_OK;
        EPGE_ERROR_DBG(("PauseProfileProcessing: unexpected state=%d",
                        pprf_ctx->user_data.prf_state));
    }
    else if (INVALID_TIMER_ID != pprf_ctx->timers.pfprc_timer_hndl)
    {
        /* Already scheduled: keep the existing timer and callback token. */
        status = OK;
    }
    else
    {
        pprf_ctx->timers.user_ref_id++;
        if (0 == pprf_ctx->timers.user_ref_id)
        {
            pprf_ctx->timers.user_ref_id++;
        }

        status = TIMERUTIL_StartTimer(&pprf_ctx->timers.pfprc_timer_hndl,
            CS_PROFILE_PAUSE_DELAY, PauseProfileTimeoutProc,
            (TAG)(uintptr_t)pprf_ctx->timers.user_ref_id);

        if (OK != status)
        {
            EPGE_ERROR_DBG(("PauseProfileProcessing: StartTimer failed, status=%d",
                            status));
        }
    }

    return status;
}

static STATUS PauseProfileTimeoutProc(TAG user_data)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();

    if (((ULONG)(uintptr_t)user_data) == pprf_ctx->timers.user_ref_id)
    {
        EPGE_DBG(("PauseProfileTimeoutProc: call back received"));
        pprf_ctx->timers.pfprc_timer_hndl = INVALID_TIMER_ID;
        ProcessProfileBinaryData();
    }
    else
    {
        EPGE_DBG(("PauseProfileTimeoutProc: ERROR call back received"));
    }

    return OK;
}

static STATUS ProcessProfileBinaryData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_BUFFER_INFO *buf_info = &pprf_ctx->buffer_info;
    STATUS status = ERROR;
    BOOLEAN is_changed = FALSE;
    BOOLEAN is_all_compared =FALSE;

    EPGE_DBG(("ProcessProfileBinaryData: state=%d parsed=%u compared=%u",
        pprf_ctx->user_data.prf_state, pprf_ctx->user_data.num_prf_parsed,
        pprf_ctx->user_data.num_prf_compared));

    switch (pprf_ctx->user_data.prf_state)
    {
        case CS_PROFILE_STATE_ACQ_COMPLETED:
            status = LOAD_PROFILE_DATA_FROM_RAM(&pprf_ctx->buffer_info.binary_data,
                        &pprf_ctx->buffer_info.binary_data_size);

            if((OK == status) && (0 != pprf_ctx->buffer_info.binary_data_size)
                    && (NULL != pprf_ctx->buffer_info.binary_data))
            {
                pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_HEADER_PARSING;
            }
            else
            {
                if (OK == status)
                {
                    EPGE_ERROR_DBG(("ProcessProfileBinaryData: load returned OK with NULL buffer or zero size"));
                    status = NOT_OK;
                }
                pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
            }
            break;

        case CS_PROFILE_STATE_HEADER_PARSING:

            status = ParseProfileHeader();
            if(status == OK)
            {
                status = ValidateProfileHeader(&is_changed);
                if ((OK == status) && is_changed)
                {

                    pprf_ctx->prf_current.num_profiles = buf_info->binary_data[buf_info->bytes_read++];

                    EPGE_DBG(("CS_PROFILE_STATE_HEADER_PARSING: num_prf = %d, offset = %d"
                                         ,pprf_ctx->prf_current.num_profiles
                                         ,buf_info->bytes_read));

                    if ((0 != pprf_ctx->prf_current.num_profiles) && (pprf_ctx->prf_current.num_profiles <= CS_MAX_NUM_PROFILE_SUPPORTED))
                    {
                        pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_PRF_NODE_PARSING;
                    }
                    else
                    {
                        status = NOT_OK;
                        pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
                        EPGE_ERROR_DBG(("CS_PROFILE_STATE_HEADER_PARSING: invalid profile count=%u", pprf_ctx->prf_current.num_profiles));
                    }
                }
                else if (OK == status)
                {
                    pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_UNCHANGED;
                }
                else
                {
                    pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("CS_PROFILE_STATE_HEADER_PARSING: truncated header or missing profile count"));
                status = NOT_OK;
                pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
            }
            break;

        case CS_PROFILE_STATE_PRF_NODE_PARSING:

            pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_NEW_NODE;

            status = ParseProfileNodes();

            if ((OK == status) 
                && (pprf_ctx->user_data.num_prf_parsed == pprf_ctx->prf_current.num_profiles))
            {
                status = CommitParsedProfileData();
                if (OK == status)
                {
                    /* parsing completed, so release all the memory used for parsing */
                    status = ReleaseProfileDataMemory();
                    if (OK == status)
                    {
                        pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_POP_STB_ATTRIBUTES;
                    }
                }
            }

            if(OK != status)
            {
                pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
            }
            break;

        case CS_PROFILE_STATE_POP_STB_ATTRIBUTES:

            /* Requests before this snapshot are covered by this fresh pass. */
            pprf_ctx->user_data.stb_attr_changed = FALSE;
            if (TIMEUTIL_IsTimerRunning(&pprf_ctx->timers.stb_attr_update))
            {
                status = TIMEUTIL_ClearTimer(&pprf_ctx->timers.stb_attr_update);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("ProcessProfileBinaryData: attribute timer cancellation failed, status=%d", status));
                }
            }
            status = PopulateStbAttributeInfo();

            if (OK == status)
            {
                status = InitializeProfileCompare();
                if (OK == status)
                {
                    pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_COMPARE_ATTRIBUTES;
                }
                else
                {
                    pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
                }
            }
            else
            {
                pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
            }
            break;

        case CS_PROFILE_STATE_COMPARE_ATTRIBUTES:

            status = CompareAndPopulateApplicableProfiles(&is_all_compared);
            if (OK == status)
            {
                if(is_all_compared)
                {
                    status = CopyApplProfilesToMaster();
                    if (OK == status)
                    {
                        pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_STORE_APPL_PROFILES;
                    } /* else not required */
                }
            }
            else
            {
                pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
            }

            break;

        case CS_PROFILE_STATE_STORE_APPL_PROFILES:
            status = StoreApplicableProfiles();
            if (OK != status)
            {
                EPGE_ERROR_DBG(("ProcessProfileBinaryData: applicable profiles "
                                "not persisted, continuing to promo, status=%d", status));
            }
            pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_PARSE_PROMO_TEXT;
            status = OK;
            break;

        case CS_PROFILE_STATE_PARSE_PROMO_TEXT:
            CSCAMPAIGN_ParsePromoBlockAndPopulateData();
            status = OK;
            pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ALL_DONE;
            break;

        default:
            EPGE_ERROR_DBG(("ProcessProfileBinaryData: invalid processing state"));
            status = NOT_OK;
            break;
    }

    if ((OK == status) && CSPROFILE_IsProcessing() &&
        !((CS_PROFILE_STATE_HEADER_PARSING == pprf_ctx->user_data.prf_state) &&
          (CS_PROFILE_UPDATE_UNCHANGED == pprf_ctx->user_data.parse_result)))
    {
        status = PauseProfileProcessing();
        if (OK != status)
        {
            if ((CS_PROFILE_STATE_POP_STB_ATTRIBUTES == pprf_ctx->user_data.prf_state) ||
                (CS_PROFILE_STATE_COMPARE_ATTRIBUTES == pprf_ctx->user_data.prf_state))
            {
                /* Accepted definitions still need a complete evaluation. */
                pprf_ctx->user_data.stb_attr_changed = TRUE;
            }
            pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
        }
    }

    if ((CS_PROFILE_STATE_ABORTED == pprf_ctx->user_data.prf_state) ||
    ((CS_PROFILE_STATE_HEADER_PARSING == pprf_ctx->user_data.prf_state) &&
     (CS_PROFILE_UPDATE_UNCHANGED == pprf_ctx->user_data.parse_result)))
    {
        if (OK == ReleaseProfileDataMemory())
        {
            pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_IDLE;
        }
        else
        {
            EPGE_ERROR_DBG(("ProcessProfileBinaryData: cleanup failed "));
            pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_ABORTED;
            pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_REJECTED;
            if (OK == status)
            {
                status = NOT_OK;
            }
        }
    }

    if((OK == status) && (CS_PROFILE_STATE_ALL_DONE == pprf_ctx->user_data.prf_state))
    {
        pprf_ctx->user_data.prf_state = CS_PROFILE_STATE_IDLE;
    }

    if (CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.prf_state)
    {
        if (pprf_ctx->user_data.new_vers_pending)
        {
            pprf_ctx->user_data.new_vers_pending = FALSE;
            CSACQUISITION_TriggerProfileModuleCollection();
        }
        else if (HasPendingCachedAttributeUpdate(pprf_ctx))
        {
            AttributeUpdateTimer();
        }
    }

    return status;
}

static BOOLEAN CompareBouquetIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *strm_attr)
{
    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    BOOLEAN matched = TRUE;
    USHORT index = 0;

    do
    {
        EPGE_DBG(("CompareBouquetIdAttribute num_bouquet_ids = %d",strm_attr->num_bouquet_ids));
        if (strm_attr->num_bouquet_ids != 0)
        {
            if (NULL == strm_attr->bouquet_id_list)
            {
                matched = FALSE;
                break;
            }
            for (index = 0; index < strm_attr->num_bouquet_ids; index++)
            {
                if (strm_attr->bouquet_id_list[index] == pstb_attr->bouquet_id)
                {
                    break;
                }
            }
            if (index == strm_attr->num_bouquet_ids) /* no match */
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareBouquetIdAttribute CS_PROFILE_ATTRIBUTE_BOUQUET_ID matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN CompareZipCodeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *strm_attr)
{
    const CS_STB_ATTRIBUTE_INFO *stb_attr = GET_STB_ATTRIBUTES_INFO();
    BOOLEAN matched = TRUE;
    USHORT index = 0;

    do
    {
        EPGE_DBG(("CompareZipCodeAttribute num_zip_codes = %d",strm_attr->num_zip_codes));
        if (strm_attr->num_zip_codes != 0)
        {
            if(NULL == strm_attr->zip_code_list)
            {
                matched = FALSE;
                break;
            }
            for (index = 0; index < strm_attr->num_zip_codes; index++)
            {
                /*Ignore first two bytes of zip code, as we should not consider
                  first two char which represents state like KA560061 */
                if(TRUE == MatchZipCode(strm_attr->zip_code_list[index], &stb_attr->zip_code[2]))
                {
                    break;
                }
            }
            if (index == strm_attr->num_zip_codes) // no match
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareZipCodeAttribute CS_PROFILE_ATTRIBUTE_ZIP_CODE matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN ComparePersonalBitAttribute(
    const CS_PROFILE_ATTRIBUTE_DATA *strm_attr, UBYTE attribute_type)
{
    STATUS status = OK;
    UBYTE group_index = 0;
    USHORT bit_cnt = 0;
    UBYTE region_block_index = CARD_PERSONAL_AREA_A;
    UBYTE sign = 0;
    USHORT personal_bit = 0;
    BOOLEAN personal_bit_set = FALSE;
    BOOLEAN matched = FALSE;
    BOOLEAN value_valid = FALSE;
    BOOLEAN and_group =
        (CS_PROFILE_ATTRIBUTE_BITNUMBERAND == attribute_type);
    const char *failure_stage = NULL;
    const PBIT_POSITION_INFO *row = NULL;

    if (NULL == strm_attr->pbit_data)
    {
        return FALSE;
    }
    for (group_index = 0; group_index < strm_attr->num_pbit_data;
         group_index++)
    {
        if (attribute_type == strm_attr->pbit_data[group_index].bit_number_type)
        {
            row = strm_attr->pbit_data[group_index].pbit_info_list;
            break;
        }
    }
    for (; NULL != row; row = row->next)
    {
        matched = and_group; /* Empty AND is true; empty OR is false. */
        if ((row->num_items > 0) && (NULL == row->bit_posi_values))
        {
            return FALSE;
        }
        for (bit_cnt = 0; bit_cnt < row->num_items; bit_cnt++)
        {
            personal_bit_set = FALSE;
            value_valid = FALSE;
            failure_stage = "mapping";
            sign = SIGN_BIT(row->bit_posi_values[bit_cnt]);
            status = GetAreaAndRelativeBitFromAbsoluteBit(row->bit_posi_values[bit_cnt],
                &region_block_index, &personal_bit);
            if (OK == status)
            {
                failure_stage = "read";
                status = GetCAPersonalBitStatus(region_block_index,
                    personal_bit, &personal_bit_set, &value_valid);
            }
            matched = ((OK == status) && (TRUE == value_valid))&&
                (((POSITIVE_SIGN == sign) && (TRUE == personal_bit_set)) ||
                 ((NEGATIVE_SIGN == sign) && (FALSE == personal_bit_set)));
            if (FALSE == matched)
            {
                EPGE_DBG(("PersonalBitFailure: profile=%u type=%s bit=%u expected=%u actual=%d status=%d reason=%s",
                    strm_attr->profile_id, and_group ? "AND" : "OR",
                    row->bit_posi_values[bit_cnt] & 0x7FFF,
                    (POSITIVE_SIGN == sign) ? 1 : 0,
                    value_valid ? (int)personal_bit_set : -1, status,
                    (OK != status) ? failure_stage :
                    (value_valid ? "mismatch" : "no-data")));
            }
            if ((and_group && !matched) || (!and_group && matched))
            {
                break;
            }
        }
        if (and_group)
        {
            if (matched)
            {
                return TRUE; /* AND rows are alternatives. */
            }
        }
        else if (!matched)
        {
            return FALSE; /* Every received OR row is a constraint. */
        }
    }
    return matched;
}

static BOOLEAN CompareCAServiceIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *strm_attr)
{
    STATUS status = OK;
    BOOLEAN is_ca_service_id_authorized = FALSE;
    BOOLEAN ca_service_id_found = FALSE;
    BOOLEAN matched = TRUE;
    USHORT index = 0;
    USHORT slot = 0;
    ULONG ca_service_id = 0;

    do
    {
        /*Check if any one of the ca service id match the condition (authorized or not authorized)
        Ex: caServiceId : [20012,-20013] -> caServiceID 20012 is authorized OR caServiceID 20013 is not authorized*/
        if (strm_attr->num_ca_service_Ids > 0)
        {
            if (NULL == strm_attr->ca_service_ids)
            {
                matched = FALSE;
                break;
            }
            EPGE_DBG(("CompareCAServiceIdAttribute num_ca_service_Ids = %d",strm_attr->num_ca_service_Ids));
            for (index = 0; (index < strm_attr->num_ca_service_Ids); index++)
            {
                ca_service_id_found = FALSE;
               // EPGE_DBG(("CompareCAServiceIdAttribute ca_service_id[%d] = 0x%X",index, strm_attr->ca_service_ids[index].ca_service_id));
                /* The First 4096 CA Service ID's (0-4095) are used for Linear channel Authorization */
                if (strm_attr->ca_service_ids[index].ca_service_id < 4096)
                {
                    is_ca_service_id_authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(
                        strm_attr->ca_service_ids[index].ca_service_id);

                //    EPGE_DBG(("CompareCAServiceIdAttribute: is_ca_service_id_authorized = %d",is_ca_service_id_authorized));

                    if ((TRUE == is_ca_service_id_authorized && POSITIVE_SIGN == strm_attr->ca_service_ids[index].sign)
                        || ((FALSE == is_ca_service_id_authorized && NEGATIVE_SIGN == strm_attr->ca_service_ids[index].sign)))
                    {
                        break; /*one of the condition matched, break*/
                    }
                }
                else /* Any Ids above 4095 are OPPV slots and has to be retrieved using CaApi_ReadCardSlot*/
                {
                    slot = 0; /*reset slot has it might have increased in previous execution*/
                    while(TRUE) /*ENGAPIVideoguardGetOPPVTable() returns one ca service ID on every call*/
                    {
                        status = ENGAPIVideoguardGetOPPVTable(slot, vg_tbl.oppv_data, &vg_tbl.oppv_data_size);

                        /*Error or output_data_size zero: No data returned, stop reading.*/
                        if ((status != OK) ||(vg_tbl.oppv_data_size < 6))
                        {
                            break;
                        }

                        /*read byte from index 4 to index 5 to get 2 byte ca service id from output_data*/
                        ca_service_id = READ_2_BYTES(vg_tbl.oppv_data, 4);
                        EPGE_DBG(("CompareCAServiceIdAttribute: ENGAPIVideoguardGetOPPVTable ca_service_id = 0x%x",ca_service_id));
                        if (ca_service_id == 0)
                        {
                            EPGE_DBG(("CompareCAServiceIdAttribute End of OPPV slot"));
                            break; /*No ca service id returned, stop reading. End of OPPV slot*/
                        }
                        /*compare only uppser 2 bytes of ca_service_id with  strm_attr ca service id*/
                        if (ca_service_id == strm_attr->ca_service_ids[index].ca_service_id)
                        {
                            ca_service_id_found = TRUE;
                            break;
                        }
                        slot++;
                    }
                    if ((TRUE == ca_service_id_found && POSITIVE_SIGN == strm_attr->ca_service_ids[index].sign)
                        || ((FALSE == ca_service_id_found && NEGATIVE_SIGN == strm_attr->ca_service_ids[index].sign)))
                    {
                        break; /*one of the condition matched, break out for loop*/
                    }
                }
            }
            if (index == strm_attr->num_ca_service_Ids) // no match
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareCAServiceIdAttribute CS_PROFILE_ATTRIBUTE_CASERVICE_ID matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN CompareCAServiceIdAndAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute)
{
    STATUS status = OK;
    BOOLEAN is_ca_service_id_authorized = FALSE;
    BOOLEAN ca_service_id_found = FALSE;
    BOOLEAN matched = TRUE;
    USHORT index = 0;
    USHORT slot = 0;
    ULONG ca_service_id = 0;

    do
    {
        /*Check if all of the ca service id match the condition (authorized or not authorized)
        Ex: caServiceId : [20012,-20013] -> caServiceID 20012 is authorized AND caServiceID 20013 is not authorized*/
        if (attribute->num_ca_service_Ids_and > 0)
        {
            if (NULL == attribute->ca_service_ids_and)
            {
                matched = FALSE;
                break;
            }
            EPGE_DBG(("CompareCAServiceIdAndAttribute num_ca_service_Ids_and = %d",attribute->num_ca_service_Ids_and));
            for (index = 0; (index < attribute->num_ca_service_Ids_and); index++)
            {
                ca_service_id_found = FALSE;
                //EPGE_DBG(("CompareCAServiceIdAndAttribute ca_service_id[%d] = 0x%X",index, attribute->ca_service_ids_and[index].ca_service_id));
                /* The First 4096 CA Service ID's (0-4095) are used for Linear channel Authorization */
                if (attribute->ca_service_ids_and[index].ca_service_id < 4096)
                {
                    is_ca_service_id_authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(
                        attribute->ca_service_ids_and[index].ca_service_id);
                  //  EPGE_DBG(("CompareCAServiceIdAndAttribute: is_ca_service_id_authorized = %d",is_ca_service_id_authorized));
                    if ((FALSE == is_ca_service_id_authorized && POSITIVE_SIGN == attribute->ca_service_ids_and[index].sign)
                        || ((TRUE == is_ca_service_id_authorized && NEGATIVE_SIGN == attribute->ca_service_ids_and[index].sign)))
                    {
                        break; /*one of the condition not matched, break*/
                    }
                }
                else /* Any Ids above 4095 are OPPV slots and has to be retrieved using CaApi_ReadCardSlot*/
                {
                    slot = 0; /*reset slot has it might have increased in previous execution*/
                    while(TRUE) /*ENGAPIVideoguardGetOPPVTable() returns one ca service ID on every call*/
                    {
                        status = ENGAPIVideoguardGetOPPVTable(slot, vg_tbl.oppv_data, &vg_tbl.oppv_data_size);

                        /*Error or output_data_size zero: No data returned, stop reading.*/
                        if ((status != OK) ||(vg_tbl.oppv_data_size < 6))
                        {
                            break;
                        }

                        /*read byte from index 4 to index 5 to get 2 byte ca service id from output_data*/
                        ca_service_id = READ_2_BYTES(vg_tbl.oppv_data, 4);
                        if (ca_service_id == 0)
                        {
                            EPGE_DBG(("CompareCAServiceIdAndAttribute End of OPPV slot"));
                            break; /*No ca service id returned, stop reading. End of OPPV slot*/
                        }
                        EPGE_DBG(("CompareCAServiceIdAndAttribute: ENGAPIVideoguardGetOPPVTable ca_service_id = 0x%x",ca_service_id));
                        /*compare only uppser 2 bytes of ca_service_id with  attribute ca service id*/
                        if (ca_service_id == (ULONG)attribute->ca_service_ids_and[index].ca_service_id)
                        {
                            ca_service_id_found = TRUE;
                            break;
                        }
                        slot++;
                    }
                    EPGE_DBG(("CompareCAServiceIdAndAttribute:ca_service_id_found = %d",ca_service_id_found));
                    if ((FALSE == ca_service_id_found && POSITIVE_SIGN == attribute->ca_service_ids_and[index].sign)
                        || ((TRUE == ca_service_id_found && NEGATIVE_SIGN == attribute->ca_service_ids_and[index].sign)))
                    {
                        break; /*one of the condition not matched, break out for loop*/
                    }
                }
            }
            if (index < attribute->num_ca_service_Ids_and) // no match
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareCAServiceIdAndAttribute CS_PROFILE_ATTRIBUTE_CASERVICE_ID matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN ComparePlatformTypeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute)
{

    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    STATUS status = OK;
    UBYTE stb_platform[STB_PLATFORM_LEN + 1] = {0};
    USHORT index = 0;
    BOOLEAN matched = TRUE;

    do
    {
        EPGE_DBG(("ComparePlatformTypeAttribute num_platform_type = %d",attribute->num_platform_type));
        if (attribute->num_platform_type > 0)
        {
            if (NULL == attribute->platform_type_list)
            {
                matched = FALSE;
                break;
            }
            if (snprintf(stb_platform, sizeof(stb_platform), "%04X",
                         (unsigned int)pstb_attr->stb_identity) != STB_PLATFORM_LEN)
            {
                EPGE_ERROR_DBG(("ComparePlatformTypeAttribute: platform formatting failed"));
                matched = FALSE;
                break;
            }

            for (index = 0; index < attribute->num_platform_type; index++)
            {
                if (0 == strncasecmp((const char *)attribute->platform_type_list[index],
                                     stb_platform, STB_PLATFORM_LEN))
                {
                    break;
                }
            }
            matched = (index < attribute->num_platform_type);
        }
        EPGE_DBG(("ComparePlatformTypeAttribute CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN CompareOtherAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute)
{

    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    BOOLEAN matched = TRUE;

    do
    {
        if ((TRUE == matched) && (attribute->box_resolution != BOX_RESOLUTION_UNDEF))
        {
            if (attribute->box_resolution != pstb_attr->box_resolution)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute box resolution not matched"));
            }
        }
        if ((TRUE == matched) && (attribute->dunning_state != DUNNING_STATE_UNDEF))
        {
            if (attribute->dunning_state != pstb_attr->dunning_state)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute dunning state not matched"));
            }
        }
        if ((TRUE == matched) && (attribute->subscription_state != SUBSCRIPTION_STATE_UNDEF))
        {
            if (attribute->subscription_state != pstb_attr->subscription_state)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute subscription state not matched"));
            }
        }
        if ((TRUE == matched) && (attribute->box_profile != BOX_TYPE_UNDEF))
        {
            if (attribute->box_profile != pstb_attr->box_type)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute boxtype not matched"));
            }
        }
        EPGE_DBG(("CompareOtherAttribute CS_PROFILE_ATTRIBUTE_OTHER matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN ContainsOPPVService(const CA_SERVICE_DATA *services, UBYTE count)
{
    USHORT index = 0;

    for (index = 0; (NULL != services) && (index < count); index++)
    {
        if (services[index].ca_service_id >= 4096)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOLEAN CompareAttributes(_in_ CS_PROFILE_ATTRIBUTE_DATA *strm_attr)
{
    BOOLEAN matched = TRUE;
    BOOLEAN ca_and_oppv = FALSE;
    BOOLEAN ca_or_oppv = FALSE;

    ca_and_oppv = ContainsOPPVService(strm_attr->ca_service_ids_and, strm_attr->num_ca_service_Ids_and);

    ca_or_oppv = ContainsOPPVService(strm_attr->ca_service_ids, strm_attr->num_ca_service_Ids);

    /* Explicit stages; presence is not an evaluation sequence.
     * A received empty list remains non-applicable, unlike an absent list. */

    if (strm_attr->attr_present & CS_PROFILE_PRESENT_OTHER)
    {
        matched = CompareOtherAttribute(strm_attr);
    }
    if (matched && (strm_attr->attr_present & CS_PROFILE_PRESENT_BOUQUET))
    {
        matched = (strm_attr->num_bouquet_ids > 0) &&
            CompareBouquetIdAttribute(strm_attr);
    }
    if (matched && (strm_attr->attr_present & CS_PROFILE_PRESENT_PLATFORM))
    {
        matched = (strm_attr->num_platform_type > 0) &&
            ComparePlatformTypeAttribute(strm_attr);
    }
    if (matched && (strm_attr->attr_present & CS_PROFILE_PRESENT_ZIP))
    {
        matched = (strm_attr->num_zip_codes > 0) &&
            CompareZipCodeAttribute(strm_attr);
    }
    if (matched && !ca_and_oppv &&
        (strm_attr->attr_present & CS_PROFILE_PRESENT_CA_AND))
    {
        matched = (strm_attr->num_ca_service_Ids_and > 0) &&
            CompareCAServiceIdAndAttribute(strm_attr);
    }
    if (matched && !ca_or_oppv &&
        (strm_attr->attr_present & CS_PROFILE_PRESENT_CA))
    {
        matched = (strm_attr->num_ca_service_Ids > 0) &&
            CompareCAServiceIdAttribute(strm_attr);
    }
    if (matched && (strm_attr->attr_present & CS_PROFILE_PRESENT_PBIT_AND))
    {
        matched = ComparePersonalBitAttribute(strm_attr,
            CS_PROFILE_ATTRIBUTE_BITNUMBERAND);
    }
    if (matched && (strm_attr->attr_present & CS_PROFILE_PRESENT_PBIT_OR))
    {
        matched = ComparePersonalBitAttribute(strm_attr,
            CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
    }
    if (matched && ca_and_oppv &&
        (strm_attr->attr_present & CS_PROFILE_PRESENT_CA_AND))
    {
        matched = CompareCAServiceIdAndAttribute(strm_attr);
    }
    if (matched && ca_or_oppv &&
        (strm_attr->attr_present & CS_PROFILE_PRESENT_CA))
    {
        matched = CompareCAServiceIdAttribute(strm_attr);
    }
    EPGE_DBG(("CompareAttributes: return Applicable = %d", matched));
    return matched;
}

static STATUS ParseProfileHeader(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    UBYTE *profile_binary_data = pprf_ctx->buffer_info.binary_data;
    ULONG *offset = &pprf_ctx->buffer_info.bytes_read;
    PROFILE_HEADER *header = &pprf_ctx->prf_current.header;
    PROFILE_HEADER_FIELD field = PROFILE_HEADER_FIELD_RECORD_TYPE;
    STATUS status = OK;

    *offset = 0;
    CSPROFILE_EOF_RETURN(pprf_ctx->buffer_info.binary_data_size, *offset,
    (ONE_BYTE + TWO_BYTES + FOUR_BYTES + ONE_BYTE + ONE_BYTE), NOT_OK);

    for (;field <= PROFILE_HEADER_FIELD_SCHEMA; field++)
    {
        switch(field)
        {
            case PROFILE_HEADER_FIELD_RECORD_TYPE:
            {
                header->record_type = profile_binary_data[*offset];
                (*offset)++;
            }
            break;

            case PROFILE_HEADER_FIELD_VERSION:
            {
                APPBASE_GetShortFromByteArray((UBYTE *)&profile_binary_data[*offset], &header->version);
                *offset+=TWO_BYTES;
            }
            break;

            case PROFILE_HEADER_FIELD_CREATION_DATE:
            {
                /*creation data not required,skip*/
                *offset+=FOUR_BYTES;
            }
            break;

            case PROFILE_HEADER_FIELD_SCHEMA:
            {
                header->schema = profile_binary_data[*offset];
                (*offset)++;
            }
            break;
        }
    }
    EPGE_DBG(("CS_PROFILE_STATE_HEADER_PARSING: record_type = 0x%x, schema = %d, version = %d"
                ,pprf_ctx->prf_current.header.record_type
                ,pprf_ctx->prf_current.header.schema
                ,pprf_ctx->prf_current.header.version));
    return status;
}


static STATUS ParseProfileIdAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        EPGE_DBG(("ParseProfileIdAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
        profile_attribute_data->profile_id = buf_info->binary_data[buf_info->bytes_read];
        buf_info->bytes_read++;
        EPGE_DBG(("ParseProfileIdAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
    } while (FALSE);

    return status;
}

static STATUS ParseBouquetIdAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    UBYTE cnt = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        EPGE_DBG(("ParseBouquetIdAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
        item_cnt = buf_info->binary_data[buf_info->bytes_read];

        if (NULL != profile_attribute_data->bouquet_id_list)
        {
            EPGE_DBG(("ParseBouquetIdAttribute: FATAL Serious memory corruption"));
        }
        profile_attribute_data->num_bouquet_ids = item_cnt;
        buf_info->bytes_read++;
        EPGE_DBG(("ParseBouquetIdAttribute: num_bouquet_ids = %d",item_cnt));
        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_BOUQUET_ID_LIST,
                item_cnt, (void **)&profile_attribute_data->bouquet_id_list);
            if (OK == status)
            {
                for (cnt =0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, TWO_BYTES, status);
                    APPBASE_GetShortFromByteArray((UBYTE *)&buf_info->binary_data[buf_info->bytes_read], (USHORT *)&profile_attribute_data->bouquet_id_list[cnt]);
                    buf_info->bytes_read+=TWO_BYTES;
                }
            }
        }
        EPGE_DBG(("ParseBouquetIdAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
    } while (FALSE);

    return status;
}

static STATUS ParseZipCodeAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    UBYTE cnt = 0;
    UBYTE string_len = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        EPGE_DBG(("ParseZipCodeAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
        item_cnt = buf_info->binary_data[buf_info->bytes_read];
        profile_attribute_data->num_zip_codes = item_cnt;
        if (NULL != profile_attribute_data->zip_code_list)
        {
            EPGE_DBG(("ParseBouquetIdAttribute: FATAL Serious memory corruption"));
        }
        buf_info->bytes_read++;
        EPGE_DBG(("ParseZipCodeAttribute: num_zip_codes = %d",item_cnt));
        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_ZIP_CODE_LIST,
                item_cnt, (void **)&profile_attribute_data->zip_code_list);

            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
                    string_len = buf_info->binary_data[buf_info->bytes_read];
                    if (string_len != MAX_ZIPCODE_LENGTH)
                    {
                        EPGE_DBG(("ParseZipCodeAttribute: zip code len issue"));
                        status = NOT_OK;
                        break;
                    }
                    buf_info->bytes_read++; /*skip string_len, as zip code is of fixed size MAX_ZIPCODE_LENGTH*/
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, MAX_ZIPCODE_LENGTH, status);
                    /* copy zip code string */
                    memcpy_s(profile_attribute_data->zip_code_list[cnt], MAX_ZIPCODE_LENGTH,
                        (const void *)&buf_info->binary_data[buf_info->bytes_read], MAX_ZIPCODE_LENGTH);
                    buf_info->bytes_read+=MAX_ZIPCODE_LENGTH;
                }
            }
        }
        EPGE_DBG(("ParseZipCodeAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
    } while (FALSE);

    return status;
}

static STATUS ParseCAServiceIdAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    UBYTE cnt = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        EPGE_DBG(("ParseCAServiceIdAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID start local_offset = %d",buf_info->bytes_read));
        item_cnt = buf_info->binary_data[buf_info->bytes_read];
        profile_attribute_data->num_ca_service_Ids= item_cnt;
        if (NULL != profile_attribute_data->ca_service_ids)
        {
            EPGE_DBG(("ParseBouquetIdAttribute: FATAL Serious memory corruption"));
        }
        buf_info->bytes_read++;
        EPGE_DBG(("ParseCAServiceIdAttribute: num_ca_service_Ids = %d",item_cnt));

        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
                item_cnt, (void **)&profile_attribute_data->ca_service_ids);
            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, (ONE_BYTE + TWO_BYTES), status);
                    profile_attribute_data->ca_service_ids[cnt].sign = buf_info->binary_data[buf_info->bytes_read];
                    buf_info->bytes_read++;
                    APPBASE_GetShortFromByteArray((UBYTE *)&buf_info->binary_data[buf_info->bytes_read], &profile_attribute_data->ca_service_ids[cnt].ca_service_id);
                    buf_info->bytes_read+=TWO_BYTES;
                }
            }
        }
        EPGE_DBG(("ParseCAServiceIdAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID end local_offset = %d",buf_info->bytes_read));
    } while (FALSE);

    return status;
}

static STATUS ParseCAServiceIdAndAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    UBYTE cnt = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        EPGE_DBG(("ParseCAServiceIdAndAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND start local_offset = %d",buf_info->bytes_read));
        item_cnt = buf_info->binary_data[buf_info->bytes_read];
        profile_attribute_data->num_ca_service_Ids_and= item_cnt;
        if (NULL != profile_attribute_data->ca_service_ids_and)
        {
            EPGE_DBG(("ParseBouquetIdAttribute: FATAL Serious memory corruption"));
        }
        buf_info->bytes_read++;
        EPGE_DBG(("ParseCAServiceIdAndAttribute: num_ca_service_Ids_and = %d",item_cnt));

        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
                item_cnt, (void **)&profile_attribute_data->ca_service_ids_and);
            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, (ONE_BYTE + TWO_BYTES), status);
                    profile_attribute_data->ca_service_ids_and[cnt].sign = buf_info->binary_data[buf_info->bytes_read];
                    buf_info->bytes_read++;
                    APPBASE_GetShortFromByteArray((UBYTE *)&buf_info->binary_data[buf_info->bytes_read], &profile_attribute_data->ca_service_ids_and[cnt].ca_service_id);
                    buf_info->bytes_read+=TWO_BYTES;
                }
            }
        }
        EPGE_DBG(("ParseCAServiceIdAndAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND end local_offset = %d",buf_info->bytes_read));
    } while (FALSE);

    return status;
}

static STATUS ParsePlatformTypeAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    UBYTE cnt = 0;
    UBYTE string_len = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        EPGE_DBG(("ParsePlatformTypeAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
        item_cnt = buf_info->binary_data[buf_info->bytes_read];
        profile_attribute_data->num_platform_type = item_cnt;
        if (NULL != profile_attribute_data->platform_type_list)
        {
            EPGE_DBG(("ParseBouquetIdAttribute: FATAL Serious memory corruption"));
        }
        buf_info->bytes_read++;
        EPGE_DBG(("ParsePlatformTypeAttribute: num_platform_type = %d",item_cnt));
        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PLATFORM_LIST,
                item_cnt, (void **)&profile_attribute_data->platform_type_list);
            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
                    string_len = buf_info->binary_data[buf_info->bytes_read];
                    buf_info->bytes_read++;
                    if (string_len != MAX_PLATFORM_TYPE_LENGTH)
                    {
                        EPGE_DBG(("ParsePlatformTypeAttribute: platform type len issue"));
                        status = NOT_OK;
                        break;
                    }
                    CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, MAX_PLATFORM_TYPE_LENGTH, status);
                    /* copy platform string */
                    memcpy_s(profile_attribute_data->platform_type_list[cnt], MAX_PLATFORM_TYPE_LENGTH,
                        (const void *)&buf_info->binary_data[buf_info->bytes_read], MAX_PLATFORM_TYPE_LENGTH);
                    buf_info->bytes_read+=MAX_PLATFORM_TYPE_LENGTH;
                    EPGE_DBG(("ParsePlatformTypeAttribute: platform_type = %c%c%c%c",
                        profile_attribute_data->platform_type_list[cnt][0], profile_attribute_data->platform_type_list[cnt][1],
                        profile_attribute_data->platform_type_list[cnt][2],profile_attribute_data->platform_type_list[cnt][3]));
                }
            }
        }
        EPGE_DBG(("ParsePlatformTypeAttribute Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
    } while (FALSE);

    return status;
}

static STATUS ParseOtherAttribute(CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    UBYTE other_attr = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        other_attr = buf_info->binary_data[buf_info->bytes_read];
        buf_info->bytes_read++;
        profile_attribute_data->box_resolution = GET_BOX_RESOLUTION(other_attr, BOX_RESOLUTION_MASK);
        profile_attribute_data->dunning_state = GET_DUNNING_STATE(other_attr, DUNNING_STATE_MASK);
        profile_attribute_data->subscription_state = GET_SUBSCRIPTION_STATE(other_attr, BOX_DEACTIVATION_STATE_MASK);
        profile_attribute_data->box_profile = GET_BOX_TYPE(other_attr, BOX_TYPE_MASK);
    } while (FALSE);

    return status;
}

static STATUS ParsePersonalBitAttribute(CS_PROFILE_DATA *profile)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data = profile->prf_attr;
    USHORT value_count = 0;
    USHORT row_count = 0;
    PBIT_POSITION_INFO **next_row;
    UBYTE cnt = 0;
    UBYTE attribute_type = CS_PROFILE_ATTRIBUTE_NONE;
    UBYTE num_item = 0;
    STATUS status = OK;
    UBYTE group_index = 0;
    PERSONAL_BIT_DATA *group = NULL;
    PBIT_POSITION_INFO *row = NULL;

    do
    {
        attribute_type = buf_info->binary_data[buf_info->bytes_read - 1];
        for (group_index = 0; group_index < profile_attribute_data->num_pbit_data; group_index++)
        {
            group = &profile_attribute_data->pbit_data[group_index];
            row_count += group->num_rows;
            for (row = group->pbit_info_list; row != NULL; row = row->next)
            {
                value_count += row->num_items;
            }
        }
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);
        if ((0 == profile->entry_info.total_num_pbits_values) ||
            (row_count >= CS_MAX_NUM_PBIT_ROWS_PER_PROFILE))
        {
            status = NOT_OK;
            break;
        }
        num_item = buf_info->binary_data[buf_info->bytes_read++];
        if (((USHORT)value_count + num_item >
             profile->entry_info.total_num_pbits_values) ||
            ((USHORT)value_count + num_item >
             CS_MAX_NUM_PBIT_VALUES_PER_PROFILE))
        {
            status = NOT_OK;
            break;
        }
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read,
            (ULONG)num_item * TWO_BYTES, status);


        if (NULL == profile_attribute_data->pbit_data)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PBIT_DATA,
                2, (void **)&profile_attribute_data->pbit_data);
            if (OK != status)
            {
                break;
            }
            memset_s(profile_attribute_data->pbit_data,
                2 * sizeof(PERSONAL_BIT_DATA), 0, 2 * sizeof(PERSONAL_BIT_DATA));
        }
        for (group_index = 0; group_index < profile_attribute_data->num_pbit_data; group_index++)
        {
            if (profile_attribute_data->pbit_data[group_index].bit_number_type == attribute_type)
            {
                break;
            }
        }
        group = &profile_attribute_data->pbit_data[group_index];
        if (group_index == profile_attribute_data->num_pbit_data)
        {
            group->bit_number_type = attribute_type;
            profile_attribute_data->num_pbit_data++;
        }


        status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PBIT_POSITION_INFO,
            1, (void **)&row);
        if (OK != status)
        {
            break;
        }
        memset_s(row, sizeof(*row), 0, sizeof(*row));
        next_row = &group->pbit_info_list;
        while (*next_row != NULL)
        {
            next_row = &(*next_row)->next;
        }
        *next_row = row;
        group->num_rows++;
        row->num_items = num_item;
        if (num_item > 0)
        {
            if (NULL != row->bit_posi_values)
            {
                EPGE_DBG(("ParseBouquetIdAttribute: FATAL Serious memory corruption"));
            }
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PBIT_VALUES,
                num_item, (void **)&row->bit_posi_values);
        }
        if (OK != status)
        {
            break;
        }
        for (cnt = 0; cnt < num_item; cnt++)
        {
            APPBASE_GetShortFromByteArray((UBYTE *)&buf_info->binary_data[buf_info->bytes_read],
                &row->bit_posi_values[cnt]);
            buf_info->bytes_read += TWO_BYTES;
        }
    } while (FALSE);

    return status;
}

static STATUS RejectDuplicateProfileAttribute(UBYTE attribute_type)
{
    PROFILE_BUFFER_INFO *buf_info = &CSPROFILE_GET_CONTEXT()->buffer_info;
    EPGE_ERROR_DBG(("RejectDuplicateProfileAttribute: duplicate attribute[%u] at offset=%lu; aborting Profile processing",
        attribute_type, (unsigned long)(buf_info->bytes_read - ONE_BYTE)));
    return NOT_OK;
}

static STATUS ParseProfiletAttributes(_out_ CS_PROFILE_DATA *profile)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_BUFFER_INFO *buf_info = &pprf_ctx->buffer_info;
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data = profile->prf_attr;
    UBYTE num_attributes = 0;
    UBYTE parsed_attribute_count = 0;
    USHORT present_flag = 0;
    UBYTE attribute_type = CS_PROFILE_ATTRIBUTE_NONE;
    STATUS status = OK;

    /* profile entry info parsing starts */
    CSPROFILE_EOF_RETURN(buf_info->binary_data_size, buf_info->bytes_read, TWO_BYTES, NOT_OK);
    EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));
    num_attributes = buf_info->binary_data[buf_info->bytes_read];
    buf_info->bytes_read++;
    profile->entry_info.total_num_attrs = num_attributes;
    EPGE_DBG(("ParseProfiletAttributes: num_attributes = %d",num_attributes));

    profile->entry_info.total_num_pbits_values = buf_info->binary_data[buf_info->bytes_read];
    buf_info->bytes_read++;

    EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, buf_info->bytes_read));

    /* profile entry info parsing ends */

    for (parsed_attribute_count = 0;
         (parsed_attribute_count < num_attributes) && (OK == status);
         parsed_attribute_count++)
    {
        CSPROFILE_EOF_BREAK(buf_info->binary_data_size, buf_info->bytes_read, ONE_BYTE, status);

        attribute_type = buf_info->binary_data[buf_info->bytes_read++];
        present_flag = 0;

        switch (attribute_type)
        {
            case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
                present_flag = CS_PROFILE_PRESENT_ID;
                status = (profile_attribute_data->attr_present & present_flag) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParseProfileIdAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                present_flag = CS_PROFILE_PRESENT_BOUQUET;
                status = (profile_attribute_data->attr_present & CS_PROFILE_PRESENT_BOUQUET) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParseBouquetIdAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                present_flag = CS_PROFILE_PRESENT_ZIP;
                status = (profile_attribute_data->attr_present & present_flag) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParseZipCodeAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                present_flag = CS_PROFILE_PRESENT_CA;
                status = (profile_attribute_data->attr_present & present_flag) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParseCAServiceIdAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
                present_flag = CS_PROFILE_PRESENT_CA_AND;
                status = (profile_attribute_data->attr_present & present_flag) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParseCAServiceIdAndAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
                present_flag = CS_PROFILE_PRESENT_PLATFORM;
                status = (profile_attribute_data->attr_present & present_flag) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParsePlatformTypeAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_OTHER:
                present_flag = CS_PROFILE_PRESENT_OTHER;
                status = (profile_attribute_data->attr_present & present_flag) ?
                    RejectDuplicateProfileAttribute(attribute_type) :
                    ParseOtherAttribute(profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
            case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
                status = ParsePersonalBitAttribute(profile);
                present_flag = (CS_PROFILE_ATTRIBUTE_BITNUMBEROR == attribute_type) ?
                    CS_PROFILE_PRESENT_PBIT_OR : CS_PROFILE_PRESENT_PBIT_AND;
                break;

            default:
                EPGE_DBG(("ParseProfiletAttributes: Invalid attribute, fail it"));
                status = NOT_OK;
                break;
        }
        if (OK == status)
        {
            profile_attribute_data->attr_present |= present_flag;
        }
    }

    EPGE_DBG(("ParseProfiletAttributes: status = %d, *offset = %d",status,buf_info->bytes_read));

    return status;
}

static STATUS PopulateStbAttributeInfo(void)
{
    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    STATUS status = NOT_OK;
    UBYTE card_status = CA_CARD_REMOVED;

    EPGE_DBG(("PopulateStbAttributeInfo "));

    status = ENGAPIVideoguardGetCardStatus(&card_status);
    if ((OK == status) && (CA_CARD_READY == card_status))
    {
        memset_s(pstb_attr, sizeof(CS_STB_ATTRIBUTE_INFO),
            0, sizeof(CS_STB_ATTRIBUTE_INFO));

        GetBoxResolution(&pstb_attr->box_resolution);

        GetBoxType(&pstb_attr->box_type);

        status = ENGAPIVideoguardGetZipCode(pstb_attr->zip_code);

        status |= ENGAPIVideoguardGetBouquetID(&pstb_attr->bouquet_id);

        status |= GetSTBIdentity(&pstb_attr->stb_identity);

        status |= GetBoxDunningState(&pstb_attr->dunning_state);

        status |= GetSubscriptionState(&pstb_attr->subscription_state);
    }
    else
    {
        status = NOT_OK;
    }

    EPGE_DBG(("PopulateStbAttributeInfo status = %d",status));
    return status;
}

static void GetBoxResolution(UBYTE *box_resolution)
{
#ifdef FEATURE_HDSUPPORT
    *box_resolution = BOX_RESOLUTION_HD;
#else
    *box_resolution = BOX_RESOLUTION_SD;
#endif /* FEATURE_HDSUPPORT */
    EPGE_DBG(("GetBoxResolution: *box_resolution = %d",*box_resolution));
}

static void GetBoxType(UBYTE *box_type)
{
/* EVOFOUTATASKY-2332-Adding additional condition FEATURE_USB_CAM to identify box as Zapper, since FEATURE_USB_CAM is
 * currently enabled only for Zappers. We will revisit this in future in case if FEATURE_USB_CAM is enabled in PVR
 * which already have the ChannelSegmentation feature */
#if (defined STB_ZAPPER || defined FEATURE_USB_CAM)
    *box_type = BOX_TYPE_ZAPPER;
#else
    *box_type = BOX_TYPE_PVR;
#endif /* STB_ZAPPER || FEATURE_USB_CAM*/
    EPGE_DBG(("GetBoxType: *box_type = %d",*box_type));
}

static STATUS GetSTBIdentity(USHORT *stb_identity)
{
    STATUS status = NOT_OK;
    STB_IDENTITY_EX identity_ex = {{0},0};

    status = APIEnquireSTBIdentityEx(&identity_ex);

    *stb_identity = COMBINE_IDS(identity_ex.identity);

    return status;
}

static STATUS GetBoxDunningState(UBYTE *dunning_state)
{
    STATUS status = NOT_OK;
    LOWBALNCE_THRESHOLD_TYPE threshold_type = THRESHOLD_TYPE_INVALID;

    status = VIDEOGUARD_GetLowBalanceType(&threshold_type);

    if (OK == status)
    {
        *dunning_state = DUNNING_STATE_INACTIVE;
        if ((THRESHOLD_TYPE_WARNING == threshold_type) || (THRESHOLD_TYPE_CRITICAL == threshold_type))
        {
            *dunning_state = DUNNING_STATE_ACTIVE; //dunning
        }
    }
    EPGE_DBG(("GetBoxDunningState: dunning_state = %d",*dunning_state));
    return status;
}

static STATUS GetSubscriptionState(UBYTE *subscription_state)
{
    STATUS status = NOT_OK;
    UBYTE card_authorised = CARD_NOT_AUTHORIZED;
    VIDEOGUARD_CA_STATUS ca_status = {0};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
 
    status = VIDEOGUARD_GetCardAuthorisationStatus(&card_authorised);
    if (OK == status)
    {
        if (CARD_NOT_AUTHORIZED == card_authorised)
        {
            *subscription_state = SUBSCRIPTION_STATE_DEACTIVE;
        }
        else
        {
            *subscription_state = SUBSCRIPTION_STATE_ACTIVE;
        }
    }

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        status = ENGAPIVideoguardGetCAStatus(context_id, &ca_status);
        if (OK == status)
        {
            EPGE_DBG (("GetSubscriptionState new ca_status.msg_number [%d]",ca_status.msg_number));     
            if (APP_CA_MSG_CARD_NOT_AUTHORISED == ca_status.msg_number)
            {
                *subscription_state = SUBSCRIPTION_STATE_DEACTIVE;
            }
        }
    }

    EPGE_DBG(("GetSubscriptionState *subscription_state = %d",*subscription_state));
    return status;
}

static STATUS GetCAPersonalBitStatus(_in_ UBYTE region_block_index ,
    _in_ USHORT region_bit_location, _out_ BOOLEAN *bit_set, _out_ BOOLEAN *value_valid)
{
    STATUS status = NOT_OK;
    UBYTE byte = 0;
    UBYTE *region_data_block = NULL;
    // Calculate the byte index and the bit position within that byte
    UBYTE byte_index = region_bit_location / NO_BITS_IN_BYTE;
    UBYTE bit_position = region_bit_location % NO_BITS_IN_BYTE;

    *value_valid = FALSE;
    status = VIDEOGUARD_GetCARegionData(region_block_index, &region_data_block);

    if ((OK == status) && (NULL != region_data_block))
    {
        // Get the byte from the region data block
        byte = region_data_block[byte_index];

        // Check if the specific bit is set
        *bit_set = (byte & (1 << bit_position))? TRUE : FALSE;
        *value_valid = TRUE;
    }
    else
    {
        EPGE_ERROR_DBG(("GetCAPersonalBitStatus: area=%u relative_bit=%u status=%d data_available=%d",
            region_block_index, region_bit_location, status, (NULL != region_data_block)));
    }

    return status;
}

static BOOLEAN MatchZipCode(const UBYTE *str, const UBYTE *pattern)
{
    UBYTE cnt = 0;
    BOOLEAN match_found = FALSE;
#ifdef SAFEC_LIB_SUPPORT
    int32_t memdiff = 0;
    int compare_status = EOK;
#endif

    for (cnt = 0; cnt < MAX_ZIPCODE_LENGTH; cnt++)
    {
        if (str[cnt] == '*')
        {
            break;
        }
    }

    if (0 == cnt)
    {
        match_found = TRUE;
    }
    else
    {
#ifdef SAFEC_LIB_SUPPORT
        compare_status = memcmp_s(str, MAX_ZIPCODE_LENGTH, pattern, cnt, &memdiff);
        if (EOK != compare_status)
        {
            EPGE_ERROR_DBG(("MatchZipCode: comparison failed, status = %d", compare_status));
        }
        else if (0 == memdiff)
        {
            match_found = TRUE;
        }
#else
        match_found = (0 == memcmp(str, pattern, cnt));
#endif
    }
    EPGE_DBG(("MatchZipCode: match_found = %d",match_found));
    return match_found;
}

static STATUS GetAreaAndRelativeBitFromAbsoluteBit(_in_ USHORT abs_num,
    _out_ UBYTE *area, _out_ USHORT *rel_bit)
{
    STATUS status = OK;
    USHORT masked_num = abs_num & 0x7FFF; // Mask the sign bit

    if ((NULL == area) || (NULL == rel_bit))
    {
        EPGE_ERROR_DBG(("GetAreaAndRelativeBitFromAbsoluteBit: Invalid input parameters"));
        return NOT_OK;
    }

    *area = CARD_PERSONAL_AREA_A;
    *rel_bit = 0;

    if (masked_num >= 144 && masked_num <= 255)
    {
        *area = CARD_PERSONAL_AREA_A;
        *rel_bit = masked_num;
    }
    else if (masked_num >= 256 && masked_num <= 511)
    {
        *area = CARD_PERSONAL_AREA_B;
        *rel_bit = masked_num - 256;
    }
    else if (masked_num >= 512 && masked_num <= 767)
    {
        *area = CARD_PERSONAL_AREA_C;
        *rel_bit = masked_num - 512;
    }
    else if (masked_num >= 768 && masked_num <= 1023)
    {
        *area = CARD_PERSONAL_AREA_D;
        *rel_bit = masked_num - 768;
    }
    else
    {
        status = NOT_OK;
    }

    EPGE_DBG(("GetAreaAndRelativeBitFromAbsoluteBit: masked_num = %d, rel_bit = %d area = %d, status = %d",
        masked_num, *rel_bit, *area, status));
    return status;
}

static BOOLEAN HandleOtherAttributeUpdate(BOOLEAN update_snapshot)
{
    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    BOOLEAN updated = FALSE;
    UBYTE subscription_state = SUBSCRIPTION_STATE_UNDEF;
    UBYTE dunning_state = DUNNING_STATE_UNDEF;

    if (OK == GetSubscriptionState(&subscription_state))
    {
        if (pstb_attr->subscription_state != subscription_state )
        {
            if (update_snapshot)
            {
                pstb_attr->subscription_state = subscription_state;
            }
            updated = TRUE;
        }
    }
    if (OK == GetBoxDunningState(&dunning_state))
    {
        if (pstb_attr->dunning_state != dunning_state)
        {
            if (update_snapshot)
            {
                pstb_attr->dunning_state = dunning_state;
            }
            updated = TRUE;
        }
    }

    return updated;
}

static STATUS ReleaseProfileData(CS_PROFILE_DATA **list)
{
    CS_PROFILE_DATA *profile = NULL;
    CS_PROFILE_DATA *next_profile = NULL;
    CS_PROFILE_ATTRIBUTE_DATA *attribute = NULL;
    PBIT_POSITION_INFO **link = NULL;
    PBIT_POSITION_INFO *row = NULL;
    PBIT_POSITION_INFO *next_row = NULL;
    STATUS status = OK;
    STATUS profile_status = OK;
    BOOLEAN rows_remaining = FALSE;
    UBYTE group_index = 0;

    if (NULL == list)
    {
        EPGE_ERROR_DBG(("ReleaseProfileData: list pointer is NULL"));
        status = NOT_OK;
    }

    while ((NULL != list) && (NULL != *list))
    {
        profile = *list;
        next_profile = profile->next;
        attribute = profile->prf_attr;
        profile_status = OK;

        if (NULL != attribute)
        {
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->bouquet_id_list))
            {
                profile_status = NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->zip_code_list))
            {
                profile_status = NOT_OK;
            }
            if (NULL != attribute->pbit_data)
            {
                rows_remaining = FALSE;
                for (group_index = 0; group_index < attribute->num_pbit_data; group_index++)
                {
                    link = &attribute->pbit_data[group_index].pbit_info_list;
                    while (NULL != *link)
                    {
                        row = *link;
                        next_row = row->next;
                        if ((OK == DeAllocateMemoryForProfileElements((void **)&row->bit_posi_values)) &&
                            (OK == DeAllocateMemoryForProfileElements((void **)link)))
                        {
                            *link = next_row;
                        }
                        else
                        {
                            rows_remaining = TRUE;
                            link = &row->next;
                        }
                    }
                }
                if (rows_remaining || (OK != DeAllocateMemoryForProfileElements((void **)&attribute->pbit_data)))
                {
                    profile_status = NOT_OK;
                }
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->platform_type_list))
            {
                profile_status = NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->ca_service_ids))
            {
                profile_status = NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->ca_service_ids_and))
            {
                profile_status = NOT_OK;
            }
            if (OK == profile_status)
            {
                profile_status = DeAllocateMemoryForProfileElements((void **)&profile->prf_attr);
            }
        }

        if ((OK == profile_status) && (OK == DeAllocateMemoryForProfileElements((void **)list)))
        {
            *list = next_profile;
        }
        else
        {
            /* Keep this profile reachable for retry; continue freeing later profiles. */
            list = &profile->next;
            status = NOT_OK;
        }
    }

    return status;
}

static STATUS AttributeUpdateTimeoutProc(TIMEUTIL_TIMER *Timer)
{
    STATUS status = ERROR;
    ULONG payload = 0; /*Dummy payload*/

    EPGE_DBG(("AttributeUpdateTimeoutProc: Timer: %p", Timer));
    status = APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, (void *)&payload, sizeof(payload));
    if (OK != status)
    {
        PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
        EPGE_ERROR_DBG(("AttributeUpdateTimeoutProc: event post failed, status=%d", status));
        if (HasPendingCachedAttributeUpdate(pprf_ctx) &&
            ((CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.prf_state) ||
             CSPROFILE_IsProcessing()))
        {
            AttributeUpdateTimer();
        }
    }
    EPGE_DBG(("AttributeUpdateTimeoutProc: return status: %u", status));
    return status;
}

static void AttributeUpdateTimer(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;

    if (!TIMEUTIL_IsTimerRunning(&pprf_ctx->timers.stb_attr_update))
    {
        pprf_ctx->timers.stb_attr_update.delay = ATTRIBUTE_HANDLE_WAIT_TIME;
        pprf_ctx->timers.stb_attr_update.timer_proc = AttributeUpdateTimeoutProc;
        status = TIMEUTIL_SetTimer(&pprf_ctx->timers.stb_attr_update);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("AttributeUpdateTimer: TIMEUTIL_SetTimer failed, status=%d", status));
        }
    }
}

static STATUS StoreApplicableProfiles(void)
{
    const APPLICABLE_PROFILES *applicable = GET_APPLICABLE_PROFILES();
    STATUS status = OK;
    BOOLEAN update = FALSE;
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    UBYTE ap_count = 0;
    UBYTE stored_index = 0;
    BOOLEAN stored_id_matched[EPGE_NV_MAX_CS_APPLICABLE_PROFILES] = {FALSE};

    status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);

    if (OK == status)
    {
        if (applicable->ids.num_profiles != channel_seg_info.profiles_count)
        {
            update = TRUE;
        }
        else if (applicable->completed_version != channel_seg_info.profile_version)
        {
            update = TRUE;
        }
        else
        {
            for (ap_count = 0; ap_count < channel_seg_info.profiles_count; ap_count++)
            {
                for (stored_index = 0; stored_index < channel_seg_info.profiles_count; stored_index++)
                {
                    if ((FALSE == stored_id_matched[stored_index]) &&
                        (applicable->ids.profile_ids[ap_count] ==
                         channel_seg_info.profile_ids_list[stored_index]))
                    {
                        stored_id_matched[stored_index] = TRUE;
                        break;
                    }
                }
                if (stored_index == channel_seg_info.profiles_count)
                {
                    update = TRUE;
                    break;
                }
            }
        }
        if (TRUE == update)
        {
            channel_seg_info.profiles_count = applicable->ids.num_profiles;
            channel_seg_info.profile_version = applicable->completed_version;
#ifdef SAFEC_LIB_SUPPORT
            status = memcpy_s(channel_seg_info.profile_ids_list, sizeof(channel_seg_info.profile_ids_list),
                applicable->ids.profile_ids, applicable->ids.num_profiles);
            if (EOK != status)
            {
                EPGE_ERROR_DBG(("StoreApplicableProfiles: IDs copy failed, status=%d", status));
                return status;
            }
#else
            memcpy_s(channel_seg_info.profile_ids_list, sizeof(channel_seg_info.profile_ids_list),
                applicable->ids.profile_ids, applicable->ids.num_profiles);
#endif
            status = STORAGE_API_PutChannelSegmentationInfo(&channel_seg_info);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("StoreApplicableProfiles: storage write failed, status=%d", status));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("StoreApplicableProfiles: storage read failed, status=%d", status));
    }
    EPGE_DBG(("StoreApplicableProfiles: update = %d, status = %d",update, status));
    return status;
}
