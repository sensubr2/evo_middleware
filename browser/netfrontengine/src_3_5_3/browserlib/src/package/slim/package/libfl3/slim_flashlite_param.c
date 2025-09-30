/*
	slim_npp_flashlite.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwww.h>
#include <slim/www/nsplugin.h>
#include <slim/www/npglue.h>

#include <slim/package/fl3/flapi.h>
#include <slim/package/fl3/slimfl.h>

#ifdef SLIM_CONFIG_USE_FLASHLITE


#define PARSING_PARAMS	0x10000000
#define PRIORITY_HEAD	0x00000001


static slim_short
FlashLite_GetLoop(slim_char *in_value)
{
	if ((!slim_strcmp_nocase(in_value, SLIM_T("on"))) ||
		 (!slim_strcmp_nocase(in_value, SLIM_T("true")))) {
		return SLIM_FLASHLITE_LOOP_ON;
	}  else if ((!slim_strcmp_nocase(in_value, SLIM_T("off"))) ||
		(!slim_strcmp_nocase(in_value, SLIM_T("false")))) {
		return SLIM_FLASHLITE_LOOP_OFF;
	} else {
		return SLIM_FLASHLITE_LOOP_DEFAULT;
	}
}

static slim_bool
FlashLite_ParseLoop(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("loop")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_LOOP) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetLoop(in_pdata, FlashLite_GetLoop(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_LOOP);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_LOOP)) {
				return slim_true;
			}
			PData_SetLoop(in_pdata, FlashLite_GetLoop(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_LOOP);
		}
		return slim_true;
	}
	return slim_false;
}


static slim_short
FlashLite_GetQuality(slim_char *in_value)
{
	if (!slim_strcmp_nocase(in_value, SLIM_T("high")) || !slim_strcmp_nocase(in_value, SLIM_T("best"))) {
		return SLIM_FLASHLITE_QUALITY_HIGH;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("medium")) || !slim_strcmp_nocase(in_value, SLIM_T("autohigh")) ||
		!slim_strcmp_nocase(in_value, SLIM_T("autolow"))) {
		return SLIM_FLASHLITE_QUALITY_MEDIUM;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("low"))) {
		return SLIM_FLASHLITE_QUALITY_LOW;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("medium"))) {
		return SLIM_FLASHLITE_QUALITY_MEDIUM;
	} else {
		return SLIM_FLASHLITE_QUALITY_DEFAULT;
	}
}

static slim_bool
FlashLite_ParseQuality(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("quality")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_QUALITY) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetQuality(in_pdata, FlashLite_GetQuality(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_QUALITY);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_QUALITY)) {
				return slim_true;
			}
			PData_SetQuality(in_pdata, FlashLite_GetQuality(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_QUALITY);
		}
		return slim_true;
	}
	return slim_false;
}


static slim_bool
FlashLite_GetBgColor(slim_char *in_value, TColor *out_bgcolor)
{
	slim_int length, i;

	if (!in_value) {
		SLIM_ASSERT(in_value);
		return slim_false;
	}
	if (!out_bgcolor) {
		SLIM_ASSERT(out_bgcolor);
		return slim_false;
	}
#ifdef SLIM_FLASHLITE_CONFIG_INVALID_BGCOLOR_NOHASH
	if (in_value[0] != SLIM_C('#')) {
		return slim_false;
	}
	length = slim_strlen(in_value);
	SLIM_SS_INC(in_value, length);	/* skip '#' */
#else
	length = slim_strlen(in_value);	
	if (in_value[0] == SLIM_C('#')) {
		SLIM_SS_INC(in_value, length);	/* skip '#' */
	}
#endif /* SLIM_FLASHILITE_CONFIG_INIVALID_BGCOLOR_NOHASH*/

	if (length != 6) {
		return slim_false;
	}
	for(i = 0; i < length; i++) {
		if (!(slim_ishex(in_value[i]))) {
			return slim_false;
		}
	}

	*out_bgcolor = (TColor)slim_ss_strtoui(in_value, length, slim_nil, slim_nil, 16);
	return slim_true;
}


