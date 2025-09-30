/*
	bondi_decision.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  bondi_decision.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>

#define SLIM_BONDIPOLICY_MATCHATTR_ATTR_CHAINSIZEMAX 10

enum {
	SLIM_E_STACK_PUSH = SLIM_E_enum_tail - 4,
	SLIM_E_STACK_POP
};

/* TBONDIAttributeCombinationInfo */

struct TBONDIAttributeCombinationInfo_ {
	slim_int fCurrentIndex;
	slim_bool fEnded;
};
typedef struct TBONDIAttributeCombinationInfo_ TBONDIAttributeCombinationInfo;

struct TBONDIAttributeCombination_ {
	TBONDIAttributeCombinationInfo info[SLIM_BONDIPOLICY_MATCHATTR_ATTR_CHAINSIZEMAX];
};
typedef struct TBONDIAttributeCombination_ TBONDIAttributeCombination;

#define TBONDIAttributeCombination_GetInfo(self, index) (&(self)->info[(index)])

static TBONDIElementStateInfo*
TBONDIElementStateInfo_New(slim_int in_type, slim_pix in_node_pix)
{
	TBONDIElementStateInfo *self;
	slim_int size;

	size = sizeof(TBONDIElementStateInfo);
	self = slim_memory_alloc(size);
	if (self == slim_nil) {
		return slim_nil;
	}
	self->fType = in_type;
	self->fPolicyTreePix = in_node_pix;
	self->fCurrentChildPix = slim_pix_nil;
	self->fPrevRulePix = slim_pix_nil;
	if (in_type == SLIM_BONDIPOLICY_TYPE_CONDITION) {
		self->fPrevResult = SLIM_BONDIPOLICY_CONDITION_NOMATCH;
	} else {
		SLIM_ASSERT(in_type == SLIM_BONDIPOLICY_TYPE_ROOT ||
					in_type == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY ||
					in_type == SLIM_BONDIPOLICY_TYPE_POLICYSET ||
					in_type == SLIM_BONDIPOLICY_TYPE_POLICY ||
					in_type == SLIM_BONDIPOLICY_TYPE_RULE);
		self->fPrevResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
	}
	return self;
}

static void
TBONDIElementStateInfo_Delete(TBONDIElementStateInfo *self)
{
	SLIM_ASSERT(self != slim_nil);
	slim_memory_free(self);
}


static slim_bool
TBONDIPolicyStack_Initialize(TBONDIPolicyStack *self)
{
	slim_bool succeeded;

	SLIM_ASSERT(self != slim_nil);
	succeeded = TOpaqueList_Initialize(self);

	return succeeded;
}

static void
TBONDIPolicyStack_Remove(TBONDIPolicyStack *self, slim_pix in_pix)
{
	TBONDIElementStateInfo *info;

	info = (TBONDIElementStateInfo*)TOpaqueList_GetItem(self, in_pix);
	TOpaqueList_Remove(self, in_pix);
	TBONDIElementStateInfo_Delete(info);
}

static void
TBONDIPolicyStack_Clear(TBONDIPolicyStack *self)
{
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	for (;;) {
		pix = TOpaqueList_First(self);
		if (pix == slim_pix_nil) {
			break;
		}
		TBONDIPolicyStack_Remove(self, pix);
	}
}

static void
TBONDIPolicyStack_Finalize(TBONDIPolicyStack *self)
{
	SLIM_ASSERT(self != slim_nil);
	TBONDIPolicyStack_Clear(self);
	TOpaqueList_Finalize(self);
}

static slim_int
TBONDIPolicyStack_Push(TBONDIPolicyStack *self, TBONDIElementStateInfo *in_elem)
{
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);

	pix = TOpaqueList_Prepend(self, (slim_opaque)in_elem);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static TBONDIElementStateInfo*
TBONDIPolicyStack_Top(TBONDIPolicyStack *self)
{
	TBONDIElementStateInfo* info;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	pix = TOpaqueList_First(self);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}
	info = (TBONDIElementStateInfo*)TOpaqueList_GetItem(self, pix);

	return info;
}

static void
TBONDIPolicyStack_Pop(TBONDIPolicyStack *self)
{
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	pix = TOpaqueList_First(self);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		return;
	}
	TBONDIPolicyStack_Remove(self, pix);
}

/* initialization of PDP
 *
 * return value
 *  SLIM_E_OK
 *  SLIM_E_NOMEM
 */
slim_int
TBONDISecurityDecision_Initialize(TBONDISecurityDecision *self, TBONDISecurityManager in_security_manager,
								  TBONDISecurityExecution in_execution, slim_opaque in_user_data)
{
	slim_bool ok;

	SLIM_ASSERT(self != slim_nil);
	self->fSecurityManager = in_security_manager;
	self->fPEP = in_execution;
	TBONDISecurityInformation_Initialize(&self->fPIP, in_user_data);

	ok = TBONDIPolicyStack_Initialize(&self->fStack);
	if (!ok) {
		return SLIM_E_NOMEM;
	}
	self->fPEP = in_execution;
	self->fResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
	self->fRulePix = slim_pix_nil;
	self->fPDPState = SLIM_BONDIPOLICY_PDPSTATE_NONE;
	self->fPromptType = SLIM_BONDIPOLICY_PROMPT_TYPE_ONESHOT;
	self->fPromptResult = SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW;

	TBONDIPromptCache_Initialize(&self->fPromptCache);
	TBONDISubjectAttributeInfo_Initialize(&self->fSubjectAttr);

	return SLIM_E_OK;
}

void
TBONDISecurityDecision_Finalize(TBONDISecurityDecision *self)
{
	TBONDISecurityInformation_FinalizeSubjectAttributeInfo(&self->fPIP, &self->fSubjectAttr);
	TBONDISubjectAttributeInfo_Finalize(&self->fSubjectAttr);
	TBONDIPromptCache_Finalize(&self->fPromptCache);
	TBONDIPolicyStack_Finalize(&self->fStack);
	TBONDISecurityInformation_Finalize(&self->fPIP);
}

static void
TBONDIAttributeCombinationInfo_Initialize(TBONDIAttributeCombinationInfo *self)
{
	self->fCurrentIndex = 0;
	self->fEnded = slim_false;
}

static void
TBONDIAttributeCombinationInfo_Finalize(TBONDIAttributeCombinationInfo *self)
{
	self->fCurrentIndex = 0;
	self->fEnded = slim_false;
}

static void
TBONDIAttributeCombination_Initialize(TBONDIAttributeCombination *self)
{
	slim_int index;

	for (index = 0; index < SLIM_BONDIPOLICY_MATCHATTR_ATTR_CHAINSIZEMAX; index++) {
		TBONDIAttributeCombinationInfo_Initialize(&self->info[index]);
	}
}

static void
TBONDIAttributeCombination_Finalize(TBONDIAttributeCombination *self)
{
	slim_int index;

	for (index = 0; index < SLIM_BONDIPOLICY_MATCHATTR_ATTR_CHAINSIZEMAX; index++) {
		TBONDIAttributeCombinationInfo_Finalize(&self->info[index]);
	}
}

