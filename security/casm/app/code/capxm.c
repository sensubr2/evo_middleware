/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CASM interface for Proximitycheck Module
*  File Name           :  Capxm.c
*  Author              :  Sreenath R
*  Originated          :  24 September 2013
*
*  Description         :  Interface to deal with PXM and VGDRM modules of Verifier
*
******************************************************************************/

/* General includes */
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apierror.h"
#include "apixdbg.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"

#include "vgc_drm.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* PXM includes */
#include "pxm.h"

/* Internal includes */
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#include "cautil.h"
#include "capxm.h"
#include "ca_core.h"
#include "casm_ev.h"

#include "coredbg.h"
#include "caoshndl.h"

/**************
 *  Defines         *
 **************/

#define DESCRIPTOR_HEADER_SIZE         (2)
#define PROXIMITY_DESC_TAG_SIZE        (7)
#define PROXIMITY_DESCRIPTOR_SIZE      (DESCRIPTOR_HEADER_SIZE + PROXIMITY_DESC_TAG_SIZE)
#define DEVICE_NAME_DESC_SIZE          (DESCRIPTOR_HEADER_SIZE + VGDRM_DEVICE_ID_LENGTH)

/* Max size corresponding to PEER_DEVICE_DIAGNOSTICS_INFO structure. */
#define MAX_PEER_DEVICE_DIAGNOSTICS_INFO_SIZE        (4 + 4 + 2 + 1 + VGDRM_DEVICE_ID_LENGTH + MAX_EXTRA_INFO_DATA_LENGTH)

/* Max size corresponding to PROXIMITY_DIAGNOSTICS_DATA.device_info structure member. */
#define MAX_PEER_DEVICE_DIAGNOSTICS_INFO_LIST_SIZE   (MAX_PEER_DEVICE_DIAGNOSTICS_INFO_SIZE * MAX_NUM_HOUSEHOLD_DEVICES)

/* Max size corresponding to PROXIMITY_DIAGNOSTICS_DATA structure. */
#define MAX_PXM_DIAGNOSTICS_BUFFER_SIZE              (1 + 1 + MAX_PEER_DEVICE_DIAGNOSTICS_INFO_LIST_SIZE)

#define ALLOCATE_AND_LOCK(size, tag, ptr, type, func)                    \
        {                                                                    \
            tag = CORE_MAlloc(size);                                         \
            if (NULL == tag)                                                 \
            {                                                                \
                PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, func,     \
                         "CORE_MAlloc() Failed!!!"));                        \
                break;                                                       \
            }                                                                \
            ptr = (type *)CORE_MLock((const HANDLE) tag);                    \
            if (NULL == ptr)                                                 \
            {                                                                \
                PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, func,     \
                         "CORE_MLock() Failed!!!"));                         \
                CORE_MFree((const HANDLE)tag);                               \
                tag = NULL;                                                  \
                break;                                                       \
            }                                                                \
        }

#define UNLOCK_AND_FREE(tag)                    \
        CORE_MUnlock((const HANDLE)tag);        \
        CORE_MFree((const HANDLE)tag);          \
        tag = NULL;

/**************
 *  enums   *
 **************/
typedef enum event_type
{
    EVENT_TYPE_NONE = 0,
    EVENT_TYPE_DISCOVERY_OBSERVER = 1,
    EVENT_TYPE_DEVICE_NOTIFICATION = 2,
    EVENT_TYPE_LAST = 0xFF
} EVENT_TYPE;

/**************
 *  structs   *
 **************/
/*! \brief   Properties of the discovered device */
typedef struct ca_device_notification
{
    NAV_OPERATION_HANDLE discovery_session_handle;
    NAV_ULONG device_number;
    NAV_DEVICE_NOTIFY_TYPE ntfy_type;
} CA_DEVICE_NOTIFICATION;

typedef struct ca_discovery_observer
{
    NAV_OPERATION_HANDLE discovery_session_handle;
    NAV_DEVICE_MONITORED device_type_monitored;
    NAV_DISC_SESSION_STATUS disc_session_status;
} CA_DISCOVERY_OBSERVER;

typedef struct ca_pl_generic_drm_event
{
    SAC_SESSION_HANDLE session_handle;
    VGDRM_CLIENT_SAC_STATUS sac_status;
} CA_PL_GENERIC_DRM_EVENT;

typedef struct ca_pl_generic_nav_event
{
    EVENT_TYPE event_type;
    union
    {
        CA_DISCOVERY_OBSERVER    discovery_observer_params;
        CA_DEVICE_NOTIFICATION   discovery_status_info;
    }pl_data;
} CA_PL_GENERIC_NAV_EVENT;

typedef struct device_session_data
{
    UBYTE drm_device_id[VGDRM_DEVICE_ID_LENGTH];
    UBYTE device_id_len;
    SAC_SESSION_HANDLE session_handle;
    ULONG dev_number;
    BOOLEAN used;
} DEVICE_SESSION_DATA;

/*************************** Static Data **************************************/
static BOOLEAN f_is_initialized = FALSE;
static ULONG f_pxm_client_id = 0;
static NAV_OPERATION_HANDLE f_discovery_session_handle = NAV_INVALID_HANDLE;
/* base/head of the drm-sac4-session-object list */
static DEVICE_SESSION_DATA f_sac_session_data[MAX_NUM_HOUSEHOLD_DEVICES] = {{0},0};

/**************************** Static Functions Declaration *********************/
static NAV_API_STATUS DeviceDiscoveryObserverClbk(
                                    NAV_OPERATION_HANDLE discovery_session_handle,
                                    NAV_DEVICE_MONITORED device_type_monitored,
                                    NAV_DISC_SESSION_STATUS disc_session_status);

static NAV_API_STATUS NotifyDeviceDiscoveryStatusClbk(
                                NAV_OPERATION_HANDLE discovery_session_handle,
                                NAV_ULONG device_number,
                                NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                NAV_API_TYPE api_type,
                                NAV_USHORT upnp_error_code);

static void GenericNotificationClbk(unsigned int notification_type, unsigned char *payload,
                                unsigned long payload_length);


static void ReportProximityTestStatus(ULONG status_flag, UBYTE *drm_device_id, UBYTE device_id_len,
    PROXIMITY_CHECK_INFO *proximity_info);

static void ProcessProximityRetestDevice(UBYTE *payload, ULONG payload_length);

static void ProcessProximityActivityStatus(UBYTE *payload, ULONG payload_length);

static void PerformProximityCheck(UBYTE *drm_device_id, UBYTE device_id_len);

static void PerformProximityCheckForAllDevices(void);

static void ProcessDRMSessionNotification(CA_PL_GENERIC_DRM_EVENT *payload);

static void ProcessDeviceNotification(CA_DEVICE_NOTIFICATION *payload);

static void ProcessDeviceUpdatedNotification(CA_DEVICE_NOTIFICATION *payload);

static void ProcessDeviceRemovedNotification(CA_DEVICE_NOTIFICATION *payload);

static void ProcessDeviceAddedNotification(CA_DEVICE_NOTIFICATION *payload);

static void ProcessDeviceRetrieveListNotification(CA_DEVICE_NOTIFICATION *payload);

static void ProcessDiscoveryObserverNotification(CA_DISCOVERY_OBSERVER *discovery_param);

static STATUS CreateSACSession(NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
    DEVICE_SESSION_DATA *session_object);

static STATUS DestroySACSession(DEVICE_SESSION_DATA *session_data);

static BOOLEAN AddSessionDataToList(DEVICE_SESSION_DATA *new_session_object);

static void ResetSessionData(DEVICE_SESSION_DATA *new_session_object);

static void FillSessionData(DEVICE_SESSION_DATA *session_data,
            NAV_PARTIAL_DEVICE_INFO *partial_dev_info, SAC_SESSION_HANDLE session_handle);

static void DRMSessionStatusClbk(SAC_SESSION_HANDLE session_handle,
                        VGDRM_CLIENT_SAC_STATUS sac_status);

static DEVICE_SESSION_DATA* GetSessionNodeFromSessionHandle(SAC_SESSION_HANDLE session_handle);

static DEVICE_SESSION_DATA* GetSessionNodeFromDRMDeviceId(UBYTE *drm_device_id, 
    UBYTE device_id_len);

static DEVICE_SESSION_DATA* GetSessionNodeFromDeviceNumber(ULONG dev_number);

static NAV_API_STATUS SessionPropertyClbk(NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested);

static NAV_API_STATUS GetDevicePartialInfo(NAV_OPERATION_HANDLE disc_session_handle,
    NAV_ULONG device_number, NAV_PARTIAL_DEVICE_INFO* partial_dev_info);

static void ExtractDiagnosticsData(UBYTE *diag_data, ULONG *num_of_bytes, 
    PROXIMITY_DIAGNOSTICS_DATA *diagnostics_data);

static void ExtractGroupDescriptor(UBYTE *diag_data, ULONG group_desc_len, 
    PEER_DEVICE_DIAGNOSTICS_INFO *peer_diagnostics_data);

static void FormDescriptor(UBYTE tag, UBYTE length,
    unsigned char *out_data, UBYTE *in_data, ULONG *bytes_processed);

static void FormDeviceListDescriptor(unsigned char *ptr, VGDRM_DEVICE_ID *device_id_list,
    ULONG *bytes_processed, ULONG device_list_len);

static void UpdateDeviceListWithPXM(void);

static void PrintDescriptorData(UBYTE *desc_data, ULONG desc_list_length);

