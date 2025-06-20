/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  IP                                                  *
*  File Name           :  dlip.c                                              *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  IP                                                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dlutil.h"
#include "dlevent.h"
#include "dltask.h"
#include "dllog.h"
#include "dlip.h"
#include "dlfile.h"

#include "tv_core.h"
#include "appbase.h"
#include "ucos.h"

/* Core */
#include "xtv1_037.h"
#include "device.h"
#include "apiofs.h"
#include "apievent.h"
#include "apirtc.h"
#include "rtc.h"
#include "ucos.h"
#include "bfs.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLMHC_DBG(params)
#else
    #define DL_DBG(params)
#endif
/*------------------------ Static Variables ----------------------*/

/* Catch CMP handle to check update */
static ULONG f_version_handle = 0;
static ULONG f_ip_timer = INVALID_TIMER_ID;

/* Application client Info */
static DL_AD_IP_CLIENT_INFO f_client_info[DL_MODULE_TYPE_MAX];

/*------------------------ Static Declarations ----------------------*/
/* Timer to check version update */
static void StartVersionTimer(void);

static STATUS StartVersionTimerCallback(void);

/* Check and notify version update */
static void CheckVersionUpdate(void);

static void ConvertTimeStrToTimeStamp(TIME_STAMP *p_TimeStamp, UBYTE *p_HttpDate);

static DL_STATUS InitAdAcquisitionCallback(void);

static DL_STATUS ObjNotAcquiredCallback(_in_ TAG handle);

/* Function to store Image asset in bfs got from IP */
static void IPFileHandlerCallback(_in_ ULONG event,_in_ void *payload,_in_ UBYTE payload_size);

static DL_STATUS StoreIPControlModule(DL_PAYLOAD_MODULE *module_payload,UBYTE* data,ULONG data_size);
static DL_STATUS StoreIPResourceImageAsset(DL_PAYLOAD_MODULE *module_payload,UBYTE* data,ULONG data_size);

static void ConvertTimeStrToTimeStamp(TIME_STAMP *p_TimeStamp, UBYTE *p_HttpDate);
/*------------------------ Function Definitions ----------------------*/
void DLIP_Init(void)
{
    
    DL_STATUS status = DL_ERROR;
    IP_NETWK_IFACE ret_path_cfg = {0};
    DL_ENTRY_DBG(("DLIP_Init"));
    DL_DBG(("DLIP_Init : Stub"));
    ret_path_cfg.ifType = IP_IF_ETHERNET;
    status = APIOfsConfigReturnPath(&ret_path_cfg);
    status |= APIOfsConfigReturnPathEx(&ret_path_cfg, IPFileHandlerCallback);
    f_client_info[DL_MODULE_TYPE_CONTROL].client_id = DL_MAX_APP_CLIENT;
    f_client_info[DL_MODULE_TYPE_RESOURCE].client_id= DL_MAX_APP_CLIENT;

    DL_EXIT_DBG(("DLIP_Init"));
}

void DLIP_SetAdInfo(void *info)
{
    DL_MODULE_TYPE type = DL_MODULE_TYPE_CONTROL;
    DL_IP_APP_INFO *ip_info = (DL_IP_APP_INFO*)info;
    
    DL_ENTRY_DBG(("DLIP_SetAdInfo"));

    for( ;type < DL_MODULE_TYPE_MAX; type++)
    {
        f_client_info[type].client_id = type;
        strncpy((char *)f_client_info[type].app_info.ip_address,
                (char *)ip_info[type].ip_address, 255);
        f_client_info[type].app_info.max_open_files = ip_info[type].max_open_files;
        
        if(type == DL_MODULE_TYPE_CONTROL)
        {
            f_client_info[type].app_info.max_open_files = DL_CONTROL_MODULE_TYPE_MAX;
        }
        else if((type == DL_MODULE_TYPE_RESOURCE) && (ip_info[type].max_open_files > DL_MAX_MODULE_ACQUIRE))
        {
            f_client_info[type].app_info.max_open_files = DL_MAX_MODULE_ACQUIRE;
        }
        DL_DBG(("type =[%d], client_id =[%d], max_open_files =[%d],ip_address=[%s]", 
            type,f_client_info[type].client_id,f_client_info[type].app_info.max_open_files,f_client_info[type].app_info.ip_address));
    }
    DL_EXIT_DBG(("DLIP_SetAdInfo"));
}

