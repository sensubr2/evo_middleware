/*
	nf_queryformatter.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/libnf.h>

/*-----------------
 * TQueryFormatter
 *-----------------*/

slim_pix
TQueryFormatter_AppendSiteData(TQueryFormatter *self, TQueryFormatSite *in_site)
{
	slim_pix pix;
	TQueryFormatSite *site;

	pix = TQueryFormatter_NewItem(self, sizeof(TQueryFormatSite));
	if(pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	site = TQueryFormatter_LocateItem(self, pix);
	site->fName = in_site->fName;
	site->fUrl = in_site->fUrl;
	site->fQuerycharset = in_site->fQuerycharset;
	site->fCharset = in_site->fCharset;
	site->fMethod = in_site->fMethod;
	site->fEnctype = in_site->fEnctype;
	TQueryFormatter_UnlocateItem(self, pix);

	TQueryFormatter_ChainChildLast(self, TQueryFormatter_Root(self), pix);
	return pix;
}

slim_pix
TQueryFormatter_AppendInputData(TQueryFormatter *self, slim_pix in_site_pix, TString in_name, TString in_value)
{
	TString name, value;
	TQueryFormatInput *input;
	slim_pix pix;

	if(in_name) {
		name = String_NewTS(in_name);
		if(name == slim_nil)
			return slim_pix_nil;
	} else {
		name = slim_nil;
	}
	if(in_value) {
		value = String_NewTS(in_value);
		if(value == slim_nil) {
			if(name)
				TString_Delete(name);
			return slim_pix_nil;
		}
	} else {
		value = slim_nil;
	}

	pix = TQueryFormatter_NewItem(self, sizeof(TQueryFormatInput));
	if(pix == slim_pix_nil) {
		if(name)
			TString_Delete(name);
		if(value)
			TString_Delete(value);
		return slim_pix_nil;
	}

	input = TQueryFormatter_LocateItem(self, pix);
	input->fName = name;
	input->fValue = value;
	input->fFlag = SLIM_QUERY_FLAG_NONE;
	TQueryFormatter_UnlocateItem(self,pix);

	TQueryFormatter_ChainChildLast(self, in_site_pix, pix);
	return pix;
}

static void
TQueryFormatter_TidyInputData(TQueryFormatter *self, slim_pix in_pix)
{
	TQueryFormatInput *input;

	input = TQueryFormatter_LocateItem(self, in_pix);
	if(input->fName)
		TString_Delete(input->fName);
	if(input->fValue)
		TString_Delete(input->fValue);
	slim_memset(input, 0, sizeof(TQueryFormatInput));
	TQueryFormatter_UnlocateItem(self, in_pix);
}

void
TQueryFormatter_TidySiteData(TQueryFormatter *self, slim_pix in_site_pix)
{
	TQueryFormatSite *site;
	slim_pix pix, next_pix;

	site = TQueryFormatter_LocateItem(self, in_site_pix);
	if(site->fName)
		TString_Delete(site->fName);
	if(site->fUrl)
		TURLString_Delete(site->fUrl);
	slim_memset(site, 0, sizeof(TQueryFormatSite));
	TQueryFormatter_UnlocateItem(self, in_site_pix);

	pix = TQueryFormatter_FirstChild(self, in_site_pix);
	while(pix != slim_pix_nil) {
		next_pix = TQueryFormatter_NextItem(self, pix);
		TQueryFormatter_TidyInputData(self, pix);
		TQueryFormatter_RemoveItem(self, pix);
		pix = next_pix;
	}
}

SLIM_API TQueryFormatIterator *
TQueryFormatter_MakeIterator(TQueryFormatter *self)
{
	slim_pix pix;
	TQueryFormatIterator *itr;
	TQueryFormatSite *site;

	pix = TQueryFormatter_FirstChild(self, TQueryFormatter_Root(self));
	if(pix == slim_pix_nil)
		return slim_nil;
	itr = (TQueryFormatIterator *)slim_memory_alloc(sizeof(TQueryFormatIterator));
	if(itr == slim_nil)
		return slim_nil;
	itr->fPix = pix;
	itr->fQfmt = self;
	site = TQueryFormatter_LocateItem(self, pix);
	itr->fBase.fUrl = site->fUrl;
	itr->fBase.fName = site->fName;
	itr->fBase.fMethod = site->fMethod;
	itr->fBase.fEnctype = site->fEnctype;
	itr->fBase.fCharset = site->fCharset;
	itr->fBase.fQuerycharset = site->fQuerycharset;
	TQueryFormatter_UnlocateItem(self, pix);

	return itr;
}

static slim_bool
TQueryFormatter_EscapeQueryString(TString inout_query, TStringFormatCookie *inout_cookie, TString in_string)
{
	slim_char *str, *eol = SLIM_T("%0D%0A");
	slim_int i, elen = 6;
	slim_int c;
	slim_bool result = slim_true;

	str = TString_Lock(in_string);
	i = 0;
	
	while(str[i] != 0 && result){
		c = str[i];
		if (slim_isform_no_encode(c)){
			result = TString_FormatChar(inout_query, inout_cookie, c);
		} else if(c == SLIM_C(' ')) {
			result = TString_FormatChar(inout_query, inout_cookie, SLIM_C('+'));
		} else if(c == SLIM_C('\015')){
			result = TString_FormatSS(inout_query, inout_cookie, eol, elen);
			if(str[i+1] == SLIM_C('\012'))
				i++;
		} else if(c == SLIM_C('\012')){
			result = TString_FormatSS(inout_query, inout_cookie, eol, elen);
		} else {
			result = TString_FormatChar(inout_query, inout_cookie, SLIM_C('%'));
			result = result && TString_FormatIntX(inout_query, inout_cookie, c, 16, SLIM_C('0'), 2, slim_true);
		}
		i++;
	}

	TString_Unlock(in_string);
	return result;
}

static TString
TQueryFormatter_CharsetConvertTS(TString in_str, slim_int in_chset, slim_int in_to_chset)
{
	slim_char *str;
	slim_int to_chset, slen;
	slim_bool ok;
	TString out_str;
	TStringFormatCookie cookie;

	if(in_str == slim_nil)
		return slim_nil;
	to_chset = in_to_chset;
	if(to_chset == SLIM_CHARSET_UNKNOWN)
		to_chset = in_chset;
	if (in_chset == to_chset)
		return String_NewTS(in_str);

	out_str = String_NewSS(slim_nil, 0);
	if (out_str) {
		str = TString_Lock(in_str);
		TString_ContinueFormat(out_str, &cookie, 0);
		ok = TString_FormatConvertedSS(out_str, &cookie, str, slim_strlen(str), to_chset, in_chset, &slen);
		TString_EndFormat(out_str, &cookie);
		TString_Unlock(in_str);
		if (ok)
			return out_str;
		TString_Delete(out_str);
	}
	return slim_nil;
}

static slim_int
TQueryFormatter_MakePostData(TQueryFormatter *self, slim_pix in_site_pix, TString in_query, TPostData *out_postdata)
{
	TQueryFormatSite *site;
	TQueryFormatInput *input;
	TString input_name = slim_nil, input_value = slim_nil;
	slim_char *name, *value;
	slim_int name_len, value_len, enctype, source_chset, to_chset, err;
	slim_pix pix;
	TPostData post;

	SLIM_UNINITIALIZE(input_name = slim_nil);
	SLIM_UNINITIALIZE(input_value = slim_nil);

	if(in_site_pix == slim_pix_nil)
		return SLIM_E_OK;
	if(in_query == slim_nil)
		return SLIM_E_GENERIC;
	site = TQueryFormatter_LockItem(self, in_site_pix);
	if(site == slim_nil) {
		TQueryFormatter_UnlockItem(self, in_site_pix);
		return SLIM_E_GENERIC;
	}
	enctype = site->fEnctype;
	source_chset = site->fCharset;
	to_chset = site->fQuerycharset;
	TQueryFormatter_UnlockItem(self, in_site_pix);
	post = PostData_New(SLIM_POSTDATA_TYPE_ONDEMAND, enctype);
	if(!post)
		return SLIM_E_NOMEM;

	pix = TQueryFormatter_FirstChild(self, in_site_pix);
	while(pix != slim_pix_nil) {
		input = TQueryFormatter_LockItem(self, pix);
		name = value = slim_nil;
		name_len = value_len = 0;
		if (input->fName != slim_nil) {
			input_name = TQueryFormatter_CharsetConvertTS(input->fName, source_chset, to_chset);
			if (input_name == slim_nil) {
				goto post_err;
			}
			name = TString_Lock(input_name);
			name_len = TString_Length(input_name);
		}
		if (input->fFlag == SLIM_QUERY_FLAG_USER) {
			input_value = String_NewTS(in_query);
		} else if (input->fValue != slim_nil) {
			input_value = TQueryFormatter_CharsetConvertTS(input->fValue, source_chset, to_chset);
		}
		if (input_value != slim_nil) {
			value = TString_Lock(input_value);
			value_len = TString_Length(input_value);
		} else if (input->fFlag == SLIM_QUERY_FLAG_USER || input->fValue != slim_nil) {
			if (name != slim_nil) {
				TString_Unlock(input_name);
			}
			goto post_err;
		}

		err = TPostData_AppendData(post, name, name_len, value, value_len);
		if (name != slim_nil) {
			TString_Unlock(input_name);
		}
		if (value != slim_nil) {
			TString_Unlock(input_value);
		}
		if (err != SLIM_E_OK) {
			goto post_err;
		}
		TQueryFormatter_UnlockItem(self, pix);
		if (input_name != slim_nil) {
			TString_Delete(input_name);
		}
		if (input_value != slim_nil) {
			TString_Delete(input_value);
		}
		input_name = input_value = slim_nil;
		pix = TQueryFormatter_NextItem(self, pix);
	}
	*out_postdata = post;
	return SLIM_E_OK;

post_err:
	TQueryFormatter_UnlockItem(self, pix);
	if(input_name)
		TString_Delete(input_name);
	if(input_value)
		TString_Delete(input_value);
	TPostData_Delete(post);
	return SLIM_E_NOMEM;
}

SLIM_API slim_int
TQueryFormatter_MakeQueryAndURL(TQueryFormatter *self, slim_opaque in_site_id, slim_char *in_query, slim_int in_len, slim_int in_query_chset, TURLString *out_url, TPostData *out_post_data)
{
	slim_int source_chset, from_chset, to_chset, method, err, resolve_flag, query_len;
	slim_bool ok;
	slim_pix pix, site_pix;
	TURLString site_url;
	TString query, query_value, input_str;
	TStringFormatCookie cookie;
	TQueryFormatSite *site;
	TQueryFormatInput *input;

	query = query_value = slim_nil;
	site_pix = (slim_pix)in_site_id;
	err = SLIM_E_OK;

	SLIM_ASSERT(site_pix != slim_pix_nil);

	if (*out_post_data)
		*out_post_data = slim_nil;

	query = String_NewSS(slim_nil, 0);
	query_len = 0;
	if (query == slim_nil) {
		err = SLIM_E_NOMEM;
		goto set_query_final;
	}

	site = TQueryFormatter_LockItem(self, site_pix);
	site_url = site->fUrl;
	to_chset = site->fQuerycharset;
	source_chset = site->fCharset;
	method = site->fMethod;
	TQueryFormatter_UnlockItem(self, site_pix);
	if (site->fUrl == slim_nil) {
		err = SLIM_E_GENERIC;
		goto set_query_final;
	}

	/* Query convert */
	from_chset = in_query_chset;
	if (to_chset == SLIM_CHARSET_UNKNOWN)
		to_chset = from_chset;
	input_str = String_NewSS(in_query, in_len);
	if (input_str == slim_nil) {
		err = SLIM_E_NOMEM;
		goto set_query_final;
	}
	query_value = TQueryFormatter_CharsetConvertTS(input_str, from_chset, to_chset);
	TString_Delete(input_str);
	if (query_value == slim_nil) {
		err = SLIM_E_NOMEM;
		goto set_query_final;
	}

	/* make url and post data */
	if (method == SLIM_CONTENT_METHOD_GET) {
		pix = TQueryFormatter_FirstChild(self, site_pix);
		TString_ContinueFormat(query, &cookie, 0);
		ok = TString_FormatChar(query, &cookie, SLIM_C('?'));
		err = ok ? SLIM_E_OK : SLIM_E_NOMEM;
		while (pix != slim_pix_nil && err == SLIM_E_OK) {
			input = TQueryFormatter_LockItem(self, pix);
			if (input->fName == slim_nil) {
				TQueryFormatter_UnlockItem(self, pix);
				pix = TQueryFormatter_NextItem(self, pix);
				continue;
			}
			input_str = TQueryFormatter_CharsetConvertTS(input->fName, source_chset, to_chset);
			if (input_str == slim_nil) {
				ok = slim_false;
			} else {
				ok = ok && TQueryFormatter_EscapeQueryString(query, &cookie, input_str);
				TString_Delete(input_str);
			}
			ok = ok && TString_FormatChar(query, &cookie, SLIM_C('='));
			if (ok) {
				if (input->fFlag == SLIM_QUERY_FLAG_USER) {
					input_str = String_NewTS(query_value);
				} else {
					input_str = TQueryFormatter_CharsetConvertTS(input->fValue, source_chset, to_chset);
				}
				if (input_str == slim_nil) {
					ok = slim_false;
				} else {
					ok = TQueryFormatter_EscapeQueryString(query, &cookie, input_str);
					TString_Delete(input_str);
				}
			}
			TQueryFormatter_UnlockItem(self, pix);

			pix = TQueryFormatter_NextItem(self, pix);
			if (ok && pix != slim_pix_nil)
				ok = TString_FormatChar(query, &cookie, SLIM_C('&'));
			err = ok ? SLIM_E_OK : SLIM_E_NOMEM;
		}
		query_len = TString_EndFormat(query, &cookie);
	} else if (method == SLIM_CONTENT_METHOD_POST) {
		err = TQueryFormatter_MakePostData(self, site_pix, query_value, out_post_data);
		if (err != SLIM_E_OK)
			goto set_query_final;
		/* DEBUG */
#ifdef SLIM_CONFIG_DEBUG
		{
			slim_vhandle vhdl;
			slim_int len;
				
			err = TPostData_MakeData(*out_post_data, &vhdl, &len);
			if (err == SLIM_E_OK && vhdl) {
				SLIM_DP(("PostData: \"%.*s\"", len, slim_vhandle_lock(vhdl)));
				slim_vhandle_unlock(vhdl);
				slim_vhandle_free(vhdl);
			} else {
				goto set_query_final;
			}
		}
#endif
	}

	if (err == SLIM_E_OK) {
		if (self->fURLSchemeInfoClass->fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_IDN)
			resolve_flag = SLIM_URIRSLV_FLAG_USE_IDN;
		else
			resolve_flag = SLIM_FLAG_NONE;
		err = URLSchemeInfo_MakeResolvedURLX(self->fURLSchemeInfoClass,
			site_url, TString_Lock(query), query_len, to_chset, to_chset,
			SLIM_URI_CONV_PCTENC_SPACE | SLIM_URI_CONV_PCTENC_NONASCII, resolve_flag,
			out_url, slim_nil, slim_nil);
		TString_Unlock(query);
	}

set_query_final:
	if (query)
		TString_Delete(query);
	if (query_value)
		TString_Delete(query_value);
	return err;
}

SLIM_API slim_bool
TQueryFormatter_Initialize(TQueryFormatter *self, TURLSchemeInfoClass *in_scheme_class)
{
	slim_pix pix;

	self->fURLSchemeInfoClass = in_scheme_class;
	if(!TQueryFormatter_TreeInitialize(self))
		return slim_false;
	pix = TQueryFormatter_NewItem(self, 1);
	if(pix == slim_pix_nil) {
		TQueryFormatter_TreeFinalize(self);
		return slim_false;
	}
	TQueryFormatter_SetRoot(self, pix);
	return slim_true;
}

SLIM_API void
TQueryFormatter_Finalize(TQueryFormatter *self)
{
	slim_pix pix, next_pix;

	pix = TQueryFormatter_FirstChild(self,TQueryFormatter_Root(self));
	while(pix != slim_pix_nil) {
		next_pix = TQueryFormatter_NextItem(self, pix);
		TQueryFormatter_TidySiteData(self, pix);
		TQueryFormatter_RemoveItem(self, pix);
		pix = next_pix;
	}

	TQueryFormatter_TreeFinalize(self);
}

/*---------------------
 * TBrowser
 *---------------------*/

SLIM_API slim_int
TBrowser_SetLocationWithPost(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_method, slim_int in_enctype, TURLString in_url, TURLString in_referer, slim_int in_charset, TPostData in_post_data, slim_int in_by)
{
	TBrowserPane *pane;
	slim_int chset, err;
	TContentRequest req;
	slim_bool ok;

	if (!in_window)
		return SLIM_E_GENERIC;
	pane = TBrowserWindow_RootPane(in_window);
	if (!pane)
		return SLIM_E_GENERIC;
	
	if (in_charset == SLIM_CHARSET_UNKNOWN) {
		/* Ugh! needs charset. */
		chset = LangSetInfo_GetArchCharSet(in_browser->fI18NConverterClass.fArchLangSet);
	} else {
		chset = in_charset;
	}
	err = TContentRequest_I18NInitializeUS(&req, &in_browser->fContentClass, in_by, in_method, in_referer, in_url, chset, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (in_method == SLIM_CONTENT_METHOD_POST && in_post_data != slim_nil) {
		if (!TContentRequest_SetPostData(&req, in_post_data)) {
			TContentRequest_Finalize(&req);
			return SLIM_E_NOMEM;
		}
	}
	if (req.fSchemeID == SLIM_URL_SCHEME_UNKNOWN) {
		TContentRequest_Finalize(&req);
		return SLIM_E_GENERIC;
	}
	ok = TBrowserPane_SetLocation(pane, slim_nil, &req);
	TContentRequest_Finalize(&req);
	return (ok ? SLIM_E_OK : SLIM_E_NOMEM);
}

/*---------------------
 * TQueryFormatSite
 *---------------------*/

void
TQueryFormatSite_Initialize(TQueryFormatSite *self, slim_int in_chset)
{
	self->fName = slim_nil;
	self->fUrl = slim_nil;
	self->fQuerycharset = in_chset;
	self->fCharset = in_chset;
	self->fMethod = SLIM_CONTENT_METHOD_GET;
	self->fEnctype = SLIM_CONTENT_POST_URLENCODED;
}

void
TQueryFormatSite_Tidy(TQueryFormatSite *self)
{
	if(self->fName)
		TString_Delete(self->fName);
	if(self->fUrl)
		TURLString_Delete(self->fUrl);
	slim_memset(self, 0, sizeof(TQueryFormatSite));
}

void
TQueryFormatSite_Finalize(TQueryFormatSite *self)
{
	self->fName = slim_nil;
	self->fUrl = slim_nil;
}

/*----------------------
 * TQueryFormatIterator
 *----------------------*/

SLIM_API slim_bool
TQueryFormatIterator_Next(TQueryFormatIterator *self)
{
	TQueryFormatSite *site;
	slim_pix pix;

	SLIM_ASSERT(self->fPix != slim_pix_nil);
	pix = TQueryFormatter_NextItem(self->fQfmt, self->fPix);
	if(pix == slim_pix_nil)
		return slim_false;

	site = TQueryFormatter_LocateItem(self->fQfmt, pix);
	self->fBase.fName = site->fName;
	self->fBase.fUrl = site->fUrl;
	self->fBase.fQuerycharset = site->fQuerycharset;
	self->fBase.fCharset = site->fCharset;
	self->fBase.fMethod = site->fMethod;
	self->fBase.fEnctype = site->fEnctype;
	self->fPix=pix;
	TQueryFormatter_UnlocateItem(self->fQfmt, pix);

	return slim_true;
}

SLIM_API void TQueryFormatIterator_Finalize(TQueryFormatIterator *self)
{
	TQueryFormatSite_Finalize(&(self->fBase));
	self->fPix = slim_pix_nil;
	slim_memory_free(self);
}


/*----------------------
 * test_query_formatter
 *----------------------*/
#ifdef SLIM_CONFIG_DEBUG
slim_int
test_query_formatter(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_site, slim_char *in_query)
{
	TQueryFormatter fmt;
	TQueryFormatInput *input;
	TQueryFormatIterator *itr;
	TURLString url;
	slim_pix pix, next_pix;
	slim_opaque search_id;
	slim_char *str;
	slim_int i, method, enctype;
	TPostData post_data;

	SLIM_OPAQUE_UNINITIALIZE(search_id);
	SLIM_INT_UNINITIALIZE(method);
	SLIM_INT_UNINITIALIZE(enctype);

	TQueryFormatter_Initialize(&fmt, TBrowser_URLSchemeInfoClass(in_browser));
	post_data = slim_nil;
	url = slim_nil;

	/* make data tree */
	str = SLIM_T("<site name=\"Google (ja)\" srccharset=\"US-ASCII\">	<action url=\"http://www.google.co.jp/search\" method=\"GET\" enctype=\"URLEncoding\">	<query name=\"q\" charset=\"UTF-8\"><input name=\"hl\" value=\"ja\"><input name=\"lr\" value=\"lang_ja\">	<input name=\"ie\" value=\"UTF-8\">	<input name=\"oe\" value=\"UTF-8\">	<input name=\"num\" value=\"100\">	<input name=\"sourceid\" value=\"mozilla-search\"></site>");
	TQueryFormatter_Deserialize(&fmt, str, slim_strlen(str), LangSetInfo_GetArchCharSet(in_browser->fI18NConverterClass.fArchLangSet));
	str = SLIM_T("<site name = \"Trans En2Ja\" SrcCharset=\"Shift_JIS\">	<action  url = \"http://www.excite.co.jp/world/english/web/body/\" method = \"get\">	<query name = \"wb_url\" charset=\"Shift_JIS\">	<INPUT NAME=\"wb_lp\" VALUE=\"ENJA\">	<input name=\"wb_dis\" value=\"2\"></site>");
	TQueryFormatter_Deserialize(&fmt, str, slim_strlen(str), LangSetInfo_GetArchCharSet(in_browser->fI18NConverterClass.fArchLangSet));

	/* print data */
	itr = TQueryFormatter_MakeIterator(&fmt);
	pix = (slim_pix)TQueryFormatIterator_SiteID(itr);
	i = 0;
	do {
		pix = (slim_pix)TQueryFormatIterator_SiteID(itr);
		if(i == in_site) {
			search_id = (slim_opaque)pix;
			method = TQueryFormatIterator_SiteMethod(itr);
			enctype = TQueryFormatIterator_SiteEnctype(itr);
		}
		SLIM_ASSERT(pix != slim_pix_nil);
	 	str = TString_Lock(TQueryFormatIterator_SiteName(itr));
		SLIM_DP(("NAME: %s", str));
		TString_Unlock(TQueryFormatIterator_SiteName(itr));
		str = TURLString_Lock(TQueryFormatIterator_SiteUrl(itr));
		SLIM_DP(("URL: %s", str));
		TURLString_Unlock(TQueryFormatIterator_SiteUrl(itr));
		next_pix = TQueryFormatter_FirstChild(&fmt, pix);
		/* for DEBUG */
		while(next_pix != slim_pix_nil) {
			input = TQueryFormatter_LockItem(&fmt, next_pix);
			str = TString_Lock(input->fName);
			SLIM_DP(("INPUT: name=%s", str));
			TString_Unlock(input->fName);
			if(input->fFlag != SLIM_QUERY_FLAG_USER) {
				str = TString_Lock(input->fValue);
				SLIM_DP(("INPUT: value=%s", str));
				TString_Unlock(input->fValue);
			}
			TQueryFormatter_UnlockItem(&fmt, next_pix);
			next_pix = TQueryFormatter_NextItem(&fmt, next_pix);
		}
		i++;
	} while(TQueryFormatIterator_Next(itr));
	TQueryFormatIterator_Finalize(itr);

	TQueryFormatter_MakeQueryAndURL(&fmt, search_id, in_query, slim_strlen(in_query), LangSetInfo_GetArchCharSet(in_browser->fI18NConverterClass.fArchLangSet), &url, &post_data);
	TBrowser_SetLocationWithPost(in_browser, in_window, method, enctype, url, slim_nil, LangSetInfo_GetArchCharSet(in_browser->fI18NConverterClass.fArchLangSet), post_data, SLIM_CONTENT_BY_USER);
	if(url)
		TURLString_Delete(url);
	if(post_data)
		TString_Delete(post_data);
	TQueryFormatter_Finalize(&fmt);

	return SLIM_E_OK;
}
#endif
