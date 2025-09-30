/*
      Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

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

#define JSON_HEADER_FIELD_TOTAL           "total"
#define JSON_ERROR_FIELD_ERROR            "error"
#define JSON_ERROR_FIELD_CODE             "code"
#define JSON_ERROR_FIELD_SOURCE           "source"
#define JSON_ERROR_FIELD_DESCRIPTION      "descriptions"
#define JSON_ERROR_FIELD_MESSAGE          "message"
#define JSON_FIELD_LINKS                  "_links"
#define JSON_FIELD_LINK_SELF              "self"
#define JSON_FIELD_LINK_PARENT            "parent"
#define JSON_FIELD_LINK_HREF              "href"
#define JSON_FIELD_LINK_METHOD            "method"
#define JSON_FIELD_LINK_TEMPLATED         "templated"
#define JSON_FIELD_LINK_PLANNER_EVT       "plannerEvent"
#define JSON_FIELD_LINK_EVT_BOOKING       "eventBooking"
#define JSON_FIELD_LINK_PLAY_URL          "playUrl"
#define JSON_FIELD_LINK_PLAY_SESSION_URL  "playSession"
#define JSON_FIELD_LINK_EVT_REMINDER      "reminderEvent"
#define JSON_FIELD_LINK_DOWNLOAD_URL      "download"
#define JSON_FIELD_LINK_CHANNEL           "channel"
#define JSON_FIELD_LINK_SEASON_TRANSCODE  "seasonTranscodeBooking"
#define JSON_FIELD_LINK_FAVORITES_ADD     "favorites_add"
#define JSON_FIELD_LINK_FAVORITES_REMOVE  "favorites_remove"
#define JSON_FIELD_LINK_LOCK              "lock"
#define JSON_FIELD_LINK_UNLOCK            "unlock"

/* common error fields */
#define JSON_FIELD_ERROR_ID                 "id"
#define JSON_FIELD_ERRORS                   "errors"
#define JSON_FIELD_ERROR_DISPLAY_MESSAGE    "displayMessage"
#define JSON_FIELD_ERROR_DATA               "data"

#define JSON_FIELD_PROPERTIES               "properties"


/* URL formation utilities */
#define FORM_CHANNEL_ID_URL(href, channel_id)               sprintf((char *)href, "/channels/%s", (const char*)channel_id)
#define FORM_CONTENT_INSTANCE_ID_URL(href, content_id)      sprintf((char *)href, "/contentInstances/%s", (const char*)content_id)
#define FORM_BOOKING_ID_URL(href, booking_id)               sprintf((char *)href, "/agg/library/bookings/%s", (const char*)booking_id)
#define FORM_TRANSCODE_BOOKING_ID_URL(href,booking_id)      sprintf((char *)href, "/agg/library/transcodebookings/%s", (const char*)booking_id)
#define FORM_REMINDER_ID_URL(href, reminder_id)             sprintf((char *)href, "/agg/library/reminders/%s", (const char*)reminder_id)
#define FORM_PLANNER_FILTER_URL(href, req_param_str)        sprintf((char *)href, "/agg/library/planner?%s", (const char*)req_param_str)
#define FORM_CONTENT_ID_URL(href, content_id)               sprintf((char *)href, "/content/%s", (const char*)content_id)
#define FORM_FAVORITE_URL(href, user_id, channel_id)        sprintf((char *)href, "/userProfiles/%d/settings/favoriteChannels/%s",\
                                                                user_id, (const char*)channel_id)
#define FORM_LOCKED_URL(href, user_id, channel_id)          sprintf((char *)href, "/userProfiles/%d/settings/lockedChannels/%s",\
                                                                    user_id, (const char*)channel_id)
