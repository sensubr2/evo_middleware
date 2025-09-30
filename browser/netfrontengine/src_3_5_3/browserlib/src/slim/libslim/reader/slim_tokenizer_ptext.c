/*
	slim_tokenizer_ptext.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

slim_bool
PTextTokenizer_CTypeIsNonASCIIOrWhite(TI18NChar *in_ch)
{
	if(in_ch->fType != SLIM_I18NCHAR_TYPE_ASCII)
		return slim_true;
	return slim_iswhite(in_ch->fChar[0]);
}

/* URL */

static slim_int
TPTextURLTokenizer_Read(TTokenizer *in_base, TReaderInput *in_input)
{
	TxxToken *token = TTokenizer_CurrentToken(in_base);
	TPTextURLTokenizerClass *myclass = (TPTextURLTokenizerClass *)in_base->fClass;
	slim_split_ss ss[2];
	slim_bool eof;

	token->fWhole.s = TReaderInput_Ptr(in_input);
	token->fWhole.len = 0;

	SLIM_SPLIT_SS_SET(ss[0], TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));
	eof = TReaderInput_HasEOF(in_input);

again:
	if(!slim_i18n_splbefore_ichar(ss, in_input->fEncoding, SLIM_T("h"), 1, SLIM_CHARSET_US_ASCII)){
		goto sweep_out;
	}
	if(ss[0].len < 8){
		if(ss[1].len > 0){
			goto sweep_out;
		}
		if(eof){
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, ss[0].len);
			goto sweep_out;
		}
		return SLIM_TKNZ_E_TOOSHORT;
	}
	if(!slim_ss_iprefix_cs(ss[0].s, ss[0].len, SLIM_T("http://")) &&
	   !slim_ss_iprefix_cs(ss[0].s, ss[0].len, SLIM_T("https://"))){
		SLIM_SS_INC(ss[0].s, ss[0].len);
		goto again;
	}
	
	if(!slim_i18n_splbefore_delim_ctype(ss, in_input->fEncoding, PTextTokenizer_CTypeIsNonASCIIOrWhite)){
		if(!eof)
			return SLIM_TKNZ_E_TOOSHORT;
	}
	token->fWhole = ss[1];
	if(myclass->fMaxLength > 0 && ss[1].len > myclass->fMaxLength)
		goto sweep_out;
	return SLIM_TKNZ_E_DETERMINED;
		
sweep_out:
	token->fWhole.s = TReaderInput_Ptr(in_input);
	token->fWhole.len = ss[0].s - token->fWhole.s;
	if (token->fWhole.len == 0){
		if(!eof)
			return SLIM_TKNZ_E_TOOSHORT;
		token->fWhole.len = TReaderInput_Remain(in_input);
		SLIM_ASSERT(token->fWhole.len > 0);
	}
	return SLIM_TKNZ_E_INVAL;
}

static TxxToken *
TPTextURLTokenizer_CurrentToken(TTokenizer *in_base)
{
	TPTextURLTokenizer *self = (TPTextURLTokenizer *)in_base;
	return &self->fCurrentToken;
}

static void
TPTextURLTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TPTextURLTokenizer *self = (TPTextURLTokenizer *)in_base;
	TxxToken_Tidy(&self->fCurrentToken);
	self->fCurrentToken.fCharSet = in_charset;
}

void
PTextURLTokenizer_Initialize(TPTextURLTokenizerClass *in_class)
{
	Tokenizer_Initialize((TTokenizerClass *)in_class, sizeof(TPTextTokenizer), TPTextURLTokenizer_CurrentToken, TPTextURLTokenizer_Read, TPTextURLTokenizer_ResetToken, slim_nil, slim_nil);
	in_class->fMaxLength = -1;
}

void
PTextURLTokenizer_Finalize(TPTextURLTokenizerClass *in_class)
{
}


/* Tel */

/*
 * TPTextTelTokenizer
 */

slim_int
PTextTelTokenizer_ToASCII(TI18NChar *in_ch)
{
	TI18NChar hankaku_ch;
	slim_int len;
	slim_char buf[SLIM_I18NCHAR_MAXBUFLEN];
	slim_split_ss ss;

	if(in_ch->fType == SLIM_I18NCHAR_TYPE_ASCII){
	        return in_ch->fChar[0];
	}else if(in_ch->fType == SLIM_I18NCHAR_TYPE_CTRL){
		return -1;
	}
	switch(CharSetInfo_IDToInfo(in_ch->fCharSet)->fLangSet) {
	case SLIM_I18N_LANGSET_JAPANESE:
		SLIM_SPLIT_SS_SET(ss, in_ch->fChar, in_ch->fBytes);
		len = CharSet_ConvertJapanese_ZenkakuToHankaku(buf, &ss, in_ch->fCharSet);
		TI18NChar_ReadString(&hankaku_ch, buf, len, in_ch->fCharSet);
		if(hankaku_ch.fType != SLIM_I18NCHAR_TYPE_ASCII)
			return -1;
		return hankaku_ch.fChar[0];
	default:
		return -1;
	}
}

