/* Compile the real Profile implementation with test-only state cleanup. */
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"

const CS_PROFILE_DATA *CSPROFILE_GetDefinitionsForL2Test(void)
{
    return CSPROFILE_GET_CONTEXT()->prf_list;
}

ULONG CSPROFILE_GetParsingOffsetForL2Test(void)
{
    return CSPROFILE_GET_CONTEXT()->buffer_info.bytes_read;
}

USHORT CSPROFILE_GetParsedCountForL2Test(void)
{
    return CSPROFILE_GET_CONTEXT()->user_data.num_prof_processed;
}

void CSPROFILE_ResetForL2Test(void)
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
}