static UBYTE ConvertPXMTestStatusFromSAC4SessionStatus(ULONG status_flag);

static PROXIMITY_TEST_STATUS MapPXMTestStatusToCASMTestStatus(UBYTE pxm_test_status);

/**************************** Global Function Declaration ********************/
/******************************************************************************
 *
 *  Function Name : CAPXM_Init
 *  Description   : This function is called to initialize PXM module.
 *                  CAPXM registers with PXM as a client.
 *                  CAPXM registers with Navigator as an observer.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
GCA_STATUS CAPXM_Init(void)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    GCA_STATUS gca_status = GCA_ACTION_FAILED;

    if (!f_is_initialized)
    {
        f_pxm_client_id = PXM_RegisterClientNotify(f_pxm_client_id, PXM_GENERIC_NOTIFICATION_TYPE,
                                            GenericNotificationClbk);
        if (0 != f_pxm_client_id)
        {
            /*Register as an observer for discovery session status change and device status change*/
            nav_status = NAVIGATOR_API_DeviceDiscoverySetObserver(
                                                    DeviceDiscoveryObserverClbk,
                                                    PARAMBAG_INVALID_HANDLE);
            if (NAV_STATUS_ASYNC != nav_status)
            {
                PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CAPXM_Init",
                       "NAVIGATOR_API_DeviceDiscoverySetObserver() failed!!! status=%u", nav_status));
            }
            else
            {
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_Init",
                       "NAVIGATOR_API_DeviceDiscoverySetObserver() Success"));
                f_is_initialized = TRUE;
                gca_status = GCA_OK;
            }
        }
        else
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CAPXM_Init",
                   "PXM_RegisterClientNotify() failed!!!"));
        }
    }
    else
    {
        PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_Init",
                       "Already Initialized"));
        gca_status = GCA_OK;
    }

    return gca_status;
}

/******************************************************************************
 *
 *  Function Name : CAPXM_ProcessActivationStatusUpdate
 *  Description   : This function is called when Activation object status is ACTIVATED.
 *                  This function will update the peer device list with PXM.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CAPXM_ProcessActivationStatusUpdate()
{
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ProcessActivationStatusUpdate",
           "Entry"));

    UpdateDeviceListWithPXM();

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ProcessActivationStatusUpdate",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : CAPXM_ActionHandlePXMRequest
 *  Description   : This function handles the PXM requests to control the state
 *                  of Proximity feature Or to retest the deices.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CAPXM_ActionHandlePXMRequest(ULONG event_type, void *payload, ULONG payload_length)
{
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandlePXMRequest",
           "Entry"));

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandlePXMRequest",
           "Event Type: [0x%x] payload: [%x] payload_length: [%u]",
           event_type, payload, payload_length));
    switch (event_type)
    {
    case CA_EV_PXM_ACTIVITY_STATUS_EVENT:
        ProcessProximityActivityStatus((UBYTE *)payload, payload_length);
        break;
    case CA_EV_PXM_DEVICE_RETEST_EVENT:
        ProcessProximityRetestDevice((UBYTE *)payload, payload_length);
        break;
    default:
        break;
    }
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandlePXMRequest",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : CAPXM_ActionHandleNAVEvent
 *  Description   : This function handles the NAV events related to discovery observer
 *                  or UPnP device notification i.e. device addition or removal or
 *                  update etc.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CAPXM_ActionHandleNAVEvent(void *payload)
{
    CA_PL_GENERIC_NAV_EVENT *pld = (CA_PL_GENERIC_NAV_EVENT *)payload;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandleNAVEvent",
           "Entry"));
    switch (pld->event_type)
    {
    case EVENT_TYPE_DISCOVERY_OBSERVER:
        ProcessDiscoveryObserverNotification(&pld->pl_data.discovery_observer_params);
        break;
    case EVENT_TYPE_DEVICE_NOTIFICATION:
        ProcessDeviceNotification(&(pld->pl_data.discovery_status_info));
        break;
    default:
        break;
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandleNAVEvent",
           "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : CAPXM_ActionHandleDRMEvent
 *  Description   : This function handles the DRM session notifications for session
 *                  creation or proximity operation.
 *
 *  Parameters    : [IN]: payload
 *  Changes       :
 *  Return        : void
 *
 ******************************************************************************/
void CAPXM_ActionHandleDRMEvent(void *payload)
{
    CA_PL_GENERIC_DRM_EVENT *pld = (CA_PL_GENERIC_DRM_EVENT *)payload;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandleDRMEvent",
           "Entry"));

    ProcessDRMSessionNotification(pld);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_ActionHandleDRMEvent",
           "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : CAPXM_GetProximityDiagnosticData
 *  Description   : Retrieves Proximity result data for the diagnostic screen.
 *                  Data returned by this routine is displayed as diagnostic
 *                  information for use by technical personnel.
 *
 *  Parameters    : *diag_data     Pointer where diagnostics data will be filled.
 *  Changes       :
 *  Return     :    GCA_OK: Success.
 *              GCA_INVALID_PARAMETERS: If invalid input parameters are provided.
 *              GCA_ACTION_FAILED: Failed to get the info.
 *              GCA_NOT_SUPPORTED: If feature not supported.
 *
 ******************************************************************************/
GCA_STATUS CAPXM_GetProximityDiagnosticData(void* diag_data)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    ULONG num_of_bytes = 0;
    UBYTE pxm_diag_data[MAX_PXM_DIAGNOSTICS_BUFFER_SIZE] = {0};

    do 
    {
        if (NULL == diag_data)
        {
            PXM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CAPXM_GetProximityDiagnosticData",
               "Invalid input paramters !!!!"));
            status = GCA_INVALID_PARAMETERS;
            break;
        }

        if (PXM_STATUS_OK ==
                PXM_GetDiagnosticString((unsigned char *)&pxm_diag_data, 
                    MAX_PXM_DIAGNOSTICS_BUFFER_SIZE, &num_of_bytes))
        {
            PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_GetProximityDiagnosticData",
               "PXM_GetDiagnosticString() number of bytes copied: [%d]", num_of_bytes));

            if (num_of_bytes > 0)
            {
                ExtractDiagnosticsData(pxm_diag_data, &num_of_bytes, 
                    (PROXIMITY_DIAGNOSTICS_DATA *)diag_data);
                status = GCA_OK;
            }
        }
    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAPXM_GetProximityDiagnosticData",
       "Return status: [0x%x]", status));

    return status;
}

/***************************STATIC FUNCTIONS***********************************/

/*******************************************************************************
 *
 *  Function Name : MapPXMTestStatusToCASMTestStatus
 *  Description   : This function converts the PXM test status to CASM test status.
 *
 *  Parameters    : [IN]: pxm_test_status
 *  Changes       :
 *  Returns       : PROXIMITY_TEST_STATUS
 *
 ******************************************************************************/
static PROXIMITY_TEST_STATUS MapPXMTestStatusToCASMTestStatus(UBYTE pxm_test_status)
{
    PROXIMITY_TEST_STATUS casm_proximity_test_status = PROXIMITY_TEST_STATUS_FAIL;

    switch (pxm_test_status)
    {
        case PXM_STATUS_OK:
            casm_proximity_test_status = PROXIMITY_TEST_STATUS_OK;
            break;

        case PXM_STATUS_BAD_TIMING:
            casm_proximity_test_status = PROXIMITY_TEST_STATUS_BAD_TIMING;
            break;

        case PXM_STATUS_FAIL:
        default:
            casm_proximity_test_status = PROXIMITY_TEST_STATUS_FAIL;
            break;
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MapPXMTestStatusToCASMTestStatus",
        "pxm_test_status: [%d] casm_proximity_test_status: [%d]", 
            pxm_test_status, casm_proximity_test_status));
    return casm_proximity_test_status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractGroupDescriptor
 *  Description   : This function extracts the Group descriptor.
 *
 *  Parameters    : [IN]: diag_data
 *                  [IN]: group_desc_len
 *                  [OUT]: peer_diagnostics_data
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ExtractGroupDescriptor(UBYTE *diag_data, ULONG group_desc_len, 
    PEER_DEVICE_DIAGNOSTICS_INFO *peer_diagnostics_data)
{
    ULONG bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;
    UBYTE extra_info_len = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor","Entry-->")) ;
    PrintDescriptorData(diag_data, group_desc_len);

    do
    {
        ExtractDescHeader(diag_data, (unsigned int *)&bytes_processed, &desc_tag, &desc_len);
        PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
            "desc_tag: [%x] desc_len: [%d] bytes_processed: [%d]", desc_tag, 
            desc_len, bytes_processed));

        switch (desc_tag)
        {
            case PXM_DEVICE_NAME_DESC_TAG:
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
                    "case PXM_DEVICE_NAME_DESC_TAG"));
                
                if (0 != desc_len)
                {
                    /* Convert the device id recieved from PXM to ASCII. */
                    CA_ConvertHexToAscii(peer_diagnostics_data->device_id, &diag_data[bytes_processed],
                        desc_len);

                    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
                        "device_id: [%s]", peer_diagnostics_data->device_id));
                }
                break;

            case PXM_DEVICE_TIMING_DESC_TAG:
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
                    "case PXM_DEVICE_TIMING_DESC_TAG"));
                
                peer_diagnostics_data->last_reported_proximity_status = 
                    MapPXMTestStatusToCASMTestStatus(diag_data[bytes_processed]);
                peer_diagnostics_data->last_rtt = 
                    GetUShortFromBigEndienDesc(&diag_data[bytes_processed + 1]);
                peer_diagnostics_data->last_test_time = 
                    GetULongFromBigEndienDesc(&diag_data[bytes_processed + 3]);
                peer_diagnostics_data->last_successful_test_time = 
                    GetULongFromBigEndienDesc(&diag_data[bytes_processed + 7]);

                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
                    "last_reported_proximity_status: [%u] last_rtt: [%u] last_test_time: [%u] last_successful_test_time: [%u]",
                    peer_diagnostics_data->last_reported_proximity_status, 
                    peer_diagnostics_data->last_rtt,
                    peer_diagnostics_data->last_test_time,
                    peer_diagnostics_data->last_successful_test_time));
                break;

            case PXM_FREE_TEXT_DESC_TAG:
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
                    "case PXM_FREE_TEXT_DESC_TAG"));
                
                if (0 != desc_len)
                {
                    extra_info_len = (desc_len > MAX_EXTRA_INFO_DATA_LENGTH) ? MAX_EXTRA_INFO_DATA_LENGTH : desc_len;
                    memcpy(&peer_diagnostics_data->extra_info, &diag_data[bytes_processed], extra_info_len);

                    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor",
                        "extra_info: [%s]", peer_diagnostics_data->extra_info));
                }
                break;

            default:
                PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ExtractGroupDescriptor",
                    "Unknown descriptor tag: [0x%X]", desc_tag));
                break;
        }
        bytes_processed += desc_len;
    } while(bytes_processed < group_desc_len);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGroupDescriptor","<--Exit")) ;
}

