/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * @file csprofile_test_support.c
 * @brief Test support translation unit for csprofile.c L1 tests.
 *
 * This file includes csprofile.c directly in this translation unit so that
 * CSPROFILE_ResetForTest() can access csprofile.c's private context
 * and static helpers to
 * reset module state without modifying the production source.
 *
 * It is compiled INSTEAD OF the production csprofile.c (see CMakeLists.txt).
 * Because the reset helper lives in the same translation unit as the included
 * source, the file-scope statics are directly visible to it -- no "#define
 * static" trick is required.
 */

#define CSPROFILE_HandleCardStatus CSPROFILE_HandleCardStatus_Impl
#define CSUTIL_GetFileData CSPROFILE_Test_GetFileData
#define CSACQUISITION_TriggerProfileModuleCollection CSPROFILE_Test_Collect
#define CSCAMPAIGN_ParsePromoBlockAndPopulateData CSPROFILE_Test_ParsePromoBlockAndPopulateData
#define CSACQUISITION_ProfileProcessingComplete CSPROFILE_Test_CSACQUISITION_ProfileProcessingComplete
#define CSACQUISITION_ProfileUpdatePending CSPROFILE_Test_AcquisitionPending
#define TIMERUTIL_StartTimer CSPROFILE_Test_StartTimer
#define TIMERUTIL_StopTimer CSPROFILE_Test_StopTimer
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"  /* NOLINT */
#undef CSACQUISITION_TriggerProfileModuleCollection
#undef CSCAMPAIGN_ParsePromoBlockAndPopulateData
#undef CSACQUISITION_ProfileProcessingComplete
#undef CSACQUISITION_ProfileUpdatePending
#undef TIMERUTIL_StartTimer
#undef TIMERUTIL_StopTimer
#undef CSPROFILE_HandleCardStatus

#include <string.h>

static STATUS f_last_profile_parse_status_for_test = NOT_OK;
static ULONG f_profile_promo_calls_for_test = 0;
static ULONG f_profile_completion_calls_for_test = 0;
static ULONG f_profile_collection_requests_for_test = 0;

void CSPROFILE_Test_Collect(void)
{
    ++f_profile_collection_requests_for_test;
}

ULONG CSPROFILE_GetCollectionRequestsForTest(void)
{
    return f_profile_collection_requests_for_test;
}

STATUS CSPROFILE_Test_AcquisitionComplete(void);

STATUS CSPROFILE_Test_CSACQUISITION_ProfileProcessingComplete(void)
{
    ++f_profile_completion_calls_for_test;
    return CSPROFILE_Test_AcquisitionComplete();
}

ULONG CSPROFILE_GetCompletionCallsForTest(void)
{
    return f_profile_completion_calls_for_test;
}

BOOLEAN CSPROFILE_GetReevaluationPendingForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->user_data.stb_attr_changed;
}

void CSCAMPAIGN_ParsePromoBlockAndPopulateData(void);

void CSPROFILE_Test_ParsePromoBlockAndPopulateData(void)
{
    ++f_profile_promo_calls_for_test;
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
}

ULONG CSPROFILE_GetPromoCallsForTest(void)
{
    return f_profile_promo_calls_for_test;
}

STATUS CSPROFILE_StoreProfileInfoForTest(void)
{
    return StoreApplicableProfiles();
}

STATUS CSPROFILE_InitializeEvaluationForTest(void)
{
    return InitializeProfileCompare();
}

STATUS CSPROFILE_CompareProfileForTest(BOOLEAN *completed)
{
    return CompareAndPopulateApplicableProfiles(completed);
}

STATUS CSPROFILE_FinalizeEvaluationForTest(void)
{
    return CopyApplProfilesToMaster();
}

STATUS CSPROFILE_GetSubscriptionStateForTest(UBYTE *subscription_state)
{
    return GetSubscriptionState(subscription_state);
}

STATUS CSPROFILE_RequireBytesBreakForTest(ULONG size, ULONG offset, ULONG need, BOOLEAN *continued)
{
    STATUS status = OK;

    *continued = FALSE;
    do
    {
        CSPROFILE_EOF_BREAK(size, offset, need, status);
        *continued = TRUE;
    } while (FALSE);
    return status;
}

