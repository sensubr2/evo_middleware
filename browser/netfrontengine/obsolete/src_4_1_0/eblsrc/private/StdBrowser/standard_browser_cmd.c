/*
	standard_browser_cmd.c
	Copyright(c) 2004-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <apps/browser/private.h>

static slim_bool
TStandardBrowser_DialupIsAvailable(TStandardBrowser self, TNetManager *in_netmngr)
{
	slim_int max;
	slim_int index;

	/* Check whether there is available setting or not. */
	max = TNetManager_MaxProperties(in_netmngr);
	for (index = 0; index < max; index++) {
		if (TNetManager_NetIFProperty(in_netmngr, index))
			return slim_true;
	}

	CommonUtil_NotificationDialog(TStandardBrowser_Wave(self), GetText(IDS_BR_M_CONNECTIONERROR_NOSETTING));
	return slim_false;
}

slim_bool
TStandardBrowser_DialupConnect(TStandardBrowser self, TNetManager *in_netmngr, slim_bool in_by_hand)
{
	slim_int index = NETMANAGER_NETIFPROPERTY_INVALID;
	slim_int ret;
	slim_bool result = slim_false;
	TRepository *repository;
	TRepositoryData data;
	TWave *wave;

	if (TNetManager_IsNetworkAlive(in_netmngr, slim_nil)) {
		return slim_true;
	}

	wave = TStandardBrowser_Wave(self);
	repository = TStandardBrowser_Repository(self);

	if (in_by_hand) {
		if (TStandardBrowser_DialupIsAvailable(self, in_netmngr)) {
			index = StandardNetwork_ShowAccessPointSelectDialog(in_netmngr, repository);
		}
	} else {
		if (TRepository_CollectionReadItem(repository, STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_POLICY_DIALUP, &data)) {
			switch (data.fValue.fInteger) {
			case CUSTOMBROWSER_DIALUP_POLICY_AUTOCONNECT:
				if (TStandardBrowser_DialupIsAvailable(self, in_netmngr)) {
					index = TNetManager_DefaultProperty(in_netmngr);
				}
				break;
			case CUSTOMBROWSER_DIALUP_POLICY_NOCONNECT:
				CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_CONNECTIONERROR_NOAUTOCONNECTION));
				break;
			case CUSTOMBROWSER_DIALUP_POLICY_CONFIRM:
				if (TStandardBrowser_DialupIsAvailable(self, in_netmngr)) {
					index = StandardNetwork_ShowAccessPointSelectDialog(in_netmngr, repository);
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		} else {
			SLIM_DP(("TStandardBrowser_DialupConnect(): Failed to read repository."));
		}
	}

	if (index != NETMANAGER_NETIFPROPERTY_INVALID) {
		ret = TNetManager_Connect(in_netmngr, index);
		switch (ret) {
		case NETMANAGER_E_SUCCESS:
		case NETMANAGER_E_ALREADY_CONNECTED:
			result = slim_true;
			break;
		case NETMANAGER_E_CANCEL:
			result = slim_false;
			break;
		case NETMANAGER_E_GENERIC:
		case NETMANAGER_E_NETIF_NOTFOUND:
		case NETMANAGER_E_PROPERTY_NOTFOUND:
			CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_CONNECTIONERROR_FAILED));
			result = slim_false;
			break;
		default:
			result = slim_false;
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	return result;
}

#ifdef SLIM_CONFIG_USE_NETTV
#include <sdk/custom/nettv/slim_npp_object.h>
#define SLIM_NPP_OBJECT_MAX_SLEEPTIME 300

static slim_int
content_read_proc(TContent in_content, void *in_data, slim_int *inout_len, slim_int in_offset, slim_int in_charset, slim_bool in_eod, slim_opaque in_arg)
{
	TAppBrowser self;
	slim_bool result = slim_false;
	slim_int desc, mime_type_id;
	TMIMEInfoClass *mimeinfo_class;
	slim_char *mime_type;

	self = (TAppBrowser)in_arg;
	if (!in_eod) {
		/* memory full? or hazard? */
		return SLIM_POLL_CONTINUE;
	}

	mimeinfo_class = TContent_MIMEInfoClass(in_content);
	mime_type_id = TContent_ContentType(in_content);
	mime_type = MIMEInfo_IDToCS(mimeinfo_class, mime_type_id);

	desc = TAppBrowser_ObjectDescriptor(self);
	if (desc > -1) {
		result = appMediaPlaySetDataPeer(desc, in_data, *inout_len, mime_type, slim_strlen(mime_type));
	}else{/* start a new desc */
		slim_int new_desc = appMediaPlayPeer(in_data, *inout_len, mime_type, slim_strlen(mime_type));
		TAppBrowser_SetObjectDescriptor(self, new_desc);
		result = slim_true;
	}

	return (result)? SLIM_POLL_DONE: SLIM_POLL_ERROR;
}

