/*
	stdbrwsr.h
	Copyright(c) 2004-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef STD_BROWSER_H
#define STD_BROWSER_H

#include <sdk/sup/focushdl.h>
#include <sdk/app/browser.h>
#include <sdk/app/urlhist.h>
#include <slim/wave/wave.h>
#include <sdk/app/netmngr.h>

SLIM_BEGIN_C_LINKAGE

/*=====================*/
/* forward declaration */
/*=====================*/
typedef struct iTStandardBrowser_ iTStandardBrowser;
typedef iTStandardBrowser** TStandardBrowser;

typedef struct iTToolBar_ iTToolBar;
typedef iTToolBar** TToolBar;

typedef struct iTBrowserMenu_ iTBrowserMenu;
typedef iTBrowserMenu** TBrowserMenu;

typedef struct iTTitleArea_ iTTitleArea;
typedef iTTitleArea** TTitleArea;

typedef struct iTBookmarkDialog_ iTBookmarkDialog;
typedef iTBookmarkDialog** TBookmarkDialog;

typedef struct iTPageMemoDialog_ iTPageMemoDialog;
typedef iTPageMemoDialog** TPageMemoDialog;

typedef struct iTCertInfoDialog_ iTCertInfoDialog;
typedef iTCertInfoDialog** TCertInfoDialog;

typedef struct iTClientCertImportDialog_ iTClientCertImportDialog;
typedef iTClientCertImportDialog** TClientCertImportDialog;

typedef struct iTBrowserCertDialog_ iTBrowserCertDialog;
typedef iTBrowserCertDialog** TBrowserCertDialog;

typedef struct iTClientCertDialog_ iTClientCertDialog;
typedef iTClientCertDialog** TClientCertDialog;

typedef struct iTClientCertSelectDialog_ iTClientCertSelectDialog;
typedef iTClientCertSelectDialog** TClientCertSelectDialog;

typedef struct iTURLHistoryDialog_ iTURLHistoryDialog;
typedef iTURLHistoryDialog** TURLHistoryDialog;

typedef struct iTDownloadDialog_ iTDownloadDialog;
typedef iTDownloadDialog** TDownloadDialog;

typedef struct iTEnterURLDialog_ iTEnterURLDialog;
typedef iTEnterURLDialog** TEnterURLDialog;

typedef struct iTVisitHistoryDialog_ iTVisitHistoryDialog;
typedef iTVisitHistoryDialog** TVisitHistoryDialog;

typedef struct iTTextSearchDialog_ iTTextSearchDialog;
typedef iTTextSearchDialog** TTextSearchDialog;

typedef struct iTWebSearchDialog_ iTWebSearchDialog;
typedef iTWebSearchDialog** TWebSearchDialog;

typedef struct iTTranslateDialog_ iTTranslateDialog;
typedef iTTranslateDialog** TTranslateDialog;

typedef struct iTJSAlertDialog_ iTJSAlertDialog;
typedef iTJSAlertDialog** TJSAlertDialog;

typedef struct iTJSConfirmDialog_ iTJSConfirmDialog;
typedef iTJSConfirmDialog** TJSConfirmDialog;

typedef struct iTJSPromptDialog_ iTJSPromptDialog;
typedef iTJSPromptDialog** TJSPromptDialog;

typedef struct iTVPMenu_ iTVPMenu;
typedef iTVPMenu** TVPMenu;

typedef struct iTBookmarkMenu_ iTBookmarkMenu;
typedef iTBookmarkMenu** TBookmarkMenu;

/* misc parts */
typedef slim_handle TTabSelectWnd;

struct iTStandardBrowser_ {
	TAppBrowser fAppBrowser;
	TURLHistory fURLHistory;
	TSupFocusHandler fFocusHandler;
#ifdef SDK_CONFIG_USE_TABINDEX
	TFocusHandler fFocusHandlerForTabFocus;
#endif
	TFocusHandler fScrollHandler;
	TQueryFormatter fWebSearchFormatter;
	TQueryFormatter fTranslationFormatter;
	TWebDataManager *fWebDataManager;
	TDialogTemplate *fDialogTemplate;
	TDialogTemplate *fDmyDialogTemplate;
	TWWWPixelMap *fWebDataNewInputImage;

