/*
	slim_npn_func.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/www/miglue.h>

static MISrcInfo*
TNSPlugin_CreateMISrcInfo(TNSPlugin *self, slim_pix in_plugin_pix, slim_pix in_outline_pix, slim_char *in_src, slim_int in_src_len, slim_char *in_header, slim_int in_header_len, slim_char *in_type, slim_int in_type_len, slim_bool in_is_media_matched)
{
	slim_int err;
	MIFuncs *mi;
	slim_opaque userdata;
	MISrcInfo *srcinfo;

	err = TNSPlugin_GetMIFuncs(self, in_plugin_pix, &mi, &userdata);
	SLIM_ASSERT(err == SLIM_E_OK); /* media plugin must be ready by this timing */
	srcinfo = mi->fCreateSrcInfoProc(userdata, (void*)in_outline_pix, in_src, in_src_len, in_header, in_header_len, in_type, in_type_len, in_is_media_matched);
	return srcinfo;
}

static MI_E
MB_GetNextChildSource(void *instance, MISrcInfo **out_srcinfo)
{
	NPP inst = (NPP)instance;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)inst->ndata;
	TPageDepot *depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	TPageOutline *outline = TBrowserPane_PageOutline(plugin_instance->fBrowserPane);
	TPageMaker *pmaker = TBrowserPane_PageMaker(plugin_instance->fBrowserPane);
	TNetDoc *netdoc = TBrowserPane_NetDoc(plugin_instance->fBrowserPane);
	TBrowser *browser = TBrowserPane_Browser(plugin_instance->fBrowserPane);
	THTTPStreamClass *http_class = TBrowser_HTTPStreamClass(browser);
	slim_pix page_embed_pix, media_pix, outline_pix;
	TPageEmbed *page_embed;
	TOutlineItem *outline_item;
	THTMLBox *media_box, *box;
	THTMLElementInfo *info;
	slim_bool has_src, has_type, has_media, is_media_matched = slim_true;
	slim_int src_off, src_len, type_off, type_len, media_off, media_len, media_types;
	slim_char *s, *http_hdr_s, *type_s;
	slim_int err, http_hdr_len;
	TURLString abs_url;
	TString str;
	MISrcInfo *srcinfo;

	/* get media's outline pix */
	page_embed_pix = plugin_instance->fPageEmbedPix;
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	media_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);

	/* find candidate */
	media_box = TPageMaker_LocateItem(pmaker, media_pix);
	outline_pix = media_box->uMediaElement.fNextCandidate;
	while (outline_pix != slim_pix_nil) {
		outline_item = TPageMaker_LocateItem(pmaker, outline_pix);
		info = TOutlineItem_GetHTMLElementInfo(outline_item);
		if (info->fBase.fID == SLIM_TKID_HTEL_source) {
			TPageMaker_UnlocateItem(pmaker, outline_pix);
			break;
		}
		TPageMaker_UnlocateItem(pmaker, outline_pix);
		outline_pix = TPageOutline_NextItem(outline, outline_pix);
	}
	if (outline_pix == slim_pix_nil) {
		/* no candidate */
		media_box->uMediaElement.fNextCandidate = slim_pix_nil;
		TPageMaker_UnlocateItem(pmaker, media_pix);
		*out_srcinfo = slim_nil;
		return MI_E_OK;
	}
	/* update pointer */
	media_box->uMediaElement.fCandidate = outline_pix;
	media_box->uMediaElement.fNextCandidate = TPageOutline_NextItem(outline, outline_pix);
	TPageMaker_UnlocateItem(pmaker, media_pix);

	/* get candidate's media info */
	box = TPageMaker_LockItem(pmaker, outline_pix);
	has_media = THTMLPageMaker_FindAttribute((THTMLPageMaker*)pmaker, &box->uElement, SLIM_TKID_HTAT_media, &media_off, &media_len);
	TPageMaker_UnlockItem(pmaker, outline_pix);
	if (has_media) {
		s = TPageOutline_LockContentString(outline, 0);
		media_types = slim_www_read_html_media(depot, s + media_off, media_len);
		TPageOutline_UnlockContentString(outline);
		is_media_matched = TCSSParser_CanAcceptMediaTypes(&depot->fCSSParser, media_types);
	}

	/* get candidate's src info */
	box = TPageMaker_LockItem(pmaker, outline_pix);
	has_src = THTMLPageMaker_FindAttribute((THTMLPageMaker*)pmaker, &box->uElement, SLIM_TKID_HTAT_src, &src_off, &src_len);
	has_type = THTMLPageMaker_FindAttribute((THTMLPageMaker*)pmaker, &box->uElement, SLIM_TKID_HTAT_type, &type_off, &type_len);
	TPageMaker_UnlockItem(pmaker, outline_pix);
	if (!has_src) {
		/* no src; failed */
		*out_srcinfo = slim_nil;
		return MI_E_OK;
	}
	/* create src */
	s = TPageOutline_LockContentString(outline, 0);
	err = URLString_MakeAbsoluteURL(TNetDoc_BaseURL(netdoc), s + src_off, src_len,
									&netdoc->fClass->fBrowser->fURLSchemeInfoClass, &abs_url, slim_nil);
	TPageOutline_UnlockContentString(outline);
	if (err == SLIM_E_NOMEM) {
		return  MI_E_NOMEM;
	} else if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_INVAL);
		/* invalid url; failed */
		*out_srcinfo = slim_nil;
		return MI_E_OK;
	}
	/* create http header */
	err = slim_media_create_http_header(http_class, TURLString_Lock(abs_url), TURLString_Length(abs_url), &str);
	TURLString_Unlock(abs_url);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		TURLString_Delete(abs_url);
		return  MI_E_NOMEM;
	}
	if (str != slim_nil) {
		http_hdr_s = TString_Lock(str);
		http_hdr_len = TString_Length(str);
	} else {
		http_hdr_s = slim_nil;
		http_hdr_len = 0;
	}
	if (has_type) {
		type_s = TPageOutline_LockContentString(outline, 0) + type_off;
	} else {
		type_s = slim_nil;
		type_len = 0;
	}
	srcinfo = TNSPlugin_CreateMISrcInfo(plugin_instance->fNSPlugin, plugin_instance->fNPInstancePix, outline_pix,
										TURLString_Lock(abs_url), TURLString_Length(abs_url),
										http_hdr_s, http_hdr_len,
										type_s, type_len, is_media_matched);
	TURLString_Unlock(abs_url);
	TURLString_Delete(abs_url);
	if (has_type) {
		TPageOutline_UnlockContentString(outline);
	}
	if (str != slim_nil) {
		TString_Unlock(str);
		TString_Delete(str);
	}
	if (srcinfo == slim_nil) {
		/* no memory */
		return  MI_E_NOMEM;
	}
	*out_srcinfo = srcinfo;
	return MI_E_OK;
}

