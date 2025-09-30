/*
	standard_browser_cehtml_3pn.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include "slim/wave/wvpeer.h"

/* EBL related header files */
#include "ebl.h"
#include "eblprivate.h"
#include "windw3pn.h"

#include "slim/private/package/libbrow/brwlibpv.h"
#include <slim/app/ce_apppeer.h>
#include <custom/cehtml/custom_cehtml.h>

static TWindow3PN
Window3PN_New(slim_int in_type, TURLString in_url, slim_int in_priority
			  , TAWSWindow in_wnd, TString in_name, TString in_id)
{
	TWindow3PN self;
	iTWindow3PN *iself;

	self = Window3PN_New0();
	if (self == slim_nil) {
		SLIM_DP(("Window3PN_New():handle alloc error"));
		return slim_nil;
	}

	iself = TWindow3PN_Locate(self);
	iself->fType = in_type;
	iself->fNotifyURL = in_url;
	iself->fPriority = in_priority;
	iself->fWindow = in_wnd;
	if (in_type == SLIM_3PN_WINDOW_TYPE_MULTICAST) {
		iself->u.Multi.fName = in_name;
	} else if (in_type == SLIM_3PN_WINDOW_TYPE_POLLING) {
		iself->u.Poll.fNotifyID = in_id;
	} else {
		SLIM_ASSERT(slim_false);
	}
	TWindow3PN_Unlocate(self);

	return self;
}

void
TWindow3PN_Tidy(TWindow3PN self)
{
	iTWindow3PN *iself;

	iself = TWindow3PN_Lock(self);
	if (iself->fNotifyURL) {
		TURLString_Delete(iself->fNotifyURL);
		iself->fNotifyURL = slim_nil;
	}
	if (iself->fType == SLIM_3PN_WINDOW_TYPE_MULTICAST) {
		TString_Delete(iself->u.Multi.fName);
		iself->u.Multi.fName = slim_nil;
	} else {
		TString_Delete(iself->u.Poll.fNotifyID);
		iself->u.Poll.fNotifyID = slim_nil;
	}
	iself->fPriority = SLIM_3PN_PRIORITY_NONE;
	iself->fWindow = slim_nil;
	TWindow3PN_Unlock(self);
	TWindow3PN_Delete0(self);
}

static slim_int
TWindow3PN_Type(TWindow3PN self)
{
	iTWindow3PN *iself;
	slim_int ret;

	iself = TWindow3PN_Locate(self);
	ret = iself->fType;
	TWindow3PN_Unlocate(self);

	return ret;
}

static TURLString
TWindow3PN_NotifyURL(TWindow3PN self)
{
	iTWindow3PN *iself;
	TURLString ret;

	iself = TWindow3PN_Locate(self);
	ret = iself->fNotifyURL;
	TWindow3PN_Unlocate(self);

	return ret;
}

static slim_int
TWindow3PN_Priority(TWindow3PN self)
{
	iTWindow3PN *iself;
	slim_int ret;

	iself = TWindow3PN_Locate(self);
	ret = iself->fPriority;
	TWindow3PN_Unlocate(self);

	return ret;
}

static TAWSWindow
TWindow3PN_Window(TWindow3PN self)
{
	iTWindow3PN *iself;
	TAWSWindow ret;

	iself = TWindow3PN_Locate(self);
	ret = iself->fWindow;
	TWindow3PN_Unlocate(self);

	return ret;
}

static TString
TWindow3PN_NotifyID(TWindow3PN self)
{
	iTWindow3PN *iself;
	TString ret;

	iself = TWindow3PN_Locate(self);
	ret = iself->u.Poll.fNotifyID;
	TWindow3PN_Unlocate(self);

	return ret;
}

static slim_int
StandardBrowser_3PN_Multi_SStoi(slim_char *in_s, slim_int in_len)
{
	SLIM_DP(("StandardBrowser_3PN_EventType_SStoi:%.*s", in_len, in_s));

	/* refer to [imgs_12_76_827612.pdf] Section 5.6.1.a about the string */
	if (slim_ss_streq_cs(in_s, in_len, SLIM_T("upnp:/general"))) {
		return SLIM_3PN_PRIORITY_GENERAL;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("upnp:/info"))) {
		return SLIM_3PN_PRIORITY_INFO;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("upnp:/warning"))) {
		return SLIM_3PN_PRIORITY_WARNING;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("upnp:/fault"))) {
		return SLIM_3PN_PRIORITY_FAULT;
	} else if (slim_ss_streq_cs(in_s, in_len, SLIM_T("upnp:/emergency"))) {
		return SLIM_3PN_PRIORITY_EMERGENCY;
	} else {
		SLIM_ASSERT(slim_false);
		return SLIM_3PN_PRIORITY_NONE;
	}
}

