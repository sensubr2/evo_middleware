/*
	eblsettingsmanager.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#include "eblprivate.h"
#include "eblsettingsmanager.h"
#include "eblbookmarkmanager.h"

#ifdef STB_PATCHES_138
#include "eblhistorymanager.h"
#endif /* STB_PATCHES_138 */

#ifdef SLIM_CONFIG_USE_WEBDATA_MANAGER
#include "eblwebdata.h"
#endif

#ifdef EBL_USE_SECUREFILE_MANAGER
#include "eblsecurefilemanager.h"
#endif	 

void EBLSettingsManager_initialize(hEBLSettingsManager* self, hEBL ebl)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*iself;
	slim_int			ret;

#ifdef EBL_USE_SECUREFILE_MANAGER
	sEBL*				iebl;
	hEBLSecureFileManager	sfm;
	
	iebl = slim_handle_lock(ebl);
	sfm = iebl->fSecureFileManager;
	slim_handle_unlock(ebl);
#endif

	*self = slim_handle_alloc(sizeof(sEBLSettingsManager));

	if (*self)
	{
		iself = slim_handle_lock(*self);

		iself->fID = 0;
		iself->fEBLSettings.fHeapSize = 0;
		iself->fEBLSettings.fWirelessProfile = 0;
		iself->fEBLSettings.fWrapMode = EBL_E_WRAP_AS_IS;
		iself->fEBLSettings.fRapidRendering = slim_false;
		iself->fEBLSettings.fDefaultBrowsingMode = EBL_E_BROWSING_FULL;
		iself->fEBLSettings.fBlockPopup = EBL_E_BLOCK_NO_POPUP;
		iself->fEBLSettings.fActiveMemoryHandler = slim_false;
		iself->fEBLSettings.fMemoryHandlerInfo = slim_false;
		iself->fEBLSettings.fPanZoomMode = slim_false;
		iself->fEBLSettings.fEnableRedirectDialog = slim_false;
		iself->fEBLSettings.fDefaultPanelWidth = 200;
		iself->fEBLSettings.fDefaultPanelHeight = 250;
		iself->fEBLSettings.fScrollbarSize = 15;
		iself->fEBLSettings.fInsideScrolbarsize = 15;
		iself->fEBLSettings.fMaxNumberCategories = EBL_C_BOOKMARK_MAX_CATEGORIES_DEFAULT;

		iself->fEBLSettings.fMaxNumberBookmarks = EBL_C_BOOKMARK_MAX_DEFAULT;
#ifdef STB_PATCHES_138
		iself->fEBLSettings.fMaxNumberHistoryItems = EBL_C_MAX_HISTORY_ITEMS_DEFAULT;
#endif /* STB_PATCHES_138 */

		iself->fEBLSettings.fBookmarkPath = 0;
		iself->fEBLSettings.fCookiePath = 0;
		iself->fEBLSettings.fWebDataPath = 0;
		iself->fEBLSettings.fAuthDataPath = 0;
		iself->fEBLSettings.fEnableAutoSaveVisitList = 0;
		iself->fEBLSettings.fVisitDataPath = 0;
		iself->fEBLSettings.fSourceViewerCmdLine = 0;

		iself->fEBLSettings.fSwiftNaviStartMovePixel = EBL_C_SWIFTNAVI_DEFAULT_START_MOVE_PIX;
		iself->fEBLSettings.fSwiftNaviAccelerateLimit = EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;
		iself->fEBLSettings.fSwiftNaviFriction = EBL_C_SWIFTNAVI_DEFAULT_FRICTION;
		iself->fEBLSettings.fSwiftNaviProcessCycle = EBL_C_SWIFTNAVI_DEFAULT_PROCESSCYCLE;
		iself->fEBLSettings.fSwiftNaviFirstVelocity = EBL_C_SWIFTNAVI_DEFAULT_FIRST_VELOCITY;
		iself->fEBLSettings.fSmartNaviStartTime = EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME;
		
		iself->fEBLSettings.fScriptInhibitExecute = 0;
		iself->fEBLSettings.fScriptInhibitSrc = 0;

		iself->fEBLSettings.fPanelMoveStep = 10;

		iself->fEBLSettings.fCustomValueInt0 = 0;
		iself->fEBLSettings.fCustomValueInt1 = 0;
		iself->fEBLSettings.fCustomValueInt2 = 0;
		iself->fEBLSettings.fCustomValueInt3 = 0;
		iself->fEBLSettings.fCustomValueInt4 = 0;
		iself->fEBLSettings.fCustomValueInt5 = 0;
		iself->fEBLSettings.fCustomValueInt6 = 0;
		iself->fEBLSettings.fCustomValueInt7 = 0;
		iself->fEBLSettings.fCustomValueInt8 = 0;
		iself->fEBLSettings.fCustomValueInt9 = 0;
		iself->fEBLSettings.fCustomValueChar0 = 0;
		iself->fEBLSettings.fCustomValueChar1 = 0;
		iself->fEBLSettings.fCustomValueChar2 = 0;
		iself->fEBLSettings.fCustomValueChar3 = 0;
		iself->fEBLSettings.fCustomValueChar4 = 0;
		ret = EBLSettingsManager_Register(*self, ebl);

#ifdef EBL_USE_SECUREFILE_MANAGER
		/* Register securefilemanager also by settingsmanager */
		iself->fSecureFileManager = sfm;	
#endif
	
		slim_handle_unlock(*self);
	}
	else
	{
		*self = 0;
	}
#endif
}

slim_bool EBLSettingsManager_finalize(hEBL self)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	hEBLSettingsManager	sm;
	sEBLSettingsManager	*ism;
	sEBL			*iself;

	iself = slim_handle_lock(self);
	sm = iself->fSettingsManager;
	ism = slim_handle_lock(sm);

	/* Free Strings */
	if (ism->fEBLSettings.fBookmarkPath)
	{
		TString_Delete(ism->fEBLSettings.fBookmarkPath);
	}
	if (ism->fEBLSettings.fCookiePath)
	{
		TString_Delete(ism->fEBLSettings.fCookiePath);
		ism->fEBLSettings.fCookiePath = 0;
	}
	if (ism->fEBLSettings.fWebDataPath)
	{
		TString_Delete(ism->fEBLSettings.fWebDataPath);
		ism->fEBLSettings.fWebDataPath = 0;
	}
	if (ism->fEBLSettings.fAuthDataPath)
	{
		TString_Delete(ism->fEBLSettings.fAuthDataPath);
		ism->fEBLSettings.fAuthDataPath = 0;
	}
	if (ism->fEBLSettings.fVisitDataPath)
	{
		TString_Delete(ism->fEBLSettings.fVisitDataPath);
		ism->fEBLSettings.fVisitDataPath = 0;
	}
	if (ism->fEBLSettings.fSourceViewerCmdLine)
	{
		TString_Delete(ism->fEBLSettings.fSourceViewerCmdLine);
		ism->fEBLSettings.fSourceViewerCmdLine = 0;
	}
	if (ism->fEBLSettings.fCustomValueChar0)
	{
		TString_Delete(ism->fEBLSettings.fCustomValueChar0);
		ism->fEBLSettings.fCustomValueChar0 = 0;
	}
	if (ism->fEBLSettings.fCustomValueChar1)
	{
		TString_Delete(ism->fEBLSettings.fCustomValueChar1);
		ism->fEBLSettings.fCustomValueChar1 = 0;
	}
	if (ism->fEBLSettings.fCustomValueChar2)
	{
		TString_Delete(ism->fEBLSettings.fCustomValueChar2);
		ism->fEBLSettings.fCustomValueChar2 = 0;
	}
	if (ism->fEBLSettings.fCustomValueChar3)
	{
		TString_Delete(ism->fEBLSettings.fCustomValueChar3);
		ism->fEBLSettings.fCustomValueChar3 = 0;
	}
	if (ism->fEBLSettings.fCustomValueChar4)
	{
		TString_Delete(ism->fEBLSettings.fCustomValueChar4);
		ism->fEBLSettings.fCustomValueChar4 = 0;
	}
	slim_handle_unlock(sm);
	slim_handle_free(sm);
	slim_handle_unlock(self);

#endif

	return slim_true;
}

slim_bool EBLSettingsManager_Register(hEBLSettingsManager in_settingsmanager, hEBL self)
{
	slim_bool ret = slim_true;
	sEBL* iself;
	if (in_settingsmanager == slim_nil)
	{
		ret = slim_false;
	}
	else
	{
		iself = slim_handle_lock(self);
#ifdef EBL_USE_SETTINGS_MANAGER
 		iself->fSettingsManager = in_settingsmanager;
#endif
		slim_handle_unlock(self);
	}
	return ret;
}

void EBL_ReplaceEBLString(TString* inout_org, TString in_new)
{
	if (*inout_org)
	{
		TString_Delete(*inout_org);
	}
	if (in_new)
	{
		*inout_org = String_NewSS(TString_Lock(in_new), TString_Length(in_new));
 		TString_Unlock(in_new);
	}
}

#ifdef SLIM_CONFIG_USE_HBBTV
void EBLSettingsManager_SetPref(hEBLSettingsManager self, hEBL ebl, sEBLPrefSet* in_set, hEBLPanel in_panel)
#else
void EBLSettingsManager_SetPref(hEBLSettingsManager self, hEBL ebl, sEBLPrefSet* in_set)
#endif
{
	sEBLSettingsManager*		iself = slim_handle_lock(self);

	if (in_set->fFlag.fHeapSize)
	{
		iself->fEBLSettings.fHeapSize = in_set->fPref.fHeapSize;
	}
	if (in_set->fFlag.fWirelessProfile)
	{
		iself->fEBLSettings.fWirelessProfile = in_set->fPref.fWirelessProfile;
	}
	if (in_set->fFlag.fWrapMode)
	{
		sEBL*	iebl = slim_handle_lock(ebl);

#ifdef SLIM_CONFIG_USE_HBBTV
		if (in_panel)
#else
		if (iebl->currentpanel)
#endif
		{
#ifdef SLIM_CONFIG_USE_HBBTV
			sEBLPanel*	ipanel = slim_handle_lock(in_panel);
#else
			sEBLPanel*	ipanel = slim_handle_lock(iebl->currentpanel);
#endif

			switch(in_set->fPref.fWrapMode)
			{
				case EBL_E_WRAP_AS_IS:
				{
					TWindowCompo_SetDesktopViewMode(ipanel->m_window, slim_false, 0);
					TWindowCompo_SetDesktopViewMode(ipanel->m_window, slim_true, 0);
					break;
				}
				case EBL_E_WRAP_JUSTFIT:
				{
					TWindowCompo_SetDesktopViewMode(ipanel->m_window, slim_true, 0);
					TBrowser_WindowSetFitIntoPane(iebl->browserLib->fBrowser, ipanel->bw, slim_true);
#ifdef EBL_USE_PAN_ZOOM
					ipanel->fScrollRequested = slim_false;
#endif
					TBrowser_WindowRenovate(iebl->browserLib->fBrowser, ipanel->bw,
											SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED,
											SLIM_FLAG_NONE);
					break;
				}
				case EBL_E_WRAP_SMARTFIT:
				{
					TWindowCompo_SetDesktopViewMode(ipanel->m_window, slim_false, 0);
					break;
				}
			}
#ifdef SLIM_CONFIG_USE_HBBTV
			slim_handle_unlock(in_panel);
#else
			slim_handle_unlock(iebl->currentpanel);
#endif
		}
		iself->fEBLSettings.fWrapMode = in_set->fPref.fWrapMode;
		slim_handle_unlock(ebl);
	}
	if (in_set->fFlag.fRapidRendering)
	{
		iself->fEBLSettings.fRapidRendering = in_set->fPref.fRapidRendering;
	}
	if (in_set->fFlag.fEnableAutoSaveVisitList)
	{
		iself->fEBLSettings.fEnableAutoSaveVisitList = in_set->fPref.fEnableAutoSaveVisitList;
	}
	if (in_set->fFlag.fDefaultBrowsingMode)
	{
		sEBL*	iebl = slim_handle_lock(ebl);
		slim_int	mode = 0;

#ifdef SLIM_CONFIG_USE_HBBTV
		if (in_panel)
#else
		if (iebl->currentpanel)
#endif
		{
#ifdef SLIM_CONFIG_USE_HBBTV
			sEBLPanel*	ipanel = slim_handle_lock(in_panel);
#else
			sEBLPanel*	ipanel = slim_handle_lock(iebl->currentpanel);
#endif
			switch(in_set->fPref.fDefaultBrowsingMode)
			{
				case EBL_E_BROWSING_TEXT:
				{
					mode = SLIM_BROWSER_TEXT_BROWSING_MODE;
					break;
				}
				case EBL_E_BROWSING_RAPID:
				{
					mode = SLIM_BROWSER_RAPID_BROWSING_MODE;
					iself->fEBLSettings.fRapidRendering = slim_true;
					break;
				}
				case EBL_E_BROWSING_SIMPLE:
				{
					mode = SLIM_BROWSER_SIMPLE_BROWSING_MODE;
					break;
				}
				default:
				{
					mode = SLIM_BROWSER_FULL_BROWSING_MODE;
					break;
				}
			}

#ifdef SLIM_CONFIG_USE_TINYHTML

			TBrowser_SetBrowsingMode(iebl->browserLib->fBrowser, mode);
			if (ipanel->bw && TBrowserWindow_BrowsingMode(ipanel->bw) != mode)
			{
				TBrowser_WindowSetBrowsingMode(iebl->browserLib->fBrowser, ipanel->bw, mode);

#ifdef EBL_USE_PAN_ZOOM
				ipanel->fScrollRequested = slim_false;
#endif
				TBrowser_WindowRenovate(iebl->browserLib->fBrowser, ipanel->bw,
										SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE,
										SLIM_FLAG_NONE);
			}

#endif

#ifdef SLIM_CONFIG_USE_HBBTV
			slim_handle_unlock(in_panel);
#else
			slim_handle_unlock(iebl->currentpanel);
#endif
		}

		slim_handle_unlock(ebl);
		iself->fEBLSettings.fDefaultBrowsingMode = in_set->fPref.fDefaultBrowsingMode;
	}
	if (in_set->fFlag.fBlockPopup)
	{
		iself->fEBLSettings.fBlockPopup = in_set->fPref.fBlockPopup;
	}

	if (in_set->fFlag.fPanelMoveStep)
	{
		iself->fEBLSettings.fPanelMoveStep = in_set->fPref.fPanelMoveStep;
	}

	if (in_set->fFlag.fActiveMemoryHandler) {
		iself->fEBLSettings.fActiveMemoryHandler = in_set->fPref.fActiveMemoryHandler;
	}
	
	if (in_set->fFlag.fMemoryHandlerInfo) {
		iself->fEBLSettings.fMemoryHandlerInfo = in_set->fPref.fMemoryHandlerInfo;
	}

	if (in_set->fFlag.fPanZoomMode)
	{
		iself->fEBLSettings.fPanZoomMode = in_set->fPref.fPanZoomMode;
	}
	if (in_set->fFlag.fEnableRedirectDialog)
	{
		iself->fEBLSettings.fEnableRedirectDialog = in_set->fPref.fEnableRedirectDialog;
	}
	if (in_set->fFlag.fDefaultPanelWidth)
	{
		iself->fEBLSettings.fDefaultPanelWidth = in_set->fPref.fDefaultPanelWidth;
	}
	if (in_set->fFlag.fDefaultPanelHeight)
	{
		iself->fEBLSettings.fDefaultPanelHeight = in_set->fPref.fDefaultPanelHeight;
	}

	if (in_set->fFlag.fPanelMoveStep)
	{
		iself->fEBLSettings.fPanelMoveStep = in_set->fPref.fPanelMoveStep;
	}

	if (in_set->fFlag.fScrollbarSize)
	{
#ifndef SLIM_CONFIG_USE_PLATE
		TGUIStyle*			pGUIStyle;
		TAWSInterface*		aws_if;
		sEBL			*iebl = slim_handle_lock(ebl);

		TWave_GUIStyle_SystemStyle(&iebl->stdAppGroundwork.fBase.fWave)
		->fScroll.fScrollSize = in_set->fPref.fScrollbarSize;

		aws_if = &iebl->stdAppGroundwork.fBase.fAWSInterface;
		pGUIStyle = TWave_GUIStyle_SystemStyle(&iebl->stdAppGroundwork.fBase.fWave);
		pGUIStyle->fScroll.fScrollSize = in_set->fPref.fScrollbarSize;
		aws_if->fDeviceCaps.fHScrollBarHeight = pGUIStyle->fScroll.fScrollSize;
		aws_if->fDeviceCaps.fVScrollBarWidth = pGUIStyle->fScroll.fScrollSize;

		slim_handle_unlock(ebl);
		
#else
		
		TPLPlate	right_scrollbar, bottom_scrollbar;
		TPLPlate	root_pane;
		TPL			*pwscontext;
		sEBL		*iebl = slim_nil;
		sEBLPanel	*ipanel = slim_nil;
		
		iebl = slim_handle_lock(ebl);
		
#ifdef SLIM_CONFIG_USE_HBBTV
		if (in_panel)
#else
		if (iebl->currentpanel)
#endif
		{
#ifdef SLIM_CONFIG_USE_HBBTV
			ipanel = slim_handle_lock(in_panel);
#else
			ipanel = slim_handle_lock(iebl->currentpanel);
#endif
			
			pwscontext = (TPL *)TBrowserWindow_GetPWSContext(ipanel->bw)->fImplementation;
			root_pane = TPL_GetRootPane(pwscontext);
			right_scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
			bottom_scrollbar = TPLPane_GetScrollBar(root_pane, slim_false);
			
			TPLScrollBar_SetWidth(right_scrollbar, in_set->fPref.fScrollbarSize);
			TPLScrollBar_SetWidth(bottom_scrollbar, in_set->fPref.fScrollbarSize);
			
			TBrowser_WindowRenovate(iebl->browserLib->fBrowser, ipanel->bw,
				SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, SLIM_FLAG_NONE);
			
#ifdef SLIM_CONFIG_USE_HBBTV
			slim_handle_unlock(in_panel);
#else
			slim_handle_unlock(iebl->currentpanel);
#endif
		}
		slim_handle_unlock(ebl);

#endif

		iself->fEBLSettings.fScrollbarSize = in_set->fPref.fScrollbarSize;
		iself->fEBLSettings.fInsideScrolbarsize = in_set->fPref.fInsideScrolbarsize;

	}
#ifdef EBL_USE_BOOKMARK_MANAGER
	if (in_set->fFlag.fMaxNumberCategories)
	{
		/* Check if new size is smaller than current count of elements */
		if (EBL_getBookmarkCategoryCount(ebl) <= in_set->fPref.fMaxNumberCategories ||
			in_set->fPref.fMaxNumberCategories == 0) /* "0" means unlimited */
		{
			iself->fEBLSettings.fMaxNumberCategories = in_set->fPref.fMaxNumberCategories;
		}
	}
	if (in_set->fFlag.fMaxNumberBookmarks)
	{
		sEBL* iebl = slim_handle_lock(ebl);

		/* Check if new size is smaller than current count of elements */
		if (EBL_getAllBookmarkCount(ebl) <= in_set->fPref.fMaxNumberBookmarks)
		{
			iself->fEBLSettings.fMaxNumberBookmarks = in_set->fPref.fMaxNumberBookmarks;
		
			if (iebl->fBookmarkManager)
			{
				EBLBookmarkManager_setMaxBookmarks
				(iebl->fBookmarkManager, in_set->fPref.fMaxNumberBookmarks);
			}
		}
		slim_handle_unlock(ebl);
	}
#endif /* EBL_USE_BOOKMARK_MANAGER*/

#ifdef STB_PATCHES_138
#ifdef EZB_USE_HISTORY_MANAGER
	if (in_set->fFlag.fMaxNumberHistoryItems)
	{
		sEBL* iebl = slim_handle_lock(ebl);

		/* Check if new size is smaller than org size */
		if (EBLBookmark_getCountInCategory(ebl, 0) <= in_set->fPref.fMaxNumberHistoryItems)
		{
			iself->fEBLSettings.fMaxNumberHistoryItems = in_set->fPref.fMaxNumberHistoryItems;
		
			if (iebl->fHistoryManager)
			{
				EBLHistoryManager_setMaxHistory
				(iebl->fHistoryManager, in_set->fPref.fMaxNumberHistoryItems);
			}
		}
		slim_handle_unlock(ebl);
	}
#endif /*EZB_USE_HISTORY_MANAGER*/
#endif /*STB_PATCHES_138*/

#ifdef EBL_USE_BOOKMARK_MANAGER
	if (in_set->fFlag.fBookmarkPath)
	{
		sEBL*	iebl;
		iebl = slim_handle_lock(ebl);

		EBL_ReplaceEBLString(&iself->fEBLSettings.fBookmarkPath,
									  in_set->fPref.fBookmarkPath);

		/* load Bookmarks */
		if (in_set->fPref.fBookmarkPath && iebl->fBookmarkManager)
		{
			EBLBookmarkCategoryManager_SetBookmarkCategoryPath
					(ebl, TString_Lock(iself->fEBLSettings.fBookmarkPath));
			TString_Unlock(iself->fEBLSettings.fBookmarkPath);					
		}
		else
		{
			EBL_setBookmarkCategoryPath(ebl, slim_nil);
		}

		slim_handle_unlock(ebl);
	}
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	if (in_set->fFlag.fCookiePath)
	{
		slim_char* cap;
 		EBL_ReplaceEBLString(&iself->fEBLSettings.fCookiePath,
 									  in_set->fPref.fCookiePath);
		cap = TString_Locate(iself->fEBLSettings.fCookiePath);
		TURLString_Unlocate(iself->fEBLSettings.fCookiePath);

		/* Load cookies */
		if (iself->fEBLSettings.fCookiePath)
		{
			sEBL*	iebl;
			iebl = slim_handle_lock(ebl);

#ifdef EBL_USE_COOKIE_MANAGER
			EBL_loadCookiesFromFile(ebl, TString_Lock(iself->fEBLSettings.fCookiePath));
			TString_Unlock(iself->fEBLSettings.fCookiePath);
#endif
			TBrowserLib_SetProperty(iebl->browserLib,
									BROWSERLIB_PROPERTY_COOKIE_FILENAME,
									(slim_opaque)in_set->fPref.fCookiePath);
			slim_handle_unlock(ebl);
		}
	}
#ifdef EBL_USE_WEBDATA_MANAGER
	if (in_set->fFlag.fWebDataPath)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fWebDataPath,
									  in_set->fPref.fWebDataPath);
		EBL_webdataDeserialize(ebl);

	}
	if (in_set->fFlag.fAuthDataPath)
	{
		sEBL*	iebl;
		iebl = slim_handle_lock(ebl);

		EBL_ReplaceEBLString(&iself->fEBLSettings.fAuthDataPath,
									  in_set->fPref.fAuthDataPath);
		TBrowserLib_SetProperty(iebl->browserLib,
								BROWSERLIB_PROPERTY_AUTH_FILENAME,
								(slim_opaque)in_set->fPref.fAuthDataPath);
		EBL_authcacheDeserialize(ebl);
		slim_handle_unlock(ebl);
	}
