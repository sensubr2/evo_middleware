/*
	eblcommandhandler.c
	Copyright(c) 2005-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"

#ifdef STB_PATCHES_138
#include "eblhistorymanager.h"
#endif /* STB_PATCHES_138 */

#include "ebldownloader.h"
#include "eblschememanager.h"
#include "eblsettingsmanager.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include <libwww/dom/slim_dom_ext_private.h>
#include <slim/sup/supplug.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#endif

#ifdef STB_PATCHES_141
#ifdef USE_TIMING
extern void getDOCDONE(slim_char *state);
extern void getSETLOCATION();
#endif
#endif /*STB_PATCHES_141*/

/*
 *	Forward Declarations
 */
void TBrowserCommand_Finalize(TBrowserCommand *self);
void EBL_progress(hEBL self);

#ifdef STB_PATCHES_100
#ifdef EBL_USE_HISTORY_MANAGER
static void EBL_coreCommandhander_deleteLastHistoryItem(hEBL self)
{
	sEBL			*iself = slim_nil;
	sEZCategory*		iCategories;
	sEBLookmarkManager	*ibookmarkManager = slim_nil;
	hEZHistoryItem		item;
	sEZHistoryItem		*iitem;		
	slim_pix			pix;
	slim_char			*tmpURL = slim_nil;
	slim_char			*tmpCustomValueOne = slim_nil;
	slim_char			*tmpTitle = slim_nil;

	iself = slim_handle_lock(self);
	ibookmarkManager = slim_handle_lock(iself->fBookmarkManager);
	iCategories = slim_handle_lock(ibookmarkManager->fCategories);
						
	if (
		((ibookmarkManager->fMaxNumberOfHistoryItems > 0) &&
		 (ibookmarkManager->fCurrentNumberOfHistoryItems > 
		   ibookmarkManager->fMaxNumberOfHistoryItems))

		   ||

		 ((ibookmarkManager->fMaxNumberOfBookmarks > 0) &&
		  (ibookmarkManager->fCurrentNumberOfBookmarks >
		   ibookmarkManager->fMaxNumberOfBookmarks))				   
		)
	{
		/* callback: historyitem will be deleted */
		if (iself->historyproc != slim_nil)
		{
			pix = EBLList_last(&iCategories[0].fBookmarks);

			if (pix != 0)
			{
				EBLList_getItem(&iCategories[0].fBookmarks, pix, &item);
				iitem = slim_handle_lock(item);

				if (iitem->fURL)
				{
					tmpURL = TString_Lock(iitem->fURL);
				}
				if (iitem->fTitle)
				{
					tmpTitle = TString_Lock(iitem->fTitle);
				}
				if (iitem->fCustomValueOne)
				{
					tmpCustomValueOne = TString_Lock(iitem->fCustomValueOne);
				}

				/* Inform UI that an history item has been deleted */
				(iself->historyproc)(self, iself->historyproc_arg, tmpURL, tmpTitle,
									 tmpCustomValueOne);

				if (iitem->fURL)
				{
					TString_Unlock(iitem->fURL);
				}
				if (iitem->fTitle)
				{
					TString_Unlock(iitem->fTitle);
				}
				if (iitem->fCustomValueOne)
				{
					TString_Unlock(iitem->fCustomValueOne);
				}
				slim_handle_unlock(item);
			}

			slim_handle_unlock(ibookmarkManager->fCategories);
		}

		/* max number of historyitems reached, delete last one */
		EBLHistoryManager_deleteHistoryItem
			(iself->fHistoryManager, (slim_int)EBLList_last(&iCategories[0].fBookmarks));
	}

	slim_handle_unlock(ibookmarkManager->fCategories);
	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);
}

static slim_bool EBL_coreCommandHandler_addHistoryItem(hEBL self, hEZPanel panel,
													   TBrowserCommand *in_cmd, TURLString url,
													   TString title)
{
	sEBL			*iself = slim_nil;
	slim_int			retval = 0;
	slim_char			*tmpTitle = slim_nil;
	slim_bool			uiinteraction = slim_false;

	if (in_cmd->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCDONE)
	{
	if (url)
	{
		iself = slim_handle_lock(self);

		retval = EBLHistoryManager_CheckAlreadyInserted(iself->fBookmarkManager,
															TURLString_Lock(url));
		if (retval < 0)
		{
			if (title)
			{
				tmpTitle = TString_Lock(title);
			}
	
			retval = EBLHistoryManager_addHistory(iself->fBookmarkManager,
												  TURLString_Lock(url),
												  tmpTitle, slim_nil,
												  slim_false);

			/* delete last history item, if max has already been reached */
			EBL_coreCommandhander_deleteLastHistoryItem(self);

			EBLPanel_setHistoryBookmarkID(panel, retval, slim_false);

			if (title)
			{
				TString_Unlock(title);
			}

			TURLString_Unlock(url);
		}
		else
		{
			EBLPanel_setHistoryBookmarkID(panel, retval, slim_true);
		}

#ifdef EBL_USE_SECUREFILE_MANAGER
		if (retval > 0)
		{
			EBLHistoryManager_saveFile((hEZHistoryManager)(iself->fBookmarkManager));
		}
#endif /* EBL_USE_SECUREFILE_MANAGER */
		uiinteraction = slim_true;
		slim_handle_unlock(self);
	}
	}

	return uiinteraction;
}
#endif /* EBL_USE_HISTORY_MANAGER */
#endif /* STB_PATCHES_100 */


