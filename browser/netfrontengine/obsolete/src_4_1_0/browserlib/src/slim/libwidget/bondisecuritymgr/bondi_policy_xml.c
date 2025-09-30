/*
	bondi_policyparser.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  bondi_policyparser.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/widget/bondisecuritymgr/bondisecuritymgr.h>
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyparser.h>

#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST
#define BONDI_SIGNATURE_PARSER_TEST_BUFLEN 10240
#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST */

#define TBONDIPolicyParser_CurrentTreeType(self) (TBONDIPolicyParser_TreeType((self),(self)->fCurrentPix))

static slim_int
BONDIPolicyParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, TString *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index;
	slim_split_ss name, value;
	TString str;

	result = SLIM_SAXHNDL_E_GENERIC;
	SLIM_SPLIT_SS_SET(name, in_name, in_len);

	/*
	 * Don't call TXMLAttributes_StartRead() before TXMLAttributes_GetIndex().
	 * TXMLAttributes_GetIndex() calls TXMLAttributes_EndRead() internally, therefore,
	 * TXMLAttributes_GetValue() fails.
	 */

	index = TXMLAttributes_GetIndex(in_attr, in_ns_uri, &name);
	if (index < 0) {
		if (in_optional) {
			return SLIM_SAXHNDL_E_OK;
		}
		return SLIM_SAXHNDL_E_PARSE;
	}

	ok = TXMLAttributes_StartRead(in_attr);
	if (!ok) {
		result = SLIM_SAXHNDL_E_NOMEM;
		goto end;
	}

	ok = TXMLAttributes_GetValue(in_attr, index, &value.s, &value.len);
	if (!ok) {
		return SLIM_SAXHNDL_E_GENERIC;
	}

	str = String_NewSS(value.s, value.len);
	if (str == slim_nil) {
		result = SLIM_SAXHNDL_E_NOMEM;
		goto end;
	}

	*out_value = str;
	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

static slim_int
BONDIPolicyParser_AttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, slim_split_ss *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index;
	slim_split_ss name;

	result = SLIM_SAXHNDL_E_GENERIC;
	SLIM_SPLIT_SS_SET(name, in_name, in_len);
	slim_memset(out_value, 0, sizeof(slim_split_ss));

	/*
	 * Don't call TXMLAttributes_StartRead() before TXMLAttributes_GetIndex().
	 * TXMLAttributes_GetIndex() calls TXMLAttributes_EndRead() internally, therefore,
	 * TXMLAttributes_GetValue() fails.
	 */

	index = TXMLAttributes_GetIndex(in_attr, in_ns_uri, &name);
	if (index < 0) {
		if (in_optional) {
			return SLIM_SAXHNDL_E_OK;
		}
		return SLIM_SAXHNDL_E_PARSE;
	}

	ok = TXMLAttributes_StartRead(in_attr);
	if (!ok) {
		result = SLIM_SAXHNDL_E_NOMEM;
		goto end;
	}

	ok = TXMLAttributes_GetValue(in_attr, index, &out_value->s, &out_value->len);
	if (!ok) {
		return SLIM_SAXHNDL_E_GENERIC;
	}

	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

static void
TBONDIPolicyTree_Tidy(TTree *self, slim_pix in_pix, slim_opaque in_arg)
{
	TBONDIPolicy *item;
	item = TBONDIPolicyTree_ItemLocate(self, in_pix);

	switch (item->uBase.fType) {
	case SLIM_BONDIPOLICY_TYPE_BASE:
		/* match attr root node (dummy node) */
		break;
	case SLIM_BONDIPOLICY_TYPE_POLICY:
		if (item->uPolicy.fDescription != slim_nil) {
			TString_Delete(item->uPolicy.fDescription);
			item->uPolicy.fDescription = slim_nil;
		}
		/* fall through */
	case SLIM_BONDIPOLICY_TYPE_ROOT:
		/* root node (dummy node) */
		/* fall through */
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		if (item->uPolicyBase.fID != slim_nil) {
			TString_Delete(item->uPolicyBase.fID);
			item->uPolicyBase.fID = slim_nil;
		}
		if (item->uPolicyBase.fTarget != slim_pix_nil) {
			TBONDIPolicyTree_TidyRemove(self, item->uPolicySet.fBase.fTarget);
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_TARGET:
		break;
	case SLIM_BONDIPOLICY_TYPE_RULE:
		break;
	case SLIM_BONDIPOLICY_TYPE_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_CONDITION:
		if (item->uMatchBase.fMatchAttrRoot != slim_pix_nil) {
			TBONDIPolicyTree_TidyRemove(self, item->uMatchBase.fMatchAttrRoot);
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
		if (item->uMatchAttr.fMatch != slim_nil) {
			TString_Delete(item->uMatchAttr.fMatch);
			item->uMatchAttr.fMatch = slim_nil;
		}
		if (item->uMatchAttrBase.fAttrCDATA != slim_nil) {
			TString_Delete(item->uMatchAttrBase.fAttrCDATA);
			item->uMatchAttrBase.fAttrCDATA = slim_nil;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_ENVIRONMENT:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT:
		if (item->uMatchAttrBase.fAttrCDATA != slim_nil) {
			TString_Delete(item->uMatchAttrBase.fAttrCDATA);
			item->uMatchAttrBase.fAttrCDATA = slim_nil;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA:
		if (item->uPCDATA.fPCDATA != slim_nil) {
			TString_Delete(item->uPCDATA.fPCDATA);
			item->uPCDATA.fPCDATA = slim_nil;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TBONDIPolicyTree_ItemUnlocate(self, in_pix);
}

static slim_int
TBONDIPolicyParser_TreeListLength(TBONDIPolicyParser *self, slim_pix in_parent)
{
	slim_int len;
	slim_pix pix;

	len = 0;
	pix = TBONDIPolicyParser_TreeFirstChild(self, in_parent);
	while (pix != slim_pix_nil) {
		len++;
		pix = TBONDIPolicyParser_TreeNext(self, pix);
	}

	return len;
}

static slim_int
TBONDIPolicyParser_HandlePolicyCombineValue(TBONDIPolicyParser *self, slim_split_ss *in_value, slim_int in_type, slim_int *out_combine)
{
	TBONDIPolicyXMLValueInfo *info;

	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(out_combine != slim_nil);
	SLIM_ASSERT(in_type > 0);

	*out_combine = SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES;

	switch (in_type) {
	case SLIM_BONDIPOLICY_TYPE_POLICY:
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	if (in_value->len == 0) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = BONDIPolicyXMLValueInfo_CaseFindSS(in_value->s, in_value->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_BONDI_POLICYVL_deny_overrides:
		*out_combine = SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES;
		break;
	case SLIM_TKID_BONDI_POLICYVL_permit_overrides:
		*out_combine = SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES;
		break;
	case SLIM_TKID_BONDI_POLICYVL_first_matching_target:
		if (in_type == SLIM_BONDIPOLICY_TYPE_POLICY) {
			return SLIM_SAXHNDL_E_PARSE;
		}
		*out_combine = SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTMATCHINGTARGET;
		break;
	case SLIM_TKID_BONDI_POLICYVL_first_applicable:
		switch (in_type) {
		case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
			return SLIM_SAXHNDL_E_PARSE;
		default:
			break;
		}
		*out_combine = SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTAPPLICABLE;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandlePolicyBaseElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr, slim_int in_type, TBONDIPolicy_PolicyBase *inout_policybase)
{
	slim_int result;
	slim_split_ss value;

	SLIM_ASSERT(in_type > 0);
	SLIM_ASSERT(inout_policybase != slim_nil);

	inout_policybase->fID = slim_nil;
	result = BONDIPolicyParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_BONDI_POLICYAT_id, SLIM_TKLEN_BONDI_POLICYAT_id, slim_true, &inout_policybase->fID);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	result = BONDIPolicyParser_AttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_BONDI_POLICYAT_combine, SLIM_TKLEN_BONDI_POLICYAT_combine, slim_true, &value);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	result = TBONDIPolicyParser_HandlePolicyCombineValue(self, &value, in_type, &inout_policybase->fCombine);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	return SLIM_SAXHNDL_E_OK;

err:
	if (inout_policybase->fID != slim_nil) {
		TString_Delete(inout_policybase->fID);
		inout_policybase->fID = slim_nil;
	}
	return result;
}

static slim_int
TBONDIPolicyParser_HandleSignedPolicyElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_int result;
	slim_pix pix;
	TBONDIPolicy *item;

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_SignedPolicy), SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLock(self, pix);

	result = TBONDIPolicyParser_HandlePolicyBaseElement(self, in_attr, SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY, &item->uPolicyBase);
	if (result != SLIM_SAXHNDL_E_OK) {
		TBONDIPolicyParser_TreeItemUnlock(self, pix);
		TBONDIPolicyParser_TreeTidyRemove(self, pix);
		return result;
	}

	TBONDIPolicyParser_TreeItemUnlock(self, pix);

	SLIM_ASSERT(self->fCurrentPix);
	TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, pix);
	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandlePolicySetElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_int result;
	slim_pix pix;
	TBONDIPolicy *item;


	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_PolicySet), SLIM_BONDIPOLICY_TYPE_POLICYSET);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLock(self, pix);

	result = TBONDIPolicyParser_HandlePolicyBaseElement(self, in_attr, SLIM_BONDIPOLICY_TYPE_POLICYSET, &item->uPolicyBase);
	if (result != SLIM_SAXHNDL_E_OK) {
		TBONDIPolicyParser_TreeItemUnlock(self, pix);
		TBONDIPolicyParser_TreeTidyRemove(self, pix);
		return result;
	}

	TBONDIPolicyParser_TreeItemUnlock(self, pix);

	SLIM_ASSERT(self->fCurrentPix);
	TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, pix);
	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandlePolicyElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_int result;
	slim_pix pix;
	TBONDIPolicy *item;


	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_Policy), SLIM_BONDIPOLICY_TYPE_POLICY);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLock(self, pix);

	result = TBONDIPolicyParser_HandlePolicyBaseElement(self, in_attr, SLIM_BONDIPOLICY_TYPE_POLICY, &item->uPolicyBase);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	item->uPolicy.fDescription = slim_nil;
	result = BONDIPolicyParser_MakeAttrString(in_attr, self->fEmptyNSURI, SLIM_TKNAM_BONDI_POLICYAT_description,
			SLIM_TKLEN_BONDI_POLICYAT_description, slim_true, &item->uPolicy.fDescription);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	TBONDIPolicyParser_TreeItemUnlock(self, pix);

	SLIM_ASSERT(self->fCurrentPix);
	TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, pix);
	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;

