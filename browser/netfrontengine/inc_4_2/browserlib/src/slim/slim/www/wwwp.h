/*
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_aws.c */

SLIM_API void TAWSInterface_Init(TAWSInterface *self);
SLIM_API void TAWSEmbedInterface_Init(TAWSEmbedInterface *self);
SLIM_API slim_bool TAWSWindowEventListener_Initialize(TAWSEventListener *self, TBrowserWindow *in_win);
SLIM_API slim_bool TAWSPaneEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane);
SLIM_API slim_bool TAWSPageInputEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix);
SLIM_API void TAWSPageInputEventListener_SetOptionIndex(TAWSEventListener *self, slim_int in_option_index);
SLIM_API void TAWSPageInputEventListener_SetOptGroup(TAWSEventListener *self, slim_opaque in_awsoptgroup);
SLIM_API slim_bool TAWSEmbedWindowEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix);
SLIM_API void TAWSEventListener_Finalize(TAWSEventListener *self);
SLIM_API void TAWSEventListener_OnKeyPressWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnKeyReleaseWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnMouseMoveWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnMouseDragWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnMouseDownWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnMouseUpWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnMouseWheelWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnDblClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnContextMenuWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TAWSEventListener_OnPick(TAWSEventListener *self);
#ifdef SLIM_CONFIG_USE_WML
SLIM_API void TAWSEventListener_OnWMLAction(TAWSEventListener *self);
#endif /* SLIM_CONFIG_USE_WML */
SLIM_API void TAWSEventListener_OnPaint(TAWSEventListener *self, TRect *in_rect, TAWSDrawContext in_dc);
SLIM_API void TAWSEventListener_SetCursorContextShape(TAWSEventListener *self, slim_int in_context_shape, slim_opaque in_userdata);
SLIM_API slim_bool TAWSEvent_InitKeyEventWithParam(TAWSEvent *self, slim_int in_type, slim_int in_key_code, slim_int in_key_char, slim_int in_modifiers, slim_pix in_param_pix);
SLIM_API slim_bool TAWSEvent_InitMouseEventWithParam(TAWSEvent *self, slim_int in_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_button, slim_pix in_param_pix);

/* slim_browser_app.c */

