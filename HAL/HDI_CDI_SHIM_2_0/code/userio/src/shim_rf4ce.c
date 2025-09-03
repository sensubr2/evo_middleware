/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_rf4ce.c
 *  Author              :  Bibin Baby
 *  Originated          :
 *
 *  Description         :  Implementation of REMOTE (RF) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  5-2-2015   $
 *******************************************************************************/

/* ULive02379169: RF4CE Driver Integration in SHIM */
/* ULive02390596: Handling Pending Status in SHIM (Incorrect PIN) */

#include "shim_usrio_priv.h"
#include "shim_output.h"
#include "hdishim_common.h"
#include "shim_debug.h"
#include "hdishim_rf4ce.h"


/******************************************************************************
 *  Variable declaration
 ********************************************************************************/
/* For debugging purpose, if we are interested in printing the key pressed, we can do so by
   using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1. If this flag is set,
   then key_Debug_State will be set to TRUE during UIOInit*/

#define CDI_OK 0
#define INVALID_PAN_ID        -1
#define INVALID_HANDLE        -1
#define SADDR_EXT_LEN          8    /* The IEEE Address is 8 bytes in length */
#define KEY_RF_BUF_SIZE       32    /* Number of values/key event structures read from the ZRC device in one go*/
#define MSO_BUFFER_LEN        32    /* MSO Buffer Size for reading MSO Data */
#define MAX_GENERATED_NUMBER  999   /* Maximum Random Number Generated for MSO Pairing */

#define RF4CE_DEVICE_PATH "/dev/nds/rf4ce/control"
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
#define RF4CE_HID_DEVICE_PATH "/dev/nds/rf4ce/hidinput"
#endif

static ULONG f_oldest_handle = INVALID_HANDLE;
static ULONG f_newest_handle;
static ULONG f_current_handle;
static int f_current_profile;
#ifdef USR_IO_RF_REMOTE_SUPPORTED
static enum RF_PAIRING_STATES f_pairing_state;
#endif /*USR_IO_RF_REMOTE_SUPPORTED*/

extern int    numKeysPressed;
extern bool  keyDown;
extern ULONG       hdiKey;
extern ULONG       *pPayload;
extern char        hdiKey_string[USR_O_STR_LEN];
extern void SHIM_BlinkCommandLED();

#ifdef USR_IO_RF_REMOTE_SUPPORTED
SHIM_USERIO_RF_DEVICE gRFRemote;
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
extern OS_EVENT *irkey_sem;
extern bool g_fe_locked;
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/

HDI_STATUS OpenRFControlDevice(void);
HDI_STATUS OpenRFZRCDevice(void);
HDI_STATUS OpenRFMSODevice(void);
HDI_STATUS SHIM_GetRFControlDeviceEvents(void);
HDI_STATUS CloseRFDevice(void);
HDI_STATUS SHIM_ProcessMSOEvent(void);
void processRFKey(int *poll_timer);
static int SHIM_RFGetNewAndOldIndex(bool new_handle);
static void SHIM_RFUpdateNewAndOldHandles(bool new_handle,bool increment);
static HDI_STATUS SHIM_MapValidationResult(uint8_t result, HDI_RF4CE_DEVICE_PAIRING_STATUS* pairing_status);
static HDI_STATUS SHIM_MapValidationError(uint32_t events, HDI_RF4CE_DEVICE_PAIRING_STATUS* pairing_status);
static HDI_STATUS SHIM_RF_GetPairingValidationResult ( RF4CECtrlValidationResult *ValidationResult );
static int SHIM_RF_GetPairingTableInfo(
                        uint32_t                        total_pair,
                        RF4CECtrlPairedDeviceInfoEx2    *pairingdeviceInfo);
static void SHIM_RF_ProcessPairingKey(RF4CECtrlPairedDeviceInfoEx2 *pairingdeviceInfo);
static HDI_STATUS SHIM_RF_ProcessPairingSuccess(void);
static HDI_STATUS SHIM_RF_ProcessPairingError(uint32_t events);
static HDI_STATUS SHIM_RF_ProcessUnPaired(void);
static HDI_STATUS SHIM_RF_ProcessReset(void);
static bool SHIM_RF_IsMSOProfileSupported(void);
static int SHIM_RF_PopulatePairingInfo(void);
static HDI_STATUS SHIM_RF_ResetRF4CEDevice(SHIM_RF_CONTROL *controlDevice, BOOLEAN factoryReset);
static HDI_STATUS SHIM_RF_GetRFDeviceNetworkInfo(SHIM_RF_CONTROL *controlDevice);
static int32_t SHIM_RF_GetCurrentChannelNo (int32_t bkCh1, int32_t bkCh2);
static HDI_STATUS SHIM_RF_GetRFDeviceCapability(SHIM_RF_CONTROL *controlDevice);
static HDI_STATUS SHIM_RF_GetRFDeviceDiagnostics(SHIM_RF_CONTROL *controlDevice, RF4CECtrlGetDiagnostic *diagnosticsData);
static HDI_STATUS SHIM_RF_GetRFDeviceDiagnosticsCaps(SHIM_RF_CONTROL *controlDevice);
static HDI_STATUS SHIM_RF_OpenRFRemoteDevice();
static HDI_STATUS SHIM_RF_OpenRFControlDevice(SHIM_RF_CONTROL *controlDevice);
static int32_t SHIM_RF_GetRFDeviceFD(SHIM_RF_CONTROL *controlDevice);
static HDI_STATUS SHIM_RF_SubscribeRF4CEEvents();
static HDI_STATUS SHIM_RF_CloseRFRemoteDevices();
static HDI_STATUS SHIM_RF_CloseRFControlDevices();
static HDI_STATUS SHIM_RF_GetRF4CEDeviceLinkQuality(HDISHIM_RF4CECtrlLinkQuality * linkQuality);
#ifdef SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING
static HDI_STATUS SHIM_RF_RestrictMaxNumOfPairingDevices(void);
#endif
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
HDI_STATUS OpenRFHIDDevice(void);
HDI_STATUS SHIM_RF_GetHIDCapability(SHIM_RF_HID *hidDevice);
HDI_STATUS SHIM_RF_SetHIDAttributes(SHIM_RF_HID *hidDevice,RF4CEHIDInputAttributes *InputAttributes);
HDI_STATUS SHIM_RF_OpenHIDDevice(SHIM_RF_HID *hidDevice);
HDI_STATUS getHDI_HID_KeyValue(uint8_t direction,unsigned long *phdiKey);
void processHIDEvent(void);
HDI_STATUS processHIDScrollEvent(void *Gesture);
HDI_STATUS processHIDScrollAndHoldEvent(void *Gesture);
#endif



#ifdef RF_RCU_MSO_VALIDATION_SUPPORT

static long SHIM_RF_GenerateKeys(long max)
{
    unsigned long
        // max <= RAND_MAX < ULONG_MAX, so this is okay.
        num_bins = (unsigned long) max + 1,
                 num_rand = (unsigned long) RAND_MAX + 1,
                 bin_size = num_rand / num_bins,
                 defect   = num_rand % num_bins;

    long number;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    do {
        srand ( time(NULL) ); //added so we may get defferent values from rand()
        number = random();
    }
    // This is carefully written not to overflow
    while (num_rand - defect <= (unsigned long)number);

    // Truncated division is intentional
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"[RF] Generated Validation Key = %d \n",(number/bin_size));
    return (number/bin_size);
}

static HDI_STATUS SHIM_RF_SetPairingValidationResult( uint8_t result )
{
    HDI_STATUS retval=NOT_OK;
    OS_STATUS        os_status;
    int newest;
    RF4CECtrlValidationResult *ValidationResult;
    HDI_PL_RF4CE_DEVICE_PAIRING_STATUS pairing_status_payload;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    ValidationResult = (RF4CECtrlValidationResult *)malloc( sizeof(RF4CECtrlValidationResult));
    if(ValidationResult)
    {
        ValidationResult->result = result;
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Validation Result = %d\n",result);
        ValidationResult->device = (RF4CEIEEEAddress *)malloc( sizeof(RF4CEIEEEAddress));
        if (ValidationResult->device)
        {
            if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_VALIDATION_RESULT, (void *)ValidationResult) < 0)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_VALIDATION_RESULT Failed. errno = %d \n", errno);
            }
            else
            {
                if(ValidationResult->result == RF4CE_VALIDATION_SUCCESS)
                {
                    retval = OK;
                    f_pairing_state = USRIO_RF_PAIRING_SUCCESSFUL;
                }
                else if(ValidationResult->result == RF4CE_VALIDATION_COLLISION)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_VALIDATION_RESULT COLLISION");
                    pairing_status_payload.device_handle = f_newest_handle;
                    pairing_status_payload.pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_COLLISION;
                    os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_PAIRING_STATUS_EVENT, &pairing_status_payload,sizeof(HDI_PL_RF4CE_DEVICE_PAIRING_STATUS));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore failed. RF4CE_VALIDATION_COLLISION \n ");
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Validation: OSQPostToCore returned success %u\n");
                    }
                    newest = SHIM_RFGetNewAndOldIndex(TRUE);
                    memset(&gRFRemote.control_device.pairedRFRemote[newest],0,sizeof(SHIM_RF_REMOTE));
                    gRFRemote.control_device.pairedRFRemote[newest].rfRemoteHandle = INVALID_HANDLE;
                    SHIM_RFUpdateNewAndOldHandles(TRUE,FALSE);
                    f_current_handle = INVALID_HANDLE;
                    f_pairing_state = USRIO_RF_PAIRING_UNSUCCESSFUL;
                }
                else
                {
                    newest = SHIM_RFGetNewAndOldIndex(TRUE);
                    memset(&gRFRemote.control_device.pairedRFRemote[newest],0,sizeof(SHIM_RF_REMOTE));
                    gRFRemote.control_device.pairedRFRemote[newest].rfRemoteHandle = INVALID_HANDLE;
                    SHIM_RFUpdateNewAndOldHandles(TRUE,FALSE);
                    f_current_handle = INVALID_HANDLE;
                    f_pairing_state = USRIO_RF_PAIRING_UNSUCCESSFUL;
                }
            }
            free(ValidationResult->device);
            retval = OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Memory allocation Failed");
            free(ValidationResult);
        }
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Memory allocation Failed");
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

HDI_STATUS HDISHIM_RFSetPairingStatus( int remote_handle , USHORT validationResult )
{
    HDI_STATUS ret_val = OK;
    int pairing_status = -1;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"REMOTE_HANDLE = %d, RESULT = %d \n",remote_handle,validationResult);
    switch(validationResult)
    {
        case HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS:
            {
                pairing_status =  RF4CE_VALIDATION_SUCCESS;
            }
            break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_TIMEOUT:
            {
                pairing_status = RF4CE_VALIDATION_TIMEOUT;
            }
            break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_COLLISION:
            {
                pairing_status = RF4CE_VALIDATION_COLLISION;
            }
            break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_FAILURE:
            {
                pairing_status = RF4CE_VALIDATION_FAILURE;
            }
            break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_ABORT:
            {
                pairing_status = RF4CE_VALIDATION_ABORT;
            }
            break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_FULL_ABORT:
            {
                pairing_status = RF4CE_VALIDATION_FULL_ABORT;
            }
            break;
        default:
            {
                ret_val = NOT_OK;
            }
            break;
    }
    if ((validationResult >= HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS) && ( validationResult <= HDI_RF4CE_DEVICE_PAIRING_STATUS_FULL_ABORT))
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_SetPairingValidationResult %d \n",pairing_status);
        ret_val = SHIM_RF_SetPairingValidationResult( pairing_status );
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return ret_val;
}
#endif

/******************************************************************************
 * Function:      HDISHIM_RFStartScanForRemotes()
 * Inputs:        Profile Id - RF Profile to start scanning for,
 *                Pairing Timeout - Time within which User has to press Pairing
 *                Combination
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Start STB Scan for RF Remote in it's vicinity.
 ******************************************************************************/
HDI_STATUS HDISHIM_RFStartScanForRemotes ( int profile_id,int pairing_timeout )
{
    RF4CECtrlPairDevice pairingRequest;
    HDI_STATUS retval= NOT_OK;
    OS_STATUS os_status;
    int oldest = 0;
    uint32_t total_pair;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    if (( profile_id != -1)&&(pairing_timeout != -1))
    {
        f_current_profile = profile_id;
        pairingRequest.profileId = profile_id;
        pairingRequest.pairingTimeout = pairing_timeout;
        if( MAX_NUM_RF_REMOTES == 1)
            f_oldest_handle = f_newest_handle;
        if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair) < 0)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_NUM_PAIRED_DEVICES Failed. errno = %d ", errno);
        }
        else
        {
            if( total_pair >= MAX_NUM_RF_REMOTES )
            {
                oldest = SHIM_RFGetNewAndOldIndex(FALSE);
                if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd,RF4CE_CTRL_UNPAIR_DEVICE_EX,(gRFRemote.control_device.pairedRFRemote[oldest].pairedRFRemoteAddress)) < 0 )
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_UNPAIR_DEVICE_EX Failed. errno = %d\n", errno);
                }
                else
                {
                    gRFRemote.control_device.pairedRFRemote[oldest].rfRemoteHandle = INVALID_HANDLE;
                    SHIM_RFUpdateNewAndOldHandles(FALSE,TRUE);
                    if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_PAIR_DEVICE,(void *) &pairingRequest) < 0)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_PAIR_DEVICE Failed. errno = %d ", errno);
                    }
                    else
                    {
                        os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_INITIATE_PAIRING_EVENT, NULL,0);
                        if(os_status != OK)
                        {
                            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Pairing Initiated: OSQPostToCore returned %u\n", os_status);
                        }
                        else
                        {
                            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Pairing Initiated event posted to core\n");
                            f_pairing_state = USRIO_RF_PAIRING_INITIATED;
                            retval = OK;
                        }
                    }
                }
            }
            else
            {
                if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_PAIR_DEVICE,(void *) &pairingRequest) < 0)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_PAIR_DEVICE Failed. errno = %d ", errno);
                }
                else
                {
                    os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_INITIATE_PAIRING_EVENT, NULL,0);
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Pairing Initiated: OSQPostToCore returned %u\n", os_status);
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Pairing Initiated event posted to core\n");
                        f_pairing_state = USRIO_RF_PAIRING_INITIATED;
                        retval = OK;
                    }
                }
            }
        }
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Invalid Timeout or Profile ID \n");
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

/******************************************************************************
 * Function:      HDISHIM_RFGetCurrentActiveHandle()
 * Inputs:        none
 * Ouputs:        battery_level - RF Battery Level in Percentage
 * Returns:       HDI status code
 * Description:   Get the battery level in percentage for a particular Remote
 ******************************************************************************/
HDI_STATUS HDISHIM_RFGetCurrentActiveHandle(int profile_id, USHORT *remote_handle )
{
    HDI_STATUS retval = NOT_OK;
    int rval,total_pair = -1;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    if(remote_handle != NULL)
    {
        rval = USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"USERIO_RF_KEYS_IOCTL RF4CE_CTRL_GET_NUM_PAIRED_DEVICES failed");
        }
        else
        {
            *remote_handle = f_current_handle;
            retval = OK;
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}
/******************************************************************************
 * Function:      HDISHIM_RFGetBatteryLevel()
 * Inputs:        remote_handle - RF Remote Handle for which battery level is
 *                needed
 * Ouputs:        battery_level - RF Battery Level in Percentage
 * Returns:       HDI status code
 * Description:   Get the battery level in percentage for a particular Remote
 ******************************************************************************/
HDI_STATUS HDISHIM_RFGetBatteryLevel( int remote_handle,USHORT *battery_level )
{
    HDI_STATUS retval = NOT_OK;
    int rval,total_pair = -1;
    int indx = 0;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    if(battery_level != NULL)
    {
        rval = USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"USERIO_RF_KEYS_IOCTL RF4CE_CTRL_GET_NUM_PAIRED_DEVICES failed");
        }
        else
        {
            for(indx=0;indx<total_pair;indx++)
            {
                if(gRFRemote.control_device.pairedRFRemote[indx].rfRemoteHandle == remote_handle)
                {
                    *(battery_level) = gRFRemote.control_device.pairedRFRemote[indx].battery_level;
                    retval = OK;
                    break;
                }
            }
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

HDI_STATUS HDISHIM_RFGetNumPairedDevice(USHORT *num_remote)
{
    int i;
    HDI_STATUS retval = OK;

    if (NULL == num_remote)
    {
        return NOT_OK;
    }

    for (i = 0,*num_remote = 0; i < MAX_NUM_RF_REMOTES; i++)
    {
        if (gRFRemote.control_device.pairedRFRemote[i].rfRemoteHandle != INVALID_HANDLE)
        {
            (*num_remote) ++;
        }
    }
    return retval;
}

HDI_STATUS HDISHIM_RFGetPairedDeviceList(HDISHIM_RF_REMOTE *rf_remote,
                                         USHORT *num_remote)
{
    int dev_idx,pair_idx;
    HDI_STATUS retval = OK;

    if ((NULL == rf_remote) || (NULL == num_remote))
    {
        return NOT_OK;
    }

    for (dev_idx = 0,pair_idx = 0;dev_idx < MAX_NUM_RF_REMOTES;dev_idx++)
    {
        if (gRFRemote.control_device.pairedRFRemote[dev_idx].rfRemoteHandle != INVALID_HANDLE)
        {
            rf_remote[pair_idx].handle = gRFRemote.control_device.pairedRFRemote[dev_idx].rfRemoteHandle;
            memcpy((char *)rf_remote[pair_idx].address,
                gRFRemote.control_device.pairedRFRemote[dev_idx].pairedRFRemoteAddress,
                RF4CE_DEVICE_ADDRESS_LENGTH);

            pair_idx ++;
            if (*num_remote == pair_idx)
            {
                break;
            }
        }

        /* Assign number of remote filled */
        if (pair_idx != *num_remote)
        {
            *num_remote = pair_idx;
        }
    }
    return retval;
}

HDI_STATUS HDISHIM_RF_UnPairDevice(HDISHIM_RF_REMOTE *rf_remote)
{
    HDI_STATUS retval = NOT_OK;
    bool device_found = FALSE;
    int i;

    if (NULL == rf_remote)
    {
        return retval;
    }

    for (i = 0;i < MAX_NUM_RF_REMOTES;i++)
    {
        if ((rf_remote->handle == gRFRemote.control_device.pairedRFRemote[i].rfRemoteHandle) &&
            (0 == memcmp(rf_remote->address, gRFRemote.control_device.pairedRFRemote[i].pairedRFRemoteAddress, RF4CE_DEVICE_ADDRESS_LENGTH)))
        {
            device_found = TRUE;
        }
    }

    if (device_found == FALSE)
    {
        retval = PARAMETER_ERROR;
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"device not found\n");
    }
    else if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd,RF4CE_CTRL_UNPAIR_DEVICE_EX,rf_remote->address) < 0)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_UNPAIR_DEVICE_EX Failed. errno = %d\n", errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UnPairing Initiated");
        retval = OK;
    }
    return retval;
}

/******************************************************************************
 * Function:      SHIM_RF_GetPairingValidationResult()
 * Inputs:        Pointer to RF4CECtrlValidationResult
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Check Validation Status of RF Remote.
 ******************************************************************************/
static HDI_STATUS SHIM_RF_GetPairingValidationResult ( RF4CECtrlValidationResult *ValidationResult )
{
    HDI_STATUS retval = NOT_OK;
    ULONG device_handle_to_post;
    int newest;
    OS_STATUS os_status;
    HDI_PL_RF4CE_DEVICE_PAIRING_STATUS pairing_status_payload;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    if ( ValidationResult )
    {
        ValidationResult->device = (RF4CEIEEEAddress *)malloc( sizeof(RF4CEIEEEAddress));
        if (ValidationResult->device)
        {
            if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_VALIDATION_RESULT, (void *)ValidationResult) < 0)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_VALIDATION_RESULT Failed. errno = %d ", errno);
            }
            else
            {
                device_handle_to_post = f_newest_handle;
                if(ValidationResult->result == RF4CE_VALIDATION_SUCCESS)
                {
                    retval = OK;
                    f_pairing_state = USRIO_RF_PAIRING_SUCCESSFUL;
                }
                else if(ValidationResult->result == RF4CE_VALIDATION_PENDING)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_VALIDATION_RESULT Pending");
                }
                else
                {
                    newest = SHIM_RFGetNewAndOldIndex(TRUE);
                    memset(&gRFRemote.control_device.pairedRFRemote[newest],0,sizeof(SHIM_RF_REMOTE));
                    gRFRemote.control_device.pairedRFRemote[newest].rfRemoteHandle = INVALID_HANDLE;
                    SHIM_RFUpdateNewAndOldHandles(TRUE,FALSE);
                    f_current_handle = INVALID_HANDLE;
                    f_pairing_state = USRIO_RF_PAIRING_UNSUCCESSFUL;
                }
                retval = SHIM_MapValidationResult(ValidationResult->result, &pairing_status_payload.pairing_status);
                if(OK == retval)
                {
                    pairing_status_payload.device_handle = device_handle_to_post;
                    pairing_status_payload.pairing_status = pairing_status_payload.pairing_status;
                    os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_PAIRING_STATUS_EVENT, &pairing_status_payload,sizeof(HDI_PL_RF4CE_DEVICE_PAIRING_STATUS));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_PAIRING_TABLE_EX2 Failed. errno = %d ", errno);
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Validation: OSQPostToCore returned success %u\n");
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Unknown Validation Result 0x%X\n", ValidationResult->result);
                }
            }
            free(ValidationResult->device);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Memory allocation Failed");
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

/******************************************************************************
 * Function:      SHIM_MapValidationResult
 * Inputs:        Validation Result value
 * Ouputs:        RF Remote pairing status
 * Returns:       HDI status code
 * Description:   Maps Validation Status of RF Remote.
 ******************************************************************************/

static HDI_STATUS SHIM_MapValidationResult(uint8_t result, HDI_RF4CE_DEVICE_PAIRING_STATUS* pairing_status)
{
    HDI_STATUS ret_val = OK;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    switch(result)
    {
        case RF4CE_VALIDATION_SUCCESS:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS;
            }
            break;

        case RF4CE_VALIDATION_TIMEOUT:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_TIMEOUT;

            }
            break;

        case RF4CE_VALIDATION_COLLISION:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_COLLISION;
            }
            break;

        case RF4CE_VALIDATION_FAILURE:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_FAILURE;
            }
            break;

        case RF4CE_VALIDATION_ABORT:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_ABORT;

            }
            break;

        case RF4CE_VALIDATION_FULL_ABORT:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_FULL_ABORT;
            }
            break;

        case RF4CE_VALIDATION_PENDING:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_PENDING;
            }
            break;

        default:
            {
                ret_val = NOT_OK;
            }
            break;
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Validation Result = %x \n",result);
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return ret_val;
}

/******************************************************************************
 * Function:      SHIM_MapValidationError
 * Inputs:        Validation Error value
 * Ouputs:        RF Remote pairing Error status
 * Returns:       HDI status code
 * Description:   Maps Validation Error staus of RF Remote.
 ******************************************************************************/

static HDI_STATUS SHIM_MapValidationError(uint32_t events, HDI_RF4CE_DEVICE_PAIRING_STATUS* pairing_status)
{
    HDI_STATUS ret_val = OK;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    switch(events)
    {
        case RF4CE_CTRL_EVENT_PAIRING_DEVICE_NOT_FOUND:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_TIMEOUT;
            }
            break;

         case RF4CE_CTRL_EVENT_PAIRING_DUPLICATE_PAIR_FOUND:
             {
                 *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_DUPLICATE_PAIR_FOUND;
             }
             break;

        case RF4CE_CTRL_EVENT_PAIRING_MULTIPLE_DEVICES_FOUND:
            {
                *pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_MULTIPLE_DEVICE_FOUND;
            }
            break;

        default:
            {
                ret_val = NOT_OK;
            }
            break;
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Error Result = %x \n",events);
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return ret_val;
}

/******************************************************************************
 * Function:      SHIM_ProcessMSOEvent()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Process the MSO Event Received and calculate battery level.
 ******************************************************************************/
HDI_STATUS SHIM_ProcessMSOEvent()
{
    int voltage_level,battery_flag,rval,k,i = -1;
    uint32_t indx,total_pair,address_byte;
    HDI_STATUS retval = NOT_OK;
    bool found = TRUE;
    OS_STATUS os_status;
    RF4CEMSODataEvent mso_event;
    RF4CEMSODataTransfer mso_data;
    HDI_PL_RF4CE_DEVICE_BATTERY_INFO battery_status_payload;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    rval = USERIO_RF_KEYS_IOCTL(gRFRemote.mso_device.fd, RF4CE_MSO_DATA_GET_EVENTS,(void *) &mso_event );
    if( rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_MSO_DATA_GET_EVENTS Failed. errno = %d ", errno);
    }
    else
    {
        rval = USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"USERIO_RF_KEYS_IOCTL RF4CE_CTRL_GET_NUM_PAIRED_DEVICES failed");
        }
        else
        {
            mso_data.buffer = (uint8_t *) malloc(MSO_BUFFER_LEN);
            mso_data.attribute = mso_event.events;
            rval =  USERIO_RF_KEYS_IOCTL(gRFRemote.mso_device.fd, RF4CE_MSO_DATA_READ, (void *) &mso_data);
            if( rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_MSO_DATA_READ Failed. errno = %d ", errno);
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"IEEE Address:\t %.2hX", mso_data.address[SADDR_EXT_LEN - 1] & 0x00FF);
                for (k = (SADDR_EXT_LEN - 2); k >= 0; k--)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,":%.2X", mso_data.address[k] & 0x00FF);
                }
                if(total_pair == 1)
                {
                    indx=0;
                    f_current_handle = gRFRemote.control_device.pairedRFRemote[indx].rfRemoteHandle;
                }
                else
                {
                    for(i=0; i<total_pair; i++)
                    {
                        found = TRUE;
                        for (address_byte = (SADDR_EXT_LEN - 1); address_byte >= 0; address_byte--)
                        {
                            if( mso_data.address[address_byte] != gRFRemote.control_device.pairedRFRemote[i].pairedRFRemoteAddress[address_byte])
                            {
                                found= FALSE;
                                break;
                            }
                            else
                                continue;
                        }
                        if (found == TRUE)
                        {
                            indx = i;
                            f_current_handle = gRFRemote.control_device.pairedRFRemote[indx].rfRemoteHandle;
                            break;
                        }
                    }
                }
                for (i = 0; i < mso_data.bufferSize; i++)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"\t0x%2.2x\n", mso_data.buffer[i]);
                }
                battery_flag = mso_data.buffer[0];
                voltage_level = mso_data.buffer[10];
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Battery Flag = %x,Voltage Level = %d\n",battery_flag,voltage_level);
                if( battery_flag == RF4CE_BATTERY_IMPENDING_DOOM )
                {
                    gRFRemote.control_device.pairedRFRemote[indx].battery_level = ((voltage_level * 4 * 100)/255) - 210;
                    if ( gRFRemote.control_device.pairedRFRemote[indx].battery_warning_posted == FALSE )
                    {
                        battery_status_payload.device_handle = gRFRemote.control_device.pairedRFRemote[indx].rfRemoteHandle;
                        battery_status_payload.battery_level = gRFRemote.control_device.pairedRFRemote[indx].battery_level;
                        if( battery_status_payload.battery_level <= RF4CE_BATTERY_LEVEL_TEN_PERCENT)
                        {
                            os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_BATTERY_STATUS_EVENT, &battery_status_payload,sizeof(HDI_PL_RF4CE_DEVICE_BATTERY_INFO));
                            if(os_status != OK)
                            {
                                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"HDI_EV_RF4CE_DEVICE_BATTERY_STATUS_EVENT: OSQPostToCore returned %u\n", os_status);
                            }
                            else
                            {
                                gRFRemote.control_device.pairedRFRemote[indx].battery_warning_posted = TRUE;
                            }
                        }
                    }
                }
                else if ( battery_flag == RF4CE_BATTERY_REPLACED )
                {
                    gRFRemote.control_device.pairedRFRemote[indx].battery_level = RF4CE_BATTERY_LEVEL_HUNDRED_PERCENT;
                }
                else if ( battery_flag == RF4CE_BATTERY_CHARGING )
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Battery Charging\n");
                }
                else
                {
                    /* 100% battery value for the Li Ion battery Used is 3.1 Volts and 0% is 2.1 Volts. The Voltage_level
                       returned by the driver corresponds to 255 for a voltage_level of 4 Volts as per the MSO cable
                       Labs specification document therefore if (2.1 <= Voltage <=3.1) => is
                       ((Unloaded Voltage Level x 4v / 0xFF )  – 2.1v) x 100% / (3.1v-2.1v)
                       Finally Percentage = (Unloaded Voltage Level x 4 x 100 / 255 ) - 210

                       If Voltage < 2.1v  i.e voltage level < 133 the Final Percentage is 0%
                       If Voltage > 3.1v i.e voltage_level >= 198 the Final Percentage is 100%
                     */
                    if(voltage_level >= RF4CE_BATTERY_HIGH_VOLTAGE_LEVEL)
                    {
                        gRFRemote.control_device.pairedRFRemote[indx].battery_level = RF4CE_BATTERY_LEVEL_HUNDRED_PERCENT;
                    }
                    else if (voltage_level < RF4CE_BATTERY_LOW_VOLTAGE_LEVEL)
                    {
                        gRFRemote.control_device.pairedRFRemote[indx].battery_level = RF4CE_BATTERY_LEVEL_ZERO_PERCENT;
                    }
                    else
                    {
                        gRFRemote.control_device.pairedRFRemote[indx].battery_level = ((voltage_level * 4 * 100)/255) - 210;
                    }
                }
            }
            free(mso_data.buffer);
            retval = OK;
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}
/******************************************************************************
 * Function:      SHIM_GetRFControlDeviceEvents()
 * Inputs:        address
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Processing the Events that occur at the control device.
 ******************************************************************************/
