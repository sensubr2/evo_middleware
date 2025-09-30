/*
	slim_channel_datap.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*The implementation of "data: URL scheme(RFC 2397)". */

#include <slim/libinet.h>

#define DatapChannel_New0() ((TDatapChannel)slim_handle_zeroalloc(sizeof(iTDatapChannel)))
#define TDatapChannel_Delete0(self) (slim_handle_free((slim_handle)self))

#define SLIM_DATAP_CHANNEL_TEXT_CRLFCRLF 	SLIM_T("\015\012\015\012")

/********** static functions*************/

static slim_bool
add_header(TContentSpec in_spec, slim_split_ss *in_mediatype, slim_split_ss *in_parameter)
{
	TString header;
	TStringFormatCookie format;

	SLIM_ENTER(add_header);

	SLIM_ASSERT(in_spec);
	SLIM_ASSERT(TContentSpec_Header(in_spec) == slim_nil);

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TDATAPCHANNEL);
	header = String_NewSS(slim_nil, 0);
	SLIM_FROM_POP();
	if (header == slim_nil)
		return slim_false;

	TString_ContinueFormat(header, &format, 0);
	if (!TString_FormatSS(header, &format, SLIM_T("Content-Type:"), 13))
		goto err;
	if (in_mediatype->len <= 0) {
		/*if mediatype is ommited, text/plain;charset=US-ASCII(in RFC)*/
		if (!TString_FormatSS(header, &format, SLIM_T("text/plain;charset=US-ASCII"), 27))
			goto err;
	} else {
		if (!TString_FormatSS(header, &format, in_mediatype->s, in_mediatype->len))
			goto err;
		if (!TString_FormatSS(header, &format, in_parameter->s, in_parameter->len))
			goto err;
	}
	if (!TString_FormatSS(header, &format, SLIM_DATAP_CHANNEL_TEXT_CRLFCRLF, 4))
		goto err;
	TString_EndFormat(header, &format);

	TContentSpec_SetHeader(in_spec, header);

	return slim_true;

err:
	TString_EndFormat(header, &format);
	TString_Delete(header);

	return slim_false;
}

/*
input string = "data:" [ mediatype ] [ ";base64" ] "," data

inout_ss[0]  = trailing string
inout_ss[1]  = "data:"
*/
static slim_bool
parse_data(slim_split_ss *inout_ss) 
{
	inout_ss[1].len = 0;

	if (!slim_splafter_char(inout_ss, SLIM_C(':')))
		return slim_false;
	if (!slim_ss_istreq_cs(inout_ss[1].s, inout_ss[1].len, SLIM_T("data:")))
		return slim_false;

	return slim_true;
}

/*
input string = [ ";base64" ] "," data

inout_ss[0] trailing string
inout_ss[1] = ";base64" (if there is )
*/
static slim_bool
parse_base64(slim_split_ss *inout_ss) 
{
	inout_ss[1].len = 0;

	if (slim_ss_iprefix_cs(inout_ss[0].s, inout_ss[0].len, SLIM_T(";base64"))) {
		SLIM_SPLIT_SS_SET(inout_ss[1], inout_ss[0].s, 7);
		SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, 7);
		return slim_true;
	} else {
		return slim_false;
	}
	
}

/*
input string = [ type "/" subtype ] 
input mime type must be terminate with ';' or ','

inout_ss[0] = trailing string
inout_ss[1] = "type/subtype"
*/
static slim_bool
parse_mimetype(slim_split_ss *inout_ss) 
{	
	if (!slim_splbefore_delim(inout_ss, SLIM_T(";,")))
		return slim_false;

	return slim_true;
}

