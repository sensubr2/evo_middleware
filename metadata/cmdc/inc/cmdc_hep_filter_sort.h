/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_FILTER_SORT_H
#define _CMDC_HEP_FILTER_SORT_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
  *@addtogroup  CMDC_HEP_Filter_Sort
  *
  @par Overview
    A library to handle Filter and sorting related info
  *@{
*/

/** @brief - ******* FILTER CONFIGURATION *********** */


/*!
 * @brief
 * Filter Parameters for all kinds of HEP request
 */
typedef enum
{
    CMDC_HEP_API_FILTER_S_PURCHASE_ID,                           /*! <@brief - STRING - Purchase Id */
    CMDC_HEP_API_FILTER_S_OFFER_ID,                              /*! <@brief - STRING - Offer ID */
    CMDC_HEP_API_FILTER_S_ASSET_ID,                              /*! <@brief - STRING - Asset ID */
    CMDC_HEP_API_FILTER_I_PURCHASE_STATUS,                       /*! <@brief - INT - Purchase status. Refer #CMDC_HEP_API_PURCHASE_STATUS_ */
    CMDC_HEP_API_FILTER_I_EXPIRATION_STATUS,                     /*! <@brief - INT - Expiration status. Refer #CMDC_HEP_API_EXPIRATION_STATUS_ */
    CMDC_HEP_API_FILTER_SYSTIME_START_DATE,                      /*! <@brief - SYSTIME - Start date of the record */
    CMDC_HEP_API_FILTER_SYSTIME_END_DATE,                        /*! <@brief - SYSTIME - End date of the record */
    CMDC_HEP_API_FILTER_I_PAGE_SIZE,                             /*! <@brief - INT - Maximum number of records to be returned in a page */
    CMDC_HEP_API_FILTER_I_PAGE_NUM,                              /*! <@brief - INT - Number of Page to return from the result set */
    CMDC_HEP_API_FILTER_S_LAST_PURCHASE_RECORD,                  /*! <@brief - STRING - PurchaseID of the last returned record. To continue the paging. */
    CMDC_HEP_API_FILTER_I_BUFFER_SIZE,                           /*! <@brief - INT - Maximum size of payload in bytes */
    CMDC_HEP_API_FILTER_I_FIELD_GROUP,                           /*! <@brief - INT - Defines which group of fields should be returned in the response for Purchase History */
    CMDC_HEP_API_FILTER_LAST                                     /*! <@brief - Last value */
}CMDC_HEP_API_Filter_Params_t;

/**  @brief HEP Sort Types
*/
typedef enum
{
    CMDC_HEP_API_SORT_TYPE_UNDEF = 0,                            /*!< @brief Undefined value */
    CMDC_HEP_API_SORT_TYPE_PURCHASE_DATE,                        /*!< @brief Sort based on purchased date */
    CMDC_HEP_API_SORT_TYPE_START_DATE,                           /*!< @brief Sort based on start date */
    CMDC_HEP_API_SORT_TYPE_EXPIRATION_DATE,                      /*!< @brief Sort based on expiration date */
    CMDC_HEP_API_SORT_TYPE_PRODUCT_NAME,                         /*!< @brief Sort based on product name */
    CMDC_HEP_API_SORT_TYPE_LAST                                  /*!< @brief Last value */
}CMDC_HEP_API_Sort_Type_t;

/** @brief - HEP sort Direction
*/
#define CMDC_HEP_API_SORT_DIRECTION_UNDEF                (0U) /*!< @brief Indicates the sort direction is not required. This is required for CMDC v1 clients. */
#define CMDC_HEP_API_SORT_DIRECTION_ASCENDING            (1U) /*!< @brief Indicates the sort direction is ascending order. */
#define CMDC_HEP_API_SORT_DIRECTION_DESCENDING           (2U) /*!< @brief Indicates the sort direction is descending order. */
#define CMDC_HEP_API_SORT_DIRECTION_LAST                 (3U) /*!< @brief Last value. */

typedef uint32_t CMDC_HEP_API_Sort_Direction_t; /*!< HEP sort direction. Refer #CMDC_HEP_API_SORT_DIRECTION_ */


/*!
 * @brief
 * Union containing array of each datatype, for configuring the filter parameters for the request.
 */

typedef union
{
    CMDC_HEP_API_BooleanType_t *bool_value;        /*!< @brief Array of Boolean values */
    uint32_t                   *int_value;         /*!< @brief Array of Integer[<=32] values */
    SYSTEMSTRING_Handle        *str_handle;        /*!< @brief Array of string values */
    SYSTEMLOCATOR_Handle       *sysloc_handle;     /*!< @brief Array of System locator values */
    SYSTEMLANG_ISO639          *syslang_handle;    /*!< @brief Array of System lang values */
    SYSTEMTIME_TIMEDATE        *time_value;        /*!< @brief Array of System Time values */
    xint64_t                   *int64_value;       /*!< @brief Array of Integer[64] values */
}CMDC_HEP_API_Filter_Sort_Value_t;

/*!
 * @brief
 * Filter Info to configure the filter parameters for the request.
 */

typedef struct
{
   CMDC_HEP_API_Filter_Params_t  filter_param_id;    /*!< @brief Filter parameters. This Filter ID (name) also represents the data type of its own. */

   uint32_t                  num_of_values;          /*!< @brief Number of filter values associated to the union of 'value' */
   CMDC_HEP_API_Filter_Sort_Value_t value;           /*!< @brief List of Filter values */
}CMDC_HEP_API_Filter_Info_t;

/*!
 * @brief
 * Sort Info to configure the sort parameters for the request.
 */

typedef struct
{
   CMDC_HEP_API_Sort_Type_t sort_criteria;           /*!< @brief Sort parameters. This Sort ID (name) also represents the data type of its own. */
   CMDC_HEP_API_Sort_Direction_t sort_direction;     /*!< @brief Sort based on Direction. Will be either Ascending or Descending. Refer CMDC_HEP_API_SORT_DIRECTION_ */
   uint32_t num_of_values;                           /*!< @brief Number of sort values associated to the union of 'value' */
   CMDC_HEP_API_Filter_Sort_Value_t value;           /*!< @brief List of Sort values */
}CMDC_HEP_API_Sort_Info_t;


#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_HEP_FILTER_SORT_H */


