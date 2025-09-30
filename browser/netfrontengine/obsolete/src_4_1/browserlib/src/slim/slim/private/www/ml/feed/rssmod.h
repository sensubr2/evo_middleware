/*
	rssmod.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_RSS_MODULES_H_PRIVATE
#define SLIM_WWW_RSS_MODULES_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM TDCElementInfo cSlim_Token_DCEL_UNKNOWN;
extern SLIM_ROM TxxMLAttrInfo cSlim_Token_DCAT_UNKNOWN;
extern SLIM_ROM TSynElementInfo cSlim_Token_SYNEL_UNKNOWN;
extern SLIM_ROM TxxMLAttrInfo cSlim_Token_SYNAT_UNKNOWN;
extern SLIM_ROM TContElementInfo cSlim_Token_CONTEL_UNKNOWN;
extern SLIM_ROM TxxMLAttrInfo cSlim_Token_CONTAT_UNKNOWN;
#define SLIM_TOKEN_DCEL_UNKNOWN ((TDCElementInfo *)&cSlim_Token_DCEL_UNKNOWN)
#define SLIM_TOKEN_DCAT_UNKNOWN ((TxxMLAttrInfo *)&cSlim_Token_DCAT_UNKNOWN)
#define SLIM_TOKEN_SYNEL_UNKNOWN ((TSynElementInfo *)&cSlim_Token_SYNEL_UNKNOWN)
#define SLIM_TOKEN_SYNAT_UNKNOWN ((TxxMLAttrInfo *)&cSlim_Token_SYNAT_UNKNOWN)
#define SLIM_TOKEN_CONTEL_UNKNOWN ((TContElementInfo *)&cSlim_Token_CONTEL_UNKNOWN)
#define SLIM_TOKEN_CONTAT_UNKNOWN ((TxxMLAttrInfo *)&cSlim_Token_CONTAT_UNKNOWN)
#define SLIM_TKID_DCEL_UNKNOWN SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_DCAT_UNKNOWN SLIM_TKID_xxMLAT_UNKNOWN
#define SLIM_TKID_SYNEL_UNKNOWN SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_SYNAT_UNKNOWN SLIM_TKID_xxMLAT_UNKNOWN
#define SLIM_TKID_CONTEL_UNKNOWN SLIM_TKID_xxMLEL_UNKNOWN
#define SLIM_TKID_CONTAT_UNKNOWN SLIM_TKID_xxMLAT_UNKNOWN

/* dublin core module */

#define TOutlineNameID_IsDC(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_DUBLIN_CORE)
#define TOutlineItem_IsDCElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsDC(&(item)->uElement.fNameID))

#define TOutlineNameID_ToDCElementInfo(self)	TOutlineNameID_ToDCElementInfoX((self), slim_nil)
#define TOutlineItem_GetDCElementInfo(self)	TOutlineItem_GetDCElementInfoX((self), slim_nil)

#define TPageOutline_FindDCElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_DUBLIN_CORE, (op), (a))
#define TPageOutline_FindAncestorDCElementByTKID(self, pix, tkid, op) TPageOutline_FindDCElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorDCElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindDCElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantDCElementByTKID(self, pix, tkid, op) TPageOutline_FindDCElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantDCElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindDCElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindDCAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_DUBLIN_CORE, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindDCAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindDCAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindDCAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindDCAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindDCElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_DUBLIN_CORE, (of), (ol))
#define TPageOutline_FindDCElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindDCElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindDCElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindDCElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

/* syndication module */

#define TOutlineNameID_IsSyn(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_SYNDICATION)
#define TOutlineItem_IsSynElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsSyn(&(item)->uElement.fNameID))

#define TOutlineNameID_ToSynElementInfo(self)	TOutlineNameID_ToSynElementInfoX((self), slim_nil)
#define TOutlineItem_GetSynElementInfo(self)	TOutlineItem_GetSynElementInfoX((self), slim_nil)

#define TPageOutline_FindSynElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_SYNDICATION, (op), (a))
#define TPageOutline_FindAncestorSynElementByTKID(self, pix, tkid, op) TPageOutline_FindSynElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorSynElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindSynElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantSynElementByTKID(self, pix, tkid, op) TPageOutline_FindSynElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantSynElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindSynElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindSynAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_SYNDICATION, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindSynAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindSynAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindSynAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindSynAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindSynElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_SYNDICATION, (of), (ol))
#define TPageOutline_FindSynElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindSynElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindSynElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindSynElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

/* content module */

#define TOutlineNameID_IsCont(self)  (TOutlineNameID_xxMLID(self) == SLIM_xxML_CONTENT)
#define TOutlineItem_IsContElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsCont(&(item)->uElement.fNameID))

#define TOutlineNameID_ToContElementInfo(self)	TOutlineNameID_ToContElementInfoX((self), slim_nil)
#define TOutlineItem_GetContElementInfo(self)	TOutlineItem_GetContElementInfoX((self), slim_nil)

#define TPageOutline_FindContElementByX(self, pix, s, len, op, a) TPageOutline_FindElementByX((self), (pix), (s), (len), SLIM_xxML_CONTENT, (op), (a))
#define TPageOutline_FindAncestorContElementByTKID(self, pix, tkid, op) TPageOutline_FindContElementByX((self), (pix), slim_nil, (tkid), (op), slim_true)
#define TPageOutline_FindAncestorContElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindContElementByX((self), (pix), (s), (len), (op), slim_true) : slim_false)
#define TPageOutline_FindDescendantContElementByTKID(self, pix, tkid, op) TPageOutline_FindContElementByX((self), (pix), slim_nil, (tkid), (op), slim_false)
#define TPageOutline_FindDescendantContElementBySS(self, pix, s, len, op) ((s) ? TPageOutline_FindContElementByX((self), (pix), (s), (len), (op), slim_false) : slim_false)
#define TPageOutline_FindContAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindAttributeByX((self), (pix), (s), (len), SLIM_xxML_CONTENT, (of), (ol), slim_nil, slim_nil, slim_nil)
#define TPageOutline_FindContAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindContAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindContAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindContAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)
#define TPageOutline_FindContElementAttributeByX(self, pix, s, len, of, ol) TPageOutline_FindElementAttributeByX((self), (pix), (s), (len), SLIM_xxML_CONTENT, (of), (ol))
#define TPageOutline_FindContElementAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindContElementAttributeByX((self), (pix), slim_nil, (tkid), (of), (ol))
#define TPageOutline_FindContElementAttributeBySS(self, pix, s, len, of, ol) ((s) ? TPageOutline_FindContElementAttributeByX((self), (pix), (s), (len), (of), (ol)) : slim_false)

SLIM_END_C_LINKAGE

#endif
