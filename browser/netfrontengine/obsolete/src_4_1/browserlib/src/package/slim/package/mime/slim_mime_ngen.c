/*
	slim_mime_ngen.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/mime/libmime.h>


/* roms */
slim_bool iTNmlScriptor_Initialize(iTMIMEScriptor *self);
void iTNmlScriptor_Finalize(iTMIMEScriptor *self);
slim_int iTNmlScriptor_Version(iTMIMEScriptor *self, slim_opaque in_opaque);

slim_int iTNmlScriptor_HeaderII(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id);
slim_int iTNmlScriptor_HeaderIS(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
slim_int iTNmlScriptor_HeaderSS(iTMIMEScriptor *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);

slim_int iTNmlScriptor_EndHeader(iTMIMEScriptor *self, slim_opaque inout_info);
slim_int iTNmlScriptor_Body(iTMIMEScriptor *self, THStream in_stream, slim_int in_off, slim_int *out_cons);
slim_int iTNmlScriptor_EndCurrentPart(iTMIMEScriptor *self, slim_opaque inout_info);

SLIM_PRIVATE SLIM_ROM TNormalMIMEScriptorClass cSlim_NmlScriptor = {
	{
		sizeof(iTNmlScriptor),
			&iTNmlScriptor_Initialize,
			&iTNmlScriptor_Finalize,
			/* callback */
			&iTNmlScriptor_Version,
			&iTNmlScriptor_HeaderII,
			&iTNmlScriptor_HeaderIS,
			&iTNmlScriptor_HeaderSS,
			&iTNmlScriptor_EndHeader,
			&iTNmlScriptor_Body,
			&iTNmlScriptor_EndCurrentPart
	},
	SLIM_T(";\015\012\t"),
	SLIM_T(": "),
	SLIM_T("="),
	slim_nil
};

/* reciter */
SLIM_PRIVATE slim_bool iTNmlReciter_Initialize(iTMIMEReciter *self);
SLIM_PRIVATE void iTNmlReciter_Finalize(iTMIMEReciter *self);
SLIM_PRIVATE slim_int iTNmlReciter_Recite(iTMIMEReciter *self);

SLIM_ROM TMIMEReciterClass cSlim_NmlReciter = {
	sizeof(iTNmlReciter),
		&iTNmlReciter_Initialize,
		&iTNmlReciter_Finalize,
		&iTNmlReciter_Recite
};

/* generator */
SLIM_PRIVATE slim_bool iTNmlGenerator_Initialize(iTMIMEGenerator *self);
void iTNmlGenerator_Finalize(iTMIMEGenerator *self);
slim_int iTNmlGenerator_Progress(iTMIMEGenerator *self);
/* callbacks from reciter. returns continue or stop */
slim_int iTNmlGenerator_ReciteVersion(iTMIMEGenerator *self, slim_opaque in_version);
slim_int iTNmlGenerator_ReciteHeaderII(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id);
slim_int iTNmlGenerator_ReciteHeaderIS(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);
slim_int iTNmlGenerator_ReciteHeaderSS(iTMIMEGenerator *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset);

slim_int iTNmlGenerator_EndHeader(iTMIMEGenerator *self, slim_opaque inout_info);
slim_int iTNmlGenerator_AppendBody(iTMIMEGenerator *self, THStream in_stream, slim_int in_off, slim_int *out_cons);
slim_int iTNmlGenerator_EndCurrentPart(iTMIMEGenerator *self, slim_opaque inout_info);

SLIM_PRIVATE SLIM_ROM TMIMEGeneratorClass cSlim_NmlGenerator = {
	sizeof(iTNmlGenerator),
		&iTNmlGenerator_Initialize,
		&iTNmlGenerator_Finalize,
		&iTNmlGenerator_Progress,
		/* */
		&iTNmlGenerator_ReciteVersion,
		&iTNmlGenerator_ReciteHeaderII,
		&iTNmlGenerator_ReciteHeaderIS,
		&iTNmlGenerator_ReciteHeaderSS,
		&iTNmlGenerator_EndHeader,
		&iTNmlGenerator_AppendBody,
		&iTNmlGenerator_EndCurrentPart
};


/* */


/* API of TNmlScriptor */
void
TNmlScriptor_SetLineLength(TMIMEScriptor self, slim_int in_len)
{
	iTNmlScriptor *iself;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_len > 0);
	
	iself = TNmlScriptor_Locate(self);
	iTNmlScriptor_SetLineLength(iself, in_len);
	TNmlScriptor_Unlocate(self);
}

/* scriptor */
slim_bool
iTNmlScriptor_Initialize(iTMIMEScriptor *iself)
{
	iTNmlScriptor *self = (iTNmlScriptor*)iself;
	
	SLIM_ASSERT(self);
	
	iTNmlScriptor_SetLineLength(self, 76); /* default setting */
	
	return slim_true;
}

void
iTNmlScriptor_Finalize(iTMIMEScriptor *in_self)
{
	iTNmlScriptor *self;
	TString str;
	
	SLIM_ASSERT(in_self);
	self = (iTNmlScriptor*)in_self;
	
	/* finalize original members */
	str = iTNmlScriptor_Boundary(self);
	if (str) {
		TString_Delete(str);
		iTNmlScriptor_SetBoundary(self, slim_nil);
	}
}

SLIM_PRIVATE SLIM_ROM slim_char* SLIM_ROM cSlim_MIMEVersionInfo = SLIM_T("MIME-Version: 1.0");
/*
* write "MIME-Version : 1.0".(without <CR><LF>)
* ignore in_opaque.
* returns the length of written string(in byte).
*/
slim_int
iTNmlScriptor_Version(iTMIMEScriptor *self, slim_opaque in_opaque)
{
	THStream str;
	slim_char *ptr;
	slim_int len, ans, written;
	
	SLIM_ASSERT(self);
	
	ptr = (slim_char*)cSlim_MIMEVersionInfo;
	len = slim_strlen(ptr);
	if (len > iTMIMEScriptor_CurrentRest(self)) return SLIM_E_WOULDBLOCK;
	str = iTMIMEScriptor_Stream(self);
	if (str) {
		ans = THStream_Write(str, ptr, len, slim_false, &written);
		SLIM_ASSERT(written == len);
	}
	iTMIMEScriptor_IncTotal(self, len);
	
	return SLIM_E_OK;
}


slim_int
iTNmlScriptor_HeaderII(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id)
{
	slim_char *name, *val;
	slim_int name_len, val_len;
	
	SLIM_ASSERT(self);
	
	name = MIMEHeaderInfo_GetItemName(in_name_id);
	name_len = MIMEHeaderInfo_GetItemNameLen(in_name_id);
	
	val = SpecID_GetName(in_val_reg, in_val_id, &val_len);
	SLIM_ASSERT(val);
	
	return iTNmlScriptor_HeaderSS(self, in_mode, name, name_len,
		val, val_len, SLIM_CHARSET_US_ASCII);
}

slim_int
iTNmlScriptor_HeaderIS(iTMIMEScriptor *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	slim_char *name;
	slim_int name_len;
	
	SLIM_ASSERT(self);
	
	name = MIMEHeaderInfo_GetItemName(in_name_id);
	name_len = MIMEHeaderInfo_GetItemNameLen(in_name_id);
	
	return iTNmlScriptor_HeaderSS(self, in_mode, name, name_len,
		in_val, in_vallen, in_valchset);
}

/* ugh!: not support RFC.2231 */
/* ugh!: in presence, not support scripting multi-line header */
extern slim_int EncodeBQ(slim_byte *out_dst, slim_int in_dstlen, slim_byte *in_src, slim_int in_srclen, slim_int in_codec, slim_int in_charset, slim_char *in_eol, slim_int *out_cons);

