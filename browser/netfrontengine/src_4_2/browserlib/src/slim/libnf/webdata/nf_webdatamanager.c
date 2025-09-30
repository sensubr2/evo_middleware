/*
	nf_webdatamanager.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>

/* Utility */
static slim_int
slim_strcmpX(slim_byte *in_buf1, slim_byte *in_buf2)
{
	slim_int ret;
	slim_byte *buf1, *buf2;

	buf1 = in_buf1;
	buf2 = in_buf2;

	while(*buf1 == *buf2 && *buf1 != SLIM_C('\0')){
		*buf1++;
		*buf2++;
	}
	if(*buf1 == *buf2)
		ret = 0;
	else
		ret = (*buf1 > *buf2) ? 1 : -1;

	return ret;
}

static slim_int
TString_CompareTS(TString iself, TString isrc)
{
	slim_byte *buf1, *buf2;
	slim_int ret;

	buf1 = TString_Locate(iself);
	buf2 = TString_Locate(isrc);
	ret = slim_strcmpX(buf1, buf2);
	TString_Unlocate(iself);
	TString_Unlocate(isrc);

	return ret;
}

static slim_int
TFixedString_CompareFS(TFixedString iself, TFixedString isrc)
{
	slim_byte *buf1, *buf2;
	slim_int ret;
	
	buf1 = TFixedString_Locate(iself);
	buf2 = TFixedString_Locate(isrc);
	ret = slim_strcmpX(buf1, buf2);
	TFixedString_Unlocate(iself);
	TFixedString_Unlocate(isrc);

	return ret;
}

static slim_int
TURLString_HostHash(TURLString iself)
{
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *host;
	slim_int len, hash;

	len = TURLString_Length(iself);
	host = TURLString_Locate(iself);
	slim_split_url_ss(host, len, ss);
	len = ss[SLIM_SPLITURL_PATH].s - host;
	hash = slim_ss_hash(host, len);
	TURLString_Unlocate(iself);
	return hash;
}

static slim_bool
TURLString_EqualProc(TURLString iself, TURLString in_str, slim_int in_flag)
{
	slim_split_ss src_ss[SLIM_SPLITURL_SPLITS], dst_ss[SLIM_SPLITURL_SPLITS];
	slim_char *str_full, *str_part;
	slim_int full_len, part_len;
	slim_bool ok;
	slim_int i;

	ok = slim_false;
	if(!(iself && in_str))
		return slim_false;
	for(i=0; i<SLIM_SPLITURL_SPLITS; i++) {
		src_ss[i].s = slim_nil; dst_ss[i].s = slim_nil;
	}
	full_len = TURLString_Length(iself);
	part_len = TURLString_Length(in_str);
	str_full = TURLString_Locate(iself);
	str_part = TURLString_Locate(in_str);

	slim_split_url_ss(str_full, full_len, src_ss);
	if (in_flag & SLIM_WEBDATA_FLAG_FORM_URL) {
		if((in_flag & SLIM_WEBDATA_FLAG_IGNORE_QUERY) && src_ss[SLIM_SPLITURL_QUERY].s != slim_nil)
			full_len = src_ss[SLIM_SPLITURL_QUERY].s - str_full;
		ok = slim_ss_prefix_ss(str_part, part_len, str_full, full_len);
	} else if (in_flag & SLIM_WEBDATA_FLAG_HTTP_URL) {
		slim_split_url_ss(str_part, part_len, dst_ss);
		ok = slim_ss_streq_ss(src_ss[SLIM_SPLITURL_HOST].s, src_ss[SLIM_SPLITURL_HOST].len, dst_ss[SLIM_SPLITURL_HOST].s, dst_ss[SLIM_SPLITURL_HOST].len);
		if (ok) {
			slim_split_ss tmp[2];
			if (src_ss[SLIM_SPLITURL_PATH].s) {
				SLIM_SPLIT_SS_SET(tmp[0], src_ss[SLIM_SPLITURL_PATH].s, src_ss[SLIM_SPLITURL_PATH].len);
				if (slim_rsplbefore_char(tmp, SLIM_C('/'))) {
					ok = slim_ss_prefix_ss(dst_ss[SLIM_SPLITURL_PATH].s, dst_ss[SLIM_SPLITURL_PATH].len, tmp[0].s, tmp[0].len);
				}
			}
		}
	}
	TURLString_Unlocate(iself);
	TURLString_Unlocate(in_str);
	return ok;
}
/* TWebDataHashHolder initialize functions */

/* common */
static void *
TWebDataHashHolder_LockItemProc(slim_opaque in_itemcoll, slim_opaque in_item)
{
	slim_pix pix = (slim_pix)in_item;
	TTree *tree = (TTree *)in_itemcoll;

	return TTree_LockItem(tree, pix);
}

static void
TWebDataHashHolder_UnlockItemProc(slim_opaque in_itemcoll, slim_opaque in_item)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	TTree_UnlockItem((TTree *)in_itemcoll, (slim_pix)in_item);
#else
	slim_pix pix = (slim_pix)in_item;
	TTree *tree = (TTree *)in_itemcoll;

    TTree_UnlockItem(tree, pix);
#endif
}

/* for type URL */
static slim_opaque
TWebDataHashHolder_URLGetKeyProc(void *in_locked_item)
{
	TWebDataList *list;
	list = (TWebDataList *)in_locked_item;

	return list[SLIM_WEBDATA_HASH_URL].fKey;
}

static slim_int
TWebDataHashHolder_URLItemHashProc(slim_opaque in_keycoll, slim_opaque in_key_item)
{
	return TURLString_HostHash((TURLString)in_key_item);
}

static slim_int
TWebDataHashHolder_URLExtHashProc(slim_opaque in_ext_key_item)
{
	return TURLString_HostHash((TURLString)in_ext_key_item);
}

static slim_bool
TWebDataHashHolder_URLEqualProc(slim_opaque in_keycoll, slim_opaque in_key_item, slim_opaque in_ext_key_item, slim_int in_fullhash )
{
	slim_bool ok;

	/* Ugh!: need URLSchemeInfoClass */
	ok = TURLString_CompareUS((TURLString)in_key_item, (TURLString)in_ext_key_item,
		SLIM_URLSS_CMP_SCHEME|SLIM_URLSS_CMP_HOST|SLIM_URLSS_CMP_PORT);
	return ok;
}

/* for type Realm */
static slim_opaque
TWebDataHashHolder_RealmGetKeyProc(void *in_locked_item)
{
	TWebDataList *list = (TWebDataList *)in_locked_item;

	return list[SLIM_WEBDATA_HASH_REALM].fKey;
}

static slim_int
TWebDataHashHolder_RealmItemHashProc(slim_opaque in_keycoll, slim_opaque in_key_item)
{
	return TFixedString_Hash((TFixedString)in_key_item);
}

static slim_int
TWebDataHashHolder_RealmExtHashProc(slim_opaque in_ext_key_item)
{
	return TFixedString_Hash((TFixedString)in_ext_key_item);
}

static slim_bool
TWebDataHashHolder_RealmEqualProc(slim_opaque in_keycoll, slim_opaque in_key_item, slim_opaque in_ext_key_item, slim_int in_fullhash )
{
	return TFixedString_EqualFS ((TFixedString)in_key_item, (TFixedString)in_ext_key_item);
}

	
/* TWebDataInfo method */
static void
TWebDataInfo_Copy(TWebDataInfo *self, TWebDataInfo *in_src)
{
	switch(in_src->uObj.fType) {
	case SLIM_WEBDATA_TYPE_HTTP:
		slim_memcpy(self, in_src, sizeof(TWebDataInfo_HTTP));
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		slim_memcpy(self, in_src, sizeof(TWebDataInfo_Form));
		break;
	default:
		slim_memcpy(self, in_src, sizeof(TWebDataInfo_Object));
		break;
	}
}

static slim_bool
TWebDataInfo_Tidy(TWebDataInfo *self, slim_short in_type)
{
	self->uObj.fFlag = 0;
	self->uObj.fType = in_type;
	self->uObj.fLRUNextPix = self->uObj.fLRUPrevPix = slim_pix_nil;

	if(in_type < 0 || in_type >= SLIM_WEBDATA_TYPE_enums)
		return slim_false;

	switch(in_type) {
	case SLIM_WEBDATA_TYPE_HTTP:
		self->uHTTP.fPort = 0;
		self->uHTTP.fUser = slim_nil;
		self->uHTTP.fPass = slim_nil;
		self->uHTTP.fChallenge = slim_nil;
		self->uHTTP.fNextNonce = slim_nil;
		self->uHTTP.fNC = 0;
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		self->uForm.fFormName = slim_nil;
		self->uForm.fFormID = slim_nil;
		self->uForm.fValue = slim_nil;
		self->uForm.fNextFormPix = slim_pix_nil;
		self->uForm.fPrevFormPix = slim_pix_nil;
		self->uForm.fReferenceCount = 0;
		break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	default:
		SLIM_ASSERT(slim_false);
		break;
#endif
	}
	return slim_true;
}

/* TWebDataInput method */
#define TWebDataInput_InfoType(self) ((self)->fInfoType)
#define TWebDataInput_SetSearchHTTP(self) ((self)->fSearchFlag = SLIM_WEBDATA_FLAG_HTTP_URL)

static slim_short
TWebDataInput_Param(TWebDataInput *self, slim_int *out_search_items, slim_int *out_hash_id, slim_opaque *out_hash_key)
{
	slim_short param;
	slim_int i, hash_id, search_items;
	slim_opaque hash_key;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	hash_key = slim_nil;
#endif

	SLIM_OPAQUE_UNINITIALIZE(hash_key);

	param = 0;
	search_items = 0;
	hash_id = SLIM_WEBDATA_TYPE_LRU;
	for(i=0; i<self->fItems; i++){
		switch(self->fHolder[i].fType) {
		case SLIM_WEBDATA_TYPE_URL:
			param |= SLIM_WEBDATA_FLAG_URL;
			hash_id = SLIM_WEBDATA_HASH_URL;
			hash_key = self->fHolder[i].fValue;
			search_items++;
			break;
		case SLIM_WEBDATA_TYPE_REALM:
		case SLIM_WEBDATA_TYPE_NAME:
			param |= SLIM_WEBDATA_FLAG_REALM;
			if(hash_id < SLIM_WEBDATA_HASH_URL){
				hash_id = SLIM_WEBDATA_HASH_REALM;
				hash_key = self->fHolder[i].fValue;
			}
			search_items++;
			break;
		case SLIM_WEBDATA_TYPE_PORT:
			param |= SLIM_WEBDATA_FLAG_PORT;
			search_items++;
			break;
		case SLIM_WEBDATA_TYPE_FORMNAME:
			param |= SLIM_WEBDATA_FLAG_FORMNAME;
			search_items++;
			break;
		case SLIM_WEBDATA_TYPE_FORMID:
			param |= SLIM_WEBDATA_FLAG_FORMID;
			search_items++;
			break;
		default:
			break;
		}
	}
	if((param & (SLIM_WEBDATA_FLAG_URL | SLIM_WEBDATA_FLAG_REALM)) == 0)
		param |= SLIM_WEBDATA_FLAG_LRU;
	param |= self->fSearchFlag;

	if(out_hash_id)
		*out_hash_id = hash_id;
	if(out_hash_key)
		*out_hash_key = hash_key;
	if(out_search_items)
		*out_search_items = search_items;

	return param;
}

SLIM_API slim_bool
TWebDataInput_Append(TWebDataInput *self, slim_opaque in_value, slim_short in_type)
{
	self->fHolder[self->fItems].fType = in_type;
	self->fHolder[self->fItems].fValue = slim_nil;

	if(self->fItems >= self->fMaxItems)
		return slim_false;
	if(in_value == slim_nil)
		return slim_false;
	switch(in_type) {
	case SLIM_WEBDATA_TYPE_PORT:
	case SLIM_WEBDATA_TYPE_NCOUNT:
		self->fHolder[self->fItems].fValue = in_value;
		break;
	case SLIM_WEBDATA_TYPE_URL:
		self->fHolder[self->fItems].fValue = (slim_opaque)URLString_NewUS((TURLString)in_value);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if(!self->fHolder[self->fItems].fValue)
			return slim_false;
#endif
		break;
	case SLIM_WEBDATA_TYPE_USER:
	case SLIM_WEBDATA_TYPE_PASS:
	case SLIM_WEBDATA_TYPE_CHALLENGE:
	case SLIM_WEBDATA_TYPE_NEXTNONCE:
		if(self->fInfoType == SLIM_WEBDATA_TYPE_FORM)
			return slim_false;
		self->fInfoType = SLIM_WEBDATA_TYPE_HTTP;
		/* fall through */
	case SLIM_WEBDATA_TYPE_VALUE:
		self->fHolder[self->fItems].fValue = (slim_opaque)String_NewTS((TString)in_value);
		if(!self->fHolder[self->fItems].fValue)
			return slim_false;
		break;
	case SLIM_WEBDATA_TYPE_NAME:
	case SLIM_WEBDATA_TYPE_FORMNAME:
	case SLIM_WEBDATA_TYPE_FORMID:
		if(self->fInfoType == SLIM_WEBDATA_TYPE_HTTP)
			return slim_false;
		self->fInfoType = SLIM_WEBDATA_TYPE_FORM;
		/* fall through */
	default:
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_value != slim_nil);
#endif
		self->fHolder[self->fItems].fValue = (slim_opaque)FixedString_NewFS((TFixedString)in_value);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if(!self->fHolder[self->fItems].fValue)
			return slim_false;
#endif
		break;
	}
	self->fItems++;
	return slim_true;
}

SLIM_API slim_bool
TWebDataInput_Initialize(TWebDataInput *self, slim_int in_num)
{
	slim_int i;

	self->fItems = 0;
	self->fMaxItems = in_num;
	self->fInfoType = SLIM_WEBDATA_TYPE_LRU;
	self->fSearchFlag = SLIM_WEBDATA_FLAG_FORM_URL;
	self->fHolder = (TWebDataHolder *)slim_memory_alloc(sizeof(TWebDataHolder) * in_num);
	if(!self->fHolder)
		return slim_false;
	for(i=0; i<in_num; i++) {
		self->fHolder[i].fValue = (slim_opaque)slim_nil;
	}
	return slim_true;
}

SLIM_API void
TWebDataInput_Finalize(TWebDataInput *self)
{
	for(self->fItems-- ;self->fItems >=0; self->fItems--) {
		if(self->fHolder[self->fItems].fValue) {
			switch(self->fHolder[self->fItems].fType) {
			case SLIM_WEBDATA_TYPE_URL:
					TURLString_Delete((TURLString)self->fHolder[self->fItems].fValue);
				break;
			case SLIM_WEBDATA_TYPE_USER:
			case SLIM_WEBDATA_TYPE_PASS:
			case SLIM_WEBDATA_TYPE_CHALLENGE:
			case SLIM_WEBDATA_TYPE_NEXTNONCE:
			case SLIM_WEBDATA_TYPE_VALUE:
				if(self->fHolder[self->fItems].fValue){
					TString_Delete((TString)self->fHolder[self->fItems].fValue);
				}
				break;
			case SLIM_WEBDATA_TYPE_REALM:
			case SLIM_WEBDATA_TYPE_NAME:
			case SLIM_WEBDATA_TYPE_FORMID:
			case SLIM_WEBDATA_TYPE_FORMNAME:
				if(self->fHolder[self->fItems].fValue){
					TFixedString_Delete((TFixedString)self->fHolder[self->fItems].fValue);
				}
			default:
				break;
			}
		}
	}
	slim_memory_free(self->fHolder);
}

static slim_bool
TWebDataInput_CopyData(TWebDataInput *self, TWebDataInfo *out_info, slim_opaque *out_keys)
{
	slim_short info_type;
	slim_int i;

	info_type = TWebDataInput_InfoType(self);
	TWebDataInfo_Tidy(out_info, info_type);
	for(i=0; i<self->fItems; i++) {
		switch(self->fHolder[i].fType) {
		case SLIM_WEBDATA_TYPE_URL:
			out_keys[SLIM_WEBDATA_HASH_URL] = self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_REALM:
		case SLIM_WEBDATA_TYPE_NAME:
			out_keys[SLIM_WEBDATA_HASH_REALM] = self->fHolder[i].fValue;
			break;
		/* for HTTP */
		case SLIM_WEBDATA_TYPE_PORT:
			if(info_type != SLIM_WEBDATA_TYPE_HTTP)
				return slim_false;
			out_info->uHTTP.fPort = (slim_int)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_USER:
			if(info_type != SLIM_WEBDATA_TYPE_HTTP)
				return slim_false;
			out_info->uHTTP.fUser = (TString)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_PASS:
			if(info_type != SLIM_WEBDATA_TYPE_HTTP)
				return slim_false;
			out_info->uHTTP.fPass = (TString)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_CHALLENGE:
			if(info_type != SLIM_WEBDATA_TYPE_HTTP)
				return slim_false;
			out_info->uHTTP.fChallenge = (TString)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_NEXTNONCE:
			if(info_type != SLIM_WEBDATA_TYPE_HTTP)
				return slim_false;
			out_info->uHTTP.fNextNonce = (TString)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_NCOUNT:
			if(info_type != SLIM_WEBDATA_TYPE_HTTP)
				return slim_false;
			out_info->uHTTP.fNC = (slim_word)self->fHolder[i].fValue;
			break;
		/* for FORM */
		case SLIM_WEBDATA_TYPE_FORMNAME:
			if(info_type != SLIM_WEBDATA_TYPE_FORM)
				return slim_false;
			out_info->uForm.fFormName = (TFixedString)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_FORMID:
			if(info_type != SLIM_WEBDATA_TYPE_FORM)
				return slim_false;
			out_info->uForm.fFormID = (TFixedString)self->fHolder[i].fValue;
			break;
		case SLIM_WEBDATA_TYPE_VALUE:
			if(info_type != SLIM_WEBDATA_TYPE_FORM)
				return slim_false;
			out_info->uForm.fValue = (TString)self->fHolder[i].fValue;
			break;
		default:
			break;
		}
	}

	return slim_true;
}

/* TWebDataIterator method */
static void
TWebDataIterator_Copy(TWebDataIterator *self, slim_pix in_pix)
{
	TWebDataList *list;
	TWebDataInfo *info;
	slim_pix list_pix;
	slim_int i;

	list_pix = TTree_Parent(&self->fManager->fTree, in_pix);
	if(list_pix != self->fListPix) {
		list = TTree_LocateItem(&self->fManager->fTree, list_pix);
		for(i=0; i<SLIM_WEBDATA_HASH_enums; i++)
			self->fKey[i] = list[i].fKey;
		TTree_UnlocateItem(&self->fManager->fTree, list_pix);
	}
	info = TTree_LocateItem(&self->fManager->fTree, in_pix);
	TWebDataInfo_Copy(&self->fInfo, info);
	TTree_UnlocateItem(&self->fManager->fTree, in_pix);
	self->fInfoPix = in_pix;
	self->fListPix = list_pix;
}

static slim_int
TWebDataIterator_CountItems(TWebDataIterator *self, slim_int *out_hash_type)
{
	slim_int items, hash_type;
	slim_short j;

	items =0;
	hash_type = SLIM_WEBDATA_TYPE_LRU;
	for(j=1; j<SLIM_WEBDATA_FLAGs; j<<=1) {
		if(self->fParam & j) {
			items++;
			switch(j) {
			case SLIM_WEBDATA_FLAG_URL:
				hash_type = SLIM_WEBDATA_TYPE_URL;
				break;
			case SLIM_WEBDATA_FLAG_REALM:
				if(hash_type <= SLIM_WEBDATA_TYPE_URL)
					hash_type = SLIM_WEBDATA_TYPE_REALM;
				break;
			default:
				break;
			}
		}
	}

	if(out_hash_type)
		*out_hash_type = hash_type;
	return items;
}

#define SLIM_WEBDATA_ITR_NEXT 1
#define SLIM_WEBDATA_ITR_PREV 0
static slim_bool TWebDataManager_DecodeInfo(TWebDataManager *self, TWebDataInfo *inout_info);

static slim_pix
TWebDataIterator_FindItem(TWebDataIterator *self, slim_int in_items, slim_int in_hash_type, slim_int in_next_type)
{
	TWebDataList *list;
	TWebDataInfo *info;
	slim_int i;
	slim_bool ok;
	slim_pix pix, list_pix;
	
	SLIM_BOOL_UNINITIALIZE(ok);

	if(in_next_type) {
		pix = TWebDataManager_NextInfo(self->fManager, self->fInfoPix, in_hash_type);
	}else{
		pix = TWebDataManager_PrevInfo(self->fManager, self->fInfoPix, in_hash_type);
	}
	while(pix != slim_pix_nil) {
		for(i=0; i<in_items; i++) {
			ok = slim_true;
			if(self->fParam & SLIM_WEBDATA_FLAG_URL) {
				list_pix = TTree_Parent(&self->fManager->fTree, pix);
				if(self->fListPix != list_pix){
					list = TTree_LocateItem(&self->fManager->fTree, list_pix);
					if(!TURLString_EqualProc((TFixedString)list[SLIM_WEBDATA_HASH_URL].fKey,
											 (TFixedString)self->fKey[SLIM_WEBDATA_HASH_URL], self->fParam) ) {
						TTree_UnlocateItem(&self->fManager->fTree, list_pix);
						ok = slim_false;
						break;
					}
					TTree_UnlocateItem(&self->fManager->fTree, list_pix);
					ok = slim_true;
				}
			}
			if(ok && self->fParam & SLIM_WEBDATA_FLAG_REALM) {
				list_pix = TTree_Parent(&self->fManager->fTree, pix);
				if(self->fListPix != list_pix){
					list = TTree_LocateItem(&self->fManager->fTree, list_pix);
					if(!TFixedString_EqualFS((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey, (TFixedString)self->fKey[SLIM_WEBDATA_HASH_REALM])) {
						TTree_UnlocateItem(&self->fManager->fTree, list_pix);
						ok = slim_false;
						break;
					}
					TTree_UnlocateItem(&self->fManager->fTree, list_pix);
				}
				ok = slim_true;
			}
			if(ok && self->fParam & SLIM_WEBDATA_FLAG_PORT) {
				info = TTree_LocateItem(&self->fManager->fTree, pix);
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_HTTP) {
					if(info->uHTTP.fPort != self->fInfo.uHTTP.fPort) {
						TTree_UnlocateItem(&self->fManager->fTree, pix);
						ok = slim_false;
						break;
					}
					ok = slim_true;
				}
				TTree_UnlocateItem(&self->fManager->fTree, pix);
			}
			if(ok && self->fParam & SLIM_WEBDATA_FLAG_FORMNAME) {
				info = TTree_LocateItem(&self->fManager->fTree, pix);
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
					if(info->uForm.fFormName && (!TFixedString_EqualFS(info->uForm.fFormName, self->fInfo.uForm.fFormName)) ) {
						TTree_UnlocateItem(&self->fManager->fTree, pix);
						ok = slim_false;
						break;
					}
					ok = slim_true;
				}
				TTree_UnlocateItem(&self->fManager->fTree, pix);
			}
			if(ok && self->fParam & SLIM_WEBDATA_FLAG_FORMID) {
				info = TTree_LocateItem(&self->fManager->fTree, pix);
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
					if(info->uForm.fFormID && (!TFixedString_EqualFS(info->uForm.fFormID, self->fInfo.uForm.fFormID)) ) {
						TTree_UnlocateItem(&self->fManager->fTree, pix);
						ok = slim_false;
						break;
					}
					ok = slim_true;
				}
				TTree_UnlocateItem(&self->fManager->fTree, pix);
			}
			if(ok && self->fParam & SLIM_WEBDATA_FLAG_STRING) {
				info = TTree_LockItem(&self->fManager->fTree, pix);
				if(!TWebDataManager_DecodeInfo(self->fManager, info)){
					TTree_UnlockItem(&self->fManager->fTree, pix);
					ok = slim_false;
					break;
				}
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
					if(info->uForm.fValue) {
						if(!slim_ss_prefix_ss(TString_Locate(info->uForm.fValue), TString_Length(info->uForm.fValue), self->fSearchStr, self->fSearchStrLen)) {
							TString_Unlocate(info->uForm.fValue);
							TTree_UnlockItem(&self->fManager->fTree, pix);
							ok = slim_false;
							break;
						}
						TString_Unlocate(info->uForm.fValue);
						ok = slim_true;
					}
				}else if(info->uObj.fType == SLIM_WEBDATA_TYPE_HTTP) {
					if(info->uHTTP.fUser) {
						if(!slim_ss_prefix_ss(TString_Locate(info->uHTTP.fUser), TString_Length(info->uHTTP.fUser), self->fSearchStr, self->fSearchStrLen)) {
							TString_Unlocate(info->uHTTP.fUser);
							TTree_UnlockItem(&self->fManager->fTree, pix);
							ok = slim_false;
							break;
						}
						TString_Unlocate(info->uHTTP.fUser);
						ok = slim_true;
					}
				}
				TTree_UnlockItem(&self->fManager->fTree, pix);
			}
		}
		if(ok)
			break;
		if(in_next_type == SLIM_WEBDATA_ITR_NEXT) {
			pix = TWebDataManager_NextInfo(self->fManager, pix, in_hash_type);
		}else{
			pix = TWebDataManager_PrevInfo(self->fManager, pix, in_hash_type);
		}
	}
	return pix;
}


SLIM_API slim_bool
TWebDataIterator_Next(TWebDataIterator *self)
{
	slim_int items, next_type;
	slim_pix pix;

	items = TWebDataIterator_CountItems(self, &next_type);

	pix = TWebDataIterator_FindItem(self, items, next_type, SLIM_WEBDATA_ITR_NEXT);

	if(pix == slim_pix_nil)
		return slim_false;

	TWebDataIterator_Copy(self, pix);

	return slim_true;
}

SLIM_API slim_bool
TWebDataIterator_Prev(TWebDataIterator *self)
{
	slim_int items, next_type;
	slim_pix pix;

	items = TWebDataIterator_CountItems(self, &next_type);

	pix = TWebDataIterator_FindItem(self, items, next_type, SLIM_WEBDATA_ITR_PREV);

	if(pix == slim_pix_nil)
		return slim_false;

	TWebDataIterator_Copy(self, pix);

	return slim_true;
}

