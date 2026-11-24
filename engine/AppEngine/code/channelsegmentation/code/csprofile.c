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
    CS_PROFILE_NODE_STATE_ATTRIBUTE_PARSING_HALTED,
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

#define ATTRIBUTE_HANDLE_WAIT_TIME          (30 * 60)       /* default 30 minutes */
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

/********************* structures *****************************/
typedef struct _PROFILE_HEADER
{
    UBYTE record_type;
    USHORT version;
    UBYTE schema;
}PROFILE_HEADER;

typedef struct _PROFILE_USER_DATA
{
    CS_PROFILE_DATA_STATUS data_status;
    CS_PROFILE_UPDATE_STATUS update_status;
    USHORT next_profile_index;
    CS_PROFILE_DATA *evaluation_cursor;
    UBYTE applicable_profile_count;
    BOOLEAN refresh_required;
    USHORT num_prof_processed;
    CS_PROFILE_STATE next_state;
    CS_PROFILE_NODE_STATE node_state;
    CS_PROFILE_DATA *curr_node;
    CS_PROFILE_UPDATE_RESULT parse_result;
    STATUS processing_status;
    BOOLEAN reevaluation_pending;
}PROFILE_USER_DATA;

typedef struct _APPLICABLE_PROFILES
{
    USHORT completed_version;
    CS_PROFILE_ID_LIST ids;
}APPLICABLE_PROFILES;

typedef struct _PROFILE_TIMERS
{
    TIMEUTIL_TIMER attribute_update;
    ULONG state_timer_id; /* continuation_pending, not the ID value, denotes ownership. */
    ULONG user_ref_id; /* Preserve across jobs; each registration advances this reference. */
    BOOLEAN continuation_pending;
}PROFILE_TIMERS;

typedef struct _PROFILE_BUFFER_INFO
{
    UBYTE *binary_data; /* Owned full-file allocation; parsers borrow a const view. */
    ULONG binary_data_size;
    ULONG bytes_read;
}PROFILE_BUFFER_INFO;

typedef struct _PROFILE_CANDIDATE_INFO
{
    PROFILE_HEADER header;
    USHORT received_num_profiles;
    CS_PROFILE_DATA *prf_list;
    CS_PROFILE_DATA **tail;
}PROFILE_CANDIDATE_INFO;

typedef struct _PROFILE_CONTEXT
{
    PROFILE_HEADER header;
    USHORT accepted_num_profiles;
    CS_PROFILE_DATA *prf_list;
    PROFILE_USER_DATA user_data;
    APPLICABLE_PROFILES applicable_profiles;
    PROFILE_TIMERS timers;
    PROFILE_BUFFER_INFO buffer_info;
    PROFILE_CANDIDATE_INFO candidate;
    CS_PROFILE_ID_LIST working_ids;
}PROFILE_CONTEXT;

typedef struct _PROFILE_ATTRIBUTE_PARSE_CONTEXT
{
    const UBYTE *binary_data;
    ULONG binary_data_size;
    ULONG offset;
    UBYTE personal_bit_count;
    UBYTE personal_bit_attribute_count;
    UBYTE total_num_pbits_values;
    PBIT_POSITION_INFO *pbit_tails[2];
}PROFILE_ATTRIBUTE_PARSE_CONTEXT;

/* Scratch storage only; logical groups do not share traversal state. */
typedef struct _PROFILE_ATTRIBUTE_COMPARE_CONTEXT
{
    USHORT list_index;
    UBYTE oppv_data[256];
    ULONG oppv_data_size;
}PROFILE_ATTRIBUTE_COMPARE_CONTEXT;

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
    {0, INVALID_PROFILE_VERSION, 0},
    0, NULL,
    {CS_PROFILE_DATA_STATUS_NOT_AVAILABLE, CS_PROFILE_STATUS_NONE, 0, NULL, 0, TRUE,
        0, CS_PROFILE_STATE_IDLE, CS_PROFILE_NODE_STATE_IDLE, NULL,
        CS_PROFILE_UPDATE_REJECTED, OK, FALSE},
    {INVALID_PROFILE_VERSION, {0}},
    {{0, NULL, NULL}, 0, 0, FALSE},
    {NULL, 0, 0},
    {{0, INVALID_PROFILE_VERSION, 0}, 0, NULL, NULL},
    {0}
};

#define CSPROFILE_GET_CONTEXT() (&f_profile_context)
static CS_STB_ATTRIBUTE_INFO f_stb_attributes = {0};
#define GET_STB_ATTRIBUTES_INFO() (&f_stb_attributes)

/***************************static function declarations ***********************/
static STATUS StartProfileEvaluation(void);
static STATUS InitializeProfileEvaluation(void);
static STATUS CompareAndPopulateApplicableProfiles(BOOLEAN *completed);
static STATUS FinalizeApplicableProfiles(void);
static void AbortProfileEvaluation(void);
static STATUS NotifyProfileProcessingComplete(void);
static void ParseProfileHeader(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset,
    _out_ PROFILE_HEADER *header);
static STATUS ParseProfiletAttributes(_in_ const UBYTE *profile_binary_data, _in_ ULONG profile_binary_data_size, _in_out_ ULONG *offset,
    _out_ CS_PROFILE_DATA *profile);
static STATUS RejectDuplicateProfileAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    UBYTE attribute_type);
static STATUS ParseProfileIdAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseBouquetIdAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseZipCodeAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseCAServiceIdAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseCAServiceIdAndAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParsePlatformTypeAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParseOtherAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static STATUS ParsePersonalBitAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static BOOLEAN ContainsOPPVService(const CA_SERVICE_DATA *services, UBYTE count);
static BOOLEAN CompareAttributes(_in_ CS_PROFILE_ATTRIBUTE_DATA *attribute,
    _in_ CS_STB_ATTRIBUTE_INFO *stb_attributes);
static BOOLEAN CompareBouquetIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes, PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context);
static BOOLEAN CompareZipCodeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes, PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context);
static BOOLEAN ComparePersonalBitAttribute(
    const CS_PROFILE_ATTRIBUTE_DATA *attribute, UBYTE attribute_type);
static BOOLEAN CompareCAServiceIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context);
static BOOLEAN CompareCAServiceIdAndAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context);
static BOOLEAN ComparePlatformTypeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes, PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context);
static BOOLEAN CompareOtherAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes);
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
static STATUS PrepareProfileDataForParsing(void);
static void CommitProfileData(void);
static STATUS ReleaseProfileCandidateData(void);
static STATUS ReleaseProfileParsingData(void);
static STATUS ReleaseProfileInputData(void);
static STATUS PauseProfileProcessing(void);
static STATUS PauseProfileTimeoutProc(TAG user_data);
static STATUS StopProfileContinuation(void);
static STATUS FinishProfileProcessing(STATUS result, BOOLEAN release_input);
static STATUS CSPROFILE_ProcessProfileBinaryData(void);
static void AttributeUpdateTimer(void);
static STATUS AttributeUpdateTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);
static STATUS StoreApplicableProfiles(void);
static STATUS ParseProfileFileHeader(const UBYTE *profile_binary_data, ULONG profile_binary_data_size,
    BOOLEAN *unchanged);
static STATUS ParseProfileNodes(const UBYTE *profile_binary_data, ULONG profile_binary_data_size,
    BOOLEAN *completed);
static STATUS FinalizeProfileParsing(ULONG profile_binary_data_size);
static STATUS AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE type,
    USHORT num_elements, void **ptr);
static STATUS DeAllocateMemoryForProfileElements(void **ptr);

/***********************Interface implemenation ***************************/

/* Called from CSHandleMHCModuleAcquire() on profile.bin version update &
    card inserted */
void CSPROFILE_GenerateProfileIdList(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;

    EPGE_ENTRY_DBG(("CSPROFILE_GenerateProfileIdList"));
    EPGE_DBG(("CSPROFILE_GenerateProfileIdList profile_update_status = %d, cs_profile_data_status = %d",
        pprf_ctx->user_data.update_status, pprf_ctx->user_data.data_status));
    PRINT_START_TIMESTAMP(__func__);

    if (CSPROFILE_IsProcessing())
    {
        EPGE_ERROR_DBG(("CSPROFILE_GenerateProfileIdList: processing is already active"));
        return;
    }
    pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_REJECTED;
    pprf_ctx->user_data.processing_status = OK;
    /* The acquisition caller may remove/release its source after processing;
     * take independent heap ownership and close the file before returning. */
    status = PrepareProfileDataForParsing();
    if (OK == status)
    {
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_HEADER_PARSING;
        status = PauseProfileProcessing();
    }
    if (OK != status)
    {
        FinishProfileProcessing(status, TRUE);
    }

    PRINT_END_TIMESTAMP(__func__);
    EPGE_DBG(("CSPROFILE_GenerateProfileIdList: Exit"));
    EPGE_EXIT_DBG(("CSPROFILE_GenerateProfileIdList"));
}

BOOLEAN CSPROFILE_IsProcessing(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();

    return (CS_PROFILE_STATE_IDLE != context->user_data.next_state) ||
        context->timers.continuation_pending ||
        (NULL != context->buffer_info.binary_data) ||
        (NULL != context->candidate.prf_list) ||
        (CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS == context->user_data.update_status);
}

