/*
	slim_content_determiner.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libinet.h>

static void
ContentDeterminer_SetDefaultMaxGuessLen(slim_int *in_guess_len_ptr)
{
	in_guess_len_ptr[0] = SLIM_CONTDTMN_MIME_MAXGUESSLENGTH;
	in_guess_len_ptr[1] = SLIM_CONTDTMN_MIME_MAXGUESSLENGTH;
	in_guess_len_ptr[2] = SLIM_CONTDTMN_MIME_MAXGUESSLENGTH;
	in_guess_len_ptr[3] = SLIM_CONTDTMN_CHSET_MAXGUESSLENGTH;
	in_guess_len_ptr[4] = SLIM_CONTDTMN_CHSET_MAXGUESSLENGTH;
	in_guess_len_ptr[5] = SLIM_CONTDTMN_CHSET_MAXGUESSLENGTH;
	in_guess_len_ptr[6] = SLIM_CONTDTMN_CHSET_MAXGUESSLENGTH;
}

static slim_int *
ContentDeterminer_GetMaxGuessLenPtrX(slim_int *in_guess_len_ptr, slim_int in_state)
{
	switch(in_state){
	case SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_BINARY:
		return &in_guess_len_ptr[0];
	case SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_TEXT:
		return &in_guess_len_ptr[1];
	case SLIM_CONTDTMN_STATE_MIME_SURMISE_BINARY:
		return &in_guess_len_ptr[2];
	case SLIM_CONTDTMN_STATE_CHSET_CHECK_UCS:
		return &in_guess_len_ptr[3];
	case SLIM_CONTDTMN_STATE_CHSET_DETECTING:
		return &in_guess_len_ptr[4];
	case SLIM_CONTDTMN_STATE_CHSET_GUESSING:
		return &in_guess_len_ptr[5];
	case SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS:
		return &in_guess_len_ptr[6];
	default:
		return slim_nil;
	}
}

#define TContentDeterminer_GetMaxGuessLenPtr(self, in_state) ContentDeterminer_GetMaxGuessLenPtrX((self)->fMaxGuessLen, (in_state))
#define ContentDeterminer_GetMaxGuessLenPtr(in_class, in_state) ContentDeterminer_GetMaxGuessLenPtrX((in_class)->fMaxGuessLen, (in_state))

void
TContentDeterminer_SkipMIMETypeProcess(TContentDeterminer *self)
{
	self->fAdoptedMIMEType = TContent_ContentType(self->fContent);
	self->fState = SLIM_CONTDTMN_STATE_CHSET_1ST_ADOPT;
	if(self->fAdoptedMIMEType == SLIM_MIME_UNKNOWN ||
	   !MIMEInfo_IDIsText(self->fClass->fMIMEInfoClass, self->fAdoptedMIMEType)){
		TContentDeterminer_OmitCharSetProcess(self);
	}
	if(MIMEInfo_IDIsXML(TContent_MIMEInfoClass(self->fContent), self->fAdoptedMIMEType)){
		self->fFlag |= SLIM_CONTDTMN_FLAG_CHARSET_SKIP_GUESS;
		self->fFlag |= SLIM_CONTDTMN_FLAG_CHARSET_DEFAULT_UTF8;
	}

}

void
TContentDeterminer_OmitCharSetProcess(TContentDeterminer *self)
{
	self->fFlag |= SLIM_CONTDTMN_FLAG_OMIT_CHARSET;
	if(self->fState >= SLIM_CONTDTMN_STATE_CHSET_1ST_ADOPT){
		self->fFlag |= SLIM_CONTDTMN_FLAG_DONE;
		self->fState = SLIM_CONTDTMN_STATE_DONE;
	}
}

static slim_int
TContentDeterminer_EnsureContentAvail(TContentDeterminer *self)
{
	if(TContent_CheckDone(self->fContent) || TContent_IsContentAvail(self->fContent)){
		return SLIM_E_OK;
	}
	return SLIM_E_WOULDBLOCK;
}

static slim_int
TContentDeterminer_PrepareGuessMIMEType(TContentDeterminer *self)
{
	slim_int flag;
	slim_bool as_text;
	slim_int mimetype, charset;

	self->fDetectedMIMEType = TContent_SuffixMIMEType(self->fContent);
	mimetype = TContent_HeaderMIMEType(self->fContent);
	charset = TContent_HeaderCharSet(self->fContent);
	if (mimetype == SLIM_MIME_UNKNOWN ||
		(mimetype == SLIM_MIME_TEXT_PLAIN &&
		 (charset == SLIM_CHARSET_ISO_8859_1 ||
		  charset == SLIM_CHARSET_UNKNOWN))) {
		/* We sniff the content as this is probably because the Apache
		   server is not configured for the extension. */
		self->fFlag |= SLIM_CONTDTMN_FLAG_MIME_SURMISE_BINARY;
	}
	if (mimetype == SLIM_MIME_UNKNOWN) {
		self->fExpectedMIMEType = self->fDetectedMIMEType;
	} else {
		self->fExpectedMIMEType = mimetype;
	}

	as_text = slim_false;
	if(self->fExpectedMIMEType == SLIM_MIME_UNKNOWN){
		flag = TContent_RequestFlag(self->fContent);
		switch(flag & SLIM_CONTENT_BYMASK){
		case SLIM_CONTENT_BY_INCLUSION:
			if((flag & SLIM_CONTENT_ASMASK) == SLIM_CONTENT_ASTEXT)
				as_text = slim_true;
			break;
		case SLIM_CONTENT_BY_EMBED:
			break;
		default:
			as_text = slim_true;
			break;
		}
	}else if(MIMEInfo_IDIsText(self->fClass->fMIMEInfoClass, self->fExpectedMIMEType))
		as_text = slim_true;

	if(as_text)
		self->fState = SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_TEXT;
	else
		self->fState = SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_BINARY;
	return SLIM_E_OK;
}

