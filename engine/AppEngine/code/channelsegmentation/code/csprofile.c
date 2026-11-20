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
#include "type.h"
#include "device.h"

#include<stdio.h> 
#include <string.h> 
#include <stdint.h>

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
#define PROFILE_EVALUATE_STEPS_PER_SLICE    (32)
#define PROFILE_EVALUATE_DELAY_MS           (10)
#define PROFILE_PARSE_BUFFER_SIZE          (256)
#define PROFILE_PARSE_STEPS_PER_SLICE      (32)
#define PROFILE_PARSE_DELAY_MS             (10)
#define PROFILE_CLEANUP_RETRY_MS            (1000)
#define PROFILE_RELEASE_STEPS_PER_SLICE     (32)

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
}PROFILE_USER_DATA;

typedef struct _APPLICABLE_PROFILES
{
    USHORT completed_version;
    CS_PROFILE_ID_LIST ids;
}APPLICABLE_PROFILES;

typedef struct _PROFILE_TIMERS
{
    TIMEUTIL_TIMER attribute_update;
}PROFILE_TIMERS;

typedef enum _PROFILE_PROCESSING_STATE
{
    PROFILE_PROCESSING_IDLE,
    PROFILE_PROCESSING_PARSING,
    PROFILE_PROCESSING_EVALUATING,
    PROFILE_PROCESSING_CLEANUP
}PROFILE_PROCESSING_STATE;

typedef struct _PROFILE_CONTEXT
{
    PROFILE_HEADER header;
    USHORT num_profiles;
    CS_PROFILE_DATA *prf_list;
    PROFILE_USER_DATA user_data;
    APPLICABLE_PROFILES applicable_profiles;
    PROFILE_TIMERS timers;
    PROFILE_PROCESSING_STATE processing_state;
    BOOLEAN card_removed;
}PROFILE_CONTEXT;

typedef struct _PROFILE_ATTRIBUTE_PARSE_CONTEXT
{
    UBYTE personal_bit_count;
    UBYTE personal_bit_attribute_count;
    UBYTE total_num_pbits_values;
    PBIT_POSITION_INFO *pbit_tails[2];
    PBIT_POSITION_INFO *row;
    UBYTE attribute_type;
    USHORT presence_flag;
    BOOLEAN duplicate;
    UBYTE item_count;
    USHORT item_index;
}PROFILE_ATTRIBUTE_PARSE_CONTEXT;

typedef enum _PROFILE_PARSE_STEP
{
    PROFILE_PARSE_ERROR,
    PROFILE_PARSE_WAIT,
    PROFILE_PARSE_MORE,
    PROFILE_PARSE_DONE
}PROFILE_PARSE_STEP;

typedef enum _PROFILE_PARSE_PHASE
{
    PROFILE_PARSE_HEADER,
    PROFILE_PARSE_PROFILE,
    PROFILE_PARSE_ATTRIBUTE,
    PROFILE_PARSE_ATTRIBUTE_COUNT,
    PROFILE_PARSE_ITEMS,
    PROFILE_PARSE_FINISHED
}PROFILE_PARSE_PHASE;

typedef struct _PROFILE_INPUT
{
    ULONG handle;
    BOOLEAN opened;
    ULONG size;
    ULONG offset;
    UBYTE buffer[PROFILE_PARSE_BUFFER_SIZE];
    ULONG position;
    ULONG available;
    BOOLEAN refilled;
    const UBYTE *memory; /* Borrowed input for the direct parser test seam. */
}PROFILE_INPUT;

typedef enum _PROFILE_RELEASE_STEP
{
    PROFILE_RELEASE_MORE,
    PROFILE_RELEASE_DONE,
    PROFILE_RELEASE_ERROR
}PROFILE_RELEASE_STEP;

typedef enum _PROFILE_RELEASE_STAGE
{
    PROFILE_RELEASE_BOUQUET,
    PROFILE_RELEASE_ZIP,
    PROFILE_RELEASE_PBIT_ROWS,
    PROFILE_RELEASE_PBIT_GROUPS,
    PROFILE_RELEASE_PLATFORM,
    PROFILE_RELEASE_CA_OR,
    PROFILE_RELEASE_CA_AND,
    PROFILE_RELEASE_ATTRIBUTE,
    PROFILE_RELEASE_NODE
}PROFILE_RELEASE_STAGE;

typedef struct _PROFILE_RELEASE_CONTEXT
{
    PROFILE_RELEASE_STAGE stage;
    UBYTE group_index;
}PROFILE_RELEASE_CONTEXT;

typedef struct _PROFILE_PARSE_JOB
{
    PROFILE_INPUT input;
    PROFILE_HEADER header;
    CS_PROFILE_DATA *candidate; /* Candidate until publication, then retired definitions. */
    CS_PROFILE_DATA *tail;
    CS_PROFILE_DATA *profile;
    USHORT num_profiles;
    USHORT profile_index;
    USHORT attribute_index;
    PROFILE_ATTRIBUTE_PARSE_CONTEXT attribute;
    PROFILE_PARSE_PHASE phase;
    CS_PROFILE_UPDATE_RESULT result;
    ULONG timer_id;
    ULONG token; /* Continuation counter preserved across job initialization/reset. */
    BOOLEAN timer_pending;
    BOOLEAN attribute_timer_running;
    BOOLEAN attribute_update_pending;
    BOOLEAN candidate_published;
    PROFILE_RELEASE_CONTEXT cleanup;
}PROFILE_PARSE_JOB;

typedef enum _PROFILE_EVALUATE_STEP
{
    PROFILE_EVALUATE_MORE,
    PROFILE_EVALUATE_DONE,
    PROFILE_EVALUATE_ERROR
}PROFILE_EVALUATE_STEP;

typedef enum _PROFILE_EVALUATE_STAGE
{
    PROFILE_EVALUATE_OTHER,
    PROFILE_EVALUATE_BOUQUET,
    PROFILE_EVALUATE_PLATFORM,
    PROFILE_EVALUATE_ZIP,
    PROFILE_EVALUATE_CLASSIFY_AND,
    PROFILE_EVALUATE_CLASSIFY_OR,
    PROFILE_EVALUATE_LINEAR_AND,
    PROFILE_EVALUATE_LINEAR_OR,
    PROFILE_EVALUATE_PBIT_AND,
    PROFILE_EVALUATE_PBIT_OR,
    PROFILE_EVALUATE_OPPV_AND,
    PROFILE_EVALUATE_OPPV_OR,
    PROFILE_EVALUATE_FINISHED
}PROFILE_EVALUATE_STAGE;

typedef struct _PROFILE_ATTRIBUTE_COMPARE_CONTEXT
{
    PROFILE_EVALUATE_STAGE stage;
    USHORT list_index;
    USHORT oppv_slot;
    const PBIT_POSITION_INFO *row;
    BOOLEAN matched;
    BOOLEAN ca_and_oppv;
    BOOLEAN ca_or_oppv;
    BOOLEAN pbit_started;
    BOOLEAN row_matched;
    UBYTE stb_platform[STB_PLATFORM_LEN + 1];
    UBYTE oppv_data[256];
    ULONG oppv_data_size;
}PROFILE_ATTRIBUTE_COMPARE_CONTEXT;

typedef struct _PROFILE_EVALUATION_JOB
{
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT attribute;
    CS_STB_ATTRIBUTE_INFO stb_attributes;
    CS_PROFILE_ID_LIST ids;
    ULONG timer_id;
    ULONG token; /* Continuation counter preserved across job initialization/reset. */
    BOOLEAN timer_pending;
    BOOLEAN profile_started;
    BOOLEAN attribute_update_pending;
}PROFILE_EVALUATION_JOB;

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
    {CS_PROFILE_DATA_STATUS_NOT_AVAILABLE, CS_PROFILE_STATUS_NONE, 0, NULL, 0, TRUE},
    {INVALID_PROFILE_VERSION, {0}},
    {{0, NULL, NULL}},
    PROFILE_PROCESSING_IDLE, FALSE
};

#define CSPROFILE_GET_CONTEXT() (&f_profile_context)
static CS_STB_ATTRIBUTE_INFO f_stb_attributes = {0};
#define GET_STB_ATTRIBUTES_INFO() (&f_stb_attributes)
static PROFILE_PARSE_JOB f_profile_parse_job = {0};
#define CSPROFILE_GET_PARSE_JOB() (&f_profile_parse_job)
static PROFILE_EVALUATION_JOB f_profile_evaluation_job = {0};
#define CSPROFILE_GET_EVALUATION_JOB() (&f_profile_evaluation_job)

/***************************static function declarations ***********************/
static void PopulateApplicableProfiles(void);
static void ParseProfileHeader(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset,
    _out_ PROFILE_HEADER *header);