/*
 *	Static Functions
 */
static void* EBL_getCallbackArg(hEBL self)
{
	sEBL* iself;
	void* ret;

	iself = slim_handle_lock(self);
	ret = iself->callback_arg;
	slim_handle_unlock(self);

	return ret;
}

void EBL_sendUIEvent(hEBL self,hEBLPanel in_panel, sEBLUIEvent *in_uievent)
{
	EBL_onUIUpdateType		uiproc = 0;

	if (in_panel)
	{
		in_uievent->fPanelIndex = EBLPanel_getPanelIndex(in_panel);
		in_uievent->fPanel = in_panel;

		uiproc = EBL_getUIControlProc(self);

		if (uiproc)
		{
			/* Call UI Update Callback Function */
			(*uiproc)(self, EBL_getUIControlProcArg(self), in_uievent);
		}
	}
}

#ifdef STB_PATCHES_135
extern slim_bool bg_drawn;
#endif /* STB_PATCHES_135 */


#ifdef SLIM_CONFIG_USE_HBBTV

void enableAllKeySets(TOIPFAppMgr appmgr)
{
	TOIPFApp*		app;
	iTOIPFAppMgr*	iself = slim_nil;
	TListVisit		visit;
	slim_int		keySet;
	TSpecList		*apps = slim_nil;
	
	iself = (iTOIPFAppMgr*) slim_handle_lock(appmgr);
	
	apps = &(iself->fApps);

	if (!TSpecList_BeginVisit(apps, slim_pix_nil, &visit))
	{
		slim_handle_unlock(appmgr);
		return;
	}

	app = (TOIPFApp*) TSpecList_VisitFirst(apps, &visit);
	if (app != slim_nil) {
		keySet = app->fCurrentKeySet;
		app->fCurrentKeySet = HBBTV_KEYSET_DEFAULT_BROADCAST_INDEPENDENT;
		OIPFApplicationManager_UpdateGlobalCurrentKeySet(appmgr);
		app->fCurrentKeySet = keySet;
	}
	
	TSpecList_EndVisit(apps, &visit);
	
	slim_handle_unlock(appmgr);
}
#endif /* SLIM_CONFIG_USE_HBBTV */


