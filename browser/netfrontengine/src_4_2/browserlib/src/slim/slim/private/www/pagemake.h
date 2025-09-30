/*
	pagemake.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PAGEMAKE_H_PRIVATE
#define SLIM_WWW_PAGEMAKE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*            */
/* page maker */
/*            */



#ifdef SLIM_CONFIG_DEBUG
#define SLIM_MAKER_SETDEBUGNAME(maker, box) TPageMaker_SetElementDebugName((maker), (box))
#else
#define SLIM_MAKER_SETDEBUGNAME(maker, box)
#endif

#define TPageMaker_Initialize(self) ((self)->fClass = slim_nil)
#define TPageMaker_Finalize(self) ((self)->fClass = slim_nil)


/* page maker tree */
#define TPageMaker_NetDoc(self) (((TPageMaker *)(self))->fNetDoc)
#define TPageMaker_PageOutline(self) (((TPageMaker *)(self))->fPageOutline)
#define TPageMaker_PageLayout(self) (((TPageMaker *)(self))->fPageLayout)
#define TPageMaker_PageEditor(self) (((TPageMaker *)(self))->fPageEditor)
#define TPageMaker_PageDepot(self) (&((TPageMaker *)(self))->fPane->fPageDepot)
#define TPageMaker_Pane(self) (((TPageMaker *)(self))->fPane)
#define TPageMaker_Browser(self) (((TPageMaker *)(self))->fPane->fClass->fBrowser)
#define TPageMaker_AWSIF(self) (((TPageMaker *)(self))->fAWSInterface)
#define TPageMaker_AWSPane(self) (((TPageMaker *)(self))->fAWSPane)

#define TPageMaker_TreeInitialize(self) (TPageOutline_TreeInitialize(TPageMaker_PageOutline((self))))
#define TPageMaker_TreeFinalize(self) (TPageOutline_TreeFinalize(TPageMaker_PageOutline((self))))
#define TPageMaker_MakeEmpty(self) (TPageOutline_MakeEmpty(TPageMaker_PageOutline((self))))
#define TPageMaker_Root(self) (TPageOutline_Root(TPageMaker_PageOutline((self))))
#define TPageMaker_SetRoot(self,pix) (TPageOutline_SetRoot(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_ParentItem(self,pix) (TPageOutline_ParentItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_FirstChild(self,pix) (TPageOutline_FirstChild(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_LastChild(self,pix) (TPageOutline_LastChild(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_NextItem(self,pix) (TPageOutline_NextItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_PrevItem(self,pix) (TPageOutline_PrevItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_NewItem(self,size) (TPageOutline_ZeroNewItem(TPageMaker_PageOutline((self)),(size)))
#define TPageMaker_ZeroNewItem(self,size) (TPageOutline_ZeroNewItem(TPageMaker_PageOutline((self)),(size)))
#define TPageMaker_RemoveItem(self,pix) (TPageOutline_RemoveItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_LockItem(self,pix) (TPageOutline_LockItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_UnlockItem(self,pix) (TPageOutline_UnlockItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_LocateItem(self,pix) (TPageOutline_LocateItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_UnlocateItem(self,pix) (TPageOutline_UnlocateItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_GetItem(self,pix,buf,sz) (TPageOutline_GetItem(TPageMaker_PageOutline((self)),(pix),(buf),(sz)))
#define TPageMaker_SetItem(self,pix,buf,sz) (TPageOutline_SetItem(TPageMaker_PageOutline((self)),(pix),(buf),(sz)))
#define TPageMaker_ChainChildAfter(self,pix1,pix2,pix3) (TPageOutline_ChainChildAfter(TPageMaker_PageOutline((self)),(pix1),(pix2),(pix3)))
#define TPageMaker_ChainChildBefore(self,parent,b,pix) (TPageOutline_ChainChildBefore(TPageMaker_PageOutline((self)),(parent),(b),(pix)))
#define TPageMaker_ChainChildLast(self,parent,pix) (TPageOutline_ChainChildLast(TPageMaker_PageOutline((self)),(parent),(pix)))
#define TPageMaker_ChainChildFirst(self,parent,pix) (TPageOutline_ChainChildFirst(TPageMaker_PageOutline((self)),(parent),(pix)))
#define TPageMaker_UnchainItem(self,pix) (TPageOutline_UnchainItem(TPageMaker_PageOutline((self)),(pix)))
#define TPageMaker_NodeCmp(self, pix1, dir1, pix2, dir2) (TPageOutline_NodeCmp(TPageMaker_PageOutline(self),(pix1),(dir1),(pix2),(dir2)))

/* page maker converts netdoc (page outline) to page layout */

enum {
	SLIM_PAGEMAKER_HTML_CSS,
	SLIM_PAGEMAKER_META,
	SLIM_PAGEMAKER_WML,
	SLIM_PAGEMAKER_SMIL,
	SLIM_PAGEMAKER_TYPES
};

#define SLIM_PMAKER_MAX_STAY_TIME 100

#define TPageMaker_IsValidURI(self,pix,item,uri) ((self)->fClass->fIsValidURI ? (*(self)->fClass->fIsValidURI)((self),(pix),(item),(uri)) : slim_true)
#define TPageMaker_BrowserPref(self) (&TPageMaker_Browser(self)->fPref)

#define SLIM_REPAGEMAKE_FLAG_INITPANEPREF	0x00000001
#define SLIM_REPAGEMAKE_FLAG_RESTARTCSS		0x00000002
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
#define SLIM_REPAGEMAKE_FLAG_CHANGEDCSS		0x00000004
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

/*
 * Protected Member
 */


/*
 * AnonymousPageMaker
 */
#define TAnonymousPageMaker_SetUserData(self,data) ((self)->fUserData = (data))
#define TAnonymousPageMaker_GetUserData(self) ((self)->fUserData)

/*
 * HTMLPageMaker
 */
#ifdef SLIM_CONFIG_USE_CANVAS
#define THTMLPageMaker_PrepareCANVAS(self, in_pix, in_box) THTMLPageMaker_PrepareCANVASX((self), (in_pix), (in_box), slim_false)
#endif /* SLIM_CONFIG_USE_CANVAS */

SLIM_END_C_LINKAGE

#endif
