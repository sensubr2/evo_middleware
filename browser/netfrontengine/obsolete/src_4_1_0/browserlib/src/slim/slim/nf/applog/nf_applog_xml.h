/*
	public / nf_applog_xml.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef NF_APPLOG_XML_H_PUBLIC
#define NF_APPLOG_XML_H_PUBLIC

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

typedef TTree TAppLogXMLTree;

struct TAppLogXMLParserClass_ {
	TXMLTokenizerClass fTokenizerClass;
	TTextXMLReaderClass fReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
};
typedef struct TAppLogXMLParserClass_ TAppLogXMLParserClass;

struct TAppLogXMLParser_ {
	TAppLogXMLParserClass *fClass;
	slim_int fState;
	TAppLogXMLTree *fAppLogXMLTree;
	TFixedString fEmptyNSURI;
	slim_pix fBranchPix;
	slim_pix fEntryRootPix;
	TTextXMLReader fReader;
	TXMLReaderInput fReaderInput;
	TXMLContentHandler fContentHandler;
};
typedef struct TAppLogXMLParser_ TAppLogXMLParser;

SLIM_END_C_LINKAGE

#endif/*NF_APPLOG_XML_H_PUBLIC*/
