/*******************************************************************************
*  Copyright (c) NDS Limited 2009-2011
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MHSI
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apimhsi_service_ext.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         the data structures and API functions related to
*                         service and its related information in param bag based
*                         approach for MHSI.
*
*******************************************************************************/
#ifndef __INC_API_MHSI_SERVICE_EXT__
#define __INC_API_MHSI_SERVICE_EXT__

#include "apimhsi_service.h"
#include "apimhsi_common_ext.h"

/*! @file apimhsi.h
 *  @brief  API header file for MHSI component.
 *
 *  It provides all the exposed data structures and interfaces from MHSI.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*  Service Retrieval Definitions and Types                   */
/*============================================================================*/
/*!
 *  @addtogroup mhsi_generic_api_functionality
 *
 *  @{
 *
 *  @brief  Request fields to specify which service information fields
 *  		are requested.
 *  @ingroup mhsi_api_service_request_fields
 *  @{
 */

typedef uint32_t MHSI_API_SERVICE_REQUEST_FIELDS;

#define MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS       (0x00000001u)     /*!< service flags for a particular service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_URI                 (0x00000002u)     /*!< URI for a particular service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID            (0x00000004u)     /*!< Offer ID for a particular service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET     (0x00000008u)     /*!< service triplet for a service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_LCN                 (0x00000010u)     /*!< Logical Channel Number of a particular service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT        (0X00000020U)     /*!< Result as specified in MHSI_API_SVC_QUERY_RESULT based upon the query performed  */
#define MHSI_API_SERVICE_REQUEST_FIELDS_KEY                 (0x00000040u)     /*!< Service Key of a particular service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_STREAMING_POLICY    (0x00000080u)     /*!< Streaming Policy of a particular service */
#define MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_KEY         (0x00000100u)     /*!< Service key for a service */

/*!
 *  @brief  Request fields to specify which service group information fields
 *  		are requested.
 */
typedef uint32_t MHSI_API_SERVICE_GROUP_REQUEST_FIELDS;

#define MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_TYPE   (0x00000001U)/*!< Service Group Type */
#define MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_ID     (0x00000002U)/*!< Service Group Id */
#define MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_COUNTRY_CODE (0x00000004U)/*!< Service Group Country Code*/
#define MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_NAME         (0x00000008U)/*!< Service Group Name*/
#define MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_DESCRIPTION  (0x00000010U)/*!< Service Group Description.*/

/*!
 *  @brief Type of request for which a memory computation is to be made
 */
typedef enum MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_TAG
{
    MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_UNDEF                = 0, /*!< Enumeration start Field to validate input */
    MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE              = 1, /*!< Request is for service information */
    MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE_GROUP        = 2, /*!< Request is for service group information */
    MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_LASTVALUE            = 3  /*!< Enumeration End Field to validate input */
}MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE;

/*!
 *  @brief This structure is used to provide details for MHSI_API_ComputeSingleResultMemorySize()
 *         Currently only service type is used but can be extended in future
 */
typedef struct MHSI_API_MEMORY_COMPUTATION_INPUTS_TAG
{
    MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE   request_type;

    union
    {
        MHSI_API_SERVICE_REQUEST_FIELDS service;
        MHSI_API_SERVICE_GROUP_REQUEST_FIELDS service_group;
    }request;
}MHSI_API_MEMORY_COMPUTATION_INPUTS;


/*!
 *  @brief  Structure representing input criteria to retrieve the
 *          desired service information for one or more services
 */
typedef struct MHSI_API_INPUT_SERVICE_INFO_TAG
{
    MHSI_API_SERVICE_REQUEST_FIELDS request_fields;
                        /*!< desired service related information intereseted in */
    MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag;
                        /*!< parameter bag containing list of input criteria
                             values */
    uint8_t num_of_params;
                        /*!< number of elements in array in_param_bag */
    void *memory_chunk;
                        /*!< pointer to memory area where actual results
                             shall be stored and corresponding param_bag shall
                             be updated/pointed to the result element by MHSI */
    uint32_t memory_size;
                        /*!< memory size that is been allocated, given as input
                             to make sure MHSI shall not overflow beyond this
                             value */
    uint16_t num_of_results;
                        /*!< number of results that are interested in, this
                             depends on the memory availability from client
                             side */
}MHSI_API_INPUT_SERVICE_INFO;