UBYTE DLIP_GetMaxOpenFile(DL_MODULE_TYPE module_type)
{
    return f_client_info[module_type].app_info.max_open_files;
}

DL_STATUS DLIP_InitAdAcquisition(DL_MODULE_TYPE module_type)
{
    DL_STATUS status = DL_ERROR;
    status = InitAdAcquisitionCallback();
    if (module_type == DL_MODULE_TYPE_RESOURCE)
    {
        StartVersionTimer();
     }
    else if(module_type == DL_MODULE_TYPE_CONTROL)
     {
        DL_StopTimer(f_ip_timer);
        if (f_version_handle != DL_INVALID_MODULE_HANDLE)
        {
            DLFILE_OFSClose(f_version_handle);
         }
      }
    return status;
}

DL_STATUS DLIP_AcquireControlModules(DL_CONTROL_MODULE *current_module)
{
    DL_STATUS status = DL_ERROR;
    UBYTE url[DL_MAX_FILENAME_LENGTH] = {0};

    if(current_module->module_type != DL_CONTROL_MODULE_TYPE_TEMPLATE)
    {
        strcpy((char *)url, (char *)f_client_info[DL_MODULE_TYPE_CONTROL].app_info.ip_address);
        strcat((char*)url, (char*)current_module->module_name);
        DL_DBG(("DLIP_AcquireControlModules url [%s]",url));
        status = DLFILE_OFSOpenEx(url, &current_module->module_handle, IPFileHandlerCallback);
    }
    else
    {
    	status = DL_STATUS_CONTINUE;
    }
    DL_DBG(("AcquireControlModules : status = [%d]",status));
    return status;
}


DL_STATUS DLIP_AcquireImageResources(DL_RESOURCE_MODULE *current_module, UBYTE *module_name)
{
    DL_STATUS status = DL_ERROR;
    UBYTE url[DL_MAX_FILENAME_LENGTH] = {0};

    strcpy((char*)url, (char*)f_client_info[DL_MODULE_TYPE_RESOURCE].app_info.ip_address);
    strcat((char*)url, (char*)module_name);
    DL_DBG(("DLIP_AcquireImageResources url [%s]",url));
    status = DLFILE_OFSOpenEx(url, &current_module->module_handle, IPFileHandlerCallback);
    DL_DBG(("DLIP_AcquireImageResources : status = [%d]",status));
    return status;
}

DL_STATUS DLIP_ClearModule(ULONG module_handle, DL_MODULE_TYPE module_type)
{
    DL_STATUS status = DL_ERROR;
    DL_ENTRY_DBG(("DLIP_ClearModule"));

    status = DLFILE_OFSClose(module_handle);

    DL_DBG(("DLIP_ClearModule : status = [%d]",status));
    DL_EXIT_DBG(("DLIP_ClearModule"));
    return status;
}

DL_STATUS DLIP_DestroyClient(_in_ UBYTE module_type)
{
    DL_ENTRY_DBG(("DLIP_DestroyClient"));
    f_client_info[module_type].client_id = DL_MAX_APP_CLIENT;
    DL_EXIT_DBG(("DLIP_DestroyClient"));
    return DL_OK;
}