static slim_int EBL_coreCommandHandler_Default(hEBL self,
										   TBrowserCommandHandler *in_self,
										   TBrowserCommand *in_cmd,
										   TBrowserReply *in_reply)
{
	sEBLUIEvent				uievent;
	sEBL					*iself = slim_nil;
	sEBLSettingsManager			*isettings = slim_nil;
	hEBLPanel					panel = 0;
	sEBLPanel					*ipanel = slim_nil;
	TString				fURL = 0;
	TString					fTitle = 0;
	slim_bool				ret = slim_false;
	slim_int				procret = EBL_E_MSG_DEFAULT;
	EBL_onCommandType			proc;
	TBrowser* iBrowser;
	slim_int err, mode;

	slim_memset(&uievent,0,sizeof(uievent));
	
	switch (in_cmd->fCommandID)
	{
		case SLIM_BRCOMMAND_NOTIFY_WINDOW_PROGRESSINFO:
		{
			panel = EBL_findPanelBW(self, in_cmd->u.WindowProgressInfo.fWindow);

			if (panel)
			{
				/* Sending progress information in percent*/
				uievent.fID = EBL_E_UI_PANEL_PERCENTAGE;
				uievent.u.fPercentage = 0;
				if (in_cmd->u.WindowProgressInfo.fInfo.fPercent > 0)
				{
					uievent.u.fPercentage = in_cmd->u.WindowProgressInfo.fInfo.fPercent;
				}
				ipanel = slim_handle_lock(panel);
				ipanel->currentProgress = uievent.u.fPercentage;
				ipanel->fPaneFirstOpen = slim_false;
				slim_handle_unlock(panel);
				
				EBL_sendUIEvent(self, panel, &uievent);
				
				iself = slim_handle_lock(self);
				if (iself->fUpdateURLTitle)
				{
					/* Sending URL and title */
					slim_memset(&uievent, 0, sizeof(sEBLUIEvent));
					uievent.fID = EBL_E_UI_PANEL_TITLE_URL;

					fTitle = TBrowser_WindowMakeRootPaneTitle(iself->browserLib->fBrowser,
															  in_cmd->u.WindowProgressInfo.fWindow);
					
					iBrowser = EBL_getBrowser(self);
					mode = iBrowser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
					err = TBrowser_PaneMakeURLReadableString(iBrowser, TBrowserWindow_RootPane( in_cmd->u.WindowProgressInfo.fWindow),
						LangSetInfo_GetArchCharSet(iBrowser->fPref.fI18NArchLangSet), mode, &fURL);

					/*fURL = TBrowser_WindowMakeRootPaneURL(iself->browserLib->fBrowser,
														  in_cmd->u.WindowProgressInfo.fWindow);*/
					if (fURL)
					{
						uievent.u.fURLTitle.url = TString_Lock(fURL);
					}
					if (fTitle)
					{
						uievent.u.fURLTitle.title = TString_Lock(fTitle);
					}
					EBL_sendUIEvent(self, panel, &uievent);

					iself->fUpdateURLTitle = slim_false;

					if (fURL)
					{
						TString_Unlock(fURL);
						TString_Delete(fURL);
						fURL = 0;
					}
					if (fTitle)
					{
						TString_Unlock(fTitle);
						TString_Delete(fTitle);
						fTitle = 0;
					}
				}

				slim_handle_unlock(self);
			}

			break;
		}
		case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
		{
			panel = EBL_findPanelBW(self, in_cmd->u.WindowState.fWindow);

			if (in_cmd->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCDONE && panel)
			{
#ifdef STB_PATCHES_141
#ifdef USE_TIMING
getDOCDONE(SLIM_T("3"));
#endif
#endif /*STB_PATCHES_141*/
				TURLString url;
				hEBLPanel current_panel;

				iself = slim_handle_lock(self);
				ipanel = slim_handle_lock(panel);

				if(ipanel->bw->fRootPane->fContent)
				{
					url = TContent_URL(ipanel->bw->fRootPane->fContent);
				}
				else
				{
					url = slim_nil;
				}

				if (slim_nil != url)
				{
					slim_memset(&uievent, 0, sizeof(sEBLUIEvent));
					uievent.fID = EBL_E_UI_PANEL_TITLE_URL;
					uievent.u.fURLTitle.url = TURLString_Lock(url);

					fTitle = TBrowser_WindowMakeRootPaneTitle(iself->browserLib->fBrowser, in_cmd->u.WindowProgressInfo.fWindow);
					if (fTitle)
					{
						uievent.u.fURLTitle.title = TString_Lock(fTitle);
					}

					EBL_sendUIEvent(self, panel, &uievent);

					if (fTitle)
					{
						TString_Unlock(fTitle);
						TString_Delete(fTitle);
						fTitle = 0;
					}
					TURLString_Unlock(url);
				}

				slim_handle_unlock(panel);

				/* update buttons after loading a page */
				current_panel = iself->currentpanel;
				if (current_panel != panel)
				{
					EBLPanel_updateButtons(current_panel);
					current_panel = slim_nil;
				}
				else
				{
					EBLPanel_updateButtons(panel);
				}

#ifdef STB_PATCHES_138
#ifdef EZB_USE_HISTORY_MANAGER
			/* if historymanager is used, add new history item */
				fTitle = TBrowser_WindowMakeRootPaneTitle
						 (iself->browserLib->fBrowser,
						  in_cmd->u.WindowState.fWindow);
				fURL = TBrowser_WindowMakeRootPaneURL
					   (iself->browserLib->fBrowser,
						in_cmd->u.WindowState.fWindow);
				EBL_coreCommandHandler_addHistoryItem(self, panel,
														in_cmd, fURL, fTitle);
#endif /*EZB_USE_HISTORY_MANAGER*/
#endif /*STB_PATCHES_138*/

				slim_handle_unlock(self);
#ifdef SLIM_CONFIG_USE_HBBTV
#ifndef STB_PATCHES_228
				OIPFApplicationManager_SetAppLoadStatus((TOIPFAppMgr)EBL_getAppMgr(self), in_cmd->u.WindowState.fWindow, slim_true);
#else
				OIPFApplicationManager_SetAppLoadStatus((TOIPFAppMgr)EBL_getAppMgr(self), in_cmd->u.WindowState.fWindow, slim_true, slim_false);
#endif /* STB_PATCHES_228 */
#endif /* SLIM_CONFIG_USE_HBBTV */
			}

#ifdef SLIM_CONFIG_USE_PLATE

			/* Workaround - close drop box list before opening a new URL,
			   because of rendering problems */
			/*
			if (in_cmd->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCSTART && panel)
			{
				TPL *context;
				context = (TPL *)TBrowserWindow_GetPWSContext(in_cmd->u.WindowState.fWindow)->fImplementation;
				TPL_CloseDropDownList(context);
			}
			*/
#endif

			break;
		}
		case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
		{
			if (in_cmd->u.PaneState.fState == SLIM_BROWSER_PANESTATE_DOCCHANGE)
			{
				panel = EBL_findPanelBW(self, in_cmd->u.PaneState.fWindow);

				if (panel)
				{
					EBLPanel_updateButtons(panel);
					ipanel = slim_handle_lock(panel);
					if(!ipanel->fPaneFirstOpen)
					{
						/* Update URL and title within next
					   SLIM_BRCOMMAND_NOTIFY_WINDOW_PROGRESSINFO */
						iself = slim_handle_lock(self);
						iself->fUpdateURLTitle = slim_true;
						slim_handle_unlock(self);
					}
					slim_handle_unlock(panel);
				}
			}
			break;
		}
		case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		{
			/* By default reply.uSetLocation.fDoRequestContent is slim_true */
			panel = EBL_findPanelBW(self,
						TBrowserPane_BrowserWindow(in_cmd->u.SetLocation.fBrowserPane));
			ipanel = slim_handle_lock(panel);
			iself = slim_handle_lock(self);

#ifdef SLIM_CONFIG_USE_HBBTV
			{
			hEBL ebl = EBLPanel_getEBLInstance(panel);
			TOIPFAppMgr appmgr = (TOIPFAppMgr)EBL_getAppMgr(ebl);
			enableAllKeySets(appmgr);
			}
#endif /* SLIM_CONFIG_USE_HBBTV */

			ipanel->currentProgress = 0;
			ipanel->fAlreadySthOpened = slim_true;
			EBLPanel_updateButtons(iself->currentpanel);
#ifdef STB_PATCHES_135
			bg_drawn = slim_false;
#endif /* STB_PATCHES_135 */

#ifdef EBL_USE_SCHEMEMANAGER
			if (iself->fSchemeManager)
			{
				ret = EBLSchemeManager_coreCommandHandler(in_self, in_cmd,
														  in_reply);
			}
#endif
			if (ret == slim_false)
			{
				in_reply->uSetLocation.fDoRequestContent = slim_true; 

#ifdef EBL_USE_WEBDATA_MANAGER
				TWebDataManager_RegisterFormDataFromCommand(&iself->fWebDataManager, in_cmd);
#endif
			}
			slim_handle_unlock(self);
			slim_handle_unlock(panel);
#ifdef EBL_USE_JAVASCRIPT_EXT
			iself->browserLib->fBrowser->fBrowserPane->fJsExtStarted = slim_false;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				in_reply->uSetLocation.fDoRequestContent = in_reply->uSetLocation.fDoRequestContent 
					&& TOIPFApplicationManager_CheckSetLocation(EBL_getAppMgr(self), in_cmd->u.SetLocation.fBrowserPane, in_cmd->u.SetLocation.fContentRequest.fURL);
			}
#endif
			break;
		}
		case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				in_reply->uRequestInclusion.fDoRequestContent = in_reply->uRequestInclusion.fDoRequestContent 
					&& TOIPFApplicationManager_CheckRequestInclusion(EBL_getAppMgr(self), in_cmd->u.RequestInclusion.fBrowserPane, in_cmd->u.RequestInclusion.fContentRequest.fURL);
			}