SLIM_API slim_bool
TWebDataIterator_FindDefault(TWebDataIterator *self)
{
	slim_bool ok = slim_false;
	do{
		if(TWebDataIterator_IsDefault(self)){
			ok = slim_true;
			break;
		}
	}while(TWebDataIterator_Next(self));
	return ok;
}

SLIM_API slim_bool
TWebDataIterator_NextFormItem(TWebDataIterator *self, slim_pix in_form_pix)
{
	TWebDataInfo_Form *form;
	slim_pix pix;

	if(in_form_pix == slim_pix_nil)
		return slim_false;
	form = (TWebDataInfo_Form *)TTree_LocateItem(&self->fManager->fTree, in_form_pix);
	pix = form->fNextFormPix;
	TTree_UnlocateItem(&self->fManager->fTree, in_form_pix);
	if(pix == slim_pix_nil)
		return slim_false;

	TWebDataIterator_Copy(self, pix);

	return slim_true;
}

SLIM_API slim_bool
TWebDataIterator_PrevFormItem(TWebDataIterator *self, slim_pix in_form_pix)
{
	TWebDataInfo_Form *form;
	slim_pix pix;

	if(in_form_pix == slim_pix_nil)
		return slim_false;
	form = (TWebDataInfo_Form *)TTree_LocateItem(&self->fManager->fTree, in_form_pix);
	pix = form->fPrevFormPix;
	TTree_UnlocateItem(&self->fManager->fTree, in_form_pix);
	if(pix == slim_pix_nil)
		return slim_false;

	TWebDataIterator_Copy(self, pix);

	return slim_true;
}

SLIM_API void
TWebDataIterator_Finalize(TWebDataIterator *self)
{
	slim_memset(self, 0, sizeof(TWebDataIterator));
	slim_memory_free(self);
}