STATUS CSPROFILE_ProcessPendingUpdates(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();

    if (!pprf_ctx->user_data.reevaluation_pending || CSPROFILE_IsProcessing())
    {
        return OK;
    }
    if (CSACQUISITION_ProfileUpdatePending())
    {
        EPGE_DBG(("CSPROFILE_ProcessPendingUpdates: carousel work has priority"));
        return OK;
    }
    if ((NULL == pprf_ctx->prf_list) || (0 == pprf_ctx->accepted_num_profiles))
    {
        EPGE_DBG(("CSPROFILE_ProcessPendingUpdates: waiting for accepted definitions"));
        return OK;
    }
    return StartProfileEvaluation();
}

/* Called on Bootup (NIT & TDT Acquired). Will be called once only. */
void CSPROFILE_LoadApplicableProfileList(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = NOT_OK;
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};

    EPGE_ENTRY_DBG(("CSPROFILE_LoadApplicableProfileList"));
    status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);
    if ((OK == status) && (channel_seg_info.profiles_count <= EPGE_NV_MAX_CS_APPLICABLE_PROFILES))
    {
        pprf_ctx->applicable_profiles.completed_version = channel_seg_info.profile_version;
        pprf_ctx->applicable_profiles.ids.num_profiles = channel_seg_info.profiles_count;
        memcpy_s(pprf_ctx->applicable_profiles.ids.profile_ids, EPGE_NV_MAX_CS_APPLICABLE_PROFILES,
            channel_seg_info.profile_ids_list, channel_seg_info.profiles_count);
        if (pprf_ctx->applicable_profiles.completed_version != INVALID_PROFILE_VERSION)
        {
            pprf_ctx->user_data.data_status = CS_PROFILE_DATA_STATUS_READY;
        }
        EPGE_DBG(("CSPROFILE_LoadApplicableProfileList: num_profiles = %d",pprf_ctx->applicable_profiles.ids.num_profiles));
    }
    EPGE_EXIT_DBG(("CSPROFILE_LoadApplicableProfileList"));
}

/* Called on STB attribute updates from other Modules (VG, caservicemapping) */
void CSPROFILE_HandleStbAttributeUpdate(_in_ CS_PROFILE_ATTRIBUTE changed_attribute)
{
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
        ((CS_PROFILE_DATA_STATUS_READY == pprf_ctx->user_data.data_status) ||
         ((NULL != pprf_ctx->prf_list) && (0 != pprf_ctx->accepted_num_profiles)) || busy))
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

        EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: update_flag = %d",update_flag));
        if(update_flag == TRUE)
        {
            /* Start timer to handle attribute updates to cover multipuple dates in single operation */
            AttributeUpdateTimer();
        }
    }
    EPGE_EXIT_DBG(("CSPROFILE_HandleStbAttributeUpdate"));
}

/* Called on Event AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT after VG attribute updates & wait time complete */
void CSPROFILE_HandleAttributeUpdate(void *payload)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    EPGE_ENTRY_DBG(("CSPROFILE_HandleAttributeUpdate"));

    EPGE_DBG(("CSPROFILE_HandleAttributeUpdate: cs_profile_data_status = %d",pprf_ctx->user_data.data_status));

    pprf_ctx->user_data.reevaluation_pending = TRUE;
    pprf_ctx->user_data.refresh_required = TRUE;
    CSPROFILE_ProcessPendingUpdates();

    EPGE_EXIT_DBG(("CSPROFILE_HandleAttributeUpdate"));
}

STATUS CSPROFILE_GetApplicableProfiles(_out_ CS_PROFILE_ID_LIST *list)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("CSPROFILE_GetApplicableProfiles"));

    if (NULL == list)
    {
        EPGE_DBG(("CSPROFILE_GetApplicableProfiles: list is NULL"));
        return ERROR;
    }

    if(CS_PROFILE_DATA_STATUS_READY == pprf_ctx->user_data.data_status)
    {
        if (pprf_ctx->applicable_profiles.ids.num_profiles <= EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
        {
            list->num_profiles = pprf_ctx->applicable_profiles.ids.num_profiles;
            memcpy_s(list->profile_ids, sizeof(list->profile_ids),
                pprf_ctx->applicable_profiles.ids.profile_ids, pprf_ctx->applicable_profiles.ids.num_profiles);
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
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;
    UBYTE profile_file[] = PROFILE_BINARY_FILE;

    EPGE_ENTRY_DBG(("CSPROFILE_GetProfileFileInfo"));
    if ((NULL != version) && (NULL != file_name))
    {
        *version = 0xFFFF;
        EPGE_DBG(("CSPROFILE_GetProfileFileInfo: num_profiles = %d",pprf_ctx->applicable_profiles.ids.num_profiles));
        if(pprf_ctx->user_data.data_status == CS_PROFILE_DATA_STATUS_READY) // AP data available
        {
            *version = pprf_ctx->applicable_profiles.completed_version;
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, profile_file);
        }
        else if (NULL != pprf_ctx->prf_list)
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

    if ((CA_CARD_READY == card_status) &&
        ((CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == pprf_ctx->user_data.update_status) ||
         CSPROFILE_IsProcessing() || pprf_ctx->user_data.refresh_required))
    {
        pprf_ctx->user_data.reevaluation_pending = TRUE;
        pprf_ctx->user_data.refresh_required = TRUE;
        CSPROFILE_ProcessPendingUpdates();
    }

    EPGE_EXIT_DBG(("CSPROFILE_HandleCardStatus"));
}

/*********************** static function implementation *******************/

static STATUS AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE type,
    USHORT num_elements, void **ptr)
{
    ULONG element_size = 0;
    STATUS status = NOT_OK;

    if ((NULL == ptr) || (0 == num_elements))
    {
        EPGE_ERROR_DBG(("AllocateMemoryForProfileElements: invalid output/count, type=%d count=%u",
            (int)type, num_elements));
        return NOT_OK;
    }
    switch (type)
    {
        case PROFILE_ELEMENT_TYPE_PRF_DATA_LIST:
            element_size = sizeof(CS_PROFILE_DATA);
            break;
        case PROFILE_ELEMENT_TYPE_PRF_ATTRIBUTE_DATA:
            element_size = sizeof(CS_PROFILE_ATTRIBUTE_DATA);
            break;
        case PROFILE_ELEMENT_TYPE_BOUQUET_ID_LIST:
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

static STATUS PrepareProfileDataForParsing(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = NOT_OK;

    if ((CS_PROFILE_STATE_IDLE != pprf_ctx->user_data.next_state) ||
        (NULL != pprf_ctx->buffer_info.binary_data) ||
        (NULL != pprf_ctx->candidate.prf_list))
    {
        EPGE_ERROR_DBG(("PrepareProfileDataForParsing: parsing data still owned"));
        return NOT_OK;
    }
    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ACQ_COMPLETED;
    status = LOAD_PROFILE_DATA_FROM_RAM(&pprf_ctx->buffer_info.binary_data,
        &pprf_ctx->buffer_info.binary_data_size);
    if ((OK != status) || (0 == pprf_ctx->buffer_info.binary_data_size) ||
        (NULL == pprf_ctx->buffer_info.binary_data))
    {
        EPGE_ERROR_DBG(("PrepareProfileDataForParsing: profile data not available, status=%d data_size=%lu",
            status, pprf_ctx->buffer_info.binary_data_size));
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
        return (OK != status) ? status : NOT_OK;
    }
    return OK;
}

static void CommitProfileData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    CS_PROFILE_DATA *previous = pprf_ctx->prf_list;

    pprf_ctx->user_data.evaluation_cursor = NULL;
    pprf_ctx->prf_list = pprf_ctx->candidate.prf_list;
    pprf_ctx->accepted_num_profiles = pprf_ctx->candidate.received_num_profiles;
    pprf_ctx->header = pprf_ctx->candidate.header;
    /* Retired definitions remain cleanup-owned if releasing them fails. */
    pprf_ctx->candidate.prf_list = previous;
    pprf_ctx->candidate.tail = NULL;
    pprf_ctx->user_data.curr_node = NULL;
}

static STATUS ReleaseProfileCandidateData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_HEADER empty_header = {0, INVALID_PROFILE_VERSION, 0};
    STATUS status = OK;

    pprf_ctx->candidate.tail = NULL;
    pprf_ctx->user_data.curr_node = NULL;
    status = ReleaseProfileData(&pprf_ctx->candidate.prf_list);
    if (OK == status)
    {
        pprf_ctx->candidate.header = empty_header;
        pprf_ctx->candidate.received_num_profiles = 0;
        pprf_ctx->user_data.num_prof_processed = 0;
        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_IDLE;
        pprf_ctx->buffer_info.bytes_read = 0;
    }
    return status;
}

static STATUS ReleaseProfileInputData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;
    STATUS buffer_status = OK;

    status = ReleaseProfileCandidateData();
    buffer_status = DeAllocateMemoryForProfileElements(
        (void **)&pprf_ctx->buffer_info.binary_data);
    if (OK == buffer_status)
    {
        pprf_ctx->buffer_info.binary_data_size = 0;
    }
    if ((OK == status) && (OK == buffer_status))
    {
        return OK;
    }
    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
    EPGE_ERROR_DBG(("ReleaseProfileInputData: cleanup incomplete, candidate_status=%d buffer_status=%d",
        status, buffer_status));
    return (OK != status) ? status : buffer_status;
}

static STATUS ReleaseProfileParsingData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = ReleaseProfileInputData();

    if (OK == status)
    {
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_IDLE;
    }
    return status;
}

