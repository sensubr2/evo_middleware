/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  Sky Mexico
*  Task/Module Name    :  FTM
*  File Name           :  ftm_util.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  Utilities used by FTM module
*                      :
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#include <string.h>     /* for memcpy */
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apiftm.h"
#include "apirtc.h"
#include "rtc.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"
#include "coretask.h"
#include "apievent.h"

extern OS_EVENT *FTM_EV_QUEUE;

/******************************************************************************
                              Local Constants
******************************************************************************/

#define FTM_STATE_ACQUISITION_WAIT_TIME     100U


/******************************************************************************
                              Local Variables
******************************************************************************/


/* Array of mutexes that is accessed through internal API */
static OS_EVENT *f_ftm_mutexes[FTM_NUMBER_OF_MUTEX];

/* Flag to store if the ui has registered for FTM status events. */
static BOOLEAN f_ftm_ui_registered;

/* Flag to store whether the FTM task has fully initialized */
static BOOLEAN f_ftm_task_initialized = FALSE;

/* Stores the FTM information for APIFTMGetAvailable */
static FTM_SYSTEM_INFO f_ftm_sys_info =
                        {
                            FALSE,
                            FTM_UNINITIALISED_REGISTRAION,
                            FTM_DETECTION_UNKNOWN,
                            0L,
                            0u,
                            0u,
                            0UL,
                            0UL,
                            0UL,
                            0UL,
                            0UL,
                            0u,
                            0u
                        };

/* Timer for APIFTMEnableEvents, so if no FTM is registered within 4 seconds
   then Core automatically tells the UI there is no enabled FTMs*/
static ULONG f_ftm_detect_timer = INVALID_TIMER_ID;

/* Set to true if we are in a re registering state and need to call
   ftm_RestartAtLastService to restore last tune */
static BOOLEAN f_ftm_reregistering = FALSE;

/******************************************************************************
                              External Functions
******************************************************************************/

/******************************************************************************
 *  Function Name : FTMGetFTMRegistered
 *  Description   : Gets the FTM is registered flag - if state is unknown
 *                    we'll return false
 *
 *  Arguments In  : detected     Boolean to set detected flag to.
 *
 *  Returns       : None
 *****************************************************************************/
BOOLEAN FTMGetFTMRegistered(void)
{
    return (f_ftm_sys_info.status == FTM_REGISTERED) ? TRUE : FALSE;
}

/******************************************************************************
 * Function Name  : APIFTMGetAvailable()
 * Description    : This function is used to determine if an FTM is available
 *                  on the system, and also can be used to get the system
 *                  information
 *
 * Parameters:    : FTM_SYSTEM_INFO   ftm_info   FTM Information
 *
 * Returns:       : FTM_STATUS_OK - Function Successful
 *                  FTM_STATUS_ERROR - Function unsuccessful
 *                  FTM_STATUS_NOT_AVAILABLE - No FTM is present
 *****************************************************************************/
FTM_STATUS APIFTMGetAvailable(FTM_SYSTEM_INFO *ftm_info)
{
    FTM_STATUS status = FTM_STATUS_ERROR;

    if (ftm_info != NULL)
    {
        *ftm_info = f_ftm_sys_info;

        status = (f_ftm_sys_info.available) ? FTM_STATUS_OK : FTM_STATUS_NOT_AVAILABLE;
    }

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "APIFTMGetAvailable:",
        "available(%d), status(%d), detected(%d)",ftm_info->available, ftm_info->status,
        ftm_info->detected));

    return (status);
}

/******************************************************************************
 * Function Name  : APIFTMEnableEvents()
 * Description    : Enables the receipt of events from the SWM. Also posts the
 *                  FTM_EV_UI_ENABLE_FTM event to the FTM state machine to
 *                  force tuner registration events to be sent to the UI
 *
 * Parameters:    : N/A
 *
 * Returns:       : FTM_STATUS_OK - Successfully enabled the receipt of events from SWM

 *****************************************************************************/
FTM_STATUS APIFTMEnableEvents(void)
{
    FTM_STATUS status = FTM_STATUS_OK;

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "APIFTMEnableEvents()", "-->"));

    f_ftm_ui_registered = TRUE;

    (void)ftm_PostEvent(FTM_EV_UI_ENABLE_FTM, NULL, 0);

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "APIFTMEnableEvents()", "<--"));

    return (status);
}

