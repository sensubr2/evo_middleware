/******************************************************************************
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

/* standard library includes */
#include "time.h"
/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "locator.h"

#include "apitype.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* SafeC library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* VWSS includes */
#include "vws_json.h"
#include "vws_ref_error.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vws_mem.h"

/* Inter module includes */
#include "vws_common.h"
#include "vwss_common.h"
#include "content_util.h"

#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "vwss_sp_pps.h"
#include "vwss_sp_util.h"
#include "dp_api.h"

#define VWS_FREE(p)             ((NULL != (p)) ? VWS_free((p)) : MEMMAN_API_STATUS_OK)

#define IS_HEX(in) ((in >= 'a' && in <= 'f') || \
                      (in >= 'A' && in <= 'F') || \
                      (in >= '0' && in <= '9'))

/* Value has to increased when more languages are supported */
#define NUM_OF_LANGUAGES_SUPPORTED           (61)

typedef struct iso639_language_map_
{
    const UBYTE *const LanguageName;
    const ISO639 iso639;
} ISO639_LANGUAGE_MAP;

/* As more languages codes are added for mapping, macro value has to be increased */
static const ISO639_LANGUAGE_MAP f_ISO639_Langs[NUM_OF_LANGUAGES_SUPPORTED] = {
    { (UBYTE*)"Arabic",                          {{'a', 'r', 'a'}} },
    { (UBYTE*)"Assamese",                        {{'a', 's', 'm'}} },
    { (UBYTE*)"Batak (Indonesia)",               {{'b', 't', 'k'}} },
    { (UBYTE*)"Bambara",                         {{'b', 'a', 'm'}} },
    { (UBYTE*)"Bengali",                         {{'b', 'e', 'n'}} },
    { (UBYTE*)"Bhojpuri",                        {{'b', 'h', 'o'}} },
    { (UBYTE*)"Burmese",                         {{'b', 'u', 'r'}} },
    { (UBYTE*)"Cantonese",                       {{'y', 'u', 'e'}} },
    { (UBYTE*)"Cantonese",                  {{'c', 'c', 'a'}} },
    { (UBYTE*)"Chinese",                         {{'c', 'h', 'i'}} },
    { (UBYTE*)"Catalan",                         {{'c', 'a', 't'}} },
    { (UBYTE*)"Danish",                          {{'d', 'a', 'n'}} },
    { (UBYTE*)"Dutch",                           {{'d', 'u', 't'}} },
    { (UBYTE*)"English",                         {{'e', 'n', 'g'}} },
    { (UBYTE*)"Estonian",                        {{'e', 's', 't'}} },
    { (UBYTE*)"Finnish",                         {{'f', 'i', 'n'}} },
    { (UBYTE*)"French",                          {{'f', 'r', 'e'}} },
    { (UBYTE*)"French, Middle (ca.1400-1600)",   {{'f', 'r', 'm'}} },
    { (UBYTE*)"French, Old (842-ca.1400)",       {{'f', 'r', 'o'}} },
    { (UBYTE*)"German",                          {{'g', 'e', 'r'}} },
    { (UBYTE*)"German, ISO 639-2/T",             {{'d', 'e', 'u'}} },
    { (UBYTE*)"Georgian",                        {{'g', 'e', 'o'}} },
    { (UBYTE*)"Gujarati",                        {{'g', 'u', 'j'}} },
    { (UBYTE*)"Hindi",                           {{'h', 'i', 'n'}} },
    { (UBYTE*)"Hungarian",                       {{'h', 'u', 'n'}} },
    { (UBYTE*)"Hebrew",                          {{'h', 'e', 'b'}} },
    { (UBYTE*)"Hokkien",                         {{'n', 'a', 'n'}} },
    { (UBYTE*)"Italian",                         {{'i', 't', 'a'}} },
    { (UBYTE*)"Indonesian",                      {{'i', 'n', 'd'}} },
    { (UBYTE*)"Icelandic",                       {{'i', 'c', 'e'}} },
    { (UBYTE*)"Japanese",                        {{'j', 'p', 'n'}} },
    { (UBYTE*)"Kannada",                         {{'k', 'a', 'n'}} },
    { (UBYTE*)"Korean",                          {{'k', 'o', 'r'}} },
    { (UBYTE*)"Latvian",                         {{'l', 'a', 'v'}} },
    { (UBYTE*)"Maori",                           {{'m', 'a', 'o'}} },
    { (UBYTE*)"Mandarin",                        {{'c', 'm', 'n'}} },
    { (UBYTE*)"Mandarin chinese",             {{'c', 'm', 'a'}} },
    { (UBYTE*)"Malayalam",                       {{'m', 'a', 'l'}} },
    { (UBYTE*)"Mongolian",                       {{'m', 'o', 'n'}} },
    { (UBYTE*)"Multiple languages",              {{'m', 'u', 'l'}} },
    { (UBYTE*)"Malay",                           {{'m', 'a', 'y'}} },
    { (UBYTE*)"Marathi",                         {{'m', 'a', 'r'}} },
    { (UBYTE*)"Nepalese",                        {{'n', 'e', 'p'}} },
    { (UBYTE*)"Norwegian",                       {{'n', 'o', 'r'}} },
    { (UBYTE*)"Oriya",                           {{'o', 'r', 'i'}} },
    { (UBYTE*)"Portuguese",                      {{'p', 'o', 'r'}} },
    { (UBYTE*)"Persian, Old (ca. 600-400 B.C.)", {{'p', 'e', 'o'}} },
    { (UBYTE*)"Polish",                          {{'p', 'o', 'l'}} },
    { (UBYTE*)"Persian",                         {{'p', 'e', 'r'}} },
    { (UBYTE*)"Punjabi",                         {{'p', 'a', 'n'}} },
    { (UBYTE*)"Russian",                         {{'r', 'u', 's'}} },
    { (UBYTE*)"Spanish",                         {{'s', 'p', 'a'}} },
    { (UBYTE*)"Swedish",                         {{'s', 'w', 'e'}} },
    { (UBYTE*)"Thai",                            {{'t', 'h', 'a'}} },
    { (UBYTE*)"Telugu",                          {{'t', 'e', 'l'}} },
    { (UBYTE*)"Turkish",                         {{'t', 'u', 'r'}} },
    { (UBYTE*)"Tamil",                           {{'t', 'a', 'm'}} },
    { (UBYTE*)"Tagalog",                         {{'t', 'g', 'l'}} },
    { (UBYTE*)"Vietnamese",                      {{'v', 'i', 'e'}} },
    { (UBYTE*)"Urdu",                            {{'u', 'r', 'd'}} },
    { (UBYTE*)"Ukrainian",                       {{'u', 'k', 'r'}} }
};

