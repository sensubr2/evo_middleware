/*
	slim_tokenizer_inetmsg.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* Ugh!: shold be merged with iTNmlMIMETokenizer */

/*
 * INetMsgTokenizer
 */

#define SLIM_CLIB_CTYPE_RFC822_NONATOM_8BIT_THROUGH	(SLIM_CLIB_CTYPE_RFC822_SPECIALS|SLIM_CLIB_CTYPE_WHITE)

/* utilities */

/* Output:
 * 2: CRLF
 * 1: CR or LF
 * 0: not EOL
 * SLIM_E_INVAL: invalid CR or LF (strict CRLF mode)
 * SLIM_E_WOULDBLOCK: too short
 */
static slim_int
InetMsgTokenizer_CheckEOL(slim_split_ss *inout_ss, slim_bool in_eof, slim_bool in_strict)
{
	slim_split_ss ss[2];
	if(inout_ss[0].len == 0){
		if(!in_eof)
			return SLIM_E_WOULDBLOCK;
		return SLIM_E_EOF;
	}
	SLIM_ASSERT(inout_ss[0].len > 0);
	if(!slim_iseol(inout_ss[0].s[0]))
		return 0;
	ss[0] = inout_ss[0];
	slim_splafter_eol(ss);
	if(ss[1].s[0] == SLIM_C('\x0D')){
		if(ss[1].len == 2)
			return 2;
		if(!in_eof)
			return SLIM_E_WOULDBLOCK;
	}
	if(in_strict)
		return SLIM_E_INVAL;
	return 1;
}
/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: FWS
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 */
slim_int
InetMsgTokenizer_SplitRFCx822FWS(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	slim_char *head;
	slim_int err, eol_len;
	slim_bool strict_eol = (in_flag & SLIM_SPLRFCx822_STRICT_CRLF);

	head = inout_ss[0].s;

	err = SLIM_TKNZ_E_TOOSHORT;
	while(inout_ss[0].len > 0){
		slim_splbefore_span_ctype(inout_ss, SLIM_CLIB_CTYPE_RFC822_WSP);
		if(inout_ss[0].len == 0){
			break;
		}
		eol_len = InetMsgTokenizer_CheckEOL(inout_ss, in_eof, strict_eol);
		if(eol_len > 0){
			if(inout_ss[0].len > eol_len + 1 &&
			   slim_isrfc822_wsp(inout_ss[0].s[eol_len])){
				SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, eol_len + 1);
				continue;
			}
			if(inout_ss[0].len >= eol_len + 1 || in_eof)
				err = SLIM_TKNZ_E_DETERMINED;
		}else if(eol_len != SLIM_E_WOULDBLOCK)
			err = SLIM_TKNZ_E_DETERMINED;
		break;
	}
	if(err == SLIM_TKNZ_E_TOOSHORT && in_eof)
		err = SLIM_TKNZ_E_DETERMINED;

	inout_ss[1].s = head;
	inout_ss[1].len = inout_ss[0].s - head;
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: *([FWS] ccontent/qcontent/dcontent/utext) [FWS]
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 */
static slim_int
InetMsgTokenizer_SplitRFCx822BunchOfToken(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, slim_int in_which)
{
	slim_char *head, *chars;
	slim_int ctype;
	slim_int err, comment_depth = 0;

	head = inout_ss[0].s;

	ctype = (SLIM_CLIB_CTYPE_RFC822_WSP|SLIM_CLIB_CTYPE_EOL);
	if(in_flag & SLIM_SPLRFCx822_STRICT_7BIT) {
		ctype |= SLIM_CLIB_CTYPE_NONASCII;
	}

	switch(in_which){
	case SLIM_SPLBTK_TYPE_QUOTED_STR:
		chars = SLIM_T("\"\\");
		break;
	case SLIM_SPLBTK_TYPE_CFWS:
		chars = SLIM_T("()\\");
		comment_depth = 1;
		break;
	case SLIM_SPLBTK_TYPE_DOMAIN_LIT:
		chars = SLIM_T("[]\\");
		break;
	case SLIM_SPLBTK_TYPE_UNSTRUCTURED:
		chars = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_TKNZ_E_DETERMINED;
		goto exit;
	}

	err = SLIM_TKNZ_E_TOOSHORT;
	while(inout_ss[0].len > 0){
		err = InetMsgTokenizer_SplitRFCx822FWS(inout_ss, in_eof, in_flag);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;

		err = SLIM_TKNZ_E_TOOSHORT;
		slim_splbefore_delim_ctype_or_chars(inout_ss, ctype, chars);
		if(inout_ss[0].len == 0)
			break;

		if(in_which == SLIM_SPLBTK_TYPE_CFWS){
			if(inout_ss[0].s[0] == SLIM_C('(')){
				comment_depth++;
				SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
				continue;
			}else if(inout_ss[0].s[0] == SLIM_C(')')){
				comment_depth--;
				if(comment_depth == 0){
					err = SLIM_TKNZ_E_DETERMINED;
					goto exit;
				}
				SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
			}
		}

		if(inout_ss[0].s[0] == SLIM_C('\\')){
			if(inout_ss[0].len < 2)
				break;
			SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, 2);
			continue;
		}
		if(inout_ss[1].len == 0){
			err = SLIM_TKNZ_E_DETERMINED;
			break;
		}
	}
exit:
	if(err == SLIM_TKNZ_E_TOOSHORT && in_eof)
		err = SLIM_TKNZ_E_DETERMINED;
	inout_ss[1].s = head;
	inout_ss[1].len = inout_ss[0].s - head;
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: comment/quoted-string/domain-literal || invalid string
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
static slim_int
InetMsgTokenizer_SplitRFCx822QuotedX(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, slim_int in_which)
{
	slim_char *head, closer;
	slim_int err, which;

	err = SLIM_TKNZ_E_TOOSHORT;
	head = inout_ss[0].s;

	SLIM_ASSERT(inout_ss[0].len > 0);
	switch(*head){
	case SLIM_C('"'):
		which = SLIM_SPLBTK_TYPE_QUOTED_STR;
		closer = SLIM_C('"');
		break;
	case SLIM_C('('):
		which = SLIM_SPLBTK_TYPE_CFWS;
		closer = SLIM_C(')');
		break;
	case SLIM_C('['):
		which = SLIM_SPLBTK_TYPE_DOMAIN_LIT;
		closer = SLIM_C(']');
		break;
	default:
		which = SLIM_FLAG_NONE;
		closer = 0;
		break;
	}
	if(!(in_which & which)){
		err = SLIM_TKNZ_E_DETERMINED;
		goto exit;
	}

	SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	err = InetMsgTokenizer_SplitRFCx822BunchOfToken(inout_ss, in_eof, in_flag, which);
	if(err == SLIM_TKNZ_E_DETERMINED){
		if(inout_ss[0].len > 0 && inout_ss[0].s[0] == closer){
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		}else{
			err = SLIM_TKNZ_E_INVAL;
		}
		SLIM_ASSERT(inout_ss[0].len >= 0);
	}
exit:
	SLIM_ASSERT(err != SLIM_TKNZ_E_TOOSHORT || !in_eof);

	inout_ss[1].s = head;
	inout_ss[1].len = inout_ss[0].s - head;
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: CFWS || invalid string
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
slim_int
InetMsgTokenizer_SplitRFCx822CFWS(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	slim_char *head;
	slim_int err;

	head = inout_ss[0].s;
	inout_ss[1].s = head;
	inout_ss[1].len = 0;

	if(in_flag & SLIM_SPLRFCx822_MBOX_PTEXT)
		return SLIM_TKNZ_E_DETERMINED;

	err = SLIM_TKNZ_E_DETERMINED;
	while(inout_ss[0].len > 0){
		err = InetMsgTokenizer_SplitRFCx822FWS(inout_ss, in_eof, in_flag);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		if(inout_ss[0].len == 0)
			break;
		err = InetMsgTokenizer_SplitRFCx822QuotedX(inout_ss, in_eof, in_flag, SLIM_SPLBTK_TYPE_CFWS);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		if(inout_ss[1].len == 0)
			break;
	}

	SLIM_ASSERT(err != SLIM_TKNZ_E_TOOSHORT || !in_eof);

	inout_ss[1].len = inout_ss[0].s - head;
	inout_ss[1].s = head;
	return err;
}

slim_int
InetMsgTokenizer_SplitRFCx822Unstructured(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	return InetMsgTokenizer_SplitRFCx822BunchOfToken(inout_ss, in_eof, in_flag, SLIM_SPLBTK_TYPE_UNSTRUCTURED);
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: atom|quoted-string|domain-literal|parameter-token (excluding CFWS) || invalid string
 * ss[2]: whole token
 *
 * NOTE: ss[1].len may be 0, so caller should check it.
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
slim_int
InetMsgTokenizer_SplitRFCx822BasicToken(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, slim_int in_which)
{
	slim_char *head, *chars;
	slim_int err, nonatom_flag;
	slim_split_ss token;

	head = inout_ss[0].s;
	token.len = 0;
	token.s = slim_nil;

	err = InetMsgTokenizer_SplitRFCx822CFWS(inout_ss, in_eof, in_flag);
	if(err != SLIM_TKNZ_E_DETERMINED)
		goto exit;
	if(inout_ss[0].len < 1){
		if(!in_eof)
			err = SLIM_TKNZ_E_TOOSHORT;
		goto exit;
	}

	token.s = inout_ss[0].s;

	if(!(in_flag & SLIM_SPLRFCx822_STRICT_7BIT))
		nonatom_flag = SLIM_CLIB_CTYPE_RFC822_NONATOM_8BIT_THROUGH;
	else
		nonatom_flag = SLIM_CLIB_CTYPE_RFC822_NONATOM;

	if((in_which & (SLIM_SPLBTK_TYPE_PARAM_TOKEN)) && 
	   /* tspecials defined by RFC2045 */
	   (inout_ss[0].s[0] == SLIM_C('.') ||
	    (!slim_isctype(inout_ss[0].s[0], nonatom_flag) &&
	     inout_ss[0].s[0] != SLIM_C('/') &&
	     inout_ss[0].s[0] != SLIM_C('?') &&
	     inout_ss[0].s[0] != SLIM_C('='))
		   )
		){
		chars = SLIM_T("/?=");
		while(inout_ss[0].len){
			slim_splbefore_delim_ctype_or_chars(inout_ss, nonatom_flag, chars);
			if(inout_ss[0].len == 0 && !in_eof){
				err = SLIM_TKNZ_E_TOOSHORT;
				break;
			}else if(inout_ss[0].len == 0 || inout_ss[0].s[0] != SLIM_C('.')){
				err = SLIM_TKNZ_E_DETERMINED;
				break;
			}
			SLIM_ASSERT(inout_ss[0].s[0] == SLIM_C('.'));
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
		}
	}else if((in_which & SLIM_SPLBTK_TYPE_ATOM) &&
		 !slim_isctype(inout_ss[0].s[0], nonatom_flag)){
		/* atom */
		chars = slim_nil;
		if(in_flag & SLIM_SPLRFCx822_MBOX_PTEXT){
			/* for RFC2368 */
			chars = SLIM_T("?&=");
		}
		slim_splbefore_delim_ctype_or_chars(inout_ss, nonatom_flag, chars);
		if(inout_ss[0].len == 0 && !in_eof){
			err = SLIM_TKNZ_E_TOOSHORT;
		}else{
			err = SLIM_TKNZ_E_DETERMINED;
		}
	}else if(in_which & (SLIM_SPLBTK_TYPE_QUOTED_STR|SLIM_SPLBTK_TYPE_DOMAIN_LIT)){
		err = InetMsgTokenizer_SplitRFCx822QuotedX(inout_ss, in_eof, in_flag, in_which);
	}

	if(err == SLIM_TKNZ_E_DETERMINED){
		token.len = inout_ss[0].s - token.s;
		err = InetMsgTokenizer_SplitRFCx822CFWS(inout_ss, in_eof, in_flag);
	}

exit:
	if(err == SLIM_TKNZ_E_TOOSHORT && in_eof){
		SLIM_ASSERT(slim_false);
		err = SLIM_TKNZ_E_INVAL;
	}
	if(err == SLIM_TKNZ_E_DETERMINED){
		inout_ss[2].len = inout_ss[0].s - head;
		inout_ss[2].s = head;
		inout_ss[1] = token;
	}else{
		inout_ss[1].s = head;
		inout_ss[1].len = inout_ss[0].s - head;
		inout_ss[2].s = inout_ss[0].s;
		inout_ss[2].len = 0;
	}
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: token (excluding head and tail CFWS) || invalid string
 * ss[2]: whole token
 *
 * NOTE: ss[1].len may be 0, so caller should check it.
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
slim_int
InetMsgTokenizer_SplitRFCx822DottedToken(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, slim_int in_token_flag)
{
	slim_char *head, *whole_head, *token_head, *token_tail, *dot;
	slim_int err;

	head = inout_ss[0].s;
	whole_head = token_head = token_tail = dot = slim_nil;

	err = SLIM_TKNZ_E_DETERMINED;
	while(inout_ss[0].len > 0){
		if(dot){
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len); /* skip '.' */
		}
		err = InetMsgTokenizer_SplitRFCx822BasicToken(inout_ss, in_eof, in_flag, in_token_flag);
		if(dot && err == SLIM_TKNZ_E_DETERMINED &&
		   inout_ss[1].len == 0){
			/* there's no valid token after '.' */
			err = SLIM_TKNZ_E_INVAL;
			/* revert before invalid '.' */
			SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, -(inout_ss[0].s - dot));
		}
		if(err != SLIM_TKNZ_E_DETERMINED){
			break;
		}

		if(!whole_head)
			whole_head = inout_ss[2].s;
		if(!token_head)
			token_head = inout_ss[1].s;
		token_tail = inout_ss[1].s + inout_ss[1].len;

		if(inout_ss[0].len == 0){
			if(!in_eof)
				err = SLIM_TKNZ_E_TOOSHORT;
			break;
		}
		if(inout_ss[0].s[0] != SLIM_C('.')){
			break;
		}

		dot = inout_ss[0].s;
	}

	if(err != SLIM_TKNZ_E_DETERMINED){
		if(err == SLIM_TKNZ_E_TOOSHORT && in_eof){
			SLIM_ASSERT(slim_false);
			err = SLIM_TKNZ_E_INVAL;
		}
		/* sweep out */
		inout_ss[1].s = head;
		inout_ss[1].len = inout_ss[0].s - head;
		return err;
	}

	inout_ss[2].s = whole_head;
	inout_ss[2].len = inout_ss[0].s - inout_ss[2].s;
	inout_ss[1].s = token_head;
	inout_ss[1].len = token_tail - token_head;
	return SLIM_TKNZ_E_DETERMINED;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: addr-spec (excluding "<" and ">") || invalid string
 * ss[2]: display-name
 *
 * NOTE: range from ss[2].s to ss[0].s is a whole token.
 * NOTE: ss[1].len may be 0, so caller should check it.
 * NOTE: caller should check ss[0].s[0] because this function splits
 *      abc@def:ab
 * into
 *      ss[0] -> :ab
 *      ss[1] -> abc@def
 * and returns SLIM_TKNZ_E_DETERMINED.
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
/* NOTE: input charset must be US-ASCII */
slim_int
InetMsgTokenizer_SplitRFCx822Mailbox(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	enum {
		SLIM_IMTKNZ_SPLMLBX_ST_INITIAL, /* local-part or display name */
		SLIM_IMTKNZ_SPLMLBX_ST_LOCAL_PART,
		SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN,
		SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN_IN_ANGLE,
		SLIM_IMTKNZ_SPLMLBX_STs
	} state = SLIM_IMTKNZ_SPLMLBX_ST_INITIAL;
	slim_int err = SLIM_TKNZ_E_TOOSHORT;
	slim_char *head;
	slim_split_ss disp_name, addr_spec;

	head = disp_name.s = addr_spec.s = inout_ss[0].s;
	disp_name.len = addr_spec.len = 0;

again:
	switch(state){
	case SLIM_IMTKNZ_SPLMLBX_ST_INITIAL:
		err = SLIM_TKNZ_E_INVAL;
		while(inout_ss[0].len > 0){
			err = InetMsgTokenizer_SplitRFCx822LocalPart(inout_ss, in_eof, in_flag);
			if(err != SLIM_TKNZ_E_DETERMINED)
				break;
			addr_spec = inout_ss[1];
			if(inout_ss[0].len > 0 && inout_ss[0].s[0] == SLIM_C('<'))
				break;
			if(addr_spec.len == 0){
				/* there's no valid token */
				err = SLIM_TKNZ_E_INVAL;
				break;
			}
			if(inout_ss[0].len == 0)
				break;

			if(inout_ss[0].s[0] == SLIM_C('@') ||
			   inout_ss[0].s[0] == SLIM_C(',')){
				break;
			}
		}

		if(err != SLIM_TKNZ_E_DETERMINED)
			break;

		if(inout_ss[0].len > 0 && inout_ss[0].s[0] == SLIM_C('<')){
			/* determine display-name */
			disp_name.len = inout_ss[0].s - disp_name.s;
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
			state = SLIM_IMTKNZ_SPLMLBX_ST_LOCAL_PART;
			goto again;
		}

		if(inout_ss[0].len > 0 && inout_ss[0].s[0] == SLIM_C('@')){
			/* is local-part */
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
			state = SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN;
		}else if(inout_ss[0].len == 0 ||
			 inout_ss[0].s[0] == SLIM_C(',')){
			/* may be local-part */
		}else{
			SLIM_ASSERT(slim_false);
			err = SLIM_TKNZ_E_INVAL;
			break;
		}

		if(state != SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN &&
		   (in_flag & SLIM_SPLRFCx822_MBOX_DOMAIN_REQUIRED)){
			err = SLIM_TKNZ_E_INVAL;
			break;
		}

		if(addr_spec.s - disp_name.s > 0){
			slim_int len;
			/* there's a preceding invalid string */
			len = (inout_ss[0].s - addr_spec.s);
			SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, -len);
			err = SLIM_TKNZ_E_INVAL;
			break;
		}

		/* treat as end of local-part */
		/* determine display-name */
		disp_name.s = addr_spec.s;
		disp_name.len = 0;
		err = SLIM_TKNZ_E_DETERMINED;

		if(state == SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN)
			goto again;
		break;
	case SLIM_IMTKNZ_SPLMLBX_ST_LOCAL_PART:
		err = InetMsgTokenizer_SplitRFCx822LocalPart(inout_ss, in_eof, in_flag);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;

		if(inout_ss[0].len == 0){
			if(!in_eof)
				err = SLIM_TKNZ_E_TOOSHORT;
			else
				err = SLIM_TKNZ_E_INVAL;
			break;
		}
		if(inout_ss[1].len == 0){
			/* no local-part */
			err = SLIM_TKNZ_E_INVAL;
			break;
		}
		if(inout_ss[0].s[0] == SLIM_C('>')){
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
			if(in_flag & SLIM_SPLRFCx822_MBOX_DOMAIN_REQUIRED){
				err = SLIM_TKNZ_E_INVAL;
				break;
			}
			/* determine addr-spec */
			addr_spec = inout_ss[2];
			err = InetMsgTokenizer_SplitRFCx822CFWS(inout_ss, in_eof, in_flag);
			break;
		}
		if(inout_ss[0].s[0] == SLIM_C('@')){
			SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
			/* update head of addr-spec */
			addr_spec.s = inout_ss[2].s;
			state = SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN_IN_ANGLE;
			goto again;
		}
		err = SLIM_TKNZ_E_INVAL;
		break;
	case SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN:
	case SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN_IN_ANGLE:
		err = InetMsgTokenizer_SplitRFCx822Domain(inout_ss, in_eof, in_flag);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		if(inout_ss[1].len == 0){
			/* there's no valid token */
			err = SLIM_TKNZ_E_INVAL;
			break;
		}
		if(state == SLIM_IMTKNZ_SPLMLBX_ST_DOMAIN_IN_ANGLE){
			if(inout_ss[0].len == 0 && !in_eof){
				err = SLIM_TKNZ_E_TOOSHORT;
			}else if(inout_ss[0].len > 0 && inout_ss[0].s[0] == SLIM_C('>')){
				/* determine addr-spec */
				addr_spec.len = inout_ss[0].s - addr_spec.s;
				SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
				err = InetMsgTokenizer_SplitRFCx822CFWS(inout_ss, in_eof, in_flag);
			}else{
				err = SLIM_TKNZ_E_INVAL;
			}
		}else{
			/* determine addr-spec */
			addr_spec.len = inout_ss[0].s - addr_spec.s;
		}
		break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	default:
		SLIM_ASSERT(slim_false);
		break;
#endif
	}

	if(err == SLIM_TKNZ_E_TOOSHORT){
		SLIM_ASSERT(!in_eof);
		if(in_eof)
			err = SLIM_TKNZ_E_INVAL;
	}
	if(err == SLIM_TKNZ_E_DETERMINED){
		inout_ss[1] = addr_spec;
		inout_ss[2] = disp_name;
		SLIM_ASSERT(inout_ss[1].len > 0);
	}else{
		/* sweep out */
		inout_ss[1].s = head;
		inout_ss[1].len = inout_ss[0].s - head;
		inout_ss[2].s = inout_ss[0].s;
		inout_ss[2].len = 0;
	}
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: mailbox-list || invalid string
 *
 * NOTE: ss[1].len may be 0, so caller should check it.
 * NOTE: caller should check ss[0].s[0] because this function splits
 *      abc@def:ab
 * into
 *      ss[0] -> :ab
 *      ss[1] -> abc@def
 * and returns SLIM_TKNZ_E_DETERMINED.
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
slim_int
InetMsgTokenizer_SplitRFCx822MailboxList(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	slim_char *head, *tail;
	slim_int err;

	head = tail = inout_ss[0].s;

	err = SLIM_TKNZ_E_TOOSHORT;
	while(inout_ss[0].len > 0){
		err = InetMsgTokenizer_SplitRFCx822Mailbox(inout_ss, in_eof, in_flag);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		tail = inout_ss[0].s;

		err = SLIM_TKNZ_E_TOOSHORT;
		if(inout_ss[0].len == 0)
			break;
		if(inout_ss[0].s[0] != SLIM_C(',')){
			err = SLIM_TKNZ_E_DETERMINED;
			break;
		}
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	}

	if(err == SLIM_TKNZ_E_TOOSHORT){
		if(!in_eof)
			return err;
		SLIM_ASSERT(slim_false);
		err = SLIM_TKNZ_E_DETERMINED;
	}

	inout_ss[1].s = head;
	inout_ss[1].len = (tail - head);
	if(inout_ss[1].len > 0){
		err = SLIM_TKNZ_E_DETERMINED;
		inout_ss[0].len += (inout_ss[0].s - head) - inout_ss[1].len;
		inout_ss[0].s = head + inout_ss[1].len;
	}else{
		err = SLIM_TKNZ_E_INVAL;
		inout_ss[1].s = head;
		inout_ss[1].len = (inout_ss[0].s - head);
	}
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * ss[0]: trailing string
 * ss[1]: field body (last CRLF is skipped) || invalid string
 * ss[2]: field name (excluding ":")
 *
 * NOTE: ss[0].len may be 0 when there is an invalid CR or LF(strict eol mode) at the begining of data.
 * 
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
slim_int
InetMsgTokenizer_SplitRFCx822Field(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	slim_int err, eol_len, ctype_flag;
	slim_char *head;
	slim_bool strict_eol = (in_flag & SLIM_SPLRFCx822_STRICT_CRLF);

	head = inout_ss[0].s;

	if(inout_ss[0].len < 1){
		err = SLIM_TKNZ_E_TOOSHORT;
		goto exit;
	}
		
	/* split field-name */
	if(!(in_flag & SLIM_SPLRFCx822_STRICT_7BIT))
		ctype_flag = SLIM_CLIB_CTYPE_WHITE;
	else
		ctype_flag = SLIM_CLIB_CTYPE_NONGRAPH;

	slim_splbefore_delim_ctype_or_chars(inout_ss, ctype_flag, SLIM_T(":"));
	if(inout_ss[0].len == 0){
		err = SLIM_TKNZ_E_TOOSHORT;
		goto exit;
	}
	if(inout_ss[0].s[0] != SLIM_C(':')){
		err = SLIM_TKNZ_E_INVAL;
		goto exit;
	}
	/* determine field-name */
	inout_ss[2].s = head;
	inout_ss[2].len = inout_ss[0].s - head;
	SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	
	err = InetMsgTokenizer_SplitRFCx822Unstructured(inout_ss, in_eof, in_flag);
	if(err != SLIM_TKNZ_E_DETERMINED)
		goto exit;

	eol_len = InetMsgTokenizer_CheckEOL(inout_ss, in_eof, strict_eol);
	if(eol_len > 0){
		/* skip EOL */
		SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, eol_len);
		err = SLIM_TKNZ_E_DETERMINED;
	}else{
		if(eol_len == SLIM_E_WOULDBLOCK)
			err = SLIM_TKNZ_E_TOOSHORT;
		else if(eol_len == SLIM_E_EOF)
			err = SLIM_TKNZ_E_DETERMINED;
		else
			err = SLIM_TKNZ_E_INVAL;
	}

exit:
	if(err == SLIM_TKNZ_E_TOOSHORT && in_eof){
		err = SLIM_TKNZ_E_INVAL;
	}

	if(err == SLIM_TKNZ_E_DETERMINED ||
	   err == SLIM_TKNZ_E_TOOSHORT)
		return err;

	/* skip invalid field */
	err = SLIM_TKNZ_E_INVAL;
	while(inout_ss[0].len > 0){
		if(!slim_splbefore_eol(inout_ss)){
			if(!in_eof)
				err = SLIM_TKNZ_E_TOOSHORT;
			break;
		}
		eol_len = InetMsgTokenizer_CheckEOL(inout_ss, in_eof, strict_eol);
		if(eol_len > 0){
			SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, eol_len);
		}else{
			if(eol_len == SLIM_E_WOULDBLOCK)
				err = SLIM_TKNZ_E_TOOSHORT;
			break;
		}
		if(inout_ss[0].len == 0 || !slim_isrfc822_wsp(inout_ss[0].s[0])){
			break;
		}
	}

	inout_ss[1].s = head;
	inout_ss[1].len = inout_ss[0].s - head;
	inout_ss[2].s = inout_ss[0].s;
	inout_ss[2].len = 0;
	return err;
}

/* NOTE: inout_ss should have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 *
 * Output:
 * inout_ss[0] = trailing string(may contains next ';')
 * inout_ss[1] = param-value || invalid string
 * inout_ss[2] = param-name
 *
 * Return:
 * SLIM_TKNZ_E_DETERMINED
 * SLIM_TKNZ_E_TOOSHORT
 * SLIM_TKNZ_E_INVAL
 */
slim_int
InetMsgTokenizer_SplitMIMEParameter(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag)
{
	slim_int err;
	slim_char *head, *begin;
	slim_split_ss trail;
	
	head = inout_ss[0].s;
	if(inout_ss[0].len < 1){
		err = SLIM_TKNZ_E_TOOSHORT;
		goto exit;
	}

	begin = slim_nil;
	/* split by naked ';' */
	while(inout_ss[0].len > 0){
		err = InetMsgTokenizer_SplitRFCx822BasicToken(inout_ss, in_eof, in_flag, 
			SLIM_SPLBTK_TYPE_PARAM_TOKEN|SLIM_SPLBTK_TYPE_QUOTED_STR);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		if(inout_ss[0].len == 0)
			break;
		if(inout_ss[0].s[0] == SLIM_C(';')){
			if(begin == slim_nil){
				begin = inout_ss[0].s;
			}else{
				break;
			}
		}
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	}
	
	if(begin == slim_nil){
		if(in_eof)
			err = SLIM_TKNZ_E_INVAL;
		else
			err = SLIM_TKNZ_E_TOOSHORT;
		goto exit;
	}else if(inout_ss[0].len == 0 && !in_eof){
		err = SLIM_TKNZ_E_TOOSHORT;
		goto exit;
	}
	SLIM_ASSERT(inout_ss[0].len == 0 || inout_ss[0].s[0] == SLIM_C(';'));

	inout_ss[1].s = begin;
	inout_ss[1].len = inout_ss[0].s - begin;

	SLIM_SS_INC(inout_ss[1].s, inout_ss[1].len); /* skip ';' */
	if(inout_ss[1].len == 0){
		/* must be a blank parameter(";;") */
		inout_ss[1].s = inout_ss[2].s = inout_ss[0].s;
		inout_ss[2].len = 0;
		return SLIM_TKNZ_E_DETERMINED;
	}

	/* backup ss[0] */
	trail = inout_ss[0];

	inout_ss[0] = inout_ss[1];

	err = InetMsgTokenizer_SplitRFCx822BasicToken(inout_ss, slim_true, in_flag, SLIM_SPLBTK_TYPE_PARAM_TOKEN);
	if(err != SLIM_TKNZ_E_DETERMINED){
		inout_ss[0] = trail; /* revert */
		goto exit;
	}

	if(inout_ss[0].len == 0) {
		/* there's no '=' */
		/* Ugh!: treat as param-name */
	}else if(inout_ss[0].s[0] != SLIM_C('=')){
		inout_ss[0] = trail; /* revert */
		err = SLIM_TKNZ_E_INVAL;
		goto exit;
	}else{
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len); /* skip '=' */
	}
	inout_ss[2] = inout_ss[1];
	inout_ss[1] = inout_ss[0];
	inout_ss[0] = trail; /* revert */
	return SLIM_TKNZ_E_DETERMINED;

exit:
	if(err != SLIM_TKNZ_E_DETERMINED){
		if(err == SLIM_TKNZ_E_TOOSHORT && in_eof)
			err = SLIM_TKNZ_E_INVAL;
		inout_ss[1].s = head;
		inout_ss[1].len = inout_ss[0].s - head;
		inout_ss[2].s = inout_ss[0].s;
		inout_ss[2].len = 0;
	}
	return err;
}

