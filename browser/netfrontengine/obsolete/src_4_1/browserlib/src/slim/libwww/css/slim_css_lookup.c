/*
	slim_css_lookup.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

/* local function */

void
TCSSStyleCascadeResolver_Initialize(TCSSStyleCascadeResolver *self, TCSSDict *in_dict, slim_bool in_cache)
{
	self->fDict = in_dict;
	self->fCascade = slim_nil;
	self->fCache = in_cache;
	self->fNextIndexTable = slim_nil;
	self->fItemSortingBuf[0] = slim_nil;
	self->fItemSortingBuf[1] = slim_nil;
}

void
TCSSStyleCascadeResolver_Finalize(TCSSStyleCascadeResolver *self)
{
	if (self->fCascade != slim_nil) {
		if (self->fCache) {
			slim_pix value_pix;
			slim_int i;
			for (i = 0; i < self->fCascade->fItems; i++) {
				value_pix = self->fCascade->fItem[i].fValuePix;
				if (value_pix != slim_pix_nil) {
					TCSSDict_ReduceValueCounter(self->fDict, value_pix);
				}
			}
			slim_handle_unlock(self->fDict->fCascadeForCache);
			slim_handle_unlock(self->fDict->fNextIndexTableForCache);
		} else {
			slim_handle_unlock(self->fDict->fCascade);
			slim_handle_unlock(self->fDict->fNextIndexTable);
		}
		slim_handle_unlock(self->fDict->fItemSortingBuf[0]);
		slim_handle_unlock(self->fDict->fItemSortingBuf[1]);
	}
}

static void
TCSSStyleCascadeResolver_Prepare(TCSSStyleCascadeResolver *self)
{
	slim_int i;

	if (self->fCache) {
		self->fCascade = slim_handle_lock(self->fDict->fCascadeForCache);
		self->fNextIndexTable = slim_handle_lock(self->fDict->fNextIndexTableForCache);
	} else {
		self->fCascade = slim_handle_lock(self->fDict->fCascade);
		self->fNextIndexTable = slim_handle_lock(self->fDict->fNextIndexTable);
	}
	self->fItemSortingBuf[0] = slim_handle_lock(self->fDict->fItemSortingBuf[0]);
	self->fItemSortingBuf[1] = slim_handle_lock(self->fDict->fItemSortingBuf[1]);
	slim_memset(self->fCascade, 0, sizeof(TCSSStyleCascade));
	for (i = 0; i < SLIM_STYLE_NAMES; i++)
		self->fStartIndex[i] = -1;
}

slim_bool
TCSSStyleCascadeResolver_OverWrite(TCSSStyleCascadeResolver *self, slim_pix in_decl_pix, slim_int in_new_pseudo,
								   slim_int in_new_specificity, TPageOutline *in_outline, slim_pix in_item_pix)
{
	TCSSStyleCascade *cascade;
	TCSSStyleCascadeItem *item;
	slim_pix next;
	slim_int new_specificity, *next_idx_table, idx, last_idx;
	TCSSPropInfo *id;
	TCSSRuleDecl *new_decl;
	TCSSRuleValue *p;

	if (in_decl_pix == slim_pix_nil)
		return slim_true;

	/* lock the handle of TCSSStyleCascade, if necessary */
	if (self->fCascade == slim_nil) {
		TCSSStyleCascadeResolver_Prepare(self);
	}
	cascade = self->fCascade;
	next_idx_table = self->fNextIndexTable;

	while (in_decl_pix != slim_pix_nil) {
		/* ext item is array of rule decls */
		new_decl = TCSSDict_LocateItem(self->fDict, in_decl_pix);
		next = new_decl->fNextDecl;
		id = new_decl->fPropId;
		/* new_decl->fSpecificity holds 1) only the importance flag if new_decl is declared with selectors,
		   or 2) the importance flag and the specificity if new_decl is declared as attribute styles.       */
		if (in_new_specificity >= 0)
			new_specificity = in_new_specificity | (new_decl->fSpecificity & (7 << SLIM_CSS_SPECIFICITY_IMPORTANT_OFFS));
		else
			new_specificity = new_decl->fSpecificity;

		if (id->fStyleName < 0 || id->fStyleName >= SLIM_STYLE_NAMES) {
			/* skip */
		} else if (self->fDict->fParser->fClass->fLookUpCheckProc != slim_nil &&
			 !(*self->fDict->fParser->fClass->fLookUpCheckProc)(self->fDict, new_decl, in_new_pseudo, in_outline, in_item_pix)) {
			/* Note: fLookUpCheckProc MUST be locate-safe */
			/* check does not passed, skip it */
		} else {
			idx = self->fStartIndex[id->fStyleName];
			last_idx = -1;
			while (idx >= 0) {
				last_idx = idx;
				item = &cascade->fItem[idx];
				if (item->fPseudo == in_new_pseudo) {
					if ((item->fSpecificity < new_specificity) ||
						((item->fSpecificity == new_specificity) &&
						 (item->fSerialNo < new_decl->fSerialNo))) {
						if (self->fCache && cascade->fItem[idx].fValuePix != slim_pix_nil) {
							TCSSDict_ReduceValueCounter(self->fDict, cascade->fItem[idx].fValuePix);
						}
						if (TCSSRuleDecl_IsShorthandDefault(new_decl)) {
							cascade->fItem[idx].fValuePix = slim_pix_nil;
						} else {
							cascade->fItem[idx].fValuePix = new_decl->fValue;
							if (self->fCache && cascade->fItem[idx].fValuePix != slim_pix_nil) {
								p = TCSSDict_LocateItem(self->fDict, cascade->fItem[idx].fValuePix);
								p->fCounter++;
								TCSSDict_UnlocateItem(self->fDict, cascade->fItem[idx].fValuePix);
							}
						}
						cascade->fItem[idx].fPseudo = in_new_pseudo;
						cascade->fItem[idx].fSpecificity = new_specificity;
						cascade->fItem[idx].fSerialNo = new_decl->fSerialNo;
					}
					break;
				}
				idx = next_idx_table[idx];
			}
			if (idx < 0) {
				if (cascade->fItems >= self->fDict->fMaxStyleEntryItems) {
					/* array is full, skip other rules */
					TCSSDict_UnlocateItem(self->fDict, in_decl_pix);
					return slim_true;
				}
				if (TCSSRuleDecl_IsShorthandDefault(new_decl)) {
					cascade->fItem[cascade->fItems].fValuePix = slim_pix_nil;
				} else {
					cascade->fItem[cascade->fItems].fValuePix = new_decl->fValue;
					if (self->fCache && cascade->fItem[cascade->fItems].fValuePix != slim_pix_nil) {
						p = TCSSDict_LocateItem(self->fDict, cascade->fItem[cascade->fItems].fValuePix);
						p->fCounter++;
						TCSSDict_UnlocateItem(self->fDict, cascade->fItem[cascade->fItems].fValuePix);
					}
				}
				cascade->fItem[cascade->fItems].fPseudo = in_new_pseudo;
				cascade->fItem[cascade->fItems].fSpecificity = new_specificity;
				cascade->fItem[cascade->fItems].fSerialNo = new_decl->fSerialNo;
				if (last_idx >= 0) {
					next_idx_table[last_idx] = cascade->fItems;
				} else {
					SLIM_ASSERT(self->fStartIndex[id->fStyleName] < 0);
					self->fStartIndex[id->fStyleName] = cascade->fItems;
				}
				next_idx_table[cascade->fItems] = -1;
				cascade->fItems++;
				cascade->fPseudoAccumulator |= in_new_pseudo;
			}
		}
		TCSSDict_UnlocateItem(self->fDict, in_decl_pix);
		in_decl_pix = next;
	}
	return slim_true;
}

void
TCSSStyleCascadeResolver_Sort(TCSSStyleCascadeResolver *self)
{
	TCSSStyleCascade *cascade;
	TCSSStyleCascadeItem *buf1, *buf2, *src, *dst, tmp;
	slim_int sz, next_sz, idx, med, end, i, j, k;
	slim_bool odd;

	cascade = self->fCascade;
	if (cascade == slim_nil || cascade->fItems <= 1)
		return;
	if (cascade->fItems == 2) {
		if (cascade->fItem[0].fSpecificity > cascade->fItem[1].fSpecificity ||
			(cascade->fItem[0].fSpecificity == cascade->fItem[1].fSpecificity &&
			 cascade->fItem[0].fSerialNo > cascade->fItem[1].fSerialNo)) {
			tmp = cascade->fItem[0];
			cascade->fItem[0] = cascade->fItem[1];
			cascade->fItem[1] = tmp;
		}
		return;
	}

	buf1 = self->fItemSortingBuf[0];
	buf2 = self->fItemSortingBuf[1];
	sz = 1;
	odd = slim_true;
	for (;;) {
		next_sz = sz * 2;
		if (next_sz >= cascade->fItems)
			dst = &cascade->fItem[0];
		else if (odd)
			dst = buf1;
		else
			dst = buf2;
		if (sz == 1)
			src = &cascade->fItem[0];
		else if (odd)
			src = buf2;
		else
			src = buf1;
		odd = !odd;
		for (idx = k = 0; idx < cascade->fItems;) {
			i = idx;
			idx += sz;
			if (idx >= cascade->fItems) {
				while (i < cascade->fItems)
					dst[k++] = src[i++];
				break;
			}
			med = j = idx;
			idx += sz;
			end = SLIM_MIN(idx, cascade->fItems);
			for (;;) {
				if (src[i].fSpecificity < src[j].fSpecificity ||
					(src[i].fSpecificity == src[j].fSpecificity &&
					 src[i].fSerialNo <= src[j].fSerialNo)) {
					dst[k++] = src[i++];
					if (i >= med) {
						while (j < end)
							dst[k++] = src[j++];
						break;
					}
				} else {
					dst[k++] = src[j++];
					if (j >= end) {
						while (i < med)
							dst[k++] = src[i++];
						break;
					}
				}
			}
		}
		if (next_sz >= cascade->fItems)
			break;
		sz = next_sz;
	}
}

