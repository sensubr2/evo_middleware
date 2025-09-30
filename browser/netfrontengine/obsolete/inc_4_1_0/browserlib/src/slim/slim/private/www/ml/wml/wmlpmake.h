/*
	wmlpmake.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_PMAKER_H_PRIVATE
#define SLIM_WWW_WML_PMAKER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*
 * event linstener
 */


#define TWMLPageMaker_AddTransitListener(s, p, t) TWMLPageMaker_AddTransitListenerX((s), (p), (t), SLIM_PAGEEVENT_TYPEID_WML_ACTION)
/*
 * TWMLTimer
 */

#define TWMLPageMaker_TimerRemain(self) (SLIM_MAX(0, (self)->fSelectedCardInfo.fTimerExpire - slimGetTickCount()))

/*
 * TWMLOnPickInfo
 */

#define WMLOnPickInfo_ObjectSize(items) (sizeof(TWMLOnPickInfo) + ((items) -1) * sizeof(TWMLOnPickInfoItem))



/*
 * DoElement
 */
#define TWMLPageMaker_RemoveAllDoButtons(self) ( (self)->fBase.fPageEditor->fAWSInterface->fWMLDoButtonRemoveAllProc((self)->fBase.fPageEditor->fAWSPane ) )

/*
 * card
 */


/*
 * PageMaker
 */

#define SLIM_WMLMAKER_STYLE_COLOR_LINK SLIM_COLOR_BLUE
#define SLIM_WMLMAKER_STYLE_COLOR_VISITED SLIM_COLOR_CYAN

enum {
	SLIM_WMLMAKER_STYLE_LINK = 1,
	SLIM_WMLMAKER_STYLE_FOCUSED,
	SLIM_WMLMAKER_STYLE_VISITED
};

typedef slim_bool (*WMLPageMaker_StyleInitializeProc)(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init);


/* (1<<0) is reserved for SLIM_POLL_DONEBIT */
/* (1<<1) is reserved for SLIM_POLL_SIGBIT */
#define SLIM_WMLMAKER_READY_OUTLINETREE	(1<<2)
#define SLIM_WMLMAKER_READY_BOXTREE	(1<<3)
#define SLIM_WMLMAKER_READY_CARD	(1<<4)
#define SLIM_WMLMAKER_READY_IMAGE_INCLUDE	(1<<5)
#define SLIM_WMLMAKER_READY_IMAGE_SIZE	(1<<6)
#define SLIM_WMLMAKER_READY_EDITOR	(1<<7)
#define SLIM_WMLMAKER_NEED_RESTART	(1<<8)
#define SLIM_WMLMAKER_NEED_EXITCARD	(1<<9)
#define SLIM_WMLMAKER_ERROR_PARSER	(1<<10)
#define SLIM_WMLMAKER_ERROR_GENERIC	(1<<11)
#define SLIM_WMLMAKER_ERROR_ACCESS_DENIED	(1<<12)
#define SLIM_WMLMAKER_ERROR_NOMEM	(1<<13)
#define SLIM_WMLMAKER_ERROR_NOCARD	(1<<14)

#define SLIM_WMLMAKER_ERRORMASK \
(\
	SLIM_WMLMAKER_ERROR_GENERIC \
	| SLIM_WMLMAKER_ERROR_NOMEM \
	| SLIM_WMLMAKER_ERROR_ACCESS_DENIED \
)

enum {
	SLIM_WMLMAKER_MODE_PARSE,
	SLIM_WMLMAKER_MODE_PROCESS_HEADER,
	SLIM_WMLMAKER_MODE_SELECT_CARD,
	SLIM_WMLMAKER_MODE_ENTER_CARD,
	SLIM_WMLMAKER_MODE_INCLUDE_IMAGE,
	SLIM_WMLMAKER_MODE_WAIT_IMAGE,
	SLIM_WMLMAKER_MODE_RENDER,
	SLIM_WMLMAKER_MODE_START_TIMER,
	SLIM_WMLMAKER_MODE_CHECK_IMAGE,
	SLIM_WMLMAKER_MODE_DONE
};

	
#define TWMLPageMaker_OutlineTree(self) (&(self)->fBase.fPageOutline->fTree.fBase)
#define TWMLPageMaker_Outline(self) ((self)->fBase.fPageOutline)


#define TWMLPageMaker_Class(self) ((TWMLPageMakerClass *)((self)->fBase.fClass))

/*
 * TWMLPageMaker
 */

/* common */
#define TWMLPageMaker_SetNextMode(self, mode) ((self)->fMode = (mode))

#define TWMLPageMaker_FindAttribute(self, box, ID, oo, ol) TPageOutline_FindWMLAttributeByTKID(TPageMaker_PageOutline((self)), ((TOutlineItem_Element *)box)->fAttrPix, (ID), (oo), (ol))
#define TWMLPageMaker_FindAttribute2(self, pix, ID, oo, ol) TPageOutline_FindWMLElementAttributeByTKID(TPageMaker_PageOutline((self)), (pix), (ID), (oo), (ol))


/* event */

/* format */


#define TWMLPageMaker_ClearDoButton(self) ((self)->fBase.fPageEditor->fAWSInterface->fWMLDoButtonRemoveAllProc((self)->fBase.fPageEditor->fAWSPane))



/* input */
#define SLIM_WMLMAKER_FLAG_IGNORE_VALIDITY	(0x00000001)
#define SLIM_WMLMAKER_FLAG_INHIBIT_WARNING	(0x00000002)

/* transition */

/* variable */
#define TWMLPageMaker_SetPendVarSS(self, ns, nl, vs, vl) TWMLPageMaker_SetVarSS((self), (ns), (nl), (vs), (vl), slim_true)
#define TWMLPageMaker_SetPendVarTS(self, n, v) TWMLPageMaker_SetVarTS((self), (n), (v), slim_true)
#define TWMLPageMaker_SetCurVarSS(self, ns, nl, vs, vl) TWMLPageMaker_SetVarSS((self), (ns), (nl), (vs), (vl), slim_false)
#define TWMLPageMaker_SetCurVarTS(self, n, v) TWMLPageMaker_SetVarTS((self), (n), (v), slim_false)


/*
 * TTree extention (use PageOutline accessor)
 */

/* clib extention */


/*
 * TURLString extention
 */
#define TURLString_Fragment(self) TURLString_Part(self, SLIM_SPLITURL_FRAGMENT)

SLIM_END_C_LINKAGE
#endif


