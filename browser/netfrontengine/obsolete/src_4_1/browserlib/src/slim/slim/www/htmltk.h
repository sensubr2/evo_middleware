/*
	htmltk.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_HTML_TOKEN_H
#define SLIM_WWW_HTML_TOKEN_H

SLIM_BEGIN_C_LINKAGE

struct THTMLElementInfo_ {
	TToken fBase;	/* must be the first field */
	slim_int fParserType;
	slim_int fFlag;
	slim_int fDOMIFType;
};
typedef struct THTMLElementInfo_ THTMLElementInfo;

struct THTMLAttrInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct THTMLAttrInfo_ THTMLAttrInfo;

SLIM_END_C_LINKAGE
#endif
