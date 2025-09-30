/*****************************************************************************\
    Copyright (c) Synamedia Limited 2019
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited. 
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"
#include "string.h"

/* project include files */
#include "atmlib_mpl_disk_man.h"
#include "systemconfig.h"
#include "deviceman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define CAMPAIGN_DB_STORAGE_TYPE_RAM    1
#define CAMPAIGN_DB_STORAGE_TYPE_HDD    2

#define DEFAULT_PARTITION_NAME			"DATA"
#define DEFAULT_CAMPAIGN_DB_STORAGE_TYPE	CAMPAIGN_DB_STORAGE_TYPE_HDD

#define CONFIG_FILE_SECTION_NAME		"ATM_MPL_CAT_DB_FILE_CONFIGURATION"
#define CONFIG_FILE_PARTITION_NAME_KEY		"PARTITION_NAME"
#define CONFIG_FILE_CAMPAIGN_DB_STORAGE_TYPE    "CAMPAIGN_DB_STORAGE_TYPE"

#define DISKMAN_CLIENT_NAME             "ATM"

#define MAX_PARTITION_NAME_LENGTH		64U

typedef struct ATMLIB_MPL_DISK_INFO_
{
    XINIT_USER_HANDLE       xtv_user_handle;
    DEVICEMAN_CLIENT_HANDLE xtv_deviceman_handle;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE xtv_device_handle;
    uint16_t                command_tag;
    bool deviceman_ack;
    bool stop_ack;
} ATMLIB_MPL_DISK_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool IsInit = false;
static uint8_t		  DiskmanPartitionName[MAX_PARTITION_NAME_LENGTH];
static DISK_MAN_DiskStateListener DiskStateListener;
static int32_t DiskRefCounter;
static ATMLIB_MPL_DISK_INFO f_disk_info;
static int campaignDBStorageType;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void ReadPartitionNameFromConfigFile(uint8_t	*partition_name);
static XSTATUS DiskManDoInitProcess(void);
static XSTATUS DiskManDeviceModeCallback(
                                                XINIT_MODE_BITMASK  mode,
                                                XULONG              user_data);
static XSTATUS DiskManDeviceStopCallback(
                                                XULONG  device_handle,
                                                XINIT_STOP_DEVICE_REASON reason,
                                                XULONG user_data);
static void DiskManPowerStateCallback(void * client_data,
                                             XLONG  event_data_1,
                                             XLONG  event_data_2);
