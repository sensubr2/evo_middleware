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
#ifndef VWS_JSON_FUSION_H
#define VWS_JSON_FUSION_H

#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "systemstring.h"
#include "systemutil_json.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "vws_platform.h"

#include "vws_json.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Format System String property to JSON
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] str_handle - system string handle
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_System_String_Property_To_JSON(VWS_JSON_Context_t *json,
                                                        const char *prop_name,
                                                        SYSTEMSTRING_Handle str_handle);

/** Format System Locator property to JSON
 *
 *  prop_name : "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] locator_handle - system locator handle
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_System_Locator_Property_To_JSON(VWS_JSON_Context_t *json,
                                                         const char *prop_name,
                                                         SYSTEMLOCATOR_Handle locator_handle);

/** @brief Using C-JSON library to parse JSON body
 *
 *  @param body[in]  -  JSON body
 *  @param bodyLength[in] - JSON body length
 *
 *  @retVal - Pased JSON item
 */
SYSTEMUTIL_JSON_Item VWS_Parse_JSON_Body(const char *body, uint32_t bodyLength);

/** @brief Get an integer  from a json property
 *
 *  @param json_object[in]
 *  @param prop_name[in] - JSON property name
 *  @param intVal[out] - integer value
 *
 *  @retVal #VWS_STATUS_OK - got system locator successfully
 *  @retVal #VWS_STATUS_FAILED - invalid or not found
 */
SYSTEM_STATUS VWS_JSON_Get_Integer(SYSTEMUTIL_JSON_Item json_object,
                                    const char *prop_name,
                                    uint32_t *intVal);

/** @brief Get an bool from a json property
 *
 *  @param json_object[in]
 *  @param prop_name[in] - JSON property name
 *  @param boolVal[out] - bool value
 *
 *  @retVal #VWS_STATUS_OK - got system locator successfully
 *  @retVal #VWS_STATUS_FAILED - invalid or not found
 */
SYSTEM_STATUS VWS_JSON_Get_Bool(SYSTEMUTIL_JSON_Item json_object,
                                 const char *prop_name,
                                 bool *boolVal);

/** @brief Get a system locator from a json property
 *
 *  @param json_object[in]
 *  @param prop_name[in] - JSON property name
 *  @param locator_handle[out] - system locator handle
 *
 *  @retVal #VWS_STATUS_OK - got system locator successfully
 *  @retVal #VWS_STATUS_FAILED - invalid or not found
 */
SYSTEM_STATUS VWS_JSON_Get_System_Locator(SYSTEMUTIL_JSON_Item json_object,
                                           const char *prop_name,
                                           SYSTEMLOCATOR_Handle *locator_handle);

/** @brief Get a system date and time from a json property
 *
 *  System date and time format should be:
 *
 *    YYYY-mm-ddTHH:MM:SSZ
 *
 *  @param json_object[in]
 *  @param prop_name[in] - JSON property name
 *  @param timeDate[out] - system time date (seconds since UTC Epoch)
 *
 *  @retVal #VWS_STATUS_OK - got system date and time successfully
 *  @retVal #VWS_STATUS_FAILED - invalid or not found
 */
SYSTEM_STATUS VWS_JSON_Get_System_DateTime(SYSTEMUTIL_JSON_Item json_object,
                                            const char *prop_name,
                                            SYSTEMTIME_TIMEDATE *timeDate);


/** @brief Get a system string from a json property
 *
 *  @param json_object[in]
 *  @param prop_name[in] - JSON property name
 *  @param str_handle[out] - system string handle
 *
 *  @retVal #VWS_STATUS_OK - got system locator successfully
 *  @retVal #VWS_STATUS_FAILED - invalid or not found
 */
SYSTEM_STATUS VWS_JSON_Get_System_String(SYSTEMUTIL_JSON_Item json_object,
                                          const char *prop_name,
                                          SYSTEMSTRING_Handle *str_handle);

/** Format ContentPlayUri from locator
 *
 *  prop_name : "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] locator_handle - system locator handle
 *
 *  @retVal #VWS_STATUS_OK - got system locator successfully
 *  @retVal #VWS_STATUS_FAILED - invalid or not found
 */
SYSTEM_STATUS VWS_Format_ContentPlayUri_From_Locator(VWS_JSON_Context_t *json,
                                            SYSTEMLOCATOR_Handle locator_handle);

/** @brief Format Media Property to JSON
 *
 *  {
 *       uri = "...",
 *       classification = "....",
 *       mimeType = "image/png",
 *  }
 *
 *  @param json[in,out]    -   JSON formatting context
 *  @param prefix          -   prefix to be added to path
 *  @param str_handle      -   string handle to partial uri path
 *  @param classification  -   classification of media
 *  @param width           -   if non-zero, then add width field to json
 *  @param height          -   if non-zero, then add height field to json
 */
SYSTEM_STATUS VWS_Format_Media_Property_To_JSON(VWS_JSON_Context_t *json,
                                                const char *prefix,
                                                SYSTEMSTRING_Handle str_handle,
                                                const char *classification,
                                                int width,
                                                int height);

/** @brief Format current time property to JSON
 *         number of seconds since UTC Epoch, resolution 0.001 second
 *
 *  @param[in] json  -   JSON formating context
 *  @param[in] prop_name  -   property name
 *
 *  @retVal #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_Format_Current_Time_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name);


#ifdef __cplusplus
}
#endif

#endif /* VWS_JSON_FUSION_H */
