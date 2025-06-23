/******************************************************************************
 *
 * Copyright (c) 2012 : NDS
 *
 * P R O P R I E T A R Y C O N F I D E N T I A L
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.
 * without whose prior written permission its contents must not be published,
 * adapted or reproduced in any form or disclosed or issued to any third party.
 *******************************************************************************
 *  Project Name            :  SARFT
 *  Task/Module Name        :  AITHandler module
 *  File Name               :  Aithandler.c
 *  Author                  :  Pravallika Choudhary T
 *
 *  Description             : Responsible for collecting AIT information from
 *                                    core and notyfying the App manager
 ******************************************************************************/

/* ANSI includes */
#include "string.h"
#include<sys/stat.h>

/* General includes */
#include "xtvtypes.h"
#include "type.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "api_ait.h"
#include "apiofs.h"
#include "apievent.h"
#include "api_ffs.h"
#include "apigui.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicontext.h"
#include "tv_core.h"
#include "apisvm.h"
#include "apisienq.h"
#include "locator.h"
#include "apimodem.h"

/* XTV includes */
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

/* External includes */
#include "systemutil_thread.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "memcfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "appbase.h"
#include "dvbsim.h"
#include "parental.h"
#include "videoguard.h"
#include "transportstream.h"
#include "networksearch.h"
#include "onsim.h"
#include "remotebook.h"
#include "streamstate.h"
#include "dlna.h"
#include "system.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "epgads.h"
#include "clientdef.h"
#include "aithandler.h"

#if (defined _DEBUG  || defined WIN32)
#ifdef EPG_AIT_DBG
#include "applog.h"
#define EPGE_DBG(params)            EPG_AIT_DBG(params)
#else
#define EPGE_DBG(params)
#endif
#ifndef EPGE_ERROR_DBG
#define EPGE_ERROR_DBG(params)
#endif
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

#define STORAGE_PATH_RAM    "/mnt/ram/"

typedef struct _AIT_HANDLER_STATE
{
    LOCATOR                                         current_locator;
    APPLICATION_LIST                                *ait_application_list;
    BOOLEAN                                         ait_data_validity;
    AIT_APPLICATION_SIGNALLING_INFO_LISTENER        application_signalling_info_listener;
    AIT_APPLICATION_INSTALL_LISTENER                application_install_listener;
    APPLICATION_INSTALL_QUEUE                       application_install_queue;
    AIT_HANDLING_CONFIG_PARAMS                      ait_config_params;
    SYSTEMUTIL_THR_Mutex_t                          ait_handler_mutex;
} AIT_HANDLER_STATE;

static STATUS InitApplicationList(_in_ AIT_APPLICATION_TYPE application_type);

static void FreeApplicationList(void);

static AIT_APPLICATION_INFO_LIST* CreateNode(void);

static STATUS DeleteApplicationNodes(void);

static void ResetAITHandlerState(void);

static void ResetAITApplicationInstallQueue(void);

static void SetNodeDefaultValues(_in_ AIT_APPLICATION_INFO_LIST *ait_app_info);

static STATUS CreateApplicationNode(_out_ AIT_APPLICATION_INFO_LIST *ait_app_info);

static void PrintNodeValues(void);

static BOOLEAN CreateDirecoryRecursively(_in_ UBYTE *fullpath);

static STATUS HandleNewAITSubtableNotification(_in_ ULONG event, _in_ void *payload);

static STATUS SaveFiletoRAMFS(_in_ UBYTE *finalpath,
                               _in_ PL_OFS_OBJECT_ACQUIRED *pl_trigger,
                               _in_ USHORT count);

static STATUS StartApplicationRequest(_in_ AIT_APPLICATION_INSTALL_REQUEST *application_install_request,
                                        _out_ AIT_APPLICATION_DOWNLOAD_STATUS download_status,
                                        _in_ UBYTE component_tag,
                                        _in_ XCONNECTION xconnection);

static void ComputeFullyQualifiedPath(_in_ UBYTE * str1,
                                        _in_ UBYTE * str2,
                                        _out_ UBYTE *finalpath);

static STATUS GetApplicationInfoAtindexfromAIT(_in_ USHORT app_index,
                                                _in_ XCONNECTION xconnection,
                                                _in_ AIT_APPLICATION_TYPE application_type,
                                                _out_ AIT_APPLICATION_INFO_LIST* app_info);

static AIT_HANDLER_STATE f_ait_handler_state = {{0},NULL,FALSE,NULL,NULL,{0},{0},SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE};

/*****************************************************************************************************************************/

void AITHANDLER_Init (void)
{
    AIT_APPLICATION_TYPE    application_type    = DVB_INVALID_APPLICATION ;
    USHORT                  app_support_index   = 0;
    STATUS                  status              = NOT_OK;

    EPGE_DBG(("AITHANDLER initialization"));

    f_ait_handler_state.ait_application_list                  = NULL;
    f_ait_handler_state.ait_data_validity                     = FALSE;
    f_ait_handler_state.application_signalling_info_listener  = NULL;
    f_ait_handler_state.application_install_listener          = NULL;

    memset(&f_ait_handler_state.ait_config_params,0,sizeof(AIT_HANDLING_CONFIG_PARAMS));
    memset(&f_ait_handler_state.application_install_queue,0,sizeof(APPLICATION_INSTALL_QUEUE));
    memset(&f_ait_handler_state.current_locator,0,sizeof(LOCATOR));

    CLIENT_GetAITConfigParams((void *)&f_ait_handler_state.ait_config_params);

    for (app_support_index = 0; app_support_index < f_ait_handler_state.ait_config_params.num_application_types;  app_support_index++)
    {
        application_type = f_ait_handler_state.ait_config_params.supported_app_types[app_support_index];

        if ((status = APIAITEnableApplicationType(application_type, XCONNECTION_INVALID)) != OK)
        {
            EPGE_ERROR_DBG(("APIAITEnableApplicationType failed with status[%d]",status));
        }
        else
        {
            EPGE_DBG(("AIT subtable for the corresponding application type is enabled"));
        }
    }
    EPGE_DBG(("AITHANDLER exit"));
}