#define FORM_WIFI_STOP_SCAN_URL(href, device_id)            sprintf((char *)href, "/devices/%s/settings/network/wifi/scanning", (const char *)device_id)
#define FORM_WIFI_STOP_JOIN_URL(href, device_id)            sprintf((char *)href, "/devices/%s/settings/network/wifi/connection", (const char *)device_id)
#define FORM_WIFI_STOP_JOIN_URL_WITH_AP(href, device_id, accesspoint_id)            sprintf((char *)href, "/devices/%s/settings/network/wifi/connection/%s", (const char *)device_id, (const char *)accesspoint_id)
#define FORM_WIFI_CANCEL_WPS_REGISTRATION_URL(href, device_id) sprintf((char *)href, "/devices/%s/settings/network/wifi/wpsRegistration", (const char *)device_id)
#define FORM_WIFI_ACCESSPOINTS_URL(self_ref, device_id, mac_address) sprintf((char *)self_ref, "/devices/%s/settings/network/wifi/accessPoints/%s",\
                                                                            (const char*)device_id, (const char*)mac_address)
#define FORM_NETWORK_WIFI_URL(self_ref, device_id) sprintf((char *)self_ref, "/devices/%s/settings/network/wifi",\
                                                                                 (const char*)device_id)
#define FORM_NETWORK_ETHERNET_URL(self_ref, device_id) sprintf((char *)self_ref, "/devices/%s/settings/network/ethernet",\
                                                                                     (const char*)device_id)
#define FORM_CATEGORIES_TYPE_URL(href, category_type)               sprintf((char *)href, "/categories/%s", (const char*)category_type)

/* Common HTTP Methods used by SP & DP */
#define HTTP_REQ_POST       "POST"
#define HTTP_REQ_PUT        "PUT"
#define HTTP_REQ_DELETE     "DELETE"
#define HTTP_REQ_GET        "GET"
#define HTTP_REQ_PATCH      "PATCH"

/* HTTP REQUEST METHODS STRINGS MAX SIZE */
#define MAX_METHOD_LEN      (16)

#define VWSS_SP_CONTENT_TYPE_APPLICATION_JSON ("application/json")

/*Default UserId for SingleUser Env*/
#define DEFAULT_USER_ID (0)

#define DECIMAL_BASE                (10)
#define HEXA_BASE                   (16)

/* ENUM for Forbidden Reason related error codes */
typedef enum FORBIDDEN_REASON_ {
    INT_SERVER_ERROR      = 0,
    METADATA_MISSING      = 1,
    PURCHASE_IS_REQUIRED  = 2,
    REC_NOT_AUTHORIZED    = 3,
    STORAGE_NOT_AVAILABLE = 4,
    SYSTEM_NOT_READY      = 5,
    NOT_ENTITLED          = 6,
    UNMAPPED              = 7
} FORBIDDEN_REASON;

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
    char *additional_header;     /**< additional header field in http response */
} VWS_JSON_Context_t;

typedef struct _VWS_REF_ERROR_INFO_
{
                char *err_id;
                char **err_msg;
                char *displayMessage;
                char *data;
                uint32_t data_value;
                unsigned short err_msg_len;
} VWS_REF_ERROR_INFO;

typedef enum
    _CONVERSION_TYPE
{
        CONVERSION_TYPE_NONE        = 0,
        CONVERSION_TYPE_STRING_TO_JSON = 1,             /** <! packing of string to json */
        CONVERSION_TYPE_DVB_STRING_TO_JSON = 2,        /** <! convert dvb to utf8 string, and packing of the utf8 strnig to json */
        CONVERSION_TYPE_LAST        = 0xff
}CONVERSION_TYPE;

typedef enum
{
    HTTP_UNDEF = 0U,
    HTTP_POST,
    HTTP_GET,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_PATCH
} VWSS_HTTP_METHOD;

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

SYSTEM_STATUS VWS_JSON_AddInt32(VWS_JSON_Context_t *json, int  int32Val);
/** @brief Add a JSON 64bits value
 */
SYSTEM_STATUS VWS_JSON_Add64Bits(VWS_JSON_Context_t *json, xint64_t xint64Val);;

/** @brief Add a JSON double value
 */
SYSTEM_STATUS VWS_JSON_AddDouble(VWS_JSON_Context_t *json, double doubleVal);

/** @brief Add a JSON double value
 */
SYSTEM_STATUS VWS_JSON_AddDouble_With_Format(VWS_JSON_Context_t *json, double doubleVal, const char *format);

