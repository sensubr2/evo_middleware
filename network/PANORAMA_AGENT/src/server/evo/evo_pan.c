/*Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "pan_common.h"
#include "libpan.h"
#include "panmw.h"
#include "pan_cmd_reboot_reset.h"

#include "pan_mt.h"
#include "pan_utils.h"
#include "pan_main.h"
#include "pan_cmd.h"
#include "panos.h"

#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "systemutil.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"

#include "http_api_async.h"
#include "http_api.h"
#include <sys/stat.h>

#include "evo_pan.h"

static int PANORAMA_InitCalls = 0;
static bool activeActionsPerformed = false;

MEMMAN_API_MemoryPoolHandle* PANORAMA_MWFPool = NULL; /* memory pool */
static SYSTEMUTIL_CTX_Context  PANORAMA_MWFViewSrvMng_context; /* system util context needed to use systemutil API*/
static SYSTEMUTIL_THR_Thread_t threadID_Sysinit; /*thread identifiers*/

#define PANORAMA_MWF_DIAG_TRACE_BIT_PATTERN ( (uint32_t)DIAG_CMN_TRACE_FATAL | \
	(uint32_t)DIAG_CMN_TRACE_ERROR | \
	(uint32_t)DIAG_CMN_TRACE_WARN   )
#define PAN_SEGMENT_NAME "PANO" /* CMCF's diag expect 4-letters segment name */
#define PANORAMA_MWF_CONFIG_FILENAME "pan.cfg"
#define PANORAMA_MWF_MEMMAN_CONFIG_FILE_SECTION_NAME "pan_server_mem_pool"
#define PANORAMA_MWF_MEMMAN_SRV_POOL_NAME "name"
#define PANORAMA_MWF_MEMMAN_SRV_POOL_SIZE "size"
#define PANORAMA_MWF_MEMMAN_SRV_POOL_FLAG "flag"
#define PANORAMA_MWF_MAX_POOL_NAME_LENGTH 255U
#define PANORAMA_MWF_MAX_ATTRIBS_FOR_PAN_INIT 20
#define PANORAMA_MWF_ATTRIB_NAME_LEN 255U
#define PANORAMA_MWF_ATTRIB_VAL_LEN 255U
#define PANORAMA_MWF_DECL_SYSCTX_MSG_FUNC
#define PANORAMA_MWF_DECL_SYSCTX_ERROR_FUNC
#define PANORAMA_MWF_SYSCTX_MSG_FUNC		NULL
#define PANORAMA_MWF_SYSCTX_ERROR_FUNC	  NULL


static SYSTEM_STATUS PanoramaMWFCreateSegment(void);
#if 0
static SYSTEM_STATUS PanoramaMWFCreateMemoryPool(void);
static SYSTEM_STATUS PanoramaMWFCreateThread(void);
static void* PanoramaMwfMain( void* data);
static SYSTEM_STATUS PanMWFBuildAttribsForPanInit(PANMW_ATTRIB_T* attribs, uint32_t numAttribs);
static SYSTEM_STATUS PanMwfAssembleFullPath(SYSTEMCONFIG_HANDLE fileH, const char* partitionKeyword, const char* relPathKeyword, char* buf, uint32_t bufLen);
#endif
static SYSTEM_STATUS PanoramaMWFInitTheRest(void);
static void PanoramaMWFTermTheRest(void *data);

typedef void (*PAN_EVO_SetAcsURLHandle)(void *data);
PAN_EVO_SetAcsURLHandle PAN_Evo_SetAcsURL = NULL;

UBYTE last_received_url[PAN_PARAM_MAX_STRLEN] = {'\0'};

static void PAN_Evo_SetAcsURLValue(void *data);
void PanoramaMwfEvoUpdateAcsURL(void *data);


static PANMW_STAT PANORAMA_AGENT_Reboot( void )
{
	PANOS_DECLARE_FUNCTION("PANORAM_AGENT_REBOOT");
    return PAN_CMD_Exec("Reboot", "", "", false, NULL);
}

