#include <string.h>
#include "panorama_agent_api.h"
#include "panorama_common.h"
#include "ipc_common.h"
#include "ssm_api_search.h"
#include "ssm_api_searchcriteria.h"
#include "ofs_api.h"
#include "spm_api_network.h"
#include "systemalarm.h"
#include "systemstring.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "memman_api.h"
#include "ipc_client.h"
#include "diag_log.h"
#include "systemconfig.h"
#include "gfx_input.h"
#ifdef TRACK_CMDC_IN_PANORAMA_AGENT
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_hep_api.h"
#endif

#define  EARLY_DELIVERY_WP1886

/* print an error msg to the log and goto the function exit point */
#define E_GO_ERR do {DIAG_LOG_ERROR(my_client.diag_segment_handle, ("PAN ERR in " __FILE__ ":%d",__LINE__)); /*lint --e(801) */goto E_EXIT;} while(0)
#define E_GO_WARN do {DIAG_LOG_WARN(my_client.diag_segment_handle, ("PAN WARN in " __FILE__ ":%d",__LINE__)); /*lint --e(801) */goto E_EXIT;} while (0)

/* check the condition expression, if its false goto the function exit point */
#define E_CND(cond) do {if (!(cond)) {E_GO_ERR;} } while(0)

/* check the status, if it is not ok goto the function exit point */
#define E(stat) do { \
	if (!SYSTEM_STATUS_IS_OK(stat)) { \
		if (SYSTEM_STATUS_GET_SEVERITY(stat)==SEVERITY_WARNING){E_GO_WARN;} else {E_GO_ERR;} \
	} \
} while(0)
#define E_SET(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_ERR;}} while(0)

#define PANORAMA_CLIENT_CFG_FILE_NAME "pan.cfg"
#define PANORAMA_CLIENT_DIAG_SEGMENT_NAME "PAN_CLIENT"
#define PANORAMA_CLIENT_THREAD_NAME "PAN_CLIENT"
#define PANORAMA_CLIENT_MEMMAN_POOL_NAME "PAN_CLIENT"
#define PANORAMA_CLIENT_MEMMAN_CONFIG_FILE_SECTION_NAME "pan_client_mem_pool"
#define PANORAMA_CLIENT_MEMMAN_POOL_KEY_NAME "name"
#define PANORAMA_CLIENT_MEMMAN_POOL_KEY_SIZE "size"
#define PANORAMA_CLIENT_MEMMAN_POOL_KEY_FLAG "flag"
#define PANORAMA_CLIENT_MAX_POOL_NAME_LENGTH 255U



#define PAN_IPC_CLIENT_VERSION 1U

#define ITC_HANDLE_SSM_SEARCH_RESULT 1U
#define ITC_HANDLE_SPM_SERVER_PROP 2U
#define ITC_THREAD_KILL 3U
#define ITC_SAMPLE 4U

#define GFX_SAMPLING_INTERVAL 5000U
static SYSTEMUTIL_THR_Mutex_t g_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Cond_t g_cond = SYSTEMUTIL_THR_COND_INITIALIZER;

typedef struct pan_ipc_client_tag
{
	IPC_ConnectionHandle conn_handle; /* connection handle between us and panorama */
	/* system resources */
	sem_t semaphore_handle;
	MEMMAN_API_MemoryPoolHandle* mem_pool_handle;
	DIAG_LOG_uiSegmentId_t diag_segment_handle;
	SYSTEMUTIL_CTX_Context context_handle;
	SYSTEMITC_API_QUEUE itc_queue_handle;
	SYSTEMUTIL_THR_Thread_t thread_handle;
} pan_ipc_client;

static pan_ipc_client my_client;
static int init_counter = 0;
static char* imageServerUri = NULL;

static SPM_API_ListenerHandle g_SPM_API_handle;
static GFX_INPUT_EventBufferHandle g_PAN_GFX_eventBufHandle;
static SYSTEMALARM_ALARM_HANDLE pan_periodicGfxSamplerHandle;