static slim_bool
FlashLite_ParseBgColor(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	THTMLColorInfo*		colorinfo;
	TColor				bgcolor;

	if (!(slim_strcmp_nocase(in_argn, SLIM_T("bgcolor")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_BGCOLOR) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			colorinfo = HTMLColorInfo_FindSS((slim_char*)in_argv, slim_strlen((slim_char*)in_argv));
			if (colorinfo) {
				bgcolor = colorinfo->fColor;
				PData_SetBgColor(in_pdata, bgcolor);
				PData_SetParamParsed(in_pdata, PARAM_PARSED_BGCOLOR);
			} else {
				if (FlashLite_GetBgColor((slim_char*)in_argv, &bgcolor)) {
					PData_SetBgColor(in_pdata, bgcolor);
					PData_SetParamParsed(in_pdata, PARAM_PARSED_BGCOLOR);
				}
			}
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_BGCOLOR)) {
				return slim_true;
			}
			colorinfo = HTMLColorInfo_FindSS((slim_char*)in_argv, slim_strlen((slim_char*)in_argv));
			if (colorinfo) {
				bgcolor = colorinfo->fColor;
				PData_SetBgColor(in_pdata, bgcolor);
				PData_SetAttrParsed(in_pdata, PARAM_PARSED_BGCOLOR);
			} else {
				if (FlashLite_GetBgColor((slim_char*)in_argv, &bgcolor)) {
					PData_SetBgColor(in_pdata, bgcolor);
					PData_SetAttrParsed(in_pdata, PARAM_PARSED_BGCOLOR);
				}
			}
		}
		return slim_true;
	}
	return slim_false;
}


static slim_int
FlashLite_GetScale(slim_char *in_value)
{
	if (!slim_strcmp_nocase(in_value, SLIM_T("noborder"))) {
		return FLASHLITE_PARAM_SCALE_NOBORDER;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("exactfit"))) {
		return FLASHLITE_PARAM_SCALE_EXACTFIT;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("noscale"))) {
		return FLASHLITE_PARAM_SCALE_NOSCALE;
	} else {
		return FLASHLITE_PARAM_SCALE_SHOWALL;
	}
}

static slim_bool
FlashLite_ParseScale(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("scale")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_SCALE) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetScale(in_pdata, FlashLite_GetScale(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_SCALE);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_SCALE)) {
				return slim_true;
			}
			PData_SetScale(in_pdata, FlashLite_GetScale(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_SCALE);
		}
		return slim_true;
	}
	return slim_false;
}


static slim_int
FlashLite_GetAlign(slim_char *in_value)
{
	slim_int mode = 0;
	slim_char *p, c;

	p = in_value;

	while ((c = *p++) != 0) {
		if (c >= 'a') {
			c -= 0x20;
		}
		if (c == SLIM_C('L')) {
			mode |= FLASHLITE_PARAM_ALIGN_L;
		}
		if (c == SLIM_C('T')) {
			mode |= FLASHLITE_PARAM_ALIGN_T;
		}
		if (c == SLIM_C('R')) {
			mode |= FLASHLITE_PARAM_ALIGN_R;
		}
		if (c == SLIM_C('B')) {
			mode |= FLASHLITE_PARAM_ALIGN_B;
		}	
	}
	return mode;
}

static slim_bool
FlashLite_ParseSAlign(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("salign")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_SALIGN) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetAlign(in_pdata, FlashLite_GetAlign(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_SALIGN);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_SALIGN)) {
				return slim_true;
			}
			PData_SetAlign(in_pdata, FlashLite_GetAlign(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_SALIGN);
		}
		return slim_true;
	}
	return slim_false;
}


static slim_bool
FlashLite_ParseBase(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	TString url;
	slim_int len;
	slim_char *p;
	slim_bool add_slash = slim_true;

	/* OBJECT or EMBED only */
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("base")))) {
		if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_BASE)) {
			return slim_true;
		}
		if (!in_argv) {
			return slim_true;
		}
		len = slim_strlen(in_argv);
		if (len > 0) {
			p = in_argv;
			while (*p) {
				if (*p == SLIM_C('?')) {
					add_slash = slim_false;
					break;
				}
				p++;
			}

			if (add_slash) {
				p = &in_argv[len -1];
				for (;;) {
					if (*p == SLIM_C('/')) {
						break;
					}
					if (*p == SLIM_C('.')) {
						add_slash = slim_false;
						break;
					}
					if (p == in_argv) {
						break;
					}
					p--;
				}
			}

			url = String_NewCS(in_argv);
			if (!url) {
				return slim_true;
			}
			if (add_slash && in_argv[len - 1] != SLIM_C('/')) {
				if (!TString_AppendCS(url, SLIM_T("/"))) {
					TString_Delete(url);
					return slim_true;
				}
			}
			PData_SetBase(in_pdata, url);
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_BASE);
		}
		return slim_true;
	}
	return slim_false;
}


static slim_int
FlashLite_GetScriptAccess(slim_char *in_value)
{
	if (!(slim_strcmp_nocase(in_value, SLIM_T("always")))) {
		return FLASHLITE_PARAM_SCRIPTACCESS_ALWAYS;
	} else if (!(slim_strcmp_nocase(in_value, SLIM_T("never")))) {
		return FLASHLITE_PARAM_SCRIPTACCESS_NEVER;
	} else {
		return FLASHLITE_PARAM_SCRIPTACCESS_SAMEDOMAIN;
	}
}

