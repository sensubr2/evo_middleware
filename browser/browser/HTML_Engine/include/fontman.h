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
*  Task/Module Name    :  Dynamic Font Manager Header
*  File Name           :  fontman.h
*  Author              :  Steve Taylor
*
*  Description         :  This module handles register/unregistering fonts,
*                      :  and requests for fonts.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:07:00  $
*
******************************************************************************/

#ifndef __FONTMAN_H
#define __FONTMAN_H

#include "apigui32.h"

extern STATUS Fontman_LoadFont(FRAME *frame, UBYTE *src);
extern STATUS Fontman_RegisterDownloadedFont(FRAME *frame, struct content_obj_t *fontobj);
extern void Fontman_UnregisterAllDownloadedFonts(void);

extern UBYTE CalculateFontLineSpacing(FONT_FORMAT_TRUECOLOUR *pFontFormat);

#endif /* __FONTMAN_H */
