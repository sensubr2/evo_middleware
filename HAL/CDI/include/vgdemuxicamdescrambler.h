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
CDI Issue 10
*/

/*
CDI header file for the demux icam descrambler device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXICAMDESCRAMBLER_H__
#define __NDS_CDI_VGDEMUXICAMDESCRAMBLER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/*  definitions. */
#define DEMUX_ICAMDESCRAMBLER_KEYSIZE_DVB    (8U)
#define DEMUX_ICAMDESCRAMBLER_KEYSIZE_NSA    (16U)

/* Key Flags definitions. */
#define DEMUX_ICAMDESCRAMBLER_KEYFLAG_NONE      (0U)
#define DEMUX_ICAMDESCRAMBLER_KEYFLAG_CWE       (2U)
#define DEMUX_ICAMDESCRAMBLER_KEYFLAG_AVCHIP    (4U)

/* Descriptor Tag definitions. */
#define DEMUX_ICAMDESCRAMBLER_KEY_TAG_CLEAR_CW             (0x1U)
#define DEMUX_ICAMDESCRAMBLER_KEY_TAG_ENCRYPTED_CW         (0x2U)
#define DEMUX_ICAMDESCRAMBLER_KEY_TAG_ENCRYPTED_KEY        (0x3U)
#define DEMUX_ICAMDESCRAMBLER_KEY_TAG_ENCRYPTION_SCHEME    (0x4U)
#define DEMUX_ICAMDESCRAMBLER_KEY_TAG_AV_ENCRYPTED_CW      (0x5U)
#define DEMUX_ICAMDESCRAMBLER_KEY_TAG_PARTNER_KEY          (0x6U)

/* Encryption Scheme definitions. */
#define DEMUX_ICAMDESCRAMBLER_SCH_3DES_2KEY               (0x2U)
#define DEMUX_ICAMDESCRAMBLER_SCH_3DES_2KEY_TWIST         (0x3U)
#define DEMUX_ICAMDESCRAMBLER_SCH_3DES_2KEY_HALF_TWIST    (0x4U)
#define DEMUX_ICAMDESCRAMBLER_SCH_AES_128_BITS            (0x10U)

/* Parity definitions. */
#define DEMUX_ICAMDESCRAMBLER_PARITY_ODD     (0x01U)
#define DEMUX_ICAMDESCRAMBLER_PARITY_EVEN    (0x02U)

/* DemuxIcamDescramblerControlWord structure */
typedef struct DemuxIcamDescramblerControlWord_cdi
{
    uint8_t  keyParity;
    uint8_t  keyLength;
    uint8_t  keyFlags;
    uint8_t  *keyOdd;
    uint8_t  *keyEven;
} DemuxIcamDescramblerControlWord;

/* DemuxIcamDescramblerVGKChallenge structure */
typedef struct DemuxIcamDescramblerVGKChallenge_cdi
{
    uint8_t   *nonce;
    uint8_t   nonceLength;
    uint8_t   *keyDescriptors;
    uint32_t  keyDescriptorsLength;
    uint8_t   *response;
    uint8_t   responseLength;
} DemuxIcamDescramblerVGKChallenge;

/* Encryption Flag Definitions definitions. */
#define DEMUX_ICAMDESCRAMBLER_DATA_ENCRYPT    (0x00U)
#define DEMUX_ICAMDESCRAMBLER_DATA_SIZING     (0x01U)

/* DemuxIcamDescramblerEncryptData structure */
typedef struct DemuxIcamDescramblerEncryptData_cdi
{
    uint8_t  inputDataLength;
    uint8_t  *inputData;
    uint8_t  flags;
    uint8_t  outputDataLength;
    uint8_t  *outputData;
} DemuxIcamDescramblerEncryptData;

/* Properties Tags Definitions definitions. */
#define DEMUX_ICAMDESCRAMBLER_PROP_TAG_CHIP_TYPE           (0x11U)
#define DEMUX_ICAMDESCRAMBLER_PROP_TAG_CHIP_ID             (0x12U)
#define DEMUX_ICAMDESCRAMBLER_PROP_TAG_HASH_KEY            (0x13U)
#define DEMUX_ICAMDESCRAMBLER_PROP_TAG_KEY_LADDER_DEPTH    (0x14U)
#define DEMUX_ICAMDESCRAMBLER_PROP_TAG_ENABLE_FLAGS        (0x15U)

/* DemuxIcamDescramblerGetProperties structure */
typedef struct DemuxIcamDescramblerGetProperties_cdi
{
    uint8_t  propertiesLength;
    uint8_t  propertiesLengthReturned;
    uint8_t  *properties;
} DemuxIcamDescramblerGetProperties;

/* Descrambler Types definitions. */
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_DVB_CSA                (0x01U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_DVB_CSA2               (0x01U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_NSA                    (0x02U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_DES                    (0x03U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_SYN_AES                (0x04U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_DVB_CSA_CONFORMANCE    (0x05U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_DVB_CSA3               (0x06U)
#define DEMUX_ICAM_DESCRAMBLER_ALGORITHM_AVCHIP_AES             (0x07U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_SET_TPID,
             uint32_t *tpid);
*/
#define DEMUX_ICAMDESCRAMBLER_SET_TPID                       (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_SET_CA_VALUE,
             uint8_t *value);
*/
#define DEMUX_ICAMDESCRAMBLER_SET_CA_VALUE                   (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+1U), uint8_t)

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_SET_CONTROL_WORD,
             DemuxIcamDescramblerControlWord *params);
*/
#define DEMUX_ICAMDESCRAMBLER_SET_CONTROL_WORD               (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+2U), DemuxIcamDescramblerControlWord)

/* Note: CDI_DEMUX_ID+3U (DEMUX_ICAMDESCRAMBLER_VGS_GET_PUBLIC_ID) removed in issue 4 */

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_GET_CHALLENGE_RESPONSE,
             DemuxIcamDescramblerVGKChallenge *params);
*/
#define DEMUX_ICAMDESCRAMBLER_GET_CHALLENGE_RESPONSE         (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+4U), DemuxIcamDescramblerVGKChallenge)

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA,
             DemuxIcamDescramblerEncryptData *arg);
*/
#define DEMUX_ICAMDESCRAMBLER_ENCRYPT_DATA                   (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+5U), DemuxIcamDescramblerEncryptData)

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES,
             DemuxIcamDescramblerGetProperties *arg);
*/
#define DEMUX_ICAMDESCRAMBLER_GET_PROPERTIES                 (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+6U), DemuxIcamDescramblerGetProperties)

/* int ioctl(int fd,
             int request == DEMUX_ICAMDESCRAMBLER_SET_ALGORITHM,
             uint8_t *type);
*/
#define DEMUX_ICAMDESCRAMBLER_SET_ALGORITHM                  (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMDESC_BASE+7U), uint8_t)

#endif
/* End of File. */
