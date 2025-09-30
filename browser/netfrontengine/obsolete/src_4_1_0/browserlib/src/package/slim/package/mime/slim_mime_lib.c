/*
	slim_mime_lib.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/mime/libmime.h>

#define TEST 1


/* protorypes */

/* TMIMEHeader */
slim_bool TMIMEHeader_CmpName(TMIMEHeader *self, slim_char *in_name, slim_int in_len);

/* TMIMEBody */
slim_bool TMIMEBody_Initialize(TMIMEBody *body, slim_int in_charset);


/* MIMETree */
#define TMIMETree_LocatePart(tree,part) (TMIMEPart*)TTree_LocateItem((tree),(part))
#define TMIMETree_UnlocatePart(tree,part) TTree_UnlocateItem((tree),(part))

/* SpecID */
slim_char* SpecID_GetName(slim_short in_reg, slim_short in_idx, slim_int *out_len);

#ifndef MIMETREE_DUMMYITEM_SIZE /* in byte */
#define MIMETREE_DUMMYITEM_SIZE (1)
#endif

slim_pix
TMIMETree_NewPart(TMIMETree *self)
{
	TMIMEPart *part;
	slim_pix new_part, dummy_header_root;
	
	SLIM_ASSERT(self);
	
	dummy_header_root = TMIMETree_NewItem(self, MIMETREE_DUMMYITEM_SIZE);
	if (dummy_header_root == slim_pix_nil)
		return slim_pix_nil;
	new_part = TMIMETree_ZeroNewItem(self, sizeof(TMIMEPart));
	if (new_part == slim_pix_nil) {
		TMIMETree_Remove(self, dummy_header_root);
		return slim_pix_nil;
	}
	part = TMIMETree_LocatePart(self, new_part);
	TMIMEPart_SetHeader(part, dummy_header_root);
	TMIMETree_UnlocatePart(self, new_part);
	
	return new_part;
}

void
TMIMETree_AddHeaderToPart(TMIMETree *self, slim_pix in_part, slim_pix in_header)
{
	TMIMEPart *part;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	TMIMETree_ChainChildLast(self, TMIMEPart_Header(part), in_header);
	TMIMETree_UnlocatePart(self, in_part);
}

void
TMIMETree_SetBodyToPart(TMIMETree *self, slim_pix in_part, slim_pix in_body)
{
	TMIMEPart *part;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	SLIM_ASSERT(in_body != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	TMIMEPart_SetBody(part, in_body);
	TMIMETree_UnlocatePart(self, in_part);
}

slim_pix
TMIMETree_FindHeaderWithSpecID(TMIMETree *self, slim_pix in_parent, slim_short in_reg, slim_short in_id)
{
	TMIMEHeader *header;
	slim_pix res, current, next;
	slim_short reg, id;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_parent != slim_pix_nil);
	
	if (in_parent == slim_pix_nil) {
		SLIM_DP(("TMIMETree_FindHeader : given pix is nil..."));
		return slim_pix_nil;
	}
	for (res = slim_pix_nil, current = TMIMETree_FirstChild(self, in_parent);
	res == slim_pix_nil && current != slim_pix_nil; current = next) {
		next = TMIMETree_Next(self, current);
		header = TMIMETree_LocateHeader(self, current);
		if (TMIMEHeader_NameType(header) == SLIM_MIMEFRAGMENT_TYPE_SPECID) {
			TMIMEHeader_NameSpecID(header, &reg, &id);
			if (reg == in_reg && id == in_id)
				res = current;
		}
		TMIMETree_UnlocateHeader(self, current);
	}
#if 0				/*def SLIM_CONFIG_DEBUG*/
	if (!res) SLIM_DP(("TMIMETree_FindHeaderWithSpecID : no such element [%d,%d]",in_reg, in_id));
#endif
	return res;
}

slim_pix
TMIMETree_FindHeader(TMIMETree *self, slim_pix in_parent, slim_char *in_name, slim_int in_len)
{
	TMIMEHeader *header;
	slim_pix res, current, next;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_parent != slim_pix_nil);
	SLIM_ASSERT(in_name);
	
	if (in_parent == slim_pix_nil) {
		SLIM_DP(("TMIMETree_FindHeader : given pix is nil..."));
		return slim_pix_nil;
	}
	for (res = slim_pix_nil, current = TMIMETree_FirstChild(self, in_parent);
	res == slim_pix_nil && current != slim_pix_nil; current = next) {
		next = TMIMETree_Next(self, current);
		header = TMIMETree_LocateHeader(self, current);
		if (TMIMEHeader_CmpName(header, in_name, in_len)) res = current;
		TMIMETree_UnlocateHeader(self, current);
	}
#if 0				/*def SLIM_CONFIG_DEBUG*/
	if (!res)
		SLIM_DP(("TMIMETree_FindHeader : no such element named [%s]",in_name));
#endif
	return res;
}

slim_pix
TMIMETree_FindHeaderBySpecID(TMIMETree *self, slim_pix in_parent, slim_short in_reg, slim_short in_idx)
{
	slim_char *name;
	slim_int len;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_parent != slim_pix_nil);
	
	name = SpecID_GetName(in_reg, in_idx, &len);
	return (!name) ? slim_pix_nil : TMIMETree_FindHeader(self, in_parent, name, len);
}

slim_pix
TMIMETree_HeaderByPart(TMIMETree *self, slim_pix in_part, slim_char *in_name, slim_int in_len)
{
	TMIMEPart *part;
	slim_pix res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	SLIM_ASSERT(in_name);
	
	part = TMIMETree_LocatePart(self, in_part);
	res = TMIMETree_FindHeader(self, TMIMEPart_Header(part), in_name, in_len);
	TMIMETree_UnlocatePart(self, in_part);
	return res;
}

slim_pix
TMIMETree_HeaderByPartID(TMIMETree *self, slim_pix in_part, slim_short in_reg, slim_short in_idx)
{
	TMIMEPart *part;
	slim_pix res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	res = TMIMETree_FindHeaderBySpecID(self, TMIMEPart_Header(part), in_reg, in_idx);
	TMIMETree_UnlocatePart(self, in_part);
	return res;
}

slim_pix
TMIMETree_NewBody(TMIMETree *self)
{
	SLIM_ASSERT(self);
	
	return TMIMETree_ZeroNewItem(self, sizeof(TMIMEBody));
	
#if 0
	if (new_body == slim_pix_nil) return slim_pix_nil;
	body = TMIMETree_LockBody(self, new_body);
	TMIMEBody_SetCharset(body, in_charset); ans = slim_true;
	ans = TMIMEBody_Initialize(body, in_charset);
	TMIMETree_UnlockBody(self, new_body);
	
	if (ans) return new_body;
	
	TMIMETree_Remove(self, new_body);
	return slim_pix_nil;
#endif
}


void*
TMIMETree_RefHeaderByPix(TMIMETree *self, slim_pix in_header, slim_int in_src, slim_bool in_lock, slim_int *out_len, slim_int *out_charset)
{
	TMIMEHeader *header;
	void *res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	header = TMIMETree_LocateHeader(self, in_header);
	SLIM_ASSERT(header);
	res = TMIMEHeader_Ref(header, in_src, in_lock, out_len, out_charset);
	TMIMETree_UnlocateHeader(self, in_header);
	return res;
}

void
TMIMETree_UnrefHeaderByPix(TMIMETree *self, slim_pix in_header, slim_int in_src, slim_bool in_lock)
{
	TMIMEHeader *header;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	header = TMIMETree_LocateHeader(self, in_header);
	SLIM_ASSERT(header);
	TMIMEHeader_Unref(header, in_src, in_lock);
	TMIMETree_UnlocateHeader(self, in_header);
}

#if 0
TString
TMIMETree_HeaderValueString(TMIMETree *self, slim_pix in_header)
{
	TMIMEHeader *header;
	TString str;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	header = TMIMETree_LocateHeader(self, in_header);
	str = TMIMEHeader_ValueString(header);
	TMIMETree_UnlocateHeader(self, in_header);
	return str;
}
#endif

