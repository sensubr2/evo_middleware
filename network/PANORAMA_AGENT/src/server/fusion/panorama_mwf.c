/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.


P R O P R I E T A R Y		C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================

\Implementation details:

===========================================================================

\*****************************************************************************/


/******************************************************************************\
\Include files
\******************************************************************************/
/* system include files */

#include <string.h>
#include <pthread.h>

#include "pan_common.h"

#include "pan_mt.h"
#include "pan_main.h"
#include "pan_utils.h"

#include "panorama_mwf_debug.h"
#include "panorama_mwf.h"
#include "panorama_agent.h"
#include "panorama_mwf_common.h"
#include "panmw.h"
#include "panorama_server.h"

#include "sysinit_api.h"
#include "systemconfig.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "memman.h"
#include "ipc_server.h"
#include "systemutil.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "pdm_common.h"
#include "pdm_fs.h"
#include "system_exception.h"
#include "prefs_common.h"
#include "spm_api.h"
#include "pdm_fs.h"
#include "pcat_view.h"
#include "spm_api_network.h"
#include "http_api_async.h"
#include "http_api.h"
#include "ssm_api.h"
#include "pan_cmd_reboot_reset.h"
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "panmw_pdm.h"
#ifdef PAN_CFG_HTTP_CNR
#include "httpserver_api.h"
#endif /*PAN_CFG_HTTP_CNR*/


/******************************************************************************\
\Definitions
\******************************************************************************/

typedef struct PAN_SYSINIT_EVENT_Tag{
	SYSINIT_RunLevelRequest newstate;
	SYSINIT_ComponentHandle handle;
}PAN_SYSINIT_EVENT;

#define PANORAMA_MWF_CONFIG_FILENAME "pan.cfg"

#define PANORAMA_MWF_MEMMAN_CONFIG_FILE_SECTION_NAME "pan_server_mem_pool"

#define PANORAMA_MWF_MEMMAN_SRV_POOL_NAME "name"

#define PANORAMA_MWF_MEMMAN_SRV_POOL_SIZE "size"

#define PANORAMA_MWF_MEMMAN_SRV_POOL_FLAG "flag"

#define PANORAMA_MWF_MAX_POOL_NAME_LENGTH 255U

#define PANORAMA_MWF_MAX_ATTRIBS_FOR_PAN_INIT 20

#define PANORAMA_MWF_ATTRIB_NAME_LEN 255U

#define PANORAMA_MWF_ATTRIB_VAL_LEN 255U

static bool activeActionsPerformed = false;
static SYSINIT_API_RunLevelNotification currentRunLevel = SYSINIT_API_RunLevelNotificationUndef;

/******************************************************************************\
\Constants
\******************************************************************************/


/******************************************************************************\
\Functions prototypes
\******************************************************************************/

static void PanoramaMwfHandleRunLevelRequestMsg (PAN_SYSINIT_EVENT* pEvent);
static void PanoramaMwfUpdatePanoramaURL (void* data);

static SYSTEM_STATUS PanMWFBuildAttribsForPanInit(PANMW_ATTRIB_T* attribs, uint32_t numAttribs);
static void PANORAMA_ServerPropListener(uint32_t user_tag, SPM_API_ListenerHandle listenerHandle);
static SYSTEM_STATUS PanMwfAssembleFullPath(SYSTEMCONFIG_HANDLE fileH, const char* partitionKeyword,
											const char* relPathKeyword, char* buf, uint32_t bufLen);
static SYSTEM_STATUS PanoramaMWFShutdownMT(void* data);

static SPM_API_ListenerHandle g_SPM_API_handle;

/******************************************************************************\
\Variables
\******************************************************************************/

/* debug definitions */
/******************************************************************************\
\Functions bodies
\******************************************************************************/
static PANMW_STAT PANORAMA_AGENT_Reboot( void )
{
	PANOS_DECLARE_FUNCTION("PANORAM_AGENT_REBOOT");

	PANOS_LOG_INFO( "SPM_API_Shutdown_Initiate is called with shutdownType SPM_API_SHUTDOWN_CLEAN_RESTART" );
	if ( SPM_API_STATUS_OK == SPM_API_Shutdown_Initiate(SPM_API_SHUTDOWN_CLEAN_RESTART) )
	{
		return PANMW_STAT_OK;
	}
	else
	{
		PANOS_LOG_RETURN("SPM_API_Shutdown_Initiate(SPM_API_SHUTDOWN_CLEAN_RESTART) return error!");
		return PANMW_STAT_ERR;
	}
}


