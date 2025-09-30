/*
 * widgetplayerupdate.h
 * Copyright (C) 2009 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetplayer/widget/widgetupdate.h>

#ifndef WIDGET_PLAYER_UPDATE_H_PRIVATE
#define WIDGET_PLAYER_UPDATE_H_PRIVATE

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

SLIM_BEGIN_C_LINKAGE

/* Derived classes */

/* TWidgetPlayerUpdateProcessor -- an update processor for widget
   player */

struct TWidgetPlayerUpdate_ {
	TString fId;
	TString fVersion;
	TString fLang;
	TURLString fRequestURI;
	slim_int fUpdateStatus;
	TString fUpdateVersion;
	TURLString fUpdateURI;
	slim_byte fHash[20];
};
typedef struct TWidgetPlayerUpdate_ TWidgetPlayerUpdate;

struct TWidgetPlayerUpdateProcessor_ {
	TWidgetUpdateProcessor fIF;

	/* Private variables */

	TWidgetUpdateCheckContext *fContext;

	/* Widget player */
	TWidgetPlayerUpdate fInfo;

#ifdef SLIM_CONFIG_DEBUG
	/* Retriever counting */
	slim_int fNumRetrievers;
	slim_int fNumRetrieverSuccess;
	slim_int fNumRetrieverError;
	slim_int fNumRetrieverAborted;
#endif

	slim_int fState;
	slim_int fError;
};
typedef struct TWidgetPlayerUpdateProcessor_ TWidgetPlayerUpdateProcessor;

/* Public methods */
TWidgetPlayerUpdateProcessor *WidgetPlayerUpdateProcessor_New(TWidgetUpdateCheckContext *in_context);
void TWidgetPlayerUpdateProcessor_Delete(TWidgetPlayerUpdateProcessor *self);
#define TWidgetPlayerUpdateProcessor_GetIF(self) (&((self)->fIF))
slim_int TWidgetPlayerUpdateProcessor_AddPlayer(TWidgetPlayerUpdateProcessor *self, TWidgetPlayerInfo *in_info);
slim_int TWidgetPlayerUpdateProcessor_GetUpdateCheckState(TWidgetPlayerUpdateProcessor *self);
slim_int TWidgetPlayerUpdateProcessor_GetErrorCode(TWidgetPlayerUpdateProcessor *self);
slim_bool TWidgetPlayerUpdateProcessor_GetUpdateInfo(TWidgetPlayerUpdateProcessor *self, TWidgetPlayerUpdateInfo *out_info);

/* TWidgetPlayerUpdateRetriever -- an update retriever for widget
   player */

struct TWPlayerResXMLParserClass_ {
	TXMLTokenizerClass fTokenizerClass;
	TTextXMLReaderClass fReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
};
typedef struct TWPlayerResXMLParserClass_ TWPlayerResXMLParserClass;

void WPlayerResXMLParser_Initialize(TWPlayerResXMLParserClass *in_class);
void WPlayerResXMLParser_Finalize(TWPlayerResXMLParserClass *in_class);

struct TWidgetPlayerResponseInfo_ {
	TString fName;
	slim_int fUpdateStatus;
	TString fVersion;
	TString fUpdateURL;
	TString fHashHex;
};
typedef struct TWidgetPlayerResponseInfo_ TWidgetPlayerResponseInfo;

struct TWPlayerResXMLParser_ {
	TWPlayerResXMLParserClass *fClass;
	slim_int fState;
	slim_int fPrevState;
	slim_int fFlag;
	slim_pix fUnknownSubRootPix;
	TTextXMLReader fReader;
	TXMLReaderInput fReaderInput;
	TXMLContentHandler fContentHandler;
	TFixedString fEmptyNSURI;
	TWidgetPlayerResponseInfo fResponseInfo;
};
typedef struct TWPlayerResXMLParser_ TWPlayerResXMLParser;

slim_bool TWPlayerResXMLParser_Initialize(TWPlayerResXMLParser *self, TWPlayerResXMLParserClass *in_class);
void TWPlayerResXMLParser_Finalize(TWPlayerResXMLParser *self);
slim_int TWPlayerResXMLParser_Parse(TWPlayerResXMLParser *self, slim_char *in_str, slim_int in_len,  slim_bool in_eof);


struct TWidgetPlayerUpdateRetriever_ {
	TWidgetUpdateRetriever fBase;
	TWPlayerResXMLParserClass fParserClass;
	TWPlayerResXMLParser fParser;
	TURLString fURL;
	TString fId;
	TString fVersion;
	TString fLang;
};
typedef struct TWidgetPlayerUpdateRetriever_ TWidgetPlayerUpdateRetriever;

TWidgetPlayerUpdateRetriever *WidgetPlayerUpdateRetriever_New(TWidgetPlayerUpdateProcessor *in_processor, TBrowser *in_browser, TURLString in_url, TString in_player_id, TString in_player_version, TString in_player_lang);
#define TWidgetPlayerUpdateRetriever_GetBase(self) (&((self)->fBase))
#define TWidgetPlayerUpdateRetriever_GetURL(self) ((self)->fURL)

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#endif /* WIDGET_PLAYER_UPDATE_H_PRIVATE */

