/*
	wmlctx.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_CONTEXT_H_PRIVATE
#define SLIM_WWW_WML_CONTEXT_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* VarTable */
#define TWMLVarTable_Use(self) TWMLVarTable_UseX((self),slim_true)
#define TWMLVarTable_Disuse(self) TWMLVarTable_UseX((self),slim_false)

/* Context */
#define TWMLContext_BrowserHistory(self) (&((TBrowserWindow *)self->fWindow)->fHistory)

#define TWMLContext_SetBackByError(self) ((self)->fFlag |= SLIM_WMLCTX_FLAG_BACKBYERROR)
#define TWMLContext_ClearBackByError(self) ((self)->fFlag &= ~SLIM_WMLCTX_FLAG_BACKBYERROR)
#define TWMLContext_SetRenovate(self) ((self)->fFlag |= SLIM_WMLCTX_FLAG_RENOVATE)
#define TWMLContext_ClearRenovate(self) ((self)->fFlag &= ~SLIM_WMLCTX_FLAG_RENOVATE)

#define TWMLContext_AddLoopCount(self) ((self)->fLoopCount++)
#define TWMLContext_ClearLoopCount(self) ((self)->fLoopCount = 0)

#define TWMLContext_SetPendingVar(self, chset, n, nl, v, vl) ((slim_bool)TWMLContext_SetGetVarX((self), (chset), (n), (nl), (v), (vl), slim_true, slim_false))
#define TWMLContext_SetVar(self, chset, n, nl, v, vl) ((slim_bool)TWMLContext_SetGetVarX((self), (chset), (n), (nl), (v), (vl), slim_false, slim_false))
#define TWMLContext_GetPendingVar(self, chset, n, nl) ((TString)TWMLContext_SetGetVarX((self), (chset), (n), (nl), slim_nil, 0, slim_true, slim_true))
#define TWMLContext_GetVar(self, chset, n, nl) ((TString)TWMLContext_SetGetVarX((self), (chset), (n), (nl), slim_nil, 0, slim_false, slim_true))

#define TWMLContext_CurrentVarTable(self) ((self)->fCurrentVarTable)

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
/* WMLScript API. */
void WMLScript_Initialize(void);
void WMLScript_Finalize(void);
void WMLScript_Tidy(void);
slim_int WMLScript_HandleContent(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane);
void WMLScript_Progress(TBrowserWindow *in_window, slim_int *out_sleep);
TWMLPageMaker * WMLScript_WMLPageMaker(void);
void WMLScript_RegisterURLToGo(slim_char *in_url);
void WMLScript_RegisterToGoToPrev(void);
void WMLScript_NewContext(void);
slim_bool WMLScript_StartRefresh(void);
slim_bool WMLScript_StartRetrieveTextualContent(slim_char *in_url, slim_char *in_content_type, slim_int *out_status_code);
slim_bool WMLScript_StartRetrieveExternalScript(slim_char *in_url);
slim_bool WMLScript_RetrieveTextualContentDone(slim_int *out_status_code);
slim_bool WMLScript_PostAlertDlg(TString in_message);
void WMLScript_ReplyToAlertDlg(void);
slim_bool WMLScript_PostConfirmDlg(TString in_message, TString in_positiveLabel, TString in_negativeLabel);
void WMLScript_ReplyToConfirmDlg(slim_bool in_confirmed);
slim_bool WMLScript_PostPromptDlg(TString in_message, TString in_value);
void WMLScript_ReplyToPromptDlg(TString in_result_string);
void WMLScript_SetPendingClear(void);
void WMLScript_SetPendingToContinue(void);
slim_bool WMLScript_IsPending(void);
void WMLScript_Abort(void);
slim_bool WMLScript_IsAborted(void);
slim_bool WMLScript_ConfirmDlgReplyConfirmed(void);
TString WMLScript_PromptDlgReplyString(void);
void WMLScript_PromptDlgDeleteString(void);
TString WMLScript_URLToGo(void);
TString WMLScript_URLToGoReferer(void);
slim_bool WMLScript_IsGoToPrev(void);
void WMLScript_SetContinueType_NormalCall(void);
void WMLScript_SetContinueType_Continue(void);
void WMLScript_DisposeTextualContent(void);
TContent WMLScript_TextualContent(void);
void WMLScript_DisposeExternalScriptContent(void);
TContent WMLScript_ExternalScriptContent(void);
slim_bool WMLScript_IsRefreshing(TWMLPageMaker *in_pmaker);
void WMLScript_FatalContinue(slim_char *in_funcname);
void WMLScript_PushToContinue(void *in_value);
void *WMLScript_PopToContinue(void);
slim_bool WMLScript_IsNormalCall(void);
slim_bool WMLScript_IsContinue(void);
void WMLScript_Notify_WMLPageMaker_EnterCard(TWMLPageMaker *in_pmaker);
void WMLScript_Notify_WMLPageMaker_ExitCard(TWMLPageMaker *in_pmaker);
void WMLScript_Notify_WMLPageMaker_Tidy(TWMLPageMaker *in_pmaker);
slim_bool WMLScript_IsKilled(void);

/* Utility. */
slim_bool WMLScriptUtil_IsWMLBrowserWindow(TBrowserWindow *in_window);
slim_bool WMLScriptUtil_CompareContentType(TContent in_content, slim_char *in_content_type);
slim_bool WMLScriptUtil_PreprocessContent(TContent in_content, slim_char *in_script_url);
void WMLScriptUtil_DumpExpandedVar(slim_char *in_name, slim_int in_name_len, TString in_val);

/* Added function. */
void TWMLContext_ClearCurrentVar(TWMLContext *self);
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

SLIM_END_C_LINKAGE

#endif
