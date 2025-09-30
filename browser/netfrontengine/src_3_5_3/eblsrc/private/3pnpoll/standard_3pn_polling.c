/*
	standard_3pn_polling.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/



#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include "slim/wave/wvpeer.h"
#include <slim/app/pollingc.h>
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
/* EBL related header files */
#include "ebl.h"
#include "eblprivate.h"
#include "StdBrowser/windw3pn.h"

void
TApp3PNPolling_Tidy(slim_opaque self)
{
	TPollingClient client;
	TPtrList *list;
	slim_pix pix;

	sEBL		*iself;


	iself = slim_handle_lock(self);

	SLIM_ASSERT(iself);

	list = &iself->fClientList;
	pix = TPtrList_First(list);
	while (pix != slim_pix_nil) {
		client = TPtrList_GetItem(list, pix);
		SLIM_ASSERT(client);
		TPollingClient_Tidy(client);
		pix = TPtrList_Next(list, pix);
	}

	TPtrList_MakeEmpty(list);
	TPtrList_Finalize(list);

	if (iself->fHeader) {
		TString_Delete(iself->fHeader);
		iself->fHeader = slim_nil;
	}
	iself->fChannelClass = slim_nil;
	
	slim_handle_unlock(self);

}


slim_bool
Standard3PNPolling_Initialize(slim_opaque self)
{

	sEBL		*iself;
	slim_bool ret;
	TBrowser *browser;

	iself = slim_handle_lock(self);
	
	ret = TPtrList_Initialize(&iself->fClientList);
	if (!ret) {
		SLIM_DP(("TPtrList_Initialize() failed."));
	}
	iself->fHeader = slim_nil;	
	browser = iself->browserLib->fBrowser;
	iself->fChannelClass = TBrowser_HTTPChannelClass(browser);
	
	slim_handle_unlock(self);

	return ret;


	
}

void
Standard3PNPolling_Finalize(slim_opaque self)
{
	TApp3PNPolling_Tidy(self);
	return;
}


slim_int
TApp3PNPolling_Progress(slim_opaque self, slim_int in_flag)
{

	TPollingClient client;
	TPtrList *list;
	slim_int last_error;
	slim_int sleep = -1, sleep_tmp;
	slim_pix pix, next_pix;
	sEBL		*iself;


	iself = slim_handle_lock(self);


	list = &iself->fClientList;
	if (TPtrList_Length(list) == 0) {
		slim_handle_unlock(self);
		return -1;
	}

	pix = TPtrList_First(list);
	while (pix != slim_pix_nil) {
		next_pix = TPtrList_Next(list, pix);
		client = TPtrList_GetItem(list, pix);
		SLIM_ASSERT(client);
		sleep_tmp = TPollingClient_Progress(client);
		last_error = TPollingClient_LastErrorCode(client);
		switch (last_error) {
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
		case SLIM_POLLING_E_TIMEOUT:
			TApp3PNPolling_Delete_PollingClient(self, pix);
			break;
#endif
		case SLIM_POLLING_E_NOMEM:
			TApp3PNPolling_Delete_PollingClient(self, pix);
			break;
		default:
			break;
		}
		if (sleep == -1 || sleep_tmp == -1) {
			sleep = SLIM_MAX(sleep_tmp, sleep);
		} else {
			sleep = SLIM_MIN(sleep_tmp, sleep);
		}
		pix = next_pix;
	}
	slim_handle_unlock(self);

	return sleep;
}



void
TApp3PNPolling_Delete_PollingClient(slim_opaque self, slim_pix in_pix)
{
	TPtrList *list;
	TPollingClient client;
	sEBL		*iself;


	iself = slim_handle_lock(self);

	if (in_pix == slim_pix_nil) {
		return;
	}

	SLIM_ASSERT(iself);
	list = &iself->fClientList;
	client = TPtrList_GetItem(list, in_pix);
	SLIM_ASSERT(client);
	TPollingClient_Tidy(client);
	TPtrList_Remove(list, in_pix);
	slim_handle_unlock(self);
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_END);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	return;
}

slim_int
TApp3PNPolling_Add_PollingClient(slim_opaque self, TURLString in_url, TString in_name, TString in_type, slim_int in_period)
{
	TPtrList *list;
	TPollingClient client;
	slim_pix pix;
	sEBL		*iself;


	iself = slim_handle_lock(self);


	client = PollingClient_New(self, in_url, in_name, in_type, in_period);
	
	if (client == slim_nil) {
		return SLIM_E_NOMEM;
	}
	
	SLIM_ASSERT(iself);

	list = &iself->fClientList;
	pix = TPtrList_Append(list, client);
	if (pix == slim_pix_nil) {
		TPollingClient_Tidy(client);
		slim_handle_unlock(self);
		return SLIM_E_NOMEM;
	}
	slim_handle_unlock(self);
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/	
	ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_BEGIN);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	return SLIM_E_OK;
}