slim_pix
TMIMETree_ParamByPartSS(TMIMETree *self, slim_pix in_part, slim_char *in_header, slim_int in_hlen, slim_char *in_param, slim_int in_plen)
{
	slim_pix header_pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	SLIM_ASSERT(in_header);
	SLIM_ASSERT(in_hlen > 0);
	SLIM_ASSERT(in_param);
	SLIM_ASSERT(in_plen > 0);
	
	header_pix = TMIMETree_HeaderByPart(self, in_part, in_header, in_hlen);
	return (header_pix == slim_pix_nil) ? slim_pix_nil : TMIMETree_ParamByHeader(self, header_pix, in_param, in_plen);
}

slim_pix
TMIMETree_ParamByPartIS(TMIMETree *self, slim_pix in_part, slim_short in_hreg, slim_short in_hidx, slim_char *in_param, slim_int in_plen)
{
	slim_pix header_pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_param);
	SLIM_ASSERT(in_plen > 0);
	
	header_pix = TMIMETree_HeaderByPartID(self, in_part, in_hreg, in_hidx);
	return (header_pix == slim_pix_nil) ? slim_pix_nil : TMIMETree_ParamByHeader(self, header_pix, in_param, in_plen);
}

slim_pix
TMIMETree_ParamByPartII(TMIMETree *self, slim_pix in_part, slim_short in_hreg, slim_short in_hidx, slim_short in_preg, slim_short in_pidx)
{
	slim_pix header_pix;
	
	SLIM_ASSERT(self);
	
	header_pix = TMIMETree_HeaderByPartID(self, in_part, in_hreg, in_hidx);
	return (header_pix == slim_pix_nil) ? slim_pix_nil : TMIMETree_ParamByHeaderID(self, header_pix, in_preg, in_pidx);
}

slim_bool
TMIMETree_SpecIDByHeader(TMIMETree *self, slim_pix in_header, slim_int in_src, slim_short *out_reg, slim_short *out_idx)
{
	TMIMEHeader *header;
	slim_bool ans = slim_false;
	slim_char *ptr;
	slim_int len;
	slim_short idx;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	header = TMIMETree_LocateHeader(self, in_header);
	switch (in_src) {
	case SLIM_MIMEHEADER_SRC_NAME:
		switch (TMIMEHeader_NameType(header)) {
		case SLIM_MIMEFRAGMENT_TYPE_PTR:
		case SLIM_MIMEFRAGMENT_TYPE_STREAM:
		case SLIM_MIMEFRAGMENT_TYPE_REFERENCE:
		case SLIM_MIMEFRAGMENT_TYPE_DIGESTED:
		case SLIM_MIMEFRAGMENT_TYPE_VHANDLE:
		case SLIM_MIMEFRAGMENT_TYPE_STRING:
			ptr = TMIMEHeader_LocateName(header, &len);
			if (len > 0) {
				TMIMEHeaderInfo *info;
				info = MIMEHeaderInfo_FindSS(ptr, len);
				SET_VAL(out_reg, SLIM_MIMEFRAG_REG_MIMEHEADER);
				SET_VAL(out_idx, info->fBase.fID);
				ans = slim_true;
			}
			TMIMEHeader_UnlocateName(header);
			break;
		case SLIM_MIMEFRAGMENT_TYPE_SPECID:
			TMIMEHeader_NameSpecID(header, out_reg, out_idx);
			ans = slim_true;
			break;
		}
		break;
	case SLIM_MIMEHEADER_SRC_VALUE:
		switch (TMIMEHeader_NameType(header)) {
		case SLIM_MIMEFRAGMENT_TYPE_PTR:
		case SLIM_MIMEFRAGMENT_TYPE_STREAM:
		case SLIM_MIMEFRAGMENT_TYPE_REFERENCE:
		case SLIM_MIMEFRAGMENT_TYPE_DIGESTED:
		case SLIM_MIMEFRAGMENT_TYPE_VHANDLE:
		case SLIM_MIMEFRAGMENT_TYPE_STRING:
			if (!TMIMETree_SpecIDByHeader(self, in_header, SLIM_MIMEHEADER_SRC_NAME, slim_nil, &idx))
				break;
			ptr = TMIMEHeader_LocateValue(header, &len, slim_nil);
			if (len > 0) {
				TToken *info = slim_nil;
				switch (idx) {
				case SLIM_TKID_MIMHDR_Content_Transfer_Encoding:
					info = (TToken *)MIMEEncoding_FindSS(ptr, len);
					break;
				case SLIM_TKID_MIMHDR_Content_Disposition:
					info = (TToken *)MIMEDisposition_FindSS(ptr, len);
					break;
				default:
					SLIM_ASSERT(0);
					break;
				}
				if (info) {
					ans = slim_true;
					SET_VAL(out_reg, idx);
					SET_VAL(out_idx, info->fID);
				}
			}
			TMIMEHeader_UnlocateValue(header);
			break;
		case SLIM_MIMEFRAGMENT_TYPE_SPECID:
			TMIMEHeader_ValueSpecID(header, out_reg, out_idx);
			ans = slim_true;
			break;
		}
		break;
	}
	TMIMETree_UnlocateHeader(self, in_header);
	return ans;
}

slim_short
TMIMETree_ContentTypeByPart(TMIMETree *self, slim_pix in_part)
{
	slim_pix ctype_pix;
	slim_short reg, idx;
	
	ctype_pix = TMIMETree_HeaderByPartID(self, in_part,
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_Content_Type);
	if (ctype_pix == slim_pix_nil) return -1;
	if (!TMIMETree_ValueIDByHeader(self, ctype_pix, &reg, &idx)) return -1;
	if (reg != SLIM_MIMEFRAG_REG_MIMETYPE) return -1;
	return idx;
}

slim_short
TMIMETree_CharsetByPart(TMIMETree *self, slim_pix in_part)
{
	slim_pix chset_pix;
	slim_short reg, idx;
    
	chset_pix = TMIMETree_ParamByPartII(self, in_part,
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_Content_Type,
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_charset);
	if (chset_pix == slim_pix_nil) return -1;
	if (!TMIMETree_ValueIDByParam(self, chset_pix, &reg, &idx)) return -1;
	if (reg != SLIM_MIMEFRAG_REG_CHARSET) return -1;
	return idx;
}

slim_short
TMIMETree_TransferEncodingByPart(TMIMETree *self, slim_pix in_part)
{
	slim_pix codec_pix;
	slim_short reg, idx;
    
	codec_pix = TMIMETree_HeaderByPartID(self, in_part,
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_Content_Transfer_Encoding);
	if (codec_pix == slim_pix_nil) return -1;
	if (!TMIMETree_ValueIDByHeader(self, codec_pix, &reg, &idx)) return -1;
	if (reg != SLIM_MIMEFRAG_REG_CODEC) return -1;
	return idx;
}

static slim_pix
TMIMETree_FindBoundaryPix(TMIMETree *self, slim_pix in_part)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	return TMIMETree_ParamByPartII(self, in_part,
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_Content_Type,
		SLIM_MIMEFRAG_REG_MIMEHEADER, SLIM_TKID_MIMHDR_boundary);
}


void*
TMIMETree_RefBoundaryByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock, slim_int *out_len)
{
	slim_pix bound_pix;
	
	bound_pix = TMIMETree_FindBoundaryPix(self, in_part);
	if (bound_pix == slim_pix_nil) return slim_nil;
	
	return TMIMETree_RefHeaderByPix(self, bound_pix, SLIM_MIMEHEADER_SRC_VALUE, in_lock, out_len, slim_nil);
}

void
TMIMETree_UnrefBoundaryByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock)
{
	slim_pix bound_pix;
	
	bound_pix = TMIMETree_FindBoundaryPix(self, in_part);
	if (bound_pix != slim_pix_nil)
		TMIMETree_UnrefHeaderByPix(self, bound_pix, SLIM_MIMEHEADER_SRC_VALUE, in_lock);
}

void
TMIMETree_FinalizeHeaderRec(TMIMETree *self, slim_pix in_header)
{
	slim_pix current, next;
	TMIMEHeader *header;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header != slim_pix_nil);
	
	for (current = TMIMETree_FirstChild(self, in_header); current != slim_pix_nil; current = next) {
		next = TMIMETree_Next(self, current);
		TMIMETree_FinalizeHeaderRec(self, current);
	}
	/* finalize myself */
	header = TMIMETree_LocateHeader(self, in_header);
	TMIMEHeader_Finalize(header);
	TMIMETree_UnlocateHeader(self, in_header);
}

void
TMIMETree_FinalizeHeaders(TMIMETree *self, slim_pix in_header_root)
{
	slim_pix current, next;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_header_root);
	
	for (current = TMIMETree_FirstChild(self, in_header_root); current != slim_pix_nil; current = next) {
		next = TMIMETree_Next(self, current);
		TMIMETree_FinalizeHeaderRec(self, current);
	}
	TMIMETree_Remove(self, in_header_root);
}

void
TMIMETree_FinalizePartRec(TMIMETree *self, slim_pix in_part)
{
	TMIMEPart *part;
	TMIMEBody *body;
	slim_pix current, next, header_pix, body_pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	for (current = TMIMETree_FirstChild(self, in_part); current != slim_pix_nil; current = next) {
		next = TMIMETree_Next(self, current);
		TMIMETree_FinalizePartRec(self, current);
	}
	/* finalize myself */
	part = TMIMETree_LocatePart(self, in_part);
	SLIM_ASSERT(part);
	header_pix = TMIMEPart_Header(part); body_pix = TMIMEPart_Body(part);
	TMIMETree_FinalizeHeaders(self, header_pix);
	if (body_pix != slim_pix_nil) {
		body = TMIMETree_LocateBody(self, body_pix);
		TMIMEBody_Finalize(body);
		TMIMETree_UnlocateBody(self, body_pix);
		TMIMETree_Remove(self, body_pix);
	}
	TMIMEPart_Finalize(part);
	TMIMETree_UnlocatePart(self, in_part);
}

void
TMIMETree_FinalizeParts(TMIMETree *self, slim_pix in_root)
{
	slim_pix current, next;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_root != slim_pix_nil);
	
	for (current = TMIMETree_FirstChild(self, in_root); current != slim_pix_nil; current = next) {
		next = TMIMETree_Next(self, current);
		TMIMETree_FinalizePartRec(self, current);
	}
	TMIMETree_Remove(self, in_root);
}

slim_pix
TMIMETree_FirstHeaderByPart(TMIMETree *self, slim_pix in_part)
{
	slim_pix res;
	TMIMEPart *part;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part);
	
	part = TMIMETree_LocatePart(self, in_part);
	SLIM_ASSERT(part);
	res = TMIMETree_FirstChild(self, TMIMEPart_Header(part));
	TMIMETree_UnlocatePart(self, in_part);
	
	return res;
}

slim_pix
TMIMETree_BodyByPart(TMIMETree *self, slim_pix in_part)
{
	TMIMEPart *part;
	slim_pix res = slim_pix_nil;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	res = TMIMEPart_Body(part);
	TMIMETree_UnlocatePart(self, in_part);
	return res;
}

SLIM_API void*
TMIMETree_RefBodyByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock, slim_int *out_len, slim_int *out_charset, slim_int *out_codec)
{
	TMIMEPart *part;
	TMIMEBody *body;
	slim_pix body_pix;
	void *res = slim_nil; 
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	SLIM_ASSERT(part);
	body_pix = TMIMEPart_Body(part);
	if (body_pix == slim_pix_nil) {
		SLIM_DP(("TMIMETree_RefBodyByPart : the body of %08x is EMPTY.", in_part));
		goto final;
	}
	body = TMIMETree_LocateBody(self, body_pix);
	SLIM_ASSERT(body);
	SET_VAL(out_charset, TMIMEBody_Charset(body));
	res = TMIMEBody_Ref(body, in_lock, out_len, out_charset, out_codec);
	SLIM_ASSERT(res);
	TMIMETree_UnlocateBody(self, body_pix);
final:
	TMIMETree_UnlocatePart(self, in_part);
	return res;
}

SLIM_API void
TMIMETree_UnrefBodyByPart(TMIMETree *self, slim_pix in_part, slim_bool in_lock)
{
	TMIMEPart *part;
	TMIMEBody *body;
	slim_pix body_pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	SLIM_ASSERT(part);
	body_pix = TMIMEPart_Body(part);
	if (body_pix == slim_pix_nil) {
		SLIM_DP(("TMIMETree_RefBodyByPart : the body of %08x is EMPTY.", in_part));
		goto final;
	}
	body = TMIMETree_LocateBody(self, body_pix);
	SLIM_ASSERT(body);
	TMIMEBody_Unref(body, in_lock);
	TMIMETree_UnlocateBody(self, body_pix);
final:
	TMIMETree_UnlocatePart(self, in_part);
}

slim_int
TMIMETree_CountItem(TMIMETree *self, slim_pix in_pix, slim_bool in_rec)
{
	slim_int res = 0;
	slim_pix current;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_pix != slim_pix_nil);
	
	if (in_rec) {
		for (current = TMIMETree_FirstChild(self, in_pix); current; ++res) {
			res += TMIMETree_CountItem(self, current, slim_true);
			current = TMIMETree_Next(self, current);
		}
	} else {
		for (current = TMIMETree_FirstChild(self, in_pix); current; ++res)
			current = TMIMETree_Next(self, current);
	}
	return res;
}

static slim_pix
TMIMETree_DummyHeaderByPart(TMIMETree *self, slim_pix in_part)
{
	TMIMEPart *part;
	slim_pix res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	part = TMIMETree_LocatePart(self, in_part);
	SLIM_ASSERT(part);
	res = TMIMEPart_Header(part);
	TMIMETree_UnlocatePart(self, in_part);
	return res;
}

#if 0
slim_short
TMIMETree_InheritCharset(TMIMETree *self, slim_pix in_part)
{
	slim_pix cur, parent, dummy_root;
	slim_short res = -1;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_part != slim_pix_nil);
	
	dummy_root = in_part;
	while (1) {
		parent = TMIMETree_Parent(self, dummy_root);
		if (parent == slim_pix_nil) break;
		dummy_root = parent;
	}
	for (cur = in_part; cur != dummy_root && res == -1; cur = TMIMETree_Parent(self, cur)) {
		res = TMIMETree_CharsetByPart(self, cur);
	}
	return res;
}
#endif


/* class */
SLIM_API slim_bool
MIMEData_Initialize(TMIMEDataClass *classe)
{
	slim_bool ans;
	SLIM_ASSERT(classe);
	
	slim_memset(classe, 0, sizeof(TMIMEDataClass));
	ans = TMIMETree_Initialize(MIMEData_MIMETree(classe));
	return ans;
}

SLIM_API void
MIMEData_Finalize(TMIMEDataClass *classe)
{
	SLIM_ASSERT(classe);
	TMIMETree_Finalize(MIMEData_MIMETree(classe));
}


/* MIME Digest */
static slim_bool
TMIMEDigest_Initialize(TMIMEDigest *self)
{
	slim_vhandle v;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(!TMIMEDigest_String(self));
	
	v = slim_vhandle_alloc(0);
	if (!v) return slim_false;
	TMIMEDigest_SetString(self, v);
	TMIMEDigest_SetLength(self, 0);
	return slim_true;
}

static void
TMIMEDigest_Finalize(TMIMEDigest *self)
{
	slim_vhandle v;
	
	SLIM_ASSERT(self);
	
	v = TMIMEDigest_String(self);
	if (v)
		slim_vhandle_free(v);
	
	slim_memset(self, 0, sizeof(TMIMEDigest)); /* for safe */
}