static void
StandardBrowser_ObejctProgress(TWnd in_view, slim_opaque in_arg)
{
	TAppBrowser app;
	TContent content;
	slim_int sleep, result;
	TBrowserWindow *window;
	TBrowserPane *pane;
	TNetDoc *doc;
	TContentParser *parser;

	app = (TAppBrowser)in_arg;
	content = (TContent)TAppBrowser_ObjectHandler(app);

	window = TAppBrowser_CurrentWindow(app);
	pane = TBrowserWindow_RootPane(window);
	doc = TBrowserPane_NetDoc(pane);
	parser = &doc->fContentParserStore.uContentParser;

	/* kill */
	TWnd_KillTimer(in_view, &StandardBrowser_ObejctProgress);

	result = TContent_Progress(content, &sleep);
	if (result == SLIM_POLL_CONTINUE || result == SLIM_POLL_SLEEP) {
		/* set */
		TWnd_SetTimer(in_view, (sleep == SLIM_INT_MAX)? 0: SLIM_MIN(SLIM_NPP_OBJECT_MAX_SLEEPTIME, sleep),
						  &StandardBrowser_ObejctProgress, (slim_opaque)app);
	} else if (result == SLIM_POLL_DONE){
		/* is done & read binary*/
		TBinaryContentReader_Initialize(&parser->fContentReader.Binary, content, content_read_proc, in_arg);

		/* read progress is sequencial */
		for (;;) {
			result = TContentReader_Progress(&parser->fContentReader.Base);
			if (result != SLIM_POLL_CONTINUE)
				break;
		}
		
		/* close content don't cache */
		TContent_DoNotCache(content);
		TContent_Close(content);
		TAppBrowser_SetObjectHandler(app, slim_nil);
	} else {
		/* Ugh!: error close */
		TContent_Abort(content);
		TContent_DoNotCache(content);
		TContent_Close(content);
		TAppBrowser_SetObjectHandler(app, slim_nil);
	}
}

slim_bool
StandardBrowser_SetObejctProgress(TAppBrowser in_app)
{
	slim_int err = SLIM_E_OK;
	TURLString url = slim_nil;
	TBrowser *browser = slim_nil;
	TBrowserWindow *window = slim_nil;
	TWnd view = slim_nil;
	TContent content = slim_nil;
	TContentRequest content_rq;

	browser = TAppBrowser_Browser(in_app);
	window = TAppBrowser_CurrentWindow(in_app);
	view = TAppBrowser_ViewWindow(in_app);

	/* get attribute, "object@data" */
	url = (TURLString)TAppBrowser_ObjectDataURL(in_app);
	/* plug-in is not alive, or url is empty */
	if (!TAppBrowser_NPPHasStarted(in_app) || url == slim_nil) {
		goto exit_func;
	}

	/* old_content has closed  */
	if (TAppBrowser_ObjectHandler(in_app) == slim_nil) {
		/* Request initialize */
		err = TContentRequest_I18NInitializeUS(&content_rq, &browser->fContentClass, SLIM_CONTENT_CACHE_NOCACHE | SLIM_CONTENT_BY_USER,
			SLIM_CONTENT_METHOD_GET, TBrowserPane_URL(TBrowserWindow_RootPane(window)),url,
			TBrowserPane_InternalCharSet(TBrowserWindow_RootPane(window)), slim_nil);

		/* ugh! url is deleted by "TContentRequest" */
		/* reset and ready next */
		TAppBrowser_SetObjectDataURL(in_app, slim_nil);

		/* Ugh!: is not inside content cycle */
		if (err == SLIM_E_OK) {
			err = Content_Open(&browser->fContentClass, &content_rq, &content);
			if (err == SLIM_E_OK) {
				TAppBrowser_SetObjectHandler(in_app, (slim_opaque)content);
				TWnd_SetTimer(view, 0,
									&StandardBrowser_ObejctProgress, (slim_opaque)in_app);
			} else {
				TContent_DoNotCache(content);
				TContent_Close(content);
				TAppBrowser_SetObjectHandler(in_app, slim_nil);
			}
			TContentRequest_Finalize(&content_rq);
		}
		goto exit_func;
	}

	/* need polling */
	return slim_false;

exit_func:
	if (url != slim_nil) {
		TURLString_Delete(url);
	}
	return slim_true;
}

static void
StandardBrowser_WaitObejctProgressDone(TWnd in_view, slim_opaque in_arg)
{
	TBrowser *browser = slim_nil;
	TBrowserWindow *window = slim_nil;
	TAppBrowser app = slim_nil;

	app = (TAppBrowser)TWnd_UserData(in_view);
	browser = TAppBrowser_Browser(app);
	window = TAppBrowser_CurrentWindow(app);

	/* kill */
	TWnd_KillTimer(in_view, &StandardBrowser_WaitObejctProgressDone);

	if (!StandardBrowser_SetObejctProgress(app)) {
		/* set */
		TWnd_SetTimer(in_view, SLIM_NPP_OBJECT_MAX_SLEEPTIME, &StandardBrowser_WaitObejctProgressDone, slim_nil);
	}
}

