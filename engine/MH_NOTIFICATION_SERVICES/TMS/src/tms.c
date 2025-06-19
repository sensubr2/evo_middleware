/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Notification Service
*  Task/Module Name    :
*  File Name           :  tms.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/

#include <stdlib.h>
#include "type.h"
#include "ucos.h"

#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "tms.h"
#include "tms_internal.h"
#include "nsm.h"
#include "upnp_mgr.h"
#include "netutils.h"
#include "ip_xmpp_adpt.h"

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "apidld.h"
#include "apicontext.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apisienq.h"



/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"
#include "client_cfg.h"
#include "istorage.h"


/*****************************************************************************
 Defines
 ****************************************************************************/
#define IPV4_ADDRESS_STRING_LENGTH         (20)
#define TMS_NOT_ACTIVE 0
#define TMS_ACTIVE 1


#define TMS_CONTEXT_THREAD_NAME      "TMS"
#define TMS_CFG_FILE_NAME            "tms.cfg"
#define VWS_CFG_FILE_NAME            "vws.cfg"

/* Default memory pool/thread configuration if cfg missing */
#define TMS_DEFAULT_MEM_POOL_SIZE    102400
#define TMS_DEFAULT_MEM_POOL_FLAGS   0
#define TMS_DEFAULT_MEM_POOL_NAME    "TMS"

#define TMS_CONTEXT_PRIORITY         120
#define TMS_CONTEXT_STACK_SIZE       (8*1024)

#define TMS_URL_MAX_LEN              256
#define TMS_DEFAULT_VWS_PORT_NO      4730U
#define TMS_DEFAULT_COMMUNICATION_TIMEOUT 100 /* HTTP query communication timeout */
#define TMS_DEFAULT_STD_ID           "CISCO_STB"
#define TMS_DEFAULT_JID_PART         "DUMMY"
#define TMS_ONLINE_USER_LIST_SEM_TIME_OUT   (5*100) /* 5 Seconds*/



/*****************************************************************************
 Global static variables
 ****************************************************************************/
uint8_t f_tms_logging_id;
static TMS_LOGIN_ENTRY f_tms_login_list[TMS_MAX_ACCOUNT_LIST_SIZE];
uint16_t f_tms_host_id = TMS_INVALID_HOST_ID;

static uint8_t f_tms_max_account = TMS_MAX_ACCOUNT_LIST_SIZE;
static TMS_STATE f_tms_state = TMS_STATE_UNDEF;
static TMS_CONTEXT f_tms_hndl;
static char f_last_ip_address_string[IPV4_ADDRESS_STRING_LENGTH] = {0};

OS_EVENT *f_online_user_list_sem;

/*****************************************************************************
 Static functions Declarations
 ****************************************************************************/
static SYSTEM_STATUS TMSGenerateLoginIdPassword(void);
static void TMSInitializeLoginList(void);
static SYSTEM_STATUS TMSReadConfigurationFile(uint32_t * pool_size, uint32_t  *  pool_flags ,uint32_t *  pool_name_len,char  * pool_name);
static SYSTEM_STATUS TMSCreateMemoryPoolAndContext(void);
static void* TMSAllocStaticP(uint32_t size);
static SYSTEM_STATUS TMSFreeStaticP(void *ptr);
static SYSTEM_STATUS TMSInitStateHandler(uint32_t event, void * payload);
static SYSTEM_STATUS TMSRunningStateHandler(uint32_t event, void * payload);
static void *TMSThread(void *pdata);
static SYSTEM_STATUS TMSCreateandAssignAccount(TMS_CLIENT_DEVICE_TYPE Device_type, TMS_CLIENT_ACCOUNT_INFO * client_account);
static SYSTEM_STATUS TMSDeleteAllInactiveUserAccount(void);
static SYSTEM_STATUS TMSDisplayUserAccountDetails(void);
static uint32_t TMSGetVWSPortno();
static void TMSOnlineUserListResponseCallback(XCL_ONLINE_USER_LIST *list);



/*****************************************************************************
Internal functions Declarations
 ****************************************************************************/
STATUS TMSNetworkCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);
SYSTEM_STATUS GetAllUserAccountDetails(void);
void GetNewLoginIDandPassword(uint8_t slot_no);


