/*
	slim_page_save.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PAGESAVE

/* declare */

static slim_int TBrowserPageSaveInfo_CheckVirus(TBrowserPageSaveInfo *self);
static void TBrowserPageSaveInfo_SetState(TBrowserPageSaveInfo *self, slim_int in_state);
static void TBrowserPageSaveInfo_SetSubType(TBrowserPageSaveInfo *self, slim_int in_subtype);
#define TBrowserPageSaveInfo_SubType(self)	((self)->fCtx.fFormat & SLIM_PAGESAVE_SUBTYPE_MASK)

/*
 * Alias URL dictionary
 */

static slim_pix
TAliasURLDict_NewDict(TAliasURLDict *self)
{
	slim_pix root_pix;

	root_pix = TDataArena_NewItem(self->fArena, sizeof(TURLString));
	if (root_pix == slim_pix_nil)
		return slim_pix_nil;

	self->fRootPix = root_pix;
	return root_pix;
}

static TURLString
TAliasURLDict_GetPrimaryURL(TAliasURLDict *self, slim_pix in_pix)
{
	TAliasURLDict_PrimaryURL *primary;
	TURLString url;

	primary = TDataArena_LocateItem(self->fArena, in_pix);
	url = primary->fPrimaryURL;
	TDataArena_UnlocateItem(self->fArena, in_pix);
	return url;
}

static slim_pix
TAliasURLDict_AddPrimaryURL(TAliasURLDict *self, TURLString in_url)
{
	TAliasURLDict_PrimaryURL *primary;
	TURLString url;
	slim_pix pix;

	SLIM_ASSERT(self->fRootPix != slim_pix_nil);

	url = URLString_NewUS(in_url);
	if (url == slim_nil)
		return slim_pix_nil;

	pix = TDataArena_NewItem(self->fArena, sizeof(TAliasURLDict_PrimaryURL));
	if (pix == slim_pix_nil) {
		TURLString_Delete(url);
		return slim_pix_nil;
	}

	primary = TDataArena_LocateItem(self->fArena, pix);
	primary->fPrimaryURL = url;
	TDataArena_UnlocateItem(self->fArena, pix);
	TDataArena_ChainChildLast(self->fArena, self->fRootPix, pix);

	return pix;
}

static slim_pix
TAliasURLDict_FindPrimaryURL(TAliasURLDict *self, TURLString in_url)
{
	TURLString url;
	slim_pix pix;

	SLIM_ASSERT(self->fRootPix != slim_pix_nil);

	pix = TDataArena_FirstChild(self->fArena, self->fRootPix);
	while (pix != slim_pix_nil) {
		url = TAliasURLDict_GetPrimaryURL(self, pix);
		if (URLSchemeInfo_CompareURL(self->fURLSchemeInfoClass, url, in_url, SLIM_URLSS_CMP_ALL))
			return pix;
		pix = TDataArena_NextItem(self->fArena, pix);
	}

	return slim_pix_nil;
}

static TURLString
TAliasURLDict_GetAliasURL(TAliasURLDict *self, slim_pix in_pix, slim_int *out_alias_type)
{
	TAliasURLDict_AliasURL *alias;
	TURLString url;

	SLIM_ASSERT(self->fRootPix != slim_pix_nil);

	alias = TDataArena_LocateItem(self->fArena, in_pix);
	url = alias->fAliasURL;
	if (out_alias_type)
		*out_alias_type = alias->fType;
	TDataArena_UnlocateItem(self->fArena, in_pix);
	return url;
}

static slim_pix
TAliasURLDict_AddAliasURL(TAliasURLDict *self, slim_pix in_primary_pix,
						  TURLString in_url, slim_int in_alias_type)
{
	TAliasURLDict_AliasURL *alias;
	TURLString url;
	slim_pix pix;

	SLIM_ASSERT(self->fRootPix != slim_pix_nil);
	SLIM_ASSERT(in_primary_pix != slim_pix_nil);

	url = URLString_NewUS(in_url);
	if (url == slim_nil)
		return slim_pix_nil;

	pix = TDataArena_NewItem(self->fArena, sizeof(TAliasURLDict_AliasURL));
	if (pix == slim_pix_nil) {
		TURLString_Delete(url);
		return slim_pix_nil;
	}

	alias = TDataArena_LocateItem(self->fArena, pix);
	alias->fAliasURL = url;
	alias->fType = in_alias_type;
	TDataArena_UnlocateItem(self->fArena, pix);
	TDataArena_ChainChildLast(self->fArena, in_primary_pix, pix);

	return pix;
}

static slim_pix
TAliasURLDict_FindAliasURL(TAliasURLDict *self, slim_pix in_primary_pix,
						   TURLString in_url, slim_int in_alias_type)
{
	TURLString url;
	slim_int type;
	slim_pix pix;

	SLIM_ASSERT(self->fRootPix != slim_pix_nil);
	SLIM_ASSERT(in_primary_pix != slim_pix_nil);

	pix = TDataArena_FirstChild(self->fArena, in_primary_pix);
	while (pix != slim_pix_nil) {
		url = TAliasURLDict_GetAliasURL(self, pix, &type);
		if ((in_alias_type == type || in_alias_type == SLIM_ALIAS_URL_TYPE_ALL)
				&& URLSchemeInfo_CompareURL(self->fURLSchemeInfoClass, url, in_url, SLIM_URLSS_CMP_ALL))
			return pix;
		pix = TDataArena_NextItem(self->fArena, pix);
	}

	return slim_pix_nil;
}

TURLString
TAliasURLDict_ConvURLPrimaryToAlias(TAliasURLDict *self, TURLString in_primary_url,
									TURLString in_prev_alias_url, slim_int *inout_alias_type)
{
	TURLString url;
	slim_int type;
	slim_pix primary_pix, alias_pix, next_pix;
	slim_bool prev_alias_is_found = slim_true;

	SLIM_ASSERT(inout_alias_type);

	if (self->fURLSchemeInfoClass == slim_nil || self->fArena == slim_nil || self->fRootPix == slim_pix_nil)
		return slim_nil;

	primary_pix = TAliasURLDict_FindPrimaryURL(self, in_primary_url);
	if (primary_pix == slim_pix_nil)
		return slim_nil;

	alias_pix = TDataArena_FirstChild(self->fArena, primary_pix);
	if (in_prev_alias_url)
		prev_alias_is_found = slim_false;
	while (alias_pix != slim_pix_nil) {
		next_pix = TDataArena_NextItem(self->fArena, alias_pix);
		url = TAliasURLDict_GetAliasURL(self, alias_pix, &type);
		if (prev_alias_is_found) {
			if (*inout_alias_type == SLIM_ALIAS_URL_TYPE_ALL)
				*inout_alias_type = type;
			if (*inout_alias_type == type)
				return url;
		} else if ((*inout_alias_type == type || *inout_alias_type == SLIM_ALIAS_URL_TYPE_ALL)
					&& URLSchemeInfo_CompareURL(self->fURLSchemeInfoClass, url, in_prev_alias_url, SLIM_URLSS_CMP_ALL)) {
			prev_alias_is_found = slim_true;
		}
		alias_pix = next_pix;
	}
	return slim_nil;
}

TURLString
TAliasURLDict_ConvURLAliasToPrimary(TAliasURLDict *self, TURLString in_alias_url, slim_int *out_alias_type)
{
	TURLString url;
	slim_pix primary_pix, alias_pix, next_pix;

	if (self->fURLSchemeInfoClass == slim_nil || self->fArena == slim_nil || self->fRootPix == slim_pix_nil)
		return slim_nil;

	primary_pix = TDataArena_FirstChild(self->fArena, self->fRootPix);
	while (primary_pix != slim_pix_nil) {
		alias_pix = TDataArena_FirstChild(self->fArena, primary_pix);
		while (alias_pix != slim_pix_nil) {
			next_pix = TDataArena_NextItem(self->fArena, alias_pix);
			url = TAliasURLDict_GetAliasURL(self, alias_pix, out_alias_type);
			if (URLSchemeInfo_CompareURL(self->fURLSchemeInfoClass, url, in_alias_url, SLIM_URLSS_CMP_ALL))
				return TAliasURLDict_GetPrimaryURL(self, primary_pix);
			alias_pix = next_pix;
		}
		next_pix = TDataArena_NextItem(self->fArena, primary_pix);
		primary_pix = next_pix;
	}
	return slim_nil;
}

TURLString
TAliasURLDict_GetRedirectURL(TAliasURLDict *self, TURLString in_url)
{
	slim_int type = SLIM_ALIAS_URL_TYPE_REDIRECT;

	return TAliasURLDict_ConvURLPrimaryToAlias(self, in_url, slim_nil, &type);
}

slim_bool
TAliasURLDict_AppendAliasURL(TAliasURLDict *self, TURLString in_primary_url,
							 TURLString in_alias_url, slim_int in_type)
{
	slim_pix primary_pix, alias_pix;

	if (self->fURLSchemeInfoClass == slim_nil || self->fArena == slim_nil)
		return slim_true;

	if (self->fRootPix == slim_pix_nil) {
		self->fRootPix = TAliasURLDict_NewDict(self);
		if (self->fRootPix == slim_pix_nil)
			return slim_false;
	}

	primary_pix = TAliasURLDict_FindPrimaryURL(self, in_primary_url);
	if (primary_pix == slim_pix_nil) {
		primary_pix = TAliasURLDict_AddPrimaryURL(self, in_primary_url);
		if (primary_pix == slim_pix_nil)
			return slim_false;
	}

	SLIM_ASSERT(in_type != SLIM_ALIAS_URL_TYPE_ALL);
	alias_pix = TAliasURLDict_FindAliasURL(self, primary_pix, in_alias_url, in_type);
	if (alias_pix == slim_pix_nil) {
		alias_pix = TAliasURLDict_AddAliasURL(self, primary_pix, in_alias_url, in_type);
		if (alias_pix == slim_pix_nil)
			return slim_false;
	}

	return slim_true;
}

void
TAliasURLDict_Initialize(TAliasURLDict *self, TURLSchemeInfoClass *in_scheme_class, TDataArena *in_arena)
{
	self->fURLSchemeInfoClass = in_scheme_class;
	self->fArena = in_arena;
	self->fRootPix = slim_pix_nil;
}

void
TAliasURLDict_Finalize(TAliasURLDict *self)
{
	TURLString url;
	slim_pix primary_pix, alias_pix, next_pix;

	if (self->fRootPix == slim_pix_nil)
		return;

	if (self->fArena) {
		primary_pix = TDataArena_FirstChild(self->fArena, self->fRootPix);
		while (primary_pix != slim_pix_nil) {
			alias_pix = TDataArena_FirstChild(self->fArena, primary_pix);
			while (alias_pix != slim_pix_nil) {
				next_pix = TDataArena_NextItem(self->fArena, alias_pix);
				url = TAliasURLDict_GetAliasURL(self, alias_pix, slim_nil);
				TURLString_Delete(url);
				TDataArena_RemoveItem(self->fArena, alias_pix);
				alias_pix = next_pix;
			}
			next_pix = TDataArena_NextItem(self->fArena, primary_pix);
			url = TAliasURLDict_GetPrimaryURL(self, primary_pix);
			TURLString_Delete(url);
			TDataArena_RemoveItem(self->fArena, primary_pix);
			primary_pix = next_pix;
		}
	}

	self->fRootPix = slim_pix_nil;
}

/*
 * PageSaveIndexStack
 */

static TPageSaveIndexStack *
PageSaveIndexStack_New(slim_int in_max_depth)
{
	TPageSaveIndexStack *self;

	self = slim_memory_alloc(sizeof(slim_int) * (1 + in_max_depth));
	if (self == slim_nil)
		return slim_nil;
	self->fCurrentDepth = 0;
	return self;
}

static void
TPageSaveIndexStack_Delete(TPageSaveIndexStack *self)
{
	slim_memory_free(self);
}

static void
TPageSaveIndexStack_Push(TPageSaveIndexStack *self, slim_int in_index)
{
	self->fIndices[self->fCurrentDepth] = in_index;
	self->fCurrentDepth++;
}

static slim_int
TPageSaveIndexStack_Pop(TPageSaveIndexStack *self)
{
	SLIM_ASSERT(self->fCurrentDepth > 0);
	if (self->fCurrentDepth <= 0)
		return -1;
	return self->fIndices[--self->fCurrentDepth];
}

static slim_int
TPageSaveIndexStack_Peek(TPageSaveIndexStack *self)
{
	if (self->fCurrentDepth > 0)
		return self->fIndices[self->fCurrentDepth - 1];
	else
		return -1;
}


#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
/*
 * SLIM format PageSave
 */

#define SLIM_PAGESAVE_OBSLSIGN0_STR		SLIM_T("NF30PS00")
#define SLIM_PAGESAVE_SIGNATURE_STR		SLIM_T("NF32PS00")
#define SLIM_PAGESAVE_SIGNATURE_LEN		8

#define CONTENT_INDEX_MAGIC_NUMBER (-1000)	
#define PUSH_POP_CONTENT_INDEX(i)	(CONTENT_INDEX_MAGIC_NUMBER - (i))

#define SERIALIZE_OBSL0_HEADER_SIZE (4 * 8)
#define SERIALIZE_BASIC_HEADER_SIZE (4 * 13)

static slim_int
TBrowserPageSaveItem_DeepCopy(TBrowserPageSaveItem *self, TBrowserPageSaveItem* src)
{
	TBrowserPageSaveItem_Tidy(self, slim_false, slim_true);	/* for safety */

	self->fContentType			= src->fContentType;
	self->fURLLength			= src->fURLLength;
	self->fHeaderLength			= src->fHeaderLength;
	self->fContentLength		= src->fContentLength;
	self->fOriginLength			= src->fOriginLength;
	self->fCertLength			= src->fCertLength;
	self->fTime					= src->fTime;
	self->fCoreSpecFlag			= src->fCoreSpecFlag;
	self->fExpires				= src->fExpires;
	self->fExpireType			= src->fExpireType;

	self->fCharset = src->fCharset; /* Ugh!: */

	self->fURL = URLString_NewUS(src->fURL);
	if(self->fURL == slim_nil)
		goto memory_error;

	self->fHeader = String_NewTS(src->fHeader);
	if(self->fHeader == slim_nil)
		goto memory_error;
	self->fHeaderAllocated = slim_true;
	
	self->fContent = slim_vhandle_alloc(self->fContentLength);
	if(self->fContent == slim_nil)
		goto memory_error;
	if(src->fContent){
		slim_memcpy((slim_byte*)slim_vhandle_locate(self->fContent), 
			(slim_byte*)slim_vhandle_locate(src->fContent),
			src->fContentLength);
		slim_vhandle_unlocate(src->fContent);
		slim_vhandle_unlocate(self->fContent);
	}
	
	if (self->fCertLength > 0){
		self->fCertListData = slim_handle_alloc(self->fCertLength);
		if(self->fCertListData == slim_nil)
			goto memory_error;
		slim_memcpy((slim_byte*)slim_handle_locate(self->fCertListData),
			(slim_byte*)slim_handle_locate(src->fCertListData),
			src->fCertLength);
		slim_handle_unlocate(src->fCertListData);
		slim_handle_unlocate(self->fCertListData);
	}
	return SLIM_E_OK;

memory_error:
	TBrowserPageSaveItem_Tidy(self, slim_true, slim_false);
	return SLIM_E_NOMEM;
}

/* API */

slim_int
TBrowserPageSaveInfo_NormalSerialize(TBrowserPageSaveInfo *self, slim_byte *out_buf, slim_int in_len)
{
	slim_int remain, nwrite;
	TBrowserPageSaveItem *item;
	TPageSaveItemPosInfo *info;
	TURLString redirect_url;
	slim_byte *p;
	slim_int size, base_pos, i, items, redirect_url_len;

	if (!out_buf) {
		size = 0;
		items = 0;
		size += SLIM_PAGESAVE_SIGNATURE_LEN + 4;
		for(i = 0; i < self->fItems ; i++){
			item = &self->fItem[i];
			size += SERIALIZE_BASIC_HEADER_SIZE;
			size += item->fURLLength + item->fHeaderLength + item->fContentLength;
			if (item->fCertListData)
				size += item->fCertLength;
			redirect_url = TAliasURLDict_GetRedirectURL(&self->fAliasURLDict, item->fURL);
			if (redirect_url)
				size += TURLString_Length(redirect_url);
			items++;
		}
		return size;
	}
	p = out_buf;
	base_pos = self->fCtx.fCurPos;
	info = &self->fCtx.fItemPosInfo;

	switch (self->fCtx.fCurState) {
	case SLIM_PAGESAVE_STATE_START:
		SLIM_ASSERT(base_pos == 0);
		if (in_len < SLIM_PAGESAVE_SIGNATURE_LEN + 4) {
			if (p - out_buf > 0)
				return p - out_buf;
			return SLIM_E_GENERIC;
		}
		slim_memcpy(p, SLIM_PAGESAVE_SIGNATURE_STR, SLIM_PAGESAVE_SIGNATURE_LEN);
		p += SLIM_PAGESAVE_SIGNATURE_LEN;
		SLIM_POKE_32_LE_UA(p, self->fItems);			p += 4; /* total items */
		in_len -= SLIM_PAGESAVE_SIGNATURE_LEN + 4;
		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HEADER);
		/* go through */

	case SLIM_PAGESAVE_STATE_HEADER:
		item = &self->fItem[self->fCtx.fCurItem];
		self->fCtx.fCurPos = base_pos + (p - out_buf);

		/* buffer is too small */
		if (in_len < SERIALIZE_BASIC_HEADER_SIZE){
			if (p - out_buf > 0)
				return p - out_buf;
			return SLIM_E_GENERIC;
		}

		redirect_url = TAliasURLDict_GetRedirectURL(&self->fAliasURLDict, item->fURL);
		redirect_url_len = redirect_url ? TURLString_Length(redirect_url) : 0;
		
		self->fCtx.fCurPos = base_pos + (p - out_buf);
		if (TPageSaveItemPosInfo_StartPosIsUnknown(info))
			TPageSaveItemPosInfo_SetStartPos(info, self->fCtx.fCurPos);

		SLIM_POKE_32_LE_UA(p, item->fContentType);		p += 4;	/* content type */
		SLIM_POKE_32_LE_UA(p, item->fURLLength);		p += 4;	/* url length */
		SLIM_POKE_32_LE_UA(p, redirect_url_len);		p += 4;	/* redirect URL length */
		SLIM_POKE_32_LE_UA(p, item->fHeaderLength);		p += 4;	/* header length */
		SLIM_POKE_32_LE_UA(p, item->fContentLength);	p += 4;	/* contnet length  */
		SLIM_POKE_32_LE_UA(p, item->fOriginLength);		p += 4;	/* original contnet length  */
		SLIM_POKE_32_LE_UA(p, item->fCertLength);		p += 4;	/* cert length	*/
		SLIM_POKE_32_LE_UA(p, item->fTime.day);			p += 4;	/* time	*/
		SLIM_POKE_32_LE_UA(p, item->fTime.msec);		p += 4;	/* time	*/
		SLIM_POKE_32_LE_UA(p, item->fCoreSpecFlag);		p += 4;	/* history only/memory only/partial */
		SLIM_POKE_32_LE_UA(p, item->fExpireType);		p += 4;	/* expire type */
		SLIM_POKE_32_LE_UA(p, item->fExpires.day);		p += 4;	/* expiration time */
		SLIM_POKE_32_LE_UA(p, item->fExpires.msec);		p += 4;	/* expiration time */
		in_len -= SERIALIZE_BASIC_HEADER_SIZE;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_URL);
		break;

	case SLIM_PAGESAVE_STATE_URL:
		item = &self->fItem[self->fCtx.fCurItem];		
		remain = item->fURLLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		if ((nwrite > 0) && item->fURL) {
			slim_memcpy(p, TURLString_Locate(item->fURL) + self->fCtx.fCurOff, nwrite);
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
			TURLString_Unlocate(item->fURL);
		}
		if (remain != nwrite)
			break;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_REDIRECT_URL);
		/* go through */

	case SLIM_PAGESAVE_STATE_REDIRECT_URL:
		item = &self->fItem[self->fCtx.fCurItem];
		redirect_url = TAliasURLDict_GetRedirectURL(&self->fAliasURLDict, item->fURL);
		redirect_url_len = redirect_url ? TURLString_Length(redirect_url) : 0;
		remain = redirect_url_len - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		if ((nwrite > 0) && redirect_url) {
			slim_memcpy(p, TURLString_Locate(redirect_url) + self->fCtx.fCurOff, nwrite);
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
			TURLString_Unlocate(redirect_url);
		}
		if (remain != nwrite)
			break;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HTTP_HEADER);
		/* go through */

	case SLIM_PAGESAVE_STATE_HTTP_HEADER:
		item = &self->fItem[self->fCtx.fCurItem];
		remain = item->fHeaderLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);

		if ((nwrite > 0) && item->fHeader) {
			slim_memcpy(p, TString_Locate(item->fHeader) + self->fCtx.fCurOff, nwrite);
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
			TString_Unlocate(item->fHeader);
		}
		if (remain != nwrite)
			break;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_CONTENT);
		/* go through */

	case SLIM_PAGESAVE_STATE_CONTENT:
		item = &self->fItem[self->fCtx.fCurItem];
		remain = item->fContentLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		if ((nwrite > 0) && item->fContent) {
			slim_memcpy(p, (slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, nwrite);
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
			slim_vhandle_unlocate(item->fContent);
		}
		if (remain != nwrite)
			break;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_CERT);
		/* go through */

	case SLIM_PAGESAVE_STATE_CERT:
		item = &self->fItem[self->fCtx.fCurItem];
		if (item->fCertListData) {
			remain = item->fCertLength - self->fCtx.fCurOff;
			nwrite = SLIM_MIN(remain, in_len);
			slim_memcpy(p, (slim_byte*)slim_handle_locate(item->fCertListData) + self->fCtx.fCurOff, nwrite);
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
			slim_handle_unlocate(item->fCertListData);
			if (remain != nwrite)
				break;
		}

		self->fCtx.fCurPos = base_pos + (p - out_buf);
		TPageSaveItemPosInfo_SetEndPos(info, self->fCtx.fCurPos);
		TBrowserPageSaveInfo_NotifyItem(self, item);
		
		/* no cert list or finish */
		self->fCtx.fCurItem++;
		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_CERT);

		if (self->fCtx.fCurItem < self->fItems)
			TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HEADER);
		else
			TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_END);

		if (p - out_buf > 0)
			break;	/* write last data */
		/* no data. go through */

	case SLIM_PAGESAVE_STATE_END:
		SLIM_ASSERT(self->fCtx.fCurItem >= self->fItems);
		TBrowserPageSaveInfo_NotifyItem(self, slim_nil);
		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_START);	/* for safety */
		self->fCtx.fCurPos = base_pos + (p - out_buf);
		return SLIM_E_OK;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	self->fCtx.fCurPos = base_pos + (p - out_buf);
	return p - out_buf;
}

slim_int
TBrowserPageSaveInfo_NormalDeserialize(TBrowserPageSaveInfo *self, slim_byte *in_buf, slim_int in_len)
{
	TBrowserPageSaveItem *item;
	TPageSaveItemPosInfo *info;
	TURLString redirect_url;
	slim_int remain, nwrite, result, base_pos, redirect_url_len;
	slim_byte *p, *q;

	/* in_len is remain of actual buffer */
	p = in_buf;
	base_pos = self->fCtx.fCurPos;
	info = &self->fCtx.fItemPosInfo;

retry:
	switch (self->fCtx.fCurState) {
	case SLIM_PAGESAVE_STATE_START:
		SLIM_ASSERT(base_pos == 0);
		if (in_len < SLIM_PAGESAVE_SIGNATURE_LEN + 4){
			return SLIM_E_WOULDBLOCK;
		}
		if (slim_memcmp(p, SLIM_PAGESAVE_SIGNATURE_STR, SLIM_PAGESAVE_SIGNATURE_LEN) != 0) {
			if (slim_memcmp(p, SLIM_PAGESAVE_OBSLSIGN0_STR, SLIM_PAGESAVE_SIGNATURE_LEN) != 0)
				return SLIM_E_GENERIC;
			else
				TBrowserPageSaveInfo_SetSubType(self, SLIM_PAGESAVE_SLIM_OBSL0);
		} else {
			TBrowserPageSaveInfo_SetSubType(self, SLIM_PAGESAVE_SLIM_CURRENT);
		}
		p += SLIM_PAGESAVE_SIGNATURE_LEN;
		self->fItems = SLIM_PEEK_32_LE_UA(p);	p += 4;	/* total items */
		if (self->fItems <= 0) {
			return SLIM_E_NOTFOUND;
		}
		in_len -= SLIM_PAGESAVE_SIGNATURE_LEN + 4;
		if (!TBrowserPageSaveInfo_InitForDeserialize(self))
			return SLIM_E_NOMEM;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HEADER);
		/* go through */

	case SLIM_PAGESAVE_STATE_HEADER:
		item = &self->fItem[self->fCtx.fCurItem];

		/* use fContent to build up Header */
		if (item->fContent == slim_nil) {
			self->fCtx.fCurPos = base_pos + (p - in_buf);
			TPageSaveItemPosInfo_SetStartPos(info, self->fCtx.fCurPos);
			item->fContent = slim_vhandle_alloc(SERIALIZE_BASIC_HEADER_SIZE);
			if (item->fContent == slim_nil)
				return SLIM_E_NOMEM;
		}
		remain = (TBrowserPageSaveInfo_SubType(self) == SLIM_PAGESAVE_SLIM_CURRENT)
			? SERIALIZE_BASIC_HEADER_SIZE : SERIALIZE_OBSL0_HEADER_SIZE;
		remain -= self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		slim_memcpy((slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, p, nwrite);
		slim_vhandle_unlocate(item->fContent);
		p += nwrite;
		self->fCtx.fCurOff += nwrite;
		in_len -= nwrite;
		if (remain != nwrite)
			break;

		q = slim_vhandle_lock(item->fContent);

		/* for backward compatibility (duplication of content) */
		if ((slim_int)SLIM_PEEK_32_LE_UA(q) <= CONTENT_INDEX_MAGIC_NUMBER) {
			slim_vhandle_unlock(item->fContent);
			slim_vhandle_free(item->fContent);
			if (TBrowserPageSaveInfo_NeedRealizeContent(self)) {
				result = TBrowserPageSaveItem_DeepCopy(item,
							&self->fItem[PUSH_POP_CONTENT_INDEX(SLIM_PEEK_32_LE_UA(q))]);
				if (result != SLIM_E_OK)
					return result;
			}
			goto item_finish;
		}

		item->fContentType 		= SLIM_PEEK_32_LE_UA(q);	q += 4;
		item->fURLLength		= SLIM_PEEK_32_LE_UA(q);	q += 4;
		if (TBrowserPageSaveInfo_SubType(self) == SLIM_PAGESAVE_SLIM_CURRENT) {
			self->fCtx.fCookie.fNormal.fRedirectURLLength
								= SLIM_PEEK_32_LE_UA(q);	q += 4;
		} else {
			self->fCtx.fCookie.fNormal.fRedirectURLLength = 0;
		}
		item->fHeaderLength		= SLIM_PEEK_32_LE_UA(q);	q += 4;
		item->fContentLength	= SLIM_PEEK_32_LE_UA(q);	q += 4;
		item->fOriginLength		= SLIM_PEEK_32_LE_UA(q);	q += 4;
		item->fCertLength		= SLIM_PEEK_32_LE_UA(q);	q += 4;
		item->fTime.day			= SLIM_PEEK_32_LE_UA(q);	q += 4;
		item->fTime.msec		= SLIM_PEEK_32_LE_UA(q);	q += 4;
		if (TBrowserPageSaveInfo_SubType(self) == SLIM_PAGESAVE_SLIM_CURRENT) {
			item->fCoreSpecFlag	= SLIM_PEEK_32_LE_UA(q);	q += 4;
			item->fExpireType	= SLIM_PEEK_32_LE_UA(q);	q += 4;
			item->fExpires.day	= SLIM_PEEK_32_LE_UA(q);	q += 4;
			item->fExpires.msec	= SLIM_PEEK_32_LE_UA(q);	q += 4;
		} else {
			item->fCoreSpecFlag	= SLIM_FLAG_NONE;
			item->fExpireType	= SLIM_CONTENT_EXPIRE_NONE;
			item->fExpires.day	= 0;
			item->fExpires.msec	= 0;
		}
		slim_vhandle_unlock(item->fContent);
		slim_vhandle_free(item->fContent);
		item->fContent = slim_nil;

		if ((item->fURLLength <= 0)
			|| (self->fCtx.fCookie.fNormal.fRedirectURLLength < 0)
			|| (item->fHeaderLength < 0)
			|| (item->fContentLength < 0)
			|| (item->fCertLength < 0))
			return SLIM_E_GENERIC;
		
		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_URL);
		/* go through */

	case SLIM_PAGESAVE_STATE_URL:
		item = &self->fItem[self->fCtx.fCurItem];

		/* use fContent to build up URL */
		if (item->fContent == slim_nil) {
			SLIM_ASSERT(self->fCtx.fCurOff == 0);
			item->fContent = slim_vhandle_alloc(item->fURLLength);
			if (item->fContent == slim_nil)
				return SLIM_E_NOMEM;
		}

		remain = item->fURLLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		slim_memcpy((slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, p, nwrite);
		slim_vhandle_unlocate(item->fContent);
		p += nwrite;
		self->fCtx.fCurOff += nwrite;
		in_len -= nwrite;
		if (remain != nwrite)
			break;

		item->fURL = URLString_NewSS(slim_vhandle_lock(item->fContent), item->fURLLength);
		slim_vhandle_unlock(item->fContent);
		slim_vhandle_free(item->fContent);
		item->fContent = slim_nil;
		if (item->fURL == slim_nil)
			return SLIM_E_NOMEM;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_REDIRECT_URL);
		/* go through */

	case SLIM_PAGESAVE_STATE_REDIRECT_URL:
		item = &self->fItem[self->fCtx.fCurItem];

		/* use fContent to build up redirect URL */
		if (TBrowserPageSaveInfo_SubType(self) == SLIM_PAGESAVE_SLIM_CURRENT) {
			redirect_url_len = self->fCtx.fCookie.fNormal.fRedirectURLLength;
			if (item->fContent == slim_nil) {
				if (redirect_url_len > 0) {
					SLIM_ASSERT(self->fCtx.fCurOff == 0);
					item->fContent = slim_vhandle_alloc(redirect_url_len);
					if (item->fContent == slim_nil)
						return SLIM_E_NOMEM;
				}
			}

			remain = redirect_url_len - self->fCtx.fCurOff;
			nwrite = SLIM_MIN(remain, in_len);
			if (nwrite > 0 && item->fContent != slim_nil) {
				slim_memcpy((slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, p, nwrite);
				slim_vhandle_unlocate(item->fContent);
				p += nwrite;
				self->fCtx.fCurOff += nwrite;
				in_len -= nwrite;
			}
			if (remain != nwrite)
				break;
		
			if (redirect_url_len > 0) {
				redirect_url = URLString_NewSS(slim_vhandle_lock(item->fContent), item->fURLLength);
				if (redirect_url == slim_nil) {
					return SLIM_E_NOMEM;
				}
				slim_vhandle_unlock(item->fContent);
				slim_vhandle_free(item->fContent);
				item->fContent = slim_nil;
				if (item->fURL == slim_nil) {
					TURLString_Delete(redirect_url);
					return SLIM_E_NOMEM;
				}
				TAliasURLDict_AppendAliasURL(&self->fAliasURLDict, item->fURL, redirect_url, SLIM_ALIAS_URL_TYPE_REDIRECT);
				TURLString_Delete(redirect_url);
			}
		}

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HTTP_HEADER);
		/* go through */

	case SLIM_PAGESAVE_STATE_HTTP_HEADER:
		item = &self->fItem[self->fCtx.fCurItem];

		/* use fContent to build up HTTP Header */
		remain = item->fHeaderLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		if (nwrite > 0) {
			if (item->fContent == slim_nil) {
				SLIM_ASSERT(item->fHeaderLength > 0);
				SLIM_ASSERT(self->fCtx.fCurOff == 0);
				item->fContent = slim_vhandle_alloc(item->fHeaderLength);
				if (item->fContent == slim_nil)
					return SLIM_E_NOMEM;
			}

			slim_memcpy((slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, p, nwrite);
			slim_vhandle_unlocate(item->fContent);
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
		}
		if (remain != nwrite)
			break;

		if (item->fContent) {
			SLIM_ASSERT(item->fHeaderLength > 0);
			item->fHeader = String_NewSS(slim_vhandle_lock(item->fContent), item->fHeaderLength);
			slim_vhandle_unlock(item->fContent);
			slim_vhandle_free(item->fContent);
			item->fContent = slim_nil;
			if (item->fHeader == slim_nil)
				return SLIM_E_NOMEM;
			item->fHeaderAllocated = slim_true;
		} else {
			item->fHeader = slim_nil;
			item->fHeaderAllocated = slim_false;
		}

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_CONTENT);
		/* go through */

	case SLIM_PAGESAVE_STATE_CONTENT:
		item = &self->fItem[self->fCtx.fCurItem];
		remain = item->fContentLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		self->fCtx.fCurPos = base_pos + (p - in_buf);
		if (nwrite > 0) {
			SLIM_ASSERT(item->fContentLength > 0);
			if (TBrowserPageSaveInfo_NeedRealizeContent(self)) {
				if (item->fContent == slim_nil) {
					SLIM_ASSERT(self->fCtx.fCurOff == 0);
					item->fContent = slim_vhandle_alloc(item->fContentLength);
					if (item->fContent == slim_nil)
						return SLIM_E_NOMEM;
				}
				slim_memcpy((slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, p, nwrite);
				slim_vhandle_unlocate(item->fContent);
			}
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
		}
		if (remain != nwrite)
			break;

		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_CERT);
		/* go through, because the content may not have cert list */

	case SLIM_PAGESAVE_STATE_CERT:
		item = &self->fItem[self->fCtx.fCurItem];
		remain = item->fCertLength - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(remain, in_len);
		if (nwrite > 0) {
			SLIM_ASSERT(item->fCertLength > 0);
			if (TBrowserPageSaveInfo_NeedRealizeContent(self)) {
				if (item->fCertListData == slim_nil) {
					SLIM_ASSERT(self->fCtx.fCurOff == 0);
					item->fCertListData = slim_handle_alloc(item->fCertLength);
					if (item->fCertListData == slim_nil)
						return SLIM_E_NOMEM;
				}
				slim_memcpy((slim_byte*)slim_handle_locate(item->fCertListData) + self->fCtx.fCurOff, p, nwrite);
				slim_handle_unlocate(item->fCertListData);
			}
			p += nwrite;
			self->fCtx.fCurOff += nwrite;
			in_len -= nwrite;
		}
		if (remain != nwrite)
			break;

		self->fCtx.fCurPos = base_pos + (p - in_buf);
		TPageSaveItemPosInfo_SetEndPos(info, self->fCtx.fCurPos);
		TBrowserPageSaveInfo_NotifyItem(self, item);

	item_finish:
		self->fCtx.fCurItem++;
		if (self->fCtx.fCurItem < self->fItems) {
			TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HEADER);
			goto retry;
		}
		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_END);
		break;

	case SLIM_PAGESAVE_STATE_END:
		SLIM_ASSERT(self->fCtx.fCurItem >= self->fItems);
		TBrowserPageSaveInfo_NotifyItem(self, slim_nil);
		TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_START); /* for safety */
		return SLIM_E_OK;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	result = p - in_buf;
	self->fCtx.fCurPos = base_pos + result;
	if (result > 0)
		return result;
	else
		return SLIM_E_WOULDBLOCK;
}	

#endif /* SLIM_CONFIG_USE_PAGESAVE_SLIM */


/*
 * PageSaveInfo and PageSaveItem
 */

static void
TBrowserPageSaveInfo_SetState(TBrowserPageSaveInfo *self, slim_int in_state)
{
	self->fCtx.fCurState = in_state;
	self->fCtx.fCurOff = 0;
}

static void
TBrowserPageSaveInfo_SetSubType(TBrowserPageSaveInfo *self, slim_int in_subtype)
{
	self->fCtx.fFormat &= ~SLIM_PAGESAVE_SUBTYPE_MASK;
	self->fCtx.fFormat |= in_subtype;
}

void
TBrowserPageSaveItem_Tidy(TBrowserPageSaveItem *self, slim_bool in_allocated, slim_bool in_new)
{
	if (!in_new) {
		if (in_allocated) {
			if (self->fURL)
				TURLString_Delete(self->fURL);
			if (self->fContent)
				slim_vhandle_free(self->fContent);
		}
		if (self->fHeaderAllocated) {
			if (self->fHeader)
				TString_Delete(self->fHeader);
		}
		if (self->fCertListData)
			slim_handle_free(self->fCertListData);
	}
	
	self->fContentType = SLIM_MIME_UNCERTAIN;
	self->fCharset = slim_nil;
	self->fURLLength = 0;
	self->fHeaderLength = 0;
	self->fContentLength = -1;
	self->fOriginLength = -1;
	self->fCertLength = 0;
	self->fTime.day = 0;
	self->fTime.msec = 0;
	self->fURL = slim_nil;
	self->fHeader = slim_nil;
	self->fCoreSpecFlag = SLIM_FLAG_NONE;
	self->fExpires.day = 0;
	self->fExpires.msec = 0;
	self->fExpireType = SLIM_CONTENT_EXPIRE_NONE;
	self->fContent = slim_nil;
	self->fCertListData = slim_nil;
	self->fHeaderAllocated = slim_false;
}

slim_bool
TBrowserPageSaveInfo_AllocItems(TBrowserPageSaveInfo *self)
{
	slim_int i;

	self->fItem = slim_memory_alloc(sizeof(TBrowserPageSaveItem) * self->fItems);
	if (self->fItem == slim_nil)
		return slim_false;
	for (i = 0; i < self->fItems; i++)
		TBrowserPageSaveItem_Tidy(&self->fItem[i], slim_false, slim_true);
	return slim_true;
}

slim_bool
TBrowserPageSaveInfo_InitForDeserialize(TBrowserPageSaveInfo *self)
{
	TBrowserPageSaveInfo_SetState(self, SLIM_PAGESAVE_STATE_HEADER);
	self->fCtx.fCurItem = 0;
	if (!TBrowserPageSaveInfo_AllocItems(self))
		return slim_false;
	self->fAllocated = slim_true;
	return slim_true;
}

SLIM_API slim_int
TBrowserPageSaveInfo_CurrentOffset(TBrowserPageSaveInfo *self)
{
	return self->fCtx.fTotalLen;
}

SLIM_API slim_int
TBrowserPageSaveInfo_PendingLength(TBrowserPageSaveInfo *self)
{
	return self->fCtx.fPendingLen;
}

SLIM_API slim_int 
TBrowserPageSaveInfo_Serialize(TBrowserPageSaveInfo *self, slim_int in_format, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	
	self->fCtx.fSerializeType = SLIM_PAGESAVE_SERIALIZE_TYPE_SERIALIZE;
	self->fCtx.fFormat = in_format;
	switch (in_format & SLIM_PAGESAVE_TYPE_MASK) {
#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
	case SLIM_PAGESAVE_TYPE_SLIM:
		ret = TBrowserPageSaveInfo_NormalSerialize(self, out_buf, in_len);
		break;
#endif
#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
	case SLIM_PAGESAVE_TYPE_MHT:
		ret = TBrowserPageSaveInfo_MHTSerialize(self, out_buf, in_len);
		break;
#endif
	default:
		ret = SLIM_E_GENERIC;
		break;
	}
	if (ret > 0) {
		self->fCtx.fTotalLen += ret;
	} else if (ret != SLIM_E_WOULDBLOCK) {
		self->fCtx.fTotalLen += in_len;
		self->fCtx.fDone = slim_true;
	}
	return ret;
}


SLIM_API slim_int 
TBrowserPageSaveInfo_Deserialize(TBrowserPageSaveInfo *self, slim_int in_format, slim_byte *in_buf, slim_int in_len)
{
	slim_int ret;

	self->fCtx.fSerializeType = SLIM_PAGESAVE_SERIALIZE_TYPE_DESERIALIZE;
	if (TBrowserPageSaveInfo_SubType(self) == SLIM_PAGESAVE_SUBTYPE_UNCERTAIN)
		self->fCtx.fFormat = in_format;
	SLIM_ASSERT((self->fCtx.fFormat & SLIM_PAGESAVE_TYPE_MASK) == (in_format & SLIM_PAGESAVE_TYPE_MASK));
	switch (in_format & SLIM_PAGESAVE_TYPE_MASK) {
#ifdef SLIM_CONFIG_USE_PAGESAVE_SLIM
	case SLIM_PAGESAVE_TYPE_SLIM:
		ret = TBrowserPageSaveInfo_NormalDeserialize(self, in_buf, in_len);
		break;
#endif
#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
	case SLIM_PAGESAVE_TYPE_MHT:
		ret =  TBrowserPageSaveInfo_MHTDeserialize(self, in_buf, in_len);
		break;
#endif
	default:
		ret = SLIM_E_GENERIC;
		break;
	}
	if (ret > 0) {
		self->fCtx.fTotalLen += ret;
		self->fCtx.fPendingLen = 0;
	} else if (ret == SLIM_E_WOULDBLOCK) {
		self->fCtx.fPendingLen = in_len;
	} else {
		self->fCtx.fTotalLen += in_len;
		self->fCtx.fPendingLen = 0;
		self->fCtx.fDone = slim_true;
	}
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if(ret == SLIM_E_OK && self->fVirusChecker){
		slim_int err;
		err = TBrowserPageSaveInfo_CheckVirus(self);
		if(err == SLIM_VIRUSCHK_E_OBSOLETE_DB)
			ret = SLIM_PAGESAVEINFO_E_OBSOLETE_DB;
		else if(err > 0)
			ret = SLIM_PAGESAVEINFO_E_DETECT_VIRUS;
		else
			ret = err;
	}
#endif
	return ret;
}

#define SLIM_PAGESAVE_CONTENTFLAG	\
	(SLIM_CONTENT_DONE | SLIM_CONTENT_CONTENTAVAIL)
#define SLIM_PAGESAVE_CORESPECFLAG_MASK \
	(SLIM_CORESPEC_FLAG_HISTORY_ONLY | SLIM_CORESPEC_FLAG_MEMORY_ONLY | SLIM_CORESPEC_FLAG_PARTIAL)


slim_int
TBrowserPageSaveItem_SetContentSpec(TBrowserPageSaveItem *self, TContentClass *in_class, TContentSpec in_spec)
{
	SLIM_ASSERT(in_spec != slim_nil);

	TContentSpec_SetChannelState(in_spec, SLIM_CONTENTSTATE_READINGCACHE);	/* Ugh!: suitable state? */
	TContentSpec_SetCurrentLength(in_spec, self->fContentLength);
	TContentSpec_SetContentLength(in_spec, self->fContentLength);
	TContentSpec_SetOriginLength(in_spec, self->fOriginLength);
	TContentSpec_SetTime(in_spec, &self->fTime);
	TContentSpec_SetHeader(in_spec, self->fHeader);
	TContentSpec_SetStatusCode(in_spec, slim_inet_read_http_status_line(self->fHeader, slim_nil, slim_nil, slim_nil, slim_nil));
	TContentSpec_SetCoreSpecFlag(in_spec, (self->fCoreSpecFlag & SLIM_PAGESAVE_CORESPECFLAG_MASK), slim_true);
	switch (self->fExpireType) {
	case SLIM_CONTENT_EXPIRE_VALID:
		TContentSpec_SetExpires(in_spec, &self->fExpires);
		break;
	case SLIM_CONTENT_EXPIRE_MUST_REVALIDATE:
		TContentSpec_SetRevalidate(in_spec);
		break;
	default:
		break;
	}

	TContentSpec_SetContent(in_spec, self->fContent);
	TContentSpec_SetFlag(in_spec, SLIM_PAGESAVE_CONTENTFLAG, slim_true);
	TContentSpec_DetermineMIMEType(in_spec);

	TContentSpec_SetCertList(in_spec, slim_nil);

	/* rob data from info */
	self->fContent = slim_nil;
	self->fHeader = slim_nil;

	if (self->fCertListData) {
		TCertList list;
		list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
		if (list == slim_nil)
			return SLIM_E_NOMEM;
		if (TCertList_Deserialize(list, self->fCertListData)) {
			TContentSpec_SetCertList(in_spec, list);
		} else {
			TCertList_Delete(list);
			return  SLIM_E_NOMEM;
		}
	}

	return SLIM_E_OK;
}

slim_int
TBrowserPageSaveItem_NewContentSpec(TBrowserPageSaveItem *self, TContentClass *in_class, TContentSpec *out_spec)
{
	slim_int err;
	TContentSpec spec;
	TURLString url;

	SLIM_ASSERT(out_spec != slim_nil);

	*out_spec = slim_nil;
	url = URLString_NewUS(self->fURL);
	if (url == slim_nil)
		return SLIM_E_NOMEM;
	spec = Content_NewContentSpec(in_class, slim_nil);
	if (spec == slim_nil) {
		TURLString_Delete(url);
		return SLIM_E_NOMEM;
	}

	TContentSpec_SetURL(spec, url);
	err = TBrowserPageSaveItem_SetContentSpec(self, in_class, spec);
	if (err == SLIM_E_OK)
		*out_spec = spec;
	else
		TContentSpec_Disuse(spec);

	return err;
}

slim_bool
BrowserPageSaveInfo_URLHasObviousContent(TURLString in_url)
{
	slim_bool result;

	/* content corresponding to data: URL is self-evidence */
	result = TURLString_IsSameScheme(in_url, SLIM_T("data:"), 5);

	return result;
}

slim_bool
TBrowserPageSaveInfo_CheckContent(TBrowserPageSaveInfo *self, TContent in_content,
								  slim_int in_flag, slim_bool in_is_root)
{
	TURLString url;
	slim_int i;
	slim_bool ok = slim_true;

	if (!in_is_root		/* root content always uses current URL */
			&& TContent_OriginalURL(in_content))
		url = TContent_OriginalURL(in_content);
	else
		url = TContent_URL(in_content);

	if (!in_is_root		/* root content is always saved */
		&& BrowserPageSaveInfo_URLHasObviousContent(url))
		ok = slim_false;

	if (ok) {
		for (i = 0; i < self->fItems; i++) {
			if (TURLString_EqualUS(self->fItem[i].fURL, url)) {
				ok = slim_false;
				break;
			}
		}
	}

	return ok;
}

static slim_int
TBrowserPageSaveItem_SetAbbrHeader(TBrowserPageSaveItem *self, TString in_header, slim_int in_flag)
{
	TString abbr_header;
	TStringFormatCookie cookie;
	slim_split_ss tmp_ss[3], name_ss[3], value_ss[3];
	slim_char *header_s;
	slim_int err, header_len, abbr_len, status_off, status_len, num, i;
	slim_bool ok;

	self->fHeaderLength = 0;
	self->fHeader = slim_nil;
	self->fHeaderAllocated = slim_false;
	err = SLIM_E_OK;
	if (in_header) {
		num = 0;
		header_s = TString_Lock(in_header);
		header_len = TString_Length(in_header);
		SLIM_SPLIT_SS_SET(tmp_ss[0], header_s, header_len);
		if ((in_flag & SLIM_PAGESAVE_ABBR_HEADER_CONTENT_TYPE)
			&& slim_inet_split_header_id(tmp_ss, SLIM_TKID_HPHDR_Content_Type_)) {
			SLIM_SPLIT_SS_SET(name_ss[num],
				SLIM_TKNAM_HPHDR_Content_Type_, SLIM_TKLEN_HPHDR_Content_Type_);
			SLIM_SPLIT_SS_SET(value_ss[num], tmp_ss[1].s, tmp_ss[1].len);
			num++;
		}
		SLIM_SPLIT_SS_SET(tmp_ss[0], header_s, header_len);
		if ((in_flag & SLIM_PAGESAVE_ABBR_HEADER_ETAG)
			&& slim_inet_split_header_id(tmp_ss, SLIM_TKID_HPHDR_ETag_)) {
			SLIM_SPLIT_SS_SET(name_ss[num],
				SLIM_TKNAM_HPHDR_ETag_, SLIM_TKLEN_HPHDR_ETag_);
			SLIM_SPLIT_SS_SET(value_ss[num], tmp_ss[1].s, tmp_ss[1].len);
			num++;
		}
		SLIM_SPLIT_SS_SET(tmp_ss[0], header_s, header_len);
		if ((in_flag & SLIM_PAGESAVE_ABBR_HEADER_LAST_MODIFIED)
			&& slim_inet_split_header_id(tmp_ss, SLIM_TKID_HPHDR_Last_Modified_)) {
			SLIM_SPLIT_SS_SET(name_ss[num],
				SLIM_TKNAM_HPHDR_Last_Modified_, SLIM_TKLEN_HPHDR_Last_Modified_);
			SLIM_SPLIT_SS_SET(value_ss[num], tmp_ss[1].s, tmp_ss[1].len);
			num++;
		}
		if (num > 0) {
			if ((in_flag & SLIM_PAGESAVE_ABBR_HEADER_STATUS_LINE)
				&& slim_inet_read_http_status_line(in_header, &status_off, &status_len, slim_nil, slim_nil) >= 0) {
				abbr_header = String_NewSS(header_s + status_off, status_len);
				abbr_len = status_len;
			} else {
				abbr_header = String_NewSS(slim_nil, 0);
				abbr_len = 0;
			}
			if (abbr_header) {
				ok = slim_true;
				TString_ContinueFormat(abbr_header, &cookie, abbr_len);
				for (i = 0; i < num; i++) {
					ok = ok && TString_FormatSS(abbr_header, &cookie, name_ss[i].s, name_ss[i].len);
					ok = ok && TString_FormatChar(abbr_header, &cookie, SLIM_C(' '));
					ok = ok && TString_FormatSS(abbr_header, &cookie, value_ss[i].s, value_ss[i].len);
					ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
				}
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
				abbr_len = TString_EndFormat(abbr_header, &cookie);
				if (ok) {
					self->fHeaderLength = abbr_len;
					self->fHeader = abbr_header;
					self->fHeaderAllocated = slim_true;
				} else {
					TString_Delete(abbr_header);
					abbr_header = slim_nil;
				}
			}
			if (abbr_header == slim_nil)
				err = SLIM_E_NOMEM;
		}
		TString_Unlock(in_header);
	}
	return err;
}

static slim_int
BrowserPageSaveInfo_InclusionInfo(TBrowserPane *in_pane, slim_bool in_inclusion)
{
	TBrowserWindow *window;
	slim_int incl_info;

	window = TBrowserPane_BrowserWindow(in_pane);
	incl_info = SLIM_FLAG_NONE;
	if ((TBrowserWindow_ImageDisables(window) & SLIM_DEPOT_DISABLE_IMAGE_NORMAL) == SLIM_FLAG_NONE)	/* Ugh!: background, marker */
		incl_info |= SLIM_PAGESAVE_REQ_IMAGE;
	if ((TBrowserWindow_CSSDisables(window) & SLIM_DEPOT_DISABLE_CSS_LINK) == SLIM_FLAG_NONE)		/* Ugh!: import */
		incl_info |= SLIM_PAGESAVE_REQ_EXT_CSS;
	if ((TBrowserWindow_ScriptDisables(window) & SLIM_DEPOT_DISABLE_SCRIPT_SRC) == SLIM_FLAG_NONE)
		incl_info |= SLIM_PAGESAVE_REQ_EXT_SCRIPT;
	if (TBrowserWindow_EnableEmbed(window))
		incl_info |= SLIM_PAGESAVE_REQ_NSP_STREAM;

	if (!in_inclusion) {
		if (in_pane->fPageDepot.fFlag & SLIM_DEPOT_PANEHAS_IMAGE)
			incl_info |= SLIM_PAGESAVE_ITMHAS_IMAGE | SLIM_PAGESAVE_CTSHAS_IMAGE;
		if (in_pane->fPageDepot.fFlag & SLIM_DEPOT_PANEHAS_EXT_CSS)
			incl_info |= SLIM_PAGESAVE_ITMHAS_EXT_CSS | SLIM_PAGESAVE_CTSHAS_EXT_CSS;
		if (in_pane->fPageDepot.fFlag & SLIM_DEPOT_PANEHAS_EXT_SCRIPT)
			incl_info |= SLIM_PAGESAVE_ITMHAS_EXT_SCRIPT | SLIM_PAGESAVE_CTSHAS_EXT_SCRIPT;
		if (in_pane->fPageDepot.fFlag & SLIM_DEPOT_PANEHAS_NSP_STREAM)
			incl_info |= SLIM_PAGESAVE_ITMHAS_NSP_STREAM | SLIM_PAGESAVE_CTSHAS_NSP_STREAM;
	}

	return incl_info;
}

static slim_int
TBrowserPageSaveInfo_SetContent(TBrowserPageSaveInfo *self, TContent in_content,
								slim_int in_flag, slim_int in_incl_info,
								slim_bool in_is_root, slim_bool in_make)
{
	TURLString url, orig_url;
	TString header;
	slim_int err, type, flag, chset, cont_len, cur_len, orig_len, incl_info;
	slim_bool ok, is_drm;

	if ((in_content == slim_nil) || (TContent_OriginalContentLength(in_content) <= 0))
		return SLIM_E_GENERIC;

	if (self->fClass && self->fClass->fCheckContent) {
		ok = (*self->fClass->fCheckContent)(self, in_content, in_flag, in_is_root);
	} else {
		ok = TBrowserPageSaveInfo_CheckContent(self, in_content, in_flag, in_is_root);
	}
	if (!ok)
		return SLIM_E_INVAL;

	if (!in_make) {
		return SLIM_E_OK;
	}

	/* CAUTION: DO NOT allocate any memory below */

	err = SLIM_E_OK;
	is_drm = TContent_IsDRM(in_content);
	if(is_drm){
		type = TContent_OriginalContentType(in_content);
	}else{
		type = TContent_ContentType(in_content);
	}
	self->fItem[self->fItems].fContent = TContent_OriginalContent(in_content);

	self->fItem[self->fItems].fContentType = type;

	chset = TContent_HeaderCharSet(in_content);
	if (chset != SLIM_CHARSET_UNKNOWN
		&& self->fClass && MIMEInfo_IDIsText(self->fClass->fMIMEInfoClass, type))
		self->fItem[self->fItems].fCharset = CharSetInfo_GetItemName(chset);
	else
		self->fItem[self->fItems].fCharset = slim_nil;

	header = TContent_HTTPHeader(in_content);
	if (header && ((in_flag & SLIM_PAGESAVE_SAVE_FULL_HEADER) || is_drm)) {
		self->fItem[self->fItems].fHeaderLength = TString_Length(header);
		self->fItem[self->fItems].fHeader = header;
		self->fItem[self->fItems].fHeaderAllocated = slim_false;
	} else {
		flag = SLIM_PAGESAVE_ABBR_HEADER_CONTENT_TYPE;
		if (in_flag & SLIM_PAGESAVE_SAVE_ABBR_HEADER) {
			flag |= (SLIM_PAGESAVE_ABBR_HEADER_STATUS_LINE	|
					 SLIM_PAGESAVE_ABBR_HEADER_ETAG			|
					 SLIM_PAGESAVE_ABBR_HEADER_LAST_MODIFIED);
		}
		err = TBrowserPageSaveItem_SetAbbrHeader(&self->fItem[self->fItems], header, flag);
	}

	cont_len = TContent_OriginalContentLength(in_content);
	cur_len = TContent_OriginalCurrentLength(in_content);
	orig_len = TContent_OriginalOriginalLength(in_content);

	SLIM_ASSERT(cont_len == cur_len);
	SLIM_ASSERT(cont_len >= 0);
	if(cont_len < 0 || cur_len < cont_len)
		self->fItem[self->fItems].fContentLength = cur_len;
	else
		self->fItem[self->fItems].fContentLength = cont_len;

	self->fItem[self->fItems].fOriginLength = orig_len;

	url = TContent_URL(in_content);
	orig_url = TContent_OriginalURL(in_content);
	if (orig_url) {
		if (in_is_root) {
			/* root content always uses current URL */
			self->fItem[self->fItems].fURL = url;
			TAliasURLDict_AppendAliasURL(&self->fAliasURLDict, url, orig_url, SLIM_ALIAS_URL_TYPE_REDIRECT);
		} else {
			self->fItem[self->fItems].fURL = orig_url;
			TAliasURLDict_AppendAliasURL(&self->fAliasURLDict, orig_url, url, SLIM_ALIAS_URL_TYPE_REDIRECT);
		}
	} else {
		self->fItem[self->fItems].fURL = url;
	}
	self->fItem[self->fItems].fURLLength = TURLString_Length(self->fItem[self->fItems].fURL);

	TContent_Time(in_content, &self->fItem[self->fItems].fTime);

	self->fItem[self->fItems].fCoreSpecFlag =
		(TContent_CoreSpecFlag(in_content) & SLIM_PAGESAVE_CORESPECFLAG_MASK);
	TContent_Expires(in_content, &self->fItem[self->fItems].fExpireType, &self->fItem[self->fItems].fExpires);

	self->fItem[self->fItems].fCertListData = slim_nil;
	self->fItem[self->fItems].fCertLength = 0;

	incl_info = in_incl_info;
	if (!(in_flag & SLIM_PAGESAVE_SAVE_NO_IMAGE))
		incl_info |= SLIM_PAGESAVE_SAVE_IMAGE;
	if (!(in_flag & SLIM_PAGESAVE_SAVE_NO_STYLESHEET))
		incl_info |= SLIM_PAGESAVE_SAVE_EXT_CSS;
	if (!(in_flag & SLIM_PAGESAVE_SAVE_NO_SCRIPT))
		incl_info |= SLIM_PAGESAVE_SAVE_EXT_SCRIPT;
	if (!(in_flag & SLIM_PAGESAVE_SAVE_NO_NSP_STREAM))
		incl_info |= SLIM_PAGESAVE_SAVE_NSP_STREAM;
	if (!(in_flag & SLIM_PAGESAVE_SAVE_NO_OBJECT))
		incl_info |= SLIM_PAGESAVE_SAVE_OBJECT;
	self->fItem[self->fItems].fInclusionInfo = incl_info;

	self->fItems++;
	return err;
}

struct TSetInclContToPgSvInfoArg {
	slim_int fFlag;
	slim_int fCount;
	slim_int fInclInfo;
	slim_bool fMaking;
	TBrowserPageSaveInfo *fInfo;
};

static slim_int
ForeachIncl_SetContentToPageSaveInfo(slim_pix in_pix, TPageInclusion *in_inclusion, slim_opaque in_arg)
{
	slim_int mask, incl_info, err;
	struct TSetInclContToPgSvInfoArg *arg = (struct TSetInclContToPgSvInfoArg *)in_arg;

	if (!in_inclusion->fContent || TPageInclusion_HasNoPageSave(in_inclusion))
		return SLIM_FOREACH_E_CONTINUE;
	if(TContent_OriginalContentLength(in_inclusion->fContent) <= 0)
		return SLIM_FOREACH_E_CONTINUE;

	incl_info = arg->fInclInfo;
	switch(in_inclusion->fInclusionType){
	case SLIM_PAGEINCL_TYPE_IMAGE:
		mask = SLIM_PAGESAVE_SAVE_NO_IMAGE;
		incl_info |= SLIM_PAGESAVE_ITMHAS_IMAGE | SLIM_PAGESAVE_CTSHAS_IMAGE;
		break;
	case SLIM_PAGEINCL_TYPE_STYLESHEET:
		mask = SLIM_PAGESAVE_SAVE_NO_STYLESHEET;
		incl_info |= SLIM_PAGESAVE_ITMHAS_EXT_CSS | SLIM_PAGESAVE_CTSHAS_EXT_CSS;
		break;
	case SLIM_PAGEINCL_TYPE_SCRIPT:
		mask = SLIM_PAGESAVE_SAVE_NO_SCRIPT;
		incl_info |= SLIM_PAGESAVE_ITMHAS_EXT_SCRIPT | SLIM_PAGESAVE_CTSHAS_EXT_SCRIPT;
		break;
	case SLIM_PAGEINCL_TYPE_NSP_STREAM:
		mask = SLIM_PAGESAVE_SAVE_NO_NSP_STREAM;
		incl_info |= SLIM_PAGESAVE_ITMHAS_NSP_STREAM | SLIM_PAGESAVE_CTSHAS_NSP_STREAM;
		break;
	case SLIM_PAGEINCL_TYPE_OBJECT:
		mask = SLIM_PAGESAVE_SAVE_NO_OBJECT;
		break;
	default:
		mask = SLIM_FLAG_NONE;
		break;
	}		

	if(arg->fFlag & mask)
		return SLIM_FOREACH_E_CONTINUE;

	err = TBrowserPageSaveInfo_SetContent(arg->fInfo, in_inclusion->fContent,
		arg->fFlag, incl_info, slim_false, arg->fMaking);
	if(err == SLIM_E_OK)
		arg->fCount++;
	return SLIM_FOREACH_E_CONTINUE;
}

static slim_int
TBrowserPane_MakeInclusionPageSaveInfo(TBrowserPane *self, TBrowserPageSaveInfo *out_info,
									   slim_int in_flag, slim_bool in_make)
{
	struct TSetInclContToPgSvInfoArg arg;

	SLIM_ASSERT(out_info != slim_nil);

	if (!self)
		return SLIM_E_GENERIC;

	if (!TBrowserPane_IsStarted(self)) {
		/* Skip this pane because the pane has not started. */
		return 0;
	}

	arg.fFlag = in_flag;
	arg.fCount = 0;
	arg.fInfo = out_info;
	arg.fMaking = in_make;
	arg.fInclInfo = BrowserPageSaveInfo_InclusionInfo(self, slim_true);

	TPageDepot_InclusionList_Foreach(TBrowserPane_PageDepot(self), slim_pix_nil, ForeachIncl_SetContentToPageSaveInfo, (slim_opaque)&arg);

	return arg.fCount;
}

#define TBrowserPageSaveInfo_CountInclusionItems(self, pane, flag) \
	TBrowserPane_MakeInclusionPageSaveInfo((pane), (self), (flag), slim_false)

#define TBrowserPageSaveInfo_MakeInclusionItems(self, pane, flag) \
	TBrowserPane_MakeInclusionPageSaveInfo((pane), (self), (flag), slim_true)

static slim_int
TBrowserPane_MakePageSaveInfo(TBrowserPane *self, TBrowserPageSaveInfo *out_info,
							  slim_int in_flag, slim_bool in_is_root_pane, slim_bool in_make)
{
	slim_int incl_info, err, idx;
	TCertList list;

	SLIM_ASSERT(out_info != slim_nil);

	if (!self)
		return SLIM_E_GENERIC;

	if (!TBrowserPane_IsStarted(self)) {
		/* Skip this pane because the pane has not started. */
		return 0;
	}

	incl_info = BrowserPageSaveInfo_InclusionInfo(self, slim_false);
	err = TBrowserPageSaveInfo_SetContent(
		out_info, self->fContent, in_flag, incl_info, in_is_root_pane, in_make);
	if (err == SLIM_E_INVAL) {
		return 0;
	} else if (err != SLIM_E_OK) {
		return err;
	}

	if (in_make) {
		list = TContent_CertList(self->fContent);
		if (list && (in_flag & SLIM_PAGESAVE_SAVE_CERTLIST)) {
			/* allocate cert list data for root sequre document */
			idx = out_info->fItems - 1;
			out_info->fItem[idx].fCertListData = TCertList_Serialize(list);
			if (out_info->fItem[idx].fCertListData == slim_nil)
				return SLIM_E_NOMEM;
			out_info->fItem[idx].fCertLength = slim_handle_size(out_info->fItem[idx].fCertListData);
		}
	}
	return 1;
}

#define TBrowserPageSaveInfo_CountPaneItem(self, pane, flag, is_root) \
	TBrowserPane_MakePageSaveInfo((pane), (self), (flag), (is_root), slim_false)

#define TBrowserPageSaveInfo_MakePaneItem(self, pane, flag, is_root) \
	TBrowserPane_MakePageSaveInfo((pane), (self), (flag), (is_root), slim_true)

static void
TBrowserPageSaveInfo_UpdateInclInfo(TBrowserPageSaveInfo *self, slim_int in_child_index, slim_int in_parent_index)
{
	slim_int incl_info;

	SLIM_ASSERT(in_child_index >= 0 && in_parent_index >= 0);
	if (in_child_index < 0 || in_parent_index < 0)
		return;

	incl_info = self->fItem[in_child_index].fInclusionInfo;
	self->fItem[in_parent_index].fInclusionInfo |= incl_info & SLIM_PAGESAVE_CTS_MASK;
}

slim_int
TBrowserPageSaveInfo_STD_DumpPane(TBrowserPageSaveInfo *self, TBrowserPane *in_pane, slim_int in_flag)
{
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	TPageSaveIndexStack *stack;
	slim_int dir, ret, panes = 0, num_pane = 0, num_incl = 0;
	slim_int cur_index, parent_index;

	SLIM_ASSERT(in_pane != slim_nil);

	if (!TBrowserPane_IsStarted(in_pane) || in_pane->fContent == slim_nil) {
		/*
		 * We can not restore current pane layout because the top pane has not
		 * started or doesn't have content.
		 */
		return SLIM_E_GENERIC;
	}

	TPageSaveItemPosInfo_Reset(&self->fCtx.fItemPosInfo);

	if ((in_flag & SLIM_PAGESAVE_SAVE_CHILD_PANES) == SLIM_PAGESAVE_SAVE_CHILD_PANES) {
		TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
		dir = SLIM_DOWN;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		while (!TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP)) {
			if (dir == SLIM_DOWN && pane->fContent) {
				ret = TBrowserPageSaveInfo_CountPaneItem(self, pane, in_flag, (pane == in_pane));
				if(ret < 0)
					return ret;
				panes++;
				num_pane += ret;
				ret = TBrowserPageSaveInfo_CountInclusionItems(self, pane, in_flag);
				if(ret < 0)
					return ret;
				num_incl += ret;
			}
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		}
	} else {
		ret = TBrowserPageSaveInfo_CountPaneItem(self, in_pane, in_flag, slim_true);
		if (ret < 0)
			return ret;
		num_pane = ret;
		ret = TBrowserPageSaveInfo_CountInclusionItems(self, in_pane, in_flag);
		if (ret < 0)
			return ret;
		num_incl = ret;
	}
	if(num_pane == 0)
		return SLIM_E_NOTFOUND;
	self->fItem = slim_memory_alloc(sizeof(TBrowserPageSaveItem)*(num_pane + num_incl));
	if (self->fItem == slim_nil)
		return	SLIM_E_NOMEM;
	slim_memset(self->fItem, 0, sizeof(TBrowserPageSaveItem)*(num_pane + num_incl)); /* test */

	/* just reference */
	self->fAllocated = slim_false;
	self->fItems = 0;

	/* save panes' fContent */
	stack = PageSaveIndexStack_New(panes);
	if (stack == slim_nil) {
		slim_memory_free(self->fItem);
		self->fItem = slim_nil;
		return SLIM_E_NOMEM;
	}
	if ((in_flag & SLIM_PAGESAVE_SAVE_CHILD_PANES) == SLIM_PAGESAVE_SAVE_CHILD_PANES) {
		TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
		dir = SLIM_DOWN;
		do {
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			if (pane->fContent) {
				if (dir == SLIM_DOWN) {
					TPageSaveIndexStack_Push(stack, self->fItems);
					ret = TBrowserPageSaveInfo_MakePaneItem(self, pane, in_flag, (pane == in_pane));
					if (ret < 0) {
						TPageSaveIndexStack_Delete(stack);
						return ret;
					}
				} else {
					cur_index = TPageSaveIndexStack_Pop(stack);
					parent_index = TPageSaveIndexStack_Peek(stack);
					if (parent_index >= 0)
						TBrowserPageSaveInfo_UpdateInclInfo(self, cur_index, parent_index);
				}
			}
		} while (!TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP));
	} else {
		ret = TBrowserPageSaveInfo_MakePaneItem(self, in_pane, in_flag, slim_true);
		if (ret < 0) {
			TPageSaveIndexStack_Delete(stack);
			return ret;
		}
	}
	TPageSaveIndexStack_Delete(stack);

	/* save panes' inclusions */
	if ((in_flag & SLIM_PAGESAVE_SAVE_CHILD_PANES) == SLIM_PAGESAVE_SAVE_CHILD_PANES) {
		if (num_incl > 0) {
			TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
			dir = SLIM_DOWN;
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			while (!TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP)) {
				if (dir == SLIM_DOWN && pane->fContent) {
					ret = TBrowserPageSaveInfo_MakeInclusionItems(self, pane, in_flag);
					if(ret < 0){
						return ret;
					}
				}
				TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			}
		}
	} else {
		if (num_incl > 0) {
			ret = TBrowserPageSaveInfo_MakeInclusionItems(self, in_pane, in_flag);
			if (ret < 0)
				return ret;
		}
	}
	SLIM_ASSERT(self->fItems <= (num_pane + num_incl));

	slim_time_currenttime(&self->fTime);

	return SLIM_E_OK;
}

slim_int
TBrowserPageSaveInfo_DumpPane(TBrowserPageSaveInfo *self, TBrowserPane *in_pane, slim_int in_flag)
{
	if(self->fClass && self->fClass->fDumpPane)
		return (*self->fClass->fDumpPane)(self, in_pane, in_flag);
	return TBrowserPageSaveInfo_STD_DumpPane(self, in_pane, in_flag);
}

slim_int
TBrowserPageSaveInfo_RestoreWindow(TBrowserPageSaveInfo *self, TBrowserWindow *in_window, slim_int in_flag)
{
	slim_int err;
	TPageSaveContentDataSrc datasrc;
	TPageSaveContent psvcont;
	TContent root_cont;

	if (!in_window->fRootPane)
		return SLIM_E_GENERIC;

	if(self->fItems <= 0 ||
	   (self->fClass && MIMEInfo_IDIsWML(self->fClass->fMIMEInfoClass, self->fItem[0].fContentType))){
		/* it is not allowed to read saved WML pages */
		return SLIM_E_GENERIC;
	}

	datasrc.uInfo = self;
	psvcont = PageSaveContent_New(&in_window->fApp->fPageSaveContentClass, SLIM_PGSVCONT_SRCTYPE_INFO, &datasrc);
	if(!psvcont)
		return SLIM_E_NOMEM;

	err = TMultiContent_OpenRootContent((TMultiContent)psvcont, &root_cont);
	TMultiContent_Close((TMultiContent)psvcont);
	if(err != SLIM_E_OK)
		return err;
	TBrowserPane_OpenNextContent(in_window->fRootPane, root_cont);
	return SLIM_E_OK;
}

slim_int
TBrowserPageSaveInfo_NotifyItem(TBrowserPageSaveInfo *self, TBrowserPageSaveItem *in_item)
{
	slim_int err = SLIM_E_OK;

#ifdef SLIM_CONFIG_DEBUG
	if (in_item) {
		if (in_item->fURL) {
			TPageSaveItemPosInfo *pos_info;
			slim_char *s, t[128];
			slim_date date;

			pos_info = &self->fCtx.fItemPosInfo;
			slim_time_regiondate(&in_item->fTime, &date);
			slim_time_format(t, 128, SLIM_T("%a, %d %b %Y %H:%M:%S %Z"), &date);
			s = in_item->fURL ? TURLString_Lock(in_item->fURL) : SLIM_T("(nil)");
			SLIM_DP(("URL: %s, len: %d, visit time: %s", s, in_item->fContentLength, t));
			if (in_item->fURL)
				TURLString_Unlock(in_item->fURL);
			if (self) {
				SLIM_DP(("file offset: %d - %d",
					TPageSaveItemPosInfo_StartPos(pos_info), TPageSaveItemPosInfo_EndPos(pos_info)));
			}
		} else {
			/* notify item has not URL, nop (MIME multipart message-part etc.) */
		}
	} else {
		/* notify all items are constructed */
	}
#endif

    SLIM_ASSERT(self);
	if (!self)
		return SLIM_E_GENERIC;

	if (self->fNotifyItemProc)
		err = (*self->fNotifyItemProc)(self, in_item);

	TPageSaveItemPosInfo_Reset(&self->fCtx.fItemPosInfo);
	return err;
}

slim_int
TBrowserPageSaveInfo_NotifyAliasURL(TBrowserPageSaveInfo *self, TURLString in_url,
									TURLString in_alias_url, slim_int in_alias_type)
{
	slim_int err = SLIM_E_OK;

	if (in_url == slim_nil || in_alias_url == slim_nil)
		return SLIM_E_GENERIC;

#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *s1, *s2;

		s1 = TURLString_Lock(in_url);
		s2 = TURLString_Lock(in_alias_url);
		SLIM_DP(("URL: %s, Alias URL: %s, alias type: %d", s1, s2, in_alias_type));
		TURLString_Unlock(in_alias_url);
		TURLString_Unlock(in_url);
	}
#endif

    SLIM_ASSERT(self);
	if (!self)
		return SLIM_E_GENERIC;

	if (self->fNotifyAliasProc)
		err = (*self->fNotifyAliasProc)(self, in_url, in_alias_url, in_alias_type);

	TPageSaveItemPosInfo_Reset(&self->fCtx.fItemPosInfo);
	return err;
}

slim_bool
TBrowserPageSaveInfo_SetFileName(TBrowserPageSaveInfo *self, slim_char *in_name, slim_int in_len)
{
    TFixedString old_name, new_name;

	SLIM_ASSERT(self);

	old_name = self->fFileName;
	if (in_name) {
		new_name = FixedString_NewSS(in_name, in_len);
		if (new_name == slim_nil)
			return slim_false;
		if (old_name != slim_nil && TFixedString_EqualFS(old_name, new_name)) {
			TFixedString_Delete(new_name);
			return slim_true;
		}
	} else {
		if (old_name == slim_nil)
			return slim_true;
		new_name = slim_nil;
	}

	if (self->fNotifyFileProc) {
		if (!(*self->fNotifyFileProc)(self, old_name, new_name)) {
			if (new_name != slim_nil) {
				TFixedString_Delete(new_name);
			}
			return slim_false;
		}
	}

	self->fFileName = new_name;
	if (old_name)
		TFixedString_Delete(old_name);
	return slim_true;
}

void
TBrowserPageSaveInfo_InitializeX(TBrowserPageSaveInfo *self, TBrowserPageSaveInfoClass *in_class)
{
	slim_memset(self, 0, sizeof(TBrowserPageSaveInfo));
	self->fClass = in_class;
	if (in_class == slim_nil) {
		TAliasURLDict_Initialize(&self->fAliasURLDict, slim_nil, slim_nil);
	} else {
		TAliasURLDict_Initialize(&self->fAliasURLDict, in_class->fURLSchemeInfoClass, in_class->fArena);
	}
	TPageSaveItemPosInfo_Reset(&self->fCtx.fItemPosInfo);
	TBrowserPageSaveInfo_SetSubType(self, SLIM_PAGESAVE_SUBTYPE_UNCERTAIN);
}

SLIM_API void
TBrowserPageSaveInfo_Initialize(TBrowserPageSaveInfo *self)
{
	TBrowserPageSaveInfo_InitializeX(self, slim_nil);
}

SLIM_API void
TBrowserPageSaveInfo_Finalize(TBrowserPageSaveInfo *self)
{
	slim_int i;

#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT
	if ( (self->fCtx.fFormat & SLIM_PAGESAVE_TYPE_MASK) == SLIM_PAGESAVE_TYPE_MHT &&
		self->fCtx.fCookie.fMHT != slim_nil ) {
		if (self->fCtx.fSerializeType == SLIM_PAGESAVE_SERIALIZE_TYPE_SERIALIZE) {
			TString_Delete((TString)self->fCtx.fCookie.fMHT);
			self->fCtx.fCookie.fMHT = slim_nil;
		} else if (self->fCtx.fSerializeType == SLIM_PAGESAVE_SERIALIZE_TYPE_DESERIALIZE) {
			TMimeContainerFactory_Delete((TMimeContainerFactory)self->fCtx.fCookie.fMHT);
			self->fCtx.fCookie.fMHT = slim_nil;
		}
	}
#endif

	if (self->fClass && self->fClass->fTidy)
		(*self->fClass->fTidy)(self);

	TAliasURLDict_Finalize(&self->fAliasURLDict);

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if (self->fVirusChecker)
		TVirusChecker_Delete(&self->fVirusChecker->fBase);
#endif

	if (self->fFileName)
		TBrowserPageSaveInfo_SetFileName(self, slim_nil, 0);

	if (self->fItem) {
		for (i = 0; i < self->fItems; i++)
			TBrowserPageSaveItem_Tidy(&self->fItem[i], self->fAllocated, slim_false);
		slim_memory_free(self->fItem);
	}
}

void
BrowserPageSaveInfo_Initialize(TBrowserPageSaveInfoClass *in_class, TDataArena *in_arena,
							   TURLSchemeInfoClass *in_schemecls, TMIMEInfoClass *in_mimecls)
{
	in_class->fURLSchemeInfoClass = in_schemecls;
	in_class->fMIMEInfoClass = in_mimecls;
	in_class->fArena = in_arena;
	in_class->fDumpPane = slim_nil;
	in_class->fTidy = slim_nil;
	in_class->fCheckContent = slim_nil;
}

#define SLIM_PAGESAVEINFO_GUESSLEN_MAX 4096

static slim_int
TBrowserPageSaveInfo_GuessCharSet(TBrowserPageSaveInfo *self, slim_int in_index, slim_int in_langset)
{
	TBrowserPageSaveItem *item;
	slim_byte *data;
	slim_int len, score, charset;
	slim_int scoreuni, charsetuni;

	/* Ugh!: use content determiner */

	item = &self->fItem[in_index];
	data = slim_vhandle_lock(item->fContent);
	len = SLIM_MIN(SLIM_PAGESAVEINFO_GUESSLEN_MAX, item->fContentLength);
	charset = CharSet_Guess(in_langset, data, len, slim_true, &score);
	charsetuni = CharSet_Guess(SLIM_I18N_LANGSET_UNIVERSAL, data, len, slim_true, &scoreuni);
	slim_vhandle_unlock(item->fContent);
	return scoreuni > score ? charsetuni : charset == SLIM_CHARSET_UNKNOWN ? LangSetInfo_GetDefaultCharSet(in_langset) : charset;
}

TString
TBrowserPageSaveInfo_GetRootContentString(TBrowserPageSaveInfo *self, slim_int in_to_charset)
{
	TBrowserPageSaveItem *item;
	slim_int charset;
	slim_bool ok;
	TString str;
	TStringFormatCookie format;

	item = &self->fItem[0];
	
	if (self->fClass && !MIMEInfo_IDIsText(self->fClass->fMIMEInfoClass, item->fContentType))
		return slim_nil;
	
	charset = TBrowserPageSaveInfo_GuessCharSet(self, 0, CharSetInfo_GetLangSet(in_to_charset));
	if(in_to_charset != SLIM_CHARSET_UNKNOWN && charset != SLIM_CHARSET_UNKNOWN){
		str = String_NewSS(slim_nil, item->fContentLength);
		if(!str)
			return slim_nil;
		TString_ContinueFormat(str, &format, 0);
		ok = TString_FormatConvertedSS(str, &format, slim_vhandle_lock(item->fContent),
			item->fContentLength, in_to_charset, charset, slim_nil);
		slim_vhandle_unlock(item->fContent);
		TString_EndFormat(str, &format);
		if(!ok){
			TString_Delete(str);
			return slim_nil;
		}
	}else{
		str = String_NewSS(slim_vhandle_lock(item->fContent), item->fContentLength);
		slim_vhandle_unlock(item->fContent);
	}
	return str;
}

TString
TBrowserPageSaveInfo_GetRootContentURL(TBrowserPageSaveInfo *self)
{
	TString str;
	TBrowserPageSaveItem *item;

	item = &self->fItem[0];
	str = String_NewSS(TURLString_Lock(item->fURL), TURLString_Length(item->fURL));
	TURLString_Unlock(item->fURL);
	return str;
}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
slim_int
TBrowserPageSaveInfo_InitializeWithVirusChecker(TBrowserPageSaveInfo *self, TVirusCheckerFactory *in_factory)
{
	slim_int err;
	TBrowserPageSaveInfo_Initialize(self);
	err = TVirusCheckerFactory_NewContentChecker(in_factory, &self->fVirusChecker);
	if(err == SLIM_VIRUSCHK_E_OBSOLETE_DB)
		return SLIM_PAGESAVEINFO_E_OBSOLETE_DB;
	return err;
}

static slim_int
TBrowserPageSaveInfo_CheckVirus(TBrowserPageSaveInfo *self)
{
	TBrowserPageSaveItem *item;
	slim_int err,charset;
	
	if(self->fItems < 1 || !self->fVirusChecker)
		return SLIM_E_OK;

	item = &self->fItem[0];

	charset = TBrowserPageSaveInfo_GuessCharSet(self, 0, SLIM_I18N_LANGSET_JAPANESE /* Ugh! */);
	if(charset < 0){
		charset = SLIM_CHARSET_US_ASCII;
	}
	TContentVirusChecker_SetMIMEType(self->fVirusChecker, item->fContentType);
	TContentVirusChecker_SetCharSet(self->fVirusChecker, charset);

	err = TContentVirusChecker_Analyze(self->fVirusChecker, slim_vhandle_lock(item->fContent), item->fContentLength, slim_true, slim_nil);
	slim_vhandle_unlock(item->fContent);

	return err;
}

TVirusCheckLog *
TBrowserPageSaveInfo_GetVirusCheckLog(TBrowserPageSaveInfo *self)
{
	TVirusCheckLog *log;
	slim_int err;

	if(!self->fVirusChecker)
		return slim_nil;

	err = TVirusChecker_NewLog(&self->fVirusChecker->fBase, &log);
	if(err != SLIM_E_OK)
		return slim_nil;
	return log;
}
#endif

/*
 * PageSaveContentReviver
 */

/* private */
static slim_int
PageSaveContentReviver_New(TMultiContentReviverClass *in_class, iTMultiContent *in_content, TMultiContentReviver *out_reviver)
{
	slim_int err, type;
	iTPageSaveContent *icont = (iTPageSaveContent *)in_content;
	TPageSaveContentDataSrc *src;
	
	type = TPageSaveContent_DataSrcType(in_content->fHandle);
	src = &icont->fDataSrc;
	err = PageSaveContentReviver_NewWithDataSrc((TPageSaveContentReviverClass *)in_class, type, src, out_reviver);
	return err;
}

static slim_bool
iTPageSaveContentReviver_Equal(iTMultiContentReviver *base, iTMultiContentReviver *in_another)
{
	iTPageSaveContentReviver *self = (iTPageSaveContentReviver *)base;
	iTPageSaveContentReviver *another = (iTPageSaveContentReviver *)in_another;
	slim_bool equal;

	switch(self->fType){
	case SLIM_PGSVCONT_SRCTYPE_DATAFEEDER:
		equal = (self->u.SPDF.fID == another->u.SPDF.fID &&
			 self->u.SPDF.fFeeder == another->u.SPDF.fFeeder);
		break;
	default:
		equal = slim_false;
		break;
	}
	return equal;
}

