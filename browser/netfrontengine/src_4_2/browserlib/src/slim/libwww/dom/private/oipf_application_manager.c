#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>
#include <libwww/dom/oipf_peerwrapper.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#include <libwww/dom/slim_dom_ext_framework.h>
#include <libwww/dom/slim_dom_ext_private.h>
#include "../../slim/slim/app/ce_apppeer.h"

#ifdef SLIM_CONFIG_USE_HBBTV

/*#undef SLIM_DP
#define SLIM_DP(arg) ((void)0)
*/
#ifdef SLIM_CONFIG_DEBUG
static void OIPFApplicationManager_Dump(TOIPFAppMgr self);
#endif

extern slim_int parse_xmlfile (slim_vhandle stringhandle, slim_int length, TDVBApplicationInformation ** in_out, slim_int * appCount);


/*Restrict loading the app case it's already loading/running or is set to be destroyed*/
#define APP_STATE_NOT_LOADED(state) ( state != OIPFAPPLICATIONSTATE_LOADING \
				   && state != OIPFAPPLICATIONSTATE_RUNNING \
				   && state != OIPFAPPLICATIONSTATE_DESTROYING \
				   && state != OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT \
				   && state != OIPFAPPLICATIONSTATE_DESTROYED\
				   && state != OIPFAPPLICATIONSTATE_KILLED )
/* App's loading procedure is to be finished and same app is not set to be destroyed*/
#define APP_STATE_ACCEPT_LOAD(state)	(  state != OIPFAPPLICATIONSTATE_DESTROYING \
					&& state != OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT\
					&& state != OIPFAPPLICATIONSTATE_DESTROYED\
					&& state != OIPFAPPLICATIONSTATE_KILLED )

/*
Naming convention:
TOIPFAppMgr_XXX - used for methods that are called by middleware/platform/EBL
TOIPFApplicationManager_XXX - used for methods that are called on application manager JS level
TOIPFApplication_XXX - used for methods that are called on application object on JS level
The methods without "T" prefix are private/static.
*/

/* TODO: create and include proper header for these wrappers */
extern slim_word OIPFAppMgr_getPlatformAvailableKeySetPeerWrapper(TOIPFContext in_ctx);
extern slim_bool OIPFAppMgr_isBroadbandOperationalPeerWrapper(TOIPFContext in_ctx);

static void OIPFApplicationManager_ApplicationTidy(TSpecList *apps, slim_pix in_apppix);

static void OIPFApplication_KillAppTreeByPix(TOIPFAppMgr self, slim_pix in_apppix);
static void OIPFApplication_HideAppByPix(TOIPFAppMgr self, slim_pix in_apppix);
static void OIPFApp_Tidy(TOIPFApp* app);

slim_int TOIPFApplicationManager_Progress(TOIPFAppMgr self);
static slim_bool OIPFApplication_IsAppAncestorOfApp(TOIPFAppMgr self, slim_pix in_apppix, slim_pix in_ancestorapppix);
static slim_pix OIPFAppMgr_IsSuchAppListed(TOIPFAppMgr self, slim_half in_applicationID, slim_word in_organisationID);
static slim_int OIPFAppMgr_LoadApp(TOIPFAppMgr self, slim_pix in_apppix, slim_char * in_param);



static TString
OIPFAppMgr_GenerateNewApplicationID(TOIPFAppMgr self, slim_int in_orgid, slim_int in_appid)
{
	iTOIPFAppMgr    *iself;
	TString ret;
	TStringFormatCookie cookie;
	slim_bool result;
	slim_int tick;
	iself = slim_handle_lock(self);
	ret = String_NewCS(SLIM_T("apid:"));
	if (!ret) {
		/*TString_Delete(ret);*/
		return slim_nil;
	}
	TString_StartFormat(ret, &cookie);
	iself->fAppCounter++;
	result = TString_FormatInt(ret, &cookie, iself->fAppCounter);
	if (!result) {
		goto error;
	}
	result = TString_FormatCS(ret, &cookie, SLIM_T("_"));
	if (!result) {
		goto error;
	}
	tick = slimGetTickCountPeer();
	result = TString_FormatInt(ret, &cookie, tick);
	if (!result) {
		goto error;
	}
	result = TString_FormatCS(ret, &cookie, SLIM_T("_"));
	if (!result) {
		goto error;
	}
	result = TString_FormatInt(ret, &cookie, in_orgid);
	if (!result) {
		goto error;
	}
	result = TString_FormatCS(ret, &cookie, SLIM_T("."));
	if (!result) {
		goto error;
	}
	result = TString_FormatInt(ret, &cookie, in_appid);
	if (!result) {
		goto error;
	}
	TString_EndFormat(ret, &cookie);
	slim_handle_unlock(self);
	return ret;
error:
	TString_EndFormat(ret, &cookie);
	TString_Delete(ret);
	slim_handle_unlock(self);
	return slim_nil;
}

#ifdef STB_PATCHES_HBBTV_NF353_COMPAT
extern TBrowser* gEBLBrowser;
TOIPFAppMgr
TOIPFAppMgr_Initialize(slim_opaque in_ctx)
#else
TOIPFAppMgr
TOIPFAppMgr_Initialize(slim_opaque in_ctx, TBrowser* in_browser)
#endif
{
	/* call ebl_initialize*/
	
	TOIPFAppMgr appmgr;
	iTOIPFAppMgr    *iself = slim_nil;
#ifdef STB_PATCHES_HBBTV_NF353_COMPAT
	TBrowser* in_browser = gEBLBrowser;
#endif

	appmgr = slim_handle_zeroalloc(sizeof(iTOIPFAppMgr));
	if (!appmgr)
		return slim_nil;

	iself = (iTOIPFAppMgr*)slim_handle_lock(appmgr);
	if (TSpecList_Initialize(&iself->fApps, sizeof(TOIPFApp)) == slim_false)
		goto failure;
	iself->fUserdata = in_ctx;
	iself->fDirty = slim_false;
	iself->fDestroyWatchdog = 2000;
	iself->fPlatformKeySet = OIPFAppMgr_getPlatformAvailableKeySetPeerWrapper(in_ctx);
	iself->fGlobalCurrentKeySet = HBBTV_KEYSET_NONE; /* no application exists, so no keys are necessary */
	in_browser->fJavaScriptCoreClass.fObjectHolder = (slim_opaque)TDOMExtObjectHolder_Initialize(&iself->fHolder);
	iself->fBrowser = in_browser;

	OIPFAppMgr_setKeySetPeer(iself->fUserdata, iself->fGlobalCurrentKeySet);
	slim_handle_unlock(appmgr);
	return appmgr;
failure:
	if (iself){
		slim_handle_unlock(appmgr);
		slim_handle_free(appmgr);
	}
	return slim_nil;
}

void
TOIPFAppMgr_Finalize(TOIPFAppMgr self)
{
	slim_pix pix;
	iTOIPFAppMgr* iself = slim_nil;
	
	iself = (iTOIPFAppMgr*)slim_handle_lock(self);
	for (;;) {
		pix = TSpecList_Last(&iself->fApps);
		if (pix == slim_pix_nil) {
			break;
		}
		OIPFApplicationManager_ApplicationTidy(&iself->fApps, pix);
		TSpecList_Remove(&iself->fApps,pix);
	}
	TSpecList_Finalize(&(iself->fApps));
	TDOMExtObjectHolder_Finalize(&iself->fHolder);
	slim_handle_unlock(self);
	slim_handle_free(self);
}

enum {
	DVBURI_IS_ERROR = -1,
	DVBURI_IS_UNKNOWN = 0,
	DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT = 1,
	DVBURI_IS_APPLICATION_LOCATOR_DVB_SERVICE_AIT = 2,
	DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT_APP_ROOT = 3,
	DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT_APP_ICON = 4
#ifndef STB_PATCHES_ST20
,
#endif
};
/*
returns: 
DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT if the uri is dvb://current.ait/org_id.app_id?...
DVBURI_IS_UNKNOWN otherwise
*/
slim_int
slim_dvburl_isApplicationLocator(slim_char* in_uri, slim_int in_len, slim_word* out_orgid, slim_half* out_appid, slim_char ** param)
{
	if (slim_ss_prefix_cs(in_uri, in_len, SLIM_T("dvb://current.ait/")))
	{
		if (slim_ss_prefix_cs(&in_uri[18], in_len-18, SLIM_T("app_root")))
		{
			return DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT_APP_ROOT;
		}
		else if (slim_ss_prefix_cs(&in_uri[18], in_len-18, SLIM_T("app_icon")))
		{
			return DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT_APP_ICON;
		}
		else
		{
			slim_int l, d;
			slim_char *s;
			slim_word org_id = 0;
			slim_half app_id = 0;
			s = &in_uri[18];
			l = slim_strlen(in_uri)-18;
			while(l > 0) {
				d = slim_ctoi(*s);
				if (d < 0 || d >= 16)
					break;
				SLIM_SS_INC(s, l);
				org_id = org_id * 16 + d;
			}
			if ((*s) != SLIM_C('.'))
				return DVBURI_IS_ERROR; /* after dvb://current.ait/org_id a dot is expected */
			SLIM_SS_INC(s, l);
			if (l == 0)
				return DVBURI_IS_ERROR; /* after dvb://current.ait/org_id. a hex digit is expected */
			while(l > 0) {
				d = slim_ctoi(*s);
				if (d < 0 || d >= 16)
					break;
				SLIM_SS_INC(s, l);
				app_id = app_id * 16 + d;
			}
			if (out_orgid)
				*out_orgid = org_id;
			if (out_appid)
				*out_appid = app_id;
			if(l>0&&param){
				*param=s;
			}
			return DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT;
		}
	}
	return DVBURI_IS_UNKNOWN;
}

