/*****************************************************************************
*  Copyright (c) 2017       : Cisco (CVTIPL)
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :ENC
*  Task/Module Name    :Core
*  File Name           :enc_core.c
*
*  Description         :This file will handle all the internal functions of Carousel acquisition
*                       Managing SDAL calls
*                       Managing Xconnections
*                       Starting , Stopping,Resuming and Suspending the acquistion when
*                       requested by Middleware
*
******************************************************************************/

#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "type.h"
#include <nds/xstd.h>

/* API includes */
#include "apitype.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "xtvtypes.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "apiofs.h"
#include "x37_common.h"
#include "sam.h"
#include "diag_log.h"

#include "apimdm.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_storage.h"
#include "mdm_api_common.h"
#include "enc_internal.h"
#include "enc_service_logo_toc.h"
#include "enc_task.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_log.h"
#include "enc.h"

#ifdef DEBUG_BUILD
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(msg)          printf("\n");printf msg ;printf("\n");
#undef MDM_LOG_FATAL
#define MDM_LOG_FATAL(msg)          printf("\n");printf msg ;printf("\n");
#undef MDM_LOG_ERROR
#define MDM_LOG_ERROR(params)       printf params; printf("\n");
#endif

#define IS_VALID_ENC_SESSION(indx)     (((f_enc_session_info[indx].state == MDM_ENC_STATE_SESSION_CREATED) || \
                                        (f_enc_session_info[indx].state > MDM_ENC_STATE_SESSION_RESUME_IN_PROGRESS))? true: false)

#define DEFAULT_ENC_POSTER_CLEANUP_QUOTA_PERCENTAGE  100


/* ******** Global Variable Declarations **************/

static char  f_enc_client_name[MAX_CLIENT_NAME_LEN];
static bool  f_enc_module_init = FALSE;
static MHC_API_HANDLE f_mdm_enc_client_handle = MHC_API_INVALID_HANDLE;

static uint32_t f_enc_max_rules_enabled;
/* ENC Configurable value for poster cleanup Interval in Minutes */
uint32_t g_enc_cleanup_time_interval;
uint32_t g_enc_cleanup_quota_percentage;
uint32_t g_delete_tnl_cache_folder_flag = 0;

static ENC_STORAGE_INFO f_enc_storage_info;
ENC_SESSION_INFO f_enc_session_info[MAX_ENC_SESSIONS];

static MDM_ENC_STATE f_enc_state = MDM_ENC_STATE_NOT_INITIALISED;
static uint32_t f_curr_connection_value = XCONNECTION_INVALID;
static uint32_t f_enc_max_poster_size;

/* ******** static Function Declarations **************/
static MDM_ENC_STATUS MDM_ENC_ReadConfigFile(void);
static MDM_ENC_STATUS MDM_ENC_MHC_Init(void);
static MDM_ENC_STATUS MDM_ENC_Start(uint32_t xconn);
static MDM_ENC_STATUS MDM_ENC_Handle_Signal_Status(MDM_PL_MHC_ENC_SIGNAL_STATUS *event_payload);
static MDM_ENC_STATUS MDM_ENC_Handle_XConn_Change(MDM_PL_MHC_ENC_XCONN_CHANGE *event_payload);
static MDM_ENC_STATUS MDM_ENC_Handle_Storage_Status(MDM_PL_STORAGE_STATUS *pl_storage);

static void NotifySignalStatusChange(uint32_t xconn, SVM_ENC_SIGNAL_STATUS signal_status);
static void NotifyConnectionChange(uint32_t xconn);
static void MHC_MDM_CallbackListener( uint32_t            user_context,
                                                    MHC_API_HANDLE_TYPE handle_type,
                                                    MHC_API_HANDLE      handle,
                                                    MHC_API_EVENT       event,
                                                    MHC_API_TAG         payload );
static void SuspendAllActiveSessions(void);
static void ResumeAllSuspendedSessions(void);

static void SetENCClientState(MDM_ENC_STATE state);
static MDM_ENC_STATE GetENCClientState(void);
static void SetResumeStatus (bool resume_status);
extern void DelDirClbkFromSAM(SAM_STATUS status, SAMRmDirPL* payload);

