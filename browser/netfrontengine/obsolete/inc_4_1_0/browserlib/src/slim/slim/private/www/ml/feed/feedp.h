/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_outline_atom.c */

#ifdef SLIM_CONFIG_USE_ATOM
void AtomInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TAtomElementInfo * TOutlineNameID_ToAtomElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TAtomElementInfo * TOutlineItem_GetAtomElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TAtomElementInfo * TPageOutline_AtomElementInfo(TPageOutline *self, slim_pix in_pix);
TAtomAttrInfo * TOutlineNameID_ToAtomAttrInfo(TOutlineNameID *self);
#endif

/* slim_outline_meta.c */

#ifdef SLIM_CONFIG_USE_FEED
void MetaInfo_Register(TxxMLSchemaStore *in_schema_store);
TxxMLElementInfo * TOutlineNameID_ToMetaElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TxxMLElementInfo * TOutlineItem_GetMetaElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TxxMLElementInfo * TPageOutline_MetaElementInfo(TPageOutline *self, slim_pix in_pix);
slim_bool TPageOutline_AddMetaItem(TPageOutline *self, slim_pix in_parent_item_pix, slim_int in_flag, slim_pix in_src_item_pix, slim_pix *out_item_pix);
void TPageOutline_CloseMetaItem(TPageOutline *self, slim_pix in_item_pix);
slim_bool TPageOutline_AddMetaText(TPageOutline *self, slim_pix in_parent_elem_pix, slim_char *in_str, slim_int in_str_len, slim_int in_flag, slim_int in_type, slim_pix in_data_pool_root_pix, slim_pix *out_text_pix);
slim_bool TPageOutline_AddMetaLink(TPageOutline *self, slim_pix in_parent_elem_pix, slim_char *in_url, slim_int in_url_len, slim_int in_flag, slim_int in_type, slim_int in_media, slim_pix in_data_pool_root_pix, slim_pix *out_link_pix);
slim_bool TPageOutline_AddMetaContent(TPageOutline *self, slim_pix in_parent_elem_pix, slim_byte *in_content, slim_int in_content_len, slim_int in_content_type, TURLString in_base_url, slim_int in_flag, slim_int in_type, slim_pix in_data_pool_root_pix, slim_pix *out_content_pix);
slim_bool TPageOutline_AddMetaDate(TPageOutline *self, slim_pix in_parent_elem_pix, slim_char *in_str, slim_int in_str_len, slim_int in_flag, slim_int in_type, slim_pix in_data_pool_root_pix, slim_pix *out_date_pix);
slim_bool TPageOutline_AddMetaInteger(TPageOutline *self, slim_pix in_parent_elem_pix, slim_int in_value, slim_int in_flag, slim_int in_type, slim_pix *out_item_pix);
slim_bool TPageOutline_AddAbstractHeader(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix *out_pix);
slim_bool TPageOutline_AddAbstractBody(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix *out_pix);
slim_bool TPageOutline_AddAbstractBlock(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix *out_pix);
slim_bool TPageOutline_AddAbstractAnchor(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix in_url_str_pix, slim_pix *out_pix);
slim_bool TPageOutline_AddAbstractIFrame(TPageOutline *self, slim_pix in_item_pix, slim_int in_flag, slim_pix in_cont_data_pix, slim_int in_content_type, slim_pix in_base_url_pix, slim_pix *out_pix);
slim_bool TPageOutline_FormatMetaItem(TPageOutline *self, slim_pix in_item_pix, slim_int in_alt_link_media, TString *out_title);
slim_byte * TPageOutline_LockDataPoolItem(TPageOutline *self, slim_pix in_pix);
void TPageOutline_UnlockDataPoolItem(TPageOutline *self, slim_pix in_pix);
slim_byte * TPageOutline_LocateDataPoolItem(TPageOutline *self, slim_pix in_pix);
void TPageOutline_UnlocateDataPoolItem(TPageOutline *self, slim_pix in_pix);
slim_int TPageOutline_GetDataPoolItemSize(TPageOutline *self, slim_pix in_pix);
slim_pix TPageOutline_AddDataPoolItem(TPageOutline *self, slim_pix in_root_pix, slim_byte *in_s, slim_int in_len);
void TPageOutline_RemoveDataPoolItem(TPageOutline *self, slim_pix in_pix);
void TPageOutline_TidyDataPool(TPageOutline *self, slim_pix in_root_pix);
#endif /* SLIM_CONFIG_USE_FEED */

/* slim_outline_rdf.c */

#ifdef SLIM_CONFIG_USE_RDF
void RDFInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TRDFElementInfo * TOutlineNameID_ToRDFElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TRDFElementInfo * TOutlineItem_GetRDFElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TRDFElementInfo * TPageOutline_RDFElementInfo(TPageOutline *self, slim_pix in_pix);
#endif

/* slim_outline_rss.c */

#ifdef SLIM_CONFIG_USE_RSS
void RSSInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TRSSElementInfo * TOutlineNameID_ToRSSElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TRSSElementInfo * TOutlineItem_GetRSSElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TRSSElementInfo * TPageOutline_RSSElementInfo(TPageOutline *self, slim_pix in_pix);
TRSSAttrInfo * TOutlineNameID_ToRSSAttrInfo(TOutlineNameID *self);
slim_int TPageOutline_CheckRSSMobileLink(TPageOutline *self, slim_pix in_parent_pix, TOutlineNameID *in_nameid);
#endif

/* slim_outline_rssmod.c */

