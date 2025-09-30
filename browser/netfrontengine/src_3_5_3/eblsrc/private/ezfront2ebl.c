/*
	ezfront2ebl.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"

#ifdef EBL_USE_OLD_API

#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include <wmlspprt.h>
#include "slim/wave/wvpeer.h"

#include "ezfront.h"

/*****************************************************************************
 *	EZFront Wrapping API
 *****************************************************************************/
hEZFront EZBFront_initialize(void* pd, EZBFront_CB_setTimer timerproc,
							 void* timerprocarg,
							 EZBFront_CB_handleCommand precommandproc,
							 EZBFront_CB_handleCommand postcommandproc,
							 sEZBEnvironmentPrefs in_envPrefs,
							 void* in_arg)
{
	sEBLEnvironmentPrefs	envPrefs;

	slim_memset(&envPrefs, 0, sizeof(sEBLEnvironmentPrefs));
	slim_memcpy(&envPrefs, &in_envPrefs, sizeof(sEBLEnvironmentPrefs));

	return EBL_initialize(pd,
						  (EBL_onSetTimerType)timerproc, timerprocarg,
						  (EBL_onCommandType)precommandproc,
						  (EBL_onCommandType)postcommandproc,
						  envPrefs, in_arg);
}

void EZBFront_finalize(hEZFront self, void* pd)
{
	EBL_finalize(self, pd);	
}

void EZBFront_SetMouseMoveRate(hEZFront self, slim_int in_rate)
{
	EBL_setMouseMoveRate(self, in_rate);
}

void EZFront_RecoverMemory(TBrowserMain *in_self, slim_int in_flag)
{
}

void EZBFront_RegisterCB_recoverMemory(hEZFront self,
									   EZBFront_CB_recoverMemory in_proc,
									   void* in_arg)
{
	EBL_setRecoverMemoryCB(self, in_proc, in_arg);
}

#ifdef EZB_USE_COOKIE_MANAGER
void EZBFront_Cookies_saveToBuffer(hEZFront self, slim_char* out_buf, slim_int* inout_bufLen)
{
	EBL_saveCookiesToBuffer(self, out_buf, inout_bufLen);
}

slim_bool EZBFront_Cookies_loadFromBuffer(hEZFront self, slim_char* in_buf, slim_int in_bufLen)
{
	EBL_loadCookiesFromBuffer(self, in_buf, in_bufLen);
}

void EZBFront_Cookies_enumAll(hEZFront self, void* in_arg, EZBFront_CB_cookie in_proc)
{
	EBL_enumAllCookies(self, in_arg, in_proc);
}

void EZBFront_Cookies_deleteAll(hEZFront self)
{
	EBL_deleteAllCookies(self);
}

slim_int EZBFront_Cookies_delete(hEZFront self, slim_char* in_name,
								 slim_char* in_value, slim_char* in_domain,
								 slim_char* in_path)
{
	EBL_deleteCookie(self, in_name, in_value, in_domain, in_path);
}

void EZBFront_Cookies_clearAndDeleteFile(hEZFront self,
										 slim_char* in_filename)
{
	EBL_clearCookiesAndDeleteFile(self, in_filename);
}

void EZBFront_Cookies_loadFromFile(hEZFront self, slim_char* in_filename)
{
	EBL_loadCookiesFromFile(self, in_filename);
}

void EZBFront_Cookies_saveToFile(hEZFront self, slim_char* in_filename)
{
	EBL_saveCookiesToFile(self, in_filename);
}
#endif /* COOKIE MANAGER */

#ifdef EZB_USE_CERTIFICATE_MANAGER
void EZBFront_Certificate_enumAll(hEZFront self, void* in_arg, slim_int in_certType,
								   EZBFront_CB_certificate in_proc)
{
	EBL_enumAllCertificates(self, in_arg, in_certType, in_proc);
}
#endif

void EZBFront_Plugins_enumAll(hEZFront self, void* in_arg, EZBFront_CB_plugins in_proc)
{
	EBL_enumAllPlugins(self, in_arg, (EBL_onEnumPluginType)in_proc);
}