slim_byte*
TMIMEDigest_Ref(TMIMEDigest *self, slim_bool in_lock, slim_int *out_len)
{
	slim_byte *res = slim_nil;
	slim_vhandle v;
	
	SLIM_ASSERT(self);
	
	v = TMIMEDigest_String(self);
	if (!v) return slim_nil;
	
	if (in_lock) {
		res = slim_vhandle_lock(v);
	} else {
		res = slim_vhandle_locate(v);
	}
	if (res) SET_VAL(out_len, TMIMEDigest_Length(self));
	return res;
}

void
TMIMEDigest_Unref(TMIMEDigest *self, slim_bool in_lock)
{
	slim_vhandle v;
	
	SLIM_ASSERT(self);
    
	v = TMIMEDigest_String(self);
	if (!v) return;
	
	if (in_lock) {
		slim_vhandle_unlock(v);
	} else {
		slim_vhandle_unlocate(v);
	}
}

slim_byte*
TMIMEDigest_EnlargeBuf(TMIMEDigest *self, slim_bool in_lock, slim_int in_len, slim_int *out_off)
{				/* return with ref in_lock */
	slim_byte *res;
	slim_int last_len;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_len >= 0);
	
	last_len = TMIMEDigest_Length(self);
	if (!slim_vhandle_realloc(TMIMEDigest_String(self), last_len+in_len)) return slim_nil;
	
	res = TMIMEDigest_Ref(self, in_lock, slim_nil);
	if (!res) return slim_nil;
    
	TMIMEDigest_EnlargeLength(self, in_len);
	SET_VAL(out_off, last_len);
	return res+last_len;
}

slim_int
TMIMEDigest_Append(TMIMEDigest *self, slim_byte *in_src, slim_int in_len)
{				/* returns appended offset if successed, failes if negative done. */
	slim_byte *res;
	slim_int offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_len >= 0);
	
	res = TMIMEDigest_EnlargeBuf(self, slim_false, in_len, &offset);
	if (!res) return -1;
	if (in_src) slim_memcpy(res, in_src, in_len);
	TMIMEDigest_Unref(self, slim_false);
	return offset;
}


/* MIME Data */
static slim_bool TMIMEData_Initialize(TMIMEData self, TMIMEDataClass *classe, slim_pix in_pix);
static slim_bool iTMIMEData_InitDigest(iTMIMEData *self);

SLIM_API TMIMEData
MIMEData_New(TMIMEDataClass *classe)
{
	slim_handle obj;
	slim_pix dummy_root;
	
	SLIM_ASSERT(classe);
	
	obj = slim_handle_zeroalloc(sizeof(iTMIMEData));
	dummy_root = TMIMETree_NewItem(MIMEData_MIMETree(classe), sizeof(TMIMEPart)); /* dummy root */
	if (!obj || dummy_root == slim_pix_nil) {
		if (obj) slim_handle_free(obj);
		if (dummy_root != slim_pix_nil) TMIMETree_Remove(MIMEData_MIMETree(classe), dummy_root);
		return slim_nil;
	}
	if (!TMIMEData_Initialize((TMIMEData)obj, classe, dummy_root)) {
		TMIMEData_Delete((TMIMEData)obj);
		return slim_nil;
	}
	return (TMIMEData)obj;
}

static slim_bool
TMIMEData_Initialize(TMIMEData self, TMIMEDataClass *classe, slim_pix in_pix)
{
	iTMIMEData *iself;
	slim_bool ans = slim_false;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(classe);
	
	iself = TMIMEData_Lock(self);
	iTMIMEData_SetClass(iself, classe);
	iTMIMEData_SetData(iself, in_pix);
	ans = iTMIMEData_InitDigest(iself);
	TMIMEData_Unlock(self);
	return ans;
}

void
iTMIMEData_Finalize(iTMIMEData *iself)
{
	TTree *tree;
	slim_pix root_pix;
	
	root_pix = iTMIMEData_Data(iself);
	if (root_pix) {		/* finalize all elements treed from it */
		tree = MIMEData_MIMETree(iTMIMEData_Class(iself));
		TMIMETree_FinalizeParts(tree, root_pix);
	}
	if (iTMIMEData_DigestString(iself)) TMIMEDigest_Finalize(iTMIMEData_Digest(iself));
	slim_memset(iself, 0, sizeof(iTMIMEData));
}

SLIM_API void
TMIMEData_Delete(TMIMEData self)
{
	iTMIMEData *iself;
	
	SLIM_ASSERT(self);
	
	/* do finalize */
	iself = TMIMEData_Locate(self);
	iTMIMEData_Finalize(iself);
	TMIMEData_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

static TMIMEDataClass*
TMIMEData_Class(TMIMEData self)
{
	TMIMEDataClass *res;
	iTMIMEData *iself;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	res = iTMIMEData_Class(iself);
	TMIMEData_Unlocate(self);
	return res;
}

slim_pix
TMIMEData_Data(TMIMEData self)
{
	slim_pix res;
	iTMIMEData *iself;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	res = iTMIMEData_Data(iself);
	TMIMEData_Unlocate(self);
	return res;
}

/*
* set reffering buffer.
* it treated as PTR in TMIMEFragmentData.
*/
void
TMIMEData_Expand(TMIMEData self, slim_byte *in_data, slim_int in_len, slim_bool in_eof)
{
	iTMIMEData *iself;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	
	iself = TMIMEData_Locate(self);
	iTMIMEData_SetMIMESrcPtr(iself, in_data, in_len);
	iTMIMEData_SetEOF(iself, in_eof);
	TMIMEData_Unlocate(self);
}

static slim_bool
iTMIMEData_InitDigest(iTMIMEData *self)
{
	SLIM_ASSERT(self);
	return TMIMEDigest_Initialize(iTMIMEData_Digest(self));
}

/*
* returns appended offset if succeeded.
*/
slim_int
TMIMEData_AppendDigest(TMIMEData self, slim_byte *in_src, slim_int in_len)
{
	iTMIMEData *iself;
	slim_int res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_src);
	
	iself = TMIMEData_Lock(self);
	res = TMIMEDigest_Append(iTMIMEData_Digest(iself), in_src, in_len);
	TMIMEData_Unlock(self);
	return res;
}

slim_byte*
TMIMEData_EnlargeDigest(TMIMEData self, slim_bool in_lock, slim_int in_len, slim_int *out_off)
{
	iTMIMEData *iself;
	slim_byte *res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_len >= 0);
	
	iself = TMIMEData_Lock(self);
	res = TMIMEDigest_EnlargeBuf(iTMIMEData_Digest(iself), in_lock, in_len, out_off);
	TMIMEData_Unlock(self);
	return res;
}

void*
TMIMEData_RefDigest(TMIMEData self, slim_bool in_lock, slim_int *out_len)
{
	iTMIMEData *iself;
	void *res;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	res = TMIMEDigest_Ref(iTMIMEData_Digest(iself), in_lock, out_len);
	TMIMEData_Unlocate(self);
	return res;
}

void
TMIMEData_UnrefDigest(TMIMEData self, slim_bool in_lock)
{
	iTMIMEData *iself;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	TMIMEDigest_Unref(iTMIMEData_Digest(iself), in_lock);
	TMIMEData_Unlocate(self);
}

slim_byte*
TMIMEData_DigestBase(TMIMEData self)
{
	iTMIMEData *iself;
	slim_byte *base;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	base = TMIMEDigest_Ref(iTMIMEData_Digest(iself), slim_false, slim_nil);
	if (base) TMIMEDigest_Unref(iTMIMEData_Digest(iself), slim_false);
	TMIMEData_Unlocate(self);
	return base;
}

void*
TMIMEData_RefMIMESrc(TMIMEData self, slim_bool in_lock, slim_int *out_len, slim_bool *out_eof)
{
	iTMIMEData *iself;
	void *res;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	res = iTMIMEData_RefMIMESrc(iself, in_lock, out_len);
	if (res) SET_VAL(out_eof, iTMIMEData_HasEOF(iself));
	TMIMEData_Unlocate(self);
	return res;
}

void
TMIMEData_UnrefMIMESrc(TMIMEData self, slim_bool in_lock)
{
	iTMIMEData *iself;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	iTMIMEData_UnrefMIMESrc(iself, in_lock);
	TMIMEData_Unlocate(self);
}

