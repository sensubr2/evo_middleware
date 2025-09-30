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

    Description:
    This module provides all the functions necessary for searching the
    database.


    Change History

    Date        Author      Description
    12/03/06    A. Bolt     Initial File
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>

#include "system_common.h"
#include "ssm_CommonPrivateHeader.h"
#include "ssm_api_componentrecord.h"
#include <ssm_server.h>
#include "ssm_server_search.h"
#include "memman_api.h"
#include "ssm_message.h"
#include "ssm_tlv.h"
#include "diag_log.h"
#include "ssm_debug.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/**@ brief Define to report search results for test purposes only */
/*#define SSM_SERVER_SEARCH_TESTING_ENABLED*/

/*########################## PRIVATE FUNCTION FORWARD DECLARATIONS ##################*/

#ifdef SSM_SERVER_SEARCH_TESTING_ENABLED
/** @brief Displays search results for test purposes only
 *  @param[in] listPtr Search results list
 *
 * Search the database for component records that match the given search criteria
 */
static void TEST_DisplaySearchList(SSM_SVR_SEARCH_RESULT_LIST * listPtr);
#endif


/* ######################################## STATIC FUNCTIONS ######################### */

/** @brief Function to add records to search result list
  * @param[in] listPtr Pointer to search result list
  * @param[in] recordPtr Pointer to record to be added to result list
  * @return SEVERITY_NONE or SSM_STATUS_ERROR
  *
  */
static SYSTEM_STATUS SSM_SERVER_AddToSearchResultList(SSM_SVR_SEARCH_RESULT_LIST    * listPtr,
                                                      const SSM_SVR_PRIVATE_RECORD_STRUCT * recordPtr)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT ** ppElement = NULL;
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT * pCurElement = NULL;
    uint16_t nNameDataLength;
    uint16_t nIPCAddrDataLength;
    uint16_t nPrivateDataLength;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_AddToSearchResultList"));

    do
    {
        if ((listPtr == NULL) || (recordPtr == NULL))
        {
            SSM_SERVER_DBG_ERROR(("NULL input paramater"));
            status = SSM_STATUS_BAD_PARAMETER_WARNING;
            break;
        }

        SSM_SERVER_DBG_INFO(("add entry to list"));
        /* point ppElement to address of the start of the list */
        ppElement = &listPtr->SSM_SVR_SearchResultListPtr;
        SSM_SERVER_DBG_INFO(("*ppElement = %p", *ppElement));

        /* find the end of the list */
        while (*ppElement != NULL)
        {
            SSM_SERVER_DBG_INFO(("go to next"));
            /* store current element pointer for prev/next assignment below if needed */
            pCurElement = *ppElement;
            /* assign ppElement to address of next pointer, which will deref in malloc below */
            ppElement = &(*ppElement)->SSM_SVR_NextElementPtr;
        }

        SSM_SERVER_DBG_INFO(("malloc, ptCurElementPtr = %p, *ppElement = %p", pCurElement, *ppElement));
        /* malloc some memory for this element */
        *ppElement = MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U,
                                             sizeof(SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT));
        if (*ppElement != NULL)
        {
            SSM_SERVER_DBG_INFO(("add to list, *ppElement = %p", *ppElement));
            (*ppElement)->SSM_SVR_NextElementPtr = NULL;

            if (pCurElement != NULL)
            {
                SSM_SERVER_DBG_INFO(("assign prev and next"));
                /* assign prev and next pointers */
                pCurElement->SSM_SVR_NextElementPtr = *ppElement;
            }

            /* put record into this struct */
            (*ppElement)->SSM_SVR_SearchRecord.SSM_SystemRecordHandle = recordPtr->SSM_SVR_SystemRecordHandle;
            (*ppElement)->SSM_SVR_SearchRecord.SSM_IpcAddrPtr = recordPtr->SSM_SVR_IpcAddrPtr;
            (*ppElement)->SSM_SVR_SearchRecord.SSM_RecordNamePtr = recordPtr->SSM_SVR_RecordNamePtr;
            (*ppElement)->SSM_SVR_SearchRecord.SSM_PrivateDataPtr = recordPtr->SSM_SVR_PrivateDataPtr;

            /* work out size of this record including dynamic data buffers */
            nNameDataLength = (uint16_t)strlen((char*)recordPtr->SSM_SVR_RecordNamePtr);
            SSM_SERVER_DBG_INFO(("nNameDataLength = %d", nNameDataLength));
            (*ppElement)->SSM_SVR_SearchRecord.SSM_RecordNameLength = nNameDataLength;

            nIPCAddrDataLength = (uint16_t)strlen((char*)recordPtr->SSM_SVR_IpcAddrPtr);
            SSM_SERVER_DBG_INFO(("nIPCAddrDataLength = %d", nIPCAddrDataLength));
            (*ppElement)->SSM_SVR_SearchRecord.SSM_IPCAddrLength = nIPCAddrDataLength;

            nPrivateDataLength = recordPtr->SSM_SVR_PrivateDataLength;
            SSM_SERVER_DBG_INFO(("nPrivateDataLength = %d", nPrivateDataLength));
            (*ppElement)->SSM_SVR_SearchRecord.SSM_PrivateDataLength = nPrivateDataLength;

            /* add size of this record element to total size of this list */
            listPtr->SSM_SVR_TotalDynamicDataSize +=
                                    (*ppElement)->SSM_SVR_SearchRecord.SSM_RecordNameLength +
                                    (*ppElement)->SSM_SVR_SearchRecord.SSM_IPCAddrLength +
                                    (*ppElement)->SSM_SVR_SearchRecord.SSM_PrivateDataLength;

            /* increment number in list */
            listPtr->SSM_SVR_NumberRecords++;

            status = SSM_STATUS_OK;
        }
    }
    while (0);

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/** @brief Function to delete search results list
  * @param[in] listPtr Pointer to search result list
  * @param[in] connectionHandle IPC Connection Handle
  * @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
  *
  */