STATUS  ENGAPIAITHandlerRegisterApplicationSignallingInfoListener(AIT_APPLICATION_SIGNALLING_INFO_LISTENER app_signalling_info_listener)
{
    STATUS status = NOT_OK;

    EPGE_DBG(("ENGAPIAITHandlerRegisterApplicationSignallingInfoListener : ENTRY"));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex)))
    {
        f_ait_handler_state.application_signalling_info_listener = app_signalling_info_listener;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
        {
            EPGE_ERROR_DBG(("Failed to unlock mutex"));
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("mutex lock is failed"));
    }
    return status;
}

STATUS ENGAPIAITHandlerRegisterApplicationResponseListener(AIT_APPLICATION_INSTALL_LISTENER app_install_listener)
{
    STATUS  status  = NOT_OK;

    EPGE_DBG(("entered ENGAPIAITHandlerRegisterApplicationResponseListener"));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex)))
    {
        f_ait_handler_state.application_install_listener = app_install_listener;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
        {
            EPGE_ERROR_DBG(("Failed to unlock mutex"));
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("mutex lock is failed"));
    }
    return status;
}

/*locator,xconnection need to be obtained. The component tag present in selector byte of transport protocol descriptor */
STATUS ENGAPIAITHandlerRequestInstallApplication( _in_ AIT_APPLICATION_INSTALL_REQUEST *application_install_request)
{
    LOCATOR                        locator                      = {0};
    BOOLEAN                        is_valid_service             = FALSE;
    XCONNECTION                    xconnection                  = XCONNECTION_INVALID;
    STATUS                         status                       = NOT_OK;
    USHORT                         tp_index                     = 0;
    AIT_APP_BASIC_INFO             basic_info                   = (AIT_APP_BASIC_INFO){0};
    AIT_APP_TRANSPORT_SELECTORBYTE app_transport_selectorbyte   = {{0,},};
    AIT_APPLICATION_DOWNLOAD_STATUS    download_status          = AIT_APPLICATION_DOWNLOAD_STATUS_INVALID_REQUEST;
    UBYTE                          url_ext_count                = 0;

    status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
    status &= ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, NULL);

    EPGE_DBG(("application type is %x",application_install_request->application_type));
    EPGE_DBG(("file mode is %d",application_install_request->file_mode));
    EPGE_DBG(("application id is %x",application_install_request->identifier.application_id));
    EPGE_DBG(("organisation id is %x",application_install_request->identifier.organisation_id));
    EPGE_DBG(("location is %d",application_install_request->location));
    EPGE_DBG(("path is %s",application_install_request->path));
    EPGE_DBG(("protocol id is %d",application_install_request->protocol_id));
    EPGE_DBG(("transport_stream_id is %d",application_install_request->srv_ref.transport_stream_id));
    EPGE_DBG(("service id is %d",application_install_request->srv_ref.service_id));
    EPGE_DBG(("original_network_id id is %d",application_install_request->srv_ref.original_network_id));

    if ((status == OK) && (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex))))
    {
        is_valid_service = APPBASE_CompareDVBServiceRef(&application_install_request->srv_ref, &locator.loc.srv_ref);

        if ((f_ait_handler_state.ait_data_validity) && (is_valid_service))
        {
            //get number of transports, comparison with protocol ID,call gettransportprotocolselectorbyte
            if ((status = APIAITGetApplicationBasicInfo(application_install_request->application_type,
                                                        (AIT_APPLICATION_IDENTIFIER*)&application_install_request->identifier,
                                                        &basic_info,
                                                        xconnection)) != OK)
            {
                EPGE_ERROR_DBG(("APIAITGetApplicationBasicInfo Failed with status[%d]",status));
            }
            else
            {
                for (tp_index = 0; tp_index < basic_info.transport_params.no_of_tp; tp_index++)
                {
                    if (basic_info.transport_params.protocol_id[tp_index] == application_install_request->protocol_id)
                    {
                        /* url_ext_count = Used only in case of transport protocol is that of
                         * Transport HTTP via interaction channel.
                         * In case of object carousal pass address of a dummy variable with value 0
                         */
                        status = APIAITGetTransportProtocolSelectorbyte(application_install_request->application_type,
                                                                        (AIT_APPLICATION_IDENTIFIER*)&application_install_request->identifier,
                                                                        &url_ext_count,
                                                                        tp_index,
                                                                        &app_transport_selectorbyte,xconnection);
                        break;
                    }
                    else
                    {
                        status = NOT_OK;
                        EPGE_DBG(("Still not found matching tp...."));
                        continue;
                    }
                }

                if (status == OK)
                {
                    EPGE_DBG(("component tag[0x%x]",app_transport_selectorbyte.oc_selector_byte.component_tag));
                    status = StartApplicationRequest(application_install_request,
                                                     download_status,
                                                     (UBYTE)app_transport_selectorbyte.oc_selector_byte.component_tag,
                                                     xconnection);
                }
                else
                {
                    EPGE_DBG(("status of StartApplicationRequest is not OK "));
                }
            }
        }
        else
        {
            EPGE_DBG(("invalid service"));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
        {
            EPGE_ERROR_DBG(("Failed to unlock mutex"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("mutex lock is failed"));
    }
    return status;
}

void AITHANDLER_StreamStateChanged( _in_ ULONG streamType, _in_ ULONG newState)
{
    STATUS          status          = NOT_OK;
    LOCATOR         locator         = {0};
    BOOLEAN         is_equal        = FALSE;

    /*check stream state is started and stream type is live*/
    if ((streamType == STREAM_TYPE_LIVE) && (newState == STREAM_STATE_STARTED))
    {
        /* check current decoder locator */
        ENGAPIStreamStateGetCurrentDecoderLocator(&locator);

        if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex)))
        {
            EPGE_DBG(("AITHANDLER_StreamStateChanged: success in locking the mutex"));

            /* check current decoder locator is not same as previous.*/
            status = ENGAPIAppBaseEqualLocator(&locator, &f_ait_handler_state.current_locator, &is_equal);

            if ((status == OK) && (is_equal == FALSE))
            {
                ResetAITHandlerState();
                ResetAITApplicationInstallQueue();
                memcpy(&f_ait_handler_state.current_locator, &locator, sizeof(f_ait_handler_state.current_locator));
            }
            else
            {
                EPGE_DBG(("AITHANDLER_StreamStateChanged: same service"));
            }

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
            {
                EPGE_ERROR_DBG(("Failed to unlock mutex"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("mutex lock is failed"));
        }
    }
    else
    {
        EPGE_DBG(("AITHANDLER_StreamStateChanged: unhandled stream type[%d] and stream state[%d]",streamType,newState));
    }
}

void AITHANDLER_NotificationHandler(_in_ ULONG event, _in_ void *payload)
{
    PL_AIT_STATUS *pl_ait_status   = NULL;
    STATUS         status          = NOT_OK;

    if (payload != NULL)
    {
        switch (event)
        {
            case EV_AIT_STATUS:
                pl_ait_status   = (PL_AIT_STATUS *)payload;
                EPGE_DBG(("AITHANDLER_NotificationHandler : EV_AIT_STATUS[%d]",pl_ait_status->status));
                if (pl_ait_status->status == AIT_SUB_TABLE_PRESENT)
                {
                    EPGE_DBG(("AIT sub table is present"));
                }
                else
                {
                    EPGE_DBG(("AIT sub table is not present"));

                    ResetAITHandlerState();

                    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex)))
                    {
                        EPGE_DBG(("success in locking the mutex"));

                        status = InitApplicationList(DVB_INVALID_APPLICATION);

                        if (status == OK)
                        {
                            EPGE_DBG(("posting the AIT absence information"));
                            ENGAPIStreamStateGetCurrentDecoderLocator(&f_ait_handler_state.current_locator);
                            memcpy(&f_ait_handler_state.ait_application_list->srv_ref, &f_ait_handler_state.current_locator.loc.srv_ref, sizeof(f_ait_handler_state.current_locator));
                            PrintNodeValues();
                            if(f_ait_handler_state.application_signalling_info_listener != NULL)
                            {
                                f_ait_handler_state.application_signalling_info_listener(f_ait_handler_state.ait_application_list,0);
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("listener is null"));
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("InitApplicationList status is not ok"));
                        }

                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
                        {
                            EPGE_ERROR_DBG(("Failed to unlock mutex"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("mutex lock is failed"));
                    }
                }
                break;

            case EV_NEW_AIT_SUB_TABLE:

                if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex)))
                {
                    EPGE_DBG(("success in locking the mutex"));
                    HandleNewAITSubtableNotification(event,payload);
                    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
                    {
                        EPGE_ERROR_DBG(("Failed to unlock mutex"));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("mutex lock is failed"));
                }
                break;

            case EV_OFS_OBJECT_ACQUIRED:
                AITHANDLER_ObjectAcquired(event,payload);
                break;

            case EV_OFS_SRG_ACQUIRED:
                AITHANDLER_SRGAcquired(event,payload);
                break;

            default:
                EPGE_DBG(("Event 0x%08X not serviced by AITHANDLER_NotificationHandler", event));
                break;
        }
    }
}

