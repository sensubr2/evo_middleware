#include <string.h>
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "diag_common.h"
#include "systemconfig.h"
#include "mdm.h"
#include "bem.h"
#include "camm.h"
#include "fem.h"
#include "mpm.h"
#include "msm.h"
#include "mcm.h"
#include "ssm_common.h"
#include "dbengine.h"
#include "pdm_common.h"
#include "systemlocator.h"
#include "msm_indexer.h"
#include "camm_mngt.h"
#include "bem_oc.h"
#include "sim_deviceman.h"
#include "mdm_device.h"
#include "mpm_device.h"
#include "sfm_comp.h"
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
#include "asm.h"
#include "asm_session.h"
#include "asm_playlist.h"
#endif /* FUSION_DYNAMIC_TSA_SUPPORTED  */

#include "diag_log.h"
#include "diag.h"

#include "msl_srv_mw.h"
#include "msl_srv_sysinit.h"
#include "msl_srv.h"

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

SYSTEM_STATUS MSL_SRV_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
	SYSTEM_STATUS   status = SYSINIT_STATUS_OK;
	SYSTEMTIME_CLOCK_CALENDAR utc_time = { 2006, 12, 31, 12, 00, 00 };

	DIAG_DECLARE_FUNCTION ("MSL_SRV_RunLevelRequest");
	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_Init ()))
	{
		return -1;
	}

	if (!SYSTEM_STATUS_IS_OK (status = DIAG_LOG_RegisterTraceSegment ("MSL_SRV", (uint32_t) strlen ("MSL_SRV"), NULL, &f_diag_id)))
	{
		return -1;
	}
	status = DIAG_LOG_SetTraceSettings (f_diag_id, DIAG_CMN_TRACE_FATAL | DIAG_CMN_TRACE_ERROR | DIAG_CMN_TRACE_WARN | DIAG_CMN_TRACE_MILESTONE | DIAG_CMN_TRACE_INFO);

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
			SYSTEMLOCATOR_Init ();
			SYSTEMTIME_SetTime (&utc_time, 2);
			MSM_INDEXER_Init ();
			MSM_MFS_Init ();
			BEM_OC_Init ();
			SIM_DEVICEMAN_Init ();
			if (!(SYSTEM_STATUS_IS_OK (MDM_DEVICE_Init ())))
			{
				return SYSINIT_STATUS_NOT_OK;
			}
			if (!(SYSTEM_STATUS_IS_OK (MPM_DEVICE_Init ())))
			{
				return SYSINIT_STATUS_NOT_OK;
			}
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
			ASM_SESSION_Init ();
			ASM_PLAYLIST_Init ();
#endif /* FUSION_DYNAMIC_TSA_SUPPORTED */
			MSL_SRV_SYSINIT_SetComponentHandle (handle);
			MSL_SRV_Init ();
#ifdef FUSION_CA_NAGRA_SUPPORTED
			//prefered provider id 0 taken from the file nck_init.c #define NCK_KERNEL_PROVIDER_ID 0  /* temporary */
			if (CAMM_MNGT_SetPreferredCAModule (0) != CAMM_STATUS_OK)
			{
				DIAG_LOG_ERROR (f_diag_id, ("FAILED to set the preffed CA Moudle with provider ID=%d", 0));
			}
#else /* !FUSION_CA_NAGRA_SUPPORTED */
			//prefered provider id 0x4e445300
			if (CAMM_MNGT_SetPreferredCAModule (0x4e445300) != CAMM_STATUS_OK)
			{
				DIAG_LOG_ERROR (f_diag_id, ("FAILED to set the preffed CA Moudle with provider ID=%d", 0x4e445300));
			}

#endif /* !FUSION_CA_NAGRA_SUPPORTED */
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationInitialised"));
			NotifyNewState (SYSINIT_API_RunLevelNotificationInitialised, handle);
			break;
		case SYSINIT_RunLevelRequestPrepare:
			NotifyNewState (SYSINIT_API_RunLevelNotificationPrepared, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationPrepared"));
			break;
		case SYSINIT_RunLevelRequestActive:
			MSL_SRV_RunLevelRequestActive ();
			NotifyNewState (SYSINIT_API_RunLevelNotificationActive, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationActive"));
			break;
		case SYSINIT_RunLevelRequestPVR:
			MSL_SRV_RunLevelRequestPVR ();
			NotifyNewState (SYSINIT_API_RunLevelNotificationPVR, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_RunLevelRequestPVR"));
			break;
		case SYSINIT_RunLevelRequestStandby:
			NotifyNewState (SYSINIT_API_RunLevelNotificationStandby, handle);
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationStandby"));
			break;
		case SYSINIT_RunLevelRequestShutdown:
			MDM_DEVICE_Term ();
			MPM_DEVICE_Term ();
			DIAG_LOG_INFO (f_diag_id, ("SYSINIT_API_RunLevelNotificationShutdown"));
			NotifyNewState (SYSINIT_API_RunLevelNotificationShutdown, handle);
			break;
		default:
			break;
	}
	return status;
}