void EZBFront_Plugin_enablePlugin(hEZFront self, slim_char *in_name, slim_bool in_enable)
{
	EBL_enablePlugin(self, in_name, in_enable);
}

void EZBFront_BrowserPrefSet_initialize(TBrowserPrefSet* in_set, slim_bool in_default)
{
	EBL_initializeBrowserPrefSet(in_set, in_default);
}

void EZBFront_BrowserPrefSet_finalize(TBrowserPrefSet* in_set)
{
	EBL_finalizeBrowserPrefSet(in_set);
}

void EZBFront_PrefSet_initialize(sEZBFrontPrefSet* in_set, slim_bool in_default)
{
	EBL_initializeEBLPrefSet((sEBLPrefSet *)in_set, in_default);
}

void EZBFront_PrefSet_finalize(sEZBFrontPrefSet* in_set)
{
	EBL_finalizeEBLPrefSet((sEBLPrefSet *)in_set);
}

void EZBFront_PrefSet_setPref(hEZFront self, TBrowserPrefSet* in_browserSet, sEZBFrontPrefSet* in_ezfrontSet)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    EBL_activatePrefSets(self, in_browserSet, (sEBLPrefSet *)in_ezfrontSet, slim_nil);
#else
	EBL_activatePrefSets(self, in_browserSet, (sEBLPrefSet *)in_ezfrontSet);
#endif
}

TBrowser* EZBFront_getBrowser(hEZFront self)
{
	return EBL_getBrowser(self);
}

TWave* EZBFront_getWave(hEZFront self)
{
	return EBL_getWave(self);
}

TBrowserLib* EZBFront_getBrowserLib(hEZFront self)
{
	return EBL_getBrowserLib(self);
}

TPWSGlobalContext*	EZBFront_getGlobalPlateContext(hEZFront self)
{
	return EBL_getGlobalPlateContext(self);
}

slim_bool EZBFront_Register_Plugin(hEZFront self, EZBFront_CB_registerPlugin registerproc)
{
	return EBL_registerPlugin(self, registerproc);
}

void EZBFront_Settings_setProxy(hEZFront self, slim_char* in_proxy_addr, slim_int in_proxy_port)
{
	EBL_setProxy(self, in_proxy_addr, in_proxy_port);
}

void EZBFront_Settings_setDNS(hEZFront self, slim_char* in_primary, slim_char* in_secondary)
{
	EBL_setDNS(self, in_primary, in_secondary);
}

void EZBFront_Settings_setDefaultStyleSheet(hEZFront self, slim_char* in_s)
{
	EBL_setDefaultStyleSheet(self, in_s);
}

slim_int EZBFront_Settings_loadDefaultStyleSheet(hEZFront self, slim_char* in_stylesheet)
{
	return EBL_loadDefaultStyleSheet(self, in_stylesheet);
}

void EZBFront_Settings_setAcceptCookies(hEZFront self, slim_int in_mode)
{
	EBL_setAcceptCookies(self, in_mode);
}


void EZBFront_onPaint(hEZFront self)
{
	EBL_sendPaintEvent(self);
}

void EZBFront_onPaintRect(hEZFront self, TRect* in_rect)
{
	EBL_sendPaintRectEvent(self, in_rect);
}

void EZBFront_Settings_setDefaultPanelSize(hEZFront self, slim_int in_width, slim_int in_height)
{
	EBL_setDefaultPanelSize(self, in_width, in_height);
}

void EZBFront_Settings_setPopupBlock(hEZFront self, slim_int in_block)
{
	EBL_enablePopupBlocker(self, in_block);
}

slim_int EZBFront_Settings_getPopupBlock(hEZFront self)
{
	return EBL_getPopupBlockerStatus(self);
}

void EZBFront_Settings_setScrollBarSize(hEZFront self, slim_int in_size)
{
	EBL_setScrollBarSize(self, in_size);
}

void EZBFront_onResize(hEZFront self, slim_int in_width, slim_int in_height)
{
	EBL_sendResizeEvent(self, in_width, in_height);
}

void EZBFront_Settings_setRapidRendering(hEZFront self, slim_bool in_rapid)
{
	EBL_setRapidRendering(self, in_rapid);
}

