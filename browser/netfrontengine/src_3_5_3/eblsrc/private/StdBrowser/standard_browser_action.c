/*
	standard_browser_action.c
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <apps/browser/private.h>
#include <wave/apps/browser/stdbrwsr.h>

enum {
	/* [Page Tasks] */
	BROWSER_MENU_ACTION_SET_TO_HOMEPAGE = 0,
	BROWSER_MENU_ACTION_PAGE_MEMO,
	BROWSER_MENU_ACTION_SAVE_AS_PAGEMEMO,
	BROWSER_MENU_ACTION_SAVE_AS_LINK,
	BROWSER_MENU_ACTION_TRANSLATE,
	BROWSER_MENU_ACTION_NEXT_FRAME,
	BROWSER_MENU_ACTION_LINE_CONNECT,
	BROWSER_MENU_ACTION_EXIT,

	/* [View] */
	BROWSER_MENU_ACTION_RENDERING,
	BROWSER_MENU_ACTION_TEXT_SIZE,
	BROWSER_MENU_ACTION_VIEW_MAG,
	BROWSER_MENU_ACTION_CHARCODE,
	BROWSER_MENU_ACTION_VIEW_DETAIL,
	BROWSER_MENU_ACTION_PAGE_INFO,
	BROWSER_MENU_ACTION_SERVER_CERT,

	/* [Tab Tasks] */
	BROWSER_MENU_ACTION_OPEN_NEW_TAB,
	BROWSER_MENU_ACTION_OPEN_TO_NEW_TAB,
	BROWSER_MENU_ACTION_RIGHT_TAB,
	BROWSER_MENU_ACTION_LEFT_TAB,
	BROWSER_MENU_ACTION_CLOSE_TAB,
	BROWSER_MENU_ACTION_CLOSE_OTHER_TAB,

	/* [Settings] */
	BROWSER_MENU_ACTION_STARTUP,
	BROWSER_MENU_ACTION_SECURITY,
	BROWSER_MENU_ACTION_COOKIE,
	BROWSER_MENU_ACTION_DELETE_COOKIE,
	BROWSER_MENU_ACTION_CACHE,
	BROWSER_MENU_ACTION_PROXY,
	BROWSER_MENU_ACTION_AUTO_CONNECTION,
	BROWSER_MENU_ACTION_BROWSER_INFO
#ifdef SDK_CONFIG_USE_STRING_TEST
	,
	BROWSER_MENU_ACTION_STRING_TEST
#endif /* SDK_CONFIG_USE_STRING_TEST */
};
/* Tab Index For Adjust Dialog Height */
/* Item of tab [Page Tasks] */
enum {
	BROWSER_MENU_ITEM_PAGETASKS_SET_TO_HOMEPAGE = 0,
	BROWSER_MENU_ITEM_NAVIGATION_PAGE_MEMO,
	BROWSER_MENU_ITEM_PAGETASKS_SAVE_AS_PAGEMEMO,
	BROWSER_MENU_ITEM_SAVE_AS_LINK,
	BROWSER_MENU_ITEM_PAGETASKS_TRANSLATE,
	BROWSER_MENU_ITEM_PAGETASKS_NEXT_FRAME,
	BROWSER_MENU_ITEM_PAGETASKS_LINE_CONNECT,
	BROWSER_MENU_ITEM_NAVIGATION_EXIT
};

/* Item of tab [View] */
enum {
	BROWSER_MENU_ITEM_VIEW_RENDERING = 0,
	BROWSER_MENU_ITEM_VIEW_TEXT_SIZE,
	BROWSER_MENU_ITEM_VIEW_VIEW_MAG,
	BROWSER_MENU_ITEM_VIEW_CHARCODE,
	BROWSER_MENU_ITEM_VIEW_VIEW_DETAIL,
	BROWSER_MENU_ITEM_VIEW_PAGE_INFO,
	BROWSER_MENU_ITEM_VIEW_SERVER_CERT
};

/* Item of tab [Settings] */
enum {
	BROWSER_MENU_ITEM_SETTINGS_STARTUP = 0,
	BROWSER_MENU_ITEM_SETTINGS_SECURITY,
	BROWSER_MENU_ITEM_SETTINGS_COOKIE,
	BROWSER_MENU_ITEM_SETTINGS_DELETE_COOKIE,
	BROWSER_MENU_ITEM_SETTINGS_CACHE,
	BROWSER_MENU_ITEM_SETTINGS_PROXY,
	BROWSER_MENU_ITEM_SETTINGS_WEB_DATA_MANAGER,
	BROWSER_MENU_ITEM_SETTINGS_AUTO_CONNECTION,
	BROWSER_MENU_ITEM_SETTINGS_INITIALIZE,
	BROWSER_MENU_ITEM_SETTINGS_BROWSER_INFO
};

#define BROWSER_MENU_POPUP_SUBMENU_TEXTMARGIN_LEFT 4
#define ADJUST_LIST_INDEX 1000; /* Distinguish for List Index and window id */

SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserFontSizeItem[] = {
	{IDS_BR_I_FONTSIZE_LARGEST,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_FONTSIZE, (slim_opaque)APP_BROWSER_LARGEST_FONTSIZE,  DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_FONTSIZE_LARGE,    APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_FONTSIZE, (slim_opaque)APP_BROWSER_LARGE_FONTSIZE,    DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_FONTSIZE_MIDDLE,   APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_FONTSIZE, (slim_opaque)APP_BROWSER_MIDDLE_FONTSIZE,   DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_FONTSIZE_SMALL,    APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_FONTSIZE, (slim_opaque)APP_BROWSER_SMALL_FONTSIZE,    DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_FONTSIZE_SMALLEST, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_FONTSIZE, (slim_opaque)APP_BROWSER_SMALLEST_FONTSIZE, DECOPREFDIALOG_PARAM_NOT_USED}
};

/* rendering */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserViewChoiceRenderingItem[] = {
	{IDS_BR_I_LAYOUTMODE_NORMAL,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_LAYOUT, (slim_opaque)APP_BROWSER_NORMAL_LAYOUT,   DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_LAYOUTMODE_JUSTFIT, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_LAYOUT, (slim_opaque)APP_BROWSER_JUSTFIT_LAYOUT,  DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_LAYOUTMODE_SMARTFIT, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_LAYOUT, (slim_opaque)APP_BROWSER_SMARTFIT_LAYOUT, DECOPREFDIALOG_PARAM_NOT_USED}
};

SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserCookieItem[] = {
	{IDS_BR_I_COOKIE_ACCEPT, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_COOKIE_MODE, (slim_opaque)SLIM_HTTP_COOKIE_ALWAYS_SET,        DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_COOKIE_REFUSE,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_COOKIE_MODE, (slim_opaque)SLIM_HTTP_COOKIE_NEVER_SET,         DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_COOKIE_NOTIFY,   APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_COOKIE_MODE, (slim_opaque)SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET, DECOPREFDIALOG_PARAM_NOT_USED}
};

/* zoom */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserZoomItem[] = {
	{IDS_BR_I_ZOOM_200, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_ZOOM, (slim_opaque)200, DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_ZOOM_150, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_ZOOM, (slim_opaque)150, DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_ZOOM_125, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_ZOOM, (slim_opaque)125, DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_ZOOM_100, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_ZOOM, (slim_opaque)100, DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_ZOOM_75,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_ZOOM, (slim_opaque)75,  DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_ZOOM_50,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_ZOOM, (slim_opaque)50,  DECOPREFDIALOG_PARAM_NOT_USED}
};

/* startup */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserStartupItem[] = {
	{IDS_BR_I_STARTUP_HOMEPAGE,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_SET_STARTPAGE, (slim_opaque)APP_BROWSER_PREF_VIEW_HOME,   DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_STARTUP_LASTPAGE,  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_SET_STARTPAGE, (slim_opaque)APP_BROWSER_PREF_VIEW_LAST1,   DECOPREFDIALOG_PARAM_NOT_USED}
};