/** private **/

/*
 * BoundaryStack
 */

TFixedString
TInetMsgTknzBStack_Nth(TInetMsgTknzBStack *self, slim_int in_nth)
{
	slim_int index;

	SLIM_ASSERT(in_nth >= 0);
	index = self->fDepth - in_nth - 1;
	if(index < 0){
		return slim_nil;
	}

	if(index >= SLIM_IMTKNZBSTACK_RESERVED_SIZE){
		return self->fExtraStack[index];
	}else{
		return self->fStack[index];
	}
}

#define TInetMsgTknzBStack_Depth(self) ((self)->fDepth)

#define SLIM_IMTKNZBSTACK_BLOCKSIZE	16

static slim_bool
TInetMsgTknzBStack_Push(TInetMsgTknzBStack *self, slim_char *in_s, slim_int in_len)
{
	TFixedString *stack;
	SLIM_ASSERT(self->fDepth >= 0);

	if(self->fDepth < SLIM_IMTKNZBSTACK_RESERVED_SIZE){
		stack = self->fStack;
	}else{
		if(self->fSize == 0){
			SLIM_ASSERT(self->fExtraStack == slim_nil);
			self->fExtraStack = slim_memory_zeroalloc(sizeof(TFixedString) * SLIM_IMTKNZBSTACK_BLOCKSIZE);
			if(!self->fExtraStack)
				return slim_false;
			self->fSize = (slim_short)SLIM_IMTKNZBSTACK_BLOCKSIZE;
		}else if(self->fDepth == (self->fSize + SLIM_IMTKNZBSTACK_RESERVED_SIZE)){
			void *ptr;
			/* expand */
			ptr = slim_memory_realloc(self->fExtraStack, sizeof(TFixedString) * (self->fSize + SLIM_IMTKNZBSTACK_BLOCKSIZE));
			if(!ptr)
				return slim_false;
			self->fExtraStack = ptr;
			self->fSize += SLIM_IMTKNZBSTACK_BLOCKSIZE;
		}
		stack = self->fExtraStack;
	}

	stack[self->fDepth] = FixedString_NewSS(in_s, in_len);
	if(!stack[self->fDepth])
		return slim_false;
	self->fDepth++;
	return slim_true;
}