static PANMW_STAT PANORAMA_AGENT_Reset(const PAN_CMD_ResetOptions* resetOptions)
{
	SPM_API_SHUTDOWN_TYPE type = SPM_API_SHUTDOWN_UNDEF;
	PREFS_API_SessionHandle sessionHandle = 0;


	PANOS_DECLARE_FUNCTION("PANORMA_AGENT_Reset");

	if ( resetOptions->flags & PAN_CMD_RESET_FLAG_LOCAL_SETTINGS )
	{
		/* Factory Reset */
		/* isSync indicate wheter to reset the setting stored on the PS on remote location or not 
		   true - after factory reset also synchonize the setting with the remote content e.g. return the setting on the PS to default also
		   false - the remote setting storage will remain with current user setting.
		  */
		bool isSync = false;

		if ( resetOptions->flags & PAN_CMD_RESET_FLAG_REMOTE_SETTINGS )
		{
			isSync = true;
		}

		if ( resetOptions->flags & PAN_CMD_RESET_FLAG_DISK_FORMAT )
		{
			type = SPM_API_SHUTDOWN_FACTORY_RESET;
		}
		else
		{
			type = SPM_API_SHUTDOWN_FACTORY_RESET_RETAINING_CONTENT;
		}

		PANOS_LOG_INFO( "Start PREFS_API_Session_RestoreDefaults with %s (flags=%d) ", (isSync ? "Default": "Current" ), resetOptions->flags );
		if ( PREFS_API_STATUS_OK == PREFS_API_CreateSession( &sessionHandle ) )
		{
			PREFS_API_Session_RestoreDefaultsFromHeadEnd( sessionHandle, PREFS_API_CLASS_TYPE_SESSION, isSync );
			PREFS_API_Session_CommitPermanent( sessionHandle );
			PREFS_API_DestroySession( sessionHandle );
		}
		else
		{
			PANOS_LOG_INFO( "Fail to create PREFS Session!" );
		}

	}
	else if ( resetOptions->flags & PAN_CMD_RESET_FLAG_DISK_FORMAT )
	{
		/* Format disk */
		type = SPM_API_SHUTDOWN_FULL_SYSTEM_RESET;
	}
	else
	{
		PANOS_LOG_ASSERT( false );
	}

	PANOS_LOG_INFO(	"SPM_API_Shutdown_Initiate is called with shutdownType=%d", type );
	if ( SPM_API_STATUS_OK == SPM_API_Shutdown_Initiate( type ) )
	{
		return PANMW_STAT_OK;
	}
	else
	{
		PANOS_LOG_ERROR("SPM_API_Shutdown_Initiate(%d) return error!",type);
		return PANMW_STAT_ERR;
	}
}

SYSINIT_STATUS PANORAMA_AGENT_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
											 SYSINIT_ComponentHandle handle)
{
	SYSTEM_STATUS stat = PANORAMA_AGENT_STATUS_OK;
	PAN_SYSINIT_EVENT sysinitEvent = {newstate, handle};
  
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_RunLevelRequest");

	if (SYSINIT_RunLevelRequestInitialise==newstate)
	{
		PANORAMA_MWF_XDEBUG_Init();


	}

	PanoramaMwfHandleRunLevelRequestMsg(&sysinitEvent);


	stat = SYSINIT_STATUS_OK;
	 

	if (SYSINIT_STATUS_OK != stat){
		stat = SYSINIT_STATUS_NOT_OK;
	}
	return stat;
}


static void PANORAMA_ServerPropListener(uint32_t user_tag, SPM_API_ListenerHandle listenerHandle)
{
	PANOS_DECLARE_FUNCTION("PANORAMA_ServerPropListener");
	PANOS_LOG_FN_ENTRY();
	PAN_MT_CallByRef(PanoramaMwfUpdatePanoramaURL, NULL);
}

/*===========================================================================*/