HDI_STATUS SHIM_GetRFControlDeviceEvents()
{
    uint32_t events;
    uint32_t total_pair;
    int rval = -1;
    int i,j, address_byte ;
    HDI_STATUS retval = NOT_OK;
    RF4CECtrlPairedDeviceInfoEx2 pairingdeviceInfo[MAX_NUM_RF_REMOTES];
    RF4CECtrlValidationResult ValidationResult = {0};

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_GET_EVENTS,(void *) &events);
    if( rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_EVENTS Failed. errno = %d ", errno);
    }
    else
    {
        if(events ==RF4CE_CTRL_EVENT_MSO_DEVICE_PAIRED)
        {
            if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair) < 0)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_NUM_PAIRED_DEVICES Failed. errno = %d ", errno);
            }
            else if (SHIM_RF_GetPairingTableInfo(total_pair, pairingdeviceInfo) < 0)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "SHIM_RF_GetPairingTableInfo() Failed. errno = %d ", errno);
            }
            else
            {
                f_pairing_state = USRIO_RF_PAIRING_IN_PROGRESS;
                if(total_pair > MAX_NUM_RF_REMOTES)
                {
                    total_pair = MAX_NUM_RF_REMOTES;
                }
                for ( i = 0;i < total_pair;i++)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"IEEE Address:        %.2hX", (pairingdeviceInfo[i].address[SADDR_EXT_LEN - 1] & 0x00FF));
                    for (address_byte = (SADDR_EXT_LEN - 2); address_byte >= 0; address_byte--)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,":%.2X", (pairingdeviceInfo[i].address[address_byte] & 0x00FF));
                    }
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SourceNetworkAddress             0x%04x\n DestinationNetworkAddress       0x%04x\n PanID                            0x%04x\n NumSupportedProfiles        0x%02x\n LogicalChannel          0x%04x ProfileIds          0x%02x\n NodeCapabilities        0x%02x\n FrameCounter            0x%04x Flags               0x%04x\n",pairingdeviceInfo[i].sourceNetworkAddress,pairingdeviceInfo[i].destinationNetworkAddress,pairingdeviceInfo[i].panID,pairingdeviceInfo[i].numSupportedProfiles,pairingdeviceInfo[i].logicalChannel,pairingdeviceInfo[i].profileIds[0],pairingdeviceInfo[i].nodeCapabilities,pairingdeviceInfo[i].frameCounter,pairingdeviceInfo[i].flags);

                    if ( pairingdeviceInfo[i].flags == RF4CE_CTRL_PAIRING_FLAG_TEMPORARY )
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Enter the following code %c\t%c\t%c\n",pairingdeviceInfo[i].linkKey[0]+0x30,pairingdeviceInfo[i].linkKey[1]+0x30,pairingdeviceInfo[i].linkKey[2]+0x30); /* Need to send these values to CORE */
                        for ( j = 0;j < MAX_NUM_RF_REMOTES;j++)
                        {
                            if (gRFRemote.control_device.pairedRFRemote[j].rfRemoteHandle == INVALID_HANDLE)
                                break;
                        }
                        for (address_byte = (SADDR_EXT_LEN - 1); address_byte >= 0; address_byte--)
                        {
                            gRFRemote.control_device.pairedRFRemote[j].pairedRFRemoteAddress[address_byte]  =  pairingdeviceInfo[i].address[address_byte];
                        }
                        SHIM_RFUpdateNewAndOldHandles(TRUE,TRUE);
                        gRFRemote.control_device.pairedRFRemote[j].rfRemoteHandle = f_newest_handle;

                        /* Notify Pairing key */
                        SHIM_RF_ProcessPairingKey(&(pairingdeviceInfo[i]));
                    }
                }
                retval = OK;
            }
        }
        else if (events == RF4CE_CTRL_EVENT_PAIRING_DEVICE_NOT_FOUND)
        {
            if((f_pairing_state == USRIO_RF_PAIRING_IN_PROGRESS)&&(f_current_profile == RF4CE_PROFILE_MSO))
            {
                if (SHIM_RF_GetPairingValidationResult ( &ValidationResult ) == OK)
                {
                    retval = OK;
                }
            }
            /* Notify the pairing timeout status incase of ZRC profile */
            else if (f_current_profile == RF4CE_PROFILE_ZRC)
            {
                retval = SHIM_RF_ProcessPairingError(events);
            }
        }
        else if ((events == RF4CE_CTRL_EVENT_PAIRING_DUPLICATE_PAIR_FOUND ) ||
                 (events == RF4CE_CTRL_EVENT_PAIRING_MULTIPLE_DEVICES_FOUND))
        {
            if (f_current_profile == RF4CE_PROFILE_ZRC)
            {
                retval = SHIM_RF_ProcessPairingError(events);

                /* Update the cache data on duplicate pair scenario */
                if (events == RF4CE_CTRL_EVENT_PAIRING_DUPLICATE_PAIR_FOUND)
                {
                    rval = SHIM_RF_PopulatePairingInfo();
                }
            }
        }
        else if(events == RF4CE_CTRL_EVENT_PAIRING_DEVICE_PAIRED)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Pairing Success");
            if((f_pairing_state == USRIO_RF_PAIRING_IN_PROGRESS)&&(f_current_profile == RF4CE_PROFILE_MSO))
            {
                if (SHIM_RF_GetPairingValidationResult ( &ValidationResult ) == OK)
                {
                    retval = OK;
                }
            }
            else if(f_current_profile == RF4CE_PROFILE_ZRC)
            {
                retval = SHIM_RF_ProcessPairingSuccess();
            }
        }
        else if(events == RF4CE_CTRL_EVENT_UNPAIRING_DEVICE_UNPAIRED)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Device Unpaired");

            retval = SHIM_RF_ProcessUnPaired();
        }
    }
    /* insert CDI stuff here */
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
/******************************************************************************
 * Function:      SHIM_RF_GetHIDCapability()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Get the HID device capabilities and report version
 ******************************************************************************/
HDI_STATUS SHIM_RF_GetHIDCapability(SHIM_RF_HID *hidDevice)
{
    HDI_STATUS retval = NOT_OK;/* HDI_STATUS code for SHIM_RF_GetHIDCapability() */
    int32_t rval = INVALID_HANDLE;/* return value for the IOCTL calls */
    RF4CEHIDInputCapsEx InputCapsEx;/* RF HID input extended capability structure */
    RF4CEHIDInputCapsV0 InputCapsV0;/* RF HID input structure for version 0 */

    if((hidDevice != NULL) && (hidDevice->fd != INVALID_HANDLE))
    {
        /*Initialize with the default value*/
        hidDevice->capabilityVersion = 0;
        rval = USERIO_RF_KEYS_IOCTL(hidDevice->fd, RF4CE_HID_INPUT_GET_CAPS_EX_VERSIONS, &hidDevice->capabilityVersion);
        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_HID_INPUT_GET_CAPS_EX_VERSIONS, Failed. errno = %d fd:0x%X", errno, hidDevice->fd);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Successfully got RF4CE_HID_INPUT_GET_CAPS_EX_VERSIONS versions:%d ", hidDevice->capabilityVersion);
            retval = OK;
        }

        /* Handeled only for RF HID device having capabilityVersion RF4CE_HID_INPUT_CAP_V0 */
        if((retval == OK) && ((hidDevice->capabilityVersion & RF4CE_HID_INPUT_CAP_V0) == RF4CE_HID_INPUT_CAP_V0))
        {
            InputCapsEx.version = RF4CE_HID_INPUT_CAP_V0;/* setting the version as RF4CE_HID_INPUT_CAP_V0 */
            InputCapsEx.capabilitySize = sizeof(RF4CEHIDInputCapsV0);
            InputCapsEx.capability = &InputCapsV0;
            rval = USERIO_RF_KEYS_IOCTL(hidDevice->fd, RF4CE_HID_INPUT_GET_CAPS_EX, &InputCapsEx);
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Capability Support RF4CE_HID_INPUT_CAP_V0  Size:%d Version:%d request:0x%X rval:0x%X", InputCapsEx.capabilitySize, InputCapsEx.version, RF4CE_HID_INPUT_GET_CAPS_EX, rval);
            if(rval != CDI_OK)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_HID_INPUT_GET_CAPS_EX, Failed. errno = %d fd:0x%X", errno, hidDevice->fd);
                retval = NOT_OK;
            }
            else
            {
                hidDevice->reportEventVersion = ((RF4CEHIDInputCapsV0 *)(InputCapsEx.capability))->reportEventVersion;
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_HID_INPUT_GET_CAPS_EX RF4CE_CTRL_CAP_V1 ReportEventVersion:0x%X rval:0x%X",hidDevice->reportEventVersion,rval);
                retval = OK;
            }
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetHIDCapability retval:0x%X", retval);
    return retval;
}

/******************************************************************************
 * Function:      SHIM_RF_SetHIDAttributes()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Set the input attributes to the HID device
 ******************************************************************************/
HDI_STATUS SHIM_RF_SetHIDAttributes(SHIM_RF_HID *hidDevice,RF4CEHIDInputAttributes *InputAttributes)
{
    HDI_STATUS retval = NOT_OK;/* HDI_STATUS code for SHIM_RF_SetHIDAttributes() */
    int32_t rval = INVALID_HANDLE;/* return value for the IOCTL calls */

    if((hidDevice != NULL) && (hidDevice->fd != INVALID_HANDLE))
    {
        rval = USERIO_RF_KEYS_IOCTL(hidDevice->fd, RF4CE_HID_INPUT_SET_ATTRIBUTES,InputAttributes);
        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_HID_INPUT_SET_ATTRIBUTES, Failed. errno = %d fd:0x%X", errno, hidDevice->fd);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_HID_INPUT_SET_ATTRIBUTES successful , rval:0x%X ",rval);
            retval = OK;
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_SetHIDAttributes retval:0x%X", retval);
    return retval;
}


/******************************************************************************
 * Function:      SHIM_RF_OpenHIDDevice()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Open the RF HID device
 ******************************************************************************/
HDI_STATUS SHIM_RF_OpenHIDDevice(SHIM_RF_HID *hidDevice)
{
    HDI_STATUS retval = NOT_OK;/* HDI_STATUS code for SHIM_RF_OpenHIDDevice() */
    if(hidDevice != NULL)
    {
        /* Open the RF HID device */
        hidDevice->fd = USERIO_RF_KEY_OPEN(RF4CE_HID_DEVICE_PATH, O_RDONLY);

        if (hidDevice->fd == INVALID_HANDLE)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening RF HID Device failed, errno = %d",errno);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opened RF HID CONTROL FD : %d",hidDevice->fd);
            retval = OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_OpenHIDDevice retval:0x%X", retval);
    return retval;
}
#endif

/******************************************************************************
 * Function:      OpenRFMSODevice()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Open the RF MSO device and configure the necessary mode.
 ******************************************************************************/
HDI_STATUS OpenRFMSODevice()
{
    HDI_STATUS retval=NOT_OK;
    int rval;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    gRFRemote.mso_device.fd = USERIO_RF_KEY_OPEN("/dev/nds/rf4ce/msodata",O_RDONLY);
    if (gRFRemote.mso_device.fd == -1)
    {
        /* Handle Failure From Caller (MSO Data device open shouldnt be critical for non mso profile) */
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening MSO Device failed, errno = %d ",errno);
    }
    else
    {
        rval = USERIO_RF_KEYS_IOCTL(gRFRemote.mso_device.fd, RF4CE_MSO_DATA_SUBSCRIBE_EVENTS, RF4CE_MSO_DATA_RIB_ATTR_PERIPHERAL_IDS|RF4CE_MSO_DATA_RIB_ATTR_RF_STATISTICS|RF4CE_MSO_DATA_RIB_ATTR_VERSIONING|RF4CE_MSO_DATA_RIB_ATTR_BATTERY_STATUS|RF4CE_MSO_DATA_RIB_ATTR_SHORT_RF_RETRY_PERIOD|RF4CE_MSO_DATA_RIB_ATTR_IF_RF_DATABASE|RF4CE_MSO_DATA_RIB_ATTR_VALIDATION_CONFIG|RF4CE_MSO_DATA_RIB_ATTR_GENERAL_PURPOSE);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_MSO_DATA_SUBSCRIBE_EVENTS,Failed. errno = %d ", errno);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"MSO Subscribe IOCTL Success");
            retval = OK;
        }

    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

/******************************************************************************
 * Function:      OpenRFZRCDevice()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Open the RF ZRC Input device and configure the necessary mode.
 ******************************************************************************/

HDI_STATUS OpenRFZRCDevice()
{
    int rval;
    HDI_STATUS retval=NOT_OK;
#ifdef SHIM_CONFIG_RF4CE_CDI_ISSUE_21
    RF4CEZRCInputConfigure config;
    RF4CEZRCInputAttributes attributes;
#else
    uint32_t version;
    uint32_t mode;
#endif
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    gRFRemote.zrc_device.fd = USERIO_RF_KEY_OPEN("/dev/nds/rf4ce/zrcinput", O_RDONLY);
    if (gRFRemote.zrc_device.fd == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening ZRC Input failed, errno = %d ",errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "Open RF4CE_ZRC_INPUT success FD:%d", gRFRemote.zrc_device.fd);
#ifdef SHIM_CONFIG_RF4CE_CDI_ISSUE_21
        config.mode = USER_INPUT_MODE_COOKED;
        config.keyRepeatEnable = 1; /* Enable Key Repeat functionality */
        rval = USERIO_RF_KEYS_IOCTL(gRFRemote.zrc_device.fd, RF4CE_ZRC_INPUT_CONFIGURE, &config);
        if (rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "Ioctl RF4CE_ZRC_INPUT_CONFIGURE failed, errno(%d)", errno);
        }
        else
        {
            attributes.aplKeyRepeatWaitTime = DEFAULT_KEY_REPEAT_TIME;
            rval = USERIO_RF_KEYS_IOCTL(gRFRemote.zrc_device.fd, RF4CE_ZRC_INPUT_SET_ATTRIBUTES, &attributes);
            if (rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "Ioctl RF4CE_ZRC_INPUT_SET_ATTRIBUTES failed, errno(%d)", errno);
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "RF4CE_ZRC_INPUT_SET_ATTRIBUTES success");
                retval = OK;
            }
        }
