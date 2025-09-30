/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* nf_autocruise.c */

SLIM_API slim_bool TWWWCruiser_Initialize(TWWWCruiser *self, TBrowser *in_browser, slim_int in_cache_mode, slim_int in_pscache_mode);
SLIM_API void TWWWCruiser_Finalize(TWWWCruiser *self);
SLIM_API TBrowserWindow * TWWWCruiser_BrowserWindow(TWWWCruiser *self);
SLIM_API void TWWWCruiser_SetDownloadCommandHandler(TWWWCruiser *self, TBrowserCommandHandler *in_handler);
SLIM_API void TWWWCruiser_SetCruiseCommandHandler(TWWWCruiser *self, TBrowserCommandHandler *in_handler);
SLIM_API slim_bool TWWWCruiser_RegisterEntrySpec(TWWWCruiser *self, TWWWCruiserEntrySpec *in_spec);
SLIM_API TURLString TWWWCruiser_CurrentURL(TWWWCruiser *self);
SLIM_API TURLString TWWWCruiser_CurrentRefererURL(TWWWCruiser *self);
SLIM_API TURLString TWWWCruiser_CurrentTopURL(TWWWCruiser *self);
SLIM_API slim_int TWWWCruiser_CurrentDepth(TWWWCruiser *self);
SLIM_API TURLString TWWWCruiser_NextURL(TWWWCruiser *self);
SLIM_API slim_int TWWWCruiser_StartCurrentURL(TWWWCruiser *self);
SLIM_API slim_int TWWWCruiser_Progress(TWWWCruiser *self);
#ifdef SLIM_CONFIG_USE_PAGESAVE
SLIM_API void TWWWCruiser_PreparePageSaveSerialize(TWWWCruiser *self, TBrowserPageSaveInfo *in_info, slim_char *in_filename, slim_int in_len);
#endif
SLIM_API void TWWWCruiserEntrySpec_Initialize(TWWWCruiserEntrySpec *self);
SLIM_API void TWWWCruiserEntrySpec_Finalize(TWWWCruiserEntrySpec *self);
SLIM_API slim_bool TWWWCruiserEntrySpec_SetURL(TWWWCruiserEntrySpec *self, TURLString in_url);
SLIM_API slim_bool TWWWCruiserEntrySpec_SetReferer(TWWWCruiserEntrySpec *self, TURLString in_referer);
SLIM_API void TWWWCruiserEntrySpec_SetFlag(TWWWCruiserEntrySpec *self, slim_int in_flag);
SLIM_API void TWWWCruiserEntrySpec_SetDepth(TWWWCruiserEntrySpec *self, slim_int in_depth);

/* nf_browser_aux.c */

SLIM_API slim_bool TBrowserMain_IsMemoryCrisis(TBrowserMain *self);
SLIM_API slim_bool TBrowserMain_IsStopped(TBrowserMain *self);
SLIM_API slim_bool TBrowserMain_IsRunning(TBrowserMain *self);
SLIM_API void TBrowserMain_SwitchToLimitedProcess(TBrowserMain *self);
SLIM_API void TBrowserMain_SwitchToNormalProcess(TBrowserMain *self);
SLIM_API slim_bool TBrowserMain_WakeUp(TBrowserMain *self);
SLIM_API slim_bool TBrowserMain_Run(TBrowserMain *self);
SLIM_API void TBrowserMain_Stop(TBrowserMain *self);
SLIM_API BrowserMain_RecoverMemoryProc TBrowserMain_SetRecoverMemoryProc(TBrowserMain *self, BrowserMain_RecoverMemoryProc in_proc);
SLIM_API BrowserMain_PreProgressProc TBrowserMain_SetPreProgressProc(TBrowserMain *self, BrowserMain_PreProgressProc in_proc);
SLIM_API BrowserMain_PostProgressProc TBrowserMain_SetPostProgressProc(TBrowserMain *self, BrowserMain_PostProgressProc in_proc);
SLIM_API slim_bool TBrowserMain_AddCommandHandler(TBrowserMain *self, TBrowserCommandHandler *in_handler, TBRCmdMatchParam *in_param, TBrowserCommandHandler **out_handler);
SLIM_API TBrowserCommandHandler* TBrowserMain_SetDefaultCommandHandler(TBrowserMain *self, TBrowserCommandHandler *in_new_handler);
SLIM_API slim_bool TBrowserMain_RemoveCommandHandler(TBrowserMain *self, TBrowserCommandHandler *in_handler);
SLIM_API slim_bool TBrowserMain_RemoveCommandHandlerByParam(TBrowserMain *self, TBRCmdMatchParam *in_param, TBrowserCommandHandler **out_handler);
SLIM_API slim_bool TBrowserMain_Initialize(TBrowserMain *self, TBrowser *in_browser, TBrowserTimerImpl *in_timerimpl, slim_opaque in_user_data);
SLIM_API void TBrowserMain_Finalize(TBrowserMain *self);