slim_bool
PTextTelTokenizer_CtypeIsTelNum_ASCII(slim_int in_c)
{
	return slim_isdigit(in_c) || in_c == SLIM_C('#') || in_c == SLIM_C('*');
}

slim_bool
PTextTelTokenizer_CtypeIsTelNum_AllowZenkaku(TI18NChar *in_ch)
{
	slim_int ascii = PTextTelTokenizer_ToASCII(in_ch);
	if(ascii < 0)
		return slim_false;
	return PTextTelTokenizer_CtypeIsTelNum_ASCII(ascii);
}

slim_bool
PTextTelTokenizer_CtypeIsTelDelim_ASCII(slim_int in_c)
{
	switch(in_c){
	case SLIM_C('-'):
	case SLIM_C('('):
	case SLIM_C(')'):
	case SLIM_C('.'):
		return slim_true;
	}
	return slim_false;
}

slim_bool
PTextTelTokenizer_CtypeIsTelDelim_AllowZenkaku(TI18NChar *in_ch)
{
	slim_int ascii = PTextTelTokenizer_ToASCII(in_ch);
	if(ascii < 0)
		return slim_false;
	return  PTextTelTokenizer_CtypeIsTelDelim_ASCII(ascii);
}

slim_bool
PTextTelTokenizer_CtypeIsTel1st_ASCII(slim_int in_c)
{
	return in_c == SLIM_C('+') || in_c == SLIM_C('0') || in_c == SLIM_C('#') || in_c == SLIM_C('*');
}

slim_bool
PTextTelTokenizer_CtypeIsTel1st_AllowZenkaku(TI18NChar *in_ch)
{
	slim_int ascii = PTextTelTokenizer_ToASCII(in_ch);
	if(ascii < 0)
		return slim_false;
	return PTextTelTokenizer_CtypeIsTel1st_ASCII(ascii);
}

slim_bool
PTextTelTokenizer_CtypeIsNotTel_ASCII(slim_int in_c)
{
	return !PTextTelTokenizer_CtypeIsTelDelim_ASCII(in_c) && !PTextTelTokenizer_CtypeIsTelNum_ASCII(in_c);
}

slim_bool
PTextTelTokenizer_CtypeIsNotTel_AllowZenkaku(TI18NChar *in_ch)
{
	slim_int ascii = PTextTelTokenizer_ToASCII(in_ch);
	if(ascii < 0)
		return slim_false;
	return PTextTelTokenizer_CtypeIsNotTel_ASCII(ascii);
}

slim_bool
PTextTelTokenizer_CtypeIsColon_AllowZenkaku(TI18NChar *in_ch)
{
	slim_int ascii = PTextTelTokenizer_ToASCII(in_ch);
	return ascii == SLIM_C(':');
}

static TxxToken *
TPTextTelTokenizer_CurrentToken(TTokenizer *in_base)
{
	TPTextTelTokenizer *self = (TPTextTelTokenizer *)in_base;
	return &self->fCurrentToken;
}

#define SLIM_PTEXTTELTKNZ_SCHEME_CONVBUF_LEN (SLIM_PTEXTTELTKNZ_MAX_SCHEME_LEN * 2)

static slim_int
TPTextTelTokenizer_SplitAfterAllowedScheme(TPTextTelTokenizer *self, slim_split_ss *inout_ss, slim_int in_charset, slim_bool in_eof)
{
	slim_int err, i, read_len;
	slim_bool allow_zenkaku, found;
	TPTextTelTokenizerClass *myclass = (TPTextTelTokenizerClass *)self->fBase.fClass;
	slim_split_ss ss[2], ascii_ss;

	if(PTextTelTokenizer_IsZenkakuSchemeAllowed(myclass) &&
	   CharSetInfo_GetLangSet(in_charset) == SLIM_I18N_LANGSET_JAPANESE){
		allow_zenkaku = slim_true;
	}else{
		allow_zenkaku = slim_false;
	}


	ss[0] = inout_ss[0];
	ss[0].len = SLIM_MIN(ss[0].len, SLIM_PTEXTTELTKNZ_MAX_SCHEME_LEN + 1);
	if(allow_zenkaku){
		found = slim_i18n_splboth_delim_ctype(ss, in_charset, PTextTelTokenizer_CtypeIsColon_AllowZenkaku);
	}else{
		found = slim_i18n_splboth_char(ss, in_charset, SLIM_T(":"), 1, SLIM_CHARSET_US_ASCII);
	}
	if(!found){
		if(in_eof)
			err = SLIM_TKNZ_E_INVAL;
		else
			err = SLIM_TKNZ_E_TOOSHORT;
		goto not_found;
	}

	if(!allow_zenkaku){
		ascii_ss = ss[1];
	}else{
		SLIM_ASSERT(self->fSchemeConvBuf != slim_nil);
		if(!self->fSchemeConvBuf){
			err = SLIM_TKNZ_E_INVAL;
			goto not_found;
		}
		ascii_ss.len = CharSet_ConvertJapanese_ZenkakuToHankaku(slim_nil, &ss[1], in_charset);
		if(ascii_ss.len > SLIM_PTEXTTELTKNZ_SCHEME_CONVBUF_LEN){
			err = SLIM_TKNZ_E_INVAL;
			goto not_found;
		}

		/* don't forget to unlocate */
		ascii_ss.s = slim_handle_locate(self->fSchemeConvBuf);
		ascii_ss.len = CharSet_ConvertJapanese_ZenkakuToHankaku(ascii_ss.s, &ss[1], in_charset);
	}

	found = slim_false;
	if(ascii_ss.len <= SLIM_PTEXTTELTKNZ_MAX_SCHEME_LEN){
		slim_split_ss *schemes = PTextTelTokenizer_AllowedSchemes(myclass);
		for(i=0; i < PTextTelTokenizer_NumAllowedSchemes(myclass); i++){
			if(slim_ss_istreq_ss(ascii_ss.s, ascii_ss.len, schemes[i].s, schemes[i].len)){
				found = slim_true;
				break;
			}
		}
	}
	if(allow_zenkaku)
		slim_handle_unlocate(self->fSchemeConvBuf);
	if(found){
		err = SLIM_TKNZ_E_DETERMINED;
	}else{
		err = SLIM_TKNZ_E_INVAL;
		goto not_found;
	}

	inout_ss[1].s = inout_ss[0].s;
	inout_ss[1].len = ss[0].s - inout_ss[0].s;
	SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, inout_ss[1].len);
	return err;

