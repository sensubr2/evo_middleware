/*
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_aws.c */

TFontDatabase * TBrowserPane_AWSFontDatabase(TBrowserPane *self);
slim_bool TBrowserPane_AWSGetButtonLabel(TBrowserPane *self, slim_int in_type, slim_int in_charset, slim_char **out_s, slim_int *out_len);
TAWSFont TBrowserPane_AWSFindFont(TBrowserPane *self, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
void TBrowserPane_AWSForgetFont(TBrowserPane *self, TAWSFont in_font);
void TBrowserPane_AWSGetFontMetricsInfo(TBrowserPane *self, TAWSFont in_font, TFontMetricsInfo *out_info);
slim_bool TBrowserPane_AWSGetFontCharWidthInfo(TBrowserPane *self, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
slim_int TBrowserPane_AWSGetCharsWidth(TBrowserPane *self, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
void TBrowserPane_AWSGetSymbolMarkerMetrics(TBrowserPane *self, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
TAWSDrawContext TBrowserPane_AWSGetDrawContext(TBrowserPane *self, TRect *in_r);
void TBrowserPane_AWSReleaseDrawContext(TBrowserPane *self, TAWSDrawContext in_dc);
void TBrowserPane_AWSDrawText(TBrowserPane *self, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);
void TBrowserPane_AWSFillRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
void TBrowserPane_AWSBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
#ifdef USE_EXT_RESIZE
void TBrowserPane_AWSStretchBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src_rect, TRect *in_clip,slim_int in_src_x, slim_int in_src_y);
#endif  /*USE_EXT_RESIZE*/
void TBrowserPane_AWSTilePixelMap(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
void TBrowserPane_AWSDrawBorder(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
void TBrowserPane_AWSDrawFocusOutline(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size);
void TBrowserPane_AWSDrawSymbolMarker(TBrowserPane *self, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
void TBrowserPane_AWSScrollPane(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
void TBrowserPane_AWSCopyArea(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
void TBrowserPane_AWSInvalRect(TBrowserPane *self, TRect *in_r);
void TBrowserPane_AWSUpdatePane(TBrowserPane *self);
void TBrowserPane_AWSGetClipRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *out_r);
void TBrowserPane_AWSSetClipRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r);
void TBrowserPane_AWSSetPaneTitle(TBrowserPane *self, TString in_title, slim_int in_charset);
void TBrowserPane_AWSShowPaneScroll(TBrowserPane *self, slim_int in_which, slim_bool in_show);
void TBrowserPane_AWSSetPaneScrollPos(TBrowserPane *self, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom);
void TBrowserPane_AWSGetPaneGeometry(TBrowserPane *self, slim_int *out_width, slim_int *out_height);
void TBrowserPane_AWSGetPaneVirtualGeometry(TBrowserPane *self, slim_int *out_width, slim_int *out_height);
void TBrowserPane_AWSGetPaneScrollBarSize(TBrowserPane *self, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height);
slim_bool TBrowserPane_AWSGetPanePosition(TBrowserPane *self, TBrowserPane *in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y);
void TBrowserPane_AWSSetCursor(TBrowserPane *self, TAWSCursorInfo *in_info);
slim_bool TBrowserPane_AWSNewSplitPane(TBrowserPane *self, TAWSSplitter *out_splitter, TAWSPane *out_pane);
slim_bool TBrowserPane_AWSApplyFrameSetSchema(TBrowserPane *self, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane);
void TBrowserPane_AWSCancelFrameSetSchema(TBrowserPane *self);
void TBrowserPane_AWSDeleteSplitPane(TBrowserPane *self);
slim_bool TBrowserPane_AWSSelectPane(TBrowserPane *self, slim_bool in_select);
slim_bool TBrowserPane_AWSNewInsidePane(TBrowserPane *self, TRect *in_r, TAWSSplitter *out_splitter, TAWSPane *out_pane);
void TBrowserPane_AWSDeleteInsidePane(TBrowserPane *self);
void TBrowserPane_AWSShowInsidePane(TBrowserPane *self, TAWSDrawContext in_dc, slim_bool in_show);
void TBrowserPane_AWSMoveInsidePaneTo(TBrowserPane *self, slim_int in_x, slim_int in_y);
void TBrowserPane_AWSResizeInsidePane(TBrowserPane *self, slim_int in_width, slim_int in_height);
slim_bool TBrowserPane_AWSChangeChildPaneType(TBrowserPane *self, TBrowserPane *in_child_pane, slim_bool in_inside_pane);
TAWSControl TBrowserPane_AWSNewControl(TBrowserPane *self, TAWSControlInfo *in_info);
slim_bool TBrowserPane_AWSSetControlValue(TBrowserPane *self, TAWSControl in_control, TPageInputValue *in_value);
slim_bool TBrowserPane_AWSGetControlValue(TBrowserPane *self, TAWSControl in_control, TPageInputValue *out_value);
slim_bool TBrowserPane_AWSAddSelectItem(TBrowserPane *self, TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info);
slim_bool TBrowserPane_AWSRemoveSelectItem(TBrowserPane *self, TAWSControl in_control, slim_pix in_page_input_pix, slim_int in_n);
slim_bool TBrowserPane_AWSAddOptGroup(TBrowserPane *self, TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_optgroup);
slim_bool TBrowserPane_AWSRemoveOptGroup(TBrowserPane *self, TAWSControl in_control, slim_pix in_page_input_pix, slim_opaque in_optgroup);
void TBrowserPane_AWSShowControl(TBrowserPane *self, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show);
void TBrowserPane_AWSMoveControlTo(TBrowserPane *self, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y);
void TBrowserPane_AWSDeleteControl(TBrowserPane *self, TAWSControl in_control, slim_int in_type);
void TBrowserPane_AWSEnterControlEdit(TBrowserPane *self, TAWSControl in_control);
void TBrowserPane_AWSNotifyFocus(TBrowserPane *self, TAWSWindow in_focused_window, TAWSPane in_focused_pane, TAWSControl in_focused_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_blur_control);
slim_bool TBrowserPane_AWSWMLDoButtonAdd(TBrowserPane *self, slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int in_type, slim_bool in_option, slim_pix in_pix);
void TBrowserPane_AWSWMLDoButtonRemoveAll(TBrowserPane *self);
void TBrowserWindow_AWSSetBrowserPane(TBrowserWindow *self, TAWSPane in_aws_pane, TBrowserPane *in_pane);
#if 0
TAWSWindow BrowserWindow_AWSNewWindow(TBrowserWindowClass *in_class, slim_char *in_features, TBrowserWindow **out_window);
#endif
void TBrowserWindow_AWSDeleteWindow(TBrowserWindow *self);
#ifdef SLIM_CONFIG_DEBUG
void TBrowserPane_AWSFrameRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size, TColor in_color);
#endif
slim_bool TAWSEvent_InitMouseEventWithParam2(TAWSEvent *self, slim_int in_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_button, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix);

/* slim_browser_app.c */

slim_bool TBrowser_SetUserAgentName(TBrowser *self, slim_char *in_user_agent);
#ifdef SLIM_CONFIG_DOM
slim_bool TBrowser_SetNavigatorAttr(TBrowser *self, slim_int in_attr, slim_char *in_value);
#endif
slim_int TBrowser_Default_PaneHandleNextContent(TBrowser *self, TBrowserPane *in_pane);
slim_int TBrowser_PaneHandleNextContent(TBrowser *self, TBrowserPane *in_pane);
slim_bool TBrowser_CommandPost(TBrowser *self, TBrowserCommand *in_command);
TBrowserCommand * TBrowser_CommandFetchMatched(TBrowser *self, TBRCmdMatchParam *in_param);
slim_bool TBrowser_CommandGet(TBrowser *self, slim_int in_n, TBrowserCommand *out_command);
slim_bool TFocusMoveInfo_NextTargetVector(TFocusMoveInfo *self, slim_int in_dir, slim_int *out_x, slim_int *out_y);
slim_bool TFocusMoveInfo_IsTabIndexEnabled(TFocusMoveInfo *self);
void TBrowser_L1Info(TBrowser *self, slim_int *out_entries, slim_int *out_max_entries, slim_int *out_total_size, slim_int *out_max_total_size, slim_int *out_content_size);
void TBrowser_L2Info(TBrowser *self, slim_int *out_entries, slim_int *out_max_entries, slim_int *out_total_size, slim_int *out_max_total_size, slim_int *out_content_size);
slim_int TBrowser_SetMemoryCrisisType(TBrowser *self, slim_int in_type);
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
slim_int TBrowser_CheckContentVirus(TBrowser *self, slim_byte *in_data, slim_int in_len, slim_int in_mimetype, slim_int in_charset, TVirusCheckLog **out_log, slim_int *out_safelen);
slim_int TBrowser_CheckURLVirus(TBrowser *self, slim_char *in_url, slim_int in_len, slim_int in_charset, TVirusCheckLog **out_log);
#endif
slim_int TBrowser_SimpleSerialize(TBrowser *self, TSerializable *in_obj, void *out_buf, slim_int in_buf_len);
slim_int TBrowser_SimpleDeserialize(TBrowser *self, TDeserializable *in_obj, void *in_buf, slim_int in_buf_len);
void TBrowser_DeleteLocalParam(TBrowser *self, slim_pix in_pix);
slim_pix TBrowser_FindLocalParamX(TBrowser *self, slim_int in_id, slim_pix in_root_pix);
slim_pix TBrowser_AppendLocalParamX(TBrowser *self, TBRLocalParam *in_param, slim_int in_size, slim_pix in_root_pix);
void TBrowser_ClearLocalParamsX(TBrowser *self, slim_pix in_root_pix);
void TInvokerInfo_SetInvoker(TInvokerInfo *self, slim_int in_invoker, slim_int in_invoker_ex_info, slim_opaque in_requester);
void TInvokerInfo_Initialize(TInvokerInfo *self);
void TInvokerInfo_Duplicate(TInvokerInfo *self, TInvokerInfo *in_src_info);
slim_pix TBrowser_NewEventParamHolder(TBrowser *self);
slim_pix TBrowser_AppendEventParam(TBrowser *self, slim_pix in_holder, slim_char *in_name, slim_int in_name_len, slim_opaque in_value, TBrowserEventParam_TidyValueProc in_tidy_proc, slim_opaque in_aux);
slim_pix TBrowser_FindEventParam(TBrowser *self, slim_pix in_holder_pix, slim_char *in_name, slim_int in_name_len);
slim_opaque TBrowser_EventParamValue(TBrowser *self, slim_pix in_pix);
void TBrowser_DeleteEventParam(TBrowser *self, slim_pix in_holder_pix, slim_char *in_name, slim_int in_name_len);
void TBrowser_EventParamHolder_AddRef(TBrowser *self, slim_pix in_holder_pix);
void TBrowser_EventParamHolder_DelRef(TBrowser *self, slim_pix in_holder_pix);

/* slim_browser_cmd.c */

slim_bool TBRCmdMatchParam_Equal(TBRCmdMatchParam *self, TBRCmdMatchParam *in_target);
slim_bool TBrowserCommand_CheckCommandID(TBrowserCommand *self, slim_opaque in_id);
slim_bool TBrowser_PostSetLocation(TBrowser *self, TBrowserPane *in_target_pane, TBrowserPane *in_src_pane, TContentRequest *in_req, slim_pix in_form_pix, slim_pix in_history_entry_pix, TInvokerInfo *in_invoker_info);
slim_bool TBrowser_PostRequestInclusion(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req, slim_pix in_incl_pix, slim_int in_incl_type, slim_int in_mimetype, TInvokerInfo *in_invoker_info);
slim_bool TBrowser_PostHistoryBackForw(TBrowser *self, TBrowserWindow *in_window, slim_int in_step, slim_int in_by, TInvokerInfo *in_invoker_info);
slim_bool TBrowser_PostCookieDialog(TBrowser *self, THTTPCookies *in_cookies, TURLString in_url, slim_char *in_cookie_string, slim_int in_cookie_string_len);
slim_bool TBrowser_PostConnectDialog(TBrowser *self, THTTPChannel in_channel, TURLString in_url, slim_int in_method, TPostData in_post_data);
slim_bool TBrowser_PostRedirectDialog(TBrowser *self, THTTPChannel in_channel, slim_int in_status_code, slim_int in_content_by, slim_int in_method, TURLString in_url, TURLString in_new_url);
slim_bool TBrowser_PostPostDialog(TBrowser *self, THTTPChannel in_channel, TURLString in_url, TPostData in_post_data);
slim_bool TBrowser_PostAuthDialog(TBrowser *self, THTTPChannel in_channel, slim_int in_target, slim_int in_type, slim_split_ss *in_challenge, slim_split_ss *in_realm, TURLString in_url, TFixedString in_host, slim_int in_port);
slim_bool TBrowser_PostServerCertConfirmDialog(TBrowser *self, TSSL in_ssl, slim_int in_verify_result, TCertList in_list);
slim_bool TBrowser_PostClientCertSelectDialog(TBrowser *self, TSSL in_ssl, TClientCertList in_list);
slim_bool TBrowser_PostStartScript(TBrowser *self, TBrowserPane *in_pane);
#ifdef SLIM_CONFIG_DOM
slim_bool TBrowser_PostJSAlertDialog(TBrowser *self, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self));
slim_bool TBrowser_PostJSConfirmDialog(TBrowser *self, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_positive_label, slim_int in_positive_label_len, slim_char *in_negative_label, slim_int in_negative_label_len, TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self));
slim_bool TBrowser_PostJSPromptDialog(TBrowser *self, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_value, slim_int in_value_len, TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self));
slim_bool TBrowser_PostJSHttpRequest(TBrowser *self, TScriptEngineClass *in_engine_class, TDOMObj in_object, TBrowserPane *in_src_pane, TContentRequest *in_req, TInvokerInfo *in_invoker_info);
slim_bool TBrowser_PostJSTimeoutDialog(slim_opaque in_thread);
void TBrowser_ZapJSTimeoutRelatedCommands(slim_opaque in_thread);
#endif/* SLIM_CONFIG_DOM */
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
slim_bool TBrowser_PostWMLSAlertDialog(TBrowser *self, TString in_message, void (*in_abort_proc)(TBrowserCommand *self));
slim_bool TBrowser_PostWMLSConfirmDialog(TBrowser *self, TString in_message, TString in_positiveLabel, TString in_negativeLabel, void (*in_abort_proc)(TBrowserCommand *self));
slim_bool TBrowser_PostWMLSPromptDialog(TBrowser *self, TString in_message, TString in_value, void (*in_abort_proc)(TBrowserCommand *self));
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
slim_bool TBrowser_PostOpenWindow(TBrowser *self, TBrowserPane *in_pane, TFixedString in_target_name, TFixedString in_feature, slim_int in_by, TContentRequest *in_req, slim_pix in_form_pix, TDOMBind *in_bind, TInvokerInfo *in_invoker_info, void (*in_abort_proc)(TBrowserCommand *self));
slim_bool TBrowser_PostCloseWindow(TBrowser *self, TBrowserPane *in_src_pane, TBrowserWindow *in_window, slim_int in_by, TInvokerInfo *in_invoker_info);
slim_bool TBrowser_PostStartPlugin(TBrowser *self, TNSPlugin *in_plugin, slim_pix in_class_pix, slim_pix in_instance_pix, TBrowserPane *in_pane, slim_int in_type_id, TString in_classid, TURLString in_url, TString in_name, TString in_desc);
slim_bool TBrowser_PostRequestRenovate(TBrowser *self, TBrowserPane *in_pane, TRenovateInfo *in_info);
slim_bool TBrowser_PostHelperTypeAvail(TBrowser *self, slim_pix in_stream_pix);
slim_bool TBrowser_PostHelperDone(TBrowser *self, slim_pix in_stream_pix);
slim_bool TBrowser_PostHelperProgressInfo(TBrowser *self, slim_pix in_stream_pix);
slim_bool TBrowser_PostDeleteWindow(TBrowser *self, TBrowserWindow *in_window);
slim_bool TBrowser_PostStreamState(TBrowser *self, slim_int in_state, TURLString in_url);
slim_bool TBrowser_PostContentState(TBrowser *self, TBrowserPane *in_pane, slim_int in_state, TURLString in_url);
slim_bool TBrowser_PostPaneState(TBrowser *self, TBrowserPane *in_pane, slim_int in_state);
slim_bool TBrowser_PostWindowState(TBrowser *self, TBrowserWindow *in_window, slim_int in_state);
slim_bool TBrowser_PostFrameSetState(TBrowser *self, TBrowserPane *in_pane, slim_int in_state);
slim_bool TBrowser_PostWindowProgressInfo(TBrowser *self, TBrowserWindow *in_window);
slim_bool TBrowser_PostError(TBrowser *self, slim_int in_type, void *in_win_or_pane, slim_int in_code, TURLString in_url, slim_int in_param);
slim_bool TBrowser_PostInputFormatError(TBrowser *self, TBrowserPane *in_pane, TString in_format, TString in_value);
slim_bool TBrowser_PostInputValidityError(TBrowser *self, TBrowserPane *in_pane, TString in_message);
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
slim_bool TBrowser_PostContentError(TBrowser *self, TBrowserPane *in_pane, slim_int in_code, slim_int in_status_code, TURLString in_url, slim_int in_by, slim_bool in_inclusion, slim_bool in_next_content,TString in_message);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
slim_bool TBrowser_PostContentError(TBrowser *self, TBrowserPane *in_pane, slim_int in_code, slim_int in_status_code, TURLString in_url, slim_int in_by, slim_bool in_inclusion, slim_bool in_next_content);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
#ifdef SLIM_CONFIG_USE_XML
slim_bool TBrowser_PostXMLSAXError(TBrowser *self, slim_int in_type, TSAXParseException *in_e);
#endif
slim_bool TBrowser_PostViewerWindowSetLocation(TBrowser *self, slim_int in_subtype, TBrowserCommand_ViewerWindowSetLocation *in_cmd);
slim_bool TBrowser_PostViewerWindowRequestInclusion(TBrowser *self, slim_int in_inclusion_type, TBrowserPane *in_pane, TURLString in_url);
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
slim_bool TBrowser_PostBrowsingMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode);
#endif
slim_bool TBrowser_PostOEMCommand(TBrowser *self, slim_int in_type, slim_int in_subtype, BrowserCommand_AbortProc in_abort_proc, BrowserCommand_OEM_ReplyProc in_reply_proc, BrowserCommand_OEM_TidyProc in_tidy_proc, BrowserCommand_OEM_IsMatchedProc in_ismatched_proc, void *in_cmd, slim_int in_size);
void TBrowser_ZapPaneRelatedCommands(TBrowser *self, TBrowserPane *in_pane, slim_int in_reason);
void TBrowser_ZapJSRelatedCommands(TBrowser *self, TBrowserPane *in_pane);
void TBrowser_ZapWindowRelatedCommands(TBrowser *self, TBrowserWindow *in_win);
void TBrowser_ZapHTTPChannelRelatedCommands(TBrowser *self, THTTPChannel in_channel);
void TBrowser_ZapSSLRelatedCommands(TBrowser *self, TSSL in_ssl);
void TBrowser_ZapHistoryEntryRelatedCommands(TBrowser *self, TBrowserWindow *in_win, TBrowserPane *in_pane, slim_pix in_entry_pix);
void TBrowser_ZapHelperStreamRelatedCommands(TBrowser *self, slim_pix in_stream_pix);
void TBrowser_ZapInclusionRelatedCommands(TBrowser *self, TBrowserPane *in_pane, slim_pix in_incl_pix);
void TBrowser_ZapCommandsByParam(TBrowser *self, TBRCmdMatchParam *in_param);
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
slim_bool TBrowserCommand_IsRequestedURLVirus(TBrowserCommand *in_cmd);
TVirusCheckLog * TBrowserCommand_RobVirusCheckLog(TBrowserCommand *in_cmd);
slim_bool TBrowser_PostDetectVirus(TBrowser *self, slim_int in_type, TBrowserPane *in_pane, TContent in_content, TURLString in_url, slim_int in_level);
slim_bool TBrowser_PostVirusCheckLog(TBrowser *self, slim_int in_type, TBrowserPane *in_pane, TContent in_cont, TVirusCheckLog *in_log);
slim_bool TBrowser_PostVirusCheckError(TBrowser *self, slim_int in_type, TBrowserPane *in_pane, TContent in_cont, TURLString in_url, slim_int in_error);
#endif
slim_int TBrowserCommandQueue_Length(TBrowserCommandQueue *self);
slim_pix TBrowserCommandQueue_Nth(TBrowserCommandQueue *self, slim_int in_n);
TBrowserCommand * TBrowserCommandQueue_Lock(TBrowserCommandQueue *self, slim_pix in_pix);
void TBrowserCommandQueue_Unlock(TBrowserCommandQueue *self, slim_pix in_pix);
TBrowserCommand * TBrowserCommandQueue_Fetch(TBrowserCommandQueue *self, slim_pix in_pix);
slim_pix TBrowserCommandQueue_Remand(TBrowserCommandQueue *self, TBrowserCommand *in_cmd);
slim_pix TBrowserCommandQueue_AppendX(TBrowserCommandQueue *self, TBrowserCommand *in_cmd, slim_int in_flag);
slim_bool TBrowserCommandQueue_RemoveX(TBrowserCommandQueue *self, slim_pix in_pix, slim_bool in_tidy);
slim_pix TBrowserCommandQueue_Find(TBrowserCommandQueue *self, TBRCmdMatchParam *in_param);
slim_bool TBrowserCommandQueue_Initialize(TBrowserCommandQueue *self, TBrowser *in_browser);
void TBrowserCommandQueue_Finalize(TBrowserCommandQueue *self);
slim_int TBrowserCommandHandler_HandleCommand(TBrowserCommandHandler *self, TBrowserCommand *in_cmd);

/* slim_browser_history.c */

void TBrowserHistory_ClearPageSaveContent(TBrowserHistory *self);
slim_pix TBrowserHistory_FindByPane(TBrowserHistory *self, slim_pix in_pix, TBrowserPane *in_pane);
slim_pix TBrowserHistory_Default_RemoveEntry(TBrowserHistory *self, slim_pix in_pix);
slim_pix TBrowserHistory_NextPrevEntry(TBrowserHistory *self, slim_pix in_pix, slim_bool in_next);
slim_int TBrowserHistory_CompareEntry(TBrowserHistory *self, slim_pix in_former, slim_pix in_latter);
void TBrowserHistory_UnchainEntry(TBrowserHistory *self, slim_pix in_pix);
slim_pix TBrowserHistory_MoveCurrentPosition(TBrowserHistory *self, slim_int in_n, slim_bool in_complete);
void TBrowserHistory_AddEntry(TBrowserHistory *self, TBrowserPane *in_pane, slim_bool in_insert);
void TBrowserHistory_DefaultAdd(TBrowserHistory *self, TBrowserPane *in_pane);
void TBrowserHistory_Add(TBrowserHistory *self, TBrowserPane *in_pane);
void TBrowserHistory_UpdateEntry(TBrowserHistory *self, TBrowserPane *in_pane);
void TBrowserHistory_DefaultUpdate(TBrowserHistory *self, TBrowserPane *in_pane, TContentRequest *in_req);
void TBrowserHistory_Update(TBrowserHistory *self, TBrowserPane *in_pane, TContentRequest *in_req);
void TBrowserHistory_Restore(TBrowserHistory *self, TBrowserPane *in_pane);
void TBrowserHistory_RemoveDispensableFormValue(TBrowserHistory *self, TBrowserPane *in_pane);
void TBrowserHistory_SetFramePanes(TBrowserHistory *self, TBrowserPane *in_pane);
slim_int TBrowserHistory_RequestFrameContent(TBrowserHistory *self, TBrowserPane *in_pane, slim_int in_req_flag, TInvokerInfo *in_invoker_info);
void TBrowserHistory_SetPaneNodeFlagByPane(TBrowserHistory *self, TBrowserPane *in_pane, slim_int in_flag, slim_bool in_set);
void BrowserHistory_Initialize(TBrowserHistoryClass *in_class, void (*in_notify_proc)(TBrowserHistory *in_history, slim_int in_type));
void BrowserHistory_Finalize(TBrowserHistoryClass *in_class);
slim_bool TBrowserHistory_Initialize(TBrowserHistory *self, TBrowserHistoryClass *in_class, TBrowser *in_browser, TBrowserWindow *in_window);
void TBrowserHistory_Finalize(TBrowserHistory *self);
void TBrowserHistory_MakeEmpty(TBrowserHistory *self);
slim_pix TBrowserHistory_BackForwPix(TBrowserHistory *self, slim_int in_n);
slim_bool TBrowserHistory_QueryBackForwX(TBrowserHistory *self, slim_int in_n, slim_int in_by, TInvokerInfo *in_invoker_info);
slim_int TBrowserHistory_GetRequestInfo(TBrowserHistory *self, slim_int in_n, slim_int in_by, THistoryRequestInfo *out_info_list);
slim_bool TBrowserHistory_Default_DoBackForw(TBrowserHistory *self, slim_int in_n, slim_int in_requests, THistoryRequestInfo *in_info_list, TInvokerInfo *in_invoker_info);
slim_bool TBrowserHistory_ReplyToBackForw(TBrowserHistory *self, slim_int in_n, slim_int in_requests, THistoryRequestInfo *in_info_list, TInvokerInfo *in_invoker_info, slim_bool in_back_forw);
void TBrowserHistory_Clear(TBrowserHistory *self, slim_bool in_back, slim_bool in_forw);
void TBrowserHistory_ClearByMultiContentReviver(TBrowserHistory *self, TMultiContentReviver in_reviver);
void TBrowserHistory_ClearBySavedPageDataID(TBrowserHistory *self, TSavedPageDataID in_id);
slim_bool TBrowserHistory_MakeURLTitle(TBrowserHistory *self, slim_int in_n, TURLString *out_url, slim_int *out_url_charset, TFixedString *out_fragment, slim_int *out_fragment_charset, TString *out_title, slim_int *out_title_charset);
void TBrowserHistory_RememberFormValue(TBrowserHistory *self);
void TBrowserHistory_ForgetFormValue(TBrowserHistory *self);
slim_bool TBrowserHistory_RecallFormValue(TBrowserHistory *self, TBrowserPane *in_pane, TPageInput *inout_input, slim_int in_form, slim_int in_input, slim_int in_option);
void TBrowserHistory_NotifyDeletePane(TBrowserHistory *self, TBrowserPane *in_pane);
#ifdef SLIM_CONFIG_HISTORY_DEBUG
void BrowserHistory_SetDebugProc(TBrowserHistoryClass *in_class, void (*in_notify_proc)(TBrowserHistory *in_history, slim_int in_type));
#endif
void TBrowserHistory_GetSerializable(TBrowserHistory *self, TSerializable *out_serializable);
void TBrowserHistory_GetDeserializable(TBrowserHistory *self, TDeserializable *out_deserializable);

/* slim_browser_log.c */

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME /* logging system : uses global variables */
slim_bool Log_Initialize(void);
void Log_Finalize(void);
void Log_StartAll(void);
void Log_EndAll(slim_int in_all_sleep);
void Log_StartOne(void);
void Log_EndOne(slim_int in_id, slim_int in_result);
void Log_DocStart(void);
void Log_DocDone(slim_char *in_url, slim_int in_len);
#endif /* end SLIM_CONFIG_LOGGING_PROGRESS_TIME  */

/* slim_browser_null.c */

void TBrowser_NullBrowserInit(TBrowser *self);
void TBrowser_NullBrowserFin(TBrowser *self);
TBrowserWindow * TBrowser_NewNullWindow(TBrowser *self);
void TBrowser_DeleteNullWindow(TBrowser *self, TBrowserWindow *in_window);
slim_int TBrowser_SetNullWindowLocationX(TBrowser *self, TBrowserWindow *in_window, slim_int in_method, slim_char *in_url, slim_int in_len, TURLString in_referer, slim_int in_charset, TPostData in_post_data, slim_int in_by);
slim_int TBrowser_NullWindowProgress(TBrowser *self, TBrowserWindow *in_window, TBrowserCommandHandler *in_handler);
#if 0
void TBrowser_AutoCrawl(TBrowser *self);
#endif

/* slim_browser_pane.c */

slim_bool TPaneLocalParam_Init(TPaneLocalParam *self, slim_int in_id, BRLocalParam_TidyProc in_tidy, slim_int in_objsize, PaneLocalParam_DuplicateProc in_dup_proc);
slim_pix TBrowserPane_SaveLocalParams(TBrowserPane *self);
slim_bool TBrowserPane_LoadLocalParams(TBrowserPane *self, slim_pix in_root_pix);
slim_pix TBrowserPane_AppendLocalParamX(TBrowserPane *self, TPaneLocalParam *in_param, slim_bool in_next);
void BrowserPane_Initialize(TBrowserPaneClass *in_class, TBrowser *in_browser, TBrowserPane *in_pane_storage, TContentClass *in_content_class, TNetDocChainClass *in_docchain_class, TPageLayoutClass *in_layout_class, TPageEditorClass *in_editor_class);
void BrowserPane_Finalize(TBrowserPaneClass *in_class);
TBrowserPane * BrowserPane_New(TBrowserPaneClass *in_class, TBrowserWindow *in_window, TBrowserPane *in_parent, TAWSPane in_aws_pane);
void TBrowserPane_NotifyContentState(TBrowserPane *self, slim_bool in_next, slim_bool in_final);
slim_bool TBrowserPane_CanAllocNewPane(TBrowserPane *self, slim_int in_num);
void TBrowserPane_SetMarginAndScrolling(TBrowserPane *self, slim_int in_margin_width, slim_int in_margin_height, slim_int in_scrolling);
void TBrowserPane_GetMarginAndScrolling(TBrowserPane *self, slim_int* out_margin_width, slim_int *out_margin_height, slim_int *out_scrolling);
slim_bool TBrowserPane_Start(TBrowserPane *self, TNetDocEvaluator *in_evaluator);
#ifdef SLIM_CONFIG_USE_FEED
void TBrowserPane_AdjustFeedPagePref(TBrowserPane *self);
#endif
slim_int TBrowserPane_SetPagePref(TBrowserPane *self);
void TBrowserPane_SetPreferredMediaTypePagePref(TBrowserPane *self);
void TBrowserPane_Tidy(TBrowserPane *self, slim_int in_method);
void TBrowserPane_DeleteWithDescendants(TBrowserPane *self);
void TBrowserPane_ReadyUpdateFocusStyleForRePageMake(TBrowserPane *self);
slim_int TBrowserPane_ProgressOne(TBrowserPane *self, slim_int *out_sleep);
void TBrowserPane_AbortOne(TBrowserPane *self, slim_int in_flag, slim_bool in_renovate);
void TBrowserPane_Abort(TBrowserPane *self, slim_int in_flag);
void TBrowserPane_DefaultInitContentRequest(TBrowserPane *self, TContentRequest *in_req);
void TBrowserPane_SetRequestPagePref(TBrowserPane *self);
void TBrowserPane_InitContentRequest(TBrowserPane *self, TContentRequest *in_req);
void TBrowserPane_AbortOnload(TBrowserPane *self);
void TBrowserPane_Default_CloseNextContent(TBrowserPane *self, slim_int in_case);
void TBrowserPane_CloseNextContent(TBrowserPane *self, slim_int in_case);
void TBrowserPane_OpenNextContent(TBrowserPane *self, TContent in_content);
void TBrowserPane_ReplaceNextContent(TBrowserPane *self, TContent in_new_cont, slim_bool in_abort_old);
slim_bool TBrowserPane_SetLocationX(TBrowserPane *self, TBrowserPane *in_src_pane, TContentRequest *in_req, slim_pix in_form_pix, TInvokerInfo *in_invoker_info);
slim_bool TBrowserPane_OpenWindowX(TBrowserPane *self, TFixedString in_target_name, slim_int in_by, TContentRequest *in_req, slim_pix in_form_pix);
slim_bool TBrowserPane_RequestIsFragmentJump(TBrowserPane *self, TContentRequest *in_next);
slim_bool TBrowserPane_RestartPageMaker(TBrowserPane *self);
slim_int TBrowserPane_RequestFrame(TBrowserPane *self, TBrowserPane *in_frame_pane, slim_int in_req_flag, TURLString in_url, slim_int in_chset, slim_int in_margin_width, slim_int in_margin_height, slim_int in_scrolling);
slim_int TBrowserPane_RequestContent(TBrowserPane *self, TContentRequest *in_req, TInvokerInfo *in_invoker_info, slim_pix in_history_entry_pix, slim_bool *out_opened);
slim_int TBrowserPane_Reload(TBrowserPane *self, TBrowserPane *in_src_pane, slim_int in_flag, TInvokerInfo *in_invoker_info, slim_bool in_is_frame);
slim_bool TBrowserPane_FireUnloadEvent(TBrowserPane *self, TPageEvent *in_event);
slim_int TBrowserPane_ChangeContent(TBrowserPane *self, TNetDocEvaluator *in_evaluator);
slim_bool TBrowserPane_Resize(TBrowserPane *self);
slim_bool TBrowserPane_IsDescendantPane(TBrowserPane *self, TBrowserPane *in_pane);
slim_bool TBrowserPane_IsSelectablePane(TBrowserPane *self);
slim_bool TBrowserPane_NonClientAreaRect(TBrowserPane *self, TRect *out_r);
slim_bool TBrowserPane_Default_TransCoordToParentPane(TBrowserPane *self, TRect *inout_r);
slim_bool TBrowserPane_TransCoordToParentPane(TBrowserPane *self, TRect *inout_r);
slim_bool TBrowserPane_ScrollAmountIntoView(TBrowserPane *self, TBrowserPane *in_target_pane, TRect *in_r, slim_int *out_dx, slim_int *out_dy);
slim_bool TBrowserPane_WindowViewRect(TBrowserPane *self, TRect *out_view_r);
slim_bool TBrowserPane_NotifyFrameSetState(TBrowserPane *self, slim_bool in_with_frame);
void TBrowserPane_CurrentScroll(TBrowserPane *self, slim_int *out_x, slim_int *out_y);
slim_bool TBrowserPane_ScrollBy(TBrowserPane *self, slim_int in_dx, slim_int in_dy);
slim_bool TBrowserPane_ScrollTo(TBrowserPane *self, slim_int in_x, slim_int in_y);
void TBrowserPane_PendingScrollAndFocus(TBrowserPane *self, slim_int in_x, slim_int in_y, slim_int in_index);
void TBrowserPane_TrackingTarget(TBrowserPane *self, slim_int in_x, slim_int in_y, slim_int in_offset);
slim_int TBrowserPane_CacheMode(TBrowserPane *self);
slim_int TBrowserPane_By(TBrowserPane *self);
TBrowserPane * TBrowserPane_FindReusableChildPane(TBrowserPane *self, slim_pix in_page_frame_pix);
slim_int TBrowserPane_NewSplitPane(TBrowserPane *self, slim_bool in_no_splitter, TBrowserPane **out_pane);
slim_int TBrowserPane_ApplyFrameSetSchema(TBrowserPane *self, slim_pix in_page_frameset_pix);
void TBrowserPane_CancelFrameSetSchema(TBrowserPane *self);
void TBrowserPane_CleanUpFrameSet(TBrowserPane *self);
TBrowserPane * TBrowserPane_NewIFrame(TBrowserPane *self, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane);
void TBrowserPane_SetTitle(TBrowserPane *self, TString in_title, slim_int in_charset);
void TBrowserPaneTraverse_Initialize(TBrowserPaneTraverse *self, TBrowserPane *in_pane, slim_int in_dir);
slim_bool TBrowserPaneTraverse_Visited(TBrowserPaneTraverse *self, TBrowserPane *in_pane, slim_int in_dir);
slim_int TBrowserPaneTraverse_NextX(TBrowserPaneTraverse *self, TBrowserPane **out_pane, slim_int *out_dir, slim_bool in_skip_invalidated_pane);
void TBrowserPaneTraverse_LastVisited(TBrowserPaneTraverse *self, TBrowserPane **out_pane, slim_int *out_dir);
void TBrowserPaneTraverse_SkipDescendants(TBrowserPaneTraverse *self);
slim_int TBrowserPane_CharSetX(TBrowserPane *self, slim_int in_which);
void TBrowserPane_Renovate(TBrowserPane *self, TRenovateInfo *in_info);
slim_bool TBrowserPane_OpenBlankPage(TBrowserPane *self, TURLString in_url, slim_int in_flag);
slim_bool TBrowserPane_OpenDocumentWriteWithLength(TBrowserPane *self, TURLString in_pretended_url, slim_int in_content_type, slim_char *in_s, slim_int in_text_len, slim_int in_charset, slim_int in_flag);
slim_bool TBrowserPane_OpenDocumentWrite(TBrowserPane *self, TURLString in_pretended_url, slim_int in_content_type, TString in_init_text, slim_int in_charset, slim_int in_flag);
slim_int TBrowserPane_MagToExternal(TBrowserPane *self, slim_int in_n);
slim_int TBrowserPane_MagToInternal(TBrowserPane *self, slim_int in_n);
slim_int TBrowserPane_TextMagToExternal(TBrowserPane *self, slim_int in_n);
slim_int TBrowserPane_TextMagToInternal(TBrowserPane *self, slim_int in_n);
void TBrowserPane_LoadImageOnDemand(TBrowserPane *self, slim_pix in_incl_pix);
void TBrowserPane_DeleteDispensableImage(TBrowserPane *self, slim_pix in_incl_pix, slim_bool in_force);
void TBrowserPane_ResetAnimation(TBrowserPane *self);
slim_bool TBrowserPane_ElementAttrValToString(TBrowserPane *self, slim_pix in_pix, slim_char *in_name, slim_int in_len, slim_int in_case, TString *out_value);
slim_bool TBrowserPane_ElementContentToString(TBrowserPane *self, slim_pix in_pix, TString *out_content);
slim_pix TBrowserPane_GetElementByID(TBrowserPane *self, slim_char *in_id, slim_int in_len, TString *out_elem_name);
TOutlineNodeList * TBrowserPane_GetElementsByTagName(TBrowserPane *self, slim_char *in_name, slim_int in_len);
void TBrowserPane_MarkIFrameDeselecting(TBrowserPane *self, slim_bool in_set);
void TBrowserPane_CompleteDeselectIFrame(TBrowserPane *self, slim_pix in_fb_pix);
void TBrowserPane_GetIFrameVirtualSize(TBrowserPane *self, slim_int *out_width, slim_int *out_height);
slim_bool TBrowserPane_CheckColumnRenderingRevalidation(TBrowserPane *self);
#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TBrowserPane_PrepareTranslucentDrawContext(TBrowserPane *self, TRect *in_r, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc);
void TBrowserPane_TidyTranslucentDrawContext(TBrowserPane *self, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc);
#endif
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
slim_bool TBrowserPane_CanOmitVirusCheck(TBrowserPane *self);
#endif
#ifdef SLIM_CONFIG_DEBUG
void TBrowserPane_DebugOutStatistics(TBrowserPane *self);
void TBrowserPane_DebugChangeDrawBorder(TBrowserPane *self);
void TBrowserPane_DebugChangeRandomBGColor(TBrowserPane *self);
#endif
#ifdef SLIM_CONFIG_DEBUG
slim_int TBrowserPane_GetInclusionSource(TBrowserPane *self, slim_bool in_include_root_content, slim_char *in_delim, slim_char *out_buf);
#endif
#ifdef SLIM_CONFIG_DEBUG
slim_int TBrowserPane_MakeSelectedSourceString(TBrowserPane *self, TString *out_string);
void TBrowserPane_DebugDump(TBrowserPane *self);
#endif
slim_bool TBrowserPane_GetStickNaviScrollAmount(TBrowserPane *self, slim_int in_left_x, slim_int *inout_dx, slim_int in_top_y, slim_int *inout_dy, TRect *out_rect);
TURLString TBrowserPane_GetPaneDomainURL(TBrowserPane *self);
slim_bool TBrowserPane_IsAllowedToNavigateTo(TBrowserPane *self, TBrowserPane *in_target_pane, slim_bool in_check_opener);
slim_bool TBrowserPane_IsAllowedToFocusTo(TBrowserPane *self, TBrowserPane *in_target_pane);
TJSContext TBrowserPane_JSContext(TBrowserPane *in_pane);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
TPaneSessionHistory *TPaneSessionHistory_New(void);
TPaneSessionHistory *TPaneSessionHistory_Clone(TPaneSessionHistory *self);
void TPaneSessionHistory_Delete(TPaneSessionHistory *self, TBrowser *in_browser);
TURLString TBrowserPane_CurrentSessionHistoryURL(TBrowserPane *self);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
/* slim_browser_pref.c */

void TBrowser_SetDefaultPref(TBrowser *self);
void TBrowser_InitPref(TBrowser *self);
void TBrowser_FinPref(TBrowser *self);

/* slim_browser_printer.c */


/* slim_browser_visit.c */

slim_bool TBrowserVisitEntry_IsExpired(TBrowserVisit *self, slim_time *in_visit_time);
slim_int TBrowserVisit_Add(TBrowserVisit *self, TBrowserVisitInfo *in_info);
slim_int TBrowserVisit_SetTitle(TBrowserVisit *self, TURLString in_url, TString in_title, slim_int in_charset);
void BrowserVisit_Initialize(TBrowserVisitClass *in_class);
void BrowserVisit_Finalize(TBrowserVisitClass *in_class);
slim_bool TBrowserVisit_Initialize(TBrowserVisit *self, TBrowserVisitClass *in_class);
void TBrowserVisit_Finalize(TBrowserVisit *self);
void TBrowserVisit_MakeEmpty(TBrowserVisit *self);
slim_pix TBrowserVisit_Find(TBrowserVisit *self, TURLString in_url);
void TBrowserVisit_Expire(TBrowserVisit *self);
void TBrowserVisit_CutDown(TBrowserVisit *self);
void TBrowserVisit_Remove(TBrowserVisit *self, slim_int in_n);
void TBrowserVisit_RemovePix(TBrowserVisit *self, slim_pix in_pix);
slim_int TBrowserVisit_ExtendVisitEntry(TBrowserVisit *self, slim_int in_entry_size, TBrowserVisit_NotifyProc in_proc, slim_opaque in_aux, TBrowserVisit_GetSerializableProc in_get_serializable_proc, TBrowserVisit_GetDeserializableProc in_get_deserializable_proc);
void TBrowserVisit_GetDefaultSerializable(TBrowserVisit *self, TSerializable *out_serializable);
void TBrowserVisit_GetSerializable(TBrowserVisit *self, TSerializable *out_serializable);
void TBrowserVisit_GetDefaultDeserializable(TBrowserVisit *self, TDeserializable *out_deserializable);
void TBrowserVisit_GetDeserializable(TBrowserVisit *self, TDeserializable *out_deserializable);
slim_int TBrowserVisit_ObsoleteDeserialize(TBrowserVisit *self, slim_byte *in_buf, slim_int in_len);
#ifdef SLIM_CONFIG_VISIT_DEBUG
void BrowserVisit_SetDebugProc(TBrowserVisitClass *in_class, void (*in_notify_proc)(TBrowserVisit *in_visit));
#endif

#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
void BrowserVisit_SetSyncProc(TBrowserVisitClass *in_class, void (*in_notify_proc)(TBrowserVisit *in_visit));
#endif

/* slim_browser_window.c */

slim_bool BrowserWindow_Initialize(TBrowserWindowClass *in_class, TBrowserPaneClass *in_pane_class, TBrowserHistoryClass *in_history_class, TBrowserVisitClass *in_visit_class);
void BrowserWindow_Finalize(TBrowserWindowClass *in_class);
slim_bool TBrowserWindow_Init(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type);
TBrowserWindow * BrowserWindow_New(TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type);
void TBrowserWindow_Tidy(TBrowserWindow *self);
void TBrowserWindow_Delete(TBrowserWindow *self);
void TBrowserWindow_ReadyRePageMake(TBrowserWindow *self);
TBrowserPane * TBrowserWindow_FindNamedPane(TBrowserWindow *self, TBrowserPane *in_from_here, TFixedString in_name);
void TBrowserWindow_FocusMoveInfo(TBrowserWindow *self, TFocusMoveInfo *out_info, slim_pix in_target_pix, slim_int in_dx, slim_int in_dy);
void TBrowserWindow_DefaultAWSNotifyFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_target, TBrowserPane *in_blur_pane, slim_pix in_blur_target);
void TBrowserWindow_AWSNotifyFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_target, TBrowserPane *in_blur_pane, slim_pix in_blur_target);
void TBrowserWindow_UpdateFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_pix, TBrowserPane *in_blur_pane, slim_pix in_blur_pix, slim_int in_flag, slim_int in_dx, slim_int in_dy);
slim_bool TBrowserWindow_SetFocusX(TBrowserWindow *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_dx, slim_int in_dy, slim_int in_flag);
void TBrowserWindow_BlurFocus(TBrowserWindow *self, TBrowserPane *in_pane, slim_pix in_pix);
TBrowserPane * TBrowserWindow_SearchParentFrame(TBrowserWindow *self, TBrowserPane *in_pane);
slim_bool TBrowserWindow_ParentFrame(TBrowserWindow *self);
TBrowserPane * TBrowserWindow_SearchNextFrame(TBrowserWindow *self, TBrowserPane *in_pane, slim_bool in_ignore_iframe);
slim_bool TBrowserWindow_HasNextFrameX(TBrowserWindow *self, slim_bool in_ignore_iframe);
void TBrowserWindow_NextFrameX(TBrowserWindow *self, slim_bool in_ignore_iframe);
TBrowserPane * TBrowserWindow_SearchPrevFrame(TBrowserWindow *self, TBrowserPane *in_pane, slim_bool in_ignore_iframe);
void TBrowserWindow_PrevFrameX(TBrowserWindow *self, slim_bool in_ignore_iframe);
slim_bool TBrowserWindow_ScrollFrameIntoView(TBrowserWindow *self, TBrowserPane *in_view_pane, TBrowserPane *in_target_pane, slim_pix in_target_pix, slim_bool in_scroll_target_pane);
slim_bool TBrowserWindow_ScrollPanesBy(TBrowserWindow *self, TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy);
slim_bool TBrowserWindow_SelectPane(TBrowserWindow *self, TBrowserPane *in_pane);
void TBrowserWindow_NotifyActionEvent(TBrowserWindow *self, TAWSEvent *in_event);
void TBrowserWindow_StartTextSelection(TBrowserWindow *self, TBrowserPane *in_pane);
void TBrowserWindowProgressInfo_Initialize(TBrowserWindowProgressInfo *self);
void TBrowserWindowProgressInfo_CalcContentSpec(TBrowserWindowProgressInfo *self, TContentSpec in_spec);
void TBrowserWindow_CalcProgressInfo(TBrowserWindow *self, TBrowserWindowProgressInfo *inout_info);
void TBrowserWindow_IncrDecrDocProgressCount(TBrowserWindow *self, slim_int in_n, TBrowserPane *in_pane, TContent in_content, slim_int in_flag);
slim_bool TBrowserWindow_CheckTotalSize(TBrowserWindow *self);
void TBrowserWindow_SetMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom);
void TBrowserWindow_SetTextMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom);
void TBrowserWindow_SetImageMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom);
void TBrowserWindow_SetDrawMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom);
void TBrowserWindow_SetCSSMediaTypes(TBrowserWindow *self, slim_int in_media_types);
void TBrowserWindow_SetMobileLinkDiscovery(TBrowserWindow *self, slim_bool in_enable);
void TBrowserWindow_SetImagePlaceHolderSimpleSettings(TBrowserWindow *self, slim_bool in_simple);

