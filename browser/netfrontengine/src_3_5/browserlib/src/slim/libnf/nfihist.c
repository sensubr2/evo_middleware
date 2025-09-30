/*
	nfihist.c - TInputHistory Implementation
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* Ugh!  This module is still in testing phase. */

#include <slim/libcore.h>
#include <slim/libnf.h>

#define TINPUTHISTORY_PROFILE_SECTION		SLIM_T("InputHistory")
#define	TINPUTHISTORY_PROFILE_KEY_KEYNAME	SLIM_T("KeyName")

/* functions */
static int
Xslim_strcmp(slim_char *in_s1, slim_char *in_s2)
{
	slim_int c1, c2;
	slim_char *p, *q;

	p = in_s1;
	q = in_s2;
	for (;;) {
		c1 = *p++;
		c2 = *q++;

		if (c1 == c2) {
			if (c1 == SLIM_C('\0'))
				return 0;
		} else
			return c1 - c2;
	}
}

/* hash functions */
slim_opaque
InputHistoryKey_GetHashKey(void *in_item)
{
	return (slim_opaque)((TInputHistoryKey *)in_item)->fKeyName;
}

slim_int
InputHistoryKey_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TString s = (TString)in_item_key;

	/* for safety */
	SLIM_ASSERT(s);
	if (s)
		return TString_Hash(s);
	return 0;
}

slim_int
InputHistoryKey_ExtHash(slim_opaque in_ext_key)
{
	return InputHistoryKey_ItemHash(slim_nil, in_ext_key);
}

slim_bool
InputHistoryKey_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	return TString_EqualTS((TString)in_item_key, (TString)in_ext_key);
}


void *
InputHistoryKey_HashLock(slim_opaque in_coll, slim_opaque in_item)
{
	return TSpecList_LockItem((TSpecList *)in_coll, (slim_pix)in_item);
}

void
InputHistoryKey_HashUnlock(slim_opaque in_coll, slim_opaque in_item)
{
	TSpecList_UnlockItem((TSpecList *)in_coll, (slim_pix)in_item);
}

/* apis */
slim_bool
TInputHistory_Initialize(TInputHistory *in_ihist, slim_int in_size, slim_int in_strings_in_key, slim_int in_total_size, slim_int in_total_keys)
{
	SLIM_ENTER(TInputHistory_Initialize);

	SLIM_ASSERT(in_ihist != slim_nil);
	if (in_ihist == slim_nil)
		return slim_false;

	if (!TSpecList_Initialize(&in_ihist->fKeyList, sizeof(TInputHistoryKey)))
		return slim_false;
	THash_Initialize(&in_ihist->fHash, TINPUTHISTORY_HASHSIZE, SLIM_OFFSETOF(TInputHistoryKey, fHashNext),
					 (slim_opaque)&in_ihist->fKeyList, slim_nil, InputHistoryKey_GetHashKey, InputHistoryKey_ItemHash,
					 InputHistoryKey_ExtHash, InputHistoryKey_HashEqual, InputHistoryKey_HashLock,
					 InputHistoryKey_HashUnlock, &in_ihist->fHashTable[0]);
	TVarBag_Initialize(&in_ihist->fStringHolders);

	in_ihist->fLatestStringPix = slim_pix_nil;
	in_ihist->fLatestStringIndex = 0;
	in_ihist->fSizeLimit = TINPUTHISTORY_DEFAULT_SIZELIMIT;
	if (in_size)
		in_ihist->fSizeLimit = in_size;
	in_ihist->fStringsInKeyLimit = TINPUTHISTORY_DEFAULT_STRINGSINKEYLIMIT;
	if (in_strings_in_key)
		in_ihist->fStringsInKeyLimit = in_strings_in_key;
	in_ihist->fTotalSizeLimit = TINPUTHISTORY_DEFAULT_TOTALSIZELIMIT;
	if (in_total_size)
		in_ihist->fTotalSizeLimit = in_total_size;
	in_ihist->fTotalKeyLimit = TINPUTHISTORY_DEFAULT_TOTALKEYLIMIT;
	if (in_total_keys)
		in_ihist->fTotalKeyLimit = in_total_keys;
	return slim_true;
}

