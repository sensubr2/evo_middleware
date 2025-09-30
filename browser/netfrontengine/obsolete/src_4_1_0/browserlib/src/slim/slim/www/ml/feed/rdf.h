/*
	rdf.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_RDF_H
#define SLIM_WWW_RDF_H

SLIM_BEGIN_C_LINKAGE

/* RDF element */

struct TRDFElementInfo_ {
	TToken fBase;
};
typedef struct TRDFElementInfo_ TRDFElementInfo;

/* RDF parser */

struct TRDFParserClass_ {
	TXMLContentParserClass fBase;
};
typedef struct TRDFParserClass_ TRDFParserClass;

typedef TXMLContentParser TRDFParser;

SLIM_END_C_LINKAGE

#endif
