#ifndef CSDSC_H
#define CSDSC_H

/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#if 0
#ifndef CSDSC_COMP_ID
#define CSDSC_COMP_ID  104
#endif /* !CSDSC_COMP_ID */

/* SYSTEM_STATUS return values.
 * These are returned by the functions specified in this document.
 */
#define CSDSC_STATUS_MACRO(VALUE, SEVERITY) \
(SYSTEM_MAKE_COMPONENT_STATUS(CSDSC_COMP_ID, 0, SEVERITY, VALUE)) /*!< @brief MACRO to generate return status for VWS  */


#define CSDSC_STATUS_OK                \
(CSDSC_STATUS_MACRO(0, SEVERITY_NONE)) /*!< @brief Success status for CSDSC  */

#define CSDSC_STATUS_INVALID_PARAMETER \
(CSDSC_STATUS_MACRO(1, SEVERITY_SEVERE)) /*!< @brief Invalid parameter */

#define CSDSC_STATUS_ERROR             \
(CSDSC_STATUS_MACRO(2, SEVERITY_SEVERE)) /*!< @brief Requested feature generated an internal error */
#endif /* These are the status values to be used later */

/* CSDSC status mapped to VWS Status */
#define CSDSC_STATUS_OK                     VWS_STATUS_OK
#define CSDSC_STATUS_INVALID_PARAMETER      VWS_STATUS_INVALID_PARAMETER
#define CSDSC_STATUS_ERROR                  VWS_STATUS_ERROR
#define CSDSC_STATUS_NOT_IMPLEMENTED        VWS_STATUS_NOT_IMPLEMENTED

/* CSDSC memory function mapped to VWS memory functions */
#define CSDSC_alloc VWS_alloc 
#define CSDSC_free VWS_free 

#define CSDS_STATIC static

/* CSDS Maximum URL Length */
#define CSDS_MAX_URL_LENGTH                             (512)

/* CSDS Maximum service json data size.*/
#define CSDS_SERVICE_JSON_DATA_MAX                      (1024)

/** @brief Server type */
typedef enum
{
   CSDSC_SERVICE_TYPE_SESSION_GUARD      = 0x00,
   CSDSC_SERVICE_TYPE_SECURE_GATEWAY      = 0x01,
   CSDSC_SERVICE_TYPE_LB_SECURE_GATEWAY   = 0x02,
   CSDSC_SERVICE_TYPE_XMPP                = 0x03,
   CSDSC_SERVICE_TYPE_WAITING_ROOM        = 0x04,
   CSDSC_SERVICE_TYPE_CLOUD_LOGGING       = 0x05,
   CSDSC_SERVICE_TYPE_MAX                 = 0x06,
   CSDSC_SERVICE_TYPE_INVALID             = 0xFF
} CSDSC_SERVICE_TYPE;

typedef struct _csds_service_details{
    char            service_url[CSDS_MAX_URL_LENGTH];
    uint16_t        url_size;
    uint32_t        request_timeout;
    uint32_t        holddown_time;
    uint32_t        offline_max_backoff_time;
    /* Maximum number of waiting room status check attempts, after max retry,
    CP Recovery query (ctap/about) shall be tried to exit waiting room */
    uint32_t        max_wrm_retry_count;
}CSDS_SERVICE_DETAILS;

/* To pass complete json data of a service end point.*/
typedef struct _csds_service_json_data{
    char            *service_json_data;
    size_t         service_json_data_size;
}CSDS_SERVICE_JSON_DATA;

typedef SYSTEM_STATUS (*SERVICE_URL_CB)(CSDSC_SERVICE_TYPE service_type,CSDS_SERVICE_DETAILS *service_details);
typedef SYSTEM_STATUS (*SERVICE_JSON_CB_EX)(CSDSC_SERVICE_TYPE service_type, CSDS_SERVICE_JSON_DATA *service_json_data);


/** -------------------------------------------------------------------------------- **/
/**  @brief Initialises all components related to the Cloud Service Discovery Client.
     This function must be called once only during initialisation.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during Cloud Service Discovery Client initialisation.
*/
SYSTEM_STATUS CSDSC_Init(void);

