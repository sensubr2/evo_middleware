/*
	nf_widget_log.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/widget/widgetplayer/widget/widgetlog.h>

TAppLogManager *
TBrowser_AppLogManager(TBrowser *self)
{
	TWidgetClass *classe;

	classe = TBrowser_WidgetClass(self);
	return &classe->fAppLogManager;
}

static void
TBrowserCommand_WidgetLogNotifyInfo_Tidy(TBrowserCommand *self)
{
	TBrowserCommand_WidgetLogNotifyInfo *cmd;

	if (self->u.User.fUserData == slim_nil) {
		return;
	}
	cmd = (TBrowserCommand_WidgetLogNotifyInfo *)self->u.User.fUserData;

	switch (cmd->fNotifyInfo.fType) {
	case SLIM_APPLOG_MNGR_NOTIFY_AUTH_NOTFOUND_ERROR:
		TURLString_Delete(cmd->fNotifyInfo.u.AuthNotFoundError.fURL);
		break;
	case SLIM_APPLOG_MNGR_NOTIFY_HTTP_ERROR:
		TString_Delete(cmd->fNotifyInfo.u.HTTPError.fId);
		TURLString_Delete(cmd->fNotifyInfo.u.HTTPError.fURL);
		break;
	case SLIM_APPLOG_MNGR_NOTIFY_HTTP_STATUS_CODE_ERROR:
		TString_Delete(cmd->fNotifyInfo.u.HTTPStatusCodeError.fId);
		TURLString_Delete(cmd->fNotifyInfo.u.HTTPStatusCodeError.fURL);
		break;
	case SLIM_APPLOG_MNGR_QUERY_UPDATE_START:
	case SLIM_APPLOG_MNGR_NOTIFY_BUFFER_ERROR:
	case SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED:
	case SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	slim_memory_free(self->u.User.fUserData);
	self->u.User.fUserData = slim_nil;
}

static slim_bool
TBrowser_WidetLogPostNotifyInfo(TBrowser *self, TAppLogNotifyInfo *in_info)
{
	TBrowserCommand_WidgetLogNotifyInfo *cmd;
	slim_bool ok;

	cmd = slim_memory_zeroalloc(sizeof(TBrowserCommand_WidgetLogNotifyInfo));
	if (cmd == slim_nil) {
		return slim_false;
	}
	cmd->fNotifyInfo.fType = in_info->fType;
	cmd->fNotifyInfo.fAppLogManager = in_info->fAppLogManager;
	switch (in_info->fType) {
	case SLIM_APPLOG_MNGR_QUERY_UPDATE_START:
		cmd->fNotifyInfo.u.QueryUpdate.fReason = in_info->u.QueryUpdate.fReason;
		break;
	case SLIM_APPLOG_MNGR_NOTIFY_AUTH_NOTFOUND_ERROR:
		cmd->fNotifyInfo.u.AuthNotFoundError.fURL = URLString_NewUS(in_info->u.AuthNotFoundError.fURL);
		if (slim_nil == cmd->fNotifyInfo.u.AuthNotFoundError.fURL) {
			goto error;
		}
		break;
	case SLIM_APPLOG_MNGR_NOTIFY_HTTP_ERROR:
		cmd->fNotifyInfo.u.HTTPError.fErrorCode = in_info->u.HTTPError.fErrorCode;
		cmd->fNotifyInfo.u.HTTPError.fId = String_NewTS(in_info->u.HTTPError.fId);
		if (cmd->fNotifyInfo.u.HTTPError.fId == slim_nil) {
			goto error;
		}
		cmd->fNotifyInfo.u.HTTPError.fURL = URLString_NewUS(in_info->u.HTTPError.fURL);
		if (cmd->fNotifyInfo.u.HTTPError.fURL == slim_nil) {
			TString_Delete(cmd->fNotifyInfo.u.HTTPError.fId);
			goto error;
		}
		break;
	case SLIM_APPLOG_MNGR_NOTIFY_HTTP_STATUS_CODE_ERROR:
		cmd->fNotifyInfo.u.HTTPStatusCodeError.fStatusCode = in_info->u.HTTPStatusCodeError.fStatusCode;
		cmd->fNotifyInfo.u.HTTPStatusCodeError.fId = String_NewTS(in_info->u.HTTPStatusCodeError.fId);
		if (cmd->fNotifyInfo.u.HTTPStatusCodeError.fId == slim_nil) {
			goto error;
		}
		cmd->fNotifyInfo.u.HTTPStatusCodeError.fURL = URLString_NewUS(in_info->u.HTTPStatusCodeError.fURL);
		if (cmd->fNotifyInfo.u.HTTPStatusCodeError.fURL == slim_nil) {
			TString_Delete(cmd->fNotifyInfo.u.HTTPStatusCodeError.fId);
			goto error;
		}
		break;
	case SLIM_APPLOG_MNGR_NOTIFY_BUFFER_ERROR:
	case SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED:
	case SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	ok = TBrowser_PostUserCommand(self, SLIM_BRCOMMAND_WIDGET_APPLOG_NOTIFY_INFO, 0, slim_nil,
								  slim_nil, TBrowserCommand_WidgetLogNotifyInfo_Tidy,
								  slim_nil, (slim_opaque)cmd);
	if (!ok) {
		goto error;
	}

	return ok;

error:
	slim_memory_free(cmd);
	return slim_false;
}

void
TBrowser_WidgetInfoNotifyInfoCallback(slim_opaque in_aux, TAppLogNotifyInfo *in_info)
{
	slim_bool ok;
	TBrowser *self;

	self = (TBrowser *)in_aux;
	ok = TBrowser_WidetLogPostNotifyInfo(self, in_info);
	if (!ok) {
		TBrowser_WidgetLogAbortUpdate(self);
	}
}

SLIM_API slim_int
TBrowser_WidgetLogProgress(TBrowser *self)
{
	slim_int sleep;
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return SLIM_INT_MAX;
	}
	mgr = TBrowser_AppLogManager(self);
	sleep = TAppLogManager_Progress(mgr);
	return sleep;
}

SLIM_API void
TBrowser_WidgetLogReplyToQueryUpdate(TBrowser *self, slim_bool in_ok)
{
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return;
	}
	mgr = TBrowser_AppLogManager(self);
	TAppLogManager_ReplyToQueryUpdate(mgr, in_ok);
}

SLIM_API void
TBrowser_WidgetLogAbortUpdate(TBrowser *self)
{
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return;
	}
	mgr = TBrowser_AppLogManager(self);
	TAppLogManager_Abort(mgr);
}

static void
TBrowser_WidgetLogRequestUpdateX(TBrowser *self, slim_int in_reason)
{
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return;
	}
	mgr = TBrowser_AppLogManager(self);
	TAppLogManager_RequestUpdate(mgr, in_reason);
}

void
TBrowser_WidgetLogRequestUpdateByConnection(TBrowser *self)
{
	TBrowser_WidgetLogRequestUpdateX(self, SLIM_APPLOG_REQUEST_UPDATE_BY_CONNECT_CHANCE);
}

SLIM_API void
TBrowser_WidgetLogRequestUpdate(TBrowser *self)
{
	TBrowser_WidgetLogRequestUpdateX(self, SLIM_APPLOG_REQUEST_UPDATE_BY_APP);
}

SLIM_API slim_int
TBrowser_WidgetLogAddPreferenceXML(TBrowser *self, slim_char *in_xml, slim_int in_xml_len)
{
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return SLIM_E_INVAL;
	}
	mgr = TBrowser_AppLogManager(self);
	return TAppLogManager_AddPreferenceXML(mgr, in_xml, in_xml_len);
}

SLIM_API slim_int
TBrowser_WidgetRegisterEventLog(TBrowser *self, slim_char *in_id, slim_int in_event_id)
{
	slim_byte *value, *p;
	slim_char *id;
	slim_int id_len, value_len, ret;
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (in_event_id != SLIM_WIDGET_LOG_EVENT_INSTALL && in_event_id != SLIM_WIDGET_LOG_EVENT_UNINSTALL) {
		return SLIM_E_INVAL;
	}
	id = in_id;
	if (in_id == slim_nil) {
		id = SLIM_T("");
	}

	mgr = TBrowser_AppLogManager(self);

	value_len = 3;/*SLIM_WIDGET_LOG_TAG_EVENT_ID + id + SLIM_WIDGET_LOG_TAG_CONTENT_ID*/
	id_len = slim_strlen(id) + 1;
	value_len += id_len;
	value = slim_memory_alloc(value_len);
	if (value == slim_nil) {
		return SLIM_E_NOMEM;
	}
	p = value;
	*p++ = SLIM_WIDGET_LOG_TAG_EVENT_ID;
	*p++ = (slim_byte)in_event_id;
	*p++ = SLIM_WIDGET_LOG_TAG_CONTENT_ID;
	slim_memcpy(p, id, id_len);
	p += id_len;
	
	ret = TAppLogManager_PutLog(mgr, WIDGET_LOG_ID, value, value_len);
	slim_memory_free(value);
	return ret;
}

