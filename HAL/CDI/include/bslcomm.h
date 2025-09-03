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
CDI header file for the bslcomm device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_BSLCOMM_H__
#define __NDS_CDI_BSLCOMM_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define BSLCOMM_CAP_V0    (0x00000001U)

/* BSLCOMMTransfer structure */
typedef struct BSLCOMMTransfer_cdi
{
    uint16_t  index;
    uint32_t  size;
    void      *buffer;
} BSLCOMMTransfer;

/* Bootstrap Loader Features definitions. */
#define BSLCOMM_FEATURE_BSL2    (0x00000001U)

/* BSLCOMMCapsEx structure */
typedef struct BSLCOMMCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} BSLCOMMCapsEx;

/* BSLCOMMCapsV0 structure */
typedef struct BSLCOMMCapsV0_cdi
{
    uint32_t  features;
    uint16_t  numTables;
} BSLCOMMCapsV0;

/* Table Flags definitions. */
#define BSLCOMM_TABLE_FLAG_READABLE     (0x00000001U)
#define BSLCOMM_TABLE_FLAG_WRITEABLE    (0x00000002U)

/* BSLCOMMTableInfo structure */
typedef struct BSLCOMMTableInfo_cdi
{
    uint16_t  index;
    uint16_t  typeId;
    uint32_t  size;
    uint32_t  flags;
} BSLCOMMTableInfo;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == BSLCOMM_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define BSLCOMM_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_BSLCOMM_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == BSLCOMM_GET_CAPS_EX,
             BSLCOMMCapsEx *caps);
*/
#define BSLCOMM_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_BSLCOMM_BASE+1U), BSLCOMMCapsEx)

/* int ioctl(int fd,
             int request == BSLCOMM_GET_TABLE_INFO,
             BSLCOMMTableInfo *arg);
*/
#define BSLCOMM_GET_TABLE_INFO               (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_BSLCOMM_BASE+2U), BSLCOMMTableInfo)

/* int ioctl(int fd,
             int request == BSLCOMM_READ_TABLE,
             BSLCOMMTransfer *arg);
*/
#define BSLCOMM_READ_TABLE                   (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_BSLCOMM_BASE+3U), BSLCOMMTransfer)

/* int ioctl(int fd,
             int request == BSLCOMM_WRITE_TABLE,
             BSLCOMMTransfer *arg);
*/
#define BSLCOMM_WRITE_TABLE                  (int)CDI_IOW_T(CDI_ENVCNTRL_ID, (CDI_DEV_BSLCOMM_BASE+4U), BSLCOMMTransfer)

/* int ioctl(int fd,
             int request == BSLCOMM_REVERT_DEFAULT);
*/
#define BSLCOMM_REVERT_DEFAULT               (int)CDI_IO(CDI_ENVCNTRL_ID, (CDI_DEV_BSLCOMM_BASE+5U))

#endif
/* End of File. */
