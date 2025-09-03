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
CDI header file for the ir blaster device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_IRBLASTER_H__
#define __NDS_CDI_IRBLASTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Symbol structure */
typedef struct Symbol_cdi
{
    uint32_t  mark;
    uint32_t  space;
} Symbol;

/* Coding Methods definitions. */
#define IR_BLASTER_CODING_PULSE    (0x01U)
#define IR_BLASTER_CODING_SPACE    (0x02U)
#define IR_BLASTER_CODING_SHIFT    (0x04U)

/* IRBlasterCaps structure */
typedef struct IRBlasterCaps_cdi
{
    uint8_t   repeatCountMax;
    uint32_t  packetDurationMin;
    uint32_t  packetDurationMax;
    uint32_t  subCarrierFrequencyMin;
    uint32_t  subCarrierFrequencyMax;
    uint8_t   codingModes;
    uint8_t   payloadSymbolsMin;
    uint8_t   payloadSymbolsMax;
    Symbol    payloadSymbolDurationMin;
    Symbol    payloadSymbolDurationMax;
    uint8_t   startSymbolsMin;
    uint8_t   startSymbolsMax;
    Symbol    startSymbolDurationMin;
    Symbol    startSymbolDurationMax;
    uint8_t   stopSymbolsMin;
    uint8_t   stopSymbolsMax;
    Symbol    stopSymbolDurationMin;
    Symbol    stopSymbolDurationMax;
} IRBlasterCaps;

/* IRBlasterConfiguration structure */
typedef struct IRBlasterConfiguration_cdi
{
    uint8_t   repeatCount;
    uint32_t  packetDuration;
    uint32_t  subCarrierFreq;
    uint8_t   dutyCycle;
    uint8_t   codingMode;
    uint8_t   payLoadSymbols;
    Symbol    bitZeroPayloadSymbolDurations;
    Symbol    bitOnePayloadSymbolDurations;
    uint8_t   startSymbols;
    Symbol    *bitZeroStartSymbolDuration;
    Symbol    *bitOneStartSymbolDuration;
    uint8_t   stopSymbols;
    Symbol    *bitZeroStopSymbolDuration;
    Symbol    *bitOneStopSymbolDuration;
} IRBlasterConfiguration;

/* IRBlasterSend structure */
typedef struct IRBlasterSend_cdi
{
    const uint8_t  *command;
    uint8_t  bitCount;
} IRBlasterSend;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == IR_BLASTER_GET_CAPS,
             IRBlasterCaps *caps);
*/
#define IR_BLASTER_GET_CAPS          (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_IRBLAST_BASE+0U), IRBlasterCaps)

/* int ioctl(int fd,
             int request == IR_BLASTER_CONFIGURE,
             IRBlasterConfiguration *configuration);
*/
#define IR_BLASTER_CONFIGURE         (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_IRBLAST_BASE+1U), IRBlasterConfiguration)

/* int ioctl(int fd,
             int request == IR_BLASTER_SEND,
             IRBlasterSend *command);
*/
#define IR_BLASTER_SEND              (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_IRBLAST_BASE+2U), IRBlasterSend)

#endif
/* End of File. */