not_found:
	if(allow_zenkaku){
		read_len = slim_i18n_charlen(inout_ss[0].s, inout_ss[0].len, in_charset);
		if(read_len == 0){
			read_len = (in_eof) ? inout_ss[0].len : 0;
		}else{
			read_len = SLIM_ABS(read_len);
		}
		SLIM_SS_FORWARD(inout_ss[0].s, inout_ss[0].len, read_len);
	}else{
		SLIM_SS_INC(inout_ss[0].s, inout_ss[0].len);
	}
	return err;
}

static slim_bool
TPTextTelTokenizer_IsValidTelNumChars(TPTextTelTokenizer *self, slim_int in_telnum_mode, slim_split_ss *in_ss, slim_int in_charset)
{
	slim_int read_len, num_telnums, max_num, min_num;
	TPTextTelTokenizerClass *myclass;
	slim_split_ss ss;
	TI18NChar one_ch;
	myclass = (TPTextTelTokenizerClass *)self->fBase.fClass;
	ss = *in_ss;
	max_num = PTextTelTokenizer_MaxNumChars(myclass, in_telnum_mode);
	min_num = PTextTelTokenizer_MinNumChars(myclass, in_telnum_mode);
	num_telnums = 0;
	while(ss.len > 0){
		CharSet_GetChar(in_charset, ss.s, ss.len, &read_len, &one_ch);
		if(read_len < 1 || one_ch.fBytes < 1)
			return slim_false;
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		if((*myclass->fIsTelNum)(&one_ch))
			num_telnums++;
		if(num_telnums == 0){
			if(SLIM_C('+') == PTextTelTokenizer_ToASCII(&one_ch)){
				num_telnums++;
			}
		}
		if(max_num > 0 && max_num < num_telnums)
			return slim_false;
	}
	if(min_num > 0 && num_telnums < min_num)
		return slim_false;
	return slim_true;
}

static slim_int
TPTextTelTokenizer_Read(TTokenizer *in_base, TReaderInput *in_input)
{
	slim_bool found, has_eof;
	TPTextTelTokenizer *self = (TPTextTelTokenizer *)in_base;
	TPTextTelTokenizerClass *myclass = (TPTextTelTokenizerClass *)in_base->fClass;
	TxxToken *token = TTokenizer_CurrentToken(in_base);
	slim_int read_len, read_len2, ascii, telnum_mode = SLIM_PTEXTTELTKNZ_TELNUMMODE_NORMAL, err;
	slim_split_ss ss[2], preceding;
	TI18NChar one_ch;

	SLIM_SPLIT_SS_SET(ss[0], TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));
	has_eof = TReaderInput_HasEOF(in_input);

	token->fWhole = ss[0];
	found = slim_i18n_splbefore_delim_chars_or_ctype(ss, in_input->fEncoding, myclass->fAllowedScheme1stChars, myclass->f1stCharsLen, SLIM_CHARSET_US_ASCII, myclass->fIsTel1st);
	preceding = ss[1];
	if(!found){
		if(has_eof)
			goto invalid;
		goto too_short;
	}
	token->fWhole = ss[0];

	CharSet_GetChar(in_input->fEncoding, ss[0].s, ss[0].len, &read_len, &one_ch);
	ascii = PTextTelTokenizer_ToASCII(&one_ch);
	if(ascii == SLIM_C('+')){
		telnum_mode = SLIM_PTEXTTELTKNZ_TELNUMMODE_INTERNATIONAL;
		SLIM_SS_FORWARD(ss[0].s, ss[0].len, read_len);
	}else if(ascii == SLIM_C('*') || ascii == SLIM_C('#')){
		telnum_mode = SLIM_PTEXTTELTKNZ_TELNUMMODE_ASTERSHARP;
	}else if((*myclass->fIsNotTel)(&one_ch)){
		err = TPTextTelTokenizer_SplitAfterAllowedScheme(self, ss, in_input->fEncoding, has_eof);
		if(err != SLIM_TKNZ_E_DETERMINED){
			if(err == SLIM_TKNZ_E_TOOSHORT)
				goto too_short;
			goto invalid;
		}
		telnum_mode = SLIM_PTEXTTELTKNZ_TELNUMMODE_SCHEME;

		CharSet_GetChar(in_input->fEncoding, ss[0].s, ss[0].len, &read_len, &one_ch);
		if((*myclass->fIsTel1st)(&one_ch)){
			/* skip */
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, read_len);
		}
	}
	
	while(ss[0].len > 0){
		CharSet_GetChar(in_input->fEncoding, ss[0].s, ss[0].len, &read_len, &one_ch);
		if(read_len < 1)
			break;
		if(one_ch.fBytes < 1)
			goto determined;
		if((*myclass->fIsTelNum)(&one_ch)){
			if(!slim_i18n_splbefore_span_ctype(ss, in_input->fEncoding, myclass->fIsTelNum))
				break;
		}else if((*myclass->fIsTelDelim)(&one_ch)){
			CharSet_GetChar(in_input->fEncoding, ss[0].s + read_len, ss[0].len - read_len, &read_len2, &one_ch);
			if(read_len2 < 1)
				break;
			if(one_ch.fBytes < 1)
				goto determined;
			if(!(*myclass->fIsTelNum)(&one_ch))
				goto determined;
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, read_len);
		}else{
			goto determined;
		}
	}

