/*
	slim_page_save_mht.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PAGESAVE_MHT

/* util */
slim_bool
slim_mime_isSpace(slim_char *in_buf,slim_int in_len)
{
	if (in_buf == slim_nil) return slim_false;
	if(in_len < 1) return slim_false;
	if (*in_buf == SLIM_C(' ')){
		return slim_true;
	}
	return slim_false;
}

slim_bool
slim_mime_isWSP(slim_char *in_buf,slim_int in_len)
{
	if (in_buf == slim_nil) return slim_false;
	if(in_len < 1) return slim_false;
	if ((*in_buf == SLIM_C(' ')) || (*in_buf == SLIM_C('\t'))){
		return slim_true;
	}
	return slim_false;
}

slim_bool
slim_mime_isControl(slim_char *in_buf,slim_int in_len)
{
	if (in_buf == slim_nil) return slim_false;
	if(in_len < 1) return slim_false;
	/* NUL...SPACE | DEL */
	if (*in_buf <= 31 || *in_buf == 127) return slim_true;
	return slim_false;
}

slim_bool
slim_mime_isTSpecialChar(slim_char *in_buf,slim_int in_len)
{
	if (in_buf == slim_nil) return slim_false;
	if(in_len < 1) return slim_false;
	if (*in_buf == SLIM_C('(') 
		|| *in_buf == SLIM_C(')')
		|| *in_buf == SLIM_C('<') 
		|| *in_buf == SLIM_C('>') 
		|| *in_buf == SLIM_C('@') 
		|| *in_buf == SLIM_C(',') 
		|| *in_buf == SLIM_C(';') 
		|| *in_buf == SLIM_C(':') 
		|| *in_buf == SLIM_C('\\') 
		|| *in_buf == SLIM_C('"') 
		|| *in_buf == SLIM_C('[') 
		|| *in_buf == SLIM_C(']') 
		|| *in_buf == SLIM_C('?') 
		|| *in_buf == SLIM_C('=') ){
		return slim_true;
	}
	return slim_false;
}

slim_int
slim_mime_isEndOfLine(slim_char *in_buf,slim_int in_len)
{
	if (in_buf == slim_nil) return slim_false;
	if (in_len < 1) return slim_false;
	if (in_buf[0] == SLIM_MIME_CR) {
		if ((in_len >= 2) && (in_buf[1] == SLIM_MIME_LF)){
			return 2;
		}else{
			return 1;
		}
	}if (in_buf[0] == SLIM_MIME_LF) {
		return 1;
	}
	return 0;
}

slim_bool
slim_mime_isBoundary(slim_char *in_buf, slim_int in_len,
	slim_char *in_boundary, slim_int in_boundary_len)
{
	if(in_len < (in_boundary_len + 2)){
		return slim_false;
	}
	if(!(in_buf[0] == SLIM_C('-') && in_buf[1] == SLIM_C('-')))
		return slim_false;
	if(!slim_ss_prefix_ss(in_buf + 2, in_len-2, in_boundary, in_boundary_len))
		return slim_false;

	return slim_true;
}

slim_bool
slim_mime_isEndBoundary(slim_char *in_buf, slim_int in_len,
	slim_char *in_boundary, slim_int in_boundary_len)
{
	slim_char *p;
	slim_int rest_len;
	if(in_len < SLIM_MIME_CRLF_LEN){
		return slim_false;
	}
	in_len -= SLIM_MIME_CRLF_LEN;
	if(in_len < (in_boundary_len + 2)){
		return slim_false;
	}else if(in_len < (in_boundary_len + 4)){
		p = in_buf;
		rest_len = in_len;
	}else{
		if(!(in_buf[0] == SLIM_C('-') && in_buf[1] == SLIM_C('-'))){
			return slim_false;
		}
		p = in_buf + 2;
		rest_len = in_len - 2;
	}
	if(!slim_ss_prefix_ss(p, rest_len, in_boundary, in_boundary_len))
		return slim_false;
	if(!(p[in_boundary_len ] == SLIM_C('-') &&
		 p[in_boundary_len + 1] == SLIM_C('-')))
		return slim_false;
	
	return slim_true;
}

/* skip */
slim_int
slim_mime_skipWSPs(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	while(rest_len > 0){
		if(slim_mime_isWSP(p,rest_len)){
			p++;
			rest_len--;
		}else{
			break;
		}
	}
	return p - in_buf;
}

slim_int
slim_mime_skipLogical1Char(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	if (in_buf == slim_nil) return 0; /* XXX */
	if(in_len < 1) return 0;
	len = slim_mime_isEndOfLine(p, rest_len);
	if (len > 0) {
		p += len; rest_len -= len;
		if (slim_mime_isWSP(p,rest_len)) {
			return len + slim_mime_skipWSPs(p, rest_len);
		}
		return len;
	}
	return 1;
}

slim_int
slim_mime_skipLinarSpace(slim_char *in_buf, slim_int in_len)
{
	return slim_mime_skipWSPs(in_buf, in_len);
}

slim_int
slim_mime_skipQText(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;

	if (in_buf == slim_nil) return 0;

	while(rest_len > 0){
		if( 		*p == SLIM_C('"') ||
			*p == SLIM_C('\\')
		) break;
		len = slim_mime_skipLogical1Char(p,rest_len);
		p += len; 
		rest_len -= len;
	}
	return p - in_buf;
}

slim_int
slim_mime_skipQuotedPair(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;

	if (in_buf == slim_nil) return 0;
	if(in_len < 1) return 0;
	if (*p != '\\') return 0;
	len = slim_mime_skipLogical1Char(p,rest_len);
	p += len; 
	rest_len -= len;
	len = slim_mime_skipLogical1Char(p,rest_len);
	p += len; 
	rest_len -= len;
	return p - in_buf;
}

slim_int
slim_mime_skipQuotedString(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	if (in_buf == slim_nil) return 0;
	if (*p != SLIM_C('"')) goto error;
	len = slim_mime_skipLogical1Char(p, rest_len);
	p += len; 
	rest_len -= len;
	while(rest_len > 0){
		if(*p == SLIM_C('"')) break;
		len = slim_mime_skipQText(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		len = slim_mime_skipQuotedPair(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		goto error;
	}
	if(rest_len > 0){
		p++;
	}
	return p - in_buf;
error:
		return 0;
}

slim_int
slim_mime_skipComment(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	if (in_buf == slim_nil) return 0;
	
	if (*p != SLIM_C('(')) goto error;
	len = slim_mime_skipLogical1Char(p, rest_len);
	p += len;
	rest_len -= len;

	while(rest_len > 0){
		if(*p == SLIM_C(')')) break;
		len = slim_mime_skipCText(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		len = slim_mime_skipQuotedPair(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		len = slim_mime_skipComment(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		goto error;
	}
	len = slim_mime_skipLogical1Char(p, rest_len);
	p += len; rest_len -= len;
	return p - in_buf;
	
error:
	return 0;
}

slim_int
slim_mime_skipCommentOrSpace(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	if (in_buf == slim_nil) return 0;
	
	while(rest_len > 0) {
		len = slim_mime_skipComment(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		len = slim_mime_skipLinarSpace(p, rest_len);
		if (len) {
			p += len; rest_len -= len;
			continue;
		}
		/* then space or comment end */
		break;
	}
	return p - in_buf;
}

slim_int
slim_mime_skipCText(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	if (in_buf == slim_nil) return 0;
	
	while(rest_len > 0){
		if( *p == SLIM_C('(') || 
				*p == SLIM_C(')') || 
				*p == SLIM_C('\\')	){
			break;
		}
		len = slim_mime_skipLogical1Char(p, rest_len);
		p += len; rest_len -= len;
	}
	return p - in_buf;
}

slim_int
slim_mime_skipOHToken(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	if (in_buf == slim_nil) return 0;
	while(rest_len > 0){
		if(
				(slim_mime_isControl(p,rest_len)) 		||
				(slim_mime_isSpace(p,rest_len)) 			||
				(slim_mime_isTSpecialChar(p,rest_len))
			){
			break;
		}
		len = slim_mime_skipLogical1Char(p, rest_len);
		p += len;
		rest_len -= len;
	}
	return p - in_buf;
}

/* these two functions must be called after */
/* all header parameters are READ.					*/
slim_int
slim_mime_parseOHParam(slim_char *in_buf, slim_int in_len,
	slim_char **out_param, slim_int *out_param_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	slim_char *param;
	slim_int param_len;
	
	if (in_buf == slim_nil) return 0;
	
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	len = slim_mime_skipOHToken(p, rest_len);
	if(!len)
		return 0;
	param = p; param_len = len;
	p += len; rest_len -= len;
	
	if(*p == SLIM_C(';') && rest_len > 0){
		p ++; rest_len --;
	}
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	if(out_param){
		*out_param = param;
	}
	if(out_param_len){
		*out_param_len = param_len;
	}
	return p - in_buf;
}

slim_int
slim_mime_parseOHSubParam(slim_char *in_buf, slim_int in_len,
	slim_char **out_name,slim_int *out_name_len,
	slim_char **out_value,slim_int *out_value_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	slim_char *name,*value;
	slim_int name_len,value_len;
	if (in_buf == slim_nil) return 0;
	
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	len = slim_mime_skipOHToken(p, rest_len);
	if(!len)
		return 0;
	name = p; name_len = len;
	p += len; rest_len -= len;
	
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	if (*p != SLIM_C('=')){
		return 0;
	}else{
		p++; len --;
	}
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	
	len = slim_mime_skipOHToken(p, rest_len);
	if(len > 0){
		value = p; value_len = len;
		p += len; rest_len -= len;
	}else{
		len = slim_mime_skipQuotedString(p, rest_len);
		if (!len)
			return 0;
		value = p + 1;	value_len = len - 2;
		p += len; rest_len -= len;
	}
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	if(*p == SLIM_C(';') && rest_len > 0){
		p ++; rest_len--;
	}
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	
	if (out_name) {
		*out_name = name;
		if (out_name_len) {
			*out_name_len = name_len;
		}
	}
	if (out_value) {
		*out_value = value;
	}
	if (out_value_len) {
		*out_value_len = value_len;
	}
	return p - in_buf;
}

slim_int
slim_mime_parseRawParam(slim_char *in_buf, slim_int in_len,
	slim_char **out_param, slim_int *out_param_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	slim_char *param;
	slim_int param_len;
	
	if (in_buf == slim_nil) return 0;
	
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	param = p;param_len = rest_len;
	
	if(!rest_len)
		return 0;
	p += len; rest_len -= len;
	if(out_param){
		*out_param = param;
	}
	if(out_param_len){
		*out_param_len = param_len;
	}
	return p - in_buf;
}

slim_int
slim_mime_parseIDParam(slim_char *in_buf, slim_int in_len,
	slim_char **out_param, slim_int *out_param_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	slim_char *param;
	slim_int param_len;
	
	if (in_buf == slim_nil) return 0;
	
	len = slim_mime_skipCommentOrSpace(p, rest_len);
	p += len; rest_len -= len;
	if(*p != SLIM_C('<')) return 0;
	p++; rest_len--;
	param = p;len = 0;
	while(len < rest_len){
		if(*p == SLIM_C('>')) break;
		p++;
		len++;
	}
	if(len == rest_len){
		return 0;
	}
	param_len = len;
	p += len; rest_len -= len;
	if(out_param){
		*out_param = param;
	}
	if(out_param_len){
		*out_param_len = param_len;
	}
	return p - in_buf;
}

/* calc */
slim_int
slim_mime_calcLineLength(slim_char *in_buf,slim_int in_len,slim_bool *is_eol)
{
	slim_char *p;
	slim_int rest_len,len;
	slim_bool ret = slim_false;

	SLIM_ASSERT(in_buf != slim_nil);

	p = in_buf;
	rest_len = in_len;
	while(rest_len > 0){
		len = slim_mime_isEndOfLine(p, rest_len);
		if(len == 2){
			p += len;
			rest_len -= len;
			ret = slim_true;
			break;
		}
		p++;
		rest_len--;
	}
	if(is_eol) *is_eol = ret;
	return p - in_buf;
}

enum
{
	HEADER_STATE_NAME,
	HEADER_STATE_VALUE,
	HEADER_STATE_VALUE_FOLDING,
	HEADER_STATE_END,
	HEADER_STATES
};

slim_int
slim_mime_calcHeaderLength(
	slim_char *in_buf,slim_int in_len,slim_int in_state,
	slim_char **out_name,slim_int *out_name_len,
	slim_char **out_value,slim_int *out_value_len,
	slim_int *out_state)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len,len;
	slim_int state = in_state;
	slim_char *pHBegin = in_buf;
	slim_char *pVBegin = in_buf;

	SLIM_ASSERT(in_state >= 0 && in_state < HEADER_STATES);

	if(out_name) *out_name = slim_nil;
	if(out_name_len) *out_name_len = -1;
	if(out_value) *out_value = slim_nil;
	if(out_value_len) *out_value_len = -1;
	while(rest_len > 0){
		switch(state){
		case HEADER_STATE_NAME:
			if(p == pHBegin){
				len = slim_mime_isEndOfLine(p, rest_len);
				if(len > 0){
					if(out_state) *out_state = HEADER_STATE_END;
					return len;
				}else if(slim_mime_isWSP(p,rest_len)){
					p++;
					rest_len--;
					pVBegin = p;
					state = HEADER_STATE_VALUE_FOLDING;
					break;
				}
			}
			if( slim_isalnum(*p) || ( *p == SLIM_C('-')) ) {
				p++;
				rest_len--;
			}else if((*p) == SLIM_C(':')){
				if(out_name) *out_name = pHBegin;
				if(out_name_len) *out_name_len = p - pHBegin;
				p++;
				rest_len--;
				pVBegin = p;
				state = HEADER_STATE_VALUE;
				break;
			}else{
				return SLIM_E_GENERIC;
			}
		break;
		case HEADER_STATE_VALUE:
		case HEADER_STATE_VALUE_FOLDING:
			len = slim_mime_isEndOfLine(p, rest_len);
			if(len > 0){
				if(out_value) *out_value = pVBegin;
				if(out_value_len) *out_value_len = p - pVBegin;
				p += len;
				rest_len -= len;
				if(out_state) *out_state = HEADER_STATE_NAME;
				return p - in_buf;
			}else{
				p++;
				rest_len--;
			}
		break;
		case HEADER_STATE_END:
			return SLIM_E_OK;
		break;
		default:
			SLIM_ASSERT(slim_false);
		break;
		}
	}
	if(out_state) *out_state = state;
	switch(state){
	case HEADER_STATE_NAME:
		return pHBegin - in_buf;
	break;
	case HEADER_STATE_VALUE:
	case HEADER_STATE_VALUE_FOLDING:
		if(out_value) *out_value = pVBegin;
		if(out_value_len) *out_value_len = p - pVBegin;
		return p - in_buf;
	break;
	case HEADER_STATE_END:
		return SLIM_E_OK;
	break;
	default:
		return SLIM_E_GENERIC;
	break;
	}
}
/*---------------------------------------------------*/

slim_int
slim_mime_oneline_7bit_decode(
	slim_char *in_buf, slim_int in_read_len,
	slim_char *out_buf,slim_int *out_write_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_read_len;
	slim_int offset, len;
	slim_bool eol;
	
	offset = 0;
	len = slim_mime_calcLineLength(p,rest_len,&eol);
	if( ( out_buf != slim_nil ) && eol) {
		offset += slim_format_ss(out_buf + offset, p, len - SLIM_MIME_CRLF_LEN);
		offset += slim_format_char(out_buf + offset,SLIM_MIME_LF);
	} else {
		len = 0;
	}
	if(out_write_len) *out_write_len = offset;
	p += len; rest_len -= len;
	return p - in_buf;
}

slim_int 
slim_mime_oneline_decode(
	slim_char *in_buf,slim_int in_read_len,slim_int in_codec,
	TMimeCodecData out_buf,slim_int in_size,slim_int *out_write_len)
{
	slim_char *p;
	slim_int rlen,wlen;
	TMimeCodecData result = slim_nil;
	if(out_buf == slim_nil){
		goto error;
	}
	result = TMimeCodecData_NewSS(in_buf,in_read_len);
	if(result == slim_nil){
		goto error;
	}
	p = TMimeCodecData_Lock(result);
	switch(in_codec){
	case SLIM_MIME_CODEC_7BIT:
	case SLIM_MIME_CODEC_8BIT:
	case SLIM_MIME_CODEC_BINARY:
		rlen = slim_mime_oneline_7bit_decode(in_buf, in_read_len,p, &wlen);
	break;
	case SLIM_MIME_CODEC_QUOTED_PRINTABLE:
		rlen = slim_quotedprintable_decode_oneline(in_buf, in_read_len,p, &wlen);
	break;
	case SLIM_MIME_CODEC_BASE64:
		rlen = slim_base64_decode_oneline(in_buf, in_read_len,p, &wlen);
	break;
	default:
		wlen = 0;
		rlen = 0;
	break;
	}
	if(rlen == 0){
		TMimeCodecData_Unlock(result);
		goto error;
	}
	TMimeCodecData_AppendSS(out_buf,in_size,p,wlen);
	TMimeCodecData_Unlock(result);
	TMimeCodecData_Delete(result);
	
	if(out_write_len) *out_write_len = wlen;
	return rlen;

error:
	if(result != slim_nil){
		TMimeCodecData_Delete(result);
	}
	if(out_write_len) *out_write_len = 0;
	return 0;
}

TMimeCodecData 
TMimeCodecData_NewSS(slim_char *in_buf,slim_int in_len)
{
	slim_vhandle obj;
	void *p;
	if(in_buf == slim_nil) return slim_nil;
	obj = slim_vhandle_alloc(in_len);
	if(obj == slim_nil){
		return slim_nil;
	}
	p = TMimeCodecData_Lock(obj);
	slim_memcpy(p,in_buf,in_len);
	
	TMimeCodecData_Unlock(obj);
	return (TMimeCodecData)obj;
}

void TMimeCodecData_Delete(TMimeCodecData self)
{
	if(self == slim_nil) return;
	slim_vhandle_free((slim_vhandle)self);
}

slim_bool
TMimeCodecData_AppendSS(TMimeCodecData self,slim_int offset,
	slim_char *in_buf,slim_int in_len)
{
	slim_char *p;
	if(self == slim_nil) return slim_false;
	if (!slim_vhandle_realloc(self, offset + in_len)){
		return slim_false;
	}
	p = TMimeCodecData_Lock(self);
	slim_memcpy(p + offset,in_buf,in_len);
	TMimeCodecData_Unlock(self);
	return slim_true;
}

slim_bool
TMimeCodecData_AppendTS(TMimeCodecData self,
	slim_int offset,TMimeCodecData in_data,slim_int in_len)
{
	slim_char *p;
	slim_int ret;
	if(in_data == slim_nil) return slim_false;
	p = TMimeCodecData_Lock(in_data);
	ret = TMimeCodecData_AppendSS(self,offset,p,in_len);
	TMimeCodecData_Unlock(in_data);
	return ret;
}

/*----------------------------------------------*/
TMimeMessageHeaderParameter 
MimeMessageHeaderParameter_New(
	slim_char *in_name,slim_int in_name_len,
	slim_char *in_value,slim_int in_value_len)
{
	slim_vhandle obj;
	piTMimeMessageHeaderParameter p;
	TString name, value;

	obj = slim_vhandle_alloc(sizeof(iTMimeMessageHeaderParameter));
	if(obj == slim_nil){
		return slim_nil;
	}
	if(!in_name || in_name_len <= 0){
		slim_vhandle_free(obj);
		return slim_nil;
	}
	if(!in_value || in_value_len < 0){
		in_value = in_name;
		in_value_len = 0;
	}
	p = TMimeMessageHeaderParameter_Lock(obj);
	name = p->fName = String_NewSS(in_name, in_name_len);
	value = p->fValue = String_NewSS(in_value, in_value_len);
	TMimeMessageHeaderParameter_Unlock(obj);
	if((name == slim_nil) || (value == slim_nil)){
		slim_vhandle_free(obj);
		return slim_nil;
	}
	return (TMimeMessageHeaderParameter)obj;
}

void 
TMimeMessageHeaderParameter_Delete(TMimeMessageHeaderParameter self)
{
	piTMimeMessageHeaderParameter p;
	if(!self) return;
	p = TMimeMessageHeaderParameter_Lock(self);
	TString_Delete(p->fName);
	TString_Delete(p->fValue);
	TMimeMessageHeaderParameter_Unlock(self);
	slim_vhandle_free((slim_vhandle)self);
}

TMimeMessageHeader 
MimeMessageHeader_New(slim_char *in_s,slim_int in_len)
{
	slim_vhandle obj;
	piTMimeMessageHeader p;
	obj = slim_vhandle_alloc(sizeof(iTMimeMessageHeader));
	if(obj == slim_nil){
		return slim_nil;
	}
	if(!in_s || in_len <= 0){
		slim_vhandle_free(obj);
		return slim_nil;
	}
	p = TMimeMessageHeader_Lock(obj);
	p->fName = String_NewSS(in_s, in_len);
	if(!p->fName) goto ERROR;
	p->fValue = String_NewSS(SLIM_T(""), 0);
	if(!p->fValue) goto ERROR;
	if(!TObjectList_Initialize(&p->fParameters)) goto ERROR;
	p->fIsParseDone = slim_false;
	TMimeMessageHeader_Unlock(obj);
	return (TMimeMessageHeader)obj;

ERROR:
	if(p->fName) TString_Delete(p->fName);
	if(p->fValue) TString_Delete(p->fValue);
	TMimeMessageHeader_Unlock(obj);
	slim_vhandle_free(obj);
	return slim_nil;
}

void 
TMimeMessageHeader_Delete(TMimeMessageHeader self)
{
	piTMimeMessageHeader p;
	TOpaqueList *list;
	TListVisit visit;
	TMimeMessageHeaderParameter *pPar;
	if(!self) return;
	p = TMimeMessageHeader_Lock(self);
	list = &p->fParameters;
	if(TOpaqueList_BeginVisit(list,slim_pix_nil,&visit)){
		pPar = (TMimeMessageHeaderParameter *)TOpaqueList_VisitFirst(list,&visit);
		if(pPar){
			TMimeMessageHeaderParameter_Delete(*pPar);
		}
		while(pPar){
			pPar = (TMimeMessageHeaderParameter *)TOpaqueList_VisitNext(list,&visit);
			if(pPar){
				TMimeMessageHeaderParameter_Delete(*pPar);
			}
		}
		TOpaqueList_EndVisit(list,&visit);
	}
	TOpaqueList_MakeEmpty(list);
	TOpaqueList_Finalize(list);
	TString_Delete(p->fName);
	TString_Delete(p->fValue);
	TMimeMessageHeader_Unlock(self);
	slim_vhandle_free((slim_vhandle)self);
}

slim_bool
TMimeMessageHeader_AppendValue(TMimeMessageHeader self,
	slim_char *in_value,slim_int in_value_len)
{
	slim_bool ret;
	piTMimeMessageHeader p;
	if(!self) return slim_false;
	p = TMimeMessageHeader_Lock(self);
	ret = TString_AppendSS(p->fValue,in_value,in_value_len);
	TMimeMessageHeader_Unlock(self);
	return ret;
}

static slim_pix 
iTMimeMessageHeader_Append(piTMimeMessageHeader p,
	slim_char *in_name,slim_int in_name_len,
	slim_char *in_value,slim_int in_value_len)
{
	slim_pix pix;
	TOpaqueList *list;
	TMimeMessageHeaderParameter par;
	if(!p) return slim_pix_nil;
	list = &p->fParameters;
	par = MimeMessageHeaderParameter_New(
		in_name,in_name_len,
		in_value,in_value_len);
	if(par){
		pix = TOpaqueList_Append(list,(slim_opaque)par);
	}else{
		pix = slim_pix_nil;
	}
	return pix;
}

slim_pix 
TMimeMessageHeader_Append(TMimeMessageHeader self,
	slim_char *in_name,slim_int in_name_len,
	slim_char *in_value,slim_int in_value_len)
{
	slim_pix pix;
	piTMimeMessageHeader p;
	if(!self) return slim_pix_nil;
	p = TMimeMessageHeader_Lock(self);
	pix = iTMimeMessageHeader_Append(p,
		in_name,in_name_len,in_value,in_value_len);
	TMimeMessageHeader_Unlock(self);
	return pix;
}

TString 
TMimeMessageHeader_SearchParameter(TMimeMessageHeader self,
	slim_char *in_name,slim_int in_name_len)
{
	piTMimeMessageHeader p;
	TOpaqueList *list;
	TListVisit visit;
	TMimeMessageHeaderParameter *pPar;
	piTMimeMessageHeaderParameter pParameter;
	TString value = slim_nil;
	if(!self) return slim_nil;
	p = TMimeMessageHeader_Lock(self);
	list = &p->fParameters;
	if(TOpaqueList_BeginVisit(list,slim_pix_nil,&visit)){
		pPar = (TMimeMessageHeaderParameter *)TOpaqueList_VisitFirst(list,&visit);
		if(pPar){
			pParameter = TMimeMessageHeaderParameter_Lock(*pPar);
			if(!slim_strncmp_nocase(in_name, TString_Locate(pParameter->fName), in_name_len)){
				value = pParameter->fValue;
			}
			TString_Unlocate(pParameter->fName);
			TMimeMessageHeaderParameter_Unlock(*pPar);
		}
		if(value == slim_nil){
			while(pPar){
				pPar = (TMimeMessageHeaderParameter *)TOpaqueList_VisitNext(list,&visit);
				if(pPar){
					pParameter = TMimeMessageHeaderParameter_Lock(*pPar);
					if(!slim_strncmp_nocase(in_name, TString_Locate(pParameter->fName), in_name_len)){
						value = pParameter->fValue;
					}
					TString_Unlocate(pParameter->fName);
					TMimeMessageHeaderParameter_Unlock(*pPar);
					if(value) break;
				}
			}
		}
		TOpaqueList_EndVisit(list,&visit);
	}
	TMimeMessageHeader_Unlock(self);
	return value;
}

static slim_int
iTMimeMessageHeader_ParseAsOH(piTMimeMessageHeader self,
	slim_char *in_par,slim_int in_len)
{
	slim_int ret = 0;
	slim_char *p = in_par;
	slim_int rest_len = in_len;
	slim_char *pn,*pv,*param;
	slim_int len,nl,vl,param_len;
	len = slim_mime_parseOHParam(p, rest_len, &param, &param_len);
	if(len == 0){
		return 0;
	}
	if(iTMimeMessageHeader_Append(self,param,param_len,slim_nil,0) == slim_pix_nil){
		return SLIM_E_GENERIC;
	}
	ret++;
	p += len; rest_len -= len;
	
	while(rest_len > 0){
		len = slim_mime_parseOHSubParam(
			p,rest_len,&pn,&nl,&pv,&vl);
		if(len == 0) break;
		p += len;
		rest_len -= len;
		if(iTMimeMessageHeader_Append(self,pn,nl,pv,vl) == slim_pix_nil){
			return SLIM_E_GENERIC;
		}
		ret++;
	}
	return ret;
}

static slim_int
iTMimeMessageHeader_ParseAsRaw(piTMimeMessageHeader self,
	slim_char *in_par,slim_int in_len)
{
	slim_char *param;
	slim_int len,param_len;
	len = slim_mime_parseRawParam(in_par, in_len, &param, &param_len);
	if(len == 0){
		return 0;
	}
	if(iTMimeMessageHeader_Append(self,param,param_len,slim_nil,0) == slim_pix_nil){
		return SLIM_E_GENERIC;
	}
	return 1;
}

static slim_int
iTMimeMessageHeader_ParseAsID(piTMimeMessageHeader self,
	slim_char *in_par,slim_int in_len)
{
	slim_char *param;
	slim_int len,param_len;
	len = slim_mime_parseIDParam(in_par, in_len, &param, &param_len);
	if(len == 0){
		return 0;
	}
	if(iTMimeMessageHeader_Append(self,param,param_len,slim_nil,0) == slim_pix_nil){
		return SLIM_E_GENERIC;
	}
	return 1;
}

slim_int 
TMimeMessageHeader_ParseByProc(TMimeMessageHeader self,TMimeMessageHeaderParseProc in_proc)
{
	slim_int ret;
	piTMimeMessageHeader pMH;
	slim_char *p;
	slim_int rest_len;
	if(self == slim_nil) return 0;
	if(in_proc == slim_nil) return 0;
	pMH = TMimeMessageHeader_Lock(self);
	if(!pMH->fValue) goto error;
	if(pMH->fIsParseDone) goto error;
	rest_len = TString_Length(pMH->fValue);
	p = TString_Lock(pMH->fValue);
	ret = (in_proc)(pMH,p,rest_len);
	TString_Unlock(pMH->fValue);
	pMH->fIsParseDone = ret;
	TMimeMessageHeader_Unlock(self);
	return ret;
error:
	TMimeMessageHeader_Unlock(self);
	return 0;
}

/* MimeHeader */
TMimeHeader 
MimeHeader_New(void)
{
	slim_vhandle obj;
	piTMimeHeader p;
	obj = slim_vhandle_alloc(sizeof(iTMimeHeader));
	if(obj == slim_nil){
		return slim_nil;
	}
	p = TMimeHeader_Lock(obj);
	if(!TObjectList_Initialize(&p->fMessageHeaders)) goto ERROR;
	p->fState = 0;
	p->fMH = slim_nil;
	TMimeHeader_Unlock(obj);
	return (TMimeHeader)obj;

ERROR:
	TMimeHeader_Unlock(obj);
	slim_vhandle_free(obj);
	return slim_nil;
}

void 
TMimeHeader_Delete(TMimeHeader self)
{
	piTMimeHeader p;
	TOpaqueList *list;
	TListVisit visit;
	TMimeMessageHeader *pMH;
	if(!self) return;
	p = TMimeHeader_Lock(self);
	list = &p->fMessageHeaders;
	if(TOpaqueList_BeginVisit(list,slim_pix_nil,&visit)){
		pMH = (TMimeMessageHeader *)TOpaqueList_VisitFirst(list,&visit);
		if(pMH){
			TMimeMessageHeader_Delete(*pMH);
		}
		while(pMH){
			pMH = (TMimeMessageHeader *)TOpaqueList_VisitNext(list,&visit);
			if(pMH){
				TMimeMessageHeader_Delete(*pMH);
			}
		}
		TOpaqueList_EndVisit(list,&visit);
	}
	TOpaqueList_MakeEmpty(list);
	TOpaqueList_Finalize(list);
	TMimeHeader_Unlock(self);
	slim_vhandle_free((slim_vhandle)self);
}

slim_pix 
TMimeHeader_Append(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len)
{
	slim_pix pix;
	TOpaqueList *list;
	piTMimeHeader p;
	TMimeMessageHeader mh;
	if(!self) return slim_pix_nil;
	p = TMimeHeader_Lock(self);
	list = &p->fMessageHeaders;
	mh = MimeMessageHeader_New(
		in_name,in_name_len);
	if(mh){
		pix = TOpaqueList_Append(list,(slim_opaque)mh);
		p->fMH = mh;
	}else{
		pix = slim_pix_nil;
	}
	TMimeHeader_Unlock(self);
	return pix;
}

slim_bool
TMimeHeader_AppendValue(TMimeHeader self,
	slim_char *in_value,slim_int in_value_len)
{
	slim_bool ret;
	piTMimeHeader p;
	TMimeMessageHeader mh;
	if(self == slim_nil) return slim_false;
	p = TMimeHeader_Lock(self);
	mh = p->fMH;
	ret = TMimeMessageHeader_AppendValue(mh,in_value,in_value_len);
	TMimeHeader_Unlock(self);
	return ret;
}

void 
TMimeHeader_SetState(TMimeHeader self,slim_int in_state)
{
	piTMimeHeader p;
	if(self == slim_nil) return;
	p = TMimeHeader_Lock(self);
	p->fState = in_state;
	TMimeHeader_Unlock(self);
}

slim_int 
TMimeHeader_GetState(TMimeHeader self)
{
	slim_int ret;
	piTMimeHeader p;
	if(self == slim_nil) return slim_false;
	p = TMimeHeader_Lock(self);
	ret = p->fState;
	TMimeHeader_Unlock(self);
	return ret;
}

TMimeMessageHeader 
TMimeHeader_Search(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len)
{
	piTMimeHeader p;
	TOpaqueList *list;
	TListVisit visit;
	TMimeMessageHeader *pMH;
	piTMimeMessageHeader piMH;
	TMimeMessageHeader value = slim_nil;
	if(!self) return slim_nil;
	p = TMimeHeader_Lock(self);
	list = &p->fMessageHeaders;
	if(TOpaqueList_BeginVisit(list,slim_pix_nil,&visit)){
		pMH = (TMimeMessageHeader *)TOpaqueList_VisitFirst(list,&visit);
		if(pMH){
			piMH = TMimeMessageHeader_Lock(*pMH);
			if(!slim_strncmp_nocase(in_name, TString_Locate(piMH->fName), in_name_len)){
				value = *pMH;
			}
			TString_Unlocate(piMH->fName);
			TMimeMessageHeader_Unlock(*pMH);
		}
		if(value == slim_nil){
			while(pMH){
				pMH = (TMimeMessageHeader *)TOpaqueList_VisitNext(list,&visit);
				if(pMH){
					piMH = TMimeMessageHeader_Lock(*pMH);
					if(!slim_strncmp_nocase(in_name, TString_Locate(piMH->fName), in_name_len)){
						value = *pMH;
					}
					TString_Unlocate(piMH->fName);
					TMimeMessageHeader_Unlock(*pMH);
					if(value) break;
				}
			}
		}
		TOpaqueList_EndVisit(list,&visit);
	}
	TMimeMessageHeader_Unlock(self);
	return value;
}

TString 
TMimeHeader_SearchParameter(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len,
	slim_char *in_parname,slim_int in_parname_len)
{
	TMimeMessageHeader mh;
	TString value;
	mh = TMimeHeader_Search(self,in_name,in_name_len);
	if(!mh) return slim_nil;
	value = TMimeMessageHeader_SearchParameter(mh,in_parname,in_parname_len);
	return value;
}

TString 
TMimeHeader_SearchNth(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len,slim_int in_n)
{
	TMimeMessageHeader header;
	piTMimeMessageHeader p;
	slim_pix pix;
	TString value = slim_nil;
	TOpaqueList *list;
	TListVisit visit;
	TMimeMessageHeaderParameter *pPar;
	piTMimeMessageHeaderParameter pParameter;
	
	header = TMimeHeader_Search(self,in_name,in_name_len);
	if(header == slim_nil){
		return slim_nil;
	}
	p = TMimeMessageHeader_Lock(header);
	list = &p->fParameters;
	pix = TOpaqueList_Nth(list,in_n);
	if(pix == slim_pix_nil) goto ERROR;
	
	if(TOpaqueList_BeginVisit(list,slim_pix_nil,&visit)){
		pPar = (TMimeMessageHeaderParameter *)TOpaqueList_VisitAt(list,pix,&visit);
		if(pPar){
			pParameter = TMimeMessageHeaderParameter_Lock(*pPar);
			value = pParameter->fName;
			TMimeMessageHeaderParameter_Unlock(*pPar);
		}
		TOpaqueList_EndVisit(list,&visit);
	}
	TMimeMessageHeader_Unlock(header);
	return value;
ERROR:
	TMimeMessageHeader_Unlock(header);
	return slim_nil;
}

slim_int 
TMimeHeader_ParseAsOH(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len)
{
	return TMimeHeader_ParseByProc(self,in_name,in_name_len,
		iTMimeMessageHeader_ParseAsOH);
}

slim_int 
TMimeHeader_ParseAsRaw(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len)
{
	return TMimeHeader_ParseByProc(self,in_name,in_name_len,
		iTMimeMessageHeader_ParseAsRaw);
}

slim_int 
TMimeHeader_ParseAsID(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len)
{
	return TMimeHeader_ParseByProc(self,in_name,in_name_len,
		iTMimeMessageHeader_ParseAsID);
}

slim_int TMimeHeader_ParseByProc(TMimeHeader self,
	slim_char *in_name,slim_int in_name_len,
	TMimeMessageHeaderParseProc in_proc)
{
	TMimeMessageHeader mh;
	slim_int ret;
	if(in_proc == slim_nil) return 0;
	mh = TMimeHeader_Search(self,in_name,in_name_len);
	if(!mh) return SLIM_E_GENERIC;
	ret = TMimeMessageHeader_ParseByProc(mh,in_proc);
	return ret;
}

slim_bool 
TMimeHeader_IsMultiPart(TMimeHeader self)
{
	TString contenttype;
	slim_char *p;
	slim_bool ret;
	contenttype = TMimeHeader_GetContentType(self);
	if(contenttype == slim_nil){
		return slim_false;
	}
	p = TString_Locate(contenttype);
	if(slim_strncmp_nocase(SLIM_T("multipart/"), p, 10) != 0){
		ret = slim_false;
	}else{
		ret = slim_true;
	}
	TString_Unlocate(contenttype);
	return ret;
}

slim_int 
TMimeHeader_GetCodec(TMimeHeader self)
{
	TString codec;
	slim_char *p;
	slim_int ret;
	codec = TMimeHeader_GetContentTransferEncoding(self);
	if(codec == slim_nil){
		return SLIM_MIME_CODEC_7BIT;
	}
	p = TString_Locate(codec);
	if(slim_strncmp_nocase(SLIM_T("7bit"), p, 4) == 0){
		ret = SLIM_MIME_CODEC_7BIT;
	}else if(slim_strncmp_nocase(SLIM_T("8bit"), p, 4) == 0){
		ret = SLIM_MIME_CODEC_8BIT;
	}else if(slim_strncmp_nocase(SLIM_T("binary"), p, 6) == 0){
		ret = SLIM_MIME_CODEC_BINARY;
	}else if(slim_strncmp_nocase(SLIM_T("quoted-printable"), p, 16) == 0){
		ret = SLIM_MIME_CODEC_QUOTED_PRINTABLE;
	}else if(slim_strncmp_nocase(SLIM_T("base64"), p, 6) == 0){
		ret = SLIM_MIME_CODEC_BASE64;
	}else{
		ret = SLIM_MIME_CODEC_EXTENSION;
	}
	TString_Unlocate(codec);
	return ret;
}

slim_int 
TMimeHeader_ParseHeader(TMimeHeader self,
	slim_char *in_buf, slim_int in_len)
{
	slim_char *p,*name,*value;
	slim_int rest_len;
	slim_int len,name_len,value_len;
	slim_int state;
	slim_pix pix;
	if(self == slim_nil) return SLIM_E_GENERIC;
	p = in_buf;
	rest_len = in_len;
	state = TMimeHeader_GetState(self);

	len = slim_mime_calcHeaderLength(p,rest_len,state,
		&name,&name_len,&value,&value_len,&state);
	if(name){
		pix = TMimeHeader_Append(self,name,name_len);
		if(pix == slim_pix_nil){
			return SLIM_E_GENERIC;
		}
	}
	if(value){
		if(!TMimeHeader_AppendValue(self,value,value_len)){
			return SLIM_E_GENERIC;
		}
	}
	TMimeHeader_SetState(self,state);
	return len;
}

/*------------------------------------------------------*/
/* MimeContent */
TMimeContent 
TMimeContent_New(void)
{
	slim_vhandle obj;
	piTMimeContent p;
	obj = slim_vhandle_alloc(sizeof(iTMimeContent));
	if(obj == slim_nil){
		return slim_nil;
	}
	p = TMimeContent_Lock(obj);
	p->fRefCount = 0;
	p->fSize = 0;
	p->fBody = slim_nil;
	TMimeContent_Unlock(obj);
	return (TMimeContent)obj;
}
void 
TMimeContent_Delete(TMimeContent self)
{
	piTMimeContent p;
	if(self == slim_nil) return;
	p = TMimeContent_Lock(self);
	if(p->fRefCount == 0){
		if(p->fBody) TString_Delete(p->fBody);
	}
	TMimeContent_Unlock(self);
	slim_vhandle_free((slim_vhandle)self);
}

slim_bool 
TMimeContent_AppendSS(TMimeContent self,
	slim_char *in_buf,slim_int in_len,slim_int in_codec)
{
	slim_bool ret = slim_true;
	piTMimeContent p;
	slim_int rlen,wlen;
	p = TMimeContent_Lock(self);
	if(p->fBody == slim_nil){
		p->fBody = TMimeCodecData_NewSS(SLIM_T(""),0);
		p->fSize = 0;
	}
	rlen = slim_mime_oneline_decode(in_buf,in_len,in_codec,p->fBody,p->fSize,&wlen);
	if (rlen == 0) {
		TMimeContent_Unlock(self);
		return slim_false;
	}
	p->fSize += wlen;
	TMimeContent_Unlock(self);
	return ret;
}

slim_bool 
TMimeContent_MoveBody(TMimeContent self,TMimeCodecData *dst)
{
	piTMimeContent p;

	if (self == slim_nil)
		return slim_false;

	p = TMimeContent_Lock(self);
	if(p->fBody && dst){
		*dst = p->fBody;
		p->fRefCount++;
	}
	TMimeContent_Unlock(self);

	return slim_true;
}

slim_int 
TMimeContent_GetSize(TMimeContent self)
{
	piTMimeContent p;
	slim_int size;
	if (self == slim_nil)
		return -1;
	p = TMimeContent_Locate(self);
	size = p->fSize;
	TMimeContent_Unlocate(self);
	return size;
}

/* MimeContainer */

static slim_int
TMimeContainer_MakeURLByLocation(TMimeContainer self, TURLString *out_url)
{
	TString location;

	if (out_url)
		*out_url = slim_nil;
	location = TMimeContainer_GetContentLocation(self);
	if (location == slim_nil)
		return SLIM_E_NOTFOUND;
	if (out_url == slim_nil)
		return SLIM_E_OK;
	*out_url = URLString_NewTS(location);
	if (*out_url == slim_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
TMimeContainer_MakeURLByContentID(TMimeContainer self, TURLString *out_url)
{
	TString cid;
	slim_char *buf;
	slim_int len;

	if (out_url)
		*out_url = slim_nil;
	cid = TMimeContainer_GetContentID(self);
	if (cid == slim_nil)
		return SLIM_E_NOTFOUND;
	if (out_url == slim_nil)
		return SLIM_E_OK;
	len = TString_Length(cid);
	buf = slim_memory_alloc(len + 4);
	if (buf) {
		slim_memcpy(buf, SLIM_T("cid:"), 4);
		slim_memcpy(buf + 4, TString_Locate(cid), len); 
		TString_Unlocate(cid);
		*out_url = URLString_NewSS(buf, len + 4);
		slim_memory_free(buf);
	}
	if (*out_url == slim_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
TMimeContainer_MakeURLByMessageID(TMimeContainer self, TURLString *out_url)
{
	TString mid;
	slim_char *buf;
	slim_int len;

	if (out_url)
		*out_url = slim_nil;
	mid = TMimeContainer_GetMessageID(self);
	if (mid == slim_nil)
		return SLIM_E_NOTFOUND;
	if (out_url == slim_nil)
		return SLIM_E_OK;
	len = TString_Length(mid);
	buf = slim_memory_alloc(len + 4);
	if (buf) {
		slim_memcpy(buf, SLIM_T("mid:"), 4);
		slim_memcpy(buf + 4, TString_Locate(mid), len); 
		TString_Unlocate(mid);
		*out_url = URLString_NewSS(buf, len + 4);
		slim_memory_free(buf);
	}
	if (*out_url == slim_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
TMimeContainer_MakeURL(TMimeContainer self, slim_int in_index, TURLString *out_url)
{
	slim_int err, len;
	slim_char name[10];

	err = TMimeContainer_MakeURLByLocation(self, out_url);
	if (err != SLIM_E_NOTFOUND)
		return err;
	err = TMimeContainer_MakeURLByContentID(self, out_url);
	if (err != SLIM_E_NOTFOUND)
		return err;
	err = TMimeContainer_MakeURLByMessageID(self, out_url);
	if (err != SLIM_E_NOTFOUND)
		return err;

	if (out_url) {
		*out_url = slim_nil;
		if (in_index >= 0) {
			/* Ugh!: */
			len = slim_format_uint(name, in_index);
			*out_url = URLString_NewSS(name, len);
			if (*out_url == slim_nil)
				return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_NOTFOUND;
}

TMimeContainer 
TMimeContainer_New(TMimeHeader in_header)
{
	slim_vhandle obj;
	piTMimeContainer p;
	TMimeContent content;
	if(in_header == slim_nil) return slim_nil;
	content = TMimeContent_New();
	if(content == slim_nil) return slim_nil;
	obj = slim_vhandle_alloc(sizeof(iTMimeContainer));
	if(obj == slim_nil){
		TMimeContent_Delete(content);
		return slim_nil;
	}
	p = TMimeContainer_Lock(obj);
	p->fHeader = in_header;
	p->fContent = content;
	TMimeContainer_Unlock(obj);
	return (TMimeContainer)obj;
}

void 
TMimeContainer_Delete(TMimeContainer self)
{
	piTMimeContainer p;
	if(self == slim_nil) return;
	p = TMimeContainer_Lock(self);
	TMimeHeader_Delete(p->fHeader);
	TMimeContent_Delete(p->fContent);
	TMimeContainer_Unlock(self);
	slim_vhandle_free((slim_vhandle)self);
}

TString 
TMimeContainer_GetContentType(TMimeContainer self)
{
	TString type;
	piTMimeContainer p;
	TMimeHeader header;

	if (self == slim_nil)
		return slim_nil;

	p = TMimeContainer_Lock(self);
	header = p->fHeader;
	type = TMimeHeader_GetContentType(header);
	TMimeContainer_Unlock(self);
	return type;
}

slim_bool 
TMimeContainer_MoveContentBody(TMimeContainer self,TMimeCodecData *dst)
{
	slim_bool ret;
	piTMimeContainer p;
	TMimeContent content;

	if (self == slim_nil)
		return slim_false;

	p = TMimeContainer_Lock(self);
	content = p->fContent;
	ret = TMimeContent_MoveBody(content, dst);
	TMimeContainer_Unlock(self);

	return ret;
}

TString
TMimeContainer_GetHeaderValue(TMimeContainer self, slim_char *in_header_name, slim_int in_header_name_len)
{
	piTMimeContainer p;
	TString val = slim_nil;
	slim_int ret;

	if (self) {
		p = TMimeContainer_Lock(self);
		ret = TMimeHeader_ParseAsRaw(p->fHeader, in_header_name, in_header_name_len);
		if (ret != SLIM_E_GENERIC)
			val = TMimeHeader_SearchNth(p->fHeader, in_header_name, in_header_name_len, 0);
		TMimeContainer_Unlock(self);
	}
	return val;
}

TString
TMimeContainer_GetHeaderParameterValue(TMimeContainer self,
									   slim_char *in_header_name, slim_int in_header_name_len,
									   slim_char *in_param_name, slim_int in_param_name_len)
{
	piTMimeContainer p;
	TString val = slim_nil;
	slim_int ret;

	if (self) {
		p = TMimeContainer_Lock(self);
		ret = TMimeHeader_ParseAsRaw(p->fHeader, in_header_name, in_header_name_len);
		if (ret != SLIM_E_GENERIC) {
			val = TMimeHeader_SearchParameter(p->fHeader,
				in_header_name, in_header_name_len, in_param_name, in_param_name_len);
		}
		TMimeContainer_Unlock(self);
	}
	return val;
}

slim_bool
TMimeContainer_GetDate(TMimeContainer self, slim_time *out_time)
{
	TString date_str;
	slim_bool ok;

	SLIM_ASSERT(out_time);
	out_time->day = 0;
	out_time->msec = 0;

	date_str = TMimeContainer_GetHeaderValue(self, SLIM_T("Date"), 4);
	if (date_str == slim_nil)
		return slim_false;

	ok = slim_time_parse(TString_Locate(date_str), TString_Length(date_str),
						 SLIM_TIME_YEAR_CORRECT_DYNAMIC, out_time);
	TString_Unlocate(date_str);
	return ok;
}

slim_int 
TMimeContainer_GetLength(TMimeContainer self)
{
	slim_int len;
	piTMimeContainer p;
	TMimeContent content;

	if (self == slim_nil) 
		return -1;

	p = TMimeContainer_Lock(self);
	content = p->fContent;
	len = TMimeContent_GetSize(content);
	TMimeContainer_Unlock(self);

	return len;
}

TMimeHeader 
TMimeContainer_GetHeader(TMimeContainer self)
{
	TMimeHeader header;
	piTMimeContainer p;

	if (self == slim_nil)
		return 0;

	p = TMimeContainer_Lock(self);
	header = p->fHeader;
	TMimeContainer_Unlock(self);

	return header;
}

slim_bool 
TMimeContainer_AppendContentSS(TMimeContainer self, slim_char *in_buf, slim_int in_len, slim_int in_codec)
{
	slim_bool ret;
	piTMimeContainer p;
	TMimeContent content;
	if(self == slim_nil) return 0;
	p = TMimeContainer_Lock(self);
	content = p->fContent;
	ret = TMimeContent_AppendSS(content,in_buf,in_len,in_codec);
	TMimeContainer_Unlock(self);
	return ret;
}

TString 
TMimeContainer_GetBoundary(TMimeContainer self)
{
	piTMimeContainer p;
	TMimeHeader header;
	TString ret;

	if (self == slim_nil)
		return slim_nil;

	p = TMimeContainer_Lock(self);
	header = p->fHeader;
	ret = TMimeHeader_GetBoundary(header);
	TMimeContainer_Unlock(self);

	return ret;
}

slim_bool 
TMimeContainer_IsMatchType(TMimeContainer self, slim_char *in_buf, slim_int in_len)
{
	TString type;
	slim_char *pType;
	slim_bool ret = slim_false;
	TMimeHeader header;

	header = TMimeContainer_GetHeader(self);
	type = TMimeHeader_GetContentType(header);
	if (type) {
		pType = TString_Lock(type);
		if(slim_strncmp_nocase(pType, in_buf, in_len) == 0)
			ret = slim_true;
		TString_Unlock(type);
	}
	return ret;
}

static slim_bool
iTMimeContainerFactory_GetAncestorDate(piTMimeContainerFactory iself, slim_pix in_pix, slim_time *out_time)
{
	TMimeContainer *pContainer;
	TTree *tree;
	slim_pix pix, root_pix;
	slim_bool ok = slim_false;

	out_time->day = out_time->msec = 0;
	root_pix = iself->fRoot;
	if (in_pix == slim_pix_nil || in_pix == root_pix)
		return slim_false;
	tree = &iself->fTree;
	pix = in_pix;
	for (;;) {
		pix = TTree_Parent(tree, pix);
		pContainer = (TMimeContainer *)TTree_LockItem(tree, pix);
		if (pContainer) {
			if (TMimeContainer_GetDate(*pContainer, out_time)) {
				ok = slim_true;
			} else if (pix != root_pix) {
				TTree_UnlockItem(tree, pix);
				continue;
			}
		}
		TTree_UnlockItem(tree, pix);
		break;
	}
	return ok;
}

TMimeContainerFactory 
TMimeContainerFactory_New(void)
{
	slim_vhandle obj;
	slim_bool ok;

	piTMimeContainerFactory p;
	obj = slim_vhandle_alloc(sizeof(iTMimeContainerFactory));
	if(obj == slim_nil){
		return slim_nil;
	}
	p = TMimeContainerFactory_Lock(obj);
	ok = TTree_Initialize(&p->fTree);
	if (!ok) {
		TMimeContainerFactory_Unlock(obj);
		slim_vhandle_free(obj);
		return slim_nil;
	}
	p->fRoot = slim_pix_nil;
	p->fParent = slim_pix_nil;
	p->fNow = slim_pix_nil;
	p->fHeader = slim_nil;
	p->fContainer = slim_nil;
	p->fState = 0;
	p->fIsMultipart = slim_false;
	p->fBoundary = slim_nil;
	p->fBufferLen = 0;
	p->fCurPos = 0;
	p->fNotifyCompletePartProc = slim_nil;
	p->fUserData = slim_nil;

	TMimePartPosInfo_Reset(&p->fPosInfo);

	TMimeContainerFactory_Unlock(obj);
	return (TMimeContainerFactory)obj;
}

static slim_int 
count_leaf(TTree *self,slim_pix in_root)
{
	slim_int count = 0;
	TTreeTraverse trav;
	slim_int dir;
	slim_pix pix,child;
	TTreeTraverse_Initialize(&trav,in_root, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, in_root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, self, &pix, &dir);
		if(pix == slim_pix_nil) break;
		child = TTree_LastChild(self, pix);
		if (dir == SLIM_DOWN) {
			if(child != slim_pix_nil){
				continue;
			}
			count++;
		}
	}
	return count;
}

static void
MimeContainerFactory_FreeNode(TTree *in_tree, slim_pix in_pix, slim_opaque in_arg)
{
	TMimeContainer *container;
	container = (TMimeContainer *)TTree_LockItem(in_tree, in_pix);
	if (container) {
		TMimeContainer_Delete(*container);
	}
	TTree_UnlockItem(in_tree, in_pix);
}

void 
TMimeContainerFactory_Delete(TMimeContainerFactory self)
{
	piTMimeContainerFactory p;
	if(self == slim_nil) return;
	p = TMimeContainerFactory_Lock(self);
	if (p->fRoot != slim_pix_nil) {
		TTree_TidyRemove(&p->fTree, p->fRoot, MimeContainerFactory_FreeNode, (slim_opaque)slim_nil);
	}
	TTree_Finalize(&p->fTree);
	TMimeContainerFactory_Unlock(self);
	slim_vhandle_free((slim_vhandle)self);
}

slim_int 
TMimeContainerFactory_CountLeaf(TMimeContainerFactory self,slim_pix in_root)
{
	slim_int count;
	slim_pix root;
	piTMimeContainerFactory p;
	if(self == slim_nil) return 0;
	p = TMimeContainerFactory_Lock(self);
	if(in_root != slim_pix_nil){
		root = in_root;
	}else{
		root = p->fRoot;
	}
	count = count_leaf(&p->fTree,root);
	TMimeContainerFactory_Unlock(self);
	return count;
}

enum
{
	SLIM_MIME_PART_STATE_READ_HEADER,
	SLIM_MIME_PART_STATE_PARSE_HEADER,
	SLIM_MIME_PART_STATE_READ_CONTENT,
	SLIM_MIME_PART_STATE_PART_BEGIN,
	SLIM_MIME_PART_STATE_PART_END,
	SLIM_MIME_PART_STATE_END
};

static slim_bool 
isBoundary(TString in_boundary,slim_char *in_buf,slim_int in_len)
{
	slim_char *boundary;
	slim_int boundary_len;
	slim_bool ret;
	if(in_boundary == slim_nil) return slim_false;
	boundary_len = TString_Length(in_boundary);
	boundary = TString_Lock(in_boundary);
	ret = slim_mime_isBoundary(in_buf,in_len,boundary, boundary_len);
	TString_Unlock(in_boundary);
	return ret;
}

static slim_bool 
isEndBoundary(TString in_boundary,slim_char *in_buf,slim_int in_len)
{
	slim_char *boundary;
	slim_int boundary_len;
	slim_bool ret;
	if(in_boundary == slim_nil) return slim_false;
	boundary_len = TString_Length(in_boundary);
	boundary = TString_Lock(in_boundary);
	ret = slim_mime_isEndBoundary(in_buf,in_len,boundary, boundary_len);
	TString_Unlock(in_boundary);
	return ret;
}

static slim_bool
iTMimeContainerFactory_Next(piTMimeContainerFactory iself)
{
	TTree *tree = &iself->fTree;
	if(iself->fIsMultipart){
		;
	}else{
		iself->fParent = TTree_Parent(tree, iself->fNow);
	}
	iself->fNow = slim_pix_nil;
	iself->fHeader = slim_nil;
	iself->fContainer = slim_nil;
	iself->fIsMultipart = slim_false;
	/* iself->fBoundary is unchanged */
	return slim_true;
}

static TMimeContainer
iTMimeContainerFactory_GetContainer(piTMimeContainerFactory iself,slim_pix in_pix)
{
	TMimeContainer *pContainer,container;
	TTree *tree;
	tree = &iself->fTree;
	pContainer = (TMimeContainer *)TTree_LockItem( tree,in_pix );
	if(pContainer){
		container = *pContainer;
	}else{
		container = slim_nil;
	}
	TTree_UnlockItem( tree,iself->fNow );
	return container;
}

static slim_bool
iTMimeContainerFactory_Push(piTMimeContainerFactory iself)
{
	slim_pix now;
	TMimeContainer *pContainer,container;
	TTree *tree = &iself->fTree;
	container = TMimeContainer_New(iself->fHeader);
	if(container == slim_nil) return slim_false;
	now = TTree_NewItem(tree,sizeof(TMimeContainer));
	if(now == slim_pix_nil){
		TMimeContainer_Delete(container);
		return slim_false;
	}
	pContainer = (TMimeContainer *)TTree_LockItem( tree,now );
	if(pContainer) *pContainer = container;
	TTree_UnlockItem( tree,now );
	iself->fContainer = container;
	iself->fNow = now;
	if(iself->fRoot == slim_pix_nil){
		TTree_SetRoot(tree, iself->fNow);
		iself->fRoot = iself->fNow;
		iself->fParent = slim_pix_nil;
	}else{
		if(iself->fParent == slim_pix_nil){
			iself->fParent = iself->fRoot;
		}
		TTree_ChainChildLast(tree, iself->fParent, iself->fNow);
	}
	iself->fIsMultipart = TMimeHeader_IsMultiPart(iself->fHeader);
	if(iself->fIsMultipart){
		iself->fParent = iself->fNow;
		iself->fBoundary = TMimeHeader_GetBoundary(iself->fHeader);
		if(iself->fBoundary == slim_nil) return slim_false;
	}
	return slim_true;
}

static slim_bool
iTMimeContainerFactory_Pop(piTMimeContainerFactory iself)
{
	TMimeContainer container;
	TTree *tree = &iself->fTree;
	iself->fNow = iself->fParent;
	if(iself->fNow != iself->fRoot){
		iself->fParent = TTree_Parent(tree, iself->fNow);
		container = iTMimeContainerFactory_GetContainer(iself,iself->fParent);
		if(container == slim_nil) return slim_false;
		iself->fBoundary = TMimeContainer_GetBoundary(container);
	}else{
		iself->fState = SLIM_MIME_PART_STATE_END;
		return slim_true;
	}
	container = iTMimeContainerFactory_GetContainer(iself,iself->fNow);
	if(container == slim_nil) return slim_false;
	iself->fContainer = container;
	iself->fIsMultipart = slim_true;
	return slim_true;
}

static slim_int
iTMimeContainerFactory_ParseOneLine(piTMimeContainerFactory iself,
	slim_char *in_buf,slim_int in_len,slim_bool *is_end)
{
	TMimeHeader header;
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len, base_pos, ret, codec;
	slim_bool eol;

	SLIM_INT_UNINITIALIZE(len);

	if(is_end)
		*is_end = slim_false;
	base_pos = iself->fCurPos;
	switch(iself->fState){
	case SLIM_MIME_PART_STATE_READ_HEADER:
        iself->fCurPos = base_pos + (p - in_buf);
		if (TMimePartPosInfo_StartPosIsUnknown(&iself->fPosInfo))
			TMimePartPosInfo_SetStartPos(&iself->fPosInfo, iself->fCurPos);

		if(iself->fHeader == slim_nil){
			header = MimeHeader_New();
			if (header == slim_nil)
				goto error;
			iself->fHeader = header;
		}
		len = TMimeHeader_ParseHeader(iself->fHeader,p,rest_len);
		if(len < 0){
			goto header_error;
		}else if(len == SLIM_E_OK){
			iself->fState = SLIM_MIME_PART_STATE_PARSE_HEADER;
		}else{
			p += len;
			rest_len -= len;
		}
		break;
	case SLIM_MIME_PART_STATE_PARSE_HEADER:
		ret = TMimeHeader_ParseAsOH(iself->fHeader,SLIM_T("Content-Type"),12);
		if(ret == SLIM_E_GENERIC){
			goto error;
		}
		ret = TMimeHeader_ParseAsOH(iself->fHeader,SLIM_T("Content-Transfer-Encoding"),25);
		if(ret == SLIM_E_GENERIC){
			/* goto error; */
			/* Ugh!: this can be SLIM_E_GENERIC */
		}
		if(!iTMimeContainerFactory_Push(iself)){
			goto error;
		}
		iself->fState = SLIM_MIME_PART_STATE_READ_CONTENT;
		break;
	case SLIM_MIME_PART_STATE_READ_CONTENT:
		iself->fCurPos = base_pos + (p - in_buf);

		len = slim_mime_calcLineLength(p,rest_len,&eol);
		if(isEndBoundary(iself->fBoundary,p,len)){
			iself->fState = SLIM_MIME_PART_STATE_PART_END;
			break;
		}else if(isBoundary(iself->fBoundary,p,len)){
			/* p += len; */
			/* rest_len -= len; */
			iself->fState = SLIM_MIME_PART_STATE_PART_BEGIN;
			break;
		}
		codec = TMimeHeader_GetCodec(iself->fHeader);
		if(TMimeContainer_AppendContentSS(iself->fContainer,p,len,codec)){
			p += len; rest_len -= len;
		}else{
			goto error;
		}
		break;
	case SLIM_MIME_PART_STATE_PART_BEGIN:
	case SLIM_MIME_PART_STATE_PART_END:
		iself->fCurPos = base_pos + (p - in_buf);
		if (TMimePartPosInfo_EndPosIsUnknown(&iself->fPosInfo))
			TMimePartPosInfo_SetEndPos(&iself->fPosInfo, iself->fCurPos);
		if (iself->fNotifyCompletePartProc)
			(*iself->fNotifyCompletePartProc)(iself);
		TMimePartPosInfo_Reset(&iself->fPosInfo);
		if (iself->fState == SLIM_MIME_PART_STATE_PART_BEGIN) {
			if (!iTMimeContainerFactory_Next(iself))
				goto error;
			iself->fState = SLIM_MIME_PART_STATE_READ_HEADER;
		} else {
			len = TString_Length(iself->fBoundary) + 4;
			p += len;
			rest_len -= len;
			iself->fNow = iself->fParent;
			if (iself->fNow == iself->fRoot)
				goto parse_end;
			if (!iTMimeContainerFactory_Pop(iself))
				goto error;
			iself->fState = SLIM_MIME_PART_STATE_READ_CONTENT;
		}
		break;
	case SLIM_MIME_PART_STATE_END:
		goto parse_end;
		break;
	}
	iself->fCurPos = base_pos + (p - in_buf);
	if (iself->fState == SLIM_MIME_PART_STATE_PART_BEGIN) {	/* Ugh!: ad-hoc determine */
		slim_int bd_len;
		bd_len = TString_Length(iself->fBoundary) + 4;	/* <CR><LF>boundary<CR><LF> */
		iself->fCurPos += len;
		if (TMimePartPosInfo_EndPosIsUnknown(&iself->fPosInfo))
			TMimePartPosInfo_SetEndPos(&iself->fPosInfo, iself->fCurPos - bd_len);
		return (p - in_buf) + len;
	} else {
		return p - in_buf;
	}

parse_end:
	iself->fState = SLIM_MIME_PART_STATE_END;
	if(is_end) 
		*is_end = slim_true;
	return SLIM_E_OK;
header_error:
	if(iself->fHeader){
		TMimeHeader_Delete(iself->fHeader);
		iself->fHeader = slim_nil;
	}
error:
	return SLIM_E_GENERIC;
}

slim_int
iTMimeContainerFactory_Parse(piTMimeContainerFactory iself,
	slim_char *in_buf,slim_int in_len)
{
	slim_char *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len;
	slim_bool is_end,eol;
	if(in_len == 0){
		if( (iself->fState == SLIM_MIME_PART_STATE_READ_CONTENT) && (iself->fNow == iself->fRoot) ){
			iself->fState = SLIM_MIME_PART_STATE_END;
			if (!TMimePartPosInfo_StartPosIsUnknown(&iself->fPosInfo)
				&& TMimePartPosInfo_EndPosIsUnknown(&iself->fPosInfo)) {
				/* no end boundary */
				TMimePartPosInfo_SetEndPos(&iself->fPosInfo, iself->fCurPos);
				if (iself->fNotifyCompletePartProc)
					(*iself->fNotifyCompletePartProc)(iself);
			}
			goto parse_end;
		}
	}
	if(iself->fBufferLen > 0){
		len = slim_mime_calcLineLength(p,rest_len,&eol);
		if(iself->fBufferLen + len > SLIM_MIME_LINE_MAX_LEN){
			return SLIM_E_GENERIC;
		}
		slim_memcpy(&iself->fBuffer[iself->fBufferLen],p,len);
		if(!eol){
			iself->fBufferLen += len;
			return len;
		}
		p = iself->fBuffer;
		rest_len = in_len = iself->fBufferLen + len;
	}
	while(rest_len > 0){
		if(iself->fBufferLen == 0){
			len = slim_mime_calcLineLength(p,rest_len,&eol);
			if(!eol){
				if(rest_len > SLIM_MIME_LINE_MAX_LEN){
					return SLIM_E_GENERIC;
				}
				slim_memcpy(iself->fBuffer,p,rest_len);
				iself->fBufferLen = rest_len;
				return p - in_buf + rest_len;
			}
		}
		len = iTMimeContainerFactory_ParseOneLine(iself,p,rest_len,&is_end);
		if(len < 0){
			return SLIM_E_GENERIC;
		}else if(is_end){
			goto parse_end;
		}
		p += len;
		rest_len -= len;
		if(iself->fBufferLen > 0){
			if(rest_len > 0){
				continue;
			}
			len = in_len - iself->fBufferLen;
			iself->fBufferLen = 0;
			return len;
		}
	}
	return p - in_buf;
parse_end:
	return SLIM_E_OK;
}

slim_int 
TMimeContainerFactory_CreateFrom(TMimeContainerFactory self,
	slim_char *in_buf,slim_int in_len)
{
	slim_int len;
	piTMimeContainerFactory iself;
	iself = TMimeContainerFactory_Lock(self);
	len = iTMimeContainerFactory_Parse(iself,in_buf,in_len);
	TMimeContainerFactory_Unlock(self);
	return len;
}

void
TMimeContainerFactory_SetUserData(TMimeContainerFactory self, slim_opaque in_userdata)
{
	piTMimeContainerFactory iself;

	SLIM_ASSERT(self);
	iself = TMimeContainerFactory_Locate(self);
	iself->fUserData = in_userdata;
	TMimeContainerFactory_Unlocate(self);
}

void
TMimeContainerFactory_SetCompleteProc(TMimeContainerFactory self, NotifyCompleteProc in_part_proc)
{
	piTMimeContainerFactory iself;

	SLIM_ASSERT(self);
	iself = TMimeContainerFactory_Locate(self);
	iself->fNotifyCompletePartProc = in_part_proc;
	TMimeContainerFactory_Unlocate(self);
}

/* MHT format (RFC 2557) */

#define SLIM_MIME_ONELINE_LEN (76)
#define SLIM_MIME_LEN 		 (SLIM_MIME_ONELINE_LEN + SLIM_MIME_CRLF_LEN)
#define BASE64_READ_ONELINE_LEN (57)

enum {
	SLIM_MIME_ENC_STATE_MAKE_MESSAGE_HEADER,
	SLIM_MIME_ENC_STATE_WRITE_MESSAGE_HEADER,
	SLIM_MIME_ENC_STATE_MAKE_BOUNDARY,
	SLIM_MIME_ENC_STATE_WRITE_BOUNDARY,
	SLIM_MIME_ENC_STATE_MAKE_PART_HEADER,
	SLIM_MIME_ENC_STATE_WRITE_PART_HEADER,
	SLIM_MIME_ENC_STATE_WRITE_CONTENT,
	SLIM_MIME_ENC_STATE_END
};

static slim_int 
calc_base64_len(slim_int in_len)
{
	slim_int i,j;
	/* calculate length */
	if (in_len == 0)
		return 0;
	i = SLIM_ROUNDDOWN(in_len, 3);
	j = i / 3 * 4 + ((in_len - i == 0) ? 0 : 4);
	i = SLIM_HOWMANY(j, SLIM_MIME_ONELINE_LEN);
	j += i * SLIM_MIME_CRLF_LEN;
	return j;
}

static slim_int 
encode_oneline_base64(
	slim_char *out_buf, slim_int *out_write_len,
	slim_char *in_buf, slim_int in_read_len,slim_int *out_read_len)
{
	slim_int wlen;
	wlen = slim_format_base64(out_buf,in_buf,in_read_len,slim_nil, SLIM_MIME_ONELINE_LEN , SLIM_MIME_CRLF);
	if(out_write_len) *out_write_len = wlen;
	if(out_read_len) *out_read_len = in_read_len;
	return SLIM_E_OK;
}

static slim_int 
make_encode_base64(
	slim_char *out_buf,slim_int in_write_len,slim_int *out_write_len,
	slim_char *in_buf, slim_int in_read_len,slim_int *out_read_len)
{
	slim_char *pWrite = out_buf;
	slim_char *pRead = in_buf;
	slim_int rest_write_len = in_write_len;
	slim_int rest_read_len = in_read_len;
	slim_int wlen,rlen;
	while(rest_write_len > 0){
		if( 	 (rest_write_len >= SLIM_MIME_LEN) 
				&& (rest_read_len >= BASE64_READ_ONELINE_LEN) ){
			encode_oneline_base64(pWrite,&wlen,
				pRead,BASE64_READ_ONELINE_LEN,&rlen);
		}else if(rest_write_len >= calc_base64_len(rest_read_len)){
			encode_oneline_base64(pWrite,&wlen,
				pRead,rest_read_len,&rlen);
		}else{
			break;
		}
		pWrite += wlen;
		rest_write_len -= wlen;
		pRead += rlen;
		rest_read_len -= rlen;
		if(rlen == 0) break;
		if(wlen == 0) break;
	}
	if(out_write_len) *out_write_len = pWrite - out_buf;
	if(out_read_len) *out_read_len = pRead - in_buf;
	return SLIM_E_OK;
}

static slim_char *
get_boundary(void)
{
	return SLIM_T("---------------------------=.3943144700513");
}

static slim_int
make_message_header(slim_char *in_boundary, slim_char *in_type, slim_time *in_time,
					slim_bool in_multipart, TString *out_str)
{
	TString str;
	TStringFormatCookie cookie;
	slim_date date;
	slim_char t[128];
	slim_int len;
	slim_bool ok = slim_true;

	if (in_boundary == slim_nil)
		return SLIM_E_GENERIC;
	if (in_time) {
		slim_time_regiondate(in_time, &date);
		slim_time_format(t, 128, SLIM_T("%a, %d %b %Y %H:%M:%S %Z"), &date);
	}
	if (out_str == slim_nil) {
		if (in_multipart) {
			len = slim_strlen(in_boundary) + 116;
			if (in_time)
				len += slim_strlen(t) + 8;
			if (in_type)
				len += slim_strlen(in_type) + 11;
		} else {
			len = 19;
		}
	} else {
		str = String_NewSS(slim_nil, 0);
		if (str == slim_nil)
			return SLIM_E_NOMEM;
		TString_ContinueFormat(str, &cookie, 0);
		ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Mime-Version: 1.0\015\012"), 19);
		if (in_multipart) {
			if (in_time) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Date: "), 6);
				ok = ok && TString_FormatCS(str, &cookie, t);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
			}
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Content-Type: multipart/related; \015\012"), 35);
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\tboundary=\""), 11);
			ok = ok && TString_FormatCS(str, &cookie, in_boundary);
			if (in_type) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\";\015\012"), 4);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\ttype=\""), 7);
				ok = ok && TString_FormatCS(str, &cookie, in_type);
			}
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\"\015\012\015\012"), 5);
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("This is a multi-part message in MIME format.\015\012"), 46);
		}
		len = TString_EndFormat(str, &cookie);
		if (!ok) {
			TString_Delete(str);
			str = slim_nil;
			return SLIM_E_NOMEM;
		}
		*out_str = str;
	}
	return len;
}

static slim_int
make_boundary(slim_char *in_boundary, slim_bool in_end, TString *out_str)
{
	TString str;
	TStringFormatCookie cookie;
	slim_int len;
	slim_bool ok = slim_true;

	if (in_boundary == slim_nil)
		return SLIM_E_GENERIC;
	if (out_str == slim_nil) {
		len = slim_strlen(in_boundary);
		if (in_end)
			len += 6;	/* "--" + in_boundary + "--" + CRLF */
		else
			len += 4;	/* "--" + in_boundary + CRLF */
	} else {
		str = String_NewSS(slim_nil, 0);
		if (str == slim_nil)
			return SLIM_E_NOMEM;
		TString_ContinueFormat(str, &cookie, 0);
		ok = ok && TString_FormatSS(str, &cookie, SLIM_T("--"), 2);
		ok = ok && TString_FormatCS(str, &cookie, in_boundary);
		if (in_end)
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("--"), 2);
		ok = ok && TString_FormatSS(str, &cookie, SLIM_MIME_CRLF, 2);
		len = TString_EndFormat(str, &cookie);
		if (!ok) {
			TString_Delete(str);
			str = slim_nil;
			return SLIM_E_NOMEM;
		}
		*out_str = str;
	}
	return len;
}