slim_bool
TOIPFAppMgr_CreateApp(TOIPFAppMgr self, slim_char *in_uri, slim_bool in_child, TString in_parentId, slim_pix in_parentpix, OIPFApplicationType in_apptype, TString* out_appid, TBrowserWindow** out_bw, slim_opaque* out_panel, slim_pix* out_apppix)
{
	TOIPFApp		app;
	TOIPFApp*		papp;
	iTOIPFAppMgr	*iself = slim_nil;
    TSpecList		*apps = slim_nil;

	slim_bool		ret;
	slim_pix parentpix = slim_nil;
	slim_pix apppix = slim_nil;
	slim_bool loadappfromait = slim_false;
	slim_pix loadapppixfromait = slim_pix_nil;
	slim_char * param = slim_nil; 
	slim_bool isabsoluteURI = slim_false;
	slim_char* actualuri;
	TString newappid;
	TURLString absoluteuri = slim_nil;
	TBrowserWindow* browserWnd= slim_nil;
/*	SLIM_DP(("Creating APP"));*/
	if (in_parentpix)
	{
		parentpix = in_parentpix;
	}
	else if (in_parentId)
	{
		slim_char* parentid = TString_Lock(in_parentId);
		parentpix = TOIPFApplicationManager_FindAppByAPPID(self,parentid);
		TString_Unlock(in_parentId);
	}
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);

	slim_memset(&app,0,sizeof(TOIPFApp));
	actualuri = in_uri;
	if (actualuri)
	{
		slim_word org_id = 0;
		slim_half app_id = 0;
		{
			slim_int urilen;
			slim_split_ss ss;
			urilen = slim_strlen(actualuri);
			slim_ss_zapwhite(&actualuri, &urilen);
			isabsoluteURI = (slim_url_ss_scheme(actualuri, urilen, &ss) == SLIM_E_OK);
			if (!isabsoluteURI)
			{
				TBrowser* browser = iself->fBrowser;
				TOIPFApp* parentapp;

				if (parentpix) {
					slim_int ret;

				parentapp = TSpecList_LockItem(&iself->fApps, parentpix);
				ret = URLString_MakeAbsoluteURL(TContent_URL(parentapp->fBrowserWindow->fRootPane->fContent), 
					actualuri, urilen, &browser->fURLSchemeInfoClass, &absoluteuri, slim_nil);
				TSpecList_UnlockItem(&iself->fApps, parentpix);
				if (ret != SLIM_E_OK)
					goto failure;
				actualuri = TURLString_Lock(absoluteuri);
				} else {
					/* Leave the URL for EBL_setLocation(called by onCreateApplication) to check and complete. */
				}
			}
		}

		if (slim_dvburl_isApplicationLocator(actualuri, slim_strlen(actualuri), &org_id, &app_id, &param) ==
			DVBURI_IS_APPLICATION_LOCATOR_CURRENT_AIT)
		{
			loadappfromait = slim_true;
			loadapppixfromait = OIPFAppMgr_IsSuchAppListed(self, app_id, org_id);
		}
	}
	if (loadappfromait == slim_false)
	{
		apppix = TSpecList_Append(apps,&app);
		if (!apppix)
			goto failure;
		papp = TSpecList_LockItem(apps, apppix);
		ret = OIPFAppMgr_onCreateApplication(self, apppix, actualuri, iself->fUserdata, &papp->fBrowserWindow, &papp->fPanel);
		if (ret == slim_false)
		{
			TSpecList_UnlockItem(apps, apppix);
			TSpecList_Remove(apps, apppix);
			goto failure;
		}
		papp->fApplicationID = OIPFAppMgr_GenerateNewApplicationID(self,0,0);
		newappid = papp->fApplicationID;
		papp->fType = in_apptype;
		papp->fState = OIPFAPPLICATIONSTATE_LOADING;
		if (in_child)
			papp->fParentApp = parentpix;
		if ((papp->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (papp->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
			if (actualuri)
				papp->fAppInfo.fDVBInfo.fLocation = String_NewCS(actualuri);
			else
				papp->fAppInfo.fDVBInfo.fLocation = String_NewCS(SLIM_T(""));
			papp->fCurrentKeySet = HBBTV_KEYSET_DEFAULT_BROADCAST_RELATED;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
			papp->fIsBroadcastRelated=slim_true;
#endif
		}
		else
		{
			if (actualuri)
				papp->fAppInfo.fInfo.fLocation = String_NewCS(actualuri);
			else
				papp->fAppInfo.fInfo.fLocation = String_NewCS(SLIM_T(""));
			papp->fCurrentKeySet = HBBTV_KEYSET_DEFAULT_BROADCAST_INDEPENDENT;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
			papp->fIsBroadcastRelated=slim_false;
#endif
		}
		/*	if (!in_parentId)*/
		papp->fBrowserWindow->fOipfApp = apppix;
		browserWnd = papp->fBrowserWindow;
		if ((in_apptype != OIPFAPPLICATIONTYPE_DVBAIT) && (in_apptype != OIPFAPPLICATIONTYPE_WEBAIT))
			OIPFApplication_onShow(papp->fPanel, iself->fUserdata);
		TSpecList_UnlockItem(apps, apppix);
	}
	else
	{	
		if (loadapppixfromait)
		{
			TOIPFApp* loadedapp;
			slim_int ret;
			ret = OIPFAppMgr_LoadApp(self, loadapppixfromait, param );
			if (ret != SLIM_E_OK)
				goto failure;
			loadedapp = TSpecList_LockItem(&iself->fApps, loadapppixfromait);
#ifndef STB_PATCHES_HBBTV_QUEUE
			app.fApplicationID = loadedapp->fApplicationID;
			browserWnd = app.fBrowserWindow = loadedapp->fBrowserWindow;
			app.fPanel = loadedapp->fPanel;
			app.fCurrentKeySet = HBBTV_KEYSET_NONE; /*(@see HbbTv spec)*/
#else
			/* apart from fPanel the other app fields are not reused anymore */
			browserWnd = loadedapp->fBrowserWindow;
			app.fPanel = loadedapp->fPanel;
#endif /*STB_PATCHES_HBBTV_QUEUE*/
			apppix = loadapppixfromait;
			newappid = loadedapp->fApplicationID;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
			app.fIsBroadcastRelated=loadedapp->fIsBroadcastRelated;
#endif
			TSpecList_UnlockItem(&iself->fApps, loadapppixfromait);
		}
		else
		{
			goto failure;
		}

	}


/*	SLIM_DP(("create application: %s", actualuri));*/
	if(out_appid)
		*out_appid = newappid;
	slim_handle_unlock(self);
	OIPFApplicationManager_UpdateGlobalCurrentKeySet(self);
#ifdef SLIM_CONFIG_DEBUG
	OIPFApplicationManager_Dump(self);
#endif

	if (absoluteuri)
		TURLString_Unlock(absoluteuri);
	if (out_bw)
		*out_bw = browserWnd;
	if (out_panel)
		*out_panel = app.fPanel;
	if (out_apppix)
		*out_apppix = apppix;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	browserWnd->fAppMgr=(slim_pix) self;
#endif
	return	slim_true;
failure:
	if (absoluteuri)
		TURLString_Unlock(absoluteuri);
	slim_handle_unlock(self);
	return slim_false;
}

slim_int
TOIPFAppMgr_KillApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid)
{
	iTOIPFAppMgr    *iself;
	slim_pix apppix;
	TOIPFApp* app;
    TSpecList		*apps = slim_nil;
	TListVisit visit;

	if (in_apppix)
	{
		apppix = in_apppix;
	}
	else if (in_appid)
	{
		slim_char* sappid = TString_Lock(in_appid);
		apppix = TOIPFApplicationManager_FindAppByAPPID(self,sappid);
		TString_Unlock(in_appid);
	}
	else
		return SLIM_E_GENERIC;

	if (slim_pix_nil != apppix)
	{
		iself = slim_handle_lock(self);
		app = TSpecList_LockItem(&iself->fApps, apppix);
		app->fState = OIPFAPPLICATIONSTATE_DESTROYED;
		TSpecList_UnlockItem(&iself->fApps, apppix);
	
		apps = &(iself->fApps);
	
		if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		{
			slim_handle_unlock(self);
			return SLIM_E_GENERIC;
		}
		
		app = TSpecList_VisitFirst(apps, &visit);
		while (app != slim_nil) {
			if (OIPFApplication_IsAppAncestorOfApp(self, visit.fIndex, apppix))
				app->fState = OIPFAPPLICATIONSTATE_DESTROYING;
			app = TSpecList_VisitNext(apps, &visit);
		}
		
		TSpecList_EndVisit(apps, &visit);
	}
	iself->fDirty = slim_true;
	slim_handle_unlock(self);
	/*  This is one and only case (TOIPFAppMgr_KillApp called from the middleware)
	where you can call TOIPFApplicationManager_Progress
	immediately - this is not acceptable for any other case
	*/
	TOIPFApplicationManager_Progress(self);
	
	return SLIM_E_OK;

}
	
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_bool
TOIPFAppMgr_StopApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid)
{
	iTOIPFAppMgr    *iself;
	slim_pix apppix;
	TOIPFApp* app;
	
	if (in_apppix)
	{
		apppix = in_apppix;
	}
	else if (in_appid)
	{
		slim_char* sappid = TString_Lock(in_appid);
		apppix = TOIPFApplicationManager_FindAppByAPPID(self,sappid);
		TString_Unlock(in_appid);
	}
	else
		return SLIM_E_GENERIC;

	if ( slim_nil != apppix)
	{
		iself = slim_handle_lock(self);
		app = TSpecList_LockItem(&iself->fApps, apppix);
		OIPFAppMgr_StopAppPeer(app->fPanel, iself->fUserdata);
		TSpecList_UnlockItem(&iself->fApps, apppix);
		slim_handle_unlock(self);
	}
	return SLIM_E_OK;
}
#endif
slim_int
TOIPFAppMgr_ShowApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid)
{
	iTOIPFAppMgr    *iself;
	slim_pix apppix;
	TOIPFApp* app;
	
	if (in_apppix)
	{
		apppix = in_apppix;
	}
	else if (in_appid)
	{
		slim_char* sappid = TString_Lock(in_appid);
		apppix = TOIPFApplicationManager_FindAppByAPPID(self,sappid);
		TString_Unlock(in_appid);
	}
	else
		return SLIM_E_GENERIC;

	if ( slim_nil != apppix)
	{
		iself = slim_handle_lock(self);
		app = TSpecList_LockItem(&iself->fApps, apppix);
		OIPFApplication_onShow(app->fPanel, iself->fUserdata);
		TSpecList_UnlockItem(&iself->fApps, apppix);
		slim_handle_unlock(self);
	}
	return SLIM_E_OK;
}

slim_int
TOIPFAppMgr_HideApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid)
{
	iTOIPFAppMgr    *iself;
	slim_pix apppix;
	TOIPFApp* app;
	
	if (in_apppix)
	{
		apppix = in_apppix;
	}
	else if (in_appid)
	{
		slim_char* sappid = TString_Lock(in_appid);
		apppix = TOIPFApplicationManager_FindAppByAPPID(self,sappid);
		TString_Unlock(in_appid);
	}
	else
		return SLIM_E_GENERIC;
	if (slim_nil != apppix)
	{
		iself = slim_handle_lock(self);
		app = TSpecList_LockItem(&iself->fApps, apppix);
		OIPFApplication_onHide(app->fPanel, iself->fUserdata);
		TSpecList_UnlockItem(&iself->fApps, apppix);
		slim_handle_unlock(self);
	}
	return SLIM_E_OK;
}

static slim_pix
OIPFAppMgr_IsSuchAppListed(TOIPFAppMgr self, slim_half in_applicationID, slim_word in_organisationID)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_pix ret = slim_pix_nil;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return ret;
	}
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil)
	{
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT))
		{
			if ((app->fAppInfo.fDVBInfo.fApplicationID == in_applicationID) &&
				(app->fAppInfo.fDVBInfo.fOrganisationID == in_organisationID))
			{
				ret = visit.fIndex;
				break;
			}
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	slim_handle_unlock(self);
	return ret;
}

/* return slim_true if some signalled apps were killed or are not running*/
static slim_bool
OIPFAppMgr_KillNotSignalledAITApps(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_int in_count)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_bool ret = slim_false;
	slim_int i;
	
#ifdef SLIM_CONFIG_DEBUG
	OIPFApplicationManager_Dump(self);