void
TInputHistory_Finalize(TInputHistory *in_ihist)
{
	TListVisit visit;
	TInputHistoryKey *entry;
	TInputHistoryString *holder;
	slim_int i;

	if (TSpecList_BeginVisit(&in_ihist->fKeyList, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitFirst(&in_ihist->fKeyList, &visit);
		while (entry != slim_nil) {
			holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);
			for (i = 0; i < entry->fHolderSize; i++) {
				if (holder[i].fString)
					TString_Delete(holder[i].fString);
			}
			TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);
			TString_Delete(entry->fKeyName);
			entry = TSpecList_VisitNext(&in_ihist->fKeyList, &visit);
		}

		TSpecList_EndVisit(&in_ihist->fKeyList, &visit);
	}
	TSpecList_Finalize(&in_ihist->fKeyList);
	THash_Finalize(&in_ihist->fHash);
	TVarBag_Finalize(&in_ihist->fStringHolders);
}

/* TODO */
slim_bool TInputHistory_SetLimit(TInputHistory *in_ihist, slim_int in_hist);
slim_bool TInputHistory_SetSizeLimit(TInputHistory *in_ihist, slim_int in_size);
slim_bool TInputHistory_SetKeyLimit(TInputHistory *in_ihist, TString in_key, slim_int in_hist);
slim_bool TInputHistory_SetKeySizeLimit(TInputHistory *in_ihist, TString in_key, slim_int in_size);

slim_bool
TInputHistory_Append(TInputHistory *in_ihist, TString in_key, TString in_value)
{
	slim_pix pix;
	slim_int hash_value, index;
	TInputHistoryString *holder, *holder2;
	slim_bool bNewKey;
	TInputHistoryKey *entry, ientry;

	bNewKey = slim_false;
	pix = (slim_pix)THash_Find1(&in_ihist->fHash, (slim_opaque)in_key, &hash_value);
	if (pix == slim_pix_nil) {
		/* There is no entry that has same key.
		 * Append new entry and Hash it.
		 */
		entry = &ientry;
		entry->fHashNext = slim_nil;
		entry->fHolderSize = in_ihist->fStringsInKeyLimit;
		entry->fStringHolder = TVarBag_NewItem(&in_ihist->fStringHolders, entry->fHolderSize * sizeof(TInputHistoryString));
		if (entry->fStringHolder == slim_pix_nil)
			return slim_false;
		entry->fKeyName = String_NewTS(in_key);
		if (entry->fKeyName == slim_nil) {
			TVarBag_Remove(&in_ihist->fStringHolders, entry->fStringHolder);
			return slim_false;
		}
		bNewKey = slim_true;
		holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);
		slim_memset(holder, 0, entry->fHolderSize * sizeof(TInputHistoryString));
		index = 0;
	} else {
		/* There is entry which have same key.  update it */
		slim_int empty;

		entry = TSpecList_LockItem(&in_ihist->fKeyList, pix);
		SLIM_ASSERT(entry != slim_nil);
		holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);

		/* find same strings */
		empty = -1;
		for (index = entry->fHolderSize - 1; index >= 0; index--) {
			if (holder[index].fString == slim_nil)
				empty = index;
			else if (TString_EqualTS(holder[index].fString, in_value)) {
				/* save key and value pair found. */
				TInputHistory_RemoveString(in_ihist, in_key, in_value);
				empty = index;
				break;
			}
		}
		index = empty;
		if (empty == -1) {
			/* no empty holder found,  purge oldest one in this key */
			slim_pix cur_pix, prev_pix;
			slim_int cur_index, prev_index;

			SLIM_ASSERT(entry->fHolderSize != 0);

			cur_pix = in_ihist->fLatestStringPix;
			cur_index = in_ihist->fLatestStringIndex;
			for (;;) {
				holder2 = TVarBag_LockItem(&in_ihist->fStringHolders, cur_pix);
				prev_pix = holder2[cur_index].fPrevPix;
				prev_index = holder2[cur_index].fPrevIndex;
				if (prev_pix == entry->fStringHolder) {
					TString string;

					/* found oldest string in this key. */

					/* unlink it from strings chain */
					string = String_NewTS(holder[prev_index].fString);
					TInputHistory_RemoveString(in_ihist, in_key, string);
					TString_Delete(string);
					/* save removed index */
					index = prev_index;
					break;
				}
				TVarBag_UnlockItem(&in_ihist->fStringHolders, cur_pix);
				cur_pix = prev_pix;
				cur_index = prev_index;
			}
		}
	}

	/* chain string */
	if (in_ihist->fLatestStringPix) {
		holder2 = TVarBag_LockItem(&in_ihist->fStringHolders, in_ihist->fLatestStringPix);
		holder[index].fPrevPix = holder2[in_ihist->fLatestStringIndex].fPrevPix;
		holder[index].fPrevIndex = holder2[in_ihist->fLatestStringIndex].fPrevIndex;
		holder2[in_ihist->fLatestStringIndex].fPrevPix = entry->fStringHolder;
		holder2[in_ihist->fLatestStringIndex].fPrevIndex = (slim_short)index;
		TVarBag_UnlockItem(&in_ihist->fStringHolders, holder[index].fPrevPix);
		holder[index].fNextPix = in_ihist->fLatestStringPix;
		holder[index].fNextIndex = in_ihist->fLatestStringIndex;
	} else {
		holder[index].fPrevPix = entry->fStringHolder;
		holder[index].fPrevIndex = (slim_short)index;
		holder[index].fNextPix = entry->fStringHolder;
		holder[index].fNextIndex = (slim_short)index;
	}
	holder[index].fString = String_NewTS(in_value);
	in_ihist->fLatestStringPix = entry->fStringHolder;
	in_ihist->fLatestStringIndex = (slim_short)index;
	TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);

	if (bNewKey) {
		pix = TSpecList_Prepend(&in_ihist->fKeyList, &entry);
		THash_Insert1(&in_ihist->fHash, (slim_opaque)pix, entry, hash_value);
		TSpecList_SetItem(&in_ihist->fKeyList, pix, entry);
	} else {
		TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
	}
	return slim_true;
}