/* cache */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserCacheItem[] = {
	{IDC_USE_CACHE,       APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_CACHE_MODE, (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL}
};

/* security */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserSecurityItem[] = {
	{IDC_MOVE_SECURE_ZONES, STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_NOTIFY_SECURE_ZONE, (slim_opaque)slim_false,             DECOPREFDIALOG_PARAM_BOOL},
	{IDC_USE_SSL20,         APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_SSL_VERSION,     (slim_opaque)SLIM_SSL_FLAG_CONN_V2,  DECOPREFDIALOG_PARAM_FLAG},
	{IDC_USE_SSL30,         APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_SSL_VERSION,     (slim_opaque)SLIM_SSL_FLAG_CONN_V3,  DECOPREFDIALOG_PARAM_FLAG},
	{IDC_USE_TLS10,         APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_SSL_VERSION,     (slim_opaque)SLIM_SSL_FLAG_CONN_TLS, DECOPREFDIALOG_PARAM_FLAG}
};

/* proxy */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cBrowserProxyItem[] = {
	{IDC_USE_PROXY,                  APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_PROXY_USE,       (slim_opaque)slim_false, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_USE_PROXY_HTTP1,            APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_PROXY_HTTP11,    (slim_opaque)slim_false, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_PROXY_SERVER,               APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_PROXY_HOST,      (slim_opaque)SLIM_T(""), 256},
	{IDC_PROXY_HTTP_PORT,            APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_PROXY_PORT,      (slim_opaque)SLIM_T(""), 5},
	{IDC_PROXY_SSL_PORT,             APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_PROXY_HTTPSPORT, (slim_opaque)SLIM_T(""), 5},
	{IDC_PROXY_DOMAIN_WITHOUT_PROXY, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_PROXY_NOPROXY,   (slim_opaque)SLIM_T(""), 256}
};
static SLIM_ROM slim_int cProxyDialogItemsForEnableOrDisable[] = {
	IDC_USE_PROXY_HTTP1,
	IDC_PROXY_SERVER,
	IDC_PROXY_HTTP_PORT,
	IDC_PROXY_SSL_PORT,
	IDC_SERVER_LABEL,
	IDC_HTTP_PORT_LABEL,
	IDC_SSL_PORT_LABEL,
	IDC_DOMAIN_LABEL,
	IDC_PROXY_DOMAIN_WITHOUT_PROXY
};

/* detail setting */
SLIM_PRIVATE  SLIM_ROM	TDecoPrefDialogItem cBrowserSettingItem[] = {
	{IDC_VIEW_IMAGE,       APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_IMAGE,      (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_TABLE,       APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_TABLE,      (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_CSS,         APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_CSS,        (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_KINSOKU,     APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_KINSOKU,    (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_ANIMATION,   APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_ANIMATION,  (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_JAVASCRIPT,  APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_JAVASCRIPT, (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_WORDWRAP,    APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_VIEW_WORDWRAP,   (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_RAPIDRENDER, APP_BROWSER_REPOSITORY_COLLECTION,       APP_BROWSER_PREF_BROWSING_MODE,   (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL},
	{IDC_VIEW_POPUP,       STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_VIEW_POPUP,         (slim_opaque)0, DECOPREFDIALOG_PARAM_BOOL}
};

/* lastpage setting */
static const slim_int cSLIM_EndTabNum[] = {
	APP_BROWSER_PREF_VIEW_LAST1,
	APP_BROWSER_PREF_VIEW_LAST2,
	APP_BROWSER_PREF_VIEW_LAST3,
	APP_BROWSER_PREF_VIEW_LAST4,
	APP_BROWSER_PREF_VIEW_LAST5
};

/* connection setting */
SLIM_PRIVATE SLIM_ROM TDecoPrefDialogItem cConnectionItem[] = {
	{IDS_BR_I_AUTOCONNECTION_AUTOCONNECT, STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_POLICY_DIALUP, (slim_opaque)CUSTOMBROWSER_DIALUP_POLICY_AUTOCONNECT, DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_AUTOCONNECTION_NOCONNECT,   STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_POLICY_DIALUP, (slim_opaque)CUSTOMBROWSER_DIALUP_POLICY_NOCONNECT,   DECOPREFDIALOG_PARAM_NOT_USED},
	{IDS_BR_I_AUTOCONNECTION_CONFIRM,     STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_POLICY_DIALUP, (slim_opaque)CUSTOMBROWSER_DIALUP_POLICY_CONFIRM,     DECOPREFDIALOG_PARAM_NOT_USED}
};

struct TCharsetDialogInfo_ {
	slim_int fID;
	slim_int fValue;
	slim_int fCompoID;
};
typedef struct TCharsetDialogInfo_ TCharsetDialogInfo;

SLIM_PRIVATE SLIM_ROM TCharsetDialogInfo cCharsetDialogInfoArray[] = {
	{IDC_STATIC, SLIM_CHARSET_SHIFT_JIS, IDS_BR_I_CHARSET_SJIS},
	{IDC_STATIC, SLIM_CHARSET_EUC_JP, IDS_BR_I_CHARSET_EUC_JP},
	{IDC_STATIC, SLIM_CHARSET_ISO_2022_JP, IDS_BR_I_CHARSET_ISO2022JP},
	{IDC_STATIC, SLIM_CHARSET_GB2312, IDS_BR_I_CHARSET_GB2312},
	{IDC_STATIC, SLIM_CHARSET_BIG5, IDS_BR_I_CHARSET_BIG5},
	{IDC_STATIC, SLIM_CHARSET_ISO_8859_1, IDS_BR_I_CHARSET_ISO_8859_1},
	{IDC_STATIC, SLIM_CHARSET_UTF_8, IDS_BR_I_CHARSET_UTF8}
};

/* prototype */

void
TStandardBrowser_OpenToolBar(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TToolBar toolbar;
	TRepositoryData data;
	TRepository *repository = slim_nil;

	/* Because it doesn't stop if a virtual pointer is operated */
	repository = TStandardBrowser_Repository(self);
	if (!TRepository_CollectionReadItem(repository, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VP, &data)) {
		SLIM_DP(("TStandardBrowser_OpenToolBar(): Failed to read repository."));
	}

	if (slim_true == data.fValue.fInteger) {
#if !defined(SDK_CONFIG_USE_TOUCH_PANEL)
		TStandardBrowser_EnableVP(self, slim_false);
		TStandardBrowser_EnableVP(self, slim_true);
#endif /* !SDK_CONFIG_USE_TOUCH_PANEL && SLIM_CONFIG_USE_PLATE */
	}

	/* Window check */
	TStandardBrowser_UpdateTabMenuButton(self);

	iself = TStandardBrowser_Lock(self);
	toolbar = iself->fToolBar;
	TStandardBrowser_Unlock(self);
	if (toolbar && !TToolBar_IsShowing(toolbar)) {
		TToolBar_Show(toolbar);
	}
}

void
TStandardBrowser_CloseToolBar(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TToolBar toolbar;

	iself = TStandardBrowser_Lock(self);
	toolbar = iself->fToolBar;
	TStandardBrowser_Unlock(self);
	if (toolbar && TToolBar_IsShowing(toolbar)) {
		TToolBar_Hide(toolbar);
	}
}

void
TStandardBrowser_CloseMenu(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TBrowserMenu menu;

	iself = TStandardBrowser_Lock(self);
	menu = iself->fBrowserMenu;
	TStandardBrowser_Unlock(self);

	if (menu && TBrowserMenu_IsShowing(menu)) {
		TBrowserMenu_EndDialog(menu);
	}
}

void
TStandardBrowser_UpdateToolBar(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TToolBar toolbar;

	iself = TStandardBrowser_Lock(self);
	toolbar = iself->fToolBar;
	TStandardBrowser_Unlock(self);
	if (toolbar && TToolBar_IsShowing(toolbar)) {
		TToolBar_Update(toolbar);
	}
}

slim_bool
TStandardBrowser_Exit(TStandardBrowser self)
{
	TAppBrowser app;

	if (CommonUtil_ConfirmDialog(TStandardBrowser_Wave(self), GetText(IDS_BR_M_EXIT_BROWSER), MESSAGEBOX_TYPE_OKCANCEL_CANCEL)) {
		TBrowserMenu_EndDialog(TStandardBrowser_Lock(self)->fBrowserMenu);
		TStandardBrowser_Unlock(self);

		app = TStandardBrowser_AppBrowser(self);
		if (TApplicationManager_Execute(TStandardBrowser_ApplicationManager(self), app, STANDARD_APPNAME_LAUNCHER, 0, 0)) {
			TApplication_Delete(app, app);
			return slim_true;
		}
	}
	return slim_false;
}

void
TStandardBrowser_GoStart(TStandardBrowser self)
{
	TTitleArea area;
	TRepositoryData data;
	TAppBrowser app;
	TAppBrowserClass *classe;
	slim_int in_tabcnt;/*1`5*/
	slim_int ActiveNum;/*0`4*/

	app = TStandardBrowser_AppBrowser(self);
	classe = TAppBrowser_Class(app);

	area = TStandardBrowser_Lock(self)->fTitleArea;
	TStandardBrowser_Unlock(self);

	if (!TRepository_CollectionReadItem(classe->fRepository, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_SET_STARTPAGE, &data)) {
		SLIM_DP(("TStandardBrowser_GoStart(): Failed to read repository."));
	}

	if (data.fValue.fInteger == APP_BROWSER_PREF_VIEW_HOME){
		TStandardBrowser_GoHome(self);
	}else if(data.fValue.fInteger == APP_BROWSER_PREF_VIEW_LAST1){
		if (TRepository_CollectionReadItem(classe->fRepository, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_ENDWNDNUM, &data)) {
			in_tabcnt = data.fValue.fInteger;
			TStandardBrowser_OpeningMoreTab(self,in_tabcnt);
		}		

		if (TRepository_CollectionReadItem(classe->fRepository, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_ACTIVEWNDINDEX, &data)) {
			ActiveNum = data.fValue.fInteger;
			TTitleArea_ActivateNth(area, ActiveNum);
		}	
	}
}

void
TStandardBrowser_GoHome(TStandardBrowser self)
{
	if (!TAppBrowser_Home(TStandardBrowser_AppBrowser(self))) {
		CommonUtil_NotificationDialog(TStandardBrowser_Wave(self), GetText(IDS_BR_M_HOMEPAGE_OPEN_ERROR));
		TStandardBrowser_UpdateBackForwardButton(self);
	}
}

void
TStandardBrowser_HistoryBackForward(TStandardBrowser self, slim_int in_move)
{
	TAppBrowser_HistoryBackForw(TStandardBrowser_AppBrowser(self), in_move);
	TStandardBrowser_UpdateToolBar(self);
}

void
TStandardBrowser_UpdateBackForwardButton(TStandardBrowser self)
{
	iTStandardBrowser *iself;

	iself = TStandardBrowser_Lock(self);
	if (iself->fBackButton) {
		TBackButtonWnd_Update(iself->fBackButton);
	}
	if (iself->fForwardButton) {
		TForwardButtonWnd_Update(iself->fForwardButton);
	}
	TStandardBrowser_Unlock(self);
}

void
TStandardBrowser_UpdateTabMenuButton(TStandardBrowser self)
{
	iTStandardBrowser *iself;

	iself = TStandardBrowser_Lock(self);
	if (iself->fTabMenuButton) {
		TTabMenuButtonWnd_Update(iself->fTabMenuButton);
	}
	TStandardBrowser_Unlock(self);
}

void
TStandardBrowser_SetDocState(TStandardBrowser self, slim_bool in_start)
{
	iTStandardBrowser *iself;

	iself = TStandardBrowser_Lock(self);
	iself->fIsDocStarted = in_start;
	if (iself->fConnectionIcon) {
		if (in_start) {
			TConnectionIconWnd_StartConnection(iself->fConnectionIcon);
		} else {
			TConnectionIconWnd_EndConnection(iself->fConnectionIcon);
		}
	}
	if (iself->fPageLoadButton) {
		TPageLoadButtonWnd_SetToReloadButton(iself->fPageLoadButton, !in_start);
	}
	TStandardBrowser_Unlock(self);
}

void
TStandardBrowser_SetConnectionState(TStandardBrowser self, slim_bool in_connecting)
{
	iTStandardBrowser *iself;

	iself = TStandardBrowser_Lock(self);
	if (iself->fConnectStateIcon) {
		TConnectStateIconWnd_SetConnected(iself->fConnectStateIcon, in_connecting);
	}
	if (iself->fConnectionIcon) {
		TConnectionIconWnd_SetConnected(iself->fConnectionIcon, in_connecting);
	}
	TStandardBrowser_Unlock(self);
}

void
TStandardBrowser_PageLoad(TStandardBrowser self)
{
	TAppBrowser app;
	iTStandardBrowser* iself;

	app = TStandardBrowser_AppBrowser(self);
	iself = TStandardBrowser_Lock(self);
	if (!iself->fIsDocStarted) {
		TAppBrowser_Reload(app, slim_true);
	} else {
		TAppBrowser_Abort(app);
	}
	TStandardBrowser_Unlock(self);
	TStandardBrowser_UpdateToolBar(self);
}

slim_bool
TStandardBrowser_OpenURLInputDialog(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	slim_int  result;
	slim_bool ret = slim_false;

	iself = TStandardBrowser_Lock(self);
	result = TEnterURLDialog_DoModal(iself->fEnterURLDialog);
	if (result == IDOK) {
		TURLString url;

		url = TEnterURLDialog_URL(iself->fEnterURLDialog);
		if (url) {
			TStandardBrowser_SetLocation(self, TURLString_Lock(url));
			TURLString_Unlock(url);
			ret = slim_true;
		}
	}
	TStandardBrowser_Unlock(self);
	return ret;
}

slim_bool
TStandardBrowser_AddBookmark(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TAppBrowser app;
	TBookmarkDialog dlg;
	TContent content;
	TString title;
	TURLString url;
	slim_int charset;

	app = TStandardBrowser_AppBrowser(self);
	iself = TStandardBrowser_Lock(self);
	dlg = iself->fBookmarkDialog;
	TStandardBrowser_Unlock(self);
	if (dlg) {
		TAppBrowser_GetContentInfo(app, &content, &title, &charset);
		url = (content != slim_nil) ? TContent_URL(content) : slim_nil;
		return TBookmarkDialog_AddBookmark(dlg, title, url, charset);
	}
	return slim_false;
}

slim_bool
TStandardBrowser_OpenBookmark(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TBookmarkDialog dlg;

	iself = TStandardBrowser_Lock(self);
	dlg = iself->fBookmarkDialog;
	TStandardBrowser_Unlock(self);
	if (dlg) {
		TBookmarkDialog_DoModal(dlg);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TStandardBrowser_OpenVisitHistory(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TVisitHistoryDialog dlg;

	iself = TStandardBrowser_Lock(self);
	dlg = iself->fVisitHistoryDialog;
	TStandardBrowser_Unlock(self);
	if (dlg) {
		TVisitHistoryDialog_DoModal(dlg);
		return slim_true;
	}
	return slim_false;
}

void
TStandardBrowser_OpenMenu(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TBrowserMenu menu;

	iself = TStandardBrowser_Lock(self);
	menu = iself->fBrowserMenu;
	TStandardBrowser_Unlock(self);
	if (menu) {
		TBrowserMenu_DoModal(menu);
	}
}

slim_bool
TStandardBrowser_OpenPageMemo(TStandardBrowser self)
{
#if defined(SLIM_CONFIG_USE_PAGESAVE_SLIM) || defined(SLIM_CONFIG_USE_PAGESAVE_MHT)
	iTStandardBrowser* iself;
	TPageMemoDialog dlg;

	iself = TStandardBrowser_Lock(self);
	dlg = iself->fPageMemoDialog;
	TStandardBrowser_Unlock(self);
	if (dlg) {
		TPageMemoDialog_DoModal(dlg);
		return slim_true;
	}
#endif
	return slim_false;
}

slim_bool
TStandardBrowser_SetCurrentPageToHomePage(TStandardBrowser self)
{
	TAppBrowser app;
	TWave *wave;
	TRepository *repository;
	TRepositoryData data;
	TURLString url;
	TString url_str;
	TWnd dialog;
	slim_bool success = slim_false;
	slim_int msg_id;

	app = TStandardBrowser_AppBrowser(self);
	wave = TStandardBrowser_Wave(self);
	url = TAppBrowser_MakeCurrentWindowURL(app);
	if (url == slim_nil) {
		TStandardBrowser_CloseMenu(self);
		CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_SET_TO_HOMEPAGE_INVALID_URL));
		return slim_false;
	}
	url_str = String_NewSS(TURLString_Lock(url), TURLString_Length(url));
	TURLString_Unlock(url);
	TURLString_Delete(url);
	dialog = DecoDialogCompo_New(IDD_BR_HOMEPAGESET, TWave_ActiveDesktopWnd(wave));

	if (url_str == slim_nil || dialog == slim_nil) {
		SLIM_DP(("TStandardBrowser_SetCurrentPageToHomePage(): Out of memory."));
		msg_id = IDS_BR_M_SET_TO_HOMEPAGE_ERROR;
	} else {
		TString title;
		slim_int charset;
		TWnd title_edit;
		TWnd url_edit;

		TAppBrowser_GetContentInfo(app, slim_nil, &title, &charset);
		title_edit = TWnd_FindItem(dialog, IDC_TITLE_EDIT, 0);
		SLIM_ASSERT(TWnd_IsInstanceOf(title_edit, TWave_TextBoxCompo_ClassHandle(wave)));
		if (title) {
			TTextBoxCompo_SetTS(title_edit, title);
		} else {
			TTextBoxCompo_SetCS(title_edit, SLIM_T(""));
		}
		TTextBoxCompo_SetReadOnly(title_edit, slim_true);
		TWnd_SetCharset(title_edit, charset);

		url_edit = TWnd_FindItem(dialog, IDC_URL_EDIT, 0);
		SLIM_ASSERT(TWnd_IsInstanceOf(url_edit, TWave_TextBoxCompo_ClassHandle(wave)));
		TTextBoxCompo_SetTS(url_edit, url_str);
		TTextBoxCompo_SetReadOnly(url_edit, slim_true);

		if ((slim_int)TWnd_DoModal(dialog) == IDOK) {
			repository = TStandardBrowser_Repository(self);
			if (TRepository_CollectionReadItem(repository, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_HOME, &data)) {
				data.fType = SLIM_PROFILE_TYPE_STRING;
				data.fValue.fString = url_str;
				TRepository_CollectionWriteItem(repository, APP_BROWSER_REPOSITORY_COLLECTION, APP_BROWSER_PREF_VIEW_HOME, &data);
				msg_id = IDS_BR_M_SET_TO_HOMEPAGE_SUCCESS;
				success = slim_true;
			} else {
				msg_id = IDS_BR_M_SET_TO_HOMEPAGE_ERROR;
			}
			TStandardBrowser_CloseMenu(self);
		} else {
			msg_id = NULL_STRING;
		}
		TDecoDialogCompo_Delete(dialog);
	}

	if (msg_id != NULL_STRING) {
		CommonUtil_NotificationDialog(wave, GetText(msg_id));
	}
	if (url_str) {
		TString_Delete(url_str);
	}

	return success;
}

slim_bool
TStandardBrowser_SetCurrentPageToLastPage(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TAppBrowser app;
	TRepository *repository;
	TRepositoryData data;
	TURLString url;
	TString url_str;
	slim_bool success = slim_false;
	TTitleArea area;
	slim_int ActiveNum;/*0`4*/

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	ActiveNum = TTitleArea_ActiveTabIndex(area);
	if( ActiveNum < 0 ){
		ActiveNum = 0;
	}
	TStandardBrowser_Unlock(self);

	app = TStandardBrowser_AppBrowser(self);
	url = TAppBrowser_MakeCurrentWindowURL(app);
	if (url == slim_nil) {
		url_str = String_NewCS(SLIM_T(""));
	}else{
		url_str = String_NewSS(TURLString_Lock(url), TURLString_Length(url));
		TURLString_Unlock(url);
		TURLString_Delete(url);
	}

	if (url_str == slim_nil) {
		SLIM_DP(("TStandardBrowser_SetCurrentPageToLastPage(): Out of memory."));
	} else {
		slim_memset(&data, 0, sizeof(data));
		repository = TStandardBrowser_Repository(self);
		data.fType = SLIM_PROFILE_TYPE_STRING;
		data.fValue.fString = url_str;
		TRepository_CollectionWriteItem(repository, APP_BROWSER_REPOSITORY_COLLECTION, cSLIM_EndTabNum[ActiveNum], &data);	

		success = slim_true;
	}
	if (url_str) {
		TString_Delete(url_str);
	}
	return success;
}

slim_bool
TStandardBrowser_SaveCurrentPageAsPageMemo(TStandardBrowser self)
{
#if defined(SLIM_CONFIG_USE_PAGESAVE_SLIM) || defined(SLIM_CONFIG_USE_PAGESAVE_MHT)
	iTStandardBrowser* iself;
	TAppBrowser app;
	TPageMemoDialog dlg;
	TURLString url;
	TBrowserPageSaveInfo info;
	slim_int flag;
	slim_bool ret;

	app = TStandardBrowser_AppBrowser(self);

	iself = TStandardBrowser_Lock(self);
	dlg = iself->fPageMemoDialog;
	TStandardBrowser_Unlock(self);
	if (dlg) {
		url = TAppBrowser_MakeCurrentWindowURL(app);
		flag = SLIM_PAGESAVE_SAVE_FULL_HEADER | SLIM_PAGESAVE_SAVE_CERTLIST;

		TAppBrowser_InitializePageSaveInfo(app, &info);
		switch (TAppBrowser_MakeAndSetupPageSaveInfo(app, &info, flag)) {
		case SLIM_E_OK:
			ret = TPageMemoDialog_AddPageMemo(dlg, TAppBrowser_FocusedPane(app)->fTitle, url, &info, SLIM_CHARSET_UNKNOWN);	/* Ugh! */
			break;
		default:
			/* error */
			ret = slim_false;
			CommonUtil_NotificationDialog(TStandardBrowser_Wave(self), GetText(IDS_BR_M_PAGEMEMO_INVALID_DATA));
			break;
		}
		TAppBrowser_FinalizePageSaveInfo(app, &info);

		if (url) {
			TURLString_Delete(url);
		}

		return ret;
	}
#endif
	return slim_false;
}

/* Save link target */

enum{
	SAVELINKTARGET_GENERIC = -1,
	SAVELINKTARGET_CANCEL,
	SAVELINKTARGET_OK
};

enum{
	SAVELINKTARGET_MIMETYPE_TEXTHTML = 0,
	SAVELINKTARGET_MIMETYPE_TEXTPLAIN,
	SAVELINKTARGET_MIMETYPE_IMAGEBMP,
	SAVELINKTARGET_MIMETYPE_IMAGEGIF,
	SAVELINKTARGET_MIMETYPE_IMAGEJPG,
	SAVELINKTARGET_MIMETYPE_IMAGEPNG,
	SAVELINKTARGET_MIMETYPE_OTHER,
	SAVELINKTARGET_MIMETYPE_UNKNOWN,
	SAVELINKTARGET_MIMETYPE_NUM
};

#if defined(SLIM_CONFIG_USE_PAGESAVE_SLIM) || defined(SLIM_CONFIG_USE_PAGESAVE_MHT)

#define STANDARD_CONFIG_DOWNLOAD_HTML_FILENAME	SLIM_T("DDATA.htm")
#define SAVELINKTARGET_MIN_SLEEPTIME 50

struct TSaveLinkTargetInfo_ {
	TURLString fUrl;
	TStandardBrowser fStdBrowser;
	TString			 fFileName;
	TString			 fStatusString;
	TWWWAutoCrawler	 *fCrawler;
};
typedef struct TSaveLinkTargetInfo_ TSaveLinkTargetInfo;

static TString
TStandardBrowser_URLtoMakeFilename(TURLString in_url)
{
	TString filename = slim_nil;
	slim_int i;
	slim_int len;
	slim_char *s, *c;

	s = TURLString_Lock(in_url);
	len = TURLString_Length(in_url);

	for (i = len; i > 0; i--){
		if (s[i] == SLIM_C('/'))
			break;
	

		if (s[i] == ':' || s[i] == '*' || s[i] == '?' || s[i] == '<' || s[i] == '>' || s[i] == '|' || slim_isnonascii(s[i])){
			s[i] = '%';
		}
	}

	if (i == len - 1){
		TURLString_Unlock(in_url);
		return filename;
	}

	c = s + i + 1;


	filename = String_NewCS(c);
	TURLString_Unlock(in_url);


	return filename;
}

static slim_int
TSaveLinkTarget_CheckURL(TURLString in_url)
{
	slim_int i;
	slim_int len;
	slim_int mime = SAVELINKTARGET_MIMETYPE_UNKNOWN;
	slim_char *s;
	

	s = TURLString_Lock(in_url);
	len = TURLString_Length(in_url);

	for (i = len; i > 0; i--){
		if (s[i] == SLIM_C('/'))
			break;

		if (s[i] == SLIM_C('.')){
			if (slim_ss_istreq_cs(s + i + 1, 3, SLIM_T("htm"))  ||
				slim_ss_istreq_cs(s + i + 1, 4, SLIM_T("html")))
			{
				mime = SAVELINKTARGET_MIMETYPE_TEXTHTML;
			} else if (slim_ss_istreq_cs(s + i + 1, 3, SLIM_T("txt")) ||
				slim_ss_istreq_cs(s + i + 1, 4, SLIM_T("text")))
			{
				mime = SAVELINKTARGET_MIMETYPE_TEXTPLAIN;
			} else if (slim_ss_istreq_cs(s + i + 1, 3, SLIM_T("bmp"))) {
				mime = SAVELINKTARGET_MIMETYPE_IMAGEBMP;
			} else if (slim_ss_istreq_cs(s + i + 1, 3, SLIM_T("gif"))) {
				mime = SAVELINKTARGET_MIMETYPE_IMAGEGIF;
			} else if (slim_ss_istreq_cs(s + i + 1, 3, SLIM_T("png"))) {
				mime = SAVELINKTARGET_MIMETYPE_IMAGEPNG;
			} else if (slim_ss_istreq_cs(s + i + 1, 4, SLIM_T("jpeg")) ||
				slim_ss_istreq_cs(s + i + 1, 3, SLIM_T("jpg")))
			{
				mime = SAVELINKTARGET_MIMETYPE_IMAGEJPG;
			} else {
				mime = SAVELINKTARGET_MIMETYPE_OTHER;
			}
			break;
		}
	}

	TURLString_Unlock(in_url);
	if (i < 0)
		return SAVELINKTARGET_MIMETYPE_UNKNOWN;

	return mime;
}


static TString
SaveLinkTargetDialog_IntToStr(slim_int in_n)
{
	TString str;
	TStringFormatCookie cookie;
	slim_bool result;

	str = String_NewCS(SLIM_T(""));
	if (!str) {
		return slim_nil;
	}
	TString_StartFormat(str, &cookie);
	result = TString_FormatInt(str, &cookie, in_n);
	TString_EndFormat(str, &cookie);
	if (!result) {
		TString_Delete(str);
		return slim_nil;
	}
	return str;
}

static slim_bool
SaveLinkTargetDialog_ReplaceLabel(TWnd in_dialog, slim_int in_id, slim_int in_argc, slim_char **in_argv)
{
	TString str;
	TWnd	label;
	TString label_title;
	slim_char *caption;
	slim_char *new_caption;
	slim_int new_caption_len;

	label = TWnd_FindItem(in_dialog, in_id, 0);
	SLIM_ASSERT(label != slim_nil);
	label_title = TWnd_Title(label);
	caption = TString_Lock(label_title);
	str = CommonUtil_FormatMessage(caption, in_argc, in_argv);
	TString_Unlock(label_title);
	if (!str) {
		return slim_false;
	}
	new_caption_len = TString_Length(str);
	new_caption = TString_Lock(str);
	TWnd_ReplaceTitle(label, new_caption, new_caption_len);
	TString_Unlock(str);
	if (TWnd_IsShowing(label)) {
		TWnd_InvalFrameRect(label);
	}
	TString_Delete(str);
	return slim_true;
}

static void
SaveLinkTargetcallback(TWnd dialog, slim_opaque in_arg)
{
	TWWWAutoCrawler* crawler;
	TWnd progress = slim_nil;
	slim_int err;
	TContent content;
	slim_int		 cur_len;
	slim_int		 content_len;
	TString current_length_str = slim_nil;
	TString content_length_str = slim_nil;
	slim_char *argv[2];
	TWnd	label_status;
	TSaveLinkTargetInfo *info;
	slim_char *caption;
	slim_int caption_len;

	info = (TSaveLinkTargetInfo *)in_arg;
	crawler = info->fCrawler;

	err = TWWWAutoCrawler_Progress(crawler);

	if (err != SLIM_E_WOULDBLOCK || 0 < crawler->fNullWindow->fProgressInfo.fPercent ||
		crawler->fNullWindow->fProgressInfo.fPercent >= 100){
		TWnd_EndDialog(dialog, (slim_opaque)1);
		return;
	}

	content = TBrowser_PaneContent(crawler->fBrowser, crawler->fNullWindow->fRootPane);
	
	if (content == slim_nil){
		return;
	}else{
		content_len = TContent_ContentLength(content);
		cur_len = TContent_CurrentLength(content);
	}
	if (content_len < 0 || cur_len < 0){
		return;
	}
	current_length_str = SaveLinkTargetDialog_IntToStr(cur_len / 1024);
	if (!current_length_str) {
		TWnd_EndDialog(dialog, (slim_opaque)-1);
		return;
	}
	content_length_str = SaveLinkTargetDialog_IntToStr(content_len / 1024);
	if (!content_length_str) {
		TWnd_EndDialog(dialog, (slim_opaque)-1);
		TString_Delete(current_length_str);
		return;
	}
	argv[0] = TString_Lock(current_length_str);
	argv[1] = TString_Lock(content_length_str);

	label_status = TWnd_FindItem(dialog, IDC_DOWNLOAD_STATUS, 0);
	SLIM_ASSERT(label_status);
	caption_len = TString_Length(info->fStatusString);
	caption = TString_Lock(info->fStatusString);
	TWnd_ReplaceTitle(label_status, caption, caption_len);
	TString_Unlock(info->fStatusString);
	
	SaveLinkTargetDialog_ReplaceLabel(dialog, IDC_DOWNLOAD_STATUS, 2, argv);
	progress = TWnd_FindItem(dialog, IDC_DOWNLOAD_PROGRESS, 0);
	TProgressCompo_SetRange(progress, 0, content_len);
	TProgressCompo_SetPos(progress, cur_len);
	TWnd_InvalFrameRect(progress);
	TWnd_Update(progress);
	TString_Unlock(content_length_str);
	TString_Unlock(current_length_str);
	if (content_length_str) {
		TString_Delete(content_length_str);
	}
	if (current_length_str) {
		TString_Delete(current_length_str);
	}
}


static slim_int
TSaveLinkTarget_AutoCrawl_SaveLinkTarget(TSaveLinkTargetInfo *in_info)
{
	TBrowser *browser = GetBrowser();
	TWave *wave;
	TWWWAutoCrawler crawler;
	TBrowserPageSaveInfo info;
	TWnd dialog = slim_nil;
	TWnd label_save_to;
	TWnd label_status;
	slim_char *argv[2] = { SLIM_T("0"), SLIM_T("0") };
	slim_char *url;
	slim_int url_len;
	slim_int err;
	slim_int ret = SAVELINKTARGET_GENERIC;

	if (!TWWWAutoCrawler_Initialize(&crawler, browser, browser->fPref.fCacheMode))
		return SAVELINKTARGET_GENERIC;
	url_len = TURLString_Length(in_info->fUrl);
	url = TURLString_Lock(in_info->fUrl);
	err = TWWWAutoCrawler_SetLocation(&crawler, url, url_len);
	TURLString_Unlock(in_info->fUrl);
	if (err != SLIM_E_OK){
		goto func_exit;
	}

	in_info->fCrawler = &crawler;

	wave = TStandardBrowser_Wave(in_info->fStdBrowser);
	dialog = DecoDialogCompo_New(IDD_BR_DOWNLOAD, TWave_ActiveDesktopWnd(wave));
	if (!dialog){
		goto func_exit;
	}

	label_status = TWnd_FindItem(dialog, IDC_DOWNLOAD_STATUS, 0);
	SLIM_ASSERT(label_status);
	in_info->fStatusString = String_NewTS(TWnd_Title(label_status));
	if (in_info->fStatusString == slim_nil) {
		goto func_exit;
	}
		
	label_save_to = TWnd_FindItem(dialog, IDC_DOWNLOAD_SAVE_TO, 0);
	SLIM_ASSERT(label_save_to);
	if (label_save_to && in_info->fFileName) {
		slim_char *caption;
		slim_int caption_len;
		caption_len = TString_Length(in_info->fFileName);
		caption = TString_Lock(in_info->fFileName);
		TWnd_ReplaceTitle(label_save_to, caption, caption_len);
		TString_Unlock(in_info->fFileName);
	}

	SaveLinkTargetDialog_ReplaceLabel(dialog, IDC_DOWNLOAD_STATUS, 2, argv);

	TWnd_SetTimer(dialog, SAVELINKTARGET_MIN_SLEEPTIME, SaveLinkTargetcallback, (slim_opaque)in_info); 
	err = (slim_int)TWnd_DoModal(dialog);
	TWnd_KillTimer(dialog, SaveLinkTargetcallback);
	if (err == IDCANCEL){
		ret = SAVELINKTARGET_CANCEL;
		goto func_exit;
	}

	TBrowser_InitializePageSaveInfo(browser, &info);
	err = TBrowser_WindowMakePageSaveInfo(browser, TWWWAutoCrawler_BrowserWindow(&crawler), &info,
		/*SLIM_PAGESAVE_SAVE_FULL_HEADER|SLIM_PAGESAVE_SAVE_ABBR_HEADER|*/SLIM_PAGESAVE_SAVE_NO_IMAGE|
		SLIM_PAGESAVE_SAVE_NO_STYLESHEET|SLIM_PAGESAVE_SAVE_NO_SCRIPT|SLIM_PAGESAVE_SAVE_NO_NSP_STREAM|SLIM_PAGESAVE_SAVE_NO_OBJECT);

	if (err == SLIM_E_OK){
		slim_int len;
		slim_int remain;
		slim_int offset;
		slim_int write_len;
		slim_int desc;
		slim_char *filename;
		slim_byte buf[1024];

		filename = TString_Lock(in_info->fFileName);
		desc = slimFileOpenPeer(filename, SLIM_STREAM_READWRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE); 
		TString_Unlock(in_info->fFileName);
		info.fCtx.fCurState = SLIM_PAGESAVE_STATE_CONTENT;	/*Contents Only Get*/
		for (;;){
#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
			len = TBrowserPageSaveInfo_Serialize(&info, SLIM_PAGESAVE_TYPE_SLIM, buf, sizeof(buf));
#else
			len = TBrowserPageSaveInfo_Serialize(&info, SLIM_PAGESAVE_TYPE_MHT, buf, sizeof(buf));
#endif
			if (len == 0)
				break;
			if (len < 0) {
				TBrowser_FinalizePageSaveInfo(browser, &info);
				slimFileClosePeer(desc);
				goto func_exit;
			}
			remain = len;
			offset = 0;
			while(remain > 0) {
				write_len = slimFileWritePeer(desc, buf + offset, remain);
				if(write_len == -1) {
					TBrowser_FinalizePageSaveInfo(browser, &info);
					slimFileClosePeer(desc);
					goto func_exit;
				}
				remain -= write_len;
				offset += write_len;
			}
		}
		slimFileClosePeer(desc);
		ret = SAVELINKTARGET_OK;
	}
	TBrowser_FinalizePageSaveInfo(browser, &info);

func_exit:
	if (dialog)
		TDecoDialogCompo_Delete(dialog);
	TWWWAutoCrawler_Finalize(&crawler);
	return ret;
}

static void
TSaveLinkTargetInfo_Initialize(TSaveLinkTargetInfo *self, TStandardBrowser stdbrowser)
{
	slim_memset(self, 0, sizeof(TSaveLinkTargetInfo));
	self->fStdBrowser = stdbrowser;
}

static void
TSaveLinkTargetInfo_Finalize(TSaveLinkTargetInfo *self)
{
	if (self->fUrl){
		TURLString_Delete(self->fUrl);
	}
	if (self->fFileName){
		TString_Delete(self->fFileName);
	}
	if (self->fStatusString) {
		TString_Delete(self->fStatusString);
	}
	slim_memset(self, 0, sizeof(TSaveLinkTargetInfo));
}
#endif /* SLIM_CONFIG_USE_PAGESAVE_SLIM ||  SLIM_CONFIG_USE_PAGESAVE_MHT */

slim_int
TStandardBrowser_SaveLinkTarget(TStandardBrowser self)
{
#if defined(SLIM_CONFIG_USE_PAGESAVE_SLIM) || defined(SLIM_CONFIG_USE_PAGESAVE_MHT)
	slim_int ret;
	slim_int mime = 0;

	TAppBrowser app;

	TSaveLinkTargetInfo info;
	
	TSaveLinkTargetInfo_Initialize(&info, self);
	app = TStandardBrowser_AppBrowser(self);

	info.fUrl = TBrowser_Sup_MakeURLOfFocusedAnchor(TAppBrowser_Browser(app), TAppBrowser_CurrentWindow(app));

	mime = TSaveLinkTarget_CheckURL(info.fUrl); 

	if (mime == SAVELINKTARGET_MIMETYPE_OTHER || mime == SAVELINKTARGET_MIMETYPE_UNKNOWN){
		iTStandardBrowser *iself;
		slim_char *url;

		TStandardBrowser_CloseMenu(self);
		iself = TStandardBrowser_Lock(self);
		iself->fIsForDownload = slim_true;
		TStandardBrowser_Unlock(self);
		url = TURLString_Lock(info.fUrl);
		TStandardBrowser_SetLocation(self, url);
		TURLString_Unlock(info.fUrl);
		TSaveLinkTargetInfo_Finalize(&info);
		return SAVELINKTARGET_GENERIC;
	} else {
		TString mime_type;
		TWnd confirm_dialog, url_edit, mime_wnd;
		TWave *wave;

		TStandardBrowser_CloseMenu(self);

		wave = TStandardBrowser_Wave(self);
		confirm_dialog = DecoDialogCompo_New(IDD_BR_DOWNLOADCONFIRM, TWave_ActiveDesktopWnd(wave));
		if (confirm_dialog == slim_nil){
			TSaveLinkTargetInfo_Finalize(&info);
			return SAVELINKTARGET_GENERIC;
		}
		
		/*URL input*/
		url_edit = TWnd_FindItem(confirm_dialog, IDC_EDIT_URL, 0);
		TTextBoxCompo_SetReadOnly(url_edit, slim_true);
		TTextBoxCompo_SetFS(url_edit, info.fUrl);

		/*MIME Type input*/
		if(mime == SAVELINKTARGET_MIMETYPE_TEXTHTML) {
			mime_type = String_NewCS(SLIM_T("text/html"));
		} else if(mime == SAVELINKTARGET_MIMETYPE_TEXTPLAIN) {
			mime_type = String_NewCS(SLIM_T("text/plain"));
		} else if(mime == SAVELINKTARGET_MIMETYPE_IMAGEBMP) {
			mime_type = String_NewCS(SLIM_T("image/bmp"));
		} else if(mime == SAVELINKTARGET_MIMETYPE_IMAGEGIF) {
			mime_type = String_NewCS(SLIM_T("image/gif"));
		} else if(mime == SAVELINKTARGET_MIMETYPE_IMAGEPNG) {
			mime_type = String_NewCS(SLIM_T("image/png"));
		} else if(mime == SAVELINKTARGET_MIMETYPE_IMAGEJPG) {
			mime_type = String_NewCS(SLIM_T("image/jpeg"));
		} else {
			SLIM_ASSERT(slim_false);
			mime_type = String_NewCS(SLIM_T("unknown"));
		}
		mime_wnd = TWnd_FindItem(confirm_dialog, IDC_EDIT_MIME_TYPE, 0);
		TTextBoxCompo_SetReadOnly(mime_wnd, slim_true);
		TTextBoxCompo_SetTS(mime_wnd, mime_type);

		ret = (slim_int)TWnd_DoModal(confirm_dialog);
		if (ret == IDCANCEL){
			ret = SAVELINKTARGET_CANCEL;
		} else {
			TStandardBrowser_CloseMenu(self);
			/*Filename*/
			info.fFileName = TStandardBrowser_URLtoMakeFilename(info.fUrl);
			if (!(info.fFileName)){
				info.fFileName = String_NewCS(STANDARD_CONFIG_DOWNLOAD_HTML_FILENAME);
			}

			ret = TSaveLinkTarget_AutoCrawl_SaveLinkTarget(&info);
		}

		switch(ret){
		case SAVELINKTARGET_OK:
			{
				TWnd wnd, file_wnd;
				slim_char *filename;
				slim_int filename_len;

				wnd = DecoDialogCompo_New(IDD_BR_DOWNLOADCOMPLETE, TWave_ActiveDesktopWnd(wave));
				file_wnd = TWnd_FindItem(wnd, IDC_DOWNLOAD_COMPLETE_SAVE_TO, 0);
				SLIM_ASSERT(file_wnd);
				filename_len = TString_Length(info.fFileName);
				filename = TString_Lock(info.fFileName);
				TWnd_ReplaceTitle(file_wnd, filename, filename_len);
				TString_Unlock(info.fFileName);
				TWnd_DoModal(wnd);
				TDecoDialogCompo_Delete(wnd);
			}
			break;
		case SAVELINKTARGET_CANCEL:
			CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_DOWNLOAD_CANCEL));
			break;
		case SAVELINKTARGET_GENERIC:
			CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_DOWNLOAD_FAILED_TO_SAVE));
			break;
		}
		TString_Delete(mime_type);
		TDecoDialogCompo_Delete(confirm_dialog);
	}

	TSaveLinkTargetInfo_Finalize(&info);

	if (ret == SAVELINKTARGET_GENERIC){
		return SAVELINKTARGET_GENERIC;
	}else{
		return SAVELINKTARGET_OK;
	}
#else /* SLIM_CONFIG_USE_PAGESAVE_SLIM ||  SLIM_CONFIG_USE_PAGESAVE_MHT */
	return SAVELINKTARGET_GENERIC;
#endif /* SLIM_CONFIG_USE_PAGESAVE_SLIM ||  SLIM_CONFIG_USE_PAGESAVE_MHT */
}

static slim_int
TStandardBrowser_AdjustDefaultFocus(TStandardBrowser self, slim_int in_id)
{
	TRepository *repository;
	TDecoPrefDialogItem *dialog_item;
	TRepositoryData data;
	slim_char *in_collection;
	slim_int in_item_id;
	slim_int out_index;
	slim_int item_max;
	
	repository = TStandardBrowser_Repository(self);

	/* Set item Parameter */
	switch (in_id) {
		case BROWSER_MENU_ACTION_RENDERING:
			dialog_item = (TDecoPrefDialogItem *)cBrowserViewChoiceRenderingItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_VIEW_LAYOUT;
			item_max = SLIM_ARRAYSIZE(cBrowserViewChoiceRenderingItem);
			break;
		case BROWSER_MENU_ACTION_TEXT_SIZE:
			{
				TAppBrowser app = TStandardBrowser_AppBrowser(self);
				slim_int item_max = SLIM_ARRAYSIZE(cBrowserFontSizeItem);
				slim_int numer;
				slim_int denom;
				TAppBrowser_FontMag(app, &numer, &denom);
				for (out_index = 0; out_index < item_max; out_index ++) {
					if (SLIM_FIXED_POINT(numer, denom) == SLIM_FIXED_POINT((slim_int)cBrowserFontSizeItem[out_index].fData, 100)) {
						out_index = out_index + ADJUST_LIST_INDEX;
						return out_index;
					}
				}
				SLIM_DP(("FontSize Error!"));
				return SLIM_E_GENERIC;
			}
			break;
		case BROWSER_MENU_ACTION_VIEW_MAG:
			{
				TAppBrowser app = TStandardBrowser_AppBrowser(self);
				slim_int item_max = SLIM_ARRAYSIZE(cBrowserZoomItem);
				slim_int numer;
				slim_int denom;
				TAppBrowser_Mag(app, &numer, &denom);
				for (out_index = 0; out_index < item_max; out_index ++) {
					if (SLIM_FIXED_POINT(numer, denom) == SLIM_FIXED_POINT((slim_int)cBrowserZoomItem[out_index].fData, 100)) {
						out_index = out_index + ADJUST_LIST_INDEX;
						return out_index;
					}
				}
				SLIM_DP(("ZoomSize Error!"));
				return SLIM_E_GENERIC;
			}
			break;
		case BROWSER_MENU_ACTION_COOKIE:
			dialog_item = (TDecoPrefDialogItem *)cBrowserCookieItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_COOKIE_MODE;
			item_max = SLIM_ARRAYSIZE(cBrowserCookieItem);
			break;
		case BROWSER_MENU_ACTION_AUTO_CONNECTION:
			dialog_item = (TDecoPrefDialogItem *)cConnectionItem;
			in_collection = STANDARD_REPOSITORY_COLLECTION_STANDARD;
			in_item_id = STANDARD_PREF_POLICY_DIALUP;
			item_max = SLIM_ARRAYSIZE(cConnectionItem);
			break;
		case BROWSER_MENU_ACTION_STARTUP:
			dialog_item = (TDecoPrefDialogItem *)cBrowserStartupItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_SET_STARTPAGE;
			item_max = SLIM_ARRAYSIZE(cBrowserStartupItem);
			break;
		case BROWSER_MENU_ACTION_CHARCODE:
			{
				TAppBrowser app = TStandardBrowser_AppBrowser(self);
				TCharsetDialogInfo *dialog_item_charset;
				slim_int item_max = SLIM_ARRAYSIZE(cCharsetDialogInfoArray);
				slim_int now_code;

				now_code = TAppBrowser_CurrentI18NConvParam(app);

				for (out_index = 0; out_index < item_max; out_index ++) {
					dialog_item_charset = (TCharsetDialogInfo *)&cCharsetDialogInfoArray[out_index];
					if(dialog_item_charset->fValue == now_code) {
						out_index = out_index + ADJUST_LIST_INDEX;
						return out_index;
					}
				}
				SLIM_DP(("CharCode Error!"));
				return SLIM_E_GENERIC;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_E_GENERIC;
	}

	if (TRepository_CollectionReadItem(repository, in_collection, in_item_id, &data)) {
		for (out_index = 0; out_index < item_max; out_index ++) {
			if((slim_int)dialog_item[out_index].fData == data.fValue.fInteger) {
				out_index = out_index + ADJUST_LIST_INDEX;
				return out_index;
			}
		}
	}
	
	return SLIM_E_GENERIC;
}

static slim_bool
CommonSettingDialog_List_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_int index;
	slim_bool ret = slim_true;

	switch (in_keycode) {
	case SLIM_VK_ENTER:
		index = TListCompo_CurrentSelectedItemIndex(self) + ADJUST_LIST_INDEX;
		ret = TListCompo_IsItemEnabled(self, index);
		if(ret){
			if (index >= 0) {
				TWnd_EndDialog(TWnd_Parent(self), (slim_opaque)index);
			} else {
				SLIM_ASSERT(slim_false);
			}
		}
		break;
	
	case SLIM_VK_ESCAPE:
		TWnd_EndDialog(TWnd_Parent(self), (slim_opaque)IDCANCEL);
		break;
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
		ret = WAVE_CLASS_WBP(self, in_event);
		break;
	default:
		break;
	}
	return ret;
}

static slim_bool
CommonSettingDialog_List_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	switch (in_action) {
	case WAVE_LISTCOMPO_ACTION_SELCHANGED:
		{
			TWWWPixelMap *ListIcons;
			slim_int items, active, i;

			ListIcons = (TWWWPixelMap *)TWnd_UserData(self);
			if (ListIcons == slim_nil) {
				break;
			}
			active = TListCompo_CurrentSelectedItemIndex(self);
			items = TListCompo_Items(self);
			if (items <= 0) {
				break;
			}
			for (i = 0; i < items; ++i) {
				TListCompo_SetItemImage(self, i, &ListIcons[0]);
			}
			TListCompo_SetItemImage(self, active, &ListIcons[1]);
		}
		break;
	default:
		WAVE_CLASS_WBP(self, in_event);
	}
	return slim_true;
}

#ifdef SDK_CONFIG_USE_TOUCH_PANEL
static slim_bool
CommonSettingDialog_List_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleMouseDown);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_IsEnabled(self)) {
		slim_int sel_index;
		slim_int click_index;
		slim_bool ret = slim_true;

		click_index = TListCompo_ItemIndexByPosition(self, in_x, in_y);
		sel_index = TListCompo_CurrentSelectedItemIndex(self);
		if (click_index == sel_index) {
			ret = TListCompo_IsItemEnabled(self, sel_index);
			if(ret){
				if (sel_index >= 0) {
					sel_index += ADJUST_LIST_INDEX;
					TWnd_EndDialog(TWnd_Parent(self), (slim_opaque)sel_index);
				} else {
					SLIM_ASSERT(slim_false);
				}
			}
		}
	}
	return slim_true;
}
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */

static slim_bool
CommonSettingDialog_List_WBP(TWnd self, TEvent *in_event)
{
	slim_bool ret = slim_true;
	
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, CommonSettingDialog_List_HandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, CommonSettingDialog_List_HandleKeyPress);
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, CommonSettingDialog_List_HandleMouseDown);
#endif
	default:
		ret = WAVE_CLASS_WBP(self, in_event);
		break;
	}
	return ret;
}

