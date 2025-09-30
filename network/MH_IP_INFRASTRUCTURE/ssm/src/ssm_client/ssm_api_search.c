
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functional necessary to support
                    the SSM Search Interface


    Change History

    Date        Author      Description
    01/03/06    A. Bolt     Initial File
    07/04/06    N. Garbett  Modified SSM_CLIENT_ProcessServerSearchResultsMsg
                            to remove compiler warning ( poss issue) by
                            decoding TLV correctly
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/

#include <stdlib.h>
#include <stdint.h> /* need stdint.h for definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <stdbool.h>
#include <pthread.h>
#include <arpa/inet.h> /* for htons, htonl, ntohs, ntohl */
#include "ssm_api.h"
#include "ssm_CommonPrivateHeader.h"
#include "ssm_api_componentrecord.h"
#include "ssm_api_searchcriteria.h"
#include "ssm_api_search.h"
#include "diag_log.h"
#include <ssm_client.h>
#include "memman_api.h"
#include "ssm_message.h"
#include "ssm_tlv.h"
#include "ipc_client.h"
#include <ssm_mem.h>
#include "ssm_debug.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/* ########################## GLOBAL DECLARATION ######################################### */


/*########################## LOCAL FUNCTION FORWARD DECLARATIONS ############################## */

/** @brief This function processes search results coming back from the server
  * @param[in] numberRecords - number of records
  * @param[in] dataPtr - message payload pointer to record data
  * @param[out] searchResultsPtr - search results list
  * @return SSM_STATUS_OK or SSM_STATUS_BAD_PARAMETER_WARNING
  */
SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecords(uint32_t numberRecords, uint8_t * dataPtr,
                                             SSM_CLI_PRIVATE_RECORD_STRUCT * searchResultsPtr);

SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordHandle(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord);

SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordName(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord);

SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordIpcAddress(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord);

SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordPrivateData(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord);





/* ########################## LOCAL FUNCTIONS ################################################### */


