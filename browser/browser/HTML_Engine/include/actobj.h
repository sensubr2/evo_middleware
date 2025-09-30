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
*  Task/Module Name    :  Active object handler header file
*  File Name           :  actobj.h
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
*  $Revision:   1.19  $$Author:   gibsonw  $$Date:   Sep 18 2002 15:19:44  $
*
******************************************************************************/

#ifndef _ACTOBJ_H
#define _ACTOBJ_H

typedef struct actobj_methods
{
    void (*Highlight)(void *widget); /* polymorphic functions */
    void (*Dehighlight)(void *widget);
    void (*Delete)(void *widget);
    STATUS (*EventHandler)(void *widget, ULONG event, ULONG eventMask, void *payload);
} ACTOBJ_METHODS;

typedef struct actobj_t
{
    struct actobj_t *next;  /* linked list elements */
    struct actobj_t *prev;
    void *widget;
    const ACTOBJ_METHODS *methods;
    BOOLEAN bIsLink;
    UBYTE flags;
    struct frame_t *frame;
	TAG tag;
    JSObject *jsObject;
} ACTOBJ;

/* Bit mask flags for active object */
#define AOFLAG_DISABLED                         (0x01)
#define AOFLAG_CALL_BROWSER_EVENT_HANDLER_FIRST (0x02)
#define AOFLAG_OBJECT_BLURRED                   (0x04)

#define FLAGSET(flags,mask) (((flags) & (mask)) ? TRUE : FALSE)

extern ACTOBJ *GetCurrentActobj(void);
extern ACTOBJ *GetActiveObj(void);
extern ACTOBJ *GetFirstActiveObj(void);
extern ACTOBJ *AddActobj(TAG tag, void *widget, const ACTOBJ_METHODS *methods, UBYTE flags, 
                         BOOLEAN bIsLink, BOOLEAN bSelected);
extern struct frame_t *GetActiveFrame(void);
extern void SetActobj(void *widget);
extern void ClearActobj(void *widget);
extern void HighlightInitialActobj(UBYTE *target);
extern void ClearAllActobjs(struct frame_t *frame);
extern STATUS ActobjEvent(ULONG event, ULONG eventMask, void *payload);
extern STATUS ActobjDefaultHandler(void *widget, ULONG event, ULONG eventMask, void *payload);

extern void HighlightOSDObject(TAG tag);
extern void DehighlightOSDObject(TAG tag);

/* Called by JS to blur/focus anchor links */
extern STATUS FocusActObj(void *widget);
extern STATUS BlurActObj(void *widget);

#endif /* _ACTOBJ_H */