/*******************************************************************************
 *
 *  Function Name : ExtractDiagnosticsData
 *  Description   : This function extracts the Proximity Diagnostics data.
 *
 *  Parameters    : [IN]: diag_data
 *                  [IN]: num_of_bytes
 *                  [OUT]: diagnostics_data
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ExtractDiagnosticsData(UBYTE *diag_data, ULONG *num_of_bytes, 
    PROXIMITY_DIAGNOSTICS_DATA *diagnostics_data)
{
    ULONG bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;
    UBYTE device_count = 0;
    
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData","Entry-->")) ;

    PrintDescriptorData(diag_data, *num_of_bytes);
    
    do
    {
        ExtractDescHeader(diag_data, (unsigned int *)&bytes_processed, &desc_tag, &desc_len);
        PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData",
            "desc_tag: [%x] desc_len: [%d] bytes_processed: [%d]", desc_tag, 
            desc_len, bytes_processed));
    
        switch (desc_tag)
        {
            case PXM_GENERAL_STATUS_DESC_TAG:
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData",
                    "case PXM_GENERAL_STATUS_DESC_TAG"));
                PrintDescriptorData(&diag_data[bytes_processed], desc_len);
                
                diagnostics_data->proximity_state = (diag_data[bytes_processed] == 0) ?
                        PROXIMITY_STATE_DISABLED : PROXIMITY_STATE_ENABLED;
                diagnostics_data->num_of_devices = diag_data[bytes_processed + 1];

                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData",
                    "Number of devices: [%d]", diagnostics_data->num_of_devices));
                break;

            case PXM_DIAG_GROUP_DESC_TAG:
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData",
                    "case PXM_DIAG_GROUP_DESC_TAG"));
                if (device_count < MAX_NUM_HOUSEHOLD_DEVICES)
                {
                    if (0 != desc_len)
                    {
                        ExtractGroupDescriptor(&diag_data[bytes_processed], desc_len, 
                            &diagnostics_data->device_info[device_count]);
                        device_count++;
                    }
                    else
                    {
                        PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ExtractDiagnosticsData",
                            "descriptor length ZERO and hence ignoring this descriptor."));
                    }
                }
                else
                {
                    PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ExtractDiagnosticsData",
                        "crossed the threshold number of devices and hence ignoring this descriptor."
                        " Threshold: %d", MAX_NUM_HOUSEHOLD_DEVICES));
                }
                break;

            default:
                PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ExtractDiagnosticsData",
                    "Unknown descriptor tag: [0x%X]", desc_tag));
                break;
        }
        bytes_processed += desc_len;
    } while(bytes_processed < *num_of_bytes);

    /* Overwrite the num of device info based on how much got copied. */
    diagnostics_data->num_of_devices = device_count;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData",
        "Number of device info copied: [%d]", diagnostics_data->num_of_devices));

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractDiagnosticsData","<--Exit")) ;
}

/*******************************************************************************
 *
 *  Function Name : FormDescriptor
 *  Description   : Fill the output pointer with descriptor information like tag,
 *                  length and input data.
 *
 *  Parameters    : [IN]: tag
 *                  [IN]: length
 *                  [OUT]: out_data
 *                  [IN]: in_data
 *                  [IN_OUT]: bytes_processed
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void FormDescriptor(UBYTE tag, UBYTE length,
    unsigned char *out_data, UBYTE *in_data, ULONG *bytes_processed)
{
    /* Fill Descriptor Tag. */
    out_data[*bytes_processed] = tag;
    (*bytes_processed)++;

    /* Fill Descriptor data length. */
    out_data[*bytes_processed] = length;
    (*bytes_processed)++;

    /* Copy descriptor data. */
    memcpy(&out_data[*bytes_processed], in_data, length);
    *bytes_processed += length;
}

/*******************************************************************************
 *
 *  Function Name : FormDeviceListDescriptor
 *  Description   : This function forms the device list descriptor.
 *
 *  Parameters    : [IN]: ptr
 *                  [IN]: device_id_list
 *                  [OUT]: bytes_processed
 *                  [IN]: device_list_len
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void FormDeviceListDescriptor(unsigned char *ptr, VGDRM_DEVICE_ID *device_id_list,
    ULONG *bytes_processed, ULONG device_list_len)
{
    ULONG list_count = 0;
    UBYTE converted_device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
    UBYTE device_id_len = 0;

    for (list_count = 0; list_count < device_list_len; list_count++)
    {
        /* Device ID List returned from VGDRM is in ASCII format. Need to convert
           into HEX format again and then fill it in descriptor. */
        device_id_len = 
            CA_ConvertAsciiToHex((UBYTE *)device_id_list[list_count],
                converted_device_id, VGDRM_DEVICE_ID_LENGTH);

        FormDescriptor(PXM_DEVICE_NAME_DESC_TAG,
            device_id_len, ptr, converted_device_id, bytes_processed);

        memset(converted_device_id, 0, VGDRM_DEVICE_ID_LENGTH);
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateDeviceListWithPXM
 *  Description   : This function updates the device list with PXM.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void UpdateDeviceListWithPXM()
{
    ULONG bytes_processed = 0;
    unsigned char *ptr_pxm_desc_info = NULL;
    VGDRM_DEVICE_ID *device_id_list = NULL;
    ULONG device_list_len = 0;
    HANDLE device_list_mem_tag = NULL;
    HANDLE desc_info_mem_tag = NULL;
    ULONG status = PXM_STATUS_FAIL;
    GCA_STATUS gca_status = GCA_ACTION_FAILED;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateDeviceListWithPXM",
           "Entry"));
    do
    {
        /* Step 1: Fetch the device list length. */
        if (GCA_OK != VGDRM_Support_GetDomainDeviceListLen(CA_VGDRM_DEVICE_TYPE_STB, &device_list_len))
        {
            PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "UpdateDeviceListWithPXM",
                     "VGDRM_Support_GetDomainDeviceListLen() Failed!!!"));
            break;
        }

        /* Step 2: Check whether any device is present or not. */
        if (0 == device_list_len)
        {
            PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateDeviceListWithPXM",
                     "device_list_len is 0."));
            break;
        }

        /* Step 3: If Device list is present, allocate and fetch the list from VGC-DRM. */
        ALLOCATE_AND_LOCK((device_list_len * sizeof(VGDRM_DEVICE_ID)),
            device_list_mem_tag, device_id_list, VGDRM_DEVICE_ID, "UpdateDeviceListWithPXM");

        memset(device_id_list, 0, device_list_len * sizeof(VGDRM_DEVICE_ID));

        gca_status = VGDRM_Support_GetDomainDeviceList(CA_VGDRM_DEVICE_TYPE_STB,
                &device_list_len, device_id_list);

        if (GCA_OK == gca_status)
        {
            do
            {
                ALLOCATE_AND_LOCK((device_list_len * DEVICE_NAME_DESC_SIZE),
                    desc_info_mem_tag, ptr_pxm_desc_info, unsigned char, "UpdateDeviceListWithPXM");

                memset(ptr_pxm_desc_info, 0, (device_list_len * DEVICE_NAME_DESC_SIZE));

                /* Form the PXM descriptor byte array using the device list returned. */
                FormDeviceListDescriptor(ptr_pxm_desc_info, device_id_list, &bytes_processed, device_list_len);

                PrintDescriptorData(ptr_pxm_desc_info, bytes_processed);

                /* Update the device list descriptor with PXM. */
                status = PXM_SetConfiguration(PXM_LIST_OF_DEVICES_TYPE, ptr_pxm_desc_info, bytes_processed);

                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateDeviceListWithPXM",
                         "PXM_SetConfiguration status=%u", status));

                /* Free the memory allocated for PXM descriptor. */
                UNLOCK_AND_FREE(desc_info_mem_tag);
            } while(0);
        }
        else
        {
            PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "UpdateDeviceListWithPXM",
                        "VGDRM_Support_GetDomainDeviceList failed."));
        }

        UNLOCK_AND_FREE(device_list_mem_tag);
    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateDeviceListWithPXM",
           "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : GetDevicePartialInfo
 *  Description   : This function fetches the partial device info for the discovered
 *                  UPnP server device.
 *
 *  Parameters    : [IN] disc_session_handle
 *                  [IN] device_number
 *                  [OUT] partial_dev_info
 *  Changes       :
 *  Returns       : NAV_API_STATUS
 *
 ******************************************************************************/