/* ******** END Function Declarations **************/
void MDM_ENC_API_Initiate_HouseKeeping(void)
{

#ifdef FEATURE_IBSI_RMD
#ifndef DISABLE_ENC_HOUSE_KEEPING_SUPPORT
    ENC_Initiate_HouseKeeping();
#endif
#endif

}
void MDM_ENC_API_Init(void)
{
    MDM_ENC_STATUS status = MDM_ENC_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_ENC_API_Init");
    MDM_LOG_FN_ENTRY();

    if (!f_enc_module_init)
    {
        MDM_LOG_INFO1(("init state:%d", f_enc_module_init));
        status = MDM_ENC_ReadConfigFile();

        if (status == MDM_ENC_STATUS_OK)
        {
            f_enc_module_init = TRUE;

            SetENCClientState(MDM_ENC_STATE_INITIALISED);

            /* register for signal status change notification with Core */
            APIRegisterENCCallback(NotifySignalStatusChange, NotifyConnectionChange);

            status = MDM_ENC_MHC_Init();
            if(MDM_ENC_STATUS_OK == status)
            {
                status = MDM_ENC_Storage_Init();
                if(MDM_ENC_STATUS_OK == status)
                {
                    SetENCClientState(MDM_ENC_STATE_CLIENT_CREATED);

                    status = ENC_TaskInit();
                    if(MDM_ENC_STATUS_OK != status)
                    {
                        MDM_LOG_FATAL((" ENC_TaskInit Failed"));
                    }
                }
            }

        }
    }

    MDM_LOG_FN_EXIT(status);

    return;
}

static MDM_ENC_STATUS MDM_ENC_MHC_Init()
{
    MDM_ENC_STATUS status = MDM_ENC_STATUS_NOT_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_API_TAG data = {0};
    MHC_API_CLIENT_INFO client_info;

    MDM_DECLARE_FUNCTION("MDM_ENC_MHC_Init");
    MDM_LOG_FN_ENTRY();

    /*
     * Initializing MHC and Client
     */
    mhc_status    = MHC_API_Init(data);

    if (mhc_status != MHC_API_STATUS_OK)
    {
        status = MDM_ENC_STATUS_INIT_FAILED;
        return (status);
    }

    memset(&client_info, 0x00, sizeof(client_info));
    memcpy(client_info.app_name,f_enc_client_name, MAX_CLIENT_NAME_LEN);

    client_info.listener = MHC_MDM_CallbackListener;
    client_info.user_context = 0;

    MDM_LOG_INFO1(("client_info.app_name:%s", client_info.app_name ));

    mhc_status = MHC_API_CLIENT_CreateClient(&client_info, &f_mdm_enc_client_handle);

    MDM_LOG_INFO1(("MHC_API_CLIENT_CreateClient returns:%x client_handle=%x", mhc_status, f_mdm_enc_client_handle));
    if (mhc_status != MHC_API_STATUS_OK)
    {
        status = MDM_ENC_STATUS_INIT_FAILED;
        return (status);
    }

   status = MDM_ENC_STATUS_OK;

   return status;
}

static MDM_ENC_STATUS MDM_ENC_Start(uint32_t xconn)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_API_SESSION_INFO session_info;
    USHORT indx = 0;

    MDM_DECLARE_FUNCTION("MDM_ENC_Start");
    MDM_LOG_FN_ENTRY();

    memset(&session_info, 0x00, sizeof(session_info));
    session_info.flags = MHC_API_SESSION_FLAG_OPEN_FILTER_ALL_AND_SECTIONS_PASS_THROUGH_TO_CLIENT; /* Acquire all modules */
    session_info.media_connection = xconn; /* Valid media connection obtained from MW */

    for (indx=0;indx<f_enc_max_rules_enabled;indx++)
    {
        if (f_enc_session_info[indx].state != MDM_ENC_STATE_INITIALISED)
        {
            continue;
        }

        f_enc_session_info[indx].state = MDM_ENC_STATE_CLIENT_CREATED;

        session_info.app_id = f_enc_session_info[indx].cfg_info.app_id; /* Retrieve from cfg */
        session_info.app_pid = f_enc_session_info[indx].cfg_info.app_pid; /* Retrieve from cfg */

        MDM_LOG_INFO1(("id:%d; pid:%d; xconn:%d",session_info.app_id,session_info.app_pid,session_info.media_connection));

        mhc_status = MHC_API_SESSION_CreateSession(f_mdm_enc_client_handle,&(f_enc_session_info[indx].session_handle), &session_info);

        MDM_LOG_INFO1(("MHC_API_SESSION_CreateSession returns:0x%X", mhc_status));

        if (mhc_status != MHC_API_STATUS_OK)
        {
           MDM_LOG_FATAL(("ENC: MHC_API_SESSION_CreateSession() is failed for Rule[%d] with id:%d; pid:%d; xconn:%d",indx, session_info.app_id,session_info.app_pid,session_info.media_connection));
        }
         else
        {
            f_enc_session_info[indx].state = MDM_ENC_STATE_SESSION_CREATED;
        }
    }

    SetENCClientState(MDM_ENC_STATE_SESSION_CREATED);

   /* Return OK here, as 1 or more rules are passed. Check FATAL prints - to know any issues. */
   return MDM_ENC_STATUS_OK;
}

