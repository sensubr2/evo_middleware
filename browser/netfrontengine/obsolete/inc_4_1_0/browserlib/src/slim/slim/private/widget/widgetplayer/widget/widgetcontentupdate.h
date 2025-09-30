/*
 * widgetcontentupdate.h
 * Copyright (C) 2008 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetplayer/widget/widgetupdate.h>

#ifndef WIDGET_CONTENT_UPDATE_H_PRIVATE
#define WIDGET_CONTENT_UPDATE_H_PRIVATE

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

SLIM_BEGIN_C_LINKAGE

/* Derived classes */

/* TWidgetContentUpdateProcessor -- an update processor for widget
   contents */

struct TWidgetContentUpdateProcessor_ {
	TWidgetUpdateProcessor fIF;

	/* Private variables */

	TWidgetUpdateCheckContext *fContext;

	/* Widget contents */
	TSpecList fWidgetInfoList;

	/* Pre-process management */
	slim_pix fCurrentPix;
	slim_int fNumPreProcessSuccess;

	/* Retriever counting */
	slim_int fNumRetrievers;
	slim_int fNumRetrieverSuccess;
	slim_int fNumRetrieverError;
	slim_int fNumRetrieverAborted;
	slim_int fLastRetrieverError;

	slim_int fState;
	slim_int fError;
};
typedef struct TWidgetContentUpdateProcessor_ TWidgetContentUpdateProcessor;

/* Public methods */
TWidgetContentUpdateProcessor *WidgetContentUpdateProcessor_New(TWidgetUpdateCheckContext *in_context);
void TWidgetContentUpdateProcessor_Delete(TWidgetContentUpdateProcessor *self);
#define TWidgetContentUpdateProcessor_GetIF(self) (&((self)->fIF))
slim_int TWidgetContentUpdateProcessor_AddWidget(TWidgetContentUpdateProcessor *self, slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method);
void TWidgetContentUpdateProcessor_RemoveWidget(TWidgetContentUpdateProcessor *self, slim_opaque in_node_id);
slim_int TWidgetContentUpdateProcessor_GetNumWidgets(TWidgetContentUpdateProcessor *self);
slim_int TWidgetContentUpdateProcessor_GetUpdateCheckState(TWidgetContentUpdateProcessor *self);
slim_int TWidgetContentUpdateProcessor_GetErrorCode(TWidgetContentUpdateProcessor *self);
slim_bool TWidgetContentUpdateProcessor_GetUpdateInfo(TWidgetContentUpdateProcessor *self, slim_opaque in_node_id, TWidgetContentUpdateInfo *out_info);


/* TWidgetContentUpdateRetriever -- an update retriever for widget
   content */

struct TWContentResXMLParserClass_ {
	TXMLTokenizerClass fTokenizerClass;
	TTextXMLReaderClass fReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
};
typedef struct TWContentResXMLParserClass_ TWContentResXMLParserClass;

void WContentResXMLParser_Initialize(TWContentResXMLParserClass *in_class);
void WContentResXMLParser_Finalize(TWContentResXMLParserClass *in_class);

struct TWidgetContentResponseWidgetInfo_ {
	TString fContentId;
	TString fTitle;
	TString fVersion;
	slim_int fUpdateStatus;
	TString fUpdateURL;
	slim_int fBlackListedStatus;
	slim_int fFalsifiedStatus;
};
typedef struct TWidgetContentResponseWidgetInfo_ TWidgetContentResponseWidgetInfo;

struct TWidgetContentResponseInfo_ {
	TString fName;
	slim_vhandle fWidgetInfoList;
	slim_int fWidgetInfoLen;
};
typedef struct TWidgetContentResponseInfo_ TWidgetContentResponseInfo;

struct TWContentResXMLParser_ {
	TWContentResXMLParserClass *fClass;
	slim_int fState;
	slim_int fPrevState;
	slim_int fFlag;
	slim_pix fUnknownSubRootPix;
	TTextXMLReader fReader;
	TXMLReaderInput fReaderInput;
	TXMLContentHandler fContentHandler;
	TFixedString fEmptyNSURI;
	TWidgetContentResponseInfo fResponseInfo;
};
typedef struct TWContentResXMLParser_ TWContentResXMLParser;

slim_bool TWContentResXMLParser_Initialize(TWContentResXMLParser *self, TWContentResXMLParserClass *in_class);
void TWContentResXMLParser_Finalize(TWContentResXMLParser *self);
slim_int TWContentResXMLParser_Parse(TWContentResXMLParser *self, slim_char *in_str, slim_int in_len,  slim_bool in_eof);


struct TWidgetContentUpdateRetriever_ {
	TWidgetUpdateRetriever fBase;
	TWContentResXMLParserClass fParserClass;
	TWContentResXMLParser fParser;
	TURLString fURL;
	TSpecList fWidgetInfoList;
};
typedef struct TWidgetContentUpdateRetriever_ TWidgetContentUpdateRetriever;

TWidgetContentUpdateRetriever *WidgetContentUpdateRetriever_New(TWidgetContentUpdateProcessor *in_processor, TBrowser *in_browser, TURLString in_url);
#define TWidgetContentUpdateRetriever_GetBase(self) (&((self)->fBase))
#define TWidgetContentUpdateRetriever_GetURL(self) ((self)->fURL)
slim_int TWidgetContentUpdateRetriever_AddWidget(TWidgetContentUpdateRetriever *self, TString in_title, TString in_id, TString in_version, TString in_hash, slim_int in_method);

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#endif /* WIDGET_CONTENT_UPDATE_H_PRIVATE */

