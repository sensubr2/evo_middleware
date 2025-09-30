/*
	html.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_HTML_H_PRIVATE
#define SLIM_WWW_HTML_H_PRIVATE

#include <slim/private/token/htel.h>
#include <slim/private/token/htat.h>
#include <slim/private/token/htcl.h>
#include <slim/private/token/hten.h>

SLIM_BEGIN_C_LINKAGE


/* dummy element info */
#define SLIM_TKID_HTEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
enum {
	SLIM_TKID_HTEL_DUMMY_START = SLIM_TOKEN_HTEL_ENUMS,
	SLIM_TKID_HTEL_dummy_removed,
	SLIM_TKID_HTEL_dummy_ignored,
	SLIM_TKID_HTEL_dummy_viewer_root,
	SLIM_TKID_HTEL_dummy_viewer_system,
	SLIM_TKID_HTEL_dummy_viewer_user,
	SLIM_TKID_HTEL_DUMMY_END
};

#define SLIM_TKID_HTEL_USER_DUMMY_START	SLIM_TKID_HTEL_DUMMY_END

#define SLIM_TOKEN_HTEL_UNKNOWN	((THTMLElementInfo *)&cSlim_Token_HTEL_UNKNOWN)
extern SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_UNKNOWN;
#define SLIM_TOKEN_HTEL_dummy_removed	((THTMLElementInfo *)&cSlim_Token_HTEL_dummy_removed)
extern SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_removed;
#define SLIM_TOKEN_HTEL_dummy_ignored	((THTMLElementInfo *)&cSlim_Token_HTEL_dummy_ignored)
extern SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_ignored;
#define SLIM_TOKEN_HTEL_dummy_viewer_root	((THTMLElementInfo *)&cSlim_Token_HTEL_dummy_viewer_root)
extern SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_viewer_root;
#define SLIM_TOKEN_HTEL_dummy_viewer_system	((THTMLElementInfo *)&cSlim_Token_HTEL_dummy_viewer_system)
extern SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_viewer_system;
#define SLIM_TOKEN_HTEL_dummy_viewer_user	((THTMLElementInfo *)&cSlim_Token_HTEL_dummy_viewer_user)
extern SLIM_ROM THTMLElementInfo cSlim_Token_HTEL_dummy_viewer_user;

#define SLIM_TKID_HTAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN
enum {
	SLIM_TKID_HTAT_DUMMY_START = SLIM_TOKEN_HTAT_ENUMS,
	SLIM_TKID_HTAT_dummy_vwrcontent_idx,
	SLIM_TKID_HTAT_DUMMY_END
};

#define SLIM_TKID_HTAT_USER_DUMMY_START	SLIM_TKID_HTAT_DUMMY_END

extern SLIM_ROM THTMLAttrInfo cSlim_HTMLAttrInfo_Unknown;
#define SLIM_TOKEN_HTAT_UNKNOWN ((THTMLAttrInfo *)&cSlim_HTMLAttrInfo_Unknown)
extern SLIM_ROM THTMLAttrInfo cSlim_Token_HTAT_dummy_vwrcontent_idx;
#define SLIM_TOKEN_HTAT_dummy_vwrcontent_idx ((THTMLAttrInfo *)&cSlim_Token_HTAT_dummy_vwrcontent_idx)

/* HTMLSchema */

/* HTML URL Extractor */
#define THTMLURLExtractor_IgnoreAll(self)		((self)->fFlag = SLIM_HTMLURLEXT_NONE)

/* HTML Inclusion Pre-Fetcher */
#define THTMLInclPreFetcher_CheckDone(self)		(((self)->fFlag & SLIM_HTMLINCLPF_FLAG_DONE) != 0)
#define THTMLInclPreFetcher_IgnoreAll(self)			THTMLURLExtractor_IgnoreAll(&(self)->fExtractor)

/*             */
/* HTML parser */
/*             */


#define TTextHTMLParser_BrowserPane(self)	TContentParser_BrowserPane(&((self)->fBase))
#define TTextHTMLParser_BrowserWindow(self)	TContentParser_BrowserWindow(&(self)->fBase)
#define TTextHTMLParser_PageDepot(self)	(&TTextHTMLParser_BrowserPane(self)->fPageDepot)