slim_pix
TApp3PNPolling_Check_PollingClient(slim_opaque self, TURLString in_url)
{
	TPtrList *list;
	TPollingClient client;
	slim_pix pix;
	TURLString p_url;
	sEBL		*iself;


	iself = slim_handle_lock(self);
	SLIM_ASSERT(iself);

	list = &iself->fClientList;	
	pix = TPtrList_First(list);
	while (pix != slim_pix_nil) {
		client = TPtrList_GetItem(list, pix);
		SLIM_ASSERT(client);
		p_url = TPollingClient_PollingURL(client);
		if (TURLString_EqualUS(in_url, p_url)) {
			slim_handle_unlock(self);
			return pix;
		}
		pix = TPtrList_Next(list, pix);
	}
	slim_handle_unlock(self);
	
	return slim_pix_nil;
}

slim_int
TApp3PNPolling_Update_PollingClient(slim_opaque self, slim_pix in_pix, TString in_name, TString in_type, slim_int in_period)
{
	TPtrList *list;
	TPollingClient client;
	slim_int ret;
	sEBL		*iself;


	iself = slim_handle_lock(self);
	SLIM_ASSERT(iself);

	list = &iself->fClientList;	
	client = TPtrList_GetItem(list, in_pix);
	SLIM_ASSERT(client);
	ret = TPollingClient_Update(client, in_name, in_type, in_period);
	slim_handle_unlock(self);

	return ret;
}

slim_int
TApp3PNPolling_TotalNum(slim_opaque self)
{
	slim_int ret;
	sEBL		*iself;


	iself = slim_handle_lock(self);
	
	ret = TPtrList_Length(&iself->fClientList);
	slim_handle_unlock(self);
	
	return ret;
}

void
TApp3PNPolling_Close_Window(slim_opaque self, TURLString in_url)
{

	TStandardBrowser_3PN_Close_Window(self, in_url);
	return;
}



TString
TApp3PNPolling_LastNotifyID(slim_opaque self)
{

	return TStandardBrowser_3PN_Poll_LastNotifyID(self);
}

slim_bool
TApp3PNPolling_SetHTTPHeader(slim_opaque self)
{
	TBrowser *browser;
	TBrowserPane *root_pane;
	TContent content;
	TContentSpec content_spec;
	TString header, auxheader;
	TStringFormatCookie cookie;
	sEBL		*iself;

	TBrowserLibWindow *blw;
	TBrowserWindow *bw;
	TBrowserLib	 *bl;
	
	iself = slim_handle_lock(self);
	
	if (iself->fHeader) {
		slim_handle_unlock(self);
		/* already set */
		return slim_true;
	}
	iself->fHeader = String_NewSS(slim_nil, 0);
	if (iself->fHeader == slim_nil) {
		goto nomem_exit;
	}

	bl = iself->browserLib;
	blw = bl->fLibWindow;
	bw = blw->fBrowserWindow;
	browser = bl->fBrowser;
	
	root_pane = TBrowserWindow_RootPane(bw);
	content = TBrowser_PaneContent(browser, root_pane);
	content_spec = TContent_ContentSpec(content);
	header = TContentSpec_RequestHeader(content_spec);
	auxheader = TBrowser_HTTPChannelClass(browser)->fAuxHeader;
	if (auxheader || header) {
		TString_ContinueFormat(iself->fHeader, &cookie, 0);
		if (auxheader) {
			if (!TString_FormatTS(iself->fHeader, &cookie, auxheader)) {
				goto nomem_exit;
			}
		}
		if (header) {
			if (!TString_FormatTS(iself->fHeader, &cookie, header)) {
				goto nomem_exit;
			}
		}
		TString_EndFormat(iself->fHeader, &cookie);
	}

	slim_handle_unlock(self);

	return slim_true;
nomem_exit:
	if (iself->fHeader) {
		TString_EndFormat(iself->fHeader, &cookie);
		TString_Delete(iself->fHeader);
		iself->fHeader = slim_nil;
	}
	slim_handle_unlock(self);
	return slim_false;
}

slim_bool
TApp3PNPolling_Add_Window(slim_opaque self, TURLString in_url, slim_int in_priority, TAWSWindow in_wnd, TString in_id)
{

	return TStandardBrowser_3PN_Add_Window(self, SLIM_3PN_WINDOW_TYPE_POLLING, in_url, in_priority, in_wnd, slim_nil, in_id);
}