#endif
	if (in_set->fFlag.fVisitDataPath)
	{
		sEBL*	iebl;
		iebl = slim_handle_lock(ebl);

		EBL_ReplaceEBLString(&iself->fEBLSettings.fVisitDataPath,
									  in_set->fPref.fVisitDataPath);
		TBrowserLib_SetProperty(iebl->browserLib,
								BROWSERLIB_PROPERTY_VISITLIST_FILENAME,
								(slim_opaque)in_set->fPref.fVisitDataPath);
		EBL_visitDeserialize(ebl);

		slim_handle_unlock(ebl);
	}
	if (in_set->fFlag.fSourceViewerCmdLine)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fSourceViewerCmdLine,
									  in_set->fPref.fSourceViewerCmdLine);
	}

	if (in_set->fFlag.fSwiftNaviStartMovePixel)
	{
		iself->fEBLSettings.fSwiftNaviStartMovePixel = in_set->fPref.fSwiftNaviStartMovePixel;
	}
	if (in_set->fFlag.fSwiftNaviAccelerateLimit)
	{
		iself->fEBLSettings.fSwiftNaviAccelerateLimit = in_set->fPref.fSwiftNaviAccelerateLimit;
	}
	if (in_set->fFlag.fSwiftNaviFriction)
	{
		iself->fEBLSettings.fSwiftNaviFriction = in_set->fPref.fSwiftNaviFriction;
	}
	if (in_set->fFlag.fSwiftNaviProcessCycle)
	{
		iself->fEBLSettings.fSwiftNaviProcessCycle = in_set->fPref.fSwiftNaviProcessCycle;
	}
	if (in_set->fFlag.fSwiftNaviFirstVelocity)
	{
		iself->fEBLSettings.fSwiftNaviFirstVelocity = in_set->fPref.fSwiftNaviFirstVelocity;
	}
	if (in_set->fFlag.fSmartNaviStartTime)
	{
		iself->fEBLSettings.fSmartNaviStartTime = in_set->fPref.fSmartNaviStartTime;
	}
	if (in_set->fFlag.fScriptInhibitExecute)
	{
		iself->fEBLSettings.fScriptInhibitExecute = in_set->fPref.fScriptInhibitExecute;
	}
	if (in_set->fFlag.fScriptInhibitSrc)
	{
		iself->fEBLSettings.fScriptInhibitSrc = in_set->fPref.fScriptInhibitSrc;
	}
	if (in_set->fFlag.fCustomValueInt0)
	{
		iself->fEBLSettings.fCustomValueInt0 = in_set->fPref.fCustomValueInt0;
	}
	if (in_set->fFlag.fCustomValueInt1)
	{
		iself->fEBLSettings.fCustomValueInt1 = in_set->fPref.fCustomValueInt1;
	}
	if (in_set->fFlag.fCustomValueInt2)
	{
		iself->fEBLSettings.fCustomValueInt2 = in_set->fPref.fCustomValueInt2;
	}
	if (in_set->fFlag.fCustomValueInt3)
	{
		iself->fEBLSettings.fCustomValueInt3 = in_set->fPref.fCustomValueInt3;
	}
	if (in_set->fFlag.fCustomValueInt4)
	{
		iself->fEBLSettings.fCustomValueInt4 = in_set->fPref.fCustomValueInt4;
	}
	if (in_set->fFlag.fCustomValueInt5)
	{
		iself->fEBLSettings.fCustomValueInt5 = in_set->fPref.fCustomValueInt5;
	}
	if (in_set->fFlag.fCustomValueInt6)
	{
		iself->fEBLSettings.fCustomValueInt6 = in_set->fPref.fCustomValueInt6;
	}
	if (in_set->fFlag.fCustomValueInt7)
	{
		iself->fEBLSettings.fCustomValueInt7 = in_set->fPref.fCustomValueInt7;
	}
	if (in_set->fFlag.fCustomValueInt8)
	{
		iself->fEBLSettings.fCustomValueInt8 = in_set->fPref.fCustomValueInt8;
	}
	if (in_set->fFlag.fCustomValueInt9)
	{
		iself->fEBLSettings.fCustomValueInt9 = in_set->fPref.fCustomValueInt9;
	}

