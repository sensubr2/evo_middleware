/*
	depot.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_DEPOT_H_PRIVATE
#define SLIM_WWW_DEPOT_H_PRIVATE

/* #include <slim/private/codec/codec.h> */
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_LOOM
#include <slim/private/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/private/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */
#endif /* end SLIM_CONFIG_DOM */

SLIM_BEGIN_C_LINKAGE

/* start/tidy method */
#define SLIM_DEPOT_NORMAL	0
#define SLIM_DEPOT_RENOVATE	1

/*            */
/* depot tree */
/*            */

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TDepotTree_Initialize(self) (TPtrTree_Initialize(self))
#define TDepotTree_Finalize(self) (TPtrTree_Finalize(self))
#define TDepotTree_MakeEmpty(self) (TPtrTree_MakeEmpty(self))
#define TDepotTree_Root(self) (TPtrTree_Root(self))
#define TDepotTree_SetRoot(self,pix) (TPtrTree_SetRoot(self,(pix)))
#define TDepotTree_ParentItem(self,pix) (TPtrTree_Parent(self,(pix)))
#define TDepotTree_FirstChild(self,pix) (TPtrTree_FirstChild(self,(pix)))
#define TDepotTree_LastChild(self,pix) (TPtrTree_LastChild(self,(pix)))
#define TDepotTree_NextItem(self,pix) (TPtrTree_Next(self,(pix)))
#define TDepotTree_PrevItem(self,pix) (TPtrTree_Prev(self,(pix)))
#define TDepotTree_NewItem(self,size) (TPtrTree_ZeroNewItem(self,(size)))
#define TDepotTree_ZeroNewItem(self,size) (TPtrTree_ZeroNewItem(self,(size)))
#define TDepotTree_RemoveItem(self,pix) (TPtrTree_Remove(self,(pix)))
#define TDepotTree_LockItem(self,pix) (TPtrTree_LockItem(self,(pix)))
#define TDepotTree_UnlockItem(self,pix) (TPtrTree_UnlockItem(self,(pix)))
#define TDepotTree_LocateItem(self,pix) (TPtrTree_LocateItem(self,(pix)))
#define TDepotTree_UnlocateItem(self,pix) (TPtrTree_UnlocateItem(self,(pix)))
#define TDepotTree_ChainChildFirst(self,parent,pix) (TPtrTree_ChainChildFirst(self,(parent),(pix)))
#define TDepotTree_ChainChildLast(self,parent,pix) (TPtrTree_ChainChildLast(self,(parent),(pix)))
#define TDepotTree_ChainChildAfter(self,parent,after,pix) (TPtrTree_ChainChildAfter(self,(parent),(after),(pix)))
#define TDepotTree_ChainChildBefore(self,parent,before,pix) (TPtrTree_ChainChildBefore(self,(parent),(before),(pix)))
#define TDepotTree_UnchainItem(self,pix) (TPtrTree_Unchain(self,(pix)))
#define TDepotTree_GetItem(self,pix,buf,sz) (TPtrTree_GetItem(self,(pix),(buf),(sz)))
#define TDepotTree_SetItem(self,pix,buf,sz) (TPtrTree_SetItem(self,(pix),(buf),(sz)))
#define TDepotTree_SetItem(self,pix,buf,sz) (TPtrTree_SetItem(self,(pix),(buf),(sz)))
#define TDepotTree_NodeCmp(self, pix1, dir1, pix2, dir2) (TPtrTree_NodeCmp(self,(pix1),(dir1),(pix2),(dir2)))
#define TDepotTree_ForeachN(self,pix,proc,arg,opix) (TPtrTree_ForeachN((self),(pix),(proc),(arg),(opix)))
#define TDepotTree_Foreach1(self,pix,proc,arg,opix) (TPtrTree_Foreach1((self),(pix),(proc),(arg),(opix)))
#define TDepotTree_Foreach2(self,pix,proc,arg,opix) (TPtrTree_Foreach2((self),(pix),(proc),(arg),(opix)))
#define TDepotTree_ForeachA(self,pix,proc,arg,opix) (TPtrTree_ForeachA((self),(pix),(proc),(arg),(opix)))
#define TDepotTreeItem_Next(self) (TTreeItem_Next(self)) /* same */
#define TDepotTree_BeginVisit(self, pix, visit) (TPtrTree_BeginVisit((self),(pix),(visit)))
#define TDepotTree_VisitFirstChild(self, visit) (TPtrTree_VisitFirstChild((self), (visit)))
#define TDepotTree_VisitLastChild(self, visit) (TPtrTree_VisitLastChild((self), (visit)))
#define TDepotTree_VisitNext(self, visit) (TPtrTree_VisitNext((self), (visit)))
#define TDepotTree_VisitPrev(self, visit) (TPtrTree_VisitPrev((self), (visit)))
#define TDepotTreeVisit_CurrentPix(visit) (TPtrTreeVisit_CurrentPix((visit)))
#define TDepotTree_EndVisit(self, visit) (TPtrTree_EndVisit((self),(visit)))
#define TDepotTree_DebugOutStatistics(self, boolean) (TPtrTree_DebugOutStatistics((self), (boolean)))
#define TDepotTreeTraverse_Initialize(trav, pix, dir) (TPtrTreeTraverse_Initialize((trav), (pix), (dir)))
#define TDepotTreeTraverse_Next(trav, tree, pix, dir) (TPtrTreeTraverse_Next((trav), (tree), (pix), (dir)))
#define TDepotTreeTraverse_Prev(trav, tree, pix, dir) (TPtrTreeTraverse_Prev((trav), (tree), (pix), (dir)))
#define TDepotTreeTraverse_Visited(trav, pix, dir) (TPtrTreeTraverse_Visited((trav), (pix), (dir)))
#else
#define TDepotTree_Initialize(self) (TTree_Initialize(self))
#define TDepotTree_Finalize(self) (TTree_Finalize(self))
#define TDepotTree_MakeEmpty(self) (TTree_MakeEmpty(self))
#define TDepotTree_Root(self) (TTree_Root(self))
#define TDepotTree_SetRoot(self,pix) (TTree_SetRoot(self,(pix)))
#define TDepotTree_ParentItem(self,pix) (TTree_Parent(self,(pix)))
#define TDepotTree_FirstChild(self,pix) (TTree_FirstChild(self,(pix)))
#define TDepotTree_LastChild(self,pix) (TTree_LastChild(self,(pix)))
#define TDepotTree_NextItem(self,pix) (TTree_Next(self,(pix)))
#define TDepotTree_PrevItem(self,pix) (TTree_Prev(self,(pix)))
#define TDepotTree_NewItem(self,size) (TTree_ZeroNewItem(self,(size)))
#define TDepotTree_ZeroNewItem(self,size) (TTree_ZeroNewItem(self,(size)))
#define TDepotTree_RemoveItem(self,pix) (TTree_Remove(self,(pix)))
#define TDepotTree_LockItem(self,pix) (TTree_LockItem(self,(pix)))
#define TDepotTree_UnlockItem(self,pix) (TTree_UnlockItem(self,(pix)))
#define TDepotTree_LocateItem(self,pix) (TTree_LocateItem(self,(pix)))
#define TDepotTree_UnlocateItem(self,pix) (TTree_UnlocateItem(self,(pix)))
#define TDepotTree_ChainChildFirst(self,parent,pix) (TTree_ChainChildFirst(self,(parent),(pix)))
#define TDepotTree_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(self,(parent),(pix)))
#define TDepotTree_ChainChildAfter(self,parent,after,pix) (TTree_ChainChildAfter(self,(parent),(after),(pix)))
#define TDepotTree_ChainChildBefore(self,parent,before,pix) (TTree_ChainChildBefore(self,(parent),(before),(pix)))
#define TDepotTree_UnchainItem(self,pix) (TTree_Unchain(self,(pix)))
#define TDepotTree_GetItem(self,pix,buf,sz) (TTree_GetItem(self,(pix),(buf),(sz)))
#define TDepotTree_SetItem(self,pix,buf,sz) (TTree_SetItem(self,(pix),(buf),(sz)))
#define TDepotTree_SetItem(self,pix,buf,sz) (TTree_SetItem(self,(pix),(buf),(sz)))
#define TDepotTree_NodeCmp(self, pix1, dir1, pix2, dir2) (TTree_NodeCmp(self,(pix1),(dir1),(pix2),(dir2)))
#define TDepotTree_ForeachN(self,pix,proc,arg,opix) (TTree_ForeachN((self),(pix),(proc),(arg),(opix)))
#define TDepotTree_Foreach1(self,pix,proc,arg,opix) (TTree_Foreach1((self),(pix),(proc),(arg),(opix)))
#define TDepotTree_Foreach2(self,pix,proc,arg,opix) (TTree_Foreach2((self),(pix),(proc),(arg),(opix)))
#define TDepotTree_ForeachA(self,pix,proc,arg,opix) (TTree_ForeachA((self),(pix),(proc),(arg),(opix)))
#define TDepotTreeItem_Next(self) (TTreeItem_Next(self))
#define TDepotTree_BeginVisit(self, pix, visit) (TTree_BeginVisit((self),(pix),(visit)))
#define TDepotTree_VisitFirstChild(self, visit) (TTree_VisitFirstChild((self), (visit)))
#define TDepotTree_VisitLastChild(self, visit) (TTree_VisitLastChild((self), (visit)))
#define TDepotTree_VisitNext(self, visit) (TTree_VisitNext((self), (visit)))
#define TDepotTree_VisitPrev(self, visit) (TTree_VisitPrev((self), (visit)))
#define TDepotTreeVisit_CurrentPix(visit) (TTreeVisit_CurrentPix((visit)))
#define TDepotTree_EndVisit(self, visit) (TTree_EndVisit((self),(visit)))
#define TDepotTree_DebugOutStatistics(self, boolean) (TTree_DebugOutStatistics((self), (boolean)))
#define TDepotTreeTraverse_Initialize(trav, pix, dir) (TTreeTraverse_Initialize((trav), (pix), (dir)))
#define TDepotTreeTraverse_Next(trav, tree, pix, dir) (TTreeTraverse_Next((trav), (tree), (pix), (dir)))
#define TDepotTreeTraverse_Prev(trav, tree, pix, dir) (TTreeTraverse_Prev((trav), (tree), (pix), (dir)))
#define TDepotTreeTraverse_Visited(trav, pix, dir) (TTreeTraverse_Visited((trav), (pix), (dir)))
#endif


#define TPageDepot_TreeInitialize(self) (TDepotTree_Initialize(&(self)->fTree))
#define TPageDepot_TreeFinalize(self) (TDepotTree_Finalize(&(self)->fTree))
#define TPageDepot_MakeEmpty(self) (TDepotTree_MakeEmpty(&(self)->fTree))
#define TPageDepot_Root(self) (TDepotTree_Root(&(self)->fTree))
#define TPageDepot_SetRoot(self,pix) (TDepotTree_SetRoot(&(self)->fTree,(pix)))
#define TPageDepot_ParentItem(self,pix) (TDepotTree_ParentItem(&(self)->fTree,(pix)))
#define TPageDepot_FirstChild(self,pix) (TDepotTree_FirstChild(&(self)->fTree,(pix)))
#define TPageDepot_LastChild(self,pix) (TDepotTree_LastChild(&(self)->fTree,(pix)))
#define TPageDepot_NextItem(self,pix) (TDepotTree_NextItem(&(self)->fTree,(pix)))
#define TPageDepot_PrevItem(self,pix) (TDepotTree_PrevItem(&(self)->fTree,(pix)))
#define TPageDepot_NewItem(self,size) (TDepotTree_ZeroNewItem(&(self)->fTree,(size)))
#define TPageDepot_ZeroNewItem(self,size) (TDepotTree_ZeroNewItem(&(self)->fTree,(size)))
#define TPageDepot_RemoveItem(self,pix) (TDepotTree_RemoveItem(&(self)->fTree,(pix)))
#define TPageDepot_LockItem(self,pix) (TDepotTree_LockItem(&(self)->fTree,(pix)))
#define TPageDepot_UnlockItem(self,pix) (TDepotTree_UnlockItem(&(self)->fTree,(pix)))
#define TPageDepot_LocateItem(self,pix) (TDepotTree_LocateItem(&(self)->fTree,(pix)))
#define TPageDepot_UnlocateItem(self,pix) (TDepotTree_UnlocateItem(&(self)->fTree,(pix)))
#define TPageDepot_ChainChildFirst(self,parent,pix) (TDepotTree_ChainChildFirst(&(self)->fTree,(parent),(pix)))
#define TPageDepot_ChainChildLast(self,parent,pix) (TDepotTree_ChainChildLast(&(self)->fTree,(parent),(pix)))
#define TPageDepot_ChainChildAfter(self,parent,after,pix) (TDepotTree_ChainChildAfter(&(self)->fTree,(parent),(after),(pix)))
#define TPageDepot_ChainChildBefore(self,parent,before,pix) (TDepotTree_ChainChildBefore(&(self)->fTree,(parent),(before),(pix)))
#define TPageDepot_UnchainItem(self,pix) (TDepotTree_UnchainItem(&(self)->fTree,(pix)))
#define TPageDepot_GetItem(self,pix,buf,sz) (TDepotTree_GetItem(&(self)->fTree,(pix),(buf),(sz)))
#define TPageDepot_SetItem(self,pix,buf,sz) (TDepotTree_SetItem(&(self)->fTree,(pix),(buf),(sz)))
#define TPageDepot_SetItem(self,pix,buf,sz) (TDepotTree_SetItem(&(self)->fTree,(pix),(buf),(sz)))
#define TPageDepot_NodeCmp(self, pix1, dir1, pix2, dir2) (TDepotTree_NodeCmp(&(self)->fTree,(pix1),(dir1),(pix2),(dir2)))
#define TPageDepotItem_NextItem(self) (TDepotTreeItem_Next(self))


