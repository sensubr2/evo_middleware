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
*  File Name            : apimhsi_event_ext.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         the data structures and API functions related to
*                         event information in param bag based
*                         approach for MHSI.
*
*******************************************************************************/
#ifndef __INC_API_MHSI_EVENT_EXT__
#define __INC_API_MHSI_EVENT_EXT__

#include "apimhsi_service_ext.h"

/*! @file apimhsi_event_ext.h
 *  @brief  API header file for MHSI component.
 *
 *  It exposes the data structures and API functions related to
 *  event information in param bag based approach for MHSI.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*  Common Search and Event Retrieval Definitions and Types                   */
/*============================================================================*/
/*!
 *
 *  @brief  Request fields to extract event information
 *  @ingroup mhsi_api_event_request_fields
 *  @{
 */
typedef uint32_t MHSI_API_EVENT_REQUEST_FIELDS;

#define MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO                ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000001u)
#define MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE               ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000002u)
#define MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS            ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000004u)
#define MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING           ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000008u)
#define MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY             ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000010u)
#define MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO             ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000020u)
#define MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO                ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000040u)
#define MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE                ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000080u)
#define MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE             ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000100u)
#define MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS             ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000200u)
#define MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE         ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000400u)
#define MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF                 ((MHSI_API_EVENT_REQUEST_FIELDS)0x00000800u)
#define MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF               ((MHSI_API_EVENT_REQUEST_FIELDS)0x00001000u)
#define MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO                   ((MHSI_API_EVENT_REQUEST_FIELDS)0x00002000u)
#define MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID           ((MHSI_API_EVENT_REQUEST_FIELDS)0x00004000u)
#define MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO               ((MHSI_API_EVENT_REQUEST_FIELDS)0x00008000u)
#define MHSI_API_EVENT_REQUEST_FIELDS_ALTERNATIVE_TYPE          ((MHSI_API_EVENT_REQUEST_FIELDS)0x00010000u) /* @brief Specifies the type of content i.e. shared/equivalent/alternative(SD/HD/3D) */
#define MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_URI                 ((MHSI_API_EVENT_REQUEST_FIELDS)0x00020000u) /* @brief URI of an event image */
#define MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_DIMENSION           ((MHSI_API_EVENT_REQUEST_FIELDS)0x00040000u) /* @brief Dimension of event image */
#define MHSI_API_EVENT_REQUEST_FIELDS_MARKETING_MESSAGE         ((MHSI_API_EVENT_REQUEST_FIELDS)0x00080000u) /* @brief Event marketing message  */

/*! @brief Maximum length of group identifier including NULL character */
#define MHSI_API_MAX_GROUP_IDENTIFIER_LENGTH        (41)

/*!
 *  @} @skip mhsi_api_event_request_fields
 */


/*!
 *  @brief  Structure representing input criteria of an event to retrieve the
 *          desired event information/s.
 */
typedef struct MHSI_API_INPUT_EVENT_EX_TAG
{
    MHSI_API_EVENT_REQUEST_FIELDS request_fields;
                        /*!< desired event related information intereseted in */
    MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag;
                        /*!< parameter bag containing list of input criteria
                             values */
    uint8_t num_of_params;
                        /*!< number of parameters inputted */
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
    uint16_t start_offset;
                        /*!< offset from which events shall be retrieved,
                             this value shall be tracked by client. This case
                             arises when there is more number of results for a
                             particular request, i.e., only in the case where
                             service_reference or time is not known, in
                             otherwords, when query is based on GROUP_ID. */
}MHSI_API_INPUT_EVENT_EX;

/* -------------------------------------------------------------------------- */
/* Extended Output Event Definitions and Types                                */
/* -------------------------------------------------------------------------- */

/*!
 *  @brief  Structure representing output event fields.
 *          @note since memory is managed by client, based on the input request
 *                fields its client's responsibility to allocate memory for
 *                required structures per event result and use it with
 *                #MHSI_API_OUT_PARAM_BAG_PARAMETER.
 */

/*!
 *  @brief  Result structure representing Mandatory basic elements of an event.
 */