err:
	TBONDIPolicyParser_TreeItemUnlock(self, pix);
	TBONDIPolicyParser_TreeTidyRemove(self, pix);
	return result;
}

static slim_int
TBONDIPolicyParser_HandleTargetElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_int type;
	slim_pix pix;
	TBONDIPolicy *item;

	type = TBONDIPolicyParser_CurrentTreeType(self);

	switch (type) {
	case SLIM_BONDIPOLICY_TYPE_POLICY:
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	item = TBONDIPolicyParser_TreeItemLocate(self, self->fCurrentPix);
	pix = item->uPolicyBase.fTarget;
	TBONDIPolicyParser_TreeItemUnlocate(self, self->fCurrentPix);
	if (pix != slim_pix_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_Target), SLIM_BONDIPOLICY_TYPE_TARGET);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}
	item = TBONDIPolicyParser_TreeItemLocate(self, pix);
	item->uTarget.fParent = self->fCurrentPix;
	TBONDIPolicyParser_TreeItemUnlocate(self, pix);

	item = TBONDIPolicyParser_TreeItemLocate(self, self->fCurrentPix);
	item->uPolicyBase.fTarget = pix;
	TBONDIPolicyParser_TreeItemUnlocate(self, self->fCurrentPix);

	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleEffectValue(TBONDIPolicyParser *self, slim_split_ss *in_value, slim_int *out_effect)
{
	TBONDIPolicyXMLValueInfo *info;

	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(out_effect != slim_nil);

	*out_effect = SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT;

	info = BONDIPolicyXMLValueInfo_CaseFindSS(in_value->s, in_value->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}
	switch (info->fBase.fID) {
	case SLIM_TKID_BONDI_POLICYVL_permit:
		*out_effect = SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT;
		break;
	case SLIM_TKID_BONDI_POLICYVL_prompt_blanket:
		*out_effect = SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTBLANKET;
		break;
	case SLIM_TKID_BONDI_POLICYVL_prompt_session:
		*out_effect = SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTSESSION;
		break;
	case SLIM_TKID_BONDI_POLICYVL_prompt_oneshot:
		*out_effect = SLIM_BONDIPOLICY_RULE_EFFECT_PROMPTONESHOT;
		break;
	case SLIM_TKID_BONDI_POLICYVL_deny:
		*out_effect = SLIM_BONDIPOLICY_RULE_EFFECT_DENY;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleRuleElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_int result, effect;
	slim_pix pix;
	TBONDIPolicy *item;
	slim_split_ss value;

	SLIM_ASSERT(TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_POLICY);

	result = BONDIPolicyParser_AttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_BONDI_POLICYAT_effect, SLIM_TKLEN_BONDI_POLICYAT_effect, slim_false, &value);
	switch (result) {
	case SLIM_SAXHNDL_E_OK:
		result = TBONDIPolicyParser_HandleEffectValue(self, &value, &effect);
		if (result != SLIM_SAXHNDL_E_OK) {
			return result;
		}
		break;
	case SLIM_SAXHNDL_E_GENERIC:
	case SLIM_SAXHNDL_E_NOMEM:
		return result;
	default:
		/* set default value */
		effect = SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT;
		break;
	}

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_Rule), SLIM_BONDIPOLICY_TYPE_RULE);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}
	item = TBONDIPolicyParser_TreeItemLocate(self, pix);
	item->uRule.fEffect = effect;
	TBONDIPolicyParser_TreeItemUnlocate(self, pix);

	TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, pix);
	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleSubjectElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_pix pix;
	TBONDIPolicy *item;

	SLIM_ASSERT(TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_TARGET);

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_Subject), SLIM_BONDIPOLICY_TYPE_SUBJECT);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLocate(self, pix);
	item->uMatchBase.fMatchAttrRoot = slim_pix_nil;
	TBONDIPolicyParser_TreeItemUnlocate(self, pix);

	TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, pix);
	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_bool