static XSTATUS DiskManAcknowledgeDiskSuspend(void);
static XSTATUS DiskManAcknowledgeDiskStop(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_FS_GetMountPoint( const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize )
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_FS_GetMountPoint)
    SYSTEM_STATUS status = ATMLIB_MPL_DISK_MAN_STATUS_OK;

    ATM_LOG_FN_ENTRY();
    ATM_LOG_LOW_REPORT_2("Start - DB Partition: %s CMP DB Storage type: %d", (char*) partition,campaignDBStorageType);

    if(campaignDBStorageType == CAMPAIGN_DB_STORAGE_TYPE_RAM)
    {
        if(strcmp((char*)partition,"DATA") == 0)
        {
            /*Provide the path including File system Identifier - This will be used in DBENGINE while opening db file*/
            strcpy((char*)mountPoint, "unix:///tmp");
        }
    }
    else
    {
        if(strcmp((char*)partition,"DATA") == 0)
        {
            /*Provide the path including File system Identifier - This will be used in DBENGINE while opening db file*/
            strcpy((char*)mountPoint, "xfs://");
        }
    }

    if(strcmp((char*)partition,"TEMP") == 0)
    {
        /*Provide tmp path - This will be used for campaign data cache file operations*/
        strcpy((char*)mountPoint, "/tmp");
    }

    ATM_LOG_LOW_REPORT_1("DB mount point is: %s", (char*) mountPoint);

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Init(DISK_MAN_DiskStateListener listener_func)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_Init)
    SYSTEM_STATUS status;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE_P(IsInit, false ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

    ReadPartitionNameFromConfigFile(DiskmanPartitionName);

    status = DiskManDoInitProcess();
    ATM_XERR_CHECK_RAISE_P(status, X_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);

    DiskStateListener=listener_func;
    status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
    IsInit = true;
    DiskRefCounter=0;

    ATM_EXIT_POINT
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_Term)
    SYSTEM_STATUS status;
    XSTATUS       xstatus;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

    DiskStateListener=NULL;
    xstatus = XINIT_UnregisterCommandFuncs(f_disk_info.xtv_user_handle);
    ATM_XDEBUG_CHECK_P(xstatus, X_OK);

    xstatus = DEVICEMAN_UnregisterClient(f_disk_info.xtv_deviceman_handle);
    ATM_XDEBUG_CHECK_P(xstatus, X_OK);

    status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
    IsInit = false;

    ATM_EXIT_POINT
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_GetDirtyFlag(bool * is_dirty)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_GetDirtyFlag)
    SYSTEM_STATUS status = ATMLIB_MPL_DISK_MAN_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("Start");

    /* Respective evo mw is not available. So assigned default value */
    *is_dirty = true;
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskRequest(bool requested)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_DiskRequest)
    SYSTEM_STATUS status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
    XSTATUS       xstatus;
    DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;

    ATM_LOG_LOW_REPORT_0("Start");

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

    if(campaignDBStorageType == CAMPAIGN_DB_STORAGE_TYPE_RAM)
    {
        return status;
    }
    xstatus = DEVICEMAN_SetClientPowerNeed(f_disk_info.xtv_deviceman_handle,E_DEVICEMAN_DEVICE_DISK1,requested );
    ATM_XERR_CHECK_RAISE_P(xstatus, X_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);

    if(requested == TRUE)
    {
        xstatus = DEVICEMAN_GetPowerState(E_DEVICEMAN_DEVICE_DISK1, &powerState);
        ATM_XERR_CHECK_RAISE_P(xstatus, X_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);

        if(E_DEVICEMAN_POWER_STATE_ON != powerState)
        {
            xstatus = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1,E_DEVICEMAN_POWER_STATE_ON );
            ATM_XERR_CHECK_RAISE_P(xstatus, X_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
        }
    }
    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(bool *is_disk_active)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_IsDiskInActiveState)
    SYSTEM_STATUS status;
    XSTATUS       xstatus = XSTATUS_OK;
    XINIT_MODE_BITMASK            mode;
    XUSHORT                       nConnectedDevicesNum = 0;
    XDEVMAN_LOGICAL_DEVICE_HANDLE phConnectedDevices;

    ATM_LOG_LOW_REPORT_0("Start.");

    *is_disk_active=false;
    ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

#ifdef FEATURE_DAI_XTV_TMPFS
    xstatus = XDEVMAN_GetConnectedDevices(
                    E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM,
                    &phConnectedDevices,
                    &nConnectedDevicesNum);
#else /* FEATURE_DAI_XTV_TMPFS */
    xstatus = XDEVMAN_GetConnectedDevices(
                    E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,
                    &phConnectedDevices,
                    &nConnectedDevicesNum);
#endif /* FEATURE_DAI_XTV_TMPFS */

    /*TODO - Based on project specific, external disk type should be checked for status */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XINIT_GetCurrentMode(&mode);

        /*lint -save -e655 */
        if ((mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR) && (XSTATUS_OK == xstatus))
        /*lint -restore */
        {
            *is_disk_active   = true;
            status            = ATMLIB_MPL_DISK_MAN_STATUS_OK;
            ATM_LOG_LOW_REPORT_0("Disk in active state");
        }
        else
        {
            status            = ATMLIB_MPL_DISK_MAN_STATUS_ERROR;
            ATM_LOG_LOW_REPORT_0("Disk in error state");
        }
    }

    ATM_EXIT_POINT
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete)
    SYSTEM_STATUS status;

    ATM_LOG_LOW_REPORT_0("Start.");

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

    if((true == f_disk_info.deviceman_ack) && (E_ATMLIB_MPL_DISK_MAN_STATE_SUSPEND_DISK_ACCESS == disk_state))
    {
        DiskManAcknowledgeDiskSuspend();
    }
    else if((true == f_disk_info.stop_ack) && (E_ATMLIB_MPL_DISK_MAN_STATE_RELEASE_DISK_ACCESS == disk_state))
    {
        DiskManAcknowledgeDiskStop();
    }

    status = ATMLIB_MPL_DISK_MAN_STATUS_OK;

    ATM_EXIT_POINT
    return(status);
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[out] partition_name 
    @return  None
*/
static void ReadPartitionNameFromConfigFile(uint8_t	*partition_name)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(ReadPartitionNameFromConfigFile)
    SYSTEM_STATUS       status;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            len = MAX_PARTITION_NAME_LENGTH;

    ATM_LOG_FN_ENTRY();
    /* Open config file */
    status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Get partition name */
        status = SYSTEMCONFIG_GetStringValue(file_handle, CONFIG_FILE_SECTION_NAME, CONFIG_FILE_PARTITION_NAME_KEY, 
                                             &len, (char*)partition_name);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CONFIG_FILE_SECTION_NAME, CONFIG_FILE_PARTITION_NAME_KEY, status);
            strncpy((char*)partition_name, DEFAULT_PARTITION_NAME, MAX_PARTITION_NAME_LENGTH);
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              CONFIG_FILE_SECTION_NAME,
                                              CONFIG_FILE_CAMPAIGN_DB_STORAGE_TYPE,
                                              &campaignDBStorageType);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read CAMPAIGN DB STORAGE TYPE from config, using default");
            campaignDBStorageType = DEFAULT_CAMPAIGN_DB_STORAGE_TYPE;
        }

        /* Close config file */
        status = SYSTEMCONFIG_CloseFile(file_handle);
        ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
    }
    else
    {   /* set the Default values */
        ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
        strncpy((char*)partition_name, DEFAULT_PARTITION_NAME, MAX_PARTITION_NAME_LENGTH);
        campaignDBStorageType = DEFAULT_CAMPAIGN_DB_STORAGE_TYPE;
    }
}

static XSTATUS DiskManDoInitProcess(void)
{
    XSTATUS             status       = X_OK;
    XINIT_COMMAND_FUNCS command_function    = {0};

    ATM_DEBUG_DEFINE_FUNC(DiskManDoInitProcess)

    ATM_LOG_LOW_REPORT_0("Start");

    do
    {
        /*Registering the callback function to get the notification
         * like XINIT_MODE_LIVE_ONLY, XINIT_MODE_FULL_PVR */
        command_function.entering_mode_func = DiskManDeviceModeCallback;

        /*Registering callback to get XTV notification for device disconnection before safe removal viz. E_XSTOP_REASON_ORDERLY_DISCONNECTION*/
        command_function.stop_device_activity_func = DiskManDeviceStopCallback;

        status = XINIT_RegisterCommandFuncs((XCHAR*)DiskmanPartitionName, command_function, 0, &f_disk_info.xtv_user_handle);
        if (X_OK != status )
        {
            ATM_LOG_WARNING_1("XINIT_RegisterCommandFuncs Failed - status = %d",status);
            break;
        }

        /*Devman register to get the HDD spin up and Spin down notification*/
        status = DEVICEMAN_RegisterClient ((XCHAR*)DISKMAN_CLIENT_NAME,
                                            F_DEVICEMAN_CLIENT_NOTIFY_DEVICE((int)E_DEVICEMAN_DEVICE_DISK1),
                                            DiskManPowerStateCallback,
                                            (void*)0, &f_disk_info.xtv_deviceman_handle);
        if (X_OK != status )
        {
            ATM_LOG_WARNING_1("DEVICEMAN_RegisterClient Failed - status = %d",status);
            break;
        }
    }while(false);

    return(status);
}

