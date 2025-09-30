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

    Description:    This file contains the functionality necessary to support
                    the SSM server interface


    Change History

    Date        Author      Description
    07/04/06    N. Garbett  Added header to file
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/


#include <stdlib.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "ssm_CommonPrivateHeader.h"
#include "ssm_common.h"
#include "ssm.h"
#include "ssm_init.h"
#include "ipc_server.h"
#include "systemitc_api.h"
#include <ssm_server.h>
#include <ssm_server_search.h>
#include "memman_api.h"
#include "ssm_message.h"
#include "ssm_tlv.h"
#include "ipc_server.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "ssm_debug.h"
#include "ssm_pthread.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

#ifdef SSM_COMPONENT_TEST
#define SSM_PRIVATE
#else
#define SSM_PRIVATE static
#endif

SYSTEM_STATUS SSM_GetVersionString(char *pStaticVersionString)
{
	return SSM_STATUS_OK;
}


#define SSM_SERVER_DIAG_NAME    "SSM_SERVER"


/* @brief define for the word alignment */
#define SSM_PAYLOAD_WORD_ALIGNED (4U)

/* difference two pointers */
#define SSM_PTR_DIFF(p1,p2)   (SSM_PTR_TO_INT(p1) - SSM_PTR_TO_INT(p2))

/* @brief Global SSM_SERVER pointer to the Server ITC Queue */
static SYSTEMITC_API_QUEUE* gpSSM_Server_Queue = NULL;

/* @brief Global SSM_SERVER memory pool handle pointer */
MEMMAN_API_MemoryPoolHandle *gpSSM_SERVER_MemoryPoolHandle = NULL;
SYSTEMUTIL_CTX_Context g_ssm_server_ctx = NULL;
SYSTEMUTIL_CTX_Context g_ssm_server_xml_ctx = NULL;

/*  ######################################################## */


/*########################## LOCAL VARIABLE DECLARATIONS ###################*/

/** @brief IPC server address */
static IPC_SERVER_Address gSSMIPCServerAddress;

/* ######################### LOCAL FUNCTIONS ################################################## */
static SYSTEM_STATUS SSM_SERVER_SystemUtil_FreeStaticP(void *ptr);
static void* SSM_SERVER_SystemUtil_AllocStaticP(uint32_t size);
static int SSM_SERVER_SystemUtil_PrintMsg(const char *msg);
static int SSM_SERVER_SystemUtil_PrintError(const char *msg);

static void* SSM_Init(void* handle);
static void * SSM_SERVER_Task(const void* arg);
static void* SSM_Prepare(void* handle);
static void* SSM_Activate(void* handle);
static void* SSM_ChangeToStandby(void* handle);
static void* SSM_ChangeToPVR(void* handle);
static void* SSM_Terminate(void* handle);
static SYSTEM_STATUS SSM_SendRunLevelMessageToQueue(uint32_t handle, SSM_MESSAGE_TYPE msgType);
static SYSTEM_STATUS SSM_ResourceCleanup(void);
static SYSTEM_STATUS SSM_RunLevelRequest(SsmRunLevelRequest newstate,
                                   uint32_t handle);

/** @brief IPC server handle */
static IPC_SERVER_Handle gSSMIPCServerHandle;

/*Thread object for thread generation and management*/
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
extern SYSTEMUTIL_THR_Thread_t f_ssm_main_thread;
#else
static SYSTEMUTIL_THR_Thread_t f_ssm_main_thread = SYSTEMUTIL_THR_INITIALIZER;
#endif

/*########################## PRIVATE FUNCTION FORWARD DECLARATIONS ##########*/

/** @brief Initialise diagnostics for the ssm server
  */
static SYSTEM_STATUS SSM_SERVER_DiagInit(void);

/** @brief Process the get server handle request and return the next handle to the
  * requesting client
  * [in] IPC handle of the client from which the message was received
  * @return IPC_SERVER_Handle
  */
static SYSTEM_STATUS ProcessServerHandleRequest(IPC_ConnectionHandle nIPCConnHandle);

/** @brief Get the Server IPC message ID
  * @param[in] nothing
  * @return Unique Message Id
  *
  */
static IPC_MessageId SSM_SERVER_GetIPCMsgId(void);

/** @brief get the handle of the  message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @param[out] recordHandle The record handle specified in the incoming message
  * @return SSM_STATUS_OK if record handle is found else returns SSM_STATUS_INAVLID_HANDLE_ERROR?
  *
  */
SSM_PRIVATE SYSTEM_STATUS SSM_SERVER_GetRecordHandle(uint8_t * messagePtr,
                                                uint16_t messageLen,
                                                SSM_ComponentRecord_Hdl * recordHandle );

/** @brief process update message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK - record updated ok
  * @return SSM_STATUS_TLV_DECODE_ERROR - error decoding a TLV from the message
  * @return SSM_STATUS_BAD_PARAMETER_WARNING - bad parameter in message
  *
  */
SSM_PRIVATE SYSTEM_STATUS SSM_SERVER_ProcessRecordUpdate(uint8_t * messagePtr, uint16_t messageLen);

/** @brief Process the record delete message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK if record handle is found else returns SSM_STATUS_INAVLID_HANDLE_ERROR?
  *
  */
SSM_PRIVATE SYSTEM_STATUS SSM_SERVER_ProcessRecordDelete(uint8_t * messagePtr, uint16_t messageLen);


/** @brief process search message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK - search processed ok
  * @return SSM_STATUS_MALLOC_ERROR - memory allocation error
  * @return SSM_STATUS_BAD_MSG_FORMAT_ERROR - bad message passed in
  *
  */
static SYSTEM_STATUS SSM_SERVER_ProcessSearch(uint8_t * messagePtr,
                                              IPC_ConnectionHandle ipcConnectionHandle);


/* ####################################### LOCAL FUNCTIONS ##################### */

/** @brief Initialise diagnostics for the ssm server
  */
static SYSTEM_STATUS SSM_SERVER_DiagInit(void)
{
    SYSTEM_STATUS           status = SSM_STATUS_OK;
    DIAG_LOG_uiSegmentId_t  serverDiagSegId = 0U;

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        status = SSM_STATUS_FATAL_INIT_FAILURE;
    }
    else
    {
        status = DIAG_LOG_RegisterTraceSegment(SSM_SERVER_DIAG_NAME,
                                               (uint32_t)strlen(SSM_SERVER_DIAG_NAME),
                                               NULL,
                                               &serverDiagSegId);

        if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
           (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
           (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
           (status == DIAG_LOG_STATUS_SUCCESS))
        {
            SSM_DEBUG_SetServerDiagSegId(serverDiagSegId);
            status = SSM_STATUS_OK;
        }
        else
        {
            status = SSM_STATUS_FATAL_INIT_FAILURE;
        }

    }

    return status;
}


/** @brief process search message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK - search processed ok
  * @return SSM_STATUS_MALLOC_ERROR - memory allocation error
  * @return SSM_STATUS_BAD_MSG_FORMAT_ERROR - bad message passed in
  *
  */
