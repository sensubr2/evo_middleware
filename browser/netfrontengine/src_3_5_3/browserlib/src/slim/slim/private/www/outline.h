/*
	outline.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_OUTLINE_H_PRIVATE
#define SLIM_WWW_OUTLINE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*              */
/* page outline */
/*              */

#ifdef SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE
typedef void (*PageOutline_DebugDumpTreeProc)(slim_opaque in_aux, char *in_format, ...);
#endif

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TPageOutline_TreeInitialize(self) (TPtrTree_Initialize(&(self)->fTree.fBase))
#define TPageOutline_TreeFinalize(self) (TPtrTree_Finalize(&(self)->fTree.fBase))
#define TPageOutline_MakeEmpty(self) (TPtrTree_MakeEmpty(&(self)->fTree.fBase))
#define TPageOutline_Root(self) (TPtrTree_Root(&(self)->fTree.fBase))
#define TPageOutline_SetRoot(self,pix) (TPtrTree_SetRoot(&(self)->fTree.fBase,(pix)))
#define TPageOutline_ParentItem(self,pix) (TPtrTree_Parent(&(self)->fTree.fBase,(pix)))
#define TPageOutline_FirstChild(self,pix) (TPtrTree_FirstChild(&(self)->fTree.fBase,(pix)))
#define TPageOutline_LastChild(self,pix) (TPtrTree_LastChild(&(self)->fTree.fBase,(pix)))
#define TPageOutline_NextItem(self,pix) (TPtrTree_Next(&(self)->fTree.fBase,(pix)))
#define TPageOutline_PrevItem(self,pix) (TPtrTree_Prev(&(self)->fTree.fBase,(pix)))
#define TPageOutline_NewItem(self,size) (TPtrTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageOutline_ZeroNewItem(self,size) (TPtrTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageOutline_RemoveItem(self,pix) (TPtrTree_Remove(&(self)->fTree.fBase,(pix)))
#define TPageOutline_LockItem(self,pix) (TPtrTree_LockItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_UnlockItem(self,pix) (TPtrTree_UnlockItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_LocateItem(self,pix) (TPtrTree_LocateItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_UnlocateItem(self,pix) (TPtrTree_UnlocateItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_GetItem(self,pix,buf,sz) (TPtrTree_GetItem(&(self)->fTree.fBase,(pix),(buf),(sz)))
#define TPageOutline_SetItem(self,pix,buf,sz) (TPtrTree_SetItem(&(self)->fTree.fBase,(pix),(buf),(sz)))
#define TPageOutline_ChainChildLast(self,parent,pix) (TPtrTree_ChainChildLast(&(self)->fTree.fBase,(parent),(pix)))
#define TPageOutline_ChainChildFirst(self,parent,pix) (TPtrTree_ChainChildFirst(&(self)->fTree.fBase,(parent),(pix)))
#define TPageOutline_ChainChildBefore(self,parent, b, pix) (TPtrTree_ChainChildBefore(&(self)->fTree.fBase,(parent),(b),(pix)))
#define TPageOutline_ChainChildAfter(self,parent, b, pix) (TPtrTree_ChainChildAfter(&(self)->fTree.fBase,(parent),(b),(pix)))
#define TPageOutline_IsChained(self,pix) (TPtrTree_IsChained(&(self)->fTree.fBase,(pix)))
#define TPageOutline_UnchainItem(self,pix) (TPtrTree_Unchain(&(self)->fTree.fBase,(pix)))
#define TPageOutline_NodeCmp(self, pix1, dir1, pix2, dir2) (TPtrTree_NodeCmp(&(self)->fTree.fBase,(pix1),(dir1),(pix2),(dir2)))
#define TPageOutline_NodeCmp2(self, info1, info2) (TPtrTree_NodeCmp2(&(self)->fTree.fBase, (info1), (info2)))
#define TPageOutline_Generation(self, pix) (TPtrTree_Generation(&(self)->fTree.fBase, (pix)))
#define TPageOutline_DebugOutStatistics(self, boolean) (TPtrTree_DebugOutStatistics(&(self)->fTree.fBase, (boolean)))
#define TPageOutline_Foreach1(s, p, c, a, o) (TPtrTree_Foreach1(&(s)->fTree.fBase, (p), (c), (a), (o)))
#define TPageOutline_Foreach2(s, p, c, a, o) (TPtrTree_Foreach2(&(s)->fTree.fBase, (p), (c), (a), (o)))
#define TPageOutline_Foreach(s, t, stat, p,  a, o) (TPtrTree_Foreach(&(s)->fTree.fBase, (t), (stat), (p), (a), (o)))
#define TPageOutline_ForeachA(s, p, c, a, o) (TPtrTree_ForeachA(&(s)->fTree.fBase, (p), (c), (a), (o)))
#define TPageOutline_ForeachN(s, p, c, a, o) (TPtrTree_ForeachN(&(s)->fTree.fBase, (p), (c), (a), (o)))

#define TPageOutline_BeginVisit(self, pix, visit) (TPtrTree_BeginVisit(&(self)->fTree.fBase, (pix), (visit)))
#define TPageOutline_EndVisit(self, visit) (TPtrTree_EndVisit(&(self)->fTree.fBase, (visit)))
#define TPageOutline_VisitFirstChild(self, visit) (TPtrTree_VisitFirstChild(&(self)->fTree.fBase, (visit)))
#define TPageOutline_VisitNext(self, visit) (TPtrTree_VisitNext(&(self)->fTree.fBase, (visit)))


#define TPageOutlineTraverse_Initialize(trav,pix,dir) (TPtrTreeTraverse_Initialize((trav),(pix),(dir)))
#define TPageOutlineTraverse_Next(trav,self,pix,dir) (TPtrTreeTraverse_Next((trav),&(self)->fTree.fBase,(pix),(dir)))
#define TPageOutlineTraverse_Prev(trav,self,pix,dir) (TPtrTreeTraverse_Prev((trav),&(self)->fTree.fBase,(pix),(dir)))
#define TPageOutlineTraverse_Visited(trav,pix,dir) (TPtrTreeTraverse_Visited((trav),(pix),(dir)))
#define TPageOutlineTraverse_SkipDescendants(trav) (TPtrTreeTraverse_SkipDescendants((trav)))
#define TPageOutlineTraverseVisit_Initialize(trav, outline, pix, dir) (TPtrTreeTraverseVisit_Initialize((trav), &(outline)->fTree.fBase, (pix), (dir)))
#define TPageOutlineTraverseVisit_Finalize(trav) TPtrTreeTraverseVisit_Finalize(trav)
#define TPageOutlineTraverseVisit_Visited(trav, pix, dir) TPtrTreeTraverseVisit_Visited((trav), (pix), (dir))
#define TPageOutlineTraverseVisit_Next(trav, pix, dir, ptr) TPtrTreeTraverseVisit_Next((trav), (pix), (dir), (ptr))
#define TPageOutlineTraverseVisit_SkipSiblings(trav, pix) TPtrTreeTraverseVisit_SkipSiblings((trav), (pix))
#define TPageOutlineTraverseVisit_SkipDescendants(trav) TPtrTreeTraverseVisit_SkipDescendants((trav))
#else /* SLIM_CONFIG_POINTER_MEMNODE */
#define TPageOutline_TreeInitialize(self) (TTree_Initialize(&(self)->fTree.fBase))
#define TPageOutline_TreeFinalize(self) (TTree_Finalize(&(self)->fTree.fBase))
#define TPageOutline_MakeEmpty(self) (TTree_MakeEmpty(&(self)->fTree.fBase))
#define TPageOutline_Root(self) (TTree_Root(&(self)->fTree.fBase))
#define TPageOutline_SetRoot(self,pix) (TTree_SetRoot(&(self)->fTree.fBase,(pix)))
#define TPageOutline_ParentItem(self,pix) (TTree_Parent(&(self)->fTree.fBase,(pix)))
#define TPageOutline_FirstChild(self,pix) (TTree_FirstChild(&(self)->fTree.fBase,(pix)))
#define TPageOutline_LastChild(self,pix) (TTree_LastChild(&(self)->fTree.fBase,(pix)))
#define TPageOutline_NextItem(self,pix) (TTree_Next(&(self)->fTree.fBase,(pix)))
#define TPageOutline_PrevItem(self,pix) (TTree_Prev(&(self)->fTree.fBase,(pix)))
#define TPageOutline_NewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageOutline_ZeroNewItem(self,size) (TTree_ZeroNewItem(&(self)->fTree.fBase,(size)))
#define TPageOutline_RemoveItem(self,pix) (TTree_Remove(&(self)->fTree.fBase,(pix)))
#define TPageOutline_LockItem(self,pix) (TTree_LockItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_LocateItem(self,pix) (TTree_LocateItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_UnlocateItem(self,pix) (TTree_UnlocateItem(&(self)->fTree.fBase,(pix)))
#define TPageOutline_GetItem(self,pix,buf,sz) (TTree_GetItem(&(self)->fTree.fBase,(pix),(buf),(sz)))
#define TPageOutline_SetItem(self,pix,buf,sz) (TTree_SetItem(&(self)->fTree.fBase,(pix),(buf),(sz)))
#define TPageOutline_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(&(self)->fTree.fBase,(parent),(pix)))
#define TPageOutline_ChainChildFirst(self,parent,pix) (TTree_ChainChildFirst(&(self)->fTree.fBase,(parent),(pix)))
#define TPageOutline_ChainChildBefore(self, parent, b, pix) (TTree_ChainChildBefore(&(self)->fTree.fBase,(parent),(b),(pix)))
#define TPageOutline_ChainChildAfter(self,parent, b, pix) (TTree_ChainChildAfter(&(self)->fTree.fBase,(parent),(b),(pix)))
#define TPageOutline_IsChained(self,pix) (TTree_IsChained(&(self)->fTree.fBase,(pix)))
#define TPageOutline_UnchainItem(self,pix) (TTree_Unchain(&(self)->fTree.fBase,(pix)))
#define TPageOutline_NodeCmp(self, pix1, dir1, pix2, dir2) (TTree_NodeCmp(&(self)->fTree.fBase,(pix1),(dir1),(pix2),(dir2)))
#define TPageOutline_NodeCmp2(self, info1, info2) (TTree_NodeCmp2(&(self)->fTree.fBase, (info1), (info2)))
#define TPageOutline_Generation(self, pix) (TTree_Generation(&(self)->fTree.fBase, (pix)))
#define TPageOutline_DebugOutStatistics(self, boolean) (TTree_DebugOutStatistics(&(self)->fTree.fBase, (boolean)))
#define TPageOutline_Foreach1(s, p, c, a, o) (TTree_Foreach1(&(s)->fTree.fBase, (p), (c), (a), (o)))
#define TPageOutline_Foreach2(s, p, c, a, o) (TTree_Foreach2(&(s)->fTree.fBase, (p), (c), (a), (o)))
#define TPageOutline_Foreach(s, t, stat, p,  a, o) (TTree_Foreach(&(s)->fTree.fBase, (t), (stat), (p), (a), (o)))
#define TPageOutline_ForeachA(s, p, c, a, o) (TTree_ForeachA(&(s)->fTree.fBase, (p), (c), (a), (o)))
#define TPageOutline_ForeachN(s, p, c, a, o) (TTree_ForeachN(&(s)->fTree.fBase, (p), (c), (a), (o)))


#define TPageOutline_BeginVisit(self, pix, visit) (TTree_BeginVisit(&(self)->fTree.fBase, (pix), (visit)))
#define TPageOutline_EndVisit(self, visit) (TTree_EndVisit(&(self)->fTree.fBase, (visit)))
#define TPageOutline_VisitFirstChild(self, visit) (TTree_VisitFirstChild(&(self)->fTree.fBase, (visit)))
#define TPageOutline_VisitNext(self, visit) (TTree_VisitNext(&(self)->fTree.fBase, (visit)))


#define TPageOutlineTraverse_Initialize(trav,pix,dir) (TTreeTraverse_Initialize((trav),(pix),(dir)))
#define TPageOutlineTraverse_Next(trav,self,pix,dir) (TTreeTraverse_Next((trav),&(self)->fTree.fBase,(pix),(dir)))
#define TPageOutlineTraverse_Prev(trav,self,pix,dir) (TTreeTraverse_Prev((trav),&(self)->fTree.fBase,(pix),(dir)))
#define TPageOutlineTraverse_Visited(trav,pix,dir) (TTreeTraverse_Visited((trav),(pix),(dir)))
#define TPageOutlineTraverse_SkipDescendants(trav) (TTreeTraverse_SkipDescendants((trav)))
#define TPageOutlineTraverseVisit_Initialize(trav, outline,  pix, dir) (TTreeTraverseVisit_Initialize((trav), &(outline)->fTree.fBase, (pix), (dir)))
#define TPageOutlineTraverseVisit_Finalize(trav) TTreeTraverseVisit_Finalize(trav)
#define TPageOutlineTraverseVisit_Visited(trav, pix, dir) TTreeTraverseVisit_Visited((trav), (pix), (dir))
#define TPageOutlineTraverseVisit_Next(trav, pix, dir, ptr) TTreeTraverseVisit_Next((trav), (pix), (dir), (ptr))
#define TPageOutlineTraverseVisit_SkipSiblings(trav, pix) TTreeTraverseVisit_SkipSiblings((trav), (pix))
#define TPageOutlineTraverseVisit_SkipDescendants(trav) TTreeTraverseVisit_SkipDescendants((trav))

#endif  /* SLIM_CONFIG_POINTER_MEMNODE */

#define SLIM_OUTLINE_DEFAULT_TAB_WIDTH	1

#define SLIM_OUTLINE_DOCTREEREADY		0x00000001
#define SLIM_OUTLINE_DOCTREEPREPARED	0x00000002
#define SLIM_OUTLINE_DOCTREEFAILED		0x00000004
#define SLIM_OUTLINE_HTMLBODYREPLACED	0x00000008
#define SLIM_OUTLINE_HAS_FSNAMEID		0x00000010
#define SLIM_OUTLINE_CLOSEDOCUMENT		0x00000020
#define SLIM_OUTLINE_DOCTYPE_DECLARED	0x00000040
#define SLIM_OUTLINE_HOLD_UNREADABLE	0x00000080
#define SLIM_OUTLINE_HTMLQUIRKSMODE		0x00000100
#define SLIM_OUTLINE_FULLSTANDARDSMODE	0x00000200
#define SLIM_OUTLINE_FRAMING			0x00000400
#define SLIM_OUTLINE_ENABLE_FREELIST	0x00000800

#define TPageOutline_SetHasFSNameID(self) ((self)->fFlag |= SLIM_OUTLINE_HAS_FSNAMEID)
#define TPageOutline_HasFSNameID(self) ((self)->fFlag & SLIM_OUTLINE_HAS_FSNAMEID)
#define TPageOutline_HTMLQuirksMode(self) (((self)->fFlag & SLIM_OUTLINE_HTMLQUIRKSMODE) != 0)
#define TPageOutline_FullStandardsMode(self) (((self)->fFlag & SLIM_OUTLINE_FULLSTANDARDSMODE) != 0)

