/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Storage module
*  File Name            : mdm_storage_hdd.c
*  Author               : Shruthi  G M
*  Originated           : 26/3/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for stroage request functionality.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>


/* CMCF Inc */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* MDM API Includes  */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "apimdm.h"

/*lint -save -e760 -e309 -e547  -e762*/
#include "deviceman.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "content_util.h"
#include "sam.h"
#include "ucos.h"
#include "ofsevent.h"
#include "rtc.h"
#include "ofs.h"
#include "file.h"
#include "dsmevent.h"
#include "ofs_int.h"
/*lint -restore */


/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_utils.h"
#include "content_util.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_storage_hdd.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

#define MDM_CLIENT "MDM"

/*The clients registering for the directory deletion */
MDM_DIR_ACTION_CLIENTS *dir_info;

/*The clients registering for  notifciation from XTV */
MDM_STORAGE_INFO f_hdd_info;

/*Callback functions register for XTV storage device*/
static XSTATUS MDM_HDD_DeviceStatusCallback(
                            XCLIENT_ID clientID,
                            XCLIENT_notifyParams *params);

static void MDM_HDD_PowerStateCallback(
                           void * client_data,
                           XLONG event_data_1,
                           XLONG event_data_2);

static XSTATUS MDM_HDD_DeviceModeCallback(
                            XINIT_MODE_BITMASK mode,
                            XULONG  user_data);

static XSTATUS MDM_HDD_DeviceStopCallback(
                                                XULONG	device_handle,
                                                XINIT_STOP_DEVICE_REASON reason,
                                                XULONG              user_data);

static STATUS MDM_HDD_SetPowerModeOptions(void);

/*****************************************************************************
 *  Function Name : MDM_HDD_InternalClientRegister
 *****************************************************************************/
 /*!
 *  \brief    Each of the client registers itself for receiving the STATUS of the
 *            persistance store..
 *             All MDM componens would register this at the bootup.
 *             All registered client will be notified the HDD/USB status.
 *
 *  \param    The callback to pass on the events.
 *
 *  \return   MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_InternalClientRegister(MDM_STORAGE_CLBK storage_clblk)
{
    MDM_INT_STATUS          mdm_status   = MDM_INT_STATUS_NOT_OK;
    MDM_STORAGE_CLIENTS     *temp_storage;

    MDM_DECLARE_FUNCTION("MDM_HDD_InternalClientRegister");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Creation of a node for each client registering */
        mdm_status = MDM_CTRL_AllocateMemory(
                         sizeof(MDM_STORAGE_CLIENTS),
                         (void **)&temp_storage);

        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for asset_data"));
            break;
        }
        temp_storage->next = NULL;
        temp_storage->storage_clbk = storage_clblk;

        /*lint -save -e704 */
        (void)MDM_Utils_AddNode(
                 (MDM_NODE **)&f_hdd_info.storage_clients,
                 (MDM_NODE*)temp_storage);
        /*lint -restore */

        f_hdd_info.num_clients_need_power++;
        /* increas the count of hdd clients to handle the format use case with storage(like XTV) */
        f_hdd_info.no_of_hdd_clients++;

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_HDD_InternalClientDeRegister
 *****************************************************************************/
 /*!
 *  \brief    Client Deregister
 *
 *  \param    The callback param passed on MDM_HDD_InternalClientRegister.
 *
 *  \return   MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_InternalClientDeRegister(MDM_STORAGE_CLBK storage_clblk)
{
    MDM_INT_STATUS          mdm_status   = MDM_INT_STATUS_NOT_OK;
    MDM_STORAGE_CLIENTS     *temp_storage = NULL;

    MDM_DECLARE_FUNCTION("MDM_HDD_InternalClientRegister");
    MDM_LOG_FN_ENTRY();

    temp_storage = f_hdd_info.storage_clients;
    do
    {
        if(storage_clblk == temp_storage->storage_clbk)
        {
            break;
        }
        temp_storage = temp_storage->next;
    }while(NULL != temp_storage);

    if(NULL != temp_storage)
    {
        /*lint -save -e704 */
        mdm_status = MDM_Utils_RemoveNode(
                        (MDM_NODE **)&f_hdd_info.storage_clients,
                        (MDM_NODE*)temp_storage);
        /*lint -restore */

        f_hdd_info.num_clients_need_power--;
        f_hdd_info.no_of_hdd_clients--;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_HDD_ComponentRegister
 *****************************************************************************/
 /*!
 *  \brief        This function register all the XTV components that are required.
 *               for getting the notification based on  HDD activity.
 *
 * \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_ComponentRegister(void)
{
    XSTATUS             status       = X_OK;
    MDM_INT_STATUS      mdm_status   = MDM_INT_STATUS_NOT_OK;
    XINIT_COMMAND_FUNCS command_function    = {0};

    MDM_DECLARE_FUNCTION("MDM_HDD_ComponentRegister");
    MDM_LOG_FN_ENTRY();

    do
    {
        /*Registering the callback function to get the notification
         * like XINIT_MODE_LIVE_ONLY, XINIT_MODE_FULL_PVR */
        command_function.entering_mode_func = MDM_HDD_DeviceModeCallback;

        /*Registering callback to get XTV notification for device disconnection before safe removal viz. E_XSTOP_REASON_ORDERLY_DISCONNECTION*/
        command_function.stop_device_activity_func = MDM_HDD_DeviceStopCallback;

        status = XINIT_RegisterCommandFuncs((XCHAR*)MDM_CLIENT, command_function, 0, &f_hdd_info.xtv_user_handle);
        if (X_OK != status )
        {
            MDM_LOG_ERROR(("XINIT_RegisterCommandFuncs Failed - status = %d",status));
            break;
        }

        /*Devman register to get the HDD spin up and Spin down notification*/
        status = DEVICEMAN_RegisterClient ((XCHAR*)MDM_CLIENT,
                                            F_DEVICEMAN_CLIENT_NOTIFY_DEVICE((int)E_DEVICEMAN_DEVICE_DISK1),
                                            MDM_HDD_PowerStateCallback,
                                            (void*)0, &f_hdd_info.xtv_deviceman_handle);
        if (X_OK != status )
        {
            MDM_LOG_ERROR(("DEVICEMAN_RegisterClient Failed - status = %d",status));
            break;
        }

        mdm_status   = MDM_INT_STATUS_OK;
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_HDD_SetPowerModeOptions
 *****************************************************************************/
 /*!
 *  \brief          This api will be called when box is in PVR mode to manage all
 *                  power releated things like spin up/spin down.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  X_OK - Request executed successfully.
 *                  X_OK - failed to set power needed.
 *
 *****************************************************************************/