static SYSTEM_STATUS SSM_SERVER_ProcessSearch(uint8_t * messagePtr,
                                              IPC_ConnectionHandle ipcConnectionHandle)
{
    SYSTEM_STATUS              status = SSM_STATUS_OK;
    SSM_Search_Hdl             searchHandle;
    uint32_t                   serialisedSearchHandle;
    SSM_SEARCH_CRITERIA_STRUCT searchCriteria;
    SSM_TLV_STRUCT             tlvStruct;
    uint8_t *                  pMessageData = messagePtr;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_ProcessSearch"));

    /* init search criteria */
    searchCriteria.SSM_SearchCriteriaHandle = 0U;
    searchCriteria.SSM_NamePtr = NULL;
    searchCriteria.SSM_NameLength = 0U;
    searchCriteria.SSM_SearchOnName = false;

    SSM_SERVER_DBG_INFO(("Got an SSM_SEARCH message"));

    pMessageData = SSM_TLV_Decode(pMessageData, &tlvStruct);

    if ((tlvStruct.type == SSM_TLV_SEARCH_HANDLE) && (tlvStruct.length == sizeof(SSM_Search_Hdl)))
    {
        memcpy(&serialisedSearchHandle, tlvStruct.dataPtr, (size_t)sizeof(uint32_t));
        searchHandle = ntohl(serialisedSearchHandle);
        SSM_SERVER_DBG_INFO(("Got search handle = %lu", searchHandle));
        SSM_SERVER_DBG_INFO(("get search criteria TLV"));

        pMessageData = SSM_TLV_Decode(pMessageData, &tlvStruct);
        if (tlvStruct.type == SSM_TLV_COMPONENT_RECORD_NAME_DATA)
        {
            if (tlvStruct.length > 0U)
            {
                searchCriteria.SSM_SearchOnName = true;
            }

            SSM_SERVER_DBG_INFO(("tlvStruct.length = %lu", tlvStruct.length));

            searchCriteria.SSM_NamePtr = (uint8_t*)MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U,
                                                                           (uint32_t)tlvStruct.length);
            if (searchCriteria.SSM_NamePtr == NULL)
            {
                SSM_SERVER_DBG_ERROR(("MEMMAN_API_AllocStaticP failed"));
                status = SSM_STATUS_MALLOC_ERROR;
            }
            else
            {
                memcpy((void*)searchCriteria.SSM_NamePtr, (void*)tlvStruct.dataPtr, (size_t)tlvStruct.length);

                SSM_SERVER_DBG_INFO(("Got search criteria, name = %s", searchCriteria.SSM_NamePtr));
                /* carry out search */
                status = SSM_SERVER_SearchDatabase(searchHandle, &searchCriteria, ipcConnectionHandle);

                /* free malloc'd memory for search criteria */
                if (MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                                   searchCriteria.SSM_NamePtr))
                {
                    SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_MALLOC_ERROR;
                }
            }
        }
        else
        {
            SSM_SERVER_DBG_ERROR(("BAD COMPONENT NAME FOUND"));
            status = SSM_STATUS_BAD_MSG_FORMAT_ERROR;
        }
    }
    else
    {
        SSM_SERVER_DBG_INFO(("BAD SEARCH HANDLE FOUND"));
        status = SSM_STATUS_BAD_MSG_FORMAT_ERROR;
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/** @brief process update message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK - record updated ok
  * @return SSM_STATUS_TLV_DECODE_ERROR - error decoding a TLV from the message
  * @return SSM_STATUS_BAD_PARAMETER_WARNING - bad parameter in message
  *
  */
SSM_PRIVATE SYSTEM_STATUS SSM_SERVER_ProcessRecordUpdate(uint8_t * messagePtr, uint16_t messageLen)
{
    uint8_t *                       pMsgPtr = messagePtr;
    SSM_TLV_STRUCT                  tlvStruct;
    SYSTEM_STATUS                   status = SSM_STATUS_OK;
    SSM_SVR_PRIVATE_RECORD_STRUCT * recordPtr = NULL;
    SSM_ComponentRecord_Hdl         recordHandle = 0U;
    bool                            isThisNewRecord = false;
    bool                            nameAddedOk = false;
    bool                            ipcAddrAddedOk = false;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_ProcessRecordUpdate"));

    /* Find the record handle that the message relates to */
    if ((status=SSM_SERVER_GetRecordHandle(messagePtr, messageLen, &recordHandle )) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("get record handle failure"));
    }
    else
    {
        /* See if the record already exists - if not create a new record and insert it */
        if ((status = SSM_InsertRecord(recordHandle, &recordPtr, &isThisNewRecord)) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error inserting record"));
        }

        /* Populate structure
         * Relational or subtract operator applied to pointers because the two pointers point
         * to the same array
         */
        while ( (SSM_PTR_DIFF(pMsgPtr,messagePtr) < messageLen)  && ( status == SSM_STATUS_OK) )
        {
            /* Decode next TLV - get a NULL if it fails */
            if ((pMsgPtr = SSM_TLV_Decode(pMsgPtr, &tlvStruct))== NULL)
            {
                status = SSM_STATUS_TLV_DECODE_ERROR;
                break;
            }

            /* Decode and process */
            switch(tlvStruct.type)
            {

                case SSM_TLV_COMPONENT_RECORD_DATA:
                    break;

                case SSM_TLV_COMPONENT_RECORD_NAME_DATA:
                    if (isThisNewRecord == false)
                    {
                        /* should not have a component name if this is not a new record */
                        SSM_SERVER_DBG_ERROR(("This is NOT a new record, so we should not be changing the name"));
                        status = SSM_STATUS_BAD_PARAMETER_WARNING;
                        break;
                    }

                    if((status = SSM_StoreRecordName(recordHandle, recordPtr,tlvStruct.length, tlvStruct.dataPtr)) != SSM_STATUS_OK)
                    {
                        SSM_SERVER_DBG_ERROR(("Store record nam: %s in Record %lu failed ",
                                             tlvStruct.dataPtr,recordHandle));
                    }
                    else
                    {
                        nameAddedOk = true;
                    }
                    break;

                case SSM_TLV_COMPONENT_IPC_ADDRESS_DATA:
                    if (isThisNewRecord == false)
                    {
                        /* should not have a component name if this is not a new record */
                        SSM_SERVER_DBG_ERROR(("This is NOT a new record, so we should not be changing the ipc addr"));
                        status = SSM_STATUS_BAD_PARAMETER_WARNING;
                        break;
                    }

                    if((status = SSM_StoreIPCAddress(recordHandle, recordPtr,tlvStruct.length, tlvStruct.dataPtr)) != SSM_STATUS_OK)
                    {
                        SSM_SERVER_DBG_ERROR(("Store record IPC Address: %s in Record %lu failed ",
                                             tlvStruct.dataPtr,recordHandle));
                    }
                    else
                    {
                        ipcAddrAddedOk = true;
                    }
                    break;

                case SSM_TLV_COMPONENT_PRIVATE_DATA:
                    if((status = SSM_StorePrivateData(recordHandle, recordPtr,tlvStruct.length, tlvStruct.dataPtr)) != SSM_STATUS_OK)
                    {
                        SSM_SERVER_DBG_ERROR(("Update private data in Record %lu failed ",
                                             recordHandle));
                    }
                    break;

                case SSM_TLV_COMPONENT_PRIVATE_DATA_LENGTH:
                    if((status = SSM_StorePrivateDataLength(recordHandle, recordPtr,tlvStruct.length, tlvStruct.dataPtr)) != SSM_STATUS_OK)
                    {
                        SSM_SERVER_DBG_ERROR(("Update private data length in Record %lu failed ",
                                             recordHandle));
                    }
                    break;

                case SSM_TLV_COMPONENT_RECORD_HANDLE:
                    /* Do nothing as the insert stores the handle*/
                    break;

                case SSM_TLV_SYSTEM_RECORD_HANDLE:
                case SSM_TLV_SEARCH_RESULT_NUMBER_RECORDS:
                case SSM_TLV_SEARCH_RESULT_RECORD:
                case SSM_TLV_SEARCH_HANDLE:
                case SSM_TLV_ILLEGAL_TYPE :
                default:
                    SSM_SERVER_DBG_ERROR(("illegal TLV type: %d ",tlvStruct.type));
                    status = SSM_STATUS_BAD_PARAMETER_WARNING;
                    break;

            }
        }
    }

    /* check if for a new record we added name/ipc ok as a minimum, else delete record */
    if (isThisNewRecord == true)
    {
        if ((nameAddedOk == false) || (ipcAddrAddedOk == false))
        {
            /* either name or ipc addr were not added successfully, so delete record */
            if (SSM_RemoveRecord(recordHandle) != SSM_STATUS_OK)
            {
                SSM_SERVER_DBG_ERROR(("Failed to remove record"));
                status = SSM_STATUS_RECORD_REMOVE_ERROR;
            }
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}


/** @brief Process the record delete message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK if record handle is found else returns SSM_STATUS_INAVLID_HANDLE_ERROR?
  *
  */
SSM_PRIVATE SYSTEM_STATUS SSM_SERVER_ProcessRecordDelete(uint8_t * messagePtr, uint16_t messageLen)
{
    uint8_t *               pMsgPtr = messagePtr;
    SSM_TLV_STRUCT          tlvStruct;
    SYSTEM_STATUS           status = SSM_STATUS_OK;
    SSM_ComponentRecord_Hdl recordHandle = 0U;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_ProcessRecordDelete"));

    /* Find the record handle that the message relates to */
    if ((status = SSM_SERVER_GetRecordHandle(messagePtr, messageLen, &recordHandle)) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("get record handle failure"));
    }
    else
    {
        /*
         * Get records to delete
         * Relational or subtract operator applied to pointers because the two pointers point
         * to the same array
         */
        while ( (SSM_PTR_DIFF(pMsgPtr,messagePtr) < messageLen) && ( status == SSM_STATUS_OK))
        {
            /* Decode next TLV - get a NULL if it fails */
            if ((pMsgPtr = SSM_TLV_Decode(pMsgPtr, &tlvStruct))== NULL)
            {
                status = SSM_STATUS_TLV_DECODE_ERROR;
                break;
            }

            /* Decode and process */
            switch(tlvStruct.type)
            {

                case SSM_TLV_COMPONENT_RECORD_NAME_DATA:
                    SSM_SERVER_DBG_ERROR(("ERROR Record Name TLV %s received in  Delete message %lu  ",
                                         tlvStruct.dataPtr,recordHandle));
                    break;

                case SSM_TLV_COMPONENT_IPC_ADDRESS_DATA:
                    SSM_SERVER_DBG_ERROR(("ERROR IPC Addr TLV %s received in Delete message %lu  ",
                                         tlvStruct.dataPtr,recordHandle));
                    break;

                case SSM_TLV_COMPONENT_PRIVATE_DATA:
                    SSM_SERVER_DBG_ERROR(("ERROR private data TLV %s received in Delete message %lu  ",
                                         tlvStruct.dataPtr,recordHandle));
                    break;

                case SSM_TLV_COMPONENT_PRIVATE_DATA_LENGTH:
                    SSM_SERVER_DBG_ERROR(("ERROR Private Data Length TLV %s received in Delete message %lu  ",
                                         tlvStruct.dataPtr,recordHandle));
                    break;

                case SSM_TLV_COMPONENT_RECORD_HANDLE:
                    if ((status = SSM_RemoveRecord(recordHandle)) != SSM_STATUS_OK)
                    {
                        SSM_SERVER_DBG_ERROR(("ERROR deleting record handle 0x%X ",
                                             (int)recordHandle));
                    }
                    break;



                case SSM_TLV_COMPONENT_RECORD_DATA:
                case SSM_TLV_SYSTEM_RECORD_HANDLE:
                case SSM_TLV_SEARCH_RESULT_NUMBER_RECORDS:
                case SSM_TLV_SEARCH_RESULT_RECORD:
                case SSM_TLV_SEARCH_HANDLE:
                case SSM_TLV_ILLEGAL_TYPE :
                default:
                    SSM_SERVER_DBG_ERROR(("illegal TLV type: %d ",
                                         tlvStruct.type));
                    status = SSM_STATUS_BAD_PARAMETER_WARNING;
                    break;

            }
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}


/** @brief get the handle of the  message received from client
  * @param[in] messagePtr The incoming message contaioning the TLV's
  * @param[in] messageLen The length of the incoming message
  * @param[out] recordHandle The record handle specified in the incoming message
  * @return SSM_STATUS_OK if record handle is found else returns SSM_STATUS_INAVLID_HANDLE_ERROR?
  *
  */
SSM_PRIVATE SYSTEM_STATUS SSM_SERVER_GetRecordHandle(uint8_t * messagePtr,
                                                uint16_t messageLen,
                                                SSM_ComponentRecord_Hdl * recordHandle )
{
    uint8_t *           pMsgPtr = messagePtr;
    uint32_t            serialisedHandle = 0U;
    SYSTEM_STATUS       status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    SSM_TLV_STRUCT      tlvStruct;
    bool                looping = true;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_GetRecordHandle"));

    SSM_SERVER_DBG_INFO(("Entered pMsgPtr = %X messagePtr = %X",
                         pMsgPtr, messagePtr));

    /*
     * Look for the Record handle
     * Relational or subtract operator applied to pointers because the two pointers point to
     * the same array
     */
    while (looping == true)
    {
        if(SSM_PTR_DIFF(pMsgPtr,messagePtr) < messageLen)
        {
            /* Get next TLV */
            pMsgPtr = SSM_TLV_Decode(pMsgPtr, &tlvStruct);

            if(pMsgPtr == NULL)
            {
                status = SSM_STATUS_TLV_DECODE_ERROR;
                SSM_SERVER_DBG_ERROR(("TLV Decode ERROR"));
                looping = false;
            }
            else
            {
                if (tlvStruct.type == SSM_TLV_COMPONENT_RECORD_HANDLE)
                {
                    /* Decode record handle */
                    if((tlvStruct.length == sizeof(serialisedHandle)) &&
                        (tlvStruct.dataPtr != NULL))
                    {
                        status = SSM_TLV_ExtractData(&tlvStruct, (uint8_t *) &serialisedHandle);
                        *recordHandle = ntohl(serialisedHandle);
                        looping = false;
                    }
                }
            }
        }
        else
        {
            looping = false;
        }

    }

    if (status != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("No message record handle found from message %X ",(int)serialisedHandle));
    }
    else
    {
        SSM_SERVER_DBG_INFO(("Got Handle %X from message", (int)serialisedHandle));
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}


/** @brief Get the Server IPC message ID
  * @param[in] nothing
  * @return Unique Message Id
  *
  */
static IPC_MessageId SSM_SERVER_GetIPCMsgId(void)
{
    static IPC_MessageId messageId = 0U;

    messageId++;

    return messageId;
}

/** @brief SSM server task
 *  @param[in] arg Task arg list
 *  @return void * Task handle
 *
 * Task controlling the messaging fifo in the ssm server.
 */
static void * SSM_SERVER_Task(const void* arg)
{
    uint8_t*            pMessage;
    uint8_t*            pMessagePayload;
    uint16_t            messageLength;
    uint32_t            nIPCConnHandle;
    SSM_MESSAGE_TYPE    messageType;
    SYSTEM_STATUS       status = SSM_STATUS_OK;
    bool                serverRunning = true;
    void*               payload = NULL;
    uint32_t            payloadsize;
    void *              handle;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_Task"));

    if (NULL == (payload = MEMMAN_API_AllocStaticAlignP(gpSSM_SERVER_MemoryPoolHandle, SYSTEMITC_API_MAX_PAYLOAD_SIZE, SSM_PAYLOAD_WORD_ALIGNED)))
    {
        SSM_SERVER_DBG_ERROR(("unable to alloc the payload"));
    }
    else
    {
        while (serverRunning == true)
        {
            /* waiting for an event posted into the ITC queue */
            if (SYSTEMITC_API_PendEvent(gpSSM_Server_Queue, SYSTEMITC_API_PEND_FOREVER) != SYSTEMITC_OK)
            {
                SSM_SERVER_DBG_ERROR(("error in SYSTEMITC_API_PendEvent"));
                break;
            }

            /* read from ssm message fifo */
            payloadsize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            if (SYSTEMITC_API_ReadEvent(gpSSM_Server_Queue, &nIPCConnHandle, payload, &payloadsize) != SYSTEMITC_OK)
            {
                SSM_SERVER_DBG_INFO(("Message receive failed"));
            }
            else if (payloadsize != sizeof(SSM_SVR_PRIVATE_ITC_PAYLOAD))
            {
                SSM_SERVER_DBG_ERROR(("invalid ITC payload received!"));
            }
            else
            {
                pMessage = ((SSM_SVR_PRIVATE_ITC_PAYLOAD*)payload)->message;
                handle = ((SSM_SVR_PRIVATE_ITC_PAYLOAD*)payload)->handle;

                if (pMessage != NULL)
                {
                    /* ok, now got a message, do something with it */
                    SSM_SERVER_DBG_INFO(("Message received OK, type %i", pMessage[0]));
                }

                if (SSM_MESSAGE_GetMessageType(pMessage, &messageType) != SSM_STATUS_OK)
                {
                    SSM_SERVER_DBG_ERROR(("error in MESSAGE_GetMessageType"));
                }
                else if (SSM_MESSAGE_GetMessageLength(pMessage, &messageLength) != SSM_STATUS_OK)
                {
                    SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_GetMessageLength"));
                }
                else if (SSM_MESSAGE_GetMessagePayload(pMessage, &pMessagePayload) != SSM_STATUS_OK)
                {
                    SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_GetMessagePayload"));
                }
                else
                {
                    switch (messageType)
                    {
                        case SSM_SEARCH:
                            SSM_SERVER_DBG_INFO(("SSM_SEARCH"));
                            /* Process Message */
                            if ((status = SSM_SERVER_ProcessSearch(pMessagePayload,
                                                                  (IPC_ConnectionHandle)nIPCConnHandle)) != SSM_STATUS_OK)
                            {
                                SSM_SERVER_DBG_ERROR(("Process search failed status = %lu",status));
                            }
                            break;

                        case SSM_COMPONENT_RECORD_UPDATE:
                            SSM_SERVER_DBG_INFO(("SSM_COMPONENT_RECORD_UPDATE"));
                            /* Process Message */
                            if ((status = SSM_SERVER_ProcessRecordUpdate(pMessagePayload, messageLength)) != SSM_STATUS_OK)
                            {
                                SSM_SERVER_DBG_ERROR(("Component record update failed status = %lu",status));
                            }
                            break;

                        case SSM_REQUEST_SERVER_HANDLE:
                            SSM_SERVER_DBG_INFO(("SSM_REQUEST_SERVER_HANDLE"));
                            /* Process request server handle message */
                            if ((status = ProcessServerHandleRequest((IPC_ConnectionHandle)nIPCConnHandle)) != SSM_STATUS_OK)
                            {
                                SSM_SERVER_DBG_ERROR(("SSM REQUEST SERVER HANDLE failed for IPC conn: %d ",(int)nIPCConnHandle));
                            }
                            break;

                        case SSM_COMPONENT_RECORD_DELETE:
                            SSM_SERVER_DBG_INFO(("SSM_COMPONENT_RECORD_DELETE"));
                            if ((status = SSM_SERVER_ProcessRecordDelete(pMessagePayload, messageLength)) != SSM_STATUS_OK)
                            {
                                SSM_SERVER_DBG_ERROR(("SSM RECORD DELETE failed - status: 0x%X ",status));
                            }
                            break;
                        case SSM_RUNLEVEL_PREPARE:
                             SSM_SERVER_DBG_INFO(("Prepare server"));
                             (void)SSM_Prepare(handle);
                             break;

                        case SSM_RUNLEVEL_ACTIVE:
                             SSM_SERVER_DBG_INFO(("Activate server"));
                             (void)SSM_Activate(handle);
                             break;

                        case SSM_RUNLEVEL_PVR:
                             SSM_SERVER_DBG_INFO(("Change server to PVR state"));
                             (void)SSM_ChangeToPVR(handle);
                             break;

                        case SSM_RUNLEVEL_STANDBY:
                             SSM_SERVER_DBG_INFO(("Change server to STANDBY state"));
                             (void)SSM_ChangeToStandby(handle);
                             break;

                        case SSM_RUNLEVEL_SHUTDOWN:
                             serverRunning = false;
                             SSM_SERVER_DBG_INFO(("Terminate server"));
                             (void)SSM_Terminate(handle);
                             break;

                        default:
                            SSM_SERVER_DBG_ERROR(("Invalid message type (%d)", messageType));
                            break;
                        }

                    /* free the message */
                    if (MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, pMessage) != MEMMAN_API_STATUS_OK)
                    {
                        SSM_SERVER_DBG_ERROR(("unable to free pMessage"));
                    }
                }
            }
        }

        /* free the payload */
        if (MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, payload) != MEMMAN_API_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("unable to free the payload"));
        }
    }

    /* Keep Lint happy */
    status = status;

    SSM_SERVER_DBG_FN_EXIT(0);

    return NULL;
}

