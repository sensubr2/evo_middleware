/*
	conthndl.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONTENT_HANDLER_H
#define SLIM_CONTENT_HANDLER_H

SLIM_BEGIN_C_LINKAGE

struct TContentHandlerClass_ {
	TMIMEInfoClass *fMIMEInfoClass;
	TDataArena *fDataArena;
	TBrowser *fBrowser;
	slim_pix fTextRoot;
	slim_pix fBinRoot;
	slim_pix fHandlerRoot;
	slim_pix fUnknownHolder;
};

typedef struct TContentHandlerHolder_ TContentHandlerHolder;
struct TContentHandlerHolder_ {
	slim_int fMIMEType;
	slim_pix fHandlerPix;
};

enum {
	SLIM_CONTHNDL_TYPE_UNKNOWN = -1,
	SLIM_CONTHNDL_TYPE_INTERNAL = 0,
	SLIM_CONTHNDL_TYPE_EXTERNAL,
	SLIM_CONTHNDL_TYPE_CALLBACK
};
typedef struct TContentHandler_Common_ TContentHandler_Common;
struct TContentHandler_Common_ {
	TContentHandlerClass *fClass;
	slim_int fType;
};

typedef struct TContentHandler_Internal_ TContentHandler_Internal;
struct TContentHandler_Internal_ {
	TContentHandler_Common fCommon;
	TNetDocEvaluator *fEvaluator;
};

typedef struct TContentHandler_External_ TContentHandler_External;
struct TContentHandler_External_ {
	TContentHandler_Common fCommon;
};

typedef struct TContentHandler_Callback_ TContentHandler_Callback;
typedef slim_int (*ContentHandler_Callback_HandleProc)(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane);
typedef void (*ContentHandler_Callback_TidyProc)(TContentHandler_Callback *self);
struct TContentHandler_Callback_ {
	TContentHandler_Common fCommon;
	ContentHandler_Callback_HandleProc fHandleProc;
	ContentHandler_Callback_TidyProc fTidyProc;
	slim_opaque fUserData;
};

typedef union TContentHandler_ TContentHandler;
union TContentHandler_ {
	TContentHandler_Common uCommon;
	TContentHandler_Internal uInternal;
	TContentHandler_External uExternal;
	TContentHandler_Callback uCallback;
};


SLIM_END_C_LINKAGE

#endif
