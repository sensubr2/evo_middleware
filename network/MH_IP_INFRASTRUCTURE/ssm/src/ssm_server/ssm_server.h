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


    Change History

    Date        Author      Description
    03/03/06    A. Bolt     Initial File
    11/03/06    N. Garbett  Added Server specific structures
    07/04/06    N. Garbett  Corrected NEXT_SERVER_HANDLE_OFFSET
    03/05/06    Y. Pasquali Modified the value of SSM_SERVER_MEMORY_BUFFER_SIZE and SSM_SERVER_MEMORY_CHUNK_SIZE

*************************************************************************/

#ifndef SSM_SERVER_H
#define SSM_SERVER_H

#include <stdint.h>
#include "memman_api.h"


/** @brief Message id server indicator bit */
#define SSM_SERVER_MESSAGE_ID_MASK 0x80000000

/** @brief Difference between SSM Server Handles */
#define NEXT_SERVER_HANDLE_OFFSET 0x0001

/** @brief Max retry count when terminating ssm server */
#define SSM_SERVER_MAX_RETRY_COUNT (10U)

/* @brief Global SSM_SERVER memory pool handle pointer */
extern MEMMAN_API_MemoryPoolHandle *gpSSM_SERVER_MemoryPoolHandle;
extern SYSTEMUTIL_CTX_Context g_ssm_server_ctx;
extern SYSTEMUTIL_CTX_Context g_ssm_server_xml_ctx;


/** @brief structure used to send the message usign ITC */
typedef struct SSM_Server_ITC_Payload
{
    uint8_t*    message;
    void*       handle;
    uint32_t    messageLen;
} SSM_SVR_PRIVATE_ITC_PAYLOAD;

/** @brief structure used to hold the Server data structure
*/
typedef struct SSM_Server_Record
{
    SSM_ComponentRecord_Hdl     SSM_SVR_SystemRecordHandle; /**< System component record handle */
    uint8_t*                    SSM_SVR_RecordNamePtr;  /**< Pointer to storage location for name of component */
    uint8_t*                    SSM_SVR_IpcAddrPtr;     /**< Pointer to storage location for IPC address of component */
    uint8_t*                    SSM_SVR_PrivateDataPtr; /**< Pointer to storage location ofprivate data assoc with component */
    uint16_t                    SSM_SVR_PrivateDataLength; /**< Length of Private Data */
    struct SSM_Server_Record  * SSM_SVR_NextRecordPtr;  /**< Pointer to next component record */
} SSM_SVR_PRIVATE_RECORD_STRUCT;

/** @brief Structure to hold linked list of search results */
typedef struct SSM_Server_SearchResultListElementStruct
{
    SSM_SEARCH_RECORD_STRUCT    SSM_SVR_SearchRecord; /**< Search record found from matching entry in database */
    struct SSM_Server_SearchResultListElementStruct * SSM_SVR_NextElementPtr; /**< Pointer to next element in the list */
} SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT;

/** @brief Structure of search result list */
typedef struct SSM_Server_SearchResultListStruct
{
    SSM_Search_Hdl SSM_SearchHandle;      /**< Search handle to id search results in client */
    uint16_t       SSM_SVR_NumberRecords; /**< Number of records in search list */
    uint16_t       SSM_SVR_TotalDynamicDataSize; /**< Total size of record list */
    SSM_SVR_SEARCH_RESULT_LIST_ELEMENT_STRUCT * SSM_SVR_SearchResultListPtr; /**< Search result list ptr */
} SSM_SVR_SEARCH_RESULT_LIST;


/** @brief Size of SSM_SVR_NumberRecords
 *  MUST CHANGE if datatype of SSM_SVR_NumberRecords changes
 */
#define SSM_SVR_SEARCH_RESULT_LIST_NUMBER_RECORDS_LENGTH (sizeof(uint16_t))


/** @brief Retrieve the SSM IPC server handle
  * @return IPC_SERVER_Handle
  */
IPC_SERVER_Handle SSM_SERVER_GetServerIPCHandle(void);


/**  @brief Returns pointer to the Component Table
  *  @param[in,out] ppComponentTablePtr pointer to pointer to set location
  *  where Component Table is found
  *
  *  Retrieves the location of the first element of the Component Table
  */