#endif
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return slim_false;
	}
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil)
	{
		if (app->fType == OIPFAPPLICATIONTYPE_DVBAIT)
		{
			slim_bool appforkill = slim_true;
			for (i=0;i<in_count;i++)
			{
				if ((app->fAppInfo.fDVBInfo.fApplicationID == in_ai[i].fApplicationID) &&
					(app->fAppInfo.fDVBInfo.fOrganisationID == in_ai[i].fOrganisationID))
				{
					if (in_ai[i].fControlCode != DVBAPPLICATION_CONTROLCODE_KILL)
						appforkill = slim_false;
				}
			}
			if (appforkill)
			{
				ret = slim_true;
				OIPFApplication_KillAppTreeByPix(self, visit.fIndex);
			}
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	slim_handle_unlock(self);
	return ret;
}

static void
OIPFAppMgr_KillServiceBoundAITApps(TOIPFAppMgr self)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	
#ifdef SLIM_CONFIG_DEBUG
	OIPFApplicationManager_Dump(self);
#endif
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
	}
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil)
	{
#ifndef STB_PATCHES_216
		if (((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
			&& (app->fAppInfo.fDVBInfo.fIsServiceBound == slim_true))
#else
		if ((app->fType == OIPFAPPLICATIONTYPE_JS_CREATEAPP) ||
			(
				((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) ||
				 (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
				&& (app->fAppInfo.fDVBInfo.fIsServiceBound == slim_true))
			)
#endif
		{
			OIPFApplication_KillAppTreeByPix(self, visit.fIndex);
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	slim_handle_unlock(self);
}

static slim_int
OIPFAppMgr_GetCountOfRunningAITApps(TOIPFAppMgr self)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_int		ret = 0;

	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return slim_false;
	}
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil)
	{
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
			if ((app->fState == OIPFAPPLICATIONSTATE_LOADING)
				|| (app->fState == OIPFAPPLICATIONSTATE_RUNNING))
			{
				ret++;
			}
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	slim_handle_unlock(self);
	return ret;
}

static void
OIPFAppMgr_HasApplicationBBProtocol(TOIPFAppMgr self, slim_pix in_apppix, slim_bool* out_hasbroadband, slim_bool* out_hasbroadcast)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
    TSpecList		*apps = slim_nil;
	TDVBAppTransportProtocol* transports;
	slim_int		countofprotocols, i;
	slim_bool		hasbroadband = slim_false;
	slim_bool		hasbroadcast = slim_false;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	app = TSpecList_LockItem(apps, in_apppix);
	countofprotocols = app->fAppInfo.fDVBInfo.fTransportProtocolsCount;
	transports = (TDVBAppTransportProtocol*)slim_handle_lock(app->fAppInfo.fDVBInfo.fTransportProtocols);
	for (i=0;i<countofprotocols;i++)
	{
		if (!hasbroadband)
		{
			hasbroadband = (transports[i].fProtocolID == DVBAPPLICATION_PROTOCOL_HTTP);
		}
		if (!hasbroadcast)
		{
			hasbroadcast = (transports[i].fProtocolID == DVBAPPLICATION_PROTOCOL_DSMCC);
		}
	}
	TSpecList_UnlockItem(apps, in_apppix);
	slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
	slim_handle_unlock(self);
	if (out_hasbroadband)
		*out_hasbroadband = hasbroadband;
	if (out_hasbroadcast)
		*out_hasbroadcast = hasbroadcast;
}

static slim_int
OIPFAppMgr_GetCountOfRunningApps(TOIPFAppMgr self)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_int		ret = 0;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return slim_false;
	}
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil)
	{
		if ((app->fState == OIPFAPPLICATIONSTATE_LOADING)
			|| (app->fState == OIPFAPPLICATIONSTATE_RUNNING))
		{
			ret++;
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	slim_handle_unlock(self);
	return ret;
}


static slim_pix
OIPFAppMgr_SelectAppToLoad(TOIPFAppMgr self)
{
	slim_pix highestpriorityautostartapppix = slim_pix_nil;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_byte		currentprio;
	slim_bool		currentprioset = slim_false; 
	slim_bool		isbroadbandoperational;
	slim_bool		someappnotselectednobroadband = slim_false;

	if (OIPFAppMgr_GetCountOfRunningAITApps(self))
		return highestpriorityautostartapppix;

	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return slim_false;
	}

	isbroadbandoperational = OIPFAppMgr_isBroadbandOperationalPeerWrapper(iself->fUserdata);
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil)
	{
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
			if ((app->fAppInfo.fDVBInfo.fControlCode == DVBAPPLICATION_CONTROLCODE_AUTOSTART)
				&& (app->fState == OIPFAPPLICATIONSTATE_PRESENT))
			{
				slim_bool apphasbroadcastprotocol;
				slim_bool apphasbroadbandprotocol;
				OIPFAppMgr_HasApplicationBBProtocol(self, visit.fIndex, &apphasbroadbandprotocol, &apphasbroadcastprotocol);
				if ((apphasbroadcastprotocol) || ((apphasbroadbandprotocol) && (isbroadbandoperational)))
				{
					if (currentprioset)
					{
						if (currentprio < app->fAppInfo.fDVBInfo.fPriority)
						{
							currentprio = app->fAppInfo.fDVBInfo.fPriority;
							highestpriorityautostartapppix = visit.fIndex;
						}

					}
					else
					{
						currentprioset = slim_true;
						currentprio = app->fAppInfo.fDVBInfo.fPriority;
						highestpriorityautostartapppix = visit.fIndex;
					}
				}
				else if ((apphasbroadbandprotocol) && (!isbroadbandoperational))
				{
					someappnotselectednobroadband = slim_true;
				}
			}
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	if (someappnotselectednobroadband && (!highestpriorityautostartapppix))
	{
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND_INVISIBLE, slim_nil);
#else
		OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND, slim_nil);
#endif
	}
	slim_handle_unlock(self);
	return highestpriorityautostartapppix;
}


/** hbbtv: parse URL for duplicate "?" and replace "?" with "&" */
#ifdef STB_PATCHES_201

static slim_bool
OIPFAppMgr_checkParams(slim_char* url)
{
	slim_bool params = slim_false;

	while (*url != '\0')
	{
		if (params == slim_false)
		{
			if (*url == '?') 
				params = slim_true;
		}
		else {
			if (*url == '?') 
				*url = '&';
		}
		url++;
	}
	return params;
}
#endif

static slim_int
OIPFAppMgr_LoadApp(TOIPFAppMgr self, slim_pix in_apppix, slim_char *  in_param)
{
	slim_bool createret;
	TStringFormatCookie cookie;
	TDVBAppTransportProtocol* transports;
	TString url;
	slim_bool result;
	slim_char* s = slim_nil;
	slim_bool append_param = slim_false;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
    TSpecList		*apps = slim_nil;
	slim_int ret = SLIM_E_OK;
	
	if (!in_apppix)
		return SLIM_E_GENERIC;
	iself = slim_handle_lock(self);
	apps = &iself->fApps;
	slim_handle_unlock(self);
	app = TSpecList_LockItem(apps, in_apppix);
	
	/*Do not load the same app twice*/
	if (APP_STATE_NOT_LOADED(app->fState))
	{
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
			app->fIsBroadcastRelated=slim_true;
#endif
			if (app->fAppInfo.fDVBInfo.fTransportProtocolsCount > 0 )
			{
				app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol = 0;
			}
			transports = (TDVBAppTransportProtocol*)slim_handle_lock(app->fAppInfo.fDVBInfo.fTransportProtocols);
			if (app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol != -1)
			{	
				url = String_NewTS(transports[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL);
				if(in_param){
					append_param = slim_true;
				}
	
			}
			else
			{
				url = String_NewCS(SLIM_T(""));
			}
			if (!url) {
				/*TString_Delete(url);*/
				app->fState = OIPFAPPLICATIONSTATE_PRESENT_FAILEDTOCREATE;
				ret = SLIM_E_GENERIC;
				goto failure;
			}
	
			TString_StartFormat(url, &cookie);
			result = TString_FormatTS(url, &cookie, app->fAppInfo.fDVBInfo.fLocation);
			if ( result && slim_false != append_param) {
/** hbbtv: parse URL for duplicate "?" and replace "?" with "&" */
#ifdef STB_PATCHES_201
				slim_char* fUrl;
				result = TString_FormatCS(url, &cookie, in_param);
				fUrl = TString_Lock(url);
				OIPFAppMgr_checkParams(fUrl);
				TString_Unlock(url);
#else
				result = TString_FormatCS(url, &cookie, in_param);
#endif
			}
			if (!result) {
				TString_EndFormat(url, &cookie);
				slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
				app->fState = OIPFAPPLICATIONSTATE_PRESENT_FAILEDTOCREATE;
				ret = SLIM_E_GENERIC;
				goto failure;
			}
			
			TString_EndFormat(url, &cookie);
			slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
			s = TString_Lock(url);
#ifdef STB_PATCHES_192
			if (app->fState == OIPFAPPLICATIONSTATE_RELOADING)
			{
				/*OIPFAppMgr_onSetLocation results in unwanted effect - close/show sequence */
				createret = OIPFAppMgr_onSetLocation(self, iself->fUserdata, app->fPanel,s);		
				SLIM_DP(("Request to reload the app: %s",createret ? SLIM_T("SUCCESS") : SLIM_T("FAILURE")));
			
			}	
			else
#endif /*STB_PATCHES_192*/
			createret = OIPFAppMgr_onCreateApplication(self, in_apppix, s, iself->fUserdata, &app->fBrowserWindow, &app->fPanel);	
			TString_Unlock(url);
			TString_Delete(url);
			if (createret)
			{
				app->fState = OIPFAPPLICATIONSTATE_LOADING;
				app->fBrowserWindow->fOipfApp = in_apppix;
				OIPFApplicationManager_UpdateGlobalCurrentKeySet(self);
			}
			else
				app->fState = OIPFAPPLICATIONSTATE_PRESENT_FAILEDTOCREATE;
		}
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
		else
		{
			app->fIsBroadcastRelated=slim_false;
		}
#endif
	}
failure:
	TSpecList_UnlockItem(apps, in_apppix);

	return ret;
}

static slim_int 
OIPFAppMgr_UpdateAITAppData(TOIPFAppMgr self, TOIPFApp* app_data, TDVBApplicationInformation* in_ai, slim_bool isbroadbandoperational)
{
	slim_int result = SLIM_E_GENERIC;
	slim_bool  broadcastprotocolscount = 0;
	slim_int i = 0;
	if (app_data)
	{
		slim_bool     new_app = app_data->fApplicationID ? slim_false : slim_true;
		slim_bool app_running = app_data->fState == OIPFAPPLICATIONSTATE_LOADING ||  app_data->fState == OIPFAPPLICATIONSTATE_RUNNING ? slim_true : slim_false;
		slim_char* prevValue = slim_nil;
		slim_bool  bReload   = slim_false;
		TString		value;
		result = SLIM_E_OK;
		if (!isbroadbandoperational)
		{	
			/* checking if we will be able to run the app */
			/* what if the app already exists:
			1) should we remove it
			2) if it's running - should we kill it*/
			for(i=0;i<in_ai->fTransportProtocolsCount; i++)
			{
				if (in_ai->fTransportProtocols[i].fProtocolID == DVBAPPLICATION_PROTOCOL_DSMCC)
				broadcastprotocolscount++;
			}

			if (broadcastprotocolscount == 0)
			{
				/*We should remove already existing app if we are unable to run it*/

				return SLIM_E_NOTFOUND;
			}
		}
		
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		if(!new_app)
		{
			if( app_data->fAppInfo.fDVBInfo.fApplicationID  != in_ai->fApplicationID ||
				app_data->fAppInfo.fDVBInfo.fOrganisationID != in_ai->fOrganisationID ||
				app_data->fAppInfo.fDVBInfo.fVisibility	    != in_ai->fVisibility ||
				app_data->fAppInfo.fDVBInfo.fPriority       != in_ai->fPriority ||
				app_data->fAppInfo.fDVBInfo.fIsServiceBound != in_ai->fIsServiceBound
#ifdef STB_HBBTV_TELETEXT
				|| app_data->fAppInfo.fDVBInfo.fUsageType != in_ai->fUsageType
#endif /* STB_HBBTV_TELETEXT*/
				)
				bReload=slim_true;
		}
#endif
		app_data->fAppInfo.fDVBInfo.fApplicationID  = in_ai->fApplicationID;
		app_data->fAppInfo.fDVBInfo.fOrganisationID = in_ai->fOrganisationID;
		app_data->fAppInfo.fDVBInfo.fVisibility	    = in_ai->fVisibility;
		app_data->fAppInfo.fDVBInfo.fPriority       = in_ai->fPriority;
		app_data->fAppInfo.fDVBInfo.fControlCode    = in_ai->fControlCode;
		app_data->fAppInfo.fDVBInfo.fIsServiceBound = in_ai->fIsServiceBound;
#ifdef STB_HBBTV_TELETEXT
		app_data->fAppInfo.fDVBInfo.fUsageType = in_ai->fUsageType;
#endif /* STB_HBBTV_TELETEXT*/		
		
		if (in_ai->fLocation)
		{
			/*location has probably changed - should we reload the app?*/
			if (slim_nil != (value = String_NewCS(in_ai->fLocation)))
			{
				if (app_data->fAppInfo.fDVBInfo.fLocation)
				{
					if (!new_app)
					{
						prevValue = TString_Lock(app_data->fAppInfo.fDVBInfo.fLocation);
						if (slim_strcmp(prevValue,in_ai->fLocation))
							bReload |= slim_true;
						TString_Unlock(app_data->fAppInfo.fDVBInfo.fLocation);
					}
					TString_Delete(app_data->fAppInfo.fDVBInfo.fLocation);
				}	
				app_data->fAppInfo.fDVBInfo.fLocation = value;
				value = slim_nil;
			}
			else goto failure_memoryalloc;
		}
		
		if (in_ai->fIconLocator)
		{
			if (slim_nil != (value = String_NewCS(in_ai->fIconLocator)))
			{
				if (app_data->fAppInfo.fDVBInfo.fIconLocator)
				{
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
					if(!new_app)
					{
						prevValue = TString_Lock(app_data->fAppInfo.fDVBInfo.fIconLocator);
						if(slim_strcmp(prevValue,in_ai->fLocation))
							bReload=slim_true;
						TString_Unlock(app_data->fAppInfo.fDVBInfo.fIconLocator);
					}
#endif
					TString_Delete(app_data->fAppInfo.fDVBInfo.fIconLocator);
				}
				app_data->fAppInfo.fDVBInfo.fIconLocator = value;
				value = slim_nil;
			}
			else goto failure_memoryalloc;
		}
		
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		if(!new_app && app_data->fAppInfo.fDVBInfo.fIconFlags != in_ai->fIconFlags)
		{
			bReload=slim_true;
		}
#endif
		app_data->fAppInfo.fDVBInfo.fIconFlags = in_ai->fIconFlags;

		if (app_data->fAppInfo.fDVBInfo.fNamesCount)
		{
			TDVBAppName* app_names;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
			if(app_data->fAppInfo.fDVBInfo.fNamesCount!=in_ai->fNamesCount && !new_app)
				bReload=slim_true;
#endif
			app_names = slim_handle_lock(app_data->fAppInfo.fDVBInfo.fNames);
			for(i = 0; i < app_data->fAppInfo.fDVBInfo.fNamesCount; i++)
			{
				if (app_names[i].fName)
				{
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
					if(!new_app && !bReload)
					{
						prevValue = TString_Lock(app_names[i].fName);
						if(slim_strcmp(prevValue,in_ai->fNames[i].fName))
						{
							bReload=slim_true;
						}
					}

#endif
					TString_Delete(app_names[i].fName);
			}
					
			}
			slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fNames);
			slim_handle_free(app_data->fAppInfo.fDVBInfo.fNames);
		}
		app_data->fAppInfo.fDVBInfo.fNamesCount = in_ai->fNamesCount;
		app_data->fAppInfo.fDVBInfo.fNames      = 0 < in_ai->fNamesCount ? slim_handle_alloc(sizeof(TDVBAppName)*in_ai->fNamesCount) : slim_nil;
		if (app_data->fAppInfo.fDVBInfo.fNames)
		{
			TDVBAppName* app_names =  (TDVBAppName*)slim_handle_lock(app_data->fAppInfo.fDVBInfo.fNames);
			for(i=0;i<in_ai->fNamesCount; i++)
			{
				slim_memcpy(app_names[i].fISO639Code, in_ai->fNames[i].fISO639Code, 3);
				if (in_ai->fNames[i].fName)
					app_names[i].fName = String_NewCS(in_ai->fNames[i].fName);
				else
					app_names[i].fName = String_NewCS(SLIM_T(""));
				if (!app_names[i].fName)
				{
					slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fNames);
					goto failure_memoryalloc;
				}
			}
			slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fNames);
		}
		else 
			if (0 < in_ai->fNamesCount) goto failure_memoryalloc;
			
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(!new_app && app_data->fAppInfo.fDVBInfo.fBoundariesCount != in_ai->fBoundariesCount)
	{
		bReload=slim_true;
	}
