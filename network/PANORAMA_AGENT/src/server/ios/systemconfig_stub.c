#include "systemconfig.h"

SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
									SYSTEMCONFIG_HANDLE *handle)
{
	return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
	return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
											const char *section,
											const char *keyword,
											uint32_t *value)
{
	*value = 17U;
	return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue( SYSTEMCONFIG_HANDLE handle,
											const char *section,
											const char *keyword,
											bool *value)
{
	if(strncmp(keyword,"disabled",strlen("disabled"))==0 && strncmp(section,"cwmp",strlen("cwmp"))==0)
	{
		*value = false;
	}
	else
	{
		*value = true;
	}
	return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
											const char *section,
											const char *keyword,
											uint32_t *buffer_len,
											char *buffer)
{
	strcpy(buffer, "stub");
	*buffer_len = strlen(buffer);
	return SYSTEMCONFIG_STATUS_OK;
}

const char* SYSTEMCONFIG_GetStatusString(SYSTEM_STATUS status)
{
	return "this only a stub";
}

