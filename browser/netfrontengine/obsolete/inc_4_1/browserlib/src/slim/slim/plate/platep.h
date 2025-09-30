/*
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* plclass.c */


/* plcompo_border.c */


/* plcompo_button.c */


/* plcompo_check.c */


/* plcompo_choice.c */


/* plcompo_cursor.c */


/* plcompo_fileselect.c */


/* plcompo_list.c */


/* plcompo_list_common.c */


/* plcompo_scrollbar.c */


/* plcompo_text.c */


/* plcontext.c */


/* pldrawmag.c */

#ifdef SLIM_CONFIG_USE_PLATE
SLIM_API void TPWSContext_CalcDrawMagPoint(TPWSContext *self, slim_int *inout_x, slim_int *inout_y);
SLIM_API void TPWSContext_CalcDrawMagRect(TPWSContext *self, TRect *inout_rect);
SLIM_API void TPWSContext_CalcDrawDemagPoint(TPWSContext *self, slim_int *inout_x, slim_int *inout_y);
SLIM_API void TPWSContext_CalcDrawDemagRect(TPWSContext *self, TRect *inout_rect);
SLIM_API void TPWSContext_CalcDrawMagFont(TPWSContext *self, TAWSFont *inout_font);
#endif

/* plevent.c */


/* plgraph.c */


/* ploffscreen.c */


/* plpane.c */


/* plplate.c */


/* plpws.c */