static PROFILE_PARSE_STEP ParseProfiletAttributes(PROFILE_PARSE_JOB *job);
static PROFILE_PARSE_STEP ParseProfileStep(PROFILE_PARSE_JOB *job);
static STATUS ProfileParseTimeoutProc(TAG user_data);
static STATUS ScheduleProfileParse(ULONG delay);
static void CompleteProfileParsing(void);
static void ContinueProfileEvaluation(CS_PROFILE_UPDATE_RESULT result);
static PROFILE_EVALUATE_STEP EvaluateAttributeStep(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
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
static BOOLEAN HandleOtherAttributeUpdate(void);
static PROFILE_RELEASE_STEP ReleaseProfileData(CS_PROFILE_DATA **list,
    PROFILE_RELEASE_CONTEXT *cleanup);
static void AttributeUpdateTimer(void);
static STATUS AttributeUpdateTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);
static STATUS ScheduleProfileEvaluation(void);
static void AbortProfileEvaluation(void);
static void FinishProfileProcessing(void);
static STATUS PopulateAPTimeoutProc(TAG user_data);
static void StoreProfileInfo(void);
static STATUS AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE type,
    USHORT num_elements, void **ptr);
static STATUS DeAllocateMemoryForProfileElements(void **ptr);

/***********************Interface implemenation ***************************/

/* Called from CSHandleMHCModuleAcquire() on profile.bin version update &
    card inserted */
void CSPROFILE_GenerateProfileIdList(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();
    ULONG token = job->token;
    STATUS status = NOT_OK;

    if (TRUE == CSPROFILE_IsProcessing())
    {
        CSPROFILE_RetryCleanup();
        EPGE_DBG(("CSPROFILE_GenerateProfileIdList: Profile work is already active"));
        return;
    }
    pprf_ctx->processing_state = PROFILE_PROCESSING_PARSING;
    PRINT_START_TIMESTAMP("ProfileParsing");
#ifdef SAFEC_LIB_SUPPORT
    if (EOK != memset_s(job, sizeof(*job), 0, sizeof(*job)))
    {
        job->token = token;
        EPGE_ERROR_DBG(("CSPROFILE_GenerateProfileIdList: parser job initialization failed"));
        FinishProfileProcessing();
        return;
    }
#else
    memset_s(job, sizeof(*job), 0, sizeof(*job));
#endif
    job->token = token;
    job->attribute_timer_running = TIMEUTIL_IsTimerRunning(&pprf_ctx->timers.attribute_update);
#ifdef FEATURE_TMPFS_SUPPORT
    status = APPBASE_OFSOpen((const UBYTE *)CS_PROFILE_RAM_PATH,
        &job->input.handle, &job->input.size, (UBYTE *)"r");
#else
    EPGE_ERROR_DBG(("CSPROFILE_GenerateProfileIdList: TMPFS is not supported"));
#endif
    if (OK == status)
    {
        job->input.opened = TRUE;
        if ((0 != job->input.size) && (OK == ScheduleProfileParse(PROFILE_PARSE_DELAY_MS)))
        {
            EPGE_DBG(("CSPROFILE_GenerateProfileIdList: scheduled buffered parsing, size=%lu",
                (unsigned long)job->input.size));
            return;
        }
    }
    EPGE_ERROR_DBG(("CSPROFILE_GenerateProfileIdList: cannot start Profile parsing, status=%d size=%lu",
        status, (unsigned long)job->input.size));
    job->phase = PROFILE_PARSE_FINISHED;
    CompleteProfileParsing();
}

BOOLEAN CSPROFILE_IsProcessing(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();

    return (PROFILE_PROCESSING_IDLE != context->processing_state);
}

void CSPROFILE_RetryCleanup(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();

    if ((PROFILE_PROCESSING_CLEANUP == context->processing_state) &&
        !job->timer_pending)
    {
        if (OK != ScheduleProfileParse(PROFILE_CLEANUP_RETRY_MS))
        {
            EPGE_ERROR_DBG(("CSPROFILE_RetryCleanup: Profile cleanup remains blocked"));
        }
    }
}

static void FinishProfileProcessing(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *parse_job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_EVALUATION_JOB *evaluation_job = CSPROFILE_GET_EVALUATION_JOB();

    if (parse_job->input.opened || (NULL != parse_job->candidate) ||
        parse_job->timer_pending || evaluation_job->timer_pending)
    {
        pprf_ctx->processing_state = PROFILE_PROCESSING_CLEANUP;
        EPGE_ERROR_DBG(("FinishProfileProcessing: Profile resources are still owned"));
        return;
    }
    parse_job->profile = NULL;
    parse_job->tail = NULL;
    parse_job->attribute.row = NULL;
    parse_job->attribute.pbit_tails[0] = NULL;
    parse_job->attribute.pbit_tails[1] = NULL;
    evaluation_job->attribute.row = NULL;
    evaluation_job->profile_started = FALSE;
    pprf_ctx->user_data.evaluation_cursor = NULL;
    pprf_ctx->processing_state = PROFILE_PROCESSING_IDLE;
    CSACQUISITION_ProfileProcessingComplete();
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

    EPGE_ENTRY_DBG(("CSPROFILE_HandleStbAttributeUpdate"));
    EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: changed_attribute = %d",changed_attribute));

    ENGAPIVideoguardGetCardStatus(&card_status);

    /* The first evaluation already has its scalar copy, even before IDs are ready. */
    if ((CA_CARD_READY == card_status) &&
        ((CS_PROFILE_DATA_STATUS_READY == pprf_ctx->user_data.data_status) ||
         (PROFILE_PROCESSING_EVALUATING == pprf_ctx->processing_state)))
    {
        switch(changed_attribute)
        {
            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                if ((OK == ENGAPIVideoguardGetBouquetID(&bouquet_id)) &&
                    (bouquet_id != pstb_attr->bouquet_id))
                {
                    pstb_attr->bouquet_id = bouquet_id;
                    update_flag = TRUE;
                }
                break;

            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                if (OK == ENGAPIVideoguardGetZipCode(zip_code))
                {
#ifdef SAFEC_LIB_SUPPORT
                    if (EOK != memcmp_s(zip_code, sizeof(zip_code),
                        pstb_attr->zip_code, MAX_ZIPCODE_STRING_LENGTH,
                        &memdiff))
                    {
                        EPGE_ERROR_DBG(("CSPROFILE_HandleStbAttributeUpdate: ZIP comparison failed"));
                        break;
                    }
#else
                    memdiff = memcmp(zip_code, pstb_attr->zip_code,
                        MAX_ZIPCODE_STRING_LENGTH);
#endif
                    if (0 != memdiff)
                    {
                        memcpy_s(pstb_attr->zip_code, (rsize_t)MAX_ZIPCODE_STRING_LENGTH,
                                zip_code, (rsize_t)MAX_ZIPCODE_STRING_LENGTH);
                        update_flag = TRUE;
                    }
                }
                break;

            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR: /*same case is applicable for any personal bit update*/
                update_flag = TRUE; /*Any personal bit change needs reparsing*/
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                update_flag = TRUE;
                break;

            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE: /*Nothing to handle as this attribute will not change*/
                break;

            case CS_PROFILE_ATTRIBUTE_OTHER: /* handle only dunning and deactivated, remaining will not change */
                update_flag = HandleOtherAttributeUpdate();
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
    PROFILE_PARSE_JOB *parse_job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_EVALUATION_JOB *evaluation_job = CSPROFILE_GET_EVALUATION_JOB();
    EPGE_ENTRY_DBG(("CSPROFILE_HandleAttributeUpdate"));

    EPGE_DBG(("CSPROFILE_HandleAttributeUpdate: cs_profile_data_status = %d",pprf_ctx->user_data.data_status));
    if ((PROFILE_PROCESSING_PARSING == pprf_ctx->processing_state) ||
        (PROFILE_PROCESSING_CLEANUP == pprf_ctx->processing_state))
    {
        parse_job->attribute_update_pending = TRUE;
        return;
    }
    if (PROFILE_PROCESSING_EVALUATING == pprf_ctx->processing_state)
    {
        evaluation_job->attribute_update_pending = TRUE;
        return;
    }
        
    /* Consider repopulating applicable profiles only if it was already available.*/    
    if ((NULL != pprf_ctx->prf_list) &&
       (0 != pprf_ctx->num_profiles) &&
       (CS_PROFILE_DATA_STATUS_READY == pprf_ctx->user_data.data_status) &&
       ((CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED == pprf_ctx->user_data.update_status) ||
       (CS_PROFILE_STATUS_AP_UPDATE_COMPLETE == pprf_ctx->user_data.update_status)))
    {
        PopulateApplicableProfiles();
    }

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
    PROFILE_PARSE_JOB *parse_job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_EVALUATION_JOB *evaluation_job = CSPROFILE_GET_EVALUATION_JOB();
    STATUS status = OK;
    EPGE_ENTRY_DBG(("CSPROFILE_HandleCardStatus"));

    if (CA_CARD_REMOVED == card_status)
    {
        pprf_ctx->card_removed = TRUE;
        pprf_ctx->user_data.data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
        pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE;
        pprf_ctx->user_data.refresh_required = TRUE;
        if (PROFILE_PROCESSING_PARSING == pprf_ctx->processing_state)
        {
            if (parse_job->timer_pending)
            {
                status = TIMERUTIL_StopTimer(parse_job->timer_id);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("CSPROFILE_HandleCardStatus: parser timer cancellation failed status=%d", status));
                }
                parse_job->timer_pending = FALSE;
            }
            parse_job->result = CS_PROFILE_UPDATE_REJECTED;
            parse_job->phase = PROFILE_PARSE_FINISHED;
            CompleteProfileParsing();
        }
        else if (PROFILE_PROCESSING_EVALUATING == pprf_ctx->processing_state)
        {
            if (evaluation_job->timer_pending)
            {
                status = TIMERUTIL_StopTimer(evaluation_job->timer_id);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("CSPROFILE_HandleCardStatus: evaluation timer cancellation failed status=%d", status));
                }
                evaluation_job->timer_pending = FALSE;
            }
            AbortProfileEvaluation();
        }
        return;
    }
    if (CA_CARD_READY == card_status)
    {
        pprf_ctx->card_removed = FALSE;
        if ((PROFILE_PROCESSING_PARSING == pprf_ctx->processing_state) ||
            (PROFILE_PROCESSING_CLEANUP == pprf_ctx->processing_state))
        {
            parse_job->attribute_update_pending = TRUE;
            return;
        }
    }
    if ( (CA_CARD_READY == card_status) && (CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == pprf_ctx->user_data.update_status) )
    {
        if ((PROFILE_PROCESSING_IDLE == pprf_ctx->processing_state) &&
            (NULL != pprf_ctx->prf_list) && (OK == PopulateStbAttributeInfo()))
        {
            PopulateApplicableProfiles();
        }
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


static void ContinueProfileEvaluation(CS_PROFILE_UPDATE_RESULT result)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();
    STATUS status = OK;

    if (pprf_ctx->card_removed)
    {
        pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE;
        FinishProfileProcessing();
        return;
    }
    do
    {
        if (CS_PROFILE_UPDATE_REJECTED == result)
        {
            break;
        }
        if (job->attribute_update_pending)
        {
            pprf_ctx->user_data.refresh_required = TRUE;
        }
        if (CS_PROFILE_UPDATE_UNCHANGED == result)
        {
            /* A repeated delivery must not cancel an active batch or its dirty work. */
            if ((CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS == pprf_ctx->user_data.update_status) ||
                ((CS_PROFILE_STATUS_AP_UPDATE_COMPLETE == pprf_ctx->user_data.update_status) &&
                 (FALSE == pprf_ctx->user_data.refresh_required)))
            {
                break;
            }
        }
        else
        {
            pprf_ctx->user_data.refresh_required = TRUE;
        }

        if (job->attribute_timer_running)
        {
            TIMEUTIL_ClearTimer(&pprf_ctx->timers.attribute_update);
        }
        pprf_ctx->user_data.next_profile_index = 0;
        pprf_ctx->user_data.evaluation_cursor = NULL;
        pprf_ctx->user_data.applicable_profile_count = 0;

        status = PopulateStbAttributeInfo();
        if (OK != status)
        {
            pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE;
            break;
        }

        pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED;
        if ((pprf_ctx->header.version != pprf_ctx->applicable_profiles.completed_version) ||
            (TRUE == pprf_ctx->user_data.refresh_required))
        {
            pprf_ctx->user_data.refresh_required = FALSE;
            PopulateApplicableProfiles();
            return;
        }
    }while(FALSE);

    if (job->attribute_update_pending &&
        (NULL != pprf_ctx->prf_list) && (0 != pprf_ctx->num_profiles) &&
        ((CS_PROFILE_DATA_STATUS_READY == pprf_ctx->user_data.data_status) ||
         (CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == pprf_ctx->user_data.update_status)) &&
        ((CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED == pprf_ctx->user_data.update_status) ||
         (CS_PROFILE_STATUS_AP_UPDATE_COMPLETE == pprf_ctx->user_data.update_status) ||
         (CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == pprf_ctx->user_data.update_status)))
    {
        if ((CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == pprf_ctx->user_data.update_status) &&
            (OK != PopulateStbAttributeInfo()))
        {
            FinishProfileProcessing();
            return;
        }
        PopulateApplicableProfiles();
        return;
    }
    if ((PROFILE_PROCESSING_PARSING == pprf_ctx->processing_state) ||
        (PROFILE_PROCESSING_CLEANUP == pprf_ctx->processing_state))
    {
        FinishProfileProcessing();
    }
}