typedef struct MHSI_API_OUT_PARAM_EVENT_BASIC_INFO_TAG
{
    MHSI_API_SERVICE_REF sref;          /*!< Service triplet reference for an event.
                                             Default service reference information. */
    uint32_t             skey;          /*!< Service key reference for an event.
                                             Used when query is made up using
                                             #MHSI_API_IN_PARAM_SERVICE_KEY_LIST. */
    uint32_t start_date_time;           /*!< start_date_time in epoch */
    uint32_t duration;                  /*!< duration in seconds */
    uint16_t event_id;                  /*!< event identifier of an event */
    uint8_t genre;                      /*!< genre of an event */
    uint8_t sub_genre;                  /*!< sub-genre of an event */
    MHSI_API_EVENT_FLAGS flags;         /*!< various event properties like
                                             3D,WideScreen,HD,IsSeries,etc */
}MHSI_API_OUT_PARAM_EVENT_BASIC_INFO;

/*!
 *  @brief  Result structure representing title of an event.
            This structure is deprecated
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_EVENT_TITLE_TAG
{
    MHSI_API_EVENT_TITLE *event_title;    /*!< event title */
    uint8_t num_of_titles;                /*!< number of occurrences of event title */
}MHSI_API_OUT_PARAM_EVENT_TITLE;

/*!
 *  @brief  Result structure representing Synopsis of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_EVENT_SYNOPSIS_TAG
{
    MHSI_API_EVENT_SYNOPSIS *event_synopsis;    /*!< event synopsis */
    uint8_t num_of_synopsis;                    /*!< number of occurrences of event synopsis */
}MHSI_API_OUT_PARAM_EVENT_SYNOPSIS;

/*!
 *  @brief  Result structure representing parental rating of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_PARENTAL_RATING_TAG
{
    MHSI_API_PARENTAL_RATING *par_rating;
                /*!< number of parental rating occurences for an event */
    uint8_t num_of_parental_ratings;
                /*!< actual number of parental ratings available */
}MHSI_API_OUT_PARAM_PARENTAL_RATING;

/*!
 *  @brief  Result structure representing record replay of an event.
 */
typedef struct MHSI_API_OUT_PARAM_RECORD_REPLAY_TAG
{
    uint32_t record;    /*!< record value of an event */
    uint32_t replay;    /*!< replay value of an event */
}MHSI_API_OUT_PARAM_RECORD_REPLAY;

/*!
 *  @brief  Result structure representing purchase information of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_PURCHASE_INFO_TAG
{
    MHSI_API_PRICE_INFO *price_information;
                /*!< number of price information occurences for an event */
    uint8_t num_of_price_info;
                /*!< actual number of price information available */
}MHSI_API_OUT_PARAM_PURCHASE_INFO;

/*!
 *  @brief  structure (extended) representing group information of an event.
 */
typedef struct MHSI_API_GROUP_INFO_EX_TAG
{
    uint32_t group_id;                  /*!< Group id. */
    uint32_t group_expiration_time;     /*!< Expiration time for the group. */
    MHSI_API_GROUP_TYPE group_type;     /*!< Group type. */
    char     group_identifier[MHSI_API_MAX_GROUP_IDENTIFIER_LENGTH]; /*!< Group identifier string */
}MHSI_API_GROUP_INFO_EX;

/*!
 *  @brief  Result structure representing group information of an event.
 */
typedef struct MHSI_API_OUT_PARAM_GROUP_INFO_TAG
{
    uint32_t upid;  /*!< unique program_id of an event */
    uint32_t upid_expiration_time;
                    /*!< upid expiration time in epoch */
    MHSI_API_GROUP_INFO_EX *group_info;
                    /*!< group information of an event, an event can belong
                         to multiple groups */
    uint8_t n_groups;
                    /*!< number of available groups for an event. */
}MHSI_API_OUT_PARAM_GROUP_INFO;

/*!
 *  @brief  Result structure representing audio type of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_AUDIO_TYPE_TAG
{
    MHSI_API_AUDIO_INFO *audio_type;
                /*!< number of audio type information occurences for an event */
    uint8_t num_of_audio_types;
                /*!< actual number of audio types available */
}MHSI_API_OUT_PARAM_AUDIO_TYPE;

