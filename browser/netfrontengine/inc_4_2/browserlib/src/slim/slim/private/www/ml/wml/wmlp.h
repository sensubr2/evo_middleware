/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_browser_wmlcontext.c */

void TWMLVarTable_UseX(TWMLVarTable *self, slim_bool in_use);
slim_bool TWMLContext_IsLoop(TWMLContext *self);
slim_opaque TWMLContext_SetGetVarX(TWMLContext *self, slim_int in_charset, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len, slim_bool in_pending, slim_int in_get);
void TWMLContext_NextContentIsNotWML(TWMLContext *self);
void TWMLContext_Renovate(TWMLContext *self);
void TWMLContext_SetCurrentVarTable(TWMLContext *self, TWMLVarTable *in_table);
slim_bool TWMLContext_NewContext( TWMLContext *self );
void TWMLContext_ClearPendingVar(TWMLContext *self);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
void TWMLContext_ClearCurrentVar(TWMLContext *self);
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
void TWMLContext_MergePendingVar( TWMLContext *self );
void TWMLContext_Tidy( TWMLContext *self );
slim_bool TWMLContext_Init( TWMLContext *self, TWMLContextClass *in_class);
void WMLContext_Initialize(TWMLContextClass *in_class);
TWMLContext * TBrowserWindow_WMLContext(TBrowserWindow *self);

/* slim_command_wml.c */

void TBrowserCommand_TidyWMLError(TBrowserCommand *self);

/* slim_outline_wml.c */

void WMLInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TWMLElementInfo * TOutlineNameID_ToWMLElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TWMLElementInfo * TOutlineItem_GetWMLElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TWMLElementInfo * TPageOutline_WMLElementInfo(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_NewWMLElement(TPageOutline *self, TWMLElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset);
TWMLAttrInfo * TOutlineNameID_ToWMLAttrInfo(TOutlineNameID *self);
slim_bool TOutlineAttributes_AppendWMLItem(TOutlineAttributes *self, TPageOutline *in_outline, TOutlineNameID *in_elem_nameid, TWMLAttrInfo *in_info, slim_char *in_val, slim_int in_len, slim_int *out_kind);

/* slim_parser_wml.c */

void TWMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TWMLParser_BackByError(TWMLParser *self);
slim_int TWMLParser_FindAncestorX(TWMLParser *self, slim_opaque in_tk_or_flag, TWMLElementInfo **out_info, slim_int in_which);
void TWMLParser_DepthClose(TWMLParser *self, slim_int in_depth);
void TWMLParser_Restart(TWMLParser *self);
void TWMLParser_Tidy( TContentParser *base );
void WMLParser_Initialize(TWMLParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextXMLReaderClass *in_textxmlreader, TBinaryXMLReaderClass *in_binaryxmlreader, TWMLTokenResolverClass *in_tokenresolver_class);
void WMLParser_Finalize(TWMLParserClass *in_class);
void TWMLTokenResolver_Init(TWMLTokenResolver *self, TWMLTokenResolverClass *in_class, slim_opaque in_userdata);
void WMLTokenResolver_Initialize(TWMLTokenResolverClass *in_class);
void WMLTokenResolver_Finalize(TWMLTokenResolverClass *in_class);

/* slim_pmaker_wml.c */

TString TWMLPageMaker_ConvertCharsetSS(TWMLPageMaker *self, slim_char *in_str, slim_int in_len, slim_int in_tocharset);
TString TWMLPageMaker_ConvertCharsetTS(TWMLPageMaker *self, TString in_str, slim_int in_tocharset);
TWMLElementInfo * TWMLPageMaker_GetElementInfo( TWMLPageMaker *self, slim_pix pix );
slim_int TWMLPageMaker_LastAction(TWMLPageMaker *self);
slim_pix TWMLPageMaker_HeadPix(TWMLPageMaker *self);
slim_pix TWMLPageMaker_TemplatePix(TWMLPageMaker *self);
TWMLContext * TWMLPageMaker_WMLContext(TWMLPageMaker *self);
slim_bool TPageOutline_MoveChildlen(TPageOutline *self, slim_pix src_pix, slim_pix dest_pix);
slim_bool TWMLPageMaker_FindAncestorByID(TWMLPageMaker *self, slim_pix in_pix, slim_int in_ID, slim_pix *out_pix );
slim_bool TWMLPageMaker_FindChildByID(TWMLPageMaker *self, slim_pix in_pix, slim_int in_ID, slim_pix *out_pix );
slim_bool TPageOutline_StartReadWMLAttr(TPageOutline *self, TOutlineAttributesReader *in_reader, slim_pix in_pix);
void slim_split_filename_ss(slim_split_ss *inout_ss, slim_int in_delim);
void TWMLCardInfo_Tidy( TWMLCardInfo *self );
void TWMLCardInfo_Init( TWMLCardInfo *self );
void WMLPageMaker_Initialize(TWMLPageMakerClass *in_class);
void WMLPageMaker_Finalize(TWMLPageMakerClass *in_class);
void WMLPageMaker_InitNetDocProcessor( TNetDocProcessorClass *procclass );

/* slim_pmaker_wml_event.c */

slim_bool TWMLPageMaker_AddTransitListenerX(TWMLPageMaker *self, slim_pix in_pix, slim_int in_type, slim_int in_event);
void TWMLPageEventListener_Transit_TidyProc(TPageEventListener_CallBack *in_listener);
void TWMLPageEventListener_Transit_HandleProc(TPageDepot *depot, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event);
slim_bool TWMLPageMaker_OnEnterEvent(TWMLPageMaker *self);
slim_bool TWMLTimer_Expire(TWMLTimer *self);
void TWMLPageMaker_SetVariableByTimerElement(TWMLPageMaker *self);
void TWMLPageMaker_SaveTimerInterval(TWMLPageMaker *self);
void TWMLPageMaker_StartTimer(TWMLPageMaker *self);
void TWMLPageMaker_RemoveTimer(TWMLPageMaker *self);
slim_bool TWMLOnPickInfo_Build(TWMLOnPickInfo *self, TWMLPageMaker *in_maker, TPtrArray *in_option, slim_bool in_is_multi);
void TWMLOnPickInfo_Tidy(TWMLOnPickInfo *self);
void PageEventListener_WMLOnPick_TidyProc(TPageEventListener_CallBack *in_listener);
void PageEventListener_WMLOnPick_HandleProc( TPageDepot *depot, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event);

/* slim_pmaker_wml_format.c */

slim_pix TWMLPageMaker_GetEditorPix( TWMLPageMaker *self, slim_pix pix );
slim_pix TWMLPageMaker_GetDepotPix( TWMLPageMaker *self, slim_pix pix );
slim_pix TWMLPageMaker_GetParentEditorPix( TWMLPageMaker *self, slim_pix pix );
slim_bool TWMLPageMaker_OpenANY(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style);
slim_bool TWMLPageMaker_OpenBR(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyle *in_style);
slim_bool TWMLPageMaker_OpenTextBox(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *item);
slim_int TWMLPageMaker_FormatCard(TWMLPageMaker *self);

/* slim_pmaker_wml_format_do.c */

slim_bool TWMLPageMaker_FormatDoButton(TWMLPageMaker *self);

/* slim_pmaker_wml_format_input.c */

slim_bool TWMLPageMaker_OpenInput(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item,TElementStyle *in_style );
slim_bool TWMLPageMaker_OpenSelect(TWMLPageMaker *self, slim_pix in_pix,TWMLBoxItem *in_item, TElementStyle *in_style );

/* slim_pmaker_wml_format_style.c */

slim_int TWMLPageMaker_LookUpCSSStyle(TWMLPageMaker *self, TWMLBoxItem *in_item, slim_pix *out_style_pix);
slim_bool TWMLPageMaker_StyleAnchorX(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init, slim_bool in_valid);
slim_bool TWMLPageMaker_Default_InitStyle(TPageMaker *in_self, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init);
slim_bool TWMLPageMaker_PrepareElementStyle(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *out_style);
slim_bool TWMLPageMaker_PanaCompatible_InitStyle(TPageMaker *self, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init);

/* slim_pmaker_wml_format_table.c */

slim_bool TWMLPageMaker_OpenTable(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style );
slim_bool TWMLPageMaker_OpenTCAPTION(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_box, TElementStyle *in_style);
slim_bool TWMLPageMaker_OpenTBody(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style );
slim_bool TWMLPageMaker_OpenTRow(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style );
slim_bool TWMLPageMaker_OpenTCell(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *in_style );

/* slim_pmaker_wml_input.c */

TString TWMLPageMaker_GetInputValue(TWMLPageMaker *self, slim_pix elempix);
slim_bool TWMLPageMaker_IsEmptyOK(TWMLPageMaker *self, slim_pix input_pix);
slim_int TWMLPageMaker_ValidateInputValue(TWMLPageMaker *self, slim_pix input_pix, TString in_text);
void TWMLPageMaker_WarnInvalidInput(TWMLPageMaker *self, TString in_text, slim_pix input_pix, slim_int in_why );
slim_int TWMLPageMaker_CheckInputNode(TWMLPageMaker *self, slim_pix in_pix, slim_int in_flag, TString *out_text);
slim_bool TWMLPageMaker_IsMultipleSelect(TWMLPageMaker *self, slim_pix elempix);
slim_bool TWMLPageMaker_CollectSelectedOption(TWMLPageMaker *self, slim_pix select_pix, TPtrArray *options );
slim_int TWMLPageMaker_RadioOptionIndex(TPageDepot *self, slim_pix in_element_pix, slim_pix in_page_input_pix);
slim_int TWMLPageMaker_GetSelectValue(TWMLPageMaker *self, slim_pix elempix, TString out_value, TString out_ivalue);
slim_bool TWMLPageMaker_CollectInputValueInCard(TWMLPageMaker *self, slim_int in_flag);

/* slim_pmaker_wml_transition.c */

slim_int TWMLPageMaker_FindTransitAction( TWMLPageMaker *self, slim_pix pix, slim_pix *out_pix );
void WMLTransitInfo_Init( TWMLTransitInfo *self );
void TWMLTransitInfo_Build( TWMLTransitInfo *self, TWMLPageMaker *maker, slim_pix elempix, slim_int transit_trigger );
void TWMLTransitInfo_Tidy( TWMLTransitInfo *self );
void TWMLPageMaker_SetExitTriggerPix(TWMLPageMaker *self, slim_pix in_trigger);
void TWMLPageMaker_SetExitTriggerType(TWMLPageMaker *self, slim_int in_type);
void TWMLPageMaker_SetExitTriggerFlag(TWMLPageMaker *self, slim_int in_flag);
slim_bool TWMLPageMaker_Transit(TWMLPageMaker *self, TWMLTransitInfo *info );
slim_int TWMLPageMaker_EnterCard(TWMLPageMaker *self);
slim_bool TWMLPageMaker_CanExitCard(TWMLPageMaker *self);
slim_bool TWMLPageMaker_ExitCard(TWMLPageMaker *self, slim_int in_reason);

/* slim_pmaker_wml_variable.c */

slim_int TWMLPageMaker_SetVariableByNode(TWMLPageMaker *self, slim_pix in_pix);
slim_bool TWMLPageMaker_SetVarSS(TWMLPageMaker *self, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len, slim_bool in_pending );
slim_bool TWMLPageMaker_SetVarTS(TWMLPageMaker *self, TString in_name, TString in_value, slim_bool in_pending );
TString TWMLPageMaker_GetVar(TWMLPageMaker *self, slim_char *in_name, slim_int in_name_len );
slim_int TWMLPageMaker_ExpandVarNode_Elem(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem_Element *in_item, TSpecArray *in_array, slim_int in_tocharset);
slim_int TWMLPageMaker_ExpandVarNodeInChildren(TWMLPageMaker *self, slim_pix in_pix);

/* slim_token_wmlat0.c */

TWMLAttrInfo * WMLAttrInfo_FindSSGeneric(slim_char *in_s, slim_int in_slen, slim_bool in_case);

/* slim_token_wmlel0.c */

TWMLElementInfo * WMLElementInfo_FindSSGeneric(slim_char *in_s, slim_int in_slen, slim_bool in_case);

/* slim_token_wmlvl0.c */


/* slim_wml.c */

slim_int THTTPChannel_WP_DetermineRetriever(TContentChannelClass *in_class, TURLString in_url, slim_int in_method, TPostData in_post_data, slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type);
void TBrowserPane_WP_CloseNextContent(TBrowserPane *self, slim_int in_case);
slim_int TBrowser_WP_PaneHandleNextContent(TBrowser *self, TBrowserPane *in_pane);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
slim_int TContentDeterminer_WMLScript_AdoptMIMEType(TContentDeterminer *self, slim_bool in_first_time, slim_bool in_final);
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

/* slim_wmlattr.c */

