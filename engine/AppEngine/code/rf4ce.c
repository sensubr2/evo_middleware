/******************************************************************************
*           Copyright (c) 2015       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  RF4CE Utilities                                     *
*  File Name           :  Rf4CE.c                                             *
*  Author              :  Pooja S                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with RF4CE Device                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

/* Middleware specific includes */
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apidev.h"

#include "applog.h"

/* AppEngine includes */
#include "rf4ce.h"

#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params) ENG_RF_DBG(params)
#else
#define EPGE_DBG(params)
#endif

#define INVALID_DEVICE_HANDLE       (-1)

static RF4CEDeviceStatusHandler NotifyDeviceStatusHandler ;
static STATUS HandlePairingInitiateEvent(void);
static STATUS HandlePairingKeyEvent(PL_RF_DEVICE_PAIRING_INFO* pairing_info);
static STATUS HandlePairingStatusEvent(PL_RF_DEVICE_PAIRING_STATUS* pairing_status);
static STATUS HandleUnPairingStatusEvent(PL_RF_DEVICE_UNPAIRING_STATUS* unpairing_status);
static STATUS HandleResetStatusEvent(PL_RF_RESET_STATUS *reset_status);


/* Device Pairing Information */
typedef struct _RF4CE_DEVICE_INFO
{
    USHORT device_handle;                                   /* Device handle for the RF4CE device */
    UBYTE pairing_keys[MAX_RF_DEVICE_PAIRING_KEY_LEN];      /* Pairing key information */
    USHORT pairing_status;                                  /* Pairing Status */
    USHORT unpairing_status;                                /* UnPairing Status */
    USHORT battery_level;                                   /* Battery Level Info */
}RF4CE_DEVICE_INFO;

typedef struct _Rf4CE_CONTROL_INFO
{
    USHORT reset_status;                                    /* Reset Status */
}RF4CE_CONTROL_INFO;

static RF4CE_CONTROL_INFO f_rf4ce_control_info;

static RF4CE_DEVICE_INFO f_rf4ce_device_info;

/*******************************************************************************
 *
 *  Function Name :  ENGAPIRF4CERegisterDeviceStatusNotificationHandler
 *  Description   :     Handler registered by application to listen for device status
 *
 *  Parameters    :     handler
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ENGAPIRF4CERegisterDeviceStatusNotificationHandler( _in_ RF4CEDeviceStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIRF4CERegisterDeviceStatusNotificationHandler"));
    EPGE_DBG(("ENGAPIRF4CERegisterDeviceStatusNotificationHandler: handler: %p", handler));

    NotifyDeviceStatusHandler = handler;

    EPGE_EXIT_DBG(("ENGAPIRF4CERegisterDeviceStatusNotificationHandler"));
}

/******************************************************************************
 *  Function    :    RF4CE_EventHandler
 *
 *  Description :   Handler for handling the events for RF4CE Device status
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                         _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS RF4CE_EventHandler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("RF4CE_EventHandler"));
    EPGE_DBG(("RF4CE_EventHandler:Handle event = %p, payload: %p",event, payload));

    switch(event)
    {
        case EV_RF_DEVICE_INITIATE_PAIRING:
        {
            status = HandlePairingInitiateEvent();
        }
        break;

        case EV_RF_DEVICE_PAIRING_KEY_INFO:
        {
            status = HandlePairingKeyEvent((PL_RF_DEVICE_PAIRING_INFO*)payload);
        }
        break;

        case EV_RF_DEVICE_PAIRING_STATUS:
        {
            status = HandlePairingStatusEvent((PL_RF_DEVICE_PAIRING_STATUS*)payload);
        }
        break;

        case EV_RF_DEVICE_UNPAIRING_STATUS:
        {
            status = HandleUnPairingStatusEvent((PL_RF_DEVICE_UNPAIRING_STATUS*)payload);
        }
        break;

        case EV_RF_DEVICE_BATTERY_STATUS:
        {
            status = HandleBatteryStatusEvent((PL_RF_DEVICE_BATTERY_INFO*)payload);
        }
        break;

        case EV_RF_DEVICE_RESET_STATUS:
        {
            status = HandleResetStatusEvent((PL_RF_RESET_STATUS*)payload);
        } 
        break;
        
        default:
        {
            status = ERROR;
        }
        break;
    }

    EPGE_DBG(("RF4CE_EventHandler: Return status %u", status));
    EPGE_EXIT_DBG(("RF4CE_EventHandler"));

    return status;
}

/******************************************************************************
 *  Function    :   HandlePairingInitiateEvent
 *
 *  Description :   Handling the event for Pairing Initiation
 *
 *  Parameters  :   None
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
static STATUS HandlePairingInitiateEvent(void)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HandlePairingInitiateEvent"));

    /* On every pairing initiate event, the data is resetted */
    memset(f_rf4ce_device_info.pairing_keys,'\0',MAX_RF_DEVICE_PAIRING_KEY_LEN);
    f_rf4ce_device_info.device_handle = INVALID_DEVICE_HANDLE;
    f_rf4ce_device_info.pairing_status = 0;

    if(NotifyDeviceStatusHandler != NULL)
    {
        EPGE_DBG(("HandlePairingInitiateEvent:Notify to EPG "));
        status = NotifyDeviceStatusHandler(f_rf4ce_device_info.device_handle,RF_DEVICE_PAYLOAD_EVENT_TYPE_INITIATE_PAIRING);
    }
    else
    {
        EPGE_DBG(("HandlePairingInitiateEvent:Handler is NULL "));
        status = ERROR;
    }

    EPGE_DBG(("HandlePairingInitiateEvent: Return status %u", status));
    EPGE_EXIT_DBG(("HandlePairingInitiateEvent"));

    return status;
}