static void IPFileHandlerCallback(_in_ ULONG event,_in_ void *payload,_in_ UBYTE payload_size)
{
    DL_PAYLOAD_MODULE module_payload = {0};
    DL_STATUS   status = DL_ERROR;
    ULONG dl_ip_timer_id = INVALID_TIMER_ID;
    ULONG delay = 10;
    
    DL_ENTRY_DBG(("IPFileHandlerCallback()"));
    DL_DBG(("IPFileHandlerCallback() event =[%u] payload_size[%d]", event, payload_size));

    if(payload != NULL)
    {
        switch(event)
        {
            case EV_OFS_OBJECT_ACQUIRED:
            {
                PL_OFS_OBJECT_ACQUIRED *acquired_payload = (PL_OFS_OBJECT_ACQUIRED *)payload;
                DL_DBG(("IPFileHandlerCallback EV_OFS_OBJECT_ACQUIRED object_tag [0x%x] size[%d] \n",
                                         acquired_payload->object_tag,acquired_payload->object_size));
                module_payload.module_type = DL_GetCurrentModuleType();
                module_payload.handle = acquired_payload->object_tag;
                if(f_version_handle != module_payload.handle)
                {
                    if(DL_MODULE_TYPE_CONTROL == DL_GetCurrentModuleType())
                        {
                             status = StoreIPControlModule(&module_payload,acquired_payload->obj_ptr,acquired_payload->object_size);
                        }
                    else if(DL_MODULE_TYPE_RESOURCE == DL_GetCurrentModuleType())
                        {
                            status = StoreIPResourceImageAsset(&module_payload,acquired_payload->obj_ptr,acquired_payload->object_size);
                        }
                    if(status == DL_OK)
                       {
                            module_payload.request_status = TRUE;
                       }
                    else
                      {
                            module_payload.request_status = FALSE;
                      }
                    DL_DBG(("IPFileHandlerCallback() Object Acquisition Done. Notify DL"));
                    DLTASK_SendSelfEvent(DL_EV_MODULE_ACQUIRE, &module_payload, sizeof(DL_PAYLOAD_MODULE));
                 }
            }
            break;

            case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
                PL_OFS_OBJECT_NOT_ACQUIRED *not_acquired_payload = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
                DL_DBG(("IPFileHandlerCallback EV_OFS_OBJECT_NOT_ACQUIRED object_tag [0x%x] status[%d]\n",
                                             not_acquired_payload->object_tag, not_acquired_payload->status));
                if(f_version_handle != not_acquired_payload->object_tag)
                {
                    DL_DBG(("IPFileHandlerCallback() Object Acquisition Failed. Notify DL"));
                    DLUTIL_StartTimer(delay, &dl_ip_timer_id, &ObjNotAcquiredCallback,(void*)not_acquired_payload->object_tag);
                 }
            }
            break;
            default:
            break;
        }
    }
    DL_EXIT_DBG(("IPFileHandlerCallback()"));
}

static DL_STATUS StoreIPControlModule(DL_PAYLOAD_MODULE *module_payload,UBYTE* data,ULONG data_size)
{
    DL_STATUS status = DL_ERROR;
    DL_CONTROL_MODULE *control_module = NULL;
    DL_ENTRY_DBG(("StoreIPControlModule()"));

                control_module = (DL_CONTROL_MODULE*)DYNAMICLITE_GetModule(module_payload->handle);
                if(NULL != control_module)
                {
                    /* Store the Control data */
                    if ((data != NULL) && (data_size != 0))
                    {
                        /* Allocate memory for module data, memory will be freed after creating database */
                        status = DLUTIL_Malloc(data_size, (void **)&control_module->module_data);

                         if(status == DL_OK)
                        {
                            DL_DBG(("StoreIPControlModule() : Control_module_size[%d]", module_payload->size));
                            DLUTIL_MemCpy(control_module->module_data, data, data_size);
                            control_module->module_size = data_size;
                            control_module->module_version= 0;
                            module_payload->data = control_module->module_data;
                            module_payload->size= control_module->module_size;
                        }
                    }
                }
    DL_DBG(("StoreIPControlModule() status[%d]", status));
    DL_EXIT_DBG(("StoreIPControlModule()"));
    return status;
}

static DL_STATUS StoreIPResourceImageAsset(DL_PAYLOAD_MODULE *module_payload,UBYTE* data,ULONG data_size)
{
    DL_RESOURCE_MODULE *resource_module = NULL;
    UBYTE *bfs_file_path = {0};
    BFS_FILE *fp = NULL;
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("StoreIPResourceImageAsset()"));

    /* Store the file name */
         resource_module = (DL_RESOURCE_MODULE*)DYNAMICLITE_GetModule(module_payload->handle);
         if(NULL != resource_module)
         {
            DL_DBG(("StoreIPResourceImageAsset() : storage_path[%s]", resource_module->storage_path));
            bfs_file_path = resource_module->storage_path;

            if ((data != NULL) && (data_size != 0))
            {
                fp = BFS_API_Open((const char *)bfs_file_path,WRITEONLY);

                if(fp != NULL)
                {
                    DL_DBG(("StoreIPImageAsset() BFS File open Success"));
                    if(BFS_API_Write(data, data_size,fp) == 0)
                    {
                        status = DL_ERROR;
                    }
                    else
                    {
                        module_payload->data = data;
                        module_payload->size= data_size;
                        status = DL_OK;
                    }
                    BFS_API_Close(fp);
                }
                else
                {
                    status = DL_ERROR;
                }
            }
        }
    DL_DBG(("StoreIPResourceImageAsset() status[%d]", status));
    DL_EXIT_DBG(("StoreIPResourceImageAsset()"));
    return status;
}

