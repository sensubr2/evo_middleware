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
*  File Name           : sdlm_module_handler.c
*  Author              : Prabahar Karnamaharajan
*  Originated          : 27/08/2016
*
*  Description         : This file is internal to the MHC Handler.
*                      : This file has the listener which is to be registered
*                      : with MHC and all the event handlers posted by MHC.
*
******************************************************************************/

/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <dirent.h>


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemutil_xml.h"
#include "systemutil_common.h"

/* ANSI includes */
#include <stdint.h>

/* Intramodule includes */
#include "ucos.h"

/* Intermodule includes */
#include "memman_api.h"
#include "systemutil_thread.h"

/* XTV types - needed by apisvm.h*/
#include "xtvtypes.h"

/* XTV types - needed by apisvm.h */
#include "device.h"

/* API Includes */

#include "api_cmm.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apimhc.h"
#include "apidld.h"
#include "apisvm.h"

/*xtv includes*/
#include "x37_deviceman.h"
#include "deviceman.h"
/* Intermodule Includes */
#include "apisdlm.h"
#include "sdlm_internal.h"
#include "sdlm_cc_internal.h"
#include "sdlm_dbus_init.h"
#include "sdlm_cfg.h"
#include "sdlm_mhch_if.h"
#include "sdlm_mhch_int.h"
#include "sdlm_appinfo.h"
#include "sdlm_parsepait.h"

/* Intramodule Includes */
#include "sdlm_memman.h"
#include "sdlm_log.h"
#include "sdlm_module_handler.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* crx parser includes */
#include "sdlm_parseCRX.h"
#include "vgc_ai.h"

/* System util functions */
#include "systemutil_ctx.h"
#include "systemutil_json.h"


/*VWS NWM Includes*/
#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif /*ALIGN_WITH_OVP*/

#define MAX_FILENAME                      MAX_OBJ_NAME_LENGTH
#define STRING_LENGTH_256B           256

#ifdef BUILD_UNIT_TEST
#define USE_CLIENT_MEMORY 1
#endif

#define SDLM_JSON_PARAM_URL "FileURI"
#define SDLM_JSON_PARAM_MANDATORY "mandatory"
#define SDLM_JSON_PARAM_ARTIFACT_VERSION "artifact_version"
#define SDLM_JSON_PARAM_DOWNLOAD_TYPE   "download_type"
#define SDLM_UNICAST_URL_OPTION_LENGTH  (2558)

#define SDLM_JSON_PARAM_CANCEL_DOWNLOAD "cancelDownload"

#define SDLM_JSON_PARAM_DOWNLOADED_PACKAGE_INFO         "packageInfo"
#define SDLM_JSON_PARAM_DOWNLOADED_PACKAGE_NAME         "packageName"
#define SDLM_JSON_PARAM_DOWNLOADED_PACKAGE_VERSION      "packageVersion"


extern SDLM_MHCH_INT_SESSION_INFO g_sdlm_mhch_session_info;
extern DEVICEMAN_CLIENT_HANDLE sdlm_deviceman_handle;
extern uint16_t xdev_command_tag;
extern SDLM_HDD_STATE hdd_state;
extern CRX_STRUCTURE sdlm_mhc_crx;
extern SYSTEMUTIL_CTX_Context g_sdlm_thread_context;

#ifdef USE_CLIENT_MEMORY
MHC_API_CLIENT_MEMORY g_client_memory = {0};
#endif

SDLM_MHCH_INT_MODULE g_sdlm_module_info = {0};

#ifdef SDLM_NOTIFY_OTA_UPDATE
SDLM_API_OTA_UPDATED_STATUS g_ota_updated_status = SDLM_API_OTA_UPDATED_STATUS_UNKNOWN;
#endif
SDLM_VGDRM_SAC_STATUS g_sac_status = SDLM_VGDRM_SAC_STATUS_UNKNOWN;

static int f_swdl_bootstrap_delay = 0;

static bool f_in_waiting_room = FALSE; /* used to hold waiting room status from NWM and pass it to sdlm_service */

static  SDLM_PACKAGES f_sdlm_package_info={0};

static SYSTEMUTIL_THR_Mutex_t f_pmutex_sdlm_pkg_info = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

static STATUS SDLM_CheckAppTableVersionInCarousel(UBYTE* data, ULONG file_size, UBYTE* version);

static SDLM_INT_STATUS SDLM_UpdateAppTableVersion(void);

static STATUS SDLM_Check_AppTableVersionInPersistence(UBYTE* version);

static SDLM_INT_STATUS SDLM_mhch_LookForAppTableModule(void);

static SDLM_INT_STATUS SDLM_mhch_HandleAppTableModule(void);

static void SDLM_mhch_HandleModuleTimeOut(MHC_API_HANDLE file_handle);

static BOOLEAN SDLM_mhch_parseAppTableData(MHC_API_HANDLE file_handle);

static void SDLM_mhch_saveAppTableData(UBYTE* fileData, ULONG fileLength);

static BOOLEAN SDLM_mhch_createDirecoryRecursively(UBYTE *fullpath);

static UBYTE* SDLM_mhch_constructAbsoluteModuleFilePath(UBYTE* module_name, UBYTE* file_path);

static void SDLM_mhch_PrintAllModuleInfo(void);

static void SDLM_mhch_PrintMemoryData(UBYTE* fileData, ULONG fileLength);

static void SDLM_mhch_PrintModulePayload(SDLM_MHC_PAYLOAD_INFO *payload,
    MHC_API_HANDLE file_handle);

static SDLM_INT_STATUS SDLM_mhch_CreateNewDirectory(char* new_dir_path);

static void SDLM_mhch_NotifyModuleStatus(MHC_API_HANDLE file_handle, SDLM_API_DOWNLOAD_STATUS download_status );

static BOOLEAN SDLM_mhch_GetModuleIndexFromModuleHandle(MHC_API_HANDLE file_handle, ULONG* index);

static void SDLM_mhch_HandleOpenEvent(SDLM_MHC_PAYLOAD_INFO *payload,
    MHC_API_HANDLE file_handle);

static void SDLM_mhch_HandleVersionChangedEvent(SDLM_MHC_PAYLOAD_INFO *payload,
    MHC_API_HANDLE file_handle);

static void SDLM_mhch_DeleteFile(UBYTE* file_path);

static void SDLM_mhch_CleanUpModuleInfo(void);

static SDLM_API_STATUS SDLM_mhch_Remove(const char *path);

static void SDLM_mhch_SetPAITModuleStatus(MHC_API_HANDLE file_handle , SDLM_PAIT_MODULE_STATUS pait_module_status );

extern char* GetMHCoreRcsId(void);

static SDLM_API_SIGNATURE_VERIFY_STATUS SDLM_mhch_VerifyPackageSignature(const char *filePath);

static VGC_AI_STATUS SDLM_mhch_SetChunks(const char *file_path,
        VGC_AI_Handle obj_handle);

static void SDLM_mhch_waitingRoomStatusCallback(BOOLEAN inWaitingRoom, USHORT waitingTime, USHORT retryCount);

 /*******************************************************************************
  *  Function Name : SDLM_mhch_HandleListenerModuleEvents
  ******************************************************************************/
  /*!
  *  \brief          This function handles the events related to the file given
  *                      by MHC
  *
  *  \param[in]      session_event - event indicates the current status of session
  *  \param[in]      payload - payload contains information for the event.
  *  \param[in]      file_handle - unique handle to identify a file
  *
  *  \pre            Listener should be registered with MHC
  *
  *  \post           Respective calbacks will be called based on the handle type.
  *
  ******************************************************************************/
 void SDLM_mhch_HandleListenerModuleEvents(
                                            MHC_API_EVENT  module_event,
                                            SDLM_MHC_PAYLOAD_INFO    *payload,
                                            MHC_API_HANDLE file_handle)
 {
     /*lint -e(550) -e(715)*/
     MHC_API_STATUS                  mhc_status;

     SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleListenerModuleEvents");
     SDLM_LOG_FN_ENTRY();

     switch(module_event)
     {
         /*
          * This Event comes when a module if acquired by MHC.
          * payload will be having the null terminated file name
          * Upon this event SDLM will get a callback with the state
          * and reason, and file handle for which the file has acquired
          * And also the version of the file acquired is sent
          */
         case MHC_API_EVENT_MODULE_OPENED:
         {
             SDLM_LOG_INFO(("Received MHC_API_EVENT_MODULE_OPENED"));
             SDLM_LOG_INFO(("file_handle %x ",file_handle));
             SDLM_mhch_HandleOpenEvent(payload, file_handle);
         }
         break;

         /*
          * MHC deletes the module upon this event.So, there is no version.
          * SDLM will be informed for deleting module when listener
          * gets the delete request status event from MHC.
          * So, no need to delete module explicitly from SDLM.
          * Delete the data associated with the module handle in MHCH.
          */
         case MHC_API_EVENT_MODULE_TIMED_OUT:
         {
             SDLM_LOG_INFO(("MHC_API_EVENT_MODULE_TIMED_OUT"));
             SDLM_mhch_NotifyModuleStatus(file_handle, SDLM_API_DOWNLOAD_TIMEOUT);
             SDLM_mhch_HandleModuleTimeOut(file_handle);
             /*This function sets the PAIT status enum to SDLM_PAIT_MODULE_TIMEDOUT
               in the gloabal structure g_sdlm_module_info */
             SDLM_mhch_SetPAITModuleStatus( file_handle , SDLM_PAIT_MODULE_TIMEDOUT );
         }
         break;

         /*
          * MHC deletes the module upon this event.So, there is no version.
          * SDLM will get callback for deleting module also when listener
          * gets the delete request status event from MHC.
          * So, no need to delete module explicitly from SDLM.
          * Delete the data associated with the module handle in MHCH.
          */
         case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
         {
            SDLM_mhch_NotifyModuleStatus(file_handle, SDLM_API_DOWNLOAD_FAILED);
            SDLM_LOG_INFO(("MHC_API_EVENT_MODULE_ACQUISITION_FAILED"));
            /*This function sets the PAIT status enum to SDLM_PAIT_MODULE_NOT_AQUIRED
              in the gloabal structure g_sdlm_module_info */
            SDLM_mhch_SetPAITModuleStatus(file_handle , SDLM_PAIT_MODULE_NOT_AQUIRED );
         }
         break;

         /*
          * This Event comes only when the module with the MHC is deleted
          */
         case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
         {
             /*lint -save -e923 */
             /* We are suppressing this because MHC itself sending it like this */
             mhc_status                 = (MHC_API_STATUS)payload->status;
             SDLM_LOG_INFO(("MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS"));

             if(mhc_status == MHC_API_STATUS_OK)
             {
                 SDLM_mhch_NotifyModuleStatus(file_handle, SDLM_API_DOWNLOAD_STOPPED);
             }
             else
             {
                 SDLM_LOG_ERROR(("mhc status 0x%X", mhc_status));
             }

             /*lint -restore */
         }
         break;

         /*
          * This Event comes only when there is a version update for the
          * file given for monitoring.
          */
         case MHC_API_EVENT_MODULE_VERSION_CHANGED:
         {
             SDLM_LOG_INFO(("MHC_API_EVENT_MODULE_VERSION_CHANGED"));
             SDLM_mhch_HandleVersionChangedEvent(payload, file_handle);
         }
         break;

         /*
          * This Event comes when MHC closes the file.
          * The is closed when going for Monitoring.
          */
         case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
         {
             /*lint -save -e923 */
             /* We are suppressing this because MHC itself sending it like this */
             mhc_status = (MHC_API_STATUS)payload->status;
             SDLM_LOG_INFO(("MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS"));
             /*lint -restore */

             if(mhc_status == MHC_API_STATUS_OK)
             {
             }
             else
             {
                 SDLM_LOG_ERROR(("mhc status 0x%X", mhc_status));
             }
         }
         break;

         default:
         {
             SDLM_LOG_INFO(("Module event not handled 0x%X", module_event));
         }
         break;
     }
 /*lint -save -e(550) -e(715)*/
 }


 /*******************************************************************************
  *  Function Name : SDLM_mhch_SetPAITModuleStatus
  ******************************************************************************/
  /*!
  *  \brief         This method updates the error status of PAIT if the PAIT
  *                  module is not aquired
  *
  *  \param[in]      file handle - unique file handle to identify the module
  *
  ******************************************************************************/

static void SDLM_mhch_SetPAITModuleStatus(MHC_API_HANDLE file_handle,SDLM_PAIT_MODULE_STATUS pait_module_status )
{
    ULONG                        app_table_index = g_sdlm_module_info.app_table_index;
    ULONG                        mod_index       = 0;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_SetPAITModuleStatus");

    if ( SDLM_mhch_GetModuleIndexFromModuleHandle(file_handle, &mod_index) )
    {
        /* Check for App Table Module */
        if ( app_table_index == mod_index )
        {
            SDLM_LOG_INFO(("Request AppTable Module again "));
            SDLM_ASSIGN_STATUS( g_sdlm_module_info.pait_module_info,pait_module_status );
        }
    }
}

