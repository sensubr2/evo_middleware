/*
	editor.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_EDITOR_H_PRIVATE
#define SLIM_WWW_EDITOR_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*             */
/* editor tree */
/*             */


/* editor tree */
#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TPageEditor_TreeInitialize(self) (TPtrTree_Initialize(&(self)->fTree.fBase))
#define TPageEditor_TreeFinalize(self) (TPtrTree_Finalize(&(self)->fTree.fBase))
#define TPageEditor_MakeEmpty(self) (TPtrTree_MakeEmpty(&(self)->fTree.fBase))
#define TPageEditor_Root(self) (TPtrTree_Root(&(self)->fTree.fBase))
#define TPageEditor_SetRoot(self,pix) (TPtrTree_SetRoot(&(self)->fTree.fBase,(pix)))
#define TPageEditor_ParentItem(self,pix) (TPtrTree_Parent(&(self)->fTree.fBase,(pix)))
#define TPageEditor_FirstChild(self,pix) (TPtrTree_FirstChild(&(self)->fTree.fBase,(pix)))
#define TPageEditor_LastChild(self,pix) (TPtrTree_LastChild(&(self)->fTree.fBase,(pix)))
#define TPageEditor_NextItem(self,pix) (TPtrTree_Next(&(self)->fTree.fBase,(pix)))
#define TPageEditor_PrevItem(self,pix) (TPtrTree_Prev(&(self)->fTree.fBase,(pix)))
#define TPageEditor_NewItem(self,size) (TPtrTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageEditor_ZeroNewItem(self,size) (TPtrTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageEditor_RemoveItem(self,pix) {TPageEditor_DebugRemoveItem(self,pix); TPtrTree_Remove(&(self)->fTree.fBase,(pix));}
#define TPageEditor_LockItem(self,pix) (TPtrTree_LockItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_UnlockItem(self,pix) (TPtrTree_UnlockItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_LocateItem(self,pix) (TPtrTree_LocateItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_UnlocateItem(self,pix) (TPtrTree_UnlocateItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_UnchainItem(self,pix) (TPtrTree_Unchain(&(self)->fTree.fBase,(pix)))
#define TPageEditor_ChainChildFirst(self,parent,pix) (TPtrTree_ChainChildFirst(&(self)->fTree.fBase,(parent),(pix)))
#define TPageEditor_ChainChildLast(self,parent,pix) (TPtrTree_ChainChildLast(&(self)->fTree.fBase,(parent),(pix)))
#define TPageEditor_ChainChildAfter(self,parent,after,pix) (TPtrTree_ChainChildAfter(&(self)->fTree.fBase,(parent),(after),(pix)))
#define TPageEditor_ChainChildBefore(self,parent,before,pix) (TPtrTree_ChainChildBefore(&(self)->fTree.fBase,(parent),(before),(pix)))
#define TPageEditor_Unchain(self,pix) (TPtrTree_Unchain((self),(pix)))
#define TPageEditor_DebugOutStatistics(self,boolean) (TPtrTree_DebugOutStatistics(&(self)->fTree.fBase,(boolean)))
#define TPageEditor_Foreach1(s, p, c, a, o) (TPtrTree_Foreach1(&((s)->fTree.fBase),(p),(c),(a),(o)))
#define TPageEditor_NodeCmp(self, pix1, dir1, pix2, dir2) (TPtrTree_NodeCmp(&(self)->fTree.fBase,(pix1),(dir1),(pix2),(dir2)))


#define TPageEditorTraverse_Initialize(trav,pix,dir) (TPtrTreeTraverse_Initialize((trav),(pix),(dir)))
#define TPageEditorTraverse_Next(trav,tree,pix,dir) (TPtrTreeTraverse_Next((trav),(tree),(pix),(dir)))
#define TPageEditorTraverse_Prev(trav,tree,pix,dir) (TPtrTreeTraverse_Prev((trav),(tree),(pix),(dir)))
#define TPageEditorTraverse_Visited(trav,pix,dir) (TPtrTreeTraverse_Visited((trav),(pix),(dir)))
#define TPageEditorTraverse_SkipDescendants(trav) (TPtrTreeTraverse_SkipDescendants((trav)))
#define TPageEditorTraverse_SkipSiblings(trav,pix) (TPtrTreeTraverse_SkipSiblings((trav),(pix)))