too_short:
	if(has_eof)
		goto determined;
	if(preceding.len > 0){
		token->fWhole = preceding;
		return SLIM_TKNZ_E_INVAL;
	}
	return SLIM_TKNZ_E_TOOSHORT;

invalid:
	token->fWhole.len = ss[0].s - token->fWhole.s;
	if(token->fWhole.len == 0){
		if(!has_eof)
			return SLIM_TKNZ_E_TOOSHORT;
		token->fWhole.len = TReaderInput_Remain(in_input);
	}
	return SLIM_TKNZ_E_INVAL;

determined:
	token->fWhole.len = ss[0].s - token->fWhole.s;
	SLIM_ASSERT(token->fWhole.len > 0);
	if(!TPTextTelTokenizer_IsValidTelNumChars(self, telnum_mode, &token->fWhole, in_input->fEncoding))
		return SLIM_TKNZ_E_INVAL;
	return SLIM_TKNZ_E_DETERMINED;
}

static void
TPTextTelTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TPTextTelTokenizer *self = (TPTextTelTokenizer *)in_base;
	TxxToken_Tidy(&self->fCurrentToken);
	self->fCurrentToken.fCharSet = in_charset;
}

static slim_bool
TPTextTelTokenizer_Initialize(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	TPTextTelTokenizer *self = (TPTextTelTokenizer *)in_base;
	if(PTextTelTokenizer_IsZenkakuSchemeAllowed((TPTextTelTokenizerClass *)in_base_class)){
		self->fSchemeConvBuf = slim_handle_alloc(SLIM_PTEXTTELTKNZ_SCHEME_CONVBUF_LEN);
		if(!self->fSchemeConvBuf)
			return slim_false;
	}else{
		self->fSchemeConvBuf = slim_nil;
	}
	return slim_true;
}

static void
TPTextTelTokenizer_Tidy(TTokenizer *in_base)
{
	TPTextTelTokenizer *self = (TPTextTelTokenizer *)in_base;
	if(self->fSchemeConvBuf)
		slim_handle_free(self->fSchemeConvBuf);
}

/* class method */

slim_bool
PTextTelTokenizer_AddAllowedScheme(TPTextTelTokenizerClass *in_class, slim_char *in_scheme)
{
	slim_int i;
	slim_split_ss ss[2];

	if(in_class->fNumAllowedSchemes >= SLIM_PTEXTTELTKNZ_MAX_ALLOWEDSCHEMES)
		return slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_scheme, slim_strlen(in_scheme));
	slim_splbefore_char(ss, SLIM_C(':'));
	if(ss[1].len == 0 || ss[1].len > SLIM_PTEXTTELTKNZ_MAX_SCHEME_LEN)
		return slim_false;

	
	for(i = 0; i < in_class->fNumAllowedSchemes; i++){
		if(slim_ss_istreq_ss(ss[1].s, ss[1].len, in_class->fAllowedSchemes[i].s, in_class->fAllowedSchemes[i].len)){
			/* already exists */
			return slim_true;
		}
	}

	in_class->fAllowedSchemes[in_class->fNumAllowedSchemes].s = ss[1].s;
	in_class->fAllowedSchemes[in_class->fNumAllowedSchemes].len = ss[1].len;
	in_class->fNumAllowedSchemes++;

	ss[0].s = in_class->fAllowedScheme1stChars;
	ss[0].len = in_class->f1stCharsLen;
	if(!slim_splbefore_char(ss, in_scheme[0])){
		in_class->fAllowedScheme1stChars[in_class->f1stCharsLen] = (slim_char)slim_tolower(in_scheme[0]);
		in_class->fAllowedScheme1stChars[in_class->f1stCharsLen+1] = (slim_char)slim_toupper(in_scheme[0]);
		in_class->f1stCharsLen += 2;
	}
	return slim_true;
}

