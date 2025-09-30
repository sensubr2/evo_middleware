/*
	slim_util_plugin.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/cehtml/utilplugin.h>

SLIM_API TString 
NFPlugin_MakeCallBackString(TString in_function_str)
{
	TString str;
	TStringFormatCookie cookie;
	slim_bool b;
	slim_char *tmp, *name;
	slim_int tmp_len, name_len;

	/*This function support "function XXXXX() {...}"*/
	/*and make TString as "javascript:function XXXXX() {...};XXXXX();"*/
	str = String_NewSS(slim_nil, 0);
	if(!str) goto error_exit; /*no memory*/
	TString_ContinueFormat(str, &cookie, 0);
	b = TString_FormatCS(str, &cookie, SLIM_T("javascript:"));
	b = b && TString_FormatTS(str, &cookie, in_function_str);
	b = b && TString_FormatCS(str, &cookie, SLIM_T(";"));

	tmp_len = TString_Length(in_function_str);
	if(tmp_len > 11){
		/*string length is enough*/
		tmp = TString_Lock(in_function_str);
		name = (tmp + 9);
		tmp = slim_memchr(tmp, SLIM_C('('), tmp_len);
		if(*(tmp + 1) == SLIM_C(')')){
			/*"()"*/
			name_len = tmp - name;

			b = b && TString_FormatSS(str, &cookie, name, name_len);
			b = b && TString_FormatCS(str, &cookie, SLIM_T("();"));
		}
		TString_Unlock(in_function_str);
	}
	TString_EndFormat(str, &cookie);
	if(!b) goto error_exit;
	return str;
error_exit:
	if(str) TString_Delete(str);
	return slim_nil;
}

SLIM_API TString 
NFPlugin_MakeCallBackStringWithObjectName(slim_char *in_object_id, slim_char *in_callback_name)
{
	TString str;
	TStringFormatCookie cookie;
	slim_bool b;

	/*make TString as "javascript:" + in_object_id + "." + in_callback_name +"();void(0);"
		"javascript:oooo.pppp();void(0);"
	*/
	str = String_NewSS(slim_nil, 0);
	if(!str) goto error_exit; /*no memory*/
	TString_ContinueFormat(str, &cookie, 0);
	b = TString_FormatCS(str, &cookie, SLIM_T("javascript:"));
	b = b && TString_FormatCS(str, &cookie, in_object_id);
	b = b && TString_FormatCS(str, &cookie, SLIM_T("."));
	b = b && TString_FormatCS(str, &cookie, in_callback_name);
	b = b && TString_FormatCS(str, &cookie, SLIM_T("();void(0);"));

	TString_EndFormat(str, &cookie);
	if(!b) goto error_exit;
	return str;
error_exit:
	if(str) TString_Delete(str);
	return slim_nil;
}