#define TTextHTMLParser_WindowFlag(self) (TTextHTMLParser_BrowserPane(self)->fBrowserWindow->fWindowFlag)

/* HTMLAttrBuilder */

#define THTMLAttrBuilder_SetExistence(self, id) TVarLenBitFlag_Set(&(self)->fExistFlag, (id))
#define THTMLAttrBuilder_UnsetExistence(self, id) TVarLenBitFlag_Clear(&(self)->fExistFlag, (id))
#define THTMLAttrBuilder_CheckExistence(self, id) TVarLenBitFlag_Check(&(self)->fExistFlag, (id))
#define THTMLAttrBuilder_SetDefaultSchema(self, schema) ((self)->fDefaultSchema = (schema))

#define THTMLAttrBuilder_FindAttrInfoBySSSS(self,es,eli,as,ali) ((THTMLAttrInfo *)TxxMLSchema_FindAttrBySSSS((self)->fDefaultSchema,(es),(eli),(as),(ali)))
#define THTMLAttrBuilder_FindAttrInfoBySSID(self,es,eli,ali) ((THTMLAttrInfo *)TxxMLSchema_FindAttrByX((self)->fDefaultSchema,(es),(eli),(ali)))
#define THTMLAttrBuilder_FindAttrInfoByIDSS(self,eli,as,ali) ((THTMLAttrInfo *)TxxMLSchema_FindAttrByIDSS((self)->fDefaultSchema,(eli),(as),(ali)))
#define THTMLAttrBuilder_FindAttrInfoByIDID(self,eli,ali) ((THTMLAttrInfo *)TxxMLSchema_FindAttrByIDID((self)->fDefaultSchema,(eli),(ali)))

#define THTMLAttrBuilder_Items(self) (TSpecFastArray_Length(&(self)->fAttrList))
#define THTMLAttrBuilder_LockItem(self, idx) ((TTempHTMLAttrItem *)TSpecFastArray_LockItem(&(self)->fAttrList, (idx)))
#define THTMLAttrBuilder_UnlockItem(self, idx) TSpecFastArray_UnlockItem(&(self)->fAttrList, (idx))
#define THTMLAttrBuilder_LocateItem(self, idx) ((TTempHTMLAttrItem *)TSpecFastArray_LocateItem(&(self)->fAttrList, (idx)))
#define THTMLAttrBuilder_UnlocateItem(self, idx) TSpecFastArray_UnlocateItem(&(self)->fAttrList, (idx))

#define THTMLAttrBuilder_AddItemByTKID(self, id, v, l) THTMLAttrBuilder_AddItemByX((self), slim_nil, (id), (v), (l))
#define THTMLAttrBuilder_AddItemBySS(self, s, len, v, l) ((s) ? THTMLAttrBuilder_AddItemByX((self), (s), (len), (v), (l)) : SLIM_E_INVAL)

#define THTMLAttrBuilder_FindItemByTKID(self, tkid, os, ol) THTMLAttrBuilder_FindItemByX((self), slim_nil, (tkid), (os), (ol))
#define THTMLAttrBuilder_FindItemBySS(self, s, l, os, ol) ((s) ? THTMLAttrBuilder_FindItemByX((self), (s), (l), (os), (ol)) : -1)

#define THTMLAttrBuilder_Tidy(self) THTMLAttrBuilder_TidyX((self), slim_false)

#define THTMLAttrBuilder_AddItemNSByTKID(self, scm, id, vs, vl) THTMLAttrBuilder_AddItemNSByX((self), (scm), slim_nil, (id), (vs), (vl))
#define THTMLAttrBuilder_AddItemNSBySS(self, scm, as, al, vs, vl) THTMLAttrBuilder_AddItemNSByX((self), (scm), (as), (al), (vs), (vl))
#define THTMLAttrBuilder_FindItemNSByTKID(self, scm, id, os, ol) THTMLAttrBuilder_FindItemNSByX((self), (scm), slim_nil, (id), (os), (ol))
#define THTMLAttrBuilder_FindItemNSBySS(self, scm, as, al, os, ol) THTMLAttrBuilder_FindItemNSByX((self), (scm), (as), (al), (os), (ol))

