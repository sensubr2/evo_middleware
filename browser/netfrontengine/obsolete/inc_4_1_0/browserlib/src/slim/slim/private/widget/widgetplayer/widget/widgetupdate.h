/*
 * widgetupdate.h
 * Copyright (C) 2008 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/slim.h>
#include <slim/widget/widgetplayer/widget/widget.h>

#ifndef WIDGET_UPDATE_H_PRIVATE
#define WIDGET_UPDATE_H_PRIVATE

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

SLIM_BEGIN_C_LINKAGE


/* TWidgetUpdateCheckContext -- shared data among each instances */

typedef TOpaqueList TWidgetUpdateProcessorList;

#define TWidgetUpdateProcessorList_Initialize TOpaqueList_Initialize
#define TWidgetUpdateProcessorList_Finalize TOpaqueList_Finalize
#define TWidgetUpdateProcessorList_Append(self, item) TOpaqueList_Append(self, (slim_opaque)(item))
#define TWidgetUpdateProcessorList_Remove TOpaqueList_Remove
#define TWidgetUpdateProcessorList_First TOpaqueList_First
#define TWidgetUpdateProcessorList_Next TOpaqueList_Next
#define TWidgetUpdateProcessorList_GetItem(self, pix) ((struct TWidgetUpdateProcessor_ *)TOpaqueList_GetItem(self, pix))
#define TWidgetUpdateProcessorList_MakeEmpty TOpaqueList_MakeEmpty

typedef TOpaqueList TWidgetUpdateRetrieverList;

#define TWidgetUpdateRetrieverList_Initialize TOpaqueList_Initialize
#define TWidgetUpdateRetrieverList_Finalize TOpaqueList_Finalize
#define TWidgetUpdateRetrieverList_Append(self, item) TOpaqueList_Append(self, (slim_opaque)(item))
#define TWidgetUpdateRetrieverList_Remove TOpaqueList_Remove
#define TWidgetUpdateRetrieverList_First TOpaqueList_First
#define TWidgetUpdateRetrieverList_Next TOpaqueList_Next
#define TWidgetUpdateRetrieverList_GetItem(self, pix) ((struct TWidgetUpdateRetriever_ *)TOpaqueList_GetItem(self, pix))
#define TWidgetUpdateRetrieverList_MakeEmpty TOpaqueList_MakeEmpty

struct TWidgetUpdateCheckContext_ {
	TBrowser *fBrowser;
	slim_opaque fStorage;
	slim_opaque fUserData;
	TWidgetUpdateProcessorList fPreProcessors;
	TWidgetUpdateRetrieverList fRetrievers;
	TWidgetUpdateProcessorList fPostProcessors;
};
typedef struct TWidgetUpdateCheckContext_ TWidgetUpdateCheckContext;

slim_bool TWidgetUpdateCheckContext_Initialize(TWidgetUpdateCheckContext *self, TBrowser *in_browser, slim_opaque in_storage, slim_opaque in_user_data);
void TWidgetUpdateCheckContext_Finalize(TWidgetUpdateCheckContext *self);


/* Base classes */

/* TWidgetUpdateProcessor -- the interface class */

typedef struct TWidgetUpdateRetriever_ *TWidgetUpdateRetrieverPtr;

struct TWidgetUpdateProcessor_ {
	/* Virtual methods */
	slim_int (*fPreProgress)(struct TWidgetUpdateProcessor_ *IF, slim_int *out_sleep);
	slim_int (*fPostProgress)(struct TWidgetUpdateProcessor_ *IF, slim_int *out_sleep);
	void (*fAbortPreProgress)(struct TWidgetUpdateProcessor_ *IF);
	void (*fAbortPostProgress)(struct TWidgetUpdateProcessor_ *IF);
	void (*fNotifyRetrieverState)(struct TWidgetUpdateProcessor_ *IF, slim_int in_state, slim_int in_error, TWidgetUpdateRetrieverPtr in_retriever);
};
typedef struct TWidgetUpdateProcessor_ TWidgetUpdateProcessor;

void TWidgetUpdateProcessor_Initialize(TWidgetUpdateProcessor *self);
#define TWidgetUpdateProcessor_PreProgress(self, sleep) (*((self)->fPreProgress))(self, sleep)
#define TWidgetUpdateProcessor_PostProgress(self, sleep) (*((self)->fPostProgress))(self, sleep)
#define TWidgetUpdateProcessor_AbortPreProgress(self) (*((self)->fAbortPreProgress))(self)
#define TWidgetUpdateProcessor_AbortPostProgress(self) (*((self)->fAbortPostProgress))(self)
#define TWidgetUpdateProcessor_NotifyRetrieverState(self, state, error, retriever) (*((self)->fNotifyRetrieverState))(self, state, error, retriever)


/* TWidgetUpdateRetriever -- the base class */

enum {
	SLIM_UPDATERETRIEVER_STATE_NONE,
	SLIM_UPDATERETRIEVER_STATE_PREPROCESSING,
	SLIM_UPDATERETRIEVER_STATE_PROCESSING,
	SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING,
	SLIM_UPDATERETRIEVER_STATE_DONE,
	SLIM_UPDATERETRIEVER_STATE_ERROR,
	SLIM_UPDATERETRIEVER_STATE_ABORTED,
	SLIM_UPDATERETRIEVER_STATES
};

struct TWidgetUpdateRetriever_ {
	/* Public method */
	void (*fDelete)(struct TWidgetUpdateRetriever_ *base);

	/* Private methods */
	slim_int (*fPreProgress)(struct TWidgetUpdateRetriever_ *base, slim_int *out_sleep, slim_int *out_error);
	slim_int (*fInitializeContentRequest)(struct TWidgetUpdateRetriever_ *base, TContentRequest *out_req);
	slim_int (*fParseResponse)(struct TWidgetUpdateRetriever_ *base, slim_char *in_response, slim_int in_len, slim_bool in_eof);
	slim_int (*fPostProgress)(struct TWidgetUpdateRetriever_ *base, slim_int *out_sleep, slim_int *out_error);
	void (*fAbortPreProcess)(struct TWidgetUpdateRetriever_ *base);
	void (*fAbortPostProcess)(struct TWidgetUpdateRetriever_ *base);

	TBrowser *fBrowser;
	TWidgetUpdateProcessor *fProcessor;

	TContent fContent;
	slim_int fState;
	slim_bool f1stTime;
	struct {
		TSSL fSSL;
		slim_bool fFailed;
	} fSSLCertVerify;
};
typedef struct TWidgetUpdateRetriever_ TWidgetUpdateRetriever;

#define WidgetUpdateRetriever_IsFatal(error) ((error) == SLIM_E_NOMEM)

void TWidgetUpdateRetriever_Initialize(TWidgetUpdateRetriever *self, TBrowser *in_browser, TWidgetUpdateProcessor *in_processor);
void TWidgetUpdateRetriever_Finalize(TWidgetUpdateRetriever *self);
slim_int TWidgetUpdateRetriever_Progress(TWidgetUpdateRetriever *self, slim_int *out_sleep);
slim_bool TWidgetUpdateRetriever_Abort(TWidgetUpdateRetriever *self, TWidgetUpdateProcessor *in_processor);
#define TWidgetUpdateRetriever_Delete(self) (*((self)->fDelete))(self)
#define TWidgetUpdateRetriever_GetProcessor(self) ((self)->fProcessor)

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#endif /* WIDGET_UPDATE_H_PRIVATE */