#endif
			break;
		case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		{
			in_reply->uConnectDialog.fDoConnect = slim_true; 
			break;
		}
		case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG:
		{
			break;
		}
		case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				if (TOIPFApplicationManager_CheckIfAppAfterDestroy(EBL_getAppMgr(self), in_cmd->u.JSAlertDialog.fPane))
					procret = EBL_E_MSG_OK;
			}
#endif
			break;
		case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				if (TOIPFApplicationManager_CheckIfAppAfterDestroy(EBL_getAppMgr(self), in_cmd->u.JSConfirmDialog.fPane))
				{
					in_reply->uJSConfirmDialog.fConfirmed = slim_false;
					procret = EBL_E_MSG_OK;
				}
			}
#endif
			break;
		case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				if (TOIPFApplicationManager_CheckIfAppAfterDestroy(EBL_getAppMgr(self), in_cmd->u.JSPromptDialog.fPane))
				{
					in_reply->uJSPromptDialog.fConfirmed = slim_false;
					procret = EBL_E_MSG_OK;
				}
			}
#endif
			break;
		case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				TOIPFAppMgr gAppMgr;
				gAppMgr = (TOIPFAppMgr)EBL_getAppMgr(self);
				if (!gAppMgr) { /* using probably widgets and no hbbtv */
					iself = slim_handle_lock(self);
	#ifdef EBL_USE_SETTINGS_MANAGER
					isettings = slim_handle_lock(iself->fSettingsManager);
	#endif
					if (isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_NO_POPUP ||
						(isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_UNWANTED_POPUPS &&
						!TBrowser_DetermineUnwantedPopup(iself->browserLib->fBrowser, in_cmd)))
					{
						/* panel = EBL_createPanel(self); */
						if(panel)
						{
							in_reply->uOpenWindow.fTargetPane
								= TBrowserWindow_RootPane(EBLPanel_getBrowserWindow(panel));
							in_reply->uOpenWindow.fTargetPane->fNameStr = in_cmd->u.OpenWindow.fTargetName
								? FixedString_NewFS(in_cmd->u.OpenWindow.fTargetName):slim_nil;
						in_reply->uOpenWindow.fTargetPane->fOpener = in_cmd->u.OpenWindow.fSrcPane;
						}
					}
					else
				{
						procret = EBL_E_MSG_OK;
					}

					slim_handle_unlock(iself->fSettingsManager);
					slim_handle_unlock(self);
				}
				else  if (EBL_mayOpenWindow(self, in_cmd))  { /* using probably hbbtv and no widgets */
					TBrowserWindow* bw;
					TString srcappid;
					srcappid = TOIPFAppMgr_GetApplicationID(gAppMgr,in_cmd->u.OpenWindow.fSrcPane);
					if (TOIPFAppMgr_CreateApp (gAppMgr, slim_nil, slim_true, srcappid, slim_pix_nil, OIPFAPPLICATIONTYPE_JS_OPEN_WINDOW, slim_nil, &bw, slim_nil, slim_nil))
					{
						in_reply->uOpenWindow.fTargetPane
							= TBrowserWindow_RootPane(bw);
						in_reply->uOpenWindow.fTargetPane->fNameStr = in_cmd->u.OpenWindow.fTargetName
							? FixedString_NewFS(in_cmd->u.OpenWindow.fTargetName):slim_nil;
						in_reply->uOpenWindow.fTargetPane->fOpener = in_cmd->u.OpenWindow.fSrcPane;
						
					}					
				}
				else
					procret = EBL_E_MSG_OK;
			}
