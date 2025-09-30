/*
	nfattritem.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libnf.h>

/* macro */
#define NUMOFITEMS		SLIM_T("NumOfItems")
#define	PARAMSECTION	SLIM_T("")
#define	DATASECTION		SLIM_T("")

/* type */

/* variable */

/* function */

slim_bool
TAttrItemPool_Initialize(TAttrItemPool *in_aip, TProfile *in_profile, slim_int in_nAttribute)
{
	SLIM_ENTER(TAttrItemPool_Initialize);

	SLIM_ASSERT(in_aip != slim_nil && in_profile != slim_nil && in_nAttribute > 0);
	if (in_aip == slim_nil || in_profile == slim_nil || in_nAttribute == 0)
		return slim_false;

	in_aip->fProfile = in_profile;
	in_aip->fnAttribute = in_nAttribute;

	return slim_true;
}

void
TAttrItemPool_Finalize(TAttrItemPool *in_aip)
{
	SLIM_ENTER(TAttrItemPool_Finalize);

	SLIM_ASSERT(in_aip != slim_nil);
	if (in_aip) {
		/* nop */
	}
	return;
}

slim_int
TAttrItemPool_ItemNew(TAttrItemPool *in_aip)
{
	slim_int ret, new_idx;
	slim_char idxstr[16];
	SLIM_ENTER(TAttrItemPool_ItemNew);

	SLIM_ASSERT(in_aip != slim_nil);
	ret = -1;
	if (in_aip) {
		if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &new_idx))
			new_idx = 0;
		idxstr[slim_format_int(idxstr, new_idx)] = 0;
		if (TProfile_SetMultiStringSize(in_aip->fProfile, DATASECTION, idxstr, in_aip->fnAttribute)) {
			if (TProfile_WriteInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, new_idx + 1)) {
				ret = new_idx;
			}
		}
	}
	return ret;
}

slim_bool
TAttrItemPool_ItemDelete(TAttrItemPool *in_aip, slim_int in_index)
{
	slim_int nItem;
	slim_bool ret;
	SLIM_ENTER(TAttrItemPool_ItemNew);

	SLIM_ASSERT(in_aip != slim_nil && in_index >= 0);
	if (in_aip == slim_nil || in_index < 0)
		return slim_false;
	if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &nItem))
		nItem = 0;
	ret = slim_false;
	if (in_index < nItem) {
		slim_char idxstr[16], idxstr2[16], *k1, *k2, *kt;
		slim_int i;

		idxstr[slim_format_int(idxstr, in_index)] = 0;
		if (!TProfile_RemoveKey(in_aip->fProfile, DATASECTION, idxstr))
			return slim_false;
		k1 = idxstr;
		k2 = idxstr2;
		ret = slim_true;
		for (i = in_index; i < nItem - 1; i++) {
			k2[slim_format_int(k2, i + 1)] = 0;
			if (!TProfile_RenameKey(in_aip->fProfile, DATASECTION, k2, k1)) {
				/* Ugh! this condition cause inconsistency... */
				return slim_false;
			}
			kt = k1;
			k1 = k2;
			k2 = kt;
		}
		if (!TProfile_WriteInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, nItem-1))
			return slim_false;
	}
	return ret;
}

slim_int
TAttrItemPool_Items(TAttrItemPool *in_aip)
{
	slim_int ret;
	SLIM_ENTER(TAttrItemPool_Items);

	SLIM_ASSERT(in_aip != slim_nil);
	ret = -1;
	if (in_aip) {
		if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &ret))
			ret = 0;
	}
	return ret;
}

slim_bool
TAttrItemPool_ItemAttribute(TAttrItemPool *in_aip, slim_int in_idx, slim_int in_attridx, TString *out_attr)
{
	slim_int nItem;
	slim_char idxstr[16];
	SLIM_ENTER(TAttrItemPool_ItemAttribute);

	SLIM_ASSERT(in_aip != slim_nil);
	if (in_aip == slim_nil)
		return slim_false;
	if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &nItem))
		nItem = 0;
	SLIM_ASSERT(in_idx >= 0 && in_idx < nItem);
	if (in_idx < 0 || in_idx >= nItem)
		return slim_false;
	SLIM_ASSERT(in_attridx >= 0 && in_attridx < in_aip->fnAttribute);
	if (in_attridx < 0 || in_attridx >= in_aip->fnAttribute)
		return slim_false;
	SLIM_ASSERT(out_attr != slim_nil);
	if (out_attr == slim_nil)
		return slim_false;

	idxstr[slim_format_int(idxstr, in_idx)] = 0;
	return TProfile_ReadMultiString(in_aip->fProfile, DATASECTION, idxstr, in_attridx, out_attr);
}

