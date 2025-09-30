/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functional necessary to support
                    the SSMComponent Record interface


    Change History

    Date        Author      Description
    11/03/06    N. Garbett  Initial File
    07/04/06    N. Garbett  Corrected to stop delete msg being sent if
                            create fails
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/

#include <stdlib.h>
#include <stdint.h> /* need stdint.h for definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <arpa/inet.h> /* for htons, htonl, ntohs, ntohl */
#include "ssm_api.h"
#include "ssm_CommonPrivateHeader.h"
#include "ssm_api_componentrecord.h"
#include "ssm_api_searchcriteria.h"
#include "ssm_api_search.h"
#include "diag_log.h"
#include <ssm_client.h>
#include "ipc_client.h"
#include "ssm_tlv.h"
#include "memman_api.h"
#include "ssm_message.h"
#include "ssm_debug.h"
#include <ssm_mem.h>
#include "systemconfig.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/* @brief defines the ssm client diag name */
#define SSM_CLIENT_DIAG_NAME    "SSM_CLIENT"

/* @brief Global SSM_CLIENT memory pool handle pointer */
MEMMAN_API_MemoryPoolHandle *gpSSM_CLIENT_MemoryPoolHandle = NULL;

/* @brief Initialise the client part of the handle */
static CLIENT_HANDLE_TYPE  clientHandleStaticStore = 0U;


/* @brief Initialise the Server part of the handle */
static SERVER_HANDLE_TYPE  serverHandleStaticStore = 0U;
/* @brief Mutex protection for the serverHandleStaticStore */
static pthread_mutex_t     serverHandleStaticStoreMutex = (pthread_mutex_t) PTHREAD_MUTEX_INITIALIZER;
/* @brief This semaphore is post when the Server Handle is arrived. This may unlock a possible thread
          waiting for this handle in the update function */
static sem_t               serverHandleStaticStoreSemaphore;


/** @brief SSM client access control mutex */
static pthread_mutex_t clientAccessMutex   = (pthread_mutex_t) PTHREAD_MUTEX_INITIALIZER;

/** @brief search interface IPC connection handle */
static IPC_ConnectionHandle ssmIpcInterfaceHandle;

/** @brief SSM IPC component version */
static IPC_ComponentVersion ssmIpcComponentVersion;

/** @brief Difference between number of times SSM_CLIENT_IPC_Open and
           SSM_CLIENT_IPC_Close have been called */
static uint32_t ssmIpcOpenCount = 0U;

static SYSTEMUTIL_CTX_Context f_SSMclient_ctx;

/** @brief SSM call reference count */
static uint32_t fReferenceCount = 0U;

SYSTEMUTIL_HDL_ClientID_t   g_SSM_client_id =SSM_INVALID_HDL_CLIENTID;

/** @brief Mutex for IPC count */
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
/* defined in tes/common/ssm_test_klocwork.c */
extern SYSTEMUTIL_THR_Mutex_t f_SSM_Client_IPC_mutex;
#else
static SYSTEMUTIL_THR_Mutex_t f_SSM_Client_IPC_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
#endif

/*  ######################################################## */





/*########################## PRIVATE FUNCTION FORWARD DECLARATIONS ##################*/


/** @brief Populate an update message for transmission to server
  * @param[in] recordHandle Handle to component record to store
  * @param[in] pPayloadPtr is a pointer to the nmessage payload where the message is stored
  * @param[in] payloadSize is the size of the message payload created to store the record data
  * @return SSM_API_STATUS_OK or SSM_API_STATUS_NOT_OK
  */
SSM_PRIVATE SYSTEM_STATUS PopulateUpdateMessage(SSM_API_ComponentRecord_Hdl recordHandle, uint8_t * messagePtr, uint8_t * payloadPtr, uint16_t payloadSize);



/** @brief Populate a Delete Message for transmission to the server
  * @param[in] recordHandle Handle to component record to store
  * @param[in] pPayloadPtr is a pointer to the nmessage payload where the message is stored
  * @param[in] payloadSize is the size of the message payload created to store the record data
  * @return SSM_API_STATUS_OK or SSM_API_STATUS_NOT_OK
  */
SSM_PRIVATE SYSTEM_STATUS SendDeleteMessage(SSM_API_ComponentRecord_Hdl recordHandle );





/** @brief Calculates size of payload required to store the component record data that requires updating
  * @param[in]  recordHandle Handle to component record to store
  * @param[out] pbufferSizePtr size of payload buffer required
  * @return SSM_API_STATUS_OK or SSM_API_STATUS_NOT_OK
  */
SSM_PRIVATE SYSTEM_STATUS GetRecordMsgPayloadSize(SSM_API_ComponentRecord_Hdl recordHandle, uint16_t * pbufferSizePtr );


/** @brief This function processes a SSM_SERVER_HANDLE_DATA message sent by the server and stores the serbver search handle
  * @param[in]  msgPayloadPtr - pointer to the payload section of the message received
  * @param[out] pmessageLen size of payload received
  * @return SSM_API_STATUS_OK or SSM_STATUS_TLV_DECODE_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS ProcessServerHandleMsg( uint8_t *msgPayloadPtr, uint16_t messageLen);


/** @brief This function deletes a record - assumes that record validity has been made
  * @param[in]  recordPtr - pointer to the record to delete
  * @return SSM_API_STATUS_OK or SSM_STATUS_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS DeleteRecord( SSM_CLI_PRIVATE_RECORD_STRUCT * recordPtr);

/** @brief SSM client listener callback
  * @param[in] msgId A number, unique to this interface, which identifies this message
  * @param[in] message The incoming message
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  *
  */
static SYSTEM_STATUS SSM_CLIENT_ListenerCallback(IPC_MessageId msgId,
                                                 uint8_t *message,
                                                 uint16_t messageLen);

/* ########################## PRIVATE FUNCTIONS ########################################## */

/** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
static SYSTEM_STATUS SSM_SystemUtilHdl_FreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, ptr);
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SSM_SystemUtilHdl_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U, size);
}


/** @brief This function deletes a record - assumes that record validity has been made
  * @param[in]  recordPtr - pointer to the record to delete
  * @return SSM_API_STATUS_OK or SSM_STATUS_ERROR
  */
static SERVER_HANDLE_TYPE SSM_CLIENT_Get_serverHandleStaticStore(void)
{
    SERVER_HANDLE_TYPE val;

    SSM_CLIENT_DBG_FN_ENTRY("SSM_CLIENT_Get_serverHandleStaticStore");

    (void)pthread_mutex_lock(&serverHandleStaticStoreMutex);

    val = serverHandleStaticStore;

    (void)pthread_mutex_unlock(&serverHandleStaticStoreMutex);

    SSM_CLIENT_DBG_FN_EXIT(val);

    return val;
}


static void SSM_CLIENT_Set_serverHandleStaticStore(SERVER_HANDLE_TYPE val)
{
    SSM_CLIENT_DBG_FN_ENTRY("SSM_CLIENT_Set_serverHandleStaticStore");

    (void)pthread_mutex_lock(&serverHandleStaticStoreMutex);

    serverHandleStaticStore = val;

    (void)pthread_mutex_unlock(&serverHandleStaticStoreMutex);

    SSM_CLIENT_DBG_FN_EXIT(0);

    return;
}

/**  @brief Opens the SSM CLIENT IPC interface
  *  @return returns SSM_STATUS_OK on success or a suitable error value on failure
  *
  *  Initializes and opens the SSM CLIENT IPC interface.  Keep track of the number
  *  of times this function and SSM_CLIENT_IPC_Close are called so that the IPC
  *  interface is not opened again if it is already open.
  */