/******************************************************************************
 * Function Name  : APIFTMGetConnectionStatus()
 * Description    :  Returns the current FTM connection status
 *
 * Parameters:    : FTM_CONNECTION_STATUS *ftm_connection_status
 *
 * Returns:       : FTM_STATUS_OK - connection status is valid
 *                  FTM_STATUS_BAD_PARAMETER - pointer parameter is NULL
 *                  FTM_STATUS_FTM_NOT_ENABLED - FTM was not enable on this platform
 *                  FTM_STATUS_NOT_AVAILABLE - FTM is not available on this platform
 *****************************************************************************/
FTM_STATUS APIFTMGetConnectionStatus( FTM_CONNECTION_STATUS *ftm_connection_status )
{

    FTM_STATUS ftm_status = FTM_STATUS_NOT_OK;
    FTM_STATES ftm_state = FTM_STATE_SYSTEM_IDLE;

    /* check for null pointer */
    if (ftm_connection_status == NULL)
    {
        ftm_status = FTM_STATUS_BAD_PARAMETER;
    }

    /* check to see if FTM is supported */
    else if ( ! f_ftm_sys_info.available )
    {
        ftm_status = FTM_STATUS_NOT_AVAILABLE;
    }

    else
    {
        /* check to see if FTM has been enable */
        ftm_state = ftm_GetFTMState();
        if ( FTM_STATE_SYSTEM_IDLE == ftm_state )
        {
            ftm_status = FTM_STATUS_FTM_NOT_ENABLED;
        }
        else
        {
            /* we will have connection status  */
            ftm_status = FTM_STATUS_OK;

            /* return the saved SWM detection status */
            *ftm_connection_status = (ftm_uc_GetLastKnownSWMDetectionStatus() ? FTM_IS_CONNECTED : FTM_IS_DISCONNECTED);

            if( FTM_STATE_SYSTEM_LOST == ftm_state ) 
                *ftm_connection_status = FTM_IS_DISCONNECTED;
        }
    }

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "APIFTMGetConnectionStatus(), ",
        "status = %d, conn_state = %d", ftm_status, *ftm_connection_status ));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : APIFTMConnect()
 *  Description    : This API will initiate the SWM detection process by
 *                   posting the FTM_EV_CONNECT_FTM event to transition
 *                   the FTM state machine into the FTM_STATE_DETECTING state.
 *
 *  Parameters    : retry - Poll for FTM Availibility if set to true
 *
 *  Returns:       : OK
 *****************************************************************************/
STATUS APIFTMConnect(BOOLEAN retry)
{
    FTM_DETECTION_STATUS ftm_detection_status = ftm_GetFTMDetectionState();
    BOOLEAN bFTMRegistered = FTMGetFTMRegistered();
    FTM_REGISTRATION_STATUS ftm_registration_status = ftm_GetFTMRegistrationStatus();

    ftm_setPollFTMAvailibility(retry);

    if(ftm_detection_status != FTM_DETECTED)
    {
        if (bFTMRegistered != TRUE)
        {
            (void)ftm_PostEvent(FTM_EV_CONNECT_FTM, NULL, 0);
            ftm_setResendUIEvent(TRUE);
        }
    }
    else
    {
        if (bFTMRegistered != TRUE)
        {
            /* CQ211740 - If SWM is disconnected upon entering Repeat Satellite Setup,*
             * the FTM is not registered and is in the FTM_STATE_SYSTEM_LOST.         *
             * To enable the change from SWM to M/Switch without a reboot,            *
             * FTM_EV_CANCEL_CONNECT_FTM is called to push the FTM state machine to   *
             * IDLE. An FTM_NOT_DETECTED event is sent to the UI so that both SWM and *
             * M/switch options are dislayed to the users on Satellite Dish Setup     */

            if (FTM_STATE_SYSTEM_LOST == ftm_GetFTMState())
            {
                (void)ftm_PostEvent(FTM_EV_CANCEL_CONNECT_FTM, NULL, 0);
                ftm_sendFTMDetectionEvent(FTM_NOT_DETECTED);
            }
            else if (FTM_STATE_SYSTEM_IDLE == ftm_GetFTMState())
            {
                (void)ftm_PostEvent(FTM_EV_CONNECT_FTM, NULL, 0);
                ftm_setResendUIEvent(TRUE);
            }

            /*
             * CR523 - if SWM is full (no_more_addr), then we will tell UI that SWM is
             * detected (instead of waiting until after retrieving the 'version' of the SWM).
             * this way the UI get the event to unblock itself and to check for registration
             * state. This is done because the NUI does not enable the receipt of registration
             * event after detection event is received.In SWM full condition, SWM is detected but
             * it is not registered.
             */
            else if ( ftm_registration_status == FTM_NO_MORE_ADDRESS )
            {
                ftm_setResendUIEvent(TRUE);
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "APIFTMConnect()", ": SWM is FULL"));
            }

            else
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "APIFTMConnect()", ": SWM is not registered yet neither FULL nor Disconnected"));
            }

        }
        else
        {
            ftm_sendFTMDetectionEvent(FTM_DETECTED);
        }
    }

    return OK;
}

