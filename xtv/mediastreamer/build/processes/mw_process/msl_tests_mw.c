#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "diag_common.h"
#include "systemconfig.h"

#include "diag_log.h"
#include "diag.h"

#include "msl_tests_mw.h"
#ifdef MSL_PYTHON
#include "msl_python.h"
#endif /* MSL_PYTHON */
#ifdef WITH_LABRAT
#include "msl_srv.h"
#include "lrt_target.h"
#endif /* WITH_LABRAT */

#ifdef MS_CUNIT_AUTORUN
/* Added to support Media Streamer testing environment. */
#include "mscunit.h"
#endif /* MS_CUNIT_AUTORUN  */

#if defined(DIAG_DEBUG) || defined(DIAG_RELEASE_DBG)
static uint32_t f_diag_id;
#endif

typedef struct cb_params
{
	SYSINIT_API_RunLevelNotification new_run_level;
	SYSINIT_ComponentHandle handle;
} CB_PARAMS;
static CB_PARAMS f_params;

#ifdef WITH_LABRAT
#define LABRAT_CONFIG_FILE "labrat.cfg"
#endif

static SYSINIT_STATUS NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle);
static void    *SysinitCBThread (void *params);

#ifdef MS_CUNIT_AUTORUN
static void    *MS_CUNIT_Thread (void *params);
#endif
static void    *SysinitCBThread (void *params)
{
	CB_PARAMS      *cb_params = (CB_PARAMS *) params;

	if (cb_params != NULL)

	{
		(void) SYSINIT_API_NotifyRunLevelChanged (cb_params->handle, cb_params->new_run_level);
	}
	return (NULL);
}

#ifdef MS_CUNIT_AUTORUN
static void    *MS_CUNIT_Thread (void *params)
{
	DIAG_DECLARE_FUNCTION ("MS_CUNIT_Thread");
	char           *group_name;

	(void) params;

	/* Added to support Media Streamer testing environment. */
	printf ("mscunit Sleep for 30 seconds\n");
	DIAG_LOG_INFO (f_diag_id, ("Sleeping for 30 seconds before starting"));
	sleep (30);
	printf ("mscunit calling MSCUNIT_Init\n");
	group_name = getenv ("CUNIT");
	printf (" mscunit group name is %s \n", group_name);
	DIAG_LOG_MIL (f_diag_id, ("Calling MSCUNIT_Init(group_name=%s)", group_name ? group_name : "<NOT SET>"));
	MSCUNIT_Init (group_name,	/* group name or "-i" for interactive */
		      1 /* number of loops */ );
	printf ("mscunit MSCUNIT_Init finished \n");
	DIAG_LOG_MIL (f_diag_id, ("MSCUNIT_Init() returned. Calling exit(0)"));
	exit (0);
	return (NULL);
}
#endif /* MS_CUNIT_AUTORUN */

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

SYSTEM_STATUS MSL_TESTS_MW_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
	SYSTEM_STATUS   status = SYSINIT_STATUS_OK;

#ifdef MS_CUNIT_AUTORUN
	pthread_t       ms_cunit_thread;
	int32_t         rv;
#endif
#ifdef WITH_LABRAT
	SYSTEMCONFIG_HANDLE fileHandle;
	uint32_t        size = 32;
	char            baseport[8];
	char            labrat_proc_name[32];
#endif /* WITH_LABRAT */

	DIAG_DECLARE_FUNCTION ("MSL_TESTS_MW_RunLevelRequest");
	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_Init ()))
	{
		return -1;
	}

	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_RegisterTraceSegment ("MSL_TESTS", (uint32_t) strlen ("MSL_TESTS"), NULL, &f_diag_id)))
	{
		return -1;
	}
	status = DIAG_LOG_SetTraceSettings (f_diag_id, DIAG_CMN_TRACE_FATAL | DIAG_CMN_TRACE_ERROR | DIAG_CMN_TRACE_WARN | DIAG_CMN_TRACE_MILESTONE | DIAG_CMN_TRACE_INFO);

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
#ifdef MS_CUNIT_AUTORUN
			/* Start a thread */
			DIAG_LOG_INFO (f_diag_id, ("Creating MS_CUNIT thread"));
			rv = pthread_create (&ms_cunit_thread, NULL, MS_CUNIT_Thread, NULL);
			if (rv == 0)
			{
				rv = pthread_detach (ms_cunit_thread);
			}
			else
			{
				DIAG_LOG_FATAL (f_diag_id, ("Creation failed!"));
			}
#endif
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationInitialised"));
			NotifyNewState (SYSINIT_API_RunLevelNotificationInitialised, handle);
			break;
		case SYSINIT_RunLevelRequestPrepare:
			NotifyNewState (SYSINIT_API_RunLevelNotificationPrepared, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationPrepared"));
			break;
		case SYSINIT_RunLevelRequestActive:
#ifdef MSL_PYTHON
			MSL_SRV_PYTHON_Init ();
#endif /* MSL_PYTHON */
#ifdef WITH_LABRAT
			status = SYSTEMCONFIG_OpenFile (LABRAT_CONFIG_FILE, &fileHandle);
			MSL_CHECK_STATUS ((f_diag_id), ("failed to open config file: %s", LABRAT_CONFIG_FILE), (status));

			size = sizeof (labrat_proc_name);
			status = SYSTEMCONFIG_GetStringValue (fileHandle, "LABRAT", "NAME_MW_PROCESS", &size, labrat_proc_name);
			MSL_CHECK_STATUS ((f_diag_id), ("Failed value for MW_Process in section [labrat]"), (status));

			size = sizeof (baseport);
			status = SYSTEMCONFIG_GetStringValue (fileHandle, "LABRAT", "BASEPORT", &size, baseport);
			MSL_CHECK_STATUS ((f_diag_id), ("Failed value for baseport in section [labrat]"), (status));

			status = SYSTEMCONFIG_CloseFile (fileHandle);
			MSL_CHECK_STATUS ((f_diag_id), ("failed to close config file %s, SYSTEMCONFIG_CloseFile", LABRAT_CONFIG_FILE), (status));

			LRT_TARGET_SetConfigVariable ("LRT_BASE_PORT", baseport);
			LRT_TARGET_Init (labrat_proc_name);
#endif /* WITH_LABRAT */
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
