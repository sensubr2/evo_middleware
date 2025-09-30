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
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h> 

/* project include files */
#include "atmlib_os_wl.h"
#include "atm_internal.h"
#include "atm_debug.h"
#include "carman.h"
#include "carman_common.h"
#include "carman_mgr.h"
#include "carman_mhc_listener.h"
#include "carman_parser.h"
#include "systemconfig.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _CARMAN_RESOURCE_TYPE
{
    E_CARMAN_RESOURCE_TYPE_NONE,		/*Initial value*/
	E_CARMAN_RESOURCE_TYPE_MEMORY,	    /*Resource is in memory*/
    E_CARMAN_RESOURCE_TYPE_FILE,	    /*Resource is in file (currently not supported)*/
	E_CARMAN_RESOURCE_TYPE_LAST		    /*Last value - dummy*/
}CARMAN_RESOURCE_TYPE;

/*Resource*/
typedef struct _CARMAN_RESOURCE
{
    CARMAN_RESOURCE_HANDLE resource_handle;  /*handle*/
    CARMAN_RESOURCE_TYPE resource_type;      /*type*/
	CARMAN_MODULE_TYPE	module_type;
    uint8_t* data;
    uint32_t length;
    /*TBD: if type=file, add more fields/union*/
    uint16_t num_users;                    /*number of users using this resource*/
}CARMAN_RESOURCE;

/*Client*/
typedef struct _CARMAN_CLIENT
{
    CARMAN_CLIENT_HANDLE client_handle;      /*handle*/
    CARMAN_MODULE_TYPE module_type;    /*collection type*/
    CARMAN_LISTENER_CALLBACK client_cb;      /*client callback function*/
}CARMAN_CLIENT;


/*For creating handles. All handles consist of
    4 LSB:  position in the array
    28 MSB: sequential number*/
#define INDEX_SIZE		  4
#define INDEX_MASK		 (0x0000000fU)
#define MAX_SEQ_NUM     ~(INDEX_MASK)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*array of resources*/
static CARMAN_RESOURCE            Resource_Array[CARMAN_MAX_NUM_RESOURCES];
/*array of clients which have registered*/
static CARMAN_CLIENT              *Client_Array;
/*indicates whether registration to the MHC listener has been done, to avoid multiple registrations*/
static bool                       CollectionTypeIsRegistered[CARMAN_MAX_NUM_RESOURCES];

/* maximum number of supported clients */
static uint32_t MaxNumClients = 0U;
static uint32_t  MaxNumOfCmpModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS CarmanRegister(CARMAN_MODULE_TYPE module_type,
									CARMAN_LISTENER_CALLBACK listener_cb,
									CARMAN_CLIENT_HANDLE client_handle,
									uint32_t a_ClientIndex);

static SYSTEM_STATUS CarmanUnregister(CARMAN_CLIENT_HANDLE client_handle);

static void CreateClientHandle(uint32_t i, CARMAN_CLIENT_HANDLE* pclient_handle);

static SYSTEM_STATUS AllocateNewClient(uint32_t * indx);

static SYSTEM_STATUS FindClientIndex(CARMAN_CLIENT_HANDLE client_handle, uint32_t *indx);

static void ResetClientArrayElement(uint32_t i);

static void CreateResourceHandle(uint32_t i, CARMAN_RESOURCE_HANDLE* resource_handle);

static SYSTEM_STATUS AllocateResource(CARMAN_MODULE_TYPE	module_type,
							   uint32_t length,
							   uint8_t *data);

static SYSTEM_STATUS FindResourceIndex(CARMAN_RESOURCE_HANDLE resource_handle, uint32_t *indx);

static void ResetResourceArrayElement(uint32_t i);

static void RequestCurrentCollectionSet(CARMAN_CLIENT_HANDLE client_handle);

static SYSTEM_STATUS NotifyClientNewModule(CARMAN_MODULE_TYPE	module_type);

