/*
	slim_media_scheme.c
	Copyright(c) 2005-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD. whether the whole
	or part of the source code including any modifications.
*/

#include <slim/libinet.h>
#ifdef SLIM_CONFIG_USE_MEDIA_SCHEME

#define	MEDIA_ENABLE_CHAR_BIT			(0x80)
#define	MEDIA_NORMAL_CHAR_BIT			(0x01)
#define	MEDIA_DELIMITATION_CHAR_BIT		(0x02)
#define	MEDIA_BLANK_CHAR_BIT			(0x04)

#define	SLIM_MEDIA_SCHEAME			"media:"

#define	SLIM_MEDIAOPTION_DESCRIPTION_UNKNOWN		(0)
#define	SLIM_MEDIAOPTION_DESCRIPTION_DEC			(1)
#define	SLIM_MEDIAOPTION_DESCRIPTION_HEX			(2)
/*  ADD 2005/05/17 begin */
#define	SLIM_MEDIAOPTION_DESCRIPTION_STRING			(3)
#define	SLIM_MEDIAOPTION_DESCRIPTION_DATE			(4)
/*  ADD 2005/05/17 end */

#define	SLIM_MEDIA_ASCII_TABLE_SIZE					256
#define	SLIM_MEDIA_STRINTG_OPTION_MAX_LEN			120
#define	SLIM_MEDIA_DATE_OPTION_MAX_LEN				19

SLIM_PRIVATE SLIM_ROM TMediaOptions cSlim_MediaOptionList[] = {
	{SLIM_T("p_channel"),	SLIM_MEDIAOPTION_TYPE_INTEGER,	SLIM_MEDIAOPTION_DESCRIPTION_DEC},
	{SLIM_T("service_id"),	SLIM_MEDIAOPTION_TYPE_INTEGER,	SLIM_MEDIAOPTION_DESCRIPTION_HEX},
/*  ADD 2005/05/17 begin */
	{SLIM_T("service_id_list"),	SLIM_MEDIAOPTION_TYPE_STRING,	SLIM_MEDIAOPTION_DESCRIPTION_STRING},
	{SLIM_T("stime"),	SLIM_MEDIAOPTION_TYPE_DATE,	SLIM_MEDIAOPTION_DESCRIPTION_DATE},
	{SLIM_T("etime"),	SLIM_MEDIAOPTION_TYPE_DATE,	SLIM_MEDIAOPTION_DESCRIPTION_DATE},
	{SLIM_T("title"),	SLIM_MEDIAOPTION_TYPE_STRING,	SLIM_MEDIAOPTION_DESCRIPTION_STRING},
	{SLIM_T("provider_name"),	SLIM_MEDIAOPTION_TYPE_STRING,	SLIM_MEDIAOPTION_DESCRIPTION_STRING},
/*  ADD 2005/05/17 end */
	{slim_nil,	SLIM_MEDIAOPTION_TYPE_UNKNOWN,	SLIM_MEDIAOPTION_DESCRIPTION_UNKNOWN}	/* EOF */
};

static slim_int	TMediaScheme_GetBroadcaster(TMediaSchemeInfo *self, slim_char *in_url);
static slim_int	TMediaScheme_GetNextOption(TMediaSchemeInfo *self, TMediaOptionInfo *out_info, slim_char *in_option_name);

static void TMediaScheme_InitCharTable(slim_char *in_table);
static void TMediaScheme_AddCharTable(slim_char *in_table, slim_char in_c, slim_char in_type);
static slim_bool	TMediaScheme_ValidateChar(slim_char *in_url);
static slim_int	TMediaScheme_GetToken(slim_char *in_table, slim_char *in_url, slim_char *out_str, slim_int *inout_str_len);
static slim_int	TMediaScheme_IsEnableChar(slim_char *in_table, slim_char in_c);
static slim_int	TMediaScheme_IsNormalChar(slim_char *in_table, slim_char in_c);
static slim_int	TMediaScheme_IsDelimitasionChar(slim_char *in_table, slim_char in_c);
static slim_int	TMediaScheme_IsBlankChar(slim_char *in_table, slim_char in_c);
static slim_char	*TMediaScheme_SkipBlank(slim_char *in_table, slim_char *in_str);
static slim_bool	TMediaScheme_atoi(slim_char *in_str, slim_int *out_value);
static slim_bool	TMediaScheme_xtoi(slim_char *in_str, slim_int *out_value);
static slim_bool	TMediaScheme_Check_Figure(slim_char *in_str, slim_int min_figure, slim_int max_figure);
static slim_int	TMediaScheme_Ignore_Imperfect_2byte_Char(slim_char *inout_s ,slim_int in_len);