slim_int
iTNmlScriptor_HeaderSS(iTMIMEScriptor *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	THStream str;
	TNormalMIMEScriptorClass *classe;
	slim_int rest, ans, len, tmplen, headlen, written;
	slim_char *tmp, *head;
	slim_int enc = 0;
	slim_bool quote = slim_false;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_name);
	SLIM_ASSERT(in_val);
	
	classe = (TNormalMIMEScriptorClass*)iTMIMEScriptor_Class(self);
	SLIM_ASSERT(classe);
	len = in_namelen + in_vallen + 2; /* <CR><LF> */
	switch (in_mode) {
	case SLIM_MIMESCRIPTOR_ID_PARAMETER:
#if 1
		head = NormalMIMEScriptor_HeaderTrailer(classe);
		tmp = NormalMIMEScriptor_HeaderParamVal(classe);
		quote = (classe->fCheckQuote) ? (*classe->fCheckQuote)(in_name, in_namelen, in_val, in_vallen, in_valchset) : slim_true;
#else
		head = (slim_char*)cSlim_MIMESCTAB; tmp = (slim_char*)cSlim_MIMEParamSP;
#endif
		break;
	case SLIM_MIMESCRIPTOR_ID_HEADER:
		head = SLIM_T("\015\012");
#if 1
		tmp = NormalMIMEScriptor_HeaderSeparator(classe);
#else
		tmp = (slim_char*)cSlim_MIMEHeaderSP;
#endif
		break;
	case SLIM_MIMESCRIPTOR_ID_TRAILING: /* in_name="\t", in_namelen=1 */
		head = slim_nil; tmp = slim_nil; break;
	default: /* unknown mode */
		return SLIM_E_GENERIC;
	}
	headlen = (head) ? slim_strlen(head) : 0;
	len += headlen;
	tmplen = (tmp) ? slim_strlen(tmp) : 0;
	len += tmplen;
	if (quote) len += 2; /* double-quotes both head and tail */
	
	rest = iTMIMEScriptor_CurrentRest(self);
	if (in_valchset != SLIM_CHARSET_US_ASCII &&
		in_valchset != SLIM_CHARSET_UNKNOWN) {
		slim_int tmp_rest = rest - len + in_vallen;
		slim_int b6_w, b6_c, qp_w, qp_c;
		
		b6_w = EncodeBQ(slim_nil, tmp_rest, in_val, in_vallen,
			SLIM_MIMECODEC_BASE64, in_valchset, slim_nil, &b6_c);
		qp_w = EncodeBQ(slim_nil, tmp_rest, in_val, in_vallen,
			SLIM_MIMECODEC_QUOTED_PRINTABLE, in_valchset, slim_nil, &qp_c);
		if (b6_c == in_vallen) {
			if (qp_c == in_vallen)
				enc = (b6_w < qp_w) ? SLIM_MIMECODEC_BASE64 : SLIM_MIMECODEC_QUOTED_PRINTABLE;
		} else if (qp_c == in_vallen) {
			enc = SLIM_MIMECODEC_QUOTED_PRINTABLE;
		} else {
			return SLIM_E_WOULDBLOCK;
		}
		len += (enc == SLIM_MIMECODEC_BASE64) ? (b6_w - in_vallen) : (qp_w - in_vallen);
	}
	if (len > rest) return SLIM_E_WOULDBLOCK;
	
	str = iTMIMEScriptor_Stream(self);
	if (str) {
		if (head) {
			ans = THStream_Write(str, head, headlen, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(written == headlen);
		}
		ans = THStream_Write(str, in_name, in_namelen, slim_false, &written);
		SLIM_ASSERT(ans == SLIM_E_OK && written == in_namelen);
		if (tmp) {
			ans = THStream_Write(str, tmp, tmplen, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(written == tmplen);
		}
		if (quote) {
			ans = THStream_Write(str, SLIM_T("\""), 1, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(written == 1);
		}
		
		if (enc) {
			slim_char *ptr;
			slim_int length, ans;
			
			ans = THStream_LockWriteWindow(str, &ptr, &length, slim_nil);
			SLIM_ASSERT(ans == SLIM_E_OK);
			written = EncodeBQ(ptr, length, in_val, in_vallen, enc,
				in_valchset, slim_nil, slim_nil);
			ans = THStream_UnlockWriteWindow(str, slim_true, 0, written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			THStream_SeekW(str, written, SLIM_SEEK_CUR, slim_nil);
		} else {
			ans = THStream_Write(str, in_val, in_vallen, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(written == in_vallen);
		}
		
		if (quote) {
			ans = THStream_Write(str, SLIM_T("\""), 1, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(written == 1);
		}
	}
	iTMIMEScriptor_IncTotal(self, len);
	
	return SLIM_E_OK;
}


/*
* write <CR><LF><CR><LF>
*
* inout-info may includes them. responsibility of its members are delegated to in_self.
*   -- boundary-info(it may there only when the content-type of current-part is multipart/hoge.)
*   -- transfer encoding
*   -- the encoding of body-entity
*/
slim_int
iTNmlScriptor_EndHeader(iTMIMEScriptor *iself, slim_opaque inout_info)
{
	TMIMEGenEHInfo *info = (TMIMEGenEHInfo*)inout_info;
	iTNmlScriptor *self = (iTNmlScriptor*)iself;
	THStream str;
	TString current, next;
	slim_int len, written;
	slim_bool ans = slim_false;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_info);
	
	next = (info) ? TMIMEGenEHInfo_Boundary(info) : slim_nil;
	len = 4; /* <CRLFCRLF> */
	
	if (iTMIMEScriptor_CurrentRest(iself) < len)
		goto final;
	
	/* get Header info */
	current = iTNmlScriptor_Boundary(self);
	if (current && next)
		TString_Delete(current);
	if (next) {
		iTNmlScriptor_SetBoundary(self, next);
		TMIMEGenEHInfo_SetBoundary(info, slim_nil);
		next = slim_nil;
	}
	iTNmlScriptor_SetTransferEncoding(self, TMIMEGenEHInfo_TransferEncoding(info));
	iTNmlScriptor_SetEntityEncoding(self, TMIMEGenEHInfo_EntityEncoding(info));
	
	
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		ans = THStream_Write(str, SLIM_T("\015\012\015\012"), 4, slim_false, &written);
		SLIM_ASSERT(ans == SLIM_E_OK);
		SLIM_ASSERT(written == 4);
	}
	iTMIMEScriptor_IncTotal(self, len);
	
final:
	if (next) TString_Delete(next);
	return SLIM_E_OK;
}


/*
* write per line.
* returns wrote length, and store consumed-length in out_cons.
*
* encode if need.
* folding line-limit
*/
typedef slim_int (*TransCode)(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons);
static slim_int body_asOriginal(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons);
static slim_int body_QP(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons);
static slim_int body_Base64(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons);
static slim_int body_decode_QP(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons);
static slim_int body_decode_Base64(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons);


slim_int
iTNmlScriptor_Body(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	iTNmlScriptor *self;
	TransCode func = slim_nil;
	slim_int entity_codec, trans_codec;
	
	SLIM_ASSERT(iself);
	SLIM_ASSERT(in_stream);
	
	SET_VAL(out_cons, 0);
	
	self = (iTNmlScriptor*)iself;
	entity_codec = iTNmlScriptor_EntityEncoding(self);
	trans_codec = iTNmlScriptor_TransferEncoding(self);
	
	switch (entity_codec) {
	case SLIM_MIMECODEC_7BIT:
		switch (trans_codec) {
		case SLIM_MIMECODEC_7BIT:
		case SLIM_MIMECODEC_8BIT:
			/* output as input, according to line-length */
			func = &body_asOriginal; break;
		case SLIM_MIMECODEC_QUOTED_PRINTABLE:
			func = &body_QP; break;
		case SLIM_MIMECODEC_BASE64:
			func = &body_Base64; break;
		default:			/* ugh!: not supported yet... */
			SLIM_DP(("iTNmlScriptor_Body : unknown TransferEncoding %d", trans_codec));
			break;
		}
		break;
		case SLIM_MIMECODEC_8BIT:
		case SLIM_MIMECODEC_BINARY:
			switch (trans_codec) {
			case SLIM_MIMECODEC_8BIT:	/* output as input */
			case SLIM_MIMECODEC_BINARY: /* output as input */
				func = &body_asOriginal; break;
			case SLIM_MIMECODEC_QUOTED_PRINTABLE:
				func = &body_QP; break;
			case SLIM_MIMECODEC_BASE64:
				func = &body_Base64; break;
			default:			/* ugh!: not supported yet... */
				SLIM_DP(("iTNmlScriptor_Body : illegal TransferEncoding %d", trans_codec));
				break;
			}
			break;
			case SLIM_MIMECODEC_QUOTED_PRINTABLE:
				switch (trans_codec) {
				case SLIM_MIMECODEC_8BIT:	/* decode QP */
					func = &body_decode_QP; break;
				case SLIM_MIMECODEC_QUOTED_PRINTABLE: /* output as input */
					func = &body_asOriginal; break;
				case SLIM_MIMECODEC_BASE64:
				default:			/* ugh!: not supported yet... */
					SLIM_DP(("iTNmlScriptor_Body : illegal TransferEncoding %d", trans_codec));
					break;
				}
				break;
				case SLIM_MIMECODEC_BASE64:
					switch (trans_codec) {
					case SLIM_MIMECODEC_8BIT:	/* decode */
					case SLIM_MIMECODEC_BINARY:	/* decode */
						func = &body_decode_Base64; break;
					case SLIM_MIMECODEC_BASE64: /* output as input */
						func = &body_asOriginal; break;
					case SLIM_MIMECODEC_QUOTED_PRINTABLE:
					default:			/* ugh!: not supported yet... */
						SLIM_DP(("iTNmlScriptor_Body : illegal TransferEncoding %d", trans_codec));
						break;
					}
					break;
					default:			/* ugh!: not supported yet... */
						SLIM_DP(("iTNmlScriptor_Body : unknown Entity Coding %d", entity_codec));
						break;
	}
	if (!func) return SLIM_E_GENERIC;
	return (*func)(iself, in_stream, in_off, out_cons);
}

static slim_int
body_asOriginal(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	THStream str;
	slim_char *ptr;
	slim_int ans, length, src_len, len, written;
	
	SLIM_ASSERT(in_stream);
	ans = THStream_LockReadWindow(in_stream, &ptr, &length, slim_nil);
	if (ans != SLIM_E_OK) return SLIM_E_WOULDBLOCK;
	
	src_len = length - in_off;
	len = SLIM_MIN(iTMIMEScriptor_CurrentRest(iself), src_len);
	
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		ans = THStream_Write(str, ptr+in_off, len, slim_false, &written);
		SLIM_ASSERT(ans == SLIM_E_OK);
		SLIM_ASSERT(len == written);
	}
	THStream_UnlockReadWindow(in_stream);
	
	iTMIMEScriptor_DecCurrentRest(iself, len);
	iTMIMEScriptor_IncTotal(iself, len);
	SET_VAL(out_cons, len);
	return (len == src_len) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;
}


extern slim_int slim_format_QP(slim_byte *in_src, slim_int in_src_len, slim_byte *out_dst, slim_int in_linelen, slim_char *in_eol, slim_int *out_cons);

static slim_int
body_QP(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	THStream str;
	iTNmlScriptor *self = (iTNmlScriptor*)iself;
	slim_char *ptr, *dst;
	slim_int ans, length, src_len, dst_len, cons;
	slim_int line_len, len;
	slim_int write_total = 0, cons_total = 0;
	slim_bool eod;
	
	SET_VAL(out_cons, 0);
	
	line_len = iTNmlScriptor_LineLength(self);
	if (iTMIMEScriptor_CurrentRest(iself) < line_len)
		return SLIM_E_WOULDBLOCK;
	
	SLIM_ASSERT(in_stream);
	ans = THStream_LockReadWindow(in_stream, &ptr, &length, &eod);
	if (ans != SLIM_E_OK) return SLIM_E_WOULDBLOCK;
	src_len = length - in_off;
	
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		ans = THStream_LockWriteWindow(str, &dst, &dst_len, slim_nil);
		if (ans != SLIM_E_OK) { /* ??? */
			goto final;
		}
	} else {
		dst = slim_nil; dst_len = SLIM_INT_MAX;
	}
	
	/* try scripting per line */
	while (src_len > 0) {
		len = slim_format_QP(ptr+in_off, src_len, slim_nil, line_len,
			SLIM_MIME_CRLF, &cons);
		if (dst_len < len)
			break;
		if (dst) {
			slim_format_QP(ptr+in_off, src_len, dst, line_len,
				SLIM_MIME_CRLF, slim_nil);
		}
		src_len -= cons; cons_total += cons; in_off += cons;
		iTMIMEScriptor_DecCurrentRest(iself, len);
		dst_len -= len; write_total += len;
		if (dst) dst += len;
	}
	if (str != slim_nil) {
		THStream_UnlockWriteWindow(str, slim_true, 0, write_total);
		THStream_SeekW(str, write_total, SLIM_SEEK_CUR, slim_nil);
	}
	
final:
	THStream_UnlockReadWindow(in_stream);
	iTMIMEScriptor_IncTotal(iself, write_total);
	SET_VAL(out_cons, cons_total);
	SLIM_ASSERT(src_len >= 0);
	return (src_len == 0) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;
}


extern slim_int slim_format_base64(slim_char *out_buf, slim_char *in_s, slim_int in_len, slim_char *in_base64_table, slim_int in_fill_column, slim_char *in_eol_code);

static slim_int
body_Base64(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	THStream str;
	iTNmlScriptor *self = (iTNmlScriptor*)iself;
	slim_char *ptr, *dst;
	slim_int ans, length, src_len, dst_len, written;
	slim_int line_len, cons_max, len;
	slim_int write_total = 0, cons_total = 0;
	slim_bool eod;
	
	SET_VAL(out_cons, 0);
	
	line_len = iTNmlScriptor_LineLength(self);
	if (iTMIMEScriptor_CurrentRest(iself) < line_len)
		return SLIM_E_WOULDBLOCK;
	
	SLIM_ASSERT(in_stream);
	ans = THStream_LockReadWindow(in_stream, &ptr, &length, &eod);
	if (ans != SLIM_E_OK) return SLIM_E_WOULDBLOCK;
	src_len = length - in_off;
	
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		ans = THStream_LockWriteWindow(str, &dst, &dst_len, slim_nil);
		if (ans != SLIM_E_OK) { /* ??? */
			goto final;
		}
	} else {
		dst = slim_nil; dst_len = SLIM_INT_MAX;
	}
	
	/* try scripting per line */
	cons_max = (line_len>>2)*3;
	while (src_len > 0 && dst_len > line_len+2) {
		len = SLIM_MIN(cons_max, src_len);
		written = slim_format_base64(dst, ptr+in_off, len, slim_nil,
			line_len, SLIM_MIME_CRLF);
		if (written == 0) { /* would block */
			break;
		}
		src_len -= len; cons_total += len; in_off += len;
		iTMIMEScriptor_DecCurrentRest(iself, written);
		dst_len -= written; write_total += written;
		if (dst) dst += written;
	}
	if (str != slim_nil) {
		THStream_UnlockWriteWindow(str, slim_true, 0, write_total);
		THStream_SeekW(str, write_total, SLIM_SEEK_CUR, slim_nil);
	}
	
final:
	THStream_UnlockReadWindow(in_stream);
	iTMIMEScriptor_IncTotal(iself, write_total);
	SET_VAL(out_cons, cons_total);
	SLIM_ASSERT(src_len >= 0);
	return (src_len == 0) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;
}