static void SDLM_mhch_NotifyModuleStatus(MHC_API_HANDLE file_handle, SDLM_API_DOWNLOAD_STATUS download_status )
{
    ULONG                 module_index    = 0;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_NotifyModuleStatus");

    for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
    {
        if ( file_handle == g_sdlm_module_info.mod_info[module_index].module_handle )
        {
            SDLM_LOG_INFO(("found module info name[%s]", g_sdlm_module_info.nm_module_info[module_index].name));
            SDLM_LOG_INFO(("download_status [%d]", download_status));

            g_sdlm_module_info.mod_info[module_index].module_status = download_status;

            MHC_SDLM_CLIENT_NotifyDownloadStatus((const char *)g_sdlm_module_info.nm_module_info[module_index].name,
                (const int32_t*)&(g_sdlm_module_info.mod_info[module_index].module_status));
            break;
        }
    }

}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_AppContainerHandler
 ******************************************************************************/
 /*!
 *  \brief          Once the Application Cotainer is acquired, this function retrieves
                    all module info and makes a open request for Application
                    Table Module.
 *
 *  \param[in]      handle_app_table - if true, request mhc to open app table module.
 *
 *  \pre            Session created with MHC
 *
 *  \post           All module info retrived and Application Table module - open requested.
 *
 ******************************************************************************/
void SDLM_MHCH_AppContainerHandler(BOOLEAN handle_app_table)
{
    MHC_API_STATUS      mhc_status;
    SDLM_INT_STATUS     sdlm_status;
    USHORT              total_module_info;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_AppContainerHandler");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("SDLM_MHCH_AppContainerHandler"));

    /* cleanup any previous module info's */
    SDLM_mhch_CleanUpModuleInfo();

    mhc_status = MHC_API_ACNM_GetModuleCount(g_sdlm_mhch_session_info.mhch_session_handle,
                    &g_sdlm_module_info.module_count);

    if (MHC_API_STATUS_OK == mhc_status)
    {
        SDLM_LOG_INFO(("MHC_API_ACNM_GetModuleCount module_count:%d ",
            g_sdlm_module_info.module_count));

        g_sdlm_module_info.mod_info = (SDLM_MODULE_INFO*)SDLM_MallocCallback(
            g_sdlm_module_info.module_count * sizeof(SDLM_MODULE_INFO));

        g_sdlm_module_info.nm_module_info = (MHC_API_NM_MODULE_INFO*)SDLM_MallocCallback(
            g_sdlm_module_info.module_count * sizeof(MHC_API_NM_MODULE_INFO));

        memset(g_sdlm_module_info.mod_info, 0 ,
            (g_sdlm_module_info.module_count * sizeof(SDLM_MODULE_INFO)));

        memset(g_sdlm_module_info.nm_module_info, 0 ,
            (g_sdlm_module_info.module_count * sizeof(MHC_API_NM_MODULE_INFO)));

        mhc_status = MHC_API_ACNM_GetModuleInfoByIndex(
                        g_sdlm_mhch_session_info.mhch_session_handle, 0,
                        g_sdlm_module_info.module_count,
                        g_sdlm_module_info.nm_module_info,
                        &total_module_info);

        if (MHC_API_STATUS_OK == mhc_status)
        {
            SDLM_LOG_INFO(("MHC_API_ACNM_GetModuleInfoByIndex total_module_info %d ",
                total_module_info));

            sdlm_status = SDLM_mhch_LookForAppTableModule();

            if (SDLM_INT_STATUS_OK == sdlm_status)
            {
                SDLM_mhch_PrintAllModuleInfo();
                if ( handle_app_table == TRUE )
                {
                    SDLM_mhch_HandleAppTableModule();
                }
                else
                {
                    SDLM_LOG_INFO(("Ignoring processing of app table module as handle_app_table[%d]",
                        handle_app_table));
                }
            }
            else
            {
                SDLM_LOG_ERROR(("SDLM_MHCH_AppContainerHandler failed to find Application Table module"));
            }
        }
        else
        {
            SDLM_LOG_ERROR(("MHC_API_ACNM_GetModuleInfoByIndex Failed"));
            SDLM_FreeCallback(g_sdlm_module_info.nm_module_info);
            SDLM_FreeCallback(g_sdlm_module_info.mod_info);
        }
    }
    else
    {
        SDLM_LOG_ERROR(("MHC_API_ACNM_GetModuleCount Failed "));
    }
}


static void SDLM_mhch_HandleModuleTimeOut(MHC_API_HANDLE file_handle)
{
    ULONG                        app_table_index = g_sdlm_module_info.app_table_index;
    ULONG                        mod_index       = 0;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleModuleTimeOut");

    if ( SDLM_mhch_GetModuleIndexFromModuleHandle(file_handle, &mod_index) )
    {
       /* Check for App Table Module */
       if ( app_table_index == mod_index )
       {
           SDLM_LOG_INFO(("Request AppTable Module again "));
           SDLM_mhch_HandleAppTableModule();
       }
    }
}


static SDLM_INT_STATUS SDLM_mhch_LookForAppTableModule(void)
{
    SDLM_INT_STATUS      sdlm_status     = SDLM_INT_STATUS_NOT_OK;
    ULONG                app_table_index = 0;
    SDLM_CFG_INFO        cfg_info        = {0};

    SDLM_DECLARE_FUNCTION("SDLM_mhch_LookForAppTableModule");
    SDLM_LOG_FN_ENTRY();

    SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_APPLICATION_TABLE_NAME, &cfg_info);

    for ( app_table_index = 0; app_table_index < g_sdlm_module_info.module_count; app_table_index++)
    {
        if (strncmp((const char*)g_sdlm_module_info.nm_module_info[app_table_index].name,
            (const char*)cfg_info.app_table_name,
            strlen((const char*)cfg_info.app_table_name)) == 0)
        {
            g_sdlm_module_info.app_table_found = TRUE;
            g_sdlm_module_info.app_table_index = app_table_index;
            SDLM_LOG_INFO(("ApplicationTable module found at index %d ", app_table_index));
            sdlm_status = SDLM_INT_STATUS_OK;
            break;
        }
    }
    SDLM_LOG_FN_EXIT(sdlm_status);
    return sdlm_status;
}


static void SDLM_mhch_HandleOpenEvent(SDLM_MHC_PAYLOAD_INFO *payload,
    MHC_API_HANDLE file_handle)
{
    MHC_API_STATUS               mhc_status;
    MHC_API_MODULE_MONITOR_MODE  mod_mode        = MHC_API_MODULE_MONITOR_MODE_ACQUIRE;
    UBYTE                       *full_file_name  = NULL;
    ULONG                        app_table_index = g_sdlm_module_info.app_table_index;
    ULONG                        mod_index       = 0;
    SDLM_INT_STATUS              status          = SDLM_INT_STATUS_NOT_OK;
    BOOLEAN                      parse_status = FALSE ;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleOpenEvent");

    if ( SDLM_mhch_GetModuleIndexFromModuleHandle(file_handle, &mod_index) )
    {
       /* Check for App Table Module opened */
       if ( app_table_index == mod_index )
       {
           SDLM_mhch_SetPAITModuleStatus( file_handle , SDLM_PAIT_MODULE_AQUIRED );
           #ifdef USE_CLIENT_MEMORY
           if( g_client_memory.memory != NULL )
           {
                SDLM_mhch_saveAppTableData(g_client_memory.memory,(g_client_memory.memory_size-1));

                SDLM_FreeCallback(g_client_memory.memory);
                g_client_memory.memory = NULL;
           }
           #endif

           status= SDLM_UpdateAppTableVersion();

           if ( status != SDLM_INT_STATUS_OK )
           {
               SDLM_LOG_ERROR(("SDLM_UpdateAppTableVersion Failed"));
           }

           parse_status = SDLM_mhch_parseAppTableData(file_handle);
           if ( parse_status != TRUE )
           {
                /* This will set the enum of PAIT_status in global variable g_sdlm_module_info
                and updates failure of parsing pait */
                SDLM_ASSIGN_STATUS( g_sdlm_module_info.pait_module_info,SDLM_PAIT_AQ_PARSING_FAILED );
           }
           else
           {
               /* This will set the enum of PAIT_status in g_sdlm_module_info to SDLM_PAIT_AQ_PARSING_SUCCEESS
                and this is the expected status of PAIT for the dbus api getPaitStatus on success case */
               SDLM_ASSIGN_STATUS( g_sdlm_module_info.pait_module_info,SDLM_PAIT_AQ_PARSING_SUCCEESS );
           }

           SDLM_mhch_PrintModulePayload(payload, file_handle);
           SDLM_LOG_INFO(("Received MHC_API_EVENT_MODULE_OPENED for app table module"));

           /* clear all cached module contents to start monitor */
           mhc_status = MHC_API_MODULE_CloseModule(file_handle);
           if ( mhc_status != MHC_API_STATUS_OK )
           {
               SDLM_LOG_ERROR(("MHC_API_MODULE_CloseModule failed, status [%x]", mhc_status));
           }

           full_file_name = SDLM_mhch_constructAbsoluteModuleFilePath(g_sdlm_module_info.nm_module_info[app_table_index].name, (UBYTE*)TEMP_FILEPATH);

           if ( full_file_name != NULL )
           {
               /* Delete any existing file */
               SDLM_mhch_DeleteFile(full_file_name);

               SDLM_LOG_INFO(("found module info name[%s]", g_sdlm_module_info.nm_module_info[app_table_index].name));
               g_sdlm_module_info.mod_info[app_table_index].module_handle = file_handle;

               mhc_status = MHC_API_MODULE_MonitorModuleVersion(g_sdlm_mhch_session_info.mhch_session_handle,
                   file_handle, g_sdlm_module_info.nm_module_info[app_table_index].name,
                   mod_mode, false, full_file_name);

               if ( mhc_status != MHC_API_STATUS_OK )
               {
                   SDLM_LOG_ERROR(("MHC_API_MODULE_MonitorModuleVersion failed, status [%x]", mhc_status));
               }

               SDLM_FreeCallback(full_file_name);
           }
           else
           {
               SDLM_LOG_ERROR(("failed in SDLM_mhch_constructAbsoluteModuleFilePath"));
           }

        }
        else
        {

            SDLM_mhch_NotifyModuleStatus(file_handle, SDLM_API_DOWNLOAD_SUCCESS);

            MHC_API_MODULE_DeleteModule(file_handle);
        }
    }

}


static void SDLM_mhch_HandleVersionChangedEvent(SDLM_MHC_PAYLOAD_INFO *payload,
    MHC_API_HANDLE file_handle)
{
    MHC_API_STATUS   mhc_status;
    UBYTE           *full_file_name  = NULL;
    ULONG            app_table_index = g_sdlm_module_info.app_table_index;
    ULONG            mod_index       = 0;
    BOOLEAN          parse_status = FALSE ;
    SDLM_INT_STATUS  status          = SDLM_INT_STATUS_NOT_OK;


    SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleVersionChangedEvent");

    SDLM_LOG_INFO((" app_table_index[%d] file_handle[%x] new ver[%d] status[%d] data_length[%d]",
       app_table_index, file_handle, payload->module_data.version,
       payload->status, payload->module_data.data_length));

    if ( SDLM_mhch_GetModuleIndexFromModuleHandle(file_handle, &mod_index) )
    {
        SDLM_LOG_INFO(("found mod_index[%d]",mod_index));
        if(mod_index == app_table_index)
        {
            full_file_name = SDLM_mhch_constructAbsoluteModuleFilePath(g_sdlm_module_info.nm_module_info[app_table_index].name, (UBYTE*)TEMP_FILEPATH);

            /* Disable monitoring till processing the new version */
            mhc_status = MHC_API_MODULE_MonitorModule(file_handle, false, full_file_name);

            if ( mhc_status == MHC_API_STATUS_OK )
            {
                SDLM_LOG_INFO(("name[%d] %s ", app_table_index, g_sdlm_module_info.nm_module_info[app_table_index].name));
                SDLM_LOG_INFO(("ver[%d] %d ", app_table_index, g_sdlm_module_info.nm_module_info[app_table_index].version));
                SDLM_LOG_INFO(("size[%d] %ld ",app_table_index, g_sdlm_module_info.nm_module_info[app_table_index].size.lsb));

                SDLM_MHCH_AppContainerHandler(FALSE);

                SDLM_LOG_INFO(("Updating app_table_index from [%d] to [%d]",
                   app_table_index, g_sdlm_module_info.app_table_index));

                app_table_index = g_sdlm_module_info.app_table_index;

                g_sdlm_module_info.mod_info[app_table_index].module_handle = file_handle;
                g_sdlm_module_info.mod_info[app_table_index].module_status = SDLM_API_DOWNLOAD_SUCCESS;
                SDLM_LOG_INFO(("Updated app_table_handle module_handle[%x]", file_handle));

                status = SDLM_UpdateAppTableVersion();

                if ( status != SDLM_INT_STATUS_OK )
                {
                    SDLM_LOG_ERROR(("SDLM_UpdateAppTableVersion Failed"));
                }

                parse_status = SDLM_mhch_parseAppTableData(file_handle);
                if ( parse_status != TRUE )
                {
                    SDLM_LOG_ERROR(("PAIT parsing is not successful"));
                }

                /* Delete any existing file */
                SDLM_mhch_DeleteFile(full_file_name);
                /* Re-enable the monitor to check version updates*/
                mhc_status = MHC_API_MODULE_MonitorModule(file_handle, true, full_file_name);

                if ( mhc_status != MHC_API_STATUS_OK )
                {
                    SDLM_LOG_ERROR(("Failed in enabling the monitor, status [%x]", mhc_status));
                }
            }
            else
            {
                SDLM_LOG_ERROR(("Failed in disabling the monitor, status[%x]", mhc_status));
            }

            SDLM_FreeCallback(full_file_name);
        }
        else
        {
           SDLM_LOG_ERROR(("mod_index does not match with app table index"));
        }
    }
}