SLIM_API slim_int TBrowser_SerializeAuthInfo(TBrowser *self, slim_byte *out_buf, slim_int in_len, slim_byte *in_key);
SLIM_API slim_int TBrowser_DeserializeAuthInfo(TBrowser *self, slim_byte *in_buf, slim_int in_len, slim_byte *in_key);
SLIM_API void TBrowser_ClearAuthCache(TBrowser *self);
SLIM_API slim_int TBrowser_RegisterSSLSessionDB(TBrowser *self, TSSLSessionDB *in_db, TSSLSessionDB *out_old);
SLIM_API void TBrowser_ClearSSLSessionCache(TBrowser *self);
SLIM_API void TBrowser_ClearDNSCache(TBrowser *self);
SLIM_API void TBrowser_ClearL1Cache(TBrowser *self);
SLIM_API void TBrowser_ClearL2Cache(TBrowser *self);
SLIM_API slim_int TBrowser_ChangeL2CacheDir(TBrowser *self, slim_char *in_name, slim_int in_len);
SLIM_API slim_bool TBrowser_StandardInitialize(TBrowser *self);
SLIM_API void TBrowser_StandardFinalize(TBrowser *self);
SLIM_API slim_bool TBrowser_ExtSSL_StandardInitialize(TBrowser *self, TSSLClass *in_extern_ssl_class);
SLIM_API void TBrowser_ExtSSL_StandardFinalize(TBrowser *self);
SLIM_API slim_bool TBrowser_SP_Initialize(TBrowser *self, THTMLPageMakerStylePref *in_pref);
SLIM_API void TBrowser_SP_Finalize(TBrowser *self);
#ifdef SLIM_CONFIG_USE_HTTP
SLIM_API void TBrowser_RegisterTCPInterface(TBrowser *self, TTCPSocketClass *in_tcp_class);
SLIM_API void TBrowser_RegisterSSLInterface(TBrowser *self, TSSLSocketClass *in_ssl_class);
#endif
SLIM_API slim_bool TBrowser_RegisterChannel(TBrowser *self, slim_int in_scheme_id, TContentChannelClass *in_channel);
SLIM_API void TBrowser_UnregisterChannel(TBrowser *self, slim_int in_scheme_id);
SLIM_API void TBrowser_SetAWSInterfaceX(TBrowser *self, slim_int in_dev, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed);
SLIM_API void TBrowser_SetAWSInterface(TBrowser *self, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed);
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
SLIM_API void TBrowser_SetDOMCryptoInterface(TBrowser *self, TDOMBindCryptoInterface *in_crypto_if);
#endif
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
SLIM_API void TBrowser_SetDOMExternalInterface(TBrowser *self, TDOMBindExternalInterface *in_external_if);
#endif
SLIM_API void TBrowser_SetNativePixelMapType(TBrowser *self, slim_int in_org_type, slim_int in_native_type);
SLIM_API void TBrowser_StandardSetNativePixelMapType(TBrowser *self, slim_int in_type, slim_int in_type_alpha);
SLIM_API slim_bool TBrowser_SetDefaultImage(TBrowser *self);
SLIM_API slim_bool TBrowser_SetImage(TBrowser *self, slim_int in_type, slim_int in_image_type, slim_byte *in_buf, slim_int in_len);
SLIM_API void TBrowser_SetContentSizeLimit(TBrowser *self, slim_int in_mime_type, slim_int in_size);
SLIM_API slim_int TBrowser_AddPublicDomain(TBrowser *self, slim_char *in_domain, slim_int in_len, slim_int in_type);
SLIM_API TString TBrowser_SaveCookieEntries(TBrowser *self, slim_int *out_len);
SLIM_API slim_bool TBrowser_LoadCookieEntries(TBrowser *self, slim_char *in_s, slim_int in_len);
SLIM_API void TBrowser_ClearCookieEntries(TBrowser *self);
SLIM_API void TBrowser_EnableRedirectDialog(TBrowser *self);
SLIM_API void TBrowser_EnableRedirectDialogSimplified(TBrowser *self);
SLIM_API void TBrowser_DisableRedirectDialog(TBrowser *self);
SLIM_API void TBrowser_EnableConnectDialog(TBrowser *self, TBrowser_ConnectCallback in_cb, slim_opaque in_aux);
SLIM_API void TBrowser_EnablePostDialog(TBrowser *self);
SLIM_API void TBrowser_DisableConnectDialog(TBrowser *self);
SLIM_API void TBrowser_EnableAuthDialog(TBrowser *self);
SLIM_API void TBrowser_DisableAuthDialog(TBrowser *self);
SLIM_API void TBrowser_EnableServerCertConfirmDialog(TBrowser *self);
SLIM_API void TBrowser_DisableServerCertConfirmDialog(TBrowser *self);
SLIM_API void TBrowser_EnableClientCertSelectDialog(TBrowser *self);
SLIM_API void TBrowser_DisableClientCertSelectDialog(TBrowser *self);
SLIM_API slim_bool TBrowser_IsRootDocSecure(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_IsPaneDocSecure(TBrowser *self, TBrowserPane *in_pane);
SLIM_API void TBrowser_WindowSuspend(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowResume(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowIsSuspended(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowser_AllProgress(TBrowser *self);
SLIM_API slim_int TBrowser_AllSafeProgress(TBrowser *self);
SLIM_API slim_int TBrowser_ContentProgress(TBrowser *self, slim_int *out_count);
SLIM_API slim_int TBrowser_NumOfProgressingWindows(TBrowser *self);
SLIM_API slim_int TBrowser_Default_WindowProgress(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowser_WindowProgress(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowClear(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_SetWakeUpCallback(TBrowser *self, void(*in_proc)(slim_opaque in_arg), slim_opaque in_aux);
SLIM_API void TBrowser_WakeUpApplication(TBrowser *self);
SLIM_API TBrowserWindow* TBrowser_WindowNew(TBrowser *self, TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_pane);
SLIM_API TBrowserWindow* TBrowser_WindowNewWithInherit(TBrowser *self, TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_pane, TBrowserWindow *in_parent_window);
SLIM_API void TBrowser_WindowDelete(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowDeleteWithEvent(TBrowser *self, TBrowserWindow *in_window, slim_int in_by);
SLIM_API void TBrowser_WindowResize(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowSetProgressiveDisplayMode(TBrowser *self, TBrowserWindow *in_window, slim_bool in_progressive);
SLIM_API slim_int TBrowser_PaneMakeURLReadableString(TBrowser *self, TBrowserPane *in_pane, slim_int in_to_charset, slim_int in_mode, TString *out_str);
SLIM_API slim_int TBrowser_WindowGetPaneSource(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_char *out_buf);
SLIM_API TString TBrowser_WindowMakeRootPaneTitle(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_PaneResize(TBrowser *self, TBrowserPane *in_pane);
#ifdef SLIM_CONFIG_USE_PLATE
SLIM_API void TBrowser_PanePaint(TBrowser *self, TBrowserPane *in_pane, TAWSDrawContext in_dc, TRect *in_rect);
#else
SLIM_API void TBrowser_PanePaint(TBrowser *self, TBrowserPane *in_pane, TAWSDrawContext in_dc, TRect *in_rect);
#endif
SLIM_API void TBrowser_PanePaintByOriginalCoordinate(TBrowser *self, TBrowserPane *in_pane, TAWSDrawContext in_dc, TRect *in_rect);
SLIM_API void TBrowser_WindowSetQueryRequestInclMask(TBrowser *self, TBrowserWindow *in_window, slim_int in_mask);
SLIM_API slim_bool TBrowser_WindowParentFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowHasNextFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowNextFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowPrevFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowHasNextSplitFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowNextSplitFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowPrevSplitFrame(TBrowser *self, TBrowserWindow *in_window);
SLIM_API TBrowserPane * TBrowser_WindowSearchParentFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API TBrowserPane * TBrowser_WindowSearchNextFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API TBrowserPane * TBrowser_WindowSearchNextSplitFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API TBrowserPane * TBrowser_WindowSearchPrevFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API TBrowserPane * TBrowser_WindowSearchPrevSplitFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API slim_bool TBrowser_WindowSetLocationX(TBrowser *self, TBrowserWindow *in_window, slim_char *in_url, TURLString in_referer, slim_int in_by, slim_int in_charset);
SLIM_API slim_bool TBrowser_PaneReload(TBrowser *self, TBrowserPane *in_pane, slim_int in_mode);
SLIM_API slim_bool TBrowser_WindowReload(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API void TBrowser_PaneSetAutoReload(TBrowser *self, TBrowserPane *in_pane, slim_int in_mode, slim_int in_interval);
SLIM_API void TBrowser_WindowAbort(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowAbortScript(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_PaneResetForm(TBrowser *self, TBrowserPane *in_pane);
SLIM_API slim_bool TBrowser_WindowIsFormChanged(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_PaneScrollTo(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y);
SLIM_API void TBrowser_PaneScrollBy(TBrowser *self, TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy);
SLIM_API void TBrowser_EnableAutomaticMouseClick(TBrowser *self, slim_bool in_enable);
SLIM_API slim_bool TBrowser_WindowNotifyAccessKey(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_access_key);
SLIM_API void TBrowser_WindowNotifyKeyPressWithParam(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_WindowNotifyKeyReleaseWithParam(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyMouseDragWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PaneNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyKeyPressWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyKeyReleaseWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_PageInputNotifyPick(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix);
SLIM_API void TBrowser_OptionNotifyKeyPressWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyKeyReleaseWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptionNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyKeyPressWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyKeyReleaseWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix);
SLIM_API void TBrowser_OptGroupNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix);
#ifdef SLIM_CONFIG_USE_WML
SLIM_API void TBrowser_PageInputNotifyWMLAction(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix);
#endif /* SLIM_CONFIG_USE_WML */
SLIM_API void TBrowser_PageInputSetCursorContextShape(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_context_shape, slim_opaque in_userdata);
SLIM_API void TBrowser_EmbedNotifyPaint(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, TRect *in_r, TAWSDrawContext in_dc);
SLIM_API void TBrowser_EmbedNotifyMouseDown(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TBrowser_EmbedNotifyMouseUp(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TBrowser_EmbedNotifyMouseMove(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_modifier);
SLIM_API void TBrowser_EmbedNotifyMouseWheel(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail);
SLIM_API void TBrowser_EmbedNotifyClick(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TBrowser_EmbedNotifyDblClick(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier);
SLIM_API void TBrowser_EmbedNotifyContextMenu(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail);
SLIM_API void TBrowser_EmbedNotifyKeyPress(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_code, slim_int in_char, slim_int in_modifier);
SLIM_API void TBrowser_EmbedNotifyKeyRelease(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_code, slim_int in_char, slim_int in_modifier);
SLIM_API void TBrowser_EmbedSetCursorContextShape(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_context_shape, slim_opaque in_userdata);
SLIM_API slim_int TBrowser_PaneOriginalCharset(TBrowser *self, TBrowserPane *in_pane);
SLIM_API slim_int TBrowser_PaneInternalCharset(TBrowser *self, TBrowserPane *in_pane);
SLIM_API TContent TBrowser_PaneContent(TBrowser *self, TBrowserPane *in_pane);
SLIM_API slim_int TBrowser_PaneImages(TBrowser *self, TBrowserPane *in_pane);
SLIM_API slim_bool TBrowser_PanePageElementInfo(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, TPageElementInfo *out_info);
SLIM_API slim_bool TBrowser_PanePageElementInfoByEventTarget(TBrowser *self, TBrowserPane *in_pane, slim_pix in_event_target, TPageElementInfo *out_info);
SLIM_API TCertList TBrowser_PaneCertList(TBrowser *self, TBrowserPane *in_pane);
SLIM_API slim_int TBrowser_OpenCertDB(TBrowser *self, TCertList *out_list);
SLIM_API void TBrowser_CloseCertDB(TBrowser *self, TCertList in_list);
SLIM_API slim_int TBrowser_RegisterCertStore(TBrowser *self, TCertStore *in_store);
SLIM_API void TBrowser_CloseAllKeepAlive(TBrowser *self);
SLIM_API slim_bool TBrowser_MakeHTTPAuthInfo(TBrowser *self, slim_char *in_url, slim_char *in_realm, TString *out_user, TString *out_pass, TString *out_realm);
SLIM_API void TBrowser_WindowHistoryBackForw(TBrowser *self, TBrowserWindow *in_window, slim_int in_n);
SLIM_API slim_bool TBrowser_WindowHistoryCanGo(TBrowser *self, TBrowserWindow *in_window, slim_int in_n);
SLIM_API slim_bool TBrowser_MakeHistoryEntryURL(TBrowser *self, TBrowserWindow *in_window, slim_int in_n, slim_int in_charset, slim_int in_mode, TString *out_url_str);
SLIM_API slim_bool TBrowser_MakeHistoryEntryTitle(TBrowser *self, TBrowserWindow *in_window, slim_int in_n, slim_int in_charset, TString *out_title_str);
SLIM_API void TBrowser_WindowHistoryClear(TBrowser *self, TBrowserWindow *in_window, slim_bool in_back, slim_bool in_forw);
SLIM_API slim_int TBrowser_WindowSerializeHistory(TBrowser *self, TBrowserWindow *in_win, void *out_buf, slim_int in_buf_len);
SLIM_API slim_int TBrowser_WindowDeserializeHistory(TBrowser *self, TBrowserWindow *in_win, void *in_buf, slim_int in_buf_len);
SLIM_API slim_int TBrowser_CommandNum(TBrowser *self);
SLIM_API TBrowserCommand * TBrowser_CommandLock(TBrowser *self, slim_int in_n);
SLIM_API void TBrowser_CommandUnlock(TBrowser *self, slim_int in_n);
SLIM_API TBrowserCommand * TBrowser_CommandFetch(TBrowser *self, slim_int in_n);
SLIM_API slim_bool TBrowser_CommandRemand(TBrowser *self, TBrowserCommand *in_cmd);
SLIM_API slim_bool TBrowser_CommandPeek(TBrowser *self, slim_int in_n, TBrowserCommand *out_command);
SLIM_API void TBrowser_FocusMoveInfo(TBrowser *self, TBrowserWindow *in_window, TFocusMoveInfo *out_info, slim_int in_dx, slim_int in_dy);
SLIM_API void TBrowser_FocusMoveInfoByTarget(TBrowser *self, TBrowserWindow *in_window, TFocusMoveInfo *out_info, slim_pix in_target_pix, slim_int in_dx, slim_int in_dy);
SLIM_API void TBrowser_FocusMoveInfoByLastFocusedTarget(TBrowser *self, TBrowserWindow *in_window, TFocusMoveInfo *out_info, slim_int in_dx, slim_int in_dy);
SLIM_API void TBrowser_SetFocus(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_dx, slim_int in_dy);
SLIM_API void TBrowser_SetFocusAndScrollIn(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix);
SLIM_API void TBrowser_ScrollFrameIntoView(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix, slim_bool in_scroll_target_pane);
SLIM_API slim_bool TBrowser_WindowSelectPane(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
SLIM_API slim_bool TBrowser_PaneElementAttrValToStringX(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_char *in_name, slim_int in_len, slim_int in_case, TString *out_value, slim_int in_which);
SLIM_API slim_bool TBrowser_PaneElementContentToStringX(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, TString *out_content, slim_int in_type);
SLIM_API slim_pix TBrowser_PaneGetElementByID(TBrowser *self, TBrowserPane *in_pane, slim_char *in_id, slim_int in_len, TString *out_elem_name);
SLIM_API TOutlineNodeList * TBrowser_PaneGetElementsByTagName(TBrowser *self, TBrowserPane *in_pane, slim_char *in_tagname, slim_int in_len);
SLIM_API slim_bool TBrowser_IsURLAlreadyRequestedX(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TURLString in_url, TAlreadyRequestedURLDetail *out_detail);
SLIM_API void TBrowser_PaneLoadImage(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_flag);
SLIM_API void TBrowser_PaneLoadSelectedImage(TBrowser *self, TBrowserPane *in_pane, slim_int in_flag);
SLIM_API TContent TBrowser_PaneSelectedImageData(TBrowser *self, TBrowserPane *in_pane);
SLIM_API void TBrowser_PaneSetImageSelectMode(TBrowser *self, TBrowserPane *in_pane, slim_bool in_image_select);
SLIM_API void TBrowser_PaneResetAnimation(TBrowser *self, TBrowserPane *in_pane);
SLIM_API slim_bool TBrowser_HelperAppRegisterCommandTypeAvail(TBrowser *self, slim_int in_mimetype, slim_char *in_suffix);
SLIM_API slim_bool TBrowser_HelperAppRegisterCommand(TBrowser *self, slim_int in_mimetype, slim_char *in_suffix);
SLIM_API slim_int TBrowser_HelperAppStreamNum(TBrowser *self);
SLIM_API void TBrowser_WindowSelectAllText(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowSelectTextByRect(TBrowser *self, TBrowserWindow *in_window, TRect *in_rect, slim_bool in_immed_reflect);
SLIM_API void TBrowser_PaneSelectTextByRect(TBrowser *self, TBrowserPane *in_pane, TRect *in_rect, slim_bool in_immed_reflect);
SLIM_API slim_bool TBrowser_WindowIsTextSelected(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowClearTextSelection(TBrowser *self, TBrowserWindow *in_window);
SLIM_API TString TBrowser_WindowMakeSelectedTextString(TBrowser *self, TBrowserWindow *in_window, slim_char *in_ln);
SLIM_API TString TBrowser_WindowMakeSelectedTextStringWithLimit(TBrowser *self, TBrowserWindow *in_window, slim_char *in_ln, slim_int in_len);
SLIM_API slim_bool TBrowser_WindowSearchText(TBrowser *self, TBrowserWindow *in_window, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag);
SLIM_API slim_bool TBrowser_PaneSearchText(TBrowser *self, TBrowserPane *in_pane, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag);
SLIM_API slim_int TBrowser_PaneSelectStyleGroup(TBrowser *self, TBrowserPane *in_pane, slim_int in_mode, slim_char *in_group_title, slim_int in_group_title_len);
SLIM_API void TBrowser_WindowProgressInfo(TBrowser *self, TBrowserWindow *in_window, TBrowserWindowProgressInfo *out_info);
SLIM_API void TBrowser_SetPluginHandler(TBrowser *self, slim_int in_mimetype, slim_int in_mode);
SLIM_API void TBrowser_SetPluginHandlerByClassID(TBrowser *self, slim_char *in_classid, slim_int in_classid_len, slim_int in_mode);
SLIM_API void TBrowser_WindowChangeCurrentI18NConvParam(TBrowser *self, TBrowserWindow *in_window, slim_int in_req_charset, slim_int in_autodetect_langset);
SLIM_API void TBrowser_WindowRenovate(TBrowser *self, TBrowserWindow *in_window, slim_int in_reason, slim_int in_flag);
SLIM_API void TBrowser_SetNotifyRePageMakeStateProc(TBrowser *self, BrowserPane_NotifyRePageMakeStateProc in_proc);
SLIM_API slim_int TBrowser_WindowRePageMake(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowSetMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom);
SLIM_API void TBrowser_WindowSetTextMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom);
SLIM_API void TBrowser_WindowSetImageMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom);
SLIM_API void TBrowser_WindowSetDrawMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom);
SLIM_API void TBrowser_WindowSetFitIntoPane(TBrowser *self, TBrowserWindow *in_window, slim_bool in_fit);
SLIM_API void TBrowser_WindowSetBlockHeightPolicy(TBrowser *self, TBrowserWindow *in_window, slim_int in_policy);
SLIM_API void TBrowser_WindowSetLineHeightPolicy(TBrowser *self, TBrowserWindow *in_window, slim_int in_policy);
SLIM_API void TBrowser_WindowSetDisplayTable(TBrowser *self, TBrowserWindow *in_window, slim_bool in_display);
SLIM_API void TBrowser_WindowSetEnableEmbed(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetEnableFrameSet(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetEnableIFrame(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetWordWrap(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetKinsoku(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetSendCookie(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetSendReferer(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetImageDisables(TBrowser *self, TBrowserWindow *in_window, slim_int in_disables);
SLIM_API void TBrowser_WindowSetAnimateImage(TBrowser *self, TBrowserWindow *in_window, slim_bool in_animate);
SLIM_API void TBrowser_WindowSetImageRectAlt(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
#ifdef STB_PATCHES_118
SLIM_API void TBrowser_WindowSetImageRectFrame(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetImageDisplayLoadingIcon(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
#endif /* STB_PATCHES_118 */
SLIM_API void TBrowser_WindowSetEnableBlink(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetEnableMarquee(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetCSSDisables(TBrowser *self, TBrowserWindow *in_window, slim_int in_disables);
SLIM_API void TBrowser_WindowSetCSSMediaTypes(TBrowser *self, TBrowserWindow *in_window, slim_int in_media_types);
SLIM_API void TBrowser_WindowSetScriptDisables(TBrowser *self, TBrowserWindow *in_window, slim_int in_disables);
SLIM_API void TBrowser_WindowSetMobileLinkDiscovery(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetAutoSetFocus(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API void TBrowser_WindowSetAutoLoadImageBound(TBrowser *self, TBrowserWindow *in_window, slim_int in_bound);
SLIM_API void TBrowser_WindowSetTableLayout(TBrowser *self, TBrowserWindow *in_window, slim_int in_layout);
SLIM_API void TBrowser_WindowSetDocTypeMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API void TBrowser_WindowDeleteDispensableImage(TBrowser *self, TBrowserWindow *in_window, slim_int in_margin);
SLIM_API void TBrowser_WindowSetWaitDecodeImage(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API slim_bool TBrowserTimerImpl_Initialize(TBrowserTimerImpl *self, BrowserTimerImpl_SetTimerProc in_settimer, BrowserTimerImpl_KillTimerProc in_killtimer, slim_opaque in_userdata);
SLIM_API void TBrowserTimerImpl_Finalize(TBrowserTimerImpl *self);
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
SLIM_API TVirusCheckerFactory * TBrowser_SetVirusCheckerFactory(TBrowser *self, TVirusCheckerFactory *in_factory);
#endif
SLIM_API slim_bool TBrowser_WindowReadUserContent(TBrowser *self, TBrowserWindow *in_win, TUserContent in_content);
SLIM_API void TBrowser_VisitClearExpiredEntries(TBrowser *self);
SLIM_API void TBrowser_VisitClearAll(TBrowser *self);
SLIM_API slim_int TBrowser_VisitSerialize(TBrowser *self, void *out_buf, slim_int in_buf_len);
SLIM_API slim_int TBrowser_VisitDeserialize(TBrowser *self, void *in_buf, slim_int in_buf_len);
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
SLIM_API void TBrowser_EnablePrefetchInclusion(TBrowser *self, slim_bool in_enable);
SLIM_API slim_bool TBrowser_IsPrefetchInclusionEnabled(TBrowser *self);
#endif /* end SLIM_CONFIG_USE_PREFETCH_INCLUSION */
#ifdef SLIM_CONFIG_USE_GEOLOCATION
SLIM_API slim_int TBrowser_PaneNotifyGeolocationPosition(TBrowser *self, TBrowserPane *in_pane, TGeolocationAsyncInfo in_async_info, slim_int in_result_type, slim_opaque in_result_data);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
SLIM_API slim_int TBrowser_WindowGetSessionStorageEntryOrigin(TBrowser *self, TBrowserWindow *in_window, slim_int in_index, TURLString *out_origin);
SLIM_API slim_int TBrowser_WindowGetSessionStorageEntry(TBrowser *self, TBrowserWindow *in_window, TURLString in_origin, slim_int in_charset, slim_int in_index, TString *out_key, TString *out_value);
SLIM_API slim_int TBrowser_WindowClearSessionStorageEntries(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_ClearSessionStorageEntries(TBrowser *self);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
SLIM_API void TBrowser_SetZapBrowserCommandHandler(TBrowser *self, ZapBrowserCommandHandler in_handler, slim_opaque in_userdata);

#ifdef MEMORY_CRISIS_STB_PATCHES
#ifdef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER
SLIM_API void TBrowser_EnableMemCustomerHandler(TBrowser *self, slim_bool in_enable);
SLIM_API slim_bool TBrowser_IsEnabledMemCustomerHandler(TBrowser *self);
#endif
#endif
/* slim_browser_cmd.c */

SLIM_API slim_bool TBrowserCommand_IsMatched(TBrowserCommand *self, TBRCmdMatchParam *in_param);
SLIM_API void TBrowserCommand_Initialize(TBrowserCommand *self);
SLIM_API void TBrowserCommand_Finalize(TBrowserCommand *self);
SLIM_API void TBrowserCommand_Abort(TBrowserCommand *self);
SLIM_API void TBrowserReply_Initialize(TBrowserReply *self, TBrowserCommand *in_cmd);
SLIM_API void TBrowserReply_Finalize(TBrowserReply *self);
SLIM_API slim_bool TBrowserCommand_ConnectDialog_IsReposting(TBrowserCommand_ConnectDialog *in_cmd);
SLIM_API slim_bool TBrowser_PostUserCommand(TBrowser *self, slim_int in_type, slim_int in_subtype, BrowserCommand_AbortProc in_abort_proc, BrowserCommand_User_ReplyProc in_reply_proc, BrowserCommand_User_TidyProc in_tidy_proc, BrowserCommand_User_IsMatchedProc in_ismatched_proc, slim_opaque in_userdata );
SLIM_API slim_bool TBrowser_ReplyToCommand(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply);
SLIM_API slim_bool TBrowserCommandHandler_Initialize(TBrowserCommandHandler *self, TBrowser *in_br, BrowserCommandHandler_HandleCommandProc in_proc, slim_opaque in_userdata);
SLIM_API void TBrowserCommandHandler_Finalize(TBrowserCommandHandler *self);

/* slim_browser_history.c */


/* slim_browser_log.c */


/* slim_browser_null.c */

SLIM_API slim_bool TWWWAutoCrawler_Initialize(TWWWAutoCrawler *self, TBrowser *in_browser, slim_int in_cache_mode);
SLIM_API void TWWWAutoCrawler_Finalize(TWWWAutoCrawler *self);
SLIM_API void TWWWAutoCrawler_SetCommandHandler(TWWWAutoCrawler *self, TBrowserCommandHandler *in_handler);
SLIM_API slim_int TWWWAutoCrawler_SetLocationX(TWWWAutoCrawler *self, slim_int in_method, slim_char *in_url, slim_int in_len, TURLString in_referer, slim_int in_charset, TPostData in_post_data, slim_int in_by);
SLIM_API slim_int TWWWAutoCrawler_Progress(TWWWAutoCrawler *self);
SLIM_API TBrowserWindow * TWWWAutoCrawler_BrowserWindow(TWWWAutoCrawler *self);
SLIM_API slim_int TBrowser_DownloadProgress(TBrowser *self, TContent in_content, slim_int *out_sleep);

/* slim_browser_pane.c */

SLIM_API TBrowserPane * TBrowserPane_NewWindow(TBrowserPane *self, TFixedString in_target_name, TFixedString in_feature, slim_int in_by);
SLIM_API TURLString TBrowserPane_URL(TBrowserPane *self);
SLIM_API void TBrowserPane_AbortScriptX(TBrowserPane *self, slim_bool in_stop);
SLIM_API slim_pix TBrowserPane_FocusedTarget(TBrowserPane *self);
SLIM_API slim_int TBrowserPane_CurrentDocTypeMode(TBrowserPane *self);
SLIM_API slim_int TBrowserPane_MakeStyleGroupList(TBrowserPane *self, slim_int in_flag, TPageStyleGroupList *out_list);
SLIM_API TFixedString TPageStyleGroupList_Title(TPageStyleGroupList *self, slim_int in_index, slim_int *out_charset);
SLIM_API void TPageStyleGroupList_Tidy(TPageStyleGroupList *self);
SLIM_API void TBrowserPane_DefaultStyleGroup(TBrowserPane *self, TFixedString *out_group_title, slim_int *out_charset);
SLIM_API slim_int TBrowserPane_SelectedStyleGroup(TBrowserPane *self, TFixedString *out_group_title, slim_int *out_charset);
SLIM_API slim_bool TBrowserPane_IsImageSelectMode(TBrowserPane *self);

/* slim_browser_pref.c */

SLIM_API void TBrowser_SetPref(TBrowser *self, TBrowserPrefSet *in_set, slim_bool in_immed_apply );

/* slim_browser_printer.c */

SLIM_API slim_bool TWWWPrinter_Initialize(TWWWPrinter *self, TBrowser *in_browser, TAWSWindow in_aws_window, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane);
SLIM_API void TWWWPrinter_Finalize(TWWWPrinter *self);
SLIM_API void TWWWPrinter_SetMag(TWWWPrinter *self, slim_int in_numer, slim_int in_denom);
SLIM_API slim_int TWWWPrinter_SetLocation(TWWWPrinter *self, slim_char *in_url, slim_int in_len);
SLIM_API slim_int TWWWPrinter_PrintPane(TWWWPrinter *self, TBrowserPane *in_pane);
SLIM_API slim_int TWWWPrinter_PrintWindow(TWWWPrinter *self, TBrowserWindow *in_window);
SLIM_API slim_int TWWWPrinter_Progress(TWWWPrinter *self);
SLIM_API slim_int TWWWPrinter_DocumentHeight(TWWWPrinter *self);
SLIM_API slim_int TWWWPrinter_Print(TWWWPrinter *self, TAWSDrawContext in_aws_dc, TRect *in_r);

/* slim_browser_visit.c */

SLIM_API void TBrowserVisit_GetIterator(TBrowserVisit *self, TObjectIterator *out_itr);

/* slim_browser_window.c */

SLIM_API slim_bool TBrowserWindow_TargetIsInView(TBrowserWindow *self, TBrowserPane *in_pane, slim_pix in_pix);
#ifdef SLIM_CONFIG_USE_WIDGET
SLIM_API slim_int TBrowserWindow_WindowType(TBrowserWindow *self);
#endif /*SLIM_CONFIG_USE_WIDGET*/

/* slim_depot_canvas.c */

#ifdef SLIM_CONFIG_USE_CANVAS
SLIM_API void TBrowser_WindowSetEnableCanvasElement(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
#endif /* SLIM_CONFIG_USE_CANVAS */

/* slim_depot_debug.c */


/* slim_depot_event.c */


/* slim_depot_form.c */


/* slim_depot_image.c */


/* slim_depot_js.c */


/* slim_depot_script.c */


/* slim_depot_util.c */


/* slim_page_depot.c */


/* slim_page_save.c */

#ifdef SLIM_CONFIG_USE_PAGESAVE
SLIM_API slim_int TBrowserPageSaveInfo_CurrentOffset(TBrowserPageSaveInfo *self);
SLIM_API slim_int TBrowserPageSaveInfo_PendingLength(TBrowserPageSaveInfo *self);
SLIM_API slim_int TBrowserPageSaveInfo_Serialize(TBrowserPageSaveInfo *self, slim_int in_format, slim_byte *out_buf, slim_int in_len);
SLIM_API slim_int TBrowserPageSaveInfo_Deserialize(TBrowserPageSaveInfo *self, slim_int in_format, slim_byte *in_buf, slim_int in_len);
SLIM_API void TBrowserPageSaveInfo_Initialize(TBrowserPageSaveInfo *self);
SLIM_API void TBrowserPageSaveInfo_Finalize(TBrowserPageSaveInfo *self);
SLIM_API void TBrowser_InitializePageSaveInfo(TBrowser *self, TBrowserPageSaveInfo *in_info);
SLIM_API void TBrowser_FinalizePageSaveInfo(TBrowser *self, TBrowserPageSaveInfo *in_info);
SLIM_API slim_int TBrowser_PaneMakePageSaveInfo(TBrowser *self, TBrowserPane *in_pane, TBrowserPageSaveInfo *out_info, slim_int in_flag);
SLIM_API slim_int TBrowser_WindowMakePageSaveInfo(TBrowser *self, TBrowserWindow *in_window, TBrowserPageSaveInfo *out_info, slim_int in_flag);
SLIM_API slim_bool TBrowser_WindowReadPageSaveInfo(TBrowser *self, TBrowserWindow *in_window, TBrowserPageSaveInfo *in_info);
SLIM_API slim_bool TBrowser_WindowReadSavedPageByID(TBrowser *self, TBrowserWindow *in_window, TSavedPageDataID in_id);
SLIM_API slim_int TBrowser_WindowSavedPageType(TBrowser *self, TBrowserWindow *in_win);
SLIM_API void TBrowser_WindowHistoryClearBySavedPageDataID(TBrowser *self, TBrowserWindow *in_window, TSavedPageDataID in_id);
SLIM_API TSavedPageDataID TBrowser_WindowSavedPageDataID(TBrowser *self, TBrowserWindow *in_win);
#endif /* SLIM_CONFIG_USE_PAGESAVE */

/* slim_page_save_cache.c */

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
SLIM_API void TBrowser_SetPageSaveCacheMode(TBrowser *self, slim_int in_mode);
SLIM_API void TBrowser_PageSaveInfoSetNotifyCache(TBrowser *self, TBrowserPageSaveInfo *in_info, slim_char *in_filename, slim_int in_len);
SLIM_API TURLString TBrowser_PageSaveCacheGetURLByFileName(TBrowser *self, slim_char *in_filename, slim_int in_len);
SLIM_API slim_bool TBrowser_PageSaveCacheRemoveByFileName(TBrowser *self, slim_char *in_filename, slim_int in_len);
SLIM_API slim_bool TBrowser_PageSaveCacheUpdateFileName(TBrowser *self, slim_char *in_old_filename, slim_int in_old_len, slim_char *in_new_filename, slim_int in_new_len);
SLIM_API slim_bool TBrowser_PageSaveCacheSetFileIdentifier(TBrowser *self, slim_char *in_filename, slim_int in_len, slim_int in_val);
SLIM_API void TPageSaveCacheCookie_Initialize(TPageSaveCacheCookie *self);
SLIM_API void TPageSaveCacheCookie_Finalize(TPageSaveCacheCookie *self);
SLIM_API slim_bool TPageSaveCacheCookie_SetBasePath(TPageSaveCacheCookie *self, slim_char *in_s, slim_int in_len);
#endif /* SLIM_CONFIG_USE_PAGESAVE_CACHE */

/* slim_page_save_mht.c */


/* slim_userscript.c */

#ifdef SLIM_CONFIG_USE_USERSCRIPT
SLIM_API slim_int TBrowser_SetUserScriptURL(TBrowser *self, slim_char *in_url_s, slim_int in_url_len, slim_int in_url_charset, slim_int in_flag);
SLIM_API void TBrowser_WindowSetEnableUserScript(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
#endif	/* SLIM_CONFIG_USE_USERSCRIPT */

/* slim_viewer_data.c */

SLIM_API slim_bool TViewerContent_SetRootDocURL(TViewerContent self, TURLString in_url);
SLIM_API void TViewerContent_SetRootDocURLCharSet(TViewerContent self, slim_int in_chset);
SLIM_API TURLString (TViewerContent_RootDocURL)(TViewerContent self);
SLIM_API slim_int (TViewerContent_RootDocURLCharSet)(TViewerContent self);
SLIM_API slim_int (TViewerContent_TextDataItems)(TViewerContent self);
SLIM_API TURLString TViewerContent_GetURL(TViewerContent self, slim_int in_index);
SLIM_API slim_int TViewerContent_GetIndex(TViewerContent self, slim_char *in_url, slim_int in_len);
SLIM_API slim_int TViewerContent_AddData(TViewerContent self, slim_char *in_url, slim_int in_url_len, slim_int in_mime_type, void *in_data, slim_int in_data_len, slim_int in_flag);
SLIM_API slim_bool TViewerContent_AppendTextItem(TViewerContent self, slim_int in_index, slim_int in_charset);
SLIM_API void TViewerContent_ClearTextItem(TViewerContent self);
SLIM_API slim_int TViewerContent_SetGetClearFlag(TViewerContent self, slim_int in_index, slim_int in_flag, slim_int in_which);
SLIM_API slim_int TViewerContent_GetSetMIMEType(TViewerContent self, slim_int in_index, slim_int in_mime_type, slim_bool in_set);
SLIM_API slim_int TViewerContent_GetSetCharSet(TViewerContent self, slim_int in_index, slim_int in_charset, slim_bool in_set);
SLIM_API void TViewerContent_SetFontSize(TViewerContent self, slim_int in_index, slim_int in_size);
SLIM_API void * TViewerContent_LockUnlockDataByIndex(TViewerContent self, slim_int in_index, slim_int *out_length, slim_int *out_mime_type, slim_int *out_flag, slim_bool in_lock);
SLIM_API void * TViewerContent_LockUnlockDataByURL(TViewerContent self, slim_char *in_url, slim_int in_url_len, slim_int *out_length, slim_int *out_mime_type, slim_int *out_flag, slim_bool in_lock);
SLIM_API TViewerContent ViewerContent_New(TViewerContentClass *in_class);

/* slim_viewer_window.c */

SLIM_API TViewerWindow * TBrowser_NewViewerWindow(TBrowser *self, TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_pane);
SLIM_API slim_bool TViewerWindow_DoI18NFragmentJump(TViewerWindow *self, TURLString in_url, slim_int in_charset);
SLIM_API slim_bool TBrowser_ShowViewerWindow(TBrowser *self, TViewerWindow *in_win, TViewerContent in_content);
SLIM_API slim_bool TViewerWindow_GetViewerContentY(TViewerWindow *self, slim_int in_index, slim_int *out_y);

/* slim_wwwcanvas.c */


/* slim_wwwcanvas_draw.c */


/* slim_wwwcanvas_style.c */


/* slim_wwwcanvas_transform.c */


/* slim_css_dict.c */


/* slim_css_lex.c */


/* slim_css_lookup.c */


/* slim_css_parser.c */


/* slim_css_propval.c */


/* slim_css_resolve.c */


/* slim_helper_app.c */

SLIM_API void THelperApp_DeleteStream(THelperApp *self, slim_pix in_pix);
SLIM_API TStreamContent THelperApp_StreamContent(THelperApp *self, slim_pix in_pix);

/* slim_helper_cmd.c */


/* slim_editor.c */


/* slim_editor_append.c */


/* slim_editor_bidi.c */


/* slim_editor_debug.c */


/* slim_editor_draw.c */


/* slim_editor_dynamic.c */


/* slim_editor_embed.c */


/* slim_editor_event.c */

SLIM_API void TPageElementInfo_Tidy(TPageElementInfo *self);

/* slim_editor_form.c */


/* slim_editor_format.c */


/* slim_editor_frame.c */


/* slim_editor_item.c */


/* slim_editor_mutation.c */


/* slim_editor_selection.c */


/* slim_editor_style.c */


/* slim_editor_style_inline.c */


/* slim_editor_table.c */


/* slim_editor_wrap.c */


/* slim_layout.c */


/* slim_pmaker.c */


/* slim_pmaker_html.c */

SLIM_API void TBrowser_HTMLEnableBGSound(TBrowser *self);
SLIM_API void TBrowser_HTMLDisableBGSound(TBrowser *self);
SLIM_API TContent TBrowser_PaneGetBGSoundContent(TBrowser *self, TBrowserPane *in_pane, slim_pix in_bgsound_node);
SLIM_API void TBrowser_HTMLEnableWapAccesskey(TBrowser *self);
SLIM_API void TBrowser_HTMLDisableWapAccesskey(TBrowser *self);

/* slim_pmaker_html_form.c */


/* slim_pmaker_html_frame.c */


/* slim_pmaker_html_mutation.c */


/* slim_pmaker_html_resolve.c */


/* slim_pmaker_html_style.c */


/* slim_pmaker_html_table.c */


/* slim_pmaker_viewercontent.c */


/* slim_style.c */


/* slim_content_determiner_std.c */


/* slim_content_handler.c */


/* slim_content_parser.c */


/* slim_netdoc.c */


/* slim_netdoc_chain.c */


/* slim_outline.c */

SLIM_API slim_pix TOutlineNodeList_NthNode(TOutlineNodeList *self, slim_int in_nth);
SLIM_API void TOutlineNodeList_Delete(TOutlineNodeList *self);

/* slim_outline_debug.c */


/* slim_outline_html.c */


/* slim_outline_xml.c */


/* slim_parser_html.c */


/* slim_parser_plastictext.c */


/* slim_parser_ptext.c */


/* slim_parser_tinyhtml.c */

#ifdef SLIM_CONFIG_USE_TINYHTML
SLIM_API void TBrowser_SetBrowsingMode(TBrowser *self, slim_int in_mode);
SLIM_API void TBrowser_WindowSetBrowsingMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode);
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
SLIM_API void TBrowser_WindowChangeBrowsingMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode);
#endif /* SLIM_CONFIG_USE_RAPID_RENDERING */
#endif /* SLIM_CONFIG_USE_TINYHTML */

/* slim_parser_viewercontent.c */


/* slim_xmlcontent_parser.c */


/* slim_xxmlschema.c */


/* slim_www_util.c */

SLIM_API slim_int TFrameSetSchema_StructSize(TFrameSetSchema *self);
SLIM_API void TFrameSetSchema_ToPixelSizeX(TFrameSetSchema *self, slim_int in_width, slim_int in_height, slim_int in_virtual_width, slim_int in_virtual_height);
SLIM_API slim_bool TFrameSetSchema_RepartitionX(TFrameSetSchema *self, slim_int in_index, slim_int in_delta, slim_int in_size, slim_int in_virtual_size, slim_bool in_vertical);
SLIM_API void TFrameSetSchema_ToAbstractSizeX(TFrameSetSchema *self, slim_int in_size, slim_int in_virtual_size, slim_bool in_vertical);
SLIM_API slim_bool slim_www_is_script_token(slim_int in_token);
SLIM_API slim_int slim_www_read_input_token(slim_char *in_s, slim_int in_len, slim_int *out_token, slim_char **out_uri_s, slim_int *out_uri_len);
