/* Compile the real Profile implementation with test-only state cleanup. */
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csprofile.c"

const CS_PROFILE_DATA *CSPROFILE_GetDefinitionsForL2Test(void)
{
    return CSPROFILE_GET_CONTEXT()->prf_master.prf_list;
}

ULONG CSPROFILE_GetParsingOffsetForL2Test(void)
{
    return CSPROFILE_GET_CONTEXT()->buffer_info.bytes_read;
}

USHORT CSPROFILE_GetParsedCountForL2Test(void)
{
    return CSPROFILE_GET_CONTEXT()->user_data.num_prf_parsed;
}

void CSPROFILE_ResetForL2Test(void)
{
    PROFILE_CONTEXT *context = CSPROFILE_GET_CONTEXT();
    ULONG user_ref_id = context->timers.user_ref_id;

    if (TIMEUTIL_IsTimerRunning(&context->timers.stb_attr_update))
    {
        TIMEUTIL_ClearTimer(&context->timers.stb_attr_update);
    }
    if (INVALID_TIMER_ID != context->timers.pfprc_timer_hndl)
    {
        TIMERUTIL_StopTimer(context->timers.pfprc_timer_hndl);
        context->timers.pfprc_timer_hndl = INVALID_TIMER_ID;
    }
    if ((OK != ReleaseProfileDataMemory()) ||
        (OK != ReleaseProfileData(&context->prf_master.prf_list)))
    {
        return;
    }
    memset(context, 0, sizeof(*context));
    context->timers.user_ref_id = user_ref_id;
    context->timers.pfprc_timer_hndl = INVALID_TIMER_ID;
    memset(GET_STB_ATTRIBUTES_INFO(), 0, sizeof(CS_STB_ATTRIBUTE_INFO));
    context->prf_master.header.version = INVALID_PROFILE_VERSION;
    context->prf_current.header.version = INVALID_PROFILE_VERSION;
    memset(&GET_APPLICABLE_PROFILES()->ids, 0, sizeof(GET_APPLICABLE_PROFILES()->ids));
    GET_APPLICABLE_PROFILES()->completed_version = INVALID_PROFILE_VERSION;
    f_eval_curs_ptr = NULL;
}
