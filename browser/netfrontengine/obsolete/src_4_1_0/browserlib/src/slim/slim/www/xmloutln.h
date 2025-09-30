/*
	xmloutln.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_XMLOUTLN_H
#define SLIM_WWW_XMLOUTLN_H

SLIM_BEGIN_C_LINKAGE

struct TXMLElementInfo_ {
	TToken fBase;
};
typedef struct TXMLElementInfo_ TXMLElementInfo;

struct TXMLAttrInfo_ {
	TToken fBase;
};
typedef struct TXMLAttrInfo_ TXMLAttrInfo;

struct TXMLNSElementInfo_ {
	TToken fBase;
};
typedef struct TXMLNSElementInfo_ TXMLNSElementInfo;

struct TXMLNSAttrInfo_ {
	TToken fBase;
};
typedef struct TXMLNSAttrInfo_ TXMLNSAttrInfo;

SLIM_END_C_LINKAGE

#endif