static void PAN_RegisterSetAcsURLFunc(PAN_EVO_SetAcsURLHandle func)
{
    PANOS_DECLARE_FUNCTION("PAN_RegisterSetAcsURLFunc");

    PAN_Evo_SetAcsURL = func;
    if(strlen(last_received_url) != '\0')
    {
        PAN_Evo_SetAcsURL(last_received_url);
    }
}

static PANMW_STAT PANORAMA_AGENT_Reset(const PAN_CMD_ResetOptions* resetOptions)
{
	char* resetCommand = "";
	PANOS_DECLARE_FUNCTION("PANORMA_AGENT_Reset");

	if ( resetOptions->flags & PAN_CMD_RESET_FLAG_LOCAL_SETTINGS )
	{
		/* Factory Reset */
		resetCommand = "FactoryReset";
	}
	else if ( resetOptions->flags & PAN_CMD_RESET_FLAG_DISK_FORMAT )
	{
		/* Format disk */
		resetCommand = "FormatDisk";
	}
	else
	{
		PANOS_LOG_ASSERT( false );
	}
    return PAN_CMD_Exec(resetCommand, "", "", false, NULL);

}


/* 1 for success, 0 for failure */
SYSTEM_STATUS EVO_PAN_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PAN_Init");

	if (PANORAMA_InitCalls++ > 0){
		return 1;
	}
	stat = PanoramaMWFCreateSegment();
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		PAN_Term(); /* cleaning */
		return 0;
	}
	stat = PanoramaMWFInitTheRest();E(stat);
    PAN_RegisterSetAcsURLFunc(PAN_Evo_SetAcsURLValue); /*Initialising PAN_Evo_SetAcsURL handle to be called later*/
	return 1;
E_EXIT:
	PAN_Term();
	return 0;
}
/*********************************************************
Description : Get the path of Pan.db and Pan.set files
Parameters: dbfile - out , setFile - out			
*********************************************************/
int EVO_PAN_GetDBFilePaths(char *dbFile, char *setFile)
{

	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("EVO_PAN_GetDBFilePaths");
	PAN_ATTR_VAL* att_val;

	att_val = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR);
	if(att_val !=NULL)
	{
		snprintf(dbFile, PAN_DB_FILE_PATH_LEN - 1, "%s/pan.db", att_val->ds.string.buf);
		snprintf(setFile, PAN_SET_FILE_PATH_LEN - 1, "%s/pan.set", att_val->ds.string.buf);
	}
	else
	{
		stat = PAN_STATUS_FAILURE;
		PANOS_LOG_INFO("calling EVO_PAN_GetDBFilePaths");
	}
	return stat;
}

/*
SYSTEM_STATUS PAN_InitPan()
{
	//pan_mt by ref ... PanoramaMWFInitTheRest
	return PanoramaMWFInitTheRest();
}*/
void EVO_PAN_Term(void)
{
	void* thr_return;
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PAN_Term");

	if (--PANORAMA_InitCalls > 0){
		return;
	}
	
	/* Term PanoramaMWFCreateThread (to avoid new messages processing before) */
	stat = PAN_MT_CallByRef(PanoramaMWFTermTheRest, NULL); E_WARN_STAT(stat);
	
	PAN_MT_Term();
	#if 0
	(void)SYSTEMUTIL_CTX_ContextDestroy(PANORAMA_MWFViewSrvMng_context);
	(void)SYSTEMUTIL_THR_Term();
	
	/* Term PanoramaMWFCreateMemoryPool */
	PAN_UTILS_CheckMemoryPool(PANORAMA_MWFPool, seg_pan, 1);
	(void)MEMMAN_API_MemoryPoolDestroyP(PANORAMA_MWFPool);
	(void)MEMMAN_API_Term();
    #endif
	PANORAMA_MWFPool = NULL;
	//(void)SYSTEMUTIL_THR_Join(&threadID_Sysinit,&thr_return);
	/* Term PanoramaMWFCreateSegment */
	(void) DIAG_LOG_UnregisterTraceSegment(seg_pan);
	seg_pan = DIAG_LOG_INVALID_SEGMENTID;

    PAN_Evo_SetAcsURL = NULL; /*Setting function pointer to NULL*/
	(void) DIAG_LOG_Term();
}