/*!
 *  @brief  Result structure representing subtitle type of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_SUBTITLE_TYPE_TAG
{
    MHSI_API_SUBTITLE_INFO *subtitle_type;
                /*!< number of subtitle types occurences for an event*/
    uint8_t num_of_subtitle_types;
                /*!< actual number subtitle types available */
}MHSI_API_OUT_PARAM_SUBTITLE_TYPE;

/*!
 *  @brief  Result structure representing content flags of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_CONTENT_FLAGS_TAG
{
    MHSI_API_CONTENT_FLAGS content_flags;   /*!< content flags of an event,
                                                 @see MHSI_API_CONTENT_FLAGS */
}MHSI_API_OUT_PARAM_CONTENT_FLAGS;

/*!
 *  @brief  Result structure representing copy control type of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE_TAG
{
    MHSI_API_COPY_CONTROL_TYPE copy_control_type;   /*!< copy control information */
}MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE;

/*!
 *  @brief  Result structure representing event_ref information of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_EVENT_REF_TAG
{
    uint8_t  event_ref[MHSI_API_MAX_CONT_BLOB_LENGTH];  /*!< event_ref of an event */
    uint16_t event_ref_length;                        /*!< length of event_ref  */
}MHSI_API_OUT_PARAM_EVENT_REF;

/*!
 *  @brief  Result structure representing content_ref of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_CONTENT_REF_TAG
{
    uint8_t  content_ref[MHSI_API_MAX_CONT_BLOB_LENGTH]; /*!< content_ref of an event */
    uint16_t content_ref_length;                       /*!< length of content_ref  */
}MHSI_API_OUT_PARAM_CONTENT_REF;

/*!
 *  @brief  Result structure representing ca_info/nasp of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_OUT_PARAM_CA_INFO_TAG
{
    uint8_t  ca_info[MHSI_API_MAX_CA_INFO_LENGTH];   /*!< ca_info of an event */
    uint16_t ca_info_length;                        /*!< length of CA info including
                                                         terminating NULL charecter*/
}MHSI_API_OUT_PARAM_CA_INFO;


/*!
 *  @brief  Result structure representing IPPV product information of an event.
 */
typedef struct MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID_TAG
{
    uint8_t ippv_product_id[MHSI_API_MAX_IPPV_PRODUCT_ID_LENGTH];
                                            /*!< IPPV product id of an event */
    uint16_t ippv_pid_length;               /*!< Length of IPPV product id including
                                                 terminating NULL charecter*/
    uint32_t pre_buy_window;    /*!< EpochTime representing pre-BuyWindow */
    uint32_t post_buy_window;   /*!< EpochTime representing post-BuyWindow */
}MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID;

/*!
 *  @brief  Result structure representing event image dimension.
 *          default values shall be kept 0 for both width and height.
 *          both the parameter are optional in schema therefore if only one of
 *          them is available then the other one will contain default value.
 *          If both the fields are not availalbe, MHSI_API_PARAMETER_VALIDITY_INVALID shall be filled.
 */
typedef struct MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION_TAG
{
    uint32_t width;   /*!< width of event image */
    uint32_t height;  /*!< height of event image */
}MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION;

typedef struct MHSI_API_EVENT_RESULT_TAG
{
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
            /*!< event result elements, each result element shall contain
                 what results expected, and aggr_data would point to one of
                 the above MHSI_API_OUT_PARAM_xx structures that is set by MHSI, MHSI
                 shall also set the VALIDITY and corresponding RESULT_PARAM to
                 notify the client that what parameter contains what element.
                 @note  Client need not to initialise this, only the below
                        num_of_result_params shall be set. */
    uint16_t num_of_result_params;
            /*!< num_of_result_params wanted */
}MHSI_API_EVENT_RESULT;

/*!
 *  @brief  Structure representing output event information.
 */
typedef struct MHSI_API_OUTPUT_EVENT_EX_TAG
{
    uint32_t num_of_results;
                        /*!< number of results that are obtained */
    MHSI_API_EVENT_RESULT *event_results;
                        /*!< empty result bags that contains result parameter bag
                             which intern contains actual results based on the
                             request fields. Per result each param bag shall be
                             updated with actual result by MHSI */
}MHSI_API_OUTPUT_EVENT_EX;

/*!
 *  @brief  Result structure representing basic elements of an event,
 *          Doesn't include any BinXML field.
 */