static void
TInetMsgTknzBStack_Pop(TInetMsgTknzBStack *self)
{
	TFixedString *stack;
	SLIM_ASSERT(self->fDepth > 0);
	if(self->fDepth <= 0){
		return;
	}
	if(self->fDepth <= SLIM_IMTKNZBSTACK_RESERVED_SIZE){
		stack = self->fStack;
	}else{
		SLIM_ASSERT(self->fExtraStack != slim_nil);
		stack = self->fExtraStack;
	}

	self->fDepth--;
	SLIM_ASSERT(stack[self->fDepth] != slim_nil);
	TFixedString_Delete(stack[self->fDepth]);
	stack[self->fDepth] = slim_nil;
}

static void
TInetMsgTknzBStack_Initialize(TInetMsgTknzBStack *self)
{
	self->fDepth = self->fSize = 0;
	self->fExtraStack = slim_nil;
}

static void
TInetMsgTknzBStack_Finalize(TInetMsgTknzBStack *self)
{
	if(self->fDepth > 0){
		while(self->fDepth > 0){
			TInetMsgTknzBStack_Pop(self);
		}
	}
	if(self->fExtraStack)
		slim_memory_free(self->fExtraStack);
}


#define TInetMsgToken_SetType(self, type)  ((self)->fBase.fType = (type))
#define TInetMsgToken_SetSS(self, s, len) SLIM_SPLIT_SS_SET((self)->fBase.fWhole, (s), (len));

#define SLIM_MIMEMSGTKNZ_F_HEADER	0x00000001
#define SLIM_MIMEMSGTKNZ_F_BODY		0x00000002
#define SLIM_MIMEMSGTKNZ_F_PREAMBLE	0x00000004
#define SLIM_MIMEMSGTKNZ_F_EPILOGUE	0x00000008
#define SLIM_MIMEMSGTKNZ_F_MESSAGE	0x00000010
#define SLIM_MIMEMSGTKNZ_F_PART		0x00000020
#define SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY	0x00000100
#define SLIM_MIMEMSGTKNZ_F_END_LAST	0x00001000