static STATUS MDM_HDD_SetPowerModeOptions(void)
{
    XSTATUS status = X_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_SetPowerModeOptions");
    MDM_LOG_FN_ENTRY();

    if(X_OK != (status = DEVICEMAN_SetClientPowerNeed(
                                                f_hdd_info.xtv_deviceman_handle,
                                                E_DEVICEMAN_DEVICE_DISK1,
                                                XTRUE)))
    {
        MDM_LOG_ERROR(("Failed spin up the device status:%d", status));
    }
    else if (X_OK != (status = DEVICEMAN_SetClientPowerSave(
                                                    f_hdd_info.xtv_deviceman_handle,
                                                    E_DEVICEMAN_DEVICE_DISK1,
                                                    XTRUE)))
    {
            MDM_LOG_ERROR(("DEVICEMAN_SetClientPowerSave Failed - status = %d",status));
    }
    else
    {
        MDM_LOG_INFO1((" power mode operation is success"));
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_DeviceStatusCallback
 *****************************************************************************/
 /*!
 *  \brief          The callback invoked form the XTV for notifying the
 *                  device status.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static XSTATUS MDM_HDD_DeviceStatusCallback(XCLIENT_ID clientID,
                               XCLIENT_notifyParams *params)

{
    XDEVMAN_ACTIVITY_TYPE          dev_activity;
    XDEVMAN_DISK_ACTIVATION_STATE  dev_state;
    MDM_STORAGE_STATE              temp_storage_state = MDM_STORAGE_STATE_UNDEF;
    MDM_STORAGE_CLIENTS *          temp_traverse;

    MDM_DECLARE_FUNCTION("MDM_HDD_DeviceStatusCallback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    clientID = clientID;

    MDM_LOG_PARAMS(("reason:0x%X",params->reason));


    switch (params->reason)
    {
        /* Other reason from XTV are neglected since disk status active
         * is considered only with PVR mode notification*/
        case E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED:
        {
            dev_state = (XDEVMAN_DISK_ACTIVATION_STATE)(params->result.unsigned_short_val[1]);

            switch (dev_state)
            {
                /* This device state is when there is a safe removal of the disk*/
                case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
                {
                     temp_storage_state = MDM_STORAGE_STATE_DISCONNECT;
                }
                break;
                default: break;
            }
        }
        break;

        case E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY:
        {
            dev_activity = (XDEVMAN_ACTIVITY_TYPE)(params->result.unsigned_short_val[1]);

            /* This device state is when there is a unsafe removal/error of the disk*/
            switch (dev_activity)
            {
                case E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED:
                case E_XDEVMAN_ACTIVITY_TYPE_DEVICE_ERROR_OCCURED:
                    temp_storage_state = MDM_STORAGE_STATE_DISCONNECT;
                    break;
                default:break;
            }
         }
         break;
         default: break;
    }
    /*notifying for each of the internal client registered.*/
    if (MDM_STORAGE_STATE_UNDEF != temp_storage_state)
    {
        MDM_LOG_INFO1(("storage state:%d",temp_storage_state));

        f_hdd_info.state = temp_storage_state;
        temp_traverse = f_hdd_info.storage_clients;

        while(temp_traverse)
        {
            temp_traverse->storage_clbk(MDM_STORAGE_TYPE_HDD,
                                        temp_storage_state,
                                        MDM_STORAGE_EVENT_UNDEF);
            temp_traverse = temp_traverse->next;
        }
    }

    return(X_OK);
}