/******************************************************************************
 *  Function Name : APIFTMCancelConnect()
 *  Description    : This API will cancel the SWM detection process by
 *                   transitioning the FTM state machine into
 *                   FTM_STATE_SYSTEM_IDLE state if FTM is
 *                   not detected/registered
 *
 *
 *  Returns:       : OK
 *****************************************************************************/
STATUS APIFTMCancelConnect(void)
{
    ftm_setPollFTMAvailibility(FALSE);

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                      "APIFTMCancelConnect()", ": -->"));

    (void)ftm_PostEvent(FTM_EV_CANCEL_CONNECT_FTM, (void *)NULL, 0);

    return OK;
}

/******************************************************************************
                              Internal Functions
******************************************************************************/

/******************************************************************************
 *  Function Name : ftm_InitMutexes
 *  Description   : Initialise the mutually exclusive semaphores that control
 *                : access to the shared data.
 *
 *  Arguments In  : None
 *
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_InitMutexes(void)
{
    UBYTE i = 0;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_InitMuxes():",
        " -->"));

    /* Create the mutexes */
    for (i = 0U; i < (ULONG)FTM_NUMBER_OF_MUTEX; i++)
    {
        f_ftm_mutexes[i] = OSSemCreate(1U);
        FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_InitMuxes():",
            "FTM Mutex[%d] is 0x%p", i, f_ftm_mutexes[i]));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_InitMuxes():",
        " <--"));
}

/******************************************************************************
 *  Function Name : ftm_WaitOnMutex
 *  Description   : Wait on the given mutex
 *
 *  Arguments In  : mutex_id    Id of the mutex to wait for and lock.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_TIMEOUT
 *****************************************************************************/
FTM_STATUS ftm_WaitOnMutex(FTM_MUTEX_ID mutex_id, USHORT timeout)
{
    FTM_STATUS ret = FTM_STATUS_OK;
    UBYTE ubError = 0;

    if (mutex_id >= FTM_NUMBER_OF_MUTEX)
    {
        ret = FTM_STATUS_BAD_PARAMETER;
    }
    else
    {
        OSSemPend(f_ftm_mutexes[mutex_id], timeout, &ubError);

        if (ubError == OK)
        {
            ret = FTM_STATUS_OK;
        }
        else if (ubError == OS_TIMEOUT)
        {
            ret = FTM_STATUS_TIMEOUT;
        }
        else
        {
            ret = FTM_STATUS_NOT_OK;
        }
    }

    if (FTM_STATUS_OK != ret)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_WaitOnMutex():",
            " Couldn't get sem %08d", ret));
    }

    return ret;
}

