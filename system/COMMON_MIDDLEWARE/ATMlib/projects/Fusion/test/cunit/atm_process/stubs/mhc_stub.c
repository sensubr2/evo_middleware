/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "stdint.h"
#include "stdbool.h"

#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>


/* project include files */
#include "Basic.h"
#include "apimhc.h"
#ifndef CAROUSEL_MHC
#define CAROUSEL_MHC
#endif	/*CAROUSEL_MHC*/
#include "fdm_api_mhc.h"
#include "mhc_stub.h"
#include "atm_test_debug.h"
#include "atm_internal.h"
#include "atm_test_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_NUMBER_OF_CLIENTS                            1
#define MAX_NUMBER_OF_MODULES_PER_CLIENT                 4
#define MAX_MODULE_NAME                                  10
#define ILLEGAL_HANDLE                                   -1
#define DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME         "CMP_EXT_1"
#define DEFAULT_ML_CAMPAIGN_MODULE_NAME		             "CMP"

ATM_TEST_DEFINE_LOGGING_ID


typedef enum MONITORING_MODE {
  MONITOR_MODE_NOT_INIT = 0,
  MONITOR_MODE_ACQUIRE, 
  MONITOR_MODE_NOTIFY
} MONITORING_MODE;

typedef struct MHC_STUB_MODULE_INFO_
{
	MHC_API_HANDLE	module_handle;
	char module_name[MAX_MODULE_NAME]; 
	bool is_module_open;
	bool is_module_requested;
	MONITORING_MODE monitor_mode;
	MHC_API_CLIENT_MEMORY storage_data;
    uint8_t version;/*!< Module version number. */
}MHC_STUB_MODULE_INFO;


typedef struct MHC_STUB_CLIENT_INFO_
{
	MHC_API_HANDLE	client_handle; /* MHC Client Per Application ("Dynamic") */
	MHC_API_HANDLE	session_handle; /* A single session can support multiple Moudles within the same Application */
	MHC_API_CLIENT_LISTENER listener; /* MHC Client Listener (Carman) */
	MHC_STUB_MODULE_INFO moduleArr[MAX_NUMBER_OF_MODULES_PER_CLIENT];
}MHC_STUB_CLIENT_INFO;



/*****************************************************************************\
  \Constants
\*****************************************************************************/

static char DpeModuleName[] = "ADT";
static char CarmanModuleName[] = "CMP";
static char PromoModuleName[] = "PRM";
static char CarmanMultipleModuleName[] = "CMP_EXT_1";


static char *ModulesNamesArray[MAX_NUMBER_OF_MODULES_PER_CLIENT] = {DpeModuleName, CarmanModuleName,PromoModuleName,CarmanMultipleModuleName};

static uint8_t Module_version = 0U;/*!< Module version number. */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MHC_STUB_CLIENT_INFO ClientsArray[MAX_NUMBER_OF_CLIENTS];
static int NumberOfModulesInApplication = MAX_NUMBER_OF_MODULES_PER_CLIENT - 2;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static MHC_API_HANDLE GetNewHandle(void);
static MHC_STUB_CLIENT_INFO *GetNewClient(void);
static MHC_STUB_CLIENT_INFO *FindClientInfoByClient(MHC_API_HANDLE		handle);
static MHC_STUB_MODULE_INFO *AllocModuleInfoBySession(MHC_API_HANDLE session_handle, char *module_name);
static MHC_STUB_MODULE_INFO *FindModuleInfoBySession(MHC_API_HANDLE	session_handle, MHC_API_HANDLE	module_handle, MHC_STUB_CLIENT_INFO **client);
static MHC_STUB_MODULE_INFO *FindModuleInfo(MHC_API_HANDLE	module_handle, MHC_STUB_CLIENT_INFO **client);
static MHC_STUB_MODULE_INFO *FindModuleInfoByModuleName(char *module_name, MHC_STUB_CLIENT_INFO **client);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
FDM_MHC_API_STATUS FDM_API_MHC_Init(FDM_MHC_API_TAG data)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(FDM_API_MHC_Init)
	static bool is_init = false;
	int i, j_ind;
	MHC_STUB_CLIENT_INFO *client;
	MHC_STUB_MODULE_INFO *module;

	ATM_TEST_LOG_REPORT_0("FDM_API_MHC_Init");
	if (is_init == false)
	{
		ATM_TEST_LOG_REPORT_0("FDM_API_MHC_Init Clear data structs");
		is_init = true;
		for (i=0; i < MAX_NUMBER_OF_CLIENTS; i++)
		{
			client = &ClientsArray[i];
			client->client_handle = ILLEGAL_HANDLE;
			client->session_handle = ILLEGAL_HANDLE;
			for (j_ind=0; j_ind < MAX_NUMBER_OF_MODULES_PER_CLIENT; j_ind++)
			{
				module = &client->moduleArr[j_ind];
				module->module_handle = ILLEGAL_HANDLE;
				module->monitor_mode = MONITOR_MODE_NOT_INIT;
				module->is_module_open = false;	
				module->is_module_requested = false;
				module->version = 0U;
                memcpy (module->module_name,ModulesNamesArray[j_ind],MAX_MODULE_NAME);
			}
		}
	}
	return (FDM_MHC_API_STATUS_OK);	
}