void EZBFront_Settings_setUserAgent(hEZFront self, slim_char* in_user_agent)
{
	EBL_setUserAgent(self, in_user_agent);
}

void EZBFront_onMouseEvent(hEZFront self, slim_int in_event_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_delta)
{
	EBL_sendMouseEvent(self, in_event_type, in_x, in_y, in_modifiers, in_delta);
}

void EZBFront_onKeyPress(hEZFront self, slim_word keycode, slim_word keychar)
{
	EBL_sendKeyPressEvent(self, keycode, keychar);
}

void EZBFront_onKeyRelease(hEZFront self, slim_word keycode, slim_word keychar)
{
	EBL_sendKeyReleaseEvent(self, keycode, keychar);
}

void EZBFront_RegisterCB_focusinfo(hEZFront self,
							EZBFront_CB_focusinfo in_proc, void *in_arg)
{
	EBL_setFocusInfoCB(self, in_proc, in_arg);
}
void EZBFront_RegisterCB_scrollinfo(hEZFront self, EZBFront_CB_scrollinfo in_proc,
									void *in_arg)
{
	EBL_setScrollInfoCB(self, in_proc, in_arg);
}

TFocusHandler* EZBFront_Register_FocusHandler(hEZFront self, TFocusHandler *in_handler)
{
	return EBL_setFocusHandler(self, in_handler);
}

void EZBFront_completeTextInput(hEZFront self)
{	
	EBL_completeTextInput(self);
}

void EZBFront_FileUpload_setSelectedFile(hEZFront self, void *in_control,
										 slim_char* in_buf)
{
	EBL_setSelectedUploadFile(self, in_control, in_buf);
}

void EZBFront_completeFileSelection(hEZFront self)
{	
	EBL_completeFileSelection(self);
}

void EZBFront_RegisterCB_textEditor(hEZFront self, EZBFront_CB_textEditor in_proc, void* in_arg)
{
	EBL_setTextInputCB(self, (EBL_onTextInputType)in_proc, in_arg);
}

void EZBFront_RegisterCB_FileUpload(hEZFront self,
									EZBFront_CB_fileControlBrowseProc in_filecontrolproc,
									void* in_arg)
{
	EBL_setFileUploadCB(self, in_filecontrolproc, in_arg);
}

void EZBFront_RegisterCB_uiControl(hEZFront self,
								   EZBFront_CB_uiControl in_proc, void* in_arg)
{
	EBL_setUIUpdateCB(self, (EBL_onUIUpdateType)in_proc, in_arg);
}

#ifdef EZB_USE_DOWNLOADER
void EZBFront_RegisterCB_downloader(hEZFront self, EZBFront_CB_downloader in_proc,
									void* in_arg)
{
	EBL_setDownloaderCB(self, in_proc, in_arg);
}
#endif

void EZBFront_RegisterCB_WMLButtons(hEZFront self, EZBFront_CB_WMLButtons in_proc,
									void* in_arg)
{
	EBL_setWMLButtonsUpdateCB(self, (EBL_onWMLButtonsType)in_proc, in_arg);
}

void EZBFront_textEditorGetText(hEZFront self, void* in_arg, slim_char* inout_buf, slim_int* inout_buflen)
{
	EBL_getTextInput(self, in_arg, inout_buf, inout_buflen);
}

void EZBFront_textEditorSetText(hEZFront self, void* in_arg, slim_char* in_buf, slim_int in_buflen)
{
	EBL_setTextInput(self, in_arg, in_buf, in_buflen);
}

slim_bool EZBFront_Settings_loadFromFile(hEZFront self, slim_char* in_filename,
									sEZBFrontPrefSet* inout_ezfrontPref,
									TBrowserPrefSet* inout_browserPref)
{
	return EBL_loadSettingsFromFile(self, in_filename,
									(sEBLPrefSet *)inout_ezfrontPref,
									inout_browserPref);
}

slim_bool EZBFront_Settings_saveToFile(hEZFront self, slim_char* in_filename,
									   sEZBFrontPref* in_ezfrontPref,
									   TBrowserPref* in_browserPref)
{
	return EBL_saveSettingsToFile(self, in_filename, (sEBLPref *)in_ezfrontPref,
								  in_browserPref);
}