static BOOLEAN SDLM_mhch_GetModuleIndexFromModuleHandle(MHC_API_HANDLE file_handle, ULONG* index)
{
    ULONG                 module_index    = 0;
    BOOLEAN    found = FALSE;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_GetModuleIndexFromModuleHandle");

    for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
    {
        if ( file_handle == g_sdlm_module_info.mod_info[module_index].module_handle )
        {
            SDLM_LOG_INFO(("found module info name[%s]", g_sdlm_module_info.nm_module_info[module_index].name));
            *index = module_index;
            found = TRUE;
            break;
        }
    }
    return found;
}


static void SDLM_mhch_CleanUpModuleInfo(void)
{
    ULONG               module_index    = 0;
    MHC_API_STATUS      mhc_status;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_CleanUpModuleInfo");

    /* Stop any pending download requests */
    for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
    {
        if ( g_sdlm_module_info.mod_info[module_index].module_status ==
            SDLM_API_DOWNLOAD_IN_PROGRESS )
        {
            SDLM_LOG_INFO(("Deleting module_name : [%s] ", g_sdlm_module_info.nm_module_info[module_index].name));

            mhc_status = MHC_API_MODULE_DeleteModule( g_sdlm_module_info.mod_info[module_index].module_handle );

            SDLM_LOG_INFO(("MHC_API_MODULE_DeleteModule return with mhc_status : [%x] ", mhc_status));
            SDLM_LOG_INFO(("module_handle : [%x] ", g_sdlm_module_info.mod_info[module_index].module_handle));
        }
    }

    /* cleanup any previous module info's */
    if ( g_sdlm_module_info.mod_info != NULL )
    {
        SDLM_FreeCallback(g_sdlm_module_info.mod_info);
    }

    if ( g_sdlm_module_info.nm_module_info != NULL )
    {
        SDLM_FreeCallback(g_sdlm_module_info.nm_module_info);
    }

    memset(&g_sdlm_module_info, 0, sizeof(SDLM_MHCH_INT_MODULE));

}


static SDLM_INT_STATUS SDLM_mhch_HandleAppTableModule(void)
{
    SDLM_INT_STATUS                  sdlm_status     = SDLM_INT_STATUS_NOT_OK;
    MHC_API_STATUS                   mhc_status      = MHC_API_STATUS_NOT_OK;
    UBYTE                           *full_file_name  = NULL;
    ULONG                            app_table_index = 0;
    SDLM_CFG_INFO                    cfg_info        = {0};
    MHC_API_HANDLE                   mhc_module_handle = 0;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleAppTableModule");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("SDLM_mhch_HandleAppTableModule app_table_found %d ",
        g_sdlm_module_info.app_table_found));

    if(g_sdlm_module_info.app_table_found)
    {
        app_table_index = g_sdlm_module_info.app_table_index;

        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_STORAGE_PATH, &cfg_info);

        if (SDLM_mhch_createDirecoryRecursively((UBYTE*)cfg_info.storage_path))
        {

#ifdef USE_CLIENT_MEMORY
            g_client_memory.memory_size = g_sdlm_module_info.nm_module_info[app_table_index].size.lsb+1;
            g_client_memory.memory      = (uint8_t*)SDLM_MallocCallback(
                g_sdlm_module_info.nm_module_info[app_table_index].size.lsb+1);

            if(g_client_memory.memory != NULL)
            {
                memset(g_client_memory.memory, 0, g_sdlm_module_info.nm_module_info[app_table_index].size.lsb+1);

                SDLM_LOG_INFO(("client memory [%p] ",g_client_memory.memory));

                mhc_status = MHC_API_ACNM_OpenModuleByName(
                                g_sdlm_mhch_session_info.mhch_session_handle,
                                &mhc_module_handle,
                                (g_sdlm_module_info.nm_module_info[app_table_index].name),
                                MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                &g_client_memory);
                g_sdlm_module_info.mod_info[app_table_index].module_handle= (uint32_t)mhc_module_handle;
            }
            else
            {
                 SDLM_LOG_ERROR(("SDLM_mhch_HandleAppTableModule failed to allocate memory of size %d ",
                    g_sdlm_module_info.nm_module_info[app_table_index].size.lsb+1));
            }
#else
            full_file_name = SDLM_mhch_constructAbsoluteModuleFilePath(g_sdlm_module_info.nm_module_info[app_table_index].name, (UBYTE*)TEMP_FILEPATH);
            sdlm_status = SDLM_mhch_CreateNewDirectory((char *)full_file_name);
            if (full_file_name != NULL )
            {
                /* Delete any existing file */
                SDLM_mhch_DeleteFile(full_file_name);

                mhc_status = MHC_API_ACNM_OpenModuleByName(
                                 g_sdlm_mhch_session_info.mhch_session_handle,
                                (MHC_API_HANDLE *)&g_sdlm_module_info.mod_info[app_table_index].module_handle,
                                (g_sdlm_module_info.nm_module_info[app_table_index].name),
                                MHC_API_MODULE_STORAGE_TYPE_POSIX,
                                full_file_name);
                SDLM_FreeCallback(full_file_name);
            }
            else
            {
                SDLM_LOG_ERROR(("failed in SDLM_mhch_constructAbsoluteModuleFilePath"));
            }
#endif /* USE_CLIENT_MEMORY */
        }
        else
        {
            SDLM_LOG_ERROR(("failed in SDLM_mhch_createDirecoryRecursively path [%s]",
                cfg_info.storage_path));
        }

        sdlm_status = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);
        if(sdlm_status == SDLM_INT_STATUS_OK )
        {
            SDLM_LOG_INFO(("MHC_API_ACNM_OpenModuleByName sdlm_status %x module_handle %x",
                sdlm_status, g_sdlm_module_info.mod_info[app_table_index].module_handle));
        }
        else
        {
             /* Free memory in case open module fails */
            #ifdef USE_CLIENT_MEMORY
            if(g_client_memory.memory != NULL)
            {
                SDLM_FreeCallback(g_client_memory.memory);
                g_client_memory.memory = NULL;
            }

            #endif

            SDLM_LOG_ERROR(("MHC_API_ACNM_OpenModuleByName sdlm_status %x module_handle %x",
                sdlm_status, g_sdlm_module_info.mod_info[app_table_index].module_handle));
        }

    }
    SDLM_LOG_FN_EXIT(sdlm_status);
    return sdlm_status;

}


static BOOLEAN SDLM_mhch_parseAppTableData(MHC_API_HANDLE file_handle)
{
    FFS_ERROR           io_status                = FFS_ERR_OK;
    UBYTE              *data                     = NULL;
    UBYTE              *app_info_file_name       = NULL;
    ULONG               file_id                  = 0;
    ULONG               file_size                = 0;
    ULONG               length                   = 0;
    SDLM_CFG_INFO       cfg_info                 = {0};
    STATUS              pait_status              = OK;
    APP_INFO_LIST**     list                     = NULL;
    BOOLEAN             found                    = FALSE;


    SDLM_DECLARE_FUNCTION("SDLM_mhch_parseAppTableData");
    SDLM_LOG_FN_ENTRY();

    app_info_file_name = (UBYTE*)SDLM_MallocCallback(MAX_FILENAME);

    if (app_info_file_name == NULL)
    {
        SDLM_LOG_ERROR(("APIMalloc failed for app_info_file_name."));
    }
    else
    {
        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_STORAGE_PATH, &cfg_info);

        strncpy((char *)app_info_file_name,(const char*) cfg_info.storage_path, MAX_FILENAME);

        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_APPLICATION_TABLE_NAME, &cfg_info);

        strncat((char *)app_info_file_name,(const char *)cfg_info.app_table_name,
            MAX_FILENAME-strlen((const char *)app_info_file_name));
        SDLM_LOG_INFO(("Opening file[%s]", app_info_file_name));

        io_status = APIFFS_Open((const UBYTE *)app_info_file_name, O_RDONLY, 0, FALSE, &file_id, 0);

        if (io_status == FFS_ERR_OK)
        {
            io_status = APIFFS_GetFileInfo(app_info_file_name,&file_id,&file_size);

            if (io_status == FFS_ERR_OK)
            {
                SDLM_LOG_INFO(("APIFFS_GetFileInfo file size %u",file_size));
                length = file_size;
                data = (UBYTE*)SDLM_MallocCallback(length+2);
                if (data == NULL)
                {
                    SDLM_LOG_ERROR(("APIMalloc failed for data."));
                }
                else
                {
                    memset(data, 0, length+2);
                    io_status = APIFFS_Read((const ULONG)file_id, 0, data, &length);
                    SDLM_LOG_INFO(("ApplicationTable file read status [%d], actual length read [%u]",
                    io_status,length));
#ifdef FEATURE_CMAF_2_0
                    if (io_status == FFS_ERR_OK && length == file_size)
                    {
                        list = SDLM_GetAppInfoList();
                        pait_status = SDLM_ParseXMLData(data, list);

                        if ( pait_status == ERROR )
                        {
                            SDLM_LOG_ERROR(("Couldnot parse the PAIT."));
                            SDLM_mhch_PrintMemoryData(data, length);
                        }
                        else
                        {
                            found = TRUE ;
                        }
                    }
                    else
                    {
                        SDLM_LOG_ERROR(("APIFFS_Read failed, status[%x] file[%s]", io_status, app_info_file_name));
                    }
#endif /* FEATURE_CMAF_2_0 */
                    SDLM_FreeCallback(data);
                    data = NULL;
                }
            }
            else
            {
                SDLM_LOG_ERROR(("APIFFS_GetFileInfo failed, file[%s]",app_info_file_name));
            }
            APIFFS_Close((const ULONG)file_id);
        }
        else
        {
            SDLM_LOG_ERROR(("APIFFS_Open failed, file[%s]",app_info_file_name));
        }
        SDLM_FreeCallback(app_info_file_name);
        app_info_file_name = NULL;
    }
    return found ;
}


static void SDLM_mhch_saveAppTableData(UBYTE* fileData, ULONG fileLength)
{
    UBYTE           *full_file_name  = NULL;
    ULONG            file_handle    = 0;
    FFS_ERROR        IO_error       = FFS_ERR_OK;
    SDLM_CFG_INFO    cfg_info      = {0};

    SDLM_DECLARE_FUNCTION("SDLM_mhch_saveAppTableData");
    SDLM_LOG_FN_ENTRY();


    full_file_name = (UBYTE*)SDLM_MallocCallback(MAX_FILENAME);
    if (full_file_name == NULL)
    {
        SDLM_LOG_ERROR(("APIMalloc failed for full_file_name"));
    }
    else
    {
        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_STORAGE_PATH, &cfg_info);

        strncpy((char *)full_file_name, (const char *)cfg_info.storage_path, MAX_FILENAME);

        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_APPLICATION_TABLE_NAME, &cfg_info);

        strncat((char *)full_file_name,(const char *)cfg_info.app_table_name,
            MAX_FILENAME-strlen((const char *)full_file_name));

        SDLM_LOG_INFO(("full_file_name [%s]", full_file_name));

        SDLM_mhch_createDirecoryRecursively(full_file_name);

        IO_error = APIFFS_Delete(full_file_name);// need to check for this TBD

        if ( (IO_error == FFS_ERR_OK) || (IO_error == FFS_ERR_FILE_NOT_FOUND) )
        {
            SDLM_LOG_INFO(("Trying to save AppInfo at location - %s",full_file_name));

            IO_error = APIFFS_Open((const UBYTE *)full_file_name,O_WRONLY,fileLength,TRUE,&file_handle,0);

            if (IO_error != FFS_ERR_OK)
            {
                SDLM_LOG_ERROR(("Failed to save AppInfo on flash!!!! filepath[%s] error code[%d]",full_file_name, IO_error));
            }
            else
            {
                IO_error = APIFFS_Write(file_handle,0,fileData,fileLength,0);

                if (IO_error != FFS_ERR_OK)
                {
                    SDLM_LOG_ERROR(("Failed to write data in xml file!!! error code[%d]", IO_error));
                }

                IO_error = APIFFS_Close(file_handle);

                if (IO_error != FFS_ERR_OK)
                {
                    SDLM_LOG_ERROR(("Problem in closing file after writing data!!! error code[%d]", IO_error));
                }
            }
        }
        else
        {
            SDLM_LOG_ERROR(("Unable to delete previous AppInfo"));
        }

        SDLM_FreeCallback(full_file_name);
    }
}


