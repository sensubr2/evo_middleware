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
*  File Name           : dldcrc.h
*  Author              : David Cox
*  Originated          : crc.h
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   COXD  $$Date:   Oct 07 1996 10:25:22  $
*
******************************************************************************/

#ifndef _DLDCRC_H
#define _DLDCRC_H

extern BOOLEAN ValidateCrc(UBYTE *addr, ULONG length, ULONG crc);
extern void GetStoredCrc(UBYTE *baseaddr, ULONG offset, ULONG *crc);
extern void CalculateCrc(UBYTE *addr, ULONG length, ULONG *crc);
extern void StoreCrc(UBYTE *baseaddr, ULONG offset, ULONG crc);

#endif /* ifndef _DLDCRC_H */
