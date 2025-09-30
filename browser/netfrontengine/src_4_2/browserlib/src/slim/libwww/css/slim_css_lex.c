/*
	slim_css_lex.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htel.h>
#include <slim/private/token/htcl.h>
#include <slim/private/token/cssak.h>
#include <slim/private/token/cssp.h>
#include <slim/private/token/cssd.h>
#include <slim/private/token/csssv.h>
#include <slim/private/token/cssf.h>
#include <slim/private/token/csssc.h>
#include <slim/private/token/csspd.h>
#include <slim/private/token/cssdm.h>
#include <slim/private/token/cssmt.h>
#include <slim/private/token/cssk.h>
#include <slim/private/token/cssmf.h>

/*"-----------------------------------------------------------------------------------
  TOKEN declaration for FLEX (REC-CSS2-19980512 Appendix D.2)
  %option case-insensitive

  h				[0-9a-f]
  nonascii		[\200-\377]
  unicode		\\{h}{1,6}[ \t\r\n\f]?
  escape		{unicode}|\\[ -~\200-\377]
  nmstart		[a-z]|{nonascii}|{escape}
  nmchar		[a-z0-9-]|{nonascii}|{escape}
  string1		\"([\t !#$%&(-~]|\\{nl}|\'|{nonascii}|{escape})*\"
  string2		\'([\t !#$%&(-~]|\\{nl}|\"|{nonascii}|{escape})*\'

  ident			[-]?{nmstart}{nmchar}*
  name			{nmchar}+
  num			[0-9]+|[0-9]*"."[0-9]+
  string		{string1}|{string2}
  url			([!#$%&*-~]|{nonascii}|{escape})*
  w				[ \t\r\n\f]*
  nl			\n|\r\n|\r|\f
  range			\?{1,6}|{h}(\?{0,5}|{h}(\?{0,4}|{h}(\?{0,3}|{h}(\?{0,2}|{h}(\??|{h})))))

  S 			[ \t\r\n\f]+
  COMMENT 		\/\*[^*]*\*+([^/][^*]*\*+)*\/
  
  CDO			"<!--"		
  CDC			"-->"		
  INCLUDES		"~="		
  DASHMATCH		"|="
  
  STRING		{string}	
  IDENT			{ident}		
  HASH			"#"{name}
  
  IMPORT_SYM	"@import"	
  PAGE_SYM		"@page"		
  MEDIA_SYM		"@media"	
  FONT_FACE_SYM	"@font-face"	
  CHARSET_SYM	"@charset"	
  ATKEYWORD		"@"{ident}
  
  IMPORTANT_SYM	"!{w}important"	

  EMS			{num}em		
  EXS			{num}ex		
  LENGTH		{num}px		
  LENGTH		{num}cm		
  LENGTH		{num}mm		
  LENGTH		{num}in		
  LENGTH		{num}pt		
  LENGTH		{num}pc		
  ANGLE			{num}deg	
  ANGLE			{num}rad	
  ANGLE			{num}grad	
  TIME			{num}ms		
  TIME			{num}s		
  FREQ			{num}Hz		
  FREQ			{num}kHz	
  DIMEN			{num}{ident}	
  PERCENTAGE	{num}%		
  NUMBER		{num}		

  URI			"url("{w}{string}{w}")"
  URI			"url("{w}{url}{w}")"
  FUNCTION		{ident}"("	

  UNICODERANGE	U\+{range}	
  UNICODERANGE	U\+{h}{1,6}-{h}{1,6}
-----------------------------------------------------------------------------------
  grammer declaration (REC-CSS2-19980512 Appendix D.1)
  
  stylesheet
    : [ CHARSET_SYM S* STRING S* ';' ]? [S|CDO|CDC]* [ import [S|CDO|CDC]* ]*
      [ [ ruleset | media | page | font_face ] [S|CDO|CDC]* ]*    ;
  import
    : IMPORT_SYM S* [STRING|URI] S* [ medium [ ',' S* medium]* ]? ';' S*    ;
  media
    : MEDIA_SYM S* medium [ ',' S* medium ]* '{' S* ruleset* '}' S*    ;
  medium
    : IDENT S*    ;
  page
    : PAGE_SYM S* IDENT? pseudo_page? S* '{' S* declaration [ ';' S* declaration ]* '}' S*    ;
  pseudo_page
    : ':' IDENT    ;
  font_face
    : FONT_FACE_SYM S* '{' S* declaration [ ';' S* declaration ]* '}' S*    ;
  operator
    : '/' S* | ',' S* | / * empty * /    ;
  combinator
    : '+' S* | '>' S* | / * empty * /    ;
  unary_operator
    : '-' | '+'    ;
  property
    : IDENT S*    ;
  ruleset
    : selector [ ',' S* selector ]* '{' S* declaration [ ';' S* declaration ]* '}' S*    ;
  selector
    : simple_selector [ combinator simple_selector ]*    ;
  simple_selector
    : element_name? [ HASH | class | attrib | pseudo ]* S*    ;
  class
    : '.' IDENT    ;
  element_name
    : IDENT | '*'    ;
  attrib
    : '[' S* IDENT S* [ [ '=' | INCLUDES | DASHMATCH ] S* [ IDENT | STRING ] S* ]? ']'    ;
  pseudo
    : ':' [ IDENT | FUNCTION S* IDENT S* ')' ]    ;
  declaration
    : property ':' S* expr prio?    | / * empty * /    ;
  prio
    : IMPORTANT_SYM S*    ;
  expr
    : term [ operator term ]*    ;
  term
    : unary_operator?
      [ NUMBER S* | PERCENTAGE S* | LENGTH S* | EMS S* | EXS S* | ANGLE S* | TIME S* | FREQ S* | function ]
    | STRING S* | IDENT S* | URI S* | RGB S* | UNICODERANGE S* | hexcolor    ;
  function
    : FUNCTION S* expr ')' S*    ;
  / *
   * There is a constraint on the color that it must
   * have either 3 or 6 hex-digits (i.e., [0-9a-fA-F])
   * after the "#"; e.g., "#000" is OK, but "#abcd" is not.
   * /
  hexcolor
    : HASH S*    ;
-----------------------------------------------------------------------------------"*/

/*----------------------------------------------------------------------------------*/
/* Lex	lexical analyse string and get token										*/
/* 		function access freely to iself->fSS,										*/
/*			TCSSParser_LexChar(), TCSSParser_LexContinueChar(),						*/
#define TCSSParser_LexContinue(iself) 		((iself)->fSS.len > 0)
#define TCSSParser_LexContinueChar(iself,c) (((iself)->fSS.len > 0) ? ((c) = *(iself)->fSS.s, slim_true) : slim_false)