slim_bool EZBFront_Settings_loadFromBuffer(hEZFront self, slim_byte* in_buffer,
									  slim_int in_bufferLen,
									  sEZBFrontPrefSet* inout_ezfrontPref,
									  TBrowserPrefSet* inout_browserPref)
{
	return EBL_loadSettingsFromBuffer(self, in_buffer, in_bufferLen,
									  (sEBLPrefSet *)inout_ezfrontPref,
									  inout_browserPref);
}

slim_bool EZBFront_Settings_saveToBuffer(hEZFront self, slim_byte* inout_buffer,
									slim_int* inout_bufferLen,
									sEZBFrontPref* in_ezfrontPref,
									TBrowserPref* in_browserPref)
{
	return EBL_saveSettingsToBuffer(self, inout_buffer, inout_bufferLen,
									(sEBLPref *)in_ezfrontPref,
									in_browserPref);
}

slim_bool EZBFront_Settings_loadEnvSettings(hEZFront self, sEZBEnvironmentPrefs *in_envPrefs)
{
	return EBL_loadEnvSettings(self, (sEBLEnvironmentPrefs *)in_envPrefs);
}

slim_bool EZBFront_Bookmark_setMax(hEZFront self, slim_int in_maxNumber)
{
	return EBL_setMaxBookmarkCount(self, in_maxNumber);
}

slim_bool EZBFront_History_setMax(hEZFront self, slim_int in_maxNumber)
{
	return EBL_setMaxHistoryItems(self, in_maxNumber);
}

slim_int EZBFront_Bookmark_add(hEZFront self, slim_char* in_url,
								slim_char* in_title,
								slim_char* in_description,
								slim_int in_category,
								slim_char* in_customValueOne,
								slim_char* in_customValueTwo,
								slim_char* in_customValueThree)
{
	return EBL_addBookmark(self, in_url, in_title, in_description, in_category,
						   in_customValueOne, in_customValueTwo, in_customValueThree);
}

slim_bool EZBFront_Bookmark_delete(hEZFront self, slim_int in_id, slim_int in_category)
{
	return EBL_deleteBookmark(self, in_id, in_category);
}

void EZBFront_Bookmark_deleteAll(hEZFront self)
{
	EBL_deleteAllBookmarks(self);
}

slim_bool EZBFront_Bookmark_update(hEZFront self, slim_int* in_out_id, slim_char* in_url,
		  slim_char* in_title, slim_char* in_description, slim_int in_category,
		  slim_int in_categoryOld, slim_char* in_customValueOne, slim_char* in_customValueTwo,
		  slim_char* in_customValueThree)
{
	return EBL_editBookmark(self, in_out_id, in_url, in_title, in_description, in_category, in_categoryOld, in_customValueOne, in_customValueTwo, in_customValueThree);
}

slim_int EZBFront_Bookmark_getFirst(hEZFront self, slim_char* out_url, slim_int* in_out_urlLen,
									slim_char* out_title, slim_int* in_out_titleLen,
									slim_char* out_description, slim_int* in_out_descriptionLen,
									slim_int in_category, slim_char* out_customValueOne,
									slim_int* in_out_customValueOneLen, slim_char* out_customValueTwo,
									slim_int* in_out_customValueTwoLen, slim_char* out_customValueThree,
									slim_int* in_out_customValueThreeLen)
{
	return EBL_getFirstBookmark(self, out_url, in_out_urlLen, out_title,
								in_out_titleLen, out_description,
								in_out_descriptionLen, in_category,
								out_customValueOne, in_out_customValueOneLen,
								out_customValueTwo, in_out_customValueTwoLen,
								out_customValueThree, in_out_customValueThreeLen);
}