/** @brief This function processes the search result coming back from the server and extract the record handle
  * @param[in,out] dataPtr data pointer to the data, the function modified the data pointer after reading the required data
  * @param[in,out] searchResultsPtr - search results list
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordHandle(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_TLV_STRUCT tlvData;

    SSM_CLIENT_DBG_FN_ENTRY("ProcessSearchResultRecordHandle");

    /* get record handle */
    *pData = SSM_TLV_Decode(*pData, &tlvData);
    if (*pData == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if (tlvData.type != SSM_TLV_COMPONENT_RECORD_HANDLE)
    {
        SSM_CLIENT_DBG_ERROR(("BAD SSM_TLV_COMPONENT_RECORD_HANDLE FOUND"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else
    {
        memcpy(&(pSearchRecord->SSM_CLI_SystemRecordHandle), tlvData.dataPtr, (size_t)sizeof(uint32_t));
        SSM_CLIENT_DBG_INFO(("System record handle = %lu", pSearchRecord->SSM_CLI_SystemRecordHandle));
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;

}





/** @brief This function processes the search result coming back from the server and extract the name
  * @param[in,out] dataPtr data pointer to the data, the function modified the data pointer after reading the required data
  * @param[in,out] searchResultsPtr - search results list
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordName(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_TLV_STRUCT tlvData;

    SSM_CLIENT_DBG_FN_ENTRY("ProcessSearchResultRecordName");

    /* get component name */
    *pData = SSM_TLV_Decode(*pData, &tlvData);
    if (*pData == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if (tlvData.type != SSM_TLV_COMPONENT_RECORD_NAME_DATA)
    {
        SSM_CLIENT_DBG_ERROR(("BAD SSM_TLV_COMPONENT_RECORD_NAME_DATA FOUND"));
        status = SSM_STATUS_BAD_MSG_FORMAT_ERROR;
    }
    else if (tlvData.length >  0U)
    {
        pSearchRecord->SSM_CLI_RecordNamePtr = (uint8_t*)MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U,
                                                                                 (uint32_t)(tlvData.length) + 1U);
        if (NULL == pSearchRecord->SSM_CLI_RecordNamePtr)
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_AllocStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }
        else
        {
            memcpy(pSearchRecord->SSM_CLI_RecordNamePtr, tlvData.dataPtr, (size_t)tlvData.length);
            pSearchRecord->SSM_CLI_RecordNamePtr[tlvData.length] = 0U;
            SSM_CLIENT_DBG_INFO(("name = %s", pSearchRecord->SSM_CLI_RecordNamePtr));
        }
    }
    else
    {
        pSearchRecord->SSM_CLI_RecordNamePtr = NULL;
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;

}




/** @brief This function processes the search result coming back from the server and extract the IPC address
  * @param[in,out] dataPtr data pointer to the data, the function modified the data pointer after reading the required data
  * @param[in,out] searchResultsPtr - search results list
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordIpcAddress(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_TLV_STRUCT tlvData;

    SSM_CLIENT_DBG_FN_ENTRY("ProcessSearchResultRecordIpcAddress");

    /* get component ipc address */
    *pData = SSM_TLV_Decode(*pData, &tlvData);
    if (*pData == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if (tlvData.type != SSM_TLV_COMPONENT_IPC_ADDRESS_DATA)
    {
        SSM_CLIENT_DBG_ERROR(("BAD SSM_TLV_COMPONENT_IPC_ADDRESS_DATA FOUND"));
        status = SSM_STATUS_BAD_MSG_FORMAT_ERROR;
    }
    else if (tlvData.length > 0U)
    {
        pSearchRecord->SSM_CLI_IpcAddrPtr = (uint8_t*)MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U,
                                                                              ((uint32_t)tlvData.length) + 1U);
        if (NULL == pSearchRecord->SSM_CLI_IpcAddrPtr)
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_AllocStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }
        else
        {
            memcpy(pSearchRecord->SSM_CLI_IpcAddrPtr, tlvData.dataPtr, (size_t)tlvData.length);
            pSearchRecord->SSM_CLI_IpcAddrPtr[tlvData.length] = 0U;
            SSM_CLIENT_DBG_INFO(("IPC Address = %s", pSearchRecord->SSM_CLI_IpcAddrPtr));
        }
    }
    else
    {
        pSearchRecord->SSM_CLI_IpcAddrPtr = NULL;
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}



/** @brief This function processes the search result coming back from the server and extract the IPC address
  * @param[in,out] dataPtr data pointer to the data, the function modified the data pointer after reading the required data
  * @param[in,out] searchResultsPtr - search results list
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecordPrivateData(uint8_t ** pData,
                                                     SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_TLV_STRUCT tlvData;

    SSM_CLIENT_DBG_FN_ENTRY("ProcessSearchResultRecordPrivateData");

    /* get component private data */
    *pData = SSM_TLV_Decode(*pData, &tlvData);
    if (*pData == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if (tlvData.type != SSM_TLV_COMPONENT_PRIVATE_DATA)
    {
        SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
        status = SSM_STATUS_BAD_MSG_FORMAT_ERROR;
    }
    else if (tlvData.length > 0U)
    {
        pSearchRecord->SSM_CLI_PrivateDataPtr = (uint8_t*)MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U,
                                                                                  (uint32_t)tlvData.length);
        if (NULL == pSearchRecord->SSM_CLI_PrivateDataPtr)
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_AllocStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }
        else
        {
            memcpy(pSearchRecord->SSM_CLI_PrivateDataPtr, tlvData.dataPtr, (size_t)tlvData.length);
            pSearchRecord->SSM_CLI_PrivateDataLength = tlvData.length;
        }
    }
    else
    {
        pSearchRecord->SSM_CLI_PrivateDataPtr = NULL;
        pSearchRecord->SSM_CLI_PrivateDataLength = 0U;
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}




/** @brief This function processes search results coming back from the server
  * @param[in] numberRecords - number of records
  * @param[in] dataPtr - message payload pointer to record data
  * @param[in,out] searchResultsPtr - search results list
  * @return SSM_STATUS_OK or SSM_STATUS_BAD_PARAMETER_WARNING
  */
SSM_PRIVATE SYSTEM_STATUS ProcessSearchResultRecords(uint32_t numberRecords, uint8_t * dataPtr,
                                             SSM_CLI_PRIVATE_RECORD_STRUCT * searchResultsPtr)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    uint32_t recordCount;
    uint32_t numberRecordsProcessed = 0U;
    SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecord;
    uint8_t * pData = dataPtr;
    SYSTEMUTIL_HDL_Handle_t systemutil_handle  = 0U;

    SSM_CLIENT_DBG_FN_ENTRY("ProcessSearchResultRecords");
    SSM_CLIENT_DBG_PARAMS(("numberRecords = %lu, dataPtr = 0x%X, searchResultsPtr = 0x%X",
                              numberRecords, dataPtr, searchResultsPtr));

    /* check arguments */
    if ((dataPtr == NULL) || (searchResultsPtr == NULL))
    {
        SSM_CLIENT_DBG_ERROR(("NULL POINTER dataPtr = 0x%X, searchResultsPtr = 0x%X",
                              dataPtr, searchResultsPtr));
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }
    else if (numberRecords == 0U)
    {
        SSM_CLIENT_DBG_ERROR(("BAD PARAMETER number records = %lu", numberRecords));
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }
    else
    {
        /* grab search results from message payload */
        for (recordCount = 0U; (recordCount < numberRecords) && (status == SSM_STATUS_OK); recordCount++)
        {
            pSearchRecord = &searchResultsPtr[recordCount];

            /* increment number records processed in case need to clean up */
            numberRecordsProcessed++;

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(g_SSM_client_id,pSearchRecord, &systemutil_handle))
            {
                SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Create: Failed to create new Handle using SYSTEMUTIL_HDL_Create()!"));
                status = SSM_STATUS_BAD_PARAMETER_WARNING;
            }
            else
            {
                pSearchRecord->SSM_CLI_ClientRecordHandle =systemutil_handle;

                SSM_CLIENT_DBG_INFO(("(%lu) SSM_CLI_ClientRecordHandle = 0x%X",
                                    recordCount, pSearchRecord->SSM_CLI_ClientRecordHandle));

                /* process the record handle, record name, IPC address and private data */
                if (ProcessSearchResultRecordHandle(&pData, pSearchRecord) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("error in ProcessSearchResultRecordHandle"));
                    status = SSM_STATUS_ERROR;
                }
                else if (ProcessSearchResultRecordName(&pData, pSearchRecord) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("error in ProcessSearchResultRecordName"));
                    status = SSM_STATUS_ERROR;
                }
                else if (ProcessSearchResultRecordIpcAddress(&pData, pSearchRecord) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("error in ProcessSearchResultRecordIpcAddress"));
                    status = SSM_STATUS_ERROR;
                }
                else if (ProcessSearchResultRecordPrivateData(&pData, pSearchRecord) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("error in ProcessSearchResultRecordIpcAddress"));
                    status = SSM_STATUS_ERROR;
                }
                else
                {
                    /* set this record as a search result */
                    pSearchRecord->SSM_CLI_IsSearchRecord = true;
                }
             }
        }

        /* clean up in case we've got an error! */
        if (status != SSM_STATUS_OK)
        {
            /* need to clean up */
            for (recordCount = 0U; recordCount < numberRecordsProcessed; recordCount++)
            {
                pSearchRecord = &searchResultsPtr[recordCount];

                if (pSearchRecord->SSM_CLI_RecordNamePtr != NULL)
                {
                    if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchRecord->SSM_CLI_RecordNamePtr))
                    {
                        SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                        status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                        /* carry on anyway in the cleanup */
                    }
                }

                if (pSearchRecord->SSM_CLI_IpcAddrPtr != NULL)
                {
                    if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchRecord->SSM_CLI_IpcAddrPtr))
                    {
                        SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                        status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                        /* carry on anyway in the cleanup */
                    }
                }

                if (pSearchRecord->SSM_CLI_PrivateDataPtr != NULL)
                {
                    if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchRecord->SSM_CLI_PrivateDataPtr))
                    {
                        SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                        status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                        /* carry on anyway in the cleanup */
                    }
                }
            }
        }
    }


    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}

