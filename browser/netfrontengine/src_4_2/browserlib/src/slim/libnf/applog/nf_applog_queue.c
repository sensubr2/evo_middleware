/*
	nf_applog_queue.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/nf/applog/nf_applog_queue.h>

#ifdef SLIM_CONFIG_USE_APPLOG

slim_bool
TAppLogQueue_Initialize(TAppLogQueue *self)
{
	SLIM_ASSERT(self != slim_nil);
	self->fQuota = -1;
	self->fUsedSize = 0;
	self->fItemSize = sizeof(TAppLogQueueItem);
	return TSpecList_Initialize(&self->fList, self->fItemSize);
}

static void
TAppLogQueue_DeleteItem(TAppLogQueue *self, slim_pix in_pix)
{
	TAppLogQueueItem item;

	TSpecList_GetItem(&self->fList, in_pix, &item);
	TAppLogQueue_TidyItem(self, &item);
	TSpecList_Remove(&self->fList, in_pix);
}

void
TAppLogQueue_Finalize(TAppLogQueue *self)
{
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	for (;;) {
		pix = TSpecList_First(&self->fList);
		if (pix == slim_pix_nil) {
			break;
		}
		TAppLogQueue_DeleteItem(self, pix);
	}
	TSpecList_Finalize(&self->fList);
}

slim_bool
TAppLogQueue_SetQuota(TAppLogQueue *self, slim_int in_quota)
{
	self->fQuota = in_quota;
	return slim_true;
}

void
TAppLogQueue_TidyItem(TAppLogQueue *self, TAppLogQueueItem *in_item)
{
	if (in_item->fId != slim_nil) {
		TString_Delete(in_item->fId);
	}
	if (in_item->fValue != slim_nil) {
		slim_handle_free(in_item->fValue);
	}
}

slim_bool
TAppLogQueue_CheckAvailSize(TAppLogQueue *self, slim_char *in_id, slim_int in_value_len)
{
	slim_int item_size;

	item_size = self->fItemSize + slim_strlen(in_id) + in_value_len;
	if (0 < self->fQuota && self->fQuota < self->fUsedSize + item_size) {
		return slim_false;
	} else {
		return slim_true;
	}
}


static slim_int
TAppLogQueue_ItemSize(TAppLogQueue *self, TAppLogQueueItem *in_item)
{
	return self->fItemSize + TString_Length(in_item->fId) + in_item->fValueLen;
}

slim_bool
TAppLogQueue_PostItem(TAppLogQueue *self, TAppLogQueueItem *in_item)
{
	slim_pix pix;
	slim_int item_size;

	item_size = TAppLogQueue_ItemSize(self, in_item);
	if (0 < self->fQuota && self->fQuota < self->fUsedSize + item_size) {
		return slim_false;
	}
	pix = TSpecList_Append(&self->fList, in_item);
	if (pix == slim_pix_nil) {
		return slim_false;
	} else {
		self->fUsedSize += item_size;
		return slim_true;
	}
}

slim_bool
TAppLogQueue_RemandItem(TAppLogQueue *self, TAppLogQueueItem *in_item)
{
	slim_pix pix;
	slim_int item_size;

	item_size = TAppLogQueue_ItemSize(self, in_item);
	if (0 < self->fQuota && self->fQuota < self->fUsedSize + item_size) {
		return slim_false;
	}
	pix = TSpecList_Prepend(&self->fList, in_item);
	if (pix == slim_pix_nil) {
		return slim_false;
	} else {
		return slim_true;
	}
}

slim_bool
TAppLogQueue_PeekItem(TAppLogQueue *self, TAppLogQueueItem *out_item)
{
	slim_pix pix;

	pix = TSpecList_First(&self->fList);
	if (pix == slim_pix_nil) {
		return slim_false;
	}
	TSpecList_GetItem(&self->fList, pix, out_item);
	return slim_true;
}

slim_bool
TAppLogQueue_GetItem(TAppLogQueue *self, TAppLogQueueItem *out_item)
{
	slim_bool ret;
	slim_pix pix;
	slim_int item_size;

	ret = TAppLogQueue_PeekItem(self, out_item);
	if (!ret) {
		return slim_false;
	}
	pix = TSpecList_First(&self->fList);
	SLIM_ASSERT(pix != slim_pix_nil);
	TSpecList_Remove(&self->fList, pix);

	item_size = TAppLogQueue_ItemSize(self, out_item);
	self->fUsedSize -= item_size;
	return slim_true;
}

slim_int
TAppLogQueue_Length(TAppLogQueue *self)
{
	return TSpecList_Length(&self->fList);
}

#endif /* SLIM_CONFIG_USE_APPLOG */