static void
MB_ResetChildPointer(void *instance)
{
	NPP inst = (NPP)instance;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)inst->ndata;
	TPageDepot *depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	TPageOutline *outline = TBrowserPane_PageOutline(plugin_instance->fBrowserPane);
	TPageMaker *pmaker = TBrowserPane_PageMaker(plugin_instance->fBrowserPane);
	slim_pix page_embed_pix, media_pix;
	TPageEmbed *page_embed;
	THTMLBox *media_box;

	/* get media's outline pix */
	page_embed_pix = plugin_instance->fPageEmbedPix;
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	media_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);

	/* reset candidates */
	media_box = TPageMaker_LocateItem(pmaker, media_pix);
	media_box->uMediaElement.fCandidate = slim_pix_nil;
	media_box->uMediaElement.fNextCandidate = TPageOutline_FirstChild(outline, media_pix);
	TPageMaker_UnlocateItem(pmaker, media_pix);
}

SLIM_PRIVATE SLIM_ROM MBFuncs cSlim_MBFuncs =
{
	MB_GetNextChildSource,
	MB_ResetChildPointer
};
#endif /* SLIM_CONFIG_USE_MEDIA */

/* DLL API */
/* NPN_GetValue, NPNVNF3Funcs */

char*
APA_MakePaneURL(NPP instance)
{
	TURLString url;
	int32 len;
	char *result;

	url = NPN_PaneURL(instance);
	len = TURLString_Length(url) + 1;
	result = NPN_MemAlloc(len);
	if (result) {
		slim_memcpy(result, TURLString_Lock(url), len);
		TURLString_Unlock(url);
	}
	return result;
}

char*
APA_MakeBaseURL(NPP instance)
{
	TURLString url;
	int32 len;
	char *result;

	url = NPN_BaseURL(instance);
	len = TURLString_Length(url) + 1;
	result = NPN_MemAlloc(len);
	if (result) {
		slim_memcpy(result, TURLString_Lock(url), len);
		TURLString_Unlock(url);
	}
	return result;
}

char*
APA_MakeProxyHost(NPP instance)
{
	TFixedString host;
	int32 len;
	char *result;

	host = NPN_BrowserPref(instance)->fProxyHost;
	len = TFixedString_Length(host) + 1;
	result = NPN_MemAlloc(len);
	if (result) {
		slim_memcpy(result, TFixedString_Lock(host), len);
		TFixedString_Unlock(host);
	}
	return result;
}

char*
APA_MakeNoProxyHosts(NPP instance)
{
	TString host;
	int32 len;
	char *result;

	host = NPN_BrowserPref(instance)->fNoProxyHosts;
	len = TString_Length(host) + 1;
	result = NPN_MemAlloc(len);
	if (result) {
		slim_memcpy(result, TString_Lock(host), len);
		TString_Unlock(host);
	}
	return result;
}

NPBool
APA_GetUseProxy(NPP instance)
{
	slim_bool b;
	b = NPN_BrowserPref(instance)->fUseProxy;
	return (NPBool)b;
}

uint32
APA_GetProxyHTTPPort(NPP instance)
{
	slim_int port;
	port = NPN_BrowserPref(instance)->fProxyHTTPPort;
	return (uint32)port;
}

uint32
APA_GetProxyHTTPSPort(NPP instance)
{
	slim_int port;
	port = NPN_BrowserPref(instance)->fProxyHTTPSPort;
	return (uint32)port;
}

NPBool
APA_GetUseHTTP11OverProxy(NPP instance)
{
	slim_bool b;
	b = NPN_BrowserPref(instance)->fUseHTTP11OverProxy;
	return (NPBool)b;
}

slim_opaque
NPN_GetClassUserData(NPP instance)
{
	TNSPlugin_Class *classe;
	slim_opaque data;

	classe = NPN_LockClass(instance);
	data = classe->fUserData;
	NPN_UnlockClass(instance);
	return data;
}

slim_int
NPN_ArchCharSet(NPP instance)
{
	TBrowserPane *pane;
	TPageOutline *outline;
	pane = NPN_BrowserPane(instance);
	outline = TBrowserPane_PageOutline(pane);
	return TPageOutline_ContentStringCharSet(outline);
}

#ifndef SLIM_CONFIG_NSPLUGIN_MEMALLOC
#define SLIM_CONFIG_NSPLUGIN_MEMALLOC(size) slim_memory_alloc((size))
#endif

#ifndef SLIM_CONFIG_NSPLUGIN_MEMFREE
#define SLIM_CONFIG_NSPLUGIN_MEMFREE(ptr) slim_memory_free((ptr))
#endif

void *
NPN_MemAlloc(uint32 size)
{
	void *ptr;
	SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_PLUGIN);
	ptr = SLIM_CONFIG_NSPLUGIN_MEMALLOC(size);
	SLIM_FROM_POP();
	return ptr;
}

void
NPN_MemFree(void* ptr)
{
	if (ptr)
		SLIM_CONFIG_NSPLUGIN_MEMFREE(ptr);
}

NPError
NPN_DestroyStream(NPP instance, NPStream *stream, NPError reason)
{
	TNSPlugin_Stream *plugin_stream;
	TPageInclusion_NPStream *inclusion_npstream;
	TPageDepot *depot;

	SLIM_NSP_DP(("NPN_DestroyStream"));
	plugin_stream = (TNSPlugin_Stream*)stream->ndata;
	depot = plugin_stream->fPageDepot;
	inclusion_npstream = TPageDepot_LockItem(depot, plugin_stream->fInclusion);
	switch(inclusion_npstream->fState){
	case SLIM_NPSTREAMINC_NEWSTREAM:
		inclusion_npstream->fState = SLIM_NPSTREAMINC_END;
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_NPSTREAMINC_OPENTMPFILE:
	case SLIM_NPSTREAMINC_WRITE:
	case SLIM_NPSTREAMINC_STREAMASFILE:
	case SLIM_NPSTREAMINC_DESTROYSTREAM:
	case SLIM_NPSTREAMINC_WAIT_FREE:
		inclusion_npstream->fState = SLIM_NPSTREAMINC_FREE;
		break;
	case SLIM_NPSTREAMINC_FREE:
	case SLIM_NPSTREAMINC_END:
		break;
	}
	if(inclusion_npstream->fStreamContent){
		TStreamContent_Abort(inclusion_npstream->fStreamContent);
	}else if(inclusion_npstream->fBase.fContent){
		TContent_Abort(inclusion_npstream->fBase.fContent);
		if((depot->fFlag & SLIM_DEPOT_BY_ANYPARSER) &&
		   (inclusion_npstream->fStreamFlag & SLIM_NPSTREAMINC_FLAG_PRIMARY)){
			SLIM_ASSERT(TContent_ContentSpec(inclusion_npstream->fBase.fContent) ==
					TContent_ContentSpec(depot->fPane->fContent));
			TContent_Abort(depot->fPane->fContent);
		}
	}
	inclusion_npstream->fStreamFlag &= ~SLIM_NPSTREAMINC_FLAG_URLNOTIFY;
	TPageDepot_NPStreamDone(depot, inclusion_npstream);
	TPageDepot_UnlockItem(depot, plugin_stream->fInclusion);
	return NPERR_NO_ERROR;
}