/*===========================================================================*/

FDM_MHC_API_STATUS FDM_API_MHC_Term(FDM_MHC_API_TAG data)
{
	return (FDM_MHC_API_STATUS_OK);	
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_Init(MHC_API_TAG data)
{
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_Term(MHC_API_TAG data)
{
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_CLIENT_CreateClient (MHC_API_CLIENT_INFO	*client_info,
											MHC_API_HANDLE		*client_handle )
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_CLIENT_CreateClient)
	MHC_API_STATUS			status = MHC_API_STATUS_OK;
	MHC_STUB_CLIENT_INFO	*client;
	
	ATM_TEST_LOG_REPORT_0("MHC_API_CLIENT_CreateClient: start");
	client = GetNewClient();
	if (client == NULL)
	{
		ATM_TEST_LOG_ERROR_1("There are already %d registered clients", MAX_NUMBER_OF_CLIENTS);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}

	client->listener = client_info->listener;
	*client_handle = client->client_handle;

	ATM_TEST_LOG_REPORT_1("MHC_API_CLIENT_CreateClient: end, client_handle=%d", *client_handle);
	return(status);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_CLIENT_DestroyClient(MHC_API_HANDLE client_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_CLIENT_DestroyClient)
	
	MHC_API_STATUS status = MHC_API_STATUS_OK;
	MHC_STUB_CLIENT_INFO *client;
	int j_ind = 0;
	
	ATM_TEST_LOG_REPORT_1("MHC_API_CLIENT_DestroyClient: start, client_handle=%d", client_handle);
	client = FindClientInfoByClient(client_handle);
	if (client == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: client handle [0x%x] not exist", client_handle);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}

	client->client_handle = ILLEGAL_HANDLE;
	client->session_handle = ILLEGAL_HANDLE;
	for (j_ind=0; j_ind < MAX_NUMBER_OF_MODULES_PER_CLIENT; j_ind++)
	{
		client->moduleArr[j_ind].module_handle = ILLEGAL_HANDLE;
		client->moduleArr[j_ind].monitor_mode = MONITOR_MODE_NOT_INIT;
		client->moduleArr[j_ind].is_module_open = false;	
		client->moduleArr[j_ind].is_module_requested = false;
	}

	return(status);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_SESSION_CreateSession(MHC_API_HANDLE			client_handle,
											 MHC_API_HANDLE			*session_handle,
											 MHC_API_SESSION_INFO	*session_info )
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_SESSION_CreateSession)
	MHC_API_STATUS status = MHC_API_STATUS_OK;
	MHC_STUB_CLIENT_INFO *client;

	client = FindClientInfoByClient(client_handle);
	if (client == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: client handle [0x%x] not exist", client_handle);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}

	client->session_handle = GetNewHandle();
	*session_handle = client->session_handle;
	ATM_TEST_LOG_REPORT_2("Session %d started for client %d ", client->session_handle, client_handle);

	/* Sand session acquired */
	client->listener(0, MHC_API_HANDLE_TYPE_SESSION, 
					client->session_handle, 
					MHC_API_EVENT_SESSION_AC_ACQUIRED, 
					0);
    ATM_TEST_IncrementMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_SESSION_CreateSession);
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_SESSION_AssignConnection (MHC_API_HANDLE            session_handle,
												 MHC_API_MEDIA_CONNECTION  media_connection)
{
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_SESSION_ResumeSession (MHC_API_HANDLE session_handle)
{
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_MODULE_OpenModule (MHC_API_HANDLE        session_handle,
										  MHC_API_HANDLE		*module_handle,
										  MHC_API_MODULE_INFO	*module_info )
{
	
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByName (MHC_API_HANDLE				session_handle,
											  MHC_API_HANDLE *				module_handle,
											  uint8_t *						module_name,
											  MHC_API_MODULE_STORAGE_TYPE	storage_type,
											  MHC_API_TAG					storage_data )
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_ACNM_OpenModuleByName)
	
	MHC_STUB_MODULE_INFO *module = NULL;
	MHC_API_CLIENT_MEMORY *moduleStorageData = (MHC_API_CLIENT_MEMORY  *)storage_data;

    ATM_TEST_LOG_REPORT_1("Started - module_name %s", module_name);
    
	module = AllocModuleInfoBySession(session_handle, (char *)module_name);
	if (module == NULL)
	{        
		ATM_TEST_LOG_ERROR_0("NULL module - but we need to increment the OpenModuleByName count");
        ATM_TEST_IncrementMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
		return (MHC_API_STATUS_NOT_OK);
	}

	module->module_handle = GetNewHandle();
	*module_handle = module->module_handle;

	module->storage_data = (*moduleStorageData);

	CU_ASSERT(module->is_module_requested == false);
	module->is_module_requested = true;

	
    ATM_TEST_LOG_REPORT_3("module, session handle:%d,module_handle:%d,module_name:%s",session_handle,module->module_handle,module_name);
	module->is_module_open = false;

    ATM_TEST_IncrementMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
    
	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_ACNM_GetModuleInfoByIndex (MHC_API_HANDLE                session_handle,
                                                  uint16_t                      module_start_index,
                                                  uint16_t                      module_info_count,
                                                  MHC_API_NM_MODULE_INFO *      module_info,
                                                  uint16_t *                    total_module_info)
{

    ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_ACNM_GetModuleInfoByIndex)

    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    ATM_TEST_LOG_REPORT_1("Module name = %s",ModulesNamesArray[module_start_index]);

    if((strcmp(ModulesNamesArray[module_start_index],DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME) == 0 ))
    {
        ATM_TEST_LOG_REPORT_1("Module present in application = %s",ModulesNamesArray[module_start_index]);
        module_info->name_length = 10;
    }
    else
    {
        module_info->name_length = 4;
    }
    memcpy (module_info->name,ModulesNamesArray[module_start_index],module_info->name_length);
    if((strcmp(ModulesNamesArray[module_start_index],DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME) == 0) || (strcmp(ModulesNamesArray[module_start_index],DEFAULT_ML_CAMPAIGN_MODULE_NAME) == 0))
    {
        module_info->version = Module_version;
        ATM_TEST_LOG_REPORT_1("Module version number = %d",module_info->version);
    }

    return (return_status);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_ACNM_GetModuleCount (MHC_API_HANDLE  session_handle,
                                            uint16_t *      module_count )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    if (module_count != NULL)
    {
        *module_count = NumberOfModulesInApplication;
    }
    return (return_status);
}
/*
MHC_API_STATUS MHC_API_MODULE_MonitorModule (MHC_API_HANDLE	module_handle,
											 bool			monitor_module,
											 uint8_t *		file_path )
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_MODULE_MonitorModule)
	MHC_API_STATUS		 status = MHC_API_STATUS_OK;
	MHC_STUB_CLIENT_INFO *client;

	ATM_TEST_LOG_REPORT_1("MHC_API_MODULE_MonitorModule: start, module_handle=%d", module_handle);
	client = FindClientInfoByModule(module_handle);
	if (client == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: session handle [0x%x] not exist \n", module_handle);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}

	client->monitor_mode = monitor_module;
	return(MHC_API_STATUS_OK);
}
*/
/*===========================================================================*/
MHC_API_STATUS MHC_API_MODULE_MonitorModuleVersion (
                    MHC_API_HANDLE              session_handle,
                    MHC_API_HANDLE              module_handle,
                    uint8_t *                   module_name,
                    MHC_API_MODULE_MONITOR_MODE monitor_mode,
                    bool                        using_app_container,
                    uint8_t *                   monitor_storage_location )
{	
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_MODULE_MonitorModuleVersion)
	MHC_API_STATUS		 status = MHC_API_STATUS_OK;
	MHC_STUB_MODULE_INFO *module = NULL;
	MHC_STUB_CLIENT_INFO *pClient;
	MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO module_info;

	ATM_TEST_LOG_REPORT_3("MHC_API_MODULE_MonitorModuleVersion: session_handle:%d, module_handle=%d,module_name:%s",session_handle, module_handle,module_name);



	if (monitor_mode == MHC_API_MODULE_MONITOR_MODE_ACQUIRE)
	{
		module = FindModuleInfoBySession(session_handle, module_handle, &pClient);
		if (module == NULL)
		{
			status = MHC_API_STATUS_NOT_OK;
			return(status);
		}

		module->monitor_mode = MONITOR_MODE_ACQUIRE;
		/* Send Module Monitor Version Enabled */
		pClient->listener(0, MHC_API_HANDLE_TYPE_MODULE, 
					module->module_handle, 
					MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS, 
					(MHC_API_TAG)status);

	}
	else if (monitor_mode == MHC_API_MODULE_MONITOR_MODE_NOTIFY) 
	{
		module = FindModuleInfoByModuleName((char *)module_name, &pClient);
		if (module == NULL)
		{
			status = MHC_API_STATUS_NOT_OK;
			return(status);
		}

		module->monitor_mode = MONITOR_MODE_NOTIFY;
		module_info.status = MHC_API_STATUS_OK;
		module_info.module_name = module_name;

	    /* Send Session that Monitor Module Version is Enabled */
		pClient->listener(0, MHC_API_HANDLE_TYPE_SESSION,
							 pClient->session_handle,
							 MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS, 
							(MHC_API_TAG)&module_info);
		
	}
	

	return(status);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_CLIENT_GetApplicationInformation (
                    MHC_API_HANDLE              client_handle,
                    uint16_t                    index_offset,
                    uint8_t                     app_info_count,
                    MHC_API_APPLICATION_INFO *  app_info,
                    uint8_t *                   total_app_info)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_CLIENT_GetApplicationInformation)
	MHC_API_STATUS status = MHC_API_STATUS_OK;
	MHC_API_APPLICATION_INFO l_AppInfo;

	if (FindClientInfoByClient(client_handle) == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: client_handle [0x%x] does not exist \n", client_handle);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}
	else
	{
		l_AppInfo.app_id = 1;
		l_AppInfo.root_pid = 1;
		l_AppInfo.media_connection = 1; 
	}
	return(status);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_MODULE_CloseModule(MHC_API_HANDLE	module_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_MODULE_CloseModule)
	MHC_API_STATUS		 status = MHC_API_STATUS_OK;
	MHC_STUB_MODULE_INFO *module = NULL;
	MHC_STUB_CLIENT_INFO *pClient;
	MHC_API_STATUS		 close_status = MHC_API_STATUS_OK;

	ATM_TEST_LOG_REPORT_1("MHC_API_MODULE_CloseModule: start, module_handle=%d", module_handle);
	module = FindModuleInfo(module_handle, &pClient);
	if (module == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: module handle [0x%x] does not exist \n", module_handle);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}

    ATM_TEST_LOG_REPORT_1("module_name %s", module->module_name);
	module->is_module_open = false;
	pClient->listener(0, MHC_API_HANDLE_TYPE_MODULE,
					 module->module_handle,
					 MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS,
					 &close_status);

	return(MHC_API_STATUS_OK);
}

/*===========================================================================*/
MHC_API_STATUS MHC_API_MODULE_DeleteModule(MHC_API_HANDLE     module_handle )
{		
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_API_MODULE_DeleteModule)
	MHC_API_STATUS		 status = MHC_API_STATUS_OK;
	MHC_STUB_MODULE_INFO *module = NULL;
	MHC_STUB_CLIENT_INFO *pClient;
	MHC_API_STATUS		 delete_status = MHC_API_STATUS_OK;

	ATM_TEST_LOG_REPORT_1("MHC_API_MODULE_DeleteModule: start, module_handle=%d", module_handle);
	module = FindModuleInfo(module_handle, &pClient);
	if (module == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: module handle [0x%x] does not exist \n", module_handle);
		status = MHC_API_STATUS_NOT_OK;
		return(status);
	}

    ATM_TEST_LOG_REPORT_1("module_name %s", module->module_name);
	pClient->listener(0, MHC_API_HANDLE_TYPE_MODULE,
					 module->module_handle,
					 MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
					 &delete_status);
                     
	return(MHC_API_STATUS_OK);

}

/*****************************************************************************/
/***********************		test functions	 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void MHC_STUB_SandAppFound(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_SandAppFound)
	static MHC_API_APPLICATION_INFO	app_info;
	int i;
    bool someone_listened = false;

	app_info.app_id = 1;
	app_info.root_pid = 1;
	app_info.media_connection = 1; 

    ATM_TEST_LOG_REPORT_0("entered MHC_STUB_SandAppFound");
    
	for (i=0; i<MAX_NUMBER_OF_CLIENTS; i++)
	{
		if ( (ClientsArray[i].listener != NULL) && 
			 (ClientsArray[i].client_handle != ILLEGAL_HANDLE) )
		{
			ClientsArray[i].listener(0, MHC_API_HANDLE_TYPE_CLIENT, 
									ClientsArray[i].client_handle, 
									MHC_API_EVENT_CLIENT_APPLICATION_FOUND, 
									&app_info);
                                    
            someone_listened = true;
		}
	}
    
    if (!someone_listened)
    {
        ATM_TEST_LOG_WARNING_0("No listeners");
    }
}

/*===========================================================================*/
void MHC_STUB_SendModlueVersionChanged(int client_id, MHC_API_MODULE_DATA *module_data)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_SendModlueVersionChanged)
	MHC_STUB_CLIENT_INFO *pClient;
	MHC_STUB_MODULE_INFO *module = NULL;
	MHC_API_MODULE_MONITOR_NOTIFY_INFO module_info;

	int i;

	if ((client_id != MHC_STUB_CLIENT_ID_DPE) &&
		 (client_id != MHC_STUB_CLIENT_ID_CAMPMAN) &&
		 (client_id != MHC_STUB_CLIENT_ID_PROMO) &&
        (client_id != MHC_STUB_CLIENT_ID_CAMPMAN_MULTIPLE_MODULE))
    {
		ATM_TEST_LOG_ERROR_1("ERROR: client id [%d] illegal", client_id);
	}
    else
    {
        module = FindModuleInfoByModuleName(ModulesNamesArray[client_id], &pClient);
        if (module == NULL)
        {
            ATM_TEST_LOG_ERROR_1("ERROR: Can not find module [%s]", ModulesNamesArray[client_id]);
        }
        else
        {
            if (module->monitor_mode == MONITOR_MODE_NOT_INIT)
            {
                ATM_TEST_LOG_WARNING_0("Client is not monitored");
            }
            
            if  (module->monitor_mode == MONITOR_MODE_NOTIFY)
            {
                /* Monitor Mode Notify */
                module_info.module_version = module_data->version;
                module_info.module_name = module->module_name; 

                pClient->listener(0, MHC_API_HANDLE_TYPE_SESSION,
                                  pClient->session_handle,
                                  MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC,
                                  &module_info);
            }
            else
            {
                /* Monitor Mode Session*/
                module->version = module_data->version;
                Module_version = module->version;
                ATM_TEST_LOG_REPORT_2("Monitor mode session %d, version number = %d", module->monitor_mode,module->version);
                pClient->listener(0, MHC_API_HANDLE_TYPE_SESSION,
                                  pClient->session_handle,
                                  MHC_API_EVENT_SESSION_AC_VERSION_CHANGED,
                                  &module_info);

            }
        }
    }
}

