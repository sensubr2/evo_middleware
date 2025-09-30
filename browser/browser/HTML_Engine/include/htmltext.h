/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  HTML Text handler header file
*  File Name           :  htmltext.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.24.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:08:38  $
*
******************************************************************************/

#ifndef _HTMLTEXT_H
#define _HTMLTEXT_H

#include "apigui32.h"

#define MAX_CHARS_LINE              (100)

/***********************************************/
/* Flags for use with word wrap/fit algorithms */
/***********************************************/

/* We are at the start of the current line. */
#define WORDFIT_FLAG_STARTOFLINE    (0x1)

/* Do not attempt to wrap words onto the next line i.e. Fit as many characters
   from the input buffer that can be rendered in the available width. */
#define WORDFIT_FLAG_NOWRAP         (0x2) 

extern void BrowserDrawText(UBYTE *ptext);

extern void SetTextCharset(UBYTE *szCharset);
extern UBYTE GetCurrentCharset(void);
extern void ResetTextCharsetToDefault(void);
extern BOOLEAN BrowserWordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, UBYTE flags, const FONT_FORMAT_TRUECOLOUR *ff);
extern BOOLEAN BrowserWordFitUnicode(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, UBYTE flags, const FONT_FORMAT_TRUECOLOUR *ff);

extern STATUS Text_TranslateTextBuffer(UBYTE **buffer, USHORT bufferSize, BOOLEAN bRTLText);

#endif /* _HTMLTEXT_H */