#endif
		if (app_data->fAppInfo.fDVBInfo.fBoundaries)
		{
			TString* boundries = slim_handle_lock(app_data->fAppInfo.fDVBInfo.fBoundaries);
			for(i = 0; i < app_data->fAppInfo.fDVBInfo.fBoundariesCount; i++)
			{
				if (boundries[i])
				{
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
					if(!new_app && !bReload)
					{
						prevValue = TString_Lock(boundries[i]);
						if(slim_strcmp(prevValue,in_ai->fBoundaries[i]))
						{
							bReload=slim_true;
						}
						TString_Unlock(boundries[i]);
					}
#endif
					TString_Delete(boundries[i]);
			}
			}
			slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fBoundaries);
			slim_handle_free(app_data->fAppInfo.fDVBInfo.fBoundaries);

		}
		
		app_data->fAppInfo.fDVBInfo.fBoundariesCount = in_ai->fBoundariesCount;
		app_data->fAppInfo.fDVBInfo.fBoundaries      = 0 < in_ai->fBoundariesCount ? slim_handle_alloc(sizeof(TString)*in_ai->fBoundariesCount): slim_nil;
		if (app_data->fAppInfo.fDVBInfo.fBoundaries)
		{	
			TString* boundries  = (TString*)slim_handle_lock(app_data->fAppInfo.fDVBInfo.fBoundaries);
			for(i=0;i<app_data->fAppInfo.fDVBInfo.fBoundariesCount; i++)
			{
				boundries[i] = String_NewCS(in_ai->fBoundaries[i]);
				if (!boundries[i])
				{
					slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fBoundaries);
					goto failure_memoryalloc;
				}
			}
			slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fBoundaries);
		}
		else 
			if (0 < in_ai->fBoundariesCount) goto failure_memoryalloc;

		
		if ( /*slim_true != new_app && */app_data->fAppInfo.fDVBInfo.fTransportProtocolsCount)
		{
			/*@TODO:Verify current protocol and update it if necessary!!*/
			TDVBAppTransportProtocol* protocols = slim_handle_lock(app_data->fAppInfo.fDVBInfo.fTransportProtocols);
			if( app_running && -1 != app_data->fAppInfo.fDVBInfo.fCurrentLoadingProtocol)
			{
				slim_int prevProtoID = protocols[app_data->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fProtocolID;
				slim_int j = 0;
				if (protocols[app_data->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL)
				for(;j<in_ai->fTransportProtocolsCount;++j)
				{
					if (in_ai->fTransportProtocols[j].fProtocolID == prevProtoID
					&& in_ai->fTransportProtocols[j].fBaseURL)
					{
						prevValue = TString_Lock(protocols[app_data->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL);
						if(slim_strcmp(in_ai->fTransportProtocols[j].fBaseURL,prevValue))
						{
							bReload |= slim_true;
						}
						TString_Unlock(protocols[app_data->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL);
					}
				}
			}

			for(i = 0; i < app_data->fAppInfo.fDVBInfo.fTransportProtocolsCount; i++)
			{	
				if (protocols[i].fBaseURL)
					TString_Delete(protocols[i].fBaseURL);
			}
			slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fTransportProtocols);
			slim_handle_free(app_data->fAppInfo.fDVBInfo.fTransportProtocols);

		}
		app_data->fAppInfo.fDVBInfo.fTransportProtocolsCount = in_ai->fTransportProtocolsCount;
		if (in_ai->fTransportProtocolsCount)
		{
			TDVBAppTransportProtocol* protocols;
			slim_int j;
			
			if (!isbroadbandoperational)
			{
				app_data->fAppInfo.fDVBInfo.fTransportProtocols = slim_handle_alloc(sizeof(TDVBAppTransportProtocol)*broadcastprotocolscount);
				app_data->fAppInfo.fDVBInfo.fTransportProtocolsCount = broadcastprotocolscount;
			}
			else
			{
				app_data->fAppInfo.fDVBInfo.fTransportProtocols = slim_handle_alloc(sizeof(TDVBAppTransportProtocol)*in_ai->fTransportProtocolsCount);
				app_data->fAppInfo.fDVBInfo.fTransportProtocolsCount = in_ai->fTransportProtocolsCount;
			}
			if (!app_data->fAppInfo.fDVBInfo.fTransportProtocols)

				goto failure_memoryalloc;

			protocols = (TDVBAppTransportProtocol*)slim_handle_lock(app_data->fAppInfo.fDVBInfo.fTransportProtocols);
			
			for(i=0,j=0;i<in_ai->fTransportProtocolsCount; i++)
			{
				if (in_ai->fTransportProtocols[i].fProtocolID == DVBAPPLICATION_PROTOCOL_HTTP)
				{ /* discard broadband signaling if broadband connection is not operational */
					if (!isbroadbandoperational)
						continue;
				}
				protocols[j].fProtocolID = in_ai->fTransportProtocols[i].fProtocolID;
				if (in_ai->fTransportProtocols[i].fBaseURL)
				{
					protocols[j].fBaseURL = String_NewCS(in_ai->fTransportProtocols[i].fBaseURL);
				}
				else
					protocols[j].fBaseURL = String_NewCS(SLIM_T(""));
				/*What about loading status?*/	
				if (!protocols[j].fBaseURL)
				{
					slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fTransportProtocols);
					goto failure_memoryalloc;
				}
				protocols[j].fLoadingStatus = OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_NOTTRIED;
				j++;
			}
			slim_handle_unlock(app_data->fAppInfo.fDVBInfo.fTransportProtocols);

		}

		app_data->fAppInfo.fDVBInfo.fCurrentLoadingProtocol = -1;
		/*The app should get reloaded - destroying and loading it again will result in bad user experience - this is still waiting to be clarified - project specific!!!*/
		if (app_running && bReload) 
		{
			iTOIPFAppMgr*  iself;
#ifndef STB_PATCHES_192
			TOIPFApp*        app;
			TSpecList*      apps = slim_nil;
			TListVisit     visit;
			slim_char*     app_id = TString_Lock(app_data->fApplicationID);
			slim_pix      apppix = TOIPFApplicationManager_FindAppByAPPID(self,app_id);
			TString_Unlock(app_data->fApplicationID);
 #endif

			iself = slim_handle_lock(self);

#ifndef STB_PATCHES_192	
			app_data->fState = OIPFAPPLICATIONSTATE_DESTROYED;
			apps = &(iself->fApps);
		
			if (TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
			{
				app = TSpecList_VisitFirst(apps, &visit);
				while (app != slim_nil) {
					if (OIPFApplication_IsAppAncestorOfApp(self, visit.fIndex, apppix))
						app->fState = OIPFAPPLICATIONSTATE_DESTROYING;
					app = TSpecList_VisitNext(apps, &visit);
				}			
				TSpecList_EndVisit(apps, &visit);			
			}
#else
            /* app_data->fState = OIPFAPPLICATIONSTATE_RELOADING; */
#endif /*STB_PATCHES_192*/
			iself->fDirty = slim_true;
			slim_handle_unlock(self);
		}
		return result;

failure_memoryalloc:
	if (slim_false != new_app)
		OIPFApp_Tidy(app_data);
	return SLIM_E_GENERIC;

	}
	return result;
	
}
static slim_int
OIPFAppMgr_ProcessAITUpdate(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_bool isbroadbandoperational)
{
	TOIPFApp		app;
	iTOIPFAppMgr*        iself = slim_nil;
	slim_pix    listed_app_pix = slim_pix_nil;
	TSpecList*            apps = slim_nil;
	slim_int		    result = SLIM_E_OK;
	
	if (slim_pix_nil != (listed_app_pix = OIPFAppMgr_IsSuchAppListed(self, in_ai->fApplicationID, in_ai->fOrganisationID)))
	{	
		TOIPFApp* updated_app = slim_nil;
		iself = slim_handle_lock(self);
		updated_app = TSpecList_LockItem(&(iself->fApps),listed_app_pix);
		if (OIPFAPPLICATIONSTATE_KILLED != updated_app->fState )
			result = OIPFAppMgr_UpdateAITAppData(self,updated_app,in_ai,isbroadbandoperational);
		else if (DVBAPPLICATION_CONTROLCODE_KILL != in_ai->fControlCode)
		{
			TSpecList_UnlockItem(&(iself->fApps),listed_app_pix);
			slim_handle_unlock(self);
			goto CREATE_NEW_APP;
		}
		TSpecList_UnlockItem(&(iself->fApps),listed_app_pix);
		slim_handle_unlock(self);
		/*@TODO:Should we remove the app case problems with updating the AIT data?*/
		return result;
	}
	else
	{
CREATE_NEW_APP:
		slim_memset(&app,0,sizeof(TOIPFApp));
		app.fType = OIPFAPPLICATIONTYPE_DVBAIT;
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX		
		app.fIsBroadcastRelated=slim_true;
#endif
		app.fState = OIPFAPPLICATIONSTATE_PRESENT;
		app.fParentApp = slim_pix_nil;
		app.fAppInfo.fDVBInfo.fCurrentLoadingProtocol = -1;
		app.fCurrentKeySet = HBBTV_KEYSET_NONE; /*(@see HbbTv spec)*/
		if (SLIM_E_OK == ( result = OIPFAppMgr_UpdateAITAppData(self,&app,in_ai,isbroadbandoperational)))
		{
			app.fApplicationID = OIPFAppMgr_GenerateNewApplicationID(self,in_ai->fOrganisationID, in_ai->fApplicationID);
			
			if (!app.fApplicationID)
				result = SLIM_E_GENERIC;
		}	
	}

	if (SLIM_E_OK == result )
	{
		iself = slim_handle_lock(self);
		apps = &(iself->fApps);

		TSpecList_Append(apps,&app);
		iself->fDirty = slim_true;

		slim_handle_unlock(self);
	#ifdef SLIM_CONFIG_DEBUG
		OIPFApplicationManager_Dump(self);
	#endif
	}
	else
		OIPFApp_Tidy(&app);	
	return result;
}

static slim_int
TOIPFAppMgr_OnAITRealUpdate(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_int in_count,slim_bool in_usexml)
{
	slim_int i;
	slim_int ret = SLIM_E_OK, runningaitcount;
	slim_bool somethingkilled;
	slim_bool isbroadbandoperational;
	slim_pix apptoload;
	iTOIPFAppMgr	*iself = slim_nil;
    if (!in_usexml)
		somethingkilled = OIPFAppMgr_KillNotSignalledAITApps(self, in_ai, in_count);


	runningaitcount = OIPFAppMgr_GetCountOfRunningAITApps(self);
	if (in_count)
	{
		slim_bool notstartednobroadband = slim_false;
		iself = slim_handle_lock(self);
		isbroadbandoperational = OIPFAppMgr_isBroadbandOperationalPeerWrapper(iself->fUserdata);
		slim_handle_unlock(self);
		for (i = 0; i< in_count; i++)
		{
			if (in_ai[i].fControlCode == DVBAPPLICATION_CONTROLCODE_KILL)
				continue;
			ret = OIPFAppMgr_ProcessAITUpdate(self, &in_ai[i], isbroadbandoperational);
			if (ret == SLIM_E_NOTFOUND)
			{
				if (!notstartednobroadband)
					notstartednobroadband = slim_true;
			}
			else
			{
				if (notstartednobroadband)
					notstartednobroadband = slim_false;
			}
		}
			if ((notstartednobroadband) && (!runningaitcount))
			{
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
			OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND_INVISIBLE, slim_nil);
#else
				OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND, slim_nil);
#endif
		}
	}
	TOIPFApplicationManager_Progress(self);
	apptoload = OIPFAppMgr_SelectAppToLoad(self);
	ret = OIPFAppMgr_LoadApp(self, apptoload, slim_nil);
