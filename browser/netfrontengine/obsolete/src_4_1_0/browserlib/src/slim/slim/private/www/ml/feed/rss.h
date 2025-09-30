/*
	rss.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_RSS_H_PRIVATE
#define SLIM_WWW_RSS_H_PRIVATE

#include <slim/private/www/ml/feed/rssmod.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM TRSSElementInfo cSlim_Token_RSSEL_UNKNOWN;
extern SLIM_ROM TRSSAttrInfo cSlim_Token_RSSAT_UNKNOWN;
#define SLIM_TOKEN_RSSEL_UNKNOWN ((TRSSElementInfo *)&cSlim_Token_RSSEL_UNKNOWN)
#define SLIM_TOKEN_RSSAT_UNKNOWN ((TRSSAttrInfo *)&cSlim_Token_RSSAT_UNKNOWN)
#define SLIM_TKID_RSSEL_UNKNOWN	SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_RSSAT_UNKNOWN	SLIM_TKID_xxMLAT_UNKNOWN


#define TOutlineNameID_IsRSS(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_RSS)
#define TOutlineItem_IsRSSElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsRSS(&(item)->uElement.fNameID))

#define TOutlineNameID_ToRSSElementInfo(self)	TOutlineNameID_ToRSSElementInfoX((self), slim_nil)
#define TOutlineItem_GetRSSElementInfo(self)	TOutlineItem_GetRSSElementInfoX((self), slim_nil)

#define TPageOutline_FindRSSElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_RSS, (op), (a))
#define TPageOutline_FindAncestorRSSElementByTKID(self, pix, tkid, op) TPageOutline_FindRSSElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorRSSElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindRSSElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantRSSElementByTKID(self, pix, tkid, op) TPageOutline_FindRSSElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantRSSElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindRSSElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindRSSAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_RSS, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindRSSAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindRSSAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindRSSAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindRSSAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindRSSElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_RSS, (of), (ol))
#define TPageOutline_FindRSSElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindRSSElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindRSSElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindRSSElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

SLIM_END_C_LINKAGE

#endif
