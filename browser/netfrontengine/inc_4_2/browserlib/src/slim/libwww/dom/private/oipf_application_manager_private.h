#ifndef OIPF_APPLICATION_MANAGER_PRIVATE_H
#define OIPF_APPLICATION_MANAGER_PRIVATE_H

#include <slim/libwww.h>
#include <slim/slim.h>
#include <slim/hbbtv/oipf_application_manager.h>
#include "../slim_dom_ext_framework.h"

/*The default set of key events available to broadcast-related applications 
shall be none. The default set of key events available to broadcast-independent 
applications shall be as specified in the OIPF DAE specification [1].  - HbbTV spec*/
#define HBBTV_KEYSET_DEFAULT_BROADCAST_RELATED (0x00000000)
#define HBBTV_KEYSET_DEFAULT_BROADCAST_INDEPENDENT (0x000007FF)
#define HBBTV_KEYSET_NONE	(0x00000000)

/*No application id specified for given application*/
#define NO_APP_ID (SLIM_T("apid: 0000"))

typedef struct TMappedApp_
{
	TDOMObj		appObj;
	slim_pix	appPix;
} TMappedApp;

struct iTOIPFAppMgr_
{
	slim_bool	fDirty;
	slim_opaque	fUserdata;
	TSpecList	fApps;
	slim_int	fAppCounter;
	TDOMExt_ObjectHolder fHolder;
	slim_int	fGlobalCurrentKeySet;
	slim_int	fPlatformKeySet;
/* Preferences */
	slim_int	fMaxNumberOfApps;
	slim_bool	fOpenWindowOpensInTheCurrentApp;
	slim_int	fDestroyWatchdog;
/* The associated browser */
	TBrowser*	fBrowser;
};

typedef enum OIPFApplicationState_
{
	OIPFAPPLICATIONSTATE_PRESENT_FAILEDTOCREATE,
	OIPFAPPLICATIONSTATE_PRESENT,
	OIPFAPPLICATIONSTATE_LOADING,
	OIPFAPPLICATIONSTATE_LOADERROR,
	OIPFAPPLICATIONSTATE_LOADERROR_MISSINGBROADBAND,
	OIPFAPPLICATIONSTATE_RUNNING,
#ifdef STB_PATCHES_192
	OIPFAPPLICATIONSTATE_RELOADING, /* The app is running but it's data has changed due to AIT update*/
#endif /*STB_PATCHES_192*/
	OIPFAPPLICATIONSTATE_DESTROYING, /* destroy() called */
	OIPFAPPLICATIONSTATE_REQUESTINGDESTROYEVENT, /* sending event */
	OIPFAPPLICATIONSTATE_DESTROYED, /*event processed */
	OIPFAPPLICATIONSTATE_KILLED /*to be removed from AIT, valid for DVB_AIT and WEB_AIT apps*/
} OIPFApplicationState;

typedef enum OIPFApplicationProtocolLoadingStatus_
{
	OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_NOTTRIED,
	OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_FAILED,
	OIPFAPPLICATIONPROTOCOLLOADINGSTATUS_SUCCESS
#ifndef STB_PATCHES_ST20
	,
#endif	
} OIPFApplicationProtocolLoadingStatus;

typedef struct iTOIPFAppMgr_  iTOIPFAppMgr;

typedef struct TDVBAppTransportProtocol_{
	DVBApplicationProtocol	fProtocolID;
	TString	fBaseURL;
	OIPFApplicationProtocolLoadingStatus fLoadingStatus;
} TDVBAppTransportProtocol;

typedef struct TDVBAppName_ {
	slim_char	fISO639Code[3];
	TString	fName;
} TDVBAppName;

typedef struct TDVBAppInformation_ {
	slim_half	fApplicationID;
	slim_word	fOrganisationID;
	DVBApplicationVisibilityEnum	fVisibility;
	slim_byte	fPriority;
	DVBApplicationControlCode	fControlCode;
	slim_int fTransportProtocolsCount;
	slim_handle fTransportProtocols; /* TDVBAppTransportProtocol* */
	slim_bool	fIsServiceBound;
	TString	fLocation;
	slim_int fBoundariesCount;
	slim_handle fBoundaries; /* TString* */
	slim_int fNamesCount;
	slim_handle fNames; /* TDVBAppName* */
	TString	fIconLocator;
	slim_word	fIconFlags;
	slim_int				fCurrentLoadingProtocol; /* index in fTransportProtocols array */
#ifdef STB_HBBTV_TELETEXT
	OIPFApplicationUsageType fUsageType;
#endif /* STB_HBBTV_TELETEXT */
} TDVBAppInformation;