static slim_bool
TBONDIAttributeCombination_Next(TBONDIAttributeCombination *self, TBONDIPolicyParser *in_parser,
							slim_pix in_node_pix)
{
	slim_bool ok;
	slim_pix child_pix;
	slim_int match_index;
	slim_bool carried;

	ok = slim_false;

	match_index = 0;
	child_pix = TBONDIPolicyParser_TreeFirstChild(in_parser, in_node_pix);
	carried = slim_true; /* for initial trigger */
	while (child_pix != slim_pix_nil) {
		if (SLIM_BONDIPOLICY_MATCHATTR_ATTR_CHAINSIZEMAX <= match_index) {
			ok = slim_false;
			break;
		}
		if (carried) {
			if (self->info[match_index].fEnded) {
				self->info[match_index].fCurrentIndex = 0;
				self->info[match_index].fEnded = slim_false;
			} else {
				carried = slim_false;
				self->info[match_index].fCurrentIndex++;
				ok = slim_true;
				break;
			}
		}
		child_pix = TBONDIPolicyParser_TreeNext(in_parser, child_pix);
		match_index++;
	}

	if (carried == slim_true) {
		ok = slim_false;
	}

	return ok;
}

/* TBONDISecurityDecision_FormatModifierFunction
 *
 * return value
 *  SLIM_E_OK
 *  SLIM_E_GENERIC component(s) required by in_type not exist
 *  SLIM_E_NOMEM memory error
 */
