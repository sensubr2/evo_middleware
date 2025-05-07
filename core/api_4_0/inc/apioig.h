/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.0
*  Task/Module Name    :  API 4.0 Include
*  File Name           :  apioig.h
*  Author              :  Prathima K
*  Originated          :
*
*  Description         :  OIG API Interface
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:
******************************************************************************/
#ifndef _API_OIG_INCLUDE_H_
#define _API_OIG_INCLUDE_H_

/*! \file apioig.h
 * 
 * \brief    On Demand Information Generator(OIG)  API Interface.
 *
 */

/**************
 *  Typedefs      *
 **************/

/*! \ingroup apioig_typedefs 
 * @{
 */
/*!\brief Status of request done by On Demand Information Generator(OIG) server */
typedef enum oig_server_request_status
{
    OIG_SERVER_NOT_AVAILABLE,  /*!< server down*/
    OIG_BAD_REQUEST,  /*!< bad request */
    OIG_RESPONSE_OK,  /*!< request served by the server */
    OIG_RESPONSE_NOT_OK, /*!<  request not served by the server*/
    OIG_RECV_TIMEDOUT,         /*!< timeout in receiving response*/
    OIG_SOCKET_ERROR,             /*!< socket creation failure*/
    OIG_NO_BUFFER_SPACE,       /*!< insufficient memory*/
    OIG_NETWORK_CONNECTIVITY_LOST,/*!< connection of network getting lost*/
    OIG_SGW_ERROR, /*!< SGW error */
    OIG_SGW_CARD_STATUS_FAIL,    /* SGW Card Specific Errors*/
    OIG_SGW_CARD_IN_PROGRESS, /*!< SGW card is in progress */
    OIG_SGW_CARD_NOT_ENOUGH_BUFFER_SPACE, /*!< Insufficient buffer space for SGW card */
    OIG_SGW_CARD_AUTHENTICATION_FAILED, /*!< Authentication of SGW card failed */
    OIG_SGW_CARD_COMMUNICATION_TIMEOUT, /*!< Timeout of SGW card communication */
    OIG_SGW_CARD_DATA_INVALID, /*!< Invalid data for SGW card */
    OIG_SGW_CARD_NO_FREE_BUFFER, /*!< Unavailability of buffer for SGW card */
    OIG_SGW_CARD_INVALID_ID, /*!< Invalid ID */
    OIG_SGW_CARD_INVALID_CHALLENGE, /*!< Invalid challenge */
    OIG_SGW_CARD_BUFFER_OVERFLOW, /*!< Overflow of SGW buffer */
    OIG_SGW_CARD_SEND_OVERFLOW, /*!< Overflow during sending */
    OIG_SGW_CARD_SEND_FAILURE, /*!< Failure during sending*/
    OIG_NAME_RESOLUTION_FAILED,   /* DNS failed*/
    OIG_INTERNAL_ERROR, /*!< Failure due to internal pronlems */
    OIG_INSUFFICIENT_MEMORY /*!< Memory is not sufficient */
}OIG_SERVER_REQUEST_STATUS;

/*!\brief  Types of On Demand Information Generator(OIG) protocol */
typedef enum server_type
{
    TFTP = 1,
    OQTP
}OIG_PROTOCOL_TYPE;

/*!\brief struct giving On query Transfer Protocol (OQTP) server configuration */
typedef struct oqtp_server_config
{
    ULONG timeout;
    USHORT retries;
}OQTP_SERVER_CONFIG;

/*!\brief  struct giving Typical File Transfer Protocol(TFTP) server configuration   */
typedef struct tftp_server_config
{
        ULONG timeout;
        USHORT retries;
}TFTP_SERVER_CONFIG;

/*! \brief struct giving information regarding On Demand Information Generator(OIG) server  */
typedef  struct server_config_info
{
        UBYTE  *url;
        OIG_PROTOCOL_TYPE protocol_type;
        union
        {
            OQTP_SERVER_CONFIG  oqtp_config;
            TFTP_SERVER_CONFIG tftp_config;
        }server_info;

}OIG_SERVER_CONFIG_INFO;

/*!\brief Payload giving status of request made by On Demand Information Generator(OIG) server  */
typedef struct pl_oig_server_request_status
{
    UBYTE *response; /*!< Pointer giving the response for request */
    USHORT request_tag;       /*!< to identify the request */
    ULONG response_len;  /*!< actual length of the data received from the OIG server*/
    OIG_SERVER_REQUEST_STATUS  request_status;
}PL_OIG_SERVER_REQUEST_STATUS;
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup apioig_functions  
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIOigSendRequest 
 *
 ******************************************************************************/
/*!
 *  \brief              Sends On Demand Information Generator(OIG) request .This is an interface  
 *                        to make a query to get the information on-demand from OIG server. 
 *
 *  \param[in]      *request            Filename needed by the server to look into.
 *                                                for ex:  For VOD asset List, the request would be 
 *                                                            /VOD/AIGL/request
 *  \param[in]       request_len      Length of the query
 *  \param[in]      *response         Pointer to the buffer to be filled in.
 *                                               Note: Application should not release allocated Buffer
 *                                               until request status be received
 *  \param[in]      response_len     Length of the response buffer
 *  \param[out]    *request_id       Unique identifier to identify the request
 *  \param[in]      server              Should contain the Information about the server to be communicated. 
 *
 *  \return            STATUS
 *                        Ok                   Successful
 *                        INVALID_PARAMETER     If the parameter is invalid
 *    
 ******************************************************************************/
STATUS APIOigSendRequest (UBYTE *request, USHORT request_len,UBYTE  *response, ULONG response_len,
                                USHORT *request_id, OIG_SERVER_CONFIG_INFO *server);

/****************************************************************************
 *
 *  Function Name : APICancelOigRequest
 *
 ******************************************************************************/
/*!
 *  \brief           cancels the On Demand Information Generator(OIG) request.This is an interface 
 *                     to request core to cancel the query being made by the application.
 *
 *  \param[in]     request_id       Unique identifier to identify the request being made
 *
 *  \return           STATUS          Should not be zero
 *    
 ******************************************************************************/
STATUS APICancelOigRequest(USHORT request_id);
/*! @} */

#endif