static slim_int
body_decode_QP(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
#if 1
	SLIM_DP(("body_decode_QP(0x%08x, 0x%08x, %d, 0x%08x) : not implemented yet.",
		iself, in_stream, in_off, out_cons));
	
	return SLIM_E_GENERIC;
#else
	THStream str;
	slim_char *ptr;
	slim_int ans, length, src_len, len, written;
	slim_bool eod;
	
	SLIM_ASSERT(in_stream);
	ans = THStream_LockWindow(in_stream, &ptr, &length, &eod, slim_true);
	if (ans != SLIM_E_OK) return SLIM_E_WOULDBLOCK;
	
	src_len = length - in_off;
	len = SLIM_MIN(iTMIMEScriptor_CurrentRest(iself), src_len);
	
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		ans = THStream_Write(str, ptr, len, eod, &written);
		SLIM_ASSERT(len == written);
	}
	THStream_UnlockWindow(in_stream, slim_true, 0, &length, slim_true);
	
	iTMIMEScriptor_IncTotal(iself, len);
	SET_VAL(out_cons, len);
	return SLIM_E_OK;
#endif
}

static slim_int
body_decode_Base64(iTMIMEScriptor *iself, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
#if 1
	SLIM_DP(("body_decode_Base64(0x%08x, 0x%08x, %d, 0x%08x) : not implemented yet.",
		iself, in_stream, in_off, out_cons));
	
	return SLIM_E_GENERIC;
#else
	THStream str;
	slim_char *ptr;
	slim_int ans, length, src_len, len, written;
	slim_bool eod;
	
	SLIM_ASSERT(in_stream);
	ans = THStream_LockWindow(in_stream, &ptr, &length, &eod, slim_true);
	if (ans != SLIM_E_OK) return SLIM_E_WOULDBLOCK;
	
	src_len = length - in_off;
	len = SLIM_MIN(iTMIMEScriptor_CurrentRest(iself), src_len);
	
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		ans = THStream_Write(str, ptr, len, eod, &written);
		SLIM_ASSERT(len == written);
	}
	THStream_UnlockWindow(in_stream, slim_true, 0, &length, slim_true);
	
	iTMIMEScriptor_IncTotal(iself, len);
	SET_VAL(out_cons, len);
	return SLIM_E_OK;