SYSTEM_STATUS SSM_CLIENT_IPC_Open(void)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    bool mutex_locked = true;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_CLIENT_IPC_Open"));

    if (SYSTEMUTIL_THR_MutexLock(&f_SSM_Client_IPC_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("Failed to unlock SSM IPC mutex"));
        mutex_locked = false;
        status = SSM_STATUS_ERROR;
    }
    else if (ssmIpcOpenCount == 0U)
    {
        if(IPC_CLIENT_STATUS_OK != IPC_CLIENT_Init())       /* Call IPC Init just to make sure */
        {
             SSM_CLIENT_DBG_FATAL(("Failed to initialise IPC"));
             status = SSM_STATUS_IPC_CREATE_FAILURE;
        }
        else if(IPC_CLIENT_STATUS_OK !=  IPC_CLIENT_Open((uint8_t*)SSM_SERVER_ADDRESS,
                                                        (uint8_t *)SSM_INTERFACE_NAME,
                                                        "SSM_CLIENT_THR",
                                                         SSM_CLIENT_VERSION,
                                                         SSM_CLIENT_ListenerCallback,
                                                         &ssmIpcInterfaceHandle,
                                                         &ssmIpcComponentVersion))
        {
            SSM_CLIENT_DBG_FATAL(("Failed to open client link to SSM server"));
            (void)IPC_CLIENT_Term();
            status = SSM_STATUS_IPC_CREATE_FAILURE;
        }
        else
        {

            ssmIpcOpenCount++;
        }
    }
    else
    { /* no else */
    }

    if (mutex_locked == true)
    {
        if (SYSTEMUTIL_THR_MutexUnlock(&f_SSM_Client_IPC_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}

/**  @brief Closes the SSM CLIENT IPC interface
  *  @return returns SSM_STATUS_OK on success or a suitable error value on failure
  *
  *  Closes and terminates the SSM CLIENT IPC interface.  Keep track of the number
  *  of times this function and SSM_CLIENT_IPC_Open are called so that the IPC
  *  interface is only closed if calls to Open have been matched by calls to Close
  */
SYSTEM_STATUS SSM_CLIENT_IPC_Close(void)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    bool mutex_locked = true;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_CLIENT_SendMessageToServer"));

    if (SYSTEMUTIL_THR_MutexLock(&f_SSM_Client_IPC_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("Failed to unlock SSM IPC mutex"));
        mutex_locked = false;
        status = SSM_STATUS_ERROR;
    }
    else if (ssmIpcOpenCount > 0U)
    {
        ssmIpcOpenCount--;

        if (ssmIpcOpenCount == 0U)
        {
            if (IPC_CLIENT_Close(ssmIpcInterfaceHandle) != IPC_CLIENT_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("error in IPC_CLIENT_Close"));
                status = SSM_STATUS_ERROR;
            }

            if (IPC_CLIENT_Term() != IPC_CLIENT_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("error in IPC_CLIENT_Term"));
                status = SSM_STATUS_ERROR;
            }
        }
    }
    else
    { /* no else */
    }

    if (mutex_locked == true)
    {
        if (SYSTEMUTIL_THR_MutexUnlock(&f_SSM_Client_IPC_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/** @brief Send a message to a server interface
  * @param[in] message pointer to message to send
  * @param[in] messageLen The length of the message to send
  * @param[in] msgId The IPC message identifier
  * @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
  *
  */
SYSTEM_STATUS SSM_CLIENT_SendMessageToServer(uint8_t * message,
                                          uint16_t messageLen,
                                          IPC_MessageId msgId)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SYSTEM_STATUS IPC_Status;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_CLIENT_SendMessageToServer"));

    IPC_Status = IPC_CLIENT_Send(ssmIpcInterfaceHandle, msgId, message, messageLen);

    if (IPC_Status != IPC_CLIENT_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in IPC_CLIENT_Send"));
        status = SSM_STATUS_IPC_SEND_ERROR;
    }

    SSM_CLIENT_DBG_INFO (("MsgID = %d MsgLen = %d IPC return code = 0x%X SSM return code = 0x%X",
                          (unsigned int)msgId,messageLen,
                          (unsigned int)IPC_Status, (unsigned int)status));

    SSM_CLIENT_DBG_FN_EXIT(status);
    return status;
}


/** @brief Calculate the size of the payload buffer required
..* @param [in]  Client component record handle
  * @param [out] Size of payload buffer
  * @return Status
  */

SSM_PRIVATE SYSTEM_STATUS GetRecordMsgPayloadSize(SSM_API_ComponentRecord_Hdl recordHandle, uint16_t * pbufferSizePtr )
{

    uint16_t       bufferLen = (uint16_t)SSM_SYSTEM_RECORD_TLV_SIZE ;  /* initialise buffer length counter for payload with handle size */
    SYSTEM_STATUS  status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT * precordPtr;

    SSM_CLIENT_DBG_FN_ENTRY(("GetRecordMsgPayloadSize"));

    SSM_CLIENT_DBG_INFO(("Record Handle TLV size = %d",bufferLen));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(recordHandle,(void**)&precordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("GetRecordMsgPayloadSize: Failed to lock handle using SYSTEMUTIL_HDL_LockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(recordHandle))
    {
            SSM_CLIENT_DBG_ERROR(("GetRecordMsgPayloadSize: Failed to lock handle using SYSTEMUTIL_HDL_LockHandle()!"));
            status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else
    {
        if(precordPtr->SSM_CLI_ClientRecordHandle != recordHandle)
        {
            SSM_CLIENT_DBG_ERROR(("Invalid Handle 0x%X", (uint32_t)recordHandle));
            status = SSM_STATUS_INAVLID_HANDLE_ERROR;
        }
        else
        {
            /* Check for updates required and add in storage space required */
            if(precordPtr->SSM_CLI_RecordNameChanged == true)
            {
                /* String + header + Null Terminator */
                bufferLen += (uint16_t)strlen((const char *)precordPtr->SSM_CLI_RecordNamePtr) + TLV_HEADER_LENGTH + 1U;
                SSM_CLIENT_DBG_INFO(("Record name update TLV size =%d",bufferLen));
            }

            if(precordPtr->SSM_CLI_IpcAddrChanged == true)
            {
                /* String + header + Null Terminator */
                bufferLen += (uint16_t)strlen((const char *)precordPtr->SSM_CLI_IpcAddrPtr) + TLV_HEADER_LENGTH + 1U;
                SSM_CLIENT_DBG_INFO(("IPC Addr update TLV size = %d",bufferLen));
            }

            if(precordPtr->SSM_CLI_PrivateDataChanged == true)
            {
                /* String + header */
                bufferLen += precordPtr->SSM_CLI_PrivateDataLength + TLV_HEADER_LENGTH;
                bufferLen += (uint16_t)sizeof(precordPtr->SSM_CLI_PrivateDataLength) + TLV_HEADER_LENGTH;
                SSM_CLIENT_DBG_INFO(("Private Data update TLV size = %d",bufferLen));
            }
            *pbufferSizePtr = bufferLen;
            SSM_CLIENT_DBG_INFO(("MSG exit get message size handle = 0x%X size = %u",
                             (uint32_t)recordHandle, bufferLen));
         }
      }


    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}



/** @brief Stores the Delete message header information and message TLV payload in the specified message
..* @param [in] Client component record handle
  * @return SSM_STATUS_OK if successful, or SSM_STATUS_INAVLID_HANDLE_ERROR if the spcified handle
  *         does not match the handle in the message
  */

SSM_PRIVATE SYSTEM_STATUS SendDeleteMessage(SSM_API_ComponentRecord_Hdl recordHandle )
{

    uint8_t *       pMessagePtr = NULL;
    uint8_t *       pMessagePayloadPtr = NULL;
    uint16_t        messageLength = 0U;
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_TLV_STRUCT  tlvStruct;
    IPC_MessageId   msgId = 0U;
    SSM_ComponentRecord_Hdl         systemRecordHandle;
    SSM_CLI_PRIVATE_RECORD_STRUCT * pRecordPtr;
    uint32_t serialisedSystemRecordHandle;

    SSM_CLIENT_DBG_FN_ENTRY(("SendDeleteMessage"));

    systemRecordHandle = SSM_CLIENT_Get_serverHandleStaticStore();


    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(recordHandle,(void**)&pRecordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("SendDeleteMessage: Failed to lock Handle using SYSTEMUTIL_HDL_lockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(recordHandle))
    {
        SSM_CLIENT_DBG_ERROR(("SendDeleteMessage: Failed to unlock Handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Make sure the record is valid address */
    else if (pRecordPtr->SSM_CLI_ClientRecordHandle != recordHandle)
    {
            SSM_CLIENT_DBG_ERROR(("ERROR SendDeleteMessage using Invalid Handle 0x%X", recordHandle));
            status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Get a message buffer */
    else if ((status =  SSM_MESSAGE_AllocateMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle,
                                                     (uint16_t)SSM_SYSTEM_RECORD_TLV_SIZE,
                                                     &messageLength,&pMessagePtr,
                                                     &pMessagePayloadPtr)) != SSM_STATUS_OK)
    {
       SSM_CLIENT_DBG_ERROR(("ERROR SendDeleteMessage unable to allocate buffer"));
    }
    else
    {
        /* Get a message to send so populate the header */
        if (SSM_MESSAGE_AssignMessageType(pMessagePtr, SSM_COMPONENT_RECORD_DELETE) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("ERROR in SSM_MESSAGE_AssignMessageType"));
            status = SSM_STATUS_ERROR;
        }
        else if (SSM_MESSAGE_AssignMessageVersion(pMessagePtr,SSM_MESSAGE_VERSION) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("ERROR in SSM_MESSAGE_AssignMessageVersion"));
            status = SSM_STATUS_ERROR;
        }
        else if (SSM_MESSAGE_AssignMessageLength(pMessagePtr, (uint16_t)SSM_SYSTEM_RECORD_TLV_SIZE) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("ERROR in SSM_MESSAGE_AssignMessageLength"));
            status = SSM_STATUS_ERROR;
        }
        else
        {
            /* Add in the system record handle                                    */
            /* system record handle =                                             */
            /*32               24               16               8              0 */
            /*|     RESERVED    |   S E R V E R    H A N D L E   | CLIENT HANDLE| */
            systemRecordHandle = (systemRecordHandle<<8) |( pRecordPtr->SSM_CLI_SystemRecordHandle & 0xFFU);
            serialisedSystemRecordHandle = htonl((uint32_t)systemRecordHandle);
            tlvStruct.dataPtr = (uint8_t *)&serialisedSystemRecordHandle;
            tlvStruct.type = SSM_TLV_COMPONENT_RECORD_HANDLE;
            tlvStruct.length = (uint16_t)SSM_RECORD_HANDLE_SIZE;
            pMessagePayloadPtr = SSM_TLV_Encode( &tlvStruct, pMessagePayloadPtr);

            /* Send the message */
            msgId = SSM_CLIENT_GetIPCMsgId();
            if ((status = SSM_CLIENT_SendMessageToServer(pMessagePtr, messageLength, msgId)) != SSM_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("Failed to send message to ssm_search_interface"));
            }
        }

        /* Free up the message buffer */
        if (SSM_MESSAGE_FreeMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle, pMessagePtr) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_FreeMessageBuffer"));
        }

    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;

}



/** @brief Stores the Update message header information and message TLV payload in the specified message
..* @param [in] recordHandle Client component record handle
..* @param [in] messagePtr Pointer to the message to be populated
..* @param [in] payloadPtr Pointer to the payload of the message to be populated
..* @param [in] payloadSize Size of the payload of the message to be populated
  * @return SSM_STATUS_OK if successful, or SSM_STATUS_INAVLID_HANDLE_ERROR if the spcified handle
  *         does not match the handle in the message
  */

SSM_PRIVATE SYSTEM_STATUS PopulateUpdateMessage(SSM_API_ComponentRecord_Hdl recordHandle, uint8_t * messagePtr, uint8_t * payloadPtr, uint16_t payloadSize)

{

    uint8_t *       pMessagePtr = messagePtr;
    uint8_t *       pMessagePayloadPtr = payloadPtr;

    SYSTEM_STATUS   status = SSM_STATUS_OK;

    SSM_TLV_STRUCT  tlvStruct;

    SSM_ComponentRecord_Hdl         systemRecordHandle;

    SSM_CLI_PRIVATE_RECORD_STRUCT * precordPtr;

    uint32_t serialisedSystemRecordHandle;
    uint16_t serialisedPrivateDataLength;

    SSM_CLIENT_DBG_FN_ENTRY(("PopulateUpdateMessage"));

    systemRecordHandle = SSM_CLIENT_Get_serverHandleStaticStore();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(recordHandle,(void**)&precordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("PopulateUpdateMessage: Failed to lock Handle using SYSTEMUTIL_HDL_lockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(recordHandle))
    {
       SSM_CLIENT_DBG_ERROR(("PopulateUpdateMessage: Failed to unlock Handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Test handle consistency */
    else if (precordPtr->SSM_CLI_ClientRecordHandle != recordHandle)
    {
        SSM_CLIENT_DBG_ERROR(("ERROR PopulateUpdateMessage Inconsistent Handle 0x%X", recordHandle));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Get a message to send so populate the header*/
    else if (SSM_MESSAGE_AssignMessageType(pMessagePtr, SSM_COMPONENT_RECORD_UPDATE) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageType"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (SSM_MESSAGE_AssignMessageVersion(pMessagePtr,SSM_MESSAGE_VERSION) != SSM_STATUS_OK)
    {
         SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageVersion"));
         status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (SSM_MESSAGE_AssignMessageLength(pMessagePtr, payloadSize) != SSM_STATUS_OK)
    {
         SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageLength"));
         status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else
    {
         /* Add in the system record handle                                    */
         /* system record handle =                                             */
         /*32               24               16               8              0 */
         /*|     RESERVED    |   S E R V E R    H A N D L E   | CLIENT HANDLE| */

         systemRecordHandle = (systemRecordHandle<<8) |( precordPtr->SSM_CLI_SystemRecordHandle & 0xFFU);
         serialisedSystemRecordHandle = htonl((uint32_t)systemRecordHandle);
         tlvStruct.dataPtr = (uint8_t *)&serialisedSystemRecordHandle;
         tlvStruct.type = SSM_TLV_COMPONENT_RECORD_HANDLE;
         tlvStruct.length = (uint16_t)sizeof(systemRecordHandle);
         pMessagePayloadPtr = SSM_TLV_Encode( &tlvStruct, pMessagePayloadPtr);

         /* Check for updates required and add TLV's required into mesaage payload */
         if(precordPtr->SSM_CLI_RecordNameChanged == true)
         {
            tlvStruct.dataPtr = precordPtr->SSM_CLI_RecordNamePtr;
            tlvStruct.type = SSM_TLV_COMPONENT_RECORD_NAME_DATA;
            tlvStruct.length = (uint16_t)strlen((const char *)precordPtr->SSM_CLI_RecordNamePtr) + 1U;
            pMessagePayloadPtr = SSM_TLV_Encode( &tlvStruct, pMessagePayloadPtr);
            precordPtr->SSM_CLI_RecordNameChanged = false;
         }

         if(precordPtr->SSM_CLI_IpcAddrChanged == true)
         {
            tlvStruct.dataPtr = precordPtr->SSM_CLI_IpcAddrPtr;
            tlvStruct.type = SSM_TLV_COMPONENT_IPC_ADDRESS_DATA;
            tlvStruct.length = (uint16_t)strlen((const char *)precordPtr->SSM_CLI_IpcAddrPtr) + 1U;
            pMessagePayloadPtr = SSM_TLV_Encode( &tlvStruct, pMessagePayloadPtr);
            precordPtr->SSM_CLI_IpcAddrChanged = false;
         }


         if(precordPtr->SSM_CLI_PrivateDataChanged == true)
         {
            tlvStruct.dataPtr = precordPtr->SSM_CLI_PrivateDataPtr;
            tlvStruct.type = SSM_TLV_COMPONENT_PRIVATE_DATA;
            tlvStruct.length = precordPtr->SSM_CLI_PrivateDataLength;
            pMessagePayloadPtr = SSM_TLV_Encode( &tlvStruct, pMessagePayloadPtr);
            serialisedPrivateDataLength = htons((uint16_t)precordPtr->SSM_CLI_PrivateDataLength);
            tlvStruct.dataPtr = (uint8_t *)&serialisedPrivateDataLength;
            tlvStruct.type =  SSM_TLV_COMPONENT_PRIVATE_DATA_LENGTH;
            tlvStruct.length = (uint16_t)(sizeof(precordPtr->SSM_CLI_PrivateDataLength));
            pMessagePayloadPtr = SSM_TLV_Encode( &tlvStruct, pMessagePayloadPtr);
            precordPtr->SSM_CLI_PrivateDataChanged = false;
         }
      }


    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;

}



/** @brief Create and send a get Server handle message to the server.
..*
  * @return SSM_STATUS_OK or an SYSTEM_STATUS error code
*/
static SYSTEM_STATUS SendGetServerHandleMsg( void)
{
    uint8_t *       pMessagePtr;
    uint8_t *       pPayloadPtr;
    uint16_t        messageSize;
    IPC_MessageId   msgId;
    SYSTEM_STATUS   status = SSM_STATUS_OK;

    SSM_CLIENT_DBG_FN_ENTRY(("SendGetServerHandleMsg"));

    /* Allocate a buffer for the message  - exit */
    status = SSM_MESSAGE_AllocateMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle,
                                               GET_SERVER_HANDLE_PAYLOAD_LEN,
                                               &messageSize,
                                               &pMessagePtr,
                                               &pPayloadPtr);
    if(status != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("Allocate Buffer failed status = %d",(int) status));
    }
    /* Load up the message data*/
    else if (SSM_MESSAGE_AssignMessageType(pMessagePtr,SSM_REQUEST_SERVER_HANDLE) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageType"));
        status = SSM_STATUS_ERROR;
    }
    else if (SSM_MESSAGE_AssignMessageVersion(pMessagePtr, SSM_MESSAGE_VERSION) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageVersion"));
        status = SSM_STATUS_ERROR;
    }
    else if (SSM_MESSAGE_AssignMessageLength(pMessagePtr,GET_SERVER_HANDLE_PAYLOAD_LEN) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageLength"));
        status = SSM_STATUS_ERROR;
    }
    else
    {
        /* Send Get Server Handle message to server over IPC */
        msgId = SSM_CLIENT_GetIPCMsgId();
        if ((status = SSM_CLIENT_SendMessageToServer(pMessagePtr, messageSize,msgId)) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("Failed to send message to ssm_search_interface"));
        }
    }

    /* Free Message */
    if (SSM_MESSAGE_FreeMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle, pMessagePtr) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_FreeMessageBuffer"));
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/** @brief This function deletes a record - assumes that record validity has been made
  * @param[in]  recordPtr - pointer to the record to delete
  * @return SSM_API_STATUS_OK
  *         or SSM_STATUS_RECORD_IPC_ADDR_ERROR if no address in record
  *         or SSM_STATUS_RECORD_NAME_ERROR if no name in record
  */
SSM_PRIVATE SYSTEM_STATUS DeleteRecord( SSM_CLI_PRIVATE_RECORD_STRUCT * recordPtr)
{

    SYSTEM_STATUS   status = SSM_STATUS_OK;

    SSM_CLIENT_DBG_FN_ENTRY(("DeleteRecord"));

    /* Delete any attached arrays */
    if (recordPtr->SSM_CLI_PrivateDataPtr != NULL)
    {
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, recordPtr->SSM_CLI_PrivateDataPtr))
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            /* carry on anyway and try to free the rest of the memory */
        }
        recordPtr->SSM_CLI_PrivateDataPtr = NULL;
    }

    /* Remove IPC Address if it exists - if not something has gone badly wrong */
    if (recordPtr->SSM_CLI_IpcAddrPtr != NULL)
    {
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, recordPtr->SSM_CLI_IpcAddrPtr))
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            /* carry on anyway and try to free the rest of the memory */
        }
        recordPtr->SSM_CLI_IpcAddrPtr = NULL;
    }
    else
    {
        SSM_CLIENT_DBG_ERROR(("NULL IPC Addr pointer in record handle 0x%d",
                              recordPtr->SSM_CLI_ClientRecordHandle));
        status = SSM_STATUS_RECORD_IPC_ADDR_ERROR;
    }

    /* Remove record name if it exists - if not something has gone badly wrong */
    if (recordPtr->SSM_CLI_RecordNamePtr != NULL)
    {
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, recordPtr->SSM_CLI_RecordNamePtr))
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            /* carry on anyway and try to free the rest of the memory */
        }
        recordPtr->SSM_CLI_RecordNamePtr = NULL;
    }
    else
    {
        SSM_CLIENT_DBG_ERROR(("NULL name pointer in record handle 0x%d",
                              recordPtr->SSM_CLI_ClientRecordHandle));
        status = SSM_STATUS_RECORD_NAME_ERROR;
    }

    /* Free the Record */
    recordPtr->SSM_CLI_ClientRecordHandle = (SSM_API_ComponentRecord_Hdl) 0U;
    recordPtr->SSM_CLI_SystemRecordHandle = (SSM_API_ComponentRecord_Hdl) 0U;
    SSM_free(recordPtr);

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;

}



/** @brief SSM client listener callback
  * @param[in] msgId A number, unique to this interface, which identifies this message
  * @param[in] message The incoming message
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  *
  */
static SYSTEM_STATUS SSM_CLIENT_ListenerCallback(IPC_MessageId msgId,
                                                 uint8_t *message,
                                                 uint16_t messageLen)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_MESSAGE_TYPE messageType;
    uint16_t messageLength;
    uint8_t * pMessagePayload;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_CLIENT_ListenerCallback"));

    SSM_CLIENT_DBG_INFO(("got a message! id = %lu, len = %d", msgId, messageLen));

    if (SSM_MESSAGE_GetMessageType(message, &messageType) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_GetMessageType"));
        status = SSM_STATUS_ERROR;
    }
    else if (SSM_MESSAGE_GetMessageLength(message, &messageLength) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_GetMessageLength"));
        status = SSM_STATUS_ERROR;
    }
    else if (SSM_MESSAGE_GetMessagePayload(message, &pMessagePayload) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_GetMessagePayload"));
        status = SSM_STATUS_ERROR;
    }
    else
    {
        switch (messageType)
        {
            case SSM_SEARCH_RESULT:
                SSM_CLIENT_DBG_INFO(("Got SEARCH_RESULT message"));
                /* Got a message containing the search results */
                if ((status = SSM_CLIENT_ProcessServerSearchResultsMsg(pMessagePayload,
                                                            (uint16_t) (messageLength - SSM_MESSAGE_HEADER_LENGTH)))
                                                            !=  SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("ERROR processing SEARCH_RESULT message"));
                }
                break;

            case SSM_SERVER_HANDLE_DATA:
                SSM_CLIENT_DBG_INFO(("Got SSM_SERVER_HANDLE_DATA message"));
                /* Got a message containing server handle */
                if (SSM_STATUS_OK != (status = ProcessServerHandleMsg( pMessagePayload, messageLen)))
                {
                    SSM_CLIENT_DBG_ERROR(("ERROR receiving server handle"));
                }
                break;

            default:
                SSM_CLIENT_DBG_INFO(("Invalid message type (%d)", messageType));
                break;
        }
    }
    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/** @brief This function processes a SSM_SERVER_HANDLE_DATA message sent by the server and stores the serbver search handle
  * @param[in]  msgPayloadPtr - pointer to the payload section of the message received
  * @param[in] messageLen size of payload received
  * @return SSM_API_STATUS_OK or SSM_STATUS_TLV_DECODE_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS ProcessServerHandleMsg( uint8_t * msgPayloadPtr, uint16_t messageLen)
{
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_TLV_STRUCT handleTLV;
    uint16_t serialisedServerHandle;

    SSM_CLIENT_DBG_FN_ENTRY(("ProcessServerHandleMsg"));

    handleTLV.type = SSM_TLV_ILLEGAL_TYPE;

    /* Get TLV */
    if (SSM_TLV_Decode( (msgPayloadPtr), &handleTLV) == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if ((handleTLV.type == SSM_TLV_SERVER_HANDLE_DATA) &&
         (handleTLV.length == sizeof(SERVER_HANDLE_TYPE)) &&
         (handleTLV.length == sizeof(serialisedServerHandle)))
    {
        memcpy(&serialisedServerHandle, handleTLV.dataPtr, (size_t)sizeof(uint16_t));
        /* de-serialised server handle */
        SSM_CLIENT_Set_serverHandleStaticStore(ntohs(serialisedServerHandle));

        /* posting the semaphore for the thread that may wait for the server handle */
        (void)sem_post(&serverHandleStaticStoreSemaphore);

        SSM_CLIENT_DBG_INFO(("Server Handle 0x%X received",ntohs(serialisedServerHandle)));
    }
    else
    {
        /* TLV type doesn't match so we have a problem */
        SSM_CLIENT_DBG_ERROR(("Illegal Server Handle TLV in message. (type = %d length = %d)",handleTLV.type, handleTLV.length));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/* ########################## PRIVATE FUNCTIONS ############################################## */


/** @brief Lock client mutex
  *
  */
void SSM_CLIENT_LockMutex(void)
{
    DIAG_DECLARE_FUNCTION("SSM_CLIENT_LockMutex");

    /* lock this function to prevent multiclient access */
    if (pthread_mutex_lock(&clientAccessMutex) != 0)
    {
        SSM_CLIENT_DBG_FATAL(("********** FATAL ERROR ********** in pthread_mutex_lock"));
    }
}

/** @brief Unlock client mutex
  *
  */
void SSM_CLIENT_UnlockMutex(void)
{
    DIAG_DECLARE_FUNCTION("SSM_CLIENT_UnlockMutex");

    /* all done, unlock mutex */
    if (pthread_mutex_unlock(&clientAccessMutex) != 0)
    {
        SSM_CLIENT_DBG_FATAL(("********** FATAL ERROR ********** in SSM_CLIENT_UnlockMutex"));
    }

}


/* ########################## PUBLIC FUNCTIONS ############################################## */




/** @brief Send a message to a server interface
  * @param[in] nothing
  * @return Unique Message Id
  *
  */
IPC_MessageId SSM_CLIENT_GetIPCMsgId(void)
{
    static IPC_MessageId messageId = 0U;

    return messageId++;
}

/* ########################## API FUNCTIONS ############################################## */

/** @cond PUBLIC_API */

/** @brief Initialise the SSM client.
   @return SSM_STATUS_OK
   @return SSM_STATUS_FATAL_INIT_FAILURE
   @return SSM_STATUS_MALLOC_ERROR
   @return SSM_STATUS_IPC_CREATE_FAILURE
   @return SSM_STATUS_MSG_SEND_ERROR
   @pre
   @post SSM memory pool initialised along with IPC client.

   Initialise diag, memman, IPC and systemutil interfaces and also create SSM_client memory pool.

    Reasons for failure:

    1. Failure to initialise diag api.
    2. Failure to initialise memman api.
    3. Failure to initialise systemutil_hdl.
    4. Failure to set up systemutil ctx.
    5. Failure to initialise IPC client.

    Possible solutions to failures:

    1. Ensure current *.cfg files are present for each component.

   This is a NON-BLOCKING method.

*/
SYSTEM_STATUS SSM_API_Init(void)
{
    SYSTEM_STATUS           status = SSM_STATUS_OK;
    SYSTEM_STATUS           memManStatus = MEMMAN_API_STATUS_FAILURE;
    DIAG_LOG_uiSegmentId_t  clientDiagSegId =0U;
    uint32_t                poolSize = 0U;
    char                    poolName[SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t                poolFlags = 0U;

    /*Mutex to control access to SSM_API_init  processes */
    static pthread_mutex_t fInitMutex = (pthread_mutex_t)PTHREAD_MUTEX_INITIALIZER;

    /*SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_Init"));*/
    DIAG_DECLARE_FUNCTION("SSM_API_Init");


    /* Lock the thread */
    if (pthread_mutex_lock((pthread_mutex_t *)&fInitMutex) != 0)
    {
        status = SSM_STATUS_FATAL_INIT_FAILURE;
    }
    /*  Test to see if we have alread run init - if yes then don't run */
    else
    {
        if (fReferenceCount == 0U)
        {
            if (SSM_COMMON_DiagInit() != SSM_STATUS_OK)
            {
                /* printf("Diag not initialised !! \n"); */
                status = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            else
            {
                status = DIAG_LOG_RegisterTraceSegment( SSM_CLIENT_DIAG_NAME,
                                                        (uint32_t)strlen(SSM_CLIENT_DIAG_NAME),
                                                        NULL,
                                                        &clientDiagSegId);

                if((status != DIAG_LOG_STATUS_AEXIST_FAILURE) &&
                   (status != DIAG_LOG_STATUS_VERSION_FAILURE) &&
                   (status != DIAG_LOG_STATUS_ADONE_FAILURE) &&
                   (status != DIAG_LOG_STATUS_SUCCESS))
                {
                    status = SSM_STATUS_FATAL_INIT_FAILURE;
                }
                else
                {
                    SSM_DEBUG_SetClientDiagSegId(clientDiagSegId);

                    if (SSM_ReadMemoryPoolConfiguration(SSM_CONFIG_FILENAME, poolName,
                                                        SSM_CLIENT_MEMORY_POOL_SECTION_POOL_NAME_KEY,
                                                        SSM_CLIENT_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
                                                        SSM_CLIENT_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
                                                        SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH,
                                                        &poolSize,
                                                        &poolFlags) != SSM_STATUS_OK)
                    {
                        SSM_CLIENT_DBG_FATAL(("SSM_ReadMemoryPoolConfiguration failed"));
                        status = SSM_STATUS_FATAL_INIT_FAILURE;
                    }
                    else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
                    {
                        SSM_CLIENT_DBG_FATAL(("MEMMAN_API_Init failed"));
                        status = SSM_STATUS_FATAL_INIT_FAILURE;
                    }
                    else
                    {
                       if(gpSSM_CLIENT_MemoryPoolHandle ==NULL)
                       {
                            memManStatus = MEMMAN_API_MemoryPoolCreateP(&gpSSM_CLIENT_MemoryPoolHandle,
                                                                        poolName,
                                                                        poolFlags,
                                                                        NULL,
                                                                        poolSize ,
                                                                        (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                                        0U);

                        if ((memManStatus != MEMMAN_API_STATUS_OK) && (memManStatus != MEMMAN_API_STATUS_POOL_EXISTS))
                        {
                           SSM_CLIENT_DBG_FATAL(("Failure in MEMMAN_API_MemoryPoolCreateP (returns 0x%X)", status));
                           status = SSM_STATUS_MALLOC_ERROR;

                        }
                       }

                       if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Init())
                       {
                           SSM_COMMON_DBG_ERROR(("SSM_API_Init:SYSTEMUTIL_HDL_Init() Failure! "));
                           status = SSM_STATUS_ERROR;
                       }
                       else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_SSMclient_ctx,SSM_SystemUtilHdl_AllocStaticP, SSM_SystemUtilHdl_FreeStaticP,NULL,NULL))
                       {
                           SSM_COMMON_DBG_ERROR(("SSM_API_Init:SYSTEMUTIL_CTX_ContextCreate() Failure! "));
                           status = SSM_STATUS_ERROR;
                       }
                       else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&g_SSM_client_id,f_SSMclient_ctx))
                       {
                            SSM_COMMON_DBG_ERROR(("SSM_API_Init:SYSTEMUTIL_HDL_CreateClient() Failure! "));
                            status = SSM_STATUS_ERROR;
                       }
                       else if(SSM_STATUS_OK != SSM_CLIENT_IPC_Open())
                       {
                            SSM_CLIENT_DBG_FATAL(("Failed to initialise IPC"));
                            status = SSM_STATUS_IPC_CREATE_FAILURE;
                       }
                       else
                       {
                            SSM_CLIENT_DBG_INFO(("Opened interface connection ok"));

                            if (sem_init(&serverHandleStaticStoreSemaphore, (int32_t)0, 0U) != 0)
                            {
                                 SSM_CLIENT_DBG_FATAL(("Failed to initialised serverHandleStaticStoreSemaphore semaphore"));
                                 status = SSM_STATUS_MSG_SEND_ERROR;
                            }
                            /* SEND GET SSM SERVER HANDLE MESSAGE */
                            else if( SSM_STATUS_OK !=  SendGetServerHandleMsg())
                            {
                                 SSM_CLIENT_DBG_FATAL(("Failed to send get server address message"));
                                 status = SSM_STATUS_MSG_SEND_ERROR;
                            }
                            else
                            {
                                fReferenceCount++;
                                status = SSM_STATUS_OK;
                            }
                        }
                    }
                }
            }
        }
        else
        {
            fReferenceCount++;
        }

        if (pthread_mutex_unlock(&fInitMutex) != 0)
        {
            status = SSM_STATUS_FATAL_INIT_FAILURE;
        }
    }


    return status;
}


/** @brief Create a component record object.
    @param[out] componentRecordHdl  Handle to the new component record object {HANDLE}
    @param[in] name Null terminated  String representing the component name.  Should be a maximum of SSM_API_ComponentRecord_MAX_NAME_LENGTH characters long {SIZENULL SIZECONST(SSM_API_ComponentRecord_MAX_NAME_LENGTH)}
    @param[in] ipcAddress Component  Address as returned from a call to IPC_SERVER_Create.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INPUT_PARAMETER_ERROR
    @return SSM_STATUS_MALLOC_ERROR
    @return SSM_STATUS_RECORD_NAME_ERROR
    @return SSM_STATUS_RECORD_IPC_ADDR_ERROR
    @return SSM_STATUS_ERROR
    @pre SSM client initialised.
    @post Component registered with SSM table.

    Create a component record object.  This is typically called by a component on startup to register itself in the SSM table.
    The record will not be added to the SSM's component table until SSM_API_ComponentRecord_Update is called.

    Reasons for failure:

    1. Failure to allocate memory for record structure or local IPC address.
    2. Failure to create new handle for record structure.


    Possible solutions to failures:

    1. Ensure current *.cfg files are present for each component.
    2. Ensure SSM client has been initialised.

    This is a BLOCKING method.

    @sa SSM_API_ComponentRecord_Update for an example component lifecycle.
*/

SYSTEM_STATUS SSM_API_ComponentRecord_Create(SSM_API_ComponentRecord_Hdl* componentRecordHdl, const uint8_t* name, const IPC_SERVER_Address * ipcAddress)
{

    size_t          length;
    uint8_t *       pbufferPtr;
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT * pComponentRecordPtr = NULL;
    SYSTEMUTIL_HDL_Handle_t systemutil_handle  = 0U;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_Create"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl=0x%p, name=0x%p, ipcAddress=0x%X",componentRecordHdl,name,ipcAddress));

    /* Lock thread durring the create operation */
    SSM_CLIENT_LockMutex();


    /* Do cursory NULL check on input pointers - could still blow up but this ist the best we can do */
    if(ipcAddress == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("NULL IPC address Pointer specified"));
        status = SSM_STATUS_INPUT_PARAMETER_ERROR;
    }
    else if(name == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("NULL name Pointer specified"));
        status = SSM_STATUS_INPUT_PARAMETER_ERROR;
    }
    else
    {
        /* Malloc memory for the component record */
        pComponentRecordPtr = SSM_malloc(SSM_CLI_RECORD_STRUCT_SIZE);
        if (pComponentRecordPtr == NULL)
        {
            SSM_CLIENT_DBG_ERROR(("error in SSM_malloc"));
            status = SSM_STATUS_MALLOC_ERROR;
        }
        else
        {
            /* Get next record handle and put in client part of system record handle*/
            pComponentRecordPtr->SSM_CLI_SystemRecordHandle = clientHandleStaticStore;
            clientHandleStaticStore += 1U;

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(g_SSM_client_id,pComponentRecordPtr, &systemutil_handle))
            {
                SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Create: Failed to create new Handle using SYSTEMUTIL_HDL_Create()!"));
                status = SSM_STATUS_FATAL;
            }
            else
            {

                /* Initialise Struct */
                pComponentRecordPtr->SSM_CLI_ClientRecordHandle = systemutil_handle; /* Client handle = record address */
                pComponentRecordPtr->SSM_CLI_PrivateDataPtr = NULL;
                pComponentRecordPtr->SSM_CLI_IpcAddrPtr = NULL;
                pComponentRecordPtr->SSM_CLI_RecordNamePtr = NULL;
                pComponentRecordPtr->SSM_CLI_PrivateDataLength = 0U;
                pComponentRecordPtr->SSM_CLI_RecordNameChanged = true;
                pComponentRecordPtr->SSM_CLI_IpcAddrChanged = true;
                pComponentRecordPtr->SSM_CLI_PrivateDataChanged = false;
                pComponentRecordPtr->SSM_CLI_IsSearchRecord = false;


                /* Get memory & store name */
                length = strlen((const char *)name);
                if((length + 1U) > SSM_API_ComponentRecord_MAX_NAME_LENGTH)
                {
                    /* If name is too big free up structure as it is invalid */
                    SSM_CLIENT_DBG_ERROR(("Record name too large "));
                    status =  SSM_STATUS_RECORD_NAME_ERROR;
                }
                else
                {
                    pbufferPtr = MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U, (uint32_t)length + 1U);
                    if (pbufferPtr == NULL)
                    {
                        SSM_CLIENT_DBG_ERROR(("Record name MALLOC failure"));
                        status = SSM_STATUS_MALLOC_ERROR ;
                    }
                    else
                    {
                        SSM_COMMON_StringCopy((char *)pbufferPtr, (const char *)name, length);
                        pbufferPtr[length]= 0U;
                        pComponentRecordPtr->SSM_CLI_RecordNamePtr = pbufferPtr;

                        /* Get memory & store the local IPC address - Don't need to bother with remote for now*/
                        length = strlen((char *)ipcAddress->localAddress);
                        if((length + 1U) > SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH)
                        {
                            SSM_CLIENT_DBG_ERROR(("IPC address name too large "));
                            status = SSM_STATUS_RECORD_IPC_ADDR_ERROR;
                        }
                        else
                        {
                            pbufferPtr = (uint8_t *)MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U, (uint32_t)length + 1U);
                            if (pbufferPtr == NULL)
                            {
                                SSM_CLIENT_DBG_ERROR(("IPC address MALLOC failure"));
                                status = SSM_STATUS_MALLOC_ERROR ;
                            }
                            else
                            {
                                pComponentRecordPtr->SSM_CLI_IpcAddrPtr = pbufferPtr;
                                SSM_COMMON_StringCopy((char *)pbufferPtr, (const char *)ipcAddress->localAddress, length);
                                pbufferPtr[length] = 0U;

                                /* Return Handle */

                                *componentRecordHdl = systemutil_handle;
#ifdef DBG_REC_ON
                                SSM_printComponentRecord((SSM_API_ComponentRecord_Hdl)pComponentRecordPtr);
#endif
                            }
                        }
                    }
                }
            }

            /* Delete record  and associated data if there is an error */
            if (status != SSM_STATUS_OK)
            {
                 /* Delete any attached arrays */
                 if (DeleteRecord(pComponentRecordPtr) != SSM_STATUS_OK)
                 {
                    SSM_CLIENT_DBG_ERROR(("error in DeleteRecord"));
                    status = SSM_STATUS_ERROR ;
                 }
                *componentRecordHdl = SSM_API_ComponentRecord_HANDLE_INVALID;
            }
        }
    }

    SSM_CLIENT_UnlockMutex();
    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}

