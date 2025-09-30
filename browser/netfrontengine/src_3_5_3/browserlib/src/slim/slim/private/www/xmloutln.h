/*
	xmloutln.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_XMLOUTLN_H_PRIVATE
#define SLIM_WWW_XMLOUTLN_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM TXMLElementInfo cSlim_Token_XMLEL_UNKNOWN;
extern SLIM_ROM TXMLAttrInfo cSlim_Token_XMLAT_UNKNOWN;
#define SLIM_TOKEN_XMLEL_UNKNOWN ((TXMLElementInfo *)&cSlim_Token_XMLEL_UNKNOWN)
#define SLIM_TOKEN_XMLAT_UNKNOWN ((TXMLAttrInfo *)&cSlim_Token_XMLAT_UNKNOWN)
#define SLIM_TKID_XMLEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_XMLAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN

extern SLIM_ROM TXMLNSElementInfo cSlim_Token_XMLNSEL_UNKNOWN;
extern SLIM_ROM TXMLNSAttrInfo cSlim_Token_XMLNSAT_UNKNOWN;
#define SLIM_TOKEN_XMLNSEL_UNKNOWN ((TXMLNSElementInfo *)&cSlim_Token_XMLNSEL_UNKNOWN)
#define SLIM_TOKEN_XMLNSAT_UNKNOWN ((TXMLNSAttrInfo *)&cSlim_Token_XMLNSAT_UNKNOWN)
#define SLIM_TKID_XMLNSEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_XMLNSAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN

#define TOutlineNameID_IsXMLSpecialAttrs(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_XML_SPECIAL_ATTRS)
#define TOutlineNameID_IsXMLNS(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_XMLNS)

SLIM_END_C_LINKAGE

#endif