static slim_int
StandardBrowser_3PN_Multi_GetPriority(void)
{
	slim_int ret;
	slim_char *str;
	slim_int len = 0;
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	len = ceaExt3PNMultiCGetInfoPeer(slim_nil, CEA_3PN_MULTICASE_INFO_TYPE_PRIORITY);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	if (len > 0) {
		str = (slim_char *)slim_memory_zeroalloc(len + 1);
		if (str == slim_nil) {
			return -1;
		}
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
		len = ceaExt3PNMultiCGetInfoPeer(str, CEA_3PN_MULTICASE_INFO_TYPE_PRIORITY);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
		
	} else {
		str = SLIM_T("");
		len = 0;
	}
	ret = StandardBrowser_3PN_Multi_SStoi(str, len);
	if (len > 0) {
		slim_memory_free(str);
	}

	return ret;
}

static TString
StandardBrowser_3PN_Multi_GetName(void)
{
	TString ret;
	slim_char *str;
	slim_int len = 0;

#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	len = ceaExt3PNMultiCGetInfoPeer(slim_nil, CEA_3PN_MULTICASE_INFO_TYPE_NAME);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	if (len > 0) {
		str = (slim_char *)slim_memory_zeroalloc(len + 1);
		if (str == slim_nil) {
			return slim_nil;
		}
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
		len = ceaExt3PNMultiCGetInfoPeer(str, CEA_3PN_MULTICASE_INFO_TYPE_NAME);
		ret = String_NewSS(str, len);
		slim_memory_free(str);
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	} else {
		ret = String_NewCS(SLIM_T(""));
	}

	return ret;
}

static TURLString
StandardBrowser_3PN_Multi_GetURL(void)
{
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	TURLString ret;
	slim_char *str;
	
	str = (slim_char *)slim_memory_alloc(CEA_GETURI_MAXLENGTH);
	if (str == slim_nil) {
		return slim_nil;
	}
	if (ceaExtGetURIPeer(str, CEA_GETURI_MAXLENGTH, CEA_GETURI_TYPE_3PN_MULTICAST) != SLIM_E_OK) {
		return slim_nil;
	}
	ret = URLString_NewCS(str);
	slim_memory_free(str);

	return ret;
#else
	return slim_nil;
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
}

static TPtrList *
TStandardBrowser_3PN_WindowList(sEBL *iself)
{
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	return &(iself->fWindow3PNList);
#else
	return slim_nil;
#endif
}

slim_bool
TStandardBrowser_3PN_Initialize(slim_opaque self)
{
	sEBL		*iself;
	slim_bool ret;

	iself = slim_handle_lock(self);
	
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	ret = TPtrList_Initialize(&iself->fWindow3PNList);
#else
	ret = slim_false;
#endif
	
	slim_handle_unlock(self);

	return ret;
}

void
TStandardBrowser_3PN_Finalize(slim_opaque self)
{
	TPtrList *list;
	TWindow3PN w3pn;
	slim_pix pix;
	sEBL *iself;	

	iself = slim_handle_lock(self);
	list = TStandardBrowser_3PN_WindowList(iself);
	pix = TPtrList_First(list);
	while(pix != slim_pix_nil) {
		w3pn = TPtrList_GetItem(list, pix);
		TWindow3PN_Tidy(w3pn);
		pix = TPtrList_Next(list, pix);
	}
	TPtrList_MakeEmpty(list);
	TPtrList_Finalize(list);
	slim_handle_unlock(self);
}

/**
 * If the url is end of "?cancel" close the notification window. 
 *
 * @param
 *  TApplicationManager *in_appmngr
 *	TAppBrowser in_app
 *  TURLString in_url
 *
 * @return
 *	slim_true		the URL is end of "?cancel"
 *  slim_false		the URL is not end of "?cancel"
 *
 */
