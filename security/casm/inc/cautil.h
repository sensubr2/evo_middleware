/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaUtil.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Utilities Header for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.1  $$Author:   DuplockP  $$Date:   Feb 28 2003 16:52:04  $
*
******************************************************************************/

#ifndef CAUTIL_H
#define CAUTIL_H

/**************
*   Defines   *
**************/

#define BYTE_OFFSET						(256)
#define SHORT_OFFSET					(65536)
#define LONG_OFFSET						(16777216)

#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))

/**************
* Prototypes  *
**************/
void CaInitUtil(void);
GCA_STATUS PendOnSemaphore(USHORT timeout);
GCA_STATUS PostSemaphore(void);
void ExtractDescHeader(UBYTE *desc_start, unsigned int *bytes_processed, UBYTE *desc_tag, UBYTE *desc_len);
void ExtractExtendedDescHeader(UBYTE * desc_start, unsigned int * bytes_processed, UBYTE * desc_tag, ULONG *desc_len);

ULONG PutValueIntoBigEndien(UBYTE *buffer, int length, ULONG value);
LONG CA_CompareTwoBuffers(UBYTE *p_source, ULONG source_len,
                                UBYTE *p_target, ULONG target_len);
void CA_ConvertHexToAscii(UBYTE *str, UBYTE *hex, USHORT len);
USHORT CA_ConvertAsciiToHex(UBYTE *str, UBYTE *hex, USHORT len);
ULONG GetValueFromBigEndienDesc(const UBYTE *buffer, int length);
USHORT GetUShortFromBigEndienDesc(UBYTE *inbytes);
ULONG GetULongFromBigEndienDesc(UBYTE *inbytes);
int BitmapToValue(UBYTE *rating_bitmap, int bitmap_length);
void ValueToBitmap(UBYTE *rating_bitmap, int bitmap_length, int rating_value);
ULONG ConvertJupiterDateToSecondsSince1970(UBYTE *jupiter_date_desc);
ULONG ConvertJupiterDateTimeToSecondsSince1970(UBYTE *jupiter_date_time_desc);
GCA_STATUS ConvertStatusJupiterToCore(int jupiter_status);
GCA_STATUS CaUserDisableRestrictionWithMasterPin(void);
GCA_STATUS ConvertJupiterCardStatusToGCAStatus(GCA_STATUS card_status);
BOOLEAN IsValidDateandTime(UBYTE *jupiter_date_time_desc);
int ConvertBigEndienULongToFourBytes (unsigned char *bts, unsigned long *val);
int ConvertBigEndienUShortToTwoBytes (unsigned char *bts, unsigned short *val);
void CA_ConvertBCDToDecimal(UBYTE *bcd, UBYTE length, ULONG *decimal);
CA_DEPLOYMENT_MODE CaGetDeploymetMode(void);
GCA_STATUS CaSetDeploymentModeToVerifier(CA_DEPLOYMENT_MODE deploymentMode);

#endif