static slim_int
make_part_header(slim_char *in_type, slim_char *in_charset, slim_int in_encode,
				 TURLString in_url, TURLString in_alias_url,
				 slim_time *in_time, slim_time *in_expires, slim_int in_expire_type,
				 TString in_header, slim_int in_corespec_flag, TString *out_str)
{
	TString str;
	TStringFormatCookie cookie;
	slim_date visit_date, expire_date;
	slim_char visit_time[128], expire_time[128];
	slim_char *encoding, *s;
	slim_int len, status_code, cache_control_params = 0;
	slim_int status_line_off, status_line_len;
	slim_int etag_off, etag_len, last_modified_off, last_modified_len;
	slim_split_ss tmp_ss[3];
	slim_bool cid = slim_false, mid = slim_false;
	slim_bool ok = slim_true;

	SLIM_INT_UNINITIALIZE(etag_off);
	SLIM_INT_UNINITIALIZE(etag_len);
	SLIM_INT_UNINITIALIZE(last_modified_off);
	SLIM_INT_UNINITIALIZE(last_modified_len);

	if (in_url == slim_nil)
		return SLIM_E_GENERIC;
	if (TURLString_IsSameScheme(in_url, SLIM_T("cid:"), 4))
		cid = slim_true;
	else if (TURLString_IsSameScheme(in_url, SLIM_T("mid:"), 4))
		mid = slim_true;

	switch (in_encode) {
	case SLIM_MIME_CODEC_7BIT:
		encoding = SLIM_T("7bit"); break;
	case SLIM_MIME_CODEC_8BIT:
		encoding = SLIM_T("8bit"); break;
	case SLIM_MIME_CODEC_BINARY:
		encoding = SLIM_T("binary"); break;
	case SLIM_MIME_CODEC_QUOTED_PRINTABLE:
		encoding = SLIM_T("quoted-printable"); break;
	case SLIM_MIME_CODEC_BASE64:
		encoding = SLIM_T("base64"); break;
	default:
		encoding = slim_nil; break;	/* Ugh!: */
	}
	if (in_time) {
		if (in_time->day == 0 && in_time->msec == 0) {
			in_time = slim_nil;
		} else {
			slim_time_regiondate(in_time, &visit_date);
			slim_time_format(visit_time, 128, SLIM_T("%a, %d %b %Y %H:%M:%S %Z"), &visit_date);
		}
	}
	if (in_expires) {
		if (in_expire_type != SLIM_CONTENT_EXPIRE_VALID
			|| in_time == slim_nil) {
			in_expires = slim_nil;
		} else {
			slim_time_regiondate(in_expires, &expire_date);
			slim_time_format(expire_time, 128, SLIM_T("%a, %d %b %Y %H:%M:%S %Z"), &expire_date);
		}
	}
	status_code = slim_inet_read_http_status_line(in_header, &status_line_off, &status_line_len, slim_nil, slim_nil);
	if (in_header) {
		s = TString_Locate(in_header);
		len = TString_Length(in_header);
		SLIM_SPLIT_SS_SET(tmp_ss[0], s, len);
		if (slim_inet_split_header_id(tmp_ss, SLIM_TKID_HPHDR_ETag_)) {
			etag_off = tmp_ss[1].s - s;
			etag_len = tmp_ss[1].len;
		} else {
			etag_off = etag_len = -1;
		}
		SLIM_SPLIT_SS_SET(tmp_ss[0], s, len);
		if (slim_inet_split_header_id(tmp_ss, SLIM_TKID_HPHDR_Last_Modified_)) {
			last_modified_off = tmp_ss[1].s - s;
			last_modified_len = tmp_ss[1].len;
		} else {
			last_modified_off = last_modified_len = -1;
		}
		TString_Unlocate(in_header);
	}
	if (in_corespec_flag & SLIM_CORESPEC_FLAG_HISTORY_ONLY)
		cache_control_params++;
	if (in_corespec_flag & SLIM_CORESPEC_FLAG_MEMORY_ONLY)
		cache_control_params++;
	if (in_expire_type == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE)
		cache_control_params++;

	if (out_str == slim_nil) {
		len = TURLString_Length(in_url) + 2;
		if (cid || mid)
			len += 10;
		else
			len += 20;
		if (in_type) {
			len += slim_strlen(in_type) + 16;
			if (in_charset)
				len += slim_strlen(in_charset) + 14;
		}
		if (encoding)
			len += slim_strlen(encoding) + 29;
		if (in_header) {
			if (in_alias_url)
				len += TURLString_Length(in_alias_url) + 17;
			if (in_time)
				len += slim_strlen(visit_time) + 8;
			if (in_expires)
				len += slim_strlen(expire_time) + 11;
			if (in_corespec_flag & SLIM_CORESPEC_FLAG_PARTIAL)
				len += 19;
			if (status_code >= 0)
				len += status_line_len + 20;
			if (etag_len >= 0)
				len += etag_len + 15;
			if (last_modified_len >= 0)
				len += last_modified_len + 24;
			if (cache_control_params > 0) {
				len += 24;
				if (in_corespec_flag & SLIM_CORESPEC_FLAG_HISTORY_ONLY) {
					len += 8;
					cache_control_params--;
					if (cache_control_params > 0)
						len++;
				}
				if (in_corespec_flag & SLIM_CORESPEC_FLAG_MEMORY_ONLY) {
					len += 8;
					cache_control_params--;
					if (cache_control_params > 0)
						len++;
				}
				if (in_expire_type == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE) {
					len += 15;
					cache_control_params--;
					SLIM_ASSERT(cache_control_params == 0);
				}
			}
		}
	} else {
		str = String_NewSS(slim_nil, 0);
		if (str == slim_nil)
			return SLIM_E_NOMEM;
		TString_ContinueFormat(str, &cookie, 0);
		if (in_type) {
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Content-Type: "), 14);
			ok = ok && TString_FormatCS(str, &cookie, in_type);
			if (in_charset) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T(";\015\012"), 3);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\tcharset=\""), 10);
				ok = ok && TString_FormatCS(str, &cookie, in_charset);
				ok = ok && TString_FormatChar(str, &cookie, SLIM_C('\"'));
			}
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
		}
		if (encoding) {
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Content-Transfer-Encoding: "), 27);
			ok = ok && TString_FormatCS(str, &cookie, encoding);
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
		}

		s = TURLString_Lock(in_url);
		if (cid) {
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Content-ID: "), 12);
			ok = ok && TString_FormatSS(str, &cookie, s + 4, TURLString_Length(in_url) - 4);	/* "cid:" */
		} else if (mid) {
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Message-ID: "), 12);
			ok = ok && TString_FormatSS(str, &cookie, s + 4, TURLString_Length(in_url) - 4);	/* "mid:" */
		} else {
			ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Content-Location: "), 18);
			ok = ok && TString_FormatSS(str, &cookie, s, TURLString_Length(in_url));
		}
		ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
		TURLString_Unlock(in_url);

		if (in_header) {
			if (in_alias_url) {
				s = TURLString_Lock(in_alias_url);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Content-Alias: "), 15);
				ok = ok && TString_FormatSS(str, &cookie, s, TURLString_Length(in_alias_url));
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
				TURLString_Unlock(in_alias_url);
			}
			if (in_time) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Date: "), 6);
				ok = ok && TString_FormatCS(str, &cookie, visit_time);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
			}
			if (in_expires) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Expires: "), 9);
				ok = ok && TString_FormatCS(str, &cookie, expire_time);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
			}
			if (in_corespec_flag & SLIM_CORESPEC_FLAG_PARTIAL) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("Incomplete-Copy: \015\012"), 19);
			}
			s = TString_Lock(in_header);
			if (status_code >= 0) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("X-HTTP-Status-Line: "), 20);
				ok = ok && TString_FormatSS(str, &cookie, s + status_line_off, status_line_len);
			}
			if (etag_len >= 0) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("X-HTTP-ETag: "), 13);
				ok = ok && TString_FormatSS(str, &cookie, s + etag_off, etag_len);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
			}
			if (last_modified_len >= 0) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("X-HTTP-Last-Modified: "), 22);
				ok = ok && TString_FormatSS(str, &cookie, s + last_modified_off, last_modified_len);
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
			}
			TString_Unlock(in_header);
			if (cache_control_params > 0) {
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("X-HTTP-Cache-Control: "), 22);
				if (in_corespec_flag & SLIM_CORESPEC_FLAG_HISTORY_ONLY) {
					ok = ok && TString_FormatSS(str, &cookie, SLIM_T("no-cache"), 8);
					cache_control_params--;
					if (cache_control_params > 0)
						ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
				}
				if (in_corespec_flag & SLIM_CORESPEC_FLAG_MEMORY_ONLY) {
					ok = ok && TString_FormatSS(str, &cookie, SLIM_T("no-store"), 8);
					cache_control_params--;
					if (cache_control_params > 0)
						ok = ok && TString_FormatChar(str, &cookie, SLIM_C(','));
				}
				if (in_expire_type == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE) {
					ok = ok && TString_FormatSS(str, &cookie, SLIM_T("must-revalidate"), 15);
					cache_control_params--;
					SLIM_ASSERT(cache_control_params == 0);
				}
				ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
			}
		}

		/* delimiter */
		ok = ok && TString_FormatSS(str, &cookie, SLIM_T("\015\012"), 2);
		len = TString_EndFormat(str, &cookie);
		if (!ok) {
			TString_Delete(str);
			str = slim_nil;
			return SLIM_E_NOMEM;
		}
		*out_str = str;
	}
	return len;
}

