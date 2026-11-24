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
#define CSCAMPAIGN_ParsePromoBlockAndPopulateData CSPROFILE_Test_ParsePromoBlockAndPopulateData
#define CSACQUISITION_ProfileProcessingComplete CSPROFILE_Test_CSACQUISITION_ProfileProcessingComplete
#define CSACQUISITION_ProfileUpdatePending CSPROFILE_Test_AcquisitionPending
#define TIMERUTIL_StartTimer CSPROFILE_Test_StartTimer
#define TIMERUTIL_StopTimer CSPROFILE_Test_StopTimer
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"  /* NOLINT */
#undef CSUTIL_GetFileData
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
    return CSPROFILE_GET_CONTEXT()->user_data.reevaluation_pending;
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
    return InitializeProfileEvaluation();
}

STATUS CSPROFILE_CompareProfileForTest(BOOLEAN *completed)
{
    return CompareAndPopulateApplicableProfiles(completed);
}

STATUS CSPROFILE_FinalizeEvaluationForTest(void)
{
    return FinalizeApplicableProfiles();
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
    return CompareAttributes(attribute, stb_attributes);
}

const CS_PROFILE_DATA *CSPROFILE_GetProfilesForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->prf_list;
}

STATUS CSPROFILE_PrepareParsingForTest(void)
{
    return PrepareProfileDataForParsing();
}

STATUS CSPROFILE_ReleaseParsingForTest(void)
{
    return ReleaseProfileParsingData();
}

STATUS CSPROFILE_ParseHeaderForTest(BOOLEAN *unchanged)
{
    PROFILE_BUFFER_INFO *buffer = &CSPROFILE_GET_CONTEXT()->buffer_info;
    return ParseProfileFileHeader(buffer->binary_data, buffer->binary_data_size, unchanged);
}

STATUS CSPROFILE_ParseNodeForTest(BOOLEAN *completed)
{
    PROFILE_BUFFER_INFO *buffer = &CSPROFILE_GET_CONTEXT()->buffer_info;
    return ParseProfileNodes(buffer->binary_data, buffer->binary_data_size, completed);
}

STATUS CSPROFILE_FinishParsingForTest(void)
{
    return FinalizeProfileParsing(CSPROFILE_GET_CONTEXT()->buffer_info.binary_data_size);
}

ULONG CSPROFILE_GetParsingOffsetForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->buffer_info.bytes_read;
}

USHORT CSPROFILE_GetParsedCountForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->user_data.num_prof_processed;
}

const CS_PROFILE_DATA *CSPROFILE_GetCandidateForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->candidate.prf_list;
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

    if (TIMEUTIL_IsTimerRunning(&context->timers.attribute_update))
    {
        TIMEUTIL_ClearTimer(&context->timers.attribute_update);
    }
    StopProfileContinuation();
    if ((OK != ReleaseProfileParsingData()) ||
        (OK != ReleaseProfileData(&context->prf_list)))
    {
        return;
    }
    memset(context, 0, sizeof(*context));
    context->timers.user_ref_id = user_ref_id;
    memset(GET_STB_ATTRIBUTES_INFO(), 0, sizeof(CS_STB_ATTRIBUTE_INFO));
    context->header.version = INVALID_PROFILE_VERSION;
    context->candidate.header.version = INVALID_PROFILE_VERSION;
    context->applicable_profiles.completed_version = INVALID_PROFILE_VERSION;
    context->user_data.data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
    context->user_data.update_status = CS_PROFILE_STATUS_NONE;
    context->user_data.refresh_required = TRUE;
    f_last_profile_parse_status_for_test = NOT_OK;
    f_profile_promo_calls_for_test = 0;
    f_profile_completion_calls_for_test = 0;
}