/*
input string = *( ";" parameter )

input string must terminate with ',' or ";base64"

inout_ss[0] = trailing string
inout_ss[1] = *( ";" parameter ) (if there is)
*/
static slim_bool
parse_parameter(slim_split_ss *inout_ss)
{
	slim_char *tmp_s;
	slim_split_ss save_ss;

	inout_ss[1].len = 0;
	tmp_s = inout_ss[0].s;

	if (inout_ss[0].len <= 0)
		return slim_false;

	for (;;) {
		if (inout_ss[0].len <= 0 || inout_ss[0].s[0] == SLIM_C(',')) {
			inout_ss[1].s = tmp_s;
			inout_ss[1].len = inout_ss[0].s - tmp_s;

			return slim_true;
		} else if (slim_ss_iprefix_cs(inout_ss[0].s, inout_ss[0].len, SLIM_T(";base64"))) {
			/*";base64 =" or ";base64 ,"*/
			SLIM_SPLIT_SS_SET(save_ss, inout_ss[0].s, inout_ss[0].len);/*save*/
			SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, 7);/*skip ";base64"*/
			slim_ss_skipwhite(&inout_ss[0].s, &inout_ss[0].len);
			if (inout_ss[0].len > 1 && (inout_ss[0].s[0] == SLIM_C('='))) {
				SLIM_SPLIT_SS_SET(inout_ss[0], save_ss.s, save_ss.len);/*restore*/
			} else {
				SLIM_SPLIT_SS_SET(inout_ss[0], save_ss.s, save_ss.len);/*restore*/
				inout_ss[1].s = tmp_s;
				inout_ss[1].len = save_ss.s - tmp_s;
				return slim_true;
			}

		}
		/* should begin with ';' */
		if(!slim_splafter_delim(inout_ss, SLIM_T(";")))
			goto next_param;
		
		slim_ss_skipwhite(&inout_ss[0].s, &inout_ss[0].len);

		if(!slim_splbefore_delim(inout_ss, SLIM_T(" \t\r=;,")) || inout_ss[0].s[0] != SLIM_C('='))
			goto next_param;
		
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len); /* skip '=' */
		
		slim_splbefore_delim(inout_ss, SLIM_T(", \t\r;"));
		
		next_param:
			slim_splbefore_delim(inout_ss, SLIM_T(",;"));

	}	
}



/*
input string = [ type "/" subtype ] *( ";" parameter )

inout_ss[0] = trailing string
inout_ss[1] = [ type "/" subtype ]
inout_ss[2] =  *( ";" parameter )
*/
static slim_bool
parse_mediatype(slim_split_ss *inout_ss)
{
	slim_split_ss tmp_ss;

	if (!parse_mimetype(inout_ss))
		return slim_false;
	tmp_ss = inout_ss[1];
	
	if (!parse_parameter(inout_ss))
		return slim_false;
	
	inout_ss[2] = inout_ss[1];
	inout_ss[1] = tmp_ss;
	
	return slim_true;
}


/*
input string = dataurl

dataurl    := "data:" [ mediatype ] [ ";base64" ] "," data
mediatype  := [ type "/" subtype ] *( ";" parameter )
data       := *urlchar
parameter  := attribute "=" value

out_ss[0] = "data:"
out_ss[1] = [ type "/" subtype ]
out_ss[2] = *( ";" parameter )
out_ss[3] = data
*/
static slim_bool
parse_dataurl(slim_char *in_dataurl, slim_int in_dataurl_len, slim_split_ss *out_ss,
			  slim_bool *out_base64_encoding)
{
	slim_split_ss ss[3];

	out_ss[0].len = out_ss[1].len = out_ss[2].len = out_ss[3].len = 0;
	*out_base64_encoding = slim_false;

	SLIM_SPLIT_SS_SET(ss[0], in_dataurl, in_dataurl_len);

	if (!parse_data(ss))
		return slim_false;
	if (ss[0].len <= 0)
		return slim_false;

	out_ss[0] = ss[1];

	if (ss[0].s[0] == SLIM_C(',')) {
		SLIM_SS_INC(ss[0].s, ss[0].len); /*skip ','*/
		out_ss[3] = ss[0];
		return slim_true;
	} else if (ss[0].s[0] == SLIM_C(';')) {
		if (!parse_base64(ss))
			return slim_false;
		if (ss[0].len <= 0 || ss[0].s[0] != SLIM_C(','))
			return slim_false;

		*out_base64_encoding = slim_true;
		SLIM_SS_INC(ss[0].s, ss[0].len); /*skip ','*/
		out_ss[3] = ss[0];
		return slim_true;
	} else {
		if (!parse_mediatype(ss))
			return slim_false;
		if (ss[0].len <= 0)
			return slim_false;

		out_ss[1] = ss[1];
		out_ss[2] = ss[2];
		
		if (ss[0].s[0] == SLIM_C(',')) {
			SLIM_SS_INC(ss[0].s, ss[0].len); /*skip ','*/
			out_ss[3] = ss[0];
			return slim_true;
		} else if (ss[0].s[0] == SLIM_C(';')) {
			if (!parse_base64(ss))
				return slim_false;
			if (ss[0].len <= 0 || ss[0].s[0] != SLIM_C(','))
				return slim_false; 

			*out_base64_encoding = slim_true;
			SLIM_SS_INC(ss[0].s, ss[0].len); /*skip ','*/
			out_ss[3] = ss[0];
			return slim_true;
		} else {
			return slim_false;
		}
	}

	return slim_false;
}

static slim_int
iDatapChannel_Init(iTDatapChannel *iself, TContentChannelClass *in_class, TContentSpec in_spec)
{
	slim_split_ss tmp_ss[4];
	slim_char *url;
	slim_bool result;
	
	SLIM_ASSERT(iself);
	SLIM_ASSERT(in_class);

	iself->fBase.fClass = in_class;
	iself->fBase64Encoding = slim_false;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(TContentSpec_URL(in_spec) != slim_nil);
#endif
	iself->fURL = URLString_NewUS(TContentSpec_URL(in_spec));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (iself->fURL == slim_nil)
		return SLIM_E_NOMEM;
#endif

	/*parse url*/
	url = TURLString_Locate(iself->fURL);
	result = parse_dataurl(url, TURLString_Length(iself->fURL), tmp_ss, &iself->fBase64Encoding);
	TURLString_Unlocate(iself->fURL);
	if (!result)
		return SLIM_E_INVAL;

	/*set variables from parsed url*/
	iself->fDataOffset = tmp_ss[3].s - tmp_ss[0].s;/*data part offset from url string start point. */

	if (!add_header(in_spec, &tmp_ss[1], &tmp_ss[2]))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static void *
iTDatapChannel_DoWriteStart(iTDatapChannel *iself, TContentSpec in_spec, 
							slim_int *out_writable_size, slim_char *in_eol_code)
{
	slim_int expected_decode_len, encoded_data_len;
	slim_char *encoded_data_ptr;
	void *buf;

	/*calcurate rough size*/
	if (iself->fBase64Encoding) {
		/* (base64 decode length) <= (base64 encode length * (3/4)) */
		expected_decode_len = SLIM_ROUNDUP((TURLString_Length(iself->fURL) - iself->fDataOffset), 4) / 4 * 3;
	} else {
		/* percent-encoded data, (pct decode length) <= (pct encode length) */
		expected_decode_len = TURLString_Length(iself->fURL) - iself->fDataOffset;
	}

	buf = TContentSpec_WriteStart(in_spec, expected_decode_len, out_writable_size);

	if (expected_decode_len > *out_writable_size) {/*not enough rough mem are allocated, calcurate exact size and retry*/
		TContentSpec_WriteEnd(in_spec, 0);
		encoded_data_ptr = TURLString_Locate(iself->fURL) + iself->fDataOffset; 
		encoded_data_len = TURLString_Length(iself->fURL) - iself->fDataOffset;
		if (iself->fBase64Encoding) {
			expected_decode_len = slim_base64_percent_decode(encoded_data_ptr, encoded_data_len, slim_nil, 0, in_eol_code, slim_nil);
		} else {
			expected_decode_len = slim_format_rfc3986_pct_decode(slim_nil, encoded_data_ptr, encoded_data_len);
		}
		TURLString_Unlocate(iself->fURL);
		buf = TContentSpec_WriteStart(in_spec, expected_decode_len, out_writable_size);

		if (expected_decode_len > *out_writable_size) {/*not enough exact mem are allocated. error.*/
			TContentSpec_SetErrorCode(in_spec, SLIM_DATAP_E_READ);
			return slim_nil;
		}
	}

	return buf;
}

static slim_int
iTDatapChannel_DoWriteEncodedData(iTDatapChannel *iself, void *out_buf, slim_int in_out_buf_len, slim_char* in_eol_code) 
{
	slim_int encoded_data_len, write_decoded_len;
	slim_char *encoded_data_ptr;
	
	SLIM_ASSERT(iself);

	encoded_data_ptr = TURLString_Locate(iself->fURL) + iself->fDataOffset; 
	encoded_data_len = TURLString_Length(iself->fURL) - iself->fDataOffset;

	if (iself->fBase64Encoding) {
		write_decoded_len = slim_base64_percent_decode(encoded_data_ptr, encoded_data_len, out_buf, in_out_buf_len, in_eol_code, slim_nil);
	} else {
		/* percent encoded data */
		write_decoded_len = slim_format_rfc3986_pct_decode(out_buf, encoded_data_ptr, encoded_data_len);
	}

	TURLString_Unlocate(iself->fURL);
	return  write_decoded_len;	
}
 
static slim_int
iTDatapChannel_DoWrite(iTDatapChannel *iself, TContentSpec in_spec)
{
	slim_int writable_size, write_size;
	slim_char *eol_code;
	slim_split_ss ss;
	void *buf;

	SLIM_ASSERT(iself);

	eol_code = SLIM_T("");
	SLIM_SPLIT_SS_SET(ss, TURLString_Locate(iself->fURL) + iself->fDataOffset, TURLString_Length(iself->fURL) - iself->fDataOffset);
	/*Guess eol code*/
	while(ss.len > 0) {
		if (ss.s[0] == SLIM_MIME_CR) {
			if (ss.len >= 1 && ss.s[1] == SLIM_MIME_LF)
				eol_code = SLIM_MIME_CRLF;
			else
				eol_code = SLIM_T("\015");
			break;
		} else if (ss.s[0] == SLIM_MIME_LF) {
			eol_code = SLIM_T("\012");
			break;
		} else if (slim_ss_iprefix_cs(ss.s, ss.len, SLIM_T("%20"))) {
			/*With some cases, NF3 translates eol code in .svg file to "%20".(Markup language parser
			do it.) So This condition statement handle this situation.
			If there is not this statement, base64 decoder fails because of eol code problem.*/
			eol_code = SLIM_T("%20");
			break;
		} else if (ss.s[0] == 0x20) {
			/*With some cases, NF3 translates eol code in .svg file to '0x20'.
			So This condition statement handle this situation.
			If there is not this statement, base64 decoder fails because of eol code problem..*/
			eol_code = SLIM_T("\x20");
			break;
		} else {	
			SLIM_SS_INC(ss.s, ss.len);
		}
	}
	TURLString_Unlocate(iself->fURL);

	TContentSpec_WriteOpen(in_spec, -1);

	buf = iTDatapChannel_DoWriteStart(iself, in_spec, &writable_size, eol_code);
	
	if(!buf){
		TContentSpec_WriteEnd(in_spec, 0);
		TContentSpec_SetErrorCode(in_spec, SLIM_DATAP_E_NOMEM);
		return SLIM_POLL_ERROR;
	}
	if (writable_size == 0) {
		TContentSpec_WriteEnd(in_spec, 0);
		return SLIM_POLL_ERROR;
	}

	write_size = iTDatapChannel_DoWriteEncodedData(iself, buf, writable_size, eol_code);
	if(write_size <= 0){
		TContentSpec_WriteEnd(in_spec, 0);
		TContentSpec_SetErrorCode(in_spec, SLIM_DATAP_E_READ);
		return SLIM_POLL_ERROR;
	}
	TContentSpec_WriteEnd(in_spec, write_size);
	
	TContentSpec_WriteClose(in_spec);
	iself->fBase.fState = SLIM_DATAP_STATE_DONE;
	return SLIM_POLL_DONE;
}

static void
iTDatapChannel_DoClose(iTDatapChannel *iself) {
}


/**************Following functions is defined in TContentChannelClass which must be override by TContentChannel********************/

static TContentChannel
DatapChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	slim_int err;
	TDatapChannel self;
	iTDatapChannel *iself;

	SLIM_ENTER(DatapChannel_New);
	SLIM_ASSERT(in_class);
	SLIM_ASSERT(in_spec);

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TDATAPCHANNEL);
	self = DatapChannel_New0();
	SLIM_FROM_POP();
	if(!self)
		return slim_nil;

	iself = TDatapChannel_Lock(self);
	err = iDatapChannel_Init(iself, in_class, in_spec);
	switch (err) {
	case SLIM_E_OK:
		iself->fBase.fState = SLIM_DATAP_STATE_NEEDDECODE;
		break;
	case SLIM_E_INVAL:
		TContentSpec_SetErrorCode(in_spec, SLIM_DATAP_E_OPEN);
		iself->fBase.fState = SLIM_DATAP_STATE_DONE;
		break;
	case SLIM_E_NOMEM:
		TContentSpec_SetErrorCode(in_spec, SLIM_DATAP_E_NOMEM);
		iself->fBase.fState = SLIM_DATAP_STATE_DONE;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TDatapChannel_Unlock(self);

	return (TContentChannel)self;	
}

