#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>		/* for sleep() */
#include <stdlib.h>

#include "sysinit_common.h"
#include "sysinit_api.h"
#include "diag_common.h"
#include "systemconfig.h"

#include "diag_log.h"
#include "diag.h"

#include "msl_cunit_scd.h"

#if defined(DIAG_DEBUG) || defined(DIAG_RELEASE_DBG)
static uint32_t f_diag_id;
#endif

typedef struct cb_params
{
	SYSINIT_API_RunLevelNotification new_run_level;
	SYSINIT_ComponentHandle handle;
} CB_PARAMS;
static CB_PARAMS f_params;

static SYSINIT_STATUS NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle);
static void    *SysinitCBThread (void *params);

static void    *Watchdog_Thread (void *params);
static void    *SysinitCBThread (void *params)
{
	CB_PARAMS      *cb_params = (CB_PARAMS *) params;

	if (cb_params != NULL)

	{
		(void) SYSINIT_API_NotifyRunLevelChanged (cb_params->handle, cb_params->new_run_level);
	}
	return (NULL);
}

static void    *Watchdog_Thread (void *params)
{
	DIAG_DECLARE_FUNCTION ("Watchdog_Thread");
	(void) params;
	int             w_status;

	printf ("\nSCD Process is waiting for any subprocesses to die\n");
	DIAG_LOG_MIL (f_diag_id, ("Waiting for the first child to die (MW_Process)"));
	waitpid (-1, &w_status, 0);
	printf ("\nChild process reaped. Sleeping for 5 seconds.\n");
	DIAG_LOG_MIL (f_diag_id, ("Child process reaped. Sleeping for 5 seconds."));
	sleep (5);
	printf ("\nDone. Exiting now!\n");
	DIAG_LOG_MIL (f_diag_id, ("Done. Exiting now!"));
	exit (0);
	return (NULL);
}

static SYSINIT_STATUS NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle)
{
	pthread_t       sysinit_cb_thread;
	SYSINIT_STATUS  status = SYSINIT_STATUS_NOT_OK;
	int32_t         rv;

	DIAG_DECLARE_FUNCTION ("NotifyNewState");
	f_params.new_run_level = state;
	f_params.handle = handle;
	DIAG_LOG_INFO (f_diag_id, ("handle=%d, state=%d", handle, state));

	/* Start a thread */
	rv = pthread_create (&sysinit_cb_thread, NULL, SysinitCBThread, &f_params);
	if (rv == 0)
	{
		rv = pthread_detach (sysinit_cb_thread);
		status = SYSINIT_STATUS_OK;
	}
	return (status);
}

SYSTEM_STATUS MSL_CUNIT_SCD_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
	SYSTEM_STATUS   status = SYSINIT_STATUS_OK;

	pthread_t       watchdog_thread;
	int32_t         rv;

	DIAG_DECLARE_FUNCTION ("MSL_CUNIT_SCD_RunLevelRequest");
	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_Init ()))
	{
		return -1;
	}

	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_RegisterTraceSegment ("MSL_CUNIT_SCD", (uint32_t) strlen ("MSL_CUNIT_SCD"), NULL, &f_diag_id)))
	{
		return -1;
	}
	status = DIAG_LOG_SetTraceSettings (f_diag_id, DIAG_CMN_TRACE_FATAL | DIAG_CMN_TRACE_ERROR | DIAG_CMN_TRACE_WARN | DIAG_CMN_TRACE_MILESTONE | DIAG_CMN_TRACE_INFO);

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
			/* Start a thread */
			DIAG_LOG_INFO (f_diag_id, ("Creating watchdog thread"));
			rv = pthread_create (&watchdog_thread, NULL, Watchdog_Thread, NULL);
			if (rv == 0)
			{
				rv = pthread_detach (watchdog_thread);
			}
			else
			{
				DIAG_LOG_FATAL (f_diag_id, ("Creation failed!"));
			}
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationInitialised"));
			NotifyNewState (SYSINIT_API_RunLevelNotificationInitialised, handle);
			break;
		case SYSINIT_RunLevelRequestPrepare:
			NotifyNewState (SYSINIT_API_RunLevelNotificationPrepared, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationPrepared"));
			break;
		case SYSINIT_RunLevelRequestActive:
			NotifyNewState (SYSINIT_API_RunLevelNotificationActive, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationActive"));
			break;
		case SYSINIT_RunLevelRequestPVR:
			NotifyNewState (SYSINIT_API_RunLevelNotificationPVR, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_RunLevelRequestPVR"));
			break;
		case SYSINIT_RunLevelRequestStandby:
			NotifyNewState (SYSINIT_API_RunLevelNotificationStandby, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationStandby"));
			break;
		case SYSINIT_RunLevelRequestShutdown:
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationShutdown"));
			NotifyNewState (SYSINIT_API_RunLevelNotificationShutdown, handle);
			break;
		default:
			break;
	}
	return status;
}