static STATUS HandleNewAITSubtableNotification(_in_ ULONG event, _in_ void * payload)
{

    STATUS                            status                        = NOT_OK;
    PL_NEW_AIT_SUB_TABLE              *pl_ait                       = NULL;
    XCONNECTION                       xconnection                   = XCONNECTION_INVALID;
    AIT_APPLICATION_TYPE              application_type              = DVB_INVALID_APPLICATION ;
    AIT_APPLICATION_INFO_LIST         *new_node                     = NULL;
    USHORT                            app_count                    = 0;
    BOOLEAN                           is_valid_service              = FALSE;
    BOOLEAN                           is_valid_application_type     = FALSE;
    USHORT                            app_support_index             = 0;
    USHORT                            app_index                     = 0;
    AIT_APPLICATION_INFO_LIST         *app_ait_info                 = NULL;


    EPGE_DBG(("HandleNewAITSubtableNotification: entry"));

    pl_ait = (PL_NEW_AIT_SUB_TABLE *)payload;

    EPGE_DBG(("pl_ait->application_type is %x",pl_ait->application_type));

    /* validate the application type for the configured app types */

    for (app_support_index = 0; app_support_index < f_ait_handler_state.ait_config_params.num_application_types; app_support_index++)
    {
        EPGE_DBG(("application type of config params is %x",f_ait_handler_state.ait_config_params.supported_app_types[app_support_index]));

        if (pl_ait->application_type == f_ait_handler_state.ait_config_params.supported_app_types[app_support_index])
        {
            EPGE_DBG(("application type match is found"));
            application_type = f_ait_handler_state.ait_config_params.supported_app_types[app_support_index];
            is_valid_application_type = TRUE;
            break;
        }
        else
        {
            EPGE_DBG(("application type match is still not found"));
        }
    }

    if (is_valid_application_type)
    {
        /*validating the service*/
        is_valid_service = APPBASE_CompareDVBServiceRef(&f_ait_handler_state.current_locator.loc.srv_ref, &pl_ait->serv_ref);

        if (is_valid_service)
        {
            /* get the current xconnection*/
            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,NULL);

            status = InitApplicationList(pl_ait->application_type);

            if (status == OK)
            {
                if ((status = APIAITGetNumberofApplications(application_type,
                                                            &app_count,
                                                            xconnection)) != OK)
                {
                    EPGE_DBG(("APIAITGetNumberofApplications Failed"));
                }
                else
                {
                    EPGE_DBG(("APIAITGetNumberofApplications No of Applications = %d",app_count));
                    f_ait_handler_state.ait_application_list->num_applications = app_count;
                }
            }

            if (app_count == 0)
            {
                status = NOT_OK;
            }
            else
            {
                memcpy(&f_ait_handler_state.ait_application_list->srv_ref,&f_ait_handler_state.current_locator.loc.srv_ref,sizeof(SERVICE_REF));
                for (app_index = 0 ; app_index < app_count; app_index++)
                {
                    status = CreateApplicationNode(new_node);
                }

                if (status == OK)
                {
                    app_ait_info = f_ait_handler_state.ait_application_list->application_info_list;
                    for (app_index = 0 ; app_index < app_count; app_index++)
                    {
                        status = GetApplicationInfoAtindexfromAIT(app_index, xconnection, pl_ait->application_type, app_ait_info);
                        if (status == OK)
                        {
                           app_ait_info = app_ait_info->next_reference;
                        }
                    }
                }

                if (status == OK)
                {
                    if (f_ait_handler_state.application_signalling_info_listener != NULL)
                    {
                        EPGE_DBG(("posting the AIT info list"));
                        f_ait_handler_state.application_signalling_info_listener(f_ait_handler_state.ait_application_list,0);
                        f_ait_handler_state.ait_data_validity = TRUE;
                    }
                }
            }
        }
        else
        {
            EPGE_DBG(("current locator and locator are not same"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleNewAITSubtableNotification: validity is false"));
    }
    EPGE_DBG(("HandleNewAITSubtableNotification : EXIT"));
    return status;
}

STATUS AITHANDLER_SRGAcquired(_in_ ULONG event, _in_ void * payload)
{
    UBYTE                  my_ofs_url[MAX_SRG_TAG_LENGTH] = {0};
    OBJ_NAME_LIST          *objList                       = NULL;
    OBJECT_REQUEST         objReq;
    USHORT                 no_of_objects                  = 0;
    USHORT                 obj_count                      = 0;
    STATUS                 status                         = NOT_OK;
    PL_OFS_SRG_ACQUIRED    *pl                            = (PL_OFS_SRG_ACQUIRED *)payload;
    OBJ_TAG                object_tag                     = INVALID_TAG;
    USHORT                 count                          = 0;

    EPGE_DBG(("Got SRG acquired notification. ofs_url[%s]", pl->ofs_url));
    strncpy((char *)my_ofs_url, (char *)pl->ofs_url, MAX_SRG_TAG_LENGTH);

    status = APIOfsGetNoOfObjects((UBYTE *)&my_ofs_url,NULL,&no_of_objects);

    objReq.obj_path = NULL;
    objReq.obj_index = 0;

    EPGE_DBG(("AITHANDLER_SRGAcquired APIOfsGetNoOfObjects status[%d] no_of_objects[%d]",status,no_of_objects));

    objList = (OBJ_NAME_LIST *)APIMalloc(no_of_objects * sizeof(OBJ_NAME_LIST));

    if (objList && ((status = APIOfsGetObjectNameList((UBYTE *)&my_ofs_url,&no_of_objects,&objReq,objList)) == OK))
    {
        EPGE_DBG(("AITHANDLER_SRGAcquired:  APIOfsGetObjectNameList success"));

        for (obj_count=0; obj_count < no_of_objects; obj_count++)
        {
            EPGE_DBG(("APIOfsGetObjectNameList File list - %s",objList[obj_count].obj_name));
            //memcpy(f_ait_handler_state.application_install_queue.app_install_info[count].ofs_url,(char *)objList[obj_count].obj_name,AIT_MAX_STRING_LENGTH);

            for (count = 0; count < MAX_ALLOWED_REQUESTS; count++)
            {
                /*validating the component tag*/
                if (f_ait_handler_state.application_install_queue.app_install_info[count].component_tag  == pl->component_tag)
                {
                    memcpy(f_ait_handler_state.application_install_queue.app_install_info[count].ofs_url,(char *)objList[obj_count].obj_name,AIT_MAX_STRING_LENGTH);
                    break;
                }
                else
                {
                 EPGE_DBG(("AITHANDLER_SRGAcquired: Still not found matching tag"));
                }
            }
            status = APIOfsObjectOpen(objList[obj_count].obj_name,(UBYTE *)"r",0,&object_tag);
            EPGE_DBG(("APIOfsObjectOpen status[%d]",status));
        }

        APIFree(objList);
    }
    else
    {
        EPGE_DBG(("AITHANDLER_SRGAcquired:  APIOfsGetObjectNameList fail"));
    }
    return status;
}

STATUS AITHANDLER_ObjectAcquired(_in_ ULONG event, _in_ void * payload)
{

    USHORT                          status                          = NOT_OK;
    PL_OFS_OBJECT_ACQUIRED          *pl_trigger                     = NULL;
    USHORT                          count                           = 0;
    UBYTE *                         finalpath                       = NULL;
    AIT_APPLICATION_INSTALL_RESPONSE    application_install_response    = {{0},{0},0,{0}};

    EPGE_DBG(("AITHANDLER_ObjectAcquired : entry"));
    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ait_handler_state.ait_handler_mutex)))
    {
        if (event == EV_OFS_OBJECT_ACQUIRED)
        {
            pl_trigger = (PL_OFS_OBJECT_ACQUIRED *)payload;

            EPGE_DBG(("AITHANDLER_ObjectAcquired : pl_trigger->object_tag[0x%x]",pl_trigger->object_tag));

            /* Currently since one service with one application, queue slot will
             * be always zero. But service with 2 or more applications, logic needs
             * to be changed, validation scenario needs to be taken care
             */

            //for (count = 0; count < MAX_ALLOWED_REQUESTS; count++)
            //{
                EPGE_DBG(("AITHANDLER_ObjectAcquired : componenttag[0x%x]",f_ait_handler_state.application_install_queue.app_install_info[count].component_tag));
                //if (f_ait_handler_state.application_install_queue.app_install_info[count].component_tag  == pl_trigger->object_tag)
                //{
                    if (f_ait_handler_state.application_install_queue.app_install_info[count].app_install_request.location == AIT_STORAGE_LOCATION_RAM)
                    {
                        finalpath = APIMalloc(AIT_MAX_URL_LENGTH);

                        if (finalpath)
                        {
                            EPGE_DBG(("AITHANDLER_ObjectAcquired : f_ait_handler_state.application_install_queue.app_install_info[count].ofs_url[%s] ",f_ait_handler_state.application_install_queue.app_install_info[count].ofs_url));
                            EPGE_DBG(("AITHANDLER_ObjectAcquired : f_ait_handler_state.application_install_queue.app_install_info[count].app_install_request.path[%s]",f_ait_handler_state.application_install_queue.app_install_info[count].app_install_request.path));

                            ComputeFullyQualifiedPath((UBYTE *)f_ait_handler_state.application_install_queue.app_install_info[count].app_install_request.path, (UBYTE *)f_ait_handler_state.application_install_queue.app_install_info[count].ofs_url, finalpath);

                            status = SaveFiletoRAMFS(finalpath,pl_trigger,count);
                            strcpy((char*)&application_install_response.final_path,(const char*)STORAGE_PATH_RAM);
                            strcat((char *)&application_install_response.final_path,(const char*)finalpath);

                            EPGE_DBG(("AITHANDLER_ObjectAcquired : SaveFiletoRAMFS path to appmanager[%s]",application_install_response.final_path));

                            if (status == OK)
                            {
                                //notify the appmanager
                                f_ait_handler_state.application_install_queue.app_install_info[count].status = AIT_APPLICATION_DOWNLOAD_COMPLETED_OK;
                                application_install_response.download_status = f_ait_handler_state.application_install_queue.app_install_info[count].status;
                                memcpy(&application_install_response.srv_ref,&f_ait_handler_state.application_install_queue.app_install_info[count].app_install_request.srv_ref,sizeof(SERVICE_REF));
                                memcpy(&application_install_response.identifier,&f_ait_handler_state.application_install_queue.app_install_info[count].app_install_request.identifier,sizeof(APPLICATION_IDENTIFIER));

                                if (f_ait_handler_state.application_install_listener != NULL)
                                {
                                    f_ait_handler_state.application_install_listener(&application_install_response);
                                }
                            }
                            else
                            {
                                EPGE_DBG(("AITHANDLER_ObjectAcquired : SaveFiletoRAMFS status is NOT OK"));
                            }
                            APIFree(finalpath);
                            memset(&f_ait_handler_state.application_install_queue.app_install_info[count],0,sizeof(APPLICATION_INSTALL_INFO));
                        }
                        else
                        {
                            status = NOT_OK;
                            EPGE_ERROR_DBG(("Failed to allocate memory"));
                        }
                    }
                    else
                    {
                       EPGE_DBG(("AITHANDLER_ObjectAcquired : storage location is not FFS"));
                    }
                    /*break;
                }
                else
                {

                    EPGE_DBG(("AITHANDLER_ObjectAcquired : component tag matching is not found"));
                }
            }*/
            /*clean up the slot and re calculate the first free slot.
                install_application.first_free_slot--;*/

            if (count < f_ait_handler_state.application_install_queue.first_free_slot )
            {
                f_ait_handler_state.application_install_queue.first_free_slot = count;
            }
        }
        else
        {
            EPGE_DBG(("AITHANDLER_ObjectAcquired : event is 0x%x",event));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexUnlock(&f_ait_handler_state.ait_handler_mutex)))
        {
            EPGE_ERROR_DBG(("Failed to unlock mutex"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("mutex lock is failed"));
    }

    return status;
}