SYSTEM_STATUS TMS_Init(void)
{
    SYSTEM_STATUS status    = TMS_STATUS_OK;
    SYSTEM_STATUS retStatus = TMS_STATUS_OK;
    uint32_t      tms_logging_id = TMS_COMP_ID;
    TMS_MESSAGE message = {0};


    TMS_DBG_FN_ENTRY("TMS_Init");

    if(f_tms_state == TMS_STATE_UNDEF)
    {

        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
            TMS_DBG_ERROR(("DIAG_LOG_Init Failed"));
            retStatus = TMS_STATUS_NOT_OK;
        }
        else
        {
            status = DIAG_LOG_RegisterTraceSegment( (const char*)"TMS server",
                                                    0U, NULL, &tms_logging_id );
            if(DIAG_LOG_STATUS_SUCCESS != status)
            {
                TMS_DBG_ERROR(("DIAG_LOG_RegisterTraceSegment Failed"));
                retStatus = TMS_STATUS_NOT_OK;
            }
            else
            {
                f_tms_logging_id = (uint8_t)tms_logging_id;
                (void)DIAG_LOG_FormatTraceSegment(f_tms_logging_id, "", "","%p %t %f@%l");
            }
        }
        if (retStatus != TMS_STATUS_NOT_OK )
        {
            if (!SYSTEM_STATUS_IS_OK(status = SYSTEMTIME_Init()))
            {
                TMS_DBG_ERROR(("SYSTEMTIME_Init() failed with status: 0x%08X", status));
                retStatus = TMS_STATUS_NOT_OK;
            }
        }
        if(retStatus != TMS_STATUS_NOT_OK )
        {
            /* Create a memory pool for NS memory pool and context */
            retStatus = TMSCreateMemoryPoolAndContext( );
            if(retStatus != TMS_STATUS_OK )
            {
                TMS_DBG_ERROR(("TMSCreateMemoryPoolAndContext: Failed retvalue[%d]",retStatus));
                retStatus = TMS_STATUS_NOT_OK;
            }
            else
            {
                f_tms_state = TMS_STATE_INIT;
                status = SYSTEMITC_API_PostEvent( &f_tms_hndl.msgq_hndl, TMS_EVENT_INIT,
                                                        &message,sizeof(TMS_MESSAGE));

                if (status != SYSTEMITC_OK)
                {
                    TMS_DBG_ERROR(("SYSTEMITC_API_PostEvent return Error : %d", status));
                    retStatus = TMS_STATUS_NOT_OK;
                }
            }
        }
    }
    TMS_DBG_FN_EXIT("TMS_Init");
    return retStatus;
}

static SYSTEM_STATUS TMSReadConfigurationFile(uint32_t * pool_size, uint32_t  *  pool_flags ,uint32_t *  pool_name_len,char  * pool_name)
{
    SYSTEM_STATUS   sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t max_account = TMS_MAX_ACCOUNT_LIST_SIZE;

    TMS_DBG_FN_ENTRY("TMSReadConfigurationFile");

    sys_status = SYSTEMCONFIG_OpenFile( TMS_CFG_FILE_NAME, &cfg_file_handle );
    if(sys_status == SYSTEMCONFIG_STATUS_OK )
    {
       sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
    											 "TMS_MEMMAN_SECTION", "TMS_MEM_POOL_SIZE", pool_size );
       /* if not in configuration, load default value */
       if(sys_status != SYSTEMCONFIG_STATUS_OK )
       {
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get \
    					  TMS_MEM_POOL_SIZE : Errno %d ", sys_status));
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed.....\
    					  So set Default value"));
    	   *pool_size = TMS_DEFAULT_MEM_POOL_SIZE;
       }
       sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
    											 "TMS_MEMMAN_SECTION", "TMS_MEM_POOL_FLAGS", pool_flags );

       /* if not in configuration, load default value */
       if(sys_status != SYSTEMCONFIG_STATUS_OK )
       {
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get \
    					  TMS_MEM_POOL_FLAGS : Errno %d ", sys_status));
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed..... \
    					  So set Default value"));
    	   *pool_flags = TMS_DEFAULT_MEM_POOL_FLAGS;
       }
       sys_status = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
    											"TMS_MEMMAN_SECTION", "TMS_MEM_POOL_NAME",
    											pool_name_len, pool_name );
       if(sys_status != SYSTEMCONFIG_STATUS_OK )
       {
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed to get \
    					  TMS_MEM_POOL_NAME : Errno %d ", sys_status));
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed..... \
    					  So set Default value"));
    	   sprintf(pool_name,"%s", TMS_DEFAULT_MEM_POOL_NAME );
       }
       sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
    											 "TMS_SERVER_CONFIG", "TMS_MAX_ACCOUNT", &max_account);
       f_tms_max_account = (uint8_t)max_account;
       if(sys_status != SYSTEMCONFIG_STATUS_OK )
       {
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get \
    					  TMS_MAX_ACCOUNT : Errno %d ", sys_status));
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed.....\
    					  So set Default value"));
           f_tms_max_account = TMS_MAX_ACCOUNT_LIST_SIZE;
       }

        if(f_tms_max_account > TMS_MAX_ACCOUNT_LIST_SIZE)
        {
            TMS_DBG_INFO(("TMS ACCOUNT LIMIT EXCEEDED !!!!!!"));
            f_tms_max_account = TMS_MAX_ACCOUNT_LIST_SIZE;
        }
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }
    else
    {
       pool_size = TMS_DEFAULT_MEM_POOL_SIZE;
       pool_flags = TMS_DEFAULT_MEM_POOL_FLAGS;
       sprintf(pool_name,"%s", TMS_DEFAULT_MEM_POOL_NAME );
       TMS_DBG_ERROR(("SYSTEMCONFIG_OpenFile() Failed to open Tms.cfg: \
    				  Errno %d ", sys_status));
    }
    TMS_DBG_FN_EXIT("TMSReadConfigurationFile");

	return sys_status;

}