/* TWebDataManager methods */
SLIM_API slim_bool
TWebDataManager_SetDefault(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;
	slim_bool seted;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	seted = TWebDataInfo_IsDefault(info);
	TWebDataInfo_SetDefault(info);
	TWebDataInfo_Preserve(info);
	TWebDataInfo_CancelVolatile(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	if(seted)
		return slim_false;

	self->fDataNum--;
	return slim_true;
}

SLIM_API slim_bool
TWebDataManager_Preserve(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;
	slim_bool seted;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	seted = TWebDataInfo_IsPreserve(info);
	TWebDataInfo_Preserve(info);
	TWebDataInfo_CancelVolatile(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	if(seted){
		return slim_false;
	}
	self->fDataNum--;
	return slim_true;
}

SLIM_API slim_bool
TWebDataManager_Volatile(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;
	slim_bool seted;
	info = TTree_LocateItem(&self->fTree, in_info_pix);
	seted = TWebDataInfo_IsVolatile(info);
	TWebDataInfo_Volatile(info);
	TWebDataInfo_CancelPreserve(info);
	TWebDataInfo_CancelDefault(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return !seted;
}

SLIM_API slim_bool
TWebDataManager_SetCrypted(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;
	slim_bool seted;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	seted = TWebDataInfo_IsCrypted(info);
	TWebDataInfo_SetCrypted(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return !seted;
}

SLIM_API void
TWebDataManager_CancelDefault(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;
	slim_bool seted;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	seted = TWebDataInfo_IsDefault(info);
	TWebDataInfo_CancelDefault(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	if(seted)
		self->fDataNum++;
}

SLIM_API void
TWebDataManager_CancelPreserve(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;
	slim_bool seted;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	seted = TWebDataInfo_IsPreserve(info);
	TWebDataInfo_CancelPreserve(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	if(seted)
		self->fDataNum++;
}

SLIM_API void
TWebDataManager_CancelVolatile(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	TWebDataInfo_CancelVolatile(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
}

SLIM_API void
TWebDataManager_SetDecrypted(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Object *info;

	info = TTree_LocateItem(&self->fTree, in_info_pix);
	TWebDataInfo_SetDecrypted(info);
	TTree_UnlocateItem(&self->fTree, in_info_pix);
}

static slim_pix
TWebDataManager_NextList(TWebDataManager *self, slim_pix in_list_pix, slim_int in_key_type)
{
	TWebDataList *list;
	slim_pix pix;
	
	list = TTree_LocateItem(&self->fTree, in_list_pix);
	pix = list[in_key_type].fNextPix;
	TTree_UnlocateItem(&self->fTree, in_list_pix);
	return pix;
}

static slim_pix
TWebDataManager_PrevList(TWebDataManager *self, slim_pix in_list_pix, slim_int in_key_type)
{
	TWebDataList *list;
	slim_pix pix;
	
	list = TTree_LocateItem(&self->fTree, in_list_pix);
	pix = list[in_key_type].fPrevPix;
	TTree_UnlocateItem(&self->fTree, in_list_pix);
	return pix;
}

slim_pix
TWebDataManager_NextInfo(TWebDataManager *self, slim_pix in_info_pix, slim_int in_key_type)
{
	TWebDataInfo *info;
	slim_pix pix;

	if(in_info_pix == slim_pix_nil)
		return slim_pix_nil;

	if(in_key_type == SLIM_WEBDATA_TYPE_LRU) {
		info = TTree_LocateItem(&self->fTree, in_info_pix);
		pix = info->uObj.fLRUNextPix;
		TTree_UnlocateItem(&self->fTree, in_info_pix);
	}else{
		pix = TTree_Next(&self->fTree, in_info_pix);
		if(pix == slim_pix_nil) {
			pix = TTree_Parent(&self->fTree, in_info_pix);
			pix = TWebDataManager_NextList(self, pix, in_key_type);
			if(!pix)
				return slim_pix_nil;
			pix = TTree_FirstChild(&self->fTree, pix);
		}
	}
	return pix;
}

slim_pix
TWebDataManager_PrevInfo(TWebDataManager *self, slim_pix in_info_pix, slim_int in_key_type)
{
	TWebDataInfo *info;
	slim_pix pix;

	if(in_info_pix == slim_pix_nil)
		return slim_pix_nil;

	if(in_key_type == SLIM_WEBDATA_TYPE_LRU) {
		info = TTree_LocateItem(&self->fTree, in_info_pix);
		pix = info->uObj.fLRUPrevPix;
		TTree_UnlocateItem(&self->fTree, in_info_pix);
	}else{
		pix = TTree_Prev(&self->fTree, in_info_pix);
		if(pix == slim_pix_nil) {
			pix = TTree_Parent(&self->fTree, in_info_pix);
			pix = TWebDataManager_PrevList(self, pix, in_key_type);
			if(!pix)
				return slim_pix_nil;
			pix = TTree_LastChild(&self->fTree, pix);
		}
	}
	return pix;
}

static void
TWebDataManager_ChainLastList(TWebDataManager *self, slim_pix in_list_pix)
{
	TWebDataList *list, *next_list;
	slim_pix pix, next_pix = slim_pix_nil;
	slim_int i, hash_num;

	list = TTree_LocateItem(&self->fTree, in_list_pix);
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		if(list[i].fKey) {
			pix = (slim_pix)THash_Find1(&self->fHashHolder[i].fHash, list[i].fKey, &hash_num);
			while(pix) {
				next_pix = pix;
				pix = TWebDataManager_NextList(self, pix, i);
			}
			if(next_pix != in_list_pix) {
				list[i].fPrevPix = next_pix;
				if(next_pix) {
					next_list = TTree_LocateItem(&self->fTree, next_pix);
					next_list[i].fNextPix = in_list_pix;
					TTree_UnlocateItem(&self->fTree, next_pix);
				}
			}
			if(next_pix == slim_pix_nil) {
				THash_Insert1(&self->fHashHolder[i].fHash, (slim_opaque)in_list_pix, &list[i], hash_num);
			}
		} else {
			list[i].fPrevPix = slim_pix_nil;
		}
		list[i].fNextPix = slim_pix_nil;
	}
	TTree_UnlocateItem(&self->fTree, in_list_pix);
	TTree_ChainChildLast(&self->fTree, TTree_Root(&self->fTree), in_list_pix);
}

void
TWebDataManager_ChainFirstList(TWebDataManager *self, slim_pix in_list_pix)
{
	TWebDataList *list, *next_list;
	slim_pix next_pix;
	slim_int i, hash_num;

	list = TTree_LocateItem(&self->fTree, in_list_pix);
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		if(list[i].fKey) {
			next_pix = (slim_pix)THash_Find1(&self->fHashHolder[i].fHash, list[i].fKey, &hash_num);
			if(next_pix != in_list_pix) {
				list[i].fNextPix = next_pix;
				if(next_pix) {
					next_list = TTree_LocateItem(&self->fTree, next_pix);
					next_list[i].fPrevPix = in_list_pix;
					TTree_UnlocateItem(&self->fTree, next_pix);
				}
				THash_Insert1(&self->fHashHolder[i].fHash, (slim_opaque)in_list_pix, &list[i], hash_num);
			}
		} else {
			list[i].fNextPix = slim_pix_nil;
		}
		list[i].fPrevPix = slim_pix_nil;
	}
	TTree_UnlocateItem(&self->fTree, in_list_pix);
	TTree_ChainChildFirst(&self->fTree, TTree_Root(&self->fTree), in_list_pix);
}

static slim_pix
TWebDataManager_AppendListX(TWebDataManager *self, slim_opaque *in_keys, slim_bool in_first)
{
	slim_pix pix;
	TWebDataList *list;

	pix = TTree_ZeroNewItem(&self->fTree, sizeof(TWebDataList) * SLIM_WEBDATA_HASH_enums);
	if(!pix)
		return slim_pix_nil;
	list = TTree_LockItem(&self->fTree, pix);
	list[SLIM_WEBDATA_HASH_URL].fKey = (slim_opaque)URLString_NewUS((TURLString)in_keys[SLIM_WEBDATA_HASH_URL]);
	list[SLIM_WEBDATA_HASH_URL].fNextPix = list[SLIM_WEBDATA_HASH_URL].fPrevPix = slim_pix_nil;
	list[SLIM_WEBDATA_HASH_REALM].fKey = (slim_opaque)FixedString_NewFS((TFixedString)in_keys[SLIM_WEBDATA_HASH_REALM]);
	list[SLIM_WEBDATA_HASH_REALM].fNextPix = list[SLIM_WEBDATA_HASH_REALM].fPrevPix = slim_pix_nil;
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	if(self->fDebugProc){
		(*self->fDebugProc)("  url: %s", TURLString_Lock((TURLString)list[SLIM_WEBDATA_HASH_URL].fKey));
		(*self->fDebugProc)("  realm: %s", TFixedString_Lock((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey));
		TURLString_Unlock((TURLString)list[SLIM_WEBDATA_HASH_URL].fKey);
		TFixedString_Unlock((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey);
	}
#endif
	TTree_UnlockItem(&self->fTree, pix);
	if(in_first){
		TWebDataManager_ChainFirstList(self, pix);
	}else{
		TWebDataManager_ChainLastList(self, pix);
	}
	return pix;
}

#define TWebDataManager_AppendList(self, keys) TWebDataManager_AppendListX((self), (keys), slim_false)
#define TWebDataManager_PrependList(self, keys) TWebDataManager_AppendListX((self), (keys), slim_true)

static void
TWebDataManager_TidyList(TWebDataManager *self, slim_pix in_pix)
{
	TWebDataList *list;

	list = TTree_LocateItem(&self->fTree, in_pix);
	if(list[SLIM_WEBDATA_HASH_URL].fKey) {
		TURLString_Delete((TURLString)list[SLIM_WEBDATA_HASH_URL].fKey);
	}
	if(list[SLIM_WEBDATA_HASH_REALM].fKey) {
		TFixedString_Delete((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey);
	}
	slim_memset(list, 0, sizeof(TWebDataList) * SLIM_WEBDATA_HASH_enums);
	TTree_UnlocateItem(&self->fTree, in_pix);
}


static void
TWebDataManager_RemoveList(TWebDataManager *self, slim_pix in_pix)
{
	slim_pix next_pix, prev_pix;
	slim_int i, hash = 0;
	TWebDataList *list, *tmp_list;

	list = TTree_LocateItem(&self->fTree, in_pix);
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		next_pix = list[i].fNextPix;
		prev_pix = list[i].fPrevPix;
		if(next_pix) {
			tmp_list = TTree_LocateItem(&self->fTree, next_pix);
			tmp_list[i].fPrevPix = prev_pix;
			TTree_UnlocateItem(&self->fTree, next_pix);
		}
		if(prev_pix) {
			tmp_list = TTree_LocateItem(&self->fTree, prev_pix);
			tmp_list[i].fNextPix = next_pix;
			TTree_UnlocateItem(&self->fTree, prev_pix);
		}else{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
			THash_Find1(&self->fHashHolder[i].fHash, list[i].fKey, &hash);/* list hash must be match with next pix's hash */
#else
			prev_pix = (slim_pix)THash_Find1(&self->fHashHolder[i].fHash, list[i].fKey, &hash);/* list hash must be match with next pix's hash */
#endif
			THash_Insert1(&self->fHashHolder[i].fHash, (slim_opaque)next_pix, &list[i], hash);
		}
	}
	TTree_UnlocateItem(&self->fTree, in_pix);
	TWebDataManager_TidyList(self, in_pix);
	TTree_Unchain(&self->fTree, in_pix);
}

void
TWebDataManager_UnchainFormItem(TWebDataManager *self, slim_pix in_pix)
{
	TWebDataInfo_Form *info, *tmp_info;
	slim_pix next_pix, prev_pix;

	if(in_pix == slim_pix_nil)
		return;
	info = TTree_LocateItem(&self->fTree, in_pix);
	if(info->fType != SLIM_WEBDATA_TYPE_FORM){
		TTree_UnlocateItem(&self->fTree, in_pix);
		return;
	}
	next_pix = info->fNextFormPix;
	prev_pix = info->fPrevFormPix;
	if(next_pix) {
		tmp_info = TTree_LocateItem(&self->fTree, next_pix);
		tmp_info->fPrevFormPix = prev_pix;
		TTree_UnlocateItem(&self->fTree, next_pix);
	}
	if(prev_pix) {
		tmp_info = TTree_LocateItem(&self->fTree, prev_pix);
		tmp_info->fNextFormPix = next_pix;
		TTree_UnlocateItem(&self->fTree, prev_pix);
	}else if(self->fLRUFirstPix == in_pix){
		self->fLRUFirstPix = next_pix;
	}
	info->fNextFormPix = info->fPrevFormPix = slim_pix_nil;
	info->fReferenceCount--;
	info->fFlag &= ~SLIM_WEBDATA_FLAG_HAS_FORM;
	TTree_UnlocateItem(&self->fTree, in_pix);
}

static void
TWebDataManager_UnchainInfo(TWebDataManager *self, slim_pix in_pix)
{
	TWebDataInfo *info, *tmp_info;
	slim_pix next_pix, prev_pix;

	if(in_pix == slim_pix_nil)
		return;
	info = TTree_LocateItem(&self->fTree, in_pix);
	next_pix = info->uObj.fLRUNextPix;
	prev_pix = info->uObj.fLRUPrevPix;
	if(next_pix) {
		tmp_info = TTree_LocateItem(&self->fTree, next_pix);
		tmp_info->uObj.fLRUPrevPix = prev_pix;
		TTree_UnlocateItem(&self->fTree, next_pix);
	}else if(self->fLRULastPix == in_pix){
		self->fLRULastPix = prev_pix;
	}
	if(prev_pix) {
		tmp_info = TTree_LocateItem(&self->fTree, prev_pix);
		tmp_info->uObj.fLRUNextPix = next_pix;
		TTree_UnlocateItem(&self->fTree, prev_pix);
	}else if(self->fLRUFirstPix == in_pix){
		self->fLRUFirstPix = next_pix;
	}
	TTree_UnlocateItem(&self->fTree, in_pix);
}

void
TWebDataManager_ChainFirstInfo(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo *info;

	if(in_info_pix == slim_pix_nil)
		return;
	TWebDataManager_UnchainInfo(self, in_info_pix);
	info = TTree_LocateItem(&self->fTree, in_info_pix);
	info->uObj.fLRUPrevPix = slim_pix_nil;
	info->uObj.fLRUNextPix = self->fLRUFirstPix;
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	if(self->fLRUFirstPix) {
		info = TTree_LocateItem(&self->fTree, self->fLRUFirstPix);
		info->uObj.fLRUPrevPix = in_info_pix;
		TTree_UnlocateItem(&self->fTree, self->fLRUFirstPix); 
	}
	self->fLRUFirstPix = in_info_pix;
	if(self->fLRULastPix == slim_pix_nil)
		self->fLRULastPix = in_info_pix;
}

static void
TWebDataManager_ChainLastInfo(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo *info;

	if(in_info_pix == slim_pix_nil)
		return;
	TWebDataManager_UnchainInfo(self, in_info_pix);
	info = TTree_LocateItem(&self->fTree, in_info_pix);
	info->uObj.fLRUNextPix = slim_pix_nil;
	info->uObj.fLRUPrevPix = self->fLRULastPix;
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	if(self->fLRULastPix) {
		info = TTree_LocateItem(&self->fTree, self->fLRULastPix);
		info->uObj.fLRUNextPix = in_info_pix;
		TTree_UnlocateItem(&self->fTree, self->fLRULastPix); 
	}
	self->fLRULastPix = in_info_pix;
	if(self->fLRUFirstPix == slim_pix_nil)
		self->fLRUFirstPix = in_info_pix;
}

slim_bool
TWebDataManager_SetFlag(TWebDataManager *self, slim_pix in_info_pix, slim_short in_flag)
{
	TWebDataInfo_Object *obj;
	if(in_info_pix == slim_pix_nil)
		return slim_false;
	obj = TTree_LocateItem(&self->fTree, in_info_pix);
	obj->fFlag |= in_flag;
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return slim_true;
}

slim_bool
TWebDataManager_CancelFlag(TWebDataManager *self, slim_pix in_info_pix, slim_short in_flag)
{
	TWebDataInfo_Object *obj;
	if(in_info_pix == slim_pix_nil)
		return slim_false;
	obj = TTree_LocateItem(&self->fTree, in_info_pix);
	obj->fFlag &= ~in_flag;
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return slim_true;
}

static slim_bool
TWebDataManager_TidyInfo(TWebDataManager *self, slim_pix in_pix)
{
	TWebDataInfo *info;
	TWebDataInfo_HTTP *info_http;
	TWebDataInfo_Form *info_form;
	slim_int size;
	slim_bool ok = slim_true;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	size = 0;
#endif

	SLIM_INT_UNINITIALIZE(size);

	info = TTree_LocateItem(&self->fTree, in_pix);
	switch(info->uObj.fType) {
	case SLIM_WEBDATA_TYPE_HTTP:
		info_http = (TWebDataInfo_HTTP *)info;
		if(info_http->fUser) {
			TString_Delete(info_http->fUser);
		}
		if(info_http->fPass) {
			TString_Delete(info_http->fPass);
		}
		if(info_http->fChallenge) {
			TString_Delete(info_http->fChallenge);
		}
		if(info_http->fNextNonce) {
			TString_Delete(info_http->fNextNonce);
		}
		size = sizeof(TWebDataInfo_HTTP);
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		info_form = (TWebDataInfo_Form *)info;
		info_form->fReferenceCount--;
		if(info_form->fReferenceCount > 0){
			ok = slim_false;
			break;
		}
		if(info_form->fFormName) {
			TFixedString_Delete(info_form->fFormName);
		}
		if(info_form->fFormID) {
			TFixedString_Delete(info_form->fFormID);
		}
		if(info_form->fValue) {
			TString_Delete(info_form->fValue);
		}
		size = sizeof(TWebDataInfo_Form);
		break;
	}
	if(ok){
		TWebDataManager_UnchainInfo(self, in_pix);
		slim_memset(info, 0, size);
	}
	TTree_UnlocateItem(&self->fTree, in_pix);
	return ok;
}

static void
TWebDataManager_TidyInfoX(TWebDataManager *self, slim_pix in_pix)
{
	TWebDataInfo *info;
	TWebDataInfo_HTTP *info_http;
	TWebDataInfo_Form *info_form;

	info = TTree_LocateItem(&self->fTree, in_pix);
	switch(info->uObj.fType) {
	case SLIM_WEBDATA_TYPE_HTTP:
		info_http = (TWebDataInfo_HTTP *)info;
		if(info_http->fUser) {
			TString_Delete(info_http->fUser);
		}
		if(info_http->fPass) {
			TString_Delete(info_http->fPass);
		}
		if(info_http->fChallenge) {
			TString_Delete(info_http->fChallenge);
		}
		if(info_http->fNextNonce) {
			TString_Delete(info_http->fNextNonce);
		}
		slim_memset(info_http, 0, sizeof(TWebDataInfo_HTTP));
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		info_form = (TWebDataInfo_Form *)info;
		if(info_form->fFormName) {
			TFixedString_Delete(info_form->fFormName);
		}
		if(info_form->fFormID) {
			TFixedString_Delete(info_form->fFormID);
		}
		if(info_form->fValue) {
			TString_Delete(info_form->fValue);
		}
		slim_memset(info_form, 0, sizeof(TWebDataInfo_Form));
		break;
	}
	TTree_UnlocateItem(&self->fTree, in_pix);
}

void
TWebDataManager_RemoveInfo(TWebDataManager *self, slim_pix in_pix)
{
	slim_pix info_pix, list_pix;

	list_pix = TTree_Parent(&self->fTree, in_pix);
	if(TWebDataManager_TidyInfo(self, in_pix)){
		TWebDataManager_UnchainFormItem(self, in_pix);
		TTree_Remove(&self->fTree, in_pix);
		self->fDataNum--;
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
		if(self->fDebugProc)
			(*self->fDebugProc)("Remove: (%x)", in_pix);
		if(self->fDumpProc)
			(*self->fDumpProc)(self);
#endif
	}
	info_pix = TTree_FirstChild(&self->fTree, list_pix);
	if(info_pix == slim_pix_nil){
		TWebDataManager_RemoveList(self, list_pix);
	}
}

static slim_pix
TWebDataManager_ChainInfo(TWebDataManager *self, TWebDataInfo *in_info, slim_pix in_list_pix, slim_bool in_first, slim_bool *out_find)
{
	TWebDataInfo *tmp_info;
	slim_pix pix;
	slim_int result = 1;
	slim_bool ok;

	if(in_list_pix == slim_pix_nil || in_info == slim_nil)
		return slim_pix_nil;

	pix = TTree_FirstChild(&self->fTree, in_list_pix);
	if(pix == slim_pix_nil){
		if(out_find)
			*out_find = slim_false;
		return slim_pix_nil;
	}
	while(pix) {
		ok = slim_false;
		tmp_info = TTree_LocateItem(&self->fTree, pix);
		switch(in_info->uObj.fType) {
		case SLIM_WEBDATA_TYPE_HTTP:
			if(tmp_info->uObj.fType == SLIM_WEBDATA_TYPE_HTTP) {
				if(in_info->uHTTP.fUser && tmp_info->uHTTP.fUser) {
					result = TString_CompareTS(in_info->uHTTP.fUser, tmp_info->uHTTP.fUser);
					
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
					if(result != 0)
#else
					if(result > 0)
#endif
						break;
					ok = slim_true;
				}
				if((result == 0) && in_info->uHTTP.fPass && tmp_info->uHTTP.fPass) {
					result = TString_CompareTS(in_info->uHTTP.fPass, tmp_info->uHTTP.fPass);
				}
			}
			break;
		case SLIM_WEBDATA_TYPE_FORM:
			if(tmp_info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
				if(in_info->uForm.fValue && tmp_info->uForm.fValue) {
					result = TString_CompareTS(in_info->uForm.fValue, tmp_info->uForm.fValue);
				
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
					if(result != 0)
#else
					if(result > 0)
#endif
						break;
					ok = slim_true;
				}
				if((result == 0) && in_info->uForm.fFormName && tmp_info->uForm.fFormName) {
					result = TFixedString_CompareFS(in_info->uForm.fFormName, tmp_info->uForm.fFormName);
				}
				if((result == 0) && in_info->uForm.fFormID && tmp_info->uForm.fFormID) {
					result = TFixedString_CompareFS(in_info->uForm.fFormID, tmp_info->uForm.fFormID);
				}
			}
			break;
		default:
			break;
		}
		TTree_UnlocateItem(&self->fTree, pix);
		if(ok)
			break;
		pix = TTree_Next(&self->fTree, pix);
	}
	if(result == 0 || pix == slim_pix_nil) {
		if(out_find)
			*out_find = slim_true;
	}else if(out_find){
		*out_find = slim_false;
	}
	return pix;
}

static slim_pix
TWebDataManager_AppendInfo(TWebDataManager *self, TWebDataInfo *in_info, slim_pix in_list_pix, slim_bool in_first)
{
	slim_pix pix, info_pix;
	TWebDataInfo_HTTP *info_http;
	TWebDataInfo_Form *info_form;
	slim_bool find;

	info_pix = TWebDataManager_ChainInfo(self, in_info, in_list_pix, in_first, &find);
	if(find && info_pix != slim_pix_nil) {
		pix = info_pix;
	}else{
		switch(in_info->uObj.fType) {
		case SLIM_WEBDATA_TYPE_HTTP:
			pix = TTree_ZeroNewItem(&self->fTree, sizeof(TWebDataInfo_HTTP));
			if(!pix)
				return slim_pix_nil;
			info_http = TTree_LockItem(&self->fTree, pix);
			slim_memcpy(info_http, in_info, sizeof(TWebDataInfo_Object)); /* Info_Object does not have any handles */
			if(in_info->uHTTP.fUser){
				info_http->fUser = String_NewTS(in_info->uHTTP.fUser);
				if(!info_http->fUser){
					goto error;
				}
			}
			if(in_info->uHTTP.fPass){
				info_http->fPass = String_NewTS(in_info->uHTTP.fPass);
				if(!info_http->fPass){
					TString_Delete(info_http->fUser);	
					goto error;
				}
			}
			TTree_UnlockItem(&self->fTree, pix);
			break;
		case SLIM_WEBDATA_TYPE_FORM:
			pix = TTree_ZeroNewItem(&self->fTree, sizeof(TWebDataInfo_Form));	
			if(!pix)
				return slim_pix_nil;
			info_form = TTree_LockItem(&self->fTree, pix);
			slim_memcpy(info_form, in_info, sizeof(TWebDataInfo_Object)); /* Info_Object does not have any handles */
			if(in_info->uForm.fFormID){
				info_form->fFormID = FixedString_NewFS(in_info->uForm.fFormID);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if(!info_form->fFormID){
					goto error;
				}
#endif
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
				if(self->fDebugProc){
					(*self->fDebugProc)("  FormID: %s", TFixedString_Lock(info_form->fFormID));
					TFixedString_Unlock(info_form->fFormID);
				}
#endif
			}else{
				info_form->fFormID = slim_nil;
			}
			if(in_info->uForm.fFormName){
				info_form->fFormName = FixedString_NewFS(in_info->uForm.fFormName);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if(!info_form->fFormName){
					if(info_form->fFormID){
						TFixedString_Delete(info_form->fFormID);
					}
					goto error;
				}
#endif
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
				if(self->fDebugProc){
					(*self->fDebugProc)("  FormName: %s", TFixedString_Lock(info_form->fFormName));
					TFixedString_Unlock(info_form->fFormName);
				}
#endif
			}else{
				info_form->fFormName = slim_nil;
			}
			if(in_info->uForm.fValue){
				info_form->fValue = String_NewTS(in_info->uForm.fValue);
				if(!info_form->fValue){
					if(info_form->fFormID){
						TFixedString_Delete(info_form->fFormID);
					}
					if(info_form->fFormName){
						TFixedString_Delete(info_form->fFormName);
					}
					goto error;
				}
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
				if(self->fDebugProc){
					(*self->fDebugProc)("  Value: %s", TString_Lock(info_form->fValue));
					TString_Unlock(info_form->fValue);
				}
#endif
			}else{
				info_form->fValue = slim_nil;
			}
			info_form->fNextFormPix = in_info->uForm.fNextFormPix;
			info_form->fPrevFormPix = in_info->uForm.fPrevFormPix;
			info_form->fReferenceCount = in_info->uForm.fReferenceCount;
			TTree_UnlockItem(&self->fTree, pix);
			break;
		default:
			return slim_pix_nil;
		}
		self->fDataNum++;
	}

	if(info_pix == slim_pix_nil){
		if(find){
			TTree_ChainChildLast(&self->fTree, in_list_pix, pix);
		}else{
			TTree_ChainChildFirst(&self->fTree, in_list_pix, pix);
		}
	}else if(!find){
		TTree_ChainChildBefore(&self->fTree, in_list_pix, info_pix, pix);
	}


	if(in_first) {
		TWebDataManager_ChainFirstInfo(self, pix);
	}else{
		TWebDataManager_ChainLastInfo(self, pix);
	}

	if(self->fDataNum > self->fMaxDataNum) {
		TWebDataManager_RemoveInfo(self, self->fLRULastPix);
	}

	return pix;
error:
	TTree_UnlockItem(&self->fTree, pix);
	TTree_Remove(&self->fTree, pix);
	return slim_pix_nil;
}

static slim_bool
TWebDataManager_DecodeInfo(TWebDataManager *self, TWebDataInfo *inout_info)
{
	TString tstr = slim_nil;

	if(!TWebDataInfo_IsCrypted(&inout_info->uObj))
		return slim_true;
	if(!self->fDecodeStringProc)
		return slim_false;
	switch(inout_info->uObj.fType){
	case SLIM_WEBDATA_TYPE_HTTP:
		if(inout_info->uHTTP.fUser){
			tstr = (*self->fDecodeStringProc)((slim_byte *)TString_Lock(inout_info->uHTTP.fUser), TString_Length(inout_info->uHTTP.fUser), (slim_byte *)TString_Lock(self->fMasterKey), TString_Length(self->fMasterKey));
			TString_Unlock(inout_info->uHTTP.fUser); TString_Unlock(self->fMasterKey);
			if(!tstr)
				return slim_false;
			TString_Delete(inout_info->uHTTP.fUser);
			inout_info->uHTTP.fUser = tstr;
			tstr = slim_nil;
		}
		if(inout_info->uHTTP.fPass){
			tstr = (*self->fDecodeStringProc)((slim_byte *)TString_Lock(inout_info->uHTTP.fPass), TString_Length(inout_info->uHTTP.fPass), (slim_byte *)TString_Lock(self->fMasterKey), TString_Length(self->fMasterKey));
			TString_Unlock(inout_info->uHTTP.fPass); TString_Unlock(self->fMasterKey);
			if(!tstr)
				return slim_false;
			TString_Delete(inout_info->uHTTP.fPass);
			inout_info->uHTTP.fPass = tstr;
			tstr = slim_nil;
		}
		break;
	case SLIM_WEBDATA_TYPE_FORM:
		if(inout_info->uForm.fValue){
			tstr = (*self->fDecodeStringProc)((slim_byte *)TString_Lock(inout_info->uForm.fValue), TString_Length(inout_info->uForm.fValue), (slim_byte *)TString_Lock(self->fMasterKey), TString_Length(self->fMasterKey));
			TString_Unlock(inout_info->uForm.fValue); TString_Unlock(self->fMasterKey);
			if(!tstr)
				return slim_false;
			TString_Delete(inout_info->uForm.fValue);
			inout_info->uForm.fValue = tstr;
			tstr = slim_nil;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TWebDataInfo_SetDecrypted(&inout_info->uObj);
	return slim_true;
}

static slim_bool
TWebDataManager_DecodeAllInfo(TWebDataManager *self)
{
	TWebDataInfo *info;
	slim_pix pix;

	if(!self->fMasterKey)
		return slim_false;
	pix = self->fLRUFirstPix;
	while(pix){
		info = TTree_LockItem(&self->fTree, pix);
		if(!TWebDataManager_DecodeInfo(self, info)){
			TTree_UnlockItem(&self->fTree, pix);
			return slim_false;
		}
		TWebDataInfo_SetDecrypted(&info->uObj); 
		TTree_UnlockItem(&self->fTree, pix); 
		pix = TWebDataManager_NextInfo(self, pix, SLIM_WEBDATA_TYPE_LRU);
	}
	return slim_true;
}

TString
TWebDataManager_Encode(TWebDataManager *self, TString in_str)
{
	TString tstr = slim_nil;
	slim_byte *buf = slim_nil;
	slim_int len;

#ifdef ASE_SLIM_CONFIG_USE_WEBDATA_MANAGER_PATCH	
	slim_int len2 = 0;
#endif

	if(!self->fMasterKey){
		tstr = String_NewTS(in_str);
		return tstr;
	}
	if(!self->fEncodeStringProc && self->fMasterKey)
		return slim_nil;
	len = (*self->fEncodeStringProc)((slim_byte *)TString_Lock(in_str), TString_Length(in_str), (slim_byte *)TString_Lock(self->fMasterKey), TString_Length(self->fMasterKey), slim_nil);
	TString_Unlock(in_str); TString_Unlock(self->fMasterKey);

#ifdef ASE_SLIM_CONFIG_USE_WEBDATA_MANAGER_PATCH
	len2 = TString_Length(in_str);
	buf = slim_memory_alloc(len + len2);
#else
	buf = slim_memory_alloc(len);
#endif	 

	if(!buf)
		return slim_nil;
	len = (*self->fEncodeStringProc)((slim_byte *)TString_Lock(in_str), TString_Length(in_str), (slim_byte *)TString_Lock(self->fMasterKey), TString_Length(self->fMasterKey), buf);
	TString_Unlock(in_str); TString_Unlock(self->fMasterKey);
	tstr = String_NewSS(buf, len);
	slim_memory_free(buf);
	return tstr;
}

SLIM_API slim_pix
TWebDataManager_FindInfo(TWebDataManager *self, TWebDataInput *in_input, slim_char *in_str, slim_int in_len, slim_int *out_param)
{
	TWebDataInfo *info;
	TWebDataList *list;
	slim_short param;
	slim_int i, hash, hash_id, search_items, has_string;
	slim_pix list_pix, pix;
	slim_bool ok;
	slim_opaque hash_key;

	list_pix = pix = slim_pix_nil;
	hash_id = SLIM_WEBDATA_TYPE_LRU;
	ok = slim_false;
	search_items = has_string = 0;
	param = 0;

	/* set param */
	param = TWebDataInput_Param(in_input, &search_items, &hash_id, &hash_key);
	if(in_str) {
		has_string = 1;
		search_items++;
		param |= SLIM_WEBDATA_FLAG_STRING;
	}
	if(out_param)
		*out_param = param;

	/* set start list pix */
	if(hash_id >= 0) {
		pix = (slim_pix)THash_Find1(&self->fHashHolder[hash_id].fHash, hash_key, &hash);
		if(pix) {
			pix = TTree_FirstChild(&self->fTree, pix);
		}else{
			return slim_pix_nil;
		}
	}else{
		pix = self->fLRUFirstPix;
	}

	if(search_items <= 0)
		return pix;
	while(pix != slim_pix_nil) {
		for(i=0; i < (in_input->fItems + has_string); i++) {
			ok = slim_true;
			if(i >= in_input->fItems){ /* then 'i' means SLIM_WEBDATA_FLAG_STRING */
				info = TTree_LockItem(&self->fTree, pix);
				if(!TWebDataManager_DecodeInfo(self, info)){
					TTree_UnlockItem(&self->fTree, pix);
					ok = slim_false;
					break;
				}
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
					if(!info->uForm.fValue || !slim_ss_prefix_ss(TString_Locate(info->uForm.fValue), TString_Length(info->uForm.fValue), in_str, in_len)) {
						if(info->uForm.fValue){
							TString_Unlocate(info->uForm.fValue);
						}
						TTree_UnlockItem(&self->fTree, pix);
						ok = slim_false;
						break;
					}
					TString_Unlocate(info->uForm.fValue);
					ok = slim_true;
				}else if(info->uObj.fType == SLIM_WEBDATA_TYPE_HTTP) {
					if(!info->uHTTP.fUser || !slim_ss_prefix_ss(TString_Locate(info->uHTTP.fUser), TString_Length(info->uHTTP.fUser), in_str, in_len)) {
						if(info->uHTTP.fUser){
							TString_Unlocate(info->uHTTP.fUser);
						}
						TTree_UnlockItem(&self->fTree, pix);
						ok = slim_false;
						break;
					}
					TString_Unlocate(info->uHTTP.fUser);
					ok = slim_true;
				}
				TTree_UnlockItem(&self->fTree, pix);
			}else if(in_input->fHolder[i].fType == SLIM_WEBDATA_TYPE_URL){
				list_pix = TTree_Parent(&self->fTree, pix);
				list = TTree_LocateItem(&self->fTree, list_pix);
				if(list[SLIM_WEBDATA_HASH_URL].fKey){
					if(!TURLString_EqualProc((TURLString)list[SLIM_WEBDATA_HASH_URL].fKey, (TURLString)in_input->fHolder[i].fValue, in_input->fSearchFlag)) {
						TTree_UnlocateItem(&self->fTree, list_pix);
						ok = slim_false;
						break;
					}
					ok = slim_true;
				}/* else there is no URL in *list */
				TTree_UnlocateItem(&self->fTree, list_pix);
			}else if(in_input->fHolder[i].fType == SLIM_WEBDATA_TYPE_REALM || in_input->fHolder[i].fType == SLIM_WEBDATA_TYPE_NAME){
				list_pix = TTree_Parent(&self->fTree, pix);
				list = TTree_LocateItem(&self->fTree, list_pix);
				if(!list[SLIM_WEBDATA_HASH_REALM].fKey || !TFixedString_EqualFS((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey, (TFixedString)in_input->fHolder[i].fValue)) {
					TTree_UnlocateItem(&self->fTree, list_pix);
					ok = slim_false;
					break;
				}
				TTree_UnlocateItem(&self->fTree, list_pix);
				ok = slim_true;
			}else if(in_input->fHolder[i].fType == SLIM_WEBDATA_TYPE_FORMNAME){
				info = TTree_LocateItem(&self->fTree, pix);
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
					if(!info->uForm.fFormName || !TFixedString_EqualFS(info->uForm.fFormName, (TFixedString)in_input->fHolder[i].fValue)) {
						TTree_UnlocateItem(&self->fTree, pix);
						ok = slim_false;
						break;
					}
					ok = slim_true;
				}else{
					TTree_UnlocateItem(&self->fTree, pix);
					ok = slim_false;
					break;
				}
				TTree_UnlocateItem(&self->fTree, pix);
			}else if(in_input->fHolder[i].fType == SLIM_WEBDATA_TYPE_FORMID){
				info = TTree_LocateItem(&self->fTree, pix);
				if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
					if(!info->uForm.fFormID || !TFixedString_EqualFS(info->uForm.fFormID, (TFixedString)in_input->fHolder[i].fValue)) {
						TTree_UnlocateItem(&self->fTree, pix);
						ok = slim_false;
						break;
					}
					ok = slim_true;
				}else{
					TTree_UnlocateItem(&self->fTree, pix);
					ok = slim_false;
					break;
				}
				TTree_UnlocateItem(&self->fTree, pix);
			}
		}
		if(ok)
			return pix;
		pix = TWebDataManager_NextInfo(self, pix, hash_id);
	}

	return slim_pix_nil;
}

SLIM_API void
TWebDataManager_ChainFirst(TWebDataManager *self, TWebDataIterator *in_itr)
{
	TWebDataInfo *info, *tmp_info;
	TWebDataList *list, *tmp_list;
	slim_pix next_pix, prev_pix;
	slim_int i;

	/* remove from List list */
	list = TTree_LocateItem(&self->fTree, in_itr->fListPix);
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		next_pix = list[i].fNextPix;
		prev_pix = list[i].fPrevPix;
		list[i].fNextPix = slim_pix_nil;
		list[i].fPrevPix = slim_pix_nil;
		if(next_pix) {
			tmp_list = TTree_LocateItem(&self->fTree, next_pix);
			tmp_list[i].fPrevPix = prev_pix;
			TTree_UnlocateItem(&self->fTree, next_pix);
		}
		if(prev_pix) {
			tmp_list = TTree_LocateItem(&self->fTree, prev_pix);
			tmp_list[i].fNextPix = next_pix;
			TTree_UnlocateItem(&self->fTree, prev_pix);
		}
	}
	TTree_UnlocateItem(&self->fTree, in_itr->fListPix);
	TTree_Unchain(&self->fTree, in_itr->fListPix);
	/* chain list as first */
	TWebDataManager_ChainFirstList(self, in_itr->fListPix);

	/* remove from info list */
	info = TTree_LocateItem(&self->fTree, in_itr->fInfoPix);
	next_pix = info->uObj.fLRUNextPix;
	prev_pix = info->uObj.fLRUPrevPix;
	if(next_pix) {
		tmp_info = TTree_LocateItem(&self->fTree, next_pix);
		tmp_info->uObj.fLRUPrevPix = prev_pix;
		TTree_UnlocateItem(&self->fTree, next_pix);
	}else{
		self->fLRULastPix = prev_pix;
	}
	if(prev_pix) {
		tmp_info = TTree_LocateItem(&self->fTree, prev_pix);
		tmp_info->uObj.fLRUNextPix = next_pix;
		TTree_UnlocateItem(&self->fTree, prev_pix);
	}else{
		self->fLRUFirstPix = next_pix;
	}
	if(info->uObj.fType == SLIM_WEBDATA_TYPE_FORM) {
		next_pix = info->uForm.fNextFormPix;
		prev_pix = info->uForm.fPrevFormPix;
		if(next_pix) {
			tmp_info = TTree_LocateItem(&self->fTree, next_pix);
			tmp_info->uForm.fPrevFormPix = prev_pix;
			TTree_UnlocateItem(&self->fTree, next_pix);
		}
		if(prev_pix) {
			tmp_info = TTree_LocateItem(&self->fTree, prev_pix);
			tmp_info->uForm.fNextFormPix = next_pix;
			TTree_UnlocateItem(&self->fTree, prev_pix);
		}
	}
	TTree_UnlocateItem(&self->fTree, in_itr->fInfoPix);
	TTree_Unchain(&self->fTree, in_itr->fInfoPix);
	/* chain info */
	TWebDataManager_ChainFirstInfo(self, in_itr->fInfoPix);
}

SLIM_API slim_bool
TWebDataManager_ChainFormItem(TWebDataManager *self, slim_pix in_prev_info, slim_pix in_next_info)
{
	TWebDataInfo_Form *info, *tmp_info;
	slim_bool same = slim_false;

	if( !(in_prev_info && in_next_info))
		return slim_false;

	info = TTree_LocateItem(&self->fTree, in_prev_info);
	if(info->fNextFormPix != in_next_info){
		if(info->fNextFormPix != slim_pix_nil){
			tmp_info = TTree_LocateItem(&self->fTree, info->fNextFormPix);
			tmp_info->fPrevFormPix = info->fPrevFormPix;
			tmp_info->fReferenceCount--;
			TTree_UnlocateItem(&self->fTree, info->fNextFormPix);
		}else{
			info->fReferenceCount++;
		}
		info->fNextFormPix = in_next_info;
	}else{
		same = slim_true;
	}
	TTree_UnlocateItem(&self->fTree, in_prev_info);

	tmp_info = TTree_LocateItem(&self->fTree, in_next_info);
	if(tmp_info->fPrevFormPix != in_prev_info){
		if(!same)
			tmp_info->fReferenceCount++;
		tmp_info->fPrevFormPix = in_prev_info;
	}
	TTree_UnlocateItem(&self->fTree, in_next_info);
	return slim_true;
}

SLIM_API slim_pix
TWebDataManager_NextFormItem(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Form *info;
	slim_pix next_pix;

	if(in_info_pix == slim_pix_nil)
		return slim_pix_nil;
	info = TTree_LocateItem(&self->fTree, in_info_pix);
	next_pix = info->fNextFormPix;
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return next_pix;
}

SLIM_API slim_pix
TWebDataManager_PrevFormItem(TWebDataManager *self, slim_pix in_info_pix)
{
	TWebDataInfo_Form *info;
	slim_pix prev_pix;

	if(in_info_pix == slim_pix_nil)
		return slim_pix_nil;
	info = TTree_LocateItem(&self->fTree, in_info_pix);
	prev_pix = info->fPrevFormPix;
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return prev_pix;
}

SLIM_API void
TWebDataManager_RemoveFormItem(TWebDataManager *self, slim_pix in_info_pix)
{
	slim_pix pix, next_pix;

	pix = in_info_pix;
	while(pix){
		next_pix = TWebDataManager_NextFormItem(self, pix);
		TWebDataManager_CancelFlag(self, pix, SLIM_WEBDATA_FLAG_HAS_FORM);
		TWebDataManager_RemoveInfo(self, pix);
		pix = next_pix;
		
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
		if (self->fApp)
		{
			self->fDataChangedProc(self);
		}
#endif
	}
}

SLIM_API TWebDataIterator *
TWebDataManager_Iterator(TWebDataManager *self, slim_pix in_info_pix, slim_int in_param, slim_char *in_str, slim_int in_len)
{
	TWebDataIterator *itr;

	if(in_info_pix == slim_pix_nil)
		return slim_nil;
	itr = (TWebDataIterator *)slim_memory_alloc(sizeof(TWebDataIterator));
	if(itr == slim_nil)
		return slim_nil;
	itr->fManager = self;
	TWebDataIterator_Copy(itr, in_info_pix);
	itr->fParam = in_param;
	itr->fSearchStr = in_str;
	itr->fSearchStrLen = in_len;

#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	if(self->fDebugProc)
		(*self->fDebugProc)("Iterator: (%x) info_pix (%x)", itr, in_info_pix);
#endif
	return itr;
}

SLIM_API slim_bool
TWebDataManager_Prepend(TWebDataManager *self, TWebDataInput *in_input)
{
	TWebDataInfo info;
	TWebDataList *list;
	slim_opaque keys[SLIM_WEBDATA_HASH_enums];
	slim_int i;
	slim_pix pix, list_pix, info_pix;

	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++)
		keys[i] = (slim_opaque)slim_nil;

	if(!TWebDataInput_CopyData(in_input, &info, keys))
		return slim_false;

	pix = (slim_pix)THash_Find1(&self->fHashHolder[SLIM_WEBDATA_HASH_URL].fHash, keys[SLIM_WEBDATA_HASH_URL], slim_nil);
	while(pix) {
		list = TTree_LocateItem(&self->fTree, pix);
		if( (!keys[SLIM_WEBDATA_HASH_URL] || TURLString_EqualUS((TURLString)list[SLIM_WEBDATA_HASH_URL].fKey, (TURLString)keys[SLIM_WEBDATA_HASH_URL]) )&&
			(!keys[SLIM_WEBDATA_HASH_REALM] || TFixedString_EqualFS((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey, (TFixedString)keys[SLIM_WEBDATA_HASH_REALM]) ) ) {
			TTree_UnlocateItem(&self->fTree, pix);
			break;
		}
		TTree_UnlocateItem(&self->fTree, pix);
		pix = TWebDataManager_NextList(self, pix, SLIM_WEBDATA_HASH_URL);
	}
	if(pix == slim_pix_nil){
		list_pix = TWebDataManager_PrependList(self, keys);
		if(list_pix == slim_pix_nil)
			return slim_false;
	}else {
		list_pix = pix;
	}
	/* set info next & prev pix */
	info_pix = TWebDataManager_AppendInfo(self, &info, list_pix, slim_true);
	if(info_pix == slim_pix_nil)
		return slim_false; /* info was tidied in AppendInfo */

#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	if(self->fDebugProc)
		(*self->fDebugProc)("Prepend:");
	if(self->fDumpProc)
		(*self->fDumpProc)(self);
#endif
	return slim_true;
}

SLIM_API slim_bool
TWebDataManager_Append(TWebDataManager *self, TWebDataInput *in_input)
{
	TWebDataInfo info;
	TWebDataList *list;
	slim_opaque keys[SLIM_WEBDATA_HASH_enums];
	slim_int i;
	slim_pix pix, list_pix, info_pix;
	slim_bool ok = slim_false;

	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++)
		keys[i] = (slim_opaque)slim_nil;

	if(!TWebDataInput_CopyData(in_input, &info, keys))
		return slim_false;

	pix = (slim_pix)THash_Find1(&self->fHashHolder[SLIM_WEBDATA_HASH_URL].fHash, keys[SLIM_WEBDATA_HASH_URL], slim_nil);
	list_pix = slim_pix_nil;
	while(pix) {
		list = TTree_LocateItem(&self->fTree, pix);
		if( (!keys[SLIM_WEBDATA_HASH_URL] || TURLString_EqualUS((TURLString)list[SLIM_WEBDATA_HASH_URL].fKey, (TURLString)keys[SLIM_WEBDATA_HASH_URL]) )&&
			(!keys[SLIM_WEBDATA_HASH_REALM] || TFixedString_EqualFS((TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey, (TFixedString)keys[SLIM_WEBDATA_HASH_REALM]) ) ) {
			ok = slim_true;
		}else{
			ok = slim_false;
		}
		TTree_UnlocateItem(&self->fTree, pix);
		if(ok) {
			list_pix = pix;
		}
		pix = TWebDataManager_NextList(self, pix, SLIM_WEBDATA_HASH_URL);
	}
	if(list_pix == slim_pix_nil){
		list_pix = TWebDataManager_AppendList(self, keys);
		if(list_pix == slim_pix_nil)
			return slim_false;
	}
	/* set info next & prev pix */
	info_pix = TWebDataManager_AppendInfo(self, &info, list_pix, slim_false);
	if(info_pix == slim_pix_nil)
		return slim_false; /* info was tidied in AppendInfo */

#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	if(self->fDebugProc)
		(*self->fDebugProc)("Append:");
	if(self->fDumpProc)
		(*self->fDumpProc)(self);
#endif
	return slim_true;
}

SLIM_API slim_bool
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	TWebDataManager_SetMasterPassword(TWebDataManager *self, slim_byte *in_key, slim_int in_len, slim_bool onlycheck)
#else
	TWebDataManager_SetMasterPassword(TWebDataManager *self, slim_byte *in_key, slim_int in_len)
#endif
{
	slim_int hash_len;
	slim_byte *buf, *master;

	if(!in_key || in_len < 0 || self->fKeyEncodeProc == slim_nil)
		return slim_false;
	if(self->fMasterKey){
		return slim_false;
	}
	hash_len = (*self->fKeyEncodeProc)(in_key, in_len, slim_nil);
	if(hash_len <= 0)
		return slim_false;
	buf = slim_memory_alloc(hash_len);
	if(!buf)
		return slim_false;
	hash_len = (*self->fKeyEncodeProc)(in_key, in_len, buf);
	if(self->fMasterHash){
		master = slim_handle_lock(self->fMasterHash);
		if(slim_memcmp(master, buf, hash_len)!= 0){
			slim_handle_unlock(self->fMasterHash);
			slim_memory_free(buf);
			return slim_false;
		}
		slim_handle_unlock(self->fMasterHash);
	}else{
		self->fMasterHash = slim_handle_alloc(hash_len);
		if(!self->fMasterHash){
			slim_memory_free(buf);
			return slim_false;
		}
		master = slim_handle_lock(self->fMasterHash);
		slim_memcpy(master, buf, hash_len);
		slim_handle_unlock(self->fMasterHash);
	}
	slim_memory_free(buf);
	self->fMasterKey = String_NewSS(in_key, in_len);
	if(!self->fMasterKey)
		return slim_false;
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	if(self->fDebugProc)
		(*self->fDebugProc)("SetMasterPassword: %s", in_key);
#endif

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
		if (self->fMasterKey)
		{
			if (!onlycheck)
				self->fDataChangedProc(self);
		}
#endif

	return slim_true;
}

SLIM_API slim_bool
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	TWebDataManager_ChangeMasterPassword(TWebDataManager *self, slim_byte *in_old_key, slim_int in_old_len, slim_byte *in_new_key, slim_int in_new_len, slim_bool onlycheck)
#else
	TWebDataManager_ChangeMasterPassword(TWebDataManager *self, slim_byte *in_old_key, slim_int in_old_len, slim_byte *in_new_key, slim_int in_new_len)
#endif
{
	slim_int hash_len;
	slim_byte *buf, *master;

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
		if(!in_old_key || in_old_len < 0 || !in_new_key || in_new_len < 0 || !self->fKeyEncodeProc || !self->fMasterHash)
#else
		if(!in_old_key || in_old_len < 0 || !in_new_key || in_new_len || !self->fKeyEncodeProc || !self->fMasterHash)
#endif
		return slim_false;
	hash_len = -1;
	/* check old password */
	hash_len = (*self->fKeyEncodeProc)(in_old_key, in_old_len, slim_nil);
	/* hash_len must be 0 or bigger */
	SLIM_ASSERT(hash_len >= 0);
	buf = slim_memory_alloc(hash_len);
	if(!buf)
		return slim_false;
	hash_len = (*self->fKeyEncodeProc)(in_old_key, in_old_len, buf);
	master = slim_handle_locate(self->fMasterHash);
	if(slim_memcmp(master, buf, hash_len)!= 0){
		slim_handle_unlocate(self->fMasterHash);
		slim_memory_free(buf);
		return slim_false;
	}
	slim_handle_unlocate(self->fMasterHash);
	slim_memory_free(buf);
	/* decode all */
	if(!self->fMasterKey){
		self->fMasterKey = String_NewSS(in_old_key, in_old_len);
		if(!self->fMasterKey)
			return slim_false;
	}
	if(!TWebDataManager_DecodeAllInfo(self))
		return slim_false;
	/* free old password and hash */
	TString_Delete(self->fMasterKey);
	self->fMasterKey = slim_nil;
	slim_handle_free(self->fMasterHash);
	self->fMasterHash = slim_nil;

	/* regist new password and hash */
	hash_len = (*self->fKeyEncodeProc)(in_new_key, in_new_len, slim_nil);
	buf = slim_memory_alloc(hash_len);
	if(!buf)
		return slim_false;
	hash_len = (*self->fKeyEncodeProc)(in_new_key, in_new_len, buf);
	self->fMasterHash = slim_handle_alloc(hash_len);
	master = slim_handle_locate(self->fMasterHash);
	slim_memcpy(master, buf, hash_len);
	slim_handle_unlocate(self->fMasterHash);
	slim_memory_free(buf);

	self->fMasterKey = String_NewSS(in_new_key, in_new_len);
	if(!self->fMasterKey)
		return slim_false;
	
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	if (self->fMasterKey)
	{
		if (!onlycheck)
		self->fDataChangedProc(self);
	}
#endif

	return slim_true;
}

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
SLIM_API slim_byte* 
TWebDataManager_GetMasterKey(TWebDataManager *self)
{
	slim_byte* ret = slim_nil;
	if (self)
	{
		if (self->fMasterKey)
		{
			ret = TString_Locate(self->fMasterKey);
			TString_Unlocate(self->fMasterKey);
		}
	}
	return ret;
}
#endif

SLIM_API void
WebDataManager_SetCryptProc(TWebDataManager *self, TWebDataKeyEncodeProc in_key_encode_proc,
							  TWebDataEncodeStringProc in_encode_proc, TWebDataDecodeStringProc in_decode_proc)
{
	self->fKeyEncodeProc = in_key_encode_proc;
	self->fEncodeStringProc = in_encode_proc;
	self->fDecodeStringProc = in_decode_proc;
}

#ifdef SLIM_CONFIG_WEBDATA_DEBUG
SLIM_API void
WebDataManager_SetDebugProc(TWebDataManager *self, void (*in_print_proc)(char *in_format, ...), void (*in_dump_proc)(TWebDataManager *in_webdata))
{
	self->fDebugProc = in_print_proc;
	self->fDumpProc = in_dump_proc;
}
#endif

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
SLIM_API void
WebDataManager_SetDataChangedProc(TWebDataManager *self, slim_opaque app, Webdata_DataChangedProc in_datachanged)
{
	self->fDataChangedProc = in_datachanged;
	self->fApp = app;
	self->fDataInconsistent = slim_false;
}
#endif

SLIM_API slim_bool
TWebDataManager_Initialize(TWebDataManager *self)
{
	slim_int i;
	slim_pix root_pix;
	if(!TTree_Initialize(&self->fTree))
		return slim_false;
	root_pix = TTree_NewItem(&self->fTree, 1);
	if(!root_pix) {
		TTree_Finalize(&self->fTree);
		return slim_false;
	}
	TTree_SetRoot(&self->fTree, root_pix);
	THash_Initialize(&self->fHashHolder[SLIM_WEBDATA_HASH_URL].fHash,
				SLIM_WEBDATA_HASH_SIZE,
				SLIM_OFFSETOF(TWebDataList, fNext),
				(slim_opaque)&self->fTree,
				(slim_opaque)slim_nil,
				TWebDataHashHolder_URLGetKeyProc,
				TWebDataHashHolder_URLItemHashProc,
				TWebDataHashHolder_URLExtHashProc,
				TWebDataHashHolder_URLEqualProc,
				TWebDataHashHolder_LockItemProc,
				TWebDataHashHolder_UnlockItemProc,
				self->fHashHolder[SLIM_WEBDATA_HASH_URL].fHashTable);

	THash_Initialize(&self->fHashHolder[SLIM_WEBDATA_HASH_REALM].fHash,
				SLIM_WEBDATA_HASH_SIZE,
				SLIM_OFFSETOF(TWebDataList, fNext),
				(slim_opaque)&self->fTree,
				(slim_opaque)slim_nil,
				TWebDataHashHolder_RealmGetKeyProc,
				TWebDataHashHolder_RealmItemHashProc,
				TWebDataHashHolder_RealmExtHashProc,
				TWebDataHashHolder_RealmEqualProc,
				TWebDataHashHolder_LockItemProc,
				TWebDataHashHolder_UnlockItemProc,
				self->fHashHolder[SLIM_WEBDATA_HASH_REALM].fHashTable);

	self->fMaxDataNum = SLIM_WEBDATA_MAXDATA_NUM;
	self->fDataNum = 0;
	self->fLRUFirstPix = self->fLRULastPix = slim_pix_nil;
	self->fMasterHash = slim_nil;
	self->fMasterKey = slim_nil;
	self->fSerializationCtx = (slim_opaque)slim_nil;
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		slim_int j;
		for(j=0; j<SLIM_WEBDATA_HASH_SIZE; j++)
			self->fHashHolder[i].fHashTable[j] = (slim_opaque)slim_nil;
	}
	self->fKeyEncodeProc = slim_nil;
	self->fEncodeStringProc = slim_nil;
	self->fDecodeStringProc = slim_nil;
	
#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	self->fDataChangedProc = slim_nil;
	self->fApp = slim_nil;
#endif

#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	self->fDebugProc = slim_nil;
	self->fDumpProc = slim_nil;
#endif
	return slim_true;
}

SLIM_API void
TWebDataManager_RemoveAllData(TWebDataManager *self)
{
	TWebDataIterator *itr;
	slim_pix info_pix;
	slim_bool is_preserve = slim_true;

	SLIM_PIX_UNINITIALIZE(info_pix);

	itr = TWebDataManager_Iterator(self, self->fLRUFirstPix, SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);
	if(itr == slim_nil)
		return;
	do{
		if(!is_preserve){
			TWebDataManager_RemoveInfo(self, info_pix);
		}
		info_pix = TWebDataIterator_InfoPix(itr);
		is_preserve = TWebDataIterator_IsPreserve(itr);
	}while(TWebDataIterator_Next(itr));

	if(!is_preserve){
		TWebDataManager_RemoveInfo(self, info_pix);
	}

	TWebDataIterator_Finalize(itr);

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	if (self->fApp)
		self->fDataChangedProc(self);
#endif

}

static void
TWebDataManager_RemoveAll(TWebDataManager *self)
{
	slim_int i, j;
	slim_pix list_pix, info_pix, next_pix;

	list_pix = TTree_FirstChild(&self->fTree, TTree_Root(&self->fTree));
	while(list_pix) {
		info_pix = TTree_FirstChild(&self->fTree, list_pix);
		while(info_pix) {
			next_pix = TTree_Next(&self->fTree, info_pix);
			TWebDataManager_TidyInfoX(self, info_pix);
			TTree_Remove(&self->fTree, info_pix);
			self->fDataNum--;
			info_pix = next_pix;
		}
		next_pix = TTree_Next(&self->fTree, list_pix);
		TWebDataManager_TidyList(self, list_pix);
		TTree_Remove(&self->fTree, list_pix);
		list_pix = next_pix;
	}
	SLIM_ASSERT(self->fDataNum == 0);
	self->fLRUFirstPix = self->fLRULastPix = slim_pix_nil;
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		for(j=0; j<SLIM_WEBDATA_HASH_SIZE; j++){
			self->fHashHolder[i].fHashTable[j] = (slim_opaque)slim_pix_nil;
		}
	}
}

SLIM_API void
TWebDataManager_Finalize(TWebDataManager *self)
{
	slim_int i;

	TWebDataManager_RemoveAll(self);

	TTree_Finalize(&self->fTree);
	for(i=0; i<SLIM_WEBDATA_HASH_enums; i++) {
		THash_Finalize(&self->fHashHolder[i].fHash);
	}
	self->fMaxDataNum = SLIM_WEBDATA_MAXDATA_NUM;
	self->fDataNum = 0;
	self->fSerializationCtx = (slim_opaque)slim_nil;
	if(self->fMasterHash)
		slim_handle_free(self->fMasterHash);
	self->fMasterHash = slim_nil;
	if(self->fMasterKey)
		TString_Delete(self->fMasterKey);
	self->fMasterKey = slim_nil;
	self->fKeyEncodeProc = slim_nil;
	self->fEncodeStringProc = slim_nil;
	self->fDecodeStringProc = slim_nil;
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
	self->fDebugProc = slim_nil;
	self->fDumpProc = slim_nil;
#endif
}

SLIM_API TWebDataIterator *
TWebDataManager_AuthIterator(TWebDataManager *self, TURLString in_url, TString in_realm, slim_int in_port, slim_char *in_user, slim_int in_user_len)
{
	TWebDataIterator *itr;
	TWebDataInput input;
	TFixedString realm;
	slim_pix pix;
	slim_int input_items, param;

	itr = slim_nil;
	realm = slim_nil;
	pix = slim_pix_nil;
	input_items = 0;
	if(!in_url)
		return slim_nil;
	input_items++;
	if(in_realm){
		realm = FixedString_NewTS(in_realm);
		if (!realm)
			goto exit;
		input_items++;
	}
	if(in_port)
		input_items++;
	if(in_user)
		input_items++;

	if(!TWebDataInput_Initialize(&input, input_items))
		goto exit;
	TWebDataInput_SetSearchHTTP(&input);
	if(!TWebDataInput_Append(&input, (slim_opaque)in_url, SLIM_WEBDATA_TYPE_URL))
		goto input_error_exit;
	if(realm) {
		if(!TWebDataInput_Append(&input, (slim_opaque)realm, SLIM_WEBDATA_TYPE_REALM))
			goto input_error_exit;
	}
	if(in_port != 0) {
		if(!TWebDataInput_Append(&input, (slim_opaque)in_port, SLIM_WEBDATA_TYPE_PORT))
			goto input_error_exit;
	}

	pix = TWebDataManager_FindInfo(self, &input, in_user, in_user_len, &param);
	if(pix == slim_pix_nil)
		goto input_error_exit;
	itr = TWebDataManager_Iterator(self, pix, param, in_user, in_user_len);

input_error_exit:
	TWebDataInput_Finalize(&input);
exit:
	if(realm)
		TFixedString_Delete(realm);
	return itr;
}

SLIM_API slim_bool
TWebDataManager_SetNextNonce(TWebDataManager *self, slim_pix in_info_pix, TString in_next_nonce)
{
	TWebDataInfo_HTTP *info;
	TString next_nonce;
	slim_bool ok = slim_false;

	SLIM_ASSERT(in_next_nonce);
	next_nonce = String_NewTS(in_next_nonce);
	if (!next_nonce)
		return slim_false;
	info = TTree_LocateItem(&self->fTree, in_info_pix);
	if (info->fType != SLIM_WEBDATA_TYPE_HTTP) {
		TString_Delete(next_nonce);
		goto exit;
	}
	info->fNextNonce = next_nonce;
	ok = slim_true;

exit:
	TTree_UnlocateItem(&self->fTree, in_info_pix);
	return ok;
}

SLIM_API slim_bool
TWebDataManager_PrependAuthData(TWebDataManager *self, slim_int in_target, slim_int in_type, 
						   TURLString in_url, slim_int in_port, 
						   TString in_user, TString in_pass, TString in_realm, TString in_challenge, slim_pix *out_pix)
{
	TWebDataInput input;
	TURLString url;
	TString tstr[3];
	TFixedString realm;
	slim_bool ok = slim_false;
	slim_int i;

	url = slim_nil;
	realm = slim_nil;
	for(i=0; i<3; i++)
		tstr[i] = slim_nil;
	if(out_pix)
		*out_pix = slim_pix_nil;

	if(!in_url || !in_realm)
		goto exit;
	url = URLString_NewUS(in_url);

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if(!url)
		goto exit;
#endif
	realm = FixedString_NewTS(in_realm);
	if(!realm)
		goto exit;
	if(in_user) {
		tstr[0] = String_NewTS(in_user);
		if(!tstr[0])
			goto exit;
	}
	if(in_pass) {
		tstr[1] = String_NewTS(in_pass);
		if(!tstr[1])
			goto exit;
	}
	if(in_challenge) {
		tstr[2] = String_NewTS(in_challenge);
		if(!tstr[2])
			goto exit;
	}

	if(!TWebDataInput_Initialize(&input, 6))
		goto exit;
	ok = TWebDataInput_Append(&input, (slim_opaque)url, SLIM_WEBDATA_TYPE_URL);
	if(!ok)
		goto exit2;
	ok = TWebDataInput_Append(&input, (slim_opaque)realm, SLIM_WEBDATA_TYPE_REALM);
	if(!ok)
		goto exit2;
	ok = TWebDataInput_Append(&input, (slim_opaque)in_port, SLIM_WEBDATA_TYPE_PORT);
	if(!ok)
		goto exit2;
	if(tstr[0]) {
		ok = TWebDataInput_Append(&input, (slim_opaque)tstr[0], SLIM_WEBDATA_TYPE_USER);
		if(!ok)
			goto exit2;
	}
	if(tstr[1]) {
		ok = TWebDataInput_Append(&input, (slim_opaque)tstr[1], SLIM_WEBDATA_TYPE_PASS);
		if(!ok)
			goto exit2;
	}
	if(tstr[2]) {
		ok = TWebDataInput_Append(&input, (slim_opaque)tstr[2], SLIM_WEBDATA_TYPE_CHALLENGE);
		if(!ok)
			goto exit2;
	}
	ok = TWebDataManager_Prepend(self, &input);
	if(out_pix)
		*out_pix = self->fLRUFirstPix;

exit2:
	TWebDataInput_Finalize(&input);
exit:
	if(url)
		TURLString_Delete(url);
	if(realm)
		TFixedString_Delete(realm);
	for(i=0; i<3; i++) {
		if(tstr[i])
			TString_Delete(tstr[i]);
	}

	return ok;
}

slim_bool
TWebDataManager_PrependFormData(TWebDataManager *self, TURLString in_url, TString in_form_name,
							   TString in_form_id, TString in_input_name, TString in_input_value)
{
	TWebDataInput input;
	TURLString url;
	TFixedString fstr[3];
	TString tstr;
	slim_bool ok = slim_false;
	slim_int i;

	url = slim_nil;
	tstr = slim_nil;
	for(i=0; i<3; i++)
		fstr[i] = slim_nil;

	if(!in_url)
		goto exit;
	url = URLString_NewUS(in_url);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if(!url)
		goto exit;
#endif
	if(!in_input_name)
		goto exit;
	fstr[0] = FixedString_NewTS(in_input_name);
	if(!fstr[0])
		goto exit;
	if(in_form_name) {
		fstr[1] = FixedString_NewTS(in_form_name);
		if(!fstr[1])
			goto exit;
	}
	if(in_form_id) {
		fstr[2] = FixedString_NewTS(in_form_id);
		if(!fstr[2])
			goto exit;
	}
	if(in_input_value) {
		tstr = String_NewTS(in_input_value);
		if(!tstr)
			goto exit;
	}

	if(!TWebDataInput_Initialize(&input, 5))
		goto exit;
	if(url) {
		ok = TWebDataInput_Append(&input, (slim_opaque)url, SLIM_WEBDATA_TYPE_URL);
		if(!ok)
			goto exit2;
	}
	if(fstr[0]) {
		ok = TWebDataInput_Append(&input, (slim_opaque)fstr[0], SLIM_WEBDATA_TYPE_NAME);
		if(!ok)
			goto exit2;
	}
	if(fstr[1]) {
		ok = TWebDataInput_Append(&input, (slim_opaque)fstr[1], SLIM_WEBDATA_TYPE_FORMNAME);
		if(!ok)
			goto exit2;
	}
	if(fstr[2]) {
		ok = TWebDataInput_Append(&input, (slim_opaque)fstr[2], SLIM_WEBDATA_TYPE_FORMID);
		if(!ok)
			goto exit2;
	}
	if(tstr) {
		ok = TWebDataInput_Append(&input, (slim_opaque)tstr, SLIM_WEBDATA_TYPE_VALUE);
		if(!ok)
			goto exit2;
	}
	ok = TWebDataManager_Prepend(self, &input);

exit2:
	TWebDataInput_Finalize(&input);
exit:
	if(url)
		TURLString_Delete(url);
	for(i=0; i<3; i++) {
		if(fstr[i])
			TFixedString_Delete(fstr[i]);
	}
	if(tstr)
		TString_Delete(tstr);

	return ok;
}

/* test */
#ifdef SLIM_CONFIG_WEBDATA_DEBUG
void
test_webdata_manager(void)
{
	TWebDataManager mng;
/*	TWebDataInput input;
	TWebDataInfo *info;
	TWebDataList *list; */
	TWebDataIterator *itr;
	TURLString url[3], tmp_url;
	TFixedString form_name[3], realm[3];
	TString value[3], tmp_realm, user, pass;
/*	slim_pix pix; */
/*	slim_pix info_pix; */
	slim_int i;
/*	slim_int param, buf_len, file; */
	slim_char *str;
/*	slim_byte  *buf; */
	slim_bool ok;

	for(i=0; i<3; i++) {
		url[i] = slim_nil;
		form_name[i] = realm[i] = slim_nil;
		value[i] = slim_nil;
	}
	tmp_url = slim_nil;
	ok = TWebDataManager_Initialize(&mng);
	if(ok) {
		SLIM_DP(("TWebDataManager: Initialized"));
	} else {
		SLIM_DP(("TWebDataManager: Initialize failed"));
		goto final;
	}
/*	tmp_url = URLString_NewCS(SLIM_T("http://www.yahoo.co.jp"));*/
	tmp_url = URLString_NewCS(SLIM_T("http://pluto.access.co.jp/step3/database/tools/auth.php"));
	url[0] = URLString_NewCS(SLIM_T("http://pluto.access.co.jp/step3/database/tools/tmp/"));
	if(!tmp_url)
		goto final;
/*	tmp_realm = FixedString_NewCS(SLIM_T("q"));*/
	tmp_realm = String_NewCS(SLIM_T("realm"));
	if(!tmp_realm)
		goto final;
	user = String_NewCS(SLIM_T("user"));
	if(!user)
		goto final;
	pass = String_NewCS(SLIM_T("pass"));
	if(!pass)
		goto final;
/*	url[0] = URLString_NewCS(SLIM_T("http://www.yahoo.co.jp/"));
	if(!url[0])
		goto final;
	url[1] = URLString_NewUS(url[0]);
	if(!url[1])
		goto final;
	url[2] = URLString_NewUS(url[0]);
	if(!url[2])
		goto final;
	realm[0] = FixedString_NewCS(SLIM_T("q"));
	if(!realm[0])
		goto final_1;
	realm[1] = FixedString_NewCS(SLIM_T("q"));
	if(!realm[1])
		goto final_1;
	realm[2] = FixedString_NewCS(SLIM_T("query"));
	if(!realm[2])
		goto final_1;
	form_name[0] = FixedString_NewCS(SLIM_T("sf1"));
	if(!form_name[0])
		goto final_1;
	form_name[1] = FixedString_NewCS(SLIM_T("sf2"));
	if(!form_name[1])
		goto final_1;
	form_name[2] = FixedString_NewCS(SLIM_T("sf3"));
	if(!form_name[2])
		goto final_1;
	value[0] = String_NewCS(SLIM_T("1st"));
	if(!value[0])
		goto final_1;
	value[1] = String_NewCS(SLIM_T("2nd"));
	if(!value[1])
		goto final_1;
	value[2] = String_NewCS(SLIM_T("3rd"));
	if(!value[2])
		goto final_1;

	for(i=0; i<3; i++) {
		TWebDataInput_Initialize(&input, 4);
		TWebDataInput_Append(&input, (slim_opaque)url[i], SLIM_WEBDATA_TYPE_URL);
		TWebDataInput_Append(&input, (slim_opaque)realm[i], SLIM_WEBDATA_TYPE_NAME);
		TWebDataInput_Append(&input, (slim_opaque)form_name[i], SLIM_WEBDATA_TYPE_FORMNAME);
		TWebDataInput_Append(&input, (slim_opaque)value[i], SLIM_WEBDATA_TYPE_VALUE);
		if(!TWebDataManager_Prepend(&mng, &input))
			goto final;
		TWebDataInput_Finalize(&input);
	}*/
	if(!TWebDataManager_PrependAuthData(&mng, 0, 0, tmp_url, 80, user, pass, tmp_realm, slim_nil, slim_nil))
		goto final;
	/* serialize test */
/*
	buf_len = TWebDataManager_Serialize(&mng, slim_nil, 0);
	buf = (slim_byte *)slim_memory_alloc(buf_len);
	if(!buf)
		goto final;
	TWebDataManager_Serialize(&mng, buf, buf_len);
	SLIM_DP(("Serialize: buf_len=%d", buf_len));
	file = slimFileOpenPeer(SLIM_T("C:\\Documents and Settings\\yasuhiro\\My Documents\\R&D\\VSS\\yasuhiro\\nf_webdata_manager\\webdata.bin"), SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	if(file != -1) {
		SLIM_DP(("File Open"));
		buf_len = slimFileWritePeer(file, buf, buf_len);
		slimFileClosePeer(file);
	}
	*/
	/* deserialize test */
/*	if(buf_len != -1) { 
		SLIM_DP(("File wrote\nDeserialize: %d", buf_len));
		TWebDataManager_Finalize(&mng);
		TWebDataManager_Initialize(&mng);
		TWebDataManager_Deserialize(&mng, buf, buf_len);
	}else{
		SLIM_DP(("File write failed"));
	}
	*/
	/* for search */
/*	TWebDataInput_Initialize(&input, 1);
	TWebDataInput_Append(&input, (slim_opaque)tmp_url, SLIM_WEBDATA_TYPE_URL);
	info_pix = TWebDataManager_FindInfo(&mng, &input, &param, slim_nil, 0);
	TWebDataInput_Finalize(&input);
	if(info_pix)
		SLIM_DP(("Find!"));
	itr = TWebDataManager_Iterator(&mng, info_pix, param, slim_nil, 0);
	if(itr == slim_nil) {
		SLIM_DP(("Make Iterator failed."));
		goto final;
	}
	for(i=0;i<2;i++) {
		if(!TWebDataIterator_Next(itr))
			break;
	}
	TWebDataManager_ChainFirst(&mng, itr);
	TWebDataIterator_Finalize(itr);
*/
	/* check childs */
/*	i=0;
	depth = 1;
	pix = TTree_FirstChild(&mng.fTree, TTree_Root(&mng.fTree));
	while(pix) {
		if(i>10)
			break;
		if(depth == 1) {
			list = TTree_LockItem(&mng.fTree, pix);
			fs = (TFixedString)list[SLIM_WEBDATA_HASH_URL].fKey;
			fs = (TFixedString)list[SLIM_WEBDATA_HASH_REALM].fKey;
			TTree_UnlockItem(&mng.fTree, pix);
			pix = TTree_FirstChild(&mng.fTree, pix);
			depth = 2;
		}else if(depth == 2) {
			info = TTree_LockItem(&mng.fTree, pix);
			TTree_UnlockItem(&mng.fTree, pix);
			pix = TTree_Next(&mng.fTree, pix);
			if(!pix) {
				pix = TTree_Parent(&mng.fTree, pix);
				depth = 1;
			}
		pix = TTree_Next(&mng.fTree, pix);
		i++;
		}
	}
*/
/*	itr = TWebDataManager_Iterator(&mng, mng.fLRUFirstPix, SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);*/
	itr = TWebDataManager_AuthIterator(&mng, url[0], tmp_realm, 80, slim_nil, 0);
	if(itr == slim_nil) {
		SLIM_DP(("Make Iterator failed."));
		goto final;
	}
	i=0;
	do {
		if(i>10)
			break;
		SLIM_DP(("Iterator"));
		if(TWebDataIterator_URL(itr)) {
			str = TURLString_Lock(TWebDataIterator_URL(itr));
			SLIM_DP(("URL=%s",str));
			TURLString_Unlock(TWebDataIterator_URL(itr));
		}
		if(TWebDataIterator_Realm(itr)) {
			str = TFixedString_Lock(TWebDataIterator_Realm(itr));
			SLIM_DP(("REALM=%s",str));
			TURLString_Unlock(TWebDataIterator_Realm(itr));
		}
		if(TWebDataIterator_Type(itr) == SLIM_WEBDATA_TYPE_FORM) {
			if(TWebDataIterator_FormName(itr)) {
				str = TFixedString_Lock(TWebDataIterator_FormName(itr));
				SLIM_DP(("FORMNAME=%s",str));
				TFixedString_Unlock(TWebDataIterator_FormName(itr));
			}
			if(TWebDataIterator_Value(itr)) {
				str = TFixedString_Lock(TWebDataIterator_Value(itr));
				SLIM_DP(("VALUE=%s",str));
				TFixedString_Unlock(TWebDataIterator_Value(itr));
			}
		}
		i++;
	} while(TWebDataIterator_Next(itr));


	TWebDataIterator_Finalize(itr);

final:
	SLIM_DP(("final_1"));
	for(i=0; i<3; i++) {
		if(url[i])
			TURLString_Delete(url[i]);
		if(realm[i])
			TFixedString_Delete(realm[i]);
		if(form_name[i])
			TFixedString_Delete(form_name[i]);
		if(value[i])
			TString_Delete(value[i]);
	}
	if(tmp_realm)
		TString_Delete(tmp_realm);
	if(tmp_url)
		TURLString_Delete(tmp_url);
	if(user)
		TString_Delete(user);
	if(pass)
		TString_Delete(pass);

	TWebDataManager_Finalize(&mng);
	SLIM_DP(("TWebDataManager: Finalized."));
}
#endif