/** @brief Get the name of a component.
    @param[in] componentRecordHdl Handle to the component record to access.
    @param[out] name Buffer into which will be copied the name of the component.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @pre Component record must be created.
    @post

    The buffer should be at least SSM_API_ComponentRecord_MAX_NAME_LENGTH characters long.

    Reasons for failure:

    1 Failure to lock/unlock handle.

    Possible solutions to failures:

    1.Ensure a valid handle is provided.

    This is a BLOCKING method.
*/

SYSTEM_STATUS SSM_API_ComponentRecord_GetIpcAddress(SSM_API_ComponentRecord_Hdl componentRecordHdl, uint8_t* ipcAddress)
{

    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT *    pRecordPtr;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_GetIpcAddress"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl=0x%X, ipcAddress=0x%p",componentRecordHdl,ipcAddress));

    SSM_CLIENT_LockMutex();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(componentRecordHdl,(void**)&pRecordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_GetIpcAddress: Failed to lock Handle using SYSTEMUTIL_HDL_lockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(componentRecordHdl))
    {
        SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_GetIpcAddress: Failed to unlock Handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* check record for validity of component Record handle */
    else if (pRecordPtr->SSM_CLI_ClientRecordHandle != componentRecordHdl)
    {
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
        SSM_CLIENT_DBG_ERROR(("inconsistent Handle 0x%X ",componentRecordHdl));
    }
    /* Do cursory NULL check on input pointers - could still blow up but this ist the best we can do */
    else if(ipcAddress == NULL)
    {
         SSM_CLIENT_DBG_ERROR(("NULL IPC address Pointer specified"));
         status = SSM_STATUS_INPUT_PARAMETER_ERROR;
    }
    else
    {
         SSM_COMMON_StringCopy((char *)ipcAddress,
                               (const char *)pRecordPtr->SSM_CLI_IpcAddrPtr,
                               SSM_API_ComponentRecord_MAX_NAME_LENGTH - 1U);
    }


    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/** @brief Get the name of a component.
    @param[in] componentRecordHdl Handle to the component record to access.
    @param[out] name Buffer into which will be copied the name of the component.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @pre Component record must be created.
    @post
    The buffer should be at least SSM_API_ComponentRecord_MAX_NAME_LENGTH characters long.

    Reasons for failure:

    1 Failure to lock/unlock handle.

    Possible solutions to failures:

    1.Ensure a valid handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_GetName(SSM_API_ComponentRecord_Hdl componentRecordHdl, uint8_t* name)
{

    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT *    pRecordPtr;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_GetName"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl=0x%X, name=0x%p",componentRecordHdl,name));

    SSM_CLIENT_LockMutex();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(componentRecordHdl,(void**)&pRecordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_GetName: Failed to lock handle using SYSTEMUTIL_HDL_LockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }

    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(componentRecordHdl))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_GetName: Failed to unlock Handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(pRecordPtr->SSM_CLI_ClientRecordHandle != componentRecordHdl)
    {
       SSM_CLIENT_DBG_ERROR(("Inconsistent Handle 0x%X ",componentRecordHdl));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else
    {
       /* The 3rd parameter is supposed to be the max lengh of "name", which is
        * defined by the caller of this interface. Most of time it is around the
        * size of SSM_API_ComponentRecord_MAX_NAME_LENGTH. Be careful it CAN vary. */
       SSM_COMMON_StringCopy( (char *)name,
                              (const char *)pRecordPtr->SSM_CLI_RecordNamePtr,
                              SSM_API_ComponentRecord_MAX_NAME_LENGTH - 1U);
    }


    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}