/******************************************************************************
 *  Function    :   HandleResetStatusEvent
 *
 *  Description :   Handling the event for reset 
 *
 *  Parameters  :   None
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
static STATUS HandleResetStatusEvent(PL_RF_RESET_STATUS *reset_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HandleResetStatusEvent"));

    f_rf4ce_control_info.reset_status = reset_status->reset_status;

    if(NotifyDeviceStatusHandler != NULL)
    {
        EPGE_DBG(("HandleResetStatusEvent:Notify to EPG "));
        
        status = NotifyDeviceStatusHandler(INVALID_DEVICE_HANDLE,RF_DEVICE_PAYLOAD_EVENT_TYPE_RESET_STATUS);
    }
    else
    {
        EPGE_DBG(("HandleResetStatusEvent:Handler is NULL "));
        status = ERROR;
    }

    EPGE_DBG(("HandleResetStatusEvent: Return status %u", status));
    EPGE_EXIT_DBG(("HandleResetStatusEvent"));

    return status;
}

/******************************************************************************
 *  Function    :   ENGAPIRF4CEGetDevicePairingStatus
 *
 *  Description :   Retrieving the Pairing Status for the device
 *
 *  Parameters  :   _out_ RF_DEVICE_PAIRING_STATUS* pairing_status
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEGetResetStatus(_out_ RF_RESET_STATUS* reset_status)
{
    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetResetStatus"));

    *reset_status = f_rf4ce_control_info.reset_status;
    
    EPGE_DBG(("ENGAPIRF4CEGetResetStatus: reset_status %d",*reset_status));

    EPGE_EXIT_DBG(("ENGAPIRF4CEGetResetStatus"));

    return OK;
}


/******************************************************************************
 *  Function    :   HandlePairingKeyEvent
 *
 *  Description :   Handling the event for Pairing Key information
 *
 *  Parameters  :   _in_ pairing_info => Pairing key and device handle
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
static STATUS HandlePairingKeyEvent(PL_RF_DEVICE_PAIRING_INFO* pairing_info)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HandlePairingKeyEvent"));

    if(NULL != pairing_info)
    {
        EPGE_DBG(("HandlePairingKeyEvent:device_handle = %d, paylpairing_keys: %s",pairing_info->device_handle, pairing_info->pairing_keys));
        f_rf4ce_device_info.device_handle = pairing_info->device_handle;
        memcpy(f_rf4ce_device_info.pairing_keys,pairing_info->pairing_keys,MAX_RF_DEVICE_PAIRING_KEY_LEN - 1);

        if(NotifyDeviceStatusHandler != NULL)
        {
            EPGE_DBG(("HandlePairingKeyEvent:Notify to EPG "));
            status = NotifyDeviceStatusHandler(f_rf4ce_device_info.device_handle, RF_DEVICE_PAYLOAD_EVENT_TYPE_PAIRING_REQUEST);
        }
        else
        {
            EPGE_DBG(("HandlePairingKeyEvent:NULL Handler "));
            status = ERROR;
        }
    }
    else
    {
        EPGE_DBG(("HandlePairingKeyEvent: pairing info NULL"));
    }

    EPGE_DBG(("HandlePairingKeyEvent: Return status %u", status));
    EPGE_EXIT_DBG(("HandlePairingKeyEvent"));

    return status;
}

/******************************************************************************
 *  Function    :   HandlePairingStatusEvent
 *
 *  Description :   Handling the event for Pairing Status information
 *
 *  Parameters  :   _in_ pairing_status - Pairing status : Success/Failure
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
static STATUS HandlePairingStatusEvent(PL_RF_DEVICE_PAIRING_STATUS* pairing_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HandlePairingStatusEvent"));

    if(pairing_status != NULL)
    {
        EPGE_DBG(("HandlePairingStatusEvent:pairing_status = %d",*pairing_status));
        f_rf4ce_device_info.pairing_status = pairing_status->pairing_status;
        if(NotifyDeviceStatusHandler != NULL)
        {
            EPGE_DBG(("HandlePairingStatusEvent: Notify EPG status %d",pairing_status->pairing_status));
            status = NotifyDeviceStatusHandler(f_rf4ce_device_info.device_handle, RF_DEVICE_PAYLOAD_EVENT_TYPE_PAIRING_STATUS);
        }
        else
        {
            EPGE_DBG(("HandlePairingStatusEvent: NULL Handler"));
            status = ERROR;
        }
    }
    else
    {
        EPGE_DBG(("HandlePairingStatusEvent: pairing_status NULL"));
    }

    EPGE_DBG(("HandlePairingKeyEvent: Return status %u", status));
    EPGE_EXIT_DBG(("HandlePairingKeyEvent"));

    return status;
}


/******************************************************************************
 *  Function    :   HandleUnPairingStatusEvent
 *
 *  Description :   Handling the event for Pairing Status information
 *
 *  Parameters  :   _in_ pairing_status - Pairing status : Success/Failure
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
static STATUS HandleUnPairingStatusEvent(PL_RF_DEVICE_UNPAIRING_STATUS* unpairing_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HandleUnPairingStatusEvent"));

    if(unpairing_status != NULL)
    {
        EPGE_DBG(("HandleUnPairingStatusEvent:pairing_status = %d",*unpairing_status));

        f_rf4ce_device_info.unpairing_status = unpairing_status->unpairing_status;
        if(NotifyDeviceStatusHandler != NULL)
        {
            EPGE_DBG(("HandleUnPairingStatusEvent: Notify EPG status %d",unpairing_status->unpairing_status));
            status = NotifyDeviceStatusHandler(f_rf4ce_device_info.device_handle, RF_DEVICE_PAYLOAD_EVENT_TYPE_UNPAIRING_STATUS);
        }
        else
        {
            EPGE_DBG(("HandleUnPairingStatusEvent: NULL Handler"));
            status = ERROR;
        }
    }
    else
    {
        EPGE_DBG(("HandleUnPairingStatusEvent: unpairing_status NULL"));
    }

    EPGE_DBG(("HandleUnPairingStatusEvent: Return status %u", status));
    EPGE_EXIT_DBG(("HandleUnPairingStatusEvent"));

    return status;
}

/******************************************************************************
 *  Function    :   HandleBatteryStatusEvent
 *
 *  Description :   Handling the event for Battery Status information
 *
 *  Parameters  :   _in_ pairing_status - Pairing status : Success/Failure
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS HandleBatteryStatusEvent(PL_RF_DEVICE_BATTERY_INFO* battery_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HandleBatteryStatusEvent"));

    if(battery_status != NULL)
    {
        f_rf4ce_device_info.device_handle = battery_status->device_handle;
        f_rf4ce_device_info.battery_level = battery_status->battery_level;
        if(NotifyDeviceStatusHandler != NULL)
        {
            EPGE_DBG(("HandleBatteryStatusEvent: Notify EPG RF_DEVICE_PAYLOAD_EVENT_TYPE_BATTERY_STATUS %d",battery_status->battery_level));
            status = NotifyDeviceStatusHandler( battery_status->device_handle, RF_DEVICE_PAYLOAD_EVENT_TYPE_BATTERY_STATUS);
        }
        else
        {
            EPGE_DBG(("HandleBatteryStatusEvent: NULL Handler"));
            status = ERROR;
        }
    }
    else
    {
        EPGE_DBG(("HandleBatteryStatusEvent: battery_status NULL"));
    }

    EPGE_DBG(("HandleBatteryStatusEvent: Return status %u", status));
    EPGE_EXIT_DBG(("HandleBatteryStatusEvent"));

    return status;
}
/******************************************************************************
 *  Function    :   ENGAPIRF4CEGetDevicePairingKeys
 *
 *  Description :   Retrieving the Pairing keys for the device
 *
 *  Parameters  :   _in_ USHORT device_handle
 *                  _out_ UBYTE* pairing_keys
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEGetDevicePairingKeys( _in_ USHORT device_handle, _out_ UBYTE* pairing_keys)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetDevicePairingKeys"));

    EPGE_DBG(("ENGAPIRF4CEGetDevicePairingKeys: device_handle %d",device_handle));

    memset(pairing_keys,'\0',MAX_RF_DEVICE_PAIRING_KEY_LEN);
    if(device_handle == f_rf4ce_device_info.device_handle)
    {
        memcpy(pairing_keys,f_rf4ce_device_info.pairing_keys,MAX_RF_DEVICE_PAIRING_KEY_LEN-1);
        EPGE_DBG(("ENGAPIRF4CEGetDevicePairingKeys: pairing_keys %s",pairing_keys));
    }
    else
    {
        EPGE_DBG(("HandlePairingStatusEvent: Mismatch in handle %d input handle %d",
                            f_rf4ce_device_info.device_handle,device_handle));
        status = ERROR;
    }

    EPGE_DBG(("ENGAPIRF4CEGetDevicePairingKeys: Return status %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetDevicePairingKeys"));

    return status;
}

/******************************************************************************
 *  Function    :   ENGAPIRF4CEGetDevicePairingStatus
 *
 *  Description :   Retrieving the Pairing Status for the device
 *
 *  Parameters  :   _in_ USHORT device_handle
 *                        _out_ RF_DEVICE_PAIRING_STATUS* pairing_status
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEGetDevicePairingStatus( _in_ USHORT device_handle, _out_ RF_DEVICE_PAIRING_STATUS* pairing_status)
{
    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetDevicePairingStatus"));
    EPGE_DBG(("ENGAPIRF4CEGetDevicePairingStatusv: device_handle %d",device_handle));

    *pairing_status = f_rf4ce_device_info.pairing_status;
    EPGE_DBG(("ENGAPIRF4CEGetDevicePairingStatus: pairing_status %d",*pairing_status));
    if ( *pairing_status != RF_DEVICE_PAIRING_STATUS_PENDING )
    {
        memset(f_rf4ce_device_info.pairing_keys,'\0',MAX_RF_DEVICE_PAIRING_KEY_LEN);
        f_rf4ce_device_info.device_handle = INVALID_DEVICE_HANDLE;
        f_rf4ce_device_info.pairing_status = 0;
    }
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetDevicePairingStatus"));

    return OK;
}

/******************************************************************************
 *  Function    :   ENGAPIRF4CEGetDeviceBatteryStatus
 *
 *  Description :   Retrieving the Battery Status for the device
 *
 *  Parameters  :   _in_ USHORT device_handle
 *                        _out_ USHORT* battery_status
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEGetDeviceBatteryStatus( _in_ USHORT device_handle, _out_ USHORT* battery_status)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetDeviceBatteryStatus"));
    EPGE_DBG(("ENGAPIRF4CEGetDeviceBatteryStatus: device_handle %d",device_handle));

    if(device_handle == f_rf4ce_device_info.device_handle)
    {
        *battery_status = f_rf4ce_device_info.battery_level;
        EPGE_DBG(("ENGAPIRF4CEGetDeviceBatteryStatus: battery_status %d",*battery_status));
    }
    else
    {
        EPGE_DBG(("ENGAPIRF4CEGetDeviceBatteryStatus: Mismatch in handle %d input handle %d",
                            f_rf4ce_device_info.device_handle,device_handle));
        status = ERROR;
    }

    EPGE_DBG(("ENGAPIRF4CEGetDeviceBatteryStatus: Return status %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetDeviceBatteryStatus"));

    return status;
}
/******************************************************************************
 *  Function    :   ENGAPIRF4CEDeviceStartScan
 *
 *  Description :   Initiates the scann process for the device
 *
 *  Parameters  :   _in_ USHORT profile_type
 *                         _in_ RF_DEVICE_PAIRING_STATUS* scan_timeout
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEDeviceStartScan( _in_ USHORT profile_type, _in_ USHORT scan_timeout)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEDeviceStartScan"));
    EPGE_DBG(("ENGAPIRF4CEDeviceStartScan: profile_type %d scan_timeout %d",profile_type,scan_timeout));

    status =  APIRf4cePerformScan(profile_type, scan_timeout);

    EPGE_DBG(("ENGAPIRF4CEDeviceStartScan: Return status %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEDeviceStartScan"));

    return status;
}

/******************************************************************************
 *  Function    :   ENGAPIRF4CESetDevicePairingStatus
 *
 *  Description :   Setting the Pairing Status for the device
 *
 *  Parameters  :   _in_ USHORT device_handle
 *                  _in_ RF_DEVICE_PAIRING_STATUS pairing_status
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CESetDevicePairingStatus(  _in_ USHORT profile_type,_in_ RF_DEVICE_PAIRING_STATUS pairing_status)
{
    STATUS status = OK;
    USHORT rfRemote_handle;

    EPGE_ENTRY_DBG(("ENGAPIRF4CESetDevicePairingStatus"));
    EPGE_DBG(("ENGAPIRF4CESetDevicePairingStatusv: profile_type %d",profile_type));

    status =  APIRf4ceGetActiveHandle(profile_type,&rfRemote_handle);
    if(status == OK)
    {
        status = APIRf4ceSetPairingStatus(rfRemote_handle, pairing_status);
        if(status == OK)
        {
            memset(f_rf4ce_device_info.pairing_keys,'\0',MAX_RF_DEVICE_PAIRING_KEY_LEN);
            f_rf4ce_device_info.device_handle = INVALID_DEVICE_HANDLE;
            f_rf4ce_device_info.pairing_status = 0;
        }
    }

    EPGE_DBG(("ENGAPIRF4CESetDevicePairingStatus: Return status %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CESetDevicePairingStatus"));

    return status;

}
/******************************************************************************
 *  Function    :   ENGAPIRF4CEActiveDeviceGetBatteryLevel
 *
 *  Description :   Gets the current active RF Remote Handle and then
 *                  gets the battery level in percentage for the same.
 *
 *  Parameters  :   _in_  USHORT profile_type
 *                  _out_ USHORT* battery_level
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEActiveDeviceGetBatteryLevel( _in_ USHORT profile_type, _out_ USHORT* battery_level)
{
    STATUS status = NOT_OK;
    USHORT rfRemote_handle;
    EPGE_ENTRY_DBG(("ENGAPIRF4CEActiveDeviceGetBatteryLevel"));
    EPGE_DBG(("ENGAPIRF4CEActiveDeviceGetBatteryLevel: profile_type %d ",profile_type));

    status =  APIRf4ceGetActiveHandle(profile_type,&rfRemote_handle);
    if(status == OK)
    {
        status = APIRf4ceGetBatteryLevel(rfRemote_handle,battery_level);
        if(status == OK)
            f_rf4ce_device_info.battery_level = battery_level;
    }

    EPGE_DBG(("ENGAPIRF4CEActiveDeviceGetBatteryLevel: Return status %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEActiveDeviceGetBatteryLevel"));

    return status;
}


/******************************************************************************
 *  Function    :   ENGAPIRF4CEGetDeviceUnPairingStatus
 *
 *  Description :   Retrieving the Pairing Status for the device
 *
 *  Parameters  :   _in_ USHORT device_handle
 *                        _out_ RF_DEVICE_UNPAIRING_STATUS* unpairing_status
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPIRF4CEGetDeviceUnPairingStatus( _in_ USHORT device_handle,
                        _out_ RF_DEVICE_UNPAIRING_STATUS* unpairing_status)
{
    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetDeviceUnPairingStatus"));
    EPGE_DBG(("ENGAPIRF4CEGetDeviceUnPairingStatus: device_handle %d",device_handle));

    *unpairing_status = f_rf4ce_device_info.unpairing_status;
    EPGE_DBG(("ENGAPIRF4CEGetDeviceUnPairingStatus: unpairing_status %d",*unpairing_status));

    EPGE_EXIT_DBG(("ENGAPIRF4CEGetDeviceUnPairingStatus"));

    return OK;
}

USHORT ENGAPIRF4CEGetNumPairedDevice(void)
{
    USHORT num_remote = 0;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetNumPairedDevice"));

    (void)APIRf4ceGetNumPairedDevice(&num_remote);

    EPGE_DBG(("ENGAPIRF4CEGetNumPairedDevice: num_remote %u", num_remote));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetNumPairedDevice"));

    return num_remote;
}

STATUS ENGAPIRF4CEGetPairedDeviceList(RF4CE_DEVICE *rf_device, USHORT *num_device)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetPairedDeviceList"));

    status = APIRf4ceGetPairedDeviceList(rf_device, num_device);

    EPGE_DBG(("ENGAPIRF4CEGetPairedDeviceList: status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetPairedDeviceList"));

    return status;
}

STATUS ENGAPIRF4CEUnPairDevice(RF4CE_DEVICE *rf_device)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEUnPairDevice"));

    status = APIRf4ceUnPairDevice(rf_device);

    EPGE_DBG(("ENGAPIRF4CEUnPairDevice: status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEUnPairDevice"));

    return status;
}

STATUS ENGAPIRF4CEGetNetworkInfo(RF4CE_CONTROL_NETWORK_INFO *nwInfo)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetNetworkInfo"));

    status = APIRf4ceGetNetworkInfo(nwInfo);

    EPGE_DBG(("ENGAPIRF4CEGetNetworkInfo: status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetNetworkInfo"));

    return status;
}

STATUS ENGAPIRF4CEGetAgilityInfo(RF4CE_CONTROL_AGILITY *agility_info)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetAgilityInfo"));

    status = APIRf4ceGetAgilityInfo(agility_info);

    EPGE_DBG(("ENGAPIRF4CEGetAgilityInfo: status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetAgilityInfo"));

    return status;
}

STATUS ENGAPIRF4CEGetDeviceDiagnostics(RF4CE_DEVICE *rf_device,RF4CE_DEVICE_DIAG_INFO *diag_info)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEGetDeviceDiagnostics"));

    status = APIRf4ceGetDiagnosticsInfo(rf_device, diag_info);

    EPGE_DBG(("ENGAPIRF4CEGetDeviceDiagnostics: status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEGetDeviceDiagnostics"));

    return status;
}

STATUS ENGAPIRF4CEResetControlDevice(BOOLEAN factory_reset)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRF4CEResetControlDevice"));

    f_rf4ce_control_info.reset_status = RF_RESET_FAILED;

    status = APIRf4ceResetControlDevice(factory_reset);

    EPGE_DBG(("ENGAPIRF4CEResetControlDevice: status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIRF4CEResetControlDevice"));

    return status;
}