/*===========================================================================*/
/*					   Callback functions								  */
/*===========================================================================*/
static SYSTEM_STATUS PANORAMA_CLIENT_Listener(IPC_MessageId msgId, uint8_t * message, uint16_t messageLen);
static void PANORAMA_CLIENT_HandleSearchResult(const void * data);
static void PANORAMA_CLIENT_SearchResultsCb(SSM_API_Search_Hdl searchHdl, SSM_API_Search_NResults nResults);
static SYSTEM_STATUS PANORAMA_CLIENT_OfsErrorCb(OFS_API_ObjectHandle object, const uint8_t* uri, SYSTEM_STATUS status);
static void PANORAMA_CLIENT_SpmServerPropListener(uint32_t user_tag, SPM_API_ListenerHandle listenerHandle);
static void pan_periodicGfxSampler(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);
static void pan_gfxSampler(void);
#ifdef TRACK_CMDC_IN_PANORAMA_AGENT
static bool cmdc_available;
static void PAN_CMDC_ErrorListener(CMDC_API_Error_Response_t *errResponse, uint32_t httpResonseCode, uint8_t *compName);
static void PAN_HEP_CMDC_ErrorListener(CMDC_HEP_API_ErrorResponse_t *errResponse, uint32_t httpResonseCode, uint8_t *compName);
#endif

/* helper function */
static SYSTEM_STATUS sendIPCString(IPC_MessageId msgId, const char * string);
static SYSTEM_STATUS panClientGetStringFromSystemString(SYSTEMSTRING_Handle strHandle, char ** str);
static SYSTEM_STATUS PANORAMA_CLIENT_FREE_SYSTEMSTRING(SYSTEMSTRING_Handle* strHandle);

/* general component functions */
static void * PANORAMA_CLIENT_Mainloop(void * nulldata);
static void * PANORAMA_CLIENT_Alloc(uint32_t size);
static SYSTEM_STATUS PANORAMA_CLIENT_Free(void* ptr);
static void PAN_API_InitOFS(void* data);
static void PAN_API_TermOFS(void);

