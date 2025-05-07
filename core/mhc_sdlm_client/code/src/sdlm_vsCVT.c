/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHC SDLM Client
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : sdlm_vsCVT.c
*  Author              : Keerthana rupanagudi
*  Originated          : 2/12/2016
*
*  Description         :This file has functions to create vsCVT message.
*
******************************************************************************/

/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_common.h"

/* API Includes */
#include "apimhc.h"

/* Intermodule Includes */
#include "sdlm_internal.h"
#include "sdlm_appinfo.h"
#include "sdlm_parsepait.h"
#include "sdlm_vsCVT.h"

/* Intramodule Includes */
#include "sdlm_log.h"

/* sdlm context */
extern SYSTEMUTIL_CTX_Context g_sdlm_thread_context;

static ULONG SDLM_CreatevsCVTJSONObject(SYSTEMUTIL_JSON_Item root_object,APPLICATION_INFO *app_info);
static char* SDLM_ConvertJSONObjectToString(SYSTEMUTIL_JSON_Item root_object);
static SYSTEM_STATUS SDLM_FreeJsonObject(SYSTEMUTIL_JSON_Item root_object);
static SYSTEM_STATUS vsCVT_CreateJSONString(SYSTEMUTIL_JSON_Item  root_object,char* item_name,char* item_val);
static SYSTEM_STATUS vsCVT_AddJsonString(SYSTEMUTIL_JSON_Item  root_object,CVT_REQUEST_PARAM_TYPE cvtparam,char* json_field,APPLICATION_INFO *app_info);

/*
  * Map table to vsCVT request params as JSON object items and create vsCVT Json Object.
  */

static CVT_JSON_FIELD f_vsCVT_JSON_schema[] =
{
    {"Source",           CVT_REQUEST_PARAM_TYPE_SOURCE,               vsCVT_AddJsonString},
    {"ObjectContent",    CVT_REQUEST_PARAM_TYPE_OBJECT_CONTENT,       vsCVT_AddJsonString},
    {"Name",             CVT_REQUEST_PARAM_TYPE_PACKAGE_NAME,         vsCVT_AddJsonString},
    {"Version" ,         CVT_REQUEST_PARAM_TYPE_PACKAGE_VERSION,      vsCVT_AddJsonString},
    {"Identifier",       CVT_REQUEST_PARAM_TYPE_PACKAGE_ID,           vsCVT_AddJsonString},
    {"FileURI",          CVT_REQUEST_PARAM_TYPE_FILEURI,              vsCVT_AddJsonString},
    {"PlatformVersion",  CVT_REQUEST_PARAM_TYPE_PLATFORMVERSION,      vsCVT_AddJsonString},
    {"PackageAction",    CVT_REQUEST_PARAM_TYPE_PACKAGE_ACTION,       vsCVT_AddJsonString},
    {"DownloadAction",   CVT_REQUEST_PARAM_TYPE_DOWNLOAD_ACTION,      vsCVT_AddJsonString}
};


/*****************************************************************************
 *  Function Name : SDLM_Create_vsCVTJSONMsg
 ****************************************************************************/
 /*!
 * @brief        This function creates vsCVT JSON message.
 *
 * @param[in]....Pointer of application information structure that is created
 *               from parsing the PAIT.xml.
 *
 * @return      char pointer of vsCVT JSON message
 *
 *****************************************************************************/

