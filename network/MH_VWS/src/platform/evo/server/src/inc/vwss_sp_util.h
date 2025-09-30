/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Utility Service Provider
*  Task/Module Name    : SP
*  File Name           : vwss_sp_util.c
*  Author              : vamsi krishna U
*  Originated          : 04-Dec-2013
*
*  Description         : This file provides the utilities required for
*                        service provider
*
******************************************************************************/
#ifndef __VWSS_SP_UTIL_H__
#define __VWSS_SP_UTIL_H__

#include "vwss_sp.h"

#define COMMA_DELIMITER                     ','

#define LONG_INT_TO_STRING(str,num)     sprintf((char *)str,"%lu",num)
#define SHORT_INT_TO_STRING(str,num)    sprintf((char *)str,"%hu",num)

#define STRCMP(x,y)         (strcmp((const char*)x, (const char*)y) == 0)
#define STRNCMP(x,y,z)      (strncmp((const char*)x, (const char*)y, strlen(z)) == 0)
#define STRCMP_N(x,y,z)      (strncmp((const char*)x, (const char*)y, z) == 0)

#define REF_FIELD_CONTENT_IDENTIFIER_ID             "id"
#define REF_FIELD_CONTENT_INSTANCE_ID               "contentInstanceId"
#define REF_FIELD_PLANNEREVENT                      "plannerEvent"
#define REF_FIELD_EVENTBOOKING                      "eventBooking"
#define REF_FIELD_SEASONBOOKING                     "seasonBooking"
#define REF_FIELD_INITIATOR                         "initiator"
#define REF_FIELD_CANCEL_ITEMS                      "cancelItems"

#define IS_ASCII_CHAR(ch) ((0x20 <= ch && ch <= 0x7E))
#define STRING_INFORMATION_NOT_AVAILABLE            "Information is not available"
/*!
 *  @ingroup VWSS UTIL service provider constants
 *  @{
 */
/*! @} */

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetTokenFromPath
 *****************************************************************************/
 /*!
 *  \brief  Will fetch keyword from given string, ignores if first character
 *          is seperator
 *
 *  \param[IN] src_str string to fetch keyword keyeord
 *
 *  \param[IN] seperator to seperate keywords
 *
 *  \param[IN] max_keyword_length to restrict more than keyword size to be copied.
 *
 *  \param[OUT] keyword to store fetched keyword
 *
 *  \return Seperator occurrence count
 *
 *****************************************************************************/
uint16_t VWSS_UTIL_GetTokenFromPath(uint8_t *src_str,
                                    uint8_t seperator,
                                    uint16_t max_keyword_length,
                                    uint8_t *keyword);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetItemValueFromJSON
 *****************************************************************************/
 /*!
 *  \brief This API will get json item value from passed json payload
 *
 *  \param[IN] json_payload which contains json item
 *
 *  \param[IN] get_item item key to search
 *
 *  \return Success/otherwise VWSS_API_STATUS_OK/VWSS_API_STATUS_ERROR
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetItemValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                             const char *get_item,
                                             void *destination);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetTypeSafeItemValueFromJSON
 *****************************************************************************/
 /*!
 *  \brief This API will get json item value from passed json payload if it
 *         matches the 'item_type'.
 *
 *  \param[IN] json_payload which contains json item
 *
 *  \param[IN] get_item item key to search
 *
 *  \param[IN] item_type required item type
 *
 *  \return Success/otherwise VWSS_API_STATUS_OK/VWSS_API_STATUS_ERROR
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetTypeSafeItemValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                                                     const char *get_item,
                                                                     void *destination,
                                                                     SYSTEMUTIL_JSON_Item_Type type);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetBooleanValueFromJSON
 *****************************************************************************/
 /*!
 *  \brief This API will get json item value from passed json payload if it
 *         is of type 'SYSTEMUTIL_JSON_ITEM_TYPE_TRUE' or 'SYSTEMUTIL_JSON_ITEM_TYPE_FALSE'.
 *
 *  \param[IN] json_payload which contains json item
 *
 *  \param[IN] get_item item key to search
 *
 *  \return Success/otherwise VWSS_API_STATUS_OK/VWSS_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetBooleanValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                                                     const char *get_item,
                                                                     uint8_t *destination);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetStringValueFromJSON
 *****************************************************************************/
 /*!
 *  \brief This API will get string value from passed json payload.
 *
 *  \param[IN] json_payload - which contains json item
 *
 *  \param[IN] get_item - item key to search
 *
 *  \param[IN] dest_size - Max size of 'destination' including '\0'
 *
 *  \param[Out] destination - String value of 'get_item' property
 *                           is copied into this.
 *
 *  \return VWSS_API_STATUS_OK - string value retrieved from json_payload and
 *                               copied into destination.
 *          VWSS_API_STATUS_MANDATORY_PARAM_MISSING - 'get_item' not found in
 *                                                    'json_payload'.
 *          VWSS_API_STATUS_INVALID_PARAMETER - input parameters are NULL or 0 or
 *                                            null string value or
 *                                            string value length >= 'dest_size'
 *                                            because of which 'destination' is
 *                                            not '\0' terminated.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetStringValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                                                     const char *get_item,
                                                                     char *destination,
                                                                     size_t dest_size);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetStringUTCTimeInEpochTime
 *****************************************************************************/
 /*!
 *  \brief This API will convert passed string time to Epoch time(uint32_t)
           in milli seconds
 *
 *  \param[IN] time_fomat time formated as string
 *
 *
 *  \return no of milliseconds
 *
 *****************************************************************************/
