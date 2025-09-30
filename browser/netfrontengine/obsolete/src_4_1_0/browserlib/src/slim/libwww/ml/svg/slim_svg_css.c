/*
	slim_svg_css.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/www/ml/svg/svgcss.h>
#include <slim/private/www/ml/svg/svgdoc.h>
#include <slim/private/www/ml/svg/svgread.h>

#ifdef SLIM_CONFIG_USE_SVG
#ifdef SLIM_CONFIG_SVG_USE_CSS

/*
 * TSVGCSSRulePrecSel
 */
void
TSVGCSSRulePrecSel_Tidy(TSVGCSSRulePrecSel *self)
{
	self->fElementToken = slim_nil;
	self->fModifierType = SLIM_SVG_CSS_PRECSEL_MOD_NONE;
	self->fCombinator = SLIM_SVG_CSS_COMBINATOR_NONE;
}

slim_int
TSVGCSSRulePrecSel_GetHash(TSVGCSSRulePrecSel *self)
{
	if (self->fElementToken)
		return self->fElementToken->fID;
	else
		return 1; /* asterisc */
}

slim_bool
TSVGCSSRulePrecSel_Equals(TSVGCSSRulePrecSel *self, TSVGCSSRulePrecSel *in_other)
{
	return (0 == slim_memcmp(self, in_other, sizeof(TSVGCSSRulePrecSel)));
}

slim_bool
TSVGCSSRulePrecSel_IsSameElement(TSVGCSSRulePrecSel *self, TSVGCSSRulePrecSel *in_other)
{
	return (self->fElementToken == in_other->fElementToken);
}

void
TSVGCSSRulePrecSel_SetElementToken(TSVGCSSRulePrecSel *self, TToken *in_token)
{
	self->fElementToken = in_token;
}

void
TSVGCSSRulePrecSel_SetID(TSVGCSSRulePrecSel *self, slim_int in_off, slim_int in_len)
{
	self->uVal.fID.fIDStr.off = in_off;
	self->uVal.fID.fIDStr.len = in_len;
	self->fModifierType = SLIM_SVG_CSS_PRECSEL_MOD_ID;
}

void
TSVGCSSRulePrecSel_GetID(TSVGCSSRulePrecSel *self, slim_int *out_off, slim_int *out_len)
{
	SLIM_ASSERT(self->fModifierType == SLIM_SVG_CSS_PRECSEL_MOD_ID);
	*out_off = self->uVal.fID.fIDStr.off;
	*out_len = self->uVal.fID.fIDStr.len;
}

void
TSVGCSSRulePrecSel_SetClass(TSVGCSSRulePrecSel *self, slim_int in_off, slim_int in_len)
{
	self->uVal.fClass.fClassStr.off = in_off;
	self->uVal.fClass.fClassStr.len = in_len;
	self->fModifierType = SLIM_SVG_CSS_PRECSEL_MOD_CLASS;
}

void
TSVGCSSRulePrecSel_GetClass(TSVGCSSRulePrecSel *self, slim_int *out_off, slim_int *out_len)
{
	SLIM_ASSERT(self->fModifierType == SLIM_SVG_CSS_PRECSEL_MOD_CLASS);
	*out_off = self->uVal.fClass.fClassStr.off;
	*out_len = self->uVal.fClass.fClassStr.len;
}

/*
 * TSVGCSSDict
 */
slim_bool
TSVGCSSStringPool_Initialize(TSVGCSSStringPool *self)
{
	self->fString = slim_nil;
	self->fLength = 0;
	return slim_true;
}

void
TSVGCSSStringPool_Finalize(TSVGCSSStringPool *self)
{
	if (self->fString) {
		slim_vhandle_free(self->fString);
	}
	self->fString = slim_nil;
	self->fLength = 0;
}

slim_bool
TSVGCSSStringPool_AppendTokenSS(TSVGCSSStringPool *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int *out_off, slim_int *out_len)
{
	slim_bool ok;
	slim_char *buf;

	/* TODO: care in_charset */

	if (!self->fString) {
		self->fString = slim_vhandle_alloc(SLIM_CONFIG_SVG_CSS_STRING_POOL_LEN);
		if (!self->fString) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
		self->fLength = 0;
	} else if (slim_vhandle_size(self->fString) < (self->fLength + in_len)) {
		ok = slim_vhandle_realloc(self->fString, self->fLength + SLIM_MAX(SLIM_CONFIG_SVG_CSS_STRING_POOL_LEN, in_len));
		if (!ok) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}

	*out_off = self->fLength;
	*out_len = in_len;

	buf = slim_vhandle_locate(self->fString);
	buf += self->fLength;
	slim_memcpy(buf, in_s, in_len);
	slim_vhandle_unlocate(self->fString);
	self->fLength += in_len;

	return slim_true;
}

static slim_opaque
TSVGCSSSelHash_GetHashKey(void *in_located_item)
{
	TSVGCSSSelHashEntry *entry = (TSVGCSSSelHashEntry*)in_located_item;
	return (slim_opaque)entry->fFirstSelPix;
}

static slim_int
TSVGCSSSelHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TVarBag *bag = (TVarBag*)in_key_coll;
	slim_pix sel_pix;
	TSVGCSSRuleSel *sel;
	slim_int hash;

	sel_pix = (slim_pix)in_item_key;
	sel = TVarBag_LocateItem(bag, sel_pix);
	hash = TSVGCSSRulePrecSel_GetHash(&(sel->fPrecSel));
	TVarBag_UnlocateItem(bag, sel_pix);
	return hash;
}

static slim_int
TSVGCSSSelHash_ExtHash(slim_opaque in_ext_key)
{
	return TSVGCSSRulePrecSel_GetHash((TSVGCSSRulePrecSel*)in_ext_key);
}

static slim_bool
TSVGCSSSelHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TVarBag *bag = (TVarBag*)in_key_coll;
	slim_pix sel_pix;
	TSVGCSSRuleSel *sel;
	slim_bool ok;

	sel_pix = (slim_pix)in_item_key;
	sel = TVarBag_LocateItem(bag, sel_pix);
	ok = TSVGCSSRulePrecSel_IsSameElement(&(sel->fPrecSel), (TSVGCSSRulePrecSel*)in_ext_key);
	TVarBag_UnlocateItem(bag, sel_pix);

	return ok;
}

static void *
TSVGCSSSelHash_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TVarBag_LockItem((TVarBag*)in_item_coll, (slim_pix)in_item);
}

static void
TSVGCSSSelHash_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TVarBag_UnlockItem((TVarBag*)in_item_coll, (slim_pix)in_item);
}

slim_bool
TSVGCSSDict_Initialize(TSVGCSSDict *self)
{
	slim_bool ok;

	ok = TVarBag_Initialize(&(self->fVarBag));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TSVGStyleTupleStore_Initialize(&(self->fTupleStore));
	if (!ok) {
		SLIM_SVG_TRACE();
		TVarBag_Finalize(&(self->fVarBag));
		return slim_false;
	}

	ok = TSVGCSSStringPool_Initialize(&(self->fStringPool));
	if (!ok) {
		SLIM_SVG_TRACE();
		TSVGStyleTupleStore_Finalize(&(self->fTupleStore));
		TVarBag_Finalize(&(self->fVarBag));
		return slim_false;
	}

	THash_Initialize(&(self->fSelHash), SLIM_CONFIG_SVG_CSS_HASHSIZE_SEL,
					 SLIM_OFFSETOF(TSVGCSSSelHashEntry, fHashNext),
					 (slim_opaque)&(self->fVarBag), (slim_opaque)&(self->fVarBag),
					 TSVGCSSSelHash_GetHashKey, TSVGCSSSelHash_ItemHash,
					 TSVGCSSSelHash_ExtHash, TSVGCSSSelHash_HashEqual,
					 TSVGCSSSelHash_HashLock, TSVGCSSSelHash_HashUnlock, &(self->fRuleSels[0]));

	self->fNumRuleSels = 0;

	return slim_true;
}