typedef struct MHSI_API_EVENT_BASIC_INFO_TAG
{
    uint32_t start_date_time;           /*!< start_date_time in epoch */
    uint32_t duration;                  /*!< duration in seconds */
    uint16_t event_id;                  /*!< event identifier of an event */
}MHSI_API_EVENT_BASIC_INFO;

/******************************************************************************
 *  Function Name : MHSI_API_ComputeMemorySize
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          request_fields - various request fields particular to
 *                                       an event that a client is interested in.
 *
 *  @param[in]          in_param_bag   - optional input params to specify if
 *                                       memory is to be optimized if client is
 *                                       interested in extracting elements
 *                                       pertaining to specific CountryCode,
 *                                       LangCode,CurrencyCode, i.e., doesn't
 *                                       want all occurrences. if the
 *                                       in_param_bag is specified then MHSI
 *                                       shall try to allocate considering the
 *                                       size for only one occurrence of an
 *                                       element property.
 *                                       Ex: EventName, Parental Rating, etc
 *
 *  @param[in]          num_of_params - the number of params in in_param_bag.
 *                                      Must be 0 if in_param_bag is NULL.
 *
 *  @param[out]         memory_size - size calculated by MHSI based on the
 *                                    request fields, by this client shall know
 *                                    and allocate a chunk of memory per result,
 *                                    if 'n' results are required, client has to
 *                                    allocate 'n' times. Memory chunk shall be
 *                                    used by MHSI to store the results so that
 *                                    client can retreive later.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ComputeMemorySize(
                            const MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                            const MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag,
                            uint8_t num_of_params,
                            uint32_t *memory_size);


/******************************************************************************
 *  Function Name : MHSI_API_GetEventInformationEx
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
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *                          MHSI_API_STATUS_NOT_ENOUGH_MEMORY - memory_chunk that
 *                                      is intialised is not big enough due to
 *                                      new update to BinXML/Database schema.
 *
 *  @pre                MHSI was initialized and ready.
 *                      MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE
 *                      has been received.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *
 *  @par    Example Code
 *  @par
 *          Example showing the usage of MHSI_API_GetEventInformationEx API
 *          for getting 'n' results from given service reference and start time.
 *  @code
 *

    #define SIM_EXAMPLE_MAX_IN_PARAM_BAGS           (10)
    #define SIM_EXAMPLE_MAX_RESULTS_REQD            (10)

    void SIM_example_GetEventByTime(void)
    {
        MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
        int32_t l_index = 0;
        MHSI_API_INPUT_EVENT_EX input_event;
        MHSI_API_OUTPUT_EVENT_EX output_event;
        MHSI_API_SERVICE_REF service_reference = {0};
        MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[SIM_EXAMPLE_MAX_IN_PARAM_BAGS];
        MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
        uint32_t memory_chunk_value = 0;

        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
        in_param_bag[0].element.string_data.string_element.plain_string.string_length = 3;
        in_param_bag[0].element.string_data.string_element.plain_string.string = "IND";

        in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE;
        in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[1].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
        in_param_bag[1].element.string_data.string_element.plain_string.string_length = 3;
        in_param_bag[1].element.string_data.string_element.plain_string.string = "HIN";

        in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE;
        in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[2].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
        in_param_bag[2].element.string_data.string_element.plain_string.string_length = 3;
        in_param_bag[2].element.string_data.string_element.plain_string.string = "INR";

        in_param_bag[3].param_type = MHSI_API_IN_PARAM_TYPE_I_START_TIME;
        in_param_bag[3].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
        in_param_bag[3].element.int_value = 1293636600u;

        service_reference.service_id = 101u;
        service_reference.network_id = 121u;
        service_reference.ts_id = 1u;
        service_ref.service_reference = service_reference;
        service_ref.num_of_service_refs = 1;

        in_param_bag[4].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
        in_param_bag[4].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[4].element.aggr_data.pdata = &service_ref;
        in_param_bag[4].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = 5u;
        input_event.num_of_results = SIM_EXAMPLE_MAX_RESULTS_REQD;

        input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_TVA_IMI;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_TVA_CRID;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO;
        input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID;

        status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                            input_event.in_param_bag,
                                            input_event.num_of_params,
                                            &memory_chunk_value);

        input_event.memory_chunk = malloc(SIM_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
        input_event.memory_size = SIM_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

        status = MHSI_API_GetEventInformationEx(&input_event, &output_event);
    }
 *
 *  @endcode
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventInformationEx(
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            MHSI_API_OUTPUT_EVENT_EX *output_events);

/******************************************************************************
 *  Function Name : MHSI_API_GetEventResultsCount
 *****************************************************************************/
 /*!
 *  @brief              This interface will fetch number of actual results available
 *                      for a given set of input filters.
 *
 *  @param[in]          event_criteria - various input filters to request
 *                                       for events.
 *
 *  @param[out]         result_count - number of actual available results.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *                      MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE
 *                      has been received for group queries to be made.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *  @par    Example Code
 *  @par
 *          Example showing retrieval of result count for the given criteria
 *          within a schedule window.
 *
 *  @code

    void SIM_example_GetResultCountInScheduleWindow(void)
    {
        MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
        MHSI_API_INPUT_EVENT_EX input_event;
        MHSI_API_SERVICE_REF service_reference = {0};
        MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[SIM_EXAMPLE_MAX_IN_PARAM_BAGS];
        MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
        uint16_t result_count = 0;

        service_reference.service_id = 101u;
        service_reference.network_id = 121u;
        service_reference.ts_id = 1u;
        service_ref.service_reference = service_reference;
        service_ref.num_of_service_refs = 1;

        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.aggr_data.pdata = &service_ref;
        in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

        in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_I_START_TIME;
        in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
        in_param_bag[1].element.int_value = 1293636600u;

        in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_I_END_TIME;
        in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
        in_param_bag[2].element.int_value = 1293809400u;

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = 2u;

        status = MHSI_API_GetEventResultsCount(&input_event, &result_count);
    }
 *
 *  @endcode
 *
 *  @par Example Code 2
 *
 *  @par
 *       Example code showing retrieval of result count for the matching events
 *       of a particular CONTENT_REF.
 *
 *  @code
 *
    void SIM_example_GetResultCountForMatchingCRID(void)
    {
        MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
        MHSI_API_INPUT_EVENT_EX input_event;
        MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[SIM_EXAMPLE_MAX_IN_PARAM_BAGS];
        uint16_t result_count = 0;

        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_TVA_CRID;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
        in_param_bag[0].element.string_data.string_element.plain_string.string = "abcdefghijklmnopqrstuvwxyz";
        in_param_bag[0].element.string_data.string_element.plain_string.string_length = 26;

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = 1u;

        status = MHSI_API_GetEventResultsCount(&input_event, &result_count);
    }
 *
 *  @endcode
 *
 *  @par Example Code 3
 *
 *  @par
 *       Example code showing retrieval of result count for the matching events
 *       of a particular GroupID.
 *
 *  @code

    void SIM_example_GetResultCountForMatchingGroupId(void)
    {
        MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
        MHSI_API_INPUT_EVENT_EX input_event;
        MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[SIM_EXAMPLE_MAX_IN_PARAM_BAGS];
        uint16_t result_count = 0;

        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_GROUP_ID;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.int_value = 342u;

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = 1u;

        status = MHSI_API_GetEventResultsCount(&input_event, &result_count);
    }
 *
 *  @endcode
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventResultsCount(
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            uint16_t *result_count);

/******************************************************************************
 *  Function Name : MHSI_API_ComputeSingleResultMemorySize
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          request_fields - fields to be included in result
 *
 *
 *  @param[out]         memory_size - size calculated by MHSI based on the
 *                                    request fields, by this client shall know
 *                                    and allocate a chunk of memory per result,
 *                                    if 'n' results are required, client has to
 *                                    allocate 'n' times the size.
 *                                    When making a query, the client provides a
 *                                    pointer to this memory.
 *                                    This chunk shall be used by MHSI to store
 *                                    the results so that client can
 *                                    retrieve them later.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Some error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               No change in MHSI state
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ComputeSingleResultMemorySize(
                            const MHSI_API_MEMORY_COMPUTATION_INPUTS *request_fields,
                            uint32_t *memory_size);


/******************************************************************************
 * Function Name : MHSI_API_ServiceGroupListCreate
 *****************************************************************************/