uint32_t VWSS_UTIL_GetStringUTCTimeInEpochTime(uint8_t *time_format);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetStringUTCDateTimeInEpochTime
 *****************************************************************************/
 /*!
 *  \brief This API will convert String Data-Time["2013-11-13T014:09:00Z"] to
           Epoch time(uint32_t) in milli seconds
 *
 *  \param[IN] date_time date and time formated as string
 *
 *
 *  \return no of milliseconds
 *
 *****************************************************************************/
uint32_t VWSS_UTIL_GetStringUTCDateTimeInEpochTime(char *date_time);

/******************************************************************************
 *  Function Name : VWSS_UTIL_CreateRequestParams
 *****************************************************************************/
 /*!
 *  \brief          creates a copy of request_params
 *
 *  \param[IN]      in_params
 *
 *  \param[OUT]     out_params
 *
 *  \return         SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_CreateRequestParams(VWSS_SP_REQUEST_PARAMS *in_params,
                VWSS_SP_REQUEST_PARAMS** out_params);

/******************************************************************************
 *  Function Name : VWSS_UTIL_DestroyRequestParams
 *****************************************************************************/
 /*!
 *  \brief          destroys copy of request_params
 *
 *  \param[IN]      request_params
 *
 *  \param[OUT]     None
 *
 *  \return         SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_DestroyRequestParams(
                                        VWSS_SP_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : VWSS_UTIL_Clone
 *****************************************************************************/
 /*!
 *  \brief          Clone memory
 *
 *  \param[IN]      src - memory start pointer.
 *  \param[IN]      size - byte count of memory to be cloned.
 *
 *  \return[OUT]    void * - Cloned new memory address.
 *
 *  \pre            VWS initialization..
 *
 *  \post           New cloned memory is returned.
 *
 *****************************************************************************/
void * VWSS_UTIL_Clone(const void *src, uint32_t size);

/******************************************************************************
 *  Function Name : VWSS_UTIL_strlwc
 *****************************************************************************/
 /*!
 *  \brief          Converts string to lower case
 *
 *  \param[IN]      src_str - source string
 *
 *  \return[OUT]    src_str will be changed to lower case
 *
 *****************************************************************************/
uint8_t * VWSS_UTIL_strlwc (uint8_t *src_str);

/******************************************************************************
 *  Function Name : VWSS_UTIL_InitSystemUtilJson
 *****************************************************************************/
 /*!
 *  \brief          VWSS_UTIL_InitSystemUtilJson
 *
 *  \param[IN]      sysutil_ctx and payload
 *
 *  \return[OUT]    JSON item after parsing..
 *
 *
 *  \post           Initiates system Util json.
 *
 *****************************************************************************/
SYSTEMUTIL_JSON_Item VWSS_UTIL_InitSystemUtilJson(
                                SYSTEMUTIL_CTX_Context         *sysutil_ctx,
                                const char                     *payload);

/******************************************************************************
 *  Function Name : VWSS_UTIL_TermSystemUtilJson
 *****************************************************************************/
 /*!
 *  \brief          VWSS_UTIL_TermSystemUtilJson
 *
 *  \param[IN]      sysutil_ctx.
 *
 *  \return[OUT]    void * - modified sysutil_ctx struct.
 *
 *
 *  \post           VWS util system termination.
 *
 *****************************************************************************/
void VWSS_UTIL_TermSystemUtilJson(SYSTEMUTIL_CTX_Context          *sysutil_ctx);

/******************************************************************************
 *  Function Name : VWS_UTIL_IsValidRequest
 *****************************************************************************/
 /*!
 *  \brief          Validate input params
 *
 *  \param[IN]     Service Provider request params
 *
 *  \return[OUT]    BOOLEAN - TRue/FALSE
 *
 *****************************************************************************/
BOOLEAN VWS_UTIL_IsValidRequest(VWSS_SP_REQUEST_PARAMS *request_params);

