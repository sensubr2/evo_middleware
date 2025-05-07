/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * provision_http.h
  * ============================
  *
  * @Author - Anto Pradiph
  * @Created date - 18-02-2021
  *
  * @brief This file contains the declarations for provision http module
  */

#ifndef PROV_MGR_HTTP_H
#define PROV_MGR_HTTP_H

#define INSRT_FILE_LINE __FILE__,(long)__LINE__ /* Added to avoid warning in debug */

#define HTTPS_REQUEST_OK                        (200)

#define HTTPS_BAD_REQUEST                       (400)
#define HTTPS_BAD_FORBIDDEN                     (403)
#define HTTPS_ERROR_NOT_FOUND                   (404)
#define HTTPS_ERROR_TIMEOUT                     (408)
#define HTTPS_INTERNAL_SERVER_ERROR             (500)
#define HTTPS_BAD_GATEWAY                       (502)
#define HTTPS_SERVICE_UNAVAILABLE               (503)
#define HTTPS_COULD_NOT_CONNECT                 (0)

#define HTTP_HEADER_LENGTH_MAX                  (256)
#define CONTENT_LEN_HEADER_STR_LEN_MAX          (50)

typedef enum _http_prov_req_type_                           /* Different type of HTTP Requests */
{
    HTTP_REQ_TYPE_GET_DRM = 1,
    HTTP_REQ_TYPE_REPORT_PROV_STATUS = 2,
}HTTP_PROV_REQ_TYPE;

typedef struct session_header_data_
{
    uint8_t* data;
    uint8_t* ca_cert_path;
    uint32_t size;
}SESSION_HEADER_DATA;
/**
 * @brief   Provision_HttpInit does the required htpp related initialization
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
            PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_HttpInit(void);

/**
 * @brief   provision_http_term does the required htpp related termination
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_HttpTerm(void);
/**
 * @brief   Provision_HttpSendReq forms the URL
 *          and send the data to provision server
 *
 * @param   data - data to be sent to the server
 * @param   buf_size - size of the buffer
 * @param   req_type - type of the prov request
 * @param   prov_handle - provision handle
 *
 * @return  provision_STATUS_SUCCESS  on Success & provision_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_HttpSendReq(uint8_t* data,
                                                ULONG buf_size,
                                                HTTP_PROV_REQ_TYPE req_type,
                                                PROVISION_HANDLE prov_handle);

#endif /*PROV_MGR_HTTP_H*/