static STATUS ParseProfileFileHeader(const UBYTE *profile_binary_data, ULONG profile_binary_data_size,
    BOOLEAN *unchanged)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;
    PROFILE_CANDIDATE_INFO *candidate = &pprf_ctx->candidate;
    PROFILE_BUFFER_INFO *buffer = &pprf_ctx->buffer_info;

    if (NULL == unchanged)
    {
        EPGE_ERROR_DBG(("ParseProfileFileHeader: unchanged output is NULL"));
        return NOT_OK;
    }
    *unchanged = FALSE;
    if ((NULL != candidate->prf_list) ||
        ((NULL != buffer->binary_data) && (profile_binary_data != buffer->binary_data)) ||
        ((CS_PROFILE_STATE_IDLE != pprf_ctx->user_data.next_state) &&
         (CS_PROFILE_STATE_ACQ_COMPLETED != pprf_ctx->user_data.next_state) &&
         (CS_PROFILE_STATE_HEADER_PARSING != pprf_ctx->user_data.next_state)))
    {
        EPGE_ERROR_DBG(("ParseProfileFileHeader: parsing data still owned"));
        return NOT_OK;
    }
    candidate->tail = &candidate->prf_list;
    buffer->bytes_read = 0;
    pprf_ctx->user_data.num_prof_processed = 0;
    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_HEADER_PARSING;

    do {
        if (NULL == profile_binary_data)
        {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ParseProfileFileHeader: profile_binary_data is NULL"));
            break;
        }
        CSPROFILE_EOF_BREAK(profile_binary_data_size, 0,
            (ONE_BYTE + TWO_BYTES + FOUR_BYTES + ONE_BYTE + ONE_BYTE), status);

        ParseProfileHeader(profile_binary_data, &buffer->bytes_read, &candidate->header);
        EPGE_DBG(("ParseProfileFileHeader: record_type = 0x%x, schema = %d, version = %d",
        candidate->header.record_type, candidate->header.schema, candidate->header.version));
        if (!APPLICABLE_PROFILE(candidate->header.record_type, candidate->header.schema))
        {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ParseProfileFileHeader: invalid record type/schema"));
            break;
        }
        if ((NULL != pprf_ctx->prf_list) &&
            (0 != pprf_ctx->accepted_num_profiles) &&
            (candidate->header.version == pprf_ctx->header.version))
        {
            *unchanged = TRUE;
            pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ALL_DONE;
            EPGE_DBG(("ParseProfileFileHeader: same version, not parsing"));
            break;
        }
        CSPROFILE_EOF_BREAK(profile_binary_data_size, buffer->bytes_read, ONE_BYTE, status);
        candidate->received_num_profiles = profile_binary_data[buffer->bytes_read++];

        EPGE_DBG(("ParseProfileFileHeader: received_num_profiles = %d, offset = %d",
            candidate->received_num_profiles, buffer->bytes_read));
        if ((0 == candidate->received_num_profiles) || (candidate->received_num_profiles > CS_MAX_NUM_PROFILE_SUPPORTED))
        {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ParseProfileFileHeader: invalid profile count=%u", candidate->received_num_profiles));
            break;
        }
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_PRF_NODE_PARSING;
        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_NEW_NODE;
    }while(FALSE);

    if (OK != status)
    {
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
    }
    return status;
}

static STATUS ParseProfileNodes(const UBYTE *profile_binary_data, ULONG profile_binary_data_size,
    BOOLEAN *completed)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_CANDIDATE_INFO *candidate = &pprf_ctx->candidate;
    PROFILE_BUFFER_INFO *buffer = &pprf_ctx->buffer_info;
    CS_PROFILE_DATA *profile = NULL;
    STATUS status = OK;

    if (NULL == completed)
    {
        EPGE_ERROR_DBG(("ParseProfileNodes: completed output is NULL"));
        return NOT_OK;
    }
    *completed = FALSE;
    if ((NULL == profile_binary_data) ||
        ((NULL != buffer->binary_data) && (profile_binary_data != buffer->binary_data)) ||
        (CS_PROFILE_STATE_PRF_NODE_PARSING != pprf_ctx->user_data.next_state) ||
        (0 == candidate->received_num_profiles) || (NULL == candidate->tail) ||
        (pprf_ctx->user_data.num_prof_processed > candidate->received_num_profiles))
    {
        EPGE_ERROR_DBG(("ParseProfileNodes: invalid input/parsing state"));
        return NOT_OK;
    }
    if (pprf_ctx->user_data.num_prof_processed == candidate->received_num_profiles)
    {
        *completed = TRUE;
        return OK;
    }

    do {
        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_NEW_NODE;
        status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PRF_DATA_LIST,
            1, (void **)&profile);
        if (OK != status)
        {
            break;
        }
        memset_s(profile, sizeof(*profile), 0, sizeof(*profile));
        *candidate->tail = profile;
        candidate->tail = &profile->next;
        pprf_ctx->user_data.curr_node = profile;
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
        status = ParseProfiletAttributes(profile_binary_data, profile_binary_data_size,
            &buffer->bytes_read, profile);
        if (OK != status)
        {
            break;
        }
        pprf_ctx->user_data.num_prof_processed++;
        *completed = (pprf_ctx->user_data.num_prof_processed == candidate->received_num_profiles);
        pprf_ctx->user_data.node_state = *completed ?
            CS_PROFILE_NODE_STATE_ALL_NODE_DONE : CS_PROFILE_NODE_STATE_NEW_NODE;
    }while(FALSE);

    if (OK != status)
    {
        pprf_ctx->user_data.node_state = CS_PROFILE_NODE_STATE_ATTRIBUTE_ERROR;
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
    }
    return status;
}

static STATUS FinalizeProfileParsing(ULONG profile_binary_data_size)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_CANDIDATE_INFO *candidate = &pprf_ctx->candidate;
    PROFILE_BUFFER_INFO *buffer = &pprf_ctx->buffer_info;

    if ((CS_PROFILE_STATE_PRF_NODE_PARSING != pprf_ctx->user_data.next_state) ||
        (CS_PROFILE_NODE_STATE_ALL_NODE_DONE != pprf_ctx->user_data.node_state) ||
        (0 == candidate->received_num_profiles) || (NULL == candidate->prf_list) ||
        (pprf_ctx->user_data.num_prof_processed != candidate->received_num_profiles))
    {
        EPGE_ERROR_DBG(("FinalizeProfileParsing: candidate is incomplete"));
        return NOT_OK;
    }
    if (buffer->bytes_read != profile_binary_data_size)
    {
        EPGE_ERROR_DBG(("FinalizeProfileParsing: unexpected trailing profile data: offset=%lu file_size=%lu profile_count=%u",
            buffer->bytes_read, profile_binary_data_size, candidate->received_num_profiles));
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
        return NOT_OK;
    }
    EPGE_DBG(("FinalizeProfileParsing: parsed successfully: offset=%lu file_size=%lu profile_count=%u",
        buffer->bytes_read, profile_binary_data_size, candidate->received_num_profiles));
    CommitProfileData();
    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_POP_STB_ATTRIBUTES;
    return OK;
}

static STATUS InitializeProfileEvaluation(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();

    if ((NULL == pprf_ctx->prf_list) || (0 == pprf_ctx->accepted_num_profiles))
    {
        EPGE_ERROR_DBG(("InitializeProfileEvaluation: accepted Profiles are unavailable"));
        return NOT_OK;
    }
    memset_s(&pprf_ctx->working_ids, sizeof(pprf_ctx->working_ids),
        0, sizeof(pprf_ctx->working_ids));
    pprf_ctx->user_data.next_profile_index = 0;
    pprf_ctx->user_data.applicable_profile_count = 0;
    pprf_ctx->user_data.evaluation_cursor = pprf_ctx->prf_list;
    pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS;
    return OK;
}

static STATUS CompareAndPopulateApplicableProfiles(BOOLEAN *completed)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    CS_PROFILE_DATA *profile = NULL;

    if (NULL == completed)
    {
        EPGE_ERROR_DBG(("CompareAndPopulateApplicableProfiles: completed output is NULL"));
        return NOT_OK;
    }
    *completed = FALSE;
    if ((CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS != pprf_ctx->user_data.update_status) ||
        (pprf_ctx->user_data.applicable_profile_count > EPGE_NV_MAX_CS_APPLICABLE_PROFILES))
    {
        EPGE_ERROR_DBG(("CompareAndPopulateApplicableProfiles: invalid evaluation state/count"));
        return NOT_OK;
    }
    if ((NULL == pprf_ctx->user_data.evaluation_cursor) ||
        (EPGE_NV_MAX_CS_APPLICABLE_PROFILES == pprf_ctx->user_data.applicable_profile_count))
    {
        *completed = TRUE;
        return OK;
    }
    profile = pprf_ctx->user_data.evaluation_cursor;
    if (NULL == profile->prf_attr)
    {
        EPGE_ERROR_DBG(("CompareAndPopulateApplicableProfiles: Profile attributes are NULL"));
        return NOT_OK;
    }
    if (CompareAttributes(profile->prf_attr, GET_STB_ATTRIBUTES_INFO()))
    {
        pprf_ctx->working_ids.profile_ids[pprf_ctx->user_data.applicable_profile_count++] =
            profile->prf_attr->profile_id;
    }
    pprf_ctx->user_data.next_profile_index++;
    pprf_ctx->user_data.evaluation_cursor = profile->next;
    *completed = (NULL == profile->next) ||
        (EPGE_NV_MAX_CS_APPLICABLE_PROFILES == pprf_ctx->user_data.applicable_profile_count);
    return OK;
}