#endif
}


/*
* write <CR><LF>--boundary(--)<CR><LF> if boundary there.
* (if no boundary settled, write <CR><LF>.)
*
* inout-info may includes them.
*   -- EOM : the boolean wheteher EndOfCurrentMultipart or not.
*   -- Boundary : if EOM==true, Previous boundary was settled.
*/
SLIM_PRIVATE SLIM_ROM slim_char* SLIM_ROM cSlim_MIMEBoundaryBar = SLIM_T("--");

slim_int
iTNmlScriptor_EndCurrentPart(iTMIMEScriptor *iself, slim_opaque inout_info)
{
#if 1
	iTNmlScriptor *self = (iTNmlScriptor*)iself;
	TMIMEEPInfo *info;
	THStream str;
	slim_char *ptr;
	TString bound = slim_nil;
	slim_int ans, written, type, len = 0;
	slim_bool body, eom = slim_false;
	slim_bool next_bound = slim_false;
	SLIM_ASSERT(self);
	
	info = (TMIMEEPInfo*)inout_info;
	SLIM_ASSERT(info);
	body = TMIMEEPInfo_HasBody(info);
	type = TMIMEEPInfo_Type(info);
	switch (type) {
	case SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY:
		eom = slim_true; break;
	case SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY_NEXT:
		eom = slim_true; next_bound = slim_true; break;
	case SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY_EMPTY:
		eom = slim_true; body = slim_true; break;
	case SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY:
		break;
	case SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY_EMPTY:
		break;
	default: /* ignore it */
		return SLIM_E_OK;
	}

	if (body) { /* write <CRLF> */
		len += 2;
	}
	bound = TMIMEEPInfo_Boundary(info);
	if (!bound) {
		SLIM_ASSERT(0);
		return SLIM_E_GENERIC; /* something wrong */
	}
	len += 2+TString_Length(bound); /* --(boundary) */
	if (eom) { /* --<CRLF> */
		len += 4;
	}
	if(next_bound)
		len += 2;

	if (iTMIMEScriptor_CurrentRest(iself) < len) {
		return SLIM_E_WOULDBLOCK;
	}
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		if (body) {
			ans = THStream_Write(str, SLIM_T("\015\012"), 2, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(2 == written);
		}
		if (bound) {
			ans = THStream_Write(str, SLIM_T("--"), 2, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(2 == written);
			ptr = TString_Lock(bound);
			ans = THStream_Write(str, ptr, TString_Length(bound), slim_false, &written);
			TString_Unlock(bound);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(slim_strlen(ptr) == written);
		}
		if (bound && eom) {
			ans = THStream_Write(str, SLIM_T("--\015\012"), 4, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(4 == written);
		}
		if(next_bound){
			ans = THStream_Write(str, SLIM_T("\015\012"), 2, slim_false, &written);
		}
	}
	iTMIMEScriptor_IncTotal(iself, len);
	
	return SLIM_E_OK;

#else
	iTNmlScriptor *self = (iTNmlScriptor*)iself;
	TMIMEEPInfo *info;
	THStream str;
	slim_char *ptr;
	TString current, upper = slim_nil;
	slim_int ans, written, len = 0;
	slim_bool up, body, eom;
	
	SLIM_ASSERT(self);
	
	info = (TMIMEEPInfo*)inout_info;
	SLIM_ASSERT(info);
	body = TMIMEEPInfo_HasBody(info);
	eom = (TMIMEEPInfo_Type(info) == SLIM_MIMEEPINFO_TYPE_ENDMULTIPART);
	up = (TMIMEEPInfo_Type(info) == SLIM_MIMEEPINFO_TYPE_MULTIPARTUPSTAIRS);
	current = iTNmlScriptor_Boundary(self);
	if (up) {
		eom = slim_true;
		upper = TMIMEEPInfo_Boundary(info);
	}
	if (body) { /* write <CRLF> */
		len += 2;
	}
	if (current) {
		len = 2+TString_Length(current); /* -- */
		if (eom) len += 4; /* --<CRLF> */
	}
	if (upper) { /* <CRLF>--(upper-boundary) */
		len += 4+TString_Length(upper);
	}
	if (iTMIMEScriptor_CurrentRest(iself) < len) {
		return SLIM_E_WOULDBLOCK;
	}
	str = iTMIMEScriptor_Stream(iself);
	if (str) {
		if (body) {
			ans = THStream_Write(str, SLIM_T("\015\012"), 2, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(2 == written);
		}
		if (current) {
			ans = THStream_Write(str, SLIM_T("--"), 2, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(2 == written);
			ptr = TString_Lock(current);
			ans = THStream_Write(str, ptr, slim_strlen(ptr), slim_false, &written);
			TString_Unlock(current);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(slim_strlen(ptr) == written);
		}
		if (current && eom) {
			ans = THStream_Write(str, SLIM_T("--\015\012"), 4, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(4 == written);
		}
		if (upper) { /* <CRLF>--(upper-boundary) */
			ans = THStream_Write(str, SLIM_T("\015\012--"), 4, slim_false, &written);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(4 == written);
			ptr = TString_Lock(upper);
			ans = THStream_Write(str, ptr, slim_strlen(ptr), slim_false, &written);
			TString_Unlock(upper);
			SLIM_ASSERT(ans == SLIM_E_OK);
			SLIM_ASSERT(slim_strlen(ptr) == written);
		}
	}
	iTMIMEScriptor_IncTotal(iself, len);
	
	return SLIM_E_OK;
#endif
}


/* reciter */
SLIM_PRIVATE slim_bool
iTNmlReciter_Initialize(iTMIMEReciter *iself)
{
	iTNmlReciter *self = (iTNmlReciter*)iself;
	SLIM_ASSERT(self);
	
	return slim_true;
}

SLIM_PRIVATE void
iTNmlReciter_Finalize(iTMIMEReciter *self)
{
	SLIM_ASSERT(self);
	
	/* finalize original members */
}

SLIM_PRIVATE slim_int
iTNmlReciter_Recite(iTMIMEReciter *iself)
{
	iTNmlReciter *self = (iTNmlReciter*)iself;
	TMIMEIterator iter, *iterp;
	TMIMEGenerator gen;
	iTMIMEGenerator *igen;
	TMIMEGeneratorClass *gen_class;
	slim_bool ans;
	slim_int res = SLIM_E_GENERIC;
	
	SLIM_ASSERT(self);
	
	gen = iTMIMEReciter_Generator(iself);
	if (!gen) return res;
	igen = TMIMEGenerator_Lock(gen); /* for safe... */
	gen_class = iTMIMEGenerator_Class(igen);
	if (!gen_class) goto final;
	
	switch (iTMIMEReciter_State(iself)) {
	case SLIM_MIMERECITER_STATE_UNREADY: /* verify members */
		if (!iTMIMEReciter_MIMEData(iself))
			break;
		iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_START);
		/* go through */
	case SLIM_MIMERECITER_STATE_START:
		ans = TMIMEIterator_Initialize(&iter, iTMIMEReciter_MIMEData(iself));
		if (!ans) break;
		iTMIMEReciter_SetIterator(iself, &iter);
		iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_MIMEVERSION);
		/* go through */
	case SLIM_MIMERECITER_STATE_MIMEVERSION:
		SLIM_ASSERT(gen_class->fReciteVersion);
		if (gen_class->fReciteVersion) {
			res = (*gen_class->fReciteVersion)(igen, slim_nil);
			if (res == SLIM_E_OK) {
				iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_HEADER);
				iTMIMEReciter_SetLocalState(iself, 0);
				iTNmlReciter_SetCurrentPos(self, 0);
				iTNmlReciter_SetMinorPos(self, -1);
				res = SLIM_E_WOULDBLOCK;
			}
			break;
		}
		iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_HEADER);
		/* else, go through */
	case SLIM_MIMERECITER_STATE_HEADER:
		SLIM_ASSERT(gen_class->fReciteHeaderIS);
		SLIM_ASSERT(gen_class->fReciteHeaderII);
		SLIM_ASSERT(gen_class->fReciteHeaderSS);
		SLIM_ASSERT(gen_class->fEndHeader);
		{
			TMIMEHeaders headers;
			TMIMEParams params;
			slim_char *name, *val;
			slim_int name_len, val_len, charset;
			slim_int cur_pos, minor;
			slim_int foo, bar;
			
			foo = TMIMEIterator_GetMIMEHeaders(iTMIMEReciter_Iterator(iself), &headers);
			if (foo < 0) { /* something wrong */
				res = SLIM_E_GENERIC;
				break;
			}
			
			cur_pos = iTNmlReciter_CurrentPos(self);
			minor = iTNmlReciter_MinorPos(self);
			switch (iTMIMEReciter_LocalState(iself)) {
			case 0: /* header */
				if (foo <= cur_pos) { /* end header part */
					iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_ENDHEADER);
					res = SLIM_E_WOULDBLOCK;
					break;
				}
				name = TMIMEHeaders_LockName(&headers, cur_pos, &name_len);
				val = TMIMEHeaders_LockValue(&headers, cur_pos, &val_len, &charset);
				if (name && val) {
					res = (*gen_class->fReciteHeaderSS)(igen, SLIM_MIMESCRIPTOR_ID_HEADER,
						name, name_len, val, val_len,
						charset);
					if (res == SLIM_E_OK) {
						iTMIMEReciter_SetLocalState(iself, 1);
						iTNmlReciter_SetMinorPos(self, 0);
						res = SLIM_E_WOULDBLOCK;
					}
				}
				if (name) TMIMEHeaders_UnlockName(&headers, cur_pos);
				if (val) TMIMEHeaders_UnlockValue(&headers, cur_pos);
				break;
				
			case 1: /* params */
				bar = TMIMEHeaders_GetMIMEParams(&headers, cur_pos, &params);
				if (bar <= minor) { /* end current params */
					iTMIMEReciter_SetLocalState(iself, 0);
					iTNmlReciter_IncCurrentPos(self, 1);
					res = SLIM_E_WOULDBLOCK;
					break;
				}
				name = TMIMEParams_LockName(&params, minor, &name_len);
				val = TMIMEParams_LockValue(&params, minor, &val_len, &charset);
				if (name && val) {
					res = (*gen_class->fReciteHeaderSS)(igen, SLIM_MIMESCRIPTOR_ID_PARAMETER,
						name, name_len, val, val_len,
						charset);
					if (res == SLIM_E_OK) {
						if (bar <= minor+1) { /* */
							iTMIMEReciter_SetLocalState(iself, 0);
							iTNmlReciter_IncCurrentPos(self, 1);
						} else {
							iTNmlReciter_IncMinorPos(self, 1);
						}
						res = SLIM_E_WOULDBLOCK;
					}
				}
				if (name) TMIMEParams_UnlockName(&params, minor);
				if (val) TMIMEParams_UnlockValue(&params, minor);
				break;
			}
		}
		break;
		
	case SLIM_MIMERECITER_STATE_ENDHEADER:
		SLIM_DP(("here comes #end-header#"));
		{
			TMIMEHeaders headers;
			TMIMEParams params;
			TMIMEGenEHInfo info;
			TString bound = slim_nil;
			slim_byte *tmp;
			slim_int foo, bar, ent_chset, ent_codec;
			slim_short trs_chset, trs_codec;
			
			iterp = iTMIMEReciter_Iterator(iself);
			/* ready headers */
			foo = TMIMEIterator_GetMIMEHeaders(iterp, &headers);
			if (foo <= 0) {
				res = SLIM_E_GENERIC; break;
			}
			/* set transfer-encoding and entity-encoding */
			bar = TMIMEHeaders_FindHeaderName(&headers,
				SLIM_T("content-transfer-encoding"), 25);
			trs_codec = SLIM_MIMECODEC_7BIT; /* ugh!: */
			if (bar >= 0) {
				TMIMEHeaders_ValueID(&headers, bar, slim_nil, &trs_codec);
			}
			TMIMEGenEHInfo_SetTransferEncoding(&info, trs_codec);
			
			tmp = TMIMEIterator_LocateBody(iterp, slim_nil, &ent_chset, &ent_codec);
			if (!tmp) {
				ent_chset = SLIM_CHARSET_US_ASCII; /* ugh!: */
				ent_codec = SLIM_MIMECODEC_7BIT; /* ugh!: */
			} else {
				TMIMEIterator_UnlocateBody(iterp);
			}
			TMIMEGenEHInfo_SetEntityCharset(&info, ent_chset);
			TMIMEGenEHInfo_SetEntityEncoding(&info, ent_codec);
			
			bar = TMIMEHeaders_FindHeaderName(&headers, SLIM_T("content-type"), 12);
			if (bar < 0) {
				res = SLIM_E_GENERIC; break;
			}
			/* get charset */
			trs_chset = SLIM_CHARSET_US_ASCII;
			foo = TMIMEHeaders_GetMIMEParams(&headers, bar, &params);
			if (foo > 0) {
				bar = TMIMEParams_FindParamName(&params, SLIM_T("charset"), 7);
				if (bar >= 0) {
					TMIMEParams_ValueID(&params, bar, slim_nil, &trs_chset);
				}
			}
			TMIMEGenEHInfo_SetTransferCharset(&info, trs_chset);
			
			/* get boundary */
			foo = TMIMEIterator_GetSelfBoundary(iterp, &bound);
			if (foo == SLIM_E_NOMEM) break;
			if (foo == SLIM_E_OK && !bound) { /* current part is multipart/hoge */
				foo = TMIMEIterator_GetParentsBoundary(iterp, &bound);
				if (foo == SLIM_E_NOMEM) break;
			}
			
			TMIMEGenEHInfo_SetBoundary(&info, bound);
			
			res = (*gen_class->fEndHeader)(igen, (slim_opaque)&info);
			if (res == SLIM_E_OK) {
				iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_BODY);
				iTNmlReciter_SetCurrentPos(self, 0);
				iTNmlReciter_SetMinorPos(self, 0);
				res = SLIM_E_WOULDBLOCK;
			}
		}
		break;
		
	case SLIM_MIMERECITER_STATE_BODY:
		SLIM_DP(("here comes #body#"));
		{
			slim_char *body;
			slim_int body_len, charset, codec, cons;
			TLockedMemStreamClass class;
			THLockedMemStream str;
			
			iterp = iTMIMEReciter_Iterator(iself);
			
			body = TMIMEIterator_LockBody(iterp, &body_len, &charset, &codec);
			if (body && body_len >= 0) {
				/* ready stream */
				LockedMemStream_Initialize(&class);	  
				str = HLockedMemStream_New(&class);
				if (!str) {
					LockedMemStream_Finalize(&class);	  
					TMIMEIterator_UnlockBody(iterp);
					res = SLIM_E_NOMEM;
					break;
				}
				THLockedMemStream_SetBuffer(str, body, body_len, body_len);
				res = (*gen_class->fAppendBody)(igen, str,
					iTNmlReciter_CurrentPos(self), &cons);
				THStream_Delete(str);
				LockedMemStream_Finalize(&class);	  
				if (cons > 0) iTNmlReciter_IncCurrentPos(self, cons);
				if (res == SLIM_E_OK) {
					iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_ENDBODY);
					res = SLIM_E_WOULDBLOCK;
				}
			} else { /* no body there... */
				SLIM_DP(("no body there."));
				iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_ENDBODY);
				res = SLIM_E_WOULDBLOCK;
			}
			if (body) TMIMEIterator_UnlockBody(iterp);
		}
		break;
		
	case SLIM_MIMERECITER_STATE_ENDBODY:
		{
			TMIMEEPInfo info;
			TString str;
			void *foo;
			slim_int tmp, len;
			slim_bool next, par = slim_false, next_start = slim_false;
			
			iterp = iTMIMEReciter_Iterator(iself);
			TMIMEEPInfo_Tidy(&info);
			
			/*
			* check body
			*/
			foo = TMIMEIterator_LocateBody(iterp, &len, slim_nil, slim_nil);
			if (!foo) {
				len = 0;
			} else {
				TMIMEIterator_UnlocateBody(iterp);
			}
			TMIMEEPInfo_SetHasBody(&info, len != 0);
			/*
			* check whether current-part is multipart/hoge or not.
			*/
			tmp = TMIMEIterator_GetSelfBoundary(iterp, &str);
			if (tmp != SLIM_E_OK) {
				res = tmp; break;
			}
			if (str) { /* I'm a multipart/hoge. */
				TString_Delete(str);
				if (TMIMEIterator_VisitFirstChild(iterp)) {
					TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART);
					TMIMEIterator_VisitParent(iterp);
				} else {
					TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY_EMPTY);
					tmp = TMIMEIterator_GetSelfBoundary(iterp, &str);
					if (tmp != SLIM_E_OK) {
						res = tmp; goto final;
					}
					if (!str) { /*  something wrong */
						res = SLIM_E_INVAL; goto final;
					}
					TMIMEEPInfo_SetpBoundary(&info, &str);
				}
				goto end_currentpart;
			}
			
			/*
			* check next-part and parent-part.
			* if next-part there, must dump boundary.
			* if no parts there next, check parent-part.
			*   if parent-part is "multipart/hoge", must dump end-current-multipart.
			*/
			res = SLIM_E_WOULDBLOCK;
			
			next = TMIMEIterator_VisitNext(iterp);
			if (next) {
				TMIMEIterator_VisitPrev(iterp); /* back */
			} else { /* its the last child */
				par = TMIMEIterator_VisitParent(iterp);
				if (par) {
					next_start = TMIMEIterator_VisitNext(iterp);
					if (next_start) {
						TMIMEIterator_VisitPrev(iterp); /* back */
					}
					TMIMEIterator_VisitLastChild(iterp); /* back */
				}
			}
			
			if (next) {
				TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART);
			} else if (par) {
				if (next_start) {
					TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_MULTIPARTUPSTAIRS);
					tmp = TMIMEIterator_GetGranmasBoundary(iterp, &str);
					if (tmp != SLIM_E_OK) {
						res = tmp; goto final;
					}
					if (!str) { /*  something wrong */
						res = SLIM_E_INVAL; goto final;
					}
					TMIMEEPInfo_SetpBoundary(&info, &str);
				} else {
					TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_ENDMULTIPART);
				}
			} else {			/* end final part */
				TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_ENDSINGLEPART);
				res = SLIM_E_OK;
			}
			