#else
		{	
			iself = slim_handle_lock(self);
#ifdef EBL_USE_SETTINGS_MANAGER
			isettings = slim_handle_lock(iself->fSettingsManager);
#endif
			if (isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_NO_POPUP ||
				(isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_UNWANTED_POPUPS &&
				!TBrowser_DetermineUnwantedPopup(iself->browserLib->fBrowser, in_cmd)))
			{
				/*panel = EBL_createPanel(self);*/
				if(panel)
				{
					in_reply->uOpenWindow.fTargetPane
						= TBrowserWindow_RootPane(EBLPanel_getBrowserWindow(panel));
					in_reply->uOpenWindow.fTargetPane->fNameStr = in_cmd->u.OpenWindow.fTargetName
						? FixedString_NewFS(in_cmd->u.OpenWindow.fTargetName):slim_nil;
				in_reply->uOpenWindow.fTargetPane->fOpener = in_cmd->u.OpenWindow.fSrcPane;
				}
			}
			else
			{
				procret = EBL_E_MSG_OK;
			}

			slim_handle_unlock(iself->fSettingsManager);
			slim_handle_unlock(self);
			}
#endif /*SLIM_CONFIG_USE_HBBTV*/
			break;
		case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
#ifdef SLIM_CONFIG_USE_HBBTV
			{
				TString srcappid;
				TOIPFAppMgr gAppMgr = (TOIPFAppMgr)EBL_getAppMgr(self);
				if (!gAppMgr) { /* using probably widgets and no hbbtv */
					EBLPanel_delete(EBL_findPanelBW(self, in_cmd->u.CloseWindow.fSrcPane->fBrowserWindow));
				}
				else {
				srcappid = TOIPFAppMgr_GetApplicationID(gAppMgr,in_cmd->u.CloseWindow.fSrcPane);
				TOIPFAppMgr_KillApp (gAppMgr, slim_pix_nil, srcappid);
		}
			}
#else
			EBLPanel_delete(EBL_findPanelBW(self, in_cmd->u.CloseWindow.fSrcPane->fBrowserWindow));
#endif
			break;
		case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		{
			/* By default, reply.uStartPlugin.fAllowStart is slim_false */
			in_reply->uStartPlugin.fAllowStart = slim_true;
			break;
		}
		case SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE:
		{

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	
			iself = slim_handle_lock(self);
			TBrowser_WindowChangeBrowsingMode(iself->browserLib->fBrowser,
											  in_cmd->u.BrowsingMode.fWindow,
											  SLIM_BROWSER_FULL_BROWSING_MODE);
			TBrowser_ReplyToCommand(iself->browserLib->fBrowser, in_cmd, in_reply);
			slim_handle_unlock(self);

#endif
			break;
		}