/* parser for text/html */

enum {
	SLIM_HTML_PARSER_MODE_QUIRKS = 0,
	SLIM_HTML_PARSER_MODE_ALMOST_STANDARDS,
	SLIM_HTML_PARSER_MODE_FULL_STANDARDS,
	SLIM_HTML_PARSER_MODEs
};

#define SLIM_HTML_PARSER_CLASS_FLAG_ALLOW_XHTML		0x00000001
#define SLIM_HTML_PARSER_CLASS_FLAG_USE_NAMESPACE	0x00000002
#define SLIM_HTML_PARSER_CLASS_FLAG_ENABLE_SPECULATIVE_PARSE	0x00000004
#define SLIM_HTML_PARSER_CLASS_FLAG_ENABLE_XHTML_DOCWRITE		0x00000008	/* enable document.write() even if xhtml */

#define TTextHTMLParser_Class(self) ((TTextHTMLParserClass *)((self)->fBase.fClass))

#define SLIM_HTMLPARSER_FINDANC_USE_FLAG	0x000001
#define SLIM_HTMLPARSER_FINDANC_TABLE_TK	0x000002
#define SLIM_HTMLPARSER_FINDANC_SELECT_TK	0x000004

#define TTextHTMLParser_FindAncestor(self, tk, oinfo) TTextHTMLParser_FindAncestorX((self),(slim_opaque)(tk),(oinfo),SLIM_FLAG_NONE)
#define TTextHTMLParser_FindAncestorOrTable(self, tk, oinfo) TTextHTMLParser_FindAncestorX((self),(slim_opaque)(tk),(oinfo),SLIM_HTMLPARSER_FINDANC_TABLE_TK)
#define TTextHTMLParser_FindFlagAncestorOrTable(self, tk, oinfo) TTextHTMLParser_FindAncestorX((self),(slim_opaque)(tk),(oinfo),SLIM_HTMLPARSER_FINDANC_TABLE_TK|SLIM_HTMLPARSER_FINDANC_USE_FLAG)
#define TTextHTMLParser_FindAncestorOrSelect(self, tk, oinfo) TTextHTMLParser_FindAncestorX((self),(slim_opaque)(tk),(oinfo),SLIM_HTMLPARSER_FINDANC_SELECT_TK)
#define TTextHTMLParser_FindFlagAncestorOrSelect(self, tk, oinfo) TTextHTMLParser_FindAncestorX((self),(slim_opaque)(tk),(oinfo),SLIM_HTMLPARSER_FINDANC_SELECT_TK|SLIM_HTMLPARSER_FINDANC_USE_FLAG)

#define TTextHTMLParser_FindElementInfoBySS(self,s,l) ((THTMLElementInfo *)TContentParser_FindElementInfoBySS(&(self)->fBase,slim_nil,(s),(l)))
#define TTextHTMLParser_FindElementInfoByID(self,id) ((THTMLElementInfo *)TContentParser_FindElementInfoBySS(&(self)->fBase,slim_nil,(id)))
#define TTextHTMLParser_FindAttrInfoBySSSS(self,es,el,as,al) ((THTMLAttrInfo *)TContentParser_FindAttrInfoBySSSS(&(self)->fBase,slim_nil,(es),(el),(as),(al)))
#define TTextHTMLParser_FindAttrInfoBySSID(self,es,el,ai) ((THTMLAttrInfo *)TContentParser_FindAttrInfoBySSID(&(self)->fBase,slim_nil,(es),(el),(ai)))
#define TTextHTMLParser_FindAttrInfoByIDSS(self,ei,as,al) ((THTMLAttrInfo *)TContentParser_FindAttrInfoByIDSS(&(self)->fBase,slim_nil,(ei),(as),(al)))
#define TTextHTMLParser_FindAttrInfoByIDID(self,ei,ai) ((THTMLAttrInfo *)TContentParser_FindAttrInfoByIDID(&(self)->fBase,slim_nil,(ei),(ai)))

