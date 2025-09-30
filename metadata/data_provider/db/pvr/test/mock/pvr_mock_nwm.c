
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "type.h"
#include "nwm.h"

static VWS_NWM_CONN_STATUS m_connection_state = VWS_NWM_CONN_STATUS_NONE;
static VWSNWMConnectionStatusCallback m_connection_state_callback = NULL;

void  VWS_NWM_SetConnectionState(VWS_NWM_CONN_STATUS connection_state)
{
    m_connection_state = connection_state;

    if (m_connection_state_callback != NULL)
    {
        m_connection_state_callback(m_connection_state, NULL);
    }
}

VWS_NWM_CONN_STATUS  VWS_NWM_GetConnectionState(void)
{
    return (m_connection_state);
}

SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler(NWM_CONNECTION_STATUS_CLIENT handler)
{
    m_connection_state_callback = handler.callback;

    return (SYSTEM_STATUS_OK);
}

