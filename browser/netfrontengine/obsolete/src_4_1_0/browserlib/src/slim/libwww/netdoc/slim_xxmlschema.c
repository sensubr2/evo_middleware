/*
	slim_xxmlschema.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

SLIM_ROM TxxMLElementInfo cSlim_Token_xxMLELEM_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_xxMLEL_UNKNOWN, 0}
};

SLIM_ROM TxxMLAttrInfo cSlim_Token_xxMLATTR_UNKNOWN = {
	{0, 0, SLIM_TOKEN_NONEXT, SLIM_TKID_xxMLAT_UNKNOWN, 0}
};

static TToken *
TUnknownInfo_GetElementInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(self->fxxMLID == SLIM_xxML_UNKNOWN);
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T("<UNKNOWN>"), 9);
	}
	return (TToken *)(&cSlim_Token_xxMLELEM_UNKNOWN);
}

static TToken *
TUnknownInfo_GetAttrInfo(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	SLIM_ASSERT(self->fxxMLID == SLIM_xxML_UNKNOWN);
	if (out_name) {
		SLIM_SPLIT_SS_SET(*out_name, SLIM_T(">UNKNOWN<"), 9);
	}
	return (TToken *)(&cSlim_Token_xxMLATTR_UNKNOWN);
}

static slim_bool
TUnknownInfo_LockElemAttr(TxxMLInfo *self, TxxMLItem *in_item, slim_split_ss *out_name)
{
	if (!TxxMLInfo_DoesUseFS(self))
		return slim_false;
	if (in_item->u.FS == slim_nil)
		return slim_false;
	out_name->s = TFixedString_Lock(in_item->u.FS);
	out_name->len = TFixedString_Length(in_item->u.FS);
	return slim_true;
}

static void
TUnknownInfo_UnlockElemAttr(TxxMLInfo *self, TxxMLItem *in_item)
{
	if (TxxMLInfo_DoesUseFS(self) && in_item->u.FS != slim_nil)
		TFixedString_Unlock(in_item->u.FS);
}

static slim_int
TUnknownInfo_CheckSpecialAttr(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
							  TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
							  slim_int *out_ex_flag)
{
	*out_ex_flag = SLIM_FLAG_NONE;
	return SLIM_FLAG_NONE;
}

static slim_int
TUnknownInfo_AttrValInfo(TxxMLInfo *in_elem_info, TxxMLItem *in_elem_item,
						 TxxMLInfo *in_attr_info, TxxMLItem *in_attr_item,
						 slim_char *in_attr_val, slim_int in_attr_val_len)
{
	return SLIM_FLAG_NONE;
}

static TxxMLElementInfo *
UnknownSchema_FindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static TxxMLAttrInfo *
UnknownSchema_FindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static slim_int
UnknownSchema_FindAttr2ByX(TxxMLSchema *self, slim_char *in_elem_uri_s, slim_int in_elem_uri_len, slim_char *in_elem_s, slim_int in_elem_len_or_id,
	TxxMLSchema *in_attr_schema_info, slim_char *in_attr_uri_s, slim_int in_attr_uri_len, slim_char *in_attr_s, slim_int in_attr_len_or_id,
	TxxMLSchema **out_schema_info, TxxMLAttrInfo **out_attr_info)
{
	TxxMLAttrInfo *attr_info;

	if (in_attr_schema_info) {
		attr_info = TxxMLSchema_FindAttrByX(in_attr_schema_info, in_elem_s, in_elem_len_or_id, in_attr_s, in_attr_len_or_id);
		if (attr_info) {
			*out_schema_info = in_attr_schema_info;
			*out_attr_info = attr_info;
			return SLIM_E_OK;
		}
	}
	*out_schema_info = self;
	*out_attr_info = slim_nil;
	return SLIM_E_OK;
}

/* xxMLSchema */
void
TxxMLSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id, slim_int in_ml_id,
					   xxMLSchema_FindElementByXProc in_findelem, xxMLSchema_FindAttributeByXProc in_findattr,
   					   xxMLSchema_IsKnownXProc in_namespace, xxMLSchema_IsKnownXProc in_public)
{
	self->fSchemaID = in_schema_id;
	self->fxxMLID = in_ml_id;
	self->fFindElementByX = in_findelem;
	self->fFindAttrByX = in_findattr;
	self->fFindAttr2ByX = slim_nil;
	self->fIsKnownNameSpaceProc = in_namespace;
	self->fIsKnownPublicIDProc = in_public;
}

/* xxMLInfo */
void
TxxMLInfo_Initialize(TxxMLInfo *self, slim_int in_ml_id, slim_int in_flag,
	xxMLInfo_GetItemTokenProc in_eleminfo, xxMLInfo_LockItemSSProc in_lockelem, xxMLInfo_UnlockItemSSProc in_unlockelem,
	xxMLInfo_GetItemTokenProc in_attrinfo, xxMLInfo_LockItemSSProc in_lockattr, xxMLInfo_UnlockItemSSProc in_unlockattr,
	xxMLInfo_CheckSpecialAttrProc in_specialattr, xxMLInfo_AttrValInfoProc in_attrvalinfo, TxxMLSchema *in_default_schema)
{
	self->fxxMLID = in_ml_id;
	self->fFlag = in_flag;
	self->fGetElementInfoProc = in_eleminfo;
	self->fLockElementProc = in_lockelem;
	self->fUnlockElementProc = in_unlockelem;
	self->fGetAttrInfoProc = in_attrinfo;
	self->fLockAttrProc = in_lockattr;
	self->fUnlockAttrProc = in_unlockattr;
	self->fCheckSpecialAttrProc = in_specialattr;
	self->fAttrValInfoProc = in_attrvalinfo;
	self->fDefaultSchema = in_default_schema;
}