#else
#define TPageEditor_TreeInitialize(self) (TTree_Initialize(&(self)->fTree.fBase))
#define TPageEditor_TreeFinalize(self) (TTree_Finalize(&(self)->fTree.fBase))
#define TPageEditor_MakeEmpty(self) (TTree_MakeEmpty(&(self)->fTree.fBase))
#define TPageEditor_Root(self) (TTree_Root(&(self)->fTree.fBase))
#define TPageEditor_SetRoot(self,pix) (TTree_SetRoot(&(self)->fTree.fBase,(pix)))
#define TPageEditor_ParentItem(self,pix) (TTree_Parent(&(self)->fTree.fBase,(pix)))
#define TPageEditor_FirstChild(self,pix) (TTree_FirstChild(&(self)->fTree.fBase,(pix)))
#define TPageEditor_LastChild(self,pix) (TTree_LastChild(&(self)->fTree.fBase,(pix)))
#define TPageEditor_NextItem(self,pix) (TTree_Next(&(self)->fTree.fBase,(pix)))
#define TPageEditor_PrevItem(self,pix) (TTree_Prev(&(self)->fTree.fBase,(pix)))
#define TPageEditor_NewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageEditor_ZeroNewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageEditor_RemoveItem(self,pix) {TPageEditor_DebugRemoveItem(self,pix); TTree_Remove(&(self)->fTree.fBase,(pix));}
#define TPageEditor_LockItem(self,pix) (TTree_LockItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_LocateItem(self,pix) (TTree_LocateItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_UnlocateItem(self,pix) (TTree_UnlocateItem(&(self)->fTree.fBase,(pix)))
#define TPageEditor_UnchainItem(self,pix) (TTree_Unchain(&(self)->fTree.fBase,(pix)))
#define TPageEditor_ChainChildFirst(self,parent,pix) (TTree_ChainChildFirst(&(self)->fTree.fBase,(parent),(pix)))
#define TPageEditor_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(&(self)->fTree.fBase,(parent),(pix)))
#define TPageEditor_ChainChildAfter(self,parent,after,pix) (TTree_ChainChildAfter(&(self)->fTree.fBase,(parent),(after),(pix)))
#define TPageEditor_ChainChildBefore(self,parent,before,pix) (TTree_ChainChildBefore(&(self)->fTree.fBase,(parent),(before),(pix)))
#define TPageEditor_Unchain(self,pix) (TTree_Unchain((self),(pix)))
#define TPageEditor_DebugOutStatistics(self,boolean) (TTree_DebugOutStatistics(&(self)->fTree.fBase,(boolean)))
#define TPageEditor_Foreach1(s, p, c, a, o) (TTree_Foreach1(&((s)->fTree.fBase),(p),(c),(a),(o)))
#define TPageEditor_NodeCmp(self, pix1, dir1, pix2, dir2) (TTree_NodeCmp(&(self)->fTree.fBase,(pix1),(dir1),(pix2),(dir2)))

/* Ugh!: You must modify "tree" to "self" */
#define TPageEditorTraverse_Initialize(trav,pix,dir) (TTreeTraverse_Initialize((trav),(pix),(dir)))
#define TPageEditorTraverse_Next(trav,tree,pix,dir) (TTreeTraverse_Next((trav),(tree),(pix),(dir)))
#define TPageEditorTraverse_Prev(trav,tree,pix,dir) (TTreeTraverse_Prev((trav),(tree),(pix),(dir)))
#define TPageEditorTraverse_Visited(trav,pix,dir) (TTreeTraverse_Visited((trav),(pix),(dir)))
#define TPageEditorTraverse_SkipDescendants(trav) (TTreeTraverse_SkipDescendants((trav)))
#define TPageEditorTraverse_SkipSiblings(trav,pix) (TTreeTraverse_SkipSiblings((trav),(pix)))


#endif /* SLIM_CONFIG_POINTER_MEMNODE */

#define SLIM_EDITOR_DEFAULT_TAB_WIDTH	1