static slim_int
make_eachcontent(
	slim_char *out_buf,slim_int in_write_len,
	slim_char *in_buf, slim_int in_read_len,slim_int *out_read_len)
{
	slim_int wlen,rlen;
	if(!out_buf){
		return calc_base64_len(in_read_len);
	}
	if(in_read_len == 0){
		if(out_read_len) *out_read_len = 0;
		return 0;
	}
	make_encode_base64(
		out_buf,in_write_len,&wlen,
		in_buf, in_read_len,&rlen);
	if(out_read_len) *out_read_len = rlen;
	return wlen;
}

static slim_char *
get_mimetype_string(TBrowserPageSaveInfo *self, slim_int in_type)
{
	slim_char *cs;

	if (self->fClass) {
		cs = MIMEInfo_IDToCS(self->fClass->fMIMEInfoClass, in_type);
		if (slim_ss_streq_cs(SLIM_T("*/*"), 3, cs))
			cs = SLIM_TKNAM_MIME_text_plain;
	} else if (in_type >= 0 && in_type < SLIM_MIMES) {
		cs = MIMEInfo_GetItemName(in_type);
	} else {
		cs = SLIM_TKNAM_MIME_text_plain;
	}
	return cs;
}

slim_int
TBrowserPageSaveInfo_MHTSerialize(TBrowserPageSaveInfo *self, slim_byte *out_buf, slim_int in_len)
{
	TBrowserPageSaveItem *item;
	TPageSaveItemPosInfo *info;
	TString tmp_str;
	TURLString alias_url;
	slim_time *t = slim_nil;
	slim_char *bd, *pType = slim_nil;
	slim_byte *pCharset, *p = out_buf;
	slim_int i, len, rlen, base_pos, type, remain, nwrite;
	slim_int rest_len = in_len, size = 0;

	self->fCtx.fFormat = SLIM_PAGESAVE_FORMAT_MHT;
	if (self->fItems > 0)
		pType = get_mimetype_string(self, self->fItem[0].fContentType);
	if (self->fTime.day != 0 || self->fTime.msec != 0)
		t = &self->fTime;
	if (out_buf == slim_nil) {
		bd = get_boundary();
		len = make_message_header(bd, pType, t, (self->fItems > 1), slim_nil);
		if (len < 0)
			return SLIM_E_GENERIC;
		size += len;
		pCharset = slim_nil;
		for (i = 0; i < self->fItems; i++) {
			item = &self->fItem[i];
			if (self->fItems > 1) {
				bd = get_boundary();
				len = make_boundary(bd, slim_false, slim_nil);
				if (len < 0)
					return SLIM_E_GENERIC;
				size += len;
			}
			type = item->fContentType;
			pType = get_mimetype_string(self, type);
			if (self->fClass && MIMEInfo_IDIsText(self->fClass->fMIMEInfoClass, type))
				pCharset = item->fCharset;
			else
				pCharset = slim_nil;
			alias_url = TAliasURLDict_GetRedirectURL(&self->fAliasURLDict, item->fURL);
			len = make_part_header(pType, pCharset, SLIM_MIME_CODEC_BASE64, item->fURL, alias_url,
								   &item->fTime, &item->fExpires, item->fExpireType, item->fHeader,
								   item->fCoreSpecFlag, slim_nil);
			if (len < 0)
				return SLIM_E_GENERIC;
			size += len;
			size += calc_base64_len(item->fContentLength);
		}
		if (self->fItems > 1) {
			bd = get_boundary();
			len = make_boundary(bd, slim_true, slim_nil);
			if(len < 0)
				return SLIM_E_GENERIC;
			size += len;
		}
		return size;
	}

	base_pos = self->fCtx.fCurPos;
	info = &self->fCtx.fItemPosInfo;

	switch (self->fCtx.fCurState) {
	case SLIM_MIME_ENC_STATE_MAKE_MESSAGE_HEADER:
		SLIM_ASSERT(base_pos == 0);
		SLIM_ASSERT(self->fCtx.fCookie.fMHT == slim_nil);
		TPageSaveItemPosInfo_Reset(info);
		TPageSaveItemPosInfo_SetStartPos(info, self->fCtx.fCurPos);
		bd = get_boundary();
		len = make_message_header(bd, pType, t, (self->fItems > 1), &tmp_str);
		if (len < 0)
			goto error;
		SLIM_ASSERT(tmp_str != slim_nil);
		self->fCtx.fCookie.fMHT = (slim_opaque)tmp_str;
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_WRITE_MESSAGE_HEADER;
		self->fCtx.fCurOff = 0;
		/* go through */

	case SLIM_MIME_ENC_STATE_WRITE_MESSAGE_HEADER:
		SLIM_ASSERT(self->fCtx.fCookie.fMHT != slim_nil);
		len = TString_Length((TString)self->fCtx.fCookie.fMHT);
		remain = len - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(rest_len, remain);
		slim_memcpy(p, TString_Locate((TString)self->fCtx.fCookie.fMHT) + self->fCtx.fCurOff, nwrite);
		TString_Unlocate((TString)self->fCtx.fCookie.fMHT);
		p += nwrite;
		rest_len -= nwrite;
		self->fCtx.fCurOff += nwrite;
		if (self->fCtx.fCurOff != len)
			break;
		TString_Delete((TString)self->fCtx.fCookie.fMHT);
		self->fCtx.fCookie.fMHT = slim_nil;
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_MAKE_BOUNDARY;
		self->fCtx.fCurOff = 0;
		self->fCtx.fCurItem = 0;
		if (rest_len == 0)
			break;
		/* go through */

	case SLIM_MIME_ENC_STATE_MAKE_BOUNDARY:
make_boundary:
		SLIM_ASSERT(self->fCtx.fCookie.fMHT == slim_nil);
		if (self->fItems > 1) {
			bd = get_boundary();
			TPageSaveItemPosInfo_Reset(info);
			len = make_boundary(bd, (self->fItems == self->fCtx.fCurItem), &tmp_str);
			if (len < 0)
				goto error;
			SLIM_ASSERT(tmp_str != slim_nil);
			self->fCtx.fCookie.fMHT = (slim_opaque)tmp_str;
		}
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_WRITE_BOUNDARY;
		self->fCtx.fCurOff = 0;
		/* go through */

	case SLIM_MIME_ENC_STATE_WRITE_BOUNDARY:
		if (self->fCtx.fCookie.fMHT != slim_nil) {
			len = TString_Length((TString)self->fCtx.fCookie.fMHT);
			remain = len - self->fCtx.fCurOff;
			nwrite = SLIM_MIN(rest_len, remain);
			slim_memcpy(p, TString_Locate((TString)self->fCtx.fCookie.fMHT) + self->fCtx.fCurOff, nwrite);
			TString_Unlocate((TString)self->fCtx.fCookie.fMHT);
			p += nwrite;
			rest_len -= nwrite;
			self->fCtx.fCurOff += nwrite;
			if (self->fCtx.fCurOff != len)
				break;
			TString_Delete((TString)self->fCtx.fCookie.fMHT);
			self->fCtx.fCookie.fMHT = slim_nil;
		}
		if (self->fItems == self->fCtx.fCurItem) {
			self->fCtx.fCurState = SLIM_MIME_ENC_STATE_END;
			TBrowserPageSaveInfo_NotifyItem(self, slim_nil);
			self->fCtx.fCurPos = base_pos + (p - out_buf);
			return p - out_buf;
		}
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_MAKE_PART_HEADER;
		self->fCtx.fCurOff = 0;
		if (rest_len == 0)
			break;
		/* go through */

	case SLIM_MIME_ENC_STATE_MAKE_PART_HEADER:
		SLIM_ASSERT(self->fCtx.fCookie.fMHT == slim_nil);
		item = &self->fItem[self->fCtx.fCurItem];
		type = item->fContentType;
		pType = get_mimetype_string(self, type);
		if (self->fClass && MIMEInfo_IDIsText(self->fClass->fMIMEInfoClass, type))
			pCharset = item->fCharset;
		else
			pCharset = slim_nil;
		alias_url = TAliasURLDict_GetRedirectURL(&self->fAliasURLDict, item->fURL);
		len = make_part_header(pType, pCharset, SLIM_MIME_CODEC_BASE64, item->fURL, alias_url,
							   &item->fTime, &item->fExpires, item->fExpireType, item->fHeader,
							   item->fCoreSpecFlag, &tmp_str);
		if (len < 0)
			goto error;
		SLIM_ASSERT(tmp_str != slim_nil);
		self->fCtx.fCookie.fMHT = (slim_opaque)tmp_str;
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_WRITE_PART_HEADER;
		self->fCtx.fCurOff = 0;
		self->fCtx.fCurPos = base_pos + (p - out_buf);
		if (TPageSaveItemPosInfo_StartPosIsUnknown(info))
			TPageSaveItemPosInfo_SetStartPos(info, self->fCtx.fCurPos);
		/* go through */

	case SLIM_MIME_ENC_STATE_WRITE_PART_HEADER:
		SLIM_ASSERT(self->fCtx.fCookie.fMHT != slim_nil);
		item = &self->fItem[self->fCtx.fCurItem];
		len = TString_Length((TString)self->fCtx.fCookie.fMHT);
		remain = len - self->fCtx.fCurOff;
		nwrite = SLIM_MIN(rest_len, remain);
		slim_memcpy(p, TString_Locate((TString)self->fCtx.fCookie.fMHT) + self->fCtx.fCurOff, nwrite);
		TString_Unlocate((TString)self->fCtx.fCookie.fMHT);
		p += nwrite;
		rest_len -= nwrite;
		self->fCtx.fCurOff += nwrite;
		if (self->fCtx.fCurOff != len)
			break;
		TString_Delete((TString)self->fCtx.fCookie.fMHT);
		self->fCtx.fCookie.fMHT = slim_nil;
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_WRITE_CONTENT;
		self->fCtx.fCurOff = 0;
		if (rest_len == 0)
			break;
		/* go through */

	case SLIM_MIME_ENC_STATE_WRITE_CONTENT:
		item = &self->fItem[self->fCtx.fCurItem];
		remain = item->fContentLength - self->fCtx.fCurOff;
		self->fCtx.fCurPos = base_pos + (p - out_buf);
		len = make_eachcontent(p, rest_len,
			(slim_byte*)slim_vhandle_locate(item->fContent) + self->fCtx.fCurOff, 
			remain, &rlen);
		slim_vhandle_unlocate(item->fContent);
		if (len < 0)
			goto error;
		p += len;
		rest_len -= len;
		self->fCtx.fCurOff += rlen;
		if (self->fCtx.fCurOff != item->fContentLength)
			break;
		self->fCtx.fCurPos = base_pos + (p - out_buf);
		TPageSaveItemPosInfo_SetEndPos(info, self->fCtx.fCurPos);
		TBrowserPageSaveInfo_NotifyItem(self, item);
		alias_url = TAliasURLDict_GetRedirectURL(&self->fAliasURLDict, item->fURL);
		if (alias_url != slim_nil)
			TBrowserPageSaveInfo_NotifyAliasURL(self, item->fURL, alias_url, SLIM_ALIAS_URL_TYPE_REDIRECT);

		self->fCtx.fCurItem++;
		self->fCtx.fCurState = SLIM_MIME_ENC_STATE_MAKE_BOUNDARY;
		self->fCtx.fCurOff = 0;
		if (rest_len == 0)
			break;
		goto make_boundary;

	case SLIM_MIME_ENC_STATE_END:
		return SLIM_E_OK;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	self->fCtx.fCurPos = base_pos + (p - out_buf);
	return p - out_buf;

error:
	if (self->fCtx.fCookie.fMHT) {
		TString_Delete((TString)self->fCtx.fCookie.fMHT);
		self->fCtx.fCookie.fMHT = slim_nil;
	}
	TBrowserPageSaveInfo_NotifyItem(self, slim_nil);
	return SLIM_E_GENERIC;
}

static slim_bool
make_metadata(piTMimeContainerFactory iself, TMimeContainer in_container,
			  TBrowserPageSaveItem *in_item, slim_pix in_pix, slim_int in_index)
{
	TString status_line, content_type, etag, last_modified, charset;
	TString expires, cache_control, incomplete_copy, abbr_header;
	TStringFormatCookie cookie;
	slim_char *s;
	slim_int abbr_len, err;
	slim_bool no_cache, no_store, must_revalidate, ok, result = slim_true;

	SLIM_UNINITIALIZE(charset = slim_nil);

	if (!TMimeContainer_GetDate(in_container, &in_item->fTime))
		iTMimeContainerFactory_GetAncestorDate(iself, in_pix, &in_item->fTime);

	in_item->fContentLength = TMimeContainer_GetLength(in_container);

	content_type    = TMimeContainer_GetHeaderValue(in_container, SLIM_T("Content-Type"), 12);
	expires         = TMimeContainer_GetHeaderValue(in_container, SLIM_T("Expires"), 7);
	incomplete_copy = TMimeContainer_GetHeaderValue(in_container, SLIM_T("Incomplete-Copy"), 15);
	status_line     = TMimeContainer_GetHeaderValue(in_container, SLIM_T("X-HTTP-Status-Line"), 18);
	etag            = TMimeContainer_GetHeaderValue(in_container, SLIM_T("X-HTTP-ETag"), 11);
	last_modified   = TMimeContainer_GetHeaderValue(in_container, SLIM_T("X-HTTP-Last-Modified"), 20);
	cache_control   = TMimeContainer_GetHeaderValue(in_container, SLIM_T("X-HTTP-Cache-Control"), 20);
	if (content_type) {
		charset = TMimeContainer_GetHeaderParameterValue(in_container,
			SLIM_T("Content-Type"), 12, SLIM_T("charset"), 7);
	}

	if (incomplete_copy)
		in_item->fCoreSpecFlag |= SLIM_CORESPEC_FLAG_PARTIAL;
	if (expires) {
		ok = slim_time_parse(TString_Locate(expires), TString_Length(expires),
							 SLIM_TIME_YEAR_CORRECT_DYNAMIC, &in_item->fExpires);
		TString_Unlocate(expires);
		if (ok)
			in_item->fExpireType = SLIM_CONTENT_EXPIRE_VALID;
	}
	if (cache_control) {
		slim_inet_read_cache_control(TString_Locate(cache_control), TString_Length(cache_control),
									 slim_nil, &no_cache, &no_store, &must_revalidate);
		TString_Unlocate(cache_control);
		if (no_cache)
			in_item->fCoreSpecFlag |= SLIM_CORESPEC_FLAG_HISTORY_ONLY;
		if (no_store)
			in_item->fCoreSpecFlag |= SLIM_CORESPEC_FLAG_MEMORY_ONLY;
		if (must_revalidate)
			in_item->fExpireType = SLIM_CONTENT_EXPIRE_MUST_REVALIDATE;
	}

	/* make header */
	abbr_header = slim_nil;
	abbr_len = 0;
	if (status_line || content_type || etag || last_modified) {
		abbr_header = String_NewSS(slim_nil, 0);
		if (abbr_header) {
			ok = slim_true;
			TString_ContinueFormat(abbr_header, &cookie, 0);
			if (status_line) {
				ok = ok && TString_FormatTS(abbr_header, &cookie, status_line);
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
			}
			if (content_type) {
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("Content-Type: "), 14);
				s = TString_Lock(content_type);
				ok = ok && TString_FormatSS(abbr_header, &cookie, s, TString_Length(content_type));
				TString_Unlock(content_type);
				if (charset) {
					s = TString_Lock(charset);
					ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T(";charset=\""), 10);
					ok = ok && TString_FormatSS(abbr_header, &cookie, s, TString_Length(charset));
					ok = ok && TString_FormatChar(abbr_header, &cookie, SLIM_C('\"'));
					TString_Unlock(charset);
				}
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
			}
			if (etag) {
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("ETag: "), 6);
				s = TString_Lock(etag);
				ok = ok && TString_FormatSS(abbr_header, &cookie, s, TString_Length(etag));
				TString_Unlock(etag);
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
			}
			if (last_modified) {
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("Last-Modified: "), 15);
				s = TString_Lock(last_modified);
				ok = ok && TString_FormatSS(abbr_header, &cookie, s, TString_Length(last_modified));
				TString_Unlock(last_modified);
				ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
			}
			ok = ok && TString_FormatSS(abbr_header, &cookie, SLIM_T("\015\012"), 2);
			abbr_len = TString_EndFormat(abbr_header, &cookie);
			if (!ok) {
				result = slim_false;
				TString_Delete(abbr_header);
				abbr_header = slim_nil;
				abbr_len = 0;
			}
		} else {
			result = slim_false;
		}
	}
	if (abbr_header) {
		in_item->fHeader = abbr_header;
		in_item->fHeaderLength = abbr_len;
		in_item->fHeaderAllocated = slim_true;
	} else {
		in_item->fHeader = slim_nil;
		in_item->fHeaderLength = 0;
		in_item->fHeaderAllocated = slim_false;
	}

	/* make url */
	if (result) {
		err = TMimeContainer_MakeURL(in_container, in_index, &in_item->fURL);
		result = ((err == SLIM_E_NOMEM) ? slim_false : slim_true);
	} else {
		in_item->fURL = slim_nil;
	}
	if (result && in_item->fURL)
		in_item->fURLLength = TURLString_Length(in_item->fURL);
	else
		in_item->fURLLength = 0;

	return result;
}