#else
        mode = USER_INPUT_MODE_COOKED;
        if (USERIO_RF_KEYS_IOCTL(gRFRemote.zrc_device.fd, RF4CE_ZRC_INPUT_CONFIGURE_EX, &mode ) < 0)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Ioctl RF4CE_ZRC_INPUT_CONFIGURE_EX failed");
        }
        else
        {
            rval =USERIO_RF_KEYS_IOCTL(gRFRemote.zrc_device.fd, RF4CE_ZRC_INPUT_GET_CAPS_EX_VERSIONS,  &version);
            if (version == RF4CE_ZRC_INPUT_CAP_V0)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_ZRC_INPUT_GET_CAPS_EX_VERSIONS >>> RF4CE_ZRC_INPUT_CAP_V0\n\n");
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_ZRC_INPUT_CAP_V0 is Obsolete");
            }
            else if (version == RF4CE_ZRC_INPUT_CAP_V1)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_ZRC_INPUT_GET_CAPS_EX_VERSIONS >>> RF4CE_ZRC_INPUT_CAP_V1\n\n");
                //usleep(20);  /* Need to check with videocon if this is needed and the reason for adding it in the test code */
                retval = OK;
            }
        }
#endif
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}

#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
/******************************************************************************
 * Function:      OpenRFHIDDevice()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   Open the RF HID Input device and configure the necessary mode.
 ******************************************************************************/
HDI_STATUS OpenRFHIDDevice(void)
{
    HDI_STATUS retval=NOT_OK;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    retval = SHIM_RF_OpenHIDDevice(&gRFRemote.hid_device);
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_OpenHIDDevice retval:0x%X", retval);
    if(retval == OK)
    {
        retval = SHIM_RF_GetHIDCapability(&gRFRemote.hid_device);
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetHIDCapability retval:0x%X", retval);
    }

    if(retval == OK)
    {
        RF4CEHIDInputAttributes InputAttributes;/* RF HID input attributes structure */
        /* setting the maximum response wait duration */
        InputAttributes.aplResponseWaitDurationMax = DEFAULT_KEY_REPEAT_TIME;
        retval = SHIM_RF_SetHIDAttributes(&gRFRemote.hid_device,&InputAttributes);
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_SetHIDAttributes retval:0x%X", retval);
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

/******************************************************************************
 * Function:      getHDI_HID_KeyValue()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   get the HDI key for the received event.
 ******************************************************************************/
HDI_STATUS getHDI_HID_KeyValue(uint8_t direction,unsigned long *pHdiKey)
{
    HDI_STATUS retval=OK;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    switch(direction)
    {
        case RF4CE_HID_INPUT_DIRECTION_NORTH:
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Direction is NORTH");
            *pHdiKey = HDI_EV_IR_KEY_UP;
            break;
        }
        case RF4CE_HID_INPUT_DIRECTION_EAST:
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Direction is EAST");
            *pHdiKey = HDI_EV_IR_KEY_RIGHT;
            break;
        }
        case RF4CE_HID_INPUT_DIRECTION_SOUTH:
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Direction is SOUTH");
            *pHdiKey = HDI_EV_IR_KEY_DOWN;
            break;
        }
        case RF4CE_HID_INPUT_DIRECTION_WEST:
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Direction is WEST");
            *pHdiKey = HDI_EV_IR_KEY_LEFT;
            break;
        }
        default :
        {
            retval = NOT_OK;
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Invalid Direction");
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

/******************************************************************************
 * Function:      processHIDScrollEvent()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   process the HID scroll Event received.
 ******************************************************************************/
HDI_STATUS processHIDScrollEvent(void *Gesture)
{
    HDI_STATUS retval=OK;
    RF4CEHIDInputScrollReport *ScrollReport = NULL;
    uint8_t   scrollType;
    uint8_t   direction;
    uint8_t   isScrollTypeSupported = FALSE;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    if(Gesture == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Received ScrollEvent is NULL errno = %d ", errno);
    }
    else
    {
        ScrollReport = (RF4CEHIDInputScrollReport *)Gesture;
        scrollType = ScrollReport->scrollType;
        direction = ScrollReport->direction;
        switch(scrollType)
        {
            case RF4CE_HID_INPUT_SCROLL_TYPE_LINEAR_SCROLL:
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Scroll type is linear");
                isScrollTypeSupported = TRUE;
                break;
            }
            case RF4CE_HID_INPUT_SCROLL_TYPE_FLICK:
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Scroll type is flick");
                isScrollTypeSupported = TRUE;
                break;
            }
            case RF4CE_HID_INPUT_SCROLL_TYPE_CIRCULAR_SCROLL:
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Circular scroll type not supported");
                break;
            }
            default :
            {
                retval = NOT_OK;
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Invalid scroll type");
            }
        }
        if(isScrollTypeSupported)
        {
            retval = getHDI_HID_KeyValue(direction,&hdiKey);
            if(NOT_OK == retval)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Direction not supported for Scroll");
            }
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Scroll type not supported");
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

/******************************************************************************
* Function:      processHIDScrollAndHoldEvent()
* Inputs:        None
* Ouputs:        None
* Returns:       HDI status code
* Description:   process the HID scroll & Hold Event received.
******************************************************************************/
HDI_STATUS processHIDScrollAndHoldEvent(void *Gesture)
{
    RF4CEHIDInputPrivateReport *ScrollAndHold = NULL;
    HDI_STATUS retval=OK;
    uint8_t status;
    uint8_t direction;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    if(Gesture == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Received Event is NULL errno = %d ", errno);
    }
    else
    {
        ScrollAndHold = (RF4CEHIDInputPrivateReport *)Gesture;
        status = HID_GET_VALUE_FROM_REPORT(ScrollAndHold->report[PRIVATE_REPORT_STATUS],STATUS_BIT_MASK);
        if(status)
        {
            direction = HID_GET_VALUE_FROM_REPORT(ScrollAndHold->report[PRIVATE_REPORT_DIRECTION],DIRECTION_BITS_MASK);
            retval = getHDI_HID_KeyValue(direction,&hdiKey);
            if(NOT_OK == retval)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Invalid key for Scroll & Hold");
                retval = NOT_OK;
            }
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}


/******************************************************************************
 * Function:      processHIDKey()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:   process the HID event received.
 ******************************************************************************/
void processHIDEvent()
{
    uint32_t  HidEventVersion;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");
    HidEventVersion = gRFRemote.hid_device.reportEventVersion;

    switch(HidEventVersion)
    {
        case RF4CE_HID_INPUT_REPORT_EVENT_V0:
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Supported version is RF4CE_HID_INPUT_REPORT_EVENT_V0");
                int rval;
                HDI_STATUS retval=OK;
                OS_STATUS os_status;
                int numEvents  = 0;
                uint8_t InputReportId = 0;
                void *Gesture = NULL;
                RF4CEHIDInputReportEventV0 InputReportEventV0[KEY_RF_BUF_SIZE];
                /* check for SET and GET events */
                rval = read(gRFRemote.hid_device.fd,InputReportEventV0,sizeof(InputReportEventV0)); /* defaults to BLOCKING read() */
                if(rval < 0 )
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"User Input - Key read() failed, errno = %d ", errno);
                }
                else
                {
                    if(rval >= sizeof(RF4CEHIDInputReportEventV0))
                    {
                        for(numEvents = 0 ; numEvents < (rval/sizeof(RF4CEHIDInputReportEventV0)) ; numEvents ++)
                        {
                            InputReportId = InputReportEventV0[numEvents].reportID;
                            if(RF4CE_HID_INPUT_REPORT_ID_PRIVATE_000 == InputReportId)
                            {
                                Gesture = &(InputReportEventV0[numEvents].u.privateReport);
                                retval = processHIDScrollAndHoldEvent(Gesture);
                                if(NOT_OK == retval)
                                {
                                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Invalid key event for scroll&Hold");
                                    continue;
                                }
                            }
                            else if(RF4CE_HID_INPUT_REPORT_ID_SCROLL == InputReportId)
                            {
                                Gesture = &(InputReportEventV0[numEvents].u.scrollReport);
                                retval = processHIDScrollEvent(Gesture);
                                if(NOT_OK == retval)
                                {
                                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Invalid key event for scroll");
                                    continue;
                                }
                            }
                            else
                            {
                                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"User Input - received invalid Report");
                                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
                                return;
                            }
                            pPayload = &hdiKey;
                            /* Inform the core about the key pressed */
                            os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
                            if(os_status != OK)
                            {
                                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
                            }
                        }
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"User Input - received invalid Event received");
                    }
                }
                break;
            }
            default :
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"ID Input version not supported");
            }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
}

#endif


static HDI_STATUS SHIM_RF_SubscribeRF4CEEvents()
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = CDI_OK;
    int32_t event_mask = 0;

    event_mask = (RF4CE_CTRL_EVENT_UNPAIRING_DEVICE_UNPAIRED |
                        RF4CE_CTRL_EVENT_PAIRING_DUPLICATE_PAIR_FOUND |
                        RF4CE_CTRL_EVENT_PAIRING_MULTIPLE_DEVICES_FOUND |
                        RF4CE_CTRL_EVENT_PAIRING_DEVICE_NOT_FOUND |
                        RF4CE_CTRL_EVENT_PAIRING_DEVICE_PAIRED);
    if (SHIM_RF_IsMSOProfileSupported() == TRUE)
    {
        event_mask |= RF4CE_CTRL_EVENT_MSO_DEVICE_PAIRED;
    }

    rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_SUBSCRIBE_EVENTS,  event_mask);
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_SUBSCRIBE_EVENTS, Failed. errno = %d ", errno);
        retval = NOT_OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Successfully Subscribed to events on RF Control Device\n");
        retval = OK;
        /* Check if the RF device supports COOKED Mode of events */
    }

    return retval;
}

static HDI_STATUS SHIM_RF_OpenRFControlDevice(SHIM_RF_CONTROL *controlDevice)
{
    HDI_STATUS retval = NOT_OK;

    if(controlDevice != NULL)
    {
        /* Open the RF remote device */
        controlDevice->fd = USERIO_RF_KEY_OPEN(RF4CE_DEVICE_PATH, O_RDONLY);

        if (controlDevice->fd == INVALID_HANDLE)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening RF CONTROL Device failed, errno = %d Path:%s",errno, RF4CE_DEVICE_PATH);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Opened RF remote  CONTROL FD : 0x%X Path:%s",controlDevice->fd, RF4CE_DEVICE_PATH);
            retval = OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_OpenRFControlDevice Path:%s retval:%x", RF4CE_DEVICE_PATH, retval);

    return retval;
}

static int32_t SHIM_RF_GetRFDeviceFD(SHIM_RF_CONTROL *controlDevice)
{
    int32_t fd = INVALID_HANDLE;

    if(controlDevice != NULL)
    {
        fd = controlDevice->fd;
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceFD fd:0x%X controlDevice:0x%x",fd, controlDevice);

    return fd;
}

static HDI_STATUS SHIM_RF_GetRFDeviceCapability(SHIM_RF_CONTROL *controlDevice)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = INVALID_HANDLE;
    int32_t request = RF4CE_CTRL_GET_CAPS_EX_VERSIONS;
    RF4CECtrlCapsEx capEx = { 0 };
    RF4CECtrlCapsV1 capV1 = { 0 };

    if((controlDevice != NULL) && (controlDevice->fd != INVALID_HANDLE))
    {
        /*Initialize with the default value*/
        controlDevice->capabilityVersion = 0;

        rval = USERIO_RF_KEYS_IOCTL(controlDevice->fd, request, &controlDevice->capabilityVersion);

        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_CAPS_EX_VERSIONS, Failed. errno = %d fd:0x%X", errno, controlDevice->fd);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Successfully got RF4CE_CTRL_GET_CAPS_EX_VERSIONS versions:%d ", controlDevice->capabilityVersion);
            retval = OK;
        }

        request = RF4CE_CTRL_GET_CAPS_EX;

        /*TODO: Need to add for RF4CE_CTRL_CAP_V0*/
        if((retval == OK) && ((controlDevice->capabilityVersion & RF4CE_CTRL_CAP_V1) == RF4CE_CTRL_CAP_V1))
        {
            capEx.version = RF4CE_CTRL_CAP_V1;
            capEx.capabilitySize = sizeof(RF4CECtrlCapsV1);
            capEx.capability = &capV1;

            rval = USERIO_RF_KEYS_IOCTL(controlDevice->fd, request, &capEx);

            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Capability Support RF4CE_CTRL_CAP_V1  Size:%d Version:%d request:0x%X rval:0x%X", capEx.capabilitySize, capEx.version, request, rval);

            if(rval != CDI_OK)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_CAPS_EX, Failed. errno = %d fd:0x%X", errno, controlDevice->fd);
                retval = NOT_OK;
            }
            else
            {
                controlDevice->caps.capV1.features = capV1.features;
                controlDevice->caps.capV1.numSupportedProfiles = capV1.numSupportedProfiles;
                controlDevice->caps.capV1.pairingTableEntriesMax = capV1.pairingTableEntriesMax;
                controlDevice->caps.capV1.nodeCapabilities = capV1.nodeCapabilities;

                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_GET_CAPS_EX RF4CE_CTRL_CAP_V1 features:0x%X numSupportedProfiles:%d pairingTableEntriesMax:%d nodeCapabilities:%d", capV1.features, capV1.numSupportedProfiles, capV1.pairingTableEntriesMax, capV1.nodeCapabilities );
                retval = OK;
            }
        }

    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceCapability retval:0x%X", retval);

    return retval;
}

