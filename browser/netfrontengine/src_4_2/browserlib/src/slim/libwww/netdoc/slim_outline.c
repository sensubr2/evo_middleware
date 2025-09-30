/*
	slim_outline.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

struct TOutlineFreeBlock_ {
	slim_int fNext;
	slim_int fLen;
};
typedef struct TOutlineFreeBlock_ TOutlineFreeBlock;

#define SLIM_OUTLINE_CONTSTR_ALIGN (SLIM_ROUNDUP_P2(sizeof(TOutlineFreeBlock), SLIM_CONFIG_CC_STRUCTALIGN))
#define SLIM_OUTLINE_CONTSTR_ROUNDUP(len) (SLIM_ROUNDUP((len), SLIM_OUTLINE_CONTSTR_ALIGN))
#define SLIM_OUTLINE_CONTSTR_ROUNDDOWN(len) (SLIM_ROUNDDOWN((len), SLIM_OUTLINE_CONTSTR_ALIGN))

struct TOutlineGroupedElemArg_ {
	TFixedString fFS;
	slim_split_ss *fSS;
};
typedef struct TOutlineGroupedElemArg_ TOutlineGroupedElemArg;

/* variable */

SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_Root = {
	SLIM_OUTLINE_TYPEID_ROOT,
	SLIM_FLAG_NONE,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_SimpleElement = {
	SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT,
	SLIM_FLAG_NONE,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_Element = {
	SLIM_OUTLINE_TYPEID_ELEMENT,
	SLIM_FLAG_NONE,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_ImplicitElement = {
	SLIM_OUTLINE_TYPEID_ELEMENT,
	SLIM_OUTLINE_VARIANT_IMPLICIT,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_LeafElement = {
	SLIM_OUTLINE_TYPEID_ELEMENT,
	SLIM_OUTLINE_VARIANT_LEAF|SLIM_OUTLINE_VARIANT_IMPLICIT,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_Text = {
	SLIM_OUTLINE_TYPEID_TEXT,
	SLIM_OUTLINE_VARIANT_LEAF,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_Text_NBSP = {
	SLIM_OUTLINE_TYPEID_TEXT,
	SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_VARIANT_LEAF,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_Text_SHY = {
	SLIM_OUTLINE_TYPEID_TEXT,
	SLIM_OUTLINE_TEXTVARIANT_SHY | SLIM_OUTLINE_VARIANT_LEAF,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_Comment = {
	SLIM_OUTLINE_TYPEID_COMMENT,
	SLIM_OUTLINE_VARIANT_LEAF,
};
SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_PI = {
	SLIM_OUTLINE_TYPEID_PI,
	SLIM_OUTLINE_VARIANT_LEAF,
};

SLIM_PRIVATE SLIM_ROM TOutlineItemType gSlim_OutlineType_CDATASection = {
	SLIM_OUTLINE_TYPEID_CDATASECTION,
	SLIM_OUTLINE_VARIANT_LEAF,
};

/* hash */
static slim_opaque
TOutlineGroupedElemList_GetHashKey(void *in_located_item)
{
	return (slim_opaque)((TOutlineGroupedElemList *)in_located_item)->fValue;
}

static slim_int
TOutlineGroupedElemList_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TFixedString val = (TFixedString)in_item_key;
	SLIM_ASSERT(val);
	return (val) ? TFixedString_Hash(val) : 0;
}

static slim_int
TOutlineGroupedElemList_ExtHash(slim_opaque in_ext_key)
{
	TOutlineGroupedElemArg *arg = (TOutlineGroupedElemArg *)in_ext_key;

	if (arg->fFS != slim_nil) {
		return TFixedString_Hash(arg->fFS);
	} else {
		return slim_ss_hash(arg->fSS->s, arg->fSS->len);
	}
}

static slim_bool
TOutlineGroupedElemList_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TOutlineGroupedElemArg *arg = (TOutlineGroupedElemArg *)in_ext_key;

	if (arg->fFS != slim_nil) {
		return TFixedString_EqualFS((TFixedString)in_item_key, arg->fFS);
	} else {
		return TFixedString_EqualSS((TFixedString)in_item_key, arg->fSS->s, arg->fSS->len);
	}
}

static slim_int
TOutlineGroupedElemList_ExtIHash(slim_opaque in_ext_key)
{
	TOutlineGroupedElemArg *arg = (TOutlineGroupedElemArg *)in_ext_key;

	if (arg->fFS != slim_nil) {
		/* arg->fFS MUST be cased to lower */
		return TFixedString_Hash(arg->fFS);
	} else {
		return slim_ss_ihash(arg->fSS->s, arg->fSS->len);
	}
}

static slim_bool
TOutlineGroupedElemList_HashIEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TOutlineGroupedElemArg *arg = (TOutlineGroupedElemArg *)in_ext_key;

	if (arg->fFS != slim_nil) {
		/* arg->fFS MUST be cased to lower */
		return TFixedString_EqualFS((TFixedString)in_item_key, arg->fFS);
	} else {
		return TFixedString_IEqualSS((TFixedString)in_item_key, arg->fSS->s, arg->fSS->len);
	}
}

static void *
TOutlineGroupedElemList_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TPageOutline_LocateItem((TPageOutline *)in_item_coll, (slim_pix)in_item);
}

static void
TOutlineGroupedElemList_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TPageOutline_UnlocateItem((TPageOutline *)in_item_coll, (slim_pix)in_item);
}

SLIM_ROM TOutlineItemType *
TOutlineItemTypeByID(slim_int in_type_id, slim_int in_var_flag)
{
	switch (in_type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
		return &gSlim_OutlineType_Root;
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		return &gSlim_OutlineType_SimpleElement;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		return &gSlim_OutlineType_Element;
	case SLIM_OUTLINE_TYPEID_TEXT:
		if (in_var_flag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
			return &gSlim_OutlineType_Text_NBSP;
		} else if (in_var_flag & SLIM_OUTLINE_TEXTVARIANT_SHY) {
			return &gSlim_OutlineType_Text_SHY;
		} else {
			SLIM_ASSERT(in_var_flag == SLIM_FLAG_NONE);
			return &gSlim_OutlineType_Text;
		}
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
}

/*
 * OutlineNameID
 */

slim_bool
TOutlineNameID_IsAvailable(TOutlineNameID *self)
{
	if (TOutlineNameID_DoesUseFS(self))
		return (self->fNameItem.u.FS != slim_nil);
	else
		return (self->fNameItem.u.TK != slim_nil);
}

slim_bool
TOutlineNameID_Lock(TOutlineNameID *self, slim_bool in_element, slim_split_ss *out_name)
{
	if (in_element)
		return (*self->fxxMLInfo->fLockElementProc)(self->fxxMLInfo, &self->fNameItem, out_name);
	else
		return (*self->fxxMLInfo->fLockAttrProc)(self->fxxMLInfo, &self->fNameItem, out_name);
}

void
TOutlineNameID_Unlock(TOutlineNameID *self, slim_bool in_element)
{
	if (in_element)
		(*self->fxxMLInfo->fUnlockElementProc)(self->fxxMLInfo, &self->fNameItem);
	else
		(*self->fxxMLInfo->fUnlockAttrProc)(self->fxxMLInfo, &self->fNameItem);
}

slim_int
TOutlineNameID_CheckSpecialAttr(TOutlineNameID *self, TOutlineNameID *in_attr, slim_int *out_flag)
{
	return (*self->fxxMLInfo->fCheckSpecialAttrProc)(self->fxxMLInfo, &self->fNameItem,
		in_attr->fxxMLInfo, &in_attr->fNameItem, out_flag);
}

slim_int
TOutlineNameID_AttrValInfo(TOutlineNameID *self, TOutlineNameID *in_attr,
						   slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return (*self->fxxMLInfo->fAttrValInfoProc)(self->fxxMLInfo, &self->fNameItem,
		in_attr->fxxMLInfo, &in_attr->fNameItem, in_attr_val, in_attr_val_len);
}

slim_bool
TOutlineNameID_MatchByX(TOutlineNameID *self, slim_char *in_s, slim_int in_len_or_tkid, slim_int in_xxml_id, slim_bool in_element)
{
	slim_split_ss ss;
	slim_bool match;

	if(!in_s){
		if(TOutlineNameID_DoesUseFS(self)
		|| TOutlineNameID_xxMLID(self) != in_xxml_id)
			return slim_false;
		if(!self->fNameItem.u.TK)
			return slim_false;
		return (self->fNameItem.u.TK->fID == in_len_or_tkid); 
	}

	if(TOutlineNameID_xxMLID(self) != in_xxml_id &&
	   in_xxml_id != SLIM_xxML_ANON &&
	   TOutlineNameID_xxMLID(self) != SLIM_xxML_ANON)
		return slim_false;

	if (!TOutlineNameID_Lock(self, in_element, &ss))
		return slim_false;
	if (TOutlineNameID_IsCaseSensitive(self))
		match = slim_ss_streq_ss(ss.s, ss.len, in_s, in_len_or_tkid);
	else
		match = slim_ss_istreq_ss(ss.s, ss.len, in_s, in_len_or_tkid);
	TOutlineNameID_Unlock(self, in_element);
	return match;
}

slim_bool
TOutlineNameID_Equal(TOutlineNameID *self, TOutlineNameID *in_target, slim_bool in_element)
{
	slim_split_ss ss1, ss2;
	slim_bool match;

	if(TOutlineNameID_xxMLID(self) != TOutlineNameID_xxMLID(in_target) &&
	   TOutlineNameID_xxMLID(in_target) != SLIM_xxML_ANON &&
	   TOutlineNameID_xxMLID(self) != SLIM_xxML_ANON)
		return slim_false;

	if(TOutlineNameID_DoesUseFS(self) == TOutlineNameID_DoesUseFS(in_target)){
		if(!TOutlineNameID_DoesUseFS(self)){
			if(!self->fNameItem.u.TK || !in_target->fNameItem.u.TK)
				return slim_false;
			return self->fNameItem.u.TK->fID == in_target->fNameItem.u.TK->fID;
		}else{
			if(!self->fNameItem.u.FS || !in_target->fNameItem.u.FS)
				return slim_false;
			return TFixedString_EqualFS(self->fNameItem.u.FS, in_target->fNameItem.u.FS);
		}
	}

	if(!TOutlineNameID_Lock(self, in_element, &ss1))
		return slim_false;
	if(!TOutlineNameID_Lock(in_target, in_element, &ss2)){
		TOutlineNameID_Unlock(self, in_element);
		return slim_false;
	}
	if(!TOutlineNameID_IsCaseSensitive(self))
		match = slim_ss_istreq_ss(ss1.s, ss1.len, ss2.s, ss2.len);
	else
		match = slim_ss_streq_ss(ss1.s, ss1.len, ss2.s, ss2.len);

	TOutlineNameID_Unlock(self, in_element);
	TOutlineNameID_Unlock(in_target, in_element);
	return match;
}

slim_bool
TOutlineNameID_TK_Init(TOutlineNameID *self, TxxMLInfo *in_info, TToken *in_tk)
{
	self->fxxMLInfo = in_info;
	if(TxxMLInfo_DoesUseFS(in_info))
		return slim_false;

	self->fNameItem.u.TK = in_tk;
	return slim_true;
}

slim_bool
TOutlineNameID_FS_Init(TOutlineNameID *self, TxxMLInfo *in_info, slim_char *in_name, slim_int in_len)
{
	self->fxxMLInfo = in_info;
	if(!TxxMLInfo_DoesUseFS(in_info))
		return slim_false;

	self->fNameItem.u.FS = FixedString_NewSS(in_name, in_len);
	return self->fNameItem.u.FS != slim_nil;
}

slim_bool
TOutlineNameID_Copy(TOutlineNameID *self, TOutlineNameID *in_src)
{
	self->fxxMLInfo = in_src->fxxMLInfo;
	if(TOutlineNameID_DoesUseFS(in_src)){
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_src->fNameItem.u.FS != slim_nil);
#endif
		self->fNameItem.u.FS = FixedString_NewFS(in_src->fNameItem.u.FS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		return slim_true;
#else
		return self->fNameItem.u.FS != slim_nil;
#endif
	}else{
		self->fNameItem.u.TK = in_src->fNameItem.u.TK;
		return slim_true;
	}
}

void
TOutlineNameID_Tidy(TOutlineNameID *self)
{
	if(TOutlineNameID_DoesUseFS(self)){
		if (self->fNameItem.u.FS)
			TFixedString_Delete(self->fNameItem.u.FS);
		self->fNameItem.u.FS = slim_nil;
	}else{
		self->fNameItem.u.TK = slim_nil;
	}
}

void
TOutlineAttrItem_Tidy(TOutlineAttrItem *self, TPageOutline *in_outline)
{
	TPageOutline_FreeContentString(in_outline, self->fValue.off, self->fValue.len);
	self->fValue.off = self->fValue.len = 0;
	TOutlineNameID_Tidy(&self->fNameID);
	self->fPrefixInfo = slim_pix_nil;
}

static slim_pix
TPageOutline_NewPrefixInfo(TPageOutline *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix);

slim_bool
TOutlineAttrItem_Replace(TOutlineAttrItem *self, TPageOutline *in_outline,
	slim_char *in_value_s, slim_int in_value_len)
{
	TOutlineAttrItem tmp;

	if(in_value_s == slim_nil){
		tmp.fValue.off = -1;
		tmp.fValue.len = 0;
	}else if(!TPageOutline_WritePreContentString(in_outline, in_value_s, in_value_len, &tmp.fValue.off, &tmp.fValue.len)){
		return slim_false;
	}
	TPageOutline_FreeContentString(in_outline, self->fValue.off, self->fValue.len);
	/* replace value  */
	self->fValue.off = tmp.fValue.off;
	self->fValue.len = tmp.fValue.len;
	return slim_true;
}

slim_bool
TOutlineAttrItem_ReplaceNS(TOutlineAttrItem *self, TPageOutline *in_outline,
	slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_char *in_value_s, slim_int in_value_len)
{
	TOutlineAttrItem tmp;

	tmp.fPrefixInfo = TPageOutline_NewPrefixInfo(in_outline, in_namespaceURI, in_prefix);
	if (tmp.fPrefixInfo == slim_pix_nil)
		return slim_false;
	if(in_value_s == slim_nil){
		tmp.fValue.off = -1;
		tmp.fValue.len = 0;
	}else if(!TPageOutline_WritePreContentString(in_outline, in_value_s, in_value_len, &tmp.fValue.off, &tmp.fValue.len)){
		return slim_false;
	}
	TPageOutline_FreeContentString(in_outline, self->fValue.off, self->fValue.len);
	/* replace prefix and value */
	self->fPrefixInfo = tmp.fPrefixInfo;
	self->fValue.off = tmp.fValue.off;
	self->fValue.len = tmp.fValue.len;
	return slim_true;
}

slim_bool
TOutlineAttributes_AppendItemX(TOutlineAttributes *self, TPageOutline *in_outline, TOutlineNameID *in_nameid,
							   slim_opaque in_val, slim_int in_len, slim_bool in_offlen, slim_int in_flag)
{
	slim_pix new_item_pix;
	TOutlineAttrItem *item;

	/* append */
	new_item_pix = TPageOutline_ZeroNewItem(in_outline, sizeof(TOutlineAttrItem));
	if(new_item_pix == slim_pix_nil) {
		return slim_false;
	}

	item = TPageOutline_LockItem(in_outline, new_item_pix);
	if (!TOutlineNameID_Copy(&item->fNameID, in_nameid)) {
		TPageOutline_UnlockItem(in_outline, new_item_pix);
		return slim_false;
	}
	item->fPrefixInfo = slim_pix_nil;

	if (in_offlen) {
		item->fValue.off = (slim_int)in_val;
		item->fValue.len = in_len;
	} else {
		if (in_val == slim_nil) {
			item->fValue.off = -1;
			item->fValue.len = 0;
		} else if (!TPageOutline_WritePreContentString(in_outline, (slim_char *)in_val, in_len, &(item->fValue.off), &(item->fValue.len))) {
			TOutlineNameID_Tidy(&item->fNameID);
			TPageOutline_UnlockItem(in_outline, new_item_pix);
			return slim_false;
		}
	}

	item->fNextItemPix = slim_pix_nil;
	TPageOutline_UnlockItem(in_outline, new_item_pix);
	if (self->fItemList == slim_pix_nil) {
		self->fItemList = new_item_pix;
	} else {
		item = TPageOutline_LocateItem(in_outline, self->fLastItemPix);
		item->fNextItemPix = new_item_pix;
		TPageOutline_UnlocateItem(in_outline, self->fLastItemPix);
	}
	self->fLastItemPix = new_item_pix;

	self->fAttrsFlag |= in_flag;
	if (TOutlineNameID_DoesUseFS(in_nameid)) {
		TPageOutline_SetHasFSNameID(in_outline);
	}
	return slim_true;
}

slim_bool
TOutlineAttributes_AppendItemNS(TOutlineAttributes *self, TPageOutline *in_outline, TOutlineNameID *in_nameid,
								slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix,
								slim_char *in_value_s, slim_int in_value_len, slim_int in_flag)
{
	slim_pix prefix_pix;
	slim_pix new_item_pix;
	TOutlineAttrItem *item;

	new_item_pix = TPageOutline_ZeroNewItem(in_outline, sizeof(TOutlineAttrItem));
	if(new_item_pix == slim_pix_nil) {
		return slim_false;
	}

	prefix_pix = TPageOutline_NewPrefixInfo(in_outline, in_namespaceURI, in_prefix);
	if (prefix_pix == slim_pix_nil)
		return slim_false;
	item = TPageOutline_LockItem(in_outline, new_item_pix);
	item->fPrefixInfo = prefix_pix;
	if (!TOutlineNameID_Copy(&(item->fNameID), in_nameid)) {
		TPageOutline_UnlockItem(in_outline, new_item_pix);
		return slim_false;
	}

	if (in_value_s == slim_nil) {
		item->fValue.off = -1;
		item->fValue.len = 0;
	} else if (!TPageOutline_WritePreContentString(in_outline, in_value_s, in_value_len, &item->fValue.off, &item->fValue.len)) {
		TOutlineNameID_Tidy(&item->fNameID);
		TPageOutline_UnlockItem(in_outline, new_item_pix);
		return slim_false;
	}

	item->fNextItemPix = slim_pix_nil;
	TPageOutline_UnlockItem(in_outline, new_item_pix);
	if (self->fItemList == slim_pix_nil) {
		self->fItemList = new_item_pix;
	} else {
		item = TPageOutline_LocateItem(in_outline, self->fLastItemPix);
		item->fNextItemPix = new_item_pix;
		TPageOutline_UnlocateItem(in_outline, self->fLastItemPix);
	}
	self->fLastItemPix = new_item_pix;

	self->fAttrsFlag |= in_flag;
	if (TOutlineNameID_DoesUseFS(in_nameid)) {
		TPageOutline_SetHasFSNameID(in_outline);
	}
	return slim_true;
}

void
TOutlineAttributes_Initialize(TOutlineAttributes *self)
{
	self->fAttrsFlag = SLIM_FLAG_NONE;
	self->fItemList = self->fLastItemPix = slim_pix_nil;
}

void
TOutlineAttributes_Finalize(TOutlineAttributes *self, TPageOutline *in_outline)
{
	TOutlineAttrItem *item;
	slim_pix item_pix, temp_pix;
	item_pix = self->fItemList;
	while(item_pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(in_outline, item_pix);
		TOutlineNameID_Tidy(&(item->fNameID));
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlocateItem(in_outline, item_pix);
		item_pix = temp_pix;
	}
}

slim_bool
TOutlineAttributesWriter_Start(TOutlineAttributesWriter *self, TPageOutline *in_outline)
{
	slim_pix pix;
	pix = TPageOutline_NewOutlineAttributes(in_outline);
	if (!pix)
		return slim_false;
	self->fOutline = in_outline;
	self->fAttrPix = pix;
	self->fCurrentPix = pix;
	self->fCurrent = TPageOutline_LockItem(in_outline, pix);
	return slim_true;
}

void
TOutlineAttributesWriter_End(TOutlineAttributesWriter *self, slim_pix *out_pix)
{
	TPageOutline *outline;
	slim_pix pix;

	outline = self->fOutline;
	pix = self->fCurrentPix;
	if (pix) {
		TPageOutline_UnlockItem(outline, pix);
	}
#if 0
	TPageOultine_DebugDumpAttr(outline, self->fAttrPix);
	SLIM_DP((""));
#endif
	if (out_pix)
		*out_pix = self->fAttrPix;
	else
		TPageOutline_DeleteAttributes(outline, self->fAttrPix);
}

slim_bool
TOutlineAttributesWriter_AppendItemX(TOutlineAttributesWriter *self, TOutlineNameID *in_nameid,
									 slim_opaque in_val, slim_int in_len, slim_bool in_offlen, slim_int in_flag)
{
	SLIM_ASSERT(self->fCurrentPix != slim_pix_nil);
	if (!TOutlineAttributes_AppendItemX(self->fCurrent, self->fOutline, in_nameid, in_val, in_len, in_offlen, in_flag))
		return slim_false;
	return slim_true;
}

slim_bool
TOutlineAttributesWriter_AppendItemNS(TOutlineAttributesWriter *self, TOutlineNameID *in_nameid,
									  slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix,
									  slim_char *in_value_s, slim_int in_value_len, slim_int in_flag)
{
	SLIM_ASSERT(self->fCurrentPix != slim_pix_nil);
	if (!TOutlineAttributes_AppendItemNS(self->fCurrent, self->fOutline, in_nameid, in_namespaceURI, in_prefix, in_value_s, in_value_len, in_flag))
		return slim_false;
	return slim_true;
}

/*
 * TOutlineAttributesReader
 */
slim_bool
TOutlineAttributesReader_Start(TOutlineAttributesReader *self, TPageOutline *in_outline, slim_pix in_attr_pix)
{
	TOutlineAttributes *attrs;

	slim_memset(self, 0, sizeof(TOutlineAttributesReader));
	if (in_attr_pix == slim_pix_nil || in_outline == slim_nil)
		return slim_false; /* no attributes */
	self->fOutline = in_outline;
	attrs = TPageOutline_LocateItem(in_outline, in_attr_pix);
	if (attrs->fLastItemPix != slim_pix_nil) { /* it means the number of items in TOutlineAttributes is > 0 */
		self->fContentString = TPageOutline_LockContentString(in_outline, 0);
	}
	self->fCurrentItemPix = attrs->fItemList;
	self->fEndItemPix = attrs->fLastItemPix;
	self->fAttrsFlag = attrs->fAttrsFlag;
	TPageOutline_UnlocateItem(in_outline, in_attr_pix);
	return slim_true;
}

void
TOutlineAttributesReader_End(TOutlineAttributesReader *self)
{
	if (self->fEndItemPix != slim_pix_nil) { /* If there's no item in TOutlineAttributes, or parameter "in_attr_pix" of TOutlineAttributesReader_Start is null, */
		TPageOutline_UnlockContentString(self->fOutline); /* this function will not execute */
	}
}

slim_bool
TOutlineAttributesReader_Next(TOutlineAttributesReader *self, TOutlineNameID **out_nameid, slim_char **out_val, slim_int *out_len)
{
	TOutlineAttrItem *item;
	slim_pix temp_pix;

	if (self->fCurrentItemPix == slim_pix_nil) {
		return slim_false;
	}

	item = TPageOutline_LocateItem(self->fOutline, self->fCurrentItemPix);
	self->fNameID = &item->fNameID;
	self->fValue.s = self->fContentString + item->fValue.off;
	self->fValue.len = item->fValue.len;
	self->fPrefixInfo = item->fPrefixInfo;
	if (out_nameid) {
		*out_nameid = self->fNameID;
	}
	if (out_val) {
		*out_val = self->fValue.s;
	}
	if (out_len) {
		*out_len = self->fValue.len;
	}

	temp_pix = self->fCurrentItemPix;
	self->fCurrentItemPix = item->fNextItemPix;
	TPageOutline_UnlocateItem(self->fOutline, temp_pix);
	return slim_true;
}

void
TOutlineAttributesReader_CurrentURIAndPrefix(TOutlineAttributesReader *self, TFixedString *out_uri, TFixedString *out_prefix)
{
	TPageOutline *outline;
	TOutlinePrefixInfo *info;
	slim_pix info_pix;

	info_pix = self->fPrefixInfo;
	if (info_pix != slim_pix_nil) {
		outline = self->fOutline;
		info = TPageOutline_LocateItem(outline, info_pix);
		if (out_uri)
			*out_uri = info->fURI;
		if (out_prefix)
			*out_prefix = info->fPrefix;
		TPageOutline_UnlocateItem(outline, info_pix);
	} else {
		if (out_uri)
			*out_uri = slim_nil;
		if (out_prefix)
			*out_prefix = slim_nil;
	}
}

/*
 * TPageOutline
 */

slim_pix
TPageOutline_NewRoot(TPageOutline *self)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_Root *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_ROOT, slim_nil, sizeof(TOutlineItem_Root));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_Root;
		item->fInputOffset = -1;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageOutline_NewElementX(TPageOutline *self, TOutlineNameID *in_nameid, slim_pix in_attr, slim_int in_offset, slim_int in_variant_flag)
{
	slim_int sz;
	slim_bool ok;
	slim_pix pix;
	TOutlineItem_Element *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_ELEMENT,
		in_nameid, sizeof(TOutlineItem_Element));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		if (in_variant_flag & SLIM_OUTLINE_VARIANT_LEAF) {
			SLIM_ASSERT(in_variant_flag == (SLIM_OUTLINE_VARIANT_LEAF|SLIM_OUTLINE_VARIANT_IMPLICIT));
			item->fType = &gSlim_OutlineType_LeafElement;
		} else if (in_variant_flag & SLIM_OUTLINE_VARIANT_IMPLICIT) {
			item->fType = &gSlim_OutlineType_ImplicitElement;
		} else {
			item->fType = &gSlim_OutlineType_Element;
		}
		ok = TOutlineNameID_Copy(&item->fNameID, in_nameid);
		item->fAttrPix = in_attr;
		item->fInputOffset = in_offset;
		TPageOutline_UnlocateItem(self, pix);
		if(!ok){
			TPageOutline_RemoveItem(self, pix);
			pix = slim_pix_nil;
		}else if(TOutlineNameID_DoesUseFS(in_nameid)){
			TPageOutline_SetHasFSNameID(self);
		}
	}
	return pix;
}

slim_pix
TPageOutline_NewSimpleElement(TPageOutline *self, TOutlineNameID *in_nameid, slim_pix in_attr, slim_int in_input_offset)
{
	slim_int sz;
	slim_bool ok;
	slim_pix pix;
	TOutlineItem_SimpleElement *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT,
		in_nameid, sizeof(TOutlineItem_SimpleElement));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_SimpleElement;
		item->fInputOffset = in_input_offset;
		ok = TOutlineNameID_Copy(&item->fNameID, in_nameid);
		item->fAttrPix = in_attr;
		TPageOutline_UnlocateItem(self, pix);
		if(!ok){
			TPageOutline_RemoveItem(self, pix);
			pix = slim_pix_nil;
		}else if(TOutlineNameID_DoesUseFS(in_nameid)){
			TPageOutline_SetHasFSNameID(self);
		}
	}
	return pix;
}