/* Outline specialization */
#define TOutlineNameID_IsHTMLName(self) (TOutlineNameID_xxMLID((self)) == SLIM_xxML_HTML || TOutlineNameID_xxMLID((self)) == SLIM_xxML_ANON)
#define TOutlineItem_IsHTMLElement(item) ((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsHTMLName(&(item)->uElement.fNameID))
#define TOutlineNameID_IsXHTMLName(self) (TOutlineNameID_xxMLID((self)) == SLIM_xxML_XHTML || TOutlineNameID_xxMLID((self)) == SLIM_xxML_ANON)
#define TOutlineItem_IsXHTMLElement(item) ((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsXHTMLName(&(item)->uElement.fNameID))

#define TOutlineNameID_ToHTMLElementInfo(self)	TOutlineNameID_ToHTMLElementInfoX((self), slim_nil)
#define TOutlineItem_GetHTMLElementInfo(self)	TOutlineItem_GetHTMLElementInfoX((self), slim_nil)

#define TPageOutline_FindHTMLElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_HTML, (op), (a))
#define TPageOutline_FindAncestorHTMLElementByTKID(self, pix, tkid, op) TPageOutline_FindHTMLElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorHTMLElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindHTMLElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantHTMLElementByTKID(self, pix, tkid, op) TPageOutline_FindHTMLElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantHTMLElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindHTMLElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindHTMLAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_HTML, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindHTMLAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindHTMLAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindHTMLAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindHTMLAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindHTMLElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_HTML, (of), (ol))
#define TPageOutline_FindHTMLElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindHTMLElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindHTMLElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindHTMLElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)


#define SLIM_HTML_PARSER_FLAG_INBODY		0x00000001	/* inside of <body> */
#define SLIM_HTML_PARSER_FLAG_INTABLECELL	0x00000002	/* inside of <td> or <th> */
#define SLIM_HTML_PARSER_FLAG_INSELECT		0x00000004	/* inside of <select> */
#define SLIM_HTML_PARSER_FLAG_INIFRAME		0x00000008	/* inside of <iframe> */
#define SLIM_HTML_PARSER_FLAG_INAPPLET		0x00000010	/* inside of <applet> */
#define SLIM_HTML_PARSER_FLAG_INMAP			0x00000020	/* inside of <map> */
#define SLIM_HTML_PARSER_FLAG_FRAME			0x00000040	/* document represents frame */
#define SLIM_HTML_PARSER_FLAG_VISUALCONTENT	0x00000080	/* some visual nodes is already written */
														/* visual nodes include non-white "real" text and some empty
														   elements (<img>, <br>, <hr>, <input> ...) */
#define SLIM_HTML_PARSER_FLAG_NOTIFYCHSET	0x00000100	/* charset in <meta> is found */
#define SLIM_HTML_PARSER_FLAG_NOTIFYBREAK	0x00000200	/* notify parser should once return */
#define SLIM_HTML_PARSER_FLAG_STOPREADABLE	0x00000400	/* stop updating readable pix, dir */

#define SLIM_HTML_PARSER_FLAG_CHSETREADY	0x00000800	/* charset in <meta> has been set */
#define SLIM_HTML_PARSER_FLAG_BASEURLREADY	0x00001000	/* base url in <base> has been set */
#define SLIM_HTML_PARSER_FLAG_READYMASK		(SLIM_HTML_PARSER_FLAG_CHSETREADY | SLIM_HTML_PARSER_FLAG_BASEURLREADY)
#define SLIM_HTML_PARSER_FLAG_OPENOMITWHITES	0x00002000
#define SLIM_HTML_PARSER_FLAG_CLOSEOMITWHITES	0x00004000
#define SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE	0x00008000
#define SLIM_HTML_PARSER_FLAG_OMITMASK		(SLIM_HTML_PARSER_FLAG_OPENOMITWHITES|SLIM_HTML_PARSER_FLAG_CLOSEOMITWHITES|SLIM_HTML_PARSER_FLAG_OPENOMITNEWLINE)
#define SLIM_HTML_PARSER_FLAG_DIRTY_WRITEOPENCLOSE	0x00010000
#define SLIM_HTML_PARSER_FLAG_IS_XHTML	0x00020000
#define SLIM_HTML_PARSER_FLAG_USE_NAMESPACE	0x00040000
#define SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME		0x00100000
#define SLIM_HTML_PARSER_FLAG_PARTIAL			0x00200000
#define SLIM_HTML_PARSER_FLAG_ROOTELEMENTOPENED	0x00400000	/* root element is opened */
#define SLIM_HTML_PARSER_FLAG_QUIRKSMODE	0x00800000
#define SLIM_HTML_PARSER_FLAG_TEXTISNOTVISUAL	0x01000000	/* treat as if text is not visual content */
#define SLIM_HTML_PARSER_FLAG_ENABLE_SPECULATIVE_PARSE	0x04000000
#define SLIM_HTML_PARSER_FLAG_SUSPEND_NOTIFYFRAME	0x08000000
#define SLIM_HTML_PARSER_FLAG_OPENHTML			0x10000000	/* after <html> */
#define SLIM_HTML_PARSER_FLAG_OPENHEAD			0x20000000	/* after <head> */