/*                */
/* page inclusion */
/*                */

enum {
	SLIM_PAGEINCL_E_INVAL		= -2,	/* bad url etc. */
	SLIM_PAGEINCL_E_ERROR		= -1,	/* fatal error */
	SLIM_PAGEINCL_E_FOUND,
	SLIM_PAGEINCL_E_NEW
};	/* return value of TPageDepot_RequestInclusion */

#define TPageInclusion_SetVirusLevel(self, lv) (\
	((self)->fVirusFlag &= ~SLIM_PAGEINCL_MASK_VIRUSLEVEL),\
	((self)->fVirusFlag |= (lv) & SLIM_PAGEINCL_MASK_VIRUSLEVEL))
#define TPageInclusion_VirusLevel(self) ((self)->fVirusFlag & SLIM_PAGEINCL_MASK_VIRUSLEVEL)

#define TPageInclusion_HasNoPageSave(self) ((self)->fInclFlag & SLIM_PAGEINCL_FLAG_NOPAGESAVE)
#define TPageInclusion_SetNoPageSave(self) ((self)->fInclFlag |= SLIM_PAGEINCL_FLAG_NOPAGESAVE)
#define TPageInclusion_HasNoTotalSize(self) ((self)->fInclFlag & SLIM_PAGEINCL_FLAG_NOTOTALSIZE)
#define TPageInclusion_SetNoTotalSize(self) ((self)->fInclFlag |= SLIM_PAGEINCL_FLAG_NOTOTALSIZE)