void
TOutlineItem_SimpleElement_Tidy(TOutlineItem_SimpleElement *self, TPageOutline *in_outline)
{
	TOutlineAttributes *attrs;
	slim_pix attr_pix;

	attr_pix = self->fAttrPix;
	if (attr_pix != slim_pix_nil) {
		attrs = TPageOutline_LocateItem(in_outline, attr_pix);
		TOutlineAttributes_Finalize(attrs, in_outline);
		TPageOutline_UnlocateItem(in_outline, attr_pix);
	}
	TOutlineNameID_Tidy(&self->fNameID);
}

slim_pix
TPageOutline_AppendElement(TPageOutline *self, slim_pix in_parent_pix,
						   TOutlineNameID *in_nameid,
						   slim_pix in_attr_pix, slim_int in_offset)
{
	slim_pix element_pix;

	element_pix = TPageOutline_NewElement(self, in_nameid, in_attr_pix, in_offset);
	if (element_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, element_pix);
	return element_pix;
}

static slim_pix
TPageOutline_FindPrefixInfo(TPageOutline *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix)
{
	slim_pix pix;
	TOutlinePrefixInfo *item;
	slim_bool ok;

	pix = TPageOutline_FirstChild(self, self->fPrefixInfoList);
	while(pix) {
		item = TPageOutline_LocateItem(self, pix);
		if (!item->fURI) {
			ok = (in_namespaceURI->len == 0);
		} else {
			ok = TFixedString_EqualSS(item->fURI, in_namespaceURI->s, in_namespaceURI->len);
		}
		if (ok) {
			if (!item->fPrefix) {
				if (!in_prefix->s) {
					TPageOutline_UnlocateItem(self, pix);
					return pix;
				}
			} else {
				if (TFixedString_EqualSS(item->fPrefix, in_prefix->s, in_prefix->len)) {
					TPageOutline_UnlocateItem(self, pix);
					return pix;
				}
			}
		}
		TPageOutline_UnlocateItem(self, pix);
		pix = TPageOutline_NextItem(self, pix);
	}
	return slim_pix_nil;
}

static slim_pix
TPageOutline_NewPrefixInfo(TPageOutline *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix)
{
	slim_pix pix;
	TOutlinePrefixInfo *item;
	TFixedString uri, prefix;

	pix = TPageOutline_FindPrefixInfo(self, in_namespaceURI, in_prefix);
	if (pix)
		return pix;
	if (in_namespaceURI->len > 0) {
		uri = FixedString_NewSS(in_namespaceURI->s, in_namespaceURI->len);
		if (!uri)
			return slim_pix_nil;
	} else {
		uri = slim_nil;
	}
	if (in_prefix->s) {
		prefix = FixedString_NewSS(in_prefix->s, in_prefix->len);
		if (!prefix) {
			if (uri)
				TFixedString_Delete(uri);
			return slim_pix_nil;
		}
	} else {
		prefix = slim_nil;
	}
	pix = TPageOutline_NewItem(self, sizeof(TOutlinePrefixInfo));
	if (!pix) {
		if (uri)
			TFixedString_Delete(uri);
		if (prefix)
			TFixedString_Delete(prefix);
		return slim_pix_nil;
	}
	item = TPageOutline_LocateItem(self, pix);
	item->fURI = uri;
	item->fPrefix = prefix;
	TPageOutline_UnlocateItem(self, pix);
	TPageOutline_ChainChildLast(self, self->fPrefixInfoList, pix);
	return pix;
}

TFixedString
TPageOutline_PrefixInfoPrefix(TPageOutline *self, slim_pix in_prefix_pix)
{
	TOutlinePrefixInfo *info;
	TFixedString prefix;

	if (in_prefix_pix) {
		info = TPageOutline_LocateItem(self, in_prefix_pix);
		prefix = info->fPrefix;
		TPageOutline_UnlocateItem(self, in_prefix_pix);
	} else {
		prefix = slim_nil;
	}
	return prefix;
}

void
TPageOutline_ElementURIAndPrefix(TPageOutline *self, slim_pix in_pix, TFixedString *out_uri, TFixedString *out_prefix)
{
	slim_pix info_pix;
	TOutlineItem_SimpleElement *elem;
	TOutlinePrefixInfo *info;

	elem = TPageOutline_LocateItem(self, in_pix);
	info_pix = elem->fPrefixInfo;
	TPageOutline_UnlocateItem(self, in_pix);
	if (info_pix == slim_pix_nil) {
		if (out_uri)
			*out_uri = slim_nil;
		if (out_prefix)
			*out_prefix = slim_nil;
		return;
	}
	info = TPageOutline_LocateItem(self, info_pix);
	if (out_uri)
		*out_uri = info->fURI;
	if (out_prefix)
		*out_prefix = info->fPrefix;
	TPageOutline_UnlocateItem(self, info_pix);
}

slim_pix
TPageOutline_AppendXMLElement(TPageOutline *self, slim_pix in_parent_pix,
							  TOutlineNameID *in_nameid,
							  slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix,
							  slim_pix in_attr_pix, slim_int in_offset)
{
	slim_pix element_pix, prefix_pix;
	TOutlineItem_Element *item;

	prefix_pix = TPageOutline_NewPrefixInfo(self, in_namespaceURI, in_prefix);
	if (prefix_pix == slim_pix_nil)
		return slim_pix_nil;
	element_pix = TPageOutline_NewElement(self, in_nameid, in_attr_pix, in_offset);
	if (element_pix == slim_pix_nil)
		return slim_pix_nil;
	item = TPageOutline_LocateItem(self, element_pix);
	item->fPrefixInfo = prefix_pix;
	TPageOutline_UnlocateItem(self, element_pix);
	TPageOutline_ChainChildLast(self, in_parent_pix, element_pix);
	return element_pix;
}

slim_pix
TPageOutline_NewOutlineAttributes(TPageOutline *self)
{
	slim_pix attr_pix;
	TOutlineAttributes *attrs;

	attr_pix = TPageOutline_ZeroNewItem(self, sizeof(TOutlineAttributes));
	if(attr_pix == slim_pix_nil)
		return slim_pix_nil;

	attrs = TPageOutline_LocateItem(self, attr_pix);
	TOutlineAttributes_Initialize(attrs);
	TPageOutline_UnlocateItem(self, attr_pix);
	return attr_pix;
}

void
TPageOutline_DeleteAttributes(TPageOutline *self, slim_pix in_attr_pix)
{
	TOutlineAttributes *attrs;
	TOutlineAttrItem *item;
	slim_pix item_index, temp_pix;
	if (in_attr_pix == slim_pix_nil) {
		return;
	}
	attrs = TPageOutline_LocateItem(self, in_attr_pix);
	item_index = attrs->fItemList;
	TPageOutline_UnlocateItem(self, in_attr_pix);
	while (item_index != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, item_index);
		TOutlineNameID_Tidy(&(item->fNameID));
		TPageOutline_FreeContentString(self, item->fValue.off, item->fValue.len);
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlocateItem(self, item_index);
		TPageOutline_RemoveItem(self, item_index);
		item_index = temp_pix;
	}
	TPageOutline_RemoveItem(self, in_attr_pix);
}

slim_pix
TPageOutline_NewText(TPageOutline *self, slim_int in_off, slim_int in_len, slim_int in_input_offset)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_Text *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_TEXT, slim_nil, sizeof(TOutlineItem_Text));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_Text;
		item->fInputOffset = in_input_offset;
		item->fOffset = in_off;
		item->fLength = in_len;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

static slim_pix
TPageOutline_NewNBSPText(TPageOutline *self, slim_int in_off, slim_int in_len, slim_int in_input_offset)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_Text *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_TEXT, slim_nil, sizeof(TOutlineItem_Text));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_Text_NBSP;
		item->fInputOffset = in_input_offset;
		item->fOffset = in_off;
		item->fLength = in_len;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

static slim_pix
TPageOutline_NewSHYText(TPageOutline *self, slim_int in_off, slim_int in_len, slim_int in_input_offset)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_Text *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_TEXT, slim_nil, sizeof(TOutlineItem_Text));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_Text_SHY;
		item->fInputOffset = in_input_offset;
		item->fOffset = in_off;
		item->fLength = in_len;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

static slim_pix
TPageOutline_NewComment(TPageOutline *self, slim_int in_off, slim_int in_len, slim_int in_input_offset)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_Comment *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_COMMENT, slim_nil, sizeof(TOutlineItem_Comment));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_Comment;
		item->fInputOffset = in_input_offset;
		item->fOffset = in_off;
		item->fLength = in_len;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

