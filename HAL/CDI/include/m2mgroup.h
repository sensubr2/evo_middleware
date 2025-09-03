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
CDI header file for the m2mgroup device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_M2MGROUP_H__
#define __NDS_CDI_M2MGROUP_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define M2MGROUP_CAP_V0    (0x00000001U)

/* M2MGroupCapsEx structure */
typedef struct M2MGroupCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} M2MGroupCapsEx;

/* M2M Group Feature definitions. */
#define M2MGROUP_FEATURE_PER_ALGORITHM_KEY_LADDER    (0x00000002U)
/* Obsolete:
	The following definition for M2MGROUP_FEATURE_KEY_LADDER is obsolete
	as of CDI [version 2] Issue 20
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define M2MGROUP_FEATURE_KEY_LADDER                  (0x00000001U)

/* M2MGroupCapsV0 structure */
typedef struct M2MGroupCapsV0_cdi
{
    uint32_t  features;
    uint16_t  numM2MChannels;
    uint8_t   context[8];
    uint16_t  numAlgorithmRecords;
} M2MGroupCapsV0;

/* M2MGroup Algorithm Feature Definitions definitions. */
#define M2MGROUP_ALG_FEATURE_WRITE_SOFTWARE_KEY    (0x00000002U)
#define M2MGROUP_ALG_FEATURE_OPERATION_ANY         (0x00000004U)

/* M2MGroupAlgorithmRecord structure */
typedef struct M2MGroupAlgorithmRecord_cdi
{
    uint8_t   algorithm;
    uint32_t  features;
} M2MGroupAlgorithmRecord;

/* M2MGroupNumKeyLadderConnectionsEx structure */
typedef struct M2MGroupNumKeyLadderConnectionsEx_cdi
{
    uint8_t  algorithm;
    uint8_t  numConnections;
} M2MGroupNumKeyLadderConnectionsEx;

/* M2MGroupKeyLadderConnectionEx structure */
typedef struct M2MGroupKeyLadderConnectionEx_cdi
{
    uint8_t         algorithm;
    ConnectionName  name;
} M2MGroupKeyLadderConnectionEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == M2MGROUP_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define M2MGROUP_GET_CAPS_EX_VERSIONS                     (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == M2MGROUP_GET_CAPS_EX,
             M2MGroupCapsEx *arg);
*/
#define M2MGROUP_GET_CAPS_EX                              (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+1U), M2MGroupCapsEx)

/* int ioctl(int fd,
             int request == M2MGROUP_GET_ALGORITHM_CAPS,
             M2MGroupAlgorithmRecord *records);
*/
#define M2MGROUP_GET_ALGORITHM_CAPS                       (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+2U), M2MGroupAlgorithmRecord)

/* int ioctl(int fd,
             int request == M2MGROUP_GET_NUM_KEYLADDER_CONNECTIONS,
             uint32_t *keyladders);
*/

/* Obsolete:
   The following definition for ioctl M2MGROUP_GET_NUM_KEYLADDER_CONNECTIONS
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define M2MGROUP_GET_NUM_KEYLADDER_CONNECTIONS            (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == M2MGROUP_GET_KEYLADDER_CONNECTION_NAME,
             ConnectionName *name);
*/

/* Obsolete:
   The following definition for ioctl M2MGROUP_GET_KEYLADDER_CONNECTION_NAME
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define M2MGROUP_GET_KEYLADDER_CONNECTION_NAME            (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == M2MGROUP_GET_NUM_KEYLADDER_CONNECTIONS_EX,
             M2MGroupNumKeyLadderConnectionsEx *arg);
*/
#define M2MGROUP_GET_NUM_KEYLADDER_CONNECTIONS_EX         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+5U), M2MGroupNumKeyLadderConnectionsEx)

/* int ioctl(int fd,
             int request == M2MGROUP_GET_KEYLADDER_CONNECTION_NAME_EX,
             M2MGroupKeyLadderConnectionEx *query);
*/
#define M2MGROUP_GET_KEYLADDER_CONNECTION_NAME_EX         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MGROUP_BASE+6U), M2MGroupKeyLadderConnectionEx)

#endif
/* End of File. */