slim_int
TInputHistory_KeyItems(TInputHistory *in_ihist, TString in_key)
{
	slim_pix pix;
	slim_int hash_value, index, cnt;
	TInputHistoryString *holder;
	TInputHistoryKey *entry;

	pix = (slim_pix)THash_Find1(&in_ihist->fHash, (slim_opaque)in_key, &hash_value);
	if (pix == slim_pix_nil)
		return 0;
	
	cnt = 0;
	entry = TSpecList_LockItem(&in_ihist->fKeyList, pix);
	holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);
	for (index = 0; index < entry->fHolderSize; index++) {
		if (holder[index].fString)
			cnt++;
	}
	return cnt;
}

slim_bool
TInputHistory_RemoveKey(TInputHistory *in_ihist, TString in_key)
{
	slim_bool ret;
	slim_pix pix;
	slim_int hash_value, index;
	TInputHistoryString *holder;
	TInputHistoryKey *entry;

	pix = (slim_pix)THash_Find1(&in_ihist->fHash, (slim_opaque)in_key, &hash_value);
	if (pix == slim_pix_nil)
		return slim_false;

	ret = slim_true;
	entry = TSpecList_LockItem(&in_ihist->fKeyList, pix);
	holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);
	for (index = 0; index < entry->fHolderSize; index++) {
		if (holder[index].fString){
			TString str;
			str = String_NewTS(holder[index].fString);
			if (str == slim_nil){
				ret = slim_false;
				break;
			}
			TInputHistory_RemoveString(in_ihist, in_key, str);
			TString_Delete(str);
		}
	}
	TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);
	TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
	return ret;
}

slim_bool
TInputHistory_RemoveString(TInputHistory *in_ihist, TString in_key, TString in_value)
{
	slim_pix pix;
	slim_int hash_value, index;
	TInputHistoryString *holder;
	TInputHistoryKey *entry;
	slim_bool ret;

	pix = (slim_pix)THash_Find1(&in_ihist->fHash, (slim_opaque)in_key, &hash_value);
	if (pix == slim_pix_nil)
		return slim_false;

	entry = TSpecList_LockItem(&in_ihist->fKeyList, pix);
	SLIM_ASSERT(entry != slim_nil);
	holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);

	/* find string */
	ret = slim_false;
	for (index = 0; index < entry->fHolderSize; index++) {
		if (holder[index].fString && TString_EqualTS(holder[index].fString, in_value)) {
			/* found,  unlink it from chain */
			slim_pix prev_pix, next_pix;
			slim_int prev_index, next_index;
			TInputHistoryString *h;

			SLIM_ASSERT(entry->fHolderSize != 0);

			prev_pix = holder[index].fPrevPix;
			prev_index = holder[index].fPrevIndex;
			h = TVarBag_LockItem(&in_ihist->fStringHolders, prev_pix);
			h[prev_index].fNextPix = holder[index].fNextPix;
			h[prev_index].fNextIndex = holder[index].fNextIndex;
			TVarBag_UnlockItem(&in_ihist->fStringHolders, prev_pix);

			next_pix = holder[index].fNextPix;
			next_index = holder[index].fNextIndex;
			if (entry->fStringHolder == in_ihist->fLatestStringPix
				&& index == in_ihist->fLatestStringIndex) {
				in_ihist->fLatestStringPix = next_pix;
				in_ihist->fLatestStringIndex = (slim_short)next_index;
				if (next_pix == entry->fStringHolder
					&& next_index == index) {
					/* no more strings in InputHistory */
					in_ihist->fLatestStringPix = slim_pix_nil;
					in_ihist->fLatestStringIndex = 0;
				}
			}
			h = TVarBag_LockItem(&in_ihist->fStringHolders, next_pix);
			h[next_index].fNextPix = holder[index].fPrevPix;
			h[next_index].fNextIndex = holder[index].fPrevIndex;
			TVarBag_UnlockItem(&in_ihist->fStringHolders, next_pix);

			if (holder[index].fString)
				TString_Delete(holder[index].fString);
			holder[index].fString = slim_nil;
		}

		ret = slim_true;
	}

	TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);
	TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
	return ret;
}