STATUS CSPROFILE_RequireBytesReturnForTest(ULONG size, ULONG offset, ULONG need, BOOLEAN *continued)
{
    *continued = FALSE;
    CSPROFILE_EOF_RETURN(size, offset, need, NOT_OK);
    *continued = TRUE;
    return OK;
}

BOOLEAN CSPROFILE_MatchZipCodeForTest(const UBYTE *str, const UBYTE *pattern)
{
    return MatchZipCode(str, pattern);
}

BOOLEAN CSPROFILE_CompareAttributesForTest(CS_PROFILE_ATTRIBUTE_DATA *attribute, CS_STB_ATTRIBUTE_INFO *stb_attributes)
{
    CS_STB_ATTRIBUTE_INFO saved = *GET_STB_ATTRIBUTES_INFO();
    BOOLEAN matched;
    *GET_STB_ATTRIBUTES_INFO() = *stb_attributes;
    matched = CompareAttributes(attribute);
    *GET_STB_ATTRIBUTES_INFO() = saved;
    return matched;
}

const CS_PROFILE_DATA *CSPROFILE_GetProfilesForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->prf_master.prf_list;
}

STATUS CSPROFILE_PrepareParsingForTest(void)
{
    PROFILE_BUFFER_INFO *buffer = &CSPROFILE_GET_CONTEXT()->buffer_info;
    if (NULL != buffer->binary_data)
    {
        return NOT_OK;
    }
    return LOAD_PROFILE_DATA_FROM_RAM(&buffer->binary_data, &buffer->binary_data_size);
}

STATUS CSPROFILE_ReleaseParsingForTest(void)
{
    return ReleaseProfileDataMemory();
}

STATUS CSPROFILE_ParseHeaderForTest(BOOLEAN *unchanged)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_BUFFER_INFO *buffer = &context->buffer_info;
    BOOLEAN changed = FALSE;
    STATUS status = ParseProfileHeader();
    *unchanged = FALSE;
    if (OK == status)
    {
        status = ValidateProfileHeader(&changed);
        if (OK == status && changed)
        {
            context->prf_current.num_profiles = buffer->binary_data[buffer->bytes_read++];
            if (!context->prf_current.num_profiles)
            {
                status = NOT_OK;
            }
        }
        else if (OK == status)
        {
            *unchanged = TRUE;
        }
    }
    return status;
}

STATUS CSPROFILE_ParseNodeForTest(BOOLEAN *completed)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    STATUS status = ParseProfileNodes();
    *completed = OK == status &&
        context->user_data.num_prf_parsed == context->prf_current.num_profiles;
    return status;
}

STATUS CSPROFILE_FinishParsingForTest(void)
{
    return CommitParsedProfileData();
}

ULONG CSPROFILE_GetParsingOffsetForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->buffer_info.bytes_read;
}

USHORT CSPROFILE_GetParsedCountForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->user_data.num_prf_parsed;
}

const CS_PROFILE_DATA *CSPROFILE_GetCandidateForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->prf_current.prf_list;
}

/**
 * @brief Reset the csprofile module context to its initial value.
 *
 * Called from the test fixture SetUp() and TearDown() to ensure complete
 * test isolation without reaching into private struct definitions or
 * touching the production source file.
 *
 * Active timers are cancelled before zeroing to avoid leaving pending
 * callbacks pointing at reset state in the shared L1 executable.
 */
