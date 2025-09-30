/*
	xmlparse.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_XML_PARSE_H_PRIVATE
#define SLIM_WWW_XML_PARSE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define TXMLContentParser_PageOutline(self) ((self)->fBase.fPageOutline)
#define TXMLContentParser_ContentStringLen(self) (TXMLContentParser_PageOutline(self))->fContentStringLen
#define TXMLContentParser_WritePreContentString(self, off, len) (TPageOutline_WritePreContentString(TXMLContentParser_PageOutline(self), (off), (len)))
#define TXMLContentParser_LockItem(self, pix) (TPageOutline_LockItem(TXMLContentParser_PageOutline(self), (pix)))
#define TXMLContentParser_UnlockItem(self, pix) (TPageOutline_UnlockItem(TXMLContentParser_PageOutline(self), (pix)))
#define TXMLContentParser_LocateItem(self, pix) (TPageOutline_LocateItem(TXMLContentParser_PageOutline(self), (pix)))
#define TXMLContentParser_UnlocateItem(self, pix) (TPageOutline_UnlocateItem(TXMLContentParser_PageOutline(self), (pix)))

#define TXMLContentParser_ParentItem(self, pix) (TPageOutline_ParentItem(TXMLContentParser_PageOutline(self), (pix)))
#define TXMLContentParser_SetReadable(self, pix, dir) TPageOutline_SetReadable(TXMLContentParser_PageOutline(self), (pix), dir)
#define TXMLContentParser_NewOutlineAttributes(self, len) TPageOutline_NewOutlineAttributes(TXMLContentParser_PageOutline(self), (len))
#define TXMLContentParser_NewAndHandleSAXParseException(self, type, id) TXMLReader_NewAndHandleSAXParseException(&(self)->fXMLReader.fBase, (type), (id))
#define TXMLContentParser_NormalizeTextChildren(self, elem) TPageOutline_NormalizeTextChildren(TXMLContentParser_PageOutline(self), (elem))
#define TXMLContentParser_AppendText(self, elem, s, len, flag) TPageOutline_AppendText(TXMLContentParser_PageOutline(self), (elem), (s), (len), (flag), -1)
#define TXMLContentParser_AppendNBSPText(self, elem, s, len) TPageOutline_AppendNBSPText(TXMLContentParser_PageOutline(self), (elem), (s), (len), -1)
#define TXMLContentParser_AppendSHYText(self, elem, s, len) TPageOutline_AppendSHYText(TXMLContentParser_PageOutline(self), (elem), (s), (len), -1)
#define TXMLContentParser_AppendComment(self, elem, s, len) TPageOutline_AppendComment(TXMLContentParser_PageOutline(self), (elem), (s), (len), -1)
#define TXMLContentParser_AppendCDATASection(self, elem, s, len) TPageOutline_AppendCDATASection(TXMLContentParser_PageOutline(self), (elem), (s), (len), SLIM_OUTLINE_TEXTFLAG_PRE, -1)
#define TXMLContentParser_AppendPI(self, elem, target_s, target_len, data_s, data_len) TPageOutline_AppendPI(TXMLContentParser_PageOutline(self), (elem), (target_s), (target_len), (data_s), (data_len), -1)

#define TXMLContentParser_Class(self) ((TXMLContentParserClass *)(self)->fBase.fClass)
#define TXMLContentParser_PageOutline(self) ((self)->fBase.fPageOutline)
#define TXMLCpntentParser_FindElementInfoBySS(self,s,len) ((TXMLContentElementInfo *)TxxMLSchema_FindElementBySS((self)->fDefaultSchema,(s),(len)))
#define TXMLContentParser_FindAttrInfoBySS(self,s,len) ((TXMLContentAttrInfo *)TxxMLSchema_FindAttrBySS((self)->fDefaultSchema,(s),(len)))
#define TXMLContentParser_FindAttrInfoByX(self,es,eli,as,ali) ((TXMLContentAttrInfo *)TxxMLSchema_FindAttrByX((self)->fDefaultSchema,(es),(eli),(as),(ali)))
#define TXMLContentParser_FindAttrInfoByIDSS(self,ei,as,al) (!(as) ? (TXMLContentAttrInfo *)slim_nil : TXMLContentParser_FindAttrInfoByX((self),slim_nil,(ei),(as),(al)))

/* parser flags */
#define SLIM_XMLCNTPARSER_FLAG_DONE				0x00000001
#define SLIM_XMLCNTPARSER_FLAG_ERR_SYNTAX		0x00000002
#define SLIM_XMLCNTPARSER_FLAG_ERR_NOMEM		0x00000004
#define SLIM_XMLCNTPARSER_FLAG_ERR_PARSER		0x00000008

#define SLIM_XMLCNTPARSER_FLAG_IN_REFERENCE		0x00000010
#define SLIM_XMLCNTPARSER_FLAG_IN_CDATA			0x00000020
#define SLIM_XMLCNTPARSER_FLAG_XML_TEXT			0x00000040

#define SLIM_XMLCNTPARSER_FLAG_ERRORMASK	( \
	SLIM_XMLCNTPARSER_FLAG_ERR_SYNTAX	| \
	SLIM_XMLCNTPARSER_FLAG_ERR_NOMEM	| \
	SLIM_XMLCNTPARSER_FLAG_ERR_PARSER	\
	)

/* entities */
#define SLIM_XMLCNTPARSER_USE_HTMLENTITIES		0x00000001
#define SLIM_XMLCNTPARSER_USE_NBSP				0x00000002
#define SLIM_XMLCNTPARSER_USE_SHY				0x00000004

SLIM_END_C_LINKAGE

#endif