/*!
 *  @brief  Structure representing output service data.
 *          @note since memory is managed by client, based on the input request
 *                fields its client's responsibility to allocate memory for
 *                required structures per service result and use it with
 *                #MHSI_API_OUT_PARAM_BAG_PARAMETER.
 */
typedef struct MHSI_API_OUTPUT_PARAM_SERVICE_INFO_TAG
{
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
            /*!< service result elements, each result element shall contain
                 what results expected, and aggr_data would point to one of
                 the above MHSI_API_OUT_PARAM_xx structures that is set by MHSI, MHSI
                 shall also set the VALIDITY and corresponding RESULT_PARAM to
                 notify the client that what parameter contains what element.
                 @note  Client need not to initialise this, only the below
                        num_of_result_params shall be set. */
    uint16_t num_of_result_params;
            /*!< num_of_result_params wanted */
}MHSI_API_OUTPUT_PARAM_SERVICE_INFO;

/*!
 *  @brief  Service Information structure.
 */
typedef struct MHSI_API_OUTPUT_SERVICE_INFO_TAG
{
    uint32_t numResults;                                  /*!< number of results that are obtained */
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO *info_param_bag;   /*!< Service Info param bag */
}MHSI_API_OUTPUT_SERVICE_INFO;

/*!
 *  @brief  Structure having list of DVB service references for filtering events.
 */
typedef struct MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST_TAG
{
    MHSI_API_SERVICE_REF *service_reference;
                                /*!< Query for events that belong to given DVB service_ref.
                                     For results where service_reference cannot be given
                                     as input this shall point to null which is applicable
                                     when query based on GROUP_ID, EVENT_REF, or
                                     CONTENT_REF is performed.
                                     @todo to check whether service_ref input is needed
                                           while querying using content_ref & event_ref */
    uint8_t num_of_service_refs;
                                /*!< The number of DVB service references. This field
                                     shall be used to perform GRID window operation.
                                     @todo Need to check the results memory usage */
}MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST;

/*!
 *  @brief  Structure having list of XSI service keys for filtering events.
 */
typedef struct MHSI_API_IN_PARAM_SERVICE_KEY_LIST_TAG
{
    uint32_t *service_keys;      /*!< Query for events that belong to the matching XSI
                                      keys. For results where service_keys cannot be given
                                      as input this shall point to null which is applicable
                                      when a query based on GROUP_ID, EVENT_REF, or
                                      CONTENT_REF is performed. */

    uint8_t num_of_service_keys; /*!< The number of XSI service keys. This field
                                      shall be used to perform GRID window operations. */
} MHSI_API_IN_PARAM_SERVICE_KEY_LIST;

/*!
 *  @brief  Offer IDs structure.
 */
typedef struct MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS_TAG
{
    uint32_t numOfferIds;                       /*!< number id Offer IDs */
    uint32_t *offerIds;                         /*!< Offer ID list */
}MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS;

/*!
 *  @brief  Result structure representing series information.
 */
typedef struct MHSI_API_OUT_PARAM_SERIES_INFO_TAG
{
    uint16_t episode_num;        /*!< Episode number of an event */
    uint16_t season_num;         /*!< Season number of an event */
}MHSI_API_OUT_PARAM_SERIES_INFO;

/*!
 *  @} @skip mhsi_api_service_request_fields
 */

/*! @brief MHSI List Handle
 *
 * List Handle to determine valid list session and retrieve information associated with it
 */
typedef uint32_t MHSI_API_LIST_HANDLE;

/*!
 *  @brief  Structure representing input criteria to retrieve the
 *          desired service information for one or more services
 *          using the Service List API
 */
typedef struct MHSI_API_INPUT_SERVICE_LIST_TAG
{
    MHSI_API_SERVICE_REQUEST_FIELDS request_fields;
                        /*!< desired service related information intereseted in */
    MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag;
                        /*!< parameter bag containing list of input criteria
                             values */
    uint8_t num_of_params;
                        /*!< number of elements in array in_param_bag */
}MHSI_API_INPUT_SERVICE_LIST;

/*!
 *  @brief  Structure representing input parameters in order  to
 *          retrieve the desired service information for one or more services
 *          using service List APIs.
 */
typedef struct MHSI_API_INPUT_SERVICE_LIST_RETRIEVE_TAG
{
    void *memory_chunk;
                        /*!< pointer to memory area where actual results
                             shall be stored and corresponding param_bag shall
                             be updated/pointed to the result element by MHSI */
    uint32_t memory_size;
                        /*!< memory size that is been allocated, given as input
                             to make sure MHSI shall not overflow beyond this
                             value */
    uint16_t num_of_results;
                        /*!< number of results that are interested in, this
                             depends on the memory availability from client
                             side */
}MHSI_API_INPUT_SERVICE_LIST_RETRIEVE;

/*!
 *  @brief  This specifies the interpretation of the result obtained due to the queries performed on service DB.
 */
typedef enum MHSI_API_SVC_QUERY_RESULT_TAG
{
	MHSI_API_SVC_QUERY_RESULT_UNDEF = 0,
	/*!< Enumeration start Field to validate input */
	MHSI_API_SVC_QUERY_RESULT_SVC_PRESENT_IN_SVC_GROUPS,
	/*! @brief  service belongs to one or more service group(s) provided in the query. */
	MHSI_API_SVC_QUERY_RESULT_SVC_NOT_PRESENT_IN_SVC_GROUPS,
	/*! @brief  service does not belong to any of the service group(s) provided in the query. */
	MHSI_API_SVC_QUERY_RESULT_LASTVALUE
	/*!< Enumeration End Field to validate input */
}MHSI_API_SVC_QUERY_RESULT;

/*!
 *  @brief Service Group IDs.
 */
typedef struct MHSI_API_IN_PARAM_SERVICE_GROUP_IDS_TAG
{
	uint32_t *service_group_ids; /*!< List of service group IDs */
	uint16_t num_service_group_ids; /*!< Number of service group IDs */
}MHSI_API_IN_PARAM_SERVICE_GROUP_IDS;

/*============================================================================*/
/*  Service Group Retrieval Definitions and Types                             */
/*============================================================================*/

/*!
 *  @brief  Service Group Property Definition
 *
 *  @ingroup mhsi_api_service_group_type
 *  @{
 */
typedef uint32_t MHSI_API_SERVICE_GROUP_TYPE;

#define MHSI_API_SERVICE_GROUP_TYPE_ROOT      (0U) /*!< Root Service Group.*/
#define MHSI_API_SERVICE_GROUP_TYPE_CHILD     (1U) /*!< Child Service Group.*/

/*!
 *  @} @skip mhsi_api_service_group_retrieval_type
 */

/*!
 *  @brief  specifies the type of content i.e.shared/alternate/equivalent(SD/HD/3D)
 */
typedef enum MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_TAG
{
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_UNDEF,   /*!< Enumeration Start Field to validate input */
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED, /*!< shared Content */
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT, /*!< equivalent Content */
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD,/*!<alternative SD content */
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD,/*!<alternative HD Content */
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_3D,/*!<alternative 3D Content */
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_LAST_VALUE  /*!< Enumeration End Field to validate input */
} MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE;

/*!
 *  @brief  Structure representing output service group data.
 *          @note since memory is managed by client, based on the input request
 *                fields its client's responsibility to allocate memory for
 *                required structures per service result and use it with
 *                #MHSI_API_OUT_PARAM_BAG_PARAMETER.
 */
typedef struct MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO_TAG
{
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
            /*!< service result elements, each result element shall contain
                 what results expected, and aggr_data would point to one of
                 the above MHSI_API_OUT_PARAM_xx structures that is set by MHSI, MHSI
                 shall also set the VALIDITY and corresponding RESULT_PARAM to
                 notify the client that what parameter contains what element.
                 @note  Client need not to initialise this, only the below
                        num_of_result_params shall be set. */
    uint16_t num_of_result_params;
            /*!< num_of_result_params wanted */
}MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO;