/******************************************************************************
 *  Function Name : ftm_ReleaseMutex
 *  Description   : Release the given mutex
 *
 *  Arguments In  : mutex_id    Id of the mutex to release.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ReleaseMutex(FTM_MUTEX_ID mutex_id)
{
    FTM_STATUS ret = FTM_STATUS_OK;
    OS_STATUS status = OS_NO_ERR;

    if (mutex_id >= FTM_NUMBER_OF_MUTEX)
    {
        ret = FTM_STATUS_BAD_PARAMETER;
    }
    else
    {
        status = OSSemPost(f_ftm_mutexes[mutex_id]);

        if (status == OK)
        {
            ret = FTM_STATUS_OK;
        }
        else
        {
            ret = FTM_STATUS_NOT_OK;
        }
    }
    if (FTM_STATUS_OK != ret)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_ReleaseMutex():",
            " Couldn't free sem %08d", ret));
    }

    return ret;
}

/******************************************************************************
 *  Function Name : ftm_SetFTMDetected
 *  Description   : Sets the FTM is detected flag
 *
 *  Arguments In  : detected     Boolean to set detected flag to.
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_SetFTMDetected(BOOLEAN detected)
{
    if(detected == TRUE)
    {
        f_ftm_sys_info.detected = FTM_DETECTED;

        /* even in SWM_DETECTION mode, once we detect FTM,
           enable polling for the FTM availability */
        ftm_setPollFTMAvailibility(TRUE);
    }
    else
    {
        f_ftm_sys_info.detected = FTM_NOT_DETECTED;
    }

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "FTM detected = ", "%d",
        f_ftm_sys_info.detected ));
}

/******************************************************************************
 *  Function Name : ftm_GetFTMDetectionState
 *  Description   : Gets the FTM is detected flag
 *
 *  Arguments In  :
 *
 *  Returns       : FTM_DETECTION_STATUS -  FTM_DETECTED
 *                                          FTM_NOT_DETECTED
 *                                          FTM_DETECTION_UNKNOWN
 *                                          FTM_NO_HW_SUPPORT
 *****************************************************************************/
FTM_DETECTION_STATUS ftm_GetFTMDetectionState(void)
{
    return f_ftm_sys_info.detected;
}

/******************************************************************************
 *  Function Name : ftm_GetUIRegistered
 *  Description   : Gets the UI registered flag
 *
 *  Arguments In  :
 *
 *  Returns       : None
 *****************************************************************************/
BOOLEAN ftm_GetUIRegistered(void)
{
    return f_ftm_ui_registered;
}

/******************************************************************************
 *  Function Name : ftm_set_sys_status_info
 *  Description   : This function is used to set the system status information
 *                  used by APIFTMGetAvailable. Any non-NULL fields are updated.
 *
 *  Arguments In  : BOOLEAN         available       FTM Available
 *                  FTM_STATUS      ftm_stat        FTM Status
 *
 *  Returns       : N/A
 *****************************************************************************/
void ftm_set_sys_status_info(BOOLEAN *available,
                      FTM_REGISTRATION_STATUS *ftm_stat)
{
    if (available != NULL)
    {
        f_ftm_sys_info.available = *available;
    }

    if (ftm_stat != NULL)
    {
        f_ftm_sys_info.status = *ftm_stat;
    }

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "ftm_set_sys_status_info: ",
        "(avail %d), status(%d)", f_ftm_sys_info.available, f_ftm_sys_info.status));
}

/******************************************************************************
 *  Function Name : ftm_set_sys_version_info
 *  Description   : This function is used to set the system information used
 *                  by APIFTMGetAvailable. Any non-NULL fields are updated.
 *
 *  Arguments In  : NDS_TIME        update_time     Last update time
 *                  UBYTE           manufacturer    Manufacturer ID
 *                  UBYTE           model           Model No
 *                  ULONG           version1        FTM Firmware Version 1
 *                  ULONG           version2        FTM Firmware Version 2
 *                  UBYTE           in_use          FTM Firmware Bank in use
 *
 *  Returns       : N/A
 *****************************************************************************/
void ftm_set_sys_version_info(NDS_TIME *update_time,
                      UBYTE manufacturer,
                      USHORT model,
                      ULONG version1,
                      ULONG version2,
                      ULONG rtl_version,
                      ULONG serial_number,
                      ULONG caps_version,
                      UBYTE channels_supported,
                      UBYTE in_use)
{
    if (update_time != NULL)
    {
        f_ftm_sys_info.update_time = *update_time;
    }

    f_ftm_sys_info.manufacturer_id = manufacturer;
    f_ftm_sys_info.model_id = model;
    f_ftm_sys_info.bank_1_version = version1;
    f_ftm_sys_info.bank_2_version = version2;
    f_ftm_sys_info.rtl_version = rtl_version;
    f_ftm_sys_info.ftm_serial_number = serial_number;
    f_ftm_sys_info.caps_version = caps_version;
    f_ftm_sys_info.channels_supported = channels_supported;
    f_ftm_sys_info.bank_in_use = in_use;

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "ftm_set_sys_info(manu %i",
        " modl %i v1 %u v2 %u use %u rtl %u serial %u caps %u channels %u)",
                                (int) manufacturer,
                                (int) model,
                                version1,
                                version2,
                                in_use,
                                rtl_version,
                                serial_number,
                                caps_version,
                                channels_supported));
}