#ifdef SDK_CONFIG_USE_TOUCH_PANEL
static slim_bool CommonSettingDialog_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	switch (in_action) {
	case IDC_MENU_LIST_ITEM_CANCEL:
		TWnd_EndDialog(self, (slim_opaque)IDCANCEL);
		break;
	default:
		return WAVE_CLASS_WBP(self, in_event);
	}
	return slim_true;
}
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */

static slim_bool
CommonSettingDialog_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_bool ret = slim_true;

	switch (in_keycode) {
	case SLIM_VK_ESCAPE:
		TWnd_EndDialog(self, (slim_opaque)IDCANCEL);
		break;
	default:
		ret = WAVE_CLASS_WBP(self, in_event);
		break;
	}
	return ret;
}

static slim_bool
CommonSettingDialog_WBP(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, CommonSettingDialog_HandleAction);
#endif
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, CommonSettingDialog_HandleKeyPress);
	default:
		break;
	}
	return WAVE_CLASS_WBP(self, in_event);
}

static slim_bool
TStandardBrowser_SetChangedConfiguration(TStandardBrowser self, TWnd in_wnd, slim_int in_index, slim_int in_id)
{
	TRepository *repository;
	TDecoPrefDialogItem *dialog_item;
	TRepositoryData data;
	slim_char *in_collection;
	slim_int in_item_id;
	slim_bool ret = slim_false;

	repository = TStandardBrowser_Repository(self);
	
	/* Set item Parameter */
	switch (in_id) {
		case BROWSER_MENU_ACTION_RENDERING:
			dialog_item = (TDecoPrefDialogItem *)cBrowserViewChoiceRenderingItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_VIEW_LAYOUT;
			break;
		case BROWSER_MENU_ACTION_TEXT_SIZE:
			dialog_item = (TDecoPrefDialogItem *)cBrowserFontSizeItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_FONTSIZE;
			break;
		case BROWSER_MENU_ACTION_VIEW_MAG:
			dialog_item = (TDecoPrefDialogItem *)cBrowserZoomItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_ZOOM;
			break;
		case BROWSER_MENU_ACTION_COOKIE:
			dialog_item = (TDecoPrefDialogItem *)cBrowserCookieItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_COOKIE_MODE;
			break;
		case BROWSER_MENU_ACTION_AUTO_CONNECTION:
			dialog_item = (TDecoPrefDialogItem *)cConnectionItem;
			in_collection = STANDARD_REPOSITORY_COLLECTION_STANDARD;
			in_item_id = STANDARD_PREF_POLICY_DIALUP;
			break;
		case BROWSER_MENU_ACTION_STARTUP:
			dialog_item = (TDecoPrefDialogItem *)cBrowserStartupItem;
			in_collection = APP_BROWSER_REPOSITORY_COLLECTION;
			in_item_id = APP_BROWSER_PREF_SET_STARTPAGE;
			break;
		case BROWSER_MENU_ACTION_CHARCODE:
			{
				TAppBrowser app = TStandardBrowser_AppBrowser(self);
				TCharsetDialogInfo *dialog_item_charset;
				slim_int item_max = SLIM_ARRAYSIZE(cCharsetDialogInfoArray);
				
				/* Set EnCode Param */
				if (in_index < item_max) {
					dialog_item_charset = (TCharsetDialogInfo *)&cCharsetDialogInfoArray[in_index];
				} else {
					SLIM_ASSERT(("List Index Error"));
					return slim_false;
				}
				/* Set New EnCode */
				TAppBrowser_ChangeCurrentI18NConvParam(app, dialog_item_charset->fValue, SLIM_I18N_LANGSET_ANON);
				
				return slim_true;
			}
		default:
			SLIM_ASSERT(slim_false);
			return slim_false;
	}
	
	/* Set Changed item */
	if (TRepository_CollectionReadItem(repository, in_collection, in_item_id, &data)) {
		data.fType = SLIM_PROFILE_TYPE_INTEGER;
		data.fValue.fInteger = (slim_int)dialog_item[in_index].fData;
		if (TRepository_CollectionWriteItem(repository, in_collection, in_item_id, &data)) {
			ret = slim_true;
		} else {
			SLIM_DP(("TStandardBrowser_SetChangedConfiguration(): Failed to write repository."));
		}
	}
	
	return ret;
}