/*  w	[ \t\r\n\f]*			 */
/* for tolerance, use skip white */
#define TCSSParser_LexSpaces(iself) slim_ss_skipwhite(&iself->fSS.s, &iself->fSS.len)

static slim_int
TCSSParser_LexNonI18NChar(TCSSParser *iself)
{
	TI18NChar one_ch;
	slim_int read_len;
	if ((iself)->fSS.len <= 0)
		return SLIM_C('\0');
	if (slim_isprint(*(iself->fSS.s))) {
		/* not I18N char */
		return *(iself->fSS.s);
	}
	CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch);
	if ((read_len == 1) || (read_len < 0)) {
		/* not I18N char */
		return *(iself->fSS.s);
	} else {
		return SLIM_C('\0');
	}
}

static slim_bool 
TCSSParser_LexContinueSkipI18NChar(TCSSParser *iself, slim_int *out_c)
{
	TI18NChar one_ch;
	slim_int read_len;
	
 again:
	if ((iself)->fSS.len <= 0)
		return slim_false;
	if (slim_isprint(*(iself->fSS.s))) {
		/* not I18N char */
		*out_c = *(iself->fSS.s);
		return slim_true;
	}
	CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch);
	if (read_len > 1) {
		/* skip I18N char */
		TCSSParser_ShiftN(iself, read_len);
		goto again;
	} else {
		SLIM_ASSERT((read_len == 1) || (read_len < 0));
		/* not I18N char */
		*out_c = *(iself->fSS.s);
		return slim_true;
	}
}

static slim_bool
TCSSParser_LexCheckAndShiftI18NChar(TCSSParser *iself, slim_int in_c)
{
	TI18NChar one_ch;
	slim_int read_len;
	
	if ((iself)->fSS.len <= 0)
		return slim_false;
	if (slim_isprint(*(iself->fSS.s))) {
		/* not I18N char */
		if (*(iself->fSS.s) == in_c) {
			TCSSParser_Shift1(iself);
			return slim_true;
		}
		return slim_false;
	}
	CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch);
	if ((read_len == 1) || (read_len < 0)) {
		/* not I18N char */
		if (*(iself->fSS.s) == in_c) {
			TCSSParser_Shift1(iself);
			return slim_true;
		}
	} else {
		/* I18N char */
		SLIM_ASSERT(read_len > 1);
	}
	return slim_false;
}

/*----------------------------------------------------------------------------------*/
/* lex token parts																	*/
/* 		function can access freely to iself->fSS									*/
static slim_int
TCSSParserUtil_LexHexes(slim_split_ss *inout_ss, slim_int in_max, slim_int *out_num)
{
	/* [0-9A-F?]{1,n} */
	slim_int i, c;

	if (out_num)
		*out_num = 0;
	i = 0;
	while ((in_max > i) && (inout_ss->len > 0)) {
		c = *inout_ss->s;
		if ((c == SLIM_C('\\')) && (inout_ss->len >= 2) && slim_iseol(inout_ss->s[1])) {
			SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, 2);
			continue;
		}
		if (!slim_isxdigit(c))
			break;
		if (out_num)
			*out_num = (*out_num << 4) + (slim_isdigit(c) ? c - SLIM_C('0') : slim_tolower(c) - SLIM_C('a') + 10);
		SLIM_SS_INC(inout_ss->s, inout_ss->len);
		i++;
	}
	return i;
}

static slim_bool
TCSSParser_LexEscape(TCSSParser *iself, slim_split_ss *inout_ss)
{
	/*	h		[0-9a-f]						*/
	/*  unicode	\\{h}{1,6}[ \t\r\n\f]?			*/
	/*  escape	{unicode}|\\[ -~\200-\377]		*/
	if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('\\'))) {
		/* check unicode */
		slim_int count;
		if (iself->fSS.len > 0 && slim_iseol(*iself->fSS.s)) {
			TCSSParser_Shift1(iself);
			return slim_true;
		}
		count = TCSSParserUtil_LexHexes(&iself->fSS, 6, slim_nil);
		if (count > 0) {
			/* escaped unicode should be convert binary value, but NOT IMPLEMENTED YET */
			/* any escaped unicode characters can be terminated by space */
			slim_int c;
			c = TCSSParser_LexNonI18NChar(iself);
			if (slim_isspace(c))
				TCSSParser_Shift1(iself);
			
			return slim_true;
		}
		/* check escape */
		if (slim_iscss_escape(TCSSParser_LexNonI18NChar(iself))) {
			/* we should delete escape character '\' and move preceding characters, but NOT IMPLEMENTED YET */
			TCSSParser_Shift1(iself);
			return slim_true;
		}
	}
	return slim_false;
}

static slim_bool
TCSSParser_LexNmStart(TCSSParser *iself, slim_split_ss *inout_ss, slim_bool *out_escaped)
{
	/*  %option case-insensitive				*/
	/*  nmstart  	[_a-z]|{nonascii}|{escape}	*/
	/*  nonascii	[\200-\377]					*/
	TI18NChar one_ch;
	slim_int read_len;
	/* out_esacped should be or-ed */
	CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch);
	if (read_len > 1) {
		TCSSParser_ShiftN(iself, read_len);
		return slim_true;
	} else {
		if (slim_iscss_nmstart(TCSSParser_LexNonI18NChar(iself))) {
			TCSSParser_Shift1(iself);
			return slim_true;
		}
		return (*out_escaped |= TCSSParser_LexEscape(iself, inout_ss));
	}
}

static slim_bool
TCSSParser_LexNmCharN(TCSSParser *iself, slim_int in_n, slim_split_ss *inout_ss, slim_bool *out_escaped)
{
	/*  %option case-insensitive					*/
	/*  nmchar  	[_a-z0-9-]|{nonascii}|{escape}	*/
	/*  nonascii	[\200-\377]						*/
	
	slim_int start_len, c;

	/* out_esacped should be or-ed */
	start_len = iself->fSS.len;
	while (TCSSParser_LexContinueSkipI18NChar(iself, &c)) {
		if (slim_iscss_nmchar(c)) {
			TCSSParser_Shift1(iself);
			continue;
		}
		if (TCSSParser_LexEscape(iself, inout_ss)) {
			*out_escaped |= slim_true;
			continue;
		}
		break;
	}
	return (start_len - iself->fSS.len >= in_n);
}