#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS	
	if (in_set->fFlag.fCookieAllowProtocols)
	{
		iself->fEBLSettings.fCookieAllowProtocols = in_set->fPref.fCookieAllowProtocols;
	}
#endif /* STB_PATCHES_COOKIE_ALLOW_PROTOCOLS*/
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING	
	if (in_set->fFlag.fCookieListLength)
	{
		iself->fEBLSettings.fCookieListLength = in_set->fPref.fCookieListLength;
	}
#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

	if (in_set->fFlag.fCustomValueChar0)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar0,
									  in_set->fPref.fCustomValueChar0);
	}
	if (in_set->fFlag.fCustomValueChar1)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar1,
									  in_set->fPref.fCustomValueChar1);
	}
	if (in_set->fFlag.fCustomValueChar2)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar2,
									  in_set->fPref.fCustomValueChar2);
	}
	if (in_set->fFlag.fCustomValueChar3)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar3,
									  in_set->fPref.fCustomValueChar3);
	}
	if (in_set->fFlag.fCustomValueChar4)
	{
		EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar4,
									  in_set->fPref.fCustomValueChar4);
	}

	slim_handle_unlock(self);
}


#ifdef STB_PATCHES_140

void EBLSettingsManager_UnsetPref(hEBLSettingsManager self, hEBL ebl, sEBLPrefSet* in_set)
{
  sEBLSettingsManager*  iself = slim_handle_lock(self);
#ifdef EBL_USE_BOOKMARK_MANAGER
EBL_ReplaceEBLString(&iself->fEBLSettings.fBookmarkPath, 0);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
   EBL_ReplaceEBLString(&iself->fEBLSettings.fCookiePath, 0);
#ifdef EBL_USE_WEBDATA_MANAGER
  EBL_ReplaceEBLString(&iself->fEBLSettings.fWebDataPath, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fAuthDataPath, 0);
#endif /* EBL_USE_WEBDATA_MANAGER */
  EBL_ReplaceEBLString(&iself->fEBLSettings.fVisitDataPath, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fSourceViewerCmdLine, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar0, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar1, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar2, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar3, 0);
  EBL_ReplaceEBLString(&iself->fEBLSettings.fCustomValueChar4, 0);
  slim_handle_unlock(self);
}