TBONDIPolicyParser_HasChildNodes(TBONDIPolicyParser *self, slim_pix in_parent_pix)
{
	/* This function supports "condition" and "subject", "target" only. */

	int len, type;
	TBONDIPolicy *item;
	len = TBONDIPolicyParser_TreeListLength(self, in_parent_pix);
	SLIM_ASSERT(len >= 0);
	if (len > 0) {
		return slim_true;
	}

	type = TBONDIPolicyParser_TreeType(self, in_parent_pix);
	switch (type) {
	case SLIM_BONDIPOLICY_TYPE_CONDITION:
	case SLIM_BONDIPOLICY_TYPE_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_TARGET:
		item = TBONDIPolicyParser_TreeItemLocate(self, in_parent_pix);
		len += TBONDIPolicyParser_TreeListLength(self, item->uMatchBase.fMatchAttrRoot);
		SLIM_ASSERT(len >= 0);
		TBONDIPolicyParser_TreeItemUnlocate(self, in_parent_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return len > 0;
}

static slim_bool
TBONDIPolicyParser_HasFirstChild(TBONDIPolicyParser *self, slim_pix in_parent_pix)
{
	slim_pix pix;

	pix = TBONDIPolicyParser_TreeFirstChild(self, in_parent_pix);
	if (pix != slim_pix_nil) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static slim_int
TBONDIPolicyParser_HandleConditionCombineValue(TBONDIPolicyParser *self, slim_split_ss *in_value, slim_int *out_combine)
{
	TBONDIPolicyXMLValueInfo *info;

	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(out_combine != slim_nil);

	*out_combine = SLIM_BONDIPOLICY_CONDITION_COMBINE_AND;

	if (in_value->len == 0) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = BONDIPolicyXMLValueInfo_CaseFindSS(in_value->s, in_value->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_BONDI_POLICYVL_and:
		*out_combine = SLIM_BONDIPOLICY_CONDITION_COMBINE_AND;
		break;
	case SLIM_TKID_BONDI_POLICYVL_or:
		*out_combine = SLIM_BONDIPOLICY_CONDITION_COMBINE_OR;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleConditionElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr)
{
	slim_pix pix;
	TBONDIPolicy *item;
	slim_int combine, result, len;
	slim_split_ss value;

	SLIM_ASSERT(TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_RULE ||
			TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_CONDITION);

	if (TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_RULE) {
		len = TBONDIPolicyParser_TreeListLength(self, self->fCurrentPix);
		if (len > 0) {
			return SLIM_SAXHNDL_E_PARSE;
		}
	}

	result = BONDIPolicyParser_AttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_BONDI_POLICYAT_combine, SLIM_TKLEN_BONDI_POLICYAT_combine, slim_true, &value);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_Condition), SLIM_BONDIPOLICY_TYPE_CONDITION);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	result = TBONDIPolicyParser_HandleConditionCombineValue(self, &value, &combine);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	item = TBONDIPolicyParser_TreeItemLocate(self, pix);
	item->uCondition.fCombine = combine;
	item->uMatchBase.fMatchAttrRoot = slim_pix_nil;
	TBONDIPolicyParser_TreeItemUnlocate(self, pix);

	TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, pix);
	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleMatchAttrFuncValue(TBONDIPolicyParser *self, slim_split_ss *in_value, slim_int *out_matchattr)
{
	TBONDIPolicyXMLValueInfo *info;

	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(out_matchattr != slim_nil);

	*out_matchattr = SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB;

	if (in_value->len == 0) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = BONDIPolicyXMLValueInfo_CaseFindSS(in_value->s, in_value->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_BONDI_POLICYVL_glob:
		*out_matchattr = SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB;
		break;
	case SLIM_TKID_BONDI_POLICYVL_equal:
		*out_matchattr = SLIM_BONDIPOLICY_MATCHATTR_FUNC_EQUAL;
		break;
	case SLIM_TKID_BONDI_POLICYVL_regexp:
		*out_matchattr = SLIM_BONDIPOLICY_MATCHATTR_FUNC_REGEXP;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleMatchAttrBaseValue(TBONDIPolicyParser *self, slim_split_ss *in_value, slim_int *out_attr, slim_int in_type)
{
	TBONDIPolicyXMLMatchAttrInfo *info;
	slim_bool ok;
	slim_int id;
	slim_split_ss ss[2];

	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(out_attr != slim_nil);

	if (in_value->len <= 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	SLIM_SPLIT_SS_SET(ss[0], in_value->s, in_value->len);
	slim_splboth_char(ss, '.');

	info = BONDIPolicyXMLMatchAttrInfo_CaseFindSS(ss[1].s, ss[1].len);
	if (info != slim_nil) {
		id = info->fBase.fID;
	} else {
		/* comparing "param:" */
		ok = slim_ss_streq_cs(in_value->s, SLIM_TKLEN_BONDI_POLICY_MATCHATTR_param_, SLIM_TKNAM_BONDI_POLICY_MATCHATTR_param_);
		if (ok) {
			id = SLIM_TKID_BONDI_POLICY_MATCHATTR_param_;
		} else {
			return SLIM_SAXHNDL_E_PARSE;
		}
	}

	switch (in_type) {
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT:
		switch (id) {
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_class:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_CLASS;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_install_uri:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_INSTALLURI;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_id:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_version:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_VERSION;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_distributor_key_cn:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_DISTRIBUTORKEYCN;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_distributor_key_root_cn:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_DISTRIBUTORKEYROOTCN;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_author_key_cn:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_AUTHORKEYCN;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_author_key_root_cn:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_AUTHORKEYROOTCN;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_widget_attr_id:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRID;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_widget_attr_version:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRVERSION;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_widget_attr_height:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRHEIGHT;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_widget_attr_width:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_WIDGETATTRWIDTH;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_network_access_uri:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_NETWORKACCESSURI;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SAXHNDL_E_PARSE;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_RESOURCE:
		switch (id) {
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_device_cap:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_DEVICECAP;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_api_feature:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_APIFEATURE;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_param_:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_PARAM;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SAXHNDL_E_PARSE;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_ENVIRONMENT:
		switch (id) {
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_roaming:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_ROAMING;
			break;
		case SLIM_TKID_BONDI_POLICY_MATCHATTR_bearer_type:
			*out_attr = SLIM_BONDIPOLICY_MATCHATTR_ATTR_BEARERTYPE;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SAXHNDL_E_PARSE;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SAXHNDL_E_PARSE;
	}
	return SLIM_SAXHNDL_E_OK;
}

static void  
TBONDIPolicyParser_HandleModifierSuffix(slim_split_ss in_attrvalue, slim_int *out_modifiertype)
{
	TBONDIPolicyXMLModifierInfo *modinfo;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_attrvalue.s, in_attrvalue.len);
	slim_splboth_char(ss, '.');

	modinfo = BONDIPolicyXMLModifierInfo_CaseFindSS(ss[0].s, ss[0].len);
	if (modinfo == slim_nil) {
		return;
	} else {
		switch (modinfo->fBase.fID) {
		case SLIM_TKID_BONDI_POLICY_MODIFIER_scheme:
			*out_modifiertype = SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEME;
			break;
		case SLIM_TKID_BONDI_POLICY_MODIFIER_authority:
			*out_modifiertype = SLIM_BONDIPOLICY_MODIFIERTYPE_AUTHORITY;
			break;
		case SLIM_TKID_BONDI_POLICY_MODIFIER_scheme_authority:
			*out_modifiertype = SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEMEAUTHORITY;
			break;
		case SLIM_TKID_BONDI_POLICY_MODIFIER_host:
			*out_modifiertype = SLIM_BONDIPOLICY_MODIFIERTYPE_HOST;
			break;
		case SLIM_TKID_BONDI_POLICY_MODIFIER_path:
			*out_modifiertype = SLIM_BONDIPOLICY_MODIFIERTYPE_PATH;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}
}

static slim_int
TBONDIPolicyParser_HandleMatchAttrBaseElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr, slim_int in_type, TBONDIPolicy_MatchAttrBase *inout_matchattrbase)
{
	slim_int result;
	slim_split_ss value;

	result = BONDIPolicyParser_AttrString(in_attr, self->fEmptyNSURI,
			SLIM_TKNAM_BONDI_POLICYAT_attr, SLIM_TKLEN_BONDI_POLICYAT_attr, slim_true, &value);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	result = TBONDIPolicyParser_HandleMatchAttrBaseValue(self, &value, &inout_matchattrbase->fAttr, in_type);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	inout_matchattrbase->fAttrCDATA = slim_nil;
	inout_matchattrbase->fModifierType = SLIM_BONDIPOLICY_MODIFIERTYPE_NOMODIFY;

	switch (inout_matchattrbase->fAttr) {
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_PARAM:
		inout_matchattrbase->fAttrCDATA = String_NewSS(value.s + SLIM_TKLEN_BONDI_POLICY_MATCHATTR_param_,
				value.len - SLIM_TKLEN_BONDI_POLICY_MATCHATTR_param_);
		if (inout_matchattrbase->fAttrCDATA == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		break;
		/* fall through */
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_INSTALLURI:
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID:
	case SLIM_BONDIPOLICY_MATCHATTR_ATTR_APIFEATURE:
		TBONDIPolicyParser_HandleModifierSuffix(value, &inout_matchattrbase->fModifierType);

	default:
		break;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleMatchAttrElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr, slim_int in_type)
{
	slim_pix pix;
	TBONDIPolicy *item;
	slim_int result;
	slim_split_ss value;

	SLIM_ASSERT(TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_SUBJECT ||
			TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_CONDITION);

	item = TBONDIPolicyParser_TreeItemLock(self, self->fCurrentPix);
	if (item->uMatchBase.fMatchAttrRoot == slim_pix_nil) {
	  /* MatchAttrRoot will be deleted when deleting <subject> or <condition> element */
	  item->uMatchBase.fMatchAttrRoot = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicyBase), SLIM_BONDIPOLICY_TYPE_BASE);
	  if (item->uMatchBase.fMatchAttrRoot == slim_pix_nil) {
		  return SLIM_SAXHNDL_E_NOMEM;
	  }
	}
	TBONDIPolicyParser_TreeItemUnlock(self, self->fCurrentPix);


	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_MatchAttr), in_type);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLock(self, pix);

	item->uMatchAttr.fMatch = slim_nil;
	result = BONDIPolicyParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_BONDI_POLICYAT_match, SLIM_TKLEN_BONDI_POLICYAT_match, slim_true, &item->uMatchAttr.fMatch);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	result = BONDIPolicyParser_AttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_BONDI_POLICYAT_func, SLIM_TKLEN_BONDI_POLICYAT_func, slim_true, &value);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}
	result = TBONDIPolicyParser_HandleMatchAttrFuncValue(self, &value, &item->uMatchAttr.fFunc);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	item->uMatchAttrBase.fAttrCDATA = slim_nil;
	result = TBONDIPolicyParser_HandleMatchAttrBaseElement(self, in_attr, in_type, &item->uMatchAttrBase);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	item->uMatchAttr.fParent = self->fCurrentPix;
	TBONDIPolicyParser_TreeItemUnlock(self, pix);

	item = TBONDIPolicyParser_TreeItemLocate(self, self->fCurrentPix);
	TBONDIPolicyParser_TreeChainChildLast(self, item->uMatchBase.fMatchAttrRoot, pix);
	TBONDIPolicyParser_TreeItemUnlocate(self, self->fCurrentPix);

	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
err:
	TBONDIPolicyParser_TreeItemUnlock(self, pix);
	TBONDIPolicyParser_TreeTidyRemove(self, pix);
	return result;
}

static void
TBONDIPolicyParser_TreeChainMatchModel(TBONDIPolicyParser *self, slim_pix in_pix)
{
	switch (TBONDIPolicyParser_CurrentTreeType(self)) {
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
		TBONDIPolicyParser_TreeChainChildLast(self, self->fCurrentPix, in_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TBONDIPolicyParser_HandleMatchModelElement(TBONDIPolicyParser *self, TXMLAttributes *in_attr, slim_int in_type)
{
	slim_pix pix;
	TBONDIPolicy *item;
	slim_int result;

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_MatchModel), in_type);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLock(self, pix);
	result = TBONDIPolicyParser_HandleMatchAttrBaseElement(self, in_attr, in_type, &item->uMatchAttrBase);
	TBONDIPolicyParser_TreeItemUnlock(self, pix);
	if (result != SLIM_SAXHNDL_E_OK) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	TBONDIPolicyParser_TreeChainMatchModel(self, pix);

	self->fCurrentPix = pix;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TBONDIPolicyParser_HandleMatchAttrCharacters(TBONDIPolicyParser *self, slim_char *in_str, slim_int in_len)
{
	slim_pix pix;
	TBONDIPolicy *item;

	SLIM_ASSERT(in_len > 0);

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_PCDATA), SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	item = TBONDIPolicyParser_TreeItemLock(self, pix);
	item->uPCDATA.fPCDATA = String_NewSS(in_str, in_len);
	TBONDIPolicyParser_TreeItemUnlock(self, pix);
	if (item->uPCDATA.fPCDATA == slim_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	TBONDIPolicyParser_TreeChainMatchModel(self, pix);

	/* self->fCurrentPix is not updated. Because "CDATA" does not have end element */

	return SLIM_SAXHNDL_E_OK;
}

static void
TBONDIPolicyParser_SetPolicyBaseStartSS(TBONDIPolicyParser *self, slim_char *in_str, slim_int in_len)
{
	slim_int current_type;
	slim_pix current_pix;
	TBONDIPolicy *item;

	/* current's parent must be singed-policy */
	current_type = TBONDIPolicyParser_CurrentTreeType(self);
	SLIM_ASSERT(current_type == SLIM_BONDIPOLICY_TYPE_POLICYSET ||
				current_type == SLIM_BONDIPOLICY_TYPE_POLICY);
	current_pix = self->fCurrentPix;

	item = (TBONDIPolicy *)TBONDIPolicyParser_TreeItemLocate(self, current_pix);
	item->uPolicyBase.fPolicyBaseSS.s = in_str - 1; /* backward for "<" */
	TBONDIPolicyParser_TreeItemUnlocate(self, current_pix);
}

static void
TBONDIPolicyParser_SetPolicyBaseEndSS(TBONDIPolicyParser *self, slim_char* in_str, slim_int in_len)
{
	slim_int current_type;
	slim_pix current_pix;
	TBONDIPolicy *item;
	slim_char *c, quote_char;
	slim_bool quoted;

	/* current's parent must be singed-policy */
	current_type = TBONDIPolicyParser_CurrentTreeType(self);
	SLIM_ASSERT(current_type == SLIM_BONDIPOLICY_TYPE_POLICYSET ||
				current_type == SLIM_BONDIPOLICY_TYPE_POLICY);
	current_pix = self->fCurrentPix;

	item = (TBONDIPolicy *)TBONDIPolicyParser_TreeItemLocate(self, current_pix);
	SLIM_ASSERT(item->uPolicyBase.fPolicyBaseSS.s != slim_nil);
	quoted = slim_false;
	quote_char = SLIM_C('\0');
	for (c = in_str + in_len; quoted || *c != SLIM_C('>'); c++) { /* search end of </xxx> */
		/* search end of </Signature> */
		if (*c == SLIM_C('\'')) {
			if (!quoted) {
				quote_char = SLIM_C('\'');
				quoted = slim_true;
			} else if (quoted && quote_char == SLIM_C('\'')) {
				quoted = slim_false;
			}
		} else if (*c == SLIM_C('"')) {
			if (!quoted) {
				quote_char = SLIM_C('"');
				quoted = slim_true;
			} else if (quoted && quote_char == SLIM_C('"')) {
				quoted = slim_false;
			}
		}
		if (*c == SLIM_C('\0')) { /* for safety */
			break;
		}
	}
	item->uPolicyBase.fPolicyBaseSS.len = (c + 1) - item->uPolicyBase.fPolicyBaseSS.s;
	TBONDIPolicyParser_TreeItemUnlocate(self, current_pix);

	self->fSignedPolicies++;
}

slim_int
TBONDIPolicyParser_GetPolicyBaseSS(TBONDIPolicyParser *self, TString in_uri,
								   slim_split_ss *out_ss, slim_int *out_index)
{
	slim_pix pix;
	slim_int type, ret;
	TBONDIPolicy *item;
	slim_bool equaled;
	slim_char *c;
	slim_int len, index;

	pix = TBONDIPolicyParser_TreeRoot(self);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(self, pix);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	type = TBONDIPolicyParser_TreeType(self, pix);
	if (type != SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY) {
		return SLIM_E_NOTFOUND;
	}

	c = TString_Locate(in_uri);
	if (*c != SLIM_C('#')) {
		TString_Unlocate(in_uri);
		return SLIM_E_NOTFOUND;
	}
	c++;
	if (*c == SLIM_C('\0')) {
		TString_Unlocate(in_uri);
		return SLIM_E_NOTFOUND;
	}
	len = TString_Length(in_uri) - 1;
	pix = TBONDIPolicyParser_TreeFirstChild(self, pix);

	ret = SLIM_E_NOTFOUND;
	index = 0;
	while (pix != slim_pix_nil) {
		type = TBONDIPolicyParser_TreeType(self, pix);
		SLIM_ASSERT(type == SLIM_BONDIPOLICY_TYPE_POLICYSET ||
					type == SLIM_BONDIPOLICY_TYPE_POLICY);

		item = TBONDIPolicyParser_TreeItemLocate(self, pix);
		equaled = TString_EqualSS(item->uPolicyBase.fID, c, len);
		if (equaled) {
			out_ss->s = item->uPolicyBase.fPolicyBaseSS.s;
			out_ss->len = item->uPolicyBase.fPolicyBaseSS.len;
			*out_index = index;
			ret = SLIM_E_OK;
			TBONDIPolicyParser_TreeItemUnlocate(self, pix);
			break;
		}
		TBONDIPolicyParser_TreeItemUnlocate(self, pix);
		pix = TBONDIPolicyParser_TreeNext(self, pix);
		index++;
	}
	TString_Unlocate(in_uri);

	return ret;
}

static slim_int
BONDIPolicyXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int result;
	TBONDIPolicyParser *parser;
	TBONDIPolicyXMLElementInfo *info;

	parser = (TBONDIPolicyParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	/* skipping a element until finding out SkipElementID
	 * <signed-policy>
	 *   <Signature>     <-- When parser->fSkipElementTKID is Signature, children is ignored
	 *     <Resource>    <-- Ignored
	 *     </Resource>   <-- Ignored
	 *   </Signature>
	 * </signed-policy>
	 */
	if (parser->fSkipElementTKID != -1) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = BONDIPolicyXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	result = SLIM_SAXHNDL_E_OK;

	switch (TBONDIPolicyParser_CurrentTreeType(parser)) {
	case SLIM_BONDIPOLICY_TYPE_ROOT:
		if (TBONDIPolicyParser_HasFirstChild(parser, parser->fCurrentPix)) {
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_signed_policy:
			result = TBONDIPolicyParser_HandleSignedPolicyElement(parser, in_attr);
			break;
		case SLIM_TKID_BONDI_POLICYEL_policy_set:
			result = TBONDIPolicyParser_HandlePolicySetElement(parser, in_attr);
			break;
		case SLIM_TKID_BONDI_POLICYEL_policy:
			result = TBONDIPolicyParser_HandlePolicyElement(parser, in_attr);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_policy_set:
			result = TBONDIPolicyParser_HandlePolicySetElement(parser, in_attr);
			TBONDIPolicyParser_SetPolicyBaseStartSS(parser, in_local_name->s, in_local_name->len);
			break;
		case SLIM_TKID_BONDI_POLICYEL_policy:
			result = TBONDIPolicyParser_HandlePolicyElement(parser, in_attr);
			TBONDIPolicyParser_SetPolicyBaseStartSS(parser, in_local_name->s, in_local_name->len);
			break;
		case SLIM_TKID_BONDI_POLICYEL_Signature:
			parser->fSkipElementTKID = SLIM_TKID_BONDI_POLICYEL_Signature;
			parser->fSignatureSS.s = in_local_name->s - 1; /* backward for "<" */
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_policy_set:
			result = TBONDIPolicyParser_HandlePolicySetElement(parser, in_attr);
			break;
		case SLIM_TKID_BONDI_POLICYEL_policy:
			result = TBONDIPolicyParser_HandlePolicyElement(parser, in_attr);
			break;
		case SLIM_TKID_BONDI_POLICYEL_target:
			result = TBONDIPolicyParser_HandleTargetElement(parser, in_attr);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_POLICY:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_target:
			result = TBONDIPolicyParser_HandleTargetElement(parser, in_attr);
			break;
		case SLIM_TKID_BONDI_POLICYEL_rule:
			result = TBONDIPolicyParser_HandleRuleElement(parser, in_attr);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_TARGET:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_subject:
			result = TBONDIPolicyParser_HandleSubjectElement(parser, in_attr);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_RULE:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_condition:
			result = TBONDIPolicyParser_HandleConditionElement(parser, in_attr);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_CONDITION:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_condition:
			result = TBONDIPolicyParser_HandleConditionElement(parser, in_attr);
			break;
		case SLIM_TKID_BONDI_POLICYEL_subject_match:
			result = TBONDIPolicyParser_HandleMatchAttrElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
			break;
		case SLIM_TKID_BONDI_POLICYEL_resource_match:
			result = TBONDIPolicyParser_HandleMatchAttrElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE);
			break;
		case SLIM_TKID_BONDI_POLICYEL_environment_match:
			result = TBONDIPolicyParser_HandleMatchAttrElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_SUBJECT:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_subject_match:
			result = TBONDIPolicyParser_HandleMatchAttrElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
		result = SLIM_SAXHNDL_E_PARSE;
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
		switch (info->fBase.fID) {
		case SLIM_TKID_BONDI_POLICYEL_environment_attr:
			result = TBONDIPolicyParser_HandleMatchModelElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHMODEL_ENVIRONMENT);
			break;
		case SLIM_TKID_BONDI_POLICYEL_resource_attr:
			result = TBONDIPolicyParser_HandleMatchModelElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHMODEL_RESOURCE);
			break;
		case SLIM_TKID_BONDI_POLICYEL_subject_attr:
			result = TBONDIPolicyParser_HandleMatchModelElement(parser, in_attr, SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT);
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	default:
		result = SLIM_SAXHNDL_E_PARSE;
		break;
	}
	return result;
}

static slim_int
BONDIPolicyXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)
{
	slim_int result, parent_type, current_type;
	slim_pix parent_pix, current_pix;
	TBONDIPolicy *item;
	TBONDIPolicyParser *parser;
	TBONDIPolicyXMLElementInfo *info;
	slim_char *c, quote_char;
	slim_bool quoted;

	parser = (TBONDIPolicyParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	info = BONDIPolicyXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		if (parser->fSkipElementTKID != -1) {
			return SLIM_SAXHNDL_E_OK;
		}
		return SLIM_SAXHNDL_E_PARSE;
	}

	if (parser->fSkipElementTKID != -1) {
		if (parser->fSkipElementTKID != info->fBase.fID) {
			return SLIM_SAXHNDL_E_OK;
		}
		quoted = slim_false;
		quote_char = SLIM_C('\0');
		for (c = in_local_name->s + in_local_name->len; quoted || *c != SLIM_C('>'); c++) {
			/* search end of </Signature> */
			if (*c == SLIM_C('\'')) {
				if (!quoted) {
					quote_char = SLIM_C('\'');
					quoted = slim_true;
				} else if (quoted && quote_char == SLIM_C('\'')) {
					quoted = slim_false;
				}
			} else if (*c == SLIM_C('"')) {
				if (!quoted) {
					quote_char = SLIM_C('"');
					quoted = slim_true;
				} else if (quoted && quote_char == SLIM_C('"')) {
					quoted = slim_false;
				}
			}
			if (*c == SLIM_C('\0')) { /* for safety */
				return SLIM_SAXHNDL_E_PARSE;
			}
		}
		parser->fSignatureSS.len = (c + 1) - parser->fSignatureSS.s;
		parser->fSkipElementTKID = -1;
		return SLIM_SAXHNDL_E_OK;
	}

	current_type = TBONDIPolicyParser_CurrentTreeType(parser);
	current_pix = parser->fCurrentPix;

	/* MATCHMODEL_PCDATA does not have end element */
	if (current_type == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA) {
		current_pix = TBONDIPolicyParser_TreeParent(parser, current_pix);
		SLIM_ASSERT(current_pix != slim_pix_nil);
		current_type = TBONDIPolicyParser_TreeType(parser, current_pix);
	}

	switch (current_type) {
	case SLIM_BONDIPOLICY_TYPE_TARGET:
		item = TBONDIPolicyParser_TreeItemLocate(parser, current_pix);
		parent_pix = item->uTarget.fParent;
		TBONDIPolicyParser_TreeItemUnlocate(parser, current_pix);
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
		item = TBONDIPolicyParser_TreeItemLocate(parser, current_pix);
		parent_pix = item->uMatchAttr.fParent;
		TBONDIPolicyParser_TreeItemUnlocate(parser, current_pix);
		break;
	default:
		parent_pix = TBONDIPolicyParser_TreeParent(parser, current_pix);
		break;
	}
	SLIM_ASSERT(parent_pix != slim_pix_nil);
	parent_type = TBONDIPolicyParser_TreeType(parser, parent_pix);

	result = SLIM_SAXHNDL_E_OK;

	switch (current_type) {
	case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
			TBONDIPolicyParser_SetPolicyBaseEndSS(parser, in_local_name->s, in_local_name->len);
			break;
		case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		case SLIM_BONDIPOLICY_TYPE_ROOT:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_ROOT:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_POLICY:
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY:
			TBONDIPolicyParser_SetPolicyBaseEndSS(parser, in_local_name->s, in_local_name->len);
			break;
		case SLIM_BONDIPOLICY_TYPE_POLICYSET:
		case SLIM_BONDIPOLICY_TYPE_ROOT:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_TARGET:
		if (!TBONDIPolicyParser_HasChildNodes(parser, current_pix)) {
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_POLICY:
		case SLIM_BONDIPOLICY_TYPE_POLICYSET:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_RULE:
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_POLICY:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_SUBJECT:
		if (!TBONDIPolicyParser_HasChildNodes(parser, current_pix)) {
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_TARGET:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_CONDITION:
		if (!TBONDIPolicyParser_HasChildNodes(parser, current_pix)) {
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_RULE:
			break;
		case SLIM_BONDIPOLICY_TYPE_CONDITION:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
		if (parent_type == SLIM_BONDIPOLICY_TYPE_SUBJECT) {
			break;
		}
		/* fall through */
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_CONDITION:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_ENVIRONMENT:
	case SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA:
		switch (parent_type) {
		case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
		case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
		case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	default:
		result = SLIM_SAXHNDL_E_PARSE;
		break;
	}

	if (result == SLIM_SAXHNDL_E_OK) {
		parser->fCurrentPix = parent_pix;
	}

	return result;
}

static slim_int
BONDIPolicyXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	slim_int result;
	TBONDIPolicyParser *parser;

	parser = (TBONDIPolicyParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fSkipElementTKID != -1) {
		return SLIM_SAXHNDL_E_OK;
	}

	in_str += in_off;
	slim_ss_zapwhite(&in_str, &in_len);

	result = SLIM_SAXHNDL_E_OK;

	switch (TBONDIPolicyParser_CurrentTreeType(parser)) {
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE:
	case SLIM_BONDIPOLICY_TYPE_MATCHATTR_ENVIRONMENT:
		result = TBONDIPolicyParser_HandleMatchAttrCharacters(parser, in_str, in_len);
		break;
	default:
		/* ignore */
		break;
	}

	return result;
}

static slim_int
TBONDIPolicyParser_XMLReaderInitialize(TBONDIPolicyParser *self)
{
	slim_bool ok;
	SLIM_ASSERT(self != slim_nil);

	XMLTokenizer_Initialize(&self->fTokenizerClass);
	TextXMLReader_Initialize(&self->fReaderClass, &self->fTokenizerClass);
	XMLContentHandler_Initialize(&self->fContentHandlerClass);

	/* override methods */
	self->fContentHandlerClass.fStartElement = BONDIPolicyXMLContentHandler_StartElement;
	self->fContentHandlerClass.fEndElement = BONDIPolicyXMLContentHandler_EndElement;
	self->fContentHandlerClass.fCharacters = BONDIPolicyXMLContentHandler_Characters;

	ok = TTextXMLReader_Init(&self->fReader, &self->fReaderClass, (slim_opaque)self);
	if (!ok) {
		goto err;
	}

	TXMLContentHandler_Init(&self->fContentHandler, &self->fContentHandlerClass, (slim_opaque)self);
	TXMLReader_SetContentHandler(&self->fReader.fBase, &self->fContentHandler);

	return SLIM_E_OK;

err:
	XMLContentHandler_Finalize(&self->fContentHandlerClass);
	TextXMLReader_Finalize(&self->fReaderClass);
	XMLTokenizer_Finalize(&self->fTokenizerClass);
	return SLIM_E_GENERIC;
}

static void
TBONDIPolicyParser_XMLReaderFinalize(TBONDIPolicyParser *self)
{
	TXMLReader_Tidy(&self->fReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);

	XMLContentHandler_Finalize(&self->fContentHandlerClass);
	TextXMLReader_Finalize(&self->fReaderClass);
	XMLTokenizer_Finalize(&self->fTokenizerClass);
}

slim_int
TBONDIPolicyParser_TreeType(TBONDIPolicyParser *self, slim_pix in_pix)
{
	TBONDIPolicy *item;
	slim_int type;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLocate(self, in_pix);
	type = item->uBase.fType;
	TBONDIPolicyParser_TreeItemUnlocate(self, in_pix);
	return type;
}

slim_pix
TBONDIPolicyParser_TreeNewItem(TBONDIPolicyParser *self, slim_int in_size, slim_int in_type)
{
	TBONDIPolicy *item;
	slim_pix pix;

	SLIM_ASSERT(in_size > 0);

	self->fNodeCount++;
	SLIM_ASSERT(self->fNodeCount > 0);

	pix = TTree_NewItem(&self->fPolicyTree,in_size);
	if (pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	item = TBONDIPolicyParser_TreeItemLocate(self, pix);
	item->uBase.fType = in_type;
	item->uBase.fNodeId = self->fNodeCount;
	TBONDIPolicyParser_TreeItemUnlocate(self, pix);
	return pix;
}

/*
 * return value:
 *	SLIM_E_OK
 *	SLIM_E_NOMEM
 *	SLIM_E_GENERIC   : other erros
 */
slim_int
TBONDIPolicyParser_Initialize(TBONDIPolicyParser *self)
{
	slim_pix pix;
	slim_int result;
	slim_bool ok;
	TBONDIPolicy *item;

	SLIM_ASSERT(self != slim_nil);
	result = SLIM_E_GENERIC;

	slim_memset(self, 0, sizeof(TBONDIPolicyParser));

	result = TBONDIPolicyParser_XMLReaderInitialize(self);
	if (result != SLIM_E_OK) {
		goto err;
	}

	ok = TBONDIPolicyTree_Initialize(&self->fPolicyTree);
	if (!ok) {
		result = SLIM_E_GENERIC;
		goto err_tree;
	}

	self->fEmptyNSURI = FixedString_NewCS(SLIM_T(""));
	if (self->fEmptyNSURI == slim_nil) {
		result = SLIM_E_NOMEM;
		goto err_fixed;
	}

	result = TWidgetSignatureXMLInfo_Initialize(&self->fSignatureInfo);
	if (result != SLIM_E_OK) {
		goto err_signature;
	}

	pix = TBONDIPolicyParser_TreeNewItem(self, sizeof(TBONDIPolicy_PolicyBase), SLIM_BONDIPOLICY_TYPE_ROOT);
	if (pix == slim_pix_nil) {
		result = SLIM_E_NOMEM;
		goto err_parser;
	}
	item = TBONDIPolicyParser_TreeItemLocate(self, pix);
	item->uPolicyBase.fTarget = slim_pix_nil;
	item->uPolicyBase.fID = slim_nil;
	item->uPolicyBase.fCombine = SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES;
	TBONDIPolicyParser_TreeItemUnlocate(self, pix);
	TBONDIPolicyParser_TreeSetRoot(self, pix);
	self->fCurrentPix = pix;

	self->fNodeCount = 0;
	self->fSkipElementTKID = -1;

	self->fSignatureSS.s = slim_nil;
	self->fSignatureSS.len = 0;
	self->fSignedPolicies = 0;

	return SLIM_E_OK;

err_parser:
	TWidgetSignatureXMLInfo_Finalize(&self->fSignatureInfo);
err_signature:
	TFixedString_Delete(self->fEmptyNSURI);
err_fixed:
	TBONDIPolicyTree_Finalize(&self->fPolicyTree);
err_tree:
	TBONDIPolicyParser_XMLReaderFinalize(self);
err:
	return result;
}

void
TBONDIPolicyParser_Finalize(TBONDIPolicyParser *self)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(self->fEmptyNSURI != slim_nil);

	TWidgetSignatureXMLInfo_Finalize(&self->fSignatureInfo);
	TFixedString_Delete(self->fEmptyNSURI);
	TBONDIPolicyParser_TreeTidyRemove(self, TBONDIPolicyParser_TreeRoot(self));
	TBONDIPolicyTree_Finalize(&self->fPolicyTree);
	TBONDIPolicyParser_XMLReaderFinalize(self);
}

/* apply and parse policy xml
 *
 * return value:
 *	SLIM_E_OK
 *	SLIM_E_INVAL     : parse error
 *	SLIM_E_NOMEM
 *	SLIM_E_GENERIC   : other erros
 */
slim_int
TBONDIPolicyParser_ApplyPolicyXML(TBONDIPolicyParser *self, slim_char *in_buf, slim_int in_len)
{
	slim_int num, len, result, type;
	slim_char *buf;
	TXMLReaderInput input;
	TWidgetSignatureXMLParserClass signature_parser_class;
	TWidgetSignatureXMLParser signature_parser;
	slim_bool ok;

	SLIM_ASSERT(TBONDIPolicyParser_CurrentTreeType(self) == SLIM_BONDIPOLICY_TYPE_ROOT);
	if (TBONDIPolicyParser_CurrentTreeType(self) != SLIM_BONDIPOLICY_TYPE_ROOT) {
		/* for safety */
		return SLIM_E_GENERIC;
	}

	buf = in_buf;
	len = in_len;

	/* Check BOM */
	num = SLIM_ABS(slim_i18n_checkch_ucs_utf8(buf, len, &type));
	if (type == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM) {
		/* skip BOM */
		buf = buf + num;
		len = len - num;
	}

	TXMLReaderInput_Initialize(&input, buf, len, SLIM_CHARSET_UTF_8, slim_true);

	result = TXMLReader_Parse(&self->fReader.fBase, &input, -1);
	switch (result) {
	case SLIM_XMLREADER_E_OK:
	case SLIM_XMLREADER_E_EOF:
		result = SLIM_E_OK;
		break;
	case SLIM_XMLREADER_E_NOMEM:
		result = SLIM_E_NOMEM;
		break;
	case SLIM_XMLREADER_E_PARSE:
		result = SLIM_E_INVAL;
		break;
	default:
		result = SLIM_E_GENERIC;
		break;
	}

	TXMLReaderInput_Finalize(&input);

	if (result == SLIM_E_OK && 0 < self->fSignatureSS.len) {
		/* To parse 'signature in singed-policy'. */
		WidgetSignatureXMLParser_Initialize(&signature_parser_class);
		ok = TWidgetSignatureXMLParser_Initialize(&signature_parser, &signature_parser_class);
		if (!ok) {
			WidgetSignatureXMLParser_Finalize(&signature_parser_class);
			result = SLIM_E_NOMEM;
			goto end;
		}

		result = TWidgetSignatureXMLParser_Parse(&signature_parser, self->fSignatureSS.s,
						self->fSignatureSS.len, SLIM_CHARSET_UTF_8, &self->fSignatureInfo);

		TWidgetSignatureXMLParser_Finalize(&signature_parser);
		WidgetSignatureXMLParser_Finalize(&signature_parser_class);
	}

end:
	return result;
}

/*  UnitTest   */

#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST

void
TBONDIPolicyParser_TEST_parseerror()
{
	TBONDIPolicyParser parser;
	slim_pix pix;
	slim_char *xml = SLIM_T("policy-set id='hogehoge'></policy-set>");
	slim_int ret;

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix == slim_pix_nil);


	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_policy_set()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T("<policy-set id='hogehoge' combine='deny-overrides'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicySet.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicySet.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T("<policy-set id='hogehoge' combine='permit-overrides'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicySet.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES);
	SLIM_ASSERT(item->uPolicySet.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy-set id='hogehoge' combine='first-matching-target'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicySet.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTMATCHINGTARGET);
	SLIM_ASSERT(item->uPolicySet.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy-set id='hogehoge' combine='first-applicable'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix == slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy-set id='hogehoge'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicySet.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicySet.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy-set combine='deny-overrides'></policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicySet.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicySet.fBase.fID == slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_signed_policy_nest()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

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
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicySet.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicySet.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("foobar")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T(
		"	<signed-policy id='hogehoge' combine='deny-overrides'>"
		"		<Signature>"
		"			<foobar>"
		"			</foobar>"
		"		</Signature>"
		"	</signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret != SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix == slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T(
		"	<signed-policy id='hogehoge' combine='deny-overrides'>"
		"		<policy id='foobar' combine='deny-overrides'>"
		"		</policy>"
		"	</signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("foobar")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_signed_policy()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

	/* The specification of signed-policy is not defined clearly.
	 * The following codes are made from my guess */

	xml = SLIM_T("<signed-policy id='hogehoge' combine='deny-overrides'></signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T("<signed-policy id='hogehoge' combine='permit-overrides'></signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<signed-policy id='hogehoge' combine='first-matching-target'></signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTMATCHINGTARGET);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<signed-policy id='hogehoge' combine='first-applicable'></signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix == slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<signed-policy id='hogehoge'></signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<signed-policy combine='deny-overrides'></signed-policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID == slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_policy()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T("<policy id='hogehoge' combine='deny-overrides' description='foobar'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("hogehoge")));
	SLIM_ASSERT(item->uPolicy.fDescription != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fDescription, SLIM_T("foobar")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T("<policy id='hogehoge' combine='deny-overrides'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T("<policy id='hogehoge' combine='permit-overrides'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_PERMITOVERRIDES);
	SLIM_ASSERT(item->uPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T("<policy id='hogehoge' combine='first-applicable'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_FIRSTAPPLICABLE);
	SLIM_ASSERT(item->uPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy id='hogehoge' combine='first-matching-target'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix == slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy id='hogehoge'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);


	xml = SLIM_T("<policy combine='deny-overrides'></policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicy.fBase.fID == slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_target()
{
	TBONDIPolicyParser parser;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy-set id='foobar' combine='deny-overrides'>"
		"		<target>"
		"		</target>"
		"	</policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_rule()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target == slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_RULE);
	SLIM_ASSERT(item->uRule.fEffect == SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix == slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_subject()
{
	TBONDIPolicyParser parser;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy-set id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"			</subject>"
		"		</target>"
		"	</policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_condition()
{
	TBONDIPolicyParser parser;
	slim_pix pix;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_match_attr()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<subject-match attr='id' match='hoge' />"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target == slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_RULE);
	SLIM_ASSERT(item->uRule.fEffect == SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_CONDITION);
	SLIM_ASSERT(item->uCondition.fCombine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	SLIM_ASSERT(pix_matchattr_root != slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_subject_match()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy-set id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id' match='hoge' />"
		"			</subject>"
		"		</target>"
		"	</policy-set>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICYSET);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target != slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_target);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_TARGET);
	SLIM_ASSERT(item->uTarget.fParent == pix);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_target);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_target);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SUBJECT);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_resource_attr()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<resource-match attr='device-cap' func='regexp'>"
		"					hoge<subject-attr attr='id' />foo"
		"				</resource-match>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target == slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_RULE);
	SLIM_ASSERT(item->uRule.fEffect == SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_CONDITION);
	SLIM_ASSERT(item->uCondition.fCombine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	SLIM_ASSERT(pix_matchattr_root != slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_DEVICECAP);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_REGEXP);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(item->uPCDATA.fPCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("hoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeNext(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeNext(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(item->uPCDATA.fPCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("foo")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_resource_attr2()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<resource-match attr='api-feature' func='regexp'>"
		"					hoge<subject-attr attr='id' />foo"
		"				</resource-match>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target == slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_RULE);
	SLIM_ASSERT(item->uRule.fEffect == SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_CONDITION);
	SLIM_ASSERT(item->uCondition.fCombine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	SLIM_ASSERT(pix_matchattr_root != slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_REGEXP);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(item->uPCDATA.fPCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("hoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeNext(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeNext(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(item->uPCDATA.fPCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("foo")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_resource_attr3()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<rule>"
		"			<condition>"
		"				<resource-match attr='param:name' func='regexp'>"
		"					hoge<subject-attr attr='id' />foo"
		"				</resource-match>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicy.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target == slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_RULE);
	SLIM_ASSERT(item->uRule.fEffect == SLIM_BONDIPOLICY_RULE_EFFECT_PERMIT);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_CONDITION);
	SLIM_ASSERT(item->uCondition.fCombine == SLIM_BONDIPOLICY_CONDITION_COMBINE_AND);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	SLIM_ASSERT(pix_matchattr_root != slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_RESOURCE);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_PARAM);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uMatchAttrBase.fAttrCDATA, SLIM_T("name")));
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_REGEXP);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(item->uPCDATA.fPCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("hoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeNext(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeNext(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(item->uPCDATA.fPCDATA != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("foo")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);

}

void
TBONDIPolicyParser_TEST_resource_attr4()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id'>MATCH</subject-match>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target != slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_target);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_TARGET);
	SLIM_ASSERT(item->uTarget.fParent == pix);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_target);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_target);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SUBJECT);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_resource_attr5()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id'>MATCH</subject-match>"
		"				<subject-match attr='id'>MATCH2</subject-match>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target != slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_target);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_TARGET);
	SLIM_ASSERT(item->uTarget.fParent == pix);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_target);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_target);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SUBJECT);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeNext(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH2")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_zero_or_one()
{
	TBONDIPolicyParser parser;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id'>MATCH</subject-match>"
		"			</subject>"
		"		</target>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id'>MATCH</subject-match>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id'>MATCH</subject-match>"
		"			</subject>"
		"		</target>"
		"		<rule>"
		"			<condition>"
		"				<resource-match attr='param:name' func='regexp'>"
		"					hoge<subject-attr attr='id' />foo"
		"				</resource-match>"
		"			</condition>"
		"			<condition>"
		"				<resource-match attr='param:name' func='regexp'>"
		"					hoge<subject-attr attr='id' />foo"
		"				</resource-match>"
		"			</condition>"
		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_INVAL);
	TBONDIPolicyParser_Finalize(&parser);

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id'>MATCH</subject-match>"
		"			</subject>"
		"		</target>"
		"		<rule>"
		"			<condition>"
		"				<condition>"
		"					<resource-match attr='param:name' func='regexp'>"
		"						hoge<subject-attr attr='id' />foo"
		"					</resource-match>"
		"				</condition>"
		"				<resource-match attr='param:name' func='regexp'>"
		"					hoge<subject-attr attr='id' />foo"
		"				</resource-match>"
		"			</condition>"

		"		</rule>"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST_signature()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix;
	slim_int ret;
	slim_char xml[BONDI_SIGNATURE_PARSER_TEST_BUFLEN], *xml_head, *xml_signedinfo;
	slim_char *xml_tail_1, *xml_tail_2, *xml_tail_3;
	slim_int i;
	TWidgetSignatureReferenceXMLInfo reference;

	/* The specification of signed-policy is not defined clearly.
	 * The following codes are made from my guess */

	xml_head = SLIM_T(
		"<signed-policy id='hogehoge' combine='deny-overrides'>"
		"<Signature xmlns='http://www.w3.org/2000/09/xmldsig#'>\n	");

	xml_signedinfo = SLIM_T(
		"<SignedInfo>\n"
		"		<CanonicalizationMethod\n"
		"			Algorithm='http://www.w3.org/TR/2001/REC-xml-c14n-20010315'/>\n"
		"		<SignatureMethod\n"
		"			Algorithm='http://www.w3.org/2000/09/xmldsig#rsa-sha1' />\n"
		"		<Reference URI='config.xml'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>j6...8nk=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='index.html'>\n"
		"     		<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"     		<DigestValue>lm...34=</DigestValue>\n"
		"		</Reference>\n"
		"		<Reference URI='icon.png'>\n"
		"			<DigestMethod Algorithm='http://www.w3.org/2000/09/xmldsig#sha1'/>\n"
		"			<DigestValue>pq...56=</DigestValue>\n"
		"		</Reference>\n"
		"	</SignedInfo>");

	xml_tail_1 = SLIM_T(
		"\n	<SignatureValue>MC0E~LE=</SignatureValue>\n"
		"	<KeyInfo>\n"
		"		<X509Data>\n"
		"			<X509Certificate>MI...lVN</X509Certificate>\n"
		"		</X509Data>\n"
		"	</KeyInfo>\n"
		"</Signature>");
	xml_tail_2 = SLIM_T(
		"<policy><rule /></policy>");
	xml_tail_3 = SLIM_T(
		"</signed-policy>");

	slim_strcpy(xml, xml_head);
	slim_strcat(xml, xml_signedinfo);
	slim_strcat(xml, xml_tail_1);
	slim_strcat(xml, xml_tail_2);
	slim_strcat(xml, xml_tail_3);

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	SLIM_ASSERT(0 < parser.fSignatureSS.len);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);
	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SIGNEDPOLICY);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uSignedPolicy.fBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uSignedPolicy.fBase.fID, SLIM_T("hogehoge")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fPolicyBaseSS.len == slim_strlen(xml_tail_2));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	SLIM_ASSERT(parser.fSignatureInfo.fCanonicalizationMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_CANONICALIZATION_C14N);
	SLIM_ASSERT(parser.fSignatureInfo.fSignatureMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1);
	SLIM_ASSERT(parser.fSignatureInfo.fReferences == 3);
	for (i = 0; i < parser.fSignatureInfo.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&parser.fSignatureInfo, i, &reference);
		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("config.xml")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("index.html")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(reference.fURI, SLIM_T("icon.png")));
			SLIM_ASSERT(reference.fDigestMethod == SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_DIGEST_SHA1);
			SLIM_ASSERT(reference.fDigestValue != slim_nil);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	SLIM_ASSERT(slim_ss_streq_cs(parser.fSignatureInfo.fSignedInfo, parser.fSignatureInfo.fSignedInfoLen, xml_signedinfo));
	SLIM_ASSERT(parser.fSignatureInfo.fSignatureValue != slim_nil);
	SLIM_ASSERT(parser.fSignatureInfo.fCertList != slim_nil);

	TBONDIPolicyParser_Finalize(&parser);
}

/********************/
/* Test Of Modifier */
/********************/
void
TBONDIPolicyParser_TEST_modifier_func()
{
	TBONDIPolicyParser parser;
	TBONDIPolicy *item;
	slim_pix pix, pix_target, pix_matchattr, pix_matchattr_root;
	slim_int ret;
	slim_char *xml;

	xml = SLIM_T(
		"	<policy id='foobar' combine='deny-overrides'>"
		"		<target>"
		"			<subject>"
		"				<subject-match attr='id.scheme'>MATCH</subject-match>"
		"				<subject-match attr='id.authority'>MATCH2</subject-match>"
		"				<subject-match attr='id.scheme-authority'>MATCH3</subject-match>"
		"				<subject-match attr='install-uri.host'>MATCH4</subject-match>"
		"				<subject-match attr='id.path'>MATCH5</subject-match>"
		"			</subject>"
		"		</target>"
		"		<rule />"
		"	</policy>");

	TBONDIPolicyParser_Initialize(&parser);
	ret = TBONDIPolicyParser_ApplyPolicyXML(&parser, xml, slim_strlen(xml));
	SLIM_ASSERT(ret == SLIM_E_OK);
	pix = TBONDIPolicyParser_TreeRoot(&parser);
	SLIM_ASSERT(pix != slim_pix_nil);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_POLICY);
	SLIM_ASSERT(item->uPolicyBase.fCombine == SLIM_BONDIPOLICY_POLICY_COMBINE_DENYOVERRIDES);
	SLIM_ASSERT(item->uPolicyBase.fID != slim_nil);
	SLIM_ASSERT(TString_EqualCS(item->uPolicySet.fBase.fID, SLIM_T("foobar")));
	pix_target = item->uPolicyBase.fTarget;
	SLIM_ASSERT(pix_target != slim_pix_nil);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_target);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_TARGET);
	SLIM_ASSERT(item->uTarget.fParent == pix);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_target);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_target);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_SUBJECT);
	pix_matchattr_root = item->uMatchBase.fMatchAttrRoot;
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr_root);
	SLIM_ASSERT(pix_matchattr != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	/******************/
	/* Test Of SCHEME */
	/******************/
	SLIM_ASSERT(item->uMatchAttrBase.fModifierType == SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEME);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeNext(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	/*********************/
	/* Test Of AUTHORITY */
	/*********************/
	SLIM_ASSERT(item->uMatchAttrBase.fModifierType == SLIM_BONDIPOLICY_MODIFIERTYPE_AUTHORITY);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH2")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeNext(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	/***************************/
	/* Test Of SCHEMEAUTHORITY */
	/***************************/
	SLIM_ASSERT(item->uMatchAttrBase.fModifierType == SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEMEAUTHORITY);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH3")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeNext(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_INSTALLURI);
	/****************/
	/* Test Of HOST */
	/****************/
	SLIM_ASSERT(item->uMatchAttrBase.fModifierType == SLIM_BONDIPOLICY_MODIFIERTYPE_HOST);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH4")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	pix_matchattr = TBONDIPolicyParser_TreeNext(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix_matchattr);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHATTR_SUBJECT);
	SLIM_ASSERT(item->uMatchAttrBase.fAttr == SLIM_BONDIPOLICY_MATCHATTR_ATTR_ID);
	/****************/
	/* Test Of PATH */
	/****************/
	SLIM_ASSERT(item->uMatchAttrBase.fModifierType == SLIM_BONDIPOLICY_MODIFIERTYPE_PATH);
	SLIM_ASSERT(item->uMatchAttrBase.fAttrCDATA == slim_nil);
	SLIM_ASSERT(item->uMatchAttr.fFunc == SLIM_BONDIPOLICY_MATCHATTR_FUNC_GLOB);
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix_matchattr);

	pix = TBONDIPolicyParser_TreeFirstChild(&parser, pix_matchattr);
	SLIM_ASSERT(pix != slim_pix_nil);
	item = TBONDIPolicyParser_TreeItemLock(&parser, pix);
	SLIM_ASSERT(item->uBase.fType == SLIM_BONDIPOLICY_TYPE_MATCHMODEL_PCDATA);
	SLIM_ASSERT(TString_EqualCS(item->uPCDATA.fPCDATA, SLIM_T("MATCH5")));
	TBONDIPolicyParser_TreeItemUnlock(&parser, pix);

	TBONDIPolicyParser_Finalize(&parser);
}