/* ########################## SEARCH PRIVATE FUNCTIONS ########################################## */

/** @brief This function processes search results coming back from the server
  * @param[in] pMessagePayload - pointer to the payload section of the message received
  * @param[in] pmessageLen - size of payload received
  * @return SSM_STATUS_OK or SSM_STATUS_BAD_PARAMETER_WARNING

    This is a Blocking method.

  */
SYSTEM_STATUS SSM_CLIENT_ProcessServerSearchResultsMsg( uint8_t * pMessagePayload, uint16_t messageLen)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    uint8_t * pData = pMessagePayload;
    SSM_TLV_STRUCT tlvData;
    SSM_Search_Hdl searchHandle = (SSM_Search_Hdl) 0U;
    uint16_t serialisedNumberSearchRecords;
    uint16_t numberSearchRecords;
    SSM_CLI_SEARCH_NODE_STRUCT* pSearchNode = NULL;
    uint32_t serialisedSearchHandle;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_CLIENT_ProcessServerSearchResultsMsg"));

    SSM_CLIENT_DBG_PARAMS(("pMessagePayload=0x%p, messageLen=0x%X",pMessagePayload, messageLen));

    SSM_CLIENT_DBG_INFO(("processing message"));

    /* lock this function to prevent multiclient access */
    SSM_CLIENT_LockMutex();

    /* sanity check message payload pointer */
    if (pMessagePayload == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("null message pointer"));
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }
    else
    {
        /* get search handle TLV */
        pData = SSM_TLV_Decode(pData, &tlvData);
        if (pData == NULL)
        {
            SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
            status = SSM_STATUS_TLV_DECODE_ERROR;
        }
        else if ((tlvData.type != SSM_TLV_SEARCH_HANDLE) || (tlvData.length != SSM_SEARCH_HANDLE_SIZE))
        {
            SSM_CLIENT_DBG_ERROR(("BAD SEARCH HANDLE FOUND"));
            status = SSM_STATUS_INAVLID_HANDLE_ERROR;
        }
        else
        {
            memcpy(&serialisedSearchHandle, tlvData.dataPtr, (size_t)sizeof(uint32_t));
            searchHandle = ntohl(serialisedSearchHandle);
            SSM_CLIENT_DBG_INFO(("Got search handle = 0x%X", searchHandle));



            if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_GetObject(searchHandle,(void**)&pSearchNode))
            {
                SSM_CLIENT_DBG_ERROR(("SSM_CLIENT_ProcessServerSearchResultsMsg: Failed to lock handle SYSTEMUTIL_HDL_LockHandle()!"));
                status = SSM_STATUS_ERROR;
            }
            /* check node validity */
            else if (pSearchNode->SSM_CLI_SearchHandle != searchHandle)
            {
                SSM_CLIENT_DBG_ERROR(("search handles do not match"));
                status = SSM_STATUS_INAVLID_HANDLE_ERROR;
            }
            else
            {
                pSearchNode->SSM_CLI_SearchAvailable = false;

                /* get number of records TLV */
                pData = SSM_TLV_Decode(pData, &tlvData);
                if (pData == NULL)
                {
                    SSM_CLIENT_DBG_ERROR(("error in SSM_TLV_Decode"));
                    status = SSM_STATUS_TLV_DECODE_ERROR;
                }
                else if ((tlvData.type != SSM_TLV_SEARCH_RESULT_NUMBER_RECORDS) ||
                         (tlvData.length != SSM_CLI_SEARCH_RESULT_LIST_NUMBER_RECORDS_LENGTH) ||
                         (tlvData.length != sizeof(serialisedNumberSearchRecords)))
                {
                    SSM_CLIENT_DBG_INFO(("BAD NUMBER SEARCH RECORDS FOUND, type = %d, len = %d",
                                         tlvData.type, tlvData.length));
                    status = SSM_STATUS_NO_DATA_WARNING;
                }
                else if (SSM_TLV_ExtractData( &tlvData, (uint8_t *) &serialisedNumberSearchRecords) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("error calling SSM_TLV_ExtractData"));
                    status = SSM_STATUS_ERROR;
                }
                else
                {
                    numberSearchRecords = ntohs(serialisedNumberSearchRecords);
                    SSM_CLIENT_DBG_INFO(("Got number of search records = %d", numberSearchRecords));

                    /* add number records to search node */
                    pSearchNode->SSM_CLI_NumberSearchRecords = numberSearchRecords;

                    if (numberSearchRecords == 0U)
                    {
                        pSearchNode->SSM_CLI_ResultsPtr = NULL;
                        SSM_CLIENT_DBG_INFO(("NO RESULTS FOUND pSearchNode->SSM_CLI_ResultsPtr = %X",
                                            pSearchNode->SSM_CLI_ResultsPtr));
                    }
                    else
                    {
                        /* allocate memory for search records */
                        pSearchNode->SSM_CLI_ResultsPtr = (SSM_CLI_PRIVATE_RECORD_STRUCT*)SSM_malloc(numberSearchRecords * sizeof(SSM_CLI_PRIVATE_RECORD_STRUCT));
                        if (pSearchNode->SSM_CLI_ResultsPtr == NULL)
                        {
                            SSM_CLIENT_DBG_ERROR(("error in SSM_malloc"));
                            status = SSM_STATUS_MALLOC_ERROR;
                        }
                        else
                        {

                            SSM_CLIENT_DBG_INFO(("pSearchNode->SSM_CLI_ResultsPtr = %p", pSearchNode->SSM_CLI_ResultsPtr));

                            if (ProcessSearchResultRecords((uint32_t)pSearchNode->SSM_CLI_NumberSearchRecords,
                                                           pData, pSearchNode->SSM_CLI_ResultsPtr) != SSM_STATUS_OK)
                            {
                                status = SSM_STATUS_MSG_UNPACK_ERROR;
                            }
                            else
                            {
                                /* successfully got here so set search results to be available */
                                pSearchNode->SSM_CLI_SearchAvailable = true;
                            }
                        }
                    }
                }
            }
        }
    }

    /* cleanUp in case of error */
    if (status != SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_INFO(("clean up"));
        /* clean-up if neccessary */
        if (pSearchNode != NULL)
        {
            /* free up any malloc'd memory */
            if (pSearchNode->SSM_CLI_ResultsPtr != NULL)
            {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchNode->SSM_CLI_ResultsPtr))
                {
                    SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                }
                pSearchNode->SSM_CLI_ResultsPtr = NULL;
            }
        }
    }
    else
    {
        /* call search callback */
        if (pSearchNode != NULL)
        {
            if (pSearchNode->SSM_CLI_CallBackHandler != NULL)
            {
                SSM_CLIENT_DBG_INFO(("call callback handler with searchHdl = 0x%X, nResults = %lu",
                                      searchHandle, pSearchNode->SSM_CLI_NumberSearchRecords));

                /* As the mutex is still locked there is the possibility for an application that doesn't decouple the
                   callback to get stuck if a SSM CLIENT API function gets called.
                   EVERY SINGLE APPLICATION THAT USES SSM CLIENT HAS TO DECOUPLE THE CALLBACK !!!!!!!!!!!!!!!!!!!!!!!!!!!!!
               */
                pSearchNode->SSM_CLI_CallBackHandler(searchHandle, (uint32_t)pSearchNode->SSM_CLI_NumberSearchRecords);
            }
        }
    }

    /* all done, unlock mutex */
    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}