/** @brief Callback function for IPC connection events to SSM server
  * @param[in] event An enum identifying the type of control event
  * @param[in] interfaceName A string identifying the interface to which this event relates. Null terminated string
  * @param[in] clientVersion The version number of the client library from which this control message originated
  * @param[in] conHandle The connection handle associated with this control event
  * @return IPC_SERVER_STATUS_OK or IPC_SERVER_STATUS_ERROR
  */
static SYSTEM_STATUS SSM_SERVER_ControlListener(IPC_SERVER_ControlEvent event,
                                                const uint8_t *interfaceName,
                                                IPC_ClientVersion clientVersion,
                                                IPC_ConnectionHandle connectionHandle)
{
    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_ControlListener"));

    /* just print out some debug log messages */
    switch (event)
    {
        case IPC_SERVER_ControlEventConnectionCreated:
            SSM_SERVER_DBG_INFO(("event IPC_SERVER_ControlEventConnectionCreated"));
            break;
        case IPC_SERVER_ControlEventConnectionDestroyed:
            SSM_SERVER_DBG_INFO(("event IPC_SERVER_ControlEventConnectionDestroyed"));
            break;
        default:
            SSM_SERVER_DBG_INFO(("unknown event id = %d", (int)event));
            break;
    }

    SSM_SERVER_DBG_FN_EXIT(SSM_STATUS_OK);

    return SSM_STATUS_OK;
}

