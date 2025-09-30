/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* nf_autocruise.c */


/* nf_browser_aux.c */


/* nf_browser_focus.c */

slim_pix TFocusHandler_FindNearestFocusTarget(TFocusHandler *self, TBrowserPane *in_pane, slim_pix in_cur_target_pix, TRect *in_cur_r, TRect *in_view, TRect *in_doc, slim_int in_dir, TRect *out_next_r);

/* nf_browser_frame.c */

slim_bool TBrowserPane_DetermineToDeselectFrame(TBrowserPane *self, TBrowserPane *in_pane, slim_int in_state, TInvokerInfo *in_invoker_info);

/* nf_browser_popup.c */


/* nf_browser_uievent.c */

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool TUIEvent_ShallBeConsumedByPWS(TUIEvent *self);
#else
#endif
slim_bool TUIEventHandler_CallRegisteredAppHandler(TUIEventHandler *self, TUIEvent *in_event);

/* nf_browser_downloader.c */


/* nf_download.c */

slim_int TDownloader_RequestStreamDownload(TDownloader *self, TDownloadItem *in_item, TContentRequest *in_req);
#ifdef SLIM_CONFIG_DEBUG
void TDownloader_DumpEntryList(TDownloader *self);
void TDownloader_DumpItemList(TDownloader *self);
#endif

/* nf_hstream.c */

THStream HStream_NewX(TStreamClass *in_class, slim_int in_size, TStream_InitProc in_init_proc);
void THStream_Delete(THStream self);
iTHStream * THStream_Lock(THStream self);
void THStream_Unlock(THStream self);
iTHStream * THStream_Locate(THStream self);
void THStream_Unlocate(THStream self);
slim_int THStream_Read(THStream self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len);
slim_int THStream_Write(THStream self, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len);
slim_int THStream_SetReadWindowSize(THStream self, slim_int in_size);
slim_int THStream_SetWriteWindowSize(THStream self, slim_int in_size);
slim_int THStream_LockReadWindow(THStream self, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof);
slim_int THStream_LockWriteWindow(THStream self, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof);
slim_int THStream_UnlockReadWindow(THStream self);
slim_int THStream_UnlockWriteWindow(THStream self, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len);
slim_int THStream_SeekR(THStream self, slim_int in_off, slim_int in_type, slim_int *out_result_off);
slim_int THStream_SeekW(THStream self, slim_int in_off, slim_int in_type, slim_int *out_result_off);
slim_int THStream_Length(THStream self);
slim_int THStream_OffsetW(THStream self);
slim_int THStream_OffsetR(THStream self);
slim_bool THStream_HasEOF(THStream self);

/* nf_hstream_impl.c */

THFileImpl HFileImpl_New(TFileImplClass *in_class, slim_opaque in_userdata);
void THFileImpl_Delete(THFileImpl self);
TFileImpl * THFileImpl_LockBase(THFileImpl self);
void THFileImpl_UnlockBase(THFileImpl self);
THStream HFileStream_New(TFileStreamClass *in_class);
slim_bool THFileStream_SetHFileImpl(THStream self, THFileImpl in_impl);
slim_int THFileImpl_Open(THFileImpl self, slim_char *in_name, slim_int in_flag);
void THFileImpl_Close(THFileImpl self);
THStream HCombineFileStream_New(TFileStreamClass *in_class, TFileImplClass *in_impl_class, slim_opaque in_userdata);
TFileImpl * THCombineFileStream_LockImpl(THCombineFileStream self);
void THCombineFileStream_UnlockImpl(THCombineFileStream self);
slim_int THCombineFileStream_Open(THCombineFileStream self, slim_char *in_name, slim_int in_flag);
void THCombineFileStream_Close(THCombineFileStream self);
THSimpleFileStream THSimpleFileStream_New(TFileStreamClass *in_class, TFileImplClass *in_impl_class);
slim_bool THSimpleFileStream_Open(THSimpleFileStream self, slim_char *in_name, slim_int in_len, slim_int in_flag);
void THSimpleFileStream_Close(THSimpleFileStream self);
void THSimpleFileStream_Delete(THSimpleFileStream self);
THStream HRingBufStream_NewWithBuffer(TRingBufStreamClass *in_class, slim_int in_size);
slim_bool THRingBufStream_AllocBuffer(THRingBufStream self, slim_int in_size);
void THRingBufStream_FreeBuffer(THRingBufStream self);
void THRingBufStream_ResetBuffer(THRingBufStream self);
slim_bool THLockedMemStream_SetBuffer(THLockedMemStream self, slim_byte *in_buf, slim_int in_buflen, slim_int in_wpos);
slim_bool THVHandleStream_SetVHandle(THVHandleStream self, slim_vhandle in_vh, slim_int in_readpos, slim_int in_writepos, slim_bool in_delegate);