/*----------------------------------------------------------------------------*/
static void PanoramaMwfUpdatePanoramaURL (void* data)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	SYSTEMSTRING_Handle strHandle = SYSTEMSTRING_NULL_HANDLE;
	char * url = NULL;
	PANOS_DECLARE_FUNCTION("PanoramaMwfUpdatePanoramaURL");
	PANOS_LOG_FN_ENTRY();
	sysStat = SPM_API_Network_CreateServerStringProp(SPM_API_NETWORK_SERVER_ACS, SPM_API_NETWORK_SERVER_PROPID_S_URI, &strHandle);
	if (SYSTEM_STATUS_IS_OK(sysStat))
	{
		sysStat = panParamGetStringFromSystemString(strHandle, &url);
	}
	if (SYSTEM_STATUS_IS_OK(sysStat))
	{
		PAN_ATTR_VAL val = {.dt=PAN_DATATYPE_string, .ds={.string.buf = url}};
		PAN_SetAttrValue(PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL, &val);
	}
	panParamFreeString(url);
	(void) FREE_SYSTEMSTRING(&strHandle);
}
/*----------------------------------------------------------------------------*/
static void PanoramaMwfHandleRunLevelRequestMsg (PAN_SYSINIT_EVENT* pEvent)
/*!<
  \Description: handles the change run level request msg
  \Parameters:
  pMsg - the message.
  \Returns: SYSTEM_STATUS_OK on successful completion
  other SYSTEM_STATUS value if error occured
  \*----------------------------------------------------------------------------*/
{
	SYSTEM_STATUS stat = PANORAMA_AGENT_STATUS_OK;
	PANMW_ATTRIB_T attribs[] = {
		{PANMW_ATTR_CODE_S_CFG_FILE},
		{PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR},
		{PANMW_ATTR_CODE_S_FILES__SAMPLER_STORAGE_DIR},
	};
	uint32_t numAttribs = sizeof(attribs)/sizeof(attribs[0]);
	SYSINIT_API_RunLevelNotification notify = SYSINIT_API_RunLevelNotificationUndef;
	
	PANOS_DECLARE_FUNCTION("PanoramaMwfHandleRunLevelRequestMsg");

	switch (pEvent->newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
			PANOS_LOG_INFO("SYSTEMCONFIG_Init");
			stat = SYSTEMCONFIG_Init(); E(stat);

			/* create the memory pool used by panorma_mwf.c */

			PANOS_LOG_INFO("calling IPC_SERVER_Init");
			stat = IPC_SERVER_Init(); E(stat);

			PANOS_LOG_INFO("calling SSM_API_Init");
			stat = SSM_API_Init(); E(stat);

			PANOS_LOG_INFO("calling PDM_FS_Init");
			stat = PDM_FS_Init(); E(stat);

			PANOS_LOG_INFO("calling PanMWFBuildAttribsForPanInit");
			stat = PanMWFBuildAttribsForPanInit(attribs, numAttribs); E(stat);

			PANOS_LOG_INFO("calling PANMW_M2P_PanInit");
			stat = PANMW_M2P_PanInit(attribs, numAttribs); E_SET(PANMW_STAT_OK == stat, stat, PAN_STATUS_FAILURE);
                        
                        PAN_RegisterRebootFunc( PANORAMA_AGENT_Reboot );
                        PAN_CMD_RegisterResetFunc( PANORAMA_AGENT_Reset );


			notify = SYSINIT_API_RunLevelNotificationInitialised;

			break;
		case SYSINIT_RunLevelRequestPrepare:
			PANOS_LOG_INFO("calling SYSTEMSTRING_Init");
			stat = SYSTEMSTRING_Init(); E(stat);

			notify = SYSINIT_API_RunLevelNotificationPrepared;

			break;
		case SYSINIT_RunLevelRequestActive:
			/* free the PCAT views of recorded and failed recording */
			if (SYSTEM_STATUS_IS_OK(stat)){
				PANORAMA_MWF_FREE_PCAT_VIEW();
			}

			/* run this code only if we come from initialize run level request */
			if (false == activeActionsPerformed)
			{
				/* create the PCAT view */
				if (SYSTEM_STATUS_IS_OK(stat)){
					stat = PCAT_VIEW_Init();
					if (!SYSTEM_STATUS_IS_OK(stat)){
						PANOS_LOG_FATAL("PCAT_VIEW_Init failed 0x%x",stat);
					}
				}
				PANOS_LOG_INFO("calling PREFS_API_Init");
				stat = PREFS_API_Init(); E(stat);

				PANOS_LOG_INFO("calling SPM_API_Init");
				stat = SPM_API_Init(); E(stat);

				PANOS_LOG_INFO("calling SPM_API_Network_RegisterServerPropListener");
				stat = SPM_API_Network_RegisterServerPropListener(
					PANORAMA_ServerPropListener,
					0, &g_SPM_API_handle); E(stat);

				PanoramaMwfUpdatePanoramaURL(NULL);

				PANOS_LOG_INFO("calling PDM_DEVICES_Init");
				stat = PDM_DEVICES_Init(); E(stat);
				
				PANOS_LOG_INFO("calling PANMW_PDM_Init");
				stat = PANMW_PDM_Init(); E(stat);

				PANOS_LOG_INFO("calling PANORAMA_MWF_Init");
				stat = PANORAMA_MWF_Init(); E(stat);

				PANOS_LOG_INFO("PANORAMA_SERVER_Init");
				stat = PANORAMA_SERVER_Init(); E(stat);
				PANOS_LOG_INFO("calling PANMW_M2P_MWReady");
/*				stat = PANMW_M2P_MWReady(); E_SET(PANMW_STAT_OK == stat, stat, PAN_STATUS_FAILURE); */

				PANOS_LOG_INFO("calling PANORAMA_MWF_InitTheCb");
				stat = PANORAMA_MWF_InitTheCb(); E(stat);

				activeActionsPerformed = true;
			}

			notify = SYSINIT_API_RunLevelNotificationActive;

			break;
		case SYSINIT_RunLevelRequestPVR:
			notify = SYSINIT_API_RunLevelNotificationPVR;
			if (SYSTEM_STATUS_IS_OK(stat)){
				stat = PANORAMA_MWF_CREATE_PCAT_VIEW();
			}
			break;

		case SYSINIT_RunLevelRequestShutdown:
			stat = SSM_API_Term();
			E_WARN_STAT(stat);
                    if (currentRunLevel != SYSINIT_API_RunLevelNotificationShutdown)
                    {
                    PAN_CMD_UnRegisterRebootFunc();
                	PAN_CMD_UnRegisterResetFunc();

			/* stopping MWF on PAN's thread and waiting for completion */
			PAN_MT_Deasnychronize(PanoramaMWFShutdownMT, NULL);

			(void)PANMW_M2P_PanTerm();

			PANORAMA_MWF_FREE_PCAT_VIEW();
			(void)PCAT_VIEW_Term();
			PANORAMA_SERVER_Term();

				stat = PREFS_API_Term();
				E_WARN_STAT(stat);
				stat = SPM_API_Network_UnregisterServerPropListener(g_SPM_API_handle);
				E_WARN_STAT(stat);
				stat = SPM_API_Term();
				E_WARN_STAT(stat);
				PANMW_PDM_Term();
				stat = PDM_FS_Term();
				E_WARN_STAT(stat);				
				stat = PDM_DEVICES_Term();
				E_WARN_STAT(stat);
			stat = SYSTEMSTRING_Term();
			E_WARN_STAT(stat);
			stat = IPC_SERVER_Term();
			E_WARN_STAT(stat);


			
			activeActionsPerformed = false;

			notify = SYSINIT_API_RunLevelNotificationShutdown;
                    }
			break;


		default:
			PANOS_LOG_FATAL("wrong state passed");
			break;
	}

	if(notify != SYSINIT_API_RunLevelNotificationUndef){
		SYSINIT_API_NotifyRunLevelChanged(pEvent->handle, notify);
		currentRunLevel = notify;
	}

E_EXIT:

	return;
}

