#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_dm.hpp"

using namespace AbrWrapper;


DataManager::DataManager(uint32_t            avcu_session,
        StreamMapper       *p_stream_mapper,
        PlaybackController *p_playback_controller,
        uint32_t            cm_region_size,
        uint8_t            *p_cm_region,
        HttpMapper         *p_http_mapper,
        WorkerController   *p_worker_controller)
{
    mock("dm").actualCall("DataManager");
}

DataManager::~DataManager()
{
    mock("dm").actualCall("~DataManager");
}

// ABR Session callbacks
ABR_PTS_90_KHZ  DataManager::get_last_display_pts()
{
    return static_cast<ABR_PTS_90_KHZ>(mock("dm").actualCall("get_last_display_pts")
            .returnUnsignedLongIntValueOrDefault(0x0));
}

void DataManager::start_of_chunk(const ABR_CHUNK_INFO* const chunkInfo)
{
    mock("dm").actualCall("start_of_chunk");
}

void DataManager::handle_end_of_chunk()
{
    mock("dm").actualCall("handle_end_of_chunk");
}

void DataManager::render_data(const enum ABR_RENDER_TYPE renderType)
{
    mock("dm").actualCall("render_data");
}

void DataManager::flush_chunk_tokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount)
{
    mock("dm").actualCall("flush_chunk_tokens");
}

#ifdef ABR_USE_STREAM_FLAGS
void DataManager::handle_pes(const ABR_PES* const pes, const unsigned int streamFlags)
#else
void DataManager::handle_pes(const ABR_PES* const pes)
#endif
{
    mock("dm").actualCall("handle_pes");
}

void DataManager::handle_pes_for_download(const ABR_PES* const pes)
{
    mock("dm").actualCall("handle_pes_for_download");
}


void DataManager::handle_eof()
{
    mock("dm").actualCall("handle_eof");
}

void DataManager::handle_statistics(const ABR_FEEDBACK_DETAIL  *const feedback)
{
    mock("dm").actualCall("handle_statistics");
}

void DataManager::handle_asset_info(const ABR_ASSET_INFO *asset_info)
{
    mock("dm").actualCall("handle_asset_info");
}

void DataManager::update_speed(int32_t speed)
{
    mock("dm").actualCall("update_speed")
        .withParameter("speed", speed);
}

void DataManager::register_statistics_listener(AVCU_ABR_WRAPPER_API_StatisticsListener listener)
{
    mock("dm").actualCall("register_statistics_listener");
}

void DataManager::register_get_last_displayed_pts_cb(AVCU_ABR_WRAPPER_API_GetLastDisplayedPts callback)
{
    mock("dm").actualCall("register_get_last_displayed_pts_cb");
}

void DataManager::register_asset_info_listener(AVCU_ABR_WRAPPER_API_AssetInfoListener listener)
{
    mock("dm").actualCall("register_asset_info_listener");
}

void DataManager::register_download_eof_listener(AVCU_ABR_WRAPPER_API_DownloadEofListener listener)
{
    mock("dm").actualCall("register_download_eof_listener");
}

void DataManager::handle_cancel_request_callback(AVCU_API_SESSION_EVENT event)
{
    mock("dm").actualCall("handle_cancel_request_callback");
}

void DataManager::handle_data_callback(AVCU_API_SESSION_EVENT event)
{
    mock("dm").actualCall("handle_data_callback");
}

void DataManager::handle_seek()
{
    mock("dm").actualCall("handle_seek");
}

uint32_t DataManager::get_asset_duration_ms()
{
    return mock("dm").actualCall("get_asset_duration_ms")
        .returnUnsignedIntValueOrDefault(0U);
}

void DataManager::handle_streaming_ready()
{
    mock("dm").actualCall("handle_streaming_ready");
}