#ifdef SLIM_CONFIG_DEBUG
/*	SLIM_DP(("After OIPFAppMgr_onAITUpdate: %d", in_count));*/
	OIPFApplicationManager_Dump(self);
#endif
	return ret;    
}

slim_int
TOIPFAppMgr_OnAITUpdate(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_int in_count)
{
    return TOIPFAppMgr_OnAITRealUpdate(self, in_ai, in_count, slim_false);
}

#ifdef SLIM_CONFIG_USE_AITX

slim_int
TOIPFAppMgr_OnAITSafeUpdate(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_int in_count)
{
	return TOIPFAppMgr_OnAITRealUpdate(self, in_ai, in_count, slim_true);	
}

void
TOIPFAppMgr_OnAITApply(TOIPFAppMgr self, TDVBApplicationInformation** in_ai, TStreamContent in_content, slim_int in_count)
{
	parse_xmlfile(TStreamContent_Content(in_content),TStreamContent_CurrentLength(in_content),in_ai,&in_count);	
	TOIPFAppMgr_OnAITSafeUpdate(self, *in_ai, in_count);
}

#endif

void
TOIPFAppMgr_OnServiceSelected(TOIPFAppMgr self)
{
	OIPFAppMgr_KillServiceBoundAITApps(self);
}

TString
TOIPFAppMgr_GetApplicationID(TOIPFAppMgr self, TBrowserPane* in_pane)
{
	return TOIPFApplicationManager_GetOwnerApplicationID(self, in_pane);
}

slim_bool
TOIPFApplicationManager_CheckSetLocation(TOIPFAppMgr self, TBrowserPane* in_pane, TURLString in_url)
{
	return TOIPFApplicationManager_CheckRequestInclusion(self, in_pane, in_url);
}

slim_bool
TOIPFApplicationManager_CheckRequestInclusion(TOIPFAppMgr self, TBrowserPane* in_pane, TURLString in_url)
{
	slim_pix apppix;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	slim_bool		ret = slim_true;
	slim_char*		surl;
	slim_int		surllen;
	
	if (!self)
		return slim_true;

	if (!in_pane)
		return slim_true;

	if (!in_url)
		return slim_true;

	apppix = in_pane->fBrowserWindow->fOipfApp;
	surllen = TURLString_Length(in_url);
	surl = TURLString_Lock(in_url);
	iself = slim_handle_lock(self);
	app = TSpecList_LockItem(&iself->fApps, apppix);
	if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
	{
		if (app->fAppInfo.fDVBInfo.fBoundariesCount == 0)
		{
			goto leave;	
		}
		else
		{
			slim_int i;
			TString* p;
			p = slim_handle_lock(app->fAppInfo.fDVBInfo.fBoundaries);
			for(i = 0; i < app->fAppInfo.fDVBInfo.fBoundariesCount; i++)
			{
				slim_int pboundarylen = TString_Length(p[i]);
				slim_char* pboundary = TString_Lock(p[i]);
				ret = slim_ss_iprefix_ss( surl, surllen,pboundary, pboundarylen) ;
				TString_Unlock(p[i]);
				if (slim_false != ret)
				{
					slim_handle_unlock(app->fAppInfo.fDVBInfo.fBoundaries);
					goto leave;
				}
			}
			slim_handle_unlock(app->fAppInfo.fDVBInfo.fBoundaries);
		}
		
	}
leave:
	TSpecList_UnlockItem(&iself->fApps, apppix);
	slim_handle_unlock(self);
	TURLString_Unlock(in_url);
	return ret;
}

slim_bool TOIPFApplicationManager_CheckIfAppAfterDestroy(TOIPFAppMgr self, TBrowserPane* in_pane)
{
	slim_pix apppix;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	slim_bool		ret = slim_false;
	
    if (!self)
    	return slim_false;

    if (!in_pane)
    	return slim_false;

	apppix = in_pane->fBrowserWindow->fOipfApp;
	iself = slim_handle_lock(self);
	app = TSpecList_LockItem(&iself->fApps, apppix);
	if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
	{
		if ((app->fState == OIPFAPPLICATIONSTATE_DESTROYING)
			|| (app->fState == OIPFAPPLICATIONSTATE_DESTROYED)
			|| (app->fState == OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT))
		{
			ret = slim_true;
		}
	}
	TSpecList_UnlockItem(&iself->fApps, apppix);
	slim_handle_unlock(self);
	return ret;
}

TString
TOIPFApplicationManager_GetOwnerApplicationID(TOIPFAppMgr self, TBrowserPane* in_bp)
{
	slim_bool found = slim_false;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
	TString ret = slim_nil;
    TSpecList		*apps = slim_nil;
	slim_int counter = 0;
/*
	slim_char* s;
	
	if (in_bp->fSourceURL)
		s = TURLString_Lock(in_bp->fSourceURL);
	else
		s = SLIM_T("NOURL");
	SLIM_DP(("OIPFApplicationManager_getOwnerApplicationID: BP: %x, BW: %x, url: %s", in_bp, in_bp->fBrowserWindow, s));
	if (in_bp->fSourceURL)
		TURLString_Unlock(in_bp->fSourceURL);
*/
#ifdef SLIM_CONFIG_DEBUG
	OIPFApplicationManager_Dump(self);
#endif

	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return slim_nil;
	}
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		if (app->fBrowserWindow == in_bp->fBrowserWindow)
		{
			found = slim_true;
			ret = app->fApplicationID;
		}
		if (found)
			break;
		app = TSpecList_VisitNext(apps, &visit);
		counter++;
	}
	
	TSpecList_EndVisit(apps, &visit);
	
	slim_handle_unlock(self);
	SLIM_ASSERT(ret);
	/*application ID as TString. It must not be freed by the caller
	- so if failed to find one - do not allocate memory creating  NO_APP_ID*/ 
	return ret;
}

slim_int
TOIPFApplicationManager_GetNumChildApplicationsForAppIDPeer(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_appid)
{
	slim_int ret = 0;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_pix apppix;

	apppix = TOIPFApplicationManager_FindAppByAPPID(self, in_appid);
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		return 0;
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		if ((app->fParentApp == apppix) && (apppix != 0))
		{
			ret++;
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	
	slim_handle_unlock(self);
	
	return ret;
}

slim_int
TOIPFApplicationManager_GetChildApplicationForAppIDByIndexPeer(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  slim_char *in_appid, slim_int in_index, OIPFString* out_applicationid)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_int counter = 0;
	slim_pix apppix;
	
	apppix = TOIPFApplicationManager_FindAppByAPPID(self, in_appid);
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(self);
		return SLIM_E_GENERIC;
	}
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		if ((app->fParentApp == apppix) && (apppix != 0))
		{
			if (counter == in_index)
			{
				*out_applicationid = (OIPFString)String_NewTS(app->fApplicationID);
				break;
			}
			counter++;
		}
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	
	slim_handle_unlock(self);
	
	return SLIM_E_OK;
}

slim_pix
TOIPFApplicationManager_FindAppByAPPID(TOIPFAppMgr self, slim_char *in_appid)
{
	slim_bool found = slim_false;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
	slim_pix		pix = slim_nil;
    TSpecList		*apps = slim_nil;
	slim_int counter = 0;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		return slim_pix_nil;
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		slim_char* s;
		s = TString_Lock(app->fApplicationID);
		if (slim_strcmp(s,in_appid) == 0)
		{
			found = slim_true;
			pix = visit.fIndex;
		}
		TString_Unlock(app->fApplicationID);
		if (found)
			break;
		app = TSpecList_VisitNext(apps, &visit);
		counter++;
	}
	
	TSpecList_EndVisit(apps, &visit);
	
	slim_handle_unlock(self);

	return pix;


}

#if 0
/* For future usage maybe */
static slim_pix
OIPFApplicationManager_FindAppByBW(TOIPFAppMgr self, TBrowserWindow* in_bw)
{
	slim_bool found = slim_false;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
	slim_pix		pix = slim_nil;
    TSpecList		*apps = slim_nil;
	slim_int counter = 0;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		return slim_pix_nil;
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		if (app->fBrowserWindow == in_bw)
		{
			found = slim_true;
			pix = visit.fIndex;
		}
		if (found)
			break;
		app = TSpecList_VisitNext(apps, &visit);
		counter++;
	}
	
	TSpecList_EndVisit(apps, &visit);
	
	slim_handle_unlock(self);
	
	return pix;
	
	
}
#endif /*0*/