void
TSVGCSSDict_Finalize(TSVGCSSDict *self)
{
	TSVGCSSStringPool_Finalize(&(self->fStringPool));
	THash_Finalize(&(self->fSelHash));
	TSVGStyleTupleStore_Finalize(&(self->fTupleStore));
	TVarBag_Finalize(&(self->fVarBag));
}

slim_pix
TSVGCSSDict_NewSelHashEntry(TSVGCSSDict *self, slim_pix in_sel_pix)
{
	slim_pix pix;
	TSVGCSSSelHashEntry *entry;

	pix = TSVGCSSDict_NewItem(self, sizeof(TSVGCSSSelHashEntry));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	entry = TSVGCSSDict_LocateItem(self, pix);
	entry->fFirstSelPix = in_sel_pix;
	entry->fLastSelPix = in_sel_pix;
	TSVGCSSDict_UnlocateItem(self, pix);

	return pix;
}

slim_pix
TSVGCSSDict_LookUpRule(TSVGCSSDict *self, TSVGCSSRulePrecSel *in_prec_sel)
{
	slim_pix entry_pix;
	slim_pix sel_pix;
	slim_int hash;
	TSVGCSSSelHashEntry *entry;

	entry_pix = TSVGCSSSelHash_Find(&(self->fSelHash), in_prec_sel, &hash);
	if (!entry_pix) {
		return slim_pix_nil;
	}
	entry = TSVGCSSDict_LocateItem(self, entry_pix);
	sel_pix = entry->fFirstSelPix;
	TSVGCSSDict_UnlocateItem(self, entry_pix);

	return sel_pix;
}

void
TSVGCSSDict_ChainRuleSel(TSVGCSSDict *self, TSVGCSSSelHashEntry *in_entry, slim_pix in_sel_pix)
{
	TSVGCSSRuleSel *sel;

	SLIM_ASSERT(in_entry->fFirstSelPix);
	SLIM_ASSERT(in_entry->fLastSelPix);

	sel = TSVGCSSDict_LocateItem(self, in_entry->fLastSelPix);
	sel->fNextSelPix = in_sel_pix;
	TSVGCSSDict_UnlocateItem(self, in_entry->fLastSelPix);
	in_entry->fLastSelPix = in_sel_pix;
}

slim_pix
TSVGCSSDict_NextRuleSel(TSVGCSSDict *self, slim_pix in_sel_pix)
{
	TSVGCSSRuleSel *sel;
	slim_pix next_pix;

	sel = TSVGCSSDict_LocateItem(self, in_sel_pix);
	next_pix = sel->fNextSelPix;
	TSVGCSSDict_UnlocateItem(self, in_sel_pix);

	return next_pix;
}

slim_int
TSVGCSSDict_GetRuleSelListLength(TSVGCSSDict *self, slim_pix in_head_sel_pix)
{
	slim_pix sel_pix;
	slim_int count;

	sel_pix = in_head_sel_pix;
	count = 0;
	while (sel_pix) {
		count++;
		sel_pix = TSVGCSSDict_NextRuleSel(self, sel_pix);
	}
	return count;
}

slim_int
TSVGCSSDict_RuleSelSerialNo(TSVGCSSDict *self, slim_pix in_sel_pix)
{
	TSVGCSSRuleSel *sel;
	slim_int no;

	sel = TSVGCSSDict_LocateItem(self, in_sel_pix);
	no = sel->fSerialNo;
	TSVGCSSDict_UnlocateItem(self, in_sel_pix);

	return no;
}

slim_bool
TSVGCSSDict_AppendTokenSS(TSVGCSSDict *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int *out_off, slim_int *out_len)
{
	return TSVGCSSStringPool_AppendTokenSS(&(self->fStringPool), in_s, in_len, in_charset, out_off, out_len);
}

slim_pix
TSVGCSSDict_RegisterRuleSel(TSVGCSSDict *self, TSVGCSSRulePrecSel *in_prec_sel)
{
	slim_pix entry_pix;
	TSVGCSSSelHashEntry *entry;
	slim_pix sel_pix;
	slim_int hash;

	entry_pix = TSVGCSSSelHash_Find(&(self->fSelHash), in_prec_sel, &hash);
	if (!entry_pix) {
		sel_pix = TSVGCSSDict_NewRuleSel(self, in_prec_sel);
		if (!sel_pix) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}
		entry_pix = TSVGCSSDict_NewSelHashEntry(self, sel_pix);
		if (!entry_pix) {
			SLIM_SVG_TRACE();
			TSVGCSSDict_RemoveItem(self, sel_pix);
			return slim_pix_nil;
		}
		entry = TSVGCSSDict_LocateItem(self, entry_pix);
		TSVGCSSSelHash_Insert(&(self->fSelHash), entry_pix, entry, hash);
		TSVGCSSDict_UnlocateItem(self, entry_pix);
	} else {
		sel_pix = TSVGCSSDict_NewRuleSel(self, in_prec_sel);
		if (!sel_pix) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}
		entry = TSVGCSSDict_LocateItem(self, entry_pix);
		TSVGCSSDict_ChainRuleSel(self, entry, sel_pix);
		TSVGCSSDict_UnlocateItem(self, entry_pix);
	}

	return sel_pix;
}