static slim_pix
TPageOutline_NewCDATASection(TPageOutline *self, slim_int in_off, slim_int in_len, slim_int in_input_offset)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_CDATASection *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_CDATASECTION, slim_nil, sizeof(TOutlineItem_CDATASection));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix) {
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_CDATASection;
		item->fInputOffset = in_input_offset;
		item->fOffset = in_off;
		item->fLength = in_len;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

static slim_pix
TPageOutline_NewPI(TPageOutline *self, slim_int in_target_off, slim_int in_target_len, slim_int in_data_off, slim_int in_data_len, slim_int in_input_offset)
{
	slim_int sz;
	slim_pix pix;
	TOutlineItem_PI *item;

	sz = (*self->fItemSizeProc)(SLIM_OUTLINE_TYPEID_PI, slim_nil, sizeof(TOutlineItem_PI));
	/* must use ZeroNewItem() to initialize extended part of the item */
	pix = TPageOutline_ZeroNewItem(self, sz);
	if (pix){
		item = TPageOutline_LocateItem(self, pix);
		item->fType = &gSlim_OutlineType_PI;
		item->fInputOffset = in_input_offset;
		item->fTarget.off = in_target_off;
		item->fTarget.len = in_target_len;
		item->fData.off = in_data_off;
		item->fData.len = in_data_len;
		item->fTargetType = SLIM_OUTLINE_PI_TARGET_ANON;
		item->fAuxData = slim_nil;
		TPageOutline_UnlocateItem(self, pix);
	}
	return pix;
}

/* API */

void
PageOutline_Initialize(TPageOutlineClass *in_class, TxxMLSchemaStore *in_schema_store)
{
	in_class->fSchemaStore = in_schema_store;
	in_class->fTabWidth = SLIM_OUTLINE_DEFAULT_TAB_WIDTH;
}

void
PageOutline_Finalize(TPageOutlineClass *in_class)
{
}

void
TPageOutline_Initialize(TPageOutline *in_obj, TPageOutlineClass *in_class )
{
	in_obj->fClass = in_class;
}

void
TPageOutline_Finalize(TPageOutline *self)
{
}

slim_bool 
TPageOutline_Start(TPageOutline *self, PageOutline_ItemSizeProc in_itemsize_proc )
{
	slim_pix pix;
	slim_bool ok;

	self->fFlag = SLIM_FLAG_NONE;
	self->fItemSizeProc = in_itemsize_proc;
	self->fLanguage = slim_nil;
	self->fDocTypeName = slim_nil;
	self->fDocTypePublicID = slim_nil;
	self->fDocTypeSystemID = slim_nil;
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
	self->fMimeType=slim_nil;
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/
	SLIM_FROM_PUSH(SLIM_NETDOC_FROM_DOC_TREE);
	ok = TContentString_Initialize(&self->fContentString, self->fClass->fTabWidth);
	SLIM_FROM_POP();
	if (!ok)
		return slim_false;
	self->fContentLen = 0;
	self->fOriginalCharSet = SLIM_CHARSET_UNKNOWN;

	SLIM_FROM_PUSH(SLIM_NETDOC_FROM_DOC_TREE);
	ok = TPageOutline_TreeInitialize(self);
	SLIM_FROM_POP();
	if (!ok) {
		TContentString_Finalize(&self->fContentString);
		return slim_false;
	}
	pix = TPageOutline_NewRoot(self);
	if (pix == slim_pix_nil)
		goto memory_error;
	TPageOutline_SetRoot(self, pix);
	pix = TPageOutline_NewRoot(self);
	if (pix == slim_pix_nil)
		goto memory_error;
	self->fUnchainRoot = pix;
	pix = TPageOutline_NewRoot(self);
	if (pix == slim_pix_nil)
		goto memory_error;
	self->fDeleteRoot = pix;
	pix = TPageOutline_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto memory_error;
	self->fPrefixInfoList = pix;

	pix = TPageOutline_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto memory_error;
	self->fNamedElementTree = pix;
	pix = TPageOutline_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto memory_error;
	self->fClassedElementTree = pix;

	THash_Initialize(&self->fNamedElemCIHash, SLIM_CONFIG_OL_HASHSIZE_NAMED,
					 SLIM_OFFSETOF(TOutlineGroupedElemList, fHashNext),
					 (slim_opaque)self, slim_nil,
					 TOutlineGroupedElemList_GetHashKey, TOutlineGroupedElemList_ItemHash,
					 TOutlineGroupedElemList_ExtIHash, TOutlineGroupedElemList_HashIEqual,
					 TOutlineGroupedElemList_HashLock, TOutlineGroupedElemList_HashUnlock,
					 &self->fNamedElemCIHashTable[0]);
	THash_Initialize(&self->fNamedElemCSHash, SLIM_CONFIG_OL_HASHSIZE_NAMED,
					 SLIM_OFFSETOF(TOutlineGroupedElemList, fHashNext),
					 (slim_opaque)self, slim_nil,
					 TOutlineGroupedElemList_GetHashKey, TOutlineGroupedElemList_ItemHash,
					 TOutlineGroupedElemList_ExtHash, TOutlineGroupedElemList_HashEqual,
					 TOutlineGroupedElemList_HashLock, TOutlineGroupedElemList_HashUnlock,
					 &self->fNamedElemCSHashTable[0]);
	THash_Initialize(&self->fClassedElemCIHash, SLIM_CONFIG_OL_HASHSIZE_CLASSED,
					 SLIM_OFFSETOF(TOutlineGroupedElemList, fHashNext),
					 (slim_opaque)self, slim_nil,
					 TOutlineGroupedElemList_GetHashKey, TOutlineGroupedElemList_ItemHash,
					 TOutlineGroupedElemList_ExtIHash, TOutlineGroupedElemList_HashIEqual,
					 TOutlineGroupedElemList_HashLock, TOutlineGroupedElemList_HashUnlock,
					 &self->fClassedElemCIHashTable[0]);
	THash_Initialize(&self->fClassedElemCSHash, SLIM_CONFIG_OL_HASHSIZE_CLASSED,
					 SLIM_OFFSETOF(TOutlineGroupedElemList, fHashNext),
					 (slim_opaque)self, slim_nil,
					 TOutlineGroupedElemList_GetHashKey, TOutlineGroupedElemList_ItemHash,
					 TOutlineGroupedElemList_ExtHash, TOutlineGroupedElemList_HashEqual,
					 TOutlineGroupedElemList_HashLock, TOutlineGroupedElemList_HashUnlock,
					 &self->fClassedElemCSHashTable[0]);

	return slim_true;
memory_error:
	TPageOutline_TreeFinalize(self);
	TContentString_Finalize(&self->fContentString);
	return slim_false;
}

static slim_int
TreeForeach_TidyElement(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *item = (TOutlineItem *)in_item;
	TPageOutline *outline = (TPageOutline *)in_arg;

	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		TOutlineItem_Element_Tidy(&item->uElement, outline);
		break;
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		TOutlineItem_SimpleElement_Tidy(&item->uSimpleElement, outline);
		break;
	default:
		break;
	}
	return SLIM_TREE_FOREACH_CONTINUE;
}

void
TPageOutline_DeleteNode(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	TOutlineAttributes *attrs;
	TOutlineAttrItem *attr_item;
	slim_pix attr_pix, item_index, temp_pix;
#if 0
	SLIM_DPW(("[delete node %x]", in_pix));
#endif
	item = TPageOutline_LocateItem(self, in_pix);
	TreeForeach_TidyElement(in_pix, SLIM_DOWN, item, (slim_opaque)self);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ROOT:
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		attr_pix = item->uSimpleElement.fAttrPix;
		if (attr_pix == slim_pix_nil) {
			break;
		}
		attrs = TPageOutline_LocateItem(self, attr_pix);
		item_index = attrs->fItemList;
		TPageOutline_UnlocateItem(self, attr_pix);
		while (item_index != slim_pix_nil) {
			attr_item = TPageOutline_LocateItem(self, item_index);
			TPageOutline_FreeContentString(self, attr_item->fValue.off, attr_item->fValue.len);
			temp_pix = attr_item->fNextItemPix;
			TPageOutline_UnlocateItem(self, item_index);
			TPageOutline_RemoveItem(self, item_index);
			item_index = temp_pix;
		}
		TPageOutline_RemoveItem(self, attr_pix);
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		TPageOutline_FreeContentString(self, item->uCharacterData.fOffset, item->uCharacterData.fLength);
		break;
	case SLIM_OUTLINE_TYPEID_PI:
		TPageOutline_FreeContentString(self, item->uPI.fTarget.off, item->uPI.fTarget.len);
		TPageOutline_FreeContentString(self, item->uPI.fData.off, item->uPI.fData.len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageOutline_UnlocateItem(self, in_pix);
	TPageOutline_RemoveItem(self, in_pix);
}

void
TPageOutline_Tidy(TPageOutline *self)
{
	slim_pix pix, pix2;
	TOutlinePrefixInfo *info;
	TOutlineGroupedElemList *list;

	THash_Finalize(&self->fClassedElemCSHash);
	THash_Finalize(&self->fClassedElemCIHash);
	THash_Finalize(&self->fNamedElemCSHash);
	THash_Finalize(&self->fNamedElemCIHash);

	if (TPageOutline_HasFSNameID(self)) {
		TPageOutline_Foreach1(self, slim_pix_nil, TreeForeach_TidyElement, (slim_opaque)self, slim_nil); 
		TPageOutline_Foreach1(self, self->fUnchainRoot, TreeForeach_TidyElement, (slim_opaque)self, slim_nil); 
		TPageOutline_Foreach1(self, self->fDeleteRoot, TreeForeach_TidyElement, (slim_opaque)self, slim_nil); 
	}
	pix = TPageOutline_FirstChild(self, self->fPrefixInfoList);
	while (pix != slim_pix_nil) {
		info = TPageOutline_LocateItem(self, pix);
		if (info->fURI != slim_nil) {
			TFixedString_Delete(info->fURI);
		}
		if (info->fPrefix != slim_nil) {
			TFixedString_Delete(info->fPrefix);
		}
		TPageOutline_UnlocateItem(self, pix);
		pix = TPageOutline_NextItem(self, pix);
	}
	pix = TPageOutline_FirstChild(self, self->fNamedElementTree);
	while (pix != slim_pix_nil) {
		pix2 = TPageOutline_FirstChild(self, pix);
		while (pix2 != slim_pix_nil) {
			list = TPageOutline_LocateItem(self, pix2);
			if (list->fValue != slim_nil) {
				TFixedString_Delete(list->fValue);
			}
			TPageOutline_UnlocateItem(self, pix2);
			pix2 = TPageOutline_NextItem(self, pix2);
		}
		list = TPageOutline_LocateItem(self, pix);
		if (list->fValue != slim_nil) {
			TFixedString_Delete(list->fValue);
		}
		TPageOutline_UnlocateItem(self, pix);
		pix = TPageOutline_NextItem(self, pix);
	}
	pix = TPageOutline_FirstChild(self, self->fClassedElementTree);
	while (pix != slim_pix_nil) {
		pix2 = TPageOutline_FirstChild(self, pix);
		while (pix2 != slim_pix_nil) {
			list = TPageOutline_LocateItem(self, pix2);
			if (list->fValue != slim_nil) {
				TFixedString_Delete(list->fValue);
			}
			TPageOutline_UnlocateItem(self, pix2);
			pix2 = TPageOutline_NextItem(self, pix2);
		}
		list = TPageOutline_LocateItem(self, pix);
		if (list->fValue != slim_nil) {
			TFixedString_Delete(list->fValue);
		}
		TPageOutline_UnlocateItem(self, pix);
		pix = TPageOutline_NextItem(self, pix);
	}
	TPageOutline_TreeFinalize(self);
	TContentString_Finalize(&self->fContentString);
	if (self->fLanguage != slim_nil) {
		TFixedString_Delete(self->fLanguage);
		self->fLanguage = slim_nil;
	}
	if (self->fDocTypeName != slim_nil) {
		TFixedString_Delete(self->fDocTypeName);
		self->fDocTypeName = slim_nil;
	}
	if (self->fDocTypePublicID != slim_nil) {
		TFixedString_Delete(self->fDocTypePublicID);
		self->fDocTypePublicID = slim_nil;
	}
	if (self->fDocTypeSystemID != slim_nil) {
		TFixedString_Delete(self->fDocTypeSystemID);
		self->fDocTypeSystemID = slim_nil;
	}
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
	if (self->fMimeType != slim_nil) {
		TFixedString_Delete(self->fMimeType);
		self->fMimeType = slim_nil;
	}
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/
}

slim_bool
TPageOutline_Restart(TPageOutline *self)
{
	TPageOutline_Tidy(self);
	return TPageOutline_Start(self, self->fItemSizeProc );
}

slim_pix
TPageOutline_OpenDocument(TPageOutline *self, slim_int in_mimetype)
{
	slim_pix root_pix;

	self->fMIMEType = in_mimetype;
	root_pix = TPageOutline_Root(self);
	TPageOutline_SetDOMUnreadable(self, root_pix, SLIM_UP);
	self->fDOMUnreadableOffset = SLIM_INT_MAX;
	return root_pix;
}

void
TPageOutline_CloseDocument(TPageOutline *self)
{
	SLIM_ASSERT(!(self->fFlag & SLIM_OUTLINE_CLOSEDOCUMENT));
	self->fFlag |= SLIM_OUTLINE_CLOSEDOCUMENT;
	if (!TContentString_IsEnableFreeList(&self->fContentString)) {
		TContentString_EnableFreeList(&self->fContentString);
	}
	TContentString_ShrinkByLength(&self->fContentString);
}

slim_int
TPageOutline_SetDocType(TPageOutline *self, slim_split_ss *in_name,
						slim_split_ss *in_pubid, slim_split_ss *in_sysid)
{
	TFixedString name, pubid, sysid;

	if (self->fFlag & SLIM_OUTLINE_DOCTYPE_DECLARED)
		return SLIM_E_GENERIC;

	name = pubid = sysid = slim_nil;
	if (in_name->s && in_name->len > 0) {
		name = FixedString_NewSS(in_name->s, in_name->len);
		if (name == slim_nil)
			goto nomem;
	}
	if (in_pubid->s && in_pubid->len > 0) {
		pubid = FixedString_NewSS(in_pubid->s, in_pubid->len);
		if (pubid == slim_nil)
			goto nomem;
	}
	if (in_sysid->s && in_sysid->len > 0) {
		sysid = FixedString_NewSS(in_sysid->s, in_sysid->len);
		if (sysid == slim_nil)
			goto nomem;
	}

	self->fFlag |= SLIM_OUTLINE_DOCTYPE_DECLARED;
	self->fDocTypeName = name;
	self->fDocTypePublicID = pubid;
	self->fDocTypeSystemID = sysid;
	return SLIM_E_OK;

nomem:
	if (name)
		TFixedString_Delete(name);
	if (pubid)
		TFixedString_Delete(pubid);
	if (sysid)
		TFixedString_Delete(sysid);
	return SLIM_E_NOMEM;
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageOutline_DumpContentStringFreeList(TPageOutline *self)
{
	if (TContentString_IsEnableFreeList(&self->fContentString)) {
		TContentString_DumpFreeList(&self->fContentString);
	}
}
#endif

slim_bool
TPageOutline_WriteContentStringX(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int *out_off, slim_int *out_len)
{
	slim_int flag = SLIM_CONTSTR_TEXTFLAG_NONE;

	if (in_flag & SLIM_OUTLINE_TEXTFLAG_PRE)		flag |= SLIM_CONTSTR_TEXTFLAG_PRE;
	if (in_flag & SLIM_OUTLINE_TEXTFLAG_TAB)		flag |= SLIM_CONTSTR_TEXTFLAG_TAB;
	if (in_flag & SLIM_OUTLINE_TEXTFLAG_CDATA)		flag |= SLIM_CONTSTR_TEXTFLAG_CDATA;

	return TContentString_WriteContentStringX(&self->fContentString, in_s, in_len, flag, out_off, out_len);
}

slim_bool
TPageOutline_ImportContentStringByOfflen(TPageOutline *self, TPageOutline *in_src_outline, slim_int in_off, slim_int in_len, slim_int *out_off, slim_int *out_len)
{
	slim_bool ret;

	ret = TContentString_ImportContentStringByOfflen(&self->fContentString, &in_src_outline->fContentString,
													 in_off, in_len, out_off, out_len);
	return ret;
}

void
TPageOutline_FreeContentString(TPageOutline *self, slim_int in_off, slim_int in_len)
{
	if (!TContentString_IsEnableFreeList(&self->fContentString)) {
		TContentString_EnableFreeList(&self->fContentString);
	}
	TContentString_Free(&self->fContentString, in_off, in_len);
}

slim_pix
TPageOutline_NewTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset)
{
	slim_pix text_pix;
	slim_int prev_off, written_len;

	/* write content string */
	if (!TPageOutline_WriteContentStringX(self, in_s, in_len, in_flag, &prev_off, &written_len))
		return slim_pix_nil;

	/* allocate item */
	text_pix = TPageOutline_NewText(self, prev_off, written_len, in_input_offset);
	if (text_pix == slim_pix_nil){
		return slim_pix_nil;
	}

	return text_pix;
}

slim_pix
TPageOutline_NewNBSPTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix text_pix;
	slim_int prev_off, written_len;

	/* write content string */
	if (!TPageOutline_WriteContentString(self, in_s, in_len, &prev_off, &written_len))
		return slim_pix_nil;

	/* allocate item */
	text_pix = TPageOutline_NewNBSPText(self, prev_off, written_len, in_input_offset);
	if (text_pix == slim_pix_nil){
		return slim_pix_nil;
	}

	return text_pix;
}

slim_pix
TPageOutline_NewSHYTextNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix text_pix;
	slim_int prev_off, written_len;

	/* write content string */
	if (!TPageOutline_WriteContentString(self, SLIM_T("-"), 1, &prev_off, &written_len))	/* Ugh!: */
		return slim_pix_nil;

	/* allocate item */
	text_pix = TPageOutline_NewSHYText(self, prev_off, written_len, in_input_offset);
	if (text_pix == slim_pix_nil){
		return slim_pix_nil;
	}

	return text_pix;
}

static slim_pix
TPageOutline_NewCommentNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix node_pix;
	slim_int prev_off, written_len;

	/* write content string */
	if (!TPageOutline_WriteContentStringX(self, in_s, in_len, SLIM_FLAG_NONE /* Ugh!: asis */, &prev_off, &written_len))
		return slim_pix_nil;

	/* allocate item */
	node_pix = TPageOutline_NewComment(self, prev_off, written_len, in_input_offset);
	if (node_pix == slim_pix_nil){
		TPageOutline_FreeContentString(self, prev_off, written_len);
		return slim_pix_nil;
	}
	return node_pix;
}

static slim_pix
TPageOutline_NewCDATASectionNode(TPageOutline *self, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset)
{
	slim_pix node_pix;
	slim_int prev_off, written_len;

	/* write content string */
	if (!TPageOutline_WriteContentStringX(self, in_s, in_len, in_flag, &prev_off, &written_len)) {
		return slim_pix_nil;
	}

	/* allocate item */
	node_pix = TPageOutline_NewCDATASection(self, prev_off, written_len, in_input_offset);
	if (node_pix == slim_pix_nil) {
		TPageOutline_FreeContentString(self, prev_off, written_len);
		return slim_pix_nil;
	}
	return node_pix;
}

static slim_pix
TPageOutline_NewPINode(TPageOutline *self, slim_char *in_target_s, slim_int in_target_len, slim_char *in_data_s, slim_int in_data_len, slim_int in_input_offset)
{
	slim_pix node_pix;
	slim_int target_off, target_len;
	slim_int data_off, data_len;

	/* write content string */
	if (!TPageOutline_WriteContentStringX(self, in_target_s, in_target_len, SLIM_FLAG_NONE, &target_off, &target_len)) {
		return slim_pix_nil;
	}
	if (!TPageOutline_WriteContentStringX(self, in_data_s, in_data_len, SLIM_FLAG_NONE, &data_off, &data_len)) {
		TPageOutline_FreeContentString(self, target_off, target_len);
		return slim_pix_nil;
	}

	/* allocate item */
	node_pix = TPageOutline_NewPI(self, target_off, target_len, data_off, data_len, in_input_offset);
	if (node_pix == slim_pix_nil){
		TPageOutline_FreeContentString(self, target_off, target_len);
		TPageOutline_FreeContentString(self, data_off, data_len);
		return slim_pix_nil;
	}
	return node_pix;
}

/* Utility */
slim_pix
TPageOutline_AppendText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset)
{
	slim_pix text_pix;

	text_pix = TPageOutline_NewTextNode(self, in_s, in_len, in_flag, in_input_offset);
	if(!text_pix)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, text_pix);
	return text_pix;
}

slim_pix
TPageOutline_AppendNBSPText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix text_pix;

	text_pix = TPageOutline_NewNBSPTextNode(self, in_s, in_len, in_input_offset);
	if(!text_pix)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, text_pix);
	return text_pix;
}

slim_pix
TPageOutline_AppendSHYText(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix text_pix;

	text_pix = TPageOutline_NewSHYTextNode(self, in_s, in_len, in_input_offset);
	if(!text_pix)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, text_pix);
	return text_pix;
}

slim_pix
TPageOutline_AppendComment(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_input_offset)
{
	slim_pix node_pix;

	node_pix= TPageOutline_NewCommentNode(self, in_s, in_len, in_input_offset);
	if(!node_pix)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, node_pix);
	return node_pix;
}