/* slim_depot_canvas.c */

#ifdef SLIM_CONFIG_USE_CANVAS
slim_int TPageDepot_NewWWWCanvas(TPageDepot *self, slim_pix in_page_canvas_pix);
void TPageDepot_DeleteWWWCanvas(TPageDepot *self, slim_pix in_page_canvas_pix);
slim_pix TPageDepot_NewPageCanvas(TPageDepot *self);
void TPageDepot_DeletePageCanvas(TPageDepot *self, slim_pix in_page_canvas_pix);
slim_bool TPageDepot_SetCanvasSize(TPageDepot *self, slim_pix in_page_canvas_pix, slim_int in_width, slim_int in_height);
void TPageDepot_DrawCanvas(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height);
void TPageDepot_TidyPageCanvasList(TPageDepot *self);
#endif /* SLIM_CONFIG_USE_CANVAS */

/* slim_depot_debug.c */

#ifdef SLIM_CONFIG_DEPOT_DEBUG_DUMPTREE
void TPageDepot_DebugDumpTree(TPageDepot *self, PageDepot_DebugDumpTreeProc in_write_proc, slim_opaque in_aux);
#endif

/* slim_depot_event.c */

#ifdef STB_PATCHES_ONCHANGE
void TPageDepot_FireOnChange(TPageDepot *self, TPageEventTarget *in_target,slim_bool in_fired_by_set_text);
#endif  /*STB_PATCHES_ONCHANGE*/
slim_pix TPageDepot_ImageEntryGetX(TPageDepot *self, slim_pix in_entry_pix, slim_int in_which);
slim_pix TPageDepot_FindFocusTargetX(TPageDepot *self, slim_pix in_pix, slim_int in_which);
void TPageDepot_DeselectFocusTargetByPageImage(TPageDepot *self, slim_pix in_page_image_pix);
slim_int TPageDepot_FocusTargetType(TPageDepot *self, slim_pix in_pix);
slim_pix TPageDepot_FocusTargetOutlinePix(TPageDepot *self, slim_pix in_focustarget_pix);
slim_int TPageDepot_FocusTargetFocusOutlineWidth(TPageDepot *self, TPageFocusTarget *in_target);
slim_bool TPageDepot_FocusTargetRectX(TPageDepot *self, slim_pix in_target_pix, TPageFocusTarget *in_target, TRect *out_r, slim_int in_type);
slim_bool TPageDepot_FocusTargetPixRectX(TPageDepot *self, slim_pix in_pix, TRect *out_r, slim_int in_type);
slim_bool TPageDepot_IsFocusTargetVisible(TPageDepot *self, TPageFocusTarget *in_target);
slim_bool TPageDepot_IsFocusTargetViewable(TPageDepot *self, slim_pix in_target_pix, TPageFocusTarget *in_target, slim_int in_dx, slim_int in_dy, TRect *out_r);
void TPageDepot_CalcTargetXY(TPageDepot *self, slim_pix in_element_pix, slim_int *inout_x, slim_int *inout_y);
slim_bool TPageDepot_MakeIsMapAnchorString(TPageDepot *self, slim_pix in_listener_pix, TPageEventListener_IsMapAnchor *in_listener, slim_int in_x, slim_int in_y, TString *out_str);
slim_int PageDepot_GetPseudo(slim_int in_flag);
slim_bool TPageDepot_HandleObserveState_Prepare(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target, slim_pix in_listener_pix, TPageEventListener_ObserveState *in_listener, TRect *out_bound_rect, slim_int *out_pseudo, slim_bool *out_update_now, slim_int in_event_type);
void TPageDepot_HandleObserveState_ReplaceStyle(TPageDepot *self, slim_pix in_outline_pix, slim_pix in_element_pix, TElementStyle *in_style, TRect *in_bound_rect, slim_bool in_update_now);
void TPageDepot_HandleObserveState(TPageDepot *self, TPageEventTarget *in_target, TPageEventListener_ObserveState *in_listener, slim_int in_pseudo, slim_int in_event_type);
void TPageDepot_HandleEvent_ObserveState(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target, slim_pix in_listener_pix, TPageEventListener_ObserveState *in_listener, TPageEvent *in_event);
void TPageDepot_TidyEventListener(TPageDepot *self, slim_pix in_pix, TPageEventListener *in_listener);
void TPageDepot_TidyEventTargetList(TPageDepot *self);
slim_pix TPageDepot_NewEventTarget(TPageDepot *self, slim_pix in_element_pix, slim_pix in_outline_pix, slim_int in_flag);
void TPageDepot_DeleteEventTarget(TPageDepot *self, slim_pix in_event_target_pix);
void TPageDepot_AppendEventListener(TPageDepot *self, slim_pix in_event_target_pix, slim_pix in_listener_pix);
slim_bool TPageDepot_AddAreaInstanceByUsemap(TPageDepot *self, slim_pix in_usemap_target_pix, slim_pix in_named_map_pix);
slim_bool TPageDepot_AddAreaInstanceByNamedMap(TPageDepot *self, slim_pix in_named_map_pix);
void TPageDepot_DeleteUsemapAreaInstance(TPageDepot *self, slim_pix in_event_target_pix);
void TPageDepot_InvalidateUsemapAreaInstance(TPageDepot *self, slim_pix in_event_target_pix);
void TPageDepot_ChainEVT(TPageDepot *self, slim_pix in_prev, slim_pix in_next, slim_pix in_cur, TPageEventTarget *in_evt, slim_bool in_alt);
slim_bool TPageDepot_UnchainEVT(TPageDepot *self, TPageEventTargetList *in_list, slim_pix in_pix, TPageEventTarget *in_evt, slim_bool in_alt);
slim_bool TPageDepot_AppendEVT(TPageDepot *self, TPageEventTargetList *in_list, slim_pix in_pix, TPageEventTarget *in_evt, slim_bool in_head, slim_bool in_alt);
slim_bool TPageDepot_InsertEVTByTabIndex(TPageDepot *self, TPageEventTargetList *in_list, slim_pix in_pix, TPageEventTarget *in_evt);
slim_bool TPageDepot_MergeEVT(TPageDepot *self, TPageEventTargetList *in_dest, TPageEventTargetList *in_src, slim_bool in_alt);
void TPageDepot_SortEventTargetByDisplayedPosition(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail);
void TPageDepot_SortEventTargetByDocTreePosition(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail);
void TPageDepot_SortEventTargetByTabIndex(TPageDepot *self, slim_pix *inout_head, slim_pix *inout_tail);
void TPageDepot_PrepareNeighborEventTarget(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail, slim_pix *out_alt_head, slim_pix *out_alt_tail);
slim_pix TPageDepot_FindLowestTabIndex(TPageDepot *self, slim_bool *out_viewable, TRect *out_r, slim_bool in_only_one);
slim_int TPageDepot_SyncEventTargetRectX(TPageDepot *self, slim_pix in_event_target_pix, TPageEventTarget *in_event_target);
slim_bool TPageDepot_SyncEventTargetRectOne(TPageDepot *self, slim_pix in_event_target_pix);
void TPageDepot_SyncEventTargetRect(TPageDepot *self);
void TPageDepot_MarkEventTargetListAsDirty(TPageDepot *self);
slim_bool TPageDepot_EventTargetBoundRect(TPageDepot *self, TPageEventTarget *in_target, TRect *out_r);
void TPageDepot_AutoSetFocus(TPageDepot *self);
void TPageDepot_FocusedEventTargetOffset(TPageDepot *self, slim_pix in_target_pix, slim_int *out_target_from, slim_int *out_target_to, slim_int *out_img_from, slim_int *out_img_to);
slim_int TPageDepot_GetFocusIndex(TPageDepot *self);
slim_pix TPageDepot_FindEventTargetByIndex(TPageDepot *self, slim_int in_n);
void TPageDepot_SetPendingFocus(TPageDepot *self);
slim_bool TPageDepot_AutoClearFocus(TPageDepot *self);
void TPageDepot_TrackFocusTarget(TPageDepot *self);
void TPageDepot_MoveByEventTarget(TPageDepot *self, slim_pix in_pix, slim_int in_dx, slim_int in_dy);
slim_pix TPageDepot_FindNeighborEventTarget(TPageDepot *self, slim_pix in_pix, slim_int in_dir, slim_int in_dx, slim_int in_dy, slim_bool *out_viewable, TRect *out_r);
slim_pix TPageDepot_FindNeighborEventTargetX(TPageDepot *self, slim_pix in_pix, slim_int in_dir, slim_int in_dx, slim_int in_dy, TRect *in_r, slim_bool *out_viewable, TRect *out_r);
slim_pix TPageDepot_FindEventListenerByType(TPageDepot *self, slim_pix in_event_target_pix, slim_pix in_from_here, slim_int in_type);
slim_pix TPageDepot_FindEventListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_listener_type, slim_int in_event_accept_type);
slim_pix TPageDepot_FindEventListenerEvenIfDisabled(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_listener_type, slim_int in_event_accept_type);
slim_pix TPageDepot_NewSrcAnchorListener(TPageDepot *self, TURLString in_url, TFixedString in_target);
slim_pix TPageDepot_NewOrOverrideSrcAnchorListener(TPageDepot *self, slim_pix in_event_target_pix, TURLString in_url, TFixedString in_target);
slim_bool TPageDepot_SetSrcAnchorListenerTarget(TPageDepot *self, slim_pix in_listener_pix, slim_char *in_s, slim_int in_len);
slim_pix TPageDepot_NewIsMapAnchorListener(TPageDepot *self, slim_pix in_src_anchor_listener);
slim_pix TPageDepot_NewUseMapListener(TPageDepot *self, slim_char *in_name, slim_int in_name_len);
slim_pix TPageDepot_NewOrOverrideUseMapListener(TPageDepot *self, slim_pix in_event_target_pix, slim_char *in_name, slim_int in_name_len);
slim_pix TPageDepot_NewRadioListener(TPageDepot *self, slim_pix in_page_input_pix);
slim_pix TPageDepot_NewCheckboxListener(TPageDepot *self, slim_pix in_page_input_pix);
slim_pix TPageDepot_NewLabelListener(TPageDepot *self, slim_char *in_name, slim_int in_name_len);
slim_pix TPageDepot_ReplaceLabelListener(TPageDepot *self, slim_pix in_event_target_pix, slim_char *in_name, slim_int in_name_len);
slim_pix TPageDepot_NewObserveStateListener(TPageDepot *self, slim_int in_accept_event, slim_pix in_style);
slim_pix TPageDepot_NewOrOverrideObserveStateListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event, slim_pix in_style_pix);
void TPageDepot_OverrideScriptListener(TPageDepot *self, slim_pix in_pix, slim_opaque in_function);
slim_pix TPageDepot_ReplaceScriptListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event, slim_opaque in_function, slim_char *in_value, slim_int in_value_len);
slim_pix TPageDepot_ReplaceScriptListenerX(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event, slim_opaque in_function, slim_bool in_is_func, slim_char *in_value, slim_int in_value_len);
slim_pix TPageDepot_NewDOMListener(TPageDepot *self, slim_int in_accept_event, slim_char *in_event_name_s, slim_int in_event_name_len, slim_opaque in_function, slim_int in_flag);
slim_pix TPageDepot_FindDOMListener(TPageDepot *self, slim_pix in_event_target_pix, slim_int in_accept_event, slim_char *in_event_name_s, slim_int in_event_name_len, slim_opaque in_function, slim_int in_flag);
slim_pix TPageDepot_NewCallBackListener(TPageDepot *self, slim_int in_accept_event, slim_int in_flag, slim_event_listener_handleproc in_handleproc, slim_event_listener_tidyproc in_tidyproc, slim_int in_objsize );
slim_pix TPageDepot_NewMarqueeListener(TPageDepot *self, slim_pix in_page_marquee_pix);
void TPageDepot_HandleEvent(TPageDepot *self, slim_pix in_target_pix, TPageEventTarget *in_target, slim_pix in_listener_pix, TPageEventListener *in_listener, slim_pix in_event_pix, TPageEvent *in_event);
slim_int TPageDepot_EventProgress(TPageDepot *self, slim_pix in_event_pix, TPageEvent *in_event, slim_int *out_sleep);
void TPageDepot_InitPageEventState(TPageDepot *self, TPageEvent *inout_event);
slim_bool TPageDepot_RegisterEventX(TPageDepot *self, TPageEvent *in_event, slim_pix in_before_this, slim_bool in_forcing);
slim_bool TPageDepot_RegisterAWSEvent(TPageDepot *self, TAWSEvent *in_awsevent, TPageEvent *in_pageevent);
slim_bool TPageDepot_RegisterEventWait(TPageDepot *self, TPageEvent *in_event, TPageEventWait in_event_wait);
void TPageDepot_CancelEventWait(TPageDepot *self, TPageEventWait in_event_wait);
void TPageDepot_DeleteEvent(TPageDepot *self, slim_pix in_event_pix);
void TPageDepot_TidyEvent(TPageDepot *self, slim_pix in_event_pix);
void TPageDepot_TidyEventList(TPageDepot *self);
void TPageDepot_DeleteEventByPageInput(TPageDepot *self, slim_pix in_pageinput_pix);
void TPageDepot_DeleteEventByElement(TPageDepot *self, slim_pix in_element_pix);
void TPageDepot_AbortEventByElement(TPageDepot *self, slim_pix in_element_pix);
slim_bool TPageDepot_CheckDocumentOnload(TPageDepot *self);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
slim_bool TPageDepot_FireHistoryEvent(TPageDepot *self, slim_int in_type);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
void TPageDepot_AbortOnload(TPageDepot *self, TBrowserPane *in_pane);
slim_int TPageDepot_LoadEventDefaultAction(TPageDepot *self, TPageEvent *in_event, slim_int *out_sleep);
void TPageDepot_DeleteNamedMapByElement(TPageDepot *self, slim_pix in_element_pix);
void TPageDepot_TidyNamedMapList(TPageDepot *self);
slim_pix TPageDepot_FindNamedMapByElement(TPageDepot *self, slim_pix in_element_pix);
slim_pix TPageDepot_FindEachNamedMapSS(TPageDepot *self, slim_char *in_s, slim_int in_len, slim_pix in_continue_pix);
slim_pix TPageDepot_FindEachNamedMapFS(TPageDepot *self, TFixedString in_fs, slim_pix in_continue_pix);
slim_pix TPageDepot_NewMapArea(TPageDepot *self, slim_pix in_map, slim_pix in_editor_element_pix, slim_char *in_shape, slim_int in_shape_len, slim_char *in_coords, slim_int in_coords_len, slim_bool in_href, slim_bool in_nohref);
slim_pix TPageDepot_FindMapArea(TPageDepot *self, slim_pix in_map_pix, slim_int in_x, slim_int in_y, slim_pix in_etarget_pix);
void TpageDepot_DeleteMapAreaByElement(TPageDepot *self, slim_pix in_element_pix);
void TPageDepot_DeleteMapAreaList(TPageDepot *self, slim_pix in_root_pix);
slim_pix TPageDepot_NewNamedMap(TPageDepot *self, slim_char *in_name, slim_int in_name_len, slim_pix in_element_pix);
slim_pix TPageDepot_NewOrOverrideNamedMap(TPageDepot *self, slim_char *in_name, slim_int in_name_len, slim_pix in_element_pix);
slim_bool TPageDepot_FireOnScroll(TPageDepot *self, TBrowserPane *in_pane);
void TPageEvent_Tidy(TBrowserPane *in_pane, TPageEvent *self);

/* slim_depot_form.c */