slim_bool
TMIMEData_HasEOF(TMIMEData self)
{
	iTMIMEData *iself;
	slim_bool ans;
	
	SLIM_ASSERT(self);
	iself = TMIMEData_Locate(self);
	ans = iTMIMEData_HasEOF(iself);
	TMIMEData_Unlocate(self);
	return ans;
}

/* return in-time base position */
void*
TMIMEData_MIMESrcBase(TMIMEData self, slim_int *out_len)
{ 
	iTMIMEData *iself;
	void *res;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEData_Locate(self);
	res = iTMIMEData_LocateMIMESrc(iself, out_len);
	iTMIMEData_UnlocateMIMESrc(iself);
	TMIMEData_Unlocate(self);
	
	return res;
}


/* MIME Iterator */
SLIM_API slim_bool
TMIMEIterator_Initialize(TMIMEIterator *self, TMIMEData in_mime)
{
	TMIMETree *tree;
	slim_pix root, first;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_mime);
	
	if (!in_mime) return slim_false;
	
	tree = MIMEData_MIMETree(TMIMEData_Class(in_mime));
	root = TMIMEData_Data(in_mime);
	first = TMIMETree_FirstChild(tree, root);
	
	if (first == slim_pix_nil) return slim_false;
	
	TMIMEIterator_SetMIMETree(self, tree);
	TMIMEIterator_SetRoot(self, root);
	TMIMEIterator_SetCurrentPart(self, first);
	return slim_true;
}

SLIM_API void
TMIMEIterator_Finalize(TMIMEIterator *self)
{
	SLIM_ASSERT(self);
	/* do finalize */
	
	slim_memset(self, 0, sizeof(TMIMEIterator));
}

slim_pix
TMIMEIterator_RelPart(TMIMEIterator *self, slim_int in_rel)
{
	slim_pix res, current;
	TMIMETree *tree;
	
	SLIM_ASSERT(self);
	
	current = TMIMEIterator_CurrentPart(self);
	SLIM_ASSERT(current != slim_pix_nil);
	tree = TMIMEIterator_MIMETree(self);
	SLIM_ASSERT(tree);
	
	switch (in_rel) {
	case SLIM_MIMEVISITOR_REL_CURRENT: { res = current; break; }
	case SLIM_MIMEVISITOR_REL_PARENT: { res = TMIMETree_Parent(tree, current); break;}
	case SLIM_MIMEVISITOR_REL_PREV: { res = TMIMETree_Prev(tree, current); break;}
	case SLIM_MIMEVISITOR_REL_NEXT: { res = TMIMETree_Next(tree, current); break;}
	case SLIM_MIMEVISITOR_REL_FIRSTCHILD: { res = TMIMETree_FirstChild(tree, current); break;}
	case SLIM_MIMEVISITOR_REL_LASTCHILD: { res = TMIMETree_LastChild(tree, current); break;}
	default:			/* unsupported */
		SLIM_DP(("TMIMEIterator_RelPart : unsupported rel-ID. %d", in_rel));
		return slim_pix_nil;
	}
	if (res == TMIMEIterator_Root(self)) res = slim_pix_nil;
	return res;
}

SLIM_API slim_bool
TMIMEIterator_Visit(TMIMEIterator *self, slim_int in_rel)
{
	slim_pix dst;
	
	SLIM_ASSERT(self);
	
	dst = TMIMEIterator_RelPart(self, in_rel);
	if (dst == slim_pix_nil) return slim_false;
	TMIMEIterator_SetCurrentPart(self, dst);
	return slim_true;
}

slim_int
TMIMEIterator_GetSelfBoundary(TMIMEIterator *self, TString *out_bound)
{
	TMIMEHeaders headers;
	TMIMEParams params;
	slim_char *ptr;
	TString str = slim_nil;
	slim_int tmp, foo, bar, res = SLIM_E_OK;
	
	SLIM_ASSERT(self);
	
	tmp = TMIMEIterator_GetMIMEHeaders(self, &headers);
	if (tmp < 1) goto final;
	bar = TMIMEHeaders_FindHeaderName(&headers, SLIM_T("content-type"), 12);
	SLIM_ASSERT(bar >= 0);
	tmp = TMIMEHeaders_GetMIMEParams(&headers, bar, &params);
	if (tmp < 1) goto final;
	bar = TMIMEParams_FindParamName(&params, SLIM_T("boundary"), 8);
	if (bar < 0) goto final;
	
	ptr = TMIMEParams_LockValue(&params, bar, &foo, slim_nil);
	str = String_NewSS(ptr, foo);
	TMIMEParams_UnlockValue(&params, bar);
	if (!str) {
		res = SLIM_E_NOMEM;
	}
	
final:
	SET_VAL(out_bound, str);
	return res;
}

slim_int
TMIMEIterator_GetUpperBoundary(TMIMEIterator *self, TString *out_bound, slim_int in_count)
{
	slim_bool ans;
	slim_pix save;
	slim_int res = SLIM_E_OK;
	
	SLIM_ASSERT(self);
	
	save = TMIMEIterator_CurrentPart(self);
	SLIM_ASSERT(save != slim_pix_nil);
	while (in_count-- > 0) {
		ans = TMIMEIterator_VisitParent(self);
		if (!ans) goto final;
	}
	res = TMIMEIterator_GetSelfBoundary(self, out_bound);
	
final:
	TMIMEIterator_SetCurrentPart(self, save);
	return res;
}

/* get Headers by Visitor */
slim_int
Any_GetMIMEOpaque(TMIMETree *in_tree, slim_pix in_root, TMIMEOpaque *out_opaque)
{
	slim_int res;
	
	SLIM_ASSERT(in_tree);
	SLIM_ASSERT(in_root);
	
	res = TMIMETree_CountItem(in_tree, in_root, slim_false);
	if (out_opaque) {
		TMIMEOpaque_SetMIMETree(out_opaque, in_tree);
		TMIMEOpaque_SetRoot(out_opaque, in_root);
	}
	return res;
}

SLIM_API slim_int
TMIMEIterator_GetMIMEHeaders(TMIMEIterator *self, TMIMEHeaders *out_headers)
{
	TMIMETree *tree;
	slim_pix header_root;
	
	SLIM_ASSERT(self);
    
	tree = TMIMEIterator_MIMETree(self);
	SLIM_ASSERT(tree);
	header_root = TMIMETree_DummyHeaderByPart(tree, TMIMEIterator_CurrentPart(self));
	return Any_GetMIMEOpaque(tree, header_root, out_headers);
}

SLIM_API slim_int
TMIMEData_GetMIMEParts(TMIMEData self, TMIMEParts *out_parts)
{
	iTMIMEData *iself;
	TMIMETree *tree;
	slim_pix root;
	
	SLIM_ASSERT(self);
	
	iself = TMIMEData_Locate(self);
	tree = MIMEData_MIMETree(iTMIMEData_Class(iself)); root = iTMIMEData_Data(iself);
	TMIMEData_Unlocate(self);
	return Any_GetMIMEOpaque(tree, root, out_parts);
}

slim_pix
TMIMETree_NthX(TMIMETree *tree, slim_pix in_start, slim_int in_n, slim_pix (*TravProc)(TMIMETree*, slim_pix))
{
	slim_pix cur = in_start;
	
	SLIM_ASSERT(tree);
	SLIM_ASSERT(TravProc); 
	while (cur && in_n-- > 0) {
		cur = (*TravProc)(tree, cur);
	}
	return cur;
}

slim_pix
TMIMETree_NthPix(TMIMETree *tree, slim_pix in_start, slim_int in_n)
{
	slim_pix cur = in_start;
	
	SLIM_ASSERT(tree);
	while (cur && in_n-- > 0) {
		cur = TTree_Next(tree, cur);
	}
	return cur;
}

slim_pix
TMIMETree_RevNthPix(TMIMETree *tree, slim_pix in_start, slim_int in_n)
{
	slim_pix cur = in_start;
	
	SLIM_ASSERT(tree);
	while (cur && in_n-- > 0) {
		cur = TTree_Prev(tree, cur);
	}
	return cur;
}