static void
TCSSStyleCascade_RemoveDefaultValue(TCSSStyleCascade *self, TCSSDict *in_dict)
{
	slim_int i;

	/* remove default value rule decl */
	for (i = 0; i < self->fItems;) {
		if (self->fItem[i].fValuePix == slim_pix_nil) {
			/* delete this entry, because it is default value by shorthand */
			self->fItems--;
			if (self->fItems - i > 0) {
				slim_memmove(&self->fItem[i], &self->fItem[i+1], (self->fItems-i)*sizeof(TCSSStyleCascadeItem));
			}
		} else {
			/* go on next rule decl */
			i++;
		}
	}
}

static slim_bool
TCSSStyleCascadeResolver_MakeEntry(TCSSStyleCascadeResolver *self, TCSSDict *in_dict, slim_pix *out_entry_pix)
{
	TCSSStyleCascade *cascade;
	TCSSStyleEntry *entry;
	TCSSStyleEntryHashArg arg;
	slim_int hash, i;
	slim_pix entry_pix;
	TCSSRuleValue *p;

	cascade = self->fCascade;
	if (cascade == slim_nil || cascade->fItems <= 0) {
		*out_entry_pix = slim_pix_nil;
		return slim_true;
	}

	/* remove default value */
	TCSSStyleCascade_RemoveDefaultValue(cascade, in_dict);

	/* find same rule */
	arg.fBag = &in_dict->fVarBag;
	arg.fCascade = cascade;
	entry_pix = TCSSHash_Find(&in_dict->fLookUpHash, &arg, &hash);
	if (entry_pix != slim_pix_nil) {
		entry = TCSSDict_LocateItem(in_dict, entry_pix);
		entry->fCounter++;
		TCSSDict_UnlocateItem(in_dict, entry_pix);
		*out_entry_pix = entry_pix;
		return slim_true;
	}

	/* create style entry index and style entry in bag */
	/* there is no need to free this item, because it has no sub resuorce handle */
	entry_pix = TCSSDict_NewItem(in_dict, CSSStyleEntry_Size(cascade->fItems));
	if (entry_pix == slim_pix_nil) {
		*out_entry_pix = slim_pix_nil;
		return slim_false;
	}

	/* copy entry info */
	entry = TCSSDict_LocateItem(in_dict, entry_pix);
	entry->fCounter = 1;
	entry->fItems = cascade->fItems;
	entry->fPseudoAccumulator = cascade->fPseudoAccumulator;
	for (i = 0; i < cascade->fItems; i++) {
		SLIM_ASSERT(cascade->fItem[i].fValuePix != slim_pix_nil);
		entry->fItem[i].fValuePix = cascade->fItem[i].fValuePix;
		if (entry->fItem[i].fValuePix != slim_pix_nil) {
			p = TCSSDict_LocateItem(in_dict, entry->fItem[i].fValuePix);
			p->fCounter++;
			TCSSDict_UnlocateItem(in_dict, entry->fItem[i].fValuePix);
		}
		entry->fItem[i].fPseudo = cascade->fItem[i].fPseudo;
		entry->fItem[i].fSpecificity = cascade->fItem[i].fSpecificity;
	}
	TCSSHash_Insert(&in_dict->fLookUpHash, entry_pix, entry, hash);
	TCSSDict_UnlocateItem(in_dict, entry_pix);

	SLIM_CSS_NTFY(in_dict->fParser, SLIM_CSS_PARSER_OP_NEW_LOOKUPRESULT, entry_pix, slim_nil);

	*out_entry_pix = entry_pix;
	return slim_true;
}


struct TCSSSelectorCheckCookie_ {
	TPageOutline *fOutline;
	slim_pix fRootPix;
	slim_pix fSubjectItemPix;
	slim_pix fCurrentItemPix;
	TOutlineItem_Element *fElement;
	slim_char *fS;
	slim_char *fToken;
	slim_split_ss *fIDAttr;
	slim_bool fIDChecked;
	slim_int fIDHash;
	slim_split_ss *fClassAttr;
	slim_bool fClassChecked;
	slim_bool fClassHasSpace;
	slim_int fClassHash;
	slim_int fPedigree;
	slim_int fAncestors;
	slim_int fPreCheckDirectSelPrecThreshold;
	slim_int fPreCheckIndirectSelPrecThreshold;
	slim_bool fClassIDCaseInsensitive;
	slim_bool fSkipCheckClassID;
	slim_int fCharset;
};
typedef struct TCSSSelectorCheckCookie_ TCSSSelectorCheckCookie;

