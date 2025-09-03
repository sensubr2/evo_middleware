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
CDI header file for the ip front end device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_IPFRONTEND_H__
#define __NDS_CDI_IPFRONTEND_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <cdi_sys_socket.h>
#include <cdi_net_if.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define IP_FRONT_END_CAP_V0    (0x00000001U)

/* Packet filter types definitions. */
#define IP_FRONT_END_FILTERMASK_SRC        (0x00000001U)
#define IP_FRONT_END_FILTERMASK_DST        (0x00000002U)
#define IP_FRONT_END_FILTERMASK_SRC_DST    (0x00000004U)

/* Protocols definitions. */
#define IP_FRONT_END_PROTOCOL_IPV4    (0x00000001U)
#define IP_FRONT_END_PROTOCOL_IPV6    (0x00000002U)

/* IPFrontEndSocket structure */
typedef struct IPFrontEndSocket_cdi
{
    struct sockaddr_storage  source;
    struct sockaddr_storage  destination;
    uint32_t  filterMask;
} IPFrontEndSocket;

/* IPFrontEndCapsEx structure */
typedef struct IPFrontEndCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} IPFrontEndCapsEx;

/* Features definitions. */
#define IP_FRONT_END_FEATURE_BUFFERED_MODE     (0x00000001U)
#define IP_FRONT_END_FEATURE_DIRECT_MODE       (0x00000002U)
#define IP_FRONT_END_FEATURE_DYNAMIC_GROUPS    (0x00000004U)

/* IPFrontEndCapsV0 structure */
typedef struct IPFrontEndCapsV0_cdi
{
    uint32_t  features;
    uint32_t  protocols;
} IPFrontEndCapsV0;

/* Mode definitions. */
#define IP_FRONT_END_MODE_BUFFERED    (0x00000001U)
#define IP_FRONT_END_MODE_DIRECT      (0x00000002U)

/* IPFrontEndConfiguration structure */
typedef struct IPFrontEndConfiguration_cdi
{
    uint32_t  protocol;
    uint32_t  mode;
    char      interfaceName[IF_NAMESIZE];
} IPFrontEndConfiguration;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == IP_FRONT_END_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define IP_FRONT_END_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_IPFE_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == IP_FRONT_END_GET_CAPS_EX,
             IPFrontEndCapsEx *arg);
*/
#define IP_FRONT_END_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_IPFE_BASE+1U), IPFrontEndCapsEx)

/* int ioctl(int fd,
             int request == IP_FRONT_END_CONFIGURE,
             IPFrontEndConfiguration *arg);
*/
#define IP_FRONT_END_CONFIGURE                    (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_IPFE_BASE+2U), IPFrontEndConfiguration)

/* int ioctl(int fd,
             int request == IP_FRONT_END_ADD_GROUP,
             IPFrontEndSocket *arg);
*/
#define IP_FRONT_END_ADD_GROUP                    (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_IPFE_BASE+3U), IPFrontEndSocket)

/* int ioctl(int fd,
             int request == IP_FRONT_END_REMOVE_GROUP,
             IPFrontEndSocket *arg);
*/
#define IP_FRONT_END_REMOVE_GROUP                 (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_IPFE_BASE+4U), IPFrontEndSocket)

/* int ioctl(int fd,
             int request == IP_FRONT_END_START);
*/
#define IP_FRONT_END_START                        (int)CDI_IO(CDI_FE_ID, (CDI_DEV_IPFE_BASE+5U))

/* int ioctl(int fd,
             int request == IP_FRONT_END_STOP);
*/
#define IP_FRONT_END_STOP                         (int)CDI_IO(CDI_FE_ID, (CDI_DEV_IPFE_BASE+6U))

#endif
/* End of File. */
