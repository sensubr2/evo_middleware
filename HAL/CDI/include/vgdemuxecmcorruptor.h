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
CDI Issue 10
*/

/*
CDI header file for the demux ecmcorruptor device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXECMCORRUPTOR_H__
#define __NDS_CDI_VGDEMUXECMCORRUPTOR_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* ECMCorruptorConfiguration structure */
typedef struct ECMCorruptorConfiguration_cdi
{
    uint8_t  corruptDataByte;
    uint8_t  fromByte;
} ECMCorruptorConfiguration;

/* ECMCorruptorControl structure */
typedef struct ECMCorruptorControl_cdi
{
    uint32_t  ecmTpid;
    uint8_t   control;
} ECMCorruptorControl;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_ECM_CORRUPTOR_CONFIGURE,
             ECMCorruptorConfiguration *arg);
*/
#define DEMUX_ECM_CORRUPTOR_CONFIGURE            (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXECMCRPT_BASE+0U), ECMCorruptorConfiguration)

/* int ioctl(int fd,
             int request == DEMUX_ECM_CORRUPTOR_CONTROL,
             ECMCorruptorControl *arg);
*/
#define DEMUX_ECM_CORRUPTOR_CONTROL              (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXECMCRPT_BASE+1U), ECMCorruptorControl)

/* int ioctl(int fd,
             int request == DEMUX_ECM_CORRUPTOR_ATTACH_REMUX,
             int remuxId);
*/
#define DEMUX_ECM_CORRUPTOR_ATTACH_REMUX         (int)CDI_IOW_I(CDI_DEMUX_ID, (CDI_DEV_DMXECMCRPT_BASE+2U))

#endif
/* End of File. */