slim_bool
TAttrItemPool_ItemSetAttribute(TAttrItemPool *in_aip, slim_int in_idx, slim_int in_attridx, TString in_attr)
{
	slim_int nItem;
	slim_char idxstr[16];
	SLIM_ENTER(TAttrItemPool_ItemSetAttribute);

	SLIM_ASSERT(in_aip != slim_nil);
	if (in_aip == slim_nil)
		return slim_false;
	if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &nItem))
		nItem = 0;
	SLIM_ASSERT(in_idx >= 0 && in_idx < nItem);
	if (in_idx < 0 || in_idx >= nItem)
		return slim_false;
	SLIM_ASSERT(in_attridx >= 0 && in_attridx < in_aip->fnAttribute);
	if (in_attridx < 0 || in_attridx >= in_aip->fnAttribute)
		return slim_false;
	SLIM_ASSERT(in_attr != slim_nil);
	if (in_attr == slim_nil)
		return slim_false;

	idxstr[slim_format_int(idxstr, in_idx)] = 0;
	return TProfile_WriteMultiString(in_aip->fProfile, DATASECTION, idxstr, in_attridx, in_attr);
}

slim_int
TAttrItemPool_ItemFind(TAttrItemPool *in_aip, slim_int in_start, slim_int in_attridx, TString in_attr)
{
	slim_int nItem, i;
	slim_char idxstr[16];
	SLIM_ENTER(TAttrItemPool_ItemFind);

	SLIM_ASSERT(in_aip != slim_nil);
	if (in_aip == slim_nil)
		return -1;
	if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &nItem))
		nItem = 0;
	SLIM_ASSERT(in_start >= 0 && in_start < nItem);
	if (in_start < 0 || in_start >= nItem)
		return -1;
	SLIM_ASSERT(in_attridx >= 0 && in_attridx < in_aip->fnAttribute);
	if (in_attridx < 0 || in_attridx >= in_aip->fnAttribute)
		return -1;
	SLIM_ASSERT(in_attr != slim_nil);
	if (in_attr == slim_nil)
		return -1;

	for (i = in_start; i < nItem; i++) {
		TString attr;
		idxstr[slim_format_int(idxstr, i)] = 0;
		if (TProfile_ReadMultiString(in_aip->fProfile, DATASECTION, idxstr, in_attridx, &attr)) {
			if (TString_EqualTS(attr, in_attr))
				return i;
		}
	}
	return -1;
}

slim_bool
TAttrItemPool_ItemSwap(TAttrItemPool *in_aip, slim_int in_item0, slim_int in_item1)
{
	slim_int nItem;
	slim_char idxstr0[16], idxstr1[16];
	SLIM_ENTER(TAttrItemPool_ItemFind);

	SLIM_ASSERT(in_aip != slim_nil);
	if (in_aip == slim_nil)
		return slim_false;
	SLIM_ASSERT(in_item0 != in_item1);
	if (in_item0 == in_item1)
		return slim_false;
	if (!TProfile_ReadInt(in_aip->fProfile, PARAMSECTION, NUMOFITEMS, &nItem))
		nItem = 0;
	SLIM_ASSERT(in_item0 >= 0 && in_item0 < nItem);
	if (in_item0 < 0 || in_item0 >= nItem)
		return slim_false;
	SLIM_ASSERT(in_item1 >= 0 && in_item1 < nItem);
	if (in_item1 < 0 || in_item1 >= nItem)
		return slim_false;

	idxstr0[slim_format_int(idxstr0, in_item0)] = 0;
	idxstr1[slim_format_int(idxstr1, in_item1)] = 0;
	if (TProfile_RenameKey(in_aip->fProfile, DATASECTION, idxstr0, SLIM_T("tmp"))) {
		if (TProfile_RenameKey(in_aip->fProfile, DATASECTION, idxstr1, idxstr0)) {
			if (TProfile_RenameKey(in_aip->fProfile, DATASECTION, SLIM_T("tmp"), idxstr1)) {
				return slim_true;
			}
			/* revert changes */
			TProfile_RenameKey(in_aip->fProfile, DATASECTION, idxstr0, idxstr1);
		}
		/* revert changes */
		TProfile_RenameKey(in_aip->fProfile, DATASECTION, SLIM_T("tmp"), idxstr0);
	}
	return slim_false;
}