#define TPageInclusion_IsWaitForReply(self) ((self)->fInclFlag & (SLIM_PAGEINCL_FLAG_WAIT_OPEN|SLIM_PAGEINCL_FLAG_WAIT_SHARE))
#define TPageInclusion_ClearWaitForReply(self) ((self)->fInclFlag &= ~(SLIM_PAGEINCL_FLAG_WAIT_OPEN|SLIM_PAGEINCL_FLAG_WAIT_SHARE))

/* Image */
enum {
	SLIM_IMAGEINC_DORMANT,
	SLIM_IMAGEINC_NEEDOPEN,
	SLIM_IMAGEINC_NEEDCONTENTTYPE,
	SLIM_IMAGEINC_NEEDSIZE,
	SLIM_IMAGEINC_NEEDDECODE,
	SLIM_IMAGEINC_PROGRESS,
	SLIM_IMAGEINC_STATES
};

#define SLIM_IMAGEINCL_MAX_DECODED_IMAGE 2 /* >= 2 */

/* NPStream */
enum {
	SLIM_NPSTREAMINC_NEWSTREAM,
	SLIM_NPSTREAMINC_OPENTMPFILE,
	SLIM_NPSTREAMINC_WRITE,
	SLIM_NPSTREAMINC_STREAMASFILE,
	SLIM_NPSTREAMINC_DESTROYSTREAM,
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
	SLIM_NPSTREAMINC_DESTROYNEWSTREAM,
#endif
	SLIM_NPSTREAMINC_WAIT_FREE,
	SLIM_NPSTREAMINC_FREE,
	SLIM_NPSTREAMINC_END,
	SLIM_NPSTREAMINCS
};

/*
 * PageImage
 */

#define TPageDepot_NewPageImage(self, info)			(TPageDepot_NewPageImageX((self), (info), SLIM_FLAG_NONE))
#define TPageDepot_NewPageImageNoShare(self, info)	(TPageDepot_NewPageImageX((self), (info), SLIM_DEPOT_REQIMG_NO_SHARE))
#define TPageDepot_NewPageImageNoCDATA(self, info)	(TPageDepot_NewPageImageX((self), (info), SLIM_DEPOT_REQIMG_NO_CDATA))

/*
 * PageEvent
 */

enum {
	SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE = 1,
	SLIM_PAGEEVENT_PHASE_AT_TARGET = 2,
	SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE = 3
};

#define TPageDepot_NewEventWait(self) ((TPageEventWait)slim_handle_zeroalloc(sizeof (iTPageEventWait)))
#define TPageDepot_DeleteEventWait(self, in_wait_event) (slim_handle_free((slim_handle)(in_wait_event)))
#define TPageDepot_WaitEvent(self, in_wait_event) (slim_handle_peek_int((slim_handle)(in_wait_event), SLIM_OFFSETOF(iTPageEventWait, fResult)))
#define TPageDepot_EventReturnValue(self, in_wait_event) (slim_handle_peek_int((slim_handle)(in_wait_event), SLIM_OFFSETOF(iTPageEventWait, fReturnValue)))

/*
 * PageStyle
 */

