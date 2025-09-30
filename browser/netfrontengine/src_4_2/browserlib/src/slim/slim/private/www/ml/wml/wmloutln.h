/*
	wmloutln.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_OUTLINE_H_PRIVATE
#define SLIM_WWW_WML_OUTLINE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define TOutlineNameID_IsWML(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_WML)
#define TOutlineItem_IsWMLElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsWML(&(item)->uElement.fNameID))

#define TOutlineNameID_ToWMLElementInfo(self)	TOutlineNameID_ToWMLElementInfoX((self), slim_nil)
#define TOutlineItem_GetWMLElementInfo(self)	TOutlineItem_GetWMLElementInfoX((self), slim_nil)

#define TPageOutline_FindWMLElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_WML, (op), (a))
#define TPageOutline_FindAncestorWMLElementByTKID(self, pix, tkid, op) TPageOutline_FindWMLElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorWMLElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindWMLElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantWMLElementByTKID(self, pix, tkid, op) TPageOutline_FindWMLElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantWMLElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindWMLElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindWMLAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_WML, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindWMLAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindWMLAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindWMLAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindWMLAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindWMLElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_WML, (of), (ol))
#define TPageOutline_FindWMLElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindWMLElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindWMLElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindWMLElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

SLIM_END_C_LINKAGE
#endif
