/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_DEVICE_CONFIG_H
#define _CMDC_HEP_DEVICE_CONFIG_H

#include <system_common.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <nds/xstd.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup CMDC_HEP   CMDC_HEP: CMDC_HEP Device Config Functions
 */


/**
    @addtogroup  CMDC_HEP
 * @{
 */
 
/*!
 * @brief
 * Device Property Params
 */
typedef enum
{
    CMDC_HEP_API_DEVICE_PROPERTY_UNDEF,                     /*!< @brief Undefined value */
    CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID,            /*!< @brief HouseHold Id - String*/
    CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID,               /*!< @brief Device Id - String*/
    CMDC_HEP_API_DEVICE_PROPERTY_I_DEVICE_ID_TYPE,          /*!< @brief Device Id Type - Integer. Refer CMDC_HEP_API_DeviceIdType_t */
    CMDC_HEP_API_DEVICE_PROPERTY_LAST                       /*!< @brief Last Property */
}CMDC_HEP_API_DeviceProperty_t;

/*!
 * @brief
 * Device Property Value union.
 */
typedef union
{
    CMDC_HEP_API_BooleanType_t   *bool_values;        /*!< @brief Array of Boolean values */
    uint32_t                     *int_values;         /*!< @brief Array of Integer[<=32] values */
    SYSTEMSTRING_Handle          *str_handles;        /*!< @brief Array of string values */
    SYSTEMLOCATOR_Handle         *sysloc_handles;     /*!< @brief Array of System locator values */
    SYSTEMLANG_ISO639            *syslang_values;     /*!< @brief Array of System lang values */
    SYSTEMTIME_TIMEDATE          *time_values;        /*!< @brief Array of System Time values */
    xint64_t                     *int64_values;       /*!< @brief Array of Integer[64] values */
}CMDC_HEP_API_DevicePropertyValue_t;


/*!
 * @brief
 * Device Info to configure the device.
 */
typedef struct
{
   CMDC_HEP_API_DeviceProperty_t        device_property_id;     /*!< @brief Device property id to represent the type of property. Also it represents the data type of its own. */
   uint32_t                             num_of_device_values;   /*!< @brief Number of device property values  */
   CMDC_HEP_API_DevicePropertyValue_t   device_property_value;  /*!< @brief List of device property values */
}CMDC_HEP_API_DeviceInfo_t;

/*!
 * @brief
 * Device Id Type
 */
typedef enum
{
    CMDC_HEP_API_DEVICE_ID_TYPE_UNDEF,                      /*!< @brief Undefined value */
    CMDC_HEP_API_DEVICE_ID_TYPE_STB_ID,                     /*!< @brief STB Id */
    CMDC_HEP_API_DEVICE_ID_TYPE_CARD_ID,                    /*!< @brief CARD Id */
    CMDC_HEP_API_DEVICE_ID_TYPE_DRM_DEVICE_ID,              /*!< @brief DRM_DEVICE_ID */
    CMDC_HEP_API_DEVICE_ID_TYPE_SYSTEM_DEVICE_ID,           /*!< @brief SYSTEM_DEVICE_ID */
    CMDC_HEP_API_DEVICE_ID_TYPE_LAST                        /*!< @brief Last Property */
}CMDC_HEP_API_DeviceIdType_t;

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_HEP_DEVICE_CONFIG_H */

