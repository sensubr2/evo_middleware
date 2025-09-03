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
CDI header file for the av mixer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AVMIXER_H__
#define __NDS_CDI_AVMIXER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define AVMIXER_CAP_V0    (0x00000001U)
#define AVMIXER_CAP_V1    (0x00000002U)

/* AVMixerCaps structure */

/* Obsolete:
   The following definition for AVMixerCaps is obsolete
   as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AVMixerCaps_cdi
{
    uint8_t  audioOutputId;
} AVMixerCaps;

/* AVMixerCapsEx structure */
typedef struct AVMixerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AVMixerCapsEx;

typedef AVMixerCaps AVMixerCapsV0;

/* AVMixerCapsV1 structure */
typedef struct AVMixerCapsV1_cdi
{
    uint32_t  features;
    uint8_t   audioOutputId;
    uint8_t   numRoutes;
} AVMixerCapsV1;

/* AVMixerRouteSource structure */
typedef struct AVMixerRouteSource_cdi
{
    uint8_t     routeIndex;
    DeviceName  source;
    uint8_t     numDestinations;
} AVMixerRouteSource;

/* AVMixerRouteDestinations structure */
typedef struct AVMixerRouteDestinations_cdi
{
    uint8_t     routeIndex;
    DeviceName  *destinations;
} AVMixerRouteDestinations;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AVMIXER_GET_CAPS,
             AVMixerCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl AVMIXER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AVMIXER_GET_CAPS                          (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_AVMIX_BASE+0U), AVMixerCaps)

/* int ioctl(int fd,
             int request == AVMIXER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AVMIXER_GET_CAPS_EX_VERSIONS              (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_AVMIX_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == AVMIXER_GET_CAPS_EX,
             AVMixerCapsEx *arg);
*/
#define AVMIXER_GET_CAPS_EX                       (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_AVMIX_BASE+2U), AVMixerCapsEx)

/* int ioctl(int fd,
             int request == AVMIXER_GET_SOURCE_OF_ROUTE,
             AVMixerRouteSource *arg);
*/
#define AVMIXER_GET_SOURCE_OF_ROUTE               (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_AVMIX_BASE+3U), AVMixerRouteSource)

/* int ioctl(int fd,
             int request == AVMIXER_GET_DESTINATIONS_OF_ROUTE,
             AVMixerRouteDestinations *arg);
*/
#define AVMIXER_GET_DESTINATIONS_OF_ROUTE         (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_AVMIX_BASE+4U), AVMixerRouteDestinations)

/* int ioctl(int fd,
             int request == AVMIXER_SET_ROUTE,
             uint8_t *routeIndex);
*/
#define AVMIXER_SET_ROUTE                         (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_AVMIX_BASE+5U), uint8_t)

#endif
/* End of File. */