/** @brief Listener function for search interface messages
  * @param[in] conHandle A handle uniquely identifying the connection between this component and the client library
  * instance that sent this message
  * @param[in] msgId A number uniquely identifying this message within this interface
  * @param[in] message The message data
  * @param[in] messageLen The length of the message data
  * @return IPC_SERVER_STATUS_OK or IPC_SERVER_STATUS_ERROR
  *
  */
static SYSTEM_STATUS SSM_SERVER_InterfaceCallback(IPC_ConnectionHandle connectionHandle,
                                                  IPC_MessageId msgId,
                                                  const uint8_t *message,
                                                  uint16_t messageLen)
{
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_SVR_PRIVATE_ITC_PAYLOAD payload;
    SSM_MESSAGE_TYPE messageType;


    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_InterfaceCallback"));

    SSM_SERVER_DBG_INFO(("got an event!!  msgId = %lu, messageLen = %d", msgId, messageLen));

    if (SSM_MESSAGE_GetMessageType(message, &messageType) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("error in MESSAGE_GetMessageType"));
    }
    /* alloc the message. The message will be deleted in SSM_SERVER_Task */
    else if (NULL == (payload.message = MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U, (uint32_t)messageLen)))
    {
        SSM_SERVER_DBG_ERROR(("Failed to alloc the message"));
        status = SSM_STATUS_FATAL_MALLOC_FAILURE;
    }
    else
    {
        payload.messageLen = messageLen;
        memcpy(payload.message, message, (size_t)messageLen);

        /* send the payload to the ITC queue */
        if (SYSTEMITC_API_PostEvent(gpSSM_Server_Queue, (uint32_t) connectionHandle, &payload, sizeof(SSM_SVR_PRIVATE_ITC_PAYLOAD)) != SYSTEMITC_OK)
        {
            SSM_SERVER_DBG_INFO(("Failed to send message to ITC queue"));
            status = SSM_STATUS_IPC_RECEIVE_ERROR;

            /* free the message */
            if (MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, payload.message) != MEMMAN_API_STATUS_OK)
            {
                SSM_SERVER_DBG_ERROR(("Failed to free the message"));
            }
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}


