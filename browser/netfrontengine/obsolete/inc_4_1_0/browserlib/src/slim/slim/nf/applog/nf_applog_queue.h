/*
	public / nf_applog_queue.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef NF_APPLOG_QUEUE_H_PUBLIC
#define NF_APPLOG_QUEUE_H_PUBLIC

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

struct TAppLogQueue_ {
	TSpecList fList;
	slim_int fQuota;
	slim_int fUsedSize;
	slim_int fItemSize;
};
typedef struct TAppLogQueue_ TAppLogQueue;

struct TAppLogQueueItem_ {
	TString fId;
	slim_time fTime;
	slim_handle fValue;
	slim_int fValueLen;
};
typedef struct TAppLogQueueItem_ TAppLogQueueItem;

slim_bool TAppLogQueue_Initialize(TAppLogQueue *self);
void TAppLogQueue_Finalize(TAppLogQueue *self);
slim_bool TAppLogQueue_SetQuota(TAppLogQueue *self, slim_int in_quota);
slim_bool TAppLogQueue_CheckAvailSize(TAppLogQueue *self, slim_char *in_id, slim_int in_value_len);
slim_bool TAppLogQueue_PostItem(TAppLogQueue *self, TAppLogQueueItem *in_item);
slim_bool TAppLogQueue_RemandItem(TAppLogQueue *self, TAppLogQueueItem *in_item);
slim_bool TAppLogQueue_PeekItem(TAppLogQueue *self, TAppLogQueueItem *out_item);
slim_bool TAppLogQueue_GetItem(TAppLogQueue *self, TAppLogQueueItem *out_item);
void TAppLogQueue_TidyItem(TAppLogQueue *self, TAppLogQueueItem *in_item);
slim_int TAppLogQueue_Length(TAppLogQueue *self);

SLIM_END_C_LINKAGE

#endif /*NF_APPLOG_QUEUE_H_PUBLIC*/