static slim_int
TBONDISecurityDecision_FormatModifierFunction(TString inout_str, TStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_type)
{
	slim_bool ok;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_split_url_ss(in_s, slim_strlen(in_s), ss);

	SLIM_ASSERT(in_s != slim_nil);

	if (in_type != SLIM_BONDIPOLICY_MODIFIERTYPE_NOMODIFY && ss[SLIM_SPLITURL_SCHEME].len == 0) {
		return SLIM_E_GENERIC;
	}

	switch(in_type){
	case SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEME:
		ok = TString_FormatSS(inout_str, inout_cookie, ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len - 1);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;

	case SLIM_BONDIPOLICY_MODIFIERTYPE_AUTHORITY:
		if (ss[SLIM_SPLITURL_AUTHORITY].len < 3) {
			return SLIM_E_GENERIC;
		}
		ok = TString_FormatSS(inout_str, inout_cookie, ss[SLIM_SPLITURL_AUTHORITY].s + 2, ss[SLIM_SPLITURL_AUTHORITY].len - 2);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;

	case SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEMEAUTHORITY:
		if (ss[SLIM_SPLITURL_AUTHORITY].len == 0) {
			return SLIM_E_GENERIC;
		}
		ok = TString_FormatSS(inout_str, inout_cookie, ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len);
		ok = ok && TString_FormatSS(inout_str, inout_cookie, ss[SLIM_SPLITURL_AUTHORITY].s, ss[SLIM_SPLITURL_AUTHORITY].len);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;

	case SLIM_BONDIPOLICY_MODIFIERTYPE_HOST:
		if (ss[SLIM_SPLITURL_HOST].len == 0) {
			return SLIM_E_GENERIC;
		}
		ok = TString_FormatSS(inout_str, inout_cookie, ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;

	case SLIM_BONDIPOLICY_MODIFIERTYPE_PATH:
		if (ss[SLIM_SPLITURL_AUTHORITY].len == 0 || ss[SLIM_SPLITURL_PATH].len == 0) {
			return SLIM_E_GENERIC;
		}
		ok = TString_FormatSS(inout_str, inout_cookie, ss[SLIM_SPLITURL_PATH].s, ss[SLIM_SPLITURL_PATH].len);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;

	case SLIM_BONDIPOLICY_MODIFIERTYPE_NOMODIFY:
		ok = TString_FormatCS(inout_str, inout_cookie, in_s);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;

	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_bool
TBONDISecurityDecision_FormatAttributesString(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
											slim_pix in_pix, TString in_str, TStringFormatCookie *in_cookie,
											TBONDIAttributeCombinationInfo *inout_itr)
{
	TBONDIPolicy *item;
	TFixedString *devicecap;
	TString *networkaccess;
	slim_bool ok;
	slim_int res;
	slim_char *s;

	item = (TBONDIPolicy *)TBONDIPolicyParser_TreeItemLock(in_parser, in_pix);
	if (item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA) {
		ok = TString_FormatTS(in_str, in_cookie, item->uPCDATA.fPCDATA);
		TBONDIPolicyParser_TreeItemUnlock(in_parser, in_pix);
		inout_itr->fEnded = slim_true;
		return ok;
	}
	ok = slim_true;

	switch (item->uMatchModel.fBase.fAttr) {
	/* subject attribute */
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_CLASS:
		if (self->fSubjectAttr.fClassName != slim_nil) {
			ok = TString_FormatCS(in_str, in_cookie, self->fSubjectAttr.fClassName);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_INSTALLURI:
		if (self->fSubjectAttr.fInstallURI != slim_nil) {
			s = TString_Lock(self->fSubjectAttr.fInstallURI);
			res = TBONDISecurityDecision_FormatModifierFunction(in_str, in_cookie, s, item->uMatchModel.fBase.fModifierType);
			if (res == SLIM_E_OK) {
				ok = slim_true;
			} else {
				ok = slim_false;
			}
			TString_Unlock(self->fSubjectAttr.fInstallURI);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID:
		if (self->fSubjectAttr.fID != slim_nil) {
			s = TString_Lock(self->fSubjectAttr.fID);
			res = TBONDISecurityDecision_FormatModifierFunction(in_str, in_cookie, s, item->uMatchModel.fBase.fModifierType);
			if (res == SLIM_E_OK) {
				ok = slim_true;
			} else {
				ok = slim_false;
			}
			TString_Unlock(self->fSubjectAttr.fID);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_VERSION:
		if (self->fSubjectAttr.fVersion != slim_nil) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fVersion);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_DISTRIBUTORKEYCN:
		if (self->fSubjectAttr.fDistributorKeyInfo.fKeyCN != slim_nil) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fDistributorKeyInfo.fKeyCN);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_DISTRIBUTORKEYROOTCN:
		if (self->fSubjectAttr.fDistributorKeyInfo.fKeyRootCN != slim_nil) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fDistributorKeyInfo.fKeyRootCN);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_AUTHORKEYCN:
		if (self->fSubjectAttr.fAuthorKeyInfo.fKeyCN != slim_nil) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fAuthorKeyInfo.fKeyCN);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_AUTHORKEYROOTCN:
		if (self->fSubjectAttr.fAuthorKeyInfo.fKeyRootCN != slim_nil) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fAuthorKeyInfo.fKeyRootCN);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRID:
		if (self->fSubjectAttr.fWidgetAttribute.fID != slim_nil) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fWidgetAttribute.fID);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRVERSION:
		if (self->fSubjectAttr.fWidgetAttribute.fVersion) {
			ok = TString_FormatTS(in_str, in_cookie, self->fSubjectAttr.fWidgetAttribute.fVersion);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRHEIGHT:
		ok = TString_FormatInt(in_str, in_cookie, self->fSubjectAttr.fWidgetAttribute.fHeight);
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRWIDTH:
		ok = TString_FormatInt(in_str, in_cookie, self->fSubjectAttr.fWidgetAttribute.fWidth);
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_NETWORKACCESSURI:
		if (self->fSubjectAttr.fNetworkAccessList != slim_nil && self->fSubjectAttr.fNetworkAccesses > 0 &&
			inout_itr->fCurrentIndex < self->fSubjectAttr.fNetworkAccesses) {
			networkaccess = (TString *)slim_handle_lock(self->fSubjectAttr.fNetworkAccessList);
			ok = TString_FormatTS(in_str, in_cookie, networkaccess[inout_itr->fCurrentIndex]);
			slim_handle_unlock(self->fSubjectAttr.fNetworkAccessList);
		} else {
			inout_itr->fEnded = slim_true;
		}
		if (self->fSubjectAttr.fNetworkAccesses - 1 <= inout_itr->fCurrentIndex) {
			inout_itr->fEnded = slim_true;
		}
		break;
	/* resource attribute */
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_APIFEATURE:
		if (self->fResourceAttr.fFeature != slim_nil) {
			res = TBONDISecurityDecision_FormatModifierFunction(in_str, in_cookie, self->fResourceAttr.fFeature, item->uMatchModel.fBase.fModifierType);
			if (res == SLIM_E_OK) {
				ok = slim_true;
			} else {
				ok = slim_false;
			}
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_DEVICECAP:
		if (self->fResourceAttr.fDeviceCapList != slim_nil && self->fResourceAttr.fDeviceCaps > 0 &&
			inout_itr->fCurrentIndex < self->fResourceAttr.fDeviceCaps) {
			devicecap = (TFixedString *)slim_handle_lock(self->fResourceAttr.fDeviceCapList);
			ok = TString_FormatFS(in_str, in_cookie, devicecap[inout_itr->fCurrentIndex]);
			slim_handle_unlock(self->fResourceAttr.fDeviceCapList);
		} else {
			inout_itr->fEnded = slim_true;
		}
		if (self->fResourceAttr.fDeviceCaps - 1 <= inout_itr->fCurrentIndex) {
			inout_itr->fEnded = slim_true;
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_PARAM:
		/* TODO: implementation for SLIM_BONDIPOLICY_MATCHATTR_ATTR_PARAM */
		SLIM_ASSERT(slim_false);
		break;
	/* environment attribute */
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_ROAMING:
		if (self->fEnvironmentAttr.fRoaming != slim_nil) {
			ok = TString_FormatCS(in_str, in_cookie, self->fEnvironmentAttr.fRoaming);
		}
		break;
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_BEARERTYPE:
		if (self->fEnvironmentAttr.fBearerType != slim_nil) {
			ok = TString_FormatCS(in_str, in_cookie, self->fEnvironmentAttr.fBearerType);
		}
		break;
	default :
		SLIM_ASSERT(slim_false);
		break;
	}

	if (item->uMatchModel.fBase.fAttr != SLIM_BONDIPOLICY_MATCHATTR_ATTR_DEVICECAP &&
		item->uMatchModel.fBase.fAttr != SLIM_BONDIPOLICY_MATCHATTR_ATTR_NETWORKACCESSURI) {
		inout_itr->fEnded = slim_true;
	}

	TBONDIPolicyParser_TreeItemUnlock(in_parser, in_pix);

	return ok;
}

static slim_int
TBONDISecurityDecision_MatchAttributesCheck(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
												   slim_pix in_node_pix, slim_bool *out_matched)
{
	TBONDIPolicy_MatchAttr *match_attr;
	TString match_str, attr_str;
	TStringFormatCookie cookie;
	slim_char *s;
	slim_pix child_pix;
	slim_int result, func, len, match_index;
	slim_bool ok, need_delete_match;
	TBONDIAttributeCombinationInfo attr_cmb_info, *match_cmb_info;
	TBONDIAttributeCombination match_cmb;

	need_delete_match = slim_false;
	attr_str = slim_nil;
	result = SLIM_E_GENERIC;

	match_attr = (TBONDIPolicy_MatchAttr *)TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
	func = match_attr->fFunc;
	match_str = match_attr->fMatch;
	TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);

	TBONDIAttributeCombinationInfo_Initialize(&attr_cmb_info);
	while (!attr_cmb_info.fEnded) {
		TBONDIAttributeCombination_Initialize(&match_cmb);
		attr_str = String_NewSS(slim_nil, 0);
		if (attr_str == slim_nil) {
			result = SLIM_E_NOMEM;
			goto exit;
		}

		TString_StartFormat(attr_str, &cookie);
		ok = TBONDISecurityDecision_FormatAttributesString(self, in_parser, in_node_pix, attr_str,
															&cookie, &attr_cmb_info);
		TString_EndFormat(attr_str, &cookie);
		if (!ok) {
			result = SLIM_E_NOMEM;
			goto exit;
		}

		do {
			if (match_str == slim_nil) {
				need_delete_match = slim_true;
				match_str = String_NewSS(slim_nil, 0);
				if (match_str == slim_nil) {
					result = SLIM_E_NOMEM;
					goto exit;
				}
			}

			TString_StartFormat(match_str, &cookie);
			child_pix = TBONDIPolicyParser_TreeFirstChild(in_parser, in_node_pix);
			match_index = 0;
			while (child_pix != slim_pix_nil) {
				if (SLIM_BONDIPOLICY_MATCHATTR_ATTR_CHAINSIZEMAX <= match_index) {
					SLIM_ASSERT(slim_false);
					result = SLIM_E_INVAL;
					goto exit;
				}
				match_cmb_info = TBONDIAttributeCombination_GetInfo(&match_cmb, match_index);
				ok = TBONDISecurityDecision_FormatAttributesString(self, in_parser, child_pix, match_str,
																	&cookie, match_cmb_info);
				if (!ok) {
					result = SLIM_E_NOMEM;
					TString_EndFormat(match_str, &cookie);
					goto exit;
				}
				child_pix = TBONDIPolicyParser_TreeNext(in_parser, child_pix);
				match_index++;
			}
			TString_EndFormat(match_str, &cookie);

			len = TString_Length(attr_str);
			s = TString_Lock(attr_str);
			result = TBONDISecurityManager_Match(self->fSecurityManager, match_str, s, len, func);
			TString_Unlock(attr_str);

			if (result == SLIM_E_OK) {
				*out_matched = slim_true;
				break;
			} else if (result == SLIM_E_NOTFOUND) {
				*out_matched = slim_false;
				result = SLIM_E_OK;
			}

			if (match_str != slim_nil && need_delete_match) {
				TString_Delete(match_str);
				match_str = slim_nil;
			}
		} while (TBONDIAttributeCombination_Next(&match_cmb, in_parser, in_node_pix));

		if (attr_str != slim_nil) {
			TString_Delete(attr_str);
			attr_str = slim_nil;
		}
		if (*out_matched == slim_true) {
			break;
		}
		attr_cmb_info.fCurrentIndex++;
	}

exit:
	TBONDIAttributeCombinationInfo_Finalize(&attr_cmb_info);
	TBONDIAttributeCombination_Finalize(&match_cmb);

	if (match_str != slim_nil && need_delete_match) {
		TString_Delete(match_str);
	}
	if (attr_str != slim_nil) {
		TString_Delete(attr_str);
	}

	return result;
}

static slim_int
TBONDISecurityDecision_SubjectCheck(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser, slim_pix in_node_pix,
										   slim_bool *out_matched)
{
	TBONDIPolicy *item;
	slim_pix child_pix;
	slim_int result;
	slim_bool matched;

	item = (TBONDIPolicy *)TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
	child_pix = TBONDIPolicyParser_TreeFirstChild(in_parser, item->uMatchBase.fMatchAttrRoot);
	TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);
	
	SLIM_ASSERT(child_pix != slim_pix_nil);

	while (child_pix != slim_pix_nil) {
		result = TBONDISecurityDecision_MatchAttributesCheck(self, in_parser, child_pix, &matched);
		if (result != SLIM_E_OK) {
			return result;
		}
		if (!matched) {
			*out_matched = slim_false;
			return SLIM_E_OK;
		}
		child_pix = TBONDIPolicyParser_TreeNext(in_parser, child_pix);
	}

	*out_matched = slim_true;

	return SLIM_E_OK;
}

static slim_int
TBONDISecurityDecision_TargetCheck(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser, slim_pix in_node_pix,
										  slim_bool *out_matched)
{
	slim_int ret;
	slim_pix child_pix;

	ret = SLIM_E_OK;

	child_pix = TBONDIPolicyParser_TreeFirstChild(in_parser, in_node_pix);
	SLIM_ASSERT(child_pix != slim_pix_nil);
	while (child_pix != slim_pix_nil) {
		ret = TBONDISecurityDecision_SubjectCheck(self, in_parser, child_pix, out_matched);
		if (ret != SLIM_E_OK || *out_matched) {
			return ret;
		}
		child_pix = TBONDIPolicyParser_TreeNext(in_parser, child_pix);
	}

	/* no matched subject. */
	*out_matched = slim_false;

	return ret;
}

/*
 * This function must be called only when policy-set's or policy's combine attribute is
 * deny-overrides or permit-overrides.
 * Otherwise result must be decided without this function.
 * This function depends on enum order of SLIM_BONDIPOLICY_RESULT_XXX for code simplification.
 */
static void
TBONDISecurityDecision_SelectOverridesResult(TBONDISecurityDecision *self, slim_int in_combine,
											 TBONDIElementStateInfo *inout_info)
{
	slim_int prev, current;

	SLIM_ASSERT(in_combine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES ||
				in_combine == SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES);

	prev = inout_info->fPrevResult;
	current = self->fResult;

	switch (in_combine) {
	case SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES:
		if (prev < current) {
			inout_info->fPrevResult = current;
			inout_info->fPrevRulePix = self->fRulePix;
		}
		break;
	case SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES:
		if (prev > current) {
			inout_info->fPrevResult = current;
			inout_info->fPrevRulePix = self->fRulePix;
		}
		break;
	case SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTMATCHINGTARGET:
	case SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTAPPLICABLE:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TBONDISecurityDecision_PolicyBaseCheck_Target(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
											  slim_pix in_node_pix, TBONDIElementStateInfo *inout_info)
{
	slim_int ret;
	slim_bool matched;
	TBONDIPolicy *node;
	slim_int type;
	slim_pix target_pix;

	type = inout_info->fType;

	switch (type) {
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
	case SLIM_BONDIPOLICY_TYPE_POLICY:
		node = TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
		target_pix = node->uPolicyBase.fTarget;
		TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);
		if (target_pix == slim_pix_nil) {
			break;
		}
		ret = TBONDISecurityDecision_TargetCheck(self, in_parser, target_pix, &matched);
		if (ret != SLIM_E_OK) {
			return ret;
		}
		if (!matched) {
			inout_info->fPrevResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
			return SLIM_E_STACK_POP;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_ROOT:
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
		break;
	default:
		inout_info->fPrevResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
		SLIM_ASSERT(slim_false);
		break;
	}

	inout_info->fPrevResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
	inout_info->fCurrentChildPix = TBONDIPolicyParser_TreeFirstChild(in_parser, in_node_pix);
	if (inout_info->fCurrentChildPix != slim_pix_nil) {
		return SLIM_E_STACK_PUSH;
	}

	return SLIM_E_STACK_POP;
}

static slim_int
TBONDISecurityDecision_PolicyBaseCheck(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
											  slim_pix in_node_pix, TBONDIElementStateInfo *inout_info)
{
	slim_int ret;
	TBONDIPolicy *node;
	slim_int combine, type;

	if (inout_info->fCurrentChildPix == slim_pix_nil) {
		ret = TBONDISecurityDecision_PolicyBaseCheck_Target(self,
				in_parser, in_node_pix , inout_info);
		return ret;
	}

	SLIM_ASSERT(inout_info->fCurrentChildPix != slim_pix_nil);

	node = TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
	combine = node->uPolicyBase.fCombine;
	TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);

	type = inout_info->fType;
	switch (type) {
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		if (combine == SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTMATCHINGTARGET) {
			inout_info->fPrevResult = self->fResult;
			inout_info->fPrevRulePix = self->fRulePix;
			return SLIM_E_STACK_POP;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_POLICY:
		if (combine == SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTAPPLICABLE &&
			self->fResult != SLIM_BONDIPOLICY_RESULT_INAPPLICABLE) {
			inout_info->fPrevResult = self->fResult;
			inout_info->fPrevRulePix = self->fRulePix;
			return SLIM_E_STACK_POP;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_ROOT:
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
		SLIM_ASSERT(combine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (combine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES &&
		self->fResult == SLIM_BONDIPOLICY_RESULT_DENY) {
		inout_info->fPrevResult = SLIM_BONDIPOLICY_RESULT_DENY;
		inout_info->fPrevRulePix = self->fRulePix;
		return SLIM_E_STACK_POP;
	} else if (combine == SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES &&
			   self->fResult == SLIM_BONDIPOLICY_RESULT_PERMIT) {
		inout_info->fPrevResult = SLIM_BONDIPOLICY_RESULT_PERMIT;
		inout_info->fPrevRulePix = self->fRulePix;
		return SLIM_E_STACK_POP;
	}

	if (inout_info->fPrevResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE) {
		inout_info->fPrevResult = self->fResult;
		inout_info->fPrevRulePix = self->fRulePix;
	} else if (self->fResult != SLIM_BONDIPOLICY_RESULT_INAPPLICABLE) {
		TBONDISecurityDecision_SelectOverridesResult(self, combine, inout_info);
	}

	inout_info->fCurrentChildPix = TBONDIPolicyParser_TreeNext(in_parser, inout_info->fCurrentChildPix);
	if (inout_info->fCurrentChildPix != slim_pix_nil) {
		return SLIM_E_STACK_PUSH;
	}

	return SLIM_E_STACK_POP;
}

static slim_int
ConvertEffectToResult(slim_int in_effect)
{
	slim_int result;

	switch (in_effect) {
	case SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT:
		result = SLIM_BONDIPOLICY_RESULT_PERMIT;
		break;
	case SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTBLANKET:
		result = SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET;
		break;
	case SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTSESSION:
		result = SLIM_BONDIPOLICY_RESULT_PROMPTSESSION;
		break;
	case SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTONESHOT:
		result = SLIM_BONDIPOLICY_RESULT_PROMPTONESHOT;
		break;
	case SLIM_BONDIPOLICY_RULE_EFFECT_DENY:
		result = SLIM_BONDIPOLICY_RESULT_DENY;
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_BONDIPOLICY_RESULT_DENY;
		break;
	}

	return result;
}

static slim_int
TBONDISecurityDecision_RuleCheck(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
										slim_pix in_node_pix, TBONDIElementStateInfo *inout_info)
{
	slim_int effect;
	TBONDIPolicy *node;

	node = TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
	effect = node->uRule.fEffect;
	TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);

	inout_info->fPrevRulePix = in_node_pix;

	if (inout_info->fCurrentChildPix == slim_pix_nil) {
		inout_info->fCurrentChildPix = TBONDIPolicyParser_TreeFirstChild(in_parser, in_node_pix);
		if (inout_info->fCurrentChildPix != slim_pix_nil) {
			return SLIM_E_STACK_PUSH;
		}
		inout_info->fPrevResult = ConvertEffectToResult(effect);
		return SLIM_E_STACK_POP;
	}

	if (self->fResult == SLIM_BONDIPOLICY_CONDITION_MATCH) {
		inout_info->fPrevResult = ConvertEffectToResult(effect);
	} else {
		SLIM_ASSERT(self->fResult == SLIM_BONDIPOLICY_CONDITION_NOMATCH);
		inout_info->fPrevResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
	}

	return SLIM_E_STACK_POP;
}

static slim_int
TBONDISecurityDecision_ConditionCheck_MatchAttrs(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
											 slim_pix in_node_pix, TBONDIElementStateInfo *inout_info)
{
	slim_int ret, combine;
	slim_pix match_attr_pix;
	TBONDIPolicy *node;
	slim_bool matched;

	node = TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
	match_attr_pix = TBONDIPolicyParser_TreeFirstChild(in_parser, node->uCondition.fBase.fMatchAttrRoot);
	combine = node->uCondition.fCombine;
	TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);

	inout_info->fPrevResult = SLIM_BONDIPOLICY_CONDITION_NOMATCH;

	while (match_attr_pix != slim_pix_nil) {
		ret = TBONDISecurityDecision_MatchAttributesCheck(self, in_parser, match_attr_pix, &matched);
		if (ret != SLIM_E_OK) {
			return ret;
		}
		if (matched && combine == SLIM_BONDIPOLICY_CONDITION_COMBINE_OR) {
			inout_info->fPrevResult = SLIM_BONDIPOLICY_CONDITION_MATCH;
			return SLIM_E_STACK_POP;
		} else if (!matched && combine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND) {
			return SLIM_E_STACK_POP;
		}

		match_attr_pix = TBONDIPolicyParser_TreeNext(in_parser, match_attr_pix);
	}

	inout_info->fCurrentChildPix = TBONDIPolicyParser_TreeFirstChild(in_parser, in_node_pix);
	if (inout_info->fCurrentChildPix != slim_pix_nil) {
		return SLIM_E_STACK_PUSH;
	}

	/* <condition> element must have at least one child element(condition, *-match),
	 * so below substitution means that any element did not have 'nomatch'.
	 */
	if (combine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND) {
		inout_info->fPrevResult = SLIM_BONDIPOLICY_CONDITION_MATCH;
	}

	return SLIM_E_STACK_POP;
}

static slim_int
TBONDISecurityDecision_ConditionCheck(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
											 slim_pix in_node_pix, TBONDIElementStateInfo *inout_info)
{
	slim_int ret, combine;
	TBONDIPolicy *node;

	if (inout_info->fCurrentChildPix == slim_pix_nil) {
		ret = TBONDISecurityDecision_ConditionCheck_MatchAttrs(self,
				in_parser, in_node_pix, inout_info);
		return ret;
	}

	SLIM_ASSERT(inout_info->fCurrentChildPix != slim_pix_nil);

	node = TBONDIPolicyParser_TreeItemLocate(in_parser, in_node_pix);
	combine = node->uCondition.fCombine;
	TBONDIPolicyParser_TreeItemUnlocate(in_parser, in_node_pix);

	inout_info->fPrevResult = self->fResult;

	if (self->fResult == SLIM_BONDIPOLICY_CONDITION_MATCH && combine == SLIM_BONDIPOLICY_CONDITION_COMBINE_OR ||
		self->fResult == SLIM_BONDIPOLICY_CONDITION_NOMATCH && combine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND) {
		return SLIM_E_STACK_POP;
	}

	inout_info->fCurrentChildPix = TBONDIPolicyParser_TreeNext(in_parser, inout_info->fCurrentChildPix);
	if (inout_info->fCurrentChildPix != slim_pix_nil) {
		return SLIM_E_STACK_PUSH;
	}

	return SLIM_E_STACK_POP;
}

static slim_int
TBONDISecurityDecision_Push(TBONDISecurityDecision *self, TBONDIPolicyParser *in_parser,
										   TBONDIElementStateInfo *in_top_info)
{
	slim_int ret;
	TBONDIElementStateInfo *child_info;
	slim_pix child_node_pix;
	slim_int child_node_type;

	/* in_top_info->fCurrentChildPix has to indicate next-processing child pix */
	child_node_pix = in_top_info->fCurrentChildPix;
	child_node_type = TBONDIPolicyParser_TreeType(in_parser, child_node_pix);
	child_info = TBONDIElementStateInfo_New(child_node_type, child_node_pix);
	if (child_info == slim_nil) {
		return SLIM_E_NOMEM;
	}
	ret = TBONDIPolicyStack_Push(&self->fStack, child_info);
	if (ret != SLIM_E_OK) {
		TBONDIElementStateInfo_Delete(child_info);
		return ret;
	}

	return ret;
}

static slim_int
TBONDISecurityDecision_CalcPromptResult(TBONDISecurityDecision *self)
{
	SLIM_ASSERT(self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW ||
				self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW ||
				self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOWALWAYS);

	if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOWALWAYS) {
		self->fResult = SLIM_BONDIPOLICY_RESULT_DENY;
		return TBONDIPromptCache_SetPromptResult(&self->fPromptCache, self->fRulePix, self->fResult, slim_true);
	}

	switch (self->fPromptType) {
	case SLIM_BONDIPOLICY_PROMPT_TYPE_ONESHOT:
		if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW) {
			/* allow once */
			self->fResult = SLIM_BONDIPOLICY_RESULT_PERMIT;
		} else if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW) {
			/* disallow once */
			self->fResult = SLIM_BONDIPOLICY_RESULT_DENY;
		} else {
			SLIM_ASSERT(slim_false);
			self->fResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
			return SLIM_E_GENERIC;
		}
		return SLIM_E_OK;
	case SLIM_BONDIPOLICY_PROMPT_TYPE_SESSION:
		if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW) {
			/* allow for session */
			self->fResult = SLIM_BONDIPOLICY_RESULT_PERMIT;
		} else if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW) {
			/* disallow once */
			self->fResult = SLIM_BONDIPOLICY_RESULT_DENY;
			return SLIM_E_OK;
		} else {
			SLIM_ASSERT(slim_false);
			self->fResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
			return SLIM_E_GENERIC;
		}
		return TBONDIPromptCache_SetPromptResult(&self->fPromptCache, self->fRulePix, self->fResult, slim_false);
	case SLIM_BONDIPOLICY_PROMPT_TYPE_BLANKET:
		if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW) {
			/* allow always */
			self->fResult = SLIM_BONDIPOLICY_RESULT_PERMIT;
		} else if (self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW) {
			/* disallow once */
			self->fResult = SLIM_BONDIPOLICY_RESULT_DENY;
			return SLIM_E_OK;
		} else {
			SLIM_ASSERT(slim_false);
			self->fResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
			return SLIM_E_GENERIC;
		}
		return TBONDIPromptCache_SetPromptResult(&self->fPromptCache, self->fRulePix, self->fResult, slim_true);
	default:
		SLIM_ASSERT(slim_false);
		self->fResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
		return SLIM_E_GENERIC;
	}

	/* Here is never called. */
	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}

