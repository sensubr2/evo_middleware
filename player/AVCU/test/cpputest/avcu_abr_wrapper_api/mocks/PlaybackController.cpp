#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_playback_controller.hpp"

using namespace AbrWrapper;

PlaybackController::PlaybackController()
{
    mock("pc").actualCall("PlaybackController");
}

PlaybackController::~PlaybackController()
{
    mock("pc").actualCall("~PlaybackController");
}

void PlaybackController::handle_delivery_mode_change(
        const enum ABR_DELIVERY_MODE oldDeliveryMode,
        const enum ABR_DELIVERY_MODE newDeliveryMode)
{
    mock("pc").actualCall("handle_delivery_mode_change");
}

void PlaybackController::handle_streaming_ready()
{
    mock("pc").actualCall("handle_streaming_ready");
}

void PlaybackController::start()
{
    mock("pc").actualCall("start");
}

void PlaybackController::stop()
{
    mock("pc").actualCall("stop");
}

/*
void PlaybackController::stop_resync()
{
    mock("pc").actualCall("stop_resync");
}

void PlaybackController::stop_async()
{
    mock("pc").actualCall("stop_async");
}
*/
void PlaybackController::pause()
{
    mock("pc").actualCall("pause");
}

void PlaybackController::resume()
{
    mock("pc").actualCall("resume");
}

void PlaybackController::seek(int seek_position, const enum ABR_POSITION_TYPE position_mode)
{
    mock("pc").actualCall("seek no block");
}

/*
int PlaybackController::seek(int seekPosition, const enum ABR_POSITION_TYPE position_mode, enum ABR_SEEK_BOUNDARY_CLIPPING *const p_boundary_clipping)
{
    return mock("pc").actualCall("seek with blocking")
        .returnIntValueOrDefault(0);
}
*/
SYSTEM_STATUS PlaybackController::set_speed(const int speed)
{
    return mock("pc").actualCall("set_speed")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

int PlaybackController::get_speed()
{
    return mock("pc").actualCall("get_speed")
        .returnIntValueOrDefault(0);
}

int PlaybackController::get_current_position(const enum ABR_POSITION_TYPE position_mode)
{
    return mock("pc").actualCall("get_current_position")
        .returnIntValueOrDefault(0);
}

