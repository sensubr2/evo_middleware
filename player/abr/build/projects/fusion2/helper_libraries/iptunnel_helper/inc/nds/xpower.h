/**
 ******************************************************************
 *
 * @file xpower.h
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#ifndef __XPOWER_H__
#define __XPOWER_H__

/*****************************************************************************\
  Include dependencies - Version 1.
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif


/*     **********     Power States     ********   */

/* Active state */
#define XPOWER_STATE_ACTIVE                     (0x00000001U)
/* Passive Standby Suspend state */
#define XPOWER_STATE_PASSIVE_STANDBY_SUSPEND    (0x00000002U)
/* Passive Standby Off state */
#define XPOWER_STATE_PASSIVE_STANDBY_OFF        (0x00000004U)
/* Active Standby state */
#define XPOWER_STATE_ACTIVE_STANDBY             (0x00000008U)

/*   ******  Wake-Up Causes   ******  */

/* The user power cycled the STB */
#define XPOWER_WAKE_UP_CAUSE_POWER_ON        (0x00000001U)
/* The user pressed specific key(s) on the remote control handset */
#define XPOWER_WAKE_UP_CAUSE_REMOTE          (0x00000002U)
/* The user pressed specific key(s) on the front panel */
#define XPOWER_WAKE_UP_CAUSE_FRONTPANEL      (0x00000004U)
/* The wake-up alarm expired */
#define XPOWER_WAKE_UP_CAUSE_TIMER           (0x00000008U)
/* The watchdog timer expired and caused the STB to 
 * perform a reset, as described in FOS.ICD.039 (EY.IC.CRX.1160)
  MediaHighway Fusion-OS Common Driver Interface, section 15.4. */
#define XPOWER_WAKE_UP_CAUSE_WATCHDOG        (0x00000010U)
/* On exiting the Passive Standby Suspend low power state, 
 * the RAM authentication test failed, causing the STB to 
 * perform a cold boot. */
#define XPOWER_WAKE_UP_CAUSE_AUTH_FAILURE    (0x00000020U)
/* The client requested a reset operation by means of the CDI Reset 
 * device, as described in FOS.ICD.039 (EY.IC.CRX.1160) 
 *  MediaHighway Fusion-OS Common Driver Interface, section 15.4. */
#define XPOWER_WAKE_UP_CAUSE_CLIENT_RESET    (0x00000040U)
/* A wake on LAN network packet has been received on a non-MoCA i/f */
#define XPOWER_WAKE_UP_CAUSE_WAKE_ON_LAN     (0x00000080U)
/* A wake on LAN network packet has been received on a MoCA interface. 
 * For versions of the MoCA interface prior to 2.0, this is a wake on 
 * LAN packet passed across the MoCA interface. 
 * For MoCA 2.0 onwards, this is a specific MoCA wake-up packet. */
#define XPOWER_WAKE_UP_CAUSE_WAKE_ON_MOCA    (0x00000100U)
/* The STB has exited the low power state to service an internal
 * driver request. No action is required from the client.*/
#define XPOWER_WAKE_UP_CAUSE_DRIVER_INTERNAL (0x00000200U)

/*   ****    Ancillary devices     ****   */

/* This bitfield identifies the devices within 
 * the STB whose power state may be controlled 
 * by the client, but is not included within 
  * the Fusion-OS power model. */
/* The SATA controller can be controlled */
#define XPOWER_ANCILLARY_SATA    (0x00000001U)
/* The USB controller/root hub can be controlled */
#define XPOWER_ANCILLARY_USB     (0x00000002U)
/* he cable modem can be controlled */
#define XPOWER_ANCILLARY_CM      (0x00000004U)

/* XPowerCapabilities structure */
typedef struct XPowerCapabilities_cdi
{
  uint32_t powerStates;
  uint32_t wakeupCauses;
  uint32_t wakeupAlarmDurationMax;
  uint32_t features;
} XPowerCapabilities;


/*--------------------------------------------------------
 * @brief Initialise the Power Management library.
 * Prerequisites: The API library has not previously been 
 * initialised, or the API library has been terminated prior
 * to being initialised again.
 * The STB shall be in the Active state.
 *
 * Definitions and types: No further definitions or types for this function
 * @param [In] priority - The priority that shall be used for 
 *             any threads created by the API library.
 * Action:  Initialise the Power Management API library.
 * If the library creates any threads, these shall run at 
 * the specified priority.
 * The library shall ensure that all threads use the SCHED_RR 
 * scheduling system by making appropriate calls to pthread_attr_setschedpolicy()
 * and pthread_attr_setschedparam(). The priority parameter shall be used for 
 * the priority member of the sched_param structure passed to 
 * pthread_attr_setschedparam().
 *
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENOMEM: Insufficient memory to complete the operation..
 *-------------------------------------------------------------------------------*/
int32_t xpower_initialise(const int priority);

/*---------------------------------------------------------------------------------
 * @brief Terminate the Power Management API library.

 * Prerequisites: The API library has been previously initialised and not been 
 * terminated by a call to this function.
 *The STB shall be in the Active state.
 *
 * Definitions and types: No further definitions or types for this function
 * Action: Terminate the operation of the power management library.
 * Return values and error checking:
 *    None.
 *-------------------------------------------------------------------------------*/
void xpower_terminate(void);

/*---------------------------------------------------------------------------------
 * @brief Get the power management capabilities of the STB.
 *
 * Prerequisites: The API library has been initialised.
 * The STB shall be in the Active state.
 *
 * Definitions and types: XPowerCapabilities structure
 * @param [Out] capabilities  - Pointer to a structure containing the power management capabilities.
 * Action: Fill in the xPowerCapabilities structure identifying the power 
 * capabilities of this device and return 0.
 * Return values and error checking:
 * Return 0 to indicate success or -1 to indicate an error, with errno set to 
 * one of the following error conditions:
 *    ENOMEM: Insufficient memory to complete the operation.
 *-------------------------------------------------------------------------------*/
int xpower_get_capabilities(XPowerCapabilities * const capabilities);

/*---------------------------------------------------------------------------------
 * @brief Get the list of ancillary devices whose power state can be controlled.
 *
 * Prerequisites: The API library has been initialised.
 * The STB shall be in the Active state.
 *
 * Definitions and types: No further definitions or types for this function
 * @param [In] xPowerState - The power state to put the STB into. Shall be one of 
 *        the XPOWER_STATE_* constants, and a valid transition according to 
 *        the power model in use.
 * @param [Out] devices  - A bitmask of XPOWER_ANCILLARY_* bits identifying those 
 *        devices whose power may be controlled in the power state given by the 
 *        xPowerState parameter..
 * Action: Provide the bitmask of ancillary devices whose power state can be controlled.
 * Return values and error checking:
 * Return 0 to indicate success or -1 to indicate an error, with errno set to 
 * one of the following error conditions:
 *    ENOMEM: Insufficient memory to complete the operation.
 *-------------------------------------------------------------------------------*/
int xpower_get_controllable_devices(uint32_t xPowerState, uint32_t* devices);

/*---------------------------------------------------------------------------------
 * @brief Set the power state of ancillary devices.
 *
 * Prerequisites: The API library has previously been initialised and the power 
 * state capabilities have been queried.
 * The STB shall be in the Active or Active Standby state.
 * The client has performed all the actions that apply to the specified power 
 * transition and the customisation requirements.
 *
 * Definitions and types: No further definitions or types for this function
 * @param [In] xPowerstate - The power state to put the ancillary devices into. 
 *        Shall be one of the XPOWER_STATE_* constants, and a valid transition 
 *        according to the power model in use.
 * @param [In] devices - Bitfield in which one or more XPOWER_ANCILLARY_* bits 
 *        are set to indicate the devices whose power state is to be controlled.
 * Action: Store the power state and bitfield of devices.
 *     When the function xpower_set_state() is next called, set the power state
 *     of the specified ancillary devices to xPowerState.
 *     If the current STB power state matches the xPowerState parameter, 
 *     immediately change the power state of the ancillary devices to xPowerState.
 * Return values and error checking:
 * Return 0 to indicate success or -1 to indicate an error, with errno set to one
 * of the following error conditions:
 *    ENOMEM: Insufficient memory to complete the operation.
 *-------------------------------------------------------------------------------*/
