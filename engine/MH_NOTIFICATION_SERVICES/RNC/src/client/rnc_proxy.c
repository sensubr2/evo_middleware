/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include "rnc_proxy.h"
#include "rnc_msg.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_mt.h"
#include "rnc_utils.h"
#include "rnc_msg_common.h"
#include "ssm_api_search.h"
#include "ssm_api_searchcriteria.h"
#include "systemutil_ctx.h"

#define RNC_CLNT_DIAG_SEGMENT_NAME    RNC_COMPONENT_NAME "_CLNT"

typedef struct RNC_IPC_CLIENT_TAG
{
    SYSTEM_STATUS last_ipc_status;
    RNC_SEM_t sem; /*refernce to a semaphore that is blocking the client (in RNC_MSG_Init()) during the IPC creation*/
    IPC_ConnectionHandle conn_handle;
    SSM_API_Search_Hdl search_handle;
    SSM_API_SearchCriteria_Hdl  search_criteria_handle;
    uint8_t ipc_address[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];
    IPC_ComponentVersion rnc_client_comp_Version; 
    bool is_enable;
}RNC_IPC_CLIENT;

typedef struct RNC_IPC_CLIENT_SEARCH_RESULT_TAG
{
    SSM_API_Search_NResults results_num;
    SSM_API_Search_Hdl search_handle;
}RNC_IPC_CLIENT_SEARCH_RESULT;

RNC_IPC_CLIENT *this = NULL;

static SYSTEMUTIL_CTX_Context    context;
static SYSTEMUTIL_CTX_Context* pContext = NULL;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static RNC_MSG_STAT RNC_IPC_CLIENT_Init(void);
static RNC_MSG_STAT RNC_IPC_CLIENT_Term(void);
static RNC_MSG_STAT RNC_IPC_CLIENT_CheckEnable(void);
static void RNC_IPC_CLIENT_SearchResultsCb (SSM_API_Search_Hdl searchHdl,SSM_API_Search_NResults nResults);
static void RNC_IPC_CLIENT_MtSearchCb(void *data,size_t dataLen);
static SYSTEM_STATUS RNC_IPC_CLIENT_Listener(IPC_MessageId msgId,
                                            const uint8_t *message,
                                            uint16_t messageLen);
static void RNC_IPC_CLIENT_MtInterfaceCb(void *data,size_t dataLen);                                        