/*===========================================================================*/
void MHC_STUB_SendSessionACVersionChanged(int client_id)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_SendSessionACVersionChanged)
	MHC_STUB_CLIENT_INFO *pClient;
	MHC_STUB_MODULE_INFO *module = NULL;
	MHC_API_MODULE_MONITOR_NOTIFY_INFO module_info;

    ClientsArray[0].listener(0, MHC_API_HANDLE_TYPE_SESSION,
						  ClientsArray[0].session_handle,
						  MHC_API_EVENT_SESSION_AC_VERSION_CHANGED,
						  &module_info);
}

/*===========================================================================*/
void MHC_STUB_AddPromoModuleToApplication(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_AddPromoModuleToApplication)

    /* Promo module is the 3rd one in the array */
    NumberOfModulesInApplication = MAX_NUMBER_OF_MODULES_PER_CLIENT - 1;
    
}

/*===========================================================================*/
void MHC_STUB_RemovePromoModuleFromApplication(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_AddPromoModuleToApplication)

    /* Promo module is the 3rd one in the array */
    NumberOfModulesInApplication = MAX_NUMBER_OF_MODULES_PER_CLIENT-2;
    
}

/*===========================================================================*/
void MHC_STUB_AddMultipleCampaignModuleToApplication(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_AddMultipleCampaignModuleToApplication)

    /* CMP_EXT_1 module is the 4th one in the array */
    NumberOfModulesInApplication = MAX_NUMBER_OF_MODULES_PER_CLIENT;
    
}

