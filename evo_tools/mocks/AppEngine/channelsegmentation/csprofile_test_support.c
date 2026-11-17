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
#define CSACQUISITION_ProfileProcessingComplete CSPROFILE_Test_CSACQUISITION_ProfileProcessingComplete
#define APPBASE_OFSOpen CSPROFILE_Test_OFSOpen
#define APPBASE_OFSRead CSPROFILE_Test_OFSRead
#define APPBASE_OFSClose CSPROFILE_Test_OFSClose
#define TIMERUTIL_StartTimer CSPROFILE_Test_StartTimer
#define TIMERUTIL_StopTimer CSPROFILE_Test_StopTimer
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"  /* NOLINT */
#undef CSUTIL_GetFileData
#undef CSACQUISITION_ProfileProcessingComplete
#undef CSPROFILE_HandleCardStatus
#undef APPBASE_OFSOpen
#undef APPBASE_OFSRead
#undef APPBASE_OFSClose
#undef TIMERUTIL_StartTimer
#undef TIMERUTIL_StopTimer

#include <string.h>

static STATUS f_last_profile_parse_status_for_test = NOT_OK;

void CSPROFILE_StoreProfileInfoForTest(void)
{
    StoreProfileInfo();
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
    PROFILE_ATTRIBUTE_COMPARE_CONTEXT context = {0};
    PROFILE_EVALUATE_STEP step = PROFILE_EVALUATE_MORE;

    context.matched = TRUE;
    while (PROFILE_EVALUATE_MORE == step)
    {
        step = EvaluateAttributeStep(attribute, stb_attributes, &context);
    }
    return (PROFILE_EVALUATE_DONE == step) && context.matched;
}

BOOLEAN CSPROFILE_IsParsingForTest(void)
{
    return (PROFILE_PROCESSING_PARSING == CSPROFILE_GET_CONTEXT()->processing_state) ||
        (PROFILE_PROCESSING_CLEANUP == CSPROFILE_GET_CONTEXT()->processing_state);
}

BOOLEAN CSPROFILE_IsCleanupForTest(void)
{
    return (PROFILE_PROCESSING_CLEANUP == CSPROFILE_GET_CONTEXT()->processing_state);
}

const CS_PROFILE_DATA *CSPROFILE_GetProfilesForTest(void)
{
    return CSPROFILE_GET_CONTEXT()->prf_list;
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
    PROFILE_PARSE_JOB *parse_job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_EVALUATION_JOB *evaluation_job = CSPROFILE_GET_EVALUATION_JOB();
    ULONG parse_token = parse_job->token;
    ULONG evaluation_token = evaluation_job->token;
    PROFILE_RELEASE_CONTEXT cleanup = {0};
    PROFILE_RELEASE_STEP release = PROFILE_RELEASE_MORE;

    if (parse_job->timer_pending)
    {
        if (OK != CSPROFILE_Test_StopTimer(parse_job->timer_id))
        {
            EPGE_ERROR_DBG(("CSPROFILE_ResetForTest: parser timer cancellation failed"));
            return;
        }
        parse_job->timer_pending = FALSE;
    }
    if (evaluation_job->timer_pending)
    {
        if (OK != CSPROFILE_Test_StopTimer(evaluation_job->timer_id))
        {
            EPGE_ERROR_DBG(("CSPROFILE_ResetForTest: evaluation timer cancellation failed"));
            return;
        }
        evaluation_job->timer_pending = FALSE;
    }
    evaluation_job->attribute.row = NULL;
    context->user_data.evaluation_cursor = NULL;
    parse_job->profile = NULL;
    parse_job->tail = NULL;
    parse_job->attribute.row = NULL;
    parse_job->attribute.pbit_tails[0] = NULL;
    parse_job->attribute.pbit_tails[1] = NULL;
    if (parse_job->input.opened)
    {
        if (OK != CSPROFILE_Test_OFSClose(parse_job->input.handle))
        {
            EPGE_ERROR_DBG(("CSPROFILE_ResetForTest: Profile reader close failed"));
            return;
        }
        parse_job->input.opened = FALSE;
    }
    do
    {
        release = ReleaseProfileData(&parse_job->candidate, &parse_job->cleanup);
    } while (PROFILE_RELEASE_MORE == release);
    if (PROFILE_RELEASE_ERROR == release)
    {
        EPGE_ERROR_DBG(("CSPROFILE_ResetForTest: candidate cleanup failed"));
        return;
    }
    memset(parse_job, 0, sizeof(*parse_job));
    parse_job->token = parse_token;
    memset(evaluation_job, 0, sizeof(*evaluation_job));
    evaluation_job->token = evaluation_token;
    if (TIMEUTIL_IsTimerRunning(&context->timers.attribute_update))
    {
        TIMEUTIL_ClearTimer(&context->timers.attribute_update);
    }
    do
    {
        release = ReleaseProfileData(&context->prf_list, &cleanup);
    } while (PROFILE_RELEASE_MORE == release);
    if (PROFILE_RELEASE_ERROR == release)
    {
        EPGE_ERROR_DBG(("CSPROFILE_ResetForTest: master cleanup failed"));
        return;
    }
    memset(context, 0, sizeof(*context));
    memset(GET_STB_ATTRIBUTES_INFO(), 0, sizeof(CS_STB_ATTRIBUTE_INFO));
    context->header.version = INVALID_PROFILE_VERSION;
    context->applicable_profiles.completed_version = INVALID_PROFILE_VERSION;
    context->user_data.data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
    context->user_data.update_status = CS_PROFILE_STATUS_NONE;
    context->user_data.refresh_required = TRUE;
    f_last_profile_parse_status_for_test = NOT_OK;
}

