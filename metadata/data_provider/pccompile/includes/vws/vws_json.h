/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */
#ifndef VWS_JSON_H
#define VWS_JSON_H

#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "vws_platform.h"
#include "vws_util.h"
#include "nds/xstd.h" // for xint64_t

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long long int uint64;

#define JSON_HEADER_FIELD_TOTAL         "total"
#define JSON_ERROR_FIELD_CODE           "code"
#define JSON_ERROR_FIELD_SOURCE         "souce"
#define JSON_ERROR_FIELD_DESCRIPTION    "descriptions"
#define JSON_ERROR_FIELD_MESSAGE        "message"

/** VWS Server JSON Serializing Context */
typedef struct vws_json_content
{
    char *buffer;                /**< Buffer for JSON */
    uint32_t bufSize;            /**< Total buffer size */
    uint32_t offset;             /**< current write offset */
    uint32_t depth;              /**< JSON object/array nest level, used to determine indent */
    bool firstItem;              /**< First Item in an object or array, false then add comma first */
    VWSS_API_restfulResponseCallback respCb; /**< response callback function in VWSC */
    void *userData;              /**< user data of VWSC */
    uint32_t size;               /**< total JSON response size, including those sent */
    uint32_t http_status;        /**< response http status */
} VWS_JSON_Context_t;

typedef enum
    _CONVERSION_TYPE
{
        CONVERSION_TYPE_NONE        = 0,
        CONVERSION_TYPE_STRING_TO_JSON = 1,             /** <! packing of string to json */
        CONVERSION_TYPE_DVB_STRING_TO_JSON = 2,        /** <! convert dvb to utf8 string, and packing of the utf8 strnig to json */
        CONVERSION_TYPE_LAST        = 0xff
}CONVERSION_TYPE;


/** @brief Initialize JSON Context
 */
SYSTEM_STATUS VWS_JSON_Context_Init(VWS_JSON_Context_t *json);

/** @brief Terminate JSON context, free resoure
 */
SYSTEM_STATUS VWS_JSON_Context_Term(VWS_JSON_Context_t *json);

/** @brief Flush JSON buffer, send response to VWSC if possible
 *
 *  @param json - JSON context
 *  @param complete - if JSON response is completed
 */
SYSTEM_STATUS VWS_JSON_Flush_Buffer(VWS_JSON_Context_t *json, bool complete);

/** @brief Set HTTP status for JSON response
 *
 *  @param[in] json - JSON Context
 *  @param[in] http_status  HTTP status code
 */
void VWS_JSON_Set_Http_Status(VWS_JSON_Context_t *json, uint32_t http_status);

/** @brief Free buffer allocated by JSON
 */
SYSTEM_STATUS VWS_JSON_Free_Buffer(void *buffer);

/** @brief begin a new JSON object
 */
SYSTEM_STATUS VWS_JSON_StartObject(VWS_JSON_Context_t *json);

/** @brief end the current JSON object
 */
SYSTEM_STATUS VWS_JSON_EndObject(VWS_JSON_Context_t *json);

/** @brief Begin a new JSON array
 */
SYSTEM_STATUS VWS_JSON_StartArray(VWS_JSON_Context_t *json);

/** @brief End the current JSON array
 */
SYSTEM_STATUS VWS_JSON_EndArray(VWS_JSON_Context_t *json);

/** @brief add a JSON item name
 */
SYSTEM_STATUS VWS_JSON_AddItem(VWS_JSON_Context_t *json, const char *name);

/** @brief Add a JSON string value
 */
SYSTEM_STATUS VWS_JSON_AddString(VWS_JSON_Context_t *json, const char *strVal);

/** @brief Add a JSON boolean value
 */
SYSTEM_STATUS VWS_JSON_AddBool(VWS_JSON_Context_t *json, bool boolVal);

/** @brief Add a JSON Uint32 value
 */
SYSTEM_STATUS VWS_JSON_AddUint32(VWS_JSON_Context_t *json, uint32_t uint32Val);;

/** @brief Add a JSON 64bits value
 */
SYSTEM_STATUS VWS_JSON_Add64Bits(VWS_JSON_Context_t *json, xint64_t xint64Val);;

/** @brief Add a JSON double value
 */
SYSTEM_STATUS VWS_JSON_AddDouble(VWS_JSON_Context_t *json, double doubleVal);

/** @brief Add a JSON double value
 */
SYSTEM_STATUS VWS_JSON_AddDouble_With_Format(VWS_JSON_Context_t *json, double doubleVal, const char *format);