static slim_int
TContentDeterminer_PrepareGuessCharSet(TContentDeterminer *self)
{
	slim_int header_charset;

	/* strongest */
	if(self->fCharSetGuessParam.fAutoDetectLangSet != SLIM_I18N_LANGSET_ANON){
		self->fState = SLIM_CONTDTMN_STATE_CHSET_GUESSING;
		self->fExpectedLangSet = self->fCharSetGuessParam.fAutoDetectLangSet;
		return SLIM_E_OK;
	}

	/* strong */
	if(self->fDetectedCharSet != SLIM_CHARSET_UNKNOWN
	   && ( CharSetInfo_GetLangSet(self->fDetectedCharSet) != SLIM_I18N_LANGSET_UNIVERSAL
	       || (self->fDetectedCharSet == self->fGuessedUniversal && self->fGuessedUniversalScore > 90) )
		){
		self->fExpectedLangSet = TCharSetInfo_LangSet(CharSetInfo_IDToInfo(self->fDetectedCharSet));
	}else{
		/* weak */
		header_charset = TContent_HeaderCharSet(self->fContent);
		if(header_charset != SLIM_CHARSET_UNKNOWN){
			self->fExpectedLangSet = TCharSetInfo_LangSet(CharSetInfo_IDToInfo(header_charset));
		}else if(self->fClass->fDefaultGuessParam.fAutoDetectLangSet != SLIM_I18N_LANGSET_ANON){
			self->fExpectedLangSet = self->fClass->fDefaultGuessParam.fAutoDetectLangSet;
		}else if(self->fClass->fI18NConverterClass->fArchLangSet != SLIM_I18N_LANGSET_ANON){
			self->fExpectedLangSet = self->fClass->fI18NConverterClass->fArchLangSet;
		}else{
			self->fExpectedLangSet = SLIM_I18N_LANGSET_WESTERN;
		}
	}

	self->fState = SLIM_CONTDTMN_STATE_CHSET_GUESSING;
	return SLIM_E_OK;
}

/*
 * MIMEType API
 */


slim_int
TContentDeterminer_Default_GuessText(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	return MIMEInfo_GuessText(in_data, in_len);
}

slim_int
TContentDeterminer_Default_GuessBinary(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	return MIMEInfo_GuessBinary(in_data, in_len);
}

static slim_bool
TContentDeterminer_CheckUTF16(TContentDeterminer *self, slim_split_ss *inout_ss)
{
	slim_int charset, ucs2;
	TI18NChar one_char;

	for(charset = SLIM_CHARSET_UTF_16BE;;charset = SLIM_CHARSET_UTF_16LE){
		TI18NChar_ReadString(&one_char, inout_ss->s, inout_ss->len, charset);
		if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM){
			self->fGuessedUniversal = charset;
			self->fGuessedUniversalScore = 100;
			SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, 2); /* skip BOM */
			return slim_true;
		}
		if(charset == SLIM_CHARSET_UTF_16LE){
			break;
		}
	}
	for(charset = SLIM_CHARSET_UCS_2BE;;charset = SLIM_CHARSET_UCS_2LE){
		TI18NChar_ReadString(&one_char, inout_ss->s, inout_ss->len, charset);
		ucs2 = slim_i18n_ucs_ucs2_to_int(&one_char);
		if(ucs2 <= 0x7E && (0x20 <= ucs2 || slim_isspace(ucs2))){
			self->fGuessedUniversal = (charset == SLIM_CHARSET_UCS_2BE) ? SLIM_CHARSET_UTF_16BE : SLIM_CHARSET_UTF_16LE;
			self->fGuessedUniversalScore = 100;
			return slim_true;
		}
		if(charset == SLIM_CHARSET_UCS_2LE){
			break;
		}
	}
	return slim_false;
}

static slim_int
TContentDeterminer_GuessMIME_AsText(TContentDeterminer *self, slim_byte *in_data, slim_int in_len, slim_bool in_eod)
{
	slim_int converted_len, result;
	slim_split_ss ss;
	slim_byte *buf = slim_nil;
	
	if(in_len < 2)
		return SLIM_MIME_UNCERTAIN;

	SLIM_SPLIT_SS_SET(ss, in_data, in_len);
	if(TContentDeterminer_CheckUTF16(self, &ss)){
		converted_len = CharSet_Convert(slim_nil, &ss, SLIM_CHARSET_UTF_8, self->fGuessedUniversal);
		buf = slim_memory_alloc(converted_len);
		if(!buf)
			return SLIM_MIME_UNCERTAIN;
		converted_len = CharSet_Convert(buf, &ss, SLIM_CHARSET_UTF_8, self->fGuessedUniversal);
		SLIM_SPLIT_SS_SET(ss, buf, converted_len);
	}
	result = SLIM_MIME_UNCERTAIN;
	if(self->fClass->fGuessText)
		result = self->fClass->fGuessText(self, ss.s, ss.len, in_eod);
	else
		result = TContentDeterminer_Default_GuessText(self, ss.s, ss.len, in_eod);

	if(buf){
		slim_memory_free(buf);
	}
	return result;
}

static slim_bool
TContentDeterminer_CheckEOD(TContentDeterminer *self, slim_int *out_length)
{
	slim_int max_len, cur_len, length;
	slim_bool done;

	max_len = TContentDeterminer_MaxGuessLen(self);
	cur_len = TContent_CurrentLength(self->fContent);
	done = TContent_CheckDone(self->fContent);
	if(max_len < 0) {
		/* means wait for completion of reading */
		if(out_length) *out_length = cur_len;
		return done;
	}

	length = SLIM_MIN(cur_len, max_len);
	if(out_length) *out_length = length;

	return (done || length == max_len);
}

slim_int
TContentDeterminer_GuessMIMEType(TContentDeterminer *self)
{
	slim_int result, length;
	slim_vhandle cont_data;
	slim_bool eod;
	void *data;

	eod = TContentDeterminer_CheckEOD(self, &length);
	cont_data = TContent_Content(self->fContent);
	if(!cont_data){
		if(eod){
			self->fState = SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT;
			return SLIM_E_OK;
		}
		return SLIM_E_WOULDBLOCK;
	}

	data = slim_vhandle_lock(cont_data);
	if(self->fState == SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_TEXT){
		result = TContentDeterminer_GuessMIME_AsText(self, data, length, eod);
	}else{
		if(self->fClass->fGuessBinary)
			result = self->fClass->fGuessBinary(self, data, length, eod);
		else
			result = TContentDeterminer_Default_GuessBinary(self, data, length, eod);
	}
	slim_vhandle_unlock(cont_data);

	if(result == SLIM_MIME_UNCERTAIN){
		if(!eod)
			return SLIM_E_WOULDBLOCK;
		result = SLIM_MIME_UNKNOWN;
	}
	if(result == SLIM_MIME_UNKNOWN){
		if(self->fState == SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_TEXT){
			self->fFlag |= SLIM_CONTDTMN_FLAG_MIME_DONE_AS_TEXT;
			self->fState = SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_BINARY;
		}else{
			self->fFlag |= SLIM_CONTDTMN_FLAG_MIME_DONE_AS_BINARY;
			self->fState = SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_TEXT;
		}
		if((self->fFlag & SLIM_CONTDTMN_MASK_MIME_DONE_GUESS) == SLIM_CONTDTMN_MASK_MIME_DONE_GUESS){
			self->fState = SLIM_CONTDTMN_STATE_MIME_2ND_ADOPT;
		}
	}else{
		self->fGuessedMIMEType = result;
		self->fState = SLIM_CONTDTMN_STATE_MIME_2ND_ADOPT;
	}
	return SLIM_E_OK;
}

static slim_int
TContentDeterminer_SurmiseBinary(TContentDeterminer *self)
{
	slim_int result, length;
	slim_vhandle cont_data;
	slim_bool eod;
	slim_byte b, *p;

	if (self->fGuessedMIMEType != SLIM_MIME_UNKNOWN ||
		!(self->fFlag & SLIM_CONTDTMN_FLAG_MIME_SURMISE_BINARY)) {
		self->fState = SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT;
		return SLIM_E_OK;
	}

	/* We don't sniff the content if the content is guessed as UTF-16
	   text. We assume that TContentDeterminer_CheckUTF16 is called
	   before. */
	if (self->fGuessedUniversal != SLIM_CHARSET_UNKNOWN) {
		self->fState = SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT;
		return SLIM_E_OK;
	}
	
	eod = TContentDeterminer_CheckEOD(self, &length);
	cont_data = TContent_Content(self->fContent);
	if(!cont_data){
		if(eod){
			self->fState = SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT;
			return SLIM_E_OK;
		}
		return SLIM_E_WOULDBLOCK;
	}

	p = slim_vhandle_locate(cont_data);
	/* Search for non-ASCII character */
	result = SLIM_MIME_UNCERTAIN;
	while (length-- > 0) {
		b = *p++;
		if (b < 31 && b != 27 && !(b >= 9 && b <= 13)) {
			result = SLIM_MIME_APPLICATION_OCTET_STREAM;
			break;
		}
	}
	slim_vhandle_unlocate(cont_data);

	if(result == SLIM_MIME_UNCERTAIN){
		if(!eod)
			return SLIM_E_WOULDBLOCK;
		result = SLIM_MIME_UNKNOWN;
	}
	self->fSurmisedMIMEType = result;
	self->fState = SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT;
	return SLIM_E_OK;
}

static slim_bool
ContentDeterminer_IsASF(slim_int in_mimetype)
{
	return in_mimetype == SLIM_MIME_VIDEO_X_MS_WMV ||
		in_mimetype == SLIM_MIME_VIDEO_X_MS_WM ||
		in_mimetype == SLIM_MIME_AUDIO_X_MS_WMA ||
		in_mimetype == SLIM_MIME_VIDEO_X_MS_ASF;
}