/*****************************************************************************
 *  Function Name : MDM_HDD_DeviceModeCallback
 *****************************************************************************/
 /*!
 *  \brief          Callback function to get Entering Mode notification from XTV
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static XSTATUS MDM_HDD_DeviceModeCallback(
                                                XINIT_MODE_BITMASK  mode,
                                                XULONG              user_data)
{
    MDM_STORAGE_CLIENTS *    temp_traverse;
    XSTATUS                  status = XSTATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_DeviceModeCallback");
    MDM_LOG_FN_ENTRY();

    /*avoid pclint*/
    user_data = user_data;
    /*lint -save -e655 */
    if (mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR)
    /*lint -restore */
    {
        MDM_HDD_SetPowerModeOptions();

        MDM_LOG_INFO1(("storage state:%d",mode));
        temp_traverse = f_hdd_info.storage_clients;
        f_hdd_info.state = MDM_STORAGE_STATE_PVR;

        while(temp_traverse)
        {
            temp_traverse->storage_clbk(
                            MDM_STORAGE_TYPE_HDD,
                            MDM_STORAGE_STATE_PVR,
                            MDM_STORAGE_EVENT_UNDEF);
            temp_traverse = temp_traverse->next;
        }
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_DeviceStopCallback
 *****************************************************************************/
 /*!
 *  \brief          callback to get XTV notification for device disconnection before safe removal
 *                       viz. E_XSTOP_REASON_ORDERLY_DISCONNECTION
 *
 * \param[in]
 *  \return         Returns the status :
 *                  XSTATUS_ASYNCHRONOUS always
 *
 *****************************************************************************/
static XSTATUS MDM_HDD_DeviceStopCallback(
                                                XULONG  device_handle,
                                                XINIT_STOP_DEVICE_REASON reason,
                                                XULONG user_data)
{
    MDM_STORAGE_CLIENTS *    temp_traverse;
    XSTATUS                  status = XSTATUS_ASYNCHRONOUS;

    MDM_DECLARE_FUNCTION("MDM_HDD_DeviceStopCallback");
    MDM_LOG_FN_ENTRY();

    /*avoid pclint*/
    user_data = user_data;

    if (reason == (XINIT_STOP_DEVICE_REASON)E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION)
    {

        MDM_LOG_INFO1(("stop reason:%d",reason));
        temp_traverse = f_hdd_info.storage_clients;
        f_hdd_info.state = MDM_STORAGE_STATE_DISCONNECT;
        f_hdd_info.xtv_device_handle = device_handle;

        while(temp_traverse)
        {
            temp_traverse->storage_clbk(
                            MDM_STORAGE_TYPE_HDD,
                            MDM_STORAGE_STATE_DISCONNECT,
                            MDM_STORAGE_EVENT_UNDEF);
            temp_traverse = temp_traverse->next;
        }
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_PowerStateCallback
 *****************************************************************************/
 /*!
 *  \brief       The deviceman calbback notifying the power state and the disk suspend.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_HDD_PowerStateCallback(void * client_data,
                                             XLONG  event_data_1,
                                             XLONG  event_data_2)
{
    XNOTIFY_PAYLOAD         payload     = {0};
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;
    MDM_STORAGE_STATE       temp_storage_state = MDM_STORAGE_STATE_UNDEF;
    MDM_STORAGE_CLIENTS *   temp_traverse;
    XINIT_MODE_BITMASK      mode  = 0;
    XSTATUS                 status = XSTATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_PowerStateCallback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    client_data = client_data;

    notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);

    MDM_LOG_INFO1(("Notify type = %d",notify_type));

    if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
        /*lint -save -e704 */
        payload.result.unsigned_short_val [0] =
                (XUSHORT)DEVICEMAN_NOTIFY_POWER_STATE (event_data_1,event_data_2);
        payload.result.unsigned_short_val [1] =
                (XUSHORT)DEVICEMAN_NOTIFY_DEVICE (event_data_1, event_data_2);
        /*lint -restore */

        MDM_LOG_INFO1(("power state %d",payload.result.unsigned_short_val [0]));

        /*These events says the disk is going for a spin up or down*/
        switch (payload.result.unsigned_short_val [0])
        {
            case E_DEVICEMAN_POWER_STATE_OFF:
                temp_storage_state = MDM_STORAGE_STATE_OFF;
            break;

            case E_DEVICEMAN_POWER_STATE_ON:
               temp_storage_state = MDM_STORAGE_STATE_ON;
            break;

            case E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF:
               temp_storage_state = MDM_STORAGE_STATE_ABOUT_TO_TURN_OFF;
            break;
            default: break;
        }
    }
    else if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
    {
        /* This is given when the format is selected by user. Deviceman requests all the
         * client to stop all the disk activity. This requires acknowledgement to the devman after
         * processing the suspend request internally*/
        f_hdd_info.command_tag  = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
        temp_storage_state      = MDM_STORAGE_STATE_SUSPEND;
    }
    else if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_RELEASE_DISK)
    {

        /* This is given incase of warm reboot. Deviceman requests all the
         * client to stop all the disk activity. This requires acknowledgement to the devman after
         * processing the suspend request internally*/
        f_hdd_info.command_tag  = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
        temp_storage_state      = MDM_STORAGE_STATE_RELEASE_ACCESS;
    }

    if (MDM_STORAGE_STATE_UNDEF != temp_storage_state)
    {
        f_hdd_info.state = temp_storage_state;
        temp_traverse = f_hdd_info.storage_clients;
        MDM_LOG_INFO1(("storage state:%d",temp_storage_state));

        /*notifying for each of the internal clinet registered.*/
        while (temp_traverse)
        {
            temp_traverse->storage_clbk(MDM_STORAGE_TYPE_HDD,temp_storage_state,
                                        MDM_STORAGE_EVENT_UNDEF);
            temp_traverse = temp_traverse->next;
        }

        /* If storage media is ON and in PVR mode, then the storage state is updated as PVR */
        if(temp_storage_state == MDM_STORAGE_STATE_ON)
        {
            status = XINIT_GetCurrentMode(&mode);

            /*lint -save -e655 */
            if ((mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR) && (XSTATUS_OK == status))
            /*lint -restore */
            {
                f_hdd_info.state = MDM_STORAGE_STATE_PVR;
            }
        }
    }
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);

}