#define TTextHTMLParser_QuirksMode(self) (((self)->fFlag & SLIM_HTML_PARSER_FLAG_QUIRKSMODE) != 0)

/*                     */
/* HTML+CSS page maker */
/*                     */

/* html pagemaker */

/* class flag */
#define SLIM_HTMLMAKER_ENUM_INPUT_RESTRICTION	0x00000001
#define SLIM_HTMLMAKER_FLAG_ALLOWHELPEROBJECT	0x00000002
#define SLIM_HTMLMAKER_FLAG_BGSOUND_ENABLED		0x00000004
#define SLIM_HTMLMAKER_FLAG_USE_WAPACCESSKEY	0x00000008

/* instance flag */
/* NOTE: DO NOT use SLIM_POLL_BITMASK */
#define SLIM_HTMLMAKER_ERROR					0x00000002
#define SLIM_HTMLMAKER_FRAMING					0x00000010	/* document represents frame */
#define SLIM_HTMLMAKER_QUIRKSMODE				0x00002000

/* state flag */
#define SLIM_HTMLMAKER_STATE_DONE				0x00000001
#define SLIM_HTMLMAKER_OUTLINETREEREADY			0x00000004
#define SLIM_HTMLMAKER_BOXTREEPREPARED			0x00000008
#define SLIM_HTMLMAKER_PREPARE_INOBJECT			0x00000020	/* visiting inside of VALID <object>, <applet> or <canvas> element */
#define SLIM_HTMLMAKER_CHECK_INOBJECT			0x00000040	/* visiting inside of VALID <object>, <applet> or <canvas> element */
#define SLIM_HTMLMAKER_FORMAT_INELEMROOT		0x00000080	/* in <body> or <frameset> */
#define SLIM_HTMLMAKER_FORMAT_NOTEXT			0x00000100	/* appending text to editor is inhibited */
#define SLIM_HTMLMAKER_FORMAT_INLABEL			0x00000400	/* visiting inside of <label> element without FOR attribute */
#define SLIM_HTMLMAKER_FORMAT_INSELECT			0x00000800
#define SLIM_HTMLMAKER_UNFORMAT_INSELECT		0x00001000
#define SLIM_HTMLMAKER_CHECK_INHEAD				0x00008000
#define SLIM_HTMLMAKER_FORMAT_INDATALIST		0x00010000

#define SLIM_HTMLMAKER_PREPARE_MASK (SLIM_HTMLMAKER_PREPARE_INOBJECT)
#define SLIM_HTMLMAKER_CHECK_MASK (SLIM_HTMLMAKER_CHECK_INOBJECT|SLIM_HTMLMAKER_CHECK_INHEAD)
#define SLIM_HTMLMAKER_FORMAT_MASK (SLIM_HTMLMAKER_FORMAT_INELEMROOT|	\
	SLIM_HTMLMAKER_FORMAT_NOTEXT|	\
	SLIM_HTMLMAKER_FORMAT_INLABEL|	\
	SLIM_HTMLMAKER_FORMAT_INSELECT)