#endif /* STB_PATCHES_140 */




slim_bool EBLSettingsManager_loadFromFile(hEBL self, slim_char* in_filename,
									sEBLPrefSet* inout_eblset,
									TBrowserPrefSet* inout_browserset)
{
	slim_bool			retBool = slim_false;
	slim_int			filehandle = -1;
	slim_vhandle		dataHandle = slim_nil;
	slim_int			iPartRead = -1, bufSize = 1024, iRead = 0;

	filehandle = slimFileOpenPeer(in_filename, SLIM_STREAM_READ);

	if (filehandle != -1)
	{		
		dataHandle = slim_vhandle_alloc(bufSize);

		if (dataHandle)
		{
			iPartRead = 1;
			while (iPartRead > 0)
			{
				iPartRead = slimFileReadPeer(filehandle,
											 (slim_byte *)slim_vhandle_lock(dataHandle)
											 + iRead, bufSize - iRead);

				slim_vhandle_unlock(dataHandle);
			
				if (iPartRead <= 0)
				{
					break;
				}
				iRead += iPartRead;
		
				if (iRead == bufSize)
				{
					bufSize += 1024;
					slim_vhandle_realloc(dataHandle, bufSize);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
					if (!dataHandle)
					{
						break;
					}
#endif
				}
			}
		}

		slimFileClosePeer(filehandle);
	}

	if (iRead > 0 && dataHandle)
	{
		retBool = EBLSettingsManager_DeserializeSettings(self,
						 slim_vhandle_lock(dataHandle), iRead,
						 inout_eblset, inout_browserset);
		slim_vhandle_unlock(dataHandle);
	}

	if (dataHandle)
	{
		slim_vhandle_free(dataHandle);
	}

	return retBool;
}

slim_bool EBLSettingsManager_saveToFile(hEBL self, slim_char* in_filename,
								   sEBLPref* inout_eblPref,
								   TBrowserPref* inout_browserPref)
{
	slim_bool			retBool = slim_false;
#ifdef EBL_USE_SETTINGS_MANAGER
	slim_int			filehandle = -1;
	slim_byte*			buffer;
	slim_int			bufferLen = 0;
	slim_handle			bufferHandle;
	slim_int			iToWrite = 0;
	slim_int			iPartWritten = 0;

	slimFileDeletePeer(in_filename);
	filehandle = slimFileOpenPeer(in_filename, SLIM_STREAM_CREATE |
											   SLIM_STREAM_WRITE |
											   SLIM_STREAM_TRUNCATE);
	if (filehandle != -1)
	{
		EBLSettingsManager_SerializeSettings(self, slim_nil, &bufferLen,
											 inout_eblPref,
											 inout_browserPref);

		bufferHandle = slim_handle_alloc(bufferLen);

		if (bufferHandle)
		{
			buffer = slim_handle_lock(bufferHandle);
			bufferLen = 0;

			retBool = EBLSettingsManager_SerializeSettings(self, buffer, &bufferLen,
														   inout_eblPref,
														   inout_browserPref);
			if (retBool)
			{
				while (iToWrite < bufferLen)
				{
					iPartWritten = slimFileWritePeer(filehandle,
													 &buffer[iToWrite],
													 bufferLen-iToWrite);
					
					/* An error occured... may be disc is full */
					if (iPartWritten < 0)
					{
						retBool = slim_false;
						break;
					}
					iToWrite += iPartWritten;  
				}
			}
			slim_handle_unlock(bufferHandle);
			slim_handle_free(bufferHandle);
		}

		slimFileClosePeer(filehandle);
	}
#endif

	return retBool;
}

slim_bool EBLSettingsManager_loadFromBuffer(hEBL self, slim_byte* in_buffer,
									  slim_int in_bufferLen,
									  sEBLPrefSet* inout_eblPref,
									  TBrowserPrefSet* inout_browserPref)
{
	
	return EBLSettingsManager_DeserializeSettings(self, in_buffer, in_bufferLen,
												  inout_eblPref,
												  inout_browserPref);
}

slim_bool EBLSettingsManager_saveToBuffer(hEBL self, slim_byte* inout_buffer,
									slim_int* inout_bufferLen,
									sEBLPref* in_eblPref,
									TBrowserPref* in_browserPref)
{
	return EBLSettingsManager_SerializeSettings(self, inout_buffer,
												inout_bufferLen,
												in_eblPref,
												in_browserPref);
}

slim_int EBLSettingsManager_FillTextElement(slim_handle* out_textHandle,
slim_int* out_textLength, slim_int filehandle, slim_int* checksum)
{
	slim_int		retval = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER
	slim_char*		bufValue;
	slim_int		intValue;

	retval = EBLSecureFileManager_loadInt(filehandle, &intValue, checksum);

	if (retval == EBL_BF_SECURE_FILE_OK && intValue >= 0)
	{
		*out_textLength = intValue;
		*out_textHandle = slim_handle_alloc(intValue + 1);

		if (*out_textHandle)
		{
			bufValue = slim_handle_lock(*out_textHandle);
			retval = EBLSecureFileManager_loadBuf(filehandle, intValue, bufValue,
												  checksum);
			bufValue[intValue] = 0;
			slim_handle_unlock(*out_textHandle);
		}
	}	
#endif

	return retval;
}

void EBLSettingsManager_IntToBuf(slim_int in_val, slim_byte* out_buf)
{
    slim_int* pbuf;
	slim_byte buf[sizeof(slim_int)];

	pbuf = (slim_int *)buf;
	*pbuf = in_val;
	slim_memcpy(out_buf, buf, sizeof(slim_int));
}

void EBLSettingsManager_StringToBuf(slim_int in_tag, TString in_tStr,
									slim_byte* inout_buffer)
{
	slim_handle		textHandle;
	slim_char*		text;
	slim_int		alignedLen = 0;

	if (in_tStr)
	{
		if (TString_Length(in_tStr) > 0)
		{
			alignedLen = calculateAlignedBufferLen(TString_Length(in_tStr));
			textHandle = slim_handle_alloc(alignedLen);

			if (textHandle)
			{
				text = slim_handle_lock(textHandle);
				slim_memset(text, 0, alignedLen);
				slim_memcpy(text, TString_Lock(in_tStr), TString_Length(in_tStr));

				EBLSettingsManager_IntToBuf(in_tag, &inout_buffer[0]);
				EBLSettingsManager_IntToBuf(TString_Length(in_tStr), &inout_buffer[sizeof(slim_int)]);
				slim_memcpy((void *)&inout_buffer[2*sizeof(slim_int)],
							(void *)text, alignedLen);

				TString_Unlock(in_tStr);
				slim_handle_unlock(textHandle);
				slim_handle_free(textHandle);
			}
		}
	}
}