static NAV_API_STATUS GetDevicePartialInfo(NAV_OPERATION_HANDLE disc_session_handle,
    NAV_ULONG device_number, NAV_PARTIAL_DEVICE_INFO* partial_dev_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SESSION_PROPERTY  session_property = {0,};
    NAV_DEVICE_INFO_REQUEST device_info_req = {0,};

    if (NULL != partial_dev_info)
    {
        memset(partial_dev_info, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset(&session_property, 0x00, sizeof(NAV_SESSION_PROPERTY));

        device_info_req.device_number = (NAV_USHORT)device_number;
        device_info_req.type_of_request = NAV_DEVICE_INFO_PARTIAL;
        device_info_req.application_mem.allocated_memory = partial_dev_info;
        device_info_req.application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

        session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_property.data.aggr_data.data = &device_info_req;
        session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        nav_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                            disc_session_handle,
                                                            &session_property,
                                                            1,
                                                            SessionPropertyClbk);
        /* DEVICE_INFO_REQUEST is a sync call and hence NAVIGATOR_API_GetSessionProperties()
                    will not return ASYNC as return status. */
        if ((nav_status == NAV_STATUS_OK)  &&
            (session_property.status == NAV_QUERY_STATUS_OK))
        {
            PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> GetDevicePartialInfo",
                    "NAVIGATOR_API_GetSessionProperties() successful"));
        }
    }

    return nav_status;
}

/*******************************************************************************
 *
 *  Function Name : GetSessionNodeFromDRMDeviceId
 *  Description   : Get the session object from the session list for the matching device id
 *
 *  Parameters    : [IN]: drm_device_id
 *                  [IN]: device_id_len
 *  Changes       :
 *  Returns       : DEVICE_SESSION_DATA*
 *
 ******************************************************************************/
static DEVICE_SESSION_DATA* GetSessionNodeFromDRMDeviceId(UBYTE *drm_device_id, 
    UBYTE device_id_len)
{
    DEVICE_SESSION_DATA *drm_object = NULL;
    UBYTE dev_count = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> GetSessionNodeFromDRMDeviceId",
            "drm_device_id = %s", drm_device_id));

    do
    {
        /* Invalid drm device id. */
        if ((NULL == drm_device_id) || (0 == device_id_len))
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSessionNodeFromDRMDeviceId",
                    "drm_device_id is INVALID!!!"));
            break;
        }

        for (dev_count = 0; dev_count < MAX_NUM_HOUSEHOLD_DEVICES; dev_count++)
        {
            if ((f_sac_session_data[dev_count].used == TRUE) &&
                (f_sac_session_data[dev_count].device_id_len == device_id_len) &&
                (0 == strncmp((const char *)drm_device_id,
                              (const char *)f_sac_session_data[dev_count].drm_device_id,
                               device_id_len)))
            {
                drm_object = &(f_sac_session_data[dev_count]);
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSessionNodeFromDRMDeviceId",
                    "Match found!!!!!!"));
                break;
            }
        }

    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- GetSessionNodeFromDRMDeviceId", "Exit"));

    /* returns NULL if the object not found */
    return drm_object;
}

/*******************************************************************************
 *
 *  Function Name : GetSessionNodeFromDeviceNumber
 *  Description   : Get the session object from the session list for the matching device number
 *
 *  Parameters    : [IN]: dev_number
 *  Changes       :
 *  Returns       : DEVICE_SESSION_DATA*
 *
 ******************************************************************************/
static DEVICE_SESSION_DATA* GetSessionNodeFromDeviceNumber(ULONG dev_number)
{
    DEVICE_SESSION_DATA *drm_object = NULL;
    UBYTE dev_count = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> GetSessionNodeFromDeviceNumber",
            "dev_number = %d", dev_number));

    for (dev_count = 0; dev_count < MAX_NUM_HOUSEHOLD_DEVICES; dev_count++)
    {
        if ((f_sac_session_data[dev_count].used == TRUE) &&
            (dev_number == f_sac_session_data[dev_count].dev_number))
        {
            drm_object = &(f_sac_session_data[dev_count]);
            PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSessionNodeFromDeviceNumber",
                "Match found!!!!!!"));
            break;
        }
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- GetSessionNodeFromDeviceNumber", "Exit"));

    /* returns NULL if the object not found */
    return drm_object;
}

/*******************************************************************************
 *
 *  Function Name : GetSessionNodeFromSessionHandle
 *  Description   : Get the session object from the session list for the matching session handle
 *
 *  Parameters    : [IN]: session_handle
 *  Changes       :
 *  Returns       : DEVICE_SESSION_DATA*
 *
 ******************************************************************************/
static DEVICE_SESSION_DATA* GetSessionNodeFromSessionHandle(SAC_SESSION_HANDLE session_handle)
{
    DEVICE_SESSION_DATA *drm_object = NULL;
    UBYTE dev_count = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> GetSessionNodeFromSessionHandle",
            "session_handle = %d", session_handle));

    do
    {
        /* Invalid session handle */
        if (VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSessionNodeFromSessionHandle",
                    "session_handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }

        for (dev_count = 0; dev_count < MAX_NUM_HOUSEHOLD_DEVICES; dev_count++)
        {
            if ((f_sac_session_data[dev_count].used == TRUE) &&
                (session_handle == f_sac_session_data[dev_count].session_handle))
            {
                drm_object = &(f_sac_session_data[dev_count]);
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSessionNodeFromSessionHandle",
                    "Match found!!!!!!"));
                break;
            }
        }

    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- GetSessionNodeFromSessionHandle", "Exit"));

    /* returns NULL if the object not found */
    return drm_object;
}

/*******************************************************************************
 *
 *  Function Name : FillSessionData
 *  Description   : Fills the DRM Device ID, SAC4 session handle and device number
 *                  into session node.
 *
 *  Parameters    : [OUT]: session_data
 *                  [IN]: partial_dev_info
 *                  [IN]: session_handle
 *  Changes       :
 *  Returns       : DEVICE_SESSION_DATA*
 *
 ******************************************************************************/
static void FillSessionData(DEVICE_SESSION_DATA *session_data,
            NAV_PARTIAL_DEVICE_INFO *partial_dev_info, SAC_SESSION_HANDLE session_handle)
{
    UBYTE conv_device_id[VGDRM_DEVICE_ID_LENGTH] = {0, };

    session_data->session_handle = session_handle;
    session_data->dev_number = partial_dev_info->device_number;

    session_data->device_id_len =
        CA_ConvertAsciiToHex(partial_dev_info->drm_device_id, conv_device_id,
                VGDRM_DEVICE_ID_LENGTH);

    PrintDescriptorData(conv_device_id, VGDRM_DEVICE_ID_LENGTH);

    memcpy(session_data->drm_device_id, conv_device_id, VGDRM_DEVICE_ID_LENGTH);
}

/*******************************************************************************
 *
 *  Function Name : AddSessionDataToList
 *  Description   : Adds new session object to the session list f_sac_session_data
 *
 *  Parameters    : [IN: new_session_object - Object to be added to the list
 *  Changes       : f_sac_session_data grows
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN AddSessionDataToList(DEVICE_SESSION_DATA *new_session_object)
{
    UBYTE dev_count = 0;
    BOOLEAN added = FALSE;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> AddSessionDataToList",
            "new_session_object->session_handle = %d", new_session_object->session_handle));

    for (dev_count = 0; dev_count < MAX_NUM_HOUSEHOLD_DEVICES; dev_count++)
    {
        if (FALSE == f_sac_session_data[dev_count].used)
        {
            added = TRUE;
            f_sac_session_data[dev_count].used = TRUE;
            f_sac_session_data[dev_count].dev_number = new_session_object->dev_number;
            f_sac_session_data[dev_count].session_handle = new_session_object->session_handle;
            f_sac_session_data[dev_count].device_id_len = new_session_object->device_id_len;

            memcpy(f_sac_session_data[dev_count].drm_device_id,
                new_session_object->drm_device_id, VGDRM_DEVICE_ID_LENGTH);
            break;
        }
    }

    if (FALSE == added)
    {
        PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSessionDataToList",
            "Not able to add to list because its full."));
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- AddSessionDataToList", "Exit"));

    return added;
}

/*******************************************************************************
 *
 *  Function Name : ResetSessionData
 *  Description   : Reset session object to default values.
 *
 *  Parameters    : [IN: session_object - Object to be reset
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ResetSessionData(DEVICE_SESSION_DATA *session_object)
{
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> ResetSessionData",
            "session_object->session_handle = %d", session_object->session_handle));

    session_object->used = FALSE;
    session_object->dev_number = 0;
    session_object->session_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    session_object->device_id_len = 0;

    memset(session_object->drm_device_id, 0, VGDRM_DEVICE_ID_LENGTH);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- ResetSessionData", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : CreateSACSession
 *  Description   : This function creates the SAC session on the device addition.
 *
 *  Parameters    : [IN]: partial_dev_info
 *                  [IN_OUT]: session_object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CreateSACSession(NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
    DEVICE_SESSION_DATA *session_object)
{
    SAC_SESSION_CONFIG sac_config = {SAC_SESSION_TYPE_4_0, {NULL}};
    SAC4_SESSION_CONFIG sac4_session_config = {0,};
    SAC_SESSION_HANDLE session_handle = INVALID_VG_DRM_OBJECT_ID;
    CA_VGDRM_STATUS vgdrm_status = CA_VGDRM_STATUS_OK;
    STATUS status = NOT_OK;

    /* Fill the SAC4 session configuration params. */
    sac4_session_config.p_server_ip = partial_dev_info->dev_ip_address;
    sac4_session_config.port_num = partial_dev_info->port_no;
    sac4_session_config.p_server_target = VG_TARGET_SERVER;
    sac4_session_config.session_callback = DRMSessionStatusClbk;

    sac_config.sac_config.p_sac4_session_config = &sac4_session_config;

    /* Create SAC4 session with CA DRM. */
    vgdrm_status = CA_DRM_CreateSACSession(&sac_config, &session_handle);
    if (CA_VGDRM_STATUS_OK != vgdrm_status)
    {
        PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CreateSACSession",
               "CA_DRM_CreateSACSession() failed"));
    }
    else
    {
        status = OK;

        /* Fill the information to the session data node. */
        FillSessionData(session_object, partial_dev_info, session_handle);
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateSACSession",
           "status: [%d]", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DestroySACSession
 *  Description   : Destroy the SAC session when the device is removed from the Household
 *
 *  Parameters    : [IN]: session_data
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DestroySACSession(DEVICE_SESSION_DATA* session_data)
{
    CA_VGDRM_STATUS vgdrm_status = CA_VGDRM_STATUS_FAIL;

    /* Destroy SAC4 session  */
    vgdrm_status = CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, session_data->session_handle);

    /* Invalidate the session handle */
    session_data->session_handle = INVALID_VG_DRM_OBJECT_ID;

    PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "DestroySACSession",
           "CA_DRM_DestroySACSession() vgdrm_status: [0X%x]", vgdrm_status));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ProcessDiscoveryObserverNotification
 *  Description   : Function to process the Device Discovery observer notification.
 *
 *  Parameters    : [IN]: discovery_param
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void ProcessDiscoveryObserverNotification(CA_DISCOVERY_OBSERVER *discovery_param)
{
    NAV_API_STATUS api_status = NAV_STATUS_NOT_OK;
    UBYTE dev_count = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDiscoveryObserverNotification",
           "Entry"));
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDiscoveryObserverNotification",
           "device_type_monitored: [%d] disc_session_status: [%d] discovery_session_handle: [%x]",
           discovery_param->device_type_monitored, discovery_param->disc_session_status,
           discovery_param->discovery_session_handle));

    if ((NAV_DMS_MRDVR == discovery_param->device_type_monitored) ||
        (NAV_DMS_MRDVR_VIDEOSCAPE == discovery_param->device_type_monitored))
    {
        if (NAV_DISC_SESSION_ADDED == discovery_param->disc_session_status)
        {
            api_status = NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(
                                                    discovery_param->discovery_session_handle,
                                                    &f_discovery_session_handle,
                                                    NotifyDeviceDiscoveryStatusClbk);
            PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDiscoveryObserverNotification",
                   "NAVIGATOR_API_DeviceDiscoveryGetCloneHandle() returned status [%x] session_handle: [%x]",
                   api_status, f_discovery_session_handle));
        }
        else if (NAV_DISC_SESSION_REMOVED == discovery_param->disc_session_status)
        {
            PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDiscoveryObserverNotification",
                   "NAV_DISC_SESSION_REMOVED"));
            if (NAV_STATUS_OK == NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(f_discovery_session_handle))
            {
                f_discovery_session_handle = NAV_INVALID_HANDLE;
            }

            /* Destroy the SAC nodes created previously for the discovered devices
               as discovery session is no more existing. */
            for (dev_count = 0; dev_count < MAX_NUM_HOUSEHOLD_DEVICES; dev_count++)
            {
                if (f_sac_session_data[dev_count].used == TRUE)
                {
                    DestroySACSession(&f_sac_session_data[dev_count]);

                    /* Clear the SAC session slot. */
                    ResetSessionData(&f_sac_session_data[dev_count]);
                }
            }
        }
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDiscoveryObserverNotification",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessDeviceAddedNotification
 *  Description   : This function will be called when a device is been discovered.
 *                  Once the discovery happens Navigator will inform CAPXM module by using the registered callback
 *                  and CA_EV_NEW_UPNP_DEVICE_ADDED will be  posted to the CASM task
 *
 *  Parameters    :  discovery_session_handle:       Session handle from Navigator.
 *                          device_number:                      ID of device
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessDeviceAddedNotification(CA_DEVICE_NOTIFICATION *payload)
{
    PROXIMITY_CHECK_INFO proximity_info = {0, RTT_STATUS_INVALID, 0xFFFFFFFF};
    NAV_PARTIAL_DEVICE_INFO* partial_device_info = NULL;
    HANDLE partial_device_info_mem_tag = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    UBYTE converted_device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
    UBYTE device_id_len = 0;
    DEVICE_SESSION_DATA session_object = {{0},0};
    STATUS status = NOT_OK;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceAddedNotification",
           "Entry"));
    /* New Device is added.*/
    do
    {
        ALLOCATE_AND_LOCK((sizeof(NAV_PARTIAL_DEVICE_INFO)),
           partial_device_info_mem_tag, partial_device_info, NAV_PARTIAL_DEVICE_INFO, "ProcessDeviceAddedNotification");

        memset(partial_device_info, 0, (sizeof(NAV_PARTIAL_DEVICE_INFO)));

        /* Step 1: Fetch the Device's partial Device Info. */
        nav_status = GetDevicePartialInfo(payload->discovery_session_handle,
            payload->device_number, partial_device_info);
        if (NAV_STATUS_OK != nav_status)
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceAddedNotification",
                    "Failed to get the Device Info"));
            break;
        }

        /* Step 2: Validate Device ID. If not present, ignore the discovered device. */
        if (partial_device_info->drm_device_id[0] == '\0')
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceAddedNotification",
                    "Unauthenticated device since drm_device_id is NULL!!!!"));
            break;
        }

        /* Fetch the peer device list and return to PXM. */
        UpdateDeviceListWithPXM();

        /* Step 3: Create the SAC4 session for this device using the ip-addr and
           port number as returned in partial device info. */
        status = CreateSACSession(partial_device_info, &session_object);
        if (OK != status)
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceAddedNotification",
                    "Creation of SAC 4 session Failed!"));

            /* Convert the device id to the hex byte array format and report the failure to PXM.*/
            device_id_len = 
                CA_ConvertAsciiToHex((UBYTE *)partial_device_info->drm_device_id, 
                    converted_device_id, VGDRM_DEVICE_ID_LENGTH);
            ReportProximityTestStatus(VGC_DRM_SESSION_STATUS_FLAGS_ERROR, converted_device_id, device_id_len, &proximity_info);

            break;
        }

        /* Step 4: Add the node to the session list. */
        if (TRUE != AddSessionDataToList(&session_object))
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceAddedNotification",
                    "AddSessionDataToList() Failed!!!!!"));

            /* Destroy the session handle, since not able to add as part of device list. */
            DestroySACSession(&session_object);
            break;
        }

        /* Step 5: Wait for the SAC status notification. */
    } while(0);

    if(partial_device_info != NULL)
    {
         UNLOCK_AND_FREE(partial_device_info_mem_tag);
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceAddedNotification",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessDeviceRemovedNotification
 *  Description   : This function will be called when a device is been discovered.
 *                  Once the discovery happens Navigator will inform CAPXM module by using the registered callback
 *                  and CA_EV_NEW_UPNP_DEVICE_ADDED will be  posted to the CASM task
 *
 *  Parameters    :  discovery_session_handle:       Session handle from Navigator.
 *                          device_number:                      ID of device
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessDeviceRemovedNotification(CA_DEVICE_NOTIFICATION *payload)
{
    DEVICE_SESSION_DATA *sac_session_data = NULL;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceRemovedNotification",
           "Entry"));
    /* New Device is added.*/
    do
    {
        /* Step 1: Fetch the SAC4 session for this device using the device number
           as returned in removed notification. */
        sac_session_data = GetSessionNodeFromDeviceNumber(payload->device_number);
        if (NULL == sac_session_data)
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceRemovedNotification",
                "SAC session does not exist."));
            break;
        }

        /* Step 2: Destroy the SAC session as the device is no longer present. */
        DestroySACSession(sac_session_data);

        /* Step 3: Clear the SAC session slot. */
        ResetSessionData(sac_session_data);
    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceRemovedNotification",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessDeviceUpdatedNotification
 *  Description   : This function will be called when a device is been updated.
 *                  Once the discovery happens Navigator will inform CAPXM module by using the registered callback
 *                  and CA_EV_NEW_UPNP_DEVICE_ADDED will be  posted to the CASM task
 *
 *  Parameters    :  discovery_session_handle:       Session handle from Navigator.
 *                   device_number:                      ID of device
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessDeviceUpdatedNotification(CA_DEVICE_NOTIFICATION *payload)
{
    DEVICE_SESSION_DATA *sac_session_data = NULL;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceUpdatedNotification",
            "Entry"));

    do
    {
        /* Step 1: Fetch the SAC4 session for this device using the device number
           as returned in payload. */
        sac_session_data = GetSessionNodeFromDeviceNumber(payload->device_number);
        if (NULL != sac_session_data)
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceUpdatedNotification",
                "SAC session exist."));

            /* Step 1a: Destroy the session handle, since device properties are updated. */
            DestroySACSession(sac_session_data);

            /* Step 1b: Remove the node from the list. */
            ResetSessionData(sac_session_data);
        }

        /* Step 2: Create SAC4 for this device. Treat it as a new device added. */
        ProcessDeviceAddedNotification(payload);
    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceUpdatedNotification",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessDeviceRetrieveListNotification
 *  Description   : This function will be called when a device is been updated.
 *                  Once the discovery happens Navigator will inform CAPXM module by using the registered callback
 *                  and CA_EV_NEW_UPNP_DEVICE_ADDED will be  posted to the CASM task
 *
 *  Parameters    :  discovery_session_handle:       Session handle from Navigator.
 *                   device_number:                      ID of device
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessDeviceRetrieveListNotification(CA_DEVICE_NOTIFICATION *payload)
{
    NAV_USHORT device_count = 0;
    NAV_ULONG count = 0;
    NAV_DEVICE_LIST_REQUEST device_list_req = {0,};
    NAV_SESSION_PROPERTY  session_property = {0,};
    NAV_DEVICE_INFO_REQUEST device_info_req = {0,};
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    HANDLE partial_device_info_mem_tag = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    STATUS status = NOT_OK;
    
    PROXIMITY_CHECK_INFO proximity_info = {0, RTT_STATUS_INVALID, 0xFFFFFFFF};
    UBYTE converted_device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
    UBYTE device_id_len = 0;
    DEVICE_SESSION_DATA session_object = {0};

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
            "Entry"));

    do
    {

        /* Get the count of devices. */
        session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT;

        nav_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                             payload->discovery_session_handle,
                                             &session_property,
                                             1,
                                             SessionPropertyClbk);

        PXM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                "nav_status: [0x%x] session_property.status: [0x%x]", 
                nav_status, session_property.status));

        if ((nav_status != NAV_STATUS_OK) || (session_property.status != NAV_QUERY_STATUS_OK) ||
            (session_property.data.int_value == 0))
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                "Failed to fetch property NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT or device_count == 0"));
            break;
        }

        /* Devices are already discovered hence fetch those devices. */
        device_count = (session_property.data.int_value > MAX_NUM_HOUSEHOLD_DEVICES) ? 
                            MAX_NUM_HOUSEHOLD_DEVICES : session_property.data.int_value;
        
        PXM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                "device_count: [%d]", device_count));

        ALLOCATE_AND_LOCK((sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count),
                    partial_device_info_mem_tag, partial_device_info, NAV_PARTIAL_DEVICE_INFO, "ProcessDeviceRetrieveListNotification");

        memset(partial_device_info, 0, (sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count));
        
        /* Fetch the partial device info list. */
        device_list_req.starting_index = 0;
        device_list_req.requested_count = (NAV_USHORT)device_count;
        device_list_req.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        device_list_req.application_mem.allocated_memory = (void *)partial_device_info;
        device_list_req.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count);

        memset(&session_property, 0, sizeof(NAV_SESSION_PROPERTY));
        session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC;
        session_property.data.aggr_data.data = (void *)&device_list_req;
        session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        nav_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                             payload->discovery_session_handle,
                                             &session_property,
                                             1,
                                             SessionPropertyClbk);

        if ((nav_status != NAV_STATUS_OK) || (session_property.status != NAV_QUERY_STATUS_OK))
        {
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                "Failed to fetch property NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC"));

            /* Free the memory allocated for Device partial information. */
            UNLOCK_AND_FREE(partial_device_info_mem_tag);

            break;
        }

        /* Fetch the peer device list and return to PXM. */
        UpdateDeviceListWithPXM();

        /* Create SAC4 for the discovered devices. */
        for (count = 0; count < device_count; count++)
        {
            /* Step 1: Validate Device ID. If not present, ignore the discovered device. */
            if (partial_device_info[count].drm_device_id[0] != '\0')
            {
                /* Step 2: Create the SAC4 session for this device using the ip-addr and
                   port number as returned in partial device info. */
                status = CreateSACSession(&partial_device_info[count], &session_object);
                if (OK == status)
                {
                    /* Step 3: Add the node to the session list. */
                    if (TRUE != AddSessionDataToList(&session_object))
                    {
                        PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                                "AddSessionDataToList() Failed!!!!!"));
                    
                        /* Destroy the session handle, since not able to add as part of device list. */
                        DestroySACSession(&session_object);
                    }
                    
                    /* Step 4: Wait for the SAC status notification and continue for other devices. */
                }
                else
                {
                    PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                            "Creation of SAC 4 session Failed!"));
                
                    /* Convert the device id to the hex byte array format and report the failure to PXM.*/
                    device_id_len = 
                        CA_ConvertAsciiToHex((UBYTE *)partial_device_info[count].drm_device_id, 
                            converted_device_id, VGDRM_DEVICE_ID_LENGTH);
                    ReportProximityTestStatus(VGC_DRM_SESSION_STATUS_FLAGS_ERROR, converted_device_id, device_id_len, &proximity_info);
                }
            }
            else
            {
                PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
                        "Unauthenticated device since drm_device_id is NULL!!!!"));
            }                
        }

        /* Free the memory allocated for Device partial information. */
        UNLOCK_AND_FREE(partial_device_info_mem_tag);

    } while(0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceRetrieveListNotification",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessDeviceNotification
 *  Description   : This function will be called when a device is been discovered.
 *                  Once the discovery happens Navigator will inform CAPXM module by using the registered callback
 *                  and CA_EV_NEW_UPNP_DEVICE_ADDED will be  posted to the CASM task
 *
 *  Parameters    :  discovery_session_handle:       Session handle from Navigator.
 *                          device_number:                      ID of device
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessDeviceNotification(CA_DEVICE_NOTIFICATION *payload)
{
    /* Step 1: Get the notification action type i.e. whether it is device added,
       or removed or updated or timeout notification. */

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceNotification",
           "Entry"));
    switch(payload->ntfy_type)
    {
        case NAV_DEV_ADDED_COMPATIBLE:
            ProcessDeviceAddedNotification(payload);
            break;
        case NAV_DEV_REMOVED:
            ProcessDeviceRemovedNotification(payload);
            break;
        case NAV_DEV_UPDATE:
            ProcessDeviceUpdatedNotification(payload);
            break;
        case NAV_DEV_RETRIEVE_LIST:
            ProcessDeviceRetrieveListNotification(payload);
            break;
        case NAV_DEV_DISCOVERY_TIMEOUT:
        case NAV_DEV_DISCOVERY_FAILED:
        case NAV_DEV_DISCOVERY_STOPPED:
        default:
            break;
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDeviceNotification",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessDRMSessionNotification
 *  Description   : This function will be called when SAC notification comes from DRM.
 *
 *  Parameters    :  session_handle:       SAC 4 session handle.
 *                   sac_status::            SAC status
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessDRMSessionNotification(CA_PL_GENERIC_DRM_EVENT *payload)
{
    PROXIMITY_CHECK_INFO proximity_info = {0, RTT_STATUS_INVALID, 0xFFFFFFFF};
    DEVICE_SESSION_DATA *session_data = NULL;
    CA_VGDRM_STATUS vgdrm_status = CA_VGDRM_STATUS_FAIL;
    ULONG status_flag = VGC_DRM_SESSION_STATUS_FLAGS_ERROR;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessDRMSessionNotification",
           "Entry"));
    do
    {
        PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDRMSessionNotification",
                                "SAC status %d.", payload->sac_status));

        /* Step 1: Fetch the session data corresponding to the session_handle
                                 being notified. */
        session_data = GetSessionNodeFromSessionHandle(payload->session_handle);
        if (NULL == session_data)
        {
            /* SAC session does not exist anymore. */
            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDRMSessionNotification",
                        "SAC session does not exist."));
            break;
        }

        /* Step 2: For this sac session, fetch the proximity info and return to
                                 PXM. */
        vgdrm_status = CA_DRM_GetProximityInfo(session_data->session_handle, &proximity_info);
        if (CA_VGDRM_STATUS_OK != vgdrm_status)
        {
            PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ProcessDRMSessionNotification",
                            "CA_DRM_GetProximityInfo failed!!! vgdrm_status: [0X%x]", vgdrm_status));
        }

        /* Step 3: Report proximity status for the notified session. */
        status_flag = VGDRM_Support_GetSessionObjectStatus(session_data->session_handle);
        ReportProximityTestStatus(status_flag, session_data->drm_device_id, 
            session_data->device_id_len, &proximity_info);

        /* Step 4: For this sac session, fetch the peer device list and return to
                                 PXM. */
        UpdateDeviceListWithPXM();

        /* If SAC is not established, destroy the session handle but do not reset the slot. */
        if (VGDRM_CLIENT_SAC_STATUS_OK != payload->sac_status)
        {
            /* Destroy the SAC4 session handle as SAC is not established. */
            DestroySACSession(session_data);

            PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ProcessDRMSessionNotification",
                                    "SAC destroyed since not created"));
        }
    } while(0);
}

