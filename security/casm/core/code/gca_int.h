/*****************************************************************************
*  Copyright (c) 1996  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Generic CA Wrapper
*  Task/Module Name    : Download
*  File Name           : gca_int.h
*  Author              : Chris Power
*  Originated          : 5/10/01
*
*  Description         : This is the interbnal headre file for the Generic
*                      : CA wrapper
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   umeshns  $$Date:   Jul 06 2006 17:59:28  $
*
******************************************************************************/
#ifndef __GCA_INT_H__
#define __GCA_INT_H__

#define NDS_LONG_OFFSET     (16777216)
#define NDS_SHORT_OFFSET    (66536)
#define NDS_BYTE_OFFSET     (256)

#define NDS_BYTES_IN_LONG   (0x04)
#define NDS_BYTES_IN_SHORT  (0x02)
#define NDS_BYTES_IN_BYTE   (0x01)

#define CA_BITS_IN_NIBBLE                   (4)
#define CA_BITS_IN_BYTE                     ((USHORT)(8))
#define CA_BITS_IN_SHORT                    (16)
#define CA_BITS_IN_LONG                     (32)
#define CA_BITS_IN_THREE_BYTES              (24)
#define CA_BITS_IN_THREE_NIBBLES            (12)
#define CA_BITS_TO_BYTES                    (3)

#define CA_BYTES_IN_BYTE                    (1)
#define CA_BYTES_IN_SHORT                   (2)
#define CA_BYTES_IN_LONG                    (4)

/* Build Configuration Area lengths */
#define BCA_MANUFACTURER_ID_LEN                 (CA_BYTES_IN_BYTE)
#define BCA_MODEL_ID_LEN                        (CA_BYTES_IN_BYTE)
#define BCA_HARDWAREE_ID_LEN                    (CA_BYTES_IN_BYTE)
#define BCA_VERSION_NUM_LEN                     (CA_BYTES_IN_BYTE)

/* flash header lengths */
#define FLASH_HDR_SOFTWARE_VERSION_ID_LEN       (CA_BYTES_IN_SHORT)
#define FLASH_HDR_DOWNLOAD_VERSION_LEN          (CA_BYTES_IN_BYTE)

#define MAX_TEXT_LENGTH 9 /* card id length of 8 alphanumerics + null termination */

/* YES CA System IDs, special processing of PMT during Playback for XTV */
/* Recordings made using P1 cards be able to Playback using P2 cards */
#define YES_P1_CAS_ID       0x90C
#define YES_P2_CAS_ID       0x90D

#define FP_REGION_DATA_LENGTH 11

typedef struct
{
    UBYTE region_data[FP_REGION_DATA_LENGTH];
    UBYTE text_length;
    UBYTE text[MAX_TEXT_LENGTH]; /* first byte of text */
} FP_PARAMS;

/* ver_i_nl.c */
int STBControlMessageHandler(unsigned char *data, int data_length, int flags);

/* crc_util.c */
BOOLEAN Util_ValidateCrc(UBYTE *addr, ULONG length, ULONG crc); 
void Util_CalculateCrc(UBYTE *addr, ULONG length, ULONG *crc); 
void Util_StoreCrc(UBYTE *baseaddr, ULONG offset, ULONG crc);

ULONG ReadUlong(UBYTE *inbytes, USHORT *bits_processed);
USHORT ReadUshort(UBYTE *inbytes, USHORT *bits_processed);
UBYTE ReadUbyte(UBYTE *inbytes, USHORT *bits_processed);
ULONG ReadNextXBits(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);

void WriteUlong(UBYTE *outbytes, USHORT *bits_processed, ULONG data);
void WriteUshort(UBYTE *outbytes, USHORT *bits_processed, USHORT data);
void WriteUbyte(UBYTE *outbytes, USHORT *bits_processed, UBYTE data);

/* CASM task */
void CreateCasmTask(void);
/* CASM intrface task event handlers */
/* Fingerprinting function handler prototypes */
void ActionCasm_FP_CovertFingerprint(void *payload);
void ActionCasm_FP_CovertTimerAlarm(void *payload);
void ActionCasm_FP_OvertFingerprint(FP_PARAMS *fp_params);
void ActionCasm_FP_CancelFingerprint(void);
void ActionCasm_FP_BitmapRemoved(void *payload);
void ActionCasm_FP_OvertTimerAlarm(void *payload);
void ActionCasm_FP_OvertBitmapCallback(void *payload);

void ActionCasm_APP_HandleVerifierEvent(void *payload);
void ActionCasm_FP_ResolutionUpdate();

#ifdef COVERT_FP_EX
void ActionCovertfpDisplay(void *payload);
void ActionCovertfpDisplayTimerExpired(void *payload);
void ActionCovertfpInputResolutionUpdate();
int ActionEnableCovertFP(void *payload);

#endif

#endif /* __GCA_INT_H__ */