static slim_bool
TCSSParser_LexNum(TCSSParser *iself, slim_int *out_type, slim_int *out_int, slim_decimal_fixed_point *out_fp)
{
	/*  num		[0-9]+|[0-9]*"."[0-9]+		*/
	/*  unary_operator   : '-' | '+'    ;	*/
	slim_int c, num, fp_max;
	slim_bool positive, exist_int;
	slim_int fraction, fraction_count;
	slim_decimal_fixed_point result;
	
	*out_int = num = 0;
	*out_fp = result = SLIM_DECIMAL_FIXED_POINT(0, 1);
	exist_int = slim_false;
	positive = slim_true;

	c = TCSSParser_LexNonI18NChar(iself);
	if (c == SLIM_C('+')) {
		TCSSParser_Shift1(iself);
		if (!TCSSParser_TokenContinue(iself))
			return slim_false;
	} else if (c == SLIM_C('-')) {
		positive = slim_false;
		TCSSParser_Shift1(iself);
		if (!TCSSParser_TokenContinue(iself))
			return slim_false;
	}

	while ((c = TCSSParser_LexNonI18NChar(iself)) != 0) {
		if (slim_isdigit(c))
			break;
		if (c == SLIM_C('.')) {
			/* allow [0-9]*"." */
			goto find_point;
		}
		return slim_false;
	}
		
	while (slim_isdigit(c = TCSSParser_LexNonI18NChar(iself))) {
		num = num * 10 + (c - SLIM_C('0'));
		if (num > 0x07ffffff)
			num = 0x07ffffff; /* avoid overflow by multiplying 10 */
		exist_int = slim_true;
		TCSSParser_Shift1(iself);
	}
	/* use maximum x digit under decimal point */
	if (positive) {
		if (num > SLIM_CONFIG_WWW_VALUE_MAX)
			num = SLIM_CONFIG_WWW_VALUE_MAX;
	} else {
		if (-num < SLIM_CONFIG_WWW_VALUE_MIN)
			num = -(SLIM_CONFIG_WWW_VALUE_MIN);
	}

	fp_max = SLIM_DECIMAL_FIXED_POINT_INT(0x7fffffff) - 1/* avoid overflow by adding fraction */;
	if (num > fp_max) {
		result = SLIM_DECIMAL_FIXED_POINT(fp_max, 1);
	} else {
		result = SLIM_DECIMAL_FIXED_POINT(num, 1);
	}

	if (c == SLIM_C('.')) {
	find_point:		
		*out_type = SLIM_CSS_VALUE_TYPE_NUMBER;
		fraction = fraction_count = 0;
		TCSSParser_Shift1(iself);
		while (slim_isdigit(c = TCSSParser_LexNonI18NChar(iself))) {
			fraction_count++;
			if (fraction_count <= SLIM_DECIMAL_FIXED_POINT_FIGURE)
				fraction = fraction * 10 + (c - SLIM_C('0'));
			TCSSParser_Shift1(iself);
		}
		for (; fraction_count < SLIM_DECIMAL_FIXED_POINT_FIGURE; fraction_count++)
			fraction *= 10;
		result += SLIM_DECIMAL_FIXED_POINT(fraction, SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	} else {
		/* if no decimal point, integer part should exist */
		if (!exist_int)
			return slim_false;
		*out_type = SLIM_CSS_VALUE_TYPE_INTEGER;
	}
	if (positive) {
		*out_int = num;
		*out_fp = result;
	} else {
		*out_int = -num;
		*out_fp = -result;
	}
	return slim_true;
}

/*----------------------------------------------------------------------------------*/
/* Lex Utility																		*/
slim_bool
String_NewSSProcessEscape(slim_split_ss *in_ss, slim_int in_charset, slim_char **out_str, slim_int *out_len)
{
	slim_char *str;
	slim_split_ss ss, check[2];
	slim_int c, digit, num, read_len;
	TI18NChar one_ch;
	slim_bool escaped = slim_false;

	SLIM_ENTER(String_NewSSProcessEscape);
	
	check[0] = ss = *in_ss;
	if (!slim_splboth_char(check, SLIM_C('\\'))) {
		*out_str = ss.s;
		*out_len = ss.len;
		return slim_false;
	}
	str = slim_memory_alloc(in_ss->len+1);
	if (!str) {
		*out_str = ss.s;
		*out_len = ss.len;
		return slim_false;
	}
	slim_memcpy(str, in_ss->s, in_ss->len);
	str[in_ss->len] = SLIM_C('\0');
	ss.s = *out_str = str;
	while (ss.len > 0) {
		slim_int move;
		CharSet_GetChar(in_charset, ss.s, ss.len, &read_len, &one_ch);
		if (read_len != 1) {
			if (read_len > 1)
				SLIM_SS_FORWARD(ss.s, ss.len, read_len);
			else
				SLIM_SS_INC(ss.s, ss.len);	/* skip invalid character */
			escaped = slim_false;
			continue;
		}
		c = *ss.s;
		SLIM_SS_INC(ss.s, ss.len);	/* prefetch 1 character */
		if (escaped || (c != SLIM_C('\\')) || (ss.len <= 0)) {
			escaped = slim_false;
			continue;
		}
		/* escaped */
		c = *ss.s;
		if (slim_isxdigit(c)) {
			/* escaped hex characters */
			digit = TCSSParserUtil_LexHexes(&ss, 6, &num);
			/* set first num at '\' position */ 
			*(ss.s-digit-1) = (slim_char)(num & 0xff);
			if (num <= 0xff) {
				/* convert to one character */
				move = digit;
			} else {
				*(ss.s-digit) = (slim_char)((num >> 8) & 0xff);
				if (num <= 0xffff) {
					/* convert to two characters */
					move = digit-1;
				} else {
					/* convert to three characters */
					*(ss.s-digit+1) = (slim_char)((num >> 16) & 0xff);
					move = digit-2;
				}
			}
			if ((digit <= 6) && slim_isspace(*ss.s)) {
				SLIM_SS_INC(ss.s, ss.len);
				move += 1;
			}
		} else if (c == SLIM_C('\n')) {
			/* remove \ and new line */
			SLIM_SS_INC(ss.s, ss.len);
			move = 2;
		} else {
			/* just remove \ and skip next character*/
			move = 1;
			escaped = slim_true;
		}
		slim_memmove(ss.s-move, ss.s, ss.len+1);	/* +1 for prefetching '\' */
		ss.s -= move;
	}
	*out_len = slim_strlen(*out_str);
	return slim_true;
}

slim_bool
TCSSParser_NewSSProcessEscape(TCSSParser *iself, slim_split_ss *in_ss, slim_offlen *out_offlen)
{
	slim_char *str, *s;
	slim_int len;
	slim_bool allocate;

	out_offlen->off = out_offlen->len = 0;
	allocate = String_NewSSProcessEscape(in_ss, iself->fCharset, &str, &len);
	if (iself->fDict.fToken == slim_nil) {
		iself->fDict.fToken = slim_vhandle_alloc( SLIM_MAX(SLIM_CSS_DICT_TOKEN_SIZE, len + 1) );
		if (iself->fDict.fToken == slim_nil) {
			if (allocate)
				slim_memory_free(str);
			return slim_false;
		}
	} else if (slim_vhandle_size(iself->fDict.fToken) < iself->fDict.fTokenLen + len + 1) {
		if (!slim_vhandle_realloc(iself->fDict.fToken, iself->fDict.fTokenLen + SLIM_MAX(SLIM_CSS_DICT_TOKEN_SIZE, len + 1))) {
			if (allocate)
				slim_memory_free(str);
			return slim_false;
		}
	}
	out_offlen->off = iself->fDict.fTokenLen;
	out_offlen->len = len;
	s = slim_vhandle_locate(iself->fDict.fToken);
	slim_memcpy(s + iself->fDict.fTokenLen, str, len);
	s[iself->fDict.fTokenLen + len] = SLIM_C('\0');
	slim_vhandle_unlocate(iself->fDict.fToken);
	iself->fDict.fTokenLen += len + 1;
	if (allocate)
		slim_memory_free(str);
	return slim_true;
}

TFixedString
TCSSParser_NewFSProcessEscape(TCSSParser *iself, slim_split_ss *in_ss)
{
	TFixedString fstr;
	slim_char *str;
	slim_int len;
	slim_bool allocate;
	slim_pix res_pix, next;
	TCSSRuleResource *p;	
	
	allocate = String_NewSSProcessEscape(in_ss, iself->fCharset, &str, &len);
	fstr = FixedString_NewSS(str, len);
	if (allocate)
		slim_memory_free(str);
	if (fstr == slim_nil)
		return slim_nil;
	res_pix = iself->fDict.fResource;
	while (res_pix != slim_pix_nil) {
		p = TCSSDict_LocateItem(&iself->fDict, res_pix);
		next = p->fNextResource;
		if (p->fType == SLIM_CSS_RESOURCE_STRING && TFixedString_EqualFS(fstr, p->fResource.fString)) {
			TFixedString_Delete(fstr);
			TCSSDict_UnlocateItem(&iself->fDict, res_pix);
			return p->fResource.fString;
		}
		TCSSDict_UnlocateItem(&iself->fDict, res_pix);
		res_pix = next;
	}	
	return (TFixedString)TCSSDict_NewResHandle(&iself->fDict, (slim_handle)fstr, SLIM_CSS_RESOURCE_STRING);
}

TURLString
TCSSParser_NewURLProcessEscape(TCSSParser *iself, slim_split_ss *in_ss)
{
	TURLString url;
	slim_int len, err, dummy;
	slim_char *str;
	slim_bool allocate;

	allocate = String_NewSSProcessEscape(in_ss, iself->fCharset, &str, &len);
	err = slim_www_make_html_url_nocdata(iself->fBaseURL, str, len,
		iself->fCharset, TBrowserPane_OriginalCharSet(iself->fDepot->fPane),
		&iself->fDepot->fPane->fClass->fBrowser->fURLSchemeInfoClass, &url, &dummy);

	if (allocate)
		slim_memory_free(str);
	if (err != SLIM_E_OK)
		return slim_nil;	/* Ugh!: */
	return (TURLString)TCSSDict_NewResHandle(&iself->fDict, (slim_handle)url, SLIM_CSS_RESOURCE_URL);
}

TFixedString
TCSSParser_NewClassIDProcessEscape(TCSSParser *iself, slim_split_ss *in_ss, slim_offlen *out_offlen)
{
	TFixedString fstr;
	slim_char *str, *s;
	slim_int len;
	slim_bool allocate;

	out_offlen->off = out_offlen->len = 0;
	allocate = String_NewSSProcessEscape(in_ss, iself->fCharset, &str, &len);
	if (iself->fDict.fToken == slim_nil) {
		iself->fDict.fToken = slim_vhandle_alloc( SLIM_MAX(SLIM_CSS_DICT_TOKEN_SIZE, len + 1) );
		if (iself->fDict.fToken == slim_nil)
			goto memory_error;
	} else if (slim_vhandle_size(iself->fDict.fToken) < iself->fDict.fTokenLen + len + 1) {
		if (!slim_vhandle_realloc(iself->fDict.fToken, iself->fDict.fTokenLen + SLIM_MAX(SLIM_CSS_DICT_TOKEN_SIZE, len + 1)))
			goto memory_error;
	}
	if (iself->fRecovery & SLIM_CSS_RECOVERY_SELCASE) {
		fstr = FixedString_NewSSLower(str, len);
	} else {
		fstr = FixedString_NewSS(str, len);
	}
	if (fstr != slim_nil) {
		fstr = (TFixedString)TCSSDict_NewResHandle(&iself->fDict, (slim_handle)fstr, SLIM_CSS_RESOURCE_STRING);
	}
	if (fstr == slim_nil)
		goto memory_error;
	out_offlen->off = iself->fDict.fTokenLen;
	out_offlen->len = len;
	s = slim_vhandle_locate(iself->fDict.fToken);
	slim_memcpy(s + iself->fDict.fTokenLen, str, len);
	s[iself->fDict.fTokenLen + len] = SLIM_C('\0');
	slim_vhandle_unlocate(iself->fDict.fToken);
	iself->fDict.fTokenLen += len + 1;
	if (allocate) {
		slim_memory_free(str);
	}
	return fstr;

memory_error:
	if (allocate) {
		slim_memory_free(str);
	}
	return slim_nil;
}

static slim_bool
TCSSParser_NewEscapedIdent(TCSSParser *iself, slim_split_ss *inout_ss)
{
	slim_char *str;
	slim_int len;
	slim_bool allocate;
	
	if (iself->fEscapedIdent) {
		TString_Unlock(iself->fEscapedIdent);
		TString_Delete(iself->fEscapedIdent);
	}
	allocate = String_NewSSProcessEscape(inout_ss, iself->fCharset, &str, &len);
	iself->fEscapedIdent = String_NewSS(str, len);
	if (allocate)
		slim_memory_free(str);
	if (iself->fEscapedIdent) {
		inout_ss->s = TString_Lock(iself->fEscapedIdent);
		inout_ss->len = TString_Length(iself->fEscapedIdent);
	} else {
		return slim_false;
	}
	return slim_true;
}

/*----------------------------------------------------------------------------------*/
/* Parse token 																		*/
/* 		function can access freely to iself->fSS									*/

slim_bool
TCSSParser_TokenSS(TCSSParser *iself, slim_char* in_token, slim_int in_len)
{
	if (slim_ss_prefix_ss(iself->fSS.s, iself->fSS.len, in_token, in_len)) {
		TCSSParser_ShiftN(iself, in_len);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TCSSParser_IgnoreCaseTokenSS(TCSSParser *iself, slim_char* in_token, slim_int in_len)
{
	if (slim_ss_iprefix_ss(iself->fSS.s, iself->fSS.len, in_token, in_len)) {
		TCSSParser_ShiftN(iself, in_len);
		return slim_true;
	}
	return slim_false;
}

void
TCSSParser_TokenSCDOCDC(TCSSParser *iself)
{
	while (TCSSParser_LexContinue(iself)) {
		TCSSParser_TokenSkipSpaces(iself);
		/*  CDO	"<!--"	*/
		if (TCSSParser_TokenSS(iself, SLIM_T("<!--"), 4))
			continue;
		/*	CDC	"-->"	*/
		if (TCSSParser_TokenSS(iself, SLIM_T("-->"), 3))
			continue;
		/*	CDATA open	"<![CDATA["	*/
		if (TCSSParser_TokenSS(iself, SLIM_T("<![CDATA["), 9))
			continue;
		/*	CDATA close	"]]>"	*/
		if (TCSSParser_TokenSS(iself, SLIM_T("]]>"), 3))
			continue;
		return;
	}
}

slim_bool
TCSSParser_TokenUndefIdent(TCSSParser *iself, slim_split_ss *out_ss)
{
	/*  ident  [-]?{nmstart}{nmchar}*	*/
	slim_split_ss prev_ss;
	slim_bool ok, escaped = slim_false;

	SLIM_ENTER(TCSSParser_TokenUndefIdent);

	prev_ss = iself->fSS;
	TCSSParser_StartSS(iself, out_ss);
	if (TCSSParser_LexNonI18NChar(iself) == SLIM_C('-')) {
		TCSSParser_Shift1(iself);
	}
	if (iself->fRecovery & SLIM_CSS_RECOVERY_NMSTART) {
		ok = TCSSParser_LexNmCharN(iself, 1, out_ss, &escaped);
	} else {
		ok = TCSSParser_LexNmStart(iself, out_ss, &escaped);
		if (ok)
			TCSSParser_LexNmCharN(iself, 0, out_ss, &escaped);
	}
	if (!ok) {
		/* recovery !!!, try to parse string as defined IDENT (such as "red" == red)*/
		iself->fSS = prev_ss;
		if (iself->fRecovery & SLIM_CSS_RECOVERY_QUOTEDIDENT)
			return TCSSParser_TokenString(iself, out_ss);
		else
			return slim_false;
	}
	TCSSParser_EndSS(iself, out_ss);
	if (escaped)
		return TCSSParser_NewEscapedIdent(iself, out_ss);
	return slim_true;
}

slim_bool
TCSSParser_TokenString(TCSSParser *iself, slim_split_ss *out_ss)
{
	/* STRING  		{string}												*/
	/* string		{string1}|{string2}										*/
	/* string1		\"([\t !#$%&(-~]|\\{nl}|\'|{nonascii}|{escape})*\"		*/
	/* string2		\'([\t !#$%&(-~]|\\{nl}|\"|{nonascii}|{escape})*\'		*/
	/* nl			\n|\r\n|\r|\f										   "*/
	slim_int quote, prev_c, read_len;
	TI18NChar one_ch;
	
	SLIM_ENTER(TCSSParser_TokenString);
	quote = TCSSParser_LexNonI18NChar(iself);
	if ((quote == SLIM_C('"')) || (quote == SLIM_C('\''))) {
		TCSSParser_Shift1(iself);
		TCSSParser_StartSS(iself, out_ss);
		prev_c = quote;
		while (CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch) > 0) {
			if (read_len > 1) {
				TCSSParser_ShiftN(iself, read_len);
				prev_c = 0;
			} else if ((one_ch.fChar[0] != quote) || (prev_c == SLIM_C('\\'))) {
				/* skip to non escaped quotation mark 		   */
				/* simplify above regurar expression for speed */
				/* escape character will be processed when create TString */
				TCSSParser_Shift1(iself);
				/* if prev_c == '\', next character is no meaning */
				prev_c = (prev_c == SLIM_C('\\')) ? 0  : one_ch.fChar[0];
			} else {
				/* find close quote */
				TCSSParser_EndSS(iself, out_ss);
				TCSSParser_Shift1(iself);
				return slim_true;
			}
		}
		TCSSParser_SetLexError(iself, SLIM_T("TokenString"), SLIM_T("Close quotation \" or ' is required"));
	}
	return slim_false;
}

#ifdef SLIM_CSS_SUPPORT_FONT_FACE
slim_bool
TCSSParser_TokenUnicodeRange(TCSSParser *iself)
{
	/* UNICODE-RANGE  U\+{range}|U\+{h}{1,6}-{h}{1,6} 											*/
	/* range		  \?{1,6}|{h}(\?{0,5}|{h}(\?{0,4}|{h}(\?{0,3}|{h}(\?{0,2}|{h}(\??|{h})))))	*/
	SLIM_ENTER(TCSSParser_TokenUnicodeRange);
	if (TCSSParser_TokenSS(iself, SLIM_T("U+"), 2)) {
		slim_int i = 0;
		while (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('?')))
			i++;
		if (i == 0) {
			if (TCSSParserUtil_LexHexes(&iself->fSS, 6, slim_nil)) {
				if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('-'))) {
					if (TCSSParserUtil_LexHexes(&iself->fSS, 6, slim_nil))
						return slim_true;
					TCSSParser_SetLexError(iself, SLIM_T("TokenUnicodeRange"),
								  SLIM_T("other {1,6} hex chars are required after '-'"));
					return slim_false;
				}
				/* only 1 urange */
				return slim_true;
			}
			TCSSParser_SetLexError(iself, SLIM_T("TokenUnicodeRange"), SLIM_T("{1,6} hex chars are required"));
			return slim_false;
		} else if (i < 6) {
			if (TCSSParserUtil_LexHexes(&iself->fSS, 6-i, slim_nil))
				return slim_true;
			TCSSParser_SetLexError(iself, SLIM_T("TokenUnicodeRange"), SLIM_T("{1,6} hex chars are required"));
			return slim_false;
		}
		/* syntax error, mark as error, try to continue parsing */
		TCSSParser_SetLexError(iself, SLIM_T("TokenUnicodeRange"), SLIM_T("? length invalid"));
	}
	return slim_false;
}
#endif

/* This function will back track, when find it as not specified at keyword type.				*/
/* Because parser has to try to find several kind of at keywords in same grammatical context.	*/
slim_bool
TCSSParser_TokenAtKeyword(TCSSParser *iself, TCSSAtKeywordInfo *in_keyword)
{
	/*  ATKEYWORD  @{ident} */
	slim_split_ss ss;
	
	SLIM_ENTER(TCSSParser_TokenAtKeyword);
	ss = iself->fSS;
	if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('@')) && (TCSSParser_TokenAtKeywordInfo(iself) == in_keyword))
		return slim_true;
	/* back track */
	iself->fSS = ss;
	return slim_false;
}

slim_bool
TCSSParser_TokenImportantX(TCSSParser *iself, slim_bool in_checkonly)
{
	slim_split_ss ss;
	slim_bool important;

	/*  IMPORTANT_SYM	"!{w}important"	 */
	SLIM_ENTER(TCSSParser_TokenImportant);
	ss = iself->fSS;
	important = slim_false;
	if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('!'))) {
		TCSSParser_LexSpaces(iself);
		if (TCSSParser_IgnoreCaseTokenSS(iself, SLIM_T("important"), 9))
			important = slim_true;
		if (!important)
			TCSSParser_SetLexError(iself, SLIM_T("TokenImportant"), SLIM_T("no \"important\" after '!'"));
	}

	if (in_checkonly) {
		/* rewind */
		iself->fSS = ss;
		return important;
	}

	return important;
}