static slim_bool
FlashLite_ParseScriptAccess(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("allowscriptaccess")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_SCRIPTACCESS) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetScriptAccess(in_pdata, FlashLite_GetScriptAccess(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_SCRIPTACCESS);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_SCRIPTACCESS)) {
				return slim_true;
			}
			PData_SetScriptAccess(in_pdata, FlashLite_GetScriptAccess(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_SCRIPTACCESS);
		}
		return slim_true;
	}
	return slim_false;
}


static TString
FlashLite_GetFlashVars(slim_char *in_value)
{
	TString vars = slim_nil;

	if (in_value && slim_strlen(in_value) > 0) {
		vars = String_NewCS(in_value);
		if (!vars) {
			return slim_nil;
		}
	}
	return vars;
}

static slim_bool
FlashLite_ParseFlashVars(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("flashvars")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_FLASHVARS) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetFlashVars(in_pdata, FlashLite_GetFlashVars(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_FLASHVARS);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_FLASHVARS)) {
				return slim_true;
			}
			PData_SetFlashVars(in_pdata, FlashLite_GetFlashVars(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_FLASHVARS);
		}
		return slim_true;
	}
	return slim_false;
}


static slim_bool
FlashLite_ParseSrc(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	/* EMBED only */
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("src")))) {
		if (!(in_flag & PARSING_PARAMS)) {
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_SRC);
			return slim_true;
		}
		return slim_true;
	}
	return slim_false;
}


static slim_bool
FlashLite_ParseMovie(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	TString src;

	/* PARAM only */
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("movie")))) {
		if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_SRC)) {
			return slim_true;
		}
		if (PData_IsParamParsed(in_pdata, PARAM_PARSED_MOVIE) && (in_flag & PRIORITY_HEAD)) {
			return slim_true;
		}
		if (in_argv && slim_strlen(in_argv) > 0) {
			if (PData_SourceSWF(in_pdata)) {
				TString_Delete(PData_SourceSWF(in_pdata));
			}
			src = String_NewCS(in_argv);
			if (src) {
				PData_SetSourceSWF(in_pdata, src);
				PData_SetParamParsed(in_pdata, PARAM_PARSED_MOVIE);
			}
		}
		return slim_true;
	}
	return slim_false;
}


static slim_bool
FlashLite_ParseId(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	TString id;

	/* OBJECT or EMBED only */
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("id")))) {
		if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_ID) || PData_IsAttrParsed(in_pdata, PARAM_PARSED_NAME)) {
			return slim_true;
		}
		if (in_argv && slim_strlen(in_argv) > 0) {
			id = String_NewCS(in_argv);
			if (id) {
				PData_SetObjectId(in_pdata, id);
				PData_SetAttrParsed(in_pdata, PARAM_PARSED_ID);
			}
		}
		return slim_true;
	}
	return slim_false;
}


static slim_bool
FlashLite_ParseName(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	TString name;

	/* OBJECT or EMBED only */

	 if (!(slim_strcmp_nocase(in_argn, SLIM_T("name")))) {
		if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_NAME) || PData_IsAttrParsed(in_pdata, PARAM_PARSED_ID)) {
			return slim_true;
		}
		if (in_argv && slim_strlen(in_argv) > 0) {
			name = String_NewCS(in_argv);
			if (name) {
				PData_SetObjectId(in_pdata, name);
				PData_SetAttrParsed(in_pdata, PARAM_PARSED_NAME);
			}
		}
		return slim_true;
	}
	return slim_false;
}


static slim_int
FlashLite_GetWMode(slim_char *in_value)
{
	if (!slim_strcmp_nocase(in_value, SLIM_T("transparent"))) {
		return FLASHLITE_PARAM_WMODE_TRANSPARENT;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("window"))) {
		return FLASHLITE_PARAM_WMODE_WINDOW;
	}else {
		return FLASHLITE_PARAM_WMODE_OPAQUE;
	}
}

static slim_bool
FlashLite_ParseWMode(TFlashLitePData *in_pdata, slim_char *in_argn, slim_char *in_argv, slim_int in_flag)
{
	if (!(slim_strcmp_nocase(in_argn, SLIM_T("wmode")))) {
		if (in_flag & PARSING_PARAMS) {
			if (PData_IsParamParsed(in_pdata, PARAM_PARSED_WMODE) && (in_flag & PRIORITY_HEAD)) {
				return slim_true;
			}
			PData_SetWMode(in_pdata, FlashLite_GetWMode(in_argv));
			PData_SetParamParsed(in_pdata, PARAM_PARSED_WMODE);
		} else {
			if (PData_IsAttrParsed(in_pdata, PARAM_PARSED_WMODE)) {
				return slim_true;
			}
			PData_SetWMode(in_pdata, FlashLite_GetWMode(in_argv));
			PData_SetAttrParsed(in_pdata, PARAM_PARSED_WMODE);
		}
		return slim_true;
	}
	return slim_false;
}


