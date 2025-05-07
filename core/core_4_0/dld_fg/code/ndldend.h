/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldend.h
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   GALLIENP  $$Date:   28 Oct 1997 14:45:04  $
*
******************************************************************************/

#ifndef _DLDENDN_H
#define _DLDENDN_H

extern UBYTE GetValFromByteBits(UBYTE inbyte,
                                UBYTE *bits_processed,
                                UBYTE bits_wanted);
extern void GetUshortFromTwoUbytes(UBYTE in_byte1, UBYTE byte2, 
                                  USHORT *out_short);
extern void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2, 
                                   UBYTE in_byte3, UBYTE byte4, 
                                   uint32_t *out_long);
extern void PutUshortIntoTwoUbytes(USHORT in_short, 
                                  UBYTE *out_byte1, UBYTE *out_byte2);
extern void PutUlongIntoFourUbytes(uint32_t in_long, 
                                   UBYTE *out_byte1, UBYTE *out_byte2, 
                                   UBYTE *out_byte3, UBYTE *out_byte4);

#endif /* #ifndef _DLDENDN_H */