slim_bool
StandardBrowser_3PN_Multi_CheckCancelURL(slim_opaque self, TURLString in_url)
{
	TURLString url;
	slim_char *str;
	slim_int len;
	slim_bool ret = slim_false;
	
	str = TURLString_Lock(in_url);
	len = TURLString_Length(in_url);
	if (slim_ss_streq_cs(str + len - 7, 7, SLIM_T("?cancel"))) {
		ret = slim_true;		
		if (self) {
			url = URLString_NewSS(str, len - 7);
			if (url) { 
				TStandardBrowser_3PN_Close_Window(self, url);
				TURLString_Delete(url);
			} else {
				SLIM_DP(("StandardBrowser_3PN_Multi_CheckCancelURL:no memory!"));
			}
		}
	}

	TURLString_Unlock(in_url); //wildcat 2010 
	return ret;
}

/**
 * Check if the url is the same as last MULTICAST notification URL/
 *
 * @param
 *	TAppBrowser in_app
 *  TURLString in_url
 *
 * @return
 *	slim_true		same
 *  slim_false		not same
 *
 */
slim_bool
StandardBrowser_3PN_Multi_CheckSameURL(slim_opaque self, TURLString in_url)
{
	TPtrList *list;
	TWindow3PN w3pn;
	slim_pix pix;
	slim_bool ret = slim_false;
	sEBL *iself;	


	if (self) {
	//self = (TStandardBrowser)TApplication_UserData(in_app);
		iself = slim_handle_lock(self);
		list = TStandardBrowser_3PN_WindowList(iself);
		pix = TPtrList_Last(list);
		while (pix != slim_pix_nil) {
			w3pn = TPtrList_GetItem(list, pix);
			if (TWindow3PN_Type(w3pn) == SLIM_3PN_WINDOW_TYPE_MULTICAST) {
				if (TURLString_EqualUS(in_url, TWindow3PN_NotifyURL(w3pn))) {
					ret = slim_true;
				}				
				break;
			}
			pix = TPtrList_Prev(list, pix);
		}
		slim_handle_unlock(self);
	}

	return ret;
}

void
StandardBrowser_3PN_Multi_Process(slim_opaque self)
{
	TURLString url = slim_nil;
	TString name = slim_nil;
	TAWSWindow wnd = slim_nil;
	slim_int priority;
	slim_bool need_newtab = slim_true;
	sEBL		*iself;
	sEBLPanel   *ipanel = slim_nil;
	hEBLPanel panel = slim_nil;
	
	iself = slim_handle_lock(self);
	//ipanel = slim_handle_lock(iself->currentpanel);	

	/* get url string */
	url = StandardBrowser_3PN_Multi_GetURL();
	if (url == slim_nil) {
		goto error_exit;
	}

	/* check url */
	if (StandardBrowser_3PN_Multi_CheckCancelURL(self,  url)) {
		TURLString_Delete(url);
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:CancelURL"));
		return;
	}
	if (StandardBrowser_3PN_Multi_CheckSameURL(self, url)) {
		TURLString_Delete(url);
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:SameURL"));
		return;
	}

	/* get name string */
	name = StandardBrowser_3PN_Multi_GetName();
	if (name == slim_nil) {
		goto error_exit;
	}

	/* get event priority string */
	priority = StandardBrowser_3PN_Multi_GetPriority();
	if (priority == -1) {
		goto error_exit;
	}
#if 0
	if (in_app == slim_nil) {
		/* start the browser */
		in_app = TApplicationManager_Execute(in_appmngr, slim_nil, STANDARD_APPNAME_BROWSER, APP_BROWSER_START_URL, 0);
		if (in_app == slim_nil) {
			SLIM_DP(("StandardBrowser_3PN_Multi_Process:Can't start the browser!"));
			goto error_exit;
		}
		wnd = TAppBrowser_CurrentAWSWindow(in_app);
		need_newtab = slim_false;
	}
#endif	

	SLIM_ASSERT(self);
	if (wnd == slim_nil) {
		/* check priority */
		wnd = TStandardBrowser_3PN_CheckPriority(self, priority);
		if (wnd) {
			need_newtab = slim_false;
			SLIM_DP(("StandardBrowser_3PN_Multi_Process:Use lastdisplay window"));
		}
	}
	
	if (need_newtab) {
		panel = TStandardBrowser_3PN_OpenNewTab(self);
	}

	/* set location */
	if (panel == slim_nil) {
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:wnd is slim_nil!"));
		goto error_exit;
	}
	

	if (0 > EBLPanel_setLocation(panel,TURLString_Lock(url))) {
		if (need_newtab) {
			//EBL_findPanelBW(self, ipanel->bw);
			EBLPanel_delete(panel);
		}
		TURLString_Unlock(url);
		SLIM_DP(("StandardBrowser_3PN_Multi_Process:TAppBrowser_WindowSetLocation failed!"));
		goto error_exit;
	}
	TURLString_Unlock(url);

	/* need to active window if use exist window */
	if (!need_newtab) {
		TStandardBrowser_3PN_ActiveWindow(self, wnd);
	}

	/* add w3pn */
	ipanel = slim_handle_lock(panel);

	if (!TStandardBrowser_3PN_Add_Window(self, SLIM_3PN_WINDOW_TYPE_MULTICAST, url, priority, ipanel->bw->fAWSWindow, name, slim_nil)) {
		goto error_exit;
	}
	
	if(panel)
		slim_handle_unlock(panel);	
	slim_handle_unlock(self);
	return;


error_exit:
	if(panel)
		slim_handle_unlock(panel);	
	
	slim_handle_unlock(self);
	
	if (url) {
		TURLString_Delete(url);
	}
	if (name) {
		TString_Delete(name);
	}

	return;
}

