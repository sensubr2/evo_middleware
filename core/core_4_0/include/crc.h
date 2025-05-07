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
*  $Revision:   1.2  $$Author:   GALLIENP  $$Date:   28 Oct 1997 17:19:50  $
*
******************************************************************************/

#ifndef _DLDCRC_H
#define _DLDCRC_H

extern BOOLEAN ValidateCrc(UBYTE *addr, uint32_t length, uint32_t crc);
extern void CalculateCrc(UBYTE *addr, uint32_t length, uint32_t *crc);
extern void StoreCrc(UBYTE *baseaddr, uint32_t offset, uint32_t crc);

#endif /* ifndef _DLDCRC_H */