slim_pix
TPageOutline_AppendCDATASection(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_s, slim_int in_len, slim_int in_flag, slim_int in_input_offset)
{
	slim_pix node_pix;

	node_pix= TPageOutline_NewCDATASectionNode(self, in_s, in_len, in_flag, in_input_offset);
	if (!node_pix) {
		return slim_pix_nil;
	}
	TPageOutline_ChainChildLast(self, in_parent_pix, node_pix);
	return node_pix;
}

slim_pix
TPageOutline_AppendPI(TPageOutline *self, slim_pix in_parent_pix, slim_char *in_target_s, slim_int in_target_len, slim_char *in_data_s, slim_int in_data_len, slim_int in_input_offset)
{
	slim_pix node_pix;

	node_pix= TPageOutline_NewPINode(self, in_target_s, in_target_len, in_data_s, in_data_len, in_input_offset);
	if(!node_pix)
		return slim_pix_nil;
	TPageOutline_ChainChildLast(self, in_parent_pix, node_pix);
	return node_pix;
}

void
TPageOutline_ModifyText(TPageOutline *self, slim_pix in_text_pix, slim_int in_new_off, slim_int in_new_len,
					   slim_int *out_old_off, slim_int *out_old_len)
{
	TOutlineItem *item;

	item = TPageOutline_LocateItem(self, in_text_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
		item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
	*out_old_off = item->uCharacterData.fOffset;
	*out_old_len = item->uCharacterData.fLength;
	item->uCharacterData.fOffset = in_new_off;
	item->uCharacterData.fLength = in_new_len;
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT) {
		/* Ugh!: nbsp, shy */
		if (item->uObject.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
			item->uObject.fType = TOutlineItemTypeByID(SLIM_OUTLINE_TYPEID_TEXT, SLIM_FLAG_NONE);
		} else if (item->uObject.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_SHY) {
			item->uObject.fType = TOutlineItemTypeByID(SLIM_OUTLINE_TYPEID_TEXT, SLIM_FLAG_NONE);
		}
	}
	TPageOutline_UnlocateItem(self, in_text_pix);
}

void
TPageOutline_ModifyPIData(TPageOutline *self, slim_pix in_text_pix, slim_int in_new_off, slim_int in_new_len,
					   slim_int *out_old_off, slim_int *out_old_len)
{
	TOutlineItem *item;

	item = TPageOutline_LocateItem(self, in_text_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_PI);
	*out_old_off = item->uPI.fData.off;
	*out_old_len = item->uPI.fData.len;
	item->uPI.fData.off = in_new_off;
	item->uPI.fData.len = in_new_len;
	TPageOutline_UnlocateItem(self, in_text_pix);
}

slim_int
TPageOutline_ItemTypeID(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem_Object *item;
	slim_int type;

	SLIM_ASSERT(in_pix);
	item = TPageOutline_LocateItem(self, in_pix);
	type = item->fType->fID;
	TPageOutline_UnlocateItem(self, in_pix);
	return type;
}

slim_pix
TPageOutline_ElementAttrPix(TPageOutline *self, slim_pix in_elem_pix)
{
	TOutlineItem *item;
	slim_pix attr_pix;
	item = TPageOutline_LocateItem(self, in_elem_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
					|| item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT);
	attr_pix = item->uSimpleElement.fAttrPix;
	TPageOutline_UnlocateItem(self, in_elem_pix);
	return attr_pix;
}

static slim_bool
PageOutline_CatTextChildren_FormatText(TString inout_str, TStringFormatCookie *inout_format, slim_split_ss *in_ss, slim_int in_flag, slim_bool in_is_last)
{
	slim_int cur_len;
	slim_bool zap, ok;
	slim_split_ss ss[2];

	zap = (in_flag & SLIM_OUTLINE_CATTEXT_ZAP);
	ss[0] = *in_ss;
	cur_len = TStringFormatCookie_CurrentLength(inout_format);
	if(zap){
		if (cur_len == 0 &&
		    ss[0].len > 0 && slim_iswhite(ss[0].s[0])){
			slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
		}
		if (in_is_last &&
		    ss[0].len > 0 && slim_iswhite(ss[0].s[ss[0].len-1])){
			slim_rsplbefore_span_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
		}
	}
	if(in_flag & SLIM_OUTLINE_CATTEXT_SQUEEZE){
		ok = TString_FormatSqueezedSS(inout_str, inout_format, ss[0].s, ss[0].len, slim_false);
	}else{
		ok = TString_FormatSS(inout_str, inout_format, ss[0].s, ss[0].len);
	}
	return ok;
}


/* concatenate text nodes even a NBSP node (only the first appeared serial siblings). */ 
slim_int
TPageOutline_CatTextChildren(TPageOutline *self, slim_pix in_pix, TString *out_str, slim_int *out_len, slim_int in_flag)
{
	slim_pix pix, next_pix;
	TOutlineItem *item, *next_item;
	TString str;
	TStringFormatCookie format;
	slim_char *contstr;
	slim_bool is_last, ok = slim_true, is_text, is_nbsp;
	slim_split_ss ss;
	slim_int str_len;

	pix = TPageOutline_FirstChild(self, in_pix);
	if(!pix)
		return SLIM_E_NOTFOUND;

	is_text = slim_false;
	while (pix) {
		item = TPageOutline_LocateItem(self, pix);
		is_text = (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
			item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
		TPageOutline_UnlocateItem(self, pix);
		if(is_text)
			break;
		pix = TPageOutline_NextItem(self, pix);
	}

	if(!is_text)
		return SLIM_E_NOTFOUND;

	str = String_NewSS(slim_nil, 0);
	if(!str)
		return SLIM_E_NOMEM;

	contstr = TPageOutline_LockContentString(self, 0);
	TString_ContinueFormat(str, &format, 0);
	while (pix) {
		next_pix = TPageOutline_NextItem(self, pix);
		item = TPageOutline_LockItem(self, pix);
		is_text = (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
			item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
		
		if(is_text){
			if(!next_pix)
				is_last = slim_true;
			else{
				next_item = TPageOutline_LocateItem(self, next_pix);
				is_last = (next_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_TEXT &&
					next_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_CDATASECTION);
				TPageOutline_UnlocateItem(self, next_pix);
			}
		
			is_nbsp = (item->uObject.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_NBSP);
			SLIM_SPLIT_SS_SET(ss, contstr + item->uText.fOffset, item->uText.fLength);
			
			if(is_nbsp){
				ok = TString_FormatSS(str, &format, ss.s, ss.len);
			}else{
				ok = PageOutline_CatTextChildren_FormatText(str, &format, &ss, in_flag, is_last);
			}
		}
		TPageOutline_UnlockItem(self, pix);
		if (!ok)
			break;
		pix = next_pix;
	}
	str_len = TString_EndFormat(str, &format);
	TPageOutline_UnlockContentString(self);
	if(!ok){
		TString_Delete(str);
		return SLIM_E_NOMEM;
	}
	if (out_len) {
		*out_len = str_len;
	}
	*out_str = str;
	return SLIM_E_OK;
}

void
TPageOutline_NormalizeTextChildren(TPageOutline *self, slim_pix in_pix)
{
	slim_pix next_pix, pix;
	TOutlineItem *next_item, *item;
	slim_bool modified;

	next_pix = TPageOutline_LastChild(self, in_pix);
	if (next_pix == slim_pix_nil)
		return;
	pix = TPageOutline_PrevItem(self, next_pix);
	while (pix){
		modified = slim_false;
		item = TPageOutline_LocateItem(self, pix);
		next_item = TPageOutline_LocateItem(self, next_pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT
		    && !(item->uObject.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY))
		    && next_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT
		    && !(next_item->uObject.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY))
			){
			if (item->uText.fOffset + item->uText.fLength == next_item->uText.fOffset){
				item->uText.fLength += next_item->uText.fLength;
				modified = slim_true;
			}
		}
		TPageOutline_UnlocateItem(self, next_pix);
		TPageOutline_UnlocateItem(self, pix);
		if (modified)
			TPageOutline_RemoveItem(self, next_pix);
		next_pix = pix;
		pix = TPageOutline_PrevItem(self, next_pix);
	}
}


struct OutlineElementFindBySS_Arg{
	slim_pix fStartPix;
	slim_split_ss fSS;
	slim_int fxxMLID;
};

static slim_int
Tree_Foreach_FindElement( slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg )
{
	struct OutlineElementFindBySS_Arg *arg = (struct OutlineElementFindBySS_Arg *)in_arg;
	TOutlineItem *item = (TOutlineItem *)in_item;

	if ((item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT
			&& item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT)
	    || in_pix == arg->fStartPix )
		return SLIM_TREE_FOREACH_CONTINUE;

	return (TOutlineNameID_MatchByX(&item->uSimpleElement.fNameID, arg->fSS.s, arg->fSS.len, arg->fxxMLID, slim_true))
		? SLIM_TREE_FOREACH_BREAK : SLIM_TREE_FOREACH_CONTINUE;
}

slim_bool
TPageOutline_FindElementByX(TPageOutline *self, slim_pix in_pix, slim_char *in_s, slim_int in_len_or_tkid, slim_int in_xxml_id, slim_pix *out_pix, slim_bool in_ancestor )
{
	struct OutlineElementFindBySS_Arg arg;
	arg.fStartPix = in_pix;
	arg.fSS.s = in_s;
	arg.fSS.len = in_len_or_tkid;
	arg.fxxMLID = in_xxml_id;
	if(in_ancestor){
		return TPageOutline_ForeachA(self, in_pix, Tree_Foreach_FindElement,
					     (slim_opaque)&arg, out_pix );
	}else{
		return TPageOutline_Foreach1(self, in_pix, Tree_Foreach_FindElement,
					     (slim_opaque)&arg, out_pix );
	}
}

slim_bool
TPageOutline_FindAttributeByX(TPageOutline *self, slim_pix in_attr_pix, slim_char *in_attr_name,
							  slim_int in_attr_name_len_or_tkid, slim_int in_xxml_id,
							  slim_int *out_off, slim_int *out_len,
							  TOutlineItem *in_elem, slim_char *in_cont_str, slim_int *out_attr_val_info)
{
	TOutlineAttributes *attr;
	slim_pix attr_pix, item_index, temp_pix;
	TOutlineAttrItem *item = slim_nil;

	SLIM_ASSERT(SLIM_IF_THEN((out_attr_val_info != slim_nil), (in_elem != slim_nil && in_cont_str != slim_nil)));

	attr_pix = in_attr_pix;
	if (attr_pix != slim_pix_nil) {
		attr = TPageOutline_LocateItem(self, attr_pix);
		item_index = attr->fItemList;
		TPageOutline_UnlocateItem(self, attr_pix);
		while(item_index != slim_pix_nil) {
			item = TPageOutline_LocateItem(self, item_index);
			if (TOutlineNameID_MatchByX(&item->fNameID, in_attr_name, in_attr_name_len_or_tkid, in_xxml_id, slim_false)) {
				break;
			}
			temp_pix = item->fNextItemPix;
			TPageOutline_UnlocateItem(self, item_index);
			item_index = temp_pix;
		}
		if (item_index != slim_pix_nil) {
			if (out_off != slim_nil)
				*out_off = item->fValue.off;
			if (out_len != slim_nil)
				*out_len = item->fValue.len;
			if (out_attr_val_info != slim_nil) {
				*out_attr_val_info = TOutlineNameID_AttrValInfo(&in_elem->uSimpleElement.fNameID,
					&item->fNameID, in_cont_str + item->fValue.off, item->fValue.len);
			}
			TPageOutline_UnlocateItem(self, item_index);
			return slim_true;
		}
	}
	return slim_false;
}

slim_pix
TPageOutline_FindAttribute(TPageOutline *self, slim_pix in_attr_pix, slim_char *in_name_s, slim_int in_name_len,
	slim_int *out_off, slim_int *out_len)
{
	TOutlineAttributes *attrs;
	TOutlineAttrItem *item;
	slim_pix item_index, temp_pix;
	slim_split_ss ss;
	slim_bool match;

	if (in_attr_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	attrs = TPageOutline_LocateItem(self, in_attr_pix);
	item_index = attrs->fItemList;
	TPageOutline_UnlocateItem(self, in_attr_pix);
	while (item_index != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, item_index);
		if (TOutlineNameID_LockAttribute(&(item->fNameID), &ss)) {
			match = slim_ss_istreq_ss(in_name_s, in_name_len, ss.s, ss.len);
			TOutlineNameID_UnlockAttribute(&(item->fNameID));
			if (match) {
				if(out_off) *out_off = item->fValue.off;
				if(out_len) *out_len = item->fValue.len;
				TPageOutline_UnlocateItem(self, item_index);
				return item_index;
			}
		}
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlocateItem(self, item_index);
		item_index = temp_pix;
	}
	return slim_pix_nil;
}

slim_pix
TPageOutline_FindAttributeNS(TPageOutline *self, slim_pix in_attr_pix, slim_split_ss *in_uri, slim_split_ss *in_localname,
	slim_int *out_off, slim_int *out_len)
{
	TOutlineAttributes *attrs;
	TOutlineAttrItem *item;
	slim_pix item_index, temp_pix;
	slim_split_ss ss;
	slim_bool match;
	TOutlinePrefixInfo *info;
	TFixedString uri;

	if (in_attr_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	attrs = TPageOutline_LocateItem(self, in_attr_pix);
	item_index = attrs->fItemList;
	TPageOutline_UnlocateItem(self, in_attr_pix);
	while (item_index != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, item_index);
		if (TOutlineNameID_LockAttribute(&(item->fNameID), &ss)) {
			match = slim_ss_streq_ss(in_localname->s, in_localname->len, ss.s, ss.len);
			TOutlineNameID_UnlockAttribute(&(item->fNameID));
			if (match) {
				if (item->fPrefixInfo) {
					info = TPageOutline_LocateItem(self, item->fPrefixInfo);
					uri = info->fURI;
					TPageOutline_UnlocateItem(self, item->fPrefixInfo);
				} else {
					uri = slim_nil;
				}
				if (uri) {
					match = TFixedString_EqualSS(uri, in_uri->s, in_uri->len);
				} else {
					match = (in_uri->len == 0);
				}
 				if (match) {
					if(out_off) {
						*out_off = item->fValue.off;
					}
					if(out_len) {
						*out_len = item->fValue.len;
					}
					TPageOutline_UnlocateItem(self, item_index);
					return item_index;
				}
			}
		}
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlocateItem(self, item_index);
		item_index = temp_pix;
	}
	return slim_pix_nil;
}

slim_bool
TPageOutline_FindSpecialAttribute(TPageOutline *self, slim_int in_kind, TOutlineNameID *in_elem,
								  slim_pix *inout_attr_pix, slim_int *out_off, slim_int *out_len,
								  slim_int *out_ml_attr_ex_flag, slim_int *out_attrs_flag)
{
	TOutlineAttributes *attrs;
	slim_pix attr_pix, item_index, temp_pix;
	slim_int kind, ml_attr_ex_flag;
	TOutlineAttrItem *item = slim_nil;

	SLIM_ASSERT(inout_attr_pix != slim_nil);
	if (*inout_attr_pix == slim_pix_nil) {
		return slim_false;
	}
	attr_pix = *inout_attr_pix;

	attrs = TPageOutline_LocateItem(self, attr_pix);
	if (attrs->fAttrsFlag & in_kind) {
		item_index = attrs->fItemList;
		while (item_index != slim_pix_nil) {
			item = TPageOutline_LocateItem(self, item_index);	/*~vist() return the address of item*/
			kind = TOutlineNameID_CheckSpecialAttr(in_elem, &item->fNameID, &ml_attr_ex_flag);
			if (kind & in_kind) {
				if (out_ml_attr_ex_flag != slim_nil) {
					*out_ml_attr_ex_flag = ml_attr_ex_flag;
				}
				break;
			}
			temp_pix = item->fNextItemPix;
			TPageOutline_UnlocateItem(self, item_index);
			item_index = temp_pix;
		}
		if (item_index != slim_pix_nil) {
			*inout_attr_pix = attr_pix;
			if (out_off != slim_nil) {
				*out_off = item->fValue.off;
			}
			if (out_len != slim_nil) {
				*out_len = item->fValue.len;
			}
			if (out_attrs_flag != slim_nil) {
				*out_attrs_flag = attrs->fAttrsFlag;
			}
			TPageOutline_UnlocateItem(self, item_index);
			TPageOutline_UnlocateItem(self, attr_pix);
			return slim_true;
		}
		attrs->fAttrsFlag &= ~in_kind;
	}
	TPageOutline_UnlocateItem(self, attr_pix);
	return slim_false;
}

slim_bool
TPageOutline_FindElementAttributeByX(TPageOutline *self, slim_pix in_elem_pix, slim_char *in_s, slim_int in_len_or_tkid, slim_int in_xxml_id, slim_int *out_off, slim_int *out_len)
{
	TOutlineItem *item;
	slim_pix attr_pix;

	if(!in_elem_pix)
		return slim_false;
	item = TPageOutline_LocateItem(self, in_elem_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		attr_pix = item->uSimpleElement.fAttrPix;
		break;
	default:
		attr_pix = slim_pix_nil;
		break;
	}
	TPageOutline_UnlocateItem(self, in_elem_pix);
	return TPageOutline_FindAttributeByX(self,
		attr_pix, in_s, in_len_or_tkid, in_xxml_id, out_off, out_len,
		slim_nil, slim_nil, slim_nil);
}

slim_bool
TPageOutline_FindElemAttrNS(TPageOutline *self, slim_pix in_elem_pix, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_int *out_off, slim_int *out_len)
{
	TOutlineItem *item;
	slim_bool found;

	item = TPageOutline_LocateItem(self, in_elem_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		found = TPageOutline_FindAttributeNS(self, item->uSimpleElement.fAttrPix, in_uri, in_localname, out_off, out_len) != slim_pix_nil;
		break;
	default:
		found = slim_false;
		break;
	}
	TPageOutline_UnlocateItem(self, in_elem_pix);
	return found;
}

slim_bool
TPageOutline_FindElemSpecialAttr(TPageOutline *self, slim_pix in_elem_pix, slim_int in_kind,
								 slim_pix *inout_attr_pix, slim_int *out_off, slim_int *out_len,
								 slim_int *out_ml_attr_ex_flag, slim_int *out_attrs_flag)
{
	TOutlineItem *item;
	slim_pix attr_pix;
	slim_bool found;

	item = TPageOutline_LocateItem(self, in_elem_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		if (inout_attr_pix != slim_nil) {
			if (*inout_attr_pix == slim_pix_nil)
				*inout_attr_pix = item->uSimpleElement.fAttrPix;
			found = TPageOutline_FindSpecialAttribute(self, in_kind, &item->uSimpleElement.fNameID,
				inout_attr_pix, out_off, out_len, out_ml_attr_ex_flag, out_attrs_flag);
		} else {
			attr_pix = item->uSimpleElement.fAttrPix;
			found = TPageOutline_FindSpecialAttribute(self, in_kind, &item->uSimpleElement.fNameID,
				&attr_pix, out_off, out_len, out_ml_attr_ex_flag, out_attrs_flag);
		}
		break;
	default:
		found = slim_false;
		break;
	}
	TPageOutline_UnlocateItem(self, in_elem_pix);
	return found;
}

