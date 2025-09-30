/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : CORE
*  Task/Module Name     : RAL
*  File Name            : ref_client_api.h
*  Author               : Logeshkumar D
*  Originated           : 07/02/2017
*
*  Description          : 
*
******************************************************************************/

#ifndef _REF_CLIENT_API_H_
#define _REF_CLIENT_API_H_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/***************/
/* Definitions */
/***************/

extern SYSTEMUTIL_THR_Mutex_t       refInitMutex;
extern SYSTEMUTIL_THR_Mutex_t       refMonitorErrMutex ;
extern DIAG_LOG_uiSegmentId_t       refDiagSegId;

#define REF_API_INVALID_HANDLE   0xFFFFFFFFU /*!< @brief invalid handle */

#define REF_IF_ID  (1U)                /*!< @brief REF Interface Id. */

/* SYSTEM_STATUS return values.
 * These are returned by the functions specified in this document.
 */
#define REF_API_STATUS_OK                           (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_NONE,     0U))      /*!< @brief Success status for REF  */
#define REF_API_STATUS_INVALID_PARAMETER            (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   1U))      /*!< @brief Invalid parameter */
#define REF_API_STATUS_NOT_SUPPORTED                (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   2U))      /*!< @brief Requested feature is not supported */
#define REF_API_STATUS_TIMEOUT                      (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   3U))      /*!< @brief A timeout occurs during the call */
#define REF_API_STATUS_FAILED                       (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   4U))      /*!< @brief No mathcing element is found */
#define REF_API_STATUS_PARTIAL                      (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_NONE,     5U))      /*!< @brief Returned in case of partial retrieval of response */
#define REF_API_STATUS_MEMORY_UNAVAILABLE           (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   6U))      /*!< @brief Returned in case of partial retrieval of response */
#define REF_API_STATUS_REQUEST_IN_PROGRESS          (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_NONE,     7U))      /*!< @brief Returned when a request is already in progress for the same request handle */
#define REF_API_STATUS_PARSER_ERROR                 (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   8U))      /*!< @brief Returned in case of JSON PARSING Error */
#define REF_API_STATUS_HTTP_COMM_ERROR              (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,   9U))      /*!< @brief Returned when error occured during HTTP communication or internal error in HTTP */
#define REF_API_STATUS_SERVER_ERROR                 (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_SEVERE,  10U))      /*!< @brief Returned in case REF server throws an error while serving the request */
#define REF_API_STATUS_UNAVAILABLE                  (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_NONE,    11U))      /*!< @brief Returned when a REF-C is configured as  unavailabe  */
#define REF_API_STATUS_ALREADY_EXIST                (SYSTEM_MAKE_COMPONENT_STATUS(REF_COMP_ID, REF_IF_ID, SEVERITY_NONE,    12U))      /*!< @brief Returned when a requested property is already been created for the same request handle,Presently internal to REF not exposed to clients yet.*/


/**  @brief Handles used in REF interfaces
*/

typedef uint32_t REF_API_Client_Handle;                 /*!< @brief client register handle */
typedef uint32_t REF_ClientRegister_Handle;             /*!< @brief client register handle */
typedef uint32_t REF_API_Object_Handle;                 /*!< @brief Handle for a REF Object */
typedef uint32_t REF_API_UserTag;                       /*!< @brief Identifier to match aysnchronous reponses with their requests */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t REF_API_Request_Handle;                /*!< @brief Handle of a request */
#else
typedef uint32_t REF_API_Request_Handle;                /*!< @brief Handle of a request */
#endif
/*
*******************************************************************************************
*******************************************************************************************
*/

/**  @brief type of REF Client Request/Response Type
*/
typedef enum
{
    REF_API_RETRIEVAL_TYPE_UNDEF = 0,                               /*!< @brief Undefined value */
    REF_API_RETRIEVAL_TYPE_SERVICE_LIST,                            /*!< @brief Service-list request/response type */
    REF_API_RETRIEVAL_TYPE_LAST                                     /*!< @brief Last value */
}REF_API_Retrieval_Type_t;

/** @brief Media type enum
*/
typedef enum
{
    REF_API_MEDIA_TYPE_UNDEF = -1,         /*!< @brief Undefined value */
    REF_API_MEDIA_TYPE_REGULAR,             /*!< @brief color image type */
    REF_API_MEDIA_TYPE_INVERTED,            /*!< @brief grayscale image type */
    REF_API_MEDIA_TYPE_LAST                /*!< @brief Last value */
}REF_API_Media_Type_t;