enum {
	SLIM_HTMLPMAKER_STATE_WAIT_DOCTREE,
	SLIM_HTMLPMAKER_STATE_PREPARE,
	SLIM_HTMLPMAKER_STATE_CHECK,
	SLIM_HTMLPMAKER_STATE_FORMAT,
	SLIM_HTMLPMAKER_STATE_RENDER
};

#define HTMLPageMaker_EnableBGSound(cls) ((cls)->fFlag |= SLIM_HTMLMAKER_FLAG_BGSOUND_ENABLED)
#define HTMLPageMaker_DisableBGSound(cls) ((cls)->fFlag &= ~SLIM_HTMLMAKER_FLAG_BGSOUND_ENABLED)
#define HTMLPageMaker_EnableWapAccesskey(cls) ((cls)->fFlag |= SLIM_HTMLMAKER_FLAG_USE_WAPACCESSKEY)
#define HTMLPageMaker_DisableWapAccesskey(cls) ((cls)->fFlag &= ~SLIM_HTMLMAKER_FLAG_USE_WAPACCESSKEY)

#define THTMLPageMaker_TreeInitialize(self) TPageMaker_TreeInitialize((self))
#define THTMLPageMaker_TreeFinalize(self) TPageMaker_TreeFinalize((self))
#define THTMLPageMaker_MakeEmpty(self) TPageMaker_MakeEmpty((self))
#define THTMLPageMaker_Root(self) TPageMaker_Root((self))
#define THTMLPageMaker_SetRoot(self,pix) TPageMaker_SetRoot((self),(pix))
#define THTMLPageMaker_ParentItem(self,pix) TPageMaker_ParentItem((self),(pix))
#define THTMLPageMaker_FirstChild(self,pix) TPageMaker_FirstChild((self),(pix))
#define THTMLPageMaker_LastChild(self,pix) TPageMaker_LastChild((self),(pix))
#define THTMLPageMaker_NextItem(self,pix) TPageMaker_NextItem((self),(pix))
#define THTMLPageMaker_PrevItem(self,pix) TPageMaker_PrevItem((self),(pix))
#define THTMLPageMaker_NewItem(self,size) TPageMaker_NewItem((self),(size))
#define THTMLPageMaker_ZeroNewItem(self,size) TPageMaker_ZeroNewItem((self),(size))
#define THTMLPageMaker_RemoveItem(self,pix) TPageMaker_RemoveItem((self),(pix))
#define THTMLPageMaker_LockItem(self,pix) TPageMaker_LockItem((self),(pix))
#define THTMLPageMaker_UnlockItem(self,pix) TPageMaker_UnlockItem((self),(pix))
#define THTMLPageMaker_LocateItem(self,pix) TPageMaker_LocateItem((self),(pix))
#define THTMLPageMaker_UnlocateItem(self,pix) TPageMaker_UnlocateItem((self),(pix))
#define THTMLPageMaker_ChainChildLast(self,parent,pix) TPageMaker_ChainChildLast((self),(parent),(pix))
#define THTMLPageMaker_GetItem(self,pix,buf,sz) TPageMaker_GetItem((self),(pix),(buf),(sz))
#define THTMLPageMaker_SetItem(self,pix,buf,sz) TPageMaker_SetItem((self),(pix),(buf),(sz))
#define THTMLPageMaker_IsItemDescendant(self,pix1,pix2) TPageMaker_IsItemDescendant((self),(pix1),(pix2))
#define THTMLPageMaker_IsItemAncestor(self,pix1,pix2) TPageMaker_IsItemAncestor((self),(pix1),(pix2))
#define THTMLPageMaker_DuplicateItem(self,pix) TPageMaker_DuplicateItem((self),(pix))
#define THTMLPageMaker_ChainChildAfter(self,pix1,pix2,pix3) TPageMaker_ChainChildAfter((self),(pix1),(pix2),(pix3))
#define THTMLPageMaker_UnchainItem(self,pix) TPageMaker_UnchainItem((self),(pix))