static slim_int
TBONDISecurityDecision_PromptSecurity(TBONDISecurityDecision *self)
{
	TBONDISecurityPromptInfo prompt_info;
	slim_int type, result, policy_result;

	SLIM_ASSERT(self->fRulePix != slim_pix_nil);
	SLIM_ASSERT(self->fPromptType == SLIM_BONDIPOLICY_PROMPT_TYPE_ONESHOT);
	SLIM_ASSERT(self->fPromptResult == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW);

	result = TBONDIPromptCache_FindPromptResult(&self->fPromptCache, self->fRulePix, &policy_result);
	if (result == SLIM_E_OK) {
		/* todo implement non blocking case */
		self->fResult = policy_result;
		return SLIM_E_OK;
	}

	switch (self->fResult) {
	case SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET:
		type = SLIM_BONDIPOLICY_PROMPT_TYPE_BLANKET;
		break;
	case SLIM_BONDIPOLICY_RESULT_PROMPTSESSION:
		type = SLIM_BONDIPOLICY_PROMPT_TYPE_SESSION;
		break;
	case SLIM_BONDIPOLICY_RESULT_PROMPTONESHOT:
		type = SLIM_BONDIPOLICY_PROMPT_TYPE_ONESHOT;
		break;
	case SLIM_BONDIPOLICY_RESULT_INAPPLICABLE:
	case SLIM_BONDIPOLICY_RESULT_PERMIT:
	case SLIM_BONDIPOLICY_RESULT_DENY:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	self->fPromptType = type;

	prompt_info.fPromptType = type;
	prompt_info.fFeature = self->fResourceAttr.fFeature;
	prompt_info.fDeviceCaps = self->fResourceAttr.fDeviceCaps;
	prompt_info.fDeviceCapList = self->fResourceAttr.fDeviceCapList;
	prompt_info.fWidgetId = self->fSubjectAttr.fID;
	prompt_info.fWidgetName = self->fSubjectAttr.fName;

	TBONDISecurityManager_PromptProc(self->fSecurityManager, self->fPEP, &prompt_info);

	/* todo implement non blocking case */
	return TBONDISecurityDecision_CalcPromptResult(self);
}

void
TBONDISecurityDecision_ReplyPrompt(TBONDISecurityDecision *self, slim_int in_result)
{
	SLIM_ASSERT(in_result == SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW ||
				in_result == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW ||
				in_result == SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOWALWAYS);
	self->fPromptResult = in_result;
}

/*
 * return value:
 *	SLIM_E_OK
 *	SLIM_E_GENERIC
 *	SLIM_E_NOMEM
 */
static slim_int
TBONDISecurityDecision_StackProcess(TBONDISecurityDecision *self)
{
	TBONDIElementStateInfo *top_info;
	slim_int ret;
	iTBONDISecurityManager *iSecurityManager;
	TBONDIPolicyParser *parser;
	slim_int type;
	slim_pix node_pix;

	ret = SLIM_E_OK;

	top_info = TBONDIPolicyStack_Top(&self->fStack);
	SLIM_ASSERT(top_info != slim_nil);
	if (top_info == slim_nil) {
		return SLIM_E_GENERIC;
	}

	iSecurityManager = TBONDISecurityManager_Lock(self->fSecurityManager);
	parser = &iSecurityManager->fPolicyParser;

	node_pix = top_info->fPolicyTreePix;
	type = top_info->fType;

	switch (type) {
	case SLIM_BONDIPOLICY_TYPE_ROOT:
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
	case SLIM_BONDIPOLICY_TYPE_POLICY:
		ret = TBONDISecurityDecision_PolicyBaseCheck(self, parser, node_pix, top_info);
		break;
	case SLIM_BONDIPOLICY_TYPE_RULE:
		ret = TBONDISecurityDecision_RuleCheck(self, parser, node_pix, top_info);
		break;
	case SLIM_BONDIPOLICY_TYPE_CONDITION:
		ret = TBONDISecurityDecision_ConditionCheck(self, parser, node_pix, top_info);
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}

	/* Above TBONDISecurityDecision_*Check returns SLIM_E_STACK_POP or SLIM_E_STACK_PUSH,
	 * when it succeeded.
	 */
	SLIM_ASSERT(ret != SLIM_E_OK);
	switch (ret) {
	case SLIM_E_STACK_POP:
		self->fResult = top_info->fPrevResult;
		self->fRulePix = top_info->fPrevRulePix;
		TBONDIPolicyStack_Pop(&self->fStack);
		ret = SLIM_E_OK;
		break;
	case SLIM_E_STACK_PUSH:
		ret = TBONDISecurityDecision_Push(self, parser, top_info);
		break;
	default:
		break;
	}

	TBONDISecurityManager_Unlock(self->fSecurityManager);

	return ret;
}

/* decide permission to access API, etc. 
 *
 * out_result:
 *	SLIM_BONDIPOLICY_RESULT_INAPPLICABLE
 *	SLIM_BONDIPOLICY_RESULT_PERMIT
 *	SLIM_BONDIPOLICY_RESULT_DENY
 *
 * return value:
 *	SLIM_E_OK
 *	SLIM_E_GENERIC
 *	SLIM_E_NOMEM
 */
 /* TODO: implementation of error process */
slim_int
TBONDISecurityDecision_CheckPolicy(TBONDISecurityDecision *self, slim_char *in_feature,
						slim_opaque in_jscustom_manager, slim_pix in_method_pix,
						slim_opaque in_argv, slim_int in_argc, slim_int *out_result)
{
	slim_int ret;
	iTBONDISecurityManager *iSecurityManager;
	TBONDIPolicyParser *parser;
	slim_pix root_node_pix;
	TBONDIElementStateInfo *top_info;

	slim_int len;

	*out_result = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
	top_info = slim_nil;

	if (self->fPDPState == SLIM_BONDIPOLICY_PDPSTATE_NONE) {
		ret = TBONDISecurityInformation_GetSubjectAttributeInfo(&self->fPIP, &self->fSubjectAttr);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}

	TBONDIResourceAttributeInfo_Initialize(&self->fResourceAttr);

	ret = TBONDISecurityInformation_GetResourceAttributeInfo(&self->fPIP, self->fSecurityManager, in_feature, in_jscustom_manager, 
												in_method_pix, in_argv, in_argc, &self->fResourceAttr);
	if (ret != SLIM_E_OK) {
		goto end;
	}
	ret = TBONDISecurityInformation_GetEnvironmentAttributeInfo(&self->fPIP, &self->fEnvironmentAttr);
	if (ret != SLIM_E_OK) {
		goto end;
	}

	iSecurityManager = TBONDISecurityManager_Locate(self->fSecurityManager);
	parser = &iSecurityManager->fPolicyParser;
	root_node_pix = TBONDIPolicyParser_TreeRoot(parser);
	TBONDISecurityManager_Unlocate(self->fSecurityManager);
	top_info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, root_node_pix);
	if (top_info == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto end;
	}
	ret = TBONDIPolicyStack_Push(&self->fStack, top_info);
	if (ret != SLIM_E_OK) {
		TBONDIElementStateInfo_Delete(top_info);
		goto end;
	}
	self->fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	while (top_info != slim_nil) {
		ret = TBONDISecurityDecision_StackProcess(self);
		if (ret != SLIM_E_OK) {
			TBONDIPolicyStack_Clear(&self->fStack);
			goto end;
		}
		top_info = TBONDIPolicyStack_Top(&self->fStack);
	}

	switch (self->fResult) {
	case SLIM_BONDIPOLICY_RESULT_INAPPLICABLE:
	case SLIM_BONDIPOLICY_RESULT_PERMIT:
	case SLIM_BONDIPOLICY_RESULT_DENY:
		break;
	case SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET:
	case SLIM_BONDIPOLICY_RESULT_PROMPTSESSION:
	case SLIM_BONDIPOLICY_RESULT_PROMPTONESHOT:
		ret = TBONDISecurityDecision_PromptSecurity(self);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	*out_result = self->fResult;

	len = TOpaqueList_Length(&self->fStack);
	SLIM_ASSERT(len == 0);

end:
	TBONDIResourceAttributeInfo_Finalize(&self->fResourceAttr);

	self->fResult = SLIM_BONDIPOLICY_RESULT_INAPPLICABLE;
	self->fRulePix = slim_pix_nil;
	self->fPDPState = SLIM_BONDIPOLICY_PDPSTATE_DONE;
	self->fPromptType = SLIM_BONDIPOLICY_PROMPT_TYPE_ONESHOT; /* default*/
	self->fPromptResult = SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW; /* default */

	return ret;
}

slim_int
TBONDISecurityDecision_IsPromptStorageChanged(TBONDISecurityDecision *self, slim_bool* out_changed)
{
	slim_int ret;

	ret = TBONDIPromptCache_IsStorageChanged(&self->fPromptCache, out_changed);

	return ret;
}

slim_int
TBONDISecurityDecision_SerializedPromptStorageSize(TBONDISecurityDecision *self, slim_int* out_size)
{
	*out_size = TBONDIPromptCache_SerializedStorageSize(&self->fPromptCache);

	return SLIM_E_OK;
}

slim_int
TBONDISecurityDecision_SerializePromptStorage(TBONDISecurityDecision *self, TBONDIPromptStorageCookie *inout_cookie, slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int ret;

	ret = TBONDIPromptCache_SerializeStorage(&self->fPromptCache, inout_cookie, out_buf, in_len, out_len);

	return ret;
}

slim_int
TBONDISecurityDecision_DeserializePromptStorage(TBONDISecurityDecision *self, TBONDIPromptStorageCookie *inout_cookie, slim_char *in_buf, slim_int in_len, slim_int *out_len)
{
	slim_int ret;

	ret = TBONDIPromptCache_DeserializeStorage(&self->fPromptCache, inout_cookie, in_buf, in_len, out_len);

	return ret;
}

slim_int
TBONDISecurityDecision_PromptCacheInfo(TBONDISecurityDecision *self,
										  TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num)
{
	return TBONDIPromptCache_PromptCacheInfo(&self->fPromptCache, out_info, out_num);
}

void
TBONDISecurityDecision_ClearPromptData(TBONDISecurityDecision *self)
{
	TBONDIPromptCache_ClearPromptData(&self->fPromptCache);
}

#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_DECISION_TEST

static int
pdp_test_FinalizeSubjectAttributeInfoProc(slim_opaque in_user_data, TBONDISubjectAttributeInfo *in_info)
{
	return SLIM_E_OK;
}

static void
pdp_test001()
{
	TBONDIPolicyStack stack;
	TBONDIElementStateInfo *info;
	slim_int len, result;
	slim_bool ok;

	ok = TBONDIPolicyStack_Initialize(&stack);
	SLIM_ASSERT(ok);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 0);

	/* test parameters */
	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, slim_pix_nil);
	result = TBONDIPolicyStack_Push(&stack, info);
	SLIM_ASSERT(result == SLIM_E_OK);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 1);

	info = TBONDIPolicyStack_Top(&stack);
	SLIM_ASSERT(info != slim_nil);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 1);

	TBONDIPolicyStack_Pop(&stack);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 0);

	/* test parameters */
	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, slim_pix_nil);
	result = TBONDIPolicyStack_Push(&stack, info);
	SLIM_ASSERT(result == SLIM_E_OK);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 1);

	info = TBONDIPolicyStack_Top(&stack);
	SLIM_ASSERT(info != slim_nil);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 1);
	info->fPrevResult = SLIM_BONDIPOLICY_RESULT_PERMIT;

	/* test parameters */
	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, slim_pix_nil);
	result = TBONDIPolicyStack_Push(&stack, info);
	SLIM_ASSERT(result == SLIM_E_OK);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 2);

	TBONDIPolicyStack_Pop(&stack);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 1);

	info = TBONDIPolicyStack_Top(&stack);
	SLIM_ASSERT(info != slim_nil);
	len = TOpaqueList_Length(&stack);
	SLIM_ASSERT(len == 1);
	SLIM_ASSERT(info->fPrevResult == SLIM_BONDIPOLICY_RESULT_PERMIT);

	TBONDIPolicyStack_Finalize(&stack);
}

