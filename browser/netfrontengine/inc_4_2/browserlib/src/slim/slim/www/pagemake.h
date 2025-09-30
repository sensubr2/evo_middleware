/*
	pagemake.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PAGEMAKE_H
#define SLIM_WWW_PAGEMAKE_H

SLIM_BEGIN_C_LINKAGE

/*
 * PageMaker
 */
typedef slim_bool (*PageMaker_IsValidURIProc)(TPageMaker *self, slim_pix in_pix, TOutlineItem *in_item, TURLString in_uri);
typedef slim_int  (*PageMaker_DoChainNodeProc)(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_pix);
typedef slim_int  (*PageMaker_DoUnchainNodeProc)(TPageMaker *self, slim_pix in_pix);
typedef slim_int  (*PageMaker_DoDeleteNodeProc)(TPageMaker *self, slim_pix in_pix);
typedef slim_int (*PageMaker_InsertBeforeNodeProc)(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_pix, slim_pix in_child_end, TInvokerInfo *in_invoker);
typedef slim_int (*PageMaker_ReplaceChildNodeProc)(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker);
typedef slim_int (*PageMaker_ReplaceElementProc)(TPageMaker *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_partial_root_pix, slim_opaque in_requester, TInvokerInfo *in_invoker);
typedef slim_int (*PageMaker_InsertElementProc)(TPageMaker *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker);
typedef slim_int (*PageMaker_RemoveChildNodeProc)(TPageMaker *self, slim_pix in_parent_pix, slim_pix in_child_pix, slim_pix in_child_end, TInvokerInfo *in_invoker);
typedef slim_int (*PageMaker_RequestRePagemakeProc)(TPageMaker *self, slim_pix in_pix, slim_int in_flag);
typedef slim_int (*PageMaker_QueryModifyAttributeProc)(TPageMaker *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag);
typedef slim_int (*PageMaker_NotifyModifyAttributeProc)(TPageMaker *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_char *in_value, slim_int in_value_len, TInvokerInfo *in_invoker);
typedef slim_bool (*PageMaker_IsRequestingMutationProc)(TPageMaker *self, slim_opaque in_requester);
typedef slim_bool (*PageMaker_IsWaitForMutationProc)(TPageMaker *self, slim_pix in_pix);
typedef slim_bool (*PageMaker_IsWaitForFormatProc)(TPageMaker *self, slim_pix in_pix);
typedef slim_int (*PageMaker_NotifyCreateElementProc)(TPageMaker *self, slim_pix in_outline_pix);
typedef void (*PageMaker_NotifyWakeupPageStandByProc)(TPageMaker *self, slim_pix in_outline_pix);
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
typedef slim_int (*PageMaker_SetStyleSheetDisabled)(TPageMaker *self, slim_pix in_page_style_pix, slim_bool in_disabled);
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

typedef struct TPageMakerClass_ TPageMakerClass;
struct TPageMakerClass_ {
	slim_int fPageMakerType;
	void (*fTidyProc)(TPageMaker *in_self, slim_int in_reason);
	slim_bool (*fStartProc)(TPageMaker *in_self, TPageMakerClass *in_class, TNetDoc *in_netdoc, TBrowserPane *in_pane);
	slim_int (*fProgressProc)(TPageMaker *in_self);
	void (*fAbortProc)(TPageMaker *in_self);
	slim_bool (*fInitStyleProc)(TPageMaker *in_self, slim_pix in_pix, TOutlineItem *in_item, TElementStyleInitializer *in_style_init);
	slim_int (*fNotifyChangeContentProc)(TPageMaker *in_self, TBrowserPane *in_pane, TContentRequest *in_req, TInvokerInfo *in_invoker_info, slim_bool *out_need_req);
	PageMaker_IsValidURIProc fIsValidURI;
	slim_int (*fRegisterStyleProc)(TPageMaker *self, slim_pix in_pix, slim_pix in_page_style_pix, slim_int in_dir);
	slim_bool (*fRegisterClientPullProc)(TPageMaker *self, slim_char *in_url, slim_int in_url_len, slim_int in_time);
	PageMaker_DoChainNodeProc fDoChainNodeProc;
	PageMaker_DoUnchainNodeProc fDoUnchainNodeProc;
	PageMaker_DoDeleteNodeProc fDoDeleteNodeProc;
	PageMaker_InsertBeforeNodeProc fInsertBeforeNodeProc;
	PageMaker_ReplaceChildNodeProc fReplaceChildNodeProc;
	PageMaker_ReplaceElementProc fReplaceElementProc;
	PageMaker_InsertElementProc fInsertElementProc;
	PageMaker_RemoveChildNodeProc fRemoveChildNodeProc;
	PageMaker_RequestRePagemakeProc fRequestRePagemakeProc;
	PageMaker_QueryModifyAttributeProc fQueryModifyAttributeProc;
	PageMaker_NotifyModifyAttributeProc fNotifyModifyAttributeProc;
	PageMaker_IsRequestingMutationProc fIsRequestingMutationProc;
	PageMaker_IsWaitForMutationProc fIsWaitForMutationProc;
	PageMaker_IsWaitForFormatProc fIsWaitForFormatProc;
	PageMaker_NotifyCreateElementProc fNotifyCreateElementProc;
	PageMaker_NotifyWakeupPageStandByProc fNotifyWakeupPageStandByProc;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	PageMaker_SetStyleSheetDisabled fSetStyleSheetDisabledProc;
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
};

struct TPageMaker_ {
	struct TPageMakerClass_ *fClass;
	TNetDoc *fNetDoc;
	TPageOutline *fPageOutline;
	struct TBrowserPane_ *fPane;
	TPageLayout *fPageLayout;
	TAWSPane fAWSPane;
	TAWSInterface *fAWSInterface;
	TPageEditor *fPageEditor;
	TEditorBeforeThis fBeforeThis;
};

/*
 * AnonymousPageMaker
 */
typedef struct TAnonymousPageMaker_ TAnonymousPageMaker;
struct TAnonymousPageMaker_ {
	TPageMaker fBase;
	slim_opaque fUserData;
};


SLIM_END_C_LINKAGE

#endif