#ifdef SLIM_CONFIG_USE_RSS
void DCInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TDCElementInfo * TOutlineNameID_ToDCElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TDCElementInfo * TOutlineItem_GetDCElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TDCElementInfo * TPageOutline_DCElementInfo(TPageOutline *self, slim_pix in_pix);
void SynInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TSynElementInfo * TOutlineNameID_ToSynElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TSynElementInfo * TOutlineItem_GetSynElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TSynElementInfo * TPageOutline_SynElementInfo(TPageOutline *self, slim_pix in_pix);
void ContInfo_Register(TxxMLSchemaStore *in_schema_store, TxxMLSchema *in_default_schema);
TContElementInfo * TOutlineNameID_ToContElementInfoX(TOutlineNameID *self, slim_split_ss *out_name);
TContElementInfo * TOutlineItem_GetContElementInfoX(TOutlineItem *item, slim_split_ss *out_name);
TContElementInfo * TPageOutline_ContElementInfo(TPageOutline *self, slim_pix in_pix);
#endif

/* slim_parser_atom.c */

#ifdef SLIM_CONFIG_USE_ATOM
void TAtomSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void AtomParser_Initialize(TAtomParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextXMLReaderClass *in_textxmlreader);
void AtomParser_Finalize(TAtomParserClass *in_class);
#endif /* SLIM_CONFIG_USE_ATOM */

/* slim_parser_rdf.c */

#ifdef SLIM_CONFIG_USE_RDF
void TRDFSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void RDFParser_Initialize(TRDFParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextXMLReaderClass *in_textxmlreader);
void RDFParser_Finalize(TRDFParserClass *in_class);
#endif /* SLIM_CONFIG_USE_RDF */

/* slim_parser_rss.c */

#ifdef SLIM_CONFIG_USE_RSS
void TRSSRDFSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TRSSNonRDFSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void RSSParser_Initialize(TRSSParserClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time, TTextXMLReaderClass *in_textxmlreader);
void RSSParser_Finalize(TRSSParserClass *in_class);
#endif /* SLIM_CONFIG_USE_RSS */

/* slim_parser_rssmod.c */

#ifdef SLIM_CONFIG_USE_RSS
void TDCSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TSynSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
void TContSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id);
#endif /* SLIM_CONFIG_USE_RSS */

/* slim_pmaker_meta.c */

#ifdef SLIM_CONFIG_USE_FEED
void MetaPageMaker_Initialize(TMetaPageMakerClass *in_class);
void MetaPageMaker_Finalize(TMetaPageMakerClass *in_class);
void MetaPageMaker_InitNetDocProcessor(TNetDocProcessorClass *procclass);
#endif /* SLIM_CONFIG_USE_FEED */

/* slim_token_atomat0.c */

#ifdef SLIM_CONFIG_USE_ATOM
TAtomAttrInfo * AtomAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_atomel0.c */

#ifdef SLIM_CONFIG_USE_ATOM
TAtomElementInfo * AtomElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_contel0.c */

#ifdef SLIM_CONFIG_USE_RSS
TContElementInfo * ContElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_dcel0.c */

#ifdef SLIM_CONFIG_USE_RSS
TDCElementInfo * DCElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_rdfel0.c */

#ifdef SLIM_CONFIG_USE_RDF
TRDFElementInfo * RDFElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_rssat0.c */

#ifdef SLIM_CONFIG_USE_RSS
TRSSAttrInfo * RSSAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_rssel0.c */

#ifdef SLIM_CONFIG_USE_RSS
TRSSElementInfo * RSSElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_token_synel0.c */

#ifdef SLIM_CONFIG_USE_RSS
TSynElementInfo * SynElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif

/* slim_transformer_atom.c */

#ifdef SLIM_CONFIG_USE_ATOM
void HTMLStripTokenHandler_Initialize(THTMLStripTokenHandlerClass *in_class, TCDATAFormatterClass *in_cdatafmt_class);
void HTMLStripTokenHandler_Finalize(THTMLStripTokenHandlerClass *in_class);
void THTMLStripTokenHandler_Initialize(THTMLStripTokenHandler *self, THTMLStripTokenHandlerClass *in_class, TString in_output);
void THTMLStripTokenHandler_Finalize(THTMLStripTokenHandler *self);
void HTMLStripParser_Initialize(THTMLStripParserClass *in_class, TCDATAFormatterClass *in_cdatafmt_class);
void HTMLStripParser_Finalize(THTMLStripParserClass *in_class);
slim_int THTMLStripParser_Initialize(THTMLStripParser *self, THTMLStripParserClass *in_class, TString in_output);
void THTMLStripParser_Finalize(THTMLStripParser *self);
slim_int THTMLStripParser_Parse(THTMLStripParser *self, TReaderInput *in_input, slim_int in_maxstay);
slim_int HTMLStripParser_MakeStrippedHTMLString(THTMLStripParserClass *in_class, TString in_str, slim_int in_charset, TString *out_str);
void AtomTransformer_Tidy(TContentParser *base);
void AtomTransformer_Initialize(TAtomTransformerClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time);
void AtomTransformer_Finalize(TAtomTransformerClass *in_class);
void AtomTransformer_InitNetDocProcessor(TNetDocProcessorClass *procclass);
#endif /* SLIM_CONFIG_USE_ATOM */

/* slim_transformer_rss.c */

#ifdef SLIM_CONFIG_USE_RSS
void RSSTransformer_Tidy(TContentParser *base);
void RSSTransformer_Initialize(TRSSTransformerClass *in_class, TURLSchemeInfoClass *in_scheme_class, TCDATAFormatterClass *in_cdatafmt_class, TContentDeterminerClass *in_dtmn_class, TxxMLSchemaStore *in_schema_store, slim_int *in_max_stay_time);
void RSSTransformer_InitNetDocProcessor(TNetDocProcessorClass *procclass);
#endif /* SLIM_CONFIG_USE_RSS */