slim_int EZBFront_Bookmark_getNext(hEZFront self, slim_char* out_url,
								   slim_int* in_out_urlLen, slim_char* out_title,
								   slim_int* in_out_titleLen, slim_char* out_description,
								   slim_int* in_out_descriptionLen, slim_int in_category,
								   slim_char* out_customValueOne, slim_int* in_out_customValueOneLen,
								   slim_char* out_customValueTwo, slim_int* in_out_customValueTwoLen,
								   slim_char* out_customValueThree, slim_int* in_out_customValueThreeLen)
{
	return EBL_getNextBookmark(self, out_url, in_out_urlLen, out_title,
							   in_out_titleLen, out_description,
							   in_out_descriptionLen, in_category,
							   out_customValueOne, in_out_customValueOneLen,
							   out_customValueTwo, in_out_customValueTwoLen,
							   out_customValueThree, in_out_customValueThreeLen);
}

slim_int EZBFront_Bookmark_getNth(hEZFront self, slim_int in_id, slim_char *out_url,
								  slim_int *inout_urlLen, slim_char *out_title,
								  slim_int* inout_titleLen, slim_char* out_description,
								  slim_int* inout_descriptionLen, slim_int in_category,
								  slim_char* out_customValueOne, slim_int* inout_customValueOneLen,
								  slim_char* out_customValueTwo, slim_int* inout_customValueTwoLen,
								  slim_char* out_customValueThree, slim_int* inout_customValueThreeLen)
{
	return EBL_getNthBookmark(self, in_id, out_url, inout_urlLen, out_title,
							  inout_titleLen, out_description,
							  inout_descriptionLen, in_category,
							  out_customValueOne, inout_customValueOneLen,
							  out_customValueTwo, inout_customValueTwoLen,
							  out_customValueThree, inout_customValueThreeLen);
}

slim_int EZBFront_Bookmark_getIfExists(hEZFront self, slim_char* in_url,
		 slim_int* out_category)
{
	return EBL_getBookmarkByURL(self, in_url, out_category);
}

slim_int EZBFront_Bookmark_getCountInCategory(hEZFront self, slim_int in_category)
{
	return EBL_getBookmarkCountInCategory(self, in_category);
}

slim_int EZBFront_Bookmark_getAllCount(hEZFront self)
{
	return EBL_getAllBookmarkCount(self);
}

slim_bool EZBFront_History_update(hEZFront self, slim_int in_id,
								  slim_char* in_customValue)
{
	return EBL_editHistoryItem(self, in_id, in_customValue);
}

slim_bool EZBFront_History_deleteItem(hEZFront self, slim_int in_id)
{
	return EBL_deleteHistoryItem(self, in_id);
}

void EZBFront_History_deleteAll(hEZFront self)
{
	EBL_deleteAllHistoryItems(self);
}

slim_int EZBFront_History_getFirst(hEZFront self, slim_char* out_url,
								   slim_int* in_out_urlLen, slim_char* out_title,
								   slim_int* in_out_titleLen,
								   slim_char* out_thumbnail,
								   slim_int* in_out_thumbnailLen)
{
	return EBL_getFirstHistoryItem(self, out_url, in_out_urlLen, out_title,
								   in_out_titleLen, out_thumbnail,
								   in_out_thumbnailLen);
}

slim_int EZBFront_History_getNext(hEZFront self, slim_char* out_url,
								  slim_int* in_out_urlLen, slim_char* out_title,
								  slim_int* in_out_titleLen, slim_char* out_thumbnail,
								  slim_int* in_out_thumbnailLen)
{
	return EBL_getNextHistoryItem(self, out_url, in_out_urlLen, out_title,
								  in_out_titleLen, out_thumbnail,
								  in_out_thumbnailLen);
}

slim_int EZBFront_History_getCount(hEZFront self)
{
	return EBL_getHistoryItemsCount(self);
}

slim_int EZBFront_Category_getFirst(hEZFront self, slim_char* in_out_categoryName,
 								    slim_int* in_out_categoryNameLength,
 								    slim_int* out_customValueOne, slim_int* out_customValueTwo)
{
	return EBL_getFirstBookmarkCategory(self, in_out_categoryName, in_out_categoryNameLength,
								out_customValueOne, out_customValueTwo);
}

slim_int EZBFront_Category_getNext(hEZFront self, slim_char* in_out_categoryName,
								   slim_int* in_out_categoryNameLength,
								   slim_int* out_customValueOne,
								   slim_int* out_customValueTwo)
{
	return EBL_getNextBookmarkCategory(self, in_out_categoryName,
									   in_out_categoryNameLength, out_customValueOne,
									   out_customValueTwo);
}