static MDM_ENC_STATUS MDM_ENC_ReadConfigFile()
{
    SYSTEMCONFIG_HANDLE config_handle;
    MDM_ENC_STATUS      mdm_status = MDM_ENC_STATUS_OK;
    char                read_param_buffer[MAX_PARAM_BUFFER_LENGTH];
    USHORT              indx = 0;
    uint32_t            buffer_len = MAX_CLIENT_NAME_LEN;
    uint32_t            string_len = 0;
    uint8_t             path[ENC_CFG_STORAGE_KEY_SIZE];
    uint8_t             size[ENC_CFG_STORAGE_KEY_SIZE];
    uint8_t             tmp_char_arr_1[ENC_CFG_STORAGE_KEY_SIZE];
    uint8_t             validate_size[ENC_CFG_STORAGE_KEY_SIZE];

    MDM_DECLARE_FUNCTION("MDM_ENC_ReadConfigFile");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("MDM_ENC_ReadConfigFile Entry"));

    do
    {
        if (SYSTEMCONFIG_OpenFile( (char*)ENC_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to ENC config file"));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        else if (SYSTEMCONFIG_GetStringValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                            MDM_ENC_CLIENT_NAME, &buffer_len, &f_enc_client_name[0]) != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to read MDM_ENC_CLIENT_NAME"));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        else if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                            MDM_ENC_POSTER_CLEANUP_TIME_INTERVAL, &g_enc_cleanup_time_interval) != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to read MDM_ENC_POSTER_CLEANUP_TIME_INTERVAL"));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        else if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                            MDM_ENC_MAX_RULES_ENABLED, &f_enc_max_rules_enabled) != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to read MDM_ENC_MAX_RULES_ENABLED"));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        else if (f_enc_max_rules_enabled > MAX_ENC_SESSIONS)
        {
            MDM_LOG_FATAL(("Failed to set MDM_ENC_MAX_RULES_ENABLED. Please enable the MAX_ENC_SESSIONS in the build as well.."));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        else if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                                    MDM_ENC_POSTER_CLEANUP_QUOTA_PERCENTAGE, &g_enc_cleanup_quota_percentage) != SYSTEMCONFIG_STATUS_OK)
        {
            g_enc_cleanup_quota_percentage = DEFAULT_ENC_POSTER_CLEANUP_QUOTA_PERCENTAGE;
        }

        for (indx=0; indx < f_enc_max_rules_enabled;indx++)
        {
            memset(read_param_buffer, 0, MAX_PARAM_BUFFER_LENGTH);
            sprintf(read_param_buffer,"%s_%d",MDM_ENC_APP_PID,indx);
            if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                                read_param_buffer, &(f_enc_session_info[indx].cfg_info.app_pid)) != SYSTEMCONFIG_STATUS_OK)
            {
                MDM_LOG_FATAL(("Failed to read %s", read_param_buffer));
                mdm_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }

            memset(read_param_buffer, 0, MAX_PARAM_BUFFER_LENGTH);
            sprintf(read_param_buffer,"%s_%d",MDM_ENC_APP_ID,indx);
            if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                                read_param_buffer, &(f_enc_session_info[indx].cfg_info.app_id)) != SYSTEMCONFIG_STATUS_OK)
            {
                MDM_LOG_FATAL(("Failed to read %s", read_param_buffer));
                mdm_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }

            memset(read_param_buffer, 0, MAX_PARAM_BUFFER_LENGTH);
            sprintf(read_param_buffer,"%s_%d",MDM_ENC_APP_TYPE,indx);
            if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                                read_param_buffer, &(f_enc_session_info[indx].cfg_info.asset_type)) != SYSTEMCONFIG_STATUS_OK)
            {
                MDM_LOG_FATAL(("Failed to read %s", read_param_buffer));
                mdm_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }

            f_enc_session_info[indx].state = MDM_ENC_STATE_INITIALISED;
        }

        /* Read Schedule Storage Config */
        if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                 MDM_ENC_STORAGE_CONFIG,
                                                 ENC_MAX_NO_OF_DIRECTORIES,
                                                 &(f_enc_storage_info.max_num_of_directories)))
        {
            MDM_LOG_FATAL(("Failed to get config integer ENC_MAX_NO_OF_DIRECTORIES"));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                 MDM_ENC_STORAGE_CONFIG,
                                                 NUMBER_OF_ENC_SCHEDULE_STORAGE_INFO,
                                                 &(f_enc_storage_info.num_info)))
        {
            MDM_LOG_FATAL(("Failed to get config integer NUMBER_OF_ENC_SCHEDULE_STORAGE_INFO"));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }


        if(f_enc_storage_info.num_info > ENC_MAX_NUM_SCHEDULE_STORAGE_CONFIG)
        {
            MDM_LOG_FATAL(("Can't handle %u storage partitions - maximum is %u",
                            f_enc_storage_info.num_info,
                            ENC_MAX_NUM_SCHEDULE_STORAGE_CONFIG));
            mdm_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

            for(indx= 0U; indx < f_enc_storage_info.num_info; indx++)
            {
                string_len = ENC_MAX_FILE_PATH_LENGTH;

                (void)snprintf((char *)path,ENC_CFG_STORAGE_KEY_SIZE,"%s_%d",ENC_STORAGE_PATH,indx);
                (void)snprintf((char *)size,ENC_CFG_STORAGE_KEY_SIZE,"%s_%d",ENC_STORAGE_SIZE,indx);
                (void)snprintf((char *)tmp_char_arr_1,ENC_CFG_STORAGE_KEY_SIZE,"%s_%d",ENC_STORAGE_FILE_SYSTEM,indx);
                (void)snprintf((char *)validate_size,ENC_CFG_STORAGE_KEY_SIZE,"%s_%d",ENC_STORAGE_SIZE_VALIDATION,indx);

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   MDM_ENC_STORAGE_CONFIG,
                                                   (char *)path,
                                                   &string_len,
                                                   (char *)&(f_enc_storage_info.info[indx].path[0])))
                {
                    MDM_LOG_FATAL(("Failed to get config string %s",path));
                    mdm_status = MDM_ENC_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    MDM_ENC_STORAGE_CONFIG,
                                                    (char *)size,
                                                    &(f_enc_storage_info.info[indx].size)))
                {
                    MDM_LOG_FATAL(("Failed to get config integer %s",size));
                    mdm_status = MDM_ENC_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    MDM_ENC_STORAGE_CONFIG,
                                                    (char *)tmp_char_arr_1,
                                                    (uint32_t*)&(f_enc_storage_info.info[indx].file_system)))
                {
                    MDM_LOG_FATAL(("Failed to get config integer %s",tmp_char_arr_1));
                    mdm_status = MDM_ENC_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                    MDM_ENC_STORAGE_CONFIG,
                                                    (char *)validate_size,
                                                    (uint32_t*)&(f_enc_storage_info.info[indx].validate_size)))
                {
                    MDM_LOG_FATAL(("Failed to get optional config integer %s",validate_size));
                    /* Optional config, by default set it as false */
                    f_enc_storage_info.info[indx].validate_size = false;
                }

                MDM_LOG_INFO1(("Storage index %d : path = %s, size = %d, tmp_char_arr_1 = %d validate_size = %d",
                                                    indx,
                                                    f_enc_storage_info.info[indx].path,
                                                    f_enc_storage_info.info[indx].size,
                                                    f_enc_storage_info.info[indx].file_system,
                                                    f_enc_storage_info.info[indx].validate_size));
            }
            if (SYSTEMCONFIG_GetIntegerValue( config_handle, MDM_ENC_SUBFEATURE_CONFIG,
                                                                    MDM_ENC_MAX_POSTER_SIZE, &f_enc_max_poster_size) != SYSTEMCONFIG_STATUS_OK)
            {
                MDM_LOG_FATAL(("Failed to read MDM_ENC_MAX_POSTER_SIZE"));
                mdm_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }


     }while(FALSE);


    /* if project wants to clear the existing TNL cached posters, then we can use this flag
     * which will clear all the content which are present sub folders as well as ROOT folder of MDM
     */
    if(SYSTEMCONFIG_GetIntegerValue(
                                config_handle,
                                MDM_ENC_SUBFEATURE_CONFIG,
                                TNL_DELETE_CACHE_ENABLED,
                                &g_delete_tnl_cache_folder_flag) != SYSTEMCONFIG_STATUS_OK)
    {
        g_delete_tnl_cache_folder_flag = 0;
        MDM_LOG_WARN(("Failed to read TNL_DELETE_CACHE_ENABLED"));
        /* ignore error status as this may not be enabled for all projects */
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
    {
       MDM_LOG_FATAL(("Failed to close config file"));
       mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}

static void MHC_MDM_CallbackListener( uint32_t          user_context,
                                    MHC_API_HANDLE_TYPE handle_type,
                                    MHC_API_HANDLE      handle,
                                    MHC_API_EVENT       event,
                                    MHC_API_TAG         payload )
{
    uint32_t mdm_event;
    MDM_PL_MHC_ENC_HANDLING msg_payload;
    MDM_INT_STATUS          ret_status;

    MDM_DECLARE_FUNCTION("MHC_MDM_CallbackListener");
    MDM_LOG_FN_ENTRY();

    msg_payload.handle_type = handle_type;
    msg_payload.handle = handle;
    msg_payload.event = event;
    msg_payload.data = (uint32_t)payload;

    mdm_event = MDM_INT_EV_MHC_ENC_HANDLING;
    MDM_SET_CLIENT_TYPE(mdm_event , MDM_CM_CLIENT_TYPE_ENC);

    if (handle_type == MHC_API_HANDLE_TYPE_SECTION)
    {
        DBG_UPDATE_SECT_RECEIVED_COUNT();
    }

    ret_status = MDM_PostEventToMDM(mdm_event , &msg_payload, sizeof(msg_payload));

    /* Post to event queue is failed, then need to release the section memory */
    if ((ret_status != MDM_INT_STATUS_OK) && (handle_type == MHC_API_HANDLE_TYPE_SECTION))
    {
        DBG_UPDATE_SECT_POST_FAILURE_COUNT();
        MHC_API_FreeSectionMemory(payload);
    }
    MDM_LOG_FN_EXIT(0);
}

MDM_INT_STATUS MDM_ENC_ProcessMsg( uint32_t event, void *event_payload, uint32_t payload_size)
{
    MDM_DECLARE_FUNCTION("MDM_ENC_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    switch (MDM_GET_EVENT(event))
    {
        case MDM_INT_EV_MHC_ENC_HANDLING:
        {
            switch(((MDM_PL_MHC_ENC_HANDLING*)event_payload)->handle_type)
            {
                case MHC_API_HANDLE_TYPE_CLIENT:
                    HandleClientEvents(((MDM_PL_MHC_ENC_HANDLING*)event_payload)->handle,
                                                  ((MDM_PL_MHC_ENC_HANDLING*)event_payload)->event,
                                                 (MHC_API_TAG)((MDM_PL_MHC_ENC_HANDLING*)event_payload)->data );
                    break;

                case MHC_API_HANDLE_TYPE_SESSION:
                    HandleSessionEvents(((MDM_PL_MHC_ENC_HANDLING*)event_payload)->handle,
                                                  ((MDM_PL_MHC_ENC_HANDLING*)event_payload)->event,
                                                  (MHC_API_TAG)((MDM_PL_MHC_ENC_HANDLING*)event_payload)->data );
                    break;

                case MHC_API_HANDLE_TYPE_MODULE:
                    HandleModuleEvents(((MDM_PL_MHC_ENC_HANDLING*)event_payload)->handle,
                                                  ((MDM_PL_MHC_ENC_HANDLING*)event_payload)->event,
                                                  (MHC_API_TAG)((MDM_PL_MHC_ENC_HANDLING*)event_payload)->data );
                    break;

                case MHC_API_HANDLE_TYPE_SECTION:
                    HandleSectionEvents(((MDM_PL_MHC_ENC_HANDLING*)event_payload)->handle,
                                                  ((MDM_PL_MHC_ENC_HANDLING*)event_payload)->event,
                                                  (MHC_API_TAG)((MDM_PL_MHC_ENC_HANDLING*)event_payload)->data );
                    break;


                default:
                    break;
            }
        }
            break;

        case MDM_INT_EV_MHC_ENC_START:
        {
            MDM_ENC_Start(((MDM_PL_MHC_ENC_START*)event_payload)->data);
        }
            break;

        case MDM_INT_EV_MHC_ENC_SIGNAL_STATUS:
        {
            MDM_ENC_Handle_Signal_Status((MDM_PL_MHC_ENC_SIGNAL_STATUS *)event_payload);
        }
            break;

        case MDM_INT_EV_MHC_ENC_XCONN_CHANGE:
        {
            MDM_ENC_Handle_XConn_Change((MDM_PL_MHC_ENC_XCONN_CHANGE *)event_payload);
        }
            break;
        case MDM_INT_EV_ENC_HDD_INIT:
        {
            MDM_ENC_HDD_Init();

            /*
             * ENC is a passive client to hard-disk. i.e., as long as disk is available it will keep collecting the posters.
             * Setting the device_power_need to FALSE so that when all active hard-disk clients relinquish the disk access,
             * the disk will spin down.
             */
            if(MDM_INT_STATUS_OK != MDM_SE_ChangeStorageStatus(true))
            {
                MDM_LOG_ERROR(("MDM_SE_ChangeStorageStatus() fails"));
            }
        }
            break;
        case MDM_INT_EV_STORAGE_STATUS:
        {
            MDM_ENC_Handle_Storage_Status((MDM_PL_STORAGE_STATUS *)event_payload);
        }
            break;
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
        case MDM_INT_EV_ENC_SET_POSTER_ACQ_INFO:
        {
            MDM_ENC_Handle_Set_Poster_Acq_Info((ENC_PL_POSTER_INFO *)event_payload);
        }
        break;
        case MDM_INT_EV_ENC_DELETE_POSTER:
        {
            MDM_ENC_Handle_Delete_Poster((ENC_PL_POSTER_INFO *)event_payload);
        }
        break;
#endif
        default:
            break;
    }

    MDM_LOG_FN_EXIT(0);

    return MDM_INT_STATUS_OK;
}

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
/* The MHC scheduling to start only on the filter acquisition info availablity */
MDM_INT_STATUS MDM_ENC_StartAcquisition(void)
{
    MDM_INT_STATUS  ret_status = MDM_INT_STATUS_OK;

    if (GetENCClientState() == MDM_ENC_STATE_CLIENT_CREATED)
    {
        ret_status = MDM_ENC_Start(f_curr_connection_value);
    }
    return ret_status;
}
#endif

static void NotifySignalStatusChange(uint32_t xconn, SVM_ENC_SIGNAL_STATUS signal_status)
{
    MDM_PL_MHC_ENC_SIGNAL_STATUS payload;
    uint32_t event;


    payload.xconn = xconn;
    payload.signal_status = signal_status;
    event = MDM_INT_EV_MHC_ENC_SIGNAL_STATUS;
    MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_ENC);
    MDM_PostEventToMDM(event, &payload, sizeof(payload));

}

static MDM_ENC_STATUS MDM_ENC_Handle_Signal_Status(MDM_PL_MHC_ENC_SIGNAL_STATUS *event_payload)
{
    uint32_t xconn;
    SVM_ENC_SIGNAL_STATUS signal_status;

    MDM_DECLARE_FUNCTION("MDM_ENC_Handle_Signal_Status");
    MDM_LOG_FN_ENTRY();

    xconn =  event_payload->xconn;
    signal_status = event_payload->signal_status;

    MDM_LOG_INFO1(("MDM_ENC_Handle_Signal_Status: xcon:%d status:%d curr_conn:%d " , xconn, signal_status,
        f_curr_connection_value ));

    if ((xconn == f_curr_connection_value) && (XCONNECTION_INVALID != xconn))
    {
        switch (signal_status)
        {
            case SVM_ENC_SIGNAL_STATUS_NOT_LOCKED:
                SuspendAllActiveSessions();
                SetResumeStatus (false);
                break;

            case SVM_ENC_SIGNAL_STATUS_LOCKED:
                SetResumeStatus (true);
                ResumeAllSuspendedSessions();
                break;

            default:
                break;
        }
    }

   return MDM_ENC_STATUS_OK;
}

static void NotifyConnectionChange(uint32_t xconn)
{
    MDM_PL_MHC_ENC_XCONN_CHANGE payload;
    uint32_t event;

    payload.xconn = xconn;
    event = MDM_INT_EV_MHC_ENC_XCONN_CHANGE;
    MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_ENC);
    MDM_PostEventToMDM(event, &payload, sizeof(payload));

}