#ifdef EBL_USE_DOWNLOADER
		case SLIM_DWNLDR_QUERY_CONTENT_REQUEST:
		case SLIM_DWNLDR_NOTIFY_CONTENT_AVAIL:
		case SLIM_DWNLDR_NOTIFY_CONTENT_TYPEAVAIL:
		case SLIM_DWNLDR_NOTIFY_CONTENT_PROGRESS:
		case SLIM_DWNLDR_NOTIFY_CONTENT_DONE:
			EBLDownloader_coreCommandHandler(in_self, in_cmd, in_reply);
			break;
#endif

		case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
		{
			iself = slim_handle_lock(self);
#ifdef EBL_USE_SETTINGS_MANAGER
			isettings = slim_handle_lock(iself->fSettingsManager);
#endif

			if (!isettings->fEBLSettings.fEnableRedirectDialog)
			{
				in_reply->uRedirectDialog.fDoRedirect = slim_true;
				procret = EBL_E_MSG_OK;
			}

			slim_handle_unlock(iself->fSettingsManager);
			slim_handle_unlock(self);
			break;
		}
		case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
		{
#ifdef SLIM_CONFIG_USE_AITX
			TBrowserCommand_HelperDone *helper = &in_cmd->u.HelperDone;
			slim_pix pix = helper->fStreamPix;
			TStreamContent content;
			slim_int type;
			slim_char *mime_type;
#ifdef SLIM_CONFIG_USE_HBBTV
			TDVBApplicationInformation* dvbAIT;	
			slim_int appCnt;

			TOIPFAppMgr appmgr = (TOIPFAppMgr)EBL_getAppMgr(self);
#endif
			content = THelperApp_StreamContent(&EBL_getBrowser(self)->fHelperApp, pix);
			type = TStreamContent_ContentType(content);
			
			if (type != SLIM_MIME_UNKNOWN)
				mime_type = MIMEInfo_IDToCS(TBrowser_MIMEInfoClass(EBL_getBrowser(self)), type);
			else
				mime_type = SLIM_T("unknown");
			
			SLIM_DP(("helper content done."));
			SLIM_DP(("MIMEType = %s, Length = %d / %d, IsComplete = %d, IsError = %d, IsAbort = %d",
				mime_type, TStreamContent_CurrentLength(content), TStreamContent_ContentLength(content),
				TStreamContent_IsComplete(content), TStreamContent_IsError(content), TStreamContent_IsAbort(content)));
			
#ifdef SLIM_CONFIG_USE_HBBTV
			TOIPFAppMgr_OnAITApply(appmgr, &dvbAIT, content, appCnt);
#endif			
			SLIM_DP(("SLIM_BRCOMMAND_NOTIFY_HELPER_DONE"));
			break;
#endif /* SLIM_CONFIG_USE_AITX */
		}
		default:
		{
			break;
		}
	}

	if (procret != EBL_E_MSG_OK)
	{
		iself = slim_handle_lock(self);
		proc = iself->postcallback;
		if (proc)
		{
			if (procret != EBL_E_MSG_DEFAULT_WAIT)
			{
				procret = (*proc)(self, EBL_getCallbackArg(self), in_cmd,
								  in_reply);
			}
		}
		slim_handle_unlock(self);
	}

	return procret;
}

/*
 * Zap TBrowserCommand
 */
static void EBL_ZapBrowserCommand(slim_opaque in_userdata, TBRCmdMatchParam *in_param)
{
	sEBL *iself;
	TBrowserCommand tmp_cmd;

	iself = slim_handle_lock((slim_handle)in_userdata);
	if (iself->fWaitingBrowserCommandStatus == EBL_BROWSERCOMMAND_WAIT) {
		if (TBrowserCommand_IsMatched(&iself->fWaitingBrowserCommand, in_param)) {
			iself->fWaitingBrowserCommandStatus = EBL_BROWSERCOMMAND_ZAPPED;
			slim_memcpy(&tmp_cmd, &iself->fWaitingBrowserCommand, sizeof(tmp_cmd));
			TBrowserCommand_Abort(&tmp_cmd);
		}
	}
	slim_handle_unlock((slim_handle)in_userdata);
}

/*
 *	Core Command Handler
 */
