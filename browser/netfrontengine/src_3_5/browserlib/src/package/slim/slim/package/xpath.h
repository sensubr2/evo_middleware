/*
	xpath.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/slim/package/xpath.h 14    05/12/28 12:03 Someya $ */

#ifndef SLIM_WWW_XPATH_H
#define SLIM_WWW_XPATH_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_XPATHEXPR_TYPE_CURRENT,
	SLIM_XPATHEXPR_TYPE_SELF,
	SLIM_XPATHEXPR_TYPE_CHILD,
	SLIM_XPATHEXPR_TYPE_DESCENDANT,
	SLIM_XPATHEXPR_TYPE_PARENT,
	SLIM_XPATHEXPR_TYPE_ANCESTOR,
	SLIM_XPATHEXPR_TYPE_NOT_ANCESTOR
};

enum {
	SLIM_XPATHEXPR_SUBTYPE_ELEMENT = -1,
	SLIM_XPATHEXPR_SUBTYPE_TEXT = 0,
	SLIM_XPATHEXPR_SUBTYPE_CSS,
	SLIM_XPATHEXPR_SUBTYPE_TRUE,
	SLIM_XPATHEXPR_SUBTYPE_FALSE
};

typedef struct TXPathExpr_ TXPathExpr;
struct TXPathExpr_ {
	slim_int fType;
	slim_int fSubType;
	slim_bool fNOT;
	slim_opaque fData;
	slim_int fOR;
	slim_int fAND;
};

typedef struct TXPathPattern_ TXPathPattern;
struct TXPathPattern_ {
	slim_int fSteps;
	TXPathExpr *fExpr;
};

typedef struct TXPathProcessor_ TXPathProcessor;
struct TXPathProcessor_ {
	TXPathPattern *fPattern;
	TPageDepot *fPageDepot;
	TPageOutline *fPageOutline;
	slim_pix fCurrentNode;
};

slim_bool TXPathProcessor_IsMatchNode(TXPathProcessor *self, slim_pix in_pix);
void TXPathProcessor_Initialize(TXPathProcessor *self, TXPathPattern *in_pattern, TPageOutline *in_outline, TPageDepot *in_depot);
void TXPathProcessor_Finalize(TXPathProcessor *self);

SLIM_END_C_LINKAGE
#endif