slim_bool
TCSSParser_TokenNum(TCSSParser *iself, slim_int *out_type, slim_int *out_num_int)
{
	/* NUMBER  		{num}			*/
	slim_int nextchar, num_int;
	slim_decimal_fixed_point num_fp;
	slim_split_ss ss;
	slim_bool need_rewind = slim_false;
	
	SLIM_INT_UNINITIALIZE(nextchar);
	SLIM_ENTER(TCSSParser_TokenNum);
	
	if (!TCSSParser_LexNum(iself, out_type, &num_int, &num_fp))
		return slim_false;
	
	*out_num_int = num_int;
	
	ss = iself->fSS;
	if (iself->fRecovery & SLIM_CSS_RECOVERY_SPACEUNIT) {
		TCSSParser_TokenSkipSpaces(iself);
		if (iself->fSS.s != ss.s)
			need_rewind = slim_true;
	}
	
	if (!TCSSParser_LexContinueChar(iself, nextchar) || !slim_isalpha(nextchar)) {
		if (need_rewind)
			iself->fSS = ss;
		/* no dimension */
		return slim_true;
	}
	
	return slim_false;
}

slim_bool
TCSSParser_TokenDimNumPct(TCSSParser *iself, slim_int *out_type,
	slim_int *out_num_int, slim_decimal_fixed_point *out_num_fp, slim_int *out_dim)
{
	/* DIMEN	  	{num}{ident}	*/
	/* NUMBER  		{num}			*/
	/* PERCENTAGE	{num}%			*/
	TCSSDimensionInfo *dim_info;
	slim_int nextchar, type, num_int;
	slim_decimal_fixed_point num_fp;
	slim_split_ss ss;
	slim_bool need_rewind = slim_false;

	SLIM_INT_UNINITIALIZE(nextchar);
	SLIM_ENTER(TCSSParser_TokenNum);

	/*
		*out_type							*out_num_int	*out_num_fp
		SLIM_CSS_VALUE_TYPE_PERCENTAGE		-				set
		SLIM_CSS_VALUE_TYPE_INTEGER			set				set
		SLIM_CSS_VALUE_TYPE_NUMBER			set				set
		SLIM_CSS_VALUE_TYPE_LENGTH
			*out_dim	SLIM_TKID_CSSDM_px	set				-
			*out_dim	SLIM_TKID_CSSDM_pt	-				set
			*out_dim	SLIM_TKID_CSSDM_in	-				set
			*out_dim	SLIM_TKID_CSSDM_pc	-				set
			*out_dim	SLIM_TKID_CSSDM_cm	-				set
			*out_dim	SLIM_TKID_CSSDM_mm	-				set
			*out_dim	SLIM_TKID_CSSDM_em	-				set
			*out_dim	SLIM_TKID_CSSDM_ex	-				set
		SLIM_CSS_VALUE_TYPE_ANGLE			-				set
		SLIM_CSS_VALUE_TYPE_TIME			-				set
		SLIM_CSS_VALUE_TYPE_FREQUENCY		-				set
	*/

	if (!TCSSParser_LexNum(iself, out_type, &num_int, &num_fp))
		return slim_false;

	/* for safety */
	*out_num_int = 0;
	*out_num_fp = 0;

	ss = iself->fSS;
	if (iself->fRecovery & SLIM_CSS_RECOVERY_SPACEUNIT) {
		TCSSParser_TokenSkipSpaces(iself);
		if (iself->fSS.s != ss.s)
			need_rewind = slim_true;
	}

	/* out_type is already set to NUMBER or INTEGER */
	if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('%'))) {
		/* PERCENTAGE */
		*out_type = SLIM_CSS_VALUE_TYPE_PERCENTAGE;
		*out_num_fp = num_fp;
		return slim_true;
	}
	if (!TCSSParser_LexContinueChar(iself, nextchar) || !slim_isalpha(nextchar)) {
		if (need_rewind)
			iself->fSS = ss;
		/* no dimension, default dimension is px */
		*out_num_int = num_int;
		*out_num_fp = num_fp;
		*out_dim = SLIM_TKID_CSSDM_px;
		return slim_true;
	}

	/* DIMENSION */
	dim_info = TCSSParser_TokenDimensionInfo(iself);
	if (dim_info == slim_nil) {
		if (need_rewind) {
			iself->fSS = ss;
			/* no dimension, default dimension is px */
			*out_num_int = num_int;
			*out_num_fp = num_fp;
			*out_dim = SLIM_TKID_CSSDM_px;
			return slim_true;
		}
		/* unknown dimension, skip thie rule */
		return slim_false;
	}

	if (iself->fClass->fDisableDimensions[dim_info->fBase.fID]) {
		type = SLIM_CSS_SPECIFICITY_TYPE(iself->fCurSpecificity);
		if (type == SLIM_CSS_STYLE_TYPE_AUTHOR || type == SLIM_CSS_STYLE_TYPE_STYLEATTR)
			return slim_false;
	}

	*out_type = dim_info->fValueType;

	switch (dim_info->fBase.fID) {
	case SLIM_TKID_CSSDM_px:
		*out_num_int = num_int;
		*out_dim = SLIM_TKID_CSSDM_px;
		break;

	/* length (except px) is normalized to pt */
	case SLIM_TKID_CSSDM_pt:
		*out_num_fp = num_fp;
		*out_dim = SLIM_TKID_CSSDM_pt;
		break;
	case SLIM_TKID_CSSDM_in:	/* 1in = 72pt */
		/* num_fp * 72 with overflow check */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 72, 1);
		*out_dim = SLIM_TKID_CSSDM_pt;
		break;
	case SLIM_TKID_CSSDM_pc:	/* 1pc = 1/6in = 12pt */
		/* num_fp * 12 with overflow check */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 12, 1);
		*out_dim = SLIM_TKID_CSSDM_pt;
		break;
	case SLIM_TKID_CSSDM_cm:	/* 1in = 2.54cm -> 1cm = 7200/254pt */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 7200, 254);
		*out_dim = SLIM_TKID_CSSDM_pt;
		break;
	case SLIM_TKID_CSSDM_mm:	/* 1in = 25.4mm -> 1mm = 720/254pt */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 720, 254);
		*out_dim = SLIM_TKID_CSSDM_pt;
		break;
	
	/* angle is normalized to deg */
	case SLIM_TKID_CSSDM_rad:	/* 1 rad = 57.30 deg */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 573, 10);
		*out_dim = SLIM_TKID_CSSDM_deg;
		break;
	case SLIM_TKID_CSSDM_grad:	/* 100 grad = 90 deg */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 9, 10);
		*out_dim = SLIM_TKID_CSSDM_deg;
		break;

	/* time is normalized to msec */
	case SLIM_TKID_CSSDM_s:		/* 1 s = 1000 ms */
		/* num_fp * 1000 with overflow check */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 1000, 1);
		*out_dim = SLIM_TKID_CSSDM_ms;
		break;

	/* frequence is normalized to Hz */
	case SLIM_TKID_CSSDM_kHz:	/* 1 kHz = 1000 Hz */
		/* num_fp * 1000 with overflow check */
		*out_num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 1000, 1);
		*out_dim = SLIM_TKID_CSSDM_Hz;
		break;

	default:
		*out_num_fp = num_fp;
		*out_dim = dim_info->fBase.fID;
		break;
	}
	return slim_true;
}