	TToolBar fToolBar;
	TBrowserMenu fBrowserMenu;
	TTitleArea fTitleArea;
	TBookmarkDialog fBookmarkDialog;
	TURLHistoryDialog fURLHistoryDialog;
	TPageMemoDialog fPageMemoDialog;
	TBrowserCertDialog fCertDialog;
	TClientCertDialog fClientCertDialog;
	TCertInfoDialog fCertInfoDialog;
	TClientCertSelectDialog fClientCertSelectDialog;
	TVisitHistoryDialog fVisitHistoryDialog;
	TEnterURLDialog fEnterURLDialog;
	TTextSearchDialog fTextSearchDialog;
	TWebSearchDialog fWebSearchDialog;
	TTranslateDialog fTranslateDialog;
	TDownloadDialog fDownloadDialog;
	
	TWnd fTabMenuButton;
	TWnd fBackButton;
	TWnd fForwardButton;
	TWnd fPageLoadButton;
	TWnd fHomeButton;
	TWnd fURLButton;
	TWnd fBookmarkButton;
	TWnd fAddBookmarkButton;
	TWnd fHistoryButton;
	TWnd fVPOnButton;
	TWnd fSearchButton;
	TWnd fMenuButton;
	TWnd fURLTextBox;
	TWnd fConnectionIcon;
	TWnd fConnectStateIcon;
	TWnd fSSLIcon;
	TWnd fToolBarIcon;
	TWnd fURLJumpIcon;
	TWnd fURLHistoryIcon;
	TWnd fScrollIndicatorLeftIcon;
	TWnd fScrollIndicatorUpIcon;
	TWnd fScrollIndicatorDownIcon;
	TWnd fScrollIndicatorRightIcon;

	TWnd fVPMenu;
	TWnd fBookmarkMenu;
	TWnd fSearchMenu;
	slim_handle fTabSelect;
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
	TWnd fFuncButton;
#endif
	slim_bool fIsDocStarted;
	slim_bool fIsSecurePage;
	TRect fContentAreaRect;
	slim_bool fIsForDownload;
	TWWWPixelMap	fTilePixelMap;
	slim_opaque fTpluginMgr;
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	TPtrList	fWindow3PNList;
#endif
};

