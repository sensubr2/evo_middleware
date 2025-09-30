/*
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_browser_app_smil.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool TBrowserPane_SMILSaveOne(TBrowserPane *self, TSMILContext *out_context);
slim_bool TBrowserPane_SMILRestoreOne(TBrowserPane *self, TSMILContext *in_context);
slim_bool TBrowserPane_SMILRestoreToNextOne(TBrowserPane *self, TSMILContext *in_context);
slim_int TBrowserPane_SMILTopSeqNum(TBrowserPane *self);
slim_int TBrowserPane_SMILCurrentSeqIndex(TBrowserPane *self);
slim_bool TBrowserPane_SMILPlayIndexNodeOne(TBrowserPane *self, slim_int in_index);
slim_bool TBrowserPane_SMILReplayCurrentNodeOne(TBrowserPane *self);
slim_bool TBrowserPane_SMILPlayPrevNodeOne(TBrowserPane *self);
slim_bool TBrowserPane_SMILPlayNextNodeOne(TBrowserPane *self);
slim_int TBrowserPane_SMILGetMinTimerCount(TBrowserPane *self);
#endif /* SLIM_CONFIG_USE_SMIL */

/* slim_parser_smil.c */

#ifdef SLIM_CONFIG_USE_SMIL
void SMILInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
void TSMILSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
TSMILElementInfo * TOutlineNameID_ToSMILElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TSMILElementInfo * TOutlineItem_GetSMILElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TSMILAttrInfo * TOutlineNameID_ToSMILAttrInfo(TOutlineNameID *self);
slim_short TOutline_SMIL_TKID(TOutlineItem *in_item);
slim_pix TPageOutline_NewSMILElement(TPageOutline *self, TSMILElementInfo *in_info, slim_pix in_attr_pix, slim_int in_offset);
slim_bool TSMILParser_FindAttrIDSS(TSMILParser *self, slim_short in_elem_id, slim_char *in_s, slim_int in_len, slim_short *out_result);
TSMILElementInfo * TPageOutline_SMILElementInfo(TPageOutline *self, slim_pix in_pix);
slim_bool TSMILParser_OpenDocument(TSMILParser *self );
void TSMILParser_BackByError(TSMILParser *self);
void SMILParser_Initialize( TSMILParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextXMLReaderClass *in_textxmlreader);
void SMILParser_Finalize(TSMILParserClass *in_class);
void TSMILParser_Restart(TSMILParser *self);
slim_bool TSMILParser_Initialize( TContentParser *base, TContentParserClass *in_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline );
void TSMILParser_Tidy( TContentParser *base );
#endif /*SLIM_CONFIG_USE_SMIL*/