slim_pix
TSVGCSSDict_NewRuleSel(TSVGCSSDict *self, TSVGCSSRulePrecSel *in_prec_sel)
{
	slim_pix sel_pix;
	TSVGCSSRuleSel *sel;

	sel_pix = TSVGCSSDict_NewItem(self, sizeof(TSVGCSSRuleSel));
	if (!sel_pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	sel = TSVGCSSDict_LocateItem(self, sel_pix);
	sel->fPrecSel = *in_prec_sel;
	sel->fFirstDeclPix = slim_pix_nil;
	sel->fLastDeclPix = slim_pix_nil;
	sel->fNextSelPix = slim_pix_nil;
	sel->fSerialNo = self->fNumRuleSels;
	TSVGCSSDict_UnlocateItem(self, sel_pix);

	self->fNumRuleSels++;

	return sel_pix;
}

slim_pix
TSVGCSSDict_NewRuleDecl(TSVGCSSDict *self, slim_int in_flag, TSVGStyleTuple *in_tuple)
{
	slim_pix decl_pix;
	slim_pix tuple_pix;
	TSVGCSSRuleDecl *decl;

	decl_pix = TSVGCSSDict_NewItem(self, sizeof(TSVGCSSRuleDecl));
	if (!decl_pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	tuple_pix = TSVGStyleTupleStore_RegisterTuple(&(self->fTupleStore), in_tuple);
	if (!tuple_pix) {
		SLIM_SVG_TRACE();
		TSVGCSSDict_RemoveItem(self, decl_pix);
		return slim_pix_nil;
	}

	decl = TSVGCSSDict_LocateItem(self, decl_pix);
	decl->fFlag = in_flag;
	decl->fTuplePix = tuple_pix;
	TSVGCSSDict_UnlocateItem(self, decl_pix);

	return decl_pix;
}

void
TSVGCSSDict_AppendRuleDecl(TSVGCSSDict *self, slim_pix in_sel_pix, slim_pix in_decl_pix)
{
	TSVGCSSRuleSel *sel;
	TSVGCSSRuleDecl *decl;

	sel = TSVGCSSDict_LocateItem(self, in_sel_pix);
	if (!sel->fFirstDeclPix) {
		SLIM_ASSERT(!sel->fLastDeclPix);
		sel->fFirstDeclPix = in_decl_pix;
		sel->fLastDeclPix = in_decl_pix;
	} else {
		decl = TSVGCSSDict_LocateItem(self, sel->fLastDeclPix);
		decl->fNextDeclPix = in_decl_pix;
		TSVGCSSDict_UnlocateItem(self, sel->fLastDeclPix);
		sel->fLastDeclPix = in_decl_pix;
	}
	TSVGCSSDict_UnlocateItem(self, in_sel_pix);
}

slim_pix
TSVGCSSDict_RuleSelFirstDeclPix(TSVGCSSDict *self, slim_pix in_sel_pix)
{
	TSVGCSSRuleSel *sel;
	slim_pix decl_pix;

	sel = TSVGCSSDict_LocateItem(self, in_sel_pix);
	decl_pix = sel->fFirstDeclPix;
	TSVGCSSDict_UnlocateItem(self, in_sel_pix);

	return decl_pix;
}

slim_pix
TSVGCSSDict_NextRuleDecl(TSVGCSSDict *self, slim_pix in_decl_pix)
{
	TSVGCSSRuleDecl *decl;
	slim_pix next_pix;

	decl = TSVGCSSDict_LocateItem(self, in_decl_pix);
	next_pix = decl->fNextDeclPix;
	TSVGCSSDict_UnlocateItem(self, in_decl_pix);

	return next_pix;
}

slim_int
TSVGCSSDict_GetRuleDeclListLength(TSVGCSSDict *self, slim_pix in_head_decl_pix)
{
	slim_pix decl_pix;
	slim_int count;

	decl_pix = in_head_decl_pix;
	count = 0;
	while (decl_pix) {
		count++;
		decl_pix = TSVGCSSDict_NextRuleDecl(self, decl_pix);
	}
	return count;
}

void
TSVGCSSLookUpInfo_Tidy(TSVGCSSLookUpInfo *in_info)
{
	in_info->fElementToken = slim_nil;
	in_info->fIDString = slim_nil;
	in_info->fIDLength = 0;
	in_info->fClassString = slim_nil;
	in_info->fClassLength = 0;
}

void
TSVGCSSDict_StartLookUp(TSVGCSSDict *self, TSVGDocument *in_doc, slim_pix in_box_pix, TSVGCSSLookUpInfo *in_info)
{
	slim_bool ok;
	TSVGBox *box;
	slim_char *s;
	slim_int off, len;

	TSVGCSSLookUpInfo_Tidy(in_info);

	box = TSVGDocument_LocateBox(in_doc, in_box_pix);
	in_info->fElementToken = TSVGBox_ElementTK(box);

	s = TSVGDocument_LockContentString(in_doc, 0); /* unlocked at TSVGCSSDict_EndLookUp() */

	ok = TSVGDocument_FindAttributeByTKID(in_doc, box, SLIM_TKID_SVGAT_id, &off, &len);
	if (ok) {
		in_info->fIDString = s + off;
		in_info->fIDLength = len;
	} else {
		in_info->fIDString = slim_nil;
		in_info->fIDLength = 0;
	}

	ok = TSVGDocument_FindAttributeByTKID(in_doc, box, SLIM_TKID_SVGAT_class, &off, &len);
	if (ok) {
		in_info->fClassString = s + off;
		in_info->fClassLength = len;
	} else {
		in_info->fClassString = slim_nil;
		in_info->fClassLength = 0;
	}

	TSVGDocument_UnlocateBox(in_doc, in_box_pix);
}

void
TSVGCSSDict_EndLookUp(TSVGCSSDict *self, TSVGDocument *in_doc, slim_pix in_box_pix, TSVGCSSLookUpInfo *in_info)
{
	TSVGDocument_UnlockContentString(in_doc); /* locked at TSVGCSSDict_StartLookUp() */
}

static slim_bool
TSVGCSSDict_Matches(TSVGCSSDict *self, slim_pix in_sel_pix, TSVGCSSLookUpInfo *in_info)
{
	slim_bool matched;
	TSVGCSSRuleSel *sel;
	slim_int off, len;
	slim_char *s;

	sel = TSVGCSSDict_LocateItem(self, in_sel_pix);
	switch (TSVGCSSRulePrecSel_ModifierType(&(sel->fPrecSel))) {
	case SLIM_SVG_CSS_PRECSEL_MOD_NONE:
		/* no need to compare the element token here */
		matched = slim_true;
		break;
	case SLIM_SVG_CSS_PRECSEL_MOD_ID:
		TSVGCSSRulePrecSel_GetID(&(sel->fPrecSel), &off, &len);
		s = TSVGCSSDict_LocateStringPool(self, off);
		matched = slim_ss_streq_ss(s, len, in_info->fIDString, in_info->fIDLength);
		TSVGCSSDict_UnlocateStringPool(self);
		break;
	case SLIM_SVG_CSS_PRECSEL_MOD_CLASS:
		TSVGCSSRulePrecSel_GetClass(&(sel->fPrecSel), &off, &len);
		s = TSVGCSSDict_LocateStringPool(self, off);
		matched = slim_ss_streq_ss(s, len, in_info->fClassString, in_info->fClassLength);
		TSVGCSSDict_UnlocateStringPool(self);
		break;
	default:
		SLIM_ASSERT(slim_false);
		matched = slim_false;
		break;
	}

	TSVGCSSDict_UnlocateItem(self, in_sel_pix);

	return matched;
}

void
TSVGCSSDict_GetDeclTuple(TSVGCSSDict *self, slim_pix in_decl_pix, TSVGStyleTuple *out_tuple)
{
	TSVGCSSRuleDecl *decl;
	slim_pix tuple_pix;
	TSVGStyleTuple *tuple;

	decl = TSVGCSSDict_LocateItem(self, in_decl_pix);
	tuple_pix = decl->fTuplePix;
	TSVGCSSDict_UnlocateItem(self, in_decl_pix);

	tuple = TSVGStyleTupleStore_LocateItem(&(self->fTupleStore), tuple_pix);
	*out_tuple = *tuple;
	TSVGStyleTupleStore_UnlocateItem(&(self->fTupleStore), tuple_pix);
}

/*
 *	TSVGCSSTokenizer
 */
static TxxToken *
TSVGCSSTokenizer_CurrentToken(TTokenizer *in_base)
{
	return &((TSVGCSSTokenizer *)in_base)->fCurrentToken;
}

static void
SVGCSSTokenizer_SetCurrentToken(TxxToken *in_token, slim_char *in_s, slim_int in_len, slim_int in_type)
{
	in_token->fWhole.s = in_s;
	in_token->fWhole.len = in_len;
	in_token->fType = in_type;
}

slim_bool
SVGCSSTokenizer_SkipComment(slim_char **inout_char, slim_int *inout_len)
{
	slim_split_ss ss;

	SLIM_SPLIT_SS_SET(ss, *inout_char, *inout_len);
	slim_ss_skipwhite(&ss.s, &ss.len);
	
	if (ss.len < 4) /* check longer string length than strlen("\/\*\*\/"). */
		return slim_false;

	while ((ss.s[0] == SLIM_C('/')) && (ss.s[1] == SLIM_C('*')) && (ss.len > 3)) {		
		SLIM_SS_FORWARD(ss.s, ss.len, 2);

		while (!((ss.s[0] == SLIM_C('*')) && (ss.s[1] == SLIM_C('/'))) && (ss.len > 2) ) {
			SLIM_SS_FORWARD(ss.s, ss.len, 1);
			if (ss.len < 2) { /* check longer string length than strlen("\*\/"). */
				SLIM_SVG_TRACE();
				return slim_false;
			}
		}
		SLIM_SS_FORWARD(ss.s, ss.len, 2);
		slim_ss_skipwhite(&ss.s, &ss.len);
	}

	*inout_char = ss.s;
	*inout_len = ss.len;

	return slim_true;
}

slim_bool
SVGCSSTokenizer_SkipImportant(slim_char **inout_char, slim_int *inout_len)
{
	slim_split_ss ss;

	SLIM_SPLIT_SS_SET(ss, *inout_char, *inout_len);
	slim_ss_skipwhite(&ss.s, &ss.len);
	
	if (ss.len < 10) /* check longer string length than strlen("!important"). */
 		return slim_false;

	if (ss.s[0] != SLIM_C('!') )
		return slim_false;
	SLIM_SS_INC(ss.s, ss.len);
	
	slim_ss_zapwhite(&ss.s, &ss.len);
	if (!slim_ss_prefix_cs(ss.s, ss.len, SLIM_T("important"))) 
		return slim_false;
	
	SLIM_SS_FORWARD(ss.s, ss.len, 9); /* strlen("important"). */

	*inout_char = ss.s;
	*inout_len = ss.len;

	return slim_true;
}

slim_bool
SVGCSSTokenizer_GetBeforeComment(slim_char **inout_char, slim_int *inout_len)
{
	slim_split_ss ss1[2], ss2[2];

	SLIM_SPLIT_SS_SET(ss1[0], *inout_char, *inout_len);
	if (slim_splboth_str(ss1, SLIM_T("/*"))) {
		SLIM_SPLIT_SS_SET(ss2[0], ss1[0].s, ss1[0].len);
		if (slim_splboth_str(ss2, SLIM_T("*/"))) {
			*inout_char = ss1[1].s;
			*inout_len = ss1[1].len;
			return slim_true;
		}
	}
	return slim_false;

}

slim_bool
SVGCSSTokenizer_GetBeforeImportant(slim_char **inout_char, slim_int *inout_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], *inout_char, *inout_len);
	if (slim_splboth_char(ss, SLIM_C('!'))) {
		slim_ss_zapwhite(&ss[0].s, &ss[0].len);
		if (slim_ss_prefix_cs(ss[0].s, ss[0].len, SLIM_T("important"))) {
			*inout_char = ss[1].s;
			*inout_len = ss[1].len;
			return slim_true;
		}
	}
	return slim_false;
}


