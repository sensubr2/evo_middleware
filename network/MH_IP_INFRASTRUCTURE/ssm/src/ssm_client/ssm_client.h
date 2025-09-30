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
    11/03/06    N. Garbett  Added Structure definitions specific to the SSM client
                            Added FIFO SSM address, Added #defs

*************************************************************************/

#ifndef SSM_SEARCHCLIENT_H
#define SSM_SEARCHCLIENT_H

#include <stdint.h>
#include "memman_api.h"
#include "ssm_api_componentrecord.h"
#include "ssm_api_search.h"

/** @defgroup SSM_Client SSM Client Library
  * This module contains definitions and interfaces private to the SSM search component
  */

#define SSM_CLI_RECORD_STRUCT_SIZE sizeof(SSM_CLI_PRIVATE_RECORD_STRUCT)

/** @brief SSM Server address */
#ifdef IPC_ENABLE_TCP
#define SSM_SERVER_ADDRESS "ipct://127.0.0.1:5678"
#else
#define SSM_SERVER_ADDRESS "ipcp://SSM_0"
#endif

/** @brief SSM search interface name */
#define SSM_INTERFACE_NAME "SSM_INTERFACE"

/** @brief SSM client version */
#define SSM_CLIENT_VERSION (1U)

/** @brief Size of get ssm server handle message payload */
#define GET_SERVER_HANDLE_PAYLOAD_LEN  ((const uint16_t) 0)

/** @brief Defines how many seconds the client has to wait for the server Handle */
#define SSM_CLIENT_WAITING_FOR_SERVER_HANDLE_TIMEOUT        (5)

typedef uint8_t CLIENT_HANDLE_TYPE;

/* @brief Global SSM_CLIENT memory pool handle pointer */
extern MEMMAN_API_MemoryPoolHandle *gpSSM_CLIENT_MemoryPoolHandle;

/** @brief structure used to hold the component record created by SSM_API_ComponentRecord_Create
*/
typedef struct SSM_Client_Record
{

    SSM_API_ComponentRecord_Hdl SSM_CLI_ClientRecordHandle; /**< Client version of component record handle ( address of struct) */
    SSM_ComponentRecord_Hdl     SSM_CLI_SystemRecordHandle; /**< System component record handle */
    uint8_t*                    SSM_CLI_RecordNamePtr; /**< Pointer to storage location for name of component */
    uint8_t*                    SSM_CLI_IpcAddrPtr; /**< Pointer to storage location for IPC address of component */
    uint8_t*                    SSM_CLI_PrivateDataPtr; /**< Pointer to storage location ofprivate data assoc with component */
    uint16_t                    SSM_CLI_PrivateDataLength; /**< Length of Private Data */
    bool                        SSM_CLI_RecordNameChanged; /**< Set to TRUE the data field pointedat by SSM_CLI_RecordNamePtr has changed */
    bool                        SSM_CLI_IpcAddrChanged; /**< Set to TRUE if the data field pointed at by SSM_CLI_IpcAddrPtr has changed */
    bool                        SSM_CLI_PrivateDataChanged; /**< Set to TRUE if the data field pointed at by SSM_CLI_IpcAddrPtr has changed */
    bool                        SSM_CLI_IsSearchRecord; /**< Set to TRUE is the record being accessed is a search result record */
} SSM_CLI_PRIVATE_RECORD_STRUCT;

/** @brief structure used to hold the SSM Search node records
*/
typedef struct SSM_Client_SearchNodeRecord
{
    SSM_API_Search_Hdl              SSM_CLI_SearchHandle;    /**< Search result System Record Handle ( Address of search node structure )*/
    bool                            SSM_CLI_SearchAvailable; /**< Set to TRUE if the search results associated with the node have been returned by the server */
    uint16_t                        SSM_CLI_NumberSearchRecords; /**< Number of records returned by search */
    SSM_API_Search_ResultsCb        SSM_CLI_CallBackHandler; /**< Pointer to handler in the client that is called when the search results are returned */
    SSM_CLI_PRIVATE_RECORD_STRUCT * SSM_CLI_ResultsPtr;      /**< Pointer to the results for the search returned from the server */
} SSM_CLI_SEARCH_NODE_STRUCT;


/** @brief Size of SSM_SVR_NumberRecords
 *  MUST CHANGE if datatype of SSM_SVR_NumberRecords changes
 */
#define SSM_CLI_SEARCH_RESULT_LIST_NUMBER_RECORDS_LENGTH (sizeof(uint16_t))

/** @addtogroup SSM_Client
  * The following component interface belongs to group SSM_GROUP and is private to the SSM code
  *  @{
  */


/** @brief Lock client mutex - wait until unlocked if already locked
  *
  */
void SSM_CLIENT_LockMutex(void);


/** @brief Unlock client mutex
  *
  */
void SSM_CLIENT_UnlockMutex(void);

/**  @brief Opens the SSM CLIENT IPC interface
  *  @return returns SSM_STATUS_OK on success or a suitable error value on failure
  *
  *  Initializes and opens the SSM CLIENT IPC interface.  Keep track of the number
  *  of times this function and SSM_CLIENT_IPC_Close are called so that the IPC
  *  interface is not opened again if it is already open.
  */
SYSTEM_STATUS SSM_CLIENT_IPC_Open(void);

/**  @brief Closes the SSM CLIENT IPC interface
  *  @return returns SSM_STATUS_OK on success or a suitable error value on failure
  *
  *  Closes and terminates the SSM CLIENT IPC interface.  Keep track of the number
  *  of times this function and SSM_CLIENT_IPC_Open are called so that the IPC
  *  interface is only closed if calls to Open have been matched by calls to Close
  */
SYSTEM_STATUS SSM_CLIENT_IPC_Close(void);

/** @brief Send a message to a server interface
  * @param[in] message The incoming message
  * @param[in] messageLen The length of the incoming message
  * @param[in] msgId IPC message id
  * @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
  *
  */
SYSTEM_STATUS SSM_CLIENT_SendMessageToServer(uint8_t * message,
                                          uint16_t messageLen,
                                          IPC_MessageId msgId);

/** @brief Used to get next unique message ID used to identify messages sent over IPC
  * @return IPC Message ID to be used in IPC send
  */
IPC_MessageId SSM_CLIENT_GetIPCMsgId(void);

/** @brief Get search criteria handle in list
  * @param[in] handle Handle to look up in list
  * @return SSM_SEARCHCRITERIA_ELEMENT Pointer to search criteria element
  */
SSM_SEARCH_CRITERIA_STRUCT * SSM_CLIENT_GetSearchCriteriaByHandle(SSM_API_SearchCriteria_Hdl handle);

/** @brief This function processes search results coming back from the server
  * @param[in] pMessagePayload - pointer to the payload section of the message received
  * @param[in] messageLen - size of payload received
  * @return SSM_STATUS_OK or SSM_STATUS_TLV_DECODE_ERROR
  */
SYSTEM_STATUS SSM_CLIENT_ProcessServerSearchResultsMsg( uint8_t * pMessagePayload, uint16_t messageLen);

/** @brief PRIVATE FUNCTIONS
  */

/** @brief PrintComponentRecord
  * @param[in] componentRecordHdl handle of record to display
  * @return nothing
  */
void SSM_printComponentRecord(SSM_API_ComponentRecord_Hdl componentRecordHdl);

/** @}
  * End of SSM group belonging
  */

#ifdef SSM_COMPONENT_TEST
#define SSM_PRIVATE
#else
#define SSM_PRIVATE static
#endif

#endif /* SSM_SEARCHCLIENT_H */