static MDM_ENC_STATUS MDM_ENC_Handle_XConn_Change(MDM_PL_MHC_ENC_XCONN_CHANGE *event_payload)
{
    MDM_PL_MHC_ENC_START payload;
    uint32_t event, xconn;

    MDM_DECLARE_FUNCTION("MDM_ENC_Handle_XConn_Change");
    MDM_LOG_FN_ENTRY();

    xconn = event_payload->xconn;

    MDM_LOG_INFO1(("NotifyConnectionChange Entry, in: %d curr_conn:%d state:%d" , xconn,
        f_curr_connection_value, GetENCClientState() ));

    if ((xconn != f_curr_connection_value) && (f_curr_connection_value != XCONNECTION_INVALID ))
    {
        MDM_LOG_INFO1(("Change in valid xconnection"));
        SuspendAllActiveSessions();
        f_curr_connection_value = xconn;
        SetResumeStatus (false);
    }
    else if ((xconn != XCONNECTION_INVALID) && (f_curr_connection_value == XCONNECTION_INVALID))
    {
        MDM_LOG_INFO1(("f_curr_connection_value invalid"));
        f_curr_connection_value = xconn;
        if (GetENCClientState() == MDM_ENC_STATE_CLIENT_CREATED)
        {
/* MHC scheduling is deffered till the filter acquisition info availablity */
#ifndef ENABLE_ENC_POSTER_FILTERING_SUPPORT
            payload.data = xconn;
            event = MDM_INT_EV_MHC_ENC_START;
            MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_ENC);
            MDM_PostEventToMDM(event, &payload, sizeof(payload));
#endif
        }
        else
        {
            SetResumeStatus (false);
        }
    }
    else if (xconn == f_curr_connection_value)
    {
        /* Do Nothing */
    }
    else
    {
        /* Something wrong if we reach here. */
    }

    return MDM_ENC_STATUS_OK;
}

