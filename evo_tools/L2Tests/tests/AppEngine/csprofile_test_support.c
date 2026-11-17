/* Compile the real Profile implementation with test-only state cleanup. */
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"

void CSPROFILE_ResetForL2Test(void)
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
        if (OK != TIMERUTIL_StopTimer(parse_job->timer_id))
        {
            EPGE_ERROR_DBG(("CSPROFILE_ResetForL2Test: parser timer cancellation failed"));
            return;
        }
        parse_job->timer_pending = FALSE;
    }
    if (evaluation_job->timer_pending)
    {
        if (OK != TIMERUTIL_StopTimer(evaluation_job->timer_id))
        {
            EPGE_ERROR_DBG(("CSPROFILE_ResetForL2Test: evaluation timer cancellation failed"));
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
        if (OK != APPBASE_OFSClose(parse_job->input.handle))
        {
            EPGE_ERROR_DBG(("CSPROFILE_ResetForL2Test: Profile reader close failed"));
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
        EPGE_ERROR_DBG(("CSPROFILE_ResetForL2Test: candidate cleanup failed"));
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
        EPGE_ERROR_DBG(("CSPROFILE_ResetForL2Test: master cleanup failed"));
        return;
    }
    memset(context, 0, sizeof(*context));
    memset(GET_STB_ATTRIBUTES_INFO(), 0, sizeof(CS_STB_ATTRIBUTE_INFO));
    context->header.version = INVALID_PROFILE_VERSION;
    context->applicable_profiles.completed_version = INVALID_PROFILE_VERSION;
    context->user_data.data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
    context->user_data.update_status = CS_PROFILE_STATUS_NONE;
    context->user_data.refresh_required = TRUE;
}
