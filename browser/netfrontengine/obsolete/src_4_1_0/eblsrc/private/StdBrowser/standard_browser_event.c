/*
	standard_browser_event.c
	Copyright(c) 2004-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <apps/browser/private.h>
#include <wave/apps/browser/stdbrwsr.h>

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
#include <sdk/custom/cehtml/custom_cehtml.h>
#endif /* CE-HTML Extension */

static void
TStandardBrowser_NotifyChangeSecureZone(TStandardBrowser self, slim_bool in_secure_zone_in)
{
	slim_bool do_notify = slim_true;
	TRepository *repository;
	TRepositoryData data;

	repository = TStandardBrowser_Repository(self);
	if (TRepository_CollectionReadItem(repository, STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_NOTIFY_SECURE_ZONE, &data)
		&& data.fType == SLIM_PROFILE_TYPE_INTEGER) {
		do_notify = data.fValue.fInteger;
	}

	if (do_notify) {
		CommonUtil_NotificationDialog(TStandardBrowser_Wave(self), (in_secure_zone_in ? GetText(IDS_BR_M_SECUREZONESTATUS_IN) : GetText(IDS_BR_M_SECUREZONESTATUS_OUT)));
	}
}

static void
TStandardBrowser_NotifyWindowActivate(TStandardBrowser self, TAWSWindow in_wnd)
{
	iTStandardBrowser *iself;
	TAppBrowser app;
	TWnd window;
	TBrowserWindow *bw;
	TURLString url;
	slim_bool is_secure;

	app = TStandardBrowser_AppBrowser(self);
	window = (TWnd)in_wnd;
	bw = TWindowCompo_BrowserWindow(window);
	iself = TStandardBrowser_Lock(self);
	if (bw) {
		is_secure = TBrowserLib_WindowIsRootDocSecure(TAppBrowser_BrowserLib(app), bw);
		iself->fIsSecurePage = is_secure;
		if (iself->fSSLIcon) {
			TSSLIconWnd_SetSSL(iself->fSSLIcon, is_secure);
		}
		if (iself->fURLTextBox){
			url = TBrowser_WindowMakeRootPaneURL(TAppBrowser_Browser(app), bw);
			if (url == slim_nil) {
				url = URLString_NewCS(SLIM_T(""));
			}
			if (url) {
				TTextBoxCompo_SetFS(iself->fURLTextBox, url);
				TWnd_InvalContentRect(iself->fURLTextBox);
				if (iself->fEnterURLDialog) {
					TEnterURLDialog_SetURL(iself->fEnterURLDialog, url);
				}
				if (iself->fTranslateDialog) {
					TTranslateDialog_SetURL(iself->fTranslateDialog, url);
				}
				TURLString_Delete(url);
			} else {
				SLIM_DP(("TStandardBrowser_NotifyWindowActivate(): Out of memory"));
			}
		}
	}
	TStandardBrowser_Unlock(self);
	TStandardBrowser_UpdateScrollIndicator(self);
}