static MDM_ENC_STATUS MDM_ENC_Handle_Storage_Status(MDM_PL_STORAGE_STATUS *pl_storage)
{
    ENC_PL_EVENT_RELEASE_DISK_ACCESS  release_disk_access_pl;
    ENC_STORAGE_INFO storage_info;
    MDM_ENC_STATUS enc_status = MDM_ENC_STATUS_NOT_OK;
    XBOOL           is_dir = XFALSE;
    SAM_STATUS      sam_status= SAM_ERROR;

    MDM_DECLARE_FUNCTION("MDM_ENC_Handle_Storage_Status");
    MDM_LOG_FN_ENTRY();

    enc_status = ENC_RetrieveStorageConfigDetails(&storage_info);

    /*
     *Check if the storage_status notification has come for storage type HDD
     *and check if the posters and ENC_TOC DB are stored in HDD. If not ignore.
     */

    if(enc_status == MDM_ENC_STATUS_OK)
    {
        if((storage_info.info[1].file_system == MDM_ENC_STORAGE_TYPE_HDD) &&
           ((MDM_STORAGE_TYPE)pl_storage->storage_type == MDM_STORAGE_TYPE_HDD))
        {
            if( MDM_SOURCE_STORAGE_STATUS_ACTIVE == pl_storage->storage_status)
            {
                MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE_ON);

                /* During TNL folder deletion inprogress, if user goes to standby, SAM given folder deletion completed to maintain standby.
                 * Whereas folders are not deleted completely. So, when agail comes back, we are checking, folder is really present.
                 * if present, continue deletion. else not required to do anything*/
#ifdef SAM_USED
                if (g_delete_tnl_cache_folder_flag &&
                   (SAM_OK == SAM_IsDir(MDM_TNL_SAM_CLIENT_ID,(XCHAR *)MDM_TNL_COMMON_DIRECTORY_NAME, &is_dir)))
                {
                    sam_status = SAM_RmDirAsync(MDM_TNL_SAM_CLIENT_ID,(BYTE *)MDM_TNL_COMMON_DIRECTORY_NAME, DelDirClbkFromSAM, NULL);
                    MDM_LOG_INFO1(("MDMTNL directory deletion request with sam_status:%d", sam_status));
                }
#endif /* SAM_USED */
            }
            else if (MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status)
            {
                MDM_ENC_Set_Storage_State(MDM_STORAGE_STATE_SUSPEND);
            }
            else
            {
                MDM_LOG_ERROR(("storage_status:%d",pl_storage->storage_status));
            }

            if (((MDM_STORAGE_STATE)pl_storage->sub_storage_state == MDM_STORAGE_STATE_SUSPEND ||
                    (MDM_STORAGE_STATE)pl_storage->sub_storage_state == MDM_STORAGE_STATE_DISCONNECT)
                && (MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status))
            {
                memset(&release_disk_access_pl, 0, sizeof(release_disk_access_pl));
                release_disk_access_pl.mdm_storage_state = pl_storage->sub_storage_state;

                MDM_LOG_INFO1(("posting msg for closing DB"));

                (void)ENC_PostEventToEncTask(ENC_EVENT_RELEASE_DISK_ACCESS,
                (const void*)(&release_disk_access_pl), sizeof(release_disk_access_pl));
            }
        }
    }
    else
    {
        MDM_LOG_ERROR(("ENC_RetrieveStorageConfigDetails failed."));
    }

    return enc_status;
}