static BOOLEAN SDLM_mhch_createDirecoryRecursively(UBYTE *fullpath)
{
    USHORT        dir_index      = 0;
    UBYTE        *dir_found      = NULL;
    UBYTE        *temp_file_path = NULL;
    FFS_ERROR     IO_error        = FFS_ERR_OK;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_createDirecoryRecursively");
    SDLM_LOG_FN_ENTRY();

    temp_file_path = (UBYTE*)SDLM_MallocCallback(MAX_FILENAME);

    if (temp_file_path != NULL)
    {
        memset(temp_file_path, 0, MAX_FILENAME);

        SDLM_LOG_INFO(("Received fullpath[%s]", fullpath));

        dir_found = (UBYTE *)strstr((const char*)fullpath, (const char*)"/");
        if (dir_found != NULL)
        {
            while (dir_found)
            {
                for (;fullpath[dir_index] != *dir_found; dir_index++)
                {
                    temp_file_path[dir_index] = fullpath[dir_index];
                }

                temp_file_path[dir_index + 1] = '\0';
                SDLM_LOG_INFO(("creating dir[%s]", temp_file_path));

                IO_error = APIFFS_CreateDirectory(temp_file_path);
                SDLM_LOG_INFO(("APIFFS_CreateDirectory for Filepath[%s] returned %d", temp_file_path, IO_error));

                if (IO_error == FFS_ERR_OK || IO_error == FFS_ERR_DIR_ALREADY_EXISTS)
                {
                    dir_found = (UBYTE *)strstr((const char*)(fullpath + dir_index + 1), (const char*)"/");
                    temp_file_path[dir_index++] = '/';
                    temp_file_path[dir_index + 1] = '\0';
                }
                else
                {
                    SDLM_LOG_ERROR(("APIFFS_CreateDirectory falied to create directory %s", temp_file_path));

                    SDLM_FreeCallback(temp_file_path);
                    return FALSE;
                }
            }
        }
        else
        {
            SDLM_LOG_INFO(("No directory to be created...."));
        }
        SDLM_FreeCallback(temp_file_path);
    }
    else
    {
        SDLM_LOG_ERROR(("Memory allocation failed for file path"));
        return FALSE;
    }
    return TRUE;
}


static UBYTE* SDLM_mhch_constructAbsoluteModuleFilePath(UBYTE* module_name, UBYTE* file_path)
{
    UBYTE          *full_file_name = NULL;
    SDLM_CFG_INFO   cfg_info       = {0};

    SDLM_DECLARE_FUNCTION("SDLM_mhch_constructAbsoluteModuleFilePath");
    SDLM_LOG_FN_ENTRY();

    if(module_name != NULL )
    {
        SDLM_LOG_INFO((" module_name- %s",module_name));
        full_file_name = (UBYTE*)SDLM_MallocCallback(MAX_FILENAME);
        if (full_file_name != NULL)
        {
            strncpy((char *)full_file_name,(const char *)file_path, MAX_FILENAME);
            SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_STORAGE_PATH, &cfg_info);
            strncat((char *)full_file_name,(const char *)cfg_info.storage_path, MAX_FILENAME-strlen((const char *)full_file_name));
            strncat((char *)full_file_name,(const char *)module_name, MAX_FILENAME-strlen((const char *)full_file_name));

            SDLM_LOG_INFO((" full_file_name- %s",full_file_name));
        }
        else
        {
            SDLM_LOG_ERROR(("APIMalloc failed for full_file_name"));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("failed, module_name is null "));
    }
    return full_file_name;

}


static void SDLM_mhch_PrintMemoryData(UBYTE* fileData, ULONG fileLength)
{
    ULONG data_index = 0;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_PrintMemoryData");
    SDLM_LOG_FN_ENTRY();

    if (fileData != NULL)
    {
        SDLM_LOG_INFO(("\n***** Start of the data ****\n"));

        for (data_index = 0; data_index < fileLength; data_index++)
        {
            printf("%c", fileData[data_index]);
        }
        SDLM_LOG_INFO(("\n***** End of the data ****\n"));
    }
}


static void SDLM_mhch_PrintAllModuleInfo(void)
{
    ULONG data_index = 0;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_PrintAllModuleInfo");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("     ALL MODULE INFO    "));

    for (data_index = 0; data_index < g_sdlm_module_info.module_count; data_index++)
    {
        SDLM_LOG_INFO(("module_id[%d] %d ",data_index, g_sdlm_module_info.nm_module_info[data_index].module_id));
        SDLM_LOG_INFO(("name_length[%d] %d ",data_index, g_sdlm_module_info.nm_module_info[data_index].name_length));
        SDLM_LOG_INFO(("name[%d] %s ", data_index, g_sdlm_module_info.nm_module_info[data_index].name));
        SDLM_LOG_INFO(("total_timeout_in_ms[%d] ", g_sdlm_module_info.nm_module_info[data_index].total_timeout_in_ms));
        SDLM_LOG_INFO(("section_period_in_ms[%d] %d ", data_index, g_sdlm_module_info.nm_module_info[data_index].section_period_in_ms));
        SDLM_LOG_INFO(("ver[%d] %d ", data_index, g_sdlm_module_info.nm_module_info[data_index].version));
        SDLM_LOG_INFO(("size[%d] msb[%ld] lsb[%ld] \n",data_index, g_sdlm_module_info.nm_module_info[data_index].size.msb,
            g_sdlm_module_info.nm_module_info[data_index].size.lsb));
    }
}


static void SDLM_mhch_PrintModulePayload(SDLM_MHC_PAYLOAD_INFO *payload,
   MHC_API_HANDLE file_handle)
{

    SDLM_DECLARE_FUNCTION("SDLM_mhch_PrintModulePayload");
    SDLM_LOG_FN_ENTRY();
#ifdef USE_CLIENT_MEMORY
    SDLM_LOG_INFO(("data[%x]", payload->module_data.data));
#else
    SDLM_LOG_INFO(("data[%s]", payload->module_data.data));
#endif

    SDLM_LOG_INFO(("file_handle %x data_length[%d] ", file_handle,
             payload->module_data.data_length));
}

SDLM_API_STATUS  SDLM_API_GetPAITStatus(SDLM_API_HANDLE client_handle , SDLM_PAIT_MODULE_STATUS *pait_status )
{
    SDLM_API_STATUS       status          = SDLM_API_STATUS_OK ;
    BOOLEAN               validate_status = FALSE;
    SDLM_MHCH_INT_SESSION_STATE int_state;
    SDLM_MHCH_APP_CONT_STATE    ac_state;

    SDLM_DECLARE_FUNCTION("SDLM_API_GetPAITStatus");
    SDLM_LOG_FN_ENTRY();

 do {
        /* Parameter check */
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_PAIT_INVALID_CLIENT_HANDLE );
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }

        if ( NULL == pait_status )
        {
            SDLM_LOG_ERROR(("Null Parameter"));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }
        /* By default the g_sdlm_module_info is set to 0 , the default status of pait is therefore
           set to 0 (SDLM_NO_MODULE_EVENTS_RECIEVED) .*/
        if ( g_sdlm_module_info.pait_module_info != SDLM_NO_MODULE_EVENTS_RECIEVED )
        {
            /*Pait module is recieved and either its parsing is success of
              failed is updated in the enum */
            *pait_status = g_sdlm_module_info.pait_module_info;
             break;
        }

        /* Pait module failed to aquire so check if the application container is aquired */
        ac_state = SDLM_mhch_GetAppContStatus();
        if ( ac_state == SDLM_MHCH_APP_CONT_STATE_ACQUIRED )
        {
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_AC_AQUIRED );
            break;
        }
        if ( ac_state == SDLM_MHCH_APP_CONT_STATE_TIMED_OUT )
        {
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_AC_TIMEDOUT );
            break;
        }
        if ( ac_state == SDLM_MHCH_APP_CONT_STATE_WAITING )
        {
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_AC_WAITING );
            break;
        }

        /* Pait module is not aquired check with session status to update the failure */
        int_state = SDLM_mhch_GetSessionState();
        if ( int_state == SDLM_MHCH_INT_SESSION_STATE_SUSPENDED )
        {
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_SESSION_SUSPENDED );
            break;
        }
        if ( int_state == SDLM_MHCH_INT_SESSION_STATE_RESUMED )
        {
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_SESSION_RESUMED );
            break;
        }
        if ( int_state == SDLM_MHCH_INT_SESSION_STATE_CLOSED )
        {
            SDLM_ASSIGN_STATUS( *pait_status ,SDLM_SESSION_CLOSED );
            break;
        }

        SDLM_ASSIGN_STATUS( *pait_status ,SDLM_UNKNOWN_ERROR );

    }while(0);

     SDLM_LOG_FN_EXIT(status);
     return status ;
}

SDLM_API_STATUS SDLM_API_StartDownload (SDLM_API_HANDLE client_handle,
            uint8_t *package_id, uint8_t *download_location )

{
    SDLM_API_STATUS       status          = SDLM_API_STATUS_INVALID_PARAMETER;
    ULONG                 module_index    = 0;
    MHC_API_STATUS        mhc_status      = MHC_API_STATUS_NOT_OK;
    BOOLEAN               validate_status = FALSE;
    BOOLEAN               package_found   = FALSE;
    MHC_API_MODULE_INFO   module_info     = {0};
    SDLM_CFG_INFO         cfg_info        = {0};
    MHC_API_HANDLE        mhc_module_handle = 0;

    SDLM_DECLARE_FUNCTION("SDLM_API_StartDownload");
    SDLM_LOG_FN_ENTRY();

    do
    {
        /* Parameter check */
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            break;
        }

        if ( NULL == package_id || NULL == download_location )
        {
            SDLM_LOG_ERROR(("Null parameter(s) package_id: %x download_location: %x",
                           package_id, download_location));
            break;
        }

        for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
        {
            if(strncmp((const char *)(g_sdlm_module_info.nm_module_info[module_index].name),
                (const char *)package_id, strlen((const char *)package_id)) == 0 )
            {
                status = SDLM_mhch_CreateNewDirectory((char*)download_location);
                if ( status == SDLM_INT_STATUS_OK )
                {
                    SDLM_LOG_INFO(("module_name : [%s] ",g_sdlm_module_info.nm_module_info[module_index].name));
                    SDLM_LOG_INFO(("module_handle : [%x] ",g_sdlm_module_info.mod_info[module_index].module_handle));
                    SDLM_LOG_INFO(("download_location: [%s]",download_location));

                    /* To Download modules which are more than 1MB (above 255 sections),
                       MHC requires the block_size to calculate the total number
                       of sections in that module.

                       Total number of sections = Module Size/Block size

                       In MHC, only after acquiring the root container block_size value is known.
                       Otherwise by default it assumes modules to be of max 255 sections.

                       As of now, mhc_sdlm_client directly configures the SDLM Application container
                       to be acquired without root container info. Hence from sdlm configuration
                       block_size is also passed to MHC to handle larger modules.
                     */
                    SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_BLOCK_SIZE, &cfg_info);

                    SDLM_LOG_INFO(("app_block_size : [%d] ", cfg_info.app_block_size));

                    module_info.block_size = cfg_info.app_block_size;
                    module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_POSIX;
                    module_info.storage.file_path = download_location;
                    module_info.module_id = g_sdlm_module_info.nm_module_info[module_index].module_id;
                    module_info.size = g_sdlm_module_info.nm_module_info[module_index].size;
                    module_info.total_timeout_in_ms = g_sdlm_module_info.nm_module_info[module_index].total_timeout_in_ms;
                    module_info.section_timeout_in_ms = 0;

                    mhc_status = MHC_API_MODULE_OpenModule( g_sdlm_mhch_session_info.mhch_session_handle,
                        &mhc_module_handle,
                        &module_info);
                    g_sdlm_module_info.mod_info[module_index].module_handle = (uint32_t)mhc_module_handle;
                    SDLM_LOG_INFO(("mhc_status : [%x] ",mhc_status));
                    SDLM_LOG_INFO(("module_handle : [%x] ",g_sdlm_module_info.mod_info[module_index].module_handle));
                }
                else
                {
                    SDLM_LOG_ERROR(("Failure to create directory"));
                }
                package_found = TRUE;
                break;
            }
        }
        if ( mhc_status == MHC_API_STATUS_OK )
        {
            status = SDLM_API_STATUS_OK;
            g_sdlm_module_info.mod_info[module_index].module_status = SDLM_API_DOWNLOAD_IN_PROGRESS;
        }
        else if ( package_found == TRUE )
        {
            SDLM_LOG_ERROR(("Package [%s] found but download failed, mhc_status : [%x] ",package_id, mhc_status));
            g_sdlm_module_info.mod_info[module_index].module_status = SDLM_API_DOWNLOAD_FAILED;
            status  = SDLM_API_STATUS_NOT_OK;
        }
        else
        {
            SDLM_LOG_ERROR(("Package [%s] not found ", package_id));
            status  = SDLM_API_STATUS_PACKAGE_NOT_FOUND;
        }
    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return status ;
}