static BOOLEAN CreateDirecoryRecursively(_in_ UBYTE *fullpath)
{

    USHORT      dir_index       = 0;
    UBYTE       *dir_found      = NULL;
    UBYTE       *tempFilepath   = NULL;
    int         rv              = -1;
    UBYTE       *directory_path = NULL;
    struct stat st;

    tempFilepath   = (UBYTE *)APIMalloc(AIT_MAX_URL_LENGTH);
    directory_path = (UBYTE *)APIMalloc(AIT_MAX_URL_LENGTH);

    EPGE_DBG(("CreateDirecoryRecursively : file path is %s",fullpath));

    if ((tempFilepath != NULL) && (directory_path != NULL) && (fullpath != NULL))
    {
        memset(tempFilepath, 0, AIT_MAX_URL_LENGTH);
        memset(directory_path, 0, AIT_MAX_URL_LENGTH);

        dir_found = (UBYTE *)strstr((const char*)fullpath, (const char*)"/");

        if(stat("/mnt/ram/NDS/app",&st) == 0)
        {
           EPGE_DBG((" /mnt/ram/NDS/app is already present"));
           dir_found = (UBYTE *)strstr((const char*)(fullpath+strlen("NDS/app/")), (const char*)"/");
        }
        else
        {
            EPGE_DBG((" /mnt/ram/NDS/app is not present, proceed further"));
        }

        if (dir_found != NULL)
        {
            dir_index  = 0;
            while(dir_found)
            {
                for (;&fullpath[dir_index] != dir_found; dir_index++)
                {
                    tempFilepath[dir_index] = fullpath[dir_index];
                }
                tempFilepath[dir_index + 1] = '\0';
                strcpy((char*)directory_path,(const char*)STORAGE_PATH_RAM);
                strcat((char*)directory_path,(const char*)tempFilepath);

                EPGE_DBG(("Directory_path is %s",directory_path));
                rv= mkdir((char*)directory_path,S_IRWXU); /*POSIX call for directory creation*/

                if(rv == -1)
                {
                    EPGE_ERROR_DBG(("Error in creating the directory"));
                    APIFree(tempFilepath);
                    APIFree(directory_path);
                    tempFilepath = NULL;
                    directory_path = NULL;
                    return FALSE;
                }
                else
                {
                    EPGE_DBG(("Successfully created the directory %s",directory_path));
                    dir_found = (UBYTE *)strstr((const char*)(fullpath + dir_index + 1), (const char*)"/");
                    tempFilepath[dir_index++] = '/';
                    tempFilepath[dir_index + 1] = '\0';
                }
            }
        }
        else
        {
            EPGE_DBG(("No directory to be created...."));
        }
        APIFree(tempFilepath);
        APIFree(directory_path);
        tempFilepath = NULL;
        directory_path = NULL;
    }
    else
    {
        EPGE_ERROR_DBG(("Memory allocation failed for file path"));
        return FALSE;
    }
    return TRUE;
}

