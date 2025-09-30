/*
	history.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_HISTORY_H_PRIVATE
#define SLIM_WWW_HISTORY_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_HISTORY_NOTIFY_ADD,
	SLIM_HISTORY_NOTIFY_BACKFORW,
	SLIM_HISTORY_NOTIFIES
};

/* class method */
#define BrowserHistory_CacheMode(cls)			((cls)->fCacheMode)
#define BrowserHistory_SetCacheMode(cls, mode)	((cls)->fCacheMode = (mode))

/* method */
#define TBrowserHistory_DoNotKeepCurrentEntry(self) ((self)->fFlag |= SLIM_BRHISTORY_DONOT_KEEP_CURRENTENTRY)
#define TBrowserHistory_KeepCurrentEntry(self) ((self)->fFlag &= ~SLIM_BRHISTORY_DONOT_KEEP_CURRENTENTRY)
#define TBrowserHistory_DoNotKeepPane(self,pane) TBrowserHistory_SetPaneNodeFlagByPane((self),(pane),SLIM_BROWSER_HISTORY_NODE_DONOTKEEP,slim_true)
#define TBrowserHistory_KeepPane(self,pane) TBrowserHistory_SetPaneNodeFlagByPane((self),(pane),SLIM_BROWSER_HISTORY_NODE_DONOTKEEP,slim_false)
#define TBrowserHistory_PaneNeedsToBeReplaced(self,pane) TBrowserHistory_SetPaneNodeFlagByPane((self),(pane), SLIM_BROWSER_HISTORY_NODE_TOBE_REPLACED,slim_true)

#define TBrowserHistory_DisableBackForw(self) ((self)->fFlag |= SLIM_BRHISTORY_DISABLE_BACKFORW)
#define TBrowserHistory_EnableBackForw(self) ((self)->fFlag &= ~SLIM_BRHISTORY_DISABLE_BACKFORW)
#define TBrowserHistory_CanBackForwByFlag(self) (((self)->fFlag & (SLIM_BRHISTORY_DISABLE_BACKFORW|SLIM_BRHISTORY_SERIALIZATION_MASK)) == 0)
#define TBrowserHistory_IsQuerying(self) ((self)->fFlag & SLIM_BRHISTORY_QUERYING)
#define TBrowserHistory_SetQuerying(self) ((self)->fFlag |= SLIM_BRHISTORY_QUERYING)
#define TBrowserHistory_ClearQuerying(self) ((self)->fFlag &= ~SLIM_BRHISTORY_QUERYING)
#define TBrowserHistory_IsRequesting(self) ((self)->fRequestingEntry != slim_pix_nil)
#define TBrowserHistory_AbortRequesting(self, pix) ((self)->fRequestingEntry == (pix) ? (self)->fRequestingEntry = slim_pix_nil : slim_pix_nil)
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
#define TBrowserHistory_SetSessionHistory(self) ((self)->fFlag |= SLIM_BRHISTORY_SESSIONHISTORY)
#define TBrowserHistory_ClearSessionHistory(self) ((self)->fFlag &= ~SLIM_BRHISTORY_SESSIONHISTORY)
#define TBrowserHistory_IsSessionHistory(self) ((self)->fFlag & SLIM_BRHISTORY_SESSIONHISTORY)
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#define TBrowserHistory_QueryBackForw(self, in_n, in_by) (TBrowserHistory_QueryBackForwX((self), (in_n), (in_by), slim_nil))
#define TBrowserHistory_CanBackForw(self, in_n)	(TBrowserHistory_BackForwPix((self), (in_n)) != slim_pix_nil)

#define TBrowserHistory_NextEntry(self, pix) TBrowserHistory_NextPrevEntry((self), (pix), slim_true)
#define TBrowserHistory_PrevEntry(self, pix) TBrowserHistory_NextPrevEntry((self), (pix), slim_false)

#define TBrowserHistory_LockItem(self, pix) TVarBag_LockItem(&(self)->fVarBag, (pix))
#define TBrowserHistory_UnlockItem(self, pix) TVarBag_UnlockItem(&(self)->fVarBag, (pix))
#define TBrowserHistory_LocateItem(self, pix) TVarBag_LocateItem(&(self)->fVarBag, (pix))
#define TBrowserHistory_UnlocateItem(self, pix) TVarBag_UnlocateItem(&(self)->fVarBag, (pix))

/* protected */

/* only for BrowserPane */

/* only for PageEditor */

/* only for Printer */

#define THistoryNodeBase_SetPane(node)			((node).fFlag |= SLIM_BROWSER_HISTORY_NODE_PANE)
#define THistoryNodeBase_SetContent(node)		((node).fFlag &= ~(SLIM_BROWSER_HISTORY_NODE_PANE|SLIM_BROWSER_HISTORY_NODE_FRAME_PARENT))
#define THistoryNodeBase_SetCurrent(node)		((node).fFlag |= SLIM_BROWSER_HISTORY_NODE_CURRENT)
#define THistoryNodeBase_SetHistory(node)		((node).fFlag &= ~SLIM_BROWSER_HISTORY_NODE_CURRENT)
#define THistoryNodeBase_SetFrameParent(node)	((node).fFlag |= SLIM_BROWSER_HISTORY_NODE_FRAME_PARENT)
#define THistoryNodeBase_ClrFrameParent(node)	((node).fFlag &= ~SLIM_BROWSER_HISTORY_NODE_FRAME_PARENT)
#define THistoryNodeBase_ValidatePW(node)		((node).fFlag |= SLIM_BROWSER_HISTORY_NODE_VALID_PASSWORD)
#define THistoryNodeBase_InvalidatePW(node)		((node).fFlag &= ~SLIM_BROWSER_HISTORY_NODE_VALID_PASSWORD)

#define THistoryNodeBase_IsPane(node)			((node).fFlag & SLIM_BROWSER_HISTORY_NODE_PANE)
#define THistoryNodeBase_IsContent(node)		(!THistoryNodeBase_IsPane(node))
#define THistoryNodeBase_IsCurrent(node)		((node).fFlag & SLIM_BROWSER_HISTORY_NODE_CURRENT)
#define THistoryNodeBase_IsHistory(node)		(!THistoryNodeBase_IsCurrent(node))
#define THistoryNodeBase_IsFrameParent(node)	((node).fFlag & SLIM_BROWSER_HISTORY_NODE_FRAME_PARENT)
#define THistoryNodeBase_IsPWValid(node)		((node).fFlag & SLIM_BROWSER_HISTORY_NODE_VALID_PASSWORD)


#ifdef SLIM_CONFIG_HISTORY_DEBUG
#endif

SLIM_END_C_LINKAGE

#endif