slim_bool
TMediaSchemeInfo_Validate(slim_char *in_str, slim_int in_len, slim_int in_charset)
{
	slim_int	ret;
	TMediaSchemeInfo media_info;
	slim_char	*url_str;

	if (in_len <= 0) {
		return slim_false;
	}
	if (in_str == slim_nil) {
		return slim_false;
	}

	url_str = slim_memory_alloc(in_len + 1);
	if (url_str == slim_nil) {
		return slim_false;
	}
	else {
		slim_memcpy(url_str, in_str, in_len);
		url_str[in_len] = 0;

		if (TMediaScheme_ValidateChar(url_str) == slim_false) {
			slim_memory_free(url_str);
			return slim_false;
		}

		media_info.fOptions = slim_nil;
		ret = TMediaScheme_GetBroadcaster(&media_info, url_str);
		TMediaSchemeInfo_Finalize(&media_info);
		slim_memory_free(url_str);
		
		if (ret != SLIM_E_OK) {
			return slim_false;
		}
		if (slim_strcmp_nocase(media_info.fCountryCode, SLIM_T("jp")) != 0) {
			return slim_false;
		}
		if (slim_strcmp_nocase(media_info.fMediaType, SLIM_T("DTVTR-C")) != 0) {
			return slim_false;
		}
		return slim_true;
	}
}

SLIM_API slim_int
TMediaSchemeInfo_Initialize(TMediaSchemeInfo *self, TURLString in_url)
{
	slim_char	*url_str;
	slim_int	ret;

	if (self == slim_nil) {
		return SLIM_E_GENERIC;
	}
	if (in_url == slim_nil) {
		return SLIM_E_GENERIC;
	}
	self->fOptions = slim_nil;

	url_str = TURLString_Lock(in_url);
	if (url_str == slim_nil) {
		return SLIM_E_GENERIC;
	}
	else {
		ret = TMediaScheme_GetBroadcaster(self, url_str);
		TURLString_Unlock(in_url);
		return ret;
	}
}

SLIM_API void
TMediaSchemeInfo_Finalize(TMediaSchemeInfo *self)
{
	if (self == slim_nil) {
		return;
	}
	if (self->fOptions != slim_nil) {
		TFixedString_Delete(self->fOptions);
		self->fOptions = slim_nil;
	}
}

SLIM_API slim_int
TMediaSchemeInfo_GetOption(TMediaSchemeInfo *self, slim_char *in_option_name, TMediaOptionInfo *out_info)
{
	slim_int	ret;
	slim_int	i;
	slim_int	fOriginalOffset;
	slim_bool	pram_ck_err = slim_true;

	if (self == slim_nil || out_info == slim_nil || in_option_name == slim_nil) {
		return SLIM_E_INVAL;
	}
	out_info->fName[0] = 0;
	out_info->fValueCS[0] = 0;

	for (i = 0; cSlim_MediaOptionList[i].fOptionName != slim_nil; i++) {
		if (slim_strcmp_nocase(cSlim_MediaOptionList[i].fOptionName, in_option_name) == 0) {
			break;
		}
	}
	if (cSlim_MediaOptionList[i].fOptionName == slim_nil) {
		return SLIM_E_INVAL;
	}
	fOriginalOffset = self->fCurrentOptionOff;

	while ((ret = TMediaScheme_GetNextOption(self, out_info, in_option_name)) != SLIM_E_EOF) {
		if (ret == SLIM_E_OK) {
			if (slim_strcmp_nocase(in_option_name, out_info->fName) == 0) {
				self->fCurrentOptionOff = fOriginalOffset;
				return SLIM_E_OK;
			}
		}
		else if(ret == SLIM_E_INVAL ){
			pram_ck_err = slim_false;
		}
		else {
			pram_ck_err = slim_false;
			break;
		}
	}

	self->fCurrentOptionOff = fOriginalOffset;
	out_info->fName[0] = 0;
	out_info->fValueCS[0] = 0;
	out_info->fValue.uInteger = 0;
	if( pram_ck_err == slim_false ){
		return SLIM_E_INVAL;
	}else{
		return SLIM_E_NOTFOUND;
	}
}