/* ########################## SEARCH API FUNCTIONS ############################################## */

/** @cond PUBLIC_API */

/** @brief Get search results based on a search specification.
    @param[out] searchHdl  Handle to use when retrieving search results {HANDLE}
    @param[in] searchCriteriaHdl  Handle to a search criteria object defining the components to search for.
    @param[in] searchResultsCb  Pointer to function that will be called when results are available.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @return SSM_STATUS_FATAL_MALLOC_FAILURE
    @return SSM_STATUS_MALLOC_ERROR
    @return SSM_STATUS_BAD_MSG_SETUP_ERROR
    @return SSM_STATUS_MSG_SEND_ERROR
    @return SSM_STATUS_MSG_BUFF_DEALLOCATION_ERROR
    @pre Search criteria created.
    @post

    Get search results based on a search specification.  The search criteria object is no longer required once
    this function returns and may be deleted.

    Reasons for failure:

    1. Failure to obtain search criteria from handle provided.
    2. Failure to allocate memory for record structure.
    3. Failure to create new handle for record.
    4. Failure to create message.
    5. Failure to send message toserver.

    Possible solutions to failures:

    1. Ensure a valid search criteria handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_Search_Create(SSM_API_Search_Hdl* searchHdl,
                                    SSM_API_SearchCriteria_Hdl searchCriteriaHdl,
                                    SSM_API_Search_ResultsCb searchResultsCb)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_SEARCH_NODE_STRUCT * pSearchRecord;
    SSM_SEARCH_CRITERIA_STRUCT * pSearchCriteria;

    IPC_MessageId msgId;
    uint8_t * pSearchRequestMessage = NULL;
    uint8_t * pSearchRequestMessagePayload = NULL;
    uint16_t searchMessagePayloadLength;
    uint16_t returnedSearchMessageLength;
    uint16_t sizeOfSearchHandleTLV;
    uint16_t sizeOfComponentNameTLV;
    SSM_TLV_STRUCT tlvData;
    uint32_t serialisedSearchHandle;
    SYSTEMUTIL_HDL_Handle_t systemutil_handle  = 0U;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_Search_Create"));

    SSM_CLIENT_DBG_PARAMS(("searchHdl=0x%p, searchCriteriaHdl=0x%X, searchResultsCb=0x%X",searchHdl, searchCriteriaHdl,searchResultsCb));

    /* lock this function to prevent multiclient access */
    SSM_CLIENT_LockMutex();

    /* get search criteria */
    if ((pSearchCriteria = SSM_CLIENT_GetSearchCriteriaByHandle(searchCriteriaHdl)) == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("Error in SSM_CLIENT_GetSearchCriteriaByHandle"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if ((pSearchRecord = (SSM_CLI_SEARCH_NODE_STRUCT*)SSM_malloc(sizeof(SSM_CLI_SEARCH_NODE_STRUCT))) == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("Error in SSM_malloc"));
        status = SSM_STATUS_FATAL_MALLOC_FAILURE;
    }
    else
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(g_SSM_client_id,pSearchRecord, &systemutil_handle))
        {
           SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Create: Failed to create new Handle using SYSTEMUTIL_HDL_Create()!"));
           status = SSM_STATUS_ERROR;
        }
        else
        {

            SSM_CLIENT_DBG_INFO(("allocated a search node pSearchRecord = 0x%X", pSearchRecord));

            /* cast address of search record to be used as handle to this search record */
            pSearchRecord->SSM_CLI_SearchHandle = systemutil_handle;
            pSearchRecord->SSM_CLI_CallBackHandler = searchResultsCb;
            pSearchRecord->SSM_CLI_NumberSearchRecords = 0U;
            pSearchRecord->SSM_CLI_ResultsPtr = NULL;

            /* create a message to send to the SSM server */
            sizeOfSearchHandleTLV = SSM_TLV_TYPE_FIELD_SIZE + SSM_TLV_LENGTH_FIELD_SIZE + (uint16_t)sizeof(SSM_API_Search_Hdl);
            sizeOfComponentNameTLV = SSM_TLV_TYPE_FIELD_SIZE + SSM_TLV_LENGTH_FIELD_SIZE + pSearchCriteria->SSM_NameLength;

            /* work out required size of message payload */
            searchMessagePayloadLength = sizeOfSearchHandleTLV + sizeOfComponentNameTLV;

            /* set-up search request message */
            if (SSM_MESSAGE_AllocateMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle,
                                                  searchMessagePayloadLength,
                                                  &returnedSearchMessageLength,
                                                  &pSearchRequestMessage,
                                                  &pSearchRequestMessagePayload) != SSM_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("failed to allocate message buffer"));
                status = SSM_STATUS_MALLOC_ERROR;
            }
            else
            {
                /* copy in details to search request message */
                if (SSM_MESSAGE_AssignMessageType(pSearchRequestMessage, SSM_SEARCH) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("failed to set SSM_SEARCH"));
                    status = SSM_STATUS_BAD_MSG_SETUP_ERROR;
                }
                else if (SSM_MESSAGE_AssignMessageLength(pSearchRequestMessage, returnedSearchMessageLength) != SSM_STATUS_OK)
                {
                    SSM_CLIENT_DBG_ERROR(("failed to assign message length"));
                    status = SSM_STATUS_BAD_MSG_SETUP_ERROR;
                }
                else
                {
                    /* add message payload */
                    /* add search handle to message */
                    tlvData.type = SSM_TLV_SEARCH_HANDLE;
                    tlvData.length = (uint16_t)sizeof(SSM_API_Search_Hdl);
                    serialisedSearchHandle = htonl(systemutil_handle);
                    tlvData.dataPtr = (uint8_t*)&serialisedSearchHandle;
                    pSearchRequestMessagePayload = SSM_TLV_Encode(&tlvData, pSearchRequestMessagePayload);
                    if (pSearchRequestMessagePayload == NULL)
                    {
                        SSM_CLIENT_DBG_ERROR(("failed to set SSM_TLV_SEARCH_HANDLE"));
                        status = SSM_STATUS_BAD_MSG_SETUP_ERROR;
                    }
                    else
                    {
                        tlvData.type = SSM_TLV_COMPONENT_RECORD_NAME_DATA;
                        tlvData.length = pSearchCriteria->SSM_NameLength;
                        tlvData.dataPtr = pSearchCriteria->SSM_NamePtr;
                        pSearchRequestMessagePayload = SSM_TLV_Encode(&tlvData, pSearchRequestMessagePayload);
                        if (pSearchRequestMessagePayload == NULL)
                        {
                            SSM_CLIENT_DBG_ERROR(("failed to set SSM_TLV_SEARCH_CRITERIA"));
                            status = SSM_STATUS_BAD_MSG_SETUP_ERROR;
                        }
                        else
                        {
                            /* request search from SSM server */
                            msgId  = SSM_CLIENT_GetIPCMsgId();
                            if (SSM_CLIENT_SendMessageToServer(pSearchRequestMessage,
                                                               returnedSearchMessageLength,
                                                               msgId) != SSM_STATUS_OK)
                            {
                                SSM_CLIENT_DBG_ERROR(("failed to send message to server"));
                                status = SSM_STATUS_MSG_SEND_ERROR;
                            }
                            else
                            {
                                /* set the search handle for client usage */
                                *searchHdl = pSearchRecord->SSM_CLI_SearchHandle;
                            }
                        }
                    }
                }
            }

            /* free message buffer */
            if (SSM_MESSAGE_FreeMessageBuffer(gpSSM_CLIENT_MemoryPoolHandle, pSearchRequestMessage) != SSM_STATUS_OK)
            {
                SSM_CLIENT_DBG_ERROR(("error in SSM_MESSAGE_FreeMessageBuffer"));
                status = SSM_STATUS_MSG_BUFF_DEALLOCATION_ERROR;
            }
        }

        /* cleanup in case of error */
        if (status != SSM_STATUS_OK)
        {
            SSM_free(pSearchRecord);
        }
    }

    /* all done, unlock mutex */
    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}