static void PanoramaMWFTermTheRest(void *data)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PanoramaMWFTermTheRest");

	UNUSED(data);
	PAN_CMD_UnRegisterRebootFunc();
	PAN_CMD_UnRegisterResetFunc();
	
	/* Term PanoramaMWFInitTheRest (cont.) */
	(void)PANMW_M2P_PanTerm();
	stat = HTTP_API_ASYNC_Term(); E_WARN_STAT(stat);
	stat = HTTP_API_Term();	E_WARN_STAT(stat);
	activeActionsPerformed = false;	
    PAN_MT_Deactivate();
}
static SYSTEM_STATUS PanoramaMWFCreateSegment(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	/*init diag api:*/
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		stat = DIAG_LOG_Init();
	}	
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		stat = PANOS_SEG_Register(PAN_SEGMENT_NAME, &seg_pan);
	}
	/* shouldn't be in evo
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		stat = DIAG_LOG_SetTraceSettings(seg_pan, PANORAMA_MWF_DIAG_TRACE_BIT_PATTERN);
	}*/
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		stat = DIAG_LOG_FormatTraceSegment(seg_pan,"", (char *)PAN_SEGMENT_NAME,"%m %f %l");
	}
	return stat;
}

static void PAN_Evo_SetAcsURLValue(void *data)
{
    char *temp_str=NULL;
    PANOS_DECLARE_FUNCTION("PAN_Evo_SetAcsURLValue ");

    temp_str = PANOS_Alloc(strlen((char*)(data))+1);
    if(temp_str != NULL)
    {
        strcpy(temp_str,data);
        PAN_MT_CallByRef(PanoramaMwfEvoUpdateAcsURL, temp_str);
    }
}

void PanoramaMwfEvoUpdateAcsURL(void *data)
{
    PANOS_DECLARE_FUNCTION("PanoramaMwfEvoUpdateAcsURL");
    PANOS_LOG_FN_ENTRY();
	PAN_ATTR_VAL val = {.dt=PAN_DATATYPE_string, .ds={.string.buf = (char*)data}};
    if(data != NULL)
    {
       PAN_SetAttrValue(PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL, &val);
       PANOS_Free(data);
    }
}

/*PAN_SetAcsURL() - Called from Core component with  URL to be set*/
int PAN_SetAcsURL(const UBYTE* acs_url)
{   
    int ret_status = 1;
    int acs_url_len = 0;
    
    if(PAN_Evo_SetAcsURL != NULL) /*Proceeding only if Panorama is initailized*/
    {
        PAN_Evo_SetAcsURL(acs_url);
        ret_status = 0;
    }
    if((acs_url_len=strlen(acs_url))>= PAN_PARAM_MAX_STRLEN)
    {
        acs_url_len = PAN_PARAM_MAX_STRLEN-1;
    }
    (void)strncpy((char *)last_received_url, (char *)acs_url, acs_url_len);
    last_received_url[acs_url_len] = '\0';

    return ret_status;
}

#ifdef UPDATE_PANORAMA_SERVERS_PORT
static int isFileAvailable (char *file_name)
{
    struct stat buffer;

    return (stat(file_name, &buffer) == 0);
}

bool EVO_PAN_IsReportingDisabled()
{
    char file_exists = FALSE;
    char file_name[MAX_FILENAME] = {0};
    PAN_ATTR_VAL* att_val = NULL;
    PANOS_DECLARE_FUNCTION("EVO_PAN_IsReportingDisabled");

    PANOS_LOG_INFO("Entry ..!!");

    att_val = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR);
    if(att_val != NULL)
    {
        snprintf(file_name, PAN_SET_FILE_PATH_LEN - 1, "%s"PAN_DYN_OP_PORT_FILENAME, att_val->ds.string.buf);

        PANOS_LOG_INFO("file_name[%s]", file_name);
    }

    file_exists = isFileAvailable(file_name);
    PANOS_LOG_INFO("is_exists[%d]", file_exists);

    PANOS_LOG_INFO("Exit ..!!");
    return file_exists;
}