/**
 * Close all tab window and delete the TWindow3PN object from list
 *
 * @param
 *	TStandardBrowser self
 *  TURLString in_url
 *
 * @return
 *  void
 *
 */
void
TStandardBrowser_3PN_Close_Window(slim_opaque self, TURLString in_url)
{
	TPtrList *list;
	slim_pix pix, next_pix;
	TWindow3PN w3pn = slim_nil;
	sEBL		*iself;

	iself = slim_handle_lock(self);
	
	list = TStandardBrowser_3PN_WindowList(iself);
	pix = TPtrList_First(list);
	while(pix != slim_pix_nil) {
		next_pix = TPtrList_Next(list, pix);
		w3pn = TPtrList_GetItem(list, pix);
		if (TURLString_EqualUS(in_url, TWindow3PN_NotifyURL(w3pn))) {
			TBrowserWindow* bw = slim_nil;
			
			bw = TBrowserLib_LookupBrowserWindow(iself->browserLib,TWindow3PN_Window(w3pn));						
			if (bw) {
				EBLPanel_delete(EBL_findPanelBW((hEBL)self,bw));				
				TWindow3PN_Tidy(w3pn);
				TPtrList_Remove(list, pix);
				SLIM_DP(("TStandardBrowser_3PN_Close_Window successed!"));
			} else {
				SLIM_DP(("TStandardBrowser_3PN_Close_Window failed!"));
			}
	
		}
		pix = next_pix;
	}

	slim_handle_unlock(self);
}

/**
 * Delete the TWindow3PN object from list(not close tab window here)
 *
 * @param
 *	TStandardBrowser self
 *  TAWSWindow in_wnd
 *
 * @return
 *  void
 *
 */
void
StandardBrowser_3PN_Delete_Window(slim_opaque self, TAWSWindow in_wnd)
{
	//TStandardBrowser self;
	TPtrList *list;
	TWindow3PN w3pn;
	slim_pix pix;
	sEBL *iself;	


	//self = (TStandardBrowser)TApplication_UserData(in_app);
	SLIM_ASSERT(self);
	iself = slim_handle_lock(self);

	list = TStandardBrowser_3PN_WindowList(iself);
	pix = TPtrList_First(list);
	while(pix != slim_pix_nil) {
		w3pn = TPtrList_GetItem(list, pix);
		if (in_wnd == TWindow3PN_Window(w3pn)) {
			TWindow3PN_Tidy(w3pn);
			TPtrList_Remove(list, pix);
			break;
		}
		pix = TPtrList_Next(list, pix);
	}
	slim_handle_unlock(self);
}

/**
 * Add a new TWindow3PN object to list
 *
 * @param
 *	TStandardBrowser self
 *  slim_int in_type
 *  TURLString in_url
 *  ...
 *
 * @return
 *  slim_true	success
 *  slim_false	fail
 *
 */