static slim_int
TPageDepot_InitRequestForGetPostURL(TPageDepot *self, TNSPlugin_Instance *in_instance, slim_char *in_url, slim_char *in_target, slim_int in_method, TContentRequest *out_req)
{
	TURLString pane_url;
	slim_int req_flag, err;

	pane_url = TBrowserPane_URL(self->fPane);

	req_flag = SLIM_CONTENT_ASBINARY | SLIM_CONTENT_BY_EMBED;

	if (in_target) {
		req_flag |= SLIM_CONTENT_CACHE_USEDEFAULT;
	} else if (in_instance->fFlag & SLIM_NSPLUGIN_FLAG_CONSUME_STREAM) {
		req_flag |= SLIM_CONTENT_INHIBIT_WRITE_CACHE;
	}

	err = TContentRequest_I18NInitializeSS(out_req, &TPageDepot_Browser(self)->fContentClass,
		req_flag, in_method, pane_url,
		pane_url, in_url, slim_strlen(in_url), SLIM_CHARSET_US_ASCII, self->fPane->fContent);

	if (err == SLIM_E_OK && !in_target) {
		if (in_instance->fFlag & SLIM_NSPLUGIN_FLAG_CONSUME_STREAM) {
			out_req->fRequestTypeFlag |= SLIM_CONTENT_REQUEST_INHIBIT_SHARE;
		}
	}
	return err;
}

static slim_int
TPageDepot_GetPostURL(TPageDepot *self, TNSPlugin_Instance *in_instance, TContentRequest *in_req, slim_char *in_target,
					  slim_bool in_notify, void *in_notify_data)
{
	slim_bool ok;
	slim_int err;
	TFixedString name;
	TBrowserPane *target_pane;
	TURLString url;
	slim_pix pix;
	TPageInclusion_NPStream *incl;

	if (in_target) {
		/* set location */
		name = FixedString_NewCS(in_target);
		if(!name)
			return SLIM_E_NOMEM;
		target_pane = TBrowserWindow_FindNamedPane(self->fPane->fBrowserWindow, self->fPane, name);
		if (target_pane)
			ok = TBrowserPane_SetLocation(target_pane, self->fPane, in_req);
		else
			ok = TBrowserPane_OpenWindow(self->fPane, name, SLIM_BRWCMD_OPEN_WINDOW_BY_PLUGIN, in_req);
		TFixedString_Delete(name);
		return ok ? SLIM_E_OK : SLIM_E_GENERIC;
	}

	/* create stream */
	url = TContentRequest_URL(in_req);
	ok = !slim_ss_iprefix_ss(TURLString_Locate(url), TURLString_Length(url), SLIM_T("javascript:"), 11);
	TURLString_Unlocate(url);
	if(!ok)
		return SLIM_E_GENERIC; /* Ugh!: temporary */

	err = TPageDepot_RequestInclusion(self, in_req, SLIM_PAGEINCL_TYPE_NSP_STREAM, SLIM_MIME_UNKNOWN, SLIM_DEPOT_REQINCL_NEW, &pix);

	switch(err){
	case SLIM_PAGEINCL_E_ERROR:
		return SLIM_E_NOMEM;
	case SLIM_PAGEINCL_E_INVAL:
		return SLIM_E_INVAL;
	case SLIM_PAGEINCL_E_NEW:
		if(!TPageDepot_InitNPStream(self, pix, in_instance->fPageEmbedPix, SLIM_FLAG_NONE)){
			TPageDepot_TidyInclusionPix(self, pix);
			TPageDepot_RemoveItem(self, pix);
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_PAGEINCL_E_FOUND:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	incl = TPageDepot_LocateItem(self, pix);
	incl->fNPInstancePix = in_instance->fNPInstancePix;
	if (in_notify) {
		incl->fStreamFlag |= SLIM_NPSTREAMINC_FLAG_URLNOTIFY;
		incl->fNotifyData = in_notify_data;
	}
	TPageDepot_UnlocateItem(self, pix);
	return SLIM_E_OK;
}

static NPError
NSPlugin_GetURL(NPP instance, const char* url, const char* in_target, slim_bool notify, void* notifyData)
{
	TNSPlugin_Instance *plugin_instance;
	TPageDepot *depot;
	TContentRequest req;
	slim_int err;
	slim_char *target;

	target = (in_target == NULL) ? slim_nil : (slim_char *)in_target;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);

	SLIM_DP(("NSPlugin_GetURL url = %s, target = %s, notify = %d", url, target, notify));
	err = TPageDepot_InitRequestForGetPostURL(depot, plugin_instance, (slim_char *)url, target, SLIM_CONTENT_METHOD_GET, &req);
	if(err == SLIM_E_OK){
		err = TPageDepot_GetPostURL(depot, plugin_instance, &req, target, notify, notifyData);
		TContentRequest_Finalize(&req);
	}
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return NPERR_OUT_OF_MEMORY_ERROR;
		return NPERR_GENERIC_ERROR;
	}
	return NPERR_NO_ERROR;
}

NPError
NPN_GetURLNotify(NPP instance, const char* url, const char* in_target, void* notifyData)
{
	return NSPlugin_GetURL(instance, url, in_target, slim_true, notifyData);
}

NPError
NPN_GetURL(NPP instance, const char* url, const char* target)
{
	return NSPlugin_GetURL(instance, url, target, slim_false, NULL);
}

/*
	input: '(name: value eol)* eol post-data'
	return: SLIM_E_OK / SLIM_E_NOMEM / SLIM_E_INVAL
 */