#ifdef SDK_CONFIG_USE_TOUCH_PANEL
#define COMMON_SETTING_DIALOG_MARGIN (4)
#define COMMON_SETTING_DIALOG_BUTTON_MARGIN (7)
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */

static slim_bool
TStandardBrowser_AdjustListDialogStyle(TStandardBrowser self, TWnd in_dialog_wnd, TWnd in_list_wnd, TWnd in_parent, slim_int in_item_count, slim_int in_text_len, slim_int in_item_image_width)
{
	TListCompoStyle *compostyle = slim_nil;
	TRect dialog_r;
	TRect list_r;
	TRect content_r;
	TWave *wave;
	slim_int list_item_height;
	slim_int margin_height = 0;
	slim_int margin_width = 0;
	slim_int margin_text = 0;
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	TWnd button_wnd, label_wnd;
	TRect button_r, label_r;
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */
	
	if (in_dialog_wnd == slim_nil || in_list_wnd == slim_nil) {
		return slim_false;
	}

	wave = TWnd_Wave(in_dialog_wnd);
	TWnd_BoundRect(in_dialog_wnd, &dialog_r);
	TWnd_BoundRect(in_list_wnd, &list_r);
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	button_wnd = TWnd_FindItem(in_dialog_wnd, IDC_MENU_LIST_ITEM_CANCEL, 0);
	TWnd_BoundRect(button_wnd, &button_r);
	label_wnd = TWnd_FindItem(in_dialog_wnd, IDC_MENU_LIST_ITEM_CANCEL_BG, 0);
	TWnd_BoundRect(label_wnd, &label_r);
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */
	
	/* Get Margin Value */
	compostyle = TListCompo_Style(in_list_wnd);
	if (slim_nil != compostyle) {
		margin_height = list_r.fY;
		margin_width = list_r.fX;
		margin_text = (compostyle->fTextMargin[SLIM_EDGE_LEFT] + compostyle->fTextMargin[SLIM_EDGE_RIGHT]);
	}
	
	/* Adjust List & Dialog Height */
	list_item_height = TListCompo_ItemHeight(in_list_wnd);
	if (in_item_count > 0) {
		list_r.fHeight = (list_item_height * (in_item_count));
	}
	/* Adjust List & Dialog Width */
	list_r.fWidth = (STANDARD_CONFIG_SYSTEM_FONT_SIZE * (in_text_len + 1)) / 2 + margin_text + in_item_image_width;
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	if(list_r.fWidth < button_r.fWidth) {
		list_r.fWidth = button_r.fWidth + margin_width * 2;
	}
	dialog_r.fWidth = list_r.fWidth + margin_width * 2;
	button_r.fX = (dialog_r.fWidth / 2) - (button_r.fWidth / 2);
	label_r.fWidth = dialog_r.fWidth - (COMMON_SETTING_DIALOG_MARGIN * 2);
	label_r.fX = (dialog_r.fWidth / 2) - (label_r.fWidth / 2);
	dialog_r.fHeight = list_r.fHeight + button_r.fHeight + margin_height * 2 + COMMON_SETTING_DIALOG_MARGIN * 2 + COMMON_SETTING_DIALOG_BUTTON_MARGIN;
	button_r.fY = list_r.fX + list_r.fHeight + COMMON_SETTING_DIALOG_MARGIN + (COMMON_SETTING_DIALOG_BUTTON_MARGIN / 2) + (COMMON_SETTING_DIALOG_BUTTON_MARGIN % 2);
	label_r.fY = list_r.fX + list_r.fHeight + COMMON_SETTING_DIALOG_MARGIN;
#else /* SDK_CONFIG_USE_TOUCH_PANEL */
	dialog_r.fWidth = list_r.fWidth + margin_width * 2;
	dialog_r.fHeight = list_r.fHeight + margin_height * 2;
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */

	/* Adjust view point */
	if (in_parent && TWnd_IsInstanceOf(in_parent, TWave_ListCompo_ClassHandle(TWnd_Wave(in_parent)))) {
		slim_int height, index;
		index = TListCompo_CurrentSelectedItemIndex(in_parent);
		TWnd_FrameRectX(in_parent, &content_r, TWave_ActiveDesktopWnd(wave));
		height = TListCompo_ItemHeight(in_parent) * index;

		dialog_r.fX = content_r.fX + content_r.fWidth;
		/* if common dialog size over menu size */
		if((dialog_r.fX + list_r.fWidth) > (content_r.fX + (content_r.fWidth * 2))) {
			dialog_r.fX += content_r.fWidth - list_r.fWidth;
		}

		dialog_r.fY = (dialog_r.fHeight + height > content_r.fY + content_r.fHeight)? (content_r.fY + content_r.fHeight) - dialog_r.fHeight: content_r.fY + height;
	}
	
	/* Reflesh Screen */
	TWnd_Reshape(in_dialog_wnd, &dialog_r);
	TWnd_Reshape(in_list_wnd, &list_r);
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	TWnd_Reshape(button_wnd, &button_r);
	TWnd_Reshape(label_wnd, &label_r);
#endif /* SDK_CONFIG_USE_TOUCH_PANEL */

	return slim_true;
}