static void PrintNodeValues(void)
{
    AIT_APPLICATION_INFO_LIST*        print_node        = NULL;
    USHORT                            print_index       = 0;
    USHORT                            transport_index   = 0;

    print_node = f_ait_handler_state.ait_application_list->application_info_list;

    if (f_ait_handler_state.ait_application_list != NULL)
    {
        EPGE_DBG(("ait_application_list->num_applications %d", f_ait_handler_state.ait_application_list->num_applications));
        EPGE_DBG(("ait_application_list->application_type %d", f_ait_handler_state.ait_application_list->application_type));

        EPGE_DBG(("ait_application_list.srv_ref.service_id %d",f_ait_handler_state.ait_application_list->srv_ref.service_id));
        EPGE_DBG(("ait_application_list.srv_ref.transport_stream_id %d",f_ait_handler_state.ait_application_list->srv_ref.transport_stream_id));
        EPGE_DBG(("ait_application_list.srv_ref.original_network_id %d",f_ait_handler_state.ait_application_list->srv_ref.original_network_id));
    }

    while(print_node!= NULL)
    {
        EPGE_DBG(("Information of %d application ",print_index+1));
        EPGE_DBG(("application_id = %d, organisation_id = %d",print_node->identifier.application_id,print_node->identifier.organisation_id));
        EPGE_DBG(("control code = %d",print_node->control_code));
        EPGE_DBG(("application priority =%d",print_node->application_descriptor.application_priority));
        EPGE_DBG(("platform profile =%d",print_node->application_descriptor.platform_profile));
        EPGE_DBG(("service bound flag = %d",print_node->application_descriptor.service_bound_flag));
        EPGE_DBG(("version_major = %d",print_node->application_descriptor.version_major));
        EPGE_DBG(("version_micro = %d",print_node->application_descriptor.version_micro));
        EPGE_DBG(("version_minor = %d",print_node->application_descriptor.version_minor));
        EPGE_DBG(("visibility = %d",print_node->application_descriptor.visibility));

        EPGE_DBG(("application name = %s",print_node->name_descriptor.app_name));
        EPGE_DBG(("iso_lang_code = %s",print_node->name_descriptor.iso_lang_code));
        EPGE_DBG(("application_name_length = %d",print_node->name_descriptor.app_name_text_len));
        EPGE_DBG(("number of transports = %d",print_node->transport_info.no_of_transports));
        for (transport_index = 0;transport_index < print_node->transport_info.no_of_transports;transport_index++)
        {
            EPGE_DBG(("information of %d transport",transport_index+1));
            EPGE_DBG(("protocol id = %d",print_node->transport_info.protocol_id[transport_index]));
            EPGE_DBG(("transport_protocol_label = %d",print_node->transport_info.transport_protocol_label[transport_index]));
            transport_index++;
        }

        EPGE_DBG(("application_type = %x",print_node->application_type_info.application_type));
        if (print_node->application_type_info.application_type == NGB_J_XLET_APPLICATION)
        {
            EPGE_DBG(("base_dir_byte %s", print_node->application_type_info.app_ype_info.ngb_j_application_info.ngb_j_app_location.base_dir_byte));
            EPGE_DBG(("classpath_extn_byte %s", print_node->application_type_info.app_ype_info.ngb_j_application_info.ngb_j_app_location.classpath_extn_byte));
            EPGE_DBG(("initial_class_byte %s", print_node->application_type_info.app_ype_info.ngb_j_application_info.ngb_j_app_location.initial_class_byte));
        }

        print_node = print_node->next_reference;
        print_index++;
    }
}