/* slim_parser_smil_text.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool TSMILTextParser_AddAnchorText(TSMILTextParser *self, slim_char *in_url, slim_int in_url_len, slim_char *in_text, slim_int in_text_len, slim_int in_offset);
slim_int TPSMILTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data);
slim_bool PSMILTextTokenHandler_AddProc(TPTextTokenHandlerClass *in_class, slim_int in_type, SMILTextParser_HandleTokenProc in_proc);
slim_bool PSMILTextTokenHandler_Initialize(TPSMILTextTokenHandlerClass *in_class);
void PSMILTextTokenHandler_Finalize(TPSMILTextTokenHandlerClass *in_class);
slim_int TSMILTextParser_Parse(TContentParser *in_self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_bool in_eod, slim_int *out_consume);
void TSMILTextParser_Tidy( TContentParser *base );
slim_bool TSMILTextParser_Initialize(TSMILTextParser *self, TSMILTextParserClass *self_class, TContent in_content, TNetDoc *in_netdoc, TPageOutline *in_outline );
slim_bool SMILTextParser_Initialize(TSMILTextParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time);
void SMILTextParser_Finalize(TSMILTextParserClass *in_class);
#endif

/* slim_pmaker_smil.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool slim_smil_format_pix_string(TString inout_str, slim_pix in_pix);
TSMILElementInfo * TSMILPageMaker_GetElementInfo(TSMILPageMaker *self, slim_pix in_box_pix);
slim_bool TSMILPageMaker_IsValidURI(TSMILPageMaker *self, slim_pix in_box_pix, TURLString in_url);
slim_int TSMILPageMaker_GetActuateType(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_SetLocationSS(TSMILPageMaker *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILPMakeCmdQueue_Initialize(TSMILPMakeCmdQueue *self);
void TSMILPMakeCmdQueue_Finalize(TSMILPMakeCmdQueue *self);
slim_int TSMILPMakeCmdQueue_Push(TSMILPMakeCmdQueue *self, TSMILPMakeCmd *in_cmd);
slim_int TSMILPMakeCmdQueue_Peek(TSMILPMakeCmdQueue *self, TSMILPMakeCmd *out_cmd);
slim_int TSMILPMakeCmdQueue_Get(TSMILPMakeCmdQueue *self, TSMILPMakeCmd *out_cmd);
slim_bool TSMILPMakeCmdQueue_IsEmpty(TSMILPMakeCmdQueue *self);
slim_int TSMILPageMaker_PostPMakeCmd(TSMILPageMaker *self, TSMILPMakeCmd *in_cmd);
void TSMILPageMaker_BlurFocus(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_GetAccessKeyAttr(TSMILPageMaker *self, slim_pix in_box_pix, slim_int *out_letter);
TURLString TSMILPageMaker_GetHrefAttr(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_GetTargetAttr(TSMILPageMaker *self, slim_pix in_box_pix, TFixedString *out_str);
slim_int TSMILPageMaker_GetTabIndexAttr(TSMILPageMaker *self, slim_pix in_box_pix, slim_int *out_index);
slim_pix TSMILPageMaker_CreateAreaEventTarget(TSMILPageMaker *self, slim_pix in_box_pix, slim_int in_pseudo);
slim_int TSMILPageMaker_AppendAreaSrcAnchorListener(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_target_pix, TURLString in_href);
slim_bool TSMILPageMaker_HasChildElementWithTKID(TSMILPageMaker *self, slim_pix in_box_pix, slim_int in_child_tkid);
slim_pix TSMILPageMaker_NewPixNamedMap(TSMILPageMaker *self, slim_pix in_box_pix);
slim_pix TSMILPageMaker_FindPixNamedMap(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_OpenArea(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_AppendElement(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_RemoveElementNEW(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_ActuateElement(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_PageMakeProgress(TSMILPageMaker *self);
slim_int TSMILPageMaker_NotifyBaseTimeToAreas(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_PostAppendAreaElement(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_PostRemoveAreaElement(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_PostFreezeAreaElement(TSMILPageMaker *self, slim_pix in_box_pix);
slim_int TSMILPageMaker_PostActuateAreaElement(TSMILPageMaker *self, slim_pix in_box_pix);
void TSMILPageMaker_NotifyContentSizeOver(TSMILPageMaker *self);
void TSMILPageMaker_SetError(TSMILPageMaker *self, slim_int in_flag);
slim_int TSMILPageMaker_BlendColor(slim_int in_fg, slim_int in_bg, slim_int in_percent);
slim_bool TSMILPageMaker_AppendMediaElementDefault(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box, slim_pix *inout_element_pix);
TSMILParser * TSMILPageMaker_Parser(TSMILPageMaker *self);
void TSMILPageMaker_SetCSSStyleX(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_css_pix, slim_int in_type);
slim_bool styleInit_Init(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, TElementStyle *in_style, TElementStyle *in_empty_style, slim_byte in_style_type);
slim_bool styleInit_End(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, TElementStyle *in_empty_style);
slim_bool TSMILPageMaker_AttrValueToInt(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_int in_tkid, slim_int *out_val);
slim_int slim_ss_to_unit(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len);
slim_int slim_ss_atoi_with_unit(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len, slim_int *out_unit);
slim_bool TSMILPageMaker_FindLengthAttr(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_int in_tkid, slim_int *out_val, slim_int *out_unit);
slim_bool TSMILPageMaker_AttrValueToColor(TSMILPageMaker *self, TSMILBox *in_box, slim_char *in_contstr, slim_int in_tkid, TColor *out_val, slim_bool *out_inherit);
TWWWImage TPageDepot_PageImageToWWWImage(TPageDepot *self, slim_pix in_page_pix);
slim_int TPageDepot_ImageInclusionFlag(TPageDepot *self, slim_pix in_page_image_pix);
slim_bool TSMILPageMaker_InitImageElementStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
slim_bool TSMILPageMaker_DefaultStyleDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap);
slim_bool TSMILPageMaker_DefaultStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap);
slim_bool TSMILPageMaker_AttrStyle(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap );
slim_bool TSMILPageMaker_AttrStyleDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap );
slim_int TSMILPageMaker_SetSystemSoundVolume(TSMILPageMaker *self, slim_int in_volume);
slim_bool TSMILPageMaker_StyleByParam(TSMILPageMaker *self, TElementStyleInitializer *in_style_init, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_InitStyle(TSMILPageMaker *self, TElementStyle *out_style, slim_pix in_pix, TSMILBox *in_box, slim_bool in_mediap);
void TSMILPageMaker_FormatAll(TSMILPageMaker *self);
void TSMILPageMaker_FormatAllIfNecessory( TSMILPageMaker *self );
slim_pix TSMILPageMaker_GetEditorElement( TSMILPageMaker *self,slim_pix pix );
void TSMILPageMaker_SetEditorElement(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_elem_pix);
slim_int TSMILPageMaker_ParseText(TSMILPageMaker *self, TContent in_content, slim_pix* out_root_pix);
slim_bool TSMILPageMaker_PeekRootLayoutAttribute(TSMILPageMaker *self, slim_int in_atid, slim_int *out_value, slim_int *out_unit);
slim_bool TSMILPageMaker_RegisterRegionBoxDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_RegisterRegionBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_int TSMILBox_SimpleDur(TSMILBox *in_box);
void TSMILBox_Tidy(TSMILBox *self);
void TSMILPageMaker_DeleteMediaInfo(TSMILPageMaker *self, TSMILBox_MediaElement *in_box);
slim_int TSMILPageMaker_GetDocTickCount(TSMILPageMaker *self);
slim_int TSMILPageMaker_Progress(TPageMaker *base);
void SMILPageMaker_InitNetDocProcessor( TNetDocProcessorClass *procclass );
void TSMILPageMaker_ClearNoDrawArea(TSMILPageMaker *self);
void TSMILPageMaker_SetNoDrawArea(TSMILPageMaker *self, TRect *in_rect);
slim_bool TSMILPageMaker_HasNoDrawArea(TSMILPageMaker *self);
void SMILPageMaker_Initialize(TSMILPageMakerClass *in_class );
slim_int TSMILBox_ActiveDur(TSMILBox *in_box, TSMILPageMaker *in_maker);
slim_int TSMILBox_GetDisplayDuration(TSMILBox *self, TSMILPageMaker *in_maker);
slim_bool TSMILBox_IsMedia( TSMILBox *item );
slim_bool TSMILBox_IsPlayable( TSMILBox *item );
slim_bool TSMILBox_IsFittable( TSMILBox *item );
slim_pix TSMILPageMaker_GetEditorPix( TSMILPageMaker *self, slim_pix in_pix );
slim_pix TSMILPageMaker_GetRegionPix(TSMILPageMaker *self, TSMILBox *in_box);
slim_pix prepareParent(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_pix);
slim_bool TSMILPageMaker_AppendMediaElement(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box, slim_pix *inout_element_pix);
slim_bool TSMILBox_TextElement_IsInclusionAvail(TSMILBox *self, TSMILPageMaker *in_maker);
slim_bool TSMILPageMaker_PlayTextDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
slim_bool TSMILPageMaker_PlayAudioDefault(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
slim_bool TSMILPageMaker_PlayAudio(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
slim_bool TSMILPageMaker_PluginGetValue(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int in_type, slim_int *out_value);
slim_bool TSMILPageMaker_PluginSetValue(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int in_type, void *in_value);
slim_int TSMILPageMaker_PluginSetValueAll(TSMILPageMaker *self, slim_int in_type, void *in_value);
slim_bool TSMILPageMaker_IsPluginFrozen(TSMILPageMaker *self, slim_pix in_instance);
slim_bool TSMILPageMaker_PluginSetSoundLevel(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int *value);
slim_bool TSMILPageMaker_PeekRegionSoundLevel(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int *out_level);
slim_int TSMILPageMaker_RegionSoundAlign(TSMILPageMaker *self, slim_pix in_box_pix, slim_int *out_align);
slim_int TSMILPageMaker_FireRepeatEvent(TSMILPageMaker *self, slim_pix in_pix, slim_int in_iteration);
slim_pix TSMILPageMaker_RegisterTimer(TSMILPageMaker *self, slim_pix in_pix , TSMILBox *in_box, slim_int in_interval, slim_int in_type);
slim_bool TSMILPageMaker_UnscheduleTimer(TSMILPageMaker *self, slim_pix in_timer_pix);
slim_bool TSMILPageMaker_RemoveTimer(TSMILPageMaker *self, slim_pix in_timer_pix);
slim_bool TSMILPageMaker_FreezeAnimation(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_int TSMILPageMaker_ExpireTimerBurst(TSMILPageMaker *self);
slim_int TSMILTimer_Expire( TSMILTimer *self );
slim_bool TSMILPageMaker_StartElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
void TPageEditor_LoseFocusTarget(TPageEditor *self, slim_pix in_editor_pix);
slim_bool TPageEditor_ChangeStyleNoFlush(TPageEditor *self, slim_pix in_element_pix, void *in_style_tuple);
slim_pix TPageEditor_ParaFromElement(TPageEditor *self, slim_pix in_element_pix);
slim_bool TPageEditor_DeleteBox(TPageEditor *editor, slim_pix in_editor_pix);
slim_bool TPageEditor_HideBox(TPageEditor *editor, slim_pix in_editor_pix);
slim_bool TSMILPageMaker_IsAnchor(TSMILPageMaker *self, slim_pix in_pix);
void TSMILPageMaker_DeletePageImageImmediate(TSMILPageMaker *self, slim_pix in_pix);
void TSMILPageMaker_DeletePageImage(TSMILPageMaker *self, slim_pix in_pix);
slim_bool TSMILPageMaker_IsMinTimerRegistered(TSMILPageMaker *self, slim_pix in_pix);
slim_bool TSMILPageMaker_RemoveElement(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_pix TSMILPageMaker_GetSmilElemPix(TSMILPageMaker *self);
void TSMILPageMaker_NotifyEndToParent(TSMILPageMaker *self, slim_pix in_current_pix);
TColor TSMILPageMaker_GetRootLayoutBGColor(TSMILPageMaker *self);
slim_bool TSMILPageMaker_UnactivateAll(TSMILPageMaker *self);
slim_bool TSMILPageMaker_ActivateElement(TSMILPageMaker *self, slim_pix in_pix);
slim_bool TSMILPageMaker_ReplayCurrentNode(TSMILPageMaker *self);
slim_bool TSMILPageMaker_PrevNode( TSMILPageMaker *self);
slim_bool TSMILPageMaker_NextNode( TSMILPageMaker *self);
slim_bool TSMILPageMaker_PlayIndexNode( TSMILPageMaker *self, slim_int in_index);
slim_int TSMILPageMaker_CurrentSeqIndex(TSMILPageMaker *self);
slim_bool TSMILPageMaker_Save(TSMILPageMaker *self, TSMILContext *out_context);
slim_bool TSMILPageMaker_RestoreX(TSMILPageMaker *self, TSMILContext *in_context, slim_int in_skip);
slim_bool TSMILPageMaker_Restore(TSMILPageMaker *self, TSMILContext *in_context);
slim_bool TSMILPageMaker_RestoreToNext(TSMILPageMaker *self, TSMILContext *in_context);
slim_int TSMILPageMaker_TopSeqNum(TSMILPageMaker *self);
slim_int TSMILPageMaker_GetMinTimerCount(TSMILPageMaker *self);
slim_int TSMILPageMaker_GetMetaContent(TSMILPageMaker *self, slim_char *in_s, slim_int in_len, slim_char *in_buf, slim_int in_buf_len, slim_int *out_len);
slim_int TSMILPageMaker_PausePluginAll(TSMILPageMaker *self);
slim_int TSMILPageMaker_ResumePluginAll(TSMILPageMaker *self);
slim_int TSMILPageMaker_Pause(TSMILPageMaker *self);
slim_int TSMILPageMaker_Resume(TSMILPageMaker *self);
slim_bool TSMILPageMaker_IsPaused(TSMILPageMaker *self);
slim_int TSMILPageMaker_GetMediaInfoIterX(TSMILPageMaker *self, slim_pix in_box_pix, TSMILMediaInfoIterator *out_iter);
slim_int TSMILPageMaker_GetCurrMediaInfoIter(TSMILPageMaker *self, TSMILMediaInfoIterator *out_iter);
slim_int TSMILPageMaker_GetMediaInfoIterByIndex(TSMILPageMaker *self, slim_int in_index, TSMILMediaInfoIterator *out_iter);
slim_bool slim_ss_clock_value(slim_char *in_s, slim_int in_len, slim_int *out_clock_value);
slim_bool slim_ss_timing_value(slim_char *in_s, slim_int in_len, slim_int *out_clock_value);
#endif /*SLIM_CONFIG_USE_SMIL*/