/* nf_stream.c */

void TStream_Init(TStream *self, TStreamClass *in_class);
void TStream_Tidy(TStream *self);
void Stream_Initialize(TStreamClass *in_class);
void Stream_Finalize(TStreamClass *in_class);
slim_int TStreamBuffer_BufferLen(TStreamBuffer *self, slim_bool in_read);
slim_bool TStreamBuffer_SetBufferLen(TStreamBuffer *self, slim_int in_size, slim_bool in_read);
slim_int TStreamBuffer_LockBuffer(TStreamBuffer *self, slim_byte **out_buf, slim_bool in_read);
void TStreamBuffer_UnlockBuffer(TStreamBuffer *self, slim_bool in_read);
slim_int TStreamBuffer_LockedBuffer(TStreamBuffer *self, slim_byte **out_buf, slim_bool in_read);
slim_bool TStreamBuffer_Initialize(TStreamBuffer *self);
void TStreamBuffer_Finalize(TStreamBuffer *self);
slim_bool TStreamReaderCallback_Initialize(TStreamReaderCallback *self, StreamReaderCallback_ReadProc in_proc, slim_opaque in_userdata);
void TStreamReaderCallback_Finalize(TStreamReaderCallback *self);
slim_bool TStreamReader_SetStream(TStreamReader *self, TStream *in_stream);
TStreamReaderCallback * TStreamReader_SetCallback(TStreamReader *self, TStreamReaderCallback *in_callback);
slim_int TStreamReader_Progress(TStreamReader *self, slim_int in_max_stay);
slim_bool TStreamReader_Initialize(TStreamReader *self);
void TStreamReader_Finalize(TStreamReader *self);
slim_bool TStreamPipe_SetOutputStream(TStreamPipe *self, TStream *in_stream);
slim_bool TStreamPipe_Initialize(TStreamPipe *self);
void TStreamPipe_Finalize(TStreamPipe *self);

/* nf_stream_impl.c */

