/*
	attrstr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_ATTRSTR_H_PRIVATE
#define SLIM_ATTRSTR_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*                   */
/* attributed string */
/*                   */
#define String_AttributeListInitialize(list) 				(TSpecList_Initialize((list), sizeof(TStringAttribute)))
#define String_AttributeListFinalize(list)				{TSpecList_Finalize((list));}
#define String_AttributeListMakeEmpty(list)				{TSpecList_MakeEmpty((list));}
#define String_AttributeListIsEmpty(list)					(TSpecList_IsEmpty((list)))
#define String_AttributeListLength(list)					(TSpecList_Length((list)))
#define String_AttributeListFirst(list)					(TSpecList_First((list)))
#define String_AttributeListLast(list)					(TSpecList_Last((list)))
#define String_AttributeListNext(list, pix)					(TSpecList_Next((list),(pix)))
#define String_AttributeListPrev(list, pix)					(TSpecList_Prev((list),(pix)))
#define String_AttributeListNth(list, n)					(TSpecList_Nth((list), (n)))
#define String_AttributeListLockItem(list, pix)			((TStringAttribute *)(TSpecList_LockItem((list), (pix))))
#define String_AttributeListUnlockItem(list, pix)			(TSpecList_UnlockItem((list), (pix)))
#define String_AttributeListLocateItem(list, pix)			((TStringAttribute *)(TSpecList_LocateItem((list), (pix))))
#define String_AttributeListUnlocateItem(list, pix)		(TSpecList_UnlocateItem((list), (pix)))
#define String_AttributeListPrepend(list, item)			(TSpecList_Prepend((list), (item)))
#define String_AttributeListInsertBefore(list, pix, item)	(TSpecList_InsertBefore((list), (pix), (item)))
#define String_AttributeListInsertAfter(list, pix, item)	(TSpecList_InsertAfter((list), (pix), (item)))
#define String_AttributeListAppend(list, item)			(TSpecList_Append((list), (item)))
#define String_AttributeListRemove(list, pix)				(TSpecList_Remove((list), (pix)))
#define String_AttributeListBeginVisit(list, pix, visit)	(TSpecList_BeginVisit((list), (pix), (visit)))
#define String_AttributeListEndVisit(list, visit)			(TSpecList_EndVisit((list), (visit)))
#define String_AttributeListVisitAt(list, pix, visit)		((TStringAttribute *)(TSpecList_VisitAt((list), (pix), (visit))))
#define String_AttributeListVisitFirst(list, visit)		((TStringAttribute *)(TSpecList_VisitFirst((list), (visit))))
#define String_AttributeListVisitNext(list, visit)		((TStringAttribute *)(TSpecList_VisitNext((list), (visit))))

#define TAttributedString_TString(self)   (String_NewTS((self)->fString))
#define TAttributedString_Lock(self)      (TString_Lock((self)->fString))
#define TAttributedString_Unlock(self)    (TString_Unlock((self)->fString))
#define TAttributedString_Locate(self)    (TString_Locate((self)->fString))
#define TAttributedString_Unlocate(self)  (TString_Unlocate((self)->fString))
#define TAttributedString_Length(self)    (TString_Length((self)->fString))

#define SLIM_STRING_ATTRIBUTE_DEFAULT		((TAttributedStringAttr)0)
#define SLIM_STRING_ATTRIBUTE_ANON			((TAttributedStringAttr)0xffffffff)
#define SLIM_STRING_ATTRIBUTE_STYLE_MASK	((TAttributedStringAttr)0xff000000)
#define SLIM_STRING_ATTRIBUTE_COLOR_MASK	((TAttributedStringAttr)0x00ffffff)	/* Ugh!: ALPHA color is not supported. */
#define SLIM_STRING_ATTRIBUTE_NOMASK		((TAttributedStringAttr)0x00000000)
#define SLIM_STRING_ATTRIBUTE_ALLMASK		SLIM_STRING_ATTRIBUTE_ANON

#define SLIM_STRING_ATTRIBUTE_STYLE_NONE		0
#define SLIM_STRING_ATTRIBUTE_STYLE_UNDERLINE	1
#define SLIM_STRING_ATTRIBUTE_STYLE_STRIKEOUT	2
#define SLIM_STRING_ATTRIBUTE_STYLE_BOLD		4
#define SLIM_STRING_ATTRIBUTE_STYLE_ITALIC		8

#define SLIM_STRING_ATTRIBUTE(color, style) (TAttributedStringAttr)(((color) & 0x00ffffff) | (((style) & 0x7f) << 24))
#define	SLIM_STRING_ATTRIBUTE_STYLE(a) (((slim_int)(a) & 0xff000000) >> 24)
#define	SLIM_STRING_ATTRIBUTE_COLOR(a) ((slim_int)(a) & 0x00ffffff)

#ifdef SLIM_CONFIG_DEBUG
void TAttributedString_DebugDump(TAttributedString *self);
#endif
slim_bool TAttributedString_Initialize(TAttributedString *self);
slim_bool TAttributedString_InitSS(TAttributedString *self, slim_char *in_str, slim_int in_len, TAttributedStringAttr in_attr);
slim_bool TAttributedString_InitCS(TAttributedString *self, slim_char *in_str, TAttributedStringAttr in_attr);
slim_bool TAttributedString_InitTS(TAttributedString *self, TString in_ts, TAttributedStringAttr in_attr);
void TAttributedString_Finalize(TAttributedString *self);
void TAttributedString_SetSS(TAttributedString *self, slim_char *in_str, slim_int in_len, TAttributedStringAttr in_attr);
void TAttributedString_SetCS(TAttributedString *self, slim_char *in_str, TAttributedStringAttr in_attr);
void TAttributedString_SetTS(TAttributedString *self, TString in_str, TAttributedStringAttr in_attr);
void TAttributedString_OverrideAttribute(TAttributedString *self, slim_int in_start, slim_int in_length, TAttributedStringAttr in_attr, TAttributedStringAttr in_mask);
TAttributedStringAttr TAttributedString_Attribute(TAttributedString *self, slim_int in_pos);
TAttributedStringAttr TAttributedString_AttributeSegment(TAttributedString *self, slim_int in_pos, slim_int *out_start, slim_int *out_len);
slim_int TAttributedString_InsertSS(TAttributedString *self, slim_int in_pos, slim_char *in_str, slim_int in_len, TAttributedStringAttr in_attr);
slim_int TAttributedString_InsertCS(TAttributedString *self, slim_int in_pos, slim_char *in_str, TAttributedStringAttr in_attr);
slim_int TAttributedString_InsertTS(TAttributedString *self, slim_int in_pos, TString in_str, TAttributedStringAttr in_attr);
slim_int TAttributedString_InsertASS(TAttributedString *self, slim_int in_pos, TAttributedString *in_as, slim_int in_len);
slim_int TAttributedString_InsertAS(TAttributedString *self, slim_int in_pos, TAttributedString *in_as);
void TAttributedString_Splice(TAttributedString *self, slim_int in_pos, slim_int in_len);
void TAttributedString_Substr(TAttributedString *self, slim_int in_pos, slim_int in_len, TAttributedString *out_str);
slim_bool TAttributedString_SegmentBeginVisit(TAttributedString *self, TAttributedStringSegment *out_seg);
void TAttributedString_SegmentVisitFirst(TAttributedStringSegment *inout_seg);
void TAttributedString_SegmentVisitNext(TAttributedStringSegment *inout_seg);
void TAttributedString_SegmentVisitOffset(TAttributedStringSegment *inout_seg, slim_int in_off);
void TAttributedString_SegmentEndVisit(TAttributedString *self, TAttributedStringSegment *in_seg);

SLIM_END_C_LINKAGE
#endif