static STATUS FinalizeApplicableProfiles(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();

    if ((CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS != pprf_ctx->user_data.update_status) ||
        (pprf_ctx->user_data.applicable_profile_count > EPGE_NV_MAX_CS_APPLICABLE_PROFILES) ||
        ((NULL != pprf_ctx->user_data.evaluation_cursor) &&
         (pprf_ctx->user_data.applicable_profile_count < EPGE_NV_MAX_CS_APPLICABLE_PROFILES)))
    {
        EPGE_ERROR_DBG(("FinalizeApplicableProfiles: evaluation is incomplete"));
        return NOT_OK;
    }
    pprf_ctx->working_ids.num_profiles = pprf_ctx->user_data.applicable_profile_count;
    pprf_ctx->applicable_profiles.ids = pprf_ctx->working_ids;
    pprf_ctx->applicable_profiles.completed_version = pprf_ctx->header.version;
    pprf_ctx->user_data.data_status = CS_PROFILE_DATA_STATUS_READY;
    pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_AP_UPDATE_COMPLETE;
    pprf_ctx->user_data.next_profile_index = 0;
    pprf_ctx->user_data.applicable_profile_count = 0;
    pprf_ctx->user_data.evaluation_cursor = NULL;
    return OK;
}

static void AbortProfileEvaluation(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();

    pprf_ctx->user_data.next_profile_index = 0;
    pprf_ctx->user_data.applicable_profile_count = 0;
    pprf_ctx->user_data.evaluation_cursor = NULL;
    pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED;
    pprf_ctx->user_data.refresh_required = TRUE;
}

static STATUS NotifyProfileProcessingComplete(void)
{
    STATUS status = CSACQUISITION_ProfileProcessingComplete();

    if (OK != status)
    {
        EPGE_ERROR_DBG(("NotifyProfileProcessingComplete: acquisition completion failed, status=%d", status));
    }
    return status;
}

static STATUS StopProfileContinuation(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    BOOLEAN pending = pprf_ctx->timers.continuation_pending;
    ULONG timer_id = pprf_ctx->timers.state_timer_id;
    STATUS status = OK;

    pprf_ctx->timers.continuation_pending = FALSE;
    pprf_ctx->timers.state_timer_id = 0;
    if (pending)
    {
        status = TIMERUTIL_StopTimer(timer_id);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("StopProfileContinuation: timer cancellation failed, status=%d", status));
        }
    }
    return status;
}

static STATUS FinishProfileProcessing(STATUS result, BOOLEAN release_input)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = StopProfileContinuation();
    STATUS cleanup_status = OK;

    if ((OK != result) && (OK == pprf_ctx->user_data.processing_status))
    {
        pprf_ctx->user_data.processing_status = result;
    }
    if ((OK != status) && (OK == pprf_ctx->user_data.processing_status))
    {
        pprf_ctx->user_data.processing_status = status;
    }
    if (OK != result)
    {
        if (CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS == pprf_ctx->user_data.update_status)
        {
            AbortProfileEvaluation();
        }
        else if ((CS_PROFILE_UPDATE_UPDATED == pprf_ctx->user_data.parse_result) &&
            (CS_PROFILE_STATUS_AP_UPDATE_COMPLETE != pprf_ctx->user_data.update_status))
        {
            pprf_ctx->user_data.refresh_required = TRUE;
        }
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
        EPGE_ERROR_DBG(("FinishProfileProcessing: processing failed, status=%d", result));
    }
    if (release_input)
    {
        cleanup_status = ReleaseProfileParsingData();
    }
    else if ((NULL != pprf_ctx->buffer_info.binary_data) ||
        (NULL != pprf_ctx->candidate.prf_list))
    {
        /* A failed early release must remain owned, not be retried inline. */
        cleanup_status = NOT_OK;
    }
    if (OK != cleanup_status)
    {
        pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ABORTED;
        EPGE_ERROR_DBG(("FinishProfileProcessing: parsing ownership retained after cleanup failure"));
        return cleanup_status;
    }
    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_IDLE;
    /* Completion can start another job; preserve this job's result locally. */
    status = pprf_ctx->user_data.processing_status;
    cleanup_status = NotifyProfileProcessingComplete();
    if (OK == cleanup_status)
    {
        cleanup_status = CSPROFILE_ProcessPendingUpdates();
    }
    if ((OK == status) && (OK != cleanup_status))
    {
        status = cleanup_status;
        if ((CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.next_state) &&
            (OK == pprf_ctx->user_data.processing_status))
        {
            pprf_ctx->user_data.processing_status = cleanup_status;
        }
    }
    return status;
}

static STATUS PauseProfileProcessing(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = NOT_OK;

    if (pprf_ctx->timers.continuation_pending ||
        (CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.next_state) ||
        (pprf_ctx->user_data.next_state >= CS_PROFILE_STATE_ALL_DONE))
    {
        EPGE_ERROR_DBG(("PauseProfileProcessing: invalid state or duplicate continuation"));
        return NOT_OK;
    }
    if (0 == ++pprf_ctx->timers.user_ref_id)
    {
        ++pprf_ctx->timers.user_ref_id;
    }
    status = TIMERUTIL_StartTimer(&pprf_ctx->timers.state_timer_id,
        CS_PROFILE_PAUSE_DELAY, PauseProfileTimeoutProc,
        (TAG)(uintptr_t)pprf_ctx->timers.user_ref_id);
    if (OK == status)
    {
        pprf_ctx->timers.continuation_pending = TRUE;
    }
    else
    {
        pprf_ctx->timers.state_timer_id = 0;
        EPGE_ERROR_DBG(("PauseProfileProcessing: timer registration failed, status=%d", status));
    }
    return status;
}

static STATUS PauseProfileTimeoutProc(TAG user_data)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();

    if (!pprf_ctx->timers.continuation_pending ||
        ((ULONG)(uintptr_t)user_data != pprf_ctx->timers.user_ref_id) ||
        (CS_PROFILE_STATE_IDLE == pprf_ctx->user_data.next_state) ||
        (pprf_ctx->user_data.next_state >= CS_PROFILE_STATE_ALL_DONE))
    {
        EPGE_DBG(("PauseProfileTimeoutProc: ignoring stale continuation"));
        return OK;
    }
    /* TIMERUTIL removes the expired registration after this callback returns. */
    pprf_ctx->timers.continuation_pending = FALSE;
    pprf_ctx->timers.state_timer_id = 0;
    CSPROFILE_ProcessProfileBinaryData();
    return OK;
}

static STATUS StartProfileEvaluation(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;

    /* Consume one request before scheduling, so registration failure cannot loop. */
    pprf_ctx->user_data.reevaluation_pending = FALSE;
    pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_UNCHANGED;
    pprf_ctx->user_data.processing_status = OK;
    pprf_ctx->user_data.refresh_required = TRUE;
    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_POP_STB_ATTRIBUTES;
    status = PauseProfileProcessing();
    if (OK != status)
    {
        return FinishProfileProcessing(status, TRUE);
    }
    return OK;
}