/*!
 * @brief               This interface will create a list of service groups based upon
 *                      certain criteria e.g. certain information about the service groups
 *                      matching a service group type in the ServiceGroup table in service DB.
 *                      The aim of the API is to facilitate iterator like functionality
 *                      to its clients, for this purpose a DB query shall be prepared and
 *                      executed and results shall be retrieved by client using another API
 *                      MHSI_API_ServiceGroupListRetrieve & DB shall be reset/finalize upon
 *                      client's request.
 *                      Client should call MHSI_API_ServiceGroupListDestroy as soon as all the
 *                      results are retrieved so that DB can be unlocked.
 *
 * @param[in]           service_group_criteria - input fields based upon the service to be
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
MHSI_API_STATUS MHSI_API_ServiceGroupListCreate(const MHSI_API_INPUT_SERVICE_GROUP_LIST *service_group_criteria,
                                                MHSI_API_LIST_HANDLE                    *list_handle);


/******************************************************************************
 * Function Name : MHSI_API_ServiceGroupListRetrieve
 *****************************************************************************/
/*!
 * @brief               This interface will fetch the next 'N' results from the list created
 *                      using MHSI_API_ServiceGroupListCreate. Client will retrieve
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
 * @param[out]          service_group_info - output holding the service group(s) information. The param bag
 *                                     contains the requested info.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - no results found.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceGroupListCreate has been successful for the given list.
 *                      Clients should allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 * @post                Requested information retrieved successfully.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceGroupListRetrieve(MHSI_API_LIST_HANDLE list_handle,
                                                  MHSI_API_LIST_RETRIEVAL_DIRECTION direction,
                                                  MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE *retrieval_criteria,
                                                  MHSI_API_OUTPUT_SERVICE_GROUP_INFO *service_group_info);

/******************************************************************************
 * Function Name : MHSI_API_ServiceGroupListDestroy
 *****************************************************************************/