#define TEditorItem_ParentItem(self) (TTreeItem_Parent(self))
#define TEditorItem_FirstChild(self) (TTreeItem_FirstChild(self))
#define TEditorItem_NextItem(self) (TTreeItem_Next(self))

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TEditorStyleExVarBag_Initialize(varbag)			TPtrVarBag_Initialize(varbag)
#define TEditorStyleExVarBag_Finalize(varbag)			TPtrVarBag_Finalize(varbag)
#define TEditorStyleExVarBag_NewItem(varbag, size)		TPtrVarBag_NewItem(varbag, size)
#define TEditorStyleExVarBag_Remove(varbag, pix)		TPtrVarBag_Remove(varbag, pix)
#define TEditorStyleExVarBag_LockItem(varbag, pix)		TPtrVarBag_LockItem(varbag, pix)
#define TEditorStyleExVarBag_UnlockItem(varbag, pix)	TPtrVarBag_UnlockItem(varbag, pix)
#define TEditorStyleExVarBag_LocateItem(varbag, pix)	TPtrVarBag_LocateItem(varbag, pix)
#define TEditorStyleExVarBag_UnlocateItem(varbag, pix)	TPtrVarBag_UnlocateItem(varbag, pix)
#define TEditorStyleExVarBag_DebugOutStatistics(varbag, flag)	TPtrVarBag_DebugOutStatistics(varbag, flag)
#else
#define TEditorStyleExVarBag_Initialize(varbag)			TVarBag_Initialize(varbag)
#define TEditorStyleExVarBag_Finalize(varbag)			TVarBag_Finalize(varbag)
#define TEditorStyleExVarBag_NewItem(varbag, size)		TVarBag_NewItem(varbag, size)
#define TEditorStyleExVarBag_Remove(varbag, pix)		TVarBag_Remove(varbag, pix)
#define TEditorStyleExVarBag_LockItem(varbag, pix)		TVarBag_LockItem(varbag, pix)
#define TEditorStyleExVarBag_UnlockItem(varbag, pix)	TVarBag_UnlockItem(varbag, pix)
#define TEditorStyleExVarBag_LocateItem(varbag, pix)	TVarBag_LocateItem(varbag, pix)
#define TEditorStyleExVarBag_UnlocateItem(varbag, pix)	TVarBag_UnlocateItem(varbag, pix)
#define TEditorStyleExVarBag_DebugOutStatistics(varbag, flag)	TVarBag_DebugOutStatistics(varbag, flag)
#endif

/* editor caret pos */
#define TEditorElementPos_Initialize(pos) ((pos)->fPix = slim_pix_nil)
#define TEditorElementPos_Equal(p1, p2) (((p1)->fPix == (p2)->fPix) && ((p1)->fOffset == (p2)->fOffset) && ((p1)->fDir == (p2)->fDir))
#define TEditorElementPos_IsValid(p) ((p)->fPix != slim_pix_nil)
#define TEditorCaretPos_Initialize(pos) ((pos)->fPix = slim_pix_nil)
#define TEditorCaretPos_IsValid(p) ((p)->fPix != slim_pix_nil)
#define TEditorCaretPos_Equal(p1, p2) (((p1)->fPix == (p2)->fPix) && ((p1)->fOffset == (p2)->fOffset))

/*                */
/* text selection */
/*                */
#define TEditorSelection_IsNone(self) ((self)->fHead.fPix == slim_pix_nil)
#define TEditorSelection_IsEmpty(self) (TEditorSelection_IsNone(self) || \
	(TEditorElementPos_Equal(&(self)->fHead, &(self)->fTail)))
#define TEditorSelection_MakeNone(self) ((self)->fHead.fPix = slim_pix_nil, (self)->fTail.fPix = slim_pix_nil)
#define TEditorSelection_Equals(a, b)										\
	(TEditorSelection_IsNone(a) && TEditorSelection_IsNone(b)				\
	|| TEditorElementPos_Equal(&(a)->fHead, &(b)->fHead) && TEditorElementPos_Equal(&(a)->fTail, &(b)->fTail))
#define TEditorSelection_Head(self, pos) (*(pos) = (self)->fHead)
#define TEditorSelection_Tail(self, pos) (*(pos) = (self)->fTail)

/*             */
/* page editor */
/*             */


#define TPageEditor_Browser(self)		((self)->fPane->fClass->fBrowser)
#define TPageEditor_WindowFlag(self)	((self)->fPane->fBrowserWindow->fWindowFlag)
#define TPageEditor_TableLayout(self)	(TBrowserPane_TableLayout((self)->fPane))

