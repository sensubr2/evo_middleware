#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_worker_controller.hpp"

using namespace AbrWrapper;


WorkerController::WorkerController()
{
    mock("wc").actualCall("WorkerController");
}

WorkerController::~WorkerController()
{
    mock("wc").actualCall("~WorkerController");
}
/*
SYSTEM_STATUS WorkerController::handle_streaming_ready(PlaybackController *p_playbackController, DataManager *p_dataManager)
{
    return mock("wc").actualCall("handle_streaming_ready")
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}
*/
void WorkerController::start(void)
{
    mock("wc").actualCall("start");
}