static PROFILE_PARSE_STEP ReadProfileBytes(PROFILE_INPUT *input, ULONG need,
    const UBYTE **bytes)
{
    ULONG remaining = 0;
    ULONG requested = 0;
    ULONG actual = 0;
    STATUS status = NOT_OK;

    if (FALSE == CSUTIL_HAS_BYTES(input->size, input->offset, need))
    {
        EPGE_ERROR_DBG(("ReadProfileBytes: truncated Profile offset=%lu size=%lu need=%lu",
            (unsigned long)input->offset, (unsigned long)input->size, (unsigned long)need));
        return PROFILE_PARSE_ERROR;
    }
    if (NULL != input->memory)
    {
        *bytes = &input->memory[input->offset];
        return PROFILE_PARSE_DONE;
    }
    if (need > sizeof(input->buffer))
    {
        EPGE_ERROR_DBG(("ReadProfileBytes: invalid read size=%lu", (unsigned long)need));
        return PROFILE_PARSE_ERROR;
    }
    remaining = input->available - input->position;
    if (remaining < need)
    {
        if (input->refilled)
        {
            return PROFILE_PARSE_WAIT;
        }
        if (0 != remaining)
        {
#ifdef SAFEC_LIB_SUPPORT
            if (EOK != memmove_s(input->buffer, sizeof(input->buffer),
                &input->buffer[input->position], remaining))
            {
                EPGE_ERROR_DBG(("ReadProfileBytes: buffer compaction failed"));
                return PROFILE_PARSE_ERROR;
            }
#else
            memmove_s(input->buffer, sizeof(input->buffer),
                &input->buffer[input->position], remaining);
#endif
        }

        input->position = 0;
        input->available = remaining;
        requested = input->size - input->offset - remaining;
        if (requested > sizeof(input->buffer) - remaining)
        {
            requested = sizeof(input->buffer) - remaining;
        }
        actual = requested;
        input->refilled = TRUE;
        status = APPBASE_OFSRead(input->handle, &input->buffer[remaining], &actual);
        if ((OK != status) || (actual != requested))
        {
            EPGE_ERROR_DBG(("ReadProfileBytes: read failed status=%d requested=%lu actual=%lu",
                status, (unsigned long)requested, (unsigned long)actual));
            return PROFILE_PARSE_ERROR;
        }
        input->available += actual;
    }
    *bytes = &input->buffer[input->position];
    return PROFILE_PARSE_DONE;
}

static void ConsumeProfileBytes(PROFILE_INPUT *input, ULONG count)
{
    input->offset += count;
    if (NULL == input->memory)
    {
        input->position += count;
    }
}

static void PublishProfileCandidate(PROFILE_PARSE_JOB *job)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_EVALUATION_JOB *evaluation_job = CSPROFILE_GET_EVALUATION_JOB();
    CS_PROFILE_DATA *retired = context->prf_list;

    context->user_data.evaluation_cursor = NULL;
    evaluation_job->attribute.row = NULL;
    context->prf_list = job->candidate;
    context->num_profiles = job->num_profiles;
    context->header = job->header;
    job->candidate = retired;
    job->candidate_published = TRUE;
}

static STATUS ScheduleProfileParse(ULONG delay)
{
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();
    STATUS status = NOT_OK;

    if (0 == ++job->token)
    {
        ++job->token;
    }
    status = TIMERUTIL_StartTimer(&job->timer_id, delay, ProfileParseTimeoutProc,
        (TAG)(uintptr_t)job->token);
    job->timer_pending = (OK == status);
    if (OK != status)
    {
        EPGE_ERROR_DBG(("ScheduleProfileParse: timer start failed status=%d", status));
    }
    return status;
}

static void CompleteProfileParsing(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();
    CS_PROFILE_UPDATE_RESULT result = CS_PROFILE_UPDATE_REJECTED;
    STATUS status = OK;
    PROFILE_RELEASE_STEP release = PROFILE_RELEASE_MORE;

    context->processing_state = PROFILE_PROCESSING_CLEANUP;
    job->profile = NULL;
    job->tail = NULL;
    job->attribute.row = NULL;
    job->attribute.pbit_tails[0] = NULL;
    job->attribute.pbit_tails[1] = NULL;

    if (job->input.opened)
    {
        status = APPBASE_OFSClose(job->input.handle);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("CompleteProfileParsing: close failed status=%d; retaining input ownership", status));
            job->result = CS_PROFILE_UPDATE_REJECTED;
        }
        else
        {
            job->input.opened = FALSE;
        }
    }
    result = job->result;
    if (!job->input.opened && (CS_PROFILE_UPDATE_UPDATED == result) &&
        !job->candidate_published)
    {
        PublishProfileCandidate(job);
    }
    release = ReleaseProfileData(&job->candidate, &job->cleanup);
    if (job->input.opened || (PROFILE_RELEASE_DONE != release))
    {
        if (OK != ScheduleProfileParse((job->input.opened || (PROFILE_RELEASE_ERROR == release)) ?
            PROFILE_CLEANUP_RETRY_MS : PROFILE_PARSE_DELAY_MS))
        {
            EPGE_ERROR_DBG(("CompleteProfileParsing: cleanup continuation unavailable; Profile cleanup is blocked"));
        }
        return;
    }
    EPGE_DBG(("CompleteProfileParsing: result=%d version=%u profiles=%u offset=%lu size=%lu",
        result, job->header.version, job->num_profiles,
        (unsigned long)job->input.offset, (unsigned long)job->input.size));
    PRINT_END_TIMESTAMP("ProfileParsing");
    ContinueProfileEvaluation(result);
}