slim_int
TContentDeterminer_Default_AdoptMIMEType(TContentDeterminer *self, slim_bool in_first_time, slim_bool in_final_answer)
{
	TMIMEInfoClass *mimeclass;
	slim_int guessed_mimetype, candidate_mimetype;

	if(!in_final_answer)
		return SLIM_MIME_UNCERTAIN;

	if (self->fSurmisedMIMEType == SLIM_MIME_APPLICATION_OCTET_STREAM) {
		if (self->fDetectedMIMEType != SLIM_MIME_UNKNOWN)
			return self->fDetectedMIMEType;
		else
			return SLIM_MIME_APPLICATION_OCTET_STREAM;
	}

	/* user defined mime types are prefered */
	if(self->fExpectedMIMEType >= SLIM_MIMES)
		return self->fExpectedMIMEType;
	if(self->fGuessedMIMEType >= SLIM_MIMES)
		return self->fGuessedMIMEType;

	mimeclass = TContent_MIMEInfoClass(self->fContent);

	guessed_mimetype = self->fGuessedMIMEType;

	/* Tweaks for guessed MIME type */

	/* multipart contents should not be guessed */
	if(MIMEInfo_IDIsMultipart(mimeclass, self->fExpectedMIMEType))
		guessed_mimetype = SLIM_MIME_UNKNOWN;
	else if(self->fExpectedMIMEType == SLIM_MIME_MESSAGE_RFC822)
		guessed_mimetype = SLIM_MIME_UNKNOWN;

	/* pdf or wmlc should not be guessed */
	else if ((self->fExpectedMIMEType == SLIM_MIME_APPLICATION_PDF) || 
		(self->fExpectedMIMEType == SLIM_MIME_APPLICATION_WMLC))
		guessed_mimetype = SLIM_MIME_UNKNOWN;

	/* svgz should not be guessed as text */
	else if (self->fExpectedMIMEType == SLIM_MIME_IMAGE_SVG ||
		self->fDetectedMIMEType == SLIM_MIME_IMAGE_SVG) {
		if (self->fGuessedMIMEType == SLIM_MIME_APPLICATION_X_GZIP)
			guessed_mimetype = SLIM_MIME_UNKNOWN;
	}

	/* XHTML mobile profile should not be guessed */
	else if (self->fExpectedMIMEType == SLIM_MIME_APPLICATION_VND_WAP_XHTML_XML)
		guessed_mimetype = SLIM_MIME_UNKNOWN;

	/* WBMP is guessed from file extension, if IIS doesn't
	   know about WBMP. */
	else if (self->fExpectedMIMEType == SLIM_MIME_APPLICATION_OCTET_STREAM) {
		if (self->fDetectedMIMEType == SLIM_MIME_IMAGE_WBMP)
			guessed_mimetype = self->fDetectedMIMEType;
	}

	/* As we cannot guess what's inside ASF format, we
	   use HTTP header or the file extension. */
	if (guessed_mimetype == SLIM_MIME_VIDEO_X_MS_ASF) {
		if (ContentDeterminer_IsASF(self->fExpectedMIMEType))
			guessed_mimetype = self->fExpectedMIMEType;
		else if (ContentDeterminer_IsASF(self->fDetectedMIMEType))
			guessed_mimetype = self->fDetectedMIMEType;
		else
			guessed_mimetype = SLIM_MIME_VIDEO_X_MS_ASF;
	}

	/* Tweaked guessed MIME type is ready */

	/* ugh!: Only if requested as inclusion, should use result of guess.
	   However we cannot tell if the request is from inclusion. */
	if (guessed_mimetype != SLIM_MIME_UNKNOWN &&
		!MIMEInfo_IDIsText(mimeclass, guessed_mimetype)) {
		candidate_mimetype = guessed_mimetype;
	}

	else if (TContent_HeaderMIMEType(self->fContent) != SLIM_MIME_UNKNOWN) {
		candidate_mimetype = TContent_HeaderMIMEType(self->fContent);
	}

	else if (guessed_mimetype != SLIM_MIME_UNKNOWN &&
			 !(MIMEInfo_IDIsText(mimeclass, guessed_mimetype) &&
			   MIMEInfo_IDIsXML(mimeclass, guessed_mimetype))) {
		candidate_mimetype = guessed_mimetype;
	}

	else if (self->fDetectedMIMEType != SLIM_MIME_UNKNOWN) {
		candidate_mimetype = self->fDetectedMIMEType;
	}

	else
		candidate_mimetype = guessed_mimetype;

	/* When the candidate MIME type is XML, we use guessed MIME type */
	if (MIMEInfo_IDIsText(mimeclass, candidate_mimetype)) {
		if (MIMEInfo_IDIsXML(mimeclass, candidate_mimetype)) {
			if (MIMEInfo_IDIsText(mimeclass, guessed_mimetype)) {
				if (MIMEInfo_IDIsXML(mimeclass, guessed_mimetype))
					candidate_mimetype = guessed_mimetype;
				else if (MIMEInfo_IDIsHTML(mimeclass, guessed_mimetype))
					candidate_mimetype = SLIM_MIME_APPLICATION_XHTML;
			}
		}
	} else {
		if (guessed_mimetype != SLIM_MIME_UNKNOWN &&
			!MIMEInfo_IDIsText(mimeclass, guessed_mimetype))
			candidate_mimetype = guessed_mimetype;
	}

	return candidate_mimetype;
}


slim_int
TContentDeterminer_AdoptMIMEType(TContentDeterminer *self)
{
	slim_int mime;
	slim_bool first, final;

	first = (self->fState == SLIM_CONTDTMN_STATE_MIME_1ST_ADOPT);
	final = (self->fState == SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT);

	if(self->fClass->fAdoptMIMEType)
		mime = self->fClass->fAdoptMIMEType(self, first, final);
	else
		mime = TContentDeterminer_Default_AdoptMIMEType(self, first, final);

	if(mime == SLIM_MIME_UNCERTAIN){
		if (!final) {
			switch (self->fState) {
			case SLIM_CONTDTMN_STATE_MIME_1ST_ADOPT:
				self->fState = SLIM_CONTDTMN_STATE_MIME_PREPARE_GUESS;
				break;
			case SLIM_CONTDTMN_STATE_MIME_2ND_ADOPT:
				self->fState = SLIM_CONTDTMN_STATE_MIME_SURMISE_BINARY;
				break;
			}
			return SLIM_E_OK;
		}
		mime = SLIM_MIME_UNKNOWN;
	}
	self->fAdoptedMIMEType = mime;
	TContent_SetContentType(self->fContent, mime);
	TContentDeterminer_SkipMIMETypeProcess(self);
	return SLIM_E_OK;
}