/******************************************************************************
 * Function Name  : ftm_initialise_system_info()
 * Description    : Function called to reset the system info. This will be
 *                 done when we are in the uninitialised state
 *
 * Parameters:    : void*     param
 *
 * Returns:       : N/A
 *****************************************************************************/
void ftm_initialise_system_info()
{
    /* available missing as we dont really want to reset it here  -
       it MUST be a one shot change and therefore never reset */
    f_ftm_sys_info.status               = FTM_IDLE;
    f_ftm_sys_info.update_time.mutc     = 0UL;
    f_ftm_sys_info.update_time.mjd      = 0u;
    f_ftm_sys_info.manufacturer_id      = 0u;
    f_ftm_sys_info.model_id             = 0u;
    f_ftm_sys_info.bank_1_version       = 0UL;
    f_ftm_sys_info.bank_2_version       = 0UL;
    f_ftm_sys_info.rtl_version          = 0UL;
    f_ftm_sys_info.ftm_serial_number    = 0UL;
    f_ftm_sys_info.caps_version         = 0UL;
    f_ftm_sys_info.channels_supported   = 0u;
    f_ftm_sys_info.bank_in_use          = 0u;
}

/******************************************************************************
 * Function Name  : ftm_detect_timeout_fn()
 * Description    : This function is called when the FTM Detect timer
 *                  runs out. It must them inform the UI that no FTM is found.
 *
 * Parameters:    : None
 *
 * Returns:       : N/A
 *****************************************************************************/
void ftm_detect_timeout_fn(void)
{
    ftm_update_ui_no_ftm();
    ftm_clear_detect_timer();
    ftm_sendFTMDetectionEvent(FTM_NOT_DETECTED);
}

/******************************************************************************
 * Function Name  : ftm_detect_start_timer()
 * Description    : This function is called to start the FTM detect
 *                  timer
 *
 * Parameters:    : N/A
 *
 * Returns:       : N/A
 *****************************************************************************/
void ftm_detect_start_timer(void)
{
    STATUS  status = ERROR;

    if (f_ftm_detect_timer == INVALID_TIMER_ID)
    {
        status = TimerSetTimerEx(&f_ftm_detect_timer, FTM_DETECT_TIMEOUT, FTM_EV_QUEUE,
                    FTM_TASK, FTM_TASK, FTM_EV_DETECT_TIMER_EXPIRED);

        if (status != OK)
        {
             FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_detect_start_timer() ",
                "Cannot get a timer, calling the timeout function"));

             ftm_detect_timeout_fn();
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_detect_start_timer() Timer ", "already running"));
    }
}

/******************************************************************************
 * Function Name  : ftm_clear_detect_timer()
 * Description    : This function is to clear the FTM detect timer
 *
 * Parameters:    : void*     param
 *
 * Returns:       : N/A
 *****************************************************************************/
void ftm_clear_detect_timer(void)
{
    if (f_ftm_detect_timer != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_detect_timer);
        f_ftm_detect_timer = INVALID_TIMER_ID;
    }
}

/******************************************************************************
 * Function Name  : ftm_detect_timeout_expired()
 * Description    : This function checks that the expired timer id is valid
 *
 * Parameters:    : USHORT timer_id
 *
 * Returns:       : TRUE/FALSE
 *****************************************************************************/
BOOLEAN ftm_detect_timeout_expired(ULONG timer_id)
{
    BOOLEAN valid = FALSE;

    if (f_ftm_detect_timer == timer_id)
    {
        /*
         * This is to ensure the timer is always cleared as soon as it expires.
         */
        f_ftm_detect_timer = INVALID_TIMER_ID;
        valid = TRUE;
    }
    /* else timer has been updated or cancelled */

    return (valid);
}