#define TPageEditor_ElementRoot(self) ((self)->fElementRoot)
#define TPageEditor_HTMLQuirksMode(self) (((self)->fEditorFlag & SLIM_EDITOR_HTMLQUIRKSMODE) != 0)
#define TPageEditor_FullStandardsMode(self) (((self)->fEditorFlag & SLIM_EDITOR_FULLSTANDARDSMODE) != 0)

#define TPageEditor_OverflowHScrollBarHeight(self)	((self)->fPageLayout->fOverflowHScrollBarHeight)
#define TPageEditor_OverflowVScrollBarWidth(self)	((self)->fPageLayout->fOverflowVScrollBarWidth)

#ifdef CORE_BUG_PIERIS_214395
#define TEditorBeforeThis_Initialize(self) {(self)->fBoxPix = (self)->fElementPix = (self)->fPartialBlockPix = slim_pix_nil;(self)->fIsBefore = slim_false;}
#else /* CORE_BUG_PIERIS_214395 */
#define TEditorBeforeThis_Initialize(self) {(self)->fBoxPix = (self)->fElementPix = (self)->fPartialBlockPix = slim_pix_nil;}
#endif /* CORE_BUG_PIERIS_214395 */

/* style ex */
extern SLIM_ROM TEditorStyle_BlockEx cSlim_Editor_DefBlockStyleEx;
extern SLIM_ROM TEditorStyle_BlockDisplayEx cSlim_Editor_DefBlockDisplayStyleEx;
extern SLIM_ROM TEditorStyle_InlineEx cSlim_Editor_DefInlineStyleEx;
extern SLIM_ROM TEditorStyle_InlineDisplayEx cSlim_Editor_DefInlineDisplayStyleEx;
extern SLIM_ROM TEditorStyle_TCellEx cSlim_Editor_DefTCellStyleEx;
extern SLIM_ROM TEditorStyle_TCellDisplayEx cSlim_Editor_DefTCellDisplayStyleEx;

#define TPageEditor_CopyBlockStyleEx(self, in_pix, out_style) \
	(TEditorStyle_BlockEx*)TPageEditor_CopyStyleExX((self), (in_pix), &(out_style)->fBase, SLIM_EDITOR_STYLE_EX_BLOCK)
#define TPageEditor_CopyBlockDisplayStyleEx(self, in_pix, out_style) \
	(TEditorStyle_BlockDisplayEx*)TPageEditor_CopyStyleExX((self), (in_pix), &(out_style)->fBase, SLIM_EDITOR_STYLE_EX_BLOCK_DISPLAY)
#define TPageEditor_CopyInlineStyleEx(self, in_pix, out_style) \
	(TEditorStyle_InlineEx*)TPageEditor_CopyStyleExX((self), (in_pix), &(out_style)->fBase, SLIM_EDITOR_STYLE_EX_INLINE)
#define TPageEditor_CopyInlineDisplayStyleEx(self, in_pix, out_style) \
	(TEditorStyle_InlineDisplayEx*)TPageEditor_CopyStyleExX((self), (in_pix), &(out_style)->fBase, SLIM_EDITOR_STYLE_EX_INLINE_DISPLAY)
#define TPageEditor_CopyTCellStyleEx(self, in_pix, out_style) \
	(TEditorStyle_InlineEx*)TPageEditor_CopyStyleExX((self), (in_pix), &(out_style)->fBase, SLIM_EDITOR_STYLE_EX_TCELL)
#define TPageEditor_CopyTCellDisplayStyleEx(self, in_pix, out_style) \
	(TEditorStyle_InlineDisplayEx*)TPageEditor_CopyStyleExX((self), (in_pix), &(out_style)->fBase, SLIM_EDITOR_STYLE_EX_TCELL_DISPLAY)

#define TPageEditor_UpdateBlockStyleEx(self, inout_pix, in_style) \
	TPageEditor_UpdateStyleExX((self), (inout_pix), &(in_style)->fBase)
#define TPageEditor_UpdateBlockDisplayStyleEx(self, inout_pix, in_style) \
	TPageEditor_UpdateStyleExX((self), (inout_pix), &(in_style)->fBase)
#define TPageEditor_UpdateInlineStyleEx(self, inout_pix, in_style) \
	TPageEditor_UpdateStyleExX((self), (inout_pix), &(in_style)->fBase)
