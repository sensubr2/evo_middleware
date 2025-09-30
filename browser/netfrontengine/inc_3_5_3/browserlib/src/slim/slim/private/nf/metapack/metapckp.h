/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* nf_favicon.c */

#ifdef SLIM_CONFIG_USE_FAVICON
slim_int TFaviconManager_RequestFaviconX(TFaviconManager *self, TURLString in_favicon_url, slim_int in_charset, slim_int in_req_type, slim_opaque in_req_key, slim_opaque *out_req_id);
void TFaviconManager_DeleteAllFavicon(TFaviconManager *self);
#endif

/* nf_meta_extractor.c */

slim_pix TPageOutline_FindMetainfoEntry(TPageOutline *self, slim_pix in_pool_pix, slim_int in_type);
slim_pix TPageOutline_NewMetainfoItem(TPageOutline *self, slim_pix in_entry_pix, slim_int in_flag, slim_opaque in_identifier, slim_opaque in_predicate, slim_opaque in_subject, slim_opaque in_object);
void TPageOutline_DeleteMetainfoItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_item_pix);
slim_pix TPageOutline_NewMetainfoPool(TPageOutline *self);
void TPageOutline_DeleteMetainfoPool(TPageOutline *self, slim_pix in_pool_pix);
slim_pix TPageOutline_NthMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_int in_nth);
slim_bool TPageOutline_AppendMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_outline_pix, slim_int in_subtype, TFixedString in_title, TURLString in_url);
slim_bool TPageOutline_UpdateMetaURLListItem(TPageOutline *self, slim_pix in_entry_pix, slim_pix in_outline_pix, slim_int in_subtype, TFixedString in_title, TURLString in_url);
slim_pix TPageOutline_NewMetaURLListEntry(TPageOutline *self, slim_pix in_pool_pix, slim_int in_type);
slim_pix TNetDoc_MetaURLListEntry(TNetDoc *self, slim_int in_type);
slim_bool TMetainfoHolder_Init(TMetainfoHolder *self, slim_int in_type, TNetDoc *in_netdoc);
slim_bool TNetDoc_NotifyMetaExtractor(TNetDoc *self, slim_int in_type, slim_pix in_pix);
void TContentParser_NotifyStartMetaExtractor(TContentParser *self);
void TBrowserWindow_GetMetaExtrPref(TBrowserWindow *self, slim_int *out_enable_mask, slim_pix *out_global_pref_pix);
void TBrowser_SetMetainfoEntryNotifyProc(TBrowser *self, slim_pix in_global_pref_pix, slim_int in_type, TNetDoc *in_netdoc, slim_pix in_entry_pix);

/* nf_meta_object.c */

slim_bool TMetaObject_CheckX(TMetaObject self, iTMetaObject *iself, slim_int in_which);
slim_pix TMetaObjectPool_NthObjectPix(TMetaObjectPool *self, slim_int in_nth);
slim_bool TMetaContent_Init(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content);
void TMetaContent_Tidy(TMetaObject in_self, iTMetaObject *in_iself);
slim_int TMetaContent_ProgressX(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep);
void TMetaContent_AbortX(TMetaObject in_self, iTMetaObject *in_iself);
slim_bool TMetaDocument_Init(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content);
void TMetaDocument_Tidy(TMetaObject in_self, iTMetaObject *in_iself);
slim_int TMetaDocument_ProgressX(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep);
void TMetaDocument_AbortX(TMetaObject in_self, iTMetaObject *in_iself);
TNetDocEvaluator * TMetaDocument_FindEvaluator(TMetaDocument self, iTMetaDocument *iself);
void TMetaDocEvaluatorSpec_Tidy(TMetaDocEvaluatorSpec *self);
slim_pix MetaDocument_RegisterEvaluatorX(TMetaDocumentClass *in_class, slim_int in_spec_size, slim_int in_evaluator_size, TContentParserClass *in_parser_class, TNetDocProcessorClass *in_processor_class, TMetaDocument_DetermineUseEvaluatorProc in_determine_proc, TMetaDocEvaluatorSpec_TidyProc in_tidy_proc);
#ifdef SLIM_CONFIG_USE_FEED
slim_pix MetaDocument_RegisterFeedEvaluatorX(TMetaDocumentClass *in_class, slim_int in_spec_size, slim_int in_evaluator_size, TContentParserClass *in_parser_class, TContentParserClass *in_transformer_class, TNetDocProcessorClass *in_transformer_processor_class, TNetDocProcessorClass *in_final_processor_class, TMetaDocument_DetermineUseEvaluatorProc in_determine_proc, TMetaDocEvaluatorSpec_TidyProc in_tidy_proc);
#endif
#ifdef SLIM_CONFIG_USE_FEED
slim_pix TMetaDocument_ItemSrcItemPix(TMetaDocument self, slim_pix in_item_pix, TPageOutline **out_outline);
#endif
slim_bool TMetaImage_Init(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content);
void TMetaImage_Tidy(TMetaObject in_self, iTMetaObject *in_iself);
slim_int TMetaImage_ProgressX(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep);
void TMetaImage_AbortX(TMetaObject in_self, iTMetaObject *in_iself);
TImageDecoderClass * TMetaImage_FindDecoderClass(TMetaImage self, iTMetaImage *iself);
slim_pix MetaImage_RegisterDecoderX(TMetaImageClass *in_class, slim_int in_class_size, TImageDecoderClass *in_decoder_class, TMetaImage_DetermineUseDecoderProc in_determine_proc, TMetaImageDecoderClass_TidyProc in_tidy_proc);
slim_int MetaObjectHandler_HandleContent(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane);

/* nf_meta_util.c */


/* nf_prefetch.c */