static slim_int
TDatapChannel_Progress(TContentChannel base, TContentSpec in_spec, slim_int *out_sleep)
{
	TDatapChannel self;
	iTDatapChannel *iself;
	slim_int err;

	*out_sleep = SLIM_INT_MAX;
	self = (TDatapChannel)base;
	iself = TDatapChannel_Lock(self);
	
	switch (iself->fBase.fState){
	case SLIM_DATAP_STATE_NEEDDECODE:
		err = iTDatapChannel_DoWrite(iself, in_spec);
		break;
	case SLIM_DATAP_STATE_DONE:
		if (TContentSpec_IsError(in_spec))
			err = SLIM_POLL_ERROR;
		else
			err = SLIM_POLL_DONE;
		break;
	default:
		err = SLIM_POLL_ERROR;
		break;
	}
	
	TDatapChannel_Unlock(self);
	return err;
}

static void
TDatapChannel_Delete(TContentChannel base, TContentSpec in_spec)
{
	TDatapChannel self;
	iTDatapChannel *iself;

	SLIM_ASSERT(base);
	SLIM_ASSERT(in_spec);

	self = (TDatapChannel)base;
	iself = TDatapChannel_Lock(self);
	if (iself->fURL != slim_nil)
		TURLString_Delete(iself->fURL);
	iTDatapChannel_DoClose(iself);
	TDatapChannel_Unlock(self);
	TDatapChannel_Delete0(self);
	
}

static void
TDatapChannel_Abort(TContentChannel base, TContentSpec in_spec)
{
	TDatapChannel self;
	iTDatapChannel *iself;

	SLIM_ASSERT(base);

	self = (TDatapChannel)base;
	iself = TDatapChannel_Lock(self);
	iTDatapChannel_DoClose(iself);
	TDatapChannel_Unlock(self);
}


/*******************************public   API ************************************/

slim_bool
DatapChannel_Initialize(TDatapChannelClass *in_class, TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	SLIM_ASSERT(in_class);

	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = DatapChannel_New;
	in_class->fBase.fDeleteProc = TDatapChannel_Delete;
	in_class->fBase.fProgressProc = TDatapChannel_Progress;
	in_class->fBase.fAbortProc = TDatapChannel_Abort;

	return slim_true;
}

void
DatapChannel_Finalize(TDatapChannelClass *in_class)
{
	ContentChannel_Finalize(&in_class->fBase);
}
