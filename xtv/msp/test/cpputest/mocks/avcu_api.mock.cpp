#include "CppUTestExt/MockSupport.h"
extern "C"
{
#include "avcu_api.h"

static AVCU_API_STREAM_INFO stream_info;
static uint32_t num_of_sub_streams;
static uint32_t num_of_audio_streams;

}

SYSTEM_STATUS AVCU_API_DestroySession(uint32_t sessionHandle)
{
    return mock().actualCall("AVCU_API_DestroySession")
        .withParameter("sessionHandle", sessionHandle)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_DestroyContext(AVCU_API_CONTEXT_HANDLE handle)
{
    return mock().actualCall("AVCU_API_DestroyContext")
        .withParameter("handle", handle)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_SetSpeed(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_SPEED speed)
{
    return mock().actualCall("AVCU_API_SetSpeed")
        .withParameter("handle", handle)
        .withParameter("speed", speed)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS   AVCU_API_CreateContext(const char *source, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE *p_context_handle)
{
    return mock().actualCall("AVCU_API_CreateContext")
        .withOutputParameter("p_context_handle", p_context_handle)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_SetParameterBagDownloadEventNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC download_event_notify_func)
{
    return mock().actualCall("AVCU_API_SetParameterBagDownloadEventNotifyFunc")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE sourceType,
                                     AVCU_API_SESSION_CB_FUNC cbListener,
                                     uint32_t numStreams,
                                     AVCU_API_ES_STREAM_INFO *streamInfo,
                                     AVCU_API_SESSION_CREATION_INFO *sessionInfo)
{
    return mock().actualCall("AVCU_API_CreateSession")
        .withParameter("sourceType", AVCU_API_SOURCE_TYPE_DOWNLOAD)
        .withParameter("numStreams", 0)
        .withParameter("cbListener", NULL)
        .withParameter("streamInfo", NULL)
        .withOutputParameterOfType("AVCU_API_SESSION_CREATION_INFO", "sessionInfo", sessionInfo)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_InitParameterBag(AVCU_API_PARAM_BAG *p_bag)
{
    return mock().actualCall("AVCU_API_InitParameterBag")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_SetParameterBagUserData(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_USER_DATA user_data)
{
    return mock().actualCall("AVCU_API_SetParameterBagUserData")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_SetParameterBagStatisticsNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC statistics_notify_func)
{
    return mock().actualCall("AVCU_API_SetParameterBagStatisticsNotifyFunc")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_API_SetParameterBagAssetInfoNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC asset_info_notify_func)
{
    return mock().actualCall("AVCU_API_SetParameterBagAssetInfoNotifyFunc")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

// mock api to set the number of streams
void AVCU_API_SetStreamInfo(uint32_t audio_streams, uint32_t sub_streams)
{
    num_of_audio_streams = audio_streams;
    num_of_sub_streams = sub_streams;
}

SYSTEM_STATUS AVCU_API_ReadStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO **ppStreamInfo)
{
    uint32_t idx = 0;

    stream_info.esNumber = num_of_sub_streams + num_of_audio_streams;
    for (; idx < num_of_audio_streams; idx++)
    {
        stream_info.esArray[idx].streamType = AVCU_API_STREAM_TYPE_AUDIO;
    }


    for (; idx < num_of_sub_streams; idx++)
    {
        stream_info.esArray[num_of_audio_streams + idx].streamType = AVCU_API_STREAM_TYPE_SUBTITLE;
    }
    *ppStreamInfo = &stream_info;

     return AVCU_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_API_FreeStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO *ppStreamInfo)
{
    return AVCU_API_STATUS_OK;
}