/** @brief Set private data for a component.
    @param[in] componentRecordHdl  Handle to the component record object to modify.
    @param[in] privateDataLength  Size of the private data to store.  Should be less than SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH {SIZECONST(SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH)}
    @param[in] privateData  Pointer to memory buffer containing the private data to copy.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @return SSM_STATUS_INPUT_PARAMETER_ERROR
    @return SSM_STATUS_PRIVATE_DATA_TRUCATED_WARNING
    @return SSM_STATUS_MALLOC_ERROR
    @pre  Create a component record and populate data buffer for adding to the component record.
    @post Private data for component record will be set.

    Set private data for a component.  Private data allows components to advertise additional state information about themselves.  For example,
    a component that records video to disk might store free disk space and resource information in private data:

    @code
    typedef struct
    {
        int freeSpace;
        int freeRecordingResources;
    } RecorderPrivateData;

    ...

    void UpdateMyPrivateData(RecorderPrivateData* data)
    {
        SSM_API_ComponentRecord_SetPrivateData(myHandle, sizeof(*data), (void*)data);
        SSM_API_ComponentRecord_Update(myHandle);
    }
    @endcode

    Reasons for failure:

    1.Failure to lock/unlock handle.
    2.Private data buffer provided is empty.
    3.Private data length too large.

    Possible solutions to failures:

    1.Ensure a valid handle is provided.
    2.Populate private data buffer.
    3.Ensure data length is NOT greater than MAX PRIVATE DATA LENGTH.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_SetPrivateData(SSM_API_ComponentRecord_Hdl componentRecordHdl, size_t privateDataLength, const uint8_t* privateData)
{

    SYSTEM_STATUS  status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT *    pRecordPtr;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_SetPrivateData"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl= 0x%X, privateDataLength=0x%X, privateData=0x%p",componentRecordHdl,privateDataLength, privateData));

    SSM_CLIENT_LockMutex();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(componentRecordHdl,(void**)&pRecordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_SetPrivateData: Failed to lock handle using SYSTEMUTIL_HDL_LockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(componentRecordHdl))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_SetPrivateData: Failed to Unlock handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* If Handle doesn't match exit with error */
    else if (pRecordPtr->SSM_CLI_ClientRecordHandle != componentRecordHdl)
    {
        SSM_CLIENT_DBG_ERROR(("specified Handle 0x%X does not match record contents",componentRecordHdl));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Do cursory NULL check on input pointers - could still blow up but this ist the best we can do */
    else if(privateData == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("NULL private data Pointer specified"));
        status = SSM_STATUS_INPUT_PARAMETER_ERROR;
    }
    else if (privateDataLength == 0U)
    {
        SSM_CLIENT_DBG_ERROR(("ZERO data length specified"));
        status = SSM_STATUS_INPUT_PARAMETER_ERROR;
    }
    else
    {
        /* Test data length specified - exit if exceeds buffer */
        if(privateDataLength > SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH)
        {
            SSM_CLIENT_DBG_WARN(("Handle %lu  specified Data length exceeds buffer",componentRecordHdl));
            privateDataLength = SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH;
            status = SSM_STATUS_PRIVATE_DATA_TRUCATED_WARNING;
        }

        /* If data buffer size has increased then get a new buffer - else just reuse the old one */
        if ( privateDataLength > pRecordPtr->SSM_CLI_PrivateDataLength)
        {
            /* If NULL then  we don't have any data to free */
            if(pRecordPtr->SSM_CLI_PrivateDataPtr != NULL)
            {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pRecordPtr->SSM_CLI_PrivateDataPtr))
                {
                    SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_MALLOC_ERROR;
                }
            }

            if (status != SSM_STATUS_MALLOC_ERROR)
            {
                /* Get a new buffer for private data - make it 1 bigger just in case !! */
                pRecordPtr->SSM_CLI_PrivateDataPtr = MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U, (uint32_t)privateDataLength + 1U);
                if(pRecordPtr->SSM_CLI_PrivateDataPtr == NULL)
                {
                    SSM_CLIENT_DBG_ERROR(("malloc error"));
                    status = SSM_STATUS_MALLOC_ERROR;
                }
            }
        }

        if (status != SSM_STATUS_MALLOC_ERROR)
        {
            /* Store the private data */
            memcpy( pRecordPtr->SSM_CLI_PrivateDataPtr,(const char *)privateData, privateDataLength );
            pRecordPtr->SSM_CLI_PrivateDataLength = (uint16_t)privateDataLength;
            pRecordPtr->SSM_CLI_PrivateDataChanged = true;
#ifdef DBG_REC_ON
            SSM_printComponentRecord((SSM_API_ComponentRecord_Hdl)pRecordPtr);
#endif
        }
    }

    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/** @brief Get the private data for a component.
    @param[in] componentRecordHdl Handle to the component record to access.
    @param[in] privateDataLength Maximum number of bytes that will be copied to the privateDataBuffer.
    @param[out] privateDataBuffer Buffer into which the private data will be copied.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @return SSM_STATUS_NO_DATA_WARNING
    @pre Ensure private data has been set in the component record.
    @post

    Get the private data for a component.

    @sa SSM_API_ComponentRecord_SetPrivateData

    Reasons for failure:

    1.Failure to lock/unlock handle.
    2.No private data in component record.

    Possible solutions to failures:

    1.Ensure a valid handle is provided.
    2.Populate private data using SSM_API_ComponentRecord_SetPrivateData();

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_GetPrivateData(SSM_API_ComponentRecord_Hdl componentRecordHdl, size_t privateDataLength, uint8_t* privateDataBuffer)
{

    size_t    maxLength= privateDataLength;

    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT *    pRecordPtr;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_GetPrivateData"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl=0x%X, privateDataLength=0x%X, privateDataBuffer=0x%p",componentRecordHdl,privateDataLength, privateDataBuffer));

    SSM_CLIENT_LockMutex();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(componentRecordHdl,(void**)&pRecordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_GetPrivateData: Failed to lock handle using SYSTEMUTIL_HDL_LockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(componentRecordHdl))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_GetPrivateData: Failed to unlock handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (pRecordPtr->SSM_CLI_ClientRecordHandle != componentRecordHdl)
    {
       SSM_CLIENT_DBG_ERROR(("Handle 0x%X does not match",componentRecordHdl));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (pRecordPtr->SSM_CLI_PrivateDataPtr == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("Handle %lu has no private data",componentRecordHdl));
        status = SSM_STATUS_NO_DATA_WARNING;
    }
    /* Transfer the minimum amount of info */
    else
    {
       if (maxLength > pRecordPtr->SSM_CLI_PrivateDataLength)
       {
          maxLength = pRecordPtr->SSM_CLI_PrivateDataLength;
       }

       /* Copy the data */
       memcpy(privateDataBuffer, pRecordPtr->SSM_CLI_PrivateDataPtr, maxLength);
    }


    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}


