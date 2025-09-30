/*****************************************************************************
*  Copyright (c) 1999-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Text Charset Handler Header
*  File Name           :  charset.h
*  Author              :  Steve Taylor
*  Originated          :  
*
*  Description         :  Contains functions to convert between HTML charsets
*                      :  (e.g. UTF-8 to UNICODE)
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   KINGS  $$Date:   Apr 23 2002 15:37:48  $
*
******************************************************************************/

#ifndef _CHARSET_H
#define _CHARSET_H

#ifdef BYTE_SWAP_UNICODE
#define UNICODE_ANSICHAR_COMPARE(puc, ac)   ((*puc == (UBYTE)ac) && (*(puc + 1) == (UBYTE)'\0'))
#else
#define UNICODE_ANSICHAR_COMPARE(puc, ac)   ((*(puc + 1) == (UBYTE)ac) && (*puc == (UBYTE)'\0'))
#endif

/* A macro to determine if the given character is a DVB string prefix */
/* valid DVB prefixes are 0x01 - 0x1F, 0x9F is a NDS prefix to identify a */
/* hebrew string that has been reversed.                                  */
#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)

extern STATUS ConvertUTF8ToUCS2(UBYTE *pStringIn, UBYTE *pStringOut, USHORT usStringOutLen, BOOLEAN bRightToLeftText);
extern STATUS ConvertUCS2ToUTF8(UBYTE *pStringIn, UBYTE *pStringOut, USHORT usStringOutLen, BOOLEAN bRightToLeftText);

#endif /* _CHARSET_H */

