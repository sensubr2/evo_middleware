#include <stdbool.h>
#include "systemconfig.h"
#include "../inc/mock_systemconfig.h"
/**
 * all this files does is to call the mock_systemconfig functions, that are implemented with python
 */


SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,SYSTEMCONFIG_HANDLE *handle)
{
    return MOCK_SYSTEMCONFIG_OpenFile(filename, (MOCK_SYSTEMCONFIG_HANDLE*) handle);
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return MOCK_SYSTEMCONFIG_CloseFile((MOCK_SYSTEMCONFIG_HANDLE) handle);
}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue(SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *value)
{
    return MOCK_SYSTEMCONFIG_GetIntegerValue((MOCK_SYSTEMCONFIG_HANDLE) handle, section, keyword, value);
}
                                            
SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *buffer_len, char *buffer)
{
    return MOCK_SYSTEMCONFIG_GetStringValue((MOCK_SYSTEMCONFIG_HANDLE) handle, section, keyword, buffer_len, buffer);
}

SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue(SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, bool *value)
{
    return MOCK_SYSTEMCONFIG_GetBooleanValue ((MOCK_SYSTEMCONFIG_HANDLE) handle, section, keyword, value);
}


