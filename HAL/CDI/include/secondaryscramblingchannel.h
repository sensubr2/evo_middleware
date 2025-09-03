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
CDI header file for the secondary scrambling device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SECONDARYSCRAMBLINGCHANNEL_H__
#define __NDS_CDI_SECONDARYSCRAMBLINGCHANNEL_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 17.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Algorythm Type definitions. */
#define SECONDARY_SCRAMBLING_ALGORITHM_AES_ECB            (0x00000001U)
#define SECONDARY_SCRAMBLING_ALGORITHM_AES_CBC            (0x00000002U)
#define SECONDARY_SCRAMBLING_ALGORITHM_DES_ECB            (0x00000004U)
#define SECONDARY_SCRAMBLING_ALGORITHM_DES_CBC            (0x00000008U)
#define SECONDARY_SCRAMBLING_ALGORITHM_TRI_DES_ABA_ECB    (0x00000010U)
#define SECONDARY_SCRAMBLING_ALGORITHM_NSA_1              (0x00000020U)
#define SECONDARY_SCRAMBLING_ALGORITHM_NSA_2_MDD          (0x00000040U)
#define SECONDARY_SCRAMBLING_ALGORITHM_NSA_2_MDI          (0x00000080U)
#define SECONDARY_SCRAMBLING_ALGORITHM_TRI_DES_ABA_CBC    (0x00000100U)
/* Obsolete:
	The following definition for SECONDARY_SCRAMBLING_ALGORITHM_TRIPLEDES_ABA is obsolete
	as of CDI [version 2] Issue 8
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define SECONDARY_SCRAMBLING_ALGORITHM_TRIPLEDES_ABA      (SECONDARY_SCRAMBLING_ALGORITHM_TRI_DES_ABA_ECB)

/* Alignment Type definitions. */
#define SECONDARY_SCRAMBLING_ALIGNMENT_PACKET    (0x01U)
#define SECONDARY_SCRAMBLING_ALIGNMENT_BLOCK     (0x02U)

/* Packet Modes definitions. */
#define SECONDARY_SCRAMBLING_PACKET_MODE_ADAPTIVE           (0x01U)
#define SECONDARY_SCRAMBLING_PACKET_MODE_FIXED_PARTITION    (0x02U)

/* Termination Method Type definitions. */
#define SECONDARY_SCRAMBLING_TERMINATION_CLEAR                   (0x01U)
#define SECONDARY_SCRAMBLING_TERMINATION_CYPHER_TEXT_STEALING    (0x02U)
#define SECONDARY_SCRAMBLING_TERMINATION_XOR                     (0x03U)

/* SecondaryScramblingAlgorithmParams structure */
typedef struct SecondaryScramblingAlgorithmParams_cdi
{
    uint32_t  algorithmType;
    uint8_t   keySize;
    uint8_t   alignmentType;
    uint8_t   terminationType;
    uint8_t   packetMode;
    uint8_t   cryptoBlockSize;
    uint8_t   numClearBytesFromPacketStart;
    uint32_t  scramblingBlockSize;
} SecondaryScramblingAlgorithmParams;

/* SecondaryScramblingConfiguration structure */
typedef struct SecondaryScramblingConfiguration_cdi
{
    SecondaryScramblingAlgorithmParams  params;
    uint8_t                             *seedKey;
} SecondaryScramblingConfiguration;

/* SecondaryScramblingChannel Cap definitions. */
#define SECONDARY_SCRAMBLING_CHANNEL_CAP_LEGACY_CONFIGURATION    (0x00000001U)
#define SECONDARY_SCRAMBLING_CHANNEL_CAP_REQUIRE_SEED_KEY        (0x00000002U)
#define SECONDARY_SCRAMBLING_CHANNEL_CAP_MEMTOMEM_COPY           (0x00000004U)

/* SecondaryScramblingCaps structure */
typedef struct SecondaryScramblingCaps_cdi
{
    uint8_t   numEncryptDevices;
    uint8_t   numDecryptDevices;
    uint8_t   seedKeySize;
    uint32_t  functionalityMask;
    uint32_t  algorithmTypes;
} SecondaryScramblingCaps;