void
PTextTelTokenizer_Initialize(TPTextTelTokenizerClass *in_class)
{
	Tokenizer_Initialize(&in_class->fBase, sizeof(TPTextTelTokenizer), TPTextTelTokenizer_CurrentToken, TPTextTelTokenizer_Read, TPTextTelTokenizer_ResetToken, TPTextTelTokenizer_Initialize, TPTextTelTokenizer_Tidy);
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fIsTelNum = PTextTelTokenizer_CtypeIsTelNum_AllowZenkaku;
	in_class->fIsTelDelim = PTextTelTokenizer_CtypeIsTelDelim_AllowZenkaku;
	in_class->fIsTel1st = PTextTelTokenizer_CtypeIsTel1st_AllowZenkaku;
	in_class->fIsNotTel = PTextTelTokenizer_CtypeIsNotTel_AllowZenkaku;

	PTextTelTokenizer_SetMinNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_NORMAL, 10);
	PTextTelTokenizer_SetMinNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_INTERNATIONAL, 10);
	PTextTelTokenizer_SetMinNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_ASTERSHARP, 5);
	PTextTelTokenizer_SetMinNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_SCHEME, 3);

	PTextTelTokenizer_SetMaxNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_NORMAL, 26);
	PTextTelTokenizer_SetMaxNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_INTERNATIONAL, 26);
	PTextTelTokenizer_SetMaxNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_ASTERSHARP, 26);
	PTextTelTokenizer_SetMaxNumChars(in_class, SLIM_PTEXTTELTKNZ_TELNUMMODE_SCHEME, 26);

	in_class->fNumAllowedSchemes = 0;
	in_class->f1stCharsLen = 0;
	PTextTelTokenizer_AddAllowedScheme(in_class, SLIM_T("tel:"));
}

void
PTextTelTokenizer_Finalize(TPTextTelTokenizerClass *in_class)
{
}