static STATUS InitApplicationList(_in_ AIT_APPLICATION_TYPE application_type)
{
    STATUS status = NOT_OK;

    EPGE_DBG(("InitApplicationList : ENTRY"));

    if (f_ait_handler_state.ait_application_list == NULL)
    {
        f_ait_handler_state.ait_application_list =(APPLICATION_LIST*)APIMalloc(sizeof(APPLICATION_LIST));

        if (f_ait_handler_state.ait_application_list)
        {
            f_ait_handler_state.ait_application_list->num_applications          = 0;
            f_ait_handler_state.ait_application_list->application_info_list     = NULL;
            f_ait_handler_state.ait_application_list->srv_ref                   = f_ait_handler_state.current_locator.loc.srv_ref;
            f_ait_handler_state.ait_application_list->application_type          = application_type;
            EPGE_DBG(("completed initialization"));
            status = OK;
        }
        else
        {
            EPGE_DBG(("fatal error"));
            status = NOT_OK;
        }
    }
    else
    {
         EPGE_DBG(("Application list is not NULL"));
    }
    EPGE_DBG(("InitApplicationList : EXIT"));
    return status;
}


static void FreeApplicationList(void)
{
    EPGE_DBG(("FreeApplicationList : ENTRY"));

    if (f_ait_handler_state.ait_application_list == NULL)
    {
        EPGE_DBG(("memory is already freed"));
    }
    else if (f_ait_handler_state.ait_application_list->application_info_list == NULL)
    {

        EPGE_DBG(("AIT application list is freed"));
        APIFree(f_ait_handler_state.ait_application_list);
        f_ait_handler_state.ait_application_list = NULL;
    }
    else
    {
        EPGE_DBG(("application info is not null"));
    }
    EPGE_DBG(("FreeApplicationList : EXIT"));
}

static AIT_APPLICATION_INFO_LIST* CreateNode(void)
{

    AIT_APPLICATION_INFO_LIST * new_node = NULL;

    new_node = (AIT_APPLICATION_INFO_LIST*)APIMalloc(sizeof(AIT_APPLICATION_INFO_LIST));
    EPGE_DBG(("CreateNode : ENTRY"));

    if (new_node == NULL)
    {
        EPGE_DBG(("out of memory"));
    }
    else
    {
        new_node->next_reference = NULL;
    }
    EPGE_DBG(("CreateNode : EXIT"));
    return new_node;
}

static void SetNodeDefaultValues(_in_ AIT_APPLICATION_INFO_LIST *ait_app_info)
{
    EPGE_DBG(("SetNodeDefaultValues : ENTRY"));

    ait_app_info->control_code      = AIT_CONTROL_CODE_UNDEFINED;
    memset(&ait_app_info->application_descriptor,0,sizeof(APPLICATION_DESCRIPTOR));
    memset(&ait_app_info->application_type_info,0,sizeof(AIT_APPLICATION_TYPE_INFO));
    memset(&ait_app_info->identifier,0,sizeof(APPLICATION_IDENTIFIER));
    memset(&ait_app_info->name_descriptor,0,sizeof(AIT_APPLICATION_NAME_DESCRIPTOR));
    memset(&ait_app_info->transport_info,0,sizeof(AIT_APPLICATION_TRANSPORT_INFO));

    EPGE_DBG(("SetNodeDefaultValues : EXIT"));
}