/******************************************************************************
 *
 *  Function Name : ProcessProximityActivityStatus
 *  Description   : This function will be called when PXM notification.
 *
 *  Parameters    :  [IN]: pxm_req_data
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessProximityActivityStatus(UBYTE *payload, ULONG payload_length)
{
    unsigned int bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;
    PL_CA_PROXIMITY_STATE pl_pxm_state = {0};
    GCA_STATUS status = GCA_ACTION_FAILED;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityActivityStatus",
           "Entry"));
    do
    {
        ExtractDescHeader(payload, (unsigned int *)&bytes_processed, &desc_tag, &desc_len);

        switch (desc_tag)
        {
            case PXM_ACTIVITY_STATUS_DESC_TAG:
                pl_pxm_state.pxm_state =
                    (payload[bytes_processed] == 0) ?
                        PROXIMITY_STATE_DISABLED :
                            PROXIMITY_STATE_ENABLED;

                status = CaOsEventSendToApp(EV_CA_PROXIMITY_STATE, &pl_pxm_state, sizeof(PL_CA_PROXIMITY_STATE));
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityActivityStatus",
                    "proximity state=%u, status=%u", pl_pxm_state.pxm_state, status));
                break;
            default:
                break;
        }
        bytes_processed += desc_len;
    } while(bytes_processed < payload_length);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityActivityStatus",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : PerformProximityCheck
 *  Description   : This function will be called when PXM notification for performing
 *                  proximity check for a particular device comes.
 *
 *  Parameters    :  [IN]: drm_device_id
 *                   [IN]: device_id_len
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void PerformProximityCheck(UBYTE *drm_device_id, UBYTE device_id_len)
{
    DEVICE_SESSION_DATA *session_object = NULL;
    CA_VGDRM_STATUS vgdrm_status = CA_VGDRM_STATUS_FAIL;
    PROXIMITY_CHECK_INFO proximity_info = {0, RTT_STATUS_INVALID, 0xFFFFFFFF};
    NAV_PARTIAL_DEVICE_INFO* partial_device_info = NULL;
    HANDLE partial_device_info_mem_tag = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    STATUS status = NOT_OK;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PerformProximityCheck",
           "Entry"));

    PrintDescriptorData(drm_device_id, device_id_len);

    session_object = GetSessionNodeFromDRMDeviceId(drm_device_id, device_id_len);
    do
    {
        if (NULL != session_object)
        {
            /* Check whether SAC4 is already established or not. If not then try to
               establish it again. */
            if (VGC_DRM_INVALID_OBJECT_HANDLE != session_object->session_handle)
            {
                vgdrm_status = CA_DRM_PerformProximityCheck(session_object->session_handle);
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PerformProximityCheck",
                    "CA_DRM_PerformProimityTest vgdrm_status: [0X%x]", vgdrm_status));
            }
            else
            {
                ALLOCATE_AND_LOCK((sizeof(NAV_PARTIAL_DEVICE_INFO)),
                       partial_device_info_mem_tag, partial_device_info, NAV_PARTIAL_DEVICE_INFO, "ProcessDeviceAddedNotification");

                memset(partial_device_info, 0, (sizeof(NAV_PARTIAL_DEVICE_INFO)));
            
                /* Create the SAC4 session. */
                /* Step 1: Fetch the Device's partial Device Info. */
                nav_status = GetDevicePartialInfo(f_discovery_session_handle,
                    session_object->dev_number, partial_device_info);
                if (NAV_STATUS_OK == nav_status)
                {
                    /* Step 2: Create the SAC4 session for this device using the ip-addr and
                       port number as returned in partial device info. */
                    status = CreateSACSession(partial_device_info, session_object);
                    if (OK != status)
                    {
                        PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PerformProximityCheck",
                                "Creation of SAC 4 session Failed!"));
                        ReportProximityTestStatus(VGC_DRM_SESSION_STATUS_FLAGS_ERROR, drm_device_id, device_id_len, &proximity_info);
                    }
                    else
                    {
                        /* Nothing to be done. */
                    }
                    /* Step 3: Wait for the SAC status notification. */
                }
                else
                {
                    PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PerformProximityCheck",
                            "Failed to get the Device Info"));
                    ReportProximityTestStatus(VGC_DRM_SESSION_STATUS_FLAGS_ERROR, drm_device_id, device_id_len, &proximity_info);
                }
            }
        }
        else
        {
            /* Device is not discovered yet. */
            ReportProximityTestStatus(VGC_DRM_SESSION_STATUS_FLAGS_ERROR, drm_device_id, device_id_len, &proximity_info);
            PXM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PerformProximityCheck",
                "Session Node doesn't exist for the device, requested by PXM!  Device name =%s", drm_device_id));
        }
    }while(0);
    if(partial_device_info != NULL)
    {
         UNLOCK_AND_FREE(partial_device_info_mem_tag);
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PerformProximityCheck",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : PerformProximityCheckForAllDevices
 *  Description   : This function will be called when PXM notification for performing
 *                  proximity check for all peer devices comes.
 *
 *  Parameters    :
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void PerformProximityCheckForAllDevices(void)
{
    VGDRM_DEVICE_ID *device_id_list = NULL;
    ULONG device_list_len = 0;
    UBYTE device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
    UBYTE device_id_len = 0;
    HANDLE device_list_mem_tag = NULL;
    GCA_STATUS gca_status = GCA_ACTION_FAILED;
    ULONG count = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PerformProximityCheckForAllDevices",
           "Entry"));
    do
    {
        gca_status = VGDRM_Support_GetDomainDeviceListLen(CA_VGDRM_DEVICE_TYPE_STB, &device_list_len);
        if (GCA_OK != gca_status)
        {
            PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PerformProximityCheckForAllDevices",
                     "VGDRM_Support_GetDomainDeviceListLen() Failed!!! [0X%x]", gca_status));
            break;
        }

        /* Step 2: Check whether any device is present or not. */
        if (0 == device_list_len)
        {
            PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PerformProximityCheckForAllDevices",
                     "device_list_len is 0."));
            break;
        }

        /* Step 3: If Device list is present, allocate and fetch the list from VGC-DRM. */
        ALLOCATE_AND_LOCK((device_list_len * sizeof(VGDRM_DEVICE_ID)),
            device_list_mem_tag, device_id_list, VGDRM_DEVICE_ID, "PerformProximityCheckForAllDevices");

        memset(device_id_list, 0, device_list_len * sizeof(VGDRM_DEVICE_ID));

        gca_status = VGDRM_Support_GetDomainDeviceList(CA_VGDRM_DEVICE_TYPE_STB,
                &device_list_len, device_id_list);

        if (GCA_OK == gca_status)
        {
            for(count = 0; count < device_list_len; count++)
            {
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PerformProximityCheckForAllDevices",
                         "device[%d]: [%s]", (count + 1), device_id_list[count]));
                /* Device ID List returned from VGDRM is in ASCII format. Need to convert
                   into HEX format again and then fill it in descriptor. */
                device_id_len = 
                    CA_ConvertAsciiToHex((UBYTE *)device_id_list[count], device_id, VGDRM_DEVICE_ID_LENGTH);

                PerformProximityCheck(device_id, device_id_len);
                memset(device_id, 0, VGDRM_DEVICE_ID_LENGTH);
            }
        }
        else
        {
            PXM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PerformProximityCheckForAllDevices",
                     "VGDRM_Support_GetDomainDeviceList() failed!!! gca_status: [0x%x]", gca_status));
        }

        UNLOCK_AND_FREE(device_list_mem_tag);
    } while (0);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PerformProximityCheckForAllDevices",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ProcessProximityRetestDevice
 *  Description   : This function will be called to perform the proximity check request
 *                  by PXM.
 *
 *  Parameters    : [IN]: pxm_req_data
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessProximityRetestDevice(UBYTE *payload, ULONG payload_length)
{
    unsigned int bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;
    UBYTE device_id[VGDRM_DEVICE_ID_LENGTH] = {0};

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityRetestDevice",
           "Entry"));
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityRetestDevice",
           "Payload Length: [%d]", payload_length));
    do
    {
        ExtractDescHeader(payload, (unsigned int *)&bytes_processed, &desc_tag, &desc_len);

        PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityRetestDevice",
               "desc_tag: [%d] desc_len: [%d]", desc_tag, desc_len));
        switch (desc_tag)
        {
            case PXM_DEVICE_NAME_DESC_TAG:
                if (0 == desc_len)
                {
                    /* This means that request is for re-testing all devices. */
                    PerformProximityCheckForAllDevices();
                }
                else
                {
                    if (desc_len > VGDRM_DEVICE_ID_LENGTH)
                    {
                        /* This is an Error scenario. PXM has passed an invalid device_id*/
                        PXM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ProcessProximityRetestDevice",
                             "Error scenario. PXM has passed an invalid device_id"));
                        break;
                    }
                    memcpy(device_id, &payload[bytes_processed], desc_len);
                    PerformProximityCheck(device_id, desc_len);
                }
                break;
            case PXM_RETEST_RATE_DESC_TAG:
                break;
            default:
                PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityRetestDevice",
                    "Payload Unexpected TAG from PXM"));
                break;
        }
        bytes_processed += desc_len;
    }while(bytes_processed < payload_length);

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessProximityRetestDevice",
           "Exit"));
}