extern bool GetQMTSecondPassFlagStatus(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CARMAN_MgrRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
   ATM_DEBUG_DEFINE_FUNC(CARMAN_MgrRunLevelRequest)
   SYSTEM_STATUS status = CARMAN_STATUS_OK;
   SYSTEM_STATUS tmpStatus;
   uint32_t i;
   SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
   MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;


	switch (run_level_request)
	{
	case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:

		/* read from config */
		status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											 CARMAN_CONFIG_SECTION_NAME,
											 CARMAN_CONFIG_NUM_CLIENTS_KEYWORD,
											 &MaxNumClients);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_ERROR_0("failed to read MAX_NUM_CLIENTS from config, use default");
			MaxNumClients = DEFAULT_MAX_NUM_CLIENTS;
		}

		/* Read Number of Multiple Modules value from Config file*/
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CARMAN_CONFIG_SECTION_NAME, 
											  CARMAN_CONFIG_NUM_OF_CAMPAIGN_MODULES_KEYWORD,
											  &MaxNumOfCmpModulesSupported);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_ERROR_0("failed to read MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED from config, using default ");
			MaxNumOfCmpModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;
		}

		/*Maximum number of clients to be monitored should be equal to the total number of modules supported*/
		MaxNumClients = MaxNumOfCmpModulesSupported + DEFAULT_NUMBER_OF_MODULES;

		ATM_LOG_LOW_REPORT_1("MaxNumClients = %d",MaxNumClients);

		status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
		ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

		Client_Array = MEMMAN_API_CallocStaticP(CARMAN_MemPool,
												MaxNumClients,
												sizeof(CARMAN_CLIENT));
		ATM_XERR_CHECK_RAISE( Client_Array != NULL, status, CARMAN_STATUS_ERROR);


		/*client array*/
		for (i=0U; i<MaxNumClients; i++)
		{
			ResetClientArrayElement(i);
		}

		/*resource array*/
		for (i=0U; i<CARMAN_MAX_NUM_RESOURCES; i++)
		{
			ResetResourceArrayElement(i);
		}

		for (i=0U; i<CARMAN_MAX_NUM_RESOURCES; i++)
		{
			CollectionTypeIsRegistered[i] = false;
		}
		break;
	case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
		status = CARMAN_MgrTerm();

		/* release clients array */
		if (Client_Array != NULL)
		{
			status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
			ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

			status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, Client_Array);
			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", CARMAN_STATUS_ERROR);
		}
		break;

	default:
		break;
	}

	ATM_EXIT_POINT

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmpStatus = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(tmpStatus, SYSTEMCONFIG_STATUS_OK);
	}

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_MgrTerm(void)
{
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_NewModule(CARMAN_MODULE_TYPE	module_type,
							   uint32_t					length,
							   uint8_t					*data)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_NewModule)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

    status = AllocateResource(module_type, length, data);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*we might want to move this to be done after sending a message.
    Meanwhile this is OK, because it's done in carman's context (message sent by MHC listener)*/
    status = NotifyClientNewModule(module_type);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_Register(CARMAN_MODULE_TYPE module_type,
							  CARMAN_LISTENER_CALLBACK listener_cb,
							  CARMAN_CLIENT_HANDLE* client_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_Register)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t l_ClientIndex = 0U;
    ATMLIB_MSG msg;

    ATM_XERR_CHECK_RAISE ((module_type < CARMAN_MODULE_TYPE_LAST), status, CARMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE ((listener_cb != NULL), status, CARMAN_STATUS_INVALID_PARAMS);

    status = AllocateNewClient(&l_ClientIndex);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    CreateClientHandle(l_ClientIndex, client_handle);

    
	ATM_LOG_LOW_REPORT_3("module type:%d,client_index;%d,client_handle:%d",module_type,l_ClientIndex,*client_handle);

	/* Move from client context to Carman thread context */
    msg.msg_class = E_CARMAN_MSG_CLASS_MGR;
    msg.type      = (uint16_t)E_CARMAN_MGR_MSG_TYPE_ACTIVATE_LISTENER;
	msg.info.l[0] = (*client_handle);
	msg.info.vfp[1] = listener_cb;
	msg.info.l[2] = l_ClientIndex;
#if defined(__LP64__)
	msg.info.s[12] = module_type;
#else
	msg.info.s[6] = module_type;
#endif
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	status = CARMAN_STATUS_OK;

	ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_Unregister(CARMAN_CLIENT_HANDLE client_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_Unregister)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t l_ClientIndex = 0U;
    ATMLIB_MSG msg;

	ATM_LOG_LOW_REPORT_1("client_handle:%d",client_handle);

	/* Verify handle is valid - API should return Invalid status when input parameter is invalid */
    status = FindClientIndex(client_handle, &l_ClientIndex);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	/* Move from client context to Carman thread context */
    msg.msg_class = E_CARMAN_MSG_CLASS_MGR;
    msg.type      = (uint16_t)E_CARMAN_MGR_MSG_TYPE_DEACTIVATE_LISTENER;
	msg.info.l[0] = client_handle;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	status = CARMAN_STATUS_OK;

	ATM_EXIT_POINT

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_RequestCurrentModule(CARMAN_CLIENT_HANDLE client_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_RequestCurrentModule)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    ATMLIB_MSG msg;

    /*check run level*/
	ATM_XERR_CHECK_RAISE((client_handle != CARMAN_HANDLE_INVALID), status, CARMAN_STATUS_INVALID_PARAMS);

    /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_MGR;
    msg.type      = (uint16_t)E_CARMAN_MGR_MSG_TYPE_REQUEST_COLLECTION_SET;
    msg.info.l[0] = client_handle;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	status = CARMAN_STATUS_OK;
    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_GetResourceParams(CARMAN_RESOURCE_HANDLE resource_handle,
                                       uint8_t** data,
                                       uint32_t * length)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_GetResourceParams)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;

    status = FindResourceIndex(resource_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*check that resource type is memory, because currently file is not supported*/
    ATM_XERR_CHECK_RAISE ((Resource_Array[i].resource_type == E_CARMAN_RESOURCE_TYPE_MEMORY), status, CARMAN_STATUS_FEATURE_NOT_SUPPORTED);

    *data   = Resource_Array[i].data;
    *length = Resource_Array[i].length;

    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_UpdateResourceUsers(CARMAN_RESOURCE_HANDLE resource_handle, bool add)
{
    ATM_DEBUG_DEFINE_FUNC(UpdateResourceUsers)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;

    status = FindResourceIndex(resource_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    if (add == true)
    {
        Resource_Array[i].num_users++;
    }
    else
    {
        if (Resource_Array[i].num_users > 0U)
        {
            Resource_Array[i].num_users--;
        }
        else
        {
            ATM_ASSERT_ZERO("Trying to remove users from resource. No users");
        }

        /*if there are no more clients that are using the resource - release the resource*/
        if (Resource_Array[i].num_users == 0U)
        {
			status = CARMAN_ML_CloseModule(Resource_Array[i].module_type);
			ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
            ResetResourceArrayElement(i);
        }
	}

    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
void CARMAN_MGR_HandleMessage(const ATMLIB_MSG *msg)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_MGR_HandleMessage)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    CARMAN_MODULE_TYPE module_type;

    ATM_XERR_GO_P(msg->msg_class, E_CARMAN_MSG_CLASS_MGR);

	switch(msg->type)
    {
		case E_CARMAN_MGR_MSG_TYPE_REQUEST_COLLECTION_SET:
			RequestCurrentCollectionSet(msg->info.l[0]/*client_handle*/);
			break;
		case E_CARMAN_MGR_MSG_TYPE_ACTIVATE_LISTENER:
#if defined(__LP64__)
			module_type = msg->info.s[12];
#else
			module_type = msg->info.s[6];
#endif
			status = CarmanRegister(module_type, /* module_type */
									(CARMAN_LISTENER_CALLBACK)msg->info.vfp[1], /* listener_cb */
									msg->info.l[0] /*client_handle*/,
									msg->info.l[2] /*client index */);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;
		case E_CARMAN_MGR_MSG_TYPE_DEACTIVATE_LISTENER:
			status = CarmanUnregister(msg->info.l[0]/*client_handle*/);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;
              case E_CARMAN_MGR_MSG_TYPE_ABORT_MANIFEST_PROCESSING:
			StartAllCampaignModulesAfterAborting();
			break;  
	    default:
			ATM_LOG_WARNING_1("Unknown message type: %d", msg->type);
		    break;

	}

	ATM_EXIT_POINT
	return;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CarmanRegister(CARMAN_MODULE_TYPE module_type,
									CARMAN_LISTENER_CALLBACK listener_cb,
								    CARMAN_CLIENT_HANDLE client_handle,
									uint32_t a_ClientIndex)
{
    ATM_DEBUG_DEFINE_FUNC(CarmanRegister)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_3("module_type:%d, client_handle:%d,a_ClientIndex:%d",module_type,client_handle,a_ClientIndex);
    

    /*store parameters*/
    Client_Array[a_ClientIndex].client_handle = client_handle;
    Client_Array[a_ClientIndex].module_type = module_type;
    Client_Array[a_ClientIndex].client_cb = listener_cb;

    /*activate MHC listener - only if first time*/
    if (CollectionTypeIsRegistered[module_type] == false)
    {
        status = CARMAN_ML_ActivateListener(module_type);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

        CollectionTypeIsRegistered[module_type] = true;
    }

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CarmanUnregister(CARMAN_CLIENT_HANDLE client_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CarmanUnregister)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t l_ClientIndex;
    CARMAN_MODULE_TYPE module_type;

    status = FindClientIndex(client_handle, &l_ClientIndex);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*store collection type before resetting client*/
    module_type = Client_Array[l_ClientIndex].module_type;
    ATM_XERR_GO((module_type>CARMAN_MODULE_TYPE_INVALID)&&(module_type<CARMAN_MODULE_TYPE_LAST));

    /*release client*/
    ResetClientArrayElement(l_ClientIndex);

    /*release client's collection sets, and this will release the resource as well*/
    status = CARMAN_FreeClientCollectionSets(client_handle);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*if have registered, deactivate mhc listener*/
    if (CollectionTypeIsRegistered[module_type] == true)
    {
        status = CARMAN_ML_DeactivateListener(module_type);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        CollectionTypeIsRegistered[module_type] = false;
    }

    ATM_EXIT_POINT
    return status;
}


/*---------------------------------------------------------------------------*/
static void CreateClientHandle(uint32_t i, CARMAN_CLIENT_HANDLE* pclient_handle)
 {
     static uint32_t client_handle_seq_num = 1U;

     /*need an assert if handle_seq_num > 2^28*/

     *pclient_handle = (client_handle_seq_num << INDEX_SIZE) + i;

     client_handle_seq_num++;
     
     Client_Array[i].client_handle = *pclient_handle;
 }

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AllocateNewClient(uint32_t * indx)
{
    ATM_DEBUG_DEFINE_FUNC(AllocateNewClient)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
	SYSTEM_STATUS lock_status = CARMAN_STATUS_OK;
    bool is_lock = false;
    uint16_t i=0U;

    LOCK_CARMAN(lock_status, is_lock);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(lock_status));

    /*find first empty position in array*/
    while(( i < MaxNumClients) && (Client_Array[i].client_handle != CARMAN_HANDLE_INVALID))
    {
        i++;
    }

    if (i < MaxNumClients)
	{
        *indx = i;
    }
    else
	{
		status = CARMAN_STATUS_OUT_OF_RESOURCES;
        ATM_XERR_GO_ZERO("");
	}

    ATM_EXIT_POINT
    UNLOCK_CARMAN(lock_status, is_lock);

    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS FindClientIndex(CARMAN_CLIENT_HANDLE client_handle, uint32_t *indx)
{
    ATM_DEBUG_DEFINE_FUNC(FindClientIndex)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i;

   	i = (client_handle & INDEX_MASK);

    ATM_XERR_CHECK_RAISE ((i < MaxNumClients), status, CARMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE ((Client_Array[i].client_handle == client_handle), status, CARMAN_STATUS_INVALID_PARAMS);
	*indx = i;

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static void ResetClientArrayElement(uint32_t i)
{
    Client_Array[i].client_handle   = CARMAN_HANDLE_INVALID;
    Client_Array[i].module_type =     CARMAN_MODULE_TYPE_INVALID;
    Client_Array[i].client_cb       = NULL;
}

/*---------------------------------------------------------------------------*/
static void CreateResourceHandle(uint32_t i, CARMAN_RESOURCE_HANDLE* resource_handle)
 {
     static uint32_t resource_handle_seq_num = 1U;

     *resource_handle = (resource_handle_seq_num << INDEX_SIZE) + i;

     resource_handle_seq_num++;
 }

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AllocateResource(CARMAN_MODULE_TYPE	module_type,
							   uint32_t length,
							   uint8_t *data)
{
    ATM_DEBUG_DEFINE_FUNC(AllocateResource)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

    ATM_XERR_CHECK_RAISE((module_type < CARMAN_MODULE_TYPE_LAST), status, CARMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE((Resource_Array[module_type].resource_handle == CARMAN_HANDLE_INVALID), status, CARMAN_STATUS_OUT_OF_RESOURCES);

    CreateResourceHandle((uint32_t)module_type, &(Resource_Array[module_type].resource_handle));

    /*currently, resource is in MEMORY only. If it will be in a file - need to change this function*/
    Resource_Array[module_type].resource_type = E_CARMAN_RESOURCE_TYPE_MEMORY;
    Resource_Array[module_type].data = data;
    Resource_Array[module_type].length = length;
    Resource_Array[module_type].module_type = module_type;

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS FindResourceIndex(CARMAN_RESOURCE_HANDLE resource_handle, uint32_t *indx)
{
    ATM_DEBUG_DEFINE_FUNC(FindResourceIndex)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i;

   	i = (resource_handle & INDEX_MASK);

    ATM_XERR_CHECK_RAISE ((i < CARMAN_MAX_NUM_RESOURCES), status, CARMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE ((Resource_Array[i].resource_handle == resource_handle), status, CARMAN_STATUS_INVALID_PARAMS);
	*indx = i;

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static void ResetResourceArrayElement(uint32_t i)
{
    Resource_Array[i].resource_handle = CARMAN_HANDLE_INVALID;
    Resource_Array[i].resource_type   = E_CARMAN_RESOURCE_TYPE_NONE;
    Resource_Array[i].data            = NULL;
    Resource_Array[i].length          = 0U;
    Resource_Array[i].num_users       = 0U;
}

/*---------------------------------------------------------------------------*/
static void RequestCurrentCollectionSet(CARMAN_CLIENT_HANDLE client_handle)
{
	ATM_DEBUG_DEFINE_FUNC(RequestCurrentCollectionSet)
	CARMAN_MODULE_TYPE	module_type;
	uint32_t				i;
	SYSTEM_STATUS			status;

	ATM_LOG_LOW_REPORT_1("Start client handle:%d",client_handle);
	status = FindClientIndex(client_handle, &i);
    ATM_XERR_GO_P(status, CARMAN_STATUS_OK);

    module_type = Client_Array[i].module_type;
   
	ATM_LOG_LOW_REPORT_3("Module type:%d, module type invalid = %d, module type last = %d",module_type,CARMAN_MODULE_TYPE_INVALID,CARMAN_MODULE_TYPE_LAST);
	ATM_XERR_GO((module_type>CARMAN_MODULE_TYPE_INVALID)&&(module_type<CARMAN_MODULE_TYPE_LAST));

    if (Resource_Array[module_type].resource_handle == CARMAN_HANDLE_INVALID)
	{	/* Resource not already opened */
		status = CARMAN_ML_ReOpenModule(module_type);
		ATM_XERR_GO_P(status, CARMAN_STATUS_OK);
	}

    ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS NotifyClientNewModule(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(NotifyClientNewModule)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint16_t i;
    CARMAN_DESCRIPTOR_HANDLE descriptor_handle = CARMAN_HANDLE_INVALID;


    for(i=0U; i<MaxNumClients; i++)
    {
        if (Client_Array[i].module_type == module_type)
        {
            /*If module types apart from CMP,ADT and PROMO are handled in below case*/
            if((Client_Array[i].module_type > DEFAULT_NUMBER_OF_MODULES) && (Client_Array[i].module_type < (MaxNumOfCmpModulesSupported + DEFAULT_NUMBER_OF_MODULES)))
            {
                ATM_LOG_LOW_REPORT_1("Processing CMP_EXT_%d",module_type);
                /* CMP module is a special "Collection" type module */
                status = CARMAN_CreateCollectionSet(Resource_Array[module_type].resource_handle,
                                                    Client_Array[i].client_handle,
                                                    &descriptor_handle);
                ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
                /*call client's callback*/
                Client_Array[i].client_cb(descriptor_handle);
            }
            else
            {
                switch (module_type)
                {
                    case CARMAN_MODULE_TYPE_CAMPAIGN:
                        /* CMP module is a special "Collection" type module */
                        status = CARMAN_CreateCollectionSet(Resource_Array[module_type].resource_handle,
                                                            Client_Array[i].client_handle,
                                                            &descriptor_handle);
                        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
                        /*call client's callback*/
                        Client_Array[i].client_cb(descriptor_handle);
                        break;

                    case CARMAN_MODULE_TYPE_ADT:
                        /*update resource that a coll_set has been created*/
                        status = CARMAN_UpdateResourceUsers(Resource_Array[module_type].resource_handle, true);
                        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
                        descriptor_handle = (CARMAN_DESCRIPTOR_HANDLE)Resource_Array[module_type].resource_handle;
                        Client_Array[i].client_cb(descriptor_handle);
                        break;
                        
                    case CARMAN_MODULE_TYPE_PROMO:
                        /*Set the promo index table*/
                        status = CARMAN_UpdateResourceUsers(Resource_Array[module_type].resource_handle, true);
                        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
                        descriptor_handle = (CARMAN_DESCRIPTOR_HANDLE)Resource_Array[module_type].resource_handle;                    
                        Client_Array[i].client_cb(descriptor_handle);                    
                        break;
                        
                    default:
                        ATM_LOG_ERROR_1("CARMAN can not handle module type: %d", module_type);
                        break;
                } /* Switch */
            }
        } /* If */
    } /* for */

    ATM_EXIT_POINT
    return status;
}

/*EOF*/