slim_bool EBLSettingsManager_SerializeSettings(hEBL self, slim_byte* inout_buffer,
											   slim_int* inout_bufferLen,
											   sEBLPref* inout_eblSet,
											   TBrowserPref* inout_browserSet)
{
	slim_int			byteCount = 0;
	sEBL*			iself;
	hEBLSettingsManager	sm;
	sEBLSettingsManager*	ism;
	TBrowserPref*		tmpPref;
	slim_handle			tmpHandle;
	sEBLPref*		tmpCustomPref;

	iself = slim_handle_lock(self);
#ifdef EBL_USE_SETTINGS_MANAGER
	sm = iself->fSettingsManager;
#endif
	ism = slim_handle_lock(sm);

	/* Write browser pref set to buffer */
	if (inout_buffer)
	{
		EBLSettingsManager_IntToBuf(EBL_E_SETTINGS_BROWSER_STRUCT_TAG,
									&inout_buffer[byteCount]);
	}
	byteCount += sizeof(slim_int);

	if (inout_buffer)
	{
		EBLSettingsManager_IntToBuf(sizeof(TBrowserPref), &inout_buffer[byteCount]);
	}
	byteCount += sizeof(slim_int);

	if (inout_buffer)
	{
		tmpHandle = slim_handle_alloc(calculateAlignedBufferLen(sizeof(TBrowserPref)));

		if (!tmpHandle)
		{
			*inout_bufferLen = 0;
			return slim_false;
		}
	
		tmpPref = slim_handle_lock(tmpHandle);
		slim_memset(tmpPref, 0, calculateAlignedBufferLen(sizeof(TBrowserPref)));
		slim_memcpy((void *)tmpPref, (void *)inout_browserSet, sizeof(TBrowserPref));
		
		/* Init all handles */
		tmpPref->fDNSPrimary = 0;
		tmpPref->fDNSSecondary = 0;
		tmpPref->fDefaultStyleSheet = 0;
		tmpPref->fNavigatorAppCodeName = 0;
		tmpPref->fNavigatorAppName = 0;
		tmpPref->fNavigatorAppVersion = 0;
		tmpPref->fNavigatorLanguage = 0;
		tmpPref->fNavigatorPlatform = 0;
		tmpPref->fNavigatorUserAgent = 0;
		tmpPref->fNoProxyHosts = 0;
		tmpPref->fProxyHost = 0;
		tmpPref->fStartPage = 0;
		tmpPref->fUserStyleSheet = 0;

		slim_memcpy((void *)&(inout_buffer[byteCount]), (void *)tmpPref,
					calculateAlignedBufferLen(sizeof(TBrowserPref)));

		slim_handle_unlock(tmpHandle);
		slim_handle_free(tmpHandle);
	}
	byteCount += calculateAlignedBufferLen(sizeof(TBrowserPref));
	
	/* Write ebl pref set to buffer */
	if (inout_buffer)
	{
		EBLSettingsManager_IntToBuf(EBL_E_SETTINGS_CUSTOM_STRUCT_TAG,
									&inout_buffer[byteCount]);
	}
	byteCount += sizeof(slim_int);

	if (inout_buffer)
	{
		EBLSettingsManager_IntToBuf(sizeof(sEBLPref), &inout_buffer[byteCount]);
	}
	byteCount += sizeof(slim_int);

	if (inout_buffer)
	{
		tmpHandle = slim_handle_alloc(calculateAlignedBufferLen(sizeof(sEBLPref)));

		if (!tmpHandle)
		{
			*inout_bufferLen = 0;
			return slim_false;
		}

		tmpCustomPref = slim_handle_lock(tmpHandle);
		slim_memset(tmpCustomPref, 0, calculateAlignedBufferLen(sizeof(sEBLPref)));
		slim_memcpy((void *)tmpCustomPref, (void *)inout_eblSet, sizeof(sEBLPref));
		
		/* Init all handles */
		tmpCustomPref->fBookmarkPath = 0;
		tmpCustomPref->fCookiePath = 0;
		tmpCustomPref->fWebDataPath = 0;
		tmpCustomPref->fAuthDataPath = 0;
		tmpCustomPref->fVisitDataPath = 0;
		tmpCustomPref->fSourceViewerCmdLine = 0;

		tmpCustomPref->fSwiftNaviStartMovePixel = EBL_C_SWIFTNAVI_DEFAULT_START_MOVE_PIX;
		tmpCustomPref->fSwiftNaviAccelerateLimit = EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;
		tmpCustomPref->fSwiftNaviFriction = EBL_C_SWIFTNAVI_DEFAULT_FRICTION;
		tmpCustomPref->fSwiftNaviProcessCycle = EBL_C_SWIFTNAVI_DEFAULT_PROCESSCYCLE;
		tmpCustomPref->fSwiftNaviFirstVelocity = EBL_C_SWIFTNAVI_DEFAULT_FIRST_VELOCITY;
		tmpCustomPref->fSmartNaviStartTime = EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME;

		tmpCustomPref->fScriptInhibitExecute = 0;
		tmpCustomPref->fScriptInhibitSrc = 0;

		tmpCustomPref->fCustomValueChar0 = 0;
		tmpCustomPref->fCustomValueChar1 = 0;
		tmpCustomPref->fCustomValueChar2 = 0;
		tmpCustomPref->fCustomValueChar3 = 0;
		tmpCustomPref->fCustomValueChar4 = 0;

		slim_memcpy((void *)&(inout_buffer[byteCount]), (void *)tmpCustomPref,
					calculateAlignedBufferLen(sizeof(sEBLPref)));
		
		slim_handle_unlock(tmpHandle);
		slim_handle_free(tmpHandle);
		
	}
	byteCount += calculateAlignedBufferLen(sizeof(sEBLPref));

	if (inout_browserSet->fDNSPrimary)
	{
 		if (TString_Length(inout_browserSet->fDNSPrimary) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_DNS_PRIMARY_TAG,
											inout_browserSet->fDNSPrimary,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fDNSPrimary))
						 + 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fDNSSecondary)
	{
		if (TString_Length(inout_browserSet->fDNSSecondary) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_DNS_SECONDARY_TAG,
											inout_browserSet->fDNSSecondary,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fDNSSecondary))
						 + 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fDefaultStyleSheet)
	{
		if (TString_Length(inout_browserSet->fDefaultStyleSheet) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_DEFAULT_STYLE_SHEET_TAG,
											inout_browserSet->fDefaultStyleSheet,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fDefaultStyleSheet))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNavigatorAppCodeName)
	{
		if (TString_Length(inout_browserSet->fNavigatorAppCodeName) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_APP_CODE_NAME_TAG,
											inout_browserSet->fNavigatorAppCodeName,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorAppCodeName))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNavigatorAppName)
	{
		if (TString_Length(inout_browserSet->fNavigatorAppName) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_APP_NAME_TAG,
											inout_browserSet->fNavigatorAppName,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorAppName))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNavigatorAppVersion)
	{
		if (TString_Length(inout_browserSet->fNavigatorAppVersion) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_APP_VERSION_TAG,
											inout_browserSet->fNavigatorAppVersion,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorAppVersion))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNavigatorLanguage)
	{
		if (TString_Length(inout_browserSet->fNavigatorLanguage) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_LANGUAGE_TAG,
											inout_browserSet->fNavigatorLanguage,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorLanguage))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNavigatorPlatform)
	{
		if (TString_Length(inout_browserSet->fNavigatorPlatform) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_PLATFORM_TAG,
											inout_browserSet->fNavigatorPlatform,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorPlatform))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNavigatorUserAgent)
	{
		if (TString_Length(inout_browserSet->fNavigatorUserAgent) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_USER_AGENT_TAG,
											inout_browserSet->fNavigatorUserAgent,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorUserAgent))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fNoProxyHosts)
	{
		if (TString_Length(inout_browserSet->fNoProxyHosts) > 0)
			{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NO_PROXY_HOSTS_TAG,
											inout_browserSet->fNoProxyHosts,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNoProxyHosts))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fProxyHost)
	{
		if (TFixedString_Length(inout_browserSet->fProxyHost) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_IntToBuf(EBL_E_SETTINGS_PROXY_HOSTS_TAG,
											&inout_buffer[byteCount]);
			}
			byteCount += sizeof(slim_int);

			if (inout_buffer)
			{
				EBLSettingsManager_IntToBuf(TFixedString_Length(inout_browserSet->fProxyHost),
											&inout_buffer[byteCount]);
			}
			byteCount += sizeof(slim_int);

			if (inout_buffer)
			{
				slim_memcpy((void *)&inout_buffer[byteCount],
							(void *)TFixedString_Lock(inout_browserSet->fProxyHost),
							TFixedString_Length(inout_browserSet->fProxyHost));
				TFixedString_Unlock(inout_browserSet->fProxyHost);
			}
			byteCount += calculateAlignedBufferLen(TFixedString_Length(inout_browserSet->fProxyHost));
		}
	}
	if (inout_browserSet->fStartPage)
	{
		if (TURLString_Length(inout_browserSet->fStartPage) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_IntToBuf(EBL_E_SETTINGS_START_PAGE_TAG,
											&inout_buffer[byteCount]);
			}
			byteCount += sizeof(slim_int);

			if (inout_buffer)
			{
				EBLSettingsManager_IntToBuf(TURLString_Length(inout_browserSet->fStartPage),
											&inout_buffer[byteCount]);
			}
			byteCount += sizeof(slim_int);
	
			if (inout_buffer)
			{
				slim_memcpy((void *)&inout_buffer[byteCount],
							(void *)TURLString_Lock(inout_browserSet->fStartPage),
							TURLString_Length(inout_browserSet->fStartPage));
				TURLString_Unlock(inout_browserSet->fStartPage);
			}
			byteCount += calculateAlignedBufferLen(TURLString_Length(inout_browserSet->fStartPage));
		}
	}
	if (inout_browserSet->fNavigatorAppCodeName)
	{
		if (TString_Length(inout_browserSet->fNavigatorAppCodeName) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_NAVIGATOR_APP_CODE_NAME_TAG,
											inout_browserSet->fNavigatorAppCodeName,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fNavigatorAppCodeName))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_browserSet->fUserStyleSheet)
	{
		if (TString_Length(inout_browserSet->fUserStyleSheet) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_USER_STYLE_SHEET_TAG,
											inout_browserSet->fUserStyleSheet,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_browserSet->fUserStyleSheet))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fBookmarkPath)
	{
		if (TString_Length(inout_eblSet->fBookmarkPath) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_BOOKMARK_PATH_TAG,
											inout_eblSet->fBookmarkPath,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fBookmarkPath))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fCookiePath)
	{
		if (TString_Length(inout_eblSet->fCookiePath) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_COOKIES_PATH_TAG,
											inout_eblSet->fCookiePath,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fCookiePath))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fWebDataPath)
	{
		if (TString_Length(inout_eblSet->fWebDataPath) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_WEBDATA_PATH_TAG,
											inout_eblSet->fWebDataPath,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fWebDataPath))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fAuthDataPath)
	{
		if (TString_Length(inout_eblSet->fAuthDataPath) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_AUTHDATA_PATH_TAG,
											inout_eblSet->fAuthDataPath,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fAuthDataPath))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fVisitDataPath)
	{
		if (TString_Length(inout_eblSet->fVisitDataPath) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_VISITDATA_PATH_TAG,
											inout_eblSet->fVisitDataPath,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fVisitDataPath))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fSourceViewerCmdLine)
	{
		if (TString_Length(inout_eblSet->fSourceViewerCmdLine) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_SOURCEVIEWER_PATH_TAG,
											inout_eblSet->fSourceViewerCmdLine,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fSourceViewerCmdLine))
						+ 2 * sizeof(slim_int);
		}
	}