SDLM_API_STATUS SDLM_API_StopDownload (SDLM_API_HANDLE client_handle,
             uint8_t *package_id)
{
    SDLM_API_STATUS       status          = SDLM_API_STATUS_INVALID_PARAMETER;
    ULONG                 module_index    = 0;
    MHC_API_STATUS        mhc_status      = MHC_API_STATUS_NOT_OK;
    BOOLEAN               validate_status = FALSE;
    BOOLEAN               package_found   = FALSE;

    SDLM_DECLARE_FUNCTION("SDLM_API_StopDownload");
    SDLM_LOG_FN_ENTRY();

    do
    {
        /* Parameter check */
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            break;
        }

        if ( NULL == package_id )
        {
            SDLM_LOG_ERROR(("Null parameter(s) package_id: %x", package_id));
            break;
        }

        for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
        {
            if ( strncmp((const char *)(g_sdlm_module_info.nm_module_info[module_index].name), (const char *)package_id, strlen((const char *)package_id)) == 0 )
            {
                if ( g_sdlm_module_info.mod_info[module_index].module_status == SDLM_API_DOWNLOAD_IN_PROGRESS )
                {
                    SDLM_LOG_INFO(("module_name : [%s] ", g_sdlm_module_info.nm_module_info[module_index].name));
                    SDLM_LOG_INFO(("module_handle : [%x] ", g_sdlm_module_info.mod_info[module_index].module_handle));

                    mhc_status = MHC_API_MODULE_DeleteModule( g_sdlm_module_info.mod_info[module_index].module_handle );

                    SDLM_LOG_INFO(("mhc_status : [%x] ",mhc_status));
                    SDLM_LOG_INFO(("module_handle : [%x] ", g_sdlm_module_info.mod_info[module_index].module_handle));
                }
                else
                {
                    SDLM_LOG_ERROR(("Package :[%s] not in download progress state : %d", package_id,
                        g_sdlm_module_info.mod_info[module_index].module_status));
                }
                package_found = TRUE;
                break;
            }
        }

        if ( mhc_status == MHC_API_STATUS_OK )
        {
            status = SDLM_API_STATUS_OK;
        }
        else if ( package_found == TRUE )
        {
            SDLM_LOG_ERROR(("Package [%s] found but mhc module delete failed, mhc_status : [0x%X]",
                package_id, mhc_status));
            status  = SDLM_API_STATUS_NOT_OK;
        }
        else
        {
            SDLM_LOG_ERROR(("Package [%s] not found ", package_id));
            status  = SDLM_API_STATUS_PACKAGE_NOT_FOUND;
        }
    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return status ;
}

SDLM_API_STATUS SDLM_API_GetDownloadStatus (SDLM_API_HANDLE client_handle,
             uint8_t *package_id, SDLM_API_DOWNLOAD_STATUS *download_status)
{
    SDLM_API_STATUS       status          = SDLM_API_STATUS_INVALID_PARAMETER;
    ULONG                 module_index    = 0;
    BOOLEAN               validate_status = FALSE;
    BOOLEAN               package_found   = FALSE;

    SDLM_DECLARE_FUNCTION("SDLM_API_GetDownloadStatus");
    SDLM_LOG_FN_ENTRY();

    do
    {
        /* Parameter check */
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            break;
        }

        if ( NULL == package_id || NULL == download_status )
        {
            SDLM_LOG_ERROR(("Null parameter(s) package_id: %x , download status : %x ", package_id, download_status));
            break;
        }

        for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
        {
            if ( strncmp((const char *)(g_sdlm_module_info.nm_module_info[module_index].name), (const char *)package_id, strlen((const char *)package_id)) == 0 )
            {
                *download_status = g_sdlm_module_info.mod_info[module_index].module_status;
                SDLM_LOG_INFO(("Package : [%s] download_status : [%d] ",package_id, *download_status));
                status = SDLM_API_STATUS_OK;
                package_found = TRUE;
                break;
            }
        }
        if ( package_found == FALSE )
        {
            SDLM_LOG_ERROR(("Package [%s] not found ", package_id));
            status  = SDLM_API_STATUS_PACKAGE_NOT_FOUND;
        }

    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return status ;
}

/* This function will return the downloaded percent of package */
SDLM_API_STATUS SDLM_API_GetDownloadPercent (SDLM_API_HANDLE client_handle,
             uint8_t *package_id, uint16_t * download_percent)
{
    SDLM_API_STATUS       status          = SDLM_API_STATUS_NOT_OK;
    ULONG                 module_index    = 0;
    MHC_API_STATUS        mhc_status      = MHC_API_STATUS_NOT_OK;
    BOOLEAN               validate_status = FALSE;
    BOOLEAN               package_found   = FALSE;
    int                   str_operation_ret_status = EOK;
    MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO module_progress_info;


    SDLM_DECLARE_FUNCTION("SDLM_API_GetDownloadPercent");
    SDLM_LOG_FN_ENTRY();
    do
    {
        if (( NULL == package_id ) ||( NULL == download_percent))
        {
            SDLM_LOG_ERROR(("Null parameter(s) package_id: %x , download percent : %x", package_id, download_percent));
            break;
        }
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            break;
        }
              SDLM_LOG_INFO(("module count : [%d] ", g_sdlm_module_info.module_count));
        for ( module_index = 0; module_index < g_sdlm_module_info.module_count; module_index++ )
        {
           if (ERR_IS_OK(strncmp_s((const char *)(g_sdlm_module_info.nm_module_info[module_index].name),MHC_API_MAX_STRING_LENGTH,
                       (const char *)package_id,strnlen_s((const char *)package_id,STRING_LENGTH_256B), &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                if ( g_sdlm_module_info.mod_info[module_index].module_status == SDLM_API_DOWNLOAD_IN_PROGRESS )
                {
                    SDLM_LOG_INFO(("module_name : [%s] ", g_sdlm_module_info.nm_module_info[module_index].name));
                    SDLM_LOG_INFO(("module_handle : [%x] ", g_sdlm_module_info.mod_info[module_index].module_handle));
                    mhc_status = MHC_API_MODULE_GetDownloadProgressInfo( g_sdlm_module_info.mod_info[module_index].module_handle,&module_progress_info);
                    if (mhc_status == MHC_API_STATUS_OK)
                    {
                        if (module_progress_info.total_sections != 0)
                        {
                            *download_percent = ( module_progress_info.downloaded_sections *100) / module_progress_info.total_sections ;
                            SDLM_LOG_INFO(("download_percent : [%d] ",*download_percent));
                        }
                        else
                        {
                            *download_percent = 0;
                            SDLM_LOG_INFO((" total sections are zero for package [%s] ",package_id));
                        }
                    }
                    else
                    {
                         SDLM_LOG_ERROR(("mhc_status : [%x] ",mhc_status));
                         mhc_status = MHC_API_STATUS_NOT_OK;
                    }
                }
                else
                {
                    if (g_sdlm_module_info.mod_info[module_index].module_status == SDLM_API_DOWNLOAD_SUCCESS)
                    {
                         *download_percent = 100;
                          SDLM_LOG_INFO(("Package :[%s]is success  state : %d", package_id,
                                g_sdlm_module_info.mod_info[module_index].module_status));
                          mhc_status = MHC_API_STATUS_OK;
                    }
                    else
                    {
                          SDLM_LOG_INFO(("Package :[%s] download is timed out/failed/stopped : %d", package_id,
                                g_sdlm_module_info.mod_info[module_index].module_status));
                          mhc_status = MHC_API_STATUS_NOT_OK;
                    }
                }
                package_found = TRUE;
                break;
            }
        }
        if ( package_found == FALSE )
        {
            SDLM_LOG_ERROR(("Package [%s] not found ", package_id));
            status  = SDLM_API_STATUS_PACKAGE_NOT_FOUND;
        }
        if ( mhc_status == MHC_API_STATUS_OK )
        {
            status = SDLM_API_STATUS_OK;
        }
    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return status ;
}

SDLM_API_STATUS SDLM_API_GetPlatformVersion(SDLM_API_HANDLE client_handle,
 SDLM_API_PLATFORM_VERSION_INFO *version)
{
    char*              platform_version    = NULL;
    SDLM_API_STATUS    status              = SDLM_API_STATUS_INVALID_PARAMETER;
    BOOLEAN            validate_status     = FALSE;

    SDLM_DECLARE_FUNCTION("SDLM_API_GetPlatformVersion");
    SDLM_LOG_FN_ENTRY();
    do
    {
        if ( NULL == version )
        {
            SDLM_LOG_ERROR(("Null Version"));
            break;
        }

        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }

        platform_version = GetMHCoreRcsId();
        if ( platform_version == NULL )
        {
            SDLM_LOG_ERROR(("platform_version from GetMHCoreRcsId api is NULL "));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }

        SDLM_LOG_INFO(("platform_version : %s",platform_version));
        strncpy(version->version,(const char*)platform_version, (SDLM_PLATFORM_VERSION_STRING-1));
        status = SDLM_API_STATUS_OK;

    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

SDLM_API_STATUS SDLM_API_deleteDownload (SDLM_API_HANDLE client_handle ,
        uint8_t *path, BOOLEAN subLevelsOnly)
{
    BOOLEAN            validate_status     = FALSE;
    SDLM_API_STATUS    status              = SDLM_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_API_deleteDownload");
    SDLM_LOG_INFO(("request came from client: %d", client_handle));
    SDLM_LOG_INFO(("File or Dir path:  %s", path));
    do
    {
        if ( NULL == path )
        {
            SDLM_LOG_ERROR(("Null Path"));
            status = SDLM_API_STATUS_INVALID_PARAMETER;
            break;
        }

        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            status = SDLM_API_STATUS_INVALID_PARAMETER;
            break;
        }
        status = SDLM_MHCH_RemoveFileOrDir((const char*)path, subLevelsOnly);
    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

SDLM_API_STATUS SDLM_API_VerifyPackageSignature (SDLM_API_HANDLE client_handle, uint8_t *package_id,
        uint8_t *path)
{
    BOOLEAN  validate_status = FALSE;
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;
    SDLM_API_SIGNATURE_VERIFY_STATUS sign_status = SDLM_API_SIGNATURE_VERIFY_FAILED;

    SDLM_DECLARE_FUNCTION("SDLM_API_VerifyPackageSignature");
    SDLM_LOG_INFO(("request came from client: %d", client_handle));
    SDLM_LOG_INFO(("File path:  %s", path));
    do
    {
        if ( NULL == path )
        {
            SDLM_LOG_ERROR(("Null Path"));
            status = SDLM_API_STATUS_INVALID_PARAMETER;
            break;
        }

        validate_status = SDLM_ValidateClientHandle( client_handle );
        if ( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            status = SDLM_API_STATUS_INVALID_PARAMETER;
            break;
        }
        clearCRXStructure();
        status = parseCRX((const char*)path);
        if (status == SDLM_API_STATUS_OK) {
            if (sdlm_mhc_crx.packageType == PACKAGE_TYPE_CISCO_HOSTED) {
                sign_status = SDLM_mhch_VerifyPackageSignature((const char*)path);
                MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus((const char *)package_id, (const int32_t)sign_status);
            }else if (sdlm_mhc_crx.packageType == PACKAGE_TYPE_THIRD_PARTY) {
                // TBD and not completed
                SDLM_LOG_INFO(("parsing the certificate"));
                status = parseCertificate();
            }
        } else {
            MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus((const char *)package_id, (const int32_t)SDLM_API_PARSE_CRX_FAILED);
            break;
        }

    }while(0);
    if (sign_status == SDLM_API_SIGNATURE_VERIFY_SUCCESS) {
        status = SDLM_API_STATUS_OK;
    } else {
        status = SDLM_API_STATUS_NOT_OK;
    }

    SDLM_LOG_FN_EXIT(status);
    return status;
}

SDLM_API_STATUS SDLM_API_SetOTA_InfoUpdate(SDLM_API_HANDLE client_handle, uint8_t* url)
{
    BOOLEAN  validate_status = FALSE;
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;
    IP_UNICAST_DELIVERY deliverDesc = {0};
    SYSTEMUTIL_JSON_Item    swdl_params = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    uint32_t                swdl_param_count;
    USHORT                  param_index;
    SYSTEMUTIL_JSON_Item    current_json_item = NULL;
    UBYTE                   *url_optional_param = NULL;
    USHORT                  artifact_version=0;
    BOOLEAN                 mandatory = false;
    BOOLEAN                 is_cancel_download = false;
    UBYTE                   *download_type;
    SDLM_IMAGE_DETAILS_CFG  *sdlm_image_details = NULL;
    SW_DWLD_TYPE            swdldtype = 0xFF;
    SW_DWLD_MODE            swdldmode = 0xFF;
    int                     cmpresult = 0;
    int                     download_type_length = 0;
    int                     main_image_name_length = 0;
    int                     bl2_image_name_length = 0;
    int                     bl3_image_name_length = 0;
    int                     lc_image_name_length = 0;

    SDLM_DECLARE_FUNCTION("SDLM_API_SetOTA_InfoUpdate");

    do
    {
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if( validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            status = SDLM_API_STATUS_INVALID_PARAMETER;
            break;
        }

        SDLM_CFG_RetrieveImageDetails(&sdlm_image_details);

        swdl_params = SYSTEMUTIL_JSON_Parse(
                                    (const char *)url,
                                    g_sdlm_thread_context);
        if(swdl_params!=NULL)
        {
            if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(swdl_params, SDLM_JSON_PARAM_CANCEL_DOWNLOAD)))
            {
                is_cancel_download = SYSTEMUTIL_JSON_Item_GetBool(json_obj);
            }

            if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(swdl_params, SDLM_JSON_PARAM_URL)))
            {
                deliverDesc.unicast_dld_url = SYSTEMUTIL_JSON_Item_GetString(json_obj);
            }

            if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(swdl_params, SDLM_JSON_PARAM_MANDATORY)))
            {
                mandatory = SYSTEMUTIL_JSON_Item_GetBool(json_obj);
            }

            if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(swdl_params, SDLM_JSON_PARAM_ARTIFACT_VERSION)))
            {
                artifact_version = SYSTEMUTIL_JSON_Item_GetUInt32(json_obj);
            }

            if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(swdl_params, SDLM_JSON_PARAM_DOWNLOAD_TYPE)))
            {
                download_type = SYSTEMUTIL_JSON_Item_GetString(json_obj);
            }

            url_optional_param = (UBYTE*)SDLM_MallocCallback(SDLM_UNICAST_URL_OPTION_LENGTH);

            if(url_optional_param != NULL){
                if (is_cancel_download == true)
                {
                    /* Cancel the download */
                    sprintf(url_optional_param, "cancel_download=true");
                }
                else
                {
                    swdldmode = (mandatory == true) ? SW_DWLD_FORCED : SW_DWLD_NORMAL;
                    download_type_length = strnlen_s(download_type, STRING_LENGTH_256B);
                    main_image_name_length = strnlen_s(sdlm_image_details->mainImage, STRING_LENGTH_256B);
                    bl2_image_name_length = strnlen_s(sdlm_image_details->BL2Image, STRING_LENGTH_256B);
                    bl3_image_name_length = strnlen_s(sdlm_image_details->BL3Image, STRING_LENGTH_256B);
                    lc_image_name_length = strnlen_s(sdlm_image_details->BL2CFGImage, STRING_LENGTH_256B);

                    if (ERR_IS_OK(strncmp_s(download_type,
                                       download_type_length,
                                       sdlm_image_details->mainImage,
                                       (download_type_length + main_image_name_length + abs(download_type_length - main_image_name_length))/2,  /* Find greatest of two */
                                       &cmpresult)) && (cmpresult == 0))
                    {
                        swdldtype =  SW_DWLD_PRIMARY;
                    }
                    else if (ERR_IS_OK(strncmp_s(download_type,
                                       download_type_length,
                                       sdlm_image_details->BL2Image,
                                       (download_type_length + bl2_image_name_length + abs(download_type_length - bl2_image_name_length))/2,  /* Find greatest of two */
                                       &cmpresult)) && (cmpresult == 0))
                    {
                        swdldtype =  SW_DWLD_SECONDARY;
                    }
                    else if (ERR_IS_OK(strncmp_s(download_type,
                                       download_type_length,
                                       sdlm_image_details->BL2CFGImage,
                                       (download_type_length + lc_image_name_length + abs(download_type_length - lc_image_name_length))/2,  /* Find greatest of two */
                                       &cmpresult)) && (cmpresult == 0))
                    {
                        swdldtype =  SW_DWLD_BL2CFG;
                    }
                    else if (ERR_IS_OK(strncmp_s(download_type,
                                       download_type_length,
                                       sdlm_image_details->BL3Image,
                                       (download_type_length + bl3_image_name_length + abs(download_type_length - bl3_image_name_length))/2,  /* Find greatest of two */
                                       &cmpresult)) && (cmpresult == 0))
                    {
                        swdldtype =  SW_DWLD_BL3;
                    }
                    else
                    {
                        SDLM_LOG_ERROR(("Unsupported download_type %s", download_type));
                    }

                    sprintf(url_optional_param, "version:%d&type=%d&download_mode=%d", artifact_version, swdldtype, swdldmode);
                }

                deliverDesc.unicast_dld_url_option = url_optional_param;

                if (APISetIPDownloadURL(&deliverDesc)==SDLM_API_STATUS_OK)
                {
                    status = SDLM_API_STATUS_OK;
                }
                SDLM_FreeCallback(url_optional_param);
            }

            SYSTEMUTIL_JSON_Item_Delete(swdl_params);
        }
    }while(0);

    return status;
}