static slim_bool
TMediaScheme_ValidateChar(slim_char *in_url)
{
	slim_int i;
	slim_char asciiTable[SLIM_MEDIA_ASCII_TABLE_SIZE];

	TMediaScheme_InitCharTable(asciiTable);
	TMediaScheme_AddCharTable(asciiTable, '-', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '.', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '?', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '_', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '=', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '!', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '#', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '$', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '%', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '&', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '\'', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '(', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ')', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '*', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '+', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ',', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '-', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '.', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '/', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '=', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ':', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ';', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '<', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '>', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '?', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '@', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '[', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '\\', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ']', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '^', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '_', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '`', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '{', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '|', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '}', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '~', MEDIA_NORMAL_CHAR_BIT);

	for (i = 0; in_url[i]; i++) {
		if (TMediaScheme_IsEnableChar(asciiTable, in_url[i]) == 0) {
			return slim_false;
		}
	}
	return slim_true;
}

static slim_int
TMediaScheme_GetBroadcaster(TMediaSchemeInfo *self, slim_char *in_url)
{
	slim_char	buf[2];
	slim_char	*p;
	slim_int	len;
	slim_int	offset;
	slim_char	asciiTable[SLIM_MEDIA_ASCII_TABLE_SIZE];

	if (self == slim_nil || in_url == slim_nil) {
		return SLIM_E_GENERIC;
	}

	TMediaScheme_InitCharTable(asciiTable);
	TMediaScheme_AddCharTable(asciiTable, '-', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '.', MEDIA_DELIMITATION_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '?', MEDIA_DELIMITATION_CHAR_BIT);

	in_url = TMediaScheme_SkipBlank(asciiTable, in_url);

	if (slim_strncmp_nocase(in_url, (slim_char *)SLIM_MEDIA_SCHEAME, sizeof(SLIM_MEDIA_SCHEAME) - 1) != 0) {
		return SLIM_E_GENERIC;
	}
	offset = 0;
	self->fCurrentOptionOff = sizeof(SLIM_MEDIA_SCHEAME) - 1;

	self->fCallSign[0] = 0;
	self->fMediaType[0] = 0;
	self->fCountryCode[0] = 0;

	p = self->fCallSign;
	len = sizeof(self->fCallSign);
	offset = TMediaScheme_GetToken(asciiTable, in_url + self->fCurrentOptionOff, p, &len);
	if (offset == -1) {
		return SLIM_E_GENERIC;
	}
	self->fCurrentOptionOff += offset;

	if (TMediaScheme_IsNormalChar(asciiTable, self->fCallSign[0]) == 0) {
		return SLIM_E_GENERIC;
	}
	if (slim_strcmp_nocase(self->fCallSign, (slim_char *)"unknown") == 0) {
		self->fCallSign[0] = 0;
	}

	/* "." */
	p = buf;
	len = sizeof(buf);
	offset = TMediaScheme_GetToken(asciiTable, in_url + self->fCurrentOptionOff, p, &len);
	if (offset == -1 || len == 0) {
		return SLIM_E_GENERIC;
	}
	self->fCurrentOptionOff += offset;
	if (buf[0] != '.') {
		return SLIM_E_GENERIC;
	}

	/*
	 * MediaType
	 *
	 * "media:JOYH-TV.DTVTR-C.jp?p_channel=33&service_id=0000"
	 *                ~~~~~~~
	 */
	p = self->fMediaType;
	len = sizeof(self->fMediaType);
	offset = TMediaScheme_GetToken(asciiTable, in_url + self->fCurrentOptionOff, p, &len);
	if (offset == -1) {
		return SLIM_E_GENERIC;
	}
	self->fCurrentOptionOff += offset;
	if (TMediaScheme_IsNormalChar(asciiTable, self->fMediaType[0]) == 0) {
		return SLIM_E_GENERIC;
	}

	p = buf;
	len = sizeof(buf);
	offset = TMediaScheme_GetToken(asciiTable, in_url + self->fCurrentOptionOff, p, &len);
	if (offset == -1) {
		return SLIM_E_GENERIC;
	}
	if (buf[0] == '.') {
		self->fCurrentOptionOff += offset;

		p = self->fCountryCode;
		len = sizeof(self->fCountryCode);
		offset = TMediaScheme_GetToken(asciiTable, in_url + self->fCurrentOptionOff, p, &len);
		if (offset == -1) {
			return SLIM_E_GENERIC;
		}

		if (TMediaScheme_IsNormalChar(asciiTable, self->fCountryCode[0]) == 0) {
			return SLIM_E_GENERIC;
		}
		self->fCurrentOptionOff += offset;
	}
	else if  (TMediaScheme_IsDelimitasionChar(asciiTable, buf[0])) {
		if (slim_strlen(self->fMediaType) == 2) {
			slim_strcpy(self->fCountryCode, self->fMediaType);
			slim_strcpy(self->fMediaType, self->fCallSign);
			self->fCallSign[0] = 0;
		}
		else {
			return SLIM_E_GENERIC;
		}
	}

	/*
	 * "media:JOYH-TV.DTVTR-C.jp?p_channel=33&service_id=0000"
	 *                          ^
	 */
	in_url += self->fCurrentOptionOff;
	self->fCurrentOptionOff = 0;

	/*
	 * fOptions = "?p_channel=33&service_id=0000"
	 *
	 */
	self->fOptions = FixedString_NewCS(in_url);
	if (self->fOptions == slim_nil) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TMediaScheme_GetNextOption(TMediaSchemeInfo *self, TMediaOptionInfo *out_info, slim_char *in_option_name)
{
	slim_char	buf[2];
	slim_char	*p;
	slim_int	len;
	slim_int	offset;
	slim_char	asciiTable[SLIM_MEDIA_ASCII_TABLE_SIZE];
	slim_int	i;
	slim_char	*pOptions;
	slim_bool	param_value_check = slim_true;

	if (self == slim_nil || out_info == slim_nil) {
		return SLIM_E_GENERIC;
	}
	out_info->fName[0] = 0;
	out_info->fValueCS[0] = 0;
	pOptions = TFixedString_Lock(self->fOptions);

	if (self->fCurrentOptionOff == 0) {
		if (pOptions[self->fCurrentOptionOff] == '\0') {
			TFixedString_Unlock(self->fOptions);
			return SLIM_E_EOF;	/* EOF */
		}
		if (pOptions[self->fCurrentOptionOff] == '?') {
			self->fCurrentOptionOff = 1;
		}
		else {
			TFixedString_Unlock(self->fOptions);
			return SLIM_E_GENERIC;
		}
	}

	if (self->fCurrentOptionOff != 1 && pOptions[self->fCurrentOptionOff-1] != '&') {
		while (pOptions[self->fCurrentOptionOff]) {
			if (pOptions[self->fCurrentOptionOff-1] == '&') {
				break;
			}
			else {
				self->fCurrentOptionOff++;
			}
		}
	}
	if (pOptions[self->fCurrentOptionOff] == 0) {
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_EOF;
	}

	TMediaScheme_InitCharTable(asciiTable);
	TMediaScheme_AddCharTable(asciiTable, '_', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '=', MEDIA_DELIMITATION_CHAR_BIT);

	out_info->fName[0] = 0;
	out_info->fValueCS[0] = 0;
	out_info->fValue.uInteger = 0;

	/* Name */
	p = out_info->fName;
	len = sizeof(out_info->fName);
	offset = TMediaScheme_GetToken(asciiTable, pOptions + self->fCurrentOptionOff, p, &len);
	if (offset == -1) {
		out_info->fName[0] = 0;
		self->fCurrentOptionOff++;
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_OK;
	}
	self->fCurrentOptionOff += offset;

	if (slim_strcmp_nocase(in_option_name, out_info->fName) != 0) {
		out_info->fName[0] = 0;
		self->fCurrentOptionOff++;
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_OK;
	}

	/* "=" */
	p = buf;
	len = sizeof(buf);
	offset = TMediaScheme_GetToken(asciiTable, pOptions + self->fCurrentOptionOff, p, &len);
	if (offset == -1 || len != 1) {
		self->fCurrentOptionOff++;
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_INVAL;
	}
	if (buf[0] != '=') {
		self->fCurrentOptionOff++;
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_INVAL;
	}
	self->fCurrentOptionOff += offset;

	/* Val */
	TMediaScheme_InitCharTable(asciiTable);
	TMediaScheme_AddCharTable(asciiTable, '!', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '#', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '$', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '%', MEDIA_NORMAL_CHAR_BIT);	/* ADD 2005/05/17 */
	TMediaScheme_AddCharTable(asciiTable,'\'', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '(', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ')', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '*', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '+', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ',', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '-', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '.', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '/', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ':', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ';', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '<', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '>', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '@', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '[', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable,'\\', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, ']', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '^', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '_', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '`', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '{', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '|', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '}', MEDIA_NORMAL_CHAR_BIT);
	TMediaScheme_AddCharTable(asciiTable, '~', MEDIA_NORMAL_CHAR_BIT);

	TMediaScheme_AddCharTable(asciiTable, '&', MEDIA_DELIMITATION_CHAR_BIT);

	p = out_info->fValueCS;
	len = SLIM_MEDIAOPTIONINFO_VALUECS_MAXLENGTH;
	offset = TMediaScheme_GetToken(asciiTable, pOptions + self->fCurrentOptionOff, p, &len);
	if (offset == -1) {
		self->fCurrentOptionOff++;
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_INVAL;
	}
	if (slim_strcmp(out_info->fValueCS, (slim_char *)"&") == 0) {
		TFixedString_Unlock(self->fOptions);
		return SLIM_E_INVAL;
	}
	self->fCurrentOptionOff += offset;

	for (i = 0; cSlim_MediaOptionList[i].fOptionName != slim_nil; i++) {
		if (slim_strcmp_nocase(out_info->fName, cSlim_MediaOptionList[i].fOptionName) == 0) {
			break;
		}
	}
	if (cSlim_MediaOptionList[i].fOptionName) {
		slim_strcpy(out_info->fName, cSlim_MediaOptionList[i].fOptionName);
		out_info->fValue.uInteger = 0;
		switch (cSlim_MediaOptionList[i].fDescription) {
		case SLIM_MEDIAOPTION_DESCRIPTION_DEC:
			{
				slim_int dec_value=0;
				out_info->fValueType = SLIM_MEDIAOPTION_TYPE_INTEGER;
				param_value_check = slim_false;

				if ( TMediaScheme_Check_Figure(out_info->fValueCS ,1,4)){
					if ( TMediaScheme_atoi(out_info->fValueCS, &dec_value)){
						out_info->fValue.uInteger = dec_value;
						param_value_check = slim_true;
					}
				}
				break;
			}
		case SLIM_MEDIAOPTION_DESCRIPTION_HEX:
			{
				slim_int hex_value=0;
				out_info->fValueType = SLIM_MEDIAOPTION_TYPE_INTEGER;
				param_value_check = slim_false;

				if ( TMediaScheme_Check_Figure(out_info->fValueCS ,1,4)){
					if ( TMediaScheme_xtoi(out_info->fValueCS, &hex_value)){
						out_info->fValue.uInteger = hex_value;
						param_value_check = slim_true;
					}
				}
				break;
			}
		/* ADD 2005/05/17 begin */
		case SLIM_MEDIAOPTION_DESCRIPTION_STRING:
			{
				slim_int ret_unescape , after_ck_len;
				slim_char outbuffer[SLIM_MEDIAOPTIONINFO_VALUECS_MAXLENGTH];
				slim_memset(&outbuffer[0],0,SLIM_MEDIAOPTIONINFO_VALUECS_MAXLENGTH);

				out_info->fValueType = SLIM_MEDIAOPTION_TYPE_STRING;
				ret_unescape = slim_format_rfc2396_unescape(&outbuffer[0],&out_info->fValueCS[0],slim_format_cs(slim_nil,&out_info->fValueCS[0]));
				if( ret_unescape >= (SLIM_MEDIA_STRINTG_OPTION_MAX_LEN+1)){
					outbuffer[SLIM_MEDIA_STRINTG_OPTION_MAX_LEN] = '\0';
					ret_unescape = SLIM_MEDIA_STRINTG_OPTION_MAX_LEN;
				}

				after_ck_len = TMediaScheme_Ignore_Imperfect_2byte_Char( (slim_char*)outbuffer , ret_unescape);
				if(after_ck_len <= 0){
					param_value_check = slim_false;
				}else{
					slim_memset(&out_info->fValueCS[0],0,SLIM_MEDIAOPTIONINFO_VALUECS_MAXLENGTH);
					slim_memcpy(&out_info->fValueCS[0],&outbuffer[0],after_ck_len);
				}
				break;
			}
		case SLIM_MEDIAOPTION_DESCRIPTION_DATE:
			out_info->fValueType = SLIM_MEDIAOPTION_TYPE_DATE;
			
			if(len != SLIM_MEDIA_DATE_OPTION_MAX_LEN){
				param_value_check = slim_false;
			}
			break;
		/* ADD 2005/05/17 end */
		}
	}
	else {
		out_info->fName[0] = 0;
		out_info->fValueCS[0] = 0;
		out_info->fValue.uInteger = 0;
	}

	TFixedString_Unlock(self->fOptions);
	if(param_value_check == slim_true){
		return SLIM_E_OK;
	}else{
		return SLIM_E_INVAL;
	}
}

static slim_int
TMediaScheme_GetToken(slim_char *in_table, slim_char *in_url, slim_char *out_str, slim_int *inout_str_len)
{
	slim_int	i;
	slim_char	c;
	slim_int	offset;

	if (in_table == slim_nil || in_url == slim_nil || out_str == slim_nil || inout_str_len == slim_nil) {
		return -1;
	}
	if (*inout_str_len == 0) {
		return -1;
	}

	offset = 0;
	c = in_url[offset];
	if (TMediaScheme_IsDelimitasionChar(in_table, c)) {
		out_str[0] = c;
		out_str[1] = 0;
		*inout_str_len = 1;
		return offset + 1;
	}

	i = 0;
	while (*inout_str_len - 1 > i) {
		c = in_url[offset];
		if (TMediaScheme_IsDelimitasionChar(in_table, c)) {
			out_str[i] = 0;
			*inout_str_len = i;
			return offset;
		}
		if (TMediaScheme_IsEnableChar(in_table, c) == 0) {
			return -1;
		}
		if (TMediaScheme_IsBlankChar(in_table, c)) {
			offset++;
			continue;
		}
		if (TMediaScheme_IsNormalChar(in_table, c)) {
			out_str[i++] = c;
			out_str[i] = 0;
			offset++;
			continue;
		}
		else {
			return -1;
		}
	}
	*inout_str_len = i;
	return offset;
}

static void
TMediaScheme_InitCharTable(slim_char *in_table)
{
	int i;

	if (in_table == slim_nil) {
		return;
	}
	for (i = 0; i < SLIM_MEDIA_ASCII_TABLE_SIZE; i++) {
		in_table[i] = 0;
	}

	for (i = 'a'; i <= 'z'; i++) {
		TMediaScheme_AddCharTable(in_table, (slim_char)i, MEDIA_NORMAL_CHAR_BIT);
	}
	for (i = 'A'; i <= 'Z'; i++) {
		TMediaScheme_AddCharTable(in_table, (slim_char)i, MEDIA_NORMAL_CHAR_BIT);
	}
	for (i = '0'; i <= '9'; i++) {
		TMediaScheme_AddCharTable(in_table, (slim_char)i, MEDIA_NORMAL_CHAR_BIT);
	}

	TMediaScheme_AddCharTable(in_table, '\t', MEDIA_BLANK_CHAR_BIT);
	TMediaScheme_AddCharTable(in_table, '\n', MEDIA_BLANK_CHAR_BIT);
	TMediaScheme_AddCharTable(in_table, '\v', MEDIA_BLANK_CHAR_BIT);
	TMediaScheme_AddCharTable(in_table, '\f', MEDIA_BLANK_CHAR_BIT);
	TMediaScheme_AddCharTable(in_table, '\r', MEDIA_BLANK_CHAR_BIT);
	TMediaScheme_AddCharTable(in_table, ' ', MEDIA_BLANK_CHAR_BIT);

	TMediaScheme_AddCharTable(in_table, '\0', MEDIA_DELIMITATION_CHAR_BIT);
}

static void
TMediaScheme_AddCharTable(slim_char *in_table, slim_char in_c, slim_char in_type)
{
	slim_int i;

	if (in_table == slim_nil) {
		return;
	}
	i = (slim_int)in_c & 0x00FF;
	in_table[i] |= (in_type | MEDIA_ENABLE_CHAR_BIT);
}

static slim_int
TMediaScheme_IsEnableChar(slim_char *in_table, slim_char in_c)
{
	slim_int index;

	if (in_table == slim_nil) {
		return 0;
	}
	index = (slim_int)in_c & 0x000000FFL;
	if (in_table[index] & MEDIA_ENABLE_CHAR_BIT) {
		return 1;
	}
	else {
		return 0;
	}
}

static slim_int
TMediaScheme_IsNormalChar(slim_char *in_table, slim_char in_c)
{
	slim_int index;

	if (in_table == slim_nil) {
		return 0;
	}
	index = (slim_int)in_c & 0x000000FFL;
	if (in_table[index] & MEDIA_NORMAL_CHAR_BIT) {
		return 1;
	}
	else {
		return 0;
	}
}

static slim_int
TMediaScheme_IsDelimitasionChar(slim_char *in_table, slim_char in_c)
{
	slim_int index;

	if (in_table == slim_nil) {
		return 0;
	}
	index = (slim_int)in_c & 0x000000FFL;
	if (in_table[index] & MEDIA_DELIMITATION_CHAR_BIT) {
		return 1;
	}
	else {
		return 0;
	}
}

static slim_int
TMediaScheme_IsBlankChar(slim_char *in_table, slim_char in_c)
{
	slim_int index;

	if (in_table == slim_nil) {
		return 0;
	}
	index = (slim_int)in_c & 0x000000FFL;
	if (in_table[index] & MEDIA_BLANK_CHAR_BIT) {
		return 1;
	}
	else {
		return 0;
	}
}

static slim_char*
TMediaScheme_SkipBlank(slim_char *in_table, slim_char *in_str)
{
	if (in_table == slim_nil) {
		return slim_nil;
	}
	if (in_str == slim_nil) {
		return slim_nil;
	}
	while (*in_str) {
		if (TMediaScheme_IsBlankChar(in_table, *in_str) == 0) {
			return in_str;
		}
		else {
			in_str++;
		}
	}
	return in_str;
}

static slim_bool
TMediaScheme_atoi(slim_char *in_str, slim_int *out_value)
{
	slim_int	i;
	slim_int	val;

	if (in_str == slim_nil) {
		return slim_false;
	}
	val = 0;
	for (i = 0; in_str[i]; i++) {
		if (in_str[i] >= '0' && in_str[i] <= '9') {
			val *= 10;
			val += in_str[i] - '0';
		}
		else {
			return slim_false;
		}
	}
	*out_value = val;
	return slim_true;
}

static slim_bool
TMediaScheme_xtoi(slim_char *in_str, slim_int *out_value)
{
	slim_int	i;
	slim_int	val;

	if (in_str == slim_nil) {
		return slim_false;
	}

	val = 0;
	for (i = 0; in_str[i]; i++) {
		if (in_str[i] >= '0' && in_str[i] <= '9') {
			val *= 16;
			val += in_str[i] - '0';
		}
		else if (in_str[i] >= 'a' && in_str[i] <= 'f') {
			val *= 16;
			val += in_str[i] - 'a' + 10;
		}
		else if (in_str[i] >= 'A' && in_str[i] <= 'F') {
			val *= 16;
			val += in_str[i] - 'A' + 10;
		}
		else {
			return slim_false;
		}
	}
	*out_value = val;
	return slim_true;
}

static slim_bool
TMediaScheme_Check_Figure(slim_char *in_str, slim_int min_figure, slim_int max_figure)
{
	slim_int i=0;
	slim_bool ret;

	if (in_str == slim_nil) {
		return slim_false;
	}

	while(in_str[i]){
		i++;
	}
	if( i>= min_figure && i <= max_figure ){
		ret = slim_true;
	}else{
		ret = slim_false;
	}
	return ret;
}

static slim_int
TMediaScheme_Ignore_Imperfect_2byte_Char(slim_char *inout_s ,slim_int in_len)
{
	slim_int i = 0;
	slim_int r;

	if( inout_s == slim_nil)
		return -1;

	if( in_len  < 0)
		return -1;

	if( (r = slim_strlen(inout_s)) < in_len )
		return -1;

	inout_s[in_len] = '\0';
	while( inout_s[i] !='\0'){
		
		if( ( inout_s[i] >= 0x01 && inout_s[i] <= 0x7E) ||
			( inout_s[i] >= 0xA0 && inout_s[i] <= 0xDF) ) 
		{
			i++;
		}else if( (inout_s[i] >= 0x81 && inout_s[i] <= 0x9F) || (inout_s[i] >= 0xE0 && inout_s[i] <= 0xEF) ){
			i++;
			if( (inout_s[i] >= 0x40 && inout_s[i] <= 0x7E) || (inout_s[i] >= 0x80 && inout_s[i] <= 0xFC) ){
				i++;
			}else{
				inout_s[i-1] = '\0';
				i--;
				break;
			}
		}else{
			inout_s[i] = '\0';
			break;
		}
	}
	return i;
}

#endif /* SLIM_CONFIG_USE_MEDIA_SCHEME */
