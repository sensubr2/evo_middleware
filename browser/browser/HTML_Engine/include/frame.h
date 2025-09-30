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
*  Task/Module Name    :  HTML 3.2 Frame Handler header
*  File Name           :  frame.h
*  Author              :  Steve Taylor
*
*  Description         :  This module implements HTML 3.2 frames
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.24.1.1  $$Author:   sreenathr  $$Date:   Jun 22 2007 14:16:58  $
*
******************************************************************************/

#ifndef _FRAME_H
#define _FRAME_H

#define MAX_FRAME_SPLITS 6
#define MAX_FRAME_LEVELS 4

typedef enum { FD_ROWS, FD_COLS } FRAME_DIRECTION;

typedef struct
{
	USHORT x_start, y_start; /* coordinates for the frame */
	USHORT width, height;    
} FRAME_RECT;

typedef struct
{
	UBYTE frame_count;
	USHORT split_offset;
	USHORT split[MAX_FRAME_SPLITS];
	FRAME_DIRECTION fd;
	USHORT whole_dim;
	USHORT whole_dim_offset;
	UBYTE num_splits;
} FRAME_SPLIT;

typedef struct frame_t
{
    struct content_obj_t *content_obj; /* related content obj */
    struct frame_t *parent;
    struct frame_t *child;
	struct frame_t *prev;/* links to frame structure */
	struct frame_t *next;
    UBYTE level;
    FRAME_SPLIT splitlevels[MAX_FRAME_LEVELS];
	FRAME_RECT rect;
	UBYTE *szName;    /* Dynamically allocated name of the frame for use by 'target' */
	UBYTE *szSrc;     /* Dynamically allocated source of the frame */
	UBYTE *szBaseURI; /* Base URI of the frame to resolve relative URIs with */
    BOOLEAN bLoaded;
    BOOLEAN bMonitoringUpdates;    /* TRUE if we are monitoring updates for the content object */
    struct screen_tag_t *first_tag;   /* first and last objects in the frame */
    struct screen_tag_t *last_tag;
    struct image_tag_t *first_image;  /* first and last images in the frame */
    struct image_tag_t *last_image;   /* first and last images in the frame */
/*	UBYTE bg_colour;
	UBYTE text_colour;
	UBYTE link_colour;
	UBYTE alink_colour;
*/
	ULONG bg_colour;
	ULONG text_colour;
	ULONG link_colour;
	ULONG alink_colour;
    UBYTE background;    /* CQ#41575 Used to set/get the document.background, bHasIframeImage flag is replaced */

#ifdef STILLPLANE_SUPPORTED
	BOOLEAN bHasIframeImage;
#endif
#ifdef MARQUEE_SUPPORTED
	BOOLEAN bHasMarquee;
#endif
    BOOLEAN bHasJSTimeout;
    BOOLEAN bHasHTTPRefreshTimeout;
    JSObject *jsobjWindow;
    JSObject *jsobjLocation;
    JSObject *jsobjDocument;
    JSObject *jsobjFramesArray;
    JSObject *jsobjLinksArray;
    JSObject *jsobjImagesArray;
    struct javascript_captured_events_t *javascriptCapturedEvents;
} FRAME;

/* global variables */
extern FRAME *g_TopFrame;

/* functions in FRAME.C */
extern FRAME *AddFrame(struct content_obj_t *content_obj, FRAME *ParentFrame, UBYTE *name, UBYTE *src);
extern void FrameSet(FRAME *ParentFrame, FRAME_DIRECTION fd, UBYTE *split_list);
extern void EndFrameSet(FRAME *ParentFrame);
extern FRAME *FindFrame(UBYTE *name);
extern void UpdateFrameSource(FRAME *frame, UBYTE *src);
extern void ClearAllFrames(void);
/*extern void SetFrameColours(FRAME *frame, UBYTE bg_colour, UBYTE text_colour, UBYTE link_colour, UBYTE alink_colour);*/
/*extern void GetFrameColours(FRAME *frame, UBYTE *bg_colour, UBYTE *text_colour, UBYTE *link_colour, UBYTE *alink_colour);*/

extern void SetFrameColours(FRAME *frame, ULONG bg_colour, ULONG text_colour, ULONG link_colour, ULONG alink_colour);
extern void GetFrameColours(FRAME *frame, ULONG *bg_colour, ULONG *text_colour, ULONG *link_colour, ULONG *alink_colour);
extern void ResolveURL(FRAME *frame, UBYTE *szRelativeURL, UBYTE *szResolvedURL);
extern FRAME *GetTopFrame(void);

#endif /* _FRAME_H */