static slim_bool
make_item(piTMimeContainerFactory iself, TBrowserPageSaveItem *in_item, TBrowserPageSaveInfo *in_info, slim_pix in_pix)
{
	TString content_type;
	TMimeCodecData data;
	TMimeContainer *pContainer;
	TTree *tree = &iself->fTree;
		slim_char *s;
	slim_int len;
	slim_bool ret = slim_true;

	pContainer = (TMimeContainer *)TTree_LockItem(tree, in_pix);
	if (pContainer == slim_nil) {
		TTree_UnlockItem(tree, in_pix);
		return slim_true;
	}

	ret = TMimeContainer_MoveContentBody(*pContainer, &data);
	if (data) {
		in_item->fContentLength = TMimeContainer_GetLength(*pContainer);
		in_item->fContent = data;
	}

	content_type = TMimeContainer_GetContentType(*pContainer);
	in_item->fContentType = SLIM_MIME_UNKNOWN;
	if (content_type) {
		s = TString_Locate(content_type);
		len = TString_Length(content_type);
		if (in_info->fClass) {
			in_item->fContentType = MIMEInfo_IDFindSS(in_info->fClass->fMIMEInfoClass, s, len);
		} else {
			in_item->fContentType = MIMEInfo_FindSS(s, len)->fBase.fID;
		}
		TString_Unlocate(content_type);
	}
	if (in_item->fContentType == SLIM_MIME_APPLICATION_OCTET_STREAM && data) {
		slim_char *content;
		content = slim_vhandle_lock(data);
		in_item->fContentType = MIMEInfo_Guess(content, in_item->fContentLength, SLIM_CONTENT_ASIMAGE, in_item->fContentType);
		slim_vhandle_unlock(data);
	}

	ret = make_metadata(iself, *pContainer, in_item, in_pix, in_info->fCtx.fCurItem);

	TTree_UnlockItem(tree, in_pix);
	return ret;
}