static void
SVGCSSTokenizer_ReadElement(slim_char **inout_s, slim_int *inout_len)
{
	slim_split_ss ss1[2], ss2[2], ss3[2];
	slim_bool ok;

	SLIM_SPLIT_SS_SET(ss1[0], *inout_s, *inout_len);

	ok = slim_splboth_char(ss1, SLIM_C('{'));
	SLIM_ASSERT(ok);

	SLIM_SPLIT_SS_SET(ss2[0], ss1[1].s, ss1[1].len);
	if (slim_splboth_char(ss2, SLIM_C(','))) {
		SLIM_SPLIT_SS_SET(ss3[0], ss2[1].s, ss2[1].len);
		if (slim_splboth_char(ss3, SLIM_C('#')) || slim_splboth_char(ss3, SLIM_C('.'))) {
			SVGCSSTokenizer_GetBeforeComment(&ss3[1].s, &ss3[1].len);
			slim_ss_zapwhite(&ss3[1].s, &ss3[1].len);
			*inout_s = ss3[1].s;
			*inout_len = ss3[1].len;
		} else {
			SVGCSSTokenizer_GetBeforeComment(&ss2[1].s, &ss2[1].len);
			slim_ss_zapwhite(&ss2[1].s, &ss2[1].len);
			*inout_s = ss2[1].s;
			*inout_len = ss2[1].len;
		}
		return;
	}
	SLIM_SPLIT_SS_SET(ss2[0], ss1[1].s, ss1[1].len);
	if (slim_splboth_char(ss2, SLIM_C('#'))) {
		SVGCSSTokenizer_GetBeforeComment(&ss2[1].s, &ss2[1].len);
		slim_ss_zapwhite(&ss2[1].s, &ss2[1].len);
		*inout_s = ss2[1].s;
		*inout_len = ss2[1].len;
		return;
	}
	SLIM_SPLIT_SS_SET(ss2[0], ss1[1].s, ss1[1].len);
	if (slim_splboth_char(ss2, SLIM_C('.'))) {
		SVGCSSTokenizer_GetBeforeComment(&ss2[1].s, &ss2[1].len);
		slim_ss_zapwhite(&ss2[1].s, &ss2[1].len);
		*inout_s = ss2[1].s;
		*inout_len = ss2[1].len;
		return;
	}

	SVGCSSTokenizer_GetBeforeComment(&ss1[1].s, &ss1[1].len);
	slim_ss_zapwhite(&ss1[1].s, &ss1[1].len);
	*inout_s = ss1[1].s;
	*inout_len = ss1[1].len;
	return;
}

static void
SVGCSSTokenizer_ReadModifier(slim_char **inout_s, slim_int *inout_len)
{
	slim_split_ss ss1[2], ss2[2];
	slim_bool ok;

	SLIM_SPLIT_SS_SET(ss1[0], *inout_s, *inout_len);
	ok = slim_splboth_char(ss1, SLIM_C('{'));
	SLIM_ASSERT(ok);

	SLIM_SPLIT_SS_SET(ss2[0], ss1[1].s, ss1[1].len);
	if (slim_splboth_char(ss2, SLIM_C(',')) ) {
		SVGCSSTokenizer_GetBeforeComment(&ss2[1].s, &ss2[1].len);
		slim_ss_zapwhite(&ss2[1].s, &ss2[1].len);
		*inout_s = ss2[1].s;
		*inout_len = ss2[1].len;
		return;
	}

	SVGCSSTokenizer_GetBeforeComment(&ss1[1].s, &ss1[1].len);
	slim_ss_zapwhite(&ss1[1].s, &ss1[1].len);
	*inout_s = ss1[1].s;
	*inout_len = ss1[1].len;
	return;
}

static void
SVGCSSTokenizer_ReadProperty(slim_char **inout_s, slim_int *inout_len)
{
	slim_split_ss ss[2];
	slim_bool ok;

	SLIM_SPLIT_SS_SET(ss[0], *inout_s, *inout_len);

	ok = slim_splboth_char(ss, SLIM_C(':'));
	SLIM_ASSERT(ok);

	SVGCSSTokenizer_GetBeforeComment(&ss[1].s, &ss[1].len);
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	*inout_s = ss[1].s;
	*inout_len = ss[1].len;
}

static void
SVGCSSTokenizer_ReadValue(slim_char **inout_s, slim_int *inout_len)
{
	slim_split_ss ss[2];
	slim_split_ss semicolon, brace;

	semicolon.s = brace.s = slim_nil;
	semicolon.len = brace.len = SLIM_INT_MAX;

	SLIM_SPLIT_SS_SET(ss[0], *inout_s, *inout_len);
	if (slim_splboth_char(ss, SLIM_C(';'))) {
		semicolon.s = ss[1].s;
		semicolon.len = ss[1].len;
	}

	SLIM_SPLIT_SS_SET(ss[0], *inout_s, *inout_len);
	if (slim_splboth_char(ss, SLIM_C('}'))) {
		brace.s = ss[1].s;
		brace.len = ss[1].len;
	}

	if (semicolon.len > brace.len) {
		SVGCSSTokenizer_GetBeforeImportant(&brace.s, &brace.len);
		SVGCSSTokenizer_GetBeforeComment(&brace.s, &brace.len);
		slim_ss_zapwhite(&brace.s, &brace.len);
		*inout_s = brace.s;
		*inout_len = brace.len;
	} else if (semicolon.len < brace.len) {
		SVGCSSTokenizer_GetBeforeImportant(&semicolon.s, &semicolon.len);
		SVGCSSTokenizer_GetBeforeComment(&semicolon.s, &semicolon.len);
		slim_ss_zapwhite(&semicolon.s, &semicolon.len);
		*inout_s = semicolon.s;
		*inout_len = semicolon.len;
	} else {
		SLIM_ASSERT(slim_false);
	}
}