char* SDLM_Create_vsCVTJSONMsg(APPLICATION_INFO *app_info)
{
    SYSTEM_STATUS system_status      = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    char*  cvt_json_string           = NULL;
    SYSTEMUTIL_JSON_Item root_object = 0;
    ULONG  cvt_json_field_count      = 0;
    ULONG  no_fields                 = 0;

    SDLM_DECLARE_FUNCTION("SDLM_Create_vsCVTJSONMsg");

    root_object = SYSTEMUTIL_JSON_Item_CreateObject(g_sdlm_thread_context);
    cvt_json_field_count = sizeof(f_vsCVT_JSON_schema)/sizeof(CVT_JSON_FIELD);

    if ( NULL != root_object )
    {
        no_fields = SDLM_CreatevsCVTJSONObject(root_object,app_info);
        SDLM_LOG_APP(("no of fields in vsCVT message %d ",no_fields));
        if ( no_fields == cvt_json_field_count )
        {
            cvt_json_string = SDLM_ConvertJSONObjectToString(root_object);
        }
        else
        {
            SDLM_LOG_ERROR(("The mandatory fields are missing in cvtMsg"));
        }

        system_status = SDLM_FreeJsonObject(root_object);
        if ( system_status != SYSTEMUTIL_STATUS_OK )
        {
            SDLM_LOG_ERROR(("failed to delete items in the cvtMsg"));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("failed to create root object"));
    }

    return cvt_json_string ;
}


/*****************************************************************************
 *  Function Name : SDLM_CreatevsCVTJSONObject
 ****************************************************************************/
 /*!
 * @brief        This function is creates JSON object from the Application
 *               information Structure and converts it to a string
 *
 * @param[in]....root object and application Info structure
 *
 * @return       System status SYSTEMUTIL_STATUS_INVALID_PARAMETER
 *               (if the json object creation is not successful)
 *               else SYSTEMUTIL_STATUS_OK(if successfull)
 *
 *****************************************************************************/

static ULONG SDLM_CreatevsCVTJSONObject(SYSTEMUTIL_JSON_Item root_object, APPLICATION_INFO *app_info)
{

    SYSTEM_STATUS system_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    CVT_JSON_FIELD *cvt_fields  = NULL;
    uint32_t field_indx         = 0U;
    uint32_t field_count        = 0U;
    ULONG    no_fields          = 0;

    SDLM_DECLARE_FUNCTION("SDLM_CreatevsCVTJSONObject");

    cvt_fields = f_vsCVT_JSON_schema;
    field_count = sizeof(f_vsCVT_JSON_schema)/sizeof(CVT_JSON_FIELD);

    for ( field_indx = 0U; field_indx < field_count;field_indx++ )
    {
        system_status = cvt_fields[field_indx].field_hdlr(root_object,(cvt_fields[field_indx].param_type),(cvt_fields[field_indx].field_name),app_info);
        if ( system_status != SYSTEMUTIL_STATUS_OK )
        {
           SDLM_LOG_ERROR(("Failed to add Json field to root object"));
           break;
        }
       no_fields ++;
       SDLM_LOG_APP(("no of fields in vsCVT message %d ",no_fields));
    }

    return no_fields;
}


/*****************************************************************************
 *  Function Name : SDLM_FreeJsonObject
 ****************************************************************************/
 /*!
 * @brief        This function is used to free the json object created
 *
 * @param[in]....root object
 *
 * @return       System status SYSTEMUTIL_STATUS_INVALID_PARAMETER
 *               (if the json object creation is not successful)
 *               else SYSTEMUTIL_STATUS_OK(if successfull).
 *
 *****************************************************************************/

static SYSTEM_STATUS SDLM_FreeJsonObject(SYSTEMUTIL_JSON_Item root_object)
{

    SYSTEM_STATUS system_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    SDLM_DECLARE_FUNCTION("SDLM_FreeJsonObject");

    if ( NULL != root_object )
    {
        system_status = SYSTEMUTIL_JSON_Item_Delete(root_object);
    }

    return system_status;
}


/*****************************************************************************
 *  Function Name : SDLM_ConvertJSONObjectToString
 ****************************************************************************/
 /*!
 * @brief        This function converts JSON OBJECT to string
 *
 * @param[in]....root object
 *
 * @return       Returns the char * of the JSON object Passed as input.
 *
 *****************************************************************************/