/** @brief Add interfaces for SSM server search
  * @return SSM_STATUS_OK
  */
static SYSTEM_STATUS SSM_SERVER_AddIPCInterface(void)
{
    uint8_t             InterfaceName[] = "SSM_INTERFACE";
    IPC_SERVER_Handle   tSSMIPCHandle;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_AddIPCInterface"));

    /* get SSM IPC server handle */
    tSSMIPCHandle = SSM_SERVER_GetServerIPCHandle();

    /* set search interface */
    if (IPC_SERVER_AddInterface(tSSMIPCHandle, InterfaceName,
             (IPC_SERVER_InterfaceListener)SSM_SERVER_InterfaceCallback) != IPC_SERVER_STATUS_OK)
    {
        SSM_SERVER_DBG_INFO(("Failed to add search interface"));
    }

    SSM_SERVER_DBG_FN_EXIT(SSM_STATUS_OK);

    return SSM_STATUS_OK;
}





/** @brief Process the get server handle request and return the next handle to the
  * requesting client
  * [in] IPC handle of the client from which the message was received
  * @return IPC_SERVER_Handle
  */
static SYSTEM_STATUS ProcessServerHandleRequest(IPC_ConnectionHandle IPCConnHandle)
{
    uint8_t *                   pMessagePtr;
    uint8_t *                   pPayloadPtr;
    uint16_t                    nMessageSize;
    uint16_t                    serialisedServerHandle;
    SSM_TLV_STRUCT              handleTLV;
    SYSTEM_STATUS               status = SSM_STATUS_OK;
    static SERVER_HANDLE_TYPE   serverHandle = 0U;


    SSM_SERVER_DBG_FN_ENTRY(("ProcessServerHandleRequest"));

    /* Get next server handle */
    serverHandle += (uint16_t)NEXT_SERVER_HANDLE_OFFSET;

    /* Generate Message */

    /* Allocate a buffer for the message  - exit */
    if((status = SSM_MESSAGE_AllocateMessageBuffer(gpSSM_SERVER_MemoryPoolHandle,
                                                   SSM_TLV_TYPE_FIELD_SIZE + SSM_TLV_LENGTH_FIELD_SIZE + (uint16_t)SERVER_HANDLE_SIZE,
                                                   &nMessageSize,
                                                   &pMessagePtr,
                                                   &pPayloadPtr)) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AllocateMessageBuffer"));
    }
    else
    {

        /* Load up the message data*/
        if (SSM_MESSAGE_AssignMessageType(pMessagePtr,SSM_SERVER_HANDLE_DATA) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageType"));
        }
        else if (SSM_MESSAGE_AssignMessageVersion(pMessagePtr, SSM_MESSAGE_VERSION) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageVersion"));
        }
        else if (SSM_MESSAGE_AssignMessageLength(pMessagePtr,SSM_TLV_TYPE_FIELD_SIZE + SSM_TLV_LENGTH_FIELD_SIZE + (uint16_t)SERVER_HANDLE_SIZE) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageLength"));
        }
        else
        {
            /* Add the Server Handle TLV */
            handleTLV.type = SSM_TLV_SERVER_HANDLE_DATA;
            handleTLV.length = (uint16_t)SERVER_HANDLE_SIZE;

            serialisedServerHandle = htons((uint16_t)serverHandle);
            handleTLV.dataPtr = (uint8_t *)&serialisedServerHandle;
            if (NULL == SSM_TLV_Encode((const SSM_TLV_STRUCT *) &handleTLV, pPayloadPtr))
            {
                SSM_SERVER_DBG_ERROR(("Add payload TLV encode failure"));
                status = SSM_STATUS_TLV_DECODE_ERROR;
            }
            else
            {
                /* Send the message */
                status = SSM_SERVER_SendMessageToClient(IPCConnHandle,pMessagePtr, nMessageSize);
                if (status != SSM_STATUS_OK)
                {
                    SSM_SERVER_DBG_ERROR(("Failed to send message to ssm_search_interface statuys = %X", (int)status));
                }
            }
        }

        /* Free Message */
        if (SSM_MESSAGE_FreeMessageBuffer(gpSSM_SERVER_MemoryPoolHandle, pMessagePtr) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_FreeMessageBuffer"));
        }

    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/* ####################################### PRIVATE FUNTIONS ######################## */

/** @brief Retrieve the SSM IPC server handle
  * @return IPC_SERVER_Handle
  */
IPC_SERVER_Handle SSM_SERVER_GetServerIPCHandle(void)
{
    return gSSMIPCServerHandle;
}


/** @brief Initialise the SSM server
  * @return SYSTEM_STATUS
  */
static void* SSM_Init(void* handle)
{
    SYSTEM_STATUS           status = SSM_STATUS_OK;
    uint8_t                 ComponentName[] = SSM_COMPONENT_NAME;
    IPC_ComponentVersion    componentVersion = SSM_IPC_VERSION;

    DIAG_DECLARE_FUNCTION("SSM_Init");

    /* init ITC fifo */
    if (gpSSM_Server_Queue != NULL)
    {
        SSM_SERVER_DBG_FATAL(("Failed to init ITC fifo"));
        status = SSM_STATUS_FATAL_INIT_FAILURE;
    }
    else if (NULL == (gpSSM_Server_Queue = MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U, sizeof(SYSTEMITC_API_QUEUE))))
    {
        SSM_SERVER_DBG_FATAL(("Failed to alloc gpSSM_Server_Queue"));
        status = SSM_STATUS_FATAL_INIT_FAILURE;
    }
    /* initialise SYSTEMITC */
    else if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
    {
        SSM_SERVER_DBG_FATAL(("Failed to call SYSTEMITC_API_Init"));
        status = SSM_STATUS_FATAL_INIT_FAILURE;
    }
    else if (SYSTEMITC_API_CreateEventQueue(gpSSM_Server_Queue) != SYSTEMITC_OK)
    {
        SSM_SERVER_DBG_FATAL(("Failed to init ITC fifo"));
        status = SSM_STATUS_FATAL_INIT_FAILURE;
    }
    /* Initilised IPC server just to make sure that this has been done */
    else if (IPC_SERVER_Init() != IPC_SERVER_STATUS_OK)
    {
        SSM_SERVER_DBG_FATAL(("Failed to init IPC server"));
        status = SSM_STATUS_IPC_CREATE_FAILURE;
    }
    else if (IPC_SERVER_Create(ComponentName, componentVersion,
                               (IPC_SERVER_ControlListener)SSM_SERVER_ControlListener,
                               &gSSMIPCServerAddress, &gSSMIPCServerHandle) != IPC_SERVER_STATUS_OK)
    {
        SSM_SERVER_DBG_FATAL(("Failed to create SSM IPC server instance"));
        status = SSM_STATUS_IPC_CREATE_FAILURE;
    }
    /* Add search interfaces */
    else if (SSM_SERVER_AddIPCInterface() != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_FATAL(("Failed to add IPC interface"));
        status = SSM_STATUS_IPC_CREATE_FAILURE;
    }
    else
    {
        /* MISRA */
    }
   /* This is an important error condition */
   	if(gSSMIPCServerHandle != 1/*IPC_WRAPPER_INITIAL_COMP_ID*/)
	{
		/* There is an hardcoding in the ipc_wrapper.c in IPC_WRAPPER_ClientOpen function that the 
		* SSM is the first component to register in the process where it resides. So, the remote component index is 1 
            remote_comp_index = IPC_WRAPPER_INITIAL_COMP_ID; */

		SSM_SERVER_DBG_FATAL(("Failing becuase the ServerHandle which is used in ipc_wrapper and one generated is diferent need to address this \n "));
		assert(0); /* Not expected to come here any time */
	}
	

    if(status != SSM_STATUS_OK)
    {
        /**************************/
        /* clean up the ITC queue */
        /**************************/
        if (gpSSM_Server_Queue != NULL)
        {
            if (SYSTEMITC_API_DeleteEventQueue(gpSSM_Server_Queue) != SYSTEMITC_OK)
            {
                SSM_SERVER_DBG_ERROR(("Failed to delete ITC queue"));
            }

            if (MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, gpSSM_Server_Queue) != MEMMAN_API_STATUS_OK)
            {
                SSM_SERVER_DBG_ERROR(("Failed to dealloc ITC queue"));
            }
            gpSSM_Server_Queue = NULL;
        }

        /***********************/
        /* delete the IPC node */
        /***********************/
        if (IPC_SERVER_Terminate(gSSMIPCServerHandle) != IPC_SERVER_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("Unable to terminate SSM IPC server node"));
            status = SSM_STATUS_FATAL_TERM_FAILURE;
        }

        /***************************/
        /* destroy the memory pool */
        /***************************/
        if (gpSSM_SERVER_MemoryPoolHandle != NULL)
        {
            if (MEMMAN_API_MemoryPoolDestroyP(gpSSM_SERVER_MemoryPoolHandle) != MEMMAN_API_STATUS_OK)
            {
                SSM_SERVER_DBG_ERROR(("Failed to destroy the SSM SERVER memory pool"));
            }
        }
    }
    else
    {
        (void)SSM_SERVER_Task(NULL);
    }

    handle = handle;

    return NULL;
}


static void* SSM_Prepare(void* handle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SSM_Prepare");

    /* Keep Lint happy */
    status = status;

    SSM_SERVER_DBG_FN_EXIT(status);

    return NULL;

}


static void* SSM_Activate(void* handle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    /* Keep Lint happy */
    status = status;

    SSM_SERVER_DBG_FN_EXIT(status);

    return NULL;

}


/** @brief Send a message to the client
  * @param[in] connectionHandle IPC connection handle
  * @param[in] message The incoming message
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
  *
  */
SYSTEM_STATUS SSM_SERVER_SendMessageToClient(IPC_ConnectionHandle connectionHandle,
                                             const uint8_t * message,
                                             uint16_t messageLen)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SYSTEM_STATUS tIPCStatus;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_SendMessageToClient"));

    if ((tIPCStatus = IPC_SERVER_Send(connectionHandle, (SSM_SERVER_GetIPCMsgId() | SSM_SERVER_MESSAGE_ID_MASK),
                                      message, messageLen)) != IPC_SERVER_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("IPC_CLIENT_Send failed, tIPCStatus = %lu", tIPCStatus));
        status = SSM_STATUS_IPC_SEND_ERROR;
    }

    /* Keep Lint happy */
    tIPCStatus = tIPCStatus;

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/** @ brief Cleans up SSM server ready to enter shutdown state
  *
  */