slim_int EZBFront_Category_add(hEZFront self, slim_char* in_categoryName,
		 slim_int in_customValueOne, slim_int customValueTwo)
{
	return EBL_addBookmarkCategory(self, in_categoryName, in_customValueOne, customValueTwo);
}

slim_bool EZBFront_Category_update(hEZFront self, slim_int in_id,
								  slim_char* in_categoryName,
								  slim_int in_customValueOne,
								  slim_int in_customValueTwo)
{
	return EBL_editBookmarkCategory(self, in_id, in_categoryName,
									  in_customValueOne, in_customValueTwo);
}

slim_bool EZBFront_Category_delete(hEZFront self, slim_int in_categoryID, slim_int move)
{
	return EBL_deleteBookmarkCategory(self, in_categoryID, move);
}

slim_int EZBFront_Category_getCount(hEZFront self)
{
	return EBL_getBookmarkCategoryCount(self);
}

void EZBFront_Settings_getSnapshot(hEZFront self, TBrowserPref* out_browserPrefs,
								   sEZBFrontPref* out_ezfrontPrefs)
{
	EBL_getSettingsSnapshot(self, out_browserPrefs, (sEBLPref*)out_ezfrontPrefs);
}

void EZBFront_WML_enterButton(hEZFront self, slim_int in_arg, slim_int in_index) 
{
	EBL_sendWMLEnterButtonEvent(self, in_arg, in_index) ;
}

slim_pix EZBFront_VisitManager_getFirstVisitString(hEZFront self,
												   slim_char *out_buf,
												   slim_int *out_buflen)
{
	return EBL_getFirstVisitString(self, out_buf, out_buflen);
}

slim_pix EZBFront_VisitManager_getNextVisitString(hEZFront self, slim_pix in_pix,
												  slim_char *out_buf,
												  slim_int *out_buflen)
{
	return EBL_getNextVisitString(self, in_pix, out_buf, out_buflen);
}

#ifdef EZB_USE_DRAWATONCE

void EZBFront_EnableDrawAtOnce(hEZFront self, slim_bool in_enable)
{
	EBL_enableDrawAtOnce(self, in_enable);
}

#endif


#ifdef EZB_USE_WEBDATA_MANAGER

TWebDataManager* EZBFront_getWebDataManager(hEZFront self)
{
	return EBL_getWebDataManager(self);
}

TWebDataIterator* EZBFront_getRelatedWebData(hEZFront self, TAWSControl in_textbox)
{
	return EBL_getRelatedWebData(self, in_textbox);
}

#endif

/*****************************************************************************
 *	EZPanel Wrapping API
 *****************************************************************************/

void EZBPanel_move(hEZPanel self, slim_int in_x, slim_int in_y, 
						slim_int in_width, slim_int in_height)
{
	EBLPanel_move(self, in_x, in_y, in_width, in_height);
}

hEZPanel EZBFront_panelCreate(hEZFront self)
{
	return EBL_createPanel(self);
}

hEZPanel EZBFront_panelCreateCustom(hEZFront self, slim_int in_x, slim_int in_y,
									slim_int in_width, slim_int in_height)
{
	return EBL_createCustomPanel(self, in_x, in_y, in_width, in_height);
}

hEZFront EZBPanel_getEZFrontInstance(hEZPanel self)
{
	return EBLPanel_getEBLInstance(self);
}

slim_int EZBPanel_setLocation(hEZPanel self, slim_char* in_url)
{
	return EBLPanel_setLocation(self, in_url);
}

slim_int EZBPanel_openStartPage(hEZPanel self)
{
	return EBLPanel_openStartPage(self);
}

void EZBPanel_setFocusHandlerType(hEZPanel self, slim_int in_type)
{
	EBLPanel_setFocusHandlerType(self, in_type);
}

void EZBPanel_FocusInfo_getURL(hEZPanel self, slim_char *inout_buffer, slim_int *inout_bufferLen)
{
	EBLPanel_getFocusedURL(self, inout_buffer, inout_bufferLen);
}