static slim_int
TContentRequest_AddHTTPHeaderAndSetPostData(TContentRequest *self, slim_char *in_str, slim_int in_len)
{
	slim_split_ss ss[3];
	slim_bool found_eol = slim_false;
	TPostData post;
	slim_int err;

	SLIM_SPLIT_SS_SET(ss[0], in_str, in_len);

	while(slim_splboth_eol(ss)) {
		found_eol = slim_true;
		if (ss[1].len <= 0)
			break;
		if (!slim_splboth_char(&ss[1], SLIM_C(':')))
			return SLIM_E_INVAL;
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (!TContentRequest_AddHTTPHeader(self, ss[2].s, ss[2].len, ss[1].s, ss[1].len))
			return SLIM_E_NOMEM;
	}

	SLIM_ASSERT(self->fPostData == slim_nil);
	post = PostData_New(SLIM_POSTDATA_TYPE_ACTUAL, SLIM_CONTENT_POST_URLENCODED);
	if(!post)
		return SLIM_E_NOMEM;
	
	if (found_eol) {
		err = TPostData_SetData(post, ss[0].s, ss[0].len);
	}else{
		err = TPostData_SetData(post, in_str, in_len);
	}
	if(err != SLIM_E_OK){
		TPostData_Delete(post);
		return err;
	}

	self->fPostData = post;
	
	return SLIM_E_OK;
}

NPError
NPN_PostURLNotify(NPP instance, const char* url, const char* in_target, uint32 len,
				  const char* buf, NPBool file, void* notifyData)
{
	TNSPlugin_Instance *plugin_instance;
	TPageDepot *depot;
	TContentRequest req;
	slim_int err;
	slim_char *target;

	if (file) {
		/* Ugh!: not yet */
		SLIM_ASSERT(slim_false);
		return NPERR_GENERIC_ERROR;
	}

	target = (in_target == NULL) ? slim_nil : (slim_char *)in_target;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);

	SLIM_DP(("NPN_PostURLNotify url = %s, target = %s", url, target));
	err = TPageDepot_InitRequestForGetPostURL(depot, plugin_instance, (slim_char *)url, target, SLIM_CONTENT_METHOD_POST, &req);
	if(err == SLIM_E_OK){
		/* just here differs from NPN_PostURL */
		err = TContentRequest_AddHTTPHeaderAndSetPostData(&req, (slim_char*)buf, len);
		if(err == SLIM_E_OK)
			err = TPageDepot_GetPostURL(depot, plugin_instance, &req, target, slim_true, notifyData);
		TContentRequest_Finalize(&req);
	}
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return NPERR_OUT_OF_MEMORY_ERROR;
		return NPERR_GENERIC_ERROR;
	}
	return NPERR_NO_ERROR;
}

NPError
NPN_PostURL(NPP instance, const char* url, const char* in_target, uint32 len,
			const char* buf, NPBool file)
{
	TNSPlugin_Instance *plugin_instance;
	TPageDepot *depot;
	TContentRequest req;
	slim_int err;
	slim_char *target;

	if (file) {
		/* Ugh!: not yet */
		SLIM_ASSERT(slim_false);
		return NPERR_GENERIC_ERROR;
	}

	target = (in_target == NULL) ? slim_nil : (slim_char *)in_target;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);

	SLIM_DP(("NPN_PostURL url = %s, target = %s", url, target));
	err = TPageDepot_InitRequestForGetPostURL(depot, plugin_instance, (slim_char *)url, target, SLIM_CONTENT_METHOD_POST, &req);
	if(err == SLIM_E_OK){
		/* just here differs from NPN_PostURLNotify */
		if(TContentRequest_SetPostDataSS(&req, SLIM_CONTENT_POST_URLENCODED, (slim_char*)buf, len)){
			err = SLIM_E_OK;
		}else{
			err = SLIM_E_NOMEM;
		}
		if(err == SLIM_E_OK)
			err = TPageDepot_GetPostURL(depot, plugin_instance, &req, target, slim_false, slim_nil);
		TContentRequest_Finalize(&req);
	}
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return NPERR_OUT_OF_MEMORY_ERROR;
		return NPERR_GENERIC_ERROR;
	}
	return NPERR_NO_ERROR;
}

const char *
NPN_UserAgent(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;
	/* some plugins call with setting instance to NULL. */
	if (!instance)
		return "";
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fNSPlugin->fUserAgent) 
		return (const char *)plugin_instance->fNSPlugin->fUserAgent;
	else
		return "";
}

void
NPN_Version(int *plugin_major, int *plugin_minor,
		int *netscape_major, int *netscape_minor)
{
	/* Ugh!: version */
	*plugin_major = 0;
	*plugin_minor = 11;
	*netscape_major = 0;	/* (gSlim_NPNFuncs.version >> 8) */
	*netscape_minor = 9;	/* (gSlim_NPNFuncs.version & 0xff) */
}

NPError   NPN_RequestRead(NPStream* stream, NPByteRange* rangeList)
{
	SLIM_ASSERT(slim_false);
	return NPERR_GENERIC_ERROR;
}

NPError   NPN_NewStream(NPP instance, NPMIMEType type,
                const char* target, NPStream** stream)
{
	SLIM_ASSERT(slim_false);
	return NPERR_GENERIC_ERROR;
}

int32   NPN_Write(NPP instance, NPStream* stream, int32 len,
              void* buffer)
{
	SLIM_ASSERT(slim_false);
	return NPERR_GENERIC_ERROR;
}

void
NPN_Status(NPP instance, const char* message)
{
	if (slim_strlen((slim_char*)message) < 100) {
		SLIM_NSP_DP(("%s", message));
	} else {
		SLIM_NSP_DP(("%.*s", 100, message));
	}
}

uint32
NPN_MemFlush(uint32 size)
{
	SLIM_ASSERT(slim_false);
	return 0;
}

void
NPN_ReloadPlugins(NPBool reloadPages)
{
	SLIM_ASSERT(slim_false);
}