/* slim_pmaker_smil_animate.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool TSMILBox_IsAnimatable(TSMILBox *self);
slim_bool TSMILPageMaker_InitAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_GetTupleByAttrID(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_id, TStyleTuple *out_tuple);
slim_bool TSMILBox_IsVisible(TSMILBox *self, TSMILPageMaker *in_maker);
slim_bool TSMILPageMaker_ChangeStyle(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILAnimateCtx *in_anim_ctx, TStyleTuple *in_tuple);
void TSMILPageMaker_AnimateRemoveCtx(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_timer_target, slim_pix in_timer_pix);
void TSMILPageMaker_StopAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_StartAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
TColor TSMILPageMaker_BlendColorARGB32(TColor in_fg, TColor in_bg, slim_int in_percent);
slim_bool TSMILPageMaker_ExpireAnimating(TSMILPageMaker *self, slim_pix in_ctx_pix);
slim_bool TSMILPageMaker_FindImmediateAnimateFrom(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TStyleTuple *out_tuple);
void TSMILPageMaker_CheckAnimFromExceptSound(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_RewindAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_RemoveAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_FreezeAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
void TSMILPageMaker_RemoveChildAnimates(TSMILPageMaker *self, slim_pix in_media_pix, TSMILBox *in_media_box);
slim_bool TSMILPageMaker_RestartAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
#endif /* SLIM_CONFIG_USE_SMIL */