SYSTEM_STATUS SSM_SERVER_CleanUp(void)
{
    SYSTEM_STATUS status = SSM_STATUS_FATAL;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_CleanUp"));

    if ((status = SSM_SERVER_DeleteAllRecords()) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_INFO(("Failed to clean record list"));
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

static void* SSM_ChangeToPVR(void* handle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    SSM_SERVER_DBG_FN_ENTRY("SSM_ChangeToPVR");

    /* Keep Lint happy */
    status = status;
    SSM_SERVER_DBG_FN_EXIT(status);

    return NULL;

}

static void* SSM_ChangeToStandby(void* handle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    SSM_SERVER_DBG_FN_ENTRY("SSM_ChangeToStandby");

    /* Keep Lint happy */
    status = status;
    SSM_SERVER_DBG_FN_EXIT(status);

    return NULL;

}

/**  @brief Terminates the component client's library
  *
  *  Terminates the component's client library and frees all resources.
  */
static void* SSM_Terminate(void* handle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_Terminate"));

    /**********************************************************************************************/
    /* delete the IPC node: close the IPC connection to be sure that other messages can come in...*/
    /**********************************************************************************************/
    if (IPC_SERVER_Terminate(gSSMIPCServerHandle) != IPC_SERVER_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("Unable to terminate SSM IPC server node"));
        status = SSM_STATUS_FATAL_TERM_FAILURE;
    }
    else if (SSM_SERVER_CleanUp() != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("SSM server clean up failed"));
        status = SSM_STATUS_FATAL_TERM_FAILURE;
    }
    /* delete the ITC Queue */
    else if (SYSTEMITC_API_DeleteEventQueue(gpSSM_Server_Queue) != SYSTEMITC_OK)
    {
        SSM_SERVER_DBG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed"));
        status = SSM_STATUS_FATAL_TERM_FAILURE;
    }
    else if (MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, gpSSM_Server_Queue) != MEMMAN_API_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("unable to free gpSSM_Server_Queue"));
        status = SSM_STATUS_FATAL_TERM_FAILURE;
    }
    else
    {

        gpSSM_Server_Queue = NULL;
    }

    /* Keep Lint happy */
    status = status;

    SSM_SERVER_DBG_FN_EXIT(status);

    return NULL;
}


/**  @brief Sends the run level message to the SYSTEM ITC queue
  *
  *  Sends run level message to ITC queue to be processed by SSM Server.
  */
static SYSTEM_STATUS SSM_SendRunLevelMessageToQueue(uint32_t handle, SSM_MESSAGE_TYPE msgType)
{
    SYSTEM_STATUS  retVal = SSM_STATUS_OK;
    SSM_SVR_PRIVATE_ITC_PAYLOAD payload;

    uint8_t * pMessage = NULL;
    uint8_t * pMessagePayload = NULL;
    uint16_t requiredPayloadLength = 0U;
    uint16_t messageLength = 0U;

    DIAG_DECLARE_FUNCTION("SSM_SendRunLevelMessage");

    /* Prepare the message */
    if ((SSM_MESSAGE_AllocateMessageBuffer(gpSSM_SERVER_MemoryPoolHandle,
                                           requiredPayloadLength,
                                           &messageLength,
                                           &pMessage,
                                           &pMessagePayload)) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AllocateMessageBuffer"));
        retVal=SSM_STATUS_FATAL;
    }

    if ((SSM_MESSAGE_AssignMessageType(pMessage, msgType)) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageType"));
        retVal=SSM_STATUS_FATAL;
    }
    else if (SSM_MESSAGE_AssignMessageLength(pMessage, 0U) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_AssignMessageLength"));
        retVal=SSM_STATUS_FATAL;
    }
    else
    {
        payload.message = pMessage;
        payload.messageLen = 0U;
        payload.handle = SSM_INT_TO_PTR(handle);

        if (SYSTEMITC_API_PostEvent(gpSSM_Server_Queue, 0U, &payload, (uint32_t)sizeof(SSM_SVR_PRIVATE_ITC_PAYLOAD)) != SYSTEMITC_OK)
        {
             SSM_SERVER_DBG_FATAL(("SSM_Server.c:SYSTEMITC_API_PostEvent failed!"));
             retVal=SSM_STATUS_FATAL;
        }
    }

    return retVal;
}


/**  @brief Cleans up the resources upon shutdown
  *
  *  Waits on thread join and destroys the memory pool. Called upon shutdown.
  */
static SYSTEM_STATUS SSM_ResourceCleanup(void)
{
    SYSTEM_STATUS retVal = SSM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SSM_ResourceCleanup");

    /* Do a thread join */
    if (SSM_PTHREAD_join(&f_ssm_main_thread)==SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_INFO(("Shutdown message sent"));
    }
    else
    {
        SSM_SERVER_DBG_ERROR(("Unable to join thread..."));
    }

    /***************************/
    /* destroy the memory pool */
    /***************************/
    if(g_ssm_server_ctx != NULL)
    {
        if (SYSTEMUTIL_CTX_ContextDestroy(g_ssm_server_ctx) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("ERROR destroying xml context"));
            retVal=SSM_STATUS_FATAL;
        }
    }
    if (gpSSM_SERVER_MemoryPoolHandle != NULL)
    {
        if (MEMMAN_API_MemoryPoolDestroyP(gpSSM_SERVER_MemoryPoolHandle) != MEMMAN_API_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("Failed to destroy the SSM SERVER memory pool"));
            retVal=SSM_STATUS_FATAL;
        }
    }

    return retVal;
}


/** @cond PUBLIC_API */

/* ####################################### PUBLIC FUNCTIONS ###################### */

/** @brief Function to change the state of the SSM server
  * @param[in] newstate The run level state that the client should change to
  * @param[in] handle An identifier unique to the component being addressed
  * @return SYSINIT_STATUS_OK or SSM_STATUS_FATAL_INIT_FAILURE, SYSINIT_STATUS_ACTION_NOT_ALLOWED or SSM_STATUS_FATAL
  * @pre Component handle must be valid.
  * @post Runlevel of SSM updated.
  *
  *
    Reasons for failure:

    1. Failure to initialise SSM.
    2. Failure to prepare SSM.
    3. Failure to activate SSM.
    4. Failure to send SSM to standby.
    5. Failure to take SSM out of standby.
    6. Failure to shutdown SSM.
    7. Failure to create SSM server memory pool.
    8. Failure to spawn main SSM thread.

    Possible solutions to failures:

    1. Ensure a valid component handle is provided.
    2. Ensure correct runlevel has been requested.
    3. Ensure current SSM.cfg file is being used.

    This is a NON-BLOCKING method.

  */

