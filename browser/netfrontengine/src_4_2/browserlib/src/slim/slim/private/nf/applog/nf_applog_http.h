/*
	private / nf_applog_http.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef NF_APPLOG_HTTP_H_PRIVATE
#define NF_APPLOG_HTTP_H_PRIVATE

#include <slim/slim.h>
#include <slim/nf/applog/nf_applog.h>

SLIM_BEGIN_C_LINKAGE

slim_int TAppLogManager_SendInitialize(TAppLogManager *self, slim_pix in_send_pix);
void TAppLogManager_SendFinalize(TAppLogManager *self);

SLIM_END_C_LINKAGE

#endif/*NF_APPLOG_HTTP_H_PRIVATE*/