static HDI_STATUS SHIM_RF_OpenRFRemoteDevice()
{
    HDI_STATUS retval = NOT_OK;

    retval = OpenRFZRCDevice();
    if (retval != OK)
    {
       USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening of the RF ZRC device failed ");
       retval = NOT_OK;
    }
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
    retval = OpenRFHIDDevice();
    if (retval != OK)
    {
       USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening of the RF HID device failed ");
       retval = NOT_OK;
    }
#endif
    retval = OpenRFMSODevice();
    if (retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening of the RF MSO device failed ");
        retval = NOT_OK; /* Treating Failure to open MSO Device as non critical */
    }

    if((gRFRemote.zrc_device.fd == INVALID_HANDLE) && (gRFRemote.mso_device.fd == INVALID_HANDLE))
    {
        retval = NOT_OK;
    }
    else
    {
        retval = OK;
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_OpenRFRemoteDevice retval:0x%X ", retval);

    return retval;
}

HDI_STATUS HDISHIM_ResetRF4CEDevice(BOOLEAN factoryReset)
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HDISHIM_ResetRF4CEDevice factoryReset=%d", factoryReset);

    if(factoryReset == TRUE)
        SHIM_USERIO_WriteFifo(SHIM_POLL_RESET_RF_DEVICE_FACTORY);
    else
        SHIM_USERIO_WriteFifo(SHIM_POLL_RESET_RF_DEVICE);
    retval = OK;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HDISHIM_ResetRF4CEDevice retval:0x%X", retval);

    return retval;
}

static HDI_STATUS SHIM_RF_ResetRF4CEDevice(SHIM_RF_CONTROL *controlDevice, BOOLEAN factoryReset)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = CDI_OK;
    int32_t request = INVALID_HANDLE;
    int32_t fd = INVALID_HANDLE;

    if((controlDevice != NULL) && (controlDevice->fd != INVALID_HANDLE) )
    {
        request = RF4CE_CTRL_RESET;
        fd = controlDevice->fd;

        rval = USERIO_RF_KEYS_IOCTL( fd, request, factoryReset);

        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_RESET, Failed. errno = %d fd:0x%X request:0x%X", errno, fd, request);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_RESET FD:%d request:0x%X", fd, request);
            retval = OK;
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_RESET FD:%d controlDevice:%p request:0x%X retval:0x%X factoryReset:%d", fd, controlDevice, request, retval, factoryReset);

    return retval;
}

static HDI_STATUS SHIM_RF_GetRFDeviceNetworkInfo(SHIM_RF_CONTROL *controlDevice)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = INVALID_HANDLE;
    int32_t request = RF4CE_CTRL_GET_NETWORK_INFO;
    RF4CECtrlNetworkInfo networkInfo;

    if((controlDevice != NULL) && (controlDevice->fd != INVALID_HANDLE))
    {
        rval = USERIO_RF_KEYS_IOCTL( controlDevice->fd, request, &networkInfo);

        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_NETWORK_INFO, Failed. errno = %d fd:0x%X rval:%d", errno, controlDevice->fd, rval);
            controlDevice->nwInfo.panID = INVALID_PAN_ID;
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_GET_NETWORK_INFO PANID:%d shortAddress:%d", networkInfo.panID, networkInfo.shortAddress);
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"GET_NETWORK_INFO %X:%X:%X:%X:%X:%X:%X:%X ",
                                                                                networkInfo.address[0], networkInfo.address[1],
                                                                                networkInfo.address[2], networkInfo.address[3], networkInfo.address[4],
                                                                                networkInfo.address[5], networkInfo.address[6], networkInfo.address[7] );

            controlDevice->nwInfo.panID = networkInfo.panID;
            controlDevice->nwInfo.shortAddress = networkInfo.shortAddress;
            memcpy(controlDevice->nwInfo.address, networkInfo.address, RF4CE_DEVICE_ADDRESS_LENGTH);

            retval = OK;
        }

    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceCapability retval:0x%X", retval);

    return retval;
}

static HDI_STATUS SHIM_RF_GetRFDeviceDiagnostics(SHIM_RF_CONTROL *controlDevice, RF4CECtrlGetDiagnostic *diagnosticsData)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = INVALID_HANDLE;
    int32_t request = INVALID_HANDLE;
    int32_t fd = INVALID_HANDLE;

    if((controlDevice != NULL) && (controlDevice->fd != INVALID_HANDLE) && (diagnosticsData!= NULL))
    {
        request = RF4CE_CTRL_GET_DIAGNOSTIC;
        fd = controlDevice->fd;

        rval = USERIO_RF_KEYS_IOCTL( fd, request, diagnosticsData);

        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_DIAGNOSTIC, Failed. errno = %d fd:0x%X request:0x%X", errno, fd, request);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_GET_DIAGNOSTIC FD:%d request:0x%X", fd, request);
            retval = OK;
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_GET_DIAGNOSTIC FD:%d controlDevice:%p request:0x%X retval:0x%X diagnosticsData:%p", fd, controlDevice, request, retval, diagnosticsData);
    return retval;
}

static HDI_STATUS SHIM_RF_GetRFDeviceDiagnosticsCaps(SHIM_RF_CONTROL *controlDevice)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = INVALID_HANDLE;
    int32_t request = RF4CE_CTRL_GET_DIAGNOSTICS_CAPS;
    RF4CECtrlDiagnosticsCaps diagCaps= {0};

    /*TODO: Diagnostics has to be called only if the version V1 is supported */
    if((controlDevice != NULL) && (controlDevice->fd != INVALID_HANDLE))
    {
        rval = USERIO_RF_KEYS_IOCTL( controlDevice->fd, request, &diagCaps);

        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_DIAGNOSTICS_CAPS, Failed. errno = %d fd:0x%X rval:%d", errno, controlDevice->fd, rval);
            retval = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_GET_DIAGNOSTICS_CAPS Constant:0x%X Managed:0x%X", diagCaps.constant, diagCaps.managed);

            if(RF4CE_CTRL_CONSTANT_DIAGNOSTICS_AGILITY == (diagCaps.constant & RF4CE_CTRL_CONSTANT_DIAGNOSTICS_AGILITY))
            {
                controlDevice->diagnosticsCaps.isAgilitySupported = TRUE;
            }

            if(RF4CE_CTRL_CONSTANT_DIAGNOSTICS_LINK_QUALITY == (diagCaps.constant & RF4CE_CTRL_CONSTANT_DIAGNOSTICS_LINK_QUALITY))
            {
                controlDevice->diagnosticsCaps.isLinkQualitySupported = TRUE;
            }

            if(RF4CE_CTRL_CONSTANT_DIAGNOSTICS_TX_POWER == (diagCaps.constant & RF4CE_CTRL_CONSTANT_DIAGNOSTICS_TX_POWER))
            {
                controlDevice->diagnosticsCaps.isTxPowerSupported = TRUE;
            }

            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"isAgilitySupported:%d isLinkQualitySupported:%d isTxPowerSupported:%d",
                        controlDevice->diagnosticsCaps.isAgilitySupported,
                        controlDevice->diagnosticsCaps.isLinkQualitySupported,
                        controlDevice->diagnosticsCaps.isTxPowerSupported);

            retval = OK;
        }

    }

    /*In VideoCon project, RF4CE_CTRL_GET_DIAGNOSTICS_CAPS call Failed with errno = 25. So until driver fix is available we are force fully returning OK */
	retval = OK;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceDiagnosticsCaps retval:0x%X", retval);

    return retval;

}

/******************************************************************************
 * Function:      OpenRFControlDevice()
 * Inputs:         RF which has to be opened
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Open the RF device and configure the necessary mode.
 ******************************************************************************/
HDI_STATUS OpenRFControlDevice()
{
    HDI_STATUS retval=NOT_OK;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    retval = SHIM_RF_OpenRFControlDevice(&gRFRemote.control_device);

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_OpenRFControlDevice retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_GetRFDeviceCapability(&gRFRemote.control_device);
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceCapability retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_GetRFDeviceNetworkInfo(&gRFRemote.control_device);
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceNetworkInfo retval:0x%X", retval);

#ifdef SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING
    retval = SHIM_RF_RestrictMaxNumOfPairingDevices();
    if(retval == OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_RestrictMaxNumOfPairingDevices retval:0x%X", retval);
    }
#endif /*SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING*/

    if(retval == OK)
    {
        retval = SHIM_RF_PopulatePairingInfo();
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_PopulatePairingInfo retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_SubscribeRF4CEEvents();
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_SubscribeRF4CEEvents retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_GetRFDeviceDiagnosticsCaps(&gRFRemote.control_device);
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceDiagnosticsCaps retval:0x%X", retval);

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

static HDI_STATUS SHIM_RF_CloseRFRemoteDevices()
{
    HDI_STATUS retval = NOT_OK;
    int rval = CDI_OK;

    if ( gRFRemote.zrc_device.fd != INVALID_HANDLE)
    {
        rval = USERIO_RF_KEY_CLOSE(gRFRemote.zrc_device.fd);
    }

    if(rval != CDI_OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF ZRC Device close Failed. errno = %d ", errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF ZRC Device Close success!");
        gRFRemote.zrc_device.fd = INVALID_HANDLE;
        retval = OK;
    }

    if ( gRFRemote.mso_device.fd != INVALID_HANDLE )
    {
        rval = USERIO_RF_KEY_CLOSE(gRFRemote.mso_device.fd);
    }
    if(rval != CDI_OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF MSO Device close Failed. errno = %d ", errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF MSO Device Close success!");
        gRFRemote.mso_device.fd = INVALID_HANDLE;
        retval = OK;
    }

#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
    if ( gRFRemote.hid_device.fd != INVALID_HANDLE )
    {
        rval = USERIO_RF_KEY_CLOSE(gRFRemote.hid_device.fd);
    }
    if(rval != CDI_OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF HID Device close Failed. errno = %d ", errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF ID Device Close success!");
        gRFRemote.hid_device.fd = INVALID_HANDLE;
        retval = OK;
    }
#endif

    return retval;
}

static HDI_STATUS SHIM_RF_CloseRFControlDevices()
{
    HDI_STATUS retval = NOT_OK;
    int rval = CDI_OK;

    if ( gRFRemote.control_device.fd != INVALID_HANDLE)
    {
        rval = USERIO_RF_KEY_CLOSE(gRFRemote.control_device.fd);
    }

    if(rval != CDI_OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF Control Device close Failed. errno = %d ", errno);
        retval = NOT_OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF Control Device Close success!");
        gRFRemote.control_device.fd = -1;
        retval = OK;
    }

    return retval;
}

/******************************************************************************
 * Function:      CloseRFDevice()
 * Inputs:         RF which has to be closed.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Close the RF device.
 ******************************************************************************/
HDI_STATUS CloseRFDevice()
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Close the RF device */
    retval = SHIM_RF_CloseRFRemoteDevices();
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_CloseRFRemoteDevices Status=%d", retval);

#ifdef SHIM_CONFIG_RF_RCU_GENERICRW_SUPPORT

	 SHIM_USERIO_WriteFifo(SHIM_POLL_SUSPEND);

	retval = SHIM_RF_GenericRW_CloseDevice();
	
	if(retval != OK)
	{
		USERIO_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"RF GenericRW close Failed. errno = %d retval=0x%X", errno, retval);
	}
	else
	{
		USERIO_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"RF GenericRW close success!");
		retval = OK;
	}
#endif /* SHIM_CONFIG_RF_RCU_GENERICRW_SUPPORT */
    retval = SHIM_RF_CloseRFControlDevices();
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_CloseRFControlDevices Status=%d", retval);

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

/******************************************************************************
 * Function:      processRFKey()
 * Inputs:         RF which has to be closed.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Close the RF device.
 ******************************************************************************/
