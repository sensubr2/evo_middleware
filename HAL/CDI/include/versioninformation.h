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
CDI header file for the version information device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VERSIONINFORMATION_H__
#define __NDS_CDI_VERSIONINFORMATION_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
typedef char VIPropertyName[32];

/* VIPropertySize structure */
typedef struct VIPropertySize_cdi
{
    VIPropertyName  propertyName;
    size_t          size;
} VIPropertySize;

/* VIProperty structure */
typedef struct VIProperty_cdi
{
    VIPropertyName  propertyName;
    char            *value;
    size_t          length;
} VIProperty;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == VI_GET_PROPERTY_SIZE,
             VIPropertySize *arg);
*/
#define VI_GET_PROPERTY_SIZE         (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_VI_BASE+0U), VIPropertySize)

/* int ioctl(int fd,
             int request == VI_GET_PROPERTY,
             VIProperty *arg);
*/
#define VI_GET_PROPERTY              (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_VI_BASE+1U), VIProperty)

#endif
/* End of File. */