/** @brief Store an updated component record in the SSM's component table.
    @param[in] componentRecordHdl  Handle to the component record to store.
    @return SSM_STATUS_OK
    @return SSM_STATUS_NO_SERVER_HANDLE_ERROR
    @pre Create the component record
    @post Component record stored within component table.

    Store the updated component record in the SSM's component table.  This is necessary to store any new records or
    changes to existing records.  It also triggers communication to update other SSMs on the network.  It is possible
    to make several changes to a record and then call SSM_API_ComponentRecord_Update once to update the table with all
    preceding changes atomically.  Any changes will not be visible to other components until SSM_API_ComponentRecord_Update
    is called.

    The following example shows the typical lifecycle of a component:

    @code
    #include "ssm_api_componentrecord.h"

    static SSM_API_ComponentRecord_Hdl myHandle;
    static uint8_t localAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];
    static uint8_t networkAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];

    // initialisation of IPC
    ...

    SSM_API_ComponentRecord_Create(&myHandle, "MyComponent", localAddress);
    SSM_API_ComponentRecord_Update(&myHandle);

    // initialisation of the rest of the component
    ...

    SSM_API_ComponentRecord_Update(&myHandle);

    // main loop
    ...

    // Closing down
    ...

    SSM_API_ComponentRecord_Update(&myHandle);

    // Tidying up
    ...

    SSM_API_ComponentRecord_Delete(&myHandle);
    @endcode

    Reasons for failure:

    1.Failure to lock/unlock handle.
    2.Failure to allocate memory for message buffer.
    3.Failure to send update message to the server.

    Possible solutions to failures:

    1.Ensure a valid handle is provided.
    2.Ensure current *.cfg files are included with project.
    3.Ensure SPM client is initialised

    This is a BLOCKING method.

*/

