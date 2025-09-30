/*
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/** @cond INTERNAL_API */

#ifndef IPC_PROTOCOL_H_
#define IPC_PROTOCOL_H_

#define MSG_HDR_SIZE            8U   /*!< @brief Length of IPC message header */
#define MSG_HDR_ID_OFFSET       0U   /*!< @brief Offset of Message ID field in IPC message header */
#define MSG_HDR_LENGTH_OFFSET   4U   /*!< @brief Offset of Length field in IPC message header */

#define EST_REQ_HDR_SIZE                            14U  /*!< @brief Length of Establishment Request message header */
#define EST_REQ_HDR_CLIENT_ID_OFFSET                4U   /*!< @brief Offset of Client ID field in establishment request header */
#define EST_REQ_HDR_CLIENT_VERSION_OFFSET           8U   /*!< @brief Offset of Client Version field in establishment request header */
#define EST_REQ_HDR_INTERFACE_NAME_LENGTH_OFFSET    12U  /*!< @brief Offset of Interface Name Length field in establishment request header */

#define EST_CNF_SIZE                            16U  /*!< @brief Length of Establishment Confirmation message */
#define EST_CNF_COMPONENT_VERSION_OFFSET        4U   /*!< @brief Offset of Component Version field in establishment confirmation message */
#define EST_CNF_CLIENT_ID_OFFSET                8U   /*!< @brief Offset of Client ID field in establishment confirmation message */
#define EST_CNF_CONNECTION_HANDLE_OFFSET        12U  /*!< @brief Offset of Connection Handle field in establishement confirmation message */

#define TDN_REQ_SIZE                8U   /*!< @brief Length of Teardown Request Message */
#define TDN_REQ_ID_HANDLE_OFFSET    4U   /*!< @brief Offset of Client ID or Connection Handle field in Teardown Request Message */

#define FRAGMENT_SIZE           512U /*!< @brief Size of one message fragment including fragment header */
#define FRAGMENT_HDR_SIZE       4U   /*!< @brief Length of a message fragment header */

#define HANDLE_ESTABLISHMENT    0U   /*!< @brief Handle for connection establishment */
#define HANDLE_TEARDOWN         1U   /*!< @brief Handle for connection teardown */
#define HANDLE_TERMINTATE       2U   /*!< @brief Handle for connection termination */


#define IPC_URL_PROTOCOL_IPCT "ipct:"   /*!< @brief URL protocol name for TCP-based IPC */
#define IPC_URL_PROTOCOL_IPCP "ipcp:"   /*!< @brief URL protocol name for pipe-based IPC */

#define IPC_URL_PROTOCOL_DELIMITER  "//"    /*!< @brief Double forward slash for URL protocol delimiter */
#define FIFO_ID_LENGTH  8U   /*! <@brief Length of FIFO unique identifier string */

#define IPC_IPCP_INITIAL_URL_SECTION_LENGTH strlen(IPC_URL_PROTOCOL_IPCP IPC_URL_PROTOCOL_DELIMITER) /*! <@brief Length of initial section of IPCP URL> */

#endif