#define TPageDepot_CheckReqStyleSheet(self, style)		(TPageDepot_CheckNextStateIsReady((self), (style), SLIM_PAGESTYLE_STATE_WAIT_REQUEST))
#define TPageDepot_CheckImportStyleSheet(self, style)	(TPageDepot_CheckNextStateIsReady((self), (style), SLIM_PAGESTYLE_STATE_WAIT_IMPORT))
#define TPageDepot_CheckApplyStyleSheet(self, style)	(TPageDepot_CheckNextStateIsReady((self), (style), SLIM_PAGESTYLE_STATE_WAIT_APPLY))

#define TPageStyle_Source(style)		((style)->fStyleFlag & SLIM_PAGESTYLE_SRCMASK)
#define TPageStyle_HasProcessed(style)	((style)->fStyleFlag & SLIM_PAGESTYLE_FLAG_PROCESSED)
#define TPageStyle_IsSelected(style)	((style)->fStyleFlag & SLIM_PAGESTYLE_FLAG_SELECTED)
#define TPageStyle_IsAlternate(style)	((style)->fStyleFlag & SLIM_PAGESTYLE_FLAG_ALTERNATE)
#define TPageStyle_IsInBody(style)		((style)->fStyleFlag & SLIM_PAGESTYLE_FLAG_INBODY)
#define TPageStyle_HasMutated(style)	((style)->fStyleFlag & SLIM_PAGESTYLE_FLAG_MUTATED)

/*
 * PageDepot
 */
#define TPageDepot_SetFlag(self,flag) ((self)->fFlag |= (flag))
#define TPageDepot_ClearFlag(self,flag) ((self)->fFlag &= ~(flag))
#define TPageDepot_CheckFlag(self,flag) ((self)->fFlag & (flag))

#define TPageDepot_SetQueryStartScript(self) ((self)->fDepotFlag2 |= SLIM_DEPOT_FLAG2_QUERY_START_SCRIPT)
#define TPageDepot_CheckQueryStartScript(self) ((self)->fDepotFlag2 & SLIM_DEPOT_FLAG2_QUERY_START_SCRIPT)
#define TPageDepot_SetPermitScript(self) ((self)->fDepotFlag2 |= SLIM_DEPOT_FLAG2_PERMIT_SCRIPT)
#define TPageDepot_CheckPermitScript(self) ((self)->fDepotFlag2 & SLIM_DEPOT_FLAG2_PERMIT_SCRIPT)
#define TPageDepot_SetInhibitScript(self) ((self)->fDepotFlag2 |= SLIM_DEPOT_FLAG2_INHIBIT_SCRIPT)
#define TPageDepot_CheckInhibitScript(self) ((self)->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_SCRIPT)
#define TPageDepot_IsWaitForReplyStartScript(self) \
	(((self)->fDepotFlag2 & (SLIM_DEPOT_FLAG2_QUERY_START_SCRIPT|SLIM_DEPOT_FLAG2_PERMIT_SCRIPT| \
							 SLIM_DEPOT_FLAG2_INHIBIT_SCRIPT)) == SLIM_DEPOT_FLAG2_QUERY_START_SCRIPT)

#define TPageDepot_Pane(self)				((self)->fPane)
#define TPageDepot_BrowserPref(self)		(&(self)->fPane->fClass->fBrowser->fPref)
#define TPageDepot_BrowserWindow(self)		((self)->fPane->fBrowserWindow)
#define TPageDepot_WindowFlag(self)			((self)->fPane->fBrowserWindow->fWindowFlag)

#define PageDepot_SetElementStylePreference(cls,pref) ((cls)->fElementStylePref = (pref))