JRIEnv *
NPN_GetJavaEnv(void)
{
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

jref
NPN_GetJavaPeer(NPP instance)
{
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

NPError
NPN_GetValue(NPP instance, NPNVariable variable, void *value)
{
	TNSPlugin_Instance *plugin_instance;

	if (variable == NPNVNF3Funcs) {
		plugin_instance = (TNSPlugin_Instance*)instance->ndata;
		*(TNSPluginNF3Funcs**)value = (TNSPluginNF3Funcs *)plugin_instance->fNSPlugin->fNPNF3FuncTable;
		return NPERR_NO_ERROR;
	}
#ifdef SLIM_CONFIG_USE_MEDIA
	switch (variable) {
	case NPNVNFBMBFuncs:
		*(MBFuncs**)value = (MBFuncs*)&cSlim_MBFuncs;
		return NPERR_NO_ERROR;
	case NPNVNFBMBFuncsUserData:
		*(void**)value = (void*)instance;
		return NPERR_NO_ERROR;
	}
#endif /* SLIM_CONFIG_USE_MEDIA */

	SLIM_ASSERT(slim_false);
	return NPERR_GENERIC_ERROR;
}

NPError
NPN_SetValue(NPP instance, NPPVariable variable, void *value)
{
	TNSPlugin_Instance *plugin_instance;

	switch (variable) {
	case NPPVpluginWindowBool:
		plugin_instance = (TNSPlugin_Instance*)instance->ndata;
		plugin_instance->fFlag &= ~SLIM_NSPLUGIN_FLAG_WINDOWLESS;
		if (!value && !plugin_instance->fHidden)
			plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_WINDOWLESS;
		return NPERR_NO_ERROR;
	case NPPVpluginTransparentBool:
		SLIM_DP(("NPPVpluginTransparentBool: %d", (int)value));
		return NPERR_NO_ERROR;
	case NPPVNF3WindowBool:
		plugin_instance = (TNSPlugin_Instance*)instance->ndata;
		SLIM_ASSERT(plugin_instance->fAWSEmbedWindow == slim_nil);
		plugin_instance->fFlag &= ~(SLIM_NSPLUGIN_FLAG_NF3_WINDOW|SLIM_NSPLUGIN_FLAG_NETSCAPE_WINDOW);
		if (value)
			plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_NF3_WINDOW;
		else 
			plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_NETSCAPE_WINDOW;
		return NPERR_NO_ERROR;
	}
	SLIM_ASSERT(slim_false);
	return NPERR_GENERIC_ERROR;
}

void
NPN_InvalidateRect(NPP instance, NPRect *invalidRect)
{
	SLIM_ASSERT(slim_false);
}

void
NPN_InvalidateRegion(NPP instance, NPRegion invalidRegion)
{
	SLIM_ASSERT(slim_false);
}

void
NPN_ForceRedraw(NPP instance)
{
	SLIM_ASSERT(slim_false);
}

/* NetFront Extension API */

TAWSEmbedInterface *
NPN_AWSEmbedInterface(NPP instance)
{
	return ((TNSPlugin_Instance*)(instance)->ndata)->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
}

void *
NPN_LockStream(NPP instance, NPStream *stream, int32 *out_len)
{
	TNSPlugin_Stream *plugin_stream;
	TPageInclusion_NPStream *inclusion_npstream;
	slim_vhandle content;
	void *p;

	plugin_stream = (TNSPlugin_Stream*)stream->ndata;
	inclusion_npstream = TPageDepot_LockItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	SLIM_ASSERT(inclusion_npstream->fStreamContent == slim_nil);
	if(inclusion_npstream->fBase.fContent){
		content = TContent_Content(inclusion_npstream->fBase.fContent);
		p = slim_vhandle_lock(content);
		*out_len = TContent_CurrentLength(inclusion_npstream->fBase.fContent);
	}else{
		p = slim_nil;
		*out_len = 0;
	}
	TPageDepot_UnlockItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	return p;
}

void
NPN_UnlockStream(NPP instance, NPStream *stream)
{
	TNSPlugin_Stream *plugin_stream;
	TPageInclusion_NPStream *inclusion_npstream;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*slim_vhandle content;*/
#else
	slim_vhandle content;
#endif

	plugin_stream = (TNSPlugin_Stream*)stream->ndata;
	inclusion_npstream = TPageDepot_LockItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	SLIM_ASSERT(inclusion_npstream->fStreamContent == slim_nil);
	if(inclusion_npstream->fBase.fContent){
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		TContent_Content(inclusion_npstream->fBase.fContent);
#else
		content = TContent_Content(inclusion_npstream->fBase.fContent);
		slim_vhandle_unlock(content);
#endif
	}
	TPageDepot_UnlockItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
}

void
NPN_SetTimer(NPP instance, int32 in_hz, slim_embed_timer_proc in_proc)
{
	TNSPlugin_Instance *plugin_instance;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	plugin_instance->fTimerProc = in_proc;
	if (in_hz != SLIM_INT_MAX) {
		plugin_instance->fHZ = in_hz;
		plugin_instance->fExpire = slimGetTickCount() + in_hz;
		plugin_instance->fFlag &= ~SLIM_NSPLUGIN_FLAG_IOSLEEP;
	} else {
		plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_IOSLEEP;
	}
}

#ifdef STB_PATCHES_190b
slim_int
NPN_GetTimer(NPP instance)
{
	slim_int timer;
	TNSPlugin_Instance *plugin_instance;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	timer = plugin_instance->fExpire - slimGetTickCount();
	return timer;
}
#endif /*STB_PATCHES_190b*/

void
NPN_KillTimer(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	plugin_instance->fTimerProc = slim_nil;
	plugin_instance->fFlag &= ~SLIM_NSPLUGIN_FLAG_IOSLEEP;
}

TBrowserPane *
NPN_BrowserPane(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	return plugin_instance->fBrowserPane;
}

TContent
NPN_StreamContent(NPP instance, NPStream *stream)
{
	TNSPlugin_Stream *plugin_stream;
	TPageInclusion_NPStream *inclusion_npstream;
	TContent content;

	plugin_stream = (TNSPlugin_Stream*)stream->ndata;
	inclusion_npstream = TPageDepot_LocateItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	SLIM_ASSERT(inclusion_npstream->fStreamContent == slim_nil);
	content = inclusion_npstream->fBase.fContent;
	TPageDepot_UnlocateItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	return content;
}

TStreamContent
NPN_StreamStreamContent(NPP instance, NPStream *stream)
{
	TNSPlugin_Stream *plugin_stream;
	TPageInclusion_NPStream *inclusion_npstream;
	TStreamContent stream_content;

	plugin_stream = (TNSPlugin_Stream*)stream->ndata;
	inclusion_npstream = TPageDepot_LocateItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	SLIM_ASSERT(inclusion_npstream->fBase.fContent == slim_nil);
	stream_content = inclusion_npstream->fStreamContent;
	TPageDepot_UnlocateItem(plugin_stream->fPageDepot, plugin_stream->fInclusion);
	return stream_content;
}

TURLString
NPN_PaneURL(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	return TBrowserPane_URL(plugin_instance->fBrowserPane);
}


#ifdef STB_PATCHES_CLEAN_URL
TURLString
NPN_UnescapePaneURL(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;
	TURLString ret,url;
	slim_char* s ,*out_url;
	slim_bool allocated=slim_false;
	
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	url=TBrowserPane_URL(plugin_instance->fBrowserPane);
	s = TURLString_Lock(url);
	
	out_url=(slim_char*)slim_memory_alloc(slim_strlen(s));
	slim_url_format_unescape_ss(out_url, s, slim_strlen(s));
	
	ret = URLString_NewCS(out_url);
	TURLString_Unlock(url);
	slim_memory_free(out_url);
	
	return ret;
}
#endif /*STB_PATCHES_CLEAN_URL*/

TURLString
NPN_BaseURL(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	return TNetDoc_BaseURL(TBrowserPane_NetDoc(plugin_instance->fBrowserPane));
}

TBrowserPref *
NPN_BrowserPref(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	return TBrowserPane_BrowserPref(plugin_instance->fBrowserPane);
}

TNSPlugin_Class *
NPN_LockClass(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;
	TNSPlugin *plugin;
	slim_pix class_pix;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	plugin = plugin_instance->fNSPlugin;
	class_pix = TNSPlugin_ParentItem(plugin, plugin_instance->fNPInstancePix);
	return TNSPlugin_LockItem(plugin, class_pix);
}

void
NPN_UnlockClass(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;
	TNSPlugin *plugin;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*slim_pix class_pix;*/
#else
	slim_pix class_pix;
#endif

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	plugin = plugin_instance->fNSPlugin;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TNSPlugin_ParentItem(plugin, plugin_instance->fNPInstancePix);
#else
	class_pix = TNSPlugin_ParentItem(plugin, plugin_instance->fNPInstancePix);
	TNSPlugin_UnlockItem(plugin, class_pix);
#endif
}

TBrowser *
NPN_Browser(NPP instance)
{
	return TBrowserPane_Browser(NPN_BrowserPane(instance));
}

/* for AWSEmbedInterface */

static TAWSEmbedWindow
APA_AWSEmbedWindow(NPP instance)
{
	TNSPlugin_Instance *plugin_instance;
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	return plugin_instance->fAWSEmbedWindow;
}

TAWSFont
APA_FindFont(NPP instance, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	TNSPlugin_Instance *plugin_instance;
	TAWSEmbedInterface *embed_if;
	TAWSInterface *aws_if;
	TFontDatabase *db;
	TFontDatabaseFont *db_font;
	TAWSEmbedWindow window;
	TAWSFont font;
	slim_int sz;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		aws_if = plugin_instance->fBrowserPane->fBrowserWindow->fAWSInterface;
		db = aws_if->fFontDatabase;
		sz = TFontDatabase_GetActualFontSize(db, slim_nil, in_font_style->fFontSize);
		db_font = TFontDatabase_FindFont(db, in_font_family, in_font_style, sz, in_charset);
		SLIM_ASSERT(db_font != slim_nil);
		if (db_font->fAWSFont)
			return db_font->fAWSFont;
		font = TBrowserPane_AWSFindFont(plugin_instance->fBrowserPane, db_font, sz, in_font_family, in_font_style, in_charset);
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		window = APA_AWSEmbedWindow(instance);
		if (!window)
			return slim_nil;
		db = embed_if->fFontDatabase;
		sz = TFontDatabase_GetActualFontSize(db, slim_nil, in_font_style->fFontSize);
		db_font = TFontDatabase_FindFont(db, in_font_family, in_font_style, sz, in_charset);
		SLIM_ASSERT(db_font != slim_nil);
		if (db_font->fAWSFont)
			return db_font->fAWSFont;
		SLIM_LOG_FUNCENTER(AWSE, FindFont, 0, ("size=%d fontFamily=%s", sz, in_font_family));
		font = (*embed_if->fFindFontProc)(window, db_font, sz, in_font_family, in_font_style, in_charset);
		SLIM_LOG_FUNCEXIT(("ret=%d", font));
	}
	return font;
}

void
APA_ForgetFont(NPP instance, TAWSFont in_font)
{
	TAWSEmbedInterface *embed_if;
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		TBrowserPane_AWSForgetFont(plugin_instance->fBrowserPane, in_font);
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		SLIM_LOG_FUNCENTER(AWSE, ForgetFont, in_font, (""));
		(*embed_if->fForgetFontProc)(in_font);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
APA_DrawText(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TAWSFont in_font,
	slim_char *in_s, slim_int in_len, slim_int in_charset, 
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
	TColor in_color)
{
	TAWSEmbedInterface *embed_if;
	TNSPlugin_Instance *plugin_instance;
	TDrawTextInfo text_info;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
#ifndef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
		in_x += plugin_instance->fNPWindow->x;
		in_y += plugin_instance->fNPWindow->y;
#endif /* !SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
		TDrawTextInfo_Initialize(&text_info, in_charset, in_x, in_y, in_width, in_height,
			SLIM_AWS_TEXT_DIRECTION_LTR | SLIM_AWS_TEXT_BIDI_NORMAL, 
			0, 0, in_font, in_color);
		TBrowserPane_AWSDrawText(plugin_instance->fBrowserPane, in_dc, in_s, in_len, &text_info);
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		SLIM_LOG_FUNCENTER(AWSE, DrawText, in_dc, ("len=%d %c", in_len, *in_s));
		TDrawTextInfo_Initialize(&text_info, in_charset, in_x, in_y, in_width, in_height,
			SLIM_AWS_TEXT_DIRECTION_LTR | SLIM_AWS_TEXT_BIDI_NORMAL, 
			0, 0, in_font, in_color);
		(*embed_if->fDrawTextProc)(in_window, in_dc, in_s, in_len, &text_info);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
APA_FillRect(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TAWSEmbedInterface *embed_if;
	TNSPlugin_Instance *plugin_instance;
	TRect r;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;

	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		TRect_SetRect(&r, in_r);
#ifndef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
		TRect_Offset(&r, plugin_instance->fNPWindow->x, plugin_instance->fNPWindow->y);
#endif /* !SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
		TBrowserPane_AWSFillRect(plugin_instance->fBrowserPane, in_dc, &r, in_color);
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		SLIM_LOG_FUNCENTER(AWSE, FillRect, in_dc, ("(%d,%d):(%d,%d)", in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));
		(*embed_if->fFillRectProc)(in_window, in_dc, in_r, in_color);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
APA_BitBlt(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,
	TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
	TAWSEmbedInterface *embed_if;
	TNSPlugin_Instance *plugin_instance;
	TRect r;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		TRect_SetRect(&r, in_r);
#ifndef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
		TRect_Offset(&r, plugin_instance->fNPWindow->x, plugin_instance->fNPWindow->y);
#endif /* !SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
#ifdef SLIM_CONFIG_USE_PLATE
		if (TPWSContext_IsEnableDrawMag(plugin_instance->fBrowserPane->fBrowserWindow->fPlateWindowContext)) {
			TBrowserPane_DrawMagBitBlt(plugin_instance->fBrowserPane, in_dc, in_pixmap, in_pixmap->fPixelMapType, &r, in_src_x, in_src_y);
		} else { 
			TBrowserPane_AWSBitBlt(plugin_instance->fBrowserPane, in_dc, in_pixmap, &r, in_src_x, in_src_y);
		}
#else
		TBrowserPane_AWSBitBlt(plugin_instance->fBrowserPane, in_dc, in_pixmap, &r, in_src_x, in_src_y);
#endif
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		SLIM_LOG_FUNCENTER(AWSE, BitBlt, in_dc, ("(%d,%d):(%d:%d)", in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));
		(*embed_if->fBitBltProc)(in_window, in_dc, in_pixmap, in_r, in_src_x, in_src_y);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
APA_InvalRect(NPP instance, TAWSEmbedWindow in_window, TRect *in_r)
{
	TAWSEmbedInterface *embed_if;
	TNSPlugin_Instance *plugin_instance;
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageEmbed *page_embed;
	slim_bool viewable;
	TRect r;
#ifndef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
	NPWindow *npwindow;
#endif /* !SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		pane = plugin_instance->fBrowserPane;
		depot = TBrowserPane_PageDepot(pane);
		page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
		viewable = page_embed->fEmbedFlag & SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE;
		TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);
		if (viewable) {
			TRect_SetRect(&r, in_r);
#ifndef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
			npwindow = plugin_instance->fNPWindow;
			TRect_Offset(&r, npwindow->x, npwindow->y);
#endif /* !SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS */
			TBrowserPane_AWSInvalRect(pane, &r);
		}
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		SLIM_LOG_FUNCENTER(AWSE, InvalRect, 0, (""));
		(*embed_if->fInvalRectProc)(in_window, in_r);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
APA_UpdateWindow(NPP instance, TAWSEmbedWindow in_window)
{
	TAWSEmbedInterface *embed_if;
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	if (plugin_instance->fFlag & SLIM_NSPLUGIN_FLAG_WINDOWLESS) {
		TBrowserPane_AWSUpdatePane(plugin_instance->fBrowserPane);
	} else {
		embed_if = APA_AWSEmbedInterface(instance);
		SLIM_LOG_FUNCENTER(AWSE, UpdateWindow, 0, (""));
		(*embed_if->fUpdateWindowProc)(in_window);
		SLIM_LOG_FUNCEXIT((""));
	}
}

slim_int
APA_MakePluginURL(NPP instance, TURLString *out_url, slim_int *out_charset)
{
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	TPageInclusion_NPStream *inclusion;
	TPageDepot *depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	TPageEmbed *page_embed;
	slim_pix pix;
	TContent content;
	TStreamContent stream_content;
	TURLString request_url;

	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	pix = page_embed->fNPStreamInclusionPix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	}
	inclusion = TPageDepot_LocateItem(depot, pix);
	request_url = inclusion->fBase.fRequestURL;
	content = inclusion->fBase.fContent;
	stream_content = inclusion->fStreamContent;
	TPageDepot_UnlocateItem(depot, pix);

	*out_charset = SLIM_CHARSET_US_ASCII;
	if (stream_content) {
		*out_url = URLString_NewUS(TStreamContent_URL(stream_content));
	} else if (content) {
		*out_url = TContent_MakeURLWithFragment(content);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (*out_url == slim_nil) {
			return SLIM_E_NOMEM;
		}
#endif
	} else {
		/* URL only, no fragment */
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(request_url != slim_nil);
#endif
		*out_url = URLString_NewUS(request_url);
	}

#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (*out_url == slim_nil) {
		return SLIM_E_NOMEM;
	}
#endif
	return SLIM_E_OK;
}

static void
NSPlugin_ReadLength(TElementStyleReader *in_reader, slim_int in_style_name,
	slim_int *out_length_type, slim_int *out_length, slim_int *out_length_origin)
{
    TStyleTuple *tuple;
    slim_int flag;

    *out_length_type = APA_STYLE_AUTO;
	*out_length = 0;
	*out_length_origin = APA_STYLE_ORIGIN_ANON;

    tuple = TElementStyleReader_FindTuple(in_reader, in_style_name);
	if (tuple == slim_nil) {
		*out_length_origin = APA_STYLE_ORIGIN_USERAGENT;
		return;
	}
    flag = tuple->uObject.fFlag;
	/* Ugh!: Now implementation cannot judge origins of styles correctly. */
	switch(flag & SLIM_STYLE_TYPEMASK) {
	case SLIM_STYLE_TYPE_DEFAULT:
	case SLIM_STYLE_TYPE_BROWSER:
		*out_length_origin = APA_STYLE_ORIGIN_USERAGENT;
		break;
	case SLIM_STYLE_TYPE_USER:
		*out_length_origin = APA_STYLE_ORIGIN_USER;
		break;
	case SLIM_STYLE_TYPE_MLATTR:
	case SLIM_STYLE_TYPE_AUTHOR:
	case SLIM_STYLE_TYPE_STYLEATTR:
		*out_length_origin = APA_STYLE_ORIGIN_AUTHOR;
		break;
	}
	switch(tuple->uObject.fEnum) {
	case SLIM_STYLE_ENUM_ANON:
		switch(flag & SLIM_STYLE_UNITMASK) {
		case SLIM_STYLE_UNIT_PX:
			SLIM_ASSERT(tuple->uObject.fType == SLIM_STYLE_TUPLE_INTEGER);
			*out_length = tuple->uScalar.u.Integer;
			*out_length_type = APA_STYLE_PX;
			break;
		case SLIM_STYLE_UNIT_PERCENT:
			SLIM_ASSERT(tuple->uObject.fType == SLIM_STYLE_TUPLE_FLOAT);
			*out_length = SLIM_DECIMAL_FIXED_POINT_INT(tuple->uScalar.u.Float);
			*out_length_type = APA_STYLE_PERCENT;
			break;
		}
		break;
	case SLIM_STYLE_ENUM_AUTO:
		*out_length_type = APA_STYLE_AUTO;
		break;
	}
}

void
APA_GetStyleSize(NPP instance, slim_int *out_width_type, slim_int *out_width, slim_int *out_worigin,
	slim_int *out_height_type, slim_int *out_height, slim_int *out_horigin)
{
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	TPageDepot *depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	TPageOutline *outline = TBrowserPane_PageOutline(plugin_instance->fBrowserPane);
	TPageEditor *editor = TBrowserPane_PageEditor(plugin_instance->fBrowserPane);
	slim_pix page_embed_pix, outline_pix, element_pix;
	TPageEmbed *page_embed;
	TOutlineItem_Element *item;
	TEditorItem_Element *element;
    TElementStyleReader reader;
	TElementStyle *style;
	TElementStyleClass *style_class;

	page_embed_pix = plugin_instance->fPageEmbedPix;
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);
	item = TPageOutline_LocateItem(outline, outline_pix);
	element_pix = item->fEditorElement;
	TPageOutline_UnlocateItem(outline, outline_pix);

    element = TPageEditor_LocateItem(editor, element_pix);
    style = &element->fCurrentStyle;
	style_class = TPageEditor_ElementStyleClass(editor);
	TElementStyleReader_Locate(&reader, style, style_class);
	NSPlugin_ReadLength(&reader, SLIM_STYLE_NAME_WIDTH, out_width_type, out_width, out_worigin);
	NSPlugin_ReadLength(&reader, SLIM_STYLE_NAME_HEIGHT, out_height_type, out_height, out_horigin);
	TElementStyleReader_Unlocate(&reader);
    TPageEditor_UnlocateItem(editor, element_pix);
}

static slim_int
NPlugin_FormatStyle(slim_char *out_s, slim_int in_length_type, slim_int in_length)
{
	slim_int len;

	switch(in_length_type) {
	case APA_STYLE_NONE:
		return 0;
	case APA_STYLE_AUTO:
		return slim_format_ss(out_s, SLIM_T("auto"), 4);
	case APA_STYLE_PX:
		len = slim_format_int(out_s, in_length);
		len += slim_format_ss(out_s + len, SLIM_T("px"), 2);
		return len;
	case APA_STYLE_PERCENT:
		len = slim_format_int(out_s, in_length);
		len += slim_format_ss(out_s + len, SLIM_T("%"), 1);
		return len;
	default:
		return 0;
	}
}

slim_int
APA_SetStyleSize(NPP instance, slim_int in_width_type, slim_int in_width,
	slim_int in_height_type, slim_int in_height)
{
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	TPageDepot *depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	TPageMaker *pmaker = TBrowserPane_PageMaker(plugin_instance->fBrowserPane);
	slim_pix page_embed_pix, outline_pix;
	TPageEmbed *page_embed;
	slim_char buf[11 + 2] /* integer + 'px' */;
	slim_int len, err;

	page_embed_pix = plugin_instance->fPageEmbedPix;
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);

	err = SLIM_E_OK;
	if (in_width_type != APA_STYLE_NONE) {
		len = NPlugin_FormatStyle(&buf[0], in_width_type, in_width);
		err = TPageMaker_SetStyleProperty(pmaker, outline_pix, SLIM_TOKEN_CSSP_width, &buf[0], len, SLIM_CHARSET_US_ASCII, slim_false, slim_nil);
	}
	if (in_height_type != APA_STYLE_NONE) {
		len = NPlugin_FormatStyle(&buf[0], in_height_type, in_height);
		err = TPageMaker_SetStyleProperty(pmaker, outline_pix, SLIM_TOKEN_CSSP_height, &buf[0], len, SLIM_CHARSET_US_ASCII, slim_false, slim_nil);
	}
	return err;
}

#ifdef STB_PATCHES_190
slim_int APA_SetStylePosition(NPP instance, slim_int in_x_type, slim_int in_x, slim_int in_y_type, slim_int in_y)
{
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	TPageDepot *depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	TPageMaker *pmaker = TBrowserPane_PageMaker(plugin_instance->fBrowserPane);
	slim_pix page_embed_pix, outline_pix;
	TPageEmbed *page_embed;
	slim_char buf[11 + 2] /* integer + 'px' */;
	slim_int len, err;
	
	page_embed_pix = plugin_instance->fPageEmbedPix;
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);
	
	err = SLIM_E_OK;
	if (in_x_type != APA_STYLE_NONE) {
		len = NPlugin_FormatStyle(&buf[0], in_x_type, in_x);
		err = TPageMaker_SetStyleProperty(pmaker, outline_pix, SLIM_TOKEN_CSSP_left, &buf[0], len, SLIM_CHARSET_US_ASCII, slim_false, slim_nil);
	}
	if (in_y_type != APA_STYLE_NONE) {
		len = NPlugin_FormatStyle(&buf[0], in_y_type, in_y);
		err = TPageMaker_SetStyleProperty(pmaker, outline_pix, SLIM_TOKEN_CSSP_top, &buf[0], len, SLIM_CHARSET_US_ASCII, slim_false, slim_nil);
	}
	return err;
}
#endif /* STB_PATCHES_190 */

