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
*  File Name            : apimhsi_common_ext.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         common data structures and API functions with
*                         param bag based approach for information exchange.
*
*******************************************************************************/
#ifndef __INC_API_MHSI_COMMON_EXT__
#define __INC_API_MHSI_COMMON_EXT__

#include "apimhsi_event.h"
#include "systemstring.h"

/*! @file apimhsi_common_ext.h
 *  @brief  API header file for MHSI component.
 *
 *  It exposes common data structures and API functions with
 *  param bag based approach for information exchange.
 */

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */
/* Common Input Parameter Bag Definitions and Types                           */
/* -------------------------------------------------------------------------- */

/*!
 *  @brief  Input request fields specifying various request parameters to
 *          obtain desired event information.
 *          Parameters types associated with these parameters are indicated thus:
 *            I - Integer  (uint32_t)
 *            S - String   (MHSI_API_STRING_DATA)
 *            A - Agregate (MHSI_API_AGGREGATE_DATA)
 *          The type of data stored in MHSI_API_AGGREGATE_DATA.pData
 *          is shown in brackets.
 */
typedef enum MHSI_API_IN_PARAM_TYPE_TAG
{
    MHSI_API_IN_PARAM_TYPE_UNDEF,
    MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE, /*!< 3byte ISO Currency Code */
    MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE,  /*!< 3byte ISO Country Code */
    MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE, /*!< 3byte ISO Language Code */
    MHSI_API_IN_PARAM_TYPE_I_EVENT_ID,          /*!< Event Identifier of an event */
    MHSI_API_IN_PARAM_TYPE_I_START_TIME,        /*!< StartTime to look for events (used for relative search API only) */
    MHSI_API_IN_PARAM_TYPE_I_END_TIME,          /*!< EndTime to restrict lookup (used for relative search API only) */
    MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF,   /*!< EVENT_REF of an event */
    MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF, /*!< CONTENt_REF of an event */
    MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE,       /*!< Title of an event */
    MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID,       /*!< Filter by CurrencyID */
    MHSI_API_IN_PARAM_TYPE_I_GROUP_ID,          /*!< Filter by GroupID of an Event*/
    MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID, /*!< Filter by UPID */
    MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST,       /*!< Filter by service reference (MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST) */
    MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS,     /*!< Service Flags (MHSI_API_IN_PARAM_SERVICE_FLAGS) */
    MHSI_API_IN_PARAM_TYPE_A_GENRE,             /*!< Filter by Genre (MHSI_API_IN_PARAM_GENRE) */
    MHSI_API_IN_PARAM_TYPE_A_START_TIME,        /*!< StartTime to look for events (MHSI_API_IN_PARAM_START_TIME) */
    MHSI_API_IN_PARAM_TYPE_A_END_TIME,          /*!< End time to look for events (MHSI_API_IN_PARAM_END_TIME)*/
    MHSI_API_IN_PARAM_TYPE_I_SHOW_ID,           /*!< Filter by Show ID */
    MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_RETRIEVAL_TYPE,/*!< Filter by #MHSI_API_SERVICE_GROUP_TYPE */
    MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID,  /*!< Filter by Service Group ID */
    MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS, /*!< List of service group IDs (MHSI_API_IN_PARAM_SERVICE_GROUP_IDS) */
    MHSI_API_IN_PARAM_TYPE_A_ALTERNATIVE,       /*!< Criteria to filter alternative events (MHSI_API_IN_PARAM_ALTERNATIVE)*/
    MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT,    /*!< Criteria to filter adult events.
                                                 Doesn't belong to any 'element' type in MHSI_API_IN_PARAM_BAG_PARAMETER.
                                                 Only requires the 'operator' field */
    MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST,  /*!< Filter by service reference (MHSI_API_IN_PARAM_SERVICE_KEY_LIST) */
    MHSI_API_IN_PARAM_TYPE_LASTVALUE
}MHSI_API_IN_PARAM_TYPE;

/*!
 *  @brief  Specifies the conditional operator for a parameter. i.e., for example,
 *          if input parameter is START_TIME, this can be used to inform MHSI
 *          that look for all the events that are greater than the given time.
 */
typedef enum MHSI_API_PARAMETER_OPERATOR_TAG
{
    MHSI_API_PARAMETER_OPERATOR_UNDEF,
    MHSI_API_PARAMETER_OPERATOR_NONE,                       /*!< None */
    MHSI_API_PARAMETER_OPERATOR_EQUAL_TO,                   /*!< Equals to */
    MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO,               /*!< Not equal to */
    MHSI_API_PARAMETER_OPERATOR_GREATER_THAN,               /*!< GreaterThan */
    MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO,   /*!< GreaterThan or Equals */
    MHSI_API_PARAMETER_OPERATOR_LESS_THAN,                  /*!< LessThan */
    MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO,      /*!< LessThan or Equals */
    MHSI_API_PARAMETER_OPERATOR_STARTS_WITH,                /*!< Match string property that starts with given text. currently not supported */
    MHSI_API_PARAMETER_OPERATOR_CONTAINS,                   /*!< Match string property that contains the given text. */
    MHSI_API_PARAMETER_OPERATOR_LASTVALUE
}MHSI_API_PARAMETER_OPERATOR;

