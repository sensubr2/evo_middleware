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
*  Task/Module Name    :  Page handler header file
*  File Name           :  page.h
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   gibsonw  $$Date:   Mar 04 2005 11:39:06  $
*
******************************************************************************/

#ifndef _PAGE_H
#define _PAGE_H

/* functions in PAGE.C */
extern struct frame_t *GetCurrentFrame(void);
extern void SetCurrentFrame(struct frame_t *frame);
extern STATUS TriggerDisplayFrame(struct content_obj_t *content_obj);
extern STATUS TriggerNextFrame(void);
extern STATUS AbortPage(BOOLEAN bNotifyJavaScriptEventHandlers);
extern STATUS GoToNewPage(UBYTE *szNewPage, struct frame_t *targetFrame, UBYTE *szTarget, BOOLEAN bSave);
extern STATUS GoToNewPageNoRequest(UBYTE *szNewPage, struct frame_t *targetFrame, UBYTE *szTarget, BOOLEAN bSave, OBJ_TAG tag);
extern STATUS GoToHomePage(void);
extern STATUS SetHomePage(UBYTE *home_page);
extern STATUS GoToNextQueuedPageRequest(void);
extern BOOLEAN IsRenderingPage(void);
extern void ClearQueuedPageRequests(FRAME *frame);

#endif /* _PAGE_H */