slim_bool
APA_GetWindowRect(NPP instance, TRect *out_rect)
{
	TNSPlugin_Instance *plugin_instance;

	SLIM_ASSERT(out_rect != slim_nil);

	plugin_instance = (TNSPlugin_Instance *)instance->ndata;

	SLIM_ASSERT(plugin_instance != slim_nil);
	SLIM_ASSERT(plugin_instance->fNSPlugin != slim_nil);
	SLIM_ASSERT(plugin_instance->fNPInstancePix != slim_pix_nil);

	return TNSPlugin_InstanceRect(plugin_instance->fNSPlugin,
		plugin_instance->fNPInstancePix, out_rect, slim_nil);
}

void
APA_GetViewportRect(NPP instance, TRect *out_rect)
{
	TBrowserPane *pane;
	TPageLayout *layout;

	SLIM_ASSERT(out_rect != slim_nil);

	pane = APA_BrowserPane(instance);
	layout = &pane->fPageLayout;

	TRect_SetXYWH(out_rect, layout->fDisplayLeft, layout->fDisplayTop,
		TPageLayout_ContentWidth(layout), TPageLayout_ContentHeight(layout));
}

void
APA_SetCursorShape(NPP instance, slim_int in_shape, slim_opaque in_userdata)
{
	TNSPlugin_Instance *plugin_instance;
	TBrowserPane *pane;
	TPageEditor *editor;

	plugin_instance = (TNSPlugin_Instance *)instance->ndata;

	SLIM_ASSERT(plugin_instance != slim_nil);

	plugin_instance->fCursorShape = in_shape;
	plugin_instance->fCursorUserData = in_userdata;
	plugin_instance->fFlag |= SLIM_NSPLUGIN_FLAG_CURSOR_DIRTY;

	pane = APA_BrowserPane(instance);
	editor = TBrowserPane_PageEditor(pane);

	if (pane->fBrowserWindow->fCursorPane == pane &&
		editor->fCursorPluginPix == plugin_instance->fNPInstancePix) {
		SLIM_ASSERT(editor->fCursorPageInputPix == slim_pix_nil);
		TPageEditor_SetCursorContextShape(editor, slim_pix_nil,
			plugin_instance->fNPInstancePix, in_shape, in_userdata);
	}
}