SYSTEM_STATUS SSM_API_ComponentRecord_Update(SSM_API_ComponentRecord_Hdl componentRecordHdl)
{
    uint8_t *       pMessagePtr = NULL;
    uint8_t *       pPayloadPtr = NULL;
    uint16_t        payloadSize = 0U;
    uint16_t        messageSize = 0U;
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    IPC_MessageId   msgId;
    SSM_CLI_PRIVATE_RECORD_STRUCT *   recordPtr;
    struct timespec absTime;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_Update"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl=0x%X",componentRecordHdl));

    /* Add to deliver first code drop - no server available */

    SSM_CLIENT_LockMutex();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(componentRecordHdl,(void**)&recordPtr))
    {
          SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Create: Failed to create new Handle using SYSTEMUTIL_HDL_LockHandle()!"));
          status = SSM_STATUS_NO_SERVER_HANDLE_ERROR;
    }

    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(componentRecordHdl))
    {
          SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_Update: Failed to Unlock handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
          status = SSM_STATUS_NO_SERVER_HANDLE_ERROR;
    }
    /* Test Server Handle - if still 0 havn't got an update from server so return error */
    else if (SSM_CLIENT_Get_serverHandleStaticStore() == 0U)
    {
        SSM_CLIENT_DBG_WARN(("Update error Server Handle not yet received. Waiting for it..."));

        /* pending on the semaphore with a timeout until we've got the SERVER ID from the server */
        (void)clock_gettime(CLOCK_REALTIME , &absTime);

        absTime.tv_sec += SSM_CLIENT_WAITING_FOR_SERVER_HANDLE_TIMEOUT;

        if (0 != sem_timedwait(&serverHandleStaticStoreSemaphore, &absTime))
        {
            status = SSM_STATUS_NO_SERVER_HANDLE_ERROR;
        }
        else
        {
            SSM_CLIENT_DBG_INFO(("got the serverHandleStaticStoreSemaphore!"));
        }
    }
    else
    {
        SSM_CLIENT_DBG_INFO(("Server handle already received!"));
    }

    if (status != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("Update error Server Handle not received."));
        status = SSM_STATUS_NO_SERVER_HANDLE_ERROR;
    }
    /* If Handle doesn't match exit with error */
    else if (recordPtr->SSM_CLI_ClientRecordHandle != componentRecordHdl)
    {
        SSM_CLIENT_DBG_ERROR(("Inconsistent Handle 0x%X ",(int)componentRecordHdl));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }

    /* Get payload buffer size */
    else if ((status = GetRecordMsgPayloadSize(componentRecordHdl, &payloadSize)) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("GetRecordMsgPayloadSize failed on Handle 0x%X ",(int)componentRecordHdl));
    }
    /* Get a message buffer */
    else if ((status =  SSM_MESSAGE_AllocateMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle,
                                                          payloadSize,
                                                          &messageSize,
                                                          &pMessagePtr,
                                                          &pPayloadPtr)) != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("SSM_MESSAGE_AllocateMessageBuffer failed on Handle 0x%X ",(int)componentRecordHdl));
    }
    else
    {
        SSM_CLIENT_DBG_INFO(("ALLOCATED PAYLOAD SIZE %d  component 0x%X",payloadSize, (int)componentRecordHdl));

        /* Setup the payload */
        if ((status = PopulateUpdateMessage(componentRecordHdl, pMessagePtr, pPayloadPtr, payloadSize)) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("PopulateUpdateMessage failed on Handle 0x%X ",(int)componentRecordHdl));
        }
        else
        {
            /* Send the message */
            msgId = SSM_CLIENT_GetIPCMsgId();

            if ((status = SSM_CLIENT_SendMessageToServer(pMessagePtr, messageSize,msgId)) != SSM_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("Failed to send message to ssm_search_interface"));
            }
        }

        /* Free up the message buffer if memory allocated*/
        if (SSM_MESSAGE_FreeMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle, pMessagePtr) != SSM_STATUS_OK)
        {
            SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_FreeMessageBuffer"));
        }
    }

    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/** @endcond */

