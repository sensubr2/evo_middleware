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
CDI header file for the rf4ce zrc user input device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RF4CEZRC_H__
#define __NDS_CDI_RF4CEZRC_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <rf4cecommon.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define RF4CE_ZRC_INPUT_CAP_V0    (0x00000001U)
#define RF4CE_ZRC_INPUT_CAP_V1    (0x00000002U)

/* RF4CEZRCInputCookedKeystrokeEvent structure */
typedef struct RF4CEZRCInputCookedKeystrokeEvent_cdi
{
    RF4CEIEEEAddress  address;
    uint16_t          keyCode;
    uint16_t          flags;
} RF4CEZRCInputCookedKeystrokeEvent;

/* RF4CEZRCInputRawKeystrokeEvent structure */
typedef struct RF4CEZRCInputRawKeystrokeEvent_cdi
{
    RF4CEIEEEAddress  address;
    uint8_t           dataLength;
    uint8_t           data[15];
} RF4CEZRCInputRawKeystrokeEvent;

/* RF4CEZRCInputAttributes structure */

/* Obsolete:
   The following definition for RF4CEZRCInputAttributes is obsolete
   as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct RF4CEZRCInputAttributes_cdi
{
    uint32_t  aplKeyRepeatWaitTime;
} RF4CEZRCInputAttributes;

/* Attribute definitions. */
#define RF4CE_ZRC_INPUT_ATTR_KEY_REP_INT           (0x00000001U)
#define RF4CE_ZRC_INPUT_ATTR_KEY_REP_WAIT          (0x00000002U)
#define RF4CE_ZRC_INPUT_ATTR_RESP_WAIT             (0x00000004U)
#define RF4CE_ZRC_INPUT_ATTR_MAX_PAIR_CAND         (0x00000008U)
#define RF4CE_ZRC_INPUT_ATTR_LINK_LOST_WAIT        (0x00000010U)
#define RF4CE_ZRC_INPUT_ATTR_AUTO_CHECK_VAL_PER    (0x00000020U)
#define RF4CE_ZRC_INPUT_ATTR_VAL_WAIT              (0x00000040U)
#define RF4CE_ZRC_INPUT_ATTR_VAL_INIT_WDOG         (0x00000080U)

/* RF4CEZRCInputAttribute structure */
typedef struct RF4CEZRCInputAttribute_cdi
{
    uint32_t  id;
    union
    {
        uint32_t  u32;
        void      *reserved;
    } value;
} RF4CEZRCInputAttribute;

/* RF4CEZRCInputCapsEx structure */
typedef struct RF4CEZRCInputCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} RF4CEZRCInputCapsEx;

/* RF4CEZRCInputCapsV0 structure */

/* Obsolete:
   The following definition for RF4CEZRCInputCapsV0 is obsolete
   as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct RF4CEZRCInputCapsV0_cdi
{
    uint32_t  mode;
    uint16_t  profileId;
} RF4CEZRCInputCapsV0;

/* RF4CEZRCInputCapsV1 structure */
typedef struct RF4CEZRCInputCapsV1_cdi
{
    uint32_t  features;
    uint32_t  mode;
    uint16_t  profileId;
} RF4CEZRCInputCapsV1;

/* RF4CEZRCInputConfigure structure */
typedef struct RF4CEZRCInputConfigure_cdi
{
    uint32_t  mode;
    uint8_t   keyRepeatEnable;
} RF4CEZRCInputConfigure;

/* RF4CEZRCInputAttributeQuery structure */
typedef struct RF4CEZRCInputAttributeQuery_cdi
{
    uint32_t  readable;
    uint32_t  writable;
} RF4CEZRCInputAttributeQuery;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define RF4CE_ZRC_INPUT_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_GET_CAPS_EX,
             RF4CEZRCInputCapsEx *arg);
*/
#define RF4CE_ZRC_INPUT_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+1U), RF4CEZRCInputCapsEx)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_CONFIGURE,
             RF4CEZRCInputConfigure *config);
*/

/* Obsolete:
   The following definition for ioctl RF4CE_ZRC_INPUT_CONFIGURE
   is obsolete as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define RF4CE_ZRC_INPUT_CONFIGURE                    (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+2U), RF4CEZRCInputConfigure)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_SET_ATTRIBUTES,
             RF4CEZRCInputAttributes *attributes);
*/

/* Obsolete:
   The following definition for ioctl RF4CE_ZRC_INPUT_SET_ATTRIBUTES
   is obsolete as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define RF4CE_ZRC_INPUT_SET_ATTRIBUTES               (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+3U), RF4CEZRCInputAttributes)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_GET_ATTRIBUTES,
             RF4CEZRCInputAttributes *attributes);
*/

/* Obsolete:
   The following definition for ioctl RF4CE_ZRC_INPUT_GET_ATTRIBUTES
   is obsolete as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define RF4CE_ZRC_INPUT_GET_ATTRIBUTES               (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+4U), RF4CEZRCInputAttributes)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_ATTRIBUTE_QUERY,
             RF4CEZRCInputAttributeQuery *attributes);
*/
#define RF4CE_ZRC_INPUT_ATTRIBUTE_QUERY              (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+5U), RF4CEZRCInputAttributeQuery)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_ATTRIBUTE_SET,
             RF4CEZRCInputAttribute *attribute);
*/
#define RF4CE_ZRC_INPUT_ATTRIBUTE_SET                (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+6U), RF4CEZRCInputAttribute)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_ATTRIBUTE_GET,
             RF4CEZRCInputAttribute *attribute);
*/
#define RF4CE_ZRC_INPUT_ATTRIBUTE_GET                (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+7U), RF4CEZRCInputAttribute)

/* int ioctl(int fd,
             int request == RF4CE_ZRC_INPUT_CONFIGURE_EX,
             uint32_t *mode);
*/
#define RF4CE_ZRC_INPUT_CONFIGURE_EX                 (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_ZRC_INPUT_BASE+8U), uint32_t)

#endif
/* End of File. */