/*****************************************************************************
 *  Function Name : MDM_HDD_GetStorageState
 *****************************************************************************/
 /*!
 *  \brief          A sync call to XTV to get the present state/mode of the HDD.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_GetStorageState(void)
{
    XSTATUS                       status = XSTATUS_OK;
    MDM_INT_STATUS                mdm_status = MDM_INT_STATUS_NOT_OK;
    XINIT_MODE_BITMASK            mode;
    XUSHORT                       nConnectedDevicesNum = 0;
    XDEVMAN_LOGICAL_DEVICE_HANDLE phConnectedDevices;

    MDM_DECLARE_FUNCTION("MDM_HDD_GetStorageState");
    MDM_LOG_FN_ENTRY();

    status = XDEVMAN_GetConnectedDevices(
                    E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,
                    &phConnectedDevices,
                    &nConnectedDevicesNum);
    if ( XSTATUS_OK != status)
    {
        status = XDEVMAN_GetConnectedDevices(
                    E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
                    &phConnectedDevices,
                    &nConnectedDevicesNum);
    }

    if (XSTATUS_OK == status)
    {
        status = XINIT_GetCurrentMode(&mode);

        /*lint -save -e655 */
        if ((mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR) && (XSTATUS_OK == status))
        /*lint -restore */
        {
            f_hdd_info.state = MDM_STORAGE_STATE_PVR;
            MDM_LOG_INFO1(("PVR CAB ENABLED"));
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            mdm_status = MDM_INT_STATUS_STORAGE_INACTIVE;
            MDM_LOG_INFO1(("NO PVR CAPAB"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_AcknowledgeDiskSuspend
 *****************************************************************************/
 /*!
 *  \brief          This function calls the XTV functionn to acknowledge the suspend
 *                  event.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_AcknowledgeDiskSuspend()
{
    XSTATUS         status = XSTATUS_OK;
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_AcknowledgeDiskSuspend");
    MDM_LOG_FN_ENTRY();

    ++f_hdd_info.suspend_ack_count;

    /* wait for all internal MDM clients and then notify only once to XTV about suspend */
    if(f_hdd_info.no_of_hdd_clients == f_hdd_info.suspend_ack_count)
    {
        MDM_LOG_INFO1(("Notifying XTV for suspend. Total hdd clients:%u",
                                                    f_hdd_info.no_of_hdd_clients));

        status = DEVICEMAN_CommandStatusCallback(
                                    f_hdd_info.xtv_deviceman_handle,
                                    f_hdd_info.command_tag,
                                    (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);

        if(XSTATUS_OK != status )
        {
            MDM_LOG_ERROR(("Acknowledging the suspend call failed, status %d", status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }

        /* reset the suspent ack count */
        f_hdd_info.suspend_ack_count = 0U;
    }
    else
    {
        MDM_LOG_INFO1(("total hdd clients:%u Ack_clients:%u",
                                    f_hdd_info.no_of_hdd_clients,
                                    f_hdd_info.suspend_ack_count));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_AcknowledgeDiskStop
 *****************************************************************************/
 /*!
 *  \brief          This function calls the XTV functionn to acknowledge the Disconnect
 *                  event. (during safe removal of disk)
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_AcknowledgeDiskStop()
{
    XSTATUS         status = XSTATUS_OK;
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_AcknowledgeDiskStop");
    MDM_LOG_FN_ENTRY();

    ++f_hdd_info.stop_ack_count;

    /* wait for all internal MDM clients and then notify only once to XTV about disk stop */
    if(f_hdd_info.no_of_hdd_clients == f_hdd_info.stop_ack_count)
    {
        MDM_LOG_INFO1(("Notifying XTV for stop. Total hdd clients:%u",
                                                    f_hdd_info.no_of_hdd_clients));

        status = DEVICEMAN_CommandStatusCallback(
                                    f_hdd_info.xtv_deviceman_handle,
                                    f_hdd_info.command_tag,
                                    (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);

        XINIT_ClientStoppedDevice(f_hdd_info.xtv_user_handle, f_hdd_info.xtv_device_handle, XSTATUS_OK);
        f_hdd_info.xtv_device_handle = 0xff;

        if(XSTATUS_OK != status )
        {
            MDM_LOG_ERROR(("Acknowledging the stop call failed, status %d", status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }

        /* reset the stop ack count */
        f_hdd_info.stop_ack_count= 0U;
    }
    else
    {
        MDM_LOG_INFO1(("total hdd clients:%u Ack_clients:%u",
                                    f_hdd_info.no_of_hdd_clients,
                                    f_hdd_info.stop_ack_count));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_CreateDirectory
 *****************************************************************************/
 /*!
 *  \brief      This function CREATES the MDM Directory for the specified storage path.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_CreateDirectory(uint8_t*  directory_path)
{
    MDM_INT_STATUS         mdm_status = MDM_INT_STATUS_OK;
    STATUS                 mw_status  = OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_CreateDirectory");
    MDM_LOG_FN_ENTRY();

    mw_status = OfsCreateDirectory(directory_path);

    if (OK != mw_status) /* If directory not present also, XTV returns OK */
    {
       MDM_LOG_FATAL(("create directory status:0x%x",mw_status));
       mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_DeleteDirectory
 *****************************************************************************/
 /*!
 *  \brief           This function deletes the given MDM Directory storage path.
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_DeleteDirectory(
                                        uint8_t *directory_path,
                                        MDM_STORAGE_CLBK storage_clblk)
{
    MDM_INT_STATUS            mdm_status = MDM_INT_STATUS_OK;
    STATUS                    mw_status;
    MDM_DIR_ACTION_CLIENTS*   temp_info = NULL;
    MDM_DIR_ACTION_CLIENTS*   prev_node = NULL;
    OFSRMDirPL                payload = {{0}};
    bool                      client_inprogress = false;
    uint32_t                  temp_strlen;

    MDM_DECLARE_FUNCTION("MDM_HDD_DeleteDirectory");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("dir path %s",directory_path));
    do
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                             sizeof(MDM_DIR_ACTION_CLIENTS),
                             (void **)&temp_info);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            temp_info->next = NULL;
            temp_info->storage_clblk = storage_clblk;
            temp_info->process_status = false;

            temp_strlen = strlen((char *)directory_path)+1;

            if (MAX_DIRECTORYPATH_LEN < temp_strlen)
            {
                 MDM_LOG_ERROR(("dir path %s exceeds %d : %d",
                                directory_path,MAX_DIRECTORYPATH_LEN,temp_strlen));
                 break;
            }
            strncpy((char *)temp_info->dir_path ,(char *)directory_path,temp_strlen);

             /*lint -save -e704 */
            (void)MDM_Utils_AddNode(
                             (MDM_NODE **)&dir_info,
                             (MDM_NODE *)temp_info);
             /*lint -restore */

            /*reusing temp_info variable  for other purpose.*/
            temp_info = dir_info;

            while (NULL != temp_info )
            {
                if (temp_info->process_status == true)
                {
                    client_inprogress = true;
                    /*This would be the node which is true/ being processed*/
                    break;
                }
                /* This would pointing to previous node*/
                prev_node = temp_info;
                temp_info = temp_info->next;
            }
            if((!client_inprogress) && (prev_node))
            {
                prev_node->process_status = true;
                strncpy((char *)payload.dirPath,(char *)prev_node->dir_path,temp_strlen);

                mw_status = OfsRemoveDirectoryWithCallback(
                                                 prev_node->dir_path,
                                                 MDM_SE_DelDirClbk,
                                                 (void*)&payload);

                if (OK != mw_status) /* If directory not present also, XTV returns OK */
                {
                    MDM_LOG_FATAL(("delete directory failed status:0x%x",mw_status));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
        }
        else
        {
            MDM_LOG_FATAL(("Failed to allocate memory for async directory deletion"));
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_HDD_DirActionClbk
 *****************************************************************************/
 /*!
 *  \brief          Intimating the status to the client who have invoked dir deletion.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_DirActionClbk(SAM_STATUS status, SAMRmDirPL* payload)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    MDM_DIR_ACTION_CLIENTS* temp_info;
    uint32_t                msg_event;

    MDM_DECLARE_FUNCTION("MDM_HDD_DirActionClbk");
    MDM_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        temp_info = dir_info;
        while (NULL != temp_info )
        {
            if (temp_info->process_status == true)
            {
                /*This would be the node which is true/ being processed*/
                break;
            }
            temp_info = temp_info->next;
        }
        if ((NULL != temp_info) && (temp_info->process_status == true))
        {
            if (OK == status)
            {
                temp_info->storage_clblk(MDM_STORAGE_TYPE_HDD,
                                        MDM_STORAGE_STATE_UNDEF,
                                        MDM_STORAGE_EVENT_DELDIR_SUCCESS);
            }
            else
            {
                temp_info->storage_clblk(MDM_STORAGE_TYPE_HDD,
                                        MDM_STORAGE_STATE_UNDEF,
                                        MDM_STORAGE_EVENT_DELDIR_FAILED);
            }
             /*lint -save -e704 */
            /* Remove and free the node.*/
            (void)MDM_Utils_RemoveNode((MDM_NODE **)&dir_info, (MDM_NODE *)temp_info);
             /*lint -restore */

            /* check whether any other client is already there for deletion. Otherwise msg will be
              posted Unnecessarly */
            if(NULL != dir_info)
            {
                /* Process further clients if they are waiting for the deletion of directory
                 * This happens since SAM for a particular clientID process only one deletion at a time.*/
                msg_event = MDM_INT_EV_RESUME_DEL_DIR;

                MDM_SET_STORAGE_TYPE(msg_event, (uint32_t)MDM_STORAGE_INDEX);

                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);

                mdm_status = MDM_PostEventToMDM(msg_event, NULL, 0U);
            }
        }
    }
    else
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/*****************************************************************************
 *  Function Name : MDM_HDD_ResumeDelDir
 *****************************************************************************/
 /*!
 *  \brief          Callback function for resuming deleting the dir if any
 *                  other client have invoked the same.
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_ResumeDelDir(void)
{
    MDM_INT_STATUS            mdm_status = MDM_INT_STATUS_OK;
    MDM_DIR_ACTION_CLIENTS*   temp_info;
    STATUS                    mw_status;
    OFSRMDirPL                payload = {{0}};
    uint32_t                  temp_strlen = 0;

    MDM_DECLARE_FUNCTION("MDM_HDD_ResumeDelDir");
    MDM_LOG_FN_ENTRY();

    temp_info = dir_info;

    while (NULL != temp_info )
    {
        if (false == temp_info->process_status)
        {
            temp_strlen = strlen((char *)temp_info->dir_path)+1;

            if (MAX_DIRECTORYPATH_LEN < temp_strlen)
            {
                 MDM_LOG_ERROR(("dir path %s exceeds %d : %d",
                                    temp_info->dir_path,MAX_DIRECTORYPATH_LEN,temp_strlen));
            }

            strncpy((char *)payload.dirPath,(char *)temp_info->dir_path,temp_strlen);
            temp_info->process_status = true;

            mw_status = OfsRemoveDirectoryWithCallback(
                                    temp_info->dir_path,
                                    MDM_SE_DelDirClbk,
                                    (void*)&payload);

            if (OK != mw_status) /* If directory not present also, XTV returns OK */
            {
                MDM_LOG_FATAL(("delete directory failed status:0x%x",mw_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            break;
        }
        temp_info = temp_info->next;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_HDD_GetStorageStatus
 *****************************************************************************/
 /*!
 *  \brief          This function tells the storage state.
 *
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_HDD_GetStorageStatus(MDM_STORAGE_STATE *storage_state)
{
    MDM_INT_STATUS      mdm_status   = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_GetStrogeStatus");
    MDM_LOG_FN_ENTRY();

    *storage_state = f_hdd_info.state;

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);

}

/*****************************************************************************
 *  Function Name : MDM_HDD_RequestForSpinUpDown
 *****************************************************************************/
 /*!
 *  \brief          This function informs HDD to Spin Up/Down depending on the
 *                  spin_down flag
 *
 *
 *  \param          to_be_spinned_down - true if HDD needs to be spinned down
                                       - false if HDD needs to be spinned up
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_HDD_RequestForSpinUpDown(bool to_be_spinned_down)
{
    MDM_INT_STATUS mdm_status   = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_HDD_RequestForSpinUpDown");
    MDM_LOG_FN_ENTRY();

    /* If some client asks for Spin down, check if all other clients
     * have already asked for the same. Only when all clients do not
     * need the HDD anymore, request XTV for spin down
     */
    if(to_be_spinned_down)
    {
        f_hdd_info.num_clients_need_power--;

        if(f_hdd_info.num_clients_need_power == 0)
        {
            if(X_OK != DEVICEMAN_SetClientPowerNeed(
                                                  f_hdd_info.xtv_deviceman_handle,
                                                  E_DEVICEMAN_DEVICE_DISK1,
                                                  XFALSE))
            {
                MDM_LOG_FATAL(("Failed to spin down the device"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                MDM_LOG_INFO1(("HDD is spinned down"));
            }
        }
        else
        {
            MDM_LOG_INFO1(("Cannot spin down - Still %d clients need power",
                                    f_hdd_info.num_clients_need_power));
        }
    }
    else
    {
        /* Make sure already any client has not Spinned up the disk */
        if(f_hdd_info.num_clients_need_power == 0)
        {
            if(X_OK != DEVICEMAN_SetClientPowerNeed(
                                              f_hdd_info.xtv_deviceman_handle,
                                              E_DEVICEMAN_DEVICE_DISK1,
                                              XTRUE))
            {
                MDM_LOG_FATAL(("Failed to spin up the device"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                MDM_LOG_INFO1(("HDD is requested to be spinned up"));
                f_hdd_info.num_clients_need_power++;
            }
        }
        else
        {
            f_hdd_info.num_clients_need_power++;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

