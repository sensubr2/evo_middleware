/*
Copyright (c) NDS Limited 2008

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef H_SGW_API
#define H_SGW_API

/**************************************************************************//** 
@file sgw_api.h
@brief Secure Gateway Module API
@addtogroup SGW_API_COMPONENT
* This is an external API for using the SGW Module functions.\n
*
* \n author: Grumbach Mikael
* \n date: 01/08/2008
* \n version: 1.0.0 Draft A
* \n file: sgw_api.h
*
* Read document VERN3-API-1012-N3: Secure Gateway Module: Design and API for reference.\n
* @{
******************************************************************************/

/*******************************************************************
*   Statuses definitions.
********************************************************************/
#define SGW_STATUS_OK               0
#define SGW_STATUS_FAIL             1
#define SGW_IN_PROGRESS             2
#define SGW_NOT_ENOUGH_BUFFER_SPACE 3
#define SGW_AUTHENTICATION_FAILED   4
#define SGW_COMMUNICATION_TIMEOUT   5
#define	SGW_DATA_INVALID            6
#define SGW_NO_FREE_BUFFER          7
#define SGW_INVALID_ID              8
#define SGW_INVALID_CHALLENGE       9
#define SGW_BUFFER_OVERFLOW         10
#define SGW_SEND_OVERFLOW           11
#define SGW_SEND_FAILURE            12

/***********************/
/* Static Declarations */
/***********************/

/* descriptor tags */
enum {SGW_HEADER_TAG, 
      SGW_HEADER_HANDLE_TAG, 
      SGW_DATA_TAG, 
      SGW_DATA_HANDLE_TAG, 
      SGW_SESSION_HANDLE_TAG,
      SGW_TIMEOUT_TAG, 
      SGW_SEND_METHOD_TAG,
      SGW_MEDIUM_TAG,
      SGW_PROTOCOL_TAG,
      SGW_PRIVATE_DATA_TAG,
      SGW_LOGIN_TYPE_TAG,
      SGW_LOGIN_PROVIDER_NAME_TAG,
      SGW_REUSE_AUTH_HEADER_TAG,
      SGW_APP_ID_DESCRIPTOR_TAG
};

#define STRING_FAIL_401             "HTTP/1.1 401"
#define STRING_FAIL_407             "HTTP/1.1 407"
#define STRING_FAIL_500             "HTTP/1.1 500"
#define STRING_OK_200               "HTTP/1.1 200"
#define STRING_CONTINUE_100         "HTTP/1.1 100"
#define STRING_REALM                "realm=\""
#define STRING_NONCE                "nonce=\""
#define STRING_OPAQUE               "opaque=\""
#define STRING_COOKIE               "Set-Cookie: "
#define STRING_CONTENT_LENGTH       "Content-Length: "
#define STRING_HEADER_TERMINATION   "\r\n\r\n"

#define STRING_AUTHENTICATION_FIELD "authorization"
#define STRING_COOKIE_FIELD         "Cookie"

/*******************************************************************
*	Constants definitions.
********************************************************************/
#define SGW_MAX_DESCRIPTOR_BUFFER_LENGTH    1024
#define SGW_DESCRIPTOR_HANDLE_LENGTH        14
#define SGW_MAX_URL_LENGTH                  256
#define SGW_MAX_COOKIE_LENGTH               512
#define SGW_MAX_BUFFER_LENGTH               5000
#define SGW_AUTH_DATA_LENGTH                100
#define SGW_NONCE_LENGTH                    32
#define SGW_OPAQUE_LENGTH                   1
#define SGW_MAX_INFO_LENGTH                 400
#define SGW_MAX_PRIVATE_LENGTH              300

/* protocol types */
enum {SGW_HTTP, SGW_RTSP, SGW_TCP, SGW_UDP};
/* medium types */
enum {TCP, UDP, N3T002, HTTP_STACK};

/*******************************************************************
*   Function: Callback function
*   Called By: Verifier
*   Description: This function will be called when the authentication
*                process is complete.
*   In parameter:
*       status:
*           STATUS_OK - authentication successful
*           AUTHENTICATION_FAILED - authentication failed
*           COMMUNICATION_TIMEOUT - communication timeout
*       connection handle:
*           handle of the data in the http layer when using the medium HTTP_STACK
*
********************************************************************/
typedef void (*callback_func) (NDS_ULONG response_ID, NDS_ULONG status, NDS_ULONG connection_handle);