static slim_bool
TStandardBrowser_CommonSettingGetItemInfo(TStandardBrowser self, slim_int in_id, slim_int *out_items, slim_opaque *out_item, slim_int *out_dialog_id)
{
	/* Set Item Parameter */
	switch (in_id) {
		case BROWSER_MENU_ACTION_RENDERING: /* Change Rendering Method */
			*out_items = SLIM_ARRAYSIZE(cBrowserViewChoiceRenderingItem);
			*out_item = (slim_opaque)cBrowserViewChoiceRenderingItem;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
		case BROWSER_MENU_ACTION_TEXT_SIZE: /* Change Text Size */
			*out_items = SLIM_ARRAYSIZE(cBrowserFontSizeItem);
			*out_item = (slim_opaque)cBrowserFontSizeItem;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
			
		case BROWSER_MENU_ACTION_VIEW_MAG: /* Change View Mag */
			*out_items = SLIM_ARRAYSIZE(cBrowserZoomItem);
			*out_item = (slim_opaque)cBrowserZoomItem;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
		
		case BROWSER_MENU_ACTION_CHARCODE: /* Change Char Code */
			*out_items = SLIM_ARRAYSIZE(cCharsetDialogInfoArray);
			*out_item = (slim_opaque)cCharsetDialogInfoArray;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
			
		case BROWSER_MENU_ACTION_COOKIE: /* Change Cookie Mode */
			*out_items = SLIM_ARRAYSIZE(cBrowserCookieItem);
			*out_item = (slim_opaque)cBrowserCookieItem;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
		
		case BROWSER_MENU_ACTION_AUTO_CONNECTION: /* Change Connection Mode */
			*out_items = SLIM_ARRAYSIZE(cConnectionItem);
			*out_item = (slim_opaque)cConnectionItem;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
			
		case BROWSER_MENU_ACTION_STARTUP: /* Change Start Up Action */
			*out_items = SLIM_ARRAYSIZE(cBrowserStartupItem);
			*out_item = (slim_opaque)cBrowserStartupItem;
			*out_dialog_id = IDD_BR_TOOLBAR_DEFAULT_SUBMENU;
			break;
			
		default:
			SLIM_ASSERT(slim_false);
			return slim_false;
	}
	return slim_true;
}