/* nf_browser_focus.c */

SLIM_API void TFocusHandler_Initialize(TFocusHandler *self, TBrowser *in_browser);
SLIM_API void TFocusHandler_Finalize(TFocusHandler *self);
SLIM_API void TFocusHandler_SetBasicScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int in_value, slim_int in_unit);
SLIM_API slim_int TFocusHandler_BasicScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int *out_unit);
SLIM_API void TFocusHandler_SetAdjustScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int in_value, slim_int in_unit);
SLIM_API slim_int TFocusHandler_AdjustScrollAmount(TFocusHandler *self, slim_int in_coord, slim_int *out_unit);
SLIM_API slim_pix TBrowser_WindowMoveFocus(TBrowser *self, TBrowserWindow *in_window, TFocusHandler *in_handler, slim_int in_dir, TBrowserPane **out_pane);

/* nf_browser_frame.c */

SLIM_API slim_bool TBrowser_DetermineToDeselectFrame(TBrowser *self, TBrowserCommand *in_command);

/* nf_browser_popup.c */

SLIM_API slim_bool TBrowser_DetermineUnwantedPopup(TBrowser *self, TBrowserCommand *in_command);

/* nf_browser_uievent.c */

SLIM_API slim_bool TUIEventHandler_Initialize(TUIEventHandler *self, TBrowser *in_browser);
SLIM_API void TUIEventHandler_Finalize(TUIEventHandler *self);
SLIM_API slim_bool TUIEventHandler_RegisterDefaultDOMFilter(TUIEventHandler *self, slim_int in_event_type, UIEventHandler_FilterProc in_filter_proc);
SLIM_API slim_bool TUIEventHandler_RegisterDefaultAppHandler(TUIEventHandler *self, slim_int in_event_type, UIEventHandler_FilterProc in_filter_proc, UIEventHandler_HandleProc in_handle_proc);
SLIM_API void TUIEventHandler_EmitKeyDownEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_code, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitKeyCharEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_char, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitKeyPressEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_code, slim_int in_char, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitKeyUpEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_code, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitKeyReleaseEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_code, slim_int in_char, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitMouseDownEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TUIEventHandler_EmitMouseUpEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TUIEventHandler_EmitMouseMoveEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitMouseWheelEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail);
SLIM_API void TUIEventHandler_EmitClickEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TUIEventHandler_EmitDblClickEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier);
SLIM_API void TUIEventHandler_EmitContextMenuEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API slim_bool UIEventFilter_DOMAccept(TUIEventHandler *in_handler, TUIEvent *in_event);
SLIM_API slim_bool UIEventFilter_AppAccept(TUIEventHandler *in_handler, TUIEvent *in_event);
SLIM_API slim_bool UIEventFilter_AppDefault(TUIEventHandler *in_handler, TUIEvent *in_event);
SLIM_API TAWSControl TUIEvent_AWSControl(TUIEvent *self);
#ifdef SLIM_CONFIG_USE_NSPLUGIN
SLIM_API TAWSEmbedWindow TUIEvent_AWSEmbedWindow(TUIEvent *self);
#endif
SLIM_API slim_bool TUIEventHandler_SetNextEventNavParam(TUIEventHandler *self, slim_int in_nav);
SLIM_API slim_bool TUIEventHandler_SetNextEventUserParam(TUIEventHandler *self, slim_char *in_name, slim_int in_name_len, slim_opaque in_value, UIEvent_TidyParamProc in_tidy_proc);
SLIM_API void TUIEventHandler_ClearNextEventUserParam(TUIEventHandler *self, slim_char *in_name, slim_int in_name_len);
SLIM_API void TUIEventHandler_ClearNextEventAllParams(TUIEventHandler *self);
SLIM_API slim_int TUIEvent_NavParam(TUIEvent *self);
SLIM_API slim_int TUIEvent_UserParam(TUIEvent *self, slim_char *in_name, slim_int in_name_len, slim_opaque *out_value);

/* nf_browser_downloader.c */

SLIM_API slim_bool TDownloader_InitializeByBrowser(TDownloader *self, TBrowser *in_browser);
SLIM_API void TDownloadEntry_Initialize(TDownloadEntry *in_entry, slim_int in_entry_type, slim_int in_mime_type, slim_char *in_suffix);
SLIM_API void TDownloadEntry_Finalize(TDownloadEntry *in_entry);
SLIM_API slim_bool TDownloader_RegisterDownloadHandler(TDownloader *self, slim_pix in_entry_pix);

/* nf_download.c */

SLIM_API slim_bool TDownloader_Initialize(TDownloader *self, TDataArena *in_arena, TContentClass *in_content_class, slim_opaque in_userdata);
SLIM_API void TDownloader_Finalize(TDownloader *self);
SLIM_API slim_int TDownloader_Progress(TDownloader *self);
SLIM_API slim_pix TDownloader_FindItemByURL(TDownloader *self, TURLString in_url);
SLIM_API slim_pix TDownloader_RegisterEntry(TDownloader *self, TDownloadEntry *in_entry);
SLIM_API slim_pix TDownloader_FindEntry(TDownloader *self, slim_int in_entry_type, slim_int in_mimetype, slim_char *in_s);
SLIM_API slim_pix TDownloader_AppendItemByURL(TDownloader *self, TURLString in_url, TURLString in_referer);
SLIM_API slim_pix TDownloader_AppendItemByContent(TDownloader *self, TContent in_content);
SLIM_API slim_pix TDownloader_AppendItemByStreamContent(TDownloader *self, TStreamContent in_stream);
SLIM_API void TDownloader_DeleteItem(TDownloader *self, slim_pix in_item_pix);
SLIM_API void TDownloader_BindItemAndEntry(TDownloader *self, slim_pix in_item_pix, slim_pix in_entry_pix);
SLIM_API slim_int TDownloader_StartItemX(TDownloader *self, slim_pix in_item_pix, slim_bool in_force);
SLIM_API slim_int TDownloader_StopItem(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_int TDownloader_SetFileName(TDownloader *self, slim_pix in_item_pix, slim_char *in_filename);
SLIM_API TStreamContent TDownloader_StreamContent(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_int TDownloader_WriteStreamData(TDownloader *self, slim_pix in_item_pix, slim_int in_len);
SLIM_API TURLString TDownloader_ItemURL(TDownloader *self, slim_pix in_item_pix);
SLIM_API TURLString TDownloader_ItemReferer(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_int TDownloader_ItemMIMEType(TDownloader *self, slim_pix in_item_pix);
SLIM_API TFixedString TDownloader_ItemFileName(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_int TDownloader_ItemTotalSize(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_int TDownloader_ItemAvailSize(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_bool TDownloader_ItemIsActive(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_bool TDownloader_ItemStreamDataIsAvail(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_bool TDownloader_ItemIsResumable(TDownloader *self, slim_pix in_item_pix);
SLIM_API slim_pix TDownloader_ItemEntry(TDownloader *self, slim_pix in_item_pix);

/* nf_hstream.c */


/* nf_hstream_impl.c */


/* nf_stream.c */


/* nf_stream_impl.c */


/* nf_tar.c */


/* nfattritem.c */


/* nfbookmark.c */


/* nfihist.c */


/* nfpref.c */


/* nfprofile.c */


/* nf_queryformatter.c */

SLIM_API TQueryFormatIterator * TQueryFormatter_MakeIterator(TQueryFormatter *self);
SLIM_API slim_int TQueryFormatter_MakeQueryAndURL(TQueryFormatter *self, slim_opaque in_site_id, slim_char *in_query, slim_int in_len, slim_int in_query_chset, TURLString *out_url, TPostData *out_post_data);
SLIM_API slim_bool TQueryFormatter_Initialize(TQueryFormatter *self, TURLSchemeInfoClass *in_scheme_class);
SLIM_API void TQueryFormatter_Finalize(TQueryFormatter *self);
SLIM_API slim_int TBrowser_SetLocationWithPost(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_method, slim_int in_enctype, TURLString in_url, TURLString in_referer, slim_int in_charset, TPostData in_post_data, slim_int in_by);
SLIM_API slim_bool TQueryFormatIterator_Next(TQueryFormatIterator *self);
SLIM_API void TQueryFormatIterator_Finalize(TQueryFormatIterator *self);

/* nf_queryformatter_deserialize.c */

SLIM_API slim_int TQueryFormatter_Deserialize(TQueryFormatter *self, slim_char *in_buf, slim_int in_len, slim_int in_chset);

/* nf_webdatamanager.c */

SLIM_API slim_bool TWebDataInput_Append(TWebDataInput *self, slim_opaque in_value, slim_short in_type);
SLIM_API slim_bool TWebDataInput_Initialize(TWebDataInput *self, slim_int in_num);
SLIM_API void TWebDataInput_Finalize(TWebDataInput *self);
SLIM_API slim_bool TWebDataIterator_Next(TWebDataIterator *self);
SLIM_API slim_bool TWebDataIterator_Prev(TWebDataIterator *self);
SLIM_API slim_bool TWebDataIterator_FindDefault(TWebDataIterator *self);
SLIM_API slim_bool TWebDataIterator_NextFormItem(TWebDataIterator *self, slim_pix in_form_pix);
SLIM_API slim_bool TWebDataIterator_PrevFormItem(TWebDataIterator *self, slim_pix in_form_pix);
SLIM_API void TWebDataIterator_Finalize(TWebDataIterator *self);
SLIM_API slim_bool TWebDataManager_SetDefault(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API slim_bool TWebDataManager_Preserve(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API slim_bool TWebDataManager_Volatile(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API slim_bool TWebDataManager_SetCrypted(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API void TWebDataManager_CancelDefault(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API void TWebDataManager_CancelPreserve(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API void TWebDataManager_CancelVolatile(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API void TWebDataManager_SetDecrypted(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API slim_pix TWebDataManager_FindInfo(TWebDataManager *self, TWebDataInput *in_input, slim_char *in_str, slim_int in_len, slim_int *out_param);
SLIM_API void TWebDataManager_ChainFirst(TWebDataManager *self, TWebDataIterator *in_itr);
SLIM_API slim_bool TWebDataManager_ChainFormItem(TWebDataManager *self, slim_pix in_prev_info, slim_pix in_next_info);
SLIM_API slim_pix TWebDataManager_NextFormItem(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API slim_pix TWebDataManager_PrevFormItem(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API void TWebDataManager_RemoveFormItem(TWebDataManager *self, slim_pix in_info_pix);
SLIM_API TWebDataIterator * TWebDataManager_Iterator(TWebDataManager *self, slim_pix in_info_pix, slim_int in_param, slim_char *in_str, slim_int in_len);
SLIM_API slim_bool TWebDataManager_Prepend(TWebDataManager *self, TWebDataInput *in_input);
SLIM_API slim_bool TWebDataManager_Append(TWebDataManager *self, TWebDataInput *in_input);

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
SLIM_API slim_bool TWebDataManager_SetMasterPassword(TWebDataManager *self, slim_byte *in_key, slim_int in_len, slim_bool onlycheck);
#else
SLIM_API slim_bool TWebDataManager_SetMasterPassword(TWebDataManager *self, slim_byte *in_key, slim_int in_len);
#endif

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
SLIM_API slim_bool TWebDataManager_ChangeMasterPassword(TWebDataManager *self, slim_byte *in_old_key, slim_int in_old_len, slim_byte *in_new_key, slim_int in_new_len, slim_bool onlycheck);
#else
SLIM_API slim_bool TWebDataManager_ChangeMasterPassword(TWebDataManager *self, slim_byte *in_old_key, slim_int in_old_len, slim_byte *in_new_key, slim_int in_new_len);
#endif

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
SLIM_API slim_byte* TWebDataManager_GetMasterKey(TWebDataManager *self);
SLIM_API void WebDataManager_SetDataChangedProc(TWebDataManager *self, slim_opaque app, Webdata_DataChangedProc in_datachanged);
#endif

SLIM_API void WebDataManager_SetCryptProc(TWebDataManager *self, TWebDataKeyEncodeProc in_key_encode_proc, TWebDataEncodeStringProc in_encode_proc, TWebDataDecodeStringProc in_decode_proc);
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
SLIM_API void WebDataManager_SetDebugProc(TWebDataManager *self, void (*in_print_proc)(char *in_format, ...), void (*in_dump_proc)(TWebDataManager *in_webdata));
#endif
SLIM_API slim_bool TWebDataManager_Initialize(TWebDataManager *self);
SLIM_API void TWebDataManager_RemoveAllData(TWebDataManager *self);
SLIM_API void TWebDataManager_Finalize(TWebDataManager *self);
SLIM_API TWebDataIterator * TWebDataManager_AuthIterator(TWebDataManager *self, TURLString in_url, TString in_realm, slim_int in_port, slim_char *in_user, slim_int in_user_len);
SLIM_API slim_bool TWebDataManager_SetNextNonce(TWebDataManager *self, slim_pix in_info_pix, TString in_next_nonce);
SLIM_API slim_bool TWebDataManager_PrependAuthData(TWebDataManager *self, slim_int in_target, slim_int in_type, TURLString in_url, slim_int in_port, TString in_user, TString in_pass, TString in_realm, TString in_challenge, slim_pix *out_pix);

/* nf_webdatamanager_browser.c */

SLIM_API slim_bool TWebDataManager_RemoveFormPassword(TWebDataManager *self, slim_pix in_text_pix);
SLIM_API slim_bool TWebDataManager_RegisteredDataIsCrypted(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix, slim_pix in_page_input);
SLIM_API slim_bool TWebDataManager_RemoveTextAndPassword(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix, slim_pix in_page_input, slim_char *in_text, slim_int in_len);
SLIM_API slim_bool TWebDataManager_RemovePassword(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix, slim_pix in_page_input, slim_char *in_pass, slim_int in_pass_len, slim_char *in_text, slim_int in_text_len);
SLIM_API TString TWebDataManager_PasswordFromSelectedItem(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix, slim_pix in_page_input, slim_char *in_text, slim_int in_len, slim_pix *out_info);
SLIM_API TWebDataIterator * TWebDataManager_IteratorFromInput(TWebDataManager *self, slim_pix in_form_pix, TAWSEventListener *in_evl, slim_char *in_str, slim_int in_len);
SLIM_API TWebDataIterator * TWebDataManager_IteratorFromPane(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_form_pix, slim_pix in_page_input, slim_char *in_str, slim_int in_len);
SLIM_API slim_bool TWebDataManager_RegisterFormDataFromCommand(TWebDataManager * self, TBrowserCommand *in_cmd);
SLIM_API slim_bool TWebDataManager_RegisterFormDataFromPane(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_page_form);
SLIM_API slim_bool TWebDataManager_SetPasswordToSelectedForm(TWebDataManager *self, TBrowserPane *in_pane, slim_pix in_page_form, slim_pix in_info);

/* nf_webdatamanager_serialize.c */

SLIM_API slim_int TWebDataManager_Serialize(TWebDataManager *self, void *out_buf, slim_int in_buf_len);
SLIM_API slim_int TWebDataManager_Deserialize(TWebDataManager *self, void *in_buf, slim_int in_buf_len);