/*!
 *  @brief  Service Group Information structure.
 */
typedef struct MHSI_API_OUTPUT_SERVICE_GROUP_INFO_TAG
{
    uint32_t num_results;                                       /*!< number of results that are obtained */
    MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO *info_param_bag;   /*!< Service Group Info param bag */
}MHSI_API_OUTPUT_SERVICE_GROUP_INFO;

/*!
 *  @brief  Structure representing input criteria to retrieve the
 *          desired service group information for one or more service groups
 *          using the Service Group List API
 */
typedef struct MHSI_API_INPUT_SERVICE_GROUP_LIST_TAG
{
    MHSI_API_SERVICE_GROUP_REQUEST_FIELDS request_fields;
                        /*!< desired service group related information */
    MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag;
                        /*!< parameter bag containing list of input criteria
                             values */
    uint8_t num_of_params;
                        /*!< number of elements in array in_param_bag */
}MHSI_API_INPUT_SERVICE_GROUP_LIST;


typedef MHSI_API_INPUT_SERVICE_LIST_RETRIEVE  MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE;

/*!
 *  @brief  This enumerates the directions in which items can be retreived from a list
 */
typedef enum MHSI_API_LIST_RETRIEVAL_DIRECTION_TAG
{
    MHSI_API_LIST_RETRIEVAL_DIRECTION_START, /*!< Enumeration Start Field to validate input */
    MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD,       /* Retrieval in forward direction. */
    MHSI_API_LIST_RETRIEVAL_DIRECTION_LASTVALUE /*!< Enumeration End Field to validate input */
} MHSI_API_LIST_RETRIEVAL_DIRECTION;

/******************************************************************************
 * Function Name : MHSI_API_GetServiceInfo
 *****************************************************************************/
/*!
 * @brief               This interface will fetch service related information like
 *                      offer IDs, flags and service logo URI for a list of service Ids.
 *                      Service triplet will be part of output to map it to its info.
 *                      If any of the services is not found in the service
 *                      database, the validity field in the corresponding parameter bag
 *                      would be set to MHSI_API_PARAMETER_VALIDITY_INVALID.
 *
 * @param[in]           service_criteria - service reference (service ID triplet)
 *                                         for the services for which information
 *                                         is requested
 *
 * @param[out]          service_info - output holding the service(s) information. The param bag
 *                                     contains the requested info along with the sevice triplet.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *                          MHSI_API_STATUS_PARTIAL - Information for at least
 *                          one of the requested services could not be provided
 *                          (for example, if the service reference was not found in
 *                          the service database)
 *                          MHSI_API_STATUS_NOT_ENOUGH_MEMORY - size of memory_chunk
 *                                      provided is not enough (typically, this should not
 *                                      happen after using
 *                                      MHSI_API_ComputeSingleResultMemorySize() to
 *                                      know how much memory to allocate. However,
 *                                      in a rare case, this could happen even after
 *                                      calling MHSI_API_ComputeSingleResultMemorySize()
 *                                      e.g. due to new update to BinXML/Database schema.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      Clients should have allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 * @post                Requested information retrieved successfully.
 *
 *  @par    Example Code
 *  @par
 *          Example showing the usage of MHSI_API_GetServiceInfo API
 *          for getting 'n' results from given service reference.
 *  @code
 *

    #define SIM_EXAMPLE_MAX_IN_PARAM_BAGS           (10)
    #define SIM_EXAMPLE_MAX_RESULTS_REQD            (10)

    void SIM_example_GetServiceInformation(void)
    {
        MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
        int32_t l_index = 0;
        MHSI_API_INPUT_SERVICE_INFO input;
        MHSI_API_OUTPUT_SERVICE_INFO output;
        MHSI_API_SERVICE_REF service_reference[2] = {0};
        MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[SIM_EXAMPLE_MAX_IN_PARAM_BAGS];
        MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
        MHSI_API_MEMORY_COMPUTATION_INPUTS mem_req_type;
        uint32_t memory_chunk_value = 0;

        service_reference[0].service_id = 101u;
        service_reference[0].network_id = 121u;
        service_reference[0].ts_id = 1u;

        service_reference[1].service_id = 201u;
        service_reference[1].network_id = 121u;
        service_reference[1].ts_id = 1u;

        service_ref.service_reference = service_reference;
        service_ref.num_of_service_refs = 2;

        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.aggr_data.pdata = &service_ref;
        in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

        input.in_param_bag = in_param_bag;
        input.num_of_params = 1u;
        input.num_of_results = SIM_EXAMPLE_MAX_RESULTS_REQD;

        input.request_fields  = MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
        input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;


        mem_req_type.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE;
        mem_req_type.request.service = MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;
        mem_req_type.request.service |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS

        status = MHSI_API_ComputeSingleResultMemorySize(&mem_req_type,
                                            &memory_chunk_value);

        input.memory_chunk = malloc(SIM_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
        input.memory_size = SIM_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

        status = MHSI_API_GetServiceInfo(&input, &output);
    }
 *
 *  @endcode

 *****************************************************************************/