static slim_bool
CSSDict_IsMatchAttrValue(TI18NPatternInfo *in_info, slim_char *in_str, slim_int in_len, slim_int in_charset)
{
	TI18NMatchInfo match;
	slim_int ret;

	TI18NMatchInfo_Initialize(&match);
	ret = TI18NMatchInfo_SearchText(&match, in_info, in_str, in_len, in_charset);
	TI18NMatchInfo_Finalize(&match);
	if (ret == SLIM_E_OK) {
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TCSSDict_CheckIdAttr(TCSSDict *in_dict, slim_pix in_prec_sel_info_pix, TCSSSelectorCheckCookie *in_cookie)
{
	slim_bool result = slim_true, case_insensitive = slim_true;
	slim_pix next_prec_sel_info_pix, sibling_pix, child_pix, tmp_attr_pix;
	TCSSRulePrecSelInfo *prec_sel_info;
	slim_int type, off, attrs_flag, attr_val_info;
	TPageOutline *outline = in_cookie->fOutline;
	TOutlineItem *item;
	slim_split_ss attr, value, attr_value, ss[2];
	slim_char *s;
	slim_int search_flag;

	SLIM_INT_UNINITIALIZE(off);
	SLIM_SPLIT_SS_UNINITIALIZE(attr_value);
	SLIM_SPLIT_SS_UNINITIALIZE(value);

	if (in_prec_sel_info_pix == slim_pix_nil)
		return slim_true;
next_sel_info:
	prec_sel_info = TCSSDict_LocateItem(in_dict, in_prec_sel_info_pix);
	type = prec_sel_info->fType;
	next_prec_sel_info_pix = prec_sel_info->fNextPrecSelInfo;
	result = slim_false;
	
	if (type == SLIM_CSS_PRECSEL_NONE) {
		/* none, always true(=matches) */
		result = slim_true;
	} else if (type == SLIM_CSS_PRECSEL_PSEUDO) {
		/* SLIM_CSS_PRECSEL_PSEUDO :xxx					*/
		if (prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_first_child) {
			/* :first_child */
			/* check whether there is no element in prevs */
			sibling_pix = in_cookie->fCurrentItemPix;
			result = (TPageOutline_ParentItem(outline, sibling_pix) != in_cookie->fRootPix);
			while (result) {
				sibling_pix = TPageOutline_PrevItem(outline, sibling_pix);
				if (sibling_pix == slim_pix_nil)
					break;
				item = TPageOutline_LocateItem(outline, sibling_pix);
				if (TOutlineItem_IsElement(item))
					result = slim_false;
				TPageOutline_UnlocateItem(outline, sibling_pix);
			}
		} else if (prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_link ||
					prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_visited) {			
			/* link		:link, :visited */
			if (!TOutlineItem_IsHTMLElement((TOutlineItem*)(in_cookie->fElement)))
				result = slim_true;
			else if (in_cookie->fElement->fNameID.fNameItem.u.TK->fID == SLIM_TKID_HTEL_a)
				result = slim_true;
			else
				result = slim_false;
#ifdef SLIM_CONFIG_CSS_LEVEL_3
		} else if (prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_root) {
			result = (TPageOutline_ParentItem(outline, in_cookie->fCurrentItemPix) == in_cookie->fRootPix);
		} else if (prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_last_child ||
			prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_only_child) {
			sibling_pix = in_cookie->fCurrentItemPix;
			result = (TPageOutline_ParentItem(outline, sibling_pix) != in_cookie->fRootPix);
			if (prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_only_child) {
				while (result) {
					sibling_pix = TPageOutline_PrevItem(outline, sibling_pix);
					if (sibling_pix == slim_pix_nil)
						break;
					item = TPageOutline_LocateItem(outline, sibling_pix);
					if (TOutlineItem_IsElement(item))
						result = slim_false;
					TPageOutline_UnlocateItem(outline, sibling_pix);
				}
			}
			sibling_pix = in_cookie->fCurrentItemPix;
			while (result) {
				sibling_pix = TPageOutline_NextItem(outline, sibling_pix);
				if (sibling_pix == slim_pix_nil)
					break;
				item = TPageOutline_LocateItem(outline, sibling_pix);
				if (TOutlineItem_IsElement(item))
					result = slim_false;
				TPageOutline_UnlocateItem(outline, sibling_pix);
			}
		} else if (prec_sel_info->fVal.fPseudo.fPseudoId->fBase.fID == SLIM_TKID_CSSPD_empty) {
			result = slim_true;
			child_pix = TPageOutline_FirstChild(outline, in_cookie->fCurrentItemPix);
			while (result && child_pix != slim_pix_nil) {
				item = TPageOutline_LocateItem(outline, child_pix);
				switch (item->uObject.fType->fID) {
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
					result = slim_false;
					break;
				case SLIM_OUTLINE_TYPEID_TEXT:
					if (item->uText.fLength > 0)
						result = slim_false;
					break;
				default:
					break;
				}
				TPageOutline_UnlocateItem(outline, child_pix);
				child_pix = TPageOutline_NextItem(outline, child_pix);
			}
#endif
		} else if (prec_sel_info->fVal.fPseudo.fPseudoId->fPseudoType == SLIM_CSS_PSEUDO_TYPE_CLASS) {
			/*
			  always matches			  
			  dynamic	:hover, :active, :focus
			*/
			result = slim_true;
		} else if (prec_sel_info->fVal.fPseudo.fPseudoId->fPseudoType != SLIM_CSS_PSEUDO_TYPE_PAGE) {
			/*
			  element	:before, :after, :first_letter, :first_line
			*/
			/* check whether this is subject */
			result = (in_cookie->fCurrentItemPix == in_cookie->fSubjectItemPix);
		} else {
			/*
			  Ugh!: N/A
			  page		:first, :left, :right
			*/
		}
	} else if (type == SLIM_CSS_PRECSEL_PSEUDO_FUNC) {
		/* SLIM_CSS_PRECSEL_PSEUDO_FUNC :lang(xxx)			*/
		if (prec_sel_info->fVal.fPseudoFunc.fPseudoId == SLIM_TOKEN_CSSPD_lang) {
			slim_pix elem_pix = in_cookie->fCurrentItemPix;
			SLIM_ASSERT(in_cookie->fToken != slim_nil);
			value.s = in_cookie->fToken + prec_sel_info->fVal.fPseudoFunc.fArgStr.off;
			value.len = prec_sel_info->fVal.fPseudoFunc.fArgStr.len;
			for (;;) {
				result = TPageOutline_FindElemSpecialAttr(outline, elem_pix,
					SLIM_MLAT_FLAG_LANG, slim_nil, &off, &attr_value.len,
					slim_nil, slim_nil);
				if (result)
					break;
				elem_pix = TPageOutline_ParentItem(outline, elem_pix);
				if (elem_pix == in_cookie->fRootPix)
					break;
			}
			if (value.len > 0) {
				if (result) {
					attr_value.s = in_cookie->fS + off;
					result = slim_ss_iprefix_ss(attr_value.s, attr_value.len, value.s, value.len);
					if (result) {
						/* attr_value.len >= value.len, because slim_ss_iprefix_ss() returns slim_true */
						result = (attr_value.len == value.len || attr_value.s[value.len] == SLIM_C('-'));
					}
				} else if (elem_pix == in_cookie->fRootPix && outline->fLanguage != slim_nil) {
					s = TFixedString_Locate(outline->fLanguage);
					SLIM_SPLIT_SS_SET(ss[0], s, TFixedString_Length(outline->fLanguage));
					while (ss[0].len > 0 && !result) {
						slim_splboth_char(ss, SLIM_C(','));
						slim_ss_zapwhite(&ss[1].s, &ss[1].len);
						attr_value.s = in_cookie->fS + off;
						result = slim_ss_iprefix_ss(ss[1].s, ss[1].len, value.s, value.len);
						if (result) {
							/* ss[1].len >= value.len, because slim_ss_iprefix_ss() returns slim_true */
							result = (ss[1].len == value.len || ss[1].s[value.len] == SLIM_C('-'));
						}
					}
					TFixedString_Unlocate(outline->fLanguage);
				}
			} else {
				/* :lang() selector with empty parameter is invalid */
				result = slim_false;
			}
		}
	} else {
		switch (type) {
		case SLIM_CSS_PRECSEL_ID:
			if (in_cookie->fSkipCheckClassID) {
				result = slim_true;
				goto check_next_prec_sel_info;
			} else {
				SLIM_ASSERT(in_cookie->fToken != slim_nil);
				value.s = in_cookie->fToken + prec_sel_info->fVal.fID.fIDStr.off;
				value.len = prec_sel_info->fVal.fID.fIDStr.len;
				case_insensitive = in_cookie->fClassIDCaseInsensitive;
				if (in_cookie->fIDChecked) {
					result = (in_cookie->fIDAttr != slim_nil);
					if (result)
						attr_value = *in_cookie->fIDAttr;
				} else {
					tmp_attr_pix = in_cookie->fElement->fAttrPix;
					result = TPageOutline_FindSpecialAttribute(outline, SLIM_MLAT_FLAG_ID,
						&in_cookie->fElement->fNameID, &tmp_attr_pix, &off, &attr_value.len,
						slim_nil, slim_nil);
					if (result) {
						attr_value.s = in_cookie->fS + off;
						slim_ss_zapwhite(&attr_value.s, &attr_value.len);
					}
				}
			}
			break;
		case SLIM_CSS_PRECSEL_CLASS:
			if (in_cookie->fSkipCheckClassID) {
				result = slim_true;
				goto check_next_prec_sel_info;
			} else {
				SLIM_ASSERT(in_cookie->fToken != slim_nil);
				value.s = in_cookie->fToken + prec_sel_info->fVal.fClass.fClassStr.off;
				value.len = prec_sel_info->fVal.fClass.fClassStr.len;
				case_insensitive = in_cookie->fClassIDCaseInsensitive;
				if (in_cookie->fClassChecked) {
					result = (in_cookie->fClassAttr != slim_nil);
					if (result) {
						attr_value = *in_cookie->fClassAttr;
						if (!in_cookie->fClassHasSpace)
							type = SLIM_CSS_PRECSEL_ATTR_EQUAL;	/* skip unnecessary call of slim_spltoken_delim_ctype() */
					}
				} else {
					tmp_attr_pix = in_cookie->fElement->fAttrPix;
					result = TPageOutline_FindSpecialAttribute(outline, SLIM_MLAT_FLAG_CLASS,
						&in_cookie->fElement->fNameID, &tmp_attr_pix, &off, &attr_value.len,
						slim_nil, &attrs_flag);
					if (result) {
						attr_value.s = in_cookie->fS + off;
						slim_ss_zapwhite(&attr_value.s, &attr_value.len);
						if ((attrs_flag & SLIM_MLAT_FLAG_MULTICLASS) == SLIM_FLAG_NONE)
							type = SLIM_CSS_PRECSEL_ATTR_EQUAL;	/* skip unnecessary call of slim_spltoken_delim_ctype() */
					}
				}
			}
			break;
		case SLIM_CSS_PRECSEL_ATTR:
			SLIM_ASSERT(in_cookie->fToken != slim_nil);
			attr.s = in_cookie->fToken + prec_sel_info->fVal.fAttr.fAttrStr.off;
			attr.len = prec_sel_info->fVal.fAttr.fAttrStr.len;
			result = TPageOutline_FindAttributeBySS(outline, in_cookie->fElement->fAttrPix,
				attr.s, attr.len, SLIM_xxML_ANON, slim_nil, slim_nil);
			goto check_next_prec_sel_info;
		default:
			SLIM_ASSERT(in_cookie->fToken != slim_nil);
			attr.s = in_cookie->fToken + prec_sel_info->fVal.fAttr.fAttrStr.off;
			attr.len = prec_sel_info->fVal.fAttr.fAttrStr.len;
			result = TPageOutline_FindAttributeByX(outline, in_cookie->fElement->fAttrPix,
				attr.s, attr.len, SLIM_xxML_ANON, &off, &attr_value.len,
				(TOutlineItem *)in_cookie->fElement, in_cookie->fS, &attr_val_info);
			if (result) {
				value.s = in_cookie->fToken + prec_sel_info->fVal.fAttr.fValStr.off;
				value.len = prec_sel_info->fVal.fAttr.fValStr.len;
				attr_value.s = in_cookie->fS + off;
				if (attr_val_info & SLIM_MLATVAL_FLAG_CI_DTSW)
					case_insensitive = in_cookie->fClassIDCaseInsensitive;
				else
					case_insensitive = (attr_val_info & SLIM_MLATVAL_FLAG_CI);
			}
			break;
		}
		
		if (result) {
			switch (type) {
			case SLIM_CSS_PRECSEL_CLASS:			/* .xxx					*/
			case SLIM_CSS_PRECSEL_ATTR_INCLUDES:	/* [xxx~=yyy]			*/
				/* check include (space-separated) */
				result = slim_false;
				ss[0] = attr_value;
				if (case_insensitive) {
					while (!result && slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_SPACE)) {
						result = slim_ss_istreq_ss(value.s, value.len, ss[1].s, ss[1].len);
					}
				} else {
					while (!result && slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_SPACE)) {
						result = slim_ss_streq_ss(value.s, value.len, ss[1].s, ss[1].len);
					}
				}
				break;
			case SLIM_CSS_PRECSEL_ID:				/* #xxx					*/
			case SLIM_CSS_PRECSEL_ATTR_EQUAL:		/* [xxx=yyy]			*/
				/* check exact equality */
				if (case_insensitive) {
					result = slim_ss_istreq_ss(value.s, value.len, attr_value.s, attr_value.len);
				} else {
					result = slim_ss_streq_ss(value.s, value.len, attr_value.s, attr_value.len);
				}
				break;
			case SLIM_CSS_PRECSEL_ATTR_DASHMATCH:	/* [xxx|=yyy]			*/
				/* check include (hyphen-separated prefix match) */
				if (case_insensitive) {
					result = slim_ss_iprefix_ss(attr_value.s, attr_value.len, value.s, value.len);
				} else {
					result = slim_ss_prefix_ss(attr_value.s, attr_value.len, value.s, value.len);
				}
				if (result) {
					/* attr_value.len >= value.len, because slim_ss_iprefix_ss() returns slim_true */
					result = (attr_value.len == value.len || attr_value.s[value.len] == SLIM_C('-'));
				}
				break;
#ifdef SLIM_CONFIG_CSS_LEVEL_3
			case SLIM_CSS_PRECSEL_ATTR_BEGINS:		/* [xxx^=yyy]			*/
				if (case_insensitive) {
					result = slim_ss_iprefix_ss(attr_value.s, attr_value.len, value.s, value.len);
				} else {
					result = slim_ss_prefix_ss(attr_value.s, attr_value.len, value.s, value.len);
				}
				break;
			case SLIM_CSS_PRECSEL_ATTR_ENDS:		/* [xxx$=yyy]			*/
				/* Ugh!: should consider i18n chars */
				if (attr_value.len >= value.len) {
					slim_int index = attr_value.len - value.len;
					if (case_insensitive) {
						result = slim_ss_istreq_ss(attr_value.s + index, attr_value.len - index, value.s, value.len);
					} else {
						result = slim_ss_streq_ss(attr_value.s + index, attr_value.len - index, value.s, value.len);
					}
				} else {
					result = slim_false;
				}
				break;
			case SLIM_CSS_PRECSEL_ATTR_CONTAINS:	/* [xxx*=yyy]			*/
				search_flag = SLIM_FLAG_NONE;
				if (case_insensitive) {
					search_flag |= SLIM_I18N_TEXTSEARCH_IGNORECASE;
				}
				TI18NPatternInfo_SetPatternStr(&in_dict->fPattern, value.s, value.len, in_cookie->fCharset, search_flag);
				result = CSSDict_IsMatchAttrValue(&in_dict->fPattern, attr_value.s, attr_value.len, in_cookie->fCharset);
				break;
#endif
			default:
				/* case SLIM_CSS_PRECSEL_ATTR: [xxx] only check attr existence */
				break;
			}
		}
	}

check_next_prec_sel_info:
	TCSSDict_UnlocateItem(in_dict, in_prec_sel_info_pix);
	if (!result) {
		/* rule doesn't match, finish checking */
		return slim_false;
	}
	if (next_prec_sel_info_pix == slim_pix_nil) {
		/* there is no rule, finish checking */
		return slim_true;
	}
	/* rule matches and there are other rules, continue checking */
	in_prec_sel_info_pix = next_prec_sel_info_pix;
	goto next_sel_info;
}

static slim_bool
TCSSDict_CheckSelectorPrecise(TCSSDict *in_dict, slim_pix in_prec_sel_pix,
							  TCSSSelectorCheckCookie *in_cookie)
{
	TPageOutline *outline = in_cookie->fOutline;
	TOutlineItem *item;
	TCSSRulePrecSel *prec_sel;
	slim_int combinator, backtrack_gen;
	slim_pix prec_sel_pix, next_prec_sel_pix, backtrack_outline_pix, backtrack_prec_sel_pix;
	slim_bool result, is_element;

	prec_sel_pix = in_prec_sel_pix;
	backtrack_outline_pix = backtrack_prec_sel_pix = slim_pix_nil;
	backtrack_gen = 0;

	for (;;) {
		/*
			check simple selector
				treat as element (same data field of element and form control element)
				and check selector precise id and attrs(classes)
		*/
		prec_sel = TCSSDict_LocateItem(in_dict, prec_sel_pix);
		in_cookie->fElement = TPageOutline_LocateItem(outline, in_cookie->fCurrentItemPix);
		next_prec_sel_pix = prec_sel->fNextPrecSel;
		if (prec_sel->fSelType == SLIM_CSS_SEL_TYPE_TK) {
			result = (prec_sel->fSelId.fTK == SLIM_CSS_SEL_ID_ASTER || prec_sel->fSelId.fTK == in_cookie->fElement->fNameID.fNameItem.u.TK)
				&& TCSSDict_CheckIdAttr(in_dict, prec_sel->fPrecSelInfo, in_cookie);
		} else {
			result = (prec_sel->fSelId.fFS == SLIM_CSS_SEL_NAME_ASTER)
				&& TCSSDict_CheckIdAttr(in_dict, prec_sel->fPrecSelInfo, in_cookie);
		}
		TPageOutline_UnlocateItem(outline, in_cookie->fCurrentItemPix);
		TCSSDict_UnlocateItem(in_dict, prec_sel_pix);

		if (result) {
			if (next_prec_sel_pix == slim_pix_nil) {
				/* no ascendant, parent siblings, go through */
				return slim_true;
			}

			/* check ascendant, parent, siblings */
			prec_sel_pix = next_prec_sel_pix;
			prec_sel = TCSSDict_LocateItem(in_dict, prec_sel_pix);
			combinator = prec_sel->fCombinator;
			TCSSDict_UnlocateItem(in_dict, prec_sel_pix);
			switch (combinator) {
			case SLIM_CSS_COMBINATOR_NONE:
				/* go on next sel_pix and check parent again */
				backtrack_outline_pix = TPageOutline_ParentItem(outline, in_cookie->fCurrentItemPix);
				backtrack_gen = in_cookie->fAncestors - 1;
				backtrack_prec_sel_pix = prec_sel_pix;
				in_cookie->fCurrentItemPix = backtrack_outline_pix;
				in_cookie->fAncestors = backtrack_gen;
				in_cookie->fSkipCheckClassID = slim_false;
				break;
			case SLIM_CSS_COMBINATOR_PARENT:
				in_cookie->fCurrentItemPix = TPageOutline_ParentItem(outline, in_cookie->fCurrentItemPix);
				in_cookie->fAncestors--;
				if (in_cookie->fCurrentItemPix == slim_pix_nil || in_cookie->fCurrentItemPix == in_cookie->fRootPix)
					result = slim_false;
				break;
			case SLIM_CSS_COMBINATOR_SIBLING:
				in_cookie->fCurrentItemPix = TPageOutline_PrevItem(outline, in_cookie->fCurrentItemPix);
				for (;;) {
					if (in_cookie->fCurrentItemPix == slim_pix_nil) {
						result = slim_false;
						break;
					}
					item = TPageOutline_LocateItem(outline, in_cookie->fCurrentItemPix);
					is_element = TOutlineItem_IsElement(item);
					TPageOutline_UnlocateItem(outline, in_cookie->fCurrentItemPix);
					if (is_element)
						break;
					in_cookie->fCurrentItemPix = TPageOutline_PrevItem(outline, in_cookie->fCurrentItemPix);
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				return slim_false;
			}
		}
		if (!result) {
			if (backtrack_outline_pix == slim_pix_nil) {
				/* direct, stop checking */
				return slim_false;
			}
			/* backtrack for nondeterministic matching */
			backtrack_outline_pix = TPageOutline_ParentItem(outline, backtrack_outline_pix);
			backtrack_gen = in_cookie->fAncestors - 1;
			in_cookie->fCurrentItemPix = backtrack_outline_pix;
			in_cookie->fAncestors = backtrack_gen;
			prec_sel_pix = backtrack_prec_sel_pix;
		}

		if (in_cookie->fCurrentItemPix == slim_pix_nil || in_cookie->fCurrentItemPix == in_cookie->fRootPix)
			return slim_false;
		in_cookie->fIDAttr = in_cookie->fClassAttr = slim_nil;
		in_cookie->fIDChecked = in_cookie->fClassChecked = slim_false;
		in_cookie->fClassHasSpace = slim_false;
	}
}

static slim_bool
TCSSDict_PreCheckSelectorPrecise(TCSSDict *in_dict, TCSSRuleSel *in_rule_sel, TCSSSelectorCheckCookie *in_cookie,
								 slim_bool *out_skip_check_direct_clsid)
{
	TCSSRulePrecSel *prec_sel;
	TCSSRulePrecSelInfo *prec_sel_info;
	TPageOutline *outline = in_cookie->fOutline;
	TOutlineItem *item;
	TOutlineGroupedElemList *list;
	slim_pix base_pix = in_cookie->fCurrentItemPix;
	slim_pix prec_sel_pix = in_rule_sel->fPrecSel, next_prec_sel_pix, prec_sel_info_pix, next_prec_sel_info_pix;
	slim_pix list_pix, info_pix;
	slim_bool find_info, skip_check_direct_clsid = slim_true;
	slim_int method = SLIM_OLGREL_FIND_SELF;
	slim_int gen = in_cookie->fAncestors;

	while (prec_sel_pix != slim_pix_nil) {
		prec_sel = TCSSDict_LocateItem(in_dict, prec_sel_pix);
		next_prec_sel_pix = prec_sel->fNextPrecSel;
		if (prec_sel_pix != in_rule_sel->fPrecSel) {
			switch (prec_sel->fCombinator) {
			case SLIM_CSS_COMBINATOR_NONE:		/* A   B */
				method = SLIM_OLGREL_FIND_ANCESTOR;
				break;
			case SLIM_CSS_COMBINATOR_PARENT:	/* A > B */
				if (method == SLIM_OLGREL_FIND_SELF) {
					base_pix = TPageOutline_ParentItem(outline, base_pix);
					if (base_pix == in_cookie->fRootPix || base_pix == slim_pix_nil) {
						goto combinator_failed;
					}
					gen--;
				} else {
					method = SLIM_OLGREL_FIND_ANCESTOR;
				}
				break;
			case SLIM_CSS_COMBINATOR_SIBLING:	/* A + B */
				if (method == SLIM_OLGREL_FIND_SELF) {
					for (;;) {
						base_pix = TPageOutline_PrevItem(outline, base_pix);
						if (base_pix == in_cookie->fRootPix || base_pix == slim_pix_nil) {
							goto combinator_failed;
						}
						item = TPageOutline_LocateItem(outline, base_pix);
						if (TOutlineItem_IsElement(item)) {
							TPageOutline_UnlocateItem(outline, base_pix);
							break;
						}
						/* skip text, comment, PI */
						TPageOutline_UnlocateItem(outline, base_pix);
					}
				} else {
					method = SLIM_OLGREL_FIND_ANY;
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				goto combinator_failed;
			}
		}
		if (prec_sel->fHasIDClass != SLIM_FLAG_NONE) {
			prec_sel_info_pix = prec_sel->fPrecSelInfo;
			if (in_cookie->fClassIDCaseInsensitive) {
				while (prec_sel_info_pix != slim_pix_nil) {
					prec_sel_info = TCSSDict_LocateItem(in_dict, prec_sel_info_pix);
					next_prec_sel_info_pix = prec_sel_info->fNextPrecSelInfo;
					switch (prec_sel_info->fType) {
					case SLIM_CSS_PRECSEL_ID:
						list_pix = TPageOutline_FindNamedElemCIListByFS(outline, prec_sel_info->fVal.fID.fIDFS);
						if (list_pix == slim_pix_nil)
							goto unmatch_found;
						if (method != SLIM_OLGREL_FIND_ANY) {
							info_pix = TPageOutline_FindGroupedElemInfo2(outline, list_pix, slim_false, 
								slim_pix_nil, base_pix, gen, method, SLIM_OLGREL_SRC_ID, SLIM_FLAG_NONE, slim_nil);
							if (info_pix == slim_pix_nil)
								goto unmatch_found;
						}
						break;
					case SLIM_CSS_PRECSEL_CLASS:
						list_pix = TPageOutline_FindClassedElemCIListByFS(outline, prec_sel_info->fVal.fClass.fClassFS);
						if (list_pix == slim_pix_nil)
							goto unmatch_found;
						if (method != SLIM_OLGREL_FIND_ANY) {
							list = TPageOutline_LocateItem(outline, list_pix);
							if (method == SLIM_OLGREL_FIND_ANCESTOR) {
								find_info = (list->fNumOfInfo <= in_cookie->fPreCheckIndirectSelPrecThreshold);
							} else {
								find_info = (list->fNumOfInfo <= in_cookie->fPreCheckDirectSelPrecThreshold);
								if (!find_info)
									skip_check_direct_clsid = slim_false;
							}
							TPageOutline_UnlocateItem(outline, list_pix);
							if (find_info) {
								info_pix = TPageOutline_FindGroupedElemInfo2(outline, list_pix, slim_false, 
									slim_pix_nil, base_pix, gen, method, SLIM_OLGREL_SRC_CLASS, SLIM_FLAG_NONE, slim_nil);
								if (info_pix == slim_pix_nil)
									goto unmatch_found;
							}
						}
						break;
					default:
						break;
					}
					TCSSDict_UnlocateItem(in_dict, prec_sel_info_pix);
					prec_sel_info_pix = next_prec_sel_info_pix;
				}
			} else {
				while (prec_sel_info_pix != slim_pix_nil) {
					prec_sel_info = TCSSDict_LocateItem(in_dict, prec_sel_info_pix);
					next_prec_sel_info_pix = prec_sel_info->fNextPrecSelInfo;
					switch (prec_sel_info->fType) {
					case SLIM_CSS_PRECSEL_ID:
						list_pix = TPageOutline_FindNamedElemCSListByFS(outline, prec_sel_info->fVal.fID.fIDFS);
						if (list_pix == slim_pix_nil)
							goto unmatch_found;
						if (method != SLIM_OLGREL_FIND_ANY) {
							info_pix = TPageOutline_FindGroupedElemInfo2(outline, list_pix, slim_true, 
								slim_pix_nil, base_pix, gen, method, SLIM_OLGREL_SRC_ID, SLIM_FLAG_NONE, slim_nil);
							if (info_pix == slim_pix_nil)
								goto unmatch_found;
						}
						break;
					case SLIM_CSS_PRECSEL_CLASS:
						list_pix = TPageOutline_FindClassedElemCSListByFS(outline, prec_sel_info->fVal.fClass.fClassFS);
						if (list_pix == slim_pix_nil)
							goto unmatch_found;
						if (method != SLIM_OLGREL_FIND_ANY) {
							list = TPageOutline_LocateItem(outline, list_pix);
							if (method == SLIM_OLGREL_FIND_ANCESTOR) {
								find_info = (list->fNumOfInfo <= in_cookie->fPreCheckIndirectSelPrecThreshold);
							} else {
								find_info = (list->fNumOfInfo <= in_cookie->fPreCheckDirectSelPrecThreshold);
								if (!find_info)
									skip_check_direct_clsid = slim_false;
							}
							TPageOutline_UnlocateItem(outline, list_pix);
							if (find_info) {
								info_pix = TPageOutline_FindGroupedElemInfo2(outline, list_pix, slim_true, 
									slim_pix_nil, base_pix, gen, method, SLIM_OLGREL_SRC_CLASS, SLIM_FLAG_NONE, slim_nil);
								if (info_pix == slim_pix_nil)
									goto unmatch_found;
							}
						}
						break;
					default:
						break;
					}
					TCSSDict_UnlocateItem(in_dict, prec_sel_info_pix);
					prec_sel_info_pix = next_prec_sel_info_pix;
				}
			}
		}
		TCSSDict_UnlocateItem(in_dict, prec_sel_pix);
		if (prec_sel_pix == in_rule_sel->fPrecSel && (in_rule_sel->fFlag & SLIM_CSS_RULESEL_SUBSEL_MASK) == SLIM_FLAG_NONE)
			break;
		prec_sel_pix = next_prec_sel_pix;
	}
	*out_skip_check_direct_clsid = skip_check_direct_clsid;
	return slim_true;

unmatch_found:
	TCSSDict_UnlocateItem(in_dict, prec_sel_info_pix);
combinator_failed:
	TCSSDict_UnlocateItem(in_dict, prec_sel_pix);
	return slim_false;
}

static slim_pix
TCSSDict_PreCheckSelector(TCSSDict *in_dict, TCSSSelectorId *in_id)
{
	TCSSRuleEntry entry;
	slim_int hash;
	
	entry.fSelId = *in_id;
	entry.fSelType = SLIM_CSS_SEL_TYPE_TK;
	return TCSSHash_Find(&in_dict->fRuleHash, &entry, &hash);
}

static slim_bool
TCSSDict_CheckSelector(TCSSDict *in_dict, slim_pix in_entry_pix,
					   TCSSSelectorCheckCookie *in_cookie, TCSSStyleCascadeResolver *in_resolver)
{
	TCSSRuleEntry *entry;
	TCSSRuleSel *rule_sel;
	TCSSRuleDeclList *list;
	TCSSSelectorCheckCookie cookie;
	slim_split_ss ss[2];
	slim_pix sel_pix, next_sel_pix, decl_list_pix, next_decl_list_pix, decl_pix;
	slim_int pseudo, specificity;
	slim_bool matched, skip_check_direct_clsid;
	slim_split_ss *id_attr, *class_attr;
	slim_int id_hash, class_hash, pedigree, ancestors;
	TPageOutline *outline;
	slim_pix current_item_pix;
	slim_bool class_has_space, copied;

	/* find rule entry */
	entry = TCSSDict_LocateItem(in_dict, in_entry_pix);
	sel_pix = entry->fSel;
	TCSSDict_UnlocateItem(in_dict, in_entry_pix);
	if (in_cookie->fIDAttr != slim_nil && !in_cookie->fIDChecked) {
		in_cookie->fIDChecked = slim_true;
		in_cookie->fIDHash = SLIM_CSS_RULESEL_ID_HASH(slim_ss_ihash(in_cookie->fIDAttr->s, in_cookie->fIDAttr->len));
	}
	if (in_cookie->fClassAttr != slim_nil && !in_cookie->fClassChecked) {
		in_cookie->fClassChecked = slim_true;
		if (in_cookie->fClassHasSpace) {
			ss[0] = *in_cookie->fClassAttr;
			while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_SPACE)) {
				in_cookie->fClassHash |= SLIM_CSS_RULESEL_CLASS_HASH(slim_ss_ihash(ss[1].s, ss[1].len));
			}
		} else {
			in_cookie->fClassHash = SLIM_CSS_RULESEL_CLASS_HASH(slim_ss_ihash(in_cookie->fClassAttr->s, in_cookie->fClassAttr->len));
		}
	}
	if (sel_pix == slim_pix_nil) {
		return slim_true;
	}
	id_attr = in_cookie->fIDAttr;
	class_attr = in_cookie->fClassAttr;
	id_hash = in_cookie->fIDHash;
	class_hash = in_cookie->fClassHash;
	pedigree = in_cookie->fPedigree;
	outline = in_cookie->fOutline;
	current_item_pix = in_cookie->fCurrentItemPix;
	ancestors = in_cookie->fAncestors;
	class_has_space = in_cookie->fClassHasSpace;
	copied = slim_false;
	while (sel_pix != slim_pix_nil) {
		rule_sel = TCSSDict_LocateItem(in_dict, sel_pix);
		next_sel_pix = rule_sel->fNextSel;
		if (
			(!(rule_sel->fFlag & SLIM_CSS_RULESEL_SBJ_ID)
			 || (id_attr && (rule_sel->fHashFlag & SLIM_CSS_RULESEL_ID_HASH_MASK) == id_hash))
			&&
			(!(rule_sel->fFlag & SLIM_CSS_RULESEL_SBJ_CLASS)
			 || (class_attr && (rule_sel->fHashFlag & SLIM_CSS_RULESEL_CLASS_HASH_MASK) == (rule_sel->fHashFlag & class_hash)))
			&&
			((rule_sel->fPedigree == 0) || ((rule_sel->fPedigree & pedigree) != 0))
			) {
			if ((rule_sel->fFlag & (SLIM_CSS_RULESEL_SBJ_MASK | SLIM_CSS_RULESEL_SUBSEL_MASK)) == SLIM_FLAG_NONE) {
				if (!copied) {
					slim_memcpy(&cookie, in_cookie, sizeof(TCSSSelectorCheckCookie));
					copied = slim_true;
				} else {
					cookie.fCurrentItemPix = current_item_pix;
					cookie.fAncestors = ancestors;
					/* in_cookie->fSkipCheckClassID */
					cookie.fIDAttr = id_attr;
					cookie.fClassAttr = class_attr;
					cookie.fIDChecked = slim_true;
					cookie.fClassChecked = slim_true;
					cookie.fClassHasSpace = class_has_space;
				}
				cookie.fSkipCheckClassID = slim_false; /* for safety */
				matched = TCSSDict_CheckSelectorPrecise(in_dict, rule_sel->fPrecSel, &cookie);
			} else if (TCSSDict_PreCheckSelectorPrecise(in_dict, rule_sel, in_cookie, &skip_check_direct_clsid)) {
				if (!copied) {
					slim_memcpy(&cookie, in_cookie, sizeof(TCSSSelectorCheckCookie));
					copied = slim_true;
				} else {
					cookie.fCurrentItemPix = current_item_pix;
					cookie.fAncestors = ancestors;
					/* in_cookie->fSkipCheckClassID */
					cookie.fIDAttr = id_attr;
					cookie.fClassAttr = class_attr;
					cookie.fIDChecked = slim_true;
					cookie.fClassChecked = slim_true;
					cookie.fClassHasSpace = class_has_space;
				}
				cookie.fSkipCheckClassID = skip_check_direct_clsid;
				matched = TCSSDict_CheckSelectorPrecise(in_dict, rule_sel->fPrecSel, &cookie);
			} else {
				TCSSDict_UnlocateItem(in_dict, sel_pix);
				sel_pix = next_sel_pix;
				continue;
			}
			if (matched) {
				decl_list_pix = rule_sel->fDeclList;
				pseudo = rule_sel->fPseudo;
				specificity = rule_sel->fSpecificity;
				TCSSDict_UnlocateItem(in_dict, sel_pix);
				while (decl_list_pix != slim_pix_nil) {
					list = TCSSDict_LocateItem(in_dict, decl_list_pix);
					decl_pix = list->fFirstDecl;
					next_decl_list_pix = list->fNextDeclList;
					TCSSDict_UnlocateItem(in_dict, decl_list_pix);
					if (!TCSSStyleCascadeResolver_OverWrite(in_resolver, decl_pix,
						pseudo, specificity, outline, current_item_pix)) {
						return slim_false;
					}
					decl_list_pix = next_decl_list_pix;
				}
			} else {
				TCSSDict_UnlocateItem(in_dict, sel_pix);
			}
		} else {
			TCSSDict_UnlocateItem(in_dict, sel_pix);
		}
		sel_pix = next_sel_pix;
	}
	return slim_true;
}

slim_bool
TCSSParser_RegisterStyleAttr(TCSSParser *iself, TURLString in_base_url, TOutlineItem_Element *in_element, slim_char *in_s,
							 slim_pix in_attr_pix, slim_pix *out_attr_pix)
{
	slim_split_ss ss;
	slim_pix tmp_attr_pix, first_decl_pix = slim_pix_nil, last_decl_pix = slim_pix_nil;
	TString str;
	slim_int chset, len;
	TBrowserPane *pane = iself->fDepot->fPane;
	slim_bool found;
	TPageOutline *outline;
	slim_int value_off, value_len;
	slim_int def_specificity, def_pseudo;
	slim_char *s;

	SLIM_INT_UNINITIALIZE(value_off);
	SLIM_INT_UNINITIALIZE(value_len);

	*out_attr_pix = slim_pix_nil;
	if (in_attr_pix == slim_pix_nil)
		return slim_true;
	iself->fBaseURL = in_base_url;
	/* check style = attributes as specificity 1, 0, 0 */
		
	/* find style attribute, set fSS for parsing */
	outline = TPageDepot_PageOutline(iself->fDepot);
	tmp_attr_pix = in_attr_pix;
	found = TPageOutline_FindSpecialAttribute(outline, SLIM_MLAT_FLAG_STYLE,
		&in_element->fNameID, &tmp_attr_pix, &value_off, &value_len,
		slim_nil, slim_nil);
	if (found) {
		chset = TPageOutline_ContentStringCharSet(outline);
		str = slim_www_make_html_cdata_string(in_s + value_off, value_len, pane, chset, chset, SLIM_CDATAFMT_CASE_STYLE);
		if (str == slim_nil)
			return slim_false;
		s = TString_Lock(str);
		SLIM_SPLIT_SS_SET(ss, s, slim_strlen(s));

		/* if style attribute is found, create rule decl entry */
		def_specificity = SLIM_CSS_SPECIFICITY_NONE;
		def_pseudo = SLIM_CSS_PSEUDO_NONE;
		/* mark as style attribute */
		iself->fType = SLIM_CSS_STYLE_TYPE_STYLEATTR;
		CSSParser_SetTypeSpecificity(&def_specificity, SLIM_CSS_STYLE_TYPE_STYLEATTR);
		iself->fCurSpecificity = def_specificity;
		iself->fCurPseudo = def_pseudo;
		iself->fSS = ss;
		iself->fCharset = chset;
		while (TCSSParser_TokenContinue(iself)) {
			/* allow no declaration */
			if (TCSSParser_TokenCheckChar(iself, SLIM_C('"')))
				break;
			/* allow just ';' */
			if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(';')))
				continue;
			if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('}')))
				continue;
				
			/*
			  inline style grammer
			   <p style="color: #090; line-height: 1.2">...</p>
			   <p style=":first-letter {color: #900}">...</p>
			   <a style="{color: #900} :link {background: #ff0}">...</a>
			*/
			/* Ugh!: there is no specification of second and third example */
			len = iself->fSS.len;
			if (TCSSParser_TokenCheckChar(iself, SLIM_C('{'))) {
				/* declaration list */
				TCSSParser_ParseDeclarationList(iself, &first_decl_pix, &last_decl_pix);
				/* reset specificity and pseudo */
				iself->fCurSpecificity = def_specificity;
				iself->fCurPseudo = def_pseudo;
			} else if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':'))) {
				/* set pseudo flag, and inc specificty */
				TCSSPseudoInfo *pseudo_id = TCSSParser_TokenPseudoInfo(iself);
				if (pseudo_id) {
					CSSParser_IncSpecificity(&iself->fCurSpecificity, 0, 1, 0);
					CSSParser_SetPseudo(iself->fCurPseudo, pseudo_id->fBase.fID);
				}
			} else if (TCSSParser_ParseDeclaration(iself, &first_decl_pix, &last_decl_pix)) {
				continue;
			}
			if (len == iself->fSS.len) {
				TCSSParser_Shift1(iself);
			}
		}
		TString_Unlock(str);
		TString_Delete(str);
		iself->fSS.s = slim_nil;
		iself->fSS.len = 0;
#ifdef SLIM_CONFIG_CSS_DEBUG
		{
			slim_split_ss debug_ss;
			if(TOutlineNameID_Lock(&in_element->fNameID, slim_true, &debug_ss)){
				SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_STYLEATTR, debug_ss.s, first_decl_pix);
				TOutlineNameID_Unlock(&in_element->fNameID, slim_true);
			}
		}
#endif
	}
	*out_attr_pix = first_decl_pix;
	return slim_true;
}
	
/* API */
   
slim_bool
TCSSParser_LookUp(TCSSParser *iself, TPageOutline *in_outline, TURLString in_base_url, slim_pix in_pix,
				  slim_pix in_attr_pix, slim_pix *out_entry_pix)
{
	TCSSDict *dict = &iself->fDict;
	TOutlineItem_Element *element, *parent;
	TCSSSelectorId id;
	TCSSStyleCascadeResolver resolver;
	slim_pix style_attr_pix, tmp_attr_pix, entry_pix = slim_pix_nil;
	slim_pix universal_entry_pix, tagname_entry_pix, pix;
	TCSSSelectorCheckCookie cookie;
	slim_int serial_no, attr_flag, off = 0;
	slim_split_ss id_ss, class_ss;
	slim_char *s;
	slim_bool ok = slim_true;
	
	SLIM_ENTER(TCSSParser_LookUp);

	*out_entry_pix = slim_pix_nil;
	
	/* initialize table and style */
	TCSSStyleCascadeResolver_Initialize(&resolver, dict, slim_false);

	/* lock item and content string */
	cookie.fOutline = in_outline;
	cookie.fRootPix = TPageOutline_Root(in_outline);
	cookie.fCurrentItemPix = cookie.fSubjectItemPix = in_pix;
	cookie.fElement = element = TPageOutline_LockItem(in_outline, in_pix);
	cookie.fS = s = TPageOutline_LockContentString(in_outline, 0);
	if (dict->fToken != slim_nil) {
		cookie.fToken = slim_vhandle_lock(dict->fToken);
	} else {
		cookie.fToken = slim_nil;
	}
	cookie.fClassIDCaseInsensitive = (iself->fRecovery & SLIM_CSS_RECOVERY_SELCASE);

	/* pre check and prepare selector check cookie info */
	id.fFS = SLIM_CSS_SEL_NAME_ASTER;
	universal_entry_pix = TCSSDict_PreCheckSelector(dict, &id);
	id.fTK = element->fNameID.fNameItem.u.TK;
	tagname_entry_pix = TCSSDict_PreCheckSelector(dict, &id);
	if (universal_entry_pix == slim_pix_nil && tagname_entry_pix == slim_pix_nil)
		goto style_attr;
	
	cookie.fIDAttr = cookie.fClassAttr = slim_nil;
	cookie.fIDHash = cookie.fClassHash = 0;
	cookie.fIDChecked = cookie.fClassChecked = slim_false;
	cookie.fClassHasSpace = slim_false;
	tmp_attr_pix = element->fAttrPix;
	if (TPageOutline_FindSpecialAttribute(in_outline, SLIM_MLAT_FLAG_ID,
		&element->fNameID, &tmp_attr_pix, &off, &id_ss.len, slim_nil, slim_nil)) {
		id_ss.s = s + off;
		slim_ss_zapwhite(&id_ss.s, &id_ss.len);
		cookie.fIDAttr = &id_ss;
	}
	tmp_attr_pix = element->fAttrPix;
	if (TPageOutline_FindSpecialAttribute(in_outline, SLIM_MLAT_FLAG_CLASS,
		&element->fNameID, &tmp_attr_pix, &off, &class_ss.len, slim_nil, &attr_flag)) {
		class_ss.s = s + off;
		slim_ss_zapwhite(&class_ss.s, &class_ss.len);
		cookie.fClassAttr = &class_ss;
		if (attr_flag & SLIM_MLAT_FLAG_MULTICLASS)
			cookie.fClassHasSpace = slim_true;
	}
	cookie.fPedigree = SLIM_CSS_PEDIGREE_NONE;
	cookie.fAncestors = 0;
	if (TCSSDict_HasCascade(dict)) {
		pix = TPageOutline_ParentItem(in_outline, in_pix);
		while (pix != slim_pix_nil && pix != cookie.fRootPix) {
			parent = TPageOutline_LocateItem(in_outline, pix);
			id.fTK = parent->fNameID.fNameItem.u.TK;
			cookie.fPedigree |= SLIM_CSS_PEDIGREE_FROM_ID(id, SLIM_CSS_SEL_TYPE_TK);
			cookie.fAncestors++;
			TPageOutline_UnlocateItem(in_outline, pix);
			pix = TPageOutline_ParentItem(in_outline, pix);
		}
	} else if (TCSSDict_HasIDClass(dict)) {
		pix = TPageOutline_ParentItem(in_outline, in_pix);
		while (pix != slim_pix_nil && pix != cookie.fRootPix) {
			cookie.fAncestors++;
			pix = TPageOutline_ParentItem(in_outline, pix);
		}
	}
	cookie.fPreCheckDirectSelPrecThreshold = iself->fClass->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_DIRECT_CONST];
	cookie.fPreCheckIndirectSelPrecThreshold = cookie.fAncestors
		* iself->fClass->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_INDIRECT_NUMER]
		/ iself->fClass->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_INDIRECT_DENOM]
		+ iself->fClass->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_INDIRECT_CONST];

	cookie.fCharset = iself->fCharset;

	/* * selector rule */
	if (universal_entry_pix != slim_pix_nil) {
		ok = ok && TCSSDict_CheckSelector(dict, universal_entry_pix, &cookie, &resolver);
	}
	
	/* specified selector rule */
	if (tagname_entry_pix != slim_pix_nil) {
		ok = ok && TCSSDict_CheckSelector(dict, tagname_entry_pix, &cookie, &resolver);
	}

	/* register style attribute. if style attr is disabled do nothing */
 style_attr:
	if (!ok || (iself->fDepot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) ||
		(TBrowserPane_CSSDisables(TPageDepot_Pane(iself->fDepot)) & SLIM_DEPOT_DISABLE_CSS_STYLEATTR)) {
		style_attr_pix = slim_pix_nil;
	} else {
		serial_no = iself->fSerialNo;
		ok = TCSSParser_RegisterStyleAttr(iself, in_base_url, element, s, in_attr_pix, &style_attr_pix);
		iself->fSerialNo = serial_no;
	}
	/* overwrite by style attribute rule (always matches and pseudo is none) */
	ok = ok && TCSSStyleCascadeResolver_OverWrite(&resolver, style_attr_pix, SLIM_CSS_PSEUDO_NONE, -1, in_outline, in_pix);

	/* unlock item and content string */
	if (dict->fToken != slim_nil) {
		slim_vhandle_unlock(dict->fToken);
	}
	TPageOutline_UnlockContentString(in_outline);
	TPageOutline_UnlockItem(in_outline, in_pix);

	if (ok) {
		TCSSStyleCascadeResolver_Sort(&resolver);
		ok = TCSSStyleCascadeResolver_MakeEntry(&resolver, dict, &entry_pix);
	}
	TCSSStyleCascadeResolver_Finalize(&resolver);
	TCSSDict_DeleteDecl(dict, style_attr_pix);
	if (!ok)
		return slim_false;