#ifdef SDLM_NOTIFY_OTA_UPDATE
SDLM_API_STATUS SDLM_API_SetOTA_Updated_Status (SDLM_API_HANDLE client_handle, SDLM_API_OTA_UPDATED_STATUS updated_status)
{
    BOOLEAN  validate_status = FALSE;
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;
    SDLM_CFG_INFO cfg_info = {0};

    SDLM_DECLARE_FUNCTION("SDLM_API_SetOTA_Updated_Status");
    SDLM_LOG_INFO(("request came from client: %d", client_handle));
    SDLM_LOG_INFO(("Updated OTA Status:  %d", updated_status));

    SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_ENABLE_CLOUD_SYNC, &cfg_info);

    if(TRUE == cfg_info.sdlm_cloudsync_flag)
    {
        do
        {
            validate_status = SDLM_ValidateClientHandle( client_handle );
            if( validate_status != TRUE )
            {
                SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
                status = SDLM_API_STATUS_INVALID_PARAMETER;
                break;
            }
            g_ota_updated_status = updated_status;
#ifdef ALIGN_WITH_OVP
            PostEventToVWSNWMThread(VWS_NWM_EVENT_OTA_UPDATE_STATUS, &g_ota_updated_status,sizeof(SDLM_API_OTA_UPDATED_STATUS));
#endif /*ALIGN_WITH_OVP*/
            status = SDLM_API_STATUS_OK;
        }while(0);
    }
    else
    {
        g_ota_updated_status = SDLM_API_OTA_UPDATED_STATUS_SUCCESS;
        status = SDLM_API_STATUS_OK;
    }

    SDLM_LOG_FN_EXIT(status);
    return status;
}

SDLM_API_STATUS SDLM_API_GetOTA_Updated_Status (SDLM_API_OTA_UPDATED_STATUS *updated_status)
{
    SDLM_CFG_INFO cfg_info = {0};

    SDLM_DECLARE_FUNCTION("SDLM_API_GetOTA_Updated_Status");
    if(updated_status != NULL )
    {
        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_ENABLE_CLOUD_SYNC, &cfg_info);

        *updated_status = ((TRUE == cfg_info.sdlm_cloudsync_flag) ? g_ota_updated_status : SDLM_API_OTA_UPDATED_STATUS_SUCCESS);

        SDLM_LOG_INFO(("Updated OTA Status:  %d", *updated_status));
    }
    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return SDLM_API_STATUS_OK;
}
#endif

SDLM_API_STATUS SDLM_API_Notify_Sac_Status ()
{
    SDLM_CFG_INFO cfg_info = {0};

    SDLM_DECLARE_FUNCTION("SDLM_API_Notify_Sac_Status");
    SDLM_LOG_INFO(("SDLM_API_Notify_Sac_Status:  %d", g_sac_status));
    SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_ENABLE_CLOUD_SYNC, &cfg_info);
    /* if sac status ok then only notify */
    if((g_sac_status == SDLM_VGDRM_SAC_STATUS_OK) && (TRUE == cfg_info.sdlm_cloudsync_flag))
    {
        /* emit the sac status signal */
        MHC_SDLM_CLIENT_NotifySACStatus(g_sac_status, f_swdl_bootstrap_delay);
    }
    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return SDLM_API_STATUS_OK;
}

SDLM_API_STATUS SDLM_API_Update_Sac_Status (SDLM_VGDRM_SAC_STATUS sac_status, int swdl_bootstrap_delay)
{
    SDLM_CFG_INFO cfg_info = {0};

    SDLM_DECLARE_FUNCTION("SDLM_API_Update_Sac_Status");
    SDLM_LOG_INFO(("SDLM_API_Update_Sac_Status:  %d swdl_bootstrap__delay : %d", sac_status, swdl_bootstrap_delay));
    SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_ENABLE_CLOUD_SYNC, &cfg_info);
    g_sac_status = sac_status;
    f_swdl_bootstrap_delay = swdl_bootstrap_delay;
    if((g_sac_status == SDLM_VGDRM_SAC_STATUS_OK) && (TRUE == cfg_info.sdlm_cloudsync_flag))
    {
        /* emit the sac status signal */
        MHC_SDLM_CLIENT_NotifySACStatus(sac_status, swdl_bootstrap_delay);
    }
    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return SDLM_API_STATUS_OK;
}

SDLM_API_STATUS SDLM_API_Update_Deployment_Mode(int deploymentMode)
{
    SDLM_DECLARE_FUNCTION("SDLM_API_Update_Deployment_Mode");

    SDLM_LOG_INFO(("SDLM_API_Update_Deployment_Mode deploymentMode %d",deploymentMode));
     /* emit the deployment mode signal */
    MHC_SDLM_CLIENT_NotifyDeploymentMode(deploymentMode);

    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return SDLM_API_STATUS_OK;
}

SDLM_API_STATUS SDLM_API_Update_App_Installation_Complete(int appInstallationStatus)
{
    SDLM_DECLARE_FUNCTION("SDLM_API_Update_App_Installation_Complete");

    SDLM_LOG_INFO(("SDLM_API_Update_App_Installation_Complete appInstallationStatus %d",appInstallationStatus));
     /* emit the app installation status signal */
    MHC_SDLM_CLIENT_NotifyAppInstallationComplete(appInstallationStatus);

    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return SDLM_API_STATUS_OK;
}

SDLM_API_STATUS SDLM_API_Get_Package_Count(int *count)
{
    SDLM_API_STATUS     status              = SDLM_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_API_Get_Package_Count");

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_sdlm_pkg_info);

    if(count !=NULL){
        *count = f_sdlm_package_info.apps_count ;
        status              = SDLM_API_STATUS_OK;
        SDLM_LOG_INFO(("apps_count %d ",f_sdlm_package_info.apps_count));
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_sdlm_pkg_info);
    return status;
}

SDLM_API_STATUS SDLM_API_Get_Package_Info(int appIndex,_out_ SDLM_PACKAGE_INFO *sdlmAppInfo)
{
    SDLM_API_STATUS     status              = SDLM_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_API_Get_SDLM_Package_Info");

    if (NULL != sdlmAppInfo)
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_sdlm_pkg_info);

        if(appIndex < f_sdlm_package_info.apps_count &&
            (f_sdlm_package_info.sdlm_package_info[appIndex].is_valid == TRUE))
        {
            if(EOK != memcpy_s(sdlmAppInfo,sizeof(SDLM_PACKAGE_INFO) ,&f_sdlm_package_info.sdlm_package_info[appIndex],sizeof(SDLM_PACKAGE_INFO)))
            {
                SDLM_LOG_ERROR((" Failed coping the sdlm_package_info "));
                status = SDLM_API_STATUS_NOT_OK;
            }
            else
            {
                status = SDLM_API_STATUS_OK;
            }
        }

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_sdlm_pkg_info);
    }

    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return status;
}