MHSI_API_STATUS MHSI_API_GetServiceInfo(
                                const MHSI_API_INPUT_SERVICE_INFO *service_criteria,
                                MHSI_API_OUTPUT_SERVICE_INFO *service_info);

/*!
 *  @} @skip mhsi_schedule_info_listener
 */

/******************************************************************************
 * Function Name : MHSI_API_ServiceListCreate
 *****************************************************************************/
/*!
 * @brief               This interface will create a list of services based upon
 *                      certain criteria e.g. certain information about the services
 *                      matching sub_group_id in ServiceGroup table in service DB.
 *                      The aim of the API is to facilitate iterator like functionality
 *                      to its clients, for this purpose a DB query shall be prepared and
 *                      executed and results shall be retrieved by client using another API
 *                      MHSI_API_ServiceListRetrieveNext & DB shall be reset/finalize upon
 *                      client's request.
 *                      Client should call MHSI_API_ServiceListDestroy as soon as all the
 *                      results are retrieved so that DB can be unlocked.
 *
 * @param[in]           service_criteria - input fields based upon the service to be
 *                                         filtered.
 *
 * @param[out]          list_handle  - output - handle for the service list create request.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *
 * @post                Requested information retrieved successfully.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceListCreate(const MHSI_API_INPUT_SERVICE_LIST *service_criteria,
                                               MHSI_API_LIST_HANDLE* list_handle);

/******************************************************************************
 * Function Name : MHSI_API_ServiceListRetrieveNext
 *****************************************************************************/
/*!
 * @brief               This interface will fetch the next 'N' results from the list created
 *                      using MHSI_API_ServiceListCreate. Client will retrieve
 *                      the results by providing the list handle.
 *                      Clients should allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 *
 * @param[in]           list_handle - input - handle to identify the service list.
 *
 * @param[in]          retrieval_criteria  - input - number of next results desired &
 *                                           the pointer to the memory allocated to acquire
 *                                           those results.
 *
 * @param[out]          service_info - output holding the service(s) information. The param bag
 *                                     contains the requested info.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - no results found.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceListCreate has been successful for the given list.
 *                      Clients should allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 * @post                Requested information retrieved successfully.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceListRetrieveNext(MHSI_API_LIST_HANDLE list_handle,
                                                     MHSI_API_INPUT_SERVICE_LIST_RETRIEVE *retrieval_criteria,
                                                     MHSI_API_OUTPUT_SERVICE_INFO *service_info);

/******************************************************************************
 * Function Name : MHSI_API_ServiceListDestroy
 *****************************************************************************/
/*!
 * @brief               This API releases all the resources required to obtain the
 *                      results using MHSI_API_ServiceListCreate i.e. reset/finalize DB.
 *
 * @param[in]           list_handle - input - handle to identify the service list.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceListCreate has been successful for the given list.
 *
 * @post                DB is finalized and all the resources are freed up.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceListDestroy(MHSI_API_LIST_HANDLE list_handle);


#ifdef __cplusplus
}
#endif

#endif /* __INC_API_MHSI_SERVICE_EXT__ */