#ifdef SLIM_CONFIG_USE_PLATE
SLIM_API slim_bool TPWSGlobalContext_Initialize(TPWSGlobalContext *self, TBrowser *inout_browser);
SLIM_API void TPWSGlobalContext_Finalize(TPWSGlobalContext *self);
SLIM_API void TPWSGlobalContext_SetPWSInterfaceX(TPWSGlobalContext *self, slim_int in_dev, TPWSInterface *in_pws, TPWSEmbedInterface *in_pwsembed, TPWSOffScreenInterface *in_pwsoffscreen);
SLIM_API void TPWSGlobalContext_SetPWSInterface(TPWSGlobalContext *self, TPWSInterface *in_pws, TPWSEmbedInterface *in_pwsembed, TPWSOffScreenInterface *in_pwsoffscreen);
SLIM_API void TPWSGlobalContext_BindInterfaceX(TPWSGlobalContext *self, slim_int in_dev);
SLIM_API void TPWSGlobalContext_BindInterface(TPWSGlobalContext *self);
SLIM_API void TPWSGlobalContext_SetUserData(TPWSGlobalContext *self, slim_opaque in_userdata);
SLIM_API slim_opaque TPWSGlobalContext_GetUserData(TPWSGlobalContext *self);
SLIM_API slim_bool TPWSContext_Initialize(TPWSContext *self, TBrowser *in_browser, TBrowserWindow *inout_browser_window);
SLIM_API void TPWSContext_Finalize(TPWSContext *self);
SLIM_API void TPWSContext_SetUserData(TPWSContext *self, slim_opaque in_userdata);
SLIM_API slim_opaque TPWSContext_GetUserData(TPWSContext *self);
SLIM_API TAWSPane TPWSContext_GetPWSPaneByXY(TPWSContext *self, slim_int in_x, slim_int in_y);
SLIM_API void TPWSContext_NotifyUpdate(TPWSContext *self);
SLIM_API void TPWSPrefSet_Initialize(TPWSPrefSet *self);
SLIM_API void TPWSPrefSet_Finalize(TPWSPrefSet *self);
SLIM_API void TPWSGlobalContext_SetPref(TPWSGlobalContext *self, TPWSPrefSet *in_set);
SLIM_API void TPWSPrefSet_SetFocusPaneOutline(TPWSPrefSet *self, slim_int in_width, TColor in_color, slim_int in_style);
SLIM_API void TPWSPrefSet_SetPaneScrollBarWidth(TPWSPrefSet *self, slim_int in_width);
SLIM_API void TPWSPrefSet_SetInsidePaneScrollBarWidth(TPWSPrefSet *self, slim_int in_width);
SLIM_API void TPWSPrefSet_TextControl_SetLengthLimit(TPWSPrefSet *self, slim_int in_limit);
SLIM_API void TPWSPrefSet_TextControl_SetCharsLimit(TPWSPrefSet *self, slim_int in_limit);
SLIM_API void TPWSPrefSet_ListControl_SetSkipOptGroupLabel(TPWSPrefSet *self, slim_bool in_skip_optlabel);
SLIM_API void TPWSPrefSet_ListControl_SetTextFoldingLimit(TPWSPrefSet *self, slim_int in_limit);
SLIM_API void TPWSPrefSet_ListControl_SetSkipDisabled(TPWSPrefSet *self, slim_bool in_skip_disabled);
SLIM_API void TPWSPrefSet_FileSelectControl_SetButtonLabel(TPWSPrefSet *self, TString in_text);
SLIM_API void TPWSPrefSet_SetOffScreenFontMinSizeThreshold(TPWSPrefSet *self, slim_int in_limit);
SLIM_API slim_bool TPWSPane_IsFocusedPane(TAWSPane self);
SLIM_API TAWSPane TPWSPane_GetNative(TAWSPane self);
SLIM_API TBrowserPane * TPWSPane_GetBrowserPane(TAWSPane self);
SLIM_API TAWSSplitter TPWSSplitter_GetNative(TAWSSplitter in_splitter);
SLIM_API TAWSPane TPWSPane_GetRootPane(TAWSPane self);
SLIM_API void TPWSPane_GetPosition(TAWSPane self, slim_int *out_x, slim_int *out_y);
SLIM_API void TPWSPane_GetGeometry(TAWSPane self, slim_int *out_width, slim_int *out_height);
SLIM_API void TPWSPane_GetRect(TAWSPane self, TRect *out_r);
SLIM_API void TPWSPane_GetContentPosition(TAWSPane self, slim_int *out_x, slim_int *out_y);
SLIM_API void TPWSPane_GetContentGeometry(TAWSPane self, slim_int *out_width, slim_int *out_height);
SLIM_API void TPWSPane_GetContentRect(TAWSPane self, TRect *out_r);
SLIM_API void TPWSPane_GetViewPosition(TAWSPane self, slim_int *out_x, slim_int *out_y);
SLIM_API void TPWSPane_GetViewGeometry(TAWSPane self, slim_int *out_width, slim_int *out_height);
SLIM_API void TPWSPane_GetViewRect(TAWSPane self, TRect *out_r);
SLIM_API void TPWSControl_GetControlInfo(TAWSControl self, TAWSControlInfo *out_info);
SLIM_API slim_bool TPWSControl_IsEditing(TAWSControl self);
SLIM_API void TPWSControl_SetEditing(TAWSControl self, slim_bool in_editing);
SLIM_API slim_pix TPWSControl_GetPix(TAWSControl self);
SLIM_API void TPWSControl_GetPosition(TAWSControl self, slim_int *out_x, slim_int *out_y);
SLIM_API void TPWSControl_GetGeometry(TAWSControl self, slim_int *out_width, slim_int *out_height);
SLIM_API void TPWSControl_GetRect(TAWSControl self, TRect *out_r);
SLIM_API TAWSPane TPWSControl_GetParent(TAWSControl self);
SLIM_API TBrowserPane * TPWSControl_GetBrowserPane(TAWSControl self);
SLIM_API void TPWSControl_CalcDrawColorsDefaultProc(TAWSControl self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status);
SLIM_API void TPWSGlobalContext_TextControl_SetEnterProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_TextControl_SetLeaveProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
SLIM_API slim_bool TPWSTextControl_SetText(TAWSControl self, TString in_str);
SLIM_API TString TPWSTextControl_GetText(TAWSControl self);
SLIM_API void TPWSTextControl_SetCaretPos(TAWSControl self, slim_int in_pos);
SLIM_API void TPWSTextControl_SetSelect(TAWSControl self, slim_int in_pos, slim_int in_len);
SLIM_API void TPWSTextControl_GetSelect(TAWSControl self, slim_int *out_pos, slim_int *out_len);
SLIM_API slim_bool TPWSTextControl_InsertText(TAWSControl self, TString in_str);
SLIM_API void TPWSTextControl_SetLimit(TAWSControl self, slim_int in_limit);
SLIM_API slim_int TPWSTextControl_GetLimit(TAWSControl self);
SLIM_API void TPWSGlobalContext_FileSelectControl_SetEnterProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_FileSelectControl_SetLeaveProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_FileSelectControl_SetQueryNameProc(TPWSGlobalContext *self, TString (*in_callback)(TAWSControl in_control, TString in_fullpath, slim_opaque in_arg), slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_SetNotifyControlProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyEnterControlProc in_callback, slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_GetNotifyControlProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyEnterControlProc *out_callback, slim_opaque *out_arg);
SLIM_API void TPWSGlobalContext_SetNotifyControlUpdateFocusProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyControlUpdateFocusProc in_callback, slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_GetNotifyControlUpdateFocusProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyControlUpdateFocusProc *out_callback, slim_opaque *out_arg);
SLIM_API void TPWSGlobalContext_SetDrawTextToOffScreenProc(TPWSGlobalContext *self, TPWSGlobalContext_DrawTextToOffScreenProc in_callback);
SLIM_API void TPWSGlobalContext_SetCalcDrawColorsProc(TPWSGlobalContext *self, TPWSGlobalContext_CalcDrawColorsProc in_callback, slim_opaque in_setarg);
SLIM_API void TPWSGlobalContext_GetCalcDrawColorsProc(TPWSGlobalContext *self, TPWSGlobalContext_CalcDrawColorsProc *out_callback, slim_opaque *out_arg);
SLIM_API slim_bool TPWSFileSelectControl_SetFullPath(TAWSControl self, TString in_fullpath);
SLIM_API TString TPWSFileSelectControl_GetFullPath(TAWSControl self);
SLIM_API slim_bool TPWSFileSelectControl_SetMIMEType(TAWSControl self, TString in_mimetype);
SLIM_API TString TPWSFileSelectControl_GetMIMEType(TAWSControl self);
SLIM_API slim_bool TPWSFileSelectControl_SetDisplayName(TAWSControl self, TString in_dispname);
SLIM_API TString TPWSFileSelectControl_GetDisplayName(TAWSControl self);
SLIM_API slim_bool TPWSListControl_IsDropDownList(TAWSControl self);
SLIM_API TPWSSkin TPWSGlobalContext_SetSkinPixelMap(TPWSGlobalContext *self, slim_int in_compo_type, slim_int in_state, slim_int in_id, slim_int in_size_from, slim_int in_size_to, TWWWPixelMap *in_pixmap);
SLIM_API slim_bool TPWSGlobalContext_SetSkinSeparate(TPWSGlobalContext *self, TPWSSkin in_skin, slim_int in_x1, slim_int in_x2, slim_int in_y1, slim_int in_y2, slim_bool in_center_fill, TColor in_center_color);
SLIM_API TPWSSkin TPWSGlobalContext_GetSkin(TPWSGlobalContext *self, slim_int in_compo_type, slim_int in_state, slim_int in_id, slim_int in_size);
SLIM_API slim_bool TPWSGlobalContext_DeleteSkin(TPWSGlobalContext *self, TPWSSkin in_skin);
SLIM_API slim_bool TPWSGlobalContext_SetDefaultSkin(TPWSGlobalContext *self);
SLIM_API slim_bool TPWSGlobalContext_SetDefaultStyle(TPWSGlobalContext *self);
SLIM_API void TPWSGlobalContext_SetDrawType(TPWSGlobalContext *self, slim_int in_compo_type, slim_int in_drawtype);
SLIM_API void PWSGlobalContext_SetSkinPixelMapFinalizeProc(TPWSSkin in_skin, void (*in_pixmap_finalize_proc)(TWWWPixelMap *in_pixmap));
SLIM_API slim_bool TPWSGlobalContext_SetPWSStyle(TPWSGlobalContext *self, slim_byte *in_style_binary, slim_int in_binary_size);
SLIM_API slim_byte * TPWSGlobalContext_UnsetPWSStyle(TPWSGlobalContext *self);
SLIM_API void TPWSContext_GetUIGuidanceInfo(TPWSContext *self, TPWSUIGuidanceInfo *out_info);
SLIM_API slim_bool TPWSGlobalContext_RegisterCursorImage(TPWSGlobalContext *self, slim_int in_type, TWWWImage in_image);
SLIM_API slim_bool TPWSGlobalContext_UnregisterCursorImage(TPWSGlobalContext *self, slim_int in_type);
SLIM_API void TPWSContext_ShowCursor(TPWSContext *self, slim_bool in_show);
SLIM_API void TPWSContext_MoveCursorTo(TPWSContext *self, slim_int in_x, slim_int in_y);
SLIM_API void TPWSContext_SwitchCursor(TPWSContext *self, slim_int in_type);
SLIM_API TPWSPeepHole TPWSPane_NewPeepHole(TAWSPane in_pane, TRect *in_r);
SLIM_API void TPWSPane_DeletePeepHole(TAWSPane in_pane, TPWSPeepHole in_peephole);
SLIM_API void TPWSPane_MovePeepHoleTo(TAWSPane in_pane, TPWSPeepHole in_peephole, slim_int in_x, slim_int in_y);
#ifdef SLIM_CONFIG_USE_OFFSCREEN
SLIM_API TPWSOffScreen TPWSContext_NewOffScreen(TPWSContext *self, slim_int in_width, slim_int in_height);
SLIM_API void TPWSOffScreen_Delete(TPWSOffScreen self);
SLIM_API void TPWSOffScreen_SetFlag(TPWSOffScreen self, slim_int in_flag);
SLIM_API void TPWSOffScreen_SetExclusive(TPWSOffScreen self, slim_bool in_exclusive);
SLIM_API void TPWSOffScreen_SetVirtualSize(TPWSOffScreen self, slim_int in_width, slim_int in_height);
SLIM_API void TPWSOffScreen_Clear(TPWSOffScreen self, TColor in_color);
SLIM_API void TPWSOffScreen_Start(TPWSOffScreen self);
SLIM_API void TPWSOffScreen_Stop(TPWSOffScreen self);
SLIM_API void TPWSOffScreen_LockAll(TPWSOffScreen self, TPWSOffScreenCookie *out_cookie);
SLIM_API void TPWSOffScreen_UnlockAll(TPWSOffScreen self, TPWSOffScreenCookie *in_cookie);
SLIM_API void TPWSOffScreen_LockRect(TPWSOffScreen self, TRect *in_r, TPWSOffScreenCookie *out_cookie);
SLIM_API void TPWSOffScreen_UnlockRect(TPWSOffScreen self, TPWSOffScreenCookie *in_cookie);
#endif
SLIM_API void PWSGetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r);
SLIM_API void PWSSetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r);
SLIM_API TAWSFont PWSFindFont(TAWSPane in_pane, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
SLIM_API void PWSGetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_met);
SLIM_API slim_bool PWSGetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
SLIM_API slim_int PWSGetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
SLIM_API TAWSDrawContext PWSGetDrawContext(TAWSPane in_pane, TRect *in_r);
SLIM_API void PWSReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc);
SLIM_API void PWSDrawText(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
SLIM_API void PWSSetBrowserPane(TAWSPane in_pane, TBrowserPane *in_browser_pane);
SLIM_API void PWSGetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
SLIM_API void PWSGetPaneVirtualGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
SLIM_API void PWSGetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height);
SLIM_API slim_bool PWSGetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y);
SLIM_API void PWSFillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
SLIM_API void PWSBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
SLIM_API void PWSTilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
SLIM_API void PWSInvalRect(TAWSPane in_pane, TRect *in_r);
SLIM_API void PWSUpdatePane(TAWSPane in_pane);
SLIM_API void PWSSetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset);
SLIM_API void PWSShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show);
SLIM_API void PWSSetPaneScrollPos(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom);
SLIM_API slim_bool PWSNewSplitPane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter *out_splitter, TAWSPane *out_pane);
SLIM_API slim_bool PWSApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane);
SLIM_API void PWSCancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane);
SLIM_API void PWSDeleteSplitPane(TAWSSplitter in_splitter, TAWSPane in_pane);
SLIM_API slim_bool PWSSelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select);
SLIM_API slim_bool PWSNewInsidePane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TRect *in_r, TAWSSplitter *out_splitter, TAWSPane *out_pane);
SLIM_API void PWSDeleteInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane);
SLIM_API void PWSShowInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, TAWSDrawContext in_dc, slim_bool in_show);
SLIM_API void PWSMoveInsidePaneTo(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_x, slim_int in_y);
SLIM_API void PWSResizeInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_width, slim_int in_height);
SLIM_API void PWSDrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
SLIM_API void PWSDrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size);
SLIM_API void PWSSetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info);
SLIM_API void PWSGetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
SLIM_API void PWSDrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
SLIM_API void PWSScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
SLIM_API void PWSCopyArea(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
SLIM_API slim_bool PWSWMLDoButtonAdd(TAWSPane in_pane, slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int in_type, slim_bool in_option, slim_pix in_pix);
SLIM_API void PWSWMLDoButtonRemoveAll(TAWSPane in_pane);
#ifdef SLIM_CONFIG_DEBUG
SLIM_API void PWSFrameRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_thick, TColor in_color);
SLIM_API void PWSNotifyElement(TAWSPane in_pane, slim_pix in_pix);
#endif
SLIM_API slim_bool PWSChangeChildPaneType(TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_inside_pane);
SLIM_API void PWSDeleteControl(TAWSPane in_pane, TAWSControl in_control, slim_int in_type);
SLIM_API TAWSControl PWSNewControl(TAWSControlInfo *in_info);
SLIM_API slim_bool PWSSetControlValue(TAWSControl in_control, TPageInputValue *in_value);
SLIM_API slim_bool PWSGetControlValue(TAWSControl in_control, TPageInputValue *out_value);
SLIM_API slim_bool PWSAddSelectItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info);
SLIM_API slim_bool PWSRemoveSelectItem(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index);
SLIM_API slim_bool PWSAddOptGroup(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup);
SLIM_API slim_bool PWSRemoveOptGroup(TAWSControl in_control, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup);
SLIM_API void PWSShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show);
SLIM_API void PWSMoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y);
SLIM_API void PWSEnterControlEdit(TAWSPane in_pane, TAWSControl in_control);
SLIM_API void PWSNotifyFocus(TAWSWindow in_focused_window, TAWSPane in_focused_pane, TAWSControl in_focused_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_blur_control);
SLIM_API TAWSEmbedWindow PWSEmbedNewWindow(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_browser_pane, slim_pix in_pix, TAWSEmbedInfo *inout_info);
SLIM_API void PWSEmbedDeleteWindow(TAWSEmbedWindow in_embed_window);
SLIM_API void PWSEmbedMoveWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_x, slim_int in_y);
SLIM_API void PWSEmbedResizeWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_width, slim_int in_height);
SLIM_API void PWSEmbedShowWindow(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed_window, slim_bool in_show);
SLIM_API void PWSEmbedRequestNativeFocus(TAWSPane in_pane, TAWSEmbedWindow in_embed_window);
SLIM_API TAWSFont PWSEmbedFindFont(TAWSEmbedWindow in_embed_window, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
SLIM_API void PWSEmbedDrawText(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color);
SLIM_API void PWSEmbedFillRect(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
SLIM_API void PWSEmbedBitBlt(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
SLIM_API void PWSEmbedInvalRect(TAWSEmbedWindow in_embed_window, TRect *in_r);
SLIM_API void PWSEmbedUpdateWindow(TAWSEmbedWindow in_embed_window);
SLIM_API void TPWSInterface_Init(TPWSInterface *self);
SLIM_API void TPWSEmbedInterface_Init(TPWSEmbedInterface *self);
SLIM_API slim_bool TPWSWindowEventListener_Initialize(TAWSEventListener *self, TBrowserWindow *in_win);
SLIM_API slim_bool TPWSPaneEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane);
SLIM_API slim_bool TPWSPageInputEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix);
SLIM_API void TPWSPageInputEventListener_SetOptionIndex(TAWSEventListener *self, slim_int in_option_index);
SLIM_API void TPWSPageInputEventListener_SetOptGroup(TAWSEventListener *self, slim_opaque in_pwsoptgroup);
SLIM_API slim_bool TPWSEmbedWindowEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix);
SLIM_API void TPWSEventListener_Finalize(TAWSEventListener *self);
SLIM_API void TPWSEventListener_OnKeyPressWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnKeyReleaseWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnMouseMoveWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnMouseDragWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnMouseDownWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnMouseUpWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnMouseWheelWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnDblClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnContextMenuWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
SLIM_API void TPWSEventListener_OnPick(TAWSEventListener *self);
#ifdef SLIM_CONFIG_USE_WML
SLIM_API void TPWSEventListener_OnWMLAction(TAWSEventListener *self);
#endif /* SLIM_CONFIG_USE_WML */
SLIM_API void TPWSEventListener_OnPaint(TAWSEventListener *self, TRect *in_rect, TPWSDrawContext in_dc);
#endif

/* plskin.c */


/* plsplitter.c */


/* plstyle.c */


/* plstyle_default.c */