#define TPageEditor_UpdateInlineDisplayStyleEx(self, inout_pix, in_style) \
	TPageEditor_UpdateStyleExX((self), (inout_pix), &(in_style)->fBase)
#define TPageEditor_UpdateTCellStyleEx(self, inout_pix, in_style) \
	TPageEditor_UpdateStyleExX((self), (inout_pix), &(in_style)->fBase)
#define TPageEditor_UpdateTCellDisplayStyleEx(self, inout_pix, in_style) \
	TPageEditor_UpdateStyleExX((self), (inout_pix), &(in_style)->fBase)

#ifndef SLIM_CONFIG_MEMORY_DEBUG
#define TPageEditor_UnlocateBlockStyleEx(self, pix)			((void)0)
#define TPageEditor_UnlocateInlineStyleEx(self, pix)		((void)0)
#define TPageEditor_UnlocateBlockDisplayStyleEx(self, pix)	((void)0)
#define TPageEditor_UnlocateInlineDisplayStyleEx(self, pix)	((void)0)
#define TPageEditor_UnlocateTCellStyleEx(self, pix)			((void)0)
#define TPageEditor_UnlocateTCellDisplayStyleEx(self, pix)	((void)0)
#endif /* SLIM_CONFIG_MEMORY_DEBUG */

#define TPageEditor_PageOutline(self) ((self)->fNetDoc ? (&(self)->fNetDoc->fPageOutline) : (TPageOutline *)slim_nil)
#define TPageEditor_AWSIF(self) ((self)->fAWSInterface)
#define TPageEditor_AWSPane(self) ((self)->fAWSPane)
#define TPageEditor_AWSEmbedIF(self) ((self)->fPane->fBrowserWindow->fAWSEmbedInterface)
#define TPageEditor_PageLayout(self) ((self)->fPageLayout)
#define TPageEditor_PageDepot(self) ((self)->fPageDepot)
#define TPageEditor_NSPlugin(self) ((self)->fClass->fNSPlugin)
#define TPageEditor_ElementStyleClass(self) (&TPageEditor_PageDepot(self)->fElementStyleClass)
#define TPageEditor_SetNetDoc(self, netdoc) ((self)->fNetDoc = (netdoc))
#define TPageEditor_BrowserPref(self) (TBrowserPane_BrowserPref((self)->fPane))

#define TPageEditor_AncestorParagraph(self, pix) (TPageEditor_FindAncestor((self), (pix), SLIM_EDITOR_TYPEID_PARAGRAPH))
#define TPageEditor_AncestorBlock(self, pix) (TPageEditor_FindAncestor((self), (pix), SLIM_EDITOR_TYPEID_BLOCK))
#define TPageEditor_AncestorFloatBase(self, pix) (TPageEditor_FindAncestor((self), (pix), SLIM_EDITOR_TYPEID_FLOATBASE))

#define PageEditor_ComputeMargin0(self, out_val) PageEditor_ComputeEdge0(self, out_val, SLIM_STYLE_NAME_MARGIN_TOP)
#define PageEditor_ComputePadding0(self, out_val) PageEditor_ComputeEdge0(self, out_val, SLIM_STYLE_NAME_PADDING_TOP)
#define PageEditor_ComputeMargin(self, out_val, in_width) PageEditor_ComputeEdge(self, out_val, in_width, SLIM_STYLE_NAME_MARGIN_TOP)
#define PageEditor_ComputePadding(self, out_val, in_width) PageEditor_ComputeEdge(self, out_val, in_width, SLIM_STYLE_NAME_PADDING_TOP)
#define TPageEditor_LockContentString(self, off) (TContentString_Lock(&(self)->fContentString, (off)))
#define TPageEditor_UnlockContentString(self) (TContentString_Unlock(&(self)->fContentString))
#define TPageEditor_LocateContentString(self, off) (TContentString_Locate(&(self)->fContentString, (off)))
#define TPageEditor_UnlocateContentString(self) (TContentString_Unlocate(&(self)->fContentString))
#define TPageEditor_ContentString(self) (TContentString_String(&(self)->fContentString))
#define TPageEditor_ContentStringCharSet(self) (TContentString_CharSet(&(self)->fContentString))
#define TPageEditor_ContentStringLen(self) (TContentString_Len(&(self)->fContentString))
#define TPageEditor_ContentStringLangSet(self) (cSlim_Token_CHSET[TPageOutline_ContentStringCharSet(self)].fLangSet)
#define TPageEditor_SetContentStringCharSet(self, in_charset) (TContentString_SetCharSet(&(self)->fContentString, (in_charset)))
#define TPageEditor_SetContentStringLen(self, in_len) (TContentString_SetLen(&(self)->fContentString, (in_len)))
#define TPageEditor_ComputeCurrentStyle(self, in_element_pix) TPageEditor_ComputeCurrentStyleX((self), (in_element_pix), (slim_false))
#define TPageEditor_ComputeCurrentStyleTable(self, in_element_pix) TPageEditor_ComputeCurrentStyleX((self), (in_element_pix), (slim_true))