end_currentpart:
			res = (*gen_class->fEndCurrentPart)(igen, (slim_opaque)&info);
			if (TMIMEEPInfo_Type(&info) == SLIM_MIMEEPINFO_TYPE_OPENBOUNDARY_EMPTY) {
				TMIMEEPInfo_SetType(&info, SLIM_MIMEEPINFO_TYPE_CLOSEBOUNDARY_EMPTY);
				res = (*gen_class->fEndCurrentPart)(igen, (slim_opaque)&info);
				
				str = TMIMEEPInfo_Boundary(&info);
				if (str)
					TString_Delete(str);
			}
			if (next_start) {
				str = TMIMEEPInfo_Boundary(&info);
				if (str)
					TString_Delete(str);
			}
			if (res == SLIM_E_OK) {
				iTMIMEReciter_SetState(iself, SLIM_MIMERECITER_STATE_HEADER);
				iTNmlReciter_SetCurrentPos(self, 0);
				iTNmlReciter_SetMinorPos(self, 0);
			}
		}
		break;
		
	case SLIM_MIMERECITER_STATE_DONE:
		res = SLIM_E_OK;
		break;
		
	default:
		SLIM_DP(("iTNmlReciter : illegal state %d", iTMIMEReciter_State(iself)));
		break;
  }