void CSPROFILE_ResetForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    ULONG user_ref_id = context->timers.user_ref_id;

    if (TIMEUTIL_IsTimerRunning(&context->timers.stb_attr_update))
    {
        TIMEUTIL_ClearTimer(&context->timers.stb_attr_update);
    }
    if (INVALID_TIMER_ID != context->timers.pfprc_timer_hndl)
    {
        CSPROFILE_Test_StopTimer(context->timers.pfprc_timer_hndl);
    }
    if ((OK != ReleaseProfileDataMemory()) ||
        (OK != ReleaseProfileData(&context->prf_master.prf_list)))
    {
        return;
    }
    memset(context, 0, sizeof(*context));
    context->timers.user_ref_id = user_ref_id;
    memset(GET_STB_ATTRIBUTES_INFO(), 0, sizeof(CS_STB_ATTRIBUTE_INFO));
    context->prf_master.header.version = INVALID_PROFILE_VERSION;
    context->prf_current.header.version = INVALID_PROFILE_VERSION;
    GET_APPLICABLE_PROFILES()->completed_version = INVALID_PROFILE_VERSION;
    memset(&GET_APPLICABLE_PROFILES()->ids, 0, sizeof(GET_APPLICABLE_PROFILES()->ids));
    f_eval_curs_ptr = NULL;
    context->timers.pfprc_timer_hndl = INVALID_TIMER_ID;
    f_last_profile_parse_status_for_test = NOT_OK;
    f_profile_promo_calls_for_test = 0;
    f_profile_collection_requests_for_test = 0;
    f_profile_completion_calls_for_test = 0;
}

BOOLEAN CSPROFILE_HasInitialStateForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    UBYTE index = 0;

    if ((0 != context->user_data.num_prf_compared) ||
        context->user_data.new_vers_pending ||
        (INVALID_PROFILE_VERSION != context->prf_master.header.version) ||
        (0 != context->prf_master.header.record_type) ||
        (0 != context->prf_master.header.schema) ||
        (0 != context->prf_master.num_profiles) ||
        (NULL != context->prf_master.prf_list) ||
        (NULL != f_eval_curs_ptr) ||
        (0 != context->user_data.num_prf_parsed) ||
        (CS_PROFILE_STATE_IDLE != context->user_data.prf_state) ||
        (CS_PROFILE_NODE_STATE_IDLE != context->user_data.node_state) ||
        (NULL != context->user_data.head) ||
        (NULL != context->buffer_info.binary_data) ||
        (0 != context->buffer_info.binary_data_size) ||
        (0 != context->buffer_info.bytes_read) ||
        (NULL != context->prf_current.prf_list) ||
        (NULL != context->user_data.tail) ||
        (INVALID_PROFILE_VERSION != context->prf_current.header.version) ||
        (0 != context->prf_current.header.record_type) ||
        (0 != context->prf_current.header.schema) ||
        (0 != context->prf_current.num_profiles) ||
        (0 != context->appl_ids_temp.num_profiles) ||
        (INVALID_PROFILE_VERSION != GET_APPLICABLE_PROFILES()->completed_version) ||
        (0 != GET_APPLICABLE_PROFILES()->ids.num_profiles) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->box_resolution) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->box_type) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->dunning_state) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->subscription_state) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->bouquet_id) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->stb_identity) ||
        (0 != context->timers.stb_attr_update.delay) ||
        (NULL != context->timers.stb_attr_update.timer_proc) ||
        (NULL != context->timers.stb_attr_update.userdata) ||
        (INVALID_TIMER_ID != context->timers.pfprc_timer_hndl) ||
        (CS_PROFILE_UPDATE_REJECTED != context->user_data.parse_result) ||
        (FALSE != context->user_data.stb_attr_changed))
    {
        return FALSE;
    }
    for (index = 0; index < MAX_ZIPCODE_STRING_LENGTH; ++index)
    {
        if (0 != GET_STB_ATTRIBUTES_INFO()->zip_code[index])
        {
            return FALSE;
        }
    }
    for (index = 0; index < EPGE_NV_MAX_CS_APPLICABLE_PROFILES; ++index)
    {
        if ((0 != GET_APPLICABLE_PROFILES()->ids.profile_ids[index]) ||
            (0 != context->appl_ids_temp.profile_ids[index]))
        {
            return FALSE;
        }
    }
    return TRUE;
}

TIMEUTIL_TIMER *CSPROFILE_GetAttributeTimerForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return &context->timers.stb_attr_update;
}

ULONG CSPROFILE_GetStateTimerForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->timers.pfprc_timer_hndl;
}