static SYSTEM_STATUS TMSCreateMemoryPoolAndContext(void)
{
    SYSTEM_STATUS   retStatus = TMS_STATUS_OK;
    SYSTEM_STATUS   sys_status = SYSTEMCONFIG_STATUS_OK;
    uint32_t    pool_size = 0;
    uint32_t    pool_flags = 0;
    uint32_t    pool_name_len = 64;
    char        pool_name[64] = {0};


    TMS_DBG_FN_ENTRY("TMSCreateMemoryPoolAndContext");
    sys_status = MEMMAN_API_Init();
    if( sys_status == MEMMAN_API_STATUS_OK )
    {
        /* Get the mem configuration values from Tms.cfg */
		sys_status = TMSReadConfigurationFile(&pool_size, &pool_flags , &pool_name_len, (char *)pool_name);

		if(sys_status != SYSTEMCONFIG_STATUS_OK )
		{
            TMS_DBG_ERROR(("TMSReadConfigurationFile: Failed retvalue[%d] initializing with default values",retStatus));
		}

        TMS_DBG_INFO(("TMS_MEM_POOL_SIZE : %d ", pool_size));
        TMS_DBG_INFO(("TMS_MEM_POOL_FLAGS : %d ", pool_flags));
        TMS_DBG_INFO(("TMS_MEM_POOL_NAME : %s ", pool_name));
        /* Configuration are read from cfg, now create the context */
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolCreateP(&f_tms_hndl.tms_memoryPool,
                                 pool_name, pool_flags, NULL, pool_size,
                                 (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U)))
        {
            TMS_DBG_ERROR(("Error in MEMMAN_API_MemoryPoolCreateP()"));
            retStatus = TMS_STATUS_NOT_OK;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_tms_hndl.tms_context,
                 TMSAllocStaticP, TMSFreeStaticP, NULL, NULL))
        {
            TMS_DBG_ERROR(("Error in SYSTEMUTIL_CTX_ContextCreate"));
            retStatus = TMS_STATUS_NOT_OK;
        }
        else
        {
            sys_status = SYSTEMITC_API_Init();
            if( sys_status != SYSTEMITC_OK )
            {
                TMS_DBG_ERROR(("SYSTEMITC_API_Init: Failed retvalue[%d]",
                               sys_status));
                retStatus = TMS_STATUS_NOT_OK;
            }
            else
            {
                /* Create message queue and thread context */
                sys_status = SYSTEMITC_API_CreateEventQueue(&f_tms_hndl.msgq_hndl);
                if( sys_status != SYSTEMITC_OK )
                {
                    TMS_DBG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed retvalue[%d]",
                    sys_status));
                    retStatus = TMS_STATUS_NOT_OK;
                }
                else
                {
                    sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile( &f_tms_hndl.thread,
                    TMS_CFG_FILE_NAME, TMS_CONTEXT_THREAD_NAME );

                    if (SYSTEMUTIL_STATUS_OK != sys_status)
                    {
                        TMS_DBG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile: \
                                      Failed retvalue[%d]", sys_status));

                        /* set default value */
                        f_tms_hndl.thread.stacksize = TMS_CONTEXT_STACK_SIZE;
                        f_tms_hndl.thread.prio      = TMS_CONTEXT_PRIORITY;
                    }
                    TMS_DBG_INFO(("SYSTEMUTIL_THR_SetStack: stacksize[%d] priority[%d]",
                                  f_tms_hndl.thread.stacksize,f_tms_hndl.thread.prio ));
                    sys_status = SYSTEMUTIL_THR_Create(&f_tms_hndl.thread,
                                                        TMS_CONTEXT_THREAD_NAME, TMSThread, NULL, NULL);
                    if (SYSTEMUTIL_STATUS_OK != sys_status)
                    {
                        TMS_DBG_ERROR(("SYSTEMUTIL_THR_Create: Failed retvalue[%d]",
                                       sys_status));
                        retStatus = TMS_STATUS_NOT_OK;
                    }
                    else
                    {
                        retStatus = TMS_STATUS_OK;
                    }
                }
            }
        }
    }
    else
    {
        TMS_DBG_ERROR(("MEMMAN_API_Init() Failed : Errno %d ", sys_status));
        retStatus = TMS_STATUS_NOT_OK;
    }

    TMS_DBG_FN_EXIT(retStatus);

    return retStatus;
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* TMSAllocStaticP(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(f_tms_hndl.tms_memoryPool, size);
}

/** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
static SYSTEM_STATUS TMSFreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_tms_hndl.tms_memoryPool, ptr);
}


static void *TMSThread(void *pdata)
{
    bool isActive = true;
    SYSTEM_STATUS status = SYSTEMITC_OK;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event = 0;
    size_t pl_size = 0;
#else
    uint32_t event = 0;
    uint32_t pl_size = 0;
#endif

    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE]={0};
    uint32_t ret_val = 0;

    TMS_DBG_FN_ENTRY("TMSThread");

    while(isActive)
    {
        TMS_DBG_INFO(("TMSThread: Waiting for message"));

        status = SYSTEMITC_API_PendEvent(&f_tms_hndl.msgq_hndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            TMS_DBG_ERROR(("SYSTEMITC_API_PendEvent return error : %d ", status));
            continue;
        }
        TMS_DBG_INFO(("TMSThread: Got message"));
        pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        status = SYSTEMITC_API_ReadEvent(&f_tms_hndl.msgq_hndl, &event,
                                         (uint8_t *)pl, &pl_size);
        if (status != SYSTEMITC_OK)
        {
            TMS_DBG_ERROR(("TMSThread: ReadEvent Failed, Error : %d", status));
            continue;
        }
        switch(f_tms_state)
        {
            case TMS_STATE_INIT:
                TMSInitStateHandler(event,(uint8_t *)pl);
            break;

            case TMS_STATE_RUNNING:
                TMSRunningStateHandler(event,(uint8_t *)pl);
            break;
        }
    }
    SYSTEMUTIL_THR_Exit((void *)&ret_val);
    TMS_DBG_FN_EXIT(0);
    return;
}

static SYSTEM_STATUS TMSRunningStateHandler(uint32_t event, void * payload)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    ULONG cb_handle = 0;
    NU_IP_STATUS nu_ip_status = NU_IP_STATUS_UNKNOWN;
    TMS_MESSAGE * message = (TMS_MESSAGE *) payload;
    IP_VERSION version=0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};
    UBYTE url_string[TMS_URL_MAX_LEN] = {0,};

    nu_ip_status = (NU_IP_STATUS) message->prv_data;

    TMS_DBG_FN_ENTRY("TMSRunningStateHandler");

    if(event == TMS_EVENT_NW_UPDATE)
    {
        switch(nu_ip_status)
        {
            case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            case NU_IP_EV_IPADDR_NEW_IP:
            {
                char ip_address_string[IPV4_ADDRESS_STRING_LENGTH] = {0};

                status = ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version);

                if(status != SYSTEM_STATUS_NOT_OK)
                {
                    sprintf((char *)ip_address_string, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);

                    if (strcmp((char*)f_last_ip_address_string, (const char*)ip_address_string) != 0)
                    {
                        memset(f_last_ip_address_string,0,IPV4_ADDRESS_STRING_LENGTH);
                        strncpy(f_last_ip_address_string,ip_address_string,IPV4_ADDRESS_STRING_LENGTH);
                        TMS_DBG_INFO(("NEW IP ADDRESS [%s]",f_last_ip_address_string));

                        /*Configure IPADDRESS in XMPP Server*/

                        status = NSM_UpdateXMPPDomainInfo(f_last_ip_address_string);
                        if (status != SYSTEM_STATUS_OK )
                        {
                            TMS_DBG_ERROR(("NSM_UpdateXMPPUpdateDomain: Failed retvalue[%d]", status));
                        }
                        else
                        {
                            TMSInitializeLoginList();
                            status = TMSGenerateLoginIdPassword();
                        }
                        /* IP Has been obtained or IP renew happened, Call RNC API's to update  */
                        RNC_XMPP_ADPT_HandleIPUpdate();
                        (void)snprintf((char*)url_string, TMS_URL_MAX_LEN, "http://%s:%d?hostId=%d",(char*)ip_address_string, (uint32_t)TMSGetVWSPortno(),(uint16_t)f_tms_host_id);
                        RNC_CFG_SetOnDemandServerURLChar(url_string);
                        RNC_CFG_SetCpeIdStr(TMS_DEFAULT_STD_ID);
                        RNC_CFG_SetODSCommunicationTimeOut(RNC_UTILS_GetConnectionTimeOut(TMS_DEFAULT_COMMUNICATION_TIMEOUT));
                    }
                }
                ret_status	= status;
            }
            break;

            default :
                TMS_DBG_WARN(("TMSRunningStateHandler: Unhandled nu_ip_status [%d]", nu_ip_status));
                break;
        }
    }
    else
    {
        TMS_DBG_WARN(("TMSRunningStateHandler: Unhandled Event[%d] in this state, status:[%d]", event,status));
    }
    TMS_DBG_FN_EXIT(ret_status);

    return ret_status;
}

static void TMSOnlineUserListResponseCallback(XCL_ONLINE_USER_LIST *list)
{
    USHORT list_index = 0;
    USHORT callback_list_index = 0;

    TMS_DBG_FN_ENTRY("TMSOnlineUserListResponseCallback");

    if(list != NULL)
    {
        TMS_DBG_INFO(("list->size[%d],f_tms_max_account[%d]",list->size,f_tms_max_account));

        for( list_index = 0; list_index < f_tms_max_account; list_index++)
        {
            for( callback_list_index = 0; callback_list_index < list->size; callback_list_index++)
            {
                if(strcmp(f_tms_login_list[list_index].login_id, list->login_id[callback_list_index]) == 0)
                {
                    f_tms_login_list[list_index].client_status = TMS_ACCOUNT_STATUS_ACTIVE;
                    TMS_DBG_INFO(("TMS_ACCOUNT_STATUS_ACTIVE for login id[%s] ",f_tms_login_list[list_index].login_id));
                    break;
                }
                else
                {
                    f_tms_login_list[list_index].client_status = TMS_ACCOUNT_STATUS_NOT_ACTIVE;
                    TMS_DBG_INFO(("TMS_ACCOUNT_STATUS_NOT_ACTIVE for login id[%s] ",f_tms_login_list[list_index].login_id));
                }
            }
        }
    }

    OSSemPost(f_online_user_list_sem);

    TMS_DBG_INFO(("OSSemPost::f_online_user_list_sem Done"));
    TMS_DBG_FN_EXIT("TMSOnlineUserListResponseCallback");
}

static SYSTEM_STATUS TMSInitStateHandler(uint32_t event, void * payload)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    ULONG cb_handle = 0;

    TMS_DBG_FN_ENTRY("TMSInitStateHandler");
    payload = payload; /*pclint*/
    switch(event)
    {
        case TMS_EVENT_INIT:
            /*Register for Network callback */
            status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, (NU_IP_STATUS_CB)TMSNetworkCB, &cb_handle);
            if (status != SYSTEM_STATUS_OK)
            {
                TMS_DBG_INFO(("Registering for Network callback failed"));
            }
            else
            {
                RNC_XMPP_ADPT_RegisterOnlineUserListResponseListener(TMSOnlineUserListResponseCallback);
                f_online_user_list_sem   = OSSemCreate(0);
                f_tms_state = TMS_STATE_RUNNING;
            }
            ret_status = SYSTEM_STATUS_OK;
        break;

        default :
            TMS_DBG_WARN(("TMSInitStateHandler: Unhandled Event[%d] in this state, status:[%d]", event,status));
        break;
    }
    TMS_DBG_FN_EXIT(ret_status);

    return ret_status;
}

STATUS TMSNetworkCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_OK;
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t ip_event = TMS_EVENT_UNDEF;
#else
    UPNP_MGR_EVENT ip_event = TMS_EVENT_UNDEF;