#ifdef BROWSERLIB_NETTV_BILD
	if (inout_browserSet->fCustomHttp)
	{
		if (TURLString_Length(inout_browserSet->fCustomHttp) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_IntToBuf(EBL_E_SETTINGS_START_PAGE_TAG,
					&inout_buffer[byteCount]);
			}
			byteCount += sizeof(slim_int);
			
			if (inout_buffer)
			{
				EBLSettingsManager_IntToBuf(TURLString_Length(inout_browserSet->fCustomHttp),
					&inout_buffer[byteCount]);
			}
			byteCount += sizeof(slim_int);
			
			if (inout_buffer)
			{
				slim_memcpy((void *)&inout_buffer[byteCount],
					(void *)TURLString_Lock(inout_browserSet->fCustomHttp),
					TURLString_Length(inout_browserSet->fCustomHttp));
				TURLString_Unlock(inout_browserSet->fCustomHttp);
			}
			byteCount += calculateAlignedBufferLen(TURLString_Length(inout_browserSet->fCustomHttp));
		}
	}
#endif
	if (inout_eblSet->fCustomValueChar0)
	{
		if (TString_Length(inout_eblSet->fCustomValueChar0) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_CUSTOM_CHAR_ONE_TAG,
											inout_eblSet->fCustomValueChar0,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fCustomValueChar0))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fCustomValueChar1)
	{
		if (TString_Length(inout_eblSet->fCustomValueChar1) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_CUSTOM_CHAR_TWO_TAG,
											inout_eblSet->fCustomValueChar1,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fCustomValueChar1))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fCustomValueChar2)
	{
		if (TString_Length(inout_eblSet->fCustomValueChar2) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_CUSTOM_CHAR_THREE_TAG,
											inout_eblSet->fCustomValueChar2,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fCustomValueChar2))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fCustomValueChar3)
	{
		if (TString_Length(inout_eblSet->fCustomValueChar3) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_CUSTOM_CHAR_FOUR_TAG,
											inout_eblSet->fCustomValueChar3,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fCustomValueChar3))
						+ 2 * sizeof(slim_int);
		}
	}
	if (inout_eblSet->fCustomValueChar4)
	{
		if (TString_Length(inout_eblSet->fCustomValueChar4) > 0)
		{
			if (inout_buffer)
			{
				EBLSettingsManager_StringToBuf(EBL_E_SETTINGS_CUSTOM_CHAR_FIVE_TAG,
											inout_eblSet->fCustomValueChar4,
											&inout_buffer[byteCount]);
			}
			byteCount += calculateAlignedBufferLen(TString_Length(inout_eblSet->fCustomValueChar4))
						+ 2 * sizeof(slim_int);
		}
	}

	*inout_bufferLen = byteCount;

	slim_handle_unlock(sm);
	slim_handle_unlock(self);
	
	return slim_true;
}