static slim_pix
search_realroot(TTree *tree,slim_pix root)
{
	TTreeTraverse trav;
	slim_int dir;
	slim_pix pix;
	TMimeContainer *pContainer;
	
	TTreeTraverse_Initialize(&trav,root, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			pContainer = (TMimeContainer *)TTree_LockItem(tree, pix);
			if(pContainer){
				slim_bool match;
				match = TMimeContainer_IsMatchType(*pContainer,SLIM_T("multipart/related"),17) ||
						TMimeContainer_IsMatchType(*pContainer,SLIM_T("multipart/mixed"),15);
				if(match){
					TTree_UnlockItem(tree, pix);
					return pix;
				}
				match = TMimeContainer_IsMatchType(*pContainer,SLIM_T("multipart/alternative"),21);
				if(match){
					slim_pix child;
					match = slim_false;
					child = TTree_FirstChild(tree, pix);
					while(child != slim_pix_nil){
						pContainer = (TMimeContainer *)TTree_LockItem(tree,child);
						if(pContainer){
							match = TMimeContainer_IsMatchType(*pContainer,SLIM_T("text/html"),9);
						}
						TTree_UnlockItem(tree, child);
						if(match){
							TTree_UnlockItem(tree, pix);
							return child;
						}
						child = TTree_Next(tree,child);
					}
				}
			}
			TTree_UnlockItem(tree, pix);
		}
	}
	return root;
}

static slim_int
make_traverse(TMimeContainerFactory self, TBrowserPageSaveInfo *in_info)
{
	TTreeTraverse trav;
	slim_int items;
	TBrowserPageSaveItem *item;
	TTree *tree;
	slim_int dir, ret;
	slim_pix root,pix,child;
	piTMimeContainerFactory piFactory;
	
	piFactory = TMimeContainerFactory_Lock(self);
	tree = &piFactory->fTree;
	root = piFactory->fRoot;
	if (root == slim_pix_nil)
		return SLIM_E_GENERIC;

	/* search real root */
	root = search_realroot(tree,root);
	items = TMimeContainerFactory_CountLeaf(self,root);
	/* allocate items */
	in_info->fAllocated = slim_true;
	in_info->fItems = items;
	in_info->fCtx.fCurItem = 0;
	if (!TBrowserPageSaveInfo_AllocItems(in_info)) {
		TMimeContainerFactory_Unlock(self);
		return SLIM_E_NOMEM;
	}
	
	ret = SLIM_E_OK;
	TTreeTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		item = &in_info->fItem[in_info->fCtx.fCurItem];
		if (TTreeTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, tree, &pix, &dir);
		child = TTree_LastChild(tree, pix);
		if (dir == SLIM_DOWN) {
			if(child != slim_pix_nil){
				continue;
			}
			if (!make_item(piFactory, item, in_info, pix)) {
				ret = SLIM_E_NOMEM;
				break;
			}
			in_info->fCtx.fCurItem++;
		}
	}
	TMimeContainerFactory_Unlock(self);
	return ret;
}

