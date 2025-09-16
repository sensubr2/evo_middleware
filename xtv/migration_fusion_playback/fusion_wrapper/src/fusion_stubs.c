#include "xtvtypes.h"
#include "xi64api.h"
#include "msm_dli_common.h"
#include "msm_control.h"
#include "rasp_hil.h"
#include "rasp_com.h"
#include "msm_pfm.h"
#include "msm_acq_mfs.h"
#include "pdm_fs.h"
#include "system_common.h"
#include "meta_utl.h"
#include "meta_rsp.h"
#include "msm_util.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_TO_IVP_WRAPPER_FILE_ID, "fusion_stubs");

SYSTEM_STATUS DliMfsConvertBytesToTime (const char*     directoryHandle,
                                       XI64              bytes,
                                       XI64             *pTime)
{
	XDEBUG_DEFINE_FUNC_INFO("DliMfsConvertBytesToTime");

    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);

    return MSM_DLI_STATUS_OK;
}

SYSTEM_STATUS DliMfsConvertTimeToBytes (const char*     directoryHandle,
                                       XI64              Time,
                                       XI64             *pBytes)
{
	XDEBUG_DEFINE_FUNC_INFO("DliMfsConvertTimeToBytes");

    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);

    return MSM_DLI_STATUS_OK;
}

XBOOL MSM_IsReady(void)
{
	XDEBUG_DEFINE_FUNC_INFO("MSM_IsReady");

    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);

    return XTRUE;
}


XSTATUS RaspOpen (XCONNECTION           connectionHandle,
                  RASP_HIGH_CONTEXT     raspHighConHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspOpen");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

XSTATUS RaspPrepare (XCONNECTION            connectionHandle,
                    RASP_HIGH_CONTEXT       raspHighConHandle,
                    XULONG                  eventMask,
                    RASP_INDEXER_EVENT_TYPE eventType,
                    RASP_TS_MODE            rspTsMode)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspPrepare");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

XSTATUS RaspRun (   XCONNECTION         connectionHandle,
                    RASP_HIGH_CONTEXT   raspHighConHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspRun");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

XSTATUS RaspFree    (XCONNECTION            connectionHandle,
                    RASP_HIGH_CONTEXT       raspHighConHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspFree");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

XSTATUS RaspClose ( XCONNECTION             connectionHandle,
                    RASP_HIGH_CONTEXT       raspHighConHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspClose");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

XSTATUS RaspHighShutdown(void)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspHighShutdown");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

XSTATUS RaspHighEnableRasp  (COMMON_RASP_CAPS          *pRaspCapabilities,
                        COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS   *pRaspPayloadQueueCapabilities)
{
	XDEBUG_DEFINE_FUNC_INFO("RaspHighEnableRasp");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PFM_GarbageCollect(const PFM_GCR_INFO *pGC_info)
{
	XDEBUG_DEFINE_FUNC_INFO("PFM_GarbageCollect");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS  PFM_OpenGCSession (const PFM_GC_SESSION_INFO *pGC_session_info)
{
	XDEBUG_DEFINE_FUNC_INFO("PFM_OpenGCSession");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS  PFM_CloseGCSession (void)
{
	XDEBUG_DEFINE_FUNC_INFO("PFM_CloseGCSession");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PFM_RebootCleanup( SYSTEMLOCATOR_Handle  shrec_locator, XI64 const*pSafetyFactorTime, XI64 const*pEndBytes, XUCHAR *pTrunc_result)
{
	XDEBUG_DEFINE_FUNC_INFO("PFM_RebootCleanup");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS MSM_ACQ_ShrecRebootRecovery(const char* dir_path, MSM_MFS_ACQ_STATUS *pShrec_status)
{
	XDEBUG_DEFINE_FUNC_INFO("MSM_ACQ_ShrecRebootRecovery");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_GetPrimaryDevice(SYSTEMCOMMON_DEVICE_HANDLE *devHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_GetPrimaryDevice");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_DevGetUID(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_FS_UID *uid)
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_DevGetUID");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_DevGetMountPoint(SYSTEMCOMMON_DEVICE_HANDLE devHandle, const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize )
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_DevGetMountPoint");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_GetMountPoint( const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize )
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_GetMountPoint");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_RegisterStateListener( const uint8_t *partition, PDM_FS_Notify_Callback listener, PDM_FS_NotifyHandle *handle )
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_RegisterStateListener");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_UnregisterStateListener( PDM_FS_NotifyHandle handle )
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_UnregisterStateListener");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

SYSTEM_STATUS PDM_FS_AcknowledgeStateChange(PDM_FS_NotifyHandle handle, PDM_FS_State state)
{
	XDEBUG_DEFINE_FUNC_INFO("PDM_FS_AcknowledgeStateChange");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

int POSIX_HLP_SyncDir(const char * file_name )
{
	XDEBUG_DEFINE_FUNC_INFO("POSIX_HLP_SyncDir");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return 0;
}

/* MFSREBOOT_DiskCleanup is stubbed */
/* DbengineSystemUtilContextMalloc is stubbed */
/* DbengineSystemUtilContextFree is stubbed */



/*******STUBBING META RASP FUNCTIONS SINCE META RASP COMPILATION HAS BEEN EXCLUDED******************/
META_STATUS MetaRspGetLastRaspEvent (META_CONTEXT		masterConHandle,
									 META_TIME		   *pLastRaspEventTime,
									 META_PACKET_NUM   *pLastRaspEventPkt)

{
	XDEBUG_DEFINE_FUNC_INFO("MetaRspGetLastRaspEvent");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_FAILURE;
}


META_STATUS MetaRaspRelRaspHighConHandle (RASP_HIGH_CONTEXT    raspHighConHandle,
										  META_CONTEXT		   masterConHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("MetaRaspRelRaspHighConHandle");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_FAILURE;
}

META_STATUS MetaRaspRegEventNotify	(META_FN_RASP_EVENT_NOT		fnEventNotify)
{
	XDEBUG_DEFINE_FUNC_INFO("MetaRaspRegEventNotify");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_SUCCESS;
}

META_STATUS MetaRspIsPtsIndexingSupported(XBOOL *pbPtsIndexingSupportedInCfgFile)
{
	XDEBUG_DEFINE_FUNC_INFO("MetaRspIsPtsIndexingSupported");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_FAILURE;
}

META_STATUS MetaRspIsTickEventSupported(XBOOL *pBTickEventSupported)
{
	XDEBUG_DEFINE_FUNC_INFO("MetaRspIsTickEventSupported");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_FAILURE;
}


META_STATUS MetaRaspGetRaspHighConHandle (XCONNECTION			connectionHandle,
										  META_CONTEXT			masterConHandle,
										  RASP_HIGH_CONTEXT    *pRaspHighConHandle)
{
	XDEBUG_DEFINE_FUNC_INFO("MetaRaspGetRaspHighConHandle");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_FAILURE;
}

META_STATUS MetaRaspRegLastUnreportedPtsNotify	(META_FN_LAST_UNREPORTED_PTS_NOTIFY			fnLastUnreportedPtsNotify)

{
	XDEBUG_DEFINE_FUNC_INFO("MetaRaspRegLastUnreportedPtsNotify");
    XDEBUG_ERR1_1("FUSION MIGRATION: %s is stubbed\n",__func__);
    return META_SUCCESS;
}