void TPageInputInfo_Initialize(TPageInputInfo *self, slim_pix in_outline_pix, slim_int in_charset);
void TPageOutputInfo_Initialize(TPageOutputInfo *self, slim_pix in_outline_pix, slim_int in_charset);
slim_pix TPageDepot_NewPageForm(TPageDepot *self, TPageForm *in_form);
slim_bool TPageDepot_SetFormName(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetFormTarget(TPageDepot *self, slim_pix in_form_pix, slim_char *in_s, slim_int in_len);
slim_bool TPageDepot_SetFormAction(TPageDepot *self, slim_pix in_form_pix, slim_char *in_s, slim_int in_len);
void TPageDepot_SetFormMethod(TPageDepot *self, slim_pix in_form_pix, slim_int in_method);
void TPageDepot_SetFormPostEncoding(TPageDepot *self, slim_pix in_form_pix, slim_int in_encoding);
void TPageDepot_SetFormAcceptCharset(TPageDepot *self, slim_pix in_form_pix, slim_int in_accept_charset);
slim_int TPageDepot_MakePageFormActionURL(TPageDepot *self, slim_pix in_pix, TURLString *out_url, slim_int *out_charset);
TString TPageDepot_MakeButtonText(TPageDepot *self, slim_int in_type, slim_int in_chset);
slim_bool TPageDepot_CheckHTMLInputTypeForDataList(TPageDepot *self, slim_int in_input_type);
void TPageDepot_InitAWSControlInfo(TPageDepot *self, slim_pix in_pix, TPageInputInfo *in_info, TAWSControlInfo *out_aws_info);
void TPageDepot_InitAWSNextSelectItemInfo(TPageDepot *self, slim_pix in_next_page_input_pix, slim_pix in_holder_pix, slim_pix in_select_pix, TAWSNextSelectItemInfo *out_next_info);
slim_pix TPageDepot_NewPageInput(TPageDepot *self, TPageInputInfo *in_info);
slim_pix TPageDepot_NewPageOutput(TPageDepot *self, TPageOutputInfo *in_info);
slim_bool TPageDepot_SetInputName(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetOutputName(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetInputPattern(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetInputMin(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetInputMax(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetInputPlaceholder(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_bool TPageDepot_SetInputSize(TPageDepot *self, slim_pix in_pix, slim_int in_size);
slim_bool TPageDepot_SetInputColsRows(TPageDepot *self, slim_pix in_pix, slim_bool in_which, slim_int in_value);
void TPageDepot_UpdatePageInput(TPageDepot *self, slim_pix in_page_input_pix, TPageInputInfo *in_info);
void TPageDepot_UpdatePageOutput(TPageDepot *self, slim_pix in_page_output_pix, TPageOutputInfo *in_info);
void TPageDepot_NewControl(TPageDepot *self, slim_pix in_page_input_pix, TPageInputInfo *in_info);
slim_bool TPageDepot_CalcInputNaturalSize(TPageDepot *self, slim_pix in_pix, TAWSControlInfo *in_info);
slim_bool TPageDepot_CheckInputNaturalSize(TPageDepot *self, slim_pix in_page_input_pix);
void TPageDepot_NotifyInputSizeFixed(TPageDepot *self, slim_pix in_page_input_pix);
void TPageDepot_ChainPageInput(TPageDepot *self, slim_pix in_page_input_pix, TPageInputInfo *in_info, slim_bool in_recall);
void TPageDepot_ChainPageOutput(TPageDepot *self, slim_pix in_page_output_pix, TPageOutputInfo *in_info);
slim_pix TPageDepot_NextPageFormControlPix(TPageDepot *self, slim_pix in_page_form_control_pix, slim_pix in_parent_page_form_control_pix);
void TPageDepot_UnchainPageInput(TPageDepot *self, slim_pix in_page_input_pix);
void TPageDepot_UnchainPageOutput(TPageDepot *self, slim_pix in_page_output_pix);
slim_pix TPageDepot_NewPageOptGroup(TPageDepot *self, TPageInputInfo *in_info);
slim_pix TPageDepot_NewPageOption(TPageDepot *self, TPageInputInfo *in_info);
void TPageDepot_DeleteOption(TPageDepot *self, slim_pix in_optpix, slim_pix *out_pix);
void TPageDepot_HidePageInput(TPageDepot *self, slim_pix in_page_input);
void TPageDepot_HidePageForms(TPageDepot *self);
slim_int TPageDepot_CheckInputValidity(TPageDepot *self, slim_pix in_input_pix);
TPostData TPageDepot_MakeQueryData(TPageDepot *self, slim_pix in_page_form, slim_pix in_fired_input, slim_int in_encoding, slim_bool in_with_xy, slim_int in_x, slim_int in_y);
slim_bool TPageDepot_SubmitFormContentRequestWithXY(TPageDepot *self, TContentRequest *in_req, slim_pix in_page_form, slim_pix in_fired_input, slim_bool in_with_xy, slim_int in_x, slim_int in_y, slim_bool in_by_script);
void TPageDepot_SubmitFormWithXY(TPageDepot *self, slim_pix in_page_form, slim_pix in_fired_input, slim_bool in_with_xy, slim_int in_x, slim_int in_y, slim_bool in_by_script, TInvokerInfo *in_invoker_info);
void TPageDepot_ResetForm(TPageDepot *self, slim_pix in_page_form);
void TPageDepot_RememberInputValue(TPageDepot *self, slim_pix in_input_pix);
slim_bool TPageDepot_CheckChangeInputValue(TPageDepot *self, slim_pix in_input_pix);
slim_bool TPageDepot_ResetInputValue(TPageDepot *self, slim_pix in_page_input);
slim_int TPageDepot_SetInputNativeValue(TPageDepot *self, slim_pix in_page_input_pix, slim_char *in_str, slim_int in_len, slim_int in_flag);
slim_int TPageDepot_GetInputNativeValue(TPageDepot *self, slim_pix in_page_input_pix, slim_int in_flag, TString *out_str);
slim_int TPageDepot_SetInputChecked(TPageDepot *self, slim_pix in_page_input_pix, slim_bool in_checked, slim_int in_flag);
slim_int TPageDepot_GetInputChecked(TPageDepot *self, slim_pix in_page_input_pix, slim_bool *out_checked, slim_int in_flag);
slim_int TPageDepot_SetOptionSelected(TPageDepot *self, slim_pix in_page_input_pix, slim_bool in_selected, slim_int in_flag);
slim_int TPageDepot_GetOptionSelected(TPageDepot *self, slim_pix in_page_input_pix, slim_bool *out_selected, slim_int in_flag);
slim_bool TPageDepot_SetInputValueX(TPageDepot *self, slim_pix in_page_input, TPageInputValue *in_value, slim_int in_flag);
slim_bool TPageDepot_GetInputValueX(TPageDepot *self, slim_pix in_page_input, TPageInputValue *out_value, slim_bool in_default);
void TPageInputValue_Tidy(TPageInputValue *self, slim_bool in_new);
void TPageDepot_SetRadioChecked(TPageDepot *self, slim_pix in_page_input_pix);
void TPageDepot_SetCheckboxChecked(TPageDepot *self, slim_pix in_page_input_pix);
slim_bool TPageDepot_SetInputStyle(TPageDepot *self, slim_pix in_page_input_pix, TPageInputValue *in_value);
slim_bool TPageDepot_GetInputStyle(TPageDepot *self, slim_pix in_page_input_pix, TPageInputValue *out_value);
slim_pix TPageDepot_NthOptionX(TPageDepot *self, slim_pix in_selpix, slim_pix in_optpix, slim_int in_nth);
slim_int TPageDepot_OptionIndex(TPageDepot *self, slim_pix in_page_input_pix);
slim_pix TPageDepot_FindOptGroupPix(TPageDepot *self, slim_pix in_select_pix, slim_opaque in_awsoptgroup);
void TPageDepot_UpdateOptionText(TPageDepot *self, slim_pix in_page_input_pix, TString in_str);
void TPageDepot_SetInputStep(TPageDepot *self, slim_pix in_pix, slim_char *in_str, slim_int in_len);
slim_int TPageDepot_SetOutputDefaultValue(TPageDepot *self, slim_pix in_page_output_pix, slim_char *in_str, slim_int in_len, slim_int in_flag);
slim_int TPageDepot_GetOutputDefaultValue(TPageDepot *self, slim_pix in_page_output_pix, slim_int in_flag, TString *out_str);






slim_pix TPageDepot_NewPageProg(TPageDepot *self);
void TPageDepot_NewProg(TPageDepot *self, slim_pix in_page_prog_pix);
void TPageDepot_HidePageProg(TPageDepot *self, slim_pix in_page_prog_pix);
slim_bool TPageDepot_SetProgBGColor(TPageDepot *self, slim_pix in_page_prog_pix, TColor in_color);
slim_bool TPageDepot_SetProgValue(TPageDepot *self, slim_pix in_page_prog_pix, slim_double in_value);
slim_bool TPageDepot_SetProgMax(TPageDepot *self, slim_pix in_page_prog_pix, slim_double in_max);
slim_bool TPageDepot_SetProgValueMax(TPageDepot *self, slim_pix in_page_prog_pix, slim_double in_value, slim_double in_max);
void TPageDepot_TidyPageProgList(TPageDepot *self);

/* slim_depot_image.c */

slim_pix TPageDepot_PageImageBoxPix(TPageDepot *self, slim_pix in_page_image_pix);
slim_bool TPageDepot_CheckImageSizeFixed(TPageDepot *self, slim_pix in_incl_pix, TPageInclusion_Image *in_incl);
slim_bool TPageDepot_InitImageInclList(TPageDepot *self);
void TPageDepot_TidyDummyImageIncl(TPageDepot *self, slim_int in_method);
slim_bool TPageDepot_TidyImageInclusionX(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_inclusion, slim_bool in_reload, slim_int in_method);
slim_int TPageDepot_ImagePrepare(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl);
slim_int TPageDepot_ImageDecodeProgress(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl, slim_bool *inout_again);
slim_int TPageDepot_ImageDisplayProgress(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl);
slim_bool TPageDepot_LoadImage(TPageDepot *self, slim_pix in_page_image_pix, slim_bool in_share);
slim_bool TPageDepot_ResetImageInclusion(TPageDepot *self, slim_pix in_image_incl_pix);
#ifdef MEMORY_CRISIS_STB_PATCH_Bug939
slim_int TPageDepot_ImageInViewPort(TPageDepot *self);
#endif
slim_bool TPageDepot_IsImgInclDisplayed(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_imgincl, TRect *in_rect);
void TPageDepot_LoadInsideImage(TPageDepot *self, slim_pix in_pix, TRect *in_rect);
void TPageDepot_LoadAllImageInsideRegion(TPageDepot *self, TRect *in_rect);
slim_bool TPageDepot_DeleteOutsidePixmap(TPageDepot *self, slim_pix in_pix, TRect *in_rect, slim_bool in_only_anime);
slim_bool TPageDepot_DelAllPixmapOutsideRegionX(TPageDepot *self, TRect *in_rect, slim_bool in_only_anime);
void TPageDepot_NotifyImageUpdate(TPageDepot *self, slim_pix in_pix, slim_pix in_page_image_pix, slim_int in_flag);
slim_bool TPageDepot_InitImageInclusion(TPageDepot *self, slim_pix in_pix, slim_int in_flag, slim_int in_state);
slim_pix TPageDepot_MakeImageInclusion(TPageDepot *self, TURLString in_url, TContent in_cont, slim_int in_flag);
slim_int TPageDepot_ReloadImage(TPageDepot *self, slim_pix in_incl_pix);
slim_int TPageDepot_RequestImageUS(TPageDepot *self, TURLString in_url, slim_int in_charset, slim_int in_flag, slim_pix *out_pix);
#ifdef SLIM_CONFIG_USE_WEBGL
slim_pix TPageDepot_RequestImageX(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_int in_flag,slim_bool * out_dirty);
#else
slim_pix TPageDepot_RequestImageX(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_int in_flag);
#endif
slim_pix TPageDepot_NewPageImageX(TPageDepot *self, TPageImageInfo *in_info, slim_int in_flag);
slim_pix TPageDepot_NewPageImageWithInclusion(TPageDepot *self, slim_pix in_incl_pix, slim_pix in_image_element_pix, slim_pix in_outline_pix, slim_bool in_is_input);
void TPageDepot_DeletePageImage(TPageDepot *self, slim_pix in_page_image_pix);
slim_bool TPageDepot_SetImageAltText(TPageDepot *self, slim_pix in_page_image_pix, TString in_alt_text);
slim_bool TPageDepot_SetImageAltTextSS(TPageDepot *self, slim_pix in_page_image_pix, slim_char *in_value, slim_int in_value_len);
slim_int TPageDepot_NewPageBackgroundImage(TPageDepot *self, TURLString in_url, slim_pix in_element_pix, slim_int in_attachment, slim_pix *out_pix);
void TPageDepot_DeletePageBackgroundImage(TPageDepot *self, slim_pix in_page_image_pix);
slim_pix TPageDepot_NewPageListItemImage(TPageDepot *self, TURLString in_url);
slim_int TPageDepot_ImageSizeX(TPageDepot *self, slim_pix in_page_image_pix, slim_pix in_image_incl_pix, slim_int *out_width, slim_int *out_height, slim_bool in_alt_rect);
slim_bool TPageDepot_ImageInclusionSizeReady(TPageDepot *self, slim_pix in_image_incl_pix);
slim_bool TPageDepot_ImageSizeReady(TPageDepot *self, slim_pix in_page_image_pix);
void TPageDepot_DrawImage(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y);
slim_int TPageDepot_DrawItemImage(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y);
void TPageDepot_DrawBackgroundImage(TPageDepot *self, TAWSDrawContext in_awsdc, TRect *in_r, TRect *in_base_r, TEditorStyle_BGImageBlock *in_style);
void TPageDepot_PermitImageDisplay(TPageDepot *self, slim_pix in_page_image_pix);
void TPageDepot_AutoLoadImage(TPageDepot *self, slim_pix in_page_image_pix);
void TPageDepot_StartImageDecode(TPageDepot *self, slim_pix in_page_image_pix);
slim_int TPageDepot_StartAllImageDecode(TPageDepot *self);
slim_bool TPageDepot_IsValidImage(TPageDepot *self, slim_pix in_incl_pix);
void TPageDepot_MaintainImageInclusion(TPageDepot *self);
void TPageDepot_SwapImage(TPageDepot *self, slim_pix in_outline_pix, slim_char *in_url, slim_int in_url_len, slim_bool in_is_input, slim_pix *inout_page_image_pix);
void TPageDepot_FirePostedImageEvent(TPageDepot *self);
void TPageDepot_MaxImageWidthHeight(TPageDepot *self, slim_int *out_width, slim_int *out_height);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
slim_int TPageDepot_DeleteSwappedImages(TPageDepot *self,  slim_int in_time, slim_bool in_check_need);
slim_int TPageDepot_DeleteInvisibleImages(TPageDepot *self, slim_int in_time, slim_bool in_check_need);
slim_int TPageDepot_DelAllPixmapOutsideRegionCrisis(TPageDepot *self, TRect *in_rect, slim_bool in_check_need);
void TPageDepot_ListAllImageInclusion(TPageDepot *self, slim_int in_disp_content);
/* slim_int TPageDepot_MaintainImageContent(TPageDepot *self); obsolete, replaced by: */
slim_int TPageDepot_DeleteUswImageContent(TPageDepot *self, slim_bool in_check_need);
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
slim_int TPageDepot_DeleteAllImageContent(TPageDepot *self, TRect *in_rect, slim_bool in_check_need);
slim_int TPageDepot_DeleteInvisibleImageContent(TPageDepot *self, slim_bool in_check_need);
void TPageDepot_RestartImageInclusion(TPageDepot *self);
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
#endif /* STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP */

/* slim_depot_js.c */

#ifdef SLIM_CONFIG_DOM
slim_bool JSBind_Initialize(TPageDepotScriptEngineClass* in_class, TNSPlugin *in_plugin);
slim_bool JSBind_SetNavigatorAttr(TPageDepotScriptEngineClass* in_class, slim_int in_attr, slim_opaque in_value);
void JSBind_NotifyFinalize(TPageDepotScriptEngineClass* in_class);
void JSBind_Finalize(TPageDepotScriptEngineClass* in_class);
void JSBind_NotifyDeletePane(TPageDepotScriptEngineClass* in_class, TBrowserPane *in_pane, slim_bool in_delete);
void JSBind_QueryDeleteNode(TPageDepotScriptEngineClass *in_class, TNetDoc *in_netdoc, slim_pix in_pix, slim_bool *out_can_delete);
void JSBind_NotifyMutation(TPageDepotScriptEngineClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_node_pix, slim_pix in_node2_pix, slim_pix in_node3_pix);
slim_int JSBind_PreProgress(TPageDepotScriptEngineClass *in_class);
slim_int JSBind_PostProgress(TPageDepotScriptEngineClass *in_class);
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
slim_bool JSBind_RecoverMemoryCrisis(slim_opaque in_arg, slim_int in_size);
#endif
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_USE_GEOLOCATION
slim_int JSBind_NotifyGeolocationPosition(TPageDepotScriptEngineClass *in_class, TGeolocationAsyncInfo in_async_info, TBrowserPane *in_pane, slim_int in_result_type, slim_opaque in_result_data);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#endif /* SLIM_CONFIG_LOOM */
slim_bool JSBind_NewContext(TPageDepotScriptEngine *self, TPageOutline *in_page, TContentParserStore *in_parser, TBrowserPane *in_pane);
slim_opaque JSBind_StartThread(TPageDepotScriptEngine *self, slim_char *in_script, slim_int in_len, TPageScriptInfo *in_info);
slim_int JSBind_ParseUserScript(TPageDepotScriptEngine *self, slim_char *in_script, slim_int in_len, TPageScriptInfo *in_info, slim_opaque *out_thread);
slim_int JSBind_Progress(TPageDepotScriptEngine *self, slim_bool in_pagemake);
slim_int JSBind_ThreadProgress(TPageDepotScriptEngine *self, slim_opaque in_thread);
void JSBind_StopThread(TPageDepotScriptEngine *self, slim_opaque in_thread);
void JSBind_DeleteContext(TPageDepotScriptEngine *self);
slim_opaque JSBind_NewEventObj(TPageDepotScriptEngine *self, TPageEvent *in_event);
void JSBind_DeleteEventObj(TPageDepotScriptEngine *self, slim_opaque in_event_obj);
slim_opaque JSBind_StartEventThread(TPageDepotScriptEngine *self, slim_char *in_str, slim_int in_len, TPageScriptInfo *in_info, slim_opaque in_function, TPageThread_Event *in_page_thread);
void JSBind_StopEventThread(TPageDepotScriptEngine *self, slim_opaque in_thread, TPageEvent *inout_event);
slim_bool JSBind_IsThreadRunning(TPageDepotScriptEngine *self, slim_opaque in_thread);
void JSBind_DeleteFuncObj(TPageDepotScriptEngine *self, slim_opaque in_func_obj);
void JSBind_Abort(TPageDepotScriptEngine *self);
void PageDepotScriptEngine_SetJavaScriptEngine(TPageDepotScriptEngineClass *self, TBrowser *in_browser);
#endif /* SLIM_CONFIG_DOM */

/* slim_depot_script.c */

slim_bool TPageDepot_NewPageThread_Event(TPageDepot *self, TPageEventTarget *in_target, slim_pix in_listener_pix, TPageEventListener *in_listener, slim_pix in_event_pix, TPageEvent *in_event);
void TPageDepot_AbortPageThreadPix(TPageDepot *self, slim_pix in_page_thread_pix);
void TPageDepot_TidyThread(TPageDepot *self, slim_pix in_page_thread_pix, TPageThread *in_page_thread);
TString TPageDepot_MakeScriptSource_Scheme(TPageDepot *self, slim_char *in_s, slim_int in_len);
void TPageScriptInfo_Initialize(TPageScriptInfo *self, slim_int in_line);
slim_int TPageDepot_NewPageThread_Scheme(TPageDepot *self, TURLString in_url, slim_int in_request_flag, TInvokerInfo *in_invoker_info);
slim_int TPageDepot_PageThreadProgress(TPageDepot *self, slim_pix in_page_thread_pix, TPageThread *in_page_thread, TPageEvent *in_event, slim_int *out_sleep);
slim_int TPageDepot_NewPageThread_Timer(TPageDepot *self, TPageDepotScriptEngine *in_engine, slim_opaque in_thread, slim_opaque in_userdata, PageDepot_NotifyTimerDoneProc in_notify_timer_done_proc, TInvokerInfo *in_invoker_info, slim_pix *out_page_thread_pix);
slim_int TPageDepot_PageTimerThreadProgress(TPageDepot *self, slim_pix in_page_thread_pix, slim_int *out_sleep);
slim_int TPageDepot_NewPageThread_Element(TPageDepot *self, slim_int in_flag, slim_pix in_page_script_pix, slim_pix in_before_this, slim_pix *out_page_thread_pix);
slim_int TPageDepot_PageElementThreadProgress(TPageDepot *self, slim_pix in_page_thread_pix, slim_int *out_sleep);
slim_bool TPageDepot_PageElementThreadCheckDone(TPageDepot *self, slim_pix in_page_thread_pix);
void TPageDepot_DeletePageElementThread(TPageDepot *self, slim_pix in_page_thread_pix);
#ifdef SLIM_CONFIG_LOOM_DEBUG
slim_int TPageDepot_ParseScript(TPageDepot *self, slim_pix in_script_pix,slim_char *in_script, slim_int in_script_len, slim_int in_line, slim_int in_charset, slim_int in_type, slim_char *in_laguage, slim_int in_language_len, TURLString in_url, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);
#else
slim_int TPageDepot_ParseScript(TPageDepot *self, slim_char *in_script, slim_int in_script_len, slim_int in_line, slim_int in_charset, slim_int in_type, slim_char *in_laguage, slim_int in_language_len, TURLString in_url, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);
#endif
slim_int TPageDepot_ParseUserScript(TPageDepot *self, slim_char *in_script, slim_int in_script_len, slim_int in_line, slim_int in_charset, slim_int in_type, slim_char *in_laguage, slim_int in_language_len, TURLString in_url, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);
slim_pix TPageDepot_NewPageScript(TPageDepot *self, slim_pix in_outline_pix);
void TPageDepot_SetPageScriptLineNumber(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_line_number);
void TPageDepot_SetPageScriptCharset(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_charset);
void TPageDepot_SetPageScriptContent(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_page_script_flag, slim_pix in_inclusion_pix);
void TPageDepot_StartDeferedScript(TPageDepot *self);
void TPageDepot_TidyScriptList(TPageDepot *self);
void TPageDepot_AddRefPageScript(TPageDepot *self, slim_pix in_page_script_pix);
void TPageDepot_DeletePageScript(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_flag);
slim_bool TPageDepot_IsEventThreadRunning(TPageDepot *self, slim_opaque in_thread, slim_int *out_event_type, slim_pix *out_page_thread_pix);
slim_bool TPageDepot_DetectRecursiveScript(TPageDepot *self, slim_opaque in_thread);
void TPageDepot_AbortScriptList(TPageDepot *self);
slim_int TPageDepot_QueryStartScript(TPageDepot *self);
slim_int TPageDepot_CheckStartScript(TPageDepot *self);
slim_int TPageDepot_NotifyStartDocument(TPageDepot *self);
slim_int TPageDepot_NewPageThread_UserScript(TPageDepot *self, slim_opaque in_userdata, TPageThread_UserScript_NewThreadProc in_new_thread_proc, TInvokerInfo *in_invoker_info, slim_pix in_after_this, slim_pix *out_page_thread_pix);
void TPageDepot_ScriptInclusionRef(TPageDepot *self, slim_pix in_scipt_incl_pix);
void TPageDepot_ScriptInclusionUnref(TPageDepot *self, slim_pix in_scipt_incl_pix);

#ifdef SLIM_CONFIG_LOOM_DEBUG
SLIM_API void TPageDepot_SetAddScriptFileProc(
											  TPageDepotClass* in_class,TPageDepot_AddScriptProc in_proc, slim_handle in_arg);
SLIM_API void TPageDepot_SetAppendScriptSourceProc(
												   TPageDepotClass* in_class,TPageDepot_AppendScriptSourceProc in_proc, slim_handle in_arg);
SLIM_API void TPageDepot_SetOnTidyScriptsListProc(
												  TPageDepotClass* in_class,TPageDepot_OnTidyScriptsProc in_proc, slim_handle in_arg);

#endif

/* slim_depot_util.c */

slim_bool slim_depot_parse_string_html5_floatingpointnumber(slim_char *in_str, slim_int in_len, slim_double *out_value);
slim_int slim_depot_parse_string_html5_step(slim_char *in_str, slim_int in_len, slim_double *out_value);

/* slim_page_depot.c */

void PageDepot_ConvertToDOMKeyEvent_Default(TBrowserPane *in_pane, TPageEvent *in_event, slim_int *out_dom_key_code, slim_int *out_dom_char_code, slim_int *out_modifiers);
slim_pix TPageDepot_ForeachInclusion(TPageDepot *self, slim_pix in_start, TPageInclForeachArg *in_arg);
slim_pix TPageDepot_InclusionList_Foreach(TPageDepot *self, slim_pix in_start, PageInclusionList_ForeachProc in_proc, slim_opaque in_arg);
slim_pix TPageDepot_FindInclusionX(TPageDepot *self, slim_int in_type, TURLString in_url, slim_bool in_allow_reuse);
slim_int TPageDepot_RestartInclusion(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_inclusion, slim_int in_flag);
slim_int TPageDepot_GetInclusionType(TPageDepot *self, slim_pix in_pix);
slim_bool TPageDepot_ChangeInclusionTypeX(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_incl, slim_int in_type);
slim_int TPageDepot_NewInclusion(TPageDepot *self, slim_int in_type, TURLString in_req_url, TContent in_cont, slim_int in_incl_flag, slim_pix *out_pix);
slim_int TPageDepot_RequestInclusionContent(TPageDepot *self, TContentRequest *in_req, slim_int in_incl_type, slim_int in_mimetype, slim_pix in_incl_pix);
slim_int TPageDepot_RequestInclusion(TPageDepot *self, TContentRequest *in_req, slim_int in_incl_type, slim_int in_mimetype, slim_int in_share_mode, slim_pix *out_pix);
slim_bool TPageDepot_ShareInclusionContent(TPageDepot *self, slim_pix in_pix);
slim_bool TPageDepot_InclusionCheckDone(TPageDepot *self, slim_pix in_pix);
slim_bool TPageDepot_InclusionCheckDoneOrTypeAvail(TPageDepot *self, slim_pix in_pix, slim_int *out_mimetype, slim_bool *out_available);
slim_bool PageDepot_GetImageAltText_Default(TPageDepot *self, slim_pix in_page_image_pix, TPageImage *in_page_image, TString *out_alt_text, slim_int *out_charset);
void PageDepot_Initialize(TPageDepotClass *in_class, TI18NConverterClass *in_conv_class, TCSSParsePropertyProc in_proc);
void PageDepot_EnableImageDefaultAlt(TPageDepotClass *in_class, slim_bool in_enable);
void PageDepot_NotifyFinalize(TPageDepotClass *in_class);
void PageDepot_Finalize(TPageDepotClass *in_class);
slim_int PageDepot_PreProgress(TPageDepotClass *in_class);
slim_int PageDepot_PostProgress(TPageDepotClass *in_class);
slim_bool PageDepot_RegisterDecoder(TPageDepotClass *in_class, slim_int in_content_type, TImageDecoderClass *in_decoder_class);
TPageImageDecoder * PageDepot_FindImageDecoder(TPageDepotClass *in_class, slim_int in_content_type);
void PageDepot_AllowMixedSecureType(TPageDepotClass *in_class, slim_bool in_allow);
void PageDepot_SetCSSDefaultConvertValue(TPageDepotClass *in_class, TCSSParserConvertValue *in_value);
void PageDepot_SetDefaultAltText(TPageDepotClass *in_class, slim_char *in_cstr, slim_int in_charset);
void TPageDepot_Initialize(TPageDepot *self, TPageDepotClass *in_class, TBrowserPane *in_pane);
void TPageDepot_Finalize(TPageDepot *self);
slim_bool TPageDepot_Start(TPageDepot *self, slim_int in_method);
slim_int TPageDepot_Progress(TPageDepot *self, slim_bool in_safe);
slim_bool TPageDepot_CheckAllInclusionsFixed(TPageDepot *self);
void TPageDepot_TidyFontList(TPageDepot *self);
void TPageDepot_TidyInclusionContent(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_incl);
void TPageDepot_TidyInclusion(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_incl);
void TPageDepot_TidyInclusionPix(TPageDepot *self, slim_pix in_pix);
void TPageDepot_TidyPageInput(TPageDepot *self, slim_pix in_page_input_pix);
void TPageDepot_TidyPageFormControls(TPageDepot *self, slim_pix in_page_form);
void TPageDepot_TidyPageOutput(TPageDepot *self, slim_pix in_page_output_pix);
void TPageDepot_TidyPageOutputs(TPageDepot *self, slim_pix in_page_form_pix);
void TPageDepot_TidyPageFrame(TPageDepot *self, slim_pix in_page_frame_pix);
void TPageDepot_Tidy(TPageDepot *self, slim_int in_method);
void TPageDepot_AbortInclusion(TPageDepot *self, slim_int in_flag);
void TPageDepot_Abort(TPageDepot *self, slim_int in_flag);
void TPageDepot_AbandonInclusionList(TPageDepot *self);
TFixedString TPageDepot_NewFixedString(TPageDepot *self, slim_char *in_s, slim_int in_len);
slim_int TPageDepot_NewURLString(TPageDepot *self, TURLString in_base, slim_char *in_s, slim_int in_len, TURLString *out_url);
slim_int TPageDepot_GetCharsWidth(TPageDepot *self, TPageFont *in_page_font, slim_char *in_s, slim_int in_len, slim_int in_charset, TI18NCharLenInfo *in_chlen_info);
slim_pix TPageDepot_FindFont(TPageDepot *self, TFixedString in_font_family, TFontStyle *in_font_style, slim_decimal_fixed_point in_fp_font_size, slim_int in_charset);
slim_int TFontDatabase_GetFontSizeName(TFontDatabase *self, TBrowserPane *in_pane, slim_int in_size);
slim_int TFontDatabase_GetActualFontSize(TFontDatabase *self, TBrowserPane *in_pane, slim_int in_size);
TFontDatabaseFont * TFontDatabase_FindFont(TFontDatabase *self, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_actual_size, slim_int in_charset);
slim_bool TPageDepot_CSSLookUp(TPageDepot *self, TPageOutline *in_outline, slim_pix in_outline_pix, slim_pix in_attr_pix, slim_pix *out_css_pix);
slim_bool TPageDepot_BeginCSSLookUpCookie(TPageDepot *self, slim_pix in_css_pix, slim_int in_pseudo, TCSSLookUpCookie *out_cookie);
void TPageDepot_EndCSSLookUpCookie(TPageDepot *self, TCSSLookUpCookie *out_cookie);
slim_pix TPageDepot_NewPageFrameSet(TPageDepot *self, slim_pix in_outline_pix);
slim_pix TPageDepot_NewPageFrame(TPageDepot *self, slim_pix in_outline_pix);
void TPageDepot_ChainPageFrame(TPageDepot *self, slim_pix in_parent_frameset_pix, slim_pix in_next_frame_pix, slim_pix in_page_frame_pix);
slim_bool TPageDepot_NewIFrame(TPageDepot *self, slim_pix in_page_frame_pix, slim_int in_width, slim_int in_height, TBrowserPane **out_pane);
slim_bool TPageDepot_CreateIFrame(TPageDepot *self, slim_pix in_page_frame_pix, TElementStyle *in_style);
void TPageDepot_UnchainIFrame(TPageDepot *self, slim_pix in_page_frame_pix);
void TPageDepot_DeleteIFrame(TPageDepot *self, slim_pix in_page_frame_pix);
void TPageDepot_HidePageFrame(TPageDepot *self, slim_pix in_pix);
void TPageDepot_HidePageFrames(TPageDepot *self);
void TPageDepot_HideAllPageFrames(TPageDepot *self);
slim_pix TPageDepot_FindPageFrameByElement(TPageDepot *self, slim_pix in_element_pix);
slim_bool TPageDepot_PageFrameCheckAllDone(TPageDepot *self);
slim_bool TPageDepot_RequestReformatFrames(TPageDepot *self, slim_bool in_width_is_resized);
void TPageDepot_NotifyFrameSizeChanged(TPageDepot *self, slim_pix in_page_frame_pix, slim_int in_width, slim_int in_height);
slim_pix TPageDepot_NewPageEmbed(TPageDepot *self, slim_pix in_outline_pix);
void TPageDepot_DeletePageEmbed(TPageDepot *self, slim_pix in_page_embed_pix);
void TPageDepot_HideChildren(TPageDepot *self);
void TPageDepot_StartClientPullTimer(TPageDepot *self);
void TPageDepot_ClientPull(TPageDepot *self);
slim_int TPageDepot_RequestExternalTextContent(TPageDepot *self, TURLString in_url, slim_int in_mime_type, slim_pix *out_incl_pix);
slim_int TPageDepot_RequestIncludeScript(TPageDepot *self, TURLString in_url, slim_pix *out_pix);
slim_bool TPageDepot_CanAcceptCSSMediaTypes(TPageDepot *self, slim_int in_media_types);
slim_bool TPageDepot_ReadHTMLStyleAttribute(TPageDepot *self, slim_pix in_pix, slim_bool *out_css, slim_int *out_media_types, TFixedString *out_title, slim_int *out_flag);
slim_pix TPageDepot_NewPageStyle(TPageDepot *self, slim_opaque in_identifier, TURLString in_url, slim_int in_media_types, TFixedString in_title, slim_int in_flag, slim_int in_charset);
void TPageDepot_DeletePageStyle(TPageDepot *self, slim_pix in_page_style_pix);
slim_bool TPageDepot_IsDisabledPageStyle(TPageDepot *self, slim_pix in_page_style_pix);
slim_bool TPageDepot_SetDisabledPageStyle(TPageDepot *self, slim_pix in_page_style_pix, slim_bool in_disabled);
slim_bool TPageDepot_ComparePageStyleParam(TPageDepot *self, slim_pix in_page_style_pix, slim_opaque in_identifier, TURLString in_url, slim_int in_media_types, TFixedString in_title, slim_int in_flag);
slim_pix TPageDepot_FindNextPageStyle(TPageDepot *self, slim_pix in_outline_pix, slim_int in_outline_dir);
void TPageDepot_MarkPageStyleMutated(TPageDepot *self, slim_pix in_page_style_pix);
void TPageDepot_UnbindPageStyle(TPageDepot *self, slim_pix in_page_style_pix);
void TPageDepot_UnchainPageStyle(TPageDepot *self, slim_pix in_page_style_pix);
slim_int TPageDepot_RequestEmbeddedStyle(TPageDepot *self, slim_pix in_outline_pix, slim_int in_media_types, TFixedString in_title, slim_int in_flag, slim_pix *out_page_style_pix);
slim_int TPageDepot_RequestLinkedStyle(TPageDepot *self, slim_pix in_outline_pix, TURLString in_url, slim_int in_media_types, TFixedString in_title, slim_int in_flag, slim_int in_charset, slim_pix *out_page_style_pix);
slim_int TPageDepot_RequestImportedStyle(TPageDepot *self, slim_int in_offset, slim_pix in_src_style_pix, TURLString in_url, slim_int in_media_types, slim_int in_flag, slim_pix *out_page_style_pix);
slim_int TPageDepot_ParseCSSText(TPageDepot *self, slim_pix in_page_style_pix, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_dir);
slim_int TPageDepot_CheckIncludedStyleSheet(TPageDepot *self, TPageStyle *in_page_style);
slim_int TPageDepot_CheckPageStyle(TPageDepot *self, slim_pix in_page_style_pix);
slim_int TPageDepot_CheckStyleSheets(TPageDepot *self, slim_bool in_exclude_inbody);
slim_bool TPageDepot_CheckNextStateIsReady(TPageDepot *self, TPageStyle *in_page_style, slim_int in_state);
slim_int TPageDepot_ReqIncludedStyleSheet(TPageDepot *self, TPageStyle *in_page_style);
slim_int TPageDepot_ImportStyleSheet(TPageDepot *self, TPageStyle *in_page_style, slim_pix in_page_style_pix);
slim_int TPageDepot_ApplyStyleSheet(TPageDepot *self, TPageStyle *in_page_style, slim_pix in_page_style_pix);
slim_int TPageDepot_CheckAndProcessStyleSheets(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied);
slim_int TPageDepot_ProcessStyleSheetsX(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied);
slim_int TPageDepot_ProcessStyleSheets(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied);
slim_int TPageDepot_StyleSheetsProgress(TPageDepot *self);
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_int TPageDepot_ResetStyleSheetsX(TPageDepot *self, slim_bool in_keep_selected);
#define TPageDepot_ResetStyleSheets(self) TPageDepot_ResetStyleSheetsX((self), slim_false);
#define TPageDepot_ResetStyleSheetsCache(self) TPageDepot_ResetStyleSheetsX((self), slim_true);
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
slim_int TPageDepot_ResetStyleSheets(TPageDepot *self);
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
void TPageDepot_UnscheduleTimer(TPageDepot *self, slim_pix in_pix);
slim_int TPageDepot_ScheduleTimer(TPageDepot *self, slim_pix in_timer_pix, slim_int in_timeout);
slim_bool TPageDepot_IsTimerScheduled(TPageDepot *self, slim_pix in_timer_pix);
slim_int TPageDepot_TimerProgress(TPageDepot *self);
slim_pix TPageDepot_NewTimer(TPageDepot *self, slim_int in_size, slim_int in_type);
slim_pix TPageDepot_FindTimer(TPageDepot *self, slim_int in_type);
slim_pix TPageDepot_NewBlinkTimer(TPageDepot *self);
void TPageDepot_RestartBlinkTimer(TPageDepot *self, TRect *in_r);
slim_pix TPageDepot_NewBlinker(TPageDepot *self, slim_pix in_element_pix);
slim_pix TPageDepot_PreparePageBlinker(TPageDepot *self, slim_pix in_element_pix);
void TPageDepot_InvalPageBlinker(TPageDepot *self, slim_pix in_element_pix);
void TPageDepot_CollectBlinkerRect(TPageDepot *self);
slim_pix TPageDepot_NewMarqueeTimer(TPageDepot *self, slim_pix in_element_pix);
slim_pix TPageDepot_NewMarquee(TPageDepot *self, slim_pix in_element_pix, slim_pix in_timer_pix);
slim_pix TPageDepot_PreparePageMarquee(TPageDepot *self, slim_pix in_element_pix);
void TPageDepot_InvalPageMarquee(TPageDepot *self, slim_pix in_page_marquee_pix);
void TPageDepot_StartMarquee(TPageDepot *self, slim_pix in_pix, slim_int in_reason);
void TPageDepot_ClearMarqueeSignal(TPageDepot *self, slim_pix in_page_marquee_pix);
void TPageDepot_ClearAllMarqueeSignal(TPageDepot *self);
void TPageDepot_StartAllMarquee(TPageDepot *self, slim_int in_reason, TRect *in_rect);
void TPageDepot_MoveToMarquee(TPageDepot *self, slim_pix in_pix, slim_int in_scroll_left, slim_int in_scroll_top);
void TPageDepot_CalcProgressInfo(TPageDepot *self, TBrowserProgressInfo *inout_info);
void TPageDepot_SetCSSStyleX(TPageDepot *self, TElementStyleInitializer *in_style_init, slim_pix in_css_pix, slim_int in_type);
void TPageDepot_SetCSSStyleByOrder(TPageDepot *self, TElementStyleInitializer *in_style_init, slim_pix in_css_pix, slim_int in_order1, slim_int in_order2);
slim_pix TPageDepot_NewPageStandBy(TPageDepot *self, slim_pix in_incl_pix, slim_pix in_outline_pix);
void TPageDepot_DeletePageStandBy(TPageDepot *self, slim_pix in_page_stand_by_pix);
slim_int TPageDepot_RequestObject(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_pix *out_pix);
#ifdef SLIM_CONFIG_USE_MEDIA
slim_int TPageDepot_GetMediaPluginPix(TPageDepot *self, slim_pix in_page_embed_pix, slim_pix *out_plugin_pix);
#endif /* SLIM_CONFIG_USE_MEDIA */
#ifdef SLIM_CONFIG_DOM_DEBUG
void PageDepotScriptEngine_SetDebugProc(TPageDepotScriptEngineClass *self, TDOMDebugPrintfProc in_printf_proc, TDOMDebugNotifyProc in_notify_proc);
#endif
slim_bool PageDepot_RegisterScriptEngine(TPageDepotClass *in_class, TPageDepotScriptEngineClass *in_engine, TNSPlugin *in_plugin);
void PageDepot_EnableScriptEngine(TPageDepotClass *in_class, TPageDepotScriptEngineClass *in_engine, slim_bool in_enable);
void PageDepot_NotifyDeletePane(TPageDepotClass *in_class, TBrowserPane *in_pane, slim_bool in_delete);
void PageDepot_QueryDeleteNode(TPageDepotClass *in_class, TNetDoc *in_netdoc, slim_pix in_pix, slim_bool *out_can_delete);
void PageDepot_NotifyMutation(TPageDepotClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_node_pix, slim_pix in_node2_pix, slim_pix in_node3_pix);
#ifdef SLIM_CONFIG_DOM
slim_bool PageDepot_SetNavigatorAttr(TPageDepotClass *in_class, slim_int in_attr, slim_opaque in_value);
#endif
slim_int TPageDepot_ScriptEngineProgress(TPageDepot *self, slim_bool in_pagemake);
TPageDepotScriptEngine * TPageDepot_FindScriptEngine(TPageDepot *self, slim_int in_type, slim_bool in_create_context);
void TPageDepot_AbortScriptEngine(TPageDepot *self);
void TPageDepot_SetReqInclContext(TPageDepot *self, TInvokerInfo *in_invoker_info);

slim_pix PageDepotScriptEngine_OutlinePixForElement(TPageDepotScriptEngine *self, slim_pix in_element_pix);

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
slim_bool TPageDepot_CheckAndPostDetectVirus(TPageDepot *self);
void TPageDepot_IgnoreVirus(TPageDepot *self, TURLString in_url, slim_int in_method);
slim_bool TPageDepot_PostVirusCheckLog(TPageDepot *self);
#endif
void TPageDepot_NotifyDeleteElement(TPageDepot *self, slim_pix in_element_pix);
#ifdef SLIM_CONFIG_DEBUG
TString TPageDepot_DebugMakeStyleInfoString(TPageDepot *self, slim_pix in_outline_pix);
#endif
void TPageDepot_StyleSheetsInclusionRef(TPageDepot *self, slim_pix in_style_incl_pix);
void TPageDepot_StyleSheetsInclusionUnref(TPageDepot *self, slim_pix in_style_incl_pix);
void TPageDepot_MaintainStyleSheetsInclusion(TPageDepot *self);

/* slim_page_save.c */

#ifdef SLIM_CONFIG_USE_PAGESAVE
TURLString TAliasURLDict_ConvURLPrimaryToAlias(TAliasURLDict *self, TURLString in_primary_url, TURLString in_prev_alias_url, slim_int *inout_alias_type);
TURLString TAliasURLDict_ConvURLAliasToPrimary(TAliasURLDict *self, TURLString in_alias_url, slim_int *out_alias_type);
TURLString TAliasURLDict_GetRedirectURL(TAliasURLDict *self, TURLString in_url);
slim_bool TAliasURLDict_AppendAliasURL(TAliasURLDict *self, TURLString in_primary_url, TURLString in_alias_url, slim_int in_type);
void TAliasURLDict_Initialize(TAliasURLDict *self, TURLSchemeInfoClass *in_scheme_class, TDataArena *in_arena);
void TAliasURLDict_Finalize(TAliasURLDict *self);
#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
slim_int TBrowserPageSaveInfo_NormalSerialize(TBrowserPageSaveInfo *self, slim_byte *out_buf, slim_int in_len);
slim_int TBrowserPageSaveInfo_NormalDeserialize(TBrowserPageSaveInfo *self, slim_byte *in_buf, slim_int in_len);
#endif /* SLIM_CONFIG_USE_PAGESAVE_SLIM */
void TBrowserPageSaveItem_Tidy(TBrowserPageSaveItem *self, slim_bool in_allocated, slim_bool in_new);
slim_bool TBrowserPageSaveInfo_AllocItems(TBrowserPageSaveInfo *self);
slim_bool TBrowserPageSaveInfo_InitForDeserialize(TBrowserPageSaveInfo *self);
slim_int TBrowserPageSaveItem_SetContentSpec(TBrowserPageSaveItem *self, TContentClass *in_class, TContentSpec in_spec);
slim_int TBrowserPageSaveItem_NewContentSpec(TBrowserPageSaveItem *self, TContentClass *in_class, TContentSpec *out_spec);
slim_bool BrowserPageSaveInfo_URLHasObviousContent(TURLString in_url);
slim_bool TBrowserPageSaveInfo_CheckContent(TBrowserPageSaveInfo *self, TContent in_content, slim_int in_flag, slim_bool in_is_root);
slim_int TBrowserPageSaveInfo_STD_DumpPane(TBrowserPageSaveInfo *self, TBrowserPane *in_pane, slim_int in_flag);
slim_int TBrowserPageSaveInfo_DumpPane(TBrowserPageSaveInfo *self, TBrowserPane *in_pane, slim_int in_flag);
slim_int TBrowserPageSaveInfo_RestoreWindow(TBrowserPageSaveInfo *self, TBrowserWindow *in_window, slim_int in_flag);
slim_int TBrowserPageSaveInfo_NotifyItem(TBrowserPageSaveInfo *self, TBrowserPageSaveItem *in_item);
slim_int TBrowserPageSaveInfo_NotifyAliasURL(TBrowserPageSaveInfo *self, TURLString in_url, TURLString in_alias_url, slim_int in_alias_type);
slim_bool TBrowserPageSaveInfo_SetFileName(TBrowserPageSaveInfo *self, slim_char *in_name, slim_int in_len);
void TBrowserPageSaveInfo_InitializeX(TBrowserPageSaveInfo *self, TBrowserPageSaveInfoClass *in_class);
void BrowserPageSaveInfo_Initialize(TBrowserPageSaveInfoClass *in_class, TDataArena *in_arena, TURLSchemeInfoClass *in_schemecls, TMIMEInfoClass *in_mimecls);
TString TBrowserPageSaveInfo_GetRootContentString(TBrowserPageSaveInfo *self, slim_int in_to_charset);
TString TBrowserPageSaveInfo_GetRootContentURL(TBrowserPageSaveInfo *self);
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
slim_int TBrowserPageSaveInfo_InitializeWithVirusChecker(TBrowserPageSaveInfo *self, TVirusCheckerFactory *in_factory);
TVirusCheckLog * TBrowserPageSaveInfo_GetVirusCheckLog(TBrowserPageSaveInfo *self);
#endif
slim_int PageSaveContentReviver_NewWithDataSrc(TPageSaveContentReviverClass *in_class, slim_int in_src_type, TPageSaveContentDataSrc *in_src, TMultiContentReviver *out_reviver);
void PageSaveContentReviver_Initialize(TPageSaveContentReviverClass *in_class, TPageSaveContentClass *in_psvcontcls);
slim_bool iTPageSaveContent_AllowLoadFromExternal(iTPageSaveContent *iself, TContentRequest *in_req);
slim_int iTPageSaveContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec);
slim_int iTPageSaveContent_UpdateContentSpec(iTMultiContent *base, TContentSpec in_spec);
void iTPageSaveContent_Tidy(iTMultiContent *base);
TPageSaveContent PageSaveContent_New(TPageSaveContentClass *in_class, slim_int in_src_type, TPageSaveContentDataSrc *in_src);
void PageSaveContent_Initialize(TPageSaveContentClass *in_class, TBrowserPageSaveInfoClass *in_infocls, TContentClass *in_contcls, TDataArena *in_arena, TMultiContentChannelClass *in_channelcls);
void PageSaveContent_Finalize(TPageSaveContentClass *in_class);
slim_bool TSavedPageDataFeeder_Initialize(TSavedPageDataFeeder *self, SavedPageDataFeeder_FeedProc in_feed, SavedPageDataFeeder_IsThereProc in_isthere, slim_opaque in_arg);
#endif /* SLIM_CONFIG_USE_PAGESAVE */

/* slim_page_save_cache.c */

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
slim_pix TPageSaveCache_FindInfoByInfo(TPageSaveCache *self, slim_pix in_entry_pix, TPageSaveCacheInfo *in_info);
slim_int PageSaveCache_PrepareContentSpec(TContentSpecFactory *in_factory, TContentRequest *in_req, TContentSpec *out_spec);
slim_bool TBrowserPageSaveInfo_PrepareDeserialize(TBrowserPageSaveInfo *self, slim_int in_start_pos, slim_int in_format);
slim_bool TPageSaveCache_InitContentSpecFactory(TPageSaveCache *self, TContentClass *in_class, TContentSpecFactory *out_factory);
slim_bool TPageSaveCache_Initialize(TPageSaveCache *self, TBrowserPageSaveInfoClass *in_infocls, TContentClass *in_content_class);
void TPageSaveCache_Finalize(TPageSaveCache *self);
void TPageSaveCache_SetHTTPChannelClass(TPageSaveCache *self, THTTPChannelClass *in_http_channel_class);
void TPageSaveCache_SetMode(TPageSaveCache *self, slim_int in_mode);
void TPageSaveCache_TidyEntry(TPageSaveCache *self, TPageSaveCacheEntry *in_entry, slim_bool in_new);
void TPageSaveCache_TidyInfo(TPageSaveCache *self, TPageSaveCacheInfo *in_info, slim_bool in_new);
slim_pix TPageSaveCache_FindInfoByURL(TPageSaveCache *self, TURLString in_url, slim_bool in_resolve_redirect_url, TPageSaveCacheInfo *out_info);
TURLString TPageSaveCache_GetURLByFileName(TPageSaveCache *self, TFixedString in_filename);
void TPageSaveCache_RemoveObsoleteInfo(TPageSaveCache *self, TFixedString in_filename, slim_int in_type);
void TPageSaveCache_RemoveAllInfoByFileName(TPageSaveCache *self, TFixedString in_filename);
slim_bool TPageSaveCache_UpdateFileName(TPageSaveCache *self, TFixedString in_old_filename, TFixedString in_new_filename);
void TPageSaveCache_SetFileIdentifier(TPageSaveCache *self, TFixedString in_filename, slim_int in_val);
slim_pix TPageSaveCache_UpdateInfo(TPageSaveCache *self, TURLString in_url, TPageSaveCacheInfo *in_info, slim_bool in_update_visit_time);
void TPageSaveCache_MakeEmpty(TPageSaveCache *self);
TFixedString TPageSaveCacheCookie_NextFileName(TPageSaveCacheCookie *self, TPageSaveCache *in_cache);
slim_int TPageSaveCache_Serialize(TPageSaveCache *self, TPageSaveCacheCookie *in_cookie, slim_byte *out_buf, slim_int in_len);
slim_int TPageSaveCache_Deserialize(TPageSaveCache *self, TPageSaveCacheCookie *in_cookie, slim_byte *in_buf, slim_int in_len);
#ifdef SLIM_CONFIG_DEBUG
void TPageSaveCache_DebugPrint(TPageSaveCache *self);
#endif
#endif /* SLIM_CONFIG_USE_PAGESAVE_CACHE */

/* slim_page_save_mht.c */

#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
slim_bool slim_mime_isSpace(slim_char *in_buf,slim_int in_len);
slim_bool slim_mime_isWSP(slim_char *in_buf,slim_int in_len);
slim_bool slim_mime_isControl(slim_char *in_buf,slim_int in_len);
slim_bool slim_mime_isTSpecialChar(slim_char *in_buf,slim_int in_len);
slim_int slim_mime_isEndOfLine(slim_char *in_buf,slim_int in_len);
slim_bool slim_mime_isBoundary(slim_char *in_buf, slim_int in_len, slim_char *in_boundary, slim_int in_boundary_len);
slim_bool slim_mime_isEndBoundary(slim_char *in_buf, slim_int in_len, slim_char *in_boundary, slim_int in_boundary_len);
slim_int slim_mime_skipWSPs(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipLogical1Char(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipLinarSpace(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipQText(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipQuotedPair(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipQuotedString(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipComment(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipCommentOrSpace(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipCText(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_skipOHToken(slim_char *in_buf, slim_int in_len);
slim_int slim_mime_parseOHParam(slim_char *in_buf, slim_int in_len, slim_char **out_param, slim_int *out_param_len);
slim_int slim_mime_parseOHSubParam(slim_char *in_buf, slim_int in_len, slim_char **out_name,slim_int *out_name_len, slim_char **out_value,slim_int *out_value_len);
slim_int slim_mime_parseRawParam(slim_char *in_buf, slim_int in_len, slim_char **out_param, slim_int *out_param_len);
slim_int slim_mime_parseIDParam(slim_char *in_buf, slim_int in_len, slim_char **out_param, slim_int *out_param_len);
slim_int slim_mime_calcLineLength(slim_char *in_buf,slim_int in_len,slim_bool *is_eol);
slim_int slim_mime_calcHeaderLength( slim_char *in_buf,slim_int in_len,slim_int in_state, slim_char **out_name,slim_int *out_name_len, slim_char **out_value,slim_int *out_value_len, slim_int *out_state);
slim_int slim_mime_oneline_7bit_decode( slim_char *in_buf, slim_int in_read_len, slim_char *out_buf,slim_int *out_write_len);
slim_int slim_mime_oneline_decode( slim_char *in_buf,slim_int in_read_len,slim_int in_codec, TMimeCodecData out_buf,slim_int in_size,slim_int *out_write_len);
TMimeCodecData TMimeCodecData_NewSS(slim_char *in_buf,slim_int in_len);
void TMimeCodecData_Delete(TMimeCodecData self);
slim_bool TMimeCodecData_AppendSS(TMimeCodecData self,slim_int offset, slim_char *in_buf,slim_int in_len);
slim_bool TMimeCodecData_AppendTS(TMimeCodecData self, slim_int offset,TMimeCodecData in_data,slim_int in_len);
TMimeMessageHeaderParameter MimeMessageHeaderParameter_New( slim_char *in_name,slim_int in_name_len, slim_char *in_value,slim_int in_value_len);
void TMimeMessageHeaderParameter_Delete(TMimeMessageHeaderParameter self);
TMimeMessageHeader MimeMessageHeader_New(slim_char *in_s,slim_int in_len);
void TMimeMessageHeader_Delete(TMimeMessageHeader self);
slim_bool TMimeMessageHeader_AppendValue(TMimeMessageHeader self, slim_char *in_value,slim_int in_value_len);
slim_pix TMimeMessageHeader_Append(TMimeMessageHeader self, slim_char *in_name,slim_int in_name_len, slim_char *in_value,slim_int in_value_len);
TString TMimeMessageHeader_SearchParameter(TMimeMessageHeader self, slim_char *in_name,slim_int in_name_len);
slim_int TMimeMessageHeader_ParseByProc(TMimeMessageHeader self,TMimeMessageHeaderParseProc in_proc);
TMimeHeader MimeHeader_New(void);
void TMimeHeader_Delete(TMimeHeader self);
slim_pix TMimeHeader_Append(TMimeHeader self, slim_char *in_name,slim_int in_name_len);
slim_bool TMimeHeader_AppendValue(TMimeHeader self, slim_char *in_value,slim_int in_value_len);
void TMimeHeader_SetState(TMimeHeader self,slim_int in_state);
slim_int TMimeHeader_GetState(TMimeHeader self);
TMimeMessageHeader TMimeHeader_Search(TMimeHeader self, slim_char *in_name,slim_int in_name_len);
TString TMimeHeader_SearchParameter(TMimeHeader self, slim_char *in_name,slim_int in_name_len, slim_char *in_parname,slim_int in_parname_len);
TString TMimeHeader_SearchNth(TMimeHeader self, slim_char *in_name,slim_int in_name_len,slim_int in_n);
slim_int TMimeHeader_ParseAsOH(TMimeHeader self, slim_char *in_name,slim_int in_name_len);
slim_int TMimeHeader_ParseAsRaw(TMimeHeader self, slim_char *in_name,slim_int in_name_len);
slim_int TMimeHeader_ParseAsID(TMimeHeader self, slim_char *in_name,slim_int in_name_len);
slim_int TMimeHeader_ParseByProc(TMimeHeader self, slim_char *in_name,slim_int in_name_len, TMimeMessageHeaderParseProc in_proc);
slim_bool TMimeHeader_IsMultiPart(TMimeHeader self);
slim_int TMimeHeader_GetCodec(TMimeHeader self);
slim_int TMimeHeader_ParseHeader(TMimeHeader self, slim_char *in_buf, slim_int in_len);
TMimeContent TMimeContent_New(void);
void TMimeContent_Delete(TMimeContent self);
slim_bool TMimeContent_AppendSS(TMimeContent self, slim_char *in_buf,slim_int in_len,slim_int in_codec);
slim_bool TMimeContent_MoveBody(TMimeContent self,TMimeCodecData *dst);
slim_int TMimeContent_GetSize(TMimeContent self);
TMimeContainer TMimeContainer_New(TMimeHeader in_header);
void TMimeContainer_Delete(TMimeContainer self);
TString TMimeContainer_GetContentType(TMimeContainer self);
slim_bool TMimeContainer_MoveContentBody(TMimeContainer self,TMimeCodecData *dst);
TString TMimeContainer_GetHeaderValue(TMimeContainer self, slim_char *in_header_name, slim_int in_header_name_len);
TString TMimeContainer_GetHeaderParameterValue(TMimeContainer self, slim_char *in_header_name, slim_int in_header_name_len, slim_char *in_param_name, slim_int in_param_name_len);
slim_bool TMimeContainer_GetDate(TMimeContainer self, slim_time *out_time);
slim_int TMimeContainer_GetLength(TMimeContainer self);
TMimeHeader TMimeContainer_GetHeader(TMimeContainer self);
slim_bool TMimeContainer_AppendContentSS(TMimeContainer self, slim_char *in_buf, slim_int in_len, slim_int in_codec);
TString TMimeContainer_GetBoundary(TMimeContainer self);
slim_bool TMimeContainer_IsMatchType(TMimeContainer self, slim_char *in_buf, slim_int in_len);
TMimeContainerFactory TMimeContainerFactory_New(void);
void TMimeContainerFactory_Delete(TMimeContainerFactory self);
slim_int TMimeContainerFactory_CountLeaf(TMimeContainerFactory self,slim_pix in_root);
slim_int iTMimeContainerFactory_Parse(piTMimeContainerFactory iself, slim_char *in_buf,slim_int in_len);
slim_int TMimeContainerFactory_CreateFrom(TMimeContainerFactory self, slim_char *in_buf,slim_int in_len);
void TMimeContainerFactory_SetUserData(TMimeContainerFactory self, slim_opaque in_userdata);
void TMimeContainerFactory_SetCompleteProc(TMimeContainerFactory self, NotifyCompleteProc in_part_proc);
slim_int TBrowserPageSaveInfo_MHTSerialize(TBrowserPageSaveInfo *self, slim_byte *out_buf, slim_int in_len);
slim_int TBrowserPageSaveInfo_MHTDeserialize(TBrowserPageSaveInfo *self,slim_byte *in_buf, slim_int in_len);
#endif /* SLIM_CONFIG_USE_PAGESAVE_MHT */

/* slim_userscript.c */

#ifdef SLIM_CONFIG_USE_USERSCRIPT
void TUserScriptManager_Initialize(TUserScriptManager *self, TBrowser *in_browser);
void TUserScriptManager_Finalize(TUserScriptManager *self);
#endif	/* SLIM_CONFIG_USE_USERSCRIPT */

/* slim_viewer_data.c */

slim_bool iTViewerContent_InitItem(iTUserContent *base, TUserContentItem *in_item);
slim_int iTViewerContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec);
slim_bool ViewerContent_DefaultCompareURL(TViewerContentClass *in_class, TURLString in_url, slim_char *in_s, slim_int in_len);
slim_bool iTViewerContent_Init(iTViewerContent *self, TViewerContent in_handle, TViewerContentClass *in_class);
void iTViewerContent_Tidy(iTMultiContent *base);
slim_int TViewerContent_GetTextItem(TViewerContent self, slim_int in_textdataindex);
slim_int TViewerContent_AddDataFromContent(TViewerContent self, TContent in_content);
slim_int TViewerContent_OpenContentByIndex(TViewerContent self, slim_int in_index, TContent *out_cont);
void ViewerContent_Initialize(TViewerContentClass *in_class, TContentClass *in_cont_cls, TDataArena *in_arena, TMultiContentChannelClass *in_channelcls);
void ViewerContent_Finalize(TViewerContentClass *in_class);

/* slim_viewer_window.c */

slim_bool ViewerWindow_Initialize(TViewerWindowClass *in_class, TBrowserPaneClass *in_pane_class, TBrowserHistoryClass *in_history_class, TBrowserVisitClass *in_visit_class);
void ViewerWindow_Finalize(TViewerWindowClass *in_class);
slim_bool TViewerWindow_IsFragmentJump(TViewerWindow *self, TURLString in_url);

/* slim_wwwcanvas.c */

#ifdef SLIM_CONFIG_USE_CANVAS
TWWWCanvas WWWCanvas_New(TBrowserPane *in_pane, slim_int in_pixmap_type);
void TWWWCanvas_Delete(TWWWCanvas self);
slim_int TWWWCanvas_SetSize(TWWWCanvas self, slim_int in_width, slim_int in_height);
slim_bool TWWWCanvas_AWSDraw(TWWWCanvas self, TAWSDrawContext in_dc, TRect *in_dest_r, TRect *in_clip_r);
slim_bool TWWWCanvas_Save(TWWWCanvas self);
slim_bool TWWWCanvas_Restore(TWWWCanvas self);
slim_int TWWWCanvas_IsPointInPath(TWWWCanvas self, slim_double in_x, slim_double in_y);
#endif /* SLIM_CONFIG_USE_CANVAS */

/* slim_wwwcanvas_draw.c */

#ifdef SLIM_CONFIG_USE_CANVAS
slim_int TWWWCanvas_ClearRect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height);
slim_int TWWWCanvas_FillRect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height);
slim_int TWWWCanvas_StrokeRect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height);
void TWWWCanvas_BeginPath(TWWWCanvas self);
slim_int TWWWCanvas_ClosePath(TWWWCanvas self);
slim_int TWWWCanvas_MoveTo(TWWWCanvas self, slim_double in_x, slim_double in_y);
slim_int TWWWCanvas_LineTo(TWWWCanvas self, slim_double in_x, slim_double in_y);
slim_int TWWWCanvas_QuadraticCurveTo(TWWWCanvas self, slim_double in_cpx, slim_double in_cpy, slim_double in_x, slim_double in_y);
slim_int TWWWCanvas_BezierCurveTo(TWWWCanvas self, slim_double in_cp1x, slim_double in_cp1y, slim_double in_cp2x, slim_double in_cp2y, slim_double in_x, slim_double in_y);
slim_int TWWWCanvas_Rect(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_width, slim_double in_height);
slim_int TWWWCanvas_Arc(TWWWCanvas self, slim_double in_x, slim_double in_y, slim_double in_radius, slim_double in_start_angle, slim_double in_end_angle, slim_bool in_anticlockwize);
slim_int TWWWCanvas_Fill(TWWWCanvas self);
slim_int TWWWCanvas_Stroke(TWWWCanvas self);
slim_int TWWWCanvas_DrawImage(TWWWCanvas self, TWWWPixelMap *in_src_pixmap, slim_double in_src_x, slim_double in_src_y, slim_double in_src_width, slim_double in_src_height, slim_double in_dest_x, slim_double in_dest_y, slim_double in_dest_width, slim_double in_dest_height);
slim_int TWWWCanvas_DrawImageByCanvas(TWWWCanvas self, TWWWCanvas in_src_canvas, slim_double in_src_x, slim_double in_src_y, slim_double in_src_width, slim_double in_src_height, slim_double in_dest_x, slim_double in_dest_y, slim_double in_dest_width, slim_double in_dest_height);
slim_int TWWWCanvas_FillText(TWWWCanvas self, slim_char *in_text, slim_int in_char_set,slim_double in_x, slim_double in_y, slim_double in_max_width);
#endif /* SLIM_CONFIG_USE_CANVAS */

/* slim_wwwcanvas_style.c */

#ifdef SLIM_CONFIG_USE_CANVAS
slim_int CanvasGradient_NewLinear(slim_double in_x0, slim_double in_y0, slim_double in_x1, slim_double in_y1, TCanvasGradient *out_gradient);
slim_int CanvasGradient_NewRadial(slim_double in_x0, slim_double in_y0, slim_double in_r0, slim_double in_x1, slim_double in_y1, slim_double in_r1, TCanvasGradient *out_gradient);
void TCanvasGradient_Delete(TCanvasGradient self);
slim_int TCanvasGradient_AddColorStop(TCanvasGradient self, slim_double in_offset, TColor in_color);
slim_int TWWWCanvas_SetGlobalAlpha(TWWWCanvas self, slim_double in_opacity);
slim_double TWWWCanvas_GlobalAlpha(TWWWCanvas self);
void TWWWCanvas_SetFillColor(TWWWCanvas self, TColor in_color);
TColor TWWWCanvas_FillColor(TWWWCanvas self);
void TWWWCanvas_SetFillGradient(TWWWCanvas self, TCanvasGradient in_grad);
TCanvasGradient TWWWCanvas_FillGradient(TWWWCanvas self);
slim_int TWWWCanvas_FillStyleType(TWWWCanvas self);
void TWWWCanvas_SetStrokeColor(TWWWCanvas self, TColor in_color);
TColor TWWWCanvas_StrokeColor(TWWWCanvas self);
void TWWWCanvas_SetStrokeGradient(TWWWCanvas self, TCanvasGradient in_grad);
TCanvasGradient TWWWCanvas_StrokeGradient(TWWWCanvas self);
slim_int TWWWCanvas_StrokeStyleType(TWWWCanvas self);
slim_int TWWWCanvas_SetLineWidth(TWWWCanvas self, slim_double in_width);
slim_double TWWWCanvas_LineWidth(TWWWCanvas self);
slim_int TWWWCanvas_SetLineCap(TWWWCanvas self, slim_char *in_str, slim_int in_len);
slim_int TWWWCanvas_LineCap(TWWWCanvas self, slim_char **out_str);
slim_int TWWWCanvas_SetLineJoin(TWWWCanvas self, slim_char *in_str, slim_int in_len);
slim_int TWWWCanvas_LineJoin(TWWWCanvas self, slim_char **out_str);
slim_int TWWWCanvas_SetMiterLimit(TWWWCanvas self, slim_double in_limit);
slim_double TWWWCanvas_MiterLimit(TWWWCanvas self);
#endif /* SLIM_CONFIG_USE_CANVAS */

/* slim_wwwcanvas_transform.c */

#ifdef SLIM_CONFIG_USE_CANVAS
void TWWWCanvas_Scale(TWWWCanvas self, slim_double in_x, slim_double in_y);
void TWWWCanvas_Rotate(TWWWCanvas self, slim_double in_rotate);
void TWWWCanvas_Translate(TWWWCanvas self, slim_double in_x, slim_double in_y);
void TWWWCanvas_Transform(TWWWCanvas self, slim_double in_m11, slim_double in_m12, slim_double in_m21, slim_double in_m22, slim_double in_dx, slim_double in_dy);
void TWWWCanvas_SetTransform(TWWWCanvas self, slim_double in_m11, slim_double in_m12, slim_double in_m21, slim_double in_m22, slim_double in_dx, slim_double in_dy);
#endif /* SLIM_CONFIG_USE_CANVAS */

/* slim_css_dict.c */

slim_char * CSSDict_StyleEnumName(slim_int in_enum);
slim_int CSSDict_StyleEnumNameLen(slim_int in_enum, slim_char **out_char);
slim_int TCSSDict_RuleSelHash(TCSSDict *dict, TCSSRuleSel *sel, slim_int *out_hash);
slim_pix TCSSRuleValueHash_Find(THash *iself, TCSSRuleValue *value, slim_int *out_hash);
slim_pix TCSSLookUpHash_Find(THash *iself, TCSSStyleEntryHashArg *arg, slim_int *out_hash);
void TCSSRuleEntry_Tidy(TCSSRuleEntry *iself);
void TCSSRuleSel_Tidy(TCSSRuleSel *iself);
void TCSSRulePrecSel_Tidy(TCSSRulePrecSel *iself);
void TCSSRulePrecSelInfo_Tidy(TCSSRulePrecSelInfo *iself);
void TCSSRuleValue_Tidy(TCSSRuleValue* iself, TCSSRuleDecl *in_decl);
void TCSSRuleDecl_Tidy(TCSSRuleDecl *iself, TCSSPropInfo *in_info);
void TCSSRuleDeclList_Tidy(TCSSRuleDeclList *iself);
void TCSSRuleDecl_SetImportant(TCSSRuleDecl *iself, slim_int in_type);
slim_bool TCSSDict_Initialize(TCSSDict *iself, TCSSParser *in_parser, slim_bool in_fixed_string);
void TCSSDict_Finalize(TCSSDict *iself);
void TCSSDict_Restart(TCSSDict *iself);
void TCSSDict_DeleteEntry(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeleteSel(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeletePrecSel(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeletePrecSelInfo(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeleteValue(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_ReduceValueCounter(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeleteDecl(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeleteDeclList(TCSSDict *iself, slim_pix in_pix);
void TCSSDict_DeleteResource(TCSSDict *iself, slim_pix in_pix);
slim_handle TCSSDict_NewResHandle(TCSSDict *iself, slim_handle in_handle, slim_int in_type);
slim_bool CSSDict_AddTupleString(TString in_string, TStringFormatCookie *in_cookie, TStyleTuple *in_tuple, slim_bool in_quirks_fontsize);
TString TCSSDict_MakePropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int in_prop_id, slim_int *out_len);
TString TCSSDict_MakeStyleCascadeString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int *out_len);
#ifdef SLIM_CONFIG_CSS_DEBUG
void TCSSDict_DebugDump(TCSSDict *iself, slim_bool in_disp_chain);
void TCSSDict_DebugDumpEntry(TCSSDict *iself, slim_pix in_entry, slim_bool in_disp_chain);
void TCSSDict_DebugDumpSel(TCSSDict *iself, slim_pix in_sel, slim_bool in_disp_chain);
void TCSSDict_DebugDumpPrecSel(TCSSDict *iself, slim_pix in_prec_sel, slim_bool in_disp_chain);
void TCSSDict_DebugDumpPrecSelInfo(TCSSDict *iself, slim_pix in_prec_sel_info, slim_bool in_disp_chain);
slim_char * CSSDict_DebugStyleUnitName(slim_int in_unit);
slim_char * CSSDict_DebugStyleEnumName(slim_int in_enum);
void TCSSDict_DebugDumpColor(TCSSDict *iself, TStyleTuple_Scalar *in_scalar);
void TCSSDict_DebugDumpScalar(TCSSDict *iself, TStyleTuple_Scalar* in_scalar);
void TCSSDict_DebugDumpPointer(TCSSDict *iself, TStyleTuple_Pointer* in_pointer);
void TCSSDict_DebugDumpScalarPair(TCSSDict *iself, TStyleTuple_ScalarPair* in_pair);
void TCSSDict_DebugDumpClipRect(TCSSDict *iself, TStyleTuple_ClipRect* in_rect);
void TCSSDict_DebugDumpValue(TCSSDict *iself, slim_pix in_value, slim_bool in_disp_chain, slim_bool in_disp_next);
void TCSSDict_DebugDumpDecl(TCSSDict *iself, slim_pix in_decl, slim_bool in_disp_chain, slim_bool in_disp_next);
void TCSSDict_DebugDumpDeclList(TCSSDict *iself, slim_pix in_decl_list, slim_bool in_disp_chain, slim_bool in_disp_next);
TString TCSSDict_DebugMakeStyleEntryString(TCSSDict *self, TCSSStyleEntry *in_entry, slim_int *out_len);
#endif /* SLIM_CONFIG_CSS_DEBUG */

/* slim_css_lex.c */

slim_bool String_NewSSProcessEscape(slim_split_ss *in_ss, slim_int in_charset, slim_char **out_str, slim_int *out_len);
slim_bool TCSSParser_NewSSProcessEscape(TCSSParser *iself, slim_split_ss *in_ss, slim_offlen *out_offlen);
TFixedString TCSSParser_NewFSProcessEscape(TCSSParser *iself, slim_split_ss *in_ss);
TURLString TCSSParser_NewURLProcessEscape(TCSSParser *iself, slim_split_ss *in_ss);
TFixedString TCSSParser_NewClassIDProcessEscape(TCSSParser *iself, slim_split_ss *in_ss, slim_offlen *out_offlen);
slim_bool TCSSParser_TokenSS(TCSSParser *iself, slim_char* in_token, slim_int in_len);
slim_bool TCSSParser_IgnoreCaseTokenSS(TCSSParser *iself, slim_char* in_token, slim_int in_len);
void TCSSParser_TokenSCDOCDC(TCSSParser *iself);
slim_bool TCSSParser_TokenUndefIdent(TCSSParser *iself, slim_split_ss *out_ss);
slim_bool TCSSParser_TokenString(TCSSParser *iself, slim_split_ss *out_ss);
#ifdef SLIM_CSS_SUPPORT_FONT_FACE
slim_bool TCSSParser_TokenUnicodeRange(TCSSParser *iself);
#endif
slim_bool TCSSParser_TokenAtKeyword(TCSSParser *iself, TCSSAtKeywordInfo *in_keyword);
slim_bool TCSSParser_TokenImportantX(TCSSParser *iself, slim_bool in_checkonly);
slim_bool TCSSParser_TokenDimNumPct(TCSSParser *iself, slim_int *out_type, slim_int *out_num_int, slim_decimal_fixed_point *out_num_fp, slim_int *out_dim);
slim_bool TCSSParser_TokenHexcolor(TCSSParser *iself, slim_bool in_use_ss, slim_split_ss *out_ss, TStyleTuple_Scalar *inout_scalar);
slim_bool TCSSParser_TokenURI(TCSSParser *iself, slim_split_ss *out_ss);
slim_bool TCSSParser_TokenHash(TCSSParser *iself, slim_split_ss *out_ss);
TToken * TCSSParser_TokenDefIdent(TCSSParser *iself, slim_int in_type);

/* slim_css_lookup.c */

void TCSSStyleCascadeResolver_Initialize(TCSSStyleCascadeResolver *self, TCSSDict *in_dict, slim_bool in_cache);
void TCSSStyleCascadeResolver_Finalize(TCSSStyleCascadeResolver *self);
slim_bool TCSSStyleCascadeResolver_OverWrite(TCSSStyleCascadeResolver *self, slim_pix in_decl_pix, slim_int in_new_pseudo, slim_int in_new_specificity, TPageOutline *in_outline, slim_pix in_item_pix);
void TCSSStyleCascadeResolver_Sort(TCSSStyleCascadeResolver *self);
slim_bool TCSSParser_RegisterStyleAttr(TCSSParser *iself, TURLString in_base_url, TOutlineItem_Element *in_element, slim_char *in_s, slim_pix in_attr_pix, slim_pix *out_attr_pix);
slim_bool TCSSParser_LookUp(TCSSParser *iself, TPageOutline *in_outline, TURLString in_base_url, slim_pix in_pix, slim_pix in_attr_pix, slim_pix *out_entry_pix);
void TCSSDict_IncLookupEntry(TCSSDict *in_dict, slim_pix in_style_pix);
void TCSSDict_ReduceLookupEntry(TCSSDict *in_dict, slim_pix in_style_pix);
slim_bool TCSSParser_LookUpByStyleAttrUpdate(TCSSParser *iself, TCSSStyleCascadeResolver *in_resolver, slim_pix *inout_entry_pix);
slim_bool TCSSParser_BeginLookUpCookie(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_bitpattern, TCSSLookUpCookie *in_cookie);
void TCSSParser_EndLookUpCookie(TCSSParser *iself, TCSSLookUpCookie *in_cookie);
slim_bool TCSSParser_ContainPseudoBit(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_bit);
slim_bool TCSSParser_ContainPseudo(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_id);
TStyleTuple_Object* TCSSLookUpCookie_LockLocateNextX(TCSSLookUpCookie *iself, slim_bool in_lock, slim_int in_type);
TStyleTuple* TCSSLookUpCookie_LocateNextByOrder(TCSSLookUpCookie *iself, slim_int in_order1, slim_int in_order2, slim_int *out_type);
void TCSSLookUpCookie_Unlock(TCSSLookUpCookie *iself);
void TCSSLookUpCookie_Unlocate(TCSSLookUpCookie *iself);

/* slim_css_parser.c */

slim_bool TCSSParser_ParseColorValue(TCSSParser *iself, slim_split_ss *in_ss, TStyleTuple_Scalar *out_scalar);
slim_pix TCSSParser_AddSelector(TCSSParser *iself, slim_pix in_new_sel_pix, slim_pix in_first_decl_pix, slim_pix in_last_decl_pix, TCSSSelectorId in_sel_id, slim_int in_sel_type, slim_pix in_equiv_list_pix);
slim_int TCSSParser_Token_x(TCSSParser *iself, slim_int in_mode, slim_int *out_char, slim_int in_char, slim_int in_ctype);
void CSSParser_SetTypeSpecificity(slim_int *inout_specificity, slim_int in_type);
void CSSParser_IncSpecificity(slim_int *inout_specificity, slim_int in_id, slim_int in_class_attr, slim_int in_sel);
void CSSParser_ConvertCSSValueToStyleTuple(slim_int in_css_type, slim_int in_css_dim, slim_int in_css_num_int, slim_decimal_fixed_point in_css_num_fp, TStyleTuple_Scalar *out_style_tuple);
slim_bool TCSSParser_ParseImportant(TCSSParser *iself);
slim_bool TCSSParser_ParseSingleValue(TCSSParser *iself, TCSSRuleValue *out_value, slim_int in_prop_id, slim_bool in_shorthand);
TCSSPropInfo * TCSSParser_ParseProperty(TCSSParser *iself);
slim_bool TCSSParser_ParseDeclaration(TCSSParser *iself, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
void TCSSParser_ParseDeclarationList(TCSSParser *iself, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSDict_DefaultLoopUpCheck(TCSSDict *in_dict, TCSSRuleDecl *in_rule_decl, slim_int in_pseudo, TPageOutline* in_outline, slim_pix in_outline_pix);
void CSSParser_Initialize(TCSSParserClass *in_class, TCSSParsePropertyProc in_proc);
void CSSParser_Finalize(TCSSParserClass *in_class);
void CSSParser_SetDefaultConvertValue(TCSSParserClass *in_class, TCSSParserConvertValue *in_value);
slim_bool TCSSParser_AddBaseStyle(TCSSParser *iself);
slim_bool TCSSParser_Initialize(TCSSParser *iself, TCSSParserClass *in_class, TPageDepot *in_depot);
void TCSSParser_Finalize(TCSSParser *iself);
slim_bool TCSSParser_Restart(TCSSParser *iself);
slim_bool CSSParser_SetDefaultStyleSheet(TCSSParserClass *in_class, slim_char* in_s, slim_int in_len);
slim_bool CSSParser_SetUserStyleSheet(TCSSParserClass *in_class, slim_char* in_s, slim_int in_len);
slim_int CSSParser_MediaGroups(TCSSParserClass *in_class, slim_int in_media_types);
slim_bool TCSSParser_CanAcceptMediaTypes(TCSSParser *iself, slim_int in_media_types);
void TCSSParser_Parse(TCSSParser *iself, TCSSParserCookie *in_cookie);
void TCSSParser_SetHTMLQuirksMode(TCSSParser *self, slim_bool in_quirks);
slim_int CSSParser_ReadInlineStyle(TPageDepot *in_depot, TNetDoc *in_netdoc, slim_pix in_outline_pix, slim_int in_csspid, TString *out_string, slim_int *out_len);
#ifdef SLIM_CONFIG_CSS_DEBUG
void CSSParser_SetDebugProc(TCSSParserClass *in_class, void (*in_printf_proc)(char *in_format, ...), void (*in_notify_proc)(TCSSParser *iself, slim_int in_op, slim_opaque in_p1, slim_opaque in_p2));
void TCSSParser_DebugDumpParsePos(TCSSParser *iself);
void TCSSParser_DebugDump(TCSSParser *iself, slim_char *syntax, slim_char *explanation);
void TCSSParser_DebugDumpSS(TCSSParser *iself, slim_char *syntax, slim_char *explanation, slim_split_ss *ss);
void TCSSParser_DebugDumpToken(TCSSParser *iself, slim_char *syntax, slim_char *explanation, slim_char *s);
#endif /* SLIM_CONFIG_CSS_DEBUG */
slim_bool slim_www_read_css_color(slim_char *in_s, slim_int in_len, TColor *out_color);
slim_bool slim_www_read_css3_color(slim_char *in_s, slim_int in_len, TColor *out_color);

/* slim_css_propval.c */

slim_bool TCSSParser_TokenSpecifiedSymVal(TCSSParser *iself, TCSSRuleValue *in_value, slim_int in_prop_id, slim_int in_value_id);
slim_bool TCSSParser_ParseImportantAndAllocDecl(TCSSParser *iself, slim_int in_count, TCSSRuleDecl *in_decl, TCSSRuleValue *in_value, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_AllocDefaultDecl(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_int TCSSParser_ParseMax4valueAndInherit(TCSSParser *iself, TCSSRuleValue *out_value, slim_int *in_prop_id, slim_bool (*in_proc)(TCSSParser *iself, TCSSRuleValue *out_value, slim_int in_prop_id, slim_bool in_shorthand));
slim_bool TCSSParser_ParsePropSingleValue(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
slim_bool TCSSParser_ParsePropClip(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
#endif
slim_bool TCSSParser_ParsePropBackgroundPosition(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderColor(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropFontFamily(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBackground(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorder(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderTop(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderRight(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderBottom(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderLeft(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderStyle(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropBorderWidth(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropMargin(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropPadding(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropFont(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropOverflow(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropListStyle(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropTextDecoration(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_AddRule(TCSSParser *iself, TToken *in_selector_token, TCSSRulePrecSelInfo *in_sel_info, TCSSPropInfo *in_prop_info, TStyleTuple *in_tuple, slim_int in_specificity);
#ifdef SLIM_CONFIG_CSS_LEVEL_2
slim_bool TCSSParser_ParsePropBorderSpacing(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropContent(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropCounterIncrement(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropCounterReset(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropCursor(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropMarks(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropOutline(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropQuotes(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropSize(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropTextShadow(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2_WITH_AURAL
slim_bool TCSSParser_ParsePropAzimuth(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropCue(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropPause(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropPlayDuring(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropVoiceFamily(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
#endif
slim_bool TCSSParser_ParsePropWapAccesskey(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);

#ifdef SLIM_CONFIG_CSS_NAV
slim_bool TCSSParser_ParsePropNavDown(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropNavUp(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropNavLeft(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
slim_bool TCSSParser_ParsePropNavRight(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);
#endif

/* slim_css_resolve.c */

void CSSParser_SetParsePropValProcTable(TCSSParserClass *in_class);

/* slim_helper_app.c */

slim_bool THelperApp_Initialize(THelperApp *self, TBrowser *in_browser);
void THelperApp_Finalize(THelperApp *self);
slim_bool THelperApp_Register(THelperApp *self, THelperEntry *in_entry);
slim_int THelperApp_Progress(THelperApp *self);
slim_int THelperApp_FindAndNewStream(THelperApp *self, TContent in_content);
slim_int THelperApp_StreamNum(THelperApp *self);
slim_pix THelperApp_FindStreamByX(THelperApp *self, slim_opaque in_arg, slim_int in_which);

/* slim_helper_cmd.c */

slim_bool THelperApp_RegisterCommand(THelperApp *self, slim_int in_mimetype, slim_char *in_suffix, slim_bool in_type_avail, TBrowser *in_browser);

/* slim_editor.c */

void PageEditor_Initialize(TPageEditorClass *in_class);
void PageEditor_Finalize(TPageEditorClass *in_class);
void TPageEditor_Initialize(TPageEditor *in_obj, TPageEditorClass *in_class, TBrowserPane *in_pane);
void TPageEditor_Finalize(TPageEditor *self);
slim_bool TPageEditor_Start(TPageEditor *self);
void TPageEditor_Tidy(TPageEditor *self);
void TPageEditor_SetHTMLQuirksMode(TPageEditor *self, slim_bool in_quirks);
void TPageEditor_SetFullStandardsMode(TPageEditor *self, slim_bool in_full_standards);
void TPageEditor_MarkContextDirty(TPageEditor *self, slim_pix in_box_pix);
slim_pix TPageEditor_FindAncestor(TPageEditor *self, slim_pix in_pix, slim_int in_type);
slim_pix TPageEditor_FindSelfOrAncestor(TPageEditor *self, slim_pix in_pix, slim_int in_type);
slim_pix TPageEditor_BlockContextOfBlock(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_CurrentContext(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_ParentContextOfAbsolute(TPageEditor *self, slim_pix in_pix, slim_pix *out_cont_pix);
slim_pix TPageEditor_ParentContextOfPositioned(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_ParentScroll(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_AncestorElementOfAnonBox(TPageEditor *self, slim_pix in_box_pix);
slim_pix TPageEditor_AncestorBlockElement(TPageEditor *self, slim_pix in_element_pix);
slim_pix TPageEditor_SelfOrAncestorBlockElement(TPageEditor *self, slim_pix in_element_pix);
slim_pix TPageEditor_ElementSelfOrAncestorBlock(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_inline_pix);
slim_pix TPageEditor_MarkerPixOfListItem(TPageEditor *self, slim_pix in_listitem_box_pix, slim_pix *out_marker_inline_pix);
slim_pix TPageEditor_AddContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_bool in_append);
slim_pix TPageEditor_AddFloatContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_bool in_append);
slim_pix TPageEditor_AddBlockContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_pix in_block_pix, slim_bool in_append);
slim_pix TPageEditor_AddInlineContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_pix in_block_pix, slim_pix in_inline_pix, slim_bool in_append);
slim_pix TPageEditor_AddFloatBase(TPageEditor *self, slim_pix in_parent_ctx_or_cell, slim_int in_fb_flag);
slim_pix TPageEditor_AddAnonFloatBase(TPageEditor *self, slim_pix in_parent_ctx_or_cell);
slim_pix TPageEditor_AddFloatBaseToBlock(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_fb_flag);
slim_pix TPageEditor_AddBlock(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_block_type);
slim_pix TPageEditor_AddAnonBlock(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_block_type);
slim_pix TPageEditor_AddTable(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag);
slim_pix TPageEditor_AddAnonTable(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix *out_table_pix);
slim_pix TPageEditor_AddTCaption(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this);
slim_pix TPageEditor_AddTBody(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag);
slim_pix TPageEditor_AddTRow(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag);
slim_pix TPageEditor_AddTCell(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag);
slim_pix TPageEditor_AddAnonTCell(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix *out_block_pix);
slim_pix TPageEditor_AddTColGroup(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, TEditorItem_TColGroup *in_info, slim_int in_variant_flag);
slim_pix TPageEditor_AddTCol(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, TEditorItem_TCol *in_info);
slim_pix TPageEditor_AddParagraph(TPageEditor *self, slim_pix in_parent_block, slim_pix in_before_this);
slim_pix TPageEditor_AddInline(TPageEditor *self, slim_pix in_parent_inline, slim_pix in_before_this);
slim_pix TPageEditor_AddRelativeInline(TPageEditor *self, slim_pix in_parent_inline, slim_pix in_before_this);
slim_pix TPageEditor_AddText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_int in_off, slim_int in_len);
void TPageEditor_FreeContentString(TPageEditor *self, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_MakeTransformedText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len, slim_int in_style, slim_pix in_text_node_pix);
slim_pix TPageEditor_AddTransformedText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_text_node_pix, slim_pix in_inline, slim_int in_off, slim_int in_len, slim_int in_style);
slim_pix TPageEditor_AddNBSPText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_AddSHYText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_int in_off, slim_int in_len);
slim_int TPageEditor_ModifyText(TPageEditor *self, slim_pix in_text_pix, slim_int in_new_off, slim_int in_new_len, slim_int in_diff, slim_int *out_y, slim_pix in_text_node_pix, slim_bool in_is_append_text);
slim_pix TPageEditor_AddLineBreak(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_int in_clear);
slim_pix TPageEditor_AddOpenInline(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline);
slim_pix TPageEditor_AddCloseInline(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline);
slim_pix TPageEditor_AddInlineBlockMark(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this);
slim_pix TPageEditor_AddMarker(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_int in_value, slim_pix in_page_image);
slim_pix TPageEditor_AddImage(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_pix in_page_image);
#ifdef SLIM_CONFIG_USE_CANVAS
slim_pix TPageEditor_AddCanvas(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_pix in_page_canvas);
#endif /* SLIM_CONFIG_USE_CANVAS */
slim_bool TPageEditor_AddElement(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_before_this, TElementStyle *in_style, TElementStyle *in_cur_style, slim_bool in_replaced, slim_pix *inout_element_pix);
slim_bool TPageEditor_AddPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_before_this, TElementStyle *in_style, TElementStyle *in_cur_style, slim_int in_pseudo_id, slim_pix *inout_element_pix);
slim_bool TPageEditor_AddTextNode(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_before_this, slim_pix *inout_text_node_pix);
slim_pix TPageEditor_AddFloatMark(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_int in_align);
slim_pix TPageEditor_AddAbsoluteMark(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this);
slim_pix TPageEditor_AddMarquee(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this);
slim_pix TPageEditor_AddScroll(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this);
void TPageEditor_MoveTBodies(TPageEditor *self, slim_pix in_from_table_pix, slim_pix in_from_before_this, slim_pix in_to_table_pix, slim_pix in_to_before_this);
void TPageEditor_MoveTRows(TPageEditor *self, slim_pix in_from_tbody_pix, slim_pix in_from_before_this, slim_pix in_to_tbody_pix, slim_pix in_to_before_this);
void TPageEditor_MoveTCells(TPageEditor *self, slim_pix in_from_trow_pix, slim_pix in_from_before_this, slim_pix in_to_trow_pix, slim_pix in_to_before_this);
void TPageEditor_MoveBlockChildrens(TPageEditor *self, slim_pix in_from_block_pix, slim_pix in_from_before_this, slim_pix in_to_block_pix, slim_pix in_to_before_this);
void TPageEditor_MoveTCols(TPageEditor *self, slim_pix in_from_colgroup_pix, slim_pix in_from_before_this, slim_pix in_to_colgroup_pix, slim_pix in_to_before_this);
slim_int TPageEditor_PrepareAppendTBody(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix *out_parent_pix, slim_pix *out_before_this);
slim_int TPageEditor_PrepareAppendTRow(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix *out_parent_pix, slim_pix *out_before_this);
slim_int TPageEditor_PrepareAppendTCell(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix *out_parent_pix, slim_pix *out_before_this);
slim_int TPageEditor_PrepareAppendTCol(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix *out_parent_pix, slim_pix *out_before_this);
slim_int TPageEditor_PrepareAppendBlock(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix *out_parent_block_pix, slim_pix *out_next_block_pix);
slim_bool TPageEditor_PrepareAppendInline(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix *out_para_pix, slim_pix *out_inline_pix, slim_pix *out_next_inline_pix, slim_pix *out_next_paraitem_pix);
void TPageEditor_BindElementAndBlock(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type, slim_pix in_block_pix, slim_pix in_anon_inline_pix);
void TPageEditor_BindElementAndInline(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type, slim_pix in_inline_pix);
slim_pix TPageEditor_ElementBGImageBoxPix(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_PropagateExpand(TPageEditor *self, slim_pix in_pix, slim_int in_dv, slim_int in_left, slim_int in_right, slim_int in_margin_right, slim_int in_top, slim_int in_bottom);
slim_bool TPageEditor_PropagateHangs(TPageEditor *self, slim_pix in_pix, slim_int in_left, slim_int in_right, slim_int in_top, slim_int in_bottom);
slim_bool TPageEditor_HandleOverhangHeightChange(TPageEditor *self, slim_pix in_pix, slim_int in_dy);
slim_bool TPageEditor_IsEmptyMarkerParagraph(TPageEditor *self, slim_pix in_para_pix);
slim_bool TPageEditor_IsEmptyParagraph(TPageEditor *self, slim_pix in_para_pix);
slim_bool TPageEditor_CollapseMargin(TPageEditor *self, slim_pix in_pix, slim_int in_dir);
void TPageEditor_DetermineRootBlockPosition(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_CalcBlockYPosition(TPageEditor *self, slim_pix in_pix, TEditorItem_Block *in_block, slim_int in_clear, slim_pix in_parent_pix, TEditorStyle_BlockEx *in_parent_style_ex, slim_int *out_y);
void TPageEditor_DetermineSCellBlockPosition(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_DetermineBlockPosition(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_DetermineParagraphPosition(TPageEditor *self, slim_pix in_pix);
void TPageEditor_DetermineInlineReplacedPosition(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_DetermineTableBlockPosition(TPageEditor *self, slim_pix in_pix);
void TPageEditor_DetermineTablePosition(TPageEditor *self, slim_pix in_pix);
void TPageEditor_DetermineTCaptionPosition(TPageEditor *self, slim_pix in_pix);
void TPageEditor_DetermineTCellPosition(TPageEditor *self, slim_pix in_pix);
void TPageEditor_DetermineRootBlockStyle(TPageEditor *self, slim_pix in_root_block_pix);
slim_bool TPageEditor_PrepareElementRoot(TPageEditor *self, TElementStyle *in_root_style);
slim_pix TPageEditor_PrepareRoot(TPageEditor *self, TElementStyle *in_root_style);
slim_bool TPageEditor_StartBody(TPageEditor *self, slim_pix in_outline_pix, TElementStyle *in_root_style, TElementStyle *in_style, slim_bool in_ignore_body_overflow, slim_pix *inout_element_pix);
slim_int TPageEditor_DetermineBoxType(TPageEditor *self, slim_pix in_element_pix);
slim_pix TPageEditor_ParentOfFirstParagraph(TPageEditor *self, slim_pix in_para_pix);
slim_bool TPageEditor_PrepareBlockBlinker(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_FloatEdge(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_y, slim_int *out_leftedge, slim_int *out_rightedge);
slim_int TPageEditor_AdjustFloat(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_y, slim_int in_clear);
void TPageEditor_CalcAvailWidth(TPageEditor *self, slim_pix in_pix, slim_int in_y, slim_int *out_left, slim_int *out_right);
void TPageEditor_NotifyAppendFinished(TPageEditor *self);
slim_bool TPageEditor_AddFloat(TPageEditor *self, slim_pix in_floatbase_pix, TRect *in_r, slim_int in_side);
void TPageEditor_DetermineFloatPosition(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_leftedge, slim_int in_rightedge, TRect *inout_r, slim_int in_side, slim_int in_clear, slim_bool *out_overflow);
slim_int TPageEditor_ClearFloat(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_y, slim_int in_leftedge, slim_int in_rightedge, slim_int *out_left, slim_int *out_right);
slim_pix TPageEditor_ElementZOrderContextPix(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type, slim_bool in_find_float, slim_bool *out_skip_descendants);
slim_bool TPageEditor_AdjustZOrder(TPageEditor *self, slim_pix in_element_pix, slim_bool in_cascade);
#ifdef CORE_BUG_0293503
slim_bool TPageEditor_AdjustOpacity(TPageEditor *self, slim_pix in_element_pix, slim_int *inout_effect);
#else
slim_bool TPageEditor_AdjustOpacity(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_reformat);
#endif /* CORE_BUG_0293503 */
slim_bool TPageEditor_HasInheritedOutlineSize(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_UpdateOutlineHangs(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_reformat);
void TPageEditor_CheckOutlineHangs(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_reformat);
slim_bool TPageEditor_IsAncestorOf(TPageEditor *self, slim_pix in_ancestor_pix, slim_pix in_descendant_pix);
slim_bool TPageEditor_ElementIsDescendantOfRoot(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_InlineRelativeOffsetToParagraph(TPageEditor *self, slim_pix in_inline_pix, slim_int *out_rdx, slim_int *out_rdy);
void TPageEditor_OffsetRectAsRelativeInline(TPageEditor *self, slim_pix in_inline_pix, TRect *inout_r);

/* slim_editor_append.c */

slim_int PageEditor_NumericMarkerTextLen(slim_int in_symbol, slim_int in_value);
void TPageEditor_NumericMarkerText(TPageEditor *self, slim_int in_symbol, slim_int in_value, TAWSFont in_font, slim_int in_direction, slim_char *in_buf, slim_int *out_len);
slim_bool TPageEditor_CheckInTableElement(TPageEditor *self, slim_pix in_parent_element_pix);
void TPageEditor_ElementContextInfo(TPageEditor *self, slim_pix in_element_pix, slim_int in_box_type, slim_int *out_zindex, slim_int *out_ztype, slim_decimal_fixed_point *out_opacity);
slim_bool TPageEditor_PrepareInlineContext(TPageEditor *self, slim_pix in_element_pix, slim_pix in_para_pix, slim_pix in_inline_pix, TEditorBeforeThis *in_before_info, slim_int in_zindex, slim_int in_ztype, slim_decimal_fixed_point in_opacity);
slim_pix TPageEditor_AppendBlockX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, slim_int in_bind_type);
slim_pix TPageEditor_AppendFloatX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, slim_int in_bind_type);
slim_pix TPageEditor_AppendAbsoluteX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, slim_int in_bind_type);
slim_bool TPageEditor_AppendBlock(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendInline(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendFloat(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendAbsolute(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendImage(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendBlockImage(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_box_type, slim_int in_bind_type);
slim_bool TPageEditor_MarkerMetrics(TPageEditor *self, slim_int in_symbol, slim_int in_value, TAWSFont in_font, slim_int in_direction, slim_pix in_page_image_pix, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
slim_bool TPageEditor_AppendMarker(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_element_pix, slim_int in_value);
slim_bool TPageEditor_ElementSetMarkerValue(TPageEditor *self, slim_pix in_element_pix, slim_int in_value);
void TPageEditor_DetermineOpenInlinePosition(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_AppendInlineBlock(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageTableAttr *in_info);
slim_bool TPageEditor_AppendInlineTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageTableAttr *in_info);
slim_bool TPageEditor_AppendFloatTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageTableAttr *in_info);
slim_bool TPageEditor_AppendAbsoluteTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageTableAttr *in_info);
slim_bool TPageEditor_AppendTCaption(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, TPageTCaptionAttr *in_info);
slim_bool TPageEditor_AppendTBody(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageTBodyAttr *in_info);
slim_bool TPageEditor_AppendTRow(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, TPageTRowAttr *in_info);
slim_bool TPageEditor_AppendTCell(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageTCellAttr *in_info);
slim_bool TPageEditor_AppendTColGroup(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, TEditorItem_TColGroup *in_info);
slim_bool TPageEditor_AppendTCol(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, TEditorItem_TCol *in_info);
slim_bool TPageEditor_IsSeparateChar(TPageEditor *self, slim_pix in_text_pix, slim_char *in_s, slim_int in_bytes, slim_int in_charset);
slim_int TPageEditor_TextTransformStyle(TPageEditor *self, slim_pix in_inline_pix);
slim_bool TPageEditor_AppendText(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix);
slim_bool TPageEditor_AppendNBSPText(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix);
slim_bool TPageEditor_AppendSHYText(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix);
slim_bool TPageEditor_AppendMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_outline_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendFloatMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_outline_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendAbsoluteMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_outline_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendInlineMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_outline_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendFloatScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendAbsoluteScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendInlineScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendElementBox(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, slim_pix in_element_pix, TEditorAttrInfo *in_attr_info, slim_bool in_ignore_overflow);
slim_bool TPageEditor_AppendElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_int in_pseudo_id, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendCloseElement(TPageEditor *self, TEditorBeforeThis *in_before_info, slim_pix in_element_pix);
void TPageEditor_DetermineCloseInlinePosition(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_AppendLineBreakElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendListItemElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_int in_value, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendImageElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix in_page_image_pix, slim_pix *inout_element_pix);
#ifdef SLIM_CONFIG_USE_CANVAS
slim_bool TPageEditor_AppendCanvas(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_canvas_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendBlockCanvas(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_canvas_pix, slim_int in_box_type, slim_int in_bind_type);
slim_bool TPageEditor_AppendCanvasElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix in_page_canvas_pix, slim_pix *inout_element_pix);
#endif /* SLIM_CONFIG_USE_CANVAS */
slim_bool TPageEditor_AppendInlineBlockElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendInlineButtonElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendBlockElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendStaticInlineElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTableElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TPageTableAttr *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTCaptionElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TPageTCaptionAttr *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTBodyElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TPageTBodyAttr *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTRowElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TPageTRowAttr *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTCellElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, TPageTCellAttr *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTColGroupElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TEditorItem_TColGroup *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTColElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TEditorItem_TCol *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendMarqueeElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendHRElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendHiddenElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix);

/* slim_editor_bidi.c */

#ifdef SLIM_CONFIG_USE_BIDI
slim_bool TPageEditor_ReorderLine(TPageEditor *self, TEditorItem_Line *inout_line, TWordWrapState *inout_state, slim_bool *out_reordered);
slim_bool TPageEditor_CollectBGGaps(TPageEditor *self, TEditorItem_Line *in_line);
#endif /* SLIM_CONFIG_USE_BIDI */

/* slim_editor_debug.c */

#ifdef SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE
void TPageEditor_DebugDumpBoxTree(TPageEditor *self, slim_pix in_pix, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux);
void TPageEditor_DebugDumpElementTree(TPageEditor *self, slim_pix in_pix, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux);
#endif /* SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE */

/* slim_editor_draw.c */

TColor TPageEditor_GetTextColor(TPageEditor *self, TEditorStyle_InlineDisplay *in_display_style, TColor in_fg_color, TColor in_bg_color);
TColor PageEditor_RandomColor(void);
void PageEditor_IntersectRectByClip(TRect *inout_rect, TEditorItem_Block *in_block, TEditorStyle_BlockDisplayEx *in_disp_style_ex, slim_bool in_new);
slim_bool TPageEditor_IsDisplayNone(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_DrawContext(TPageEditor *self, slim_pix in_ctx_pix, TAWSDrawContext in_aws_dc, TRect *in_r, TPageEditorFocusOutlineInfo *in_focus_outline_info);
void TPageEditor_DrawCanvas(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r);
void TPageEditor_DrawAll(TPageEditor *self, TAWSDrawContext in_aws_dc, TRect *in_r);
void TPageEditor_Draw(TPageEditor *self, TRect *in_r);
slim_pix TPageEditor_FindItemAtXY(TPageEditor *self, slim_int in_x, slim_int in_y, TRect *out_item_r);
slim_int TPageEditor_GetTextFragmentOffsetAtX(TPageEditor *self, slim_pix in_inline_pix, slim_int in_x, TEditorItem_TextFragmentBase *in_text_fragment, slim_int in_text_fragment_rect_x);
void TPageEditor_FindCaretAtXY(TPageEditor *self, slim_int in_x, slim_int in_y, TEditorCaretPos *out_pos);

/* slim_editor_dynamic.c */

slim_bool TPageEditor_RequestRePagemake(TPageEditor *self, slim_pix in_outline_pix, slim_pix in_element_pix);
slim_bool TPageEditor_ComputeElementStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_ComputeElementStyleX(TPageEditor *self, slim_pix in_element_pix, slim_int *out_flag);
void TPageEditor_TextTransformSideEffect(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_ReplaceStyle(TPageEditor *self, slim_pix in_outline_pix, slim_pix in_element_pix, TElementStyle *in_style, slim_bool in_update_now);
slim_bool TPageEditor_ReadStyle(TPageEditor *self, slim_pix in_element_pix, TStyleTuple *inout_tuple);
void TPageEditor_ChangeBlinkStyle(TPageEditor *self, slim_pix in_element_pix, slim_int in_flag);
slim_bool TPageEditor_DetermineEffectAndCopyStyle(TPageEditor *self, slim_pix in_element_pix, TElementStyle *in_style, slim_int *inout_effect, slim_int *inout_effect_flag, TRect *out_r);
#ifdef SLIM_CONFIG_DEBUG
void TPageEditor_ElementStyleDebugDump(TPageEditor *self, TElementStyle *in_style, TElementStyleClass *in_class);
#endif

/* slim_editor_embed.c */

slim_pix TPageEditor_AddEmbed(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_pix in_page_embed_pix);
slim_bool TPageEditor_AppendEmbed(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_embed_pix, slim_int in_box_type, TPageEmbedInfo *in_info);
slim_bool TPageEditor_AppendBlockEmbed(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_embed_pix, slim_int in_box_type, slim_int in_bind_type, TPageEmbedInfo *in_info);
slim_bool TPageEditor_AppendEmbedElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_page_embed_pix, TElementStyle *in_style, TPageEmbedInfo *in_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendAppletElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendCloseAppletElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_embed_pix, TPageEmbedInfo *in_info);
#ifdef SLIM_CONFIG_USE_MEDIA
slim_bool TPageEditor_AppendCloseMediaElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_embed_pix, TPageEmbedInfo *in_info);
#endif /* SLIM_CONFIG_USE_MEDIA */

/* slim_editor_event.c */

slim_int TPageEditor_GetCursorStyleShape(TPageEditor *self, slim_pix in_element_pix);
slim_int TPageEditor_GetCursorContextShape(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix, slim_pix in_page_input_pix);
void TPageEditor_SetCursorContextShape(TPageEditor *self, slim_pix in_page_input_pix, slim_pix in_plugin_pix, slim_int in_context_shape, slim_opaque in_userdata);
void TPageEditor_ClearCursorContextShape(TPageEditor *self);
TAWSControl TPageEditor_ElementAWSControl(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_page_input_pix);
void TPageEditor_EnterControlEditX(TPageEditor *self, slim_pix in_editor_element_pix, TPageEvent *in_event, slim_bool in_click);

slim_int TPageEditor_FireStreamEvent(TPageEditor *self, slim_pix in_element_pix, slim_int id, slim_char *in_name, slim_opaque *in_values, slim_int in_nvalues);
/* VideoBroadcast */
slim_int TPageEditor_VideoBroadcast_FireOnPlayStateChangeX(TPageEditor *self, slim_pix in_element_pix, slim_int in_state, slim_int in_error, slim_int in_size);
slim_int TPageEditor_VideoBroadcast_FireOnPlayStateChange(TPageEditor *self, slim_pix in_element_pix, slim_int in_state, slim_int in_error);
slim_int TPageEditor_VideoBroadcast_FireOnChannelChangeSucceeded(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_channel);
slim_int TPageEditor_VideoBroadcast_FireOnChannelChangeError(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_channel, slim_int in_error);
slim_int TPageEditor_VideoBroadcast_FireOnFullScreenChange(TPageEditor *self, slim_pix in_element_pix);
slim_int TPageEditor_VideoBroadcast_FireOnPlaySpeedChanged(TPageEditor *self, slim_pix in_element_pix, slim_double in_speed);
slim_int TPageEditor_VideoBroadcast_FireOnPlayPositionChanged(TPageEditor *self, slim_pix in_element_pix, slim_int in_position);
slim_int TPageEditor_VideoBroadcast_FireOnRecordingEvent(TPageEditor *self, slim_pix in_element_pix, slim_int in_state, slim_int in_error, slim_char* in_recordingID);
slim_int TPageEditor_VideoBroadcast_FireOnProgrammesChanged(TPageEditor *self, slim_pix in_element_pix);
slim_int TPageEditor_VideoBroadcast_FireOnParentalRatingChange(TPageEditor *self, slim_pix in_element_pix, slim_char* in_contentID, slim_opaque in_class, slim_opaque in_rating, slim_char* in_DRMSystemID);
slim_int TPageEditor_VideoBroadcast_FireOnParentalRatingError(TPageEditor *self, slim_pix in_element_pix, slim_char* in_contentID, slim_opaque in_class, slim_opaque in_rating, slim_char* in_DRMSystemID);
slim_int TPageEditor_VideoBroadcast_FireOnStreamEvent(TPageEditor *self, slim_pix in_element_pix, slim_char *in_url, slim_char *in_name, slim_char *in_data, slim_char *in_text, slim_char *in_status);
/* ApplicationManager */
slim_int TPageEditor_ApplicationManager_FireOnLowMemory(TPageEditor *self, slim_pix in_element_pix);
slim_int TPageEditor_ApplicationManager_FireOnApplicationLoaded(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_application);
slim_int TPageEditor_ApplicationManager_FireOnApplicationUnloaded(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_application);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_int TPageEditor_ApplicationManager_FireOnApplicationLoadError(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_application);
slim_int TPageEditor_SearchManager_FireOnMetadataUpdate(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_searchManager);
slim_int TPageEditor_SearchManager_FireOnMetadataSearch(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_searchManager);
#endif
/* DownloadManager */
slim_int TPageEditor_DownloadManager_FireOnDownloadStateChange(TPageEditor *self, slim_pix in_element_pix, slim_opaque in_class, slim_opaque in_download, slim_int in_state, slim_int in_reason);
/*DRMAgent*/
slim_int TPageEditor_FireOnDRMMessageResult(TPageEditor *self, slim_pix in_element_pix, slim_char *in_msgID, slim_char *resultMSg, slim_int resultCode);
slim_int TPageEditor_FireOnDRMRightsError(TPageEditor *self, slim_pix in_element_pix, slim_int in_errorState, slim_char *in_contentID, slim_char *in_DRMSystemID, slim_char *in_rightsIssuerURL);
slim_int TPageEditor_FireOnContentPurchase(TPageEditor *self, slim_pix in_element_pix, slim_int in_cpEventID, slim_char *in_DRMSystemID);
slim_int TPageEditor_FireOnContentPurchaseMessageReceived(TPageEditor *self, slim_pix in_element_pix, slim_int in_messageNb, slim_char *in_messageBytes, slim_char *in_DRMSystemID);
/* A/V Control */
#define TPageEditor_AVControl_FireOnPlayStateChangeX(self, in_element_pix, in_state, in_error, in_size) TPageEditor_VideoBroadcast_FireOnPlayStateChangeX(self, in_element_pix, in_state, in_error, in_size)
#define TPageEditor_AVControl_FireOnFullScreenChange(self, in_element_pix) TPageEditor_VideoBroadcast_FireOnFullScreenChange(self, in_element_pix)
#define TPageEditor_AVControl_FireOnPlayStateChange(self, in_element_pix, in_state, in_error) TPageEditor_VideoBroadcast_FireOnPlayStateChange(self, in_element_pix, in_state, in_error)
#define TPageEditor_AVControl_FireOnPlaySpeedChanged(self, in_element_pix, in_speed) TPageEditor_VideoBroadcast_FireOnPlaySpeedChanged(self, in_element_pix, in_speed)
#define TPageEditor_AVControl_FireOnPlayPositionChanged(self, in_element_pix, in_position) TPageEditor_VideoBroadcast_FireOnPlayPositionChanged(self, in_element_pix, in_position)

void TPageEditor_FireEventAtElement(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event);
void TPageEditor_FireEventAtElementFast(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event);
void TPageEditor_FireEventAtElementWait(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event, TPageEventWait in_event_wait);
void TPageEditor_MouseOutOver(TPageEditor *self, slim_pix in_pix, slim_pix in_event_pix, TPageEvent *in_event);
void TPageEditor_FireEventAtEventTarget(TPageEditor *self, slim_pix in_target_pix, slim_int in_type_id);
slim_pix TPageEditor_KeyTargetElement(TPageEditor *self);
slim_bool TPageEditor_NotifyAccessKey(TPageEditor *self, slim_int in_access_key);
void TPageEditor_SelectTextByDragging(TPageEditor *self, slim_pix in_element_pix, slim_int in_x, slim_int in_y);
void TPageEditor_PrepareEventProgress(TPageEditor *self, slim_pix in_event_pix, TAWSEvent *in_event, TPageEvent *out_event);
void TPageEditor_NotifyUIEvent(TPageEditor *self, TAWSEvent *in_event);
slim_int TPageEditor_EventDefaultAction(TPageEditor *self, TPageEvent *in_event, slim_int *out_sleep);
void TPageEditor_NotifyPluginUIEvent(TPageEditor *self, TAWSEvent *in_event, slim_pix in_plugin_pix);
slim_pix TPageEditor_ElementEventTarget(TPageEditor *self, slim_pix in_element_pix, slim_pix in_outline_pix);
void TPageEditor_ElementValidateEventTarget(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_ChildIsViewable(TPageEditor *self, slim_pix in_inline_pix, TRect *in_r);
slim_bool TPageEditor_RectIsViewable(TPageEditor *self, TRect *in_r, slim_int in_dx, slim_int in_dy);
void TPageEditor_PrepareFocusOutlineInfo(TPageEditor *self, slim_pix in_target_pix, slim_bool in_need_ctx, TPageEditorFocusOutlineInfo *out_info);
void TPageEditor_AdjustFocusOutlineRectByClip(TPageEditor *self, TRect *in_r, slim_int in_outline_width, TRect *in_clip_r, TRect *out_r);
void TPageEditor_ElementRectForInval(TPageEditor *self, slim_pix in_element_pix, TRect *out_r);
slim_pix TPageEditor_CollectElemRect_GetBoxPix(TPageEditor *self, TEditorItem *in_item);
void TCollectElementRectArg_Initialize(TCollectElementRectArg *self, slim_int in_type);
slim_int TPageEditor_CollectElementRectX(TPageEditor *self, slim_pix in_element_pix, slim_bool in_include_self, TCollectElementRectArg *inout_arg);
slim_bool TPageEditor_CollectElementRect(TPageEditor *self, slim_pix in_element_pix, TRect *out_r, slim_int *out_left, slim_int *out_baseline, slim_bool *out_pos_fixed, slim_bool in_include_self);
void TPageEditor_ElementBlinkerUpdateRect(TPageEditor *self, slim_pix in_element_pix, TRect *out_r);
slim_bool TPageDepot_IsKindOfAnchorListener(TPageDepot *self, slim_pix in_listener_pix, TURLString *out_url);
void TPageEditor_PageElementInfo(TPageEditor *self, slim_pix in_focustarget_pix, slim_int in_x, slim_int in_y, TPageElementInfo *out_info);
#ifdef SLIM_CONFIG_DEBUG
void TPageEditor_PageElementDebugInfo(TPageEditor *self, slim_int in_x, slim_int in_y, TPageElementDebugInfo *out_info);
#endif
slim_bool TPageEditor_PluginInstanceRect(TPageEditor *self, slim_pix in_npp_pix, TRect *out_r);
void TPageEditor_AdjustImageFocusRect(TPageEditor *self, TEditorItem_Image *in_image, slim_int in_outline_bw, TRect *out_r);
slim_bool TPageEditor_ImgEmbedEntryRectX(TPageEditor *self, TPageFocusTarget *in_target, TRect *out_r, slim_int *out_border_width, slim_int in_type);

/* slim_editor_form.c */

slim_pix TPageEditor_AddInput(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline, slim_pix in_page_input);
slim_bool TPageEditor_AppendInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, TPageInputInfo *in_info, slim_pix in_page_input_pix);
slim_bool TPageEditor_AppendBlockInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type, slim_int in_bind_type, TPageInputInfo *in_info, slim_pix in_page_input_pix);
slim_bool TPageEditor_AppendImageInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_box_type, TPageInputInfo *in_input_info);
slim_bool TPageEditor_AppendBlockImageInput(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_box_type, slim_int in_bind_type, TPageInputInfo *in_input_info);
slim_bool TPageEditor_AppendInputElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, TPageInputInfo *in_info, slim_pix in_page_input_pix, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendImageInputElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix in_page_image_pix, TPageInputInfo *in_input_info, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendOptionElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendOptGroupElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendTextAreaText(TPageEditor *self, slim_char *in_s, slim_int in_len, slim_pix in_textarea_pix, slim_int in_set_value);
void TPageEditor_AppendOptionInfo(TPageEditor *self, TPageInputInfo *in_info, slim_pix in_select_element_pix, slim_pix in_option_element_pix, slim_pix in_page_input_pix, slim_bool in_recall);
void TPageEditor_AppendOptGroupInfo(TPageEditor *self, TPageInputInfo *in_info, slim_pix in_select_element_pix, slim_pix in_optgroup_element_pix, slim_pix in_page_input_pix);
slim_bool TPageEditor_AppendProgElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, slim_pix in_pageprog_pix, slim_pix *inout_element_pix);

/* slim_editor_format.c */

slim_bool TPageEditor_UpdateDocumentSize(TPageEditor *self);
slim_bool TPageEditor_UpdateElementScrollSize(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_AdjustDisplayPosition(TPageEditor *self, slim_int in_left, slim_int in_top);
slim_bool TPageEditor_FormatAll(TPageEditor *self, TEditorFormatState *in_state);
slim_bool TPageEditor_FormatElement(TPageEditor *self, slim_pix in_element_pix, TEditorFormatState *in_state);
slim_bool TPageEditor_FormatContext(TPageEditor *self, slim_pix in_context_pix, TEditorFormatState *in_state);
slim_bool TPageEditor_FormatContextOne(TPageEditor *self, slim_pix in_context_pix, TEditorFormatState *in_state);
void TPageEditor_ReformatFloatBase(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_MeasureBlock(TPageEditor *self, slim_pix in_pix, TEditorItem_Block *in_block, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
slim_bool TPageEditor_FormatFloatBase(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state);
slim_bool TPageEditor_FormatTable(TPageEditor *self, slim_pix in_pix, TEditorFormatState *in_state);
slim_pix TPageEditor_TransCoordToFloatBase(TPageEditor *self, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y);
slim_int TPageEditor_TransCoordToDoc(TPageEditor *self, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y);
slim_int TPageEditor_TransCoordToScroll(TPageEditor *self, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y);
slim_bool TPageEditor_TransCoordToView(TPageEditor *self, slim_pix in_pix, slim_int *out_x, slim_int *out_y, TRect *out_clip_r);
slim_int TPageEditor_FormatPartial(TPageEditor *self, TTreeTraverse *in_trav, slim_pix in_fb_pix, TEditorFormatState *in_state, slim_int *inout_timeout);
void TPageEditor_AbortFormatPartial(TPageEditor *self, TEditorFormatCtx *in_format_ctx);
void TPageEditor_AbortFormat(TPageEditor *self, slim_pix in_context_pix);
void TPageEditor_AbortFormatElement(TPageEditor *self, slim_pix in_element_pix);
slim_pix TPageEditor_DetermineFormatRange(TPageEditor *self, TEditorItem_Context *in_context);
void TPageEditor_RequestReformatPartial(TPageEditor *self, slim_pix in_pix, slim_int in_y);
slim_bool TPageEditor_RebuildFloatBandX(TPageEditor *self, slim_pix in_fb_pix, slim_pix in_end_pix, slim_pix in_pivot_pix, slim_int in_dy);
void TPageEditor_FormatAppendedDone(TPageEditor *self);
slim_int TPageEditor_FormatAppendedProgress(TPageEditor *self);
slim_pix TPageEditor_ElementBoxPixForLayout(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_ElementCheckFormatDone(TPageEditor *self, slim_pix in_element_pix);

/* slim_editor_frame.c */

TFrameSetSchema * TPageEditor_MakePseudoFrameSetSchema(TPageEditor *self, slim_pix in_page_frameset_pix, slim_pix in_parent_page_frameset_pix);
slim_bool TPageEditor_HandlePseudoFrameSet(TPageEditor *self, slim_pix in_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_page_frameset_pix, slim_pix in_parent_page_frameset_pix);
void TPageEditor_DeletePseudoFrameSet(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_ResizePseudoFrameSet(TPageEditor *self, slim_pix in_page_frameset_pix, slim_pix in_parent_page_frameset_pix);
slim_bool TPageEditor_StartFrameSet(TPageEditor *self, slim_pix in_page_frameset_pix, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendFrameSetElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_page_frameset_pix, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendFrameElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_page_frame_pix, slim_pix *inout_element_pix);
slim_bool TPageEditor_RequestFrame(TPageEditor *self, slim_pix in_page_frame_pix);
slim_bool TPageEditor_FormatFrameSet(TPageEditor *self);
slim_bool TPageEditor_AppendIFrame(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_frame_pix, slim_int in_box_type);
slim_bool TPageEditor_AppendBlockIFrame(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_pix in_page_frame_pix, slim_int in_box_type, slim_int in_bind_type);
slim_bool TPageEditor_AppendIFrameElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix in_page_frame_pix, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendPseudoFrameElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix in_page_frame_pix, slim_pix *inout_element_pix);
slim_bool TPageEditor_AppendPseudoFramesetElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, TElementStyle *in_style, slim_pix in_page_frameset_pix, slim_pix *inout_element_pix);

/* slim_editor_item.c */

SLIM_ROM TEditorItemType* TEditorItemTypeByID(slim_int in_type_id, slim_int in_var_flag);
#ifndef SLIM_CONFIG_POINTER_MEMNODE
slim_int TPageEditor_ItemTypeID(TPageEditor *self, slim_pix in_pix);
slim_int TPageEditor_ItemVariantFlag(TPageEditor *self, slim_pix in_pix);
slim_int TPageEditor_ElementBoxTypeID(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_ElementBoxPix(TPageEditor*self, slim_pix in_pix);
slim_int TPageEditor_ElementBindType(TPageEditor *self, slim_pix in_pix);
#endif /* end SLIM_CONFIG_POINTER_MEMNODE */
slim_bool TPageEditor_IsItemTypeID_Text(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_NewRoot(TPageEditor *self);
slim_pix TPageEditor_NewContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix);
slim_pix TPageEditor_NewFloatContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix);
slim_pix TPageEditor_NewBlockContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_pix in_block_pix);
slim_pix TPageEditor_NewInlineContext(TPageEditor *self, slim_int in_flag, slim_int in_z_order, slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_pix in_block_pix, slim_pix in_inline_pix);
slim_pix TPageEditor_NewFrameSet(TPageEditor *self, slim_pix in_page_frameset_pix);
slim_pix TPageEditor_NewFrame(TPageEditor *self, slim_pix in_page_frame_pix);
slim_pix TPageEditor_NewIFrame(TPageEditor *self, slim_pix in_inline, slim_pix in_page_frame_pix);
slim_pix TPageEditor_NewFloatBase(TPageEditor *self, slim_pix in_band_root_pix, slim_int in_variant_flag, slim_int in_fb_flag);
slim_pix TPageEditor_NewFloatRoot(TPageEditor *self);
slim_pix TPageEditor_NewFloatBand(TPageEditor *self);
slim_pix TPageEditor_NewBlock(TPageEditor *self, slim_int in_block_type, slim_int in_variant_flag);
slim_pix TPageEditor_NewTable(TPageEditor *self, slim_int in_variant_flag);
slim_pix TPageEditor_NewTCaption(TPageEditor *self);
slim_pix TPageEditor_NewTBody(TPageEditor *self, slim_int in_variant_flag);
slim_pix TPageEditor_NewTRow(TPageEditor *self, slim_int in_variant_flag);
slim_pix TPageEditor_NewTCell(TPageEditor *self, slim_int in_variant_flag);
slim_pix TPageEditor_NewTCol(TPageEditor *self, TEditorItem_TCol *in_info);
slim_pix TPageEditor_NewTColGroup(TPageEditor *self, TEditorItem_TColGroup *in_info, slim_int in_variant_flag);
slim_pix TPageEditor_NewParagraph(TPageEditor *self, slim_pix in_line_root_pix);
slim_pix TPageEditor_NewInline(TPageEditor *self);
slim_pix TPageEditor_NewRelativeInline(TPageEditor *self);
void TPageEditor_Inline_SetHasContext(TPageEditor *self, slim_pix in_pix, slim_bool in_has_context);
slim_pix TPageEditor_NewText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_NewTransformedText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_NewNBSPText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_NewSHYText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len);
void TPageEditor_Text_OffLen(TPageEditor *self, slim_pix in_text_pix, slim_int *out_off, slim_int *out_len);
void TPageEditor_Text_OutlineOffLen(TPageEditor *self, slim_pix in_text_pix, slim_int *out_off, slim_int *out_len);
slim_pix TPageEditor_NewTextFragment(TPageEditor *self, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_NewTextFragment_Editor(TPageEditor *self, slim_int in_off, slim_int in_len, slim_int in_outline_off, slim_int in_outline_len);
#ifdef SLIM_CONFIG_USE_BIDI
slim_pix TPageEditor_NewRTLTextFragment(TPageEditor *self, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_NewRTLTextFragment_Editor(TPageEditor *self, slim_int in_off, slim_int in_len, slim_int in_outline_off, slim_int in_outline_len);
void TPageEditor_ChangeTextFragmentDir(TPageEditor *self, slim_pix in_pix, slim_bool in_rtl);
#endif /* SLIM_CONFIG_USE_BIDI */
void TPageEditor_TextFragment_SetOffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int in_off, slim_int in_len);
void TPageEditor_TextFragment_OffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int *out_off, slim_int *out_len);
void TPageEditor_TextFragment_OutlineOffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int *out_off, slim_int *out_len);
void TPageEditor_TextFragment_SetOutlineOffLen(TPageEditor *self, slim_pix in_textfrag_pix, slim_int in_off, slim_int in_len);
slim_pix TPageEditor_NewImage(TPageEditor *self, slim_pix in_inline, slim_pix in_page_image);
#ifdef SLIM_CONFIG_USE_CANVAS
slim_pix TPageEditor_NewCanvas(TPageEditor *self, slim_pix in_inline, slim_pix in_page_canvas);
#endif /* SLIM_CONFIG_USE_CANVAS */
slim_pix TPageEditor_NewInput(TPageEditor *self, slim_pix in_inline, slim_pix in_page_input);
slim_pix TPageEditor_NewProg(TPageEditor *self, slim_pix in_inline, slim_pix in_page_prog);
slim_pix TPageEditor_NewEmbed(TPageEditor *self, slim_pix in_inline, slim_pix in_page_embed);
slim_pix TPageEditor_NewFloatMark(TPageEditor *self, slim_int in_align);
slim_pix TPageEditor_NewAbsoluteMark(TPageEditor *self);
slim_pix TPageEditor_NewDelayedFormatMark(TPageEditor *self, slim_pix in_context_pix);
slim_pix TPageEditor_NewElement(TPageEditor *self, TElementStyle *in_style, TElementStyle *in_cur_style);
slim_pix TPageEditor_NewPseudoElement(TPageEditor *self, TElementStyle *in_style, TElementStyle *in_cur_style, slim_int in_pseudo_id);
slim_pix TPageEditor_NewTextNode(TPageEditor *self);
slim_pix TPageEditor_NewLineBreak(TPageEditor *self, slim_pix in_inline, slim_int in_clear);
slim_pix TPageEditor_NewOpenInline(TPageEditor *self, slim_pix in_inline);
slim_pix TPageEditor_NewCloseInline(TPageEditor *self, slim_pix in_inline);
slim_pix TPageEditor_NewCloseInlineBGMark(TPageEditor *self, slim_pix in_close_inline);
slim_pix TPageEditor_NewLineBGMark(TPageEditor *self, slim_pix in_inline);
slim_pix TPageEditor_NewInlineBGGap(TPageEditor *self, slim_int in_left, slim_int in_right);
slim_pix TPageEditor_NewInlineBlockMark(TPageEditor *self);
slim_pix TPageEditor_NewMarker(TPageEditor *self, slim_pix in_inline, slim_int in_value, slim_pix in_page_image);
slim_pix TPageEditor_NewMarkerMark(TPageEditor *self, slim_pix in_marker_pix);
slim_pix TPageEditor_NewLineRoot(TPageEditor *self);
slim_pix TPageEditor_NewLine(TPageEditor *self, TEditorItem_Line *in_param);
slim_pix TPageEditor_NewMarquee(TPageEditor *self);
slim_pix TPageEditor_NewScroll(TPageEditor *self);
TEditorStyle_BlockEx * TPageEditor_LockBlockStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_InlineEx * TPageEditor_LockInlineStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_BlockDisplayEx * TPageEditor_LockBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_InlineDisplayEx * TPageEditor_LockInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_TCellEx * TPageEditor_LockTCellStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_TCellDisplayEx * TPageEditor_LockTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_BlockEx * TPageEditor_LocateBlockStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_InlineEx * TPageEditor_LocateInlineStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_BlockDisplayEx * TPageEditor_LocateBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_InlineDisplayEx * TPageEditor_LocateInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_TCellEx * TPageEditor_LocateTCellStyleEx(TPageEditor *self, slim_pix in_pix);
TEditorStyle_TCellDisplayEx * TPageEditor_LocateTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlockBlockStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlockInlineStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlockBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlockInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlockTCellStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlockTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
void TPageEditor_UnlocateBlockStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlocateInlineStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlocateBlockDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlocateInlineDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlocateTCellStyleEx(TPageEditor *self, slim_pix in_pix);
void TPageEditor_UnlocateTCellDisplayStyleEx(TPageEditor *self, slim_pix in_pix);
#endif /* SLIM_CONFIG_MEMORY_DEBUG */
slim_pix TPageEditor_NewEditorBlockInfoEx(TPageEditor *self);
slim_bool TPageEditor_SetBlockOverhangWidth(TPageEditor *self, slim_pix in_pix, slim_int in_oh_width, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetBlockUnderhangWidth(TPageEditor *self, slim_pix in_pix, slim_int in_uh_width, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetBlockOverhangHeight(TPageEditor *self, slim_pix in_pix, slim_int in_oh_height, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetBlockUnderhangHeight(TPageEditor *self, slim_pix in_pix, slim_int in_uh_height, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_ExpandBlockOverhangHeight(TPageEditor *self, slim_pix in_pix, slim_int in_dv);
slim_bool TPageEditor_RecalcBlockHangs(TPageEditor *self, slim_pix in_pix, TEditorItemHangArg *in_hang_arg);
slim_bool TPageEditor_SetParagraphOverhangWidth(TPageEditor *self, slim_pix in_para_pix, slim_int in_oh_width, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetParagraphUnderhangWidth(TPageEditor *self, slim_pix in_para_pix, slim_int in_uh_width, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetParagraphOverhangHeight(TPageEditor *self, slim_pix in_para_pix, slim_int in_oh_height, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetParagraphUnderhangHeight(TPageEditor *self, slim_pix in_para_pix, slim_int in_uh_height, TEditorItemHangArg *out_hang_arg);
slim_bool TPageEditor_SetParagraphMaxLineHangHeight(TPageEditor *self, slim_pix in_para_pix, slim_int in_uh_height, slim_int in_oh_height);
void TPageEditor_ChainToScrollTree(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_pix);
void TPageEditor_UnchainFromScrollTree(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_TraverseScrollTree(TPageEditor *self, TScrollTreeTraverse *inout_trav, slim_pix *out_pix);
void TEditorItem_Element_SetReplaced(TEditorItem_Element *self, slim_bool in_replaced);
slim_bool TEditorItem_Element_IsReplaced(TEditorItem_Element *self);
#ifdef SLIM_CONFIG_DEBUG
void TPageEditor_SetItemDebugName(TPageEditor *self, slim_pix in_pix, slim_char *in_name);
void TPageEditor_SetElementDebugName(TPageEditor *self, slim_pix in_element_pix, slim_char *in_name);
void TPageEditor_DumpItems(TPageEditor *self);
void TPageEditor_DebugRemoveItem(TPageEditor *self, slim_pix in_pix);
#endif

/* slim_editor_mutation.c */

void TPageEditor_UnbindElementAndBlock(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_block_pix, slim_pix *out_anon_inline_pix, slim_pix *out_marker_pix, slim_pix *out_marker_inline_pix);
void TPageEditor_UnbindElementAndInline(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_inline_pix);
void TPageEditor_DeleteParagraph(TPageEditor *self, slim_pix in_para_pix);
void TPageEditor_DeleteEmptyAnonBox(TPageEditor *self, slim_pix in_box_pix);
void TPageEditor_MergeAnonBox(TPageEditor *self, slim_pix in_prev_pix, slim_pix in_next_pix);
void TPageEditor_DeleteEmptyParagraph(TPageEditor *self, slim_pix in_para_pix);
void TPageEditor_MoveParagraphItems(TPageEditor *self, slim_pix in_from_para_pix, slim_pix in_paraitem_pix, slim_pix in_to_para_pix);
void TPageEditor_MergeParagraphX(TPageEditor *self, slim_pix in_prev_para_pix, slim_pix in_next_para_pix);
void TPageEditor_DeleteMarker(TPageEditor *self, slim_pix in_marker_pix, slim_pix in_marker_inline_pix);
slim_pix TPageEditor_DeleteBlock(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
void TPageEditor_DeleteAnonInline(TPageEditor *self, slim_pix in_inline_pix);
void TPageEditor_DeleteAnonInlineOfAnonBlock(TPageEditor *self, slim_pix in_block_pix);
void TPageEditor_DeleteInline(TPageEditor *self, slim_pix in_inline_pix);
void TPageEditor_DeleteCloseInline(TPageEditor *self, slim_pix in_inline_pix);
void TPageEditor_DeleteReplacedInline(TPageEditor *self, slim_pix in_inline_pix);
slim_pix TPageEditor_DeleteReplacedBlock(TPageEditor *self, slim_pix in_inline_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
slim_pix TPageEditor_DeleteFloatBase(TPageEditor *self, slim_pix in_floatbase_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
void TPageEditor_DeleteFloatBaseAndContext(TPageEditor *self, slim_pix in_floatbase_pix);
slim_pix TPageEditor_DeleteMarquee(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
slim_pix TPageEditor_DeleteScroll(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
void TPageEditor_DeleteTable(TPageEditor *self, slim_pix in_table_pix);
slim_pix TPageEditor_DeleteTBodyOrTRow(TPageEditor *self, slim_pix in_box_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
slim_pix TPageEditor_DeleteTCell(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
slim_pix TPageEditor_DeleteTCaption(TPageEditor *self, slim_pix in_block_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
slim_pix TPageEditor_DeleteTColGroupOrTCol(TPageEditor *self, slim_pix in_box_pix, slim_pix *out_prev_pix, slim_pix *out_next_pix);
void TPageEditor_ElementInvalidateEventTarget(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_ElementDeleteEventTarget(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_ElementDeleteBoxPix(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_ElementDeleteCloseBoxPix(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_NotifyUnchainElement(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_DeleteElement(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_TextNodeDeleteBoxPix(TPageEditor *self, slim_pix in_text_node_pix);
void TPageEditor_NotifyUnchainTextNode(TPageEditor *self, slim_pix in_text_node_pix);
void TPageEditor_DeleteTextNode(TPageEditor *self, slim_pix in_text_node_pix);
void TPageEditor_NotifyUnchainNode(TPageEditor *self, slim_pix in_editor_pix);
slim_pix TPageEditor_NodeBoxPixAsBeforeThis(TPageEditor *self, slim_pix in_before_this);

/* slim_editor_selection.c */

slim_pix TPageEditor_BoxToElement(TPageEditor *self, slim_pix in_box_pix);
void TPageEditor_CaretPosToElementPos(TPageEditor *self, TEditorCaretPos *in_pos, TEditorElementPos *out_pos);
void TPageEditor_ElementPosToCaretPos(TPageEditor *self, TEditorElementPos *in_pos, TEditorCaretPos *out_pos);
slim_int TPageEditor_CmpElementPos(TPageEditor *self, TEditorElementPos *in_pos1, TEditorElementPos *in_pos2);
void TPageEditor_ChangeSelection(TPageEditor *self, TEditorSelection *in_new_sel, slim_bool in_immed_reflect);
void TPageEditor_SelectNone(TPageEditor *self, slim_bool in_immed_reflect);
void TPageEditor_SelectAll(TPageEditor *self, slim_bool in_immed_reflect);
void TPageEditor_ClearTextSelection(TPageEditor *self);
slim_int TPageEditor_CalcTextFragEditorOffset(TPageEditor *self, slim_pix in_frag_pix, slim_int in_offset_o);
slim_int TPageEditor_CalcTextFragOutlineOffset(TPageEditor *self, slim_pix in_frag_pix, slim_int in_offset_e);
void TPageEditor_SelectByRect(TPageEditor *self, TRect *in_rect, slim_bool in_immed_reflect);
void TPageEditor_StartTextSelection(TPageEditor *self, slim_int in_x, slim_int in_y);
void TPageEditor_ProceedTextSelection(TPageEditor *self, slim_int in_x, slim_int in_y);
slim_bool TPageEditor_SearchText(TPageEditor *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag);
TString TPageEditor_MakeSelectedString(TPageEditor *self, slim_char *in_eol, slim_int in_len);

/* slim_editor_style.c */

void PageEditor_InitDefStyleEx(TPageEditorClass *in_class);
slim_bool TPageEditor_StyleExVarBagInitialize(TPageEditor *self);
void TPageEditor_StyleExVarBagFinalize(TPageEditor *self);
void * TPageEditor_CopyStyleExX(TPageEditor *self, slim_pix in_pix, TEditorStyle_Ex *out_style, slim_int in_type);
void TPageEditor_UpdateStyleExX(TPageEditor *self, slim_pix *inout_pix, TEditorStyle_Ex *in_style);
slim_int PageEditor_ComputeWidth0(TElementStyleReader *self);
void PageEditor_ComputeEdge0(TElementStyleReader *self, slim_int *out_val, slim_int in_base);
void PageEditor_ComputeEdge(TElementStyleReader *self, slim_int *out_val, slim_int in_width, slim_int in_base);
slim_int PageEditor_ComputeTextIndent0(TElementStyleReader *self);
slim_int TPageEditor_PrepareBlockBackgroundImage(TPageEditor *self, slim_pix in_element_pix, TElementStyleReader *in_reader, slim_pix *inout_pix, slim_int *out_attachment);
slim_pix TPageEditor_AncestorContBlock(TPageEditor *self, slim_pix in_element_pix, slim_int *out_parent_width, slim_int *out_parent_height);
slim_bool TPageEditor_ComputeRootCurrentStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_ComputeCurrentStyleX(TPageEditor *self, slim_pix in_element_pix, slim_bool in_table);
slim_bool TPageEditor_Compute0RootBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2RootBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_int TPageEditor_AdjustBorderMarginPadding(TPageEditor *self, slim_int in_width100, slim_bool in_width_is_auto, slim_int in_width, slim_int in_max_bp, slim_int *inout_border, slim_int *inout_padding, slim_int *inout_margin);
void TPageEditor_ComputeBlockWidthAndMargin(TPageEditor *self, TEditorItem_Block *in_block, slim_int in_parent_width, slim_int in_block_align, TEditorDimensionInfo *inout_info, slim_bool *inout_width_is_auto);
void TPageEditor_AdjustBlockWidthPolicy(TPageEditor *self, slim_int *inout_width, slim_int *inout_min_width, slim_int *inout_max_width);
void TPageEditor_AdjustBlockHeightPolicy(TPageEditor *self, TEditorItem_Block *in_block, slim_int *inout_height, slim_int *inout_min_height, slim_int *inout_max_height);
void TPageEditor_RestrictBlockMarginPadding(TPageEditor *self, TElementStyleReader *in_reader, TEditorItem_Block *in_block, slim_int *inout_margin, slim_int *inout_padding, TEditorDimensionInfo *inout_info);
void TPageEditor_AdjustCloseFloatBasePosition(TPageEditor *self, slim_pix in_floatbase_pix, TEditorItem_FloatBase *in_fb);
slim_bool TPageEditor_Compute0BlockStyle(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_Compute1AnonBlockStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
void TPageEditor_Compute1BlockStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
slim_bool TPageEditor_Compute2BlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0ReplacedBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2ReplacedBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0FloatBlockStyle(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_Compute1FloatBlockStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
slim_bool TPageEditor_Compute2FloatBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0AbsoluteBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2AbsoluteBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0TableStyle(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_Compute1TableBlockStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
void TPageEditor_Compute1TableStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Table *out_style);
void TPageEditor_Compute1AnonTableStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Table *out_style);
slim_bool TPageEditor_Compute2TableStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_AdjustTableToAvailWidth(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0TableFloatBlockStyle(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_Compute1TableFloatBlockStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
slim_bool TPageEditor_Compute2TableFloatBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2TableAbsoluteBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0TCellStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1TCellStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2TCellStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0TCaptionStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1TCaptionStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2TCaptionStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0TColGroupStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0TColStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2AbsoluteAnonBlockStyle(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_Compute1InlineBlockStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex);
slim_bool TPageEditor_Compute0ScrollStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2ScrollStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2AbsoluteScrollStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2ScrollCellBlockStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_AdjustToAvailWidth(TPageEditor *self, slim_pix in_element_pix);

/* slim_editor_style_inline.c */

void PageEditor_ComputeMarginX(TElementStyleReader *self, slim_int *out_val, slim_int in_width, slim_bool *out_left_is_auto, slim_int *out_left_flag, slim_bool *out_right_is_auto, slim_int *out_right_flag);
void TPageEditor_ContBlockSizeOfAbsolute(TPageEditor *self, slim_pix in_floatbase_pix, slim_int *out_w, slim_int *out_h, slim_pix *out_cont_pix);
void TPageEditor_ContainingBlockSize(TPageEditor *self, slim_pix in_element_pix, slim_int *out_w, slim_int *out_h, slim_pix *out_cont_pix);
slim_bool TPageEditor_ComputeAnonInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_pix in_inline_pix);
slim_bool TPageEditor_ComputeMarkerInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_pix in_inline_pix);
slim_bool TPageEditor_Compute0InlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1InlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2InlineStyle(TPageEditor *self, slim_pix in_element_pix);
void TPageEditor_PreAdjustImageSizeX(TPageEditor *self, TEditorReplacedInfo *inout_info);
void TPageEditor_PostAdjustImageSizeX(TPageEditor *self, TEditorReplacedInfo *inout_info);
void TPageEditor_PreAdjustImageSize(TPageEditor *self, TEditorReplacedInfo *inout_info);
void TPageEditor_PostAdjustImageSize(TPageEditor *self, TEditorReplacedInfo *inout_info);
slim_bool TPageEditor_Compute1ReplacedInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_int in_type);
slim_bool TPageEditor_Compute0ImageInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1ImageInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2ImageInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0InputInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1InputInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2InputInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0InlineBlockInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1InlineBlockInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2InlineBlockInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0IFrameInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1IFrameInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2IFrameInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_remand);
slim_bool TPageEditor_Compute0ProgressInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1ProgressInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2ProgressInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute0EmbedInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1EmbedInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2EmbedInlineStyle(TPageEditor *self, slim_pix in_element_pix);
#ifdef SLIM_CONFIG_USE_CANVAS
slim_bool TPageEditor_Compute0CanvasInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute1CanvasInlineStyle(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_Compute2CanvasInlineStyle(TPageEditor *self, slim_pix in_element_pix);
#endif /* SLIM_CONFIG_USE_CANVAS */
slim_bool TPageEditor_Compute0LineBreakStyle(TPageEditor *self, slim_pix in_element_pix);

/* slim_editor_table.c */

slim_bool TPageEditor_MeasureFloatBase(TPageEditor *self, slim_pix in_pix, slim_int *out_max, slim_int *out_min, slim_int *out_actmax, slim_int *out_fit);
slim_bool TPageEditor_MeasureMarquee(TPageEditor *self, slim_pix in_pix, TEditorItem_Marquee *in_marquee);
slim_int TElementStyleReader_BackgroundColorTable(TElementStyleReader *self, TPageEditor *editor, slim_pix in_col_pix);
slim_bool TPageEditor_ComputeTCellStyle1a(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_MeasureTable(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table);
slim_bool TPageEditor_DetermineCellsWidth(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table);
slim_bool TPageEditor_DetermineCellsHeight(TPageEditor *self, slim_pix in_pix, TEditorItem_Table *in_table);
void TPageEditor_ClearTableInfo(TPageEditor *self, slim_pix in_info_pix);

/* slim_editor_wrap.c */

void PageEditor_ClearSpacePosition(TWordWrapState *in_state);
void TPageEditor_UpdateLineOutlineHangs(TPageEditor *self, TEditorItem_Line *in_line, slim_pix in_root_inline_pix, slim_int in_para_x, slim_int in_para_y, slim_int *out_left, slim_int *out_right, slim_int *out_underhang, slim_int *out_overhang, slim_bool *out_need_reformat);
slim_bool TPageEditor_UpdateInlineOutlineHangs(TPageEditor *self, slim_pix in_box_pix, slim_bool *out_need_reformat);
void TPageEditor_CheckInlineOutlineHangs(TPageEditor *self, slim_pix in_box_pix, slim_bool *out_need_reformat);
slim_bool TPageEditor_CheckWordWrapText(TPageEditor *self, TWordWrapState *in_state);
slim_pix TPageEditor_CalcCombinedTextFragOffLen(TPageEditor *self, slim_pix in_head_pix, slim_offlen *out_offlen_o, slim_offlen *out_offlen_e);
void TPageEditor_ClearParagraphLines(TPageEditor *self, slim_pix in_para_pix, TEditorFormatState *in_format_state);
slim_pix TPageEditor_ParagraphPrevItem(TPageEditor *self, slim_pix in_pix);
slim_pix TPageEditor_ParagraphNextItem(TPageEditor *self, slim_pix in_pix);
slim_bool TPageEditor_FormatParagraph(TPageEditor *self, slim_pix in_para_pix, TEditorFormatState *in_state);
slim_bool TPageEditor_MeasureParagraph(TPageEditor *self, slim_pix in_para_pix, slim_int *out_fit, slim_int *out_min, slim_int *out_max, slim_int *out_actmax);
void TPageEditor_CalcInlineVPosition(TPageEditor *self, slim_pix in_pix, slim_pix in_parent_pix, TEditorStyle_InlineEx *inout_style_ex);

/* slim_layout.c */

void PageLayout_Initialize(TPageLayoutClass *in_class);
void PageLayout_Finalize(TPageLayoutClass *in_class);
void TPageLayout_Initialize(TPageLayout *in_obj, TPageLayoutClass *in_class, TBrowserPane *in_pane);
void TPageLayout_Finalize(TPageLayout *self);
void TPageLayout_SetMarginAndScrolling(TPageLayout *self, slim_int in_margin_width, slim_int in_margin_height, slim_int in_scrolling);
void TPageLayout_GetMarginAndScrolling(TPageLayout *self, slim_int *out_margin_width, slim_int *out_margin_height, slim_int *out_scrolling);
slim_int TPageLayout_ContentWidth(TPageLayout *self);
slim_int TPageLayout_ContentHeight(TPageLayout *self);
void TPageLayout_ContentRect(TPageLayout *self, TRect *out_r);
slim_int TPageLayout_CalcColumnRenderingAvailWidth(TPageLayout *self, slim_int in_viewport_width);
void TPageLayout_GetPaneGeometryX(TPageLayout *self, slim_int *out_viewport_width, slim_int *out_viewport_height, slim_int *out_rootblock_width, slim_int *out_rootblock_height, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height, slim_bool in_init_clmn_w);
void TPageLayout_InitDocumentSize(TPageLayout *self);
slim_bool TPageLayout_Start(TPageLayout *self);
void TPageLayout_Tidy(TPageLayout *self);
slim_pix TPageLayout_StartBodyX(TPageLayout *self, slim_int in_overflow_x, slim_int in_overflow_y);
slim_int TPageLayout_Progress(TPageLayout *self);
void TPageLayout_Draw(TPageLayout *self, TRect *in_clip, TAWSDrawContext in_aws_dc);
void TPageLayout_OnPaint(TPageLayout *self, TAWSDrawContext in_aws_dc, TRect *in_r);
void TPageLayout_NotifyInvalidate(TPageLayout *self, TRect *in_r, slim_bool in_scroll, slim_bool in_flush);
slim_bool TPageLayout_ScrollToX(TPageLayout *self, slim_int in_x, slim_int in_y, slim_bool in_draw);
slim_bool TPageLayout_BoundRectWithMargin(TPageLayout *self, slim_int in_margin, TRect *out_r);
void PageLayout_CalcScrolledPosition(TRect *in_r, slim_int in_dx, slim_int in_dy, slim_int in_doc_width, slim_int in_doc_height);
void TPageLayout_CalcScrolledPosition(TPageLayout *self, slim_int in_dx, slim_int in_dy, slim_int *out_left, slim_int *out_top);
slim_bool TPageLayout_ScrollByX(TPageLayout *self, slim_int in_dx, slim_int in_dy, slim_bool in_draw);
void TPageLayout_DelayedScroll(TPageLayout *self, slim_int in_x, slim_int in_y, slim_bool in_to, slim_bool in_draw);
void TPageLayout_ScrollDone(TPageLayout *self);
void TPageLayout_ResetDelayedScroll(TPageLayout *self);
slim_bool TPageLayout_GetPendingParams(TPageLayout *self, slim_int *out_x, slim_int *out_y, slim_int *out_index);
void TPageLayout_GetTrackingParams(TPageLayout *self, slim_int *out_x, slim_int *out_y, slim_int *out_offset);
void TPageLayout_PendingScrollAndFocus(TPageLayout *self, slim_int in_x, slim_int in_y, slim_int in_index);
void TPageLayout_TrackingTarget(TPageLayout *self, slim_int in_x, slim_int in_y, slim_int in_offset);
void TPageLayout_CalcScrollAmountX(TPageLayout *self, TRect *in_r, TRect *in_base_r, slim_int *out_dx, slim_int *out_dy);
void TPageLayout_CalcScrollAmountToRect(TPageLayout *self, TRect *in_r, slim_int *out_dx, slim_int *out_dy);
slim_bool TPageLayout_ScrollToRect(TPageLayout *self, TRect *in_r);
slim_bool TPageLayout_CalcTrackingScrollAmount(TPageLayout *self, TRect *in_r, slim_int *out_dx, slim_int *out_dy);
void TPageLayout_NotifyFrameSizeChanged(TPageLayout *self);
void TPageLayout_Resize(TPageLayout *self);
void TPageLayout_NotifyUIEvent(TPageLayout *self, TAWSEvent *in_event);
void TPageLayout_AdjustVScroll(TPageLayout *self, slim_bool in_allow_hide);
void TPageLayout_AdjustHScroll(TPageLayout *self, slim_bool in_allow_hide);
slim_bool TPageLayout_CheckHideScroll(TPageLayout *self);
void TPageLayout_SetCanvasStyle(TPageLayout *self, TColor in_bg_color, TEditorStyle_BlockDisplayEx *in_style);
void TPageLayout_DoFragmentJump(TPageLayout *self, slim_bool in_history, slim_bool in_draw);
slim_bool TPageLayout_CheckDelayedScroll(TPageLayout *self, slim_bool in_draw);
slim_bool TPageLayout_CheckPendingFocus(TPageLayout *self);

/* slim_pmaker.c */

slim_bool TPageMaker_CheckRefreshHeader(TPageMaker *self);
slim_bool TPageMaker_CheckMETA_refresh(TPageMaker *self, slim_char *in_cont, slim_int in_len);
slim_bool TPageMaker_CheckMETA_http_equiv(TPageMaker *self, slim_pix in_meta_pix);
slim_bool TPageMaker_CheckMETA_name(TPageMaker *self, slim_pix in_meta_pix);
void PageMaker_Initialize( TPageMakerClass *in_class );
slim_int TPageMaker_Progress(TPageMaker *self);
void TPageMaker_Tidy( TPageMaker *self, slim_int in_reason );
void TPageMaker_Abort( TPageMaker *self );
slim_bool TPageMaker_Start(TPageMaker *self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane);
slim_int TPageMaker_DoChainNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_pix);
slim_int TPageMaker_DoUnchainNode(TPageMaker *self, slim_pix in_pix);
slim_int TPageMaker_DoDeleteNode(TPageMaker *self, slim_pix in_pix);
slim_int TPageMaker_InsertBeforeNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TPageMaker_RemoveChildNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TPageMaker_ReplaceChildNode(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker);
slim_int TPageMaker_ReplaceElement(TPageMaker *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_partial_root_pix, slim_opaque in_requester, TInvokerInfo *in_invoker);
slim_int TPageMaker_InsertElement(TPageMaker *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TPageMaker_RequestRePagemake(TPageMaker *self, slim_pix in_pix, slim_int in_flag);
slim_int TPageMaker_QueryModifyAttribute(TPageMaker *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag);
slim_int TPageMaker_NotifyModifyAttribute(TPageMaker *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_char *in_value_s, slim_int in_value_len, TInvokerInfo *in_invoker);
slim_int TPageMaker_ModifyTextData(TPageMaker *self, slim_pix in_pix, slim_int in_off, slim_int in_len, slim_int in_diff, TInvokerInfo *in_invoker);
slim_int TPageMaker_AppendTextData(TPageMaker *self, slim_pix in_pix, slim_int in_off, slim_int in_len, slim_int in_old_off, slim_int in_old_len);
slim_bool TPageMaker_IsRequestingMutation(TPageMaker *self, slim_opaque in_requester);
slim_bool TPageMaker_IsWaitForMutation(TPageMaker *self, slim_pix in_outline_pix);
slim_bool TPageMaker_IsWaitForFormat(TPageMaker *self, slim_pix in_outline_pix);
slim_int TPageMaker_NotifyCreateElement(TPageMaker *self, slim_pix in_outline_pix);
void TPageMaker_NotifyWakeupPageStandBy(TPageMaker *self, slim_pix in_outline_pix);
slim_int TPageMaker_SetStyleSheetDisabled(TPageMaker *self, slim_pix in_page_style_pix, slim_bool in_disabled);

/* slim_pmaker_html.c */

TOutlineNodeList * TPageOutline_GetParamElements(TPageOutline *self, slim_pix in_pix);
slim_bool TPageMaker_FindHTMLAttribute(TPageMaker *self, THTMLBox *in_box, slim_int in_id, slim_int *out_off, slim_int *out_len);
slim_pix TPageMaker_FindParentEditorElement(TPageMaker *self, slim_pix in_pix);
#ifdef SLIM_CONFIG_DEBUG
void TPageMaker_SetElementDebugName(TPageMaker *self, THTMLBox *in_box);
#endif
slim_int TPageMaker_LookUpCSSStyle0(TPageMaker *self, slim_pix in_pix, slim_pix in_attr_pix, slim_pix *out_style_pix);
slim_int TPageMaker_LookUpCSSStyle(TPageMaker *self, slim_pix in_pix, slim_pix *out_style_pix);
void THTMLPageMaker_StopResumeFormat(THTMLPageMaker *self, slim_bool in_stop);
void THTMLPageMaker_StopResumeCheck(THTMLPageMaker *self, slim_bool in_stop);
slim_bool THTMLPageMaker_Start(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane);
void THTMLPageMaker_Tidy(TPageMaker *in_self, slim_int in_reason);
#ifdef SLIM_CONFIG_USE_CANVAS
void HTMLPageMaker_GetCANVASWidthHeightValue(slim_char *in_value, slim_int in_value_len, slim_int in_default_value, slim_int *out_value);
slim_int THTMLPageMaker_PrepareCANVASX(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_bool in_create_element);
#endif /* SLIM_CONFIG_USE_CANVAS */
slim_int THTMLPageMaker_PreparePageScript(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_PrepareOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_PrepareCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_CheckOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_CheckCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_FormatCloseRoot(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_FormatOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_FormatCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_Progress(TPageMaker *in_self);
void THTMLPageMaker_CompleteDefaultStyle(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
void HTMLPageMaker_Initialize(THTMLPageMakerClass *in_class, THTMLPageMakerStylePref *in_pref);
void HTMLPageMaker_Finalize(THTMLPageMakerClass *in_class);
slim_bool HTMLPageMaker_NotifyStart(TNetDoc *in_netdoc);
slim_int HTMLPageMaker_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size);
slim_bool THTMLPageMaker_InitStyle(TPageMaker *in_self, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_PrepareElementStyle(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyle *out_style);
#ifdef SLIM_CONFIG_USE_MEDIA
slim_int slim_media_create_http_header(THTTPStreamClass *in_http_class, slim_char *in_s, slim_int in_len, TString *out_string);
slim_bool THTMLPageMaker_NotifyCreateMEDIAElement(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box);
#endif /* SLIM_CONFIG_USE_MEDIA */
slim_bool THTMLPageMaker_OpenElementBox(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseElementBox(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_InHead(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTITLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTITLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_InitBODYStyle(THTMLPageMaker *self, TElementStyle *in_html_style, TElementStyle *in_style, TElementStyle *in_root_style, slim_bool *out_ignore_body_background, slim_bool *out_ignore_body_overflow, slim_int *out_overflow_x, slim_int *out_overflow_y);
void THTMLPageMaker_MarkBODYAsIgnoreBackground(THTMLPageMaker *self, slim_pix in_element_pix, slim_bool in_ignore_background);
slim_bool THTMLPageMaker_OpenBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_ReplaceBODY(THTMLPageMaker *self);
slim_bool THTMLPageMaker_CloseBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_AppendUseMapListener(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_AppendIsMapListener(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenIMG(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_int THTMLPageMaker_ValidateAccessKey(THTMLPageMaker *self, slim_char *in_s, slim_int in_len);
slim_int THTMLPageMaker_GetAccessKey(THTMLPageMaker *self, THTMLBox *in_box);
slim_int THTMLPageMaker_GetWapAccessKey(THTMLPageMaker *self, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenSCRIPT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseSCRIPT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenMETA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseMETA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenMARQUEE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
void TPageEmbedInfo_Initialize(TPageEmbedInfo *self);
void TPageEmbedInfo_Finalize(TPageEmbedInfo *self);
slim_bool TPageEmbedInfo_Alloc(TPageEmbedInfo *self);
void TPageEmbedInfo_CollectAttr(TPageEmbedInfo *self, TContentParser *in_parser, TPageOutline *in_outline, slim_pix in_attr_pix);
void TPageEmbedInfo_CollectHTMLParam(TPageEmbedInfo *self, THTMLPageMaker *in_pmaker, slim_pix in_pix);
slim_bool THTMLPageMaker_OpenEMBED(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenOBJECTAsEMBED(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseOBJECTAsEMBED(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_CloseMAP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenBR(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_int THTMLPageMaker_ListDepth(THTMLPageMaker *self, slim_pix in_pix, slim_int *out_depth_dl);
slim_pix THTMLPageMaker_FindListElement(THTMLPageMaker *self, slim_pix in_pix);
void THTMLPageMaker_InitListCounter(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenList(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
void THTMLPageMaker_SetIndexOfLI(THTMLPageMaker *self, slim_pix in_list_pix, slim_int in_index);
slim_int THTMLPageMaker_IndexOfLI(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_list_pix);
slim_bool THTMLPageMaker_OpenLI(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenOBJECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseOBJECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenAPPLET(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseAPPLET(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenHR(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenLABEL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseLABEL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenWBR(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
void THTMLPageMaker_BlockMoveBy(THTMLPageMaker *self, slim_pix in_box_pix, slim_int in_dx, slim_int in_dy);
slim_int THTMLPageMaker_PrepareOpenBGSound(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);

/* slim_pmaker_html_form.c */

slim_pix THTMLPageMaker_FindPageForm(THTMLPageMaker *self, slim_pix in_box_pix, slim_pix in_page_form_control_pix, slim_pix *out_next_page_form_control_pix);
void THTMLPageMaker_ReadINPUTInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info);
void THTMLPageMaker_ReadOUTPUTInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageOutputInfo *out_info);
void THTMLPageMaker_ReadTEXTAREAInfo(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, slim_pix in_outline_pix, TPageInputInfo *out_info);
slim_bool THTMLPageMaker_OpenFORM(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_DoOpenINPUT(THTMLPageMaker *self, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style, TPageInputInfo *in_info);
slim_bool THTMLPageMaker_OpenINPUT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenOUTPUT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_DoOpenTEXTAREA(THTMLPageMaker *self, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style, TPageInputInfo *in_info);
slim_bool THTMLPageMaker_OpenTEXTAREA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTEXTAREA(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
void HTMLPageMaker_GetPROGRESSValueMaxValue(slim_char *in_value, slim_int in_value_len, slim_double in_default_value, slim_double *out_value);
slim_bool THTMLPageMaker_OpenPROGRESS(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_ClosePROGRESS(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenSELECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenDATALIST(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenOPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenOPTGROUP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseOPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_CloseSELECT(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_CloseDATALIST(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenBUTTON(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);

/* slim_pmaker_html_frame.c */

slim_bool THTMLPageMaker_CheckFrameSrcURL(THTMLPageMaker *self, TURLString in_source_url);
slim_int THTMLPageMaker_PrepareFRAMESET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix *inout_page_frameset_pix);
slim_int THTMLPageMaker_PrepareFRAME(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix *inout_page_frame_pix, slim_bool in_is_iframe);
slim_int THTMLPageMaker_PrepareCloseFRAMESET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_frameset_pix);
slim_int THTMLPageMaker_PrepareCloseFRAME(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_frame_pix);
slim_int THTMLPageMaker_CheckFRAMESET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_frameset_pix);
slim_bool THTMLPageMaker_OpenFRAMESET(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenFRAME(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenIFRAME(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);

/* slim_pmaker_html_mutation.c */

slim_bool THTMLMutateManager_Initialize(THTMLMutateManager *self);
void THTMLMutateManager_Finalize(THTMLMutateManager *self);
slim_pix THTMLPageMaker_NodeEditorPix(THTMLPageMaker *self, slim_pix in_outline_pix);
slim_pix THTMLPageMaker_CalcNextEditorPix(THTMLPageMaker *self, slim_pix in_partial_root_pix);
void THTMLPageMaker_CalcNextBoxPix(THTMLPageMaker *self, slim_pix in_partial_root_pix, TEditorBeforeThis *out_before_this);
void THTMLPageMaker_StartUnformat(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_parent_pix, slim_pix in_start_pix, slim_pix in_end_pix, slim_bool in_delete_element);
void THTMLPageMaker_UnformatGeneratedContent(THTMLPageMaker *self, slim_int in_pseudo_id, slim_pix in_element_pix);
void THTMLPageMaker_UnformatOpenElement(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_pix, THTMLBox *in_box);
void THTMLPageMaker_UnformatCloseElement(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_pix, THTMLBox *in_box);
void THTMLPageMaker_UnformatText(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_pix in_pix, THTMLBox *in_box);
slim_int THTMLPageMaker_UnformatProgress(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_int in_stay_time);
void THTMLPageMaker_RewindState2(THTMLPageMaker *self, THTMLPageMakerProgressState *inout_state, slim_int in_rewind_outline_flag, slim_pix in_rewind_pix, slim_int in_rewind_dir);
slim_bool THTMLPageMaker_StartPartial(THTMLPageMaker *self, slim_pix in_partial_start_pix, slim_pix in_partial_end_pix, slim_pix in_unformat_parent_pix, slim_bool in_unformat_in_select, TInvokerInfo *in_invoker);
slim_bool THTMLPageMaker_PartialDone(THTMLPageMaker *self);
slim_int THTMLPageMaker_DoChainNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_pix);
slim_int THTMLPageMaker_DoUnchainNode(TPageMaker *in_self, slim_pix in_pix);
slim_int THTMLPageMaker_DoDeleteNode(TPageMaker *in_self, slim_pix in_pix);
slim_int THTMLPageMaker_MutateProgress(THTMLPageMaker *self);
slim_int THTMLPageMaker_RequestRePagemake(TPageMaker *in_self, slim_pix in_pix, slim_int in_flag);
slim_bool THTMLPageMaker_IsWaitForMutation(TPageMaker *in_self, slim_pix in_outline_pix);
slim_bool THTMLPageMaker_IsWaitForFormat(TPageMaker *in_self, slim_pix in_outline_pix);
slim_int THTMLPageMaker_InsertBeforeNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int THTMLPageMaker_ReplaceChildNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker);
slim_int THTMLPageMaker_ReplaceElement(TPageMaker *in_self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_partial_root_pix, slim_opaque in_requester, TInvokerInfo *in_invoker);
slim_int THTMLPageMaker_InsertElement(TPageMaker *in_self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int THTMLPageMaker_RemoveChildNode(TPageMaker *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_bool THTMLPageMaker_IsRequestingMutation(TPageMaker *in_self, slim_opaque in_requester);
slim_int THTMLPageMaker_ReplaceScriptListener(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLAttrInfo *in_attr_info, slim_char *in_value, slim_int in_value_len);
slim_int THTMLPageMaker_ApplyHTMLStyleX(THTMLPageMaker *self, slim_pix in_outline_pix, slim_bool in_cascade, slim_int *out_effect);
slim_int THTMLPageMaker_QueryModifyAttribute(TPageMaker *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag);
slim_int THTMLPageMaker_NotifyModifyAttribute(TPageMaker *in_self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_char *in_value, slim_int in_value_len, TInvokerInfo *in_invoker);
slim_int TPageMaker_SetStyleProperty(TPageMaker *self, slim_pix in_outline_pix, TCSSPropInfo *in_prop, slim_char *in_value, slim_int in_value_len, slim_int in_charset, slim_bool in_important, TInvokerInfo *in_invoker);
slim_int THTMLPageMaker_NotifyCreateElement(TPageMaker *in_self, slim_pix in_outline_pix);
void THTMLPageMaker_NotifyWakeupPageStandBy(TPageMaker *in_self, slim_pix in_outline_pix);
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_int THTMLPageMaker_SetStyleSheetDisabled(TPageMaker *in_self, slim_pix in_page_style_pix, slim_bool in_disabled);
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
#ifdef SLIM_CONFIG_DEBUG
void THTMLPageMaker_DebugDumpMutateManager(THTMLPageMaker *self);
#endif

/* slim_pmaker_html_resolve.c */

void HTMLPageMaker_SetInitStyleProcTable(THTMLPageMakerClass *in_class);

/* slim_pmaker_html_style.c */

slim_bool THTMLPageMaker_Style_AnchorX(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_valid);
slim_bool THTMLPageMaker_Style_A(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ABBR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ACRONYM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ADDRESS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_APPLET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_APPLET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_AREA(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ARTICLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ASIDE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_AUDIO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_AUDIO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_B(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BASE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_BASEFONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BDO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BGSOUND(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BIG(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BLINK(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BLOCKQUOTE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_StylePrepare_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_AttrStyle_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_BR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_BUTTON(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_BUTTON(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_CANVAS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_CAPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_CAPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ImplicitCaption(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_CENTER(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_CITE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_CODE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_COL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_COL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_COLGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_COLGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DATALIST(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DEL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DFN(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DIV(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_DIV(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_DT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_EM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_EMBED(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_EMBED(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FIELDSET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FIGCAPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FIGURE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_FONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FOOTER(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FORM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style__END_FORM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FRAME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_FRAMESET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_Hx(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_H1(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_H2(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_H3(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_H4(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_H5(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_H6(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_HEAD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_HEADER(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_HGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_HR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_HR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_HTML(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_I(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_IFRAME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_IFRAME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_IMG(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_INPUT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_INPUT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_INS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_ISINDEX(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_KBD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_LABEL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_LEGEND(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_LI(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_LI(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_LINK(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_MAP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_MARK(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_MARQUEE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_MARQUEE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_META(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_NAV(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_NOBR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_NOEMBED(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_NOFRAMES(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_NOSCRIPT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_OBJECT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_NOFRAMES(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_OBJECT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_List(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_List(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_OPTGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_OPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_OUTPUT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_P(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_P(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_PARAM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_PLAINTEXT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_PRE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_PROGRESS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_Q(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_S(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SAMP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SCRIPT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SECTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SELECT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SMALL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SOURCE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SPAN(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_STRIKE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_STRONG(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_STYLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SUB(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_SUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_TABLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TABLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_TBODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TBODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_TD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TEXTAREA(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TFOOT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TH(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_THEAD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TIME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TITLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_TR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_TT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_U(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_VAR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_VIDEO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_AttrStyle_VIDEO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_WBR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_XML(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_Style_XMP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_CallStyleProc(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init, HTMLPageMaker_InitStyleProc *in_proc_array, slim_int in_array_size, slim_int in_id);
slim_bool THTMLPageMaker_CallDefaultStyleProc(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
slim_bool THTMLPageMaker_CallAttrStyleProc(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);

/* slim_pmaker_html_table.c */

void THTMLPageMaker_InitTableAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, TPageTableAttr *out_attr);
slim_bool THTMLPageMaker_OpenTABLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTABLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTCAPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTCAPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTROW(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTROW(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTCELL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTCELL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTCOLGROUP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenTCOL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_OpenTBLOCK(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTBLOCK(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);
slim_bool THTMLPageMaker_OpenTINLINE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style);
slim_bool THTMLPageMaker_CloseTINLINE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box);

/* slim_pmaker_viewercontent.c */

slim_bool ViewerContentPageMaker_NotifyStart(TNetDoc *in_netdoc);
void ViewerContentProcessor_Initialize(TNetDocProcessorClass *in_class);
slim_bool TViewerContentPageMaker_InitStyle(TPageMaker *base, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init);
slim_int TViewerContentPageMaker_GetViewerContentIndex(TViewerContentPageMaker *self, slim_pix in_pix);
void CallbackEventListener_ViewerSrcAnchor_Handle(TPageDepot* self, slim_pix in_pix, TPageEventListener_CallBack* in_listener, TPageEvent* in_event);
slim_int TViewerContentPageMaker_PrepareOpenElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box);
slim_int TViewerContentPageMaker_PrepareCloseElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box);
slim_int TViewerContentPageMaker_CheckOpenElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box);
slim_int TViewerContentPageMaker_CheckCloseElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box);
slim_int TViewerContentPageMaker_FormatOpenElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box);
slim_int TViewerContentPageMaker_FormatCloseElement(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box);
slim_bool TViewerContentPageMaker_CallDefaultStyleProc(THTMLPageMaker *base, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
void ViewerContentPageMaker_Initialize(TViewerContentPageMakerClass *in_class);
void ViewerContentPageMaker_Finalize(TViewerContentPageMakerClass *in_class);

/* slim_style.c */

void TEditorDimensionInfo_Tidy(TEditorDimensionInfo *self, slim_fixed_point in_mag);
void TEditorDimensionInfo_ImportFromTuple(TEditorDimensionInfo *self, TStyleTuple *in_tuple);
void TEditorDimensionInfo_InitByTuple(TEditorDimensionInfo *self, slim_byte *in_tuple, slim_fixed_point in_mag);
void * ElementStyle_Init_FindTuple(TElementStyleInitializer *in_init, slim_int in_name);
void TElementStylePreference_Initialize(TElementStylePreference *self);
slim_bool ElementStyle_Initialize(TElementStyleClass *in_class, TCSSParser *in_css_parser, TElementStylePreference *in_stylepref);
void ElementStyle_Finalize(TElementStyleClass *in_class);
slim_bool ElementStyle_GetInitialStyle_Default(TElementStyleClass *in_class, slim_int in_style_name, TStyleTuple *out_tuple);
slim_bool ElementStyle_GetInitialStyle(TElementStyleClass *in_class, slim_int in_style_name, TStyleTuple *out_tuple);
slim_bool ElementStyle_CheckStyleEquality(TElementStyleClass *in_class, TStyleTuple *in_tuple1, TStyleTuple *in_tuple2);
void TElementStyle_Initialize(TElementStyle *self, TElementStyleClass *in_class);
void TElementStyle_Tidy(TElementStyle *self, TElementStyleClass *in_class);
slim_bool TElementStyle_Copy(TElementStyle *self, TElementStyle *in_src, TElementStyleClass *in_class);
slim_bool ElementStyle_StartInit(TElementStyleInitializer *out_init, TElementStyleClass *in_class, TElementStyle *in_style, TElementStyle *in_parent_style, slim_int in_style_type);
slim_bool ElementStyle_EndInit(TElementStyleInitializer *in_init);
void ElementStyle_AbortInit(TElementStyleInitializer *in_init);
void ElementStyle_Init_AddEnum(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value);
void ElementStyle_Init_AddEnumOrInteger(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_int in_value_int);
void ElementStyle_Init_AddEnumOrFloat(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_decimal_fixed_point in_value_float);
void ElementStyle_Init_AddEnumOrBitFlag(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_word in_value_bits);
void ElementStyle_Init_SetClearBitFlag(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_word in_value_bits, slim_bool in_set);
void ElementStyle_Init_AddEnumOrPix(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_pix in_value_pix);
void ElementStyle_Init_AddEnumOrColor(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, TColor in_value_color);
void ElementStyle_Init_AddEnumOrString(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, TFixedString in_value_fs);
void ElementStyle_Init_AddEnumOrURL(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, TURLString in_value_us);
void ElementStyle_Init_AddEnumOrScalarPair(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_opaque in_x, slim_opaque in_y, slim_int in_flag_x, slim_int in_flag_y);
void ElementStyle_Init_AddTuple(TElementStyleInitializer *in_init, void *in_tuple, slim_int in_flag);
slim_int ElementStyle_Init_AddTuple_DetermineEffect(TElementStyleInitializer *in_init, void *in_tuple, slim_bool in_replaced, slim_int *out_flag, slim_fixed_point in_mag);
void ElementStyle_Init_Inherit(TElementStyleInitializer *in_init);
void ElementStyle_Init_AddInherit(TElementStyleInitializer *in_init, slim_int in_name);
void ElementStyle_Init_AddDefault(TElementStyleInitializer *in_init, slim_int in_name);
void ElementStyle_Init_AddStyle(TElementStyleInitializer *in_init, TElementStyle *in_style);
void ElementStyle_Init_ImportTuple(TElementStyleInitializer *in_init, slim_int in_name, TElementStyleReader *in_reader);
slim_bool TElementStyle_CompareTuple(TElementStyle *self, TElementStyleClass *in_class, TStyleTuple *in_tuple, TStyleTuple *in_dummy_tuple);
void TElementStyleReader_Lock(TElementStyleReader *out_reader, TElementStyle *in_style, TElementStyleClass *in_class);
void TElementStyleReader_Unlock(TElementStyleReader *in_reader);
void TElementStyleReader_Locate(TElementStyleReader *out_reader, TElementStyle *in_style, TElementStyleClass *in_class);
#ifdef SLIM_CONFIG_MEMORY_DEBUG
void TElementStyleReader_Unlocate(TElementStyleReader *in_reader);
#endif
void TElementStyleReader_StartModify(TElementStyleReader *out_reader, TElementStyle *in_style, TElementStyleClass *in_class);
slim_bool TElementStyleReader_EndModify(TElementStyleReader *in_reader);
void * TElementStyleReader_FindTuple(TElementStyleReader *in_reader, slim_int in_name);
slim_bool TElementStyleReader_Enum(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value);
slim_bool TElementStyleReader_Integer(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value, slim_int *out_unit);
slim_bool TElementStyleReader_EnumOrInteger(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value_enum, slim_int *out_value_int, slim_int *out_unit);
slim_bool TElementStyleReader_EnumOrScalarPair(TElementStyleReader *in_reader, slim_int in_name, slim_int in_edge, slim_int *out_value_enum, slim_opaque *out_value, slim_int *out_unit);
slim_bool TElementStyleReader_IntegerPair(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value_x, slim_int *out_value_y);
slim_bool TElementStyleReader_BitFlag(TElementStyleReader *in_reader, slim_int in_name, slim_word *out_value);
slim_bool TElementStyleReader_EnumOrURL(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value_enum, TURLString *out_value_url);
slim_bool TElementStyleReader_XColor(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_color_enum, TColor *out_color_value);
slim_bool TElementStyleReader_String(TElementStyleReader *in_reader, slim_int in_name, TFixedString *out_value);
void TElementStyleReader_Font(TElementStyleReader *in_reader, TFixedString *out_font_family, TFontStyle *out_font_style, slim_decimal_fixed_point *out_fp_font_size);
slim_bool TElementStyleReader_IsInherit(TElementStyleReader *self, slim_int in_style);
slim_int TElementStyleReader_Display(TElementStyleReader *self);
slim_int TElementStyleReader_Float(TElementStyleReader *self);
slim_int TElementStyleReader_Position(TElementStyleReader *self);
void ElementStyle_DefaultFont(TElementStyleClass *in_class, TFixedString *out_font_family, TFontStyle *out_font_style);
slim_int TElementStyleReader_InputRequired(TElementStyleReader *self);
void TElementStyleReader_InputFormat(TElementStyleReader *self, TFixedString *out_input_format);
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
slim_int TElementStyleReader_InputFormatCSS(TElementStyleReader *self);
#endif
void TElementStyleReader_LineHeight(TElementStyleReader *self, slim_int in_normal_px, slim_int *out_px, slim_int *out_ratio_numer, slim_int *out_ratio_denom);
void TElementStyleReader_VerticalAlign(TElementStyleReader *self, slim_int *out_enum, slim_int *out_n, slim_int *out_unit);
slim_int TElementStyleReader_VerticalAlignTable(TElementStyleReader *self);
TColor TElementStyleReader_BackgroundColor(TElementStyleReader *self);
slim_int TElementStyleReader_BackgroundRepeat(TElementStyleReader *self);
slim_int TElementStyleReader_BackgroundAttachment(TElementStyleReader *self);
TURLString TElementStyleReader_BackgroundImage(TElementStyleReader *self);
slim_int TElementStyleReader_BackgroundPosition(TElementStyleReader *self, slim_int in_edge, slim_int *out_unit);
TColor TElementStyleReader_Color(TElementStyleReader *self);
slim_bool TElementStyleReader_LineColor(TElementStyleReader *in_reader, TColor *out_value);
slim_int TElementStyleReader_Width(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_Height(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_MaxWidth(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_MaxHeight(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_MinWidth(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_MinHeight(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_TextAlign(TElementStyleReader *self);
slim_int TElementStyleReader_WhiteSpace(TElementStyleReader *self);
void TElementStyleReader_Edge(TElementStyleReader *self, slim_int in_edge_name, slim_int *out_e, slim_int *out_n, slim_int *out_unit);
slim_int TElementStyleReader_OffsetX(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_OffsetY(TElementStyleReader *self, slim_int *out_unit);
slim_word TElementStyleReader_TextDecoration(TElementStyleReader *self);
void TElementStyleReader_ZIndex(TElementStyleReader *self, slim_int *out_e, slim_int *out_n);
void TElementStyleReader_BorderColor(TElementStyleReader *self, TColor *out_val);
void TElementStyleReader_BorderStyle(TElementStyleReader *self, slim_int *out_val);
void TElementStyleReader_BorderWidth(TElementStyleReader *self, slim_int *out_val, slim_fixed_point in_mag);
void TElementStyleReader_TCellBorderWidthStyle(TElementStyleReader *self, slim_int in_framerules, slim_int *out_width, slim_int *out_style);
slim_int TElementStyleReader_BorderCollapse(TElementStyleReader *self);
void TElementStyleReader_OutlineColor(TElementStyleReader *self, slim_int *out_color_enum, TColor *out_color_value);
slim_int TElementStyleReader_OutlineStyle(TElementStyleReader *self);
slim_int TElementStyleReader_OutlineWidth(TElementStyleReader *self, slim_fixed_point in_mag);
slim_int TElementStyleReader_OutlineOffset(TElementStyleReader *self);
slim_int TElementStyleReader_Visibility(TElementStyleReader *self);
slim_int TElementStyleReader_TextTransform(TElementStyleReader *self);
slim_int TElementStyleReader_CaptionSide(TElementStyleReader *self);
slim_int TElementStyleReader_TableLayout(TElementStyleReader *self);
slim_int TElementStyleReader_ListStyleType(TElementStyleReader *self);
slim_int TElementStyleReader_ListStylePosition(TElementStyleReader *self);
TURLString TElementStyleReader_ListStyleImage(TElementStyleReader *self);
void TElementStyleReader_OverflowXY(TElementStyleReader *self, slim_int *out_overflow_x, slim_int *out_overflow_y);
slim_int TElementStyleReader_OverflowStyle(TElementStyleReader *self);
slim_int TElementStyleReader_Clear(TElementStyleReader *self);
slim_int TElementStyleReader_LetterSpacing(TElementStyleReader *self);
slim_int TElementStyleReader_WordSpacing(TElementStyleReader *self);
slim_int TElementStyleReader_BoxSizing(TElementStyleReader *self, slim_int in_initial_enum);
slim_bool TElementStyleReader_WapAccesskey(TElementStyleReader *self, TFixedString *out_wap_accesskey);
slim_int TElementStyleReader_MarqueeStyle(TElementStyleReader *self);
slim_int TElementStyleReader_MarqueePlayCount(TElementStyleReader *self);
slim_int TElementStyleReader_MarqueeDirection(TElementStyleReader *self);
slim_int TElementStyleReader_MarqueeSpeed(TElementStyleReader *self);
slim_int TElementStyleReader_MarqueeIncrement(TElementStyleReader *self);
void TElementStyleReader_BorderSpacing(TElementStyleReader *self, slim_int *out_h, slim_int *out_v);
slim_int TElementStyleReader_TextIndent(TElementStyleReader *self, slim_int *out_unit);
slim_int TElementStyleReader_EmptyCells(TElementStyleReader *self);
slim_int TElementStyleReader_Direction(TElementStyleReader *self);
slim_int TElementStyleReader_UnicodeBidi(TElementStyleReader *self);
TFixedString TElementStyleReader_Content(TElementStyleReader *self);
slim_int TElementStyleReader_Cursor(TElementStyleReader *self);
slim_bool TElementStyleReader_ClipRectInteger(TElementStyleReader *self, slim_bool *out_auto, slim_int *out_value, slim_int *out_unit);
slim_decimal_fixed_point TElementStyleReader_Opacity(TElementStyleReader *in_reader);
slim_int TElementStyle_DetermineEffect(TElementStyle *self, TElementStyle *in_new, TElementStyleClass *in_class, slim_bool in_replaced, slim_int *out_flag, slim_fixed_point in_mag);
slim_bool TElementStyle_IsEqual(TElementStyle *self, TElementStyle *in_new, TElementStyleClass *in_class);
void TElementStyle_ReadTuple(TElementStyle *self, TElementStyleClass *in_class, TStyleTuple *inout_tuple);
void TStyleTuple_Tidy(TStyleTuple *self);

/* slim_content_determiner_std.c */

slim_int TContentDeterminer_Standard_GuessText(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod);
slim_int TContentDeterminer_Standard_DetectCharSet(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod);

/* slim_content_handler.c */

slim_pix ContentHandler_NewExternalHandler(TContentHandlerClass *myclass);
slim_pix ContentHandler_FindOrNewExternalHandler(TContentHandlerClass *myclass);
slim_pix ContentHandler_NewInternalHandler(TContentHandlerClass *myclass, TContentParserClass *in_parser, TNetDocProcessorClass *in_processor);
slim_pix ContentHandler_FindOrNewInternalHandler(TContentHandlerClass *myclass, TContentParserClass *in_parser, TNetDocProcessorClass *in_processor);
slim_pix ContentHandler_NewCallbackHandler(TContentHandlerClass *myclass, ContentHandler_Callback_HandleProc in_handle, ContentHandler_Callback_TidyProc in_tidy, slim_opaque in_arg);
slim_pix ContentHandler_FindOrNewCallbackHandler(TContentHandlerClass *myclass, ContentHandler_Callback_HandleProc in_handle, ContentHandler_Callback_TidyProc in_tidy, slim_opaque in_arg);
slim_pix ContentHandler_FindExternalHandler(TContentHandlerClass *myclass);
slim_pix ContentHandler_FindInternalHandler(TContentHandlerClass *myclass, TContentParserClass *in_parser, TNetDocProcessorClass *in_processor);
slim_pix ContentHandler_FindCallbackHandler(TContentHandlerClass *myclass, ContentHandler_Callback_HandleProc in_handle, ContentHandler_Callback_TidyProc in_tidy, slim_opaque in_data);
slim_pix ContentHandler_FindHandler(TContentHandlerClass *myclass, slim_int in_mime_type);
slim_pix ContentHandler_GetHandler(TContentHandlerClass *self, slim_int in_mime_type);
slim_bool ContentHandler_SetHandler(TContentHandlerClass *self, slim_int in_mime_type, slim_pix in_handler, slim_pix *out_prev_pix);
void ContentHandler_RemoveHandler(TContentHandlerClass *myclass, slim_pix in_pix);
slim_bool ContentHandler_Initialize(TContentHandlerClass *myclass, TDataArena *in_arena, TMIMEInfoClass *in_mimeclass, TBrowser *in_browser);
void ContentHandler_Finalize(TContentHandlerClass *myclass);
slim_int TContentHandler_HandleContent(TContentHandler *self, TContent in_content, TBrowserPane *in_pane);
slim_int ContentHandler_HandleContent(TContentHandlerClass *in_class, slim_pix in_handler_pix, TContent in_content, TBrowserPane *in_pane);
slim_int ContentHandler_FindHandlerAndHandleContent(TContentHandlerClass *in_class, slim_int in_mime_type, TContent in_content, TBrowserPane *in_pane);
slim_int ContentHandler_OpenContentAndHandleIt(TContentHandlerClass *in_class, TContentRequest *in_req, slim_int in_mime_type);
void TContentHandler_Tidy(TContentHandler *self);

/* slim_content_parser.c */

slim_bool TContentParser_Start(TContentParser *self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline);
slim_bool TContentParser_Restart(TContentParser *self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_reset_i18_conv_param);
void TContentParser_Tidy(TContentParser *self);
void TContentParser_TidyForRestart(TContentParser *self);
slim_int TContentParser_Progress(TContentParser *self);
void TContentParser_Abort(TContentParser *self);
slim_int TContentParser_Rewind(TContentParser *self);
void TContentParser_SetDocTreeReady(TContentParser *self);
slim_int TContentParser_CreateElement(TContentParser *self, slim_char *in_tag, slim_int in_len, slim_int in_charset, slim_pix *out_pix);
void TContentParser_SetI18NConvParam(TContentParser *self, TI18NConverter *in_conv);
slim_bool TContentParser_SetDetectedCharSet(TContentParser *self, slim_int in_charset);
slim_int TContentParser_Parse(TContentParser *self, slim_char *in_s, slim_int in_len, slim_char *in_internal_s, slim_int in_charset, slim_bool in_eod, slim_int *out_consume);
slim_int TContentParser_OffsetOfOutlineContent(TContentParser *self, slim_char *in_s);
slim_int TContentParser_SubstituteUnicode(TContentParser *self, slim_char *out_buf, slim_int in_code, slim_int in_to_chset, slim_int in_case);
slim_bool TContentParser_ParseReference(TContentParser *self, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int *out_code, slim_int in_case);
slim_int TContentParser_ResolveReference(TContentParser *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int in_to_chset, slim_int in_case);
slim_int TContentParser_FormatCDATA(TContentParser *self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_int in_to_charset, slim_int in_from_charset, slim_int in_case);
TxxMLElementInfo * TContentParser_FindElementInfoByX(TContentParser *self, TxxMLInfo *in_info, slim_char *in_s, slim_int in_len_or_id);
TxxMLAttrInfo * TContentParser_FindAttrInfoByX(TContentParser *self, TxxMLInfo *in_info, slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id);
TxxMLInfo * TContentParser_FindInfoByID(TContentParser *self, slim_int in_ml_id);
slim_bool TContentParser_FindInfoByX(TContentParser *self, slim_char *in_s, slim_int in_len, slim_bool in_namespace, TxxMLInfo **out_info);
slim_int TContentParser_StartPartialParse(TContentParser *self, slim_pix in_pix, slim_bool in_text_mode);
void TContentParser_EndPartialParse(TContentParser *self, slim_int in_err, slim_pix *out_partial_root_pix);
slim_int TContentParser_ParseScript(TContentParser *self, slim_pix in_page_script_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);
slim_bool TContentParser_Write(TContentParser *self, void *in_data, slim_int in_len);
void TContentParser_SetDocTypeMode(TContentParser *self, slim_int in_override_mode, slim_int in_auto_mode);
void ContentParser_Initialize(TContentParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time);
void ContentParser_Finalize(TContentParserClass *in_class);

/* slim_netdoc.c */

void NetDoc_Initialize(TNetDocClass *in_class, TNetDoc *in_netdoc_storage, slim_int in_max_netdocs, TBrowser *in_browser, TPageOutlineClass *in_outline_class, TContentClass *in_content_class, TContentDeterminerClass *in_determiner_class);
void NetDoc_Finalize(TNetDocClass *in_class);
void TNetDoc_Initialize(TNetDoc *in_obj, TNetDocClass *in_class, TNetDoc *in_parent);
TNetDoc * NetDoc_New(TNetDocClass *in_class, TNetDoc *in_parent);
void TNetDoc_Finalize(TNetDoc *self);
void TNetDoc_Delete(TNetDoc *self);
slim_bool TNetDoc_Start(TNetDoc *self, TContent in_content, TNetDocEvaluator *in_evaluator);
slim_bool TNetDoc_RestartProcessor(TNetDoc *self, slim_bool in_reset_i18_conv_param);
void TNetDoc_Tidy(TNetDoc *self);
void TNetDoc_TidyForRestart(TNetDoc *self);
void TNetDoc_SetI18NConvParam(TNetDoc *self, TI18NConverter *in_conv);
slim_int TNetDoc_RewindNode(TNetDoc *self, slim_pix in_rewind_pix, slim_int in_rewind_dir);
slim_int TNetDoc_PartialProgress(TNetDoc *self);
slim_int TNetDoc_Progress(TNetDoc *self, slim_int *inout_sleep);
void TNetDoc_Abort(TNetDoc *self);
slim_int TNetDoc_NewPageThread(TNetDoc *self, slim_pix in_page_script_pix);
slim_int TNetDoc_NewPageThreadInInterrupt(TNetDoc *self, slim_pix in_page_script_pix, slim_pix in_cur_event);
slim_bool TNetDoc_EndScript(TNetDoc *self);
void TNetDoc_TidyScript(TNetDoc *self);
void TNetDoc_TidyInterruptScript(TNetDoc *self, slim_pix in_thread_pix);
slim_int TNetDoc_FindThread(TNetDoc *self, slim_opaque in_thread);
slim_int TNetDoc_DocumentWrite(TNetDoc *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_opaque in_thread, TURLString in_url, slim_bool in_same_netdoc);
slim_int TNetDoc_DocumentWriteProgress(TNetDoc *self, slim_opaque in_thread);
slim_int TNetDoc_OpenDocumentWrite(TNetDoc *self, slim_opaque in_thread, slim_int in_mime_type);
slim_int TNetDoc_CloseDocumentWrite(TNetDoc *self, slim_opaque in_thread, TContent *out_content);
slim_int NetDoc_DetermineTypeX(TNetDocClass *in_class, slim_byte *in_data, slim_int in_date_len, slim_char *in_fname, slim_int in_fname_len, slim_int in_content_type, slim_int in_req_type, slim_int in_flag);
slim_int TNetDoc_CalcOffsetBytes(TNetDoc *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_offset, slim_int *out_offset_bytes);
slim_int TNetDoc_CalcOffsetBytesCountBytes(TNetDoc *self, slim_pix in_pix, slim_int in_offset, slim_int in_count, slim_int *out_offset_bytes, slim_int *out_count_bytes);
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
void TNetDoc_IgnoreVirus(TNetDoc *self, slim_int in_method);
#endif
slim_bool TNetDoc_StartMetainfoPool(TNetDoc *self);
void TNetDoc_TidyMetainfoPool(TNetDoc *self);
slim_bool TNetDoc_IsChainedNode(TNetDoc *self, slim_pix in_pix);
slim_int TNetDoc_DoChainChildBefore(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
slim_int TNetDoc_DoUnchainTreeX(TNetDoc *self, slim_pix in_start_pix, slim_pix in_end_pix, slim_bool in_notify_depot);
slim_int TNetDoc_DoUnchainTree(TNetDoc *self, slim_pix in_start_pix, slim_pix in_end_pix);
void TNetDoc_NotifyUnchainPageDepot(TNetDoc *self, slim_pix in_start_pix, slim_pix in_end_pix);
void TNetDoc_RequestDeleteTree(TNetDoc *self, slim_pix in_pix);
slim_int TNetDoc_DoDeleteTree(TNetDoc *self, slim_pix in_pix);
void TNetDoc_DeleteUnusedNodes(TNetDoc *self);
slim_int TNetDoc_DoReplaceTree(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_start_pix, slim_pix in_end_pix, slim_pix in_old_start_pix, slim_pix in_old_end_pix);
slim_int TNetDoc_DoReplaceElement(TNetDoc *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_start_pix, slim_pix in_end_pix);
slim_int TNetDoc_CreateElement(TNetDoc *self, slim_char *in_tag, slim_int in_len, slim_int in_charset, slim_pix *out_pix);
slim_int TNetDoc_CreateElementNS(TNetDoc *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_int in_charset, slim_pix *out_pix);
slim_pix TNetDoc_CreateTextNode(TNetDoc *self, slim_char *in_text, slim_int in_len, slim_int in_flag);
slim_pix TNetDoc_CreateComment(TNetDoc *self, slim_char *in_text, slim_int in_len);
slim_pix TNetDoc_CreateCDATASection(TNetDoc *self, slim_char *in_text, slim_int in_len);
slim_int TNetDoc_CreateProcessingInstruction(TNetDoc *self, slim_char *in_target_text, slim_int in_target_len, slim_char *in_data_text, slim_int in_data_len, slim_pix *out_pix);
slim_int TNetDoc_ImportNodeX(TNetDoc *self, TNetDoc *in_src_netdoc, slim_pix in_pix, slim_bool in_deep, slim_pix *out_pix, TNetDoc_RegisterScriptListenerProc in_register_proc);
slim_int TNetDoc_CheckInsertBefore(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_CheckRemoveChild(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_CheckReplaceChild(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_InsertBeforeNode(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_RemoveChildNode(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_ReplaceChildNode(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_ReplaceElement(TNetDoc *self, slim_pix in_pix, slim_char *in_s, slim_int in_len, slim_int in_replace_type, slim_bool in_text_mode, slim_opaque in_requester, TInvokerInfo *in_invoker);
slim_int TNetDoc_InsertElement(TNetDoc *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
slim_bool TNetDoc_AppendAttributeNS(TNetDoc *self, slim_pix in_outline_pix, slim_pix in_attr_pix, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, TOutlineNameID *in_nameid, slim_char *in_value_s, slim_int in_value_len, slim_int in_flag);
slim_int TNetDoc_SetElementAttributeNS(TNetDoc *self, slim_pix in_outline_pix, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_char *in_value_s, slim_int in_value_len, TInvokerInfo *in_invoker);
slim_int TNetDoc_RemoveElemAttrNS(TNetDoc *self, slim_pix in_outline_pix, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, TInvokerInfo *in_invoker);
slim_int TNetDoc_ModifyPIData(TNetDoc *self, slim_pix in_pix, slim_char *in_data, slim_int in_len);
slim_int TNetDoc_ModifyTextData(TNetDoc *self, slim_pix in_pix, slim_char *in_data, slim_int in_len, TInvokerInfo *in_invoker);
slim_int TNetDoc_TryAppendTextData(TNetDoc *self, slim_pix in_pix, slim_char *in_s, slim_int in_len, slim_int in_flag);
slim_int TNetDoc_SplitText(TNetDoc *self, slim_pix in_pix, slim_int in_offset, slim_pix *out_pix, TInvokerInfo *in_invoker);
slim_int TNetDoc_Normalize(TNetDoc *self, slim_pix in_pix, TInvokerInfo *in_invoker);
slim_bool TNetDoc_IsRequestingReplaceElement(TNetDoc *self, slim_opaque in_requester);
slim_bool TNetDoc_IsWaitForMutation(TNetDoc *self, slim_pix in_pix);
slim_bool TNetDoc_IsWaitForFormat(TNetDoc *self, slim_pix in_pix);
slim_int TNetDoc_QueryUnchain(TNetDoc *self, TInvokerInfo *in_invoker, slim_pix in_pix);
slim_int TNetDoc_NotifyUnchain(TNetDoc *self, slim_pix in_pix, slim_bool in_notify_depot);
slim_int TNetDoc_MakeXMLBaseURL(TNetDoc *self, TURLSchemeInfoClass *in_scheme_class, slim_pix in_elem_pix, slim_int in_dest_charset, TURLString *out_url, slim_int *out_scheme_id);
slim_int TNetDoc_MakeResolvedURLByXMLBase(TNetDoc *self, TURLSchemeInfoClass *in_scheme_class, slim_pix in_elem_pix, slim_char *in_s, slim_int in_len, slim_int in_src_charset, slim_int in_dest_charset, TURLString *out_url, slim_int *out_scheme_id);
slim_bool TNetDoc_OutlineEventTarget(TNetDoc *self, slim_pix in_outline_pix, TPageDepot **out_depot, slim_pix *out_event_target_pix);
void TNetDoc_FindOutlineEventTarget(TNetDoc *self, slim_pix in_outline_pix, TPageDepot **out_depot, slim_pix *out_event_target_pix);

/* slim_netdoc_chain.c */

void NetDocChain_Initialize(TNetDocChainClass *in_class, TNetDocClass *in_netdoc_class);
void NetDocChain_Finalize(TNetDocChainClass *in_class);
void TNetDocChain_Initialize(TNetDocChain *in_obj, TNetDocChainClass *in_class);
void TNetDocChain_Finalize(TNetDocChain *self);
slim_bool TNetDocChain_Start(TNetDocChain *self, TContent in_content, TNetDocEvaluator *in_evaluator);
slim_bool TNetDocChain_RestartProcessor(TNetDocChain *self, slim_bool in_reset_i18_conv_param);
void TNetDocChain_SetI18NConvParam(TNetDocChain *self, TI18NConverter *in_conv);
void TNetDocChain_Tidy(TNetDocChain *self);
void TNetDocChain_TidyForRestart(TNetDocChain *self);
slim_int TNetDocChain_Progress(TNetDocChain *self, slim_int *inout_sleep);
void TNetDocChain_Abort(TNetDocChain *self);

/* slim_outline.c */

SLIM_ROM TOutlineItemType * TOutlineItemTypeByID(slim_int in_type_id, slim_int in_var_flag);
slim_bool TOutlineNameID_IsAvailable(TOutlineNameID *self);
slim_bool TOutlineNameID_Lock(TOutlineNameID *self, slim_bool in_element, slim_split_ss *out_name);
void TOutlineNameID_Unlock(TOutlineNameID *self, slim_bool in_element);
slim_int TOutlineNameID_CheckSpecialAttr(TOutlineNameID *self, TOutlineNameID *in_attr, slim_int *out_flag);
slim_int TOutlineNameID_AttrValInfo(TOutlineNameID *self, TOutlineNameID *in_attr, slim_char *in_attr_val, slim_int in_attr_val_len);
slim_bool TOutlineNameID_MatchByX(TOutlineNameID *self, slim_char *in_s, slim_int in_len_or_tkid, slim_int in_xxml_id, slim_bool in_element);
slim_bool TOutlineNameID_Equal(TOutlineNameID *self, TOutlineNameID *in_target, slim_bool in_element);
slim_bool TOutlineNameID_TK_Init(TOutlineNameID *self, TxxMLInfo *in_info, TToken *in_tk);
slim_bool TOutlineNameID_FS_Init(TOutlineNameID *self, TxxMLInfo *in_info, slim_char *in_name, slim_int in_len);
slim_bool TOutlineNameID_Copy(TOutlineNameID *self, TOutlineNameID *in_src);
void TOutlineNameID_Tidy(TOutlineNameID *self);
void TOutlineAttrItem_Tidy(TOutlineAttrItem *self, TPageOutline *in_outline);
slim_bool TOutlineAttrItem_Replace(TOutlineAttrItem *self, TPageOutline *in_outline, slim_char *in_value_s, slim_int in_value_len);
slim_bool TOutlineAttrItem_ReplaceNS(TOutlineAttrItem *self, TPageOutline *in_outline, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_char *in_value_s, slim_int in_value_len);
slim_bool TOutlineAttributes_AppendItemX(TOutlineAttributes *self, TPageOutline *in_outline, TOutlineNameID *in_nameid, slim_opaque in_val, slim_int in_len, slim_bool in_offlen, slim_int in_flag);
slim_bool TOutlineAttributes_AppendItemNS(TOutlineAttributes *self, TPageOutline *in_outline, TOutlineNameID *in_nameid, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_char *in_value_s, slim_int in_value_len, slim_int in_flag);
void TOutlineAttributes_Initialize(TOutlineAttributes *self);
void TOutlineAttributes_Finalize(TOutlineAttributes *self, TPageOutline *in_outline);
slim_bool TOutlineAttributesWriter_Start(TOutlineAttributesWriter *self, TPageOutline *in_outline);
void TOutlineAttributesWriter_End(TOutlineAttributesWriter *self, slim_pix *out_pix);
slim_bool TOutlineAttributesWriter_AppendItemX(TOutlineAttributesWriter *self, TOutlineNameID *in_nameid, slim_opaque in_val, slim_int in_len, slim_bool in_offlen, slim_int in_flag);
slim_bool TOutlineAttributesWriter_AppendItemNS(TOutlineAttributesWriter *self, TOutlineNameID *in_nameid, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_char *in_value_s, slim_int in_value_len, slim_int in_flag);
slim_bool TOutlineAttributesReader_Start(TOutlineAttributesReader *self, TPageOutline *in_outline, slim_pix in_attr_pix);
void TOutlineAttributesReader_End(TOutlineAttributesReader *self);
slim_bool TOutlineAttributesReader_Next(TOutlineAttributesReader *self, TOutlineNameID **out_nameid, slim_char **out_val, slim_int *out_len);
void TOutlineAttributesReader_CurrentURIAndPrefix(TOutlineAttributesReader *self, TFixedString *out_uri, TFixedString *out_prefix);
slim_pix TPageOutline_NewRoot(TPageOutline *self);
slim_pix TPageOutline_NewElementX(TPageOutline *self, TOutlineNameID *in_nameid, slim_pix in_attr, slim_int in_offset, slim_int in_variant_flag);
slim_pix TPageOutline_NewSimpleElement(TPageOutline *self, TOutlineNameID *in_nameid, slim_pix in_attr, slim_int in_input_offset);
void TOutlineItem_SimpleElement_Tidy(TOutlineItem_SimpleElement *self, TPageOutline *in_outline);
slim_pix TPageOutline_AppendElement(TPageOutline *self, slim_pix in_parent_pix, TOutlineNameID *in_nameid, slim_pix in_attr_pix, slim_int in_offset);
TFixedString TPageOutline_PrefixInfoPrefix(TPageOutline *self, slim_pix in_prefix_pix);
void TPageOutline_ElementURIAndPrefix(TPageOutline *self, slim_pix in_pix, TFixedString *out_uri, TFixedString *out_prefix);
slim_pix TPageOutline_AppendXMLElement(TPageOutline *self, slim_pix in_parent_pix, TOutlineNameID *in_nameid, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_pix in_attr_pix, slim_int in_offset);
slim_pix TPageOutline_NewOutlineAttributes(TPageOutline *self);
void TPageOutline_DeleteAttributes(TPageOutline *self, slim_pix in_attr_pix);
slim_pix TPageOutline_NewText(TPageOutline *self, slim_int in_off, slim_int in_len, slim_int in_input_offset);
void PageOutline_Initialize(TPageOutlineClass *in_class, TxxMLSchemaStore *in_schema_store);
void PageOutline_Finalize(TPageOutlineClass *in_class);
void TPageOutline_Initialize(TPageOutline *in_obj, TPageOutlineClass *in_class );
void TPageOutline_Finalize(TPageOutline *self);
slim_bool TPageOutline_Start(TPageOutline *self, PageOutline_ItemSizeProc in_itemsize_proc );
void TPageOutline_DeleteNode(TPageOutline *self, slim_pix in_pix);
void TPageOutline_Tidy(TPageOutline *self);
slim_bool TPageOutline_Restart(TPageOutline *self);
slim_pix TPageOutline_OpenDocument(TPageOutline *self, slim_int in_mimetype);
void TPageOutline_CloseDocument(TPageOutline *self);
slim_int TPageOutline_SetDocType(TPageOutline *self, slim_split_ss *in_name, slim_split_ss *in_pubid, slim_split_ss *in_sysid);
#ifdef SLIM_CONFIG_DEBUG
void TPageOutline_DumpContentStringFreeList(TPageOutline *self);
#endif
slim_bool TPageOutline_WriteContentStringX(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int *out_off, slim_int *out_len);
slim_bool TPageOutline_ImportContentStringByOfflen(TPageOutline *self, TPageOutline *in_src_outline, slim_int in_off, slim_int in_len, slim_int *out_off, slim_int *out_len);
void TPageOutline_FreeContentString(TPageOutline *self, slim_int in_off, slim_int in_len);
slim_pix TPageOutline_NewTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset);
slim_pix TPageOutline_NewNBSPTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset);
slim_pix TPageOutline_NewSHYTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset);
slim_pix TPageOutline_AppendText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset);
slim_pix TPageOutline_AppendNBSPText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_input_offset);
slim_pix TPageOutline_AppendSHYText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_input_offset);
slim_pix TPageOutline_AppendComment(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_input_offset);
slim_pix TPageOutline_AppendCDATASection(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset);
slim_pix TPageOutline_AppendPI(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_target_s, slim_int in_target_len, slim_char *in_data_s, slim_int in_data_len, slim_int in_input_offset);
void TPageOutline_ModifyText(TPageOutline *self, slim_pix in_text_pix, slim_int in_new_off, slim_int in_new_len, slim_int *out_old_off, slim_int *out_old_len);
void TPageOutline_ModifyPIData(TPageOutline *self, slim_pix in_text_pix, slim_int in_new_off, slim_int in_new_len, slim_int *out_old_off, slim_int *out_old_len);
slim_int TPageOutline_ItemTypeID(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_ElementAttrPix(TPageOutline *self, slim_pix in_elem_pix);
slim_int TPageOutline_CatTextChildren(TPageOutline *self, slim_pix in_pix, TString *out_str, slim_int *out_len, slim_int in_flag);
void TPageOutline_NormalizeTextChildren(TPageOutline *self, slim_pix in_pix);
slim_bool TPageOutline_FindElementByX(TPageOutline *self, slim_pix in_pix, slim_char *in_s, slim_int in_len_or_tkid, slim_int in_xxml_id, slim_pix *out_pix, slim_bool in_ancestor );
slim_bool TPageOutline_FindAttributeByX(TPageOutline *self, slim_pix in_attr_pix, slim_char *in_attr_name, slim_int in_attr_name_len_or_tkid, slim_int in_xxml_id, slim_int *out_off, slim_int *out_len, TOutlineItem *in_elem, slim_char *in_cont_str, slim_int *out_attr_val_info);
slim_pix TPageOutline_FindAttribute(TPageOutline *self, slim_pix in_attr_pix, slim_char *in_name_s, slim_int in_name_len, slim_int *out_off, slim_int *out_len);
slim_pix TPageOutline_FindAttributeNS(TPageOutline *self, slim_pix in_attr_pix, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_int *out_off, slim_int *out_len);
slim_bool TPageOutline_FindSpecialAttribute(TPageOutline *self, slim_int in_kind, TOutlineNameID *in_elem, slim_pix *inout_attr_pix, slim_int *out_off, slim_int *out_len, slim_int *out_ml_attr_ex_flag, slim_int *out_attrs_flag);
slim_bool TPageOutline_FindElementAttributeByX(TPageOutline *self, slim_pix in_elem_pix, slim_char *in_s, slim_int in_len_or_tkid, slim_int in_xxml_id, slim_int *out_off, slim_int *out_len);
slim_bool TPageOutline_FindElemAttrNS(TPageOutline *self, slim_pix in_elem_pix, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_int *out_off, slim_int *out_len);
slim_bool TPageOutline_FindElemSpecialAttr(TPageOutline *self, slim_pix in_elem_pix, slim_int in_kind, slim_pix *inout_attr_pix, slim_int *out_off, slim_int *out_len, slim_int *out_ml_attr_ex_flag, slim_int *out_attrs_flag);
slim_bool TPageOutline_AppendAttributeNS(TPageOutline *self, slim_pix in_elem_pix, slim_pix in_last_attr_pix, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, TOutlineNameID *in_nameid, slim_char *in_value_s, slim_int in_value_len, slim_int in_flag);
slim_bool TPageOutline_MergeElementAttribute(TPageOutline *self, slim_pix in_elem_pix, slim_pix in_attr_pix);
TString TPageOutline_AttributesToString(TPageOutline *self, slim_pix in_attr_pix);
slim_int TPageOutline_ElemAttrsLength(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_ImportElement(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_elem_pix);
slim_pix TPageOutline_ImportSimpleElement(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_elem_pix);
slim_pix TPageOutline_ImportTextNode(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix);
slim_pix TPageOutline_ImportComment(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix);
slim_pix TPageOutline_ImportCDATASection(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix);
slim_pix TPageOutline_ImportPI(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_src_pix);
slim_int TPageOutline_ImportNode(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix, slim_pix *out_pix);
slim_bool TOutlineNodeList_Append(TOutlineNodeList *self, slim_pix in_node_pix);
slim_bool TOutlineNodeList_Initialize(TOutlineNodeList *self, TPageOutline *in_outline);
void TOutlineNodeList_Finalize(TOutlineNodeList *self);
TOutlineNodeList * OutlineNodeList_New(TPageOutline *in_outline);
slim_bool TPageOutline_IsAncestorOf(TPageOutline *self, slim_pix in_ancestor_pix, slim_pix in_descendant_pix);
slim_int TPageOutline_CompareDocumentPosition(TPageOutline *self, slim_pix in_this_pix, slim_int in_this_attr_hash, slim_pix in_element_pix, slim_int in_element_attr_hash);
slim_bool TPageOutline_IsPrecedingSiblingOf(TPageOutline *self, slim_pix in_preceding_pix, slim_pix in_following_pix);
slim_bool TPageOutline_IsDescendantOf(TPageOutline *self, slim_pix in_pix, slim_pix in_ancestor1_pix, slim_pix in_ancestor2_pix);
slim_bool TPageOutline_IsLeafNode(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_FindAncestorByElement(TPageOutline *self, slim_pix in_pix, slim_pix in_element_pix);
slim_bool TPageOutline_CheckInsertBefore(TPageOutline *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
slim_bool TPageOutline_CheckRemoveChild(TPageOutline *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
slim_int TPageOutline_CheckReplaceChild(TPageOutline *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix);
void TPageOutline_Unreadable(TPageOutline *self, slim_pix *out_pix, slim_int *out_dir);
void TPageOutline_Readable(TPageOutline *self, slim_pix *out_pix, slim_int *out_dir);
slim_bool TPageOutline_IsDOMUnreadableNode(TPageOutline *self, slim_pix in_pix);
slim_bool TPageOutline_IsDOMReadableNode(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_DOMFirstChild(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_DOMLastChild(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_DOMNextItem(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_DOMPrevItem(TPageOutline *self, slim_pix in_pix);
void TPageOutline_PrepareAppendChild(TPageOutline *self, slim_pix in_pix, slim_pix *out_pix, slim_pix *out_before_this);
slim_pix TPageOutline_FindGroupedElemListByFS(TPageOutline *self, THash *in_hash, TFixedString in_fs);
slim_pix TPageOutline_FindGroupedElemListBySS(TPageOutline *self, THash *in_hash, slim_split_ss *in_ss);
slim_pix TPageOutline_FindGroupedElemInfo(TPageOutline *self, slim_pix in_list_pix, slim_bool in_sensitive_list, slim_pix in_start_info_pix, slim_int in_src, slim_int in_ml_attr_ex_flag, slim_pix *out_elem_pix);
slim_pix TPageOutline_FindGroupedElemInfo2(TPageOutline *self, slim_pix in_list_pix, slim_bool in_sensitive_list, slim_pix in_start_info_pix, slim_pix in_elem_pix, slim_int in_elem_gen, slim_int in_method, slim_int in_src, slim_int in_ml_attr_ex_flag, slim_pix *out_elem_pix);
slim_bool TPageOutline_RegisterGroupedElem(TPageOutline *self, TCDATAFormatter *in_cdata_formatter, slim_pix in_elem_pix, slim_int in_kinds);
slim_bool TPageOutline_UnregisterGroupedElem(TPageOutline *self, TCDATAFormatter *in_cdata_formatter, slim_pix in_elem_pix, slim_int in_kinds);
#ifdef SLIM_CONFIG_DEBUG
void TPageOultine_DebugDumpAttr(TPageOutline *self, slim_pix in_attr_pix);
void TPageOultine_DebugDumpElemAttr(TPageOutline *self, slim_pix in_pix);
void TPageOutline_DebugDump(TPageOutline *self);
#endif

/* slim_outline_debug.c */

#ifdef SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE
void TPageOutline_DebugDumpTree(TPageOutline *self, slim_pix in_pix, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux);
void TPageOutline_DebugDumpGroupedElementTree(TPageOutline *self, PageOutline_DebugDumpTreeProc in_write_proc, slim_opaque in_aux);
#endif /* SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE */

/* slim_outline_html.c */

slim_bool THTMLInfo_LockElement(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name);
slim_bool THTMLInfo_LockAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name);
void THTMLInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item);
TToken * THTMLInfo_GetHTMLElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name);
TToken * THTMLInfo_GetHTMLAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name);
slim_int THTMLInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item, TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item, slim_int *out_ex_flag);
slim_int THTMLInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item, TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item, slim_char *in_attr_val, slim_int in_attr_val_len);
void HTMLInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
void XHTMLInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
THTMLElementInfo * TOutlineNameID_ToHTMLElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
THTMLElementInfo * TOutlineItem_GetHTMLElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
slim_pix TPageOutline_NewHTMLElement(TPageOutline *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset);
slim_pix TPageOutline_NewHTMLImplicitElement(TPageOutline *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset);
slim_pix TPageOutline_NewHTMLLeafElement(TPageOutline *self, THTMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset);
THTMLAttrInfo * TOutlineNameID_ToHTMLAttrInfo(TOutlineNameID *self);
slim_bool TOutlineAttributes_AppendHTMLItem(TOutlineAttributes *self, TPageOutline *in_outline, THTMLAttrInfo *in_info, slim_char *in_s, slim_int in_len);
slim_pix TPageOutline_FindHTMLElement(TPageOutline *self);
slim_pix TPageOutline_FindHTMLHeadElement(TPageOutline *self);
slim_pix TPageOutline_FindHTMLBodyElement(TPageOutline *self);
slim_pix TPageOutline_FindHTMLFrameSetElement(TPageOutline *self);
slim_pix TPageOutline_FindHTMLForm(TPageOutline *self, slim_pix in_node_pix);
slim_pix TPageOutline_TraverseRootPix(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_FindHTMLEndFormX(TPageOutline *self, slim_pix in_form_pix);
slim_pix TPageOutline_FindHTMLEndForm(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_HTMLFormLastChild(TPageOutline *self, slim_pix in_pix);
void TPageOutline_PrepareHTMLAppendChild(TPageOutline *self, slim_pix in_pix, slim_pix *out_pix, slim_pix *out_before_this);
slim_bool TPageOutline_SerializeSS(TPageOutline *self, slim_char *in_s, slim_int in_len, TString in_str, TStringFormatCookie *in_cookie, slim_bool in_text_asis);
slim_bool TPageOutline_SerializeText(TPageOutline *self, TOutlineItem *in_item, TString in_str, TStringFormatCookie *in_cookie, slim_bool in_text_asis);
slim_bool TPageOutline_SerializeHTMLAttribute(TPageOutline *self, slim_pix attr_pix, TString in_str, TStringFormatCookie *in_cookie);
slim_bool TPageOutline_SerializeHTMLElement(TPageOutline *self, TOutlineItem *in_item, TString in_str, TStringFormatCookie *in_cookie, slim_int in_dir, slim_bool in_has_child, slim_bool in_xml);
slim_int TPageOutline_MakeSerializedHTMLString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix, slim_int in_flag, TString *out_string);
slim_bool TPageOutline_HTMLAttrIsModifiable(TPageOutline *self, slim_pix in_outline_pix, THTMLElementInfo *in_element_info, THTMLAttrInfo *in_attr_info);
void TPageOutline_SetDocTypeMode(TPageOutline *self, slim_bool in_full_standards, slim_bool in_quirks);
slim_bool TPageOutline_CheckHTMLScriptType(TPageOutline *self, slim_pix in_pix);
slim_int THTMLElementInfo_AttrInfoAcceptEventType(THTMLElementInfo *self, THTMLAttrInfo *in_attr_info);

/* slim_outline_xml.c */

slim_int slim_check_xml_special_attr(TToken *in_token, slim_int *out_ex_flag);
slim_int slim_xml_special_attr_val_info(TToken *in_token);
void XMLSpecialAttrsInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TXMLAttrInfo * TOutlineNameID_ToXMLAttrInfo(TOutlineNameID *self);
void XMLNSInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
slim_bool TPageOutline_SerializePINode(TPageOutline *self, slim_pix in_outline_pix, TOutlineItem *in_item, TString in_str, TStringFormatCookie *in_cookie, slim_int in_flag);
slim_int TPageOutline_MakeSerializedXMLString(TPageOutline *self, slim_pix in_start_pix, slim_pix in_end_pix, slim_int in_flag, TString *out_string);

/* slim_parser_html.c */

TxxMLElementInfo * THTMLSchema_DefaultFindHTMLElementInfoByX(slim_char *in_s, slim_int in_len_or_id);
TxxMLElementInfo * THTMLSchema_DefaultFindDHTMLElementInfoByX(slim_char *in_s, slim_int in_len_or_id);
TxxMLAttrInfo * THTMLSchema_DefaultFindHTMLAttrInfoByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id);
TxxMLAttrInfo * THTMLSchema_DefaultFindDHTMLAttrInfoByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id);
void THTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TXHTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
slim_int THTMLURLExtractor_HandleURL(THTMLURLExtractor *self, slim_char *in_url, slim_int in_len, THTMLElementInfo *in_elem_info, THTMLAttrInfo *in_attr_info, slim_int in_type);
slim_int THTMLURLExtractor_OpenElement_Default(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info);
slim_int THTMLURLExtractor_CloseElement_Default(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info);
void HTMLURLExtractor_Initialize(THTMLURLExtractorClass *in_class, TTextHTMLParserClass *in_parser_class);
void HTMLURLExtractor_Finalize(THTMLURLExtractorClass *in_class);
slim_bool THTMLURLExtractor_Initialize(THTMLURLExtractor *self, THTMLURLExtractorClass *in_class, TContentParser *in_parser, HTMLURLExtractor_HandleURLProc in_proc, slim_opaque in_user_data);
void THTMLURLExtractor_Finalize(THTMLURLExtractor *self);
slim_int THTMLURLExtractor_Progress(THTMLURLExtractor *self);
slim_bool THTMLInclPreFetcher_Initialize(THTMLInclPreFetcher *self, THTMLURLExtractorClass *in_extractor_class, TContentParser *in_parser);
void THTMLInclPreFetcher_Finalize(THTMLInclPreFetcher *self);
slim_int THTMLInclPreFetcher_Progress(THTMLInclPreFetcher *self);
void THTMLInclPreFetcher_ReflectWindowSetting(THTMLInclPreFetcher *self, TBrowserWindow *in_window);
void THTMLAttrBuilder_RemoveItem(THTMLAttrBuilder *self, slim_int in_index);
slim_int THTMLAttrBuilder_AddItemByX(THTMLAttrBuilder *self, slim_char *in_s, slim_int in_len_or_tkid, slim_char *in_val, slim_int in_len);
slim_int THTMLAttrBuilder_FindItemByX(THTMLAttrBuilder *self, slim_char *in_s, slim_int in_len_or_tkid, slim_char **out_s, slim_int *out_len);
slim_int THTMLAttrBuilder_ReadAttrs(THTMLAttrBuilder *self, THTMLElementInfo *in_elem_info, slim_char *in_s, slim_int in_len, slim_int in_charset);
slim_int THTMLAttrBuilder_ReviseAttrs(THTMLAttrBuilder *self, THTMLElementInfo *in_info, slim_pix in_pix);
slim_bool THTMLAttrBuilder_BuildElementAttr(THTMLAttrBuilder *self, TPageOutline *in_outline, slim_pix *out_pix, slim_int *out_flag);
slim_bool THTMLAttrBuilder_Init(THTMLAttrBuilder *self, THTMLAttrBuilderClass *in_class, TxxMLSchema *in_defaultschema, slim_opaque in_userdata);
void THTMLAttrBuilder_TidyX(THTMLAttrBuilder *self, slim_bool in_reset);
void THTMLAttrBuilder_Reset(THTMLAttrBuilder *self);
void HTMLAttrBuilder_Initialize(THTMLAttrBuilderClass *in_class, TxxMLSchemaStore *in_store);
void HTMLAttrBuilder_Finalize(THTMLAttrBuilderClass *in_class);
slim_bool TTextHTMLParser_WriteOpenElement(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_char *in_s, slim_int in_len, slim_int in_offset);
slim_bool TTextHTMLParser_WriteOpenUnknownElement(TTextHTMLParser *self, slim_char *in_tagname_s, slim_int in_tagname_len, slim_char *in_s, slim_int in_len, slim_int in_offset);
void TTextHTMLParser_WriteCloseElement(TTextHTMLParser *self);
slim_int TTextHTMLParser_FindAncestorX(TTextHTMLParser *self, slim_opaque in_tk_or_flag, THTMLElementInfo **out_info, slim_int in_which);
slim_bool TTextHTMLParser_OpenBODY(TTextHTMLParser *self, slim_char *in_s, slim_int in_len, slim_int in_offset);
slim_int TTextHTMLParser_CalcLine(TTextHTMLParser *self);
slim_bool TTextHTMLParser_DoOpenElement(TTextHTMLParser *self, THTMLElementInfo *in_info, TxxMLToken *in_token, slim_char *in_s, slim_int in_len, slim_int in_offset, slim_int in_charset);
void slim_ss_chopwhite(slim_char **inout_s, slim_int *inout_len);
slim_int TTextHTMLParser_ParseScript(TContentParser *in_self, slim_pix in_page_script_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);
void TTextHTMLParser_EndSpeculativeParse(TTextHTMLParser *self, slim_pix in_mutation_pix);
void TTextHTMLParser_CloseElement(TTextHTMLParser *self, THTMLElementInfo *in_info, slim_pix in_pix);
void TTextHTMLParser_DepthClose(TTextHTMLParser *self, slim_int in_depth);
slim_int TTextHTMLParser_RewindOutlineFlag(TTextHTMLParser *self);
void TTextHTMLParser_InitCDATAFormatter(TContentParser *base);
void TTextHTMLParser_Tidy(TContentParser *in_self);
slim_bool TTextHTMLParser_Start(TContentParser *in_self, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart);
TxxMLSchema * TTextHTMLParser_SelectDefaultSchema(TContentParser *self, slim_int in_ml_id, TxxMLSchema *in_schema);
void TTextHTMLParser_TidyForRestart(TContentParser *in_self);
slim_int TTextHTMLParser_Progress(TContentParser *in_self);
slim_int TTextHTMLParser_InsertBeforeNode(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
slim_int TTextHTMLParser_ReplaceChildNode(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix);
slim_int TTextHTMLParser_RemoveChildNode(TContentParser *in_self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
slim_int TTextHTMLParser_ReplaceElement(TContentParser *in_self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_partial_root_pix, slim_opaque in_requester);
slim_int TTextHTMLParser_InsertElement(TContentParser *in_self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix);
slim_int TTextHTMLParser_QueryUnchain(TContentParser *in_self, TInvokerInfo *in_invoker, slim_pix in_pix);
slim_int TTextHTMLParser_NotifyUnchain(TContentParser *in_self, slim_pix in_pix);
void TextHTMLParser_Initialize(TTextHTMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, THTMLTokenizerClass *in_tokenizer_class);
void TextHTMLParser_Finalize(TTextHTMLParserClass *in_class);
slim_bool TTextHTMLParser_ParseReference(TCDATAFormatter *in_self, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int *out_code, slim_int in_flag);
slim_bool TTextHTMLParser_PeekNextToken(TTextHTMLParser *self, TxxMLToken *out_next_token);
slim_int TTextHTMLParser_HandleText(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandleStartTag(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandleEndTag(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandleCDSect(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandleDTD(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandleComment(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandlePI(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TTextHTMLParser_HandleReference(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int THTMLAttrBuilder_AddItemNSByX(THTMLAttrBuilder *self, TxxMLSchema *in_attr_schema, slim_char *in_s, slim_int in_len_or_tkid, slim_char *in_val, slim_int in_len);
slim_int THTMLAttrBuilder_FindItemNSByX(THTMLAttrBuilder *self, TxxMLSchema *in_attr_schema, slim_char *in_s, slim_int in_len_or_tkid, slim_char **out_s, slim_int *out_len);
slim_int THTMLAttrBuilder_ReadAttrsNS(THTMLAttrBuilder *self, TxxMLSchema *in_elem_schema, TxxMLElementInfo *in_elem_info, slim_char *in_s, slim_int in_len, slim_int in_charset, TTextHTMLParser *in_parser);
void THTMLTokenHandler_Initialize(THTMLTokenHandler *self, THTMLTokenHandlerClass *in_class);
void THTMLTokenHandler_Tidy(THTMLTokenHandler *self);
void HTMLTokenHandler_Initialize(THTMLTokenHandlerClass *in_class);
void HTMLTokenHandler_Finalize(THTMLTokenHandlerClass *in_class);
slim_int TTextHTMLParser_StartPartialParse(TContentParser *in_self, slim_pix in_parent_pix, slim_bool in_text_mode);
void TTextHTMLParser_EndPartialParse(TContentParser *in_self, slim_int in_err, slim_pix *out_partial_root_pix);
void ObjectAnyParser_Initialize(TObjectAnyParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, THTMLTokenizerClass *in_tokenizer_class);
void ObjectAnyParser_Finalize(TObjectAnyParserClass *in_class);

/* slim_parser_plastictext.c */

slim_bool TPlasticTextParser_AddAnchorText(TPlasticTextParser *self, slim_char *in_url, slim_int in_url_len, slim_char *in_text, slim_int in_text_len, slim_int in_offset);
slim_int TPTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data);
slim_bool PTextTokenHandler_AddProc(TPTextTokenHandlerClass *in_class, slim_int in_type, PlasticTextParser_HandleTokenProc in_proc);
slim_bool PTextTokenHandler_Initialize(TPTextTokenHandlerClass *in_class);
void PTextTokenHandler_Finalize(TPTextTokenHandlerClass *in_class);
void TPlasticTextParser_Tidy( TContentParser *base );
slim_bool TPlasticTextParser_Initialize( TContentParser *base, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline );
slim_bool PlasticTextParser_Initialize(TPlasticTextParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time);
void PlasticTextParser_Finalize(TPlasticTextParserClass *in_class);

/* slim_parser_ptext.c */

slim_bool TBrowser_PTextInitialize(TBrowser *self);
void TBrowser_PTextFinalize(TBrowser *self);

/* slim_parser_tinyhtml.c */

#ifdef SLIM_CONFIG_USE_TINYHTML
void TTinyHTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
TxxMLElementInfo * TTinyHTMLSchema_FindHTMLElementInfoByX(slim_char *in_s, slim_int in_len_or_id);
TxxMLAttrInfo * TTinyHTMLSchema_FindHTMLAttrInfoByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id);
void TTinyXHTMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TinyHTMLParser_Initialize(TTinyHTMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, THTMLTokenizerClass *in_tokenizer_class);
void TinyHTMLParser_Finalize(TTinyHTMLParserClass *in_class);
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
slim_int HybridHTMLParser_SelectBrowsingMode(TBrowserPane *in_pane);
slim_bool HybridHTMLParser_CheckChangeBrowsingMode(TPageDepot *in_depot);
#endif /* SLIM_CONFIG_USE_RAPID_RENDERING */
slim_bool HybridHTMLParser_Start(TContentParser *base, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline, slim_bool in_restart);
void HybridHTMLParser_Initialize(THybridHTMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextHTMLParserClass *in_parser_class, TTinyHTMLParserClass *in_tiny_parser_class);
void HybridHTMLParser_Finalize(THybridHTMLParserClass *in_class);
void TBrowserPane_SelectBrowsingMode(TBrowserPane *self);
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
void TPageDepot_CheckChangeBrowsingMode(TPageDepot *self);
void TBrowserWindow_ChangeBrowsingMode(TBrowserWindow *self);
void TBrowserWindow_CheckChangeBrowsingMode(TBrowserWindow *self);
#endif /* SLIM_CONFIG_USE_RAPID_RENDERING */
#endif /* SLIM_CONFIG_USE_TINYHTML */

/* slim_parser_viewercontent.c */

TContentParserClass * ViewerContentParser_FindParserClass(TViewerContentParserClass *in_class, slim_int in_mimetype, slim_int *out_index);
slim_bool ViewerContentParser_RegisterParserClass(TViewerContentParserClass *in_class, slim_int in_mimetype, TContentParserClass *in_parserclass, slim_int in_instancesize, TContentParserClass **out_prevclass);
void ViewerContentParser_Initialize(TViewerContentParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time);
void ViewerContentParser_Finalize(TViewerContentParserClass *in_class);

/* slim_xmlcontent_parser.c */

void TXMLSpecialAttrsSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TXMLNSSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
#ifdef SLIM_CONFIG_USE_XML
slim_pix TPageOutline_AppendRawText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len);
slim_int TXMLContentParser_StartXMLText(TXMLContentParser *self);
slim_int TXMLContentParser_EndXMLText(TXMLContentParser *self);
slim_int TXMLContentParser_ResolveReference(TCDATAFormatter *in_self, slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_bool in_has_semicolon, slim_int in_to_chset, slim_int in_flag);
slim_bool TXMLContentParser_Initialize(TContentParser *in_self, TContentParserClass *in_class, TContent in_content, slim_int in_default_schema_id);
slim_bool TXMLContentParser_OpenDocument(TXMLContentParser *self, slim_int in_mimetype);
void TXMLContentParser_Tidy(TContentParser *in_self);
slim_bool TXMLContentParser_Restart(TXMLContentParser *self);
void XMLContentParser_Initialize(TXMLContentParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextXMLReaderClass *in_textxmlreader);
void XMLContentParser_Finalize(TXMLContentParserClass *in_class);
#endif /* SLIM_CONFIG_USE_XML */

/* slim_xxmlschema.c */

void TxxMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id, slim_int in_ml_id, xxMLSchema_FindElementByXProc in_findelem, xxMLSchema_FindAttributeByXProc in_findattr, xxMLSchema_IsKnownXProc in_namespace, xxMLSchema_IsKnownXProc in_public);
void TxxMLInfo_Initialize(TxxMLInfo *self, slim_int in_ml_id, slim_int in_flag, xxMLInfo_GetItemTokenProc in_eleminfo, xxMLInfo_LockItemSSProc in_lockelem, xxMLInfo_UnlockItemSSProc in_unlockelem, xxMLInfo_GetItemTokenProc in_attrinfo, xxMLInfo_LockItemSSProc in_lockattr, xxMLInfo_UnlockItemSSProc in_unlockattr, xxMLInfo_CheckSpecialAttrProc in_specialattr, xxMLInfo_AttrValInfoProc in_attrvalinfo, TxxMLSchema *in_default_schema);
TxxMLSchema * TxxMLSchemaStore_FindSchemaByX(TxxMLSchemaStore *self, slim_char *in_s, slim_int in_id_or_len, slim_int in_case);
TToken * TxxMLSchemaStore_FindTokenByX(TxxMLSchemaStore *self, slim_char *in_s, slim_int in_len, slim_bool in_element);
TxxMLSchema * TxxMLSchemaStore_RegisterSchema(TxxMLSchemaStore *self, TxxMLSchema *in_schema);
void TxxMLSchemaStore_RegisterInfo(TxxMLSchemaStore *self, TxxMLInfo *in_info);
void TxxMLSchemaStore_Initialize(TxxMLSchemaStore *self);
void TxxMLSchemaStore_Finalize(TxxMLSchemaStore *self);

/* slim_www_util.c */

void TFrameSetInfo_Tidy(TFrameSetInfo *self, slim_bool in_new);
void TFrameSetInfo_Move(TFrameSetInfo *in_dest, TFrameSetInfo *in_src);
slim_bool TFrameSetInfo_Duplicate(TFrameSetInfo *in_dest, TFrameSetInfo *in_src);
TFrameSetSchema * TFrameSetInfo_MakeFrameSetSchema(TFrameSetInfo *self);
slim_int slim_www_ss_atoi(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len);
slim_int slim_www_ss_atoui(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len);
slim_bool slim_www_read_width_height(slim_char *in_s, slim_int in_len, slim_bool in_ignore_asterisk, slim_int *out_n, slim_bool *out_percent);
slim_int slim_www_adjust_coord(slim_int in_a, slim_int in_b, slim_int in_x);
slim_int slim_www_adjust_coord2(slim_int in_a, slim_int in_b, slim_int in_x);
TColor slim_www_read_html_color(slim_char *in_s, slim_int in_len);
slim_bool slim_www_get_html_attr(slim_char *in_s, slim_int in_len, slim_char *in_name, slim_split_ss *out_ss);
void slim_www_split_html_attr_first(slim_char *in_s, slim_int in_len, slim_split_ss *out_ss);
slim_bool slim_www_split_html_attr_next(slim_split_ss *inout_ss);
TFixedString slim_www_make_html_cdata_fstring(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case);
TString slim_www_make_html_cdata_string(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case);
slim_char * slim_www_make_html_cdata_memory(slim_char *in_s, slim_int in_len, TBrowserPane *in_pane, slim_int in_to_chset, slim_int in_from_chset, slim_int in_case);
slim_int slim_www_make_html_url(TURLString in_base, slim_char *in_s, slim_int in_len, slim_int in_chset, TURLSchemeInfoClass *in_scheme_class, TBrowserPane *in_pane, TURLString *out_url, slim_int *out_charset);
slim_int slim_www_make_html_url_nocdata(TURLString in_base, slim_char *in_s, slim_int in_len, slim_int in_chset, slim_int in_to_chset, TURLSchemeInfoClass *in_scheme_class, TURLString *out_url, slim_int *out_charset);
slim_int slim_www_read_html_input_type(slim_char *in_s, slim_int in_len);
slim_int slim_www_read_html_scrolling(slim_char *in_s, slim_int in_len);
slim_bool slim_www_read_html_yesno01(slim_char *in_s, slim_int in_len);
slim_int slim_www_read_html_media(TPageDepot *in_depot, slim_char *in_s, slim_int in_len);
slim_int FrameSetSchema_StructSize(slim_int in_cols, slim_int in_rows);
slim_int slim_www_parse_html_rows_cols(slim_char *in_s, slim_int in_len, slim_int *out_size, slim_int *out_size_unit);
slim_int slim_www_minimum_input_len(slim_char *in_format, slim_int in_format_len);
slim_bool slim_www_check_input_format(TString in_value, slim_char *in_format, slim_int in_format_len, slim_int in_charset);
slim_bool slim_www_parse_refresh(slim_split_ss *in_ss, slim_int *out_interval, slim_split_ss *out_url);
slim_bool slim_www_check_script_type(slim_char *in_s, slim_int in_len, slim_bool in_type);
slim_bool slim_www_register_script_listener(TNetDoc *in_netdoc, slim_pix in_outline_pix);
slim_int slim_www_read_valign(slim_char *in_s, slim_int in_len);
slim_int slim_www_read_alignX(slim_char *in_s, slim_int in_len, slim_bool in_block);
slim_int slim_www_style_to_aws_mode(slim_int in_direction, slim_int in_unicode_bidi);
TCharSetInfo * slim_www_read_accept_charset(slim_char *in_s, slim_int in_len, slim_int in_arch_charset);
slim_int slim_www_read_clear(slim_char *in_s, slim_int in_len);
#ifdef SLIM_CONFIG_USE_XML
void TXHRDocument_Initialize(TXHRDocument *self, TBrowser *in_browser);
void TXHRDocument_Finalize(TXHRDocument *self);
slim_int TXHRDocument_StartNS(TXHRDocument *self, slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_int in_charset);
TXHRDocument * XHRDocument_New(TBrowser *in_browser);
void TXHRDocument_Delete(TXHRDocument *self);
#ifdef STB_PATCHES_199
void TXHRDocument_ClearContent(TXHRDocument *self);
#endif
void TXHRDocument_SetContent(TXHRDocument *self, TContent in_content);
slim_bool TXHRDocument_Start(TXHRDocument *self);
slim_int TXHRDocument_Progress(TXHRDocument *self, slim_int *inout_sleep);
#endif /*  SLIM_CONFIG_USE_XML */
slim_int slim_www_parse_script_mime_x(slim_char *in_s, slim_int in_len, slim_bool in_mime_check, slim_char **out_charset, slim_int *out_charset_len);
void TDrawTextInfo_Initialize(TDrawTextInfo *self, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h,
						 slim_int in_mode, slim_int in_letterspacing, slim_int in_wordspacing, TAWSFont in_font, TColor in_color);