#endif
    TMS_MESSAGE message ={0};

    TMS_DBG_FN_ENTRY("TMSNetworkCB");
    TMS_DBG_INFO(("Received Network callback message"));
    interface_type = interface_type; /*pclint*/
    ip_event = TMS_EVENT_NW_UPDATE;
    switch(new_status)
    {
        case NU_IP_EV_IPADDR_NEW_IP:
            TMS_DBG_INFO(("IP ACQUIRED"));
            message.prv_data = NU_IP_EV_IPADDR_NEW_IP;
        break;

        case NU_IP_EV_CARRIER_LOST:
            TMS_DBG_INFO(("IP connection lost"));
            message.prv_data = NU_IP_EV_CARRIER_LOST;
        break;

        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            TMS_DBG_INFO(("Static IP"));
           message.prv_data = NU_IP_EV_IPADDR_NEW_STATIC_IP;
        break;

        default:
            /*do nothing*/
            TMS_DBG_WARN(("TMSNetworkCB: Unhandled message[%d]", new_status));
            message.prv_data = NU_IP_STATUS_UNKNOWN;
        break;

    }

    if ((message.prv_data == NU_IP_EV_IPADDR_NEW_IP)||
		(message.prv_data == NU_IP_EV_IPADDR_NEW_STATIC_IP))
    {
        status = SYSTEMITC_API_PostEvent( &f_tms_hndl.msgq_hndl, ip_event,
                                         &message,sizeof(TMS_MESSAGE));

        if (status != SYSTEMITC_OK)
        {
            TMS_DBG_ERROR(("SYSTEMITC_API_PostEvent return Error : %d", status));
            ret_status = TMS_STATUS_NOT_OK;
        }
    }

    TMS_DBG_FN_EXIT(ret_status);

    return ret_status;

}

void TMS_GetHostId(uint16_t * tms_host_id)
{
    TMS_DBG_FN_ENTRY("TMS_GetHostId");

    *tms_host_id = f_tms_host_id;
}