/*****************************************************************************
 *  Function Name : DiskManDeviceStopCallback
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
static XSTATUS DiskManDeviceStopCallback(
                                                XULONG  device_handle,
                                                XINIT_STOP_DEVICE_REASON reason,
                                                XULONG user_data)
{
    XSTATUS                  status = XSTATUS_ASYNCHRONOUS;
    ATMLIB_MPL_DISK_MAN_STATE disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_NONE;

    ATM_DEBUG_DEFINE_FUNC("DiskManDeviceStopCallback")
    ATM_LOG_LOW_REPORT_0("Start");


    /*avoid pclint*/
    user_data = user_data;

    if (reason == (XINIT_STOP_DEVICE_REASON)E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION)
    {
        ATM_LOG_LOW_REPORT_1("stop reason:%d",reason);
        f_disk_info.xtv_device_handle = device_handle;
        f_disk_info.stop_ack          = true;
        disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_IDLE;
    }

    /* Notify event to ATMlib */
    if (DiskStateListener!=NULL) 
    {
        DiskStateListener(disk_state);
    }

    return status;
}

/*****************************************************************************
 *  Function Name : DiskManPowerStateCallback
 *****************************************************************************/
 /*!
 *  \brief       The deviceman calbback notifying the power state and the disk suspend.
 *
 * \param[in]
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  ATMLIB_MPL_DISK_MAN_STATUS_OK - Request executed successfully.
 *                  ATMLIB_MPL_DISK_MAN_STATUS_ERROR - Invalid parameter.
 *
 *****************************************************************************/
static void DiskManPowerStateCallback(void * client_data,
                                             XLONG  event_data_1,
                                             XLONG  event_data_2)
{
    XNOTIFY_PAYLOAD         payload     = {0};
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;
    XINIT_MODE_BITMASK      mode  = 0;
    XSTATUS                 status = XSTATUS_OK;
    XULONG temp_storage_state;
    ATMLIB_MPL_DISK_MAN_STATE disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_NONE;

    ATM_DEBUG_DEFINE_FUNC("DiskManPowerStateCallback")
    ATM_LOG_LOW_REPORT_0("Start");

    /* To remove PCLINT warning */
    client_data = client_data;

    notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);

    ATM_LOG_LOW_REPORT_1("Notify type = %d",notify_type);

    if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
        /*lint -save -e704 */
        payload.result.unsigned_short_val [0] =
                (XUSHORT)DEVICEMAN_NOTIFY_POWER_STATE (event_data_1,event_data_2);
        payload.result.unsigned_short_val [1] =
                (XUSHORT)DEVICEMAN_NOTIFY_DEVICE (event_data_1, event_data_2);
        /*lint -restore */

        ATM_LOG_LOW_REPORT_1("power state %d",payload.result.unsigned_short_val [0]);

        /*These events says the disk is going for a spin up or down*/
        switch (payload.result.unsigned_short_val [0])
        {
            case E_DEVICEMAN_POWER_STATE_OFF:
                disk_state              = E_ATMLIB_MPL_DISK_MAN_STATE_IDLE;
            break;

            case E_DEVICEMAN_POWER_STATE_ON:
               disk_state              = E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE;
            break;

            case E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF:
                disk_state              = E_ATMLIB_MPL_DISK_MAN_STATE_IDLE_PENDING;
            break;
            default: break;
        }
    }
    else if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
    {
        /* This is given when the format is selected by user. Deviceman requests all the
         * client to stop all the disk activity. This requires acknowledgement to the devman after
         * processing the suspend request internally*/
        f_disk_info.command_tag = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
        disk_state              = E_ATMLIB_MPL_DISK_MAN_STATE_SUSPEND_DISK_ACCESS;
        f_disk_info.deviceman_ack             = true;
    }
    else if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_RELEASE_DISK)
    {
        f_disk_info.command_tag = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
        disk_state              = E_ATMLIB_MPL_DISK_MAN_STATE_RELEASE_DISK_ACCESS;
        f_disk_info.deviceman_ack             = true;
    }

    /* Notify event to ATMlib */
    if (DiskStateListener!=NULL) 
    {
        DiskStateListener(disk_state);
    }
}