static STATUS CSPROFILE_ProcessProfileBinaryData(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;
    BOOLEAN completed = FALSE;
    BOOLEAN unchanged = FALSE;

    EPGE_DBG(("CSPROFILE_ProcessProfileBinaryData: state=%d parsed=%u compared=%u",
        pprf_ctx->user_data.next_state, pprf_ctx->user_data.num_prof_processed,
        pprf_ctx->user_data.next_profile_index));
    switch (pprf_ctx->user_data.next_state)
    {
        case CS_PROFILE_STATE_HEADER_PARSING:
            status = ParseProfileFileHeader(pprf_ctx->buffer_info.binary_data,
                pprf_ctx->buffer_info.binary_data_size, &unchanged);
            if ((OK == status) && unchanged)
            {
                pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_UNCHANGED;
                if ((CS_PROFILE_STATUS_AP_UPDATE_COMPLETE == pprf_ctx->user_data.update_status) &&
                    !pprf_ctx->user_data.refresh_required &&
                    (pprf_ctx->header.version == pprf_ctx->applicable_profiles.completed_version))
                {
                    return FinishProfileProcessing(OK, TRUE);
                }
                pprf_ctx->user_data.next_state = CS_PROFILE_STATE_POP_STB_ATTRIBUTES;
                status = ReleaseProfileInputData();
                if (OK != status)
                {
                    return FinishProfileProcessing(status, FALSE);
                }
            }
            break;

        case CS_PROFILE_STATE_PRF_NODE_PARSING:
            status = ParseProfileNodes(pprf_ctx->buffer_info.binary_data,
                pprf_ctx->buffer_info.binary_data_size, &completed);
            if ((OK == status) && completed)
            {
                status = FinalizeProfileParsing(pprf_ctx->buffer_info.binary_data_size);
                if (OK == status)
                {
                    pprf_ctx->user_data.parse_result = CS_PROFILE_UPDATE_UPDATED;
                    pprf_ctx->user_data.refresh_required = TRUE;
                    status = ReleaseProfileInputData();
                    if (OK != status)
                    {
                        return FinishProfileProcessing(status, FALSE);
                    }
                }
            }
            break;

        case CS_PROFILE_STATE_POP_STB_ATTRIBUTES:
            /* Requests before this snapshot are covered by this fresh pass. */
            pprf_ctx->user_data.reevaluation_pending = FALSE;
            if (TIMEUTIL_IsTimerRunning(&pprf_ctx->timers.attribute_update))
            {
                status = TIMEUTIL_ClearTimer(&pprf_ctx->timers.attribute_update);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("CSPROFILE_ProcessProfileBinaryData: attribute timer cancellation failed, status=%d", status));
                    pprf_ctx->user_data.processing_status = status;
                }
            }
            status = PopulateStbAttributeInfo();
            if (OK != status)
            {
                pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE;
                return FinishProfileProcessing(status, TRUE);
            }
            pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED;
            status = InitializeProfileEvaluation();
            if (OK != status)
            {
                AbortProfileEvaluation();
            }
            else
            {
                pprf_ctx->user_data.refresh_required = FALSE;
                pprf_ctx->user_data.next_state = CS_PROFILE_STATE_COMPARE_ATTRIBUTES;
            }
            break;

        case CS_PROFILE_STATE_COMPARE_ATTRIBUTES:
            status = CompareAndPopulateApplicableProfiles(&completed);
            if ((OK == status) && completed)
            {
                status = FinalizeApplicableProfiles();
                if (OK == status)
                {
                    pprf_ctx->user_data.next_state = CS_PROFILE_STATE_STORE_APPL_PROFILES;
                }
            }
            break;

        case CS_PROFILE_STATE_STORE_APPL_PROFILES:
            status = StoreApplicableProfiles();
            if ((OK != status) && (OK == pprf_ctx->user_data.processing_status))
            {
                pprf_ctx->user_data.processing_status = status;
            }
            pprf_ctx->user_data.next_state = CS_PROFILE_STATE_PARSE_PROMO_TEXT;
            status = OK; /* Preserve promo processing even after a storage failure. */
            break;

        case CS_PROFILE_STATE_PARSE_PROMO_TEXT:
            CSCAMPAIGN_ParsePromoBlockAndPopulateData();
            pprf_ctx->user_data.next_state = CS_PROFILE_STATE_ALL_DONE;
            return FinishProfileProcessing(OK, TRUE);

        default:
            EPGE_ERROR_DBG(("CSPROFILE_ProcessProfileBinaryData: invalid processing state"));
            status = NOT_OK;
            break;
    }
    if (OK == status)
    {
        status = PauseProfileProcessing();
    }
    if (OK != status)
    {
        return FinishProfileProcessing(status, TRUE);
    }
    return OK;
}
static BOOLEAN CompareBouquetIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    BOOLEAN matched = TRUE;

    do
    {
        EPGE_DBG(("CompareBouquetIdAttribute num_bouquet_ids = %d",attribute->num_bouquet_ids));
        if (attribute->num_bouquet_ids != 0)
        {
            if (NULL == attribute->bouquet_id_list)
            {
                matched = FALSE;
                break;
            }
            for (context->list_index = 0; context->list_index < attribute->num_bouquet_ids; context->list_index++)
            {
                if (attribute->bouquet_id_list[context->list_index] == stb_attributes->bouquet_id)
                {
                    break;
                }
            }
            if (context->list_index == attribute->num_bouquet_ids) /* no match */
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareBouquetIdAttribute CS_PROFILE_ATTRIBUTE_BOUQUET_ID matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN CompareZipCodeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    BOOLEAN matched = TRUE;

    do
    {
        EPGE_DBG(("CompareZipCodeAttribute num_zip_codes = %d",attribute->num_zip_codes));
        if (attribute->num_zip_codes != 0)
        {
            if (NULL == attribute->zip_code_list)
            {
                matched = FALSE;
                break;
            }
            for (context->list_index = 0; context->list_index < attribute->num_zip_codes; context->list_index++)
            {
                /*Ignore first two bytes of zip code, as we should not consider
                  first two char which represents state like KA560061 */
                if(TRUE == MatchZipCode(attribute->zip_code_list[context->list_index], (UBYTE *)&stb_attributes->zip_code[2]))
                {
                    break;
                }
            }
            if (context->list_index == attribute->num_zip_codes) // no match
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareZipCodeAttribute CS_PROFILE_ATTRIBUTE_ZIP_CODE matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN ComparePersonalBitAttribute(
    const CS_PROFILE_ATTRIBUTE_DATA *attribute, UBYTE attribute_type)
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

    if (NULL == attribute->pbit_data)
    {
        return FALSE;
    }
    for (group_index = 0; group_index < attribute->num_pbit_data;
         group_index++)
    {
        if (attribute_type == attribute->pbit_data[group_index].bit_number_type)
        {
            row = attribute->pbit_data[group_index].pbit_info_list;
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
            matched = (OK == status) &&
                (((POSITIVE_SIGN == sign) && (TRUE == personal_bit_set)) ||
                 ((NEGATIVE_SIGN == sign) && (FALSE == personal_bit_set)));
            if (FALSE == matched)
            {
                EPGE_DBG(("PersonalBitFailure: profile=%u type=%s bit=%u expected=%u actual=%d status=%d reason=%s",
                    attribute->profile_id, and_group ? "AND" : "OR",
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

static BOOLEAN CompareCAServiceIdAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    STATUS status = OK;
    BOOLEAN is_ca_service_id_authorized = FALSE;
    USHORT slot = 0;
    ULONG ca_service_id = 0;
    BOOLEAN ca_service_id_found = FALSE;
    BOOLEAN matched = TRUE;

    do
    {
        /*Check if any one of the ca service id match the condition (authorized or not authorized)
        Ex: caServiceId : [20012,-20013] -> caServiceID 20012 is authorized OR caServiceID 20013 is not authorized*/
        if (attribute->num_ca_service_Ids > 0)
        {
            if (NULL == attribute->ca_service_ids)
            {
                matched = FALSE;
                break;
            }
            ca_service_id_found = FALSE;
            EPGE_DBG(("CompareCAServiceIdAttribute num_ca_service_Ids = %d",attribute->num_ca_service_Ids));
            for (context->list_index = 0; (context->list_index < attribute->num_ca_service_Ids); context->list_index++)
            {
               // EPGE_DBG(("CompareCAServiceIdAttribute ca_service_id[%d] = 0x%X",context->list_index, attribute->ca_service_ids[context->list_index].ca_service_id));
                /* The First 4096 CA Service ID's (0-4095) are used for Linear channel Authorization */
                if (attribute->ca_service_ids[context->list_index].ca_service_id < 4096)
                {
                    is_ca_service_id_authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(
                        attribute->ca_service_ids[context->list_index].ca_service_id);

                //    EPGE_DBG(("CompareCAServiceIdAttribute: is_ca_service_id_authorized = %d",is_ca_service_id_authorized));

                    if ((TRUE == is_ca_service_id_authorized && POSITIVE_SIGN == attribute->ca_service_ids[context->list_index].sign)
                        || ((FALSE == is_ca_service_id_authorized && NEGATIVE_SIGN == attribute->ca_service_ids[context->list_index].sign)))
                    {
                        break; /*one of the condition matched, break*/
                    }
                }
                else /* Any Ids above 4095 are OPPV slots and has to be retrieved using CaApi_ReadCardSlot*/
                {
                    slot = 0; /*reset slot has it might have increased in previous execution*/
                    while(TRUE) /*ENGAPIVideoguardGetOPPVTable() returns one ca service ID on every call*/
                    {
                        status = ENGAPIVideoguardGetOPPVTable(slot, context->oppv_data, &context->oppv_data_size);

                        /*Error or output_data_size zero: No data returned, stop reading.*/
                        if ((status != OK) || (context->oppv_data_size == 0))
                        {
                            break;
                        }

                        /*read byte from index 4 to index 5 to get 2 byte ca service id from output_data*/
                        ca_service_id = READ_2_BYTES(context->oppv_data, 4);
                        EPGE_DBG(("CompareCAServiceIdAttribute: ENGAPIVideoguardGetOPPVTable ca_service_id = 0x%x",ca_service_id));
                        if (ca_service_id == 0)
                        {
                            EPGE_DBG(("CompareCAServiceIdAttribute End of OPPV slot"));
                            break; /*No ca service id returned, stop reading. End of OPPV slot*/
                        }
                        /*compare only uppser 2 bytes of ca_service_id with  attribute ca service id*/
                        if (ca_service_id == attribute->ca_service_ids[context->list_index].ca_service_id)
                        {
                            ca_service_id_found = TRUE;
                            break;
                        }
                        slot++;
                    }
                    if ((TRUE == ca_service_id_found && POSITIVE_SIGN == attribute->ca_service_ids[context->list_index].sign)
                        || ((FALSE == ca_service_id_found && NEGATIVE_SIGN == attribute->ca_service_ids[context->list_index].sign)))
                    {
                        break; /*one of the condition matched, break out for loop*/
                    }
                }
            }
            if (context->list_index == attribute->num_ca_service_Ids) // no match
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareCAServiceIdAttribute CS_PROFILE_ATTRIBUTE_CASERVICE_ID matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN CompareCAServiceIdAndAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    STATUS status = OK;
    BOOLEAN is_ca_service_id_authorized = FALSE;
    USHORT slot = 0;
    ULONG ca_service_id = 0;
    BOOLEAN ca_service_id_found = FALSE;
    BOOLEAN matched = TRUE;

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
            ca_service_id_found = FALSE;
            EPGE_DBG(("CompareCAServiceIdAndAttribute num_ca_service_Ids_and = %d",attribute->num_ca_service_Ids_and));
            for (context->list_index = 0; (context->list_index < attribute->num_ca_service_Ids_and); context->list_index++)
            {
                //EPGE_DBG(("CompareCAServiceIdAndAttribute ca_service_id[%d] = 0x%X",context->list_index, attribute->ca_service_ids_and[context->list_index].ca_service_id));
                /* The First 4096 CA Service ID's (0-4095) are used for Linear channel Authorization */
                if (attribute->ca_service_ids_and[context->list_index].ca_service_id < 4096)
                {
                    is_ca_service_id_authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(
                        attribute->ca_service_ids_and[context->list_index].ca_service_id);
                  //  EPGE_DBG(("CompareCAServiceIdAndAttribute: is_ca_service_id_authorized = %d",is_ca_service_id_authorized));
                    if ((FALSE == is_ca_service_id_authorized && POSITIVE_SIGN == attribute->ca_service_ids_and[context->list_index].sign)
                        || ((TRUE == is_ca_service_id_authorized && NEGATIVE_SIGN == attribute->ca_service_ids_and[context->list_index].sign)))
                    {
                        break; /*one of the condition not matched, break*/
                    }
                }
                else /* Any Ids above 4095 are OPPV slots and has to be retrieved using CaApi_ReadCardSlot*/
                {
                    slot = 0; /*reset slot has it might have increased in previous execution*/
                    while(TRUE) /*ENGAPIVideoguardGetOPPVTable() returns one ca service ID on every call*/
                    {
                        status = ENGAPIVideoguardGetOPPVTable(slot, context->oppv_data, &context->oppv_data_size);

                        /*Error or output_data_size zero: No data returned, stop reading.*/
                        if ((status != OK) || (context->oppv_data_size == 0))
                        {
                            break;
                        }

                        /*read byte from index 4 to index 5 to get 2 byte ca service id from output_data*/
                        ca_service_id = READ_2_BYTES(context->oppv_data, 4);
                        if (ca_service_id == 0)
                        {
                            EPGE_DBG(("CompareCAServiceIdAndAttribute End of OPPV slot"));
                            break; /*No ca service id returned, stop reading. End of OPPV slot*/
                        }
                        EPGE_DBG(("CompareCAServiceIdAndAttribute: ENGAPIVideoguardGetOPPVTable ca_service_id = 0x%x",ca_service_id));
                        /*compare only uppser 2 bytes of ca_service_id with  attribute ca service id*/
                        if (ca_service_id == (ULONG)attribute->ca_service_ids_and[context->list_index].ca_service_id)
                        {
                            ca_service_id_found = TRUE;
                            break;
                        }
                        slot++;
                    }
                    EPGE_DBG(("CompareCAServiceIdAndAttribute:ca_service_id_found = %d",ca_service_id_found));
                    if ((FALSE == ca_service_id_found && POSITIVE_SIGN == attribute->ca_service_ids_and[context->list_index].sign)
                        || ((TRUE == ca_service_id_found && NEGATIVE_SIGN == attribute->ca_service_ids_and[context->list_index].sign)))
                    {
                        break; /*one of the condition not matched, break out for loop*/
                    }
                }
            }
            if (context->list_index < attribute->num_ca_service_Ids_and) // no match
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("CompareCAServiceIdAndAttribute CS_PROFILE_ATTRIBUTE_CASERVICE_ID matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN ComparePlatformTypeAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    STATUS status = OK;
    UBYTE stb_platform[STB_PLATFORM_LEN + 1] = {0};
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
            status = APPBASE_Itoa(stb_attributes->stb_identity, stb_platform, 16);
            if (OK == status)
            {
                for (context->list_index = 0; context->list_index < attribute->num_platform_type; context->list_index++)
                {
                    if (0 == strncasecmp(attribute->platform_type_list[context->list_index], stb_platform, STB_PLATFORM_LEN))
                    {
                        break;
                    }
                }
            }
            if(context->list_index == attribute->num_platform_type)
            {
                matched = FALSE;
            }
        }
        EPGE_DBG(("ComparePlatformTypeAttribute CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE matched = %d",matched));
    } while (FALSE);

    return matched;
}

static BOOLEAN CompareOtherAttribute(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes)
{
    BOOLEAN matched = TRUE;

    do
    {
        if ((TRUE == matched) && (attribute->box_resolution != BOX_RESOLUTION_UNDEF))
        {
            if (attribute->box_resolution != stb_attributes->box_resolution)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute box resolution not matched"));
            }
        }
        if ((TRUE == matched) && (attribute->dunning_state != DUNNING_STATE_UNDEF))
        {
            if (attribute->dunning_state != stb_attributes->dunning_state)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute dunning state not matched"));
            }
        }
        if ((TRUE == matched) && (attribute->subscription_state != SUBSCRIPTION_STATE_UNDEF))
        {
            if (attribute->subscription_state != stb_attributes->subscription_state)
            {
                matched = FALSE;
                EPGE_DBG(("CompareOtherAttribute subscription state not matched"));
            }
        }
        if ((TRUE == matched) && (attribute->box_profile != BOX_TYPE_UNDEF))
        {
            if (attribute->box_profile != stb_attributes->box_type)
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

static BOOLEAN CompareAttributes(_in_ CS_PROFILE_ATTRIBUTE_DATA *attribute,
    _in_ CS_STB_ATTRIBUTE_INFO *stb_attributes)
{
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT context = {0};
    BOOLEAN matched = FALSE;
    BOOLEAN ca_and_oppv = FALSE;
    BOOLEAN ca_or_oppv = FALSE;

    if ((NULL == attribute) || (NULL == stb_attributes))
    {
        return FALSE;
    }

    ca_and_oppv = ContainsOPPVService(attribute->ca_service_ids_and,
        attribute->num_ca_service_Ids_and);
    ca_or_oppv = ContainsOPPVService(attribute->ca_service_ids,
        attribute->num_ca_service_Ids);

    /* Explicit stages; presence is not an evaluation sequence.
     * A received empty list remains non-applicable, unlike an absent list. */
    matched = TRUE;
    if (attribute->attr_present & CS_PROFILE_PRESENT_OTHER)
    {
        matched = CompareOtherAttribute(attribute, stb_attributes);
    }
    if (matched && (attribute->attr_present & CS_PROFILE_PRESENT_BOUQUET))
    {
        matched = (attribute->num_bouquet_ids > 0) &&
            CompareBouquetIdAttribute(attribute, stb_attributes, &context);
    }
    if (matched && (attribute->attr_present & CS_PROFILE_PRESENT_PLATFORM))
    {
        matched = (attribute->num_platform_type > 0) &&
            ComparePlatformTypeAttribute(attribute, stb_attributes, &context);
    }
    if (matched && (attribute->attr_present & CS_PROFILE_PRESENT_ZIP))
    {
        matched = (attribute->num_zip_codes > 0) &&
            CompareZipCodeAttribute(attribute, stb_attributes, &context);
    }
    if (matched && !ca_and_oppv &&
        (attribute->attr_present & CS_PROFILE_PRESENT_CA_AND))
    {
        matched = (attribute->num_ca_service_Ids_and > 0) &&
            CompareCAServiceIdAndAttribute(attribute, &context);
    }
    if (matched && !ca_or_oppv &&
        (attribute->attr_present & CS_PROFILE_PRESENT_CA))
    {
        matched = (attribute->num_ca_service_Ids > 0) &&
            CompareCAServiceIdAttribute(attribute, &context);
    }
    if (matched && (attribute->attr_present & CS_PROFILE_PRESENT_PBIT_AND))
    {
        matched = ComparePersonalBitAttribute(attribute,
            CS_PROFILE_ATTRIBUTE_BITNUMBERAND);
    }
    if (matched && (attribute->attr_present & CS_PROFILE_PRESENT_PBIT_OR))
    {
        matched = ComparePersonalBitAttribute(attribute,
            CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
    }
    if (matched && ca_and_oppv &&
        (attribute->attr_present & CS_PROFILE_PRESENT_CA_AND))
    {
        matched = CompareCAServiceIdAndAttribute(attribute, &context);
    }
    if (matched && ca_or_oppv &&
        (attribute->attr_present & CS_PROFILE_PRESENT_CA))
    {
        matched = CompareCAServiceIdAttribute(attribute, &context);
    }
    EPGE_DBG(("CompareAttributes: return Applicable = %d", matched));
    return matched;
}

static void ParseProfileHeader(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset,
        _out_ PROFILE_HEADER *header)
{
    PROFILE_HEADER_FIELD field = PROFILE_HEADER_FIELD_RECORD_TYPE;

    if ((NULL == profile_binary_data) || (NULL == offset) || (NULL == header))
    {
        EPGE_ERROR_DBG(("ParseProfiletAttributes:Either profile_binary_data/offset/header is NULL"));
        return;
    }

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
}

static STATUS RejectDuplicateProfileAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    UBYTE attribute_type)
{
    EPGE_ERROR_DBG(("RejectDuplicateProfileAttribute: duplicate attribute[%u] at offset=%lu; aborting Profile processing",
        attribute_type, (unsigned long)(context->offset - ONE_BYTE)));
    return NOT_OK;
}

static STATUS ParseProfileIdAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        EPGE_DBG(("ParseProfileIdAttribute Line = %d local_offset = %d",__LINE__, context->offset));
        profile_attribute_data->profile_id = context->binary_data[context->offset];
        context->offset++;
        EPGE_DBG(("ParseProfileIdAttribute Line = %d local_offset = %d",__LINE__, context->offset));
    } while (FALSE);

    return status;
}

static STATUS ParseBouquetIdAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE cnt = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        EPGE_DBG(("ParseBouquetIdAttribute Line = %d local_offset = %d",__LINE__, context->offset));
        item_cnt = context->binary_data[context->offset];
        if (NULL != profile_attribute_data->bouquet_id_list)
        {
            DeAllocateMemoryForProfileElements((void **)&profile_attribute_data->bouquet_id_list);
        }
        profile_attribute_data->num_bouquet_ids = item_cnt;
        context->offset++;
        EPGE_DBG(("ParseBouquetIdAttribute: num_bouquet_ids = %d",item_cnt));
        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_BOUQUET_ID_LIST,
                item_cnt, (void **)&profile_attribute_data->bouquet_id_list);
            if (OK == status)
            {
                for (cnt =0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, TWO_BYTES, status);
                    APPBASE_GetShortFromByteArray((UBYTE *)&context->binary_data[context->offset], (USHORT *)&profile_attribute_data->bouquet_id_list[cnt]);
                    context->offset+=TWO_BYTES;
                }
            }
        }
        EPGE_DBG(("ParseBouquetIdAttribute Line = %d local_offset = %d",__LINE__, context->offset));
    } while (FALSE);

    return status;
}

static STATUS ParseZipCodeAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE cnt = 0;
    UBYTE string_len = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        EPGE_DBG(("ParseZipCodeAttribute Line = %d local_offset = %d",__LINE__, context->offset));
        item_cnt = context->binary_data[context->offset];
        profile_attribute_data->num_zip_codes = item_cnt;
        if (NULL != profile_attribute_data->zip_code_list)
        {
            DeAllocateMemoryForProfileElements((void **)&profile_attribute_data->zip_code_list);
        }
        context->offset++;
        EPGE_DBG(("ParseZipCodeAttribute: num_zip_codes = %d",item_cnt));
        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_ZIP_CODE_LIST,
                item_cnt, (void **)&profile_attribute_data->zip_code_list);

            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
                    string_len = context->binary_data[context->offset];
                    if (string_len != MAX_ZIPCODE_LENGTH)
                    {
                        EPGE_DBG(("ParseZipCodeAttribute: zip code len issue"));
                        status = NOT_OK;
                        break;
                    }
                    context->offset++; /*skip string_len, as zip code is of fixed size MAX_ZIPCODE_LENGTH*/
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, MAX_ZIPCODE_LENGTH, status);
                    /* copy zip code string */
                    memcpy_s(profile_attribute_data->zip_code_list[cnt], MAX_ZIPCODE_LENGTH,
                        (const void *)&context->binary_data[context->offset], MAX_ZIPCODE_LENGTH);
                    context->offset+=MAX_ZIPCODE_LENGTH;
                }
            }
        }
        EPGE_DBG(("ParseZipCodeAttribute Line = %d local_offset = %d",__LINE__, context->offset));
    } while (FALSE);

    return status;
}