static void
pdp_test002()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;

	xml = SLIM_T("<policy-set id='hogehoge' combine='deny-overrides'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test003()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;

	xml = SLIM_T(
		"	<signed-policy id='hogehoge' combine='deny-overrides'>"
		"		<policy-set id='foobar' combine='deny-overrides'>"
		"		</policy-set>"
		"	</signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test004()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy-set id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id' match='MATCH' func='equal'/>"
		"			</subject>"
		"		</target>"
		"	</policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fID = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fID != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fID, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fID, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fID, &cookie);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fID);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test005()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test006()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;

	xml = SLIM_T(
		"	<policy id='foobar' combine='permit-overrides'>"
		"		<rule effect='deny'/>"
		"		<rule effect='prompt-session'/>"
		"		<rule effect='prompt-blanket'/>"
		"		<rule effect='prompt-oneshot'/>"
		"		<rule effect='permit'/>"
		"		<rule effect='deny'/>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_DENY);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	pdp.fResult = info->fPrevResult;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_DENY);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fRulePix = info->fPrevRulePix;
	pdp.fResult = info->fPrevResult;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PROMPTSESSION);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	pdp.fResult = info->fPrevResult;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PROMPTSESSION);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	pdp.fResult = info->fPrevResult;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PROMPTONESHOT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	pdp.fResult = info->fPrevResult;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test007()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id' match='MATCH' func='equal'/>"
		"				<subject-match attr='id' match='MATCH' func='equal'/>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fID = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fID != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fID, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fID, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fID, &cookie);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fID);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test008()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id' match='NOMATCH' func='equal'/>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fID = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fID != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fID, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fID, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fID, &cookie);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_INAPPLICABLE);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fID);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test009()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id' match='NOMATCH' func='equal'/>"
		"			</subject>"
		"			<subject>"
		"				<subject-match attr='id' match='MATCH' func='equal'/>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fID = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fID != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fID, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fID, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fID, &cookie);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fID);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test010()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<subject-match attr='id' match='MATCH' func='equal'/>"
		"				<subject-match attr='version' match='MATCH' func='equal'/>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fID = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fID != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fID, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fID, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fID, &cookie);

	pdp.fSubjectAttr.fVersion = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fVersion != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fVersion, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fVersion, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fVersion, &cookie);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_CONDITION);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_ConditionCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_CONDITION_MATCH);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fID);
	TString_Delete(pdp.fSubjectAttr.fVersion);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test011()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition combine='or'>"
		"				<subject-match attr='id' match='NOMATCH' func='equal'/>"
		"				<condition>"
		"					<subject-match attr='id' match='MATCH' func='equal'/>"
		"				</condition>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fID = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fID != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fID, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fID, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fID, &cookie);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_CONDITION);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_ConditionCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	pdp.fResult = info->fPrevResult;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_CONDITION_NOMATCH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_CONDITION);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_ConditionCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_CONDITION_MATCH);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_CONDITION);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_ConditionCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_CONDITION_MATCH);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fID);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test012()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	TStringFormatCookie cookie;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<resource-match attr='api-feature'"
		"					func='equal'><subject-attr attr='version'/></resource-match>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fSubjectAttr.fVersion = String_NewSS(slim_nil, 0);
	SLIM_ASSERT(pdp.fSubjectAttr.fVersion != slim_nil);
	TString_StartFormat(pdp.fSubjectAttr.fVersion, &cookie);
	TString_FormatCS(pdp.fSubjectAttr.fVersion, &cookie, SLIM_T("MATCH"));
	TString_EndFormat(pdp.fSubjectAttr.fVersion, &cookie);

	pdp.fResourceAttr.fFeature = SLIM_T("MATCH");
	SLIM_ASSERT(pdp.fResourceAttr.fFeature != slim_nil);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_CONDITION);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_ConditionCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_CONDITION_MATCH);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	TString_Delete(pdp.fSubjectAttr.fVersion);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