static void RNC_IPC_CLIENT_ReturnRegisterEventListener(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_EVENT_LISTENER_CB(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnUnregisterEventListener(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnGetBodySize(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnCopyBodyToBuf(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnGetMessageId(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnFreeHandle(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnRetrieveOldestMessage(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnGetNumMessagesBy(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnGetMessageReadStatus(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnSetMessageReadStatus(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnRetrieveMessagesBy(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnGetMessageInitiation(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnRegisterForwarder(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnUnregisterForwarder(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_ReturnAddForwardedMessage(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_FORWARDER_CB(uint8_t* message, uint16_t message_size);
static void RNC_IPC_CLIENT_Return_CreateTMSMessage(uint8_t* message, uint16_t message_size);

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
static RNC_MSG_STAT RNC_IPC_CLIENT_Init(void)
{

    static RNC_IPC_CLIENT ipc_client;
    SYSTEM_STATUS status  = RNC_MSG_STATUS_OK;
    SYSTEM_STATUS ssm_dummy_status  = SSM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_Init");
    
    this = (RNC_IPC_CLIENT*)&ipc_client;
    this->search_criteria_handle = (SSM_API_SearchCriteria_Hdl)0;
    this->conn_handle = 0u;
    this->is_enable = true;

    /*Check RNC Enable*/
    status = RNC_IPC_CLIENT_CheckEnable(); E_AB(status);

    if( this->is_enable )
    {
        if( RNC_MT_IsFirstInit() )
        {
            pContext = &context;
            status = RNC_UTILS_CreateMtContext( "RNC_CLIENT", pContext ); E_AB(status);
        }

        status = RNC_UTILS_CreateSem(&(this->sem)); E(status);

        /*Initialize the IPC Task*/
        status = RNC_MT_Init( pContext ); E_AB(status);

        /*Initialized the IPC client interface*/
        status = IPC_CLIENT_Init(); E_AB(status);
        
        /* Init the SSM from the side of the client */
        status = SSM_API_Init(); E_AB(status);
        
        status = SSM_API_SearchCriteria_Create( &this->search_criteria_handle ); E_AB(status);

        status = SSM_API_SearchCriteria_SetComponentName( this->search_criteria_handle,
                                                        (uint8_t*)RNC_COMPONENT_NAME ); E_AB(status);

        status = SSM_API_Search_Create( &this->search_handle,
                                        this->search_criteria_handle,
                                        RNC_IPC_CLIENT_SearchResultsCb ); E_AB(status);    

        /*Block the client until we manage to initialized the IPC client*/
        (void)RNC_UTILS_LockSem( &(this->sem) );
    }
    
E_EXIT:
    LOG_F_ENDED(status);
    if( this->is_enable )
    {
        if (RNC_UTILS_IsAllocSem(&this->sem))
        {
            (void)RNC_UTILS_DestroySem(&(this->sem));
        }
        if (!IS_OK(status))
        {
            ssm_dummy_status = SSM_API_SearchCriteria_Delete(this->search_criteria_handle);
            this->search_criteria_handle = (SSM_API_SearchCriteria_Hdl)0;
        }
        else
        {
            if(!IS_OK(this->last_ipc_status))
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("Current IPC status:0x%x!", this->last_ipc_status));
                status = RNC_MSG_STATUS_FAILURE;
            }
        }
        /* MSCQ1829607: RNC breaks STB startup if it cannot find PANORAMA_DB */
        if( !IS_OK(status) )
        {
            status = RNC_MSG_STATUS_NOT_SUPPORTED;
            RNC_UTILS_SetZombie( true );
            LOG_F_ENDED(status);
        }
        /* === */
    }
    return status;
}

/*=========================================================================*/
static RNC_MSG_STAT RNC_IPC_CLIENT_Term(void)
{
    SYSTEM_STATUS status = RNC_MSG_STATUS_OK;
    SYSTEM_STATUS check_status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_Term");
    
    if( this->is_enable /* && (!RNC_UTILS_IsZombie()) */ )
    {
        /*Close the connection*/
        status |= SSM_API_Term();
        if( this->conn_handle )
        {
            status |= IPC_CLIENT_Close( this->conn_handle );
            this->conn_handle = 0;
        }
        status |= IPC_CLIENT_Term();

        check_status = RNC_MT_Term();
        if( NULL != pContext )
        {
            status |= RNC_UTILS_DestroyMtContext( &context );
            pContext = NULL;
        }
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("finished successfully. Good bye!"));


    /*Clear the main object*/
    memset(this,0,sizeof(*this));
    
    /*Delete the reference*/
    this = (RNC_IPC_CLIENT *)NULL;
    
/*E_EXIT:*/
    return ( status | check_status );
}

/*=========================================================================*/
static RNC_MSG_STAT RNC_IPC_CLIENT_CheckEnable(void)
{
    SYSTEM_STATUS        status = RNC_MSG_STATUS_OK;

    /* before DIAG!!! */
    this->is_enable = ( 0u != RNC_UTILS_RncEnable() );
    return status;
}

/*=========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_Control (bool activate)
{
    static int interface_status = 0;
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    bool is_enable = true;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_Control");
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Remote client %s, %d",( true == activate )?"Init":"Terminate",interface_status));
    if( true == activate )
    {
        interface_status++;
        if( 1 == interface_status )
        {
            status = RNC_IPC_CLIENT_Init();
        }
        is_enable = this->is_enable;
    }
    else
    {
        if( 0 == interface_status )
        {
            status = RNC_MSG_STATUS_FAILURE;
        }
        else
        {
            is_enable = this->is_enable;
            interface_status--;
            if( 0 == interface_status )
            {
                status = RNC_IPC_CLIENT_Term();
            }
        }
    }
    if( IS_OK(status) )
    {
        status = ( is_enable && (!RNC_UTILS_IsZombie()) ) ? RNC_MSG_STATUS_OK : RNC_MSG_STATUS_NOT_SUPPORTED;
    }

/* E_EXIT: */
    LOG_F_ENDED(status);
    return status;
}

/* ===================   Callbacks Implementation  =======================  */
static void RNC_IPC_CLIENT_SearchResultsCb (SSM_API_Search_Hdl searchHdl,SSM_API_Search_NResults nResults)
{
    RNC_IPC_CLIENT_SEARCH_RESULT search_results;
    SYSTEM_STATUS status = RNC_MSG_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_SearchResultsCb");
    
    search_results.search_handle = searchHdl;
    search_results.results_num = nResults;
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Resultes:%d, handle:%d", nResults,searchHdl));

    status = RNC_MT_CallByVal(RNC_IPC_CLIENT_MtSearchCb,&search_results,sizeof(search_results));
    
    RNC_DIAG_ASSERT_STAT_IS_OK(status);
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_MtSearchCb(void *data,size_t dataLen)
{
    RNC_IPC_CLIENT_SEARCH_RESULT *search_results = (RNC_IPC_CLIENT_SEARCH_RESULT*)data;
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_API_ComponentRecord_Hdl    record_handle = 0u;
    SYSTEM_STATUS ssm_dummy_status  = SSM_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_MtSearchCb");
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Resultes:%d, search_handle:%d, this->search_handle:%d",
                search_results->results_num, search_results->search_handle, this->search_handle));

    E_CND( (search_results->search_handle == this->search_handle) &&
            (search_results->results_num >= 1U) );
    
    status = SSM_API_Search_GetResult(this->search_handle, 0u, &record_handle);
    E(status);

    status = SSM_API_ComponentRecord_GetIpcAddress(record_handle, this->ipc_address);
    E(status);
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("IpcAddress:\"%s\"", this->ipc_address));
    /*Open the IPC*/
    this->conn_handle = 0u;
    status = IPC_CLIENT_Open( this->ipc_address, (uint8_t*)RNC_IPC_INTERFACE_NAME, RNC_IPC_CLIENT_VERSION,
                            (IPC_CLIENT_Listener)RNC_IPC_CLIENT_Listener,
                            &this->conn_handle,
                            (IPC_ComponentVersion*)&this->rnc_client_comp_Version );
    E(status);
   
E_EXIT:
    this->last_ipc_status = status;
    ssm_dummy_status = SSM_API_Search_Delete(this->search_handle);
    ssm_dummy_status = SSM_API_SearchCriteria_Delete(this->search_criteria_handle);
    /*Free the client*/
    (void)RNC_UTILS_UnlockSem(&(this->sem));
}

/*===========================================================================*/
static SYSTEM_STATUS RNC_IPC_CLIENT_Listener(IPC_MessageId msgId,
                                            const uint8_t *message,
                                            uint16_t messageLen)
{
    unsigned long    function_call;
    uint8_t *new_message;
    SYSTEM_STATUS status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_IPC_SERVER_InterfaceListener");
    
    /*Currently we support only one interface*/
    E_CND(msgId == RNC_IPC_MSG_IF_ID);

    (void)RNC_UTILS_4BytesToLong( message,(unsigned long*)&function_call );
    
/*lint -save -e960*/
    switch( function_call )
    {
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_CopyBodyToBuf):
        /* without break!!! */
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_RetrieveMessagesBy):
        new_message = RNC_UTILS_Alloc(messageLen+sizeof(uint16_t));
        memcpy(new_message, message, sizeof(uint32_t));
        RNC_UTILS_ShortTo2bytes(messageLen, &new_message[sizeof(uint32_t)]);
        memcpy(&new_message[sizeof(uint32_t)+sizeof(uint16_t)], &message[sizeof(uint32_t)], messageLen-sizeof(uint32_t));
        status = RNC_MT_CallByRef( (RNC_MT_CB)RNC_IPC_CLIENT_MtInterfaceCb, (const void*)new_message); E_AB(status);
        break;
    default:
        status = RNC_MT_CallByVal( (RNC_MT_CB)RNC_IPC_CLIENT_MtInterfaceCb, (const void*)message, messageLen );
        E_AB(status);
        break;
    }
/*lint -save +e960*/

E_EXIT:
    return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_MtInterfaceCb(void *data, size_t dataLen)
{
    unsigned long    function_call;
    uint8_t            *ipc_msg_buff_p = (uint8_t*)data;
    uint16_t        len;
    const size_t    FOUR = 4u; /* MISRA ... */
    
    DIAG_DECLARE_FUNCTION("RNC_IPC_SERVER_MtInterfaceCb");

    /*Parse the message and call the API*/
    ipc_msg_buff_p = ipc_msg_buff_p + RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&function_call);
    LOG_BG(("Returned from server! Procedure:%d", function_call));
    len = (uint16_t)(dataLen - FOUR);
    switch( function_call )
    {
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_RegisterEventListener):
        RNC_IPC_CLIENT_ReturnRegisterEventListener( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_EVENT_LISTENER_CB):
        RNC_IPC_CLIENT_EVENT_LISTENER_CB( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_UnregisterEventListener):
        RNC_IPC_CLIENT_ReturnUnregisterEventListener( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_GetBodySize):
        RNC_IPC_CLIENT_ReturnGetBodySize( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_CopyBodyToBuf):
        ipc_msg_buff_p = ipc_msg_buff_p + RNC_UTILS_2BytesToShort(ipc_msg_buff_p, (unsigned short*)&len);
        len = (uint16_t)(len - FOUR);
        RNC_IPC_CLIENT_ReturnCopyBodyToBuf( ipc_msg_buff_p, len );
        RNC_UTILS_CheckFreeSetNull( &data );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_GetMessageId):
        RNC_IPC_CLIENT_ReturnGetMessageId( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_FreeHandle):
        RNC_IPC_CLIENT_ReturnFreeHandle( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_RetrieveOldestMessage):
        RNC_IPC_CLIENT_ReturnRetrieveOldestMessage( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_GetNumMessagesBy):
        RNC_IPC_CLIENT_ReturnGetNumMessagesBy( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_GetMessageReadStatus):
        RNC_IPC_CLIENT_ReturnGetMessageReadStatus( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_SetMessageReadStatus):
        RNC_IPC_CLIENT_ReturnSetMessageReadStatus( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_RetrieveMessagesBy):
        ipc_msg_buff_p = ipc_msg_buff_p + RNC_UTILS_2BytesToShort(ipc_msg_buff_p, (unsigned short*)&len);
        len = (uint16_t)(len - FOUR);
        RNC_IPC_CLIENT_ReturnRetrieveMessagesBy( ipc_msg_buff_p, len );
        RNC_UTILS_CheckFreeSetNull( &data );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_GetMessageInitiation):
        RNC_IPC_CLIENT_ReturnGetMessageInitiation( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_RegisterForwarder):
        RNC_IPC_CLIENT_ReturnRegisterForwarder( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_UnregisterForwarder):
        RNC_IPC_CLIENT_ReturnUnregisterForwarder( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_AddForwardedMessage):
        RNC_IPC_CLIENT_ReturnAddForwardedMessage( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_FORWARDER_CB):
        RNC_IPC_CLIENT_FORWARDER_CB( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_CreateTMSMessage):
        RNC_IPC_CLIENT_Return_CreateTMSMessage( ipc_msg_buff_p, len );
        break;
    case RNC_IPC_GET_PROCEDURE_OUT_ID(RNC_MSG_FreeTMSMessage):
        DIAG_LOG_WARN(g_rnc_diag_handle,("RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_FreeTMSMessage is not used..."));
        break;

    default:
        DIAG_LOG_FATAL(g_rnc_diag_handle,("Unknown function call id:%u" ,function_call));
        break;
    }
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_RegisterEventListener (uint32_t function_id,
                                                    RNC_MSG_EVENT_LISTENER_CB cb,
                                                    uint32_t prv_data,
                                                    const RNC_MSG_EVENT_LISTENER_H *listener_h)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RegisterEventListener");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 3u ) + ( sizeof(void*) * 4u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_RegisterEventListener)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("Procedure:0x%x =>0x%x", RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_RegisterEventListener),*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("Semaphore:0x%x =>0x%x", sem,*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)function_id,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("function_id:0x%x =>0x%x", function_id,*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_PointerToBytes(cb,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("cb:0x%x =>0x%x", cb,(unsigned long)*(ipc_msg_buff_p-4)));
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)prv_data,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("prv_data:%d =>0x%x", prv_data,(unsigned long)*(ipc_msg_buff_p-4)));
    len = (uint16_t)RNC_UTILS_PointerToBytes(listener_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("listener_h:0x%x =>0x%x", listener_h,(unsigned long)*(ipc_msg_buff_p-4)));
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("ret_value:0x%x =>0x%x", ret_value,(unsigned long)*(ipc_msg_buff_p-4)));

    LOG_BG(("Send to client! conn:%d, length:%d", this->conn_handle,ipc_msg_size));
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);
   
    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    LOG_F_ENDED(ret_value);
    return ret_value;
}    

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t*        ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_UnregisterEventListener");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(void*) * 2u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/
    
    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_UnregisterEventListener)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)listener_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);
   
    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }
    
    return ret_value;
}    

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_GetBodySize (RNC_MSG_H msg_h, const uint32_t *body_size)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetBodySize");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(void*) * 3u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/
    
    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_GetBodySize)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(body_size,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);
   
    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }
    
    return ret_value;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_CopyBodyToBuf (RNC_MSG_H msg_h, const int *size ,const uint8_t *buffer)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_CopyBodyToBuf");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 3u ) + ( sizeof(void*) * 4u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/
    
    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_CopyBodyToBuf)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)*size,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(size,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes((void*)buffer,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);
   
    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }
    
    return ret_value;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_GetMessageId(RNC_MSG_H msg_h, const uint32_t *msg_id)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetMessageId");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(void*) * 3u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/
    
    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_GetMessageId)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(msg_id,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);
   
    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }
    
    return ret_value;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_FreeHandle(RNC_MSG_H msg_h)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_FreeHandle");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(void*) * 2u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_FreeHandle)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SERVER_RetrieveOldestMessage (TMS_MSG_TARGET_ID function_id, const RNC_MSG_H *msg_h)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t         *ipc_msg_buff;
    uint32_t        ipc_msg_size = 0u;
    uint32_t        len = 0u;
    uint8_t         *ipc_msg_buff_p;
    SYSTEM_STATUS   system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RetrieveOldestMessage");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(void*) * 3u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_RetrieveOldestMessage)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)function_id,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id,
                                            RNC_MSG_H *msg_list,
                                            uint32_t *num_msgs,
                                            uint32_t from)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RetrieveMessagesBy");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( sizeof(unsigned long) * 4u ) + ( sizeof(void*) * 4u ) );
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    LOG_BG(("Before call num_msgs_p:0x%08X, num_msgs:%d, msg_list_p:0x08X", num_msgs,*num_msgs,msg_list));
    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_RetrieveMessagesBy)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)function_id,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(msg_list,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)*num_msgs,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(num_msgs,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)from,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    LOG_BG(("Send to client! conn:%d, length:%d", this->conn_handle,ipc_msg_size));
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    LOG_BG(("AFTER num_msgs_p:0x%08X, num_msgs:%d, msg_list_p:0x08X", num_msgs,*num_msgs,msg_list));
    LOG_F_ENDED(ret_value);
    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t         *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t         *ipc_msg_buff_p;
    SYSTEM_STATUS   system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetNumMessagesBy");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( sizeof(unsigned long) * 2u ) + ( sizeof(void*) * 3u ) );
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_GetNumMessagesBy)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)function_id,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(num_msgs,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetMessageReadStatus(RNC_MSG_H msg_h, bool *read_status)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t         *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t         *ipc_msg_buff_p;
    SYSTEM_STATUS   system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetMessageReadStatus");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( sizeof(unsigned long) * 2u ) + ( sizeof(void*) * 3u ) );
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_GetMessageReadStatus)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(read_status,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_SetMessageReadStatus");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( sizeof(unsigned long) * 3u ) + ( sizeof(void*) * 2u ) );
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_SetMessageReadStatus)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)read_status,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    LOG_BG(("Send to client! conn:%d, length:%d", this->conn_handle,ipc_msg_size));
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    LOG_F_ENDED(ret_value);
    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_GetMessageInitiation(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t         *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t         *ipc_msg_buff_p;
    SYSTEM_STATUS   system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_GetMessageInitiation");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    ret_value = RNC_UTILS_CreateSem(&sem); E(ret_value);

    ipc_msg_buff = RNC_UTILS_Alloc( ( sizeof(unsigned long) * 2u ) + ( sizeof(void*) * 3u ) );
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_GetMessageInitiation)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)msg_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(date,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_RegisterForwarder(RNC_FORWARDER_CB cb,
                                            RNC_MSG_FORWARDER_H *listener_h)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t            *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_RegisterForwarder");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()) && RNC_UTILS_GetForwarderEnable(), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    (void)RNC_UTILS_CreateSem(&sem);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 3u ) + ( sizeof(void*) * 2u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_RegisterForwarder)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("Procedure:0x%x =>0x%x", RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_RegisterForwarder),*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("Semaphore:0x%x =>0x%x", sem,*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_PointerToBytes(cb,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("cb:0x%x =>0x%x", cb,(unsigned long)*(ipc_msg_buff_p-4)));
    len = (uint16_t)RNC_UTILS_PointerToBytes(listener_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("listener_h:0x%x =>0x%x", listener_h,(unsigned long)*(ipc_msg_buff_p-4)));
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("ret_value:0x%x =>0x%x", ret_value,(unsigned long)*(ipc_msg_buff_p-4)));

    LOG_BG(("Send to client! conn:%d, length:%d", this->conn_handle,ipc_msg_size));
    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    LOG_F_ENDED(ret_value);
    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t*        ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_UnregisterForwarder");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()) && RNC_UTILS_GetForwarderEnable(), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    (void)RNC_UTILS_CreateSem(&sem);

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(void*) * 2u ) );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_UnregisterForwarder)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(& sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)listener_h,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_AddForwardedMessage(char* msg)
{
    RNC_SEM_t sem = RNC_SEM_NULL;
    uint8_t*        ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint16_t        msg_len = 0u;
    uint8_t            *ipc_msg_buff_p;
    SYSTEM_STATUS    system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_AddForwardedMessage");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()) && RNC_UTILS_GetForwardRecipientEnable(), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);
    E_SET(NULL!=msg, ret_value, RNC_MSG_STATUS_FAILURE);

    (void)RNC_UTILS_CreateSem(&sem);

    msg_len = strlen( msg ) + 1u;

    ipc_msg_buff = RNC_UTILS_Alloc( ( 4u * 2u ) + ( sizeof(uint16_t) * 1u ) + ( sizeof(void*) * 1u ) + msg_len );
    E_CND(NULL != ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_AddForwardedMessage)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_ShortTo2bytes(msg_len,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = msg_len; memcpy( ipc_msg_buff_p, msg, msg_len );
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if( RNC_UTILS_IsAllocSem(&sem) )
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_CreateTMSMessage(uint32_t destinationDeviceId, TMS_MSG_TARGET_ID function_id,
                                            int size, uint8_t *payload, char **pp_message)
{
    RNC_SEM_t         sem = RNC_SEM_NULL;
    uint8_t         *ipc_msg_buff;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    uint16_t        payload_len = (uint16_t)size;
    uint8_t         *ipc_msg_buff_p;
    SYSTEM_STATUS   system_status = IPC_CLIENT_STATUS_OK;
    RNC_MSG_STAT    ret_value = RNC_MSG_STATUS_IPC_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SERVER_CreateTMSMessage");

    E_SET(NULL!=this, ret_value, RNC_MSG_STATUS_FAILURE);
    E_SET(this->is_enable && (!RNC_UTILS_IsZombie()), ret_value, RNC_MSG_STATUS_NOT_SUPPORTED);

    (void)RNC_UTILS_CreateSem(&sem);

    ipc_msg_buff = RNC_UTILS_Alloc( ( sizeof(unsigned long) * 3u ) + ( sizeof(uint16_t) * 1u ) + ( sizeof(void*) * 3u ) + payload_len  );
    E_CND(NULL!=ipc_msg_buff);
    ipc_msg_buff_p = ipc_msg_buff; /*pointer to the next free memory*/

    /*Pack the parameters*/
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)(RNC_IPC_GET_PROCEDURE_IN_ID(RNC_MSG_CreateTMSMessage)),ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&sem,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)destinationDeviceId,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_LongTo4bytes((unsigned long)function_id,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_ShortTo2bytes(payload_len,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(pp_message,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_PointerToBytes(&ret_value,ipc_msg_buff_p);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = payload_len; memcpy( ipc_msg_buff_p, payload, payload_len );
    ipc_msg_buff_p += len; ipc_msg_size += len;

    /*Send the call to server*/
    system_status = IPC_CLIENT_Send( this->conn_handle, RNC_IPC_MSG_IF_ID, ipc_msg_buff, ipc_msg_size );
    RNC_UTILS_CheckFreeSetNull( (void**)&ipc_msg_buff );
    E_AB(system_status);

    (void)RNC_UTILS_LockSem(&sem);

E_EXIT:
    if (RNC_UTILS_IsAllocSem(&sem))
    {
        (void)RNC_UTILS_DestroySem(&sem);
    }

    return ret_value;
}

RNC_MSG_STAT RNC_MSG_SERVER_FreeTMSMessage(char *message)
{
    /* Only if "far" client... */
    RNC_UTILS_CheckFreeSetNull( (void**)&message );
    return  RNC_MSG_STATUS_OK;
}

/* ===================   Returned API Implementation  =======================  */

static void RNC_IPC_CLIENT_ReturnRegisterEventListener(uint8_t* message, uint16_t message_size)
{
    uint8_t                        *ipc_msg_buff_p = message;
    RNC_SEM_t                     *sem;
    RNC_MSG_EVENT_LISTENER_H    *listener_h = NULL;
    RNC_MSG_EVENT_LISTENER_H    local_listener_h;
    RNC_MSG_STAT                *ret_value;
    RNC_MSG_STAT                local_ret_value = RNC_MSG_STATUS_LIST_FULL;
    uint32_t                    ipc_msg_size = 0u;
    uint32_t                    len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnRegisterEventListener");
    
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("Semaphore:0x%08X =>0x%08X", sem,*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_listener_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&listener_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);
    
    /*fill in the values*/
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *listener_h = local_listener_h;
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_EVENT_LISTENER_CB(uint8_t* message, uint16_t message_size)
{
    uint8_t                        *ipc_msg_buff_p = message;
    RNC_MSG_EVENT_LISTENER_CB    cb;
    uint32_t                    function_id;
    RNC_MSG_H                    msg_h;
    RNC_MSG_EVENT_TYPE            event_type;
    RNC_MSG_EVENT_PAYLOAD        event_payload;/*TODO: not supported for WP1229*/
    uint32_t                    prv_data;
    uint32_t                    ipc_msg_size = 0u;
    uint32_t                    len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_EVENT_LISTENER_CB");
    
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&cb);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&function_id);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&msg_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&event_type);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&prv_data);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);
    
    cb((TMS_MSG_TARGET_ID)function_id,msg_h,event_type,&event_payload,prv_data);

