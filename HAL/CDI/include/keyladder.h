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
CDI header file for the keyladder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_KEYLADDER_H__
#define __NDS_CDI_KEYLADDER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Version definitions. */
#define KEYLADDER_CAP_V0    (0x00000001U)
#define KEYLADDER_CAP_V1    (0x00000002U)

/* Root Key Derivation definitions. */
#define KEYLADDER_METHOD_ETSI           (1U)
#define KEYLADDER_METHOD_CLEAR_OTP_1    (101U)
#define KEYLADDER_METHOD_CLEAR_OTP_2    (102U)
#define KEYLADDER_METHOD_CLEAR_OTP_3    (103U)
#define KEYLADDER_METHOD_CLEAR_OTP_4    (104U)
#define KEYLADDER_METHOD_CUSTOM_1       (1001U)
#define KEYLADDER_METHOD_CUSTOM_2       (1002U)
#define KEYLADDER_METHOD_CUSTOM_3       (1003U)
#define KEYLADDER_METHOD_CUSTOM_4       (1004U)
#define KEYLADDER_METHOD_CUSTOM_5       (1005U)
#define KEYLADDER_METHOD_CUSTOM_6       (1006U)
#define KEYLADDER_METHOD_CUSTOM_7       (1007U)
#define KEYLADDER_METHOD_CUSTOM_8       (1008U)
#define KEYLADDER_METHOD_CUSTOM_9       (1009U)
#define KEYLADDER_METHOD_CUSTOM_10      (1010U)
#define KEYLADDER_METHOD_CUSTOM_11      (1011U)
#define KEYLADDER_METHOD_CUSTOM_12      (1012U)
#define KEYLADDER_METHOD_CUSTOM_13      (1013U)
#define KEYLADDER_METHOD_CUSTOM_14      (1014U)
#define KEYLADDER_METHOD_CUSTOM_15      (1015U)
#define KEYLADDER_METHOD_CUSTOM_16      (1016U)
#define KEYLADDER_METHOD_CUSTOM_17      (1017U)
#define KEYLADDER_METHOD_CUSTOM_18      (1018U)
#define KEYLADDER_METHOD_CUSTOM_19      (1019U)
#define KEYLADDER_METHOD_CUSTOM_20      (1020U)
#define KEYLADDER_METHOD_CUSTOM_21      (1021U)
#define KEYLADDER_METHOD_CUSTOM_22      (1022U)
#define KEYLADDER_METHOD_CUSTOM_23      (1023U)
#define KEYLADDER_METHOD_CUSTOM_24      (1024U)
#define KEYLADDER_METHOD_CUSTOM_25      (1025U)
#define KEYLADDER_METHOD_CUSTOM_26      (1026U)
#define KEYLADDER_METHOD_CUSTOM_27      (1027U)
#define KEYLADDER_METHOD_CUSTOM_28      (1028U)
#define KEYLADDER_METHOD_CUSTOM_29      (1029U)
#define KEYLADDER_METHOD_CUSTOM_30      (1030U)

/* Key Ladder Algorithm definitions. */
#define KEYLADDER_ALGORITHM_AES     (0x00000010U)
#define KEYLADDER_ALGORITHM_TDES    (0x00000002U)

/* Tag definitions. */
#define KEYLADDER_DESC_TAG_LEVEL_DATA             (0xC1U)
#define KEYLADDER_DESC_TAG_ETSI_VENDOR_ID         (0xC2U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_1    (0xD1U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_2    (0xD2U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_3    (0xD3U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_4    (0xD4U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_5    (0xD5U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_6    (0xD6U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_7    (0xD7U)
#define KEYLADDER_DESC_TAG_CUSTOMER_RESERVED_8    (0xD8U)
#define KEYLADDER_DESC_TAG_SUPP_RESERVED_1        (0xE1U)

/* KeyLadderCapsEx structure */
typedef struct KeyLadderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} KeyLadderCapsEx;

/* Device Features definitions. */
#define KEYLADDER_FEATURE_CHALLENGE_0    (0x00000001U)
#define KEYLADDER_FEATURE_CHALLENGE_1    (0x00000002U)
#define KEYLADDER_FEATURE_CHALLENGE_2    (0x00000004U)
#define KEYLADDER_FEATURE_CHALLENGE_3    (0x00000008U)
#define KEYLADDER_FEATURE_CHALLENGE_4    (0x00000010U)

/* KeyLadderCapsV0 structure */

/* Obsolete:
   The following definition for KeyLadderCapsV0 is obsolete
   as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct KeyLadderCapsV0_cdi
{
    uint32_t  features;
    uint16_t  method;
    uint16_t  algorithm;
    uint8_t   levels;
} KeyLadderCapsV0;

/* KeyLadderCapsV1 structure */
typedef struct KeyLadderCapsV1_cdi
{
    uint32_t  features;
    uint16_t  method;
    uint16_t  algorithm;
    uint8_t   levels;
    uint8_t   context[8];
} KeyLadderCapsV1;

/* KeyLadderChallenge structure */
typedef struct KeyLadderChallenge_cdi
{
    DescriptorList  config;
    uint32_t        challengeSize;
    uint8_t         *challenge;
    uint32_t        responseSize;
    uint8_t         *response;
} KeyLadderChallenge;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == KEYLADDER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define KEYLADDER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_KEYLADDER_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == KEYLADDER_GET_CAPS_EX,
             KeyLadderCapsEx *caps);
*/
#define KEYLADDER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_KEYLADDER_BASE+1U), KeyLadderCapsEx)

/* int ioctl(int fd,
             int request == KEYLADDER_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define KEYLADDER_GET_DEVICE_INSTANCE          (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_KEYLADDER_BASE+2U), DeviceInstance)

/* int ioctl(int fd,
             int request == KEYLADDER_CHALLENGE_RESPONSE,
             KeyLadderChallenge *challenge);
*/
#define KEYLADDER_CHALLENGE_RESPONSE           (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_KEYLADDER_BASE+3U), KeyLadderChallenge)

#endif
/* End of File. */