static void SetENCClientState(MDM_ENC_STATE state)
{
    f_enc_state = state;
}

static MDM_ENC_STATE GetENCClientState(void)
{
    return(f_enc_state);
}

MHC_API_STATUS MDM_ENC_GetIndxFromSessionHandle (MHC_API_HANDLE session_handle, uint8_t *session_index)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    uint8_t idx = 0;

    MDM_DECLARE_FUNCTION("MDM_ENC_GetIndxFromSessionHandle");
    MDM_LOG_FN_ENTRY();

    for (idx=0;idx < f_enc_max_rules_enabled ;idx++)
    {
        if (f_enc_session_info[idx].session_handle == session_handle)
        {
            mhc_status = MHC_API_STATUS_OK;
            *session_index = idx;
            break;
        }
    }

    MDM_LOG_FN_EXIT(mhc_status);
    return mhc_status;
}

static void SuspendAllActiveSessions(void )
{
    uint8_t idx = 0;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("SuspendAllActiveSessions");
    MDM_LOG_FN_ENTRY();

    for (idx = 0;idx < f_enc_max_rules_enabled ;idx++)
    {
        if (!IS_VALID_ENC_SESSION(idx))
        {
            MDM_LOG_INFO1(("Suspend NOT Required; curr_state:%d", f_enc_session_info[idx].state));
            continue;
        }

        MDM_LOG_INFO1(("Suspend Required; curr_state:%d", f_enc_session_info[idx].state));
        if ((mhc_status = MHC_API_SESSION_SuspendSession(f_enc_session_info[idx].session_handle)) != MHC_API_STATUS_OK)
        {
            MDM_LOG_INFO1(("SuspendAllActiveSessions: MHC_API_SESSION_SuspendSession() failed!! with %x for session_handle[%d]", mhc_status, f_enc_session_info[idx].session_handle));
        }
        else
        {
            MDM_LOG_INFO1(("Suspend Request Success for session_handle[0x%x]", f_enc_session_info[idx].session_handle));
            f_enc_session_info[idx].state = MDM_ENC_STATE_SESSION_SUSPEND_IN_PROGRESS;
        }
    }
}