#if 0
void TStringStream_SetStringBuffer(TStringStream *self, TStringBuffer *in_buffer);
slim_bool TStringStream_Init(TStringStream *self, TStringStreamClass *in_class);
void StringStream_Initialize(TStringStreamClass *in_class);
void StringStream_Finalize(TStringStreamClass *in_class);
#endif
#ifdef SLIM_NF_CONFIG_USE_CONTENT_STREAM 
void TContentStream_SetContent(TContentStream *self, TContent in_content);
slim_bool TContentStream_Init(TContentStream *self, TContentStreamClass *in_class);
void ContentStream_Initialize(TContentStreamClass *in_class);
void ContentStream_Finalize(TContentStreamClass *in_class);
#endif /* SLIM_NF_CONFIG_USE_CONTENT_STREAM */
slim_bool TFileImpl_Init(TFileImpl *self, TFileImplClass *in_class, slim_opaque in_userdata);
void TFileImpl_Tidy(TFileImpl *self);
slim_int TFileImpl_Open(TFileImpl *self, slim_char *in_name, slim_int in_flag);
void TFileImpl_Close(TFileImpl *self);
slim_int TFileImpl_Read(TFileImpl *self, slim_byte *out_buf, slim_int in_len);
slim_int TFileImpl_Write(TFileImpl *self, slim_byte *in_buf, slim_int in_len);
slim_int TFileImpl_Seek(TFileImpl *self, slim_int in_off, slim_int in_origin);
void FileImpl_Initialize(TFileImplClass *in_class);
void FileImpl_Finalize(TFileImplClass *in_class);
slim_bool TFileStream_SetFileImpl(TFileStream *self, TFileImpl *in_impl);
slim_bool TFileStream_Init(TFileStream *self, TFileStreamClass *in_class);
void FileStream_Initialize(TFileStreamClass *in_class);
void FileStream_Finalize(TFileStreamClass *in_class);
slim_bool TRingBufStream_AllocBuffer(TRingBufStream *self, slim_int in_size);
void TRingBufStream_FreeBuffer(TRingBufStream *self);
void TRingBufStream_ResetBuffer(TRingBufStream *self);
slim_bool TRingBufStream_Init(TRingBufStream *self, TRingBufStreamClass *in_class);
void TRingBufStream_Tidy(TStream *self);
slim_int TRingBufStream_Read(TStream *base, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len);
slim_int TRingBufStream_Write(TStream *base, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len);
slim_int TRingBufStream_SetWindowSize(TStream *base, slim_int in_size, slim_bool in_read);
slim_int TRingBufStream_LockWindow(TStream *base, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read);
slim_int TRingBufStream_UnlockWindow(TStream *base, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read);
slim_int TRingBufStream_Seek(TStream *base, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read);
slim_int TRingBufStream_Length(TStream *base);
void RingBufStream_Initialize(TRingBufStreamClass *out_class);
void RingBufStream_Finalize(TRingBufStreamClass *in_class);
slim_bool TLockedMemStream_SetBuffer(TLockedMemStream *self, slim_byte *in_buf, slim_int in_buflen, slim_int in_wpos);
slim_int TLockedMemStream_Read(TStream *base, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len);
slim_int TLockedMemStream_Write(TStream *base, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len);
slim_int TLockedMemStream_SetWindowSize(TStream *base, slim_int in_size, slim_bool in_read);
slim_int TLockedMemStream_LockWindow(TStream *base, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read);
slim_int TLockedMemStream_UnlockWindow(TStream *base, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read);
slim_int TLockedMemStream_Seek(TStream *base, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read);
slim_int TLockedMemStream_Length(TStream *base);
slim_bool TLockedMemStream_Init(TLockedMemStream *self, TLockedMemStreamClass *in_class);
void LockedMemStream_Initialize(TLockedMemStreamClass *out_class);
void LockedMemStream_Finalize(TLockedMemStreamClass *in_class);
slim_bool TVHandleStream_SetVHandle(TVHandleStream *self, slim_vhandle in_vh, slim_int in_readpos, slim_int in_writepos, slim_bool in_delegate);
slim_int TVHandleStream_Read(TStream *base, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len);
slim_int TVHandleStream_Write(TStream *base, slim_byte *in_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len);
slim_int TVHandleStream_SetWindowSize(TStream *base, slim_int in_size, slim_bool in_read);
slim_int TVHandleStream_LockWindow(TStream *base, slim_byte **out_ptr, slim_int *out_len, slim_bool *out_eof, slim_bool in_read);
slim_int TVHandleStream_UnlockWindow(TStream *base, slim_bool in_sync, slim_int in_sync_off, slim_int in_sync_len, slim_bool in_read);
slim_int TVHandleStream_Seek(TStream *base, slim_int in_off, slim_int in_type, slim_int *out_result_off, slim_bool in_read);
slim_int TVHandleStream_Length(TStream *base);
slim_bool TVHandleStream_Init(TVHandleStream *self, TVHandleStreamClass *in_class);
void VHandleStream_Initialize(TVHandleStreamClass *out_class);
void VHandleStream_Finalize(TVHandleStreamClass *in_class);
#ifdef SLIM_NF_CONFIG_USE_TCP_STREAM
slim_int TTCPStream_Write(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_bool in_eof, slim_int *out_written_len);
slim_int TTCPStream_Read(TStream *in_self, slim_byte *out_buf, slim_int in_buflen, slim_int *out_read_len);
void TTCPStream_SetDesc(TTCPStream *self, slim_int in_desc, slim_bool in_withclose);
void TTCPStream_Initialize(TTCPStream *self, TTCPStreamClass *in_class);
slim_bool TTCPStream_Open(TTCPStream *self, slim_int in_domain);
void TTCPStream_Tidy(TStream *in_self);
void TCPStream_Initialize(TTCPStreamClass *in_class);
void TCPStream_Finalize(TTCPStreamClass *in_class);
#endif