#define TPageOutline_ContentString(self) (TContentString_String(&(self)->fContentString))
#define TPageOutline_ContentStringCharSet(self) (TContentString_CharSet(&(self)->fContentString))
#define TPageOutline_ContentStringLen(self) (TContentString_Len(&(self)->fContentString))
#define TPageOutline_ContentStringLangSet(self) (cSlim_Token_CHSET[TPageOutline_ContentStringCharSet(self)].fLangSet)
#define TPageOutline_OriginalCharSet(self) ((self)->fOriginalCharSet)
#define TPageOutline_OriginalLangSet(self) (cSlim_Token_CHSET[TPageOutline_OriginalCharSet(self)].fLangSet)
#define TPageOutline_SetContentStringCharSet(self, in_charset) (TContentString_SetCharSet(&(self)->fContentString, (in_charset)))
#define TPageOutline_SetContentStringLen(self, in_len) (TContentString_SetLen(&(self)->fContentString, (in_len)))
#define TPageOutline_SetOriginalCharSet(self, in_charset) {(self)->fOriginalCharSet = (in_charset);}

#define TPageOutline_SetUnreadable(self,pix,dir) {(self)->fFlag |= SLIM_OUTLINE_HOLD_UNREADABLE;(self)->fUnreadablePix=(pix);(self)->fUnreadableDir=(dir);}
#define TPageOutline_SetReadable(self,pix,dir) {(self)->fFlag &= ~SLIM_OUTLINE_HOLD_UNREADABLE;(self)->fUnreadablePix=(pix);(self)->fUnreadableDir=(dir);}
#define TPageOutline_SetDOMUnreadable(self,pix,dir) {(self)->fDOMUnreadablePix=(pix);(self)->fDOMUnreadableDir=(dir);}
#define TPageOutline_DOMUnreadable(self,pix,dir) {*(pix) = (self)->fDOMUnreadablePix;*(dir) = (self)->fDOMUnreadableDir;}
#define TPageOutline_IsDOMUnreadableItem(outline, item) ((item)->uObject.fInputOffset >= (outline)->fDOMUnreadableOffset)
#define TPageOutline_IsDOMReadableItem(outline, item) ((item)->uObject.fInputOffset < (outline)->fDOMUnreadableOffset)
#define TPageOutline_LockContentString(self, off) (TContentString_Lock(&(self)->fContentString, (off)))
#define TPageOutline_UnlockContentString(self) (TContentString_Unlock(&(self)->fContentString))
#define TPageOutline_LocateContentString(self, off) (TContentString_Locate(&(self)->fContentString, (off)))
#define TPageOutline_UnlocateContentString(self) (TContentString_Unlocate(&(self)->fContentString))

#define TPageOutline_NewElement(self, nameid, attr, offset)  TPageOutline_NewElementX(self, nameid, attr, offset, SLIM_FLAG_NONE)
#define TPageOutline_NewImplicitElement(self, nameid, attr, offset)  TPageOutline_NewElementX(self, nameid, attr, offset, SLIM_OUTLINE_VARIANT_IMPLICIT)
#define TPageOutline_NewLeafElement(self, nameid, attr, offset)  TPageOutline_NewElementX(self, nameid, attr, offset, (SLIM_OUTLINE_VARIANT_LEAF|SLIM_OUTLINE_VARIANT_IMPLICIT))

#define SLIM_OUTLINE_SERIALIZE_XML			0x00000001
#define SLIM_OUTLINE_SERIALIZE_INCLUDESELF	0x00000002
#define SLIM_OUTLINE_SERIALIZE_TEXTONLY		0x00000004
#define SLIM_OUTLINE_SERIALIZE_TEXTASIS		0x00000008
#define SLIM_OUTLINE_SERIALIZE_NO_CDATADELIMITER	0x00000010

/*
 * OutlineNameID
 */

