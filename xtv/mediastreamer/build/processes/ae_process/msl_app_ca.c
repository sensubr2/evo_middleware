#include <string.h>
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "diag_common.h"

#include "diag_log.h"
#include "diag.h"

#include "msl_app_ca.h"
#include "msl_srv.h"

#ifdef FUSION_CA_VIDEOGUARD_SUPPORTED
#include "vgc_hlp.h"
#include "vgc_api.h"
#include "vgc_rp.h"
#include "vgc_ai.h"
#include "vgc_apsec.h"
#include "vgc_bns.h"
#include "vgc_ntf.h"
#endif /* FUSION_CA_VIDEOGUARD_SUPPORTED  */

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

static void    *SysinitCBThread (void *params)
{
	CB_PARAMS      *cb_params = (CB_PARAMS *) params;

	if (cb_params != NULL)

	{
		(void) SYSINIT_API_NotifyRunLevelChanged (cb_params->handle, cb_params->new_run_level);
	}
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

SYSTEM_STATUS MSL_APP_CA_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
	SYSTEM_STATUS   status = SYSINIT_STATUS_OK;

	DIAG_DECLARE_FUNCTION ("MSL_APP_CA_RunLevelRequest");
	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_Init ()))
	{
		return -1;
	}

	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_RegisterTraceSegment ("MSL_APP_CA", (uint32_t) strlen ("MSL_APP_CA"), NULL, &f_diag_id)))
	{
		return -1;
	}
	status = DIAG_LOG_SetTraceSettings (f_diag_id, DIAG_CMN_TRACE_FATAL | DIAG_CMN_TRACE_ERROR | DIAG_CMN_TRACE_WARN | DIAG_CMN_TRACE_MILESTONE | DIAG_CMN_TRACE_INFO);

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
#ifdef FUSION_CA_VIDEOGUARD_SUPPORTED
			status = VGC_API_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_API_Init"), status);

			status = VGC_HLP_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_HLP_Init"), status);

			status = VGC_HLP_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_HLP_Init"), status);

			status = VGC_RP_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_RP_Init"), status);

			status = VGC_AI_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_AI_Init"), status);

			status = VGC_APSEC_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_APSEC_Init"), status);

			status = VGC_NTF_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_NTF_Init"), status);

			status = VGC_BNS_Init ();
			MSL_CHECK_STATUS (f_diag_id, ("Failed at VGC_BNS_Init"), status);
#endif /* FUSION_CA_VIDEOGUARD_SUPPORTED */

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
