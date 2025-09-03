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
CDI header file for the demux descrambler device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXDESCRAMBLER_H__
#define __NDS_CDI_DEMUXDESCRAMBLER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* DemuxDescrambler Key definitions. */
#define DEMUX_DESCRAMBLER_DVB_KEY    (8U)
#define DEMUX_DESCRAMBLER_EXT_KEY    (64U)

/* DemuxDescrambler Parity definitions. */
#define DEMUX_DESCRAMBLER_PARITY_ODD     (0x01U)
#define DEMUX_DESCRAMBLER_PARITY_EVEN    (0x02U)

/* Key Flag definitions. */
#define DEMUX_DESCRAMBLER_KEYFLAG_NONE           (0U)
#define DEMUX_DESCRAMBLER_KEYFLAG_PARTNER_CWE    (2U)
#define DEMUX_DESCRAMBLER_KEYFLAG_CWE            (DEMUX_DESCRAMBLER_KEYFLAG_PARTNER_CWE)

/* Partner CWE definitions. */
#define DEMUX_DESCRAMBLER_KEY_TAG_01    (0x01U)
#define DEMUX_DESCRAMBLER_KEY_TAG_02    (0x02U)
#define DEMUX_DESCRAMBLER_KEY_TAG_03    (0x03U)
#define DEMUX_DESCRAMBLER_KEY_TAG_04    (0x04U)
#define DEMUX_DESCRAMBLER_KEY_TAG_06    (0x06U)

/* DemuxDescramblerControlWord structure */
typedef struct DemuxDescramblerControlWord_cdi
{
    uint8_t  keyParity;
    uint8_t  keyLength;
    uint8_t  keyFlags;
    uint8_t  *keyOdd;
    uint8_t  *keyEven;
} DemuxDescramblerControlWord;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_DESCRAMBLER_ADD_TPID,
             uint32_t *tpid);
*/
#define DEMUX_DESCRAMBLER_ADD_TPID                 (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXDESC_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_DESCRAMBLER_REMOVE_TPID,
             uint32_t *tpid);
*/
#define DEMUX_DESCRAMBLER_REMOVE_TPID              (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXDESC_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_DESCRAMBLER_SET_CONTROL_WORD,
             DemuxDescramblerControlWord *params);
*/
#define DEMUX_DESCRAMBLER_SET_CONTROL_WORD         (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXDESC_BASE+2U), DemuxDescramblerControlWord)

#endif
/* End of File. */