void ENC_ResumeSession(uint8_t session_idx)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;

    MDM_DECLARE_FUNCTION("ENC_ResumeSession");
    MDM_LOG_FN_ENTRY();

    if (f_enc_session_info[session_idx].state== MDM_ENC_STATE_SESSION_SUSPENDED )
    {
        if ((f_curr_connection_value != 0) && (f_enc_session_info[session_idx].is_resume_req != false))
        {
            mhc_status = MHC_API_SESSION_AssignConnection(f_enc_session_info[session_idx].session_handle,f_curr_connection_value);

            MDM_LOG_INFO1(("MHC_API_SESSION_AssignConnection returns 0X%x", mhc_status));
        }
        else
        {
            MDM_LOG_INFO1(("f_curr_connection_value:%d", f_curr_connection_value));
            mhc_status = MHC_API_STATUS_NOT_OK;
        }

        if ((mhc_status == MHC_API_STATUS_OK) &&
            ((mhc_status = MHC_API_SESSION_ResumeSession(f_enc_session_info[session_idx].session_handle))) == MHC_API_STATUS_OK)
        {
            MDM_LOG_INFO1(("MHC_API_SESSION_ResumeSession request successful"));
            f_enc_session_info[session_idx].state = MDM_ENC_STATE_SESSION_RESUME_IN_PROGRESS;
        }
        else
        {
            MDM_LOG_INFO1(("ENC_ResumeSession: MHC_API_SESSION_ResumeSession() failed!! with %x for new_xconn:%d session_handle:0x%x", mhc_status, f_curr_connection_value, f_enc_session_info[session_idx].session_handle ));
        }
    }
    else
    {
        MDM_LOG_INFO1(("Resume NOT Required; curr_state:%d for session_handle : 0x%x", f_enc_session_info[session_idx].state, f_enc_session_info[session_idx].session_handle));
    }
}