#define TOutlineNameID_xxMLInfo(self) ((self)->fxxMLInfo)
#define TOutlineNameID_xxMLID(self) ((self)->fxxMLInfo->fxxMLID)
#define TOutlineNameID_DoesUseFS(self) (TxxMLInfo_DoesUseFS((self)->fxxMLInfo))
#define TOutlineNameID_IsCaseSensitive(self) (TxxMLInfo_IsCaseSensitive((self)->fxxMLInfo))
#define TOutlineNameID_IsHTML(self) (TxxMLInfo_IsHTML((self)->fxxMLInfo))
#define TOutlineNameID_DoesUseXMLInfo(self) (TxxMLInfo_DoesUseXMLInfo((self)->fxxMLInfo))

#define TOutlineNameID_MatchByTKID(self, tkid, st, el) TOutlineNameID_MatchByX((self), slim_nil, (tkid), (st), (el))
#define TOutlineNameID_MatchBySS(self, s, len, st, el) ((s) ? TOutlineNameID_MatchByX((self), (s), (len), (st), (el)) : slim_false)

#define TOutlineNameID_LockElement(self, ss) ((*(self)->fxxMLInfo->fLockElementProc)((self)->fxxMLInfo, &(self)->fNameItem, (ss)))
#define TOutlineNameID_UnlockElement(self) ((*(self)->fxxMLInfo->fUnlockElementProc)((self)->fxxMLInfo, &(self)->fNameItem))
#define TOutlineNameID_LockAttribute(self, ss) ((*(self)->fxxMLInfo->fLockAttrProc)((self)->fxxMLInfo, &(self)->fNameItem, (ss)))
#define TOutlineNameID_UnlockAttribute(self) ((*(self)->fxxMLInfo->fUnlockAttrProc)((self)->fxxMLInfo, &(self)->fNameItem))

#define TOutlineItem_IsElement(item) (((TOutlineItem_Object*)(item))->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT)

/*
 * OutlineAttribute
 */

#define TOutlineAttributes_GetItem(self, i) (&(self)->fList[(i)])
#define TOutlineAttributes_AppendItem(self,ol,id,val,len,flag) TOutlineAttributes_AppendItemX((self),(ol),(id),(slim_opaque)(val),(len),slim_false,(flag))

/*
 * TOutlineAttributesWriter
 */

#define TOutlineAttributesWriter_AppendItem(self,id,val,len,flag) TOutlineAttributesWriter_AppendItemX((self),(id),(slim_opaque)(val),(len),slim_false,(flag))

/*
 * TOutlineAttributesReader
 */

#define TOutlineAttributesReader_CurrentPrefixInfo(self) ((self)->fPrefixInfo)

#define SLIM_OUTLINE_TEXTFLAG_NONE	0x00000000
#define SLIM_OUTLINE_TEXTFLAG_PRE	0x00000001
#define SLIM_OUTLINE_TEXTFLAG_TAB	0x00000002
#define SLIM_OUTLINE_TEXTFLAG_CDATA	0x00000004

#define TOutlineItem_Element_Tidy(self,in_outline)	(TOutlineItem_SimpleElement_Tidy((TOutlineItem_SimpleElement *)(self),(in_outline)))
#define TPageOutline_WritePreContentString(self, s, len, oo, ol) TPageOutline_WriteContentStringX((self), (s), (len), SLIM_OUTLINE_TEXTFLAG_PRE, (oo), (ol))
#define TPageOutline_WriteContentString(self, s, len, oo, ol) TPageOutline_WriteContentStringX((self), (s), (len), SLIM_OUTLINE_TEXTFLAG_NONE, (oo), (ol))

#define SLIM_OUTLINE_CATTEXT_ZAP 0x00000001
#define SLIM_OUTLINE_CATTEXT_SQUEEZE 0x00000002

#define TPageOutline_CatTextChildrenZap(self, pix, os, ol) TPageOutline_CatTextChildren((self),(pix),(os),(ol),SLIM_OUTLINE_CATTEXT_ZAP)
#define TPageOutline_CatTextChildrenZapSqueeze(self, pix, os, ol) TPageOutline_CatTextChildren((self),(pix),(os),(ol),SLIM_OUTLINE_CATTEXT_ZAP|SLIM_OUTLINE_CATTEXT_SQUEEZE)

