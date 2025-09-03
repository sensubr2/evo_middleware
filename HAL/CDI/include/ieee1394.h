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
CDI header file for the ieee1394 device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_IEEE1394_H__
#define __NDS_CDI_IEEE1394_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 23.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* IEEE1394Caps structure */
typedef struct IEEE1394Caps_cdi
{
    uint8_t  autoGenerateTables;
    uint8_t  dtcpSupported;
} IEEE1394Caps;

/* IEEE1394PacketData structure */
typedef struct IEEE1394PacketData_cdi
{
    uint32_t  dataLength;
    uint8_t   *dataPackets;
} IEEE1394PacketData;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == IEEE1394_GET_CAPS,
             IEEE1394Caps *caps);
*/
#define IEEE1394_GET_CAPS                   (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_1394_BASE+0U), IEEE1394Caps)

/* int ioctl(int fd,
             int request == IEEE1394_START);
*/
#define IEEE1394_START                      (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_1394_BASE+1U))

/* int ioctl(int fd,
             int request == IEEE1394_STOP);
*/
#define IEEE1394_STOP                       (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_1394_BASE+2U))

/* int ioctl(int fd,
             int request == IEEE1394_CONTROL_DTCP,
             int control);
*/
#define IEEE1394_CONTROL_DTCP               (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_1394_BASE+3U))

/* int ioctl(int fd,
             int request == IEEE1394_INSERT_PACKET_DATA,
             IEEE1394PacketData *arg);
*/
#define IEEE1394_INSERT_PACKET_DATA         (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_1394_BASE+4U), IEEE1394PacketData)

#endif
/* End of File. */