/*===========================================================================*/
/*					   Implementation									  */
/*===========================================================================*/
SYSTEM_STATUS PAN_API_Init(void)
{
	SYSTEM_STATUS status = PANORAMA_AGENT_STATUS_OK;
	SYSTEM_STATUS statusFinally = PANORAMA_AGENT_STATUS_OK;
	SSM_API_SearchCriteria_Hdl  search_criteria_handle;
	SSM_API_Search_Hdl search_handle;
	SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t client_pool_size;
	uint32_t len_client_pool_name = PANORAMA_CLIENT_MAX_POOL_NAME_LENGTH;
	char client_pool_name[PANORAMA_CLIENT_MAX_POOL_NAME_LENGTH];
       	uint32_t client_pool_flag = 0U;
	SYSTEMALARM_ALARM_INFO alarm1;
	DIAG_DECLARE_FUNCTION("PAN_API_Init");

	alarm1.is_absolute = false;
	alarm1.alarm_data.rel_info.user_data=0U;
	alarm1.alarm_data.rel_info.timeout=GFX_SAMPLING_INTERVAL;
	alarm1.alarm_data.rel_info.is_repeating=true;
	alarm1.alarm_data.rel_info.callback=pan_periodicGfxSampler;

	(void)SYSTEMUTIL_THR_MutexLock(&g_mutex);
	if (init_counter++==0)
	{
		my_client.conn_handle=IPC_HANDLE_INVALID;
		(void)sem_init(&my_client.semaphore_handle, 0, 0U);
		status = DIAG_LOG_Init();
		E(status);
		status = DIAG_LOG_RegisterTraceSegment(PANORAMA_CLIENT_DIAG_SEGMENT_NAME,
									  strlen(PANORAMA_CLIENT_DIAG_SEGMENT_NAME),
									  NULL,
									  &my_client.diag_segment_handle);
		E(status);
		status = SYSTEMCONFIG_OpenFile(PANORAMA_CLIENT_CFG_FILE_NAME, &cfg_file_handle );
		E(status);
		status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
					  PANORAMA_CLIENT_MEMMAN_CONFIG_FILE_SECTION_NAME,
					  PANORAMA_CLIENT_MEMMAN_POOL_KEY_SIZE,
         				  &client_pool_size);
		E(status);
        	status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
					   PANORAMA_CLIENT_MEMMAN_CONFIG_FILE_SECTION_NAME,
			         	   PANORAMA_CLIENT_MEMMAN_POOL_KEY_NAME,
					   &len_client_pool_name,
					   client_pool_name);
                
                E(status);
		status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                            		PANORAMA_CLIENT_MEMMAN_CONFIG_FILE_SECTION_NAME,
				        PANORAMA_CLIENT_MEMMAN_POOL_KEY_FLAG,
					&client_pool_flag);
                E(status);   
		status = SYSTEMCONFIG_CloseFile(cfg_file_handle);
		cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
		E(status);
		status = MEMMAN_API_Init();
		E(status);
		status = MEMMAN_API_MemoryPoolCreateP( &my_client.mem_pool_handle,
					client_pool_name,
				        client_pool_flag,
					NULL,
				        client_pool_size,
					MEMMAN_API_MEMORY_POOL_NO_CHUNK,
					0U );
		E(status);
		status = SYSTEMITC_API_Init();
		E(status);
		status = SYSTEMITC_API_CreateEventQueue(&my_client.itc_queue_handle);
		E(status);
		status = SYSTEMUTIL_THR_Init();
		E(status);
		status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&my_client.thread_handle,
															  PANORAMA_CLIENT_CFG_FILE_NAME,
															  PANORAMA_CLIENT_THREAD_NAME);
		E(status);
		status = SYSTEMUTIL_CTX_ContextCreate(&my_client.context_handle,
											  PANORAMA_CLIENT_Alloc,
											  PANORAMA_CLIENT_Free,
											  NULL,
											  NULL);
		E(status);
		status = SYSTEMUTIL_THR_Create(&my_client.thread_handle,
									   PANORAMA_CLIENT_THREAD_NAME,
									   PANORAMA_CLIENT_Mainloop,
									   NULL,
									   my_client.context_handle);
		E(status);
		/* finally initialize things needed for the ipc client */
		status = IPC_CLIENT_Init();
		E(status);
		status = SSM_API_Init();
		E(status);
		status = SSM_API_SearchCriteria_Create(&search_criteria_handle);
		E(status);
		status = SSM_API_SearchCriteria_SetComponentName(search_criteria_handle,(const uint8_t*)PAN_COMPONENT_NAME);
		E(status);
		status = SSM_API_Search_Create(&search_handle, search_criteria_handle, PANORAMA_CLIENT_SearchResultsCb);
		E(status);
		status = SYSTEMUTIL_THR_CondWait(&g_cond, &g_mutex);
		E(status);
		E_SET(IPC_HANDLE_INVALID!=my_client.conn_handle, status, PANORAMA_AGENT_STATUS_FAILURE);
		status = SSM_API_SearchCriteria_Delete(search_criteria_handle);
		E(status);
		/* search_handle will be freed in search callback function */
		status = SYSTEMSTRING_Init(); E(status);
		status = SPM_API_Init(); E(status);
		status = OFS_API_Init(); E(status);
#ifdef TRACK_CMDC_IN_PANORAMA_AGENT
		{
			SYSTEM_STATUS status1, status2;
			status1 = CMDC_API_PB_Init();
			status2 = CMDC_API_Init();
			if (status1==CMDC_API_STATUS_NOT_SUPPORTED && status2==CMDC_API_STATUS_NOT_SUPPORTED)
			{
				PANOS_LOG_INFO("CMDC not available, hopefully it isn't in the DM");
				cmdc_available=false;
			}
			else
			{
				cmdc_available=true;
				E_CND(SYSTEM_STATUS_IS_OK(status1) || (SYSTEM_STATUS_IS_OK(status2)));
				status = CMDC_HEP_API_Init(); E(status);
				status = CMDC_API_SetErrorMonitorCallback(PAN_CMDC_ErrorListener); E(status);
				status = CMDC_HEP_API_SetErrorMonitorCallback(PAN_HEP_CMDC_ErrorListener);
			}
		}
#endif
#ifndef EARLY_DELIVERY_WP1886
		status = GFX_INPUT_Init(); E(status);
		status = GFX_INPUT_EVENTBUFFER_CreateFromDevices (GFX_INPUT_DEVICE_TYPE_USB_HID, &g_PAN_GFX_eventBufHandle); E(status);
		status = SYSTEMALARM_Init(); E(status);
		status = SYSTEMALARM_Set(&alarm1,&pan_periodicGfxSamplerHandle); E(status);