SDLM_API_STATUS SDLM_API_Set_SDLM_Package_Info(SDLM_API_HANDLE client_handle, uint8_t* apps_info)
{

    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    SYSTEMUTIL_JSON_Item    json_obj_temp = NULL;
    SDLM_API_STATUS     status              = SDLM_API_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item    sdlm_app_info_root_obj = NULL;
    uint32_t arr_size = 0;
    uint16_t arr_idx = 0;
    const char *app_name = NULL;
    const char *app_version = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_API_Set_SDLM_Package_Info");
    SDLM_LOG_INFO((" apps_info!= %s ",apps_info));

    do
    {
        /* Parsing the  JSON response data
             Response would be =>
        {
            "packageInfo": [{
                "packageName": "bundledapps",
                "packageVersion": "02.00.08"
            }]
        }*/
        if(NULL == apps_info)
        {
            SDLM_LOG_ERROR(("Got NULL apps_info  !"));
            break;
        }
        sdlm_app_info_root_obj = SYSTEMUTIL_JSON_Parse((const char *)apps_info, g_sdlm_thread_context);

        if (NULL == sdlm_app_info_root_obj)
        {
            SDLM_LOG_ERROR(("Got NULL Root object !"));
            break;
        }
        SDLM_LOG_INFO(("Got SDLM_APPS Root object !"));

        json_obj = SYSTEMUTIL_JSON_Object_GetItem(sdlm_app_info_root_obj, SDLM_JSON_PARAM_DOWNLOADED_PACKAGE_INFO);

        arr_size = SYSTEMUTIL_JSON_Array_GetSize(json_obj);

        SDLM_LOG_INFO(("Number of SDLM_APPS  : %d", arr_size));
        if (arr_size < 0)
        {
            SDLM_LOG_ERROR(("Got EMPTY Service Array object !"));
            break;
        }

        (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_sdlm_pkg_info);

        if ( EOK != memset_s(&f_sdlm_package_info,sizeof(f_sdlm_package_info),0,sizeof(f_sdlm_package_info)))
        {
            SDLM_LOG_ERROR(("Failed memset"));
            status = SDLM_API_STATUS_NOT_OK;
        }
        else
        {
            f_sdlm_package_info.apps_count = (int)arr_size;

            for(arr_idx = 0; arr_idx < arr_size; arr_idx++)
            {
                if (NULL == (array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_obj,arr_idx)))
                {
                    SDLM_LOG_ERROR(("!!!!!!SYSTEMUTIL_JSON_Array_GetItem() returns NULL object!!!!!!!"));
                    continue;
                }

                if (NULL != (json_obj_temp = SYSTEMUTIL_JSON_Object_GetItem(array_obj, SDLM_JSON_PARAM_DOWNLOADED_PACKAGE_NAME)))
                {
                    app_name = SYSTEMUTIL_JSON_Item_GetString(json_obj_temp);
                    if (EOK != memcpy_s(f_sdlm_package_info.sdlm_package_info[arr_idx].package_name,strnlen_s(app_name,(size_t)ENG_MAX_PACKAGEINFO_NAME_LENGTH),
                        app_name, strnlen_s(app_name,(size_t)ENG_MAX_PACKAGEINFO_NAME_LENGTH)))
                    {
                        SDLM_LOG_ERROR(("Failed to copy sdlm_package name"));
                        status = SDLM_API_STATUS_NOT_OK;
                        break;
                    }

                    SDLM_LOG_INFO(("Got package name   info "));
                    json_obj_temp = SYSTEMUTIL_JSON_Object_GetItem(array_obj, SDLM_JSON_PARAM_DOWNLOADED_PACKAGE_VERSION);
                    if (NULL != json_obj_temp)
                    {
                        app_version = SYSTEMUTIL_JSON_Item_GetString(json_obj_temp);
                        if(EOK != memcpy_s(f_sdlm_package_info.sdlm_package_info[arr_idx].package_version,strnlen_s(app_version,(size_t)ENG_MAX_PACKAGEINFO_VERSION_LENGTH),
                            app_version, strnlen_s(app_version,(size_t)ENG_MAX_PACKAGEINFO_VERSION_LENGTH)))
                        {
                            SDLM_LOG_ERROR(("Failed to copy the sdlm package version  "));
                            status = SDLM_API_STATUS_NOT_OK;
                            break;
                        }
                        SDLM_LOG_INFO(("Package version  %s \n", f_sdlm_package_info.sdlm_package_info[arr_idx].package_version));

                        f_sdlm_package_info.sdlm_package_info[arr_idx].is_valid=TRUE;
                        status = SDLM_API_STATUS_OK;
                    }
                    SDLM_LOG_INFO((" Package name %s ", f_sdlm_package_info.sdlm_package_info[arr_idx].package_name));
                }
            }
        }

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_sdlm_pkg_info);
    }while(0);

    if(sdlm_app_info_root_obj != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(sdlm_app_info_root_obj);
    }

    SDLM_LOG_FN_EXIT(SDLM_API_STATUS_OK);
    return status;
}


SDLM_INT_STATUS SDLM_MHCH_RegisterWaitingRoomStatusHandler()
{
    SDLM_INT_STATUS ret = SDLM_INT_STATUS_NOT_OK;
    STATUS status = OK;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_RegisterWaitingRoomStatusHandler");
    SDLM_LOG_INFO(("Registering waiting room status callback with VWS NWM"));

#ifdef ALIGN_WITH_OVP
    status = VWS_NWM_RegisterWaitingRoomStatusHandler(SDLM_mhch_waitingRoomStatusCallback);
#endif /*ALIGN_WITH_OVP*/
    if (status == OK)
    {
        ret = SDLM_INT_STATUS_OK;
    }
    else
    {
        SDLM_LOG_ERROR(("Failed in registering waiting room status handler, status:%x",status));
    }
    SDLM_LOG_FN_EXIT(ret);
    return ret;
}

static void SDLM_mhch_waitingRoomStatusCallback(BOOLEAN inWaitingRoom, USHORT waitingTime, USHORT retryCount)
{
    SDLM_DECLARE_FUNCTION("SDLM_mhch_waitingRoomStatusCallback");
    f_in_waiting_room = (bool)inWaitingRoom;
    SDLM_LOG_INFO(("Waiting room status callback with inWaitingRoom %d waitingTime:%d retryCount:%d ", f_in_waiting_room, waitingTime, retryCount));
    SDLM_MHCH_NotifyWaitingRoomStatus(f_in_waiting_room);
}

SDLM_INT_STATUS SDLM_MHCH_NotifyWaitingRoomStatus ()
{
    SDLM_DECLARE_FUNCTION("SDLM_MHCH_NotifyWaitingRoomStatus");

    SDLM_LOG_INFO(("Waiting room status callback with inWaitingRoom %d ", f_in_waiting_room));
    MHC_SDLM_CLIENT_NotifyWaitingRoomStatus(f_in_waiting_room);

    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
    return SDLM_INT_STATUS_OK;
}

static SDLM_API_SIGNATURE_VERIFY_STATUS SDLM_mhch_VerifyPackageSignature(const char *file_path)
{
    SDLM_API_SIGNATURE_VERIFY_STATUS status = SDLM_API_SIGNATURE_VERIFY_FAILED;
    VGC_AI_Handle obj_handle = 0;
    VGC_AI_STATUS vgc_status = VGC_AI_STATUS_FAIL;
    BOOLEAN object_created = FALSE;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_VerifyAppSignature");

    do
    {
        vgc_status = VGC_AI_Init();
        if (VGC_AI_STATUS_OK == vgc_status) {
            SDLM_LOG_INFO(("VGC_AI_Init success"));
        } else {
            SDLM_LOG_INFO(("VGC_AI_Init failed"));
            return SDLM_API_SIGNATURE_VERIFY_FAILED;
        }
        vgc_status = VGC_AI_SoftwareDownload_CreateObject(&obj_handle);

        if (VGC_AI_STATUS_OK == vgc_status) {
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CreateObject success"));
            object_created = TRUE;
        } else {
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CreateObject failed"));
            break;
        }

        vgc_status = SDLM_mhch_SetChunks(file_path, obj_handle);
        if (vgc_status != VGC_AI_STATUS_OK){
            break;
        }
        vgc_status = VGC_AI_SoftwareDownload_CheckSignature(obj_handle);

        if(VGC_AI_STATUS_OK == vgc_status)
        {
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CheckSignature success"));
            status = SDLM_API_SIGNATURE_VERIFY_SUCCESS;
        } else if(VGC_AI_STATUS_OBJECT_NOT_FOUND == vgc_status){
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CheckSignature VGC_AI_STATUS_OBJECT_NOT_FOUND"));
            break;
        } else if(VGC_AI_STATUS_INVALID_REQUEST == vgc_status){
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CheckSignature VGC_AI_STATUS_INVALID_REQUEST"));
            break;
        } else if(VGC_AI_STATUS_FAIL == vgc_status){
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CheckSignature VGC_AI_STATUS_FAIL"));
            break;
        } else {
            status = SDLM_API_SIGNATURE_VERIFY_UNKOWN;
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_CheckSignature unknown status"));
            break;
        }
    } while(0);

    if (object_created == TRUE) {
        vgc_status = VGC_AI_SoftwareDownload_DestroyObject(obj_handle);
    }
    if ( (VGC_AI_STATUS_OK != VGC_AI_Term()) || (VGC_AI_STATUS_OK != vgc_status) )  {
        status = SDLM_API_SIGNATURE_VERIFY_FAILED;
    }

    return status;
}

static VGC_AI_STATUS SDLM_mhch_SetChunks(const char *file_path, VGC_AI_Handle obj_handle)
{
    VGC_AI_STATUS vgc_ai_status = VGC_AI_STATUS_FAIL;
    uint32_t total_size = 0, block_read = 0, mod, num_chunks=0, chunk_index = 0;
    int input_fd = -1, seek_pos = -1;
    uint8_t *chunk_data = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_SetChunks");
    SDLM_LOG_INFO(("SDLM_mhch_SetChunks......"));

    total_size = sdlm_mhc_crx.appDataLen;
    block_read = BLOCK_SIZE;
    if (total_size > block_read) {
        mod = total_size % block_read;
        num_chunks = total_size / block_read;
        if (mod > 0){
            num_chunks += 1;
        }
    } else {
        mod = total_size;
        num_chunks = 1;
    }
    SDLM_LOG_INFO(("number of chunks: %d", num_chunks));
    SDLM_LOG_INFO(("modulus: %d", mod));
    do
    {
        vgc_ai_status = VGC_AI_SoftwareDownload_SetInfo(obj_handle, num_chunks, sdlm_mhc_crx.appSign, sdlm_mhc_crx.appSignLen);
        if(VGC_AI_STATUS_OK == vgc_ai_status) {
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_SetInfo success"));
        } else {
            SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_SetInfo failed"));
            break;
        }

        input_fd = open(file_path, O_RDONLY);
        if ( input_fd != -1 )
        {
            chunk_data = (uint8_t*)malloc(sizeof(uint8_t) * block_read+1);
            if (chunk_data == NULL){
                SDLM_LOG_ERROR(("Unable to allocate memory: [%s] ", strerror(errno)));
                break;
            } else {
                SDLM_LOG_INFO(("allocate memory: [%d] ", block_read));
            }
            for (chunk_index = 0; chunk_index < num_chunks; chunk_index++)
            {
                seek_pos = sdlm_mhc_crx.appDataStartPos + (chunk_index * block_read);
                SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_SetChunk seek position: %d", seek_pos));
                if (chunk_index+1 == num_chunks && mod > 0 ) {
                    block_read = mod;
                }
                fetchData(seek_pos, block_read, input_fd, false, &chunk_data);
                vgc_ai_status = VGC_AI_SoftwareDownload_SetChunk(obj_handle, chunk_index, chunk_data, block_read);

                if(VGC_AI_STATUS_OK == vgc_ai_status)
                {
                    SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_SetChunk [%d] success", chunk_index));
                } else {
                    SDLM_LOG_INFO(("VGC_AI_SoftwareDownload_SetChunk [%d] failed", chunk_index));
                    break;
                }
            }
            if (chunk_data) {
                SDLM_LOG_INFO(("freeing chunk data"));
                free(chunk_data);
                chunk_data = NULL;
            }
            close(input_fd);
        } else {
            SDLM_LOG_ERROR(("Failed to open file [%s] in read only mode", file_path));
        }
    } while(0);
    return vgc_ai_status;
}

SDLM_API_STATUS SDLM_MHCH_RemoveFileOrDir(const char* path, BOOLEAN subLevelsOnly)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("SDLM_MHCH_RemoveFileOrDir");
    DIR *theFolder = opendir(path);
    struct dirent *nextFile;
    char filepath[255];

    if(subLevelsOnly)
    {
        /*Removes all files/dir's entries from provided path*/
        if (theFolder != NULL) {
            while ((nextFile = readdir(theFolder)) != NULL) {
                SDLM_LOG_INFO(("File name: %s", nextFile->d_name));
                sprintf(filepath, "%s/%s", path, nextFile->d_name);
                if (strcmp(nextFile->d_name, ".") == 0 || strcmp(nextFile->d_name, "..") == 0) {
                    SDLM_LOG_INFO(("Ignore ., .. files"));
                } else {
                    status = SDLM_mhch_Remove(filepath);
                }
            }
            closedir(theFolder);
        }
    }
    else {
        status = SDLM_mhch_Remove(path);
    }

    return status;
}

static SDLM_API_STATUS SDLM_mhch_Remove(const char *path)
{
    int stat;
    SDLM_API_STATUS    status              = SDLM_API_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Remove");

    stat = remove(path);
    if (stat == 0) {
        SDLM_LOG_INFO(("file/dir: %s removed successfully", path));
        status = SDLM_API_STATUS_OK;
    } else {
        SDLM_LOG_ERROR(("Failed to remove file/dir: [%s] ", strerror(errno)));
    }
    return status;
}

static void SDLM_mhch_DeleteFile(UBYTE* file_path)
{
    int ret;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_DeleteFile");

    SDLM_LOG_INFO(("Deleting file: %s",file_path));

    ret = unlink((const char*)file_path);
    if ( ret == 0 )
    {
        SDLM_LOG_INFO(("unlink(%s) success with ret [%d] ",file_path, ret));
    }
    else
    {
        perror("unlink failed: ");
        SDLM_LOG_ERROR(("unlink(%s) failed with ret [%d] ",file_path, ret));
    }
}