/*****************************************************************************
 *  Function Name : DiskManDeviceModeCallback
 *****************************************************************************/
 /*!
 *  \brief          Callback function to get Entering Mode notification from XTV
 *
 * \param[in]
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  ATMLIB_MPL_DISK_MAN_STATUS_OK - Request executed successfully.
 *                  ATMLIB_MPL_DISK_MAN_STATUS_ERROR - Invalid parameter.
 *
 *****************************************************************************/
static XSTATUS DiskManDeviceModeCallback(
                                                XINIT_MODE_BITMASK  mode,
                                                XULONG              user_data)
{
    XSTATUS                  status = XSTATUS_OK;
    ATMLIB_MPL_DISK_MAN_STATE disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_NONE;

    ATM_DEBUG_DEFINE_FUNC("DiskManDeviceModeCallback")
    ATM_LOG_LOW_REPORT_0("Start");

    /*avoid pclint*/
    user_data = user_data;
    /*lint -save -e655 */
    if (mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR)
    /*lint -restore */
    {
        disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE;
        ATM_LOG_LOW_REPORT_1("storage state:%d",mode);
    }

    /* Notify event to ATMlib */
    if (DiskStateListener!=NULL) 
    {
        DiskStateListener(disk_state);
    }

    return status;
}


/*****************************************************************************
 *  Function Name : DiskManAcknowledgeDiskSuspend
 *****************************************************************************/
 /*!
 *  \brief          This function calls the XTV functionn to acknowledge the suspend
 *                  event.
 *
 * \param[in]
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  ATMLIB_MPL_DISK_MAN_STATUS_OK - Request executed successfully.
 *                  ATMLIB_MPL_DISK_MAN_STATUS_ERROR - Invalid parameter.
 *
 *****************************************************************************/
static XSTATUS DiskManAcknowledgeDiskSuspend(void)
{
    XSTATUS         status = XSTATUS_OK;

    ATM_DEBUG_DEFINE_FUNC("DiskManAcknowledgeDiskSuspend")
    ATM_LOG_LOW_REPORT_0("Start");


    /* Notifying to XTV about suspend */
    ATM_LOG_LOW_REPORT_0("Notifying XTV for suspend.");

    status = DEVICEMAN_CommandStatusCallback(
                                f_disk_info.xtv_deviceman_handle,
                                f_disk_info.command_tag,
                                (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);
    f_disk_info.deviceman_ack          = false;

    if(XSTATUS_OK != status )
    {
        ATM_LOG_LOW_REPORT_1("Acknowledging the suspend call failed, status %d", status);
    }

    return status;
}

/*****************************************************************************
 *  Function Name : DiskManAcknowledgeDiskStop
 *****************************************************************************/
 /*!
 *  \brief          This function calls the XTV functionn to acknowledge the Disconnect
 *                  event. (during safe removal of disk)
 *
 * \param[in]
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  ATMLIB_MPL_DISK_MAN_STATUS_OK - Request executed successfully.
 *                  ATMLIB_MPL_DISK_MAN_STATUS_ERROR - Invalid parameter.
 *
 *****************************************************************************/
static XSTATUS DiskManAcknowledgeDiskStop(void)
{
    XSTATUS         status = XSTATUS_OK;

    ATM_DEBUG_DEFINE_FUNC("DiskManAcknowledgeDiskStop")
    ATM_LOG_LOW_REPORT_0("Start");

    /* Acknowledge to XTV about disk stop */
    ATM_LOG_LOW_REPORT_0("Notifying XTV for stop.");

    status = DEVICEMAN_CommandStatusCallback(
                                f_disk_info.xtv_deviceman_handle,
                                f_disk_info.command_tag,
                                (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);

    XINIT_ClientStoppedDevice(f_disk_info.xtv_user_handle, f_disk_info.xtv_device_handle, XSTATUS_OK);
    f_disk_info.xtv_device_handle = 0xff;
    f_disk_info.stop_ack          = false;

    if(XSTATUS_OK != status )
    {
        ATM_LOG_LOW_REPORT_1("Acknowledging the stop call failed, status %d", status);
    }

    return status;
}