static STATUS ParseCAServiceIdAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE cnt = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        EPGE_DBG(("ParseCAServiceIdAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID start local_offset = %d",context->offset));
        item_cnt = context->binary_data[context->offset];
        profile_attribute_data->num_ca_service_Ids= item_cnt;
        if (NULL != profile_attribute_data->ca_service_ids)
        {
            DeAllocateMemoryForProfileElements((void **)&profile_attribute_data->ca_service_ids);
        }
        context->offset++;
        EPGE_DBG(("ParseCAServiceIdAttribute: num_ca_service_Ids = %d",item_cnt));

        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
                item_cnt, (void **)&profile_attribute_data->ca_service_ids);
            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, (ONE_BYTE + TWO_BYTES), status);
                    profile_attribute_data->ca_service_ids[cnt].sign = context->binary_data[context->offset];
                    context->offset++;
                    APPBASE_GetShortFromByteArray((UBYTE *)&context->binary_data[context->offset], &profile_attribute_data->ca_service_ids[cnt].ca_service_id);
                    context->offset+=TWO_BYTES;
                }
            }
        }
        EPGE_DBG(("ParseCAServiceIdAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID end local_offset = %d",context->offset));
    } while (FALSE);

    return status;
}

static STATUS ParseCAServiceIdAndAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE cnt = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        EPGE_DBG(("ParseCAServiceIdAndAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND start local_offset = %d",context->offset));
        item_cnt = context->binary_data[context->offset];
        profile_attribute_data->num_ca_service_Ids_and= item_cnt;
        if (NULL != profile_attribute_data->ca_service_ids_and)
        {
            DeAllocateMemoryForProfileElements((void **)&profile_attribute_data->ca_service_ids_and);
        }
        context->offset++;
        EPGE_DBG(("ParseCAServiceIdAndAttribute: num_ca_service_Ids_and = %d",item_cnt));

        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
                item_cnt, (void **)&profile_attribute_data->ca_service_ids_and);
            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, (ONE_BYTE + TWO_BYTES), status);
                    profile_attribute_data->ca_service_ids_and[cnt].sign = context->binary_data[context->offset];
                    context->offset++;
                    APPBASE_GetShortFromByteArray((UBYTE *)&context->binary_data[context->offset], &profile_attribute_data->ca_service_ids_and[cnt].ca_service_id);
                    context->offset+=TWO_BYTES;
                }
            }
        }
        EPGE_DBG(("ParseCAServiceIdAndAttribute: CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND end local_offset = %d",context->offset));
    } while (FALSE);

    return status;
}