enum {
	SLIM_MIMEMSGTKNZ_S_MSG_HEADER = (SLIM_MIMEMSGTKNZ_F_HEADER |
					 SLIM_MIMEMSGTKNZ_F_MESSAGE),
	SLIM_MIMEMSGTKNZ_S_END_MSG_HDR = (SLIM_MIMEMSGTKNZ_F_HEADER |
					  SLIM_MIMEMSGTKNZ_F_MESSAGE |
					  SLIM_MIMEMSGTKNZ_F_END_LAST),
	SLIM_MIMEMSGTKNZ_S_MSG_BODY = (SLIM_MIMEMSGTKNZ_F_BODY |
				       SLIM_MIMEMSGTKNZ_F_MESSAGE),
	SLIM_MIMEMSGTKNZ_S_PREAMBLE_OR_BOUNDARY = (SLIM_MIMEMSGTKNZ_F_PREAMBLE |
						   SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY),
	SLIM_MIMEMSGTKNZ_S_PREAMBLE = (SLIM_MIMEMSGTKNZ_F_PREAMBLE),
	SLIM_MIMEMSGTKNZ_S_PART_HDR_OR_BOUNDARY = (SLIM_MIMEMSGTKNZ_F_HEADER |
						   SLIM_MIMEMSGTKNZ_F_PART |
						   SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY),
	SLIM_MIMEMSGTKNZ_S_PART_HEADER = (SLIM_MIMEMSGTKNZ_F_HEADER |
					  SLIM_MIMEMSGTKNZ_F_PART),
	SLIM_MIMEMSGTKNZ_S_END_PART_HDR = (SLIM_MIMEMSGTKNZ_F_HEADER |
					   SLIM_MIMEMSGTKNZ_F_PART |
					   SLIM_MIMEMSGTKNZ_F_END_LAST),
	SLIM_MIMEMSGTKNZ_S_PART_BODY_OR_BOUNDARY = (SLIM_MIMEMSGTKNZ_F_BODY |
						    SLIM_MIMEMSGTKNZ_F_PART |
						    SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY),
	SLIM_MIMEMSGTKNZ_S_PART_BODY = (SLIM_MIMEMSGTKNZ_F_BODY |
					SLIM_MIMEMSGTKNZ_F_PART), 
	SLIM_MIMEMSGTKNZ_S_EPILOGUE_OR_BOUNDARY = (SLIM_MIMEMSGTKNZ_F_EPILOGUE |
						   SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY),
	SLIM_MIMEMSGTKNZ_S_EPILOGUE = (SLIM_MIMEMSGTKNZ_F_EPILOGUE),
	SLIM_MIMEMSGTKNZ_S_LAST_EPILOGUE = (SLIM_MIMEMSGTKNZ_F_EPILOGUE |
					    SLIM_MIMEMSGTKNZ_F_END_LAST),
	SLIM_MIMEMSGTKNZ_STATEs
};

#define TInetMsgTokenizer_State(self) ((self)->fState)
#define TInetMsgTokenizer_SetState(self,state) ((self)->fState = (state))

#define TInetMsgTokenizer_NthBoundary(self,n) (TInetMsgTknzBStack_Nth(&(self)->fBoundaryStack, (n)))
#define TInetMsgTokenizer_PopBoundary(self) (TInetMsgTknzBStack_Pop(&(self)->fBoundaryStack))

static slim_int
InetMsgTokenizer_ReadAsField(slim_split_ss *inout_ss, slim_bool in_eof, slim_int in_flag, TInetMsgToken *out_token)
{
	slim_char *head;
	slim_int err, eol_len;
	slim_bool strict_eol;
	
	head = inout_ss[0].s;

	strict_eol = (in_flag & SLIM_SPLRFCx822_STRICT_CRLF);
	err = InetMsgTokenizer_SplitRFCx822Field(inout_ss, in_eof, in_flag);
	TInetMsgToken_SetSS(out_token, head, inout_ss[0].s - head);

	if(err != SLIM_TKNZ_E_DETERMINED){
		TInetMsgToken_SetType(out_token, SLIM_XXTOKEN_TYPE_UNKNOWN);
		return err;
	}

	out_token->u.Field.fName = inout_ss[2];
	out_token->u.Field.fBody = inout_ss[1];
	eol_len = InetMsgTokenizer_CheckEOL(inout_ss, in_eof, strict_eol);
	if(eol_len > 0 || eol_len == SLIM_E_EOF){
		TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_LAST_FIELD);
	}else{
		TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_FIELD);
	}
	return SLIM_TKNZ_E_DETERMINED;
}

#define InetMsgTokenizer_ReadAsDashBoundaryTP(ss,eof,boundary,flag,type) InetMsgTokenizer_ReadAsDashBoundaryTPX((ss),(eof),(boundary),(flag),(type),slim_false)
#define InetMsgTokenizer_ReadAsDelimiterTP(ss,eof,boundary,flag,type) InetMsgTokenizer_ReadAsDashBoundaryTPX((ss),(eof),(boundary),(flag),(type),slim_true)

/* output:
 * inout_ss[0] = trailing string
 * inout_ss[1] = (dash-boundary and transport-padding) or string to discard
 * inout_ss[2] = delimiter's CRLF
 */
static slim_int
InetMsgTokenizer_ReadAsDashBoundaryTPX(slim_split_ss *inout_ss, slim_bool in_eof, slim_split_ss *in_boundary, slim_int in_flag, TInetMsgToken *out_token, slim_bool in_delimiter)
{
	slim_char *head;
	slim_int eol_len, err;
	slim_bool strict_eol;

	head = inout_ss[0].s;
	strict_eol = (in_flag & SLIM_SPLRFCx822_STRICT_CRLF);

	inout_ss[2].s = inout_ss[1].s = head;
	inout_ss[2].len = inout_ss[1].len = 0;

	err = SLIM_TKNZ_E_TOOSHORT;
	if(in_delimiter){
		eol_len = InetMsgTokenizer_CheckEOL(inout_ss, in_eof, strict_eol);
		if(eol_len <= 0){
			if(eol_len != SLIM_E_WOULDBLOCK)
				err = SLIM_TKNZ_E_INVAL;
			goto exit;
		}
		SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, eol_len);
		inout_ss[2].s = head;
		inout_ss[2].len = eol_len;
	}

	if(inout_ss[0].len < 2){
		goto exit;
	}

	if(inout_ss[0].s[0] != SLIM_C('-') ||
	   inout_ss[0].s[1] != SLIM_C('-')){
		err = SLIM_TKNZ_E_INVAL;
		goto exit;
	}
	SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, 2);

	if(inout_ss[0].len < in_boundary->len){
		goto exit;
	}
	if(!slim_ss_prefix_ss(inout_ss[0].s, inout_ss[0].len, in_boundary->s, in_boundary->len)){
		err = SLIM_TKNZ_E_INVAL;
		goto exit;
	}
	out_token->u.Boundary.s = inout_ss[0].s;
	out_token->u.Boundary.len = in_boundary->len;
	SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, in_boundary->len);

	if(inout_ss[0].len < 1 && !in_eof){
		goto exit;
	}

	TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_DELIMITER);
	if(inout_ss[0].s[0] == SLIM_C('-')){
		if(inout_ss[0].len < 2)
			goto exit;
		if(inout_ss[0].s[1] == SLIM_C('-')){
			SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, 2);
			TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER);
		}
		if(inout_ss[0].len < 1 && !in_eof)
			goto exit;
	}

	if(inout_ss[0].len >= 1 &&
	   !slim_isrfc822_wsp(inout_ss[0].s[0]) &&
	   !slim_iseol(inout_ss[0].s[0])){
		err = SLIM_TKNZ_E_INVAL;
		goto exit;
	}

	/* skip transport-padding */
	if(!slim_splbefore_span_ctype(inout_ss, SLIM_CLIB_CTYPE_RFC822_WSP) && !in_eof)
		goto exit;

	eol_len = InetMsgTokenizer_CheckEOL(inout_ss, in_eof, strict_eol);
	if(eol_len <= 0 &&
	   eol_len != SLIM_E_EOF){
		if(eol_len != SLIM_E_WOULDBLOCK)
			err = SLIM_TKNZ_E_INVAL;
		goto exit;
	}
	if(!in_delimiter){
		SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, eol_len);
	}
	err = SLIM_TKNZ_E_DETERMINED;
exit:
	if(err == SLIM_TKNZ_E_TOOSHORT && in_eof)
		err = SLIM_TKNZ_E_INVAL;
	TInetMsgToken_SetSS(out_token, head, inout_ss[0].s - head);
	inout_ss[1] = out_token->fBase.fWhole;
	SLIM_SS_FORWARD(inout_ss[1].s, inout_ss[1].len, inout_ss[2].len);
	return err;
}

static slim_int
InetMsgTokenizer_ReadAsBodyX(slim_split_ss *inout_ss, slim_bool in_eof, slim_split_ss *in_boundary, slim_int in_flag, TInetMsgToken *out_token, slim_int in_which)
{
	slim_int err, first_eol_len;
	slim_char *head, *tail;

	SLIM_ASSERT(in_boundary->s != slim_nil && in_boundary->len > 0);

	head = tail = inout_ss[0].s;
	err = SLIM_TKNZ_E_TOOSHORT;
	if(inout_ss[0].len < 1){
		goto too_short;
	}

	first_eol_len = 0;

	if(in_which & SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY){
		if(in_which & SLIM_MIMEMSGTKNZ_F_PREAMBLE){
			err = InetMsgTokenizer_ReadAsDashBoundaryTP(inout_ss, in_eof, in_boundary, in_flag, out_token);
		}else{
			err = InetMsgTokenizer_ReadAsDelimiterTP(inout_ss, in_eof, in_boundary, in_flag, out_token);
			first_eol_len = inout_ss[2].len;
		}
		if(err == SLIM_TKNZ_E_DETERMINED ||
		   err == SLIM_TKNZ_E_TOOSHORT){
			return err;
		}
		if (in_which & SLIM_MIMEMSGTKNZ_F_PREAMBLE) {
			/* dash-boundary doesn't include CRLF */
			slim_splafter_eol(inout_ss);
		} else {
			/* delimiter := CRLF dash-boundary */
			slim_splbefore_eol(inout_ss);
		}
		tail = inout_ss[0].s;
	}

	/*
	 * Ugh!: Todo: We should consider whether we can merge the above "if" block and
	 * Ugh!: Todo: the below "while" block.
	 */

	while(inout_ss[0].len > 0){
		if (in_which & SLIM_MIMEMSGTKNZ_F_PREAMBLE) {
			err = InetMsgTokenizer_ReadAsDashBoundaryTP(inout_ss, in_eof, in_boundary, in_flag, out_token);
		} else {
			err = InetMsgTokenizer_ReadAsDelimiterTP(inout_ss, in_eof, in_boundary, in_flag, out_token);
		}
		if(err == SLIM_TKNZ_E_DETERMINED ||
		   err == SLIM_TKNZ_E_TOOSHORT){
			if((tail - head) > 0){
				/* purge preceding data */
				break;
			}
			return err;
		}

		if (in_which & SLIM_MIMEMSGTKNZ_F_PREAMBLE) {
			/* dash-boundary doesn't include CRLF */
			slim_splafter_eol(inout_ss);
		} else {
			/* delimiter := CRLF dash-boundary */
			slim_splbefore_eol(inout_ss);
		}
		tail = inout_ss[0].s;
	}

	if((tail - head) > 0){
		if(in_which & SLIM_MIMEMSGTKNZ_F_PREAMBLE){
			TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_PREAMBLE);
		}else if(in_which & SLIM_MIMEMSGTKNZ_F_EPILOGUE){
			TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_EPILOGUE);
		}else{
			SLIM_ASSERT(in_which & SLIM_MIMEMSGTKNZ_F_BODY);
			TInetMsgToken_SetType(out_token, SLIM_MIMEMSGTKN_TYPE_BODY);
		}
		head += first_eol_len; /* remove first CRLF */
		TInetMsgToken_SetSS(out_token, head, tail - head);
		return SLIM_TKNZ_E_DETERMINED;
	}

too_short:
	if(err == SLIM_TKNZ_E_TOOSHORT && in_eof){
		SLIM_ASSERT(slim_false);
		err = SLIM_TKNZ_E_INVAL;
	}

	TInetMsgToken_SetType(out_token, SLIM_XXTOKEN_TYPE_UNKNOWN);
	TInetMsgToken_SetSS(out_token, head, inout_ss[0].s - head);
	return err;
}

/* inout_ss[0]: field-body
 * inout_ss[1]: field-name
 *
 * inout_ss is an array that have SLIM_IMTKNZ_SS_ARRAY_MAX elements.
 */
slim_bool
TInetMsgTokenizer_FindBoundary(TInetMsgTokenizer *self, slim_split_ss *inout_ss, slim_split_ss *out_boundary)
{
	slim_int err;

	if(!slim_ss_istreq_ss(inout_ss[1].s, inout_ss[1].len, SLIM_T("content-type"), 12)){
		return slim_false;
	}

	err = SLIM_E_OK;
	while(inout_ss[0].len > 0){
		err = InetMsgTokenizer_SplitMIMEParameter(inout_ss, slim_true, SLIM_FLAG_NONE);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		if(slim_ss_istreq_cs(inout_ss[2].s, inout_ss[2].len, SLIM_T("boundary"))){
			*out_boundary = inout_ss[1];
			inout_ss[0] = inout_ss[1];
			if(Tokenizer_SplitQuotedText(inout_ss)){
				*out_boundary = inout_ss[1];
			}
			return slim_true;
		}
	}
	return slim_false;
}

static void
TInetMsgTokenizer_EndHeader(TInetMsgTokenizer *self)
{
	TFixedString next_b;

	next_b = TInetMsgTokenizer_NthBoundary(self, 0);
	if(TInetMsgTokenizer_State(self) == SLIM_MIMEMSGTKNZ_S_END_MSG_HDR &&
	   !next_b){
		TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_MSG_BODY);
	}else if(self->fCurrentBoundary != next_b){
		TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_PREAMBLE_OR_BOUNDARY);
		if (self->fCurrentBoundary) {
			TFixedString_Delete(self->fCurrentBoundary);
		}
		if (next_b == slim_nil) {
			self->fCurrentBoundary = slim_nil;
		} else {
			self->fCurrentBoundary = FixedString_NewFS(next_b);
		}
	}else{
		TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_PART_BODY_OR_BOUNDARY);
	}
}

static slim_int
TInetMsgTokenizer_Read(TTokenizer *base, TReaderInput *in_input)
{
	TInetMsgTokenizer *self = (TInetMsgTokenizer *)base;
	TInetMsgTokenizerClass *myclass = TInetMsgTokenizer_Class(self);
	slim_int err, state;
	slim_bool eof, found;
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX], boundary;
	TFixedString target_boundary;

	SLIM_SPLIT_SS_SET(ss[0], TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));
	eof = TReaderInput_HasEOF(in_input);

