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
*  File Name            : apimhsi_ext_evnt.h
*  Author               : KANNAN VELLAIAH
*  Originated           : 07Apr2014
*
*  Description          : API header file for MHSI component. It exposes
*                         the data structures and API functions related to
*                         event information in param bag based
*                         approach for MHSI.
*
*******************************************************************************/

#ifndef __INC_API_MHSI_EXT_EVNT__
#define __INC_API_MHSI_EXT_EVNT__

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t MHSI_API_EVENT_REQUEST_FIELDS_EXT;

#define MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO_EXT      (\
                            (MHSI_API_EVENT_REQUEST_FIELDS_EXT)0x00000001u)

#define MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO_EXT    (\
                            (MHSI_API_EVENT_REQUEST_FIELDS_EXT)0x00000020u)


typedef enum MHSI_API_IN_PARAM_TYPE_EXT_TAG
{
    MHSI_API_IN_PARAM_TYPE_EXT_UNDEF,
    MHSI_API_IN_PARAM_TYPE_I_EXT_EVENT_ID,
                                /*!< Event Identifier of an event */
    MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME,
                                /*!< StartTime to look
                                 * for events (used for relative search API only)*/
    MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME,
                                /*!< EndTime to restrict lookup
                                 * (used for relative search API only)
                                 */
    MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST,
                                /*!< Filter by service reference
                                 * (MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST) */
    MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID,   /*!< Filter by CurrencyID */
    MHSI_API_IN_PARAM_TYPE_EXT_LASTVALUE
}MHSI_API_IN_PARAM_TYPE_EXT;

/*!
 *  @brief  Specifies the validity of a parameter. i.e., if requested for a
 *          particular request type, MHSI shall set this field whether it is
 *          successfully found or not.
 */
typedef enum MHSI_API_PARAM_VALIDITY_TAG
{
    MHSI_API_PARAM_VALIDITY_UNDEF,
    MHSI_API_PARAM_VALIDITY_VALID,          /*!< Validity as Valid */
    MHSI_API_PARAM_VALIDITY_INVALID,        /*!< Validity as Invalid */
    MHSI_API_PARAM_VALIDITY_LASTVALUE
}MHSI_API_PARAM_VALIDITY;

typedef enum MHSI_API_RESULT_PARAM_TYPE_EXT_TAG
{
    MHSI_API_RESULT_PARAM_TYPE_EXT_UNDEF,
    MHSI_API_RESULT_PARAM_TYPE_EXT_EVENT_BASIC_INFO,
                        /* Output struct MHSI_API_EVENT_INFO    */
    MHSI_API_RESULT_PARAM_TYPE_EXT_PURCHASE_INFO,
                        /* Output struct MHSI_API_PURCHASE_INFO       */
    MHSI_API_RESULT_PARAM_TYPE_EXT_LASTVALUE
}MHSI_API_RESULT_PARAM_TYPE_EXT;

/*!
 *  @brief  Structure representing MHSI String data.
 */
typedef struct MHSI_API_STRING_DATA_EXT_TAG
{
    uint8_t *string;               /*!< pointer to array of chars */
    uint16_t string_length;     /*!< actual string length */
}MHSI_API_STRING_DATA_EXT;

/*!
 *  @brief  Structure representing some binary/bulk data.
 */
typedef struct MHSI_API_AGGREGATE_DATA_EXT_TAG
{
    void *pdata;        /*!< pointer to structure object or binary object */
    uint32_t data_len;  /*!< length of binary content */
}MHSI_API_AGGREGATE_DATA_EXT;

/*!
 *  @brief  Structure having list of service references for filtering events.
 */
typedef struct MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT_TAG
{
    MHSI_API_SERVICE_REF *service_reference;
                                /*!< events that belong to given service_ref.
                                     For results where service_reference cannot
                                     be given as input shall point to null, this
                                     is applicable when query based on GROUP_ID,
                                    EVENT_REF, CONTENT_REF is performed.
                                     @todo to check whether service_ref input
                                           is needed while querying using
                                           content_ref & event_ref */
    uint32_t num_of_service_refs;
                                /*!< number of service references, this field
                                     shall be used to perform GRID window
                                     operation,
                                     @todo need to check the results memory
                                           usage */
}MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT;

/*!
 *  @brief  Structure representing output parameter bag. i.e., a value associated
 *          with any parameter that is represented in its basic datatype.
 */
typedef struct MHSI_API_OUT_PARAM_TAG
{
    MHSI_API_PARAM_VALIDITY validity;   /*!< validity of the parameter, set by
                                             MHSI when obtaining results*/
    MHSI_API_RESULT_PARAM_TYPE_EXT result_params;
                                        /*!< result parameters that can be
                                             specified to extract only required
                                             elements */
    union
    {
        uint32_t int_value;             /*!< integer value */
        MHSI_API_STRING_DATA_EXT string_data;   /*!< string value */
        MHSI_API_AGGREGATE_DATA_EXT aggr_data;  /*!< aggregate value */
    }element;   /*!< union encapsulating basic datatypes of a parameter */
}MHSI_API_OUT_PARAM;