static slim_int
TSVGCSSTokenizer_Read(TTokenizer *in_base, TReaderInput *in_input)
{
	TSVGCSSTokenizer *self = (TSVGCSSTokenizer *)in_base;
	slim_split_ss forward, token;
	slim_int i;

	TReaderInput_SetSS(in_input, &forward);
	TReaderInput_SetSS(in_input, &token);
	slim_ss_zapwhite(&forward.s, &forward.len);
	slim_ss_zapwhite(&token.s, &token.len);
	
	SVGCSSTokenizer_SkipComment(&token.s, &token.len);
	slim_ss_zapwhite(&token.s, &token.len);
	SLIM_SPLIT_SS_SET(forward, token.s, token.len);

	if (forward.s[0] == SLIM_C(',')) {
		SLIM_SS_INC(token.s,token.len);
		SVGCSSTokenizer_SkipComment(&token.s, &token.len);
		slim_ss_zapwhite(&token.s, &token.len);
		SLIM_SPLIT_SS_SET(forward, token.s, token.len);
	}

	if (forward.s[0] == SLIM_C('{') || forward.s[0] == SLIM_C(':') || forward.s[0] == SLIM_C(';')) {
		SLIM_SS_INC(token.s,token.len);
		SVGCSSTokenizer_SkipComment(&token.s, &token.len);
		slim_ss_zapwhite(&token.s, &token.len);
		SLIM_SPLIT_SS_SET(forward, token.s, token.len);
	} else if (forward.s[0] == SLIM_C('!')) {
		SVGCSSTokenizer_SkipImportant(&token.s, &token.len);
		SVGCSSTokenizer_SkipComment(&token.s, &token.len);
		slim_ss_zapwhite(&token.s, &token.len);
		if (token.s[0] == SLIM_C('}') || token.s[0] == SLIM_C(';')) {
			SLIM_SS_INC(token.s,token.len);
			slim_ss_zapwhite(&token.s, &token.len);
		}
		SLIM_SPLIT_SS_SET(forward, token.s, token.len);
	} else if (forward.s[0] == SLIM_C('#')) {
		SLIM_SS_INC(token.s,token.len);
		SVGCSSTokenizer_ReadModifier(&token.s, &token.len);
		SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_ID);
		TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
		return SLIM_TKNZ_E_DETERMINED;
	} else if (forward.s[0] == SLIM_C('.')) {
		SLIM_SS_INC(token.s,token.len);
		SVGCSSTokenizer_ReadModifier(&token.s, &token.len);
		SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_CLASS);
		TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
		return SLIM_TKNZ_E_DETERMINED;
	} else if (forward.s[0] == SLIM_C('}') ) {
		SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, 1, SLIM_SVG_CSSTOKEN_TYPE_ENDOFRULESET);
		TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
		return SLIM_TKNZ_E_DETERMINED;
	} 
	

	for (i = 0; i < TReaderInput_Remain(in_input); i++) {
		if (forward.s[0] == SLIM_C('{')) {
			SVGCSSTokenizer_ReadElement(&token.s, &token.len);
			SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_ELEMENT);
			TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
			return SLIM_TKNZ_E_DETERMINED;
		} else if (forward.s[0] == SLIM_C(':') ) {
			while (forward.len > 0) {
				if (forward.s[0] == SLIM_C(';') || forward.s[0] == SLIM_C('}')) {
					break;
				} else {
					if (forward.s[0] == SLIM_C('{')) {
						TReaderInput_Offset(in_input) = TReaderInput_Length(in_input) - forward.len;
						SVGCSSTokenizer_ReadElement(&token.s, &token.len);
						SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_ELEMENT);
						TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
						return SLIM_TKNZ_E_DETERMINED;
					}
				}
				SLIM_SS_INC(forward.s,forward.len);
			}
			SVGCSSTokenizer_ReadProperty(&token.s, &token.len);
			SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_PROPERTY);
			TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
			return SLIM_TKNZ_E_DETERMINED;
		} else if (forward.s[0] == SLIM_C(';') || forward.s[0] == SLIM_C('}') ) {
			SVGCSSTokenizer_ReadValue(&token.s, &token.len);
			SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_VALUE);
			TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
			return SLIM_TKNZ_E_DETERMINED;
		} 
		SLIM_SS_INC(forward.s,forward.len);
	}

	SVGCSSTokenizer_SetCurrentToken(&self->fCurrentToken, token.s, token.len, SLIM_SVG_CSSTOKEN_TYPE_UNKNOWN);
	TReaderInput_Seek(in_input, token.s - TReaderInput_Ptr(in_input), SLIM_SEEK_CUR);
	return SLIM_TKNZ_E_DETERMINED;
}

static void
TSVGCSSTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TxxToken_Tidy(&((TSVGCSSTokenizer *)in_base)->fCurrentToken);
	((TSVGCSSTokenizer *)in_base)->fCurrentToken.fCharSet = in_charset;
}

static slim_bool
TSVGCSSTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	/* do nothing */
	return slim_true;
}

static void
TSVGCSSTokenizer_Tidy(TTokenizer *in_base)
{
	/* do nothing */
}

void
SVGCSSTokenizer_Initialize(TSVGCSSTokenizerClass *in_class)
{
	Tokenizer_Initialize(&in_class->fBase, sizeof(TSVGCSSTokenizer), TSVGCSSTokenizer_CurrentToken, TSVGCSSTokenizer_Read, TSVGCSSTokenizer_ResetToken, TSVGCSSTokenizer_Init, TSVGCSSTokenizer_Tidy);
}

void
SVGCSSTokenizer_Finalize(TSVGCSSTokenizerClass *in_class)
{
	/* do nothing */
}

/*
 * TSVGCSSReadBuffer
 */
slim_bool
TSVGCSSReadBuffer_Initialize(TSVGCSSReadBuffer *self)
{
	slim_bool ok;
	slim_pix pix;

	ok = TTree_Initialize(&(self->fTree));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	pix = TTree_NewItem(&(self->fTree), 1);
	if (!pix) {
		SLIM_SVG_TRACE();
		TTree_Finalize(&(self->fTree));
	}
	self->fSelRoot = pix;
	pix = TTree_NewItem(&(self->fTree), 1);
	if (!pix) {
		SLIM_SVG_TRACE();
		TTree_Finalize(&(self->fTree));
	}
	self->fDeclRoot = pix;

	return slim_true;
}

void
TSVGCSSReadBuffer_Finalize(TSVGCSSReadBuffer *self)
{
	TTree_Finalize(&(self->fTree));
}

void
TSVGCSSReadBuffer_Clear(TSVGCSSReadBuffer *self)
{
	TTree *tree;
	slim_pix pix, next_pix;

	tree = &(self->fTree);
	pix = TTree_FirstChild(tree, self->fSelRoot);
	while (pix) {
		next_pix = TTree_Next(tree, pix);
		TTree_Remove(tree, pix);
		pix = next_pix;
	}
	pix = TTree_FirstChild(tree, self->fDeclRoot);
	while (pix) {
		next_pix = TTree_Next(tree, pix);
		TTree_Remove(tree, pix);
		pix = next_pix;
	}
}

slim_pix
TSVGCSSReadBuffer_NewItem(TSVGCSSReadBuffer *self, slim_int in_type, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	TSVGCSSReadBufferToken *token;

	pix = TTree_NewItem(&(self->fTree), sizeof(TSVGCSSReadBufferToken));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	token = TTree_LocateItem(&(self->fTree), pix);
	token->fType = in_type;
	token->fOfflen.off = in_off;
	token->fOfflen.len = in_len;
	TTree_UnlocateItem(&(self->fTree), pix);

	return pix;
}

slim_pix
TSVGCSSReadBuffer_GetCurrentSel(TSVGCSSReadBuffer *self)
{
	SLIM_ASSERT(self->fSelRoot);
	return TTree_LastChild(&(self->fTree), self->fSelRoot);
}

slim_pix
TSVGCSSReadBuffer_GetCurrentDecl(TSVGCSSReadBuffer *self)
{
	SLIM_ASSERT(self->fDeclRoot);
	return TTree_LastChild(&(self->fTree), self->fDeclRoot);
}

/*
 *	TSVGCSSTokenHandler
 */
slim_bool
slim_svg_is_white_token(TxxToken *in_token)
{
	slim_char *s;
	slim_int len;

	s = in_token->fWhole.s;
	len = in_token->fWhole.len;
	slim_ss_zapwhite(&s, &len);

	return (len == 0);
}

