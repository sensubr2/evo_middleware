/*
	widgetlog.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/slim.h>
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/nf/applog/nf_applog.h>

#ifndef SLIM_WIDGET_LOG_H_PUBLIC
#define SLIM_WIDGET_LOG_H_PUBLIC

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_WIDGET_LOG_TAG_EVENT_ID = 0,
	SLIM_WIDGET_LOG_TAG_CONTENT_ID
};

enum {
	SLIM_WIDGET_LOG_EVENT_APP_START = 0,
	SLIM_WIDGET_LOG_EVENT_APP_END,
	SLIM_WIDGET_LOG_EVENT_INSTALL,
	SLIM_WIDGET_LOG_EVENT_UNINSTALL,
	SLIM_WIDGET_LOG_EVENT_LOAD,
	SLIM_WIDGET_LOG_EVENT_UNLOAD,
	SLIM_WIDGET_LOG_EVENT_DOCK,
	SLIM_WIDGET_LOG_EVENT_FLOAT,
	SLIM_WIDGET_LOG_EVENT_MAXIMIZE,
	SLIM_WIDGET_LOG_EVENT_SUSPEND,
	SLIM_WIDGET_LOG_EVENT_RESUME,
	SLIM_WIDGET_LOG_EVENT_KEEPALIVE,
	SLIM_WIDGET_LOG_EVENTS
};

#define SLIM_WIDGET_LOG_KEEPALIVE_INTERVAL_MS 900000 /* It means 15min. 1000ms x 60sec. x 15min. */
#define WIDGET_LOG_ID SLIM_T("widget")

struct TBrowserCommand_WidgetLogNotifyInfo_ {
	TAppLogNotifyInfo fNotifyInfo;
};
typedef struct TBrowserCommand_WidgetLogNotifyInfo_ TBrowserCommand_WidgetLogNotifyInfo;

/*private*/
void TBrowser_WidgetInfoNotifyInfoCallback(slim_opaque in_aux, TAppLogNotifyInfo *in_info);
TAppLogManager *TBrowser_AppLogManager(TBrowser *self);
slim_bool Widget_AppLog_Initialize(TWidgetClass *in_class, TBrowser *in_browser);
void Widget_AppLog_Finalize(TWidgetClass *in_class);
slim_int TBrowser_WidgetRegisterEventLogPrivate(TBrowser *self, TBrowserWindow *in_window, slim_int in_event_id);
void TBrowser_WidgetLogRequestUpdateByConnection(TBrowser *self);

/*The following APIs are specific for TBrowser*/
SLIM_API slim_int TBrowser_WidgetLogProgress(TBrowser *self);

/*The following APIs are common with TBrowswer and TBrowserLib*/
SLIM_API void TBrowser_WidgetLogSetPref(TBrowser *self, TAppLogManagerPrefSet *in_set);
SLIM_API slim_int TBrowser_WidgetLogSetAuthInfo(TBrowser *self, slim_char *in_user_id, slim_char *in_pass, slim_char *in_url);
SLIM_API slim_int TBrowser_WidgetLogAddPreferenceXML(TBrowser *self, slim_char *in_xml, slim_int in_xml_len);
SLIM_API slim_int TBrowser_WidgetRegisterEventLog(TBrowser *self, slim_char *in_id, slim_int in_event_id);
SLIM_API void TBrowser_WidgetLogRequestUpdate(TBrowser *self);
SLIM_API void TBrowser_WidgetLogReplyToQueryUpdate(TBrowser *self, slim_bool in_ok);
SLIM_API void TBrowser_WidgetLogAbortUpdate(TBrowser *self);


/* from deleted brwwdgetlog.h */

typedef void (*TBrowser_WidgetLogNotifyInfoCallback)(TBrowser *self, TAppLogNotifyInfo *in_info, slim_opaque in_aux);

SLIM_API void TBrowser_WidgetLogSetNotifyInfoCallback(TBrowser *self, TBrowser_WidgetLogNotifyInfoCallback in_callback, slim_opaque in_aux);

SLIM_END_C_LINKAGE

#endif /* SLIM_WIDGET_LOG_H_PUBLIC */