/***********************************************************************************
* Description : This is API which increments the port number from the input URL by 2
*               And store in the input string itself
*               Input pointer size should be greater than its string len atleast by 1
*
* Param [in]  : tmpString - URL String	
*
*
*
* return      : None
***********************************************************************************/
int replaceWithNewPort(char *tmpString)
{
    int   newport;
    char* port_ptr_start = NULL;
    char* port_ptr_end = NULL , *tmp = NULL;
    char  port[MAX_PORT_LENGTH];
    char  str_aftr_port[MAX_PORT_LENGTH] = {0};
    int err = -1;
    PANOS_DECLARE_FUNCTION("replaceWithNewPort");

    tmp = strstr(tmpString,"//");
    if(tmp == NULL)
    {
        PANOS_LOG_ERROR("Protocol not found in the URL");
        tmp = tmpString;
    }
    tmp = strchr(tmp,':');
    if(tmp != NULL)
    {
        port_ptr_start = tmp + 1;
        port_ptr_end = strchr(tmp,'/');
        if(port_ptr_end != NULL)
        {
            strcpy(str_aftr_port,port_ptr_end);
            strncpy(port,port_ptr_start,port_ptr_end-port_ptr_start);
        }
        else
        {
            strncpy(port,port_ptr_start,strlen(port_ptr_start));
        }
        sscanf(port,"%d",&newport);
        newport+=2;
        sprintf(port_ptr_start,"%d",newport);
        strcat(tmpString,str_aftr_port);
        err = 0;
    }
    else
    {
        PANOS_LOG_ERROR("Port not found in the URL");
    }

    return err;
}
#endif

#if 0
static SYSTEM_STATUS PanoramaMWFCreateMemoryPool(void)
{  
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	SYSTEMCONFIG_HANDLE fileHandle;
	bool configFileOpened = false;
	uint32_t len_pool_name = PANORAMA_MWF_MAX_POOL_NAME_LENGTH;
	static char srv_pool_name[PANORAMA_MWF_MAX_POOL_NAME_LENGTH];
	static uint32_t srv_pool_size = 0U;
	static uint32_t srv_pool_flag = 0U;
	PANOS_DECLARE_FUNCTION("PanoramaMWFCreateMemoryPool");

	stat = MEMMAN_API_Init();
	switch (SYSTEM_STATUS_GET_SEVERITY(stat))
	{
		case SEVERITY_WARNING: PANOS_LOG_WARN("MEMMAN_API_Init status=%#x", stat);break;
		case SEVERITY_SEVERE: PANOS_LOG_ERROR("MEMMAN_API_Init status=%#x", stat);break;
		case SEVERITY_FATAL: PANOS_LOG_FATAL("MEMMAN_API_Init status=%#x", stat);break;
		default: break;
	}

	if(SYSTEM_STATUS_IS_OK(stat))
	{
		/* try to open the config file */
		stat = SYSTEMCONFIG_OpenFile(PANORAMA_MWF_CONFIG_FILENAME, &fileHandle);
	}
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		configFileOpened = true;
		stat = SYSTEMCONFIG_GetStringValue(fileHandle,
												   PANORAMA_MWF_MEMMAN_CONFIG_FILE_SECTION_NAME,
												   PANORAMA_MWF_MEMMAN_SRV_POOL_NAME,
												   &len_pool_name,
												   srv_pool_name);
	}

	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
											PANORAMA_MWF_MEMMAN_CONFIG_FILE_SECTION_NAME,
											PANORAMA_MWF_MEMMAN_SRV_POOL_SIZE,
											&srv_pool_size);
	}
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
											PANORAMA_MWF_MEMMAN_CONFIG_FILE_SECTION_NAME,
											PANORAMA_MWF_MEMMAN_SRV_POOL_FLAG,
                                            &srv_pool_flag);
	}

	if (configFileOpened == true)
	{
		stat = SYSTEMCONFIG_CloseFile(fileHandle);
	}

	if (SYSTEM_STATUS_IS_OK(stat)) {
#ifdef TEMPORARY_EVO
		stat = MEMMAN_API_MemoryPoolCreateFixedSizeP(&PANORAMA_MWFPool,srv_pool_name, NULL,	srv_pool_size);
		UNUSED(srv_pool_flag);
#else //default case
		stat = MEMMAN_API_MemoryPoolCreateP(&PANORAMA_MWFPool,srv_pool_name,srv_pool_flag, NULL,
											srv_pool_size,2048U,MEMMAN_API_MEMORY_POOL_NO_LIMIT);
#endif
		switch (SYSTEM_STATUS_GET_SEVERITY(stat))
		{
			case SEVERITY_WARNING: PANOS_LOG_WARN("MEMMAN_API_Init status=%#x", stat);break;
			case SEVERITY_SEVERE: PANOS_LOG_ERROR("MEMMAN_API_Init status=%#x", stat);break;
			case SEVERITY_FATAL: PANOS_LOG_FATAL("MEMMAN_API_Init status=%#x", stat);break;
			default: break;
		}
	}

	if (SYSTEM_STATUS_IS_OK(stat) || (stat == MEMMAN_API_STATUS_POOL_EXISTS))
	{
		stat = PAN_STATUS_OK;
	}
	else {
		stat = PAN_STATUS_FAILURE;
	}

	PANOS_LOG_FN_EXIT(stat);
	return stat;
}

static SYSTEM_STATUS PanoramaMWFCreateThread(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PAN_MT_AsyncFuncData fdata = PAN_MT_AsyncFuncData_Initializer;
	PANOS_DECLARE_FUNCTION("PanoramaMWFCreateThread");

	PANOS_LOG_INFO("SYSTEMUTIL_THR_Init");
	stat = SYSTEMUTIL_THR_Init(); E(stat);
	PANOS_LOG_INFO("SYSTEMUTIL_CTX_ContextCreate");
	stat = SYSTEMUTIL_CTX_ContextCreate(&PANORAMA_MWFViewSrvMng_context,
										PANOS_AllocFunc,
										PANOS_FreeFunc,
										PANORAMA_MWF_SYSCTX_MSG_FUNC,
										PANORAMA_MWF_SYSCTX_ERROR_FUNC); E(stat);

	PANOS_LOG_INFO("SYSTEMUTIL_THR_InitThreadParamFromConfigFile");
	stat = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&threadID_Sysinit,
														PANORAMA_MWF_CONFIG_FILENAME,
														"PAN_SERVER"); E(stat);

	stat = PAN_MT_AsyncFuncData_Init(&fdata); E(stat);
	PANOS_LOG_INFO("SYSTEMUTIL_THR_Create");
	stat = SYSTEMUTIL_THR_Create(&threadID_Sysinit,
									"PAN_S",
									PanoramaMwfMain,
									&fdata,
									PANORAMA_MWFViewSrvMng_context); E(stat);
	PAN_MT_AsyncFunc_Wait(&fdata);

E_EXIT:
	return stat;
}
#endif