#define TPageOutline_FindAncestorElementByTKID(self, pix, tkid, st, op) TPageOutline_FindAncestorElementByX((self), (pix), slim_nil, (tkid), (st), (op), slim_true)
#define TPageOutline_FindAncestorElementBySS(self, pix, s, len, st, op) ((s) ? TPageOutline_FindAncestorElementByX((self), (pix), (s), (len), (st), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantElementByTKID(self, pix, tkid, st, op) TPageOutline_FindDescendantElementByX((self), (pix), slim_nil, (tkid), (st), (op), slim_false)
#define TPageOutline_FindDescendantElementBySS(self, pix, s, len, st, op) ((s) ? TPageOutline_FindDescendantElementByX((self), (pix), (s), (len), (st), (op), slim_false) : slim_false)


#define TPageOutline_FindAttributeByTKID(self, pix, tkid, st, of, ol) TPageOutline_FindAttributeByX((self), (pix), slim_nil, (tkid), (st), (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindAttributeBySS(self, pix, s, len, st, of, ol) ((s) ? TPageOutline_FindAttributeByX((self), (pix), (s), (len), (st), (of), (ol), slim_nil, slim_nil, slim_nil) : slim_false)

#define TPageOutline_FindElementAttributeByTKID(self, pix, tkid, st, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), slim_nil, (tkid), (st), (of), (ol))
#define TPageOutline_FindElementAttributeBySS(self, pix, s, len, st, of, ol) ((s) ? TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), (st), (of), (ol)) : slim_false)

/*
 * OutlineGroupedElem
 */

#define TPageOutline_FindNamedElemCIListByFS(self, fs) TPageOutline_FindGroupedElemListByFS((self), &(self)->fNamedElemCIHash, (fs))
#define TPageOutline_FindNamedElemCSListByFS(self, fs) TPageOutline_FindGroupedElemListByFS((self), &(self)->fNamedElemCSHash, (fs))
#define TPageOutline_FindClassedElemCIListByFS(self, fs) TPageOutline_FindGroupedElemListByFS((self), &(self)->fClassedElemCIHash, (fs))
#define TPageOutline_FindClassedElemCSListByFS(self, fs) TPageOutline_FindGroupedElemListByFS((self), &(self)->fClassedElemCSHash, (fs))

#define TPageOutline_FindNamedElemCIListBySS(self, ss) TPageOutline_FindGroupedElemListBySS((self), &(self)->fNamedElemCIHash, (ss))
#define TPageOutline_FindNamedElemCSListBySS(self, ss) TPageOutline_FindGroupedElemListBySS((self), &(self)->fNamedElemCSHash, (ss))
#define TPageOutline_FindClassedElemCIListBySS(self, ss) TPageOutline_FindGroupedElemListBySS((self), &(self)->fClassedElemCIHash, (ss))
#define TPageOutline_FindClassedElemCSListBySS(self, ss) TPageOutline_FindGroupedElemListBySS((self), &(self)->fClassedElemCSHash, (ss))

#define SLIM_OLGREL_SRC_ID				0x0001
#define SLIM_OLGREL_SRC_NAME			0x0002
#define SLIM_OLGREL_SRC_CLASS			0x0004

#define SLIM_OLGREL_FLAG_DESTANCHOR		0x0001
#define SLIM_OLGREL_FLAG_CONTROL		0x0002

#define SLIM_OLGREL_FIND_SELF			0x00000001
#define SLIM_OLGREL_FIND_PRECSIBLING	0x00000002
#define SLIM_OLGREL_FIND_ANCESTOR		0x00000004
#define SLIM_OLGREL_FIND_DESCENDANT		0x00000008

#define SLIM_OLGREL_FIND_ANY			0xffffffff


SLIM_END_C_LINKAGE

#endif