static slim_int
SVGCSSTokenHandler_HandleToken(TTokenHandler *in_self, TxxToken *in_token, slim_opaque in_arg)
{
	slim_bool ok;
	slim_int off, len;
	slim_pix token_pix;
	slim_pix sel_pix, decl_pix;
	TSVGCSSReadBuffer *buffer;
	TSVGCSSParser *parser = (TSVGCSSParser *)in_arg;

	SLIM_PIX_UNINITIALIZE(token_pix);

	buffer = &(parser->fReadBuffer);

	switch (in_token->fType) {
	case SLIM_SVG_CSSTOKEN_TYPE_ELEMENT:
	case SLIM_SVG_CSSTOKEN_TYPE_CLASS:
	case SLIM_SVG_CSSTOKEN_TYPE_ID:
	case SLIM_SVG_CSSTOKEN_TYPE_PROPERTY:
	case SLIM_SVG_CSSTOKEN_TYPE_VALUE:
		off = in_token->fWhole.s - parser->fStyleSheet;
		len = in_token->fWhole.len;
		token_pix = TSVGCSSReadBuffer_NewItem(buffer, in_token->fType, off, len);
		if (!token_pix) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_SVG_CSSTOKEN_TYPE_ENDOFRULESET:
	case SLIM_SVG_CSSTOKEN_TYPE_UNKNOWN:
		/* no need to make a buffer item */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	ok = slim_true;
	switch (in_token->fType) {
	case SLIM_SVG_CSSTOKEN_TYPE_ELEMENT:
		TSVGCSSReadBuffer_ChainSelector(buffer, token_pix);
		break;
	case SLIM_SVG_CSSTOKEN_TYPE_CLASS:
	case SLIM_SVG_CSSTOKEN_TYPE_ID:
		sel_pix = TSVGCSSReadBuffer_GetCurrentSel(buffer);
		if (!sel_pix) {
			sel_pix = TSVGCSSReadBuffer_NewUnivSelItem(buffer);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
			TSVGCSSReadBuffer_ChainSelector(buffer, sel_pix);
#endif
			if (!sel_pix) {
				SLIM_SVG_TRACE();
				ok = slim_false;
				break;
			}
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
			TSVGCSSReadBuffer_ChainSelector(buffer, sel_pix);
#endif
		}
		TSVGCSSReadBuffer_ChainChildLast(buffer, sel_pix, token_pix);
		break;
	case SLIM_SVG_CSSTOKEN_TYPE_PROPERTY:
		TSVGCSSReadBuffer_ChainDeclaration(buffer, token_pix);
		break;
	case SLIM_SVG_CSSTOKEN_TYPE_VALUE:
		decl_pix = TSVGCSSReadBuffer_GetCurrentDecl(buffer);
		TSVGCSSReadBuffer_ChainChildLast(buffer, decl_pix, token_pix);
		break;
	case SLIM_SVG_CSSTOKEN_TYPE_ENDOFRULESET:
		ok = TSVGCSSParser_RegisterRuleSet(parser);
		if (!ok) {
			SLIM_SVG_TRACE();
			break;
		}
		TSVGCSSReadBuffer_Clear(buffer);
		break;
	case SLIM_SVG_CSSTOKEN_TYPE_UNKNOWN:
		if (!slim_svg_is_white_token(in_token)) {
			SLIM_SVG_TRACE();
			/* ignore invalid token */
		}
		ok = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		ok = slim_false;
		break;
	}

	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_TKHNDL_E_NOMEM;
	}

	return SLIM_TKHNDL_E_OK;
}

void
SVGCSSTokenHandler_Initialize(TSVGCSSTokenHandlerClass *self)
{
	TokenHandler_Initialize((TTokenHandlerClass *)self, SVGCSSTokenHandler_HandleToken);
}

void
SVGCSSTokenHandler_Finalize(TSVGCSSTokenHandlerClass *self)
{
	/* do nothng */
}

slim_bool
TSVGCSSTokenHandler_Initialize(TSVGCSSTokenHandler *self, TSVGCSSTokenHandlerClass *in_cls)
{
	TTokenHandler_Initialize((TTokenHandler *)self, (TTokenHandlerClass *)in_cls);

	return slim_true;
}

void
TSVGCSSTokenHandler_Finalize(TSVGCSSTokenHandler *self)
{
}

/*
 * TSVGCSSParser
 */
slim_bool
TSVGCSSParser_Initialize(TSVGCSSParser *self, TSVGDocument *in_doc)
{
	slim_bool ok;

	ok = TSVGCSSDict_Initialize(&self->fDict);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}
	SVGCSSTokenizer_Initialize(&self->fTokenizerClass);
	ok = TTokenizer_Init((TTokenizer *)&self->fTokenizer, (TTokenizerClass *)&self->fTokenizerClass);
	if (!ok) {
		SLIM_SVG_TRACE();
		SVGCSSTokenizer_Finalize(&self->fTokenizerClass);
		TSVGCSSDict_Finalize(&self->fDict);
		return slim_false;
	}

	SVGCSSTokenHandler_Initialize(&self->fTokenHandlerClass);
	ok = TSVGCSSTokenHandler_Initialize(&self->fTokenHandler, &self->fTokenHandlerClass);
	if (!ok) {
		SLIM_SVG_TRACE();
		SVGCSSTokenHandler_Finalize(&self->fTokenHandlerClass);
		TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
		SVGCSSTokenizer_Finalize(&self->fTokenizerClass);
		TSVGCSSDict_Finalize(&self->fDict);
		return slim_false;
	}

	ok = TSVGCSSReadBuffer_Initialize(&(self->fReadBuffer));
	if (!ok) {
		SLIM_SVG_TRACE();
		TSVGCSSTokenHandler_Finalize(&self->fTokenHandler);
		SVGCSSTokenHandler_Finalize(&self->fTokenHandlerClass);
		TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
		SVGCSSTokenizer_Finalize(&self->fTokenizerClass);
		TSVGCSSDict_Finalize(&self->fDict);
		return slim_false;
	}

	TReader_Initialize(&self->fReader, (TTokenizer *)&self->fTokenizer, (TTokenHandler *)&self->fTokenHandler, (slim_opaque)self);

	self->fStyleSheet = slim_nil;
	self->fStyleSheetOffset = 0;
	self->fStyleSheetLength = 0;

	self->fDocument = in_doc;
	
	return slim_true;
}

void
TSVGCSSParser_Finalize(TSVGCSSParser *self)
{
	TSVGCSSReadBuffer_Finalize(&(self->fReadBuffer));
	TSVGCSSTokenHandler_Finalize(&self->fTokenHandler);
	SVGCSSTokenHandler_Finalize(&self->fTokenHandlerClass);
	TTokenizer_Tidy((TTokenizer *)&self->fTokenizer);
	SVGCSSTokenizer_Finalize(&self->fTokenizerClass);
	TSVGCSSDict_Finalize(&self->fDict);
}

static slim_bool
slim_ss_is_universal_selector(slim_char *in_s, slim_int in_off, slim_int in_len)
{
	if (in_len > 1) {
		return slim_false;
	}

	if (in_len < 0) {
		return slim_true;
	}

	if (*(in_s + in_off) == SLIM_C('*')) {
		return slim_true;
	}

	return slim_false;
}

static slim_pix
TSVGCSSParser_RegisterSel(TSVGCSSParser *self, slim_pix in_elem_token_pix, slim_pix in_mod_token_pix)
{
	slim_bool ok;
	slim_pix sel_pix;
	TSVGCSSReadBuffer *buffer;
	TSVGCSSReadBufferToken *token;
	TSVGCSSRulePrecSel prec_sel;
	slim_int elem_off, elem_len;
	slim_int mod_off, mod_len, mod_type;
	slim_int off, len;
	TToken *elem_token;

	buffer = &(self->fReadBuffer);
	TSVGCSSRulePrecSel_Tidy(&prec_sel);

	token = TSVGCSSReadBuffer_LocateItem(buffer, in_elem_token_pix);
	elem_off = token->fOfflen.off;
	elem_len = token->fOfflen.len;
	SLIM_ASSERT(SLIM_SVG_CSSTOKEN_TYPE_ELEMENT == token->fType);
	TSVGCSSReadBuffer_UnlocateItem(buffer, in_elem_token_pix);

	if (!slim_ss_is_universal_selector(self->fStyleSheet, elem_off, elem_len)) {
		elem_token = (TToken*)SVGElementInfo_CaseFindSS(self->fStyleSheet + elem_off, elem_len);
		TSVGCSSRulePrecSel_SetElementToken(&prec_sel, elem_token);
	}

	if (in_mod_token_pix) {
		token = TSVGCSSReadBuffer_LocateItem(buffer, in_mod_token_pix);
		mod_off = token->fOfflen.off;
		mod_len = token->fOfflen.len;
		mod_type = token->fType;
		SLIM_ASSERT((SLIM_SVG_CSSTOKEN_TYPE_ID == token->fType) || (SLIM_SVG_CSSTOKEN_TYPE_CLASS == token->fType));
		TSVGCSSReadBuffer_UnlocateItem(buffer, in_mod_token_pix);

		ok = TSVGCSSDict_AppendTokenSS(&(self->fDict), self->fStyleSheet + mod_off, mod_len, SLIM_CHARSET_US_ASCII, &off, &len);
		if (!ok) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}
		switch (mod_type) {
		case SLIM_SVG_CSSTOKEN_TYPE_ID:
			TSVGCSSRulePrecSel_SetID(&prec_sel, off, len);
			break;
		case SLIM_SVG_CSSTOKEN_TYPE_CLASS:
			TSVGCSSRulePrecSel_SetClass(&prec_sel, off, len);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

	}

	sel_pix = TSVGCSSDict_RegisterRuleSel(&(self->fDict), &prec_sel);
	if (!sel_pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	return sel_pix;
}

slim_int
TSVGCSSParser_SetTupleSS(TSVGCSSParser *self, slim_char *in_prop, slim_int in_prop_len, slim_char *in_val, slim_int in_val_len, TSVGStyleTuple *out_tuple)
{
	slim_int err;
	slim_bool ok;
	TSVGAttributeInfo *attr_info;
	TSVGKeywordInfo *kw_info;
	slim_int type;
	TSVGValue val;
	slim_int overflow;
	slim_int off, len;
	TColor color;
	slim_char* url_s;
	slim_int url_len;
	slim_bool paint_current, paint_inherit, paint_color, paint_url;
	TFXPCodeBuilder builder;
	TFXPCodeClass* ccls;

	SLIM_INT_UNINITIALIZE(overflow);

	attr_info = SVGAttributeInfo_CaseFindSS(in_prop, in_prop_len);
	if (!attr_info) {
		SLIM_SVG_TRACE();
		return SLIM_E_GENERIC;
	}
	out_tuple->fName = attr_info->fBase.fID;
	out_tuple->fFlag = SLIM_FLAG_NONE;

	type = slim_svg_value_type(SLIM_TKID_SVGEL_ENUMS, attr_info->fBase.fID); /* element id is not used */
	out_tuple->fType = type;
	switch (type) {
	case SLIM_SVG_VALUE_TYPE_SYMBOL:
		kw_info = SVGKeywordInfo_CaseFindSS(in_val, in_val_len);
		if (!kw_info) {
			SLIM_SVG_TRACE();
			return SLIM_E_GENERIC;
		}
		out_tuple->fValue.uID = kw_info->fBase.fID;
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_NUMBER:
		err = slim_svg_read_number(in_val, in_val_len, &(val.uNumber), &overflow);
		if (SLIM_E_OK != err || 0 < overflow) {
			SLIM_SVG_TRACE();
			return SLIM_E_GENERIC;
		}
		out_tuple->fValue.uNumber = val.uNumber;
		break;
	case SLIM_SVG_VALUE_TYPE_COLOR:
		err = slim_svg_read_color(in_val, in_val_len, &(val.uColor), &overflow);
		if (SLIM_E_OK != err || 0 < overflow) {
			SLIM_SVG_TRACE();
			return SLIM_E_GENERIC;
		}
		out_tuple->fValue.uColor = val.uColor;
		break;
	case SLIM_SVG_VALUE_TYPE_QUANTITY:
		err = slim_svg_read_quantity(in_val, in_val_len, &(val.uQuantity), &overflow);
		if (SLIM_E_OK != err || 0 < overflow) {
			SLIM_SVG_TRACE();
			return SLIM_E_GENERIC;
		}
		out_tuple->fValue.uQuantity = val.uQuantity;
		break;
	case SLIM_SVG_VALUE_TYPE_PAINT:
		err = slim_svg_read_paint(in_val, in_val_len, &paint_current, &paint_inherit, &paint_color, &paint_url, &url_s, &url_len, &color);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return SLIM_E_GENERIC;
		}
		TPaintInfo_SetNone(&(out_tuple->fValue.uPaint));
		if (paint_current) {
			TPaintInfo_SetContext(&(out_tuple->fValue.uPaint));
		} else if (paint_inherit) {
			TPaintInfo_SetNone(&(out_tuple->fValue.uPaint));
		} else if (paint_url) {
			/* TODO: impl */
		} else if (paint_color) {
			TPaintInfo_SetColor(&(out_tuple->fValue.uPaint), color);
		}
		break;
	case SLIM_SVG_VALUE_TYPE_OFFLEN:
		ok = TSVGCSSDict_AppendTokenSS(&(self->fDict), in_val, in_val_len, SLIM_CHARSET_US_ASCII, &off, &len);
		if (!ok) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
		out_tuple->fValue.uOfflen.off = off;
		out_tuple->fValue.uOfflen.len = len;
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_VALUE_TYPE_POINTS_DISCRETE:
		ccls = TSVGDocument_CodeClass(self->fDocument);
		TFXPCodeBuilder_Initialize(&builder, ccls, &(out_tuple->fValue.uPoints));
		err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_ARRAY, 0);
		if (SLIM_E_OK == err) {
			err = slim_svg_read_points(in_val, in_val_len, &builder, &overflow);
		}
		TFXPCodeBuilder_Finalize(&builder);
		if (SLIM_E_OK != err || 0 < overflow) {
			SLIM_SVG_TRACE();
			return SLIM_E_GENERIC;
		}
		break;
	case SLIM_SVG_VALUE_TYPE_NONE:
	case SLIM_SVG_VALUE_TYPE_RECT:
	case SLIM_SVG_VALUE_TYPE_POINTS:
	case SLIM_SVG_VALUE_TYPE_PATH:
	case SLIM_SVG_VALUE_TYPE_TRANSFORM:
	case SLIM_SVG_VALUE_TYPE_MOTION:
	case SLIM_SVG_VALUE_TYPE_PAR:
		SLIM_SVG_TRACE();
		err = SLIM_E_GENERIC;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	return err;
}

