/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for the reset control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RESETCONTROL_H__
#define __NDS_CDI_RESETCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* ResetControlCaps structure */
typedef struct ResetControlCaps_cdi
{
    uint8_t  watchdogTimerSupported;
    time_t   watchdogTimerDurationMax;
} ResetControlCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RESET_CONTROL_RESET);
*/
#define RESET_CONTROL_RESET                        (int)CDI_IO(CDI_ENVCNTRL_ID, (CDI_DEV_RESET_BASE+0U))

/* int ioctl(int fd,
             int request == RESET_CONTROL_GET_CAPS,
             ResetControlCaps *caps);
*/
#define RESET_CONTROL_GET_CAPS                     (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_RESET_BASE+1U), ResetControlCaps)

/* int ioctl(int fd,
             int request == RESET_CONTROL_WATCHDOG_TIMER_START,
             time_t *arg);
*/
#define RESET_CONTROL_WATCHDOG_TIMER_START         (int)CDI_IOW_T(CDI_ENVCNTRL_ID, (CDI_DEV_RESET_BASE+2U), time_t)

/* int ioctl(int fd,
             int request == RESET_CONTROL_WATCHDOG_TIMER_KICK);
*/
#define RESET_CONTROL_WATCHDOG_TIMER_KICK          (int)CDI_IO(CDI_ENVCNTRL_ID, (CDI_DEV_RESET_BASE+3U))

/* int ioctl(int fd,
             int request == RESET_CONTROL_WATCHDOG_TIMER_STOP);
*/
#define RESET_CONTROL_WATCHDOG_TIMER_STOP          (int)CDI_IO(CDI_ENVCNTRL_ID, (CDI_DEV_RESET_BASE+4U))

#endif
/* End of File. */