slim_bool EBLSettingsManager_DeserializeSettings(hEBL self, slim_byte* in_buffer,
												slim_int in_bufferLen,
												sEBLPrefSet* inout_eblset,
												TBrowserPrefSet* inout_browserset)
{
	slim_int		intTag;
	slim_int		tmpLength;
	slim_byte*		buf;
	slim_int		bufToRead = in_bufferLen;

	buf = in_buffer;

	inout_browserset->fFlag.fDNSPrimary = 0;
	inout_browserset->fFlag.fDNSSecondary = 0;
	inout_browserset->fFlag.fDefaultStyleSheet = 0;
	inout_browserset->fFlag.fNavigatorAppCodeName = 0;
	inout_browserset->fFlag.fNavigatorAppName = 0;
	inout_browserset->fFlag.fNavigatorAppVersion = 0;
	inout_browserset->fFlag.fNavigatorLanguage = 0;
	inout_browserset->fFlag.fNavigatorPlatform = 0;
	inout_browserset->fFlag.fNavigatorUserAgent = 0;
	inout_browserset->fFlag.fNoProxyHosts = 0;
	inout_browserset->fFlag.fProxyHost = 0;
	inout_browserset->fFlag.fStartPage = 0;
	inout_browserset->fFlag.fUserStyleSheet = 0;
	inout_eblset->fFlag.fBookmarkPath = 0;
	inout_eblset->fFlag.fCookiePath = 0;
	inout_eblset->fFlag.fWebDataPath = 0;
	inout_eblset->fFlag.fAuthDataPath = 0;
	inout_eblset->fFlag.fVisitDataPath = 0;
	inout_eblset->fFlag.fSourceViewerCmdLine = 0;

	inout_eblset->fFlag.fSwiftNaviStartMovePixel = 0;
	inout_eblset->fFlag.fSwiftNaviAccelerateLimit = 0;
	inout_eblset->fFlag.fSwiftNaviFriction = 0;
	inout_eblset->fFlag.fSwiftNaviProcessCycle = 0;
	inout_eblset->fFlag.fSwiftNaviFirstVelocity = 0;
	inout_eblset->fFlag.fSmartNaviStartTime = 0;

	inout_eblset->fFlag.fScriptInhibitExecute = 0;
	inout_eblset->fFlag.fScriptInhibitSrc = 0;
#ifdef BROWSERLIB_NETTV_BILD
	inout_browserset->fFlag.fCustomHttp= 0;
#endif
	inout_eblset->fFlag.fCustomValueChar0 = 0;
	inout_eblset->fFlag.fCustomValueChar1 = 0;
	inout_eblset->fFlag.fCustomValueChar2 = 0;
	inout_eblset->fFlag.fCustomValueChar3 = 0;
	inout_eblset->fFlag.fCustomValueChar4 = 0;

	while((bufToRead >= (2 * sizeof(slim_int))))
	{
		intTag = *buf;
		buf += sizeof(slim_int);
		bufToRead -= sizeof(slim_int);

		switch(intTag)
		{
			case EBL_E_SETTINGS_BROWSER_STRUCT_TAG:
			{
				tmpLength = *(slim_int *)buf;
				buf += sizeof(slim_int);
 				slim_memcpy((void*)&inout_browserset->fPref, (void*)buf,
							 tmpLength);
				buf += calculateAlignedBufferLen(tmpLength);
				bufToRead -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int));
				break;
			}
			case EBL_E_SETTINGS_CUSTOM_STRUCT_TAG:
			{
				tmpLength = *(slim_int *)buf;
				buf += sizeof(slim_int);
				slim_memcpy((void*)&inout_eblset->fPref, (void*)buf, tmpLength);
				buf += calculateAlignedBufferLen(tmpLength);
				bufToRead -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int));
				break;
			}
			case EBL_E_SETTINGS_DNS_PRIMARY_TAG:
			{

				EBL_readBufAndFillBrowserPref(inout_browserset, fDNSPrimary,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_DNS_SECONDARY_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fDNSSecondary,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_DEFAULT_STYLE_SHEET_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fDefaultStyleSheet,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NAVIGATOR_APP_CODE_NAME_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNavigatorAppCodeName,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NAVIGATOR_APP_NAME_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNavigatorAppName,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NAVIGATOR_APP_VERSION_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNavigatorAppVersion,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NAVIGATOR_LANGUAGE_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNavigatorLanguage,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NAVIGATOR_PLATFORM_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNavigatorPlatform,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NAVIGATOR_USER_AGENT_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNavigatorUserAgent,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_NO_PROXY_HOSTS_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fNoProxyHosts,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_PROXY_HOSTS_TAG:
			{
				slim_int tmpLength = *buf;

				buf += sizeof(slim_int);
				EBL_setBrowserPrefSet(inout_browserset, fProxyHost,
								FixedString_NewSS(buf, tmpLength));
				buf += calculateAlignedBufferLen(tmpLength);
				bufToRead -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int));
				break;
			}
			case EBL_E_SETTINGS_START_PAGE_TAG:
			{
				slim_int tmpLength = *buf;

				buf += sizeof(slim_int);
				EBL_setBrowserPrefSet(inout_browserset, fStartPage,
								URLString_NewSS(buf, tmpLength));
				buf += calculateAlignedBufferLen(tmpLength);
				bufToRead -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int));
				break;
			}
			case EBL_E_SETTINGS_USER_STYLE_SHEET_TAG:
			{
				EBL_readBufAndFillBrowserPref(inout_browserset, fUserStyleSheet,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_BOOKMARK_PATH_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fBookmarkPath,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_COOKIES_PATH_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fCookiePath,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_WEBDATA_PATH_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fWebDataPath,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_AUTHDATA_PATH_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fAuthDataPath,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_VISITDATA_PATH_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fVisitDataPath,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_SOURCEVIEWER_PATH_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fSourceViewerCmdLine,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_CUSTOM_CHAR_ONE_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fCustomValueChar0,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_CUSTOM_CHAR_TWO_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fCustomValueChar1,
												   buf, &bufToRead);
			}
			case EBL_E_SETTINGS_CUSTOM_CHAR_THREE_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fCustomValueChar2,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_CUSTOM_CHAR_FOUR_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fCustomValueChar3,
												   buf, &bufToRead);
				break;
			}
			case EBL_E_SETTINGS_CUSTOM_CHAR_FIVE_TAG:
			{
				EBL_readBufAndFillPref(inout_eblset, fCustomValueChar4,
												   buf, &bufToRead);
				break;
			}
			default:
			{
				/* read dummy value */
				tmpLength = *(slim_int *)buf;
				buf += sizeof(slim_int);
				buf += calculateAlignedBufferLen(tmpLength);
				bufToRead -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int));
			}
		}
	}

	return slim_true;
}