slim_bool
TInputHistory_TouchString(TInputHistory *in_ihist, TString in_key, TString in_value)
{
	TString new_val;
	slim_bool ret;

	new_val = String_NewTS(in_value);
	if (new_val == slim_nil)
		return slim_false;
	ret = slim_false;
	if (TInputHistory_RemoveString(in_ihist, in_key, new_val)) {
		ret = TInputHistory_Append(in_ihist, in_key, new_val);
	}
	TString_Delete(new_val);
	return ret;
}

TString
TInputHistory_LookupSS(TInputHistory *in_ihist, TString in_key, slim_char *in_string, slim_int in_len, slim_int *inout_index)
{
	slim_pix pix;
	slim_int hash_value, index;
	TInputHistoryString *holder;
	TInputHistoryKey *entry;
	TString ret;

	pix = (slim_pix)THash_Find1(&in_ihist->fHash, (slim_opaque)in_key, &hash_value);
	if (pix == slim_pix_nil)
		return slim_nil;

	entry = TSpecList_LockItem(&in_ihist->fKeyList, pix);
	SLIM_ASSERT(entry != slim_nil);
	if (entry->fHolderSize <= *inout_index) {
		TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
		return slim_nil;
	}
	holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);
	for (index = *inout_index; index < entry->fHolderSize; index++) {
		slim_int clen;
		slim_char *s;

		if (holder[index].fString == slim_nil)
			continue;

		clen = TString_Length(holder[index].fString);
		if (clen >= in_len) {
			s = TString_Lock(holder[index].fString);
			if (s) {
				if (slim_ss_streq_ss(s, in_len, in_string, in_len)) {
					TString_Unlock(holder[index].fString);
					ret = holder[index].fString;
					TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);
					TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
					*inout_index = index + 1;
					return ret;
				}
				TString_Unlock(holder[index].fString);
			}
		}
	}
	TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);
	TSpecList_UnlockItem(&in_ihist->fKeyList, pix);

	*inout_index = index;
	return slim_nil;
}

TString
TInputHistory_LookupTS(TInputHistory *in_ihist, TString in_key, TString in_string, slim_int *inout_index)
{
	slim_char *s;
	slim_int len;
	TString ret;

	len = TString_Length(in_string);
	s = TString_Lock(in_string);
	ret = TInputHistory_LookupSS(in_ihist, in_key, s, len, inout_index);
	TString_Unlock(in_string);

	return ret;
}

slim_int
TInputHistory_SortSS(TInputHistory *in_ihist, TString in_key, slim_char *in_string, slim_int in_len, slim_vhandle *out_result)
{
	slim_vhandle result;
	TString value;
	slim_int index, ret, handle_size, pos;
#define VHANDLE_EXT		8

	ret = handle_size = 0;
	result = slim_nil;
	index = 0;
	for (;;) {
		value = TInputHistory_LookupSS(in_ihist, in_key, in_string, in_len, &index);
		if (!value) {
			break;
		}
		if (ret + 1 > handle_size) {
			handle_size += VHANDLE_EXT;
			if (result == slim_nil) {
				result = slim_vhandle_alloc(handle_size * sizeof(TString));
				if (result == slim_nil) {
					ret = -1;
					break;
				}
			} else {
				if (slim_vhandle_realloc(result, handle_size * sizeof(TString))) {
					slim_vhandle_free(result);
					result = slim_nil;
					ret = -1;
					break;
				}
			}
		}

		/* search insertion position using binary search */
		if (ret > 0) {
			slim_int r, l, cond;
			slim_char *s, *s2;
			TString *p;

			s2 = TString_Lock(value);
			p = slim_vhandle_locate(result);
			l = -1;
			r = ret;
			while (l + 1 < r) {
				pos = (r - l) / 2 + l;
				s = TString_Locate(p[pos]);
				cond = Xslim_strcmp(s, s2);
				if (cond > 0) {
					r = pos;
				} else if (cond < 0) {
					l = pos;
				} else /* if (cond == 0) */ {
					if (slim_strlen(s) < in_len)
						r = pos;
					else
						l = pos;
				}
				TString_Unlocate(p[pos]);
			}
			TString_Unlock(value);
			slim_vhandle_unlocate(result);
			pos = r;

			/* need memmove? */
			if (ret > pos) {
				TString *p = (TString *)slim_vhandle_locate(result);
				slim_memmove(&p[pos + 1], &p[pos], (ret - pos) * sizeof(TString));
				slim_vhandle_unlocate(result);
			}
		} else
			pos = ret;

		((TString *)(slim_vhandle_locate(result)))[pos] = value;
		slim_vhandle_unlocate(result);
		ret++;
	}

	*out_result = result;
	return ret;
}

