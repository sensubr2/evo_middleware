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
*  Task/Module Name    :  Link handler header file
*  File Name           :  link.h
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
*  $Revision:   1.11  $$Author:   GIBSONW  $$Date:   19 Apr 2002 10:55:18  $
*
******************************************************************************/

#ifndef _LINK_H
#define _LINK_H

typedef struct link_elem_t
{
    struct link_elem_t *next;  /* pointer to next in linked list */
    TAG tagObj;
} LINK_ELEM;

typedef struct link_t
{
    UBYTE *szHref;      /* dynamically allocated string */
    UBYTE *szTarget;    /* dynamically allocated string */
    LINK_ELEM *element; /* pointer to start of linked list of elements */
    struct frame_t *frame;       /* pointer to the frame which contains the link */
    BOOLEAN bSelected;  /* used by the HTML tag attribute "selected" */
    UBYTE *szId;        /* dynamically allocated string */
    struct javascript_captured_events_t *javascriptCapturedEvents;
} LINK;

/* functions in LINK.C */
extern LINK *GetCurrentLink(void);
extern void AddLink(struct frame_t *frame, UBYTE *href, UBYTE *target, UBYTE *id, 
                    struct javascript_captured_events_t *javascriptCapturedEvents, BOOLEAN bSelected);
extern void ActivateCurrentLink(void);
extern void FreeCurrentLink(void);

/* functions in LINKELEM.C */
extern void ClearAllLinkElements(LINK_ELEM *le);
extern void AddLinkElement(TAG tag);
extern void DehighlightLinkElement(TAG tag);
extern void HighlightLinkElement(TAG tag);


#endif /* _LINK_H */