#define SLIM_NOTIFYIMG_ENTIRE				0x00000001
#define SLIM_NOTIFYIMG_1ST_FRAME_DECODED	0x00000002
enum {
	SLIM_DEPOT_FOCUSTRGRCT_BOX = 0,
	SLIM_DEPOT_FOCUSTRGRCT_OUTLINE,
	SLIM_DEPOT_FOCUSTRGRCT_INVAL,
	SLIM_DEPOT_FOCUSTRGRCTs
};
enum {
	SLIM_PAGEIMAGEENTRY_GET_PAGEIMAGE,
	SLIM_PAGEIMAGEENTRY_GET_EDITORIMAGE,
	SLIM_PAGEIMAGEENTRY_GET_EDITORELEMENT,
	SLIM_PAGEIMAGEENTRY_GET_EVENTTARGET
};
#define TPageDepot_FocusTargetOutlineRect(self,pix,target,r) TPageDepot_FocusTargetRectX((self),(pix),(target),(r),SLIM_DEPOT_FOCUSTRGRCT_OUTLINE)
#define TPageDepot_FocusTargetBoxRect(self,pix,target,r) TPageDepot_FocusTargetRectX((self),(pix),(target),(r),SLIM_DEPOT_FOCUSTRGRCT_BOX)
#define TPageDepot_FocusTargetInvalRect(self,pix,target,r) TPageDepot_FocusTargetRectX((self),(pix),(target),(r),SLIM_DEPOT_FOCUSTRGRCT_INVAL)
#define TPageDepot_FocusTargetPixOutlineRect(self,pix,r) TPageDepot_FocusTargetPixRectX((self),(pix),(r),SLIM_DEPOT_FOCUSTRGRCT_OUTLINE)
#define TPageDepot_FocusTargetPixBoxRect(self,pix,r) TPageDepot_FocusTargetPixRectX((self),(pix),(r),SLIM_DEPOT_FOCUSTRGRCT_BOX)
#define TPageDepot_FocusTargetPixInvalRect(self,pix,r) TPageDepot_FocusTargetPixRectX((self),(pix),(r),SLIM_DEPOT_FOCUSTRGRCT_INVAL)
#define TPageDepot_ImageEntryPageImagePix(self,pix) TPageDepot_ImageEntryGetX((self),(pix),SLIM_PAGEIMAGEENTRY_GET_PAGEIMAGE)
#define TPageDepot_ImageEntryEditorImagePix(self,pix) TPageDepot_ImageEntryGetX((self),(pix),SLIM_PAGEIMAGEENTRY_GET_EDITORIMAGE)
#define TPageDepot_ImageEntryEditorElementPix(self,pix) TPageDepot_ImageEntryGetX((self),(pix),SLIM_PAGEIMAGEENTRY_GET_EDITORELEMENT)
#define TPageDepot_ImageEntryEventTargetPix(self,pix) TPageDepot_ImageEntryGetX((self),(pix),SLIM_PAGEIMAGEENTRY_GET_EVENTTARGET)
enum {
	SLIM_FINDFOCUSTARGET_BY_PAGEIMAGE,
	SLIM_FINDFOCUSTARGET_BY_PAGEEMBED,
	SLIM_FINDFOCUSTARGET_BY_OUTLINE,
	SLIM_FINDFOCUSTARGET_BY_NPINST
};
#define TPageDepot_FindFocusTargetByPageImage(self,in_pix) (TPageDepot_FindFocusTargetX((self),(in_pix),SLIM_FINDFOCUSTARGET_BY_PAGEIMAGE))
#define TPageDepot_FindFocusTargetByPageEmbed(self,in_pix) (TPageDepot_FindFocusTargetX((self),(in_pix),SLIM_FINDFOCUSTARGET_BY_PAGEEMBED))
#define TPageDepot_FindFocusTargetByOutline(self,in_pix) (TPageDepot_FindFocusTargetX((self),(in_pix),SLIM_FINDFOCUSTARGET_BY_OUTLINE))
#define TPageDepot_FindFocusTargetByNPInstance(self,in_pix) (TPageDepot_FindFocusTargetX((self),(in_pix),SLIM_FINDFOCUSTARGET_BY_NPINST))

#define TPageDepot_FindNamedMapSS(self, in_s, in_len) (TPageDepot_FindEachNamedMapSS((self), (in_s), (in_len), slim_pix_nil))
#define TPageDepot_FindNamedMapFS(self, in_fs) (TPageDepot_FindEachNamedMapFS((self), (in_fs), slim_pix_nil))


#define TPageDepot_SetCSSStyle(self, init, pix) TPageDepot_SetCSSStyleX((self), (init), (pix), -1)
#define TPageDepot_IsInvalidCSSStyle(self, pix)	((pix) == slim_pix_nil || (pix) == (self)->fCSSParser.fDict.fDummyEntry)

#define TPageDepot_AWSIF(self) ((self)->fPane->fBrowserWindow->fAWSInterface)
#define TPageDepot_NetDoc(self) (TBrowserPane_NetDoc((self)->fPane))
#define TPageDepot_PageOutline(self) (&TPageDepot_NetDoc(self)->fPageOutline)
#define TPageDepot_PageEditor(self) (TBrowserPane_PageEditor((self)->fPane))
#define TPageDepot_Browser(self) ((self)->fPane->fClass->fBrowser)
#define TPageDepot_DebugOutStatistics(self, boolean) (TDepotTree_DebugOutStatistics(&(self)->fTree, (boolean)))

#define SLIM_DEPOT_REQIMG_NO_CDATA		0x00000001
#define	SLIM_DEPOT_REQIMG_NO_SHARE		0x00000002
#define SLIM_DEPOT_REQIMG_BACKGROUND	0x00000010
#define SLIM_DEPOT_REQIMG_MARKER		0x00000020
#define SLIM_DEPOT_REQIMG_ALWAYS		0x00000030
#define SLIM_DEPOT_REQIMG_NEVER			0x00000040
#define SLIM_DEPOT_REQIMG_PREF_MASK		0x00000070