/**@cond PUBLIC_API */

/** @brief Delete a component record.
    @param[in] componentRecordHdl  Handle to the component record to delete.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @pre Ensure search record has been created and SSM component table updated.
    @post Search record will be removed from SSM component table.

    Delete a component record.  This is typically called by a component just before it exits to remove its record from the SSM table.

    The component is deleted from the SSM's component table immediately; there is no need to call SSM_API_ComponentRecord_Update.  The
    component record handle will become invalid after this function is called.

    Reasons for failure:

    1.Failure to lock/unlock handle.
    2.Failure to delete a non-search record.
    3.Failure to remove record from memory.

    Possible solutions to failures:

    1.Ensure a valid handle is provided.
    2.Provide a handle to a search record.
    3.Ensure current *.cfg files are included with project.
    4.Ensure SPM client is initialised

    This is a BLOCKING method.
*/

SYSTEM_STATUS SSM_API_ComponentRecord_Delete(SSM_API_ComponentRecord_Hdl componentRecordHdl)
{

    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_PRIVATE_RECORD_STRUCT * pRecordPtr;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_ComponentRecord_Delete"));

    SSM_CLIENT_DBG_PARAMS(("componentRecordHdl=0x%X",componentRecordHdl));

    SSM_CLIENT_LockMutex();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(componentRecordHdl,(void**)&pRecordPtr))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_Delete: Failed to lock handle in SYSTEMUTIL_HDL_LockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(componentRecordHdl))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_ComponentRecord_Delete: Failed to Unlock handle in SYSTEMUTIL_HDL_UnlockHandle()!"));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Check handle consitency */
    else if (componentRecordHdl != pRecordPtr->SSM_CLI_ClientRecordHandle)
    {
       SSM_CLIENT_DBG_ERROR(("inconsistent handle 0x%X specified", (int)componentRecordHdl));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Check if we are trying to delete a search record */
    else if (pRecordPtr->SSM_CLI_IsSearchRecord == true)
    {
       SSM_CLIENT_DBG_ERROR(("unable to delete - handle to a search record 0x%X specified", (int)componentRecordHdl));
       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Send a delete message to the Server - if this fails don't delete client record just report error */
    else if ((status = SendDeleteMessage(componentRecordHdl)) != SSM_STATUS_OK)
    {
       SSM_CLIENT_DBG_ERROR(("SendDeleteMessage failed"));
    }
    else if(SYSTEMUTIL_HDL_Destroy(componentRecordHdl) !=SYSTEMUTIL_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("Error in SYSTEMUTIL_HDL_Destroy"));
        status = SSM_STATUS_FATAL_MALLOC_FAILURE;
    }
    /* Delete any attached arrays */
    else if((status = DeleteRecord( pRecordPtr)) != SSM_STATUS_OK)
    {
       SSM_CLIENT_DBG_ERROR(("error in DeleteRecord"));
    }
    else
    {
       SSM_CLIENT_DBG_INFO(("component 0x%X deleted!", componentRecordHdl));
    }

    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/**@endcond */

/**@cond PUBLIC_API */

/**@brief Terminate the SSM client.
   @return SSM_STATUS_OK
   @return SSM_STATUS_FATAL_TERM_FAILURE
   @pre  SSM client has been initialised.
   @post SSM memory pool terminated along with IPC client.

   Initialise diag, memman, IPC and systemutil interfaces and also create SSM_client memory pool.

   Reasons for failure:

    1. Failed to destroy systemutil_hdl client id.
    2. Failed to close systemutil_hdl API.
    3. Failed to close IPC client.

    Possible solutions to failures:

    1. Ensure SSM Client has been initialised.

    This is a BLOCKING method.
*/


SYSTEM_STATUS SSM_API_Term(void)
{
    SYSTEM_STATUS status = SSM_STATUS_FATAL_TERM_FAILURE;

    SSM_CLIENT_LockMutex();

    if(fReferenceCount == 0U)
    {
        status = SSM_STATUS_FATAL_TERM_FAILURE;
    }
    else
    {
        SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_Term"));
        SSM_CLIENT_DBG_PARAMS(("void"));

        if(fReferenceCount == 1U)
        {
            SSM_CLIENT_Set_serverHandleStaticStore(0U);

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_DestroyClient(g_SSM_client_id))
            {
                SSM_CLIENT_DBG_ERROR(("Failed to destroy the ssm client handle ID."));
            }
            else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_Term())
            {
                SSM_CLIENT_DBG_ERROR(("Failed to terminate SystemUtil_HDL interface."));
            }
            else if(SYSTEMUTIL_CTX_ContextDestroy(f_SSMclient_ctx) !=SYSTEMUTIL_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("Failed to destroy systemUtil_ctx"));
            }
            else if(SSM_CLIENT_IPC_Close() != SSM_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("Failed in call to SSM_CLIENT_IPC_Close()"));
            }
            else if(sem_destroy(&serverHandleStaticStoreSemaphore)!=0)
            {
                SSM_CLIENT_DBG_FATAL(("Failed to destroy serverHandleStaticStoreSemaphore semaphore"));
            }
            else if(gpSSM_CLIENT_MemoryPoolHandle !=NULL)
            {
                if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(gpSSM_CLIENT_MemoryPoolHandle))
                {
                    SSM_CLIENT_DBG_ERROR(("Failed to destroy the SSM CLIENT memory pool"));
                }
                else
                {
                    gpSSM_CLIENT_MemoryPoolHandle = NULL;
                    SSM_CLIENT_DBG_INFO(("SSM CLIENT Memory pool destroyed!"));

                    SSM_CLIENT_DBG_FN_EXIT(status);

                    if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_UnregisterTraceSegment(g_DiagClientSegId))
                    {
                        SSM_CLIENT_DBG_ERROR(("Failed to unregister with DIAG"));
                    }
                    else
                    {
                        if (SSM_COMMON_DiagTerm() == SSM_STATUS_OK)
                        {
                            fReferenceCount--;
                            status = SSM_STATUS_OK;
                        }
                    }
                }
            }
            else
            {
                /* MISRA */
            }
        }
        else
        {
            fReferenceCount--;
            SSM_CLIENT_DBG_INFO(("SSM Client Reference count=%d", fReferenceCount));
            SSM_CLIENT_DBG_FN_EXIT(status);
            status = SSM_STATUS_OK;
        }
    }
    SSM_CLIENT_UnlockMutex();

    return status;
}
/**@endcond */