#else
		pan_periodicGfxSamplerHandle=pan_periodicGfxSamplerHandle; /* UNUSED*/
#endif /*EARLY_DELIVERY_WP1886*/
		status = SPM_API_Network_RegisterServerPropListener(PANORAMA_CLIENT_SpmServerPropListener,0, &g_SPM_API_handle); E(status);
		DIAG_LOG_INFO(my_client.diag_segment_handle, ("Panorama Client init successfull"));
	}
	else
	{
		DIAG_LOG_INFO(my_client.diag_segment_handle, ("Panorama Client already initialized"));
	}
E_EXIT:
	if (SYSTEMCONFIG_HANDLE_INVALID != cfg_file_handle)
	{
		statusFinally = SYSTEMCONFIG_CloseFile(cfg_file_handle);
		if(!SYSTEM_STATUS_IS_OK(statusFinally))
		{
			DIAG_LOG_ERROR(my_client.diag_segment_handle, ("SYSTEMCONFIG_CloseFile failed!"));
		}
	}
	(void)SYSTEMUTIL_THR_MutexUnlock(&g_mutex);
	if (SYSTEM_STATUS_IS_OK(status))
	{
		status = PANORAMA_AGENT_STATUS_OK;
	}
	else
	{
		status = PANORAMA_AGENT_STATUS_FAILURE;
	}
	return status;
}

#ifdef TRACK_CMDC_IN_PANORAMA_AGENT
static void PAN_CMDC_ErrorListener(CMDC_API_Error_Response_t *errResponse, uint32_t httpResonseCode, uint8_t *compName)
{
	(void) PAN_API_ReportFailure(PAN_API_FailureType_CMDC, NULL);
}

static void PAN_HEP_CMDC_ErrorListener(CMDC_HEP_API_ErrorResponse_t *errResponse, uint32_t httpResonseCode, uint8_t *compName)
{
	(void) PAN_API_ReportFailure(PAN_API_FailureType_HEP, NULL);
}
#endif

SYSTEM_STATUS PAN_API_Term(void)
{
	SYSTEM_STATUS stat=0U;
	uint32_t buf[] = {0};
	void *thread_return;
	DIAG_DECLARE_FUNCTION("PAN_API_Term");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	stat|=SYSTEMUTIL_THR_MutexLock(&g_mutex);
	int semStatus = 0;
	if (--init_counter==0)
	{
		stat|=SPM_API_Network_UnregisterServerPropListener(g_SPM_API_handle);
#ifndef EARLY_DELIVERY_WP1886
		stat|=SYSTEMALARM_Cancel(pan_periodicGfxSamplerHandle);
		stat|=SYSTEMALARM_Term();
		stat|=GFX_INPUT_EVENTBUFFER_Destroy(g_PAN_GFX_eventBufHandle);
		stat|=GFX_INPUT_Term();
#endif /*EARLY_DELIVERY_WP1886*/
#ifdef TRACK_CMDC_IN_PANORAMA_AGENT
		if (cmdc_available)
		{
			stat|=CMDC_API_UnsetErrorMonitorCallback();
			stat|=CMDC_HEP_API_UnsetErrorMonitorCallback();
			stat|=CMDC_API_Terminate();
			stat|=CMDC_API_PB_Terminate();
			stat|=CMDC_HEP_API_Terminate();
		}
#endif
		PAN_API_TermOFS();
		stat|=OFS_API_Term();
		stat|=SPM_API_Term();
		stat|=SYSTEMSTRING_Term();
		stat|=IPC_CLIENT_Close(my_client.conn_handle);
		stat|=IPC_CLIENT_Term();
		stat|=SSM_API_Term();
		/* done with ipc, on to general stuff */
		stat|=SYSTEMITC_API_PostEvent(&my_client.itc_queue_handle, ITC_THREAD_KILL, (void*)buf, sizeof(buf));
		stat|=SYSTEMUTIL_THR_Join(&my_client.thread_handle, &thread_return);
		stat|=SYSTEMUTIL_CTX_ContextDestroy(my_client.context_handle);
		stat|=SYSTEMUTIL_THR_Term();
		stat|=SYSTEMITC_API_DeleteEventQueue(&my_client.itc_queue_handle);
		stat|=SYSTEMITC_API_Term();
		stat|=MEMMAN_API_MemoryPoolDestroyP(my_client.mem_pool_handle);
		stat|=MEMMAN_API_Term();
		stat|=DIAG_LOG_UnregisterTraceSegment(my_client.diag_segment_handle);
		stat|=DIAG_LOG_Term();		
		semStatus=sem_destroy(&my_client.semaphore_handle);
		memset(&my_client, 0, sizeof(my_client));
	}
	stat|=SYSTEMUTIL_THR_MutexUnlock(&g_mutex);
	stat = (SYSTEM_STATUS_IS_OK(stat) && (semStatus > -1)) ? PANORAMA_AGENT_STATUS_OK : PANORAMA_AGENT_STATUS_FAILURE;
	return stat;
}

static void PANORAMA_CLIENT_SpmServerPropListener(uint32_t user_tag, SPM_API_ListenerHandle listenerHandle)
{
	SYSTEM_STATUS stat=0U;
	DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_SpmServerPropListener");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	stat = SYSTEMITC_API_PostEvent(&my_client.itc_queue_handle, ITC_HANDLE_SPM_SERVER_PROP, (void*) NULL, 0U);	
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		E_GO_WARN;
	}
E_EXIT:
	return;
}

static void PAN_API_InitOFS(void* data)
{
	SYSTEM_STATUS status = PANORAMA_AGENT_STATUS_OK;
	SYSTEMSTRING_Handle strHandle = SYSTEMSTRING_NULL_HANDLE;
	
	DIAG_DECLARE_FUNCTION("PAN_API_InitOFS");

	PAN_API_TermOFS(); /* In case already monitoring with OFS */
	status = SPM_API_Network_CreateServerStringProp (SPM_API_NETWORK_SERVER_IMG, SPM_API_NETWORK_SERVER_PROPID_S_URI, &strHandle);  E(status);
	status = panClientGetStringFromSystemString( strHandle, &imageServerUri); E(status);
	status = OFS_API_StartMonitoringURI ((uint8_t*)imageServerUri, PANORAMA_CLIENT_OfsErrorCb);E(status);

E_EXIT:
	PANORAMA_CLIENT_FREE_SYSTEMSTRING(&strHandle);
	return;
}

static void PAN_API_TermOFS(void)
{
	DIAG_DECLARE_FUNCTION("PAN_API_TermOFS");
	if (imageServerUri!=NULL)
	{
		(void) OFS_API_StopMonitoringURI((uint8_t*)imageServerUri);
		PANORAMA_CLIENT_Free (imageServerUri);
		imageServerUri = NULL;
	}
}

static SYSTEM_STATUS PANORAMA_CLIENT_OfsErrorCb( OFS_API_ObjectHandle object, const uint8_t* uri, SYSTEM_STATUS status)
{
	DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_OfsErrorCb");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	(void) PAN_API_ReportFailure(PAN_API_FailureType_ImageServer, NULL);
	return PANORAMA_AGENT_STATUS_OK;
}

SYSTEM_STATUS PAN_API_ReportEpgVersion(const char * version)
{
	DIAG_DECLARE_FUNCTION("PAN_API_ReportEpgVersion");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	return sendIPCString(Epg_Version, version);
}

SYSTEM_STATUS PAN_API_ReportFailure(PAN_API_FailureType failureType, PAN_API_FailureData * failureData)
{
	SYSTEM_STATUS stat;
	DIAG_DECLARE_FUNCTION("PAN_API_ReportFailure");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	if (failureType<=PAN_API_FailureType_UNDEF ||
		failureType>=PAN_API_FailureType_LastValue)
	{
		stat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
	}
	else
	{
		char failureString[16];
		snprintf(failureString, sizeof(failureString), "%d", failureType);
		stat = sendIPCString(HE_Failure, failureString);
	}
	return stat;
}

static void PANORAMA_CLIENT_SearchResultsCb(SSM_API_Search_Hdl searchHdl, SSM_API_Search_NResults nResults)
{
	DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_SearchResultsCb");
	E_CND(1U==nResults);
	(void)SYSTEMITC_API_PostEvent(&my_client.itc_queue_handle, ITC_HANDLE_SSM_SEARCH_RESULT, &searchHdl, sizeof(SSM_API_Search_Hdl));
E_EXIT:
	return;
}

