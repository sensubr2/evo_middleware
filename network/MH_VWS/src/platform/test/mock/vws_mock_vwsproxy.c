
#include "vws_mock_internal.h"
#include "vws_common.h"

SYSTEM_STATUS VWSC_HTTPSERVER_GetClientIPFromConnection(void *userData, char* dstip, size_t ipaddr_size)
{
    SYSTEM_STATUS status;

    status = VWS_STATUS_OK;

    /*copy dummy IP*/
    (void)snprintf(dstip, ipaddr_size,"%s", "127.0.0.1");

    return status;
}


