#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "systemconfig.h"
#include "pthread.h"

#define STUB_VERSION(__name) \
	SYSTEM_STATUS __name##_GetVersionString(char *pStaticVersionString); \
SYSTEM_STATUS __name##_GetVersionString(char *pStaticVersionString) \
{ \
	CREATE_VERSION_STRING(#__name, __DATE__, "STUB", pStaticVersionString); \
	return SYSINIT_STATUS_OK; \
}

#define STUB_RUNLEVELREQUEST(__name) \
	static CB_PARAMS __name##_params; \
SYSTEM_STATUS __name##_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle); \
SYSTEM_STATUS __name##_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle) \
{ \
	return Generic_RunLevelRequest(newstate, handle, & __name##_params); \
}

#define STUB(__name) \
	STUB_VERSION(__name) \
    STUB_RUNLEVELREQUEST(__name)

typedef struct cb_params
{
	SYSINIT_API_RunLevelNotification new_run_level;
	SYSINIT_ComponentHandle handle;
} CB_PARAMS;

SYSTEM_STATUS   Generic_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle, CB_PARAMS * params);

static SYSINIT_STATUS NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle, CB_PARAMS * params);
static void    *SysinitCBThread (void *params);
static void    *SysinitCBThread (void *params)
{
	CB_PARAMS      *cb_params = (CB_PARAMS *) params;

	if (cb_params != NULL)
	{
		(void) SYSINIT_API_NotifyRunLevelChanged (cb_params->handle, cb_params->new_run_level);
	}
	return (NULL);
}

SYSTEM_STATUS Generic_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle, CB_PARAMS * params)
{
	SYSTEM_STATUS   status = SYSINIT_STATUS_OK;

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
			NotifyNewState (SYSINIT_API_RunLevelNotificationInitialised, handle, params);
			break;
		case SYSINIT_RunLevelRequestPrepare:
			NotifyNewState (SYSINIT_API_RunLevelNotificationPrepared, handle, params);
			break;
		case SYSINIT_RunLevelRequestActive:
			NotifyNewState (SYSINIT_API_RunLevelNotificationActive, handle, params);
			break;
		case SYSINIT_RunLevelRequestPVR:
			NotifyNewState (SYSINIT_API_RunLevelNotificationPVR, handle, params);
			break;
		case SYSINIT_RunLevelRequestStandby:
			NotifyNewState (SYSINIT_API_RunLevelNotificationStandby, handle, params);
			break;
		case SYSINIT_RunLevelRequestShutdown:
			NotifyNewState (SYSINIT_API_RunLevelNotificationShutdown, handle, params);
			break;
		case SYSINIT_RunLevelRequestUndef:
		case SYSINIT_RunLevelRequestLastValue:
		default:
			break;
	}
	return status;
}

static SYSINIT_STATUS NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle, CB_PARAMS * params)
{
	pthread_t       sysinit_cb_thread;
	SYSINIT_STATUS  status = SYSINIT_STATUS_NOT_OK;
	int32_t         rv;

	params->new_run_level = state;
	params->handle = handle;

	/* Start a thread */
	rv = pthread_create (&sysinit_cb_thread, NULL, SysinitCBThread, params);
	if (rv == 0)
	{
		rv = pthread_detach (sysinit_cb_thread);
		status = SYSINIT_STATUS_OK;
	}
	return (status);
}

#include "stubs_list.h"