TAWSWindow
TApp3PNPolling_SetLocation(slim_opaque self, TURLString in_url, slim_int in_priority, TString in_notify_id)
{

#if 0
	TApplicationManager *appmngr;
	TApplicationClass *browser_class;
	TAppBrowser app_brow;
	TStandardBrowser std_brow;
	TAWSWindow wnd = slim_nil;
	slim_bool need_newtab = slim_true;

	appmngr = TApplication_ApplicationManager(self);
	browser_class = TApplicationManager_FindClass(appmngr, STANDARD_APPNAME_BROWSER);
	app_brow = (TAppBrowser)browser_class->fApplication;

	if (app_brow == slim_nil) {
		/* start the browser */
		app_brow = TApplicationManager_Execute(appmngr, self, STANDARD_APPNAME_BROWSER, APP_BROWSER_START_URL, 0);
		if (app_brow == slim_nil) {
			SLIM_DP(("TApp3PNPolling_SetLocation:Can't start the browser!"));
			return slim_nil;
		}
		wnd = TAppBrowser_CurrentAWSWindow(app_brow);
		need_newtab = slim_false;
	}
	std_brow = (TStandardBrowser)TApplication_UserData(app_brow);
	SLIM_ASSERT(std_brow);
	
	if (wnd == slim_nil) {
		wnd = TStandardBrowser_3PN_CheckPriority(std_brow, in_priority);
		if (wnd) {
			need_newtab = slim_false;
			SLIM_DP(("TApp3PNPolling_SetLocation:Use lastdisplay window"));
		}
	}
	if (need_newtab) {
		wnd = TStandardBrowser_3PN_OpenNewTab(std_brow, app_brow);
	}

	if (wnd) {
		if (!TAppBrowser_WindowSetLocation(app_brow, wnd, TURLString_Lock(in_url))) {
			if (need_newtab) {
				TAppBrowser_BrowserWindowDelete(app_brow, wnd);
			}
			TURLString_Unlock(in_url);
			SLIM_DP(("TApp3PNPolling_SetLocation:TAppBrowser_WindowSetLocation failed!"));
			return slim_nil;
		}
		/* need to active window if use exist window */
		if (!need_newtab) {
			TStandardBrowser_3PN_ActiveWindow(std_brow, app_brow, wnd);
		}
		TURLString_Unlock(in_url);

		ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_DISPLAY);
	}

	return wnd;
#endif
	TURLString url = slim_nil;	
	sEBL* iself = slim_nil;
	hEBLPanel panel = slim_nil;
	hEBLPanel newPanel = slim_nil;
	TAWSWindow wnd = slim_nil;
	slim_bool need_newtab	= slim_true;
	slim_int priority;

	/* get url string */
	url = in_url;
	if (url == slim_nil) {
		goto error_exit;
	}

	iself = (sEBL *)slim_handle_lock(self);
	panel = iself->currentpanel;
	slim_handle_unlock(self);
	if(!panel)
		goto error_exit;
	
	/* check url */
	if (StandardBrowser_3PN_Multi_CheckCancelURL(self,  url)) {
		TURLString_Delete(url);
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:CancelURL"));
		return slim_nil;
	}
	if (StandardBrowser_3PN_Multi_CheckSameURL(self, url)) {
		TURLString_Delete(url);
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:SameURL"));
		return slim_nil;
	}

	/* get event priority string */
	priority = in_priority;
	if (priority == -1) {
		goto error_exit;
	}

	if (wnd == slim_nil) {
		/* check priority */
		wnd = TStandardBrowser_3PN_CheckPriority(self, priority);
		if (wnd) {
			need_newtab = slim_false;
			SLIM_DP(("StandardBrowser_3PN_Multi_Process:Use lastdisplay window"));
		}
		else
			goto error_exit;
	}
	if (need_newtab) {
		newPanel = TStandardBrowser_3PN_OpenNewTab(self);
	}
	
	if (0 > EBLPanel_setLocation(newPanel, TURLString_Lock(url))) {
		if (need_newtab) {
			EBLPanel_delete(newPanel);
		}
		TURLString_Unlock(url);
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:TAppBrowser_WindowSetLocation failed!"));
		goto error_exit;
	}

	if (!need_newtab) {
		TStandardBrowser_3PN_ActiveWindow(self, wnd);
	}	
	TURLString_Unlock(url);
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	ceaExt3PNPollingNotifyPeer(CEA_3PN_POLLING_STATUS_DISPLAY);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	
	return wnd;
error_exit:

	return slim_nil;
}


#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