/**  @brief Media Resource fields
*/
typedef struct
{
    REF_API_Media_Type_t   mediaType;      /*!< @brief Media classification type */
    SYSTEMSTRING_Handle    mediaUrl;       /*!< @brief Media url. */
    SYSTEMSTRING_Handle    mimeType;       /*!< @brief Media mime type. */
    uint32_t               height;         /*!< @brief Media channel logo height */
    uint32_t               width;          /*!< @brief Media channel logo width */
}REF_API_Media_t;

/**  @brief List of Media Resource fields
*/
typedef struct
{
    uint32_t         num_of_media;    /*!< @brief Number of media */
    REF_API_Media_t *media;          /*!< @brief media pointer */
}REF_API_Media_List_t;

/***********************************************
************* REF Client API Error**********
************************************************/

/**  @brief REF Error Ids
*/
typedef enum
{
    REF_API_ERROR_ID_UNDEF     = -1,               /*!< @brief Undefined value */
    REF_API_ERROR_ID_GENERAL,                      /*!< @brief Indicates an unknown and unrecoverable error occurred */
    REF_API_ERROR_ID_BAD_REQUEST,                  /*!< @brief Indicates the request contained incorrect or missing mandatory parameters. */
    REF_API_ERROR_ID_DATA_COMMS_ERROR,             /*!< @brief Indicates an error occurred when REF tried to communicate with external systems. */
    REF_API_ERROR_ID_DATA_UNAVAILABLE,             /*!< @brief Indicates the request was for an unknown resource. */
    REF_API_ERROR_ID_SERVER_TOO_BUSY,              /*!< @brief Indicates Server too busy */
    REF_API_ERROR_ID_LAST                          /*!< @brief Last value */
}REF_API_Error_Id_t;


/**  @brief REF Error Response fields
*/
typedef struct
{
    REF_API_Error_Id_t         errorId;                /*!< @brief Error Id */
    uint32_t                    num_of_description;     /*!< @brief Number of error descriptions */
    SYSTEMSTRING_Handle         *description;           /*!< @brief array of error Descriptions*/
}REF_API_Error_Response_t;

/**  @brief Service info structure
*/
typedef struct ref_api_service_t
{
    SYSTEMSTRING_Handle               id;                      /*!< @brief REF service-id */
    SYSTEMSTRING_Handle               name;                    /*!< @brief Service name */
    uint32_t                          logicalChannelNumber;    /*!< @brief EPG channel number */
    REF_API_Media_List_t              mediaList;               /*!< @brief Service presentation media */
}REF_API_Service_t;

/**  @brief serviceList response fields
*/
typedef struct
{
    uint32_t           numServices;    /*!< @brief Number of services returned in response */
    REF_API_Service_t *services;      /*!< @brief Individual service information structure */
}REF_API_Service_List_Response_t;

/**  @brief REF Client Response structure
            error_response member alone will be valid in case of SYSTEM_STATUS is REF_API_STATUS_FAILED
            In case of SYTEM_STATUS is REF_API_STATUS_OK error_response will be invalid
            In case of SYTEM_STATUS is REF_API_STATUS_PARTIAL Both error response and the actual response are valid
*/
typedef struct
{
    uint32_t                                            total;                              /*!< @brief Total number fulfilling the requests */
    REF_API_Retrieval_Type_t                           responseType;                       /*!< @brief Type of response */
    REF_API_Error_Response_t                           error_response;                     /*!< @brief This is valid only when SYSTEM_STATUS returned in the response callback is REF_API_STATUS_FAILED or REF_API_STATUS_PARTIAL */
    union
    {
        REF_API_Service_List_Response_t                service_list_response;              /*!< @brief Service-list response */
    }response_tag;                                                                          /*!< @brief This is the unique instnace of the this union, which can give access to above members */
}REF_API_Response_t;

/*!
 * @brief
 REF Client's response structure
 */
typedef struct
{
    REF_API_Request_Handle     request_handle;       /*!< @brief Request handle - Unique identifier to track the request */
    REF_API_Object_Handle      response_handle;      /*!< @brief * Response handle - Unique identifier to track the response.
                                                                            * Response handle is the list handle for the top level objects of the request type (eg., Content, Classification, Offer, etc.,) */
    REF_API_Retrieval_Type_t   responseType;         /*!< @brief type of REF Client Response Type */
    REF_API_UserTag            user_tag;             /*!< @brief Client user tag */
    SYSTEM_STATUS               status;               /*!< @brief
                                                              status of the response
                                                              *  REF_API_STATUS_OK                     If response reteieval is successful
                                                              *  REF_API_STATUS_PARTIAL                If retrieval is partial, REF server returns a top level error with partial response
                                                              *  REF_API_STATUS_TIMEOUT                If HTTP response times out
                                                              *  REF_API_STATUS_FAILED                 If response retrieval fails
                                                              *  REF_API_STATUS_INVALID_PARAMETER      If response retrieval fails due to bad requests
                                                              *  REF_API_STATUS_MEMORY_UNAVAILABLE     If response retrieval fails due to memory unavailability
                                                              */

    uint32_t                    total;                 /*!< @brief Total number fulfilling the requests in the server side - apart from the 'count' requested for */
    REF_API_Error_Response_t   *error_response;       /*!< @brief This is valid only when SYSTEM_STATUS returned in the response callback is REF_API_STATUS_FAILED or REF_API_STATUS_PARTIAL */
    union
    {
        REF_API_Service_List_Response_t                service_list_response;              /*!< @brief Service-list response */
    }response_tag;                                                                          /*!< @brief This is the unique instnace of the this union, which can give access to above members */
}REF_API_Notify_Response_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which REF client calls to indicate that the REF response is now available for retrieval by client
 *
 * @param[out]
 *  response - A pointer to the response structure
 *  REF Client library shall allocate & construct the structure as per the response.
 *  REF's client should copy the structure in its own memory based upon the response type.
 *  After the callback returns REF client library may deallocate the resources
 */
typedef void(*REF_API_ResponseListenerCb)(REF_API_Notify_Response_t *response);
/** @endcond */

typedef struct
{
    REF_API_Retrieval_Type_t             reqId;                       /*!< @brief As per spec: what sort of request: maps to the field set in the outgoing request from STB */
    char                                 *query;
    uint8_t                               *prop_set_id;                /*!< @brief Null-terminated string: In case Client already knows the property set ID - NULL for invalid */
    REF_API_UserTag                      user_tag;                    /*!< @brief Client user tag */
    REF_API_ResponseListenerCb           callback;                    /*!< @brief Callback to invoke when the request is complete OR response is received */
}REF_API_Request_Config_Params_t;

/**  @brief REF Service-list API request fields
 *   @Note: It is the responsbility of client/application to destroy the SYSTEM-STRING
 *   handles passed in the REF service-list request API.
*/
typedef struct
{
    SYSTEMLANG_ISO639                    lang;                       /*!< @brief ISO639, 3letter language code */
    uint32_t                             skipIndex;                  /*!< @brief Number of services to skip from given locator */
    uint32_t                             count;                      /*!< @brief Number of services to return */
    uint32_t                             numofServices;              /*!< @brief Number of service Ids in below list */
    SYSTEMSTRING_Handle                  *serviceIdList;             /*!< @brief List of REF Service Id's */
    SYSTEMSTRING_Handle                  resultLocator;              /*!< @brief Marker from which the results will be returned */
}REF_API_Service_Request_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which REF client library exposes to the client to facilitate the retrieval of REF response
 *  from the REF server asynchronously
 *
 * @param[in]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @param[in]
 *  status Response retrieval status
 *
 *  REF_API_STATUS_OK                     If response reteieval is successful
 *  REF_API_STATUS_PARTIAL                If retrieval is partial, REF server returns a top level error with partial response
 *  REF_API_STATUS_TIMEOUT                If HTTP response times out
 *  REF_API_STATUS_FAILED                 If response retrieval fails
 *  REF_API_STATUS_INVALID_PARAMETER      If response retrieval fails due to bad requests
 * @param[out]
 *  response A pointer to the response structure
 *  REF Client library shall allocate & construct the structure as per the response.
 *  REF's client should copy the structure in its own memory based upon the response type.
 *  After the callback returns REF client library shall deallocate the resources
 * @pre     REF_API_Init() & REF_RegisterClientComponent  must have been called before.
 */
typedef void(*REF_API_RetrievalListenerCb)(REF_API_Request_Handle request_handle,
                                            REF_API_UserTag        user_tag,
                                            SYSTEM_STATUS           status,
                                            REF_API_Response_t     *response);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize REF Client library
 *  This should be called before any call the REF client is made.
 *
 * @retval  REF_API_STATUS_OK   REF_API_Init() is successful
 * @retval  REF_API_STATUS_FAILED   REF_API_Init() failed
 */