/* Mail */
static slim_int
TPTextMailTokenizer_Read(TTokenizer *in_base, TReaderInput *in_input)
{
	TPTextMailTokenizerClass *myclass = (TPTextMailTokenizerClass *)in_base->fClass;
	TxxToken *token = TTokenizer_CurrentToken(in_base);
	slim_char *tail;
	slim_split_ss ss[SLIM_IMTKNZ_SS_ARRAY_MAX];
	slim_bool eof, found;
	slim_int err, flag;
	enum {
		ST_INIT,
		ST_TO,
		ST_HEADER_NAME,
		ST_HEADER_BODY
	} state;

	enum {
		HDR_TO,
		HDR_FROM,
		HDR_CC,
		HDR_BCC,
		HDR_BODY,
		HDR_SUBJECT,
		HDR_UNKNOWN
	} header;

	SLIM_UNINITIALIZE(header = HDR_UNKNOWN);

	token->fWhole.s = TReaderInput_Ptr(in_input);
	token->fWhole.len = 0;

	SLIM_SPLIT_SS_SET(ss[0], TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));
	eof = TReaderInput_HasEOF(in_input);

	slim_i18n_splbefore_span_ctype(ss, in_input->fEncoding, PTextTokenizer_CTypeIsNonASCIIOrWhite);
	if(ss[1].len > 0){
		/* sweep out preceding non-ASCII */
		goto sweep_out;
	}

	found = slim_i18n_splbefore_delim_ctype(ss, in_input->fEncoding, PTextTokenizer_CTypeIsNonASCIIOrWhite);
	if(ss[1].len == 0){
		SLIM_ASSERT(!found);
		/* must be incomplete multibyte character */
		goto sweep_out;
	}

	tail = ss[0].s;
	eof = eof || found;
	ss[0] = ss[1];

	state = ST_INIT;
	flag = SLIM_SPLRFCx822_MBOX_PTEXT|SLIM_SPLRFCx822_MBOX_DOMAIN_REQUIRED;
	err = SLIM_TKNZ_E_TOOSHORT;
	while(ss[0].len > 0){
		switch(state){
		case ST_INIT:
			token->fWhole = ss[0];
			state = ST_TO;
			while(ss[0].len > 0){
				if(!slim_splbefore_delim(ss, SLIM_T(":@")))
					break;
				
				if(ss[0].s[0] == SLIM_C('@')){
					ss[0] = token->fWhole; /* revert to previous position */
					break;
				}else if(ss[1].len >= 6 &&
					 slim_ss_istreq_ss(&ss[1].s[ss[1].len - 6], 6, SLIM_T("mailto"), 6)){
					token->fWhole.s = &ss[1].s[ss[1].len - 6];
					SLIM_SS_INC(ss[0].s, ss[0].len); /* skip ':' */
					if(ss[0].len >= 1  && ss[0].s[0] == SLIM_C('?')){
						state = ST_HEADER_NAME;
						SLIM_SS_INC(ss[0].s, ss[0].len); /* skip '?' */
					}
					break;
				}else{
					SLIM_SS_INC(ss[0].s, ss[0].len); /* skip ':' */
					token->fWhole = ss[0]; /* remember current position */
				}
			}
			token->fWhole.len = 0;
			
			if(ss[0].len == 0){
				if(!eof){
					/* sweep out preceding string */
					ss[0] = token->fWhole;
				}
				goto sweep_out;
			}

			if(myclass->fMaxLength > 0){
				ss[0].len = myclass->fMaxLength - (ss[0].s - token->fWhole.s);
			}
			break;
		case ST_TO:
			err = InetMsgTokenizer_SplitRFCx822MailboxList(ss, eof, flag);
			if(err != SLIM_TKNZ_E_DETERMINED){
				if(err != SLIM_TKNZ_E_INVAL)
					goto exit_loop;
				if(ss[0].len > 0){
					/* to avoid infinite loop */
					SLIM_SS_INC(ss[0].s, ss[0].len);
				}
				ss[1] = token->fWhole;
				ss[1].len = ss[0].s - ss[1].s;
				if(ss[1].len >= 7 &&
				   slim_ss_istreq_ss(&ss[1].s[ss[1].len - 7], 7, SLIM_T("mailto:"), 7)){
					SLIM_SS_FORWARD(ss[0].s, ss[0].len, -7);
				}
				ss[0].len = tail - ss[0].s;
				state = ST_INIT;
				break;
			}
		
			if(ss[0].len == 0 && !eof){
				err = SLIM_TKNZ_E_TOOSHORT;
				goto exit_loop;
			}
			/* update token length */
			token->fWhole.len = ss[0].s - token->fWhole.s;

			if(ss[0].len == 0 || ss[0].s[0] != SLIM_C('?')){
				goto exit_loop;
			}
			state = ST_HEADER_NAME;
			SLIM_SS_INC(ss[0].s, ss[0].len);
			break;
		case ST_HEADER_NAME:
			err = SLIM_TKNZ_E_DETERMINED;
			slim_splbefore_delim_ctype_or_chars(ss, SLIM_CLIB_CTYPE_NONGRAPH, SLIM_T("=&"));
			if(ss[0].len == 0 && !eof){
				err = SLIM_TKNZ_E_TOOSHORT;
				goto exit_loop;
			}
			if(ss[0].len == 0 || ss[0].s[0] != SLIM_C('=')){
				goto exit_loop;
			}
			SLIM_SS_INC(ss[0].s, ss[0].len);
			header = HDR_UNKNOWN;
			if(slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("to"), 2)){
				header = HDR_TO;
			}else if(slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("from"), 4)){
				header = HDR_FROM;
			}else if(slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("cc"), 2)){
				header = HDR_CC;
			}else if(slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("bcc"), 3)){
				header = HDR_BCC;
			}else if(slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("body"), 4)){
				header = HDR_BODY;
			}else if(slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("subject"), 7)){
				header = HDR_SUBJECT;
			}
			state = ST_HEADER_BODY;
			break;
		case ST_HEADER_BODY:
			err = SLIM_TKNZ_E_DETERMINED;
			switch(header){
			case HDR_UNKNOWN:
				if(!(myclass->fFlag & SLIM_PTEXTMAILTKNZ_ALLOW_UNKNOWNHNAME)){
					goto exit_loop;
				}
				/* fall through */
			case HDR_BODY:
			case HDR_SUBJECT:
				slim_splbefore_delim_ctype_or_chars(ss, SLIM_CLIB_CTYPE_NONGRAPH, SLIM_T("&"));
				break;
			default:
				err = InetMsgTokenizer_SplitRFCx822MailboxList(ss, eof, flag);
				if(err != SLIM_TKNZ_E_DETERMINED)
					goto exit_loop;
				break;
			}
			/* update token length */
			token->fWhole.len = ss[0].s - token->fWhole.s;
			if(ss[0].len == 0 && !eof){
				err = SLIM_TKNZ_E_TOOSHORT;
				goto exit_loop;
			}
			if(ss[0].len == 0 || ss[0].s[0] != SLIM_C('&'))
				goto exit_loop;
			SLIM_SS_INC(ss[0].s, ss[0].len);
			state = ST_HEADER_NAME;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_TKNZ_E_DETERMINED;
			goto exit_loop;
		}
	}
	if(!eof)
		err = SLIM_TKNZ_E_TOOSHORT;
	else
		err = SLIM_TKNZ_E_DETERMINED;

exit_loop:
	if(err == SLIM_TKNZ_E_TOOSHORT){
		SLIM_ASSERT(!eof);
		if(!eof)
			return SLIM_TKNZ_E_TOOSHORT;
	}
	if(token->fWhole.len > 0){
		return SLIM_TKNZ_E_DETERMINED;
	}

