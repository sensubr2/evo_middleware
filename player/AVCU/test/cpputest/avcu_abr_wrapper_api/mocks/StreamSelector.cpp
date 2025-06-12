#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_stream_selector.hpp"

using namespace AbrWrapper;


StreamSelector::StreamSelector(const char* const p_manifest_uri)
{
    mock("ss").actualCall("StreamSelector");
}

StreamSelector::~StreamSelector()
{
    mock("ss").actualCall("~StreamSelector");
}

SYSTEM_STATUS StreamSelector::get_stream_info(AVCU_API_STREAM_INFO *p_stream_info)
{
    p_stream_info->esNumber = 2;

    p_stream_info->esArray[0].streamType = AVCU_API_STREAM_TYPE_VIDEO;
    p_stream_info->esArray[0].encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_AVC;

    p_stream_info->esArray[1].streamType = AVCU_API_STREAM_TYPE_AUDIO;
    p_stream_info->esArray[1].encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_AAC;

    return mock("ss").actualCall("get_stream_info")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS StreamSelector::read_stream_info(AVCU_API_STREAM_INFO *p_stream_info)
{
    return mock("ss").actualCall("read_stream_info")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS StreamSelector::trigger_stream_refresh(const AVCU_API_SELECTED_STREAM *p_selected_stream)
{
    return mock("ss").actualCall("trigger_stream_refresh")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

void StreamSelector::handle_refresh_sub_channels(ABR_SUBCHANNEL_DETAIL *p_subchannels,
        const int              subchannels_count,
        const unsigned long    chunk_duration_ms)
{
    mock("ss").actualCall("handle_refresh_sub_channels");
}

void StreamSelector::handle_refresh_streams(ABR_STREAM_DETAIL  *p_streams,
        const int           streams_count)
{
    mock("ss").actualCall("handle_refresh_streams");
}

void StreamSelector::handle_eof()
{
    mock("ss").actualCall("handle_eof");
}

void StreamSelector::handle_seek()
{
    mock("ss").actualCall("handle_seek");
}

enum RETRIEVAL_ERROR_ACTION StreamSelector::handle_index_error(const enum ABR_STATUS status_code)
{
    return static_cast<RETRIEVAL_ERROR_ACTION >(mock("ss").actualCall("handle_index_error")
        .returnUnsignedIntValue());
}

void StreamSelector::update_manifest_uri(const char* const p_manifest_uri)
{
    mock("ss").actualCall("update_manifest_uri");
}

SYSTEM_STATUS StreamSelector::find_subchannel_resolution(uint32_t  bitrate,
        uint32_t *p_vertical_res,
        uint32_t *p_horizontal_res) const
{
    return mock("ss").actualCall("find_subchannel_resolution")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS StreamSelector::find_stream_type(uint32_t stream_id, uint32_t *p_stream_type) const
{
    return mock("ss").actualCall("find_stream_type by int")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS StreamSelector::find_stream_type(uint32_t stream_id, ABR_STREAM_TYPE *p_stream_type) const
{
    return mock("ss").actualCall("find_stream_type by type")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

static porting::vector<Subchannel> f_subchannels;

porting::vector<Subchannel> StreamSelector::get_subchannels(void) const
{
    mock("ss").actualCall("get_subchannels");

    return f_subchannels;
}

void StreamSelector::begin_streaming(void)
{
    mock("ss").actualCall("begin_streaming");
}

void StreamSelector::set_subchannel_restriction(SUBCHANNEL_RESTRICTION subchannel_restriction)
{
    mock("ss").actualCall("set_subchannel_restriction")
        .withParameter("restriction", subchannel_restriction);
}

void StreamSelector::select_all_streams(bool all_streams)
{
    mock("ss").actualCall("select_all_streams")
        .withParameter("all_streams", all_streams);
}