/** Format CMDC header to JSON
 *
 *  header = {
 *        total = ....
 *     }
 *
 * @param[in] json  -   JSON formating context
 * @param[in] totalCount
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_CMDC_Header_To_JSON(VWS_JSON_Context_t *json,
                                             uint32_t totalCount);

/** Format Integer property to JSON
 *
 *  prop_name = ....
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] val - value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Uint32_Property_To_JSON(VWS_JSON_Context_t *json,
                                                 const char *prop_name,
                                                 uint32_t val);

/** Format 64bits property to JSON
 *
 *  prop_name = ....
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] val - value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_64Bits_Property_To_JSON(VWS_JSON_Context_t *json,
                                                 const char *prop_name,
                                                 xint64_t val);

/** Format Bool property to JSON
 *
 *  prop_name = true/false
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] val - value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Bool_Property_To_JSON(VWS_JSON_Context_t *json,
                                               const char *prop_name,
                                               bool val);

/** Format Double property to JSON
 *
 *  prop_name = true/false
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] val - value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Double_Property_To_JSON(VWS_JSON_Context_t *json,
                                                 const char *prop_name,
                                                 double val);

/** Format Double property to JSON
 *
 *  prop_name = true/false
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] val - value
 * @param[in] format - printf format string
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Double_Property_With_Format_To_JSON(VWS_JSON_Context_t *json,
                                                             const char *prop_name,
                                                             double val,
                                                             const char *format);

/** Format String property to JSON
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] str - string value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_String_Property_To_JSON(VWS_JSON_Context_t *json,
                                                 const char *prop_name,
                                                 const char *str);

/** Format PPS TIME/DATE property to JSON
 *
 *  prop_name = "YYYY-MM-DDThh:mm:ssZ"
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] timeDate - second since UTC epoch
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_PPS_TIMEDATE_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name,
                                              uint32_t timeDate);

/** Format PPS Duration property to JSON
 *
 *  prop_name = "hh:mm:ss"
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] duration - duration in milliseconds
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_PPS_Duration_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name,
                                              uint32_t duration);

/** @brief Format a string property to JSON based on enum value and map
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] int_value  -   enum value
 * @param[in] map - mapping between enum value and string
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Enum_String_Property_To_JSON(VWS_JSON_Context_t *json,
                                                      const char *prop_name,
                                                      uint32_t int_value,
                                                      VWS_Enum_String_Map *map);

/** Clear JSON buffer
 *
 *
 * @param[in] json       -   JSON context
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_JSON_Clear_Buffer(VWS_JSON_Context_t *json);

/** Format CMDC header to JSON
 *
 *  header = {
 *        total = ....
 *     }
 *
 * @param[in] json  -   JSON formating context
 * @param[in] totalCount
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Common_Header_To_JSON(VWS_JSON_Context_t *json,
                                              uint32_t totalCount);

/** Format CMDC error to JSON
 *
 *  error = {
 *        code = ....,
 		source = ....,
 		description = ....
 *     }
 *
 * @param[in] json  -   JSON formating context
 * @param[in] ret_status - error value
 * @param[in] error_msg - error msg description
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_CMDC_Error_To_JSON(VWS_JSON_Context_t *json,
                                             const char *code,
											const char *error_msg );

/** Format error to JSON
 *
 *  error = {
 *        code = ....,
          messsage = ....,
 *     }
 *
 * @param[in] json       -   JSON formating context
 * @param[in] ret_status - error value
 * @param[in] code       - error code
 * @param[in] error_msg  - error msg description
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Common_Errors_To_JSON(VWS_JSON_Context_t *json,
                                                const char *code,
                                                const char *error_msg);

/** @brief Add a JSON value
 */
SYSTEM_STATUS VWS_JSON_AddJson(VWS_JSON_Context_t *json, const char *strVal);

/** Format Json property to JSON
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] str - string value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_JSON_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str);

/** Handle the conversions
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] str - string value
 *@param[in] conversion_type - conversion type value
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Handle_Conversions (VWS_JSON_Context_t *json, const char *prop_name, const char *str, CONVERSION_TYPE conversion_type);

/** Convert DVB string to utf8 String and format the utf8 string property to JSON
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] str - DVB string value
 *
 * @retval #VWS_STATUS_OK on success
           #VWS_STATUS_FAILED on failure
 */
SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str);

#ifdef __cplusplus
}
#endif

#endif /* VWS_JSON_H */