/** @brief Add a delimiter ',' to the response
 */
SYSTEM_STATUS VWS_JSON_AddDelimiter(VWS_JSON_Context_t *json);

/** @brief Add a delimiter ',' anywhere to the response with out any condition checking
 */
SYSTEM_STATUS VWS_JSON_AddDelimiterWithOutChecking(VWS_JSON_Context_t*json);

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


/** Format signed Integer property to JSON
 *
 *  prop_name = ....
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] val - value
 *
 * @retval #VWS_STATUS_OK
 */


SYSTEM_STATUS VWS_Format_Int32_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, int val);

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
SYSTEM_STATUS VWS_Handle_Conversions(VWS_JSON_Context_t *json, const char *prop_name, const char *str, CONVERSION_TYPE conversion_type);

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

/** Convert DVB string to utf8 String and format the utf8 string property to JSON
 * Remove Control character from DVB String as per JSON String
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
SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON_Ex(VWS_JSON_Context_t *json, const char *prop_name, const char *str);

/** Format '_links' property to JSON
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] prop_name  -   property name
 * @param[in] href - Actual link
 * @param[in] method - Preferred METHOD to be used
 * @param[in] templated - whether href is a URI TEMPLATE or not.
 *
 * @retval #VWS_STATUS_OK on success
           #VWS_STATUS_FAILED on failure
 */
SYSTEM_STATUS VWS_Format_Link_To_JSON(VWS_JSON_Context_t *json, const char *name, const char *href, const char *method, bool templated);

/** Format 'error format' to JSON
 *
 *  prop_name = "..."
 *
 * @param[in] json  -   JSON formating context
 * @param[in] err_info - error info to append
 *
 * @retval #VWS_STATUS_OK on success
           #VWS_STATUS_FAILED on failure
 */
SYSTEM_STATUS VWS_Format_REF_Error_To_JSON(VWS_JSON_Context_t *json, VWS_REF_ERROR_INFO *err_info);

inline SYSTEM_STATUS VWS_JSON_Prepare_Buffer(VWS_JSON_Context_t *json);

/** encodes the given uri string
 *
 *  prop_name = "..."
 *
 * @param[in] str_Src      -   uri string without encoding
 * @param[in] src_max_len  -   source string max length
 * @param[out] str_encoded - encoded uri string
 *
 * @retval #VWS_STATUS_OK on success
           #VWS_STATUS_INVALID_PARAMETER on invalid input
 */
SYSTEM_STATUS VWS_JSON_URI_Encode(char * str_Src,uint32_t src_max_len, char * str_encoded);

/** Clears the json buffer from old offset till current offset in json context
 * Also resets current offset in Json context with old offset.
 *
 * @param[in] json        -   JSON formating context
 * @param[in] old_offset  -   start offset value in json buffer from where
 *                            we have to clear data
 * @param[in] old_firstItem  -reset firstItem to the old state.
 * @param[in] old_depth  -reset depth to the old state.
 *
 * @retval #VWS_STATUS_OK on success
           #VWS_STATUS_INVALID_PARAMETER on invalid input
           #VWS_STATUS_ERROR on memset fails
 */
SYSTEM_STATUS VWS_JSON_ClearJsonBufferFromOffset
                            (VWS_JSON_Context_t *json, uint32_t old_offset,
                            bool old_firstItem, uint32_t old_depth);

/** send_http_response triggers response callback  with the status
 *code and json format text.  This method can be used in both DP & SP components
 * @param[in] resp_cb        -   http response callback
 * @param[in] user_data  -   parameter passed to response callback
 * @param[in] http_status_code  -   Http status code for response
 * @param[in] respBuffer  -   buffer to store the text message about http status code
 * @param[in] additionalHeader  -    Additional header info
 * @retval  - return status
 */

SYSTEM_STATUS VWS_JSON_SendHttpResponse(void *resp_cb, void *user_data,
                                uint16_t                        http_status_code,
                                char                           *respBuffer,
                                char                           *additionalHeader);


#ifdef __cplusplus
}
#endif

#endif /* VWS_JSON_H */