final:
  TMIMEGenerator_Unlock(gen);
  return res;
}


/* generator */
SLIM_PRIVATE slim_bool
iTNmlGenerator_Initialize(iTMIMEGenerator *iself)
{
	iTNmlGenerator *self = (iTNmlGenerator*)iself;
	
	SLIM_ASSERT(self);
	
	/* create Scriptor and reciter, and set them. */
	iTMIMEGenerator_SetScriptorClass(iself, (TMIMEScriptorClass*)&cSlim_NmlScriptor);
	iTMIMEGenerator_SetReciterClass(iself, (TMIMEReciterClass*)&cSlim_NmlReciter);
	
	return slim_true;
}

void
iTNmlGenerator_Finalize(iTMIMEGenerator *self)
{
	SLIM_ASSERT(self);
	
	/* finalize original members */
}

slim_int
iTNmlGenerator_Progress(iTMIMEGenerator *self)
{
	iTMIMEReciter *reciter;
	slim_int res = SLIM_E_GENERIC;
	slim_int state;
	
	reciter = iTMIMEGenerator_IReciter(self);
	SLIM_ASSERT(reciter);
	do {
		res = iTMIMEReciter_Recite(reciter);
		state = iTMIMEReciter_State(reciter);
	} while (res == SLIM_E_OK && state != SLIM_MIMERECITER_STATE_DONE);
	return res;
}