sweep_out:
	token->fWhole.s = TReaderInput_Ptr(in_input);
	token->fWhole.len = ss[0].s - token->fWhole.s;
	if(token->fWhole.len == 0){
		if(!eof)
			return SLIM_TKNZ_E_TOOSHORT;
		token->fWhole.len = TReaderInput_Remain(in_input);
		SLIM_ASSERT(token->fWhole.len > 0);
	}
	return SLIM_TKNZ_E_INVAL;
}

static slim_bool
TPTextMailTokenizer_Init(TTokenizer *in_base, TTokenizerClass *in_base_class)
{
	return slim_true;
}

static TxxToken *
TPTextMailTokenizer_CurrentToken(TTokenizer *in_base)
{
	TPTextMailTokenizer *self = (TPTextMailTokenizer *)in_base;
	return &self->fCurrentToken;
}

static void
TPTextMailTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TPTextMailTokenizer *self = (TPTextMailTokenizer *)in_base;
	TxxToken_Tidy(&self->fCurrentToken);
	self->fCurrentToken.fCharSet = in_charset;
}


void
PTextMailTokenizer_Initialize(TPTextMailTokenizerClass *in_class)
{
	Tokenizer_Initialize((TTokenizerClass *)in_class, sizeof(TPTextTokenizer), TPTextMailTokenizer_CurrentToken, TPTextMailTokenizer_Read, TPTextMailTokenizer_ResetToken, TPTextMailTokenizer_Init, slim_nil);
	in_class->fMaxLength = -1;
	in_class->fFlag = SLIM_FLAG_NONE;
}

void
PTextMailTokenizer_Finalize(TPTextMailTokenizerClass *in_class)
{
}

#ifdef SLIM_CONFIG_USE_MEDIA_SCHEME
/* Media */

static  slim_bool
PTextTokenizer_CTypeIsNonASCIIOrWhiteOrDQuot(TI18NChar *in_ch)
{
	if(in_ch->fType != SLIM_I18NCHAR_TYPE_ASCII){
		return slim_true;
	}
	if(in_ch->fChar[0] == SLIM_C('"')){
		return slim_true;
	}
	return slim_iswhite(in_ch->fChar[0]);
}

static slim_int
TPTextMediaTokenizer_Read(TTokenizer *in_base, TReaderInput *in_input)
{
	TxxToken *token = TTokenizer_CurrentToken(in_base);
	TPTextMediaTokenizerClass *myclass = (TPTextMediaTokenizerClass *)in_base->fClass;
	slim_split_ss ss[2];
	slim_bool eof;

	token->fWhole.s = TReaderInput_Ptr(in_input);
	token->fWhole.len = 0;

	SLIM_SPLIT_SS_SET(ss[0], TReaderInput_Ptr(in_input), TReaderInput_Remain(in_input));
	eof = TReaderInput_HasEOF(in_input);

again:
	if(!slim_i18n_splbefore_ichar(ss, in_input->fEncoding, SLIM_T("m"), 1, SLIM_CHARSET_US_ASCII)){
		goto sweep_out;
	}
	if(ss[0].len < 6){
		if(ss[1].len > 0){
			goto sweep_out;
		}
		if(eof){
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, ss[0].len);
			goto sweep_out;
		}
		return SLIM_TKNZ_E_TOOSHORT;
	}
	if(!slim_ss_iprefix_cs(ss[0].s, ss[0].len, SLIM_T("media:"))){
		SLIM_SS_INC(ss[0].s, ss[0].len);
		goto again;
	}
	
	if(!slim_i18n_splbefore_delim_ctype(ss, in_input->fEncoding, PTextTokenizer_CTypeIsNonASCIIOrWhiteOrDQuot)){
		if(!eof)
			return SLIM_TKNZ_E_TOOSHORT;
	}
	token->fWhole = ss[1];
	if(myclass->fMaxLength > 0 && ss[1].len > myclass->fMaxLength)
		goto sweep_out;
	return SLIM_TKNZ_E_DETERMINED;

sweep_out:
	token->fWhole.s = TReaderInput_Ptr(in_input);
	token->fWhole.len = ss[0].s - token->fWhole.s;
	if (token->fWhole.len == 0){
		if(!eof)
			return SLIM_TKNZ_E_TOOSHORT;
		token->fWhole.len = TReaderInput_Remain(in_input);
		SLIM_ASSERT(token->fWhole.len > 0);
	}
	return SLIM_TKNZ_E_INVAL;
}

static TxxToken *
TPTextMediaTokenizer_CurrentToken(TTokenizer *in_base)
{
	TPTextMediaTokenizer *self = (TPTextMediaTokenizer *)in_base;
	return &self->fCurrentToken;
}

static void
TPTextMediaTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TPTextMediaTokenizer *self = (TPTextMediaTokenizer *)in_base;
	TxxToken_Tidy(&self->fCurrentToken);
	self->fCurrentToken.fCharSet = in_charset;
}

void
PTextMediaTokenizer_Initialize(TPTextMediaTokenizerClass *in_class)
{
	Tokenizer_Initialize((TTokenizerClass *)in_class, sizeof(TPTextTokenizer), TPTextMediaTokenizer_CurrentToken, TPTextMediaTokenizer_Read, TPTextMediaTokenizer_ResetToken, slim_nil, slim_nil);
	in_class->fMaxLength = -1;
}

