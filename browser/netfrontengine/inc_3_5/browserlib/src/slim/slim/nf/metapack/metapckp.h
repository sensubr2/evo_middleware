/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* nf_favicon.c */

#ifdef SLIM_CONFIG_USE_FAVICON
SLIM_API slim_bool TFaviconManager_Initialize(TFaviconManager *self, TBrowser *in_browser);
SLIM_API void TFaviconManager_Finalize(TFaviconManager *self);
SLIM_API slim_int TFaviconManager_RequestFavicon(TFaviconManager *self, TBrowserPane* in_pane, slim_int in_req_type, slim_opaque in_req_key, slim_opaque *out_req_id);
SLIM_API slim_int TFaviconManager_GetRequestKey(TFaviconManager *self, slim_opaque in_req_id, slim_opaque *out_req_key);
SLIM_API slim_int TFaviconManager_GetFavicon(TFaviconManager *self, slim_opaque in_req_id, TFavicon *out_favicon);
SLIM_API slim_int TFaviconManager_DeleteFavicon(TFaviconManager *self, slim_opaque in_req_id);
SLIM_API slim_int TFaviconManager_Progress(TFaviconManager *self);
SLIM_API void TFaviconManager_SetNotifyCallback(TFaviconManager *self, FaviconManager_NotifyCallback in_callback, slim_opaque in_aux);
#endif

/* nf_meta_extractor.c */

SLIM_API void TPageOutline_GetMetainfoItem(TPageOutline *self, slim_pix in_item_pix, TMetainfoItem *out_item);
SLIM_API slim_pix TMetainfoHolder_FirstChild(TMetainfoHolder *self, slim_pix in_pix);
SLIM_API slim_pix TMetainfoHolder_LastChild(TMetainfoHolder *self, slim_pix in_pix);
SLIM_API slim_pix TMetainfoHolder_NextItem(TMetainfoHolder *self, slim_pix in_pix);
SLIM_API slim_pix TMetainfoHolder_PrevItem(TMetainfoHolder *self, slim_pix in_pix);
SLIM_API slim_bool TMetainfoHolder_InitByPane(TMetainfoHolder *self, slim_int in_type, TBrowserPane *in_pane);
SLIM_API void TMetainfoHolder_Tidy(TMetainfoHolder *self);
SLIM_API void TBrowser_EnableMetaExtractor(TBrowser *self);
SLIM_API void TBrowser_DisableMetaExtractor(TBrowser *self);
SLIM_API slim_bool TBrowser_SetMetaExtractorNotifyProc(TBrowser *self, slim_int in_type, MetainfoPool_NotifyItemProc in_proc, slim_opaque in_userdata);
SLIM_API slim_bool TBrowserWindow_SetMetaExtractor(TBrowserWindow *self, slim_int in_type, slim_bool in_enable);
SLIM_API slim_bool TBrowserWindow_MetaExtractorIsEnabled(TBrowserWindow *self, slim_int in_type);

/* nf_meta_object.c */