typedef struct TAppInformation_ {
	TString	fLocation;
} TAppInformation;

typedef union uAppInfo_ {
	TDVBAppInformation	fDVBInfo;
	TAppInformation	fInfo;
} uAppInfo; /* selector is fType below */

struct TOIPFApp_ {
    TOIPFAppMgr				fApplicationManager;
	slim_opaque             fPanel;
	TString					fApplicationID;
	TBrowserWindow*			fBrowserWindow;
	uAppInfo				fAppInfo;
	OIPFApplicationState	fState;
	OIPFApplicationType		fType;
	slim_pix				fParentApp;
	slim_int				fDestroyRequestTickCount;
	slim_bool				fIsBroadcastRelated; /* only valid for DVBAIT+WEBAIT, HbbTv 6.2.2.6 */
	slim_int				fCurrentKeySet;
};
typedef struct TOIPFApp_ TOIPFApp;

/* Ugh! start */

/*slim_bool 
OIPFApplication_onCreateApplication(TOIPFApp * self, slim_char* in_uri, 
									slim_opaque in_ctx, slim_bool in_child,slim_opaque in_obj,
									TOIPFApp* outApp);
*/
slim_bool
OIPFAppMgr_onCreateApplication(TOIPFAppMgr self, slim_pix in_apppix, slim_char* in_uri, 
							   slim_opaque in_ctx, TBrowserWindow** out_bw,
							   slim_opaque* out_panel);									

slim_bool
OIPFAppMgr_onSetLocation(TOIPFAppMgr self, slim_opaque in_ctx, slim_opaque in_panel, slim_char* in_url);									

slim_bool
OIPFAppMgr_onDestroyApplication(TOIPFAppMgr self, slim_pix in_apppix,
								slim_opaque in_ctx, TBrowserWindow* in_bw,
								slim_opaque in_panel);									

slim_word
OIPFApplicationManager_UpdateGlobalCurrentKeySet(TOIPFAppMgr self);

slim_int
OIPFApplicationManager_GetKeySetForKey(slim_int in_key);

slim_word
OIPFApplicationManager_SetAppCurrentKeySet(TOIPFAppMgr self, slim_char* in_appID, slim_int in_keyset);

/*
void
OIPFApplication_onDestroy(TOIPFApp * self, slim_opaque in_ctx, slim_opaque in_obj);	
*/
slim_bool
OIPFApplication_onShow(slim_opaque in_panel, slim_opaque in_ctx);

slim_bool
OIPFApplication_onHide(slim_opaque in_panel, slim_opaque in_ctx);

#ifdef SLIM_CONFIG_USE_HBBTV_AIT_SIMULATOR
slim_bool
OIPFAIT_GetAppID(TOIPFAppMgr self, slim_char in_index, slim_char **out_appID);

void
OIPFAIT_FreeAppID(slim_char * in_appID);

slim_bool
OIPFAIT_CreateApp(TOIPFAppMgr self, slim_char *in_parentID, slim_char* in_uri);

slim_bool
OIPFAIT_DestroyApp(TOIPFAppMgr self, slim_char *in_appID);

slim_bool
OIPFAIT_ShowApp(TOIPFAppMgr self, slim_char *in_appID);

slim_bool
OIPFAIT_HideApp(TOIPFAppMgr self, slim_char *in_appID);


#endif /*SLIM_CONFIG_USE_HBBTV_AIT_SIMULATOR*/		


/* Ugh! end */

TDOMObj TOIPFApplicationManager_IsApplicationMapped(TOIPFAppMgr appmgr, TScriptEngineClass *in_engine_class,
									TBrowserPane* in_bp, slim_char* in_appid);

slim_bool TOIPFApplicationManager_SetApplicationMapped(TOIPFAppMgr appmgr, TDOMObj in_obj, TBrowserPane* in_bp, slim_pix in_apppix);

void TOIPFApplicationManager_SetApplicationUnmapped(TOIPFAppMgr appmgr, TDOMObj in_obj,	TBrowserPane* in_bp);

/*!
Retrieves the internal identifier of the application that is associated with the provided browser pane.

\param self the instance of the internal application manager
\param in_bp the pointer to the browser pane whose associated application identifier is requested

\return the identifier of the application
*/
TString
TOIPFApplicationManager_GetOwnerApplicationID(TOIPFAppMgr self, TBrowserPane* in_bp);