again:
	TInetMsgToken_SetType(&self->fToken, SLIM_XXTOKEN_TYPE_UNKNOWN);
	TInetMsgToken_SetSS(&self->fToken, ss[0].s, 0);
	state = TInetMsgTokenizer_State(self);
	switch(state){
	case SLIM_MIMEMSGTKNZ_S_PART_HDR_OR_BOUNDARY:
		SLIM_ASSERT(self->fCurrentBoundary);
		SLIM_SPLIT_SS_SET(boundary, TFixedString_Lock(self->fCurrentBoundary), TFixedString_Length(self->fCurrentBoundary));
		err = InetMsgTokenizer_ReadAsDelimiterTP(ss, eof, &boundary, self->fSplitFlag, &self->fToken);
		TFixedString_Unlock(self->fCurrentBoundary);
		if(err == SLIM_TKNZ_E_DETERMINED){
			if(self->fToken.fBase.fType == SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER){
				if(TInetMsgTokenizer_NthBoundary(self, 1) == slim_nil){
					TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_LAST_EPILOGUE);
				}else{
					TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_EPILOGUE_OR_BOUNDARY);
				}
			}
			break;
		}
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, -ss[1].len);
		TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_PART_HEADER);
		/* fall through */
	case SLIM_MIMEMSGTKNZ_S_MSG_HEADER:
	case SLIM_MIMEMSGTKNZ_S_PART_HEADER:
		err = InetMsgTokenizer_ReadAsField(ss, eof, self->fSplitFlag, &self->fToken);
		if(err != SLIM_TKNZ_E_DETERMINED)
			break;
		ss[1] = self->fToken.u.Field.fName;
		ss[0] = self->fToken.u.Field.fBody;
		if(myclass->fFindBoundary){
			found = (*myclass->fFindBoundary)(self, ss, &boundary);
		}else{
			found = TInetMsgTokenizer_FindBoundary(self, ss, &boundary);
		}
		if(found){
			if(!TInetMsgTokenizer_PushBoundary(self, boundary.s, boundary.len)){
				err = SLIM_TKNZ_E_NOMEM;
				break;
			}
		}
		if(self->fToken.fBase.fType == SLIM_MIMEMSGTKN_TYPE_LAST_FIELD){
			if(state == SLIM_MIMEMSGTKNZ_S_MSG_HEADER)
				TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_END_MSG_HDR);
			else
				TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_END_PART_HDR);
		}
		break;
	case SLIM_MIMEMSGTKNZ_S_END_MSG_HDR:
	case SLIM_MIMEMSGTKNZ_S_END_PART_HDR:
		TInetMsgTokenizer_EndHeader(self);
		goto again;
	case SLIM_MIMEMSGTKNZ_S_PREAMBLE_OR_BOUNDARY:
	case SLIM_MIMEMSGTKNZ_S_PREAMBLE:
	case SLIM_MIMEMSGTKNZ_S_PART_BODY_OR_BOUNDARY:
	case SLIM_MIMEMSGTKNZ_S_PART_BODY:
	case SLIM_MIMEMSGTKNZ_S_EPILOGUE_OR_BOUNDARY:
	case SLIM_MIMEMSGTKNZ_S_EPILOGUE:
		if(state & SLIM_MIMEMSGTKNZ_F_EPILOGUE){
			target_boundary = TInetMsgTokenizer_NthBoundary(self, 1);
		}else{
			target_boundary = self->fCurrentBoundary;
		}
		SLIM_ASSERT(target_boundary);
		SLIM_SPLIT_SS_SET(boundary, TFixedString_Lock(target_boundary), TFixedString_Length(target_boundary));
			
		err = InetMsgTokenizer_ReadAsBodyX(ss, eof, &boundary, self->fSplitFlag, &self->fToken, state);
		TFixedString_Unlock(target_boundary);

		if(err != SLIM_TKNZ_E_DETERMINED)
			break;

		if((state & SLIM_MIMEMSGTKNZ_F_EPILOGUE) &&
		   self->fToken.fBase.fType != SLIM_MIMEMSGTKN_TYPE_EPILOGUE){
			/* end of epilogue */
			SLIM_ASSERT(self->fCurrentBoundary != slim_nil);
			TInetMsgTokenizer_PopBoundary(self);
			TFixedString_Delete(self->fCurrentBoundary);
			self->fCurrentBoundary = FixedString_NewFS(TInetMsgTokenizer_NthBoundary(self, 0));
		}

		if(self->fToken.fBase.fType == SLIM_MIMEMSGTKN_TYPE_DELIMITER){
			TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_PART_HDR_OR_BOUNDARY);
		}else if(self->fToken.fBase.fType == SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER){
			if(TInetMsgTokenizer_NthBoundary(self, 1) == slim_nil){
				TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_LAST_EPILOGUE);
			}else{
				TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_EPILOGUE_OR_BOUNDARY);
			}
		}else{
			TInetMsgTokenizer_SetState(self, (state & ~SLIM_MIMEMSGTKNZ_F_OR_BOUNDARY));
		}
		break;
	case SLIM_MIMEMSGTKNZ_S_LAST_EPILOGUE:
		SLIM_ASSERT(TInetMsgTokenizer_NthBoundary(self, 1) == slim_nil);
		SLIM_ASSERT(self->fCurrentBoundary);
		err = SLIM_TKNZ_E_DETERMINED;
		TInetMsgToken_SetType(&self->fToken, SLIM_MIMEMSGTKN_TYPE_EPILOGUE);
		TInetMsgToken_SetSS(&self->fToken, ss[0].s, ss[0].len);
		break;
	case SLIM_MIMEMSGTKNZ_S_MSG_BODY:
		SLIM_ASSERT(!self->fCurrentBoundary);
		err = SLIM_TKNZ_E_DETERMINED;
		TInetMsgToken_SetType(&self->fToken, SLIM_MIMEMSGTKN_TYPE_BODY);
		TInetMsgToken_SetSS(&self->fToken, ss[0].s, ss[0].len);
		break;
	default:
		SLIM_ASSERT(slim_false);
		TInetMsgToken_SetSS(&self->fToken, ss[0].s, ss[0].len);
		err = SLIM_TKNZ_E_INVAL;
		break;
	}

	if(err == SLIM_TKNZ_E_DETERMINED && self->fToken.fBase.fType == SLIM_XXTOKEN_TYPE_UNKNOWN){
		err = SLIM_TKNZ_E_INVAL;
	}
	SLIM_ASSERT(err != SLIM_TKNZ_E_INVAL || self->fToken.fBase.fWhole.len > 0);
	SLIM_ASSERT(err != SLIM_TKNZ_E_TOOSHORT || !eof);
	return err;
}

static TxxToken *
TInetMsgTokenizer_CurrentToken(TTokenizer *in_base)
{
	TInetMsgTokenizer *self = (TInetMsgTokenizer *)in_base;
	return &self->fToken.fBase;
}

static void
TInetMsgTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TInetMsgTokenizer *self = (TInetMsgTokenizer *)in_base;
	slim_memset(&self->fToken, 0, sizeof(self->fToken));
	self->fToken.fBase.fCharSet = SLIM_CHARSET_UNKNOWN;
}

static slim_bool
TInetMsgTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	TInetMsgTokenizer *self = (TInetMsgTokenizer *)in_base;
	TInetMsgTokenizerClass *myclass = (TInetMsgTokenizerClass *)in_base_class;
	self->fSplitFlag = myclass->fDefaultSplitFlag;
	self->fCurrentBoundary = slim_nil;
	TInetMsgTknzBStack_Initialize(&self->fBoundaryStack);
	TInetMsgTokenizer_SetState(self, SLIM_MIMEMSGTKNZ_S_MSG_HEADER);
	return slim_true;
}

static void
TInetMsgTokenizer_Tidy(TTokenizer *in_base)
{
	TInetMsgTokenizer *self = (TInetMsgTokenizer *)in_base;
	if(self->fCurrentBoundary){
		TFixedString_Delete(self->fCurrentBoundary);
		self->fCurrentBoundary = slim_nil;
	}
	TInetMsgTknzBStack_Finalize(&self->fBoundaryStack);
}

/** public **/
slim_int
TInetMsgTokenizer_CurrentBoundaryDepth(TInetMsgTokenizer *self)
{
	if(!self->fCurrentBoundary)
		return 0;
	if(TFixedString_EqualFS(self->fCurrentBoundary, TInetMsgTokenizer_NthBoundary(self, 0))){
		return TInetMsgTknzBStack_Depth(&self->fBoundaryStack);
	}
	if(TFixedString_EqualFS(self->fCurrentBoundary, TInetMsgTokenizer_NthBoundary(self, 1))){
		return TInetMsgTknzBStack_Depth(&self->fBoundaryStack) - 1;
	}
	SLIM_ASSERT(slim_false);
	return -1;
}