static void
BrowserPageSaveInfo_MHTNotifyItem(iTMimeContainerFactory *in_factory)
{
	TBrowserPageSaveInfo *self;
	TBrowserPageSaveItem item;
	TString str;
	TURLString url;
	slim_int err;
	slim_bool notify;
	
	self = (TBrowserPageSaveInfo *)in_factory->fUserData;

	/* copy item offsets */
	TPageSaveItemPosInfo_SetStartPos(&self->fCtx.fItemPosInfo,
		TMimePartPosInfo_StartPos(&in_factory->fPosInfo));
	TPageSaveItemPosInfo_SetEndPos(&self->fCtx.fItemPosInfo,
		TMimePartPosInfo_EndPos(&in_factory->fPosInfo));

	TBrowserPageSaveItem_Tidy(&item, slim_false, slim_true);
	if (make_metadata(in_factory, in_factory->fContainer, &item, in_factory->fNow, -1))
		TBrowserPageSaveInfo_NotifyItem(self, &item);

	if (item.fURL != slim_nil) {
		/* redirect URL */
		str = TMimeContainer_GetHeaderValue(in_factory->fContainer, SLIM_T("Content-Alias"), 13);
		if (str) {
			url = URLString_NewTS(str);
			if (url) {
				TAliasURLDict_AppendAliasURL(&self->fAliasURLDict, item.fURL, url, SLIM_ALIAS_URL_TYPE_REDIRECT);
				TBrowserPageSaveInfo_NotifyAliasURL(self, item.fURL, url, SLIM_ALIAS_URL_TYPE_REDIRECT);
				TURLString_Delete(url);
			}
		}

		/* cid: or mid: URL */
		notify = slim_false;
		err = TMimeContainer_MakeURLByLocation(in_factory->fContainer, slim_nil);
		if (err == SLIM_E_OK)
			notify = slim_true;
		if (notify) {
			err = TMimeContainer_MakeURLByContentID(in_factory->fContainer, &url);
			if (err == SLIM_E_OK) {
				TAliasURLDict_AppendAliasURL(&self->fAliasURLDict, item.fURL, url, SLIM_ALIAS_URL_TYPE_ANON);
				TBrowserPageSaveInfo_NotifyAliasURL(self, item.fURL, url, SLIM_ALIAS_URL_TYPE_ANON);
			}
			if (url)
				TURLString_Delete(url);
		} else {
			err = TMimeContainer_MakeURLByContentID(in_factory->fContainer, slim_nil);
			if (err == SLIM_E_OK)
				notify = slim_true;
		}
		if (notify) {
			err = TMimeContainer_MakeURLByMessageID(in_factory->fContainer, &url);
			if (err == SLIM_E_OK) {
				TAliasURLDict_AppendAliasURL(&self->fAliasURLDict, item.fURL, url, SLIM_ALIAS_URL_TYPE_ANON);
				TBrowserPageSaveInfo_NotifyAliasURL(self, item.fURL, url, SLIM_ALIAS_URL_TYPE_ANON);
			}
			if (url)
				TURLString_Delete(url);
		}
	}

	TBrowserPageSaveItem_Tidy(&item, slim_true, slim_false);
}

slim_int
TBrowserPageSaveInfo_MHTDeserialize(TBrowserPageSaveInfo *self,slim_byte *in_buf, slim_int in_len)
{
	slim_byte *p = in_buf;
	slim_int rest_len = in_len;
	slim_int len, result;
	TMimeContainerFactory factory;

	self->fCtx.fFormat = SLIM_PAGESAVE_FORMAT_MHT;
	if (in_buf == slim_nil)
		return SLIM_E_GENERIC;
	switch (self->fCtx.fCurState) {
	case SLIM_PAGESAVE_STATE_START:
		if (self->fCtx.fCookie.fMHT != slim_nil)
			goto error;
		factory = TMimeContainerFactory_New();
		self->fCtx.fCookie.fMHT = (slim_opaque)factory;
		if (factory == slim_nil)
			goto error;
		TMimeContainerFactory_SetUserData(factory, (slim_opaque)self);
		TMimeContainerFactory_SetCompleteProc(factory, BrowserPageSaveInfo_MHTNotifyItem);
		self->fCtx.fCurState = SLIM_PAGESAVE_STATE_CONTENT;
		/* fall through */
	case SLIM_PAGESAVE_STATE_CONTENT:
		factory = (TMimeContainerFactory)self->fCtx.fCookie.fMHT;
		len = TMimeContainerFactory_CreateFrom(factory, p, rest_len);
		if (len == SLIM_E_WOULDBLOCK)
			return SLIM_E_WOULDBLOCK;
		if (len > 0) {
			p += len;
			rest_len -= len;
			break;
		}
		TBrowserPageSaveInfo_NotifyItem(self, slim_nil);
		if (len < 0)
			goto error;
		SLIM_ASSERT(len == SLIM_E_OK);
		if (make_traverse(factory,self) != SLIM_E_OK)
			goto error;
		TMimeContainerFactory_Delete(factory);
		self->fCtx.fCookie.fMHT = slim_nil;
		self->fCtx.fCurState = SLIM_PAGESAVE_STATE_START;
		return SLIM_E_OK;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	result = p - in_buf;
	if (result)
		return result;
	else
		return SLIM_E_WOULDBLOCK;
error:
	if(self->fCtx.fCookie.fMHT != slim_nil)
		TMimeContainerFactory_Delete((TMimeContainerFactory)self->fCtx.fCookie.fMHT);
	self->fCtx.fCookie.fMHT = slim_nil;
	self->fCtx.fCurState = SLIM_PAGESAVE_STATE_START;
	return SLIM_E_GENERIC;
}

#endif /* SLIM_CONFIG_USE_PAGESAVE_MHT */