E_AB_EXIT_LABEL
       return;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_ReturnUnregisterEventListener(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_LIST_FULL;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnUnregisterEventListener");
    
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);
    
    /*fill in the values*/
    *ret_value = local_ret_value;
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}    

/*===========================================================================*/
static void RNC_IPC_CLIENT_ReturnGetBodySize(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t         *sem;
    uint32_t        *body_size = NULL;
    uint32_t        local_body_size;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnGetBodySize");
    
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_body_size);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&body_size);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);
    
    /*fill in the values*/
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *body_size = local_body_size;
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_ReturnCopyBodyToBuf(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t         *sem;
    uint32_t        *size;
    uint32_t        new_size;
    uint8_t            *buffer;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnCopyBodyToBuf");
    
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&new_size);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&size);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&buffer);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);
    
    /*fill in the values*/
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *size = new_size;
        memcpy(buffer,ipc_msg_buff_p,new_size);
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_ReturnGetMessageId(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t         *sem;
    uint32_t        *msg_id = NULL;
    uint32_t        local_msg_id;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnGetMessageId");
    
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_msg_id);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&msg_id);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);
    
    /*fill in the values*/
    LOG_BG((" After set msg_id_p:0x%x, msg_id:%d, ret_value:0x%x", msg_id,local_msg_id,local_ret_value));
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *msg_id = local_msg_id;
        LOG_BG((" After set msg_id:%d, ret_value:%d", *msg_id,*ret_value));
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_ReturnFreeHandle(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t * sem;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnFreeHandle");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    *ret_value = local_ret_value;
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

/*===========================================================================*/
static void RNC_IPC_CLIENT_ReturnRetrieveOldestMessage(uint8_t* message, uint16_t message_size)
{
    uint8_t         *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    uint32_t        *msg_h = NULL;
    uint32_t        local_msg_h;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint32_t        ipc_msg_size = 0u;
    uint32_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnRetrieveOldestMessage");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_msg_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&msg_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    LOG_BG((" After set msg_h_p:0x%x, msg_h:%d, ret_value:0x%x", msg_h,local_msg_h,local_ret_value));
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *msg_h = local_msg_h;
        LOG_BG((" After set msg_h:%d, ret_value:%d", *msg_h,*ret_value));
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnGetNumMessagesBy(uint8_t* message, uint16_t message_size)
{
    uint8_t         *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    uint32_t        *num_msgs;
    uint32_t        local_nb_msg;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint32_t        ipc_msg_size = 0u;
    uint32_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnGetNumMessagesBy");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_nb_msg);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&num_msgs);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    LOG_BG((" After set nb_msg_p:0x%x, num_msgs:%d, ret_value:0x%x", num_msgs,local_nb_msg,local_ret_value));
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *num_msgs = local_nb_msg;
        LOG_BG((" After set num_msgs:%d, ret_value:%d", *num_msgs,*ret_value));
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnGetMessageReadStatus(uint8_t* message, uint16_t message_size)
{
    uint8_t         *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    uint32_t        *read_status;
    uint32_t        local_read_status;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint32_t        ipc_msg_size = 0u;
    uint32_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnGetMessageReadStatus");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_read_status);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&read_status);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    LOG_BG((" After set read_status_p:0x%x, read_status:%d, ret_value:0x%x", read_status,local_read_status,local_ret_value));
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *read_status = local_read_status;
        LOG_BG((" After set read_status:%d, ret_value:%d", *read_status,*ret_value));
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnSetMessageReadStatus(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnSetMessageReadStatus");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    *ret_value = local_ret_value;
    LOG_BG((" After set ret_value:0x%08X", *ret_value));
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnRetrieveMessagesBy(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;

    uint32_t        *num_msgs;
    uint32_t        local_num_msgs;
    uint8_t            *msg_list;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;

    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnRetrieveMessagesBy");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&msg_list);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_num_msgs);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&num_msgs);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    LOG_BG(("After set num_msgs_p:0x%08X, num_msgs:%d, msg_list_p:0x08X, ret_value:0x%x", num_msgs,local_num_msgs,msg_list,local_ret_value));
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *num_msgs = local_num_msgs;
        memcpy(msg_list,ipc_msg_buff_p,local_num_msgs*sizeof(RNC_MSG_H));
        LOG_BG(("After set num_msgs:%d, ret_value:%d", *num_msgs,*ret_value));
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnGetMessageInitiation(uint8_t* message, uint16_t message_size)
{
    uint8_t         *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    uint32_t        *date;
    uint32_t        local_date;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint32_t        ipc_msg_size = 0u;
    uint32_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnGetMessageInitiation");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_date);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&date);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    LOG_BG((" After set date_p:0x%x, date:%d, ret_value:0x%x", date,local_date,local_ret_value));
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *date = local_date;
        LOG_BG((" After set date:%d, ret_value:%d", *date,*ret_value));
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnRegisterForwarder(uint8_t* message, uint16_t message_size)
{
    uint8_t                        *ipc_msg_buff_p = message;
    RNC_SEM_t                     *sem;
    RNC_MSG_FORWARDER_H            *listener_h = NULL;
    RNC_MSG_FORWARDER_H            local_listener_h;
    RNC_MSG_STAT                *ret_value;
    RNC_MSG_STAT                local_ret_value = RNC_MSG_STATUS_LIST_FULL;
    uint32_t                    ipc_msg_size = 0u;
    uint32_t                    len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnRegisterForwarder");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    LOG_BG(("Semaphore:0x%08X =>0x%08X", sem,*((unsigned long*)(ipc_msg_buff_p-4))));
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_listener_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&listener_h);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        *listener_h = local_listener_h;
    }
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnUnregisterForwarder(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_LIST_FULL;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnUnregisterForwarder");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    *ret_value = local_ret_value;
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_ReturnAddForwardedMessage(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t        *sem;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_LIST_FULL;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_ReturnAddForwardedMessage");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    E_AB_CND(((uint32_t)message_size)>=ipc_msg_size);

    /*fill in the values*/
    *ret_value = local_ret_value;
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

E_AB_EXIT_LABEL
    return;
}

static void RNC_IPC_CLIENT_FORWARDER_CB(uint8_t* message, uint16_t message_size)
{
    uint8_t                *ipc_msg_buff_p = message;
    RNC_FORWARDER_CB    cb;
    uint16_t            msg_len;
    uint32_t            ipc_msg_size = 0u;
    uint32_t            len = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_FORWARDER_CB");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&cb);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_2BytesToShort(ipc_msg_buff_p,(unsigned short*)&msg_len);
    ipc_msg_buff_p += len; ipc_msg_size += len;

    E_AB_CND(NULL!=cb);
    E_AB_CND(message_size==(msg_len+ipc_msg_size));
    cb( (char*)ipc_msg_buff_p );

E_AB_EXIT_LABEL
       return;
}

static void RNC_IPC_CLIENT_Return_CreateTMSMessage(uint8_t* message, uint16_t message_size)
{
    uint8_t            *ipc_msg_buff_p = message;
    RNC_SEM_t         *sem;
    uint8_t            **pp_message = NULL;
    uint16_t        msg_len = 0u;
    RNC_MSG_STAT    *ret_value = NULL;
    RNC_MSG_STAT    local_ret_value = RNC_MSG_STATUS_FAILURE;
    uint16_t        ipc_msg_size = 0u;
    uint16_t        len = 0u;

    DIAG_DECLARE_FUNCTION("RNC_IPC_CLIENT_Return_CreateTMSMessage");

    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&sem);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_4BytesToLong(ipc_msg_buff_p,(unsigned long *)&local_ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&ret_value);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    len = (uint16_t)RNC_UTILS_BytesToPointer(ipc_msg_buff_p,(void**)&pp_message);
    ipc_msg_buff_p += len; ipc_msg_size += len;
    /*fill in the values*/
    *ret_value = local_ret_value;
    if( IS_OK(*ret_value) )
    {
        msg_len = strlen( (char*)ipc_msg_buff_p ) + 1;
        /* CreateTMSMessage Alloc */
        (*pp_message) = NULL;
        (*pp_message) = RNC_UTILS_Alloc( msg_len );
        E_SET(NULL!=(*pp_message),(*ret_value),RNC_MSG_STATUS_FAILURE);
        memcpy( (*pp_message), ipc_msg_buff_p, msg_len );
    }

E_EXIT:
    /*Unblock the client call*/
    (void)RNC_UTILS_UnlockSem(sem);

    return;
}