slim_bool
TStandardBrowser_CommonSettingDialog(TStandardBrowser self, slim_int in_id, TWnd in_parent)
{
	TWave       *wave;
	slim_opaque item = slim_nil;
	TWnd dialog;
	TWnd list_wnd;
	slim_int item_cnt;
	slim_int item_len;
	slim_int items;
	slim_int ret;
	slim_int dialog_id;
	slim_int set_index;
	slim_char* item_char;
	slim_int item_text_len = 0;
	TWWWPixelMap ListIcons[2];
	TListCompoMode *compo_mode;
	slim_int adjust_val = ADJUST_LIST_INDEX;

	wave = TStandardBrowser_Wave(self);

	/* List icons */
	if (!GetPixelMap(IDB_BR_TOOLBAR_SUBMENU_ICON_NORMAL, &ListIcons[0]) ||
		!GetPixelMap(IDB_BR_TOOLBAR_SUBMENU_ICON_SELECTED, &ListIcons[1])) {
		return slim_false;
	}

	/* Make List */
	if (!TStandardBrowser_CommonSettingGetItemInfo(self, in_id, &items, &item, &dialog_id)) {
		return slim_false;
	}
	dialog = DecoDialogCompo_New(dialog_id, TWave_ActiveDesktopWnd(wave));
	if (dialog == slim_nil) {
		return slim_false;
	}
	list_wnd = TWnd_FindItem(dialog, IDC_BUTTON_LIST, 0);
	if (list_wnd == slim_nil) {
		return slim_false;
	}

	if (item) {
		for (item_cnt = 0; item_cnt < items; item_cnt++) {
			item_char = GetText((in_id == BROWSER_MENU_ACTION_CHARCODE)? (((TCharsetDialogInfo *)item)[item_cnt]).fCompoID: (((TDecoPrefDialogItem *)item)[item_cnt]).fCompoID);
			item_len = slim_strlen(item_char);
			if (item_text_len <= item_len) {
				item_text_len = item_len;
			}
			if (TListCompo_AppendItem(list_wnd, item_char, item_len)) {
				TListCompo_SetItemImage(list_wnd, item_cnt, &ListIcons[0]);
				TListCompo_SetItemIndent(list_wnd, item_cnt, ListIcons[0].fWidth + BROWSER_MENU_POPUP_SUBMENU_TEXTMARGIN_LEFT);
			}
		}
	} else {
		SLIM_ASSERT(slim_false);
	}
	/* Set WBP */
	TWnd_SetUserBehaviorProc(dialog, CommonSettingDialog_WBP);
	TWnd_SetUserBehaviorProc(list_wnd, CommonSettingDialog_List_WBP);
	TWnd_SetUserData(list_wnd, (slim_opaque)ListIcons);
	/* no scrollbar */
	compo_mode = TListCompo_Mode(list_wnd);
	compo_mode->fDisableScrollBar = slim_true;
	compo_mode->fCyclicScroll = slim_true;
	TListCompo_SetMode(list_wnd, compo_mode);
	
	/* Set Default Focus & behavior*/
	/* List On */
	TListCompo_SetSelecting(list_wnd, slim_true);
	set_index = TStandardBrowser_AdjustDefaultFocus(self, in_id);
	if (set_index > -1) {
		if (set_index >= adjust_val) {
			set_index = set_index - ADJUST_LIST_INDEX;
			TListCompo_SetCurrentSelectedItem(list_wnd, set_index); /* ToDo:Set default focus item from repository */
			TListCompo_SetItemImage(list_wnd, set_index, &ListIcons[1]);
		}
	} else {
		TListCompo_SetCurrentSelectedItem(list_wnd, 0);
		TListCompo_SetItemImage(list_wnd, 0, &ListIcons[1]);
	}

	/* Adjust dialog show point */
	/* ToDo: Adjust Dialog Size & Point */
	TStandardBrowser_AdjustListDialogStyle(self, dialog, list_wnd, in_parent, items, item_text_len, ListIcons[0].fWidth);

	ret = (slim_int)TWnd_DoModal(dialog);
	
	/* Set changed configuration */
	if (ret >= 0) {
		if (ret >= adjust_val) {
			ret = ret - ADJUST_LIST_INDEX; /* Adjust List Index */
			ret = TStandardBrowser_SetChangedConfiguration(self, dialog, ret, in_id);
		}
	} else {
		SLIM_ASSERT("List Index Error");
	}
	
	/* Delete List items & dialog */
	for (item_cnt = 0; item_cnt < items; item_cnt++) {
		TListCompo_DeleteItem(list_wnd, item_cnt);
	}
	TWnd_Delete(list_wnd);

	/* Delete Dialog */
	TDecoDialogCompo_Delete(dialog);
	
	return ret;
}

slim_bool
TStandardBrowser_OpenViewDetailDialog(TStandardBrowser self)
{
	TWave *wave;
	TRepository *repository;
	TDecoPrefDialogItem *item;
	slim_int result;

	item = (TDecoPrefDialogItem *)cBrowserSettingItem;
	wave = TStandardBrowser_Wave(self);
	repository = TStandardBrowser_Repository(self);
	result = DecoPrefDialog_Show(wave, item, SLIM_ARRAYSIZE(cBrowserSettingItem),  repository, IDD_BR_SETTING, slim_nil, slim_nil);

	return (result == IDOK);
}

static slim_bool
SecurityDialog_WBP(TWnd self, TEvent *in_event)
{
	if (in_event->fID == SLIM_EVENT_ACTION) {
		TStandardBrowser browser;
		TDecoPrefDialog *prefdlg;

		prefdlg = (TDecoPrefDialog *)TWnd_UserData(self);
		SLIM_ASSERT(prefdlg != slim_nil);
		browser = (TStandardBrowser)prefdlg->fUserData;
		SLIM_ASSERT(browser != slim_nil);

		switch (in_event->fKeyCode) {
		case IDC_ROOT_CERT:
			TStandardBrowser_OpenRootCertDialog(browser);
			return slim_true;
		case IDC_CA_CERT:
			TStandardBrowser_OpenCACertDialog(browser);
			return slim_true;
		case IDC_CLIENT_CERT:
			TStandardBrowser_OpenClientCertDialog(browser);
			return slim_true;
		default:
			break;
		}
	}
	return TDecoDialogCompo_DefaultWBP(self, in_event);
}

slim_bool
TStandardBrowser_OpenSecurityDialog(TStandardBrowser self)
{
	TWave       *wave;
	TRepository *repository;
	TDecoPrefDialogItem *item;
	slim_int    result;

	item = (TDecoPrefDialogItem *)&cBrowserSecurityItem;
	wave = TStandardBrowser_Wave(self);
	repository = TStandardBrowser_Repository(self);
	result = DecoPrefDialog_Show(wave, item, SLIM_ARRAYSIZE(cBrowserSecurityItem), repository, IDD_BR_SECURITY, SecurityDialog_WBP, (slim_opaque)self);

	return (result == IDOK);
}

slim_bool
TStandardBrowser_DeleteCookie(TStandardBrowser self)
{
	TWave *wave;
	TAppBrowserClass *app_class;
	slim_bool ret = slim_false;

	wave = TStandardBrowser_Wave(self);
	ret = CommonUtil_ConfirmDialog(wave, GetText(IDS_BR_M_COOKIE_DELETEALL_CONFIRM), MESSAGEBOX_TYPE_OKCANCEL_CANCEL);
	if (ret) {
		app_class = TAppBrowser_Class(TStandardBrowser_AppBrowser(self));
		TBrowserLib_ClearCookie(app_class->fBrowserLib);
		TBrowserLib_SaveCookieEntries(app_class->fBrowserLib);
		CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_COOKIE_DELETEALL_COMPLETE));
	}
	return ret;
}

static slim_bool
CacheDialog_WBP(TWnd self, TEvent *in_event)
{
	if (in_event->fID == SLIM_EVENT_ACTION) {
		if (in_event->fKeyCode == IDC_DELETE_CACHES) {
			TStandardBrowser std_browser;
			TAppBrowser app;
			TDecoPrefDialog *prefdlg;
			TWave *wave;

			prefdlg = (TDecoPrefDialog *)TWnd_UserData(self);
			std_browser = (TStandardBrowser)prefdlg->fUserData;
			SLIM_ASSERT(std_browser != slim_nil); 
			wave =  TStandardBrowser_Wave(std_browser);
			if (CommonUtil_ConfirmDialog(wave, GetText(IDS_BR_M_CACHE_DELETEALL_CONFIRM), MESSAGEBOX_TYPE_OKCANCEL_CANCEL)) {
				app =  TStandardBrowser_AppBrowser(std_browser);
				TBrowserLib_ClearCache(TAppBrowser_BrowserLib(app));
				CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_CACHE_DELETEALL_COMPLETE));
			}
			return slim_true;
		}
	}
	return TDecoDialogCompo_DefaultWBP(self, in_event);
}

slim_bool
TStandardBrowser_OpenCacheDialog(TStandardBrowser self)
{
	TWave       *wave;
	TRepository *repository;
	TDecoPrefDialogItem *item;
	slim_int    result;

	item = (TDecoPrefDialogItem *)&cBrowserCacheItem;
	wave = TStandardBrowser_Wave(self);
	repository = TStandardBrowser_Repository(self);
	result = DecoPrefDialog_Show(wave, item, SLIM_ARRAYSIZE(cBrowserCacheItem), repository, IDD_BR_CACHE, CacheDialog_WBP, (slim_opaque)self);
	return (result == IDOK);
}

static void
ProxyDialog_SetupItems(TWnd self)
{
	TWave *wave;
	TWnd check;
	TWnd item;
	slim_bool do_enable;
	slim_int size;
	slim_int id;
	slim_int i;

	check = TWnd_FindItem(self, IDC_USE_PROXY, 0);
	wave = TWnd_Wave(self);
	SLIM_ASSERT(check);
	SLIM_ASSERT(TWnd_IsInstanceOf(check, TWave_ButtonCompo_ClassHandle(wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX)));
	do_enable = TButtonCompo_IsChecked(check);
	size = SLIM_ARRAYSIZE(cProxyDialogItemsForEnableOrDisable);
	for (i = 0; i < size; i++) {
		id = cProxyDialogItemsForEnableOrDisable[i];
		item = TWnd_FindItem(self, id, 0);
		SLIM_ASSERT(item);
		if (TWnd_IsInstanceOf(item, TWave_LabelCompo_ClassHandle(wave))) {
			TWnd_SetSkinID(item, (do_enable ? DEF_SKIN_LABEL : SKIN_LABEL_DISABLED));
		}
#if 0
		if (TWnd_IsInstanceOf(item, TWave_TextBoxCompo_ClassHandle(wave))) {
			TWnd_SetSkinID(item, (do_enable ? SKIN_TEXTBOX_BROWSER_UI : SKIN_TEXTBOX_BROWSER_UI_DISABLED));
		}
#endif
		if (do_enable) {
			TWnd_Enable(item);
		} else {
			TWnd_Disable(item);
		}
		TWnd_InvalContentRect(item);
		TWnd_InvalFrameRect(item);
	}
}

static slim_bool
ProxyDialog_WBP(TWnd self, TEvent *in_event)
{
	if ((in_event->fID == SLIM_EVENT_SHOW) || (in_event->fID == SLIM_EVENT_ACTION && in_event->fKeyCode == IDC_USE_PROXY)) {
		ProxyDialog_SetupItems(self);
		return slim_true;
	}
	return TDecoDialogCompo_DefaultWBP(self, in_event);
}

slim_bool
TStandardBrowser_OpenProxyDialog(TStandardBrowser self)
{
	TWave       *wave;
	TRepository *repository;
	TDecoPrefDialogItem *item;
	slim_int    result;

	item = (TDecoPrefDialogItem *)&cBrowserProxyItem;
	wave = TStandardBrowser_Wave(self);
	repository = TStandardBrowser_Repository(self);
	result = DecoPrefDialog_Show(wave, item, SLIM_ARRAYSIZE(cBrowserProxyItem), repository, IDD_BR_PROXY, ProxyDialog_WBP, (slim_opaque)slim_nil);

	return (result == IDOK);
}

static slim_bool
WebDataManagerDialog_WBP(TWnd self, TEvent *in_event)
{
	if (in_event->fID == SLIM_EVENT_ACTION) {
		if (in_event->fKeyCode == IDC_DELETE_ALL) {
			TStandardBrowser std_browser;
			iTStandardBrowser* istd_browser;
			TWebDataManager *mngr;
			TWave *wave;

			std_browser = (TStandardBrowser)TWnd_UserData(self);
			SLIM_ASSERT(std_browser != slim_nil); 
			wave = TStandardBrowser_Wave(std_browser);
			istd_browser = TStandardBrowser_Lock(std_browser);
			mngr = istd_browser->fWebDataManager;
			TStandardBrowser_Unlock(std_browser);
			if (CommonUtil_ConfirmDialog(wave, GetText(IDS_BR_M_WEB_DATA_MANAGER_DELETEALL_CONFIRM), MESSAGEBOX_TYPE_OKCANCEL_CANCEL)) {
				TWebDataManager_RemoveAllData(mngr);
				CommonUtil_NotificationDialog(wave, GetText(IDS_BR_M_WEB_DATA_MANAGER_DELETEALL_COMPLETE));
			}
			return slim_true;
		}
	}
	return TDecoDialogCompo_DefaultWBP(self, in_event);
}

slim_bool
TStandardBrowser_OpenWebDataManagerDialog(TStandardBrowser self)
{
	TWave *wave;
	TWnd dialog;
	TWnd item;
	TRepository *repository;
	TRepositoryData data;
	slim_int result;
	slim_bool enabled;
	slim_bool ret = slim_false;

	wave = TStandardBrowser_Wave(self);
	repository = TStandardBrowser_Repository(self);
	dialog = DecoDialogCompo_New(IDD_BR_WEB_DATA_MANAGER, TWave_ActiveDesktopWnd(wave));
	if (dialog == slim_nil) {
		SLIM_DP(("TStandardBrowser_OpenWebDataManagerDialog(): Out of memory."));
		return slim_false;
	}

	if (TRepository_CollectionReadItem(repository, STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_WEB_DATA_MANAGER, &data)
		&& data.fType == SLIM_PROFILE_TYPE_INTEGER) {
		enabled = data.fValue.fInteger;
	} else {
		enabled = slim_false;
	}

	item = TWnd_FindItem(dialog, IDC_ENABLE, 0);
	SLIM_ASSERT(item != slim_nil);
	SLIM_ASSERT(TWnd_IsInstanceOf(item, TWave_ButtonCompo_ClassHandle(wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX)));
	TButtonCompo_SetChecked(item, enabled);

	TWnd_SetUserBehaviorProc(dialog, WebDataManagerDialog_WBP);
	TWnd_SetUserData(dialog, (slim_opaque)self);

	result = (slim_int)TWnd_DoModal(dialog);

	if (result == IDOK) {
		data.fType = SLIM_PROFILE_TYPE_INTEGER;
		data.fValue.fInteger = (slim_int)TButtonCompo_IsChecked(item);
		if (TRepository_CollectionWriteItem(repository, STANDARD_REPOSITORY_COLLECTION_STANDARD, STANDARD_PREF_WEB_DATA_MANAGER, &data)) {
			ret = slim_true;
		} else {
			SLIM_DP(("TStandardBrowser_OpenWebDataManagerDialog(): Failed to write repository."));
		}
	}
	TDecoDialogCompo_Delete(dialog);

	return ret;
}

