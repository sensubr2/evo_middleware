/*
	oxmlread.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/slim/package/oxmlread.h 9     05/12/28 12:03 Someya $ */

#ifndef SLIM_WWW_OBSOLETE_XMLREADER_H
#define SLIM_WWW_OBSOLETE_XMLREADER_H

#include <slim/libxml.h>

SLIM_BEGIN_C_LINKAGE

typedef struct TObsoleteXMLReaderInput_ TObsoleteXMLReaderInput;
struct TObsoleteXMLReaderInput_ {
	TXMLReaderInput fBase;
};

#define TObsoleteXMLReaderInput_Expand(self, str, len, eof) TReaderInput_Expand(&(self)->fBase.fBase, (str), (len), (eof))
#define TObsoleteXMLReaderInput_SetEncoding(self, enc) TReaderInput_SetEncoding(&(self)->fBase.fBase, (enc))

extern void TObsoleteXMLReaderInput_Initialize ( TObsoleteXMLReaderInput *self );
extern void TObsoleteXMLReaderInput_Finalize ( TObsoleteXMLReaderInput *self );


typedef struct TXMLTagAttrItem_ TXMLTagAttrItem;
struct TXMLTagAttrItem_ {
	slim_offlen fName;
	slim_offlen fValue;
};

typedef struct{
	slim_char *fString;
	TSpecArray fItem;
} TXMLTagAttribute;

extern slim_bool TXMLTagAttribute_Build ( TXMLTagAttribute *self, TXMLAttributes *in_attrs );
extern void TXMLTagAttribute_Init ( TXMLTagAttribute *self );
extern void TXMLTagAttribute_Tidy ( TXMLTagAttribute *self );


typedef struct TObsoleteXMLErrorHandlerClass_ TObsoleteXMLErrorHandlerClass;
struct TObsoleteXMLErrorHandlerClass_ {
	TXMLErrorHandlerClass fBase;
};

typedef struct TObsoleteXMLContentHandlerClass_ TObsoleteXMLContentHandlerClass;
struct TObsoleteXMLContentHandlerClass_ {
	TXMLContentHandlerClass fBase;
};

typedef struct TObsoleteXMLLexicalHandlerClass_ TObsoleteXMLLexicalHandlerClass;
struct TObsoleteXMLLexicalHandlerClass_ {
	TXMLLexicalHandlerClass fBase;
};

extern void ObsoleteXMLErrorHandler_Initialize ( TObsoleteXMLErrorHandlerClass *in_class );
extern void ObsoleteXMLContentHandler_Initialize ( TObsoleteXMLContentHandlerClass *in_class );
extern void ObsoleteXMLLexicalHandler_Initialize ( TObsoleteXMLLexicalHandlerClass *in_class );

typedef struct TObsoleteXMLErrorHandler_ TObsoleteXMLErrorHandler;
struct TObsoleteXMLErrorHandler_ {
	TXMLErrorHandler fBase;
	slim_int (*fWarning)(slim_opaque, slim_int, slim_int, slim_int);
	slim_int (*fError)(slim_opaque, slim_int, slim_int, slim_int);
	slim_int (*fFatalError)(slim_opaque, slim_int, slim_int, slim_int);
};

typedef struct TObsoleteXMLContentHandler_ TObsoleteXMLContentHandler;
struct TObsoleteXMLContentHandler_ {
	TXMLContentHandler fBase;
	slim_int (*fStartDocument)(slim_opaque);
	slim_int (*fEndDocument)(slim_opaque);
	slim_int (*fStartElement)(slim_opaque, slim_split_ss *, slim_split_ss *, slim_split_ss *, TXMLTagAttribute *);
	slim_int (*fEndElement)(slim_opaque, slim_split_ss *, slim_split_ss *, slim_split_ss *);
	slim_int (*fCharacters)(slim_opaque, slim_char *, slim_int);
	slim_int (*fIgnorableWhitespace)(slim_opaque, slim_char *, slim_int);
	slim_int (*fProcessingInstruction)(slim_opaque, slim_split_ss *, slim_split_ss *);
	slim_int (*fSkippedEntity)(slim_opaque, slim_char *, slim_int);
};