BOOLEAN CSPROFILE_HasInitialStateForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    UBYTE index = 0;

    if ((CS_PROFILE_DATA_STATUS_NOT_AVAILABLE != context->user_data.data_status) ||
        (CS_PROFILE_STATUS_NONE != context->user_data.update_status) ||
        (0 != context->user_data.next_profile_index) ||
        (0 != context->user_data.applicable_profile_count) ||
        (TRUE != context->user_data.refresh_required) ||
        (INVALID_PROFILE_VERSION != context->header.version) ||
        (0 != context->header.record_type) ||
        (0 != context->header.schema) ||
        (0 != context->accepted_num_profiles) ||
        (NULL != context->prf_list) ||
        (NULL != context->user_data.evaluation_cursor) ||
        (0 != context->user_data.num_prof_processed) ||
        (CS_PROFILE_STATE_IDLE != context->user_data.next_state) ||
        (CS_PROFILE_NODE_STATE_IDLE != context->user_data.node_state) ||
        (NULL != context->user_data.curr_node) ||
        (NULL != context->buffer_info.binary_data) ||
        (0 != context->buffer_info.binary_data_size) ||
        (0 != context->buffer_info.bytes_read) ||
        (NULL != context->candidate.prf_list) ||
        (NULL != context->candidate.tail) ||
        (INVALID_PROFILE_VERSION != context->candidate.header.version) ||
        (0 != context->candidate.header.record_type) ||
        (0 != context->candidate.header.schema) ||
        (0 != context->candidate.received_num_profiles) ||
        (0 != context->working_ids.num_profiles) ||
        (INVALID_PROFILE_VERSION != context->applicable_profiles.completed_version) ||
        (0 != context->applicable_profiles.ids.num_profiles) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->box_resolution) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->box_type) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->dunning_state) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->subscription_state) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->bouquet_id) ||
        (0 != GET_STB_ATTRIBUTES_INFO()->stb_identity) ||
        (0 != context->timers.attribute_update.delay) ||
        (NULL != context->timers.attribute_update.timer_proc) ||
        (NULL != context->timers.attribute_update.userdata) ||
        (0 != context->timers.state_timer_id) ||
        (FALSE != context->timers.continuation_pending) ||
        (CS_PROFILE_UPDATE_REJECTED != context->user_data.parse_result) ||
        (OK != context->user_data.processing_status) ||
        (FALSE != context->user_data.reevaluation_pending))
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
        if ((0 != context->applicable_profiles.ids.profile_ids[index]) ||
            (0 != context->working_ids.profile_ids[index]))
        {
            return FALSE;
        }
    }
    return TRUE;
}

TIMEUTIL_TIMER *CSPROFILE_GetAttributeTimerForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return &context->timers.attribute_update;
}

ULONG CSPROFILE_GetStateTimerForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->timers.state_timer_id;
}

STATUS CSPROFILE_GetProcessingStatusForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->user_data.processing_status;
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
    return context->accepted_num_profiles;
}

int CSPROFILE_GetDataStatusForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return (int)context->user_data.data_status;
}

int CSPROFILE_GetUpdateStatusForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return (int)context->user_data.update_status;
}

void CSPROFILE_SetUpdateStatusForTest(int update_status)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    context->user_data.update_status = (CS_PROFILE_UPDATE_STATUS)update_status;
}

int CSPROFILE_ParseForTest(const UBYTE *data, ULONG size)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    CS_PROFILE_UPDATE_RESULT result = CS_PROFILE_UPDATE_REJECTED;
    STATUS status = OK;
    STATUS cleanup_status = OK;
    BOOLEAN unchanged = FALSE;
    BOOLEAN completed = FALSE;

    if (context->timers.continuation_pending ||
        (NULL != context->candidate.prf_list) ||
        ((NULL != context->buffer_info.binary_data) && (data != context->buffer_info.binary_data)))
    {
        f_last_profile_parse_status_for_test = NOT_OK;
        return (int)result;
    }
    status = ParseProfileFileHeader(data, size, &unchanged);
    if ((OK == status) && unchanged)
    {
        result = CS_PROFILE_UPDATE_UNCHANGED;
    }
    else if (OK == status)
    {
        while ((OK == status) && !completed)
        {
            status = ParseProfileNodes(data, size, &completed);
        }
        if (OK == status)
        {
            status = FinalizeProfileParsing(size);
            if (OK == status)
            {
                result = CS_PROFILE_UPDATE_UPDATED;
            }
        }
    }
    cleanup_status = ReleaseProfileCandidateData();
    if ((OK == status) && (OK != cleanup_status))
    {
        status = cleanup_status;
    }
    context->user_data.next_state = ((OK == cleanup_status) && (NULL == context->buffer_info.binary_data)) ?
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
    return context->header.version;
}

USHORT CSPROFILE_GetCompletedVersionForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->applicable_profiles.completed_version;
}

void CSPROFILE_SetPendingForTest(UBYTE profile_counter, UBYTE applicable_counter, BOOLEAN refresh)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    context->user_data.update_status = CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS;
    context->user_data.next_profile_index = profile_counter;
    context->user_data.evaluation_cursor = context->prf_list;
    while ((0 != profile_counter--) &&
        (NULL != context->user_data.evaluation_cursor))
    {
        context->user_data.evaluation_cursor =
            context->user_data.evaluation_cursor->next;
    }
    context->user_data.applicable_profile_count = applicable_counter;
    context->working_ids = context->applicable_profiles.ids;
    context->working_ids.num_profiles = applicable_counter;
    context->user_data.refresh_required = refresh;
}

UBYTE CSPROFILE_GetProfileCounterForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->user_data.next_profile_index;
}

BOOLEAN CSPROFILE_GetRefreshForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    return context->user_data.refresh_required;
}
