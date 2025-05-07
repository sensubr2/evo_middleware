/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  XTV Support (Core) (XtvSupt)
*  File Name           :  dvbstrng.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  20-09-01
*
*  Description         :  Prototypes of DVB string processing functions.
*                         They are matched to API functions and also they
*                         are used internally in Core 4.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CERQUEIA  $$Date:   Sep 21 2001 15:02:32  $
******************************************************************************/



STATUS DvbStrLen(const UBYTE *string, USHORT *length);
STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src);
STATUS DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);
STATUS DvbStrCat(UBYTE *dest, const UBYTE *src);