static STATUS ParsePlatformTypeAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE cnt = 0;
    UBYTE string_len = 0;
    UBYTE item_cnt = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        EPGE_DBG(("ParsePlatformTypeAttribute Line = %d local_offset = %d",__LINE__, context->offset));
        item_cnt = context->binary_data[context->offset];
        profile_attribute_data->num_platform_type = item_cnt;
        if (NULL != profile_attribute_data->platform_type_list)
        {
            DeAllocateMemoryForProfileElements((void **)&profile_attribute_data->platform_type_list);
        }
        context->offset++;
        EPGE_DBG(("ParsePlatformTypeAttribute: num_platform_type = %d",item_cnt));
        if (item_cnt > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PLATFORM_LIST,
                item_cnt, (void **)&profile_attribute_data->platform_type_list);
            if (OK == status)
            {
                for (cnt = 0; cnt < item_cnt; cnt++)
                {
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
                    string_len = context->binary_data[context->offset];
                    context->offset++;
                    if (string_len != MAX_PLATFORM_TYPE_LENGTH)
                    {
                        EPGE_DBG(("ParsePlatformTypeAttribute: platform type len issue"));
                        status = NOT_OK;
                        break;
                    }
                    CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, MAX_PLATFORM_TYPE_LENGTH, status);
                    /* copy platform string */
                    memcpy_s(profile_attribute_data->platform_type_list[cnt], MAX_PLATFORM_TYPE_LENGTH,
                        (const void *)&context->binary_data[context->offset], MAX_PLATFORM_TYPE_LENGTH);
                    context->offset+=MAX_PLATFORM_TYPE_LENGTH;
                    EPGE_DBG(("ParsePlatformTypeAttribute: platform_type = %c%c%c%c",
                        profile_attribute_data->platform_type_list[cnt][0], profile_attribute_data->platform_type_list[cnt][1],
                        profile_attribute_data->platform_type_list[cnt][2],profile_attribute_data->platform_type_list[cnt][3]));
                }
            }
        }
        EPGE_DBG(("ParsePlatformTypeAttribute Line = %d local_offset = %d",__LINE__, context->offset));
    } while (FALSE);

    return status;
}

static STATUS ParseOtherAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE other_attr = 0;
    STATUS status = OK;

    do
    {
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        other_attr = context->binary_data[context->offset];
        context->offset++;
        profile_attribute_data->box_resolution = GET_BOX_RESOLUTION(other_attr, BOX_RESOLUTION_MASK);
        profile_attribute_data->dunning_state = GET_DUNNING_STATE(other_attr, DUNNING_STATE_MASK);
        profile_attribute_data->subscription_state = GET_SUBSCRIPTION_STATE(other_attr, BOX_DEACTIVATION_STATE_MASK);
        profile_attribute_data->box_profile = GET_BOX_TYPE(other_attr, BOX_TYPE_MASK);
    } while (FALSE);

    return status;
}

static STATUS ParsePersonalBitAttribute(PROFILE_ATTRIBUTE_PARSE_CONTEXT *context,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE cnt = 0;
    UBYTE attribute_type = CS_PROFILE_ATTRIBUTE_NONE;
    UBYTE num_item = 0;
    STATUS status = OK;
    UBYTE group_index = 0;
    UBYTE tail_index = 0;
    PERSONAL_BIT_DATA *group = NULL;
    PBIT_POSITION_INFO *row = NULL;

    do
    {
        attribute_type = context->binary_data[context->offset - 1];
        tail_index = (CS_PROFILE_ATTRIBUTE_BITNUMBEROR == attribute_type) ? 0 : 1;
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset, ONE_BYTE, status);
        if ((0 == context->total_num_pbits_values) ||
            (context->personal_bit_attribute_count >= CS_MAX_NUM_PBIT_ROWS_PER_PROFILE))
        {
            status = NOT_OK;
            break;
        }
        num_item = context->binary_data[context->offset++];
        if (((USHORT)context->personal_bit_count + num_item >
             context->total_num_pbits_values) ||
            ((USHORT)context->personal_bit_count + num_item >
             CS_MAX_NUM_PBIT_VALUES_PER_PROFILE))
        {
            status = NOT_OK;
            break;
        }
        CSPROFILE_EOF_BREAK(context->binary_data_size, context->offset,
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
        if (NULL == context->pbit_tails[tail_index])
        {
            group->pbit_info_list = row;
        }
        else
        {
            context->pbit_tails[tail_index]->next = row;
        }
        context->pbit_tails[tail_index] = row;
        group->num_rows++;
        row->num_items = num_item;
        if (num_item > 0)
        {
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PBIT_VALUES,
                num_item, (void **)&row->bit_posi_values);
        }
        if (OK != status)
        {
            break;
        }
        for (cnt = 0; cnt < num_item; cnt++)
        {
            APPBASE_GetShortFromByteArray((UBYTE *)&context->binary_data[context->offset],
                &row->bit_posi_values[cnt]);
            context->offset += TWO_BYTES;
        }
        context->personal_bit_count += num_item;
        context->personal_bit_attribute_count++;
    } while (FALSE);

    return status;
}