BOOLEAN CSPROFILE_HasInitialStateForTest(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *parse_job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_EVALUATION_JOB *evaluation_job = CSPROFILE_GET_EVALUATION_JOB();
    UBYTE index = 0;

    if ((CS_PROFILE_DATA_STATUS_NOT_AVAILABLE != context->user_data.data_status) ||
        parse_job->input.opened || parse_job->timer_pending ||
        (NULL != parse_job->candidate) ||
        (PROFILE_PROCESSING_IDLE != context->processing_state) ||
        (CS_PROFILE_STATUS_NONE != context->user_data.update_status) ||
        (0 != context->user_data.next_profile_index) ||
        (0 != context->user_data.applicable_profile_count) ||
        (TRUE != context->user_data.refresh_required) ||
        (INVALID_PROFILE_VERSION != context->header.version) ||
        (0 != context->header.record_type) ||
        (0 != context->header.schema) ||
        (0 != context->num_profiles) ||
        (NULL != context->prf_list) ||
        (NULL != context->user_data.evaluation_cursor) ||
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
        evaluation_job->timer_pending)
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
        if (0 != context->applicable_profiles.ids.profile_ids[index])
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
    return context->num_profiles;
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
    context->processing_state = (CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS == update_status) ?
        PROFILE_PROCESSING_EVALUATING : PROFILE_PROCESSING_IDLE;
}

int CSPROFILE_ParseForTest(const UBYTE *data, ULONG size)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    PROFILE_PARSE_JOB *parse_job = CSPROFILE_GET_PARSE_JOB();
    PROFILE_PARSE_JOB job = {0};
    PROFILE_PARSE_STEP step = PROFILE_PARSE_MORE;
    PROFILE_RELEASE_STEP release = PROFILE_RELEASE_MORE;

    if (NULL == data)
    {
        f_last_profile_parse_status_for_test = NOT_OK;
        return (int)CS_PROFILE_UPDATE_REJECTED;
    }
    job.input.memory = data;
    job.input.size = size;
    while (PROFILE_PARSE_MORE == step)
    {
        step = ParseProfileStep(&job);
    }
    f_last_profile_parse_status_for_test = (PROFILE_PARSE_DONE == step) ? OK : NOT_OK;
    if (PROFILE_PARSE_DONE != step)
    {
        job.result = CS_PROFILE_UPDATE_REJECTED;
    }
    if (CS_PROFILE_UPDATE_UPDATED == job.result)
    {
        PublishProfileCandidate(&job);
    }
    do
    {
        release = ReleaseProfileData(&job.candidate, &job.cleanup);
    } while (PROFILE_RELEASE_MORE == release);
    if (PROFILE_RELEASE_ERROR == release)
    {
        job.input.memory = NULL;
        job.phase = PROFILE_PARSE_FINISHED;
        job.token = parse_job->token;
        *parse_job = job;
        context->processing_state = PROFILE_PROCESSING_CLEANUP;
        EPGE_ERROR_DBG(("CSPROFILE_ParseForTest: cleanup ownership retained"));
    }
    return (int)job.result;
}

ULONG CSPROFILE_GetParseOffsetForTest(void)
{
    PROFILE_PARSE_JOB *job = CSPROFILE_GET_PARSE_JOB();

    return job->input.offset;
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
    context->processing_state = PROFILE_PROCESSING_EVALUATING;
    context->user_data.next_profile_index = profile_counter;
    context->user_data.evaluation_cursor = context->prf_list;
    while ((0 != profile_counter--) &&
        (NULL != context->user_data.evaluation_cursor))
    {
        context->user_data.evaluation_cursor =
            context->user_data.evaluation_cursor->next;
    }
    context->user_data.applicable_profile_count = applicable_counter;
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