#ifdef SLIM_CONFIG_CSS_DEBUG
	element = TPageOutline_LockItem(in_outline, in_pix);
	{
		slim_split_ss ss;
		if (TOutlineNameID_Lock(&element->fNameID, slim_true, &ss)) {
			SLIM_CSS_DP(iself, ("LookUpResult tag = %s pix = %x", ss.s, entry_pix));
			TOutlineNameID_Unlock(&element->fNameID, slim_true);
		}
	}
	TPageOutline_UnlockItem(in_outline, in_pix);
#endif /* SLIM_CONFIG_CSS_DEBUG */

	*out_entry_pix = entry_pix;
	return slim_true;
}

static void
TCSSStyleCascadeResolver_ImportFromEntryWithoutStyleAttr(TCSSStyleCascadeResolver *self, TCSSStyleEntry *in_entry)
{
	TCSSStyleEntryItem *entry_item;
	TCSSStyleCascade *cascade;
	TCSSStyleCascadeItem *item;
	slim_int *next_idx_table, idx, last_idx, i, name;
	TCSSRuleValue *value;

	cascade = self->fCascade;
	next_idx_table = self->fNextIndexTable;

	for (i = 0; i < in_entry->fItems; i++) {
		entry_item = &in_entry->fItem[i];
		if (SLIM_CSS_SPECIFICITY_TYPE(entry_item->fSpecificity) == SLIM_CSS_STYLE_TYPE_STYLEATTR)
			continue;

		value = TCSSDict_LocateItem(self->fDict, entry_item->fValuePix);
		name = value->fTuple.uObject.fName;
		TCSSDict_UnlocateItem(self->fDict, entry_item->fValuePix);

		idx = self->fStartIndex[name];
		last_idx = -1;
		while (idx >= 0) {
			last_idx = idx;
			item = &cascade->fItem[idx];
			if (item->fPseudo == entry_item->fPseudo) {
				if ((item->fSpecificity < entry_item->fSpecificity) ||
					((item->fSpecificity == entry_item->fSpecificity) &&
					 (item->fSerialNo < i))) {
					cascade->fItem[idx].fValuePix = entry_item->fValuePix;
					cascade->fItem[idx].fPseudo = entry_item->fPseudo;
					cascade->fItem[idx].fSpecificity = entry_item->fSpecificity;
					cascade->fItem[idx].fSerialNo = i;
				}
				break;
			}
			idx = next_idx_table[idx];
		}
		if (idx < 0) {
			if (cascade->fItems >= self->fDict->fMaxStyleEntryItems) {
				/* array is full, skip other rules */
				return;
			}
			cascade->fItem[cascade->fItems].fValuePix = entry_item->fValuePix;
			cascade->fItem[cascade->fItems].fPseudo = entry_item->fPseudo;
			cascade->fItem[cascade->fItems].fSpecificity = entry_item->fSpecificity;
			cascade->fItem[cascade->fItems].fSerialNo = i;
			if (last_idx >= 0) {
				next_idx_table[last_idx] = cascade->fItems;
			} else {
				SLIM_ASSERT(self->fStartIndex[name] < 0);
				self->fStartIndex[name] = cascade->fItems;
			}
			next_idx_table[cascade->fItems] = -1;
			cascade->fItems++;
			cascade->fPseudoAccumulator |= entry_item->fPseudo;
		}
	}
}

static void
TCSSStyleCascadeResolver_ImportFromResolver(TCSSStyleCascadeResolver *self, TCSSStyleCascadeResolver *in_resolver)
{
	TCSSStyleCascade *cascade;
	TCSSStyleCascadeItem *item, *src_item;
	slim_int *next_idx_table, idx, last_idx, i, name;
	TCSSRuleValue *value;

	SLIM_ASSERT(self != in_resolver);
	SLIM_ASSERT(self->fDict == in_resolver->fDict);
	cascade = self->fCascade;
	next_idx_table = self->fNextIndexTable;

	if (in_resolver->fCascade == slim_nil)
		return;

	for (i = 0; i < in_resolver->fCascade->fItems; i++) {
		src_item = &in_resolver->fCascade->fItem[i];
		if (src_item->fValuePix == slim_pix_nil)
			continue;

		value = TCSSDict_LocateItem(in_resolver->fDict, src_item->fValuePix);
		name = value->fTuple.uObject.fName;
		TCSSDict_UnlocateItem(in_resolver->fDict, src_item->fValuePix);

		idx = self->fStartIndex[name];
		last_idx = -1;
		while (idx >= 0) {
			last_idx = idx;
			item = &cascade->fItem[idx];
			if (item->fPseudo == src_item->fPseudo) {
				if ((item->fSpecificity < src_item->fSpecificity) ||
					((item->fSpecificity == src_item->fSpecificity) &&
					 (item->fSerialNo < src_item->fSerialNo))) {
					cascade->fItem[idx].fValuePix = src_item->fValuePix;
					cascade->fItem[idx].fPseudo = src_item->fPseudo;
					cascade->fItem[idx].fSpecificity = src_item->fSpecificity;
					cascade->fItem[idx].fSerialNo = src_item->fSerialNo;
				}
				break;
			}
			idx = next_idx_table[idx];
		}
		if (idx < 0) {
			if (cascade->fItems >= self->fDict->fMaxStyleEntryItems) {
				/* array is full, skip other rules */
				return;
			}
			cascade->fItem[cascade->fItems].fValuePix = src_item->fValuePix;
			cascade->fItem[cascade->fItems].fPseudo = src_item->fPseudo;
			cascade->fItem[cascade->fItems].fSpecificity = src_item->fSpecificity;
			cascade->fItem[cascade->fItems].fSerialNo = src_item->fSerialNo;
			if (last_idx >= 0) {
				next_idx_table[last_idx] = cascade->fItems;
			} else {
				SLIM_ASSERT(self->fStartIndex[name] < 0);
				self->fStartIndex[name] = cascade->fItems;
			}
			next_idx_table[cascade->fItems] = -1;
			cascade->fItems++;
			cascade->fPseudoAccumulator |= src_item->fPseudo;
		}
	}
}

void
TCSSDict_IncLookupEntry(TCSSDict *in_dict, slim_pix in_style_pix)
{
	TCSSStyleEntry *entry;

	SLIM_ASSERT(in_dict != slim_nil && in_style_pix != slim_pix_nil && in_style_pix != in_dict->fDummyEntry);
	entry = TCSSDict_LocateItem(in_dict, in_style_pix);
	entry->fCounter++;
	TCSSDict_UnlocateItem(in_dict, in_style_pix);
}

void
TCSSDict_ReduceLookupEntry(TCSSDict *in_dict, slim_pix in_style_pix)
{
	TCSSStyleEntry *entry;
	slim_int i;
	slim_pix value_pix;

	SLIM_ASSERT(in_dict != slim_nil && in_style_pix != slim_pix_nil && in_style_pix != in_dict->fDummyEntry);
	entry = TCSSDict_LocateItem(in_dict, in_style_pix);
	entry->fCounter--;
	if (entry->fCounter == 0) {
		for (i = 0; i < entry->fItems; i++) {
			value_pix = entry->fItem[i].fValuePix;
			TCSSDict_ReduceValueCounter(in_dict, value_pix);
		}
		TCSSDict_UnlocateItem(in_dict, in_style_pix);
		TCSSHash_Remove(&in_dict->fLookUpHash, in_style_pix);
		TCSSDict_Remove(in_dict, in_style_pix);
	} else {
		TCSSDict_UnlocateItem(in_dict, in_style_pix);
	}
}