SLIM_API slim_int MetaObject_NewWithRequest(TMetaObjectClass *in_class, slim_char *in_url, slim_int in_url_len, slim_int in_url_charset, slim_int in_req_flag, TURLString in_referer, slim_opaque in_userdata, TMetaObject *out_obj);
SLIM_API slim_int MetaObject_NewWithContent(TMetaObjectClass *in_class, TContent in_content, slim_opaque in_userdata, TMetaObject *out_obj);
SLIM_API slim_int TMetaObject_AddHTTPHeader(TMetaObject self, slim_char *in_name, slim_int in_name_len, slim_char *in_value, slim_int in_value_len);
SLIM_API slim_int TMetaObject_Progress(TMetaObject self, slim_int *out_sleep);
SLIM_API void TMetaObject_Abort(TMetaObject self);
SLIM_API slim_bool TMetaObject_CheckClass(TMetaObject self, slim_int in_classname);
SLIM_API slim_bool TMetaObject_Check(TMetaObject self, slim_int in_which);
SLIM_API void TMetaObject_Delete(TMetaObject self);
SLIM_API slim_opaque TMetaObject_UserData(TMetaObject self);
SLIM_API TMetaObject TMetaObjectPool_GetMetaObject(TMetaObjectPool *self, slim_pix in_object_pix, slim_opaque *out_userdata);
SLIM_API void TMetaObjectPool_RemoveMetaObject(TMetaObjectPool *self, slim_pix in_object_pix);
SLIM_API slim_bool TMetaObjectPool_Initialize(TMetaObjectPool *self, TBrowser *in_browser);
SLIM_API void TMetaObjectPool_Finalize(TMetaObjectPool *self);
SLIM_API slim_pix TMetaObjectPool_FirstObjectPix(TMetaObjectPool *self);
SLIM_API slim_pix TMetaObjectPool_LastObjectPix(TMetaObjectPool *self);
SLIM_API slim_pix TMetaObjectPool_NextObjectPix(TMetaObjectPool *self, slim_pix in_object_pix);
SLIM_API slim_pix TMetaObjectPool_PrevObjectPix(TMetaObjectPool *self, slim_pix in_object_pix);
SLIM_API slim_int TMetaObjectPool_RequestMetaObject(TMetaObjectPool *self, TMetaObjectClass *in_class, slim_char *in_url, slim_int in_url_len, slim_int in_url_charset, slim_int in_req_flag, TURLString in_referer, slim_opaque in_userdata, slim_pix *out_object_pix);
SLIM_API slim_int TMetaObjectPool_AppendMetaObject(TMetaObjectPool *self, TMetaObjectClass *in_class, TContent in_content, slim_opaque in_userdata, slim_pix *out_object_pix);
SLIM_API slim_int TMetaObjectPool_RedirectMetaObject(TMetaObjectPool *self, slim_pix in_object_pix, TMetaObjectClass *in_class, slim_char *in_url, slim_int in_url_len, slim_int in_url_charset, slim_int in_req_flag, TURLString in_referer);
SLIM_API slim_int TMetaObjectPool_ReplaceMetaObject(TMetaObjectPool *self, slim_pix in_object_pix, TMetaObjectClass *in_class, TContent in_content);
SLIM_API void TMetaObjectPool_ReplaceUserData(TMetaObjectPool *self, slim_pix in_object_pix, slim_opaque in_userdata);
SLIM_API slim_bool MetaContent_Initialize(TMetaContentClass *in_class, TBrowser *in_browser);
SLIM_API void MetaContent_Finalize(TMetaContentClass *in_class);
SLIM_API TContent TMetaContent_Content(TMetaContent self);
SLIM_API slim_int TMetaContent_ContentType(TMetaContent self);
SLIM_API slim_int TMetaContent_HeaderMIMEType(TMetaContent self);
SLIM_API TString TMetaContent_ContentDate(TMetaContent self);
SLIM_API TString TMetaContent_ContentETag(TMetaContent self);
SLIM_API slim_bool MetaDocument_Initialize(TMetaDocumentClass *in_class, TBrowser *in_browser);
SLIM_API void MetaDocument_Finalize(TMetaDocumentClass *in_class);
#ifdef SLIM_CONFIG_USE_FEED
SLIM_API slim_bool MetaDocument_RegisterStandardFeeds(TMetaDocumentClass *in_class, TBrowser *in_browser);
#endif
SLIM_API slim_int TMetaDocument_Charset(TMetaDocument self);
SLIM_API slim_int TMetaDocument_OriginalCharset(TMetaDocument self);
#ifdef SLIM_CONFIG_USE_FEED
SLIM_API slim_pix TMetaDocument_DocumentPix(TMetaDocument self);
SLIM_API slim_pix TMetaDocument_FirstItemPix(TMetaDocument self, slim_pix in_parent_item_pix);
SLIM_API slim_pix TMetaDocument_NextItemPix(TMetaDocument self, slim_pix in_parent_item_pix, slim_pix in_prev_item_pix);
SLIM_API slim_int TMetaDocument_MakeItemId(TMetaDocument self, slim_pix in_item_pix, TString *out_id);
SLIM_API slim_int TMetaDocument_MakeItemPlainTitle(TMetaDocument self, slim_pix in_item_pix, TString *out_title);
SLIM_API slim_int TMetaDocument_MakeItemLinkURL(TMetaDocument self, slim_pix in_item_pix, TURLString *out_url);
SLIM_API slim_int TMetaDocument_MakeItemMobileLinkURL(TMetaDocument self, slim_pix in_item_pix, TURLString *out_url);
SLIM_API slim_int TMetaDocument_MakeItemPlainDesc(TMetaDocument self, slim_pix in_item_pix, TString *out_desc);
SLIM_API slim_int TMetaDocument_MakeItemMarkedUpDesc(TMetaDocument self, slim_pix in_item_pix, TString *out_desc, slim_int *out_mimetype);
SLIM_API slim_int TMetaDocument_MakeItemPublishedTime(TMetaDocument self, slim_pix in_item_pix, TString *out_time);
SLIM_API slim_int TMetaDocument_MakeItemModifiedTime(TMetaDocument self, slim_pix in_item_pix, TString *out_time);
SLIM_API slim_int TMetaDocument_MakeItemPlainCopyright(TMetaDocument self, slim_pix in_item_pix, TString *out_copyright);
SLIM_API slim_int TMetaDocument_MakeItemLanguage(TMetaDocument self, slim_pix in_item_pix, TString *out_language);
SLIM_API slim_int TMetaDocument_MakeItemContent(TMetaDocument self, slim_pix in_item_pix, slim_byte **out_content, slim_int *out_len, slim_int *out_mimetype);
SLIM_API slim_int TMetaDocument_MakeImageURL(TMetaDocument self, slim_pix in_item_pix, slim_pix *out_incl_pix, TURLString *out_url);
SLIM_API slim_int TMetaDocument_MakeEnclosureURL(TMetaDocument self, slim_pix in_item_pix, slim_pix in_prev_incl_pix, slim_pix *out_incl_pix, TURLString *out_url);
SLIM_API slim_int TMetaDocument_InclusionSize(TMetaDocument self, slim_pix in_incl_pix, slim_int *out_size);
SLIM_API slim_int TMetaDocument_InclusionMIMEType(TMetaDocument self, slim_pix in_incl_pix, slim_int *out_type);
#endif
SLIM_API slim_bool MetaImage_Initialize(TMetaImageClass *in_class, TBrowser *in_browser);
SLIM_API void MetaImage_Finalize(TMetaImageClass *in_class);
SLIM_API slim_bool MetaImage_RegisterStandardDecoders(TMetaImageClass *in_class, TBrowser *in_browser);
SLIM_API slim_int TMetaImage_SetRequestedWidth(TMetaImage self, slim_int in_width);
SLIM_API slim_int TMetaImage_SetRequestedHeight(TMetaImage self, slim_int in_height);
SLIM_API void TMetaImage_DecodedSize(TMetaImage self, slim_int *out_width, slim_int *out_height);
SLIM_API TWWWImage TMetaImage_WWWImage(TMetaImage self);
SLIM_API slim_bool TMetaObjectHandler_Initialize(TMetaObjectHandler *self, TBrowser *in_browser, TMetaObjectPool *in_meta_obj_pool, TMetaObjectClass *in_meta_obj_class);
SLIM_API void TMetaObjectHandler_Finalize(TMetaObjectHandler *self);
#ifdef SLIM_CONFIG_USE_FEED
SLIM_API slim_bool TMetaDocumentHandler_SetFeedsHandler(TMetaDocumentHandler *self, TBrowser *in_browser, slim_bool in_enable);
#endif