slim_bool
TPageOutline_AppendAttributeNS(TPageOutline *self, slim_pix in_elem_pix, slim_pix in_last_attr_pix,
							   slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, TOutlineNameID *in_nameid,
							   slim_char *in_value_s, slim_int in_value_len, slim_int in_flag)
{
	TOutlineItem *item;
	slim_pix new_pix;
	TOutlineAttributes *attrs;
	slim_bool result;

	if (in_last_attr_pix != slim_pix_nil) {
		attrs = TPageOutline_LockItem(self, in_last_attr_pix);
		if (in_namespaceURI != slim_nil) {
			result = TOutlineAttributes_AppendItemNS(attrs, self, in_nameid,
				in_namespaceURI, in_prefix, in_value_s, in_value_len, in_flag);
		} else {
			result = TOutlineAttributes_AppendItem(attrs, self, in_nameid,
				in_value_s, in_value_len, in_flag);
		}
		TPageOutline_UnlockItem(self, in_last_attr_pix);
		if (!result) {
			return slim_false;
		}
	} else {
		/* append new pix */
		new_pix = TPageOutline_NewOutlineAttributes(self);
		if (new_pix == slim_pix_nil) {
			return slim_false;
		}
		attrs = TPageOutline_LockItem(self, new_pix);
		if (in_namespaceURI != slim_nil) {
			result = TOutlineAttributes_AppendItemNS(attrs, self, in_nameid,
				in_namespaceURI, in_prefix, in_value_s, in_value_len, in_flag);
		} else {
			result = TOutlineAttributes_AppendItem(attrs, self, in_nameid,
				in_value_s, in_value_len, in_flag);
		}
		TPageOutline_UnlockItem(self, new_pix);
		if (!result) {
			TPageOutline_RemoveItem(self, new_pix);
			return slim_false;
		}
		item = TPageOutline_LocateItem(self, in_elem_pix);
		SLIM_ASSERT(item->uSimpleElement.fAttrPix == slim_pix_nil);
		item->uSimpleElement.fAttrPix = new_pix;
		TPageOutline_UnlocateItem(self, in_elem_pix);
	}
	return slim_true;
}

/* NOTE: in_attr_pix is removed in this function, so caller should not remove it. */
slim_bool
TPageOutline_MergeElementAttribute(TPageOutline *self, slim_pix in_elem_pix, slim_pix in_attr_pix)
{
	/* rewrite */
	TOutlineAttributes *src_attrs, *dst_attrs;
	TOutlineItem *item;
	TOutlineAttrItem *src_attr_item, *dst_attr_item, *pre_item;
	slim_pix dst_attr_pix, src_attr_pix, src_index, dst_index, temp_pix, pre_pix;

	if(!in_attr_pix)
		return slim_true;
	dst_attr_pix = TPageOutline_ElementAttrPix(self, in_elem_pix);
	if (!dst_attr_pix) {
		item = TPageOutline_LocateItem(self, in_elem_pix);
		item->uSimpleElement.fAttrPix = in_attr_pix;
		TPageOutline_UnlocateItem(self, in_elem_pix);
		return slim_true;
	}
	src_attr_pix = in_attr_pix;

	src_attrs = TPageOutline_LockItem(self, src_attr_pix);
	dst_attrs = TPageOutline_LockItem(self, dst_attr_pix);
	src_index = src_attrs->fItemList;
	while (src_index != slim_pix_nil) { /* Delete attribute item which is the same to the src. */
		src_attr_item = TPageOutline_LockItem(self, src_index);
		if (TOutlineNameID_IsAvailable(&src_attr_item->fNameID)) {
			pre_pix = slim_pix_nil;
			dst_index = dst_attrs->fItemList;
			while (dst_index != slim_pix_nil) {
				dst_attr_item = TPageOutline_LockItem(self, dst_index);
				temp_pix = dst_attr_item->fNextItemPix;
				if(TOutlineNameID_Equal(&dst_attr_item->fNameID, &src_attr_item->fNameID, slim_false)) {
					if (dst_attr_item->fNextItemPix == slim_pix_nil ) { /* Delete the item. */
						SLIM_ASSERT(dst_attrs->fLastItemPix == dst_index);
						dst_attrs->fLastItemPix = pre_pix; /* this is the last one! */						
					}
					if (pre_pix != slim_pix_nil) {
						pre_item = TPageOutline_LockItem(self, pre_pix);
						pre_item->fNextItemPix = dst_attr_item->fNextItemPix;
						TPageOutline_UnlockItem(self, pre_pix);
					} else {
						dst_attrs->fItemList = dst_attr_item->fNextItemPix;
					}
					TOutlineAttrItem_Tidy(dst_attr_item, self);
					TPageOutline_UnlockItem(self, dst_index);
					TPageOutline_RemoveItem(self, dst_index);
					break;
				}
				TPageOutline_UnlockItem(self, dst_index);
				pre_pix = dst_index;
				dst_index = temp_pix;
			}
		}
		temp_pix = src_attr_item->fNextItemPix;
		TPageOutline_UnlockItem(self, src_index);
		src_index = temp_pix;
	} 

	if (dst_attrs->fLastItemPix != slim_pix_nil) {
		dst_attr_item = TPageOutline_LocateItem(self, dst_attrs->fLastItemPix);
		dst_attr_item->fNextItemPix = src_attrs->fItemList; /* append source list to dest list. */
		TPageOutline_UnlocateItem(self, dst_attrs->fLastItemPix);
	} else {
		dst_attrs->fLastItemPix = src_attrs->fItemList; /* append source list to dest list. */
	}
	if (dst_attrs->fItemList == slim_pix_nil) {
		dst_attrs->fItemList = src_attrs->fItemList; /* append source list to dest list. */
	}
	dst_attrs->fLastItemPix = src_attrs->fLastItemPix;
	dst_attrs->fAttrsFlag |= src_attrs->fAttrsFlag;

	TPageOutline_UnlockItem(self, dst_attr_pix);
	TPageOutline_UnlockItem(self, src_attr_pix);
	TPageOutline_RemoveItem(self, src_attr_pix);
	return slim_true;
}

TString
TPageOutline_AttributesToString(TPageOutline *self, slim_pix in_attr_pix)
{
	TString str;
	slim_bool ok;
	TStringFormatCookie format;
	slim_split_ss ss;
	TOutlineAttributesReader reader;
	slim_int len;
	slim_char *val;
	TOutlineNameID *id;

	str = String_NewSS(slim_nil, 0);
	if(!str)
		return slim_nil;

	if (in_attr_pix == slim_pix_nil)
		return str;

	TString_ContinueFormat(str, &format, 0);
	ok = slim_true;
	TOutlineAttributesReader_Start(&reader, self, in_attr_pix);
	while(TOutlineAttributesReader_Next(&reader, &id, &val, &len)){
		if(TOutlineNameID_Lock(id, slim_false, &ss)){
			ok = TString_FormatSS(str, &format, ss.s, ss.len);
			ok = ok && TString_FormatCS(str, &format, SLIM_T(" = \""));
			ok = ok && TString_FormatSS(str, &format, val, len);
			ok = ok && TString_FormatCS(str, &format, SLIM_T("\" "));
			TOutlineNameID_Unlock(id, slim_false);
			if(!ok)
				break;
		}
	}
	TOutlineAttributesReader_End(&reader);
	TString_EndFormat(str, &format);

	return str;
}

slim_int
TPageOutline_ElemAttrsLength(TPageOutline *self, slim_pix in_pix)
{
	/* the length of available attributes */
	TOutlineItem_SimpleElement *elem;
	slim_pix attrs_pix, item_pix, temp_pix;
	TOutlineAttributes *attrs;
	slim_int available;
	TOutlineAttrItem *item;

	elem = TPageOutline_LocateItem(self, in_pix);
	attrs_pix = elem->fAttrPix;
	TPageOutline_UnlocateItem(self, in_pix);
	available = 0;
	if (attrs_pix ==slim_pix_nil) {
		return 0;
	}
	attrs = TPageOutline_LocateItem(self, attrs_pix);
	item_pix = attrs->fItemList;
	TPageOutline_UnlocateItem(self, attrs_pix);
	while(item_pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, item_pix);
		if (TOutlineNameID_IsAvailable(&(item->fNameID))) {
				available++;
		}
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlocateItem(self, item_pix);
		item_pix = temp_pix;
	}
	return available;
}

