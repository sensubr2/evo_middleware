
#include "CppUTestExt/MockSupport.h"
#include "systemconfig.h"
extern "C"
{
#include <stdio.h>
#include <string.h>
}

SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
    if (strcmp(filename, "vws.cfg") != 0)
    {
        return (SYSTEMCONFIG_STATUS_NOT_OK);
    }

    return mock().actualCall("SYSTEMCONFIG_OpenFile")
        .withOutputParameter("handle", handle)
        .returnUnsignedIntValueOrDefault(SYSTEMCONFIG_STATUS_OK);

}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value)
{
    if ((strcmp(section, "vwsc_httpserver_configuration") != 0) || (strcmp(keyword,  "vwsc_httpserver_portnum") != 0))
    {
        return (SYSTEMCONFIG_STATUS_NOT_OK);
    }
    return mock().actualCall("SYSTEMCONFIG_GetIntegerValue")
        .withParameter("handle", handle)
        .withOutputParameter("value", value)
        .returnUnsignedIntValueOrDefault(SYSTEMCONFIG_STATUS_OK);
}


SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return mock().actualCall("SYSTEMCONFIG_CloseFile")
        .withParameter("handle", handle)
        .returnUnsignedIntValueOrDefault(SYSTEMCONFIG_STATUS_OK);
}