/* nf_meta_util.c */

SLIM_API slim_bool slim_meta_parse_time(slim_char *in_str, slim_int in_len, slim_time *out_time);
SLIM_API slim_int slim_meta_format_entityescaped_string(slim_char *in_buf, slim_char *in_str, slim_int in_len, slim_int in_charset);
#ifdef SLIM_CONFIG_USE_FEED
SLIM_API void TPanePrefAdjuster_Feed_Init(TPanePrefAdjuster *self);
SLIM_API slim_bool TBrowser_WindowReadFeedContent(TBrowser *self, TBrowserWindow *in_window, TUserContent in_content, TPanePrefAdjuster *in_adjuster);
SLIM_API slim_bool TBrowser_ShowFeedViewerWindow(TBrowser *self, TViewerWindow *in_window, TViewerContent in_content, TPanePrefAdjuster *in_adjuster);
#endif

/* nf_prefetch.c */

#ifdef SLIM_CONFIG_USE_PREFETCH
SLIM_API void TPrefetchManager_MakePrefetchItem(slim_opaque in_notifier, slim_pix in_pix, slim_int in_item_num, slim_int in_operation, slim_opaque in_userdata);
SLIM_API slim_bool TPrefetchManager_Initialize(TPrefetchManager *self, TBrowser *in_browser);
SLIM_API void TPrefetchManager_Finalize(TPrefetchManager *self);
SLIM_API slim_int TPrefetchManager_Progress(TPrefetchManager *self);
#endif
