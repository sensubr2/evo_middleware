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
*  Project Name        : Data Provider
*  Task/Module Name    : DP API
*  File Name           : dpa_json_usb_content_listing_resp.c
*  Author              : Supreet Kaur
*  Originated          : 19-Jan-2017
*
*  Description         : This file provides the interfaces for listing/
*                           of usb device folders
*
******************************************************************************/

/* includes */
#include "type.h"
#include "vws_json.h"
#include "sys/stat.h"
#include "dirent.h"
#include "stdio.h"

#include "sqlite3.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"

#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "inc/dpa_json_usb_content_listing.h"
#include "dpa_json_util.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/***************Static Macros*****************************************/
#define DIRLIST_PAGE_SIZE                   (10) /*to be decided and extended for pagination later*/

#ifdef NAME_MAX
    #define MAX_FILE_NAME_LENGTH            NAME_MAX /*Defined as a preprocessor macro in:include/uapi/linux/limits.h as 255 */
#else
    #define MAX_FILE_NAME_LENGTH            (255)
#endif

#ifdef PATH_MAX
    #define MAX_PATH_LENGTH                 PATH_MAX /*Defined as a preprocessor macro in:include/uapi/linux/limits.h as 4096 */
#else
    #define MAX_PATH_LENGTH                 (4096)
#endif

#define IS_DIR(m)                           ((m & 0170000) == 0040000)  /* directory */

#ifdef ENABLE_LEGACY_VSOAPI_SUPPORT
#define DPA_JSON_MALLOC DPA_Malloc
#define DPA_JSON_FREE DPA_Free
#else
#define DPA_JSON_MALLOC DPA_JSON_Malloc
#define DPA_JSON_FREE DPA_JSON_Free
#endif

/***************Enumerations***************************************/
typedef enum _DIR_LIST_ENTRY_TYPE_
{
    DIR_LIST_ENTRY_TYPE_FILE,
    DIR_LIST_ENTRY_TYPE_FOLDER,
}DIR_LIST_ENTRY_TYPE;

/***************Static Constants***************************************/


/***************Static Structures**************************************/
typedef struct _DIR_LIST_ENTRY_T_
{
    DIR_LIST_ENTRY_TYPE type;
    char *name;
    char * path;
    ULONG size;
} DIR_LIST_ENTRY;

typedef struct _DIR_LIST_T_
{
    USHORT count;
    DIR_LIST_ENTRY *entry;
} DIR_LIST;

/* USB related info */
typedef struct _QUERY_LOCATOR_INFO_
{
    /* Can be positive or negative : positive only accepted */
    SHORT offset;
    /* Non zero value 0 < limit < USB_CONTENT_MAX_PAGE_ITEMS_COUNT */
    USHORT limit;
    /* used for self link only */
    UBYTE *folder_name;
    /* used for self link only */
    UBYTE *file_name;
} QUERY_LOCATOR_INFO;

/***************Static Function Declarations****************************/
/*grab the USB contents list for current page and populate local data structure*/
static SYSTEM_STATUS FillUSBContent(char* request_params_path, char* folder_path,
                                                 QUERY_LOCATOR_INFO *query_info,
                                                 VWS_JSON_Context_t* json_resp);

static SYSTEM_STATUS GetFolderContents(char * request_params_path, char* folder_path,
                                              QUERY_LOCATOR_INFO *query_info,
                                              DIR_LIST *dir_list, BOOLEAN *array_object);

/*frame the json response for USB contents list as per file.schema*/
static SYSTEM_STATUS PopulateJSONResponse(char *request_params_path,char *folder_path,
                                                   VWS_JSON_Context_t *json_resp, DIR_LIST *dir_list,
                                                   BOOLEAN *array_object);
/*frame JSON response links*/
static SYSTEM_STATUS AddLinksInResponse(VWS_JSON_Context_t *json_resp, char *self_link,
                                                char *parent_link, char *children_link);
/*free all allocated memory*/
static void CleanupDynamicMemory(DIR_LIST *dir_list);

static SYSTEM_STATUS ParseUSBRequestQueryParams(
                                 DPA_JSON_REQUEST_PARAMS *request_params,
                                 QUERY_LOCATOR_INFO *query_info);

static SYSTEM_STATUS ValidateRequest(DPA_JSON_REQUEST_PARAMS *request_params,
                                     VWS_JSON_Context_t *json_resp);

/*****************************************************************************
 *  Function Name : DPA_JSON_GetUSBContentsList
 *****************************************************************************/
 /*!
 *  \brief This function will frame JSON response from Input params
 *
 *  \param[IN] request_params : Which has filter values to get appropriate JSON response
 *
 *  \param[IN] json_resp : JSON response to be filled
 *
 *  \return         VWSS_API_STATUS_OK - Upon success
 *                  VWSS_API_STATUS_ERROR - Otherwise
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetUSBContentList(DPA_JSON_REQUEST_PARAMS *request_params,
                                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status  = DP_API_STATUS_NOT_OK;
    QUERY_LOCATOR_INFO query_info = {0, USB_CONTENT_LIMIT_DEFAULT_VALUE, NULL, NULL};
    char *request_file_path = NULL;
    char *sub_string = NULL;

    DP_DECLARE_FUNCTION("DPA_JSON_GetUSBContentList");
    DP_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = ValidateRequest(request_params, json_resp)))
    {
        DP_LOG_ERROR(("ValidateRequest failed"));
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
        ParseUSBRequestQueryParams(request_params, &query_info)))
    {
        DP_LOG_ERROR(("ParseUSBRequestQueryParams failed status[0x%x]", status));
        goto Exit;
    }

    if (strstr_s((char*)request_params->path, MAX_PATH_LENGTH, USB_NAME_ROOT, USB_NAME_ROOT_LENGTH,
        &sub_string) != EOK)
    {
        DP_LOG_ERROR(("strstr_s failed "));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    request_file_path = (char *)DPA_JSON_MALLOC(MAX_PATH_LENGTH);
    if (!request_file_path)
    {
        DP_LOG_WARN(("request_file_path malloc failed"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    sprintf(request_file_path, "%s/%s", USB_MOUNT_PATH, sub_string + USB_NAME_ROOT_LENGTH);

    DP_LOG_INFO1(("%s %s %d %s", request_params->path, request_file_path,
                  query_info.offset, sub_string));

    status = FillUSBContent((char*)request_params->path, request_file_path,
                                                  &query_info,
                                                  json_resp);

    DPA_JSON_FREE(request_file_path);
    request_file_path = NULL;

Exit:
    DP_LOG_FN_EXIT(status);
    return status;
}

/***************Global Functions Definitions*****************************************/

/******************************************************************************
 *  Function Name : FillUSBContent
 *****************************************************************************/
 /*!
 *  \brief          An interface to list all USB contents in given path
 *
 *  \param[IN]      request_params_path - the path from request strucutre
 *                      VWSS_SP_REQUEST_PARAMS.It will be used to construct
 *                      _links in the JSON response.
 *
 *  \param[IN]      folder_path - request_params_path be resolved to the
 *                  path of the mounted USB device
 *
 *  \param[IN]      offset - start index of the page requested
 *
 *  \param[OUT]     json_resp as per the file.schema
 *
 *  \return         VWSS_API_STATUS_OK - Upon success
 *                  VWSS_API_STATUS_ERROR - Otherwise
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS FillUSBContent(char* request_params_path, char* folder_path,
                                                 QUERY_LOCATOR_INFO *query_info,
                                                 VWS_JSON_Context_t* json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DIR_LIST dir_list = {0};
    BOOLEAN array_object = TRUE;

    DP_DECLARE_FUNCTION("DPA_JSON_ListUSBContents");
    DP_LOG_FN_ENTRY();

    if (!folder_path ||
        (query_info->limit> USB_CONTENT_MAX_LIMIT_VALUE) ||
        (query_info->offset < 0))
    {
        DP_LOG_ERROR(("Invalid parameters"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    DP_LOG_INFO1(("request_params_path - %s, folder_path - %s, offset = %d",
                    request_params_path, folder_path, query_info->offset));

    status = GetFolderContents(request_params_path, folder_path, query_info, &dir_list, &array_object);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = PopulateJSONResponse(request_params_path, folder_path, json_resp, &dir_list, &array_object);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = DP_API_STATUS_OK;
        }
        else
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    CleanupDynamicMemory(&dir_list);

Exit:
    DP_LOG_FN_EXIT(status);
    return status;
}

/***************Static Functions Definitions*****************************************/
static SYSTEM_STATUS ParseUSBRequestQueryParams(DPA_JSON_REQUEST_PARAMS *request_params,
    QUERY_LOCATOR_INFO *query_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0, param_value_len = 0, query_offset = 0;
    int safec_ret_status = 0;

    DP_DECLARE_FUNCTION("ParseUSBRequestQueryParams");
    DP_LOG_FN_ENTRY();

    /* Initialize with Default "limit" value */
    query_info->limit = USB_CONTENT_LIMIT_DEFAULT_VALUE;
    /* Default: Start from the beginning w.r.t locator */
    query_info->offset = 0;

    DP_LOG_INFO1(("query=%s, len=%u",request_params->query, request_params->query_length));
    if (!request_params->query || !request_params->query_length)
    {
        DP_LOG_FATAL(("Query is NULL/Length is zero Leng:[%d]", request_params->query_length));
        goto Exit;
    }

    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query,
                                          request_params->query_length,
                                          &query_offset,
                                          &param_name, &param_name_len,
                                          &param_value, &param_value_len);
        DP_LOG_INFO1(("len=%u, name=\"%s\", value_len=%u, value=\"%s\"",
                                            param_name_len,
                                            param_name,
                                            param_value_len,
                                            param_value));

        if (!param_value || !param_value_len || !param_name || !param_name_len)
        {
            DP_LOG_WARN(("Unsupported parameters name "));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (USB_IS_PARAM_PRESENT
            (param_name, param_name_len, JSON_FIELD_OFFSET, JSON_FIELD_OFFSET_LENGTH, safec_ret_status))
        {
            if (!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value, &(query_info->offset)))
            {
                DP_LOG_ERROR(("Unsupported param_value_len=%d, param_value=\"%s\"",
                    param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (USB_IS_PARAM_PRESENT(param_name, param_name_len, JSON_FIELD_LIMIT,
                JSON_FIELD_LIMIT_LENGTH, safec_ret_status))
        {
            if (!GET_SHORT_INT_PARAMVALUE(param_value, &(query_info->limit)) ||
                query_info->limit < USB_CONTENT_MIN_LIMIT_VALUE  ||
                query_info->limit > USB_CONTENT_MAX_LIMIT_VALUE)
            {
                DP_LOG_ERROR(("Unsupported len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (USB_IS_PARAM_PRESENT(param_name, param_name_len, JSON_FIELD_DIR, JSON_FIELD_DIR_LENGTH, safec_ret_status))
        {
            query_info->folder_name = (UBYTE *)DPA_JSON_MALLOC(MAX_FILE_NAME_LENGTH);
            if (!(query_info->folder_name))
            {
                DP_LOG_WARN(("dir name malloc failed"));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            if (EOK != memcpy_s(query_info->folder_name, MAX_FILE_NAME_LENGTH, param_value, param_value_len))
            {
                DP_LOG_ERROR(("memcpy_s failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
        else if (USB_IS_PARAM_PRESENT(param_name, param_name_len, JSON_FIELD_FILE, JSON_FIELD_FILE_LENGTH, safec_ret_status))
        {
            query_info->file_name = (UBYTE *)DPA_JSON_MALLOC(MAX_FILE_NAME_LENGTH);
            if (!(query_info->file_name))
            {
                DP_LOG_WARN(("dir name malloc failed"));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            if (EOK != memcpy_s(query_info->file_name, MAX_FILE_NAME_LENGTH, param_value, param_value_len))
            {
                DP_LOG_ERROR(("memcpy_s failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
        else
        {
             DP_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"", param_name_len, param_name));
             status = DP_API_STATUS_INVALID_PARAMETER;
             break;
        }

        DP_LOG_INFO2(("The value if offset %d limit %d",
                query_info->offset,
                query_info->limit));
    } while (query_offset + 1 < request_params->query_length);

Exit:
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetFolderContents(char * request_params_path, char* folder_path,
                                              QUERY_LOCATOR_INFO *query_info,
                                              DIR_LIST *dir_list, BOOLEAN *array_object)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    struct dirent *dent  = NULL;
    SHORT current_index = 0U;
    UBYTE *file_path = NULL;
    DIR *dir_stream = NULL;
    USHORT file_index_in_page = 0U;
    USHORT name_len, file_path_len  = 0U;
    struct stat file_status = {0};
    SHORT offset = query_info->offset;
    USHORT limit = query_info->limit;
    UBYTE *name = (query_info->folder_name != NULL)?query_info->folder_name:query_info->file_name;
    int indicator = 0;

    DP_DECLARE_FUNCTION("GetFolderContents");
    DP_LOG_FN_ENTRY();

    dir_list->entry = NULL;
    dir_stream = opendir(folder_path);
    if (!dir_stream)
    {
        DP_LOG_ERROR(("Failed to open folder: %s", folder_path));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        return status; 
    }

    dir_list->entry = (DIR_LIST_ENTRY *)DPA_JSON_MALLOC(sizeof(DIR_LIST_ENTRY)*limit);
    if (!(dir_list->entry))
    {
        DP_LOG_WARN(("entry path malloc failed"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    file_path = (UBYTE *)DPA_JSON_MALLOC(MAX_PATH_LENGTH);
    if (!file_path)
    {
        DP_LOG_WARN(("file_path malloc failed"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    for (current_index = 0U; file_index_in_page < limit &&
            ((dent = readdir(dir_stream)) != NULL);)
    {
        if (dent->d_name[0] == '.')
        {
            DP_LOG_INFO1(("Skipping hidden file %s ", dent->d_name));
            continue;
        }
        /*skip all files not in current page*/
        DP_LOG_INFO1(("current_index = %d, file_index_in_page = %d ", current_index, file_index_in_page));
        current_index++;
        if (current_index <= offset)
        {
            continue;
        }

        if (NULL != name)
        {
            if (EOK != strcmp_s((char*)name, MAX_FILE_NAME_LENGTH, dent->d_name, &indicator))
            {
                DP_LOG_ERROR(("strcmp_s failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            if (0 != indicator)
            {
                /* go to next file until you find the query set for */
                continue;
            }
        }
        name_len = strnlen_s(dent->d_name, MAX_FILE_NAME_LENGTH);

        if (NULL == (dir_list->entry[file_index_in_page].name = (char *)DPA_JSON_MALLOC(name_len+1)))
        {
            DP_LOG_ERROR(("malloc failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        strcpy_s((char *)dir_list->entry[file_index_in_page].name,MAX_FILE_NAME_LENGTH,
            (const char *)dent->d_name);

        /*concatenate the request params path and file name to arrive at final path of file to create hrefs*/
        snprintf((char *)file_path, MAX_PATH_LENGTH, "%s/%s", (const char *)request_params_path,
            (const char *)dent->d_name);
        file_path_len = strnlen_s((char *)file_path, MAX_FILE_NAME_LENGTH);
        dir_list->entry[file_index_in_page].path = (char *)DPA_JSON_MALLOC(file_path_len+1);
        if (!(dir_list->entry[file_index_in_page].path))
        {
            DP_LOG_ERROR(("folder path malloc failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        strcpy_s((char *)dir_list->entry[file_index_in_page].path,MAX_PATH_LENGTH,
            (const char *)file_path);

        if (EOK != memset_s(file_path, MAX_PATH_LENGTH, 0, MAX_PATH_LENGTH))
        {
            DP_LOG_ERROR(("memset_s failed "));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /*concatenate the path and file name to arrive at final path of file*/
        snprintf((char *)file_path, MAX_PATH_LENGTH, "%s/%s", (const char *)folder_path,
            (const char *)dent->d_name);

        DP_LOG_INFO1(("Final path to file[%d] = %s len %d", file_index_in_page, file_path, MAX_PATH_LENGTH));

        if (stat((const char *)file_path, &file_status) != 0)
        {
            DP_LOG_ERROR(("stat failed"));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (IS_DIR(file_status.st_mode))
        {
            dir_list->entry[file_index_in_page].type = DIR_LIST_ENTRY_TYPE_FOLDER;
            dir_list->entry[file_index_in_page].size = 0;
        }
        else
        {
             dir_list->entry[file_index_in_page].type = DIR_LIST_ENTRY_TYPE_FILE;
             dir_list->entry[file_index_in_page].size = file_status.st_size;
        }
        file_index_in_page++;
        if(NULL != name)
        {
            /* We reached here means the queries file/folder is found */
            DP_LOG_INFO1(("This should not be filled as an array object."));
            *array_object = FALSE;
            break;
        }
    }
    /*update the total number of files read*/
    dir_list->count = file_index_in_page;
    DP_LOG_INFO1(("Total no of files read = %d",dir_list->count));

Exit:
    closedir(dir_stream);
    DPA_JSON_FREE(file_path);
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PopulateJSONResponse(char *request_params_path,char *folder_path,
                                                   VWS_JSON_Context_t *json_resp, DIR_LIST *dir_list,
                                                   BOOLEAN *array_object)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT file_index = 0U;
    char self_link[MAX_PATH_LENGTH] = {0};

    DP_DECLARE_FUNCTION("PopulateJSONResponse");
    DP_LOG_FN_ENTRY();

    do
    {
        if(*array_object)
        {
            /* Fill this only if object is an array */
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_StartObject Failed"));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_USB_DATA)))
            {
                DP_LOG_ERROR(("VWS_JSON_AddItem Failed"));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_StartArray Failed"));
                break;
            }
        }

        for (file_index =0U; file_index < dir_list->count; file_index++)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_AddDelimiter Failed"));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_StartObject Failed"));
                break;
            }

            /*Add ID -> same as path*/
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_ID, (const char *) dir_list->entry[file_index].path)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                break;
            }

            /*Add Type -> file or folder*/
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_TYPE, (DIR_LIST_ENTRY_TYPE_FILE == dir_list->entry[file_index].type)?JSON_USB_FILE:JSON_USB_FOLDER)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                break;
            }

            /*Add file/folder name*/
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_NAME, (const char *) dir_list->entry[file_index].name)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                break;
            }

            /*Add file/folder path*/
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_PATH, (const char *) dir_list->entry[file_index].path)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed"));
                break;
            }

            /*Add size*/
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,JSON_USB_SIZE, dir_list->entry[file_index].size)))
            {
                DP_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
                break;
            }

            snprintf(self_link, MAX_PATH_LENGTH, "%s?%s=%s", request_params_path,
                                    (DIR_LIST_ENTRY_TYPE_FOLDER == dir_list->entry[file_index].type)?JSON_USB_DIR:JSON_USB_FILE,dir_list->entry[file_index].name);


            if (!SYSTEM_STATUS_IS_OK(status = AddLinksInResponse(json_resp, self_link, request_params_path,
                (DIR_LIST_ENTRY_TYPE_FOLDER == dir_list->entry[file_index].type)?dir_list->entry[file_index].path:NULL)))
            {
                DP_LOG_ERROR(("AddLinksInResponse Failed"));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
                break;
            }

        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            if(*array_object)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
                {
                    DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
                    break;
                }
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
                    break;
                }
            }
        }
    }while (0);

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddLinksInResponse(VWS_JSON_Context_t *json_resp, char *self_link, char *parent_link, char *children_link)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DP_DECLARE_FUNCTION("AddLinksInResponse");
    DP_LOG_FN_ENTRY();

    do
    {
        /*Add _links*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_USB_LINKS)))
        {
            DP_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        /*Add self : href*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_USB_SELF)))
        {
            DP_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_HREF, (const char *)self_link)))
        {
            DP_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

        /*Add parent: href*/
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_USB_PARENT)))
        {
            DP_LOG_ERROR(("VWS_JSON_AddItem Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_StartObject Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_HREF, (const char *)parent_link)))
        {
            DP_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }

        /*Add children: href for folders*/
        if (NULL != children_link)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_USB_CHILDREN)))
            {
                DP_LOG_ERROR(("VWS_JSON_AddItem Failed"));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_StartObject Failed"));
                break;
            }

           if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_USB_HREF, children_link)))
           {
               DP_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
               break;
           }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
                break;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndObject Failed"));
            break;
        }
    }while (0);

    DP_LOG_FN_EXIT(status);
    return status;
}

 /*****************************************************************************
 *  Function Name : ValidateRequest
 *****************************************************************************/
 /*!
 *  \brief Function for input validation
 *
 *  \param[IN] request_params: input params
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ValidateRequest(DPA_JSON_REQUEST_PARAMS *request_params,
                                     VWS_JSON_Context_t *json_resp)
{
     SYSTEM_STATUS status = DP_API_STATUS_OK;
    /*Mandatory params validation, In DP we will support only GET http methods*/
    if( !(request_params) ||
        !(request_params->path) ||
        !(request_params->path_length > 0) ||
        !(request_params->response_callback) ||
        !(json_resp))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    return status;
}

static void CleanupDynamicMemory(DIR_LIST *dir_list)
{
    DP_DECLARE_FUNCTION("CleanupDynamicMemory");
    DP_LOG_FN_ENTRY();

    USHORT file_index = 0U;
    for (file_index =0U; dir_list->entry && (file_index < dir_list->count); file_index++)
    {
        DPA_JSON_FREE(dir_list->entry[file_index].path);
        DPA_JSON_FREE(dir_list->entry[file_index].name);

        dir_list->entry[file_index].path = NULL;
        dir_list->entry[file_index].name = NULL;
    }
    DPA_JSON_FREE(dir_list->entry);

    dir_list->entry = NULL;

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
}