slim_pix
TMIMEOpaque_NthPix(TMIMEOpaque *self, slim_int in_idx)
{
	TMIMETree *tree;
	slim_pix cur;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEOpaque_Length(self) > in_idx);
	
	tree = TMIMEOpaque_MIMETree(self);
	SLIM_ASSERT(tree);
	SLIM_ASSERT(TMIMEOpaque_Root(self));
	cur = TMIMETree_FirstChild(tree, TMIMEOpaque_Root(self));
	return (cur == slim_pix_nil) ? slim_pix_nil : TMIMETree_NthPix(tree, cur, in_idx);
}

slim_pix
TMIMETree_NthChild(TMIMETree *tree, slim_pix in_root, slim_int in_n)
{
	if (in_root == slim_pix_nil)
		return slim_pix_nil;
	return TMIMETree_NthPix(tree, TMIMETree_FirstChild(tree, in_root), in_n);
}

slim_pix
TMIMETree_RevNthChild(TMIMETree *tree, slim_pix in_root, slim_int in_n)
{
	if (in_root == slim_pix_nil)
		return slim_pix_nil;
	return TMIMETree_RevNthPix(tree, TMIMETree_LastChild(tree, in_root), in_n);
}



slim_int
TMIMEOpaque_Length(TMIMEOpaque *self)
{
	TMIMETree *tree;
	slim_pix cur;
	slim_int count;
	
	SLIM_ASSERT(self);
	
	tree = TMIMEOpaque_MIMETree(self);
	SLIM_ASSERT(tree);
	SLIM_ASSERT(TMIMEOpaque_Root(self));
	
	for (count = 0, cur = TMIMETree_FirstChild(tree, TMIMEOpaque_Root(self)); cur != slim_pix_nil; ++count)
		cur = TMIMETree_Next(tree, cur);
	return count;
}

SLIM_API slim_int
TMIMEParts_GetMIMEParts(TMIMEParts *self, slim_int in_idx, TMIMEParts *out_parts)
{
	slim_pix dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEParts_Length(self) > in_idx);
	
	dst = TMIMEOpaque_NthPix(self, in_idx);
	if (dst == slim_pix_nil) return -1;
	
	SLIM_ASSERT(TMIMEParts_MIMETree(self));
	return Any_GetMIMEOpaque(TMIMEParts_MIMETree(self), dst, out_parts);
}

SLIM_API slim_int
TMIMEParts_GetMIMEHeaders(TMIMEParts *self, slim_int in_idx, TMIMEHeaders *out_headers)
{
	TMIMETree *tree;
	slim_pix dst, header;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEParts_Length(self) > in_idx);
	
	tree = TMIMEParts_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	if (dst == slim_pix_nil) return -1;
	header = TMIMETree_DummyHeaderByPart(tree, dst);
	return  (header == slim_pix_nil) ? -1 : Any_GetMIMEOpaque(tree, header, out_headers);
}

void*
TMIMEParts_RefBody(TMIMEParts *self, slim_int in_idx, slim_bool in_lock, slim_int *out_len, slim_int *out_charset, slim_int *out_codec)
{
	TMIMETree *tree;
	slim_pix dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEParts_Length(self) > in_idx);
	
	tree = TMIMEParts_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	return (dst == slim_pix_nil) ? slim_nil : TMIMETree_RefBodyByPart(tree, dst, in_lock, out_len, out_charset, out_codec);
}

void
TMIMEParts_UnrefBody(TMIMEParts *self, slim_int in_idx, slim_bool in_lock)
{
	TMIMETree *tree;
	slim_pix dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEParts_Length(self) > in_idx);
	
	tree = TMIMEParts_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	if (dst != slim_pix_nil)
		TMIMETree_UnrefBodyByPart(tree, dst, in_lock);
}

SLIM_API void*
TMIMEHeaders_RefSrc(TMIMEHeaders *self, slim_int in_idx, slim_int in_src, slim_bool in_lock, slim_int *out_len, slim_int *out_charset)
{
	TMIMETree *tree;
	slim_pix dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEHeaders_Length(self) > in_idx);
	
	tree = TMIMEHeaders_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	return (dst == slim_pix_nil) ? slim_nil : TMIMETree_RefHeaderByPix(tree, dst, in_src, in_lock, out_len, out_charset);
}

SLIM_API void
TMIMEHeaders_UnrefSrc(TMIMEHeaders *self, slim_int in_idx, slim_int in_src, slim_bool in_lock)
{
	TMIMETree *tree;
	slim_pix dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEHeaders_Length(self) > in_idx);
	
	tree = TMIMEHeaders_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	if (dst != slim_pix_nil)
		TMIMETree_UnrefHeaderByPix(tree, dst, in_src, in_lock);
}

slim_bool
TMIMEHeaders_SrcID(TMIMEHeaders *self, slim_int in_idx, slim_int in_src, slim_short *out_reg, slim_short *out_idx)
{
	TMIMETree *tree;
	slim_pix dst;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_idx >= 0 && TMIMEHeaders_Length(self) > in_idx);
	
	tree = TMIMEHeaders_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	return (dst == slim_pix_nil) ? slim_false : TMIMETree_SpecIDByHeader(tree, dst, in_src, out_reg, out_idx);
}

SLIM_API slim_int
TMIMEHeaders_GetMIMEParams(TMIMEHeaders *self, slim_int in_idx, TMIMEParams *out_params)
{
	TMIMETree *tree;
	slim_pix dst;
	
	SLIM_ASSERT(self);
	
	if (in_idx < 0 || TMIMEHeaders_Length(self) <= in_idx) {
		if (out_params) slim_memset(out_params, 0, sizeof(TMIMEParams));
		return -1;
	}
	
	tree = TMIMEHeaders_MIMETree(self);
	SLIM_ASSERT(tree);
	dst = TMIMEOpaque_NthPix(self, in_idx);
	return (dst == slim_pix_nil) ? 0 : Any_GetMIMEOpaque(tree, dst, out_params);
}

/*
* returnValue : the item-index satisfies given condition if it was positive.
*/
SLIM_API slim_int
TMIMEHeaders_FindHeaderIdxWithCaseNth(TMIMEHeaders *self, slim_int in_src, slim_char *in_str, slim_int in_len, slim_bool in_case, slim_int in_nth)
{
	slim_char *str;
	slim_bool ans;
	slim_int i, lim, str_len;
	slim_int found, nth;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_str);
	SLIM_ASSERT(in_len > 0);
	
	if (TMIMEHeaders_Length(self) <= 0) return -1;

	nth = 0;
	lim = TMIMEHeaders_Length(self);
	for (i = 0, found = -1; i < lim && found < 0; ++i) {
		str = TMIMEHeaders_RefSrc(self, i, in_src, slim_false, &str_len, slim_nil);
		SLIM_ASSERT(str);
		SLIM_ASSERT(str_len > 0);
		if (in_len == str_len) {
			ans = (in_case) ? (!slim_memcmp(in_str, str, str_len)) : (slim_ss_iprefix_ss(in_str, str_len, str, str_len));
			if (ans) {
				if (nth++ >= in_nth)
					found = i;
			}
		}
		TMIMEHeaders_UnrefSrc(self, i, in_src, slim_false);
	}
	return found;
}

/*
* returnValue : the item-index satisfies given condition if it was positive.
*/
slim_int
TMIMEHeaders_FindHeaderIdxBySpecIDNth(TMIMEHeaders *self, slim_int in_src, slim_short in_reg, slim_short in_id, slim_int in_nth)
{				/* implicit case-distinguished search */
	slim_char *str;
	slim_int len;
	
	str = SpecID_GetName(in_reg, in_id, &len);
	if (!str || len <= 0) return -1; /* illegal ID */
	return TMIMEHeaders_FindHeaderIdxWithCaseNth(self, in_src, str, len, slim_false, in_nth);
}