#ifdef SLIM_CONFIG_USE_WEBGL
#define TPageDepot_RequestImage(self, in_base, in_url, in_url_len) TPageDepot_RequestImageX((self), (in_base), (in_url), (in_url_len), SLIM_FLAG_NONE,slim_nil)
#else
#define TPageDepot_RequestImage(self, in_base, in_url, in_url_len) TPageDepot_RequestImageX((self), (in_base), (in_url), (in_url_len), SLIM_FLAG_NONE)
#endif
#define TPageDepot_RequestExternalCSS(self, url, incl_pix) TPageDepot_RequestExternalTextContent((self), (url), SLIM_MIME_TEXT_CSS, (incl_pix))
#define TPageDepot_RequestExternalScript(self, url, incl_pix) TPageDepot_RequestExternalTextContent((self), (url), SLIM_MIME_TEXT_JAVASCRIPT, (incl_pix))


#define TPageDepot_ImageSize(self, in_pix, out_width, out_height) (TPageDepot_ImageSizeX((self),(in_pix),(slim_pix_nil),(out_width),(out_height),slim_false))
#define TPageDepot_TidyImageInclusion(self,pix,incl,method) TPageDepot_TidyImageInclusionX((self),(pix),(incl),slim_false,(method))
#define TPageDepot_TidyImageInclForReload(self,pix,incl) TPageDepot_TidyImageInclusionX((self),(pix),(incl),slim_true,SLIM_DEPOT_NORMAL)

typedef slim_int (*PageInclusionList_ForeachProc)(slim_pix in_pix, TPageInclusion *in_inclusion, slim_opaque in_arg);




#define SLIM_INPUT_FLAG_VALUE	0x00000001
#define SLIM_INPUT_FLAG_DEFAULT	0x00000002
#define SLIM_INPUT_FLAG_UPDATE	0x00000004
#define SLIM_INPUT_FLAG_ACCESS_FILE	0x00000008 /* Caution! */
#define SLIM_INPUT_FLAG_LABEL	0x00000010

#define TPageDepot_SetInputValue(self, in_page_input, in_value) (TPageDepot_SetInputValueX(self, in_page_input, in_value, SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_UPDATE))
#define TPageDepot_GetInputValue(self, in_page_input, out_value) (TPageDepot_GetInputValueX(self, in_page_input, out_value, slim_false))
#define TPageDepot_SetInputDefaultValue(self, in_page_input, in_value) (TPageDepot_SetInputValueX(self, in_page_input, in_value, SLIM_INPUT_FLAG_VALUE|SLIM_INPUT_FLAG_DEFAULT|SLIM_INPUT_FLAG_UPDATE))
#define TPageDepot_SetInputOnlyDefaultValue(self, in_page_input, in_value) (TPageDepot_SetInputValueX(self, in_page_input, in_value, SLIM_INPUT_FLAG_DEFAULT))
#define TPageDepot_GetInputDefaultValue(self, in_page_input, out_value) (TPageDepot_GetInputValueX(self, in_page_input, out_value, slim_true))
#define TPageDepot_TidyPageForm(self, in_page_form) TPageDepot_TidyPageFormControls((self), (in_page_form))

#define SLIM_OUTPUT_FLAG_VALUE		0x00000001
#define SLIM_OUTPUT_FLAG_DEFAULT	0x00000002
#define SLIM_OUTPUT_FLAG_UPDATED	0x00000004

#define TPageDepot_NextOption(self,opt) TPageDepot_RelativeNthOption((self),(opt),1)
#define TPageDepot_PrevOption(self,opt) TPageDepot_RelativeNthOption((self),(opt),-1)
#define TPageDepot_RelativeNthOption(self,opt,nth) TPageDepot_NthOptionX((self),slim_pix_nil,(opt),(nth))
#define TPageDepot_NthOption(self,sel,nth) TPageDepot_NthOptionX((self),(sel),slim_pix_nil,(nth))

#define TPageDepot_FindInclusion(self,type,url) (TPageDepot_FindInclusionX((self),(type),(url),slim_false))
#define TPageDepot_FindInclusionForRequest(self,type,url) (TPageDepot_FindInclusionX((self),(type),(url),slim_true))
#define TPageDepot_ChangeInclusionType(self,incl,type) ((incl) ? TPageDepot_ChangeInclusionTypeX((self),slim_pix_nil,(incl),(type)) : slim_false)
#define TPageDepot_ChangeInclusionTypePix(self,pix,type) ((pix) ? TPageDepot_ChangeInclusionTypeX((self),(pix),slim_nil,(type)) : slim_false)
enum {
	SLIM_DEPOT_REQINCL_SHARE_INCL = 0,
	SLIM_DEPOT_REQINCL_SHARE_CONT,
	SLIM_DEPOT_REQINCL_NEW
};
#define TPageDepot_DelAllPixmapOutsideRegion(self,rect) (TPageDepot_DelAllPixmapOutsideRegionX((self),(rect),slim_false))

#define TPageDepot_ClearReqInclContext(self) (TPageDepot_SetReqInclContext((self),slim_nil))
#define TPageDepot_ReqInclContext(self) (&(self)->fInvokerInfo)

#define TPageDepot_DefaultPageFont(self) ((self)->fDefaultPageFont)
#define TPageDepot_SetDefaultPageFont(self,font) ((self)->fDefaultPageFont = (font))
#define TPageDepot_DefaultAWSFont(self) ((self)->fDefaultAWSFont)
#define TPageDepot_SetDefaultAWSFont(self,aws_font) ((self)->fDefaultAWSFont = (aws_font))

#define PageDepotScriptEngine_Initialize(in_class, in_plugin)	((*(in_class)->fInitialize)((in_class),(in_plugin)))
#define PageDepotScriptEngine_SetNavigatorAttr(in_class, in_attr, in_value) ((*(in_class)->fSetNavigatorAttr)((in_class),(in_attr),(in_value)))
#define PageDepotScriptEngine_NotifyFinalize(in_class)				((*(in_class)->fNotifyFinalize)(in_class))
#define PageDepotScriptEngine_Finalize(in_class)				((*(in_class)->fFinalize)(in_class))
#define PageDepotScriptEngine_NotifyDeletePane(in_class,pane,change_content)	((*(in_class)->fNotifyDeletePane)((in_class),(pane),(change_content)))
#define PageDepotScriptEngine_QueryDeleteNode(in_class,netdoc,pix,remove) ((*(in_class)->fQueryDeleteNode)((in_class),(netdoc),(pix),(remove)))
#define PageDepotScriptEngine_NotifyMutation(in_class,netdoc,ntfy_type,pix,pix2,pix3) ((*(in_class)->fNotifyMutation)((in_class),(netdoc),(ntfy_type),(pix),(pix2),(pix3)))
#define PageDepotScriptEngine_PreProgress(in_class) ((*(in_class)->fPreProgress)(in_class))
#define PageDepotScriptEngine_PostProgress(in_class) ((*(in_class)->fPostProgress)(in_class))
#define TPageDepotScriptEngine_NewContext(se,page,parser,pane)	((*(se)->fClass->fNewContext)((se),(page),(parser),(pane)))
#define TPageDepotScriptEngine_StartThread(se,script,len,info)	((*(se)->fClass->fStartThread)((se),(script),(len),(info)))
#define TPageDepotScriptEngine_ParseUserScript(se,script,len,info,thread)	((*(se)->fClass->fParseUserScript)((se),(script),(len),(info),(thread)))
#define TPageDepotScriptEngine_Progress(se,pagemake)			((*(se)->fClass->fProgress)((se),(pagemake)))
#define TPageDepotScriptEngine_ThreadProgress(se,thread)			((*(se)->fClass->fThreadProgress)((se),(thread)))
#define TPageDepotScriptEngine_StopThread(se,thread)			((*(se)->fClass->fStopThread)((se),(thread)))
#define TPageDepotScriptEngine_DeleteContext(se)				((*(se)->fClass->fDeleteContext)(se))
#define TPageDepotScriptEngine_NewEventObj(se,event)	((*(se)->fClass->fNewEventObj)((se),(event)))
#define TPageDepotScriptEngine_DeleteEventObj(se,obj)	((*(se)->fClass->fDeleteEventObj)((se),(obj)))
#define TPageDepotScriptEngine_StartEventThread(se,str,len,info,func,script)	((*(se)->fClass->fStartEventThread)((se),(str),(len),(info),(func),(script)))
#define TPageDepotScriptEngine_StopEventThread(se,thread,event)	((*(se)->fClass->fStopEventThread)((se),(thread),(event)))
#define TPageDepotScriptEngine_IsThreadRunning(se,thread)	((*(se)->fClass->fIsThreadRunning)((se),(thread)))
#define TPageDepotScriptEngine_DeleteFuncObj(se,obj)	((*(se)->fClass->fDeleteFuncObj)((se),(obj)))
#define TPageDepotScriptEngine_Abort(se)	((*(se)->fClass->fAbort)(se))
#ifdef SLIM_CONFIG_USE_GEOLOCATION
#define TPageDepotScriptEngine_NotifyGeolocationPosition(in_class,info,pane,type,data) ((*(in_class)->fNotifyGeolocationPosition)((in_class),(info),(pane),(type),(data)))
#endif /* SLIM_CONFIG_USE_GEOLOCATION */

SLIM_END_C_LINKAGE

#endif