/** @}
  * End of group SSM_API_COMPONENT_RECORD belonging
  */

/** @}
  * End of group SSM_API belonging
  */


/*########################## TEST FUNCTIONS #####################################*/

/** @brief PrintComponentRecord for use in tracing record creation and deletion
  * @param[in] componentRecordHdl handle of record to display
  * @return nothing
  */
#if 0
void SSM_printComponentRecord(SSM_API_ComponentRecord_Hdl componentRecordHdl)
{

    SSM_CLI_PRIVATE_RECORD_STRUCT * pRecordPtr = NULL;
    pRecordPtr = (SSM_CLI_PRIVATE_RECORD_STRUCT *)componentRecordHdl;
#ifdef SSM_CLIENT_DBG_INFO_ON
    char function[] = "SSM_API_ComponentRecord_Delete()";
#endif

    SSM_CLIENT_DBG_FN_ENTRY(("%s", function));

    SSM_CLIENT_DBG_INFO(("CLIENT ComponentRecord Handle = 0x%X",(int)pRecordPtr->SSM_CLI_ClientRecordHandle));
    SSM_CLIENT_DBG_INFO(("SYSTEM_ComponentRecord_Hdl    = 0x%X",(int)pRecordPtr->SSM_CLI_SystemRecordHandle));
    SSM_CLIENT_DBG_INFO(("ComponentRecord name          = %s", pRecordPtr->SSM_CLI_RecordNamePtr));
    SSM_CLIENT_DBG_INFO(("IPC Address                   = %s", pRecordPtr->SSM_CLI_IpcAddrPtr));
    SSM_CLIENT_DBG_INFO(("Private Data                  = %s", pRecordPtr->SSM_CLI_PrivateDataPtr));
    SSM_CLIENT_DBG_INFO(("Private Data Length           = %d", pRecordPtr->SSM_CLI_PrivateDataLength));
    SSM_CLIENT_DBG_INFO(("Record Name Changed           = %u", pRecordPtr->SSM_CLI_RecordNameChanged));
    SSM_CLIENT_DBG_INFO(("IPC Address Changed           = %u", pRecordPtr->SSM_CLI_IpcAddrChanged));
    SSM_CLIENT_DBG_INFO(("Record Name Changed           = %u", pRecordPtr->SSM_CLI_PrivateDataChanged));

    SSM_CLIENT_DBG_FN_EXIT(0);

}
#endif