/* nf_tar.c */

void TTarDesc_Release(TTarDesc self);
slim_int TTarDesc_Read(TTarDesc self, slim_byte *out_byte, slim_int in_len, slim_int *out_read_len);
slim_bool TTarDesc_Rewind(TTarDesc self);
slim_int TTarDesc_GetSize(TTarDesc self);
slim_int TTarDesc_GetNextHead(TTarDesc self);
TTarDesc TarDesc_New(TTarArchive in_archive, slim_int in_head);
TTarDesc TTarArchive_GetDesc(TTarArchive self, slim_char *in_fname, slim_int in_len);
slim_bool TTarArchive_Initialize(TTarArchive self, THStream in_stream);
TTarArchive TarArchive_New(THStream in_stream);
void TTarArchive_Delete(TTarArchive self);

/* nfattritem.c */

slim_bool TAttrItemPool_Initialize(TAttrItemPool *in_aip, TProfile *in_profile, slim_int in_nAttribute);
void TAttrItemPool_Finalize(TAttrItemPool *in_aip);
slim_int TAttrItemPool_ItemNew(TAttrItemPool *in_aip);
slim_bool TAttrItemPool_ItemDelete(TAttrItemPool *in_aip, slim_int in_index);
slim_int TAttrItemPool_Items(TAttrItemPool *in_aip);
slim_bool TAttrItemPool_ItemAttribute(TAttrItemPool *in_aip, slim_int in_idx, slim_int in_attridx, TString *out_attr);
slim_bool TAttrItemPool_ItemSetAttribute(TAttrItemPool *in_aip, slim_int in_idx, slim_int in_attridx, TString in_attr);
slim_int TAttrItemPool_ItemFind(TAttrItemPool *in_aip, slim_int in_start, slim_int in_attridx, TString in_attr);
slim_bool TAttrItemPool_ItemSwap(TAttrItemPool *in_aip, slim_int in_item0, slim_int in_item1);

/* nfbookmark.c */

slim_bool TBookmark_Initialize(TBookmark *self, TProfile *in_prof);
slim_bool TBookmark_ItemDelete(TBookmark *self, slim_int in_idx);
slim_bool TBookmark_ItemDeleteAll(TBookmark *self);
slim_int TBookmark_ItemAdd(TBookmark *self, TURLString in_url, TString in_title, TString in_group);
void TBookmark_SetProtect(TBookmark *self, slim_int in_idx, slim_bool in_protect);
slim_bool TBookmark_IsProtectX(TBookmark *self, slim_int in_idx);
slim_bool TBookmark_IsProtect(TBookmark *self, slim_int in_idx);
slim_int TBookmark_AddFolder(TBookmark *self, TString in_group);
slim_bool TBookmark_IsFolder(TBookmark *self, slim_int in_idx);

/* nfihist.c */

slim_opaque InputHistoryKey_GetHashKey(void *in_item);
slim_int InputHistoryKey_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key);
slim_int InputHistoryKey_ExtHash(slim_opaque in_ext_key);
slim_bool InputHistoryKey_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash);
void * InputHistoryKey_HashLock(slim_opaque in_coll, slim_opaque in_item);
void InputHistoryKey_HashUnlock(slim_opaque in_coll, slim_opaque in_item);
slim_bool TInputHistory_Initialize(TInputHistory *in_ihist, slim_int in_size, slim_int in_strings_in_key, slim_int in_total_size, slim_int in_total_keys);
void TInputHistory_Finalize(TInputHistory *in_ihist);
slim_bool TInputHistory_Append(TInputHistory *in_ihist, TString in_key, TString in_value);
slim_int TInputHistory_KeyItems(TInputHistory *in_ihist, TString in_key);
slim_bool TInputHistory_RemoveKey(TInputHistory *in_ihist, TString in_key);
slim_bool TInputHistory_RemoveString(TInputHistory *in_ihist, TString in_key, TString in_value);
slim_bool TInputHistory_TouchString(TInputHistory *in_ihist, TString in_key, TString in_value);
TString TInputHistory_LookupSS(TInputHistory *in_ihist, TString in_key, slim_char *in_string, slim_int in_len, slim_int *inout_index);
TString TInputHistory_LookupTS(TInputHistory *in_ihist, TString in_key, TString in_string, slim_int *inout_index);
slim_int TInputHistory_SortSS(TInputHistory *in_ihist, TString in_key, slim_char *in_string, slim_int in_len, slim_vhandle *out_result);
slim_int TInputHistory_SortTS(TInputHistory *in_ihist, TString in_key, TString in_string, slim_vhandle *out_result);
slim_bool TInputHistory_Export(TInputHistory *in_ihist, TProfile *out_prof);
slim_bool TInputHistory_Import(TInputHistory *in_ihist, TProfile *in_prof);