#ifdef PASS_THROUGH_KEY_HANDLING
void processRFKey(int *poll_timer)
{
    uint16_t         cdiKey;
    int                 rval;
    int numKeys  = 0;
    OS_STATUS        os_status;
    HDI_PL_KEY_HCI payload;
    RF4CEZRCInputCookedKeystrokeEvent strokeEvent[KEY_RF_BUF_SIZE];
#ifdef RF_RCU_MSO_VALIDATION_SUPPORT
    int validationResult;
    int newest,address_byte;
    bool addressMatch = TRUE;
#endif
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");

    payload.input_source = HCI_RF_REMOTE;

    rval = read( gRFRemote.zrc_device.fd, strokeEvent,sizeof (strokeEvent)); /* defaults to BLOCKING read() */
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT, SHIM_LOG_ERROR, "*E*, User Input - Key read() failed, errno = %d\n", errno);
    }
    else
    {
        /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if(rval >= KEY_SIZE)
        {
            for(numKeys = 0 , numKeysPressed = 0; numKeys < (rval/sizeof(RF4CEZRCInputCookedKeystrokeEvent)) ; numKeys ++)
            {
#ifdef RF_RCU_MSO_VALIDATION_SUPPORT
                if(f_pairing_state == USRIO_RF_PAIRING_IN_PROGRESS)
                {
                    newest = SHIM_RFGetNewAndOldIndex(TRUE);
                    for (address_byte = (SADDR_EXT_LEN - 1); address_byte >= 0; address_byte--)
                    {
                        if( strokeEvent[numKeys].address[address_byte] != gRFRemote.control_device.pairedRFRemote[newest].pairedRFRemoteAddress[address_byte])
                        {
                            addressMatch = FALSE;
                            break;
                        }
                    }
                    if(addressMatch == FALSE)
                    {
                        validationResult = RF4CE_VALIDATION_COLLISION;
                        SHIM_RF_SetPairingValidationResult(validationResult);  //Collision detected while pairing
                        continue; //Ignore the key press
                    }
                }
#endif
                cdiKey = strokeEvent[numKeys].keyCode;

                /* Check if the key is swipekey or not */
                if ((cdiKey>=0xE500 ) && (cdiKey<=0xE5FF))
                {
                    continue;
                }

                *poll_timer = POLL_UNTIL_KEY_PRESSED;

                /* Check if the keyevent is a key down or a keyup event */
                if (( strokeEvent[numKeys].flags == RF_KEY_DOWN) || (strokeEvent[numKeys].flags ==  RF_KEY_MSO_NONREPEAT))
                {
                    /* We are interested only in the key down events. We inform the core about a
                       key press when keydown event occurs */
                    keyDown = true;
                    payload.button_state = HCI_KEY_DOWN;
                }
                else if ( strokeEvent[numKeys].flags ==  RF_KEY_UP )
                {
                    keyDown = false;
                    payload.button_state = HCI_KEY_UP;
                }
                else if (( strokeEvent[numKeys].flags ==  RF_KEY_REPEAT ))
                {
                    continue; /*Ignoring these since the driver is being asked to give only Up and down events */
                }

                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    keyDown = false;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserKeyTask: not able to find mapping of IR key 0x%x \n",cdiKey);
                    continue;
                }

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                   using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                if (keyDown == true)
                {
                    SHIM_BlinkCommandLED();
                }
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM:IR CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());


                /* Valid key press */
                if((hdiKey > 0))
                {
                    /* Post HDI key to Core */
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "RF Key pressed %x\n", hdiKey);
                    payload.button_pressed = hdiKey;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "UserKeyTask: Posting hdiKey = %#lx\n", hdiKey);
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
                    }
                }
            }
        }
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
}
#elif SHIM_CONFIG_KEY_REPEAT_ENHANCED
void processRFKey(int *poll_timer)
{
    uint16_t         cdiKey;
    int                 rval;
    int numKeys  = 0;
    OS_STATUS        os_status;
    HDI_PL_KEY_HCI payload;
#ifdef RF_RCU_MSO_VALIDATION_SUPPORT
    int validationResult;
    int newest,address_byte;
    bool addressMatch = TRUE;
#endif
    RF4CEZRCInputCookedKeystrokeEvent strokeEvent[KEY_RF_BUF_SIZE];
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");

    payload.input_source = HCI_RF_REMOTE;

    rval = read( gRFRemote.zrc_device.fd, strokeEvent,sizeof (strokeEvent)); /* defaults to BLOCKING read() */
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT, SHIM_LOG_ERROR, "*E*, User Input - Key read() failed, errno = %d\n", errno);
    }
    else
    {
        /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if(rval >= KEY_SIZE)
        {
            for(numKeys = 0 , numKeysPressed = 0; numKeys < (rval/sizeof(RF4CEZRCInputCookedKeystrokeEvent)) ; numKeys ++)
            {
#ifdef RF_RCU_MSO_VALIDATION_SUPPORT
                if(f_pairing_state == USRIO_RF_PAIRING_IN_PROGRESS)
                {
                    newest = SHIM_RFGetNewAndOldIndex(TRUE);
                    for (address_byte = (SADDR_EXT_LEN - 1); address_byte >= 0; address_byte--)
                    {
                        if( strokeEvent[numKeys].address[address_byte] != gRFRemote.control_device.pairedRFRemote[newest].pairedRFRemoteAddress[address_byte])
                        {
                            addressMatch = FALSE;
                            break;
                        }
                    }
                    if(addressMatch == FALSE)
                    {
                        validationResult = RF4CE_VALIDATION_COLLISION;
                        SHIM_RF_SetPairingValidationResult(validationResult);  //Collision detected while pairing
                        continue; //Ignore the key press
                    }
                }
#endif
                /* Get the key */
                cdiKey = strokeEvent[numKeys].keyCode;


                /* Check if the keyevent is a key down or a keyup event */
                if (((strokeEvent[numKeys].flags) == RF_KEY_DOWN)  || ((strokeEvent[numKeys].flags) == RF_KEY_MSO_NONREPEAT))
                {
                    /* We are interested only in the key down events. We inform the core about a
                       key press when keydown event occurs */
                    keyDown = true;
                    *poll_timer = gRFRemote.keyHoldTime+gRFRemote.keyRepeatTime;
                    payload.button_state = HCI_KEY_DOWN;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
                }
                else if ((strokeEvent[numKeys].flags) == RF_KEY_UP)
                {
                    keyDown = false;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;

                    payload.button_state = HCI_KEY_UP;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_UP");
                }
                else if (((strokeEvent[numKeys].flags) == RF_KEY_REPEAT))
                {
                    payload.button_state = HCI_KEY_REPEAT;
                }

                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    keyDown = false;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserKeyTask: not able to find mapping of IR key 0x%x \n",cdiKey);
                    continue;
                }

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                   using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                if (keyDown == true)
                {
                    SHIM_BlinkCommandLED();
                }
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM:IR CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());

                /* Valid key press */
                if((hdiKey > 0))
                {
                    pPayload = &hdiKey;
                    /* Post HDI key to Core */
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "RF Key pressed %x %s\n", hdiKey, hdiKey_string);
                    payload.button_pressed = hdiKey;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "UserKeyTask: Posting hdiKey = %#lx\n", hdiKey);
                    /* Inform the core about the key pressed */
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
                    }
                }
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT, SHIM_LOG_INTERNAL_EXIT,"");
}
#else
void processRFKey(int *poll_timer)
{
    uint16_t         cdiKey;
    int              rval;
    OS_STATUS        os_status;
    int numKeys  = 0;
#if defined (SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD)
    static ULONG prevKey=0;
    static ULONG currKey;
    static ULONG currTime=0,prevTime=0;
#endif
    RF4CEZRCInputCookedKeystrokeEvent strokeEvent[KEY_RF_BUF_SIZE];

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");


    rval = read( gRFRemote.zrc_device.fd, strokeEvent,sizeof (strokeEvent)); /* defaults to BLOCKING read() */
    if(rval < 0 )
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"User Input - Key read() failed, errno = %d ", errno);
    }
    else
    {
        /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if (rval >= KEY_SIZE)
        {
            for(numKeys = 0 , numKeysPressed = 0; numKeys < (rval/sizeof(RF4CEZRCInputCookedKeystrokeEvent)) ; numKeys ++)
            {
                /* Get the key */
                cdiKey = strokeEvent[numKeys].keyCode;

                /* Check if the key is swipekey or not */
                if((cdiKey >= 0xE500 ) && (cdiKey <= 0xE5FF))
                {
                    continue;
                }


                /* Check if the keyevent is a key down or a keyup event */
                if ((strokeEvent[numKeys].flags) == RF_KEY_DOWN)
                {
                    /* We are interested only in the key down events. We inform the core about a
                       key press when keydown event occurs */
                    keyDown = true;
                    *poll_timer = gRFRemote.keyHoldTime+gRFRemote.keyRepeatTime;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[RF] KeyDown poll_timer[%d], Key Hold Time = %d , Key Repeat Time = %d",*poll_timer, gRFRemote.keyHoldTime,gRFRemote.keyRepeatTime);
                }
                else if ((strokeEvent[numKeys].flags) == RF_KEY_UP)
                {
                    keyDown = false;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[RF] KeyUp poll_timer[-1]");
                    continue;
                }
                else if (((strokeEvent[numKeys].flags) == RF_KEY_REPEAT)||((strokeEvent[numKeys].flags) == RF_KEY_MSO_NONREPEAT))
                {
                    /*continue is commented as Repeat keys needs to be posted to core*/
//                    continue;   /*Ignoring these since the driver is being asked to give only Up and down events */
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[RF] Repeat Key Received");
                }

                /* CDI key is stored in the first 16 bits of the keymap buffer */

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                   using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */


                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[RF] Not able to find mapping for RF key. (cdiKey = 0x%x)",cdiKey);
                    keyDown = false;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;
                    continue;
                }
                /* This function will enable displaying of COMMAND LED for every key press. */

                pPayload = &hdiKey;
#if defined (SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD)
                /* Between two successive keystrokes we are expecting a time gap
                   of 500ms. If we receive the same key more than once in 500ms, we
                   simply discard that key */
                currKey = hdiKey;
                currTime = OSTimeGet();
                if (( (currKey == prevKey) && ((currTime - prevTime) < (50)) && (prevTime >0)) )
                {
                    /* Same key received once again, discard it */
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[RF] Discarding the HDI Key 0x%x as it is pressed before 500 ms",currKey);
                    continue;
                }
                else
                {
                    prevTime = currTime;
                }
                prevKey = currKey;
#endif
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[RF] Posting KEY_PRESS Event. CDI Key: 0x%x, HdiKey: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
                /* Inform the core about the key pressed */
                os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
                if(os_status != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
                }
            }
        }
    }


    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
}
#endif

/*
 * Brief Description of the Logic to keep track of Most and Least Recently
 * Paired Remotes:
 * Assuming that a Maximum of 3 RF remotes may be paired to our STB i.e.
 * MAX_NUM_RF_REMOTES = 3.Initially,the first 3 remotes R0,R1 and R2
 * will be assigned 0,1,2 as handles with newest handle being 2 and oldest
 * being 0.However when a 4th remote R3 needs to be paired, R0 will be
 * replaced/unpaired and will be assigned the handle 3.Now the newest handle
 * becomes 3 and oldest becomes 1.Hence the remotes in the array would be placed
 * as R3,R1,R2 with indices 3,1 and 2.
 */

/******************************************************************************
 * Function:      SHIM_RFUpdateNewAndOldHandles()
 * Inputs:        bool new_handle : Tells the function whether Newest or Oldest
 *                Handle needs to be updated.
 *                bool increment  : Tells whether to increment or decrement the
 *                handle.
 * Ouputs:        None
 * Returns:       void
 * Description:   Update the Newest and Oldest Device Handles.
 ******************************************************************************/
static void SHIM_RFUpdateNewAndOldHandles(bool new_handle,bool increment)
{
    if(new_handle == TRUE)
    {
        if (increment == TRUE)
        {
            f_newest_handle = f_newest_handle + 1;
        }
        else
        {
            f_newest_handle = f_newest_handle - 1;
        }
    }
    else
    {
        if( MAX_NUM_RF_REMOTES == 1)
        {
            f_oldest_handle = f_newest_handle;
        }
        else
        {
            if (increment == TRUE)
            {
                f_oldest_handle = f_oldest_handle + 1;
            }
            else
            {
                f_oldest_handle = f_oldest_handle - 1;
            }
        }
    }
}

/******************************************************************************
 * Function:      SHIM_RFGetNewAndOldIndex()
 * Inputs:        bool new_handle : Tells the function whether Newest or Oldest
 *                Handle indx is needed.
 * Ouputs:        None
 * Returns:       Integer : Index of array Element
 * Description:   To get the indx of newest or oldest Remote added in the
 *                pairedRFRemote[] array.
 ******************************************************************************/
static int SHIM_RFGetNewAndOldIndex(bool new_handle)
{
    int indx = 0;
    long f_handle;
    if(new_handle == TRUE)
    {
        f_handle = f_newest_handle;
    }
    else
    {
        f_handle = f_oldest_handle;
    }
    for (indx=0; indx<MAX_NUM_RF_REMOTES;indx++)
    {
        if ((gRFRemote.control_device.pairedRFRemote[indx].rfRemoteHandle) == f_handle)
            break;
    }
    return indx;
}

/******************************************************************************
 * Function:      SHIM_RF_GetPairingTableInfo()
 * Inputs:        uint32_t total_pair : Number of devices paired
 * Ouputs:        RF4CECtrlPairedDeviceInfoEx2 *pairingdeviceInfo
 * Returns:       Integer : status of ioctl call
 * Description:   To get the pairing device info.
 ******************************************************************************/
static int SHIM_RF_GetPairingTableInfo(
                        uint32_t                        total_pair,
                        RF4CECtrlPairedDeviceInfoEx2    *pairingdeviceInfo)
{
    int rval;
    int i, address_byte;
    RF4CECtrlPairedDeviceInfoEx *deviceInfo = NULL;

    /* Use RF4CE_CTRL_GET_PAIRING_TABLE_EX when MSO profile not supported */
    if (SHIM_RF_IsMSOProfileSupported() == FALSE)
    {
        /* Allocating for the number of paired device */
        deviceInfo = (RF4CECtrlPairedDeviceInfoEx *)malloc(
                        total_pair * sizeof(RF4CECtrlPairedDeviceInfoEx));
        if (NULL != deviceInfo)
        {
            memset(deviceInfo, 0x00, total_pair * sizeof(RF4CECtrlPairedDeviceInfoEx));
            rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_GET_PAIRING_TABLE_EX, (void *)deviceInfo);
            if (rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "RF4CE_CTRL_GET_PAIRING_TABLE_EX Failed. errno = %d", errno);
            }
            else
            {
                /* Copying RF4CECtrlPairedDeviceInfoEx to
                 * RF4CECtrlPairedDeviceInfoEx2 only upto MAX_NUM_RF_REMOTES
                 */
                for (i = 0; i < MAX_NUM_RF_REMOTES; i++)
                {
                    for (address_byte = (SADDR_EXT_LEN - 1); address_byte >= 0; address_byte--)
                    {
                        pairingdeviceInfo[i].address[address_byte] = deviceInfo[i].address[address_byte];
                    }
                    pairingdeviceInfo[i].numSupportedProfiles = deviceInfo[i].numSupportedProfiles;
                    memcpy(pairingdeviceInfo[i].profileIds,
                           deviceInfo[i].profileIds,
                           sizeof(uint16_t) * RF4CE_CTRL_MAX_PROFILES);
                    pairingdeviceInfo[i].sourceNetworkAddress = deviceInfo[i].sourceNetworkAddress;
                    pairingdeviceInfo[i].destinationNetworkAddress = deviceInfo[i].destinationNetworkAddress;
                    pairingdeviceInfo[i].panID = deviceInfo[i].panID;
                    pairingdeviceInfo[i].logicalChannel = deviceInfo[i].logicalChannel;
                    pairingdeviceInfo[i].nodeCapabilities = deviceInfo[i].nodeCapabilities;
                    pairingdeviceInfo[i].frameCounter = deviceInfo[i].frameCounter;
                    memcpy(pairingdeviceInfo[i].linkKey, deviceInfo[i].linkKey, sizeof(uint8_t) * 16);
                    pairingdeviceInfo[i].index = 0;
                    pairingdeviceInfo[i].flags = 0;
                }
            }
            free(deviceInfo);
        }
    }
    else
    {
        rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_GET_PAIRING_TABLE_EX2, (void *)pairingdeviceInfo);
        if (rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "RF4CE_CTRL_GET_PAIRING_TABLE_EX2 Failed. errno = %d", errno);
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"SHIM_RF_GetPairingTableInfo() total_pair=%d rval = %d ", total_pair, rval);
    return rval;
}

/******************************************************************************
 * Function:      SHIM_RF_ProcessPairingSuccess()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS : return status OK/NOT_OK
 * Description:   Update the pairing information and notify to CORE.
 ******************************************************************************/
static HDI_STATUS SHIM_RF_ProcessPairingSuccess(void)
{
    HDI_STATUS retval = NOT_OK;
    OS_STATUS os_status = NOT_OK;
    HDI_PL_RF4CE_DEVICE_PAIRING_STATUS pairing_status_payload;

    if (SHIM_RF_PopulatePairingInfo() < 0)
    {
        f_current_handle = INVALID_HANDLE;
        f_pairing_state = USRIO_RF_PAIRING_UNSUCCESSFUL;
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"SHIM_RF_PopulatePairingInfo() Failed. errno = %d ", errno);
    }
    else
    {
        retval = OK;
        f_current_handle = f_newest_handle;
        f_pairing_state = USRIO_RF_PAIRING_SUCCESSFUL;

        pairing_status_payload.device_handle = f_newest_handle;
        pairing_status_payload.pairing_status = HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS;
        os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_PAIRING_STATUS_EVENT,
            &pairing_status_payload,sizeof(HDI_PL_RF4CE_DEVICE_PAIRING_STATUS));
        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS notify Failed.");
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS: OSQPostToCore returned success %u\n");
        }
    }
    return retval;
}

/******************************************************************************
 * Function:      SHIM_RF_ProcessPairingTimeout()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS : return status OK/NOT_OK
 * Description:   Reset the pairing information and notify to CORE.
 ******************************************************************************/
static HDI_STATUS SHIM_RF_ProcessPairingError(uint32_t events)
{
    HDI_STATUS retval = NOT_OK;
    OS_STATUS os_status;
    HDI_PL_RF4CE_DEVICE_PAIRING_STATUS pairing_status_payload;

    f_current_handle = INVALID_HANDLE;
    f_pairing_state = USRIO_RF_PAIRING_UNSUCCESSFUL;

    pairing_status_payload.device_handle = f_current_handle;

    retval = SHIM_MapValidationError(events, &pairing_status_payload.pairing_status);
    if(OK == retval)
    {
	    os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_PAIRING_STATUS_EVENT,
	        &pairing_status_payload,sizeof(HDI_PL_RF4CE_DEVICE_PAIRING_STATUS));

        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"%d notify Failed.",pairing_status_payload.pairing_status);
        }
        else
        {
            retval = OK;
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"%d: OSQPostToCore returned success\n",pairing_status_payload.pairing_status);
        }
    }
    return retval;
}

/******************************************************************************
 * Function:      SHIM_RF_ProcessPairingKey()
 * Inputs:        RF4CECtrlPairedDeviceInfoEx2 *pairingdeviceInfo
 * Ouputs:        None
 * Returns:       None
 * Description:   Notify the pairing key to CORE.
 ******************************************************************************/
static void SHIM_RF_ProcessPairingKey(RF4CECtrlPairedDeviceInfoEx2 *pairingdeviceInfo)
{
    OS_STATUS os_status;
    HDI_PL_RF4CE_DEVICE_PAIRING_INFO pairing_key_info_payload;
#ifdef RF_RCU_MSO_VALIDATION_SUPPORT
    long rand_num;

    rand_num = SHIM_RF_GenerateKeys(MAX_GENERATED_NUMBER);
    pairing_key_info_payload.pairing_keys[0] = (((rand_num / 10) / 10) % 10)+0x30;
    pairing_key_info_payload.pairing_keys[1] = ((rand_num / 10) % 10)+0x30;
    pairing_key_info_payload.pairing_keys[2] = (rand_num % 10)+0x30;
    pairing_key_info_payload.pairing_keys[3] = '\0';
#else
    pairing_key_info_payload.pairing_keys[0] = pairingdeviceInfo->linkKey[0]+0x30;
    pairing_key_info_payload.pairing_keys[1] = pairingdeviceInfo->linkKey[1]+0x30;
    pairing_key_info_payload.pairing_keys[2] = pairingdeviceInfo->linkKey[2]+0x30;
    pairing_key_info_payload.pairing_keys[3] = '\0';
#endif
    pairing_key_info_payload.device_handle = f_newest_handle;
    f_current_handle = f_newest_handle;
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF: post to core with keys %s\n",pairing_key_info_payload.pairing_keys);
    os_status = OSQPostToCore(HDI_EV_RF4CE_DEVICE_PAIRING_KEY_EVENT, &pairing_key_info_payload,sizeof(HDI_PL_RF4CE_DEVICE_PAIRING_INFO));
    if(os_status != OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_EVENT_MSO_DEVICE_PAIRED: OSQPostToCore returned %u\n", os_status);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"RF4CE_CTRL_EVENT_MSO_DEVICE_PAIRED event posted to core\n");
    }
}

/******************************************************************************
 * Function:      SHIM_RF_ProcessUnPaired()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS : return status OK/NOT_OK
 * Description:   Reset the pairing information and notify to CORE.
 ******************************************************************************/
static HDI_STATUS SHIM_RF_ProcessUnPaired(void)
{
    HDI_STATUS retval = NOT_OK;
    OS_STATUS os_status;
    HDI_PL_RF4CE_DEVICE_UNPAIRING_STATUS unpairing_status_payload;

    if (SHIM_RF_PopulatePairingInfo() < 0)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"SHIM_RF_PopulatePairingInfo() Failed. errno = %d ", errno);
    }
    else
    {
        unpairing_status_payload.device_handle = 0; /* To Do: Get removed device handle and notify */
        unpairing_status_payload.unpairing_status = HDI_RF4CE_DEVICE_UNPAIRING_STATUS_SUCCESS;
        os_status = OSQPostToCore(HDISHIM_EV_RF4CE_DEVICE_UNPAIRING_STATUS_EVENT,
            &unpairing_status_payload,sizeof(HDI_PL_RF4CE_DEVICE_UNPAIRING_STATUS));
        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"HDI_RF4CE_DEVICE_UNPAIRING_STATUS_SUCCESS notify Failed.");
        }
        else
        {
            retval = OK;
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HDI_RF4CE_DEVICE_UNPAIRING_STATUS_SUCCESS: OSQPostToCore returned success \n");
        }
    }
    return retval;
}


/******************************************************************************
 * Function:      SHIM_RF_IsMSOProfileSupported()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       bool - whether MSO profile supported or not
 * Description:   To check whether RF4CE_PROFILE_MSO profile supported or not.
 *
 * Note: Currently MSO support enabled by default
 *       if SHIM_CONFIG_RF_RCU_MSO_SUPPORT enabled. To to be removed.
 ******************************************************************************/
static bool SHIM_RF_IsMSOProfileSupported(void)
{
    bool is_supported = FALSE;

#ifdef SHIM_CONFIG_RF_RCU_MSO_SUPPORT
    is_supported = TRUE;
#else
    int loopVar;
    uint16_t profile_supported[MAX_RF4CE_CTRL_PROFILES_SUPPORTED] = {0};

    if (USERIO_RF_KEYS_IOCTL (gRFRemote.control_device.fd, RF4CE_CTRL_GET_SUPPORTED_PROFILES,(void *)profile_supported) < 0)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_SUPPORTED_PROFILES Failed. errno = %d ", errno);
    }
    else
    {
        for (loopVar = 0; loopVar < MAX_RF4CE_CTRL_PROFILES_SUPPORTED; loopVar ++)
        {
            if (profile_supported[loopVar] == RF4CE_PROFILE_MSO)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT, SHIM_LOG_DEBUG_HIGH, "MSO profile supported");
                is_supported = TRUE;
                break;
            }
        }
    }
#endif /* SHIM_CONFIG_RF_RCU_MSO_SUPPORT */
    return is_supported;
}
/******************************************************************************
 * Function:      HDISHIM_GetRF4CENetworkInfo
 * Inputs:
 * Ouputs:        HDISHIM_RF4CECtrlNetworkInfo *
 * Returns:       status OK if no issues , NOT_OK otherwise
 * Description:   Fetches the Network Info
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_GetRF4CENetworkInfo(HDISHIM_RF4CECtrlNetworkInfo * networkInfo )
{
    HDI_STATUS retVal = NOT_OK;
    int32_t fd = INVALID_HANDLE;

    if(networkInfo != NULL)
    {
        fd = SHIM_RF_GetRFDeviceFD(&gRFRemote.control_device);

        if((fd != INVALID_HANDLE) && (INVALID_PAN_ID != gRFRemote.control_device.nwInfo.panID))
        {
            networkInfo->panID = gRFRemote.control_device.nwInfo.panID;
            networkInfo->shortAddress = gRFRemote.control_device.nwInfo.shortAddress;
            memcpy(networkInfo->address, gRFRemote.control_device.nwInfo.address, RF4CE_DEVICE_ADDRESS_LENGTH);

            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HDISHIM_GetRF4CENetworkInfo PANID:%d shortAddress:%d", networkInfo->panID, networkInfo->shortAddress);
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"GET_NETWORK_INFO %X:%X:%X:%X:%X:%X:%X:%X ",
                                                                                networkInfo->address[0], networkInfo->address[1],
                                                                                networkInfo->address[2], networkInfo->address[3], networkInfo->address[4],
                                                                                networkInfo->address[5], networkInfo->address[6], networkInfo->address[7] );
            retVal = OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"fd:0x%X networkInfo:%p retval:0x%X", fd, networkInfo, retVal);

    return retVal;
}

static int32_t SHIM_RF_GetCurrentChannelNo (int32_t bkCh1, int32_t bkCh2)
{
    int32_t supportedChannels[] = {15, 20, 25}; /*TODO: In Future, if required change it to configuration*/
    int32_t noOfChannelsSupported = 3;
    int32_t sumOfChannel = 0;
    int32_t loopCount = 0;

    for (loopCount = 0; loopCount < noOfChannelsSupported; loopCount++)
    {
        sumOfChannel += supportedChannels[loopCount];
    }

    return sumOfChannel - (bkCh1 + bkCh2);
}

/******************************************************************************
 * Function:      HDIGet_RF4CEAgilityInfo
 * Inputs:
 * Ouputs:        HDISHIM_RF4CECtrlAgility *
 * Returns:       status OK if no issues , NOT_OK otherwise
 * Description:   Fetches the Agility Info
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_GetRF4CEAgilityInfo(HDISHIM_RF4CECtrlAgility * agility_info)
{
    int32_t fd = INVALID_HANDLE;
    HDI_STATUS retval = NOT_OK;
	RF4CECtrlGetDiagnostic diagnostic = {{0}};
    bool isAgilitySupported = FALSE;

    fd = SHIM_RF_GetRFDeviceFD(&gRFRemote.control_device);

	if((agility_info != NULL) && (fd != INVALID_HANDLE))
	{
        isAgilitySupported = gRFRemote.control_device.diagnosticsCaps.isAgilitySupported;

        if(isAgilitySupported == TRUE)
        {
            diagnostic.diagnostic.constant = RF4CE_CTRL_CONSTANT_DIAGNOSTICS_AGILITY;
            retval = SHIM_RF_GetRFDeviceDiagnostics(&gRFRemote.control_device, &diagnostic);

            if(OK == retval)
            {
                agility_info->agilityThreshold       = diagnostic.u.agility.agilityThreshold;
                agility_info->transmitFailures       = diagnostic.u.agility.transmitFailures;
                agility_info->currentChan            = SHIM_RF_GetCurrentChannelNo(diagnostic.u.agility.bkChan1, diagnostic.u.agility.bkChan2);
                agility_info->bkChan1                = diagnostic.u.agility.bkChan1;
                agility_info->transmitFailureBkChan1 = diagnostic.u.agility.transmitFailureBkChan1;
                agility_info->bkChan2                = diagnostic.u.agility.bkChan2;
                agility_info->transmitFailureBkChan2 = diagnostic.u.agility.transmitFailureBkChan2;

                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Constant:%x ", diagnostic.diagnostic.constant);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY Threshold=%d ",  diagnostic.u.agility.agilityThreshold);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY transmitFailures=%d ", diagnostic.u.agility.transmitFailures);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY currentChannel=%d ", agility_info->currentChan);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY bkChan1=%d ",  diagnostic.u.agility.bkChan1);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY transmitFailureBkChan1=%d ",  diagnostic.u.agility.transmitFailureBkChan1);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY bkChan2=%d ",  diagnostic.u.agility.bkChan2);
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY transmitFailureBkChan2=%d ",  diagnostic.u.agility.transmitFailureBkChan2);
            }
        }
    }

	USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY fd=0x%X retval=0x%X isAgilitySupported:%d agility_info:%p\n",  fd, retval, isAgilitySupported, agility_info);

	return retval;
}

static HDI_STATUS SHIM_RF_GetRF4CEDeviceLinkQuality(HDISHIM_RF4CECtrlLinkQuality * linkQuality)
{
    int32_t fd = INVALID_HANDLE;
    HDI_STATUS retval = NOT_OK;
    RF4CECtrlGetDiagnostic diagnostic = {{0}};
    bool isSupported = FALSE;

    fd = SHIM_RF_GetRFDeviceFD(&gRFRemote.control_device);

    if((linkQuality != NULL) && (fd != INVALID_HANDLE))
    {
        isSupported = gRFRemote.control_device.diagnosticsCaps.isLinkQualitySupported;

        if(isSupported == TRUE)
        {
            diagnostic.diagnostic.constant = RF4CE_CTRL_CONSTANT_DIAGNOSTICS_LINK_QUALITY;

            memcpy(diagnostic.u.linkQuality.address, linkQuality->address, RF4CE_DEVICE_ADDRESS_LENGTH);

            retval = SHIM_RF_GetRFDeviceDiagnostics(&gRFRemote.control_device, &diagnostic);

            if(OK == retval)
            {
                linkQuality->linkQuality = diagnostic.u.linkQuality.linkQuality ;


                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DIAGNOSTICS_LINK_QUALITY %X:%X:%X:%X:%X:%X:%X:%X ",
                                                                                    linkQuality->address[0], linkQuality->address[1],
                                                                                    linkQuality->address[2], linkQuality->address[3], linkQuality->address[4],
                                                                                    linkQuality->address[5], linkQuality->address[6], linkQuality->address[7] );
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_LINK_QUALITY linkQuality=%d ", linkQuality->linkQuality);
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," DIAGNOSTICS_AGILITY fd=0x%X retval=0x%X isSupported:%d linkQuality:%p\n",  fd, retval, isSupported, linkQuality);

    return retval;
}


/******************************************************************************
 * Function:      HDISHIM_GetRF4CE_DeviceDiagnosticInfo
 * Inputs:        HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO  -> HDISHIM_RF4CEIEEEAddress
 * Ouputs:        HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO  -> HDISHIM_RF4CECtrlLinkQuality
                  HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO  -> pairingdeviceInfo
 * Returns:       status OK if no issues , NOT_OK otherwise
 * Description:   Fetches the Link quality & Remote Device info - Per device
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_GetRF4CE_DeviceDiagnosticInfo(HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO * dev_diagnostic )
{
    UBYTE rem_index=0;
    HDI_STATUS retval = NOT_OK;
    HDISHIM_RF4CECtrlLinkQuality linkQuality;
    int32_t prof_index = 0;

    if(NULL != dev_diagnostic)
    {
        memcpy(linkQuality.address,dev_diagnostic->address,RF4CE_DEVICE_ADDRESS_LENGTH);
        retval = SHIM_RF_GetRF4CEDeviceLinkQuality(&linkQuality);

        if(OK == retval)
        {
            dev_diagnostic->Link_Quality.linkQuality = linkQuality.linkQuality;
            memcpy(dev_diagnostic->Link_Quality.address, linkQuality.address, RF4CE_DEVICE_ADDRESS_LENGTH);  /*This is not required*/
        }

        for (rem_index = 0;rem_index < MAX_NUM_RF_REMOTES;rem_index++)
        {
            if (memcmp(gRFRemote.control_device.pairedRFRemote[rem_index].pairedRFRemoteAddress , dev_diagnostic->address,RF4CE_DEVICE_ADDRESS_LENGTH)==0)
                break;
        }

        if(rem_index != MAX_NUM_RF_REMOTES)
        {
            dev_diagnostic->pairingdeviceInfo.numSupportedProfiles = gRFRemote.control_device.pairedRFRemote[rem_index].numSupportedProfiles;
            dev_diagnostic->pairingdeviceInfo.sourceNetworkAddress = gRFRemote.control_device.pairedRFRemote[rem_index].sourceNetworkAddress;
            dev_diagnostic->pairingdeviceInfo.destinationNetworkAddress = gRFRemote.control_device.pairedRFRemote[rem_index].destinationNetworkAddress ;
            dev_diagnostic->pairingdeviceInfo.panID = gRFRemote.control_device.pairedRFRemote[rem_index].panID;

            /*TODO: Validate for the buffer overflow/underflow*/
            memcpy(dev_diagnostic->pairingdeviceInfo.profileIds,gRFRemote.control_device.pairedRFRemote[rem_index].profileIds,gRFRemote.control_device.pairedRFRemote[rem_index].numSupportedProfiles);

            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DeviceDiagnosticInfo %X:%X:%X:%X:%X:%X:%X:%X ",
                                                                                linkQuality.address[0], linkQuality.address[1],
                                                                                linkQuality.address[2], linkQuality.address[3], linkQuality.address[4],
                                                                                linkQuality.address[5], linkQuality.address[6], linkQuality.address[7] );
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DeviceDiagnosticInfo numSupportedProfiles=%d ", dev_diagnostic->pairingdeviceInfo.numSupportedProfiles);
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DeviceDiagnosticInfo sourceNetworkAddress=0x%X ", dev_diagnostic->pairingdeviceInfo.sourceNetworkAddress);
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DeviceDiagnosticInfo destinationNetworkAddress=0x%X ", dev_diagnostic->pairingdeviceInfo.destinationNetworkAddress);
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DeviceDiagnosticInfo panID=0x%X ", dev_diagnostic->pairingdeviceInfo.panID);

            for(prof_index=0;prof_index <  dev_diagnostic->pairingdeviceInfo.numSupportedProfiles;prof_index++)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"profileIds=0x%X ", dev_diagnostic->pairingdeviceInfo.profileIds[prof_index]);
            }

        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR," Input IEEE Address doesnt match with the available paired devices ");
            retval = NOT_OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"DeviceDiagnosticInfo dev_diagnostic=0x%X retval:0x%X", dev_diagnostic, retval);

    return retval;
}

/******************************************************************************
 * Function:      SHIM_RF_PopulatePairingInfo()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       Integer : status of ioctl call
 * Description:   Populates the pairing information
 ******************************************************************************/
static int SHIM_RF_PopulatePairingInfo(void)
{
    uint32_t total_pair;
    int rval,i,address_byte;
    RF4CECtrlPairedDeviceInfoEx2 pairingdeviceInfo[MAX_NUM_RF_REMOTES];
    HDI_STATUS retVal = NOT_OK;

    /* Get the capabilities supported by the RF device */
    rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair);
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "USERIO_RF_KEYS_IOCTL RF4CE_CTRL_GET_NUM_PAIRED_DEVICES failed");
    }
    else
    {
        retVal = OK;
       USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "SHIM_RF_PopulatePairingInfo total_pair:%d ", total_pair);

        /* Get the paired device info */
        if ((total_pair > 0) && (-1 == (rval = SHIM_RF_GetPairingTableInfo(total_pair, pairingdeviceInfo))))
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "SHIM_RF_GetPairingTableInfo() failed");
        }

        if (total_pair > MAX_NUM_RF_REMOTES)
        {
            total_pair = MAX_NUM_RF_REMOTES;
        }

        for (i = 0;i < MAX_NUM_RF_REMOTES;i++)
        {
            if(i < total_pair)
            {
                for (address_byte = (SADDR_EXT_LEN - 1); address_byte >= 0; address_byte--)
                {
                    gRFRemote.control_device.pairedRFRemote[i].pairedRFRemoteAddress[address_byte] = pairingdeviceInfo[i].address[address_byte];
                }
                gRFRemote.control_device.pairedRFRemote[i].rfRemoteHandle = i;

                gRFRemote.control_device.pairedRFRemote[i].numSupportedProfiles = pairingdeviceInfo[i].numSupportedProfiles;
                gRFRemote.control_device.pairedRFRemote[i].sourceNetworkAddress = pairingdeviceInfo[i].sourceNetworkAddress;
                gRFRemote.control_device.pairedRFRemote[i].destinationNetworkAddress = pairingdeviceInfo[i].destinationNetworkAddress;
                gRFRemote.control_device.pairedRFRemote[i].panID = pairingdeviceInfo[i].panID;
                gRFRemote.control_device.pairedRFRemote[i].logicalChannel = pairingdeviceInfo[i].logicalChannel;
                gRFRemote.control_device.pairedRFRemote[i].nodeCapabilities = pairingdeviceInfo[i].nodeCapabilities;
                gRFRemote.control_device.pairedRFRemote[i].frameCounter = pairingdeviceInfo[i].frameCounter;

                memcpy(gRFRemote.control_device.pairedRFRemote[i].profileIds,
                        pairingdeviceInfo[i].profileIds,
                       sizeof(uint16_t) * RF4CE_CTRL_MAX_PROFILES);

               USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "SHIM_RF_PopulatePairingInfo: i:%d NoOfProfile:%d logicalChannel:%d panID:%d Profile[%d]",
                                        i,
                                        gRFRemote.control_device.pairedRFRemote[i].numSupportedProfiles,
                                        gRFRemote.control_device.pairedRFRemote[i].logicalChannel,
                                        gRFRemote.control_device.pairedRFRemote[i].panID,
                                        gRFRemote.control_device.pairedRFRemote[i].profileIds[0]);
            }
            else
            {
                memset(&gRFRemote.control_device.pairedRFRemote[i], 0x00, sizeof(SHIM_RF_REMOTE));
                gRFRemote.control_device.pairedRFRemote[i].rfRemoteHandle = INVALID_HANDLE;

                gRFRemote.control_device.pairedRFRemote[i].numSupportedProfiles = 0;
                gRFRemote.control_device.pairedRFRemote[i].sourceNetworkAddress = 0;
                gRFRemote.control_device.pairedRFRemote[i].destinationNetworkAddress = 0;
                gRFRemote.control_device.pairedRFRemote[i].panID = 0;
                gRFRemote.control_device.pairedRFRemote[i].logicalChannel = 0;
                gRFRemote.control_device.pairedRFRemote[i].nodeCapabilities = 0;
                gRFRemote.control_device.pairedRFRemote[i].frameCounter = 0;

                memset(gRFRemote.control_device.pairedRFRemote[i].profileIds,
                        0,
                       sizeof(uint16_t) * RF4CE_CTRL_MAX_PROFILES);

                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR, "SHIM_RF_PopulatePairingInfo: i:%d NoOfProfile:%d logicalChannel:%d panID:%d Profile[%d]",
                                         i,
                                         gRFRemote.control_device.pairedRFRemote[i].numSupportedProfiles,
                                         gRFRemote.control_device.pairedRFRemote[i].logicalChannel,
                                         gRFRemote.control_device.pairedRFRemote[i].panID,
                                         gRFRemote.control_device.pairedRFRemote[i].profileIds[0]);

            }
        }
        if (total_pair != 0)
        {
            f_oldest_handle = 0;
            f_newest_handle = total_pair -1;
        }
    }
    return retVal;
}

HDI_STATUS SHIM_ProcessResetRFDevice(BOOLEAN reset)
{
    HDI_STATUS retval = NOT_OK;
    OS_STATUS os_status;
    HDI_PL_RF4CE_RESET_STATUS reset_status_payload;

    retval = SHIM_RF_CloseRFRemoteDevices();
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_CloseRFRemoteDevices retval:0x%X ", retval);

    retval = SHIM_RF_ResetRF4CEDevice(&gRFRemote.control_device, reset);
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_ResetRF4CEDevice retval:0x%X reset=%d", retval, reset);

/*
 *  Currently driver is returning errno 22 is RF4CE_CTRL_GET_CAPS_EX_VERSIONS is invoked after RESET.
 *   if(retval == OK)
 *   {
 *       retval = SHIM_RF_GetRFDeviceCapability(&gRFRemote.control_device);
 *   }
 *   USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceCapability retval:0x%X", retval);
 *
 *   retval = OK;
 */
    if(retval == OK)
    {
        retval = SHIM_RF_GetRFDeviceNetworkInfo(&gRFRemote.control_device);
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceNetworkInfo retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_PopulatePairingInfo();
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_PopulatePairingInfo retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_SubscribeRF4CEEvents();
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_SubscribeRF4CEEvents retval:0x%X", retval);

    if(retval == OK)
    {
        retval = SHIM_RF_GetRFDeviceDiagnosticsCaps(&gRFRemote.control_device);
    }
    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_GetRFDeviceDiagnosticsCaps retval:0x%X", retval);

    retval = SHIM_RF_OpenRFRemoteDevice();

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_RF_OpenRFRemoteDevice retval:0x%X", retval);

    if(retval == OK)
    {
        reset_status_payload.reset_status = HDI_RF4CE_STATUS_SUCCESS;
    }
    else
    {
        reset_status_payload.reset_status = HDI_RF4CE_STATUS_FAILED;
    }

    os_status = OSQPostToCore(HDISHIM_EV_RF4CE_DEVICE_RESET_STATUS_EVENT,
                                    &reset_status_payload,sizeof(HDI_PL_RF4CE_RESET_STATUS));
    if(os_status != OK)
    {
        retval = NOT_OK;
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"HDISHIM_EV_RF4CE_DEVICE_UNPAIRING_STATUS_EVENT notify Failed.");
    }
    else
    {
        retval = OK;
    }

    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM_ProcessResetRFDevice reset=%d retVal=%d", reset_status_payload.reset_status, retval);

    return retval;
}

#ifdef SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING
/******************************************************************************
 * Function:      SHIM_RF_RestrictMaxNumOfPairingDevices()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS : status of ioctl call
 * Description:   Restricts Maximum Number of Pairing Devices to SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING.
 *                This can be done when no devices are paired.
 ******************************************************************************/
static HDI_STATUS SHIM_RF_RestrictMaxNumOfPairingDevices(void)
{
    HDI_STATUS retval = OK;
    int rval;
    uint32_t total_pair = 0, size = 0;

    rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_GET_PAIRING_TABLE_MAX_SIZE,(void *) &size);

    if(rval != CDI_OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_PAIRING_TABLE_MAX_SIZE failed. errno = %d ", errno);
        retval = NOT_OK;
    }
    else if (size > SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING)
    {
        rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,(void *) &total_pair);

        if(rval != CDI_OK)
        {
            USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_GET_NUM_PAIRED_DEVICES failed. errno = %d ", errno);
            retval = NOT_OK;
        }
        else if (total_pair == 0)
        {
            /* RF4CE_CTRL_RESTRICT_PAIRING_TABLE_MAX_SIZE can be done when no devices are paired. */
            total_pair = SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING;
            rval = USERIO_RF_KEYS_IOCTL(gRFRemote.control_device.fd, RF4CE_CTRL_RESTRICT_PAIRING_TABLE_MAX_SIZE,(void *) &total_pair);

            if(rval != CDI_OK)
            {
                USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF4CE_CTRL_RESTRICT_PAIRING_TABLE_MAX_SIZE failed. errno = %d ", errno);
                retval = NOT_OK;
            }
            else
            {
                retval = OK;
            }
        }
        else
        {
            retval = OK;
        }
    }

    return retval;
}
#endif /* SHIM_CONFIG_RF4CE_RESTRICT_MAX_PAIRING */
#endif /*USR_IO_RF_REMOTE_SUPPORTED*/