/* -------------------------------------------------------------------------- */
/* Common Output Parameter Bag Definitions and Types                          */
/* -------------------------------------------------------------------------- */

/*!
 *  @brief  Specifies the validity of a parameter. i.e., if requested for a
 *          particular request type, MHSI shall set this field whether it is
 *          successfully found or not.
 */
typedef enum MHSI_API_PARAMETER_VALIDITY_TAG
{
    MHSI_API_PARAMETER_VALIDITY_UNDEF,
    MHSI_API_PARAMETER_VALIDITY_VALID,          /*!< Validity as Valid */
    MHSI_API_PARAMETER_VALIDITY_INVALID,        /*!< Validity as Invalid */
    MHSI_API_PARAMETER_VALIDITY_LASTVALUE
}MHSI_API_PARAMETER_VALIDITY;

/*!
 *  @brief  Specifies the result parameters that can be extracted
 *          through #MHSI_API_EVENT_RESULT.
 */
typedef enum MHSI_API_RESULT_PARAM_TYPE_TAG
{
    MHSI_API_RESULT_PARAM_TYPE_UNDEF,
    MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO,            /* Output struct MHSI_API_OUT_PARAM_EVENT_BASIC_INFO    */
    MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE,                 /* Output string of type SYSTEMSTRING */
    MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS,              /* Output struct MHSI_API_OUT_PARAM_EVENT_SYNOPSIS      */
    MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING,             /* Output struct MHSI_API_OUT_PARAM_PARENTAL_RATING     */
    MHSI_API_RESULT_PARAM_TYPE_RECORD_REPLAY,               /* Output struct MHSI_API_OUT_PARAM_RECORD_REPLAY       */
    MHSI_API_RESULT_PARAM_TYPE_PURCHASE_INFO,               /* Output struct MHSI_API_OUT_PARAM_PURCHASE_INFO       */
    MHSI_API_RESULT_PARAM_TYPE_GROUP_INFO,                  /* Output struct MHSI_API_OUT_PARAM_GROUP_INFO          */
    MHSI_API_RESULT_PARAM_TYPE_AUDIO_TYPE,                  /* Output struct MHSI_API_OUT_PARAM_AUDIO_TYPE          */
    MHSI_API_RESULT_PARAM_TYPE_SUBTITLE_TYPE,               /* Output struct MHSI_API_OUT_PARAM_SUBTITLE_TYPE       */
    MHSI_API_RESULT_PARAM_TYPE_CONTENT_FLAGS,               /* Output struct MHSI_API_OUT_PARAM_CONTENT_FLAGS       */
    MHSI_API_RESULT_PARAM_TYPE_COPY_CONTROL_TYPE,           /* Output struct MHSI_API_OUT_PARAM_CONTENT_FLAGS       */
    MHSI_API_RESULT_PARAM_TYPE_EVENT_REF,                   /* Output struct MHSI_API_OUT_PARAM_EVENT_REF           */
    MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF,                 /* Output struct MHSI_API_OUT_PARAM_CONTENT_REF         */
    MHSI_API_RESULT_PARAM_TYPE_CA_INFO,                     /* Output struct MHSI_API_OUT_PARAM_CA_INFO             */
    MHSI_API_RESULT_PARAM_TYPE_IPPV_PRODUCT_ID,             /* Output struct MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID     */
    MHSI_API_RESULT_PARAM_TYPE_SERIES_INFO,                 /* Output struct MHSI_API_OUT_PARAM_SERIES_INFO         */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_TRIPLET,             /* Output struct MHSI_API_SERVICE_REF                   */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID,            /* Output struct MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS   */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS,               /* Output integer MHSI_API_SERVICE_FLAGS                */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI,            /* Output plain string                                  */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_LCN,                 /* Output unsigned integer containing LCN value         */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_KEY,                 /* Output plain string containing Service Key       */
    MHSI_API_RESULT_PARAM_TYPE_SVC_QUERY_RESULT,            /* Output integer (enum MHSI_API_SVC_QUERY_RESULT) */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_TYPE,          /* Output unsigned integer containing Service Group type */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_ID,            /* Output unsigned integer containing Service Group Id  */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_COUNTRY_CODE,  /* Output three byte Service Group Country code */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_NAME,          /* Output plain string containing Service Group Name    */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_DESC,          /* Output plain string containing Service Group Description */
    MHSI_API_RESULT_PARAM_TYPE_ALTERNATIVE_TYPE,            /* Output integer (one of the enum MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE value) */
    MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_URI,             /* Outputs plain string */
    MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_DIMENSION,       /* Outputs struct MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION */
    MHSI_API_RESULT_PARAM_TYPE_EVENT_MARKETING_MSG,         /* Output string of type SYSTEMSTRING */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_STREAMING_POLICY,    /* Output unsigned integer MHSI_API_SERVICE_STREAMING_POLICY */
    MHSI_API_RESULT_PARAM_TYPE_SERVICE_SERVICE_KEY,         /* Output integer service key                                */
    MHSI_API_RESULT_PARAM_TYPE_LASTVALUE
}MHSI_API_RESULT_PARAM_TYPE;



