/*
	atom.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_ATOM_H
#define SLIM_WWW_ATOM_H

/* THTMLStripParser */

typedef struct THTMLStripTokenHandlerClass_ THTMLStripTokenHandlerClass;
struct THTMLStripTokenHandlerClass_ {
	TTokenHandlerClass fBase;
	TCDATAFormatterClass *fCDATAFormatterClass;
};

typedef struct THTMLStripTokenHandler_ THTMLStripTokenHandler;
struct THTMLStripTokenHandler_ {
	TTokenHandler fBase;
	TCDATAFormatter fCDATAFormatter;
	TString fText;
	TStringFormatCookie fFormatCookie;
};

typedef struct THTMLStripParserClass_ THTMLStripParserClass;
struct THTMLStripParserClass_ {
	THTMLStripTokenHandlerClass fTokenHandlerClass;
	THTMLTokenizerClass fTokenizerClass;
};

typedef struct THTMLStripParser_ THTMLStripParser;
struct THTMLStripParser_ {
	THTMLStripParserClass *fClass;
	TReader fReader;
	THTMLTokenizer fTokenizer;
	THTMLStripTokenHandler fTokenHandler;
};

/* Atom Element/Attribute */

#define SLIM_ATOM_ELAT_FLAG_03 0x00000001
#define SLIM_ATOM_ELAT_FLAG_10 0x00000002

struct TAtomElementInfo_ {
	TToken fBase;
	slim_int fFlag;
};
typedef struct TAtomElementInfo_ TAtomElementInfo;

struct TAtomAttrInfo_ {
	TToken fBase;
	slim_int fFlag;
};
typedef struct TAtomAttrInfo_ TAtomAttrInfo;

/* Atom Parser */

struct TAtomParserClass_ {
	TXMLContentParserClass fBase;
};
typedef struct TAtomParserClass_ TAtomParserClass;

typedef TXMLContentParser TAtomParser;

/* Atom Transformer */

#define SLIM_ATOMTRANS_CLASS_FLAG_STRIP_HTML		0x00000001
#define SLIM_ATOMTRANS_CLASS_FLAG_STRIP_XHTML		0x00000002

#define SLIM_ATOMTRANS_FLAG_DONE		0x00000001
#define SLIM_ATOMTRANS_FLAG_ERROR		0x00000002
#define SLIM_ATOMTRANS_FLAG_HEAD_DONE	0x00000004

enum {
	SLIM_ATOMTRANS_CURITEM_NONE = 0,
	SLIM_ATOMTRANS_CURITEM_HEAD,
	SLIM_ATOMTRANS_CURITEM_ENTRY,

	SLIM_ATOMTRANS_CURITEM_enums
};

struct TAtomTransformerClass_ {
	TContentParserClass fBase;
	THTMLStripParserClass fHTMLStripParserClass;
	slim_int fFlag;
	slim_int fAltLinkMedia;
};
typedef struct TAtomTransformerClass_ TAtomTransformerClass;

struct TAtomTransformer_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_int fAltLinkMedia;
	TPageOutlineTraverse fTrav;
	slim_pix fDataPoolRootPix;
	slim_pix fSrcHeadPix;
	slim_pix fSrcCurItemPix;
	slim_pix fDstHeadPix;
	slim_pix fDstCurItemPix;
	slim_int fCurItemType;
	slim_pix fSkipDescendants;
};
typedef struct TAtomTransformer_ TAtomTransformer;

#define TAtomTransformer_Class(self) ((TAtomTransformerClass *)(self)->fBase.fClass)

#endif