/* slim_pmaker_smil_control.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool slim_smil_is_test_attr(slim_int in_tkid);
slim_int slim_smil_control_tuple_type(slim_int in_attr_name);
slim_int slim_smil_test_ss_to_enum(slim_char *in_s, slim_int in_len, slim_int *out_enum);
slim_int slim_smil_test_ss_to_integer(slim_char *in_s, slim_int in_len, slim_int *out_val);
slim_int slim_smil_test_ss_to_screen_size(slim_char *in_s, slim_int in_len, slim_int *out_width, slim_int *out_height);
slim_bool TSMILTestValueDB_Initialize(TSMILTestValueDB *self);
void TSMILTestValueDB_Finalize(TSMILTestValueDB *self);
void TSMILTestValueDB_SetEnum(TSMILTestValueDB *self, slim_int in_attr_name, slim_int in_enum);
void TSMILTestValueDB_SetInteger(TSMILTestValueDB *self, slim_int in_attr_name, slim_int in_integer);
void TSMILTestValueDB_SetIntegerPair(TSMILTestValueDB *self, slim_int in_attr_name, slim_int in_integer1, slim_int in_integer2);
slim_int TSMILTestValueDB_SetString(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_AddStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_SetStringListString(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len, slim_char in_delim);
TString TSMILTestValueDB_GetStringListEntryString(TSMILTestValueDB *self, slim_pix in_entry_pix);
slim_bool TSMILTestValueDB_StringListEntryEqual(TSMILTestValueDB *self, slim_pix in_entry_pix, slim_char *in_s, slim_int in_len);
slim_pix TSMILTestValueDB_NextStringListEntryPix(TSMILTestValueDB *self, slim_pix in_entry_pix);
slim_int TSMILTestValueDB_GetEnum(TSMILTestValueDB *self, slim_int in_attr_name, slim_int *out_enum);
slim_int TSMILTestValueDB_GetInteger(TSMILTestValueDB *self, slim_int in_attr_name, slim_int *out_integer);
slim_int TSMILTestValueDB_GetIntegerPair(TSMILTestValueDB *self, slim_int in_attr_name, slim_int *out_integer1, slim_int *out_integer2);
slim_int TSMILTestValueDB_GetString(TSMILTestValueDB *self, slim_int in_attr_name, TString *out_str);
slim_int TSMILTestValueDB_GetStringListRoot(TSMILTestValueDB *self, slim_int in_attr_name, slim_pix *out_root_pix);
slim_pix TSMILTestValueDB_FindStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_RemoveStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name, slim_char *in_s, slim_int in_len);
slim_pix TSMILTestValueDB_FirstStringListEntry(TSMILTestValueDB *self, slim_int in_attr_name);
slim_int TSMILTestValueDB_SetSystemAudioDesc(TSMILTestValueDB *self, slim_int in_enum);
slim_int TSMILTestValueDB_SetSystemBitrate(TSMILTestValueDB *self, slim_int in_bitrate);
slim_int TSMILTestValueDB_SetSystemCaptions(TSMILTestValueDB *self, slim_int in_enum);
slim_int TSMILTestValueDB_SetSystemComponentList(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_AddSystemComponent(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_RemoveSystemComponent(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_SetSystemCPU(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_SetSystemLanguageList(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_AddSystemLanguage(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_RemoveSystemLanguage(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_SetSystemOperatingSystem(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_SetSystemOverdubOrSubtitle(TSMILTestValueDB *self, slim_int in_enum);
slim_int TSMILTestValueDB_SetSystemOverdubOrCaption(TSMILTestValueDB *self, slim_int in_enum);
slim_int TSMILTestValueDB_SetSystemRequiredList(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_AddSystemRequired(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_RemoveSystemRequired(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_int TSMILTestValueDB_SetSystemScreenDepth(TSMILTestValueDB *self, slim_int in_depth);
slim_int TSMILTestValueDB_SetSystemScreenSize(TSMILTestValueDB *self, slim_int in_width, slim_int in_height);
slim_bool TSMILTestValueDB_FindSystemAudioDesc(TSMILTestValueDB *self, slim_int *out_enum);
slim_bool TSMILTestValueDB_FindSystemBitrate(TSMILTestValueDB *self, slim_int *out_bitrate);
slim_bool TSMILTestValueDB_FindSystemCaptions(TSMILTestValueDB *self, slim_int *out_enum);
slim_bool TSMILTestValueDB_FindSystemComponent(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTestValueDB_FindSystemCPU(TSMILTestValueDB *self, TString *out_str);
slim_bool TSMILTestValueDB_FindSystemLanguage(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTestValueDB_FindSystemOperatingSystem(TSMILTestValueDB *self, TString *out_str);
slim_bool TSMILTestValueDB_FindSystemOverdubOrSubtitle(TSMILTestValueDB *self, slim_int *out_enum);
slim_bool TSMILTestValueDB_FindSystemOverdubOrCaption(TSMILTestValueDB *self, slim_int *out_enum);
slim_bool TSMILTestValueDB_FindSystemRequired(TSMILTestValueDB *self, slim_char *in_s, slim_int in_len);
slim_bool TSMILTestValueDB_FindSystemScreenDepth(TSMILTestValueDB *self, slim_int *out_depth);
slim_bool TSMILTestValueDB_FindSystemScreenSize(TSMILTestValueDB *self, slim_int *out_width, slim_int *out_height);
slim_bool TSMILPageMaker_TestSystemTestAttrOne(TSMILPageMaker *self, slim_int in_tkid, slim_char *in_s, slim_int in_len);
slim_bool TSMILPageMaker_TestSystemTestAttributes(TSMILPageMaker *self, slim_pix in_box_pix);
#endif

/* slim_pmaker_smil_trans_audio.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool TSMILPageMaker_StartTransOutAudio(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box);
void SMILPageMaker_TransitionAudioInitialize (TSMILPageMakerClass *in_class);
#endif

/* slim_pmaker_smil_trans_text.c */