/******************************************************************************
 *  Function Name : ftm_sendFTMDetectionEvent
 *  Description    : This function will send the ftm detection status to UI
 *
 *  Parameters    : ftm_detection_status
 *
 *  Returns:       : N/A
 *
 *****************************************************************************/
void ftm_sendFTMDetectionEvent(FTM_DETECTION_STATUS ftm_detection_status)
{
    PL_FTM_DETECTION_STATUS     pl_ftm_detection_status;

    /* we need to send the FTM detection event to the UI */
    pl_ftm_detection_status.ftm_detected = ftm_detection_status;

    /* set the detection state if it is not already done */
    if (ftm_GetFTMDetectionState() != ftm_detection_status)
    {
        f_ftm_sys_info.detected = ftm_detection_status;

        if(f_ftm_sys_info.detected == FTM_DETECTED)
        {
            /* even in SWM_DETECTION mode, once we detect FTM,
               enable polling for the FTM availability */

            ftm_setPollFTMAvailibility(TRUE);
        }
    }

    (void)OSQEasyPost(&pl_ftm_detection_status, (UBYTE) sizeof(pl_ftm_detection_status),
                         APP_EV_QUEUE, FTM_TASK, APP_TASK, EV_FTM_DETECTION_STATUS);

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
              "ftm_sendFTMDetectionEvent()", ": FTM detection status : %d",
               ftm_detection_status));
}

/******************************************************************************
 *  Function Name : ftm_GetFTMRegistered
 *  Description   : Function to return whether the FTM is registered or not
 *                  returns true if true if status is FTM_REGISTERED, false
 *                  otherwise
 *
 *  Arguments In  :
 *
 *  Returns       : BOOLEAN - true if registered, false if not
 *****************************************************************************/
BOOLEAN ftm_GetFTMRegistered(void)
{
    BOOLEAN retVal = FALSE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_GetFTMRegistered():",
        " -->"));

    if(f_ftm_sys_info.status == FTM_REGISTERED)
    {
        retVal = TRUE;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_GetFTMRegistered():",
        " %d <--",retVal));

    return retVal;
}

/******************************************************************************
 *  Function Name : ftm_GetFTMRegistrationStatus
 *  Description   : Function to return registration status
 *
 *  Arguments In  :
 *
 *  Returns       : FTM_REGISTRATION_STATUS
 *****************************************************************************/
FTM_REGISTRATION_STATUS ftm_GetFTMRegistrationStatus(void)
{
    return f_ftm_sys_info.status;
}


/******************************************************************************
 *  Function Name : ftm_GetFTMReRegistering
 *  Description   : Function to return the reregistration state
 *
 *  Arguments In  :
 *
 *  Returns       : BOOLEAN - true if reregistering, false if not
 *****************************************************************************/

BOOLEAN ftm_GetFTMReRegistering()
{
    return f_ftm_reregistering;
}

/******************************************************************************
 *  Function Name : ftm_SetFTMReRegistering
 *  Description   : Function to set the reregistering state
 *
 *  Arguments In  : BOOLEAN - true of reregistering
 *
 *  Returns       :
 *****************************************************************************/
void ftm_SetFTMReRegistering(BOOLEAN new_val)
{
    f_ftm_reregistering = new_val;
}

/******************************************************************************
 *  Function Name : ftm_GetFTMSystemAvailable
 *  Description   : Function to get the current FTM available state
 *
 *  Arguments In  :
 *
 *  Returns       : Boolean, true if FTM available, false otherwise
 *****************************************************************************/
BOOLEAN ftm_GetFTMSystemAvailable()
{
    return f_ftm_sys_info.available;
}

/******************************************************************************
 *  Function Name : ftm_IsTaskInitialized
 *  Description   : Allows FTM code to determine if the FTM task has fully
 *                  initialized.  This is needed as the drivers can send
 *                  FTM events at any time.
 *
 *  Arguments In  : None
 *
 *  Returns       : TRUE  - FTM task is initialized
 *                  FALSE - FTM task not initialized
 *****************************************************************************/
BOOLEAN ftm_IsTaskInitialized(void)
{
    return f_ftm_task_initialized;
}

/******************************************************************************
 *  Function Name : ftm_SetTaskInitialized
 *  Description   : This should be called when the FTM task has finished
 *                  initializing and is ready to process events.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_SetTaskInitialized(void)
{
    f_ftm_task_initialized = TRUE;
}