/* MIME Part */
void
TMIMEPart_Tidy(TMIMEPart *self)
{
	SLIM_ASSERT(self);
	self->fHeader = slim_pix_nil;
	self->fBody = slim_pix_nil;
}

void
TMIMEPart_Finalize(TMIMEPart *self)
{
	SLIM_ASSERT(self);
	/* do finalize */
	
	TMIMEPart_Tidy(self);
}


/* MIMEFragment */
#if 0
void
TMIMEFragmentData_GetTime(TMIMEFragmentData *self, slim_time *out_time)
{
	slim_time *ptr;
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_time);
	
	ptr = slim_handle_locate(TMIMEFragmentData_Time(self));
	*out_time = *ptr;
	slim_handle_unlocate(TMIMEFragmentData_Time(self));
}
#endif
void
TMIMEFragment_Tidy(TMIMEFragment *self)
{
	SLIM_ASSERT(self);
	
	TMIMEFragment_SetData(self, SLIM_MIMEFRAGMENT_TYPE_NONE, slim_nil, 0, slim_false);
	TMIMEFragment_SetOffset(self, 0);
	TMIMEFragmentData_Tidy(TMIMEFragment_Data(self));
}

void
TMIMEFragment_Finalize(TMIMEFragment *self)
{
	slim_opaque opaque;
	
	SLIM_ASSERT(self);
	
	if (TMIMEFragment_RefSwitch(self) == SLIM_MIMEFRAGMENT_REF_ON) goto final;
	
	opaque = TMIMEFragment_Opaque(self);
	switch (TMIMEFragment_Type(self)) {
	case SLIM_MIMEFRAGMENT_TYPE_PTR:
		slim_memory_free((void*)opaque);
		break;
	case SLIM_MIMEFRAGMENT_TYPE_VHANDLE:
		slim_vhandle_free((slim_vhandle)opaque);
		break;
	case SLIM_MIMEFRAGMENT_TYPE_STRING:
		TString_Delete((TString)opaque);
		break;
	case SLIM_MIMEFRAGMENT_TYPE_STREAM:
		THStream_Delete((THStream)opaque);
		break;
	case SLIM_MIMEFRAGMENT_TYPE_NONE:
		/* do nothing */
		break;
	default:
		SLIM_DP(("TMIMEFragment_Finalize : TMIMEFragment %x has illegal type %d",
			self, TMIMEFragment_Type(self)));
		break;
	}
final:
	TMIMEFragment_Tidy(self);
}

slim_char*
SpecID_GetName(slim_short in_reg, slim_short in_idx, slim_int *out_len)
{
	SLIM_ASSERT(in_reg > 0 && in_idx >= 0);
    
	switch (in_reg) {
	case SLIM_MIMEFRAG_REG_MIMEHEADER:
		SET_VAL(out_len, MIMEHeaderInfo_GetItemNameLen(in_idx));
		return MIMEHeaderInfo_GetItemName(in_idx);
	case SLIM_MIMEFRAG_REG_MIMETYPE:
		SET_VAL(out_len, MIMEInfo_GetItemNameLen(in_idx));
		return MIMEInfo_GetItemName(in_idx);
	case SLIM_MIMEFRAG_REG_CODEC:
		SET_VAL(out_len, MIMEEncoding_GetItemNameLen(in_idx));
		return MIMEEncoding_GetItemName(in_idx);
	case SLIM_MIMEFRAG_REG_CHARSET:
		SET_VAL(out_len, CharSetInfo_GetItemNameLen(in_idx));
		return CharSetInfo_GetItemName(in_idx);
	default:
		SLIM_DP((""));
		return slim_nil;
	}
}


void*
TMIMEFragment_Ref(TMIMEFragment *self, slim_int in_off, slim_int in_len, slim_bool in_lock, slim_int *out_len)
{
	slim_int len;
	slim_byte *res = slim_nil;
    
	SLIM_ASSERT(self);
	SLIM_ASSERT(TMIMEFragment_Data(self));
	SLIM_ASSERT(in_off >= 0);
	SLIM_ASSERT(in_len >= 0);
    
	switch (TMIMEFragment_Type(self)) {
	case SLIM_MIMEFRAGMENT_TYPE_SPECID:
		{
			slim_short reg, idx;
            
			TMIMEFragment_SpecID(self, &reg, &idx);
			return SpecID_GetName(reg, idx, out_len);        
		}
		break;
	case SLIM_MIMEFRAGMENT_TYPE_DIGESTED:
		{
			TMIMEData obj = TMIMEFragment_Object(self);
			if (obj) {
				res = TMIMEData_RefDigest(obj, in_lock, &len);
				if (res) {
					if (in_len != SLIM_INT_MAX && in_off+in_len > len) {
						SLIM_DP(("TMIMEFragment_Ref : ugh!")); res = slim_nil;
					} else {
						res += TMIMEFragment_Offset(self); SET_VAL(out_len, TMIMEFragment_Length(self));
					}
				} else {
					SLIM_DP(("TMIMEFragment_Ref : ugh!")); res = slim_nil;
				}
			} else {
				SLIM_DP(("TMIMEFragment_Ref : illegal data."));
			}
		}
		break;
        
	case SLIM_MIMEFRAGMENT_TYPE_REFERENCE:
		{
			TMIMEData obj = TMIMEFragment_Object(self);
			if (!obj) {
				SLIM_DP(("TMIMEFragment_Ref : illegal data."));
				break;
			}
			res = TMIMEData_RefMIMESrc(obj, in_lock, &len, slim_nil);
			if (!res) {
				SLIM_DP(("TMIMEFragment_Ref : ugh!")); res = slim_nil;
				break;
			}
			if (in_len != SLIM_INT_MAX && in_off+in_len > len) {
				SLIM_DP(("TMIMEFragment_Ref : ugh!")); res = slim_nil;
			} else {
				res += TMIMEFragment_Offset(self);
				SET_VAL(out_len, TMIMEFragment_Length(self));
			}
		}
		break;
        
		
	case SLIM_MIMEFRAGMENT_TYPE_STRING:
		{
			TString str = TMIMEFragment_String(self);
			res = (in_lock) ? TString_Lock(str) : TString_Locate(str);
		}
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_VHANDLE:
		{
			slim_vhandle v = TMIMEFragment_VHandle(self);
			res = (in_lock) ? slim_vhandle_lock(v) : slim_vhandle_locate(v);
		}
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_PTR:
		res = TMIMEFragment_Ptr(self);
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_STREAM:
		break;
		
	default:
		SLIM_DP(("TMIMEFragment_Ref : TMIMEFragment 0x%08x has illegal type %d",
			self, TMIMEFragment_Type(self)));
		break;
	}
	if (res) {
		SLIM_ASSERT(in_len == SLIM_INT_MAX || in_off+in_len <= TMIMEFragment_Length(self));
		SET_VAL(out_len, SLIM_MIN(in_len, TMIMEFragment_Length(self)));
	}
	return res;
}

void
TMIMEFragment_Unref(TMIMEFragment *self, slim_bool in_lock)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(TMIMEFragment_Data(self));
	
	switch (TMIMEFragment_Type(self)) {
	case SLIM_MIMEFRAGMENT_TYPE_SPECID: /* nothing to do */
		break;
	case SLIM_MIMEFRAGMENT_TYPE_DIGESTED:
		{
			TMIMEData obj = TMIMEFragment_Object(self);
			if (obj) {
				TMIMEData_UnrefDigest(obj, in_lock);
			} else {
				SLIM_DP(("TMIMEFragment_Unref : illegal data."));
			}
		}
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_REFERENCE:
		{
			TMIMEData obj = TMIMEFragment_Object(self);
			if (obj) {
				TMIMEData_UnrefMIMESrc(obj, in_lock);
			} else {
				SLIM_DP(("TMIMEFragment_Unref : illegal data."));
			}
		}
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_STRING:
		{
			TString fs = TMIMEFragment_String(self);
			if (in_lock) TString_Unlock(fs); else TString_Unlocate(fs);
		}
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_VHANDLE:
		{
			slim_vhandle v = TMIMEFragment_VHandle(self);
			if (in_lock) slim_vhandle_unlock(v); else slim_vhandle_unlocate(v);
		}
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_PTR: /* nothing to do */
		break;
		
	case SLIM_MIMEFRAGMENT_TYPE_STREAM:
		break;
		
	default:
		SLIM_DP(("TMIMEFragment_Unref : TMIMEFragment 0x%08x has illegal type %d",
			self, TMIMEFragment_Type(self)));
		break;
	}
}