slim_pix
TSVGCSSParser_RegisterDecl(TSVGCSSParser *self, slim_pix in_sel_pix, slim_pix in_prop_token_pix, slim_pix in_val_token_pix)
{
	slim_pix decl_pix;
	slim_int err;
	TSVGCSSReadBuffer *buffer;
	TSVGCSSReadBufferToken *token;
	slim_int prop_off, prop_len;
	slim_int val_off, val_len;
	TSVGStyleTuple tuple;

	buffer = &(self->fReadBuffer);

	token = TSVGCSSReadBuffer_LocateItem(buffer, in_prop_token_pix);
	prop_off = token->fOfflen.off;
	prop_len = token->fOfflen.len;
	SLIM_ASSERT(SLIM_SVG_CSSTOKEN_TYPE_PROPERTY == token->fType);
	TSVGCSSReadBuffer_UnlocateItem(buffer, in_prop_token_pix);

	if (in_val_token_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	token = TSVGCSSReadBuffer_LocateItem(buffer, in_val_token_pix);
	val_off = token->fOfflen.off;
	val_len = token->fOfflen.len;
	SLIM_ASSERT(SLIM_SVG_CSSTOKEN_TYPE_VALUE == token->fType);
	TSVGCSSReadBuffer_UnlocateItem(buffer, in_val_token_pix);

	err = TSVGCSSParser_SetTupleSS(self, self->fStyleSheet + prop_off, prop_len, self->fStyleSheet + val_off, val_len, &tuple);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	decl_pix = TSVGCSSDict_NewRuleDecl(&(self->fDict), SLIM_FLAG_NONE, &tuple);
	if (!decl_pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	return decl_pix;
}

slim_bool
TSVGCSSParser_RegisterRuleSet(TSVGCSSParser *self)
{
	TSVGCSSReadBuffer *buffer;
	slim_pix sel_pix;
	slim_pix decl_pix;
	slim_pix elem_token_pix;
	slim_pix mod_token_pix;
	slim_pix prop_token_pix;
	slim_pix val_token_pix;

	buffer = &(self->fReadBuffer);

	elem_token_pix = TSVGCSSReadBuffer_FirstChild(buffer, buffer->fSelRoot);
	while (elem_token_pix) {
		mod_token_pix = TSVGCSSReadBuffer_FirstChild(buffer, elem_token_pix);
		sel_pix = TSVGCSSParser_RegisterSel(self, elem_token_pix, mod_token_pix);

		prop_token_pix = TSVGCSSReadBuffer_FirstChild(buffer, buffer->fDeclRoot);
		while (prop_token_pix) {
			val_token_pix = TSVGCSSReadBuffer_FirstChild(buffer, prop_token_pix);
			decl_pix = TSVGCSSParser_RegisterDecl(self, sel_pix, prop_token_pix, val_token_pix);
			if (!decl_pix) {
				SLIM_SVG_TRACE();
				/* TODO: sel_pix ? */
				return slim_false;
			}
			TSVGCSSDict_AppendRuleDecl(&(self->fDict), sel_pix, decl_pix);
			prop_token_pix = TSVGCSSReadBuffer_Next(buffer, prop_token_pix);
		}

		elem_token_pix = TSVGCSSReadBuffer_Next(buffer, elem_token_pix);
	}

	return slim_true;
}

static slim_int
CSSParser_ReaderErrorToError(slim_int in_err)
{
	switch (in_err) {
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		return SLIM_E_OK;
	case SLIM_READER_E_WOULDBLOCK:
		return SLIM_E_WOULDBLOCK;
	case SLIM_READER_E_NOMEM:
		return SLIM_E_NOMEM;
	case SLIM_READER_E_GENERIC:
	default:
		return SLIM_E_GENERIC;
	}
}

slim_int
TSVGCSSParser_Parse(TSVGCSSParser *self)
{
	slim_int err;

	TReaderInput_Initialize(&self->fInput, self->fStyleSheet, self->fStyleSheetLength, self->fStyleSheetCharset, slim_true);
	err = TReader_Parse(&self->fReader, &self->fInput, -1);

	return CSSParser_ReaderErrorToError(err);
}

/*
 * TSVGStyleCollector
 */
slim_bool
TSVGStyleCollector_Initialize(TSVGStyleCollector *self, TSVGCSSDict *in_dict)
{
	slim_bool ok;

	ok = TLinearArray_Initialize(&(self->fTupleArray), sizeof(TSVGStyleCollectEntry));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}
	self->fDict = in_dict;

	return slim_true;
}

void
TSVGStyleCollector_Finalize(TSVGStyleCollector *self)
{
	TLinearArray_Finalize(&(self->fTupleArray));
}

slim_bool
TSVGStyleCollector_FindTupleByName(TSVGStyleCollector *self, slim_int in_name, slim_int *out_index, slim_int *out_sel_no)
{
	slim_int found;
	slim_int i, len;
	TSVGStyleCollectEntry *buf;

	len = TLinearArray_Length(&(self->fTupleArray));
	buf = TLinearArray_LocateBuffer(&(self->fTupleArray));
	found = slim_false;
	for (i = 0; i < len; i++) {
		if (TSVGStyleTuple_Name(&(buf->fTuple)) == in_name) {
			found = slim_true;
			*out_index = i;
			*out_sel_no = buf->fSelSerialNo;
			break;
		}
		buf++;
	}
	TLinearArray_UnlocateBuffer(&(self->fTupleArray));
	return found;
}

slim_bool
TSVGStyleCollector_AppendTuple(TSVGStyleCollector *self, TSVGStyleTuple *in_tuple, slim_int in_sel_no)
{
	TSVGStyleCollectEntry entry;

	entry.fTuple = *in_tuple;
	entry.fSelSerialNo = in_sel_no;
	return TLinearArray_Append(&(self->fTupleArray), &entry);
}

void
TSVGStyleCollector_SetTupleAt(TSVGStyleCollector *self, slim_int in_index, TSVGStyleTuple *in_tuple, slim_int in_sel_no)
{
	TSVGStyleCollectEntry entry;

	entry.fTuple = *in_tuple;
	entry.fSelSerialNo = in_sel_no;
	TLinearArray_SetItem(&(self->fTupleArray), in_index, &entry);
}

static slim_int
TSVGStyleCollector_LookUpTuples(TSVGStyleCollector *self, TSVGCSSRulePrecSel *in_prec_sel, TSVGCSSLookUpInfo *in_info)
{
	slim_bool ok;
	TSVGCSSDict *dict;
	slim_pix sel_pix;
	slim_pix decl_pix;
	TSVGStyleTuple tuple;
	slim_int index;
	slim_int sel_no;
	slim_int found_sel_no;

	dict = self->fDict;

	sel_pix = TSVGCSSDict_LookUpRule(dict, in_prec_sel);
	while (sel_pix) {
		sel_no = TSVGCSSDict_RuleSelSerialNo(dict, sel_pix);
		if (TSVGCSSDict_Matches(dict, sel_pix, in_info)) {
			decl_pix = TSVGCSSDict_RuleSelFirstDeclPix(dict, sel_pix);
			while (decl_pix) {
				TSVGCSSDict_GetDeclTuple(dict, decl_pix, &tuple);
				if (TSVGStyleCollector_FindTupleByName(self, TSVGStyleTuple_Name(&tuple), &index, &found_sel_no)) {
					if (found_sel_no <= sel_no) { /* TODO: consider specificity */
						TSVGStyleCollector_SetTupleAt(self, index, &tuple, sel_no);
					}
				} else {
					ok = TSVGStyleCollector_AppendTuple(self, &tuple, sel_no);
					if (!ok) {
						SLIM_SVG_TRACE();
						return SLIM_E_NOMEM;
					}
				}
				decl_pix = TSVGCSSDict_NextRuleDecl(dict, decl_pix);
			}
		}
		sel_pix = TSVGCSSDict_NextRuleSel(dict, sel_pix);
	}

	return SLIM_E_OK;
}

slim_int
TSVGStyleCollector_CollectTuples(TSVGStyleCollector *self, TSVGCSSLookUpInfo *in_info)
{
	slim_int err;
	TToken *elem_token;
	TSVGCSSRulePrecSel prec_sel;

	/* universal */
	TSVGCSSRulePrecSel_Tidy(&prec_sel);
	err = TSVGStyleCollector_LookUpTuples(self, &prec_sel, in_info);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	/* element */
	elem_token = in_info->fElementToken;
	TSVGCSSRulePrecSel_Tidy(&prec_sel);
	TSVGCSSRulePrecSel_SetElementToken(&prec_sel, elem_token);
	err = TSVGStyleCollector_LookUpTuples(self, &prec_sel, in_info);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_bool
TSVGStyleCollector_AddLocalTuple(TSVGStyleCollector *self, TSVGStyleTuple *in_tuple)
{
	slim_bool ok;
	slim_int index;
	slim_int sel_no;
	slim_int found_sel_no;

	sel_no = SLIM_INT_MAX; /* local tuple has highest priority */
	if (TSVGStyleCollector_FindTupleByName(self, TSVGStyleTuple_Name(in_tuple), &index, &found_sel_no)) {
		if (found_sel_no <= sel_no) { /* TODO: consider specificity */
			TSVGStyleCollector_SetTupleAt(self, index, in_tuple, sel_no);
		}
	} else {
		ok = TSVGStyleCollector_AppendTuple(self, in_tuple, sel_no);
		if (!ok) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}

	return slim_true;
}

#else
typedef slim_opaque slim_this_is_just_a_trick_0;
#endif /* SLIM_CONFIG_SVG_USE_CSS */

#else
typedef slim_opaque slim_this_is_just_a_trick_1;
#endif /* SLIM_CONFIG_USE_SVG */
