/*
	xmlparse.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_XML_PARSE_H
#define SLIM_WWW_XML_PARSE_H

SLIM_BEGIN_C_LINKAGE

typedef struct TXMLContentParserClass_ TXMLContentParserClass;
typedef struct TXMLContentParser_ TXMLContentParser;

typedef slim_int (*XMLContentParser_NotifyStartElementProc)(TXMLContentParser *self, slim_pix in_parent_pix, TOutlineNameID *in_nameid, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_pix in_attr_pix, slim_int in_offset);
typedef slim_int (*XMLContentParser_NotifyEndElementProc)(TXMLContentParser *self, slim_pix in_parent_pix, slim_pix in_pix);

struct TXMLContentParserClass_ {
	TContentParserClass fBase;
	TXMLErrorHandlerClass fErrorHandlerClass;
	TXMLContentHandlerClass fContentHandlerClass;
	TXMLLexicalHandlerClass fLexicalHandlerClass;
	TTextXMLReaderClass *fXMLReaderClass;
	XMLTokenizeModule_HandleTokenProc fTextXMLHandleTokenProc;
	XMLContentParser_NotifyStartElementProc fNotifyStartElementProc;
	XMLContentParser_NotifyEndElementProc fNotifyEndElementProc;
};

struct TXMLContentParser_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_int fEntityFlag;
	TTextXMLReader fXMLReader;
	TXMLReaderInput fInput;
	TXMLContentHandler fContentHandler;
	TXMLErrorHandler fErrorHandler;
	TXMLLexicalHandler fLexicalHandler;
	TxxMLSchema *fDefaultSchema;

	/* context */
	slim_pix fCurrentElement;
	slim_int fElementsDepth;

	TxxToken *fToken;
	slim_int fRefChar;

	slim_int fXMLTextStartOffset;
	slim_int fXMLTextStartDepth;
};

SLIM_END_C_LINKAGE

#endif