slim_int
TOIPFApplication_CreateApp(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid, slim_char* in_url, slim_bool in_createChild, TString* out_applicationid)
{
	slim_bool created;
	TString appid;
	created = TOIPFAppMgr_CreateApp(self,in_url,in_createChild,in_appid, slim_pix_nil, OIPFAPPLICATIONTYPE_JS_CREATEAPP, &appid, slim_nil, slim_nil, slim_nil);
	if (created && out_applicationid)
	{
		*out_applicationid = appid;	
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

static slim_bool
OIPFApplication_IsAppAncestorOfApp(TOIPFAppMgr self, slim_pix in_apppix, slim_pix in_ancestorapppix)
{
	slim_pix apppix;
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	slim_bool		ret = slim_false;
	slim_pix		parentpix;
	
	apppix = in_apppix;
loop:
	iself = slim_handle_lock(self);
	app = TSpecList_LockItem(&iself->fApps, apppix);
	parentpix = app->fParentApp;
	TSpecList_UnlockItem(&iself->fApps, apppix);
	if (parentpix)
	{
		if (parentpix == in_ancestorapppix)
			ret = slim_true;
		else
		{
			apppix = parentpix;
			goto loop;
		}
	}
	slim_handle_unlock(self);
	return ret;
}

static void
OIPFApplication_KillAppTreeByPix(TOIPFAppMgr self, slim_pix in_apppix)
{
	TOIPFApp* app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;

	iself = slim_handle_lock(self);
	app = TSpecList_LockItem(&iself->fApps, in_apppix);
	app->fState = OIPFAPPLICATIONSTATE_KILLED;
	TSpecList_UnlockItem(&iself->fApps, in_apppix);
	apps = &(iself->fApps);

	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		return;
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		if (OIPFApplication_IsAppAncestorOfApp(self, visit.fIndex, in_apppix))
			app->fState = OIPFAPPLICATIONSTATE_KILLED;
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	iself->fDirty = slim_true;
	slim_handle_unlock(self);
}

slim_int
TOIPFApplication_Destroy(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid, TBrowserPane* in_srcpane)
{
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	iTOIPFAppMgr    *iself;
	slim_pix apppix;
	TOIPFApp* app;
	slim_char* appid;

	appid = TString_Lock(in_appid);
	apppix = TOIPFApplicationManager_FindAppByAPPID(self, appid);
	TString_Unlock(in_appid);

	if (apppix == slim_pix_nil)
		return SLIM_E_GENERIC;
	iself = slim_handle_lock(self);
	app = TSpecList_LockItem(&iself->fApps, apppix);
	if (in_srcpane && (app->fBrowserWindow == in_srcpane->fBrowserWindow))
		app->fState = OIPFAPPLICATIONSTATE_DESTROYED;
	else
	{
		/* If the app has already been set to destroy - do not take step back case
		   any action has been already undertaken */
		if (app->fState != OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT
		&&  app->fState != OIPFAPPLICATIONSTATE_DESTROYED
		&&  app->fState != OIPFAPPLICATIONSTATE_KILLED)
			app->fState = OIPFAPPLICATIONSTATE_DESTROYING;
	}
	TSpecList_UnlockItem(&iself->fApps, apppix);
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		return SLIM_E_GENERIC;
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		if (OIPFApplication_IsAppAncestorOfApp(self, visit.fIndex, apppix))
			app->fState = OIPFAPPLICATIONSTATE_DESTROYING;
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	iself->fDirty = slim_true;
	slim_handle_unlock(self);
	return SLIM_E_OK;
}

slim_int
TOIPFApplication_Show(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid)
{
	slim_pix apppix;
	slim_char* appid;
	
	appid = TString_Lock(in_appid);
	apppix = TOIPFApplicationManager_FindAppByAPPID(self, appid);
	TString_Unlock(in_appid);

	TOIPFAppMgr_ShowApp(self, apppix, slim_nil);
	return SLIM_E_OK;
}

slim_int
TOIPFApplication_Hide(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid)
{
	slim_pix apppix;
	slim_char* appid;
	
	appid = TString_Lock(in_appid);
	apppix = TOIPFApplicationManager_FindAppByAPPID(self, appid);
	TString_Unlock(in_appid);
	
	TOIPFAppMgr_HideApp(self, apppix, slim_nil);
	return SLIM_E_OK;
}

static void
OIPFApplication_HideAppByPix(TOIPFAppMgr self, slim_pix in_apppix)
{
	TOIPFApp* app;
	iTOIPFAppMgr    *iself;
	iself = slim_handle_lock(self);
	app = TSpecList_LockItem(&iself->fApps, in_apppix);
	if (app->fPanel)
		TOIPFAppMgr_HideApp(self, in_apppix, slim_nil);
	app->fState = OIPFAPPLICATIONSTATE_PRESENT;
	TSpecList_UnlockItem(&iself->fApps, in_apppix);
	slim_handle_unlock(self);
}

static void
DVBAppInformation_Tidy(TDVBAppInformation* in_appinfo)
{
	slim_int i;
	if (in_appinfo->fBoundariesCount)
	{
		TString* p;
		p = slim_handle_lock(in_appinfo->fBoundaries);
		for(i = 0; i < in_appinfo->fBoundariesCount; i++)
		{
			if (p[i])
			{
				TString_Delete(p[i]);
			}
		}
		slim_handle_unlock(in_appinfo->fBoundaries);
		slim_handle_free(in_appinfo->fBoundaries);
	}
	if (in_appinfo->fTransportProtocolsCount)
	{
		TDVBAppTransportProtocol* p;
		p = slim_handle_lock(in_appinfo->fTransportProtocols);
		for(i = 0; i < in_appinfo->fTransportProtocolsCount; i++)
		{
			if (p[i].fBaseURL)
			{
				TString_Delete(p[i].fBaseURL);
			}
		}
		slim_handle_unlock(in_appinfo->fTransportProtocols);
		slim_handle_free(in_appinfo->fTransportProtocols);
	}
	if (in_appinfo->fLocation)
	{
		TString_Delete(in_appinfo->fLocation);
	}
	if (in_appinfo->fIconLocator)
	{
		TString_Delete(in_appinfo->fIconLocator);
	}
	if (in_appinfo->fNamesCount)
	{
		TDVBAppName* p;
		p = slim_handle_lock(in_appinfo->fNames);
		for(i = 0; i < in_appinfo->fNamesCount; i++)
		{
			if (p[i].fName)
			{
				TString_Delete(p[i].fName);
			}
		}
		slim_handle_unlock(in_appinfo->fNames);
		slim_handle_free(in_appinfo->fNames);
	}
	slim_memset(in_appinfo,0,sizeof(TDVBAppInformation));

}

static void
OIPFApp_Tidy(TOIPFApp* app)
{
	if (app->fApplicationID)
	{
		TString_Delete(app->fApplicationID);
	}
	if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		DVBAppInformation_Tidy(&app->fAppInfo.fDVBInfo);
	else
	{
		if (app->fAppInfo.fInfo.fLocation)
			TString_Delete(app->fAppInfo.fInfo.fLocation);
	}
	slim_memset(app,0,sizeof(TOIPFApp));
}

static void
OIPFApplicationManager_ApplicationTidy(TSpecList *apps, slim_pix in_apppix)
{
	TOIPFApp*		app;
	app = TSpecList_LockItem(apps, in_apppix);
	OIPFApp_Tidy(app);
	TSpecList_UnlockItem(apps, in_apppix);
}

void
EBL_CallAppHandlers(slim_opaque hEBL, slim_pix in_apppix, slim_char* in_handlerName);

slim_int
TOIPFApplicationManager_Progress(TOIPFAppMgr self)
{
	TOIPFApp *app = slim_nil;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_pix		fToBeRemoved = slim_pix_nil;
	slim_int ret = SLIM_INT_MAX;
	slim_bool fStayDirty = slim_false;
	slim_bool fToBeRemovedByKill = slim_false;	

#ifdef STB_PATCHES_207
	static slim_bool _in_progress = slim_false;
	/*TODO: Replace this with a POSIX semaphore maybe*/
	
	if (_in_progress)
	{
		SLIM_DP(("[LP_DEBUG]<%d> %s called while ALREADY IN PROGRESS !!!!!!!\n", slimGetTickCountPeer()/*, __FUNCTION__*/));
		/*		EBL_setTimer(iself->browserLib, 13, (slim_opaque)self);*/
		/*		should we maybe trigger a new progress wakeup */
		return 0;
	}
	else
	{
		_in_progress = slim_true;
	}
#endif /* STB_PATCHES_207 */

	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (iself->fDirty)
	{
#ifdef SLIM_CONFIG_DEBUG
/*		SLIM_DP(("OIPFApplicationManager_Progress start"));*/
		OIPFApplicationManager_Dump(self);
#endif
loop:
		fToBeRemovedByKill = slim_false;
		if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
			goto failure;

		app = TSpecList_VisitFirst(apps, &visit);
		while ((app != slim_nil) && (!fToBeRemoved)) {
			switch(app->fState) 
			{

			case OIPFAPPLICATIONSTATE_LOADERROR:
#ifdef STB_PATCHES_228
				app->fState = OIPFAPPLICATIONSTATE_PRESENT;
				fStayDirty = slim_true;
				break;
#endif /*STB_PATCHES_228*/
			case OIPFAPPLICATIONSTATE_PRESENT_FAILEDTOCREATE:
			case OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND:
/*				if (app->fType == OIPFAPPLICATIONTYPE_JS_CREATEAPP)*/
				{
					app->fState = OIPFAPPLICATIONSTATE_DESTROYED;
					fStayDirty = slim_true;
					fToBeRemovedByKill = slim_true;
				}
				break;
			case OIPFAPPLICATIONSTATE_PRESENT:
				break;
#ifdef STB_PATCHES_192
			case OIPFAPPLICATIONSTATE_RELOADING:
				OIPFAppMgr_LoadApp(self,visit.fIndex,slim_nil);
				break;
#endif
			case OIPFAPPLICATIONSTATE_DESTROYING:
				app->fState = OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT;
				EBL_CallAppHandlers(iself->fUserdata,visit.fIndex,SLIM_T("onApplicationDestroyRequest"));
				fStayDirty = slim_true;
				app->fDestroyRequestTickCount = slimGetTickCountPeer();
				break;
			case OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT:
				if (app->fDestroyRequestTickCount + iself->fDestroyWatchdog < slimGetTickCountPeer())
				{
					app->fState = OIPFAPPLICATIONSTATE_DESTROYED;
				}
				fStayDirty = slim_true;
				break;
			case OIPFAPPLICATIONSTATE_DESTROYED:
				SLIM_DP(("Destroying app: BW: %x", app->fBrowserWindow));
				if (app->fBrowserWindow && app->fPanel)
				{
					OIPFAppMgr_onDestroyApplication(self, visit.fIndex, iself->fUserdata, app->fBrowserWindow, app->fPanel);
					app->fBrowserWindow = slim_nil;
					app->fPanel = slim_nil;
					app->fState = OIPFAPPLICATIONSTATE_PRESENT;
					app->fCurrentKeySet = HBBTV_KEYSET_NONE;
					OIPFApplicationManager_UpdateGlobalCurrentKeySet(self);		
				}
				fToBeRemoved = visit.fIndex;
				fStayDirty = slim_true;
				break;
			case OIPFAPPLICATIONSTATE_KILLED:
				SLIM_DP(("Killing app: BW: %x", app->fBrowserWindow));
				if (app->fBrowserWindow && app->fPanel)
				{
					OIPFAppMgr_onDestroyApplication(self, visit.fIndex, iself->fUserdata, app->fBrowserWindow, app->fPanel);
				        app->fCurrentKeySet = HBBTV_KEYSET_NONE;
					OIPFApplicationManager_UpdateGlobalCurrentKeySet(self);	
				}
				fToBeRemovedByKill = slim_true;
				fToBeRemoved = visit.fIndex;
				fStayDirty = slim_true;
				break;
			default:
				break;
			}
			app = TSpecList_VisitNext(apps, &visit);
		}
		
		TSpecList_EndVisit(apps, &visit);
		if (fToBeRemoved)
		{
			slim_pix apptoload;
			if (fToBeRemovedByKill)
			{
				OIPFApplicationManager_ApplicationTidy(apps,fToBeRemoved);
				TSpecList_Remove(apps,fToBeRemoved);
			}
			else 
			{
				OIPFApplicationType type;
				app = TSpecList_LockItem(apps,fToBeRemoved);
				type = app->fType;
				TSpecList_UnlockItem(apps,fToBeRemoved);

					if (!((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT)))
				{
					OIPFApplicationManager_ApplicationTidy(apps,fToBeRemoved);
					TSpecList_Remove(apps,fToBeRemoved);
				}
				if (OIPFAppMgr_GetCountOfRunningApps(self) == 0)
				{
					TDOMExt_DiscardRemainingInstanceIDs();
					apptoload = OIPFAppMgr_SelectAppToLoad(self);
					OIPFAppMgr_LoadApp(self, apptoload, slim_nil);
				}
			}
			fToBeRemoved = slim_pix_nil;
			goto loop;
			
		}
		if (!fStayDirty)
		{
			iself->fDirty = slim_false;
		}
		if (iself->fDirty)
			ret = 0; 
#ifdef SLIM_CONFIG_DEBUG
/*		SLIM_DP(("OIPFApplicationManager_Progress end"));*/
		OIPFApplicationManager_Dump(self);
#endif
	}	

failure:
	slim_handle_unlock(self);
	
#ifdef STB_PATCHES_207
	_in_progress = slim_false;
#endif

	return ret;
}

#ifdef SLIM_CONFIG_DEBUG
static void
OIPFApplicationManager_Dump(TOIPFAppMgr self)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		goto failure;

	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		slim_char* s;
		slim_char* type;
		slim_char* state;
		slim_char* controlcode = SLIM_T("NOCODE");
		slim_char* loadstatus = SLIM_T("ERR");
		slim_char* url = SLIM_T("NOURL");
		slim_char* baseUrl = SLIM_T("");

		s = TString_Lock(app->fApplicationID);
		switch(app->fType)
		{
		case OIPFAPPLICATIONTYPE_USER:
			type = SLIM_T("USER");
			break;
		case OIPFAPPLICATIONTYPE_DVBAIT:
			type = SLIM_T("DVBAIT");
			break;
		case OIPFAPPLICATIONTYPE_WEBAIT:
			type = SLIM_T("WEBAIT");
			break;
		case OIPFAPPLICATIONTYPE_PLATFORM:
			type = SLIM_T("PLATFORM");
			break;
		case OIPFAPPLICATIONTYPE_JS_OPEN_WINDOW:
			type = SLIM_T("JS_OPEN_WINDOW");
			break;
		case OIPFAPPLICATIONTYPE_JS_CREATEAPP:
			type = SLIM_T("JS_CREATEAPP");
			break;
		default:
			type = SLIM_T("ERR");
			break;
		}
		switch(app->fState)
		{
		case OIPFAPPLICATIONSTATE_PRESENT_FAILEDTOCREATE:
			state = SLIM_T("PRESENT_FAILEDTOCREATE");
			break;
		case OIPFAPPLICATIONSTATE_PRESENT:
			state = SLIM_T("PRESENT");
			break;
		case OIPFAPPLICATIONSTATE_LOADING:
			state = SLIM_T("LOADING");
			break;
		case OIPFAPPLICATIONSTATE_LOADERROR:
			state = SLIM_T("LOADERROR");
			break;
		case OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND:
			state = SLIM_T("LOADERROR_MISSINGBROADBAND");
			break;
		case OIPFAPPLICATIONSTATE_RUNNING:
			state = SLIM_T("RUNNING");
			break;
#ifdef STB_PATCHES_192
		case OIPFAPPLICATIONSTATE_RELOADING:
			state = SLIM_T("RELOADING");
			break;
#endif
		case OIPFAPPLICATIONSTATE_DESTROYING: 
			state = SLIM_T("DESTROYING");
			break;
		case OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT: 
			state = SLIM_T("REQUESTINGDESTROYEVENT");
			break;
		case OIPFAPPLICATIONSTATE_DESTROYED: 
			state = SLIM_T("DESTROYED");
			break;
		default:
			state = SLIM_T("ERR");
			break;
		}
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
			switch(app->fAppInfo.fDVBInfo.fControlCode)
			{
			case DVBAPPLICATION_CONTROLCODE_AUTOSTART:
				controlcode = SLIM_T("AUTOSTART");
				break;
			case DVBAPPLICATION_CONTROLCODE_PRESENT:
				controlcode = SLIM_T("PRESENT");
				break;
			case DVBAPPLICATION_CONTROLCODE_KILL:
				controlcode = SLIM_T("KILL");
				break;
			case DVBAPPLICATION_CONTROLCODE_DISABLED:
				controlcode = SLIM_T("DISABLED");
				break;
			default:
				controlcode = SLIM_T("ERR");
				break;
			}
			if ((app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol < app->fAppInfo.fDVBInfo.fTransportProtocolsCount)
				&& (app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol >= 0))
			{
				TDVBAppTransportProtocol* p;
				p = slim_handle_lock(app->fAppInfo.fDVBInfo.fTransportProtocols);
				switch(p[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fLoadingStatus)
				{	
				case OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_NOTTRIED:
					loadstatus = SLIM_T("NOTTRIED");
					break;
				case OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_FAILED:
					loadstatus = SLIM_T("FAILED");
					break;
				case OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_SUCCESS:
					loadstatus = SLIM_T("SUCCESS");
					break;
				}
				if (p[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL) {
					baseUrl = TString_Lock(p[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL);
					TString_Unlock(p[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL);
				}
				slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
			}
			if (app->fAppInfo.fDVBInfo.fLocation)
				url = TString_Lock(app->fAppInfo.fDVBInfo.fLocation);
		}
		else
		{
			if (app->fAppInfo.fInfo.fLocation)
				url = TString_Lock(app->fAppInfo.fInfo.fLocation);
		}
		SLIM_DP(("AppID: %20s, Pix: 0x%08x, Parentpix: 0x%08x, BW: 0x%08x, type: %14s, state: %12s, code: %9s, location: %s%s, loadstatus: %s\n",s,visit.fIndex, app->fParentApp, app->fBrowserWindow, type, state, controlcode, baseUrl, url, loadstatus));
		TString_Unlock(app->fApplicationID);
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
			if (app->fAppInfo.fDVBInfo.fLocation)
				TString_Unlock(app->fAppInfo.fDVBInfo.fLocation);
		}
		else
		{
			if (app->fAppInfo.fInfo.fLocation)
				TString_Unlock(app->fAppInfo.fInfo.fLocation);
		}
		app = TSpecList_VisitNext(apps, &visit);
	}

	TSpecList_EndVisit(apps, &visit);

failure:	
	slim_handle_unlock(self);

}
#endif

TDOMObj
TOIPFApplicationManager_IsApplicationMapped(TOIPFAppMgr appmgr, TScriptEngineClass *in_engine_class,
									   TBrowserPane* in_bp, slim_char* in_appid)
{
	TMappedApp* mapped;
	TDOMObj ret = slim_nil;
	TListVisit visit;
	slim_pix		pix = slim_nil;
    TSpecList		*mappedapps = slim_nil;
	slim_bool found = slim_false;
	
/*	SLIM_DP(("TDOMObj_isApplicationMapped: BP: %x", in_bp));*/
	pix = TOIPFApplicationManager_FindAppByAPPID(appmgr,in_appid);
	mappedapps = &(in_bp->fMappedApps);
	if (!TSpecList_BeginVisit(mappedapps, slim_pix_nil, &visit))
		goto failure;
	
	mapped = TSpecList_VisitFirst(mappedapps, &visit);
	while (mapped != slim_nil) {
		if (mapped->appPix == pix)
		{
			ret = mapped->appObj;
			found = slim_true;
			break;
		}
		mapped = TSpecList_VisitNext(mappedapps, &visit);
	}
	
	TSpecList_EndVisit(mappedapps, &visit);

	return ret;
failure:	

	return slim_nil;
}

void
TOIPFApplicationManager_SetApplicationUnmapped(TOIPFAppMgr appmgr, TDOMObj in_obj, TBrowserPane* in_bp)
{
	TMappedApp* mapped;
	TListVisit visit;
    TSpecList		*mappedapps = slim_nil;
	slim_pix		fToBeRemoved = slim_nil;
	slim_bool found = slim_false;
	
/*	SLIM_DP(("TDOMObj_setApplicationUnmapped: BP: %x", in_bp));*/
	if (TSpecList_IsEmpty(&in_bp->fMappedApps))
		return;

	mappedapps = &(in_bp->fMappedApps);
	if (!TSpecList_BeginVisit(mappedapps, slim_pix_nil, &visit))
		goto failure;
	
	mapped = TSpecList_VisitFirst(mappedapps, &visit);
	while (mapped != slim_nil) {
		if (mapped->appObj == in_obj)
		{
			fToBeRemoved = visit.fIndex;
			found = slim_true;
			break;
		}
		mapped = TSpecList_VisitNext(mappedapps, &visit);
	}
	
	TSpecList_EndVisit(mappedapps, &visit);
	if (found)
	{
		TSpecList_Remove(mappedapps,fToBeRemoved);
	}
	
failure:	
	
	return;

}

slim_bool
TOIPFApplicationManager_SetApplicationMapped(TOIPFAppMgr appmgr, TDOMObj in_obj, TBrowserPane* in_bp, slim_pix in_apppix)
{
	TMappedApp mapped;
	
/*	SLIM_DP(("TDOMObj_setApplicationMapped: BP: %x", in_bp));*/
	mapped.appObj = in_obj;
	mapped.appPix = in_apppix;
	if (TSpecList_Append(&in_bp->fMappedApps,&mapped) == slim_nil)
		return slim_false;

	return slim_true;
}

void
TBrowserWindow_CallAppHandlers(TBrowserWindow* in_bw, slim_pix in_apppix, slim_char* in_handlerName)
{
	TBrowserPane *doc_pane;
	TMappedApp* mapped;
	TListVisit visit;
    TSpecList		*mappedapps = slim_nil;
	slim_bool found = slim_false;
	doc_pane = in_bw->fRootPane;
/* TODO: the algorithm could go deeper into children and sibling panes */

	mappedapps = &(doc_pane->fMappedApps);
	if (!TSpecList_BeginVisit(mappedapps, slim_pix_nil, &visit))
		return;
	
	mapped = TSpecList_VisitFirst(mappedapps, &visit);
	while (mapped != slim_nil) {
		if (mapped->appPix == in_apppix)
		{
			TDOMBind_CallHandler(doc_pane,mapped->appObj,in_handlerName);
			found = slim_true;
			break;
		}
		mapped = TSpecList_VisitNext(mappedapps, &visit);
	}
	
	TSpecList_EndVisit(mappedapps, &visit);
}


#ifdef SLIM_CONFIG_USE_HBBTV_AIT_SIMULATOR
slim_bool
OIPFAIT_GetAppID(TOIPFAppMgr self, slim_char in_index, slim_char **out_appID)
{
	TOIPFApp *app;
	iTOIPFAppMgr *iself = slim_nil;
    TSpecList *apps = slim_nil;
	slim_pix pix;
	slim_char *appID;

	iself = slim_handle_lock(self);
	apps = &(iself->fApps);

	pix = TSpecList_Nth(apps, in_index);
	if (slim_pix_nil == pix) {
		slim_handle_unlock(self);
		return slim_false;
	}
	app = (TOIPFApp*)TSpecList_LockItem(apps, pix);
	if (slim_nil == app) {
		slim_handle_unlock(self);
		return slim_false;
	}
	appID = TString_Lock(app->fApplicationID);
	TString_Unlock(app->fApplicationID);
	TSpecList_UnlockItem(apps, pix);
	slim_handle_unlock(self);

	*out_appID = (slim_char*)slim_memory_zeroalloc(slim_strlen(appID) + 1);
	if (slim_nil != *out_appID) {
		slim_strcpy(*out_appID, appID);
	return slim_true;
	}
	return slim_false;
}

void
OIPFAIT_FreeAppID(slim_char * in_appID)
{
	if (slim_nil != in_appID) {
		slim_memory_free(in_appID);
	}
}

slim_bool
OIPFAIT_CreateApp(TOIPFAppMgr self, slim_char* in_parentID, slim_char* in_uri)
{
	slim_bool result;
	TString appID;
	TString str;

	str = String_NewCS(in_parentID);
	result = TOIPFAppMgr_CreateApp(self, in_uri, slim_true, str, slim_pix_nil, OIPFAPPLICATIONTYPE_USER, &appID, slim_nil, slim_nil, slim_nil);
	TString_Delete(str);
	if (result && appID)
	{
		return slim_true;
	}
	return slim_false;
}

slim_bool
OIPFAIT_DestroyApp(TOIPFAppMgr self, slim_char *in_appID)
{
	TString appID;
	slim_int result;
	
	appID = String_NewCS(in_appID);
	result = TOIPFApplication_Destroy(self, slim_nil, slim_nil, appID, slim_nil);
	TString_Delete(appID);
	if (SLIM_E_OK == result) {
		return slim_true;
	}
	return slim_false;
}

slim_bool
OIPFAIT_ShowApp(TOIPFAppMgr self, slim_char *in_appID)
{
	TString appID;
	slim_int result;
	
	appID = String_NewCS(in_appID);
	result = TOIPFApplication_Show(self, slim_nil, slim_nil, appID);
	TString_Delete(appID);
	if (SLIM_E_OK == result) {
		return slim_true;
	}
	return slim_false;
}

slim_bool
OIPFAIT_HideApp(TOIPFAppMgr self, slim_char *in_appID)
{
	TString appID;
	slim_int result;
	
	appID = String_NewCS(in_appID);
	result = TOIPFApplication_Hide(self, slim_nil, slim_nil, appID);
	TString_Delete(appID);
	if (SLIM_E_OK == result) {
		return slim_true;
	}
	return slim_false;
}


#endif /*SLIM_CONFIG_USE_HBBTV_AIT_SIMULATOR*/

void
#ifndef STB_PATCHES_228
OIPFApplicationManager_SetAppLoadStatus(TOIPFAppMgr self, TBrowserWindow* in_bw, slim_bool in_success)
#else
OIPFApplicationManager_SetAppLoadStatus(TOIPFAppMgr self, TBrowserWindow* in_bw, slim_bool in_success, slim_bool in_servererror)
#endif /* STB_PATCHES_228 */
{
	slim_pix apppix;

	if (!self)
		return;
	if (!in_bw)
		return;

	apppix = in_bw->fOipfApp;
	if (apppix)
	{
		TOIPFApp *app;
		iTOIPFAppMgr *iself = slim_nil;
		TSpecList *apps = slim_nil;
		
		iself = slim_handle_lock(self);
		apps = &(iself->fApps);
		app = (TOIPFApp*)TSpecList_LockItem(apps, apppix);
		SLIM_DP(("Load status: BW: %x, success: %d", in_bw, in_success));
		if ((app->fType == OIPFAPPLICATIONTYPE_DVBAIT) || (app->fType == OIPFAPPLICATIONTYPE_WEBAIT))
		{
			if ((in_success))
			{
				TDVBAppTransportProtocol* transports;
				transports = (TDVBAppTransportProtocol*)slim_handle_lock(app->fAppInfo.fDVBInfo.fTransportProtocols);
				if ((app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol <= app->fAppInfo.fDVBInfo.fTransportProtocolsCount) 
					&& (app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol >= 0))
				{
					transports[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fLoadingStatus = OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_SUCCESS;
				}
				slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
				app->fState = OIPFAPPLICATIONSTATE_RUNNING;
			}
			else
			{
				TDVBAppTransportProtocol* transports;
				TString url;
				slim_bool result;
				TStringFormatCookie cookie;
				slim_bool setlocret = slim_false;
				slim_char* s = slim_nil;
				slim_int failedtransport;
				transports = (TDVBAppTransportProtocol*)slim_handle_lock(app->fAppInfo.fDVBInfo.fTransportProtocols);
				failedtransport = transports[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fProtocolID;
				if ((app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol <= app->fAppInfo.fDVBInfo.fTransportProtocolsCount) 
					&& (app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol >= 0))
				{
					transports[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fLoadingStatus = OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_FAILED;
				}
				if (app->fAppInfo.fDVBInfo.fTransportProtocolsCount <= app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol+1)
				{
					if (failedtransport == DVBAPPLICATION_PROTOCOL_HTTP)
#ifndef STB_PATCHES_228
						app->fState = OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND;
#else
					{
						if(in_servererror == slim_true){
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
							OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_SERVERERROR_INVISIBLE, slim_nil);
#else
							OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_SERVERERROR, slim_nil);
#endif
							app->fState = OIPFAPPLICATIONSTATE_LOADERROR;
						}
						else{
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
							OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND_INVISIBLE, slim_nil);
#else
							OIPFAppMgr_notifyApplicationPeer(iself->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND, slim_nil);
#endif
							app->fState = OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND;
						}
					}
#endif /* STB_PATCHES_228 */
					else
						app->fState = OIPFAPPLICATIONSTATE_LOADERROR;
					app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol = -1;
					iself->fDirty = slim_true;
				}
				else
				{
					slim_int ix = app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol+1;
					slim_bool nextfound = slim_false;
					slim_bool isbroadbandoperational = OIPFAppMgr_isBroadbandOperationalPeerWrapper(iself->fUserdata);
					while(ix<app->fAppInfo.fDVBInfo.fTransportProtocolsCount)
					{
						if ((transports[ix].fProtocolID == DVBAPPLICATION_PROTOCOL_HTTP) && (isbroadbandoperational))
						{
							nextfound = slim_true;
							break;
						}
						else if (transports[ix].fProtocolID == DVBAPPLICATION_PROTOCOL_DSMCC)
						{
							nextfound = slim_true;
							break;
						}
						else
						{
							break; /* Something is wrong, but we should not overflow the array */
						}
						ix++;
					}
					if (nextfound)
						app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol = ix;
					else
					{
						app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol = -1;
						if (failedtransport == DVBAPPLICATION_PROTOCOL_HTTP)
						/*NOTIFY: application not loaded due to lack of connectivity */
						{
							app->fState = OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND;
							iself->fDirty = slim_true;
						}
					}
				}
				if (app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol != -1)
				{
					url = String_NewTS(transports[app->fAppInfo.fDVBInfo.fCurrentLoadingProtocol].fBaseURL);
					if (!url) {
						/*TString_Delete(url);*/
						app->fState = OIPFAPPLICATIONSTATE_LOADERROR;
						iself->fDirty = slim_true;
						goto out;
					}
					TString_StartFormat(url, &cookie);
					result = TString_FormatTS(url, &cookie, app->fAppInfo.fDVBInfo.fLocation);
					if (!result) {
						TString_EndFormat(url, &cookie);
						TString_Delete(url);
						slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
						app->fState = OIPFAPPLICATIONSTATE_LOADERROR;
						iself->fDirty = slim_true;
						goto out;
					}
					TString_EndFormat(url, &cookie);

					s = TString_Lock(url);
					setlocret = OIPFAppMgr_onSetLocation(self, iself->fUserdata, app->fPanel,s);
					SLIM_DP(("OIPFAppMgr_onSetLocation: %s", s));
					TString_Unlock(url);
					TString_Delete(url);
					if (setlocret)
						app->fState = OIPFAPPLICATIONSTATE_LOADING;
					else
					{
						app->fState = OIPFAPPLICATIONSTATE_LOADERROR;
						iself->fDirty = slim_true;
					}
				}
				slim_handle_unlock(app->fAppInfo.fDVBInfo.fTransportProtocols);
			}
		}
		else
		{
			if (in_success)
			{
			      
				/* The app might me already in destroying phase */
				if (app->fState != OIPFAPPLICATIONSTATE_LOADERROR /* Ugh! Core comes here before progress is called again */
				&&  app->fState != OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND
				&&  APP_STATE_ACCEPT_LOAD(app->fState) )
					app->fState = OIPFAPPLICATIONSTATE_RUNNING;
			}
			else
			{
#ifdef STB_PATCHES_228				
				if(in_servererror != slim_true)
#endif				
				{
					app->fState = OIPFAPPLICATIONSTATE_LOADERROR;
					iself->fDirty = slim_true;
				}
			}
		}
out:	
		TSpecList_UnlockItem(apps, apppix);
		slim_handle_unlock(self);

#ifdef SLIM_CONFIG_DEBUG
/*		SLIM_DP(("OIPFApplicationManager_SetAppLoadStatus"));*/
		OIPFApplicationManager_Dump(self);
#endif
	}
}

slim_word
OIPFApplicationManager_SetAppCurrentKeySet(TOIPFAppMgr self, slim_char* in_appID, slim_int in_keyset)
{
	slim_pix apppix;
	TOIPFApp *app;
	iTOIPFAppMgr *iself = slim_nil;
	TSpecList *apps = slim_nil;
	apppix = TOIPFApplicationManager_FindAppByAPPID(self,in_appID);
	if (slim_nil != apppix)
	{
		iself = slim_handle_lock(self);
		apps = &(iself->fApps);
		app = (TOIPFApp*)TSpecList_LockItem(apps, apppix);
		app->fCurrentKeySet = in_keyset;
		TSpecList_UnlockItem(apps, apppix);
		slim_handle_unlock(self);
	}
	return OIPFApplicationManager_UpdateGlobalCurrentKeySet(self);
}

slim_word
OIPFApplicationManager_UpdateGlobalCurrentKeySet(TOIPFAppMgr self)
{
	TOIPFApp*		app;
	iTOIPFAppMgr	*iself = slim_nil;
	TListVisit visit;
    TSpecList		*apps = slim_nil;
	slim_int globalkeyset = 0;
	slim_int prevglobalkeyset;
	
	iself = slim_handle_lock(self);
	apps = &(iself->fApps);
	prevglobalkeyset = iself->fGlobalCurrentKeySet;
	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
		return prevglobalkeyset;
	
	app = TSpecList_VisitFirst(apps, &visit);
	while (app != slim_nil) {
		globalkeyset |= app->fCurrentKeySet;
		app = TSpecList_VisitNext(apps, &visit);
	}
	
	TSpecList_EndVisit(apps, &visit);
	globalkeyset &= iself->fPlatformKeySet;
	iself->fGlobalCurrentKeySet = globalkeyset;
#ifndef STB_PATCHES_SYNC_KEYSET
	if (prevglobalkeyset != globalkeyset)
#endif
		OIPFAppMgr_setKeySetPeer(iself->fUserdata, iself->fGlobalCurrentKeySet);
	slim_handle_unlock(self);
	
	return globalkeyset;
}

slim_int
OIPFApplicationManager_GetKeySetForKey(slim_int in_key)
{
	slim_word keyset = 0;
	switch(in_key)
	{
	case CEA_VK_RED:
		keyset = OIPF_KEYSET_RED;
		break;
	case CEA_VK_GREEN:
		keyset = OIPF_KEYSET_GREEN;
		break;
	case CEA_VK_YELLOW:
		keyset = OIPF_KEYSET_YELLOW;
		break;
	case CEA_VK_BLUE:
		keyset = OIPF_KEYSET_BLUE;
		break;
	case CEA_VK_UP:
	case CEA_VK_DOWN:
	case CEA_VK_LEFT:
	case CEA_VK_RIGHT:
	case CEA_VK_ENTER:
	case CEA_VK_BACK:
		keyset = OIPF_KEYSET_NAVIGATION;
		break;
	case CEA_VK_PLAY:
	case CEA_VK_PAUSE:
	case CEA_VK_STOP:
	case CEA_VK_NEXT:
	case CEA_VK_PREV:
	case CEA_VK_FAST_FWD:
	case CEA_VK_REWIND:
	case CEA_VK_PLAY_PAUSE:
		keyset = OIPF_KEYSET_VCR;
		break;
	case CEA_VK_PAGE_UP:
	case CEA_VK_PAGE_DOWN:
		keyset = OIPF_KEYSET_SCROLL;
		break;
	case CEA_VK_INFO:
		keyset = OIPF_KEYSET_INFO;
		break;
	}
	if (keyset == 0)
	{
		if ((in_key >= CEA_VK_0) && (in_key <= CEA_VK_9))
			keyset = OIPF_KEYSET_NUMERIC;
		else if ((in_key >= CEA_VK_A) && (in_key <= CEA_VK_Z))
			keyset = OIPF_KEYSET_ALPHA;
		else
			keyset = OIPF_KEYSET_OTHER;
	}
	return keyset;
}

#ifdef STB_HBBTV_TELETEXT
static slim_pix 
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
OIPFAppMgr_FindTeletextApplication(TOIPFAppMgr in_appMgr, slim_int * out_type)
#else
OIPFAppMgr_FindTeletextApplication(TOIPFAppMgr in_appMgr)
#endif
{
	TOIPFApp* app;
	iTOIPFAppMgr *iAppMgr = slim_nil;
	TListVisit visit;
	TSpecList *appList = slim_nil;
	slim_pix teleTextApp_pix = slim_pix_nil;
	
	iAppMgr = slim_handle_lock(in_appMgr);
	appList = &(iAppMgr->fApps);
	if (!TSpecList_BeginVisit(appList, slim_pix_nil, &visit))
	{
		slim_handle_unlock(in_appMgr);
		return slim_nil;
	}
	
	app = TSpecList_VisitFirst(appList, &visit);
	while (app != slim_nil)
	{
		if (app->fAppInfo.fDVBInfo.fUsageType == OIPFAPPLICATION_USAGE_TYPE_TELETEXT) {
			teleTextApp_pix = visit.fIndex;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
			if(out_type)
				*out_type=app->fType;
#endif
			break;
		}
		app = TSpecList_VisitNext(appList, &visit);
	}
	
	TSpecList_EndVisit(appList, &visit);
	slim_handle_unlock(in_appMgr);
	return teleTextApp_pix;
}

slim_int
TOIPFAppMgr_StartTeletext(TOIPFAppMgr in_appMgr) 
{
	slim_pix app2start_pix = slim_pix_nil;
	slim_int result = SLIM_E_OK;
	slim_int type;
	
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	app2start_pix = OIPFAppMgr_FindTeletextApplication(in_appMgr,&type);
#else
	app2start_pix = OIPFAppMgr_FindTeletextApplication(in_appMgr);
#endif
	if (app2start_pix) {
		result = OIPFAppMgr_LoadApp(in_appMgr, app2start_pix, slim_nil);
	} else {
		result = SLIM_E_GENERIC;
	}
	
	if (SLIM_E_OK != result) {
		iTOIPFAppMgr *iAppMgr = slim_nil;
		iAppMgr = slim_handle_lock(in_appMgr);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		if(type==OIPFAPPLICATIONTYPE_USER)
#endif
		OIPFAppMgr_notifyApplicationPeer(iAppMgr->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND, slim_nil);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		else
			OIPFAppMgr_notifyApplicationPeer(iAppMgr->fUserdata, OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND_INVISIBLE, slim_nil);
#endif
		slim_handle_unlock(in_appMgr);
	}
	return result;
}

slim_int
TOIPFAppMgr_StopTeletext(TOIPFAppMgr in_appMgr)
{
	slim_pix app2stop_pix = slim_pix_nil;
	slim_int result = SLIM_E_OK;
	
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	app2stop_pix = OIPFAppMgr_FindTeletextApplication(in_appMgr,slim_nil);
#else
	app2stop_pix = OIPFAppMgr_FindTeletextApplication(in_appMgr);
#endif
	if (app2stop_pix) {
		OIPFApplication_HideAppByPix(in_appMgr, app2stop_pix);
	} else {
		result = SLIM_E_GENERIC;
	}
	return result;
}
#endif /* STB_HBBTV_TELETEXT */

#endif /*SLIM_CONFIG_USE_HBBTV*/