static STATUS ProfileParseTimeoutProc(TAG user_data)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_PARSE_STEP step = PROFILE_PARSE_MORE;
    USHORT work = 0;

    if (((PROFILE_PROCESSING_PARSING != context->processing_state) &&
         (PROFILE_PROCESSING_CLEANUP != context->processing_state)) ||
        (FALSE == job->timer_pending) || ((ULONG)(uintptr_t)user_data != job->token))
    {
        return OK;
    }
    /* The dispatcher owns the executing timer; only future timers may be stopped. */
    job->timer_pending = FALSE;
    if (PROFILE_PROCESSING_CLEANUP == context->processing_state)
    {
        CompleteProfileParsing();
        return OK;
    }
    job->input.refilled = FALSE;
    for (work = 0; work < PROFILE_PARSE_STEPS_PER_SLICE; work++)
    {
        step = ParseProfileStep(job);
        if (PROFILE_PARSE_MORE != step)
        {
            break;
        }
    }
    if ((PROFILE_PARSE_ERROR == step) || (PROFILE_PARSE_DONE == step))
    {
        if (PROFILE_PARSE_ERROR == step)
        {
            EPGE_ERROR_DBG(("ProfileParseTimeoutProc: rejected Profile offset=%lu phase=%d",
                (unsigned long)job->input.offset, job->phase));
            job->result = CS_PROFILE_UPDATE_REJECTED;
        }
        job->phase = PROFILE_PARSE_FINISHED;
        CompleteProfileParsing();
    }
    else if (OK != ScheduleProfileParse(PROFILE_PARSE_DELAY_MS))
    {
        job->result = CS_PROFILE_UPDATE_REJECTED;
        job->phase = PROFILE_PARSE_FINISHED;
        CompleteProfileParsing();
    }
    return OK;
}

static PROFILE_PARSE_STEP ParseProfileStep(PROFILE_PARSE_JOB *job)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = PROFILE_PARSE_MORE;
    ULONG offset = 0;
    STATUS status = NOT_OK;
    CS_PROFILE_DATA *profile = NULL;

    switch (job->phase)
    {
        case PROFILE_PARSE_HEADER:
            step = ReadProfileBytes(&job->input, 9, &bytes);
            if (PROFILE_PARSE_DONE != step)
            {
                return step;
            }
            ParseProfileHeader(bytes, &offset, &job->header);
            if (!APPLICABLE_PROFILE(job->header.record_type, job->header.schema))
            {
                return PROFILE_PARSE_ERROR;
            }
            ConsumeProfileBytes(&job->input, offset);
            if ((NULL != context->prf_list) && (0 != context->num_profiles) &&
                (job->header.version == context->header.version))
            {
                EPGE_DBG(("ProfileParsing: unchanged version=%u, skipping remaining payload",
                    job->header.version));
                job->result = CS_PROFILE_UPDATE_UNCHANGED;
                job->phase = PROFILE_PARSE_FINISHED;
                return PROFILE_PARSE_DONE;
            }
            job->num_profiles = bytes[offset];
            ConsumeProfileBytes(&job->input, ONE_BYTE);
            if ((0 == job->num_profiles) || (job->num_profiles > CS_MAX_NUM_PROFILE_SUPPORTED))
            {
                return PROFILE_PARSE_ERROR;
            }
            job->phase = PROFILE_PARSE_PROFILE;
            return PROFILE_PARSE_MORE;

        case PROFILE_PARSE_PROFILE:
            if (job->profile_index == job->num_profiles)
            {
                if (job->input.offset != job->input.size)
                {
                    EPGE_ERROR_DBG(("ParseProfileStep: unexpected trailing Profile data"));
                    return PROFILE_PARSE_ERROR;
                }
                job->result = CS_PROFILE_UPDATE_UPDATED;
                job->phase = PROFILE_PARSE_FINISHED;
                return PROFILE_PARSE_DONE;
            }
            step = ReadProfileBytes(&job->input, TWO_BYTES, &bytes);
            if (PROFILE_PARSE_DONE != step)
            {
                return step;
            }
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PRF_DATA_LIST,
                1, (void **)&profile);
            if (OK != status)
            {
                return PROFILE_PARSE_ERROR;
            }
            memset_s(profile, sizeof(*profile), 0, sizeof(*profile));
            if (NULL == job->tail)
            {
                job->candidate = profile;
            }
            else
            {
                job->tail->next = profile;
            }
            job->tail = profile;
            job->profile = profile;
            status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PRF_ATTRIBUTE_DATA,
                1, (void **)&profile->prf_attr);
            if (OK != status)
            {
                return PROFILE_PARSE_ERROR;
            }
            memset_s(profile->prf_attr, sizeof(*profile->prf_attr), 0, sizeof(*profile->prf_attr));
#ifdef SAFEC_LIB_SUPPORT
            if (EOK != memset_s(&job->attribute, sizeof(job->attribute), 0, sizeof(job->attribute)))
            {
                EPGE_ERROR_DBG(("ParseProfileStep: attribute context initialization failed"));
                return PROFILE_PARSE_ERROR;
            }
#else
            memset_s(&job->attribute, sizeof(job->attribute), 0, sizeof(job->attribute));
#endif
            profile->entry_info.total_num_attrs = bytes[0];
            profile->entry_info.total_num_pbits_values = bytes[1];
            job->attribute.total_num_pbits_values = bytes[1];
            ConsumeProfileBytes(&job->input, TWO_BYTES);
            job->attribute_index = 0;
            job->phase = PROFILE_PARSE_ATTRIBUTE;
            return PROFILE_PARSE_MORE;

        case PROFILE_PARSE_ATTRIBUTE:
        case PROFILE_PARSE_ATTRIBUTE_COUNT:
        case PROFILE_PARSE_ITEMS:
            return ParseProfiletAttributes(job);

        case PROFILE_PARSE_FINISHED:
            return PROFILE_PARSE_DONE;
    }
    EPGE_ERROR_DBG(("ParseProfileStep: invalid parser phase=%d", job->phase));
    return PROFILE_PARSE_ERROR;
}

static void PopulateApplicableProfiles(void)
{
    PROFILE_CONTEXT *pprf_ctx = CSPROFILE_GET_CONTEXT();
    PROFILE_EVALUATION_JOB *job = CSPROFILE_GET_EVALUATION_JOB();
    ULONG token = job->token;

#ifdef SAFEC_LIB_SUPPORT
    if (EOK != memset_s(job, sizeof(*job), 0, sizeof(*job)))
    {
        job->token = token;
        EPGE_ERROR_DBG(("PopulateApplicableProfiles: evaluation initialization failed"));
        AbortProfileEvaluation();
        return;
    }
#else
    memset_s(job, sizeof(*job), 0, sizeof(*job));
#endif
    job->token = token;
    job->stb_attributes = *GET_STB_ATTRIBUTES_INFO();
    pprf_ctx->processing_state = PROFILE_PROCESSING_EVALUATING;
    pprf_ctx->user_data.update_status = CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS;
    pprf_ctx->user_data.next_profile_index = 0;
    pprf_ctx->user_data.applicable_profile_count = 0;
    pprf_ctx->user_data.evaluation_cursor = pprf_ctx->prf_list;
    EPGE_DBG(("PopulateApplicableProfiles: starting sliced evaluation version=%u profiles=%u",
        pprf_ctx->header.version, pprf_ctx->num_profiles));
    if (OK != ScheduleProfileEvaluation())
    {
        AbortProfileEvaluation();
    }
}

static PROFILE_EVALUATE_STEP AdvanceAttributeEvaluation(
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context, BOOLEAN matched)
{
    context->list_index = 0;
    context->oppv_slot = 0;
    context->pbit_started = FALSE;
    context->row = NULL;
    if (!matched)
    {
        context->matched = FALSE;
        context->stage = PROFILE_EVALUATE_FINISHED;
        return PROFILE_EVALUATE_DONE;
    }
    context->stage++;
    return (PROFILE_EVALUATE_FINISHED == context->stage) ?
        PROFILE_EVALUATE_DONE : PROFILE_EVALUATE_MORE;
}