static char* SDLM_ConvertJSONObjectToString(SYSTEMUTIL_JSON_Item root_object)
{

    char*  cvt_json_msg = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_ConvertJSONObjectToString");

    cvt_json_msg = SYSTEMUTIL_JSON_Print(root_object, g_sdlm_thread_context);

    if ( NULL != cvt_json_msg )
    {
        SDLM_LOG_APP(("vsCVT JSON Message is %s ",cvt_json_msg));
    }
    else
    {
        SDLM_LOG_ERROR(("JSON OBJECT IS EMPTY"));
    }

    return cvt_json_msg;
}


/*****************************************************************************
 *  Function Name : vsCVT_CreateJSONString
 ****************************************************************************/
 /*!
 * @brief        This function appends the string items of json object to
 *               root object.
 *
 * @param[in]....root object,Json Item name and the value to be filled in the
 *               Json Item name.
 *
 * @return       System status SYSTEMUTIL_STATUS_INVALID_PARAMETER
 *               (if the json object creation is not successful)
 *               else SYSTEMUTIL_STATUS_OK(if successfull).
 *
 *****************************************************************************/

static SYSTEM_STATUS vsCVT_CreateJSONString(SYSTEMUTIL_JSON_Item root_object,char* item_name,char* item_val)
{
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEM_STATUS system_status    = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    SDLM_DECLARE_FUNCTION("vsCVT_CreateJSONString");

    json_item = SYSTEMUTIL_JSON_Item_CreateString(item_val, g_sdlm_thread_context);

    if ( NULL != json_item )
    {
        system_status = SYSTEMUTIL_JSON_Object_AddItem(root_object,item_name,json_item);
    }
    else
    {
        SDLM_LOG_ERROR(("Empty json field or NULL String or both so failed to create json string"));
    }

    return system_status;
}


/********************************************************************************
 *  Function Name : vsCVT_AddJsonString
 ********************************************************************************/
 /*!
 * @brief        This function takes in the structure of application Information
 *               and based on the param type it maps the respective values for
 *               the JSON items in the JSON schema
 *
 * @param[in]....root object ,application info structure , param request type and
 *               item name that is mapped to vsCVT Json object shema
 *
 * @return       System status SYSTEMUTIL_STATUS_INVALID_PARAMETER
 *               (if the json object creation is not successful)
 *               else SYSTEMUTIL_STATUS_OK(if successfull).
 *
 *******************************************************************************/