/* xxMLSchemaStore */

TxxMLSchema *
TxxMLSchemaStore_FindSchemaByX(TxxMLSchemaStore *self, slim_char *in_s, slim_int in_id_or_len, slim_int in_case)
{
	slim_int i, used;
	slim_bool found = slim_false;

	if (in_case == SLIM_xxMLSCMSTORE_FINDBY_SCHEMAID && in_id_or_len == SLIM_xxMLSCHEMA_UNKNOWN)
		return &self->fUnknownSchema;
	for (i = used = 0; i < SLIM_xxMLSCHEMA_MAX_ITEMS && used < self->fSchemaLength; i++) {
		if (self->fSchema[i].fSchemaID >= 0) {
			used++;
			switch (in_case) {
			case SLIM_xxMLSCMSTORE_FINDBY_SCHEMAID:
				found = (self->fSchema[i].fSchemaID == in_id_or_len);
				break;
			case SLIM_xxMLSCMSTORE_FINDBY_NAMESPACE:
				found = TxxMLSchema_IsKnownNameSpace(&self->fSchema[i], in_s, in_id_or_len);
				break;
			case SLIM_xxMLSCMSTORE_FINDBY_PUBLICID:
				found = TxxMLSchema_IsKnownPublicID(&self->fSchema[i], in_s, in_id_or_len);
				break;
			}
			if (found)
				return &self->fSchema[i];
		}
	}
	return slim_nil;
}

TToken *
TxxMLSchemaStore_FindTokenByX(TxxMLSchemaStore *self, slim_char *in_s, slim_int in_len, slim_bool in_element)
{
	TToken *token;
	slim_int i, used;

	for (i = used = 0; i < SLIM_xxMLSCHEMA_MAX_ITEMS && used < self->fSchemaLength; i++) {
		if (self->fSchema[i].fSchemaID >= 0) {
			if (in_element)
				token = (TToken *)TxxMLSchema_FindElementBySS(&self->fSchema[i], in_s, in_len);
			else
				token = (TToken *)TxxMLSchema_FindAttrByIDSS(&self->fSchema[i], SLIM_TKID_xxMLEL_ANON, in_s, in_len);
			if (token != slim_nil)
				return token;
			used++;
		}
	}
	return slim_nil;
}

TxxMLSchema *
TxxMLSchemaStore_RegisterSchema(TxxMLSchemaStore *self, TxxMLSchema *in_schema)
{
	slim_int i;

	for (i =  0; i < SLIM_xxMLSCHEMA_MAX_ITEMS; i++) {
		if (self->fSchema[i].fSchemaID >= 0) {
			if (in_schema->fSchemaID == self->fSchema[i].fSchemaID) {
				/* replace */
				self->fSchema[i] = *in_schema;
				return &self->fSchema[i];
			}
		} else {
			self->fSchema[i] = *in_schema;
			self->fSchemaLength++;
			return &self->fSchema[i];
		}
	}
	return slim_nil;
}

void
TxxMLSchemaStore_RegisterInfo(TxxMLSchemaStore *self, TxxMLInfo *in_info)
{
	SLIM_ASSERT(in_info->fxxMLID >= 0 && in_info->fxxMLID < SLIM_xxMLINFO_MAX_ITEMS);
	self->fInfo[in_info->fxxMLID] = *in_info;
}

void
TxxMLSchemaStore_Initialize(TxxMLSchemaStore *self)
{
	slim_int i;

	/* initialize info */
	TxxMLInfo_Initialize(&self->fUnknownInfo, SLIM_xxML_UNKNOWN, SLIM_FLAG_NONE,
		TUnknownInfo_GetElementInfo, TUnknownInfo_LockElemAttr, TUnknownInfo_UnlockElemAttr,
		TUnknownInfo_GetAttrInfo, TUnknownInfo_LockElemAttr, TUnknownInfo_UnlockElemAttr,
		TUnknownInfo_CheckSpecialAttr, TUnknownInfo_AttrValInfo,
		&self->fUnknownSchema);
	TxxMLInfo_Initialize(&self->fAnonInfo, SLIM_xxML_ANON,
		SLIM_xxMLINFO_FLAG_IGNORECASE|SLIM_xxMLINFO_FLAG_USE_FS,
		TUnknownInfo_GetElementInfo, TUnknownInfo_LockElemAttr, TUnknownInfo_UnlockElemAttr,
		TUnknownInfo_GetAttrInfo, TUnknownInfo_LockElemAttr, TUnknownInfo_UnlockElemAttr,
		TUnknownInfo_CheckSpecialAttr, TUnknownInfo_AttrValInfo,
		&self->fUnknownSchema);
	for (i = 0; i < SLIM_xxMLINFO_MAX_ITEMS; i++) {
		self->fInfo[i].fxxMLID = SLIM_xxML_UNKNOWN;
	}

	/* initialize schema */
	self->fSchemaLength = 0;
	for (i = 0; i < SLIM_xxMLSCHEMA_MAX_ITEMS; i++) {
		self->fSchema[i].fSchemaID = -1;
	}
	TxxMLSchema_Initialize(&self->fUnknownSchema, SLIM_xxMLSCHEMA_UNKNOWN, SLIM_xxML_UNKNOWN,
		UnknownSchema_FindElementByX, UnknownSchema_FindAttrByX, slim_nil, slim_nil);
	self->fUnknownSchema.fFindAttr2ByX = UnknownSchema_FindAttr2ByX;
}

void
TxxMLSchemaStore_Finalize(TxxMLSchemaStore *self)
{
}