/* -------------------------------------------------------------------------- */
/* Common Parameter Bag Definitions and Types                                 */
/* -------------------------------------------------------------------------- */

/*!
 *  @brief  Structure representing MHSI Plain String, i.e., array of chars
 */
typedef struct MHSI_API_PLAIN_STRING_TAG
{
    uint8_t *string;               /*!< pointer to array of chars */
    uint16_t string_length;     /*!< actual string length */
}MHSI_API_PLAIN_STRING;

/*!
 *  @brief  Specifies the MHSI string type.
 */
typedef enum MHSI_API_STRING_TYPE_TAG
{
    MHSI_API_STRING_TYPE_UNDEF,
    MHSI_API_STRING_TYPE_PLAINSTRING,   /*!< input string is of PlainString */
    MHSI_API_STRING_TYPE_SYSTEMSTRING,  /*!< input string is of SYSTEMSTRING */
    MHSI_API_STRING_TYPE_LASTVALUE
}MHSI_API_STRING_TYPE;


/*!
 *  @brief  Structure representing MHSI String data.
 */
typedef struct MHSI_API_STRING_DATA_TAG
{
    MHSI_API_STRING_TYPE string_type;           /*!< Type of String used */
    union
    {
        MHSI_API_PLAIN_STRING plain_string;     /*!< Plain String */
        SYSTEMSTRING_Handle system_string;   /*!< System String */
    }string_element;
        /*!< union encapsulating string elements
             Note: In case of MHSI_API_STRING_TYPE_SYSTEMSTRING,
                   'system_string' handle is suppose to be destroyed by the client */
}MHSI_API_STRING_DATA;

/*!
 *  @brief  Structure representing some binary/bulk data.
 */
typedef struct MHSI_API_AGGREGATE_DATA_TAG
{
    void *pdata;        /*!< pointer to structure object or binary object */
    uint32_t data_len;  /*!< length of binary content */
}MHSI_API_AGGREGATE_DATA;


/*!
 *  @brief  Structure representing input parameter bag. i.e., a value associated
 *          with any parameter that is represented in its basic datatype.
 */
typedef struct MHSI_API_IN_PARAM_BAG_PARAMETER_TAG
{
    MHSI_API_IN_PARAM_TYPE param_type;      /*!< type of the parameter used */
    MHSI_API_PARAMETER_OPERATOR operator;   /*!< conditional operator, optional
                                                 if not required */
    union
    {
        uint32_t int_value;                 /*!< integer value */
        MHSI_API_STRING_DATA string_data;   /*!< string value */
        MHSI_API_AGGREGATE_DATA aggr_data;  /*!< aggregate value */
    }element;   /*!< union encapsulating basic datatypes of a parameter */
}MHSI_API_IN_PARAM_BAG_PARAMETER;

/*!
 *  @brief  Structure representing output parameter bag. i.e., a value associated
 *          with any parameter that is represented in its basic datatype.
 */
typedef struct MHSI_API_OUT_PARAM_BAG_PARAMETER_TAG
{
    MHSI_API_PARAMETER_VALIDITY validity;   /*!< validity of the parameter, set by
                                             MHSI when obtaining results*/
    MHSI_API_RESULT_PARAM_TYPE result_params;
                                        /*!< result parameters that can be
                                             specified to extract only required
                                             elements */
    union
    {
        uint32_t int_value;             /*!< integer value */
        MHSI_API_STRING_DATA string_data;   /*!< string value */
        MHSI_API_AGGREGATE_DATA aggr_data;  /*!< aggregate value */
    }element;   /*!< union encapsulating basic datatypes of a parameter */
}MHSI_API_OUT_PARAM_BAG_PARAMETER;

#ifdef __cplusplus
                            }
#endif

#endif /* __INC_API_MHSI_COMMON_EXT__ */