typedef struct TObsoleteXMLLexicalHandler_ TObsoleteXMLLexicalHandler;
struct TObsoleteXMLLexicalHandler_ {
	TXMLLexicalHandler fBase;
	slim_int (*fComment)(slim_opaque, slim_char *, slim_int);
	slim_int (*fStartCDATA)(slim_opaque);
	slim_int (*fEndCDATA)(slim_opaque);
	slim_int (*fStartDTD)(slim_opaque, slim_split_ss *, slim_split_ss *, slim_split_ss *);
	slim_int (*fEndDTD)(slim_opaque);
};

void TObsoleteXMLErrorHandler_Init(TObsoleteXMLErrorHandler *self, TObsoleteXMLErrorHandlerClass *in_class, slim_opaque in_userdata);
void TObsoleteXMLContentHandler_Init(TObsoleteXMLContentHandler *self, TObsoleteXMLContentHandlerClass *in_class, slim_opaque in_userdata);
void TObsoleteXMLLexicalHandler_Init(TObsoleteXMLLexicalHandler *self, TObsoleteXMLLexicalHandlerClass *in_class, slim_opaque in_userdata);

enum {
	SLIM_XML_SAX_E_OK = SLIM_READER_E_OK,
	SLIM_XML_SAX_E_NOT_RECOGNIZED = SLIM_XMLREADER_E_NOT_RECOGNIZED,
	SLIM_XML_SAX_E_NOT_SUPPORTED = SLIM_XMLREADER_E_NOT_SUPPORTED,
	SLIM_XML_SAX_E_NOMEM = SLIM_READER_E_NOMEM,
	SLIM_XML_SAX_E_WOULDBLOCK = SLIM_READER_E_WOULDBLOCK,
	SLIM_XML_SAX_E_UNKNOWN = SLIM_READER_E_GENERIC,
	SLIM_XML_SAX_E_NEED_INCLUSION  = SLIM_XMLREADER_EXCEPTIONS,
	SLIM_XML_SAX_E_UNEXPECTED_EOF,
	SLIM_XML_SAX_E_MALFORMED,
	SLIM_XML_SAX_E_INVALID
};

typedef struct TObsoleteXMLReader_ TObsoleteXMLReader;
struct TObsoleteXMLReader_ {
	TTextXMLReader fBase;
	slim_opaque fUserData;
	TTextXMLReaderClass *fClass;
	TObsoleteXMLErrorHandlerClass fErrorHandlerClass;
	TObsoleteXMLErrorHandler fErrorHandler;
	TObsoleteXMLContentHandlerClass fContentHandlerClass;
	TObsoleteXMLContentHandler fContentHandler;
	TObsoleteXMLLexicalHandlerClass fLexicalHandlerClass;
	TObsoleteXMLLexicalHandler fLexicalHandler;
};

#define TObsoleteXMLReader_SetUserData(self, data) ((self)->fUserData = (data))

extern slim_int TObsoleteXMLReader_Parse ( TObsoleteXMLReader *self, TObsoleteXMLReaderInput *in_input, slim_int in_max_stay );
extern slim_bool TObsoleteXMLReader_Initialize ( TObsoleteXMLReader *self, TTextXMLReaderClass *in_class );
extern void TObsoleteXMLReader_Tidy ( TObsoleteXMLReader *self );
extern void TObsoleteXMLReader_SetErrorHandler ( TObsoleteXMLReader *self, TObsoleteXMLErrorHandler *in_h );
extern void TObsoleteXMLReader_SetContentHandler ( TObsoleteXMLReader *self, TObsoleteXMLContentHandler *in_h );
extern void TObsoleteXMLReader_SetLexicalHandler ( TObsoleteXMLReader *self, TObsoleteXMLLexicalHandler *in_h );

SLIM_END_C_LINKAGE
#endif