slim_bool
TCSSParser_LookUpByStyleAttrUpdate(TCSSParser *iself, TCSSStyleCascadeResolver *in_resolver, slim_pix *inout_entry_pix)
{
	TCSSDict *dict = &iself->fDict;
	TCSSStyleEntry *entry;
	TCSSStyleCascadeResolver resolver;
	slim_bool ok = slim_true;

	TCSSStyleCascadeResolver_Initialize(&resolver, dict, slim_false);
	TCSSStyleCascadeResolver_Prepare(&resolver);
	if (*inout_entry_pix != slim_pix_nil && *inout_entry_pix != dict->fDummyEntry) {
		entry = TCSSDict_LocateItem(dict, *inout_entry_pix);
		TCSSStyleCascadeResolver_ImportFromEntryWithoutStyleAttr(&resolver, entry);
		TCSSDict_UnlocateItem(dict, *inout_entry_pix);
	}
	if (!(iself->fDepot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) &&
		!(TBrowserPane_CSSDisables(TPageDepot_Pane(iself->fDepot)) & SLIM_DEPOT_DISABLE_CSS_STYLEATTR)) {
		TCSSStyleCascadeResolver_ImportFromResolver(&resolver, in_resolver);
	}
	TCSSStyleCascadeResolver_Sort(&resolver);
	ok = TCSSStyleCascadeResolver_MakeEntry(&resolver, dict, inout_entry_pix);
	TCSSStyleCascadeResolver_Finalize(&resolver);
	return ok;
}

slim_bool
TCSSParser_BeginLookUpCookie(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_bitpattern, TCSSLookUpCookie *in_cookie)
{
	in_cookie->fVarBag = &iself->fDict.fVarBag;
	in_cookie->fPseudoBitPattern = in_pseudo_bitpattern;
	/* Structural pseudo-classes are processed when look up */
	CSSParser_SetPseudo(in_cookie->fPseudoBitPattern, SLIM_TKID_CSSPD_first_child);
	CSSParser_SetPseudo(in_cookie->fPseudoBitPattern, SLIM_TKID_CSSPD_lang);
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	CSSParser_SetPseudo(in_cookie->fPseudoBitPattern, SLIM_TKID_CSSPD_root);
	CSSParser_SetPseudo(in_cookie->fPseudoBitPattern, SLIM_TKID_CSSPD_last_child);
	CSSParser_SetPseudo(in_cookie->fPseudoBitPattern, SLIM_TKID_CSSPD_only_child);
	CSSParser_SetPseudo(in_cookie->fPseudoBitPattern, SLIM_TKID_CSSPD_empty);
#endif
	SLIM_ASSERT(in_pix);
	in_cookie->fEntryPix = in_pix;
	in_cookie->fLockedEntry = TCSSDictVarBag_LockItem(in_cookie->fVarBag, in_cookie->fEntryPix);
	in_cookie->fCurIndex = -1;
	in_cookie->fCurValuePix = slim_pix_nil;
	in_cookie->fCurValueSpecificity = SLIM_CSS_SPECIFICITY_NONE;
	slim_memset(&in_cookie->fSpecificity, 0, sizeof(slim_int)*SLIM_STYLE_NAMES);
	return slim_true;
}

void
TCSSParser_EndLookUpCookie(TCSSParser *iself, TCSSLookUpCookie *in_cookie)
{
	TCSSDictVarBag_UnlockItem(in_cookie->fVarBag, in_cookie->fEntryPix);
}

slim_bool
TCSSParser_ContainPseudoBit(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_bit)
{
	TCSSStyleEntry *entry;
	slim_bool result = slim_false;
	slim_int i = 0;

	entry = TCSSDictVarBag_LocateItem(&iself->fDict.fVarBag, in_pix);
	while (!result && (i < entry->fItems)) {
		result = ((entry->fItem[i++].fPseudo & in_pseudo_bit) == in_pseudo_bit);
	}
	TCSSDictVarBag_UnlocateItem(&iself->fDict.fVarBag, in_pix);
	return result;
}

/* Ugh!: you may delete the above funtion but for safety... */
static slim_bool
TCSSParser_ContainPseudoBit2(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_bit)
{
	TCSSStyleEntry *entry;
	slim_bool result;

	entry = TCSSDictVarBag_LocateItem(&iself->fDict.fVarBag, in_pix);
	result = (entry->fPseudoAccumulator & in_pseudo_bit) != 0;
	TCSSDictVarBag_UnlocateItem(&iself->fDict.fVarBag, in_pix);
	return result;
}

slim_bool
TCSSParser_ContainPseudo(TCSSParser *iself, slim_pix in_pix, slim_int in_pseudo_id)
{
	slim_int flag;

	if (in_pix && in_pix != iself->fDict.fDummyEntry) {
		flag = SLIM_CSS_PSEUDO_NONE;
		CSSParser_SetPseudo(flag, in_pseudo_id);
		return TCSSParser_ContainPseudoBit2(iself, in_pix, flag);
	}
	return slim_false;
}

static slim_bool
TCSSLookUpCookie_NextIndex(TCSSLookUpCookie *iself)
{
	slim_int index;
	slim_bool result, before, after, prematch;

	result = slim_false;
	before = (iself->fPseudoBitPattern & (1 << SLIM_TKID_CSSPD_before)) != SLIM_FLAG_NONE;
	after = (iself->fPseudoBitPattern & (1 << SLIM_TKID_CSSPD_after)) != SLIM_FLAG_NONE;
	SLIM_ASSERT(!(before && after));
	for (;;) {
		index = ++iself->fCurIndex;
		if (index < iself->fLockedEntry->fItems) {
			/* check coverage */
			if (before)
				prematch = (iself->fLockedEntry->fItem[index].fPseudo & (1 << SLIM_TKID_CSSPD_before)) != SLIM_FLAG_NONE;
			else if (after)
				prematch = (iself->fLockedEntry->fItem[index].fPseudo & (1 << SLIM_TKID_CSSPD_after)) != SLIM_FLAG_NONE;
			else
				prematch = slim_true;
			if (prematch && (iself->fLockedEntry->fItem[index].fPseudo & iself->fPseudoBitPattern)
					== iself->fLockedEntry->fItem[index].fPseudo) {
				iself->fCurValuePix = iself->fLockedEntry->fItem[index].fValuePix;
				iself->fCurValueSpecificity = iself->fLockedEntry->fItem[index].fSpecificity;
				result = slim_true;
				break;
			}
		} else {
			break;
		}
	}
	return result;
}

TStyleTuple_Object*
TCSSLookUpCookie_LockLocateNextX(TCSSLookUpCookie *iself, slim_bool in_lock, slim_int in_type)
{
	TCSSRuleValue * volatile value;
	slim_bool selected;
 next:
	if (!TCSSLookUpCookie_NextIndex(iself))
		return slim_nil;
	if(in_lock)
		value = TCSSDictVarBag_LockItem(iself->fVarBag, iself->fCurValuePix);
	else
		value = TCSSDictVarBag_LocateItem(iself->fVarBag, iself->fCurValuePix);

	if(in_type < 0)
		selected = slim_true;
	else
		selected = (SLIM_CSS_SPECIFICITY_TYPE(iself->fCurValueSpecificity) == in_type);

	if(selected){
		selected = slim_false;
		if(0 <= value->fTuple.uObject.fName && value->fTuple.uObject.fName < SLIM_STYLE_NAMES
		   && iself->fCurValueSpecificity >= iself->fSpecificity[value->fTuple.uObject.fName] ){
			iself->fSpecificity[value->fTuple.uObject.fName] = iself->fCurValueSpecificity;
			selected = slim_true;
		}
	}

	if(selected)
		return (TStyleTuple_Object*)&value->fTuple;
	else{
		if(in_lock)
			TCSSDictVarBag_UnlockItem(iself->fVarBag, iself->fCurValuePix);
		else
			TCSSDictVarBag_UnlocateItem(iself->fVarBag, iself->fCurValuePix);
		goto next;
	}
}

TStyleTuple*
TCSSLookUpCookie_LocateNextByOrder(TCSSLookUpCookie *iself, slim_int in_order1, slim_int in_order2,
	slim_int *out_type)
{
	TCSSRuleValue * volatile value;
	slim_bool selected;
	slim_int order;

	while(TCSSLookUpCookie_NextIndex(iself)){
		value = TCSSDictVarBag_LocateItem(iself->fVarBag, iself->fCurValuePix);

		order = SLIM_CSS_SPECIFICITY_CASORDER(iself->fCurValueSpecificity);
		selected = (in_order1 <= order) && (order <= in_order2);
		if(selected){
			if(0 <= value->fTuple.uObject.fName && value->fTuple.uObject.fName < SLIM_STYLE_NAMES
			   && iself->fCurValueSpecificity >= iself->fSpecificity[value->fTuple.uObject.fName] ){
				iself->fSpecificity[value->fTuple.uObject.fName] = iself->fCurValueSpecificity;
				*out_type = SLIM_CSS_SPECIFICITY_TYPE(iself->fCurValueSpecificity);
				return &value->fTuple;
			}
		}
		TCSSDictVarBag_UnlocateItem(iself->fVarBag, iself->fCurValuePix);
	}
	return slim_nil;
}

void
TCSSLookUpCookie_Unlock(TCSSLookUpCookie *iself)
{
	TCSSDictVarBag_UnlockItem(iself->fVarBag, iself->fCurValuePix);
}

void
TCSSLookUpCookie_Unlocate(TCSSLookUpCookie *iself)
{
	TCSSDictVarBag_UnlocateItem(iself->fVarBag, iself->fCurValuePix);
}