/*===========================================================================*/
void MHC_STUB_RemoveMultipleCampaignModuleFromApplication(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_RemoveMultipleCampaignModuleFromApplication)

    /* CMP_EXT_1 module is the 4th one in the array */
    NumberOfModulesInApplication = MAX_NUMBER_OF_MODULES_PER_CLIENT-2;
    
}

/*===========================================================================*/
void MHC_STUB_SendModuleOpened(int client_id, MHC_API_MODULE_DATA *module_data)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_SendModuleOpened)
	MHC_STUB_CLIENT_INFO *pClient;
	MHC_STUB_MODULE_INFO *module = NULL;
    uint32_t numberBytesWritten = 0;
    int fd =-1;
	int i;
    char  promo_file_name_temp[ATMLIB_PROMO_FULL_FILE_NAME_LENGTH];

    
    ATM_TEST_LOG_REPORT_0("Started");
    
	if ((client_id != MHC_STUB_CLIENT_ID_DPE) &&
		(client_id != MHC_STUB_CLIENT_ID_CAMPMAN) &&
        (client_id != MHC_STUB_CLIENT_ID_PROMO) &&
        (client_id != MHC_STUB_CLIENT_ID_CAMPMAN_MULTIPLE_MODULE))
	{
		ATM_TEST_LOG_ERROR_1("ERROR: client id [%d] illegal", client_id);
		return;
	}

	module = FindModuleInfoByModuleName(ModulesNamesArray[client_id], &pClient);
	if (module == NULL)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: Can not find module [%s]", ModulesNamesArray[client_id]);
		return;
	}

	if (module->is_module_open != false)
	{
		ATM_TEST_LOG_ERROR_1("ERROR: module already opened for [%s]", ModulesNamesArray[client_id]);
		return;
	}

	if ( (module_data->data_length.lsb > module->storage_data.memory_size) && (client_id != MHC_STUB_CLIENT_ID_PROMO) )
	{
		ATM_TEST_LOG_ERROR_2("ERROR: module size exceeds client mem size, allowed: %u, actual: %u", module->storage_data.memory_size, module_data->data_length.lsb);
		pClient->listener(0, MHC_API_HANDLE_TYPE_MODULE, 
					 module->module_handle,
					 MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS,
					 NULL);	
    	module->is_module_requested = false;

		return;        
	}

    if (client_id != MHC_STUB_CLIENT_ID_PROMO)
    {
    	memcpy(module->storage_data.memory, module_data->data, module_data->data_length.lsb);
    	module_data->data = module->storage_data.memory;
    }
    else
    {
        /* For promo we need to write the data to a file */
        CAMPMAN_GetPromoTempFileName(promo_file_name_temp);
        
        ATM_TEST_LOG_REPORT_1("temp promo file name:%s",promo_file_name_temp);
        
        fd = open(promo_file_name_temp, O_CREAT | O_RDWR,S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP | S_IROTH);
        if (fd != -1)
        {
            
            ATM_TEST_LOG_REPORT_3("Writing %d bytes to the file, data[0]=%d, data[1]=%d",module_data->data_length.lsb,module_data->data[0],module_data->data[1]);
            numberBytesWritten = write(fd,module_data->data,module_data->data_length.lsb);
            if (numberBytesWritten != module_data->data_length.lsb)
            {
                ATM_TEST_LOG_ERROR_0("Error writing file");            
            }
            
        }
        else
        {
            ATM_TEST_LOG_ERROR_0("Couldn't open the file");            
        }
        close(fd);
        
    }
	module->is_module_open = true;
    

	module->is_module_requested = false;
    ATM_TEST_LOG_REPORT_0("Call the listener");
	pClient->listener(0, MHC_API_HANDLE_TYPE_MODULE, 
					 module->module_handle,
					 MHC_API_EVENT_MODULE_OPENED,
					 module_data);	

}