static SYSTEM_STATUS SSM_SERVER_SearchDeleteResultsList(const SSM_SVR_SEARCH_RESULT_LIST * listPtr)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT * pElement = NULL;
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT * pNextElement = NULL;
    uint32_t count = 0U;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_SearchDeleteResultsList"));

    if (listPtr != NULL)
    {
        SSM_SERVER_DBG_INFO(("number entries = %d",listPtr->SSM_SVR_NumberRecords));

        /* point to start of list */
        pElement = listPtr->SSM_SVR_SearchResultListPtr;
        SSM_SERVER_DBG_INFO(("ptr = %p", pElement));

        /* find the end of the list */
        while ((pElement != NULL) && (count < listPtr->SSM_SVR_NumberRecords))
        {
            SSM_SERVER_DBG_INFO(("Deleting entry:    %lu", count));

            /* store next */
            pNextElement = pElement->SSM_SVR_NextElementPtr;

            /* delete this entry */
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, pElement))
            {
                SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                break;
            }

            count++;

            pElement = pNextElement;
        }

        /* check count to see if the delete really worked */
        if (count == listPtr->SSM_SVR_NumberRecords)
        {
            status = SSM_STATUS_OK;
        }
        else
        {
            SSM_SERVER_DBG_ERROR(("Error deleting all records deleted %lu of %d",
                                count, (int)listPtr->SSM_SVR_NumberRecords));
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/** @brief Function to send search results back to client
  * @param[in] listPtr Pointer to search result list
  * @param[in] connectionHandle IPC Connection Handle
  * @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
  *
  */
static SYSTEM_STATUS SSM_SERVER_SearchSendResultsToClient(const SSM_SVR_SEARCH_RESULT_LIST * listPtr,
                                                       IPC_ConnectionHandle connectionHandle)
{
    SYSTEM_STATUS status;
    uint16_t sizeOfSearchRecordBlockStaticLengthData;
    uint16_t sizeOfSearchHandleBlock;
    uint16_t sizeOfNumberRecordsBlock;
    uint16_t requiredPayloadSize;
    uint16_t actualMessageSize;
    uint8_t * pMessage;
    uint8_t * pMessagePayload;
    SSM_TLV_STRUCT tlvData;
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT * pElement = NULL;
    uint32_t recordCount = 0U;
    bool     memAllocated = false;
    uint32_t    serialisedSearchHeader, serialisedComponentRecordHandle;
    uint16_t    serialisedNumberRecords;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_SearchSendResultsToClient"));

    /* work out total size of message */

    /* size for search handle = T + L + search handle size */
    sizeOfSearchHandleBlock = (uint16_t)SSM_TLV_TYPE_FIELD_SIZE + (uint16_t)SSM_TLV_LENGTH_FIELD_SIZE +
                              (uint16_t)SSM_SEARCH_HANDLE_SIZE;

    /* size for number of records = TLV (T + L + records number length */
    sizeOfNumberRecordsBlock = (uint16_t)SSM_TLV_TYPE_FIELD_SIZE + (uint16_t)SSM_TLV_LENGTH_FIELD_SIZE +
                               (uint16_t)SSM_SVR_SEARCH_RESULT_LIST_NUMBER_RECORDS_LENGTH;

    /* static elements of search results include the TLV type and length bytes, and the */
    /* number of bytes needed for a record handle. The dynamic data (i.e. the name ptr etc) */
    /* will have a length held in SSM_SVR_TotalDynamicDataSize. As such, here we just need */
    /* to work out the size for all the TLV headers and the record handle. */
    /* There are SSM_SEARCH_RECORD_STRUCT_NUM_ELEMENTS * TLV's in this message for EACH */
    /* record found, one of which is static (the record handle) ane the others all for */
    /* dynamic length data. */
    sizeOfSearchRecordBlockStaticLengthData =
            (((uint16_t)SSM_TLV_TYPE_FIELD_SIZE + (uint16_t)SSM_TLV_LENGTH_FIELD_SIZE) * (uint16_t)SSM_SEARCH_RECORD_STRUCT_NUM_DYNAMIC_ELEMENTS) +
            ((uint16_t)SSM_TLV_TYPE_FIELD_SIZE + (uint16_t)SSM_TLV_LENGTH_FIELD_SIZE + (uint16_t)SSM_SYSTEM_RECORD_HANDLE_SIZE);

    requiredPayloadSize = sizeOfSearchHandleBlock +
                           sizeOfNumberRecordsBlock +
                           (listPtr->SSM_SVR_NumberRecords * sizeOfSearchRecordBlockStaticLengthData) +
                           listPtr->SSM_SVR_TotalDynamicDataSize;

    SSM_SERVER_DBG_INFO(("sizeOfSearchHandleBlock = %d", sizeOfSearchHandleBlock));
    SSM_SERVER_DBG_INFO(("sizeOfNumberRecordsBlock = %d", sizeOfNumberRecordsBlock));
    SSM_SERVER_DBG_INFO(("sizeOfSearchRecordBlockStaticLengthData = %d", sizeOfSearchRecordBlockStaticLengthData));
    SSM_SERVER_DBG_INFO(("SSM_SVR_TotalDynamicDataSize = %d", listPtr->SSM_SVR_TotalDynamicDataSize));
    SSM_SERVER_DBG_INFO(("requiredPayloadSize = %d", requiredPayloadSize));

    status = SSM_MESSAGE_AllocateMessageBuffer(gpSSM_SERVER_MemoryPoolHandle,
                                               requiredPayloadSize, &actualMessageSize,
                                               &pMessage, &pMessagePayload);
    if (status == SSM_STATUS_OK)
    {
        memAllocated = true;

        status = SSM_MESSAGE_AssignMessageType(pMessage, SSM_SEARCH_RESULT);
        if (status == SSM_STATUS_OK)
        {
            status = SSM_MESSAGE_AssignMessageLength(pMessage, requiredPayloadSize);
            if (status == SSM_STATUS_OK)
            {
                /* add search handle to return message */
                tlvData.type = SSM_TLV_SEARCH_HANDLE;
                tlvData.length = (uint16_t)SSM_SEARCH_HANDLE_SIZE;
                SSM_SERVER_DBG_INFO(("Encoding search handle %lu", listPtr->SSM_SearchHandle));
                serialisedSearchHeader = htonl((uint32_t) listPtr->SSM_SearchHandle);
                tlvData.dataPtr = (uint8_t*)&serialisedSearchHeader;

                /* add TLV to message payload */
                pMessagePayload = SSM_TLV_Encode(&tlvData, pMessagePayload);

                /* add number of records TLV to payload */
                tlvData.type = SSM_TLV_SEARCH_RESULT_NUMBER_RECORDS;
                tlvData.length = (uint16_t)SSM_SVR_SEARCH_RESULT_LIST_NUMBER_RECORDS_LENGTH;
                serialisedNumberRecords = htons((uint16_t) listPtr->SSM_SVR_NumberRecords);
                tlvData.dataPtr = (uint8_t*)&serialisedNumberRecords;

                /* add TLV to message payload */
                pMessagePayload = SSM_TLV_Encode(&tlvData, pMessagePayload);

                /* point to start of list */
                pElement = listPtr->SSM_SVR_SearchResultListPtr;
                /* find the end of the list */
                while ((pElement != NULL) && (recordCount < listPtr->SSM_SVR_NumberRecords))
                {
                    /* add search record to return message */
                    tlvData.type = SSM_TLV_COMPONENT_RECORD_HANDLE;
                    tlvData.length = (uint16_t)SSM_SYSTEM_RECORD_HANDLE_SIZE;
                    serialisedComponentRecordHandle = htonl((uint32_t) pElement->SSM_SVR_SearchRecord.SSM_SystemRecordHandle);
                    tlvData.dataPtr = (uint8_t*)&serialisedComponentRecordHandle;
                    /* add TLV to message payload */
                    pMessagePayload = SSM_TLV_Encode(&tlvData, pMessagePayload);

                    /* add name to message */
                    tlvData.type = SSM_TLV_COMPONENT_RECORD_NAME_DATA;
                    tlvData.length = pElement->SSM_SVR_SearchRecord.SSM_RecordNameLength;
                    tlvData.dataPtr = (uint8_t*)pElement->SSM_SVR_SearchRecord.SSM_RecordNamePtr;
                    SSM_SERVER_DBG_INFO(("name = %s", pElement->SSM_SVR_SearchRecord.SSM_RecordNamePtr));
                    /* add TLV to message payload */
                    pMessagePayload = SSM_TLV_Encode(&tlvData, pMessagePayload);

                    /* add ipc addr to message */
                    tlvData.type = SSM_TLV_COMPONENT_IPC_ADDRESS_DATA;
                    tlvData.length = pElement->SSM_SVR_SearchRecord.SSM_IPCAddrLength;
                    tlvData.dataPtr = (uint8_t*)pElement->SSM_SVR_SearchRecord.SSM_IpcAddrPtr;
                    SSM_SERVER_DBG_INFO(("ipc = %s", pElement->SSM_SVR_SearchRecord.SSM_IpcAddrPtr));
                    /* add TLV to message payload */
                    pMessagePayload = SSM_TLV_Encode(&tlvData, pMessagePayload);

                    /* add private data */
                    tlvData.type = SSM_TLV_COMPONENT_PRIVATE_DATA;
                    tlvData.length = pElement->SSM_SVR_SearchRecord.SSM_PrivateDataLength;
                    tlvData.dataPtr = (uint8_t*)pElement->SSM_SVR_SearchRecord.SSM_PrivateDataPtr;
                    /* add TLV to message payload */
                    pMessagePayload = SSM_TLV_Encode(&tlvData, pMessagePayload);

                    recordCount++;
                    pElement = pElement->SSM_SVR_NextElementPtr;
                }

                /* send message to client */
                status = SSM_SERVER_SendMessageToClient(connectionHandle, pMessage, actualMessageSize);
            }
        }
    }

    /* free message */
    if (memAllocated == true)
    {
        if (SSM_MESSAGE_FreeMessageBuffer(gpSSM_SERVER_MemoryPoolHandle, pMessage) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error in SSM_MESSAGE_FreeMessageBuffer"));
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}






#ifdef SSM_SERVER_SEARCH_TESTING_ENABLED
/** @brief Displays search results for test purposes only
 *  @param[in] listPtr Search results list
 *
 * Search the database for component records that match the given search criteria
 */
static void TEST_DisplaySearchList(SSM_SVR_SEARCH_RESULT_LIST * listPtr)
{
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT * pElement = NULL;
    uint32_t count = 0;

    SSM_SERVER_DBG_FN_ENTRY(("TEST_DisplaySearchList"));

    if (listPtr != NULL)
    {
        SSM_SERVER_DBG_INFO(("number entries = %lu", listPtr->SSM_SVR_NumberRecords));

        /* point to start of list */
        pElement = listPtr->SSM_SVR_SearchResultListPtr;
        SSM_SERVER_DBG_INFO(("ptr = %p", pElement));

        /* find the end of the list */
        while (pElement != NULL)
        {
            SSM_SERVER_DBG_INFO(("Entry:    %lu,", count));
            SSM_SERVER_DBG_INFO(("Handle:   %lu", pElement->SSM_SVR_SearchRecord.SSM_SystemRecordHandle));
            SSM_SERVER_DBG_INFO(("IPCAddr:  %s", pElement->SSM_SVR_SearchRecord.SSM_IpcAddrPtr));
            SSM_SERVER_DBG_INFO(("Name:     %s", pElement->SSM_SVR_SearchRecord.SSM_RecordNamePtr));

            count++;
            pElement = pElement->SSM_SVR_NextElementPtr;
        }
    }

    SSM_SERVER_DBG_FN_EXIT(0);

}
#endif

/* ######################################## LOCAL FUNCTIONS ########################## */

/** @brief Search database for iven search criteria
 * @param[in] searchHandle Search handle
 * @param[in] searchCriteria Search Criteria
 * @param[in] connectionHandle IPC Connection Handle
 *
 * Search the database for component records that match the given search criteria
 */
SYSTEM_STATUS SSM_SERVER_SearchDatabase(SSM_Search_Hdl searchHandle,
                                        const SSM_SEARCH_CRITERIA_STRUCT * searchCriteria,
                                        IPC_ConnectionHandle connectionHandle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_SVR_PRIVATE_RECORD_STRUCT * pComponentListPtr;
    SSM_SVR_SEARCH_RESULT_LIST    searchResultList;
    bool     foundMatch;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_SearchDatabase"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("searchHandle=0x%X, searchCriteria=0x%X, connectionHandle=0x%X",searchHandle,searchCriteria,connectionHandle));


    /* initialise values in search node */
    searchResultList.SSM_SVR_SearchResultListPtr = NULL;
    searchResultList.SSM_SVR_NumberRecords = 0U;
    searchResultList.SSM_SVR_TotalDynamicDataSize = 0U;
    searchResultList.SSM_SearchHandle = searchHandle;

    if (SSM_GetComponentTable(&pComponentListPtr) != SSM_STATUS_OK)
    {
        SSM_SERVER_DBG_ERROR(("error in SSM_GetComponentTable"));
        status = SSM_STATUS_ERROR;
    }
    else
    {
        SSM_SERVER_DBG_INFO(("search database for name (%s)",  searchCriteria->SSM_NamePtr));

        while ((pComponentListPtr != NULL) && (status == SSM_STATUS_OK))
        {
            /* reset found match flag */
            foundMatch = false;

            /* check to see if we have to search by name */
            if (searchCriteria->SSM_SearchOnName == true)
            {
                /* check if there is a corruption in the database */
                if (pComponentListPtr->SSM_SVR_RecordNamePtr == NULL)
                {
                    SSM_SERVER_DBG_ERROR(("Record %X in the database has a NULL name pointer!", pComponentListPtr->SSM_SVR_SystemRecordHandle));
                }
                else
                {
                    /* does this name match the search criteria */
                    if (strcmp((char*)pComponentListPtr->SSM_SVR_RecordNamePtr,
                               (char*)searchCriteria->SSM_NamePtr) == 0)

                    {
                        foundMatch = true;
                    }
                }
            }

            /* have we found a matching record */
            if (foundMatch == true)
            {
                SSM_SERVER_DBG_INFO(("MATCH FOUND, ADD TO SEARCH RESULTS LIST (name = %s)",
                                     searchCriteria->SSM_NamePtr));
                if (SSM_SERVER_AddToSearchResultList(&searchResultList, pComponentListPtr) != SSM_STATUS_OK)
                {
                    SSM_SERVER_DBG_ERROR(("error in SSM_SERVER_AddToSearchResultList"));
                    status = SSM_STATUS_ERROR;
                }
            }

            /* move to next record */
            pComponentListPtr = SSM_GetNextRecord(pComponentListPtr);
        }

#ifdef SSM_SERVER_SEARCH_TESTING_ENABLED
        TEST_DisplaySearchList(&searchResultList);
#endif

        if (SSM_SERVER_SearchSendResultsToClient(&searchResultList, connectionHandle) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("error in SSM_SERVER_SearchSendResultsToClient"));
            status = SSM_STATUS_ERROR;
        }

        SSM_SERVER_DBG_INFO(("deleting search results list"));
        if ((SSM_SERVER_SearchDeleteResultsList(&searchResultList)) != SSM_STATUS_OK)
        {
            SSM_SERVER_DBG_ERROR(("failed to delete search results list"));
            status = SSM_STATUS_ERROR;
        }

    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