static STATUS StartVersionTimerCallback(void)
{
    UBYTE url[DL_MAX_FILENAME_LENGTH] = {0};
    DL_ENTRY_DBG(("StartVersionTimerCallback()"));

        DL_StopTimer(f_ip_timer);
        if (f_version_handle == DL_INVALID_MODULE_HANDLE)
        {
            /* Make the URL path "http://ip _address/ */
            strcpy((char*)url, (char*)f_client_info[DL_MODULE_TYPE_CONTROL].app_info.ip_address);
            /* Make the complete URL "http://ip _address/Image1.png from received file */
            strcat((char*)url, (char*)"CMP");
            DLFILE_OFSOpenEx(url, &f_version_handle, IPFileHandlerCallback);
        }
        else
        {
            CheckVersionUpdate();
        }
        StartVersionTimer();
        DL_DBG(("StartVersionTimerCallback()"));
        DL_EXIT_DBG(("StartVersionTimerCallback()"));
        return DL_OK;
}

static void StartVersionTimer(void)
{
    ULONG delay =30;
    DL_ENTRY_DBG(("StartVersionTimer()"));
    DLUTIL_StartTimer(delay, &f_ip_timer, &StartVersionTimerCallback,NULL);
    DL_DBG(("StartVersionTimer()"));
    DL_EXIT_DBG(("StartVersionTimer()"));
}

static void CheckVersionUpdate(void)
{
    OFS_OBJ_PROPERTY objproperty = {OFS_HTTP_HEADER_ENTRY, {{0}}};
    DL_PAYLOAD_MODULE session_payload ={0};
    UBYTE entry[DL_IP_MAX_ARRAY_LENGTH] = "last-modified";
    UBYTE value[DL_IP_MAX_ARRAY_LENGTH] = {0};
    ULONG entry_length =  (ULONG)strlen((const char *)entry);
    ULONG value_length = 255;
    static TIME_STAMP prevTimeStamp = 0;
    TIME_STAMP curTimeStamp = 0;
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("CheckVersionUpdate()"));
    DL_DBG(("CheckVersionUpdate() : Check for Update"));

    objproperty.property.one_header_entry.entry         = entry;
    objproperty.property.one_header_entry.value         = value;
    objproperty.property.one_header_entry.entry_length  = entry_length;
    objproperty.property.one_header_entry.value_length  = &value_length;
    status = APIOfsGetObjectProperty(f_version_handle, &objproperty);

    DL_DBG(("CheckVersionUpdate() status[%d] entry[%s] entry_length[%d] value[%s] value_length[%d] object_tag [0x%x]",
            status, entry, entry_length, value, value_length, f_version_handle));

    if(status == OK)
    {
        ConvertTimeStrToTimeStamp(&curTimeStamp, value);

        /* Delete previous files */
        if((f_version_handle != DL_INVALID_MODULE_HANDLE))
        {
            if(DL_OK != DLFILE_OFSClose(f_version_handle))
            {
                DL_ERROR_DBG(("CheckVersionUpdate() : File close FAILED"));
            }
            f_version_handle = DL_INVALID_MODULE_HANDLE;
        }

        if(prevTimeStamp != curTimeStamp)
        {
            DL_DBG(("CheckVersionUpdate(): prevTimeStamp[%u] curTimeStamp[%u]. Notify version Change", prevTimeStamp, curTimeStamp));

            /* Avoid initial time */
            if(prevTimeStamp != 0)
            {
                DLTASK_SendSelfEvent(DL_EV_VERSION_CHANGED, &session_payload, sizeof(DL_PAYLOAD_MODULE));
            }
            /* Update last modified time */
            prevTimeStamp = curTimeStamp;
        }
    }

    DL_EXIT_DBG(("CheckVersionUpdate()"));
}