/*===========================================================================*/

bool MHC_STUB_GetModuleRequestedStatus (int client_id)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(MHC_STUB_GetModuleRequestedStatus)
    MHC_STUB_CLIENT_INFO *pClient;
    MHC_STUB_MODULE_INFO *module = NULL;
       bool return_status = false;
    ATM_TEST_LOG_REPORT_0("Start");

    module = FindModuleInfoByModuleName(ModulesNamesArray[client_id], &pClient);
    if (module == NULL)
    {        
        ATM_TEST_LOG_ERROR_1("ERROR: Can not find module [%s]", ModulesNamesArray[client_id]);
        return return_status;
    }

    ATM_TEST_LOG_REPORT_1("is_module_requested %d", module->is_module_requested);
    return_status=module->is_module_requested;

    ATM_TEST_LOG_REPORT_0("End");
    return return_status;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static MHC_API_HANDLE GetNewHandle(void)
{
	static MHC_API_HANDLE handle = 0;
	handle++;
	return(handle);
}

/*---------------------------------------------------------------------------*/
static MHC_STUB_CLIENT_INFO *GetNewClient(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(GetNewClient)
    
	static MHC_API_HANDLE handle = 0;
	MHC_STUB_CLIENT_INFO *client_info = NULL;
	int i = 0;
	int j_ind = 0;

	while ( (i < MAX_NUMBER_OF_CLIENTS) && 
			(ClientsArray[i].client_handle != ILLEGAL_HANDLE) )
	{
		i++;
	}

	if (i < MAX_NUMBER_OF_CLIENTS)
	{
		handle++;
		ClientsArray[i].client_handle = handle;
		ClientsArray[i].session_handle = ILLEGAL_HANDLE;
		for (j_ind=0; j_ind < NumberOfModulesInApplication; j_ind++)
		{
			ClientsArray[i].moduleArr[j_ind].module_handle = ILLEGAL_HANDLE;
			ClientsArray[i].moduleArr[j_ind].monitor_mode = MONITOR_MODE_NOT_INIT;
			ClientsArray[i].moduleArr[j_ind].is_module_open = false;	
			ClientsArray[i].moduleArr[j_ind].is_module_requested = false;
		}
		client_info = &ClientsArray[i];
        ATM_TEST_LOG_REPORT_1("Found a free client, handle:%d",handle);        
	}
    if (i == MAX_NUMBER_OF_CLIENTS)
        ATM_TEST_LOG_ERROR_0("Max number of clients reached");        

	return(client_info);
}