static slim_bool
TStandardBrowser_HandleInitialize(TStandardBrowser self, TAppBrowser in_app, TApplicationEvent *in_event)
{
	if (TStandardBrowser_Initialize(self, in_app)) {
		TApplication_ClassEventProc(in_app, in_event);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TStandardBrowser_HandleStart(TStandardBrowser self, TApplicationEvent *in_event)
{
	TAppBrowser app;

	app = TStandardBrowser_AppBrowser(self);
	if (TStandardBrowser_Start(self)) {
		/* delay start message */
		TApplicationEvent event;
		slim_memcpy(&event, in_event, sizeof(TApplicationEvent));
		event.fID = APPLICATION_EVENT_MESSAGE;
		TApplication_PostEvent(app, &event);
		return slim_true;
	} else {
		/* quit application */
		TApplication_Delete(app, app);
		return slim_false;
	}
}

static slim_bool
TStandardBrowser_HandleStop(TStandardBrowser self, TApplicationEvent *in_event)
{
	return TStandardBrowser_Stop(self);
}

static slim_bool
TStandardBrowser_HandleFinalize(TStandardBrowser self, TApplicationEvent *in_event)
{
	return TStandardBrowser_Finalize(self);
}

static slim_bool
TStandardBrowser_HandleMessage(TStandardBrowser self, TApplicationEvent *in_event)
{
	TAppBrowser app;
	TBrowser *browser;
	TString str;

	app = TStandardBrowser_AppBrowser(self);
	browser = TAppBrowser_Browser(app);
	switch (in_event->fSubType) {
	case APP_BROWSER_START_HOME:
		TStandardBrowser_GoStart(self);
		break;
	case APP_BROWSER_START_URL:
		str = (TString)in_event->fArg;
		if (str) {
			TAppBrowser_SetLocation(app, TString_Lock(str));
			TString_Unlock(str);
			TString_Delete(str);
		}
		break;

#if defined(SLIM_CONFIG_USE_PAGESAVE_SLIM) || defined(SLIM_CONFIG_USE_PAGESAVE_MHT)
	case APP_BROWSER_START_PAGESAVEINFO:
		{
			slim_handle handle;
			TBrowserPageSaveInfo *info;
			handle = (slim_handle)in_event->fArg;
			if (handle) {
				info = slim_handle_lock(handle);
				TAppBrowser_ReadPageSaveInfo(app, info);
				TBrowser_FinalizePageSaveInfo(browser, info);
				slim_handle_unlock(handle);
				slim_handle_free(handle);
			}
		}
		break;
#endif
	case APP_BROWSER_NOTIFY_CHANGESECUREZONE:
		TStandardBrowser_NotifyChangeSecureZone(self, (slim_bool)in_event->fArg);
		break;
	case APP_BROWSER_NOTIFY_PROGRESS:
	case APP_BROWSER_NOTIFY_SETSTATUS:
	case APP_BROWSER_NOTIFY_MEMORYCRISIS:
		break;
	case APP_BROWSER_NOTIFY_WINDOW_ACTIVATE:
		TStandardBrowser_NotifyWindowActivate(self, (TAWSWindow)in_event->fArg);
		break;
	case APP_BROWSER_NOTIFY_FOCUS:
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	/* need to invoke class event handler */
	return slim_false;
}

static slim_bool
TStandardBrowser_HandleActivate(TStandardBrowser self, TApplicationEvent *in_event)
{
	return slim_false;
}

static slim_bool
TStandardBrowser_HandleNetwork(TStandardBrowser self, TNetManager *in_netmngr, slim_int in_notify, slim_int in_ifid, TApplicationEvent *in_event)
{
	iTStandardBrowser* iself;

	iself = TStandardBrowser_Lock(self);

	if (iself->fConnectStateIcon || iself->fConnectionIcon) {
		switch (in_ifid) {
		case STANDARD_NETIF_LAN_IFID:
			/* set LAN state */;
			break;
		case STANDARD_NETIF_PPP_IFID:
			/* set PPP state */;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

		switch (in_notify) {
		case NETMANAGER_NOTIFY_STARTCONNECT:
			break;
		case NETMANAGER_NOTIFY_CONNECTED:
			TStandardBrowser_SetConnectionState(self, slim_true);
			break;
		case NETMANAGER_NOTIFY_DISCONNECT:
			TStandardBrowser_SetConnectionState(self, slim_false);
			break;
		case NETMANAGER_NOTIFY_TIMEOUT:
			break;
		case NETMANAGER_NOTIFY_ERROR:	 /* < 0 is an error value. - Values other than one Specify for every Interface. */
		default:
			if (in_notify <= NETMANAGER_NOTIFY_ERROR) {
				/* network error */
			} else {
				/* unkonwn value */
				SLIM_ASSERT(slim_false);
			}
			break;
		}
	}
	TStandardBrowser_Unlock(self);

	return slim_false;
}

static void
StandardBrowser_MessageTidy(TApplicationClass *in_class, TApplicationEvent *in_event, TBrowser *in_browser)
{
	switch (in_event->fSubType) {
	case APP_BROWSER_START_HOME:
		break;
	case APP_BROWSER_START_URL:
		if (in_event->fArg)
			TString_Delete((TString)in_event->fArg);
		break;

#if defined(SLIM_CONFIG_USE_PAGESAVE_SLIM) || defined(SLIM_CONFIG_USE_PAGESAVE_MHT)
	case APP_BROWSER_START_PAGESAVEINFO:
		{
			slim_handle	handle;
			TBrowserPageSaveInfo *info;
			handle = (slim_handle)in_event->fArg;
			if (handle) {
				info = slim_handle_lock(handle);
				TBrowser_FinalizePageSaveInfo(in_browser, info);
				slim_handle_unlock(handle);
				slim_handle_free(handle);
			}
		}
		break;
#endif
	default:
		SLIM_ASSERT(slim_false);
	}
}

void
StandardBrowser_EventTidyProc(TApplicationClass *in_class, TApplicationEvent *in_event)
{
	switch (in_event->fID) {
	case APPLICATION_EVENT_START:
	case APPLICATION_EVENT_MESSAGE:
		StandardBrowser_MessageTidy(in_class, in_event, slim_nil);
		break;
	case APPLICATION_EVENT_NEW:
	case APPLICATION_EVENT_STOP:			/* stop application */
	case APPLICATION_EVENT_QUIT:			/* Task finish (all applications stop) */
	case APPLICATION_EVENT_SUSPEND:		/* suspend */
	case APPLICATION_EVENT_RESUME:		/* resume */
	case APPLICATION_EVENT_ACTIVATE:
	case APPLICATION_EVENT_DEACTIVATE:
	case APPLICATION_EVENT_NEWHANDLER:
	case APPLICATION_EVENT_MEMORYCRISIS:	/* memory crisis */
	case APPLICATION_EVENT_CRISISRECOVERY:	/* memory crisis recovery */
	case APPLICATION_EVENT_FORCECOMEBACK:	/* memory crisis comeback */
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

slim_bool
StandardBrowser_EventProc(TAppBrowser in_app, TApplicationEvent *in_event)
{
	slim_bool ret = slim_false;
	TStandardBrowser self;

	self = (TStandardBrowser)TApplication_UserData(in_app);

	switch (in_event->fID) {
	case APPLICATION_EVENT_INITIALIZE:
		SLIM_ASSERT(self == slim_nil);
		self = StandardBrowser_New(in_app);
		if (self == slim_nil) {
			TApplication_Terminate(in_app, in_app);
			return slim_true;
		}
		ret = TStandardBrowser_HandleInitialize(self, in_app, in_event);
		break;
	case APPLICATION_EVENT_START:
		ret = TStandardBrowser_HandleStart(self, in_event);
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
		if (!ret) {
			break;
		}
		ret = StandardBrowser_CEAChangeUserAgent(in_app);
#endif
		break;
	case APPLICATION_EVENT_MESSAGE:
		if (self) {
			ret = TStandardBrowser_HandleMessage(self, in_event);
		}
		break;
	case APPLICATION_EVENT_STOP:
		ret = TStandardBrowser_HandleStop(self, in_event);
		break;
	case APPLICATION_EVENT_QUIT:
		ret = TStandardBrowser_HandleFinalize(self, in_event);
		break;
	case APPLICATION_EVENT_ACTIVATE:
		ret = TStandardBrowser_HandleActivate(self, in_event);
		break;
	case APPLICATION_EVENT_NETWORK:
		ret = TStandardBrowser_HandleNetwork(self, (TNetManager *)in_event->fArg, in_event->fSubType, in_event->fModifiers, in_event);
		break;
	case APPLICATION_EVENT_SUSPEND:
	case APPLICATION_EVENT_RESUME:
	case APPLICATION_EVENT_DEACTIVATE:
	case APPLICATION_EVENT_NEWHANDLER:
	case APPLICATION_EVENT_MEMORYCRISIS:	/* memory crisis */
	case APPLICATION_EVENT_CRISISRECOVERY:	/* memory crisis recovery */
	case APPLICATION_EVENT_FORCECOMEBACK:	/* memory crisis comeback */
		/* need to invoke class event handler */
		ret = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

