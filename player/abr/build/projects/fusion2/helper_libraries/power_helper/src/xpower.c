/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  FUSION-OS Helpers
*  Task/Module Name    :  Power Helper
*  File Name           :  xpower.c
*  Author              :  Babu Shanmugam
*  Originated          :  10, June, 2010
*
*  Description         :  Power helper API library
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#include "nds/xpower.h"
#include "power.h"
#include "xpower_priv.h"

static struct power_priv_info_s power_info;

#define IS_POWER_HELPER_INITED (((power_info.device_fd) > (0)))

static const char _power_helper_last_updated_date[] = "23/March/2011";
static const char _power_helper_baseline[] = "OS5.1.8";

/****************************************************************************/
/*  FUNCTION    :   xpower_initialise()                                     */
/*  DESCRIPTION :   Initializes the power management API Library            */
/*                                                                          */
/*  INPUTS      :   int priority - Priority of any task created by this lib */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int32_t xpower_initialise(int priority)
{
    POWER_DBG_MSG("Power Helper Baseline: %s\n", _power_helper_baseline);
    POWER_DBG_MSG("Power Helper Release Date: %s\n", _power_helper_last_updated_date);
    
    POWER_DBG_MSG("xpower_initialise called with priority %d\n", priority);

    if(IS_POWER_HELPER_INITED){
        POWER_DBG_ERR("Trying to initialise power helper again\n");
        return 0;
    }

    /* TODO: As per the SPEC power helper has a provision to create a thread 
     * with the priority passed. In the current implementation since a thread 
     * is not required we are not creating one. 
     */
    power_info.device_fd = open(POWER_DEVICE_PATH, O_RDONLY);
    if(power_info.device_fd < 0){
        POWER_DBG_ERR("Error opening the power device at %s, errno = %d\n", 
            POWER_DEVICE_PATH, errno);
        /* TODO: Shall we set the errno = ENODEV, as per the SPEC */
        return -1;
    }
    power_info.power_state        = XPOWER_STATE_ACTIVE;
    power_info.alarm_ctrl_enabled = ALARM_CONTROL_DISABLED;

    POWER_DBG_MSG("Power help initialised Successfully\n");
    return 0;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_terminate()                                      */
/*  DESCRIPTION :   Terminate the power management API Library              */
/*                                                                          */
/*  INPUTS      :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   None                                                    */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
void  xpower_terminate(void){
    POWER_DBG_MSG("called.\n");
    
    if(!IS_POWER_HELPER_INITED){
        POWER_DBG_MSG("Power helper already terminated\n");
        return;
    }
    close(power_info.device_fd);
    memset((void *)&power_info, 0, sizeof(power_info));
    return;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_get_capabilities()                               */
/*  DESCRIPTION :   Get the power management capabilities                   */
/*                                                                          */
/*  INPUTS      :   None                                                    */
/*  OUTPUTS     :   XPowerCapabilities *capabilities                        */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int  xpower_get_capabilities(XPowerCapabilities *const capabilities){
    PowerCapsV1 capsV1;
    PowerCapsEx capsEx;
    int         caps_version = 0;
    int         retval       = 0;

    POWER_DBG_MSG("called.\n");

    if (capabilities == NULL){
        POWER_DBG_ERR("Invalid argument passed. capabilities is NULL \n");          
        errno = EINVAL;
        return -1;
    }
    
    while(!power_info.caps.powerStates &&
          !power_info.caps.wakeupCauses){

        /* We will be here if this is the first time xpower_get_capabilities is 
         * called by the client. Here we open the CDI Power device, get the 
         * capabilities and return them to client 
         */
        retval = -1;
        if(!IS_POWER_HELPER_INITED){
            POWER_DBG_ERR("Power helper not yet initialised");
            errno = EPERM;
            break;
        }
        if(ioctl(power_info.device_fd, POWER_GET_CAPS_EX_VERSIONS, &caps_version) < 0){
            POWER_DBG_ERR("POWER_GET_CAPS_EX_VERSIONS returned error, errno = %d\n", 
                errno);
            break;
        }
        if(!(caps_version & POWER_CAP_V1)){
            POWER_DBG_ERR("POWER CAP V1 is not supported\n");
            errno = EPERM;
            break;
        }
        capsEx.capability     = &capsV1;
        capsEx.capabilitySize = sizeof(capsV1);
        capsEx.version        = POWER_CAP_V1;
        if(ioctl(power_info.device_fd, POWER_GET_CAPS_EX, &capsEx) < 0){
            POWER_DBG_ERR("POWER_GET_CAPS_EX returned error, errno = %d\n", 
                errno);
            break;
        }else{
            POWER_DBG_MSG(" -- Power Device Caps -- \n"
                          " features     = 0x%x\n"
                          " powerstates  = 0x%x\n"
                          " wakeupcauses = 0x%x\n",
                          capsV1.features, capsV1.standbyLevels,
                          capsV1.wakeupCauses);
        }

        /*powerstates*/
        power_info.caps.powerStates |= (XPOWER_STATE_ACTIVE | XPOWER_STATE_ACTIVE_STANDBY);
        if(capsV1.standbyLevels & POWER_STANDBY_LEVEL_PASSIVE)
            power_info.caps.powerStates |= XPOWER_STATE_PASSIVE_STANDBY_OFF;

        /*wakeup causes*/
        if(capsV1.wakeupCauses & POWER_WAKE_UP_CAUSE_ALARM)
            power_info.caps.wakeupCauses |= XPOWER_WAKE_UP_CAUSE_TIMER;
        if(capsV1.wakeupCauses & POWER_WAKE_UP_CAUSE_FRONTPANEL)
            power_info.caps.wakeupCauses |= XPOWER_WAKE_UP_CAUSE_FRONTPANEL;
        if(capsV1.wakeupCauses & POWER_WAKE_UP_CAUSE_POWER_ON)
            power_info.caps.wakeupCauses |= XPOWER_WAKE_UP_CAUSE_POWER_ON;
        if(capsV1.wakeupCauses & POWER_WAKE_UP_CAUSE_REMOTE)
            power_info.caps.wakeupCauses |= XPOWER_WAKE_UP_CAUSE_REMOTE;

        /*features*/
        power_info.caps.features = 0;
        if(capsV1.features & POWER_FEATURE_WAKE_UP_ALARM){
            power_info.caps.wakeupAlarmDurationMax = capsV1.wakeupAlarmDurationMax;
        }
        POWER_DBG_MSG(" ** Power Library Caps ** \n"
                      " features     = 0x%x\n"
                      " powerstates  = 0x%x\n"
                      " wakeupcauses = 0x%x\n",
                      power_info.caps.features, power_info.caps.powerStates,
                      power_info.caps.wakeupCauses);

        retval = 0;
        break;
    }
    if(!retval){
        /* If the CDI power device capabilities are already retrieved, then we
         * can simply return the cached info to the client 
         */
        memcpy(capabilities, &power_info.caps, sizeof(power_info.caps));
    }

    /* TODO: The power helper spec does not talk about the return values
     * and the possible error codes 
     */
    POWER_DBG_MSG("returning %d.\n",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_set_state()                                      */
/*  DESCRIPTION :   Set the STB power state                                 */
/*                                                                          */
/*  INPUTS      :   xPowerState - the state to be set                       */
/*                  wakeupCause - bitfield of one or more wakeup causes     */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int32_t xpower_set_state(uint32_t xPowerState, uint32_t wakeupCause){
    int retval = -1;
    POWER_DBG_MSG("called.\n");
    
    do{
        if(!IS_POWER_HELPER_INITED){
            POWER_DBG_ERR("Power helper not yet initialised");
            errno = EPERM;
            break;
        }
        if(!(power_info.caps.powerStates & xPowerState)){
            POWER_DBG_ERR("Power state 0x%x, is not supported, supported are 0x%x\n", 
                xPowerState, power_info.caps.powerStates);
            errno = EINVAL;
            break;
        }
        if(((xPowerState != XPOWER_STATE_ACTIVE) &&
            (xPowerState != XPOWER_STATE_ACTIVE_STANDBY)) &&
            (~power_info.caps.wakeupCauses) & wakeupCause){
            POWER_DBG_ERR("Wakeup cause 0x%x, is not supported. Supported wakeupCauses = 0x%x\n", 
                wakeupCause, power_info.caps.wakeupCauses);
            errno = EINVAL;
            break;
        }
        
        /*Disable the wakeup control when the wakeup cause doesn't have timer*/
        if((power_info.alarm_ctrl_enabled == ALARM_CONTROL_ENABLED) && 
            !(wakeupCause & XPOWER_WAKE_UP_CAUSE_TIMER)){
            if(ioctl(power_info.device_fd, POWER_WAKE_UP_ALARM_CONTROL, 
                            DISABLE_WAKEUP_CONTROL) < 0){
                POWER_DBG_ERR("POWER_WAKE_UP_ALARM_CONTROL returned error, errno = %d\n", 
                    errno);
                break;
            }
        }

        retval = 0;
        switch (xPowerState)
        {
            case XPOWER_STATE_PASSIVE_STANDBY_OFF:
                 if(ioctl(power_info.device_fd, POWER_SET_STANDBY_MODE, 
                    POWER_STANDBY_LEVEL_PASSIVE) < 0){
                    POWER_DBG_ERR("POWER_SET_STANDBY_MODE returned error, errno = %d\n", 
                        errno);
                 }
                 /* If we are able to successfully set the state to passive stand by off, 
                  * then we will come out of it only after reboot. So the statements below 
                  * will no be executed in the successful case 
                  */
                 power_info.power_state = XPOWER_STATE_PASSIVE_STANDBY_OFF;
                 break;         
            case XPOWER_STATE_ACTIVE:
                 /* Check if the current state is active standby,
                  * if so, revert the modifications.
                  */
                 if(power_info.power_state == XPOWER_STATE_ACTIVE_STANDBY){
                    /*Power up non CDI devices, ex. STB fan*/
                 }
                 power_info.power_state = XPOWER_STATE_ACTIVE;
                 break;
            case XPOWER_STATE_ACTIVE_STANDBY:
                 /*Power down any non-CDI, unnecessary devices*/
                 power_info.power_state = XPOWER_STATE_ACTIVE_STANDBY;
                 break;
            default: 
                 POWER_DBG_ERR("power state 0x%x, is unknown\n", 
                    xPowerState);
                 retval = -1;
                 errno = EINVAL;
                 break;
        }
    }while(0);

    POWER_DBG_MSG("returning %d.\n",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_set_wake_up_alarm()                              */
/*  DESCRIPTION :   Set the wake up alarm                                   */
/*                                                                          */
/*  INPUTS      :   count - The number of seconds to wait before waking up  */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int xpower_set_wake_up_alarm(uint32_t count){
    int retval = -1;
    POWER_DBG_MSG("called.\n");
    
    do{
        if(!IS_POWER_HELPER_INITED){
            POWER_DBG_ERR("Power helper not yet initialised");
            errno = EPERM;
            break;
        }
        if(!(power_info.caps.wakeupCauses & XPOWER_WAKE_UP_CAUSE_TIMER)){
            POWER_DBG_ERR("wake cause doesnt support TIMER wakeup\n");
            errno = EPERM;
            break;
        }
        if((count > power_info.caps.wakeupAlarmDurationMax) ||
            (count < 1)){
            POWER_DBG_ERR("wake up duration[%d secs] is not in range [1 to %d]\n",
               count, power_info.caps.wakeupAlarmDurationMax);
            errno = EINVAL;
            break;
        }
        if(ioctl(power_info.device_fd, POWER_SET_WAKE_UP_ALARM, &count) < 0){
            POWER_DBG_ERR("POWER_SET_WAKE_UP_ALARM returned error, errno = %d\n", 
                errno);
            break;
        }
        if(ioctl(power_info.device_fd, POWER_WAKE_UP_ALARM_CONTROL, 
                        ENABLE_WAKEUP_CONTROL) < 0){
            POWER_DBG_ERR("POWER_WAKE_UP_ALARM_CONTROL returned error, errno = %d\n", 
                errno);
            break;
        }
        power_info.alarm_ctrl_enabled = ALARM_CONTROL_ENABLED;
        retval = 0;
    }while(0);

    POWER_DBG_MSG("returning %d.\n",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_get_wake_up_cause()                              */
/*  DESCRIPTION :   Query the last wakeup cause                             */
/*                                                                          */
/*  INPUTS      :   None                                                    */
/*  OUTPUTS     :   The cause on which the stb woke up                      */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int xpower_get_wake_up_cause(uint32_t *cause){
    int      retval = -1;
    uint32_t _cause;
    POWER_DBG_MSG("called.\n");
    
    do{
        if(!IS_POWER_HELPER_INITED){
            POWER_DBG_ERR("Power helper not yet initialised");
            errno = EPERM;
            break;
        }
        if(!cause){
            POWER_DBG_ERR("parameter is NULL\n");
            errno = EFAULT;
            break;
        }
        if(ioctl(power_info.device_fd, POWER_GET_WAKE_UP_CAUSE, &_cause) < 0){
            POWER_DBG_ERR("POWER_GET_WAKE_UP_CAUSE returned error, errno = %d\n", 
                errno);
            break;
        }
        if(_cause & POWER_WAKE_UP_CAUSE_ALARM)
            *cause |= XPOWER_WAKE_UP_CAUSE_TIMER;
        else if(_cause & POWER_WAKE_UP_CAUSE_FRONTPANEL)
            *cause |= XPOWER_WAKE_UP_CAUSE_FRONTPANEL;
        else if(_cause & POWER_WAKE_UP_CAUSE_POWER_ON)
            *cause |= XPOWER_WAKE_UP_CAUSE_POWER_ON;
        else if(_cause & POWER_WAKE_UP_CAUSE_REMOTE)
            *cause |= XPOWER_WAKE_UP_CAUSE_REMOTE;
        retval = 0;
    }while(0);

    POWER_DBG_MSG("returning %d.\n",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_get_controllable_devices                         */
/*  DESCRIPTION :   Get the ancillary devices which can be controlled       */
/*                  for a given power state.                                */
/*  INPUTS      :   devices                                                 */
/*  OUTPUTS     :   The list of auxillary devices which can be controlled.  */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int xpower_get_controllable_devices(uint32_t xPowerState, uint32_t *devices)
{
    POWER_DBG_MSG("Function stubbed. Returning success.\n");
    *devices=0;
    return 0;
}

/****************************************************************************/
/*  FUNCTION    :   xpower_set_deferred_state                               */
/*  DESCRIPTION :   Set the power state of ancillary devices.               */
/*                                                                          */
/*  INPUTS      :   devices                                                 */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   0  - Success.                                           */
/*                  -1 - Error                                              */
/*                                                                          */
/*  NOTES       :   None.                                                   */
/****************************************************************************/
int32_t xpower_set_deferred_state(uint32_t xPowerState,uint32_t devices)
{
    POWER_DBG_MSG("Function stubbed. Returning success.\n");
    return 0;
}