/*
 * CharSet API
 */

slim_int
TContentDeterminer_GuessCharSet(TContentDeterminer *self)
{
	slim_int chset, length;
	slim_vhandle cont_data;
	slim_bool eod, as_universal;
	slim_byte *data;
	slim_int score = 0;

	if (self->fFlag & SLIM_CONTDTMN_FLAG_CHARSET_SKIP_GUESS){ 
		self->fState = (self->fState == SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS) ? SLIM_CONTDTMN_STATE_CHSET_4TH_ADOPT : SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT;
		return SLIM_E_OK;
	}

	as_universal = (self->fState == SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS);

	eod = TContentDeterminer_CheckEOD(self, &length);
	cont_data = TContent_Content(self->fContent);
	if(!cont_data){
		if(eod){
			self->fState = SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT;
			return SLIM_E_OK;
		}
		return SLIM_E_WOULDBLOCK;
	}

	data = slim_vhandle_lock(cont_data);

	if(as_universal){
		chset = CharSet_Guess(SLIM_I18N_LANGSET_UNIVERSAL, data, length, eod, &score);
	}else{
		if(self->fClass->fGuessCharSet)
			chset = self->fClass->fGuessCharSet(self, data, length, eod, &score);
		else
			chset = CharSet_Guess(self->fExpectedLangSet, data, length, eod, &score);
	}

	slim_vhandle_unlock(cont_data);

	if(chset == SLIM_CHARSET_UNCERTAIN){
		if(!eod)
			return SLIM_E_WOULDBLOCK;
		chset = SLIM_CHARSET_UNKNOWN;
	}
	if(as_universal){
		self->fGuessedUniversal = chset;
		self->fGuessedUniversalScore = score;
		self->fState = SLIM_CONTDTMN_STATE_CHSET_4TH_ADOPT;
	}else{
		self->fGuessedCharSet = chset;
		self->fGuessedCharSetScore = score;
		self->fState = SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT;
	}
	return SLIM_E_OK;
}

slim_int
TContentDeterminer_DetectCharSet(TContentDeterminer *self)
{
	slim_int chset, length;
	slim_vhandle cont_data;
	slim_bool eod;
	void *data;

	if (self->fFlag & SLIM_CONTDTMN_FLAG_CHARSET_SKIP_DETECT) {
		self->fState = SLIM_CONTDTMN_STATE_CHSET_3RD_ADOPT;
		return SLIM_E_OK;
	}

	eod = TContentDeterminer_CheckEOD(self, &length);

	cont_data = TContent_Content(self->fContent);
	if(!cont_data){
		if(eod){
			self->fState = SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT;
			return SLIM_E_OK;
		}
		return SLIM_E_WOULDBLOCK;
	}
	data = slim_vhandle_lock(cont_data);

	if(self->fClass->fDetectCharSet)
		chset = self->fClass->fDetectCharSet(self, data, length, eod);
	else
		chset = SLIM_CHARSET_UNKNOWN;

	slim_vhandle_unlock(cont_data);

	if(chset == SLIM_CHARSET_UNCERTAIN){
		if(!eod)
			return SLIM_E_WOULDBLOCK;
		chset = SLIM_CHARSET_UNKNOWN;
	}
	self->fDetectedCharSet = chset;
	self->fState = SLIM_CONTDTMN_STATE_CHSET_3RD_ADOPT;
	
	return SLIM_E_OK;
}

slim_int
TContentDeterminer_Default_AdoptCharSet(TContentDeterminer *self, slim_bool in_first_time, slim_bool in_final_answer)
{
	slim_int header_charset;

	if(in_first_time){
		if (!(self->fFlag & SLIM_CONTDTMN_FLAG_CHARSET_SKIP_HEADER)) {
			/* http header has charset info */
			header_charset = TContent_HeaderCharSet(self->fContent);
			if (header_charset != SLIM_CHARSET_UNKNOWN)
				return header_charset;
		}
		/* element has charset attrib */
		if(self->fElementCharSet != SLIM_CHARSET_UNKNOWN){
			return self->fElementCharSet;
		}
	}
	
	/* content has BOM */
	if (self->fUCSCharSet != SLIM_CHARSET_UNKNOWN){
		return self->fUCSCharSet;
	}
	
	/* containing html charset (ensure that BOM has already been checked )*/
	if(self->fOriginalCharSet != SLIM_CHARSET_UNKNOWN && self->fState > SLIM_CONTDTMN_STATE_CHSET_CHECK_UCS){
		return self->fOriginalCharSet; 
	}

	if(!in_final_answer)
		return SLIM_CHARSET_UNCERTAIN;

	/* We don't belive non-ASCII-based charset written on META or XML
	   declaration in an ASCII-based content. */
	if(self->fDetectedCharSet != SLIM_CHARSET_UNKNOWN
	   && (self->fDetectedCharSet == SLIM_CHARSET_UTF_8
		   || CharSetInfo_IDToInfo(self->fDetectedCharSet)->fLangSet != SLIM_I18N_LANGSET_UNIVERSAL)
	){
		if(self->fGuessedCharSet == SLIM_CHARSET_UNKNOWN
		   || CharSetInfo_IDToInfo(self->fDetectedCharSet)->fLangSet != CharSetInfo_IDToInfo(self->fGuessedCharSet)->fLangSet
		   || self->fGuessedCharSet == self->fDetectedCharSet
		   || self->fGuessedCharSetScore < 97)
			return self->fDetectedCharSet;
	}
	if (self->fGuessedUniversal != SLIM_CHARSET_UNKNOWN && self->fGuessedUniversalScore == 100) {
		if (self->fGuessedCharSet == SLIM_CHARSET_UNKNOWN || self->fGuessedCharSetScore < 97) {
			return self->fGuessedUniversal;
		}
	}
	if(self->fGuessedCharSet != SLIM_CHARSET_UNKNOWN){
		return self->fGuessedCharSet;
	}
	if (self->fFlag & SLIM_CONTDTMN_FLAG_CHARSET_DEFAULT_UTF8) {
		return SLIM_CHARSET_UTF_8;
	}
	if(self->fExpectedLangSet != SLIM_I18N_LANGSET_ANON)
		return LangSetInfo_GetDefaultCharSet(self->fExpectedLangSet);


	return SLIM_CHARSET_UNKNOWN;
}

slim_int
TContentDeterminer_AdoptCharSet(TContentDeterminer *self)
{
	slim_int charset;
	slim_bool final;
	slim_bool first;

	first = (self->fState == SLIM_CONTDTMN_STATE_CHSET_1ST_ADOPT);
	final = (self->fState == SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT);

	if(self->fCharSetGuessParam.fRequestedCharSet != SLIM_CHARSET_UNKNOWN){
		/* strongest facter */
		charset = self->fCharSetGuessParam.fRequestedCharSet;
	}else if(self->fClass->fDefaultGuessParam.fRequestedCharSet != SLIM_CHARSET_UNKNOWN){
		/* stronger facter */
		charset = self->fClass->fDefaultGuessParam.fRequestedCharSet;
	}else if(self->fCharSetGuessParam.fAutoDetectLangSet != SLIM_I18N_LANGSET_ANON){
		/* strong facter */
		charset = self->fGuessedCharSet;
		if(charset < 0 && final)
			charset = LangSetInfo_GetDefaultCharSet(self->fCharSetGuessParam.fAutoDetectLangSet);
	}else{
		if(self->fClass->fAdoptCharSet)
			charset = self->fClass->fAdoptCharSet(self, first, final);
		else
			charset = TContentDeterminer_Default_AdoptCharSet(self, first, final);
	}

	if(charset < 0){
		if(!final){
			switch(self->fState){
			case SLIM_CONTDTMN_STATE_CHSET_1ST_ADOPT:
				self->fState = SLIM_CONTDTMN_STATE_CHSET_CHECK_UCS;
				break;
			case SLIM_CONTDTMN_STATE_CHSET_2ND_ADOPT:
				self->fState = SLIM_CONTDTMN_STATE_CHSET_DETECTING;
				break;
			case SLIM_CONTDTMN_STATE_CHSET_3RD_ADOPT:
				self->fState = SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS;
				break;
			default:
				self->fState = SLIM_CONTDTMN_STATE_CHSET_PREPARE_GUESS;
				break;
			}
			return SLIM_E_OK;
		}
		charset = LangSetInfo_GetDefaultCharSet(self->fClass->fI18NConverterClass->fArchLangSet);
	}

	self->fAdoptedCharSet = charset;
	TContentDeterminer_OmitCharSetProcess(self);
	return SLIM_E_OK;
}

static slim_int
TContentDeterminer_CheckUnicode(TContentDeterminer *self)
{
	slim_int chset, length;
	slim_vhandle cont_data;
	slim_bool eod;
	slim_byte *data;
	TI18NChar one_char;

	chset = SLIM_CHARSET_UNKNOWN;

	eod = TContentDeterminer_CheckEOD(self, &length);
	cont_data = TContent_Content(self->fContent);
	if(!cont_data){
		if(eod){
			self->fState = SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT;
			return SLIM_E_OK;
		}
		return SLIM_E_WOULDBLOCK;
	}

	data = slim_vhandle_lock(cont_data);

	/* the first, check BOM */
	slim_i18n_getch_ucs_utf16be((void *)data, length, &one_char);
	if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM){
		chset = SLIM_CHARSET_UTF_16BE;
		goto exit_check_bom;
	}
	slim_i18n_getch_ucs_utf16le((void *)data, length, &one_char);
	if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM){
		chset = SLIM_CHARSET_UTF_16LE;
		goto exit_check_bom;
	}
	/* check BOM encoded by UTF-8 */
	slim_i18n_getch_ucs_utf8((void *)data, length, &one_char);
	if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM){
		chset = SLIM_CHARSET_UTF_8;
		goto exit_check_bom;
	}

	/* check utf16be */
	if(length > 2 && data[0] == 0 && data[1]){
		chset = SLIM_CHARSET_UTF_16BE;
		goto exit_check_bom;
	}
	/* check utf16le */
	if(length > 2 && data[1] == 0 && data[0]){
		chset = SLIM_CHARSET_UTF_16LE;
		goto exit_check_bom;
	}