#define THTMLPageMaker_NetDoc(self) ((self)->fBase.fNetDoc)
#define THTMLPageMaker_PageOutline(self) ((self)->fBase.fPageOutline)
#define THTMLPageMaker_PageLayout(self) ((self)->fBase.fPageLayout)
#define THTMLPageMaker_PageDepot(self) (&(self)->fBase.fPane->fPageDepot)
#define THTMLPageMaker_AWSIF(self) ((self)->fBase.fAWSInterface)
#define THTMLPageMaker_AWSPane(self) ((self)->fBase.fAWSPane)
#define THTMLPageMaker_BrowserPref(self) (&(self)->fBase.fPane->fClass->fBrowser->fPref)
#define THTMLPageMaker_TableLayout(self) (TBrowserPane_TableLayout((self)->fBase.fPane))
#define THTMLPageMaker_QuirksMode(self) ((self->fPageMakerFlag & SLIM_HTMLMAKER_QUIRKSMODE) != 0)

#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
#define THTMLPageMaker_IsYielded(self) TPageEditor_IsYielded(TPageMaker_PageEditor(&(self)->fBase))
#define THTMLPageMaker_SetIsYielded(self,yield) TPageEditor_SetIsYielded(TPageMaker_PageEditor(&(self)->fBase),(yield))
#endif

enum {
	SLIM_HTMLMUTATE_INSERT,
	SLIM_HTMLMUTATE_REPLACE,
	SLIM_HTMLMUTATE_REPLACE_ELEMENT,
	SLIM_HTMLMUTATE_REMOVE,
	SLIM_HTMLMUTATE_STYLE,
	SLIM_HTMLMUTATES
};

enum {
	SLIM_HTMLMUTATE_STATE_WAIT_START,
	SLIM_HTMLMUTATE_STATE_START,
	SLIM_HTMLMUTATE_STATE_CHILD_UNFORMAT,
	SLIM_HTMLMUTATE_STATE_OLD_UNFORMAT,
	SLIM_HTMLMUTATE_STATE_CHAIN,
	SLIM_HTMLMUTATE_STATE_STARTPARTIAL,
	SLIM_HTMLMUTATE_STATES
};

#define SLIM_HTMLMUTATE_FLAG_CHILDINSELECT	0x00000002
#define SLIM_HTMLMUTATE_FLAG_OLDINSELECT	0x00000004
#define SLIM_HTMLMUTATE_FLAG_INITPANEPREF	0x00000008
#define SLIM_HTMLMUTATE_FLAG_RESTARTCSS		0x00000010
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
#define SLIM_HTMLMUTATE_FLAG_CHANGEDCSS		0x00000020
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

struct THTMLMutateState_ {
	slim_int fType;
	slim_int fReplaceType; /* replace element */
	slim_int fFlag;
	slim_int fState;
	slim_pix fParentPix;
	slim_pix fBeforeThis;
	slim_pix fPartialRootPix;
	slim_pix fChildStartPix;
	slim_pix fChildEndPix;
	slim_pix fOldStartPix;
	slim_pix fOldEndPix;
	slim_pix fOriginalRootPix;
	slim_pix fTargetRootPix;
	slim_opaque fRequester;
	TInvokerInfo fInvokerInfo;
};
typedef struct THTMLMutateState_ THTMLMutateState;

#define THTMLMutateManager_FirstChild(self, pix)	TTree_FirstChild(&(self)->fTree, (pix))
#define THTMLMutateManager_LastChild(self, pix)	TTree_LastChild(&(self)->fTree, (pix))
#define THTMLMutateManager_Root(self)	TTree_Root(&(self)->fTree)
#define THTMLMutateManager_LockItem(self, pix)	TTree_LockItem(&(self)->fTree, (pix))
#define THTMLMutateManager_UnlockItem(self, pix)	TTree_UnlockItem(&(self)->fTree, (pix))
#define THTMLMutateManager_LocateItem(self, pix)	TTree_LocateItem(&(self)->fTree, (pix))
#define THTMLMutateManager_UnlocateItem(self, pix)	TTree_UnlocateItem(&(self)->fTree, (pix))
#define THTMLMutateManager_NextItem(self, pix)	TTree_Next(&(self)->fTree, (pix))
#define THTMLMutateManager_PrevItem(self, pix)	TTree_Prev(&(self)->fTree, (pix))
#define THTMLMutateManager_RemoveItem(self, pix)	TTree_Remove(&(self)->fTree, (pix))
#define THTMLMutateManager_ChainChildFirst(self, parent, pix)	TTree_ChainChildFirst(&(self)->fTree, (parent), (pix))