typedef TTreeTraverse TScrollTreeTraverse;
#define TScrollTreeTraverse_Initialize(trav)	(TTreeTraverse_Initialize((trav), slim_pix_nil, SLIM_DOWN))

extern SLIM_ROM TPageEventType cSlim_PageEventType[];


#define SLIM_EDITOR_COLEMRARG_HAS_IMAGE		0x00000001
#define SLIM_EDITOR_COLEMRARG_HAS_CANVAS	0x00000002
#define SLIM_EDITOR_COLEMRARG_HAS_INPUT		0x00000004
#define SLIM_EDITOR_COLEMRARG_HAS_IFRAME	0x00000008
#define SLIM_EDITOR_COLEMRARG_HAS_EMBED		0x00000010
#define SLIM_EDITOR_COLEMRARG_IS_FIXEDPOS	0x00000020
#define SLIM_EDITOR_COLEMRARG_FOR_FOCUS		0x00000040
#define SLIM_EDITOR_COLEMRARG_FOR_INVAL		0x00000080
#define SLIM_EDITOR_COLEMRARG_FOR_EXTEND	0x00000100


#define SLIM_EDITOR_COLEMRARG_FOR_MASK (SLIM_EDITOR_COLEMRARG_FOR_FOCUS|SLIM_EDITOR_COLEMRARG_FOR_INVAL)

struct TCollectElementRectArg_ {
	slim_int fFlag;
	slim_int fFirstLineLeft;
	slim_int fTopBaseline;
	TRect fRect;
	TRegion fRegion;
};
typedef struct TCollectElementRectArg_ TCollectElementRectArg;

#define TCollectElementRectArg_SetRegion(self, region)	((self)->fRegion = (region))

#define SLIM_EDITOR_TRANSCOORD_INFIXED			0x00000001
#define SLIM_EDITOR_TRANSCOORD_INMARQUEE		0x00000002


#ifdef SLIM_CONFIG_DEBUG
#else
#define TPageEditor_DebugRemoveItem(self,pix) ((void)0);
#endif

#define TPageEditor_IsSelectImageMode(self) (self->fEditorFlag & SLIM_EDITOR_FLAG_MODE_IMAGESELECT)


#define TPageEditor_PageElementInfoByXY(self, in_x, in_y, out_info) \
	TPageEditor_PageElementInfo(self, slim_pix_nil, in_x, in_y, out_info)
#define TPageEditor_PageElementInfoByEventTarget(self, in_event_target, out_info) \
	TPageEditor_PageElementInfo(self, in_event_target, 0, 0, out_info)

#define TPageEditor_EnterControlEdit(self, in_editor_element_pix, in_click) \
	TPageEditor_EnterControlEditX(self, in_editor_element_pix, slim_nil, in_click)

#define SLIM_EDITOR_COMPSTYLE_MAKE_BLINK 0x00000001