/*****************************************************************************
 *  Function Name : VWS_UTIL_ParseRestfulQueryString
 *****************************************************************************/
 /*!
 *  \brief Separate param name and param value from query
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
void VWS_UTIL_ParseRestfulQueryString(const UBYTE *query, USHORT query_len, USHORT *offset,
                                   const UBYTE **name, USHORT *name_len,
                                   const UBYTE **value, USHORT *value_len);

/*****************************************************************************
 *  Function Name : VWS_UTIL_Stringify_String
 *****************************************************************************/
 /*!
 *  \brief removing unescaped strings from url
 *
 *  \param[IN-OUT]
 * url[in]: string without quotos
 * url[out]: string with quotos
 *
 *
 *****************************************************************************/
SYSTEM_STATUS VWS_UTIL_Stringify_String( UBYTE *src );

/*****************************************************************************
 *  Function Name : VWS_UTIL_IsValidLanguageCode
 *****************************************************************************/
 /*!
 *  \brief check and return whether the given language code is valid or not
 *
 *  \param[IN]lang: language code
 *
 *  [out] language code valid status
 *
 *****************************************************************************/
BOOLEAN VWS_UTIL_IsValidLanguageCode(char *lang);

/*****************************************************************************
 *  Function Name : VWS_UTIL_FormRefErrorJson
 *****************************************************************************/
 /*!
 *  \brief: Forms a json error object based on passed error status.
 *
 *  \param[IN]json_resp: buffer to be filled
 *
 *  \param[IN]status   : VWSS api error status
 *
 *
 *  \return VWSS api status
 *
 *****************************************************************************/
SYSTEM_STATUS VWS_UTIL_FormRefErrorJson(VWS_JSON_Context_t *json_resp,
                                              SYSTEM_STATUS status);

/*****************************************************************************
 *  Function Name : VWS_UTIL_FormRefErrorJsonEx
 *****************************************************************************/
 /*!
 *  \brief: Forms a json error object based on passed error status.
 *
 *  \param[IN]json_resp: buffer to be filled
 *
 *  \param[IN]status   : VWSS api error status
 *
 *  \param[IN]data   : VWSS error info data buffer
 *
 *  \param[IN]data   : VWSS error info data value
.*
 *  \return VWSS api status
 *
 *****************************************************************************/
    SYSTEM_STATUS VWS_UTIL_FormRefErrorJsonEx(VWS_JSON_Context_t *json_resp,
                                              SYSTEM_STATUS status, char *data,
                                              uint32_t *data_value);

/*****************************************************************************
 *  Function Name : VWSS_UTIL_MapDpToVwsApiStatus
 *****************************************************************************/
 /*!
 *  \brief: Translates a Data Provider API status to a corresponding
 *          Service Provider VWS API status.
 *
 *  \param[IN]data_provider_status: status as defined in dp_api.h
 *
 *  \return Service Provider status.as defined in vwss_api_types.h
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_MapDpToVwsApiStatus(SYSTEM_STATUS data_provider_status);

/*****************************************************************************
 *  Function Name : VWSS_UTIL_MapLangCodeToLanguageName
 *****************************************************************************/
 /*!
 *  \brief: Maps ISO639 language code to actual Language name
 *
 *  \param[IN]lang_code: ISO639 language code
 *
 *  \param[OUT]language_name: mapped language name
 *
 *  \return VWSS api status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_MapLangCodeToLanguageName( UBYTE *lang_code, UBYTE *language_name);

/*****************************************************************************
 *  Function Name : VWSS_UTIL_IsLangCodeAvailable
 *****************************************************************************/
 /*!
 *  \brief: Checks ISO639 language code available in the list
 *
 *  \param[IN]lang_code: ISO639 language code
 *
 *  \param[OUT]is_available: TRUE/FALSE
 *
 *  \return VWSS api status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_IsLangCodeAvailable( UBYTE *lang_code, BOOLEAN *is_available);

/*****************************************************************************
 *  Function Name : VWS_UTIL_FormVSOErrorJson
 *****************************************************************************/
 /*!
 *  \brief: Forms a json error object based on passed error status.
 *
 *  \param[IN]json_resp: buffer to be filled
 *
 *  \param[IN]status   : VWSS api error status
 *
 *
 *  \return VWSS api status
 *
 *****************************************************************************/
SYSTEM_STATUS VWS_UTIL_FormVSOErrorJson(VWS_JSON_Context_t *json_resp, SYSTEM_STATUS err_status);

/******************************************************************************
 *  Function Name : VWSS_UTIL_IsAscii
 ******************************************************************************/
 /*!
 *  \brief: Check for valid ASCII chars preesnt in the string
 *
 *  \param[IN] String to be validated
 *
 *  \param[IN] Max length of string to be validated
 *
 *  \return[OUT] BOOLEAN - TRue/FALSE
 *
 ******************************************************************************/
BOOLEAN VWSS_UTIL_IsAscii(UBYTE *src_str, USHORT str_len);

#endif /* __VWSS_SP_UTIL_H__ */

