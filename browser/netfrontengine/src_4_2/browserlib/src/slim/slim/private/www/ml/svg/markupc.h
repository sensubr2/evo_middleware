/*
	markupc.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef SLIM_WWW_MARKUPC_H_PRIVATE
#define SLIM_WWW_MARKUPC_H_PRIVATE

#include <slim/libcore.h>
#include <slim/libwww.h> /* for TPageOutline, etc */
#include <slim/private/www/ml/svg/svgkw.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * markupc.h is collection of
 * wrappers in
 * markup modules like TPageOutline, TxxMLSchema, etc.
 *
 */

typedef TxxMLInfo TMarkupInfo;
#define TMarkupInfo_DoesUseFS(self) TxxMLInfo_DoesUseFS(self)
#define TMarkupInfo_InitNameIDFS(self, nameid, s, len) TOutlineNameID_FS_Init((nameid), (self), (s), (len))
#define TMarkupInfo_InitNameIDTK(self, nameid, token) TOutlineNameID_TK_Init((nameid), (self), (token))
#define TMarkupInfo_FindElementBySS(self, s, len) TxxMLSchema_FindElementBySS((self)->fDefaultSchema, (s), (len))
#define TMarkupInfo_FindAttrByIDSS(self, id, s, len) TxxMLSchema_FindAttrByIDSS((self)->fDefaultSchema, (id), (s), (len))
#define TOutlineNameID_FS(self) ((self)->fNameItem.u.FS)
#define TOutlineNameID_TK(self) ((self)->fNameItem.u.TK)
#define TOutlineNameID_TKID(self) ((self)->fNameItem.u.TK->fID)

#define TOutlineNameID_LockElementName(self, ss) TOutlineNameID_Lock(self, slim_true, ss)
#define TOutlineNameID_UnlockElementName(self) TOutlineNameID_Unlock(self, slim_true)
#define TOutlineNameID_LockAttributeName(self, ss) TOutlineNameID_Lock(self, slim_false, ss)
#define TOutlineNameID_UnlockAttributeName(self) TOutlineNameID_Unlock(self, slim_false)

#define TPageOutline_FindMarkupAttrByID(self, elm, attr_id, off, len) TPageOutline_FindAttributeByTKID((self), (elm)->fAttrPix, (attr_id), (elm)->fNameID.fxxMLInfo->fxxMLID, (off), (len))
#define TPageOutline_ContentLength(self) ((self)->fContentLen)
#define TPageOutline_NewMarkupElement(self, in_nameid, in_attr, in_offset) TPageOutline_NewElement(self, in_nameid, in_attr, in_offset) 
#define  PageOutline_MarkupInitialize(in_class) PageOutline_Initialize((in_class), slim_nil)

#define TSVGKeywordInfo_NameCS(info) SVGKeywordInfo_GetItemName((info)->fBase.fID)
#define TSVGKeywordInfo_NameLen(info) SVGKeywordInfo_GetItemNameLen((info)->fBase.fID)

#define TSVGElementInfo_NameCS(info) SVGElementInfo_GetItemName((info)->fBase.fID)
#define TSVGElementInfo_NameLen(info) SVGElementInfo_GetItemNameLen((info)->fBase.fID)

#define TXMLReaderInput_MarkupUpdate(self, s, len, of) TXMLReaderInput_Update((self), (s), (len), (eof))

#define SLIM_SVG_DOCUMENT_TEXTFLAG_DEFAULT (SLIM_OUTLINE_TEXTFLAG_NONE)
#define SLIM_SVG_DOCUMENT_TEXTFLAG_WHITE (SLIM_OUTLINE_TEXTFLAG_PRE)
#define SLIM_SVG_DOCUMENT_TEXTFLAG_PRESERVE (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_TAB)
#define SLIM_SVG_DOCUMENT_TEXTFLAG_CDATA (SLIM_OUTLINE_TEXTFLAG_PRE | SLIM_OUTLINE_TEXTFLAG_CDATA)

#define TPageOutline_MAppendDefaultText(self, pix, s, len) TPageOutline_AppendText((self), (pix), (s), (len), SLIM_SVG_DOCUMENT_TEXTFLAG_DEFAULT, -1)
#define TPageOutline_MAppendWhiteText(self, pix, s, len) TPageOutline_AppendText((self), (pix), (s), (len), SLIM_SVG_DOCUMENT_TEXTFLAG_WHITE, -1)
#define TPageOutline_MAppendPreserveText(self, pix, s, len) TPageOutline_AppendText((self), (pix), (s), (len), SLIM_SVG_DOCUMENT_TEXTFLAG_PRESERVE, -1)
#define TPageOutline_MAppendCDATAText(self, pix, s, len) TPageOutline_AppendText((self), (pix), (s), (len), SLIM_SVG_DOCUMENT_TEXTFLAG_CDATA, -1)


#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif /*SLIM_WWW_MARKUPC_H_PRIVATE*/