/*!
 *  @brief  Structure representing input parameter bag. i.e., a value associated
 *          with any parameter that is represented in its basic datatype.
 */
typedef struct MHSI_API_IN_PARAM_TAG
{
    MHSI_API_IN_PARAM_TYPE_EXT param_type;   /*!< type of the parameter used */
    union
    {
        uint32_t int_value;                 /*!< integer value */
        MHSI_API_STRING_DATA_EXT string_data;   /*!< string value */
        MHSI_API_AGGREGATE_DATA_EXT aggr_data;  /*!< aggregate value */
    }element;   /*!< union encapsulating basic datatypes of a parameter */
}MHSI_API_IN_PARAM;

/*!
 *  @brief  Structure representing input criteria of an event to retrieve the
 *          desired event information/s.
 */
typedef struct MHSI_API_INPUT_EVENT_EXT_TAG
{
    MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields;
                        /*!< desired event related information intereseted in */
    MHSI_API_IN_PARAM *in_param_bag;
                        /*!< parameter bag containing list of input criteria
                             values */
    uint8_t num_of_params;
                        /*!< number of parameters inputted in in_param_bag */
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
}MHSI_API_INPUT_EVENT_EXT;

typedef struct MHSI_API_EVENT_RESULT_EXT_TAG
{
    MHSI_API_OUT_PARAM *result_param_bag;
            /*!< event result elements, each result element shall contain
            what results expected, and aggr_data would point to one of
            the above MHSI_API_OUT_PARAM_xx structures that is set by MHSI, MHSI
            shall also set the VALIDITY and corresponding RESULT_PARAM to
            notify the client that what parameter contains what element.
            @note  Client need not to initialise this, only the below
                        num_of_result_params shall be set. */
    uint16_t num_of_result_params;
            /*!< num_of_result_params wanted */
}MHSI_API_EVENT_RESULT_EXT;

typedef struct MHSI_API_EVENT_INFO_EX_TAG
{
    uint32_t num_events;    /* Number of events */
    MHSI_API_EVENT_RESULT_EXT *event_results;
                            /*!< empty result bags that contains result parameter bag
                                                       which intern contains actual results based on the
                                                       request fields. Per result each param bag shall be
                                                       updated with actual result by MHSI */

}MHSI_API_EVENT_INFO_EX;

/*!
 *  @brief  Structure representing output event information.
 */
typedef struct MHSI_API_OUTPUT_EVENT_EXT_TAG
{
    uint32_t                num_of_results;
                              /* Number of services for which the data exists */
    MHSI_API_EVENT_INFO_EX* event_info;        /* Service event info */
}MHSI_API_OUTPUT_EVENT_EXT;

/******************************************************************************
 *  Function Name : MHSI_API_GetEventInfoBasedOnReqFields
 *****************************************************************************/
 /*!
 *  @brief              This interface will fetch the events from the database
 *                      based on the given type of request.
 *
 *  @param[in]          event_criteria - various input conditions to
 *                                       request for events
 *  @param[out]         output_events - output holding the event/s information
 *                                      for the respective request type.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                      possible values are
 *                      MHSI_API_STATUS_OK - Request executed successfully.
 *                      MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *                      MHSI_API_STATUS_NOT_ENOUGH_MEMORY - memory_chunk that
 *                                      is intialised is not big enough due to
 *                                      new update to BinXML/Database schema.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/

MHSI_API_STATUS MHSI_API_GetEventInfoBasedOnReqFields (
                            const MHSI_API_INPUT_EVENT_EXT *event_criteria,
                            MHSI_API_OUTPUT_EVENT_EXT *output_events );

/******************************************************************************
 *  Function Name : MHSI_QC_ParseInputParamBagExt
 *****************************************************************************/
 /*!
 *  @brief            This interface will fetch the events from the database
 *                    based on the given type of request.
 *
 *  @param[in]        in_param - contains parsed information of param bag.
 *
 *  @param[out]       n_param_bag - points to param bag
 *
 *  @param[in]        num_of_params - total number of param bag parameter
 *
 *  @return           Returns the status of the request as MHSI_INT_STATUS.
 *                    possible values are
 *                    MHSI_INT_STATUS_OK - Request executed successfully.
 *                    MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                    MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre              MHSI was initialized and ready.
 *
 *  @post             MHSI interface start the MHSI activity.
 *
 *****************************************************************************/

MHSI_API_STATUS MHSI_API_ComputeSingleEventResult(
                        const MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields,
                        const MHSI_API_IN_PARAM *in_param_bag,
                        uint8_t num_of_params,
                        uint32_t *memory_size);

/* *********************************************************************** */
#ifdef __cplusplus
                    }
#endif

#endif /* __INC_API_MHSI_EXT_EVNT__ */

