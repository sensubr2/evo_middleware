#include "CppUTestExt/MockSupport.h"
#include "ABR.h"
#include "abr_wrapper_playback_controller.hpp"

void AbrStart(const ABR_SESSION session)
{
    AbrWrapper::PlaybackController *p_controller;

    p_controller = (AbrWrapper::PlaybackController *) mock().getData("controllerInstance").getObjectPointer();

    p_controller->handle_delivery_mode_change(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    mock()
        .actualCall("AbrStart")
        .withParameter("session", session);

}

void AbrStop(const ABR_SESSION session, const int stopMode)
{
    AbrWrapper::PlaybackController *p_controller;

    p_controller = (AbrWrapper::PlaybackController *) mock().getData("controllerInstance").getObjectPointer();

    if (stopMode & ABR_STOP_RESYNC) {
        p_controller->handle_delivery_mode_change(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    } else {
        p_controller->handle_delivery_mode_change(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    }

    mock()
        .actualCall("AbrStop")
        .withParameter("session", session)
        .withParameter("stopMode", stopMode);

}

void AbrResume(const ABR_SESSION session)
{
    AbrWrapper::PlaybackController *p_controller;

    p_controller = (AbrWrapper::PlaybackController *) mock().getData("controllerInstance").getObjectPointer();

    p_controller->handle_streaming_ready();
    p_controller->handle_delivery_mode_change(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING);

    mock()
        .actualCall("AbrResume")
        .withParameter("session", session);

}

void AbrPause(const ABR_SESSION session)
{
    AbrWrapper::PlaybackController *p_controller;

    p_controller = (AbrWrapper::PlaybackController *) mock().getData("controllerInstance").getObjectPointer();

    p_controller->handle_delivery_mode_change(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED);

    mock()
        .actualCall("AbrPause")
        .withParameter("session", session);

}


int AbrGetLastSeekPosition(const ABR_SESSION session, enum ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping)
{
    return mock()
        .actualCall("AbrGetLastSeekPosition")
        .withParameter("session", session)
        .withOutputParameter("clipping", boundaryClipping)
        .returnIntValue();
}