slim_bool
TInetMsgTokenizer_PushBoundary(TInetMsgTokenizer *self, slim_char *in_s, slim_int in_len)
{
	if(!in_s || in_len <= 0){
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
	if(self->fCurrentBoundary &&
	   !TFixedString_EqualFS(self->fCurrentBoundary, TInetMsgTokenizer_NthBoundary(self, 0))){
		/* another boundary is already pushed */
		return slim_true;
	}
	return TInetMsgTknzBStack_Push(&self->fBoundaryStack, in_s, in_len);
}

void
TInetMsgTokenizer_SetNoMsgHeader(TInetMsgTokenizer *self)
{
	if(TInetMsgTokenizer_State(self) != SLIM_MIMEMSGTKNZ_S_MSG_HEADER)
		return;
	SLIM_ASSERT(self->fCurrentBoundary == slim_nil);
	TInetMsgTokenizer_EndHeader(self);
	/* the first blank line must have been removed */
}

void
InetMsgTokenizer_Initialize(TInetMsgTokenizerClass *in_class)
{
	Tokenizer_Initialize(&in_class->fBase, sizeof(TInetMsgTokenizer),
		TInetMsgTokenizer_CurrentToken, TInetMsgTokenizer_Read, TInetMsgTokenizer_ResetToken,
		TInetMsgTokenizer_Init, TInetMsgTokenizer_Tidy);

	in_class->fDefaultSplitFlag = SLIM_FLAG_NONE;
	in_class->fFindBoundary = slim_nil;
}

void
InetMsgTokenizer_Finalize(TInetMsgTokenizerClass *in_class)
{
}

/*
 * InetMsgFormatter
 */

#define InetMsgFormatter_WriteCRLF(s) ((*(s))[0] = SLIM_C('\r'), (*(s))[1] = SLIM_C('\n'), (*(s)) += 2)
#define InetMsgFormatter_WriteDoubleHyphen(s) ((*(s))[0] = SLIM_C('-'), (*(s))[1] = SLIM_C('-'), (*(s)) += 2)
#define InetMsgFormatter_WriteColon(s) ((*(s))[0] = SLIM_C(':'), (*(s))[1] = SLIM_C(' '), (*(s)) += 2)

static slim_int
InetMsgFormatter_WritableLen(slim_int in_whole_len, slim_int in_writable_len, slim_int in_off, slim_int *out_nextoff)
{
	slim_int remain, cur_off, this_len;

	cur_off = SLIM_MAX(0, in_off);
	remain = in_whole_len - cur_off;
	if(remain <= in_writable_len){
		*out_nextoff = -1;
		this_len = remain;
	}else{
		*out_nextoff = cur_off + in_writable_len;
		this_len = in_writable_len;
	}
	return this_len;
}

static slim_bool
TInetMsgFormatter_ValidateToken(TInetMsgFormatter *self, TInetMsgToken *in_token)
{
	slim_int ctype, err;
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX];

	if(self->fFlag & SLIM_IMTKFMT_NO_VALIDATE){
		return slim_true;
	}

	switch(in_token->fBase.fType){
	case SLIM_MIMEMSGTKN_TYPE_FIELD:
	case SLIM_MIMEMSGTKN_TYPE_LAST_FIELD:
		/* cf. SplitRFCx822Field */
		ss[0] = in_token->u.Field.fName;
		if(!(self->fSplitFlag & SLIM_SPLRFCx822_STRICT_7BIT))
			ctype = SLIM_CLIB_CTYPE_WHITE;
		else
			ctype = SLIM_CLIB_CTYPE_NONGRAPH;
		slim_splbefore_delim_ctype_or_chars(ss, ctype, SLIM_T(":"));
		if(ss[0].len > 0)
			return slim_false;

		ss[0] = in_token->u.Field.fBody;
		err = InetMsgTokenizer_SplitRFCx822Unstructured(ss, slim_true, self->fSplitFlag);
		if(err != SLIM_TKNZ_E_DETERMINED || ss[0].len > 0)
			return slim_false;
		return slim_true;
	case SLIM_MIMEMSGTKN_TYPE_DELIMITER:
	case SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER:
		ss[0] = in_token->u.Boundary;
		slim_splbefore_eol(ss);
		if(ss[0].len > 0)
			return slim_false;
		return slim_true;
	}
	return slim_true;
}

static slim_int
TInetMsgFormatter_Format(TTokenFormatter *base, slim_opaque in_token, TWriterBuffer *in_buf)
{
	TInetMsgToken *token;
	slim_char *s;
	slim_int len, prev_tk, cur_tk, next_off, threshold, this_len;
	TInetMsgFormatter *self = (TInetMsgFormatter *)base;
	slim_int err = SLIM_E_OK;
	slim_split_ss ss;

	SLIM_ASSERT(in_token);

	token = (TInetMsgToken *)in_token;
	cur_tk = token->fBase.fType;
	prev_tk = self->fLastTokenType;
	self->fLastTokenType = cur_tk;

	if(!TInetMsgFormatter_ValidateToken(self, token)){
		return SLIM_E_INVAL;
	}

	threshold = TWriterBuffer_ThresholdToFlush(in_buf);
	next_off = -1;
	len = 0;
	switch(cur_tk){
	case SLIM_MIMEMSGTKN_TYPE_FIELD:
	case SLIM_MIMEMSGTKN_TYPE_LAST_FIELD:
		if(self->fOffset < 0){
			len += token->u.Field.fName.len;
			len += 2; /* :<sp>  */
		}
		this_len = InetMsgFormatter_WritableLen(token->u.Field.fBody.len, threshold, self->fOffset, &next_off);
		len += this_len;
		if(next_off < 0){
			len += 2; /* <cr><lf> */
		}
		if(!TWriterBuffer_Ensure(in_buf, len))
			return SLIM_E_NOMEM;
			
		/* write */
		TWriterBuffer_Lock(in_buf);
		s = TWriterBuffer_Ptr(in_buf);

		if(self->fOffset < 0){
			slim_memcpy(s, token->u.Field.fName.s, token->u.Field.fName.len);
			s += token->u.Field.fName.len;
			
			InetMsgFormatter_WriteColon(&s);
			ss.s = token->u.Field.fBody.s;
		}else{
			ss.s = token->u.Field.fBody.s + self->fOffset;
		}
		ss.len = this_len;

		slim_memcpy(s, ss.s, ss.len);
		s += ss.len;
		
		if(next_off < 0){
			InetMsgFormatter_WriteCRLF(&s);
		}
		SLIM_ASSERT(s - TWriterBuffer_Ptr(in_buf) == len);
		TWriterBuffer_Seek(in_buf, len, SLIM_SEEK_CUR);
		TWriterBuffer_Unlock(in_buf);
		break;
	case SLIM_MIMEMSGTKN_TYPE_PREAMBLE:
	case SLIM_MIMEMSGTKN_TYPE_EPILOGUE:
	case SLIM_MIMEMSGTKN_TYPE_BODY:
		if(self->fOffset < 0){
			if(prev_tk != cur_tk){
				len += 2; /* <cr><lf> */
			}
		}
		this_len = InetMsgFormatter_WritableLen(token->fBase.fWhole.len, threshold, self->fOffset, &next_off);
		len += this_len;

		if(!TWriterBuffer_Ensure(in_buf, len))
			return SLIM_E_NOMEM;

		/* write */
		TWriterBuffer_Lock(in_buf);
		s = TWriterBuffer_Ptr(in_buf);

		if(self->fOffset < 0){
			if(prev_tk != cur_tk){
				InetMsgFormatter_WriteCRLF(&s);
			}
			ss.s = token->fBase.fWhole.s;
		}else{
			ss.s = token->fBase.fWhole.s + self->fOffset;
		}
		ss.len = this_len;

		slim_memcpy(s, ss.s, ss.len);
		s += ss.len;
		SLIM_ASSERT(s - TWriterBuffer_Ptr(in_buf) == len);
		TWriterBuffer_Seek(in_buf, len, SLIM_SEEK_CUR);
		TWriterBuffer_Unlock(in_buf);
		break;
	case SLIM_MIMEMSGTKN_TYPE_DELIMITER:
	case SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER:
		SLIM_ASSERT(self->fOffset < 0);
		len += 2; /* <cr><lf> */
		len += 2; /* -- */
		len += token->u.Boundary.len;
		len += 2; /* -- or <cr><lf> */

		if(!TWriterBuffer_Ensure(in_buf, len))
			return SLIM_E_NOMEM;

		/* write */
		TWriterBuffer_Lock(in_buf);
		s = TWriterBuffer_Ptr(in_buf);

		InetMsgFormatter_WriteCRLF(&s);
		InetMsgFormatter_WriteDoubleHyphen(&s);

		slim_memcpy(s, token->u.Boundary.s, token->u.Boundary.len);
		s += token->u.Boundary.len;

		if(cur_tk == SLIM_MIMEMSGTKN_TYPE_CLOSE_DELIMITER){
			InetMsgFormatter_WriteDoubleHyphen(&s);
		}else{
			InetMsgFormatter_WriteCRLF(&s);
		}
			
		SLIM_ASSERT(s - TWriterBuffer_Ptr(in_buf) == len);
		TWriterBuffer_Seek(in_buf, len, SLIM_SEEK_CUR);
		TWriterBuffer_Unlock(in_buf);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	self->fOffset = next_off;
	if(err == SLIM_E_OK && next_off > 0){
		err = SLIM_E_WOULDBLOCK;
	}
	return err;
}

slim_bool
TInetMsgFormatter_Init(TInetMsgFormatter *self, TInetMsgFormatterClass *in_class)
{
	if(!TTokenFormatter_Init(&self->fBase, &in_class->fBase))
		return slim_false;
	self->fFlag = in_class->fDefaultFlag;
	self->fSplitFlag = in_class->fDefaultSplitFlag;
	self->fOffset = -1;
	self->fLastTokenType = SLIM_XXTOKEN_TYPE_UNKNOWN;
	return slim_true;
}

slim_bool
InetMsgFormatter_Initialize(TInetMsgFormatterClass *in_class)
{
	if(!TokenFormatter_Initialize(&in_class->fBase, TInetMsgFormatter_Format, slim_nil))
		return slim_false;
	in_class->fDefaultFlag = SLIM_FLAG_NONE;
	in_class->fDefaultSplitFlag = SLIM_FLAG_NONE;
	return slim_true;
}

void
InetMsgFormatter_Finalize(TInetMsgFormatterClass *in_class)
{
	TokenFormatter_Finalize(&in_class->fBase);
}