/* Operation Type definitions. */
#define SECONDARY_SCRAMBLING_OP_DECRYPT    (0x01U)
#define SECONDARY_SCRAMBLING_OP_ENCRYPT    (0x02U)

/* SecondaryScramblingChannelConfiguration structure */
typedef struct SecondaryScramblingChannelConfiguration_cdi
{
    uint8_t                           operation;
    SecondaryScramblingConfiguration  configuration;
} SecondaryScramblingChannelConfiguration;

/* SecondaryScramblingKey structure */
typedef struct SecondaryScramblingKey_cdi
{
    uint8_t  *key;
} SecondaryScramblingKey;

/* SecondaryScramblingCheckAlgorithmParams structure */
typedef struct SecondaryScramblingCheckAlgorithmParams_cdi
{
    uint8_t                             valid;
    SecondaryScramblingAlgorithmParams  params;
} SecondaryScramblingCheckAlgorithmParams;

/* SecondaryScramblingMemToMemCaps structure */
typedef struct SecondaryScramblingMemToMemCaps_cdi
{
    uint16_t  baseAlignment;
    uint16_t  lengthMin;
    uint16_t  lengthStep;
} SecondaryScramblingMemToMemCaps;

/* SecondaryScramblingMemToMemCopy structure */
typedef struct SecondaryScramblingMemToMemCopy_cdi
{
    uint8_t   *source;
    uint8_t   *destination;
    uint16_t  length;
} SecondaryScramblingMemToMemCopy;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_GET_ENCRYPT_CONNECTION_NAME,
             ConnectionName *name);
*/
#define SECONDARY_SCRAMBLING_GET_ENCRYPT_CONNECTION_NAME         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_GET_DECRYPT_CONNECTION_NAME,
             ConnectionName *name);
*/
#define SECONDARY_SCRAMBLING_GET_DECRYPT_CONNECTION_NAME         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+1U), ConnectionName)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_GET_CAPS,
             SecondaryScramblingCaps *caps);
*/
#define SECONDARY_SCRAMBLING_GET_CAPS                            (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+2U), SecondaryScramblingCaps)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_CONFIGURE,
             SecondaryScramblingChannelConfiguration *arg);
*/
#define SECONDARY_SCRAMBLING_CONFIGURE                           (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+3U), SecondaryScramblingChannelConfiguration)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_GET_LEGACY_CONFIGURATION,
             SecondaryScramblingConfiguration *arg);
*/
#define SECONDARY_SCRAMBLING_GET_LEGACY_CONFIGURATION            (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+4U), SecondaryScramblingConfiguration)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_ATTACH,
             DeviceName *device);
*/
#define SECONDARY_SCRAMBLING_ATTACH                              (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+5U), DeviceName)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_DETACH);
*/
#define SECONDARY_SCRAMBLING_DETACH                              (int)CDI_IO(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+6U))

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_SET_KEY,
             SecondaryScramblingKey *arg);
*/
#define SECONDARY_SCRAMBLING_SET_KEY                             (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+7U), SecondaryScramblingKey)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_CHECK_ALGORITHM_PARAMS,
             SecondaryScramblingCheckAlgorithmParams *arg);
*/
#define SECONDARY_SCRAMBLING_CHECK_ALGORITHM_PARAMS              (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+8U), SecondaryScramblingCheckAlgorithmParams)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_MEMTOMEM_GET_CAPS,
             SecondaryScramblingMemToMemCaps *caps);
*/
#define SECONDARY_SCRAMBLING_MEMTOMEM_GET_CAPS                   (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+9U), SecondaryScramblingMemToMemCaps)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_MEMTOMEM_COPY,
             SecondaryScramblingMemToMemCopy *arg);
*/
#define SECONDARY_SCRAMBLING_MEMTOMEM_COPY                       (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCHAN_BASE+10U), SecondaryScramblingMemToMemCopy)

#endif
/* End of File. */