/*---------------------------------------------------------------------------*/
static MHC_STUB_CLIENT_INFO *FindClientInfoByClient(MHC_API_HANDLE		handle)
{
	int i = 0;
	MHC_STUB_CLIENT_INFO *client_info = NULL;

	while ( (i < MAX_NUMBER_OF_CLIENTS) && 
			(ClientsArray[i].client_handle != handle) )
	{
		i++;
	}

	if (i < MAX_NUMBER_OF_CLIENTS)
	{
		client_info = &ClientsArray[i];
	}	

	return(client_info);
}

/*---------------------------------------------------------------------------*/
static MHC_STUB_MODULE_INFO *AllocModuleInfoBySession(MHC_API_HANDLE session_handle, char *module_name)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(AllocModuleInfoBySession)

	int i = 0;
	int j_ind = 0;
	MHC_STUB_MODULE_INFO *module_info = NULL;

	while ( (i < MAX_NUMBER_OF_CLIENTS) && 
			(ClientsArray[i].session_handle != session_handle) )
	{
		i++;
	}

	if (i < MAX_NUMBER_OF_CLIENTS)
	{
		for (j_ind=0; j_ind < NumberOfModulesInApplication; j_ind++)
		{                              
			if ( (strncmp(ClientsArray[i].moduleArr[j_ind].module_name, module_name, MAX_MODULE_NAME) == 0) )
			{
				module_info = &ClientsArray[i].moduleArr[j_ind];                
				break;
			}
		}
		if (j_ind == NumberOfModulesInApplication)
		{
			ATM_TEST_LOG_ERROR_1("ERROR: no room for new module in session [0x%x]", session_handle);
		}
        
        ATM_TEST_LOG_REPORT_2("session_handle:%d,j_ind:%d",session_handle,j_ind );

	}	
	else
	{
		ATM_TEST_LOG_ERROR_1("ERROR: session handle %d not exist", session_handle);
	}

	return(module_info);
}