void
FlashLite_ParseParams(NPP instance, int16 argc, char* argn[], char* argv[])
{
	TFlashLiteClass *flclass;
	TFlashLitePData *pdata;
	slim_int		i;
	slim_int		flag = 0;
	slim_word		param_flag, attr_flag;

	SLIM_ASSERT(instance);

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	pdata = NPP2PData(instance);

	if (flclass->fPref.fParamPriority == SLIM_FLASHLITE_PARAM_PRIORITY_HEAD) {
		flag |= PRIORITY_HEAD;
	}

	for (i = 0; i < argc; i++) {
		if (!slim_strcmp_nocase((slim_char *)argn[i], SLIM_T("param")) && argv[i] == NULL) {
			flag |= PARSING_PARAMS;
			continue;
		}
		
		if (flag & PARSING_PARAMS) {
			param_flag = flclass->fPref.fParameterFlag;
			/* PARAM tag */
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_LOOP) &&
				FlashLite_ParseLoop(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_QUALITY) &&
				FlashLite_ParseQuality(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_BGCOLOR) &&
				FlashLite_ParseBgColor(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_SCALE) &&
				FlashLite_ParseScale(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_SALIGN) &&
				FlashLite_ParseSAlign(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_BASE) &&
				FlashLite_ParseBase(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_SCRIPTACCESS) &&
				FlashLite_ParseScriptAccess(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_FLASHVARS) &&
				FlashLite_ParseFlashVars(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_SRC) &&
				FlashLite_ParseSrc(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_MOVIE) &&
				FlashLite_ParseMovie(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((param_flag & SLIM_FLASHLITE_PARAM_ENABLE_WMODE) &&
				FlashLite_ParseWMode(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
		} else {
			attr_flag = flclass->fPref.fAttributeFlag;
			/* OBJECT or EMBED tag */
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_LOOP) &&
				FlashLite_ParseLoop(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_QUALITY) &&
				FlashLite_ParseQuality(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_BGCOLOR) &&
				FlashLite_ParseBgColor(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_SCALE) &&
				FlashLite_ParseScale(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_SALIGN) &&
				FlashLite_ParseSAlign(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_BASE) &&
				FlashLite_ParseBase(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_SCRIPTACCESS) &&
				FlashLite_ParseScriptAccess(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_FLASHVARS) &&
				FlashLite_ParseFlashVars(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_SRC) &&
				FlashLite_ParseSrc(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_ID) &&
				FlashLite_ParseId(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_NAME) &&
				FlashLite_ParseName(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
			if ((attr_flag & SLIM_FLASHLITE_PARAM_ENABLE_WMODE) &&
				FlashLite_ParseWMode(pdata, (slim_char *)argn[i], (slim_char *)argv[i], flag)) {
				continue;
			}
		}
	}
}

void
FlashLite_SetParams(NPP instance)
{
	TFlashLitePData *pdata;
	pdata = NPP2PData(instance);

	TFlashLitePlugin_FISetLooping(instance, PData_Loop(pdata));
	if (PData_IsParamParsed(pdata, PARAM_PARSED_BGCOLOR) || PData_IsAttrParsed(pdata, PARAM_PARSED_BGCOLOR)) {
		TFlashLitePlugin_FISetBackgroundColor(instance, PData_BgColor(pdata));
	}
	TFlashLitePlugin_FISetQuality(instance, (slim_short)NPP_Quality(instance));
	if (PData_IsParamParsed(pdata, PARAM_PARSED_SCRIPTACCESS) || PData_IsAttrParsed(pdata, PARAM_PARSED_SCRIPTACCESS)) {
		TFlashLitePlugin_FISetScriptAccess(instance, PData_ScriptAccess(pdata));
	}
	if (PData_IsParamParsed(pdata, PARAM_PARSED_FLASHVARS) || PData_IsAttrParsed(pdata, PARAM_PARSED_FLASHVARS)) {
		TFlashLitePlugin_FISetFlashVars(instance, PData_FlashVars(pdata));
	}
	if (PData_IsParamParsed(pdata, PARAM_PARSED_SCALE) || PData_IsAttrParsed(pdata, PARAM_PARSED_SCALE)) {
		TFlashLitePlugin_FISetScaleMode(instance, PData_Scale(pdata));
	}
	if (PData_IsParamParsed(pdata, PARAM_PARSED_SALIGN) || PData_IsAttrParsed(pdata, PARAM_PARSED_SALIGN)) {
		TFlashLitePlugin_FISetAlignMode(instance, PData_Align(pdata));
	}
}


#endif	/* SLIM_CONFIG_USE_FLASHLITE */