static void ConvertTimeStrToTimeStamp(TIME_STAMP *p_TimeStamp, UBYTE *p_HttpDate)
{
    NDS_TIME ndsTime;
    struct tm ansiTime;
    UBYTE uMonth;
    BYTE dayName[8] = {0};
    BYTE month[8] = {0};
    BYTE monthNames[12][4] =
                    {
                        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
                    };

    DL_ENTRY_DBG(("ConvertTimeStrToTimeStamp()"));

    /* Depends on HTTP DATE FORMAT : Wed, 22 Jun 2011 10:00:20 GMT */
    sscanf((char *)p_HttpDate,
                    "%s %02d %s %04d %02d:%02d:%02d",
                    (char *)&dayName,
                    &ansiTime.tm_mday,
                    (char *)&month,
                    &ansiTime.tm_year,
                    &ansiTime.tm_hour,
                    &ansiTime.tm_min,
                    &ansiTime.tm_sec);

    DL_DBG(("Data Splitted %s %02d %s %04d %02d:%02d:%02d \n",
                    (char *)dayName,
                    ansiTime.tm_mday,
                    (char *)month,
                    ansiTime.tm_year,
                    ansiTime.tm_hour,
                    ansiTime.tm_min,
                    ansiTime.tm_sec));

    for (uMonth = 0; uMonth < 12; ++uMonth)
    {
        if (strcmp((char *)&monthNames[uMonth], (char *)&month) == 0)
        {
            ndsTime.mutc = (ansiTime.tm_hour * 60L + ansiTime.tm_min) * 60 + ansiTime.tm_sec;
            YMDToMjd(&ndsTime.mjd,
                   (USHORT)(ansiTime.tm_year - 1900),
                   (UBYTE)uMonth,
                   (UBYTE)ansiTime.tm_mday); /* month 0..11 (not as CCIR 808) */

            /* Convert NDS_TIME to TimeStamp */
            *p_TimeStamp = ConvertNdsTimeToTimeStamp(&ndsTime);
            DL_DBG(("ConvertTimeStrToTimeStamp() : *p_TimeStamp[%ul]",*p_TimeStamp));
            break;
        }
    }

    DL_EXIT_DBG(("ConvertTimeStrToTimeStamp()"));
}

static DL_STATUS InitAdAcquisitionCallback(void)
{
    DL_STATUS status = DL_ERROR;
    APP_RETURN_PATH_STATUS return_path_status = APP_RETURN_PATH_INACTIVE;
    DL_PAYLOAD_ACQUISITION_INIT acquisition_init_payload ={0};
    ULONG f_dl_timer_id = INVALID_TIMER_ID;
    ULONG delay = 30;

    DL_ENTRY_DBG(("InitAdAcquisitionCallback"));
    acquisition_init_payload.module_type = DL_GetCurrentModuleType();
    APIOfsGetApplicationReturnPathStatus(&return_path_status);
    acquisition_init_payload.request_status = (return_path_status == APP_RETURN_PATH_ACTIVE) ? TRUE : FALSE;
    if (acquisition_init_payload.request_status == FALSE)
    {
        status = DLUTIL_StartTimer(delay, &f_dl_timer_id, &InitAdAcquisitionCallback,NULL);
    }
    status = DLTASK_SendSelfEvent(DL_EV_ACQUISITION_INIT, &acquisition_init_payload, sizeof(DL_PAYLOAD_ACQUISITION_INIT));
    DL_DBG(("InitAdAcquisitionCallback status[0x%x]",status));
    DL_EXIT_DBG(("InitAdAcquisitionCallback"));
    return status;
}

static DL_STATUS ObjNotAcquiredCallback(_in_ TAG handle)
{
    DL_PAYLOAD_MODULE module_payload = {0};
    module_payload.module_type = DL_GetCurrentModuleType();
    module_payload.handle = (ULONG)handle;
    module_payload.request_status = FALSE;
    DL_DBG(("ObjNotAcquiredCallback handle[0x%x]",handle));
    DLTASK_SendSelfEvent(DL_EV_MODULE_ACQUIRE, &module_payload, sizeof(DL_PAYLOAD_MODULE));
    return DL_OK;
}