slim_bool
TCSSParser_TokenHexcolor(TCSSParser *iself, slim_bool in_use_ss, slim_split_ss *out_ss, TStyleTuple_Scalar *inout_scalar)
{
	slim_split_ss *ss;
	slim_int num, len, r, g, b;
	slim_byte flag;
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	slim_int a = SLIM_COLOR_ALPHA_OPAQUE;
	slim_byte alpha = slim_false;
#endif

	SLIM_ENTER(TCSSParser_TokenHexcolor);

	if (in_use_ss)
		ss = out_ss;
	else
		ss = &iself->fSS;
	if (ss->len <= 0)
		return slim_false;
	if (ss->s[0] == SLIM_C('#')) {
		SLIM_SS_INC(ss->s, ss->len);
	} else if (!(iself->fRecovery & SLIM_CSS_RECOVERY_HEXCOLOR)) {
		return slim_false;
	}

	len = TCSSParserUtil_LexHexes(ss, ss->len, &num);
	if (in_use_ss && ss->len > 0)
		return slim_false;	/* token string has characters other than [0-9A-F?] (5px, 240x160, etc.) */
	switch (len) {
		
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	case 8: 	
		alpha =  slim_true;
		a = (num >> 24) & 0xff;
		r = (num >> 16) & 0xff;
		g = (num >>  8) & 0xff;
		b = (num)		& 0xff;
		flag = SLIM_STYLE_COLOR_HEX;
		break;
#endif
	default:
		if (!(iself->fRecovery & SLIM_CSS_RECOVERY_HEXCOLOR))
			return slim_false;
		/* fall through; treat as 6 hex characters */
	case 6:
		r = (num >> 16) & 0xff;
		g = (num >> 8) & 0xff;
		b = (num) & 0xff;
		flag = SLIM_STYLE_COLOR_HEX;
		break;
		
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	case 4:
		/* each byte is doubled  #argb -> #aarrggbb */
		alpha =  slim_true;
		a = ((num & 0xf000) >> 12) | ((num & 0xf000) >> 16);
		r = ((num & 0x0f00) >>	4) | ((num & 0x0f00) >>  8);
		g =  (num & 0x00f0) 	   | ((num & 0x00f0) >>  4);
		b =  (num & 0x000f) 	   | ((num & 0x000f) <<  4);
		flag = SLIM_STYLE_COLOR_SMALLHEX;
		break;
#endif

	case 3:
		/* each byte is doubled  #abc -> #aabbcc */
		r = ((num & 0xf00) >> 4) | ((num & 0xf00) >> 8);
		g = (num & 0xf0) | ((num & 0xf0) >> 4);
		b = (num & 0xf) | ((num & 0xf) << 4);
		flag = SLIM_STYLE_COLOR_SMALLHEX;
		break;
	case 0:
		return slim_false;
	}
	inout_scalar->fType = SLIM_STYLE_TUPLE_COLOR;
	inout_scalar->fFlag = flag;
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	inout_scalar->u.Color = SLIM_COLOR_ARGB(a, r, g, b);	
#else
	inout_scalar->u.Color = SLIM_COLOR_RGB(r, g, b);
#endif
	
	return slim_true;
}