/* word wrap */
struct TWordWrapState_ {
	/* mode */
	slim_bool fMeasuring;
	/* info of the document */
	slim_char *fContent;
	slim_char *fEditorContent;
	slim_int fCharSet;
	/* info of the nearest ancestor block (the paragraph where the line resides) */
	slim_pix fFloatBasePix;
	slim_pix fParagraphPix;
	slim_int fLeftEdge;
	slim_int fWidth;
	slim_int fAvailLeftEdge;
	slim_int fAvailWidth;
	slim_int fY;
	slim_int fFloatBaseX, fFloatBaseY;
	slim_int fParaX;
	slim_int fParaY;
	slim_int fParaWidth;
	slim_bool fAutoWidth; /* SLIM_EDITOR_BLOCK_AUTOWIDTH */
	slim_int fLineMinV, fLineMaxV;
	slim_int fDirection;
	/* info of the current node */
	slim_pix fCurPix;
	TEditorItem *fItem;
	slim_bool fIsTextHead;
	/* info of current style */
	slim_int fWordSpacing;
	slim_int fStyleWordSpacing;
	slim_int fLetterSpacing;
	slim_bool fNoWrap;
	slim_bool fPreFormat;
	slim_pix fPageFont;
	TPageFont *fLockedPageFont;
	slim_int fClear;
	slim_int fVariantFlag;
	slim_pix fCurEditorItem_Text;	/* cache validator for fPageFont, fLockedPageFont, fWordSpacing,
									   fStyleWordSpacing, fLetterSpacing, */
	slim_int fCurEditorItem_TextHeight;
	slim_int fTextBreakedOff; /* for measure. offset from the head of TEditorItem_Text on OutlineContentString. */
	slim_pix fCurEditorItem_Inline;
	/* state of determining wrapping point */
	slim_pix fPrevBreakablePix;
	slim_int fPrevBreakableTextOff; /* offset from the head of TEditorItem_Text on OutlineContentString. */
	slim_int fPrevBreakableAt;
	slim_int fPrevBreakableType;
	slim_int fInitialX;
	slim_int fX;			/* x of the previous breakable point */
							/* (offset from the left edge of the current line) */
	slim_int fPrevLetter;	/* class of previous letter */
	slim_int fWordWidth;	/* width of letters from the previous breakable point to fWordHead */
	slim_pix fPrevSpacePix;	/* the position of the prev white space */
	slim_int fPrevSpaceOff;
	slim_int fPrevSpaceWidth;
	slim_int fPrevSpaceWidthInWord;
	slim_pix fTailSpacePix; /* the position of the tail white space in line */
	slim_int fTailSpaceOff;
	slim_int fTailSpaceWidth;
	slim_char *fWordHead;	/* points to the head of letters which have not yet measured */
	slim_int fLetters;		/* the number of letters (not bytes) from fWordHead */
	slim_int fLastType;
	slim_pix fStartItem;
	slim_int fStartTextX, fStartTextWidth, fStartTextHeight;
	slim_bool fImplicitBreak;
	slim_bool fFloatBreak;
	slim_int fFloatRight;
	slim_int fParagraphLeft;
	slim_int fParagraphRight;
	slim_int fMarkerPadding;
	slim_bool fEnableWordWrap;
	slim_bool fEnableKinsoku;
	slim_bool fCreateLine;
	slim_bool fCreateLineWithoutFloatMark;
	slim_bool fBreakLongWord;	/* "word is too long" mode when fFitIntoPane == slim_true */
	slim_bool fMoreBreakableBorder;
	slim_bool fNeedRemand;

	/* for table */
	slim_int fFitWidth; /* for FitIntoPane */
	slim_int fMinWidth, fMaxWidth, fActMaxWidth;
	slim_int fFloatMinWidth, fFloatMaxWidth;
	slim_bool fBreakAtParaSeparator;
};
typedef struct TWordWrapState_ TWordWrapState;

enum {
	SLIM_EDITOR_WRAP_BREAK_BEFORE,
	SLIM_EDITOR_WRAP_BREAK_AFTER,
	SLIM_EDITOR_WRAP_BREAK_TEXT_BEFORE,
	SLIM_EDITOR_WRAP_BREAK_TEXT_BOTH
};

#ifdef SLIM_CONFIG_DEBUG
#else
#define TPageEditor_ElementStyleDebugDump(self, in_style, in_class)	((void)0)
#endif

#ifdef SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE
typedef void (*PageEditor_DebugDumpTreeProc)(slim_opaque in_aux, char *in_format, ...);
#endif

#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
#define TPageEditor_IsYielded(self) TBrowser_IsYielded(TPageEditor_Browser((self)))
#define TPageEditor_SetIsYielded(self, yield) TBrowser_SetIsYielded(TPageEditor_Browser((self)),(yield))
#endif

SLIM_END_C_LINKAGE

#endif