exit_check_bom:

	slim_vhandle_unlock(cont_data);

	if(chset == SLIM_CHARSET_UNKNOWN && length < 3 && !eod){
		return SLIM_E_WOULDBLOCK;
	}

	self->fUCSCharSet = chset;
	self->fState = SLIM_CONTDTMN_STATE_CHSET_2ND_ADOPT;

	return SLIM_E_OK;
}

/*
 * Misc API
 */


void
TContentDeterminer_InitI18NConverter(TContentDeterminer *self, TI18NConverter *in_converter)
{
	slim_int header_chset, langset, chset;
	header_chset = TContent_HeaderCharSet(self->fContent);
	TI18NConverter_Initialize(self->fClass->fI18NConverterClass, in_converter);
	in_converter->fGuessedCharSet = self->fGuessedCharSet;
	if(self->fAdoptedCharSet != SLIM_CHARSET_UNKNOWN){
		chset = self->fAdoptedCharSet;
	}else if(self->fGuessedCharSet != SLIM_CHARSET_UNKNOWN){
		chset = self->fGuessedCharSet;
	}else if(header_chset != SLIM_CHARSET_UNKNOWN){
		chset = header_chset;
	}else{
		if(self->fCharSetGuessParam.fAutoDetectLangSet != SLIM_I18N_LANGSET_ANON){
			langset = self->fCharSetGuessParam.fAutoDetectLangSet;
		}else{
			langset = self->fClass->fI18NConverterClass->fArchLangSet;
		}
		chset = LangSetInfo_GetDefaultCharSet(langset);
	}

	TI18NConverter_SetDeterminedCharSet(in_converter, chset);
}

slim_int
TContentDeterminer_Progress(TContentDeterminer *self)
{
	slim_int start_time, err;
	slim_bool check, need_continue;

	SLIM_INT_UNINITIALIZE(start_time);
	SLIM_BOOL_UNINITIALIZE(need_continue);

	if(self->fFlag & SLIM_CONTDTMN_FLAG_DONE)
		return SLIM_POLL_DONE;
	if(self->fFlag & SLIM_CONTDTMN_FLAG_ERROR)
		return SLIM_POLL_ERROR;

	/* Ugh! take account of redirection */
	err = TContentDeterminer_EnsureContentAvail(self);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_WOULDBLOCK)
			return SLIM_POLL_CONTINUE;
		self->fFlag |= SLIM_CONTDTMN_FLAG_ERROR;
		return SLIM_POLL_ERROR;
	}
	if (self->fMaxStayTime == SLIM_INT_MAX) {
		check = slim_false;
		need_continue = slim_true;
	} else {
		check = slim_true;
		start_time = slimGetTickCount();
	}
	do {
		switch(self->fState){
		case SLIM_CONTDTMN_STATE_MIME_1ST_ADOPT:
		case SLIM_CONTDTMN_STATE_MIME_2ND_ADOPT:
		case SLIM_CONTDTMN_STATE_MIME_FINAL_ADOPT:
			err = TContentDeterminer_AdoptMIMEType(self);
			break;
		case SLIM_CONTDTMN_STATE_MIME_PREPARE_GUESS:
			err = TContentDeterminer_PrepareGuessMIMEType(self);
			break;
		case SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_TEXT:
		case SLIM_CONTDTMN_STATE_MIME_GUESSING_AS_BINARY:
			err = TContentDeterminer_GuessMIMEType(self);
			break;
		case SLIM_CONTDTMN_STATE_MIME_SURMISE_BINARY:
			err = TContentDeterminer_SurmiseBinary(self);
			break;
		case SLIM_CONTDTMN_STATE_CHSET_1ST_ADOPT:
			if(self->fFlag & SLIM_CONTDTMN_FLAG_OMIT_CHARSET){
				self->fState = SLIM_CONTDTMN_STATE_DONE;
				break;
			}
			/* fall through */
		case SLIM_CONTDTMN_STATE_CHSET_2ND_ADOPT:
		case SLIM_CONTDTMN_STATE_CHSET_3RD_ADOPT:
		case SLIM_CONTDTMN_STATE_CHSET_4TH_ADOPT:
		case SLIM_CONTDTMN_STATE_CHSET_FINAL_ADOPT:
			err = TContentDeterminer_AdoptCharSet(self);
			break;
		case SLIM_CONTDTMN_STATE_CHSET_CHECK_UCS:
			err = TContentDeterminer_CheckUnicode(self);
			break;
		case SLIM_CONTDTMN_STATE_CHSET_DETECTING:
			err = TContentDeterminer_DetectCharSet(self);
			break;
		case SLIM_CONTDTMN_STATE_CHSET_PREPARE_GUESS:
			err = TContentDeterminer_PrepareGuessCharSet(self);
			break;
		case SLIM_CONTDTMN_STATE_CHSET_GUESSING:
		case SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS:
			err = TContentDeterminer_GuessCharSet(self);
			break;
		case SLIM_CONTDTMN_STATE_DONE:
			self->fFlag |= SLIM_CONTDTMN_FLAG_DONE;
			return SLIM_POLL_DONE;
		}
		if(err != SLIM_E_OK)
			break;
		if (check) {
			need_continue = (slimGetTickCount() - start_time) < self->fMaxStayTime;
		}
	} while (need_continue);

	if(err != SLIM_E_OK && err != SLIM_E_WOULDBLOCK){
		self->fFlag |= SLIM_CONTDTMN_FLAG_ERROR;
		return SLIM_POLL_ERROR;
	}
	if(self->fState == SLIM_CONTDTMN_STATE_DONE)
		self->fFlag |= SLIM_CONTDTMN_FLAG_DONE;
	if(self->fFlag & SLIM_CONTDTMN_FLAG_DONE)
		return SLIM_POLL_DONE;
	return SLIM_POLL_CONTINUE;
}