/*----------------------*/
/* browser class method */
/*----------------------*/
TStandardBrowser StandardBrowser_New(TAppBrowser in_app);
void			StandardBrowser_EventTidyProc(TApplicationClass *in_class, TApplicationEvent *in_event);
slim_bool	StandardBrowser_EventProc(TAppBrowser in_app, TApplicationEvent *in_event);
slim_int StandardBrowser_CommandProc(slim_opaque in_user_data, TBrowserCommand *in_cmd, TBrowserReply *inout_reply);
/*-------------------------*/
/* browser instance method */
/*-------------------------*/
#define		TStandardBrowser_Lock(self) ((iTStandardBrowser *)slim_handle_lock((slim_handle)self))
#define		TStandardBrowser_Unlock(self) slim_handle_unlock((slim_handle)self)
#define		TStandardBrowser_Locate(self) ((iTStandardBrowser *)slim_handle_locate((slim_handle)self))
#define		TStandardBrowser_Unlocate(self) slim_handle_unlocate((slim_handle)self)
slim_bool	TStandardBrowser_Initialize(TStandardBrowser self, TAppBrowser in_app);
slim_bool	TStandardBrowser_Start(TStandardBrowser self);
slim_bool	TStandardBrowser_Stop(TStandardBrowser self);
slim_bool	TStandardBrowser_Finalize(TStandardBrowser self);
void		TStandardBrowser_Tidy(TStandardBrowser self);
void		TStandardBrowser_Delete(TStandardBrowser self);
slim_bool	TStandardBrowser_HandleAction(TStandardBrowser self, slim_int in_id);
void		TStandardBrowser_SetFocusToBrowser(TStandardBrowser self);
void		TStandardBrowser_OpenToolBar(TStandardBrowser self);
void		TStandardBrowser_CloseToolBar(TStandardBrowser self);
void		TStandardBrowser_CloseMenu(TStandardBrowser self);
slim_bool	TStandardBrowser_Exit(TStandardBrowser self);
void		TStandardBrowser_HistoryBackForward(TStandardBrowser self, slim_int in_move);
#define		TStandardBrowser_HistoryBack(self) TStandardBrowser_HistoryBackForward(self, -1)
#define		TStandardBrowser_HistoryForward(self) TStandardBrowser_HistoryBackForward(self, 1)
void		TStandardBrowser_GoHome(TStandardBrowser self);
void		TStandardBrowser_GoStart(TStandardBrowser self);
void		TStandardBrowser_PageLoad(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenURLInputDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenBookmark(TStandardBrowser self);
slim_bool	TStandardBrowser_AddBookmark(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenVisitHistory(TStandardBrowser self);
void		TStandardBrowser_OpenMenu(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenPageMemo(TStandardBrowser self);
slim_bool	TStandardBrowser_SetCurrentPageToHomePage(TStandardBrowser self);
slim_bool	TStandardBrowser_SetCurrentPageToLastPage(TStandardBrowser self);
slim_bool	TStandardBrowser_SaveCurrentPageAsPageMemo(TStandardBrowser self);
slim_int	TStandardBrowser_SaveLinkTarget(TStandardBrowser self);

slim_bool	TStandardBrowser_CommonSettingDialog(TStandardBrowser self, slim_int in_id, TWnd in_parent);
#ifdef SDK_CONFIG_USE_TOUCH_PANEL
slim_bool	TStandardBrowser_CommonSettingDialogWithCancel(TStandardBrowser self, slim_int in_id, TWnd in_parent);
#endif
slim_bool	TStandardBrowser_DeleteCookie(TStandardBrowser self);

slim_bool	TStandardBrowser_OpenViewDetailDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenStartupDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenSecurityDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenCacheDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenProxyDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenWebDataManagerDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenPageInfoDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenServerCertDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenSearchTextDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenSearchWebDialog(TStandardBrowser self, slim_int in_id);
slim_bool	TStandardBrowser_OpenTranslateDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_SwitchLineConnection(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenBrowserInfoDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenRootCertDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenCACertDialog(TStandardBrowser self);
slim_bool	TStandardBrowser_OpenClientCertDialog(TStandardBrowser self);
#define		TStandardBrowser_SetLocation(self, in_url) TAppBrowser_SetLocation(TStandardBrowser_AppBrowser(self), in_url)
void		TStandardBrowser_OpenNewTab(TStandardBrowser self);
void		TStandardBrowser_OpenNewTabWithHome(TStandardBrowser self);
void		TStandardBrowser_OpenToNewTab(TStandardBrowser self);
void		TStandardBrowser_OpeningMoreTab(TStandardBrowser self,slim_int in_tabcnt);
void		TStandardBrowser_ActivateLeftTab(TStandardBrowser self);
void		TStandardBrowser_ActivateRightTab(TStandardBrowser self);
void		TStandardBrowser_CloseTab(TStandardBrowser self);
void		TStandardBrowser_CloseOtherTab(TStandardBrowser self);
void		TStandardBrowser_SetFocusToBrowserPane(TStandardBrowser self);
slim_bool   TStandardBrowser_SearchText(TStandardBrowser self, TString in_string, slim_int in_charset, slim_int in_flag);
void		TStandardBrowser_SearchWeb(TStandardBrowser self, TString in_string, TQueryFormatter *in_fmt, TQueryFormatIterator *in_itr, slim_bool in_open_new_tab);
void		TStandardBrowser_TranslateCurrentPage(TStandardBrowser self, TURLString in_url, TQueryFormatter *in_fmt, TQueryFormatIterator *in_itr, slim_bool in_open_new_tab);
slim_bool   TStandardBrowser_DialupConnect(TStandardBrowser self, TNetManager *in_netmngr, slim_bool in_by_hand);
#define		TStandardBrowser_ReadPageSaveInfo(self, in_info) TAppBrowser_ReadPageSaveInfo(TStandardBrowser_AppBrowser(self), in_info);
#define		TStandardBrowser_IsNetworkAlive(self) TNetManager_IsNetworkAlive(TStandardBrowser_NetManager(self), slim_nil)
slim_bool	TStandardBrowser_ImportClientCert(TStandardBrowser self, TCertList in_list);
void		TStandardBrowser_UpdateToolBar(TStandardBrowser self);
void		TStandardBrowser_UpdateBackForwardButton(TStandardBrowser self);
void		TStandardBrowser_UpdateTabMenuButton(TStandardBrowser self);
void		TStandardBrowser_SetDocState(TStandardBrowser self, slim_bool in_start);
void		TStandardBrowser_SetConnectionState(TStandardBrowser self, slim_bool in_connecting);
void		TStandardBrowser_NotificationDialogWithStopScript(TStandardBrowser self, slim_char *in_msg, slim_bool *out_stop);
slim_bool	TStandardBrowser_ConfirmDialogWithStopScript(TStandardBrowser self, slim_char *in_msg, slim_int type, slim_bool *out_stop);
void		TStandardBrowser_UpdateScrollIndicator(TStandardBrowser self);
slim_bool	TStandardBrowser_EnableVP(TStandardBrowser self, slim_bool in_enable);

void		StandardBrowser_BrowserlibSetCallBacks(TBrowserLibCallBacks *callbacks);
void		TStandardBrowser_UpdatePorgressInfo(TStandardBrowser self);

/* getter method */
TAppBrowser	TStandardBrowser_AppBrowser(TStandardBrowser self);
void		TStandardBrowser_ContentAreaRect(TStandardBrowser self, TRect *out_rect);
#define		TStandardBrowser_ApplicationManager(self) TApplication_ApplicationManager(TStandardBrowser_AppBrowser(self))
#define		TStandardBrowser_NetManager(self) ((TNetManager *)TApplicationManager_NetManager(TStandardBrowser_ApplicationManager(self)))
#define		TStandardBrowser_Wave(self) ((TWave *)TApplicationManager_WindowSystem(TStandardBrowser_ApplicationManager(self)))
#define		TStandardBrowser_FrameWnd(self) ((TWnd)TAppBrowser_FrameWindow(TStandardBrowser_AppBrowser(self)))
#define		TStandardBrowser_ViewWnd(self) ((TWnd)TAppBrowser_ViewWindow(TStandardBrowser_AppBrowser(self)))
#define		TStandardBrowser_Repository(self) ((TRepository *)TApplicationManager_Repository(TStandardBrowser_ApplicationManager(self)))
#define		TStandardBrowser_StartPage(self) (TAppBrowser_BrowserPref(TStandardBrowser_AppBrowser(self))->fStartPage)

SLIM_API TURLString TBrowser_PaneMakeURL(TBrowser *self, TBrowserPane *in_pane);
SLIM_API TURLString TBrowser_WindowMakeRootPaneURL(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowHistoryCanBackForw(TBrowser *self, TBrowserWindow *in_window, slim_int in_n, TURLString *out_url, TString *out_title, slim_int *out_charset);
SLIM_API TURLString TBrowser_PaneMakeI18NURL(TBrowser *self, TBrowserPane *in_pane, slim_int *out_charset);

SLIM_END_C_LINKAGE

#endif /* STD_BROWSER_H */
