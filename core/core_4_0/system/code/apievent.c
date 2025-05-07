
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "apievent.h"
#include "apiusrio.h"

extern STATUS KH_ChangekeyHandlingMode(KEY_HANDLING_MODE new_mode);
extern KEY_HANDLING_MODE KH_GetCurrentKeyHandlingMode(void);
extern STATUS KH_GetKeyInfoFromHandle (ULONG key_handle,KEY_QUALIFIER* pkey_info);



#ifdef ADVANCE_KEY_EVENT
#define KEY_HANDLING_MODE_VALID(mode) ((mode > KEY_HANDLING_MODE_NONE) \
											&& (mode < KEY_HANDLING_MODE_MAX))

STATUS APIChangeKeyHandlingMode(KEY_HANDLING_MODE new_mode)
{
	STATUS status = NOT_OK;

	if(!KEY_HANDLING_MODE_VALID(new_mode))
	{
		return NOT_OK;
	}

	status = KH_ChangekeyHandlingMode(new_mode);

	return status;

}

KEY_HANDLING_MODE APIGetCurrentKeyHandlingMode(void)
{
	KEY_HANDLING_MODE mode = KEY_HANDLING_MODE_NONE;

	mode = KH_GetCurrentKeyHandlingMode();

	return mode;
}


STATUS APIGetKeyInfoFromHandle (
						ULONG key_handle,
						KEY_QUALIFIER* pkey_info)
{
	STATUS status = NOT_OK;

	if(pkey_info == NULL)
	{
		return NOT_OK;
	}
	else
	{
		status = KH_GetKeyInfoFromHandle(key_handle, pkey_info);
	}
	return status;
}

#endif

void APISetTimeLastUpnpEvent()
{
    SetTicksSinceLastUpnpEvent();
}