/*******************************************************************
*   Function: NDS_SGW_SendReceive
*   Called By: Client
*   Description:This function will be called by the client to send a request to the final server 
*               through the Secure Gateway Server. After the request from the client was sent, 
*               this function will also receive the response from the server (host or secure gateway). 
*               If the secure gateway required authentication, the function will re-send the request 
*               with the authentication parameters. The response from the host is saved in an internal 
*               buffer that can be read using the NDS_SGW_ReadBuffer function.
*
*   In Parameter:
*       URL:            This parameter contains the address of the final server as a string. 
*       info_descriptor:This descriptor contains all the relevant additional information such as protocol and medium.
*       info_descriptor_length:	Length of info_descriptor.
*       connection_ID:  In case of TCP/UDP medium type, connection_ID is the socket. 
*                       In the N3T002/HTTP_STACK the connection_ID is the connection handle.
*       data_descriptor:This descriptor contains all the relevant data to be sent.
*       data_descriptor_length:	Length of data_descriptor.
*       func_ptr:       This parameter contains a pointer to the callback function to be used.
*
*   Out Parameter:
*       response_ID:    ID of the buffer to be accessed with the NDS_SGW_ReadBuffer function.
*       req_handle:     In case of using HTTP_STACK it contains the handle of the request in order to allow the client
*                       to read the response directly from the HTTP stack.
*
*   Return Values:
*       STATUS_OK:              Authentication OK
*       IN_PROGRESS:            When using the function as non_blocking
*       NO_FREE_BUFFER:         no more free buffer to preform the request
*       AUTHENTICATION_FAILED:  Authentication failed
*       COMMUNICATION_TIMEOUT:  timeout when trying to reach the server
*       DATA_INVALID:           Invalid data in the request
*       INVALID_CHALLENGE:      No valid challenge was received from the SGW server
*       BUFFER_OVERFLOW:        Internal sending buffer overflow
*       SEND_OVERFLOW:          Third party sending buffer overflow
*       SEND_FAILURE:           Fails sending the request
*
********************************************************************/
NDS_STATUS NDS_SGW_SendReceive(char      *URL, 
                               NDS_UBYTE *info_descriptor, 
                               NDS_ULONG info_descriptor_length, 
                               NDS_ULONG *connection_handle,
                               NDS_UBYTE *data_descriptor, 
                               NDS_ULONG data_descriptor_length,	
                               callback_func cb_func, 
                               NDS_ULONG *response_ID);

/*******************************************************************
*   Function: NDS_SGW_ReadBuffer
*   Called By: Client
*   Description:    This function allows the client to retrieve the response that was sent 
*                   by the final server during the NDS_SGW_SendReceive function according to the ID.
*   In Parameter:
*       ID:         ID of the buffer to be accessed. This ID was provided by the NDS_SGW_SendReceive 
*                   function as an out parameter.
*       Length:     Maximum length of the buffer
*
*   Out Parameter:
*   Length: length of the data that is in the buffer.
*   Buffer: buffer that will contain the data itself.
*
*   Return Values:
*       STATUS_OK: if the buffer was written correctly.
*       INVALID_ID: if the ID was not found
*       NOT_ENOUGH_BUFFER_SPACE: the provided buffer was too small.
*
********************************************************************/
NDS_STATUS NDS_SGW_ReadBuffer(NDS_ULONG ID,
                              NDS_ULONG *length,
                              NDS_UBYTE *buffer);

/*******************************************************************
*   Function: NDS_SGW_BuildDataDescriptor
*   Called By: Client
*   Description:    This function is a utility function that helps the client to build correctly 
*                   the data descriptor buffer to be passed to the SGW module
*   In Parameter:
*       buffer:         pointer to the data to be added into the descriptor
*       buffer_length:  length of the buffer
*       buffer_tag:     descriptor tag to be added with the above buffer
*
*   Out Parameter:
*       data_descriptor:        buffer of the data descriptor
*       data_descriptor_length: buffer length of data descriptor
*
*   Return Values:
*       STATUS_OK:  if the buffer was written correctly.
*       STATUS_FAIL:    otherwise
*
********************************************************************/
NDS_STATUS NDS_SGW_BuildDataDescriptor(NDS_UBYTE *buffer,
                                       NDS_ULONG buffer_length,
                                       NDS_ULONG buffer_tag,
                                       NDS_UBYTE *data_descriptor,
                                       NDS_ULONG *data_descriptor_length,
                                       NDS_ULONG total_length);


/*******************************************************************
*   Function: NDS_SGW_GetAuthHeaders
*   Called By: Client
*   Return Values:
*       STATUS_OK:  if url was found in the table.
*       STATUS_FAIL:    otherwise
*
********************************************************************/
NDS_STATUS NDS_SGW_GetAuthHeaders(NDS_UBYTE         *url,
                                  NDS_UBYTE         **auth_headers,
                                  NDS_ULONG         *auth_header_lengths,
                                  NDS_ULONG         *number_of_auth_headers,
                                  NDS_UBYTE         *hdr_name);

/** @}
*/ 
/* End of SGW_API_COMPONENT group belonging */
#endif