static PROFILE_EVALUATE_STEP ComparePersonalBitAttribute(
    const CS_PROFILE_ATTRIBUTE_DATA *attribute, BOOLEAN and_group,
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    STATUS status = OK;
    UBYTE group_index = 0;
    UBYTE region_block_index = CARD_PERSONAL_AREA_A;
    UBYTE sign = 0;
    USHORT personal_bit = 0;
    BOOLEAN personal_bit_set = FALSE;
    BOOLEAN matched = FALSE;
    BOOLEAN value_valid = FALSE;
    UBYTE attribute_type = and_group ? CS_PROFILE_ATTRIBUTE_BITNUMBERAND : CS_PROFILE_ATTRIBUTE_BITNUMBEROR;
    const char *failure_stage = "mapping";

    if (!context->pbit_started)
    {
        if (NULL != attribute->pbit_data)
        {
            for (group_index = 0; group_index < attribute->num_pbit_data; group_index++)
            {
                if (attribute_type == attribute->pbit_data[group_index].bit_number_type)
                {
                    context->row = attribute->pbit_data[group_index].pbit_info_list;
                    break;
                }
            }
        }
        if (NULL == context->row)
        {
            return AdvanceAttributeEvaluation(context, FALSE);
        }
        context->row_matched = and_group;
        context->pbit_started = TRUE;
        return PROFILE_EVALUATE_MORE;
    }
    if (context->list_index == context->row->num_items)
    {
        if ((and_group && context->row_matched) || (!and_group && !context->row_matched))
        {
            return AdvanceAttributeEvaluation(context, context->row_matched);
        }
        context->row = context->row->next;
        context->list_index = 0;
        context->row_matched = and_group;
        return (NULL == context->row) ?
            AdvanceAttributeEvaluation(context, !and_group) : PROFILE_EVALUATE_MORE;
    }
    if (NULL == context->row->bit_posi_values)
    {
        EPGE_ERROR_DBG(("ComparePersonalBitAttribute: missing bit values"));
        return AdvanceAttributeEvaluation(context, FALSE);
    }
    sign = SIGN_BIT(context->row->bit_posi_values[context->list_index]);
    status = GetAreaAndRelativeBitFromAbsoluteBit(context->row->bit_posi_values[context->list_index],
        &region_block_index, &personal_bit);
    if (OK == status)
    {
        failure_stage = "read";
        status = GetCAPersonalBitStatus(region_block_index, personal_bit,
            &personal_bit_set, &value_valid);
    }
    matched = (OK == status) &&
        (((POSITIVE_SIGN == sign) && personal_bit_set) ||
         ((NEGATIVE_SIGN == sign) && !personal_bit_set));
    if (!matched)
    {
        EPGE_DBG(("PersonalBitFailure: profile=%u type=%s bit=%u expected=%u actual=%d status=%d reason=%s",
            attribute->profile_id, and_group ? "AND" : "OR",
            context->row->bit_posi_values[context->list_index] & 0x7FFF,
            (POSITIVE_SIGN == sign) ? 1 : 0, value_valid ? (int)personal_bit_set : -1,
            status, (OK != status) ? failure_stage : (value_valid ? "mismatch" : "no-data")));
    }
    context->row_matched = matched;
    context->list_index++;
    if ((and_group && !matched) || (!and_group && matched))
    {
        context->list_index = context->row->num_items;
    }
    return PROFILE_EVALUATE_MORE;
}

static PROFILE_EVALUATE_STEP CompareCAServiceAttribute(const CA_SERVICE_DATA *services,
    UBYTE count, BOOLEAN and_group, PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    BOOLEAN authorized = FALSE;
    BOOLEAN matched = FALSE;
    ULONG service_id = 0;
    STATUS status = OK;
    const CA_SERVICE_DATA *service = NULL;

    if ((0 == count) || (NULL == services))
    {
        return AdvanceAttributeEvaluation(context, FALSE);
    }
    service = &services[context->list_index];
    if (service->ca_service_id < 4096)
    {
        authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(service->ca_service_id);
    }
    else
    {
        context->oppv_data_size = 0;
        status = ENGAPIVideoguardGetOPPVTable(context->oppv_slot,
            context->oppv_data, &context->oppv_data_size);
        if (OK != status)
        {
            /* Preserve the existing negative-OPPV no-data/failure policy. */
            EPGE_ERROR_DBG(("CompareCAServiceAttribute: OPPV read failed slot=%u status=%d",
                context->oppv_slot, status));
        }
        else if (0 != context->oppv_data_size)
        {
            if ((context->oppv_data_size < 6) || (context->oppv_data_size > sizeof(context->oppv_data)))
            {
                EPGE_ERROR_DBG(("CompareCAServiceAttribute: invalid OPPV size=%lu",
                    (unsigned long)context->oppv_data_size));
                return PROFILE_EVALUATE_ERROR;
            }
            service_id = READ_2_BYTES(context->oppv_data, 4);
            authorized = (service_id == service->ca_service_id);
            if ((0 != service_id) && !authorized)
            {
                if (0xFFFF == context->oppv_slot)
                {
                    EPGE_ERROR_DBG(("CompareCAServiceAttribute: OPPV slot range exhausted"));
                    return PROFILE_EVALUATE_ERROR;
                }
                context->oppv_slot++;
                return PROFILE_EVALUATE_MORE;
            }
        }
    }
    context->oppv_slot = 0;
    if (and_group)
    {
        matched = !((!authorized && (POSITIVE_SIGN == service->sign)) ||
            (authorized && (NEGATIVE_SIGN == service->sign)));
    }
    else
    {
        matched = (authorized && (POSITIVE_SIGN == service->sign)) ||
            (!authorized && (NEGATIVE_SIGN == service->sign));
    }
    context->list_index++;
    if ((and_group && !matched) || (!and_group && matched))
    {
        return AdvanceAttributeEvaluation(context, matched);
    }
    return (context->list_index == count) ?
        AdvanceAttributeEvaluation(context, and_group) : PROFILE_EVALUATE_MORE;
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

static PROFILE_EVALUATE_STEP EvaluateAttributeStep(const CS_PROFILE_ATTRIBUTE_DATA *attribute,
    const CS_STB_ATTRIBUTE_INFO *stb_attributes, PROFILE_ATTRIBUTE_COMPARE_CONTEXT *context)
{
    BOOLEAN matched = TRUE;
    BOOLEAN and_group = FALSE;
    USHORT presence = 0;
    UBYTE count = 0;
    STATUS status = OK;
    const CA_SERVICE_DATA *services = NULL;

    if ((NULL == attribute) || (NULL == stb_attributes))
    {
        EPGE_ERROR_DBG(("EvaluateAttributeStep: missing Profile or STB attributes"));
        return AdvanceAttributeEvaluation(context, FALSE);
    }
    switch (context->stage)
    {
        case PROFILE_EVALUATE_OTHER:
            return AdvanceAttributeEvaluation(context,
                !(attribute->present_attrs & CS_PROFILE_PRESENT_OTHER) ||
                CompareOtherAttribute(attribute, stb_attributes));

        case PROFILE_EVALUATE_BOUQUET:
            if (!(attribute->present_attrs & CS_PROFILE_PRESENT_BOUQUET))
            {
                return AdvanceAttributeEvaluation(context, TRUE);
            }
            count = attribute->num_bouquet_ids;
            matched = (NULL != attribute->bouquet_id_list) && (0 != count) &&
                (attribute->bouquet_id_list[context->list_index] == stb_attributes->bouquet_id);
            break;

        case PROFILE_EVALUATE_PLATFORM:
            if (!(attribute->present_attrs & CS_PROFILE_PRESENT_PLATFORM))
            {
                return AdvanceAttributeEvaluation(context, TRUE);
            }
            count = attribute->num_platform_type;
            if ((0 != count) && (NULL != attribute->platform_type_list))
            {
                if (0 == context->list_index)
                {
                    status = APPBASE_Itoa(stb_attributes->stb_identity, context->stb_platform, 16);
                    if (OK != status)
                    {
                        EPGE_ERROR_DBG(("EvaluateAttributeStep: platform conversion failed status=%d", status));
                        return PROFILE_EVALUATE_ERROR;
                    }
                }
                matched = (0 == strncasecmp(attribute->platform_type_list[context->list_index],
                    context->stb_platform, STB_PLATFORM_LEN));
            }
            else
            {
                matched = FALSE;
            }
            break;

        case PROFILE_EVALUATE_ZIP:
            if (!(attribute->present_attrs & CS_PROFILE_PRESENT_ZIP))
            {
                return AdvanceAttributeEvaluation(context, TRUE);
            }
            count = attribute->num_zip_codes;
            matched = (NULL != attribute->zip_code_list) && (0 != count) &&
                MatchZipCode(attribute->zip_code_list[context->list_index], &stb_attributes->zip_code[2]);
            break;

        case PROFILE_EVALUATE_CLASSIFY_AND:
        case PROFILE_EVALUATE_CLASSIFY_OR:
            and_group = (PROFILE_EVALUATE_CLASSIFY_AND == context->stage);
            services = and_group ? attribute->ca_service_ids_and : attribute->ca_service_ids;
            count = and_group ? attribute->num_ca_service_Ids_and : attribute->num_ca_service_Ids;
            if ((NULL != services) && (context->list_index < count))
            {
                if (services[context->list_index++].ca_service_id >= 4096)
                {
                    if (and_group)
                    {
                        context->ca_and_oppv = TRUE;
                    }
                    else
                    {
                        context->ca_or_oppv = TRUE;
                    }
                    return AdvanceAttributeEvaluation(context, TRUE);
                }
                if (context->list_index < count)
                {
                    return PROFILE_EVALUATE_MORE;
                }
            }
            return AdvanceAttributeEvaluation(context, TRUE);

        case PROFILE_EVALUATE_LINEAR_AND:
        case PROFILE_EVALUATE_LINEAR_OR:
        case PROFILE_EVALUATE_OPPV_AND:
        case PROFILE_EVALUATE_OPPV_OR:
            and_group = (PROFILE_EVALUATE_LINEAR_AND == context->stage) ||
                (PROFILE_EVALUATE_OPPV_AND == context->stage);
            presence = and_group ? CS_PROFILE_PRESENT_CA_AND : CS_PROFILE_PRESENT_CA;
            matched = and_group ? context->ca_and_oppv : context->ca_or_oppv;
            if (!(attribute->present_attrs & presence) ||
                (matched != ((PROFILE_EVALUATE_OPPV_AND == context->stage) ||
                             (PROFILE_EVALUATE_OPPV_OR == context->stage))))
            {
                return AdvanceAttributeEvaluation(context, TRUE);
            }
            return CompareCAServiceAttribute(
                and_group ? attribute->ca_service_ids_and : attribute->ca_service_ids,
                and_group ? attribute->num_ca_service_Ids_and : attribute->num_ca_service_Ids,
                and_group, context);

        case PROFILE_EVALUATE_PBIT_AND:
        case PROFILE_EVALUATE_PBIT_OR:
            and_group = (PROFILE_EVALUATE_PBIT_AND == context->stage);
            presence = and_group ? CS_PROFILE_PRESENT_PBIT_AND : CS_PROFILE_PRESENT_PBIT_OR;
            return (attribute->present_attrs & presence) ?
                ComparePersonalBitAttribute(attribute, and_group, context) :
                AdvanceAttributeEvaluation(context, TRUE);

        case PROFILE_EVALUATE_FINISHED:
            return PROFILE_EVALUATE_DONE;
        default:
            EPGE_ERROR_DBG(("EvaluateAttributeStep: invalid stage=%d", context->stage));
            return PROFILE_EVALUATE_ERROR;
    }
    if (matched)
    {
        return AdvanceAttributeEvaluation(context, TRUE);
    }
    context->list_index++;
    return (context->list_index >= count) ?
        AdvanceAttributeEvaluation(context, FALSE) : PROFILE_EVALUATE_MORE;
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

static PROFILE_PARSE_STEP SkipDuplicateProfileAttribute(PROFILE_PARSE_JOB *job)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = PROFILE_PARSE_MORE;
    ULONG need = ONE_BYTE;
    UBYTE attribute_type = job->attribute.attribute_type;

    switch (attribute_type)
    {
        case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
        case CS_PROFILE_ATTRIBUTE_OTHER:
            break;

        case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
            need = TWO_BYTES;
            break;
        case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
        case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
            need = ONE_BYTE + TWO_BYTES;
            break;

        case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
        case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
            step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);
            if (PROFILE_PARSE_DONE != step)
            {
                return step;
            }
            need += bytes[0];
            break;

        default:
            EPGE_ERROR_DBG(("SkipDuplicateProfileAttribute: unsupported attribute[%u]", attribute_type));
            return PROFILE_PARSE_ERROR;
    }
    step = ReadProfileBytes(&job->input, need, &bytes);
    if (PROFILE_PARSE_DONE == step)
    {
        ConsumeProfileBytes(&job->input, need);
        job->attribute.item_index++;
    }
    return step;
}

static PROFILE_PARSE_STEP ParseProfileIdAttribute(PROFILE_PARSE_JOB *job,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);

    if (PROFILE_PARSE_DONE == step)
    {
        profile_attribute_data->profile_id = bytes[0];
        ConsumeProfileBytes(&job->input, ONE_BYTE);
        job->attribute.item_index++;
    }
    return step;
}

static PROFILE_PARSE_STEP ParseBouquetIdAttribute(PROFILE_PARSE_JOB *job,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, TWO_BYTES, &bytes);

    if (PROFILE_PARSE_DONE == step)
    {
        APPBASE_GetShortFromByteArray((UBYTE *)bytes,
            &profile_attribute_data->bouquet_id_list[job->attribute.item_index++]);
        ConsumeProfileBytes(&job->input, TWO_BYTES);
    }
    return step;
}

static PROFILE_PARSE_STEP ParseZipCodeAttribute(PROFILE_PARSE_JOB *job,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);

    if (PROFILE_PARSE_DONE != step)
    {
        return step;
    }
    if (MAX_ZIPCODE_LENGTH != bytes[0])
    {
        EPGE_ERROR_DBG(("ParseZipCodeAttribute: invalid ZIP length=%u", bytes[0]));
        return PROFILE_PARSE_ERROR;
    }
    step = ReadProfileBytes(&job->input, ONE_BYTE + MAX_ZIPCODE_LENGTH, &bytes);
    if (PROFILE_PARSE_DONE == step)
    {
        memcpy_s(profile_attribute_data->zip_code_list[job->attribute.item_index++],
            MAX_ZIPCODE_LENGTH, bytes + ONE_BYTE, MAX_ZIPCODE_LENGTH);
        ConsumeProfileBytes(&job->input, ONE_BYTE + MAX_ZIPCODE_LENGTH);
    }
    return step;
}

static PROFILE_PARSE_STEP ParseCAServiceIdAttribute(PROFILE_PARSE_JOB *job,
    CA_SERVICE_DATA *services)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, ONE_BYTE + TWO_BYTES, &bytes);
    CA_SERVICE_DATA *service = NULL;

    if (PROFILE_PARSE_DONE == step)
    {
        service = &services[job->attribute.item_index++];
        service->sign = bytes[0];
        APPBASE_GetShortFromByteArray((UBYTE *)&bytes[1], &service->ca_service_id);
        ConsumeProfileBytes(&job->input, ONE_BYTE + TWO_BYTES);
    }
    return step;
}

static PROFILE_PARSE_STEP ParsePlatformTypeAttribute(PROFILE_PARSE_JOB *job,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);

    if (PROFILE_PARSE_DONE != step)
    {
        return step;
    }
    if (MAX_PLATFORM_TYPE_LENGTH != bytes[0])
    {
        EPGE_ERROR_DBG(("ParsePlatformTypeAttribute: invalid platform length=%u", bytes[0]));
        return PROFILE_PARSE_ERROR;
    }
    step = ReadProfileBytes(&job->input, ONE_BYTE + MAX_PLATFORM_TYPE_LENGTH, &bytes);
    if (PROFILE_PARSE_DONE == step)
    {
        memcpy_s(profile_attribute_data->platform_type_list[job->attribute.item_index++],
            MAX_PLATFORM_TYPE_LENGTH, bytes + ONE_BYTE, MAX_PLATFORM_TYPE_LENGTH);
        ConsumeProfileBytes(&job->input, ONE_BYTE + MAX_PLATFORM_TYPE_LENGTH);
    }
    return step;
}

static PROFILE_PARSE_STEP ParseOtherAttribute(PROFILE_PARSE_JOB *job,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    UBYTE other_attr = 0;
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);

    if (PROFILE_PARSE_DONE == step)
    {
        other_attr = bytes[0];
        ConsumeProfileBytes(&job->input, ONE_BYTE);
        job->attribute.item_index++;
        profile_attribute_data->box_resolution = GET_BOX_RESOLUTION(other_attr, BOX_RESOLUTION_MASK);
        profile_attribute_data->dunning_state = GET_DUNNING_STATE(other_attr, DUNNING_STATE_MASK);
        profile_attribute_data->subscription_state = GET_SUBSCRIPTION_STATE(other_attr, BOX_DEACTIVATION_STATE_MASK);
        profile_attribute_data->box_profile = GET_BOX_TYPE(other_attr, BOX_TYPE_MASK);
    }
    return step;
}

static STATUS StartPersonalBitAttribute(PROFILE_PARSE_JOB *job,
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    PROFILE_ATTRIBUTE_PARSE_CONTEXT *context = &job->attribute;
    UBYTE attribute_type = context->attribute_type;
    UBYTE num_item = context->item_count;
    STATUS status = OK;
    UBYTE group_index = 0;
    UBYTE tail_index = 0;
    PERSONAL_BIT_DATA *group = NULL;
    PBIT_POSITION_INFO *row = NULL;

    do
    {
        tail_index = (CS_PROFILE_ATTRIBUTE_BITNUMBEROR == attribute_type) ? 0 : 1;
        if ((0 == context->total_num_pbits_values) ||
            (context->personal_bit_attribute_count >= CS_MAX_NUM_PBIT_ROWS_PER_PROFILE))
        {
            status = NOT_OK;
            break;
        }
        if (((USHORT)context->personal_bit_count + num_item >
             context->total_num_pbits_values) ||
            ((USHORT)context->personal_bit_count + num_item >
             CS_MAX_NUM_PBIT_VALUES_PER_PROFILE))
        {
            status = NOT_OK;
            break;
        }
        CSPROFILE_EOF_BREAK(job->input.size, job->input.offset,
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
        context->row = row;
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
        context->personal_bit_count += num_item;
        context->personal_bit_attribute_count++;
    } while (FALSE);

    return status;
}

static PROFILE_PARSE_STEP ParsePersonalBitAttribute(PROFILE_PARSE_JOB *job)
{
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, TWO_BYTES, &bytes);

    if (PROFILE_PARSE_DONE == step)
    {
        APPBASE_GetShortFromByteArray((UBYTE *)bytes,
            &job->attribute.row->bit_posi_values[job->attribute.item_index++]);
        ConsumeProfileBytes(&job->input, TWO_BYTES);
    }
    return step;
}

static PROFILE_PARSE_STEP StartProfileAttribute(PROFILE_PARSE_JOB *job)
{
    PROFILE_ATTRIBUTE_PARSE_CONTEXT *context = &job->attribute;
    CS_PROFILE_ATTRIBUTE_DATA *attribute = job->profile->prf_attr;
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);
    STATUS status = OK;

    if (PROFILE_PARSE_DONE != step)
    {
        return step;
    }
    context->item_count = bytes[0];
    context->item_index = 0;
    ConsumeProfileBytes(&job->input, ONE_BYTE);
    if (FALSE == context->duplicate)
    {
        switch (context->attribute_type)
        {
            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                attribute->num_bouquet_ids = context->item_count;
                if (0 != context->item_count)
                {
                    status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_BOUQUET_ID_LIST,
                        context->item_count, (void **)&attribute->bouquet_id_list);
                }
                break;
            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                attribute->num_zip_codes = context->item_count;
                if (0 != context->item_count)
                {
                    status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_ZIP_CODE_LIST,
                        context->item_count, (void **)&attribute->zip_code_list);
                }
                break;
            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                attribute->num_ca_service_Ids = context->item_count;
                if (0 != context->item_count)
                {
                    status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
                        context->item_count, (void **)&attribute->ca_service_ids);
                }
                break;
            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
                attribute->num_ca_service_Ids_and = context->item_count;
                if (0 != context->item_count)
                {
                    status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_CA_SERVICE_LIST,
                        context->item_count, (void **)&attribute->ca_service_ids_and);
                }
                break;
            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
                attribute->num_platform_type = context->item_count;
                if (0 != context->item_count)
                {
                    status = AllocateMemoryForProfileElements(PROFILE_ELEMENT_TYPE_PLATFORM_LIST,
                        context->item_count, (void **)&attribute->platform_type_list);
                }
                break;
            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
            case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
                status = StartPersonalBitAttribute(job, attribute);
                break;
            default:
                EPGE_ERROR_DBG(("StartProfileAttribute: invalid attribute=%u", context->attribute_type));
                return PROFILE_PARSE_ERROR;
        }
    }
    if (OK != status)
    {
        return PROFILE_PARSE_ERROR;
    }
    job->phase = PROFILE_PARSE_ITEMS;
    return PROFILE_PARSE_MORE;
}