int32_t xpower_set_deferred_state(uint32_t xPowerState, uint32_t devices);

/*---------------------------------------------------------------------------------
 * @brief Set the STB power state.
 *
 * Prerequisites: The API library has previously been initialised and the power 
 * state capabilities have been queried.
 * The STB shall be in the Active or Active Standby state.
 * The client has performed all the actions that apply to the specified power 
 * transition and the customisation requirements.
 *
 * Definitions and types: No further definitions or types for this function
 * @param [In] xPowerState - The power state to put the STB into. Shall be one of the 
 *                                       XPOWER_STATE_* constants, and a valid transition 
 *                                       according to the power model in use.
 * @param [In] wakeupCauses - Bitfield in which one or more XPOWER_WAKE_UP_CAUSE_* 
 *                                      constants are set to indicate the causes permitted to wake-up
 *                                      the STB If xPowerState is XPOWER_STATE_ACTIVE_STANDBY 
 *                                      or XPOWER_STATE_ACTIVE, this parameter shall be ignored.
 * Action: If the requested state is:
 *      XPOWER_STATE_ACTIVE_STANDBY or XPOWER_STATE_ACTIVE, 
 *         the function sets the requested state as described in section 3.1.3 
 *         then returns immediately to the caller;
 *      XPOWER_STATE_PASSIVE_STANDBY_OFF, 
 *         the function sets the requested state as described in section 3.1.3 
 *         and does not return to the caller, but resumes with a cold boot 
 *         sequence when one or more of the specified wake-up causes occurs;
 *      XPOWER_STATE_PASSIVE_STANDBY_SUSPEND, 
 *         the function sets the requested state as described in section 3.1.3 
 *         and returns to the caller when one or more of the specified wake-up 
 *         causes has occurred.
 * Change the power state of ancillary devices as determined by the relevant 
 * call to xpower_set_deferred_state().
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    EAGAIN: Unable to transition to requested state at this time, try again.
 *-------------------------------------------------------------------------------*/
int32_t xpower_set_state(uint32_t xPowerState, uint32_t wakeupCause);

/*---------------------------------------------------------------------------------
 * @brief Set the wake-up alarm.
 *
 * Prerequisites: The library has been initialised and the library capabilities 
 * have been queried.
 * The STB shall be in the Active state.
 *
 * Definitions and types: No further definitions or types for this function
 * @param [In] count - The wake-up alarm duration in seconds to set. 
 * The value shall range from 1 to the maximum wake-up alarm duration value 
 * reported in XPowerCapabilities.
 * Action: Set the wake?up alarm to the specified value in seconds. 
 * The alarm starts counting down from the moment the STB enters the low power state.
 *
 * Return values and error checking:
 *    None.
 *-------------------------------------------------------------------------------*/
int xpower_set_wake_up_alarm(uint32_t count);


/*---------------------------------------------------------------------------------
 * @brief Query the last wake-up cause.
 *
 * Prerequisites: The library has been initialised and the library capabilities 
 * have been queried.
 * The STB shall be in the Active state.
 *
 * Definitions and types: No further definitions or types for this function
 * @param [Out] cause  - Pointer to the last wake-up cause. 
 *        One of the XPOWER_WAKE_UP_CAUSE_* constants.
 * Action: Return the wakeup cause..
 * Return values and error checking:
 * None.
*-------------------------------------------------------------------------------*/
int xpower_get_wake_up_cause(uint32_t *cause);

#ifdef __cplusplus 
} 
#endif

#endif    /* __XPOWER_H__  */