slim_int EBL_coreCommandHandler(TBrowserCommandHandler *in_self,
									 TBrowserCommand *in_cmd,
									 TBrowserReply *in_reply)
{
	EBL_onCommandType		proc = slim_nil;
	sEBL					*iself = slim_nil;
	hEBL					ebl = 0;
	slim_int				procret = EBL_E_MSG_DEFAULT;
	slim_int				ret = SLIM_E_OK;
	TBrowserCommand			backup_cmd;
		
	ebl = (slim_handle)in_self->fUserData;
	iself = slim_handle_lock(ebl);
	
	switch (in_cmd->fCommandID)
	{

#ifdef EBL_USE_AUTH_SPLIT_IN_URL

		case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		{
			slim_int		ret = SLIM_E_GENERIC, pos = 0, i = 0;
			slim_split_ss	split[SLIM_SPLITURL_SPLITS];
			slim_char		*text = slim_nil, *user = slim_nil, *pass = slim_nil;
			
			if (in_cmd->u.AuthDialog.fUserName == 0 &&
				in_cmd->u.AuthDialog.fPassword == 0)
			{
				slim_char *spec = TURLString_Lock(in_cmd->u.AuthDialog.fURL);
				slim_split_url_ss(spec, slim_strlen(spec), split);
				TURLString_Unlock(in_cmd->u.AuthDialog.fURL);

				text = split[SLIM_SPLITURL_USERINFO].s;
				for (i = 0; i < split[SLIM_SPLITURL_USERINFO].len; i++)
				{
					if (slim_strncmp(text, (slim_char *)":", 1) == 0)
					{
						pos = i;
						break;
					}
					text++;
				}

				if (pos < split[SLIM_SPLITURL_USERINFO].len)
				{
					user = (slim_char *)slim_memory_alloc(pos + 1);
					pass = (slim_char *)slim_memory_alloc(split[SLIM_SPLITURL_USERINFO].len - pos);

					if (user && pass)
					{
						slim_strncpy(user, split[SLIM_SPLITURL_USERINFO].s, pos);
						user[pos] = (slim_char)'\0';

						slim_strncpy(pass, split[SLIM_SPLITURL_USERINFO].s + pos + 1,
									 split[SLIM_SPLITURL_USERINFO].len - pos - 1);
						pass[split[SLIM_SPLITURL_USERINFO].len - pos - 1] = (slim_char)'\0';

						in_reply->uAuthDialog.fConfirmed = slim_true;
						in_reply->uAuthDialog.fUserName = user;
						in_reply->uAuthDialog.fPassword = pass;

						TBrowser_ReplyToCommand(iself->browserLib->fBrowser, in_cmd, in_reply);
						TBrowserReply_Finalize(in_reply);

						ret = EBL_E_MSG_OK;
					}
					
					if (user)
					{
						slim_memory_free(user);
					}
					if (pass)
					{
						slim_memory_free(pass);
					}

					return ret;
				}
			}
		}
		break;
	
#endif
#ifdef EBL_USE_JAVASCRIPT_EXT	
		case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		{
			iself->browserLib->fBrowser->fBrowserPane->fJsExtStarted = slim_false;
			break;
		}
#endif
		case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
			{
#ifdef SLIM_CONFIG_USE_HBBTV
#ifndef STB_PATCHES_228
				OIPFApplicationManager_SetAppLoadStatus((TOIPFAppMgr)EBL_getAppMgr(ebl), in_cmd->u.ContentError.fWindow, slim_false);
#else
				OIPFApplicationManager_SetAppLoadStatus((TOIPFAppMgr)EBL_getAppMgr(ebl), in_cmd->u.ContentError.fWindow, slim_false, slim_false);
#endif /* STB_PATCHES_228 */
#endif /* SLIM_CONFIG_USE_HBBTV */
			}
			break;
#ifdef STB_PATCHES_228
		case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
			{
#ifdef SLIM_CONFIG_USE_HBBTV
				TContent content = slim_nil;
				slim_int status;
				content = TBrowser_PaneContent(iself->browserLib->fBrowser, in_cmd->u.PaneState.fPane);
				if (content) {
					status = TContent_StatusCode(content);
						switch(status){
							/* 4xx */
						case SLIM_HTTP_CODE_Bad_Request:
						case SLIM_HTTP_CODE_Unauthorized:
						case SLIM_HTTP_CODE_Payment_Required:
						case SLIM_HTTP_CODE_Forbidden:
						case SLIM_HTTP_CODE_Not_Found:
						case SLIM_HTTP_CODE_Method_Not_Allowed:
						case SLIM_HTTP_CODE_Not_Acceptable:
						case SLIM_HTTP_CODE_Proxy_Authentication_Required:
						case SLIM_HTTP_CODE_Request_Time_out:
						case SLIM_HTTP_CODE_Conflict:
						case SLIM_HTTP_CODE_Gone:
						case SLIM_HTTP_CODE_Length_Required:
						case SLIM_HTTP_CODE_Precondition_Failed:
						case SLIM_HTTP_CODE_Request_Entity_Too_Large:
						case SLIM_HTTP_CODE_Request_URI_Too_Large:
						case SLIM_HTTP_CODE_Unsupported_Media_Type:
						case SLIM_HTTP_CODE_Requested_range_not_satisfiable:
						case SLIM_HTTP_CODE_Expectation_Failed:
							/* 5xx */
						case SLIM_HTTP_CODE_Internal_Server_Error:
						case SLIM_HTTP_CODE_Not_Implemented:
						case SLIM_HTTP_CODE_Bad_Gateway:
						case SLIM_HTTP_CODE_Service_Unavailable:
						case SLIM_HTTP_CODE_Gateway_Time_out:
						case SLIM_HTTP_CODE_HTTP_Version_not_supported:
							{
							OIPFApplicationManager_SetAppLoadStatus((TOIPFAppMgr)EBL_getAppMgr(ebl), in_cmd->u.PaneState.fWindow, slim_false, slim_true);	
							}
						default:
							break;
					}
				}
#endif /* SLIM_CONFIG_USE_HBBTV */
			}
			break;
#endif /* STB_PATCHES_228 */
		default:
			break;
	}
	/* Backup TBrowserCommand before app modify it. */
	slim_memcpy(&backup_cmd, in_cmd, sizeof(iself->fWaitingBrowserCommand));
	/* PreCallback */
	proc = iself->precallback;
	if (proc)
	{
		procret = (*proc)(ebl, EBL_getCallbackArg(ebl), in_cmd, in_reply);
	}

	if ((procret == EBL_E_MSG_DEFAULT) || 
		(procret == EBL_E_MSG_DEFAULT_WAIT))
	{
		procret = EBL_coreCommandHandler_Default(ebl, in_self, in_cmd, in_reply);
	}
	
	if ((procret != EBL_E_MSG_WAIT) &&
		(procret != EBL_E_MSG_DEFAULT_WAIT))
	{
		if (in_cmd->fCommandID != -1)
		{
			TBrowser_ReplyToCommand(in_self->fBrowser, in_cmd, in_reply);
		}
	}
	else
	{
		iself->fWaitingBrowserCommandStatus = EBL_BROWSERCOMMAND_WAIT;
		slim_memcpy(&iself->fWaitingBrowserCommand, &backup_cmd, sizeof(iself->fWaitingBrowserCommand));
		TBrowser_SetZapBrowserCommandHandler(iself->browserLib->fBrowser, EBL_ZapBrowserCommand, (slim_opaque)ebl);
		TBrowserLib_Suspend(iself->browserLib);
		ret = SLIM_E_IOSLEEP;
	}
	slim_handle_unlock(ebl);
	TBrowserReply_Finalize(in_reply);
	return ret;
}