static void ResumeAllSuspendedSessions()
{
    uint8_t idx = 0;

    MDM_DECLARE_FUNCTION("ResumeAllSuspendedSessions");
    MDM_LOG_FN_ENTRY();

    for (idx=0;idx < f_enc_max_rules_enabled ;idx++)
    {
        ENC_ResumeSession (idx);
    }
}

/* Function to get storage info from enc config */
MDM_ENC_STATUS  ENC_RetrieveStorageConfigDetails(ENC_STORAGE_INFO * storage_info)
{
    MDM_ENC_STATUS ret_status = MDM_ENC_STATUS_NOT_OK;

    if(TRUE == f_enc_module_init)
    {
        if(NULL != storage_info)
        {
            memcpy(storage_info, &f_enc_storage_info, sizeof(ENC_STORAGE_INFO));
            ret_status = MDM_ENC_STATUS_OK;
        }
    }
    return(ret_status);
}

/* Function to set storage path creation to true */
void  ENC_EnableStoragePathCreation(USHORT info_indx)
{
    f_enc_storage_info.info[info_indx].path_created = TRUE;
}

static void SetResumeStatus (bool resume_status)
{
    uint8_t idx = 0;

    MDM_DECLARE_FUNCTION("SetResumeStatus");
    MDM_LOG_FN_ENTRY();

    for (idx = 0;idx < f_enc_max_rules_enabled;idx++)
    {
        f_enc_session_info[idx].is_resume_req = resume_status;
    }
}

void ENC_GetStoragePathOfChannelLogoDB(char* file_path)
{
    strncpy(file_path, (char*)f_enc_storage_info.info[1].path,strlen((char*)f_enc_storage_info.info[1].path));
}

uint32_t ENC_GetMaxPosterSize(void)
{
    return(f_enc_max_poster_size);
}

bool MDM_ENC_API_ServiceLogoTocSupported(void)
{
    return SERVICELOGO_TOC_IsSupported();
}

void MDM_ENC_API_ServiceLogoTocUpdateServiceInfo(char *service_db)
{
    (void)SERVICELOGO_TOC_UpdateServiceInfo(service_db);
}

void MDM_ENC_API_ServiceLogoTocUpdateUrl(char *service_logo, char *service_db)
{
    (void)SERVICELOGO_TOC_UpdateUrl(service_logo, service_db);
}

void MDM_ENC_API_NotifyResetInfo(void)
{
    (void)SERVICELOGO_TOC_ResetInfo();
}

void MDM_ENC_API_GetDiagnosticsPosterAcquitionInfo(char *diaginfo_buffer, uint16_t buffer_size)
{
    (void)SERVICELOGO_TOC_GetDiagnosticsInfo(diaginfo_buffer, buffer_size);
}