slim_bool
TStandardBrowser_OpenPageInfoDialog(TStandardBrowser self)
{
	TContent content;
	TString title;
	TString info;
	TWnd dialog;
	TWnd text;
	slim_int result;

	dialog = DecoDialogCompo_New(IDD_BR_PAGEINFO, TWave_ActiveDesktopWnd(TStandardBrowser_Wave(self)));
	if (dialog == slim_nil) {
		SLIM_DP(("TStandardBrowser_OpenPageInfoDialog(): Failed to DecoDialogCompo_New()"));
		return slim_false;
	}

	TAppBrowser_GetContentInfo(TStandardBrowser_AppBrowser(self), &content, &title, slim_nil);
	if (content) {
		/* Title */
		info = String_NewCS(GetText(IDS_BR_I_PAGEINFO_CAPTION_TITLE));
		if (info == slim_nil) {
			goto error_exit;
		}
		if (!TString_AppendCS(info, SLIM_T("  "))) {
			goto error_exit;
		}
		if (title) {
			if (!TString_AppendTS(info, title)) {
				goto error_exit;
			}
		}

		/* URL */
		if (!TString_AppendCS(info, GetText(IDS_BR_I_PAGEINFO_CAPTION_URL))) {
			goto error_exit;
		}
		if (!TString_AppendCS(info, SLIM_T("  "))) {
			goto error_exit;
		}
		if (!TString_AppendFS(info, TContent_URL(content))) {
			goto error_exit;
		}

		/* Type */
		if (!TString_AppendCS(info, GetText(IDS_BR_I_PAGEINFO_CAPTION_TYPE))) {
			goto error_exit;
		}
		if (!TString_AppendCS(info, SLIM_T("  "))) {
			goto error_exit;
		}
		if (!TString_AppendCS(info, MIMEInfo_GetItemName(TContent_ContentType(content)))) {
			goto error_exit;
		}

		/* Date */
		{
			slim_time t;
			slim_date d;
			slim_int len;
			TString date;
			slim_char *format;

			if (!TString_AppendCS(info, GetText(IDS_BR_I_PAGEINFO_CAPTION_DATE))) {
				goto error_exit;
			}

			format = GetText(IDS_BR_I_PAGEINFO_DATE_FORMAT);
			TContent_Time(content, &t);
			slim_time_regiondate(&t, &d);
			len = slim_time_format(slim_nil, 0, format, &d);

			date = String_NewSS(slim_nil, len);
			if (date == slim_nil) {
				goto error_exit;
			}

			slim_time_format(TString_Lock(date), len, format, &d);
			TString_Unlock(date);

			if (!TString_AppendCS(info, SLIM_T("  "))) {
				goto error_exit;
			}
			if (!TString_AppendTS(info, date)) {
				TString_Delete(date);
				goto error_exit;
			}
			TString_Delete(date);
		}

		/* Size */
		{
			slim_char size[12]; /* the longest is "-2147483648" + slim_nil */
			slim_int len;
			slim_int str_len;

			if (!TString_AppendCS(info, GetText(IDS_BR_I_PAGEINFO_CAPTION_SIZE))) {
				goto error_exit;
			}

			len = TContent_ContentLength(content);
			str_len = slim_format_int(size, len);
			size[str_len] = SLIM_C('\0');
			if (!TString_AppendCS(info, SLIM_T("  "))) {
				goto error_exit;
			}
			if (!TString_AppendCS(info, size)) {
				goto error_exit;
			}
		}
	} else {
		info = String_NewCS(GetText(IDS_BR_I_PAGEINFO_NO_CONTENT));
		if (info == slim_nil) {
			goto error_exit;
		}
	}
	text = TWnd_FindItem(dialog, IDC_PAGEINFO, 0);
	SLIM_ASSERT(text);
	SLIM_ASSERT(TWnd_IsInstanceOf(text, TWave_TextBoxCompo_ClassHandle(TStandardBrowser_Wave(self))));
	TTextBoxCompo_SetReadOnly(text, slim_true);
	TTextBoxCompo_SetIgnoreLF(text, slim_false);
	TTextBoxCompo_SetCS(text, TString_Lock(info));
	TString_Unlock(info);
	result = (slim_int)TWnd_DoModal(dialog);

	TString_Delete(info);
	TDecoDialogCompo_Delete(dialog);
	return (result == IDOK);

error_exit:
	SLIM_DP(("TStandardBrowser_OpenPageInfoDialog(): Failed to create information string."));
	if (info) {
		TString_Delete(info);
	}
	return slim_false;
}

