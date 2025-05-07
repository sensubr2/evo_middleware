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
*  File Name           : sdlm_vsCVT.h
*  Author              : Keerthana rupanagudi
*  Originated          : 2/12/2016
*
*  Description         :This file has functions used for creating a CVT message.
*
******************************************************************************/
#ifndef INC_SDLM_VSCVT_MESSAGE
#define INC_SDLM_VSCVT_MESSAGE

#include "sdlm_appinfo.h"
#include "systemutil_json.h"

/* Defines for system and application type */
#define TYPE_APPLICATION "application"
#define TYPE_SYSTEM      "system"
#define TYPE_HDD_FORMAT  "hdd-formatReq"


/* Defines for Immediate or background type */
#define TYPE_IMMEDIATE "immediate"
#define TYPE_BACKGROUND "background"

/* Defines for critical non critical mapped with its type */
#define CVT_IMMEDIATE "critical"
#define CVT_BACKGROUND "non-critical"

/* Defines for Application Package Action used in vsCVT JsonObject */
#define PACKAGE_ACTION_INSTALL "install"
#define PACKAGE_ACTION_UNINSTALL "uninstall"
#define PACKAGE_ACTION_DESTROY "destroy"

/* Defines for application and system packages mapped with respect to application and system type */
#define CVT_APPLICATION_PKG  "app-pkgInfo"
#define CVT_SYSTEM_PKG       "bin"
#define CVT_HDD_FORAMT_PKG   "hdd-formatReq"

/*Define if source is from MHC */
#define SOURCE_MHC "MHC"
/*Define if source is from HTTP */
#define SOURCE_HTTP "HTTP"
/*Define if source is from HDD */
#define SOURCE_HDD "HDD"
#ifdef SDLM_FLASH
/*Define if source is from FLASH */
#define SOURCE_FLASH "FLASH"
#endif

/* List of Parameters that are used to form as field items in vsCVT JsonObject */
typedef enum CVT_REQUEST_PARAM_TYPE_TAG
{
    CVT_REQUEST_PARAM_TYPE_SOURCE,                  /*!< @brief Source of vsCVT either if its from MHC or XMPP */
    CVT_REQUEST_PARAM_TYPE_OBJECT_CONTENT,          /*!< @brief Request Param type for OBJECTCONTENT if its application package or system package.*/
    CVT_REQUEST_PARAM_TYPE_PACKAGE_NAME ,           /*!< @brief Request Param type for package name.*/
    CVT_REQUEST_PARAM_TYPE_PACKAGE_VERSION,         /*!< @brief Request Param type for package version.*/
    CVT_REQUEST_PARAM_TYPE_PACKAGE_ID,              /*!< @brief Request Param type for package identifier.*/
    CVT_REQUEST_PARAM_TYPE_FILEURI,                 /*!< @brief Request Param type for fileUri.*/
    CVT_REQUEST_PARAM_TYPE_PLATFORMVERSION,         /*!< @brief Request Param type for platformVersion.*/
    CVT_REQUEST_PARAM_TYPE_PACKAGE_ACTION,           /*!< @brief Request Param type for package to be installed or uninstalled */
    CVT_REQUEST_PARAM_TYPE_DOWNLOAD_ACTION           /*!< @brief Request Param type for package download.*/
} CVT_REQUEST_PARAM_TYPE;

/* Defintion for field handler that is used to invoke the cvt schema */
typedef SYSTEM_STATUS (*CVT_JSON_FIELD_HANDLER)(SYSTEMUTIL_JSON_Item root_object,CVT_REQUEST_PARAM_TYPE cvt_param, char *json_field, APPLICATION_INFO *app_info);

/* The structure fields expected in the vsCVT json schema */
typedef struct CVT_JSON_FIELD_TAG
{
    char* field_name;
    CVT_REQUEST_PARAM_TYPE        param_type;
    CVT_JSON_FIELD_HANDLER        field_hdlr;
}CVT_JSON_FIELD;


/*function used to create CVT message*/
char* SDLM_Create_vsCVTJSONMsg(APPLICATION_INFO *app_info);

#endif
