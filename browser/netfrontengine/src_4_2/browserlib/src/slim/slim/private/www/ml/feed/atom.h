/*
	atom.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_ATOM_H_PRIVATE
#define SLIM_WWW_ATOM_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM TAtomElementInfo cSlim_Token_ATOMEL_UNKNOWN;
extern SLIM_ROM TAtomAttrInfo cSlim_Token_ATOMAT_UNKNOWN;
#define SLIM_TOKEN_ATOMEL_UNKNOWN ((TAtomElementInfo *)&cSlim_Token_ATOMEL_UNKNOWN)
#define SLIM_TOKEN_ATOMAT_UNKNOWN ((TAtomAttrInfo *)&cSlim_Token_ATOMAT_UNKNOWN)
#define SLIM_TKID_ATOMEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_ATOMAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN


#define TOutlineNameID_IsAtom(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_ATOM)
#define TOutlineItem_IsAtomElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsAtom(&(item)->uElement.fNameID))

#define TOutlineNameID_ToAtomElementInfo(self)	TOutlineNameID_ToAtomElementInfoX((self), slim_nil)
#define TOutlineItem_GetAtomElementInfo(self)	TOutlineItem_GetAtomElementInfoX((self), slim_nil)

#define TPageOutline_FindAtomElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_ATOM, (op), (a))
#define TPageOutline_FindAncestorAtomElementByTKID(self, pix, tkid, op) TPageOutline_FindAtomElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorAtomElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindAtomElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantAtomElementByTKID(self, pix, tkid, op) TPageOutline_FindAtomElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantAtomElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindAtomElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindAtomAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_ATOM, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindAtomAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindAtomAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindAtomAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindAtomAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindAtomElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_ATOM, (of), (ol))
#define TPageOutline_FindAtomElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindAtomElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindAtomElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindAtomElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

SLIM_END_C_LINKAGE

#endif