static slim_bool
TPageOutline_ImportPrefixInfo(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_src_prefix_pix, slim_pix *out_prefix_pix)
{
	TOutlinePrefixInfo *info;
	slim_split_ss uri_ss, prefix_ss;
	slim_pix prefix_pix;

	if (in_src_prefix_pix == slim_pix_nil) {
		*out_prefix_pix = slim_pix_nil;
		return slim_true;
	} else if (self == in_src_outline) {
		*out_prefix_pix = in_src_prefix_pix;
		return slim_true;
	}
	
	info = TPageOutline_LockItem(in_src_outline, in_src_prefix_pix);
	
	if (info->fURI) {
		SLIM_SPLIT_SS_SET(uri_ss, TFixedString_Lock(info->fURI), TFixedString_Length(info->fURI));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	if (info->fPrefix) {
		SLIM_SPLIT_SS_SET(prefix_ss, TFixedString_Lock(info->fPrefix), TFixedString_Length(info->fPrefix));
	} else {
		SLIM_SPLIT_SS_SET(prefix_ss, slim_nil, 0);
	}

	prefix_pix = TPageOutline_NewPrefixInfo(self, &uri_ss, &prefix_ss);
	
	if (info->fURI)
		TFixedString_Unlock(info->fURI);
	
	if (info->fPrefix)
		TFixedString_Unlock(info->fPrefix);
	
	TPageOutline_UnlockItem(in_src_outline, in_src_prefix_pix);

	if (prefix_pix == slim_pix_nil)
		return slim_false;
	else {
		*out_prefix_pix = prefix_pix;
		return slim_true;
	}
}

static slim_bool
TPageOutline_ImportAttributes(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_attr_pix, slim_pix *out_attr_pix)
{
	TOutlineAttributes *src_attrs, *dst_attrs;	
	TOutlineAttrItem *item, *dst_item;
	slim_int off, len;
	slim_pix prefix_pix, item_pix, temp_pix, dst_attr_pix;

	if (in_attr_pix == slim_pix_nil) {
		*out_attr_pix = slim_pix_nil;
		return slim_true;
	}
	dst_attr_pix = TPageOutline_NewOutlineAttributes(self);
	if (dst_attr_pix == slim_pix_nil) {
		return slim_false;
	}
	src_attrs = TPageOutline_LockItem(in_src_outline, in_attr_pix);
	dst_attrs = TPageOutline_LockItem(self, dst_attr_pix);
	item_pix = src_attrs->fItemList;
	while (item_pix != slim_pix_nil) { /* Append src to dst */
		item = TPageOutline_LockItem(in_src_outline, item_pix);
		if (!TOutlineNameID_IsAvailable(&item->fNameID)) {
			temp_pix = item->fNextItemPix;
			TPageOutline_UnlockItem(in_src_outline, item_pix);
			item_pix = temp_pix;
			continue;
		}
		if (!TPageOutline_ImportPrefixInfo(self, in_src_outline, item->fPrefixInfo, &prefix_pix)) {
			TPageOutline_UnlockItem(in_src_outline, item_pix);
			goto memory_error;
		}
		if (!TPageOutline_ImportContentStringByOfflen(self, in_src_outline, item->fValue.off, item->fValue.len, &off, &len)) {
			TPageOutline_UnlockItem(in_src_outline, item_pix);
			goto memory_error;
		}
		if (!TOutlineAttributes_AppendItemX(dst_attrs, self, &item->fNameID, (slim_opaque)off, len, slim_true, 0)) {
			TPageOutline_UnlockItem(in_src_outline, item_pix);
			goto memory_error;
		}
		dst_item = TPageOutline_LocateItem(self, dst_attrs->fItemList);	/*Appended item is at the head of TOutlineAttributes */
		dst_item->fPrefixInfo = prefix_pix;
		TPageOutline_UnlocateItem(self, dst_attrs->fItemList);
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlockItem(in_src_outline, item_pix);
		item_pix = temp_pix;
	}
	dst_attrs->fAttrsFlag = (src_attrs->fAttrsFlag & SLIM_MLAT_FLAG_ALL);
	TPageOutline_UnlockItem(self, dst_attr_pix);
	TPageOutline_UnlockItem(in_src_outline, in_attr_pix);
	*out_attr_pix = dst_attr_pix;
	return slim_true;
memory_error:
	TPageOutline_UnlockItem(self, dst_attr_pix);
	TPageOutline_UnlockItem(in_src_outline, in_attr_pix);
	if (dst_attr_pix)
		TPageOutline_DeleteAttributes(self, dst_attr_pix);
	return slim_false;
}

slim_pix
TPageOutline_ImportElement(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_elem_pix)
{
	TOutlineItem_Element *element, *new_element;
	slim_pix attr_pix, elem_pix, prefix_pix;

	element = TPageOutline_LockItem(in_src_outline, in_elem_pix);
	if (!TPageOutline_ImportAttributes(self, in_src_outline, element->fAttrPix, &attr_pix)) {
		TPageOutline_UnlockItem(in_src_outline, in_elem_pix);
		return slim_pix_nil;
	}
	elem_pix = TPageOutline_NewElement(self, &element->fNameID, attr_pix, -1);
	if (elem_pix == slim_pix_nil) {
		TPageOutline_DeleteAttributes(self, attr_pix);
	} else {
		if (TPageOutline_ImportPrefixInfo(self, in_src_outline, element->fPrefixInfo, &prefix_pix)) {
			new_element = TPageOutline_LocateItem(self, elem_pix);
			new_element->fPrefixInfo = prefix_pix;
			TPageOutline_UnlocateItem(self, elem_pix);
		} else {
			TPageOutline_DeleteNode(self, elem_pix);
			elem_pix = slim_pix_nil;
		}
	}
	TPageOutline_UnlockItem(in_src_outline, in_elem_pix);
	return elem_pix;
}

slim_pix
TPageOutline_ImportSimpleElement(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_elem_pix)
{
	TOutlineItem_SimpleElement *element, *new_element;
	slim_pix attr_pix, elem_pix, prefix_pix;

	element = TPageOutline_LockItem(in_src_outline, in_elem_pix);
	if (!TPageOutline_ImportAttributes(self, in_src_outline, element->fAttrPix, &attr_pix)) {
		TPageOutline_UnlockItem(in_src_outline, in_elem_pix);
		return slim_pix_nil;
	}
	elem_pix = TPageOutline_NewSimpleElement(self, &element->fNameID, attr_pix, -1);
	if (elem_pix == slim_pix_nil) {
		TPageOutline_DeleteAttributes(self, attr_pix);
	} else {
		if (TPageOutline_ImportPrefixInfo(self, in_src_outline, element->fPrefixInfo, &prefix_pix)) {
			new_element = TPageOutline_LocateItem(self, elem_pix);
			new_element->fPrefixInfo = prefix_pix;
			TPageOutline_UnlocateItem(self, elem_pix);
		} else {
			TPageOutline_DeleteNode(self, elem_pix);
			elem_pix = slim_pix_nil;
		}
	}
	TPageOutline_UnlockItem(in_src_outline, in_elem_pix);
	return elem_pix;
}

slim_pix
TPageOutline_ImportTextNode(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix)
{
	TOutlineItem_Text *text;
	slim_pix text_pix;
	slim_bool ok;
	slim_int variant_flag, off, len;

	text = TPageOutline_LockItem(in_src_outline, in_pix);
	variant_flag = text->fType->fVariantFlag;
	ok = TPageOutline_ImportContentStringByOfflen(self, in_src_outline, text->fOffset, text->fLength, &off, &len);
	TPageOutline_UnlockItem(in_src_outline, in_pix);
	if (!ok)
		return slim_pix_nil;
	if (variant_flag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
		text_pix = TPageOutline_NewNBSPText(self, off, len, -1);
	} else if (variant_flag & SLIM_OUTLINE_TEXTVARIANT_SHY) {
		text_pix = TPageOutline_NewSHYText(self, off, len, -1);
	} else {
		text_pix = TPageOutline_NewText(self, off, len, -1);
	}
	if (text_pix == slim_pix_nil) {
		TPageOutline_FreeContentString(self, off, len);
		return slim_pix_nil;
	}
	return text_pix;
}

slim_pix
TPageOutline_ImportComment(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix)
{
	TOutlineItem_Comment *comment;
	slim_pix comment_pix;
	slim_bool ok;
	slim_int off, len;

	comment = TPageOutline_LockItem(in_src_outline, in_pix);
	ok = TPageOutline_ImportContentStringByOfflen(self, in_src_outline, comment->fOffset, comment->fLength, &off, &len);
	TPageOutline_UnlockItem(in_src_outline, in_pix);
	if (!ok)
		return slim_pix_nil;
	comment_pix = TPageOutline_NewComment(self, off, len, -1);
	if (comment_pix == slim_pix_nil) {
		TPageOutline_FreeContentString(self, off, len);
		return slim_pix_nil;
	}
	return comment_pix;
}

slim_pix
TPageOutline_ImportCDATASection(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix)
{
	TOutlineItem_CDATASection *cdata_section;
	slim_pix cdata_section_pix;
	slim_bool ok;
	slim_int off, len;

	cdata_section = TPageOutline_LockItem(in_src_outline, in_pix);
	ok = TPageOutline_ImportContentStringByOfflen(self, in_src_outline, cdata_section->fOffset, cdata_section->fLength, &off, &len);
	TPageOutline_UnlockItem(in_src_outline, in_pix);
	if (!ok) {
		return slim_pix_nil;
	}
	cdata_section_pix = TPageOutline_NewCDATASection(self, off, len, -1);
	if (cdata_section_pix == slim_pix_nil) {
		TPageOutline_FreeContentString(self, off, len);
		return slim_pix_nil;
	}
	return cdata_section_pix;
}

slim_pix
TPageOutline_ImportPI(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_src_pix)
{
	TOutlineItem_PI *src_pi;
	slim_pix pi_pix;
	slim_offlen target, data;

	src_pi = TPageOutline_LockItem(in_src_outline, in_src_pix);
	if (!TPageOutline_ImportContentStringByOfflen(self, in_src_outline, src_pi->fTarget.off, src_pi->fTarget.len, &target.off, &target.len)) {
		TPageOutline_UnlockItem(in_src_outline, in_src_pix);
		return slim_pix_nil;
	}
	if (!TPageOutline_ImportContentStringByOfflen(self, in_src_outline, src_pi->fData.off, src_pi->fData.len, &data.off, &data.len)) {
		TPageOutline_FreeContentString(self, target.off, target.len);
		TPageOutline_UnlockItem(in_src_outline, in_src_pix);
		return slim_pix_nil;
	}
	TPageOutline_UnlockItem(in_src_outline, in_src_pix);
	pi_pix = TPageOutline_NewPI(self, target.off, target.len, data.off, data.len, -1);
	if (pi_pix == slim_pix_nil) {
		TPageOutline_FreeContentString(self, target.off, target.len);
		TPageOutline_FreeContentString(self, data.off, data.len);
		return slim_pix_nil;
	}
	return pi_pix;
}

slim_int
TPageOutline_ImportNode(TPageOutline *self, TPageOutline *in_src_outline, slim_pix in_pix, slim_pix *out_pix)
{
	slim_pix pix;

	switch (TPageOutline_ItemTypeID(in_src_outline, in_pix)) {
	case SLIM_OUTLINE_TYPEID_ROOT:
		if (TPageOutline_Root(in_src_outline) == in_pix) {
			return SLIM_E_NOTSUPPORTED;
		} else {
			pix = TPageOutline_NewRoot(self);
		}
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		pix = TPageOutline_ImportElement(self, in_src_outline, in_pix);
		break;
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		pix = TPageOutline_ImportSimpleElement(self, in_src_outline, in_pix);
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
		pix = TPageOutline_ImportTextNode(self, in_src_outline, in_pix);
		break;
	case SLIM_OUTLINE_TYPEID_COMMENT:
		pix = TPageOutline_ImportComment(self, in_src_outline, in_pix);
		break;
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		pix = TPageOutline_ImportCDATASection(self, in_src_outline, in_pix);
		break;
	case SLIM_OUTLINE_TYPEID_PI:
		pix = TPageOutline_ImportPI(self, in_src_outline, in_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_NOTSUPPORTED;
	}
	if (!pix)
		return SLIM_E_NOMEM;
	*out_pix = pix;
	return SLIM_E_OK;
}

/*
 * OutlineNodeList
 */

static slim_pix
TOutlineNodeList_NthItem(TOutlineNodeList *self, slim_int in_nth)
{
	slim_pix pix;
	pix = TPageOutline_FirstChild(self->fOutline, self->fRootPix);
	while(pix && in_nth > 0){
		pix = TPageOutline_NextItem(self->fOutline, pix);
		in_nth--;
	}
	return pix;
}

slim_bool
TOutlineNodeList_Append(TOutlineNodeList *self, slim_pix in_node_pix)
{
	slim_pix new_pix, *item;

	SLIM_ASSERT(in_node_pix != slim_pix_nil);
	new_pix = TPageOutline_ZeroNewItem(self->fOutline, sizeof(slim_pix));
	if(!new_pix)
		return slim_false;
	item = TPageOutline_LocateItem(self->fOutline, new_pix);
	*item = in_node_pix;
	TPageOutline_UnlocateItem(self->fOutline, new_pix);
	TPageOutline_ChainChildLast(self->fOutline, self->fRootPix, new_pix);
	self->fLength++;
	return slim_true;
}

slim_bool
TOutlineNodeList_Initialize(TOutlineNodeList *self, TPageOutline *in_outline)
{
	self->fRootPix = TPageOutline_ZeroNewItem(in_outline, 1);
	if(!self->fRootPix)
		return slim_false;
	self->fOutline = in_outline;
	self->fLength = 0;
	return slim_true;
}

void
TOutlineNodeList_Finalize(TOutlineNodeList *self)
{
	slim_pix pix, next;
	pix = TPageOutline_FirstChild(self->fOutline, self->fRootPix);
	while(pix){
		next = TPageOutline_NextItem(self->fOutline, pix);
		TPageOutline_RemoveItem(self->fOutline, pix);
		pix = next;
	}
	TPageOutline_RemoveItem(self->fOutline, self->fRootPix);
}

TOutlineNodeList *
OutlineNodeList_New(TPageOutline *in_outline)
{
	TOutlineNodeList *self;
	self = slim_memory_alloc(sizeof(*self));
	if(!self)
		return slim_nil;

	if(!TOutlineNodeList_Initialize(self, in_outline)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

SLIM_API slim_pix
TOutlineNodeList_NthNode(TOutlineNodeList *self, slim_int in_nth)
{
	slim_pix pix, node_pix;
	pix = TOutlineNodeList_NthItem(self, in_nth);
	if(!pix)
		return slim_pix_nil;
	node_pix = *(slim_pix *)TPageOutline_LocateItem(self->fOutline, pix);
	TPageOutline_UnlocateItem(self->fOutline, pix);
	return node_pix;
}

SLIM_API void
TOutlineNodeList_Delete(TOutlineNodeList *self)
{
	TOutlineNodeList_Finalize(self);
	slim_memory_free(self);
}

slim_bool
TPageOutline_IsAncestorOf(TPageOutline *self, slim_pix in_ancestor_pix, slim_pix in_descendant_pix)
{
	while (in_descendant_pix != slim_pix_nil) {
		if (in_descendant_pix == in_ancestor_pix)
			return slim_true;
		in_descendant_pix = TPageOutline_ParentItem(self, in_descendant_pix);
	}
	return slim_false;
}

static void
TPageOutline_CompareDocumentPosition_ResetFlag(TPageOutline *self, slim_pix in_this_pix)
{
	slim_pix pix;
	TOutlineItem *item;

	pix = in_this_pix;
	while (pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, pix);

		switch (item->uObject.fType->fID) {
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			SLIM_ASSERT(item->uElement.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND);
			item->uElement.fFlag &= ~SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND;
			break;
		case SLIM_OUTLINE_TYPEID_ROOT:
			SLIM_ASSERT(item->uRoot.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND);
			item->uRoot.fFlag &= ~SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND;
			break;
		default:
			SLIM_ASSERT_MSG(slim_false, "never reach.");
		};

		TPageOutline_UnlocateItem(self, pix);
		pix = TPageOutline_ParentItem(self, pix);
	}

	item = TPageOutline_LocateItem(self, in_this_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		SLIM_ASSERT(item->uElement.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS);
		item->uElement.fFlag &= ~SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS;
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
		SLIM_ASSERT(item->uRoot.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS);
		item->uRoot.fFlag &= ~SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS;
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "never reach.");
	};
	TPageOutline_UnlocateItem(self, in_this_pix);

}

slim_int
TPageOutline_CompareDocumentPosition(TPageOutline *self, slim_pix in_this_pix, slim_int in_this_attr_hash, slim_pix in_element_pix, slim_int in_element_attr_hash)
{
	slim_pix pix, prev_pix;
	TOutlineItem *item;
	slim_int flag, result;

	/* check same element */
	if (in_this_pix == in_element_pix) {
		if (in_this_attr_hash != 0 && in_element_attr_hash != 0) {
			/* Both this and element are Attribute */
			result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC;
			result |= in_this_attr_hash < in_element_attr_hash ? SLIM_OUTLINEITEM_DOCUMENT_POSITION_PRECEDING : SLIM_OUTLINEITEM_DOCUMENT_POSITION_FOLLOWING;
			return result;
		} else if (in_this_attr_hash != 0) {
			/* this is Attribute */
			return SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINS | SLIM_OUTLINEITEM_DOCUMENT_POSITION_PRECEDING;
		} else if (in_element_attr_hash != 0) {
			/* this is Element */
			return SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINED_BY | SLIM_OUTLINEITEM_DOCUMENT_POSITION_FOLLOWING;
		}
		/* for safety */
		return SLIM_OUTLINEITEM_DOCUMENT_POSITION_NONE;
	}

	/* set THIS flag */
	item = TPageOutline_LocateItem(self, in_this_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		item->uElement.fFlag |= SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS;
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
		item->uRoot.fFlag |= SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS;
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "never reach.");
	};
	TPageOutline_UnlocateItem(self, in_this_pix);

	/* set FOUND flag */
	pix = in_this_pix;
	while (pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, pix);

		switch (item->uObject.fType->fID) {
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			SLIM_ASSERT(!(item->uElement.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND));
			item->uElement.fFlag |= SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND;
			break;
		case SLIM_OUTLINE_TYPEID_ROOT:
			SLIM_ASSERT(!(item->uRoot.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND));
			item->uRoot.fFlag |= SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND;
			break;
		default:
			SLIM_ASSERT_MSG(slim_false, "never reach.");
		};

		TPageOutline_UnlocateItem(self, pix);

		pix = TPageOutline_ParentItem(self, pix);
	}

	/* check foothold */
	item = TPageOutline_LocateItem(self, in_element_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		flag = item->uElement.fFlag;
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
		flag = item->uRoot.fFlag;
		break;
	default:
		SLIM_ASSERT_MSG(slim_false, "never reach.");
		/* for safety */
		flag = SLIM_FLAG_NONE;
	};
	TPageOutline_UnlocateItem(self, in_element_pix);
	if (flag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND) {
		TPageOutline_CompareDocumentPosition_ResetFlag(self, in_this_pix);
		result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_PRECEDING;
		if (in_element_attr_hash == 0) {
			result |= SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINS;
		}
		return result;
	}

	/* find THIS and FOUND flag from in_element_pix */
	pix = in_element_pix;
	prev_pix = slim_pix_nil; /* previous pix (a child of trav_pix) */
	while (pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			flag = item->uElement.fFlag;
			break;
		case SLIM_OUTLINE_TYPEID_ROOT:
			flag = item->uRoot.fFlag;
			break;
		default:
			SLIM_ASSERT_MSG(slim_false, "never reach.");
			/* for safety */
			flag = SLIM_FLAG_NONE;
		};
		TPageOutline_UnlocateItem(self, pix);

		if (flag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS ||
			flag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND) {
			break;
		}

		prev_pix = pix;
		pix = TPageOutline_ParentItem(self, pix);
	}

	if (pix == slim_pix_nil) {
		/* NOT FOUND */
		result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_DISCONNECTED;
	} else if (flag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_THIS) {
		/* contained_by */
		result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_FOLLOWING;
		if (in_this_attr_hash == 0) {
			result |= SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINED_BY;
		}
	} else if (flag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND) {
		/* follow or preceding*/
		pix = prev_pix;
		while (pix != slim_pix_nil) {
			item = TPageOutline_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
				if (item->uElement.fFlag & SLIM_OUTLINEITEM_COMPAREDOCUMENT_FOUND) {
					TPageOutline_UnlocateItem(self, pix);
					break;
				}
			}
			TPageOutline_UnlocateItem(self, pix);
			pix = TPageOutline_NextItem(self, pix);
		}
		if (pix == slim_pix_nil) {
			/* follows */
			result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_FOLLOWING;
		} else {
			/* preceding */
			result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_PRECEDING;
		}
	} else {
		SLIM_ASSERT_MSG(slim_false, "never reach.");
		/* for safety */
		result = SLIM_OUTLINEITEM_DOCUMENT_POSITION_NONE;
	}

	/* reset */
	TPageOutline_CompareDocumentPosition_ResetFlag(self, in_this_pix);

	return result;
}

slim_bool
TPageOutline_IsPrecedingSiblingOf(TPageOutline *self, slim_pix in_preceding_pix, slim_pix in_following_pix)
{
	if (TPageOutline_ParentItem(self, in_preceding_pix) != TPageOutline_ParentItem(self, in_following_pix))
		return slim_false;
	while (in_following_pix != slim_pix_nil) {
		if (in_following_pix == in_preceding_pix)
			return slim_true;
		in_following_pix = TPageOutline_PrevItem(self, in_following_pix);
	}
	return slim_false;
}

slim_bool
TPageOutline_IsDescendantOf(TPageOutline *self, slim_pix in_pix, slim_pix in_ancestor1_pix, slim_pix in_ancestor2_pix)
{
	slim_pix ancestor_pix;
	ancestor_pix = in_ancestor1_pix;
	do {
		if (TPageOutline_IsAncestorOf(self, ancestor_pix, in_pix))
			return slim_true;
		if (ancestor_pix == in_ancestor2_pix)
			break;
		ancestor_pix = TPageOutline_NextItem(self, ancestor_pix);
	} while(ancestor_pix != slim_pix_nil);
	SLIM_ASSERT(ancestor_pix != slim_pix_nil);
	return slim_false;
}

slim_bool
TPageOutline_IsLeafNode(TPageOutline *self, slim_pix in_pix)
{
	slim_bool result = slim_false;
	TOutlineItem *item;
	
	item = TPageOutline_LocateItem(self, in_pix);
	if (item->uObject.fType->fVariantFlag & SLIM_OUTLINE_VARIANT_LEAF)
		result = slim_true;
	TPageOutline_UnlocateItem(self, in_pix);

	return result;
}

slim_pix
TPageOutline_FindAncestorByElement(TPageOutline *self, slim_pix in_pix, slim_pix in_element_pix)
{
	slim_pix pix;
	TOutlineItem *item;

	if (in_element_pix == slim_pix_nil)
		return slim_pix_nil;
	pix = TPageOutline_ParentItem(self, in_pix);
	while(pix) {
		item = TPageOutline_LocateItem(self, pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT) {
			TPageOutline_UnlocateItem(self, pix);
			return slim_pix_nil;
		} else if ((item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) &&
			(item->uElement.fEditorElement == in_element_pix)) {
			TPageOutline_UnlocateItem(self, pix);
			return pix;
		}
		TPageOutline_UnlocateItem(self, pix);
		pix = TPageOutline_ParentItem(self, pix);
	}
	return slim_pix_nil;
}

slim_bool
TPageOutline_CheckInsertBefore(TPageOutline *self, slim_pix in_parent_pix, slim_pix in_before_this,
							   slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	slim_pix pix;

	if ((in_before_this != slim_pix_nil) && TPageOutline_ParentItem(self, in_before_this) != in_parent_pix)
		return slim_false;
	if (TPageOutline_IsLeafNode(self, in_parent_pix))
		return slim_false;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return slim_true;
	if (TPageOutline_IsDescendantOf(self, in_parent_pix, in_child_start_pix, in_child_end_pix))
		return slim_false;
	pix = in_child_start_pix;
	do {
		if (TPageOutline_IsAncestorOf(self, pix, in_before_this))
			return slim_false;
	} while((pix != in_child_end_pix) && (pix = TPageOutline_NextItem(self, pix)) != slim_pix_nil);
	return slim_true;
}

slim_bool
TPageOutline_CheckRemoveChild(TPageOutline *self, slim_pix in_parent_pix,
							  slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return slim_true;
	if (TPageOutline_ParentItem(self, in_child_start_pix) != in_parent_pix)
		return slim_false;
	if (TPageOutline_ParentItem(self, in_child_end_pix) != in_parent_pix)
		return slim_false;
	return slim_true;
}

slim_int
TPageOutline_CheckReplaceChild(TPageOutline *self, slim_pix in_parent_pix,
							   slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix)
{
	slim_pix pix;

	if (TPageOutline_ParentItem(self, in_old_pix) != in_parent_pix)
		return slim_false;
	if (TPageOutline_IsLeafNode(self, in_parent_pix))
		return slim_false;
	if (in_child_start_pix == slim_pix_nil || in_child_end_pix == slim_pix_nil)
		return slim_true;
	pix = in_child_start_pix;
	do {
		if (TPageOutline_IsAncestorOf(self, pix, in_old_pix))
			return slim_false;
	} while((pix != in_child_end_pix) && (pix = TPageOutline_NextItem(self, pix)) != slim_pix_nil);
	return slim_true;
}

void
TPageOutline_Unreadable(TPageOutline *self, slim_pix *out_pix, slim_int *out_dir)
{
	slim_pix pix;

	if (self->fFlag & SLIM_OUTLINE_HOLD_UNREADABLE) {
		*out_pix = self->fUnreadablePix;
		*out_dir = self->fUnreadableDir;
		return;
	}
	/* get next item */
	if (self->fUnreadableDir == SLIM_DOWN) {
		pix = TPageOutline_FirstChild(self, self->fUnreadablePix);
		if (pix == slim_pix_nil) {
			*out_pix = self->fUnreadablePix;
			*out_dir = SLIM_UP;
		} else {
			*out_pix = pix;
			*out_dir = SLIM_DOWN;
		}
	} else {
		SLIM_ASSERT(self->fUnreadableDir == SLIM_UP);
		pix = TPageOutline_NextItem(self, self->fUnreadablePix);
		if (pix == slim_pix_nil) {
			*out_pix = TPageOutline_ParentItem(self, self->fUnreadablePix);
			*out_dir = SLIM_UP;
			SLIM_ASSERT(SLIM_IF_THEN(*out_pix == slim_pix_nil, self->fUnreadablePix == TPageOutline_Root(self)));
		} else {
			*out_pix = pix;
			*out_dir = SLIM_DOWN;
		}
	}
}

void
TPageOutline_Readable(TPageOutline *self, slim_pix *out_pix, slim_int *out_dir)
{
	slim_pix pix;

	if (!(self->fFlag & SLIM_OUTLINE_HOLD_UNREADABLE)) {
		*out_pix = self->fUnreadablePix;
		*out_dir = self->fUnreadableDir;
		return;
	}
	/* get prev item */
	if (self->fUnreadableDir == SLIM_DOWN) {
		pix = TPageOutline_PrevItem(self, self->fUnreadablePix);
		if (pix == slim_pix_nil) {
			*out_pix = TPageOutline_ParentItem(self, self->fUnreadablePix);
			*out_dir = SLIM_DOWN;
		} else {
			*out_pix = pix;
			*out_dir = SLIM_UP;
		}
	} else {
		SLIM_ASSERT(self->fUnreadableDir == SLIM_UP);
		if (self->fUnreadablePix == slim_pix_nil) {
			*out_pix = TPageOutline_Root(self);
			*out_dir = SLIM_UP;
			return;
		}
		pix = TPageOutline_LastChild(self, self->fUnreadablePix);
		if (pix == slim_pix_nil) {
			*out_pix = self->fUnreadablePix;
			*out_dir = SLIM_DOWN;
		} else {
			*out_pix = pix;
			*out_dir = SLIM_UP;
		}
	}
}

slim_bool
TPageOutline_IsDOMUnreadableNode(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	slim_bool b;

	item = TPageOutline_LocateItem(self, in_pix);
	b = TPageOutline_IsDOMUnreadableItem(self, item);
	TPageOutline_UnlocateItem(self, in_pix);
	return b;
}

slim_bool
TPageOutline_IsDOMReadableNode(TPageOutline *self, slim_pix in_pix)
{
	TOutlineItem *item;
	slim_bool b;

	item = TPageOutline_LocateItem(self, in_pix);
	b = TPageOutline_IsDOMReadableItem(self, item);
	TPageOutline_UnlocateItem(self, in_pix);
	return b;
}

slim_pix
TPageOutline_DOMFirstChild(TPageOutline *self, slim_pix in_pix)
{
	slim_pix result_pix;

	result_pix = TPageOutline_FirstChild(self, in_pix);
	if (result_pix != slim_pix_nil && TPageOutline_IsDOMUnreadableNode(self, result_pix)) {
		result_pix = slim_pix_nil;
	}
	return result_pix;
}