/*add error to JSON object for VSO*/
static SYSTEM_STATUS AddVSOErrorInfo(VWS_JSON_Context_t *json_resp, SYSTEM_STATUS err_status);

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
                                    uint8_t *keyword)
{
    uint16_t count = 0;
    uint16_t length_copied = 0;
    if (*src_str == seperator)
    {
        src_str++;
        count++;
    }
    while ((*src_str) && (*src_str != seperator) && (length_copied < max_keyword_length))
    {
        *keyword++ = *src_str++;
        count++;
        length_copied ++;
    }
    *keyword = '\0';
    return count;
}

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
                                             void *destination)
{
    return VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_payload,get_item,destination,SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF);
}

SYSTEM_STATUS VWSS_UTIL_GetTypeSafeItemValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                                                     const char *get_item,
                                                                     void *destination,
                                                                     SYSTEMUTIL_JSON_Item_Type type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;

    VWSS_LOG_FN_ENTRY();

    if (!(json_item = SYSTEMUTIL_JSON_Object_GetItem(json_payload, get_item)))
    {
        VWSS_LOG_ERROR(("invalid payload"));
        return VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    get_type = SYSTEMUTIL_JSON_Item_GetType(json_item);

    if(SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF != type && type != get_type)
    {
        VWSS_LOG_ERROR(("invalid item type"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
    {
        VWSS_LOG_WARN(("unsafe operation, use 'VWSS_UTIL_GetStringValueFromJSON' instead."));
        const char *str = SYSTEMUTIL_JSON_Item_GetString(json_item);
        if (str)
        {   /*cannot use safe c api here because length cannot be found out.
             *A properly initialized 'destination' pointer will initialized
             * to null and strlen(destination) would return 0. To pass length
             * as a parameter, function prototype needs to be changed which
             * would mean updating all calling functions. */
            strcpy((char *)destination, str);
        }
    }
    else if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)
    {
        *(LONG *)destination = SYSTEMUTIL_JSON_Item_GetInt32(json_item);
    }
    else if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_TRUE)
    {
       *(uint8_t *)destination = true; /*SYSTEMUTIL_JSON_Item_GetBool(json_item);*/
    }
    else if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_FALSE)
    {
        *(uint8_t *)destination = false;
    }
    else if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
    {
        * (SYSTEMUTIL_JSON_Item *)destination = json_item;
    }
    else if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
    {
        *(SYSTEMUTIL_JSON_Item *)destination = json_item;
    }
    else
    {
       status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_UTIL_GetBooleanValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                                                     const char *get_item,
                                                                     uint8_t *destination)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;

    VWSS_LOG_FN_ENTRY();

    if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(json_payload, get_item)))
    {
        get_type = SYSTEMUTIL_JSON_Item_GetType(json_item);
        if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_TRUE)
        {
           *destination = (uint8_t)true;
           status = VWSS_API_STATUS_OK;
        }
        else if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_FALSE)
        {
            *destination = (uint8_t)false;
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            status =VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_UTIL_GetStringValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                                                     const char *get_item,
                                                                     char *destination,
                                                                     size_t dest_size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_LOG_FN_ENTRY();

    if(!json_payload || !get_item || !destination || !dest_size)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(json_payload, get_item)))
    {
        const char *str = SYSTEMUTIL_JSON_Item_GetString(json_item);
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        if (str &&  ERR_IS_OK(strcpy_s(destination, dest_size, str)))
#else
        if (str &&  strncpy(destination, str, dest_size) && dest_size < strlen(str))
#endif
        {
             status = VWSS_API_STATUS_OK;
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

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
uint32_t VWSS_UTIL_GetStringUTCTimeInEpochTime(uint8_t *time_format)
{
    uint16_t hrs = 0;
    uint16_t mins = 0;
    uint16_t secs= 0;

    sscanf(time_format, "%hu:%hu:%hu", &hrs, &mins, &secs);
    return (((hrs*60*60) + (mins*60) + secs)*1000);
}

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
uint32_t VWSS_UTIL_GetStringUTCDateTimeInEpochTime(char *date_time)
{
    struct tm tm_var;
    USHORT day = 0;
    USHORT month=0;
    USHORT year=0;
    USHORT hour = 0;
    USHORT minute = 0;
    USHORT second = 0;

    sscanf(date_time, "%hu-%hu-%huT%hu:%hu:%huZ", &year, &month, &day, &hour, &minute,
                                                                        &second);
    tm_var.tm_mday=day;
    tm_var.tm_mon=month-1;
    tm_var.tm_year=year-1900;
    tm_var.tm_hour = hour;
    tm_var.tm_min = minute;
    tm_var.tm_sec = second;
    /* Negative value means that mktime() should (use timezone information and system
    databases to) attempt to determine whether DST is in effect at the specified time.*/
    tm_var.tm_isdst = -1;

    return mktime(&tm_var);
}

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
 *  \pre            None.
 *
 *  \post           request_params is created
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_CreateRequestParams(VWSS_SP_REQUEST_PARAMS *in_params,
                VWSS_SP_REQUEST_PARAMS** out_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_MEM_ALLOC_FAILED;;
    VWSS_SP_REQUEST_PARAMS *params = NULL;

    VWSS_DECLARE_FN();

    if ((NULL == out_params) || (NULL == in_params))
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_INFO(("Illegal argument"));
    }
    else if(NULL == (params = VWS_alloc(sizeof(VWSS_SP_REQUEST_PARAMS))))
    {
        VWSS_LOG_INFO(("CreateRequestParams malloc Failed for params"));
    }
    else if(in_params->payload_length > 0 ?
        (NULL == ((params)->payload =
            VWS_alloc(in_params->payload_length + 1))):0)
    {
        VWSS_LOG_INFO(("CreateRequestParams malloc Failed for payload"));
    }
    else if(in_params->path_length > 0 ?
        (NULL == ((params)->path =
            VWS_alloc(in_params->path_length + 1))):0)
    {
        VWSS_LOG_INFO(("CreateRequestParams malloc Failed for path"));
    }
    else if(in_params->query_length > 0 ?
        (NULL == ((params)->query =
            VWS_alloc(in_params->query_length + 1))):0)
    {
        VWSS_LOG_INFO(("CreateRequestParams malloc Failed for query"));
    }
    else
    {
        if (in_params->payload_length > 0)
        {
            memcpy(params->payload,in_params->payload, in_params->payload_length);
            params->payload[in_params->payload_length] = '\0';
        }
        else
        {
            params->payload = NULL;
        }

        if (in_params->path_length > 0)
        {
            memcpy(params->path,in_params->path, in_params->path_length);
            params->path[in_params->path_length] = '\0';
        }
        else
        {
            params->path = NULL;
        }

        if (in_params->query_length > 0)
        {
            memcpy(params->query,in_params->query, in_params->query_length);
            params->query[in_params->query_length] = '\0';
        }
        else
        {
            params->query = NULL;
        }

        strcpy((char*)params->method,(char*)in_params->method);
        params->user_data = in_params->user_data;
        params->response_callback = in_params->response_callback;
        params->path_length = in_params->path_length;
        params->payload_length = in_params->payload_length;
        params->query_length = in_params->query_length;

        *out_params = params;

        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        VWSS_UTIL_DestroyRequestParams(params);
    }

    return status;
}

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
 *  \pre            None.
 *
 *  \post           request_params is destroyed
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_DestroyRequestParams(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();
    if (NULL == request_params)
    {
        VWSS_LOG_INFO(("Invalid arg"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        return (status);
    }

    if (MEMMAN_API_STATUS_OK == VWS_FREE(request_params->path))
    {
        request_params->path = NULL;
    }
    else
    {
        VWSS_LOG_INFO(("DestroyRequestParams free Failed for path"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (MEMMAN_API_STATUS_OK == VWS_FREE(request_params->query))
    {
        request_params->query = NULL;
    }
    else
    {
        VWSS_LOG_INFO(("DestroyRequestParams free Failed for query"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (MEMMAN_API_STATUS_OK == VWS_FREE(request_params->payload))
    {
        request_params->payload = NULL;
    }
    else
    {
        VWSS_LOG_INFO(("DestroyRequestParams free Failed for payload"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (MEMMAN_API_STATUS_OK != VWS_FREE(request_params))
    {
        VWSS_LOG_INFO(("DestroyRequestParams free Failed for request_params"));
        status = VWSS_API_STATUS_ERROR;
    }

    return status;
}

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
void * VWSS_UTIL_Clone(const void *src, uint32_t size)
{
    void *mclone = NULL;

    VWSS_DECLARE_FN();

    if (NULL != (mclone = VWS_calloc(1, size)))
    {
        memcpy(mclone, src, size);
    }

    VWSS_LOG_INFO(("VWSS_UTIL_Clone status = [%s]", !(mclone) ? "ERROR" : "OK"));

    return mclone;
}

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

uint8_t* VWSS_UTIL_strlwc (uint8_t *src_str)
{
    int i, n;
    do
    {
        if (!src_str)
            break;

        n = strlen(src_str);

        for (i = 0; i < n; i++)
            src_str [i] = (char) tolower ((int) src_str[i]);

        src_str [i] = '\0';
    } while (FALSE);
    return src_str;
}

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
                                const char                     *payload)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    VWSS_LOG_FN_ENTRY();

    if (VWS_STATUS_OK != VWS_ctxGet(sysutil_ctx))
    {
        VWSS_LOG_FATAL(("VWS_ctxGet failed."));
    }
    else if (!(item = SYSTEMUTIL_JSON_Parse(payload, *sysutil_ctx)))
    {
        VWSS_LOG_WARN(("SYSTEMUTIL_JSON_Parse, payload=%s, Contxt: %p",
                       payload, sysutil_ctx));
    }

    return item;
}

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
void VWSS_UTIL_TermSystemUtilJson(SYSTEMUTIL_CTX_Context *sysutil_ctx)
{
    /* Free VWS context if context is valid */
    if ((sysutil_ctx) && (*sysutil_ctx))
    {
        VWS_ctxRelease();
        sysutil_ctx = NULL;
    }
}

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
BOOLEAN VWS_UTIL_IsValidRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    BOOLEAN is_valid = TRUE;

    if( !(request_params) ||
        !(request_params->response_callback) ||
        !(request_params->user_data))
    {
        is_valid = FALSE;
    }

    return is_valid;
}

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
                                   const UBYTE **value, USHORT *value_len)
{
   *name_len = 0;
   *value_len = 0;

   for (; ((*offset) < query_len) && query[*offset]=='&'; (*offset)++); /* skip & */

   *name = query + (*offset);
   for (; (*offset) < query_len && query[*offset] && query[*offset] != '=' && query[*offset] != '&'; (*offset)++, (*name_len)++);

   if (query[*offset] == '=')
   {
      (*offset)++;
      *value = query + (*offset);
      for (; ((*offset) < query_len) && query[*offset] && query[*offset] != '&'; (*offset)++, (*value_len)++);
   }
   else
   {
      (*offset)++;
      *value = 0;
   }
}

/*****************************************************************************
 *  Function Name : VWS_UTIL_Stringify_String
 *****************************************************************************/
 /*!
 *  \brief removing unescaped strings from url
 *
 *  \param[IN]url: string without quotos
 *
 *  [out] string with quotos
 *
 *****************************************************************************/
SYSTEM_STATUS VWS_UTIL_Stringify_String(UBYTE *src)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE temp_buffer[MAX_STRING_LENG] = {0};
    USHORT src_length = strlen(src);

    if(src)
    {
        /* Concating quotos around string Input[HI]  Outpit["HI"] */
        temp_buffer[0] = '\"';
        memcpy(temp_buffer+1, src, src_length);
        temp_buffer[src_length+1]= '\"';

        /* End of string */
        temp_buffer[src_length+2]= '\0';

        strncpy(src,temp_buffer,strlen(temp_buffer)+1);
        status = VWSS_API_STATUS_OK;
    }

    return status;
}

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
BOOLEAN VWS_UTIL_IsValidLanguageCode(char *lang)
{
    BOOLEAN isValidLang = FALSE;
    UBYTE count = 0;

    if (NULL == lang)
        return isValidLang;

    for (; ((count != LANG_CODE_STR_LEN) && (*lang >= 'a') && (*lang <= 'z')); lang++, count++);

    if (count == LANG_CODE_STR_LEN)
    {
        isValidLang = TRUE;
    }

    return isValidLang;
}

SYSTEM_STATUS VWS_UTIL_FormRefErrorJson(VWS_JSON_Context_t *json_resp,
                                              SYSTEM_STATUS status)
{
    return VWS_UTIL_FormRefErrorJsonEx(json_resp, status, NULL, NULL);
}


SYSTEM_STATUS VWS_UTIL_FormRefErrorJsonEx(VWS_JSON_Context_t *json_resp,
                                              SYSTEM_STATUS status,
                                              char *data, uint32_t *data_value)
{
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    VWS_REF_ERROR_INFO err_info = {0};
    char * err_message[1] = {0};

    VWSS_LOG_FN_ENTRY();

    err_info.err_msg_len = (unsigned short)1;
    err_info.err_msg = (char **)&err_message;
    if(json_resp)
    {
        switch (status)
        {
            case VWSS_API_STATUS_INVALID_PARAMETER:
            case VWSS_API_STATUS_URI_UNAVAILABLE:
            case VWSS_API_STATUS_MANDATORY_PARAM_MISSING:
                err_info.err_id = HTTP_400_ERROR_ID_BAD_REQUEST;
                err_message[0] = HTTP_400_ERROR_TEXT_BAD_REQUEST;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;

            case VWSS_API_STATUS_CONTENT_NOT_FOUND:
                err_info.err_id = HTTP_404_ERROR_ID_RESOURCE_NOT_FOUND;
                err_message[0] = HTTP_404_ERROR_TEXT_RESOURCE_NOT_FOUND;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_404);
            break;

            case VWSS_API_STATUS_METHOD_NOT_ALLOWED:
                err_info.err_id = HTTP_405_ERROR_ID_METHOD_NOT_ALLOWED;
                err_message[0] = HTTP_405_ERROR_TEXT_METHOD_NOT_ALLOWED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_405);
            break;

            case VWSS_API_STATUS_CHANNEL_ID_NOT_AVAILABLE:
                err_info.err_id = HTTP_400_ERROR_ID_CHANNEL_ID_NOT_AVAILABLE;
                err_message[0] = HTTP_400_ERROR_TEXT_CHANNEL_ID_NOT_AVAILABLE;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;

            case VWSS_API_STATUS_INSTANCE_ID_NOT_AVAILABLE:
                err_info.err_id = HTTP_400_ERROR_ID_INSTANCE_ID_NOT_AVAIABLE;
                err_message[0] = HTTP_400_ERROR_TEXT_INSTANCE_ID_NOT_AVAILABLE;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;

            case VWSS_API_STATUS_CHANNEL_OR_INSTANCE_ID_MISSING:
                err_info.err_id = HTTP_400_ERROR_ID_CHANNEL_ID_CONTENT_INSTANCE_MISSING;
                err_message[0] = HTTP_400_ERROR_TEXT_CHANNEL_ID_CONTENT_INSTANCE_MISSING;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;

            case VWSS_API_STATUS_PIN_FORMAT_ERROR:
                err_info.err_id = HTTP_400_ERROR_ID_BAD_REQUEST_PIN_FORMAT_ERROR;
                err_message[0] = HTTP_400_ERROR_TEXT_BAD_REQUEST_PIN_FORMAT_ERROR;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;

            case VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED:
            case VWSS_API_STATUS_FORBIDDEN:
                err_info.err_id = HTTP_403_ERROR_ID_OPERATION_NOT_SUPPORTED;
                err_message[0] = HTTP_403_ERROR_TEXT_OPERATION_NOT_SUPPORTED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER:
                err_info.err_id = HTTP_403_ERROR_ID_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER;
                err_message[0] = HTTP_403_ERROR_TEXT_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_SERVICE_UNAVAILABLE:
                err_info.err_id = HTTP_403_ERROR_ID_SYSTEM_NOT_READY;
                err_message[0] = HTTP_403_ERROR_TEXT_SYSTEM_NOT_READY;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_INVALID_PIN:
                err_info.err_id = HTTP_403_ERROR_ID_PIN_INVALID;
                if(data)
                {
                    err_info.data = data;
                    err_info.data_value = *data_value;
                }
                err_message[0] = HTTP_403_ERROR_TEXT_PIN_INVALID;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_PIN_MAX_RETRIES_EXCEEDED:
                err_info.err_id = HTTP_403_ERROR_ID_PIN_MAX_RETRIES_EXCEEDED;
                if(data)
                {
                    err_info.data = data;
                    err_info.data_value = *data_value;
                }
                err_message[0] = HTTP_403_ERROR_TEXT_PIN_MAX_RETRIES_EXCEEDED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_CA_ERROR:
                err_info.err_id = HTTP_403_ERROR_ID_CA_ERROR;
                err_message[0] = HTTP_403_ERROR_TEXT_CA_ERROR;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_FORBIDDEN_NOT_SUBSCRIBED:
                err_info.err_id = HTTP_403_ERROR_ID_NOT_SUBSCRIBED;
                err_message[0] = HTTP_403_ERROR_TEXT_NOT_SUBSCRIBED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS:
                err_info.err_id = HTTP_403_ERROR_ID_RESOURCE_ALREADY_EXIST;
                err_message[0] = HTTP_403_ERROR_TEXT_RESOURCE_ALREADY_EXIST;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_MAX_STREAMING_SESSIONS_USED:
                err_info.err_id = HTTP_403_ERROR_ID_MAX_STREAMING_SESSIONS_REACHED;
                err_message[0] = HTTP_403_ERROR_TEXT_MAX_STREAMING_SESSIONS_REACHED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_MAX_TRANSFER_SESSIONS_USED:
                err_info.err_id = HTTP_403_ERROR_ID_MAX_TRANSFER_SESSIONS_REACHED;
                err_message[0] = HTTP_403_ERROR_TEXT_MAX_TRANSFER_SESSIONS_REACHED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_INVALID_TRANSCODING_PROFILE:
                err_info.err_id = HTTP_400_ERROR_ID_TRANSCODING_PROFILE_INVALID;
                err_message[0] = HTTP_400_ERROR_TEXT_TRANSCODING_PROFILE_INVALID;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;

            case VWSS_API_STATUS_OK_BUT_NO_CONTENT:
                err_info.err_id = HTTP_204_ERROR_ID_NO_CONTENT;
                err_message[0] = HTTP_204_ERROR_TEXT_NO_CONTENT;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_204);
            break;

            case VWSS_API_STATUS_FORMAT_FAILED:
                err_info.err_id = HTTP_500_ERROR_ID_FORMAT_FAILED;
                err_message[0] = HTTP_500_ERROR_TEXT_FORMAT_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_500);
            break;
            case VWSS_API_STATUS_FORMAT_INVALID_PARAM:
                err_info.err_id = HTTP_400_ERROR_ID_BAD_REQUEST_FORMAT_DISK;
                err_message[0] = HTTP_400_ERROR_TEXT_FORMAT_DISK_BAD_PARAM;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            break;
            case VWSS_API_STATUS_FACTORY_RESET_INVALID_PARAM:
                err_info.err_id = HTTP_400_ERROR_ID_BAD_REQUEST_FACTORY_RESET;
                err_message[0] = HTTP_400_ERROR_TEXT_FACTORY_RESET_BAD_PARAM;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;
            case VWSS_API_STATUS_RESET_FACTORY_FAILED:
                err_info.err_id = HTTP_500_ERROR_ID_RESET_FACTORY_FAILED;
                err_message[0] = HTTP_500_ERROR_TEXT_RESET_FACTORY_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_500);
            break;

            case VWSS_API_STATUS_SYSTEM_TIME_NOT_AVAILABLE:
                err_info.err_id = HTTP_403_ERROR_ID_TIME_NOT_AVAILABLE;
                err_message[0] = HTTP_403_ERROR_TEXT_TIME_NOT_AVAILABLE;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_NOT_IN_PVR_MODE:
                err_info.err_id = HTTP_403_ERROR_ID_HDD_DISCONNECTED;
                err_message[0] = HTTP_403_ERROR_TEXT_HDD_DISCONNECTED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_API_STATUS_STANDBY_INVALID_MODE:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_INVALID_MODE;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_INVALID_MODE;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_INVALID_START_TIME:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_INVALID_START_TIME;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_INVALID_START_TIME;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_INVALID_END_TIME:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_INVALID_END_TIME;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_INVALID_END_TIME;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_INVALID_WARNING_PERIOD:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_INVALID_WARNING_PERIOD;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_INVALID_WARNING_PERIOD;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_INVALID_INACTIVE_PERIOD:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_INVALID_INACTIVE_PERIOD;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_INVALID_INACTIVE_PERIOD;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_EQUAL_START_END_TIME:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_EQUAL_START_END_TIME;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_EQUAL_START_END_TIME;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT;
                err_message[0] = HTTP_400_ERROR_TEXT_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT:
                err_info.err_id = HTTP_400_ERROR_ID_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT;
                err_message[0]  = HTTP_400_ERROR_TEXT_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY:
                err_info.err_id = HTTP_400_ERROR_ID_EXCEEDS_ACTIVE_TUNER_AVAILABILITY;
                err_message[0] = HTTP_400_ERROR_TEXT_EXCEEDS_ACTIVE_TUNER_AVAILABILITY;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT:
                err_info.err_id = HTTP_400_ERROR_ID_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT;
                err_message[0] = HTTP_400_ERROR_TEXT_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_FRONTEND_CONFIG_FAILED:
                err_info.err_id = HTTP_400_ERROR_ID_FRONTEND_CONFIG_FAILED;
                err_message[0] = HTTP_400_ERROR_TEXT_FRONTEND_CONFIG_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_EXCEEDS_MAXIMUM_PROFILE_SUPPORT:
                err_info.err_id = HTTP_400_ERROR_ID_EXCEEDS_MAXIMUM_PROFILE_SUPPORT;
                err_message[0] = HTTP_400_ERROR_TEXT_EXCEEDS_MAXIMUM_PROFILE_SUPPORT;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
                break;

            case VWSS_API_STATUS_CONFLICT_IN_CURRENT_REQUEST:
                err_info.err_id = HTTP_409_ERROR_ID_CONFLICT_DETECTED;
                err_message[0] = HTTP_409_ERROR_TEXT_CONFLICT_DETECTED_FOR_CURRENT_REQUEST;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_409);
                break;

            case VWSS_API_STATUS_ERROR:
            case VWSS_API_STATUS_INTERNAL_SERVER_ERROR:
            case VWSS_API_STATUS_UNKNOWN_ERROR:
            case VWSS_API_STATUS_NOT_IMPLEMENTED:
            case VWSS_API_STATUS_MEM_ALLOC_FAILED:
            case VWSS_API_STATUS_SYS_API_FAILED:
            case VWSS_API_STATUS_CLIENT_NOT_REGISTERED:
            case VWSS_API_STATUS_PATH_UNAVAILABLE:
            case VWSS_API_STATUS_UTIL_ERROR:
            case VWSS_API_STATUS_EXCEEDED_COUNT:
            case VWSS_API_STATUS_SAFEC_ERROR:
            case VWSS_API_STATUS_BOOKING_ERROR:
            default:
                err_info.err_id = HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR;
                err_message[0] = HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
                err_info.data = REF_JSON_FIELD_ERROR_CODE;
                err_info.data_value = status;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_500);
            break;
        }

        api_status = VWS_Format_REF_Error_To_JSON(json_resp, &err_info);
    }

    VWSS_LOG_FN_EXIT(api_status);
    return api_status;
}

SYSTEM_STATUS VWSS_UTIL_MapLangCodeToLanguageName(_in_ UBYTE *lang_code, _out_ UBYTE *language_name)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE idx = 0;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
    int ret_status = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    VWSS_LOG_FN_ENTRY();

    if(!lang_code || !language_name)
    {

        VWSS_LOG_INFO((" Map not found for language code [%s] ",lang_code));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        for(idx=0; idx < NUM_OF_LANGUAGES_SUPPORTED; idx++)
        {
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            if(ERR_IS_OK(strcmp_s((const char *)f_ISO639_Langs[idx].iso639.lang,
                sizeof(f_ISO639_Langs[idx].iso639.lang), (const char *)lang_code, &ret_status))
                && (!ret_status))
#else
            if(STRCMP_N(f_ISO639_Langs[idx].iso639.lang, lang_code, sizeof(f_ISO639_Langs[idx].iso639.lang)))
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
            {

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
                strcpy_s((char *)language_name, VWS_TEMP_STRING_LENGTH_32B, (const char *)f_ISO639_Langs[idx].LanguageName);
#else
                strcpy((char *)language_name, (const char *)f_ISO639_Langs[idx].LanguageName);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
                break;

            }
        }

        if(idx == NUM_OF_LANGUAGES_SUPPORTED)
        {
            VWSS_LOG_WARN((" Map not found for language code [%s], so sending lang code as lang name ",lang_code));
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            strcpy_s((char *)language_name, VWS_TEMP_STRING_LENGTH_32B, (const char *)lang_code);
#else
            strcpy((char *)language_name, (const char *)lang_code);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
        }
    }

    VWSS_LOG_INFO(("Language Map code[%s] lang[%s] \n", lang_code, language_name));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_UTIL_IsLangCodeAvailable(_in_ UBYTE *lang_code, _out_ BOOLEAN *is_available)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE idx = 0;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
    int ret_status = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    VWSS_LOG_FN_ENTRY();

    if(!lang_code || !is_available)
    {
        VWSS_LOG_INFO((" language code is NULL "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (TRUE != VWS_UTIL_IsValidLanguageCode((char *)lang_code))
    {
        VWSS_LOG_INFO((" language code [%s] is invalid",lang_code));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        for(idx=0; idx < NUM_OF_LANGUAGES_SUPPORTED; idx++)
        {
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            if(ERR_IS_OK(strcmp_s((const char *)f_ISO639_Langs[idx].iso639.lang,
                                    sizeof(f_ISO639_Langs[idx].iso639.lang),
                                    (const char *)lang_code, &ret_status))
                                    && (!ret_status))
#else
            if(STRCMP_N(f_ISO639_Langs[idx].iso639.lang, lang_code,
                                    sizeof(f_ISO639_Langs[idx].iso639.lang)))
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
            {
                *is_available = TRUE;
                break;
            }
        }

        if(idx == NUM_OF_LANGUAGES_SUPPORTED)
        {
            VWSS_LOG_WARN((" Language code [%s] is not available in the list ",lang_code));
            *is_available = FALSE;
        }
    }

    VWSS_LOG_INFO(("Language code[%s] is %s in the list\n",
                lang_code, *is_available?"Available":"Not Available"));

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_UTIL_MapDpToVwsApiStatus(SYSTEM_STATUS data_provider_status)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_UNKNOWN_ERROR;

    VWSS_LOG_FN_ENTRY();
    switch (data_provider_status)
    {
        case DP_API_STATUS_NOT_OK:
            status = VWSS_API_STATUS_ERROR;
            break;
        case DP_API_STATUS_INVALID_PARAMETER:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        case DP_API_STATUS_NO_DATA:
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        case DP_API_STATUS_INTERNAL_SERVER_ERROR:
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        case DP_API_STATUS_OK:
            status = VWSS_API_STATUS_OK;
            break;
        default:
            status = VWSS_API_STATUS_UNKNOWN_ERROR;
            break;
    }

    VWSS_LOG_INFO(("dp status [0x%x], sp status [0x%x]",data_provider_status, status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWS_UTIL_FormVSOErrorJson(VWS_JSON_Context_t *json_resp, SYSTEM_STATUS err_status)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Clear_Buffer(json_resp)))
        {
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_STRING_ERROR)))
        {
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = AddVSOErrorInfo(json_resp, err_status)))
        {
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            break;
        }
    }while(0);

    return status;

}