slim_bool
TCSSParser_TokenURI(TCSSParser *iself, slim_split_ss *out_ss)
{
	/*  URI	"url("{w}{string}{w}")"				*/
	/*  URI	"url("{w}{url}{w}")"				*/
	/*  url	([!#$%&*-~]|{nonascii}|{escape})*	*/
	slim_int prev_c, read_len;
	TI18NChar one_ch;
	
	SLIM_ENTER(TCSSParser_TokenURI);
	/* in W3C specification url is case sensitive, but rescue */
	if (TCSSParser_IgnoreCaseTokenSS(iself, SLIM_T("url"), 3)) {
		if (!TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('(')))
			return slim_false;
		TCSSParser_LexSpaces(iself);
		TCSSParser_StartSS(iself, out_ss);
		if (TCSSParser_TokenString(iself, out_ss)) {
			TCSSParser_LexSpaces(iself);
			if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C(')')))
				return slim_true;
		} else {
			prev_c = SLIM_C('(');
			while (CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch) > 0) {
				if (read_len > 1) {
					TCSSParser_ShiftN(iself, read_len);
					prev_c = 0;
				} else if ((one_ch.fChar[0] != SLIM_C(')')) || (prev_c == SLIM_C('\\'))) {
					/* skip to non escaped ')'			 		   */
					/* simplify above regurar expression for speed */
					/* escape character will be processed when create TString */
					TCSSParser_Shift1(iself);
					/* if prev_c == '\', next character is no meaning */
					prev_c = (prev_c == SLIM_C('\\')) ? 0  : one_ch.fChar[0];
				} else {
					/* find close paren */
					TCSSParser_EndSS(iself, out_ss);
					/* remove trailing whites */
					slim_ss_zapwhite(&out_ss->s, &out_ss->len);
					TCSSParser_Shift1(iself);
					return slim_true;
				}
			}
		}
		TCSSParser_SetLexError(iself, SLIM_T("TokenURL"), SLIM_T("URI string shold be closed by ')'"));
	}
	return slim_false;
}