slim_bool
TStandardBrowser_3PN_Add_Window(slim_opaque self, slim_int in_type, TURLString in_url, slim_int in_priority, TAWSWindow in_wnd, TString in_name, TString in_id)
{
	TWindow3PN w3pn = slim_nil;
	TPtrList *list;
	slim_bool ret = slim_false;
	sEBL *iself;	

	iself = slim_handle_lock(self);

	w3pn = Window3PN_New(in_type, in_url, in_priority, in_wnd, in_name, in_id);
	if (w3pn == slim_nil) {
		goto exit;
	}
	list = TStandardBrowser_3PN_WindowList(iself);
	if (TPtrList_Append(list, w3pn) == slim_pix_nil) {
		TWindow3PN_Delete0(w3pn);
		goto exit;
	}
	ret = slim_true;

exit:
	slim_handle_unlock(self);
	return ret;
}

/**
 * Find the last polling TWindow3PN object from list
 *
 * @param
 *	TStandardBrowser self
 *
 * @return
 * NotifyID
 * slim_nil	not found
 *
 */
TString
TStandardBrowser_3PN_Poll_LastNotifyID(slim_opaque self)
{
	TWindow3PN w3pn;
	TPtrList *list;
	slim_pix pix;
	TString ret = slim_nil;
	sEBL *iself;	

	iself = slim_handle_lock(self);

	list = TStandardBrowser_3PN_WindowList(iself);
	pix = TPtrList_Last(list);
	while (pix != slim_pix_nil) {
		w3pn = TPtrList_GetItem(list, pix);
		if (TWindow3PN_Type(w3pn) == SLIM_3PN_WINDOW_TYPE_POLLING) {
			ret = TWindow3PN_NotifyID(w3pn);
			break;
		}
		pix = TPtrList_Prev(list, pix);
	}

	slim_handle_unlock(self);
	return ret;
}

/**
 * Check the in_priority with the priority of last TWindow3PN object,
 * if in_priority is higher, delete the last TWindow3PN object,and
 * return the TAWSWindow of it.
 *
 * @param
 *	TStandardBrowser self
 *  slim_int in_priority
 *
 * @return
 *  TAWSWindow	in_priority is higher
 *  slim_nil	in_priority is not higher
 *
 */
TAWSWindow
TStandardBrowser_3PN_CheckPriority(slim_opaque self, slim_int in_priority)
{
	TWindow3PN w3pn;
	TPtrList *list;
	slim_pix pix;
	TAWSWindow ret = slim_nil;
	sEBL *iself;	

	iself = slim_handle_lock(self);

	list = TStandardBrowser_3PN_WindowList(iself);
	if (TPtrList_Length(list) > 0) {
		pix = TPtrList_Last(list);
		w3pn = TPtrList_GetItem(list, pix);
		if (in_priority > TWindow3PN_Priority(w3pn)) {
			ret = TWindow3PN_Window(w3pn);
			/* remove last w3pn */
			TWindow3PN_Tidy(w3pn);
			TPtrList_Remove(list, pix);
		}
	}

	slim_handle_unlock(self);
	return ret;
}

hEBLPanel
TStandardBrowser_3PN_OpenNewTab(slim_opaque self)
{
	/*sEBL		*iself;
	sEBLPanel   *ipanel = 0;*/
	hEBLPanel	panel = 0;
	
	//iself = slim_handle_lock(self);
	//ipanel = slim_handle_lock(iself->currentpanel);	
	
/*	panel = (hEBLPanel)EBL_createPanel((hEBL)self); */
	
	if(panel){
		//ipanel = slim_handle_lock(panel);	
		//ret = ipanel->bw->fAWSWindow;
		//slim_handle_unlock(panel);
		SLIM_DP(("TStandardBrowser_3PN_OpenNewTab:Open new tab"));
		
	}else{
		SLIM_DP(("TStandardBrowser_3PN_OpenNewTab:Can't Open new tab!"));
	}

	// if(ipanel)
	//	slim_handle_unlock(iself->currentpanel);	
	
	return panel;
}

void
TStandardBrowser_3PN_ActiveWindow(slim_opaque self, TAWSWindow in_wnd)
{

	EBLPanel_activate((hEBLPanel)in_wnd);
	
}
