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
CDI header file for the ip datagram reader device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_IPDATAGRAMREADER_H__
#define __NDS_CDI_IPDATAGRAMREADER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define IP_DATAGRAM_READER_CAP_V0    (0x00000001U)

/* Datagram Reader Events definitions. */
#define IP_DATAGRAM_READER_EVENT_DATA_DISCARDED    (0x00000001U)

/* IPDatagramReaderCapsEx structure */
typedef struct IPDatagramReaderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} IPDatagramReaderCapsEx;

/* IPDatagramReaderCapsV0 structure */
typedef struct IPDatagramReaderCapsV0_cdi
{
    uint32_t  features;
    uint32_t  queueSizeMax;
} IPDatagramReaderCapsV0;

/* IPDatagramReaderConfiguration structure */
typedef struct IPDatagramReaderConfiguration_cdi
{
    uint8_t   ipFrontEndId;
    uint32_t  dataReadThreshold;
    uint32_t  headerSize;
    uint32_t  queueSize;
} IPDatagramReaderConfiguration;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == IP_DATAGRAM_READER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define IP_DATAGRAM_READER_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_FE_ID, (CDI_DEV_IPDGR_BASE+0U))

/* int ioctl(int fd,
             int request == IP_DATAGRAM_READER_GET_EVENTS,
             int *events);
*/
#define IP_DATAGRAM_READER_GET_EVENTS                   (int)CDI_IOR_I(CDI_FE_ID, (CDI_DEV_IPDGR_BASE+1U))

/* int ioctl(int fd,
             int request == IP_DATAGRAM_READER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define IP_DATAGRAM_READER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_IPDGR_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == IP_DATAGRAM_READER_GET_CAPS_EX,
             IPDatagramReaderCapsEx *arg);
*/
#define IP_DATAGRAM_READER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_IPDGR_BASE+3U), IPDatagramReaderCapsEx)

/* int ioctl(int fd,
             int request == IP_DATAGRAM_READER_CONFIGURE,
             IPDatagramReaderConfiguration *arg);
*/
#define IP_DATAGRAM_READER_CONFIGURE                    (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_IPDGR_BASE+4U), IPDatagramReaderConfiguration)

#endif
/* End of File. */