/**
 * @brief Read-only accessors for csprofile module state.
 *
 * Let the L1 tests assert on the parse outcome (number of parsed profiles,
 * data status and update status) after driving CSPROFILE_GenerateProfileIdList()
 * with crafted binary, without reaching into the private struct definitions in
 * csprofile.c.
 */
USHORT CSPROFILE_GetNumProfilesForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->prf_master.num_profiles;
}

int CSPROFILE_GetDataStatusForTest(void)
{
    return INVALID_PROFILE_VERSION != GET_APPLICABLE_PROFILES()->completed_version;
}

int CSPROFILE_GetUpdateStatusForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return (int)context->user_data.prf_state;
}

void CSPROFILE_SetUpdateStatusForTest(int update_status)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    context->user_data.prf_state = (CS_PROFILE_STATE)update_status;
}

int CSPROFILE_ParseForTest(const UBYTE *data, ULONG size)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    CS_PROFILE_UPDATE_RESULT result = CS_PROFILE_UPDATE_REJECTED;
    STATUS status = OK;
    STATUS cleanup_status = OK;
    BOOLEAN unchanged = FALSE;
    BOOLEAN completed = FALSE;

    if (NULL == data || INVALID_TIMER_ID != context->timers.pfprc_timer_hndl ||
        (NULL != context->prf_current.prf_list) ||
        (NULL != context->buffer_info.binary_data))
    {
        f_last_profile_parse_status_for_test = NOT_OK;
        return (int)result;
    }
    context->buffer_info.binary_data = (UBYTE *)data;
    context->buffer_info.binary_data_size = size;
    status = CSPROFILE_ParseHeaderForTest(&unchanged);
    if ((OK == status) && unchanged)
    {
        result = CS_PROFILE_UPDATE_UNCHANGED;
    }
    else if (OK == status)
    {
        while ((OK == status) && !completed)
        {
            status = CSPROFILE_ParseNodeForTest(&completed);
        }
        if (OK == status)
        {
            status = CommitParsedProfileData();
            if (OK == status)
            {
                result = CS_PROFILE_UPDATE_UPDATED;
            }
        }
    }
    /* This parser fixture borrows the vector; only parsed nodes are owned. */
    context->buffer_info.binary_data = NULL;
    cleanup_status = ReleaseProfileDataMemory();
    if ((OK == status) && (OK != cleanup_status))
    {
        status = cleanup_status;
    }
    context->user_data.prf_state = ((OK == cleanup_status) && (NULL == context->buffer_info.binary_data)) ?
        CS_PROFILE_STATE_IDLE : CS_PROFILE_STATE_ABORTED;
    f_last_profile_parse_status_for_test = status;
    return (int)result;
}

STATUS CSPROFILE_GetParseStatusForTest(void)
{
    return f_last_profile_parse_status_for_test;
}

USHORT CSPROFILE_GetMasterVersionForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->prf_master.header.version;
}

USHORT CSPROFILE_GetCompletedVersionForTest(void)
{
    return GET_APPLICABLE_PROFILES()->completed_version;
}

void CSPROFILE_SetPendingForTest(UBYTE profile_counter, UBYTE applicable_counter, BOOLEAN refresh)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    context->user_data.prf_state = CS_PROFILE_STATE_COMPARE_ATTRIBUTES;
    context->user_data.num_prf_compared = profile_counter;
    f_eval_curs_ptr = context->prf_master.prf_list;
    while ((0 != profile_counter--) &&
        (NULL != f_eval_curs_ptr))
    {
        f_eval_curs_ptr =
            f_eval_curs_ptr->next;
    }
    context->appl_ids_temp = GET_APPLICABLE_PROFILES()->ids;
    context->appl_ids_temp.num_profiles = applicable_counter;
    context->user_data.stb_attr_changed = refresh;
}

UBYTE CSPROFILE_GetProfileCounterForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->user_data.num_prf_compared;
}

BOOLEAN CSPROFILE_GetRefreshForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->user_data.stb_attr_changed;
}