static void PANORAMA_CLIENT_HandleSearchResult(const void * data)
{
	SYSTEM_STATUS status;
	uint8_t ipc_address[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];
	IPC_ComponentVersion dummy_component_version;
	SSM_API_ComponentRecord_Hdl resultHdl;
	SSM_API_Search_Hdl *searchHdl;
	DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_HandleSearchResult");
	searchHdl = (SSM_API_Search_Hdl*) data;
	E_CND(IPC_HANDLE_INVALID==my_client.conn_handle);
	status = SSM_API_Search_GetResult(*searchHdl, 0U, &resultHdl);
	E(status);
	status = SSM_API_ComponentRecord_GetIpcAddress(resultHdl, ipc_address);
	E(status);
	status = SSM_API_Search_Delete(*searchHdl);
	E(status);
	status = IPC_CLIENT_Open(ipc_address, (uint8_t*)PANORAMA_INTERFACE_NAME, PAN_IPC_CLIENT_VERSION,
							 PANORAMA_CLIENT_Listener, &my_client.conn_handle, &dummy_component_version);
	E(status);
	E_CND(IPC_HANDLE_INVALID!=my_client.conn_handle);
E_EXIT:
	(void)SYSTEMUTIL_THR_MutexLock(&g_mutex);
	(void)SYSTEMUTIL_THR_CondSignal(&g_cond);
	(void)sem_post(&my_client.semaphore_handle);
	(void)SYSTEMUTIL_THR_MutexUnlock(&g_mutex);
	return;
}

static SYSTEM_STATUS PANORAMA_CLIENT_Listener(IPC_MessageId msgId, uint8_t * message, uint16_t messageLen)
{
	SYSTEM_STATUS status = PANORAMA_AGENT_STATUS_OK;
	DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_Listener");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	DIAG_LOG_ERROR(my_client.diag_segment_handle, ("Panorama server shouldn't be calling panorama client"));
	return status;
}

/*			 general component function */

static void * PANORAMA_CLIENT_Mainloop(void * nulldata)
{
	uint32_t payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
	uint32_t payloadSize;
	uint32_t event=0U;
	SYSTEM_STATUS ipc_stat;
	DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_Mainloop");
	do
	{
		ipc_stat = SYSTEMITC_API_PendEvent(&my_client.itc_queue_handle, SYSTEMITC_API_PEND_FOREVER);
		if (SYSTEM_STATUS_IS_OK(ipc_stat))
		{
			payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
			ipc_stat = SYSTEMITC_API_ReadEvent(&my_client.itc_queue_handle, &event, payload, &payloadSize);
			if (ITC_HANDLE_SSM_SEARCH_RESULT==event)
			{
				PANORAMA_CLIENT_HandleSearchResult(payload);
			}
			else if (ITC_HANDLE_SPM_SERVER_PROP==event)
			{
				PAN_API_InitOFS(NULL);
			}
			else if (ITC_SAMPLE == event)
			{
				pan_gfxSampler();
			}
			else
			{
			/* nothing */
			}
		}
	} while (SYSTEM_STATUS_IS_OK(ipc_stat) && (ITC_THREAD_KILL!=event));
	return NULL;
}

static void * PANORAMA_CLIENT_Alloc(uint32_t size)
{
	return MEMMAN_API_AllocStaticP(my_client.mem_pool_handle, size);
}

static SYSTEM_STATUS PANORAMA_CLIENT_Free(void* ptr)
{
	return MEMMAN_API_FreeStaticP(my_client.mem_pool_handle, ptr);
}

static SYSTEM_STATUS sendIPCString(IPC_MessageId msgId, const char * string)
{
	uint8_t message[strlen(string)+1U];
	SYSTEM_STATUS stat=PANORAMA_AGENT_STATUS_FAILURE;
	DIAG_DECLARE_FUNCTION("sendIPCString");
	DIAG_LOG_FN_ENTRY(my_client.diag_segment_handle);
	if (NULL==string || 0==string[0])
	{
		stat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
	}
	else if (IPC_HANDLE_INVALID==my_client.conn_handle)
	{
		stat = PANORAMA_AGENT_STATUS_FAILURE;
	}
	else
	{
		int i;
		for (i = 0; string[i]!=0; i++)
		{
			message[i]=(uint8_t)string[i];
		}
		message[i]=(uint8_t)string[i];
		stat=IPC_CLIENT_Send(my_client.conn_handle, msgId, message, (uint16_t)(strlen(string)+1U));
		stat = SYSTEM_STATUS_IS_OK(stat)? PANORAMA_AGENT_STATUS_OK: PANORAMA_AGENT_STATUS_FAILURE;
	}
	return stat;
}

