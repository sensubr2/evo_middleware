/*
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* plclass.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_Class_Initialize(TPLGlobal *self);
void TPLGlobal_Class_Finalize(TPLGlobal *self);
void TPLGlobal_Class_Register(TPLGlobal *self, TPLClass *inout_cls);
void PLGlobal_DefaultSkinPixelMapFinalize(TWWWPixelMap *in_pixmap);
TPLSkin TPLGlobal_Class_SetSkinPixelMap(TPLGlobal *self, TPLClass *in_cls, slim_int in_state_flag, slim_int in_id, slim_int in_size_from, slim_int in_size_to, TWWWPixelMap *in_pixmap);
slim_bool TPLGlobal_Class_SetSkinSeparate(TPLGlobal *self, TPLClass *in_cls, TPLSkin in_skin, slim_int in_x1, slim_int in_x2, slim_int in_y1, slim_int in_y2, slim_bool in_center_fill, TColor in_center_color);
TPLSkin TPLGlobal_Class_GetSkin(TPLGlobal *self, TPLClass *in_cls, slim_int in_state_flag, slim_int in_id, slim_int in_size);
slim_bool TPLGlobal_Class_UnregisterSkin(TPLGlobal *self, TPLSkin in_skin);
slim_bool TPLGlobal_Class_DeleteSkin(TPLGlobal *self, TPLSkin in_skin);
void TPLGlobal_ClearSkin(TPLGlobal *self);
TWWWPixelMapClassPool * TPLGlobal_Class_GetPixelMapClassPool(TPLGlobal *self, TPLClass *in_cls);
slim_int TPLGlobal_Class_GetNativePixelMapType(TPLGlobal *self, slim_int in_src_pixmap_type);
void TPLGlobal_Class_SetDrawType(TPLGlobal *self, TPLClass *in_cls, slim_int in_drawtype);
slim_bool TPLGlobal_Class_SetPWSStyle(TPLGlobal *self, slim_byte *in_style_ptr, slim_int in_style_binary_size);
slim_byte * TPLGlobal_Class_UnsetPWSStyle(TPLGlobal *self);
void TPLGlobal_Class_SetDefaultStyleApplied(TPLGlobal *self, slim_bool in_applied);
slim_bool TPLGlobal_Class_IsDefaultStyleApplied(TPLGlobal *self);
TWWWPixelMapClassPool * TPLGlobal_GetPixelMapClassPool(TPLGlobal *self);
TPLClass * PLClass_New(void);
void TPLClass_Delete(TPLClass *self);
slim_int TPLClass_Initialize(TPLClass *self, TPLClassId in_super, slim_int in_contextsize);
void TPLClass_Finalize(TPLClass *self);
void TPLClass_SetType(TPLClass *self, slim_int in_type);
void TPLClass_SetControlType(TPLClass *self, slim_int in_skintype);
void TPLClass_SetDrawType(TPLClass *self, slim_int in_drawtype);
slim_int TPLClass_GetDrawType(TPLClass *self);
TPLStyle * TPLClass_GetStyle(TPLClass *self);
slim_bool TPLClass_IsPane(TPLClass *self);
slim_bool TPLClass_IsCompo(TPLClass *self);
void TPLClass_SetInterface(TPLClass *self, TPLClassInterface *in_interface);
void TPLClassInterface_Clear(TPLClassInterface *self);
slim_bool TPLDefault_GetControlValue(TPLPlate self, TPageInputValue *out_value);
void TPLClassInterface_SetDefaultControlKeyEventProc(TPLClassInterface *self);
void TPLClassInterface_SetDefaultControlMouseEventProc(TPLClassInterface *self);
#endif

/* plcompo_border.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassBorder_Initialize(TPLGlobal *self);
void TPLGlobal_ClassBorder_Finalize(TPLGlobal *self);
void TPLBorder_SetFrameIndex(TPLPlate self, slim_int in_index);
slim_int TPLBorder_GetFrameIndex(TPLPlate self);
#endif

/* plcompo_button.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassButton_Initialize(TPLGlobal *self);
void TPLGlobal_ClassButton_Finalize(TPLGlobal *self);
void TPLButton_CalcControlSize(TPLPlate self, slim_int *out_width, slim_int *out_height);
void TPLButton_SetFont(TPLPlate self, TAWSFont in_font);
slim_bool TPLButton_SetText(TPLPlate self, TString in_text);
TString TPLButton_GetText(TPLPlate self);
void TPLButton_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height);
void TPLButton_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status);
#endif

/* plcompo_check.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassCheck_Initialize(TPLGlobal *self);
void TPLGlobal_ClassCheck_Finalize(TPLGlobal *self);
void TPLCheck_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status);
#endif

/* plcompo_choice.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassChoice_Initialize(TPLGlobal *self);
void TPLGlobal_ClassChoice_Finalize(TPLGlobal *self);
void TPLChoice_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info);
slim_bool TPLChoice_AddItem(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info);
slim_bool TPLChoice_RemoveItem(TPLPlate self, slim_pix in_option_pix, slim_int in_index);
slim_bool TPLChoice_AddOptGroup(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup);
slim_bool TPLChoice_RemoveOptGroup(TPLPlate self, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup);
TPLPlate TPLChoice_GetDropDownList(TPLPlate self);
void TPLChoice_SetEditing(TPLPlate self, slim_bool in_edit);
slim_bool TPLChoice_IsEditing(TPLPlate self);
void TPLChoice_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status);
#endif /* SLIM_CONFIG_USE_PLATE */

/* plcompo_cursor.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassCursor_Initialize(TPLGlobal *self);
void TPLGlobal_ClassCursor_Finalize(TPLGlobal *self);
void TPLCursor_SetType(TPLPlate self, slim_int in_type);
slim_int TPLCursor_GetType(TPLPlate self);
slim_bool TPLCursor_HotSpotInfo_GetPosition(TPLPlate self, slim_int *out_x, slim_int *out_y);
#endif

/* plcompo_fileselect.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassFileSelect_Initialize(TPLGlobal *self);
void TPLGlobal_ClassFileSelect_Finalize(TPLGlobal *self);
slim_bool TPLFileSelect_SetButtonLabel(TPLPlate self, TString in_text);
slim_bool TPLFileSelect_SetFilePath(TPLPlate self, TString in_text);
TString TPLFileSelect_GetFilePath(TPLPlate self);
slim_bool TPLFileSelect_SetDisplayName(TPLPlate self, TString in_text);
TString TPLFileSelect_GetDisplayName(TPLPlate self);
slim_bool TPLFileSelect_SetMIMEType(TPLPlate self, TString in_text);
TString TPLFileSelect_GetMIMEType(TPLPlate self);
slim_bool TPLFileSelect_IsEditing(TPLPlate self);
void TPLFileSelect_SetEditing(TPLPlate self, slim_bool in_editing);
#endif

/* plcompo_list.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassList_Initialize(TPLGlobal *self);
void TPLGlobal_ClassList_Finalize(TPLGlobal *self);
slim_bool TPLList_IsEditing(TPLPlate self);
void TPLList_SetEditing(TPLPlate self, slim_bool in_edit);
slim_bool TPLList_AddItem(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info);
slim_bool TPLList_RemoveItem(TPLPlate self, slim_pix in_option_pix, slim_int in_index);
slim_bool TPLList_AddOptGroup(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup);
slim_bool TPLList_RemoveOptGroup(TPLPlate self, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup);
void TPLList_SetClose(TPLPlate self, slim_bool in_close);
TPLPlate TPLList_GetOwnerChoice(TPLPlate self);
#endif /* SLIM_CONFIG_USE_PLATE */