static SDLM_INT_STATUS SDLM_mhch_CreateNewDirectory(char* new_dir_path)
{
    SDLM_INT_STATUS   status         = SDLM_INT_STATUS_NOT_OK;
    char             *full_file_name = NULL;
    char             *token          = NULL;
    char             *master         = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_CreateNewDirectory");

    SDLM_LOG_INFO(("creating dir: %s",new_dir_path));

    full_file_name = (char*)SDLM_MallocCallback(MAX_FILENAME);
    if ( full_file_name != NULL )
    {
        memset(full_file_name, 0, MAX_FILENAME);

        master = strdup(new_dir_path);
        if (master != NULL )
        {
            token = strtok(master, "/");
            SDLM_LOG_INFO(("token is: %s",token));
        }

        strcpy((char *)full_file_name, "/");
        while ( token != NULL )
        {
            if ( strstr(token, ".") == NULL )
            {
                strncat((char *)full_file_name,(const char *)token, strlen(token));
                strncat((char *)full_file_name,(const char *)"/", strlen("/"));
                SDLM_LOG_INFO(("full_file_name is: %s ",full_file_name));

                if( (0 != mkdir((const char*)full_file_name, SDLM_DIRECTORY_PERMISSIONS)) &&
                    (errno != EEXIST ))
                {
                    SDLM_LOG_ERROR(("mkdir for dir:%s returns with errno: %d", master, errno));
                    status = SDLM_INT_STATUS_NOT_OK;
                    break;
                }
            }
            else
            {
                SDLM_LOG_INFO(("Ignoring token: %s  containing the file extension",token));
            }

            token = strtok(NULL, "/");
            SDLM_LOG_INFO(("token is: %s ",token));

            status = SDLM_INT_STATUS_OK;
        }

        SDLM_LOG_INFO((" full_file_name- %s",full_file_name));

        SDLM_FreeCallback(full_file_name);
        if ( master != NULL )
        {
            free(master);
        }

    }
    else
    {
        SDLM_LOG_ERROR(("APIMalloc failed for full_file_name"));
    }

    return(status);
}

static STATUS SDLM_CheckAppTableVersionInCarousel(UBYTE* data, ULONG file_size, UBYTE* version)
{
    STATUS              ver_status        = ERROR;
    int                 read_bytes_tmp    = 0;
    UBYTE              *full_file_name    = NULL;
    UBYTE              *module_name       = NULL;
    SDLM_CFG_INFO       cfg_info          = {0};
    int                 file_desc_tmp;

    SDLM_DECLARE_FUNCTION("SDLM_CheckAppTableVersionInCarousel");

    SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_APPLICATION_TABLE_NAME, &cfg_info);
    module_name = (UBYTE *)cfg_info.app_table_name;

    full_file_name = SDLM_mhch_constructAbsoluteModuleFilePath(module_name,(UBYTE*)TEMP_FILEPATH);

    if ( full_file_name != NULL )
    {

        memset(data, 0, file_size+2);
        file_desc_tmp = open(full_file_name,O_RDONLY);

        if ( file_desc_tmp != -1 )
        {
            read_bytes_tmp = read(file_desc_tmp,data,file_size);
            if ( read_bytes_tmp > 0 )
            {
                ver_status = SDLM_ProcessPAITXMLVersion(data,version);
            }
            else
            {
                SDLM_LOG_ERROR(("read failed with [%d] ", read_bytes_tmp));
            }

            if ( close(file_desc_tmp) != 0 )
            {
                SDLM_LOG_ERROR(("Failed to close file [%s]", full_file_name));
            }
        }
        else
        {
            SDLM_LOG_ERROR(("Failed to open file[%s] in read only mode", full_file_name));
        }
        SDLM_FreeCallback(full_file_name);
    }
    else
    {
        SDLM_LOG_ERROR(("Error in SDLM_mhch_constructAbsoluteModuleFilePath for file %s",
           full_file_name));
    }
    return ver_status;
}

static STATUS SDLM_Check_AppTableVersionInPersistence(UBYTE* version)
{
    FFS_ERROR           io_status                 = FFS_ERR_OK;
    STATUS              ver_status               = ERROR;
    UBYTE              *data                     = NULL;
    UBYTE              *app_info_file_name       = NULL;
    ULONG               file_id                  = 0;
    ULONG               file_size                = 0;
    ULONG               length                   = 0;
    SDLM_CFG_INFO       cfg_info                 = {0};
    APP_INFO_LIST**     prev_list                = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_Check_AppTableVersionInPersistence");

    app_info_file_name = (UBYTE*)SDLM_MallocCallback(MAX_FILENAME);

    if ( app_info_file_name != NULL )
    {
        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_STORAGE_PATH, &cfg_info);
        strncpy((char *)app_info_file_name,(const char*) cfg_info.storage_path, MAX_FILENAME);

        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_APPLICATION_TABLE_NAME, &cfg_info);

        strncat((char *)app_info_file_name,(const char *)cfg_info.app_table_name,
            MAX_FILENAME-strlen((const char *)app_info_file_name));

        SDLM_LOG_INFO(("Opening file[%s]", app_info_file_name));
        io_status = APIFFS_Open((const UBYTE *)app_info_file_name, O_RDONLY, 0, FALSE, &file_id, 0);

        SDLM_LOG_INFO(("ffs status is [%d]",io_status));

        if ( io_status == FFS_ERR_OK )
        {
            io_status = APIFFS_GetFileInfo(app_info_file_name,&file_id,&file_size);

            if ( io_status == FFS_ERR_OK )
            {
                SDLM_LOG_INFO(("APIFFS_GetFileInfo file size %u",file_size));
                length = file_size;
                data = (UBYTE*)SDLM_MallocCallback(length+2);

                if ( data != NULL )
                {
                    memset(data, 0, length+2);

                    io_status = APIFFS_Read((const ULONG)file_id, 0, data, &length);

                    SDLM_LOG_INFO(("ApplicationTable file read status [%d], actual length read [%u]",
                        io_status,length));

                    if ( io_status == FFS_ERR_OK && length == file_size )
                    {
                        prev_list = SDLM_GetAppInfoListToUnInstall();
                        ver_status = SDLM_ParseXMLData(data, prev_list);
                        if( OK == ver_status )
                        {
                            *version = (*prev_list)->version;
                            SDLM_LOG_INFO(("Got stored AppCatalog version[%d] with listSize[%d]", *version, (*prev_list)->listSize));
                        }
                        else
                        {
                            SDLM_LOG_ERROR(("SDLM_ParseXMLData failed, status[%x]", ver_status));
                        }
                    }
                    else
                    {
                        SDLM_LOG_ERROR(("APIFFS_Read failed, status[%x] file[%s]", io_status, app_info_file_name));
                    }

                    SDLM_FreeCallback(data);
                    data = NULL;
                }
                else
                {
                     SDLM_LOG_ERROR(("APIMalloc failed for size[%d]", length+2));
                }

            }
            else
            {
                SDLM_LOG_ERROR(("APIFFS_GetFileInfo failed, file[%s]",app_info_file_name));
            }
            APIFFS_Close((const ULONG)file_id);
        }
        else
        {
            SDLM_LOG_ERROR(("APIFFS_Open failed, file[%s]",app_info_file_name));
        }

        SDLM_FreeCallback(app_info_file_name);
        app_info_file_name = NULL;
    }
    else
    {
        SDLM_LOG_ERROR(("APIMalloc failed for app_info_file_name."));
    }
    return ver_status;
}

/* This function compares the App Table version of current mhc braodcast with the App Table version
     in the flash. if they are different, updates the flash version.
  */
static SDLM_INT_STATUS SDLM_UpdateAppTableVersion(void)
{
    SDLM_INT_STATUS         status             = SDLM_INT_STATUS_NOT_OK;
    UBYTE                  *data               = NULL;
    ULONG                   file_size          = 0;
    ULONG                   app_table_index    = 0;
    UBYTE                   tmp_version,mnt_version;

    SDLM_DECLARE_FUNCTION("SDLM_UpdateAppTableVersion");

    SDLM_LOG_INFO(("SDLM_mhch_HandleAppTableModule app_table_found %d ",
        g_sdlm_module_info.app_table_found));

    if ( g_sdlm_module_info.app_table_found )
    {
        app_table_index = g_sdlm_module_info.app_table_index;
        file_size = g_sdlm_module_info.nm_module_info[app_table_index].size.lsb;

        data = (UBYTE*)SDLM_MallocCallback(file_size+2);

        if ( data != NULL )
        {
            status = SDLM_CheckAppTableVersionInCarousel(data,file_size,&tmp_version);
            SDLM_LOG_INFO(("version_tmp %d ",tmp_version));

            if ( status == OK )
            {
                status = SDLM_Check_AppTableVersionInPersistence(&mnt_version);

                if ( status == OK )
                {
                    SDLM_LOG_INFO(("Comparing tmp_ver[%d] with mnt_ver[%d] ",tmp_version, mnt_version));
                    if(tmp_version == mnt_version)
                    {
                        SDLM_LOG_INFO(("App Table version is matching"));
                    }
                    else
                    {
                        SDLM_mhch_saveAppTableData(data,file_size);
                    }
                }
                else
                {
                    SDLM_LOG_ERROR(("SDLM_Check_AppTableVersionInPersistence Failed"));
                    SDLM_mhch_saveAppTableData(data,file_size);
                }
                status = SDLM_INT_STATUS_OK;
            }
            else
            {
                SDLM_LOG_ERROR(("SDLM_CheckAppTableVersionInCarousel Failed"));
                status = SDLM_INT_STATUS_NOT_OK;
            }
            SDLM_FreeCallback(data);
        }
        else
        {
            SDLM_LOG_ERROR(("Failed to allocate memory of size[%d]", (file_size+2)));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("Failed to find app table from broadcast"));
    }
    return status ;
}

SDLM_API_STATUS SDLM_API_setHDDPowerState (SDLM_API_HANDLE client_handle,BOOLEAN power_state)
{
    BOOLEAN             validate_status     = FALSE;
    SDLM_API_STATUS     status              = SDLM_API_STATUS_OK;
    XSTATUS      devman_status     = XSTATUS_ERROR;

    SDLM_DECLARE_FUNCTION("SDLM_API_setHDDPowerState");
    SDLM_LOG_FN_ENTRY();
    do
    {
        /* Parameter check */
        validate_status = SDLM_ValidateClientHandle( client_handle );
        if (validate_status != TRUE )
        {
            SDLM_LOG_ERROR(("Invalid client_handle", validate_status));
            status = SDLM_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (SDLM_HDD_STATE_PVR != hdd_state )
        {
            SDLM_LOG_ERROR(("STB is not in PVR mode"));
            status = SDLM_API_STATUS_NOT_OK;
            break;
        }

        devman_status = DEVICEMAN_SetClientPowerNeed(sdlm_deviceman_handle,
                                            E_DEVICEMAN_DEVICE_DISK1,
                                            power_state);

        if (DEVICEMAN_OK != devman_status )
        {
            status = SDLM_API_STATUS_NOT_OK;
            SDLM_LOG_FATAL(("DEVICEMAN_SetClientPowerNeed Failed status:%d", status));
            break;
        }

        SDLM_LOG_INFO(("Set the Disk power state to %d",power_state));
    } while(0);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

SDLM_API_STATUS SDLM_API_acknowledgeDiskSuspend (BOOLEAN isAllowed)
{
    XSTATUS      devman_status     = XSTATUS_ERROR;
    SDLM_API_STATUS     status     = SDLM_API_STATUS_OK;
    SDLM_DECLARE_FUNCTION("SDLM_API_acknowledgeDiskSuspend");
    SDLM_LOG_FN_ENTRY();
    do
    {
        if(isAllowed == true)
        {

            devman_status = DEVICEMAN_CommandStatusCallback(sdlm_deviceman_handle,
                                             xdev_command_tag,
                                             (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);
            if (DEVICEMAN_OK != devman_status )
            {
                status = SDLM_API_STATUS_NOT_OK;
                SDLM_LOG_FATAL(("DEVICEMAN_CommandStatusCallback Failed status:%d", status));
                break;
            }
        }

    } while(0);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

SDLM_INT_STATUS SDLM_Module_Handler_Init()
{
    SDLM_INT_STATUS                  sdlm_status     = SDLM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    SDLM_DECLARE_FUNCTION("SDLM_Module_Handler_Init");

    status = SYSTEMUTIL_THR_MutexInit(&f_pmutex_sdlm_pkg_info, NULL, NULL);
    if( status != SYSTEMUTIL_STATUS_OK )
    {
        SDLM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", status));
    }
    else
    {
        if(EOK != memset_s(&f_sdlm_package_info,sizeof(f_sdlm_package_info),0,sizeof(f_sdlm_package_info)))
        {
            SDLM_LOG_ERROR(("memset  Failed "));
            sdlm_status=SDLM_INT_STATUS_NOT_OK;
        }
        else
        {
            sdlm_status=SDLM_INT_STATUS_OK;
        }
    }
    return sdlm_status;
}