static PROFILE_PARSE_STEP ParseProfiletAttributes(PROFILE_PARSE_JOB *job)
{
    PROFILE_ATTRIBUTE_PARSE_CONTEXT *context = &job->attribute;
    CS_PROFILE_ATTRIBUTE_DATA *attribute = job->profile->prf_attr;
    const UBYTE *bytes = NULL;
    PROFILE_PARSE_STEP step = PROFILE_PARSE_MORE;

    if (PROFILE_PARSE_ATTRIBUTE_COUNT == job->phase)
    {
        return StartProfileAttribute(job);
    }
    if (PROFILE_PARSE_ATTRIBUTE == job->phase)
    {
        if (job->attribute_index == job->profile->entry_info.total_num_attrs)
        {
            job->profile_index++;
            job->phase = PROFILE_PARSE_PROFILE;
            return PROFILE_PARSE_MORE;
        }
        step = ReadProfileBytes(&job->input, ONE_BYTE, &bytes);
        if (PROFILE_PARSE_DONE != step)
        {
            return step;
        }
        context->attribute_type = bytes[0];
        ConsumeProfileBytes(&job->input, ONE_BYTE);
        context->presence_flag = 0;
        switch (context->attribute_type)
        {
            case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
                context->presence_flag = CS_PROFILE_PRESENT_ID;
                break;
            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                context->presence_flag = CS_PROFILE_PRESENT_BOUQUET;
                break;
            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                context->presence_flag = CS_PROFILE_PRESENT_ZIP;
                break;
            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                context->presence_flag = CS_PROFILE_PRESENT_CA;
                break;
            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
                context->presence_flag = CS_PROFILE_PRESENT_CA_AND;
                break;
            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
                context->presence_flag = CS_PROFILE_PRESENT_PLATFORM;
                break;
            case CS_PROFILE_ATTRIBUTE_OTHER:
                context->presence_flag = CS_PROFILE_PRESENT_OTHER;
                break;
            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
            case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
                context->presence_flag = (CS_PROFILE_ATTRIBUTE_BITNUMBEROR == context->attribute_type) ?
                    CS_PROFILE_PRESENT_PBIT_OR : CS_PROFILE_PRESENT_PBIT_AND;
                break;
            default:
                EPGE_ERROR_DBG(("ParseProfiletAttributes: invalid attribute=%u", context->attribute_type));
                return PROFILE_PARSE_ERROR;
        }
        context->duplicate = (0 != (attribute->present_attrs & context->presence_flag)) &&
            (CS_PROFILE_ATTRIBUTE_BITNUMBEROR != context->attribute_type) &&
            (CS_PROFILE_ATTRIBUTE_BITNUMBERAND != context->attribute_type);
        context->item_index = 0;
        context->item_count = 1;
        job->phase = ((CS_PROFILE_ATTRIBUTE_PROFILE_ID == context->attribute_type) ||
            (CS_PROFILE_ATTRIBUTE_OTHER == context->attribute_type)) ?
            PROFILE_PARSE_ITEMS : PROFILE_PARSE_ATTRIBUTE_COUNT;
        return PROFILE_PARSE_MORE;
    }
    if (context->item_index == context->item_count)
    {
        attribute->present_attrs |= context->presence_flag;
        job->attribute_index++;
        job->phase = PROFILE_PARSE_ATTRIBUTE;
        return PROFILE_PARSE_MORE;
    }
    if (context->duplicate)
    {
        step = SkipDuplicateProfileAttribute(job);
    }
    else
    {
        switch (context->attribute_type)
        {
            case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
                step = ParseProfileIdAttribute(job, attribute);
                break;
            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                step = ParseBouquetIdAttribute(job, attribute);
                break;
            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                step = ParseZipCodeAttribute(job, attribute);
                break;
            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                step = ParseCAServiceIdAttribute(job, attribute->ca_service_ids);
                break;
            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
                step = ParseCAServiceIdAttribute(job, attribute->ca_service_ids_and);
                break;
            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
                step = ParsePlatformTypeAttribute(job, attribute);
                break;
            case CS_PROFILE_ATTRIBUTE_OTHER:
                step = ParseOtherAttribute(job, attribute);
                break;
            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
            case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
                step = ParsePersonalBitAttribute(job);
                break;
            default:
                EPGE_ERROR_DBG(("ParseProfiletAttributes: invalid item attribute=%u", context->attribute_type));
                return PROFILE_PARSE_ERROR;
        }
    }
    return (PROFILE_PARSE_DONE == step) ? PROFILE_PARSE_MORE : step;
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
    int32_t memdiff = 0;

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
        int compare_status = memcmp_s(str, MAX_ZIPCODE_LENGTH,
            pattern, cnt, &memdiff);
        if (EOK != compare_status)
        {
            EPGE_ERROR_DBG(("MatchZipCode: comparison failed, status = %d", compare_status));
            return FALSE;
        }
#else
        memdiff = memcmp(str, pattern, cnt);
#endif
        match_found = (0 == memdiff);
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

static BOOLEAN HandleOtherAttributeUpdate(void)
{
    CS_STB_ATTRIBUTE_INFO *pstb_attr = GET_STB_ATTRIBUTES_INFO();
    BOOLEAN updated = FALSE;
    UBYTE subscription_state = SUBSCRIPTION_STATE_UNDEF;
    UBYTE dunning_state = DUNNING_STATE_UNDEF;

    if (OK == GetSubscriptionState(&subscription_state))
    {
        if (pstb_attr->subscription_state != subscription_state )
        {
            pstb_attr->subscription_state = subscription_state;
            updated = TRUE;
        }
    }
    if (OK == GetBoxDunningState(&dunning_state))
    {
        if (pstb_attr->dunning_state != dunning_state)
        {
            pstb_attr->dunning_state = dunning_state;
            updated = TRUE;
        }
    }

    return updated;
}

static PROFILE_RELEASE_STEP ReleaseProfileData(CS_PROFILE_DATA **list,
    PROFILE_RELEASE_CONTEXT *cleanup)
{
    CS_PROFILE_DATA *profile = NULL;
    CS_PROFILE_DATA *next_profile = NULL;
    CS_PROFILE_ATTRIBUTE_DATA *attribute = NULL;
    USHORT work = 0;
    STATUS status = OK;
    PBIT_POSITION_INFO *row = NULL;
    PBIT_POSITION_INFO *next_row = NULL;

    if ((NULL == list) || (NULL == cleanup))
    {
        EPGE_ERROR_DBG(("ReleaseProfileData: missing list or cleanup context"));
        return PROFILE_RELEASE_ERROR;
    }
    for (work = 0; (work < PROFILE_RELEASE_STEPS_PER_SLICE) && (NULL != *list); work++)
    {
        profile = *list;
        attribute = profile->prf_attr;
        if (NULL == attribute)
        {
            cleanup->stage = PROFILE_RELEASE_NODE;
        }
        switch (cleanup->stage)
        {
            case PROFILE_RELEASE_BOUQUET:
                status = DeAllocateMemoryForProfileElements((void **)&attribute->bouquet_id_list);
                break;
            case PROFILE_RELEASE_ZIP:
                status = DeAllocateMemoryForProfileElements((void **)&attribute->zip_code_list);
                break;
            case PROFILE_RELEASE_PBIT_ROWS:
                if ((NULL != attribute->pbit_data) && (cleanup->group_index < attribute->num_pbit_data))
                {
                    row = attribute->pbit_data[cleanup->group_index].pbit_info_list;
                    if (NULL == row)
                    {
                        cleanup->group_index++;
                        continue;
                    }
                    if (NULL != row->bit_posi_values)
                    {
                        status = DeAllocateMemoryForProfileElements((void **)&row->bit_posi_values);
                    }
                    else
                    {
                        next_row = row->next;
                        status = DeAllocateMemoryForProfileElements(
                            (void **)&attribute->pbit_data[cleanup->group_index].pbit_info_list);
                        if (OK == status)
                        {
                            attribute->pbit_data[cleanup->group_index].pbit_info_list = next_row;
                        }
                    }
                    if (OK != status) return PROFILE_RELEASE_ERROR;
                    continue;
                }
                break;
            case PROFILE_RELEASE_PBIT_GROUPS:
                status = DeAllocateMemoryForProfileElements((void **)&attribute->pbit_data);
                break;
            case PROFILE_RELEASE_PLATFORM:
                status = DeAllocateMemoryForProfileElements((void **)&attribute->platform_type_list);
                break;
            case PROFILE_RELEASE_CA_OR:
                status = DeAllocateMemoryForProfileElements((void **)&attribute->ca_service_ids);
                break;
            case PROFILE_RELEASE_CA_AND:
                status = DeAllocateMemoryForProfileElements((void **)&attribute->ca_service_ids_and);
                break;
            case PROFILE_RELEASE_ATTRIBUTE:
                status = DeAllocateMemoryForProfileElements((void **)&profile->prf_attr);
                break;
            case PROFILE_RELEASE_NODE:
                next_profile = profile->next;
                status = DeAllocateMemoryForProfileElements((void **)list);
                if (OK != status) return PROFILE_RELEASE_ERROR;
                *list = next_profile;
                cleanup->stage = PROFILE_RELEASE_BOUQUET;
                cleanup->group_index = 0;
                continue;
            default:
                EPGE_ERROR_DBG(("ReleaseProfileData: invalid cleanup stage=%d", cleanup->stage));
                return PROFILE_RELEASE_ERROR;
        }
        if (OK != status) return PROFILE_RELEASE_ERROR;
        cleanup->stage++;
    }
    return (NULL == *list) ? PROFILE_RELEASE_DONE : PROFILE_RELEASE_MORE;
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

static void AbortProfileEvaluation(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_EVALUATION_JOB *job = CSPROFILE_GET_EVALUATION_JOB();

    job->timer_pending = FALSE;
    job->profile_started = FALSE;
    job->attribute.row = NULL;
    context->user_data.refresh_required = TRUE;
    if (CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE != context->user_data.update_status)
    {
        context->user_data.update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED;
    }
    context->user_data.next_profile_index = 0;
    context->user_data.applicable_profile_count = 0;
    context->user_data.evaluation_cursor = NULL;
    FinishProfileProcessing();
}

static STATUS PopulateAPTimeoutProc(TAG user_data)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_EVALUATION_JOB *job = CSPROFILE_GET_EVALUATION_JOB();
    PROFILE_EVALUATE_STEP step = PROFILE_EVALUATE_MORE;
    USHORT work = 0;
    CS_PROFILE_DATA *profile = NULL;

    if ((PROFILE_PROCESSING_EVALUATING != context->processing_state) ||
        !job->timer_pending || ((ULONG)(uintptr_t)user_data != job->token))
    {
        return OK;
    }
    job->timer_pending = FALSE;
    for (work = 0; (work < PROFILE_EVALUATE_STEPS_PER_SLICE) &&
         (NULL != context->user_data.evaluation_cursor) &&
         (job->ids.num_profiles < EPGE_NV_MAX_CS_APPLICABLE_PROFILES); work++)
    {
        profile = context->user_data.evaluation_cursor;
        if (!job->profile_started)
        {
#ifdef SAFEC_LIB_SUPPORT
            if (EOK != memset_s(&job->attribute, sizeof(job->attribute), 0, sizeof(job->attribute)))
            {
                EPGE_ERROR_DBG(("PopulateAPTimeoutProc: attribute context initialization failed"));
                AbortProfileEvaluation();
                return OK;
            }
#else
            memset_s(&job->attribute, sizeof(job->attribute), 0, sizeof(job->attribute));
#endif
            job->attribute.matched = TRUE;
            job->profile_started = TRUE;
            continue;
        }
        step = EvaluateAttributeStep(profile->prf_attr, &job->stb_attributes, &job->attribute);
        if (PROFILE_EVALUATE_ERROR == step)
        {
            AbortProfileEvaluation();
            return OK;
        }
        if (PROFILE_EVALUATE_DONE == step)
        {
            if (job->attribute.matched)
            {
                job->ids.profile_ids[job->ids.num_profiles++] = profile->prf_attr->profile_id;
            }
            context->user_data.applicable_profile_count = job->ids.num_profiles;
            context->user_data.next_profile_index++;
            context->user_data.evaluation_cursor = profile->next;
            job->profile_started = FALSE;
        }
    }
    if ((NULL != context->user_data.evaluation_cursor) &&
        (job->ids.num_profiles < EPGE_NV_MAX_CS_APPLICABLE_PROFILES))
    {
        if (OK != ScheduleProfileEvaluation())
        {
            AbortProfileEvaluation();
        }
        return OK;
    }
    context->applicable_profiles.ids = job->ids;
    context->applicable_profiles.completed_version = context->header.version;
    context->user_data.data_status = CS_PROFILE_DATA_STATUS_READY;
    context->user_data.update_status = CS_PROFILE_STATUS_AP_UPDATE_COMPLETE;
    context->user_data.refresh_required = FALSE;
    StoreProfileInfo();
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    EPGE_DBG(("PopulateApplicableProfiles completed: f_ap_profile_id_counter = %u",
        job->ids.num_profiles));
    context->user_data.next_profile_index = 0;
    context->user_data.applicable_profile_count = 0;
    context->user_data.evaluation_cursor = NULL;
    if (job->attribute_update_pending)
    {
        PopulateApplicableProfiles();
    }
    else
    {
        FinishProfileProcessing();
    }
    return OK;
}

static STATUS ScheduleProfileEvaluation(void)
{
    PROFILE_EVALUATION_JOB *job = CSPROFILE_GET_EVALUATION_JOB();
    STATUS status = NOT_OK;

    if (0 == ++job->token)
    {
        ++job->token;
    }
    status = TIMERUTIL_StartTimer(&job->timer_id, PROFILE_EVALUATE_DELAY_MS,
        PopulateAPTimeoutProc, (TAG)(uintptr_t)job->token);
    job->timer_pending = (OK == status);
    if (OK != status)
    {
        EPGE_ERROR_DBG(("ScheduleProfileEvaluation: timer start failed status=%d", status));
    }
    return status;
}

static void StoreProfileInfo(void)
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
            memcpy_s(channel_seg_info.profile_ids_list , sizeof(channel_seg_info.profile_ids_list),
                pprf_ctx->applicable_profiles.ids.profile_ids, pprf_ctx->applicable_profiles.ids.num_profiles);
            status = STORAGE_API_PutChannelSegmentationInfo(&channel_seg_info);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("StoreProfileInfo: storage write failed, status=%d", status));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("StoreProfileInfo: storage read failed, status=%d", status));
    }
    EPGE_DBG(("StoreProfileInfo: update = %d, status = %d",update, status));
}