/** -------------------------------------------------------------------------------- **/
/**  @brief terminates all components related to the AnyTime Guide.
     This function must be called when terminating the component.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during AnyTime Guide end phase.
*/
SYSTEM_STATUS CSDSC_Term(void);

/** -------------------------------------------------------------------------------- **/
/** @brief Handles the Return Path status callback from SG Task
    @param[in] event
    @param[in] payload
    @param[in] payload_size
    @retval VWS_STATUS_OK if the call is successful.
    @retval VWS_STATUS_ERROR if an error is occurred.
 */
SYSTEM_STATUS CSDSC_HandleReturnPathStatus(void * payload, uint8_t payload_size);

/** -------------------------------------------------------------------------------- **/
/** @brief Handles the HTTP write response callback from SG Task
    @param[in] payload
    @param[in] payload_size
    @retval VWS_STATUS_OK if the call is successful.
    @retval VWS_STATUS_ERROR if an error is occurred.
 */
SYSTEM_STATUS CSDSC_HandleHttpResponse(void * payload, uint8_t payload_size);

/** -------------------------------------------------------------------------------- **/
/** @brief Handles the HTTP Download Complete callback from SG Task
    @param[in] payload_buffer
    @param[in] payload_size
    @retval VWS_STATUS_OK if the call is successful.
    @retval VWS_STATUS_ERROR if an error is occurred.
 */
SYSTEM_STATUS CSDSC_HandleDownloadComplete(void *payload_buffer, uint8_t payload_size);

/** -------------------------------------------------------------------------------- **/
/** @brief Handles the CSDS timer retry callback from SG Task
    @retval VWS_STATUS_OK if the call is successful.
    @retval VWS_STATUS_ERROR if an error is occurred.
 */
SYSTEM_STATUS CSDSC_HandleRetryTimerExpiry(void);

/** -------------------------------------------------------------------------------- **/
/** @brief CSDSC_Get_Url
 *  @param[out] 
 *  @param[out] 
 *  @param[in] 
 *  @retval : STATUS_OK if success
 */
SYSTEM_STATUS CSDSC_Get_Url(CSDSC_SERVICE_TYPE service_type,CSDS_SERVICE_DETAILS *server_details);

/** -------------------------------------------------------------------------------- **/
/** @brief CSDSC_RegisterUrl_Callback for URL
    @param[in] service_type
    @param[in] server_url_cb_func
    @param[out] cb_handle
    @retval OK if the callback registration is successful
    @retval NOT_OK if an error is occurred while registring
 */
SYSTEM_STATUS CSDSC_RegisterUrl_Callback(CSDSC_SERVICE_TYPE service_type, SERVICE_URL_CB service_url_cb_func, uint32_t *cb_handle);

/** -------------------------------------------------------------------------------- **/
/** @brief CSDSC_RegisterUrl_Callback_Ex to get complete service data in json.
    @param[in] service_type
    @param[in] service_json_cb_ex_func
    @param[out] cb_handle
    @retval OK if the callback registration is successful
    @retval NOT_OK if an error is occurred while registring
 */
SYSTEM_STATUS CSDSC_RegisterUrl_Callback_Ex(CSDSC_SERVICE_TYPE service_type, SERVICE_JSON_CB_EX service_json_cb_ex_func, uint32_t *cb_handle);

/** -------------------------------------------------------------------------------- **/
/** @brief Handles the Registration of callback for csds clients.
    @param[in] payload_buffer
    @param[in] payload_size
    @retval VWS_STATUS_OK if the call is successful.
    @retval VWS_STATUS_ERROR if an error is occurred.
 */
SYSTEM_STATUS CSDSC_HandleRegister_Callback(void *payload_buffer, uint32_t payload_size);

SYSTEM_STATUS CSDSC_Get_Url_WithContext(CSDSC_SERVICE_TYPE service_type, char *service_url, uint16_t url_size, uint32_t context);

SYSTEM_STATUS CSDSC_Set_Response(uint32_t context, uint32_t response);

#endif   /* CSDSC_H */

