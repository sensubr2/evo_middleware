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
*  Task/Module Name    :  Still I-Frame Image handler header file
*  File Name           :  iframe.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   KINGS  $$Date:   Jul 31 2001 15:23:02  $
*
******************************************************************************/

#ifndef _IFRAME_H
#define _IFRAME_H

/* Alignment restrictions for I-Frame images */
#define IFRAME_IMAGE_X_ALIGNMENT        (16)
#define IFRAME_IMAGE_Y_ALIGNMENT        (16)
#define IFRAME_IMAGE_WIDTH_ALIGNMENT    (16)
#define IFRAME_IMAGE_HEIGHT_ALIGNMENT   (16)

extern void IFrame_Init(void);
extern STATUS IFrame_DisplayIFrameImage(struct content_obj_t *content_obj, USHORT x, USHORT y, USHORT width, USHORT height, USHORT border);
extern STATUS IFrame_HandleDecodeStatus(ULONG event, void *payload);
extern void IFrame_ClearFrame(FRAME *frame);
extern void IFrame_ClearAll(void);
extern BOOLEAN IFrame_ValidateSize(USHORT width, USHORT height);
extern BOOLEAN IFrame_ValidatePos(USHORT x, USHORT y);
extern void IFrame_ShowStillPlane(void);

#endif /* _IFRAME_H */