slim_bool
TCSSParser_TokenHash(TCSSParser *iself, slim_split_ss *out_ss)
{
	/* HASH  "#"{name} 	*/
	/* name	{nmchar}+	*/
	slim_bool ok, escaped = slim_false;

	SLIM_ENTER(TCSSParser_TokenHash);

	if (TCSSParser_LexCheckAndShiftI18NChar(iself, SLIM_C('#'))) {
		/*
			HASH is defined as "#"{name}, but NF uses another definition "#"{ident}
			because of the following description.

			WD-CSS21-20061106  4.1.3 Characters and case
			In CSS, identifiers (including element names, classes, and IDs in selectors) can 
			contain only the characters [a-z0-9] and ISO 10646 characters U+00A1 and higher, 
			plus the hyphen (-) and the underscore (_); they cannot start with a digit, 
			or a hyphen followed by a digit.
		*/
		
		TCSSParser_StartSS(iself, out_ss);
        if (TCSSParser_LexNonI18NChar(iself) == SLIM_C('-')) {
            TCSSParser_Shift1(iself);
        }
		if (iself->fRecovery & SLIM_CSS_RECOVERY_NMSTART) {
			ok = TCSSParser_LexNmCharN(iself, 1, out_ss, &escaped);
		} else {
			ok = TCSSParser_LexNmStart(iself, out_ss, &escaped);
			if (ok)
				TCSSParser_LexNmCharN(iself, 0, out_ss, &escaped);
		}
		if (ok) {
			TCSSParser_EndSS(iself, out_ss);
			if (escaped)
				return TCSSParser_NewEscapedIdent(iself, out_ss);
			return slim_true;
		}
		TCSSParser_SetLexError(iself, SLIM_T("TokenHash"), SLIM_T("nmchar is required"));
	}
	return slim_false;
}

TToken *
TCSSParser_TokenDefIdent(TCSSParser *iself, slim_int in_type)
{
	slim_split_ss ss;
	TToken *result;

	SLIM_ENTER(TCSSParser_TokenDefIdent);
	
	if (!TCSSParser_TokenUndefIdent(iself, &ss))
		return SLIM_CSS_NO_TOKEN;

	switch (in_type) {
	case SLIM_CSS_TOKEN_CP:		/* property									*/
		result = (TToken *)CSSPropInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CPD:	/* property pseudo class or pseudo element	*/
		result = (TToken *)CSSPseudoInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CPS:	/* property symbol value					*/
		result = (TToken *)CSSSymValInfo_FindSS(ss.s, ss.len);
		if (!result || !(((TCSSSymValInfo*)result)->fSymType & SLIM_CSS_SYM_TYPE_PROP))
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CAK:	/* at keyword								*/
		result = (TToken *)CSSAtKeywordInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CDM:	/* dimension								*/
		result = (TToken *)CSSDimensionInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CMT:	/* media type								*/
		result = (TToken *)CSSMediaTypeInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CPF:	/* property function value 					*/
		result = (TToken *)CSSFuncInfo_FindSS(ss.s, ss.len);
		if (!result || !(((TCSSFuncInfo*)result)->fFuncType & SLIM_CSS_FUNC_TYPE_PROP))
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CSC:	/* property system color symbol value 		*/
		result = (TToken *)CSSSysColorInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_HC:		/* property html color symbol value			*/
		result = (TToken *)HTMLColorInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_HE:		/* selectors = (HE : html emements)			*/
		result = (TToken *)TxxMLSchemaStore_FindElementBySS(
			&TPageDepot_Browser(iself->fDepot)->fSchemaStore, ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CD:		/* description								*/
		result = (TToken *)CSSDescriptorInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CDS: 	/* description symbol value					*/
		result = (TToken *)CSSSymValInfo_FindSS(ss.s, ss.len);
		if (!result || !(((TCSSSymValInfo*)result)->fSymType & SLIM_CSS_SYM_TYPE_DESC))
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CDF:	/* description function value	 			*/
		result = (TToken *)CSSFuncInfo_FindSS(ss.s, ss.len);
		if (!result || !(((TCSSFuncInfo*)result)->fFuncType & SLIM_CSS_FUNC_TYPE_DESC))
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CK:	/* keyword	 									*/
		result = (TToken *)CSSKeywordInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	case SLIM_CSS_TOKEN_CMF:	/* media feature	 									*/
		result = (TToken *)CSSMediaFeatureInfo_FindSS(ss.s, ss.len);
		if (!result)
			return slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
	return result;
}