void
TMIMEFragment_ResetData(TMIMEFragment *self, slim_int in_type,
                        slim_opaque in_data, slim_int in_len, slim_bool in_ref)
{
	SLIM_ASSERT(self);
	
	TMIMEFragment_Finalize(self);
	TMIMEFragment_SetData(self, in_type, in_data, in_len, in_ref);
}

void
TMIMEFragment_SetData(TMIMEFragment *self, slim_int in_type,
                      slim_opaque in_data, slim_int in_len, slim_bool in_ref)
{
	SLIM_ASSERT(self);
	
	TMIMEFragmentData_SetData(TMIMEFragment_Data(self), in_data);
	TMIMEFragment_SetLength(self, in_len);
	TMIMEFragment_SetType(self, in_type, in_ref);
}

slim_bool
TMIMEFragment_SetSS(TMIMEFragment *self, slim_char *in_str, slim_int in_len)
{				/* make String. */
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_str);
	SLIM_ASSERT(in_len >= 0);
	
	return TMIMEFragment_SetStringSS(self, in_str, in_len);
}

slim_bool
TMIMEFragment_SetStringSS(TMIMEFragment *self, slim_char *in_str, slim_int in_len)
{
	TString str;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_str);
	SLIM_ASSERT(in_len >= 0);
	
	str = String_NewSS(in_str, in_len);
	if (!str) return slim_false;
	TMIMEFragment_ResetData(self, SLIM_MIMEFRAGMENT_TYPE_STRING, (slim_opaque)str, in_len, slim_false);
	return slim_true;
}

slim_bool
TMIMEFragment_Enlarge(TMIMEFragment *self, slim_int in_req_len)
{
	slim_int len;
	slim_bool res;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_req_len > 0);
	
	len = TMIMEFragment_Length(self);
	switch (TMIMEFragment_Type(self)) {
	case SLIM_MIMEFRAGMENT_TYPE_VHANDLE:
		{
			slim_vhandle v = TMIMEFragment_VHandle(self);
			SLIM_ASSERT(v);
			res = slim_vhandle_realloc(v, len+in_req_len);
			if (res) TMIMEFragment_EnlargeLength(self, in_req_len);
			return res;
		}
	default:
		SLIM_DP(("TMIMEFragment_Enlarge : this type(%d) don't support enlarge.",
			TMIMEFragment_Type(self)));
	}
	return slim_false;
}

/* MIME header */
static TMIMEFragment* TMIMEHeader_Fragment(TMIMEHeader *self, slim_int in_src);

void
TMIMEHeader_Tidy(TMIMEHeader *self)
{
	SLIM_ASSERT(self);
	
	TMIMEFragment_Tidy(TMIMEHeader_Name(self));
	TMIMEFragment_Tidy(TMIMEHeader_Value(self));
}

void
TMIMEHeader_Finalize(TMIMEHeader *self)
{
	SLIM_ASSERT(self);
	
	TMIMEFragment_Finalize(TMIMEHeader_Name(self));
	TMIMEFragment_Finalize(TMIMEHeader_Value(self));
	slim_memset(self, 0, sizeof(TMIMEHeader));
}

void*
TMIMEHeader_Ref(TMIMEHeader *self, slim_int in_src, slim_bool in_lock, slim_int *out_len, slim_int *out_charset)
{
	TMIMEFragment *frag;
	
	SLIM_ASSERT(self);
	frag = TMIMEHeader_Fragment(self, in_src);
	if (!frag)
		return slim_nil;
	
	SET_VAL(out_charset, TMIMEHeader_Charset(self));
	return TMIMEFragment_Ref(frag, 0, SLIM_INT_MAX, in_lock, out_len);
}

void
TMIMEHeader_Unref(TMIMEHeader *self, slim_int in_src, slim_bool in_lock)
{
	TMIMEFragment *frag;
	
	SLIM_ASSERT(self);
	frag = TMIMEHeader_Fragment(self, in_src);
	if (frag) TMIMEFragment_Unref(frag, in_lock);
}

static TMIMEFragment*
TMIMEHeader_Fragment(TMIMEHeader *self, slim_int in_src)
{
	SLIM_ASSERT(self);
	switch (in_src) {
	case SLIM_MIMEHEADER_SRC_NAME:
		return TMIMEHeader_Name(self);
	case SLIM_MIMEHEADER_SRC_VALUE:
		return TMIMEHeader_Value(self);
	default:
		SLIM_DP(("TMIMEHeader_Fragment : illegal src request %x", in_src));
		return slim_nil;
	}
	
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

slim_bool
TMIMEHeader_CmpName(TMIMEHeader *self, slim_char *in_name, slim_int in_len)
{
	slim_byte *label;
	slim_int len;
	slim_bool ans;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_name);
	SLIM_ASSERT(in_len > 0);
	
	label = TMIMEHeader_LocateName(self, &len);
	ans = ((len == in_len) && !slim_memcmp(label, in_name, len));
	TMIMEHeader_UnlocateName(self);
	return ans;
}

/* MIME Body */
void
TMIMEBody_Tidy(TMIMEBody *self)
{
	SLIM_ASSERT(self);
	
	TMIMEBody_SetOffLen(self, 0, 0);
	TMIMEBody_SetCharset(self, SLIM_CHARSET_UNKNOWN);
	TMIMEBody_SetEntityEncoding(self, SLIM_MIMECODEC_7BIT);
	TMIMEFragment_Tidy(TMIMEBody_Fragment(self));
}

slim_bool
TMIMEBody_Initialize(TMIMEBody *self, slim_int in_charset)
{
	slim_vhandle v;
	
	SLIM_ASSERT(self);
	
	v = slim_vhandle_alloc(0);
	if (!v) return slim_false;
	TMIMEFragment_DelegateVHandle(TMIMEBody_Fragment(self), v, 0);
	TMIMEBody_SetCharset(self, in_charset);
	return slim_true;
}

void
TMIMEBody_Finalize(TMIMEBody *self)
{
	SLIM_ASSERT(self);
	
	TMIMEFragment_Finalize(TMIMEBody_Fragment(self));
}

void*
TMIMEBody_Ref(TMIMEBody *self, slim_bool in_lock, slim_int *out_len, slim_int *out_charset, slim_int *out_codec)
{
	slim_byte *res;
	
	SLIM_ASSERT(self);
	
	res = TMIMEFragment_Ref(TMIMEBody_Fragment(self), 0, SLIM_INT_MAX, in_lock, out_len);
	if (res) {
		SET_VAL(out_charset, TMIMEBody_Charset(self)); SET_VAL(out_codec, TMIMEBody_EntityEncoding(self));
	}
	return res;
}

void
TMIMEBody_Unref(TMIMEBody *self, slim_bool in_lock)
{
	SLIM_ASSERT(self);
	TMIMEFragment_Unref(TMIMEBody_Fragment(self), in_lock);
}

/*
* returns the head of enlarged new area.
* the size of the enlarged area is the same as in_req_len.
*/
slim_byte*
TMIMEBody_EnlargeBuffer(TMIMEBody *self, slim_int in_req_len)
{
	slim_byte *res;
	slim_int len, whole;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_req_len > 0);
	
	len = TMIMEBody_Length(self);
	SLIM_ASSERT(len >= 0);
	if (!TMIMEFragment_Enlarge(TMIMEBody_Fragment(self), in_req_len))
		return slim_nil;
	res = TMIMEBody_Ref(self, slim_true, &whole, slim_nil, slim_nil);
	SLIM_ASSERT(whole == len+in_req_len);
	if (res) {
		res += len;
	}
	return res;
}

