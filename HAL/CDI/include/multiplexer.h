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
CDI header file for the multiplexer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_MULTIPLEXER_H__
#define __NDS_CDI_MULTIPLEXER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define MULTIPLEXER_CAP_V0    (0x00000001U)

/* Multiplexer Features definitions. */
#define MULTIPLEXER_FEATURE_SECTION_INSERTION    (0x00000001U)

/* MultiplexerCapsEx structure */
typedef struct MultiplexerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} MultiplexerCapsEx;

/* MultiplexerCapsV0 structure */
typedef struct MultiplexerCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numPorts;
} MultiplexerCapsV0;

/* MultiplexerPortCaps structure */
typedef struct MultiplexerPortCaps_cdi
{
    uint8_t  port;
    uint8_t  connections;
} MultiplexerPortCaps;

/* MultiplexerConnectionName structure */
typedef struct MultiplexerConnectionName_cdi
{
    uint8_t         port;
    ConnectionName  connection;
} MultiplexerConnectionName;

/* MultiplexerTransportPackets structure */
typedef struct MultiplexerTransportPackets_cdi
{
    uint32_t  insertionPeriod;
    uint32_t  numPackets;
    uint8_t   *packets;
} MultiplexerTransportPackets;

/* MultiplexerData structure */
typedef struct MultiplexerData_cdi
{
    uint32_t                     numSections;
    MultiplexerTransportPackets  *sectionData;
} MultiplexerData;

/* MultiplexerAttachment structure */
typedef struct MultiplexerAttachment_cdi
{
    uint8_t     port;
    DeviceName  name;
} MultiplexerAttachment;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == MULTIPLEXER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define MULTIPLEXER_GET_CAPS_EX_VERSIONS             (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == MULTIPLEXER_GET_CAPS_EX,
             MultiplexerCapsEx *arg);
*/
#define MULTIPLEXER_GET_CAPS_EX                      (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+1U), MultiplexerCapsEx)

/* int ioctl(int fd,
             int request == MULTIPLEXER_GET_PORT_CAPS,
             MultiplexerPortCaps *arg);
*/
#define MULTIPLEXER_GET_PORT_CAPS                    (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+2U), MultiplexerPortCaps)

/* int ioctl(int fd,
             int request == MULTIPLEXER_GET_PORT_CONNECTION_NAME,
             MultiplexerConnectionName *arg);
*/
#define MULTIPLEXER_GET_PORT_CONNECTION_NAME         (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+3U), MultiplexerConnectionName)

/* int ioctl(int fd,
             int request == MULTIPLEXER_INSERT_SECTIONS,
             MultiplexerData *arg);
*/
#define MULTIPLEXER_INSERT_SECTIONS                  (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+4U), MultiplexerData)

/* int ioctl(int fd,
             int request == MULTIPLEXER_ATTACH_SOURCE,
             MultiplexerAttachment *arg);
*/
#define MULTIPLEXER_ATTACH_SOURCE                    (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+5U), MultiplexerAttachment)

/* int ioctl(int fd,
             int request == MULTIPLEXER_DETACH_SOURCE,
             uint8_t *port);
*/
#define MULTIPLEXER_DETACH_SOURCE                    (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MUX_BASE+6U), uint8_t)

#endif
/* End of File. */