slim_int
TInputHistory_SortTS(TInputHistory *in_ihist, TString in_key, TString in_string, slim_vhandle *out_result)
{
	slim_char *s;
	slim_int len, ret;

	len = TString_Length(in_string);
	s = TString_Lock(in_string);
	ret = TInputHistory_SortSS(in_ihist, in_key, s, len, out_result);
	TString_Unlock(in_string);

	return ret;
}

slim_bool
TInputHistory_Export(TInputHistory *in_ihist, TProfile *out_prof)
{
	TInputHistoryKey *entry;
	TInputHistoryString *holder;
	slim_int i, ii, m, mm;
	slim_pix pix;
	TProfile prof;

	TProfile_RemoveSection(out_prof, TINPUTHISTORY_PROFILE_SECTION);
	TProfile_Initialize(&prof);
	if (!TProfile_SubSection(out_prof, TINPUTHISTORY_PROFILE_SECTION, &prof)) {
		TProfile_Finalize(&prof);
		return slim_false;
	}

	m = TSpecList_Length(&in_ihist->fKeyList);
	pix = TSpecList_First(&in_ihist->fKeyList);
	for (i = 0; i < m; i++) {
		slim_char path[16];

		path[slim_format_uint(path, i)] = 0;

		if (pix == slim_pix_nil) {
			SLIM_ASSERT(slim_false);
			TProfile_Finalize(&prof);
			TProfile_RemoveSection(out_prof, TINPUTHISTORY_PROFILE_SECTION);
			return slim_false;
		}
		entry = TSpecList_LockItem(&in_ihist->fKeyList, pix);
		mm = entry->fHolderSize;

		if (!TProfile_WriteString(&prof, path, TINPUTHISTORY_PROFILE_KEY_KEYNAME, entry->fKeyName)) {
			TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
			TProfile_Finalize(&prof);
			TProfile_RemoveSection(out_prof, TINPUTHISTORY_PROFILE_SECTION);
			return slim_false;
		}
		holder = TVarBag_LockItem(&in_ihist->fStringHolders, entry->fStringHolder);
		for (ii = 0; ii < mm; ii++) {
			slim_char key[16];

			key[slim_format_uint(key, ii)] = 0;
			if (holder[ii].fString == slim_nil) {
				mm--;
				ii--;
				continue;
			}

			if (!TProfile_WriteString(&prof, path, key, holder[ii].fString)) {
				TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);
				TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
				TProfile_Finalize(&prof);
				TProfile_RemoveSection(out_prof, TINPUTHISTORY_PROFILE_SECTION);
				return slim_false;
			}
		}
		TVarBag_UnlockItem(&in_ihist->fStringHolders, entry->fStringHolder);

		TSpecList_UnlockItem(&in_ihist->fKeyList, pix);
		pix = TSpecList_Next(&in_ihist->fKeyList, pix);
	}

	TProfile_Finalize(&prof);

	return slim_true;
}

slim_bool
TInputHistory_Import(TInputHistory *in_ihist, TProfile *in_prof)
{
	slim_int i, ii;
	TProfile prof;

	TProfile_Initialize(&prof);
	if (!TProfile_SubSection(in_prof, TINPUTHISTORY_PROFILE_SECTION, &prof))
		return slim_false;
	for (i = 0; /* nop */; i++) {
		slim_char path[16];
		TString keyname, value;

		path[slim_format_uint(path, i)] = 0;
		if (!TProfile_ReadString(&prof, path, TINPUTHISTORY_PROFILE_KEY_KEYNAME, &keyname))
			break;

		for (ii = 0; /* nop */; ii++) {
			slim_char key[16];
			key[slim_format_uint(key, ii)] = 0;

			if (!TProfile_ReadString(&prof, path, key, &value))
				break;

			TInputHistory_Append(in_ihist, keyname, value);
		}
	}
	TProfile_Finalize(&prof);

	return slim_true;
}