/******************************************************************************
 *
 *  Function Name : ConvertPXMTestStatusFromSAC4SessionStatus
 *  Description   : This function converts the SAC4 session status to PXM RTT status.
 *
 *  Parameters    :  [IN]: status_flag
 *
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE ConvertPXMTestStatusFromSAC4SessionStatus(ULONG status_flag)
{
    UBYTE pxm_status = PXM_STATUS_FAIL;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ConvertPXMTestStatusFromSAC4SessionStatus", "Session status=%d",
                    status_flag));

    if (VGC_DRM_SESSION_STATUS_FLAGS_OK == status_flag)
    {
        pxm_status = PXM_STATUS_OK;
    }
    else if ((VGC_DRM_SESSION_STATUS_FLAGS_OK|VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR) == status_flag)
    {
        /* Session was successfully created but RTT is too long. That's why SESSION_OK with TIMEOUT_ERROR 
                 This indicates that there was a problem with respect to pinging time - BAD_TIMING */
        pxm_status = PXM_STATUS_BAD_TIMING;
    }
    else
    {
        pxm_status = PXM_STATUS_FAIL;
    }

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ConvertPXMTestStatusFromSAC4SessionStatus", "PXM RTT status=%d",
                    pxm_status));

    return pxm_status;
}

/******************************************************************************
 *
 *  Function Name : ReportProximityTestStatus
 *  Description   : This function will be called to report the proximity check status
 *                  to PXM.
 *
 *  Parameters    : [IN]: status_flag
 *                  [IN]: drm_device_id
 *                  [IN]: device_id_len
 *                  [IN]: proximity_info
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void ReportProximityTestStatus(ULONG status_flag, UBYTE *drm_device_id, UBYTE device_id_len,
    PROXIMITY_CHECK_INFO *proximity_info)
{
    ULONG bytes_processed = 0;
    UBYTE ptr_pxm_desc_info[DEVICE_NAME_DESC_SIZE + PROXIMITY_DESCRIPTOR_SIZE] = {0};
    ULONG status = PXM_STATUS_FAIL;

    if (NULL != ptr_pxm_desc_info)
    {
        FormDescriptor(PXM_DEVICE_NAME_DESC_TAG, device_id_len,
            ptr_pxm_desc_info, drm_device_id, &bytes_processed);

        ptr_pxm_desc_info[bytes_processed++] = PXM_PROXIMITY_TEST_STATUS_DESC_TAG;
        ptr_pxm_desc_info[bytes_processed++] = PROXIMITY_DESC_TAG_SIZE;

        ptr_pxm_desc_info[bytes_processed++] = ConvertPXMTestStatusFromSAC4SessionStatus(status_flag);

        ConvertBigEndienUShortToTwoBytes(&ptr_pxm_desc_info[bytes_processed], (unsigned short *)&proximity_info->last_rtt);
        bytes_processed += 2;

        ConvertBigEndienULongToFourBytes(&ptr_pxm_desc_info[bytes_processed], &proximity_info->last_try_time);
        bytes_processed += 4;

        PrintDescriptorData(ptr_pxm_desc_info, bytes_processed);

        status = PXM_ReportProximityTestStatus((unsigned char *)ptr_pxm_desc_info, bytes_processed);

        PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ReportProximityTestStatus", "PXM_ReportProximityTestStatus()  status: %d",
                status));
    }
}

/******************************************************************************
 *
 *  Function Name : PrintDescriptorData
 *  Description   :
 *
 *  Parameters    :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void PrintDescriptorData(UBYTE *desc_data, ULONG desc_list_length)
{
#ifdef ENABLE_PXM_DBG
    USHORT idx = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintDescriptorData","Data:")) ;
    for(idx = 0 ; idx < desc_list_length ; idx++)
    {
        if (idx%16 == 0)
            printf("\n");

        printf("%02x ", desc_data[idx]);
    }
    printf("\n");
#endif /*ENABLE_PXM_DBG*/
}