/* creates the application_info node and initialises with default values */

static STATUS CreateApplicationNode(_out_ AIT_APPLICATION_INFO_LIST *ait_app_info)
{
    AIT_APPLICATION_INFO_LIST*          temp_ait_app_info   = NULL;
    STATUS                              status              = NOT_OK;

    ait_app_info = CreateNode();
    EPGE_DBG(("CreateApplicationNode : ENTER"));

    if (ait_app_info != NULL)
    {
        SetNodeDefaultValues(ait_app_info);
        if (f_ait_handler_state.ait_application_list != NULL)
        {
            EPGE_DBG(("application list is not null"));

            if (f_ait_handler_state.ait_application_list->application_info_list == NULL)
            {
                /*first node in list*/
                EPGE_DBG(("initialising first node in the list"));
                f_ait_handler_state.ait_application_list->application_info_list = ait_app_info;
                status = OK;
            }
            else
            {
                temp_ait_app_info = f_ait_handler_state.ait_application_list->application_info_list;
                while (temp_ait_app_info->next_reference != NULL)
                {
                    temp_ait_app_info = temp_ait_app_info->next_reference;
                }
                temp_ait_app_info->next_reference = ait_app_info;
                status = OK;
            }
        }
        else
        {
            EPGE_DBG(("ait_application_list is null"));
            status = NOT_OK;
        }
    }
    else
    {
        EPGE_DBG(("out of memory in allocating for ait_app_info list"));
        status = NOT_OK;
    }
    return status;
}

static STATUS DeleteApplicationNodes(void)
{

    AIT_APPLICATION_INFO_LIST*          temp_node_free  = NULL;
    STATUS                              status          = NOT_OK;

    if (f_ait_handler_state.ait_application_list->application_info_list == NULL)
    {
        EPGE_DBG(("memory is already been cleared"));
    }
    else
    {
        while (f_ait_handler_state.ait_application_list->application_info_list != NULL)
        {
            temp_node_free = f_ait_handler_state.ait_application_list->application_info_list->next_reference;
            APIFree(f_ait_handler_state.ait_application_list->application_info_list);
            f_ait_handler_state.ait_application_list->application_info_list = temp_node_free;
        }

        status = OK;
    }
    return status;
}


static STATUS GetApplicationInfoAtindexfromAIT( _in_ USHORT app_index,
                                                 _in_ XCONNECTION xconnection,
                                                 _in_ AIT_APPLICATION_TYPE application_type,
                                                 _out_ AIT_APPLICATION_INFO_LIST* app_info)
{
    USHORT                  transport_index  = 0;
    STATUS                  status           = NOT_OK;
    AIT_APP_BASIC_INFO      basic_info       = {0};
    AIT_APPLICATION_TYPE    app_type         = (AIT_APPLICATION_TYPE)application_type;
    AIT_APP_NAME            ait_app_name     = {{0},{0},0};
    USHORT                  lang_count       = 0;

    app_info->application_type_info.application_type = app_type;

    if ((status = APIAITGetApplicationIdentifier(app_type,
                                                 app_index,
                                                 (AIT_APPLICATION_IDENTIFIER*)&app_info->identifier,
                                                 xconnection)) != OK)
    {
        EPGE_ERROR_DBG(("APIAITGetApplicationIdentifier Failed"));
    }
    else
    {
        if ((status = APIAITGetApplicationBasicInfo(app_type,
                                                    (AIT_APPLICATION_IDENTIFIER*)&app_info->identifier,
                                                    &basic_info,
                                                    xconnection)) != OK)
        {
            EPGE_ERROR_DBG(("APIAITGetApplicationBasicInfo Failed"));
        }
        else
        {
            app_info->control_code                                  = basic_info.control_code;
            app_info->application_descriptor.application_priority   = basic_info.app_desc.application_priority;
            app_info->application_descriptor.platform_profile       = basic_info.app_desc.application_profile;
            app_info->application_descriptor.service_bound_flag     = basic_info.app_desc.service_bound_flag;
            app_info->application_descriptor.version_major          = basic_info.app_desc.version_major;
            app_info->application_descriptor.version_micro          = basic_info.app_desc.version_micro;
            app_info->application_descriptor.version_minor          = basic_info.app_desc.version_minor;
            app_info->application_descriptor.visibility             = basic_info.app_desc.visibility;
            app_info->transport_info.no_of_transports               = basic_info.transport_params.no_of_tp;

            for (transport_index = 0; transport_index < app_info->transport_info.no_of_transports; transport_index++)
            {
                app_info->transport_info.protocol_id[transport_index] = basic_info.transport_params.protocol_id[transport_index];
                app_info->transport_info.transport_protocol_label[transport_index] = basic_info.transport_params.transport_protocol_label[transport_index];
            }

#ifdef FEATURE_SARFT_SUPPORT
            if (app_type == NGB_J_XLET_APPLICATION)
            {
                if ((status = APIAITGetNGBJavaApplicationLocation(application_type,
                                                                  (AIT_APPLICATION_IDENTIFIER*)&app_info->identifier,
                                                                  xconnection,
                                                                  (AIT_NGB_J_APP_LOCATION*)&app_info->application_type_info.app_ype_info.ngb_j_application_info.ngb_j_app_location))!= OK)
                {

                    EPGE_ERROR_DBG(("APIAITGetSimpleApplicationLocation Failed"));
                }

                /*else
                {

                    if ((status = APIAITGetNGBJavaApplication(application_type,
                                                              (AIT_APPLICATION_IDENTIFIER*)&app_info->identifier,
                                                              xconnection,
                                                              (AIT_NGB_J_APPLICATION*)&app_info->application_type_info.app_ype_info.ngb_j_application_info.ngb_j_application)) !=  OK)
                    {
                        EPGE_ERROR_DBG(("APIAITGetNGBJavaApplication failed"));
                    }
                }*/
            }
#endif
            if ((status = APIAITGetNumberofAppNameLanguages(app_type,
                                                           (AIT_APPLICATION_IDENTIFIER*)&app_info->identifier,
                                                           &lang_count,
                                                           xconnection)) != OK)
            {
                EPGE_ERROR_DBG(("APIAITGetApplicationBasicInfo Failed"));
            }

            else
            {
                if ((status = APIAITGetApplicationName(app_type,
                                                      (AIT_APPLICATION_IDENTIFIER*)&app_info->identifier,
                                                      &lang_count,
                                                      &ait_app_name,
                                                      xconnection)) != OK)
                {
                    EPGE_ERROR_DBG(("APIAITGetApplicationBasicInfo Failed"));
                }

                else
                {
                    memcpy(&app_info->name_descriptor,&ait_app_name,sizeof(AIT_APPLICATION_NAME_DESCRIPTOR));
                }
            }
        }
    }

    if (status == OK)
    {
        PrintNodeValues();
    }
    return status;
}


