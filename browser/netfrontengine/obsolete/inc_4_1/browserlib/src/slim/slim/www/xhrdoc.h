/*
	xhrdoc.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_XHRDOC_H
#define SLIM_XHRDOC_H

SLIM_BEGIN_C_LINKAGE

struct TXHRParserClass_ {
	TXMLContentParserClass fBase;
};
typedef struct TXHRParserClass_ TXHRParserClass;

struct TXHRDocumentClass_ {
	TNetDocClass fNetDocClass;
	TNetDocChainClass fNetDocChainClass;
	TNetDocProcessorClass fNetDocProcessorClass;
	TNetDocEvaluator fNetDocEvaluator;
	TXHRParserClass fXHRParserClass;
};
typedef struct TXHRDocumentClass_ TXHRDocumentClass;

struct TXHRDocument_ {
	TXHRDocumentClass fClass;
	TContent fContent;
	TNetDocChain fNetDocChain;
};
typedef struct TXHRDocument_ TXHRDocument;

SLIM_END_C_LINKAGE

#endif