void
TBONDIPolicyParser_TEST()
{
	TBONDIPolicyParser_TEST_signature();

	TBONDIPolicyParser_TEST_parseerror();
	TBONDIPolicyParser_TEST_signed_policy();
	TBONDIPolicyParser_TEST_policy_set();
	TBONDIPolicyParser_TEST_policy();

	TBONDIPolicyParser_TEST_signed_policy_nest();

	TBONDIPolicyParser_TEST_target();
	TBONDIPolicyParser_TEST_rule();
	TBONDIPolicyParser_TEST_subject();
	TBONDIPolicyParser_TEST_condition();
	TBONDIPolicyParser_TEST_match_attr();
	TBONDIPolicyParser_TEST_subject_match();
	TBONDIPolicyParser_TEST_resource_attr();
	TBONDIPolicyParser_TEST_resource_attr2();
	TBONDIPolicyParser_TEST_resource_attr3();
	TBONDIPolicyParser_TEST_resource_attr4();
	TBONDIPolicyParser_TEST_resource_attr5();

	TBONDIPolicyParser_TEST_zero_or_one();

	TBONDIPolicyParser_TEST_modifier_func();
}

void
TBONDIPolicyParser_TEST_linktest()
{
	TBONDIPolicyParser parser;
	TBONDIPolicyTree tree;
	slim_pix pix;

	/* This function is never called */

	SLIM_ASSERT(slim_false);

	/* TBONDIPolicyParser */
	TBONDIPolicyParser_Initialize(&parser);
	TBONDIPolicyParser_ApplyPolicyXML(&parser, slim_nil, 0);
	TBONDIPolicyParser_Finalize(&parser);

	TBONDIPolicyParser_TreeItemLock(&parser, TBONDIPolicyParser_TreeRoot(&parser));
	TBONDIPolicyParser_TreeItemUnlock(&parser, TBONDIPolicyParser_TreeRoot(&parser));
	TBONDIPolicyParser_TreeItemLocate(&parser, TBONDIPolicyParser_TreeRoot(&parser));
	TBONDIPolicyParser_TreeItemUnlocate(&parser, TBONDIPolicyParser_TreeRoot(&parser));
	pix = TBONDIPolicyParser_TreeNewItem(&parser, sizeof(TBONDIPolicy_Policy), SLIM_BONDIPOLICY_TYPE_BASE);
	TBONDIPolicyParser_TreeSetRoot(&parser, pix);
	pix = TBONDIPolicyParser_TreeNewItem(&parser, sizeof(TBONDIPolicy_Policy), SLIM_BONDIPOLICY_TYPE_BASE);
	TBONDIPolicyParser_TreeChainChildLast(&parser, TBONDIPolicyParser_TreeRoot(&parser), pix);
	TBONDIPolicyParser_TreeParent(&parser, pix);
	TBONDIPolicyParser_TreeFirstChild(&parser, TBONDIPolicyParser_TreeRoot(&parser));
	TBONDIPolicyParser_TreeNext(&parser, pix);
	TBONDIPolicyParser_TreeTidyRemove(&parser, TBONDIPolicyParser_TreeRoot(&parser));

	/* TBONDIPolicyTree */
	TBONDIPolicyTree_Initialize(&tree);
	TBONDIPolicyTree_Finalize(&tree);
}

#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST */

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