static slim_bool
TStandardBrowser_OpenCertDialog(TStandardBrowser self, slim_int in_id)
{
	iTStandardBrowser* iself;
	TBrowserCertDialog certdialog;
	TAppBrowser app;
	TCertList certlist;

	iself = TStandardBrowser_Lock(self);
	certdialog = iself->fCertDialog;
	app = iself->fAppBrowser;
	TStandardBrowser_Unlock(self);

	if (certdialog == slim_nil) {
		return slim_false;
	}

	TAppBrowser_OpenCertDB(app, &certlist);

	if (certlist) {
		TBrowserCertDialog_DoModal(certdialog, certlist, in_id);
		TAppBrowser_CloseCertDB(app, certlist);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TStandardBrowser_OpenServerCertDialog(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TCertInfoDialog dialog;
	TAppBrowser app;
	TCertList certlist;
	slim_int ret;

	iself = TStandardBrowser_Lock(self);
	dialog = iself->fCertInfoDialog;
	app = iself->fAppBrowser;
	TStandardBrowser_Unlock(self);

	if (dialog == slim_nil) {
		return slim_false;
	}

	certlist = TAppBrowser_GetServerCert(app);
	if (certlist == slim_nil) {
		return slim_false;
	}
	ret = TCertInfoDialog_ShowAuthenticationPath(dialog, certlist, IDS_BR_C_SERVERCERTINFO);
	return (ret == IDOK);
}

slim_bool
TStandardBrowser_OpenRootCertDialog(TStandardBrowser self)
{
	return TStandardBrowser_OpenCertDialog(self, CERTDIALOG_CERTTYPE_ROOT);
}

slim_bool
TStandardBrowser_OpenCACertDialog(TStandardBrowser self)
{
	return TStandardBrowser_OpenCertDialog(self, CERTDIALOG_CERTTYPE_CA);
}

slim_bool
TStandardBrowser_OpenClientCertDialog(TStandardBrowser self)
{
	iTStandardBrowser* iself;
	TClientCertDialog certdialog;
	TAppBrowser app;
	TCertList certlist;
	TWave *wave;
	slim_bool ret;

	wave = TStandardBrowser_Wave(self);
	app = TStandardBrowser_AppBrowser(self);
	iself = TStandardBrowser_Lock(self);
	certdialog = iself->fClientCertDialog;
	TStandardBrowser_Unlock(self);

	if (certdialog == slim_nil) {
		return slim_false;
	}

	ret = slim_false;
	TAppBrowser_OpenCertDB(app, &certlist);
	if (certlist) {
		if (TCertList_Sup_CertListItems(certlist, SLIM_CERT_TYPE_CLIENT) == 0) {
			if (CommonUtil_ConfirmDialog(wave, GetText(IDS_BR_M_CLIENTCERT_IMPORT_CONFIRM), MESSAGEBOX_TYPE_OKCANCEL)) {
				TStandardBrowser_ImportClientCert(self, certlist);
				ret =  slim_true;
			}
		} else {
			TClientCertDialog_DoModal(certdialog, certlist);
			ret = slim_true;
		}
	}
	TAppBrowser_CloseCertDB(app, certlist);
	return ret;
}

slim_bool
TStandardBrowser_OpenSearchTextDialog(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	slim_int ret;

	iself = TStandardBrowser_Lock(self);
	ret = TTextSearchDialog_DoModal(iself->fTextSearchDialog);
	TStandardBrowser_Unlock(self);

	return (ret == IDOK);
}

slim_bool
TStandardBrowser_OpenSearchWebDialog(TStandardBrowser self, slim_int in_id)
{
	iTStandardBrowser *iself;
	slim_int ret;

	iself = TStandardBrowser_Lock(self);
	ret = TWebSearchDialog_DoModal(iself->fWebSearchDialog, in_id);
	TStandardBrowser_Unlock(self);

	return (ret != IDCANCEL);
}

slim_bool
TStandardBrowser_OpenTranslateDialog(TStandardBrowser self)
{
	TAppBrowser app;
	iTStandardBrowser *iself;
	slim_int ret = IDCANCEL;
	TURLString url;
	TBrowserWindow	*window;
	TBrowser *browser;


	app = TStandardBrowser_AppBrowser(self);
	browser = TAppBrowser_Browser(app);
	window = TAppBrowser_CurrentWindow(app);

	iself = TStandardBrowser_Lock(self);
	url = TBrowser_WindowMakeRootPaneURL(browser, window);
	if (url) {
		TTranslateDialog_SetURL(iself->fTranslateDialog, url);
		ret = TTranslateDialog_DoModal(iself->fTranslateDialog);
		TURLString_Delete(url);
	}

	TStandardBrowser_Unlock(self);

	return (ret != IDCANCEL);
}

slim_bool
TStandardBrowser_SwitchLineConnection(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TBrowserMenu menu;
	TNetManager *netmngr;
	slim_bool ret;

	iself = TStandardBrowser_Lock(self);
	menu = iself->fBrowserMenu;
	TStandardBrowser_Unlock(self);

	netmngr = TStandardBrowser_NetManager(self);

	ret = slim_false;
	if (TNetManager_IsNetworkAlive(netmngr, slim_nil)){
		if (CommonUtil_ConfirmDialog(TStandardBrowser_Wave(self), GetText(IDS_BR_M_DISCONNECT_LINE), MESSAGEBOX_TYPE_OKCANCEL_CANCEL)) {
			TStandardBrowser_CloseMenu(self);
			TNetManager_Disconnect(netmngr);
			ret = slim_true;
		}
	} else {
		TStandardBrowser_CloseMenu(self);
		ret = TStandardBrowser_DialupConnect(self, netmngr, slim_true);
	}

	if (TBrowserMenu_IsShowing(menu)) {
		TBrowserMenu_Update(menu);
	}

	return ret;
}

slim_bool
TStandardBrowser_OpenBrowserInfoDialog(TStandardBrowser self)
{
	slim_int result;
	TWave *wave;
	TWnd dlg;

	wave = TStandardBrowser_Wave(self);
	dlg = DecoDialogCompo_New(IDD_BR_BROWSERINFO, TWave_ActiveDesktopWnd(wave));
	if (dlg == slim_nil) {
		return slim_false;
	}
	result = (slim_int)TWnd_DoModal(dlg);
	TDecoDialogCompo_Delete(dlg);
	return (result == IDOK);
}

void
TStandardBrowser_OpenNewTab(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	if (TTitleArea_CanCreateNewTab(area)) {
		TStandardBrowser_RolldownScreen(self);
		if (TTitleArea_NewTab(area)) {
			TTitleArea_ActivateLast(area);
		}
	}
}

void
TStandardBrowser_OpenNewTabWithHome(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;
	TURLString home;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	home = TAppBrowser_BrowserPref(TStandardBrowser_AppBrowser(self))->fStartPage;

	if (TTitleArea_CanCreateNewTab(area)) {
		TStandardBrowser_RolldownScreen(self);
		if (TTitleArea_NewTab(area)) {
			TTitleArea_ActivateLast(area);
			if(home) {
				TStandardBrowser_SetLocation(self, TURLString_Lock(home));
				TURLString_Unlock(home);
			}
		}
	}
}

void
TStandardBrowser_OpenToNewTab(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;
	TURLString url;
	TAppBrowser app;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	if (TTitleArea_CanCreateNewTab(area)) {
		app = TStandardBrowser_AppBrowser(self);
		url = TBrowser_Sup_MakeURLOfFocusedAnchor(TAppBrowser_Browser(app), TAppBrowser_CurrentWindow(app));
		if (url) {
			slim_char *url_string;
			TStandardBrowser_RolldownScreen(self);
			if (TTitleArea_NewTab(area)) {
				TTitleArea_ActivateLast(area);
				url_string = TURLString_Lock(url);
				TStandardBrowser_SetLocation(self, url_string);
				TURLString_Unlock(url);
				TURLString_Delete(url);
			}
		}
	}
}

void
TStandardBrowser_ActivateLeftTab(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	TTitleArea_ActivatePrev(area);
}

void
TStandardBrowser_ActivateRightTab(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	TTitleArea_ActivateNext(area);
}

void
TStandardBrowser_CloseTab(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	TTitleArea_DeleteTab(area);
}

void
TStandardBrowser_CloseOtherTab(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TTitleArea area;

	iself = TStandardBrowser_Lock(self);
	area = iself->fTitleArea;
	TStandardBrowser_Unlock(self);

	TTitleArea_DeleteOtherAllTab(area);
	TStandardBrowser_SetCurrentPageToLastPage(self);
}

#if defined(IDC_SCROLL_LEFT) || defined(IDC_SCROLL_RIGHT) || defined(IDC_SCROLL_UP) || defined(IDC_SCROLL_DOWN)
static void
TStandardBrowser_ScrollPane(TStandardBrowser self, slim_int in_dir)
{
	TAppBrowser app;
	TBrowserPane *pane;
	slim_int dx;
	slim_int dy;
	slim_int scroll_amount_x;
	slim_int scroll_amount_y;

	app = TStandardBrowser_AppBrowser(self);
	pane = TAppBrowser_FocusedPane(app);
	scroll_amount_x = 50;	/* Ugh! */
	scroll_amount_y = 50;	/* Ugh! */

	dx = dy = 0;
	switch (in_dir) {
	case SLIM_LEFT:
		dx = -scroll_amount_x;
		break;
	case SLIM_RIGHT:
		dx = scroll_amount_x;
		break;
	case SLIM_UP:
		dy = -scroll_amount_y;
		break;
	case SLIM_DOWN:
		dy = scroll_amount_y;
		break;
	}

	TBrowserLib_PaneScrollBy(TAppBrowser_BrowserLib(app), pane, dx, dy);
}
#endif

slim_bool
TStandardBrowser_ImportClientCert(TStandardBrowser self, TCertList in_list)
{
	TClientCertImportDialog dlg;
	slim_int result;
	slim_int ret;
	slim_bool show_msg;
	slim_bool success;
	slim_int msg_id = NULL_STRING;

	TStandardBrowser_Unlock(self);
	success = slim_false;
	dlg = ClientCertImportDialog_New(self);
	if (dlg == slim_nil) {
		return success;
	}
	ret = TClientCertImportDialog_DoModal(dlg, in_list, &result);
	if (ret == IDOK) {
		show_msg = slim_true;
		switch (result) {
		case SLIM_E_OK:
			msg_id = IDS_BR_M_CLIENTCERTIMPORT_SUCCESS_IMPORT;
			success = slim_true;
			break;
		case SLIM_E_NOMEM:
			msg_id = IDS_BR_M_CLIENTCERTIMPORT_NOMEMORY;
			break;
		case SLIM_E_NOTFOUND:
			msg_id = IDS_BR_M_CLIENTCERTIMPORT_FILE_NOT_FOUND;
			break;
		case SLIM_FILEP_E_OPEN:
			msg_id = IDS_BR_M_CLIENTCERTIMPORT_FILE_OPEN_ERROR;
			break;
		case SLIM_E_GENERIC:
			msg_id = IDS_BR_M_CLIENTCERTIMPORT_GENERIC_ERROR;
			break;
		case SLIM_PX_E_DECODE:
			msg_id = IDS_BR_M_CLIENTCERTIMPORT_DECODE_FAIL;
			break;
		case SLIM_E_INVAL:
			/* user's cancel */
			show_msg = slim_false;
			break;
		case SLIM_PX_E_NEED_PASSWORD:
		case SLIM_PX_E_NEED_CONFIRM:
		default:
			show_msg = slim_false;
			SLIM_ASSERT(slim_false);
			break;
		}
		if (show_msg) {
			CommonUtil_NotificationDialog(TStandardBrowser_Wave(self), GetText(msg_id));
		}
	}
	TClientCertImportDialog_Delete(dlg);
	return success;
}

void
TStandardBrowser_NotificationDialogWithStopScript(TStandardBrowser self, slim_char *in_msg, slim_bool *out_stop)
{
	CommonUtil_NotificationDialogWithCheck(TStandardBrowser_Wave(self), in_msg, GetText(IDS_BR_I_JSDIALOG_STOP), out_stop);
}

slim_bool
TStandardBrowser_ConfirmDialogWithStopScript(TStandardBrowser self, slim_char *in_msg, slim_int in_type, slim_bool *out_stop)
{
	return CommonUtil_ConfirmDialogWithCheck(TStandardBrowser_Wave(self), in_msg, GetText(IDS_BR_I_JSDIALOG_STOP), in_type, out_stop);
}

void
TStandardBrowser_UpdateScrollIndicator(TStandardBrowser self)
{
	iTStandardBrowser *iself;
	TAppBrowser app;
	TBrowserPane *pane;
	slim_int flag;

	app = TStandardBrowser_AppBrowser(self);
	pane = TAppBrowser_FocusedPane(app);
	if (pane == slim_nil) {
		return;
	}
	flag = TBrowser_Sup_PaneIsScrollable(TAppBrowser_Browser(app), pane);

	iself = TStandardBrowser_Lock(self);
	if (iself->fScrollIndicatorLeftIcon) {
		if (flag & (1 << SLIM_LEFT)) {
			TWnd_Enable(iself->fScrollIndicatorLeftIcon);
		} else {
			TWnd_Disable(iself->fScrollIndicatorLeftIcon);
		}
	}
	if (iself->fScrollIndicatorUpIcon) {
		if (flag & (1 << SLIM_UP)) {
			TWnd_Enable(iself->fScrollIndicatorUpIcon);
		} else {
			TWnd_Disable(iself->fScrollIndicatorUpIcon);
		}
	}
	if (iself->fScrollIndicatorRightIcon) {
		if (flag & (1 << SLIM_RIGHT)) {
			TWnd_Enable(iself->fScrollIndicatorRightIcon);
		} else {
			TWnd_Disable(iself->fScrollIndicatorRightIcon);
		}
	}
	if (iself->fScrollIndicatorDownIcon) {
		if (flag & (1 << SLIM_DOWN)) {
			TWnd_Enable(iself->fScrollIndicatorDownIcon);
		} else {
			TWnd_Disable(iself->fScrollIndicatorDownIcon);
		}
	}
	TStandardBrowser_Unlock(self);
}

slim_bool
TStandardBrowser_HandleAction(TStandardBrowser self, slim_int in_id)
{
	iTStandardBrowser *iself;

	iself = TStandardBrowser_Lock(self);
	switch (in_id) {
#ifdef IDC_TOOLBAR_OPEN
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	case IDC_FUNCTION:
#endif
	case IDC_TOOLBAR_OPEN:
		TStandardBrowser_OpenToolBar(self);
		break;
#endif
#ifdef IDC_TOOLBAR_CLOSE
	case IDC_TOOLBAR_CLOSE:
		TStandardBrowser_CloseToolBar(self);
		break;
#endif
#ifdef IDC_HISTORY_BACK
	case IDC_HISTORY_BACK:
		TStandardBrowser_HistoryBack(self);
		break;
#endif
#ifdef IDC_HISTORY_FORWARD
	case IDC_HISTORY_FORWARD:
		TStandardBrowser_HistoryForward(self);
		break;
#endif
#ifdef IDC_PAGE_LOAD
	case IDC_PAGE_LOAD:
		TStandardBrowser_PageLoad(self);
		break;
#endif
#ifdef IDC_GO_HOME
	case IDC_GO_HOME:
		TStandardBrowser_CloseToolBar(self);
		TStandardBrowser_GoHome(self);
		break;
#endif
#ifdef IDC_URL_INPUT
	case IDC_URL_INPUT:
		TStandardBrowser_CloseToolBar(self);
		TStandardBrowser_OpenURLInputDialog(self);
		break;
#endif
#ifdef IDC_BOOKMARKLIST
	case IDC_BOOKMARKLIST:
		TStandardBrowser_CloseToolBar(self);
		TStandardBrowser_OpenBookmark(self);
		break;
#endif
#ifdef IDC_BOOKMARK
	case IDC_BOOKMARK:
		TBookmarkMenu_DoModal(iself->fBookmarkMenu);
		break;
#endif
#ifdef IDC_ADD_BOOKMARK
	case IDC_ADD_BOOKMARK:
		TStandardBrowser_CloseToolBar(self);
		TStandardBrowser_AddBookmark(self);
		break;
#endif
#ifdef IDC_VISIT_HISTORY
	case IDC_VISIT_HISTORY:
		TStandardBrowser_CloseToolBar(self);
		TStandardBrowser_OpenVisitHistory(self);
		break;
#endif
#ifdef IDC_VP
	case IDC_VP:
		TVPMenu_DoModal(iself->fVPMenu);
		break;
#endif
#ifdef IDC_SEARCH
	case IDC_SEARCH:
		TSearchMenu_DoModal(iself->fSearchMenu);
		break;
#endif
#ifdef IDC_MENU_OPEN
	case IDC_MENU_OPEN:
#endif
#ifdef IDF_BROWSER_MENU_OPEN
	case IDF_BROWSER_MENU_OPEN:
#endif
#if defined(IDC_MENU_OPEN) || defined(IDF_BROWSER_MENU_OPEN)
		TStandardBrowser_CloseToolBar(self);
		TStandardBrowser_OpenMenu(self);
		break;
#endif
#ifdef IDC_SSL
	case IDC_SSL:
		if (iself->fIsSecurePage) {
			TStandardBrowser_CloseToolBar(self);
			TStandardBrowser_OpenServerCertDialog(self);
		}
		break;
#endif
#ifdef IDC_CONNECT_STATE
	case IDC_CONNECT_STATE:
		TStandardBrowser_SwitchLineConnection(self);
		break;
#endif
#ifdef IDF_BROWSER_ACTIVATE_LEFT_TAB
	case IDF_BROWSER_ACTIVATE_LEFT_TAB:
		TStandardBrowser_ActivateLeftTab(self);
		break;
#endif
#ifdef IDF_BROWSER_ACTIVATE_RIGHT_TAB
	case IDF_BROWSER_ACTIVATE_RIGHT_TAB:
		TStandardBrowser_ActivateRightTab(self);
		break;
#endif
#ifdef IDF_BROWSER_OPEN_NEW_TAB
	case IDF_BROWSER_OPEN_NEW_TAB:
		TStandardBrowser_OpenNewTabWithHome(self);
		break;
#endif
#ifdef IDF_BROWSER_OPEN_TO_NEW_TAB
	case IDF_BROWSER_OPEN_TO_NEW_TAB:
		TStandardBrowser_OpenToNewTab(self);
		break;
#endif
#ifdef IDF_BROWSER_CLOSE_TAB
	case IDF_BROWSER_CLOSE_TAB:
		TStandardBrowser_CloseTab(self);
		break;
#endif
#ifdef IDF_BROWSER_CLOSE_OTHER_TAB
	case IDF_BROWSER_CLOSE_OTHER_TAB:
		TStandardBrowser_CloseOtherTab(self);
		break;
#endif
#ifdef IDC_SCROLL_LEFT
	case IDC_SCROLL_LEFT:
		TStandardBrowser_ScrollPane(self, SLIM_LEFT);
		break;
#endif
#ifdef IDC_SCROLL_RIGHT
	case IDC_SCROLL_RIGHT:
		TStandardBrowser_ScrollPane(self, SLIM_RIGHT);
		break;
#endif
#ifdef IDC_SCROLL_UP
	case IDC_SCROLL_UP:
		TStandardBrowser_ScrollPane(self, SLIM_UP);
		break;
#endif
#ifdef IDC_SCROLL_DOWN
	case IDC_SCROLL_DOWN:
		TStandardBrowser_ScrollPane(self, SLIM_DOWN);
		break;
#endif
#ifdef IDC_BROWSER_TABMENU
	case IDC_BROWSER_TABMENU:
		TStandardBrowser_CloseToolBar(self);
		if (TTitleArea_TabNum(iself->fTitleArea) > 1){
			TTitleArea_SetSelectMode(iself->fTitleArea, slim_true);
			TTabSelectWnd_DoModal(iself->fTabSelect);
			TTitleArea_SetSelectMode(iself->fTitleArea, slim_false);
			TStandardBrowser_SetFocusToBrowserPane(self);
		}
		break;
#endif
	default:
		SLIM_DP(("TStandardBrowser_HandleAction(): Not handled action: %d", in_id));
		break;
	}

	TStandardBrowser_Unlock(self);
	return slim_true;
}

slim_bool 
TStandardBrowser_EnableVP(TStandardBrowser self, slim_bool in_enable)
{
	TAppBrowser app = slim_nil;
	TBrowser *browser = slim_nil;
	TBrowserWindow *window = slim_nil;
	TBrowserWindow *start = slim_nil;
	TBrowserLib	*brwlib = slim_nil;
	slim_bool ret = slim_false;

	app = TStandardBrowser_AppBrowser(self);
	browser = TAppBrowser_Browser(app);
	window = browser->fBrowserWindowClass.fBrowserWindow;
	if (window) {
		brwlib = TAppBrowser_BrowserLib(app);
		start = window;
		do {
			TBrowserLib_PlateVP_WindowEnableVP(brwlib, window, in_enable);
			TBrowserLib_PlateVP_WindowShowVP(brwlib, window, in_enable);
			window = window->fNext;
		} while (window != start);
		ret = slim_true;
	}

	return ret;
}

void
TStandardBrowser_OpeningMoreTab(TStandardBrowser self, slim_int in_tabcnt)
{
	TTitleArea area;
	TAppBrowser app;
	TRepositoryData data;
	TAppBrowserClass *classe;
	slim_int i;

	app = TStandardBrowser_AppBrowser(self);
	classe = TAppBrowser_Class(app);

	area = TStandardBrowser_Lock(self)->fTitleArea;
	TStandardBrowser_Unlock(self);
		/*in_tabcnt 1-5*/
	if (!TRepository_CollectionReadItem(classe->fRepository, APP_BROWSER_REPOSITORY_COLLECTION, cSLIM_EndTabNum[0], &data)) {
		SLIM_DP(("TStandardBrowser_OpeningMoreTab(): Failed to read repository."));
	}

	TStandardBrowser_SetLocation(self, TString_Lock(data.fValue.fString));
	TURLString_Unlock(data.fValue.fString);
	
	for (i = 1; i < in_tabcnt; i++){
		slim_memset(&data, 0, sizeof(data));

		if (!TRepository_CollectionReadItem(classe->fRepository, APP_BROWSER_REPOSITORY_COLLECTION, cSLIM_EndTabNum[i], &data)) {
			SLIM_DP(("TStandardBrowser_OpeningMoreTab(): Failed to read repository."));
		}

		if (data.fValue.fString && TString_Length(data.fValue.fString)){
			if (TTitleArea_NewTab(area)) {
				TTitleArea_ActivateLast(area);			
				TStandardBrowser_SetLocation(self, TString_Lock(data.fValue.fString));
				TURLString_Unlock(data.fValue.fString);
			}
		}else{
			iTStandardBrowser *iself;
			TURLString home;

			iself = TStandardBrowser_Lock(self);
			area = iself->fTitleArea;
			TStandardBrowser_Unlock(self);

			home = TAppBrowser_BrowserPref(TStandardBrowser_AppBrowser(self))->fStartPage;
			if (TTitleArea_NewTab(area)) {
				TTitleArea_ActivateLast(area);
				if(home) {
					slim_char *c_s;
					c_s = TURLString_Lock(home);
					TStandardBrowser_SetLocation(self, c_s);
					TURLString_Unlock(home);
				}
			}
		}
	}
}