SYSTEM_STATUS REF_API_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate REF Client library
 *
 * @retval  REF_API_STATUS_OK   REF_API_Terminate() is successful
 * @retval  REF_API_STATUS_FAILED   REF_API_Terminate() failed
 */

SYSTEM_STATUS REF_API_Terminate(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is Registration of Client with  REF client library. Before making any REF request client must register.
 *  And the registered handle should be passed to all the REF request.
 *
 * @param[in]
 * component_name Name of the component: only used for debugging purposes
 *
 * @param[out]
 * client_handle The registered Client handle will be returned from REF as output parameter
 *
 *
 * @retval REF_API_STATUS_OK     if REF_API_Register_Client() is successful.
 * @retval REF_API_STATUS_FAILED if REF_API_Register_Client() is Failed  */


SYSTEM_STATUS REF_API_Register_Client(char *component_name,
                                       REF_API_Client_Handle *client_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is DeRegisteration of Client with  REF client library.
 *  This will eventually release all the resources associated to the
 *    request_handle, response_handle, propCollectionHandle
 *    - for the client.
 *
 * @param[in]
 *  clientHandle The registered Client handle will be passed as Input Parameter.
 *
 *  @retval REF_API_STATUS_OK     if REF_API_UnRegisterClient is successful.
 *  @retval REF_API_STATUS_FAILED if REF_API_UnRegisterClient is Failed

 */

SYSTEM_STATUS REF_API_UnRegister_Client(REF_API_Client_Handle clientHandle);

/** @cond PUBLIC_API */
/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with REF
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the REF request further
 *
 *
 *
 * @retval REF_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval REF_API_STATUS_UNAVAILABLE -    if REF is unavailable/disabled.
 * @retval REF_API_STATUS_FAILED - if Creating the request handle is failed. */

SYSTEM_STATUS REF_API_Create_RequestHandle( REF_API_Client_Handle client_handle, REF_API_Request_Handle *request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the request by providing PropCollectionHandle and/or Property Set ID.
 * and Other Params eg., RetrievalType, Callback.
 *
 * 1) This API can be called multiple times for a single request - if caller wants to reuse the same request_handle.
 * 2) To update the config params, caller can query the params set for this request_handle using REF_API_Retrieve_Request_Params()
 *   and update only the params whatever caller wanted using this same API.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with REF
 * @param[in]
 * configPropName - currently possible value is REF_API_REQUEST_CONFIG_PARAMS.
 * @param[in]
 * configPropValue - Reference to the structure of REF_API_Request_Config_Params_t
 *
 *
 * @retval REF_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval REF_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS REF_API_Configure_Request(REF_API_Request_Handle request_handle,
                                         void *configPropValue);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) REF-C takes all the properties associated in the REF_API_Request_Configure()
 * 2) REF-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for REF Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to REF Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with REF
 *
 *
 * @retval REF_API_STATUS_OK - if request is performed successfully.
 * @retval REF_API_STATUS_FAILED - if request is failed, because if parameters are not good or if REF is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval REF_API_STATUS_UNAVAILABLE - if REF is unavailable/disabled.
 * @retval REF_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */
SYSTEM_STATUS REF_API_Perform_Request(REF_API_Request_Handle request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in REF.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from REF.
 *   ii) If Caller destroys the request - before he receives callback, then REF will cancel & destroy - both the request and response.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with REF
 *
 *
 * @retval REF_API_STATUS_OK - if request is destroyed successfully.
 * @retval REF_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS REF_API_Destroy_Request(REF_API_Request_Handle request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy Response associated to the REF Client's response handle given to the caller
 *
 * 1) Destroying the response will clean up the response alone. It does not impact anything related to the request.
 * 2) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from REF.
 *   ii) If caller destroys the request - before he receives callback, then REF will cancel & destroy - both the request and response.
 *
 * @param[in]
 * client_handle - Client's Handle registered with REF
 *
 * @param[in]
 * response_handle - Handle to the response given to the caller in the REF_API_ResponseListenerCb()
 *
 * @retval  REF_API_STATUS_OK   REF_API_Destroy_Response() is successful
 * @retval  REF_API_STATUS_FAILED   REF_API_Destroy_Response() failed
 */
SYSTEM_STATUS REF_API_Destroy_Response(REF_API_Client_Handle client_handle, REF_API_Object_Handle response_handle);
/** @endcond */

#ifdef __cplusplus
}
#endif
/* @} */

#endif /* _REF_CLIENT_API_H_ */
