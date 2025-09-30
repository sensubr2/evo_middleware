/*
	slim_drm.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

void
TDRMMediaObject_SetContent(TDRMMediaObject *self, slim_vhandle in_vh)
{
	if(self->fContent)
		slim_vhandle_free(self->fContent);
	self->fContent = in_vh;
}

void
TDRMMediaObject_SetContentID(TDRMMediaObject *self, TFixedString in_fs)
{
	if(self->fContentID)
		TFixedString_Delete(self->fContentID);
	self->fContentID = FixedString_NewFS(in_fs);
}

slim_bool
TDRMMediaObject_Initialize(TDRMMediaObject *self)
{
	self->fContentType = SLIM_MIME_UNCERTAIN;
	self->fContentID = slim_nil;
	self->fContent = slim_nil;
	self->fContentLength = 0;
	self->fCurrentLength = 0;
	return slim_true;
}

void
TDRMMediaObject_Finalize(TDRMMediaObject *self)
{
	if(self->fContent)
		slim_vhandle_free(self->fContent);
	if(self->fContentID)
		TFixedString_Delete(self->fContentID);
}

TDRMMediaObject *
DRMMediaObject_New(void)
{
	TDRMMediaObject *self;
	self = slim_memory_alloc(sizeof(TDRMMediaObject));
	if(!self)
		return slim_nil;
	TDRMMediaObject_Initialize(self);
	return self;
}

void
TDRMMediaObject_Delete(TDRMMediaObject *self)
{
	TDRMMediaObject_Finalize(self);
	slim_memory_free(self);
}

/*
 * UsageContext
 */

slim_bool
TDRMUsageContext_Initialize(TDRMUsageContext *self)
{
	return slim_true;
}

void
TDRMUsageContext_Finalize(TDRMUsageContext *self)
{
}

TDRMUsageContext *
DRMUsageContext_New(void)
{
	TDRMUsageContext *self;
	self = slim_memory_alloc(sizeof(TDRMUsageContext));
	if(!self)
		return slim_nil;
	TDRMUsageContext_Initialize(self);
	return self;
}

void
TDRMUsageContext_Delete(TDRMUsageContext *self)
{
	TDRMUsageContext_Finalize(self);
	slim_memory_free(self);
}