slim_pix
TPageOutline_DOMLastChild(TPageOutline *self, slim_pix in_pix)
{
	slim_pix result_pix;

	result_pix = TPageOutline_LastChild(self, in_pix);
	while (result_pix != slim_pix_nil) {
		if (TPageOutline_IsDOMReadableNode(self, result_pix)) {
			break;
		}
		result_pix = TPageOutline_PrevItem(self, result_pix);
	}
	return result_pix;
}

slim_pix
TPageOutline_DOMNextItem(TPageOutline *self, slim_pix in_pix)
{
	slim_pix result_pix;

	result_pix = TPageOutline_NextItem(self, in_pix);
	if (result_pix != slim_pix_nil && TPageOutline_IsDOMUnreadableNode(self, result_pix)) {
		result_pix = slim_pix_nil;
	}
	return result_pix;
}

slim_pix
TPageOutline_DOMPrevItem(TPageOutline *self, slim_pix in_pix)
{
	slim_pix result_pix;

	result_pix = TPageOutline_PrevItem(self, in_pix);
	SLIM_ASSERT(result_pix == slim_pix_nil || TPageOutline_IsDOMReadableNode(self, result_pix));
	return result_pix;
}

void
TPageOutline_PrepareAppendChild(TPageOutline *self, slim_pix in_pix, slim_pix *out_pix, slim_pix *out_before_this)
{
	slim_pix before_this, pix;

	before_this = slim_pix_nil;
	pix = TPageOutline_LastChild(self, in_pix);
	while (pix != slim_pix_nil) {
		if (TPageOutline_IsDOMReadableNode(self, pix)) {
			break;
		}
		before_this = pix;
		pix = TPageOutline_PrevItem(self, pix);
	}
	*out_pix = in_pix;
	*out_before_this = before_this;
}


/*
 * list of grouped elements with special attributes
 */

slim_pix
TPageOutline_FindGroupedElemListByFS(TPageOutline *self, THash *in_hash, TFixedString in_fs)
{
	TOutlineGroupedElemList *list;
	slim_opaque *table;
	slim_pix pix, next_pix;

#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	in_hash->fFinds++;
	in_hash->fSkips++;
#endif	
	table = (slim_opaque *)((slim_byte *)in_hash + in_hash->fTableOffset);
	if (in_hash->fTableSizeMask)
		pix = (slim_pix)table[TFixedString_Hash(in_fs) & in_hash->fTableSizeMask];
	else
		pix = (slim_pix)table[SLIM_POSITIVE_MOD(TFixedString_Hash(in_fs), in_hash->fTableSize)];
	while (pix != slim_pix_nil) {
		list = TPageOutline_LocateItem(self, pix);
		if (TFixedString_EqualFS(list->fValue, in_fs)) {
			TPageOutline_UnlocateItem(self, pix);
			return pix;
		}
		next_pix = (slim_pix)(list->fHashNext);
		TPageOutline_UnlocateItem(self, pix);
		pix = next_pix;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
		in_hash->fSkips++;
#endif	
	}
	return slim_pix_nil;
}

slim_pix
TPageOutline_FindGroupedElemListBySS(TPageOutline *self, THash *in_hash, slim_split_ss *in_ss)
{
	TOutlineGroupedElemArg arg;

	arg.fFS = slim_nil;
	arg.fSS = in_ss;
	return (slim_pix)THash_Find1(in_hash, (slim_opaque)&arg, slim_nil);
}

static slim_pix
TPageOutline_AddGroupedElemList(TPageOutline *self, slim_pix in_root_pix,
								THash *in_cs_hash, THash *in_ci_hash,
								slim_char *in_value, slim_int in_value_len)
{
	TOutlineGroupedElemArg arg;
	TOutlineGroupedElemList *cs_list, *ci_list;
	TFixedString cs_value, ci_value;
	slim_split_ss ss;
	slim_pix cs_list_pix, ci_list_pix;
	slim_int cs_hash, ci_hash;

	cs_value = ci_value = slim_nil;
	cs_list_pix = ci_list_pix = slim_pix_nil;

	arg.fFS = slim_nil;
	arg.fSS = &ss;
	SLIM_SPLIT_SS_SET(ss, in_value, in_value_len);
	cs_list_pix = (slim_pix)THash_Find1(in_cs_hash, (slim_opaque)&arg, &cs_hash);
	if (cs_list_pix == slim_pix_nil) {
		cs_value = FixedString_NewSS(in_value, in_value_len);
		if (cs_value == slim_nil)
			goto memory_error;
		cs_list_pix = TPageOutline_NewItem(self, sizeof(TOutlineGroupedElemList));
		if (cs_list_pix == slim_pix_nil)
			goto memory_error;
		ci_list_pix = (slim_pix)THash_Find1(in_ci_hash, (slim_opaque)&arg, &ci_hash);
		if (ci_list_pix == slim_pix_nil) {
			ci_value = FixedString_NewSSLower(in_value, in_value_len);
			if (ci_value == slim_nil)
				goto memory_error;
			ci_list_pix = TPageOutline_NewItem(self, sizeof(TOutlineGroupedElemList));
			if (ci_list_pix == slim_pix_nil)
				goto memory_error;

			ci_list = TPageOutline_LocateItem(self, ci_list_pix);
			ci_list->fValue = ci_value;
			ci_list->fNumOfInfo = 0;
			THash_Insert1(in_ci_hash, (slim_opaque)ci_list_pix, ci_list, ci_hash);
			TPageOutline_UnlocateItem(self, ci_list_pix);
			TPageOutline_ChainChildLast(self, in_root_pix, ci_list_pix);
		}

		cs_list = TPageOutline_LocateItem(self, cs_list_pix);
		cs_list->fValue = cs_value;
		cs_list->fNumOfInfo = 0;
		THash_Insert1(in_cs_hash, (slim_opaque)cs_list_pix, cs_list, cs_hash);
		TPageOutline_UnlocateItem(self, cs_list_pix);
		TPageOutline_ChainChildLast(self, ci_list_pix, cs_list_pix);
	}
	return cs_list_pix;

memory_error:
	if (ci_value != slim_nil) {
		TFixedString_Delete(ci_value);
	}
	if (cs_value != slim_nil) {
		TFixedString_Delete(cs_value);
	}
	if (ci_list_pix != slim_pix_nil) {
		TPageOutline_RemoveItem(self, ci_list_pix);
	}
	if (cs_list_pix != slim_pix_nil) {
		TPageOutline_RemoveItem(self, cs_list_pix);
	}
	return slim_pix_nil;
}

static void
TPageOutline_RemoveGroupedElemList(TPageOutline *self, THash *in_cs_hash, THash *in_ci_hash,
								   slim_pix in_cs_list_pix)
{
	TOutlineGroupedElemList *list;
	slim_pix ci_list_pix;

	ci_list_pix = TPageOutline_ParentItem(self, in_cs_list_pix);
	SLIM_ASSERT(ci_list_pix != slim_pix_nil);

	THash_Remove1(in_cs_hash, (slim_opaque)in_cs_list_pix);
	list = TPageOutline_LocateItem(self, in_cs_list_pix);
	if (list->fValue != slim_nil) {
		TFixedString_Delete(list->fValue);
	}
	TPageOutline_UnlocateItem(self, in_cs_list_pix);
	TPageOutline_RemoveItem(self, in_cs_list_pix);

	if (TPageOutline_FirstChild(self, ci_list_pix) == slim_pix_nil) {
		THash_Remove1(in_ci_hash, (slim_opaque)ci_list_pix);
		list = TPageOutline_LocateItem(self, ci_list_pix);
		if (list->fValue != slim_nil) {
			TFixedString_Delete(list->fValue);
		}
		TPageOutline_UnlocateItem(self, ci_list_pix);
		TPageOutline_RemoveItem(self, ci_list_pix);
	}
}

slim_pix
TPageOutline_FindGroupedElemInfo(TPageOutline *self, slim_pix in_list_pix, slim_bool in_sensitive_list,
								 slim_pix in_start_info_pix, slim_int in_src, slim_int in_ml_attr_ex_flag,
								 slim_pix *out_elem_pix)
{
	TOutlineGroupedElemInfo *info;
	slim_pix cs_list_pix, info_pix, elem_pix;
	slim_bool found;

	if (in_sensitive_list) {
		cs_list_pix = in_list_pix;
	} else if (in_start_info_pix != slim_pix_nil) {
		cs_list_pix = TPageOutline_ParentItem(self, in_start_info_pix);
	} else {
		cs_list_pix = TPageOutline_FirstChild(self, in_list_pix);
	}
	SLIM_ASSERT(cs_list_pix != slim_pix_nil);
	if (in_start_info_pix != slim_pix_nil) {
		info_pix = TPageOutline_NextItem(self, in_start_info_pix);
	} else {
		info_pix = TPageOutline_FirstChild(self, cs_list_pix);
	}
	for (;;) {
		if (info_pix == slim_pix_nil) {
			if (in_sensitive_list)
				return slim_pix_nil;
			cs_list_pix = TPageOutline_NextItem(self, cs_list_pix);
			if (cs_list_pix == slim_pix_nil)
				return slim_pix_nil;
			info_pix = TPageOutline_FirstChild(self, cs_list_pix);
			continue;
		}
		info = TPageOutline_LocateItem(self, info_pix);
		found = (info->fSrc & in_src);
		if (in_ml_attr_ex_flag != SLIM_FLAG_NONE)
			found = found && (info->fFlag & in_ml_attr_ex_flag);
		elem_pix = info->fElemPix;
		TPageOutline_UnlocateItem(self, info_pix);
		if (found) {
			if (out_elem_pix != slim_nil)
				*out_elem_pix = elem_pix;
			return info_pix;
		}
		info_pix = TPageOutline_NextItem(self, info_pix);
	}
	return slim_pix_nil;
}

slim_pix
TPageOutline_FindGroupedElemInfo2(TPageOutline *self, slim_pix in_list_pix, slim_bool in_sensitive_list,
								  slim_pix in_start_info_pix, slim_pix in_elem_pix, slim_int in_elem_gen,
								  slim_int in_method, slim_int in_src, slim_int in_ml_attr_ex_flag,
								  slim_pix *out_elem_pix)
{
	TOutlineGroupedElemInfo *info;
	slim_pix cs_list_pix, info_pix, elem_pix, pix;
	slim_int gen_diff;
	slim_bool found;

	if (in_sensitive_list) {
		cs_list_pix = in_list_pix;
	} else if (in_start_info_pix != slim_pix_nil) {
		cs_list_pix = TPageOutline_ParentItem(self, in_start_info_pix);
	} else {
		cs_list_pix = TPageOutline_FirstChild(self, in_list_pix);
	}
	SLIM_ASSERT(cs_list_pix != slim_pix_nil);
	if (in_start_info_pix != slim_pix_nil) {
		info_pix = TPageOutline_NextItem(self, in_start_info_pix);
	} else {
		info_pix = TPageOutline_FirstChild(self, cs_list_pix);
	}
	for (;;) {
		if (info_pix == slim_pix_nil) {
			if (in_sensitive_list)
				return slim_pix_nil;
			cs_list_pix = TPageOutline_NextItem(self, cs_list_pix);
			if (cs_list_pix == slim_pix_nil)
				return slim_pix_nil;
			info_pix = TPageOutline_FirstChild(self, cs_list_pix);
			continue;
		}
		info = TPageOutline_LocateItem(self, info_pix);
		found = (info->fSrc & in_src);
		if (in_ml_attr_ex_flag != SLIM_FLAG_NONE)
			found = found && (info->fFlag & in_ml_attr_ex_flag);
		elem_pix = info->fElemPix;
		TPageOutline_UnlocateItem(self, info_pix);
		if (found && in_method != SLIM_OLGREL_FIND_ANY) {
			if (info->fElemPix == in_elem_pix) {
				found = (in_method & SLIM_OLGREL_FIND_SELF);
			} else {
				found = slim_false;
				if ((in_method & SLIM_OLGREL_FIND_ANCESTOR) && !found) {
					gen_diff = in_elem_gen - info->fGeneration;
					if (gen_diff > 0) {
						pix = TPageOutline_ParentItem(self, in_elem_pix);
						for (;;) {
							SLIM_ASSERT(pix != slim_pix_nil);
							if (--gen_diff == 0) {
								found = (pix == info->fElemPix);
								break;
							}
							pix = TPageOutline_ParentItem(self, pix);
						}
					}/*		found = (in_elem_gen > info->fGeneration && TPageOutline_IsAncestorOf(self, info->fElemPix, in_elem_pix)); */
				}
				if ((in_method & SLIM_OLGREL_FIND_DESCENDANT) && !found) {
					gen_diff = info->fGeneration - in_elem_gen;
					if (gen_diff > 0) {
						pix = TPageOutline_ParentItem(self, info->fElemPix);
						for (;;) {
							SLIM_ASSERT(pix != slim_pix_nil);
							if (--gen_diff == 0) {
								found = (pix == in_elem_pix);
								break;
							}
							pix = TPageOutline_ParentItem(self, pix);
						}
					}/*		found = (in_elem_gen < info->fGeneration && TPageOutline_IsAncestorOf(self, in_elem_pix, info->fElemPix)); */
				}
				if (in_method & SLIM_OLGREL_FIND_PRECSIBLING) {
					found = found || (in_elem_gen == info->fGeneration && TPageOutline_IsPrecedingSiblingOf(self, info->fElemPix, in_elem_pix));
				}
			}
		}
		if (found) {
			if (out_elem_pix != slim_nil)
				*out_elem_pix = elem_pix;
			return info_pix;
		}
		info_pix = TPageOutline_NextItem(self, info_pix);
	}
	return slim_pix_nil;
}

