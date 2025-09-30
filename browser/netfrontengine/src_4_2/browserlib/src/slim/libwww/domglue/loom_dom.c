/*
	loom_dom.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#include <slim/www/loom_dom.h>
#include <slim/www/domevent.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/www/domevent.h>
#include <slim/private/token/dom822const.h>
#include <slim/private/token/dom712const.h>
#include <libwww/dom/slim_dom_ext_private.h>

#ifdef SLIM_CONFIG_USE_WEBGL
#include <slim/private/www/loom_dom_typedarrays.h>
#endif
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <slim/private/www/loom_vocab_domglueid.h>
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_USE_HBBTV
#include <libwww/dom/slim_dom_ext_framework.h>
#endif

static slim_bool TDOMObj_IsClassObj(TScriptEngineClass *in_engine_class, TDOMObj self);
static slim_int TDOMBindEntry_HashValue(TDOMBindEntry *in_entry);

/* TDOMBindHash */

#define TDOMBindHash_LocateEntry(self, in_pix) ((TDOMBindEntry*)(TDOMVarBag_LocateItem((self)->fItemColl, (in_pix))))
#define TDOMBindHash_UnlocateEntry(self, in_pix) (TDOMVarBag_UnlocateItem((self)->fItemColl, (in_pix)))
#define TDOMBindHashX_LocateEntry(self, in_pix) ((TDOMBindEntry*)(TDOMVarBag_LocateItem((self)->fItemColl, (in_pix))))
#define TDOMBindHashX_UnlocateEntry(self, in_pix) (TDOMVarBag_UnlocateItem((self)->fItemColl, (in_pix)))
#define TDOMBindHashX_GetHashValue(self, in_entry) (SLIM_POSITIVE_MOD(TDOMBindEntry_HashValue((in_entry)), (self)->fSize))
#define TDOMBindHashX_NeedToRehash(self) (!((self)->fBindHashFlag & SLIM_DOM_BIND_HASH_FLAG_REACHED_LIMIT) && ((self)->fCurrendUsed >= (self)->fSize))

static slim_bool TDOMBindHash_Initialize(TDOMBindHash *self, TDOMVarBag *in_varbag);
static void TDOMBindHash_Finalize(TDOMBindHash *self);
static slim_bool TDOMBindHashX_Rehash(TDOMBindHashX *self);
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
static void TDOMBindHash_DebugDumpDistribution(TDOMBindHash *self);
#endif
static TDOMBindHashX* TDOMBind_SelectHash(TDOMBind *self, TDOMBindEntry *in_entry);
static void TDOMBindHashX_Insert(TDOMBindHashX *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry, slim_int in_hash);
static slim_pix TDOMBindHashX_Find(TDOMBindHashX *self, TDOMBindEntry *in_entry, slim_int *out_hash);
static slim_bool TDOMBind_EntryNeedNotifiedReset(TDOMBind *self, TDOMBindEntry *in_entry);
static slim_bool TDOMBind_EntryNeedNotifiedUnchain(TDOMBind *self, TDOMBindEntry *in_entry);

/* DOMBindLocalParam */

void
TDOMBindLocalParam_TidyDialogTS(TBRLocalParam *base)
{
	TDOMBindLocalParam_Dialog *self = (TDOMBindLocalParam_Dialog *)base;
	if (self->fUserData)
		TString_Delete((TString)(self->fUserData));
}

slim_bool
TDOMBind_SetWaitForDialogX(TDOMBind *self, slim_opaque in_thread, slim_int in_type, slim_bool in_ts)
{
	TDOMBindLocalParam_Dialog param;

	SLIM_ASSERT(TDOMBind_FindLocalParam(self, SLIM_DBLCPRM_DIALOG) == slim_pix_nil);

	if (in_ts)
		TBRLocalParam_Init(&param.fBase, SLIM_DBLCPRM_DIALOG, TDOMBindLocalParam_TidyDialogTS);
	else
		TBRLocalParam_Init(&param.fBase, SLIM_DBLCPRM_DIALOG, slim_nil);
	param.fType = in_type;
	param.fFlag = SLIM_DBLCPRM_FLAG_WAIT_FOR_REPLY;
	param.fThread = in_thread;
	param.fUserData = slim_nil;

	if (!TDOMBind_AppendLocalParam(self, &param.fBase, sizeof(param))) {
		TBRLocalParam_Tidy(&param.fBase);
		return slim_false;
	}
	return slim_true;
}

void
TDOMBind_SetClearDialogFlag(TDOMBind *self, slim_int in_flag, slim_bool in_set)
{
	TDOMBindLocalParam_Dialog *param;
	slim_pix pix;

	pix = TDOMBind_FindLocalParam(self, SLIM_DBLCPRM_DIALOG);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix != slim_pix_nil) {
		param = (TDOMBindLocalParam_Dialog *)TDOMBind_LocateLocalParam(self, pix);
		if (in_set)
			param->fFlag |= in_flag;
		else
			param->fFlag &= ~in_flag;
		TDOMBind_UnlocateLocalParam(self, pix);
	}
}

void
TDOMBind_ClearReturnFromDialog(TDOMBind *self)
{
	slim_pix pix;

	pix = TDOMBind_FindLocalParam(self, SLIM_DBLCPRM_DIALOG);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix != slim_pix_nil)
		TDOMBind_DeleteLocalParam(self, pix);
}

slim_int
TDOMBind_BlockingDialogType(TDOMBind *self, slim_int in_flag)
{
	TDOMBindLocalParam_Dialog *param;
	slim_pix pix;
	slim_int type;

	pix = TDOMBind_FindLocalParam(self, SLIM_DBLCPRM_DIALOG);
	if (pix == slim_pix_nil)
		return SLIM_DBLCPRM_TYPE_DUMMY;
	param = (TDOMBindLocalParam_Dialog *)TDOMBind_LocateLocalParam(self, pix);
	if (param->fFlag & in_flag)
		type = param->fType;
	else
		type = SLIM_DBLCPRM_TYPE_DUMMY;
	TDOMBind_UnlocateLocalParam(self, pix);
	return type;
}

slim_bool
TDOMBind_IsBlockingByOtherDialog(TDOMBind *self, slim_opaque in_thread)
{
	TDOMBindLocalParam_Dialog *param;
	slim_pix pix;
	slim_bool result;

	pix = TDOMBind_FindLocalParam(self, SLIM_DBLCPRM_DIALOG);
	if (pix == slim_pix_nil)
		return slim_false;
	param = (TDOMBindLocalParam_Dialog *)TDOMBind_LocateLocalParam(self, pix);
	result = (param->fThread != in_thread);
	TDOMBind_UnlocateLocalParam(self, pix);
	return result;
}

slim_opaque
TDOMBind_GetSetDialogUserData(TDOMBind *self, slim_opaque *in_userdata)
{
	TDOMBindLocalParam_Dialog *param;
	slim_opaque userdata = slim_nil;
	slim_pix pix;

	pix = TDOMBind_FindLocalParam(self, SLIM_DBLCPRM_DIALOG);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix != slim_pix_nil) {
		param = (TDOMBindLocalParam_Dialog *)TDOMBind_LocateLocalParam(self, pix);
		userdata = param->fUserData;
		if (in_userdata)
			param->fUserData = *in_userdata;
		TDOMBind_UnlocateLocalParam(self, pix);
	}
	return userdata;
}

/* same origin policy */
static slim_bool
DOMBind_CheckSameOriginPolicy(TURLSchemeInfoClass *in_scheme_class, TURLString in_obj_url, TURLString in_ref_url, slim_bool in_check_path)
{
	slim_bool same;
	slim_char *obj_s, *ref_s;
	slim_split_ss obj_ss[SLIM_SPLITURL_SPLITS], ref_ss[SLIM_SPLITURL_SPLITS], obj_path[2], ref_path[2];

	SLIM_ASSERT(!TURLString_IsAboutBlank(in_obj_url));

	obj_s = TURLString_Locate(in_obj_url);
	ref_s = TURLString_Locate(in_ref_url);
	URLSchemeInfo_SplitURL(in_scheme_class, obj_s, TURLString_Length(in_obj_url), obj_ss);
	URLSchemeInfo_SplitURL(in_scheme_class, ref_s, TURLString_Length(in_ref_url), ref_ss);
	same = slim_ss_streq_ss(obj_s, obj_ss[SLIM_SPLITURL_PATH].s - obj_s,
							ref_s, ref_ss[SLIM_SPLITURL_PATH].s - ref_s);
	if (same) {
		if (in_check_path) {
			SLIM_SPLIT_SS_SET(obj_path[0], obj_ss[SLIM_SPLITURL_PATH].s, obj_ss[SLIM_SPLITURL_PATH].len);
			SLIM_SPLIT_SS_SET(ref_path[0], ref_ss[SLIM_SPLITURL_PATH].s, ref_ss[SLIM_SPLITURL_PATH].len);
			slim_rsplboth_char(obj_path, SLIM_C('/'));
			slim_rsplboth_char(ref_path, SLIM_C('/'));
			if (obj_path[0].len < ref_path[0].len ) {
				same = slim_false;
			} else {
				same = (obj_path[0].s[ref_path[0].len] == SLIM_C('/')) && slim_ss_streq_ss(obj_path[0].s, ref_path[0].len, ref_path[0].s, ref_path[0].len);
			}
		}
	}

	TURLString_Unlocate(in_ref_url);
	TURLString_Unlocate(in_obj_url);
	return same;
}

slim_bool
TScriptEngine_DefaultCheckSameOriginPolicyUS(TScriptEngine self, TURLString in_target_url, slim_bool in_xhr, slim_bool in_target_override)
{
	TScriptEngineClass *engine_class;
	TDOMBind *thread_bind;
	TDOMBindClass *thread_bind_class;
	TURLString source_url;
	slim_bool thread_override;
	slim_bool check_path;

	engine_class = TScriptEngine_Class(self);
	thread_bind = TScriptEngine_GetBind(self);

	if (TURLString_IsAboutBlank(in_target_url)) {
		return slim_true;
	}
	
#ifdef STB_PATCHES_IGNORE_SOP
	if(engine_class->fIgnoreSameOriginPolicy==slim_true) {
		return slim_true;
	}	
#endif

#ifdef STB_PATCHES_213
	/* fixes denial of dvb:// references by origin checking */
	if (TURLString_IsDVB(in_target_url)) {
		return slim_true;
	}
#endif

	if (TURLString_IsFILE(thread_bind->fOriginalSOPURL)) { /* This is OK because fOriginalSOPURL and fSOPURL have common URI-prefix. */
		source_url = thread_bind->fOriginalSOPURL;
		thread_override = slim_false;
		check_path = slim_true;
	} else {
#ifndef SLIM_CONFIG_USE_WIDGET
	SLIM_ASSERT(TURLString_IsHTTP(thread_bind->fOriginalSOPURL) || TURLString_IsHTTPS(thread_bind->fOriginalSOPURL));
#else
	SLIM_ASSERT(TURLString_IsHTTP(thread_bind->fOriginalSOPURL) || TURLString_IsHTTPS(thread_bind->fOriginalSOPURL) || TURLString_IsWIDGET(thread_bind->fOriginalSOPURL));
#endif
	if (in_xhr) {
		source_url = thread_bind->fOriginalSOPURL;
		thread_override = slim_false;
	} else {
		source_url = thread_bind->fSOPURL;
		thread_override = TDOMBind_IsDomainManualOverride(thread_bind);
	}
		check_path = slim_false;
	}
	if (source_url == slim_nil)
		return slim_true;
	if ((!in_target_override && thread_override) || (in_target_override && !thread_override))
		return slim_false;
	thread_bind_class = TScriptEngineClass_GetBindClass(engine_class);

	return DOMUtil_CheckSameOriginPolicy(TBrowser_URLSchemeInfoClass(thread_bind_class->fBrowser), in_target_url, source_url, check_path);
}

slim_bool
TScriptEngine_CheckSameOriginPolicyUS(TScriptEngine self, TURLString in_target_url, slim_bool in_target_override)
{
	TDOMBindClass *bind_class;

	bind_class = TScriptEngine_GetBind(self)->fClass;
	if (bind_class->fCheckPolicyUSProc) {
		return (*bind_class->fCheckPolicyUSProc)(self, in_target_url, in_target_override);
	} else {
		return TScriptEngine_DefaultCheckSameOriginPolicyUS(self, in_target_url, slim_false, in_target_override);
	}
}

slim_bool
TScriptEngine_CheckXHRPolicy(TScriptEngine self, TURLString in_target_url)
{
	TDOMBindClass *bind_class;

	bind_class = TScriptEngine_GetBind(self)->fClass;
	if (bind_class->fCheckXHRPolicyProc) {
		return (*bind_class->fCheckXHRPolicyProc)(self, in_target_url);
	} else {
		return TScriptEngine_DefaultCheckSameOriginPolicyUS(self, in_target_url, slim_true, slim_false);
	}
}

static slim_bool
TScriptEngine_DefaultCheckSameOriginPolicy(TScriptEngine self, TDOMObj in_obj, TToken *in_info, slim_int in_type)
{
	TScriptEngineClass *engine_class;
	TDOMBind *thread_bind, *target_bind;
	TDOMBindWindow *window;
	slim_pix window_pix;
	slim_bool same, permit, target_override, thread_override;
	TDOMBindClass *bind_class;
	slim_int iftype;
	TURLString target_url, thread_url;

	/*
		These valuables are window object members which don't check same origin policy.
		These members are compatible with Firefox 2.
	 */
	SLIM_PRIVATE SLIM_ROM TToken *not_check_window_put [] = {
		&SLIM_TOKEN_DOM0A_location->fBase,
		slim_nil
	};
	SLIM_PRIVATE SLIM_ROM TToken *not_check_window_get [] = {
		&SLIM_TOKEN_DOM0A_closed->fBase,
		&SLIM_TOKEN_DOM0A_document->fBase,
		&SLIM_TOKEN_DOM0A_frames->fBase,
		&SLIM_TOKEN_DOM0A_history->fBase,
		&SLIM_TOKEN_DOM0A_length->fBase,
		&SLIM_TOKEN_DOM0A_parent->fBase,
		&SLIM_TOKEN_DOM0A_self->fBase,
		&SLIM_TOKEN_DOM0A_top->fBase,
		&SLIM_TOKEN_DOM0A_window->fBase,
		&SLIM_TOKEN_DOM0A_location->fBase,
		&SLIM_TOKEN_DOM0A_opener->fBase,
		slim_nil
	};
	SLIM_PRIVATE SLIM_ROM TToken *not_check_window_method [] = {
		&SLIM_TOKEN_DOM0M_blur->fBase,
		&SLIM_TOKEN_DOM0M_close->fBase,
		&SLIM_TOKEN_DOM0M_focus->fBase,
		&SLIM_TOKEN_DOM0M_postMessage->fBase,
		slim_nil
	};

	engine_class = TScriptEngine_Class(self);
	thread_bind = TScriptEngine_GetBind(self);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	/* same window, not other window access */

#ifdef STB_PATCHES_IGNORE_SOP
	if(engine_class->fIgnoreSameOriginPolicy==slim_true) {
		return slim_true;
	}	
#endif

#ifdef STB_PATCHES_212
	if ((!thread_bind->fSelfWindowPix) || (thread_bind->fSelfWindowPix == window_pix))
#else
	if (thread_bind->fSelfWindowPix == window_pix)
#endif
		return slim_true;
	window = DOMBind_LocateItem(bind_class, window_pix);
	if (window->fPane == thread_bind->fSelfPane) {
		DOMBind_UnlocateItem(bind_class, window_pix);
		return slim_true;
	}
	target_bind = window->fBind;
	DOMBind_UnlocateItem(bind_class, window_pix);

#ifdef STB_PATCHES_212
	if ((!target_bind) || (!target_bind->fSelfWindowPix)) {
#else
	if (!target_bind) {
#endif
		/* pane is not started. */
		return slim_true;
	}
	if (target_bind->fBindFlag & SLIM_DOM_BIND_FLAG_ABOUT_BLANK)
		return slim_true;
	if (TURLString_IsFILE(thread_bind->fOriginalSOPURL)) /* This is OK because fOriginalSOPURL and fSOPURL have common URI-prefix. */
		return slim_false;
	same = slim_true;
	target_url = TBrowserPane_GetPaneDomainURL(target_bind->fSelfPane);
	thread_url = TBrowserPane_GetPaneDomainURL(thread_bind->fSelfPane);
	if (target_url != slim_nil && thread_url != slim_nil) {
		target_override = TDOMBind_IsDomainManualOverride(target_bind);
		thread_override = TDOMBind_IsDomainManualOverride(thread_bind);
		same = (!target_override && !thread_override) || (target_override && thread_override);
		if (same)
			same = TURLString_EqualUS(target_url, thread_url);
		TURLString_Delete(target_url);
		TURLString_Delete(thread_url);
	}
	if (same) {
		return slim_true;
	} else if (TDOMObj_IsClassObj(engine_class, in_obj)) {
		/* class object */
		return slim_false;
	} else {
		/* not same scheme, host, port */
		/* check restriction */
		/*
		  There is one exception to the same origin rule. A script can
		  set the value of document.domain to a suffix of the current
		  domain. If it does so, the shorter domain is used for subsequent
		  origin checks. For example, assume a script in the document at
		  http://www.company.com/dir/other.html executes this statement:

		  document.domain = "company.com";
		  After execution of that statement, the page would pass the
		  origin check with http://company.com/dir/page.html.

		  BUT currently, NF3 does not support the function above
		*/
		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		if (iftype == SLIM_DOM0_IF_Window) {
			permit = slim_false;
			if (in_info != slim_nil) {
				switch (in_type) {
				case SLIM_DOM_SOP_TYPE_PUT:
					if (in_info == not_check_window_put[0]) {
						permit = slim_true;
					}
					break;
				case SLIM_DOM_SOP_TYPE_GET:
					if (in_info == not_check_window_get[0] ||
						in_info == not_check_window_get[1] ||
						in_info == not_check_window_get[2] ||
						in_info == not_check_window_get[3] ||
						in_info == not_check_window_get[4] ||
						in_info == not_check_window_get[5] ||
						in_info == not_check_window_get[6] ||
						in_info == not_check_window_get[7] ||
						in_info == not_check_window_get[8] ||
						in_info == not_check_window_get[9] ||
						in_info == not_check_window_get[10]) {
						permit = slim_true;
					}
					break;
				case SLIM_DOM_SOP_TYPE_METHOD:
					if (in_info == not_check_window_method[0] ||
						in_info == not_check_window_method[1] ||
						in_info == not_check_window_method[2] ||
						in_info == not_check_window_method[3]) {
						permit = slim_true;
					}
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			}
		} else if (iftype == SLIM_DOM0_IF_Location) {
			/* getting value is inhibited, setting value is allowed */
			permit = (in_type == SLIM_DOM_SOP_TYPE_PUT) ||
				(in_type == SLIM_DOM_SOP_TYPE_METHOD && in_info != &SLIM_TOKEN_DOM0M_toString->fBase &&
				in_info != &SLIM_TOKEN_DOM0M_valueOf->fBase);
		} else if (iftype == SLIM_DOM1_IF_HTMLDocument) {
			/* IE6 does not allow to access document object itself */
			/* NN6, Opera6 allows to access document object and getElementsByTagName */
			permit = slim_false;
		} else if (DOMIF_GetModuleNum(iftype) != 1) {
			permit = slim_false;
		} else if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Node, iftype) ||
				   DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NodeList, iftype) ||
				   DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
			/* for safety */
			permit = slim_false;
		} else {
			permit = slim_true;
		}
		return permit;
	}
}

slim_bool
TScriptEngine_CheckSameOriginPolicy(TScriptEngine self, TDOMObj in_obj, TToken *in_info, slim_int in_type)
{
	TDOMBindClass *bind_class;

	bind_class = TScriptEngine_GetBind(self)->fClass;
	if (bind_class->fCheckPolicyProc)
		return (*bind_class->fCheckPolicyProc)(self, in_obj, in_info, in_type);
	else
		return TScriptEngine_DefaultCheckSameOriginPolicy(self, in_obj, in_info, in_type);
}

slim_int
TScriptEngine_GetDocumentDomain(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue* out_val)
{
	TDOMBindClass *bind_class;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TURLString url;
	TDOMString domain;

	url = TBrowserPane_GetPaneDomainURL(in_bind->fSelfPane);
	if (url) {
		bind_class = TScriptEngineClass_GetBindClass(TScriptEngine_Class(in_engine));
		URLSchemeInfo_SplitURL(TBrowser_URLSchemeInfoClass(bind_class->fBrowser),
			TURLString_Lock(url), TURLString_Length(url), ss);
		domain = DOMString_NewSS(ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len);
		TURLString_Unlock(url);
		TURLString_Delete(url);
	} else {
		domain = DOMString_NewSS(slim_nil, 0);
	}
	if (domain) {
		if (!TDOMValue_SetNewDOMString(in_engine, out_val, domain)) {
			SLIM_ASSERT(0); /* ugh!; */
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	} else {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
}

static slim_int
TDOMBind_ReplaceSOPURL(TDOMBind *self, slim_char *in_new_s, slim_int in_new_len)
{
	TURLString url, new_url;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TString new_str;
	slim_char *url_s, *old_s;
	slim_int url_len, old_len, result_len, err;
	TStringFormatCookie cookie;
	slim_bool suffix, ok;

	url = TBrowserPane_GetPaneDomainURL(self->fSelfPane);
	if (url == slim_nil)
		return SLIM_E_OK;

	url_s = TURLString_Lock(url);
	url_len = TURLString_Length(url);
	URLSchemeInfo_SplitURL(TBrowser_URLSchemeInfoClass(self->fClass->fBrowser),
		url_s, url_len, ss);
	old_s = ss[SLIM_SPLITURL_HOST].s;
	old_len = ss[SLIM_SPLITURL_HOST].len;

	/* check suffix */
	suffix = ((in_new_len == old_len) ||
		       (in_new_len < old_len) && (old_s[old_len - in_new_len - 1] == SLIM_C('.'))) &&
			  slim_ss_streq_ss(old_s + old_len - in_new_len, in_new_len, in_new_s, in_new_len);
	if (!suffix) {
		TURLString_Unlock(url);
		TURLString_Delete(url);
		return SLIM_E_GENERIC;
	}
	if ((in_new_len == old_len) && (ss[SLIM_SPLITURL_PORT].len == 0)){
		/* do nothing */
		TURLString_Unlock(url);
		TURLString_Delete(url);
		TDOMBind_SetDomainManualOverride(self);
		return SLIM_E_OK;
	}
	/* replace host */
	/* concat url_scheme + new_host, omit url_port */
	new_str = String_NewSS(url_s, old_s - url_s);
	if (!new_str) {
		TURLString_Unlock(url);
		TURLString_Delete(url);
		return SLIM_E_NOMEM;
	}
	TString_ContinueFormat(new_str, &cookie, old_s - url_s);
	ok = TString_FormatSS(new_str, &cookie, in_new_s, in_new_len);
	result_len = TString_EndFormat(new_str, &cookie);
	TURLString_Unlock(url);
	TURLString_Delete(url);
	if (!ok) {
		TString_Delete(new_str);
		return SLIM_E_NOMEM;
	}
	new_url = URLString_NewSS(TString_Lock(new_str), result_len);
	TString_Unlock(new_str);
	TString_Delete(new_str);
	if (!new_url) {
		return SLIM_E_NOMEM;
	}
	if (self->fSOPURL != slim_nil) {
		TURLString_Delete(self->fSOPURL);
	}
	self->fSOPURL = new_url;
	TDOMBind_SetDomainManualOverride(self);
	err = SLIM_E_OK;
	return err;
}

slim_int
TScriptEngine_SetDocumentDomain(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue* in_val)
{
	TDOMString new_host;
	slim_char *new_s;
	slim_int new_len, err;

	new_host = TDOMValue_ToDOMString(in_engine, in_val);
	if (!new_host) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	new_s = TDOMString_Lock(new_host);
	new_len = TDOMString_Length(new_host);
	if (TDOMBind_IsLegalDomain(in_bind, new_s, new_len)) {
		err = TDOMBind_ReplaceSOPURL(in_bind, new_s, new_len);
	} else {
		err = SLIM_E_GENERIC;
	}
	TDOMString_Unlock(new_host);
	TDOMString_Delete(new_host);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else if (err == SLIM_E_GENERIC) {
		TScriptEngine_SetError(in_engine);
	}
	return err;
}

static void
TPaneLocalParam_JavaScriptScheme_Tidy(TBRLocalParam *iself)
{
	TPaneLocalParam_JavaScriptScheme *param = (TPaneLocalParam_JavaScriptScheme *)iself;

	TURLString_Delete(param->fURL);
}

static slim_bool
TBrowserPane_AppendNextLocalParam_JavaScriptScheme(TBrowserPane *self, TURLString in_url, TInvokerInfo *in_invoker_info, slim_int in_request_flag)
{
	TPaneLocalParam_JavaScriptScheme param;
	TURLString url;
	slim_pix pix;

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_url != slim_nil);
#endif
	url = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!url)
		return slim_false;
#endif
	if (!TPaneLocalParam_Init(&param.fBase, SLIM_PANELCPRM_JAVASCRIPTSCHEME, TPaneLocalParam_JavaScriptScheme_Tidy,
		sizeof(TPaneLocalParam_JavaScriptScheme), slim_nil)) {
		TURLString_Delete(url);
		return slim_false;
	}
	param.fURL = url;
	param.fRequestFlag = in_request_flag;
	TInvokerInfo_Duplicate(&param.fInvokerInfo, in_invoker_info);
	pix = TBrowserPane_AppendNextLocalParam(self, &param.fBase);
	if(!pix) {
		TPaneLocalParam_Tidy(&param.fBase);
		return slim_false;
	}
	return slim_true;
}

slim_int
DOMBind_PageMakerNotifyChangeContent(TPageMaker *in_self, TBrowserPane *in_pane, TContentRequest *in_req,
									 TInvokerInfo *in_invoker_info, slim_bool *out_need_req)
{
	slim_char *s;
	slim_int l, err;
	TURLString referer_url, target_url;

	*out_need_req = slim_true;
	s = TURLString_Lock(in_req->fURL);
	l = TURLString_Length(in_req->fURL);
	if (slim_ss_iprefix_ss(s, l, SLIM_T("javascript:"), 11)) {
		if (in_self->fClass == slim_nil) {
			TURLString_Unlock(in_req->fURL);
			if (!TBrowserPane_OpenBlankPage(in_pane, slim_nil, SLIM_CONTENT_BY_DOCWRITE))
				return SLIM_E_NOMEM;
			in_pane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
			if (!TBrowserPane_AppendNextLocalParam_JavaScriptScheme(in_pane, TContentRequest_URL(in_req), in_invoker_info, TContentRequest_Flag(in_req)))
				return SLIM_E_NOMEM;
			*out_need_req = slim_false;
			return SLIM_E_OK;
		} else {
			referer_url = TContentRequest_RefererX(in_req);
			target_url = TBrowserPane_URL(TPageMaker_Pane(in_self));
			if (!target_url || !referer_url ||
				DOMUtil_CheckSameOriginPolicy(in_req->fClass->fURLSchemeInfoClass, target_url, referer_url, TURLString_IsFILE(target_url))) {
				err = TPageDepot_NewPageThread_Scheme(&in_self->fPane->fPageDepot, in_req->fURL, TContentRequest_Flag(in_req), in_invoker_info);
				if (err == SLIM_E_NOMEM) {
					return SLIM_E_NOMEM;
				}
				*out_need_req = slim_false;
			}
		}
	}
	TURLString_Unlock(in_req->fURL);
	return SLIM_E_OK;
}

void
TScriptEngine_QuickObjectCheck(TScriptEngine self, TDOMObj in_obj, slim_bool *out_is_domobj, slim_bool *out_sop_is_checked)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	iTDOMObj *iobj;
	slim_pix window_pix;
	TDOMBind *thread_bind;
	slim_bool is_domobj;

	iobj = TDOMObj_Locate(engine_class, in_obj);
	window_pix = iTDOMObj_GetWindowPix(iobj);
	TDOMObj_Unlocate(engine_class, in_obj);
	thread_bind = TScriptEngine_GetBind(self);
	/* check object is valid and same origin policy */
	if (thread_bind->fSelfWindowPix == window_pix) {
		*out_is_domobj = slim_true;
		*out_sop_is_checked = slim_true;
	} else {
		if (TDOMObj_IsRedirectObj(engine_class, in_obj)) {
			is_domobj = TDOMObj_IsValidRedirectObj(engine_class, in_obj);
		} else {
			is_domobj = TDOMObj_IsDOMObj(engine_class, in_obj);
		}
		*out_is_domobj = is_domobj;
		*out_sop_is_checked = slim_false;
	}
}

/* across window (redirection) */
static slim_int
TScriptEngine_ResolveRedirect(TScriptEngine self, TDOMObj in_obj, TDOMObj *out_redirect_obj, slim_bool *out_deleted)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	slim_int err;
	TBrowserPane *redirect_to_pane;
	TPageDepotScriptEngine *redirect_script_engine;
	TDOMBind *redirect_to;
	TDOMValue value;

	SLIM_ASSERT(TDOMObj_IsDOMObjX(engine_class, in_obj) || TDOMObj_IsRedirectObj(engine_class, in_obj));
	SLIM_ASSERT(TDOMObj_GetInterface(engine_class, in_obj) == SLIM_DOM0_IF_Window);
	err = TDOMObj_GetPane2(engine_class, in_obj, &redirect_to_pane, out_deleted);
	SLIM_IF_THEN(out_deleted && *out_deleted, err == SLIM_E_GENERIC);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(self);
		return err;
	} else if (err != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}
	if (TBrowserPane_NetDoc(redirect_to_pane) == slim_nil)
		return SLIM_E_GENERIC;
	redirect_script_engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(redirect_to_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (redirect_script_engine == slim_nil) {
		return SLIM_E_GENERIC;
	}
	redirect_to = &redirect_script_engine->fDOMBind;
	
	if (!TDOMBind_CreateWindowObj(redirect_to, self, TDOMObj_Nil, &value, redirect_to_pane, slim_false /* not self */))
		return SLIM_E_NOMEM;
	*out_redirect_obj = TDOMValue_GetObj(&value);
	return SLIM_E_OK;
}

static slim_int
TScriptEngine_Redirect2(TScriptEngine self, TDOMObj in_obj, TBrowserPane *in_redirect_to_pane, TDOMObj *out_redirect_obj)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TPageDepotScriptEngine *redirect_script_engine;
	TDOMBind *redirect_to;
	TBrowserPane *pane;
	TDOMValue value;

	SLIM_ASSERT(TDOMObj_IsDOMObjX(engine_class, in_obj) || TDOMObj_IsRedirectObj(engine_class, in_obj));
	SLIM_ASSERT(TDOMObj_GetInterface(engine_class, in_obj) == SLIM_DOM0_IF_Window);

	if (TBrowserPane_NetDoc(in_redirect_to_pane) == slim_nil)
		return SLIM_E_GENERIC;
	redirect_script_engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(in_redirect_to_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (redirect_script_engine == slim_nil)
		return SLIM_E_GENERIC;
	redirect_to = &redirect_script_engine->fDOMBind;
	
	if (!TDOMObj_GetPane3(engine_class, in_obj, &pane)) {
		return SLIM_E_GENERIC;
	}
	if (!TDOMBind_CreateWindowObj(redirect_to, self, TDOMObj_Nil, &value, pane, slim_false /* not self */))
		return SLIM_E_NOMEM;
	*out_redirect_obj = TDOMValue_GetObj(&value);
	return SLIM_E_OK;
}

/* register bind */
static slim_bool
TDOMBind_RegisterBind(TDOMBind *self, TDOMBindEntry *in_entry, slim_pix in_window_pix, slim_int in_size)
{
	TDOMBindHashX *hash;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	slim_int hash_val;
	TScriptEngineClass *engine_class;
	engine_class = TDOMBind_ScriptEngineClass(self);
	
	hash = TDOMBind_SelectHash(self, in_entry);
	if (TDOMBindHashX_NeedToRehash(hash))
		(void)TDOMBindHashX_Rehash(hash);

	SLIM_ASSERT(TDOMBindHashX_Find(hash, in_entry, &hash_val) == slim_pix_nil);
	hash_val = TDOMBindHashX_GetHashValue(hash, in_entry);
	entry_pix = TDOMBind_NewEntry(self, in_size);
	if (entry_pix) {
		/* insert into hash table */
		slim_int type = in_entry->fBase.fType;
		TDOMObj obj = in_entry->fBase.fObj;
		entry = TDOMBind_LockEntry(self, entry_pix);
		slim_memcpy(entry, in_entry, in_size);
		/* instead of deep copy, move string from in_entry to entry */
		if (type == SLIM_DOM_BIND_TYPE_ATTR_NODE) {
			in_entry->fAttrNode.fURI = in_entry->fAttrNode.fPrefix = slim_nil;
			in_entry->fAttrNode.fLocalName = slim_nil;
			in_entry->fAttrNode.fValue = slim_nil;
		} else if ((type == SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT) || (type == SLIM_DOM_BIND_TYPE_COMPLEX_LIST)) {
			in_entry->fComplexObj.fArg = slim_nil;
		}
		
		TDOMBindHashX_Insert(hash, entry_pix, entry, hash_val);
		TDOMBind_UnlockEntry(self, entry_pix);
		if (type != SLIM_DOM_BIND_TYPE_METHOD) {
			/* set window pix and entry pix (reverse reference from script object) */
			TDOMObj_SetWindowPix(engine_class, obj, in_window_pix);
			TDOMObj_SetBindPix(engine_class, obj, entry_pix);
			if (in_window_pix != slim_pix_nil)
				DOMBind_UseDOMBindWindow(self->fClass, in_window_pix, 1);
		}
		SLIM_DOM_NOTIFY(self, SLIM_DOM_NOTIFY_ADD_BIND, entry_pix, 0);
		return slim_true;
	}
	return slim_false;
}

TDOMObj
TDOMBind_FindBind(TDOMBind *self, TDOMBindEntry *in_entry)
{
	TDOMObj result = TDOMObj_Nil;
	slim_pix entry_pix;
	entry_pix = TDOMBind_FindHash(self, in_entry, slim_nil);
	if (entry_pix != slim_pix_nil) {
		/* already allocated script object */
		TDOMBindEntry *entry = TDOMBind_LocateEntry(self, entry_pix);
		result = entry->fBase.fObj;
		TDOMBind_UnlocateEntry(self, entry_pix);
	}
	return result;
}

static slim_pix
TDOMBind_FindNodeBind(TDOMBind *self, slim_pix in_window_pix, slim_pix in_tree_pix, slim_bool in_read_only)
{
	TDOMBindEntry entry;
	slim_pix entry_pix;

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_NODE;
	if (in_read_only)
		entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
	else
		entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fNode.fWindowPix = in_window_pix;
	entry.fNode.fTreePix = in_tree_pix;
	entry.fNode.fAttrList = slim_pix_nil;
	entry_pix = TDOMBind_FindHash(self, &entry, slim_nil);
	return entry_pix;
}

TDOMObj
TDOMBind_FindNodeObj(TDOMBind *self, slim_pix in_window_pix, slim_pix in_tree_pix, slim_bool in_read_only)
{
	TDOMBindEntry entry;
	TDOMObj obj;

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_NODE;
	if (in_read_only)
		entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
	else
		entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fNode.fWindowPix = in_window_pix;
	entry.fNode.fTreePix = in_tree_pix;
	entry.fNode.fAttrList = slim_pix_nil;
	obj = TDOMBind_FindBind(self, &entry);
	return obj;
}

void
TDOMObj_GetListNodeObj(TScriptEngineClass *in_engine_class, TDOMObj in_simple_list_obj, TDOMObj *out_elem_obj, TToken **out_token)
{
	iTDOMObj *iobj;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;

	iobj = TDOMObj_Locate(in_engine_class, in_simple_list_obj);
	iTDOMObj_GetBindAndBindPix(iobj, (slim_opaque*)&bind, &entry_pix);
	TDOMObj_Unlocate(in_engine_class, in_simple_list_obj);
	
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
	*out_elem_obj = entry->fSimpleList.fParent;
	*out_token = entry->fSimpleList.fToken;
	TDOMBind_UnlocateEntry(bind, entry_pix);
}

/* DOMObj class */
#if 0
static slim_bool
TDOMObj_GetReadOnly(TScriptEngineClass *in_class, TDOMObj self) {
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	slim_bool result;
	
	TDOMObj_GetBindAndBindPix(in_class, self, &bind, &entry_pix);
	if (!entry_pix) {
		/* unbound DOM object */
		SLIM_ASSERT(slim_false);
		return SLIM_DOM_READONLY;
	}
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	result = entry->fBase.fReadOnly;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	return result;
}
#endif

TDOMMethodInfo *
DOMBind_FindMethodInfo(TDOMBindClass *self, slim_int in_iftype, jsbFString *in_prop,
	TDOMMethodProcInfo **out_proc_info)
{
	sii_wchar *prop;
	TDOMMethodInfo *info;
	slim_int module = DOMIF_GetModuleNum(in_iftype);
	slim_int ifnum = DOMIF_GetInterfaceNum(in_iftype);
	/* find DOM method binding */
	prop = jsbFString_GetBuffer(in_prop);
	info = DOMBind_MethodFind(self, module, prop, jsbFString_Length(in_prop), out_proc_info);
	if (info && DOMBind_CheckIF(self, module, info->fFlags, ifnum))
		return info;
	return slim_nil;
}

TDOMAttrInfo *
DOMBind_FindAttrInfo(TDOMBindClass *self, slim_int in_iftype, jsbFString *in_prop, slim_int in_type,
					  TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl)
{
	sii_wchar *prop;
	TDOMAttrInfo *info;
	slim_int module = DOMIF_GetModuleNum(in_iftype);
	slim_int ifnum = DOMIF_GetInterfaceNum(in_iftype);
	/* find DOM attr binding */
	prop = jsbFString_GetBuffer(in_prop);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SII_DP(("DOMBind_FindAttrInfo: Searching for property '%s' of IF type %d in DOM%d", prop, in_iftype, module));
#endif
	info = DOMBind_AttrFind(self, module, prop, jsbFString_Length(in_prop), out_proc, out_vtbl, slim_nil);
	if (info && (info->fType | in_type) && DOMBind_CheckIF(self, module, info->fFlags, ifnum))
		return info;
	return slim_nil;
}

TDOMIFInfo *
DOMBind_GetIFInfo(TDOMBindClass *self, slim_int in_iftype)
{
	TDOMModuleEntry *entry;
	TDOMIFInfo *info = slim_nil;
	slim_int num = DOMIF_GetModuleNum(in_iftype);

	SLIM_ASSERT(self->fModules.fModules > num);
	if (self->fModules.fModules > num)
	{
		entry = &self->fModules.fEntry[num];
		info = (TDOMIFInfo*)(((slim_byte*)entry->fInfo) + DOMIF_GetInterfaceNum(in_iftype) * entry->fItemSize);
	}
	return info;
}

slim_char *
DOMBind_GetIFName(TDOMBindClass *self, slim_int in_iftype)
{
	TDOMModuleEntry *entry;

	SLIM_ASSERT(self->fModules.fModules > DOMIF_GetModuleNum(in_iftype));
	entry = &self->fModules.fEntry[DOMIF_GetModuleNum(in_iftype)];
	return entry->fIFNameTable[DOMIF_GetInterfaceNum(in_iftype)];
}

jsFCellObject_vtbl *
DOMBind_GetIFClassTable(TDOMBindClass *self, slim_int in_iftype)
{
	TDOMModuleEntry *entry;

	SLIM_ASSERT(self->fModules.fModules > DOMIF_GetModuleNum(in_iftype));
	entry = &self->fModules.fEntry[DOMIF_GetModuleNum(in_iftype)];
	return &entry->fIFClassTable[DOMIF_GetInterfaceNum(in_iftype)];
}

slim_bool
DOMBind_CheckIFConstructor(TDOMBindClass *self, slim_int in_iftype)
{
	slim_int num = DOMIF_GetModuleNum(in_iftype);
	SLIM_ASSERT(self->fModules.fModules > num);
	if (self->fModules.fModules > num)
		return DOMBind_HasInterfaceObject(self, DOMIF_GetModuleNum(in_iftype), in_iftype);
	else
		return slim_false;

}

slim_bool
DOMBind_IsInherit(TDOMBindClass *self, slim_int in_base, slim_int in_target)
{
	slim_int* child = DOMBind_GetIFInfo(self, in_base)->fChildren;
	if (DOMIF_GetModuleNum(in_base) != DOMIF_GetModuleNum(in_target))
		return slim_false;
	return DOMBind_CheckIF(self, DOMIF_GetModuleNum(in_base), child, DOMIF_GetInterfaceNum(in_target));
}

TDOMObj
DOMBind_NewMethodBind(TScriptEngine self, TDOMBindClass *in_bind_class, slim_pix in_window_pix, slim_int in_objiftype,
	TDOMObj in_prototype, TDOMMethodProcInfo *in_method_proc_info, slim_opaque in_opaque)
{
	TDOMBindEntry entry;
	TDOMObj obj, context_object;
	TDOMBind *bind;
	iTDOMObj *iobj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);;

	bind = DOMBind_WindowTargetBind(in_bind_class, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(self);
		return TDOMObj_Nil;
	}

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_METHOD;
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fMethod.fMethodName = in_method_proc_info->fFuncName;
	obj = TDOMBind_FindBind(bind, &entry);
	if (!obj) {
		context_object = TDOMBind_ContextObject(bind);
		/* allocate new script method object and register binding table */
		obj = TScriptEngine_NewCCode(self, context_object, in_prototype, in_method_proc_info, in_opaque);
		if (obj) {
			if (in_objiftype == SLIM_DOM0_IF_Window) {
				/* override class */
				TDOMObj_SetClass(engine_class, obj, &in_bind_class->fDOMRedirectMethodClass);
			}
			entry.fBase.fObj = obj;
			if (!TDOMBind_RegisterBind(bind, &entry, slim_pix_nil /* one direction reference: TDOMBindEntry -> TDOMObj */,
									   sizeof(TDOMBindMethodEntry))) {
				TDOMObj_GCUnlock(engine_class, obj);
				TScriptEngine_SetMemoryError(self);
				obj = TDOMObj_Nil;
			} else {
				iobj = TDOMObj_Locate(engine_class, obj);
				iTDOMObj_SetWindowPix(iobj, in_window_pix);
				TDOMObj_Unlocate(engine_class, obj);
			}
		} else {
			TScriptEngine_SetMemoryError(self);
			return TDOMObj_Nil;
		}
	}
	return obj;
}
					   

#ifdef SLIM_CONFIG_DOM_DEBUG	
static void
TDOMBind_DebugPrint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMStringFormatCookie cookie;
	slim_int i, argc;
	slim_bool result = slim_true;
	TDOMString str;
	slim_char *s;

	/* convert each argument to string */
	argc = TDOMArgs_Length(in_argv);
	for(i = 0; i < argc; i++) {
		if (!TDOMArgs_ToString(in_engine, in_argv, i)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}

	str = DOMString_NewSS(slim_nil, 0);
	if (!str)
		return;
	
	TJSString_StartFormat(str, &cookie);
	for (i=0; i<argc; i++) {
		TDOMArgs_GetItem(in_argv, i, &v);
		if (!TDOMString_FormatTDOMValue(in_engine, str, &cookie, &v)) {
			result = slim_false;
		}
	}
	TDOMString_EndFormat(str, &cookie);
	SLIM_ASSERT(result);
	s = TDOMString_Lock(str);
	SLIM_DP(("JavaScript %s", s));
	TDOMString_Unlock(str);
	TDOMString_Delete(str);
	
    TScriptEngine_SetReturn_void(in_engine);
}
#endif	

/* DOMObj object */
static slim_char*
DOMBind_NameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_int iftype;
	TDOMBindClass *bind_class  = TScriptEngineClass_GetBindClass(in_engine_class);
	TDOMBind *bind;
	slim_char *str;

	TDOMObj_GetBindAndInterface(in_engine_class, in_obj, &bind, &iftype);
	if (bind_class->fObjNameProc) {
		str = (*bind_class->fObjNameProc)(bind, in_obj);
		if (str)
			return str;
	}
	return DOMBind_GetIFName(bind_class, iftype);
}	

static slim_bool
TDOMObj_IsUndetectable(TScriptEngineClass *in_class, TDOMObj in_obj)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_int iftype;
	slim_pix bind_pix, window_pix;
	TDOMBindWindow *window;
	TDOMBindEntry *entry;
	slim_bool b, valid;

	iobj = TDOMObj_Locate(in_class, in_obj);
	iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &bind_pix, &window_pix);
	iftype = iTDOMObj_GetInterface(iobj);
	TDOMObj_Unlocate(in_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(in_class);

	b = slim_false;
	if ((iftype == SLIM_DOM1_IF_HTMLCollection) && !(bind_class->fFlag & SLIM_DOMBIND_IECOMPATIBLE)) {
		window = DOMBind_LocateItem(bind_class, window_pix);
		valid = !TDOMBindWindow_IsInvalid(window);
		DOMBind_UnlocateItem(bind_class, window_pix);
		if (valid) {
			entry = TDOMBind_LocateEntry(bind, bind_pix);
			if ((entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST) &&
				(entry->fSimpleList.fToken == &SLIM_TOKEN_DOM1A_all->fBase) &&
				(entry->fSimpleList.fHTMLElemName == slim_nil)) {
				b = slim_true;
			}
			TDOMBind_UnlocateEntry(bind, bind_pix);
		}
	}
	return b;
}

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
static slim_char*
DOMBind_TypeofProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj, slim_int *out_len)
{
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_char *str;
	bind_class = TScriptEngineClass_GetBindClass(in_engine_class);
	if (bind_class->fObjTypeofProc) {
	bind = TDOMObj_GetBind(in_engine_class, in_obj);
		str = (*bind_class->fObjTypeofProc)(bind, in_obj, out_len);
		if (str)
			return str;
	}
	if (TDOMObj_IsUndetectable(in_engine_class, in_obj)) {
		if (out_len) {
			*out_len = 9;
		}
		return SLIM_T("undefined");
	}
	if (out_len) {
		*out_len = 6;
	}
	return SLIM_T("object");
}

slim_bool
DOMBind_ObjGet(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_flag, TDOMValue *out_v)
{
	TDOMAttrInfo *attr_info;
	TDOMAttrProc attr_proc;
	slim_int iftype;
	TDOMBind *bind;
	TScriptEngineClass *engine_class;
	slim_bool is_domobj, is_same_document;
	slim_int err_get;

	engine_class = TScriptEngine_Class(self);

	TScriptEngine_QuickObjectCheck(self, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj) {
		return slim_false;
	}
	if (!is_same_document) {
		if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, slim_nil, SLIM_DOM_SOP_TYPE_GET) &&
			TScriptEngine_DefaultHasProperty(self, in_obj, in_prop, JS_HASPROP_NONE)) {
			TScriptEngine_ThrowSecurityException(self);
			return slim_false;
		}
	}
	if (TScriptEngine_DefaultGet(self, in_obj, in_prop, in_flag, out_v))
		return slim_true;
	TDOMObj_GetBindAndInterface(engine_class, in_obj, &bind, &iftype);
	{
		slim_bool done_special;
		done_special = slim_false;

		/* find DOM attr binding */
		attr_info = DOMBind_FindAttrInfo(bind->fClass, iftype, in_prop, SLIM_DOM_ATTR_ALL, &attr_proc);

		if ((iftype == SLIM_DOM1_IF_HTMLDocument) ||
			(iftype == SLIM_DOM1_IF_HTMLFormElement)) {
			/* SPECIAL CASE */
			/* in this case, user defined property is given priority over DOM attribute */
			err_get = DOMUtil_GetSpecialCase(self, in_obj, in_prop, out_v);
			switch (err_get)
			{
			case SLIM_E_OK:
				return slim_true;
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				/*
				 * CAUTION:
				 * This function is not defined
				 * if SLIM_CONFIG_LOOM is defined.
				 * So, this function is not a part of Loom.
				 * Please ignore this mismatch.
				 */
				return slim_true;
			}
			done_special = slim_true;
		}
		if (attr_info) {
			/* check same origin policy for reading */
			if (!is_same_document) {
				if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &attr_info->fBase, SLIM_DOM_SOP_TYPE_GET)) {
					TScriptEngine_ThrowSecurityException(self);
					return slim_false;
				}
			}

			/* DOM attribute, call attr proc */
			return (*attr_proc)(self, bind, in_obj, iftype, attr_info, out_v, slim_true /* get */);
		}

		if (!done_special) {
			/* SPECIAL CASE */
			err_get = DOMUtil_GetSpecialCase(self, in_obj, in_prop, out_v);
			switch (err_get)
			{
			case SLIM_E_OK:
				return slim_true;
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				/*
				 * CAUTION:
				 * This function is not defined
				 * if SLIM_CONFIG_LOOM is defined.
				 * So, this function is not a part of Loom.
				 * Please ignore this mismatch.
				 */
				return slim_true;
			}
		}

		/* debug function */
#ifdef SLIM_CONFIG_DOM_DEBUG
		if (TFixedString_EqualCS(in_prop, SLIM_T("debugPrint"))) {
			if (!bind->fDebugPrint) {
				TDOMObj context_object;
				context_object = TDOMBind_ContextObject(bind);
				bind->fDebugPrint = TScriptEngine_NewCCode(self, context_object, slim_nil, &bind->fClass->fDebugPrintProcInfo, slim_nil);
			}
			if (bind->fDebugPrint) {
				TDOMValue_SetObj(out_v, engine_class, bind->fDebugPrint); /* [loom] TJSValue is not compatible with TDOMValue  */
				return slim_true;
			} else {
				TScriptEngine_SetMemoryError(self);
				TDOMValue_SetUndefined(out_v);
				return slim_false;
			}
		}
#endif
		return slim_false;
	}
}
#endif /* end !SLIM_CONFIG_LOOM */

#ifdef SLIM_CONFIG_LOOM_DEBUG
static slim_int
TScriptEngine_CheckESMPReadOnlyAttribute(TScriptEngine self, TDOMObj in_obj, slim_int in_iftype, TDOMAttrInfo *in_attr_info, slim_int *out_canput)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	TOutlineItem *item;
	slim_int input_type, off, len;
	slim_char *s;

	switch(in_iftype) {
	case SLIM_DOM1_IF_HTMLImageElement:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_border:
		case SLIM_TKID_DOM1A_height:
		case SLIM_TKID_DOM1A_hspace:
		case SLIM_TKID_DOM1A_name:
		case SLIM_TKID_DOM1A_vspace:
		case SLIM_TKID_DOM1A_width:
			*out_canput = JS_A_READONLY;
			return SLIM_E_OK;
		}
		break;
	case SLIM_DOM1_IF_HTMLInputElement:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_defaultChecked:
		case SLIM_TKID_DOM1A_defaultValue:
			*out_canput = JS_A_READONLY;
			return SLIM_E_OK;
		case SLIM_TKID_DOM1A_name:
			engine_class = TScriptEngine_Class(self);
			TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
			outline = TNetDoc_PageOutline(netdoc);
			item = TPageOutline_LocateItem(outline, tree_pix);
			input_type = SLIM_PAGEINPUT_TEXT;
			if (TPageOutline_FindAttributeByTKID(outline, item->uElement.fAttrPix, SLIM_TKID_HTAT_type, SLIM_xxML_HTML, &off, &len)) {
				s = TPageOutline_LocateContentString(outline, off);
				input_type = slim_www_read_html_input_type(s, len);
				TPageOutline_UnlocateContentString(outline);
			}
			TPageOutline_UnlocateItem(outline, tree_pix);
			switch(input_type) {
			case SLIM_PAGEINPUT_CHECKBOX:
			case SLIM_PAGEINPUT_RADIO:
			case SLIM_PAGEINPUT_SUBMIT:
			case SLIM_PAGEINPUT_RESET:
				*out_canput = JS_A_READONLY;
				return SLIM_E_OK;
			}
			break;
		}
		break;
	case SLIM_DOM1_IF_HTMLOptionElement:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_defaultSelected:
			*out_canput = JS_A_READONLY;
			return SLIM_E_OK;
		}
		break;
	case SLIM_DOM1_IF_HTMLSelectElement:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_length:
			*out_canput = JS_A_READONLY;
			return SLIM_E_OK;
		}
		break;
	case SLIM_DOM1_IF_HTMLDocument:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_title:
			*out_canput = JS_A_READONLY;
			return SLIM_E_OK;
		}
		break;
	}
	return SLIM_E_NOTFOUND;
}
#endif

slim_int
DOMBind_ObjCanPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMCanPutInfo *out_canput)
{
	TDOMAttrInfo *attr_info;
	TDOMAttrProc attr_proc;
	TDOMBind *bind;
	slim_int iftype;
	slim_int err, canput, name_len;
	sii_int charset;
	TScriptEngineClass *engine_class;
	slim_bool is_domobj, is_same_document;
	sii_wchar *name;
	slim_char *propname_arch;
	jsbFBindContext *bind_context;
	jsbFString *prop_string;

	TScriptEngine_QuickObjectCheck(self, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj) {
		return SLIM_E_NOTFOUND;
	}
	engine_class = TScriptEngine_Class(self);
	TDOMObj_GetBindAndInterface(engine_class, in_obj, &bind, &iftype);
	propname_arch = TFixedString_Lock(in_prop);
	name_len = TFixedString_Length(in_prop);
	charset = TScriptEngine_SIICharSet(self);
	name = DOMUtil_NewUTF16SSFromArchCharSetSS(propname_arch, name_len, charset, &name_len);
	TFixedString_Unlock(in_prop);
	if (!name) {
		TScriptEngine_SetMemoryError(self);
		return SLIM_E_NOMEM;
	}
	bind_context = sii_reint_cast(jsbFBindContext *, engine_class->fBindContext);
	prop_string = jsbFBindContext_NewStringSS(bind_context, name, name_len);
	DOMUtil_DeleteUTF16SS(name); name = slim_nil;
	if (!prop_string) {
		TScriptEngine_SetMemoryError(self);
		return SLIM_E_NOMEM;
	}
	err = TScriptEngine_DefaultCanPut(self, in_obj, prop_string, out_canput);
	if (err != SLIM_E_NOTFOUND && err != SLIM_E_OK) {
		return err;
	}

	/* check DOM attr binding */
	attr_info = DOMBind_FindAttrInfo(bind->fClass, iftype, prop_string, SLIM_DOM_ATTR_ALL, &attr_proc, slim_nil);
	name = slim_nil;
	if (attr_info) {
		/* check same origin policy for writing */
		if (!is_same_document) {
			if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &attr_info->fBase, SLIM_DOM_SOP_TYPE_PUT)) {
				return SLIM_E_NOTFOUND;
			}
		}

#ifdef SLIM_CONFIG_LOOM_DEBUG
		if (TScriptEngine_CheckESMPStrictReadOnly(self)) {
			err = TScriptEngine_CheckESMPReadOnlyAttribute(self, in_obj, iftype, attr_info, &out_canput->fAttrFlag);
			if (err != SLIM_E_NOTFOUND) {
				out_canput->fAttrFlag |= JS_A_HOST;
				return err;
			}
		}
#endif
		canput = JS_A_HOST;
		if (attr_info->fType & SLIM_DOM_ATTR_RW) {
			/* readable and writable */
			canput |= JS_A_NORMAL;
		}
		if (attr_info->fType & SLIM_DOM_ATTR_RO) {
			/* only readable */
			canput |= JS_A_READONLY;
		}
		if (attr_info->fType & SLIM_DOM_ATTR_MIX) {
			/* mix attribute, call attr proc for checking */
			if ((*attr_proc)(self, bind, in_obj, iftype, attr_info,
							 slim_nil /* check */, slim_false /* put */))
				canput |= JS_A_NORMAL;
			else
				canput |= JS_A_READONLY;
		}
		if (attr_info->fType & SLIM_DOM_ATTR_TOSTRING) {
			/* attribute should be assigned as string */
			canput |= JS_A_TOSTRING;
		}
		if (attr_info->fType & SLIM_DOM_ATTR_TONUMBER) {
			/* attribute should be assigned as number */
			canput |= JS_A_TONUMBER;
		}
		out_canput->fAttrFlag = canput;
		return SLIM_E_OK;
	} else if (err == SLIM_E_OK) {
		return err;
	}
	err = DOMUtil_SetSpecialCase(self, in_obj, prop_string, slim_nil);
	if (err == SLIM_E_OK) {
		out_canput->fAttrFlag = JS_A_NORMAL | JS_A_HOST; /* writable */
		return SLIM_E_OK;
	}
	if (iftype == SLIM_DOM1_IF_HTMLObjectElement || iftype == SLIM_DOM1_IF_HTMLEmbedElement) {
		err = DOMBind_SetNDCObject(bind, self, in_obj, in_prop, slim_nil, &out_canput->fAttrFlag);
		if (err != SLIM_E_NOTFOUND) {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP);
			out_canput->fAttrFlag |= JS_A_HOST;
			return err;
		}
#ifdef SLIM_CONFIG_USE_HBBTV
		else
		{
			err = TDOMExt_PluginObj_CanPut(self, in_obj, in_prop, out_canput);
			if (err != SLIM_E_NOTFOUND) {
				SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP);
				out_canput->fAttrFlag |= JS_A_HOST;
				return err;
			}
		}
#endif
	}
	if (TScriptEngine_CheckSupportESMP(self)) {
		if (TFixedString_EqualSS(in_prop, SLIM_T("version"), 7)) {
			out_canput->fAttrFlag = JS_A_READONLY | JS_A_HOST;
			return SLIM_E_OK;
		}
	}
	return SLIM_E_NOTFOUND;
}

#ifdef SLIM_CONFIG_LOOM_DEBUG
static slim_bool
TScriptEngine_ESMPIgnoreAssignNegVal(TScriptEngine self, TDOMObj in_obj, slim_int in_iftype, TDOMAttrInfo *in_attr_info, TDOMValue *in_value)
{
	slim_int value;

	switch(in_iftype) {
	case SLIM_DOM1_IF_HTMLInputElement:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_maxLength:
		case SLIM_TKID_DOM1A_size:
			if (!TDOMValue_ToInt32(in_value, self, &value)) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			if (value < 0)
				return slim_true;
			return slim_false;
		default:
			break;
		}
		break;
	case SLIM_DOM1_IF_HTMLTextAreaElement:
		switch(in_attr_info->fBase.fID) {
		case SLIM_TKID_DOM1A_cols:
		case SLIM_TKID_DOM1A_rows:
			if (!TDOMValue_ToInt32(in_value, self, &value)) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			if (value < 0)
				return slim_true;
			return slim_false;
		default:
			break;
		}
		break;
	}
	return slim_false;
}
#endif

slim_bool
DOMBind_ObjPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr)
{
	TDOMAttrInfo *attr_info;
	TDOMAttrProc attr_proc;
	TDOMBind *bind;
	TDOMValue redirect_value;
	slim_int iftype, err, name_len;
	sii_int charset;
	TScriptEngineClass *engine_class;
	TDOMObj value_obj, redirect_value_obj;
	TBrowserPane *redirect_pane;
	slim_bool is_domobj, is_same_document;
	sii_wchar *name;
	slim_char *propname_arch;
	jsbFBindContext *bind_context;
	jsbFString *prop_string;

	engine_class = TScriptEngine_Class(self);
	TScriptEngine_QuickObjectCheck(self, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj) {
		TScriptEngine_SetTypeError(self);
		return slim_false;
	}
	redirect_value = *in_v;
	if (TDOMValue_IsObj(in_v)) {
		value_obj = TDOMValue_GetObj(in_v);
		if (TDOMObj_IsDOMObj(engine_class, value_obj) || TDOMObj_IsValidRedirectObj(engine_class, value_obj)) {
			iftype = TDOMObj_GetInterface(engine_class, value_obj);
			if (iftype == SLIM_DOM0_IF_Window) {
				/* check redirction */
				SLIM_VERIFY(TDOMObj_GetPane(engine_class, in_obj, &redirect_pane));
				/* check lvalue redirect pane is ready */
				if (!redirect_pane->fContent) {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
					SLIM_DP(("Window DOM binding is not ready"));
#endif
					TScriptEngine_WouldBlock(self);
					return slim_true;
				}
				/* redirect rvalue to lvalue binding */
				err = TScriptEngine_Redirect2(self, value_obj, redirect_pane, &redirect_value_obj);
				if (err == SLIM_E_NOMEM)
					return slim_false;
				else if (err == SLIM_E_OK) {
					TDOMValue_SetObj(&redirect_value, engine_class, redirect_value_obj); /* [loom] TJSValue is not compatible with TDOMValue  */
					SLIM_ASSERT(TDOMObj_GetBind(engine_class, in_obj) == TDOMObj_GetBind(engine_class, redirect_value_obj));
				} else {
					/* Ugh!: fail to redirect */
				}
			}
		}
	}
	
	if (in_attr & JS_A_HOST) {
		TDOMObj_GetBindAndInterface(engine_class, in_obj, &bind, &iftype);
	
		/* find DOM attr binding */
		propname_arch = TFixedString_Lock(in_prop);
		name_len = TFixedString_Length(in_prop);
		charset = TScriptEngine_SIICharSet(self);
		name = DOMUtil_NewUTF16SSFromArchCharSetSS(propname_arch, name_len, charset, &name_len);
		TFixedString_Unlock(in_prop);
		if (!name) {
			TScriptEngine_SetMemoryError(self);
			return slim_false;
		}
		bind_context = sii_reint_cast(jsbFBindContext *, engine_class->fBindContext);
		prop_string = jsbFBindContext_NewStringSS(bind_context, name, name_len);
		DOMUtil_DeleteUTF16SS(name); name = slim_nil;
		if (!prop_string) {
			TScriptEngine_SetMemoryError(self);
			return slim_false;
		}
		attr_info = DOMBind_FindAttrInfo(bind->fClass, iftype, prop_string, SLIM_DOM_ATTR_RW | SLIM_DOM_ATTR_MIX, &attr_proc, slim_nil);
		if (attr_info) {
			/* check same origin policy for writing */
			if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &attr_info->fBase, SLIM_DOM_SOP_TYPE_PUT)) {
				TScriptEngine_ThrowSOPSecurityException(self);
				return slim_false;
			}
#ifdef SLIM_CONFIG_LOOM_DEBUG
			if (TScriptEngine_CheckESMPIgnoreAssignNegVal(self)) {
				if (TScriptEngine_ESMPIgnoreAssignNegVal(self, in_obj, iftype, attr_info, in_v))
					return slim_true;
			}
#endif
			/* DOM attribute, call attr proc */
			(*attr_proc)(self, bind, in_obj, iftype, attr_info, &redirect_value, slim_false /* put */);
			/* Ugh!: set appropriate error */
			return slim_true;
		}
		err = DOMUtil_SetSpecialCase(self, in_obj, prop_string, in_v);
		if (err == SLIM_E_NOMEM)
			return slim_false;
		else if (err != SLIM_E_NOTFOUND)
			return slim_true;
		if (iftype == SLIM_DOM1_IF_HTMLObjectElement || iftype == SLIM_DOM1_IF_HTMLEmbedElement) {
			err = DOMBind_SetNDCObject(bind, self, in_obj, in_prop, &redirect_value, slim_nil);
			if (err == SLIM_E_NOMEM)
				return slim_false;
			else if (err != SLIM_E_NOTFOUND)
				return slim_true;
#ifdef SLIM_CONFIG_USE_HBBTV
			else
			{
				err = TDOMExt_PluginObj_Put(self, in_obj, in_prop, in_v, in_attr);
				if (err != SLIM_E_NOTFOUND)
					return slim_true;
			}
#endif
		}
	}

	/* at last, use default put */
	if (!is_same_document) {
		if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, slim_nil, SLIM_DOM_SOP_TYPE_PUT)) {
			TScriptEngine_ThrowSOPSecurityException(self);
			return slim_false;
		}
	}
	return TScriptEngine_DefaultPut(self, in_obj, in_prop, &redirect_value, in_attr);
}

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
static slim_bool
DOMBind_ObjHasProperty(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_attr)
{
	TDOMAttrInfo *attr_info;
	slim_int iftype;
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	slim_bool is_domobj, is_same_document;

	TScriptEngine_QuickObjectCheck(self, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj)
		return slim_false;
	if (TScriptEngine_DefaultHasProperty(self, in_obj, in_prop, in_attr))
		return slim_true;

	if (in_attr & JS_HASPROP_IGNOREHOST) {
		return slim_false;
	}

	engine_class = TScriptEngine_Class(self);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	/* find DOM attr binding */
	attr_info = DOMBind_FindAttrInfo(bind_class, iftype, in_prop, SLIM_DOM_ATTR_ALL, slim_nil);
	if (attr_info)
		return slim_true;

	/* SPECIAL CASE */
	/* because window.closed should be found before <a name="closed">xxx</a> */
	if (DOMUtil_CheckExistenceGetSpecialCase(self, in_obj, in_prop))
		return slim_true;

	/* debug function */
#ifdef SLIM_CONFIG_DOM_DEBUG
	if (TFixedString_EqualCS(in_prop, SLIM_T("debugPrint")))
		return slim_true;
#endif
	return slim_false;
}

static slim_int
DOMBind_ObjApplyOperator(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_dom_apply_operator_proc in_proc, slim_opaque in_userdata, TDOMValue *out_value)
{
	TScriptEngineClass *engine_class;
	slim_bool is_domobj, is_same_document;
	slim_int iftype;
	TDOMBindClass *bind_class;
	TDOMAttrInfo *attr_info;
	slim_int err;

	TScriptEngine_QuickObjectCheck(self, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj || !is_same_document)
		return SLIM_E_NOTSUPPORTED;
	engine_class = TScriptEngine_Class(self);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	/* check DOM attr binding */
	attr_info = DOMBind_FindAttrInfo(bind_class, iftype, in_prop, SLIM_DOM_ATTR_ALL, slim_nil);
	if (attr_info)
		return SLIM_E_NOTSUPPORTED;
	err = DOMUtil_SetSpecialCase(self, in_obj, in_prop, slim_nil);
	if (err != SLIM_E_NOTFOUND)
		return SLIM_E_NOTSUPPORTED;
	return TScriptEngine_DefaultApplyOperator(self, in_obj, in_prop, in_proc, in_userdata, out_value);
}

static slim_bool
DOMBind_ObjDelete(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop)
{
	slim_bool is_domobj, is_same_document;

	TScriptEngine_QuickObjectCheck(self, in_obj, &is_domobj, &is_same_document);
	if (!is_domobj)
		return slim_false;
	if (!is_same_document) {
		if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, slim_nil, SLIM_DOM_SOP_TYPE_PUT)) {
			/* fail to delete property */
			return slim_false;
		}
	}
	if (TScriptEngine_DefaultDelete(self, in_obj, in_prop))
		return slim_true;
	/* always fails to delete property of DOM, do nothing */
	return slim_false;
}

static slim_int
DOMBind_ObjDefaultValue(TScriptEngine self, TDOMObj in_obj, slim_int in_hint, slim_int in_retry)
{
	return TScriptEngine_DefaultDefaultValue(self, in_obj, in_hint, in_retry);
}

static slim_int
DOMBind_ObjEnumerate(TScriptEngine self, TDOMObj in_obj, TDOMEnumCookie *out_i, TFixedString *out_next_id)
{
	slim_int index, iftype, module, ifnum, i, member, mask, err, name_len;
	TFixedString next_id;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMAttrInfo* a_info;
	TDOMModuleEntry *entry;
	slim_split_ss ss;
	slim_char *name;

	err = TScriptEngine_DefaultEnumerate(self, in_obj, out_i, out_next_id);
	if (err != SLIM_E_NOTFOUND) {
		return err;
	}

	index = out_i->fEnumData;
	engine_class = TScriptEngine_Class(self);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	module = DOMIF_GetModuleNum(iftype);
	ifnum = DOMIF_GetInterfaceNum(iftype);
	SLIM_ASSERT(bind_class->fModules.fModules > module);
	entry = &bind_class->fModules.fEntry[module];
	name = slim_nil;
	name_len = 0;
	member = 0;
	i = 0;
	if (TScriptEngine_CheckSupportESMP(self))
		mask = SLIM_FLAG_NONE; /* enumerate all properties */
	else
		mask = SLIM_DOM_ATTR_DONTENUM;
	for (;;) {
		a_info = (*entry->fAttrFind)(entry, slim_nil, i, slim_nil, &ss);
		if (a_info == slim_nil) {
			/* no more properties */
			break;
		}
		if (!(a_info->fType & mask)) {
			if ((*entry->fCheckIF)(a_info->fFlags, ifnum)) {
				if (member == index) {
					name = ss.s;
					name_len = ss.len;
					goto found;
				}
				member++;
			}
		}
		i++;
	}
	return SLIM_E_NOTFOUND;

found:
	out_i->fEnumData = index + 1;
	next_id = FixedString_NewSS(name, name_len);
	if (next_id) {
		*out_next_id = next_id;
		return SLIM_E_OK;
	}
	TScriptEngine_SetMemoryError(self);
	return SLIM_E_NOMEM;
}
#endif /* end !SLIM_CONFIG_LOOM */

static void
DOMBind_DeleteNodeRelatedObject(TNetDoc *in_netdoc, slim_pix in_pix)
{
	TPageDepot *depot;
	slim_pix event_target_pix, listener_pix;
	TPageEventTarget *event_target;
	TPageEventListener *listener;
	slim_int flag;
	slim_bool clear;

	TNetDoc_FindOutlineEventTarget(in_netdoc, in_pix, &depot, &event_target_pix);
	if (depot == slim_nil || event_target_pix == slim_pix_nil)
		return;

	event_target = TPageDepot_LocateItem(depot, event_target_pix);
	flag = event_target->fEventTargetFlag;
	TPageDepot_UnlocateItem(depot, event_target_pix);
	if (!(flag & SLIM_PAGEEVENT_TARGET_SCRIPT_APPENDED))
		return;
	listener_pix = TPageDepot_FirstChild(depot, event_target_pix);
	while (listener_pix) {
		listener = TPageDepot_LocateItem(depot, listener_pix);
		switch (listener->uObject.fEventListenerType) {
		case SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT:
		case SLIM_PAGEEVENT_LISTENER_TYPE_DOM:
			clear = slim_true;
			break;
		default:
			clear = slim_false;
			break;
		}
		TPageDepot_UnlocateItem(depot, listener_pix);
		if (clear) {
			/* clear reference to EventListener object */
			TPageDepot_OverrideScriptListener(depot, listener_pix, slim_nil);
		}
		listener_pix = TPageDepot_NextItem(depot, listener_pix);
	}
}

static void
TDOMBind_DeleteTreeBind(TDOMBind *self, TScriptEngineClass *in_class, TNetDoc *in_netdoc,
	slim_pix in_window_pix, slim_pix in_pix, slim_bool in_gc_all_node)
{
	TPageOutlineTraverse trav;
	TDOMBindEntry *entry;
	slim_pix sub_root_pix, pix, entry_pix, root_pix;
	slim_int dir, nodes;
	TPageOutline *outline = TNetDoc_PageOutline(in_netdoc);

	nodes = 0;
	SLIM_ASSERT(SLIM_IF_THEN(!in_gc_all_node, TPageOutline_IsAncestorOf(outline, outline->fUnchainRoot, in_pix) ||
		TPageOutline_IsAncestorOf(outline, outline->fDeleteRoot, in_pix)));
	sub_root_pix = TPageOutline_TraverseRootPix(outline, in_pix);
	root_pix = TPageOutline_Root(outline);

	TPageOutlineTraverse_Initialize(&trav, sub_root_pix, SLIM_DOWN);
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, sub_root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_UP) {
			entry_pix = TDOMBind_FindNodeBind(self, in_window_pix, pix, pix == root_pix);
			if (entry_pix) {
				SLIM_DOM_NOTIFY(self, SLIM_DOM_NOTIFY_REMOVE_BIND, entry_pix, 0);
				entry = TDOMBind_LocateEntry(self, entry_pix);
				SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
				if (pix != in_pix)
					TDOMObj_ResetClass(self->fScriptEngineClass, entry->fBase.fObj, slim_false);
				TDOMBindEntry_Tidy(entry, self);
				TDOMBind_UnlocateEntry(self, entry_pix);
				TDOMBind_RemoveHash(self, entry_pix);
				TDOMBind_RemoveEntry(self, entry_pix);
				nodes++;
				DOMBind_DeleteNodeRelatedObject(in_netdoc, pix);
			}
		}
	}
	/* Some source codes don't assume that root is unchained. */
	if (root_pix != sub_root_pix) {
		TNetDoc_RequestDeleteTree(in_netdoc, sub_root_pix);
	}
	for(; nodes > 0; nodes--) {
		DOMBind_DeleteDOMBindWindow(self->fClass, in_window_pix);
	}
}

static void
DOMBind_ObjFinalize(TJSClass *in_class, TDOMObj in_obj)
{
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix entry_pix, window_pix, tree_pix;
	TDOMBindEntry *entry;
	TDOMBindWindow *window;
	TNetDoc *netdoc;
	slim_bool valid, gc_all_node;
	slim_int type;
	iTDOMObj *iobj;

	iobj = TDOMObj_Locate(in_class, in_obj);
	iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &entry_pix, &window_pix);
	TDOMObj_Unlocate(in_class, in_obj);

#if 0
	SLIM_DP(("finalize obj = %x, entry = %x", in_obj, entry_pix));
#endif
	if (entry_pix == slim_pix_nil)
		goto delete_bindwindow;
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	type = entry->fBase.fType;
	switch(type) {
	case SLIM_DOM_BIND_TYPE_NODE:
		window = DOMBind_LocateItem(bind->fClass, window_pix);
		netdoc = window->fNetDoc;
		valid = !TDOMBindWindow_IsInvalid(window);
		gc_all_node = (window->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY);
		DOMBind_UnlocateItem(bind->fClass, window_pix);
		if (valid && netdoc) {
			/* delete node */
			tree_pix = entry->fNode.fTreePix;
			TDOMBind_UnlocateEntry(bind, entry_pix);
			TDOMBind_DeleteTreeBind(bind, in_class, netdoc, window_pix, tree_pix, gc_all_node);
			return;
		}
		break;
	}
	SLIM_DOM_NOTIFY(bind, SLIM_DOM_NOTIFY_REMOVE_BIND, entry_pix, 0);
	/* remove bind */
	TDOMBindEntry_Tidy(entry, bind);
	TDOMBind_UnlocateEntry(bind, entry_pix);
	TDOMBind_RemoveHash(bind, entry_pix);
	TDOMBind_RemoveEntry(bind, entry_pix);
	if (type != SLIM_DOM_BIND_TYPE_METHOD) {
delete_bindwindow:
		if (window_pix != slim_pix_nil) {
			bind_class = TScriptEngineClass_GetBindClass(in_class);
			DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
		}
	}
}

static slim_int
TDOMBind_NodeGCCount(TDOMBind *self, TNetDoc *in_netdoc, slim_pix in_pix, slim_bool in_gc_all_node)
{
	TPageOutline *outline;

	if (!in_pix)
		return 0;
	if (!in_gc_all_node) {
		outline = TNetDoc_PageOutline(in_netdoc);
		/* all nodes are chained to root. */
		if ((TPageOutline_FirstChild(outline, outline->fUnchainRoot) == slim_pix_nil) &&
			(TPageOutline_FirstChild(outline, outline->fDeleteRoot) == slim_pix_nil))
			return 1;
		if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_pix))
			return 1;
	}
	if (TNetDoc_IsWaitForMutation(in_netdoc, in_pix))
		return 1;
	return 0;
}

static slim_int
DOMBind_ObjGCCount(TScriptEngineClass *in_class, TDOMObj in_obj)
{
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix entry_pix, tree_pix, window_pix;
	TDOMBindEntry *entry;
	slim_int count;
	TDOMObj node_obj;
	iTDOMObj *iobj;
	TNetDoc *netdoc;
	slim_bool gc_all_node;
	TDOMBindWindow *window;

	if (!TDOMObj_IsDOMObj(in_class, in_obj))
		return 0;
	iobj = TDOMObj_Locate(in_class, in_obj);
	iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &entry_pix, &window_pix);
	TDOMObj_Unlocate(in_class, in_obj);
#ifdef SLIM_CONFIG_LOOM
	if (entry_pix == slim_pix_nil)
		return 0;
#endif /* end SLIM_CONFIG_LOOM */
	bind_class = bind->fClass;
	window = DOMBind_LocateItem(bind_class, window_pix);
	gc_all_node = (window->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY);
	DOMBind_UnlocateItem(bind_class, window_pix);

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	switch(entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_NODE:
		TDOMObj_GetNetDoc(in_class, in_obj, &netdoc);
		count = TDOMBind_NodeGCCount(bind, netdoc, entry->fNode.fTreePix, gc_all_node);
		break;
	case SLIM_DOM_BIND_TYPE_STYLE:
		node_obj = entry->fStyle.fNodeObj;
		TDOMObj_GetNetDocPix(in_class, node_obj, &netdoc, &tree_pix);
		count = TDOMBind_NodeGCCount(bind, netdoc, tree_pix, gc_all_node);
		break;
	case SLIM_DOM_BIND_TYPE_ATTR_NODE:
		node_obj = entry->fAttrNode.fNodeObj;
		if (!TDOMObj_IsNil(node_obj)) {
			TDOMObj_GetNetDocPix(in_class, node_obj, &netdoc, &tree_pix);
			count = TDOMBind_NodeGCCount(bind, netdoc, tree_pix, gc_all_node);
		} else {
			count = 0;
		}
		break;
	case SLIM_DOM_BIND_TYPE_WINDOW_OBJECT:
		count = 1;
		break;
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	case SLIM_DOM_BIND_TYPE_CRYPTO_OBJECT:
		count = 1;
		break;
#endif	/* SLIM_CONFIG_USE_DOM_CRYPTO */
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	case SLIM_DOM_BIND_TYPE_EXTERNAL_OBJECT:
		count = 1;
		break;
#endif	/* SLIM_CONFIG_USE_DOM_EXTERNAL */
	case SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT:
	case SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT:
		count = 1;
		break;
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM_BIND_TYPE_HBBTV_OBJECT:
	case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_OBJECT:
	case SLIM_DOM_BIND_TYPE_HBBTV_LIST:
	case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_LIST:
	case SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT:
		count = 1;
		break;
#endif /* SLIM_CONFIG_USE_HBBTV */
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		TDOMObj_GetNetDocPix(in_class, entry->fSimpleList.fParent, &netdoc, &tree_pix);
		count = TDOMBind_NodeGCCount(bind, netdoc, tree_pix, gc_all_node);
		break;
	case SLIM_DOM_BIND_TYPE_INDEXED_OBJECT:
		count = 1;
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT:
#ifdef SLIM_CONFIG_USE_WEBGL
	case SLIM_DOM_BIND_TYPE_TYPEDARRAYS_OBJECT:
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	case SLIM_DOM_BIND_TYPE_WEBGL_OBJECT:
#endif
		count = 1;
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		/* through */
	case SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT:
		/* through */
	case SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT:
		/* leaves GC to silkworm.  */
		count = 0;
		break;
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	case SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT:
		/* through */
	case SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT:
		count = 1;
		break;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
	case SLIM_DOM_BIND_TYPE_METHOD:
	default:
		count = 1;
		SLIM_ASSERT(slim_false);
		break;
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);
	return count;
}

static void
TDOMBind_ListSetGCGray(TDOMBind *self, TJSClass *in_class, slim_pix in_first, slim_pix in_last, jsFGlobalState *in_gs)
{
	slim_pix pix, next;
	TDOMBindListItem *item;
	TDOMObj obj;

	pix = in_first;
	while(pix) {
		item = TDOMBind_LocateListItem(self, pix);
		next = item->fNext;
		obj = item->fObj;
		TDOMBind_UnlocateListItem(self, pix);
		TDOMObj_SetGCGray(in_class, obj, in_gs);
		pix = next;
	}
}

static void
TDOMBind_GCMarkTree(TDOMBind *self, TJSClass *in_class, TPageOutline *in_outline,
	slim_pix in_window_pix, slim_pix in_tree_pix, slim_bool in_gc_all_node, jsFGlobalState *in_gs)
{
	TPageOutlineTraverse trav;
	slim_pix sub_root_pix, pix, root_pix;
	slim_int dir;
	TDOMObj obj;

	if (!in_gc_all_node) {
		if ((TPageOutline_FirstChild(in_outline, in_outline->fUnchainRoot) == slim_pix_nil) &&
			(TPageOutline_FirstChild(in_outline, in_outline->fDeleteRoot) == slim_pix_nil))
			return;
		if (TPageOutline_IsAncestorOf(in_outline, TPageOutline_Root(in_outline), in_tree_pix))
			return;
	}

	sub_root_pix = TPageOutline_TraverseRootPix(in_outline, in_tree_pix);
	/* Marking for an alone node is unnecessary */
	if (sub_root_pix == in_tree_pix && TPageOutline_FirstChild(in_outline, in_tree_pix) == slim_pix_nil)
		return;
	root_pix = TPageOutline_Root(in_outline);

	TPageOutlineTraverse_Initialize(&trav, in_tree_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, in_outline, &pix, &dir);
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, sub_root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, in_outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			obj = TDOMBind_FindNodeObj(self, in_window_pix, pix, pix == root_pix);
			if (obj) {
				TDOMObj_SetGCGray(in_class, obj, in_gs);
				return;
			}
		}
	}

	TPageOutlineTraverse_Initialize(&trav, sub_root_pix, SLIM_DOWN);
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, in_tree_pix, SLIM_DOWN))
			break;
		TPageOutlineTraverse_Next(&trav, in_outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			obj = TDOMBind_FindNodeObj(self, in_window_pix, pix, pix == root_pix);
			if (obj) {
				TDOMObj_SetGCGray(in_class, obj, in_gs);
				return;
			}
		}
	}
}

static void
DOMBind_GCMarkDepotScriptListener(TJSClass *in_class,
	TPageDepot *in_depot, slim_pix in_event_target_pix, jsFGlobalState *in_gs)
{
	slim_pix listener_pix;
	TPageEventTarget *event_target;
	TPageEventListener *listener;
	slim_int flag;

	event_target = TPageDepot_LocateItem(in_depot, in_event_target_pix);
	flag = event_target->fEventTargetFlag;
	TPageDepot_UnlocateItem(in_depot, in_event_target_pix);
	if (!(flag & SLIM_PAGEEVENT_TARGET_SCRIPT_APPENDED))
		return;
	listener_pix = TPageDepot_FirstChild(in_depot, in_event_target_pix);
	while (listener_pix) {
		listener = TPageDepot_LocateItem(in_depot, listener_pix);
		switch (listener->uObject.fEventListenerType) {
		case SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT:
		case SLIM_PAGEEVENT_LISTENER_TYPE_DOM:
			if (listener->uScript.fFunction) {
				TDOMObj_SetGCGray(in_class, (TDOMObj)listener->uScript.fFunction, in_gs);
			}
			break;
		}
		TPageDepot_UnlocateItem(in_depot, listener_pix);
		listener_pix = TPageDepot_NextItem(in_depot, listener_pix);
	}
}

static void
DOMBind_GCMarkNodeRelatedObject(TJSClass *in_class,
	TBrowserPane *in_pane, slim_pix in_tree_pix, jsFGlobalState *in_gs)
{
	TPageOutline *outline = TBrowserPane_PageOutline(in_pane);
	TPageEditor *editor = TBrowserPane_PageEditor(in_pane);
	TPageDepot *depot = TBrowserPane_PageDepot(in_pane);
	slim_pix element_pix, event_target_pix;
	TOutlineItem *outline_item;
	TEditorItem_Element *element;

	if ((in_tree_pix == slim_pix_nil) || (in_tree_pix == TPageOutline_Root(outline))) {
		/* Window or Document */
		element_pix = editor->fElementRoot;
	} else {
		outline_item = TPageOutline_LocateItem(outline, in_tree_pix);
		if (outline_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT)
			element_pix = outline_item->uElement.fEditorElement;
		else
			element_pix = slim_pix_nil;
		TPageOutline_UnlocateItem(outline, in_tree_pix);
	}
	if (element_pix == slim_pix_nil)
		return;
	element = TPageEditor_LocateItem(editor, element_pix);
	event_target_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(editor, element_pix);
	if (event_target_pix == slim_pix_nil)
		return;
	DOMBind_GCMarkDepotScriptListener(in_class, depot, event_target_pix, in_gs);
}

static void
DOMBind_ObjGCMark(TJSClass *in_class, TDOMObj in_obj, jsFGlobalState *in_gs)
{
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix entry_pix, list_pix, window_pix;
	TDOMBindEntry *entry, *list;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TBrowserPane *pane;
	iTDOMObj *iobj;
	TDOMBindWindow *window;
	slim_bool gc_all_node, valid;

	if (!TDOMObj_IsDOMObj(in_class, in_obj))
		return;
	iobj = TDOMObj_Locate(in_class, in_obj);
	iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &entry_pix, &window_pix);
	TDOMObj_Unlocate(in_class, in_obj);
#ifdef SLIM_CONFIG_LOOM
	if (entry_pix == slim_pix_nil)
		return;
#endif /* end SLIM_CONFIG_LOOM */
	bind_class = bind->fClass;
	window = DOMBind_LocateItem(bind_class, window_pix);
	gc_all_node = (window->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY);
	DOMBind_UnlocateItem(bind_class, window_pix);

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	switch(entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_NODE:
		TDOMObj_GetNetDoc(in_class, in_obj, &netdoc);
		outline = TNetDoc_PageOutline(netdoc);
		TDOMBind_GCMarkTree(bind, in_class, outline, entry->fNode.fWindowPix, entry->fNode.fTreePix, gc_all_node, in_gs);
		list_pix = entry->fNode.fAttrList;
		if (list_pix) {
			list = TDOMBind_LocateEntry(bind, list_pix);
			SLIM_ASSERT(list->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
			TDOMObj_SetGCGray(in_class, list->fSimpleList.fBase.fObj, in_gs);
			TDOMBind_UnlocateEntry(bind, list_pix);
		}
		/* mark listener function */
		pane = TNetDoc_BrowserPane(netdoc);
		if (pane) {
			DOMBind_GCMarkNodeRelatedObject(in_class, pane, entry->fNode.fTreePix, in_gs);
		}
		break;
	case SLIM_DOM_BIND_TYPE_STYLE:
		SLIM_ASSERT(entry->fStyle.fNodeObj != TDOMObj_Nil);
		TDOMObj_SetGCGray(in_class, entry->fStyle.fNodeObj, in_gs);
		break;
	case SLIM_DOM_BIND_TYPE_ATTR_NODE:
		if (!TDOMObj_IsNil(entry->fAttrNode.fNodeObj)) {
			TDOMObj_SetGCGray(in_class, entry->fAttrNode.fNodeObj, in_gs);
		}
		break;
	case SLIM_DOM_BIND_TYPE_WINDOW_OBJECT:
		window = DOMBind_LocateItem(bind_class, window_pix);
		pane = window->fPane;
		valid = !TDOMBindWindow_IsInvalid(window);
		DOMBind_UnlocateItem(bind_class, window_pix);
		if (valid && TBrowserPane_IsStarted(pane)) {
			/* mark listener added to root */
			DOMBind_GCMarkNodeRelatedObject(in_class, pane, slim_pix_nil, in_gs);
		}
		break;
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	case SLIM_DOM_BIND_TYPE_CRYPTO_OBJECT:
		break;
#endif	/* SLIM_CONFIG_USE_DOM_CRYPTO */
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	case SLIM_DOM_BIND_TYPE_EXTERNAL_OBJECT:
		break;
#endif	/* SLIM_CONFIG_USE_DOM_EXTERNAL */
	case SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT:
		TDOMObj_SetGCGray(in_class, entry->fSimpleObj.fParent, in_gs);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM_BIND_TYPE_HBBTV_OBJECT:
	case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_OBJECT:
	case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_LIST:
	case SLIM_DOM_BIND_TYPE_HBBTV_LIST:
	case SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT:
		TDOMObj_SetGCGray(in_class, entry->fHbbTvObj.fParent, in_gs);
		break;
#endif /* SLIM_CONFIG_USE_HBBTV */
	case SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT:
		TDOMObj_SetGCGray(in_class, entry->fComplexObj.fParent, in_gs);
		break;
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
		TDOMObj_SetGCGray(in_class, entry->fSimpleList.fParent, in_gs);
		TDOMBind_ListSetGCGray(bind, in_class, entry->fSimpleList.fFirstItem, entry->fSimpleList.fLastItem, in_gs);
		break;
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
		TDOMObj_SetGCGray(in_class, entry->fTagNameList.fParent, in_gs);
		TDOMBind_ListSetGCGray(bind, in_class, entry->fTagNameList.fFirstItem, entry->fTagNameList.fLastItem, in_gs);
		break;
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		TDOMObj_SetGCGray(in_class, entry->fComplexList.fParent, in_gs);
		TDOMBind_ListSetGCGray(bind, in_class, entry->fComplexList.fFirstItem, entry->fComplexList.fLastItem, in_gs);
		break;
	case SLIM_DOM_BIND_TYPE_INDEXED_OBJECT:
		TDOMObj_SetGCGray(in_class, entry->fIndexedObj.fParent, in_gs);
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT:
#ifdef SLIM_CONFIG_USE_WEBGL
		case SLIM_DOM_BIND_TYPE_TYPEDARRAYS_OBJECT:
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	case SLIM_DOM_BIND_TYPE_WEBGL_OBJECT:
#endif
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT:
		SLIM_ASSERT(entry->fNodeIteratorObj.fRoot != slim_nil);
		TDOMObj_SetGCGray(in_class, entry->fNodeIteratorObj.fRoot, in_gs);
		if (entry->fNodeIteratorObj.fFilter) {
			TDOMObj_SetGCGray(in_class, entry->fNodeIteratorObj.fFilter, in_gs);
		}
		break;
	case SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT:
		SLIM_ASSERT(entry->fTreeWalkerObj.fRoot != slim_nil);
		SLIM_ASSERT(entry->fTreeWalkerObj.fCurrentNode != slim_nil);
		TDOMObj_SetGCGray(in_class, entry->fTreeWalkerObj.fRoot, in_gs);
		TDOMObj_SetGCGray(in_class, entry->fTreeWalkerObj.fCurrentNode, in_gs);
		if (entry->fTreeWalkerObj.fFilter) {
			TDOMObj_SetGCGray(in_class, entry->fTreeWalkerObj.fFilter, in_gs);
		}
		break;
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	case SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT:
		/* through */
	case SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT:
		break;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		break;
	case SLIM_DOM_BIND_TYPE_METHOD:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);
}

static void
DOMBind_ObjClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_OBJECT;
	in_class->fNameProc = DOMBind_NameProc;
	in_class->fGCCount = DOMBind_ObjGCCount;
	in_class->fGCMark = DOMBind_ObjGCMark;
	in_class->fFinalize = DOMBind_ObjFinalize;
	in_class->fJSClass = in_engine_class;
}

static void
DOMBind_NobindingClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_OBJECT;
	in_class->fNameProc = DOMBind_NameProc;
	/* in_class->fFinalize is cleared */
	in_class->fJSClass = in_engine_class;
}

/* redirect object */

#define TRedirectObj__ValueVTable jsFCellObject__ValueVTable

#define TRedirectObj__Tidy JSObject__Tidy

#define TRedirectObj__CountChildCells jsFCellObject__CountChildCells

#define TRedirectObj__GetNthField jsFCellObject__GetNthField

static void
TRedirectObj_ThrowOperationInhibitedError(jsFState *in_js)
{
	TScriptEngine engine;
	TJSClass *classe;
	TDOMObj error_obj;

	engine = (TScriptEngine)jsbFThread_PeekUserData((jsbFThread*)in_js);
	classe = TJSThread_JSClass(engine);

	error_obj = JSUserErrorObject_New(engine, TJSThread_ContextObject(engine), JS_OBJ_GCLOCK);
	if (error_obj) {
		TJSObject_PutSS_SS(engine, error_obj, SLIM_T("name"), 4, SLIM_T("Error"), 5, JS_A_NORMAL);
		TJSObject_PutSS_SS(engine, error_obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
						   22, JS_A_NORMAL);
		jsFState_PushObject(in_js, iTDOMObj_CellObject(error_obj));
		jsFState_SetLastError(in_js, jsFState_E_EXCEPTION);
		TJSObject_GCUnlock(classe, error_obj);
	}
}

#define TRedirectObj_ThrowSOPViolationError TRedirectObj_ThrowOperationInhibitedError

static sii_bool
TRedirectObj_RedirectGet_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	slim_int err, iftype;
	slim_bool is_domobj, is_same_document, is_domattr, is_dommethod, violate_sop, is_deleted;
	TDOMObj redirect_obj;
	TDOMBindClass *bind_class;
	TDOMAttrInfo *attr_info;
	TDOMAttrProc attr_proc;
    TDOMMethodInfo *method_info;
    TDOMMethodProcInfo *method_proc_info;
	jsFPropertyRef propref;
	jsFPropertyRef_EError error;
	jsFProperty *prop;
    jsFCellGetterSetter *cgs;
	TJSObject obj;
	jsFValue v;

	engine = sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(self));
	engine_class = TScriptEngine_Class(engine);
	obj = (TJSObject)jsFValue_GetObject(*in_this);
	prop = jsFPropertyTable_PeekByIndex(((jsFCellObject*)obj)->fPropertyTable, 0); /* [loom] peek progressive redirect property */
	err = TScriptEngine_ResolveRedirect(engine, obj, &redirect_obj, &is_deleted);
	if (err == SLIM_E_OK) {
		TScriptEngine_QuickObjectCheck(engine, redirect_obj, &is_domobj, &is_same_document);
		if (!is_domobj) {
			TRedirectObj_ThrowOperationInhibitedError(self);
			return slim_false;
		}
		error = jsFCellObject_GetRefK(&redirect_obj->u.CellObject, self, jsFValue_ValueOfString(prop->fPropName), &propref);
		if (error == jsFPropertyRef_E_FOUND) {
			is_domattr = DOMUtil_PropDomAttr(&propref);
			is_dommethod = DOMUtil_PropDomMethod(self, &propref);
		} else {
			is_domattr = is_dommethod = slim_false;
		}
		if (!is_same_document && !is_domattr) {
			if (is_dommethod) {
				iftype = TDOMObj_GetInterface(engine_class, obj);
				bind_class = TScriptEngineClass_GetBindClass(engine_class);  /* We cannot use TDOMBind::fClass here since TDOMBind for `obj' may have been deleted. */
				method_info = DOMBind_FindMethodInfo(bind_class, iftype, prop->fPropName, &method_proc_info);
				SLIM_ASSERT(method_info);
				violate_sop = (!TScriptEngine_CheckSameOriginPolicy(engine, redirect_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD));
			} else {
				violate_sop = (!TScriptEngine_CheckSameOriginPolicy(engine, redirect_obj, slim_nil, SLIM_DOM_SOP_TYPE_GET));
			}
			if (violate_sop) {
				TRedirectObj_ThrowSOPViolationError(self);
				return sii_false;
			}
		}
		if (jsFPropertyRef_IsGetterSetter(&propref)) {
			cgs = jsFPropertyRef_GetGetterSetter(&propref);
			if (cgs->fGetter)
				return DOMUtil_DoCallGetterProgressive(self, &cgs->fGetter->b, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref)));
			return jsFState_DoReturn(self, jsFValue_ValueOfUndefined());
		}
		v = jsFPropertyRef_Get(&propref, self);
		if (jsFValue_Failed(v)) {
			return sii_false;
		} else {
			return jsFState_DoReturn(self, v);
		}
	} else if (err == SLIM_E_WOULDBLOCK) {
		jsFState_DoJumpRel(self, 0); /* [loom] try again */
		self->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	} else if (err == SLIM_E_GENERIC) {
		iftype = TDOMObj_GetInterface(engine_class, obj);
		if (iftype != SLIM_DOM0_IF_Window) {
			SLIM_ASSERT(slim_false);
			return sii_false;
		}
		/* window.closed */
		attr_info = DOMBind_FindAttrInfo(TScriptEngineClass_GetBindClass(engine_class), iftype, prop->fPropName, SLIM_DOM_ATTR_ALL, &attr_proc, slim_nil);
		if (attr_info && &attr_info->fBase == &SLIM_TOKEN_DOM0A_closed->fBase) {
			return jsFState_DoReturn(self, jsFValue_ValueOfBoolean(is_deleted)); /* Here we know whether the window is closed or not. Then we do not have to call `attr_proc'. */
		} else {
			return jsFState_DoReturn(self, jsFValue_ValueOfNull());
		}
	} else {
		return sii_false;
	}
}

static sii_bool
TRedirectObj_RedirectGet_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TRedirectObj_RedirectGetProcArray[] = {
    TRedirectObj_RedirectGet_00,
    TRedirectObj_RedirectGet_01,
};

static sii_bool
TRedirectObj_RedirectPut_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	slim_int err;
	slim_bool is_domobj, is_same_document, is_domattr;
	TDOMObj redirect_obj;
	jsFPropertyRef propref;
	jsFPropertyRef_EError error;
	jsFProperty *prop;
    jsFCellGetterSetter *cgs;
	jsFCellObject *o_err;
	TJSObject obj;
	jsFValue v;

	engine = sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(self));
	obj = (TJSObject)jsFValue_GetObject(*in_this);
	prop = jsFPropertyTable_PeekByIndex(((jsFCellObject*)obj)->fPropertyTable, 0); /* [loom] peek progressive redirect property */
	err = TScriptEngine_ResolveRedirect(sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(self)), obj, &redirect_obj, slim_nil);
	if (err == SLIM_E_OK) {
		TScriptEngine_QuickObjectCheck(engine, redirect_obj, &is_domobj, &is_same_document);
		if (!is_domobj) {
			TRedirectObj_ThrowOperationInhibitedError(self);
			return slim_false;
		}
		error = jsFCellObject_GetRefK(&redirect_obj->u.CellObject, self, jsFValue_ValueOfString(prop->fPropName), &propref);
		is_domattr = (error == jsFPropertyRef_E_FOUND) && DOMUtil_PropDomAttr(&propref);
		if (!is_same_document && !is_domattr) {
			if (!TScriptEngine_CheckSameOriginPolicy(engine, redirect_obj, slim_nil, SLIM_DOM_SOP_TYPE_PUT)) {
				TRedirectObj_ThrowSOPViolationError(self);
				return sii_false;
			}
		}
		v = jsFState_GetArgument(self, 0);
		if (jsFPropertyRef_IsGetterSetter(&propref)) {
			cgs = jsFPropertyRef_GetGetterSetter(&propref);
			if (cgs->fSetter) {
				return DOMUtil_DoCallSetterProgressive(self, &cgs->fSetter->b, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref)), v);
			} else {
				o_err = jsFState_NewCellTypeErrorObject(self, jsFState_ERROR_NO_MESSAGE, sii_nil);
				if (!o_err)
					return sii_false;
				jsFState_SwitchToStackModeForException(self);
				jsFState_PushObject(self, o_err);
				return sii_false;
			}
		}
		if(!jsFPropertyRef_Put(&propref, self, v))
			return sii_false;
		return jsFState_DoReturn(self, jsFValue_ValueOfVoid()); /* Ugh!: [loom] value of void is not a valid return value! */
	} else if (err == SLIM_E_WOULDBLOCK) {
		jsFState_DoJumpRel(self, 0); /* [loom] try again */
		self->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	} else {
		return jsFState_DoReturn(self, jsFValue_ValueOfVoid()); /* Ugh!: [loom] value of void is not a valid return value! */
	}
}

static sii_bool
TRedirectObj_RedirectPut_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TRedirectObj_RedirectPutProcArray[] = {
    TRedirectObj_RedirectPut_00,
    TRedirectObj_RedirectPut_01,
};

static jsFValue
jsFOwnPropertyRef__RedirectGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    /* [loom] never used? (may be used through InvokeGet) */
	SII_ASSERT(sii_false);
    return jsFValue_ValueOfError();
}

static sii_bool
jsFOwnPropertyRef__RedirectPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    /* [loom] never used? (may be used through InvokeGet) */
	SII_ASSERT(sii_false);
	return sii_false;
}

#define jsFOwnPropertyRef__RedirectAdd jsFOwnPropertyRef__ObjectAdd

static sii_bool
jsFOwnPropertyRef__RedirectDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	TScriptEngine engine;
	TDOMObj redirect_obj;
	slim_int err;
	slim_bool is_domobj, is_same_document;
	jsFPropertyRef propref;

	SLIM_ASSERT(in_query_target);
	engine = sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(in_js));
	err = TScriptEngine_ResolveRedirect(engine, sii_down_cast(TDOMObj, in_query_target), &redirect_obj, slim_nil);
	if (err == SLIM_E_OK) {
		TScriptEngine_QuickObjectCheck(engine, redirect_obj, &is_domobj, &is_same_document);
		if (!is_domobj) {
			TRedirectObj_ThrowOperationInhibitedError(in_js);
			return slim_false;
		}
		if (!is_same_document) {
			if (!TScriptEngine_CheckSameOriginPolicy(engine, redirect_obj, slim_nil, SLIM_DOM_SOP_TYPE_PUT)) {
				TRedirectObj_ThrowSOPViolationError(in_js);
				return sii_false;
			}
		}
		jsFCellObject_GetRefK(iTDOMObj_CellObject(redirect_obj), in_js, jsFValue_ValueOfString(self->uKey.String), &propref);
		return jsFPropertyRef_Delete(&propref, in_js);
	}
	return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TRedirectObj_gPropRefVTable_Found = {
    jsFOwnPropertyRef__RedirectGet,
    jsFOwnPropertyRef__RedirectPut,
    jsFOwnPropertyRef__RedirectDelete,
};

jsFPropertyRef_EError
TRedirectObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFCellString *propname;

	/* [loom] convert to FixedString */
    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }

	out_ownpropref->fPropertyOwner = self;
	out_ownpropref->uKey.String = propname;
	out_ownpropref->fPropertyFlag = jsFProperty_FLAG_GETTERSETTER;
	out_ownpropref->v = &TRedirectObj_gPropRefVTable_Found;
	out_ownpropref->uHolder.Property = jsFPropertyTable_PeekByIndex(self->fPropertyTable, 0); /* [loom] peek progressive redirect property */
	out_ownpropref->uHolder.Property->fPropName = propname;
	out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
	return jsFPropertyRef_E_FOUND;
}

#define TRedirectObj__GetOwnRefK TRedirectObj__GetOwnRef

#define TRedirectObj__DefaultValue jsFCellObject__DefaultValue

#define TRedirectObj__Construct jsFCellObject__Construct

#define TRedirectObj__Call jsFCellObject__Call

#define TRedirectObj__ExecProgress jsFCellObject__ExecProgress

#define TRedirectObj__InitialPrototype jsFCellObject__InitialPrototype

static sii_bool
TRedirectObj__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	TDOMObj obj, redirect_obj;
	jsFCellObject *global_obj;
	TScriptEngine engine;
	slim_int err;
	jsFCellObjectPropEnum *propenum;
	jsFCellString *s;

	obj = sii_reint_cast(TDOMObj, self);
	engine = sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(in_js));
	err = TScriptEngine_ResolveRedirect(engine, obj, &redirect_obj, slim_nil); /* Ugh!: err may be SLIM_E_NOMEM or SLIM_E_WOULDBLOCK */
	if (err == SLIM_E_OK) {
		global_obj = iTDOMObj_CellObject(redirect_obj);
		SLIM_ASSERT(jsFCellObject_BelongsToGlobalClass(global_obj));

		propenum = jsFState_NewCellObjectPropEnum(in_js, global_obj, slim_false);
		if (!(propenum && jsFCellObjectPropEnum_IterHead(propenum, in_js))) {
			return sii_false;
		}
		while (jsFCellObjectPropEnum_IterValid(propenum)) {
			s = jsFCellObjectPropEnum_IterPeek(propenum);
			if (!jsFStringSet_Append(inout_property_nameset, in_js, s)) {
				return sii_false;
			}
			jsFCellObjectPropEnum_IterNext(propenum, in_js);
		}
	}

	/* Enumerate normal properties */
	jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
	return jsFCellObject__EnumeratePropertyName(self, in_js, inout_property_nameset, slim_false);
}

#define TRedirectObj__HasInstance jsFCellObject__HasInstance

static sii_opaque
TRedirectObj__GetEqValue(jsFCellObject *self, jsFState *in_js)
{
	TDOMObj obj, redirect_obj;
	jsFCellObject *global_obj;
	TScriptEngine engine;
	slim_int err;

	obj = sii_reint_cast(TDOMObj, self);
	engine = sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(in_js));
	err = TScriptEngine_ResolveRedirect(engine, obj, &redirect_obj, slim_nil); /* Ugh!: err may be SLIM_E_NOMEM or SLIM_E_WOULDBLOCK */
	if (err == SLIM_E_OK) {
		global_obj = iTDOMObj_CellObject(redirect_obj);
		SLIM_ASSERT(jsFCellObject_BelongsToGlobalClass(global_obj));
		return sii_reint_cast(sii_opaque, global_obj);
	}
	/* For closed window */
	/* Give up, compare equal to TRedirectObj itself instead of global_obj. */
	SLIM_ASSERT(err != SLIM_E_NOMEM);
	return sii_reint_cast(sii_opaque, self);
}

SII_ROM jsFObjectClass TRedirectObj_gClass = {
    &jsFCellVariable_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TRedirectObj_gVTable = {
    { TRedirectObj__ValueVTable, TRedirectObj__Tidy, TRedirectObj__CountChildCells, TRedirectObj__GetNthField, sii_nil, },
    TRedirectObj__GetOwnRef,
    TRedirectObj__GetOwnRefK,
    TRedirectObj__DefaultValue,
    TRedirectObj__Construct,
    TRedirectObj__Call,
    TRedirectObj__ExecProgress,
    TRedirectObj__InitialPrototype,
    TRedirectObj__EnumeratePropertyName,
    TRedirectObj__HasInstance,
    TRedirectObj__GetEqValue,
    &TRedirectObj_gClass,
};

static sii_bool
TRedirectObj_Initialize(TDOMObj self, jsFState *in_js, TDOMBind *in_bind, sii_int in_iftype)
{
	iTDOMObj *iobj;
	TJSClass *classe;
	jsFCellGetterSetter *cgs;

	classe = TJSThread_JSClass(sii_reint_cast(TJSThread, jsbFThread_PeekUserData(in_js)));
    if (!jsFCellObject_Initialize(&self->u.CellObject, in_js))
        return sii_false;
    self->u.CellObject.fPrototype = sii_nil;

	/* [loom] Add progressive redirect property.                          */
	/* Its property name is just a tempolary value and never used.	*/
	cgs = jsFState_NewCellGetterSetter(in_js);
	if (!cgs)
		return sii_false;
	cgs->fGetter = sii_down_cast(jsFCellFunction *, jsFState_NewCellFunctionProgressive(in_js, TRedirectObj_RedirectGetProcArray, sii_nil, SII_VCID_JSID_empty_string, 0)); 
	if (!cgs->fGetter)
		return sii_false;
	cgs->fSetter =  sii_down_cast(jsFCellFunction *, jsFState_NewCellFunctionProgressive(in_js, TRedirectObj_RedirectPutProcArray, sii_nil, SII_VCID_JSID_empty_string, 0));
	if (!cgs->fSetter)
		return sii_false;
	if(!jsFCellObject_AddProperty(&self->u.CellObject, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_prototype), jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_GETTERSETTER, jsFValue_ValueOfGetterSetter(cgs)))
		return sii_false;

	iobj = TDOMObj_Locate(classe, self);
	iTDOMObj_SetClass(iobj, &in_bind->fClass->fDOMRedirectClass);
	iTDOMObj_SetInterface(iobj, in_iftype);
	iTDOMObj_SetBind(iobj, in_bind);
	TDOMObj_Unlocate(classe, self);
    return sii_true;
}

TDOMObj
TScriptEngine_NewRedirectObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype)
{
	TDOMObj o;
	TScriptEngineClass *cls;

    o = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->u.CellObject.b, &TRedirectObj_gVTable.b);
    if (!TRedirectObj_Initialize(o, sii_reint_cast(jsbFThread *, self->fThread), in_bind, in_iftype)) {
		cls = TScriptEngine_Class(self);
		TDOMObj_GCUnlock(cls, o);
        return sii_nil;
	}
	return o;
}

static slim_char*
DOMBind_RedirectNameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	return SLIM_T("window");
}	

static void
DOMBind_RedirectFinalize(TJSClass *in_class, TDOMObj in_obj)
{
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix entry_pix, window_pix;
	TDOMBindEntry *entry;
	iTDOMObj *iobj;

	iobj = TDOMObj_Locate(in_class, in_obj);
	iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &entry_pix, &window_pix);
	TDOMObj_Unlocate(in_class, in_obj);

	if (entry_pix) {
		entry = TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_DOM_NOTIFY(bind, SLIM_DOM_NOTIFY_REMOVE_BIND, entry_pix, 0);
		/* remove bind */
		TDOMBindEntry_Tidy(entry, bind);
		TDOMBind_UnlocateEntry(bind, entry_pix);
		TDOMBind_RemoveHash(bind, entry_pix);
		TDOMBind_RemoveEntry(bind, entry_pix);
	}
	bind_class = TScriptEngineClass_GetBindClass(in_class);
	DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
}

static void
DOMBind_RedirectClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_REDIRECT;
	in_class->fNameProc = DOMBind_RedirectNameProc;
	in_class->fFinalize = DOMBind_RedirectFinalize;
	in_class->fJSClass = in_engine_class;
}

static void
TDOMObj_ResetBindAndBindPix(TJSClass *in_class, TDOMObj in_obj)
{
	iTDOMObj *iobj;

	iobj = TDOMObj_Locate(in_class, in_obj);
	iTDOMObj_SetBind(iobj, slim_nil);
	iTDOMObj_SetBindPix(iobj, slim_pix_nil);
	TDOMObj_Unlocate(in_class, in_obj);
}

static void
DOMBind_RedirectMethodClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fJSClass = in_engine_class;
}

/* DOMObj class */

static slim_bool
TDOMObj_IsClassObj(TScriptEngineClass *in_engine_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_bool valid;

	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_engine_class, self);
	valid = iTDOMObj_IsClassObj(iobj);
	TDOMObj_Unlocate(in_engine_class, self);
	return valid;
}

static slim_char *
DOMBind_ClassNameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	return SLIM_T("class");
}

slim_int
DOMBind_ClassGetConst(TScriptEngine self, jsFCellObject *in_query_target, jsbFString *in_key_string, slim_int *out_const)
{
	TDOMConstInfo *const_info;
	slim_int result = SLIM_E_NOTFOUND;
	TScriptEngineClass *engine_class;
	TDOMObj o;
	
	o = sii_reint_cast(TDOMObj, in_query_target);
	engine_class = TScriptEngine_Class(self);

	/* find DOM class constant */
	const_info = (TDOMConstInfo*)DOMConstInfo_CaseFindSS(jsbFString_GetBuffer(in_key_string), jsbFString_Length(in_key_string));
	if (const_info) {
		if (const_info->fType == TDOMObj_GetInterface(engine_class, o)) {
			*out_const = const_info->fValue;
			result = SLIM_E_OK;
		}
	}
if (result==SLIM_E_NOTFOUND)
	{
#ifndef STB_PATCHES_ST20
		const_info = DOM822ConstInfo_CaseFindSS(jsbFString_GetBuffer(in_key_string), jsbFString_Length(in_key_string));
#else
		const_info = (TDOMConstInfo *) DOM822ConstInfo_CaseFindSS(jsbFString_GetBuffer(in_key_string), jsbFString_Length(in_key_string));
#endif
		if (const_info) {
			if (const_info->fType == TDOMObj_GetInterface(engine_class, o)) {
				*out_const = const_info->fValue;
				result = SLIM_E_OK;
			}
			else if ((const_info->fType == SLIM_DOM1_IF_AVControl) &&
				(SLIM_DOM1_IF_VideoBroadcast == TDOMObj_GetInterface(engine_class, o)))
			{
				*out_const = const_info->fValue;
				result = SLIM_E_OK;
			}
		}
	}
#ifdef SLIM_CONFIG_USE_WEBGL
if (result==SLIM_E_NOTFOUND)
{
#ifndef STB_PATCHES_ST20
	const_info = DOM712ConstInfo_CaseFindSS(jsbFString_GetBuffer(in_key_string), jsbFString_Length(in_key_string));
#else
	const_info = (TDOMConstInfo *) DOM712ConstInfo_CaseFindSS(jsbFString_GetBuffer(in_key_string), jsbFString_Length(in_key_string));
#endif
	if (const_info) {
		if (const_info->fType == TDOMObj_GetInterface(engine_class, o)) {
			*out_const = const_info->fValue;
			result = SLIM_E_OK;
		}
	}
	}
#endif
	return result;
}

static void
DOMBind_ClassClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_CLASS;
	in_class->fNameProc = DOMBind_ClassNameProc;
	/* in_class->fFinalize is cleared */
	in_class->fJSClass = in_engine_class;
}

/* prototype object */

static slim_bool
TDOMObj_IsValidProtoObj(TScriptEngineClass *in_engine_class, TDOMObj self)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBindWindow *window;
	slim_bool valid;

	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_engine_class, self);
	valid = iTDOMObj_IsProtoObj(iobj);
	if (valid) {
		bind_class = TScriptEngineClass_GetBindClass(in_engine_class);
		window_pix = iTDOMObj_GetWindowPix(iobj);
		window = DOMBind_LocateItem(bind_class, window_pix);
		valid = !(TDOMBindWindow_IsInvalid(window));
		DOMBind_UnlocateItem(bind_class, window_pix);
	}
	TDOMObj_Unlocate(in_engine_class, self);
	return valid;
}

static slim_char *
DOMBind_ProtoNameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	return SLIM_T("prototype");
}

static void
DOMBind_ProtoClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_PROTO;
	in_class->fNameProc = DOMBind_ProtoNameProc;
	/* in_class->fFinalize is cleared */
	in_class->fJSClass = in_engine_class;
}

static void
DOMBind_DormantFinalize(TScriptEngineClass *in_class, TDOMObj in_obj)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMObjClass *obj_class;

	obj_class = TDOMObj_Class(in_class, in_obj);

	iobj = TDOMObj_Locate(in_class, in_obj);
	window_pix = iTDOMObj_GetWindowPix(iobj);
if (obj_class->fID != SLIM_OBJCLASS_DOM_PROTO)
	{
#ifdef SLIM_CONFIG_USE_HBBTV
#ifndef STB_PATCHES_ST20
		if (DOMExtUtil_IsObjectHbbtvPlugin(in_class->fScriptEngine, in_obj))
#else
		if (DOMExtUtil_IsObjectHbbtvPlugin((TScriptEngine) in_class->fScriptEngine, in_obj))
#endif
		{
/*			TJSObjectClass* objclass;
			bind_class = TScriptEngineClass_GetBindClass(in_class);
			objclass = TDOMObj_Class(in_class,in_obj);
			if (objclass != &bind_class->fDOMProtoClass)
				DOMBind_Ext_CallDestructor(in_class, in_obj);*/
		}
#endif
	}
	TDOMObj_Unlocate(in_class, in_obj);

	if (window_pix != slim_pix_nil) {
		bind_class = TScriptEngineClass_GetBindClass(in_class);
		DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
	}
}

static void
DOMBind_DormantClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memcpy(in_class, &in_engine_class->fJSDormantObjectClass, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_DORMANT;
	/* in_class->fFinalize is cleared */
	in_class->fFinalize = DOMBind_DormantFinalize;
	in_class->fJSClass = in_engine_class;
}

static void
TDOMObj_SetDOMDormantClass(TScriptEngineClass *in_class, TDOMObj in_obj, slim_bool in_iswindowobj)
{
	TDOMBindClass *bind_class;
	iTDOMObj *iobj;

	bind_class = TScriptEngineClass_GetBindClass(in_class);
	{
		TDOMObjClass *obj_class;

		if (!in_iswindowobj)
		{
			obj_class = TDOMObj_Class(in_class, in_obj);
			if (obj_class)
			{
				if (obj_class->fID != SLIM_OBJCLASS_DOM_PROTO)
				{
#ifdef SLIM_CONFIG_USE_HBBTV
#ifndef STB_PATCHES_ST20
					if (DOMExtUtil_IsObjectHbbtvObject(in_class->fScriptEngine, in_obj)) /* should for all hbbtv object ,not only plugin obj */
#else
						if (DOMExtUtil_IsObjectHbbtvObject((TScriptEngine) in_class->fScriptEngine, in_obj))
#endif
					{
						DOMBind_Ext_CallDestructor(in_class, in_obj);
					}
#endif /* SLIM_CONFIG_USE_HBBTV */

				}
			}

		}
		

	}
	iobj = TDOMObj_Locate(in_class, in_obj);
		
	iTDOMObj_SetPrototype(iobj, slim_nil);
	iTDOMObj_SetClass(iobj, &bind_class->fDOMDormantClass);
	if (jsFCellObject_BelongsToJSObjectClass(iTJSObject_CellObject(iobj))) {
	    jsFCell_SetVTable(&iTJSObject_CellObject(iobj)->b, &JSDormantObject_gVTable.b);
	}
	iTDOMObj_SetBind(iobj, slim_nil);
	iTDOMObj_SetBindPix(iobj, slim_pix_nil);
	/* no touch WindowPix and Interface */
	TDOMObj_Unlocate(in_class, in_obj);
}

void DOM0_Method_DOMConstructor(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);

#ifdef SLIM_CONFIG_USE_WEBGL
void DOMUtil_Method_NewArrayBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewArrayBufferView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewInt8Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewUint8Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewInt16Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewUint16Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewInt32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewUint32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewFloat32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewFloat64Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void DOMUtil_Method_NewDataView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

SII_ROM jsbFNativeFunctionProc nivFArrayBuffer__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFArrayBufferView__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFInt8Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFUint8Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFInt16Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFUint16Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFInt32Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFUint32Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFFloat32Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
	jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFFloat64Array__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc nivFDataView__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_JustPushProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		jsbFBindObject_CCodeProcCommon_Call,
};
#endif /*SLIM_CONFIG_USE_TYPEDARRAYS*/

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__DOMConstructor__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_Call
};

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__NewImage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_Call
};

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__NewOption__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call
};

void
DOMBind_Constructor_Initialize(TDOMBindClass *in_class)
{
	in_class->fDOMParserProcInfo.fFuncName = SLIM_TKNAM_DOM0A_DOMParser;
	in_class->fDOMParserProcInfo.fCCodeProc = DOM0_Method_DOMConstructor;
	in_class->fDOMParserProcInfo.fArgc = 0;
	in_class->fDOMParserProcInfo.fPreCheckProc = slim_nil;
	in_class->fDOMParserProcInfo.fCallProcArray = nivFHostWindow__method__DOMConstructor__ProcArray; /* [loom] */
	in_class->fDOMParserProcInfo.fConstructProcArray = nivFHostWindow__method__DOMConstructor__ProcArray; /* [loom] */
	in_class->fXMLSerializerProcInfo.fFuncName = SLIM_TKNAM_DOM0A_XMLSerializer;
	in_class->fXMLSerializerProcInfo.fCCodeProc = DOM0_Method_DOMConstructor;
	in_class->fXMLSerializerProcInfo.fArgc = 0;
	in_class->fXMLSerializerProcInfo.fPreCheckProc = slim_nil;
	in_class->fXMLSerializerProcInfo.fCallProcArray = nivFHostWindow__method__DOMConstructor__ProcArray; /* [loom] */
	in_class->fXMLSerializerProcInfo.fConstructProcArray = nivFHostWindow__method__DOMConstructor__ProcArray; /* [loom] */



#ifdef SLIM_CONFIG_USE_WEBGL
	in_class->fArrayBufferProcInfo.fFuncName = SLIM_TKNAM_DOM0A_ArrayBuffer;
	in_class->fArrayBufferProcInfo.fCCodeProc = DOMUtil_Method_NewArrayBuffer;
	in_class->fArrayBufferProcInfo.fArgc = 1;
	in_class->fArrayBufferProcInfo.fPreCheckProc = slim_nil;
	in_class->fArrayBufferProcInfo.fConstructProcArray = nivFArrayBuffer__construct__ProcArray;
	in_class->fArrayBufferProcInfo.fCallProcArray = nivFArrayBuffer__construct__ProcArray;
	

	in_class->fArrayBufferViewProcInfo.fFuncName = SLIM_TKNAM_DOM0A_ArrayBufferView;
	in_class->fArrayBufferViewProcInfo.fCCodeProc = DOMUtil_Method_NewArrayBufferView;
	in_class->fArrayBufferViewProcInfo.fArgc = 0;
	in_class->fArrayBufferViewProcInfo.fPreCheckProc = slim_nil;
	in_class->fArrayBufferViewProcInfo.fConstructProcArray = nivFArrayBufferView__construct__ProcArray;
	in_class->fArrayBufferViewProcInfo.fCallProcArray = nivFArrayBufferView__construct__ProcArray;
	

	in_class->fInt8ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Int8Array;
	in_class->fInt8ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewInt8Array;
	in_class->fInt8ArrayProcInfo.fArgc = 0;
	in_class->fInt8ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fInt8ArrayProcInfo.fConstructProcArray = nivFInt8Array__construct__ProcArray;
	in_class->fInt8ArrayProcInfo.fCallProcArray = nivFInt8Array__construct__ProcArray;
	

	in_class->fUint8ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Uint8Array;
	in_class->fUint8ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewUint8Array;
	in_class->fUint8ArrayProcInfo.fArgc = 0;
	in_class->fUint8ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fUint8ArrayProcInfo.fConstructProcArray = nivFUint8Array__construct__ProcArray;
	in_class->fUint8ArrayProcInfo.fCallProcArray = nivFUint8Array__construct__ProcArray;
	

	in_class->fInt16ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Int16Array;
	in_class->fInt16ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewInt16Array;
	in_class->fInt16ArrayProcInfo.fArgc = 0;
	in_class->fInt16ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fInt16ArrayProcInfo.fConstructProcArray = nivFInt16Array__construct__ProcArray;
	in_class->fInt16ArrayProcInfo.fCallProcArray = nivFInt16Array__construct__ProcArray;
	

	in_class->fUint16ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Uint16Array;
	in_class->fUint16ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewUint16Array;
	in_class->fUint16ArrayProcInfo.fArgc = 0;
	in_class->fUint16ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fUint16ArrayProcInfo.fConstructProcArray = nivFUint16Array__construct__ProcArray;
	in_class->fUint16ArrayProcInfo.fCallProcArray = nivFUint16Array__construct__ProcArray;
	

	in_class->fInt32ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Int32Array;
	in_class->fInt32ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewInt32Array;
	in_class->fInt32ArrayProcInfo.fArgc = 0;
	in_class->fInt32ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fInt32ArrayProcInfo.fConstructProcArray = nivFInt32Array__construct__ProcArray;
	in_class->fInt32ArrayProcInfo.fCallProcArray = nivFInt32Array__construct__ProcArray;
	

	in_class->fUint32ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Uint32Array;
	in_class->fUint32ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewUint32Array;
	in_class->fUint32ArrayProcInfo.fArgc = 0;
	in_class->fUint32ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fUint32ArrayProcInfo.fConstructProcArray = nivFUint32Array__construct__ProcArray;
	in_class->fUint32ArrayProcInfo.fCallProcArray = nivFUint32Array__construct__ProcArray;
	

	in_class->fFloat32ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Float32Array;
	in_class->fFloat32ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewFloat32Array;
	in_class->fFloat32ArrayProcInfo.fArgc = 1;
	in_class->fFloat32ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fFloat32ArrayProcInfo.fConstructProcArray = nivFFloat32Array__construct__ProcArray;
	in_class->fFloat32ArrayProcInfo.fCallProcArray = nivFFloat32Array__construct__ProcArray;
	
	in_class->fFloat32ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_WebGLFloatArray;
	in_class->fFloat32ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewFloat32Array;
	in_class->fFloat32ArrayProcInfo.fArgc = 1;
	in_class->fFloat32ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fFloat32ArrayProcInfo.fConstructProcArray = nivFFloat32Array__construct__ProcArray;
	in_class->fFloat32ArrayProcInfo.fCallProcArray = nivFFloat32Array__construct__ProcArray;
	
	in_class->fFloat64ArrayProcInfo.fFuncName = SLIM_TKNAM_DOM0A_Float64Array;
	in_class->fFloat64ArrayProcInfo.fCCodeProc = DOMUtil_Method_NewFloat64Array;
	in_class->fFloat64ArrayProcInfo.fArgc = 0;
	in_class->fFloat64ArrayProcInfo.fPreCheckProc = slim_nil;
	in_class->fFloat64ArrayProcInfo.fConstructProcArray = nivFFloat64Array__construct__ProcArray;
	in_class->fFloat64ArrayProcInfo.fCallProcArray = nivFFloat64Array__construct__ProcArray;
	

	in_class->fDataViewProcInfo.fFuncName = SLIM_TKNAM_DOM0A_DataView;
	in_class->fDataViewProcInfo.fCCodeProc = DOMUtil_Method_NewDataView;
	in_class->fDataViewProcInfo.fArgc = 1;
	in_class->fDataViewProcInfo.fPreCheckProc = slim_nil;
	in_class->fDataViewProcInfo.fConstructProcArray = nivFDataView__construct__ProcArray;
	in_class->fDataViewProcInfo.fCallProcArray = nivFDataView__construct__ProcArray;
#endif  /*SLIM_CONFIG_USE_TYPEDARRAYS*/


	in_class->fNewImageProcInfo.fFuncName =  LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_Image);
	in_class->fNewImageProcInfo.fCCodeProc = DOMUtil_Method_NewImage;
	in_class->fNewImageProcInfo.fArgc = 0;
	in_class->fNewImageProcInfo.fPreCheckProc = slim_nil;
	in_class->fNewImageProcInfo.fCallProcArray = nivFHostWindow__method__NewImage__ProcArray; /* [loom] */
	in_class->fNewImageProcInfo.fConstructProcArray = nivFHostWindow__method__NewImage__ProcArray; /* [loom] */
	in_class->fNewOptionProcInfo.fFuncName =  LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_Option);
	in_class->fNewOptionProcInfo.fCCodeProc = DOMUtil_Method_NewOption;
	in_class->fNewOptionProcInfo.fArgc = 0;
	in_class->fNewOptionProcInfo.fPreCheckProc = slim_nil;
	in_class->fNewOptionProcInfo.fCallProcArray = nivFHostWindow__method__NewOption__ProcArray; /* [loom] */
	in_class->fNewOptionProcInfo.fConstructProcArray = nivFHostWindow__method__NewOption__ProcArray; /* [loom] */
#ifdef SLIM_CONFIG_DOM_DEBUG
	in_class->fDebugPrintProcInfo.fFuncName =  LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_debugPrint);
	in_class->fDebugPrintProcInfo.fCCodeProc = TDOMBind_DebugPrint;
	in_class->fDebugPrintProcInfo.fArgc = 1;
	in_class->fDebugPrintProcInfo.fPreCheckProc = slim_nil;
	in_class->fDebugPrintProcInfo.fCallProcArray = slim_nil; /* [loom] ugh!; todo */
	in_class->fDebugPrintProcInfo.fConstructProcArray = slim_nil; /* [loom] ugh!; todo */
#endif
}

/* DOM binding class */

slim_bool
DOMBind_Initialize(TDOMBindClass *in_class, TBrowser *in_browser,
				   TDOMModules *in_modules, TNSPlugin *in_plugin, TDOMSpecialProc in_proc, TScriptEngineClass *in_engine_class)
{
	slim_bool tree_ok = slim_false;
	slim_bool speclist_ok = slim_false;
	TString codename = slim_nil;
	TString name = slim_nil;
	TString version = slim_nil;
	TString minorver = slim_nil;
	TString oscpu = slim_nil;
	TString cpucls = slim_nil;
	TString plat = slim_nil;
	TString lang = slim_nil;
	TString brwlng = slim_nil;
	TString syslng = slim_nil;
	TString usrlng = slim_nil;
	TString vendor = slim_nil;
	TString vdrsub = slim_nil;
	TString product = slim_nil;
	TString prosub = slim_nil;
	slim_pix pix;

	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_DOM);
	tree_ok = DOMBind_TreeInitialize(in_class);
	if (!tree_ok)
		goto alloc_error;
	pix = DOMBind_NewItem(in_class, 1);
	if (pix == slim_pix_nil)
		goto alloc_error;
	in_class->fWindowList = pix;
	speclist_ok = TSpecList_Initialize(&in_class->fTimerList, sizeof(TDOMBindTimerEntry));
	if (!speclist_ok)
		goto alloc_error;
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_APPCODENAME
	codename = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_APPCODENAME);
	if (codename == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_APPNAME
	name = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_APPNAME);
	if (name == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_APPVERSION
	version = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_APPVERSION);
	if (version == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_APPMINORVERSION
	minorver = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_APPMINORVERSION);
	if (minorver == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_OSCPU
	oscpu = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_OSCPU);
	if (oscpu == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_CPUCLASS
	cpucls = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_CPUCLASS);
	if (cpucls == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_PLATFORM
	plat = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_PLATFORM);
	if (plat == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_LANGUAGE
	lang = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_LANGUAGE);
	if (lang == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_BROWSERLANGUAGE
	brwlng = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_BROWSERLANGUAGE);
	if (brwlng == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_SYSTEMLANGUAGE
	syslng = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_SYSTEMLANGUAGE);
	if (syslng == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_USERLANGUAGE
	usrlng = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_USERLANGUAGE);
	if (usrlng == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_VENDOR
	vendor = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_VENDOR);
	if (vendor == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_VENDORSUB
	vdrsub = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_VENDORSUB);
	if (vdrsub == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_PRODUCT
	product = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_PRODUCT);
	if (product == slim_nil)
		goto alloc_error;
#endif
#ifdef SLIM_CONFIG_DOM0_NAVIGATOR_PRODUCTSUB
	prosub = String_NewCS(SLIM_CONFIG_DOM0_NAVIGATOR_PRODUCTSUB);
	if (prosub == slim_nil)
		goto alloc_error;
#endif
	SLIM_FROM_POP();

	in_class->fBrowser = in_browser;
	in_class->fFlag = SLIM_FLAG_NONE;
	slim_memcpy(&in_class->fModules, in_modules, sizeof(TDOMModules));
	in_class->fPlugin = in_plugin;

	DOMBind_ObjClass_Init(&in_class->fDOMObjClass, in_engine_class);
	DOMBind_NobindingClass_Init(&in_class->fDOMNobindingClass, in_engine_class);
	DOMBind_RedirectClass_Init(&in_class->fDOMRedirectClass, in_engine_class);
	DOMBind_RedirectMethodClass_Init(&in_class->fDOMRedirectMethodClass, in_engine_class);
	DOMBind_ClassClass_Init(&in_class->fDOMClassClass, in_engine_class);
	DOMBind_ProtoClass_Init(&in_class->fDOMProtoClass, in_engine_class);
	DOMBind_Constructor_Initialize(in_class);
	DOMBind_DormantClass_Init(&in_class->fDOMDormantClass, in_engine_class);
	DOMBind_EventObjClass_Init(&in_class->fDOMEventObjClass, in_engine_class);
	DOMBind_EventObjMethodList_Init(in_class->fDOMEventObj_MethodList);
	DOMBind_MouseEventObjMethodList_Init(in_class->fDOMMouseEventObj_MethodList);
	DOMBind_KeyEventObjMethodList_Init(in_class->fDOMKeyEventObj_MethodList);
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	DOMBind_StorageEventObjMethodList_Init(in_class->fDOMStorageEventObj_MethodList);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
#ifdef SLIM_CONFIG_USE_XDM
	DOMBind_MessageEventObjMethodList_Init(in_class->fDOMMessageEventObj_MethodList);
#endif /* SLIM_CONFIG_USE_XDM */
	DOMBind_XMLHttpRequest_Initialize(in_class, in_engine_class);
#ifdef SLIM_CONFIG_USE_NSPLUGIN
	DOMBind_NDC_Initialize(in_class, in_engine_class);
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
	DOMBind_Ext_Initialize(in_class);
#endif

	in_class->fLastTick = 0;
	in_class->fLastID = 0;
	in_class->fUserAgent = slim_nil;	/* Ugh!: default user agent */
	in_class->fAppCodeName = codename;
	in_class->fAppName = name;
	in_class->fAppVersion = version;
	in_class->fAppMinorVersion = minorver;
	in_class->fOSCPU = oscpu;
	in_class->fCPUClass = cpucls;
	in_class->fPlatform = plat;
	in_class->fLanguage = lang;
	in_class->fBrowserLanguage = brwlng;
	in_class->fSystemLanguage = syslng;
	in_class->fUserLanguage = usrlng;
	in_class->fVendor = vendor;
	in_class->fVendorSub = vdrsub;
	in_class->fProduct = product;
	in_class->fProductSub = prosub;
	in_class->fSpecialProc = in_proc;

	in_class->fInitFinNotifyProc = slim_nil;
	in_class->fInitFinNotifyAux = slim_nil;
	in_class->fObjNameProc = slim_nil;
	in_class->fObjTypeofProc = slim_nil;
	in_class->fCheckPolicyProc = slim_nil;
	in_class->fCheckPolicyUSProc = slim_nil;
	in_class->fCheckXHRPolicyProc = slim_nil;
	in_class->fCheckOnLineProc = slim_nil;
	in_class->fReadCookieProc = slim_nil;
	in_class->fReadReferrerProc = slim_nil;

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	TDOMBindCryptoInterface_Initialize(&in_class->fCryptoIF);
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	TDOMBindExternalInterface_Initialize(&in_class->fExternalIF);
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */

#ifdef SLIM_CONFIG_DOM_DEBUG
	in_class->fPrintfProc = slim_nil;
	in_class->fNotifyProc = slim_nil;
#endif

	return slim_true;

 alloc_error:
	if (tree_ok)
		DOMBind_TreeFinalize(in_class);
	if (speclist_ok)
		TSpecList_Finalize(&in_class->fTimerList);
	if (codename != slim_nil)
		TString_Delete(codename);
	if (name != slim_nil)
		TString_Delete(name);
	if (version != slim_nil)
		TString_Delete(version);
	if (minorver != slim_nil)
		TString_Delete(minorver);
	if (oscpu != slim_nil)
		TString_Delete(oscpu);
	if (cpucls != slim_nil)
		TString_Delete(cpucls);
	if (plat != slim_nil)
		TString_Delete(plat);
	if (lang != slim_nil)
		TString_Delete(lang);
	if (brwlng != slim_nil)
		TString_Delete(brwlng);
	if (syslng != slim_nil)
		TString_Delete(syslng);
	if (usrlng != slim_nil)
		TString_Delete(usrlng);
	if (vendor != slim_nil)
		TString_Delete(vendor);
	if (vdrsub != slim_nil)
		TString_Delete(vdrsub);
	if (product != slim_nil)
		TString_Delete(product);
	if (prosub != slim_nil)
		TString_Delete(prosub);

	SLIM_FROM_POP();
	return slim_false;
}

void
DOMBind_Finalize(TDOMBindClass *in_class)
{
	SLIM_ASSERT(DOMBind_FirstChild(in_class, in_class->fWindowList) == slim_pix_nil);
	SLIM_ASSERT(TSpecList_Length(&in_class->fTimerList) == 0);
	if (in_class->fProductSub)
		TString_Delete(in_class->fProductSub);
	if (in_class->fProduct)
		TString_Delete(in_class->fProduct);
	if (in_class->fVendorSub)
		TString_Delete(in_class->fVendorSub);
	if (in_class->fVendor)
		TString_Delete(in_class->fVendor);
	if (in_class->fUserLanguage)
		TString_Delete(in_class->fUserLanguage);
	if (in_class->fSystemLanguage)
		TString_Delete(in_class->fSystemLanguage);
	if (in_class->fBrowserLanguage)
		TString_Delete(in_class->fBrowserLanguage);
	if (in_class->fLanguage)
		TString_Delete(in_class->fLanguage);
	if (in_class->fPlatform)
		TString_Delete(in_class->fPlatform);
	if (in_class->fCPUClass)
		TString_Delete(in_class->fCPUClass);
	if (in_class->fOSCPU)
		TString_Delete(in_class->fOSCPU);
	if (in_class->fAppMinorVersion)
		TString_Delete(in_class->fAppMinorVersion);
	if (in_class->fAppVersion)
		TString_Delete(in_class->fAppVersion);
	if (in_class->fAppName)
		TString_Delete(in_class->fAppName);
	if (in_class->fAppCodeName)
		TString_Delete(in_class->fAppCodeName);
	if (in_class->fUserAgent)
		TFixedString_Delete(in_class->fUserAgent);
#ifdef SLIM_CONFIG_USE_HBBTV
	DOMBind_Ext_Finalize(in_class);
#endif
	DOMBind_TreeFinalize(in_class);
	TSpecList_Finalize(&in_class->fTimerList);
} 

#ifdef SLIM_CONFIG_DOM_DEBUG
void
DOMBind_SetDebugProc(TDOMBindClass *in_class, TDOMDebugPrintfProc in_printf_proc, TDOMDebugNotifyProc in_notify_proc)
{
	in_class->fPrintfProc = in_printf_proc;
	in_class->fNotifyProc = in_notify_proc;
}
#endif

static slim_pix
DOMBind_NewWindow(TDOMBindClass *in_class, TBrowserPane *in_pane)
{
	slim_pix pix;
	TDOMBindWindow *window;

	pix = DOMBind_NewItem(in_class, sizeof(TDOMBindWindow));
	if (!pix)
		return pix;
	window = DOMBind_LocateItem(in_class, pix);
	window->fPane = in_pane;
	window->fNetDoc = slim_nil;
	window->fBind = slim_nil;
	window->fWindowFlag = SLIM_FLAG_NONE;
	window->fUseCount = 1;
	window->fFinalizeProc = slim_nil;
	DOMBind_UnlocateItem(in_class, pix);
	DOMBind_ChainChildFirst(in_class, in_class->fWindowList, pix);
#if 0
	SLIM_DPW(("[New %x]", pix));
#endif
	return pix;
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_pix
DOMBind_NewValidWindow(TDOMBindClass *in_class, TBrowserPane *in_pane)
#else
static slim_pix
DOMBind_NewValidWindow(TDOMBindClass *in_class, TBrowserPane *in_pane)
#endif
{
	slim_pix window_pix;
	TDOMBindWindow *window;

	/* find valid TDOMBindWindow */
	window_pix = DOMBind_FirstChild(in_class, in_class->fWindowList);
	while (window_pix != slim_pix_nil) {
		window = DOMBind_LocateItem(in_class, window_pix);
		if (!(window->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY) &&
			!TDOMBindWindow_IsInvalid(window) && (window->fPane == in_pane)) {
			window->fUseCount++;
			DOMBind_UnlocateItem(in_class, window_pix);
			return window_pix;
		}
		DOMBind_UnlocateItem(in_class, window_pix);
		window_pix = DOMBind_NextItem(in_class, window_pix);
	}
	/* If fail to find, return new TDOMBindWindow */
	window_pix = DOMBind_NewWindow(in_class, in_pane);
	return window_pix;
}

void
DOMBind_UseDOMBindWindow(TDOMBindClass *in_classe, slim_pix in_window_pix, slim_int in_count)
{
	TDOMBindWindow *window;
	slim_int count;
	
	window = DOMBind_LocateItem(in_classe, in_window_pix);
#if 0
	if (window->fUseCount + in_count <= 0) {
		SLIM_DPW(("[Del %x]", in_window_pix));
	} else {
		SLIM_DPW(("[Use %x: %d -> %d]", in_window_pix, window->fUseCount, window->fUseCount + in_count));
	}
#endif
	window->fUseCount += in_count;
	count = window->fUseCount;
	DOMBind_UnlocateItem(in_classe, in_window_pix);
	if (count <= 0) {
		SLIM_ASSERT(count == 0);
		window = DOMBind_LockItem(in_classe, in_window_pix);
		if (window->fFinalizeProc)
			(*window->fFinalizeProc)(window);
		DOMBind_UnlockItem(in_classe, in_window_pix);
		DOMBind_RemoveItem(in_classe, in_window_pix);
	}
}

TDOMBind *
DOMBind_WindowTargetBind(TDOMBindClass *in_class, slim_pix in_window_pix)
{
	TDOMBindWindow *window;
	TDOMBind *bind;
	TBrowserPane *pane;
	TPageDepotScriptEngine *page_script_engine;

	window = DOMBind_LocateItem(in_class, in_window_pix);
	bind = window->fBind;
	pane = window->fPane;
	DOMBind_UnlocateItem(in_class, in_window_pix);
	if (bind)
		return bind;
	page_script_engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (!page_script_engine)
		return slim_nil;
#ifdef SLIM_CONFIG_DEBUG
	window = DOMBind_LocateItem(in_class, in_window_pix);
	bind = window->fBind;
	DOMBind_UnlocateItem(in_class, in_window_pix);
	SLIM_ASSERT(bind == &page_script_engine->fDOMBind);
#endif
	return &page_script_engine->fDOMBind;
}

#ifdef SLIM_CONFIG_DOM_DEBUG
static void TDOMBind_DebugDump(TDOMBind *self);
#endif

void
DOMBind_NotifyDeletePane(TDOMBindClass *in_class, TBrowserPane *in_pane, slim_bool in_delete)
{
	/* mark validity of window,
	   there may many window entry which has same pane, but only one entry is valid */
	slim_pix pix;
	TDOMBindWindow *window;
	slim_int flag;

#ifdef SLIM_CONFIG_DOM_DEBUG
	pix = DOMBind_FirstChild(in_class, in_class->fWindowList);
	while (pix) {
		window = DOMBind_LockItem(in_class, pix);
		if (!TDOMBindWindow_IsInvalid(window) &&
			!(window->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY) &&
			(window->fPane == in_pane) &&
			window->fBind) {
			TDOMBind_DebugDump(window->fBind);
		}
		DOMBind_UnlockItem(in_class, pix);
		pix = DOMBind_NextItem(in_class, pix);
	}
#endif

	flag = SLIM_DOM_BIND_WINDOW_FLAG_INVALID;
	if (in_delete)
		flag |= SLIM_DOM_BIND_WINDOW_FLAG_DELETED;

	pix = DOMBind_FirstChild(in_class, in_class->fWindowList);
	while (pix) {
		window = DOMBind_LocateItem(in_class, pix);
		if (window->fPane == in_pane) {
			window->fWindowFlag |= flag;
		}
		DOMBind_UnlocateItem(in_class, pix);
		pix = DOMBind_NextItem(in_class, pix);
	}
}

slim_bool
DOMBind_SetNavigatorAttr(TDOMBindClass *in_class, slim_int in_attr, slim_opaque in_value)
{
	TString val, *str;
	TFixedString ua;

	if (in_attr == SLIM_DOM0_NAVIGATOR_USER_AGENT) {
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_value != slim_nil);
#endif
		ua = FixedString_NewFS((TFixedString)in_value);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!ua)
			return slim_false;
#endif
		if (in_class->fUserAgent)
			TFixedString_Delete(in_class->fUserAgent);
		in_class->fUserAgent = (TFixedString)ua;
	} else {
		switch (in_attr) {
		case SLIM_DOM0_NAVIGATOR_APP_CODE_NAME:
			str = &in_class->fAppCodeName; break;
		case SLIM_DOM0_NAVIGATOR_APP_NAME:
			str = &in_class->fAppName; break;
		case SLIM_DOM0_NAVIGATOR_APP_VERSION:
			str = &in_class->fAppVersion; break;
		case SLIM_DOM0_NAVIGATOR_APP_MINOR_VERSION:
			str = &in_class->fAppMinorVersion; break;
		case SLIM_DOM0_NAVIGATOR_OS_CPU:
			str = &in_class->fOSCPU; break;
		case SLIM_DOM0_NAVIGATOR_CPU_CLASS:
			str = &in_class->fCPUClass; break;
		case SLIM_DOM0_NAVIGATOR_PLATFORM:
			str = &in_class->fPlatform; break;
		case SLIM_DOM0_NAVIGATOR_LANGUAGE:
			str = &in_class->fLanguage; break;
		case SLIM_DOM0_NAVIGATOR_BROWSER_LANGUAGE:
			str = &in_class->fBrowserLanguage; break;
		case SLIM_DOM0_NAVIGATOR_SYSTEM_LANGUAGE:
			str = &in_class->fSystemLanguage; break;
		case SLIM_DOM0_NAVIGATOR_USER_LANGUAGE:
			str = &in_class->fUserLanguage; break;
		case SLIM_DOM0_NAVIGATOR_VENDOR:
			str = &in_class->fVendor; break;
		case SLIM_DOM0_NAVIGATOR_VENDOR_SUB:
			str = &in_class->fVendorSub; break;
		case SLIM_DOM0_NAVIGATOR_PRODUCT:
			str = &in_class->fProduct; break;
		case SLIM_DOM0_NAVIGATOR_PRODUCT_SUB:
			str = &in_class->fProductSub; break;
		default:
			SLIM_ASSERT(slim_false);
			return slim_true;
		}
		if (in_value == slim_nil) {
			if (*str)
				TString_Delete(*str);
			*str = slim_nil;
		} else {
			val = String_NewTS((TString)in_value);
			if (!val)
				return slim_false;
			if (*str)
				TString_Delete(*str);
			*str = (TString)val;
		}
	}
	return slim_true;
}

static void
DOMBind_ReorderTimerEntry(TDOMBindClass *in_class, slim_pix in_pix, slim_int in_remain)
{
	TSpecList *list = &in_class->fTimerList;
	TListVisit visit;
	slim_pix insert = slim_pix_nil;
	TDOMBindTimerEntry *entry;
	
	if (TSpecList_Length(list) <= 1) {
		/* no need to reorder */
		return;
	}

	TSpecList_Unchain(list, in_pix);
	/* determin insertion position */
	if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitLast(list, &visit);
		while (entry) {
			if (entry->fRemainTick <= in_remain) {
				insert = visit.fIndex;
				break;
			}
			entry = TSpecList_VisitPrev(list, &visit);
		}
		TSpecList_EndVisit(list, &visit);
	}
	TSpecList_ChainAfter(list, insert, in_pix);
}

static void
DOMBind_NotifyTimerDone(TPageDepotScriptEngine *in_page_depot_script_engine, slim_opaque in_thread, slim_opaque in_userdata, slim_pix in_page_thread_pix, slim_int in_err)
{
	TDOMBindClass *bind_class = &in_page_depot_script_engine->fClass->fDOMBindClass;
	TSpecList *list = &bind_class->fTimerList;
	TDOMBindTimerEntry *entry;
	slim_pix timer_pix = (slim_pix)in_userdata;

	entry = TSpecList_LocateItem(list, timer_pix);
	SLIM_ASSERT(entry->fPageThread == in_page_thread_pix);
	entry->fPageThread = slim_pix_nil;
	entry->fFlag |= SLIM_DOM_TIMER_DONE;
	TSpecList_UnlocateItem(list, timer_pix);
}

void
DOMBind_PreProgress(TDOMBindClass *in_class)
{
	TSpecList *list = &in_class->fTimerList;
	slim_int tick_now, tick_diff;
	TListVisit visit;
	slim_pix fire;
	TDOMBindTimerEntry *entry;
	slim_bool need_remove;
	
	fire = slim_pix_nil;
	SLIM_LOG_MSG(("DOMBind_PreProgress Length(TimerList)=%d", TSpecList_Length(list)));
	if (TSpecList_Length(list) > 0) {
		tick_now = slimGetTickCount();
		tick_diff = tick_now - in_class->fLastTick;
		in_class->fLastTick = tick_now;

		/* decrement every timer entry */
		if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
			entry = TSpecList_VisitLast(list, &visit);
			while (entry) {
				if (!(entry->fBind->fSelfPane &&
					  (entry->fBind->fSelfPane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))) {
					if (entry->fState == SLIM_DOM_TIMER_STATE_WAITING &&
						!(entry->fFlag & SLIM_DOM_TIMER_REMOVE)) {
						entry->fRemainTick -= tick_diff;
						if (entry->fRemainTick < 0) {
							fire = visit.fIndex;
							SLIM_LOG_MSG(("fire=%d", fire));
						}
					}
				}
				entry = TSpecList_VisitPrev(list, &visit);
			}
			TSpecList_EndVisit(list, &visit);
		}

		/* process 1 timer entry by each progress */
		if (fire) {
			TScriptEngine script_engine;
			slim_pix page_thread_pix;
			slim_int err;
			/* fire */
			entry = TSpecList_LockItem(list, fire);
			SLIM_ASSERT(!entry->fPageThread);
			entry->fPageThread = slim_pix_nil;
			if (entry->fFlag & SLIM_DOM_TIMER_TYPE_FUNC) {
				TDOMValue *val;
				TDOMObj func;
				val = TDOMArgsContainer_LocateItem(&entry->fArgsExpr.fArgs, 0);
				func = TDOMValue_FObj(val);
				TDOMArgsContainer_UnlocateItem(&entry->fArgsExpr.fArgs, 0);
				script_engine = ScriptEngine_NewFunc(entry->fContext, func, &entry->fArgsExpr.fArgs, 2);
			} else {
				script_engine = ScriptEngine_NewScript(entry->fContext, entry->fArgsExpr.fExpr);
			}
			if (script_engine) {
#ifdef  SLIM_CONFIG_LOOM_DEBUG
					script_engine->fPageDepotScriptEngine = (slim_opaque)entry->fBind->fPageDepotScriptEngine;
#endif
				err = TPageDepot_NewPageThread_Timer(TBrowserPane_PageDepot(entry->fBind->fSelfPane), entry->fBind->fPageDepotScriptEngine,
					(slim_opaque)script_engine, (slim_opaque)fire, DOMBind_NotifyTimerDone, slim_nil, &page_thread_pix);
				if (err != SLIM_E_OK) {
					TScriptEngine_Delete(script_engine);
					script_engine = slim_nil;
				} else {
					entry->fPageThread = page_thread_pix;
				}
			}
			if (entry->fPageThread) {
				/* new script engine start running */
				entry->fState = SLIM_DOM_TIMER_STATE_RUNNING;
				need_remove = slim_false;
			} else {
				/* memory error, remove entry */
				if (entry->fFlag & SLIM_DOM_TIMER_TYPE_PERIODIC) {
					/* re-register periodic timer entry */
					entry->fState = SLIM_DOM_TIMER_STATE_WAITING;
					/* entry->fEngine may be slim_nil because of ScriptEngine_New...() falis for PERIODIC entry */
					entry->fRemainTick = entry->fInterval;
					DOMBind_ReorderTimerEntry(in_class, fire, entry->fRemainTick);
					need_remove = slim_false;
				} else {
					need_remove = slim_true;
				}
			}
			TSpecList_UnlockItem(list, fire);
			if (need_remove)
				DOMBind_DeleteTimerEntry(in_class, fire);
		}
		SLIM_LOG_MSG(("DOMBind_PreProgress Length(TimerList)=%d", TSpecList_Length(list)));
	}
}

slim_int
DOMBind_PostProgress(TDOMBindClass *in_class)
{
	TSpecList *list = &in_class->fTimerList;
	slim_int tick_now, tick_diff, sleep;
	TListVisit visit;
	slim_pix dormant, pix, remove;
	TDOMBindTimerEntry *entry;
	
	dormant = remove = slim_pix_nil;
	if (TSpecList_Length(list) > 0) {
		tick_now = slimGetTickCount();
		tick_diff = tick_now - in_class->fLastTick;
		in_class->fLastTick = tick_now;

		/* decrement every timer entry */
		if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
			entry = TSpecList_VisitLast(list, &visit);
			while (entry) {
				if (!(entry->fBind->fSelfPane &&
					  (entry->fBind->fSelfPane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))) {
					if (entry->fState == SLIM_DOM_TIMER_STATE_WAITING) {
						if (entry->fFlag & SLIM_DOM_TIMER_REMOVE) {
							/* remove this entry */
							remove = visit.fIndex;
							break;
						} else {
							entry->fRemainTick -= tick_diff;
						}
					} else {
						/* running , check script engine stops */
						if (entry->fFlag & SLIM_DOM_TIMER_DONE) {
							dormant = visit.fIndex;
						}
					}
				}
				entry = TSpecList_VisitPrev(list, &visit);
			}
			TSpecList_EndVisit(list, &visit);
			if (remove)
				DOMBind_DeleteTimerEntry(in_class, remove);
		}

		/* delete dormant entry */
		if (dormant) {
			entry = TSpecList_LockItem(list, dormant);
			SLIM_ASSERT(entry->fPageThread == slim_pix_nil);
			entry->fPageThread = slim_pix_nil;
			entry->fFlag &= ~SLIM_DOM_TIMER_DONE;
			if (entry->fFlag & SLIM_DOM_TIMER_TYPE_PERIODIC) {
				/* re-register periodic timer entry */
				entry->fState = SLIM_DOM_TIMER_STATE_WAITING;
				/* entry->fEngine may be slim_nil because of ScriptEngine_New...() falis for PERIODIC entry */
				entry->fRemainTick = entry->fInterval;
				DOMBind_ReorderTimerEntry(in_class, dormant, entry->fRemainTick);
				TSpecList_UnlockItem(list, dormant);
			} else {
				TSpecList_UnlockItem(list, dormant);
				DOMBind_DeleteTimerEntry(in_class, dormant);
			}
		}
	}

	/* sleep time */
	pix = TSpecList_First(list);
	if (pix) {
		entry = TSpecList_LocateItem(list, pix);
		sleep = entry->fRemainTick;
		TSpecList_UnlocateItem(list, pix);
		if (sleep > 0)
			return sleep;
		else
			return 0;
	} else {
		return SLIM_INT_MAX; /* idle */
	}
}

slim_bool
DOMBind_RegisterTimer(TDOMBindClass *in_class, TDOMBindTimerEntry *in_entry, slim_int *out_id)
{
	TSpecList *list = &in_class->fTimerList;
	slim_pix pix;

	in_entry->fPageThread = slim_pix_nil;
	in_entry->fState = SLIM_DOM_TIMER_STATE_WAITING;
	in_entry->fID = ++in_class->fLastID;
	*out_id = in_entry->fID;
#ifdef	STB_PATCHES_185
	if(TSpecList_Length(list) > 0){
		slim_int tick_now, tick_diff;
		TListVisit visit;
		TDOMBindTimerEntry *entry;
		TSpecList *list = &in_class->fTimerList;

		tick_now = slimGetTickCount();
		tick_diff = tick_now - in_class->fLastTick;
		in_class->fLastTick = tick_now;

		if (TSpecList_BeginVisit(list, slim_pix_nil, &visit)) {
			entry = TSpecList_VisitLast(list, &visit);
			while (entry) {
				if (!(entry->fBind->fSelfPane &&
					  (entry->fBind->fSelfPane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))) {
					if (entry->fState == SLIM_DOM_TIMER_STATE_WAITING &&
						!(entry->fFlag & SLIM_DOM_TIMER_REMOVE)) {
						entry->fRemainTick -= tick_diff;
					}
				}
				entry = TSpecList_VisitPrev(list, &visit);
			}
			TSpecList_EndVisit(list, &visit);
		}
	}
	else
#endif /* STB_PATCHES_185 */
	if (TSpecList_Length(list) == 0) {
		/* the first entry */
		in_class->fLastTick = slimGetTickCount();
	}

	/* create new entry as the first entry */

	pix = TSpecList_InsertAfter(list, TSpecList_Last(list), in_entry);
	if (!pix) {
		return slim_false;
	}

	/* re-order entries according to fRemainTick */
	DOMBind_ReorderTimerEntry(in_class, pix, in_entry->fRemainTick);
	return slim_true;
}

void
DOMBind_UnregisterTimer(TDOMBindClass *in_class, slim_int in_id)
{
	TSpecList *list = &in_class->fTimerList;
	slim_pix pix;
	TDOMBindTimerEntry *entry;
	TPageThread_Timer *page_thread;
	TPageDepot * pagedepot;
	slim_bool delete_timer;
	
	pix = TSpecList_First(list);
	while (pix != slim_pix_nil) {
		entry = TSpecList_LocateItem(list, pix);
		pagedepot = (TPageDepot *)TBrowserPane_PageDepot(entry->fBind->fSelfPane);
		/* cannnot remove invoked timer entry */
		if (entry->fID == in_id) {
			if (entry->fState == SLIM_DOM_TIMER_STATE_WAITING) {
				TSpecList_UnlocateItem(list, pix);
				DOMBind_DeleteTimerEntry(in_class, pix);
			} else {
				delete_timer = slim_false;
				entry->fFlag |= SLIM_DOM_TIMER_REMOVE;
				if (entry->fPageThread != slim_pix_nil) {
					page_thread = TPageDepot_LocateItem(pagedepot, entry->fPageThread);
					if (page_thread->fThreadState != SLIM_PAGETHREAD_STATE_EXECUTE_SCRIPT) {
						delete_timer = slim_true;
					}
					TPageDepot_UnlocateItem(pagedepot, entry->fPageThread);
				}
				TSpecList_UnlocateItem(list, pix);
				if (delete_timer) {
					DOMBind_DeleteTimerEntry(in_class, pix);	
				}
			}
			break;
		}
		TSpecList_UnlocateItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
}

void
DOMBind_UnregisterBind(TDOMBindClass *in_class, TDOMBind *in_bind)
{
	TSpecList *list = &in_class->fTimerList;
	slim_pix pix, next;
	TDOMBindTimerEntry *entry;
	slim_bool remove;

	pix = TSpecList_First(list);
	while (pix) {
		remove = slim_false;
		next = TSpecList_Next(list, pix);
		entry = TSpecList_LocateItem(list, pix);
		if (entry->fBind == in_bind) {
			remove = slim_true;
		}
		TSpecList_UnlocateItem(list, pix);
		if (remove)
			DOMBind_DeleteTimerEntry(in_class, pix);
		pix = next;
	}
}

void
TDOMBindTimerEntry_Tidy(TDOMBindTimerEntry *self, slim_bool in_new)
{
	if (!in_new) {
		if (self->fPageThread) {
			SLIM_ASSERT(!(self->fFlag & SLIM_DOM_TIMER_DONE));
			TPageDepot_AbortPageThreadPix(TBrowserPane_PageDepot(self->fBind->fSelfPane), self->fPageThread);
		}
		if (self->fFlag & SLIM_DOM_TIMER_TYPE_FUNC) {
			TDOMArgsContainer_Finalize(self->fContext->fClass, &self->fArgsExpr.fArgs);
		} else {
			if (self->fArgsExpr.fExpr)
				TDOMString_Delete(self->fArgsExpr.fExpr);
		}
	}
	self->fBind = slim_nil;
	self->fPageThread = slim_pix_nil;
	self->fArgsExpr.fExpr = slim_nil;
	self->fRemainTick = 0;
	self->fFlag = SLIM_FLAG_NONE;
	self->fState = SLIM_DOM_TIMER_STATE_WAITING;
	self->fInterval = 0;
	self->fID = 0;
}

void
DOMBind_DeleteTimerEntry(TDOMBindClass *in_class, slim_pix in_timer_pix)
{
	TSpecList *list = &in_class->fTimerList;
	TDOMBindTimerEntry *entry;

	/* TScriptEngine_Delete() may allocate memory */
	entry = TSpecList_LockItem(list, in_timer_pix);
	TDOMBindTimerEntry_Tidy(entry, slim_false);
	TSpecList_UnlockItem(list, in_timer_pix);
	TSpecList_Remove(list, in_timer_pix);
}

TNetDoc *
DOMBind_WindowValidNetDoc(TDOMBindClass *in_class, slim_pix in_window_pix)
{
	TDOMBindWindow *window;
	TNetDoc *netdoc;

	window = DOMBind_LocateItem(in_class, in_window_pix);
	if (!TDOMBindWindow_IsInvalid(window)) {
		netdoc = TDOMBindWindow_NetDoc(window);
		if (netdoc && TNetDoc_IsStarted(netdoc)) {
			DOMBind_UnlocateItem(in_class, in_window_pix);
			return netdoc;
		} else {
			netdoc = slim_nil;
		}
	} else {
		netdoc = slim_nil;
	}
	DOMBind_UnlocateItem(in_class, in_window_pix);
	return netdoc;
}

/* progress entry */

slim_pix
TDOMBind_NewProgressEntry(TDOMBind *self, TDOMBindProgressEntry_ProgressProc in_progress_proc, TDOMBindProgressEntry_FinalizeProc in_finalize_proc,
						  slim_int in_sizeof)
{
	TDOMBindClass *bind_class = self->fClass;
	slim_pix pix;
	TDOMBindProgressEntry *entry;

	pix = DOMBind_NewItem(bind_class, in_sizeof);
	if (!pix)
		return slim_pix_nil;

	bind_class->fBrowser->fBrowserFlag |= SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
	entry = DOMBind_LocateItem(bind_class, pix);
	entry->fProgressProc = in_progress_proc;
	entry->fFinalizeProc = in_finalize_proc;
	DOMBind_UnlocateItem(bind_class, pix);
	DOMBind_ChainChildLast(bind_class, self->fProgressEntryList, pix);
	return pix;
}

/* Don't call TDOMBind_DeleteProgressEntry from TDOMBindProgressEntry::fProgressProc, fFinalizeProc */

void
TDOMBind_DeleteProgressEntry(TDOMBind *self, slim_pix in_pix, slim_int in_err)
{
	TDOMBindClass *bind_class = self->fClass;
	TDOMBindProgressEntry *entry;

	entry = DOMBind_LockItem(bind_class, in_pix);
	(*entry->fFinalizeProc)(self, in_pix, entry, in_err);
	DOMBind_UnlockItem(bind_class, in_pix);
	if (in_pix == self->fLastProgressEntryPix)
		self->fLastProgressEntryPix = DOMBind_PrevItem(bind_class, self->fLastProgressEntryPix);
	DOMBind_RemoveItem(bind_class, in_pix);
}

void
TDOMBind_DeleteAllProgressEntry(TDOMBind *self, slim_int in_err)
{
	TDOMBindClass *bind_class = self->fClass;
	slim_pix entry_pix, next_pix;

	entry_pix = DOMBind_FirstChild(bind_class, self->fProgressEntryList);
	while(entry_pix) {
		next_pix = DOMBind_NextItem(bind_class, entry_pix);
		TDOMBind_DeleteProgressEntry(self, entry_pix, in_err);
		entry_pix = next_pix;
	}
}

static slim_int
TDOMBind_CalcProgressMinSleep(TDOMBind *self)
{
	TDOMBindClass *bind_class = self->fClass;
	TDOMBindProgressEntry *entry;
	slim_int sleep, tick_diff, min_sleep;
	slim_pix entry_pix;

	entry_pix = DOMBind_FirstChild(bind_class, self->fProgressEntryList);
	if (entry_pix == slim_pix_nil) {
		self->fLastProgressTickCount = 0;
		return SLIM_INT_MAX;
	}

	min_sleep = SLIM_INT_MAX;
	tick_diff = slimGetTickCount() - self->fLastProgressTickCount;
	while (entry_pix != slim_pix_nil) {
		entry = DOMBind_LockItem(bind_class, entry_pix);
		sleep = entry->fProgressSleepTime - tick_diff;
		if (sleep < 0) {
			sleep = 0;
		}
		entry->fProgressSleepTime = sleep;
		min_sleep = SLIM_MIN(min_sleep, sleep);
		DOMBind_UnlockItem(bind_class, entry_pix);
		entry_pix = DOMBind_NextItem(bind_class, entry_pix);
	}

	self->fLastProgressTickCount = slimGetTickCount();

	return min_sleep;
}

slim_int
TDOMBind_Progress(TDOMBind *self, slim_int in_max_staytime)
{
	TDOMBindClass *bind_class = self->fClass;
	slim_pix entry_pix, prev_pix, next_pix;
	slim_int limittime, min_sleep, sleep, err;
	TDOMBindProgressEntry *entry;
	slim_bool from_first, rotated;

	min_sleep = SLIM_INT_MAX;
	if ((self->fLastProgressEntryPix == slim_pix_nil) || (self->fLastProgressEntryPix == DOMBind_LastChild(bind_class, self->fProgressEntryList))) {
		entry_pix = DOMBind_FirstChild(bind_class, self->fProgressEntryList);
		if (entry_pix == slim_pix_nil) {
			return min_sleep;
		}
		from_first = slim_true;
		self->fLastProgressEntryPix = slim_pix_nil;
	} else {
		from_first = slim_false;
		entry_pix = DOMBind_NextItem(bind_class, self->fLastProgressEntryPix);
	}
	SLIM_ASSERT(entry_pix != slim_pix_nil);

	limittime = slimGetTickCount() + in_max_staytime;
	rotated = slim_false;
	do {
		while (entry_pix != slim_pix_nil) {
			entry = DOMBind_LockItem(bind_class, entry_pix);
			err = (*entry->fProgressProc)(self, entry_pix, entry, limittime, &sleep);
			if (min_sleep > sleep) {
				min_sleep = sleep;
			}
			if (entry_pix == self->fLastProgressEntryPix) {
				rotated = slim_true;
			}
			if (err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP) {
				/* continue */
				entry->fProgressSleepTime = sleep;
				DOMBind_UnlockItem(bind_class, entry_pix);
				next_pix = DOMBind_NextItem(bind_class, entry_pix);
				prev_pix = slim_pix_nil;
			} else {
				/* done */
				SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM);
				(*entry->fFinalizeProc)(self, entry_pix, entry, err);
				DOMBind_UnlockItem(bind_class, entry_pix);

				next_pix = DOMBind_NextItem(bind_class, entry_pix);
				prev_pix = DOMBind_PrevItem(bind_class, entry_pix);
				DOMBind_RemoveItem(bind_class, entry_pix);
				entry_pix = slim_pix_nil;
			}

			if (rotated || (slimGetTickCount() - limittime > 0) || slimIsYielding()) {
				if (err == SLIM_E_OK || err == SLIM_E_NOMEM) {
					self->fLastProgressEntryPix = prev_pix;
				} else {
					SLIM_ASSERT(entry_pix != slim_pix_nil);
					self->fLastProgressEntryPix = entry_pix;
				}
				if (rotated) {
					self->fLastProgressTickCount = slimGetTickCount();
				} else {
					goto exit;
				}
				return min_sleep;
			}
			
			entry_pix = next_pix;
		}
	}while ((from_first == slim_true) ? 0: (entry_pix = DOMBind_FirstChild(bind_class, self->fProgressEntryList)) != slim_pix_nil);
exit:
	min_sleep = TDOMBind_CalcProgressMinSleep(self);
	return min_sleep;
}

/* DOM binding hash */

static slim_int
TDOMBindEntry_HashValue(TDOMBindEntry *in_entry)
{
	/* treat the first item of each entry as pseudo key */
	return (in_entry->fBase.fType + (slim_int)in_entry->fMethod.fMethodName);
}

static slim_bool
TDOMBindEntry_EqualX(TDOMBindEntry *in_item1, TDOMBindEntry *in_item2)
{
	SLIM_ASSERT((in_item1->fBase.fType == in_item2->fBase.fType)
			 && (in_item1->fBase.fFlag == in_item2->fBase.fFlag));

	switch (in_item1->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_METHOD:
		return (in_item1->fMethod.fMethodName == in_item2->fMethod.fMethodName);
	case SLIM_DOM_BIND_TYPE_REDIRECT:
		return ((in_item1->fRedirect.fIFType == in_item2->fRedirect.fIFType) &&
				(in_item1->fRedirect.fWindowPix == in_item2->fRedirect.fWindowPix));
	case SLIM_DOM_BIND_TYPE_CLASS:
		return (in_item1->fClass.fIFType == in_item2->fClass.fIFType);
	case SLIM_DOM_BIND_TYPE_PROTO:
		return (in_item1->fProto.fIFType == in_item2->fProto.fIFType);
	case SLIM_DOM_BIND_TYPE_NODE:
		return ((in_item1->fNode.fWindowPix == in_item2->fNode.fWindowPix) &&
				(in_item1->fNode.fTreePix == in_item2->fNode.fTreePix));
	case SLIM_DOM_BIND_TYPE_STYLE:
		return (in_item1->fStyle.fNodeObj == in_item2->fStyle.fNodeObj);
	case SLIM_DOM_BIND_TYPE_ATTR_NODE:
		SLIM_ASSERT(in_item1->fAttrNode.fLocalName && in_item2->fAttrNode.fLocalName &&
					in_item1->fAttrNode.fValue && in_item2->fAttrNode.fValue);
		return (!TDOMObj_IsNil(in_item1->fAttrNode.fNodeObj) &&
				(in_item1->fAttrNode.fNodeObj == in_item2->fAttrNode.fNodeObj) &&
				TFixedString_EqualFS(in_item1->fAttrNode.fURI, in_item2->fAttrNode.fURI) &&
				TFixedString_EqualFS(in_item1->fAttrNode.fPrefix, in_item2->fAttrNode.fPrefix) &&
				TFixedString_EqualFS(in_item1->fAttrNode.fLocalName, in_item2->fAttrNode.fLocalName) &&
				TDOMString_EqualDS(in_item1->fAttrNode.fValue, in_item2->fAttrNode.fValue));
	case SLIM_DOM_BIND_TYPE_WINDOW_OBJECT:
		return ((in_item1->fWindowObj.fPane == in_item2->fWindowObj.fPane) &&
				(in_item1->fWindowObj.fWindowPix == in_item2->fWindowObj.fWindowPix));
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	case SLIM_DOM_BIND_TYPE_CRYPTO_OBJECT:
		return ((in_item1->fCryptoObj.fWindowPix == in_item2->fCryptoObj.fWindowPix));
#endif	/* SLIM_CONFIG_USE_DOM_CRYPTO */
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	case SLIM_DOM_BIND_TYPE_EXTERNAL_OBJECT:
		return ((in_item1->fExternalObj.fWindowPix == in_item2->fExternalObj.fWindowPix));
#endif	/* SLIM_CONFIG_USE_DOM_EXTERNAL */
	case SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT:
		return ((in_item1->fSimpleObj.fParent == in_item2->fSimpleObj.fParent) &&
				(in_item1->fSimpleObj.fToken == in_item2->fSimpleObj.fToken));
#ifdef SLIM_CONFIG_USE_HBBTV
		case SLIM_DOM_BIND_TYPE_HBBTV_OBJECT:
			return ((in_item1->fHbbTvObj.fParent == in_item2->fHbbTvObj.fParent) &&
				(in_item1->fHbbTvObj.fToken == in_item2->fHbbTvObj.fToken));
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		case SLIM_DOM_BIND_TYPE_HBBTV_PARAMETRIZED_OBJECT:
			return ((in_item1->fHbbTvParametrizedObj.fParent == in_item2->fHbbTvParametrizedObj.fParent) &&
				(in_item1->fHbbTvParametrizedObj.fuserData == in_item2->fHbbTvParametrizedObj.fuserData));
#endif
		case SLIM_DOM_BIND_TYPE_HBBTV_LIST:
			return ((in_item1->fHbbTvList.fParent == in_item2->fHbbTvList.fParent) &&
				(in_item1->fHbbTvList.fToken == in_item2->fHbbTvList.fToken));
		case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_OBJECT:
		case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_LIST:
			return slim_false;
		case SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT:
			return ((in_item1->fHbbTvIndexedObj.fParent == in_item2->fHbbTvIndexedObj.fParent) &&
				(in_item1->fHbbTvIndexedObj.fIndex == in_item2->fHbbTvIndexedObj.fIndex));
			break;
#endif /* SLIM_CONFIG_USE_HBBTV */
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
		return ((in_item1->fSimpleList.fParent == in_item2->fSimpleList.fParent) &&
				(in_item1->fSimpleList.fToken == in_item2->fSimpleList.fToken) &&
				(in_item1->fSimpleList.fHTMLElemName == in_item2->fSimpleList.fHTMLElemName));
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
		return ((in_item1->fTagNameList.fParent == in_item2->fTagNameList.fParent) &&
				(in_item1->fTagNameList.fToken == in_item2->fTagNameList.fToken) &&
				TFixedString_EqualFS(in_item1->fTagNameList.fLocalName, in_item2->fTagNameList.fLocalName) &&
				TFixedString_EqualFS(in_item1->fTagNameList.fNamespaceURI, in_item2->fTagNameList.fNamespaceURI));
	case SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT:
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		/* same alignment */
		return ((in_item1->fComplexObj.fParent == in_item2->fComplexObj.fParent) &&
				(in_item1->fComplexObj.fToken == in_item2->fComplexObj.fToken) &&
				TFixedString_EqualFS(in_item1->fComplexObj.fArg, in_item2->fComplexObj.fArg));
	case SLIM_DOM_BIND_TYPE_INDEXED_OBJECT:
		return ((in_item1->fIndexedObj.fParent == in_item2->fIndexedObj.fParent) &&
				(in_item1->fIndexedObj.fIndex == in_item2->fIndexedObj.fIndex));
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT:
		return ((in_item1->fCanvasGradientObj.fUserData == in_item2->fCanvasGradientObj.fUserData));
#ifdef SLIM_CONFIG_USE_WEBGL
	case SLIM_DOM_BIND_TYPE_TYPEDARRAYS_OBJECT:
		return ((in_item1->fTypedArraysObj.fUserData == in_item2->fTypedArraysObj.fUserData));
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	case SLIM_DOM_BIND_TYPE_WEBGL_OBJECT:
		return ((in_item1->fWebGLObj.fUserData == in_item2->fWebGLObj.fUserData));
#endif
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT:
	case SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT:
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		return slim_false;
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	case SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT:
		return (in_item1->fGeolocationObj.fParent == in_item2->fGeolocationObj.fParent);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	case SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT:
	case SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT:
		return ((in_item1->fWebStorageObj.fParent == in_item2->fWebStorageObj.fParent) &&
				(in_item1->fBase.fType == in_item2->fBase.fType));
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
	default:
		break;
	}
	return slim_false;
}

#define TDOMBindEntry_Equal(in_item1, in_item2) (((in_item1)->fBase.fType == (in_item2)->fBase.fType) && ((in_item1)->fBase.fFlag == (in_item2)->fBase.fFlag) && TDOMBindEntry_EqualX((in_item1), (in_item2))) 

/* TDOMBindHash: the specialized hash table for TDOMBind */

SLIM_PRIVATE SLIM_ROM slim_int TDOMBindHash_TableSizes [] = {
	  67, /*   64 +  3 */
	 131, /*  128 +  3 */
	 257, /*  256 +  1 */
	 521, /*  512 +  9 */
	1031, /* 1024 +  7 */
	2053, /* 2048 +  5 */
	4099, /* 4096 +  3 */
	8209, /* 8192 + 17 */
	  -1  /* the sentinel */
};


static slim_bool
TDOMBindHashX_Initialize(TDOMBindHashX *self, TDOMVarBag *in_varbag)
{
	int i, size;

	SLIM_ASSERT(in_varbag != slim_nil);
	self->fItemColl = in_varbag;
	self->fBindHashFlag = 0;
	self->fSizeIndex = 0;
	size = TDOMBindHash_TableSizes[self->fSizeIndex];
	self->fSize = size;
	self->fCurrendUsed = 0;

	SLIM_ASSERT(size > 0);
	self->fTable = slim_memory_alloc(sizeof(slim_pix) * size);
	if (self->fTable == slim_nil)
		return slim_false;
	for (i = 0; i < size; ++i)
		self->fTable[i] = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	self->fFinds = self->fSkips = 0;
	self->fDebugMaxItems = 0;
	self->fDistribution = slim_nil;
#ifndef SLIM_CONFIG_DEBUG_HASH_SELECTIVE_DISTRIBUTION
	self->fDistribution = slim_memory_alloc(self->fSize * sizeof(slim_short));
	if (self->fDistribution != slim_nil) {
		slim_memset(self->fDistribution, 0, self->fSize * sizeof(slim_short));
	}
#endif
#endif
	return slim_true;
}

static void
TDOMBindHashX_Finalize(TDOMBindHashX *self)
{
	slim_memory_free(self->fTable);
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	TDOMBindHash_DebugDumpDistribution(self);
	if (self->fDistribution)
		slim_memory_free(self->fDistribution);
#endif
#ifdef SLIM_CONFIG_DEBUG
	slim_memset(self, 0xcc, sizeof (TDOMBindHashX));
#endif
}

static void
TDOMBindHash_Finalize(TDOMBindHash *self)
{
	TDOMBindHashX_Finalize(&self->fHashMain);
	TDOMBindHashX_Finalize(&self->fHashNotifiedReset);
	TDOMBindHashX_Finalize(&self->fHashNotifiedChainUnchain);
}

static slim_bool
TDOMBindHash_Initialize(TDOMBindHash *self, TDOMVarBag *in_varbag)
{
	SLIM_ASSERT(in_varbag != slim_nil);
	/* CAUTION: Three TDOMBindHashX share one TDOMVarBag. */
	self->fItemColl = in_varbag;
	if (!TDOMBindHashX_Initialize(&self->fHashMain, in_varbag))
		return slim_false;
	if (!TDOMBindHashX_Initialize(&self->fHashNotifiedReset, in_varbag)) {
		TDOMBindHashX_Finalize(&self->fHashMain);
		return slim_false;
	}
	if (!TDOMBindHashX_Initialize(&self->fHashNotifiedChainUnchain, in_varbag)) {
		TDOMBindHashX_Finalize(&self->fHashMain);
		TDOMBindHashX_Finalize(&self->fHashNotifiedReset);
		return slim_false;
	}
	return slim_true;
}

static slim_bool
TDOMBindHashX_Rehash(TDOMBindHashX *self)
{
	slim_int next_size, current_size, i;
	slim_pix *new_table, *current_table, p, next;
	TDOMBindEntry *entry;

	/* Need to extend and rehash? */
	if (!TDOMBindHashX_NeedToRehash(self)) {
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
	next_size = TDOMBindHash_TableSizes[self->fSizeIndex + 1];
	if (next_size < 0) {
		self->fBindHashFlag |= SLIM_DOM_BIND_HASH_FLAG_REACHED_LIMIT;
		return slim_true;
	}

	/* Extend */
	new_table = slim_memory_alloc(sizeof(slim_pix) * next_size);
	if (new_table == slim_nil)
		return slim_false;
	for (i = 0; i < next_size; ++i)
		new_table[i] = slim_pix_nil;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	if (self->fDistribution) {
		self->fDistribution = slim_memory_realloc(self->fDistribution, next_size * sizeof(slim_short));
		if (self->fDistribution != slim_nil) {
			slim_memset(self->fDistribution, 0, next_size * sizeof(slim_short));
		} else {
			/* Do nothing: we just give up to record distribution */
		}
	}
#endif

	/* Rehash */
	current_table = self->fTable;
	current_size = self->fSize;
	self->fTable = new_table;
	self->fSize = next_size;
	self->fSizeIndex++;
	for (i = 0; i < current_size; ++i) {
		p = current_table[i];
		while (p != slim_pix_nil) {
			entry = TDOMBindHashX_LocateEntry(self, p);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBindHashX_Insert(self, p, entry, TDOMBindHashX_GetHashValue(self, entry));
			TDOMBindHashX_UnlocateEntry(self, p);
			p = next;
		}
	}
	slim_memory_free(current_table);
	return slim_true;
}

#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
static void
TDOMBindHash_DebugDumpDistribution(TDOMBindHash *self)
{
	if (self->fDistribution) {
		slim_int i;
		slim_int d = 0;
		if (self->fFinds > 0)
			d = self->fSkips * 100 / self->fFinds;
		SLIM_DPW(("TDOMBindHash 0x%p, size=%d, max=%d, average=%d.%02d (%d/%d), len=[",
				  self, self->fSize, self->fDebugMaxItems, d / 100,
				  SLIM_POSITIVE_MOD(d, 100), self->fSkips, self->fFinds));
		for (i = 0; i < self->fSize; i++) {
			SLIM_DPW(("%d ", self->fDistribution[i]));
		}
		SLIM_DP(("]"));
	}
}
#endif

static slim_pix
TDOMBindHashX_Find(TDOMBindHashX *self, TDOMBindEntry *in_entry, slim_int *out_hash)
{
	slim_int hash;
	TDOMBindEntry *entry;
	slim_pix p, next, prev;

#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	self->fFinds++;
	self->fSkips++;
#endif	

	hash = TDOMBindHashX_GetHashValue(self, in_entry);
	if (out_hash)
		*out_hash = hash;
	prev = slim_pix_nil;
	p = self->fTable[hash];
	while (p != slim_pix_nil) {
		entry = TDOMBindHashX_LocateEntry(self, p);
		if (TDOMBindEntry_Equal(entry, in_entry)){
			if ((self->fBindHashFlag & SLIM_DOM_BIND_HASH_FLAG_REACHED_LIMIT) && (prev != slim_pix_nil)) {
				next = (slim_pix)(entry->fBase.fHashNext);
				entry->fBase.fHashNext = (slim_opaque)self->fTable[hash];
				TDOMBindHashX_UnlocateEntry(self, p);
				entry = TDOMBindHashX_LocateEntry(self, prev);
				SLIM_ASSERT(p == (slim_pix)(entry->fBase.fHashNext));
				entry->fBase.fHashNext = (slim_opaque)next;
				TDOMBindHashX_UnlocateEntry(self, prev);
				self->fTable[hash] = p;
				return p;
			}
			TDOMBindHashX_UnlocateEntry(self, p);
			return p;
		}
		next = (slim_pix)(entry->fBase.fHashNext);
		TDOMBindHashX_UnlocateEntry(self, p);
		prev = p;
		p = next;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
		self->fSkips++;
#endif	
	}
	return slim_pix_nil;
}

slim_pix
TDOMBind_FindHash(TDOMBind *self, TDOMBindEntry *in_entry, slim_int *out_hash)
{
	TDOMBindHashX *hash_internal;

	hash_internal = TDOMBind_SelectHash(self, in_entry);
	return TDOMBindHashX_Find(hash_internal, in_entry, out_hash);
}

static void
TDOMBindHashX_Insert(TDOMBindHashX *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry, slim_int in_hash)
{
	SLIM_ASSERT(!TDOMBindHashX_Find(self, in_entry, slim_nil));

	in_entry->fBase.fHashNext = (slim_opaque)self->fTable[in_hash];
	self->fTable[in_hash] = in_entry_pix;
	self->fCurrendUsed++;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	if (self->fCurrendUsed > self->fDebugMaxItems)
		self->fDebugMaxItems = self->fCurrendUsed;
	if (self->fDistribution)
		self->fDistribution[in_hash]++;
#endif	
}

static TDOMBindHashX*
TDOMBind_SelectHash(TDOMBind *self, TDOMBindEntry *in_entry)
{
	TDOMBindHash *hash_unified = &self->fBindHash;
	TDOMBindHashX *hash_internal;

	if (TDOMBind_EntryNeedNotifiedReset(self, in_entry))
		hash_internal = &hash_unified->fHashNotifiedReset;
	else if (TDOMBind_EntryNeedNotifiedUnchain(self, in_entry))
		hash_internal = &hash_unified->fHashNotifiedChainUnchain;
	else
		hash_internal = &hash_unified->fHashMain;
	return hash_internal;
}

static slim_bool
TDOMBindHashX_Remove(TDOMBindHashX *self, slim_pix in_entry_pix)
{
	TDOMBindEntry *entry;
	slim_pix p, next, prev;
	slim_int hash;

	entry = TDOMBindHashX_LocateEntry(self, in_entry_pix);
	hash = TDOMBindHashX_GetHashValue(self, entry);
	TDOMBindHashX_UnlocateEntry(self, in_entry_pix);

	p = self->fTable[hash];
	prev = slim_pix_nil;
	while (p != slim_pix_nil) {
		entry = TDOMBindHashX_LocateEntry(self, p);
		next = (slim_pix)(entry->fBase.fHashNext);
		TDOMBindHashX_UnlocateEntry(self, p);
		if (in_entry_pix == p){
			if (prev != slim_pix_nil){
				entry = TDOMBindHashX_LocateEntry(self, prev);
				entry->fBase.fHashNext = (slim_opaque)next;
				TDOMBindHashX_UnlocateEntry(self, prev);
			}else{
				self->fTable[hash] = next;
			}
			self->fCurrendUsed--;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
			if (self->fDistribution) {
				self->fDistribution[hash]--;
				SLIM_ASSERT(self->fDistribution[hash] >= 0);
			}
#endif	
			return slim_true;
		}
		prev = p;
		p = next;
	}
	return slim_false;
}

slim_bool
TDOMBind_RemoveHash(TDOMBind *self, slim_pix in_entry_pix)
{
	TDOMBindEntry *entry;
	TDOMBindHashX *hash_internal;

	entry = TDOMBindHash_LocateEntry(&self->fBindHash, in_entry_pix);
	hash_internal = TDOMBind_SelectHash(self, entry);
	TDOMBindHash_UnlocateEntry(&self->fBindHash, in_entry_pix);
	return TDOMBindHashX_Remove(hash_internal, in_entry_pix);
}

slim_bool
TDOMObj_IsDOMObjX(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_bool result;

	iobj = TDOMObj_Locate(in_class, self);
	result = iTDOMObj_IsDOMObjX(iobj);
	TDOMObj_Unlocate(in_class, self);
	return result;
}

/* API */
slim_bool
TDOMObj_IsDOMObj(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix window_pix, bind_pix;
	TDOMBindWindow *window;
	slim_bool result;

	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);

	/* check DOM obj or not */
	result = iTDOMObj_IsDOMObjX(iobj);

	/* check window(in JavaScript) (TBrowserPane in NetFront) is valid or not */
	if (result) {
		iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &bind_pix, &window_pix);
		bind_class = TScriptEngineClass_GetBindClass(in_class);
		window = DOMBind_LocateItem(bind_class, window_pix);
		if (TDOMBindWindow_IsInvalid(window)) {
			/* document of window no more exists, or window itself no more exists */
			if (bind_pix) {
				SLIM_DOM_NOTIFY(bind, SLIM_DOM_NOTIFY_INVALID_WINDOW, self, slim_nil);
			} else {
				/* Ugh!: [loom] TDOMBind is invalid now   */
				SLIM_DOM_CLASS_NOTIFY(bind_class, SLIM_DOM_NOTIFY_INVALID_WINDOW, self, slim_nil);
			}
			result = slim_false;
		}
		DOMBind_UnlocateItem(bind_class, window_pix);
	}
	
	TDOMObj_Unlocate(in_class, self);
	return result;
}

slim_bool
TDOMObj_IsRedirectObj(TScriptEngineClass *in_engine_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_bool is_redirect_obj;

	iobj = TDOMObj_Locate(in_engine_class, self);
	is_redirect_obj = iTDOMObj_IsRedirectObj(iobj);
	TDOMObj_Unlocate(in_engine_class, self);
	return is_redirect_obj;
}

slim_bool
TDOMObj_IsValidRedirectObj(TScriptEngineClass *in_engine_class, TDOMObj self)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBindWindow *window;
	slim_bool deleted;

	iobj = TDOMObj_Locate(in_engine_class, self);
	if (!(iTDOMObj_IsRedirectObj(iobj))) {
		TDOMObj_Unlocate(in_engine_class, self);
		return slim_false;
	}
	bind_class = TScriptEngineClass_GetBindClass(in_engine_class);
	window_pix = iTDOMObj_GetWindowPix(iobj);
	window = DOMBind_LocateItem(bind_class, window_pix);
	deleted = TDOMBindWindow_IsDeleted(window);
	DOMBind_UnlocateItem(bind_class, window_pix);
	TDOMObj_Unlocate(in_engine_class, self);
	return !deleted;
}

void
TDOMObj_SetInterface(TScriptEngineClass *in_class, TDOMObj self, slim_int in_iftype)
{
	iTDOMObj *iobj;

	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_SetInterface(iobj, in_iftype);
	TDOMObj_Unlocate(in_class, self);
}

void
TDOMObj_SetBind(TScriptEngineClass *in_class, TDOMObj self, TDOMBind* in_dom)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_SetBind(iobj, in_dom);
	TDOMObj_Unlocate(in_class, self);
}

void
TDOMObj_SetBindPix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix)
{
	iTDOMObj *iobj;

	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_SetBindPix(iobj, in_pix);
	TDOMObj_Unlocate(in_class, self);
}

void
TDOMObj_SetTreePix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix)
{
	iTDOMObj *iobj;
	TDOMBind *bind;
	slim_pix bind_pix;
	TDOMBindEntry *entry;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_GetBindAndBindPix(iobj, (slim_opaque*)&bind, &bind_pix);
	TDOMObj_Unlocate(in_class, self);
	entry = TDOMBind_LocateEntry(bind, bind_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
	entry->fNode.fTreePix = in_pix;
	TDOMBind_UnlocateEntry(bind, bind_pix);
}

void
TDOMObj_SetWindowPix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_SetWindowPix(iobj, in_pix);
	TDOMObj_Unlocate(in_class, self);
}

slim_int
TDOMObj_GetInterface(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_int iftype;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iftype = iTDOMObj_GetInterface(iobj);
	TDOMObj_Unlocate(in_class, self);
	return iftype;
}

TDOMBind *
TDOMObj_GetBind(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	TDOMBind *bind;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	if (iTDOMObj_CheckGetBind(iobj)) {
		bind = iTDOMObj_GetBind(iobj);
	} else {
		SLIM_ASSERT(iobj->fValue.uBase.fType == JS_PRM_USERDATA);
		bind = sii_reint_cast(TDOMBind *, iobj->fValue.uUserData.fUserData2);
	}
	TDOMObj_Unlocate(in_class, self);
	return bind;
}

void
TDOMObj_SetObjectValue(TScriptEngineClass *in_class, TDOMObj self, slim_handle in_value)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iobj->fObjectValue = in_value;
	TDOMObj_Unlocate(in_class, self);
}

slim_handle
TDOMObj_GetObjectValue(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_handle ret;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	ret = iobj->fObjectValue;
	TDOMObj_Unlocate(in_class, self);
	return ret;
}

#ifdef SLIM_CONFIG_USE_WEBGL
slim_handle
TDOMObj_GetWebGLObjectValue(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_handle ret;
	
	iobj = TDOMObj_Locate(in_class, self);
	ret = iobj->fGLValue;
	TDOMObj_Unlocate(in_class, self);
	return ret;
}
void
TDOMObj_SetWebGLObjectValue(TScriptEngineClass *in_class, TDOMObj self, slim_handle in_value)
{
	iTDOMObj *iobj;

	iobj = TDOMObj_Locate(in_class, self);
	iobj->fGLValue = in_value;
	TDOMObj_Unlocate(in_class, self);
}
#endif  /*SLIM_CONFIG_USE_WEBGL*/
void
TDOMObj_GetBindAndInterface(TScriptEngineClass *in_class, TDOMObj self, TDOMBind **out_bind, slim_int *out_iftype)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_GetBindAndInterface(iobj, (slim_opaque*)out_bind, out_iftype);
	TDOMObj_Unlocate(in_class, self);
}

void
TDOMObj_GetBindAndBindPix(TScriptEngineClass *in_class, TDOMObj self, TDOMBind **out_bind, slim_pix *out_pix)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_GetBindAndBindPix(iobj, (slim_opaque*)out_bind, out_pix);
	TDOMObj_Unlocate(in_class, self);
}

slim_pix
TDOMObj_GetBindPix(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_pix pix = slim_pix_nil;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	pix = iTDOMObj_GetBindPix(iobj);
	TDOMObj_Unlocate(in_class, self);
	return pix;
}

slim_pix
TDOMObj_GetTreePix(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj, *iobj2;
	TDOMBind *bind;
	slim_pix pix = slim_pix_nil, bind_pix, bind_pix2;
	TDOMBindEntry *entry, *entry2;

	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iTDOMObj_GetBindAndBindPix(iobj, (slim_opaque*)&bind, &bind_pix);
	TDOMObj_Unlocate(in_class, self);
	entry = TDOMBind_LocateEntry(bind, bind_pix);
	if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE) {
		pix = entry->fNode.fTreePix;
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_STYLE) {
		iobj2 = TDOMObj_Locate(in_class, entry->fStyle.fNodeObj);
		bind_pix2 = iTDOMObj_GetBindPix(iobj2);
		TDOMObj_Unlocate(in_class, entry->fStyle.fNodeObj);
		entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
		SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
		pix = entry2->fNode.fTreePix;
		TDOMBind_UnlocateEntry(bind, bind_pix2);
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST) {
		iobj2 = TDOMObj_Locate(in_class, entry->fSimpleObj.fParent);
		bind_pix2 = iTDOMObj_GetBindPix(iobj2);
		TDOMObj_Unlocate(in_class, entry->fSimpleObj.fParent);
		entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
		SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
		pix = entry2->fNode.fTreePix;
		TDOMBind_UnlocateEntry(bind, bind_pix2);
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST) {
		iobj2 = TDOMObj_Locate(in_class, entry->fComplexObj.fParent);
		bind_pix2 = iTDOMObj_GetBindPix(iobj2);
		TDOMObj_Unlocate(in_class, entry->fComplexObj.fParent);
		entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
		SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
		pix = entry2->fNode.fTreePix;
		TDOMBind_UnlocateEntry(bind, bind_pix2);
	} else {
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		if (!TDOMObj_IsNil(entry->fAttrNode.fNodeObj)) {
			iobj2 = TDOMObj_Locate(in_class, entry->fAttrNode.fNodeObj);
			bind_pix2 = iTDOMObj_GetBindPix(iobj2);
			TDOMObj_Unlocate(in_class, entry->fAttrNode.fNodeObj);
			entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
			SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
			pix = entry2->fNode.fTreePix;
			TDOMBind_UnlocateEntry(bind, bind_pix2);
		} else {
			pix = slim_pix_nil;
		}
	}
	TDOMBind_UnlocateEntry(bind, bind_pix);
	return pix;
}

slim_bool
TDOMObj_GetNetDocPix(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc, slim_pix *out_pix)
{
	iTDOMObj *iobj, *iobj2;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix bind_pix, bind_pix2, window_pix, pix;
	TDOMBindEntry *entry, *entry2;
	TNetDoc *netdoc;

	iobj = TDOMObj_Locate(in_class, self);
	if (!iTDOMObj_IsDOMObjX(iobj)) {
		TDOMObj_Unlocate(in_class, self);
		return slim_false;
	}
	iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, (slim_opaque*)&bind, &bind_pix, &window_pix);
	TDOMObj_Unlocate(in_class, self);
	bind_class = TScriptEngineClass_GetBindClass(in_class);
	netdoc = DOMBind_WindowValidNetDoc(bind_class, window_pix);
	if (!netdoc)
		return slim_false;
	entry = TDOMBind_LocateEntry(bind, bind_pix);
	if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE) {
		pix = entry->fNode.fTreePix;
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_STYLE) {
		iobj2 = TDOMObj_Locate(in_class, entry->fStyle.fNodeObj);
		bind_pix2 = iTDOMObj_GetBindPix(iobj2);
		TDOMObj_Unlocate(in_class, entry->fStyle.fNodeObj);
		entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
		SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
		pix = entry2->fNode.fTreePix;
		TDOMBind_UnlocateEntry(bind, bind_pix2);
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST ||
			   entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT) {
		iobj2 = TDOMObj_Locate(in_class, entry->fSimpleObj.fParent);
		bind_pix2 = iTDOMObj_GetBindPix(iobj2);
		TDOMObj_Unlocate(in_class, entry->fSimpleObj.fParent);
		entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
		SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
		pix = entry2->fNode.fTreePix;
		TDOMBind_UnlocateEntry(bind, bind_pix2);
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST) {
		iobj2 = TDOMObj_Locate(in_class, entry->fComplexObj.fParent);
		bind_pix2 = iTDOMObj_GetBindPix(iobj2);
		TDOMObj_Unlocate(in_class, entry->fComplexObj.fParent);
		entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
		SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
		pix = entry2->fNode.fTreePix;
		TDOMBind_UnlocateEntry(bind, bind_pix2);
	} else {
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
		if (!TDOMObj_IsNil(entry->fAttrNode.fNodeObj)) {
			iobj2 = TDOMObj_Locate(in_class, entry->fAttrNode.fNodeObj);
			bind_pix2 = iTDOMObj_GetBindPix(iobj2);
			TDOMObj_Unlocate(in_class, entry->fAttrNode.fNodeObj);
			entry2 = TDOMBind_LocateEntry(bind, bind_pix2);
			SLIM_ASSERT(entry2->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
			pix = entry2->fNode.fTreePix;
			TDOMBind_UnlocateEntry(bind, bind_pix2);
		} else {
			pix = slim_pix_nil;
		}
	}
	TDOMBind_UnlocateEntry(bind, bind_pix);
	*out_netdoc = netdoc;
	*out_pix = pix;
	return slim_true;
}

slim_bool
TDOMObj_GetNetDoc(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TNetDoc *netdoc;

	iobj = TDOMObj_Locate(in_class, self);
	if (!iTDOMObj_IsDOMObjX(iobj)) {
		TDOMObj_Unlocate(in_class, self);
		return slim_false;
	}
	window_pix = iTDOMObj_GetWindowPix(iobj);
	TDOMObj_Unlocate(in_class, self);
	bind_class = TScriptEngineClass_GetBindClass(in_class);
	netdoc = DOMBind_WindowValidNetDoc(bind_class, window_pix);
	if (!netdoc)
		return slim_false;
	*out_netdoc = netdoc;
	return slim_true;
}

slim_bool
TDOMObj_GetNodePix(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc, slim_pix *out_pix, TDOMBindClass **out_bind_class, slim_int *out_iftype)
{
	iTDOMObj *iobj;

	iobj = TDOMObj_Locate(in_class, self);
	if (!iTDOMObj_IsDOMObjX(iobj)) {
		TDOMObj_Unlocate(in_class, self);
		return slim_false;
	}
	*out_iftype = iTDOMObj_GetInterface(iobj);
	TDOMObj_Unlocate(in_class, self);
	*out_bind_class = TScriptEngineClass_GetBindClass(in_class);
	if (!DOMBind_IsInherit(*out_bind_class, SLIM_DOM1_IF_Node, *out_iftype))
		return slim_false;
	if (!TDOMObj_GetNetDocPix(in_class, self, out_netdoc, out_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TDOMObj_GetNodeOrDocumentFragmentPix(TScriptEngineClass *in_engine_class, TDOMObj in_obj,
	TNetDoc **out_netdoc, slim_pix *out_start_pix, slim_pix *out_end_pix, slim_int *out_iftype)
{
	TDOMBindClass *bind_class;
	slim_int iftype;
	TPageOutline *outline;
	slim_pix tree_pix;

	if (!TDOMObj_GetNodePix(in_engine_class, in_obj, out_netdoc, &tree_pix, &bind_class, &iftype))
		return slim_false;
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype))
		return slim_false;
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentFragment, iftype)) {
		/* DocumentFragment interface */
		outline = TNetDoc_PageOutline(*out_netdoc);
		*out_start_pix = TPageOutline_FirstChild(outline, tree_pix);
		*out_end_pix = TPageOutline_LastChild(outline, tree_pix);
		*out_iftype = iftype;
		/* *out_start_pix and *out_end_pix may be slim_pix_nil */
	} else {
		/* Other Node interface */
		*out_start_pix = *out_end_pix = tree_pix;
		*out_iftype = iftype;
	}
	return slim_true;
}

slim_pix
TDOMObj_GetDepotInputPix(TScriptEngine in_engine, TDOMObj self, TPageDepot** out_depot)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix, depot_pix;
	THTMLBox *box;
	TScriptEngineClass *engine_class;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetNetDocPix(engine_class, self, &netdoc, &pix);
	*out_depot = TNetDoc_PageDepot(netdoc);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		return slim_pix_nil;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, pix);
	if (TOutlineItem_IsHTMLElement((TOutlineItem *)box)){
		depot_pix = box->uInputElement.fPageInput;
	} else {
		depot_pix = slim_pix_nil;
	}
	TPageOutline_UnlocateItem(outline, pix);
	return depot_pix;
}

slim_int
TDOMObj_GetDepotInputPix2(TScriptEngineClass *in_engine_class, TDOMObj self, TPageDepot** out_depot, slim_pix *out_pix)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix;
	THTMLBox *box;

	TDOMObj_GetNetDocPix(in_engine_class, self, &netdoc, &pix);
	*out_depot = TNetDoc_PageDepot(netdoc);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		return SLIM_E_WOULDBLOCK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, pix);
	if (TOutlineItem_IsHTMLElement((TOutlineItem *)box)){
		*out_pix = box->uInputElement.fPageInput;
	} else {
		*out_pix = slim_pix_nil;
	}
	TPageOutline_UnlocateItem(outline, pix);
	return SLIM_E_OK;
}

slim_pix
TDOMObj_GetDepotOutputPix(TScriptEngine in_engine, TDOMObj self, TPageDepot** out_depot)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix, depot_pix;
	THTMLBox *box;
	TScriptEngineClass *engine_class;
	
	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetNetDocPix(engine_class, self, &netdoc, &pix);
	*out_depot = TNetDoc_PageDepot(netdoc);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		return slim_pix_nil;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, pix);
	if (TOutlineItem_IsHTMLElement((TOutlineItem *)box)){
		depot_pix = box->uOutputElement.fPageOutput;
	} else {
		depot_pix = slim_pix_nil;
	}
	TPageOutline_UnlocateItem(outline, pix);
	return depot_pix;
}

slim_pix
TDOMObj_GetDepotProgPix(TScriptEngine in_engine, TDOMObj self, TPageDepot** out_depot)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix, depot_pix;
	THTMLBox *box;
	TScriptEngineClass *engine_class;

	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_GetNetDocPix(engine_class, self, &netdoc, &pix);
	*out_depot = TNetDoc_PageDepot(netdoc);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		return slim_pix_nil;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, pix);
	if (TOutlineItem_IsHTMLElement((TOutlineItem *)box)){
		depot_pix = box->uProgElement.fPageProg;
	} else {
		depot_pix = slim_pix_nil;
	}
	TPageOutline_UnlocateItem(outline, pix);
	return depot_pix;
}

slim_int
TDOMObj_GetDepotOutputPix2(TScriptEngineClass *in_engine_class, TDOMObj self, TPageDepot** out_depot, slim_pix *out_pix)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix pix;
	THTMLBox *box;
	
	TDOMObj_GetNetDocPix(in_engine_class, self, &netdoc, &pix);
	*out_depot = TNetDoc_PageDepot(netdoc);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		return SLIM_E_WOULDBLOCK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, pix);
	if (TOutlineItem_IsHTMLElement((TOutlineItem *)box)){
		*out_pix = box->uOutputElement.fPageOutput;
	} else {
		*out_pix = slim_pix_nil;
	}
	TPageOutline_UnlocateItem(outline, pix);
	return SLIM_E_OK;
}

slim_int
TDOMObj_GetElementPix2(TScriptEngine in_engine, TDOMObj self, TPageEditor** out_editor, slim_pix *out_element_pix)
{
	TNetDoc *netdoc;
	TBrowserPane *pane;
	TPageOutline *outline;
	slim_pix pix;
	TOutlineItem *item;
	TScriptEngineClass *engine_class;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, self, &netdoc, &pix)) {
		*out_editor = slim_nil;
		*out_element_pix = slim_pix_nil;
		return SLIM_E_OK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	pane = TNetDoc_BrowserPane(netdoc);
	if (!pane) {
		*out_editor = slim_nil;
		*out_element_pix = slim_pix_nil;
		return SLIM_E_OK;
	}
	*out_editor = TBrowserPane_PageEditor(pane);
	item = TPageOutline_LocateItem(outline, pix);
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT)
		*out_element_pix = item->uElement.fEditorElement;
	else if (TPageOutline_Root(outline) == pix)
		*out_element_pix = TPageEditor_ElementRoot(*out_editor);
	else
		*out_element_pix = slim_pix_nil;
	TPageOutline_UnlocateItem(outline, pix);
	if (DOMUtil_IsWaitForEditor(netdoc, pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}
	return SLIM_E_OK;
}

slim_pix
TDOMObj_GetWindowPix(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_pix pix = slim_pix_nil;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	pix = iTDOMObj_GetWindowPix(iobj);
	TDOMObj_Unlocate(in_class, self);
	return pix;
}

slim_bool
TDOMObj_GetPane(TScriptEngineClass *in_class, TDOMObj self, TBrowserPane **out_pane)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBindWindow *window;
	TBrowserPane *pane;
	slim_bool deleted;

	bind_class = TScriptEngineClass_GetBindClass(in_class);
	iobj = TDOMObj_Locate(in_class, self);
	if (!iTDOMObj_IsDOMObjX(iobj) && !iTDOMObj_IsProtoObj(iobj) && !iTDOMObj_IsRedirectObj(iobj)) {
		TDOMObj_Unlocate(in_class, self);
		return slim_false;
	}
	window_pix = iTDOMObj_GetWindowPix(iobj);
	window = DOMBind_LocateItem(bind_class, window_pix);
	deleted = TDOMBindWindow_IsDeleted(window);
	pane = window->fPane;
	DOMBind_UnlocateItem(bind_class, window_pix);
	TDOMObj_Unlocate(in_class, self);
	if (deleted) {
		return slim_false;
	}
	*out_pane = pane;
	return slim_true;
}

static slim_bool
DOMUtil_IsPaneWaitingReplyProc(TBrowserCommand *self, slim_opaque in_pane)
{
	return (self->fCommandID == SLIM_BRCOMMAND_QUERY_SETLOCATION &&
		self->u.SetLocation.fBrowserPane == (TBrowserPane*)in_pane);
}

slim_bool
DOMUtil_IsPaneWaitingReply(TBrowserPane *in_pane)
{
	TBrowser *browser = TBrowserPane_Browser(in_pane);
	TBRCmdMatchParam param;
	
	TBRCmdMatchParam_InitCallback(&param, DOMUtil_IsPaneWaitingReplyProc, (slim_opaque)in_pane);
	return TBrowserCommandQueue_Find(&browser->fCommandQueue, &param) != slim_pix_nil;
}

slim_int
TDOMObj_GetPane2(TScriptEngineClass *in_engine_class, TDOMObj self, TBrowserPane **out_pane, slim_bool *out_deleted)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBindWindow *window;
	slim_bool deleted;
	TBrowserPane *pane;

	bind_class = TScriptEngineClass_GetBindClass(in_engine_class);
	iobj = TDOMObj_Locate(in_engine_class, self);
	window_pix = iTDOMObj_GetWindowPix(iobj);
	window = DOMBind_LocateItem(bind_class, window_pix);
	deleted = TDOMBindWindow_IsDeleted(window);
	pane = window->fPane;
	DOMBind_UnlocateItem(bind_class, window_pix);
	TDOMObj_Unlocate(in_engine_class, self);
	if (out_deleted)
		*out_deleted = deleted;
	if (deleted)
		return SLIM_E_GENERIC;
	if (TBrowserPane_IsStarted(pane)) {
		*out_pane = pane;
		return SLIM_E_OK;
	} else if (pane->fNextContent || DOMUtil_IsPaneWaitingReply(pane)) {
		return SLIM_E_WOULDBLOCK;
	} else {
		return SLIM_E_GENERIC;
	}
}

slim_bool
TDOMObj_GetPane3(TScriptEngineClass *in_class, TDOMObj self, TBrowserPane **out_pane)
{
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBindWindow *window;
	slim_bool deleted;
	TBrowserPane *pane;

	bind_class = TScriptEngineClass_GetBindClass(in_class);
	iobj = TDOMObj_Locate(in_class, self);
	window_pix = iTDOMObj_GetWindowPix(iobj);
	window = DOMBind_LocateItem(bind_class, window_pix);
	deleted = TDOMBindWindow_IsDeleted(window);
	pane = window->fPane;
	DOMBind_UnlocateItem(bind_class, window_pix);
	TDOMObj_Unlocate(in_class, self);
	if (deleted) {
		return slim_false;
	}
	*out_pane = pane;
	return slim_true;
}

TURLString
TDOMObj_GetURL(TScriptEngineClass *in_class, TDOMObj self)
{
	TBrowserPane *pane;
	if (TDOMObj_GetPane(in_class, self, &pane) && pane->fContent) {
		return TContent_URL(pane->fContent);
	}
	return slim_nil;
}

TURLString
TDOMObj_GetLocation(TScriptEngineClass *in_class, TDOMObj self)
{
	TBrowserPane *pane;
	if (TDOMObj_GetPane(in_class, self, &pane) && 
		pane->fContent && !(TContent_By(pane->fContent) & SLIM_CONTENT_BY_DOCWRITE)) {
		return TContent_URL(pane->fContent);
	}
	return slim_nil;
}

TString
TDOMObj_GetFragment(TScriptEngineClass *in_class, TDOMObj self)
{
	TBrowserPane *pane;
	if (TDOMObj_GetPane(in_class, self, &pane) && pane->fContent) {
		return TContent_Fragment(pane->fContent);
	}
	return slim_nil;
}

void
TDOMBindEntry_Tidy(TDOMBindEntry *self, TDOMBind *in_bind)
{
	TScriptEngineClass *engine_class;
	engine_class = TDOMBind_ScriptEngineClass(in_bind);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBindEntry_Tidy(self=0x%08X, in_bind=0x%08X)", self, in_bind));
    SLIM_DP(("\t self->fBase.fType=%d", self->fBase.fType));
#endif
	switch(self->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		if (self->fBase.fObj) {
			slim_pix pix;
			pix = self->fSimpleList.fFirstItem;
			while (pix) {
				slim_pix next;
				TDOMBindListItem *item;
				item = TDOMBind_LocateListItem(in_bind, pix);
				next = item->fNext;
				TDOMBind_UnlocateListItem(in_bind, pix);
				TDOMBind_RemoveListItem(in_bind, pix);
				pix = next;
			}
			self->fSimpleList.fFirstItem = self->fSimpleList.fLastItem = slim_pix_nil;
			self->fSimpleList.fRecentItem.fItem = slim_pix_nil;
			self->fSimpleList.fRecentItem.fNth = SLIM_DOM_RECENT_ITEM_UNKNOWN;
		}
		if (self->fBase.fType == SLIM_DOM_BIND_TYPE_TAGNAME_LIST) {
			if (self->fTagNameList.fNamespaceURI)
				TFixedString_Delete(self->fTagNameList.fNamespaceURI);
			self->fTagNameList.fNamespaceURI = slim_nil;
			if (self->fTagNameList.fLocalName)
				TFixedString_Delete(self->fTagNameList.fLocalName);
			self->fTagNameList.fLocalName = slim_nil;
		} else if (self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST) {
			if (self->fComplexList.fArg)
				TFixedString_Delete(self->fComplexList.fArg);
			self->fComplexList.fArg = slim_nil;
		}
		break;
	case SLIM_DOM_BIND_TYPE_METHOD:
	case SLIM_DOM_BIND_TYPE_CLASS:
	case SLIM_DOM_BIND_TYPE_PROTO:
		if (self->fBase.fObj) {
			TDOMObj_GCUnlock(engine_class, self->fBase.fObj);
		}
		break;
	case SLIM_DOM_BIND_TYPE_ATTR_NODE:
		if (self->fAttrNode.fURI)
			TFixedString_Delete(self->fAttrNode.fURI);
		if (self->fAttrNode.fPrefix)
			TFixedString_Delete(self->fAttrNode.fPrefix);
		if (self->fAttrNode.fLocalName)
			TFixedString_Delete(self->fAttrNode.fLocalName);
		if (self->fAttrNode.fValue)
			TDOMString_Delete(self->fAttrNode.fValue);
		self->fAttrNode.fURI = slim_nil;
		self->fAttrNode.fPrefix = slim_nil;
		self->fAttrNode.fLocalName = slim_nil;
		self->fAttrNode.fValue = slim_nil;
		break;
	case SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT:
		if (self->fComplexObj.fArg)
			TFixedString_Delete(self->fComplexObj.fArg);
		self->fComplexObj.fArg = slim_nil;
		break;
	case SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT:
		if ( self->fIndexedObj.fIndex != slim_nil ) {
			TString_Delete( self->fIndexedObj.fIndex );
		}
		break;
	}

	self->fBase.fObj = TDOMObj_Nil;
}

slim_bool
TDOMBind_Initialize(TDOMBind *self, TDOMBindClass *in_class, TScriptEngineClass *in_engine_class,
					TScriptEngineContext in_context, TContentParserStore *in_parser, TPageDepotScriptEngine *in_page_depot_script_engine)
{
	slim_bool result;
	TContent content;
	TURLString url, domain;
	slim_int err;

	self->fBindFlag = SLIM_FLAG_NONE;
	self->fClass = in_class;
	self->fScriptEngineClass = in_engine_class;
	self->fScriptEngineContext = in_context;
	self->fPageDepotScriptEngine = in_page_depot_script_engine;
	if (!TDOMBindHash_Initialize(&self->fBindHash, &self->fVarBag))
		return slim_false;
	/* same origin policy */
	self->fSOPURL = slim_nil;
	self->fOriginalSOPURL = slim_nil;
	content = in_parser->uContentParser.fContent;
	if (content) {
		url = TContent_URL(content);
		if (TURLString_IsAboutBlank(url)) {
			/* Need not to be canonicalized. */
			self->fBindFlag |= SLIM_DOM_BIND_FLAG_ABOUT_BLANK;
			self->fSOPURL = URLString_NewUS(url);
			self->fOriginalSOPURL = URLString_NewUS(url);
		} else {
			SLIM_FROM_PUSH(SLIM_BROWSER_FROM_DOM);
			err = TURLString_MakeCanonicalRootURL(url, TBrowser_URLSchemeInfoClass(in_class->fBrowser), &domain);
			SLIM_FROM_POP();
			if (err == SLIM_E_NOMEM) {
				return slim_false;
			}
			SLIM_ASSERT(err == SLIM_E_OK);
			self->fSOPURL = domain;
			self->fOriginalSOPURL = URLString_NewUS(url);
		}
		SLIM_ASSERT(self->fOriginalSOPURL != slim_nil && self->fSOPURL != slim_nil); /* Ugh!: We assume that URLString_NewUS() doesn't return slim_nil, but it depends URLString_NewUS() implementation. */
	}
	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_DOM);
	result = TDOMVarBag_Initialize(&self->fVarBag);
	SLIM_FROM_POP();
	if (!result) {
		if (self->fSOPURL)
			TURLString_Delete(self->fSOPURL);
		if (self->fOriginalSOPURL)
			TURLString_Delete(self->fOriginalSOPURL);
		return slim_false;
	}
	self->fSelfWindowPix = slim_pix_nil;
	result = slim_true;
	self->fEmptyDOMString = DOMString_NewSS(slim_nil, 0);
	if (self->fEmptyDOMString != slim_nil) {
		self->fLocalParamRoot = TBrowser_NewLocalParamRoot(in_class->fBrowser);
		if(self->fLocalParamRoot != slim_pix_nil) {
			self->fProgressEntryList = DOMBind_NewItem(in_class, 1);
			if (self->fProgressEntryList == slim_pix_nil) {
				TBrowser_DeleteLocalParamRoot(in_class->fBrowser, self->fLocalParamRoot);
				TDOMString_Delete(self->fEmptyDOMString);
				result = slim_false;
			}
		} else {
			TDOMString_Delete(self->fEmptyDOMString);
			result = slim_false;
		}
	} else {
		result = slim_false;
	}
	if (!result) {
		if (self->fSOPURL != slim_nil) {
			TURLString_Delete(self->fSOPURL);
		}
		if (self->fOriginalSOPURL != slim_nil) {
			TURLString_Delete(self->fOriginalSOPURL);
		}
		TDOMVarBag_Finalize(&self->fVarBag);
		return slim_false;
	}
	self->fLastProgressEntryPix = slim_pix_nil;
	/* clear bind */
	self->fSelfPane = slim_nil;

	self->fXMLHttpReqProtoObj = TDOMObj_Nil;
#ifdef SLIM_CONFIG_DOM_DEBUG	
	self->fDebugPrint = TDOMObj_Nil;
#endif	
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DOM_DP(self, ("==== DOM binding Initialize ===="));
	SLIM_DOM_NOTIFY(self, SLIM_DOM_NOTIFY_INITIALIZE, 0, 0);
#endif
	
	/* callback to external */
	if (in_class->fInitFinNotifyProc)
		in_class->fInitFinNotifyProc(self, slim_true /* initialize */, in_class->fInitFinNotifyAux);
	return slim_true;
}

static void
TDOMBind_EmptyHashX(TDOMBind *self, TDOMBindHashX *in_hash)
{
	slim_pix pix;
	slim_int i;

	for (i = 0; i < in_hash->fSize; i++) {
		pix = in_hash->fTable[i];
		while (pix) {
			TDOMBindEntry *entry;
			slim_pix next;
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			switch (entry->fBase.fType) {
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
			case SLIM_DOM_BIND_TYPE_CRYPTO_OBJECT:
				TDOMBindCryptoObjEntry_Delete(&entry->fCryptoObj, self);
				break;
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
			case SLIM_DOM_BIND_TYPE_EXTERNAL_OBJECT:
				TDOMBindExternalObjEntry_Delete(&entry->fExternalObj, self);
				break;
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
			case SLIM_DOM_BIND_TYPE_METHOD:
				break;
#ifdef SLIM_CONFIG_USE_CANVAS
			case SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT:
				TDOMBindCanvasGradientObjEntry_Delete(&entry->fCanvasGradientObj, self);
				break;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_GEOLOCATION
			case SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT:
				TDOMBindGeolocationObjEntry_Delete(&entry->fGeolocationObj, self);
				break;
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
			case SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT:
			case SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT:
				TDOMBindWebStorageObjEntry_Delete(&entry->fWebStorageObj, self);
				break;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
			case SLIM_DOM_BIND_TYPE_REDIRECT:
				TDOMObj_ResetBindAndBindPix(self->fScriptEngineClass, entry->fBase.fObj);
				break;
			case SLIM_DOM_BIND_TYPE_WINDOW_OBJECT:
				TDOMObj_SetDOMDormantClass(self->fScriptEngineClass, entry->fBase.fObj,slim_true);
				break;
#ifdef SLIM_CONFIG_USE_WEBGL
			case SLIM_DOM_BIND_TYPE_TYPEDARRAYS_OBJECT:
				DOMUtil_TypedArray_Destructor(&entry->fTypedArraysObj, self);
				break;
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
			case SLIM_DOM_BIND_TYPE_WEBGL_OBJECT:
				DOMUtil_WebGLObj_Destructor(&entry->fWebGLObj, self);
				break;
#endif
			case SLIM_DOM_BIND_TYPE_CLASS:
				break;
			default:
				TDOMObj_SetDOMDormantClass(self->fScriptEngineClass, entry->fBase.fObj,slim_false);
				break;
			}
			TDOMBindEntry_Tidy(entry, self);
			TDOMBind_UnlockEntry(self, pix);
			TDOMBind_RemoveEntry(self, pix);
			pix = next;
		}
	}
}

void
TDOMBind_Finalize(TDOMBind *self)
{
	/* clean up binding information */
	TDOMBindHash *hash = &self->fBindHash;
	TDOMVarBag *varbag = &self->fVarBag;

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DOM_DP(self, ("==== DOM binding Finalize ===="));
#endif

	SLIM_ASSERT(!TDOMBind_IsWaitForDialog(self));
	SLIM_ASSERT(!TDOMBind_IsReturnFromAlertDialog(self));
	SLIM_ASSERT(!TDOMBind_IsReturnFromConfirmDialog(self));
	SLIM_ASSERT(!TDOMBind_IsReturnFromPromptDialog(self));
	
#ifdef SLIM_CONFIG_USE_HBBTV
	TSpecList_MakeEmpty(&self->fSelfPane->fMappedApps);
#endif

	TDOMBind_EmptyHashX(self, &self->fBindHash.fHashMain);
	TDOMBind_EmptyHashX(self, &self->fBindHash.fHashNotifiedReset);
	TDOMBind_EmptyHashX(self, &self->fBindHash.fHashNotifiedChainUnchain);

	SLIM_ASSERT(DOMBind_FirstChild(self->fClass, self->fProgressEntryList) == slim_pix_nil);
	DOMBind_RemoveItem(self->fClass, self->fProgressEntryList);
	TDOMBind_ClearLocalParams(self);
	TBrowser_DeleteLocalParamRoot(self->fClass->fBrowser, self->fLocalParamRoot);

	if (self->fXMLHttpReqProtoObj)
		TDOMObj_GCUnlock(self->fScriptEngineClass, self->fXMLHttpReqProtoObj);
#ifdef SLIM_CONFIG_DOM_DEBUG
	if (self->fDebugPrint)
		TDOMObj_GCUnlock(self->fScriptEngineClass, self->fDebugPrint);
	
#endif
	SLIM_ASSERT(TDOMVarBag_IsEmpty(varbag));
	if (self->fEmptyDOMString)
		TDOMString_Delete(self->fEmptyDOMString);
	if (self->fSOPURL)
		TURLString_Delete(self->fSOPURL);
	if (self->fOriginalSOPURL)
		TURLString_Delete(self->fOriginalSOPURL);
	
	TDOMBindHash_Finalize(hash);
	TDOMVarBag_Finalize(varbag);
	SLIM_DOM_NOTIFY(self, SLIM_DOM_NOTIFY_FINALIZE, 0, 0);
	
	if (self->fSelfWindowPix != slim_pix_nil) {
		DOMBind_DeleteDOMBindWindow(self->fClass, self->fSelfWindowPix);
		self->fSelfWindowPix = slim_pix_nil;
	}

	/* callback to external */
	if (self->fClass->fInitFinNotifyProc)
		self->fClass->fInitFinNotifyProc(self, slim_false /* finalize */, self->fClass->fInitFinNotifyAux);
	
	/* clear bind */
	self->fSelfPane = slim_nil;
}

#ifdef SLIM_CONFIG_DOM_DEBUG
void
TDOMBindEntry_DebugDump(TDOMBindEntry *self, TDOMBind *in_bind)
{
	iTDOMObj *iobj;
	slim_char *s;
	TScriptEngineClass *engine_class;
	TDOMMethodInfo *m_info;
	TDOMAttrInfo *a_info;
	TDOMModuleEntry *m_entry;
	slim_int iftype;
	sii_uc_split_ss name_ss;
	slim_split_ss id_ss;
	engine_class = TDOMBind_ScriptEngineClass(in_bind);

	/* check validity of DOM obj. in case if other window Binding object and other window is no more valid */
	if (!TDOMObj_IsDOMObj(engine_class, self->fBase.fObj))
		return;
	iobj = TDOMObj_Lock(engine_class, self->fBase.fObj);
	switch (self->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_METHOD:
		SLIM_DOM_DP(in_bind, ("METHOD    Obj = %x, method = %s", self->fBase.fObj, self->fMethod.fMethodName));
		break;
	case SLIM_DOM_BIND_TYPE_CLASS:
		SLIM_DOM_DP(in_bind, ("CLASS     Class = %s", DOMBind_GetIFName(in_bind->fClass, self->fClass.fIFType)));
		break;
	case SLIM_DOM_BIND_TYPE_PROTO:
		SLIM_DOM_DP(in_bind, ("PROTO     Proto = %s", DOMBind_GetIFName(in_bind->fClass, self->fProto.fIFType)));
		break;
	case SLIM_DOM_BIND_TYPE_ATTR_NODE:
		SLIM_DOM_DPW(in_bind, ("ATTR NODE "));
		if (self->fBase.fFlag & SLIM_DOM_BIND_FLAG_READONLY) {
			SLIM_DOM_DPW(in_bind, ("(RO) "));
		} else {
			SLIM_DOM_DPW(in_bind, ("(RW) "));
		}
		SLIM_DOM_DPW(in_bind, ("Obj = %x, class = %s, NodeObj = %x, type = ",
							self->fBase.fObj, DOMBind_GetIFName(in_bind->fClass, iTDOMObj_GetInterface(iobj)),
							self->fAttrNode.fNodeObj));
		{
			slim_pix pix;
			TOutlineItem *item;
			TNetDoc *netdoc;
			TPageOutline *outline;
			if (TDOMObj_IsNil(self->fAttrNode.fNodeObj)) {
				SLIM_DOM_DPW(in_bind, ("ELEMENT, null"));
			} else if (TDOMObj_GetNetDocPix(engine_class, self->fAttrNode.fNodeObj, &netdoc, &pix) &&
				(TPageOutline_ContentStringLen(TNetDoc_PageOutline(netdoc)) > 0)) {
				outline = TNetDoc_PageOutline(netdoc);
				item = TPageOutline_LocateItem(outline, pix);
				if(TOutlineItem_IsHTMLElement(item)){
					if(TOutlineNameID_Lock(&item->uElement.fNameID, slim_true, &id_ss)){
						SLIM_DOM_DPW(in_bind, ("ELEMENT, %s", id_ss.s));
						TOutlineNameID_Unlock(&item->uElement.fNameID, slim_true);
					}
				}
				TPageOutline_UnlocateItem(outline, pix);
			} else {
				SLIM_DOM_DPW(in_bind, ("window is no more valid"));
			}
			if (self->fAttrNode.fURI) {
				s = TFixedString_Lock(self->fAttrNode.fURI);
				SLIM_DOM_DPW(in_bind, (", uri = %s", s));
				TFixedString_Unlock(self->fAttrNode.fURI);
			}
			if (self->fAttrNode.fPrefix) {
				s = TFixedString_Lock(self->fAttrNode.fPrefix);
				SLIM_DOM_DPW(in_bind, (", prefix = %s", s));
				TFixedString_Unlock(self->fAttrNode.fPrefix);
			}
			s = TFixedString_Lock(self->fAttrNode.fLocalName);
			SLIM_DOM_DPW(in_bind, (", attr = %s", s));
			TFixedString_Unlock(self->fAttrNode.fLocalName);
			s = TDOMString_Lock(self->fAttrNode.fValue);
			SLIM_DOM_DP(in_bind, (", value = %s", s));
			TDOMString_Unlock(self->fAttrNode.fValue);
		}
		break;
	case SLIM_DOM_BIND_TYPE_NODE:
		SLIM_DOM_DPW(in_bind, ("NODE      "));
		if (self->fBase.fFlag & SLIM_DOM_BIND_FLAG_READONLY) {
			SLIM_DOM_DPW(in_bind, ("(RO) "));
		} else {
			SLIM_DOM_DPW(in_bind, ("(RW) "));
		}
		SLIM_DOM_DPW(in_bind, ("Obj = %x, class = %s, DOM tree pix = %x, type = ",
							self->fBase.fObj, DOMBind_GetIFName(in_bind->fClass, iTDOMObj_GetInterface(iobj)),
							self->fNode.fTreePix));
		if (self->fNode.fTreePix) {
			slim_pix pix = self->fNode.fTreePix;
			TOutlineItem *item;
			TNetDoc *netdoc;
			TPageOutline *outline;
			slim_char *ss;
			TString str;
			if (TDOMObj_GetNetDoc(engine_class, self->fBase.fObj, &netdoc) && 
				(TPageOutline_ContentStringLen(TNetDoc_PageOutline(netdoc)) > 0)) {
				outline = TNetDoc_PageOutline(netdoc);
				item = TPageOutline_LockItem(outline, pix);
				switch (item->uObject.fType->fID) {
				case SLIM_OUTLINE_TYPEID_ROOT:
					SLIM_DOM_DPW(in_bind, ("ROOT"));
					break;
				case SLIM_OUTLINE_TYPEID_ELEMENT:
					if(TOutlineNameID_Lock(&item->uElement.fNameID, slim_true, &id_ss)){
						SLIM_DOM_DPW(in_bind, ("ELEMENT, %s", id_ss.s));
						TOutlineNameID_Unlock(&item->uElement.fNameID, slim_true);
					}
					if (item->uElement.fAttrPix) {
						str = TPageOutline_AttributesToString(outline, item->uElement.fAttrPix);
						ss = TString_Lock(str);
						SLIM_DOM_DPW(in_bind, (", attr = %s", ss));
						TString_Unlock(str);
						TString_Delete(str);
					}
					break;
				case SLIM_OUTLINE_TYPEID_TEXT:
					SLIM_DOM_DPW(in_bind, ("TEXT"));
					s = TPageOutline_LockContentString(outline, item->uText.fOffset);
					SLIM_DOM_DPW(in_bind, (", text = %.*s", item->uText.fLength, s));
					TPageOutline_UnlockContentString(outline);
					break;
				case SLIM_OUTLINE_TYPEID_COMMENT:
					SLIM_DOM_DPW(in_bind, ("COMMENT"));
					s = TPageOutline_LockContentString(outline, item->uComment.fOffset);
					SLIM_DOM_DPW(in_bind, (", data = %.*s", item->uComment.fLength, s));
					TPageOutline_UnlockContentString(outline);
					break;
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
					SLIM_DOM_DPW(in_bind, ("CDATA-SECTION"));
					s = TPageOutline_LockContentString(outline, item->uCDATASection.fOffset);
					SLIM_DOM_DPW(in_bind, (", data = %.*s", item->uCDATASection.fLength, s));
					TPageOutline_UnlockContentString(outline);
					break;
				case SLIM_OUTLINE_TYPEID_PI:
					SLIM_DOM_DPW(in_bind, ("PI"));
					s = TPageOutline_LockContentString(outline, item->uPI.fTarget.off);
					SLIM_DOM_DPW(in_bind, (", target = %.*s", item->uPI.fTarget.len, s));
					TPageOutline_UnlockContentString(outline);
					s = TPageOutline_LockContentString(outline, item->uPI.fData.off);
					SLIM_DOM_DPW(in_bind, (", data = %.*s", item->uPI.fData.len, s));
					TPageOutline_UnlockContentString(outline);
					break;
				}
				SLIM_DOM_DP(in_bind, (", fAttrList = %d", self->fNode.fAttrList));
				TPageOutline_UnlockItem(outline, pix);
			} else {
				SLIM_DOM_DPW(in_bind, ("window is no more valid"));
			}
		}
		break;
	case SLIM_DOM_BIND_TYPE_WINDOW_OBJECT:
		SLIM_DOM_DPW(in_bind, ("WINDOW OBJ"));
		SLIM_DOM_DP(in_bind, ("Obj = %x, pane = %x", self->fBase.fObj, self->fWindowObj.fPane));
		break;
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM_BIND_TYPE_HBBTV_OBJECT:
	case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_OBJECT:
	case SLIM_DOM_BIND_TYPE_HBBTV_LIST:
	case SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_LIST:
	case SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT:
		break;
#endif /* SLIM_CONFIG_USE_HBBTV */
	case SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT:
	case SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT:
		if (self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT) {
			SLIM_DOM_DPW(in_bind, ("COMP OBJ  "));
		} else {
			SLIM_DOM_DPW(in_bind, ("SIMP OBJ  "));
		}
		if (self->fBase.fFlag & SLIM_DOM_BIND_FLAG_READONLY) {
			SLIM_DOM_DPW(in_bind, ("(RO) "));
		} else {
			SLIM_DOM_DPW(in_bind, ("(RW) "));
		}
		iftype = iTDOMObj_GetInterface(iobj);
		SLIM_DOM_DPW(in_bind, ("Obj = %x, class = %s, Parent obj = %x, ",
							self->fBase.fObj, DOMBind_GetIFName(in_bind->fClass, iftype),
							self->fSimpleObj.fParent));
		if (self->fSimpleObj.fToken) {
			SLIM_ASSERT(in_bind->fClass->fModules.fModules > DOMIF_GetModuleNum(iftype));
			m_entry = &in_bind->fClass->fModules.fEntry[DOMIF_GetModuleNum(iftype)];
			if (self->fSimpleObj.fBase.fFlag & SLIM_DOM_BIND_FLAG_ATTRTOKEN) {
				a_info = (*m_entry->fAttrFind)(m_entry, slim_nil, self->fSimpleObj.fToken->fID, slim_nil, slim_nil, &name_ss);
				SLIM_ASSERT(a_info);
			} else {
				m_info = (*m_entry->fMethodFind)(m_entry, slim_nil, self->fSimpleObj.fToken->fID, slim_nil, &name_ss);
				SLIM_ASSERT(m_info);
			}
			SLIM_DOM_DPW(in_bind, ("attr/method = %s", name_ss.s));
		} else {
			SLIM_DOM_DPW(in_bind, ("attr/method = slim_nil"));
		}
		if (self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT)  {
			if (self->fComplexObj.fArg) {
				s = TFixedString_Locate(self->fComplexObj.fArg);
				SLIM_DOM_DP(in_bind, (", arg = %s", s));
				TFixedString_Unlocate(self->fComplexObj.fArg);
			} else {
				SLIM_DOM_DP(in_bind, (", arg = slim_nil"));
			}
		} else {
			SLIM_DOM_DP(in_bind, (""));
		}
		break;
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		if (self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST) {
			SLIM_DOM_DPW(in_bind, ("COMP LIST "));
		} else if (self->fBase.fType == SLIM_DOM_BIND_TYPE_TAGNAME_LIST) {
			SLIM_DOM_DPW(in_bind, ("TAGNAME LIST "));
		} else {
			SLIM_DOM_DPW(in_bind, ("SIMP LIST "));
		}
		if (self->fBase.fFlag & SLIM_DOM_BIND_FLAG_READONLY) {
			SLIM_DOM_DPW(in_bind, ("(RO) "));
		} else {
			SLIM_DOM_DPW(in_bind, ("(RW) "));
		}
		iftype = iTDOMObj_GetInterface(iobj);
		SLIM_DOM_DPW(in_bind, ("Obj = %x, class = %s, Parent obj = %x, ",
							self->fBase.fObj, DOMBind_GetIFName(in_bind->fClass, iftype),
							self->fSimpleList.fParent));
		if (self->fSimpleList.fToken) {
			SLIM_ASSERT(in_bind->fClass->fModules.fModules > DOMIF_GetModuleNum(iftype));
			m_entry = &in_bind->fClass->fModules.fEntry[DOMIF_GetModuleNum(iftype)];
			if (self->fSimpleList.fBase.fFlag & SLIM_DOM_BIND_FLAG_ATTRTOKEN) {
				a_info = (*m_entry->fAttrFind)(m_entry, slim_nil, self->fSimpleList.fToken->fID, slim_nil, slim_nil, &name_ss);
				SLIM_ASSERT(a_info);
			} else {
				m_info = (*m_entry->fMethodFind)(m_entry, slim_nil, self->fSimpleList.fToken->fID, slim_nil, &name_ss);
				SLIM_ASSERT(m_info);
			}
			SLIM_DOM_DPW(in_bind, ("attr/method = %s", name_ss.s));
		} else {
			SLIM_DOM_DPW(in_bind, ("attr/method = slim_nil"));
		}
		if (self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST)  {
			if (self->fComplexList.fArg) {
				s = TFixedString_Locate(self->fComplexList.fArg);
				SLIM_DOM_DPW(in_bind, (", arg = %s", s));
				TFixedString_Unlocate(self->fComplexList.fArg);
			} else {
				SLIM_DOM_DPW(in_bind, (", arg = slim_nil"));
			}
		} else if (self->fBase.fType == SLIM_DOM_BIND_TYPE_TAGNAME_LIST)  {
			if (self->fTagNameList.fNamespaceURI) {
				s = TFixedString_Locate(self->fTagNameList.fNamespaceURI);
				SLIM_DOM_DPW(in_bind, (", uri = %s", s));
				TFixedString_Unlocate(self->fTagNameList.fNamespaceURI);
			} else {
				SLIM_DOM_DPW(in_bind, (", uri = *"));
			}
			if (self->fTagNameList.fLocalName) {
				s = TFixedString_Locate(self->fTagNameList.fLocalName);
				SLIM_DOM_DPW(in_bind, (", local = %s", s));
				TFixedString_Unlocate(self->fTagNameList.fLocalName);
			} else {
				SLIM_DOM_DPW(in_bind, (", local = *"));
			}
		} else if (self->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST)  {
			if (self->fSimpleList.fHTMLElemName) {
				SLIM_DOM_DPW(in_bind, (", arg = %s", self->fSimpleList.fHTMLElemName));
			} else {
				SLIM_DOM_DPW(in_bind, (", arg = slim_nil"));
			}
		}
		SLIM_DOM_DP(in_bind, (", Len = %d, FirstItem = %d, LastItem = %d, LastVisit = %d, Direction = %d",
						   self->fSimpleList.fLength, self->fSimpleList.fFirstItem, self->fSimpleList.fLastItem,
						   self->fSimpleList.fTrav.fPix, self->fSimpleList.fTrav.fDirection));
		break;
	case SLIM_DOM_BIND_TYPE_INDEXED_OBJECT:
		SLIM_DOM_DPW(in_bind, ("INDEXED OBJ  "));
		if (self->fBase.fFlag & SLIM_DOM_BIND_FLAG_READONLY) {
			SLIM_DOM_DPW(in_bind, ("(RO) "));
		} else {
			SLIM_DOM_DPW(in_bind, ("(RW) "));
		}
		SLIM_DOM_DPW(in_bind, ("Obj = %x, class = %s, Parent obj = %x, ",
							self->fBase.fObj, DOMBind_GetIFName(in_bind->fClass, iTDOMObj_GetInterface(iobj)),
							self->fIndexedObj.fParent));
		SLIM_DOM_DP(in_bind, ("index = %x", self->fIndexedObj.fIndex));
		break;
	}
	TDOMObj_Unlock(engine_class, self->fBase.fObj);
}

static void
TDOMBind_DebugDump(TDOMBind *self)
{
	TDOMVarBag *varbag = &self->fVarBag;
	TDOMBindEntry *entry;
	slim_pix pix, next;
	slim_int i, total, count, average, sigma;

	SLIM_DOM_DP(self, ("-- dump DOM binding table -- (total memory usage = %d bytes)",
					   TMemNode_UsedPages(&varbag->fBase) * SLIM_MEMORY_BSIZE));

	total = 0;
	for (i = 0; i < self->fBindHash.fHashMain.fSize; i++) {
		pix = self->fBindHash.fHashMain.fTable[i];
		while (pix != slim_pix_nil) {
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBindEntry_DebugDump(entry, self);
			TDOMBind_UnlockEntry(self, pix);
			pix = next;
			total++;
		}
	}
	average = total / self->fBindHash.fHashMain.fSize;

	sigma = 0;
	for (i = 0; i < self->fBindHash.fHashMain.fSize; i++) {
		count = 0;
		pix = self->fBindHash.fHashMain.fTable[i];
		while (pix != slim_pix_nil) {
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBind_UnlockEntry(self, pix);
			pix = next;
			count++;
		}
		sigma += (count - average) * (count - average);
		if(count){SLIM_DOM_DP(self, ("---- [%d] %d entries ----", i, count));}
	}
	sigma /= self->fBindHash.fHashMain.fSize;
	SLIM_DOM_DP(self, ("Main_hash total = %d, average = %d, sigma^2 = %d", total, average, sigma));

	total = 0;
	for (i = 0; i < self->fBindHash.fHashNotifiedReset.fSize; i++) {
		pix = self->fBindHash.fHashNotifiedReset.fTable[i];
		while (pix != slim_pix_nil) {
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBindEntry_DebugDump(entry, self);
			TDOMBind_UnlockEntry(self, pix);
			pix = next;
			total++;
		}
	}
	average = total / self->fBindHash.fHashNotifiedReset.fSize;

	sigma = 0;
	for (i = 0; i < self->fBindHash.fHashNotifiedReset.fSize; i++) {
		count = 0;
		pix = self->fBindHash.fHashNotifiedReset.fTable[i];
		while (pix != slim_pix_nil) {
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBind_UnlockEntry(self, pix);
			pix = next;
			count++;
		}
		sigma += (count - average) * (count - average);
		if(count){SLIM_DOM_DP(self, ("---- [%d] %d entries ----", i, count));}
	}
	sigma /= self->fBindHash.fHashNotifiedReset.fSize;
	SLIM_DOM_DP(self, ("Sub_hash(Mutation) total = %d, average = %d, sigma^2 = %d", total, average, sigma));

	total = 0;
	for (i = 0; i < self->fBindHash.fHashNotifiedChainUnchain.fSize; i++) {
		pix = self->fBindHash.fHashNotifiedChainUnchain.fTable[i];
		while (pix != slim_pix_nil) {
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBindEntry_DebugDump(entry, self);
			TDOMBind_UnlockEntry(self, pix);
			pix = next;
			total++;
		}
	}
	average = total / self->fBindHash.fHashNotifiedChainUnchain.fSize;

	sigma = 0;
	for (i = 0; i < self->fBindHash.fHashNotifiedChainUnchain.fSize; i++) {
		count = 0;
		pix = self->fBindHash.fHashNotifiedChainUnchain.fTable[i];
		while (pix != slim_pix_nil) {
			entry = TDOMBind_LockEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBind_UnlockEntry(self, pix);
			pix = next;
			count++;
		}
		sigma += (count - average) * (count - average);
		if(count){SLIM_DOM_DP(self, ("---- [%d] %d entries ----", i, count));}
	}
	sigma /= self->fBindHash.fHashNotifiedChainUnchain.fSize;
	SLIM_DOM_DP(self, ("Sub_hash(Unchain) total = %d, average = %d, sigma^2 = %d", total, average, sigma));
}

#endif /* SLIM_CONFIG_DOM_DEBUG */

#ifndef SLIM_CONFIG_USE_HBBTV
static
#endif /* !SLIM_CONFIG_USE_HBBTV */
slim_int
TDOMBind_CreateProtoObjX(TDOMBind *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype, slim_bool in_windowproto, TDOMObj *out_obj)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	slim_bool b;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_PROTO;
	entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fProto.fIFType = in_iftype;

	obj = TDOMBind_FindBind(self, &entry);
	if (obj) {
		*out_obj = obj;
		return SLIM_E_FOUND;
	} else {
		/* allocate new script DOM binding object and register binding table */
		if (in_windowproto) {
			obj = TScriptEngine_NewWindowProtoObj(in_engine, self, in_window_pix, in_iftype);
		} else if (in_iftype == SLIM_DOM1_IF_DOMException ||
				   in_iftype == SLIM_DOM1_IF_RangeException) {
			obj = TScriptEngine_NewExceptionProtoObj(in_engine, self, in_window_pix, in_iftype);
		} else {
			obj = TScriptEngine_NewProtoObj(in_engine, self, in_window_pix, in_iftype);
		}
		if (obj) {
			entry.fBase.fObj = obj;
			b = TDOMBind_RegisterBind(self, &entry, in_window_pix, sizeof(TDOMBindProtoEntry));
			if (!b) {
				TDOMObj_GCUnlock(engine_class, obj);
				TDOMObj_ResetClass(engine_class, obj, slim_false);
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				*out_obj = obj;
				return SLIM_E_OK;
			}
		}
	}
	return SLIM_E_NOMEM;
}

TDOMObj
DOMBind_CreatePrototypeChain(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype, slim_bool in_windowproto)
{
	slim_int err, base_iftype;
	TDOMObj obj, derived_obj, base_obj;
	TDOMBind *bind;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	/* CAUTION:[loom] If obj is window.prototype, it works not only as a prototype, also works as a property owner. */
	err = TDOMBind_CreateProtoObjX(bind, in_engine, in_window_pix, in_iftype, in_windowproto, &obj);
	if (err == SLIM_E_FOUND)
		return obj;
	else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	derived_obj = obj;
	base_iftype = DOMBind_BaseInterface(self, in_iftype);
	while(base_iftype >= 0) {
		/* CAUTION:[loom] base_iftype prototype works as only a prototype, not as a property owner */
		err = TDOMBind_CreateProtoObjX(bind, in_engine, in_window_pix, base_iftype, slim_false, &base_obj);
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
			return TDOMObj_Nil;
		}
		TDOMObj_SetPrototype(engine_class, derived_obj, base_obj);
		if (err == SLIM_E_FOUND)
			break;
		derived_obj = base_obj;
		base_iftype = DOMBind_BaseInterface(self, base_iftype);
	}
	return obj;
}

TDOMObj
TScriptEngine_CreateNobindingObjByConstructor(TScriptEngine in_engine, TDOMObj in_constructor)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool b;
	TDOMValue value;
	TDOMBind *bind;
	slim_int iftype;
	TDOMObj proto, obj;

	b = TJSObject_InvokeGetSSW(in_engine, in_constructor, SII_VCNAM_JSID_prototype, SII_VCLEN_JSID_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TScriptEngine_CheckBreakProgress(in_engine))
		return TDOMObj_Nil;
	if (!b) {
		TScriptEngine_SetTypeError(in_engine);
		return TDOMObj_Nil;
	}
	if (!TDOMValue_IsObj(&value)) {
		TDOMValue_DeleteNewDOMString(&value);
		TScriptEngine_SetTypeError(in_engine);
		return TDOMObj_Nil;
	}
	/* Ugh!: check prototype chain */
	proto = TDOMValue_GetObj(&value);
	if (!TDOMObj_IsValidProtoObj(engine_class, proto)) {
		TScriptEngine_SetTypeError(in_engine);
		return TDOMObj_Nil;
	}
	TDOMObj_GetBindAndInterface(engine_class, proto, &bind, &iftype);
	obj = TScriptEngine_NewNobindingObj(in_engine, bind, iftype, proto);
	return obj;
}

TDOMObj
TDOMBind_CreateBind(TDOMBind *self, TScriptEngine in_engine, TDOMBindEntry *in_entry, slim_pix in_window_pix,
					slim_int in_size, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMObj obj, proto;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool b;

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateBind(self=0x%08X, in_engine=0x%08X, in_entry=0x%08X, in_window_pix=0x%08X, in_size=%d, in_iftype=%d, out_val=0x%08X)",
		self, in_engine, in_entry, in_window_pix, in_size, in_iftype, out_val));
#endif

	obj = TDOMBind_FindBind(self, in_entry);
	if (obj) {
		/* release allocated memory */
		TDOMBindEntry_Tidy(in_entry, self);
		if (out_val)
			TDOMValue_SetObj(out_val, engine_class, obj);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("Create/FindBind: IFType: %d %08x", in_iftype, obj));
#endif
	} else {
		/* allocate new script DOM binding object and register binding table */
		obj = TDOMObj_Nil;
		proto = DOMBind_CreateProtoObj(self->fClass, in_engine, in_window_pix, in_iftype);
		if (proto) { 
			obj = TScriptEngine_NewDOMObj(in_engine, self, in_iftype, proto);
		}
		if (obj) {
			in_entry->fBase.fObj = obj;
			b = TDOMBind_RegisterBind(self, in_entry, in_window_pix, in_size);
			TDOMObj_GCUnlock(engine_class, obj);
			if (!b) {
				TDOMObj_ResetClass(engine_class, obj, slim_false);
				obj = TDOMObj_Nil;
			}
		}
		if (obj) {
			TDOMObj_SetBind(engine_class, obj, self);
			if (out_val)
				TDOMValue_SetObj(out_val, engine_class, obj);
		} else {
			/* release allocated memory */
			in_entry->fBase.fObj = TDOMObj_Nil;
			TDOMBindEntry_Tidy(in_entry, self);
			TScriptEngine_SetMemoryError(in_engine);
			if (out_val)
				TDOMValue_SetUndefined(out_val);
		}
		if (obj && TDOMObj_IsUndetectable(engine_class, obj)) {
			TDOMObj_SetUndetectable(obj);
		}
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("CreateBind: IFType: %d %08x", in_iftype, obj));
#endif
	}
	return obj;
}

/*        Loom         */
/* jsFCellWindowGlobal */
/*                     */

/* copied from JavaScript engine */
#define jsFCellVariable__ValueVTable jsFCellObject__ValueVTable

#define jsFCellVariable__Tidy jsFCellObject__Tidy

#define jsFCellVariable__Mark jsFCellObject__Mark

#define jsFOwnPropertyRef__VariableGet jsFOwnPropertyRef__ObjectGet

#define jsFOwnPropertyRef__VariableGet_NotFound jsFOwnPropertyRef__GetUndefined

#define jsFOwnPropertyRef__VariablePut jsFOwnPropertyRef__ObjectPut

sii_bool jsFOwnPropertyRef__VariableDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);

#define jsFCellVariable__CountChildCells jsFCellObject__CountChildCells

#define jsFCellVariable__GetNthField jsFCellObject__GetNthField

#define jsFCellVariable__DefaultValue jsFCellObject__DefaultValue

#define jsFCellVariable__Construct jsFCellObject__Construct

#define jsFCellVariable__Call jsFCellObject__Call

#define jsFCellVariable__ExecProgress jsFCellObject__ExecProgress

#define jsFCellVariable__InitialPrototype jsFCellObject__InitialPrototype

#define jsFCellVariable__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellVariable__HasInstance jsFCellObject__HasInstance

#define jsFCellVariable__GetEqValue jsFCellObject__GetEqValue

extern SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Found;

extern SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_NotFound;

extern SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Proto;

#define jsFCellGlobal__ValueVTable jsFCellVariable__ValueVTable

#define jsFCellGlobal__Tidy jsFCellVariable__Tidy

#define jsFCellGlobal__Mark jsFCellVariable__Mark

#define jsFCellGlobal__CountChildCells jsFCellVariable__CountChildCells

#define jsFCellGlobal__GetNthField jsFCellVariable__GetNthField

#define jsFCellGlobal__GetOwnRef jsFCellVariable__GetOwnRef

#define jsFCellGlobal__GetOwnRefK jsFCellVariable__GetOwnRefK

#define jsFCellGlobal__DefaultValue jsFCellVariable__DefaultValue

#define jsFCellGlobal__Construct jsFCellVariable__Construct

#define jsFCellGlobal__Call jsFCellVariable__Call

#define jsFCellGlobal__ExecProgress jsFCellVariable__ExecProgress

jsFCellObject* jsFCellGlobal__InitialPrototype (jsFCellObject *self, jsFState *in_js);

#define jsFCellGlobal__EnumeratePropertyName jsFCellVariable__EnumeratePropertyName

#define jsFCellGlobal__HasInstance jsFCellVariable__HasInstance

#define jsFCellGlobal__GetEqValue jsFCellVariable__GetEqValue

/* virtual functions of jsFCellWindowGlobal */
#define jsFCellWindowGlobal__ValueVTable jsFCellGlobal__ValueVTable

#define jsFCellWindowGlobal__Tidy jsFCellGlobal__Tidy

#define jsFCellWindowGlobal__CountChildCells jsFCellGlobal__CountChildCells

#define jsFCellWindowGlobal__GetNthField jsFCellGlobal__GetNthField

#define jsFCellWindowGlobal__DefaultValue jsFCellGlobal__DefaultValue

#define jsFCellWindowGlobal__Construct jsFCellGlobal__Construct

#define jsFCellWindowGlobal__Call jsFCellGlobal__Call

#define jsFCellWindowGlobal__ExecProgress jsFCellGlobal__ExecProgress

#define jsFCellWindowGlobal__InitialPrototype jsFCellGlobal__InitialPrototype

static sii_bool
jsFState_SameOriginPolicyCheckThis(jsFState *in_js, jsFCellObject *in_o, slim_int in_type)
{
	TScriptEngine engine;
	TDOMObj o;
	slim_pix bind_pix;
	sii_bool same;

	o = sii_reint_cast(TDOMObj, in_o);
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	/* Check window object is alive */
	bind_pix = iTDOMObj_GetBindPix(o);
	same = (bind_pix != slim_pix_nil);
	if (same)
		/* Check SOP URL */
		same = TScriptEngine_CheckSameOriginPolicy(engine, o, slim_nil, in_type);
	return same;
}

static sii_bool
jsFCellWindowGlobal__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	sii_bool same, err;

	same = jsFState_SameOriginPolicyCheckThis(in_js, self, SLIM_DOM_SOP_TYPE_GET);
	if (same)
		err = jsFCellGlobal__EnumeratePropertyName(self, in_js, inout_property_nameset, in_keys_prototype);
	else
		err = sii_true;
	return err;
}

#define jsFCellWindowGlobal__HasInstance jsFCellGlobal__HasInstance

#define jsFCellWindowGlobal__GetEqValue jsFCellGlobal__GetEqValue

static sii_bool
jsFOwnPropertyRef_SameOriginPolicyCheckGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue *out_v)
{
	sii_bool same;

	same = jsFState_SameOriginPolicyCheckThis(in_js, in_query_target, SLIM_DOM_SOP_TYPE_GET);
	/* push security exception if origin is not same */
	if (! same)
		*out_v = jsFOwnPropertyRef__GetSecurityException(self, in_js, in_query_target);
	return same;
}

static sii_bool
jsFOwnPropertyRef_SameOriginPolicyCheckPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag, sii_bool *out_b)
{
	sii_bool same;

	same = jsFState_SameOriginPolicyCheckThis(in_js, in_query_target, SLIM_DOM_SOP_TYPE_PUT);
	/* push security exception if origin is not same */
	if (! same)
		*out_b = jsFOwnPropertyRef__PutSecurityException(self, in_js, in_query_target, in_value, in_flag);
	return same;
}

static sii_bool
jsFOwnPropertyRef_SameOriginPolicyCheckDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, sii_bool *out_b)
{
	sii_bool same;

	same = jsFState_SameOriginPolicyCheckThis(in_js, in_query_target, SLIM_DOM_SOP_TYPE_PUT);
	/* push security exception if origin is not same */
	if (! same)
		*out_b = jsFOwnPropertyRef__DeleteSecurityException(self, in_js, in_query_target);
	return same;
}

jsFValue
jsFOwnPropertyRef__WindowGlobalGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	jsFValue v;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckGet(self, in_js, in_query_target, &v))
		return v;
	return jsFOwnPropertyRef__VariableGet(self, in_js, in_query_target);
}

static sii_bool
jsFOwnPropertyRef__WindowGlobalPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
	sii_bool b;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckPut(self, in_js, in_query_target, in_value, in_flag, &b))
		return b;
	return jsFOwnPropertyRef__VariablePut(self, in_js, in_query_target, in_value, in_flag);
}

static sii_bool
jsFOwnPropertyRef__WindowGlobalDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	sii_bool b;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckDelete(self, in_js, in_query_target, &b))
		return b;
	return jsFOwnPropertyRef__VariableDelete(self, in_js, in_query_target);
}

static jsFValue
jsFOwnPropertyRef__WindowGlobalProtoGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	jsFValue v;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckGet(self, in_js, in_query_target, &v))
		return v;
	return jsFOwnPropertyRef__ObjectProtoGet(self, in_js, in_query_target);
}

static sii_bool
jsFOwnPropertyRef__WindowGlobalProtoPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
	sii_bool b;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckPut(self, in_js, in_query_target, in_value, in_flag, &b))
		return b;
	return jsFOwnPropertyRef__ObjectProtoPut(self, in_js, in_query_target, in_value, in_flag);
}

static sii_bool
jsFOwnPropertyRef__WindowGlobalDeleteNone(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	sii_bool b;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckDelete(self, in_js, in_query_target, &b))
		return b;
	return jsFOwnPropertyRef__DeleteNone(self, in_js, in_query_target);
}

jsFValue
jsFOwnPropertyRef__WindowGlobalGet_NotFound(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	jsFValue v;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckGet(self, in_js, in_query_target, &v))
		return v;
	return jsFOwnPropertyRef__VariableGet_NotFound(self, in_js, in_query_target);
}

static sii_bool
jsFOwnPropertyRef__WindowGlobalAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
	sii_bool b;

	if (!jsFOwnPropertyRef_SameOriginPolicyCheckPut(self, in_js, in_query_target, in_value, in_flag, &b))
		return b;
	return jsFOwnPropertyRef__VariableAdd(self, in_js, in_query_target, in_value, in_flag);
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellWindowGlobal_gPropRefVTable_Found = {
    jsFOwnPropertyRef__WindowGlobalGet,
    jsFOwnPropertyRef__WindowGlobalPut,
    jsFOwnPropertyRef__WindowGlobalDelete,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellWindowGlobal_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__WindowGlobalGet_NotFound,
    jsFOwnPropertyRef__WindowGlobalAdd,
    jsFOwnPropertyRef__WindowGlobalDeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellWindowGlobal_gPropRefVTable_Proto = {
    jsFOwnPropertyRef__WindowGlobalProtoGet,
    jsFOwnPropertyRef__WindowGlobalProtoPut,
    jsFOwnPropertyRef__WindowGlobalDeleteNone,
};

static jsFPropertyRef_EError
jsFCellWindowGlobal__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref) {
	jsFPropertyRef_EError err;
	TScriptEngine engine;
	TScriptEngineContext js_ctx;
	jsbFHostContext *host_ctx;

    err = jsFCellGlobal__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (err == jsFPropertyRef_E_FOUND || err == jsFPropertyRef_E_NOTFOUND) {
		engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
		js_ctx = TScriptEngine_GetContext(engine);
		host_ctx = sii_reint_cast(jsbFHostContext*, js_ctx->fHostContext);
		if (self != host_ctx->fDefaultState->fGlobalObject) {
			if (out_ownpropref->v == &jsFCellVariable_gPropRefVTable_Found) {
				out_ownpropref->v = &jsFCellWindowGlobal_gPropRefVTable_Found;
			} else if (out_ownpropref->v == &jsFCellVariable_gPropRefVTable_Proto) {
				out_ownpropref->v = &jsFCellWindowGlobal_gPropRefVTable_Proto;
			} else if (out_ownpropref->v == &jsFCellVariable_gPropRefVTable_NotFound) {
				out_ownpropref->v = &jsFCellWindowGlobal_gPropRefVTable_NotFound;
			} else {
				SII_ASSERT(0);
			}
		}
    }
	return err;
}

static jsFPropertyRef_EError
jsFCellWindowGlobal__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref) {
	jsFPropertyRef_EError err;
	TScriptEngine engine;
	TScriptEngineContext js_ctx;
	jsbFHostContext *host_ctx;

    err = jsFCellGlobal__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
    if (err == jsFPropertyRef_E_FOUND || err == jsFPropertyRef_E_NOTFOUND) {
		engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
		js_ctx = TScriptEngine_GetContext(engine);
		host_ctx = sii_reint_cast(jsbFHostContext*, js_ctx->fHostContext);
		if (self != host_ctx->fDefaultState->fGlobalObject) {
			if (out_ownpropref->v == &jsFCellVariable_gPropRefVTable_Found) {
				out_ownpropref->v = &jsFCellWindowGlobal_gPropRefVTable_Found;
			} else if (out_ownpropref->v == &jsFCellVariable_gPropRefVTable_Proto) {
				out_ownpropref->v = &jsFCellWindowGlobal_gPropRefVTable_Proto;
			} else if (out_ownpropref->v == &jsFCellVariable_gPropRefVTable_NotFound) {
				out_ownpropref->v = &jsFCellWindowGlobal_gPropRefVTable_NotFound;
			} else {
				SII_ASSERT(0);
			}
		}
    }
	return err;
}

SII_ROM jsFObjectClass jsFCellWindowGlobal_gClass = {
	&jsFCellGlobal_gClass,
	SII_VCNAM_JSID_global,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellWindowGlobal_gVTable = {
	{ jsFCellWindowGlobal__ValueVTable, jsFCellWindowGlobal__Tidy, jsFCellWindowGlobal__CountChildCells, jsFCellWindowGlobal__GetNthField, sii_nil, },
	jsFCellWindowGlobal__GetOwnRef,
	jsFCellWindowGlobal__GetOwnRefK,
	jsFCellWindowGlobal__DefaultValue,
	jsFCellWindowGlobal__Construct,
	jsFCellWindowGlobal__Call,
	jsFCellWindowGlobal__ExecProgress,
	jsFCellWindowGlobal__InitialPrototype,
	jsFCellWindowGlobal__EnumeratePropertyName,
	jsFCellWindowGlobal__HasInstance,
	jsFCellWindowGlobal__GetEqValue,
	&jsFCellWindowGlobal_gClass,
};

/*                             */
/* jsFCellWindowGlobal_Deleted */
/*                             */

#define jsFCellWindowGlobal_Deleted__ValueVTable jsFCellWindowGlobal__ValueVTable

#define jsFCellWindowGlobal_Deleted__Tidy jsFCellWindowGlobal__Tidy

#define jsFCellWindowGlobal_Deleted__CountChildCells jsFCellWindowGlobal__CountChildCells

#define jsFCellWindowGlobal_Deleted__GetNthField jsFCellWindowGlobal__GetNthField

#define jsFCellWindowGlobal_Deleted__DefaultValue jsFCellWindowGlobal__DefaultValue

#define jsFCellWindowGlobal_Deleted__Construct jsFCellWindowGlobal__Construct

#define jsFCellWindowGlobal_Deleted__Call jsFCellWindowGlobal__Call

#define jsFCellWindowGlobal_Deleted__ExecProgress jsFCellWindowGlobal__ExecProgress

#define jsFCellWindowGlobal_Deleted__InitialPrototype jsFCellWindowGlobal__InitialPrototype

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellWindowGlobal_Deleted_gPropRefVTable = {
    jsFOwnPropertyRef__GetUndefined,
    jsFOwnPropertyRef__PutNone,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellWindowGlobal_Deleted__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
	out_ownpropref->v = &jsFCellWindowGlobal_Deleted_gPropRefVTable;
	out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
	return jsFPropertyRef_E_FOUND;
}

static sii_bool
jsFCellWindowGlobal_Deleted__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype)
{
	return sii_true;
}

#define jsFCellWindowGlobal_Deleted__HasInstance jsFCellWindowGlobal__HasInstance

#define jsFCellWindowGlobal_Deleted__GetEqValue jsFCellWindowGlobal__GetEqValue

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellWindowGlobal_Deleted_gVTable = {
	{ jsFCellWindowGlobal_Deleted__ValueVTable, jsFCellWindowGlobal_Deleted__Tidy, jsFCellWindowGlobal_Deleted__CountChildCells, jsFCellWindowGlobal_Deleted__GetNthField, sii_nil, },
	jsFCellWindowGlobal_Deleted__GetOwnRef,
	jsFCellWindowGlobal_Deleted__GetOwnRef,
	jsFCellWindowGlobal_Deleted__DefaultValue,
	jsFCellWindowGlobal_Deleted__Construct,
	jsFCellWindowGlobal_Deleted__Call,
	jsFCellWindowGlobal_Deleted__ExecProgress,
	jsFCellWindowGlobal_Deleted__InitialPrototype,
	jsFCellWindowGlobal_Deleted__EnumeratePropertyName,
	jsFCellWindowGlobal_Deleted__HasInstance,
	jsFCellWindowGlobal_Deleted__GetEqValue,
	&jsFCellWindowGlobal_gClass,  /* Does not have its own class: identical with jsFCellWindowGlobal by external observation. */
};

static TDOMObj
TDOMBind_CreateRedirectObj(TDOMBind *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	slim_bool b;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_REDIRECT;
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fRedirect.fIFType = in_iftype;
	entry.fRedirect.fWindowPix = in_window_pix;

	obj = TDOMBind_FindBind(self, &entry);
	if (obj) {
		return obj;
	} else {
		/* allocate new script DOM binding object and register binding table */
		obj = TScriptEngine_NewRedirectObj(in_engine, self, in_iftype);
		if (obj) {
			entry.fBase.fObj = obj;
			b = TDOMBind_RegisterBind(self, &entry, in_window_pix, sizeof(TDOMBindRedirectEntry));
			TDOMObj_GCUnlock(engine_class, obj);
			if (!b) {
				TDOMObj_ResetClass(engine_class, obj, slim_false);
				TScriptEngine_SetMemoryError(in_engine);
				return TDOMObj_Nil;
			} else {
				return obj;
			}
		}
		return TDOMObj_Nil;
	}
}

static TDOMObj
TDOMBind_SetTDOMObjToGlobalObject(TDOMBind *self, TScriptEngine in_engine, jsFCellGlobal *in_gobj, slim_int in_iftype)
{
    TDOMObj window_obj;

    window_obj = TScriptEngine_NewHeapDOMObj(in_engine, self, in_iftype, sii_nil);
    jsFCellGlobal_SetHostObject(in_gobj, sii_reint_cast(sii_opaque, window_obj));
	jsFCell_SetVTable(&in_gobj->b.b.b, &jsFCellWindowGlobal_gVTable.b);
    return window_obj;
}

void
TDOMBind_DeleteTDOMObjFromGlobalObject(TDOMBind *self, TDOMObj in_obj)
{
    jsFCellGlobal *gobj = sii_reint_cast(jsFCellGlobal *, in_obj);
	TScriptEngineClass *engine_class;
    TDOMObj window_obj;

	engine_class = TDOMBind_ScriptEngineClass(self);
    window_obj = sii_reint_cast(TDOMObj, jsFCellGlobal_PeekHostObject(gobj));
	DOMBind_DormantFinalize(engine_class, window_obj);
    TDOMObj_DeleteHeapDOMObj(window_obj);
	jsFCell_SetVTable(&gobj->b.b.b, &jsFCellWindowGlobal_Deleted_gVTable.b);
    jsFCellGlobal_SetHostObject(gobj, sii_nil);
}

static TDOMObj
TDOMBind_SetGlobalProtoToGlobalObject(TDOMBind *self, TScriptEngine in_engine, slim_pix in_find_pix, jsFCellObject *in_gobj)
{
    TDOMObj window_prototype;

	window_prototype = DOMBind_CreatePrototypeChain(self->fClass, in_engine, in_find_pix, SLIM_DOM0_IF_Window, slim_true);
    if (!window_prototype)
        return slim_nil;

    in_gobj->fPrototype = iTJSObject_CellObject(window_prototype);

    return window_prototype;
}

slim_bool
TDOMBind_CreateWindowObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val,
						 TBrowserPane *in_pane, slim_bool in_self)
{
	TDOMBindEntry entry;
	slim_pix window_pix, find_pix;
	TDOMBindWindow *window;
	TDOMObj window_obj, window_prototype;
	TDOMBindClass *bind_class = self->fClass;

	/* check window info */
	if (in_self) {
		find_pix = DOMBind_NewValidWindow(bind_class, in_pane);
		if (!find_pix) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
		SLIM_ASSERT(self->fSelfPane == slim_nil);
		self->fSelfPane = in_pane;
		SLIM_ASSERT(self->fSelfWindowPix == slim_pix_nil);
		self->fSelfWindowPix = find_pix;
		window = DOMBind_LocateItem(bind_class, find_pix);
		SLIM_ASSERT(window->fBind == slim_nil);
		window->fBind = self;
		window->fNetDoc = TBrowserPane_NetDoc(in_pane);
		DOMBind_UnlocateItem(bind_class, find_pix);
        /* create TDOMObj wrapper */
        window_obj = TDOMBind_SetTDOMObjToGlobalObject(self, in_engine, sii_reint_cast(jsFCellGlobal *, in_obj), SLIM_DOM0_IF_Window);
        if (!window_obj) {
			TScriptEngine_SetMemoryError(in_engine);
            return slim_false;
        }
		TDOMObj_SetBind(in_engine->fClass, in_obj, self);
		/* create Window.prototype */
        window_prototype = TDOMBind_SetGlobalProtoToGlobalObject(self, in_engine, find_pix, iTJSObject_CellObject(in_obj));
        if (!window_prototype) {
			TScriptEngine_SetMemoryError(in_engine);
            return slim_false;
        }
		TDOMObj_SetBind(in_engine->fClass, window_prototype, self);
		/* parent = slim_pix_nil, method = slim_nil */
		entry.fBase.fType = SLIM_DOM_BIND_TYPE_WINDOW_OBJECT;
		entry.fBase.fFlag = SLIM_FLAG_NONE;
		entry.fBase.fObj = in_obj;
		entry.fWindowObj.fPane = in_pane;
		entry.fWindowObj.fWindowPix = find_pix;
        /* allocate new script DOM binding object and register binding table */
		if (!TDOMBind_RegisterBind(self, &entry, find_pix, sizeof(TDOMBindWindowObjEntry))) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		} else {
			return slim_true;
		}
	} else {
		if (self->fSelfPane == in_pane) {
			/* return window object */
			find_pix = self->fSelfWindowPix;
			entry.fBase.fType = SLIM_DOM_BIND_TYPE_WINDOW_OBJECT;
			entry.fBase.fFlag = SLIM_FLAG_NONE;
			entry.fBase.fObj = (TDOMObj)in_obj;
			entry.fWindowObj.fPane = in_pane;
			entry.fWindowObj.fWindowPix = find_pix;
			/* allocate new script object, DOM binding object and register binding table */
			window_obj = TDOMBind_CreateBind(self, in_engine, &entry, find_pix, sizeof(TDOMBindWindowObjEntry),
													  SLIM_DOM0_IF_Window, out_val);
			if (TDOMObj_IsNil(window_obj))
				return slim_false;
			return slim_true;
		} else {
			/* return wrapper object */
			find_pix = slim_pix_nil;
			window_pix = DOMBind_FirstChild(bind_class, bind_class->fWindowList);
			while (!find_pix && window_pix) {
				window = DOMBind_LocateItem(bind_class, window_pix);
				if (!(window->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY) &&
					!TDOMBindWindow_IsDeleted(window) && (window->fPane == in_pane)) {
					find_pix = window_pix;
					window->fUseCount++;
				}
				DOMBind_UnlocateItem(bind_class, window_pix);
				window_pix = DOMBind_NextItem(bind_class, window_pix);
			}
			if (!find_pix) {
				find_pix = DOMBind_NewWindow(bind_class, in_pane);
				if (!find_pix) {
					TScriptEngine_SetMemoryError(in_engine);
					if(out_val) {
						TDOMValue_SetUndefined(out_val);
					}
					return slim_false;
				}
			}
			window_obj = TDOMBind_CreateRedirectObj(self, in_engine, find_pix, SLIM_DOM0_IF_Window);
			/* TDOMBindWindow::fUseCount is incremented if window object is created. */
			DOMBind_UseDOMBindWindow(bind_class, find_pix, -1);
			if (TDOMObj_IsNil(window_obj)) {
				if(out_val) {
					TDOMValue_SetUndefined(out_val);
				}
				return slim_false;
			}
			if (out_val) {
				TDOMValue_SetObj(out_val, TScriptEngine_Class(in_engine), window_obj);
			}
			return slim_true;
		}
	}
}

TDOMObj
DOMBind_CreateClassObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype)
{
	TDOMBind *bind;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindEntry entry;
	TDOMObj obj;
	slim_bool b;

	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_CLASS;
	entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fClass.fIFType = in_iftype;

	obj = TDOMBind_FindBind(bind, &entry);
	if (obj) {
		return obj;
	} else {
		/* allocate new script DOM binding object and register binding table */
		obj = TScriptEngine_NewClassObj(in_engine, bind, in_iftype);
		if (obj) {
			entry.fBase.fObj = obj;
			b = TDOMBind_RegisterBind(bind, &entry, in_window_pix, sizeof(TDOMBindClassEntry));
			if (!b) {
				TDOMObj_GCUnlock(engine_class, obj);
				TDOMObj_ResetClass(engine_class, obj, slim_false);
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				return obj;
			}
		}
	}
	return TDOMObj_Nil;
}

#ifdef SLIM_CONFIG_USE_HBBTV
void DOMBind_Ext_CallCreator(TScriptEngine in_engine, TDOMObj in_obj,
							 slim_pix in_tree_pix, TPageOutline *outline, slim_int in_reason, slim_int in_class_seqid);
#endif /* SLIM_CONFIG_USE_HBBTV */

TDOMObj
DOMBind_CreateNodeObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_pix in_tree_pix,
					   slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TOutlineItem *item;
	slim_split_ss name_ss;
	TDOMBind *bind;

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("DOMBind_CreateNodeObj(self=0x%08X, in_engine=0x%08X, in_window_pix=0x%08X, in_tree_pix=0x%08X, in_read_only=%d, in_iftype=%03d, out_val=0x%08X)",
		self, in_engine, in_window_pix, in_tree_pix, in_read_only, in_iftype, out_val));
#endif

	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		if(out_val) {
			TDOMValue_SetNull(out_val);
		}
		return TDOMObj_Nil;
	}

	if (in_iftype < 0) {
		netdoc = DOMBind_WindowValidNetDoc(self, in_window_pix);
		if (!netdoc) {
			TScriptEngine_SetMemoryError(in_engine);
			if(out_val) {
				TDOMValue_SetNull(out_val);
			}
			return TDOMObj_Nil;
		}
		outline = TNetDoc_PageOutline(netdoc);
		item = TPageOutline_LocateItem(outline, in_tree_pix);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DP(("\t item->uObject.fType->fID=%d", item->uObject.fType->fID));
#endif
		switch(item->uObject.fType->fID) {
		case SLIM_OUTLINE_TYPEID_ROOT:
			if (TPageOutline_Root(outline) == in_tree_pix) {
				if (MIMEInfo_IDIsHTML(&self->fBrowser->fMIMEInfoClass, TContent_ContentType(netdoc->fContent)))
					in_iftype = SLIM_DOM1_IF_HTMLDocument;
				else
					in_iftype = SLIM_DOM1_IF_Document;
			} else {
				in_iftype = SLIM_DOM1_IF_DocumentFragment;
			}
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
			in_iftype = SLIM_DOM1_IF_Text;
			break;
		case SLIM_OUTLINE_TYPEID_COMMENT:
			in_iftype = SLIM_DOM1_IF_Comment;
			break;
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			in_iftype = SLIM_DOM1_IF_CDATASection;
			break;
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			if (TOutlineNameID_xxMLID(&item->uElement.fNameID) == SLIM_xxML_HTML) {
				THTMLElementInfo *info;
				info = TOutlineItem_GetHTMLElementInfoX(item, &name_ss);
				SLIM_ASSERT(info != slim_nil);
#ifdef SLIM_CONFIG_USE_CANVAS
				if (info->fDOMIFType == SLIM_DOM1_IF_HTMLCanvasElement &&
					!TBrowserPane_EnableCanvasElement(bind->fSelfPane)) {
						in_iftype = SLIM_DOM1_IF_HTMLElement;
				} else {
					in_iftype = info->fDOMIFType;
				}
#else
				in_iftype = (info->fDOMIFType == SLIM_DOM1_IF_HTMLCanvasElement) ? SLIM_DOM1_IF_HTMLElement : info->fDOMIFType;
#endif /* SLIM_CONFIG_USE_CANVAS */
			} else {
				in_iftype = SLIM_DOM1_IF_Element;
			}
			break;
		case SLIM_OUTLINE_TYPEID_PI:
			in_iftype = SLIM_DOM1_IF_ProcessingInstruction;
			break;
		default:
			SLIM_ASSERT(slim_false);
			/* Ugh!: */
			in_iftype = SLIM_DOM1_IF_Node;
			break;
		}
		TPageOutline_UnlocateItem(outline, in_tree_pix);
	}
#ifdef SLIM_CONFIG_DEBUG
	{
		netdoc = DOMBind_WindowValidNetDoc(self, in_window_pix);
		if (netdoc) {
			outline = TNetDoc_PageOutline(netdoc);
			item = TPageOutline_LocateItem(outline, in_tree_pix);
			SLIM_ASSERT(TPageOutline_IsDOMReadableItem(outline, item));
			if (!TPageOutline_IsDOMReadableItem(outline, item)) {
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
				SLIM_DP(("TDOMBind_CreateNodeObj: outline = %8x, pix = %8x, iftype = %d", outline, in_tree_pix, in_iftype));
#endif
			}
			TPageOutline_UnlocateItem(outline, in_tree_pix);
		}
	}
#endif
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_NODE;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	if (in_read_only)
		entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
	else
		entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fNode.fWindowPix = in_window_pix;
	entry.fNode.fTreePix = in_tree_pix;
	entry.fNode.fAttrList = slim_pix_nil;
#ifndef SLIM_CONFIG_USE_HBBTV
	return TDOMBind_CreateBind(bind, in_engine, &entry, in_window_pix, sizeof(TDOMBindNodeEntry),
		in_iftype, out_val);
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
	{
		TDOMObj retobjfound = slim_nil;
		TDOMObj retobj = slim_nil;
		slim_bool match = slim_false;
		slim_int foundiftype;
		
		if (in_iftype == SLIM_DOM1_IF_HTMLObjectElement) {
			
			retobjfound = TDOMBind_FindBind(bind, &entry);
			
			if (retobjfound == slim_nil) {
				slim_int off = 0;
				slim_int len = 0;
				slim_char *s;
				THTMLBox *box;
				slim_int err = SLIM_E_OK;
				
				box = TPageOutline_LockItem(outline, in_tree_pix);
				s = TPageOutline_LockContentString(outline, 0);
				if(TPageOutline_FindAttributeByTKID(outline,box->uElement.fBase.fAttrPix, SLIM_TKID_HTAT_type, SLIM_xxML_HTML, &off, &len)) {
					match = TDOMExt_GetInterfaceIDFromMIMEType(s+off, len, &foundiftype);
					if (match)
						in_iftype = foundiftype;
				}
			} else if (DOMExtUtil_IsIDHbbtvObjectID(retobjfound->fUserData1)) {
				/* If fUserData1 has already been set to a valid HbbTV IF type id, we resume creation of object */
				foundiftype = retobjfound->fUserData1;
				retobjfound = TDOMObj_Nil;
				match = slim_true;
			}
		}
		retobj =  TDOMBind_CreateBind(bind, in_engine, &entry, in_window_pix, sizeof(TDOMBindNodeEntry), in_iftype, out_val);
		if ((retobjfound == slim_nil) && (match) && (retobj))
		{
			DOMBind_Ext_CallCreator(in_engine, retobj, in_tree_pix, outline, SLIM_DOMEXT_CREATIONREASON_JSBIND, foundiftype);
			if (TScriptEngine_CheckBreakProgress(in_engine))
			{
				if(out_val) {
					TDOMValue_SetNull(out_val);
				}
				retobj = TDOMObj_Nil;
			}
		}
		return retobj;
	}
#else /* SLIM_CONFIG_USE_HBBTV */
	return TDOMBind_CreateBind(bind, in_engine, &entry, in_window_pix, sizeof(TDOMBindNodeEntry),
							   in_iftype, out_val);
#endif /* SLIM_CONFIG_USE_HBBTV */
}

/* window object -> 'current' document object */

slim_int
DOMBind_CreateDocumentObj(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_window_obj, slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TBrowserPane *pane;
	slim_int err;
	TPageOutline *outline;
	slim_pix root_pix, window_pix;
	TDOMObj obj;

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("DOMBind_CreateDocumentObj(self=0x%08X, in_engine=0x%08X, in_window_obj=0x%08X, in_read_only=0x%01X, in_iftype=%03d, out_val=0x%08X)",
		self, in_engine, in_window_obj, in_read_only, in_iftype, out_val));
#endif

	err = TDOMObj_GetPane2(engine_class, in_window_obj, &pane, slim_nil);
	if (err == SLIM_E_OK) {
		/* Verify if DOM attribute/method are supported */
		if (!(TBrowserPane_NetDoc(pane)->fFlag & SLIM_NETDOC_DOM_SUPPORTED)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
			if(out_val) {
				TDOMValue_SetNull(out_val);
			}
			return SLIM_E_NOTSUPPORTED;
		}
		outline = TBrowserPane_PageOutline(pane);
		root_pix = TPageOutline_Root(outline);
		window_pix = DOMBind_NewValidWindow(self, pane);
		if (window_pix == slim_pix_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			if(out_val) {
				TDOMValue_SetNull(out_val);
			}
			return SLIM_E_NOMEM;
		}
		obj = DOMBind_CreateNodeObj(self, in_engine, window_pix, root_pix, in_read_only, in_iftype, out_val);
		DOMBind_DeleteDOMBindWindow(self, window_pix);
		if (TDOMObj_IsNil(obj)) {
			TScriptEngine_SetMemoryError(in_engine);
			if(out_val) {
				TDOMValue_SetNull(out_val);
			}
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	} else if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	} else {
		TDOMValue_SetNull(out_val);
		return SLIM_E_OK;
	}
}

TDOMObj
DOMBind_CreateStyleObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMObj in_node_obj,
						slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMBind *bind;

	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_STYLE;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	if (in_read_only)
		entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
	else
		entry.fBase.fFlag = SLIM_FLAG_NONE;

	if (in_iftype == SLIM_DOM2_IF_ComputedStyle) {
		/* NOTE: We need to set the flag to distinguish SLIM_DOM2_IF_ComputedStyle and SLIM_DOM2_IF_CurrentStyle
		 *       by TDOMBindEntry only. Without this flag, TDOMBindEntry_Equal() considers that they are euqal. */
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_COMPUTEDSTYLE;
	}

	entry.fBase.fObj = TDOMObj_Nil;
	entry.fStyle.fNodeObj = in_node_obj;
	SLIM_ASSERT(TDOMObj_GetWindowPix(bind->fScriptEngineClass, in_node_obj) == in_window_pix);
	return TDOMBind_CreateBind(bind, in_engine, &entry, in_window_pix, sizeof(TDOMBindStyleEntry),
							   in_iftype, out_val);
}

TDOMObj
DOMBind_CreateAttrNodeObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMObj in_node_obj,
	slim_split_ss *in_uri_ss, slim_split_ss *in_prefix_ss, slim_split_ss *in_localname_ss, slim_split_ss *in_value_ss,
	slim_int in_flag, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TFixedString uri, prefix, localname;
	TDOMString value;
	TDOMBind *bind;

	uri = prefix = localname = slim_nil;
	value = slim_nil;
	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	
	if (in_uri_ss && in_uri_ss->len > 0) {
		uri = FixedString_NewSS(in_uri_ss->s, in_uri_ss->len);
		if (!uri)
			goto memory_error;
	} else {
		uri = slim_nil;
	}
	if (in_prefix_ss && in_prefix_ss->len > 0) {
		prefix = FixedString_NewSS(in_prefix_ss->s, in_prefix_ss->len);
		if (!prefix)
			goto memory_error;
	} else {
		prefix = slim_nil;
	}
	localname = FixedString_NewSS(in_localname_ss->s, in_localname_ss->len);
	if (!localname)
		goto memory_error;
	/* capitalize first letter (if it is alpha) */
	/*
	  http://www.w3.org/TR/1998/REC-DOM-Level-1-19981001/level-one-html.html#ID-642250288,

	  The return value of an attribute that has a data type that is a
	  value list is always capitalized, independent of the case of the
	  value in the source document. For example, if the value of the
	  align attribute on a P element is "left" then it is returned as
	  "Left". For attributes with the CDATA data type, the case of the
	  return value is that given in the source document.
	*/
	value = DOMString_NewSS(in_value_ss->s, in_value_ss->len);
	if (!value)
		goto memory_error;

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_ATTR_NODE;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = (slim_short)in_flag;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fAttrNode.fNodeObj = in_node_obj;
	entry.fAttrNode.fHashValue = TFixedString_Hash(localname);
	entry.fAttrNode.fURI = uri;
	entry.fAttrNode.fPrefix = prefix;
	entry.fAttrNode.fLocalName = localname;
	entry.fAttrNode.fValue = value;
	SLIM_ASSERT(TDOMObj_IsNil(in_node_obj) || TDOMObj_GetWindowPix(bind->fScriptEngineClass, in_node_obj) == in_window_pix);
	return TDOMBind_CreateBind(bind, in_engine, &entry, in_window_pix, sizeof(TDOMBindAttrNodeEntry),
							   SLIM_DOM1_IF_Attr, out_val);

memory_error:
	TScriptEngine_SetMemoryError(in_engine);
	if (uri)
		TFixedString_Delete(uri);
	if (prefix)
		TFixedString_Delete(prefix);
	if (localname)
		TFixedString_Delete(localname);
	if (value)
		TDOMString_Delete(value);
	return TDOMObj_Nil;
}

void
TDOMObj_GetAttrNameValue(TScriptEngineClass *in_engine_class, TDOMObj in_attr_obj, TDOMObj *out_elem_obj, TFixedString *out_uri,
	TFixedString *out_prefix, TFixedString *out_name, TDOMString *out_value)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;

	TDOMObj_GetBindAndBindPix(in_engine_class, in_attr_obj, &bind, &entry_pix);
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_ATTR_NODE);
	if (out_elem_obj) *out_elem_obj = entry->fAttrNode.fNodeObj;
	if (out_uri) *out_uri = entry->fAttrNode.fURI;
	if (out_prefix) *out_prefix = entry->fAttrNode.fPrefix;
	if (out_name) *out_name = entry->fAttrNode.fLocalName;
	if (out_value) *out_value = entry->fAttrNode.fValue;
	TDOMBind_UnlocateEntry(bind, entry_pix);
}

TDOMObj
TDOMBind_CreateSimpleObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						 slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateSimpleObj(self=0x%08X, in_engine=0x%08X, in_parent=0x%08X, in_token=0x%08X, in_read_only=%d, in_attr=%d, in_iftype=%03d, out_val=0x%08X",
		self, in_engine, in_parent, in_token, in_read_only, in_attr, in_iftype, out_val));
#endif
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */
	
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fSimpleObj.fParent = in_parent;
	entry.fSimpleObj.fToken = in_token;
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
							  sizeof(TDOMBindSimpleObjEntry), in_iftype, out_val);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("TDOMBind_CreateSimpleObj() returns: obj=0x%08X", obj));
#endif
	return obj;
}
/*#ifdef SLIM_CONFIG_USE_WEBGL
TDOMObj
TDOMBind_CreateSimpleUniqueObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
							   slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val,slim_int in_idNumber)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);
	
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object * /
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_SIMPLE_UNIQUE_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) * /
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); * /
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fSimpleUniqueObj.fParent = in_parent;
	entry.fSimpleUniqueObj.fToken = in_token;
	entry.fSimpleUniqueObj.fStamp = in_idNumber;
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindSimpleUniqueObjEntry), in_iftype, out_val);
	return obj;
}
#endif*/

#ifdef SLIM_CONFIG_USE_HBBTV
TDOMObj
TDOMBind_CreateHbbTvObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						 slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateSimpleObj(self=0x%08X, in_engine=0x%08X, in_parent=0x%08X, in_token=0x%08X, in_read_only=%d, in_attr=%d, in_iftype=%03d, out_val=0x%08X",
		self, in_engine, in_parent, in_token, in_read_only, in_attr, in_iftype, out_val));
#endif
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_HBBTV_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fHbbTvObj.fParent = in_parent;
	entry.fHbbTvObj.fToken = in_token;
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindHbbTvObjEntry), in_iftype, out_val);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("TDOMBind_CreateHbbTvObj() returns: obj=0x%08X", obj));
#endif
	return obj;
}

TDOMObj
TDOMBind_CreateHbbTvUniqueObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateSimpleObj(self=0x%08X, in_engine=0x%08X, in_parent=0x%08X, in_token=0x%08X, in_read_only=%d, in_attr=%d, in_iftype=%03d, out_val=0x%08X",
		self, in_engine, in_parent, in_token, in_read_only, in_attr, in_iftype, out_val));
#endif
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fHbbTvUniqueObj.fParent = in_parent;
	entry.fHbbTvUniqueObj.fToken = in_token;
	entry.fHbbTvUniqueObj.fTickCount = slimGetTickCountPeer();
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindHbbTvUniqueObjEntry), in_iftype, out_val);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("TDOMBind_CreateHbbTvObj() returns: obj=0x%08X", obj));
#endif
	return obj;
}
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
TDOMObj
TDOMBind_CreateHbbTvParametrizedObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
							  slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val, slim_opaque in_id)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateSimpleObj(self=0x%08X, in_engine=0x%08X, in_parent=0x%08X, in_token=0x%08X, in_read_only=%d, in_attr=%d, in_iftype=%03d, out_val=0x%08X",
		self, in_engine, in_parent, in_token, in_read_only, in_attr, in_iftype, out_val));
#endif
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */
	
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_HBBTV_PARAMETRIZED_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fHbbTvParametrizedObj.fParent = in_parent;
	entry.fHbbTvParametrizedObj.fToken = in_token;
	entry.fHbbTvParametrizedObj.fuserData = in_id;
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindHbbTvParametrizedObjEntry), in_iftype, out_val);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("TDOMBind_CreateHbbTvObj() returns: obj=0x%08X", obj));
#endif
	return obj;
}
#endif
TDOMObj
TDOMBind_CreateHbbTvListObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateSimpleObj(self=0x%08X, in_engine=0x%08X, in_parent=0x%08X, in_token=0x%08X, in_read_only=%d, in_attr=%d, in_iftype=%03d, out_val=0x%08X",
		self, in_engine, in_parent, in_token, in_read_only, in_attr, in_iftype, out_val));
#endif
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_HBBTV_LIST;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fHbbTvList.fParent = in_parent;
	entry.fHbbTvList.fToken = in_token;
	entry.fHbbTvList.fLength = 0;
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindHbbTvListEntry), in_iftype, out_val);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("TDOMBind_CreateHbbTvObj() returns: obj=0x%08X", obj));
#endif
	return obj;
}

TDOMObj
TDOMBind_CreateHbbTvUniqueListObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
							slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
    SLIM_DP(("TDOMBind_CreateSimpleObj(self=0x%08X, in_engine=0x%08X, in_parent=0x%08X, in_token=0x%08X, in_read_only=%d, in_attr=%d, in_iftype=%03d, out_val=0x%08X",
		self, in_engine, in_parent, in_token, in_read_only, in_attr, in_iftype, out_val));
#endif
	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_LIST;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fHbbTvUniqueList.fParent = in_parent;
	entry.fHbbTvUniqueList.fToken = in_token;
	entry.fHbbTvUniqueList.fLength = 0;
	entry.fHbbTvUniqueList.fTickCount = slimGetTickCountPeer();
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
		sizeof(TDOMBindHbbTvUniqueListEntry), in_iftype, out_val);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
	SLIM_DP(("TDOMBind_CreateHbbTvObj() returns: obj=0x%08X", obj));
#endif
	return obj;
}

TDOMObj
TDOMBind_CreateHbbTvIndexedObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TString in_pix,
						  slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	slim_pix window_pix;
	TString	indexStr;

	engine_class = TScriptEngine_Class(in_engine);

	SLIM_ASSERT(in_iftype>=0);

	indexStr = String_NewTS(in_pix);

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fHbbTvIndexedObj.fParent = in_parent;
	entry.fHbbTvIndexedObj.fIndex = indexStr;
	window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);
	obj = TDOMBind_CreateBind(self, in_engine, &entry, window_pix,
		sizeof(TDOMBindHbbTvIndexedObjEntry), in_iftype, out_val);
	return obj;
}

#endif /* SLIM_CONFIG_USE_HBBTV */

static slim_short
TDOMBindEntry_GetFindMode(TDOMBindEntry *self)
{
	TDOMBindSimpleListEntry *list = (TDOMBindSimpleListEntry *)self;
	/* find mode */
	if (list->fToken == (TToken*)SLIM_TOKEN_DOM1A_childNodes) {
		return SLIM_DOM_TRAVERSE_MODE_CHILD;
	} else if (self->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByName) {
		SLIM_ASSERT(self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST);
		return SLIM_DOM_TRAVERSE_MODE_ATTR;
	} else if (self->fComplexList.fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByClassName) {
		SLIM_ASSERT(self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST);
		return SLIM_DOM_TRAVERSE_MODE_ATTR;
	} else if (list->fToken == (TToken*)SLIM_TOKEN_DOM1A_elements) {
		/* form input elements */
		return SLIM_DOM_TRAVERSE_MODE_INPUT;
	} else if (list->fToken == (TToken*)SLIM_TOKEN_DOM1A_action) {
		/* ugh!: form img elements */
		return SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE;
	} else if (list->fToken == (TToken*)SLIM_TOKEN_DOM1A_children) {
		return SLIM_DOM_TRAVERSE_MODE_ELEMENT_CHILDREN;
	} else if ((list->fToken == (TToken*)SLIM_TOKEN_DOM1A_rows) ||
		(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_rowIndex) ||
		(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_sectionRowIndex)) {
		return SLIM_DOM_TRAVERSE_MODE_ROWS;
	} else if (list->fToken == (TToken*)SLIM_TOKEN_DOM1A_cells ||
		list->fToken == (TToken*)SLIM_TOKEN_DOM1A_cellIndex) {
		return SLIM_DOM_TRAVERSE_MODE_CELLS;
	} else if (list->fToken == (TToken*)SLIM_TOKEN_DOM1A_document) {
		SLIM_ASSERT(self->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST);
		return SLIM_DOM_TRAVERSE_MODE_DOCPROP;
	} else {
		SLIM_ASSERT(self->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST);
		SLIM_ASSERT((list->fToken == (TToken*)SLIM_TOKEN_DOM1M_getElementsByTagName) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_all) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_childNodes) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_attributes) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_images) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_applets) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_links) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_forms) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_anchors) || 
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_areas) || 
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_embeds) || 
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_tBodies) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_rows) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_cells) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_index) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_rowIndex) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_sectionRowIndex) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_cellIndex) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_styleSheets) ||
					(list->fToken == (TToken*)SLIM_TOKEN_DOM1A_options));
		return SLIM_DOM_TRAVERSE_MODE_TAG;
	}
}

TDOMObj
DOMBind_CreateSimpleList(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						  slim_char *in_htel_name, slim_bool in_read_only, slim_bool in_attr,
						  slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix window_pix;
	engine_class = TScriptEngine_Class(in_engine);
	SLIM_ASSERT(in_iftype>=0);

	window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);
	bind = DOMBind_WindowTargetBind(self, window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}

	/* find dom bind from any object */
	
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_SIMPLE_LIST;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fSimpleList.fParent = in_parent;
	entry.fSimpleList.fToken = in_token;
	entry.fSimpleList.fHTMLElemName = in_htel_name;
	entry.fSimpleList.fLength = 0;
	entry.fSimpleList.fMode = TDOMBindEntry_GetFindMode(&entry);
	entry.fSimpleList.fFirstItem = slim_pix_nil;
	entry.fSimpleList.fLastItem = slim_pix_nil;
	entry.fSimpleList.fRecentItem.fItem = slim_pix_nil;
	entry.fSimpleList.fRecentItem.fNth = SLIM_DOM_RECENT_ITEM_UNKNOWN;
	TPageOutlineTraverse_Initialize(&entry.fSimpleList.fTrav, TDOMObj_GetTreePix(engine_class, in_parent), SLIM_DOWN);
	obj = TDOMBind_CreateBind(bind, in_engine, &entry, window_pix,
							  sizeof(TDOMBindSimpleListEntry), in_iftype, out_val);
	return obj;
}

TDOMObj
DOMBind_CreateTagNameList(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						  slim_char *in_uri, slim_char *in_local_name, slim_int in_bind_flag,
						  slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix window_pix;
	TFixedString uri, local_name;
	engine_class = TScriptEngine_Class(in_engine);
	SLIM_ASSERT(in_iftype>=0);

	window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);
	bind = DOMBind_WindowTargetBind(self, window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	if (in_uri) {
		uri = FixedString_NewCS(in_uri);
		if (!uri) {
			TScriptEngine_SetMemoryError(in_engine);
			return TDOMObj_Nil;
		}
	} else {
		uri = slim_nil;
	}
	if (in_local_name) {
		local_name = FixedString_NewCS(in_local_name);
		if (!local_name) {
			if (uri != slim_nil) {
				TFixedString_Delete(uri);
			}
			TScriptEngine_SetMemoryError(in_engine);
			return TDOMObj_Nil;
		}
	} else {
		local_name = slim_nil;
	}

	/* find dom bind from any object */
	
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_TAGNAME_LIST;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = (slim_short)in_bind_flag;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fTagNameList.fParent = in_parent;
	entry.fTagNameList.fToken = in_token;
	entry.fTagNameList.fNamespaceURI = uri;
	entry.fTagNameList.fLocalName = local_name;
	entry.fTagNameList.fLength = 0;
	entry.fTagNameList.fMode = SLIM_DOM_TRAVERSE_MODE_TAGNAME;
	entry.fTagNameList.fFirstItem = slim_pix_nil;
	entry.fTagNameList.fLastItem = slim_pix_nil;
	entry.fTagNameList.fRecentItem.fItem = slim_pix_nil;
	entry.fTagNameList.fRecentItem.fNth = SLIM_DOM_RECENT_ITEM_UNKNOWN;
	TPageOutlineTraverse_Initialize(&entry.fTagNameList.fTrav, TDOMObj_GetTreePix(engine_class, in_parent), SLIM_DOWN);
	obj = TDOMBind_CreateBind(bind, in_engine, &entry, window_pix,
							  sizeof(TDOMBindTagNameListEntry), in_iftype, out_val);
	return obj;
}

TDOMObj
TDOMBind_CreateComplexObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						  TFixedString in_arg, slim_bool in_read_only, slim_bool in_attr,
						  slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	TFixedString arg;
	engine_class = TScriptEngine_Class(in_engine);

	SLIM_ASSERT(in_iftype>=0);
	/* find dom bind from any object */

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_arg != slim_nil);
#endif
	arg = FixedString_NewFS(in_arg);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!arg)
		return TDOMObj_Nil;
#endif
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fComplexObj.fParent = in_parent;
	entry.fComplexObj.fToken = in_token;
	entry.fComplexObj.fArg = arg;
	obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
							  sizeof(TDOMBindComplexObjEntry), in_iftype, out_val);
	return obj;
}

TDOMObj
DOMBind_CreateComplexList(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_method_token,
						   slim_char *in_arg, slim_bool in_read_only, slim_bool in_attr,
						   slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TFixedString arg;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix window_pix;
	engine_class = TScriptEngine_Class(in_engine);
	SLIM_ASSERT(in_iftype>=0);

	window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);
	bind = DOMBind_WindowTargetBind(self, window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}

	/* find dom bind from any object */

	if (in_arg) {
		arg = FixedString_NewCS(in_arg);
		if (!arg) {
			TScriptEngine_SetMemoryError(in_engine);
			if (out_val)
				TDOMValue_SetUndefined(out_val);
			return TDOMObj_Nil;
		}
	} else {
		arg = slim_nil;
	}
	
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_COMPLEX_LIST;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	if (in_attr)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_ATTRTOKEN;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fComplexList.fParent = in_parent;
	entry.fComplexList.fToken = in_method_token;
	entry.fComplexList.fArg = arg;
	entry.fComplexList.fLength = 0;
	entry.fComplexList.fMode = TDOMBindEntry_GetFindMode(&entry);
	entry.fComplexList.fFirstItem = slim_pix_nil;
	entry.fComplexList.fLastItem = slim_pix_nil;
	entry.fComplexList.fRecentItem.fItem = slim_pix_nil;
	entry.fComplexList.fRecentItem.fNth = SLIM_DOM_RECENT_ITEM_UNKNOWN;
	TTreeTraverse_Initialize(&entry.fComplexList.fTrav, TDOMObj_GetTreePix(engine_class, in_parent), SLIM_DOWN);
	entry.fComplexList.fFoundOutlinePixById = slim_pix_nil;
	return TDOMBind_CreateBind(bind, in_engine, &entry, window_pix,
							   sizeof(TDOMBindComplexListEntry), in_iftype, out_val);
}

static slim_bool
TDOMBind_EntryNeedNotifiedReset(TDOMBind *self, TDOMBindEntry *in_entry)
{
	slim_bool need_notified;

	need_notified = slim_false;
	switch (in_entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_SIMPLE_LIST:
	case SLIM_DOM_BIND_TYPE_TAGNAME_LIST:
	case SLIM_DOM_BIND_TYPE_COMPLEX_LIST:
		need_notified = slim_true;
	default:
		break;
	}
	return need_notified;
}

static slim_bool
TDOMBind_EntryNeedNotifiedUnchain(TDOMBind *self, TDOMBindEntry *in_entry)
{
	slim_bool need_notified;

	need_notified = slim_false;
	switch (in_entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT:
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		need_notified = slim_true;
	default:
		break;
	}
	return need_notified;
}

static void
TDOMBind_ResetEntry(TDOMBind *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry,
	TNetDoc *in_netdoc, slim_pix in_mod_pix, slim_pix in_mod2_pix)
{
	TScriptEngineClass *engine_class = self->fScriptEngineClass;
	slim_pix pix, tree_pix;
	slim_bool reset;
	slim_int iftype;
	TPageOutline *outline;
	TNetDoc *netdoc;

	SLIM_ASSERT(TDOMBind_EntryNeedNotifiedReset(self, in_entry));

	if (in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_LIST) {
		SLIM_ASSERT(in_entry->fBase.fObj != slim_nil);
		iftype = TDOMObj_GetInterface(engine_class, in_entry->fBase.fObj);
		switch (iftype) {
		case SLIM_DOM1_IF_NodeList:
		case SLIM_DOM1_IF_HTMLCollection:
		case SLIM_DOM1_IF_HTMLOptionsCollection:
			break;
		default:
			/* no need to be reset. (ex. NamedNodeMap(a map of attr)) */
			return;
		}
	}

	TDOMObj_GetNetDocPix(engine_class, in_entry->fSimpleList.fParent, &netdoc, &tree_pix);
	if (netdoc != in_netdoc) {
		return;
	}
	if (in_entry->fSimpleList.fMode == SLIM_DOM_TRAVERSE_MODE_INPUT ||
		in_entry->fSimpleList.fMode == SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE) {
		/* always reset */
	} else {
		outline = TNetDoc_PageOutline(in_netdoc);
		reset = TPageOutline_IsAncestorOf(outline, tree_pix, in_mod_pix) ||
			(in_mod2_pix && TPageOutline_IsAncestorOf(outline, tree_pix, in_mod2_pix));
		if (!reset) {
			return;
		}
	}
	if (in_entry->fBase.fType == SLIM_DOM_BIND_TYPE_COMPLEX_LIST) {
		in_entry->fComplexList.fFoundOutlinePixById = slim_pix_nil;
	}
	TPageOutlineTraverse_Initialize(&in_entry->fSimpleList.fTrav, tree_pix, SLIM_DOWN);
	in_entry->fSimpleList.fLength = 0;
	pix = in_entry->fSimpleList.fFirstItem;
	while (pix != slim_pix_nil) {
		slim_pix next;
		TDOMBindListItem *item;
		item = TDOMBind_LocateListItem(self, pix);
		next = item->fNext;
		TDOMBind_UnlocateListItem(self, pix);
		TDOMBind_RemoveListItem(self, pix);
		pix = next;
	}
	in_entry->fSimpleList.fFirstItem = in_entry->fSimpleList.fLastItem = slim_pix_nil;
	in_entry->fSimpleList.fRecentItem.fItem = slim_pix_nil;
	in_entry->fSimpleList.fRecentItem.fNth = SLIM_DOM_RECENT_ITEM_UNKNOWN;
}

static void
TDOMBind_ChainEntry(TDOMBind *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry, TNetDoc *in_netdoc,
					slim_pix in_parent_pix, slim_pix in_before_pix, slim_pix in_pix)
{
	TScriptEngineClass *engine_class = self->fScriptEngineClass;
	TDOMBindRangeObjEntry *range_entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix start_cont, end_cont, start_pix, end_pix;
	slim_int type_id, cmp;
	
	outline = TNetDoc_PageOutline(in_netdoc);

	switch (in_entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		range_entry = (TDOMBindRangeObjEntry *)in_entry;
		
		TDOMObj_GetNetDoc(engine_class, range_entry->fBase.fObj, &netdoc);
		if (netdoc != in_netdoc || range_entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH) {
			return;
		}
		start_cont = range_entry->fStartContainer;
		end_cont = range_entry->fEndContainer;

		type_id = TPageOutline_ItemTypeID(outline, start_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			start_pix = (slim_pix)range_entry->fStartBound;
			if (start_cont != in_parent_pix) {
				break;
			}
			if (start_pix == slim_pix_nil) {
				if (in_before_pix != slim_pix_nil) {
					range_entry->fStartOffset++;
				} else {
					range_entry->fStartBound = (slim_opaque)in_pix;
				}
				break;
			}
			if (in_before_pix != slim_pix_nil) {
				cmp = TPageOutline_NodeCmp(outline, in_before_pix, SLIM_DOWN, start_pix, SLIM_DOWN);
				if (cmp == SLIM_NODE_CMP_PRECEDING) {
					range_entry->fStartOffset++;
				} else if (cmp == SLIM_NODE_CMP_EQUAL) {
					range_entry->fStartBound = (slim_opaque)in_pix;
				}
			}
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			return;
		}
		
		type_id = TPageOutline_ItemTypeID(outline, end_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			end_pix = (slim_pix)range_entry->fEndBound;
			if (end_cont != in_parent_pix) {
				break;
			}
			if (end_pix == slim_pix_nil) {
				if (in_before_pix != slim_pix_nil) {
					range_entry->fEndOffset++;
				} else {
					if (range_entry->fInvoker == SLIM_DOMRANGE_METHOD_INSERTNOE) {
						range_entry->fEndOffset++;
					} else {
						range_entry->fEndBound = (slim_opaque)in_pix;
					}
				}
				break;
			}
			if (in_before_pix != slim_pix_nil) {
				cmp = TPageOutline_NodeCmp(outline, in_before_pix, SLIM_DOWN, end_pix, SLIM_DOWN);
				if (cmp == SLIM_NODE_CMP_PRECEDING) {
					range_entry->fEndOffset++;
				} else if (cmp == SLIM_NODE_CMP_EQUAL) {
					if (range_entry->fInvoker == SLIM_DOMRANGE_METHOD_INSERTNOE) {
						range_entry->fEndOffset++;
					} else {
						range_entry->fEndBound = (slim_opaque)in_pix;
					}
				}
			}
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			return;
		}
	default:
		break;
	}
}

static void
TDOMBind_UnchainEntry(TDOMBind *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry,
	TNetDoc *in_netdoc, slim_pix in_tree_pix)
{
	TScriptEngineClass *engine_class = self->fScriptEngineClass;
	TDOMBindNodeIteratorObjEntry *iterator_entry;
	TDOMBindRangeObjEntry *range_entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	slim_pix pix, start_cont, end_cont, start_pix, end_pix, parent;
	slim_opaque start_bound, end_bound;
	slim_bool detached;
	slim_int dir, type_id, start_dir, end_dir, cmp, start_cmp, end_cmp, offset;

	outline = TNetDoc_PageOutline(in_netdoc);

	switch (in_entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT:
		iterator_entry = (TDOMBindNodeIteratorObjEntry *)in_entry;
		TDOMObj_GetNetDoc(engine_class, iterator_entry->fRoot, &netdoc);
		if (netdoc != in_netdoc || in_tree_pix == iterator_entry->fRootPix) {
			break;
		}
		if (in_tree_pix == iterator_entry->fCheckPix) {
			iterator_entry->fCheckPix = slim_pix_nil;
		}
		if (!TPageOutline_IsAncestorOf(outline, in_tree_pix, iterator_entry->fCurrentPix)) {
			break;
		}
		if (iterator_entry->fPosition == SLIM_LEFT) {
			TPageOutlineTraverse_Initialize(&trav, iterator_entry->fCurrentPix, SLIM_DOWN);
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);	/* for skip iterator_entry->fCurrentPix */
		} else {
			SLIM_ASSERT(iterator_entry->fPosition == SLIM_RIGHT);
			TPageOutlineTraverse_Initialize(&trav, iterator_entry->fCurrentPix, SLIM_UP);
			TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);	/* for skip iterator_entry->fCurrentPix */
		}
		
		for (;;) {
			if (TPageOutlineTraverse_Visited(&trav, iterator_entry->fRootPix, SLIM_UP)) {
				if (iterator_entry->fPosition == SLIM_LEFT) {
					/* A   B   C * [D] */
					/* in_tree_pix is lastChild of iterator_entry->fRootPix */
					TPageOutlineTraverse_Initialize(&trav, iterator_entry->fCurrentPix, SLIM_UP);
					TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);	/* for skip iterator_entry->fCurrentPix */
					for (;;) {
						if (TPageOutlineTraverse_Visited(&trav, iterator_entry->fRootPix, SLIM_UP)) {
							/* A * [B]  => [A] * */
							iterator_entry->fCurrentPix = iterator_entry->fRootPix;
							iterator_entry->fPosition = SLIM_RIGHT;
							return;
						}
						TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
						if (dir == SLIM_UP && !TPageOutline_IsAncestorOf(outline, in_tree_pix, pix)) {
							/* A   B   C * [D] => A   B   [C] * */
							iterator_entry->fCurrentPix = pix;
							iterator_entry->fPosition = SLIM_RIGHT;
							return;
						}
					}
				} else {
					SLIM_ASSERT(slim_false);
					/* for safety */
					SLIM_ASSERT(iterator_entry->fPosition == SLIM_RIGHT);
					iterator_entry->fCurrentPix = iterator_entry->fRootPix;
				}
				return;
			}
			if (iterator_entry->fPosition == SLIM_LEFT) {
				TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
				if (dir == SLIM_DOWN && !TPageOutline_IsAncestorOf(outline, in_tree_pix, pix)) {
					iterator_entry->fCurrentPix = pix;
					return;
				}
			} else {
				SLIM_ASSERT(iterator_entry->fPosition == SLIM_RIGHT);
				TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
				if (dir == SLIM_UP && !TPageOutline_IsAncestorOf(outline, in_tree_pix, pix)) {
					iterator_entry->fCurrentPix = pix;
					return;
				}
			}
		}
		break;
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		TDOMObj_GetNetDoc(engine_class, in_entry->fBase.fObj, &netdoc);
		if (netdoc != in_netdoc) {
			return;
		}
		range_entry = (TDOMBindRangeObjEntry *)in_entry;
		detached = range_entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		start_cont = range_entry->fStartContainer;
		start_bound = range_entry->fStartBound;
		end_cont = range_entry->fEndContainer;
		end_bound = range_entry->fEndBound;
		if (detached) {
			return;
		}
		type_id = TPageOutline_ItemTypeID(outline, start_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			start_pix = (slim_pix)start_bound;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			start_pix = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			return;
		}

		type_id = TPageOutline_ItemTypeID(outline, end_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			end_pix = (slim_pix)end_bound;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			end_pix = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			return;
		}
		start_dir = end_dir = SLIM_DOWN;
		if (start_pix == slim_pix_nil) {
			start_pix = start_cont;
			start_dir = SLIM_UP;
		}
		if (end_pix == slim_pix_nil) {
			end_pix = end_cont;
			end_dir = SLIM_UP;
		}
		parent = TPageOutline_ParentItem(outline, in_tree_pix);
		offset = 0;
		pix = TPageOutline_FirstChild(outline, parent);
		while (pix != slim_pix_nil) {
			if (pix == in_tree_pix) {
				break;
			}
			pix = TPageOutline_NextItem(outline, pix);
			offset++;
		}
		cmp = TPageOutline_NodeCmp(outline, start_pix, start_dir, in_tree_pix, SLIM_UP);
		start_cmp = TPageOutline_NodeCmp(outline, start_pix, start_dir, in_tree_pix, SLIM_DOWN);
		if (cmp == SLIM_NODE_CMP_FOLLOWING && start_cmp == SLIM_NODE_CMP_FOLLOWING) {
			/* in_tree_pix is before start_pix */
			if (parent == start_cont) {
				range_entry->fStartOffset--;
			}
			if (parent == end_cont) {
				range_entry->fEndOffset--;
			}
			break;
		}
		cmp = TPageOutline_NodeCmp(outline, end_pix, end_dir, in_tree_pix, SLIM_DOWN);
		end_cmp = TPageOutline_NodeCmp(outline, end_pix, end_dir, in_tree_pix, SLIM_UP);
		if (cmp == SLIM_NODE_CMP_PRECEDING && end_cmp == SLIM_NODE_CMP_PRECEDING) {
			/* in_tree_pix is after end_pix */
			break;
		}
		switch (start_cmp) {
		case SLIM_NODE_CMP_PRECEDING:
			switch (end_cmp) {
			case SLIM_NODE_CMP_PRECEDING:
			case SLIM_NODE_CMP_EQUAL:
				/* end_bound is descendant of in_tree_pix */
				range_entry->fEndContainer = parent;
				range_entry->fEndOffset = offset;
				range_entry->fEndBound = (slim_opaque)TPageOutline_NextItem(outline, in_tree_pix);
				break;
			case SLIM_NODE_CMP_FOLLOWING:
				/* in_tree_pix is between start_bound and end_bound. */
				if (parent == end_cont) {
					range_entry->fEndOffset--;
				}
				break;
			case SLIM_NODE_CMP_DIFFERENT_TREE:
			default:
				SLIM_ASSERT(slim_false);
				return;
			}
			break;
		case SLIM_NODE_CMP_FOLLOWING:
		case SLIM_NODE_CMP_EQUAL:
			switch (end_cmp) {
			case SLIM_NODE_CMP_PRECEDING:
			case SLIM_NODE_CMP_EQUAL:
				/* start_bonud and end_bound is descendant of in_tree_pix */
				range_entry->fStartContainer = range_entry->fEndContainer = parent;
				range_entry->fStartOffset = range_entry->fEndOffset = offset;
				range_entry->fStartBound = range_entry->fEndBound = (slim_opaque)TPageOutline_NextItem(outline, in_tree_pix);
				break;
			case SLIM_NODE_CMP_FOLLOWING:
				/* start_bound is descendant of in_tree_pix */
				range_entry->fStartContainer = parent;
				range_entry->fStartOffset = offset;
				range_entry->fStartBound = (slim_opaque)TPageOutline_NextItem(outline, in_tree_pix);
				if (parent == end_cont) {
					range_entry->fEndOffset--;
				}
				break;
			case SLIM_NODE_CMP_DIFFERENT_TREE:
			default:
				SLIM_ASSERT(slim_false);
				return;
			}
			break;
		case SLIM_NODE_CMP_DIFFERENT_TREE:
			/* do nothing */
		default:
			return;
		}
		break;
	default:
		break;
	}
}

static void
TDOMBind_SplitTextEntry(TDOMBind *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry,
	TNetDoc *in_netdoc, slim_pix in_parent_pix, slim_pix in_pix, slim_pix in_new_pix)
{
	TScriptEngineClass *engine_class = self->fScriptEngineClass;
	TDOMBindRangeObjEntry *range_entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_int start_offset, end_offset, len, charset;
	TOutlineItem *item;
	TI18NString i18n_str;
	slim_char *str;

	outline = TNetDoc_PageOutline(in_netdoc);
	
	switch (in_entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		range_entry = (TDOMBindRangeObjEntry *)in_entry;

		TDOMObj_GetNetDoc(engine_class, range_entry->fBase.fObj, &netdoc);
		if (netdoc != in_netdoc ||
			range_entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH ||
			range_entry->fStartContainer != in_pix && range_entry->fEndContainer != in_pix) {
			return;
		}

		start_offset = (slim_int)range_entry->fStartBound;
		end_offset = (slim_int)range_entry->fEndBound;

		item = TPageOutline_LockItem(outline, in_pix);
		len = item->uText.fLength;
		TPageOutline_UnlockItem(outline, in_pix);

		charset = TPageOutline_ContentStringCharSet(outline);

		item = TPageOutline_LockItem(outline, in_new_pix);
		str = TPageOutline_LockContentString(outline, item->uText.fOffset);
		TI18NString_Init(&i18n_str, (slim_byte *)str, item->uText.fLength, charset);

		if ((range_entry->fStartContainer == in_pix) && (len < start_offset)) {			
			range_entry->fStartContainer = in_new_pix;
			start_offset = start_offset - len;
			range_entry->fStartBound = (slim_opaque)start_offset;
			range_entry->fStartOffset = TI18NString_BytesToChars(&i18n_str, start_offset, slim_nil, slim_nil);
		}
		if ((range_entry->fEndContainer == in_pix) && (len < end_offset)) {
			range_entry->fEndContainer = in_new_pix;
			end_offset = end_offset - len;
			range_entry->fEndBound = (slim_opaque)end_offset;
			range_entry->fEndOffset = TI18NString_BytesToChars(&i18n_str, end_offset, slim_nil, slim_nil);
		}
		TPageOutline_UnlockContentString(outline);
		TPageOutline_UnlockItem(outline, in_new_pix);
		break;
	default:
		break;
	}
}

static void
TDOMBind_ReplaceTextDataEntry(TDOMBind *self, slim_pix in_entry_pix, TDOMBindEntry *in_entry, TNetDoc *in_netdoc,
					   slim_pix in_tree_pix, slim_int in_offset, slim_int in_count, slim_int in_data_len)
{
	TScriptEngineClass *engine_class = self->fScriptEngineClass;
	TDOMBindRangeObjEntry *range_entry;
	TPageOutline *outline;
	TNetDoc *netdoc;
	TOutlineItem *item;
	slim_pix start_cont, end_cont;
	slim_int start_offset, end_offset, offset, charset, len;
	TI18NString i18n_str;
	slim_char *str;

	outline = TNetDoc_PageOutline(in_netdoc);
	
	switch (in_entry->fBase.fType) {
	case SLIM_DOM_BIND_TYPE_RANGE_OBJECT:
		range_entry = (TDOMBindRangeObjEntry *)in_entry;
		TDOMObj_GetNetDoc(engine_class, in_entry->fBase.fObj, &netdoc);
		if (netdoc != in_netdoc ||
			range_entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH ||
			(range_entry->fStartContainer != in_tree_pix && range_entry->fEndContainer != in_tree_pix)) {
			return;
		}

		start_cont = range_entry->fStartContainer;
		start_offset = (slim_int)range_entry->fStartBound;
		end_cont = range_entry->fEndContainer;
		end_offset = (slim_int)range_entry->fEndBound;

		charset = TPageOutline_ContentStringCharSet(outline);
		item = TPageOutline_LocateItem(outline, in_tree_pix);
		len = item->uText.fLength;
		str = TPageOutline_LockContentString(outline, item->uCharacterData.fOffset);
		TI18NString_Init(&i18n_str, (slim_byte *)str, len, charset);
		TPageOutline_UnlockContentString(outline);
		TPageOutline_UnlocateItem(outline, in_tree_pix);

		offset = in_offset + in_count;
		if (start_cont == in_tree_pix && in_offset < start_offset) {
			if (offset < start_offset) {
				start_offset += in_data_len - in_count;
			} else {
				start_offset = in_offset;
			}
			range_entry->fStartBound = (slim_opaque)start_offset;
			range_entry->fStartOffset = TI18NString_BytesToChars(&i18n_str, start_offset, slim_nil, slim_nil);
		}
		if (end_cont == in_tree_pix && in_offset < end_offset) {
			if (offset < end_offset) {
				end_offset += in_data_len - in_count;
			} else {
				end_offset = in_offset;
			}
			range_entry->fEndBound = (slim_opaque)end_offset;
			range_entry->fEndOffset = TI18NString_BytesToChars(&i18n_str, end_offset, slim_nil, slim_nil);
		}
		break;
	}
}

TDOMObj
DOMBind_CreateIndexedObj(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, slim_pix in_pix,
						  slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	slim_pix window_pix;
	TDOMBind *bind;
	engine_class = TScriptEngine_Class(in_engine);

	SLIM_ASSERT(in_iftype>=0);

	window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);
	bind = DOMBind_WindowTargetBind(self, window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		if (out_val)
			TDOMValue_SetUndefined(out_val);
		return TDOMObj_Nil;
	}
	/* find dom bind from any object */
	
	entry.fBase.fType = SLIM_DOM_BIND_TYPE_INDEXED_OBJECT;
	/* inherits parent's read/write ability, if READWRITE is specified (if READONLY, override) */
	/* entry.fReadOnly = ((in_read_only == SLIM_DOM_READWRITE) ? TDOMObj_GetReadOnly(in_parent) : SLIM_DOM_READONLY); */
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	if (in_read_only)
		entry.fBase.fFlag |= SLIM_DOM_BIND_FLAG_READONLY;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fIndexedObj.fParent = in_parent;
	entry.fIndexedObj.fIndex = in_pix;
	obj = TDOMBind_CreateBind(bind, in_engine, &entry, window_pix,
							  sizeof(TDOMBindIndexedObjEntry), in_iftype, out_val);
	return obj;
}

TDOMObj
DOMBind_CreateAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent, slim_bool in_read_only,
						   TDOMValue *out_val)
{
	TDOMBind *parent_bind;
	TDOMBindClass *parent_bind_class;
	slim_pix parent_pix;
	TDOMBindEntry *parent_entry;
	TDOMObj obj = TDOMObj_Nil;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);
	
	parent_bind_class = TScriptEngineClass_GetBindClass(engine_class);
	TDOMObj_GetBindAndBindPix(engine_class, in_parent, &parent_bind, &parent_pix);
	parent_entry = TDOMBind_LockEntry(parent_bind, parent_pix);
	SLIM_ASSERT(parent_entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
	SLIM_ASSERT(DOMBind_GetNodeType(parent_bind_class, TDOMObj_GetInterface(engine_class, parent_entry->fBase.fObj)) ==
				SLIM_DOM_C_Node_ELEMENT_NODE);
	
	if (!parent_entry->fNode.fAttrList) {
		/* create attr node list (simulate as if element is accessed by .attributes property) */
		obj = DOMBind_CreateSimpleList(parent_bind_class, in_engine, parent_entry->fBase.fObj,
										&SLIM_TOKEN_DOM1A_attributes->fBase, slim_nil,
										in_read_only, slim_true, SLIM_DOM1_IF_NamedNodeMap, slim_nil);
		if (obj)
			parent_entry->fNode.fAttrList = TDOMObj_GetBindPix(engine_class, obj);
	} else {
		TDOMBindEntry *list_entry;
		list_entry = TDOMBind_LocateEntry(parent_bind, parent_entry->fNode.fAttrList);
		obj = list_entry->fBase.fObj;
		TDOMBind_UnlocateEntry(parent_bind, parent_entry->fNode.fAttrList);
	}
	TDOMBind_UnlockEntry(parent_bind, parent_pix);
	if (out_val) {
		if (!TDOMObj_IsNil(obj)){
			TDOMValue_SetObj(out_val, engine_class, obj);
		}else{
			TDOMValue_SetNull(out_val);
		}
	}
	return obj;
}

slim_bool
DOMBind_CheckCreatedAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *parent_bind;
	TDOMBindClass *parent_bind_class;
	slim_pix parent_pix;
	TDOMBindEntry *parent_entry;
	slim_bool update;

	parent_bind_class = TScriptEngineClass_GetBindClass(engine_class);
	TDOMObj_GetBindAndBindPix(engine_class, in_parent, &parent_bind, &parent_pix);
	parent_entry = TDOMBind_LocateEntry(parent_bind, parent_pix);
	SLIM_ASSERT(parent_entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
	SLIM_ASSERT(DOMBind_GetNodeType(parent_bind_class, TDOMObj_GetInterface(engine_class, parent_entry->fBase.fObj)) ==
				SLIM_DOM_C_Node_ELEMENT_NODE);
	if (!parent_entry->fNode.fAttrList) {
		update = slim_false;
	} else {
		update = slim_true;
	}
	TDOMBind_UnlocateEntry(parent_bind, parent_pix);
	return update;
}

TDOMObj
DOMBind_PeekCreatedAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *parent_bind;
	TDOMBindClass *parent_bind_class;
	slim_pix parent_pix;
	TDOMBindEntry *parent_entry;
	TDOMObj obj;

	parent_bind_class = TScriptEngineClass_GetBindClass(engine_class);
	TDOMObj_GetBindAndBindPix(engine_class, in_parent, &parent_bind, &parent_pix);
	parent_entry = TDOMBind_LocateEntry(parent_bind, parent_pix);
	SLIM_ASSERT(parent_entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODE);
	SLIM_ASSERT(DOMBind_GetNodeType(parent_bind_class, TDOMObj_GetInterface(engine_class, parent_entry->fBase.fObj)) ==
				SLIM_DOM_C_Node_ELEMENT_NODE);
	if (!parent_entry->fNode.fAttrList) {
		obj = TDOMObj_Nil;
	} else {
		TDOMBindEntry *list_entry;
		list_entry = TDOMBind_LocateEntry(parent_bind, parent_entry->fNode.fAttrList);
		obj = list_entry->fBase.fObj;
		TDOMBind_UnlocateEntry(parent_bind, parent_entry->fNode.fAttrList);
	}
	TDOMBind_UnlocateEntry(parent_bind, parent_pix);
	return obj;
}

TScriptEngineContext
TDOMBind_Context(TDOMBind *self)
{
	return self->fScriptEngineContext;
}

TDOMObj
TDOMBind_ContextObject(TDOMBind *self)
{
	TDOMObj context_object;
	context_object = TScriptEngineContext_ContextObject(self->fScriptEngineContext);
	return context_object;
}

void
TDOMBind_ZapCommands(TDOMBind *self)
{
	TBrowserPane *pane = self->fSelfPane;

	TBrowser_ZapJSRelatedCommands(pane->fBrowserWindow->fApp, pane);
	TDOMBind_ClearLocalParams(self);
}

void
TScriptEngine_DetermineInvoker(TScriptEngine self, TDOMObj in_obj, TInvokerInfo *out_info)
{
	TBrowserPane *pane;
	TDOMBind *bind;
	TPageDepot *depot;
	TPageEvent *event;
	TPageThread *page_thread;
	slim_int invoker, event_type, ex_info;
	slim_pix page_thread_pix, event_pix;

	bind = TScriptEngine_GetBind(self);
	pane = bind->fSelfPane;
	depot = TBrowserPane_PageDepot(pane);

	TInvokerInfo_Initialize(out_info);
	ex_info = 0;

	/* onXXX event handlers or javascript: or <script defer>*/
	if (TPageDepot_IsEventThreadRunning(depot, (slim_opaque)self, &event_type, &page_thread_pix)) {
		event_pix = TPageDepot_ParentItem(depot, page_thread_pix);
		event = TPageDepot_LocateItem(depot, event_pix);
		if (event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_HAS_INVOKER_INFO)
			TInvokerInfo_Duplicate(out_info, &event->u.Object.fInvokerInfo);
		else
			TInvokerInfo_Initialize(out_info);
		TPageDepot_UnlocateItem(depot, event_pix);
		if (event_type == SLIM_PAGEEVENT_TYPEID_SCRIPT_SCHEME) {
			page_thread = TPageDepot_LocateItem(depot, page_thread_pix);
			switch(page_thread->uExecute.fType) {
			case SLIM_PAGETHREAD_SCHEME:
				invoker = SLIM_INVOKER_SCRIPT_URL_SCHEME;
				ex_info = (page_thread->uScheme.fRequestFlag & SLIM_CONTENT_BYMASK);
				break;
			case SLIM_PAGETHREAD_TIMER:
				invoker = SLIM_INVOKER_SCRIPT_TIMER;
				break;
			case SLIM_PAGETHREAD_ELEMENT:
				if (page_thread->uElement.fThreadFlag & SLIM_PAGETHREAD_FLAG_MANUAL) {
					invoker = SLIM_INVOKER_SCRIPT_ELEMENT;
				} else {
					invoker = SLIM_INVOKER_SCRIPT_DEFER;
				}
				break;
			case SLIM_PAGETHREAD_USERSCRIPT:
				invoker = SLIM_INVOKER_SCRIPT_USER;
				break;
			default:
				SLIM_ASSERT(slim_false);
				invoker = SLIM_INVOKER_NOT_SCRIPT;
				break;
			}
			TPageDepot_UnlocateItem(depot, page_thread_pix);
		} else {
			invoker = SLIM_INVOKER_SCRIPT_EVENT_HANDLER;
			ex_info = event_type;
		}
		TInvokerInfo_SetInvoker(out_info, invoker, ex_info, (slim_opaque)self);
		return;
	}
	SLIM_ASSERT(slim_false);
}

void
TScriptEngine_ClearInterruptScript(TScriptEngine self, TNetDoc *in_netdoc)
{
	in_netdoc->fAppendScriptElement = slim_pix_nil;
	in_netdoc->fScriptType = SLIM_FLAG_NONE;
	in_netdoc->fCurrentEventScript = slim_pix_nil;
}

void
TScriptEngine_PrepareInterruptScript(TScriptEngine self, TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_invoker)
{
	slim_int event_type;
	slim_pix page_thread_pix;
	TPageDepot *depot, *this_depot;
	TDOMBind *bind;
	TBrowserPane *pane;
	
	this_depot = TNetDoc_PageDepot(in_netdoc);
	bind = TScriptEngine_GetBind(self);
	pane = bind->fSelfPane;
	if (pane == slim_nil) {
		return;
	}
	depot = TBrowserPane_PageDepot(pane);
	if (this_depot != depot) {
		SLIM_ASSERT(in_netdoc->fScriptType == SLIM_FLAG_NONE);
		SLIM_ASSERT(in_netdoc->fAppendScriptElement == slim_pix_nil);
		SLIM_ASSERT(in_netdoc->fCurrentEventScript == slim_pix_nil);
		return;
	}

	in_netdoc->fScriptType = SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_READY;
	in_netdoc->fAppendScriptElement = in_pix;
	switch (in_invoker) {
	case SLIM_INVOKER_SCRIPT_EVENT_HANDLER:
	case SLIM_INVOKER_SCRIPT_TIMER:
		if (TPageDepot_IsEventThreadRunning(depot, (slim_opaque)self, &event_type, &page_thread_pix)) {
			in_netdoc->fCurrentEventScript = page_thread_pix;
		} else {
			SLIM_ASSERT(slim_false);
			TScriptEngine_ClearInterruptScript(self, in_netdoc);
		}
		break;
	case SLIM_INVOKER_SCRIPT_ELEMENT:
		/* for guard */
		in_netdoc->fCurrentEventScript = slim_pix_nil;
		break;
	case SLIM_INVOKER_SCRIPT_URL_SCHEME:
	case SLIM_INVOKER_SCRIPT_DEFER:
	case SLIM_INVOKER_SCRIPT_USER:
	case SLIM_INVOKER_NOT_SCRIPT:
	default:
		/* not interrupt */
		TScriptEngine_ClearInterruptScript(self, in_netdoc);
		break;
	}
}

void
TScriptEngine_DocumentWrite(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_ln)
{
	TDOMValue v;
	TDOMBind *bind;
	TDOMStringFormatCookie cookie;
	slim_int i, argc, len, err;
	slim_char *ptr;
	TDOMString str;
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	if (TScriptEngine_FrameUserState(self) != SLIM_DOM_FRAME_USERSTATE_INIT) {
		SLIM_LOG_FUNCENTER(TNetDoc, DocumentWriteProgress, netdoc, (""));
		err = TNetDoc_DocumentWriteProgress(netdoc, (slim_opaque)self);
		SLIM_LOG_FUNCEXIT(("ret=%d", err));
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(self);
		} else if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(self);
		} else {
			TScriptEngine_SetReturn_void(self);
		}
		return;
	}

	str = DOMString_NewSS(slim_nil, 0);
	if (!str) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	err = SLIM_E_OK;
	argc = TDOMArgs_Length(in_argv);
	TJSString_StartFormat(str, &cookie);
	for (i = 0; i < argc; i++) {
		TDOMArgs_GetItem(in_argv, i, &v);
		if (!TDOMString_FormatTDOMValue(self, str, &cookie, &v)) {
			err = SLIM_E_NOMEM;
		}
	}
	if (in_ln) {
		if (!TDOMString_FormatCS(str, &cookie, SLIM_T("\n"))) {
			err = SLIM_E_NOMEM;
		}
	}
	len = TDOMString_EndFormat(str, &cookie);
	if (err == SLIM_E_OK) {
		bind = TScriptEngine_GetBind(self);
		ptr = TDOMString_Lock(str);
#ifdef SLIM_CONFIG_USE_INTERNAL_LOGGING
		SLIM_DOM_DP(bind, ("DOMBind::docuementWrite ==========="));
		SLIM_DOM_DP(bind, ("    %s", ptr));
#endif
		err = TNetDoc_DocumentWrite(netdoc, ptr, len,
			TBrowserPane_InternalCharSet(bind->fSelfPane), (slim_opaque)self,
			TBrowserPane_URL(bind->fSelfPane), (TBrowserPane_NetDoc(bind->fSelfPane) == netdoc));
		TDOMString_Unlock(str);
	}
	TDOMString_Delete(str);

	if (err == SLIM_E_WOULDBLOCK) {
		/* from script tag */
		TScriptEngine_SetFrameUserState(self, SLIM_DOM_FRAME_USERSTATE_INIT + 1);
		TScriptEngine_WouldBlock(self);
	} else if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
	} else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
	} else {
		TScriptEngine_SetReturn_void(self);
	}
}

void
TScriptEngine_DocumentOpen(TScriptEngine self, TDOMObj in_obj, slim_int in_mime_type)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_int err;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	err = TNetDoc_OpenDocumentWrite(netdoc, (slim_opaque)self, in_mime_type);
	if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
	} else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
	} else {
		SLIM_ASSERT(err == SLIM_E_OK);
		TScriptEngine_SetReturn_void(self);
	}
}

slim_int
TScriptEngine_DocumentClose(TScriptEngine self, TDOMObj in_obj, TContent *out_content)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_int err;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		*out_content = slim_nil;
		return SLIM_E_OK;
	}
	err = TNetDoc_CloseDocumentWrite(netdoc, (slim_opaque)self, out_content);
	if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return err;
	} else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return err;
	} else {
		SLIM_ASSERT(err == SLIM_E_OK);
		return SLIM_E_OK;
	}
}

slim_int
TScriptEngine_CheckDocumentCloseDone(TScriptEngine self, TDOMObj in_obj, TContent in_content)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_pix window_pix;
	TDOMBindWindow *window;
	TBrowserPane *pane;
	slim_bool deleted;

	engine_class = TScriptEngine_Class(self);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	window = DOMBind_LocateItem(bind_class, window_pix);
	pane = window->fPane;
	deleted = TDOMBindWindow_IsDeleted(window);
	DOMBind_UnlocateItem(bind_class, window_pix);
	bind = TScriptEngine_GetBind(self);
	if (deleted || TBrowserPane_IsDescendantPane(bind->fSelfPane, pane))
		return SLIM_E_OK;
	if (pane->fNextContent == in_content) {
		if (TBrowserPane_IsDescendantPane(pane, bind->fSelfPane)){
#ifdef SLIM_CONFIG_DEBUG
			slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);
			SLIM_ASSERT(iftype == SLIM_DOM1_IF_HTMLDocument);
#endif
			return SLIM_E_OK;
		}
		TScriptEngine_WouldBlock(self);
		return SLIM_E_WOULDBLOCK;
	}
	if (pane->fContent == in_content) {
		if (TBrowserPane_IsStarted(pane) && 
			!(TBrowserPane_NetDoc(pane)->fFlag & SLIM_NETDOC_DONE)) {
			TScriptEngine_WouldBlock(self);
			return SLIM_E_WOULDBLOCK;
		}
	}
	return SLIM_E_OK;
}

slim_int
TScriptEngine_ChangeContent(TScriptEngine self, TDOMObj in_obj, TBrowserPane *in_pane, TBrowserPane *in_src,
							TURLString in_base_url, slim_int in_flag, slim_char *in_s, slim_int in_len)
{
	TContentRequest req;
	TURLString url_str;
	TInvokerInfo info;
	slim_int err, chset, to_chset;

	if (in_src) {
		chset = TBrowserPane_InternalCharSet(in_src);
		to_chset = TBrowserPane_OriginalCharSet(in_src);
	} else {
		chset = to_chset = SLIM_CHARSET_US_ASCII;
	}
	err = slim_www_make_html_url_nocdata(in_base_url, in_s, in_len, chset, to_chset,
										 &in_pane->fClass->fBrowser->fURLSchemeInfoClass,
										 &url_str, &chset);

	if (err == SLIM_E_OK) {
		/* Ugh!:POST */
		err = TContentRequest_I18NInitializeUS(&req, &in_pane->fClass->fBrowser->fContentClass, in_flag|SLIM_CONTENT_BY_SCRIPT, SLIM_CONTENT_METHOD_GET,
			TBrowserPane_URL(in_src), url_str, chset, in_src->fContent);
		TURLString_Delete(url_str);
	}
	if (err == SLIM_E_OK) {
		TScriptEngine_DetermineInvoker(self, in_obj, &info);
		TBrowserPane_SetLocationX(in_pane, in_src, &req, slim_pix_nil, &info);
		TContentRequest_Finalize(&req);
	} else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
	} else {
		/* SLIM_E_INVAL, do nothing */
	}

	return err;
}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
static void
TScriptEngine_AddVisitList(TBrowserPane *self)
{
	TURLString original_url, url;
	TBrowserVisitInfo visit_info;
	slim_bool add_visitedlist;
	TBrowserWindow *window;
	TPageOutline *outline;
	slim_int chset;
	slim_bool root;

	add_visitedlist = slim_true;
	window = TBrowserPane_BrowserWindow(self);

#ifdef SLIM_CONFIG_USE_WIDGET
	if (TBrowserWindow_WindowType(window) == SLIM_BRWIN_TYPE_WIDGET) {
		add_visitedlist = slim_false;
	}
#endif /* SLIM_CONFIG_USE_WIDGET */

	/* add orignal url and current url to visited list */
	if (add_visitedlist && self->fContent &&
	    (!TBrowserWindow_IsViewerMode(window)
	     || TViewerWindow_IsVisitListEnabled((TViewerWindow *)window))
		) {
		original_url = TContent_OriginalURL(self->fContent);
		if ((self->fSessionHistoryInfo != slim_nil) && (self->fSessionHistoryInfo->fPushURL != slim_nil))
			url = self->fSessionHistoryInfo->fPushURL;
		else
			url = TContent_URL(self->fContent);
		root = (self == TBrowserWindow_RootPane(window)) ? slim_true : slim_false;

		outline = TBrowserPane_PageOutline(self);
		if (outline)
			chset = TPageOutline_ContentStringCharSet(outline);
		else
			chset = SLIM_CHARSET_UNKNOWN;

		TBrowserVisitInfo_Initialize(&visit_info);
		visit_info.fFlag = SLIM_BRVISIT_FLAG_BROWSER;
		if (root) {
			visit_info.fFlag |= SLIM_BRVISIT_FLAG_ROOT_DOC;
		}
		visit_info.fRequestFlag = TContent_RequestFlag(self->fContent);
		visit_info.fReferer = TContent_RefererX(self->fContent);
		slim_time_currenttime(&visit_info.fVisitTime);
		visit_info.fContentSpec = TContent_ContentSpec(self->fContent);

		/* Ugh!: cannot treat multiple redirection */
		if (url && original_url && TURLString_EqualUS(url, original_url))
			original_url = slim_nil;
		if (original_url != slim_nil) {
			visit_info.fFlag |= SLIM_BRVISIT_FLAG_REDIRECT;
			visit_info.fURL = original_url;
			visit_info.fTitle = slim_nil;
			visit_info.fTitleCharSet = SLIM_CHARSET_UNKNOWN;
			TBrowserVisit_Add(&window->fClass->fBrowserVisit, &visit_info);
		}
		if (url != slim_nil) {
			visit_info.fFlag &= ~SLIM_BRVISIT_FLAG_REDIRECT;
			visit_info.fURL = url;
			if ((self->fSessionHistoryInfo != slim_nil) && (self->fSessionHistoryInfo->fPushTitle != slim_nil)) {
				visit_info.fTitle = self->fSessionHistoryInfo->fPushTitle;
			} else {
				visit_info.fTitle = self->fTitle;
			}
			visit_info.fTitleCharSet = chset;
			TBrowserVisit_Add(&window->fClass->fBrowserVisit, &visit_info);
		}
		TBrowserVisitInfo_Finalize(&visit_info);
	}
}

slim_int
TScriptEngine_PushStateX(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_replace_state)
{
	TPaneSessionHistory *session_history;
	TScriptEngineClass *engine_class;
	TDOMString str, anydata;
	TBrowserPane *pane;
	TBrowserWindow *bw;
	jsFValue *value;
	slim_int len, err = SLIM_E_OK;
	TString anydata_ss, title;
	TURLString push_url;

	SLIM_ASSERT(in_argv);

	len = TDOMArgs_Length(in_argv);
	if (len < 2) {
	/* Argument error, do nothing */
		return SLIM_E_OK;
	}
	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return SLIM_E_OK;
	}
	if (pane->fPaneFlag & (SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE)) {
		return SLIM_E_OK;
	}
	value = slim_memory_alloc(sizeof(jsFValue));
	if (value == slim_nil) {
		return SLIM_E_NOMEM;
	}
	TDOMArgs_GetItem(in_argv, 0, value);
	if (!TDOMValue_GCLock(engine_class, value)) {
		slim_memory_free(value);
		return SLIM_E_NOMEM;
	}

	anydata_ss = slim_nil;
	anydata = slim_nil;
	if (jsFValue_IsPrimitive(*value)) {
		anydata = TDOMArgs_ToString(self, in_argv, 0);
		if (anydata == slim_nil) {
			TDOMValue_GCUnlock(engine_class, value);
			slim_memory_free(value);
			return SLIM_E_NOMEM;
		}
		anydata_ss = String_NewSS(TDOMString_Lock(anydata), TDOMString_Length(anydata));
		TDOMString_Unlock(anydata);
		TDOMString_Delete(anydata);
		if (anydata_ss == slim_nil) {
			TDOMValue_GCUnlock(engine_class, value);
			slim_memory_free(value);
			return SLIM_E_NOMEM;
		}
	}

	str = TDOMArgs_ToString(self, in_argv, 1);
	if (str == slim_nil) {
		if (anydata_ss) {
			TString_Delete(anydata_ss);
		}
		TDOMValue_GCUnlock(engine_class, value);
		slim_memory_free(value);
		return SLIM_E_NOMEM;
	}
	title = String_NewSS(TDOMString_Lock(str), TDOMString_Length(str));
	TDOMString_Unlock(str);
	TDOMString_Delete(str);

	if (title == slim_nil) {
		if (anydata_ss) {
			TString_Delete(anydata_ss);
		}
		TDOMValue_GCUnlock(engine_class, value);
		slim_memory_free(value);
		return SLIM_E_NOMEM;
	}

	push_url = slim_nil;
	if (len > 2) {
		slim_int chset, to_chset;
		TURLString base_url, url_str;
		TURLSchemeInfoClass *schemeinfo;
		TDOMString url;

		url = TDOMArgs_ToString(self, in_argv, 2);
		if (url == slim_nil) {
			err = SLIM_E_NOMEM;
			goto error;
		} else if (TDOMString_Length(url) <= 0) {
			TDOMString_Delete(url);
		} else {
			chset = TBrowserPane_InternalCharSet(pane);
			to_chset = TBrowserPane_OriginalCharSet(pane);
			base_url = TContent_URL(pane->fContent);

			err = slim_www_make_html_url_nocdata(base_url, TDOMString_Lock(url), TDOMString_Length(url), chset, to_chset,
											 &pane->fClass->fBrowser->fURLSchemeInfoClass,
											 &push_url, &chset);

			TDOMString_Delete(url);
			if (err != SLIM_E_OK) {
				goto error;
			}
			url_str = TDOMObj_GetLocation(engine_class, in_obj);
			schemeinfo = TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(pane));
			if (url_str == slim_nil || !TURLString_CompareUS(url_str, push_url, (SLIM_URLSS_CMP_SCHEME|SLIM_URLSS_CMP_HOST|SLIM_URLSS_CMP_PORT))) {
				err = SLIM_E_EXCEPTION;
				goto error;
			} else if (!DOMUtil_CheckSameOriginPolicy(schemeinfo, url_str, push_url, slim_false)) {
				err = SLIM_E_EXCEPTION;
				goto error;
			}
		}
	}

	/* Update the session history of the browser pane. */
	session_history = TPaneSessionHistory_New();
	if (session_history == slim_nil) {
		err = SLIM_E_NOMEM;
		goto error;
	}

	session_history->fAnyData = (slim_opaque *)value;
	session_history->fAnyDataSS = anydata_ss;
	session_history->fAnyDataType = jsFValue_Type(*value);
	session_history->fPushTitle = title;
	session_history->fPushURL = push_url;

	pane->fSessionHistoryInfo = session_history;
	TBrowserPane_SetSessionHistory(pane);
	bw = TBrowserPane_BrowserWindow(pane);
	/* Update the page history and visit list. Notify the DOCCHANGE
	   state to the application to update its URL bar. */
	if (!in_replace_state) {
		TBrowserHistory_Add(&bw->fHistory, pane);
	} else {
		TBrowserHistory_UpdateEntry(&bw->fHistory, pane);
	}
	TScriptEngine_AddVisitList(pane);

	TBrowser_PostPaneState(TBrowserPane_Browser(pane), pane, SLIM_BROWSER_PANESTATE_DOCCHANGE);
	TBrowser_PostFrameSetState(TBrowserPane_Browser(pane), pane, SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED);
	/* Session history is deleleted because of another session history in order to apply to history's entry on same pane.
	 A life cycle of session history transfer from pane to history's entry. */
	TPaneSessionHistory_Delete(pane->fSessionHistoryInfo, TBrowserWindow_Browser(bw));
	pane->fSessionHistoryInfo = slim_nil;

	return SLIM_E_OK;

error:
	if (push_url) {
		TURLString_Delete(push_url);
	}
	if (anydata) {
		TDOMString_Delete(anydata);
	}
	TString_Delete(title);
	TString_Delete(anydata_ss);
	TDOMValue_GCUnlock(engine_class, value);
	slim_memory_free(value);
	return err;
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
slim_int
TScriptEngine_Replace(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_blank)
{
	TDOMString str;
	TURLString base_url;
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	slim_char *url_str;
	slim_int url_len, flag = SLIM_CONTENT_CACHE_USEDEFAULT, err;
	TDOMBind *bind;

	SLIM_ASSERT(in_argv);
	if (TDOMArgs_Length(in_argv) == 0) {
		return SLIM_E_OK;
	}
	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return SLIM_E_OK;
	}
	if (pane->fPaneFlag & (SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE)) {
		return SLIM_E_OK;
	}
	str = TDOMArgs_ToString(self, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!str) {
		TScriptEngine_ClearMemoryError(self);
		return SLIM_E_WOULDBLOCK;
	}
	bind = TScriptEngine_GetBind(self);
	/* Do not specify url of root pane of in_obj.
	   specify url of root pane of bind */
	SLIM_ASSERT(bind->fSelfPane);
	/* prevent page hijack at onunload. */
	if ((bind->fSelfPane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) && bind->fSelfPane == pane) {
		return SLIM_E_OK;
	}
	/* use binding url as base url */
	if (bind->fSelfPane->fContent) {
		base_url = TContent_URL(bind->fSelfPane->fContent);
		if (TURLString_IsAboutBlank(base_url)) {
			TBrowserPane *parent = bind->fSelfPane->fParent;
			while (parent) {
				if (parent->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_IFRAME_PARENT)) {
					break;
				}
				parent = parent->fParent;
			}
			if (parent && parent->fContent) {
				base_url = TContent_URL(parent->fContent);
			} else {
				base_url = slim_nil;
			}
		}
	} else {
		base_url = slim_nil;
	}
	/* replace (if not in_blank, DO NOT add to history) */
	if (!in_blank) {
		flag |= SLIM_CONTENT_CUR_HISTORY_INHIBIT;
	}

	url_str = TDOMString_Lock(str);
	url_len = TDOMString_Length(str);

	/* Replace does not set return value, except memory error is set in ChangeContent */
	err = TScriptEngine_ChangeContent(self, in_obj, pane, bind->fSelfPane, base_url, flag, url_str, url_len);
	/* Only need to handle SLIM_E_NOMEM specially for ChangeContent's return value */
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);
		err = SLIM_E_OK;
	}
	
	TDOMString_Unlock(str);
	TDOMString_Delete(str);
	
	return err;
}

slim_int
TScriptEngine_Reload(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv)
{
	slim_bool force = slim_false;
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	slim_int flag = SLIM_CONTENT_CACHE_USEDEFAULT, err;
	TDOMBind *bind;
	TInvokerInfo info;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return SLIM_E_OK;
	}
	if (pane->fPaneFlag & (SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE)) {
		return SLIM_E_OK;
	}
	bind = TScriptEngine_GetBind(self);

	if (in_argv && (TDOMArgs_Length(in_argv) > 0)) {
		force = TDOMArgs_ToBoolean(self, in_argv, 0);
		flag = SLIM_CONTENT_CACHE_REVALIDATE;
	}
	if (force) {
		flag = SLIM_CONTENT_CACHE_NOCACHE;
	}

	TScriptEngine_DetermineInvoker(self, in_obj, &info);

	err = TBrowserPane_Reload(pane, bind->fSelfPane, flag|SLIM_CONTENT_BY_SCRIPT, &info, slim_false /* not frame */);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
	}

	return err;
}

slim_int
TScriptEngine_HistoryBackForw(TScriptEngine self, TDOMObj in_obj, slim_int in_delta)
{
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TInvokerInfo info;
	
	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		return SLIM_E_OK;
	}
	if (in_delta == 0) {
		return TScriptEngine_Reload(self, in_obj, slim_nil);
	} else {
		TScriptEngine_DetermineInvoker(self, in_obj, &info);
		TBrowserHistory_QueryBackForwX(&pane->fBrowserWindow->fHistory, in_delta,
			SLIM_BRWCMD_HISTORY_BACKFORW_BY_SCRIPT, &info);
		return SLIM_E_OK;
	}
}

void
TScriptEngine_SetTimer(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_periodic)
{
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(self);

    if (TDOMArgs_Length(in_argv) >= 2) {

		TDOMBind *bind = TDOMObj_GetBind(engine_class, in_obj);
		TDOMBindClass *bind_class;
		TDOMString expr;
		slim_int msec, id;
		TDOMBindTimerEntry entry;
		TDOMObj func;
		TDOMValue val;

		TDOMBindTimerEntry_Tidy(&entry, slim_true);
		TDOMArgs_GetItem(in_argv, 0, &val);
		if (TDOMValue_IsFObj(&val)) {
		func = TDOMValue_FObj(&val);
		} else {
			func = slim_nil;
		}
		
		if (!TDOMArgs_ToNumber(self, in_argv, 1, &msec))
			return;

		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_void(self);
			return;
		}

		entry.fBind = bind;
		entry.fContext = TDOMBind_Context(bind);
		entry.fPageThread = slim_pix_nil;
		entry.fRemainTick = entry.fInterval = msec;
		entry.fFlag = SLIM_FLAG_NONE;
		if (in_periodic)
			entry.fFlag |= SLIM_DOM_TIMER_TYPE_PERIODIC;
		else
			entry.fFlag |= SLIM_DOM_TIMER_TYPE_ONESHOT;
		
		if (func) {
			entry.fFlag |= SLIM_DOM_TIMER_TYPE_FUNC;
			if (!TDOMArgsContainer_Initialize(&entry.fArgsExpr.fArgs)) {
				TScriptEngine_SetMemoryError(self);
				return;
			}
			/* memory error is set in lower level */
			if (!TScriptEngine_DupArgv(self, &entry.fArgsExpr.fArgs, in_argv, 0)) {
				TDOMArgsContainer_Finalize(engine_class, &entry.fArgsExpr.fArgs);
				return;
			}
			
		} else {
			entry.fFlag |= SLIM_DOM_TIMER_TYPE_EXPR;
			expr = TDOMArgs_ToString(self, in_argv, 0);
			if (!expr)
				return;
			entry.fArgsExpr.fExpr = DOMString_NewDS(expr);
			TDOMString_Delete(expr);
			if (!entry.fArgsExpr.fExpr) {
				TScriptEngine_SetMemoryError(self);
				return;
			}
		}
		/* memory error is set in lower level */
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		if (DOMBind_RegisterTimer(bind_class, &entry, &id)) {
			TScriptEngine_SetReturn_long(self, id);
		} else {
			if (func)
				TDOMArgsContainer_Finalize(engine_class, &entry.fArgsExpr.fArgs);
			TScriptEngine_SetReturn_void(self);
			return;
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(self), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
						"setInterval(), setTimeout()");
		TScriptEngine_SetReturn_void(self);
    }
}

void
TScriptEngine_ClearTimer(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(self);

    if (TDOMArgs_Length(in_argv) >= 1) {
		TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
		slim_int id;
		
		if (!TDOMArgs_ToNumber(self, in_argv, 0, &id)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		DOMBind_UnregisterTimer(bind_class, id);
	} else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(self), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
						"clearInterval(), clearTimeout()");
	}
	TScriptEngine_SetReturn_void(self);
}

slim_bool
TScriptEngine_Scroll(TScriptEngine self, TDOMObj in_obj, slim_int in_x, slim_int in_y, slim_bool in_to)
{
	TScriptEngineClass *engine_class;
	slim_int w, h;
	TBrowserPane *pane;
	TPageEditor *editor;
	TPageLayout *layout;
	slim_pix body_elem_pix;
	slim_bool check_wait;

	engine_class = TScriptEngine_Class(self);

	if (!TDOMObj_GetPane(engine_class, in_obj, &pane))
		return slim_true;

	editor = TBrowserPane_PageEditor(pane);
	layout = &pane->fPageLayout;

	if (editor->fElementRoot == slim_pix_nil) {
		body_elem_pix = slim_pix_nil;
	} else {
		body_elem_pix = TPageEditor_FirstChild(editor, editor->fElementRoot);
	}
	if (body_elem_pix == slim_pix_nil)
		return slim_true;

	w = TPageLayout_ContentWidth(layout);
	h = TPageLayout_ContentHeight(layout);
	if (in_to) {
		if (in_y > layout->fDisplayTop && in_y + h > layout->fDocumentHeight)
			check_wait = slim_true;
		else if (in_x > layout->fDisplayLeft && in_x + w > layout->fDocumentWidth)
			check_wait = slim_true;
		else
			check_wait = slim_false;
	} else {
		if (in_y > 0 && layout->fDisplayTop + h + in_y > layout->fDocumentHeight)
			check_wait = slim_true;
		else if (in_x > 0 && layout->fDisplayLeft + w + in_x > layout->fDocumentWidth)
			check_wait = slim_true;
		else
			check_wait = slim_false;
	}
	if (check_wait && !TPageEditor_ElementCheckFormatDone(editor, body_elem_pix)) {
		editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
		TScriptEngine_WouldBlock(self);
		return slim_false;
	}

	TPageLayout_DelayedScroll(layout, in_x, in_y, in_to, slim_true /* draw */);
	return slim_true;
}

TString
TScriptEngine_SetGetURL(TScriptEngine self, TDOMBindClass *in_bind_class, slim_char *in_info_str,
						TURLString in_url, TString in_fragment, TDOMValue *out_val, slim_bool in_get)
{
	slim_split_ss url_ss[SLIM_SPLITURL_SPLITS], ss, fragment_ss;
	slim_char *url_str;
	slim_int url_len, scheme_flag;
	TDOMString str;
	TDOM0AttrInfo *info;

	info = DOM0AttrInfo_CaseFindAsciiSS(in_info_str, slim_strlen(in_info_str));
	SLIM_ASSERT(info);
	
	if (in_url) {
		url_str = TURLString_Lock(in_url);
		url_len = TURLString_Length(in_url);
	} else {
		url_str = slim_nil;
		url_len = 0;
	}
	if (in_fragment) {
		fragment_ss.s = TString_Lock(in_fragment);
		fragment_ss.len = TString_Length(in_fragment);
	} else {
		fragment_ss.s = slim_nil;
		fragment_ss.len = 0;
	}
	URLSchemeInfo_SplitURLX(TBrowser_URLSchemeInfoClass(in_bind_class->fBrowser),
		url_str, url_len, url_ss, slim_nil, &scheme_flag, slim_nil, slim_nil);
	if (in_get) {
		if (info == SLIM_TOKEN_DOM0A_hash) {
			if (url_ss[SLIM_SPLITURL_FRAGMENT].len > 0)
				ss = url_ss[SLIM_SPLITURL_FRAGMENT];
			else
				ss = fragment_ss;
		} else if (info == SLIM_TOKEN_DOM0A_host) {
			/* host + port */
			ss.s = url_ss[SLIM_SPLITURL_HOST].s;
			ss.len = url_ss[SLIM_SPLITURL_PORT].s - url_ss[SLIM_SPLITURL_HOST].s  + url_ss[SLIM_SPLITURL_PORT].len;
		} else if (info == SLIM_TOKEN_DOM0A_hostname) {
			ss = url_ss[SLIM_SPLITURL_HOST];
		} else if (info == SLIM_TOKEN_DOM0A_href) {
			ss.s = url_str;
			ss.len = url_len;
		} else if (info == SLIM_TOKEN_DOM0A_pathname) {
			ss = url_ss[SLIM_SPLITURL_PATH];
			if (!(scheme_flag & SLIM_URL_SCHEMEFLAG_HIERARCHICAL))
				ss.len = 0;
		} else if (info == SLIM_TOKEN_DOM0A_port) {
			ss = url_ss[SLIM_SPLITURL_PORT];
		} else if (info == SLIM_TOKEN_DOM0A_protocol) {
			ss = url_ss[SLIM_SPLITURL_SCHEME];
		} else if (info == SLIM_TOKEN_DOM0A_search) {
			ss = url_ss[SLIM_SPLITURL_QUERY];
		} else {
			SLIM_ASSERT(slim_false);
			ss.s = slim_nil;
			ss.len = 0;
		}
		str = DOMString_NewSS(ss.s, ss.len);
		if (info == SLIM_TOKEN_DOM0A_href && fragment_ss.len != 0) {
			TDOMStringFormatCookie url;
			TDOMString_StartFormat(str, &url);
			TDOMString_FormatSS(str, &url, fragment_ss.s, fragment_ss.len);
			TDOMString_EndFormat(str, &url);
		}
		if (in_url)
			TURLString_Unlock(in_url);
		if (in_fragment)
			TString_Unlock(in_fragment);
		if (str) {
			if (!TDOMValue_SetNewDOMString(self, out_val, str)) {
				TDOMValue_SetUndefined(out_val);
				SLIM_ASSERT(0); /* ugh!; */
			}
		} else {
			TDOMValue_SetUndefined(out_val);
			TScriptEngine_SetMemoryError(self);
		}
		return slim_nil;
	} else {
		/* make new URL and set location with new URL */
		TString new_url;
		TStringFormatCookie cookie;
		slim_bool result;
		
		str = TDOMValue_ToDOMString(self, out_val);
		if (str == slim_nil) {
			if (in_url)
				TURLString_Unlock(in_url);
			if (in_fragment)
				TString_Unlock(in_fragment);
			TScriptEngine_SetMemoryError(self);
			return slim_nil;
		}

		ss.s = TDOMString_Lock(str);
		ss.len = TDOMString_Length(str);
		if (info == SLIM_TOKEN_DOM0A_hash) {
			url_ss[SLIM_SPLITURL_FRAGMENT] = ss;
		} else if (info == SLIM_TOKEN_DOM0A_host) {
			/* SLIM_SPLITURL_HOST = host + port, so ignore port part of current url_ss[SLIM_SPLITURL_PORT] */
			url_ss[SLIM_SPLITURL_HOST] = ss;
			url_ss[SLIM_SPLITURL_PORT].len = 0;
		} else if (info == SLIM_TOKEN_DOM0A_hostname) {
			url_ss[SLIM_SPLITURL_HOST] = ss;
		} else if (info == SLIM_TOKEN_DOM0A_href) {
			slim_int i;
			for (i=0; i<SLIM_SPLITURL_SPLITS; i++)
				url_ss[i].len = 0;
			url_ss[0] = ss;
		} else if (info == SLIM_TOKEN_DOM0A_pathname) {
			url_ss[SLIM_SPLITURL_PATH] = ss;
		} else if (info == SLIM_TOKEN_DOM0A_port) {
			url_ss[SLIM_SPLITURL_PORT] = ss;
		} else if (info == SLIM_TOKEN_DOM0A_protocol) {
			url_ss[SLIM_SPLITURL_SCHEME] = ss;
		} else if (info == SLIM_TOKEN_DOM0A_search) {
			url_ss[SLIM_SPLITURL_QUERY] = ss;
		} else {
			SLIM_ASSERT(slim_false);
		}
		new_url = String_NewSS(url_ss[SLIM_SPLITURL_SCHEME].s, url_ss[SLIM_SPLITURL_SCHEME].len);
		if (new_url == slim_nil)
			goto new_error;
		result = slim_true;
		TString_ContinueFormat(new_url, &cookie, url_ss[SLIM_SPLITURL_SCHEME].len);
		/* if protocol pert does not have ":", append ":" */
		if (info == SLIM_TOKEN_DOM0A_protocol && (url_ss[SLIM_SPLITURL_SCHEME].len <= 0 ||
		    url_ss[SLIM_SPLITURL_SCHEME].s[url_ss[SLIM_SPLITURL_SCHEME].len - 1] != SLIM_C(':')))
			result = result && TString_FormatChar(new_url, &cookie, SLIM_C(':'));
		if (url_ss[SLIM_SPLITURL_HOST].len > 0) {
			result = result && TString_FormatSS(new_url, &cookie, SLIM_T("//"), 2);
			if (url_ss[SLIM_SPLITURL_USERINFO].len > 0) {
				result = result && TString_FormatSS(new_url, &cookie, url_ss[SLIM_SPLITURL_USERINFO].s,
																	  url_ss[SLIM_SPLITURL_USERINFO].len);
				result = result && TString_FormatChar(new_url, &cookie, SLIM_C('@'));
			}
			result = result && TString_FormatSS(new_url, &cookie, url_ss[SLIM_SPLITURL_HOST].s,
																  url_ss[SLIM_SPLITURL_HOST].len);
			if (url_ss[SLIM_SPLITURL_PORT].len > 0) {
				result = result && TString_FormatChar(new_url, &cookie, SLIM_C(':'));
				result = result && TString_FormatSS(new_url, &cookie, url_ss[SLIM_SPLITURL_PORT].s,
																	  url_ss[SLIM_SPLITURL_PORT].len);
			}
		}
		/* if path part does not start with "/", append "/" */
		if (info == SLIM_TOKEN_DOM0A_pathname &&
			(url_ss[SLIM_SPLITURL_PATH].len <= 0 || url_ss[SLIM_SPLITURL_PATH].s[0] != SLIM_C('/')))
			result = result && TString_FormatChar(new_url, &cookie, SLIM_C('/'));
		result = result && TString_FormatSS(new_url, &cookie, url_ss[SLIM_SPLITURL_PATH].s,
															  url_ss[SLIM_SPLITURL_PATH].len);
		if (url_ss[SLIM_SPLITURL_QUERY].len > 0) {
			if (url_ss[SLIM_SPLITURL_QUERY].s[0] != SLIM_C('?'))
				result = result && TString_FormatChar(new_url, &cookie, SLIM_C('?'));
			result = result && TString_FormatSS(new_url, &cookie, url_ss[SLIM_SPLITURL_QUERY].s,
																  url_ss[SLIM_SPLITURL_QUERY].len);
		}
		if (url_ss[SLIM_SPLITURL_FRAGMENT].len > 0) {
			if (url_ss[SLIM_SPLITURL_FRAGMENT].s[0] != SLIM_C('#'))
				result = result && TString_FormatChar(new_url, &cookie, SLIM_C('#'));
			result = result && TString_FormatSS(new_url, &cookie, url_ss[SLIM_SPLITURL_FRAGMENT].s,
																  url_ss[SLIM_SPLITURL_FRAGMENT].len);
		}
		if (!result)
			goto format_error;
		TString_EndFormat(new_url, &cookie);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (in_url)
			TURLString_Unlock(in_url);
		if (in_fragment)
			TString_Unlock(in_fragment);
		return new_url;
		
	format_error:
		TString_EndFormat(new_url, &cookie);
		TString_Delete(new_url);
	new_error:
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (in_url)
			TURLString_Unlock(in_url);
		if (in_fragment)
			TString_Unlock(in_fragment);
		TScriptEngine_SetMemoryError(self);
		return slim_nil;
	}
}

static slim_int
TPageDepot_SubmitFormByScript(TPageDepot *self, slim_pix in_page_form, TInvokerInfo *in_invoker_info)
{
	TBrowserPane *pane;
	TContentRequest req;
	TPageForm *form;
	TURLString content_url, action_url;
	slim_int url_charset, err;
	
	pane = self->fPane;
	if (pane == slim_nil) {
		return SLIM_E_GENERIC;
	}
	if (pane->fNextContent != slim_nil) {
		err = TPageDepot_MakePageFormActionURL(self, in_page_form, &action_url, &url_charset);
		if (err != SLIM_E_OK) {
			return err;
		}
		content_url = TContent_URL(pane->fNextContent);
		if (content_url && action_url && TURLString_EqualUS(content_url, action_url)) {
			if (!TContent_CheckDone(pane->fNextContent)) {
				/* the same url & content is not done */
				TURLString_Delete(action_url);
				return SLIM_E_OK;
			}
		}
		if (action_url) {
			TURLString_Delete(action_url);
		}
	}
	if (TPageDepot_SubmitFormContentRequestWithXY(self, &req, in_page_form, slim_pix_nil, slim_false, 0, 0, slim_true)) {
		form = TPageDepot_LockItem(self, in_page_form);
		if (form->fTarget) {
			pane = TBrowserWindow_FindNamedPane(pane->fBrowserWindow, pane, form->fTarget);
		}
		if (pane) {
			TBrowserPane_SetLocationX(pane, self->fPane, &req, in_page_form, in_invoker_info);
		} else {
			pane = self->fPane;
			TBrowserPane_InitContentRequest(pane, &req);
			TBrowser_PostOpenWindow(pane->fBrowserWindow->fApp, pane, form->fTarget, slim_nil,
				SLIM_BRWCMD_OPEN_WINDOW_BY_SUBMIT, &req, in_page_form, slim_nil, in_invoker_info, slim_nil);
		}
		TPageDepot_UnlockItem(self, in_page_form);
		TContentRequest_Finalize(&req);
	}

	return SLIM_E_OK;
}

void 
TScriptEngine_CheckValidity(TScriptEngine self, TDOMObj in_obj)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageDepot *depot;
	slim_pix outline_pix, input_pix;
	slim_int err, iftype;
	slim_bool result = slim_true;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &outline_pix)) {
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (iftype == SLIM_DOM1_IF_HTMLInputElement) {
		depot = TNetDoc_PageDepot(netdoc);
		
		err = TDOMObj_GetDepotInputPix2(engine_class, in_obj, &depot, &input_pix);
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(self);
			SLIM_DP(("Depot pix of Document tree input element is nil!"));
			return;
		}
		if (input_pix != slim_pix_nil) {
			err = TPageDepot_CheckInputValidity(depot, input_pix);
			if (err == SLIM_E_NOMEM) {
				TScriptEngine_SetMemoryError(self);
				return;
			}
			if (err != SLIM_E_OK)
				result = slim_false;
		}
	}

	TScriptEngine_SetReturn_boolean(self, result);
}

void
TScriptEngine_SubmitReset(TScriptEngine self, TDOMObj in_obj, slim_bool in_submit)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	TScriptEngineClass *engine_class;
	slim_pix tree_pix, page_form;
	THTMLBox *box;
	TInvokerInfo info;
	TBrowserPane *pane;
	TDOMBind *dom_bind;
	slim_int ret;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	if (DOMUtil_IsWaitForEditor(netdoc, tree_pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(self);
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, tree_pix);
	page_form = box->uFormElement.fPageForm;
	TPageOutline_UnlocateItem(outline, tree_pix);

	if (page_form != slim_pix_nil) {
		depot = TNetDoc_PageDepot(netdoc);
		if (in_submit) {
			dom_bind = TScriptEngine_GetBind(self);
			if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
				TScriptEngine_SetReturn_void(self);
				return;
			}
			/* prevent page hijack at onunload. */
			if ((dom_bind->fSelfPane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) && dom_bind->fSelfPane == pane) {
				TScriptEngine_SetReturn_void(self);
				return;
			}
			/* IE6, Opera5 never calls onSubmit(). NS6 doesn't have this method */
			TScriptEngine_DetermineInvoker(self, in_obj, &info);
			ret = TPageDepot_SubmitFormByScript(depot, page_form, &info);
			if (ret == SLIM_E_NOMEM) {
				TScriptEngine_SetMemoryError(self);
				return;
			}
		} else {
			TPageDepot_ResetForm(depot, page_form);
		}
	}
    TScriptEngine_SetReturn_void(self);
}

static void
DOMBind_AbortAlert(TBrowserCommand *self)
{
	TDOMBind_ClearWaitForDialog(self->u.JSAlertDialog.fBind);
	TDOMBind_SetReturnFromDialog(self->u.JSAlertDialog.fBind);
}

static void
DOMBind_AbortConfirm(TBrowserCommand *self)
{
	TDOMBind_ClearWaitForDialog(self->u.JSConfirmDialog.fBind);
	TDOMBind_SetReturnFromDialog(self->u.JSConfirmDialog.fBind);
}

static void
DOMBind_AbortPrompt(TBrowserCommand *self)
{
	TDOMBind_ClearWaitForDialog(self->u.JSPromptDialog.fBind);
	TDOMBind_SetReturnFromDialog(self->u.JSPromptDialog.fBind);
}

static void
DOMBind_AbortNewWindow(TBrowserCommand *self)
{
	TDOMBind_ClearWaitForDialog(self->u.OpenWindow.fBind);
	TDOMBind_SetReturnFromDialog(self->u.OpenWindow.fBind);
}

void
TScriptEngine_Alert(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len)
{
	TBrowser *browser;
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	TInvokerInfo info;
	slim_bool ok;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	browser = pane->fClass->fBrowser;
	TScriptEngine_DetermineInvoker(self, in_obj, &info);

	ok = TBrowser_PostJSAlertDialog(browser, in_bind, in_message, in_message_len, &info, DOMBind_AbortAlert);

	if (ok) {
		TDOMBind_SetWaitForAlertDialog(in_bind, (slim_opaque)self); /* Ugh!: [loom] */
		TScriptEngine_IOSleep(self);
	} else {
		TScriptEngine_SetMemoryError(self);
	}
}

void
TScriptEngine_Confirm(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len,
					  slim_char *in_positive_label, slim_int in_positive_label_len, slim_char *in_negative_label, slim_int in_negative_label_len)
{
	TBrowser *browser;
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	TInvokerInfo info;
	slim_bool ok;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	browser = pane->fClass->fBrowser;
	TScriptEngine_DetermineInvoker(self, in_obj, &info);

	ok = TBrowser_PostJSConfirmDialog(browser, in_bind, in_message, in_message_len, 
		in_positive_label, in_positive_label_len, in_negative_label, in_negative_label_len, &info, DOMBind_AbortConfirm);
	
	if (ok) {
		TDOMBind_SetWaitForConfirmDialog(in_bind, (slim_opaque)self);
		TScriptEngine_WouldBlock(self);
	} else {
		TScriptEngine_SetMemoryError(self);
	}
}

void
TScriptEngine_Prompt(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len,
					 slim_char *in_default_reply, slim_int in_default_reply_len)
{
	TBrowser *browser;
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	TInvokerInfo info;
	slim_bool ok;

	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	browser = pane->fClass->fBrowser;
	TScriptEngine_DetermineInvoker(self, in_obj, &info);

	ok = TBrowser_PostJSPromptDialog(browser, in_bind, in_message, in_message_len, in_default_reply, in_default_reply_len,
		&info, DOMBind_AbortPrompt);

	if (ok) {
		TDOMBind_SetWaitForPromptDialog(in_bind, (slim_opaque)self);
		TScriptEngine_WouldBlock(self);
	} else {
		TScriptEngine_SetMemoryError(self);
	}
}

void
TScriptEngine_OpenWindow(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind,
						 TBrowserPane *in_src_pane, TFixedString in_window_name,
						 TFixedString in_feature, TContentRequest *in_req)
{
	TInvokerInfo info;

	TScriptEngine_DetermineInvoker(self, in_obj, &info);
	if (in_req)
		TBrowserPane_InitContentRequest(in_src_pane, in_req);
	if (TBrowser_PostOpenWindow(in_src_pane->fBrowserWindow->fApp, in_src_pane,
								in_window_name, in_feature, SLIM_BRWCMD_OPEN_WINDOW_BY_SCRIPT,
								in_req, slim_pix_nil, in_bind, &info, DOMBind_AbortNewWindow)) {
		TDOMBind_SetWaitForNewWindow(in_bind, (slim_opaque)self);
		TScriptEngine_WouldBlock(self);
	} else {
		TScriptEngine_SetMemoryError(self);
	}
}

void
TScriptEngine_CloseWindow(TScriptEngine self, TDOMObj in_obj, TBrowserWindow *in_window, TBrowserPane *in_src_pane)
{
	TInvokerInfo info;

	TScriptEngine_DetermineInvoker(self, in_obj, &info);
	TBrowser_PostCloseWindow(TBrowserPane_Browser(in_src_pane), in_src_pane,
		in_window, SLIM_BRWCMD_CLOSE_WINDOW_BY_SCRIPT, &info);
}

static void
TDOMBind_NotifyMutation(TDOMBind *self, slim_pix in_window_pix, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_mod_pix, slim_pix in_mod2_pix, slim_pix in_mod3_pix)
{
	slim_pix pix;
	slim_int i;
	TDOMBindEntry *entry;
	slim_pix next;

	switch (in_ntfy_type) {
	case SLIM_DEPOT_NOTIFY_MUTATION_CHAIN:
		for (i = 0; i < self->fBindHash.fHashNotifiedChainUnchain.fSize; i++) {
			pix = self->fBindHash.fHashNotifiedChainUnchain.fTable[i];
			while (pix != slim_pix_nil) {
				entry = TDOMBind_LocateEntry(self, pix);
				next = (slim_pix)(entry->fBase.fHashNext);
				TDOMBind_ChainEntry(self, pix, entry, in_netdoc, in_mod_pix, in_mod2_pix, in_mod3_pix);
				TDOMBind_UnlocateEntry(self, pix);
				pix = next;
			}
		}
		break;
	case SLIM_DEPOT_NOTIFY_MUTATION_UNCHAIN:
		SLIM_ASSERT(in_mod2_pix == slim_pix_nil);
		SLIM_ASSERT(in_mod3_pix == slim_pix_nil);
		for (i = 0; i < self->fBindHash.fHashNotifiedChainUnchain.fSize; i++) {
			pix = self->fBindHash.fHashNotifiedChainUnchain.fTable[i];
			while (pix != slim_pix_nil) {
				entry = TDOMBind_LocateEntry(self, pix);
				next = (slim_pix)(entry->fBase.fHashNext);
				TDOMBind_UnchainEntry(self, pix, entry, in_netdoc, in_mod_pix);
				TDOMBind_UnlocateEntry(self, pix);
				pix = next;
			}
		}
		break;
	case SLIM_DEPOT_NOTIFY_MUTATION_RESET:
		SLIM_ASSERT(in_mod3_pix == slim_pix_nil);
		for (i = 0; i < self->fBindHash.fHashNotifiedReset.fSize; i++) {
			pix = self->fBindHash.fHashNotifiedReset.fTable[i];
			while (pix != slim_pix_nil) {
				entry = TDOMBind_LocateEntry(self, pix);
				next = (slim_pix)(entry->fBase.fHashNext);
				TDOMBind_ResetEntry(self, pix, entry, in_netdoc, in_mod_pix, in_mod2_pix);
				TDOMBind_UnlocateEntry(self, pix);
				pix = next;
			}
		}
		break;
	case SLIM_DEPOT_NOTIFY_MUTATION_SPLITTEXT:
		for (i = 0; i < self->fBindHash.fHashNotifiedChainUnchain.fSize; i++) {
			pix = self->fBindHash.fHashNotifiedChainUnchain.fTable[i];
			while (pix != slim_pix_nil) {
				entry = TDOMBind_LocateEntry(self, pix);
				next = (slim_pix)(entry->fBase.fHashNext);
				TDOMBind_SplitTextEntry(self, pix, entry, in_netdoc, in_mod_pix, in_mod2_pix, in_mod3_pix);
				TDOMBind_UnlocateEntry(self, pix);
				pix = next;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TDOMBind_NotifyReplaceTextData(TDOMBind *self, TNetDoc *in_netdoc, slim_pix in_tree_pix,
							   slim_int in_offset, slim_int in_count, slim_int in_data_len)
{
	slim_pix pix;
	slim_int i;
	TDOMBindEntry *entry;
	slim_pix next;
	
	for (i = 0; i < self->fBindHash.fHashNotifiedChainUnchain.fSize; i++) {
		pix = self->fBindHash.fHashNotifiedChainUnchain.fTable[i];
		while (pix) {
			entry = TDOMBind_LocateEntry(self, pix);
			next = (slim_pix)(entry->fBase.fHashNext);
			TDOMBind_ReplaceTextDataEntry(self, pix, entry, in_netdoc, in_tree_pix,
										  in_offset, in_count, in_data_len);
			TDOMBind_UnlocateEntry(self, pix);
			pix = next;
		}
	}
}

void
DOMBind_QueryDeleteNode(TDOMBindClass *in_class, TNetDoc *in_netdoc, slim_pix in_tree_pix, slim_bool *out_can_delete)
{
	slim_pix window_pix;
	TDOMBind *bind;
	TDOMBindWindow *window;
	TDOMBindEntry entry;
	slim_bool ok;
	TDOMObj obj;

	window_pix = DOMBind_FirstChild(in_class, in_class->fWindowList);
	while (window_pix) {
		window = DOMBind_LocateItem(in_class, window_pix);
		ok = (window->fNetDoc == in_netdoc && !TDOMBindWindow_IsInvalid(window));
		bind = window->fBind;
		DOMBind_UnlocateItem(in_class, window_pix);
		if (bind && ok) {
			entry.fBase.fType = SLIM_DOM_BIND_TYPE_NODE;
			if (0) /* Ugh!: ? */
				entry.fBase.fFlag = SLIM_DOM_BIND_FLAG_READONLY;
			else
				entry.fBase.fFlag = SLIM_FLAG_NONE;
			entry.fBase.fObj = TDOMObj_Nil;
			entry.fNode.fWindowPix = window_pix;
			entry.fNode.fTreePix = in_tree_pix;
			entry.fNode.fAttrList = slim_pix_nil;
			obj = TDOMBind_FindBind(bind, &entry);
			if (obj) {
				*out_can_delete = slim_false;
				return;
			}
		}
		window_pix = DOMBind_NextItem(in_class, window_pix);
	}
	*out_can_delete = slim_true;
}

void
DOMBind_NotifyMutation(TDOMBindClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_mod_pix, slim_pix in_mod2_pix, slim_pix in_mod3_pix)
{
	slim_pix window_pix;
	TDOMBind *bind;
	TDOMBindWindow *window;
	slim_bool ok;

	if (in_mod2_pix == in_mod_pix)
		in_mod2_pix = slim_pix_nil;

	window_pix = DOMBind_FirstChild(in_class, in_class->fWindowList);
	while (window_pix) {
		window = DOMBind_LocateItem(in_class, window_pix);
		ok = (window->fNetDoc == in_netdoc && !TDOMBindWindow_IsInvalid(window));
		bind = window->fBind;
		DOMBind_UnlocateItem(in_class, window_pix);
		if (bind && ok) {
			TDOMBind_NotifyMutation(bind, window_pix, in_netdoc, in_ntfy_type, in_mod_pix, in_mod2_pix, in_mod3_pix);
		}
		window_pix = DOMBind_NextItem(in_class, window_pix);
	}
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
void
TScriptEngine_SkipUpdateWindow(TScriptEngine self, TDOMObj in_obj, slim_int in_flag)
{
	TBrowserPane *doc_pane = slim_nil;
	TBrowserWindow *window = slim_nil;
	TNetDoc *netdoc = slim_nil;
	TScriptEngineClass *engine_class = slim_nil;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_GetNetDoc(engine_class , in_obj, &netdoc);
	doc_pane = TNetDoc_BrowserPane(netdoc);
	if (doc_pane != slim_nil) {
		window = TBrowserPane_BrowserWindow(doc_pane);
		window->fUpdateWindow |= in_flag;
	}
}

void
TScriptEngine_NotifyUpdateWindow(TScriptEngine self, TDOMObj in_obj, slim_int in_flag)
{
	TBrowserPane *doc_pane = slim_nil;
	TBrowserWindow *window = slim_nil;
	TNetDoc *netdoc = slim_nil;
	TScriptEngineClass *engine_class = slim_nil;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_GetNetDoc(engine_class , in_obj, &netdoc);
	doc_pane = TNetDoc_BrowserPane(netdoc);
	if (doc_pane != slim_nil) {
		window = TBrowserPane_BrowserWindow(doc_pane);
		window->fUpdateWindow &= ~in_flag;
	}
}
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */

