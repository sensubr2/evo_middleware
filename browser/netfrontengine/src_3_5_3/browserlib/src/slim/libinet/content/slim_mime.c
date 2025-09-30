/*
	slim_mime.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/msfx.h>

static slim_pix
MIMEInfo_FindSuffixPix(TMIMEInfoClass *in_class, slim_char *in_suffix, slim_int in_suffix_len)
{
	TSuffixInfo *info;
	slim_pix suffix_pix;
	slim_bool found = slim_false;

	suffix_pix = TDataArena_FirstChild(in_class->fDataArena, in_class->fSuffixTree);
	while (suffix_pix != slim_pix_nil) {
		info = TDataArena_LocateItem(in_class->fDataArena, suffix_pix);
		if ((in_suffix && info->fSuffix && slim_ss_istreq_ss(in_suffix, in_suffix_len, info->fSuffix, info->fLength))
			|| (in_suffix == slim_nil && info->fSuffix == slim_nil))
			found = slim_true;
		TDataArena_UnlocateItem(in_class->fDataArena, suffix_pix);
		if (found)
			return suffix_pix;
		suffix_pix = TDataArena_NextItem(in_class->fDataArena, suffix_pix);
	}
	return slim_pix_nil;
}

static slim_pix
MIMEInfo_FindSuffixBindPixX(TMIMEInfoClass *in_class, slim_pix in_suffix_pix, slim_int in_bind_type)
{
	TSuffixBind *bind;
	slim_pix bind_pix;
	slim_bool found;

	bind_pix = TDataArena_FirstChild(in_class->fDataArena, in_suffix_pix);
	while (bind_pix != slim_pix_nil) {
		bind = TDataArena_LocateItem(in_class->fDataArena, bind_pix);
		found = (bind->fBindType == in_bind_type);
		TDataArena_UnlocateItem(in_class->fDataArena, bind_pix);
		if (found)
			return bind_pix;
		bind_pix = TDataArena_NextItem(in_class->fDataArena, bind_pix);
	}
	return slim_pix_nil;
}

static slim_pix
MIMEInfo_FindSuffixBindPix(TMIMEInfoClass *in_class, slim_char *in_s, slim_int in_len, slim_int in_bind_type)
{
	slim_pix pix;

	pix = MIMEInfo_FindSuffixPix(in_class, in_s, in_len);
	if (pix != slim_pix_nil)
		pix = MIMEInfo_FindSuffixBindPixX(in_class, pix, in_bind_type);
	return pix;
}

static slim_pix
MIMEInfo_FindPrimaryTypePix(TMIMEInfoClass *in_class, slim_char *in_primary_s, slim_int in_primary_len)
{
	TMIMEPrimaryTypeInfo *info;
	slim_pix primary_pix;
	slim_bool found;

	primary_pix = TDataArena_FirstChild(in_class->fDataArena, in_class->fMIMETypeTree);
	while (primary_pix != slim_pix_nil) {
		info = TDataArena_LocateItem(in_class->fDataArena, primary_pix);
		found = slim_ss_istreq_ss(info->fPrimaryType, info->fLength, in_primary_s, in_primary_len);
		TDataArena_UnlocateItem(in_class->fDataArena, primary_pix);
		if (found)
			return primary_pix;
		primary_pix = TDataArena_NextItem(in_class->fDataArena, primary_pix);
	}
	return slim_pix_nil;
}

static slim_pix
MIMEInfo_FindMIMETypePix(TMIMEInfoClass *in_class, slim_pix in_primary_pix, slim_char *in_s, slim_int in_len)
{
	TMIMETypeInfo *t_info;
	slim_pix mimetype_pix, found_pix;
	slim_bool found = slim_false;

	SLIM_PIX_UNINITIALIZE(found_pix);

	mimetype_pix = TDataArena_FirstChild(in_class->fDataArena, in_primary_pix);
	while (mimetype_pix != slim_pix_nil) {
		t_info = TDataArena_LocateItem(in_class->fDataArena, mimetype_pix);
		if ((in_s && t_info->fMIMEType && slim_ss_istreq_cs(in_s, in_len, t_info->fMIMEType))
			|| (in_s == slim_nil && t_info->fMIMEType == slim_nil)) {
			found = slim_true;
			if (t_info->fFlag & SLIM_MIMEINFO_FLAG_DEFAULT)
				found_pix = slim_pix_nil;
			else
				found_pix = mimetype_pix;
		}
		TDataArena_UnlocateItem(in_class->fDataArena, mimetype_pix);
		if (found)
			return found_pix;
		mimetype_pix = TDataArena_NextItem(in_class->fDataArena, mimetype_pix);
	}
	return slim_pix_nil;
}

static slim_pix
MIMEInfo_FindMIMETypePixBySS(TMIMEInfoClass *in_class, slim_char *in_s, slim_int in_len,
							 slim_bool in_use_wildcard)
{
	TMIMEPrimaryTypeInfo *info;
	slim_split_ss ss[2];
	slim_pix primary_pix, mimetype_pix;

	mimetype_pix = slim_pix_nil;
	primary_pix = in_class->fAnonPrimaryTypePix;
	if (in_s) {
		SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
		if (slim_splboth_char(ss, SLIM_C('/')))
			primary_pix = MIMEInfo_FindPrimaryTypePix(in_class, ss[1].s, ss[1].len);
	}

	if (primary_pix != slim_pix_nil) {
		mimetype_pix = MIMEInfo_FindMIMETypePix(in_class, primary_pix, in_s, in_len);
		if (in_use_wildcard && mimetype_pix == slim_pix_nil) {
			info = TDataArena_LocateItem(in_class->fDataArena, primary_pix);
			mimetype_pix = info->fDefaultMIMETypePix;
			TDataArena_UnlocateItem(in_class->fDataArena, primary_pix);
		}
	}
	if (in_use_wildcard && mimetype_pix == slim_pix_nil)
		mimetype_pix = in_class->fDefaultMIMETypePix;

	return mimetype_pix;
}

static slim_pix
MIMEInfo_FindMIMETypePixByID(TMIMEInfoClass *in_class, slim_int in_id)
{
	TMIMETypeInfo *t_info;
	slim_pix primary_pix, mimetype_pix;
	slim_bool found;

	primary_pix = TDataArena_FirstChild(in_class->fDataArena, in_class->fMIMETypeTree);
	while (primary_pix != slim_pix_nil) {
		mimetype_pix = TDataArena_FirstChild(in_class->fDataArena, primary_pix);
		while (mimetype_pix != slim_pix_nil) {
			t_info = TDataArena_LocateItem(in_class->fDataArena, mimetype_pix);
			found = (t_info->fMIMETypeID == in_id);
			TDataArena_UnlocateItem(in_class->fDataArena, mimetype_pix);
			if (found)
				return mimetype_pix;
			mimetype_pix = TDataArena_NextItem(in_class->fDataArena, mimetype_pix);
		}
		primary_pix = TDataArena_NextItem(in_class->fDataArena, primary_pix);
	}
	return slim_pix_nil;
}

static slim_pix
MIMEInfo_RegisterSuffix(TMIMEInfoClass *in_class, slim_char *in_suffix, slim_int in_suffix_len)
{
	TSuffixInfo *s_info;
	slim_pix pix;

	pix = TDataArena_NewItem(in_class->fDataArena, sizeof(TSuffixInfo));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	s_info = TDataArena_LocateItem(in_class->fDataArena, pix);	
	s_info->fSuffix = in_suffix;
	s_info->fLength = in_suffix_len;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	TDataArena_ChainChildLast(in_class->fDataArena, in_class->fSuffixTree, pix);
	return pix;
}

static slim_pix
MIMEInfo_BindSuffixAndMIMEType(TMIMEInfoClass *in_class, slim_char *in_suffix, slim_int in_suffix_len,
							   slim_pix in_suffix_pix, slim_int in_mime_id, slim_int in_bind_type)
{
	TSuffixBind *bind;
	slim_pix bind_pix;

	if (in_suffix_pix == slim_pix_nil) {
		in_suffix_pix = MIMEInfo_FindSuffixPix(in_class, in_suffix, in_suffix_len);
		if (in_suffix_pix == slim_pix_nil)
			return slim_pix_nil;
	}
	bind_pix = MIMEInfo_FindSuffixBindPixX(in_class, in_suffix_pix, in_bind_type);
	if (bind_pix == slim_pix_nil) {
		bind_pix = TDataArena_NewItem(in_class->fDataArena, sizeof(TSuffixBind));
		if (bind_pix == slim_pix_nil)
			return slim_pix_nil;
		TDataArena_ChainChildLast(in_class->fDataArena, in_suffix_pix, bind_pix);
	}
	bind = TDataArena_LocateItem(in_class->fDataArena, bind_pix);	
	bind->fBindType = in_bind_type;
	bind->fMIMETypeID = in_mime_id;
	TDataArena_UnlocateItem(in_class->fDataArena, bind_pix);
	return bind_pix;
}

static slim_pix
MIMEInfo_RegisterPrimaryType(TMIMEInfoClass *in_class, slim_char *in_primary_s, slim_int in_primary_len)
{
	TMIMEPrimaryTypeInfo *p_info;
	slim_pix pix;

	pix = TDataArena_NewItem(in_class->fDataArena, sizeof(TMIMEPrimaryTypeInfo));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	p_info = TDataArena_LocateItem(in_class->fDataArena, pix);
	p_info->fPrimaryType = in_primary_s;
	p_info->fLength = in_primary_len;
	p_info->fDefaultMIMETypePix = slim_pix_nil;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	TDataArena_ChainChildLast(in_class->fDataArena, in_class->fMIMETypeTree, pix);
	return pix;
}

static slim_pix
MIMEInfo_RegisterMIMEType(TMIMEInfoClass *in_class, slim_pix in_primary_pix, slim_char *in_type,
						  slim_int in_flag, slim_bool in_prepend, slim_bool in_is_default,
						  slim_int *inout_type_id)
{
	TMIMETypeInfo *t_info;
	TMIMEPrimaryTypeInfo *p_info;
	slim_pix pix;

	pix = TDataArena_NewItem(in_class->fDataArena, sizeof(TMIMETypeInfo));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	t_info = TDataArena_LocateItem(in_class->fDataArena, pix);
	if (*inout_type_id == SLIM_MIME_UNKNOWN) {
		SLIM_ASSERT(in_class->fNextAllocID > SLIM_MIME_USER_EXTEND_ID_END);
		*inout_type_id = in_class->fNextAllocID++;
	}
	t_info->fFlag = in_flag;
	t_info->fMIMETypeID = *inout_type_id;
	t_info->fMIMEType = in_type;
	TDataArena_UnlocateItem(in_class->fDataArena, pix);
	if (in_prepend)
		TDataArena_ChainChildFirst(in_class->fDataArena, in_primary_pix, pix);
	else
		TDataArena_ChainChildLast(in_class->fDataArena, in_primary_pix, pix);
	if (in_is_default) {
		p_info = TDataArena_LocateItem(in_class->fDataArena, in_primary_pix);
		p_info->fDefaultMIMETypePix = pix;
		TDataArena_UnlocateItem(in_class->fDataArena, in_primary_pix);
	}
	return pix;
}

/* API */

slim_bool
MIMEInfo_Initialize(TMIMEInfoClass *in_class, TDataArena *in_arena)
{
	slim_pix pix;
	slim_int id, i;

	slim_memset(in_class, 0, sizeof(TMIMEInfoClass));

	pix = TDataArena_NewItem(in_arena, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	in_class->fMIMETypeTree = pix;

	pix = TDataArena_NewItem(in_arena, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	in_class->fSuffixTree = pix;

	in_class->fDataArena = in_arena;
	in_class->fNextAllocID = SLIM_MIME_USER_EXTEND_ID_END + 1;

	pix = MIMEInfo_RegisterPrimaryType(in_class, SLIM_TKNAM_MIME____, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	in_class->fAnonPrimaryTypePix = pix;
	id = SLIM_MIME_DEFAULT_DEFAULT;
	pix = MIMEInfo_RegisterMIMEType(in_class, pix, SLIM_TKNAM_MIME____, SLIM_FLAG_NONE, slim_false, slim_true, &id);
	if (pix == slim_pix_nil)
		goto error_exit;
	in_class->fDefaultMIMETypePix = pix;

	for (++id; id < SLIM_MIMES; id++) {
		if (MIMEInfo_RegisterX(in_class, MIMEInfo_GetItemName(id), slim_nil,
			id, MIMEInfo_GetItem(id)->fFlag, slim_false) == SLIM_MIME_UNKNOWN)
			goto error_exit;
	}

	for (i = 0; i < SLIM_TOKEN_MSFX_ENUMS; i++) {
		pix = MIMEInfo_RegisterSuffix(in_class, MIMESuffix_GetItemName(i), MIMESuffix_GetItemNameLen(i));
		if (pix != slim_pix_nil) {
			pix = MIMEInfo_BindSuffixAndMIMEType(in_class, slim_nil, 0,
					pix, MIMESuffix_GetItem(i)->fMIMETypeID, SLIM_MIMEINFO_BINDTYPE_DEFAULT);
		}
		if (pix == slim_pix_nil)
			goto error_exit;
	}

	return slim_true;

error_exit:
	if (in_class->fSuffixTree) {
		TDataArena_RemoveItem(in_arena, in_class->fSuffixTree);
		in_class->fSuffixTree = slim_pix_nil;
	}
	if (in_class->fMIMETypeTree) {
		TDataArena_RemoveItem(in_arena, in_class->fMIMETypeTree);
		in_class->fMIMETypeTree = slim_pix_nil;
	}

	return slim_false;
}

void
MIMEInfo_Finalize(TMIMEInfoClass *in_class)
{
	if (in_class->fSuffixTree)
		TDataArena_RemoveItem(in_class->fDataArena, in_class->fSuffixTree);
	if (in_class->fMIMETypeTree)
		TDataArena_RemoveItem(in_class->fDataArena, in_class->fMIMETypeTree);
	slim_memset(in_class, 0, sizeof(TMIMEInfoClass));
}

SLIM_API slim_int
MIMEInfo_RegisterX(TMIMEInfoClass *in_class, slim_char *in_mimetype, slim_char *in_suffixes,
				   slim_int in_id, slim_int in_flag, slim_bool in_override)
{
	slim_split_ss ss[2];
	slim_pix primary_pix, mimetype_pix;
	slim_bool wildcard = slim_false;

	primary_pix = in_class->fAnonPrimaryTypePix;
	if (in_mimetype) {
		SLIM_SPLIT_SS_SET(ss[0], in_mimetype, slim_strlen(in_mimetype));
		if (slim_splboth_char(ss, SLIM_C('/'))) {
			primary_pix = MIMEInfo_FindPrimaryTypePix(in_class, ss[1].s, ss[1].len);
			if (primary_pix == slim_pix_nil) {
				primary_pix = MIMEInfo_RegisterPrimaryType(in_class, ss[1].s, ss[1].len);
				if (primary_pix == slim_pix_nil)
					return SLIM_MIME_UNKNOWN;
			}
			wildcard = (ss[0].len == 1 && ss[0].s[0] == SLIM_C('*'));
		}
	}

	mimetype_pix = MIMEInfo_RegisterMIMEType(in_class, primary_pix, in_mimetype, in_flag, in_override, wildcard, &in_id);
	if (mimetype_pix == slim_pix_nil)
		return SLIM_MIME_UNKNOWN;

	if (in_suffixes)
		MIMEInfo_BindSuffix(in_class, in_suffixes, in_id);

	return in_id;
}

SLIM_API slim_bool
MIMEInfo_BindSuffix(TMIMEInfoClass *in_class, slim_char *in_suffixes, slim_int in_id)
{
	slim_split_ss ss[2];
	slim_pix suffix_pix, bind_pix;
	slim_bool cont = slim_true;

	SLIM_SPLIT_SS_SET(ss[0], in_suffixes, slim_strlen(in_suffixes));
	while (cont) {
		slim_ss_zapwhite(&ss[0].s, &ss[0].len);
		cont = slim_splbefore_delim_ctype(ss, SLIM_CLIB_CTYPE_WHITE);
		if (ss[1].len > 0) {
			suffix_pix = MIMEInfo_FindSuffixPix(in_class, ss[1].s, ss[1].len);
			if (suffix_pix == slim_pix_nil) {
				suffix_pix = MIMEInfo_RegisterSuffix(in_class, ss[1].s, ss[1].len);
				if (suffix_pix == slim_pix_nil)
					return slim_false;
			}
			bind_pix = MIMEInfo_BindSuffixAndMIMEType(in_class, slim_nil, 0,
				suffix_pix, in_id, SLIM_MIMEINFO_BINDTYPE_DEFAULT);
			if (bind_pix == slim_pix_nil)
				return slim_false;
		}
	}
	return slim_true;
}

SLIM_API slim_int
MIMEInfo_IDFindByX(TMIMEInfoClass *in_class, slim_char *in_s, slim_int in_id_or_len, slim_int in_type)
{
	TMIMETypeInfo *t_info;
	TSuffixBind *bind;
	slim_pix pix;
	slim_int id = SLIM_MIME_UNKNOWN;

	switch (in_type & SLIM_MIMEINFO_FINDFLAG_BYMASK) {
	case SLIM_MIMEINFO_FINDFLAG_BY_SUFFIX:
		pix = MIMEInfo_FindSuffixBindPix(in_class, in_s, in_id_or_len, (in_type & SLIM_MIMEINFO_BINDMASK));
		if (pix != slim_pix_nil) {
			bind = TDataArena_LocateItem(in_class->fDataArena, pix);
			id = bind->fMIMETypeID;
			TDataArena_UnlocateItem(in_class->fDataArena, pix);
#if 0
		} else {
			TMIMESuffix *sfx;
			slim_int i;
			for (i = 0; i < SLIM_TOKEN_MSFX_ENUMS; i++) {
				sfx = MIMESuffix_GetItem(i);
				if (slim_ss_istreq_ss(in_s, in_id_or_len, sfx->fBase.fName, sfx->fBase.fLength)) {
					id = sfx->fBase.fID;
					break;
				}
			}
#endif
		}
		break;
	case SLIM_MIMEINFO_FINDFLAG_BY_SS:
		pix = MIMEInfo_FindMIMETypePixBySS(in_class, in_s, in_id_or_len, (in_type & SLIM_MIMEINFO_FINDFLAG_WILDCARD));
		if (pix != slim_pix_nil) {
			t_info = TDataArena_LocateItem(in_class->fDataArena, pix);
			id = t_info->fMIMETypeID;
			TDataArena_UnlocateItem(in_class->fDataArena, pix);
#if 0
		} else {
			TMIMEInfo *info;
			info = MIMEInfo_FindSS(in_s, in_id_or_len);
			if (info)
				id = info->fBase.fID;
#endif
		}
		break;
	case SLIM_MIMEINFO_FINDFLAG_BY_ID:
		id = in_id_or_len;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return id;
}

SLIM_API slim_char *
MIMEInfo_IDToCS(TMIMEInfoClass *in_class, slim_int in_id)
{
	TMIMETypeInfo *t_info;
	slim_pix mimetype_pix;
	slim_char *s;

	if (in_id >= 0 && in_id < SLIM_MIMES)
		return MIMEInfo_GetItemName(in_id);

	mimetype_pix = MIMEInfo_FindMIMETypePixByID(in_class, in_id);
	if (mimetype_pix == slim_pix_nil)
		mimetype_pix = in_class->fDefaultMIMETypePix;

	t_info = TDataArena_LocateItem(in_class->fDataArena, mimetype_pix);
	s = t_info->fMIMEType;
	TDataArena_UnlocateItem(in_class->fDataArena, mimetype_pix);
	return s;
}

slim_bool
MIMEInfo_SSIsX(TMIMEInfoClass *in_class, slim_char *in_s, slim_int in_len, slim_int in_mask)
{
	TMIMETypeInfo *t_info;
	slim_pix mimetype_pix;
	slim_bool match;

	mimetype_pix = MIMEInfo_FindMIMETypePixBySS(in_class, in_s, in_len, slim_false);
	if (mimetype_pix != slim_pix_nil) {
		t_info = TDataArena_LocateItem(in_class->fDataArena, mimetype_pix);
		match = (t_info->fFlag & in_mask);
		TDataArena_UnlocateItem(in_class->fDataArena, mimetype_pix);
		return match;
	} else {
#if 0
		TMIMEInfo *info;
		info = MIMEInfo_FindSS(in_s, in_len);
		if (info)
			return (info->fFlag & in_mask);
#endif
		return slim_false;
	}
}

slim_bool
MIMEInfo_IDIsX(TMIMEInfoClass *in_class, slim_int in_mime_type, slim_int in_mask)
{
	TMIMETypeInfo *t_info;
	slim_pix mimetype_pix;
	slim_bool match;

	if (in_mime_type >= 0 && in_mime_type < SLIM_MIMES)
		return (MIMEInfo_GetItem(in_mime_type)->fFlag & in_mask);

	mimetype_pix = MIMEInfo_FindMIMETypePixByID(in_class, in_mime_type);
	if (mimetype_pix == slim_pix_nil)
		return slim_false;
	t_info = TDataArena_LocateItem(in_class->fDataArena, mimetype_pix);
	match = (t_info->fFlag & in_mask);
	TDataArena_UnlocateItem(in_class->fDataArena, mimetype_pix);
	return match;
}

/*
	MIMEInfo_Guess() guesses MIME type of (in_content, in_content_len).
	According to the usage of the contents (specified by in_flag), different heuristics is used to determine MIME type.
*/

static slim_int 
MIMEInfo_GuessText_KnownMIMEType(slim_split_ss *in_ss)
{
	if(slim_ss_iprefix_ss(in_ss->s, in_ss->len, SLIM_SS("html")) || slim_ss_iprefix_ss(in_ss->s, in_ss->len, SLIM_SS("body")))
		return SLIM_MIME_TEXT_HTML;
	
	if(slim_ss_iprefix_ss(in_ss->s, in_ss->len, SLIM_SS("wml")))
		return SLIM_MIME_TEXT_WML;
	return SLIM_MIME_UNKNOWN;
}

slim_int
MIMEInfo_GuessText(slim_byte *in_data, slim_int in_len)
{
	slim_split_ss ss[2];
	slim_bool xml = slim_false;
	slim_int mimetype = SLIM_MIME_UNCERTAIN;
	SLIM_SPLIT_SS_SET(ss[0], in_data, in_len);

	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	if(slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("<?xml")) && slim_iswhite(ss[0].s[5])){
		xml = slim_true;
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, 5);
	}
	while(ss[0].len > 0){
		if(!slim_splafter_char(ss, SLIM_C('<')))
			return SLIM_MIME_UNCERTAIN;
		if(slim_isalpha(ss[0].s[0])){
			mimetype = MIMEInfo_GuessText_KnownMIMEType(&ss[0]);
			if(mimetype == SLIM_MIME_UNKNOWN)
				mimetype = SLIM_MIME_UNCERTAIN;
		}else if(slim_ss_prefix_ss(ss[0].s, ss[0].len, SLIM_SS("!DOCTYPE")) && slim_iswhite(ss[0].s[8])){
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 8);
			slim_ss_skipwhite(&ss[0].s, &ss[0].len);
			mimetype = MIMEInfo_GuessText_KnownMIMEType(&ss[0]);
			if(mimetype == SLIM_MIME_UNKNOWN && xml)
				mimetype = SLIM_MIME_TEXT_XML;
		}
		if(mimetype == SLIM_MIME_TEXT_HTML && xml)
			mimetype = SLIM_MIME_APPLICATION_XHTML;
		if(mimetype != SLIM_MIME_UNCERTAIN)
			return mimetype;
	}
	return SLIM_MIME_UNCERTAIN;
}


slim_int
MIMEInfo_GuessBinary(slim_byte *in_data, slim_int in_len)
{
	slim_int i;

	if (in_len < 9)
		return SLIM_MIME_UNCERTAIN;

	if (slim_memcmp(in_data, SLIM_T("GIF89a"), 6) == 0
	    || slim_memcmp(in_data, SLIM_T("GIF87a"), 6) == 0)
		return SLIM_MIME_IMAGE_GIF;
	if (slim_memcmp(in_data, SLIM_T("\377\330\377"), 3) == 0
	    && (in_data[3] & 0xF0) >= 0xC0)
		return SLIM_MIME_IMAGE_JPEG;
	if (slim_memcmp(in_data, SLIM_T("\211PNG\015\012\032\012"), 8) == 0)
		return SLIM_MIME_IMAGE_PNG;
	if (slim_memcmp(in_data, SLIM_T("BM"), 2) == 0)
		return SLIM_MIME_IMAGE_BMP;
	if (slim_memcmp(in_data, SLIM_T("\212MNG\015\012\032\012"), 8) == 0)
		return SLIM_MIME_VIDEO_X_MNG;
	if (slim_memcmp(in_data, SLIM_T("\000\000\001"), 3) == 0
		&& (in_data[3] == 0xBA || in_data[3] == 0xB3))
		return SLIM_MIME_VIDEO_MPEG;
	if (slim_memcmp(in_data, SLIM_T("/* XPM */"), 9) == 0)
		return SLIM_MIME_IMAGE_X_XPIXMAP;
	if (slim_memcmp(in_data, SLIM_T("\000\000\001\000"), 4) == 0)
		return SLIM_MIME_IMAGE_X_ICON;

	if (slim_memcmp(in_data, SLIM_T("FWS"), 3) == 0)
		return SLIM_MIME_APPLICATION_X_SHOCKWAVE_FLASH;
	if (slim_memcmp(in_data, SLIM_T(".RMF"), 4) == 0)
		return SLIM_MIME_AUDIO_X_PN_REALAUDIO;
	if (slim_memcmp(in_data, SLIM_T("%PDF-"), 5) == 0)
		return SLIM_MIME_APPLICATION_PDF;

	if (slim_memcmp(in_data, SLIM_T("\037\213"), 2) == 0)
		return SLIM_MIME_APPLICATION_X_GZIP;
	if (slim_memcmp(in_data, SLIM_T("PK\003\004"), 4) == 0)
		return SLIM_MIME_APPLICATION_ZIP;

	if (in_len < 16)
		return SLIM_MIME_UNCERTAIN;

	/* QuickTime format has these top-level atom types.
	   ftyp moov mdat free junk pnot skip wide pict */
	for (i = 0; i < 36; i += 4) {
		SLIM_ROM SLIM_PRIVATE slim_char * SLIM_ROM data = SLIM_T("ftypmoovmdatfreejunkpnotskipwidepict");
		if (slim_memcmp(in_data + 4, (slim_byte *)data + i, 4) == 0) {
			if (i == 0) {
				/* Check major_brand */
				if (slim_memcmp(in_data + 8, SLIM_T("qt  "), 4) == 0)
					return SLIM_MIME_VIDEO_QUICKTIME;
				else
					break; /* probably MP4 or 3GPP video */
			} else {
				return SLIM_MIME_VIDEO_QUICKTIME;
			}
		}
	}

	if (slim_memcmp(in_data, SLIM_T("\060\046\262\165\216\146\317\021\246\331\000\252\000\142\316\154"), 16) == 0)
		return SLIM_MIME_VIDEO_X_MS_ASF;

	return SLIM_MIME_UNKNOWN;
}

slim_int
MIMEInfo_Guess(void *in_content, slim_int in_content_len, slim_int in_flag, slim_int in_type)
{
	slim_int mime, len;
	slim_char *s;

	switch (in_flag & SLIM_CONTENT_ASMASK){
	case SLIM_CONTENT_ASIMAGE:
		mime = MIMEInfo_GuessBinary(in_content, in_content_len);
		if (mime != SLIM_MIME_UNCERTAIN)
			return mime;
		break;
	default:
		if (in_type >= 0){
			if (in_type >= SLIM_MIMES) {
				/* user defined mimetype */
				return in_type;
			}
			s = MIMEInfo_GetItemName(in_type);
			len = MIMEInfo_GetItemNameLen(in_type);
			if (slim_ss_iprefix_ss(s, len, SLIM_SS("text/")))
				return in_type;
			if (slim_ss_iprefix_ss(s, len, SLIM_SS("image/"))){
				mime = MIMEInfo_GuessBinary(in_content, in_content_len);
				if (mime != SLIM_MIME_UNCERTAIN && mime != SLIM_MIME_UNKNOWN)
					return mime;
			}
		}else{
			mime = MIMEInfo_GuessText(in_content, in_content_len);
			if (mime != SLIM_MIME_UNCERTAIN)
				return mime;
			mime = MIMEInfo_GuessBinary(in_content, in_content_len);
			if (mime != SLIM_MIME_UNCERTAIN)
				return mime;
		}
		break;
	}
	if (in_type >= 0)
		return in_type;
	return SLIM_MIME_UNKNOWN;
}

slim_bool
MIMEInfo_ReadContentTypeHeader(TMIMEInfoClass *in_class, slim_char *in_s, slim_int in_len, 
							   slim_int *out_content_type, slim_int *out_charset)
{
	slim_char *t;
	slim_int tlen;
	slim_split_ss ss[3];
	slim_bool semicolon;
	TCharSetInfo *charset_info;

	if (in_len == 0)
		return slim_false;
	t = in_s; tlen = in_len;
	slim_ss_zapwhite(&t, &tlen);
	SLIM_SPLIT_SS_SET(ss[0], t, tlen);
	semicolon = slim_splboth_char(ss, ';');
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	if(out_content_type)
		*out_content_type = MIMEInfo_IDFindSS(in_class, ss[1].s, ss[1].len);
	if(!out_charset)
		return slim_true;
	if (semicolon){
		while (slim_spltoken_delim(ss, SLIM_T(";"))){
			if (slim_spltoken_delim(&ss[1], SLIM_T(" ="))){
				if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("charset"))){
					if (slim_spltoken_delim(&ss[1], SLIM_T(" ="))){
						charset_info = CharSetInfo_Find(ss[2].s, ss[2].len);
						if (charset_info){
							if(out_charset)
								*out_charset = charset_info->fBase.fID;
							return slim_true;
						}
					}
				}
			}
		}
	}
	if(out_charset)
		*out_charset = SLIM_CHARSET_UNKNOWN;
	return slim_true;
}