void EZBPanel_setMHT(hEZPanel self, slim_char* in_buf, slim_int in_len)
{
	EBLPanel_setMHT(self, in_buf, in_len);
}

slim_int EZBPanel_setMHTAndRead(hEZPanel self, void* in_arg,
								EZBPanel_CB_rwProc in_rw_proc,
								slim_int in_block_len)
{
	return EBLPanel_setMHTAndRead(self, in_arg,
								  (EBLPanel_onReadWriteType)in_rw_proc,
								  in_block_len);
}

slim_int EZBPanel_savePageToMHTAndWrite(hEZPanel self, void* in_arg,
										EZBPanel_CB_rwProc in_rw_proc,
										slim_int in_block_len)
{
	return EBLPanel_savePageToMHTAndWrite(self, in_arg,
												   (EBLPanel_onReadWriteType)in_rw_proc,
												   in_block_len);
}

void EZBPanel_openPageFromFile(hEZPanel self, slim_char* in_filename)
{
	EBLPanel_openPageFromFile(self, in_filename);
}

slim_int EZBPanel_savePageToFile(hEZPanel self, slim_char* in_filename)
{
	return EBLPanel_savePageToFile(self, in_filename);
}

void EZBPanel_abort(hEZPanel self)
{
	EBLPanel_abort(self);
}

void EZBPanel_deleteByIndex(hEZFront self, slim_int in_index)
{
	EBL_deletePanelByIndex(self, in_index);
}

void EZBPanel_delete(hEZPanel self)
{
	EBLPanel_delete(self);
}

void EZBPanel_activate(hEZPanel self)
{
	EBLPanel_activate(self);
}

void EZBPanel_activateByIndex(hEZFront self, slim_int in_index)
{
	EBL_activateByIndex(self, in_index);
}

void EZBPanel_gotoBackForw(hEZPanel self, slim_int in_pos)
{
	EBLPanel_gotoBackForw(self, in_pos);
}

void EZBPanel_gotoHomepage(hEZPanel self)
{
	EBLPanel_gotoHomepage(self);
}

slim_bool EZBPanel_canBackForw(hEZPanel self, slim_int in_pos)
{
	return EBLPanel_canBackForw(self, in_pos);
}

slim_bool EZBPanel_canBackForwWithStrings(hEZPanel self, slim_int in_pos,
										  slim_char* out_url,
										  slim_int* inout_urllen,
										  slim_char* out_title,
										  slim_int* inout_titlelen)
{
	return EBLPanel_canBackForwWithStrings(self, in_pos, out_url, inout_urllen,
										   out_title, inout_titlelen);
}

void EZBPanel_clearPanelHistory(hEZPanel self, slim_bool in_back, slim_bool in_forward)
{
	EBLPanel_clearPanelHistory(self, in_back, in_forward);
}

slim_int EZBPanel_reload(hEZPanel self, slim_int in_mode)
{
	return EBLPanel_reload(self, in_mode);
}

hEZPanel EZBFront_findPanelBW(hEZFront self, TBrowserWindow* in_bw)
{
	return EBL_findPanelBW(self, in_bw);
}

void EZBPanel_setWrapMode(hEZPanel self, EZBWrapMode in_wrap)
{
	EBLPanel_setWrapMode(self, in_wrap);
}

EZBWrapMode EZBPanel_getWrapMode(hEZPanel self)
{
	return EBLPanel_getWrapMode(self);
}

void EZBPanel_setBrowsingMode(hEZPanel self, EZBBrowsingMode in_mode)
{
	EBLPanel_setBrowsingMode(self, in_mode);
}

EZBBrowsingMode EZBPanel_getBrowsingMode(hEZPanel self)
{
	return EBLPanel_getBrowsingMode(self);
}

void EZBPanel_setDoctypeMode(hEZPanel self, EZBDoctypeMode in_doctypemode)
{
	EBLPanel_setDoctypeMode(self, in_doctypemode);
}

