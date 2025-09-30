/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_browser_app_smil.c */

#ifdef SLIM_CONFIG_USE_SMIL
SLIM_API slim_int TBrowser_WindowSMILTopSeqNum(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_int TBrowser_WindowSMILCurrentSeqIndex(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowSMILPlayIndexSeq(TBrowser *self, TBrowserWindow *in_window, slim_int in_index);
SLIM_API slim_bool TBrowser_WindowSMILPlayFirstSeq(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowSMILPlayLastSeq(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowSMILReplayCurrentSeq(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowSMILPlayPrevSeq(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowSMILPlayNextSeq(TBrowser *self, TBrowserWindow *in_window);
SLIM_API slim_bool TBrowser_WindowSMILSave(TBrowser *self, TBrowserWindow *in_window, TSMILContext *out_context);
SLIM_API slim_bool TBrowser_WindowSMILRestore(TBrowser *self, TBrowserWindow *in_window, TSMILContext *in_context);
SLIM_API slim_bool TBrowser_WindowSMILRestoreToNext(TBrowser *self, TBrowserWindow *in_window, TSMILContext *in_context);
SLIM_API slim_int TBrowser_WindowSMILGetMinTimerCount(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowSMILGetScrollInfo(TBrowser *self, TBrowserWindow *in_window, slim_int *out_document_height, slim_int *out_viewport_height, slim_int *out_display_top, slim_int *out_document_width, slim_int *out_viewport_width, slim_int *out_display_left);
SLIM_API void TBrowser_WindowSMILDeactivate(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_WindowSMILActivate(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_Stop(TBrowser *self);
SLIM_API void TBrowser_Continue(TBrowser *self);
SLIM_API slim_int TBrowserPane_SMILPause(TBrowserPane *self);
SLIM_API slim_int TBrowserPane_SMILResume(TBrowserPane *self);
SLIM_API slim_bool TBrowserPane_SMILIsPaused(TBrowserPane *self);
SLIM_API void TSMILPrefSet_Initialize(TSMILPrefSet *self);
SLIM_API void TSMILPrefSet_Finalize(TSMILPrefSet *self);
SLIM_API void TBrowser_SetSMILPrefSet(TBrowser *self, TSMILPrefSet *in_set);
SLIM_API slim_int TBrowserPane_SMILGetMetaContent(TBrowserPane *self, slim_char *in_s, slim_int in_len, slim_char *in_buf, slim_int in_buf_len, slim_int *out_len);
SLIM_API slim_int TBrowser_SMILSetSysSoundVolume(TBrowser *self, slim_int in_volume);
SLIM_API slim_int TBrowserPane_SMILGetCurrMediaInfoIter(TBrowserPane *self, TSMILMediaInfoIterator *out_iter);
SLIM_API slim_int TBrowserPane_SMILGetMediaInfoIterByIndex(TBrowserPane *self, slim_int in_index, TSMILMediaInfoIterator *out_iter);
SLIM_API slim_bool TSMILMediaInfoIterator_Next(TSMILMediaInfoIterator *self, TSMILMediaInfo *out_info);
SLIM_API slim_int TBrowserPane_SMILRenderFirstFrame(TBrowserPane *self, slim_int in_index);
SLIM_API slim_int TBrowserPane_SMILSetNoDrawArea(TBrowserPane *self, TRect *in_rect);
SLIM_API slim_int TBrowserPane_SMILSetSystemAudioDesc(TBrowserPane *self, slim_int in_enum);
SLIM_API slim_int TBrowserPane_SMILSetSystemBitrate(TBrowserPane *self, slim_int in_bitrate);
SLIM_API slim_int TBrowserPane_SMILSetSystemCaptions(TBrowserPane *self, slim_int in_enum);
SLIM_API slim_int TBrowserPane_SMILSetSystemComponent(TBrowserPane *self, slim_char *in_s, slim_int in_len);
SLIM_API slim_int TBrowserPane_SMILSetSystemCPU(TBrowserPane *self, slim_char *in_s, slim_int in_len);
SLIM_API slim_int TBrowserPane_SMILSetSystemLanguage(TBrowserPane *self, slim_char *in_s, slim_int in_len);
SLIM_API slim_int TBrowserPane_SMILSetSystemOperatingSystem(TBrowserPane *self, slim_char *in_s, slim_int in_len);
SLIM_API slim_int TBrowserPane_SMILSetSystemOverdubOrSubtitle(TBrowserPane *self, slim_int in_enum);
SLIM_API slim_int TBrowserPane_SMILSetSystemOverdubOrCaption(TBrowserPane *self, slim_int in_enum);
SLIM_API slim_int TBrowserPane_SMILSetSystemRequired(TBrowserPane *self, slim_char *in_s, slim_int in_len);
SLIM_API slim_int TBrowserPane_SMILSetSystemScreenDepth(TBrowserPane *self, slim_int in_depth);
SLIM_API slim_int TBrowserPane_SMILSetSystemScreenSize(TBrowserPane *self, slim_int in_width, slim_int in_height);
#endif /* SLIM_CONFIG_USE_SMIL */

/* slim_parser_smil.c */


/* slim_parser_smil_text.c */


/* slim_pmaker_smil.c */


/* slim_pmaker_smil_animate.c */


/* slim_pmaker_smil_control.c */


/* slim_pmaker_smil_trans_audio.c */


/* slim_pmaker_smil_trans_text.c */


/* slim_pmaker_smil_transition.c */


/* slim_token_smilat0.c */


/* slim_token_smilel0.c */


/* slim_token_smilft0.c */


/* slim_token_smilkw0.c */