/* plcompo_list_common.c */

#ifdef SLIM_CONFIG_USE_PLATE
void PLList_Common_SetDefaultStyle(TPLListStyle *out_style);
slim_bool TPLList_Common_Initialize(TPLPlate self);
void TPLList_Common_Finalize(TPLPlate self);
void TPLList_Common_SetStyle(TPLPlate self, TPLListStyle *in_style);
slim_int PLList_Common_GetListContextSize(void);
slim_pix TPLList_Common_GetItemPix(TPLPlate self, slim_int in_item_pos);
slim_pix TPLList_Common_GetNextItemPix(TPLPlate self, slim_pix in_pix);
slim_int TPLList_Common_GetItemLineNumByPix(TPLPlate self, slim_pix in_pix);
slim_int TPLList_Common_GetItemAllFlags(TPLPlate self, slim_int in_item_pos);
slim_int TPLList_Common_GetLineHeightByPix(TPLPlate self, slim_pix in_pix);
slim_int TPLList_Common_GetLineInItemByY(TPLPlate self, slim_pix in_pix, slim_int in_start_line, slim_int in_y);
slim_int TPLList_Common_GetItemHeightByPix(TPLPlate self, slim_pix in_pix);
TString TPLList_Common_GetItemText(TPLPlate self, slim_int in_item_pos);
slim_bool TPLList_Common_ReformatItemTextAll(TPLPlate self, slim_int in_max_width);
slim_int TPLList_Common_GetTotalLines(TPLPlate self);
void TPLList_Common_GetItemPadding(TPLPlate self, slim_int *out_padding);
void TPLList_Common_CalcNaturalSize(TPLPlate self, TAWSPane in_pane, TAWSFont in_font, slim_int *out_width, slim_int *out_height);
slim_bool TPLList_Common_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info);
void TPLList_Common_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info);
slim_bool TPLList_Common_GetControlValue(TPLPlate self, TPageInputValue *out_value);
void TPLList_Common_SetEditing(TPLPlate self, slim_bool in_edit);
slim_bool TPLList_Common_IsEditing(TPLPlate self);
void TPLList_Common_SetDropDownList(TPLPlate self, slim_bool in_isdropdown);
slim_bool TPLList_Common_IsDropDownList(TPLPlate self);
slim_bool TPLList_Common_IsMultiple(TPLPlate self);
slim_bool TPLList_Common_IsTextFolding(TPLPlate self);
void TPLList_Common_SetClose(TPLPlate self, slim_bool in_close);
slim_bool TPLList_Common_IsClosing(TPLPlate self);
void TPLList_Common_SetOwnerChoice(TPLPlate self, TPLPlate in_choice);
TPLPlate TPLList_Common_GetOwnerChoice(TPLPlate self);
void TPLList_Common_SetRows(TPLPlate self, slim_int in_rows);
slim_int TPLList_Common_GetItemNum(TPLPlate self);
slim_int TPLList_Common_GetMaxLineHeight(TPLPlate self);
TAWSFont TPLList_Common_GetItemFont(TPLPlate self, slim_int in_pos);
void TPLList_Common_SetTopLine(TPLPlate self, slim_int in_top_line);
slim_int TPLList_Common_GetTopLine(TPLPlate self);
void TPLList_Common_SetTopPix(TPLPlate self, slim_pix in_pix);
slim_pix TPLList_Common_GetTopPix(TPLPlate self);
void TPLList_Common_SetTopPos(TPLPlate self, slim_int in_toppos);
slim_int TPLList_Common_GetTopPos(TPLPlate self);
slim_int TPLList_Common_GetCaretPos(TPLPlate self);
slim_int TPLList_Common_SetCaretPos(TPLPlate self, slim_int in_pos, slim_int in_direction);
void TPLList_Common_GetFirstSelectedFlagItem(TPLPlate self, slim_int *out_pos, slim_pix *out_pix);
slim_int TPLList_Common_GetSelectedItemPos(TPLPlate self);
slim_pix TPLList_Common_GetSelectedItemPixForSingle(TPLPlate self);
slim_bool TPLList_Common_SetItemSelected(TPLPlate self, slim_int in_item_pos, slim_bool in_select, slim_bool in_need_notify);
slim_bool TPLList_Common_AddItem(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_bool *out_needselect, slim_int *out_index);
slim_bool TPLList_Common_RemoveItem(TPLPlate self, slim_pix in_option_pix, slim_int in_index);
slim_bool TPLList_Common_AddOptGroup(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup);
slim_bool TPLList_Common_RemoveOptGroup(TPLPlate self, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup);
void TPLList_Common_EnterControl(TPLPlate self);
void TPLList_Common_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y);
void TPLList_Common_Resize(TPLPlate self, slim_int in_width, slim_int in_height);
void TPLList_Common_SetDisabled(TPLPlate self, slim_bool in_disabled);
void TPLList_Common_Show(TPLPlate self, slim_bool in_show);
TPLPlate TPLList_Common_GetScrollBar(TPLPlate self);
slim_int TPLList_Common_CalcLinesInContentRect(TPLPlate self);
void TPLList_Common_UpdateScrollBar(TPLPlate self);
void TPLList_Common_NotifyEvent(TPLPlate self, TPLEvent *in_event, slim_int in_item_index);
void TPLList_Common_NotifyKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_NotifyMouseEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeEnterKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeEscapeKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposePageUpKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposePageDownKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeLeftKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeUpKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeRightKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeDownKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeHomeKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_DisposeEndKeyEvent(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_OnKeyRelease(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_OnMouseMove(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_OnMouseDown(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_OnMouseWheel(TPLPlate self, TPLEvent *in_event);
slim_bool TPLList_Common_OnClick(TPLPlate self, TPLEvent *in_event);
slim_int TPLList_Common_QueryUIGuidance(TPLPlate self);
slim_bool TPLList_Common_SetPageInputValueSelected(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputStyleSize(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputValueOptionText(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputValueOptionLabel(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputValueOptGroupLabel(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputStyleDisabled(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputStyleOptionDisabled(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputStyleOptGroupDisabled(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputStyleAWSFont(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_SetPageInputStyleTextAlign(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLList_Common_GetPageInputValueSelected(TPLPlate self, TPageInputValue *out_value);
slim_bool TPLList_Common_GetPageInputValueOptionText(TPLPlate self, TPageInputValue *out_value);
slim_bool TPLList_Common_GetPageInputValueOptionLabel(TPLPlate self, TPageInputValue *out_value);
slim_bool TPLList_Common_GetPageInputValueOptGroupLabel(TPLPlate self, TPageInputValue *out_value);
slim_bool TPLList_Common_GetPageInputStyleNaturalSize(TPLPlate self, TPageInputValue *out_value);
slim_bool TPLList_Common_GetPageInputStyleOptionDisabled(TPLPlate self, TPageInputValue *out_value);
void TPLList_Common_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status);
void TPLList_Common_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane);
#endif /* SLIM_CONFIG_USE_PLATE */

/* plcompo_progress.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassProg_Initialize(TPLGlobal *self);
void TPLGlobal_ClassProg_Finalize(TPLGlobal *self);
#endif /* SLIM_CONFIG_USE_PLATE */

/* plcompo_scrollbar.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassScrollBar_Initialize(TPLGlobal *self);
void TPLGlobal_ClassScrollBar_Finalize(TPLGlobal *self);
void TPLScrollBar_SetWidth(TPLPlate self, slim_int in_width);
slim_int TPLScrollBar_GetWidth(TPLPlate self);
slim_bool TPLScrollBar_IsDragging(TPLPlate self);
slim_bool TPLScrollBar_IsVertical(TPLPlate self);
void TPLScrollBar_SetDoubleBar(TPLPlate self, slim_bool in_double_bar);
void TPLScrollBar_SetShowButton(TPLPlate self, slim_bool in_show_button);
void TPLScrollBar_SetScrollBarProc(TPLPlate self, PLScrollProc in_scrollbar_proc, slim_opaque in_aux_data);
void TPLScrollBar_SetButtonDelta(TPLPlate self, slim_int in_delta);
void TPLScrollBar_SetKnobMinSize(TPLPlate self, slim_int in_size);
void TPLScrollBar_SetDrawType(TPLPlate self, slim_int in_drawtype);
#endif

/* plcompo_text.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassText_Initialize(TPLGlobal *self);
void TPLGlobal_ClassText_Finalize(TPLGlobal *self);
void TPLText_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height);
void TPLText_CalcControlSize(TPLPlate self, slim_int *out_width, slim_int *out_height);
void TPLText_SetFont(TPLPlate self, TAWSFont in_font);
slim_bool TPLText_SetText(TPLPlate self, TString in_text);
TString TPLText_GetText(TPLPlate self);
slim_bool TPLText_InsertText(TPLPlate self, TString in_text);
void TPLText_SetCaretPos(TPLPlate self, slim_int in_pos);
void TPLText_SetSelect(TPLPlate self, slim_int in_pos, slim_int in_len);
void TPLText_GetSelect(TPLPlate self, slim_int *out_pos, slim_int *out_len);
void TPLText_SetBytesLimit(TPLPlate self, slim_int in_len);
slim_int TPLText_GetBytesLimit(TPLPlate self);
void TPLText_SetCharsLimit(TPLPlate self, slim_int in_len);
slim_int TPLText_GetCharsLimit(TPLPlate self);
void TPLText_SetMaxLength(TPLPlate self, slim_int in_len);
slim_int TPLText_GetMaxLength(TPLPlate self);
slim_bool TPLText_IsEditing(TPLPlate self);
void TPLText_SetEditing(TPLPlate self, slim_bool in_editing);
void TPLText_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status);
#endif

/* plcontext.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_Initialize(TPLGlobal *self, TBrowser *inout_browser, TPWSGlobalContext *in_global_context);
void TPLGlobal_Finalize(TPLGlobal *self);
TBrowser * TPLGlobal_GetBrowser(TPLGlobal *self);
void TPLGlobal_SetPWSInterfaceX(TPLGlobal *self, slim_int in_dev, TPWSInterface *in_pws, TPWSEmbedInterface *in_embed, TPWSOffScreenInterface *in_offscreen);
void TPLGlobal_SetPWSInterface(TPLGlobal *self, TPWSInterface *in_pws, TPWSEmbedInterface *in_embed, TPWSOffScreenInterface *in_offscreen);
void TPLGlobal_GetAWSInterfaceX(TPLGlobal *self, slim_int in_dev, TAWSInterface **out_aws, TAWSEmbedInterface **out_embed);
void TPLGlobal_GetAWSInterface(TPLGlobal *self, TAWSInterface **out_aws, TAWSEmbedInterface **out_embed);
void TPLGlobal_SetAWSInterfaceX(TPLGlobal *self, slim_int in_dev, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed);
void TPLGlobal_SetAWSInterface(TPLGlobal *self, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed);
void TPLGlobal_BindInterfaceX(TPLGlobal *self, slim_int in_dev);
void TPLGlobal_BindInterface(TPLGlobal *self);
void TPLGlobal_SetTextCompoEnterProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_SetTextCompoLeaveProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_SetFileSelectCompoEnterProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_SetFileSelectCompoLeaveProc(TPLGlobal *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_SetFileSelectCompoQueryNameProc(TPLGlobal *self, TString (*in_callback)(TAWSWindow in_window, TString in_fullpath, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_SetNotifyEnterControlProc(TPLGlobal *self, void (*in_callback)(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_GetNotifyEnterControlProc(TPLGlobal *self, void (**out_callback)(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque *out_arg);
void TPLGlobal_SetNotifyControlUpdateFocusProc(TPLGlobal *self, void (*in_callback)(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg);
void TPLGlobal_GetNotifyControlUpdateFocusProc(TPLGlobal *self, void (**out_callback)(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg), slim_opaque *out_arg);
void TPLGlobal_SetDrawTextToOffScreenProc(TPLGlobal *self, TPWSGlobalContext_DrawTextToOffScreenProc in_callback);
void TPLGlobal_SetCalcDrawColorsProc(TPLGlobal *self, TPWSGlobalContext_CalcDrawColorsProc in_callback, slim_opaque in_setarg);
void TPLGlobal_GetCalcDrawColorsProc(TPLGlobal *self, TPWSGlobalContext_CalcDrawColorsProc *out_callback, slim_opaque *out_arg);
void TPLGlobal_SetUserData(TPLGlobal *self, slim_opaque in_userdata);
slim_opaque TPLGlobal_GetUserData(TPLGlobal *self);
slim_bool TPL_Initialize(TPL *self, TBrowser *in_browser, TBrowserWindow *in_browser_window);
void TPL_Finalize(TPL *self);
void TPL_SetBrowserWindow(TPL *self, TBrowser *in_browser, TBrowserWindow *in_browser_window);
TBrowserWindow * TPL_GetBrowserWindow(TPL *self);
TPLPlate TPL_GetFocusedTarget(TPL *self);
void TPL_SetFocusedTarget(TPL *self, TPLPlate in_plate);
TPLPlate TPL_GetRootPane(TPL *self);
void TPL_SetRootPane(TPL *self, TPLPlate in_pane);
TPLPlate TPL_GetFocusedPane(TPL *self);
void TPL_SetFocusedPane(TPL *self, TPLPlate in_pane);
void TPL_SetSelectedPane(TPL *self, TPLPlate in_pane);
TPLPlate TPL_GetCapturing(TPL *self);
void TPL_SetCapture(TPL *self, TPLPlate in_plate);
void TPL_ReleaseCapture(TPL *self);
TPLPlate TPL_GetCursor(TPL *self);
void TPL_SetDropDownList(TPL *self, TPLPlate in_dropdown);
TPLPlate TPL_GetDropDownList(TPL *self);
void TPL_SetMouseTargettingCompo(TPL *self, TPLPlate in_compo);
TPLPlate TPL_GetMouseTargettingCompo(TPL *self);
void TPL_CloseDropDownList(TPL *self);
void TPL_CheckGlobalHoverOverwrite(TPL *self, TPLPlate in_pane, TRect *in_r);
void TPL_DrawGlobalHover(TPL *self, TPLDrawContext in_dc);
void TPL_SetFollowOnMouseMove(TPL *self, slim_bool in_follow);
void TPL_ShowDropDownList(TPL *self, slim_bool in_show);
void TPL_SetUserData(TPL *self, slim_opaque in_userdata);
slim_opaque TPL_GetUserData(TPL *self);
TPLPlate TPL_GetBottomPane(TPL *self);
void TPL_NotifyPaneResize(TPL *self, TBrowserWindow *in_brwin, TBrowserPane *in_brpane);
void TPL_NotifyPaneRevalidate(TPL *self, TBrowserWindow *in_brwin, TBrowserPane *in_brpane);
slim_pix TPL_AppendScrollPane(TPL *self, TPLPlate in_pane);
void TPL_NotifyPaneInvalRect(TPL *self, TBrowserPane *in_brpane, TRect *in_r);
void TPL_NotifyUpdate(TPL *self);
void TPL_ScrollInvalRegion(TPL *self, TPLPlate in_pane, TRect *in_r, slim_int in_dx, slim_int in_dy);
void TPL_AddInvalRect(TPL *self, TRect *in_rect);
slim_bool TPL_HasInvalRects(TPL *self);
void TPL_SetOffScreenMode(TPL *self, slim_bool in_mode);
slim_bool TPL_IsOffScreenMode(TPL *self);
void TPL_ShowCursor(TPL *self, slim_bool in_show);
void TPL_MoveCursorTo(TPL *self, slim_int in_x, slim_int in_y);
void TPL_SwitchCursor(TPL *self, slim_int in_type);
void TPLPrefSet_Initialize(TPLPrefSet *self);
void TPLPrefSet_Finalize(TPLPrefSet *self);
void TPLGlobal_SetPref(TPLGlobal *self, TPLPrefSet *in_set);
void TPLPrefSet_SetFocusPaneOutline(TPLPrefSet *self, slim_int in_width, TColor in_color, slim_int in_style);
void TPLPrefSet_SetPaneScrollBarWidth(TPLPrefSet *self, slim_int in_width);
void TPLPrefSet_SetInsidePaneScrollBarWidth(TPLPrefSet *self, slim_int in_width);
void TPLPrefSet_TextControl_SetLengthLimit(TPLPrefSet *self, slim_int in_limit);
void TPLPrefSet_TextControl_SetCharsLimit(TPLPrefSet *self, slim_int in_limit);
void TPLPrefSet_ListControl_SetSkipOptGroupLabel(TPLPrefSet *self, slim_bool in_skip_optlabel);
void TPLPrefSet_ListControl_SetTextFoldingLimit(TPLPrefSet *self, slim_int in_limit);
void TPLPrefSet_ListControl_SetSkipDisabled(TPLPrefSet *self, slim_bool in_skip_disabled);
void TPLPrefSet_FileSelectControl_SetButtonLabel(TPLPrefSet *self, TString in_text);
void TPLPrefSet_SetOffScreenFontMinSizeThreshold(TPLPrefSet *self, slim_int in_limit);
#endif

/* pldrawmag.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPL_DrawMagInitialize(TPL *self);
void TPL_DrawMagFinalize(TPL *self);
TAWSFont TPL_GetDrawMagFont(TPL *self, TAWSFont in_font, slim_pix *out_font_pix);
void TPL_SetDrawMag(TPL *self, slim_int in_numer, slim_int in_denom);
void TPL_SetIgnoreDrawMag(TPL *self, slim_bool in_ignore);
void TPL_CalcDrawMagRect(TPL *self, TRect *in_rect, TRect *out_rect);
void TPL_CalcDrawMagPoint(TPL *self, slim_int *inout_x, slim_int *inout_y);
void TPL_CalcDrawMagFocusOutlineRect(TPL *self, TPLPlate in_pane, TRect *in_rect, TRect *out_rect, slim_int in_size);
slim_int TPL_CalcDrawDemagValue(TPL *self, slim_int in_val, slim_bool in_ceil);
void TPL_CalcDrawDemagRect(TPL *self, TRect *in_rect, TRect *out_rect);
void TPL_CalcDrawDemagPoint(TPL *self, slim_int *inout_x, slim_int *inout_y);
void TPLPane_ConvertEmbedRectToDrawMagRect(TPLPlate self, TRect *in_r, TRect *out_r);
void TPLPane_ConvertDrawMagRectToEmbedRect(TPLPlate self, TRect *in_r, TRect *out_r);
void TPLPane_ConvertDrawMagPositionToLocal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y);
slim_bool TPL_DrawMagResizeEmbed(TPL *self, TPLPlate in_pane, TPLPlate in_embed);
slim_bool TPLPane_DrawMagDisplayScroll(TPLPlate self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
void TPWSContext_FindDrawMagFont(TPWSContext *self, TBrowserPane *in_pane, slim_pix in_page_font_pix);
void TPWSContext_ForgetDrawMagFont(TPWSContext *self, TBrowserPane *in_pane, TAWSFont in_font);
slim_bool TPWSContext_IsEnableDrawMag(TPWSContext *self);
void TPWSContext_SetDrawMag(TPWSContext *self, slim_int in_numer, slim_int in_denom);
slim_int TPWSContext_GetDrawMagNumer(TPWSContext *self);
slim_int TPWSContext_GetDrawMagDenom(TPWSContext *self);
void TPWSContext_ClearRootPaneClipRect(TPWSContext *self);
void TPLPlate_DrawMagSkinInjectionTilePixelMap(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y, slim_int in_skin_type);
slim_bool TPLPlate_DrawMagBitBlt(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
slim_bool TBrowserPane_DrawMagBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, slim_int in_to_type, TRect *in_dest_r, slim_int in_src_x, slim_int in_src_y);
slim_bool TBrowserPane_DrawMagPartialBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, slim_int in_to_type, TRect *in_dest_r, TRect *in_src_r);
void TPLPlate_DrawMagTilePixelMapX(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
slim_bool TBrowserPane_DrawMagTilePixelMap(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, slim_int in_to_type, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y, slim_int in_image_width, slim_int in_image_height, TRect *in_src_r);
#endif

/* plevent.c */

#ifdef SLIM_CONFIG_USE_PLATE
void TPLEvent_SetKeyPress(TPLEvent *self, TPLPlate in_target, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix);
void TPLEvent_SetKeyRelease(TPLEvent *self, TPLPlate in_target, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix);
void TPLEvent_SetMouseMove(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix);
void TPLEvent_SetMouseDrag(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix);
void TPLEvent_SetMouseDown(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
void TPLEvent_SetMouseUp(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
void TPLEvent_SetMouseWheel(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_delta, slim_int in_detail, slim_pix in_param_holder_pix);
void TPLEvent_SetMouseIn(TPLEvent *self, TPLPlate in_target);
void TPLEvent_SetMouseOut(TPLEvent *self, TPLPlate in_target);
void TPLEvent_SetClick(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
void TPLEvent_SetDblClick(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_holder_pix);
void TPLEvent_SetContextMenu(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix);
void TPLEvent_SetPick(TPLEvent *self, TPLPlate in_target);
void TPLEvent_SetPaint(TPLEvent *self, TPLPlate in_target, TRect *in_r);
void TPLEvent_Duplicate(TPLEvent *self, TPLEvent *in_orig);
slim_bool TPLEvent_Dispatch(TPLEvent *self);
slim_bool TPLEvent_Redirect(TPLEvent *self, TPLPlate in_target);
TPL * PLEvent_GetPL(TAWSEventListener *in_evl);
TPLPlate PLEvent_GetFocusedTarget(TAWSEventListener *in_evl);
TPLPlate PLEvent_GetFocusedPane(TAWSEventListener *in_evl);
TPLPlate PLEvent_GetCapturing(TAWSEventListener *in_evl);
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
TPLPlate PLEvent_GetTargetByXY(TAWSEventListener *in_evl, slim_int in_x, slim_int in_y, slim_bool in_performance);
#else
TPLPlate PLEvent_GetTargetByXY(TAWSEventListener *in_evl, slim_int in_x, slim_int in_y);
#endif
#endif

/* plgraph.c */

#ifdef SLIM_CONFIG_USE_PLATE
void TPL_Graphics_Initialize(TPL *self);
void TPL_Graphics_Finalize(TPL *self);
TPLDrawContext TPLPlate_GetDrawContext(TPLPlate self, TRect *in_r);
void TPLPlate_ReleaseDrawContext(TPLPlate self, TPLDrawContext in_dc);
void TPLPlate_FillRect(TPLPlate self, TPLDrawContext in_dc, TRect *in_r, TColor in_color);
void TPLPlate_BitBlt(TPLPlate self, TPLDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_skin_type);
void TPLPlate_DrawImage(TPLPlate self, TPLDrawContext in_dc, TWWWImage in_image, TRect *in_r);
void TPLPlate_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLSkin in_skin, TRect *in_rect);
void TPLPlate_DrawBorder(TPLPlate self, TPLDrawContext in_dc, TRect *in_outer_rect, TRect *in_inner_rect, TColor in_base_color, slim_int in_border_type);
void TPLPlate_TilePixelMap(TPLPlate self, TPLDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
void TPLPlate_InjectionTilePixelMapX(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y);
void TPLPlate_InjectionTilePixelMap(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y, slim_int in_skin_type);
void TPLPlate_TileImage(TPLPlate self, TPLDrawContext in_dc, TWWWImage in_image, TRect *in_r);
void TPLPlate_FillCircle(TPLPlate self, TPLDrawContext in_dc, slim_int in_center_x, slim_int in_center_y, slim_int in_radius, slim_int in_scanline_width, TColor in_color);
void PLPlate_InjectionTilePixelMapToPixelMap(TWWWPixelMap *out_pixmap, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y);
slim_int PLPlate_GetPixelMapSameType(TWWWPixelMap *in_pixmap);
void PLPlate_Calc3DColor(TColor in_base, slim_bool in_raise, TColor *out_lt, TColor *out_rb);
TColor PLPlate_AdjustColorRGB(TColor in_color, slim_int in_r, slim_int in_g, slim_int in_b);
TColor PLPlate_AdjustColor(TColor in_color, slim_int in_adjust);
TColor PLPlate_InvertColor(TColor in_color);
TColor PLPlate_CalcTextColor(TColor in_fg_color, TColor in_bg_color);
TColor PLPlate_CalcDisabledTextColorByBackgroundColor(TColor in_bg_color);
TColor PLPlate_CalcFocusedTextColorByBackgroundColor(TColor in_bg_color);
TColor PLPlate_CalcSelectedTextColorByBackgroundColor(TColor in_bg_color);
#endif

/* ploffscreen.c */

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_OFFSCREEN
slim_bool TPL_OffScreen_Initialize(TPL *self);
void TPL_OffScreen_Finalize(TPL *self);
slim_pix TPL_OffScreen_Register(TPL *self, TPLOffScreen in_offscreen);
slim_pix TPL_OffScreen_Unregister(TPL *self, TPLOffScreen in_offscreen);
TPLOffScreen PLOffScreen_New(TPL *in_pl, slim_int in_width, slim_int in_height);
void TPLOffScreen_Delete(TPLOffScreen self);
void TPLOffScreen_Clear(TPLOffScreen self, TColor in_color);
void TPLOffScreen_SetEnable(TPLOffScreen self, slim_bool in_enable);
void TPLOffScreen_SetVirtualSize(TPLOffScreen self, slim_int in_width, slim_int in_height);
void TPLOffScreen_GetVirtualSize(TPLOffScreen self, slim_int *out_width, slim_int *out_height);
void TPLOffScreen_GetRealSize(TPLOffScreen self, slim_int *out_width, slim_int *out_height);
void TPLOffScreen_FillRect(TPLOffScreen self, TRect *in_r, TColor in_color);
void TPLOffScreen_BitBltFromPixelMap(TPLOffScreen self, slim_int in_dest_x, slim_int in_dest_y, TWWWPixelMap *in_pixmap, TRect *in_src_r);
void TPLOffScreen_AlphaBlend(TPLOffScreen self, slim_int in_src_x, slim_int in_src_y, TPLOffScreen out_offscreen, TRect *in_dest_r, slim_int in_alpha);
void TPLOffScreen_DrawFocusOutline(TPLOffScreen self, TRect *in_r, TColor in_color, slim_int in_width);
void TPLOffScreen_DrawBorder(TPLOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type);
void TPLOffScreen_SetClipRect(TPLOffScreen self, TRect *in_r);
void TPLOffScreen_GetClipRect(TPLOffScreen self, TRect *out_r);
void TPLOffScreen_DrawText(TPLOffScreen self, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);
void TPLOffScreen_TilePixelMap(TPLOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
void TPLOffScreen_DrawSymbolMarker(TPLOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
slim_bool TPL_OffScreen_NeedDraw(TPL *self);
void TPL_OffScreen_FillRect(TPL *self, TRect *in_r, TColor in_color);
void TPL_OffScreen_BitBlt(TPL *self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
void TPL_OffScreen_DrawBorder(TPL *self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
void TPL_OffScreen_SetVirtualSize(TPL *self, slim_int in_width, slim_int in_height);
void TPL_OffScreen_SetClipRect(TPL *self, TRect *in_r);
void TPL_OffScreen_GetClipRect(TPL *self, TRect *out_r);
void TPL_OffScreen_DrawText(TPL *self, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);
void TPL_OffScreen_TilePixelMap(TPL *self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
void TPL_OffScreen_DrawSymbolMarker(TPL *self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
#endif
#endif

/* plpane.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassPane_Initialize(TPLGlobal *self);
void TPLGlobal_ClassPane_Finalize(TPLGlobal *self);
void TPLPane_SetType(TPLPlate self, slim_int in_type);
void TPLPane_SetDevice(TPLPlate self, slim_int in_dev);
void TPLPane_SetBrowserPane(TPLPlate self, TBrowserPane *in_browser_pane);
TBrowserPane * TPLPane_GetBrowserPane(TPLPlate self);
TFrameSetSchemaHandle TPLPane_GetFrameSetSchemaHandle(TPLPlate self);
slim_int TPLPane_GetType(TPLPlate self);
slim_int TPLPane_GetDevice(TPLPlate self);
void TPLPane_InvalRect(TPLPlate self, TRect *in_r);
void TPLPane_Update(TPLPlate self);
void TPLPane_Repaint(TPLPlate self, TRect *in_rect);
void TPLPane_SetScrollBarWidth(TPLPlate self, slim_int in_width);
TPLPlate TPLPane_GetScrollBar(TPLPlate self, slim_bool in_vertical);
#ifdef STB_PATCHES_111 
slim_bool TPLPane_IsScrollBarShown(TPLPlate self, slim_bool in_vertical);
#endif /* STB_PATCHES_111 */
void TPLPane_ShowScrollBar(TPLPlate self, slim_bool in_vertical, slim_bool in_show);
void TPLPane_SetScrollBarPos(TPLPlate self, slim_bool in_vertical, slim_int in_start, slim_int in_len, slim_int in_denom);
void TPLPane_CalcViewRect(TPLPlate self);
slim_bool TPLPane_IsFrameSet(TPLPlate self);
slim_bool TPLPane_SetFrameSetSchema(TPLPlate self, TFrameSetSchema *in_schema, TAWSPane *in_pane);
void TPLPane_UnsetFrameSetSchema(TPLPlate self);
void TPLPane_Revalidate(TPLPlate self, slim_int in_width, slim_int in_height);
slim_pix TPLPane_AppendChild(TPLPlate self, TPLPlate in_plate);
void TPLPane_RemoveChild(TPLPlate self, TPLPlate in_plate);
void TPLPane_SetDrawingHover(TPLPlate self, TPLPlate in_hover);
TPLPlate TPLPane_GetDrawingHover(TPLPlate self);
slim_bool TPLPane_IsDrawingHover(TPLPlate self);
slim_pix TPLPane_AppendHover(TPLPlate self, TPLPlate in_plate);
void TPLPane_RemoveHover(TPLPlate self, TPLPlate in_plate);
void TPLPane_SetRoot(TPLPlate self, TPLPlate in_rootpane);
TPLPlate TPLPane_GetRoot(TPLPlate self);
slim_bool TPLPane_IsRoot(TPLPlate self);
void TPLPane_ConvertPositionToGlobal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y);
void TPLPane_ConvertPositionToLocal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y);
void TPLPane_ConvertRectToGlobal(TPLPlate self, TRect *in_r, TRect *out_r);
void TPLPane_ConvertRectToLocal(TPLPlate self, TRect *in_r, TRect *out_r);
slim_bool TPLPane_IsBottomPane(TPLPlate self);
slim_bool TPLPane_IsNeedParentUpdate(TPLPlate self, slim_bool in_check_overlap);
void TPLPane_UpdateContentRect(TPLPlate self, TRect *in_r);
void TPLPane_SetBoundRect(TPLPlate self, TRect *in_r);
void TPLPane_SetVirtualSize(TPLPlate self, slim_int in_width, slim_int in_height);
void TPLPane_GetVirtualSize(TPLPlate self, slim_int *out_width, slim_int *out_height);
void TPLPane_SetView(TPLPlate self, slim_bool in_has_view);
slim_bool TPLPane_HasView(TPLPlate self);
void TPLPane_SetResizedEmbed(TPLPlate self, slim_bool in_resized);
slim_bool TPLPane_IsResizedEmbed(TPLPlate self);
void TPLPane_SetViewRect(TPLPlate self, TRect *in_r);
void TPLPane_GetViewRect(TPLPlate self, TRect *out_r);
void TPLPane_SetPix(TPLPlate self, slim_pix in_pix);
slim_pix TPLPane_GetPix(TPLPlate self);
slim_bool TPLPane_GetVisibleRect(TPLPlate self, TRect *in_inval, TRect *out_visible);
slim_bool TPLPane_GetVisibleContentRect(TPLPlate self, TRect *in_inval, TRect *out_visible);
void TPLPane_DrawFrameSelectBorder(TPLPlate self, TPLDrawContext in_dc);
void TPLPane_InvalFrameSelectBorder(TPLPlate self);
void TPLPane_DrawHover(TPLPlate self, TPLDrawContext in_dc);
void TPLPane_Scroll(TPLPlate self, TPLDrawContext in_dc, slim_int in_dx, slim_int in_dy);
void TPLPane_DisplayScroll(TPLPlate self, TAWSDrawContext in_dc);
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
TPLPlate TPLPane_GetNestedTargetByXY(TPLPlate self, slim_int in_x, slim_int in_y, slim_bool in_performance);
#else
TPLPlate TPLPane_GetNestedTargetByXY(TPLPlate self, slim_int in_x, slim_int in_y);
#endif
TPLDrawContext TPLPane_GetDrawContext(TPLPlate self, TRect *in_r);
void TPLPane_ReleaseDrawContext(TPLPlate self, TPLDrawContext in_dc);
void TPLPane_ForceFillWhite(TPLPlate self);
void TPLPane_PaintFrameSet(TPLPlate self, TPLDrawContext in_dc, TRect *in_r);
void TPLPane_SetHoversDirty(TPLPlate self, TRect *in_r);
#endif

/* plplate.c */

#ifdef SLIM_CONFIG_USE_PLATE
TPLPlate PLPlate_New(TPL *in_pl, TPLClassId in_id);
void TPLPlate_Delete(TPLPlate self);
slim_object TPLPlate_LockContext(TPLPlate self);
void TPLPlate_UnlockContext(TPLPlate self);
slim_object TPLPlate_LocateContext(TPLPlate self);
void TPLPlate_UnlocateContext(TPLPlate self);
void TPLPlate_SetUserData(TPLPlate self, slim_object in_userdata);
slim_object TPLPlate_GetUserData(TPLPlate self);
void TPLPlate_SetPix(TPLPlate self, slim_pix in_pix);
slim_pix TPLPlate_GetPix(TPLPlate self);
TPLClass * TPLPlate_GetClass(TPLPlate self);
void TPLPlate_GetBoundRect(TPLPlate self, TRect *out_rect);
void TPLPlate_SetBoundRect(TPLPlate self, TRect *in_rect);
void TPLPlate_GetContentRect(TPLPlate self, TRect *out_rect);
void TPLPlate_SetContentRect(TPLPlate self, TRect *in_rect);
void TPLPlate_GetSurfaceRect(TPLPlate self, TRect *out_rect);
void TPLPlate_SetBorderStyle(TPLPlate self, slim_int in_style[SLIM_STYLE_EDGES]);
void TPLPlate_SetContentForegroundColor(TPLPlate self, TColor in_fg_color);
TColor TPLPlate_GetContentForegroundColor(TPLPlate self);
void TPLPlate_SetContentBackgroundColor(TPLPlate self, TColor in_bg_color);
TColor TPLPlate_GetContentBackgroundColor(TPLPlate self);
void TPLPlate_ConvertPositionToLocal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y);
TPLStyle * TPLPlate_GetClassStyle(TPLPlate self);
slim_int TPLPlate_HasInternalMargin(TPLPlate self);
void TPLPlate_CalcContentRectFromBoundRect(TPLPlate self);
void TPLPlate_SetNative(TPLPlate self, slim_opaque in_native);
#ifndef SLIM_CONFIG_INLINE_TPLPlate_GetPL
TPL * TPLPlate_GetPL(TPLPlate self);
#endif /* end SLIM_CONFIG_INLINE_TPLPlate_GetPL */
TPLGlobal * TPLPlate_GetGlobal(TPLPlate self);
TBrowser * TPLPlate_GetBrowser(TPLPlate self);
void TPLPlate_SetHoverLevel(TPLPlate self, slim_int in_level);
slim_int TPLPlate_GetHoverLevel(TPLPlate self);
void TPLPlate_SetShow(TPLPlate self, slim_bool in_show);
slim_bool TPLPlate_IsShow(TPLPlate self);
void TPLPlate_Show(TPLPlate self, slim_bool in_show);
void TPLPlate_SetVisible(TPLPlate self, slim_bool in_visible);
slim_bool TPLPlate_IsVisible(TPLPlate self);
void TPLPlate_SetDirty(TPLPlate self, slim_bool in_dirty);
slim_bool TPLPlate_IsDirty(TPLPlate self);
void TPLPlate_SetDirtyRect(TPLPlate self, TRect *in_r);
void TPLPlate_GetDirtyRect(TPLPlate self, TRect *out_r);
void TPLPlate_ResetDirtyRect(TPLPlate self);
void TPLPlate_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_child, slim_bool in_show);
void TPLPlate_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y);
void TPLPlate_Resize(TPLPlate self, slim_int in_width, slim_int in_height);
void TPLPlate_GetFontMetricsInfo(TPLPlate self, TAWSFont in_font, TFontMetricsInfo *out_met);
slim_bool TPLPlate_GetFontCharWidthInfo(TPLPlate self, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
slim_int TPLPlate_GetCharsWidth(TPLPlate self, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
void TPLPlate_GetSymbolMarkerMetrics(TPLPlate self, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
void TPLPlate_Inval(TPLPlate self);
void TPLPlate_Update(TPLPlate self);
void TPLPlate_SetParent(TPLPlate self, TPLPlate in_parent);
TPLPlate TPLPlate_GetParent(TPLPlate self);
slim_int TPLPlate_CalcDrawType(TPLPlate self);
void TPLPlate_SetDisabled(TPLPlate self, slim_bool in_disabled);
slim_bool TPLPlate_GetDisabled(TPLPlate self);
void TPLPlate_SetMode(TPLPlate self, slim_int in_mode);
slim_int TPLPlate_GetMode(TPLPlate self);
slim_bool TPLPlate_IsRTL(TPLPlate self);
slim_bool TPLPlate_Focus(TPLPlate self);
slim_bool TPLPlate_Blur(TPLPlate self);
slim_bool TPLPlate_IsFocused(TPLPlate self);
void TPLPlate_EnterCompo(TPLPlate self);
void TPLPlate_LeaveCompo(TPLPlate self);
void TPLPlate_NotifyEnterControl(TPLPlate self, slim_bool in_enter);
void TPLPlate_NotifyControlUpdateFocusProc(TPLPlate self);
slim_int TPLPlate_FastGetClassType(TPLPlate self);
slim_bool TPLPlate_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info);
void TPLPlate_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info);
slim_bool TPLPlate_SetControlValue(TPLPlate self, TPageInputValue *in_value);
slim_bool TPLPlate_GetControlValue(TPLPlate self, TPageInputValue *out_value);
slim_int TPLPlate_QueryUIGuidance(TPLPlate self);
slim_int TPLPlate_QueryCursor(TPLPlate self, slim_int in_x, slim_int in_y);
slim_bool TPLPlate_IsOnScrollBar(TPLPlate self, TPLPlate in_scrollbar, slim_int in_x, slim_int in_y);
void TPLPlate_ConvertPositionToScrollbarLocal(TPLPlate self, TPLPlate in_scrollbar, slim_int *inout_x, slim_int *inout_y);
slim_bool TPLPlate_DefaultControl_OnKeyPress(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnKeyRelease(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnMouseDown(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnMouseUp(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnMouseMove(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnMouseDrag(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnMouseWheel(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnClick(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnDblClick(TPLPlate self, TPLEvent *in_event);
slim_bool TPLPlate_DefaultControl_OnContextMenu(TPLPlate self, TPLEvent *in_event);
slim_int TPLPlate_DefaultControl_QueryUIGuidance(TPLPlate self);
void TPLPlate_DrawText(TPLPlate self, slim_int in_text_align, TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);
void TPLPlate_ChangeScrollBarPosition(TPLPlate self, TPLPlate in_scrollbar);
void PLPlate_InsetStyleEdges(TRect *inout_rect, slim_int *in_style_edges);
void TPLPlate_CalcMarginSum(TPLPlate self, slim_int *out_margin);
TColor TPLPlate_GetDrawColorForeground(TPLPlate self);
TColor TPLPlate_GetDrawColorBackground(TPLPlate self);
void TPLPlate_GetDrawBorderColors(TPLPlate self, TColor out_colors[SLIM_STYLE_EDGES]);
TPWSDrawColors * TPLPlate_GetDrawColors(TPLPlate self);
slim_int TPLPlate_GetControlType(TPLPlate self);
TColor TPLPlate_GetCenterColor(TPLPlate self, TPLSkin in_skin);
void TPLPlate_CalcDrawColors(TPLPlate self, slim_int in_drawtype, slim_int in_state, TPLSkin in_skin, void (*in_default_proc)(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status));
#endif

/* plpws.c */

#ifdef SLIM_CONFIG_USE_PLATE
void TPWSContext_NotifyPaneResize(TPWSContext *self, TBrowserWindow *in_browser_window, TBrowserPane *in_browser_pane);
void TPWSContext_NotifyPaneRevalidate(TPWSContext *self, TBrowserWindow *in_browser_window, TBrowserPane *in_browser_pane);
void TPWSContext_NotifyPaneInvalRect(TPWSContext *self, TBrowserPane *in_browser_pane, TRect *in_r);
void PWS_NotifyControlUpdateFocusProc(TAWSControl in_control);
#ifdef SLIM_CONFIG_USE_OFFSCREEN
void TPWSContext_SetVirtualVisibleRect(TPWSContext *self, TRect *in_r);
void TPWSContext_UnsetVirtualVisibleRect(TPWSContext *self);
#endif
slim_bool TPWSContext_PrepareTranslucentDrawContext(TPWSContext *self, TAWSPane in_pane, TRect *in_r, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc);
void TPWSContext_TidyTranslucentDrawContext(TPWSContext *self, TAWSPane in_pane, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc);
TAWSSplitter PWS_NewSplitter(TAWSSplitter in_native_splitter, TAWSPane in_rootpane);
void PWS_DeleteSplitter(TAWSSplitter in_splitter);
TAWSPane PWS_NewRootPaneX(TAWSPane in_native_rootpane, TBrowserWindow *in_browser_window, slim_int in_dev);
TAWSPane PWS_NewRootPane(TAWSPane in_native_rootpane, TBrowserWindow *in_browser_window);
void PWS_DeleteRootPane(TAWSPane in_rootpane);
void PWSCheckHoversOverWrite(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r);
void PWSGetRootPaneClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r);
void PWSSetRootPaneClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r);
void PWSGetPaneGeometryIncludeScrollbar(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
void PWSGetPaneVirtualGeometryIncludeScrollbar(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
void PWS_SetInterface(TAWSInterface *out_awsif, TAWSEmbedInterface *out_awsembedif, TPWSInterface *in_pwsif, TPWSEmbedInterface *in_pwsembedif);
TAWSControl PWS_NewProg(TAWSPane in_pane);
void PWS_DeleteProg(TAWSPane in_pane, TAWSControl in_control);
void PWS_ShowProg(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_bool in_show);
void PWS_MoveProgTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_x, slim_int in_y);
slim_bool PWS_SetProgAttr(TAWSControl in_control, TPageInputValue *in_value);
#endif

/* plskin.c */

#ifdef SLIM_CONFIG_USE_PLATE
TPLSkinManager PLSkinManager_New(void);
void TPLSkinManager_Delete(TPLSkinManager self);
slim_bool TPLSkinManager_Reset(TPLSkinManager self);
slim_bool TPLSkinManager_RegisterSkin(TPLSkinManager self, slim_int in_compo_type, slim_int in_state_flag, slim_int in_id, slim_int in_size_from, slim_int in_size_to, TPLSkin in_skin);
slim_bool TPLSkinManager_UnregisterSkin(TPLSkinManager self, TPLSkin in_skin);
TPLSkin TPLSkinManager_GetSkin(TPLSkinManager self, slim_int in_compo_type, slim_int in_state_flag, slim_int in_id, slim_int in_size);
TPLSkin PLSkin_New(void);
void TPLSkin_Delete(TPLSkin self);
slim_bool TPLSkin_SetSeparate(TPLSkin self, slim_int in_x1, slim_int in_x2, slim_int in_y1, slim_int in_y2);
slim_bool TPLSkin_SetCenterType(TPLSkin self, slim_int in_center_type, TColor in_center_color);
TWWWPixelMap * TPLSkin_GetPixelMap(TPLSkin self);
void TPLSkin_SetPixelMap(TPLSkin self, TWWWPixelMap *in_pixmap);
void TPLSkin_GetSrcRect(TPLSkin self, slim_int in_position, TRect *out_rect);
void TPLSkin_GetDestRect(TPLSkin self, slim_int in_position, TRect *in_bound_rect, TRect *out_rect);
void TPLSkin_SetType(TPLSkin self, slim_int in_type);
slim_int TPLSkin_GetType(TPLSkin self);
void TPLSkin_GetSkinSize(TPLSkin self, slim_int *out_width, slim_int *out_height);
slim_bool TPLSkin_GetCenterType(TPLSkin self);
TColor TPLSkin_GetCenterColor(TPLSkin self);
void TPLSkin_SetAuxData(TPLSkin self, slim_opaque in_aux_data);
slim_opaque TPLSkin_GetAuxData(TPLSkin self);
void TPLSkin_SetPix(TPLSkin self, slim_pix in_pix);
slim_pix TPLSkin_GetPix(TPLSkin self);
void TPLSkin_Cache_SetEnabled(TPLSkin self, slim_bool in_cache_enable);
slim_bool TPLSkin_Cache_GetEnabled(TPLSkin self);
slim_bool TPLSkin_Cache_MakePixelMapPartial(TPLSkin self, TRect *in_partial_rect);
slim_bool TPLSkin_Cache_MakePixelMapStretch(TPLSkin self, slim_int in_width, slim_int in_height);
slim_bool TPLSkin_Cache_MakePixelMapCustom(TPLSkin self, TWWWPixelMap *in_pixmap, slim_int in_id, slim_int in_width, slim_int in_height);
TWWWPixelMap * TPLSkin_Cache_GetPixelMapPartial(TPLSkin self, TRect *in_partial_rect);
TWWWPixelMap * TPLSkin_Cache_GetPixelMapStretch(TPLSkin self, slim_int in_width, slim_int in_height);
TWWWPixelMap * TPLSkin_Cache_GetPixelMapCustom(TPLSkin self, slim_int in_id, slim_int in_width, slim_int in_height);
void TPLSkin_Cache_Clear(TPLSkin self);
void TPLSkin_SetPixelMapFinalizeProc(TPLSkin self, void (*in_pixelmap_finalize_proc)(TWWWPixelMap *in_pixmap));
void TPLSkin_SetAuxDataFinalizeProc(TPLSkin self, void (*in_aux_data_finalize_proc)(slim_opaque in_aux_data));
#ifdef SLIM_CONFIG_DEBUG
slim_bool PLSkinManager_UnitTest(void);
#endif	/* SLIM_CONFIG_DEBUG */
#endif

/* plsplitter.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TPLGlobal_ClassSplitter_Initialize(TPLGlobal *self);
void TPLGlobal_ClassSplitter_Finalize(TPLGlobal *self);
slim_bool TPLSplitter_AddPane(TPLPlate self, TPLPlate in_pane);
void TPLSplitter_SetRoot(TPLPlate self, TPLPlate in_rootpane);
TPLPlate TPLSplitter_GetRoot(TPLPlate self);
slim_bool TPLSplitter_IsRoot(TPLPlate self);
#endif

/* plstyle.c */

#ifdef SLIM_CONFIG_USE_PLATE
TPLStyleManager * PLStyleManager_New(TPLGlobal *in_global);
void TPLStyleManager_Delete(TPLStyleManager *self);
slim_bool TPLStyleManager_SetResource(TPLStyleManager *self, void *in_resource, slim_int in_resource_size);
void * TPLStyleManager_UnsetResource(TPLStyleManager *self);
slim_bool TPLStyleManager_Apply(TPLStyleManager *self, slim_bool in_skin_regist);
#endif	/* SLIM_CONFIG_USE_PLATE */

/* plstyle_default.c */

#ifdef SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE
void PLDefaultStyle_GetDefaultStyle(slim_byte **out_ptr, slim_int *out_size);
#else  /* SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE */
void PLDefaultStyle_GetDefaultStyle(slim_byte **out_ptr, slim_int *out_size);
#endif	/* SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE */
