/*
	attrstr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_ATTRSTR_H
#define SLIM_ATTRSTR_H

SLIM_BEGIN_C_LINKAGE

/*
 * AttributedString
 */

typedef TSpecList TStringAttributeList;
typedef TListVisit TStringAttributeListVisit;

struct TAttributedString_ {
    TString fString;
    TStringAttributeList fAttributes;
};
typedef struct TAttributedString_ TAttributedString;

typedef slim_opaque TAttributedStringAttr;

struct TStringAttribute_ {
	slim_int fLen;
	TAttributedStringAttr fAttr;
};
typedef struct TStringAttribute_ TStringAttribute;

struct TAttributedStringSegment_ {
    slim_char *fBuf;
    slim_int fBufLen;
    slim_int fOffset;
    slim_int fLength;
    TAttributedStringAttr fAttr;
    TStringAttributeList fList;
    TStringAttributeListVisit fVisit;
    TStringAttribute *fIAttr;
};
typedef struct TAttributedStringSegment_ TAttributedStringSegment;

SLIM_END_C_LINKAGE
#endif