static slim_pix
TPageOutline_AddGroupedElemInfo(TPageOutline *self, slim_pix in_list_pix,
								slim_pix in_elem_pix, TOutlineAttributes *in_attrs, slim_pix in_attr_pix, slim_pix in_attr_index,
								slim_int in_src, slim_int in_ml_attr_ex_flag)
{
	TOutlineGroupedElemList *list;
	TOutlineGroupedElemInfo *info;
	slim_pix info_pix, new_info_pix, list_pix, pix;
	slim_int cmp;
	TOutlineAttrItem *item;
	slim_pix info_fAttrPix, temp_pix;

	info_pix = TPageOutline_LastChild(self, in_list_pix);
	while (info_pix != slim_pix_nil) {
		info = TPageOutline_LocateItem(self, info_pix);
		if (in_elem_pix != info->fElemPix) {
			cmp = TPageOutline_NodeCmp(self, in_elem_pix, SLIM_DOWN, info->fElemPix, SLIM_DOWN);
		} else if (in_attr_pix != info->fAttrPix) {
			if (TPageOutline_IsAncestorOf(self, in_attr_pix, info->fAttrPix))
				cmp = SLIM_NODE_CMP_PRECEDING;
			else
				cmp = SLIM_NODE_CMP_FOLLOWING;
		} else if (in_attr_index == info->fAttrIdx) {
			TPageOutline_UnlocateItem(self, info_pix);
			return info_pix;
		} else {
			info_fAttrPix = in_attrs->fItemList;
			while ((info_fAttrPix!= slim_pix_nil) && (info_fAttrPix != info->fAttrIdx)) {	/*check if in_attr_index is Ancestor of infoFAttrPix*/
				if (info_fAttrPix == in_attr_index) {
					break;
				}
				item = TPageOutline_LocateItem(self, info_fAttrPix);
				temp_pix = item->fNextItemPix;
				TPageOutline_UnlocateItem(self, info_fAttrPix);
				info_fAttrPix = temp_pix;
			}
			if (in_attr_index == info_fAttrPix) {	/*in_attr_index is Ancestor of infoFAttrPix*/
				cmp = SLIM_NODE_CMP_PRECEDING;
			} else {
				cmp = SLIM_NODE_CMP_FOLLOWING;
			}
		}
		SLIM_ASSERT(cmp != SLIM_NODE_CMP_DIFFERENT_TREE && cmp != SLIM_NODE_CMP_EQUAL);
		TPageOutline_UnlocateItem(self, info_pix);
		if (cmp == SLIM_NODE_CMP_FOLLOWING) {
			break;
		}
		info_pix = TPageOutline_PrevItem(self, info_pix);
	}

	new_info_pix = TPageOutline_NewItem(self, sizeof(TOutlineGroupedElemInfo));
	if (new_info_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	info = TPageOutline_LocateItem(self, new_info_pix);
	info->fElemPix = in_elem_pix;
	info->fAttrPix = in_attr_pix;
	info->fAttrIdx = in_attr_index;
	info->fSrc = (slim_short)in_src;
	info->fFlag = in_ml_attr_ex_flag;
	info->fGeneration = 0;
	for (pix = TPageOutline_ParentItem(self, in_elem_pix); pix != TPageOutline_Root(self) && pix != slim_pix_nil; info->fGeneration++) {
		pix = TPageOutline_ParentItem(self, pix);
	}
	TPageOutline_UnlocateItem(self, new_info_pix);
	TPageOutline_ChainChildAfter(self, in_list_pix, info_pix, new_info_pix);

	list = TPageOutline_LocateItem(self, in_list_pix);
	list->fNumOfInfo++;
	TPageOutline_UnlocateItem(self, in_list_pix);
	list_pix = TPageOutline_ParentItem(self, in_list_pix);
	list = TPageOutline_LocateItem(self, list_pix);
	list->fNumOfInfo++;
	TPageOutline_UnlocateItem(self, list_pix);

	return new_info_pix;
}

static void
TPageOutline_RemoveGroupedElemInfo(TPageOutline *self, slim_pix in_list_pix, slim_pix in_elem_pix,
								   slim_pix in_attr_pix, slim_pix in_attr_index)
{
	TOutlineGroupedElemList *list;
	TOutlineGroupedElemInfo *info;
	slim_pix info_pix, next_info_pix, list_pix;
	slim_bool found;

	info_pix = TPageOutline_FirstChild(self, in_list_pix);
	while (info_pix != slim_pix_nil) {
		next_info_pix = TPageOutline_NextItem(self, info_pix);
		info = TPageOutline_LocateItem(self, info_pix);
		found = (info->fElemPix == in_elem_pix)
			&& (info->fAttrPix == in_attr_pix)
			&& (info->fAttrIdx == in_attr_index);
		TPageOutline_UnlocateItem(self, info_pix);
		if (found) {
			TPageOutline_RemoveItem(self, info_pix);
			list = TPageOutline_LocateItem(self, in_list_pix);
			list->fNumOfInfo--;
			TPageOutline_UnlocateItem(self, in_list_pix);
			list_pix = TPageOutline_ParentItem(self, in_list_pix);
			list = TPageOutline_LocateItem(self, list_pix);
			list->fNumOfInfo--;
			TPageOutline_UnlocateItem(self, list_pix);
			break;
		}
		info_pix = next_info_pix;
	}
}

static slim_int
TPageOutline_LockOrMakeAttrVal(TPageOutline *self, slim_offlen *in_offlen, TCDATAFormatter *in_cdata_formatter,
							   slim_char **out_s, slim_int *out_len)
{
	slim_int charset, len;
	slim_char *s, *buf;

	s = TPageOutline_LockContentString(self, in_offlen->off);

	if (TCDATAFormatter_Flag(in_cdata_formatter, SLIM_CDATAFMT_CASE_PRESERVE) & SLIM_CDATAFORMAT_FLAG_AsXML) {
		/* XML */
		*out_s = s;
		*out_len = in_offlen->len;
		return SLIM_E_OK;
	}

	/* HTML */
	charset = TPageOutline_ContentStringCharSet(self);
	len = TCDATAFormatter_FormatByCase(in_cdata_formatter, slim_nil,
		s, in_offlen->len, charset, charset, SLIM_CDATAFMT_CASE_PRESERVE);
	if (len < 0) {
		TPageOutline_UnlockContentString(self);
		*out_s = slim_nil;
		*out_len = 0;
		return SLIM_E_INVAL;
	}
	buf = slim_memory_alloc(len);
	if (buf == slim_nil) {
		TPageOutline_UnlockContentString(self);
		*out_s = slim_nil;
		*out_len = 0;
		return SLIM_E_NOMEM;
	}
	len = TCDATAFormatter_FormatByCase(in_cdata_formatter, buf,
		s, in_offlen->len, charset, charset, SLIM_CDATAFMT_CASE_PRESERVE);
	SLIM_ASSERT(len >= 0);
	*out_s = buf;
	*out_len = len;
	return SLIM_E_OK;
}

static void
TPageOutline_UnlockOrTidyAttrVal(TPageOutline *self, slim_char *in_s, TCDATAFormatter *in_cdata_formatter)
{
	if (!(TCDATAFormatter_Flag(in_cdata_formatter, SLIM_CDATAFMT_CASE_PRESERVE) & SLIM_CDATAFORMAT_FLAG_AsXML)) {
		/* HTML */
		slim_memory_free(in_s);
	} /* else XML */

	TPageOutline_UnlockContentString(self);
}


static slim_bool
TPageOutline_RegisterGroupedElemX(TPageOutline *self, TCDATAFormatter *in_cdata_formatter,
								  slim_pix in_elem_pix, slim_int in_kind, slim_int in_ml_attr_ex_flag,
								  TOutlineAttributes *in_attrs, slim_pix in_attr_pix, slim_pix in_attr_index)
{
	TOutlineAttrItem *attr;
	slim_split_ss ss[2];
	slim_char *s;
	slim_pix list_pix, info_pix;
	slim_int len, err;
	slim_bool class_has_space;

	attr = TPageOutline_LockItem(self, in_attr_index);
	switch (in_kind) {
	case SLIM_MLAT_FLAG_ID:
		err = TPageOutline_LockOrMakeAttrVal(self, &(attr->fValue), in_cdata_formatter, &s, &len);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(self, in_attr_index);
			return (err != SLIM_E_NOMEM);
		}
		SLIM_ASSERT(s != slim_nil);
		list_pix = TPageOutline_AddGroupedElemList(self, self->fNamedElementTree,
			&self->fNamedElemCSHash, &self->fNamedElemCIHash, s, len);
		if (list_pix == slim_pix_nil)
			goto memory_error;
		info_pix = TPageOutline_AddGroupedElemInfo(self,
			list_pix, in_elem_pix, in_attrs, in_attr_pix, in_attr_index,
			SLIM_OLGREL_SRC_ID, in_ml_attr_ex_flag);
		if (info_pix == slim_pix_nil)
			goto memory_error;
		TPageOutline_UnlockOrTidyAttrVal(self, s, in_cdata_formatter);
		break;
	case SLIM_MLAT_FLAG_NAME:
		err = TPageOutline_LockOrMakeAttrVal(self, &(attr->fValue), in_cdata_formatter, &s, &len);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(self, in_attr_index);
			return (err != SLIM_E_NOMEM);
		}
		SLIM_ASSERT(s != slim_nil);
		list_pix = TPageOutline_AddGroupedElemList(self, self->fNamedElementTree,
			&self->fNamedElemCSHash, &self->fNamedElemCIHash, s, len);
		if (list_pix == slim_pix_nil)
			goto memory_error;
		info_pix = TPageOutline_AddGroupedElemInfo(self,
			list_pix, in_elem_pix, in_attrs, in_attr_pix, in_attr_index,
			SLIM_OLGREL_SRC_NAME, in_ml_attr_ex_flag);
		if (info_pix == slim_pix_nil)
			goto memory_error;
		TPageOutline_UnlockOrTidyAttrVal(self, s, in_cdata_formatter);
		break;
	case SLIM_MLAT_FLAG_CLASS:
		err = TPageOutline_LockOrMakeAttrVal(self, &(attr->fValue), in_cdata_formatter, &s, &len);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(self, in_attr_index);
			return (err != SLIM_E_NOMEM);
		}
		SLIM_ASSERT(s != slim_nil);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		slim_ss_zapwhite(&ss[0].s, &ss[0].len);
		class_has_space = slim_false;
		while (ss[0].len > 0) {
			class_has_space = (slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_SPACE) || class_has_space);
			if (ss[1].len > 0) {
				list_pix = TPageOutline_AddGroupedElemList(self, self->fClassedElementTree,
					&self->fClassedElemCSHash, &self->fClassedElemCIHash, ss[1].s, ss[1].len);
				if (list_pix == slim_pix_nil)
					goto memory_error;
				info_pix = TPageOutline_AddGroupedElemInfo(self,
					list_pix, in_elem_pix, in_attrs, in_attr_pix, in_attr_index,
					SLIM_OLGREL_SRC_CLASS, in_ml_attr_ex_flag);
				if (info_pix == slim_pix_nil)
					goto memory_error;
			}
			slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_SPACE);
		}
		if (class_has_space)
			in_attrs->fAttrsFlag |= SLIM_MLAT_FLAG_MULTICLASS;
		else
			in_attrs->fAttrsFlag &= ~SLIM_MLAT_FLAG_MULTICLASS;
		TPageOutline_UnlockOrTidyAttrVal(self, s, in_cdata_formatter);
		break;
	default:
		break;
	}
	TPageOutline_UnlockItem(self, in_attr_index);
	return slim_true;

memory_error:
	TPageOutline_UnlockItem(self, in_attr_index);
	TPageOutline_UnlockOrTidyAttrVal(self, s, in_cdata_formatter);
	return slim_false;
}

slim_bool
TPageOutline_RegisterGroupedElem(TPageOutline *self, TCDATAFormatter *in_cdata_formatter,
								 slim_pix in_elem_pix, slim_int in_kinds)
{
	TOutlineItem_SimpleElement *elem;
	TOutlineAttributes *attrs;
	slim_pix attr_pix, item_pix, temp_pix;
	slim_int kind_one, kinds_mask, ml_attr_ex_flag;
	slim_bool ok;
	TOutlineAttrItem *item = slim_nil;

	elem = TPageOutline_LockItem(self, in_elem_pix);
	SLIM_ASSERT(elem->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
		|| elem->fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT);
	attr_pix = elem->fAttrPix;
	if (attr_pix == slim_pix_nil) {
		TPageOutline_UnlockItem(self, in_elem_pix);
		return slim_true;
	}
	attrs = TPageOutline_LockItem(self, attr_pix);
	if (attrs->fAttrsFlag & in_kinds) {
		kinds_mask = in_kinds;
		item_pix = attrs->fItemList;
		while (item_pix != slim_pix_nil) {
			item = TPageOutline_LocateItem(self, item_pix);
			temp_pix = item->fNextItemPix;
			kind_one = TOutlineNameID_CheckSpecialAttr(&elem->fNameID, &(item->fNameID), &ml_attr_ex_flag);
			kinds_mask &= ~kind_one;
			TPageOutline_UnlocateItem(self, item_pix);
			if (in_kinds & kind_one) {
				ok = TPageOutline_RegisterGroupedElemX(self, in_cdata_formatter,
					in_elem_pix, kind_one, ml_attr_ex_flag, attrs, attr_pix, item_pix);
				if (!ok) {
					TPageOutline_UnlockItem(self, attr_pix);
					TPageOutline_UnlockItem(self, in_elem_pix);
					return slim_false;
				}
			}
			item_pix = temp_pix;
		}
		attrs->fAttrsFlag &= ~kinds_mask;
	}
	TPageOutline_UnlockItem(self, attr_pix);
	TPageOutline_UnlockItem(self, in_elem_pix);
	return slim_true;
}

static slim_bool
TPageOutline_UnregisterGroupedElemX(TPageOutline *self, TCDATAFormatter *in_cdata_formatter,
									slim_pix in_elem_pix, slim_int in_kind, TOutlineAttributes *in_attrs,
									slim_pix in_attr_pix, slim_pix in_attr_index)
{
	TOutlineAttrItem *item;
	slim_split_ss ss[2];
	slim_char *s;
	slim_int len, err;
	slim_pix list_pix, info_pix;

	item = TPageOutline_LockItem(self, in_attr_index);
	switch (in_kind) {
	case SLIM_MLAT_FLAG_ID:
	case SLIM_MLAT_FLAG_NAME:
		err = TPageOutline_LockOrMakeAttrVal(self, &(item->fValue), in_cdata_formatter, &s, &len);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(self, in_attr_index);
			return (err != SLIM_E_NOMEM);
		}
		SLIM_ASSERT(s != slim_nil);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		list_pix = TPageOutline_FindNamedElemCSListBySS(self, &ss[0]);
		if (list_pix != slim_pix_nil) {
			TPageOutline_RemoveGroupedElemInfo(self, list_pix, in_elem_pix, in_attr_pix, in_attr_index);
			info_pix = TPageOutline_FirstChild(self, list_pix);
			if (info_pix == slim_pix_nil) {
				TPageOutline_RemoveGroupedElemList(self, &self->fNamedElemCSHash, &self->fNamedElemCIHash, list_pix);
			}
		}
		TPageOutline_UnlockOrTidyAttrVal(self, s, in_cdata_formatter);
		break;
	case SLIM_MLAT_FLAG_CLASS:
		err = TPageOutline_LockOrMakeAttrVal(self, &(item->fValue), in_cdata_formatter, &s, &len);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(self, in_attr_index);
			return (err != SLIM_E_NOMEM);
		}
		SLIM_ASSERT(s != slim_nil);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		slim_ss_zapwhite(&ss[0].s, &ss[0].len);
		if (in_attrs->fAttrsFlag & SLIM_MLAT_FLAG_MULTICLASS) {
			while (ss[0].len > 0) {
				slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_SPACE);
				if (ss[1].len > 0) {
					list_pix = TPageOutline_FindClassedElemCSListBySS(self, &ss[1]);
					if (list_pix != slim_pix_nil) {
						TPageOutline_RemoveGroupedElemInfo(self, list_pix, in_elem_pix, in_attr_pix, in_attr_index);
						info_pix = TPageOutline_FirstChild(self, list_pix);
						if (info_pix == slim_pix_nil) {
							TPageOutline_RemoveGroupedElemList(self, &self->fClassedElemCSHash, &self->fClassedElemCIHash, list_pix);
						}
					}
				}
				slim_splbefore_span_ctype(ss, SLIM_CLIB_CTYPE_SPACE);
			}
		} else if (ss[0].len > 0) {
			list_pix = TPageOutline_FindClassedElemCSListBySS(self, &ss[0]);
			if (list_pix != slim_pix_nil) {
				TPageOutline_RemoveGroupedElemInfo(self, list_pix, in_elem_pix, in_attr_pix, in_attr_index);
				info_pix = TPageOutline_FirstChild(self, list_pix);
				if (info_pix == slim_pix_nil) {
					TPageOutline_RemoveGroupedElemList(self, &self->fClassedElemCSHash, &self->fClassedElemCIHash, list_pix);
				}
			}
		}		
		TPageOutline_UnlockOrTidyAttrVal(self, s, in_cdata_formatter);
		break;
	default:
		break;
	}
	TPageOutline_UnlockItem(self, in_attr_index);
	return slim_true;
}

slim_bool
TPageOutline_UnregisterGroupedElem(TPageOutline *self, TCDATAFormatter *in_cdata_formatter,
								   slim_pix in_elem_pix, slim_int in_kinds)
{
	TOutlineItem_SimpleElement *elem;
	TOutlineAttributes *attrs;
	slim_pix attr_pix, item_pix, temp_pix;
	slim_int kind_one, ml_attr_ex_flag;
	slim_bool ok;
	TOutlineAttrItem *item = slim_nil;

	elem = TPageOutline_LockItem(self, in_elem_pix);
	SLIM_ASSERT(elem->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
		|| elem->fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT);
	attr_pix = elem->fAttrPix;
	if (attr_pix == slim_pix_nil) {
		TPageOutline_UnlockItem(self, in_elem_pix);
		return slim_true;
	}
	attrs = TPageOutline_LockItem(self, attr_pix);
	item_pix = attrs->fItemList;
	if (attrs->fAttrsFlag & in_kinds) {
		while (item_pix != slim_pix_nil) {
			item = TPageOutline_LockItem(self, item_pix);
			kind_one = TOutlineNameID_CheckSpecialAttr(&(elem->fNameID), &(item->fNameID), &ml_attr_ex_flag);
			if (in_kinds & kind_one) {
				ok = TPageOutline_UnregisterGroupedElemX(self, in_cdata_formatter,
					in_elem_pix, kind_one, attrs, attr_pix, item_pix);
				if (!ok) {
					TPageOutline_UnlockItem(self, item_pix);
					TPageOutline_UnlockItem(self, attr_pix);
					TPageOutline_UnlockItem(self, in_elem_pix);
					return slim_false;
				}
			}
			temp_pix = item->fNextItemPix;
			TPageOutline_UnlockItem(self, item_pix);
			item_pix = temp_pix;
		}
		/*
		SLIM_MLAT_FLAG_{ID,NAME,CLASS} bits should not be cleared
		(for modifying attribute value, unchaining element, etc.)
		*/
		if (in_kinds & SLIM_MLAT_FLAG_CLASS)
			attrs->fAttrsFlag &= ~SLIM_MLAT_FLAG_MULTICLASS;
	}
	TPageOutline_UnlockItem(self, attr_pix);
	TPageOutline_UnlockItem(self, in_elem_pix);
	return slim_true;
}

#ifdef SLIM_CONFIG_DEBUG
void
TPageOultine_DebugDumpAttr(TPageOutline *self, slim_pix in_attr_pix)
{
	slim_split_ss ss;
	TOutlineAttributesReader reader;
	slim_int len;
	slim_char *val;
	TOutlineNameID *id;

	TOutlineAttributesReader_Start(&reader, self, in_attr_pix);
	while (TOutlineAttributesReader_Next(&reader, &id, &val, &len)) {
		if (TOutlineNameID_Lock(id, slim_false, &ss)) {
			SLIM_DPW((" %.*s = \"%.*s\"", ss.len, ss.s, len, val));
			TOutlineNameID_Unlock(id, slim_false);
		} else {
			SLIM_DPW((" ?"));
		}
		if (reader.fEndItemPix == reader.fCurrentItemPix) {
			SLIM_DPW(("/"));
		}
	}
	TOutlineAttributesReader_End(&reader);
}

void
TPageOultine_DebugDumpElemAttr(TPageOutline *self, slim_pix in_pix)
{
	slim_pix attr_pix;
	TOutlineItem *outlineitem;

	outlineitem = TPageOutline_LocateItem(self, in_pix);
	attr_pix = outlineitem->uSimpleElement.fAttrPix;
	TPageOutline_UnlocateItem(self, in_pix);

	TPageOultine_DebugDumpAttr(self, attr_pix);
}

static void
TPageOutline_DebugDumpVisit(TPageOutline *self, slim_pix in_pix, slim_int in_depth, slim_int in_dir)
{
	TOutlineItem *item;
	slim_char *s, *t, buf[81];
	slim_int i;
	slim_split_ss elem_ss;

	if (in_dir == SLIM_UP)
		return;
	item = TPageOutline_LocateItem(self, in_pix);
	s = TPageOutline_LocateContentString(self, 0);
	for (i = 0; i < in_depth; i++)
		SLIM_DPW(("  "));
	switch (item->uObject.fType->fID){
	case SLIM_OUTLINE_TYPEID_TEXT:
		i = SLIM_MIN(item->uText.fLength, 80);
		slim_memcpy(buf, s + item->uText.fOffset, i); buf[i] = 0;
		for (t = buf; *t; t++) if (*t == '\t' || *t == '\012' || *t == '\015') *t = 0x7F;
		SLIM_DP(("#text(%.*s)", CharSet_ChopString(buf, SLIM_MIN(i, 72 - 2 * in_depth), SLIM_CHARSET_SHIFT_JIS/* self->fContentStringCharSet */), buf));
		break;
	case SLIM_OUTLINE_TYPEID_COMMENT:
		i = SLIM_MIN(item->uComment.fLength, 80);
		slim_memcpy(buf, s + item->uComment.fOffset, i); buf[i] = 0;
		for (t = buf; *t; t++) if (*t == '\t' || *t == '\012' || *t == '\015') *t = 0x7F;
		SLIM_DP(("#comment(%.*s)", CharSet_ChopString(buf, SLIM_MIN(i, 72 - 2 * in_depth), SLIM_CHARSET_SHIFT_JIS/* self->fContentStringCharSet */), buf));
		break;
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		i = SLIM_MIN(item->uCDATASection.fLength, 80);
		slim_memcpy(buf, s + item->uCDATASection.fOffset, i); buf[i] = 0;
		for (t = buf; *t; t++) if (*t == '\t' || *t == '\012' || *t == '\015') *t = 0x7F;
		SLIM_DP(("#cdata-section(%.*s)", CharSet_ChopString(buf, SLIM_MIN(i, 72 - 2 * in_depth), SLIM_CHARSET_SHIFT_JIS/* self->fContentStringCharSet */), buf));
		break;
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		SLIM_DPW(("<"));
		if (TOutlineNameID_Lock(&item->uElement.fNameID, slim_true, &elem_ss)) {
			SLIM_DPW(("%.*s", elem_ss.len, elem_ss.s));
			TOutlineNameID_Unlock(&item->uElement.fNameID, slim_true);
		}
		TPageOultine_DebugDumpElemAttr(self, in_pix);
		SLIM_DP((">"));
		break;
	case SLIM_OUTLINE_TYPEID_PI:
		SLIM_DPW(("<? target=\""));
		SLIM_DPW(("%.*s", s + item->uPI.fTarget.off, item->uPI.fTarget.len));
		SLIM_DPW(("\" data=\""));
		SLIM_DPW(("%.*s", s + item->uPI.fData.off, item->uPI.fData.len));
		SLIM_DP(("\"?>"));
		break;
	default:
		SLIM_DP((""));
		break;
	}
	TPageOutline_UnlocateContentString(self);
	TPageOutline_UnlocateItem(self, in_pix);
}

void
TPageOutline_DebugDump(TPageOutline *self)
{
	slim_pix pix;
	TPageOutlineTraverse trav;
	slim_int dir, depth;

	pix = TPageOutline_Root(self);
	if (pix == slim_pix_nil)
		return;
	TPageOutlineTraverse_Initialize(&trav, pix, SLIM_DOWN);
	depth = 0;
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, TPageOutline_Root(self), SLIM_UP))
			break;
		depth += TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		TPageOutline_DebugDumpVisit(self, pix, depth, dir);
	}
}
#endif