static SYSTEM_STATUS SSM_RunLevelRequest(SsmRunLevelRequest newstate,
                                         uint32_t handle)
{
    SYSTEM_STATUS  retVal = SSM_STATUS_OK;
    uint32_t        poolSize = 0U;
    char            poolName[SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t        poolFlags = 0U;
    char            ssmVersionString[COMPONENT_MAX_VERSION_STRING_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("SSM_RunLevelRequest");

    switch (newstate)
    {
        case SsmRunLevelRequestInitialise:

            if (SSM_SERVER_DiagInit() != SSM_STATUS_OK)
            {
                retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            else if (SSM_COMMON_DiagInit() != SSM_STATUS_OK)
            {
                retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            else if (SSM_ReadMemoryPoolConfiguration(SSM_CONFIG_FILENAME, poolName,
                                                     SSM_SERVER_MEMORY_POOL_SECTION_POOL_NAME_KEY,
                                                     SSM_SERVER_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
                                                     SSM_SERVER_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
                                                     SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH,
                                                     &poolSize,
                                                     &poolFlags) != SSM_STATUS_OK)
            {
               SSM_SERVER_DBG_FATAL(("SSM_ReadMemoryPoolConfiguration failed"));
                retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            /* MEMMAN init (just in case it isn't initialised...) */
            else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
            {
                SSM_SERVER_DBG_FATAL(("MEMMAN_API_Init failed"));
                retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            /* create the server memory pool */
            else if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&gpSSM_SERVER_MemoryPoolHandle,
                                                                          poolName,
                                                                          poolFlags,
                                                                          NULL,
                                                                          poolSize,
                                                                          (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                                           0U))
            {
                SSM_SERVER_DBG_FATAL(("MEMMAN_API_MemoryPoolCreateP failed"));
                retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                                                                &g_ssm_server_ctx,
                                                                (SYSTEMUTIL_CTX_AllocMemFunc)SSM_SERVER_SystemUtil_AllocStaticP,
                                                                (SYSTEMUTIL_CTX_FreeMemFunc)SSM_SERVER_SystemUtil_FreeStaticP,
                                                                (SYSTEMUTIL_CTX_PrintMsgFunc)SSM_SERVER_SystemUtil_PrintMsg,
                                                                (SYSTEMUTIL_CTX_PrintErrFunc)SSM_SERVER_SystemUtil_PrintError))
            {
                SSM_SERVER_DBG_FATAL(("Failed to create SSM Server context"));
                retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            }
            else
            {
                if(SSM_STATUS_OK != SSM_PTHREAD_Spawn(&f_ssm_main_thread, SYSTEMUTIL_THR_STATE_DEFAULT,
                                                      "ssm.cfg", "SSM_SERVER",SSM_Init,SSM_INT_TO_PTR(handle)))
                {
                    SSM_SERVER_DBG_FATAL(("SSM_Server.c::SSM_PTHREAD_Spawn failed!"));
                    retVal = SSM_STATUS_FATAL_INIT_FAILURE;
                }
            }

            /* try and get and print out the component version string*/

            if(SYSTEM_STATUS_IS_OK(SSM_GetVersionString(ssmVersionString)))
            {
                SSM_SERVER_DBG_INFO(("SSM Version String %s",ssmVersionString));
            }
            else
            {
                SSM_SERVER_DBG_ERROR(("Could not get SSM Version String"));
            }
            break;

        case SsmRunLevelRequestPrepare:

            SSM_SERVER_DBG_INFO(("Going to PREPARED"));

            /* Call the function to send run level message to queue */
            retVal = SSM_SendRunLevelMessageToQueue(handle, SSM_RUNLEVEL_PREPARE);
            break;

        case SsmRunLevelRequestActive:

            SSM_SERVER_DBG_INFO(("Going to ACTIVE"));

            /* Call the function to send run level message to queue */
            retVal = SSM_SendRunLevelMessageToQueue(handle, SSM_RUNLEVEL_ACTIVE);
            break;

        case SsmRunLevelRequestPVR:

            SSM_SERVER_DBG_INFO(("Going to PVR"));

            /* Call the function to send run level message to queue */
            retVal = SSM_SendRunLevelMessageToQueue(handle, SSM_RUNLEVEL_PVR);
            break;

        case SsmRunLevelRequestStandby:
            SSM_SERVER_DBG_INFO(("Going to STANDBY"));

            /* Call the function to send run level message to queue */
            retVal = SSM_SendRunLevelMessageToQueue(handle, SSM_RUNLEVEL_STANDBY);
            break;

        case SsmRunLevelRequestShutdown:
            SSM_SERVER_DBG_INFO(("Going to SHUTDOWN"));

            /* Call the function to send run level message to queue */
            retVal = SSM_SendRunLevelMessageToQueue(handle, SSM_RUNLEVEL_SHUTDOWN);

            if(SYSTEM_STATUS_IS_OK(retVal))
            {
                retVal = SSM_ResourceCleanup();
            }
            break;

        default:

            retVal = SSM_STATUS_FATAL_INIT_FAILURE;
            break;

    }

    return retVal;
}

/** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
static SYSTEM_STATUS SSM_SERVER_SystemUtil_FreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, ptr);
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SSM_SERVER_SystemUtil_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U, size);
}

/** @brief This function prints a message.
  * This is a NON-BLOCKING method.
  */
static int SSM_SERVER_SystemUtil_PrintMsg(const char *msg)
{
    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_SystemUtil_PrintMsg"));

    SSM_SERVER_DBG_INFO(("%s",msg));

    SSM_SERVER_DBG_FN_EXIT(NULL);

    return 0;
}

/** @brief This function prints an error message.
  * This is a NON-BLOCKING method.
  */
static int SSM_SERVER_SystemUtil_PrintError(const char *msg)
{
    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_SystemUtil_PrintError"));

    SSM_SERVER_DBG_INFO(("%s", msg));

    SSM_SERVER_DBG_FN_EXIT(NULL);

    return 0;
}

SYSTEM_STATUS SSM_Server_Evo_Init(void)
{
    SYSTEM_STATUS l_status;

    l_status = SSM_RunLevelRequest(SsmRunLevelRequestInitialise,
                                   0u);
    return l_status;
}

SYSTEM_STATUS SSM_Server_Evo_Term(void)
{
    SYSTEM_STATUS l_status;

    l_status = SSM_RunLevelRequest(SsmRunLevelRequestShutdown,
                                   0u);
    return l_status;
}


/** @endcond */