static STATUS ParseProfiletAttributes(_in_ const UBYTE *profile_binary_data, _in_ ULONG profile_binary_data_size, _in_out_ ULONG *offset,
                                _out_ CS_PROFILE_DATA *profile)
{
    STATUS status = OK;
    PROFILE_ATTRIBUTE_PARSE_CONTEXT context = {0};
    UBYTE num_attributes = 0;
    UBYTE parsed_attribute_count = 0;
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data = NULL;
    UBYTE attribute_type = CS_PROFILE_ATTRIBUTE_NONE;
    USHORT presence_flag = 0;

    if ((NULL == profile_binary_data) || (NULL == offset) ||
        (NULL == profile) || (NULL == profile->prf_attr))
    {
        EPGE_ERROR_DBG(("ParseProfiletAttributes:Either profile_binary_data/offset/ profile_attribute_data is NULL"));
        return NOT_OK;
    }
    profile_attribute_data = profile->prf_attr;
    context.binary_data = profile_binary_data;
    context.binary_data_size = profile_binary_data_size;
    context.offset = *offset;
    CSPROFILE_EOF_RETURN(profile_binary_data_size, context.offset, TWO_BYTES, NOT_OK);
    EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, context.offset));
    num_attributes = profile_binary_data[context.offset];
    context.offset++;
    profile->entry_info.total_num_attrs = num_attributes;
    EPGE_DBG(("ParseProfiletAttributes: num_attributes = %d",num_attributes));

    profile->entry_info.total_num_pbits_values = profile_binary_data[context.offset];
    context.total_num_pbits_values = profile->entry_info.total_num_pbits_values;
    context.offset++;

    EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, context.offset));
    for (parsed_attribute_count = 0;
         (parsed_attribute_count < num_attributes) && (OK == status);
         parsed_attribute_count++)
    {
        CSPROFILE_EOF_BREAK(profile_binary_data_size, context.offset, ONE_BYTE, status);

        attribute_type = context.binary_data[context.offset++];
        presence_flag = 0;
        switch (attribute_type)
        {
            case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
                presence_flag = CS_PROFILE_PRESENT_ID;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParseProfileIdAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                presence_flag = CS_PROFILE_PRESENT_BOUQUET;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParseBouquetIdAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                presence_flag = CS_PROFILE_PRESENT_ZIP;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParseZipCodeAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                presence_flag = CS_PROFILE_PRESENT_CA;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParseCAServiceIdAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
                presence_flag = CS_PROFILE_PRESENT_CA_AND;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParseCAServiceIdAndAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
                presence_flag = CS_PROFILE_PRESENT_PLATFORM;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParsePlatformTypeAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_OTHER:
                presence_flag = CS_PROFILE_PRESENT_OTHER;
                status = (profile_attribute_data->attr_present & presence_flag) ?
                    RejectDuplicateProfileAttribute(&context, attribute_type) :
                    ParseOtherAttribute(&context, profile_attribute_data);
                break;

            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
            case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
                status = ParsePersonalBitAttribute(&context, profile_attribute_data);
                presence_flag = (CS_PROFILE_ATTRIBUTE_BITNUMBEROR == attribute_type) ?
                    CS_PROFILE_PRESENT_PBIT_OR : CS_PROFILE_PRESENT_PBIT_AND;
                break;

            default:
                EPGE_DBG(("ParseProfiletAttributes: Invalid attribute, fail it"));
                status = NOT_OK;
                break;
        }
        if (OK == status)
        {
            profile_attribute_data->attr_present |= presence_flag;
        }
    }

    *offset = context.offset; /*return back the offset to caller*/
    EPGE_DBG(("ParseProfiletAttributes: status = %d, *offset = %d",status,*offset));

    return status;
}

static STATUS PopulateStbAttributeInfo(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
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

    EPGE_DBG(("PopulateStbAttributeInfo profile_update_status = %d, status = %d",pprf_ctx->user_data.update_status,status));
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
    UBYTE group_index = 0;
    PBIT_POSITION_INFO *row = NULL;
    PBIT_POSITION_INFO *next_row = NULL;

    if (NULL == list)
    {
        EPGE_ERROR_DBG(("ReleaseProfileData: list pointer is NULL"));
        return NOT_OK;
    }
    profile = *list;
    while (NULL != profile)
    {
        next_profile = profile->next;
        attribute = profile->prf_attr;
        if (NULL != attribute)
        {
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->bouquet_id_list))
            {
                return NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->zip_code_list))
            {
                return NOT_OK;
            }
            if (NULL != attribute->pbit_data)
            {
                for (group_index = 0; group_index < attribute->num_pbit_data; group_index++)
                {
                    row = attribute->pbit_data[group_index].pbit_info_list;
                    while (NULL != row)
                    {
                        next_row = row->next;
                        if (OK != DeAllocateMemoryForProfileElements((void **)&row->bit_posi_values))
                        {
                            return NOT_OK;
                        }
                        if (OK != DeAllocateMemoryForProfileElements((void **)&row))
                        {
                            return NOT_OK;
                        }
                        attribute->pbit_data[group_index].pbit_info_list = next_row;
                        row = next_row;
                    }
                }
                if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->pbit_data))
                {
                    return NOT_OK;
                }
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->platform_type_list))
            {
                return NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->ca_service_ids))
            {
                return NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&attribute->ca_service_ids_and))
            {
                return NOT_OK;
            }
            if (OK != DeAllocateMemoryForProfileElements((void **)&profile->prf_attr))
            {
                return NOT_OK;
            }
        }
        if (OK != DeAllocateMemoryForProfileElements((void **)&profile))
        {
            return NOT_OK;
        }
        *list = next_profile;
        profile = next_profile;
    }
    return OK;
}

static STATUS AttributeUpdateTimeoutProc(TIMEUTIL_TIMER *Timer)
{
    STATUS status = ERROR;
    ULONG payload = 0; /*Dummy payload*/

    EPGE_DBG(("AttributeUpdateTimeoutProc: Timer: %p", Timer));
    status = APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, (void *)&payload, sizeof(payload));
    EPGE_DBG(("AttributeUpdateTimeoutProc: return status: %u", status));
    return status;
}

static void AttributeUpdateTimer(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = OK;

    if (!TIMEUTIL_IsTimerRunning(&pprf_ctx->timers.attribute_update))
    {
        pprf_ctx->timers.attribute_update.delay = ATTRIBUTE_HANDLE_WAIT_TIME;
        pprf_ctx->timers.attribute_update.timer_proc = AttributeUpdateTimeoutProc;
        status = TIMEUTIL_SetTimer(&pprf_ctx->timers.attribute_update);
        EPGE_DBG(("AttributeUpdateTimer: TIMEUTIL_SetTimer status = %d",status));
    }
}

static STATUS StoreApplicableProfiles(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    STATUS status = NOT_OK;
    BOOLEAN update = FALSE;
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    UBYTE ap_count = 0;
    UBYTE stored_index = 0;
    BOOLEAN stored_id_matched[EPGE_NV_MAX_CS_APPLICABLE_PROFILES] = {FALSE};

    status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);

    if (OK == status)
    {
        if (pprf_ctx->applicable_profiles.ids.num_profiles != channel_seg_info.profiles_count)
        {
            update = TRUE;
        }
        else if (pprf_ctx->applicable_profiles.completed_version != channel_seg_info.profile_version)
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
                        (pprf_ctx->applicable_profiles.ids.profile_ids[ap_count] ==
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
            channel_seg_info.profiles_count = pprf_ctx->applicable_profiles.ids.num_profiles;
            channel_seg_info.profile_version = pprf_ctx->applicable_profiles.completed_version;
#ifdef SAFEC_LIB_SUPPORT
            status = memcpy_s(channel_seg_info.profile_ids_list, sizeof(channel_seg_info.profile_ids_list),
                pprf_ctx->applicable_profiles.ids.profile_ids, pprf_ctx->applicable_profiles.ids.num_profiles);
            if (EOK != status)
            {
                EPGE_ERROR_DBG(("StoreApplicableProfiles: IDs copy failed, status=%d", status));
                return status;
            }
#else
            memcpy_s(channel_seg_info.profile_ids_list, sizeof(channel_seg_info.profile_ids_list),
                pprf_ctx->applicable_profiles.ids.profile_ids, pprf_ctx->applicable_profiles.ids.num_profiles);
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