/* html box */

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_HTMLMAKER_SETDEBUGNAME(self, box)													\
	if ((box)->uElement.fBase.fElementInfo){													\
		SLIM_ASSERT((box)->uElement.fBase.fEditorElement);											\
		TPageEditor_SetElementDebugName((self)->fPageEditor, (box)->uElement.fBase.fEditorElement,	\
			(box)->uElement.fBase.fElementInfo->fBase.fName);									\
	}
#else
#define SLIM_HTMLMAKER_SETDEBUGNAME(self, box)
#endif

#define THTMLPageMaker_Class(self)	((THTMLPageMakerClass *)(self)->fBase.fClass)
#define THTMLPageMaker_StylePref(self)	(THTMLPageMaker_Class(self)->fStylePref)
#define THTMLPageMaker_CompactStylePref(self)	(THTMLPageMaker_Class(self)->fCompactStylePref)
#define THTMLPageMaker_ElementStyleClass(self) (&THTMLPageMaker_PageDepot((self))->fElementStyleClass)

#define THTMLPageMaker_StopCheck(self) THTMLPageMaker_StopResumeCheck((self), slim_true)
#define THTMLPageMaker_ResumeCheck(self) THTMLPageMaker_StopResumeCheck((self), slim_false)
#define THTMLPageMaker_IsCheckStopped(self) ((self)->fStopCheckCount > 0)

#define THTMLPageMaker_StopFormat(self) THTMLPageMaker_StopResumeFormat((self), slim_true)
#define THTMLPageMaker_ResumeFormat(self) THTMLPageMaker_StopResumeFormat((self), slim_false)
#define THTMLPageMaker_IsFormatStopped(self) ((self)->fStopFormatCount > 0)

#define THTMLPageMaker_SetCSSStyleX(self, init, pix, type)	(TPageDepot_SetCSSStyleX(THTMLPageMaker_PageDepot((self)),(init),(pix),(type)))

#define THTMLPageMaker_ApplyHTMLStyle(self, ol_pix, cascade)	(THTMLPageMaker_ApplyHTMLStyleX((self), (ol_pix), (cascade), slim_nil))


#define THTMLPageMaker_PageEditor(self) (&(self)->fBase.fPageLayout->fPageEditor)
#define THTMLPageMaker_BrowserPref(self)	(&(self)->fBase.fPane->fClass->fBrowser->fPref)
#define THTMLPageMaker_BrowserWindow(self)	((self)->fBase.fPane->fBrowserWindow)
#define THTMLPageMaker_WindowFlag(self)	((self)->fBase.fPane->fBrowserWindow->fWindowFlag)
#define THTMLPageMaker_SchemeInfoClass(self)	(&(self)->fBase.fPane->fClass->fBrowser->fURLSchemeInfoClass)

/* Ugh! obsolete */
#define THTMLPageMaker_FindAttribute(self, box, id, of, len) TPageOutline_FindAttributeByTKID(THTMLPageMaker_PageOutline(self), (box)->fBase.fAttrPix, (id), SLIM_xxML_HTML, (of), (len))
#define THTMLPageMaker_StartReadAttr(self, reader, pix) TOutlineAttributesReader_Start((reader), THTMLPageMaker_PageOutline((self)), (pix))
#define THTMLPageMaker_EndReadAttr(self, reader, pix) TOutlineAttributesReader_End((reader))

/* THTMLBox_ScriptElement::fScriptFlag */
#define SLIM_HTMLBOX_SCRIPT_FLAG_EXECUTED	0x00000001	/* pagemaker executes */
#define SLIM_HTMLBOX_SCRIPT_FLAG_DELAYEDSTART 0x00000002

/*                 */
/* ObjectAnyParser */
/*                 */

/* class flag */
#define SLIM_OBJ_PARSER_FLAG_ABORT_UNDISP_CONTENT	0x00000001

SLIM_END_C_LINKAGE

#endif