SYSTEM_STATUS SSM_GetComponentTable(SSM_SVR_PRIVATE_RECORD_STRUCT** ppComponentTablePtr);


/**  @brief GetUpdateTable
  *  @param[in,out] ppUpdateTablePtr pointer to pointer of table update
  *
  *  Gets update table pointer
  */
SYSTEM_STATUS SSM_GetUpdateTable(SSM_SVR_PRIVATE_RECORD_STRUCT** ppUpdateTablePtr);


/**  @brief Gets next component record
  *  @param[out] pCurrentRecordPtr pointer to next record
  *
  *  Gets next component record
  */
SSM_SVR_PRIVATE_RECORD_STRUCT* SSM_GetNextRecord(const SSM_SVR_PRIVATE_RECORD_STRUCT* pCurrentRecordPtr);



/** @brief Send a message to the client
  * @param[in] connectionHandle IPC connection handle
  * @param[in] message The incoming message
  * @param[in] messageLen The length of the incoming message
  * @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
  *
  */
SYSTEM_STATUS SSM_SERVER_SendMessageToClient(IPC_ConnectionHandle connectionHandle,
                                             const uint8_t * message,
                                             uint16_t messageLen);


/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @param[out] newRecord True if this is a new record, else false
  * @return SSM_STATUS_OK if record is found else return SSM_STATUS_NO_DATA_WARNING
  *
  */
SYSTEM_STATUS SSM_InsertRecord(SSM_ComponentRecord_Hdl recordHandle,
                               SSM_SVR_PRIVATE_RECORD_STRUCT** recordPtr,
                               bool * newRecord);

/** @brief Remove the record with the specified handle from the server list
  * @param[in] recordHandle the handle of the record of find
  * @return SSM_STATUS_OK if record is found else return SSM_STATUS_NO_DATA_WARNING
  *
  */
/*                                                                            */
/*                                                                            */
SYSTEM_STATUS SSM_RemoveRecord(SSM_ComponentRecord_Hdl recordHandle);


/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] componentRecordPtr Pointer to the record if found
  * @param[in] length
  * @param[in] namePtr
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  *
  */
SYSTEM_STATUS SSM_StoreRecordName( SSM_ComponentRecord_Hdl recordHandle,
                                   SSM_SVR_PRIVATE_RECORD_STRUCT* componentRecordPtr,
                                   uint16_t length,
                                   uint8_t * namePtr);


/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @param[in] length Length of IPC address
  * @param[in] inAddressPtr Pointer to IPC address
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  */
SYSTEM_STATUS SSM_StoreIPCAddress( SSM_ComponentRecord_Hdl recordHandle,
                                   SSM_SVR_PRIVATE_RECORD_STRUCT* recordPtr,
                                   uint16_t length,
                                   uint8_t * inAddressPtr );


/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] componentRecordPtr Pointer to the record if found
  * @param[in] length
  * @param[in] inDataPtr
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  *
  */
SYSTEM_STATUS SSM_StorePrivateDataLength( SSM_ComponentRecord_Hdl recordHandle,
                                          SSM_SVR_PRIVATE_RECORD_STRUCT * componentRecordPtr,
                                          uint16_t length,
                                          const uint8_t * inDataPtr );


/*  SSM_StorePrivateData                                                      */
/*                                                                            */
/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @param[in] privateDatalength Length of private data
  * @param[in] privateDataPtr Pointer to private data
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  */
SYSTEM_STATUS SSM_StorePrivateData( SSM_ComponentRecord_Hdl recordHandle,
                                    SSM_SVR_PRIVATE_RECORD_STRUCT* recordPtr,
                                    uint16_t privateDatalength,
                                    uint8_t * privateDataPtr );

/** @ brief Cleans up SSM server ready to enter shutdown state
  *
  */
SYSTEM_STATUS SSM_SERVER_CleanUp(void);

/** @brief Function to delete all component records
  */
SYSTEM_STATUS SSM_SERVER_DeleteAllRecords(void);

#ifdef SSM_COMPONENT_TEST
#define SSM_PRIVATE
#else
#define SSM_PRIVATE static
#endif

#endif /* SSM_SERVER_H */