/* callbacks from reciter. returns continue or stop */
slim_int
iTNmlGenerator_ReciteVersion(iTMIMEGenerator *self, slim_opaque in_version)
{
	return iTMIMEScriptor_ScriptVersion(iTMIMEGenerator_IScriptor(self), in_version);
}

slim_int
iTNmlGenerator_ReciteHeaderII(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_short in_val_reg, slim_short in_val_id)
{
	SLIM_DP(("iTmlGenerator_ReciteHeaderII(0x%08x, %d, %d, %d, %d) : not implemented yet.",
		self, in_mode, in_name_id, in_val_reg, in_val_id));
	
	return SLIM_E_GENERIC;
}

slim_int
iTNmlGenerator_ReciteHeaderIS(iTMIMEGenerator *self, slim_int in_mode, slim_int in_name_id, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	SLIM_DP(("iTmlGenerator_ReciteHeaderIS(0x%08x, %d, %d, 0x%08x, %d, &d) : not implemented yet.",
		self, in_mode, in_name_id, in_val, in_vallen, in_valchset));
	
	return SLIM_E_GENERIC;
}

slim_int
iTNmlGenerator_ReciteHeaderSS(iTMIMEGenerator *self, slim_int in_mode, slim_char *in_name, slim_int in_namelen, slim_char *in_val, slim_int in_vallen, slim_int in_valchset)
{
	return iTMIMEScriptor_ScriptHeaderSS(iTMIMEGenerator_IScriptor(self), in_mode,
		in_name, in_namelen, in_val, in_vallen,
		in_valchset);
}

slim_int
iTNmlGenerator_EndHeader(iTMIMEGenerator *self, slim_opaque inout_info)
{
	return iTMIMEScriptor_EndHeader(iTMIMEGenerator_IScriptor(self), inout_info);
}

slim_int
iTNmlGenerator_AppendBody(iTMIMEGenerator *self, THStream in_stream, slim_int in_off, slim_int *out_cons)
{
	return iTMIMEScriptor_ScriptBody(iTMIMEGenerator_IScriptor(self), in_stream,
		in_off, out_cons);
}

slim_int
iTNmlGenerator_EndCurrentPart(iTMIMEGenerator *self, slim_opaque inout_info)
{
	return iTMIMEScriptor_EndCurrentPart(iTMIMEGenerator_IScriptor(self),
		inout_info);
}


/* API */
TMIMEGenerator
NormalMIMEGenerator_New(void)
{
	return MIMEGenerator_New((TMIMEGeneratorClass*)&cSlim_NmlGenerator);
}

void
TNormalMIMEGenerator_Delete(TMIMEGenerator self)
{
	TMIMEGenerator_Delete(self);
}

slim_bool
TNormalMIMEGenerator_SetMIMEData(TMIMEGenerator self, TMIMEData in_data)
{
	return TMIMEGenerator_SetMIMEData(self, in_data);
}

void
TNormalMIMEGenerator_SetStream(TMIMEGenerator self, THStream in_stream)
{
	TMIMEGenerator_SetStream(self, in_stream);
}

slim_int
TNormalMIMEGenerator_GetWrittenLength(TMIMEGenerator self)
{
	return TMIMEGenerator_GetWrittenLength(self);
}

slim_int
TNormalMIMEGenerator_Progress(TMIMEGenerator self)
{
	return TMIMEGenerator_Progress(self);
}
