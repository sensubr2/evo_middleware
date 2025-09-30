/*
 * widgetupdatechecker.h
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
#include <slim/private/widget/widgetplayer/widget/widgetcontentupdate.h>
#include <slim/private/widget/widgetplayer/widget/widgetplayerupdate.h>

#ifndef WIDGET_UPDATE_CHECKER_H_PRIVATE
#define WIDGET_UPDATE_CHECKER_H_PRIVATE

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

SLIM_BEGIN_C_LINKAGE

/* TWidgetUpdateChecker -- holds each instances */

struct TWidgetUpdateChecker_ {
	TWidgetUpdateCheckContext fContext;
	TWidgetContentUpdateProcessor *fContentProcessor;
	TWidgetPlayerUpdateProcessor *fPlayerProcessor;
};
typedef struct TWidgetUpdateChecker_ TWidgetUpdateChecker;

TWidgetUpdateChecker *WidgetUpdateChecker_New(TBrowser *in_browser, slim_opaque in_storage, slim_opaque in_user_data);
void TWidgetUpdateChecker_Delete(TWidgetUpdateChecker *self);
slim_int TWidgetUpdateChecker_Progress(TWidgetUpdateChecker *self);
slim_bool TWidgetUpdateChecker_IsUpdateRequestURL(TWidgetUpdateChecker *self, TURLString in_url);
slim_int TWidgetUpdateChecker_AddWidget(TWidgetUpdateChecker *self, slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method);
void TWidgetUpdateChecker_RemoveWidget(TWidgetUpdateChecker *self, slim_opaque in_node_id);
slim_int TWidgetUpdateChecker_WidgetStartChecking(TWidgetUpdateChecker *self);
void TWidgetUpdateChecker_WidgetAbort(TWidgetUpdateChecker *self);
slim_int TWidgetUpdateChecker_GetWidgetUpdateCheckState(TWidgetUpdateChecker *self);
slim_int TWidgetUpdateChecker_GetWidgetUpdateErrorCode(TWidgetUpdateChecker *self);
slim_bool TWidgetUpdateChecker_GetWidgetUpdateInfo(TWidgetUpdateChecker *self, slim_opaque in_node_id, TWidgetContentUpdateInfo *out_info);
void TWidgetUpdateChecker_DeleteWidgetUpdateInfo(TWidgetUpdateChecker *self);
slim_int TWidgetUpdateChecker_PlayerStartChecking(TWidgetUpdateChecker *self, TWidgetPlayerInfo *in_info);
void TWidgetUpdateChecker_PlayerAbort(TWidgetUpdateChecker *self);
slim_int TWidgetUpdateChecker_GetPlayerUpdateCheckState(TWidgetUpdateChecker *self);
slim_int TWidgetUpdateChecker_GetPlayerUpdateErrorCode(TWidgetUpdateChecker *self);
slim_bool TWidgetUpdateChecker_GetPlayerUpdateInfo(TWidgetUpdateChecker *self, TWidgetPlayerUpdateInfo *out_info);
void TWidgetUpdateChecker_DeletePlayerUpdateInfo(TWidgetUpdateChecker *self);

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#endif /* WIDGET_UPDATE_CHECKER_H_PRIVATE */