/**@endcond */



/** @cond PUBLIC_API */

/** @brief Get a component record from the results list.
    @param[in] searchHdl  Handle to the results returned by SSM_API_SearchComponents.
    @param[in] elem  Element in the results to retrieve.  Should be between 0 and (nbResults - 1) where nbResults was returned by SSM_API_GetNbResults.
    @param[out] recordHdl  Handle to component record at the position in the results specified by element.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @return SSM_STATUS_BAD_PARAMETER_WARNING
    @return SSM_STATUS_ERROR
    @return SSM_STATUS_FATAL
    @pre Search criteria created and the search call-back must have been called.
    @post

    Reasons for failure:

    1. Failure to lock/unlock handle.


    Possible solutions to failures:

    1. Ensure a valid search criteria handle is provided.

    This is a BLOCKING method.

*/
SYSTEM_STATUS SSM_API_Search_GetResult(SSM_API_Search_Hdl searchHdl, uint32_t elem, SSM_API_ComponentRecord_Hdl* recordHdl)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_SEARCH_NODE_STRUCT * pSearchNodePtr;
    SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecordStruct;

    SSM_CLIENT_DBG_FN_ENTRY("SSM_API_Search_GetResult");

    SSM_CLIENT_DBG_PARAMS(("searchHdl=0x%X, elem = %lu, recordHdl=0x%p", searchHdl, elem, recordHdl));

    /* lock this function to prevent multiclient access */
    SSM_CLIENT_LockMutex();


    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(searchHdl,(void**)&pSearchNodePtr))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_Search_GetResult: Failed to lock Handle using SYSTEMUTIL_HDL_LockHandle()!"));
       status = SSM_STATUS_FATAL;
    }
    else if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_HDL_UnlockHandle(searchHdl))
    {
       SSM_CLIENT_DBG_ERROR(("SSM_API_Search_GetResult: Failed to create unlock handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
       status = SSM_STATUS_FATAL;
    }
    else if (pSearchNodePtr->SSM_CLI_SearchHandle!= searchHdl)
    {
        SSM_CLIENT_DBG_ERROR(("invalid handle"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (elem >= pSearchNodePtr->SSM_CLI_NumberSearchRecords)
    {
        SSM_CLIENT_DBG_ERROR(("elem too big (it must be less than %lu)",
                               pSearchNodePtr->SSM_CLI_NumberSearchRecords));
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }
    else if (pSearchNodePtr->SSM_CLI_SearchAvailable != true)
    {
        SSM_CLIENT_DBG_ERROR(("SEARCH UNAVAILABLE"));
        status = SSM_STATUS_ERROR;
    }
    else
    {
        pSearchRecordStruct = &pSearchNodePtr->SSM_CLI_ResultsPtr[elem];

        if (pSearchRecordStruct == NULL)
        {
            SSM_CLIENT_DBG_FATAL(("something really wrong"));
            status = SSM_STATUS_FATAL;
        }
        else
        {
            *recordHdl = pSearchRecordStruct->SSM_CLI_ClientRecordHandle;
        }
    }

    /* all done, unlock mutex */
    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_RETURN(("*recordHdl=0x%X", (recordHdl != NULL) ? *recordHdl : 0xFFFFFFFF));
    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/** @endcond */


/** @cond PUBLIC_API */

/** @brief Delete a search.
    @param[in] searchHdl Handle to the search object to delete.
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @return SSM_STATUS_FATAL_MALLOC_FAILURE
    @pre Search structure have been created.
    @post Resources associated with search structure released.


    Delete a search.  This frees all resources associated with it.

    Reasons for failure:

    1. Failure to lock/unlock handle.
    2. Failure to free resources.

    Possible solutions to failures:

    1. Ensure a valid search criteria handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_Search_Delete(SSM_API_Search_Hdl searchHdl)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_CLI_SEARCH_NODE_STRUCT * pSearchNodePtr;
    SSM_CLI_PRIVATE_RECORD_STRUCT * pSearchRecordStruct;
    uint32_t nMaxNumberRecords;
    uint32_t recordCount;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_Search_Delete"));

    SSM_CLIENT_DBG_PARAMS(("searchHdl=0x%X", searchHdl));


    /* lock this function to prevent multiclient access */
    SSM_CLIENT_LockMutex();

    SSM_CLIENT_DBG_INFO(("deleting records for search handle 0x%X", searchHdl));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(searchHdl,(void**)&pSearchNodePtr))
    {
        SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Delete:Failed in call to SYSTEMUTIL_HDL_LockHandle()"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(searchHdl))
    {
        SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Delete:Failed in call to SYSTEMUTIL_HDL_UnlockHandle()"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (searchHdl != pSearchNodePtr->SSM_CLI_SearchHandle)
    {
        SSM_CLIENT_DBG_ERROR(("search handles in search node do not match"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_HDL_Destroy(searchHdl) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Delete:Failed in call to SYSTEMUTIL_HDL_Destroy()"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else
    {
        /* set search unavailable immediately */
        pSearchNodePtr->SSM_CLI_SearchAvailable = false;

        nMaxNumberRecords = pSearchNodePtr->SSM_CLI_NumberSearchRecords;

        for (recordCount = 0U; recordCount < nMaxNumberRecords; recordCount++)
        {
            SSM_CLIENT_DBG_INFO(("deleting record %lu", recordCount));
            pSearchRecordStruct = &pSearchNodePtr->SSM_CLI_ResultsPtr[recordCount];

            /* free dynamic data ptrs */
            if (pSearchRecordStruct->SSM_CLI_RecordNamePtr != NULL)
            {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchRecordStruct->SSM_CLI_RecordNamePtr))
                {
                    SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                    /* carry on anyway and try to free the rest of the memory */
                }
            }
            if (pSearchRecordStruct->SSM_CLI_IpcAddrPtr != NULL)
            {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchRecordStruct->SSM_CLI_IpcAddrPtr))
                {
                    SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                    /* carry on anyway and try to free the rest of the memory */
                }
            }
            if (pSearchRecordStruct->SSM_CLI_PrivateDataPtr != NULL)
            {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchRecordStruct->SSM_CLI_PrivateDataPtr))
                {
                    SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                    /* carry on anyway and try to free the rest of the memory */
                }
            }
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(pSearchRecordStruct->SSM_CLI_ClientRecordHandle))
            {
                SSM_CLIENT_DBG_ERROR(("Failed to destroy handle in SYSTEMUTIL_HDL_Destroy"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                /* carry on anyway and try to free the rest of the memory */
            }
        }

        /* free node results pointer */
        if (pSearchNodePtr->SSM_CLI_ResultsPtr != NULL)
        {
            /* memset to NULL to invalidate any possible reference to the records */
            memset(pSearchNodePtr->SSM_CLI_ResultsPtr, 0,
                   (size_t) (nMaxNumberRecords * sizeof(SSM_CLI_PRIVATE_RECORD_STRUCT)));

            if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchNodePtr->SSM_CLI_ResultsPtr))
            {
                SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                /* carry on anyway and try to free the rest of the memory */
            }
        }

        /* free the node itself */
        /* memset to NULL to invalidate any possible reference to the search */
        memset(pSearchNodePtr, 0, sizeof(SSM_CLI_SEARCH_NODE_STRUCT));
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchNodePtr))
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            /* carry on anyway and try to free the rest of the memory */
        }
    }

    if (status == SSM_STATUS_OK)
    {
       SSM_CLIENT_DBG_INFO(("deleted search node ok"));
    }


    /* all done, unlock mutex */
    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/** @endcond */