static SYSTEM_STATUS panClientGetStringFromSystemString(SYSTEMSTRING_Handle strHandle, char ** str)
{
	SYSTEM_STATUS sysStat = MEMMAN_API_STATUS_OK;
	SYSTEMSTRING_Encoding           encoding  = SYSTEMSTRING_ENCODING_UTF8;
	uint32_t                        byteLength = 0U;
	uint32_t                        actualLength=0U;

	DIAG_DECLARE_FUNCTION("panClientGetStringFromSystemString");

	*str = NULL;

	if (SYSTEM_STATUS_IS_OK(sysStat) )
	{
		sysStat = SYSTEMSTRING_GetByteLength(strHandle, encoding, &byteLength);
		E(sysStat);
	}
	if (SYSTEM_STATUS_IS_OK(sysStat) )
	{
		*str = (char*)PANORAMA_CLIENT_Alloc(byteLength + 1U);
		if ( *str == NULL )
		{
			sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
			E(sysStat);
		}
	}
	if (SYSTEM_STATUS_IS_OK(sysStat) )
	{
		sysStat = SYSTEMSTRING_GetBytes(strHandle, encoding, byteLength, &actualLength, (uint8_t*)*str);
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			(*str)[actualLength] = (char)'\0';
		}
		E(sysStat);
	}
E_EXIT:
	return sysStat;
}

static SYSTEM_STATUS PANORAMA_CLIENT_FREE_SYSTEMSTRING(SYSTEMSTRING_Handle* strHandle)
{
  SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
  DIAG_DECLARE_FUNCTION("PANORAMA_CLIENT_FREE_SYSTEMSTRING");
  if((*strHandle) != SYSTEMSTRING_NULL_HANDLE) 
    { 
      sysStat = SYSTEMSTRING_Destroy(*strHandle);
      if (!SYSTEM_STATUS_IS_OK(sysStat)) 
	{ 
	  DIAG_LOG_ERROR(my_client.diag_segment_handle, ("SYSTEMSTRING_Destroy of %x failed", (int)(*strHandle)));
	}
      else
	{
	  *strHandle = SYSTEMSTRING_NULL_HANDLE;
	}
    }
  return sysStat;

}

static void reportRFRCULastKey(GFX_INPUT_Event *anEvent)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	char keyCodeString[16];
	DIAG_DECLARE_FUNCTION("reportRFRCULastKey");
	snprintf(keyCodeString, sizeof(keyCodeString), "%d", anEvent->key_code);
	sysStat = sendIPCString(RFRCU_LastKey, keyCodeString); E(sysStat);
E_EXIT:
	return;
}

static void pan_periodicGfxSampler(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	DIAG_DECLARE_FUNCTION("pan_periodicGfxSampler");
	sysStat = SYSTEMITC_API_PostEvent(&my_client.itc_queue_handle, ITC_SAMPLE, (void*) NULL, 0U); E(sysStat);
E_EXIT:
	return;
}

static void pan_gfxSampler(void)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	GFX_INPUT_Event inputEvent;
	bool eventsRead=false;
	DIAG_DECLARE_FUNCTION("pan_gfxSampler");
	do
	{
		sysStat = GFX_INPUT_EVENTBUFFER_GetEvent(g_PAN_GFX_eventBufHandle, &inputEvent);
		eventsRead = eventsRead || (SYSTEM_STATUS_IS_OK(sysStat) && sysStat!=GFX_INPUT_STATUS_NOEVENT);
	}while (SYSTEM_STATUS_IS_OK(sysStat) && sysStat!=GFX_INPUT_STATUS_NOEVENT);
	if (eventsRead)
	{
		reportRFRCULastKey(&inputEvent);
	}
}


