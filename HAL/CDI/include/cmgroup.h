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
CDI header file for the content management group device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CMGROUP_H__
#define __NDS_CDI_CMGROUP_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define CMGROUP_CAP_V0    (0x00000001U)

/* CmGroupCapsEx structure */
typedef struct CmGroupCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} CmGroupCapsEx;

/* CM Group Feature definitions. */
#define CMGROUP_FEATURE_PER_ALGORITHM_KEY_LADDER    (0x00000002U)
/* Obsolete:
	The following definition for CMGROUP_FEATURE_KEY_LADDER is obsolete
	as of CDI [version 2] Issue 20
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define CMGROUP_FEATURE_KEY_LADDER                  (0x00000001U)

/* CmGroupCapsV0 structure */
typedef struct CmGroupCapsV0_cdi
{
    uint32_t  features;
    uint16_t  numCmChannels;
    uint8_t   switchCombinations[32];
    uint8_t   context[8];
    uint16_t  numLocalDescramRecords;
    uint16_t  numEsaDescramRecords;
    uint16_t  numLocalScramRecords;
} CmGroupCapsV0;

/* Content Management Group Feature Definitions definitions. */
#define CMGROUP_ALG_FEATURE_IV1                             (0x00000001U)
#define CMGROUP_ALG_FEATURE_IV2                             (0x00000002U)
#define CMGROUP_ALG_FEATURE_LOAD_IV_WITH_KEYS               (0x00000004U)
#define CMGROUP_ALG_FEATURE_WRITE_SOFTWARE_TRANSPORT_KEY    (0x00000008U)

/* CmGroupAlgorithmRecord structure */
typedef struct CmGroupAlgorithmRecord_cdi
{
    uint8_t   algorithm;
    uint8_t   parities;
    uint32_t  features;
} CmGroupAlgorithmRecord;

/* CmGroupAlgorithmCaps structure */
typedef struct CmGroupAlgorithmCaps_cdi
{
    CmGroupAlgorithmRecord  *LocalDescramRecords;
    CmGroupAlgorithmRecord  *EsaDescramRecords;
    CmGroupAlgorithmRecord  *LocalScramRecords;
} CmGroupAlgorithmCaps;

/* CmGroupNumKeyLadderConnectionsEx structure */
typedef struct CmGroupNumKeyLadderConnectionsEx_cdi
{
    uint8_t  algorithm;
    uint8_t  numConnections;
} CmGroupNumKeyLadderConnectionsEx;

/* CmGroupKeyLadderConnectionEx structure */
typedef struct CmGroupKeyLadderConnectionEx_cdi
{
    uint8_t         algorithm;
    ConnectionName  name;
} CmGroupKeyLadderConnectionEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CMGROUP_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CMGROUP_GET_CAPS_EX_VERSIONS                     (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == CMGROUP_GET_CAPS_EX,
             CmGroupCapsEx *caps);
*/
#define CMGROUP_GET_CAPS_EX                              (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+1U), CmGroupCapsEx)

/* int ioctl(int fd,
             int request == CMGROUP_GET_ALGORITHM_CAPS,
             CmGroupAlgorithmCaps *algorithms);
*/
#define CMGROUP_GET_ALGORITHM_CAPS                       (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+2U), CmGroupAlgorithmCaps)

/* int ioctl(int fd,
             int request == CMGROUP_GET_NUM_KEYLADDER_CONNECTIONS,
             uint32_t *keyladders);
*/

/* Obsolete:
   The following definition for ioctl CMGROUP_GET_NUM_KEYLADDER_CONNECTIONS
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define CMGROUP_GET_NUM_KEYLADDER_CONNECTIONS            (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == CMGROUP_GET_KEYLADDER_CONNECTION_NAME,
             ConnectionName *name);
*/

/* Obsolete:
   The following definition for ioctl CMGROUP_GET_KEYLADDER_CONNECTION_NAME
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define CMGROUP_GET_KEYLADDER_CONNECTION_NAME            (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == CMGROUP_GET_NUM_KEYLADDER_CONNECTIONS_EX,
             CmGroupNumKeyLadderConnectionsEx *arg);
*/
#define CMGROUP_GET_NUM_KEYLADDER_CONNECTIONS_EX         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+5U), CmGroupNumKeyLadderConnectionsEx)

/* int ioctl(int fd,
             int request == CMGROUP_GET_KEYLADDER_CONNECTION_NAME_EX,
             CmGroupKeyLadderConnectionEx *query);
*/
#define CMGROUP_GET_KEYLADDER_CONNECTION_NAME_EX         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMGROUP_BASE+6U), CmGroupKeyLadderConnectionEx)

#endif
/* End of File. */