void
PTextMediaTokenizer_Finalize(TPTextMediaTokenizerClass *in_class)
{
}

#endif /* SLIM_CONFIG_USE_MEDIA_SCHEME */

/*
 * TPTextTokenizer
 */

static void
TPTextTokenizer_ResetToken(TTokenizer *in_base, slim_int in_charset)
{
	TPTextTokenizer *self = (TPTextTokenizer *)in_base;
	TxxToken_Tidy(&self->fCurrentToken);
	self->fCurrentToken.fCharSet = in_charset;
}

static TxxToken *
TPTextTokenizer_CurrentToken(TTokenizer *in_base)
{
	TPTextTokenizer *self = (TPTextTokenizer *)in_base;
	return &self->fCurrentToken;
}

static slim_bool
TPTextTokenizer_Init(TTokenizer *base, TTokenizerClass *in_class)
{
	TPTextTokenizer *self = (TPTextTokenizer *)base;
	TPTextTokenizerClass *my_class = (TPTextTokenizerClass *)in_class;
	slim_pix cur;
	TTokenizerClassListItem item;

	if(!TParallelTokenizer_Init(base, in_class))
		return slim_false;

	cur = TSpecList_First(&my_class->fTokenizerClassList);
	while(cur){
		TSpecList_GetItem(&my_class->fTokenizerClassList, cur, &item);
		if(!TParallelTokenizer_AddTokenizer(&self->fBase, item.fTokenType, (TTokenizerClass *)item.fTokenizerClass, item.fPriority)){
			TParallelTokenizer_Tidy(base);
			return slim_false;
		}
		cur = TSpecList_Next(&my_class->fTokenizerClassList, cur);
	}
	return slim_true;
}

static void
TPTextTokenizer_Tidy(TTokenizer *base)
{
	TParallelTokenizer_Tidy(base);
}

static slim_pix
PTextTokenizer_FindTokenizerClass(TPTextTokenizerClass *in_class, slim_int in_token_id)
{
	TTokenizerClassListItem item;
	slim_pix pix, next;
	pix = TSpecList_First(&in_class->fTokenizerClassList);
	while(pix){
		next = TSpecList_Next(&in_class->fTokenizerClassList, pix);
		TSpecList_GetItem(&in_class->fTokenizerClassList, pix, &item);
		if(item.fTokenType == in_token_id)
			return pix;
		pix = next;
	}
	return slim_pix_nil;	
}

slim_bool
PTextTokenizer_AddTokenizerClass(TPTextTokenizerClass *in_class, slim_int in_token_type, TTokenizerClass *in_tknz_class, slim_int in_priority)
{
	slim_pix pix;
	TTokenizerClassListItem newitem, *item;
	
	pix = PTextTokenizer_FindTokenizerClass(in_class, in_token_type);
	if(!pix){
		newitem.fTokenType = in_token_type;
		newitem.fPriority = in_priority;
		newitem.fIsMonoLex = slim_false;
		newitem.fTokenizerClass = in_tknz_class;
		return (slim_pix_nil != TSpecList_Append(&in_class->fTokenizerClassList, &newitem));
	}

	item = TSpecList_LockItem(&in_class->fTokenizerClassList, pix);
	if(item->fIsMonoLex)
		slim_memory_free(item->fTokenizerClass);
	item->fTokenType = in_token_type;
	item->fPriority = in_priority;
	item->fIsMonoLex = slim_false;
	item->fTokenizerClass = in_tknz_class;
	TSpecList_UnlockItem(&in_class->fTokenizerClassList, pix);
	return slim_true;
}

slim_bool
PTextTokenizer_Initialize(TPTextTokenizerClass *in_class)
{
	TTokenizerClass *base_class = (TTokenizerClass *)in_class;
	ParallelTokenizer_Initialize(&in_class->fBase, SLIM_PTEXT_TKID_TEXT);
	base_class->fInit = TPTextTokenizer_Init;
	base_class->fTidy = TPTextTokenizer_Tidy;
	base_class->fResetToken = TPTextTokenizer_ResetToken;
	base_class->fCurrentToken = TPTextTokenizer_CurrentToken;	
	return TSpecList_Initialize(&in_class->fTokenizerClassList, sizeof(TTokenizerClassListItem) );
}


void
PTextTokenizer_Finalize(TPTextTokenizerClass *in_class)
{
	slim_pix pix;
	TTokenizerClassListItem *item;
	pix = TSpecList_First(&in_class->fTokenizerClassList);
	while(pix){
		item = TSpecList_LockItem(&in_class->fTokenizerClassList, pix);
		if(item->fIsMonoLex)
			slim_memory_free(item->fTokenizerClass);
		TSpecList_UnlockItem(&in_class->fTokenizerClassList, pix);
		pix = TSpecList_Next(&in_class->fTokenizerClassList, pix);
	}
	TSpecList_Finalize(&in_class->fTokenizerClassList);
	ParallelTokenizer_Finalize(&in_class->fBase);
}