/*
 *	API Functions
 */
void EBL_reply(hEBL self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	sEBL *iself = slim_handle_lock(self);
	slim_bool 		replyOK = slim_false;
	slim_bool		zapped = slim_false;
	

	/* Check TBrowserCommand is not zapped. */
	switch (iself->fWaitingBrowserCommandStatus) {
		case EBL_BROWSERCOMMAND_WAIT:
		{
			/* App replies to waiting TBrowserCommand */
			if (slim_memcmp(&iself->fWaitingBrowserCommand, in_cmd, sizeof(iself->fWaitingBrowserCommand)) == 0) {
				iself->fWaitingBrowserCommandStatus = EBL_BROWSERCOMMAND_NOWAIT;
			}
			break;
		}
		case EBL_BROWSERCOMMAND_ZAPPED:
		{
			/* TBrowserCommand is zapped. */
			if (slim_memcmp(&iself->fWaitingBrowserCommand, in_cmd, sizeof(iself->fWaitingBrowserCommand)) == 0) {
				zapped = slim_true;
				TBrowserCommand_Finalize(&iself->fWaitingBrowserCommand);
				iself->fWaitingBrowserCommandStatus = EBL_BROWSERCOMMAND_NOWAIT;
				TBrowserLib_Resume(iself->browserLib);
				replyOK = slim_true;
			}
			break;
		}
		default:
		{
			break;
		}
	}

	if (!zapped) {
		replyOK = TBrowser_ReplyToCommand(iself->browserLib->fBrowser, in_cmd, in_reply);
		TBrowserLib_Resume(iself->browserLib);
	}


	slim_handle_unlock(self);
}

EBL_onUIUpdateType EBL_getUIControlProc(hEBL self)
{
	sEBL* iself;
	EBL_onUIUpdateType	ret;

	iself = slim_handle_lock(self);
	ret = iself->uiproc;
	slim_handle_unlock(self);

	return ret;
}

void* EBL_getUIControlProcArg(hEBL self)
{
	sEBL* iself;
	void* ret;

	iself = slim_handle_lock(self);
	ret = iself->uiproc_arg;
	slim_handle_unlock(self);

	return ret;
}