static SYSTEM_STATUS AddVSOErrorInfo(VWS_JSON_Context_t *json_resp, SYSTEM_STATUS err_status)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    switch (err_status)
    {
        case VWSS_API_STATUS_ERROR:
        case VWSS_API_STATUS_INTERNAL_SERVER_ERROR:
        case VWSS_API_STATUS_UNKNOWN_ERROR:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_500_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_500);
        break;

        case VWSS_API_STATUS_INVALID_PARAMETER:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_400);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_400_INVALID_PARAM_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_MANDATORY_PARAM_MISSING:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_400);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_400_MISSING_PARAM_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_METHOD_NOT_ALLOWED:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_405);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_405_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_405);
        break;

        case VWSS_API_STATUS_CONTENT_NOT_FOUND:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_404);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_404_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_404);
        break;

        case VWSS_API_STATUS_OK_BUT_NO_CONTENT:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_204);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_204_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_204);
        break;

        default:
            status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500);
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_MESSAGE, VWSS_SP_HTTP_CODE_500_STRING);
            VWS_JSON_Set_Http_Status(json_resp, VWSS_SP_HTTP_CODE_500);
    }

    return status;
}

BOOLEAN VWSS_UTIL_IsAscii(UBYTE *src_str, USHORT str_len)
{
    USHORT count = 0;
    const UBYTE *bytes = src_str;

    if ((NULL == bytes) || (0 == *bytes) || (0 == str_len))
    {
        return FALSE;
    }

    while (*bytes && count < str_len)
    {
        if (IS_ASCII_CHAR(bytes[0]))
        {
            bytes += 1;
            count += 1;
            continue;
        }
        else
        {
            return FALSE;
        }
    }
    return TRUE;
}