SLIM_API slim_int
TBrowser_WidgetLogSetAuthInfo(TBrowser *self, slim_char *in_user_id, slim_char *in_pass, slim_char *in_url)
{
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return SLIM_E_INVAL;
	}
	mgr = TBrowser_AppLogManager(self);
	return TAppLogManager_SetAuthInfo(mgr, in_user_id, in_pass, in_url);
}

SLIM_API void
TBrowser_WidgetLogSetPref(TBrowser *self, TAppLogManagerPrefSet *in_set)
{
	TAppLogManager *mgr;

	if (self == slim_nil) {
		return;
	}
	mgr = TBrowser_AppLogManager(self);
	TAppLogManager_SetPref(mgr, in_set);
}

slim_bool
Widget_AppLog_Initialize(TWidgetClass *in_class, TBrowser *in_browser)
{
	slim_bool ok;
	slim_int ret, pre_size, url_size, post_size;
	TAppLogManagerInitInfo applog_init_info;
	TAppLogManager *mgr;
	slim_char *preference_xml;

	mgr = &in_class->fAppLogManager;

	applog_init_info.fHTTPStreamClass = TBrowser_HTTPStreamClass(in_browser);
	applog_init_info.fWakeupCallback = (AppLogManager_WakeupCallback)TBrowser_WakeUpApplication;
	applog_init_info.fWakeupCallbackAux = (slim_opaque)in_browser;
	ok = TAppLogManager_Initialize(mgr, &applog_init_info);
	if (!ok) {
		return slim_false;
	}
	pre_size = slim_strlen(SLIM_APPLOG_DEFAULT_PREFERENCE_XML_PRE);
	url_size = slim_strlen(SLIM_APPLOG_DEFAULT_SERVER_URL);
	post_size = slim_strlen(SLIM_APPLOG_DEFAULT_PREFERENCE_XML_POST);

	preference_xml = slim_memory_alloc(pre_size + url_size + post_size);
	if (preference_xml == slim_nil) {
		TAppLogManager_Finalize(mgr);
		return slim_false;
	}
	slim_memcpy(preference_xml, SLIM_APPLOG_DEFAULT_PREFERENCE_XML_PRE, pre_size);
	slim_memcpy(preference_xml + pre_size, SLIM_APPLOG_DEFAULT_SERVER_URL, url_size);
	slim_memcpy(preference_xml + pre_size + url_size, SLIM_APPLOG_DEFAULT_PREFERENCE_XML_POST, post_size);
	ret = TAppLogManager_AddPreferenceXML(mgr, preference_xml, pre_size + url_size + post_size);
	slim_memory_free(preference_xml);
	if (ret != SLIM_E_OK) {
		TAppLogManager_Finalize(mgr);
		return slim_false;
	}
	TAppLogManager_SetNotifyInfoCallback(mgr, TBrowser_WidgetInfoNotifyInfoCallback, (slim_opaque)in_browser);
	return slim_true;
}

void
Widget_AppLog_Finalize(TWidgetClass *in_class)
{
	TAppLogManager_Finalize(&in_class->fAppLogManager);
}

SLIM_API void
TBrowser_WidgetLogSetNotifyInfoCallback(TBrowser *self, TBrowser_WidgetLogNotifyInfoCallback in_callback, slim_opaque in_aux)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;

	if (self == slim_nil || in_callback == slim_nil) {
		return;
	}
	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	if (pix == slim_pix_nil) {
		SLIM_ASSERT(slim_false);
		return;
	}
	param_widget = TBrowser_LocateLocalParam(self, pix);
	param_widget->fNotifyLogInfoCallback = in_callback;
	param_widget->fNotifyLogInfoCallbackAux = in_aux;
	TBrowser_UnlocateLocalParam(self, pix);
}

#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */
