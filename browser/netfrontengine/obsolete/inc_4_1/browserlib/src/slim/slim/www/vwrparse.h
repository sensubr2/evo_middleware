/*
	vwrparse.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VIEWER_PARSE_H
#define SLIM_WWW_VIEWER_PARSE_H

SLIM_BEGIN_C_LINKAGE

#define SLIM_VIEWERPARSER_MAX_PARSERCLASSES	8
typedef struct TViewerContentParserClass_ TViewerContentParserClass;
struct TViewerContentParserClass_ {
	TContentParserClass fBase;
	slim_int fParserStoreSize;
	struct {
		slim_int fMIMEType;
		TContentParserClass *fClass;
	} fParserClassStore[SLIM_VIEWERPARSER_MAX_PARSERCLASSES];
};

typedef struct TViewerContentParser_ TViewerContentParser;
struct TViewerContentParser_ {
	TContentParser fBase;
	slim_int fFlag;
	TContentParserClass *fCurrentClass;
	TContentParser *fParserStore;
	slim_int fCurrentDataIndex;
	slim_int fCurrentTextDataIndex;
	TContent fCurrentContent;
	slim_pix fDummyRoot;
	slim_pix fCurrentDummyPix;
	slim_opaque fUserData;
};

SLIM_END_C_LINKAGE

#endif