static SYSTEM_STATUS PanoramaMWFInitTheRest(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANMW_ATTRIB_T attribs[] = {
		{ 
            .attrCode = PANMW_ATTR_CODE_S_CFG_FILE, 
            .value.dt = PAN_DATATYPE_string,
		    .value.ds.string.buf = PANORAMA_MWF_CONFIG_FILENAME
        }
	};
	uint32_t numAttribs = sizeof(attribs)/sizeof(attribs[0]);
	PANOS_DECLARE_FUNCTION("PanoramaMWFInitTheRest");

	/* "init" */
	PANOS_LOG_INFO("SYSTEMCONFIG_Init");
	stat = SYSTEMCONFIG_Init(); E(stat);

	/* "prepare" */
	PANOS_LOG_INFO("calling HTTP_API_Init");
	stat = HTTP_API_Init(); E(stat);

	PANOS_LOG_INFO("calling HTTP_API_ASYNC_Init");
	stat = HTTP_API_ASYNC_Init(); E(stat);

	/* "active" - run this code only if we come from initialize run level request */
	if (false == activeActionsPerformed)
	{
        PANOS_LOG_INFO("calling PANMW_M2P_PanInit");
		stat = PANMW_M2P_PanInit(attribs, numAttribs); E_SET(PANMW_STAT_OK == stat, stat, PAN_STATUS_FAILURE);

		activeActionsPerformed = true;
	}

	PAN_RegisterRebootFunc( PANORAMA_AGENT_Reboot );
	PAN_CMD_RegisterResetFunc( PANORAMA_AGENT_Reset );

E_EXIT:
	return stat;
}

#if 0

static void* PanoramaMwfMain( void* data)
/*!<
  \Description: This is the main function of the task
  \Parameters:
  \- data : not used
  \Returns: None.
  \*---------------------------------------------------------------------------*/
{
	PANOS_DECLARE_FUNCTION("PanoramaMwfMain");
	PAN_MT_InitOnCurrentThread((PAN_MT_AsyncFuncData*)data);

	/*kill the thread*/
	PANOS_LOG_INFO("SYSINIT thread is exiting .Bye!");
	SYSTEMUTIL_THR_Exit(0);

	return 0;
}

/*----------------------------------------------------------------------------*\
  Description: builds the attributes list for PANMW_M2P_PanInit()
  Returns	:
  Paremeters : attribs[out]
  pNumAttribs [out]
  \*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PanMWFBuildAttribsForPanInit(PANMW_ATTRIB_T* attribs, uint32_t numAttribs)
{
	SYSTEM_STATUS	   stat = PAN_STATUS_OK;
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
				attribs[j].value.ds.string = PANORAMA_MWF_CONFIG_FILENAME;
				break;
			case PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR: /* No longer used */
				stat = PanMwfAssembleFullPath(fileH, "persistent_configuration_file_partition",
											  "persistent_configuration_file_relative_path", defaultStoragePath, sizeof(defaultStoragePath));
				attribs[j].value.dt = PAN_DATATYPE_string;
				attribs[j].value.ds.string = defaultStoragePath;
				break;
			case PANMW_ATTR_CODE_S_FILES__SAMPLER_STORAGE_DIR: /* No longer used */
				stat = PanMwfAssembleFullPath(fileH, "sampler_db_file_partition",
											  "sampler_db_file_relative_path", samplerStoragePath, sizeof(samplerStoragePath));
				attribs[j].value.dt = PAN_DATATYPE_string;
				attribs[j].value.ds.string = samplerStoragePath;
			break;
		case PANMW_ATTR_CODE_B_STARTUP__UNEXPECTED_SHUTDOWN:
			attribs[j].value.dt = PAN_DATATYPE_boolean;
			/*stat = PDM_FS_GetDirtyFlag(&(attribs[j].value.ds.boolean));*/
			attribs[j].value.ds.boolean = false; /* TODO this is only a stub */
				break;
			default:
				PANOS_LOG_ERROR("unknown attrib=%u",attribs[j].attrCode);
				stat = PAN_STATUS_FAILURE;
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
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	char keywordBuf[64];
	uint32_t keywordBufLen = sizeof(keywordBuf)-1U;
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
		/*stat = PDM_FS_GetMountPoint( (const uint8_t *) keywordBuf, (uint8_t *)buf, bufLen);*/ /* TODO E Evo clean */
		memcpy((uint8_t *)buf,"/NDS/config/",strlen("/NDS/config/")+1); /* TODO this is only a stub */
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
			stat = PAN_STATUS_FAILURE;
		}
		else{
			/*strcat(buf, keywordBuf);*//* TODO E Evo clean */
		}
	}

	return stat;
}

#endif