static void
pdp_test013()
{
	TBONDIPolicyParser parser;
	TBONDISecurityDecision pdp;
	slim_pix pix, rule_pix;
	slim_int ret, i;
	slim_char *xml;
	TBONDIElementStateInfo *info;
	slim_char *devicecap_list[] = {
		SLIM_T("AA"), SLIM_T("AAcdataBB"), SLIM_T("BB")
	};
	TFixedString *list;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<resource-match attr='device-cap' func='equal'>"
		"					<resource-attr attr='device-cap'/>cdata<resource-attr attr='device-cap'/>"
		"				</resource-match>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	ret = TBONDISecurityDecision_Initialize(&pdp, slim_nil, slim_nil, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);

	pdp.fResourceAttr.fDeviceCaps = 3;
	pdp.fResourceAttr.fDeviceCapList = slim_handle_alloc(pdp.fResourceAttr.fDeviceCaps
														* sizeof(TFixedString));
	SLIM_ASSERT(pdp.fResourceAttr.fDeviceCapList != slim_nil);
	list = slim_handle_lock(pdp.fResourceAttr.fDeviceCapList);
	list[0] = FixedString_NewCS(devicecap_list[0]);
	list[1] = FixedString_NewCS(devicecap_list[1]);
	list[2] = FixedString_NewCS(devicecap_list[2]);
	slim_handle_unlock(pdp.fResourceAttr.fDeviceCapList);

	info = TBONDIElementStateInfo_New(SLIM_BONDIPOLICY_TYPE_ROOT, pix);
	SLIM_ASSERT(info != slim_nil);
	ret = TBONDIPolicyStack_Push(&pdp.fStack, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	pdp.fPDPState = SLIM_BONDIPOLICY_PDPSTATE_STACKREADY;

	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_PUSH);
	ret = TBONDISecurityDecision_Push(&pdp, &parser, info);
	SLIM_ASSERT(ret == SLIM_E_OK);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_CONDITION);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_ConditionCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_CONDITION_MATCH);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_RULE);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_RuleCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	rule_pix = pix;
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_POLICY);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info != slim_nil);
	SLIM_ASSERT(info->fType == SLIM_BONDIPOLICY_TYPE_ROOT);

	pix = info->fPolicyTreePix;
	ret = TBONDISecurityDecision_PolicyBaseCheck(&pdp, &parser, pix, info);
	SLIM_ASSERT(ret == SLIM_E_STACK_POP);
	pdp.fResult = info->fPrevResult;
	pdp.fRulePix = info->fPrevRulePix;
	SLIM_ASSERT(pdp.fResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT(pdp.fRulePix == rule_pix);
	TBONDIPolicyStack_Pop(&pdp.fStack);
	info = TBONDIPolicyStack_Top(&pdp.fStack);
	SLIM_ASSERT(info == slim_nil);

	list = slim_handle_lock(pdp.fResourceAttr.fDeviceCapList);
	for (i = 0; i < pdp.fResourceAttr.fDeviceCaps; i++) {
		TFixedString_Delete(list[i]);
	}
	slim_handle_unlock(pdp.fResourceAttr.fDeviceCapList);
	slim_handle_free(pdp.fResourceAttr.fDeviceCapList);
	TBONDIPolicyParser_Finalize(&parser);
	TBONDISecurityInformation_SetSubjectAttributeCallback(&pdp.fPIP, slim_nil, pdp_test_FinalizeSubjectAttributeInfoProc);
	TBONDISecurityDecision_Finalize(&pdp);
}

SLIM_API void
TBONDISecurityDecision_TEST(void)
{
	pdp_test001();
	pdp_test002();
	pdp_test003();
	pdp_test004();
	pdp_test005();
	pdp_test006();
	pdp_test007();
	pdp_test008();
	pdp_test009();
	pdp_test010();
	pdp_test011();
	pdp_test012();
	pdp_test013();
}

#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_DECISION_TEST */

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
