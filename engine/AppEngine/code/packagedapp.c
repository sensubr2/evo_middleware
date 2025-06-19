/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Packaged Apps                                       *
*  File Name           :  packagedapp.c                                       *
*  Author              :  Mitritius J                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Install and launch Packaged EPG                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   mitritiusj  $$Date: Apr 10 2014 16:48:00   $ *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "apisvm.h"
#include "appinfo.h"

#include "httpserver_api.h"

#include "appcatalog.h"
#include "downloadmanager.h"

#include "packagedapp.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

#define PACKAGED_APP_LOCAL_HOST         "http://127.0.0.1"
#define PACKAGED_APP_NAME_TO_INSTALL    "file:/NDS/Apps/EPG.crx"
#define DEFAULT_EPG_REQUEST_ID          1
#define PORT_NUMBER                     80U

static HTTPSERVER_API_PBag_t f_pbag = NULL;

/* Event Handlers */
static STATUS CatalogPageEventHandler(ULONG event, void* payload);
static STATUS DownloadManagerEventHandler(ULONG event, void *payload);

/* HTTP Server Init,Term and Alias */
static STATUS InitHttpServerAndSetAlias(void);
static STATUS HttpServerTerm(void);

/* Install EPG Application */
static STATUS InstallApplication(UBYTE *app_url);

/* Handler for Appsote Page Acquired Status */
static STATUS CatalogPageEventHandler(ULONG event, void* payload)
{
    CatalogPageData* pageData = (CatalogPageData*)payload;

    EPGE_ENTRY_DBG(("CatalogPageEventHandler"));
    EPGE_DBG(("CatalogPageEventHandler -->event = 0x%08X", event));

    switch(event)
    {
            /*if page was not acquired, send failure message.*/
        case EV_APPCATALOG_PAGE_NOT_ACQUIRED:
            EPGE_DBG(("CatalogPageEventHandler: EV_APPCATALOG_PAGE_NOT_ACQUIRED. Starting the EPG Anyway"));
            APPSTATE_EPGInit();
            break;
            
        case EV_APPCATALOG_PAGE_ACQUIRED:
            EPGE_DBG(("CatalogPageEventHandler: EV_APPCATALOG_PAGE_ACQUIRED, downloading application."));
            if(OK != DownloadManager_Download(pageData->appInfo[0], pageData->reqHandle))
            {
                EPGE_ERROR_DBG(("CatalogPageEventHandler: Failed to Download"));
            }
            break;
            
        case EV_APPCATALOG_PAGE_START:
            EPGE_DBG(("CatalogPageEventHandler: EV_APPCATALOG_PAGE_START"));
            break;

        case EV_APPCATALOG_PAGE_END:
            EPGE_DBG(("CatalogPageEventHandler: EV_APPCATALOG_PAGE_END, destroying appcatalog.."));
            if(OK != AppCatalog_Destroy(pageData->catalog))
            {
                EPGE_ERROR_DBG(("CatalogPageEventHandler: Failed to Destroy Catalog"));
            }
            break;

        default:
            EPGE_ERROR_DBG(("CatalogPageEventHandler: Invalid Event %u",event));
            break;
    }
    
    EPGE_EXIT_DBG(("CatalogPageEventHandler"));
    return OK;
}

/* Handler for Appstore EPG Install status */
static STATUS DownloadManagerEventHandler(ULONG event, void *payload)
{
    EPGE_ENTRY_DBG(("DownloadManagerEventHandler"));
    EPGE_DBG(("Event 0x%08X captured by DownloadManagerEventHandler", event));

    switch(event)
    {
        case EV_APPDOWNLOAD_SUCCESS:
        case EV_APPDOWNLOAD_FAILED:
            EPGE_DBG(("DownloadManagerEventHandler: Event:%s",
                (event==EV_APPDOWNLOAD_SUCCESS)?"EV_APPDOWNLOAD_SUCCESS":"EV_APPDOWNLOAD_FAILED"));
            /* Unregister alias, Terminate the HTTP Server, */
            if(OK != HttpServerTerm())
            {
                EPGE_ERROR_DBG(("DownloadManagerEventHandler: Failed to terminate Http Server"));
            }
            APPSTATE_EPGInit();
            break;

        case EV_APPDOWNLOAD_PARTIAL:
            EPGE_DBG(("DownloadManagerEventHandler: EV_APPDOWNLOAD_PARTIAL"));
            break;

        default:
            EPGE_ERROR_DBG(("DownloadManagerEventHandler: Invalid Event %u", event));
            break;
    }

    EPGE_EXIT_DBG(("DownloadManagerEventHandler"));
    return OK;
}