/* nfpref.c */

slim_bool TPref_Initialize(TPref *in_pref, TProfile *in_prof, slim_char *in_section);
slim_bool TPref_Finalize(TPref *in_pref);
slim_bool TPref_ChangeCurrent(TPref *in_pref, slim_char *in_current);
slim_bool TPref_Read(TPref *in_pref, slim_char *in_section, slim_char *in_name, TPrefData *out_data);
slim_bool TPref_Write(TPref *in_pref, slim_char *in_section, slim_char *in_name, TPrefData *in_data);
slim_bool TPref_WriteX(TPref *in_pref, slim_char *in_section, slim_char *in_name, TPrefData *in_data);
slim_bool TPrefSet_Initialize(TPrefSet *in_prefset, TPref *in_pref[], slim_int in_nitems, TPrefItem *in_items);
slim_bool TPrefSet_Finalize(TPrefSet *in_prefset);
slim_bool TPrefSet_PrefLoadDefault(TPrefSet *in_prefset, slim_int in_npref);
slim_bool TPrefSet_LoadMissingPrefItems(TPrefSet *in_prefset);
slim_bool TPrefSet_Read(TPrefSet *in_prefset, slim_int in_id, TPrefData *out_val);
slim_bool TPrefSet_Write(TPrefSet *in_prefset, slim_int in_id, TPrefData *in_val);
slim_bool TPrefSet_WriteX(TPrefSet *in_prefset, slim_int in_id, TPrefData *in_val);
slim_bool TPrefSet_Update(TPrefSet *in_prefset, slim_opaque in_wnd, slim_int in_direction);
slim_bool TPrefSet_Connect(TPrefSet *self, slim_int in_signal, slim_opaque in_receiver, TPrefSignalReceiveProc in_proc);
void TPrefSet_Disconnect(TPrefSet *self, slim_int in_signal, slim_opaque in_receiver, TPrefSignalReceiveProc in_proc);
void TPrefSet_SignalEmit(TPrefSet *self, slim_int in_id, slim_opaque in_param);

/* nfprofile.c */