static void ResetAITHandlerState(void)
{
    STATUS status = NOT_OK;

    if (f_ait_handler_state.ait_application_list)
    {
        /* first you need to free all the nodes in the list */
        status = DeleteApplicationNodes();
        if (status == OK || f_ait_handler_state.ait_application_list->num_applications == 0)
        {
            FreeApplicationList();
        }
    }
    f_ait_handler_state.ait_data_validity = FALSE;
}

static STATUS StartApplicationRequest(_in_ AIT_APPLICATION_INSTALL_REQUEST *application_install_request,
                                         _out_ AIT_APPLICATION_DOWNLOAD_STATUS download_status,
                                         _in_ UBYTE component_tag,
                                         _in_ XCONNECTION xconnection)
{
    STATUS status   = NOT_OK;

    if (f_ait_handler_state.application_install_queue.first_free_slot > MAX_ALLOWED_REQUESTS)
    {
        EPGE_ERROR_DBG(("queue overflow"));
    }
    else
    {
        EPGE_DBG(("StartApplicationRequest : component_tag = %d",component_tag));
        //copy to queue ,start application
        f_ait_handler_state.application_install_queue.app_install_info[f_ait_handler_state.application_install_queue.first_free_slot].component_tag         = component_tag;
        f_ait_handler_state.application_install_queue.app_install_info[f_ait_handler_state.application_install_queue.first_free_slot].status                = download_status;
        memcpy(&f_ait_handler_state.application_install_queue.app_install_info[f_ait_handler_state.application_install_queue.first_free_slot].app_install_request,application_install_request, sizeof(AIT_APPLICATION_INSTALL_REQUEST));
#ifdef FEATURE_SARFT_SUPPORT
        status = APIAITStartApplication(xconnection,f_ait_handler_state.application_install_queue.app_install_info[f_ait_handler_state.application_install_queue.first_free_slot].component_tag);
#endif
    }

    if (status == OK)
    {
        // application download status as started
        f_ait_handler_state.application_install_queue.app_install_info[f_ait_handler_state.application_install_queue.first_free_slot].status = AIT_APPLICATION_DOWNLOAD_STARTED;
        f_ait_handler_state.application_install_queue.first_free_slot++;
    }
    else
    {
        EPGE_ERROR_DBG(("APIAITStartApplication failed with status[%d]",status));
    }
    return status;
}

static void ResetAITApplicationInstallQueue(void)
{
   EPGE_DBG(("free_slot = %d",f_ait_handler_state.application_install_queue.first_free_slot));
   f_ait_handler_state.application_install_queue.first_free_slot = 0;
   EPGE_DBG(("free_slot = %d",f_ait_handler_state.application_install_queue.first_free_slot));
   memset(f_ait_handler_state.application_install_queue.app_install_info,0,(MAX_ALLOWED_REQUESTS * sizeof(APPLICATION_INSTALL_INFO)));
}

static void ComputeFullyQualifiedPath(_in_ UBYTE * str1,
                                          _in_ UBYTE * str2,
                                          _out_ UBYTE *finalpath)
{
    UBYTE *found = NULL;

    if (str1 && str2 && finalpath)
    {
        found = (UBYTE *)strstr((const char*)str2,(const char*)":/");
        found = found+2;
        str2 = found;
        found = (UBYTE *)strstr((const char*)str2,(const char*)"/");

        EPGE_DBG(("ComputeFullyQualifiedPath : ENTRY"));
        EPGE_DBG(("ComputeFullyQualifiedPath : str1[%s]",str1));
        EPGE_DBG(("ComputeFullyQualifiedPath : str2[%s]",str2));

        strcpy((char*)finalpath,(const char*)str1);
        strcat((char*)finalpath,(const char*)found);
    }
    EPGE_DBG(("final path = %s",finalpath));
}

static STATUS SaveFiletoRAMFS(_in_ UBYTE *finalpath,
                               _in_ PL_OFS_OBJECT_ACQUIRED *pl_trigger,
                               _in_ USHORT count)
{
    BOOLEAN   create_directory                     = FALSE;
    STATUS    status                               = NOT_OK;
    FILE      *fp                                  = NULL;
    UBYTE     final_path[AIT_MAX_URL_LENGTH]       = {0};

    create_directory = CreateDirecoryRecursively(finalpath);
    strcpy((char*)&final_path,(const char*)STORAGE_PATH_RAM);
    strcat((char *)&final_path,(const char*)finalpath);
    EPGE_DBG(("final_path to app_manager = %s",final_path));

    EPGE_DBG(("SaveFiletoRAMFS pl_trigger->object_size [%ld]",pl_trigger->object_size));

    if (create_directory)
    {
        fp = fopen((const char*)final_path,"w");


        if(fp == NULL)
        {
            EPGE_ERROR_DBG(("file open is failed"));
        }
        else
        {
            fwrite(pl_trigger->obj_ptr, sizeof(pl_trigger->obj_ptr[0]),pl_trigger->object_size,fp);
            fclose(fp);
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Failed in creating directory"));
    }

    return status;
}