static slim_int
iTPageSaveContentReviver_Revive(iTMultiContentReviver *base, TMultiContent *out_content)
{
	iTPageSaveContentReviver *self = (iTPageSaveContentReviver *)base;
	TPageSaveContentDataSrc src;

	switch(self->fType){
	case SLIM_PGSVCONT_SRCTYPE_DATAFEEDER:
		src.uSPDF.fID = self->u.SPDF.fID;
		src.uSPDF.fFeeder = self->u.SPDF.fFeeder;
		break;
	default:
		return SLIM_E_INVAL;
	}

	*out_content = (TMultiContent)PageSaveContent_New((TPageSaveContentClass *)base->fClass->fMultiContentClass, self->fType, &src);
	if(!*out_content)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

/* public */
slim_int
PageSaveContentReviver_NewWithDataSrc(TPageSaveContentReviverClass *in_class, slim_int in_src_type, TPageSaveContentDataSrc *in_src, TMultiContentReviver *out_reviver)
{
	iTPageSaveContentReviver *irev;
	
	if (in_src_type != SLIM_PGSVCONT_SRCTYPE_DATAFEEDER)
		return SLIM_E_INVAL;
		
	*out_reviver = MultiContentReviver_New0(sizeof(*irev));
	if(!*out_reviver)
		return SLIM_E_NOMEM;
	irev = TMultiContentReviver_Lock(*out_reviver);
	iTMultiContentReviver_Init(&irev->fBase, &in_class->fBase);
	irev->fType = in_src_type;
	irev->u.SPDF.fID = in_src->uSPDF.fID;
	irev->u.SPDF.fFeeder = in_src->uSPDF.fFeeder;
	TMultiContentReviver_Unlock(*out_reviver);
	
	return SLIM_E_OK;
}

void
PageSaveContentReviver_Initialize(TPageSaveContentReviverClass *in_class, TPageSaveContentClass *in_psvcontcls)
{
	MultiContentReviver_Initialize(&in_class->fBase, &in_psvcontcls->fBase);
	in_class->fBase.fNew = PageSaveContentReviver_New;
	in_class->fBase.fEqual = iTPageSaveContentReviver_Equal;
	in_class->fBase.fRevive = iTPageSaveContentReviver_Revive;
}

/*
 * PageSaveContent
 */

/* private */
#define iTPageSaveContent_DataSrcType(self) ((self)->fFlag & SLIM_PGSVCONT_SRCTYPEMASK)
#define iTPageSaveContent_NeedToFreeInfo(self) (iTPageSaveContent_DataSrcType((self)) != SLIM_PGSVCONT_SRCTYPE_INFO)

static void
iTPageSaveContent_MoveDataToPendingSpec(iTPageSaveContent *self, slim_pix in_item_pix, slim_pix in_pend_pix)
{
	TMultiContentItem *item, *pend_item;
	iTContentSpec *item_spec, *pend_spec;

	item = iTMultiContent_LockItem(&self->fBase, in_item_pix);
	pend_item = iTMultiContent_LockItem(&self->fBase, in_pend_pix);

	item_spec = TContentSpec_Lock(item->fContentSpec);
	pend_spec = TContentSpec_Lock(pend_item->fContentSpec);

	pend_spec->fMethod = item_spec->fMethod;
	if(pend_spec->fURL)
		TURLString_Delete(pend_spec->fURL);
	pend_spec->fURL = URLString_NewUS(item_spec->fURL);
	if(pend_spec->fReferer){
		TURLString_Delete(pend_spec->fReferer);
		pend_spec->fReferer = slim_nil;
	}

	SLIM_ASSERT(pend_spec->fCoreSpec != slim_nil);
	SLIM_ASSERT(item_spec->fCoreSpec != slim_nil);

	TContentSpec_ChangeCoreSpec(pend_item->fContentSpec, TContentCoreSpec_Copy(item_spec->fCoreSpec));
	pend_spec->fFlag = (item_spec->fFlag | (pend_spec->fFlag & SLIM_CONTENT_BYMASK));

	if (TContentCoreSpec_CurrentLength(pend_spec->fCoreSpec) >= 0 && 
		TContentCoreSpec_CurrentLength(pend_spec->fCoreSpec) == TContentCoreSpec_ContentLength(pend_spec->fCoreSpec) &&
		(TContentCoreSpec_OriginLength(pend_spec->fCoreSpec) < 0 || 
		 TContentCoreSpec_ContentLength(pend_spec->fCoreSpec) == TContentCoreSpec_OriginLength(pend_spec->fCoreSpec))) {
		pend_spec->fFlag |= SLIM_CONTENT_DONE;
	}

	TContentSpec_Unlock(item->fContentSpec);
	TContentSpec_Unlock(pend_item->fContentSpec);

	TContentSpec_Disuse(item->fContentSpec);
	item->fContentSpec = slim_nil;

	iTMultiContent_UnlockItem(&self->fBase, in_item_pix);
	iTMultiContent_UnlockItem(&self->fBase, in_pend_pix);
}

static void
iTPageSaveContent_DeletePageSaveInfo(iTPageSaveContent *self)
{
	if(self->fInfo && iTPageSaveContent_NeedToFreeInfo(self)){
		TBrowserPageSaveInfo_Finalize(self->fInfo);
		slim_memory_free(self->fInfo);
	}
	self->fInfo = slim_nil;
}

static slim_int
iTPageSaveContent_ImportPageSaveInfo(iTPageSaveContent *self)
{
	slim_int i, err;
	slim_pix pix, pend_pix;
	TBrowserPageSaveItem *item;
	TPageSaveContentItem new_item;

	if(!self->fInfo)
		return SLIM_E_OK;

	switch(iTPageSaveContent_DataSrcType(self)){
	case SLIM_PGSVCONT_SRCTYPE_INFO:
		break;
	case SLIM_PGSVCONT_SRCTYPE_DATAFEEDER:
		if(self->fInfo->fCtx.fDone)
			break;
		err = TSavedPageDataFeeder_Feed(self->fDataSrc.uSPDF.fFeeder, self->fDataSrc.uSPDF.fID, self->fInfo);
		switch(err){
		case SLIM_E_OK:
		case SLIM_E_WOULDBLOCK:
		case SLIM_E_IOSLEEP:
			break;
		default:
			return err;
		}
		break;
	default:
		break;
	}

	err = SLIM_E_OK;
	for (i=self->fNextIndex; i < self->fInfo->fCtx.fCurItem; i++) {
		item = &self->fInfo->fItem[i];
		err = TBrowserPageSaveItem_NewContentSpec(item, self->fBase.fClass->fContentClass, &new_item.fBase.fContentSpec);
		if(err != SLIM_E_OK){
			break;
		}
		pix = iTMultiContent_AppendItem(&self->fBase, &new_item.fBase, sizeof(new_item));
		if(!pix){
			TContentSpec_Disuse(new_item.fBase.fContentSpec);
			err = SLIM_E_NOMEM;
			break;
		}
		pend_pix = iTMultiContent_FindPendingItemByURL(&self->fBase, slim_pix_nil, TContentSpec_URL(new_item.fBase.fContentSpec));
		if(!pend_pix && i == 0){
			pend_pix = iTMultiContent_PendingRootItem(&self->fBase);
		}
		if(pend_pix){
			iTPageSaveContent_MoveDataToPendingSpec(self, pix, pend_pix);
			iTMultiContent_MovePendingSpec(&self->fBase, pend_pix, pix);
		}
	}
	self->fNextIndex = i;

	if(self->fInfo->fCtx.fDone)
		iTPageSaveContent_DeletePageSaveInfo(self);

	return err;
}

/* protected */

slim_bool
iTPageSaveContent_AllowLoadFromExternal(iTPageSaveContent *iself, TContentRequest *in_req)
{
	if ((iself->fFlag & SLIM_PGSVCONT_FLAG_LOADASIS) != SLIM_PGSVCONT_FLAG_LOADASIS) {
		return slim_true;
	}

	if (in_req != slim_nil && /* for safety */
		(TContentRequest_By(in_req) & SLIM_CONTENT_BY_USER) == SLIM_CONTENT_BY_USER) {
		return slim_true;
	}

	return slim_false;
}

slim_int
iTPageSaveContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec)
{
	iTPageSaveContent *self;
	TPageSaveContentClass *ps_class;
	slim_pix pix;
	TPageSaveContentItem *item, pend_item;
	slim_int err;

	self = (iTPageSaveContent *)base;
	ps_class = (TPageSaveContentClass *)base->fClass;

	err = iTPageSaveContent_ImportPageSaveInfo(self);
	if(err != SLIM_E_OK)
		return err;

	if(!in_req){
		/* root content */
		pix = iTMultiContent_FirstItem(base);
	}else if(BrowserPageSaveInfo_URLHasObviousContent(TContentRequest_URL(in_req))){
		return SLIM_E_NOTFOUND;
	}else{
		pix = iTMultiContent_FindItemByURL(base, slim_pix_nil, TContentRequest_URL(in_req));
	}

	if(pix){
		/* found */
		item = iTMultiContent_LocateItem(base, pix);
		SLIM_ASSERT(item->fBase.fContentSpec != slim_nil);
		TContentSpec_Use(item->fBase.fContentSpec);
		*out_spec = item->fBase.fContentSpec;
		iTMultiContent_UnlocateItem(base, pix);
		if(in_req){
			/* Ugh!: By flag is not sharable */
			TContentSpec_SetFlag(*out_spec, SLIM_CONTENT_BYMASK, slim_false);
			TContentSpec_SetFlag(*out_spec, TContentRequest_By(in_req), slim_true);
		}
		return SLIM_E_OK;
	}

	if(self->fInfo && !self->fInfo->fCtx.fDone) {
		if(!in_req){
			/* pending root content */
			pix = iTMultiContent_AddPendingRootItem(base);
			if(!pix)
				return SLIM_E_NOMEM;
			item = iTMultiContent_LocateItem(base, pix);
			SLIM_ASSERT(item->fBase.fContentSpec != slim_nil);
			TContentSpec_Use(item->fBase.fContentSpec);
			*out_spec = item->fBase.fContentSpec;
			iTMultiContent_UnlocateItem(base, pix);
			return SLIM_E_OK;
		}

		/* pending item */
		pix = iTMultiContent_FindPendingItemByURL(base, slim_pix_nil, TContentRequest_URL(in_req));
		if(pix){
			item = iTMultiContent_LocateItem(base, pix);
			SLIM_ASSERT(item->fBase.fContentSpec != slim_nil);
			TContentSpec_Use(item->fBase.fContentSpec);
			*out_spec = item->fBase.fContentSpec;
			iTMultiContent_UnlocateItem(base, pix);
			err = SLIM_E_OK;
		}else{			
			err = iTMultiContent_NewPendingContentSpec(base, in_req, &pend_item.fBase.fContentSpec);
			if(err == SLIM_E_OK){
				pix = iTMultiContent_AppendPendingItem(base, &pend_item.fBase, sizeof(pend_item));
				if(!pix){
					TContentSpec_Disuse(pend_item.fBase.fContentSpec);
					err = SLIM_E_NOMEM;
				}else{
					TContentSpec_Use(pend_item.fBase.fContentSpec);
					*out_spec = pend_item.fBase.fContentSpec;
				}
			}
		}
		return err;
	}

	if(!in_req)
		return SLIM_E_GENERIC;

	SLIM_ASSERT(ps_class->fAllowLoadFromExternalProc != slim_nil);
	if ((*ps_class->fAllowLoadFromExternalProc)(self, in_req)) {
		/* use channel */
		return SLIM_E_NOTFOUND;
	}

	/* fake by null content */
	*out_spec = Content_NewNullContentSpec(base->fClass->fContentClass, in_req);
	if(!*out_spec)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
iTPageSaveContent_UpdateContentSpec(iTMultiContent *base, TContentSpec in_spec)
{
	iTPageSaveContent *self = (iTPageSaveContent *)base;
	slim_pix pix;
	slim_int err;

	err = iTPageSaveContent_ImportPageSaveInfo(self);
	if(err != SLIM_E_OK)
		return err;

	pix = iTMultiContent_FindItemBySpec(base, slim_pix_nil, in_spec);
	if(pix)
		return SLIM_E_OK;

	if(self->fInfo)
		return SLIM_E_WOULDBLOCK;
	return SLIM_E_NOTFOUND;
}

static slim_bool
iTPageSaveContent_Init(iTPageSaveContent *self, TPageSaveContent in_handle, TPageSaveContentClass *in_class, slim_int in_src_type, TPageSaveContentDataSrc *in_src)
{
	slim_bool ok;
	if(!iTMultiContent_Init(&self->fBase, (TMultiContent)in_handle, &in_class->fBase))
		return slim_false;

	self->fFlag = in_class->fDefaultFlag;
	self->fFlag |= (in_src_type & SLIM_PGSVCONT_SRCTYPEMASK);
	self->fDataSrc = *in_src;
	self->fNextIndex = 0;

	switch(iTPageSaveContent_DataSrcType(self)){
	case SLIM_PGSVCONT_SRCTYPE_INFO:
		self->fInfo = self->fDataSrc.uInfo;
		ok = (iTPageSaveContent_ImportPageSaveInfo(self) == SLIM_E_OK);
		break;
	case SLIM_PGSVCONT_SRCTYPE_DATAFEEDER:
		self->fInfo = slim_memory_alloc(sizeof(*self->fInfo));
		ok = (self->fInfo != slim_nil);
		if(ok)
			TBrowserPageSaveInfo_InitializeX(self->fInfo, in_class->fPageSaveInfoClass);
		break;
	default:
		ok = slim_false;
		break;
	}
	
	if(!ok){
		iTMultiContent_Tidy(&self->fBase);
		return slim_false;
	}
	return slim_true;
}

void
iTPageSaveContent_Tidy(iTMultiContent *base)
{
	iTPageSaveContent *self = (iTPageSaveContent *)base;
	iTPageSaveContent_DeletePageSaveInfo(self);
	iTMultiContent_Tidy(base);
}

/* public */
TPageSaveContent
PageSaveContent_New(TPageSaveContentClass *in_class, slim_int in_src_type, TPageSaveContentDataSrc *in_src)
{
	TPageSaveContent self;
	iTPageSaveContent *iself;
	slim_bool ok;

	self = (TPageSaveContent)MultiContent_New0(sizeof(*iself));
	if(!self)
		return slim_nil;

	iself = (iTPageSaveContent *)TMultiContent_Lock(self);
	ok = iTPageSaveContent_Init(iself, self, in_class, in_src_type, in_src);
	TMultiContent_Unlock(self);
	if(!ok){
		TMultiContent_Delete0(self);
		return slim_nil;
	}
	return self;
}

void
PageSaveContent_Initialize(TPageSaveContentClass *in_class, TBrowserPageSaveInfoClass *in_infocls,
						   TContentClass *in_contcls, TDataArena *in_arena,
						   TMultiContentChannelClass *in_channelcls)
{
	MultiContent_Initialize(&in_class->fBase, in_contcls, in_arena, in_channelcls);
	in_class->fBase.fClassID = SLIM_MULTICONT_CLSID_PAGESAVE;
	in_class->fBase.fTidy = iTPageSaveContent_Tidy;
	in_class->fBase.fNewContentSpec = iTPageSaveContent_NewContentSpec;
	in_class->fBase.fTidyItem = slim_nil;
	in_class->fBase.fUpdateContentSpec = iTPageSaveContent_UpdateContentSpec;
	PageSaveContentReviver_Initialize(&in_class->fReviverClass, in_class);
	in_class->fBase.fReviverClass = &in_class->fReviverClass.fBase;
	in_class->fPageSaveInfoClass = in_infocls;
	in_class->fDefaultFlag = SLIM_FLAG_NONE;
	in_class->fAllowLoadFromExternalProc = iTPageSaveContent_AllowLoadFromExternal;
}

void
PageSaveContent_Finalize(TPageSaveContentClass *in_class)
{
	MultiContent_Finalize(&in_class->fBase);
	PageSaveContentReviver_Finalize(&in_class->fReviverClass);
}

/*
 * TSavedPageDataFeeder
 */

slim_bool
TSavedPageDataFeeder_Initialize(TSavedPageDataFeeder *self, SavedPageDataFeeder_FeedProc in_feed, SavedPageDataFeeder_IsThereProc in_isthere, slim_opaque in_arg)
{
	if(!in_feed)
		return slim_false;
	self->fFeed = in_feed;
	self->fIsThere = in_isthere;
	self->fUserData = in_arg;
	return slim_true;
}

/*
 * Browser API
 */

SLIM_API void
TBrowser_InitializePageSaveInfo(TBrowser *self, TBrowserPageSaveInfo *in_info)
{
	TBrowserPageSaveInfo_InitializeX(in_info, &self->fPageSaveInfoClass);
}

SLIM_API void
TBrowser_FinalizePageSaveInfo(TBrowser *self, TBrowserPageSaveInfo *in_info)
{
	TBrowserPageSaveInfo_Finalize(in_info);
}

SLIM_API slim_int
TBrowser_PaneMakePageSaveInfo(TBrowser *self, TBrowserPane *in_pane, TBrowserPageSaveInfo *out_info, slim_int in_flag)
{
	TBrowserWindow *window;

	if (!in_pane)
		return SLIM_E_GENERIC;

	window = TBrowserPane_BrowserWindow(in_pane);
	if(TBrowserWindow_IsViewerMode(window))
		return SLIM_E_GENERIC;

	if(!out_info->fClass)
		out_info->fClass = &self->fPageSaveInfoClass;
	return TBrowserPageSaveInfo_DumpPane(out_info, in_pane, in_flag);
}

SLIM_API slim_int
TBrowser_WindowMakePageSaveInfo(TBrowser *self, TBrowserWindow *in_window, TBrowserPageSaveInfo *out_info, slim_int in_flag)
{
	slim_int flag;
	TBrowserPane *root_pane;

	if (!in_window)
		return SLIM_E_GENERIC;

	flag = (in_flag | SLIM_PAGESAVE_SAVE_CHILD_PANES);
	root_pane = TBrowserWindow_RootPane(in_window);
	return TBrowser_PaneMakePageSaveInfo(self, root_pane, out_info, flag);
}

SLIM_API slim_bool
TBrowser_WindowReadPageSaveInfo(TBrowser *self, TBrowserWindow *in_window, TBrowserPageSaveInfo *in_info)
{
	slim_int err;
	if (!in_window)
		return slim_false;

	if(TBrowserWindow_IsViewerMode(in_window))
		return slim_false;

	if(!in_info->fClass)
		in_info->fClass = &self->fPageSaveInfoClass;
	err = TBrowserPageSaveInfo_RestoreWindow(in_info, in_window, SLIM_FLAG_NONE);
	return (err == SLIM_E_OK);
}

SLIM_API slim_bool
TBrowser_WindowReadSavedPageByID(TBrowser *self, TBrowserWindow *in_window, TSavedPageDataID in_id)

{
	slim_int err;
	TPageSaveContentDataSrc datasrc;
	TPageSaveContent psvcont;
	TContent root_cont;

	if(TBrowserWindow_IsViewerMode(in_window))
		return slim_false;

	if(!self->fSavedPageDataFeeder)
		return slim_false;
	if(!TSavedPageDataFeeder_IsThere(self->fSavedPageDataFeeder, in_id))
		return slim_false;

	datasrc.uSPDF.fID = in_id;
	datasrc.uSPDF.fFeeder = self->fSavedPageDataFeeder;
	
	psvcont = PageSaveContent_New(&self->fPageSaveContentClass, SLIM_PGSVCONT_SRCTYPE_DATAFEEDER, &datasrc);
	if(!psvcont)
		return slim_false;

	err = TMultiContent_OpenRootContent((TMultiContent)psvcont, &root_cont);
	TMultiContent_Close((TMultiContent)psvcont);
	if(err != SLIM_E_OK)
		return slim_false;
	TBrowserPane_OpenNextContent(in_window->fRootPane, root_cont);
	return slim_true;
}

SLIM_API slim_int
TBrowser_WindowSavedPageType(TBrowser *self, TBrowserWindow *in_win)
{
	TContent cont;
	if(!in_win)
		return SLIM_BRWIN_SAVEDPAGETYPE_NONE;
	cont = in_win->fRootPane->fContent;
	if(!cont || !TContent_CheckMultiContentClassID(cont, SLIM_MULTICONT_CLSID_PAGESAVE))
		return SLIM_BRWIN_SAVEDPAGETYPE_NONE;

	if(TContent_By(cont) & (SLIM_CONTENT_BY_HISTORYBACK | SLIM_CONTENT_BY_HISTORYFORW))
		return SLIM_BRWIN_SAVEDPAGETYPE_ON_HISTORY;
	return SLIM_BRWIN_SAVEDPAGETYPE_LOADED;
}

SLIM_API void
TBrowser_WindowHistoryClearBySavedPageDataID(TBrowser *self, TBrowserWindow *in_window, TSavedPageDataID in_id)
{
	if(!self->fSavedPageDataFeeder || !in_window)
		return;
	TBrowserHistory_ClearBySavedPageDataID(&in_window->fHistory, in_id);
}

SLIM_API TSavedPageDataID
TBrowser_WindowSavedPageDataID(TBrowser *self, TBrowserWindow *in_win)
{
	TMultiContent mulcont;
	iTPageSaveContent *ipsvcont;
	TSavedPageDataID id;

	if(TBrowser_WindowSavedPageType(self, in_win) == SLIM_BRWIN_SAVEDPAGETYPE_NONE)
		return slim_nil;

	mulcont = TContent_MultiContent(in_win->fRootPane->fContent);
	ipsvcont = (iTPageSaveContent *)TMultiContent_Locate(mulcont);
	if(iTPageSaveContent_DataSrcType(ipsvcont) == SLIM_PGSVCONT_SRCTYPE_DATAFEEDER){
		id = ipsvcont->fDataSrc.uSPDF.fID;
	}else{
		id = slim_nil;
	}
	TMultiContent_Unlocate(mulcont);
	return id;
}

#endif /* SLIM_CONFIG_USE_PAGESAVE */