/*----------------------------------------------------------------------------*\
  Description: builds the attributes list for PANMW_M2P_PanInit()
  Returns	:
  Paremeters : attribs[out]
  pNumAttribs [out]
  \*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PanMWFBuildAttribsForPanInit(PANMW_ATTRIB_T* attribs, uint32_t numAttribs)
{
	SYSTEM_STATUS	   stat = PANORAMA_AGENT_STATUS_OK;
	SYSTEMCONFIG_HANDLE fileH = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			j;
	static char defaultStoragePath[128];
	static char samplerStoragePath[128];

	PANOS_DECLARE_FUNCTION("PanMWFBuildAttribsForPanInit");


	stat = SYSTEMCONFIG_OpenFile(PANORAMA_MWF_CONFIG_FILENAME, &fileH);
	if (!SYSTEM_STATUS_IS_OK(stat)){
		PANOS_LOG_FATAL("SYSTEMCONFIG_OpenFile failed 0x%x",stat);
	}

	PANOS_LOG_INFO("panCfgNumOfAttrs = %d", numAttribs);
		
	for (j = 0 ; (j < numAttribs) && (SYSTEM_STATUS_IS_OK(stat)); j++)
	{
		switch(attribs[j].attrCode)
		{
			case PANMW_ATTR_CODE_S_CFG_FILE:
				attribs[j].value.dt = PAN_DATATYPE_string;
				attribs[j].value.ds.string.buf = PANORAMA_MWF_CONFIG_FILENAME;
				break;
			case PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR:
				stat = PanMwfAssembleFullPath(fileH, "persistent_configuration_file_partition",
											  "persistent_configuration_file_relative_path", defaultStoragePath, sizeof(defaultStoragePath));
				attribs[j].value.dt = PAN_DATATYPE_string;
				attribs[j].value.ds.string.buf = defaultStoragePath;
				break;
			case PANMW_ATTR_CODE_S_FILES__SAMPLER_STORAGE_DIR:
				stat = PanMwfAssembleFullPath(fileH, "sampler_db_file_partition",
											  "sampler_db_file_relative_path", samplerStoragePath, sizeof(samplerStoragePath));
				attribs[j].value.dt = PAN_DATATYPE_string;
				attribs[j].value.ds.string.buf = samplerStoragePath;
			break;
			default:
				PANOS_LOG_ERROR("unknown attrib=%u",attribs[j].attrCode);
				stat = PANORAMA_AGENT_STATUS_FAILURE;
				break;
		}
	}

	if(SYSTEMCONFIG_HANDLE_INVALID != fileH){
		(void)SYSTEMCONFIG_CloseFile(fileH);
	}

	return stat;
}

static SYSTEM_STATUS PanMwfAssembleFullPath(SYSTEMCONFIG_HANDLE fileH, const char* partitionKeyword,
											const char* relPathKeyword, char* buf, uint32_t bufLen)
{
	SYSTEM_STATUS stat = PANORAMA_AGENT_STATUS_OK;
	char keywordBuf[64];
	uint32_t keywordBufLen = sizeof(keywordBuf)-1U;
        int bufSizeLeft = bufLen-1;
	PANOS_DECLARE_FUNCTION("PanMwfAssembleFullPath");

	stat = SYSTEMCONFIG_GetStringValue(fileH, "files", partitionKeyword, &keywordBufLen, keywordBuf);
	if(SYSTEMCONFIG_STATUS_OK != stat)
	{
		PANOS_LOG_ERROR(
						   "SYSTEMCONFIG_GetStringValue(fileH=0x%x, section=files, keyword=%s, bufLen=%u, buf=%p) = %s",
						   fileH, partitionKeyword, keywordBufLen, keywordBuf, SYSTEMCONFIG_GetStatusString(stat));
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
		keywordBuf[keywordBufLen] = '\0';
		stat = PDM_FS_GetMountPoint( (const uint8_t *) keywordBuf, (uint8_t *)buf, bufLen);
		if(!SYSTEM_STATUS_IS_OK(stat))
		{
			PANOS_LOG_ERROR(
							   "PDM_FS_GetMountPoint(part=%s, buf=%p, bufLen=%u) = 0x%x",
							   keywordBuf, buf, bufLen, stat);
		}
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
		keywordBufLen = sizeof(keywordBuf)-1U;
		stat = SYSTEMCONFIG_GetStringValue(fileH, "files", relPathKeyword, &keywordBufLen, keywordBuf);
		if(SYSTEMCONFIG_STATUS_OK != stat)
		{
			PANOS_LOG_ERROR(
							   "SYSTEMCONFIG_GetStringValue(fileH=0x%x, section=files, keyword=%s, bufLen=%u, buf=%p) = %s",
							   fileH, relPathKeyword, keywordBufLen, keywordBuf, SYSTEMCONFIG_GetStatusString(stat));
		}
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
		keywordBuf[keywordBufLen] = '\0';
		if(strlen(keywordBuf)+strlen(buf) >= bufLen){
			PANOS_LOG_ERROR("strlen(keywordBuf):=%u + strlen(buf):=%u < bufLen:=%u",
														  strlen(keywordBuf),strlen(buf),bufLen);
			stat = PANORAMA_AGENT_STATUS_FAILURE;
		}
		else{
                    bufSizeLeft = bufSizeLeft - strlen(buf);
                    strncat(buf, keywordBuf, bufSizeLeft);
		}
	}

	return stat;
}

static SYSTEM_STATUS PanoramaMWFShutdownMT(void* data)
{
    PANORAMA_MWF_TerminateTheCb();
    PANORAMA_MWF_Terminate();
	return PAN_STATUS_OK;
}