/*---------------------------------------------------------------------------*/
static MHC_STUB_MODULE_INFO *FindModuleInfoBySession(MHC_API_HANDLE	session_handle, MHC_API_HANDLE	module_handle, MHC_STUB_CLIENT_INFO **client)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(FindModuleInfoBySession)
	int i = 0;
	int j_ind = 0;
	MHC_STUB_MODULE_INFO *module_info = NULL;

	while ( (i < MAX_NUMBER_OF_CLIENTS) && 
			(ClientsArray[i].session_handle != session_handle) )
	{
		i++;
	}

	if (i < MAX_NUMBER_OF_CLIENTS)
	{
		for (j_ind=0; j_ind < NumberOfModulesInApplication; j_ind++)
		{
			if (ClientsArray[i].moduleArr[j_ind].module_handle == module_handle)
			{
				*client = &ClientsArray[i];
				module_info = &ClientsArray[i].moduleArr[j_ind];
				break;
			}
		}

		if (j_ind == NumberOfModulesInApplication)
		{
			ATM_TEST_LOG_ERROR_2("ERROR: could not find module handle: %d in session %xd", module_handle, session_handle);
		}

	}	
	else
	{
		ATM_TEST_LOG_ERROR_1("ERROR: session handle %d not exist", session_handle);
	}

	return(module_info);
}
/*---------------------------------------------------------------------------*/
static MHC_STUB_MODULE_INFO *FindModuleInfo(MHC_API_HANDLE	module_handle, MHC_STUB_CLIENT_INFO **client)
{
	int i_ind = 0;
	int j_ind = 0;
	MHC_STUB_MODULE_INFO *module_info = NULL;


	for (i_ind=0; i_ind < MAX_NUMBER_OF_CLIENTS; i_ind++)
	{
		if (ClientsArray[i_ind].session_handle != ILLEGAL_HANDLE)
		{
			for (j_ind=0; j_ind < NumberOfModulesInApplication; j_ind++)
			{
				if (ClientsArray[i_ind].moduleArr[j_ind].module_handle == module_handle)
				{
					*client = &ClientsArray[i_ind];
					module_info = &ClientsArray[i_ind].moduleArr[j_ind];
					break;
				}
			}
		}
	}	

	return(module_info);
}
/*---------------------------------------------------------------------------*/
static MHC_STUB_MODULE_INFO *FindModuleInfoByModuleName(char *module_name, MHC_STUB_CLIENT_INFO **client)
{
	int i_ind = 0;
	int j_ind = 0;
	MHC_STUB_MODULE_INFO *module_info = NULL;
    
	ATM_TEST_DEBUG_DEFINE_FUNC(FindModuleInfoByModuleName)
    
    ATM_TEST_LOG_REPORT_2("Look for module name:%s. session handle:%d", module_name,ClientsArray[i_ind].session_handle);
    
	for (i_ind=0; i_ind < MAX_NUMBER_OF_CLIENTS; i_ind++)
	{        
		if (ClientsArray[i_ind].session_handle != ILLEGAL_HANDLE)
		{
			for (j_ind=0; j_ind < NumberOfModulesInApplication; j_ind++)
			{                
                ATM_TEST_LOG_REPORT_2("Look for module name:%s. present module name:%s", module_name,ClientsArray[i_ind].moduleArr[j_ind].module_name);

				if (strncmp(ClientsArray[i_ind].moduleArr[j_ind].module_name, module_name, MAX_MODULE_NAME) == 0)
				{
					*client = &ClientsArray[i_ind];
					module_info = &ClientsArray[i_ind].moduleArr[j_ind];
                    ATM_TEST_LOG_REPORT_3("max module name:%d. index:%d client id %d", MAX_MODULE_NAME,j_ind,client);
					break;
				}
			}
		}
	}	

	return(module_info);
}


/*===========================================================================*/

