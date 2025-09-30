/*
	rdf.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_RDF_H_PRIVATE
#define SLIM_WWW_RDF_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM TRDFElementInfo cSlim_Token_RDFEL_UNKNOWN;
#define SLIM_TOKEN_RDFEL_UNKNOWN ((TRDFElementInfo *)&cSlim_Token_RDFEL_UNKNOWN)
#define SLIM_TOKEN_RDFAT_UNKNOWN ((TRDFElementInfo *)&cSlim_Token_RDFEL_UNKNOWN)
#define SLIM_TKID_RDFEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_RDFAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN


#define TOutlineNameID_IsRDF(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_RDF)
#define TOutlineItem_IsRDFElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsRDF(&(item)->uElement.fNameID))

#define TOutlineNameID_ToRDFElementInfo(self)	TOutlineNameID_ToRDFElementInfoX((self), slim_nil)
#define TOutlineItem_GetRDFElementInfo(self)	TOutlineItem_GetRDFElementInfoX((self), slim_nil)

#define TPageOutline_FindRDFElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_RDF, (op), (a))
#define TPageOutline_FindAncestorRDFElementByTKID(self, pix, tkid, op) TPageOutline_FindRDFElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorRDFElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindRDFElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantRDFElementByTKID(self, pix, tkid, op) TPageOutline_FindRDFElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantRDFElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindRDFElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindRDFAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_RDF, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindRDFAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindRDFAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindRDFAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindRDFAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindRDFElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_RDF, (of), (ol))
#define TPageOutline_FindRDFElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindRDFElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindRDFElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindRDFElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

SLIM_END_C_LINKAGE

#endif