SYSTEM_STATUS TMS_CreateAccount(TMS_CLIENT_DEVICE_TYPE Device_type, TMS_CLIENT_ACCOUNT_INFO * client_account)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS status    = SYSTEM_STATUS_OK;
    UBYTE err;

    TMS_DBG_FN_ENTRY("TMS_CreateAccount");
    if(client_account != NULL)
    {
        /*GET FROM FREE SLOT*/
        status = TMSCreateandAssignAccount(Device_type,client_account);

        /*RELEASE INACTIVE USER ACCOUNT AND PROVIDE TO NEW USER*/
        if(status == TMS_STATUS_USER_MAX_ACCOUNT_REACHED)
        {
            if (!SYSTEM_STATUS_IS_OK(status = GetAllUserAccountDetails()))
            {
                TMS_DBG_ERROR(("GetAllUserAccountDetails: Failed retvalue[%d]", status));
                status = TMS_STATUS_NOT_OK;
            }
            else
            {
                OSSemPend(f_online_user_list_sem, TMS_ONLINE_USER_LIST_SEM_TIME_OUT, &err);

                if(!SYSTEM_STATUS_IS_OK(status = TMSDeleteAllInactiveUserAccount()))
                {
                    TMS_DBG_ERROR(("TMSDeleteAllInactiveUserAccount: Failed retvalue[%d]", status));
                }
                else
                {
                    status = TMSCreateandAssignAccount(Device_type,client_account);
                }
            }
        }

        if(status == TMS_STATUS_USER_MAX_ACCOUNT_REACHED)
        {
            TMS_DBG_INFO(("TMS_CreateAccount: MAX ACCOUNT REACHED retvalue[%d]", status));
            ret_status = TMS_STATUS_USER_LIMIT_REACHED;
        }
        else
        {
            ret_status = status;
        }
    }
    else
    {
        ret_status = TMS_STATUS_PARAMETER_NOT_INITIALIZED;
    }
    TMS_DBG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS GetAllUserAccountDetails(void)
{
    SYSTEM_STATUS status    = TMS_STATUS_NOT_OK;

    TMS_DBG_FN_ENTRY("GetAllUserAccountDetails");

    if(RNC_MSG_STATUS_OK == RNC_XMPP_ADPT_RequestOnlineUserList())
    {
        status = TMS_STATUS_OK;
    }

    TMS_DBG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS TMSDeleteAllInactiveUserAccount(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_OK;
    XMPP_ACCOUNT_INFO xmpp_account = {0};
    int i = 0;

    TMS_DBG_FN_ENTRY("TMSDeleteAllInactiveUserAccount");
    for ( i = 0; i < f_tms_max_account; i++)
    {
        if(f_tms_login_list[i].client_status == TMS_ACCOUNT_STATUS_NOT_ACTIVE)
        {
            strncpy(xmpp_account.jabber_id, f_tms_login_list[i].login_id,MAX_XMPP_CREDEITIAL_LENGTH);
            strncpy(xmpp_account.password, f_tms_login_list[i].password,MAX_XMPP_CREDEITIAL_LENGTH);

            TMS_DBG_INFO(("Deleting: account id [%s]", xmpp_account.jabber_id));

            status = NSM_DeleteXMPPAccount(&xmpp_account);

            if (status != SYSTEM_STATUS_OK )
            {
                TMS_DBG_ERROR(("NSM_DeleteXMPPAccount: account id [%s]  Failed retvalue[%d]", xmpp_account.jabber_id, status));
            }
            memset(f_tms_login_list[i].login_id,0,TMS_LOGIN_NAME_MAX_SIZE);
            memset(f_tms_login_list[i].password,0,TMS_PASSWORD_MAX_SIZE);
            f_tms_login_list[i].client_status = TMS_ACCOUNT_STATUS_NOT_ASSIGNED;
            f_tms_login_list[i].Device_type = DEVICE_TYPE_NONE;
            GetNewLoginIDandPassword(i);
        }
    }
    TMS_DBG_FN_EXIT(status);
    return status;
}

/*
 * Function used during debugging to list all the user account details
 *
 */
static SYSTEM_STATUS TMSDisplayUserAccountDetails(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_OK;
    int i = 0;

    TMS_DBG_FN_ENTRY("TMSDisplayUserAccountDetails");

    TMS_DBG_INFO(("USER ACCOUNT DETAILS"));
    TMS_DBG_INFO(("====================="));

    for ( i = 0; i < f_tms_max_account; i++)
    {
        TMS_DBG_INFO(("[%d] Loginid[%s] Password[%s] status[%d]",i,
                      f_tms_login_list[i].login_id,f_tms_login_list[i].password
                      , f_tms_login_list[i].client_status));
    }
    TMS_DBG_INFO(("========END of LIST===="));
    TMS_DBG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS TMSCreateandAssignAccount(TMS_CLIENT_DEVICE_TYPE Device_type, TMS_CLIENT_ACCOUNT_INFO * client_account)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS status    = SYSTEM_STATUS_OK;
    XMPP_ACCOUNT_INFO xmpp_account = {0};
    unsigned char dup_login_id[TMS_LOGIN_NAME_MAX_SIZE] = {0},full_jid[TMS_LOGIN_NAME_MAX_SIZE] = {0};
    char *strdelim = "@", *strparse = NULL;
    unsigned char is_account_created = false;
    int i = 0;


    TMS_DBG_FN_ENTRY("TMSCreateandAssignAccount");

    /*GET FROM FREE SLOT*/
    for ( i = 0; i < f_tms_max_account; i++)
    {
        if(f_tms_login_list[i].client_status == TMS_ACCOUNT_STATUS_NOT_ASSIGNED)
        {
            strncpy(xmpp_account.jabber_id, f_tms_login_list[i].login_id,MAX_XMPP_CREDEITIAL_LENGTH);
            strncpy(xmpp_account.password, f_tms_login_list[i].password,MAX_XMPP_CREDEITIAL_LENGTH);
            if(Device_type == DEVICE_TYPE_STB)
            {
                f_tms_host_id = TMS_INVALID_HOST_ID;
            }
            status = NSM_CreateXMPPAccount(&xmpp_account,Device_type);
            if (status != SYSTEM_STATUS_OK )
            {
                TMS_DBG_ERROR(("TMSCreateandAssignAccount: Failed retvalue[%d]", status));
                break;
            }
            /* Create a full JID and return the same here to the caller */
            memset(full_jid, 0x00, sizeof(full_jid));
            strncpy(dup_login_id, f_tms_login_list[i].login_id, TMS_LOGIN_NAME_MAX_SIZE);
            strparse = strtok(dup_login_id, strdelim);
            if(strparse != NULL)
            {
                snprintf(full_jid, TMS_LOGIN_NAME_MAX_SIZE, "%s/%s",f_tms_login_list[i].login_id, strparse);
            }
            else
            {
                snprintf(full_jid, TMS_LOGIN_NAME_MAX_SIZE, "%s/%s",f_tms_login_list[i].login_id, TMS_DEFAULT_JID_PART);
            }
            TMS_DBG_INFO(("TMSCreateandAssignAccount: Full JID[%s]", full_jid));

            strncpy(client_account->login_id, full_jid, TMS_LOGIN_NAME_MAX_SIZE);
            strncpy(client_account->password,f_tms_login_list[i].password,TMS_PASSWORD_MAX_SIZE);
            f_tms_login_list[i].client_status = TMS_ACCOUNT_STATUS_ACTIVE;
            f_tms_login_list[i].Device_type = Device_type;
            is_account_created =  true;
            status = SYSTEM_STATUS_OK;
            break;
        }
    }

    if(status == SYSTEM_STATUS_OK && is_account_created == false)
    {
        ret_status = TMS_STATUS_USER_MAX_ACCOUNT_REACHED;
    }
    else
    {
        ret_status = status;
    }
    TMS_DBG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS TMSGenerateLoginIdPassword(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_OK;
    int i = 0;

    TMS_DBG_FN_ENTRY("TMSGenerateLoginIdPassword");

    for ( i = 0; i < f_tms_max_account; i++)
    {
        GetNewLoginIDandPassword(i);
    }
	/* RNC uses this random number hostid as a secret key during ott registration,
	 * TMS understands the client is local rnc and provides master credentials
	 */
    f_tms_host_id = (rand() % TMS_MAX_HOST_ID_RANGE);
    TMS_DBG_FN_EXIT(status);
    return status;
}

void GetNewLoginIDandPassword(uint8_t slot_no)
{
    TMS_DBG_FN_ENTRY("GetNewLoginIDandPassword");
    uint32_t number = slot_no+1;
    snprintf(f_tms_login_list[slot_no].login_id,TMS_LOGIN_NAME_MAX_SIZE,"ns_user%d@%s",number,f_last_ip_address_string);
    number = (rand() % 100000) + slot_no;
    snprintf(f_tms_login_list[slot_no].password,TMS_PASSWORD_MAX_SIZE,"%d",number);
    TMS_DBG_FN_EXIT("GetNewLoginIDandPassword");

}

static void TMSInitializeLoginList(void)
{
    int i = 0;

    TMS_DBG_FN_ENTRY("TMSInitializeLoginList");
    for ( i = 0; i < f_tms_max_account; i++)
    {
        memset(f_tms_login_list[i].login_id,0,TMS_LOGIN_NAME_MAX_SIZE);
        memset(f_tms_login_list[i].password,0,TMS_PASSWORD_MAX_SIZE);
        f_tms_login_list[i].client_status = TMS_ACCOUNT_STATUS_NOT_ASSIGNED;
        f_tms_login_list[i].Device_type = DEVICE_TYPE_NONE;
    }
    f_tms_host_id = TMS_INVALID_HOST_ID;
    TMS_DBG_FN_EXIT("TMSInitializeLoginList");
}

static uint32_t TMSGetVWSPortno()
{
    SYSTEM_STATUS        sys_status  = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE  cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t             portno = TMS_DEFAULT_VWS_PORT_NO; /* Intialize with the default port number in case reading from config file fails */

    TMS_DBG_FN_ENTRY("TMSGetVWSPortno");

    sys_status  = SYSTEMCONFIG_OpenFile( VWS_CFG_FILE_NAME, &cfg_file_handle );
    if(sys_status  == SYSTEMCONFIG_STATUS_OK )
    {
       sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                          "vwsc_tms_server_configuration",
                                          "tms_server_portnum",
                                          &portno );
       if(sys_status != SYSTEMCONFIG_STATUS_OK )
       {
    	   TMS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get \
    					  tms_server_portnum : Errno %d ", sys_status));
       }
       (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }
    else
    {
       TMS_DBG_ERROR(("SYSTEMCONFIG_OpenFile() Failed to open %s, Errno %x ", VWS_CFG_FILE_NAME, sys_status));
    }
    TMS_DBG_INFO(("TMSGetVWSPortno : %d",portno));
    TMS_DBG_FN_EXIT("TMSGetVWSPortno");
    return portno;
}


/*Below code is for test purpose only. This will be enabled when we build code from pccompile for unit test*/
#ifdef BUILD_UNIT_TEST
SYSTEM_STATUS Test_InitStateHandler(uint32_t event, void * pl)
{
    return TMSInitStateHandler(event,(uint8_t *)pl);
}

SYSTEM_STATUS Test_RunningStateHandler(uint32_t event, void * pl)
{
    return TMSRunningStateHandler(event,(uint8_t *)pl);
}
#endif