slim_bool
TContentDeterminer_Start(TContentDeterminer *self, TContentDeterminerClass *in_class, TContent in_content, TCharSetGuessParam *in_param)
{
	self->fMaxStayTime = SLIM_INT_MAX;
	TContentDeterminer_TidyX(self, in_class, in_content);

	if(in_param)
		self->fCharSetGuessParam = *in_param;
	else{
		self->fCharSetGuessParam.fRequestedCharSet = SLIM_CHARSET_UNKNOWN;
		self->fCharSetGuessParam.fAutoDetectLangSet = SLIM_I18N_LANGSET_ANON;
	}

	return slim_true;
}

slim_bool
TContentDeterminer_Restart(TContentDeterminer *self, TContentDeterminerClass *in_class, TContent in_content)
{
	self->fMaxStayTime = SLIM_INT_MAX;
	TContentDeterminer_TidyX(self, in_class, in_content);	/* fCharSetGuessParam is kept */
	return slim_true;
}

slim_int
TContentDeterminer_MaxGuessLen(TContentDeterminer *self)
{
	slim_int *ptr;
	ptr = TContentDeterminer_GetMaxGuessLenPtr(self, self->fState);
	SLIM_ASSERT(ptr);
	if(!ptr)
		return 0;
	return *ptr;
}

slim_bool
TContentDeterminer_SetMaxGuessLen(TContentDeterminer *self, slim_int in_state, slim_int in_max_len)
{
	slim_int *ptr;
	ptr = TContentDeterminer_GetMaxGuessLenPtr(self, in_state);
	SLIM_ASSERT(ptr);
	if(!ptr)
		return slim_false;
	*ptr = in_max_len;
	return slim_true;
}

void
TContentDeterminer_TidyX(TContentDeterminer *self, TContentDeterminerClass *in_class, TContent in_content)
{
	self->fState = SLIM_CONTDTMN_STATE_MIME_1ST_ADOPT;
	self->fFlag = SLIM_FLAG_NONE;
	self->fDetectedMIMEType = SLIM_MIME_UNKNOWN;
	self->fExpectedMIMEType = SLIM_MIME_UNKNOWN;
	self->fGuessedMIMEType = SLIM_MIME_UNKNOWN;
	self->fSurmisedMIMEType = SLIM_MIME_UNKNOWN;
	self->fAdoptedMIMEType = SLIM_MIME_UNKNOWN;
	self->fExpectedLangSet = SLIM_I18N_LANGSET_ANON;
	self->fGuessedCharSet = SLIM_CHARSET_UNKNOWN;
	self->fGuessedUniversal = SLIM_CHARSET_UNKNOWN;
	self->fGuessedCharSetScore = 0;
	self->fGuessedUniversalScore = 0;
	self->fDetectedCharSet = SLIM_CHARSET_UNKNOWN;
	self->fAdoptedCharSet = SLIM_CHARSET_UNKNOWN;
	self->fUCSCharSet = SLIM_CHARSET_UNKNOWN;
	self->fOriginalCharSet = SLIM_CHARSET_UNKNOWN;
	self->fElementCharSet = SLIM_CHARSET_UNKNOWN;
	self->fClass = in_class;
	self->fContent = in_content;
	if (in_class)
		slim_memcpy(self->fMaxGuessLen, self->fClass->fMaxGuessLen, sizeof(slim_int) * SLIM_CONTDTMN_MAXGUESSLENs);
}

void
TContentDeterminer_Tidy(TContentDeterminer *self)
{
	TContentDeterminer_TidyX(self, slim_nil, slim_nil);
}

void
TContentDeterminer_Abort(TContentDeterminer *self)
{
	self->fFlag = SLIM_CONTDTMN_FLAG_DONE;
}


/* class method */

slim_bool
ContentDeterminer_SetMaxGuessLen(TContentDeterminerClass *in_class, slim_int in_state, slim_int in_max_len)
{
	slim_int *ptr;
	ptr = ContentDeterminer_GetMaxGuessLenPtr(in_class, in_state);
	if(!ptr)
		return slim_false;
	*ptr = in_max_len;
	return slim_true;
}

slim_int
ContentDeterminer_MaxGuessLen(TContentDeterminerClass *in_class, slim_int in_state)
{
	slim_int *ptr;
	ptr = ContentDeterminer_GetMaxGuessLenPtr(in_class, in_state);
	if(!ptr)
		return 0;
	return *ptr;
}

void
ContentDeterminer_Initialize(TContentDeterminerClass *in_class, TI18NConverterClass *in_convclass, TMIMEInfoClass *in_mimeclass)
{
	ContentDeterminer_SetDefaultMaxGuessLen(in_class->fMaxGuessLen);
	in_class->fI18NConverterClass = in_convclass;
	in_class->fMIMEInfoClass = in_mimeclass;
	in_class->fGuessText = slim_nil;
	in_class->fGuessBinary = slim_nil;
	in_class->fAdoptMIMEType = slim_nil;
	in_class->fGuessCharSet = slim_nil;
	in_class->fDetectCharSet = slim_nil;
	in_class->fAdoptCharSet = slim_nil;
}

void
ContentDeterminer_Finalize(TContentDeterminerClass *in_class)
{
}