slim_bool EZBPanel_getHistoryItem(hEZPanel self, slim_int in_n,
								  TURLString *out_url, TString *out_title,
								  slim_int *out_charset)
{
	return EBLPanel_getHistoryItem(self, in_n, out_url, out_title, out_charset);
}

slim_int EZBPanel_getHistoryBookmarkID(hEZPanel self, slim_bool* out_present)
{
	return EBLPanel_getHistoryBookmarkID(self, out_present);
}

void EZBPanel_setMag(hEZPanel self, slim_int in_numer, slim_int in_denom)
{
	EBLPanel_setMag(self, in_numer, in_denom);
}

void EZBPanel_getMag(hEZPanel self, slim_int *inout_numer,
					 slim_int *inout_denom)
{
	EBLPanel_getMag(self, inout_numer, inout_denom);
}

void EZBPanel_setTextMag(hEZPanel self, slim_int in_numer, slim_int in_denom)
{
	EBLPanel_setTextMag(self, in_numer, in_denom);
}

void EZBPanel_getPageSource(hEZPanel self, slim_char *inout_pagesource, slim_int *inout_len)
{
	EBLPanel_getPageSource(self, inout_pagesource, inout_len);
}

void EZBPanel_setImageSelectMode(hEZPanel self, slim_bool in_image_sel)
{
	EBLPanel_setImageSelectMode(self, in_image_sel);
}

TContent EZBPanel_selectedImageData(hEZPanel self)
{
	return EBLPanel_selectedImageData(self);
}

slim_int EZBPanel_saveSelectedImage(hEZPanel self, slim_char *in_file_name)
{
	return EBLPanel_saveSelectedImage(self, in_file_name);
}

void EZBPanel_setEncoding(hEZPanel self, slim_int in_charset,
						  slim_int in_langset)
{
	EBLPanel_setEncoding(self, in_charset, in_langset);
}

void EZBPanel_getTitle(hEZPanel self, slim_char* out_title,
					   slim_int* inout_titlelen)
{
	EBLPanel_getTitle(self, out_title, inout_titlelen);
}

void EZBPanel_getURL(hEZPanel self, slim_char* out_url, slim_int* inout_urllen)
{
	EBLPanel_getURL(self, out_url, inout_urllen);
}

void EZBPanel_getProgressSecureStatus(hEZPanel self, slim_int* out_progress,
									  slim_bool* out_secure)
{
	EBLPanel_getProgressSecureStatus(self, out_progress, out_secure);
}

TBrowserWindow* EZBPanel_getBrowserWindow(hEZPanel self)
{
	return EBLPanel_getBrowserWindow(self);
}

slim_bool EZBPanel_searchText(hEZPanel self, slim_char *in_s, slim_int in_len,
							  slim_int in_flag)
{
	return EBLPanel_searchText(self, in_s, in_len, in_flag);
}

void EZBPanel_enableVirtualPointer(hEZPanel self, slim_bool in_enable)
{
	EBLPanel_enableVirtualPointer(self, in_enable);
}

void EZBPanel_scrollTo(hEZPanel self, slim_int in_x, slim_int in_y)
{
	EBLPanel_scrollTo(self, in_x, in_y);
}

void EZBPanel_selectAll(hEZPanel self)
{
	EBLPanel_selectAll(self);
}

void EZBPanel_clearAll(hEZPanel self)
{
	EBLPanel_clearSelectedText(self);
}

void EZBPanel_scrollBy(hEZPanel self, slim_int in_x, slim_int in_y)
{
	EBLPanel_scrollBy(self, in_x, in_y);
}

void EZBPanel_getSelectedText(hEZPanel self, slim_char *inout_text, slim_int *inout_len)
{
	EBLPanel_getSelectedText(self, inout_text, inout_len);
}

void EZBPanel_getControlInfo(hEZPanel self, TAWSControl in_control, TAWSControlInfo *out_info)
{
	EBLPanel_getControlInfo(self, in_control, out_info);
}

#ifdef STB_PATCHES_122
/* Defined wrapper here because old projects might use this function */
hEZPanel EZBFront_getCurrentPanel(hEZFront self)
{
	return EBL_GetCurrentPanel(self);
}
#endif

#endif /* #ifdef EBL_USE_OLD_API */