/******************************************************************************
 *
 *  Function Name : GenericNotificationClbk
 *  Description   : This function will be called from PXM for the following purposes.
 *                   1) Specify list of devices to be retested.
 *                   2) Set the retest rate of the proximity check for the device.
 *                   3) Notifies if proximity functionality has to be activated or
 *                      deactivated
 *
 *  Parameters    : [IN]: notification_type
 *                  [IN]: payload
 *                  [IN]: payload_length
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void GenericNotificationClbk(unsigned int notification_type, unsigned char *payload,
    unsigned long payload_length)
{
    STATUS status = OK;
    ULONG event_id = 0;

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GenericNotificationClbk",
           "-> Entry notification_type=%u", notification_type));

    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GenericNotificationClbk",
           "-> Entry payload: [%x] payload_length = [%u]", payload, payload_length));

    if ((NULL != payload) && (payload_length > 0))
    {
        switch (notification_type)
        {
        case PXM_GENERIC_NOTIFICATION_DEVICE_RETEST:
            /* Call the DRM API to trigger the Proximit check */
            event_id = CA_EV_PXM_DEVICE_RETEST_EVENT;
            break;

        case PXM_GENERIC_NOTIFICATION_ACTIVITY_STATUS:
            /* Activate/Deactivate the Feature */
            event_id = CA_EV_PXM_ACTIVITY_STATUS_EVENT;
            break;

        default:
            status = NOT_OK;
            break;
        }

        if (OK == status)
        {
            status = (STATUS)SendCasmEvent(event_id, payload,
                payload_length);
            if (OK != status)
            {
                PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "GenericNotificationClbk", "SendCasmEvent failed status=%d!!!",
                        status));
            }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : NotifyDeviceDiscoveryStatusClbk
 *  Description   : This is the CB function to be called from Navigator module as
 *                  and when any device goes up/down on the network.
 *
 *  Parameters    : [IN]: discovery_session_handle
 *                  [IN]: device_number
 *                  [IN]: ntfy_type
 *                  [IN]: api_type
 *                  [IN]: upnp_error_code
 *
 *  Returns       : NAV_API_STATUS
 *
 ******************************************************************************/
static NAV_API_STATUS NotifyDeviceDiscoveryStatusClbk(
                                NAV_OPERATION_HANDLE discovery_session_handle,
                                NAV_ULONG device_number,
                                NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                NAV_API_TYPE api_type,
                                NAV_USHORT upnp_error_code)
{
    CA_PL_GENERIC_NAV_EVENT pl_discovery_info = {0};
    STATUS status = NOT_OK;

    pl_discovery_info.pl_data.discovery_status_info.discovery_session_handle = discovery_session_handle;
    pl_discovery_info.pl_data.discovery_status_info.device_number = device_number;
    pl_discovery_info.pl_data.discovery_status_info.ntfy_type = ntfy_type;
    pl_discovery_info.event_type = EVENT_TYPE_DEVICE_NOTIFICATION;

    status = (STATUS)SendCasmEvent(CA_EV_SEND_GENERIC_NAV_EVENT, &pl_discovery_info,
        sizeof(CA_PL_GENERIC_NAV_EVENT));
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NotifyDeviceDiscoveryStatusClbk",
           "<- Exit status=%u", status));

    return ((status == OK) ? NAV_STATUS_OK : NAV_STATUS_NOT_OK);
}

/******************************************************************************
 *
 *  Function Name : DeviceDiscoveryObserverClbk
 *  Description   : This is the CB function to be called from Navigator module as
 *                  and when any discovery session is created or destroyed.
 *
 *  Parameters    : [IN]: discovery_session_handle
 *                  [IN]: device_type_monitored
 *                  [IN]: disc_session_status
 *
 *  Returns       : NAV_API_STATUS
 *
 ******************************************************************************/
static NAV_API_STATUS DeviceDiscoveryObserverClbk(
                                    NAV_OPERATION_HANDLE discovery_session_handle,
                                    NAV_DEVICE_MONITORED device_type_monitored,
                                    NAV_DISC_SESSION_STATUS disc_session_status)
{
    STATUS status = NOT_OK;
    CA_PL_GENERIC_NAV_EVENT pl_observer_params = {0};

    pl_observer_params.event_type = EVENT_TYPE_DISCOVERY_OBSERVER;
    pl_observer_params.pl_data.discovery_observer_params.discovery_session_handle = discovery_session_handle;
    pl_observer_params.pl_data.discovery_observer_params.device_type_monitored = device_type_monitored;
    pl_observer_params.pl_data.discovery_observer_params.disc_session_status = disc_session_status;

    status = (STATUS)SendCasmEvent(CA_EV_SEND_GENERIC_NAV_EVENT, &pl_observer_params,
        sizeof(CA_PL_GENERIC_NAV_EVENT));
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeviceDiscoveryObserverClbk",
           "<- Exit status=%u", status));

    return ((status == OK) ? NAV_STATUS_OK : NAV_STATUS_NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : DRMSessionStatusClbk
 *  Description   : Adds new session object to the session list f_sac_session_data
 *
 *  Parameters    : [IN]: new_session_object - Object to be added to the list
 *  Changes       : f_sac_session_data grows
 *  Returns       : void
 *
 ******************************************************************************/
static void DRMSessionStatusClbk(SAC_SESSION_HANDLE session_handle,
                        VGDRM_CLIENT_SAC_STATUS sac_status)
{
    STATUS post_status = NOT_OK;
    CA_PL_GENERIC_DRM_EVENT update_pld = {0};

    update_pld.sac_status = sac_status;
    update_pld.session_handle = session_handle;

    post_status = (STATUS)SendCasmEvent(CA_EV_SEND_GENERIC_DRM_EVENT, &update_pld, sizeof(CA_PL_GENERIC_DRM_EVENT));
    PXM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- DRMSessionStatusClbk", "Exit status=%u", post_status));
}

/*******************************************************************************
 *
 *  Function Name : SessionPropertyClbk
 *  Description   : Dummy callback function.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static NAV_API_STATUS SessionPropertyClbk(NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested)
{
    PXM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "-> SessionPropertyClbk",
            "Callback recieved !!!!!"));
    return NAV_STATUS_NOT_OK;
}