#ifdef SLIM_CONFIG_USE_SMIL
slim_bool TSMILPageMaker_GetBackgroundColor(TSMILPageMaker *self, TSMILBox *in_box, TColor *out_color);
slim_bool TSMILPageMaker_WWWPixelMapInitializeWithFillColor(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect, TColor in_color);
slim_pix TSMILPageMaker_DummyImageElementPix(TSMILPageMaker *self, slim_pix in_box_pix);
slim_bool TSMILPageMaker_StartTransOutText(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box);
TColor SMILTransition_ReduceColor(TColor in_color, slim_int in_to_type);
slim_bool TSMILPageMaker_TransitionPlayText(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_dummy);
void SMILPageMaker_TransitionTextInitialize (TSMILPageMakerClass *in_class);
#endif

/* slim_pmaker_smil_transition.c */

#ifdef SLIM_CONFIG_USE_SMIL
void TransitionOneCore(slim_int in_type, slim_int in_subtype, TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region);
void TTransitionCtx_BaseInitialize(TTransitionCtx *self, slim_pix in_trans_pix, TSMILPageMaker *in_maker, slim_int in_type, TransitionOneProc in_proc, TransitionPrepareProgressProc in_prep_proc, TransitionCtxFinalizeProc in_fin_proc);
slim_pix TPageDepot_DeleteDummyPageImage(TPageDepot *self, slim_pix in_page_image_pix);
void TSMILPageMaker_TransStopAndFinalize(TSMILPageMaker *self, TSMILBox *in_box);
void TSMILPageMaker_TransitionRemoveCtx(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_timer_target, slim_pix in_timer_pix);
slim_bool TSMILPageMaker_ExpireTransition(TSMILPageMaker *self, slim_pix in_box_pix);
void TransOutOneCore(slim_int in_type, slim_int in_subtype, TColor in_fadeColor, TWWWPixelMap *in_fg_pixmap, TWWWPixelMap *in_bg_pixmap, TWWWPixelMap *out_pixmap, slim_int in_prev_percent, slim_int in_current_percent, TTransitionUpdateRegion *out_update_region);
void TSMILPageMaker_GetMediaViewRect(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TRect *out_rect);
void TTransitionUpdateRegion_Adjust(TTransitionUpdateRegion *self, slim_int in_orig_width, slim_int in_orig_height, TRect *in_dest_rect);
slim_pix TPageDepot_NewDummyImageIncl(TPageDepot *self, slim_int in_w, slim_int in_h);
slim_bool TSMILPageMaker_ExpireTransOutStart(TSMILPageMaker *self, slim_pix in_box_pix);
void TSMILPageMaker_FinalizeAllActiveTransitions(TSMILPageMaker *self);
slim_bool TSMILPageMaker_StartTransition(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_InitTransition(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_pix);
void TSMILPageMaker_PeekTypeSubType(TSMILPageMaker *self, TTransitionCtx *in_ctx, slim_int *out_type, slim_int *out_subtype);
void TSMILPageMaker_PeekFadeColor(TSMILPageMaker *self, TTransitionCtx *in_ctx, TColor *out_fadeColor);
void TPageEditor_MediaBoxGetRect(TPageEditor *self, slim_pix in_pix, TRect *out_r);
void TSMILPageMaker_MediaGetRect(TSMILPageMaker *self,TSMILBox *in_box, TRect *out_r);
slim_bool TSMILPageMaker_PrepareTransition(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix);
slim_bool TSMILPageMaker_DumpScreenToPixelMap(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect);
slim_bool TSMILPageMaker_TransitionNeedDumpedBackground(TSMILPageMaker *self, slim_pix in_trans_pix);
slim_bool TSMILPageMaker_HasBackgroundImage(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_IsPageImageDecoded(TSMILPageMaker *self, slim_pix in_pix);
slim_bool TSMILPageMaker_IsBGImageDecoded(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_pix TSMILPageMaker_SearchTransitionPix(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_tkid);
void TSMILPageMaker_StopTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_EventTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_offset_sec);
slim_bool TSMILPageMaker_RegisterTransOut(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
slim_bool TSMILPageMaker_IsTransitionAvailable(TSMILPageMaker *self, TSMILBox *in_box);
void SMILPageMaker_TransitionInitialize (TSMILPageMakerClass *in_class);
#endif /*SLIM_CONFIG_USE_SMIL*/

/* slim_token_smilat0.c */

TSMILAttrInfo * SMILAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

/* slim_token_smilel0.c */

TSMILElementInfo * SMILElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

/* slim_token_smilft0.c */

TSMILFeatureInfo * SMILFeatureInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

/* slim_token_smilkw0.c */

TSMILKeywordInfo * SMILKeywordInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
