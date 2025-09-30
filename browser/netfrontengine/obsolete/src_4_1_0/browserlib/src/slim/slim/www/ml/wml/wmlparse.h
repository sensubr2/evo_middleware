/*
	wmlparser.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_PARSER_H
#define SLIM_WWW_WML_PARSER_H

SLIM_BEGIN_C_LINKAGE

/*
 * WMLTokenResolver
 */

typedef struct TWMLTokenResolver_ TWMLTokenResolver;

typedef struct TWMLTokenResolverClass_ TWMLTokenResolverClass;
struct TWMLTokenResolverClass_ {
	TWBXMLTokenResolverClass fBase;
};

struct TWMLTokenResolver_ {
	TWBXMLTokenResolver fBase;
};

/*
 * WMLParser
 */
#define SLIM_WMLPARSERCLS_FLAG_IGNORE_UNKNOWNS	0x00000001
#define SLIM_WMLPARSERCLS_FLAG_OMIT_VALIDATE	0x00000002
#define SLIM_WMLPARSERCLS_FLAG_IGNORE_GRAMMARERROR	0x00000004
#define SLIM_WMLPARSERCLS_FLAG_PERMIT_INVALIDREFS	0x00000008

#define WMLParser_IgnoreUnknowns(cls,b) ((b) ? ((cls)->fFlag |= SLIM_WMLPARSERCLS_FLAG_IGNORE_UNKNOWNS) : ((cls)->fFlag &= ~SLIM_WMLPARSERCLS_FLAG_IGNORE_UNKNOWNS))
#define WMLParser_OmitValidation(cls,b) ((b) ? ((cls)->fFlag |= SLIM_WMLPARSERCLS_FLAG_OMIT_VALIDATE) : ((cls)->fFlag &= ~SLIM_WMLPARSERCLS_FLAG_OMIT_VALIDATE))
#define WMLParser_IgnoreGrammarError(cls,b) ((b) ? ((cls)->fFlag |= SLIM_WMLPARSERCLS_FLAG_IGNORE_GRAMMARERROR) : ((cls)->fFlag &= ~SLIM_WMLPARSERCLS_FLAG_IGNORE_GRAMMARERROR))
#define WMLParser_PermitInvalidReference(cls,b) ((b) ? ((cls)->fFlag |= SLIM_WMLPARSERCLS_FLAG_PERMIT_INVALIDREFS) : ((cls)->fFlag &= ~SLIM_WMLPARSERCLS_FLAG_PERMIT_INVALIDREFS))

typedef struct {
	slim_int fFlag;
	slim_pix fCurrentElement;
} TWMLParserContext;

typedef struct TWMLParser_ TWMLParser;

typedef slim_int (*WMLParser_ReviseProc)(TWMLParser *self);
typedef struct TWMLParserClass_ TWMLParserClass;
struct TWMLParserClass_ {
	TContentParserClass fBase;
	slim_int fFlag;
	TXMLErrorHandlerClass fErrorHandlerClass;
	TXMLContentHandlerClass fContentHandlerClass;
	TXMLLexicalHandlerClass fLexicalHandlerClass;
	TTextXMLReaderClass *fTextXMLReaderClass;
	TBinaryXMLReaderClass *fBinaryXMLReaderClass;
	WMLParser_ReviseProc fReviseProc;
	TWMLTokenResolverClass *fTokenResolverClass;
	XMLTokenizeModule_HandleTokenProc fTextXMLHandleTokenProc;
	XMLTokenizeModule_HandleTokenProc fBinaryXMLHandleTokenProc;
};


struct TWMLParser_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_int fContentType;
	union {
		TXMLReader uReader;
		TTextXMLReader uText;
		TBinaryXMLReader uBinary;
	} fXMLReader;
	TXMLReaderInput fInput;
	TXMLContentHandler fContentHandler;
	TXMLErrorHandler fErrorHandler;
	TXMLLexicalHandler fLexicalHandler;
	TWMLParserContext fContext;
	TXMLReaderCallbacks fCallbacks;
	TWMLTokenResolver fTokenResolver;
	TxxToken *fToken;
};

SLIM_END_C_LINKAGE

#endif