static void
StandardBrowser_CmdHandle_NotifySetObjectData(TStandardBrowser self, TBrowserCommand *in_cmd)
{
  TBrowserCommand_NTV_SetObjectData *cmd = slim_nil;
	TAppBrowser app = slim_nil;
	TWnd view = slim_nil;
	TURLString url = slim_nil, old_url = slim_nil;

	cmd = (TBrowserCommand_NTV_SetObjectData*)in_cmd->u.OEM.fCommand;
	app = TStandardBrowser_AppBrowser(self);
	view = TAppBrowser_ViewWindow(app);
	
	/* data attribute check */
	if (TString_IEqualCS(cmd->fName, SLIM_T("data")) && cmd->fURL != slim_nil) {
		url = URLString_NewUS(cmd->fURL);
		if (url != slim_nil) {
			old_url = (TURLString)TAppBrowser_ObjectDataURL(app);
			if (old_url != slim_nil) {
				TURLString_Delete(old_url);
			}
			TAppBrowser_SetObjectDataURL(app, url);
			/* set */
			if (!StandardBrowser_SetObejctProgress(app)) {
				TWnd_SetTimer(view, SLIM_NPP_OBJECT_MAX_SLEEPTIME, &StandardBrowser_WaitObejctProgressDone, slim_nil);
			}
		} else {
			SLIM_DP(("StandardBrowser_CmdHandle_NotifySetObjectData(): Failed to URLString_NewUS()"));
		}
	}
}
#endif /* SLIM_CONFIG_USE_NETTV */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
static void
TStandardBrowser_CmdHandle_Request3PNSubScription(TStandardBrowser self, TBrowserCommand *in_cmd)
{
	TBrowserCommand_3PN_Subscription *cmd = (TBrowserCommand_3PN_Subscription *)(in_cmd->u.User.fUserData);
	TApplicationManager *appmngr;
	TApplicationClass *classe;
	TApp3PNPolling app_3pn;
	slim_pix pix;
	slim_bool res = slim_false;
	slim_int i_ret;

	appmngr = TStandardBrowser_ApplicationManager(self);
	classe = TApplicationManager_FindClass(appmngr, STANDARD_APPNAME_3PNPOLLING);
	app_3pn = (TApp3PNPolling)classe->fApplication;

	pix = TApp3PNPolling_Check_PollingClient(app_3pn, cmd->fURL);
	if (cmd->fPeriod == 0) {		
		if (pix != slim_pix_nil) {
			TApp3PNPolling_Delete_PollingClient(app_3pn, pix);
			res = slim_true;
		}
	} else if (cmd->fPeriod < 0) {
		res = (pix != slim_pix_nil);
	} else {
		if (pix != slim_pix_nil) {
			res = (TApp3PNPolling_Update_PollingClient(app_3pn, pix, cmd->fName, cmd->fType, cmd->fPeriod * 1000) == SLIM_E_OK);
		} else {
			/* ignore the request if number is over */
			if (TApp3PNPolling_TotalNum(app_3pn) < SLIM_CONFIG_3PN_POLLING_LIMIT) {
				i_ret = CommonUtil_MessageDialog(TStandardBrowser_Wave(self), 
												TString_Lock(cmd->fType),
												GetText(IDS_3PN_SUBTONOTIFY_CAPTION),
												MESSAGEBOX_TYPE_OKCANCEL);
				TString_Unlock(cmd->fType);
				if(i_ret == IDOK) {
					if (TApp3PNPolling_SetHTTPHeader(app_3pn, TStandardBrowser_AppBrowser(self))) {
						res = (TApp3PNPolling_Add_PollingClient(app_3pn, cmd->fURL, cmd->fName, cmd->fType, cmd->fPeriod * 1000) == SLIM_E_OK);
					}
				}
			}
		}
	}
	cmd->fResult = res;	
}
#endif/* SLIM_CONFIG_CEA_2014_A_EXTENSION */

slim_int
StandardBrowser_CommandProc(slim_opaque in_user_data, TBrowserCommand *in_cmd, TBrowserReply *inout_reply)
{
	slim_int ret = BROWSERLIB_HOOKCMD_DEFAULT;
	TApplicationManager *appmngr = slim_nil;
	TStandardBrowser stdbrw = slim_nil;
	TAppBrowser app = slim_nil;

	app = (TAppBrowser)in_user_data;
	appmngr = TApplication_ApplicationManager(app);
	stdbrw = (TStandardBrowser)TApplication_UserData(app);

	switch (in_cmd->fCommandID) {
#ifdef SLIM_CONFIG_USE_NETTV
	case SLIM_BRCOMMAND_NOTIFY_NTV_SETOBJECTDATA:
		StandardBrowser_CmdHandle_NotifySetObjectData(stdbrw, in_cmd);
		inout_reply = slim_nil;
		ret =  BROWSERLIB_HOOKCMD_CMPLETE;
		break;
#endif /* SLIM_CONFIG_USE_NETTV */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	case SLIM_BRCOMMAND_3PN_QUERY_SUBSCRIPTION:
		TStandardBrowser_CmdHandle_Request3PNSubScription(stdbrw, in_cmd);
		inout_reply = slim_nil;
		ret =  BROWSERLIB_HOOKCMD_CMPLETE;
		break;
#endif
	default:
		break;
	}
	return ret;
}