static SYSTEM_STATUS vsCVT_AddJsonString(SYSTEMUTIL_JSON_Item  root_object,CVT_REQUEST_PARAM_TYPE cvt_param,char* json_field,APPLICATION_INFO *app_info)
{
    char*                json_str      = NULL;
    SYSTEM_STATUS        system_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    SDLM_DECLARE_FUNCTION("vsCVT_AddJsonString");

    switch (cvt_param)
    {
        case CVT_REQUEST_PARAM_TYPE_SOURCE:
        {
            if ( app_info->signallingData.transportData.protocol == TRANSPORT_PROTOCOL_MHC )
            {
                json_str = (char*)SOURCE_MHC;
                SDLM_LOG_APP(("vsCVT package source is %s ", json_str));
            }
            else if ( app_info->signallingData.transportData.protocol == TRANSPORT_PROTOCOL_HTTP )
            {
                json_str = (char*)SOURCE_HTTP;
                SDLM_LOG_APP(("vsCVT package source is %s ", json_str));
            }
            else if ( app_info->signallingData.transportData.protocol == TRANSPORT_PROTOCOL_HDD )
            {
                json_str = (char*)SOURCE_HDD;
                SDLM_LOG_APP(("vsCVT package source is %s ", json_str));
            }
#ifdef SDLM_FLASH
            else if ( app_info->signallingData.transportData.protocol == TRANSPORT_PROTOCOL_FLASH )
            {
                json_str = (char*)SOURCE_FLASH;
                SDLM_LOG_APP(("vsCVT package source is %s ", json_str));
            }
#endif
            else
            {
                SDLM_LOG_APP(("vsCVT package source is invalid: %s",json_str));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_OBJECT_CONTENT:
        {
            if( app_info->softwareType != NULL )
            {
                json_str = (char*)app_info->softwareType ;
                if ( !strcmp((const char *)json_str,(const char *)TYPE_APPLICATION) )
                {
                    json_str = (char*)CVT_APPLICATION_PKG;
                }
                else if (!strcmp((const char *)json_str,(const char *)TYPE_SYSTEM))
                {
                    json_str = (char*)CVT_SYSTEM_PKG;
                }
                else if (!strcmp((const char *)json_str,(const char *)TYPE_HDD_FORMAT))
                {
                    json_str = (char*)CVT_HDD_FORAMT_PKG;
                }

                SDLM_LOG_APP(("vsCVT package type is %s ", json_str));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT software type is NULL"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_DOWNLOAD_ACTION:
        {
            if( app_info->downloadType!= NULL )
            {
                json_str = (char*)app_info->downloadType;
                if ( !strcmp((const char *)json_str,(const char *)TYPE_IMMEDIATE) )
                {
                    json_str = (char*)CVT_IMMEDIATE;
                }
                else if (!strcmp((const char *)json_str,(const char *)TYPE_BACKGROUND))
                {
                    json_str = (char*)CVT_BACKGROUND;
                }
                SDLM_LOG_APP(("vsCVT package type is %s ", json_str));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT software type is NULL"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_PACKAGE_NAME:
        {
            if ( app_info->editorialData.numNameInfos != 0 )
            {
                if ( app_info->editorialData.names[0].name != NULL)
                {
                    json_str = (char*)app_info->editorialData.names[0].name;
                    SDLM_LOG_APP(("vsCVT package name is %s ", json_str));
                }
            }
            else
            {
                SDLM_LOG_APP(("vsCVT package numNameInfos is 0"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_PACKAGE_VERSION:
        {
            if ( app_info->version != NULL )
            {
                json_str = (char*)app_info->version;
                SDLM_LOG_APP(("vsCVT package version is  %s ", json_str));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT package version is NULL"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_PACKAGE_ID:
        {
            if ( app_info->appID != NULL )
            {
                json_str =(char*)app_info->appID;
                SDLM_LOG_APP(("vsCVT package Id is[%s] ", app_info->appID));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT package Id is NULL"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_FILEURI:
        {
            if ( app_info->signallingData.transportData.URI != NULL )
            {
                json_str = (char*)app_info->signallingData.transportData.URI;
                SDLM_LOG_APP(("vsCVT File URI is %s ", json_str));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT File URI is NULL"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_PLATFORMVERSION:
        {
            if ( app_info->dependsData.platformVersion != NULL )
            {
                json_str = (char*)app_info->dependsData.platformVersion;
                SDLM_LOG_APP(("vsCVT PlatformVersion is %s ", json_str));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT PlatformVersion is NULL"));
            }
        }
        break;
        case CVT_REQUEST_PARAM_TYPE_PACKAGE_ACTION:
        {
            if ( app_info->action == APP_PACKAGE_ACTION_INSTALL )
            {
                json_str = (char*)PACKAGE_ACTION_INSTALL;
                SDLM_LOG_APP(("vsCVT Package Action is %s ", json_str));
            }
            else if ( app_info->action == APP_PACKAGE_ACTION_UNINSTALL )
            {
                json_str = (char*)PACKAGE_ACTION_UNINSTALL;
                SDLM_LOG_APP(("vsCVT Package Action is %s ", json_str));
            }
            else if ( app_info->action == APP_PACKAGE_ACTION_DESTROY )
            {
                json_str = (char*)PACKAGE_ACTION_DESTROY;
                SDLM_LOG_APP(("vsCVT Package Action is %s ", json_str));
            }
            else
            {
                SDLM_LOG_APP(("vsCVT action is unknown"));
            }

        }
        break;
        default:
            break;
        }

    if (( json_field != NULL )&&( json_str != NULL ))
    {
        system_status = vsCVT_CreateJSONString(root_object,json_field,json_str);
    }

    return system_status;
}