/* Start installing the Application */
static STATUS InstallApplication(UBYTE *app_name)
{
    STATUS status = ERROR;
    UBYTE* url = NULL;
    AppCatalog* catalog = NULL;

    EPGE_ENTRY_DBG(("InstallApplication"));

    if (!app_name || app_name[0] == '\0')
    {
        EPGE_ERROR_DBG(("InstallApplication: Invalid App Name"));
    }
    else
    {
        /* Allocate memory for "http://127.0.0.1/EPG/" and application .crx */
        if (NULL == (url = APIMalloc(strlen(PACKAGED_APP_LOCAL_HOST)+ strlen(PACKAGED_APP_LOCATION_ALIAS)+ strlen(app_name) + 1)))
        {
            EPGE_ERROR_DBG(("InstallApplication: memory allocation failed for url."));
        }
        else
        {
            sprintf(url, "%s%s/%s", PACKAGED_APP_LOCAL_HOST, PACKAGED_APP_LOCATION_ALIAS, app_name);
            EPGE_DBG(("InstallApplication: Packaged App url [%s]", url));

            AppCatalog_SetEventHandler(CatalogPageEventHandler);
            DownloadManager_SetEventHandler(DownloadManagerEventHandler);

            if (OK != AppCatalog_Create(&catalog, 1))
            {
                EPGE_ERROR_DBG(("InstallApplication: error in catalog creation."));
            }
            else if(OK != AppCatalog_AddSource(catalog, url))
            {
                EPGE_ERROR_DBG(("InstallApplication: error in adding catalog source."));
            }
            else if(OK != AppCatalog_Open(catalog, (ULONG)DEFAULT_EPG_REQUEST_ID))
            {
                EPGE_ERROR_DBG(("InstallApplication: error in openning catalog."));
            }
            else
            {
                status = OK;
                EPGE_DBG(("InstallApplication: async application creation is in progress."));
            }
            APIFree(url);
            url = NULL;
        }
    }

    EPGE_EXIT_DBG(("InstallApplication: Status:%d", status));
    return status;
}

/* Create HTTP Server Alias*/
static STATUS InitHttpServerAndSetAlias(void)
{
    STATUS status = ERROR;
    char * user_data = "userdata";

    EPGE_ENTRY_DBG(("InitHttpServerAndSetAlias"));

    /* Initialise the library */
    if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_Init())
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_Init ERROR"));
    }
    /* Create f_pbag */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_Create(&f_pbag))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_PBAG_Create Error"));
    }
    /* Fill f_pbag. */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Alias(f_pbag, PACKAGED_APP_LOCATION_ALIAS))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_PBAG_SetParam_Alias Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(f_pbag, PACKAGED_APP_LOCATION))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_PBAG_SetParam_Path_to_Alias Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_IpAddr(f_pbag, (char*)"127.0.0.1"))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_PBAG_SetParam_IpAddr Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Port(f_pbag, PORT_NUMBER))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_PBAG_SetParam_Port Error"));
    }
    /* Register f_pbag */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_Register_Uri_CB(f_pbag))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: HTTPSERVER_API_Register_Uri_CB Error"));
    }
    else
    {
        status = OK;
        EPGE_DBG(("InitHttpServerAndSetAlias: Set Alias Successfully at location %s%s",
            PACKAGED_APP_LOCATION, PACKAGED_APP_LOCATION_ALIAS));
    }

    if ((OK != status) && (f_pbag != NULL))
    {
        EPGE_ERROR_DBG(("InitHttpServerAndSetAlias: Failed status[%d]", status));

        HTTPSERVER_API_PBAG_Destroy(f_pbag);
        f_pbag = NULL;
    }

    EPGE_EXIT_DBG(("InitHttpServerAndSetAlias: status[%d]", status));
    return status;
}

/* Terminate HTTP server */
static STATUS HttpServerTerm(void)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    EPGE_ENTRY_DBG(("HttpServerTerm"));

    if (f_pbag)
    {
        status = HTTPSERVER_API_Unregister_Uri_CB(f_pbag);
        status |= HTTPSERVER_API_PBAG_Destroy(f_pbag);
        status |= HTTPSERVER_API_Term();
        f_pbag = NULL;
    }
    
    EPGE_EXIT_DBG(("HttpServerTerm: status[%d]",status));
    return (HTTPSERVER_API_STATUS_OK != status) ? ERROR : OK;
}

STATUS PACKAGEDAPP_Install(void)
{
    STATUS status = ERROR;
    ULONG size = 0;
    OBJ_TAG object_tag = 0;

    EPGE_ENTRY_DBG(("PACKAGEDAPP_Install"));

    status = APIOfsObjectOpen(PACKAGED_APP_NAME_TO_INSTALL, (UBYTE *) "r", size, &object_tag);
    if (status == OK)
    {
        status = APIOfsObjectClose(object_tag);
        if(status == OK)
        {
            status = InitHttpServerAndSetAlias();
        }
        else
        {
            EPGE_ERROR_DBG(("PACKAGEDAPP_Install: Failed to Close File Object for File %s status[%d]", 
                PACKAGED_APP_NAME_TO_INSTALL, status));
        }
        
        if(status == OK)
        {
            EPGE_DBG(("PACKAGEDAPP_Install: file name to install:[%s]", PACKAGED_APP_NAME));
            status = InstallApplication(PACKAGED_APP_NAME);
            EPGE_DBG(("PACKAGEDAPP_Install: status[%d]", status));            
        }
        else
        {
            EPGE_ERROR_DBG(("PACKAGEDAPP_Install: %s Installation Failed status[%d]", 
                PACKAGED_APP_NAME, status));            
        }
    }
    else
    {
        EPGE_DBG(("PACKAGEDAPP_Install: file name %s is not available, status[%d]. Launching Default", 
            PACKAGED_APP_NAME_TO_INSTALL, status));
        APPSTATE_EPGInit();
        status = OK;
    }
    
    EPGE_EXIT_DBG(("PACKAGEDAPP_Install"));
    return status;
}