/*!
 * @brief               This API releases all the resources required to obtain the
 *                      results using MHSI_API_ServiceGroupListCreate i.e. reset/finalize DB.
 *
 * @param[in]           list_handle - input - handle to identify the service group list.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceGroupListCreate has been successful for the given list.
 *
 * @post                DB is finalized and all the resources are freed up.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceGroupListDestroy(MHSI_API_LIST_HANDLE list_handle);


/******************************************************************************
*  Function Name : MHSI_API_GetLastEventResultWithOffset
*****************************************************************************/
/*!
*  @brief              This interface will fetch the last event among the search results.
*                      Search shall be based upon "input criteria" and "number of events expected" provided by caller.
*                      If there are no sufficient result as expected (i.e. not as "number of expected result") then the
*                      last event from the result set shall be returned else the Nth event based upon "number of event
*                      expected" shall be returned ignoring all further results.
*                      MHSI shall not perform any explicit ordering on the result set, the results shall be same as returned by
*                      SQL Query therefore finding last event shall be just through iterating over results.
*                      This is NOT supported for search based upon group id, event ref, content ref or show id.
*
*  @param[in]          event_criteria - various input filters to request
*                                       for result count.
*  @param[out]         basic_evt_info - basic event information for the last event in
*                                       the search result.
*  @param[out]         offset         - offset of the event in the result set.
*
*
*  @return             Returns the status of the request as MHSI_API_STATUS.
*                          possible values are
*                          MHSI_API_STATUS_OK - Request executed successfully.
*                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
*                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
*                          MHSI_API_STATUS_FEATURE_NOT_SUPPORTED - if input parameters is one among below
*                                 MHSI_API_IN_PARAM_TYPE_I_GROUP_ID,
*                                 MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF,
*                                 MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF,
*                                 MHSI_API_IN_PARAM_TYPE_I_SHOW_ID.
*
*  @pre                MHSI was initialized and ready.
*                      MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE
*                      has been received for group queries to be made.
*
*****************************************************************************/
MHSI_API_STATUS MHSI_API_GetLastEventResultWithOffset (
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            MHSI_API_EVENT_BASIC_INFO *basic_evt_info,
                            uint16_t *offset);

#ifdef __cplusplus
                            }
#endif

#endif /* __INC_API_MHSI_EVENT_EXT__ */