/*!
Retrieves the internal pix of the application with the provided identifier

\param self the instance of the internal application manager
\param in_appid the identifier of the application

\return the pix of the application or slim_pix_nil if application was not found,
		pix refers to the list of applications held by the internal application manager
*/
slim_pix
TOIPFApplicationManager_FindAppByAPPID(TOIPFAppMgr self, slim_char *in_appid);

/*! Ugh!
Retrieves the number of applications that are child applications of the application specified by the given ID.

\param self the instance of the internal application manager
\param in_ctx the global user-specified context object NOT USED AT PRESENT
\param in_instance pointer to the instance of the oipf object, oipfApplicationManager in this case. NOT USED AT PRESENT
\param in_appid the id of the application whose child applications are requested

\return the number of child applications
*/
slim_int TOIPFApplicationManager_GetNumChildApplicationsForAppIDPeer(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_appid);

/*! Ugh!
Retrieves the unique ID for a download specified by in_index and in_queryid, information is to be copied into the out_download structure. 
OIPFString properties need to be instantiated by \ref OIPF_AllocateString. in_index ranges from zero to the value previously returned by 
\ref OIPFDownloadCollection_GetNumDownloadsForQueryIDPeer minus 1. This function exists due to the fact the result of getDownloads() can be
a DownloadCollection according to [OIPF]. In subsequent operations, a Download object as defined in [OIPF] is referenced by its downloadId.


\param self the instance of the internal application manager
\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_appid the id of the application whose child applications are requested
\param in_index the index of the application, in the range from 0 to what was returned from \ref OIPFApplicationCollection_GetNumChildApplicationsForAppIDPeer minus 1
\param out_downloadid identifier of the application that is retrieved, needs to be allocated by \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occurs
*/
slim_int TOIPFApplicationManager_GetChildApplicationForAppIDByIndexPeer(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  slim_char *in_appid, slim_int in_index, OIPFString* out_applicationid);

slim_int TOIPFApplication_CreateApp(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid, slim_char* in_url, slim_bool in_createChild, TString* out_applicationid);

slim_int TOIPFApplication_Destroy(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid, TBrowserPane* in_srcpane);

slim_int TOIPFApplication_Show(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid);

slim_int TOIPFApplication_Hide(TOIPFAppMgr self, TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  TString in_appid);

slim_handle TDOMObj_getApplicationManagerAndBrowserPane(TDOMObj in_obj, TScriptEngine in_engine,
														TScriptEngineClass *in_engine_class,
														  TBrowserPane** out_bp);

void TBrowserWindow_CallAppHandlers(TBrowserWindow* in_bw, slim_pix in_apppix, slim_char* in_handlerName);

#ifndef STB_PATCHES_228
void OIPFApplicationManager_SetAppLoadStatus(TOIPFAppMgr self, TBrowserWindow* in_bw, slim_bool in_success);
#else
void OIPFApplicationManager_SetAppLoadStatus(TOIPFAppMgr self, TBrowserWindow* in_bw, slim_bool in_success, slim_bool in_servererror);
#endif /* STB_PATCHES_228 */

slim_bool TOIPFApplicationManager_CheckSetLocation(TOIPFAppMgr self, TBrowserPane* in_pane, TURLString in_url);

slim_bool TOIPFApplicationManager_CheckRequestInclusion(TOIPFAppMgr self, TBrowserPane* in_pane, TURLString in_url);

slim_bool TOIPFApplicationManager_CheckIfAppAfterDestroy(TOIPFAppMgr self, TBrowserPane* in_pane);

#ifdef SLIM_CONFIG_USE_AITX
/*!
\brief <h2>Updates AI table received from MPEG stream</h2>

  This function notifies Application Manager about updates of the AI table.
  The whole table - i.e. including information about all applications - is input to this function.
  The only difference between this function and TOIPFAppMgr_OnAITUpdate is that it doesn't kill
  any not signalled AIT applications.

	\param self Application Manager instance
	\param in_ai pointer to AI table
	\param in_count number of entries in AI table
	
	  \return SLIM_E_OK, if processing was successful, SLIM_E_GENERIC on error (e.g. a memory error)
*/

slim_int
TOIPFAppMgr_OnAITSafeUpdate(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_int in_count);


/*!
\brief <h2>Parses and updates AI table received from MPEG stream</h2>

  This function parses xml aitx and calls TOIPFAppMgr_OnAITUpdate
  
	\param self Application Manager instance
	\param in_ai pointer to AI table
	\param in_count number of entries in AI table
	
*/
void
TOIPFAppMgr_OnAITApply(TOIPFAppMgr self, TDVBApplicationInformation** in_ai, TStreamContent in_content, slim_int in_count);

#endif /* SLIM_CONFIG_USE_AITX */

#endif

