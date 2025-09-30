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
*  Task/Module Name    :  Background Image Handler header file
*  File Name           :  bg_image.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   gibsonw  $$Date:   Oct 28 2004 15:27:26  $
*
******************************************************************************/

#ifndef _BG_IMAGE_H
#define _BG_IMAGE_H

extern STATUS BgImage_ReLoadBackgroundImage(FRAME *frame, UBYTE *bg_url);
extern STATUS BgImage_LoadBackgroundImage(FRAME *frame, UBYTE *bg_url);
extern STATUS BgImage_LoadTableBackgroundImage(FRAME *frame, UBYTE *bg_url, USHORT width, USHORT height);
extern STATUS BgImage_DisplayBackgroundImage(FRAME *frame, struct content_obj_t *imgobj);
extern void BgImage_ReloadBgIframe(void);
extern void BgImage_InvalidateLastBgImage(BOOLEAN bForgetFilename);
extern UBYTE *BgImage_GetBackgroundImageSrc(void);
extern STATUS BgImage_SetTvBackground(FRAME *frame, UBYTE *tvUri, BOOLEAN bClearOsd);

#endif /* _BG_IMAGE_H */