slim_opaque slimBufferFileOpen(slim_char *in_fname, slim_int in_flag);
void slimBufferFileClose(slim_opaque in_desc);
slim_int slimBufferFileRead(slim_opaque in_desc, void *out_buf, slim_int in_len);
slim_int slimBufferFileWrite(slim_opaque in_desc, void *in_buf, slim_int in_len);
slim_bool TProfile_Initialize(TProfile *in_profile);
slim_bool TProfile_Finalize(TProfile *in_profile);
slim_bool TProfile_SubSection(TProfile *in_profile, slim_char *in_section, TProfile *out_profile);
slim_bool TProfile_Load(TProfile *in_profile, slim_char *in_fname, slim_int in_fixedsize);
slim_bool Profile_VerifyCheckSum(slim_char *in_fname, slim_int in_fixedsize);
#if 0
slim_bool TProfile_LoadText(TProfile *in_profile, slim_char *in_fname);
#endif
slim_bool TProfile_Save(TProfile *in_profile, slim_char *in_fname, slim_int in_fixedsize);
slim_bool TProfile_SaveText(TProfile *in_profile, slim_char *in_fname);
slim_int TProfile_GetSize(TProfile *in_profile);
slim_bool TProfile_IsDirty(TProfile *in_profile);
void TProfile_EnableChecksum(TProfile *in_profile, slim_bool in_enable);
slim_bool TProfile_RemoveSection(TProfile *in_profile, slim_char *in_section);
slim_bool TProfile_RenameSection(TProfile *in_profile, slim_char *in_section, slim_char *in_newname);
slim_bool TProfile_RemoveKey(TProfile *in_profile, slim_char *in_section, slim_char *in_key);
slim_bool TProfile_RenameKey(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_char *in_newname);
slim_bool TProfile_ReadInt(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int *out_value);
slim_bool TProfile_WriteInt(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_value);
slim_bool TProfile_ReadString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, TString *out_value);
slim_bool TProfile_WriteString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, TString in_value);
slim_bool TProfile_WriteStringX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, TString in_value);
slim_bool TProfile_ReadBinary(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_vhandle *out_value, slim_int *out_size);
slim_bool TProfile_WriteBinary(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_vhandle in_value, slim_int in_size);
slim_bool TProfile_WriteBinaryX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_vhandle in_value, slim_int in_size);
slim_bool TProfile_GetMultiStringSize(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int *out_size);
slim_bool TProfile_SetMultiStringSize(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_size);
slim_bool TProfile_WriteMultiString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_idx, TString in_value);
slim_bool TProfile_WriteMultiStringX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_idx, TString in_value);
slim_bool TProfile_ReadMultiString(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_idx, TString *out_value);
slim_bool TProfile_ReadAny(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_opaque *out_value, slim_int *out_size, slim_int *out_type);
slim_bool TProfile_WriteAny(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_type, slim_opaque in_value, slim_int in_size);
slim_bool TProfile_WriteAnyX(TProfile *in_profile, slim_char *in_section, slim_char *in_key, slim_int in_type, slim_opaque in_value, slim_int in_size);
slim_bool ProfileLoadChecksum(TProfile *in_profile, slim_opaque in_fd, slim_int in_offset, slim_int in_total, unsigned long *out_cksum);
#ifdef SLIM_CONFIG_BUFFER_TEST
void ReadTest(void);
void WriteTest(void);
#endif

/* nf_queryformatter.c */

slim_pix TQueryFormatter_AppendSiteData(TQueryFormatter *self, TQueryFormatSite *in_site);
slim_pix TQueryFormatter_AppendInputData(TQueryFormatter *self, slim_pix in_site_pix, TString in_name, TString in_value);
void TQueryFormatter_TidySiteData(TQueryFormatter *self, slim_pix in_site_pix);
void TQueryFormatSite_Initialize(TQueryFormatSite *self, slim_int in_chset);
void TQueryFormatSite_Tidy(TQueryFormatSite *self);
void TQueryFormatSite_Finalize(TQueryFormatSite *self);
#ifdef SLIM_CONFIG_DEBUG
slim_int test_query_formatter(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_site, slim_char *in_query);
#endif

/* nf_queryformatter_deserialize.c */


/* nf_webdatamanager.c */

slim_pix TWebDataManager_NextInfo(TWebDataManager *self, slim_pix in_info_pix, slim_int in_key_type);
slim_pix TWebDataManager_PrevInfo(TWebDataManager *self, slim_pix in_info_pix, slim_int in_key_type);
void TWebDataManager_ChainFirstList(TWebDataManager *self, slim_pix in_list_pix);
void TWebDataManager_UnchainFormItem(TWebDataManager *self, slim_pix in_pix);
void TWebDataManager_ChainFirstInfo(TWebDataManager *self, slim_pix in_info_pix);
slim_bool TWebDataManager_SetFlag(TWebDataManager *self, slim_pix in_info_pix, slim_short in_flag);
slim_bool TWebDataManager_CancelFlag(TWebDataManager *self, slim_pix in_info_pix, slim_short in_flag);
void TWebDataManager_RemoveInfo(TWebDataManager *self, slim_pix in_pix);
TString TWebDataManager_Encode(TWebDataManager *self, TString in_str);
slim_bool TWebDataManager_PrependFormData(TWebDataManager *self, TURLString in_url, TString in_form_name, TString in_form_id, TString in_input_name, TString in_input_value);
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
void test_webdata_manager(void);
#endif

/* nf_webdatamanager_browser.c */


/* nf_webdatamanager_serialize.c */

