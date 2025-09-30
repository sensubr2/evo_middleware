/*
	slim_page_depot.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/libwww.h>

/* declare */
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
static slim_bool TPageDepot_InitURLVirusChecker(TPageDepot *self, slim_int in_method);
#endif

#ifdef STB_PATCHES_SOP_WHITE_LIST
extern void EBL_addWhiteFile(slim_pix self,slim_char *in_url_string);
extern slim_int EBL_whiteFilesListLenght(slim_pix self);
extern void EBL_deleteWhiteFile(slim_pix self,slim_char *in_url_string);
extern slim_pix EBL_getFirstWhiteFilePix(slim_pix self);
extern slim_pix EBL_getLastWhiteFilePix(slim_pix self);
extern slim_pix EBL_getNextWhiteFilePix(slim_pix self,slim_pix in_pix);
extern slim_char* EBL_getWhiteFile(slim_pix self,slim_pix in_pix);
extern void EBL_removeAllWhiteList(slim_pix self);
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST
extern void EBL_enableBlackList(slim_pix self,slim_bool in_enable);
extern slim_bool EBL_isBlackListEnabled(slim_pix self);
extern void EBL_addBlackFile(slim_pix self,slim_char *in_url_string);
extern slim_int EBL_blackFilesListLenght(slim_pix self);
extern void EBL_deleteBlackFile(slim_pix self,slim_char *in_url_string);
extern slim_pix EBL_getFirstBlackFilePix(slim_pix self);
extern slim_pix EBL_getLastBlackFilePix(slim_pix self);
extern slim_pix EBL_getNextBlackFilePix(slim_pix self,slim_pix in_pix);
extern slim_char* EBL_getBlackFile(slim_pix self,slim_pix in_pix);
extern void EBL_removeAllBlackList(slim_pix self);
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

static void TPageDepot_InclusionObjectProgress(TPageDepot *self, slim_pix in_incl_pix, TPageInclusion_Object *in_inclusion);
/* variable */
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
extern slim_int gMemAlt_MemAllocatedType;
#endif

static SLIM_ROM slim_int cSlim_Depot_InclusionSizeTable[SLIM_PAGEINCL_TYPES] = {
	sizeof(TPageInclusion_Image),
	sizeof(TPageInclusion_NPStream),
	sizeof(TPageInclusion_Stylesheet),
	sizeof(TPageInclusion_Script),
	sizeof(TPageInclusion_Object),
	sizeof(TPageInclusion_Anonymous),
	0,
};

static SLIM_ROM slim_char cSlim_Depot_DefaultAltCStr[] = {
	SLIM_C('i'), SLIM_C('m'), SLIM_C('a'), SLIM_C('g'), SLIM_C('e'), SLIM_C('\0'),
};

#define PageInclusion_ObjectSize(type) ((0 <= (type) && (type) < SLIM_PAGEINCL_TYPES) ? cSlim_Depot_InclusionSizeTable[(type)] : -1)

#ifdef SLIM_CONFIG_FONTFAMILY_IGNORECASE
#define slim_compare_fontfamily_fs(fs1, fs2)			(TFixedString_IEqualFS((fs1),(fs2)))
#define slim_compare_fontfamily_ss(s1, len1, s2, len2)	(slim_ss_istreq_ss((s1),(len1),(s2),(len2)))
#else
#define slim_compare_fontfamily_fs(fs1, fs2)			(TFixedString_EqualFS((fs1),(fs2)))
#define slim_compare_fontfamily_ss(s1, len1, s2, len2)	(slim_ss_streq_ss((s1),(len1),(s2),(len2)))
#endif


#ifdef SLIM_CONFIG_DEBUG_LOG
/*
 * SLIM_PAGEINCL_TYPE_XXX : defined in <slim/www/depot.h>
 *   SLIM_PAGEINCL_TYPE_BASE = -1, SLIM_PAGEINCL_TYPE_IMAGE = 0, ...
 *
 */

static slim_char* slimGetInclTypeName(slim_int in_type)
{
	switch (in_type) {
	case SLIM_PAGEINCL_TYPE_BASE: return SLIM_T("BASE");
	case SLIM_PAGEINCL_TYPE_IMAGE: return SLIM_T("IMAGE");
	case SLIM_PAGEINCL_TYPE_NSP_STREAM: return SLIM_T("NSP_STREAM");
	case SLIM_PAGEINCL_TYPE_STYLESHEET: return SLIM_T("STYLESHEET");
	case SLIM_PAGEINCL_TYPE_SCRIPT: return SLIM_T("SCRIPT");
	case SLIM_PAGEINCL_TYPE_OBJECT: return SLIM_T("OBJECT");
	case SLIM_PAGEINCL_TYPE_ANON: return SLIM_T("ANON");
	case SLIM_PAGEINCL_TYPE_NSPLUGIN: return SLIM_T("NSPLUGIN");
	default:
		break;
	}
	return SLIM_T("Unknown");
}

/*
 * SLIM_IMAGEINC_XXX : defined in <slim/private/www/depot.h>
 */

static slim_char* slimGetImageInclStateName(slim_int in_state)
{
	switch (in_state) {
	case SLIM_IMAGEINC_DORMANT: return SLIM_T("DORMANT");
	case SLIM_IMAGEINC_NEEDOPEN: return SLIM_T("NEEDOPEN");
	case SLIM_IMAGEINC_NEEDCONTENTTYPE: return SLIM_T("NEEDCONTENTTYPE");
	case SLIM_IMAGEINC_NEEDSIZE: return SLIM_T("NEEDSIZE");
	case SLIM_IMAGEINC_NEEDDECODE: return SLIM_T("NEEDDECODE");
	case SLIM_IMAGEINC_PROGRESS: return SLIM_T("PROGRESS");
	default:
		break;
	}
	return SLIM_T("Unknown");
}
#endif

/* function */

static slim_int
slim_depot_https_incl_callback(TBrowserPane *in_pane, TURLString in_url, TURLString in_referer)
{
	/*
			in_url	http;	https:
		in_referer
		http:		O		O
		https:		X		O
	*/
	if (TURLString_IsHTTPS(in_referer) && !TURLString_IsHTTPS(in_url)) {
		if (!TBrowser_PostError(in_pane->fBrowserWindow->fApp, SLIM_BROWSER_ERROR_TYPE_INCLUSION, in_pane, 
				SLIM_BROWSER_ERROR_MIXEDSECURETYPE, in_url, 0))
			return SLIM_PAGEINCL_E_ERROR;
		return SLIM_PAGEINCL_E_INVAL;
	}

	return SLIM_PAGEINCL_E_NEW;
}

void
PageDepot_ConvertToDOMKeyEvent_Default(TBrowserPane *in_pane, TPageEvent *in_event,
	slim_int *out_dom_key_code, slim_int *out_dom_char_code, slim_int *out_modifiers)
{
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_KEYPRESS) {
		*out_dom_key_code = *out_dom_char_code = in_event->u.Key.fKeyChar;
	} else {
		if (in_event->u.Key.fKeyCode == SLIM_VK_ENTER) {
			/* Other browsers uses 0x000D for ENTER key */
			*out_dom_key_code = 0x000D;
		} else {
			*out_dom_key_code = in_event->u.Key.fKeyCode - SLIM_VKBASE;
		}
		*out_dom_char_code = 0;
	}
	*out_modifiers = in_event->u.Key.fModifiers;
}

/* 
   font cache related:
   if the target has many fonts and can create many instances of them,
   enable following codes by specifying:
*/

/* get one item from font cache if available. */
/* if not available, returns slim_nil. */
static slim_pix
TPageDepot_GetItemFromFont(TPageDepot *self, TFixedString in_font_family, TFontStyle *in_font_style,
		slim_int in_actual_size, slim_decimal_fixed_point in_fp_actual_size, slim_int in_charset)
{
	slim_pix found_pix;
	TPageFont *font;
	TFontStyle *style;
	TDepotTree *tree;
	TDepotTreeVisit visit;

	found_pix = slim_pix_nil;
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageFontList, &visit)) {
		for (font = TDepotTree_VisitFirstChild(tree, &visit); font; font = TDepotTree_VisitNext(tree, &visit)) {
			style = &font->fFontStyle;
			if (in_fp_actual_size > 0) {
				if (!(font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) ||
					(slim_decimal_fixed_point)font->fActualSize != in_fp_actual_size)
					continue;
			} else {
				if ((font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) ||
					(slim_int)font->fActualSize != in_actual_size)
					continue;
			}
			if (style->fFontSize		!= in_font_style->fFontSize ||
				style->fFontWeight		!= in_font_style->fFontWeight ||
				style->fFontStyle		!= in_font_style->fFontStyle ||
				((font->fFontFamily || in_font_family) &&
				 (!font->fFontFamily || !in_font_family ||
				  !slim_compare_fontfamily_fs(font->fFontFamily, in_font_family))) ||
				style->fFontSizeAdjust	!= in_font_style->fFontSizeAdjust ||
				style->fFontStretch		!= in_font_style->fFontStretch ||
				style->fFontVariant		!= in_font_style->fFontVariant)
				continue;

			found_pix = visit.fIndex;
			break;
		}
	}
	TDepotTree_EndVisit(tree, &visit);

	return found_pix;
}

/*
 * PageInclusion
 */

slim_pix
TPageDepot_ForeachInclusion(TPageDepot *self, slim_pix in_start, TPageInclForeachArg *in_arg)
{
	TPageInclusion *incl;
	TPageInclusion_Image *imgincl;
	slim_pix cur, next, found;

	if(!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return slim_pix_nil;

	cur = in_start;
	if (!in_start)
		cur = TPageDepot_FirstChild(self, self->fPageInclusionList);

	found = slim_pix_nil;
	while (cur != slim_pix_nil) {
		next = TPageDepot_NextItem(self, cur);
		switch(in_arg->fType){
		case SLIM_PAGEINCL_FOREACH_FIND:
			incl = TPageDepot_LocateItem(self, cur);
			if (incl->fInclusionType != in_arg->u.Find.fInclType) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (!incl->fRequestURL || !in_arg->u.Find.fURL) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (TURLString_EqualUS(incl->fRequestURL, in_arg->u.Find.fURL)) {
				found = cur;
			}
			TPageDepot_UnlocateItem(self, cur);
			break;
		case SLIM_PAGEINCL_FOREACH_FIND_REQ:
			incl = TPageDepot_LocateItem(self, cur);
			if (!incl->fRequestURL || !in_arg->u.Find.fURL) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (!TURLString_EqualUS(incl->fRequestURL, in_arg->u.Find.fURL)) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (incl->fContent == slim_nil && !TPageInclusion_IsWaitForReply(incl)) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (incl->fInclusionType == in_arg->u.Find.fInclType ||
			   (incl->fInclusionType == SLIM_PAGEINCL_TYPE_BASE &&
			    (incl->fOriginalType == in_arg->u.Find.fInclType ||
			     incl->fOriginalType == SLIM_PAGEINCL_TYPE_OBJECT))
				){
				found = cur;
			}
			TPageDepot_UnlocateItem(self, cur);
			break;
		case SLIM_PAGEINCL_FOREACH_FIND_IMG:
			incl = TPageDepot_LocateItem(self, cur);
			if (incl->fInclusionType != SLIM_PAGEINCL_TYPE_IMAGE) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (!incl->fRequestURL || !in_arg->u.FindImg.fURL) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if(!TURLString_EqualUS(incl->fRequestURL, in_arg->u.FindImg.fURL)) {
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			imgincl = (TPageInclusion_Image *)incl;
			if (imgincl->fState != SLIM_IMAGEINC_NEEDOPEN && in_arg->u.FindImg.fLoaded){
				found = cur;
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			if (imgincl->fState == SLIM_IMAGEINC_NEEDOPEN && in_arg->u.FindImg.fNotLoaded){
				found = cur;
				TPageDepot_UnlocateItem(self, cur);
				break;
			}
			TPageDepot_UnlocateItem(self, cur);
			break;
		case SLIM_PAGEINCL_FOREACH_SHARE:
			incl = TPageDepot_LockItem(self, cur);
			if (!(incl->fInclFlag & SLIM_PAGEINCL_FLAG_WAIT_SHARE)) {
				TPageDepot_UnlockItem(self, cur);
				break;
			}
			if (!incl->fRequestURL || !in_arg->u.Share.fURL) {
				TPageDepot_UnlockItem(self, cur);
				break;
			}
			if (!TURLString_EqualUS(incl->fRequestURL, in_arg->u.Share.fURL)) {
				TPageDepot_UnlockItem(self, cur);
				break;
			}
			if (incl->fInclusionType != in_arg->u.Share.fInclType &&
				(incl->fInclusionType != SLIM_PAGEINCL_TYPE_BASE ||
				 (incl->fOriginalType != in_arg->u.Share.fInclType &&
				  incl->fOriginalType != SLIM_PAGEINCL_TYPE_OBJECT))) {
				TPageDepot_UnlockItem(self, cur);
				break;
			}
			incl->fInclFlag &= ~SLIM_PAGEINCL_FLAG_WAIT_SHARE;
			SLIM_ASSERT(incl->fContent == slim_nil);
			if(in_arg->u.Share.fContent != slim_nil) {
				incl->fContent = TContent_Duplicate(in_arg->u.Share.fContent);
				if(incl->fContent == slim_nil) {
					found = cur;
					TPageDepot_UnlockItem(self, cur);
					break;
				}
				TBrowserWindow_IncrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, incl->fContent);
			}
			TPageDepot_UnlockItem(self, cur);
			break;
		}
		if (found != slim_pix_nil)
			break;
		cur = next;
	}
	return found;
}

slim_pix
TPageDepot_InclusionList_Foreach(TPageDepot *self, slim_pix in_start, PageInclusionList_ForeachProc in_proc, slim_opaque in_arg)
{
	TPageInclusion *incl;
	slim_pix cur, next, found;

	if(!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return slim_pix_nil;

	cur = in_start;
	if (!in_start)
		cur = TPageDepot_FirstChild(self, self->fPageInclusionList);

	found = slim_pix_nil;
	while (cur){
		next = TPageDepot_NextItem(self, cur);
		incl = TPageDepot_LockItem(self, cur);
		if((*in_proc)(cur, incl, in_arg) == SLIM_FOREACH_E_BREAK)
			found = cur;
		TPageDepot_UnlockItem(self, cur);
		if(found)
			break;
		cur = next;
	}
	return found;
}

slim_pix
TPageDepot_FindInclusionX(TPageDepot *self, slim_int in_type, TURLString in_url, slim_bool in_allow_reuse)
{
	TPageInclForeachArg arg;

	if (!in_url)
		return slim_pix_nil;
	arg.fType = in_allow_reuse ? SLIM_PAGEINCL_FOREACH_FIND_REQ : SLIM_PAGEINCL_FOREACH_FIND;
	arg.u.Find.fURL = in_url;
	arg.u.Find.fInclType = in_type;

	return TPageDepot_ForeachInclusion(self, slim_pix_nil, &arg);
}

slim_int
TPageDepot_RestartInclusion(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_inclusion, slim_int in_flag)
{
	TContentRequest req;
	slim_int err;
	TContentClass *contcls = &TPageDepot_Browser(self)->fContentClass;

	if (!in_inclusion->fContent){
		slim_int charset = TBrowserPane_OriginalCharSet(self->fPane);
		if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
			charset = SLIM_CHARSET_UTF_8;
		}
		err = TContentRequest_I18NInitializeUS(&req, contcls, in_flag,
			SLIM_CONTENT_METHOD_GET, TBrowserPane_URL(self->fPane), in_inclusion->fRequestURL,
			charset, self->fPane->fContent);
	}else{
		if (!(in_inclusion->fInclFlag & SLIM_PAGEINCL_FLAG_CONTENT_DONE)){
			in_inclusion->fInclFlag |= SLIM_PAGEINCL_FLAG_CONTENT_DONE;
			TBrowserWindow_DecrInclDocProgressCount(
				self->fPane->fBrowserWindow, self->fPane, in_inclusion->fContent);
		}
		TContent_Abort(in_inclusion->fContent);

		err = TContentRequest_InitializeByContent(&req, in_flag, in_inclusion->fContent);
	}
	if (err != SLIM_E_OK)
		return err;

	/* reopen content */
	TBrowserPane_InitContentRequest(self->fPane, &req);
	if(in_inclusion->fContent)
		TContent_Close(in_inclusion->fContent);
	in_inclusion->fContent = slim_nil;
	err = Content_Open(self->fPane->fClass->fContentClass, &req, &in_inclusion->fContent);
	TContentRequest_Finalize(&req);
	if (err != SLIM_E_OK)
		return err;

	in_inclusion->fInclFlag &= ~SLIM_PAGEINCL_FLAG_CONTENT_DONE;
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
	in_inclusion->fInclFlag &= ~SLIM_PAGEINCL_FLAG_DELETE_CONTENT;
#endif
	TBrowserWindow_IncrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, in_inclusion->fContent);
	return SLIM_E_OK;
}

slim_int
TPageDepot_GetInclusionType(TPageDepot *self, slim_pix in_pix)
{
	TPageInclusion *incl;
	slim_int type;
	incl = TPageDepot_LocateItem(self, in_pix);
	type = incl->fInclusionType;
	TPageDepot_UnlocateItem(self, in_pix);
	return type;
}

slim_bool
TPageDepot_ChangeInclusionTypeX(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_incl, slim_int in_type)
{
	TPageInclusion *incl;
	slim_bool ok;
	slim_int orig_size, req_size;

	if(in_incl)
		incl = in_incl;
	else
		incl = TPageDepot_LocateItem(self, in_pix);

	if(incl->fInclusionType == (slim_short)in_type)
		ok = slim_true;
	else if(in_type == SLIM_PAGEINCL_TYPE_BASE)
		ok = slim_true;
	else{
		req_size = PageInclusion_ObjectSize(in_type);
		orig_size = PageInclusion_ObjectSize(incl->fOriginalType);
		ok = (req_size <= orig_size);
	}

	if(ok){
		incl->fInclusionType = (slim_short)in_type;
		switch(in_type){
		case SLIM_PAGEINCL_TYPE_IMAGE:
			self->fFlag |= SLIM_DEPOT_PANEHAS_IMAGE;
			break;
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			self->fFlag |= SLIM_DEPOT_PANEHAS_NSP_STREAM;
			break;
		case SLIM_PAGEINCL_TYPE_STYLESHEET:
			self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_CSS;
			break;
		case SLIM_PAGEINCL_TYPE_SCRIPT:
			self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_SCRIPT;
			break;
		}
	}

	if(!in_incl)
		TPageDepot_UnlocateItem(self, in_pix);
	return ok;
}

slim_int
TPageDepot_NewInclusion(TPageDepot *self, slim_int in_type, TURLString in_req_url, TContent in_cont, slim_int in_incl_flag, slim_pix *out_pix)
{
	slim_pix pix;
	slim_int objsize;
	TPageInclusion *incl;
	TURLString url;

	*out_pix = slim_pix_nil;
	objsize = PageInclusion_ObjectSize(in_type);
	if(objsize < 1)
		return SLIM_E_INVAL;

	pix = TPageDepot_NewItem(self, objsize);
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	if(in_req_url) {
		url = URLString_NewUS(in_req_url);
	} else {
		url = URLString_NewSS(slim_nil, 0);
		if(!url){
			TPageDepot_RemoveItem(self, pix);
			return SLIM_E_NOMEM;
		}
	}
#endif
	incl = TPageDepot_LockItem(self, pix);
	incl->fOriginalType = (slim_short)in_type;
	incl->fInclusionType = SLIM_PAGEINCL_TYPE_BASE;
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if(in_req_url)
		url = URLString_NewUS(in_req_url);
	else
		url = URLString_NewSS(slim_nil, 0);
#endif
	incl->fRequestURL = url;
	incl->fContent = in_cont;
	incl->fVirusFlag = SLIM_FLAG_NONE;
	incl->fInclFlag = in_incl_flag;
	TPageDepot_UnlockItem(self, pix);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if(!url){
		TPageDepot_RemoveItem(self, pix);
		return SLIM_E_NOMEM;
	}
#endif
	TPageDepot_ChainChildLast(self, self->fPageInclusionList, pix);
	*out_pix = pix;
	return SLIM_E_OK;
}

static slim_int TPageDepot_CheckVirusURL(TPageDepot *self, TContentRequest *in_req);

slim_int
TPageDepot_RequestInclusionContent(TPageDepot *self, TContentRequest *in_req,
	slim_int in_incl_type, slim_int in_mimetype, slim_pix in_incl_pix)
{
	TURLString url, pane_url;
	slim_int req_flag, err;
	TContent content;
	TPageInclusion *incl;

	url = TContentRequest_URL(in_req);
	pane_url = TBrowserPane_URL(self->fPane);
	if ((TURLString_IsHTTPS(url) || TURLString_IsHTTPS(pane_url)) && self->fClass->fHTTPSInclCallback) {
		slim_int result;
		result = (*self->fClass->fHTTPSInclCallback)(self->fPane, url, pane_url);
		if (result != SLIM_PAGEINCL_E_NEW) {
			return (result == SLIM_PAGEINCL_E_ERROR) ? SLIM_E_NOMEM : SLIM_E_INVAL;
		}
	}

	/* modify request flag */
	req_flag = TContentRequest_Flag(in_req);

	/* Ugh!: UGGGGGHHHHHH!!!!! caller is not always *ML page !!!!!! possibility of SECURITY VIOLATION !!!!!!!!! */
	/* Ugh!: history back/forw should be assigned for history only contents */
	req_flag |= SLIM_CONTENT_BY_INCLUSION | (TBrowserPane_By(self->fPane) & SLIM_CONTENT_BY_HISTORY);

	if ((req_flag & SLIM_CONTENT_CACHEMASK) == SLIM_CONTENT_CACHE_INHERIT) {
		/* inherit pane's cache mode */
		req_flag = (req_flag & ~SLIM_CONTENT_CACHEMASK) | TBrowserPane_CacheMode(self->fPane);
	}
	if (self->fPane->fPaneFlag & SLIM_PANE_ABORT_CONTENT) {
		/* if page is aborted, treat as cache only */
		req_flag = (req_flag & ~SLIM_CONTENT_CACHEMASK) | SLIM_CONTENT_CACHE_CACHEONLY;
	}
	if (self->fInvokerInfo.fInvoker != SLIM_INVOKER_NOT_SCRIPT)
		req_flag |= SLIM_CONTENT_BY_SCRIPT;

	TContentRequest_SetFlag(in_req, req_flag);
	TBrowserPane_InitContentRequest(self->fPane, in_req);

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	err = TPageDepot_CheckVirusURL(self, in_req);
	if (err > 0) {
		incl = TPageDepot_LocateItem(self, in_incl_pix);
		TPageInclusion_SetVirusLevel(incl, err);
		incl->fOpenFlag = req_flag; /* for restarting inclusion */
		TPageDepot_UnlocateItem(self, in_incl_pix);
		self->fVirusFlag |= SLIM_DEPOT_HAS_VIRUS;
		self->fVirusFlag &= ~SLIM_DEPOT_DONE_VIRUSCHECK;
		self->fVirusFlag &= ~SLIM_DEPOT_POSTED_VIRUSCHKLOG;
		return SLIM_E_OK;
	} else if (err != SLIM_E_OK) {
		return err;
	}
#endif
	if (self->fClass->fOpenInclusion != slim_nil) {
		err = (*self->fClass->fOpenInclusion)(self, in_req, in_incl_type, in_mimetype, in_incl_pix, &content);
	} else {
		err = Content_Open(self->fPane->fClass->fContentClass, in_req, &content);
	}
	if (err == SLIM_E_OK) {
		incl = TPageDepot_LocateItem(self, in_incl_pix);
		incl->fContent = content;
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
		incl->fInclFlag &= ~SLIM_PAGEINCL_FLAG_DELETE_CONTENT;
#endif
		TPageDepot_UnlocateItem(self, in_incl_pix);
		if(content) {
			TBrowserWindow_IncrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, content);
		}
	}
	return err;
}

/* returns SLIM_PAGEINCL_E_INVAL, SLIM_PAGEINCL_E_ERROR, SLIM_PAGEINCL_E_FOUND or SLIM_PAGEINCL_E_NEW */
slim_int
TPageDepot_RequestInclusion(TPageDepot *self, TContentRequest *in_req,
	slim_int in_incl_type, slim_int in_mimetype, slim_int in_share_mode, slim_pix *out_pix)
{
	slim_int err, err2;
	slim_pix found_pix;
	TURLString url;
	TContent content;
	TPageInclusion *incl;
	slim_int flag;
	slim_bool wait_share;
	slim_bool request_content;
	slim_int scheme_id;
	slim_int ref_scheme_id,error=0;
#ifdef STB_PATCHES_SOP_WHITE_LIST
	slim_pix pix;
	slim_char *url2,*file;
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST
	#ifndef  STB_PATCHES_SOP_WHITE_LIST
		slim_pix pix;
		slim_char *url2,*file;
	#endif /*STB_PATCHES_SOP_WHITE_LIST*/
	slim_int bl_err = slim_false;
#endif /*STB_PATCHES_SOP_BLACK_LIST*/
	//hEBL ebl;
/* !! CAUTION !!
 * DO NOT write any inclusion-type dependent code in this function !!
 */

/* MEMO:
 * in_incl_type shold be in_obj_size.
 * TPageInclForeachArg shold be prepared by caller.
 */

#ifdef STB_PATCHES_SOP_WHITE_LIST
	url2=TURLString_Locate(in_req->fURL);
	
	pix=EBL_getFirstWhiteFilePix((slim_pix)self->fPane->fBrowserWindow->fUserData);
	if(pix){
		/*if there is something on list we check it */
		while(pix){
			file=EBL_getWhiteFile((slim_pix)self->fPane->fBrowserWindow->fUserData,pix);
			if(slim_strncmp(url2,file,slim_strlen(file))==0){ /*strncmp return value has to be 0 (matches)*/
				/*it is on list and matches the white file/url*/
				error=0;/*no error*/
				break;/*out of while loop*/
			}
			else{
				/*it is on the list but no match*/
				scheme_id = in_req->fSchemeID;	
				if (scheme_id == SLIM_URL_SCHEME_FILEP) {
					ref_scheme_id = URLSchemeInfo_URLSchemeID(TBrowser_URLSchemeInfoClass(TPageDepot_Browser(self)), 
						TContent_URL(in_req->fRefererContent));
					if (ref_scheme_id != SLIM_URL_SCHEME_FILEP) {
						error= SLIM_PAGEINCL_E_INVAL;
						/*this file has access denied check next one on list it may match*/ 
					}
				}
			}
			pix=EBL_getNextWhiteFilePix((slim_pix)self->fPane->fBrowserWindow->fUserData,pix);
		}
		if(error==SLIM_PAGEINCL_E_INVAL)/*No match found and error was registered- access denied*/
			return error;
	}
	else{
		/*list is empty check normal*/
		scheme_id = in_req->fSchemeID;	
		if (scheme_id == SLIM_URL_SCHEME_FILEP) {
			ref_scheme_id = URLSchemeInfo_URLSchemeID(TBrowser_URLSchemeInfoClass(TPageDepot_Browser(self)), 
				TContent_URL(in_req->fRefererContent));
			if (ref_scheme_id != SLIM_URL_SCHEME_FILEP) {
				return SLIM_PAGEINCL_E_INVAL;
			}
		}
	}
#else 
	scheme_id = in_req->fSchemeID;	
	if (scheme_id == SLIM_URL_SCHEME_FILEP) {
		ref_scheme_id = URLSchemeInfo_URLSchemeID(TBrowser_URLSchemeInfoClass(TPageDepot_Browser(self)), 
			TContent_URL(in_req->fRefererContent));
		if (ref_scheme_id != SLIM_URL_SCHEME_FILEP) {
			return SLIM_PAGEINCL_E_INVAL;
		}
	}
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST
	if(EBL_isBlackListEnabled((slim_pix)self->fPane->fBrowserWindow->fUserData))
	{
	url2=TURLString_Locate(in_req->fURL);
	
	pix=EBL_getFirstBlackFilePix((slim_pix)self->fPane->fBrowserWindow->fUserData);
	if(pix){
		/*if there is something on list we check it */
		while(pix){
			file=EBL_getBlackFile((slim_pix)self->fPane->fBrowserWindow->fUserData,pix);
			if(slim_strncmp_nocase(url2,file,slim_strlen(file))==0){ /*strncmp return value has to be 0 (matches)*/
				/*it is on list and matches the black file/url*/
				bl_err=slim_false;/*no error*/
				break;/*out of while loop*/
			}else /*access denied !!! if this not matching the black list check further*/
				bl_err= slim_true;

			pix=EBL_getNextBlackFilePix((slim_pix)self->fPane->fBrowserWindow->fUserData,pix);
		}
			if(bl_err) {/*something on the list but no match */
				TBrowser_PostContentError(self->fPane->fBrowserWindow->fApp, self->fPane, SLIM_CONTENT_E_NO_CONTENT_INCLUSION, -1, in_req->fURL, 0, slim_false, slim_false);
				TURLString_Unlock(in_req->fURL);
				return SLIM_PAGEINCL_E_INVAL;
			}

		}else{ /*access denied !!! if this is not on the black list */
			TBrowser_PostContentError(self->fPane->fBrowserWindow->fApp, self->fPane, SLIM_CONTENT_E_NO_CONTENT_INCLUSION, -1, in_req->fURL, 0, slim_false, slim_false);
			TURLString_Unlock(in_req->fURL);
		return SLIM_PAGEINCL_E_INVAL;
		}
	}
#endif /*STB_PATCHES_SOP_BLACK_LIST*/


#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	if (scheme_id == SLIM_URL_SCHEME_DVB) {
		ref_scheme_id = URLSchemeInfo_URLSchemeID(TBrowser_URLSchemeInfoClass(TPageDepot_Browser(self)), 
			TContent_URL(in_req->fRefererContent));
		if (ref_scheme_id != SLIM_URL_SCHEME_DVB) {
			return SLIM_PAGEINCL_E_INVAL;
		}
	}
#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/

	url = TContentRequest_URL(in_req);

	found_pix = slim_pix_nil;
	switch(in_share_mode){
	case SLIM_DEPOT_REQINCL_NEW:
		break;
	case SLIM_DEPOT_REQINCL_SHARE_INCL:
	case SLIM_DEPOT_REQINCL_SHARE_CONT:
		found_pix = TPageDepot_FindInclusionForRequest(self, in_incl_type, url);
		if (found_pix){
			incl = TPageDepot_LocateItem(self, found_pix);
			if(incl->fInclusionType == SLIM_PAGEINCL_TYPE_BASE)
				err = SLIM_PAGEINCL_E_NEW;
			else
				err = SLIM_PAGEINCL_E_FOUND;
			TPageDepot_UnlocateItem(self, found_pix);
			if(err == SLIM_PAGEINCL_E_NEW ||
			   in_share_mode == SLIM_DEPOT_REQINCL_SHARE_INCL){
				incl = TPageDepot_LocateItem(self, found_pix);
				request_content = (incl->fInclFlag & SLIM_PAGEINCL_FLAG_DELETE_CONTENT);
				TPageDepot_UnlocateItem(self, found_pix);
				if (request_content) {
					err2 = TPageDepot_RequestInclusionContent(self, in_req, in_incl_type, in_mimetype, found_pix);
					if (err2 != SLIM_E_OK) {
						return (err2 == SLIM_E_NOMEM) ? SLIM_PAGEINCL_E_ERROR : SLIM_PAGEINCL_E_INVAL;
					}
				}
				*out_pix = found_pix;
				return err;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_PAGEINCL_E_ERROR;
	}

	if(found_pix){
		wait_share = slim_false;
		SLIM_ASSERT(in_share_mode == SLIM_DEPOT_REQINCL_SHARE_CONT);
		incl = TPageDepot_LocateItem(self, found_pix);
		content = incl->fContent;
		flag = incl->fInclFlag;
		TPageDepot_UnlocateItem(self, found_pix);
		if(content){
			content = TContent_Duplicate(content);
			if(content){
				if(!TContent_SetFragmentTS(content, TContentRequest_Fragment(in_req), TContentRequest_FragmentCharSet(in_req))){
					TContent_Close(content);
					return SLIM_PAGEINCL_E_ERROR;
				}
			}else{
				return SLIM_PAGEINCL_E_ERROR;
			}
		}else{
			if (flag & SLIM_PAGEINCL_FLAG_WAIT_OPEN) {
				wait_share = slim_true;
			} else {
				SLIM_ASSERT(!(flag & SLIM_PAGEINCL_FLAG_WAIT_SHARE));
			}
		}
		err = TPageDepot_NewInclusion(self, in_incl_type, url, content, SLIM_FLAG_NONE, out_pix);
		if (err != SLIM_E_OK) {
			if(content)
				TContent_Close(content);
			return SLIM_PAGEINCL_E_ERROR;
		}
		SLIM_ASSERT(*out_pix);
		if (wait_share) {
			incl = TPageDepot_LocateItem(self, found_pix);
			incl->fInclFlag |= SLIM_PAGEINCL_FLAG_WAIT_SHARE;
			TPageDepot_UnlocateItem(self, found_pix);
			incl = TPageDepot_LocateItem(self, *out_pix);
			incl->fInclFlag |= SLIM_PAGEINCL_FLAG_WAIT_SHARE;
			TPageDepot_UnlocateItem(self, *out_pix);
		}
		if (content) {
			TBrowserWindow_IncrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, content);
		}
		return SLIM_PAGEINCL_E_NEW;
	} else {
		err = TPageDepot_NewInclusion(self, in_incl_type, url, slim_nil, SLIM_FLAG_NONE, out_pix);
		if (err != SLIM_E_OK)
			return SLIM_PAGEINCL_E_ERROR;
		SLIM_ASSERT(*out_pix);
		err = TPageDepot_RequestInclusionContent(self, in_req, in_incl_type, in_mimetype, *out_pix);
		if (err != SLIM_E_OK) {
			TPageDepot_TidyInclusionPix(self, *out_pix);
			TPageDepot_RemoveItem(self, *out_pix);
			*out_pix = slim_pix_nil;
			return (err == SLIM_E_NOMEM) ? SLIM_PAGEINCL_E_ERROR : SLIM_PAGEINCL_E_INVAL;
		}
		return SLIM_PAGEINCL_E_NEW;
	}
}

slim_bool
TPageDepot_ShareInclusionContent(TPageDepot *self, slim_pix in_pix)
{
	TPageInclusion *incl;
	TPageInclForeachArg arg;
	slim_pix pix;

	arg.fType = SLIM_PAGEINCL_FOREACH_SHARE;
	incl = TPageDepot_LocateItem(self, in_pix);
	arg.u.Share.fURL = incl->fRequestURL;
	arg.u.Share.fInclType = incl->fOriginalType;
	arg.u.Share.fContent = incl->fContent;
	TPageDepot_UnlocateItem(self, in_pix);

	pix = TPageDepot_ForeachInclusion(self, in_pix, &arg);
	if (pix != slim_pix_nil)	/* break in foreach; memory error */
		return slim_false;
	return slim_true;
}

slim_bool
TPageDepot_InclusionCheckDone(TPageDepot *self, slim_pix in_pix)
{
	TContent cont;
	TPageInclusion *incl;
	slim_bool wait_for_reply;

	incl = TPageDepot_LocateItem(self, in_pix);
	cont = incl->fContent;
	wait_for_reply = TPageInclusion_IsWaitForReply(incl);
	TPageDepot_UnlocateItem(self, in_pix);
	if (wait_for_reply) {
		SLIM_ASSERT(cont == slim_nil);
		return slim_false;
	} else if (cont) {
		if (!TContent_CheckDone(cont))
			return slim_false;
	}
	return slim_true;
}

slim_bool
TPageDepot_InclusionCheckDoneOrTypeAvail(TPageDepot *self, slim_pix in_pix, slim_int *out_mimetype, slim_bool *out_available)
{
	TContent content;
	TPageInclusion *incl;
	slim_bool wait_for_reply;

	if (out_mimetype)
		*out_mimetype = SLIM_MIME_UNCERTAIN;
	if (out_available)
		*out_available = slim_false;
	incl = TPageDepot_LocateItem(self, in_pix);
	content = incl->fContent;
	wait_for_reply = TPageInclusion_IsWaitForReply(incl);
	TPageDepot_UnlocateItem(self, in_pix);
	if (wait_for_reply) {
		SLIM_ASSERT(content == slim_nil);
		return slim_false;
	} 
	if (!content)
		return slim_true;
	if (!TContent_CheckDone(content) && !TContent_IsTypeAvail(content))
		return slim_false;
	if (out_mimetype)
		*out_mimetype = TContent_ContentType(content);
	if (out_available) {
		switch (TContent_StatusCode(content)) {
		case -1:
		case SLIM_HTTP_CODE_OK:
		case SLIM_HTTP_CODE_Created:
		case SLIM_HTTP_CODE_Accepted:
		case SLIM_HTTP_CODE_Non_Authoritative_Information:
		case SLIM_HTTP_CODE_Partial_Content:
		case SLIM_HTTP_CODE_Not_Modified:
			*out_available = TContent_IsContentAvail(content);
			break;
		}
	}
	return slim_true;
}

slim_bool
PageDepot_GetImageAltText_Default(TPageDepot *self, slim_pix in_page_image_pix, TPageImage *in_page_image, TString *out_alt_text, slim_int *out_charset)
{
	TPageDepotClass *classe;
	TString alt_text;
	slim_int chset;

	SLIM_ASSERT(out_alt_text != slim_nil);
	SLIM_ASSERT(out_charset != slim_nil);
	alt_text = in_page_image->fAltText;
	if (alt_text != slim_nil) {
		chset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(self));
	} else {
		classe = self->fClass;
		if (classe->fDefaultAltInstance == slim_nil && classe->fDefaultAltCStr != slim_nil) {
			classe->fDefaultAltInstance = String_NewCS(classe->fDefaultAltCStr);
		}
		alt_text = classe->fDefaultAltInstance;
		if (alt_text == slim_nil) {
			chset = SLIM_CHARSET_UNKNOWN;
		} else {
			chset = classe->fDefaultAltCharset;
		}
	}
	*out_alt_text = alt_text;
	*out_charset = chset;
	return slim_true;
}

/* API */

void
PageDepot_Initialize(TPageDepotClass *in_class, TI18NConverterClass *in_conv_class, TCSSParsePropertyProc in_proc)
{
	slim_int i;

	in_class->fI18NConverterClass = in_conv_class;
	in_class->fDecoders = 0;
	WWWPixelMap_Initialize(&in_class->fWWWPixelMapClassPool);
	WWWImage_Initialize(&in_class->fWWWImageClass, &in_class->fWWWPixelMapClassPool);
	for (i = 0; i < SLIM_DEPOT_MAXIMAGEDECODERS; i++)
		in_class->fImageDecoder[i].fContentType = SLIM_MIME_UNCERTAIN;
	CSSParser_Initialize(&in_class->fCSSParserClass, in_proc);
	in_class->fMaxImageDelayTime = -1; /* follows contents */
	in_class->fMinImageDelayTime = -1; /* follows contents */
	in_class->fMaxImageWidth = 0; /* do not resize image */
 	in_class->fMaxImageHeight = 0; /* do not resize image */
	in_class->fMaxPixelsPerImage = SLIM_DEPOT_MAX_PIXELS_PER_IMAGE;
	in_class->fMaxPixelsPerDecodedPixelMap = SLIM_DEPOT_MAX_PIXELS_PER_DECODED_PIXELMAP;
	in_class->fMaxActiveDecoders = -1; /* no limit */
	in_class->fImageDecodeMaxStayTime = SLIM_INT_MAX;
	in_class->fActiveDecoders = 0;
	in_class->fActiveAnimeDecoders = 0;
	for(i=0; i < SLIM_DEPOT_FOCUSOLWIDTHs; i++){
		in_class->fFocusOutlineWidth[i] = 1;
	}
	in_class->fDefaultMediaType = SLIM_CSS_MT_ALL;	/* default value in HTML4.01 is SLIM_CSS_MT_SCREEN */
	in_class->fFlag = SLIM_DEPOT_DRAWOL_EMBEDINANCHOR | SLIM_DEPOT_ENABLE_DYNPSEUDOCLASS; /* Patch for Pieris 0247714 */
	for (i = 0; i < SLIM_BUILTINIMAGES; i++)
		in_class->fBuiltinImage[i] = slim_nil;
	in_class->fHTTPSInclCallback = slim_depot_https_incl_callback;
	in_class->fIsValidImage = slim_nil;
	in_class->fIsValidPluginImage = slim_nil;
	in_class->fGetImageAltText = slim_nil;
	in_class->fNeedDrawingImageIcon = slim_nil;
	in_class->fPrepareNeighborEventTarget = slim_nil;
	in_class->fAutoSetFocus = slim_nil;
	in_class->fAutoClearFocus = slim_nil;
	in_class->fFinishEventHandlingCallback = slim_nil;
	in_class->fFinishEventHandlingCallbackAux = slim_nil;
	/* DOM key event */
	in_class->fConvertToDOMKeyEventProc = PageDepot_ConvertToDOMKeyEvent_Default;
	/* script engine */
	in_class->fScriptEngines = 0;
	/* default focus check proc */
	in_class->fStyleEqualProc = TElementStyle_IsEqual;
	in_class->fElementStylePref = slim_nil;
	/* check file control value */
	in_class->fCheckSpecialFileControlValueCallBack = slim_nil;
	in_class->fPrepareSpecialFileQueryDataSetCallBack = slim_nil;
	/* stylesheet */
	in_class->fProcessStyleSheetsProc = TPageDepot_ProcessStyleSheets;
	in_class->fNotifyStartDocumentProc = slim_nil;
	/* Default AltText */
	in_class->fDefaultAltInstance = slim_nil;
	in_class->fDefaultAltCStr = slim_nil;
	in_class->fDefaultAltCharset = SLIM_CHARSET_UNKNOWN;

#ifdef SLIM_CONFIG_LOOM_DEBUG
	in_class->fTidyScriptsList = slim_nil;
	in_class->fAddFile = slim_nil;
	in_class->fAppendSourceFile = slim_nil;
#endif
}

void
PageDepot_EnableImageDefaultAlt(TPageDepotClass *in_class, slim_bool in_enable)
{
	if (in_enable) {
		SLIM_ASSERT(in_class->fGetImageAltText == slim_nil);
		SLIM_ASSERT(in_class->fDefaultAltCStr == slim_nil);
		in_class->fGetImageAltText = PageDepot_GetImageAltText_Default;
		PageDepot_SetDefaultAltText(in_class, (slim_char*)cSlim_Depot_DefaultAltCStr, SLIM_CHARSET_US_ASCII);
	} else {
		if (in_class->fGetImageAltText == PageDepot_GetImageAltText_Default)
			PageDepot_SetDefaultAltText(in_class, slim_nil, SLIM_CHARSET_UNKNOWN);
		in_class->fGetImageAltText = slim_nil;
	}
}

void
PageDepot_NotifyFinalize(TPageDepotClass *in_class)
{
	slim_int i;

	/* script engine */
	for (i = 0; i < in_class->fScriptEngines; i++) {
		PageDepotScriptEngine_NotifyFinalize(in_class->fScriptEngineTable[i]);
	}
}

void
PageDepot_Finalize(TPageDepotClass *in_class)
{
	slim_int i;

	for (i = 0; i < SLIM_BUILTINIMAGES; i++)
		if (in_class->fBuiltinImage[i])
			TWWWImage_Delete(in_class->fBuiltinImage[i]);
	CSSParser_Finalize(&in_class->fCSSParserClass);
	WWWImage_Finalize(&in_class->fWWWImageClass);
	WWWPixelMap_Finalize(&in_class->fWWWPixelMapClassPool);

	/* script engine */
	for (i = 0; i < in_class->fScriptEngines; i++) {
		PageDepotScriptEngine_Finalize(in_class->fScriptEngineTable[i]);
	}

	/* Default AltText */
	if (in_class->fDefaultAltInstance != slim_nil) {
		TString_Delete(in_class->fDefaultAltInstance);
		in_class->fDefaultAltInstance = slim_nil;
	}

	SLIM_ASSERT(in_class->fActiveDecoders == 0);
	SLIM_ASSERT(in_class->fActiveAnimeDecoders == 0);
}

slim_int
PageDepot_PreProgress(TPageDepotClass *in_class)
{
	slim_int i, sleep, min_sleep;

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	min_sleep = SLIM_INT_MAX;
	for (i = 0; i < in_class->fScriptEngines; i++) {
		SLIM_LOG_FUNCENTER(PageDepotScriptEngine, PreProgress, in_class->fScriptEngineTable[i], (""));
		sleep = PageDepotScriptEngine_PreProgress(in_class->fScriptEngineTable[i]);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
		if (min_sleep > sleep)
			min_sleep = sleep;
	}
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_PREPROGRESS, min_sleep);
#endif
	return min_sleep;
}

slim_int
PageDepot_PostProgress(TPageDepotClass *in_class)
{
	slim_int i, sleep, min_sleep;

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	min_sleep = SLIM_INT_MAX;
	for (i = 0; i < in_class->fScriptEngines; i++) {
		SLIM_LOG_FUNCENTER(PageDepotScriptEngine, PostProgress, in_class->fScriptEngineTable[i], (""));
		sleep = PageDepotScriptEngine_PostProgress(in_class->fScriptEngineTable[i]);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
		if (min_sleep > sleep)
			min_sleep = sleep;
	}
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_POSTPROGRESS, min_sleep);
#endif
	return min_sleep;
}

slim_bool
PageDepot_RegisterDecoder(TPageDepotClass *in_class, slim_int in_content_type, TImageDecoderClass *in_decoder_class)
{
	if (in_class->fDecoders >= SLIM_DEPOT_MAXIMAGEDECODERS)
		return slim_false;
	in_class->fImageDecoder[in_class->fDecoders].fContentType = in_content_type;
	in_class->fImageDecoder[in_class->fDecoders].fImageDecoderClass = in_decoder_class;
	in_class->fDecoders++;
	return slim_true;
}

TPageImageDecoder *
PageDepot_FindImageDecoder(TPageDepotClass *in_class, slim_int in_content_type)
{
	slim_int i;

	for (i = 0; i < SLIM_DEPOT_MAXIMAGEDECODERS; i++)
		if (in_class->fImageDecoder[i].fContentType == in_content_type)
			return &in_class->fImageDecoder[i];
	return slim_nil;
}

void
PageDepot_AllowMixedSecureType(TPageDepotClass *in_class, slim_bool in_allow)
{
	in_class->fHTTPSInclCallback = (in_allow ? slim_nil : slim_depot_https_incl_callback);
}

void
PageDepot_SetCSSDefaultConvertValue(TPageDepotClass *in_class, TCSSParserConvertValue *in_value)
{
	CSSParser_SetDefaultConvertValue(&in_class->fCSSParserClass, in_value);
}

void
PageDepot_SetDefaultAltText(TPageDepotClass *in_class, slim_char *in_cstr, slim_int in_charset)
{
	SLIM_ASSERT(in_class->fGetImageAltText == PageDepot_GetImageAltText_Default);
	if (in_class->fDefaultAltInstance != slim_nil) {
		SLIM_ASSERT(in_class->fDefaultAltCStr != slim_nil);
		if (in_cstr == slim_nil || slim_strcmp(in_cstr, in_class->fDefaultAltCStr)) {
			TString_Delete(in_class->fDefaultAltInstance);
			in_class->fDefaultAltInstance = slim_nil;
		}
	}
	in_class->fDefaultAltCStr = in_cstr;
	in_class->fDefaultAltCharset = in_charset;
}

void
TPageDepot_Initialize(TPageDepot *self, TPageDepotClass *in_class, TBrowserPane *in_pane)
{
	slim_int i;

	self->fClass = in_class;
	self->fPane = in_pane;
	if ((in_class->fFlag & SLIM_DEPOT_DISABLE_CLIENTPULL) ||
		(in_pane && in_pane->fParent &&
		 (in_pane->fParent->fPageDepot.fFlag & SLIM_DEPOT_INHIBIT_CLIENTPULL)))
		self->fFlag = SLIM_DEPOT_INHIBIT_CLIENTPULL;
	else
		self->fFlag = SLIM_FLAG_NONE;
	self->fDepotFlag2 = SLIM_FLAG_NONE;

	for (i = 0; i < in_class->fScriptEngines; i++){
		self->fScriptEngine[i].fClass = in_class->fScriptEngineTable[i];
		self->fScriptEngine[i].fContext = slim_nil;
		slim_memset(&self->fScriptEngine[i].fDOMBind, 0, sizeof(TDOMBind));	/* Ugh!: really necessary? */
	}
}

void
TPageDepot_Finalize(TPageDepot *self)
{
}

slim_bool
TPageDepot_Start(TPageDepot *self, slim_int in_method)
{
	slim_bool ok;
	slim_pix pix;
	TFixedString font_family;
	TFontStyle font_style;
	TPageFont *page_font;
	TBrowserPref *pref;
	slim_int charset;

	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_PAGE_DEPOT);
	ok = slim_true;
	if (in_method == SLIM_DEPOT_NORMAL)
		ok =TPageDepot_TreeInitialize(self);
	SLIM_FROM_POP();
	if (!ok)
		return slim_false;

	self->fPageObjectList = slim_pix_nil;
	self->fPageFontList = slim_pix_nil;
	self->fEventTargetList = slim_pix_nil;
	self->fNamedMapList = slim_pix_nil;
	self->fPageFormList = slim_pix_nil;
	self->fImageEntryList = slim_pix_nil;
	self->fPageProgList = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_CANVAS
	self->fPageCanvasList = slim_pix_nil;
#endif /* SLIM_CONFIG_USE_CANVAS */
	self->fEventList = slim_pix_nil;
	self->fScriptList = slim_pix_nil;

	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageObjectList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageFontList = pix;
	if (in_method == SLIM_DEPOT_NORMAL) {
		self->fPageInclusionList = slim_pix_nil;
		pix = TPageDepot_NewItem(self, 1);
		if (pix == slim_pix_nil)
			goto error_exit;
		self->fPageInclusionList = pix;
	}
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fEventTargetList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fNamedMapList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageFormList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageEmbedList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageFrameList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageStandByList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageStyleTree = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fUnchainPageStyleTree = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fImageEntryList = pix;
	self->fSelectedImageEntry = slim_pix_nil;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageProgList = pix;
#ifdef SLIM_CONFIG_USE_CANVAS
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageCanvasList = pix;
#endif /* SLIM_CONFIG_USE_CANVAS */
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fEventList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fScriptList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageTimerList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageBlinkerList = pix;
	pix = TPageDepot_NewItem(self, 1);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fPageMarqueeList = pix;

	pix = TPageDepot_NewPageForm(self, slim_nil);
	if (pix == slim_pix_nil)
		goto error_exit;

	/* Ugh!: if xml based or other mark up language, change find proc */
	if (!TCSSParser_Initialize(&self->fCSSParser, &self->fClass->fCSSParserClass, self))
		goto error_exit;
	if (!TCSSParser_AddBaseStyle(&self->fCSSParser))
		goto error_exit2;
	TCSSStyleCascadeResolver_Initialize(&self->fInlineStyleResolver, &self->fCSSParser.fDict, slim_true);
	self->fInlineStyleCachingOutlinePix = slim_pix_nil;
	self->fInlineStyleCachingSerialNo = 0;

	if (in_method == SLIM_DEPOT_NORMAL && !TPageDepot_InitImageInclList(self))
		goto error_exit2;

	pix = TPageDepot_NewBlinkTimer(self);
	if (pix == slim_pix_nil)
		goto error_exit2;

	if (!ElementStyle_Initialize(&self->fElementStyleClass, &self->fCSSParser, self->fClass->fElementStylePref))/* to reffer CSS default value */
		goto error_exit2;
	
	self->fClientPullStart = -1;
	self->fClientPullTime = -1;
	self->fClientPullURL = slim_nil;
#ifdef STB_PATCHES_APA_DISPATCH_FIX
	self->fApaCalledSetLocation=slim_false;
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/

	pref = TPageDepot_BrowserPref(self);
	charset = LangSetInfo_GetArchCharSet(pref->fI18NArchLangSet);
	ElementStyle_DefaultFont(&self->fElementStyleClass, &font_family, &font_style);
	pix = TPageDepot_FindFont(self, font_family, &font_style, 0, charset);
	if (pix == slim_pix_nil) {
		goto error_exit3;
	}
	TPageDepot_SetDefaultPageFont(self, pix);
	page_font = TPageDepot_LocateItem(self, pix);
	TPageDepot_SetDefaultAWSFont(self, page_font->fAWSFont);
	TPageDepot_UnlocateItem(self, pix);

	self->fHeadTabbableEventTarget = slim_pix_nil;
	self->fTailTabbableEventTarget = slim_pix_nil;
	self->fAltHeadTabbableEventTarget = slim_pix_nil;
	self->fAltTailTabbableEventTarget = slim_pix_nil;
	self->fIncrementalReflowPix = slim_pix_nil;
	self->fTabIndexTargets = 0;

	/* context for requesting inclusion */
	TPageDepot_ClearReqInclContext(self);

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	/* virus check */
	if(!TPageDepot_InitURLVirusChecker(self, in_method)) {
		goto error_exit3;
	}
#endif

	self->fFlag &= ~SLIM_DEPOT_WAIT_RESTART;
	self->fFlag |= SLIM_DEPOT_STARTED;
	if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
		self->fFlag |= SLIM_DEPOT_ENABLE_START_DECODE_IMAGE;
	if (TBrowserPane_PreliminaryStyle(self->fPane)) {
		self->fDepotFlag2 = SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE;
	} else {
		self->fDepotFlag2 = SLIM_FLAG_NONE;
	}
	return slim_true;

error_exit3:
	ElementStyle_Finalize(&self->fElementStyleClass);
error_exit2:
	TCSSStyleCascadeResolver_Finalize(&self->fInlineStyleResolver);
	TCSSParser_Finalize(&self->fCSSParser);
error_exit:
	TPageDepot_TreeFinalize(self);
	return slim_false;
}

slim_int
TPageDepot_Progress(TPageDepot *self, slim_bool in_safe)
{
	slim_pix pix, next;
#ifdef SLIM_CONFIG_ACID3_TEST
	slim_pix new_first;
#endif /* SLIM_CONFIG_ACID3_TEST */
	TPageInclusion *inclusion;
#ifdef STB_PATCHES_135
	/*LP20091204 Unreferenced variable*/
	/*TPageInclusion_Image *inclusion_image;*/
#endif /* STB_PATCHES_135 */
	slim_int poll, sleep, min_sleep, image_min_sleep, tick;
	TPageEvent *event;
	slim_bool do_it_again;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	TPageEditor *editor = slim_nil; /* beirong_nds */
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
	
	min_sleep = SLIM_INT_MAX;
	image_min_sleep = SLIM_INT_MAX;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return SLIM_INT_MAX;
	if (self->fFlag & SLIM_DEPOT_DONOTPROGRESS)
		return SLIM_INT_MAX;

	/* progress inclusion */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix){
		inclusion = TPageDepot_LockItem(self, pix);
#ifdef SLIM_CONFIG_DEBUG_LOG
		if (inclusion->fContent) {
			SLIM_LOG_MSG(("inclusion(%d) Type=%s Origin=%d ContentLen=%d CurrentLen=%d", inclusion, slimGetInclTypeName(inclusion->fInclusionType), TContent_OriginalOriginalLength(inclusion->fContent), TContent_OriginalContentLength(inclusion->fContent), TContent_OriginalCurrentLength(inclusion->fContent)));
		} else {
			SLIM_LOG_MSG(("inclusion(%d) Type=%s has no content", inclusion, slimGetInclTypeName(inclusion->fInclusionType)));
		}
#endif
		if (inclusion->fContent && !(inclusion->fInclFlag & SLIM_PAGEINCL_FLAG_CONTENT_DONE) && TContent_CheckDone(inclusion->fContent)){
			inclusion->fInclFlag |= SLIM_PAGEINCL_FLAG_CONTENT_DONE;
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
			inclusion->fInclFlag &= ~SLIM_PAGEINCL_FLAG_DELETE_CONTENT;
#endif
			TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, inclusion->fContent);
		}
		switch (inclusion->fInclusionType){
		case SLIM_PAGEINCL_TYPE_IMAGE:
			/* safe */
#ifdef STB_PATCHES_135
			if(((TPageInclusion_Image* )inclusion)->fState > SLIM_IMAGEINC_NEEDDECODE ||((TPageInclusion_Image* )inclusion)->fState== SLIM_IMAGEINC_DORMANT )
			{
				
				min_sleep=SLIM_INT_MAX;
			}
			else
			{
			SLIM_LOG_FUNCENTER(TPageDepot, ImageDecodeProgress, inclusion, ("%s", inclusion, slimGetImageInclStateName(((TPageInclusion_Image *)inclusion)->fState)));
			sleep = TPageDepot_ImagePrepare(self, pix, (TPageInclusion_Image *)inclusion);
			SLIM_LOG_FUNCEXIT(("ret=%d %s", sleep, slimGetImageInclStateName(((TPageInclusion_Image *)inclusion)->fState)));
			if (min_sleep > sleep)
				min_sleep = sleep;
			}
			break;
#else
			SLIM_LOG_FUNCENTER(TPageDepot, ImageDecodeProgress, inclusion, ("%s", inclusion, slimGetImageInclStateName(((TPageInclusion_Image *)inclusion)->fState)));
			sleep = TPageDepot_ImagePrepare(self, pix, (TPageInclusion_Image *)inclusion);
			SLIM_LOG_FUNCEXIT(("ret=%d %s", sleep, slimGetImageInclStateName(((TPageInclusion_Image *)inclusion)->fState)));
			if (min_sleep > sleep)
				min_sleep = sleep;
			break;
#endif /* STB_PATCHES_135 */
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			if (!in_safe) {
				SLIM_LOG_FUNCENTER(TPageDepot, NPStreamProgress, self, ("%d", inclusion));
				sleep = TPageDepot_NPStreamProgress(self, pix, (TPageInclusion_NPStream *)inclusion);
				SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
				if (min_sleep > sleep)
					min_sleep = sleep;
			}
			break;
		case SLIM_PAGEINCL_TYPE_OBJECT:
			if (!in_safe) {
				TPageDepot_InclusionObjectProgress(self, pix, (TPageInclusion_Object *)inclusion);
			}
			break;
		}
		next = TPageDepotItem_NextItem(inclusion);
		TPageDepot_UnlockItem(self, pix);
		pix = next;
	}
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_INCLUSION_PREPARE, min_sleep);
#endif

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	tick = slimGetTickCount() + self->fClass->fImageDecodeMaxStayTime;
	do {
		do_it_again = slim_false;
		image_min_sleep = SLIM_INT_MAX;
		pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
		while (pix){
			inclusion = TPageDepot_LockItem(self, pix);
			switch (inclusion->fInclusionType) {
			case SLIM_PAGEINCL_TYPE_IMAGE:
#ifdef STB_PATCHES_135
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
				gMemAlt_MemAllocatedType = eIMGMemory;
#endif
				if(((TPageInclusion_Image* )inclusion)->fState < SLIM_IMAGEINC_NEEDDECODE||((TPageInclusion_Image* )inclusion)->fState== SLIM_IMAGEINC_DORMANT )
				{
					image_min_sleep=SLIM_INT_MAX;
				}
				else
				{
				sleep = TPageDepot_ImageDecodeProgress(self, pix, (TPageInclusion_Image *)inclusion, &do_it_again);
				if (image_min_sleep > sleep)
					image_min_sleep = sleep;
				}
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
				gMemAlt_MemAllocatedType = eMISCMemory;
#endif
				break;
#else
				sleep = TPageDepot_ImageDecodeProgress(self, pix, (TPageInclusion_Image *)inclusion, &do_it_again);
				if (image_min_sleep > sleep)
					image_min_sleep = sleep;
				break;
#endif /* STB_PATCHES_135 */
			}
			next = TPageDepotItem_NextItem(inclusion);
			TPageDepot_UnlockItem(self, pix);
			pix = next;
		}
	} while (do_it_again && slimGetTickCount() - tick < 0);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
    /* beirong_nds  for Background_Issue_Stone Age Hand-axes.htm fWaitDecodeImage should be set to 0*/
	if (TPageDepot_Browser(self)->fEnableDrawAtOnce)
	{
		editor = TBrowserPane_PageEditor(self->fPane);


		if ((self->fPane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE) && !editor->fImageDocodeDone)
		{
			slim_bool allimagesdone = slim_true;
			slim_int imgcnt = 0;
		
			pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
			while (pix && allimagesdone)
			{
				inclusion = TPageDepot_LockItem(self, pix);
					
				SLIM_DP(("Checking the inclusions, time : %d>TPageDepot_Progress,  [%s],fTypeis [%d],  fState is [%d] fVisible: [%d]", slimGetTickCountPeer(), TURLString_Lock( (((TPageInclusion_Image* )inclusion)->fBase).fRequestURL ),inclusion->fInclusionType,((TPageInclusion_Image* )inclusion)->fState,((TPageInclusion_Image* )inclusion)->fVisible));
					TURLString_Unlock( (((TPageInclusion_Image* )inclusion)->fBase).fRequestURL );	

				if(inclusion->fInclusionType== SLIM_PAGEINCL_TYPE_IMAGE)
				{
					if (!(((TPageInclusion_Image* )inclusion)->fFlag & SLIM_IMAGEINC_ONERROR_FIRED )) //beirong
					{
						/*check if all the images are in state SLIM_IMAGEINC_DORMANT, except animated gif*/
						if(((TPageInclusion_Image* )inclusion)->fFlag & SLIM_IMAGEINC_WAITREQUEST || ((TPageInclusion_Image* )inclusion)->fFlag & SLIM_IMAGEINC_ANIMATION)
							/*if the image is animation .gif or any other animation we do not have to check the DAO as the image can be decoded */

						{
							allimagesdone = slim_true;
						}
						else
						{
							if(((TPageInclusion_Image* )inclusion)->fState != SLIM_IMAGEINC_DORMANT ){ 
								allimagesdone = slim_false;
								break;
							}
						}
												
					}
					
				}
				next = TPageDepotItem_NextItem(inclusion);
				TPageDepot_UnlockItem(self, pix);
				pix = next;
				imgcnt++;
			}
			SLIM_DP(("Inclusions count = %d , allimagesdone = %d",imgcnt,allimagesdone));
			if (allimagesdone)
			{
				TRect r;
				TPageEditor* editor = slim_nil;
				TPLPlate scrollbar;
				
				editor = TBrowserPane_PageEditor(self->fPane);
				editor->fImageDocodeDone = slim_true;

				r.fX = 0;
				r.fY = 0;
				r.fWidth = self->fPane->fPageLayout.fViewPortWidth;
				r.fHeight = self->fPane->fPageLayout.fViewPortHeight;

				scrollbar = TPLPane_GetScrollBar(self->fPane->fAWSPane, slim_true);
				if (!TPLPlate_IsVisible(scrollbar))
					r.fWidth += self->fPane->fPageLayout.fVScrollBarWidth;
				scrollbar = TPLPane_GetScrollBar(self->fPane->fAWSPane, slim_false);
				if (!TPLPlate_IsVisible(scrollbar))
					r.fHeight += self->fPane->fPageLayout.fHScrollBarHeight;

				TPWSContext_NotifyPaneInvalRect(self->fPane->fBrowserWindow->fPlateWindowContext, self->fPane, &r);
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
#ifdef STB_PATCHES_APA_DISPATCH_FIX
				if(!self->fApaCalledSetLocation){
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
					TBrowser_PostWindowState(self->fPane->fBrowserWindow->fApp, self->fPane->fBrowserWindow, SLIM_BROWSER_WINSTATE_DOCDONELOAD);
					self->fPane->fBrowserWindow->fLoading =slim_false;	
#ifdef STB_PATCHES_APA_DISPATCH_FIX
				}
				editor->fPageDepot->fApaCalledSetLocation=slim_false;
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
	
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
					{
						TURLString url;
						TContent cont = TBrowserWindow_RootPane(self->fPane->fBrowserWindow)->fContent;
						slim_char *url_str;
						slim_int url_len;
						url = cont ? TContent_URL(cont) : slim_nil;
						if (url) {
							url_len = TURLString_Length(url);
							url_str = TURLString_Lock(url);
							Log_DocDone(url_str, url_len);
							TURLString_Unlock(url);
						} else {
							Log_DocDone(SLIM_T("(Unknown URL)"), 12);
						}
					}
#endif
					/*We already invoked drawing , need to reset the MC flag if any was set in any image on page */
					pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
					while (pix)
					{
						inclusion = TPageDepot_LockItem(self, pix);
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
						if(inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE)
							((TPageInclusion_Image*)inclusion)->fWasAlreadyDeletedByMC = slim_false;
#endif
						
						next = TPageDepotItem_NextItem(inclusion);
						TPageDepot_UnlockItem(self, pix);
						pix = next;	
					}
				}	
		}
	}
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_INCLUSION_DECODE, image_min_sleep);
#endif
	if (min_sleep > image_min_sleep)
		min_sleep = image_min_sleep;
	
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix){
		inclusion = TPageDepot_LockItem(self, pix);
		switch (inclusion->fInclusionType){
		case SLIM_PAGEINCL_TYPE_IMAGE:
			/* safe */
			SLIM_LOG_FUNCENTER(TPageDepot, ImageDisplayProgress, inclusion, ("flag=%08x", ((TPageInclusion_Image *)inclusion)->fFlag));
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
			gMemAlt_MemAllocatedType = eIMGMemory;
#endif
			sleep = TPageDepot_ImageDisplayProgress(self, pix, (TPageInclusion_Image *)inclusion);
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
			gMemAlt_MemAllocatedType = eMISCMemory;
#endif
			SLIM_LOG_FUNCEXIT(("ret=%d flag=%08x", sleep, ((TPageInclusion_Image *)inclusion)->fFlag));
			if (min_sleep > sleep)
				min_sleep = sleep;
			break;
		}
		next = TPageDepotItem_NextItem(inclusion);
		TPageDepot_UnlockItem(self, pix);
		pix = next;
	}
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_INCLUSION_DISPLAY, min_sleep);
#endif
	if (self->fIncrementalReflowPix){
		self->fIncrementalReflowPix = slim_pix_nil;
	}

	/* NOT safe */
	/* Ugh!: sleep time */
	if (!in_safe) {
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
		Log_StartOne();
#endif
		SLIM_LOG_FUNCENTER(TPageDepot, ScriptEngineProgress, self, ("false"));
		sleep = TPageDepot_ScriptEngineProgress(self, slim_false /* after pagemakeing */);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
		Log_EndOne(SLIM_LOGGING_SCRIPT, sleep);
#endif
		if (min_sleep > sleep)
			min_sleep = sleep;
	}

	/* first event only */
	pix = TPageDepot_FirstChild(self, self->fEventList);
	/* NOT safe */
	tick = slimGetTickCount() + 100; /* Ugh!: config */
	
#ifdef STB_PATCHES_240
	if ( slim_nil == pix ) {
		/* this is just a workaround */
		/* for unknown reasons sometimes would block flag remains blocked */
		/* no functional side effects, only performance could decrease slightly */
		/* necessary to re-allow drawing */
		self->fPane->fBrowserWindow->fWindowFlag &= ~SLIM_BRWIN_FLAG_SCRIPT_WOULDBLOCK;
	}
#endif /* STB_PATCHES_240 */

	while (!in_safe && pix) {
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
		Log_StartOne();
#endif
		event = TPageDepot_LockItem(self, pix);
		SLIM_LOG_FUNCENTER(TPageDepot, EventProgress, self, (""));
		poll = TPageDepot_EventProgress(self, pix, event, &sleep);
		SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), sleep));
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
		Log_EndOne(SLIM_LOGGING_EVENT, poll);
#endif
		if (min_sleep > sleep)
			min_sleep = sleep;
		next = TPageDepotItem_NextItem(event);
		TPageDepot_UnlockItem(self, pix);
		if (poll != SLIM_POLL_DONE) {
#ifdef SLIM_CONFIG_ACID3_TEST
		new_first = TPageDepot_FirstChild(self, self->fEventList);
			if (new_first != pix) {
				if (slimGetTickCount() - tick > 0)
					break;
				SLIM_ASSERT(poll == SLIM_POLL_CONTINUE);
				pix = new_first;
				continue;
			}
#endif /* SLIM_CONFIG_ACID3_TEST */
			break;
		}
#ifdef SLIM_CONFIG_ACID3_TEST
		SLIM_ASSERT(new_first == pix);
#endif /* SLIM_CONFIG_ACID3_TEST */
		TPageDepot_DeleteEvent(self, pix);
		pix = next;
		if (slimGetTickCount() - tick > 0)
#ifdef STB_PATCHES_189
		{
			if (pix) /* there are still events waiting to be processed */
				min_sleep = 0; 
			break;
	}
#else
			break;
#endif
	}

	/* timer progress */
	/* safe */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	SLIM_LOG_FUNCENTER(TPageDepot, TimerProgress, self, (""));
	sleep = TPageDepot_TimerProgress(self);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_TIMER, sleep);
#endif
	if (min_sleep > sleep)
		min_sleep = sleep;

	/* check client pull */
	/* NOT safe */
	if (!in_safe &&	(self->fFlag & SLIM_DEPOT_CLIENTPULL) && !(self->fFlag & SLIM_DEPOT_INHIBIT_CLIENTPULL)) {
		tick = slimGetTickCount();
		if (tick - self->fClientPullStart > self->fClientPullTime) {
			TPageDepot_ClientPull(self);
		} else {
			sleep = self->fClientPullStart + self->fClientPullTime - tick;
			if (min_sleep > sleep)
				min_sleep = sleep;
		}
	}

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	TPageDepot_CheckChangeBrowsingMode(self);
#endif

	return min_sleep;
}

slim_bool
TPageDepot_CheckAllInclusionsFixed(TPageDepot *self)
{
	slim_pix pix, next, plugin_pix;
	TPageInclusion *inclusion;
	slim_bool fixed = slim_true;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return slim_true;

	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix){
		inclusion = TPageDepot_LocateItem(self, pix);
		switch (inclusion->fInclusionType) {
		case SLIM_PAGEINCL_TYPE_IMAGE:
			fixed = TPageDepot_CheckImageSizeFixed(self, pix, (TPageInclusion_Image *)inclusion);
			break;
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			plugin_pix = ((TPageInclusion_NPStream *)inclusion)->fNPInstancePix;
			if (plugin_pix)
				fixed = TPageDepot_NPInstanceIsReplied(self, plugin_pix);
			break;
		}
		next = TPageDepotItem_NextItem(inclusion);
		TPageDepot_UnlocateItem(self, pix);
		if (!fixed)
			return slim_false;
		pix = next;
	}
	return slim_true;
}

static void
TPageDepot_TidyObjectList(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageObject *po;
	slim_int i;

	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageObjectList, &visit)){
		for (po = TDepotTree_VisitFirstChild(tree, &visit); po; po = TDepotTree_VisitNext(tree, &visit)){
			for (i = 0; i < SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE; i++){
				switch (po->fType[i]){
				case SLIM_PAGEOBJECT_TS: TString_Delete(po->fObject[i]);	break;
				case SLIM_PAGEOBJECT_FS: TFixedString_Delete(po->fObject[i]);	break;
				case SLIM_PAGEOBJECT_US: TURLString_Delete(po->fObject[i]);	break;
				}
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

void
TPageDepot_TidyFontList(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageFont *font;

	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageFontList, &visit)){
		for (font = TDepotTree_VisitFirstChild(tree, &visit); font; font = TDepotTree_VisitNext(tree, &visit)){
			TBrowserPane_AWSForgetFont(self->fPane, font->fAWSFont);
			if (font->fFontCharWidthInfo){
				slim_memory_free(font->fFontCharWidthInfo);
				font->fFontCharWidthInfo = slim_nil;
			}
#ifdef SLIM_CONFIG_USE_PLATE
			TPWSContext_ForgetDrawMagFont(self->fPane->fBrowserWindow->fPlateWindowContext, self->fPane, font->fAWSFont);
#endif
			if (font->fFontFamily !=slim_nil) {
				TFixedString_Delete(font->fFontFamily);
				font->fFontFamily = slim_nil;
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

void
TPageDepot_TidyInclusionContent(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_incl)
{
	TBrowserPane *pane;
	TBrowser *browser;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(in_incl != slim_nil);

	if ((in_incl->fInclFlag & SLIM_PAGEINCL_FLAG_WAIT_OPEN) == SLIM_PAGEINCL_FLAG_WAIT_OPEN) {
		pane = TPageDepot_Pane(self);
		browser = TBrowserPane_Browser(pane);
		TBrowser_ZapInclusionRelatedCommands(browser, pane, in_pix);
		in_incl->fInclFlag &= ~SLIM_PAGEINCL_FLAG_WAIT_OPEN;
	}
	if (in_incl->fContent != slim_nil) {
		if ((in_incl->fInclFlag & SLIM_PAGEINCL_FLAG_CONTENT_DONE) != SLIM_PAGEINCL_FLAG_CONTENT_DONE) {
			TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, in_incl->fContent);
		}
		TContent_Abort(in_incl->fContent);
		TContent_Close(in_incl->fContent);
		in_incl->fContent = slim_nil;
		in_incl->fInclFlag &= ~SLIM_PAGEINCL_FLAG_CONTENT_DONE;
		in_incl->fInclFlag |= SLIM_PAGEINCL_FLAG_DELETE_CONTENT;
	}
}

void
TPageDepot_TidyInclusion(TPageDepot *self, slim_pix in_pix, TPageInclusion *in_incl)
{
	TPageDepot_TidyInclusionContent(self, in_pix, in_incl);
	if (in_incl->fRequestURL != slim_nil) {
		TURLString_Delete(in_incl->fRequestURL);
	}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if (self->fLastDetectedVirusPix == in_pix) {
		self->fLastDetectedVirusPix = TPageDepot_PrevItem(self, in_pix);
	}
#endif
}

void
TPageDepot_TidyInclusionPix(TPageDepot *self, slim_pix in_pix)
{
	TPageInclusion *incl;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	incl = TPageDepot_LockItem(self, in_pix);
	TPageDepot_TidyInclusion(self, in_pix, incl);	/* Not locate-safe */
	TPageDepot_UnlockItem(self, in_pix);
}

static void
TPageDepot_TidyAnonInclusion(TPageDepot *self, TPageInclusion_Anonymous *in_incl)
{
	SLIM_ASSERT(in_incl != slim_nil);

	if (in_incl->fTidy != slim_nil) {
		(*in_incl->fTidy)(in_incl->fUserData);
	}

	TPageDepot_ChangeInclusionType(self, &in_incl->fBase, SLIM_PAGEINCL_TYPE_BASE);
}

static void
TPageDepot_TidyInclusionList(TPageDepot *self, slim_int in_method)
{
	TPageInclusion *inclusion;
	slim_pix cur_item, next_item;
	slim_bool remove;

	for (cur_item = TPageDepot_FirstChild(self, self->fPageInclusionList);
			cur_item != slim_pix_nil; cur_item = next_item){
		next_item = TPageDepot_NextItem(self, cur_item);
		inclusion = TPageDepot_LockItem(self, cur_item);
		remove = slim_false;
		switch (inclusion->fInclusionType){
		case SLIM_PAGEINCL_TYPE_IMAGE:
			remove = TPageDepot_TidyImageInclusion(self, cur_item, (TPageInclusion_Image *)inclusion, in_method);
			if(remove)
				TPageDepot_TidyInclusion(self, cur_item, inclusion);
			break;
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			/* NSP_STREAM inclusions are tidied by TPageDepot_TidyNPStream */
			break;
		case SLIM_PAGEINCL_TYPE_ANON:
			TPageDepot_TidyAnonInclusion(self, (TPageInclusion_Anonymous *)inclusion);
			if (in_method != SLIM_DEPOT_RENOVATE ||
			    (!inclusion->fContent && inclusion->fRequestURL)){
				TPageDepot_TidyInclusion(self, cur_item, inclusion);
				remove = slim_true;
			}
			break;
		case SLIM_PAGEINCL_TYPE_STYLESHEET:
		case SLIM_PAGEINCL_TYPE_SCRIPT:
		case SLIM_PAGEINCL_TYPE_OBJECT:
		default:
			TPageDepot_ChangeInclusionType(self, inclusion, SLIM_PAGEINCL_TYPE_BASE);
			if (in_method != SLIM_DEPOT_RENOVATE ||
			    (!inclusion->fContent && inclusion->fRequestURL)){
				TPageDepot_TidyInclusion(self, cur_item, inclusion);
				remove = slim_true;
			}
			break;
			
		}
		TPageDepot_UnlockItem(self, cur_item);
		if (remove)
			TPageDepot_RemoveItem(self, cur_item);
	}
}

void
TPageDepot_TidyPageInput(TPageDepot *self, slim_pix in_page_input_pix)
{
	TAWSInterface *awsif = TPageDepot_AWSIF(self);
	TDepotTree *tree = &self->fTree;
	TPageInput *page_input;

	page_input = TDepotTree_LockItem(tree, in_page_input_pix);
	if (page_input->uCommon.fName)
		TString_Delete(page_input->uCommon.fName);
	if (page_input->uInputCommon.fValue)
		TString_Delete(page_input->uInputCommon.fValue);
	if (page_input->uCommon.fDefaultValue)
		TString_Delete(page_input->uCommon.fDefaultValue);
	switch(page_input->uCommon.fControlType) {
	case SLIM_PAGEINPUT_FILE:
		if (page_input->uFile.fAccept)
			TString_Delete(page_input->uFile.fAccept);
		/* through */
	case SLIM_PAGEINPUT_NUMBER: case SLIM_PAGEINPUT_DATETIME:
	case SLIM_PAGEINPUT_DATE: case SLIM_PAGEINPUT_MONTH:
	case SLIM_PAGEINPUT_WEEK: case SLIM_PAGEINPUT_TIME:
	case SLIM_PAGEINPUT_DATETIME_LOCAL:
		if (page_input->uString.fMax)
			TString_Delete(page_input->uString.fMax);
		if (page_input->uString.fMin)
			TString_Delete(page_input->uString.fMin);
		/* through */
	case SLIM_PAGEINPUT_TEXT: case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA: case SLIM_PAGEINPUT_HIDDEN:
		if (page_input->uString.fInitialValue)
			TString_Delete(page_input->uString.fInitialValue);
		if (page_input->uString.fInputRestrictionArgs)
			TString_Delete(page_input->uString.fInputRestrictionArgs);
		if (page_input->uString.fInputModeValue)
			TString_Delete(page_input->uString.fInputModeValue);
		if (page_input->uString.fPattern)
			TString_Delete(page_input->uString.fPattern);
		if (page_input->uString.fPlaceholder)
			TString_Delete(page_input->uString.fPlaceholder);
		break;
	case SLIM_PAGEINPUT_OPTION:
		if (page_input->uOption.fCDATA)
			TString_Delete(page_input->uOption.fCDATA);
		if (page_input->uOption.fLabel)
			TString_Delete(page_input->uOption.fLabel);
		page_input->uInputCommon.fAWSControl = slim_nil; /* avoid to delete */
		break;
	case SLIM_PAGEINPUT_OPTGROUP:
		if(page_input->uOptGroup.fLabel)
			TString_Delete(page_input->uOptGroup.fLabel);
		page_input->uInputCommon.fAWSControl = slim_nil; /* avoid to delete */
		break;
	}
	if (page_input->uInputCommon.fAWSControl) {
		SLIM_LOG_FUNCENTER(AWS, DeleteControl, 0, ("%d type=%d (TidyPageInput)", page_input->uInputCommon.fAWSControl, page_input->uCommon.fControlType));
		(*awsif->fDeleteControlProc)(self->fPane->fAWSPane, page_input->uInputCommon.fAWSControl, page_input->uCommon.fControlType);
		SLIM_LOG_FUNCEXIT((""));
	}
	TDepotTree_UnlockItem(tree, in_page_input_pix);
}

void
TPageDepot_TidyPageFormControls(TPageDepot *self, slim_pix in_page_form)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageForm *form;
	slim_pix pix;
	slim_int dir;

	tree = &self->fTree;
	
	/* tidy form */
	form = TDepotTree_LocateItem(tree, in_page_form);
	if (form->fActionURL)
		TFixedString_Delete(form->fActionURL);
	if (form->fFormName)
		TString_Delete(form->fFormName);
	if (form->fFormID)
		TString_Delete(form->fFormID);
	if (form->fTarget)
		TFixedString_Delete(form->fTarget);
	if (form->fAccept)
		TString_Delete(form->fAccept);
	TDepotTree_UnlocateItem(tree, in_page_form);
	
	/* tidy inputs of form */
	TDepotTreeTraverse_Initialize(&trav, in_page_form, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip the first node */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, in_page_form, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			TFormControl_Common *form_control = TDepotTree_LockItem(tree, pix);
			if (form_control->fControlType == SLIM_PAGEOUTPUT) {
				TPageDepot_TidyPageOutput(self, pix);
			} else {
				TPageDepot_TidyPageInput(self, pix);
			}
			TDepotTree_UnlockItem(tree, pix);
		}
	}
}

void
TPageDepot_TidyPageOutput(TPageDepot *self, slim_pix in_page_output_pix)
{
	TDepotTree *tree = &self->fTree;
	TPageOutput *page_output;

	page_output = TDepotTree_LockItem(tree, in_page_output_pix);
	if (page_output->uCommon.fDefaultValue)
		TString_Delete(page_output->uCommon.fDefaultValue);
	if (page_output->uCommon.fName)
		TString_Delete(page_output->uCommon.fName);
	TDepotTree_UnlockItem(tree, in_page_output_pix);
}

static void
TPageDepot_TidyPageFormList(TPageDepot *self)
{
	slim_pix pix;

	pix = TPageDepot_FirstChild(self, self->fPageFormList);
	while (pix) {
		TPageDepot_TidyPageFormControls(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
}

void
TPageDepot_TidyPageFrame(TPageDepot *self, slim_pix in_page_frame_pix)
{
	TPageFrameBase *frame;

	frame = TPageDepot_LocateItem(self, in_page_frame_pix);
	if (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET) {
		TFrameSetInfo_Tidy(&((TPageFrameSet *)frame)->fInfo, slim_false);
	} else {
		if (((TPageFrame *)frame)->fFrameName != slim_nil)
			TFixedString_Delete(((TPageFrame *)frame)->fFrameName);
		if (((TPageFrame *)frame)->fSourceURL != slim_nil)
			TURLString_Delete(((TPageFrame *)frame)->fSourceURL);
	}
	if (frame->fBrowserPane != slim_nil) {
		frame->fBrowserPane->fFramePix = slim_pix_nil;
		frame->fBrowserPane->fPageFramePix = slim_pix_nil;
	}
	TPageDepot_UnlocateItem(self, in_page_frame_pix);
}

static void
TPageDepot_TidyPageFrameList(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	slim_pix pix;
	slim_int dir;

	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, self->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN)
			TPageDepot_TidyPageFrame(self, pix);
	}
}

static void
TPageDepot_TidyPageEmbedList(TPageDepot *self)
{
	/* do nothing */
}

static void
TPageDepot_TidyPageStandByList(TPageDepot *self)
{
	/* do nothing */
}

static void
TPageDepot_TidyPageStyle(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageStyle *style;

	style = TPageDepot_LocateItem(self, in_page_style_pix);
	if (style->fURL) {
		TURLString_Delete(style->fURL);
		style->fURL = slim_nil;
	}
	if (style->fTitle) {
		TFixedString_Delete(style->fTitle);
		style->fTitle = slim_nil;
	}
	TPageDepot_UnlocateItem(self, in_page_style_pix);
}

static void
TPageDepot_TidyPageStyleTree(TPageDepot *self, slim_pix in_root_pix)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	slim_pix pix;
	slim_int dir;

	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, in_root_pix, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, in_root_pix, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN)
			TPageDepot_TidyPageStyle(self, pix);
	}
}

static void
TPageDepot_TidyPageImageEntryList(TPageDepot *self)
{
	/* do nothing */
}

static void TPageDepot_TidyPageTimerList(TPageDepot *self)
{
	/*do nothing*/
}

static void TPageDepot_TidyPageBlinkerList(TPageDepot *self)
{
	/*do nothing*/
}

static void TPageDepot_TidyPageMarqueeList(TPageDepot *self)
{
	/*do nothing*/
}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
static void TPageDepot_TidyVirusChecker(TPageDepot *self, slim_int in_method);
#endif

void
TPageDepot_Tidy(TPageDepot *self, slim_int in_method)
{
	TPageDepotScriptEngine *engine;
	slim_int i, engines, flag = SLIM_FLAG_NONE;

	if (self->fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_WAIT_RESTART)) {
		if (!(self->fFlag & SLIM_DEPOT_WAIT_RESTART)) {
			self->fInlineStyleCachingSerialNo = 0;
			self->fInlineStyleCachingOutlinePix = slim_pix_nil;
			TCSSStyleCascadeResolver_Finalize(&self->fInlineStyleResolver);
			TPageDepot_TidyObjectList(self);
			TPageDepot_TidyFontList(self);
			TPageDepot_TidyNamedMapList(self);
			TPageDepot_TidyEventTargetList(self);
			TPageDepot_TidyPageFormList(self);
			TPageDepot_TidyPageEmbedList(self);
			TPageDepot_TidyPageFrameList(self);
			TPageDepot_TidyPageStandByList(self);
			TPageDepot_TidyPageStyleTree(self, self->fPageStyleTree);
			TPageDepot_TidyPageStyleTree(self, self->fUnchainPageStyleTree);
			TPageDepot_TidyPageImageEntryList(self);
			TPageDepot_TidyPageProgList(self);
#ifdef SLIM_CONFIG_USE_CANVAS
			TPageDepot_TidyPageCanvasList(self);
#endif
			TPageDepot_TidyEventList(self);
			TPageDepot_TidyScriptList(self);
			TPageDepot_TidyPageTimerList(self);
			TPageDepot_TidyPageBlinkerList(self);
			TPageDepot_TidyPageMarqueeList(self);
			/* script engine, delete context */
			engines = self->fClass->fScriptEngines;
			for (i = 0; i < engines; i++) {
				engine = &self->fScriptEngine[i];
				if (engine->fContext) {
					TPageDepotScriptEngine_DeleteContext(engine);
				}
				engine->fContext = slim_nil;
			}
		}
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
		TPageDepot_TidyVirusChecker(self, in_method);
#endif
		TPageDepot_TidyInclusionList(self, in_method);
		TPageDepot_TidyNPStream(self, in_method);
		TPageDepot_TidyDummyImageIncl(self, in_method);
		if (in_method == SLIM_DEPOT_NORMAL) {
			TPageDepot_TreeFinalize(self);
		} else if (!(self->fFlag & SLIM_DEPOT_WAIT_RESTART)) {
			TPageDepot_RemoveItem(self, self->fPageObjectList);
			TPageDepot_RemoveItem(self,	self->fPageFontList);
			TPageDepot_RemoveItem(self,	self->fEventTargetList);
			TPageDepot_RemoveItem(self,	self->fNamedMapList);
			TPageDepot_RemoveItem(self,	self->fPageFormList);
			TPageDepot_RemoveItem(self, self->fPageEmbedList);
			TPageDepot_RemoveItem(self, self->fPageFrameList);
			TPageDepot_RemoveItem(self, self->fPageStandByList);
			TPageDepot_RemoveItem(self, self->fPageStyleTree);
			TPageDepot_RemoveItem(self, self->fUnchainPageStyleTree);
			TPageDepot_RemoveItem(self,	self->fImageEntryList);
			TPageDepot_RemoveItem(self,	self->fPageProgList);
#ifdef SLIM_CONFIG_USE_CANVAS
			TPageDepot_RemoveItem(self,	self->fPageCanvasList);
#endif /* SLIM_CONFIG_USE_CANVAS */
			TPageDepot_RemoveItem(self,	self->fEventList);
			TPageDepot_RemoveItem(self,	self->fScriptList);
			TPageDepot_RemoveItem(self, self->fPageTimerList);
			TPageDepot_RemoveItem(self, self->fPageBlinkerList);
			TPageDepot_RemoveItem(self, self->fPageMarqueeList);
		}

		if (self->fClientPullURL){
			TURLString_Delete(self->fClientPullURL);
			self->fClientPullURL = slim_nil;
		}

		if (!(self->fFlag & SLIM_DEPOT_WAIT_RESTART)) {
			TCSSParser_Finalize(&self->fCSSParser);
			ElementStyle_Finalize(&self->fElementStyleClass);
			self->fHeadTabbableEventTarget = slim_pix_nil;
			self->fTailTabbableEventTarget = slim_pix_nil;
			self->fAltHeadTabbableEventTarget = slim_pix_nil;
			self->fAltTailTabbableEventTarget = slim_pix_nil;
		}
		
		TPageDepot_ClearReqInclContext(self);
		if (in_method == SLIM_DEPOT_RENOVATE)
			flag |= SLIM_DEPOT_WAIT_RESTART;
	}
	if ((self->fClass->fFlag & SLIM_DEPOT_DISABLE_CLIENTPULL) ||
		(self->fPane->fParent && (self->fPane->fParent->fPageDepot.fFlag & SLIM_DEPOT_INHIBIT_CLIENTPULL)))
		flag |= SLIM_DEPOT_INHIBIT_CLIENTPULL;
	
	self->fFlag = flag;
	self->fDepotFlag2 = SLIM_FLAG_NONE;
}

static slim_bool
PageDepot_DetermineAbortInclusion(TPageInclusion *in_inclusion, slim_int in_flag)
{
	switch (in_inclusion->fInclusionType) {
	case SLIM_PAGEINCL_TYPE_IMAGE:
		return (in_flag & SLIM_DEPOT_ABORTINCL_IMAGE);
	case SLIM_PAGEINCL_TYPE_NSP_STREAM:
		return (in_flag & SLIM_DEPOT_ABORTINCL_NSP_STREAM);
	case SLIM_PAGEINCL_TYPE_STYLESHEET:
		return (in_flag & SLIM_DEPOT_ABORTINCL_STYLESHEET);
	case SLIM_PAGEINCL_TYPE_SCRIPT:
		return (in_flag & SLIM_DEPOT_ABORTINCL_SCRIPT);
	case SLIM_PAGEINCL_TYPE_ANON:
		return (in_flag & SLIM_DEPOT_ABORTINCL_ANON);
	case SLIM_PAGEINCL_TYPE_OBJECT:
		return (in_flag & SLIM_DEPOT_ABORTINCL_OBJECT);
	default:
		return slim_false;
	}
}

void
TPageDepot_AbortInclusion(TPageDepot *self, slim_int in_flag)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageInclusion *inclusion;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return;
	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, self->fPageInclusionList, &visit)){
		for (inclusion = TDepotTree_VisitFirstChild(tree, &visit);
				inclusion != slim_nil; inclusion = TDepotTree_VisitNext(tree, &visit)){
			if (inclusion->fContent && !TContent_CheckDone(inclusion->fContent)
				&& PageDepot_DetermineAbortInclusion(inclusion, in_flag)) {
				TContent_Abort(inclusion->fContent);
			}
		}
	}
	TDepotTree_EndVisit(tree, &visit);
}

void
TPageDepot_Abort(TPageDepot *self, slim_int in_flag)
{
	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return;
	self->fFlag &= ~SLIM_DEPOT_CLIENTPULL;
	if (in_flag & SLIM_PANE_ABORT_DEPOT) {
		/* no memory is allocated */
		self->fFlag |= SLIM_DEPOT_DONOTPROGRESS;
	} else if (in_flag & SLIM_PANE_ABORT_CONTENT) {
		TPageDepot_AbortInclusion(self, SLIM_DEPOT_ABORTINCL_ALL);
	}
}

void
TPageDepot_AbandonInclusionList(TPageDepot *self)
{
	slim_pix pix, next_pix, page_script_pix;
	slim_bool remove, inuse;
	TPageInclusion *inclusion;
	TPageScript *page_script;

	if (!(self->fFlag & SLIM_DEPOT_PERMIT_ABANDON_SCRIPTINCL))
		return;
	if (!(self->fFlag & SLIM_DEPOT_PANEHAS_EXT_SCRIPT))
		return;
	/* Now, delete only script inclusion */
	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix != slim_pix_nil) {
		inclusion = TPageDepot_LocateItem(self, pix);
		switch (inclusion->fInclusionType) {
		case SLIM_PAGEINCL_TYPE_SCRIPT:
			inclusion->fInclFlag |= SLIM_PAGEINCL_FLAG_PERMIT_ABANDON;
			break;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}

	page_script_pix = TPageDepot_FirstChild(self, self->fScriptList);
	while (page_script_pix != slim_pix_nil) {
		page_script = TPageDepot_LocateItem(self, page_script_pix);
		if ((page_script->fScriptFlag & SLIM_PAGESCRIPT_FLAG_EXTERNAL) && (page_script->fInclusionPix != slim_pix_nil)) {
			if ((page_script->fScriptFlag & (SLIM_PAGESCRIPT_FLAG_DEFER|SLIM_PAGESCRIPT_FLAG_DEFER_STARTED)) == SLIM_PAGESCRIPT_FLAG_DEFER) {
				inuse = slim_true;
			} else if (!(page_script->fScriptFlag & SLIM_PAGESCRIPT_FLAG_EXECUTE_STARTED)) {
				inuse = slim_true; /* not yet started */
			} else if ((page_script->fScriptFlag & SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED) ||	(page_script->fUseCount > 1)) {
				inuse = slim_true; /* TPageThread uses it */
			} else {
				inuse = slim_false;
			}
			if (inuse) {
				inclusion = TPageDepot_LocateItem(self, page_script->fInclusionPix);
				inclusion->fInclFlag &= ~SLIM_PAGEINCL_FLAG_PERMIT_ABANDON;
				TPageDepot_UnlocateItem(self, page_script->fInclusionPix);
			} else {
				TPageDepot_SetPageScriptContent(self, page_script_pix, SLIM_FLAG_NONE, slim_pix_nil);
			}
		}
		TPageDepot_UnlocateItem(self, page_script_pix);
		page_script_pix = TPageDepot_NextItem(self, page_script_pix);
	}

	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, pix);
		inclusion = TPageDepot_LocateItem(self, pix);
		remove = slim_false;
		if (inclusion->fInclFlag & SLIM_PAGEINCL_FLAG_PERMIT_ABANDON) {
			switch (inclusion->fInclusionType) {
			case SLIM_PAGEINCL_TYPE_SCRIPT:
				remove = slim_true;
				break;
			}
		}
		TPageDepot_UnlocateItem(self, pix);
		if (remove) {
			inclusion = TPageDepot_LockItem(self, pix);
			TPageDepot_TidyInclusion(self, pix, inclusion);
			TPageDepot_UnlockItem(self, pix);
			TPageDepot_RemoveItem(self, pix);
		}
		pix = next_pix;
	}
}

static slim_bool
TPageDepot_AllocObjectSlot(TPageDepot *self, slim_int in_type, slim_object in_obj)
{
	slim_pix po_pix;
	TPageObject *po;
	slim_int i;

	po_pix = TPageDepot_LastChild(self, self->fPageObjectList);
	if (po_pix){
		po = TPageDepot_LocateItem(self, po_pix);
		for (i = 0; i < SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE; i++){
			if (po->fType[i] == SLIM_PAGEOBJECT_NONE)
				break;
		}
		if (i != SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE){
			po->fType[i] = (slim_byte)in_type;
			po->fObject[i] = in_obj;
			TPageDepot_UnlocateItem(self, po_pix);
			return slim_true;
		}
		TPageDepot_UnlocateItem(self, po_pix);
	}
	po_pix = TPageDepot_NewItem(self, sizeof(TPageObject));
	if (po_pix == slim_pix_nil)
		return slim_false;
	TPageDepot_ChainChildLast(self, self->fPageObjectList, po_pix);
	po = TPageDepot_LocateItem(self, po_pix);
	for (i = 1; i < SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE; i++)
		po->fType[i] = SLIM_PAGEOBJECT_NONE;
	po->fType[0] = (slim_byte)in_type;
	po->fObject[0] = in_obj;
	TPageDepot_UnlocateItem(self, po_pix);
	return slim_true;
}

TFixedString
TPageDepot_NewFixedString(TPageDepot *self, slim_char *in_s, slim_int in_len)
{
	TFixedString obj;

	obj = FixedString_NewSS(in_s, in_len);
	if (obj == slim_nil)
		return slim_nil;
	if (!TPageDepot_AllocObjectSlot(self, SLIM_PAGEOBJECT_FS, obj)){
		TFixedString_Delete(obj);
		return slim_nil;
	}
	return obj;
}

/* throw SLIM_E_OK | SLIM_E_NOMEM | SLIM_E_INVAL */
slim_int
TPageDepot_NewURLString(TPageDepot *self, TURLString in_base, slim_char *in_s, slim_int in_len, TURLString *out_url)
{
	slim_int err, chset;
	TURLString obj;

	chset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(self));
	err = slim_www_make_html_url(in_base, in_s, in_len, chset, &self->fPane->fClass->fBrowser->fURLSchemeInfoClass,
			self->fPane, &obj, slim_nil);
	if (err != SLIM_E_OK)
		return err;
	if (!TPageDepot_AllocObjectSlot(self, SLIM_PAGEOBJECT_US, obj)){
		TURLString_Delete(obj);
		return SLIM_E_NOMEM;
	}
	*out_url = obj;
	return SLIM_E_OK;
}

slim_int
TPageDepot_GetCharsWidth(TPageDepot *self, TPageFont *in_page_font,
	slim_char *in_s, slim_int in_len, slim_int in_charset, TI18NCharLenInfo *in_chlen_info)
{
	TFontCharWidthInfo *cw_info;
	slim_int w, type, n;
	TAWSFont font;

	cw_info = in_page_font->fFontCharWidthInfo;
	font = in_page_font->fAWSFont;
	if (cw_info){
		w = 0;
		while (in_len > 1){
			n = slim_i18n_fastcharlen(in_s, in_len, in_chlen_info);
			if(n == 0){
				/* incomplete */
				SLIM_ASSERT(slim_false);
				return 0;
			}
			if (n < 0){
				/* invalid */
				SLIM_SS_FORWARD(in_s, in_len, -n);
				continue;
			}
			type = cw_info->fCharWidth[in_s[0]];
			if (type >= 0){
				w += type;
			}else{
				w += TBrowserPane_AWSGetCharsWidth(self->fPane, font, in_s, n, in_charset);
			}
			SLIM_SS_FORWARD(in_s, in_len, n);
		}
		if (in_len > 0){
			type = cw_info->fCharWidth[in_s[0]];
			if (type >= 0){
				w += type;
			} else {
				w += TBrowserPane_AWSGetCharsWidth(self->fPane, font, in_s, 1, in_charset);
			}
		}
	}else{
		w = TBrowserPane_AWSGetCharsWidth(self->fPane, font, in_s, in_len, in_charset);
	}
	return w;
}

static void
TFontDatabase_GetActualFontSizeX(TFontDatabase *self, TBrowserPane *in_pane,
								 slim_int in_size, slim_decimal_fixed_point in_fp_size,
								 slim_int *out_size, slim_decimal_fixed_point *out_fp_size)
{
	slim_int sz, min, max, dec;
	slim_decimal_fixed_point fp_sz;

	SLIM_ASSERT(in_size < 0 && in_size >= SLIM_FONT_SIZE_XXSMALL);
	sz = self->fFontSizeNameToValue[-in_size];
	if (!TBrowserPane_NeedAdjustMag(in_pane) && !TBrowserPane_NeedAdjustTextMag(in_pane)) {
		sz = (sz > 0) ? sz : 1;
		if (sz < TBrowserPane_MinFontSize(in_pane))
			sz = TBrowserPane_MinFontSize(in_pane);
		else if (sz > TBrowserPane_MaxFontSize(in_pane))
			sz = TBrowserPane_MaxFontSize(in_pane);
		*out_size = sz;
		*out_fp_size = 0;	/* not use fixed point */
	} else {
		fp_sz = SLIM_DECIMAL_FIXED_POINT(sz, 1);
		if (TBrowserPane_NeedAdjustMag(in_pane))
			fp_sz = TBrowserPane_MagToExternal(in_pane, fp_sz);
		if (TBrowserPane_NeedAdjustTextMag(in_pane))
			fp_sz = TBrowserPane_TextMagToExternal(in_pane, fp_sz);
		min = TBrowserPane_MinFontSize(in_pane);
		max = TBrowserPane_MaxFontSize(in_pane);
		if (min > 0 || max < SLIM_INT_MAX) {
			dec = SLIM_DECIMAL_FIXED_POINT_INT(fp_sz);
			if (dec < min) {
				*out_size = min;
				*out_fp_size = 0;	/* not use fixed point */
				return;
			} else if (dec > max) {
				*out_size = max;
				*out_fp_size = 0;	/* not use fixed point */
				return;
			}
		}
		sz = (SLIM_DECIMAL_FIXED_POINT_INT(fp_sz * 2) + 1) / 2;
		if (sz <= 0)
			sz = 1;
		if (fp_sz <= 0) {
			fp_sz = SLIM_DECIMAL_FIXED_POINT(1, SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		} else if (SLIM_DECIMAL_FIXED_POINT_FRAC(fp_sz) == 0) {
			fp_sz = 0;	/* not use fixed point */
		}
		*out_size = sz;
		*out_fp_size = fp_sz;
	}
}

slim_pix
TPageDepot_FindFont(TPageDepot *self, TFixedString in_font_family, TFontStyle *in_font_style,
					slim_decimal_fixed_point in_fp_font_size, slim_int in_charset)
{
	TAWSInterface *awsif;
	TFontDatabaseFont *db_font;
	slim_char *s;
	slim_int sz;
	slim_decimal_fixed_point fp_sz;
	slim_pix pix;
	TAWSFont awsfont;
	TPageFont *page_font;
	TFontCharWidthInfo cwinfo, *cwinfo_p;
	slim_bool usecwinfo;

	awsif = TPageDepot_AWSIF(self);
	if (in_font_style->fFontSize < 0) {
		TFontDatabase_GetActualFontSizeX(awsif->fFontDatabase, self->fPane,
			in_font_style->fFontSize, in_fp_font_size, &sz, &fp_sz);
	} else {
		sz = in_font_style->fFontSize;
		if (sz == 0)
			sz = 1;
		fp_sz = in_fp_font_size;
	}
	/* find font from existing entries */
	pix = TPageDepot_GetItemFromFont(self, in_font_family, in_font_style, sz, fp_sz, in_charset);
	if (pix != slim_pix_nil)
		return pix;
	/* find font from font database given by AWS */
	if (in_font_family)
		s = TFixedString_Lock(in_font_family);
	else
		s = slim_nil;
	db_font = TFontDatabase_FindFont(awsif->fFontDatabase, s, in_font_style, sz, in_charset);
	if (s)
		TFixedString_Unlock(in_font_family);
	SLIM_ASSERT(db_font != slim_nil);
	pix = TPageDepot_NewItem(self, sizeof(TPageFont));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (db_font->fAWSFont == slim_nil){
		/* dynamic font creation; may be outline font */
		if (in_font_family)
			s = TFixedString_Lock(in_font_family);
		else
			s = slim_nil;
		awsfont = TBrowserPane_AWSFindFont(self->fPane, db_font, sz, s, in_font_style, in_charset);
		if (s)
			TFixedString_Unlock(in_font_family);

		page_font = TPageDepot_LockItem(self, pix);
		if (fp_sz > 0) {
			page_font->fFontFlag = SLIM_PAGEFONT_FONTSIZE_USE_FLOAT;
			page_font->fActualSize = (slim_opaque)fp_sz;
		} else {
			page_font->fFontFlag = SLIM_FLAG_NONE;
			page_font->fActualSize = (slim_opaque)sz;
		}
		if (in_font_family != slim_nil) {
			page_font->fFontFamily = FixedString_NewFS(in_font_family);
		} else {
			page_font->fFontFamily = slim_nil;
		}
		slim_memcpy(&page_font->fFontStyle, in_font_style, sizeof(TFontStyle));
		page_font->fAWSFont = awsfont;
		TBrowserPane_AWSGetFontMetricsInfo(self->fPane, awsfont, &page_font->fFontMetricsInfo);
		usecwinfo = TBrowserPane_AWSGetFontCharWidthInfo(self->fPane, awsfont, in_charset, &cwinfo);
		if (usecwinfo){
			SLIM_FROM_PUSH(SLIM_BROWSER_FROM_PAGE_DEPOT);
			page_font->fFontCharWidthInfo = slim_memory_alloc(sizeof(TFontCharWidthInfo));
			SLIM_FROM_POP();
			if (page_font->fFontCharWidthInfo){
				slim_memcpy(page_font->fFontCharWidthInfo, &cwinfo, 
					sizeof(TFontCharWidthInfo));
			}
		}else{
			page_font->fFontCharWidthInfo = slim_nil;
		}
		page_font->fCharset = in_charset;
		TPageDepot_UnlockItem(self, pix);
	}else{
		/* static font; just copy given metrics */
		page_font = TPageDepot_LockItem(self, pix);
		if (fp_sz > 0) {
			page_font->fFontFlag = SLIM_PAGEFONT_FONTSIZE_USE_FLOAT;
			page_font->fActualSize = (slim_opaque)fp_sz;
		} else {
			page_font->fFontFlag = SLIM_FLAG_NONE;
			page_font->fActualSize = (slim_opaque)sz;
		}
		if (in_font_family != slim_nil) {
			page_font->fFontFamily = FixedString_NewFS(in_font_family);
		} else {
			page_font->fFontFamily = slim_nil;
		}
		slim_memcpy(&page_font->fFontStyle, in_font_style, sizeof(TFontStyle));
		page_font->fAWSFont = db_font->fAWSFont;
		SLIM_ASSERT(db_font->fFontMetricsInfo != slim_nil);	/* fFontMetricsInfo must be exist. */
		slim_memcpy(&page_font->fFontMetricsInfo, db_font->fFontMetricsInfo, sizeof(TFontMetricsInfo));
		if (db_font->fFontCharWidthInfo){
			SLIM_FROM_PUSH(SLIM_BROWSER_FROM_PAGE_DEPOT);
			page_font->fFontCharWidthInfo = slim_memory_alloc(sizeof(TFontCharWidthInfo));
			SLIM_FROM_POP();
			if (page_font->fFontCharWidthInfo){
				cwinfo_p = page_font->fFontCharWidthInfo;
				slim_memcpy(cwinfo_p, db_font->fFontCharWidthInfo, sizeof(TFontCharWidthInfo));
			}
		}else{
			page_font->fFontCharWidthInfo = slim_nil;
		}
		page_font->fCharset = db_font->fCharSet;
		TPageDepot_UnlockItem(self, pix);
	}
	TPageDepot_ChainChildLast(self, self->fPageFontList, pix);

#ifdef SLIM_CONFIG_USE_PLATE
	TPWSContext_FindDrawMagFont(self->fPane->fBrowserWindow->fPlateWindowContext, self->fPane, pix);
#endif
	return pix;
}

slim_int
TFontDatabase_GetFontSizeName(TFontDatabase *self, TBrowserPane *in_pane, slim_int in_size)
{
	slim_int sz, sz2, name;
	slim_bool found;

	if (in_size < 0) {
		if (in_size < SLIM_FONT_SIZE_XXSMALL)
			return SLIM_FONT_SIZE_XXSMALL;
		return in_size;
	}

	/*
		equal or smaller than XXSMALL -> return XXSMALL
		...
		equal or smaller than XXXLARGE -> return XXXLARGE
		larger than XXXLARGE -> return 0
	*/

	sz = in_size * SLIM_FIXED_POINT_DENOM(1);	/* for strict comparison */
	if (in_pane) {
		if (TBrowserPane_NeedAdjustMag(in_pane))
			sz = TBrowserPane_MagToInternal(in_pane, sz);
		if (TBrowserPane_NeedAdjustTextMag(in_pane))
			sz = TBrowserPane_TextMagToInternal(in_pane, sz);
	}

	name = SLIM_FONT_SIZE_XXSMALL;
	found = slim_false;
	while (name < 0) {
		sz2 = self->fFontSizeNameToValue[-name] * SLIM_FIXED_POINT_DENOM(1);
		if (sz < sz2) {
			break;
		} else if (sz == sz2) {
			found = slim_true;
		}
		name++;
	}
	if (found)
		name--;
	return name;
}

slim_int
TFontDatabase_GetActualFontSize(TFontDatabase *self, TBrowserPane *in_pane, slim_int in_size)
{
	slim_int sz;

	if (in_size < 0) {
		SLIM_ASSERT(in_size >= SLIM_FONT_SIZE_XXSMALL);
		sz = self->fFontSizeNameToValue[-in_size];
		if (in_pane) {
			if (TBrowserPane_NeedAdjustMag(in_pane))
				sz = TBrowserPane_MagToExternal(in_pane, sz);
			if (TBrowserPane_NeedAdjustTextMag(in_pane))
				sz = TBrowserPane_TextMagToExternal(in_pane, sz);
		}
		return sz;
	}
	if (in_size == 0)
		in_size = 1;
	return in_size;
}

static TFontDatabaseFont *
TFontDatabase_FindFontOne(TFontDatabase *self, slim_bool in_exact_match_family,
	slim_char *in_family, slim_int in_family_len, TFontStyle *in_font_style,
	slim_int in_actual_size, slim_int in_charset)
{
	slim_int i, n, fontweight, j;
	TFontDatabaseFont *dbfont;
	slim_bool found;

	SLIM_ASSERT(SLIM_IF_THEN(in_exact_match_family, in_family != slim_nil));
	fontweight = in_font_style->fFontWeight;
	if (self->fI18NFontList){
		dbfont = self->fI18NFontList;
		n = self->fI18NFontListLen;
		for (i = 0; i < n; i++){
			if (dbfont->fCharSet == in_charset)
				break;
			dbfont++;
		}
		found = slim_false;
		for (     ; i < n; i++){
			if (dbfont->fCharSet != in_charset)
				break;
			do {
				if (in_exact_match_family){
					if (dbfont->fFontFamily == slim_nil
							|| !slim_compare_fontfamily_ss(in_family, in_family_len,
									dbfont->fFontFamily, slim_strlen(dbfont->fFontFamily)))
						break;
				}else{
					if (in_family && dbfont->fFontFamily
							&& !slim_compare_fontfamily_ss(in_family, in_family_len,
									dbfont->fFontFamily, slim_strlen(dbfont->fFontFamily)))
						break;
				}
				if (dbfont->fFontSizeMin != 0 && (in_actual_size < dbfont->fFontSizeMin || dbfont->fFontSizeMax < in_actual_size))
					break;
				if (dbfont->fFontWeightMin >= 0
						&& (fontweight < dbfont->fFontWeightMin || dbfont->fFontWeightMax < fontweight))
					break;
				if (dbfont->fFontStyle){
					for (j = 0; j < dbfont->fFontStyleLen; j++){
						if (dbfont->fFontStyle[j] == in_font_style->fFontStyle)
							break;
					}
					if (j == dbfont->fFontStyleLen)
						break;
				}
				if (dbfont->fFontVariant){
					for (j = 0; j < dbfont->fFontVariantLen; j++){
						if (dbfont->fFontVariant[j] == in_font_style->fFontVariant)
							break;
					}
					if (j == dbfont->fFontVariantLen)
						break;
				}
				found = slim_true;
			} while (0);
			if (found)
				break;
			dbfont++;
		}
		if (found)
			return dbfont;
		else if (in_exact_match_family)
			return slim_nil;
	}
	dbfont = self->fFontList;
	n = self->fFontListLen;
	found = slim_false;
	for (i = 0; i < n; i++){
		do {
			if (in_exact_match_family){
				if (dbfont->fFontFamily == slim_nil
						|| !slim_compare_fontfamily_ss(in_family, in_family_len,
								dbfont->fFontFamily, slim_strlen(dbfont->fFontFamily)))
					break;
			}else{
				if (in_family && dbfont->fFontFamily
						&& !slim_compare_fontfamily_ss(in_family, in_family_len,
								dbfont->fFontFamily, slim_strlen(dbfont->fFontFamily)))
					break;
			}
			if (dbfont->fFontSizeMin != 0 && (in_actual_size < dbfont->fFontSizeMin || dbfont->fFontSizeMax < in_actual_size))
				break;
			if (dbfont->fFontWeightMin >= 0
					&& (fontweight < dbfont->fFontWeightMin || dbfont->fFontWeightMax < fontweight))
				break;
			if (dbfont->fFontStyle){
				for (j = 0; j < dbfont->fFontStyleLen; j++){
					if (dbfont->fFontStyle[j] == in_font_style->fFontStyle)
						break;
				}
				if (j == dbfont->fFontStyleLen)
					break;
			}
			if (dbfont->fFontVariant){
				for (j = 0; j < dbfont->fFontVariantLen; j++){
					if (dbfont->fFontVariant[j] == in_font_style->fFontVariant)
						break;
				}
				if (j == dbfont->fFontVariantLen)
					break;
			}
			found = slim_true;
		} while (0);
		if (found)
			break;
		dbfont++;
	}
	if (found)
		return dbfont;
	else if (in_exact_match_family)
		return slim_nil;
	return &self->fFontList[0];	/* last resort */
}

TFontDatabaseFont *
TFontDatabase_FindFont(TFontDatabase *self, slim_char *in_font_family, TFontStyle *in_font_style,
					   slim_int in_actual_size, slim_int in_charset)
{
	slim_split_ss ss[2];
	TFontDatabaseFont *dbfont;

	if (in_font_family == slim_nil)
		return TFontDatabase_FindFontOne(self, slim_false, slim_nil, 0, in_font_style, in_actual_size, in_charset);
	ss[0].s = in_font_family;
	ss[0].len = slim_strlen(ss[0].s);
	dbfont = slim_nil;
	for (;;){
		if (slim_spltoken_delim(ss, SLIM_T(","))){
			slim_ss_zapwhite(&ss[1].s, &ss[1].len);
			if (ss[1].len >= 2
					&& (ss[1].s[0] == SLIM_C('\'') || ss[1].s[0] == SLIM_C('"'))
					&& ss[1].s[ss[1].len - 1] == ss[1].s[0]){
				ss[1].len -= 2; ss[1].s++;
			}
			dbfont = TFontDatabase_FindFontOne(self, slim_true, ss[1].s, ss[1].len, in_font_style, in_actual_size, in_charset);
			if (dbfont)
				break;
		}else{
			break;
		}
	}
	if (dbfont)
		return dbfont;
	return TFontDatabase_FindFontOne(self, slim_false, slim_nil, 0, in_font_style, in_actual_size, in_charset);
}

slim_bool
TPageDepot_CSSLookUp(TPageDepot *self, TPageOutline *in_outline, slim_pix in_outline_pix,
					 slim_pix in_attr_pix, slim_pix *out_css_pix)
{
	return TCSSParser_LookUp(&self->fCSSParser, in_outline,
		TNetDoc_BaseURL(TBrowserPane_NetDoc(self->fPane)),
		in_outline_pix, in_attr_pix, out_css_pix);
}

slim_bool
TPageDepot_BeginCSSLookUpCookie(TPageDepot *self, slim_pix in_css_pix, slim_int in_pseudo, TCSSLookUpCookie *out_cookie)
{
	return TCSSParser_BeginLookUpCookie(&self->fCSSParser, in_css_pix, in_pseudo, out_cookie);
}

void
TPageDepot_EndCSSLookUpCookie(TPageDepot *self, TCSSLookUpCookie *out_cookie)
{
	TCSSParser_EndLookUpCookie(&self->fCSSParser, out_cookie);
}

slim_pix
TPageDepot_NewPageFrameSet(TPageDepot *self, slim_pix in_outline_pix)
{
	TPageFrameSet *frameset;
	slim_pix pix;

	pix = TPageDepot_NewItem(self, sizeof(TPageFrameSet));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	frameset = TPageDepot_LocateItem(self, pix);
	frameset->fFrameFlag = SLIM_PAGEFRAME_FLAG_FRAMESET|SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
	frameset->fOutlinePix = in_outline_pix;
	frameset->fBorderColor = SLIM_COLOR_LIGHTGRAY;
	frameset->fComputedWidth = frameset->fComputedHeight = -1;
	TFrameSetInfo_Tidy(&frameset->fInfo, slim_true);
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TPageDepot_NewPageFrame(TPageDepot *self, slim_pix in_outline_pix)
{
	TPageFrame *frame;
	slim_pix pix;

	pix = TPageDepot_NewItem(self, sizeof(TPageFrame));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	frame = TPageDepot_LocateItem(self, pix);
	frame->fFrameFlag = SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
	frame->fOutlinePix = in_outline_pix;
	frame->fMarginWidth = frame->fMarginHeight = -1;
	frame->fScrolling = SLIM_LAYOUT_SCROLLING_AUTO;
	frame->fBorderColor = SLIM_COLOR_LIGHTGRAY;
	frame->fComputedWidth = frame->fComputedHeight = -1;
	frame->fForcedWidth = frame->fForcedHeight = -1;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

void
TPageDepot_ChainPageFrame(TPageDepot *self, slim_pix in_parent_frameset_pix,
						  slim_pix in_next_frame_pix, slim_pix in_page_frame_pix)
{
	if (in_parent_frameset_pix != slim_pix_nil)
		TPageDepot_ChainChildBefore(self, in_parent_frameset_pix, in_next_frame_pix, in_page_frame_pix);
	else
		TPageDepot_ChainChildBefore(self, self->fPageFrameList, in_next_frame_pix, in_page_frame_pix);
}

slim_bool
TPageDepot_NewIFrame(TPageDepot *self, slim_pix in_page_frame_pix,
					 slim_int in_width, slim_int in_height, TBrowserPane **out_pane)
{
	TAWSInterface *awsif;
	TAWSSplitter aws_splitter = slim_nil;
	TAWSPane aws_pane = slim_nil;
	TBrowserPane *iframe_pane = slim_nil;
	TPageFrame *frame;
	TRect r;

	awsif = TPageDepot_AWSIF(self);
	TRect_SetXYWH(&r, 0, 0, in_width, in_height);

	iframe_pane = TBrowserPane_FindReusableChildPane(self->fPane, in_page_frame_pix);
	if (iframe_pane) {
		iframe_pane->fPaneFlag &= ~SLIM_PANE_WAITING_REUSE;
		self->fPane->fPaneFlag |= SLIM_PANE_IFRAME_PARENT;
	} else {
		if (!TBrowserPane_CanAllocNewPane(self->fPane, 1)) {
			TBrowser_PostError(TPageDepot_Browser(self), SLIM_BROWSER_ERROR_TYPE_PANE,
				self->fPane, SLIM_BROWSER_ERROR_TOOMANY_PANES, slim_nil, 1);
			/* It is designed not to return slim_false here. */
		} else if (!TBrowserPane_AWSNewInsidePane(self->fPane, &r, &aws_splitter, &aws_pane)) {
			TBrowser_PostError(TPageDepot_Browser(self), SLIM_BROWSER_ERROR_TYPE_APP, slim_nil,
				SLIM_BROWSER_ERROR_NOMEMORY_AWS, slim_nil, SLIM_BROWSER_ERROR_AWS_INSIDEPANE);
			/* It is designed not to return slim_false here. */
		} else {
			iframe_pane = TBrowserPane_NewIFrame(self->fPane, aws_splitter, aws_pane);
			if (iframe_pane == slim_nil) {
				SLIM_LOG_FUNCENTER(AWS, DeleteInsidePane, 0, ("(NewIFrame)"));
				(*awsif->fDeleteInsidePaneProc)(aws_splitter, aws_pane);
				SLIM_LOG_FUNCEXIT((""));
				return slim_false;
			}
		}
	}

	frame = TPageDepot_LocateItem(self, in_page_frame_pix);
	frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_INHIBIT_CREATE;
	frame->fComputedWidth = in_width;
	frame->fComputedHeight = in_height;
	if (frame->fBrowserPane != slim_nil) {
		frame->fBrowserPane->fPageFramePix = slim_pix_nil;/*Next step frame->fBrowserPane will be changed*/
	}
	frame->fBrowserPane = iframe_pane;
	if (iframe_pane) {
		iframe_pane->fFramePix = frame->fOutlinePix;
		iframe_pane->fPageFramePix = in_page_frame_pix;
		if (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME)
			iframe_pane->fPaneFlag |= SLIM_PANE_PSEUDO_FRAME;
		else
			iframe_pane->fPaneFlag &= ~SLIM_PANE_PSEUDO_FRAME;
	}
	TPageDepot_UnlocateItem(self, in_page_frame_pix);
	*out_pane = iframe_pane;
	return slim_true;
}

slim_bool
TPageDepot_CreateIFrame(TPageDepot *self, slim_pix in_page_frame_pix, TElementStyle *in_style)
{
	TPageEditor *editor = TPageDepot_PageEditor(self);
	TElementStyleClass *style_class = TPageEditor_ElementStyleClass(editor);
	slim_int width, height, e, unit;
	TElementStyleReader reader;
	TPageFrame *page_frame;
	TBrowserPane *iframe_pane;

	page_frame = TPageDepot_LocateItem(self, in_page_frame_pix);
	if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_INHIBIT_CREATE) {
		TPageDepot_UnlocateItem(self, in_page_frame_pix);
		return slim_true;
	}

	/* new inside pane */
	page_frame->fFrameFlag &= ~(SLIM_PAGEFRAME_FLAG_ZERO_WIDTH|SLIM_PAGEFRAME_FLAG_ZERO_HEIGHT);
	TElementStyleReader_Locate(&reader, in_style, style_class);
	if (!TElementStyleReader_EnumOrInteger(&reader, SLIM_STYLE_NAME_WIDTH, &e, &width, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e != SLIM_STYLE_ENUM_ANON) {
		width = 0;
	} else if (width == 0) {
		if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE)
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ZERO_WIDTH;
	} else if (unit != SLIM_STYLE_UNIT_PX) {
		width = 0;
	} else if (TBrowserPane_NeedAdjustMag(self->fPane)) {
		width = TBrowserPane_MagToExternal(self->fPane, width);
	}
	if (!TElementStyleReader_EnumOrInteger(&reader, SLIM_STYLE_NAME_HEIGHT, &e, &height, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e != SLIM_STYLE_ENUM_ANON) {
		height = 0;
	} else if (height == 0) {
		if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE)
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ZERO_HEIGHT;
	} else if (unit != SLIM_STYLE_UNIT_PX) {
		height = 0;
	} else if (TBrowserPane_NeedAdjustMag(self->fPane)) {
		height = TBrowserPane_MagToExternal(self->fPane, height);
	}
	TElementStyleReader_Unlocate(&reader);

	TPageDepot_UnlocateItem(self, in_page_frame_pix);

	if (!TPageDepot_NewIFrame(self, in_page_frame_pix, width, height, &iframe_pane)) {
		return slim_false;
	}
	if (iframe_pane) {
		if (TContent_By(self->fPane->fContent) & SLIM_CONTENT_BY_HISTORY)
			TBrowserHistory_SetFramePanes(TBrowserPane_History(self->fPane), self->fPane);
		if (!TPageEditor_RequestFrame(editor, in_page_frame_pix))
			return slim_false;
	}
	return slim_true;
}

void
TPageDepot_UnchainIFrame(TPageDepot *self, slim_pix in_page_frame_pix)
{
	TPageFrame *page_frame;

	page_frame = TPageDepot_LocateItem(self, in_page_frame_pix);
	SLIM_ASSERT(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME);
	page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ONLOAD_DONE;
	TPageDepot_UnlocateItem(self, in_page_frame_pix);
	TPageDepot_CheckDocumentOnload(self);
}

void
TPageDepot_DeleteIFrame(TPageDepot *self, slim_pix in_page_frame_pix)
{
	TPageFrame *page_frame;
	TBrowserPane *pane;

	page_frame = TPageDepot_LocateItem(self, in_page_frame_pix);
	SLIM_ASSERT(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME);
	pane = page_frame->fBrowserPane;
	page_frame->fBrowserPane = slim_nil;
	TPageDepot_UnlocateItem(self, in_page_frame_pix);
	if (pane) {
		TBrowserPane_DeleteWithDescendants(pane);
	}
	TPageDepot_TidyPageFrame(self, in_page_frame_pix);
	TPageDepot_RemoveItem(self, in_page_frame_pix);
}

void
TPageDepot_HidePageFrame(TPageDepot *self, slim_pix in_pix)
{
	TPageFrame *frame;
	TAWSInterface *awsif;

	if (in_pix == slim_pix_nil)
		return;
	awsif = TPageDepot_AWSIF(self);
	frame = TPageDepot_LockItem(self, in_pix);
	if (frame->fBrowserPane && (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME)) {
		frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE;
		SLIM_LOG_FUNCENTER(AWS, ShohwInsidePane, 0, ("(HidePageIFrame)"));
		(*awsif->fShowInsidePaneProc)(frame->fBrowserPane->fAWSSplitter, frame->fBrowserPane->fAWSPane, slim_nil, slim_false);
		SLIM_LOG_FUNCEXIT((""));
	}
	TPageDepot_UnlockItem(self, in_pix);
}

void
TPageDepot_HidePageFrames(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageFrameBase *frame;
	TAWSInterface *awsif;
	TPageOutline *outline;
	TOutlineItem_Element *item;
	TPageEditor *editor;
	TPageLayout *layout;
	TRect r;
	TBrowserPane *pane;
	slim_pix pix, element_pix, inline_pix;
	slim_int dir;

	outline = TPageDepot_PageOutline(self);
	editor = TPageDepot_PageEditor(self);
	layout = editor->fPageLayout;
	TPageLayout_ContentRect(layout, &r);
	TRect_Offset(&r, layout->fDisplayLeft, layout->fDisplayTop);
	awsif = TPageDepot_AWSIF(self);
	pane = TBrowserWindow_SelectedPane(self->fPane->fBrowserWindow);

	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, self->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			frame = TPageDepot_LockItem(self, pix);
			if (frame->fBrowserPane != slim_nil
				&& frame->fOutlinePix != slim_pix_nil
				&& (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME)
				&& (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE)) {
				item = TPageOutline_LocateItem(outline, frame->fOutlinePix);
				element_pix = item->fEditorElement;
				TPageOutline_UnlocateItem(outline, frame->fOutlinePix);
				if (element_pix != slim_pix_nil) {
					inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
					if (inline_pix == slim_pix_nil
						|| !TPageEditor_ChildIsViewable(editor, inline_pix, &r)) {
						if (!pane || pane != frame->fBrowserPane) {
							SLIM_LOG_FUNCENTER(AWS, ShowInsidePane, 0, ("(HidePageFrames)"));
							(*awsif->fShowInsidePaneProc)(frame->fBrowserPane->fAWSSplitter, frame->fBrowserPane->fAWSPane, slim_nil, slim_false);
							SLIM_LOG_FUNCEXIT((""));
						}
						frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE;
					}
				}
			}
			TPageDepot_UnlockItem(self, pix);
		}
	}
}

void
TPageDepot_HideAllPageFrames(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageFrameBase *frame;
	TAWSInterface *awsif;
	TBrowserPane *pane;
	slim_pix pix;
	slim_int dir;

	awsif = TPageDepot_AWSIF(self);
	pane = TBrowserWindow_SelectedPane(self->fPane->fBrowserWindow);

	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, self->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			frame = TPageDepot_LockItem(self, pix);
			if (frame->fBrowserPane != slim_nil && (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME)
				&& (frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE)) {
				if (!pane || pane != frame->fBrowserPane) {
					SLIM_LOG_FUNCENTER(AWS, ShowInsidePane, 0, ("(HideAllPageFrames)"));
					(*awsif->fShowInsidePaneProc)(frame->fBrowserPane->fAWSSplitter, frame->fBrowserPane->fAWSPane, slim_nil, slim_false);
					SLIM_LOG_FUNCEXIT((""));
				}
				frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE;
			}
			TPageDepot_UnlockItem(self, pix);
		}
	}
}

slim_pix
TPageDepot_FindPageFrameByElement(TPageDepot *self, slim_pix in_element_pix)
{
	TPageOutline *outline = TBrowserPane_PageOutline(self->fPane);
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageFrameBase *frame;
	TOutlineItem_Element *item;
	slim_pix pix, outline_pix;
	slim_int dir;
	slim_bool found;

	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, self->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			frame = TPageDepot_LocateItem(self, pix);
			outline_pix = frame->fOutlinePix;
			TPageDepot_UnlocateItem(self, pix);
			if (outline_pix != slim_pix_nil) {
				item = TPageOutline_LocateItem(outline, outline_pix);
				SLIM_ASSERT(item->fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
				found = (item->fEditorElement == in_element_pix);
				TPageOutline_UnlocateItem(outline, outline_pix);
				if (found)
					return pix;
			}
		}
	}
	return slim_pix_nil;
}

slim_bool
TPageDepot_PageFrameCheckAllDone(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageFrameBase *frame;
	slim_pix pix;
	slim_int dir;
	slim_bool waiting;

	if (TPageDepot_PageEditor(self)->fEditorFlag & SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET)
		return slim_false; /* waiting for TPageEditor_FormatFrameSet */

	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, self->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			frame = TPageDepot_LocateItem(self, pix);
			waiting = (frame->fOutlinePix != slim_pix_nil)
				&& (frame->fBrowserPane != slim_nil)
				&& !(frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET)
				&& !(frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_ONLOAD_DONE);
			TPageDepot_UnlocateItem(self, pix);
			if (waiting)
				return slim_false;
		}
	}
	return slim_true;
}

slim_bool
TPageDepot_RequestReformatFrames(TPageDepot *self, slim_bool in_width_is_resized)
{
	TPageOutline *outline;
	TPageEditor *editor;
	TOutlineItem_Element *ol_elem;
	TEditorItem_Inline *inline_item;
	TPageFrameBase *page_frame;
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	slim_int dir;
	slim_pix pix, parent_pix, box_pix;
	slim_bool skip_descendants, ok = slim_true;

	outline = TPageDepot_PageOutline(self);
	editor = TPageDepot_PageEditor(self);
	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, self->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			skip_descendants = slim_true;
			page_frame = TPageDepot_LockItem(self, pix);
			if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_CLOSED) != SLIM_FLAG_NONE) {
				if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET) != SLIM_FLAG_NONE) {
					if (TBrowserPane_EnablePseudoFrame(self->fPane)) {
						parent_pix = TPageDepot_ParentItem(self, pix);
						if (parent_pix == self->fPageFrameList)
							parent_pix = slim_pix_nil;
						ok = TPageEditor_ResizePseudoFrameSet(editor, pix, parent_pix);
						skip_descendants = slim_false;
					}
				} else if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FILL_WIDTH) != SLIM_FLAG_NONE) {
					if (in_width_is_resized && (page_frame->fOutlinePix != slim_pix_nil)) {
						ol_elem = TPageOutline_LocateItem(outline, page_frame->fOutlinePix);
						if (ol_elem->fEditorElement != slim_pix_nil) {
							box_pix = TPageEditor_ElementBoxPix(editor, ol_elem->fEditorElement);
							if (box_pix != slim_pix_nil) {
								inline_item = TPageEditor_LocateItem(editor, box_pix);
								TPageEditor_RequestReformatPartial(editor, inline_item->fParagraphItem, 0 /* Ugh!: */);
								TPageEditor_UnlocateItem(editor, box_pix);
							}
						}
						TPageOutline_UnlocateItem(outline, page_frame->fOutlinePix);
					}
				}
			}
			if (skip_descendants) {
				TTreeTraverse_SkipDescendants(&trav);
			}
			TPageDepot_UnlockItem(self, pix);
			if (!ok)
				return slim_false;
		}
	}
	return slim_true;
}

void
TPageDepot_NotifyFrameSizeChanged(TPageDepot *self, slim_pix in_page_frame_pix, slim_int in_width, slim_int in_height)
{
	slim_pix inline_pix, para_pix, element_pix = slim_pix_nil;
	TOutlineItem_Element *item;
	TPageFrame *page_frame;
	TEditorItem_Inline *inline_item;
	TEditorItem_IFrame *iframe_item;
	TEditorItem_Paragraph *para;
	TPageEditor *editor;
	slim_int w, h, y, rdx, rdy, dummy;

	if ((self->fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_WAIT_RESTART)) != SLIM_DEPOT_STARTED)
		return;

	page_frame = TPageDepot_LocateItem(self, in_page_frame_pix);
	if (page_frame->fOutlinePix != slim_pix_nil) {
		item = TPageOutline_LocateItem(TPageDepot_PageOutline(self), page_frame->fOutlinePix);
		element_pix = item->fEditorElement;
		TPageOutline_UnlocateItem(TPageDepot_PageOutline(self), page_frame->fOutlinePix);
	}
	if (element_pix != slim_pix_nil) {
		editor = TPageDepot_PageEditor(self);
		inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
		if (inline_pix != slim_pix_nil) {
			inline_item = TPageEditor_LocateItem(editor, inline_pix);
			iframe_item = TPageEditor_LocateItem(editor, inline_item->fParagraphItem);
			y = iframe_item->fRect.fY;
			TPageEditor_InlineRelativeOffsetToParagraph(editor, inline_pix, &rdx, &rdy);
			y += rdy;
			TPageEditor_UnlocateItem(editor, inline_item->fParagraphItem);
			para_pix = TPageEditor_ParentItem(editor, inline_item->fParagraphItem);
			TPageEditor_UnlocateItem(editor, inline_pix);

			w = h = -1;
			if (page_frame->fComputedHeight < in_height) {
				if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT) != SLIM_FLAG_NONE)
					h = in_height;
			} else if (page_frame->fComputedHeight > in_height) {
				if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT) != SLIM_FLAG_NONE)
					h = in_height;
			}
			if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_ZERO_WIDTH)
				h = 0;
			if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_ZERO_HEIGHT)
				h = -1;
			if (page_frame->fComputedWidth < in_width) {
				if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH) != SLIM_FLAG_NONE)
					w = in_width;
			} else if (page_frame->fComputedWidth > in_width) {
				if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH) != SLIM_FLAG_NONE)
					w = in_width;
			}
			if (page_frame->fForcedWidth != w || page_frame->fForcedHeight != h) {
				page_frame->fForcedWidth = w;
				page_frame->fForcedHeight = h;
				para = TPageEditor_LocateItem(editor, para_pix);
				para->fParaFlag &= ~SLIM_EDITOR_PARA_FORMATTED;
				TPageEditor_UnlocateItem(editor, para_pix);
				dummy = 0;
				TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
				TPageEditor_RequestReformatPartial(editor, para_pix, y);
			}
		}
	}
	TPageDepot_UnlocateItem(self, in_page_frame_pix);
}

slim_pix
TPageDepot_NewPageEmbed(TPageDepot *self, slim_pix in_outline_pix)
{
	TPageEmbed *embed;
	slim_pix pix;

	pix = TPageDepot_NewItem(self, sizeof(TPageEmbed));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	embed = TPageDepot_LocateItem(self, pix);
	embed->fOutlinePix = in_outline_pix;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageEmbedList, pix);
	return pix;
}

void
TPageDepot_DeletePageEmbed(TPageDepot *self, slim_pix in_page_embed_pix)
{
	slim_pix entry_pix;

	entry_pix = TPageDepot_FindFocusTargetByPageEmbed(self, in_page_embed_pix);
	if (entry_pix) {
		if (self->fSelectedImageEntry == entry_pix)
			self->fSelectedImageEntry = slim_pix_nil;
		TPageDepot_RemoveItem(self, entry_pix);
	}
	/* Ugh!: */
	TPageDepot_RemoveItem(self, in_page_embed_pix);
}

void
TPageDepot_HideChildren(TPageDepot *self)
{
	TPageDepot_HidePageForms(self);
	TPageDepot_HidePageFrames(self);
	TPageDepot_HidePageEmbeds(self);
}

void
TPageDepot_StartClientPullTimer(TPageDepot *self)
{
	if (self->fClientPullTime < 0)
		return;

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	/*
		We avoid unexpected client-pull in rapid-rendering mode.
		It should be performed after TBrowser_WindowChangeBrowsingMode() is called.
	*/
	if (TBrowserPane_BrowsingMode(self->fPane) == SLIM_BROWSER_RAPID_BROWSING_MODE)
		return;
#endif

	self->fFlag |= SLIM_DEPOT_CLIENTPULL;
	self->fClientPullStart = slimGetTickCount();
}

void
TPageDepot_ClientPull(TPageDepot *self)
{
	TContentRequest req;
	TURLString referer;
	slim_int req_flag, charset;

	req_flag = SLIM_CONTENT_BY_REFRESH|SLIM_CONTENT_CACHE_USEDEFAULT;
	if (self->fFlag & SLIM_DEPOT_REPLACE_IN_CLIENTPULL)
		req_flag |= SLIM_CONTENT_CUR_HISTORY_INHIBIT;
	self->fFlag &= ~SLIM_DEPOT_CLIENTPULL;
	referer = TBrowserPane_URL(self->fPane);
	charset = TBrowserPane_OriginalCharSet(self->fPane);
	if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		charset = SLIM_CHARSET_UTF_8;
	}
	if (TContentRequest_I18NInitializeUS(&req, &self->fPane->fClass->fBrowser->fContentClass,
		req_flag, SLIM_CONTENT_METHOD_GET, referer, self->fClientPullURL,
		charset, self->fPane->fContent) != SLIM_E_OK)
		return; /* SLIM_E_NOMEM, SLIM_E_INVAL */

	if (req.fSchemeID == SLIM_URL_SCHEME_JAVASCRIPT) {
		/* Disallow refresh to javascript uris */
		TContentRequest_Finalize(&req);
		return;
	}

	if ( TURLString_EqualUS(referer,req.fURL) ) {
		TContentRequest_SetCacheMode(&req, SLIM_CONTENT_CACHE_NOCACHE);
	}
	TBrowserPane_SetLocation(self->fPane, self->fPane, &req);
	TContentRequest_Finalize(&req);
}

slim_int
TPageDepot_RequestExternalTextContent(TPageDepot *self, TURLString in_url, slim_int in_mime_type, slim_pix *out_incl_pix)
{
	slim_int err, charset, type;
	slim_pix incl_pix;
	TContentRequest req;

	if (out_incl_pix)
		*out_incl_pix = slim_pix_nil;

	switch (in_mime_type) {
	case SLIM_MIME_TEXT_CSS:
		self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_CSS;
		type = SLIM_PAGEINCL_TYPE_STYLESHEET;
		break;
	case SLIM_MIME_TEXT_JAVASCRIPT:
		self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_SCRIPT;
		type = SLIM_PAGEINCL_TYPE_SCRIPT;
		break;
	default:
		type = SLIM_PAGEINCL_TYPE_BASE;
		SLIM_ASSERT(slim_false);
		break;
	}

	if(URLSchemeInfo_CompareURL(TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(self->fPane)),
		in_url, TBrowserPane_URL(self->fPane), SLIM_URLSS_CMP_ALL)){
		return SLIM_E_INVAL;
	}

	charset = TBrowserPane_OriginalCharSet(self->fPane);
	if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		charset = SLIM_CHARSET_UTF_8;
	}
	err = TContentRequest_I18NInitializeUS(
			&req, &TPageDepot_Browser(self)->fContentClass,
			SLIM_CONTENT_ASTEXT|SLIM_CONTENT_CACHE_INHERIT, SLIM_CONTENT_METHOD_GET, 
			TBrowserPane_URL(self->fPane), in_url, charset, self->fPane->fContent);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		return SLIM_E_INVAL;
	}

	err = TPageDepot_RequestInclusion(self, &req, type, in_mime_type, SLIM_DEPOT_REQINCL_SHARE_INCL, &incl_pix);
	TContentRequest_Finalize(&req);

	if (err == SLIM_PAGEINCL_E_ERROR)
		return SLIM_E_NOMEM;
	if (err == SLIM_PAGEINCL_E_INVAL)
		return SLIM_E_INVAL;

	if(!TPageDepot_ChangeInclusionTypePix(self, incl_pix, type)){
		TPageDepot_TidyInclusionPix(self, incl_pix);
		TPageDepot_RemoveItem(self, incl_pix);
		return SLIM_E_INVAL;
	}
	if (out_incl_pix)
		*out_incl_pix = incl_pix;
	return SLIM_E_OK;
}

/*
	return values
		SLIM_E_OK		success to request script
		SLIM_E_NOMEM	no memory
		SLIM_E_INVAL	script is disabled or url is invalid
 */
slim_int
TPageDepot_RequestIncludeScript(TPageDepot *self, TURLString in_url, slim_pix *out_pix)
{
#ifdef SLIM_CONFIG_DOM
	slim_int err;

	self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_SCRIPT;
	if (TBrowserPane_ScriptDisables(self->fPane) & SLIM_DEPOT_DISABLE_SCRIPT_SRC)
		return SLIM_E_INVAL;
	err = TPageDepot_RequestExternalScript(self, in_url, out_pix);
	if (err != SLIM_E_OK) {
		*out_pix = slim_pix_nil;
	}
	return err;
#else
	self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_SCRIPT;
	return SLIM_E_INVAL;
#endif
}

slim_bool
TPageDepot_CanAcceptCSSMediaTypes(TPageDepot *self, slim_int in_media_types)
{
	return TCSSParser_CanAcceptMediaTypes(&self->fCSSParser, in_media_types);
}

static slim_pix
TPageDepot_FindPageStyle(TPageDepot *self, slim_pix in_parent_pix,
						 slim_int in_source, slim_opaque in_identifier)
{
	TPageStyle *style;
	slim_pix pix;
	slim_bool found = slim_false;

	pix = TPageDepot_FirstChild(self, in_parent_pix);
	while (pix) {
		style = TPageDepot_LocateItem(self, pix);
		if (TPageStyle_Source(style) == in_source &&
			style->fStyleState == SLIM_PAGESTYLE_STATE_UNAPPLIED) {
			switch (in_source) {
			case SLIM_PAGESTYLE_SRC_EMBEDDED:
			case SLIM_PAGESTYLE_SRC_LINKED:
				if ((slim_pix)(style->fIdentifier) == (slim_pix)in_identifier
					&& (slim_pix)in_identifier != slim_pix_nil)
					found = slim_true;
				break;
			case SLIM_PAGESTYLE_SRC_IMPORTED:
				if ((slim_int)(style->fIdentifier) == (slim_int)in_identifier
					&& (slim_int)in_identifier >= 0)
					found = slim_true;
				break;
			default:
				break;
			}
		}
		TPageDepot_UnlocateItem(self, pix);
		if (found)
			return pix;
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_pix_nil;
}
						 
static slim_bool
TPageDepot_SetPageStyleParam(TPageDepot *self, slim_pix in_page_style_pix,
							 slim_opaque in_identifier, TURLString in_url,
							 slim_int in_media_types, TFixedString in_title,
							 slim_int in_flag)
{
	TPageStyle *style;
	TURLString url;
	TFixedString title;

	if (in_url) {
		url = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (url == slim_nil)
			return slim_false;
#endif
	} else {
		url = slim_nil;
	}
	if (in_title) {
		title = FixedString_NewFS(in_title);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (title == slim_nil) {
			if (url)
				TURLString_Delete(url);
			return slim_false;
		}
#endif
	} else {
		title = slim_nil;
	}
	TPageDepot_TidyPageStyle(self, in_page_style_pix);
	style = TPageDepot_LocateItem(self, in_page_style_pix);
	style->fStyleFlag = in_flag;
	style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
	style->fIdentifier = in_identifier;
	style->fMediaTypes = in_media_types;
	style->fURL = url;
	style->fTitle = title;
	style->fInclusionPix = slim_pix_nil;
	/* style->fAtMediaTypes = SLIM_FLAG_NONE; */	/* keep for reusing imported page style */
	TPageDepot_UnlocateItem(self, in_page_style_pix);
	return slim_true;
}

slim_bool 
TPageDepot_ReadHTMLStyleAttribute(TPageDepot *self, slim_pix in_pix, slim_bool *out_css, 
								slim_int *out_media_types, TFixedString *out_title, slim_int *out_flag)
{
	TNetDoc *netdoc = TPageDepot_NetDoc(self);
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TOutlineItem_Element *item;
	TOutlineAttributesReader reader;
	TFixedString title = slim_nil;
	slim_bool css = slim_true;
	slim_int err = SLIM_E_OK, media_types, mimetype;
	slim_pix attr_pix;

	media_types = self->fClass->fDefaultMediaType;
	item = TPageOutline_LocateItem(outline, in_pix);
	attr_pix = item->fAttrPix;
	TPageOutline_UnlocateItem(outline, in_pix);
	TOutlineAttributesReader_Start(&reader, outline, attr_pix);
	while (TOutlineAttributesReader_Next(&reader, slim_nil, slim_nil, slim_nil)) {
		switch (TOutlineNameID_ToHTMLAttrInfo(reader.fNameID)->fBase.fID) {
		case SLIM_TKID_HTAT_media:
			if (reader.fValue.len > 0)
				media_types = slim_www_read_html_media(self,reader.fValue.s, reader.fValue.len);
			break;
		case SLIM_TKID_HTAT_type:
			if (MIMEInfo_ReadContentTypeHeader(
				netdoc->fContentParserStore.uContentParser.fClass->fMIMEInfoClass,
				reader.fValue.s, reader.fValue.len, &mimetype, slim_nil)) {
				css = (mimetype == SLIM_MIME_TEXT_CSS);
			}
			break;
		case SLIM_TKID_HTAT_title:
			SLIM_ASSERT(title == slim_nil);
			title = FixedString_NewSS(reader.fValue.s, reader.fValue.len);
			if (title == slim_nil)
				err = SLIM_E_NOMEM;
			break;
		default:
			break;
		}
		if (err == SLIM_E_NOMEM)
			break;
	}
	TOutlineAttributesReader_End(&reader);
	/* ignore href attribute of LINK tag, when SLIM_E_INVAL */
	if (err == SLIM_E_NOMEM)
		return slim_false;
	*out_css = css;
	*out_media_types = media_types;
	*out_title = title;
	*out_flag = SLIM_PAGESTYLE_SRC_EMBEDDED;
	return slim_true;
}

slim_pix
TPageDepot_NewPageStyle(TPageDepot *self, slim_opaque in_identifier, TURLString in_url,
						slim_int in_media_types, TFixedString in_title, slim_int in_flag, slim_int in_charset)
{
	TPageStyle *style;
	slim_pix pix;

	pix = TPageDepot_NewItem(self, sizeof(TPageStyle));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (!TPageDepot_SetPageStyleParam(self, pix, in_identifier,
		in_url, in_media_types, in_title, in_flag)) {
		TPageDepot_RemoveItem(self, pix);
		return slim_pix_nil;
	}
	style = TPageDepot_LocateItem(self, pix);
	style->fAtMediaTypes = SLIM_FLAG_NONE;
	style->fCharSet = in_charset;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

void TPageDepot_DeletePageStyle(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageDepot_TidyPageStyle(self, in_page_style_pix);
	TPageDepot_RemoveItem(self, in_page_style_pix);
}

static void
TPageDepot_SelectPageStyle(TPageDepot *self, TPageStyle *in_style)
{
	TFixedString sel_group;
	slim_int flag;
	slim_bool select = slim_false;

	switch (in_style->fStyleFlag & SLIM_PAGESTYLE_SRCMASK) {
	case SLIM_PAGESTYLE_SRC_EMBEDDED:
		flag = SLIM_SGFLAG_EMBED_PREFERRED_SELECTED|SLIM_SGFLAG_EMBED_PREFERRED_DESELECTED;
		break;
	case SLIM_PAGESTYLE_SRC_LINKED:
		if (TPageStyle_IsAlternate(in_style)) {
			flag = SLIM_SGFLAG_LINK_ALTERNATE_SELECTED|SLIM_SGFLAG_LINK_ALTERNATE_DESELECTED;
		} else {
			flag = SLIM_SGFLAG_LINK_PREFERRED_SELECTED|SLIM_SGFLAG_LINK_PREFERRED_DESELECTED;
		}
		break;
	default:
		/* @import stylesheets are already (de)selected when they are imported. */
		return;
	}

	if (self->fPane->fDefaultStyleGroup == slim_nil
		&& in_style->fTitle != slim_nil
		&& !TPageStyle_IsAlternate(in_style)
		&& (self->fPane->fStyleGroupFlag & flag) != SLIM_FLAG_NONE
		&& (self->fPane->fStyleGroupFlag & flag) != flag) {
		self->fPane->fDefaultStyleGroup = FixedString_NewFS(in_style->fTitle);	/* Ugh!: memory error */
	}
	if (self->fPane->fSelectedStyleGroup != slim_nil)
		sel_group = self->fPane->fSelectedStyleGroup;
	else
		sel_group = self->fPane->fDefaultStyleGroup;

	switch (in_style->fStyleFlag & SLIM_PAGESTYLE_SRCMASK) {
	case SLIM_PAGESTYLE_SRC_EMBEDDED:
		if (in_style->fTitle == slim_nil) {
			select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_EMBED_PERSISTENT);
		} else if ((self->fPane->fStyleGroupFlag & flag) == flag) {
			select = slim_true;
		} else if ((self->fPane->fStyleGroupFlag & flag) == SLIM_FLAG_NONE) {
			select = slim_false;
		} else if (sel_group != slim_nil && TFixedString_EqualFS(in_style->fTitle, sel_group)) {
			select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_EMBED_PREFERRED_SELECTED);
		} else {
			select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_EMBED_PREFERRED_DESELECTED);
		}
		break;
	case SLIM_PAGESTYLE_SRC_LINKED:
		if (TPageStyle_IsAlternate(in_style)) {
			if (in_style->fTitle == slim_nil) {
				select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_LINK_PSEUDO_ALTERNATE);
			} else if ((self->fPane->fStyleGroupFlag & flag) == flag) {
				select = slim_true;
			} else if ((self->fPane->fStyleGroupFlag & flag) == SLIM_FLAG_NONE) {
				select = slim_false;
			} else if (sel_group != slim_nil && TFixedString_EqualFS(in_style->fTitle, sel_group)) {
				select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_LINK_ALTERNATE_SELECTED);
			} else {
				select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_LINK_ALTERNATE_DESELECTED);
			}
		} else {
			if (in_style->fTitle == slim_nil) {
				select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_LINK_PERSISTENT);
			} else if ((self->fPane->fStyleGroupFlag & flag) == flag) {
				select = slim_true;
			} else if ((self->fPane->fStyleGroupFlag & flag) == SLIM_FLAG_NONE) {
				select = slim_false;
			} else if (sel_group != slim_nil && TFixedString_EqualFS(in_style->fTitle, sel_group)) {
				select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_LINK_PREFERRED_SELECTED);
			} else {
				select = (self->fPane->fStyleGroupFlag & SLIM_SGFLAG_LINK_PREFERRED_DESELECTED);
			}
		}
		break;
	default:
		break;
	}

	if (select)
		in_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_SELECTED;
	else
		in_style->fStyleFlag &= ~SLIM_PAGESTYLE_FLAG_SELECTED;
}

#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_bool
TPageDepot_IsDisabledPageStyle(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageStyle *page_style;
	slim_bool is_disabled;

	page_style = TPageDepot_LocateItem(self, in_page_style_pix);
	is_disabled = (!TPageStyle_IsSelected(page_style));
	TPageDepot_UnlocateItem(self, in_page_style_pix);
	return is_disabled;
}

slim_bool
TPageDepot_SetDisabledPageStyle(TPageDepot *self, slim_pix in_page_style_pix, slim_bool in_disabled)
{
	TPageStyle *page_style;
	slim_bool old_disabled;

	page_style = TPageDepot_LocateItem(self, in_page_style_pix);
	old_disabled = (!TPageStyle_IsSelected(page_style));
	if ((old_disabled && in_disabled) || ((!old_disabled) && (!in_disabled))) {
		/* does nothing */
		TPageDepot_UnlocateItem(self, in_page_style_pix);
		return slim_false;
	}
	if (in_disabled)
		page_style->fStyleFlag &= ~SLIM_PAGESTYLE_FLAG_SELECTED;
	else
		page_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_SELECTED;
	TPageDepot_UnlocateItem(self, in_page_style_pix);
	return slim_true;
}
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
static void
TPageDepot_InitPageStyle(TPageDepot *self, slim_pix in_page_style_pix, slim_bool in_start, slim_bool in_keep_selected)
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
static void
TPageDepot_InitPageStyle(TPageDepot *self, slim_pix in_page_style_pix, slim_bool in_start)
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
{
	TPageStyle *style;
	slim_int style_src;
	slim_bool req;

	style = TPageDepot_LockItem(self, in_page_style_pix);
	style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
	style->fStyleFlag &= ~(SLIM_PAGESTYLE_FLAG_PROCESSED|SLIM_PAGESTYLE_FLAG_MUTATED);
	style_src = TPageStyle_Source(style);
	if (in_start) {
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
		if (!in_keep_selected)
			TPageDepot_SelectPageStyle(self, style);
		if (TPageDepot_CanAcceptCSSMediaTypes(self, style->fMediaTypes)) {
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
		TPageDepot_SelectPageStyle(self, style);
		if (TPageStyle_IsSelected(style) &&
			TPageDepot_CanAcceptCSSMediaTypes(self, style->fMediaTypes)) {
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
			if (style_src == SLIM_PAGESTYLE_SRC_EMBEDDED) {
				req = !(TBrowserPane_CSSDisables(self->fPane) & SLIM_DEPOT_DISABLE_CSS_STYLETAG);
				if (req) {
					style->fStyleState = SLIM_PAGESTYLE_STATE_WAIT_IMPORT;
				}
			} else {
				self->fFlag |= SLIM_DEPOT_PANEHAS_EXT_CSS;
				if (style_src == SLIM_PAGESTYLE_SRC_LINKED)
					req = !(TBrowserPane_CSSDisables(self->fPane) & SLIM_DEPOT_DISABLE_CSS_LINK);
				else
					req = !(TBrowserPane_CSSDisables(self->fPane) & SLIM_DEPOT_DISABLE_CSS_IMPORT);
				if (req) {
					style->fStyleState = SLIM_PAGESTYLE_STATE_WAIT_REQUEST;
				}
			}
		} 
	} else {
		style->fStyleFlag &= ~SLIM_PAGESTYLE_FLAG_SELECTED;
	}

	TPageDepot_UnlockItem(self, in_page_style_pix);
}

static slim_pix
TPageDepot_AppendPageStyle(TPageDepot *self, slim_pix in_parent_pix, slim_opaque in_identifier,
						   TURLString in_url, slim_int in_media_types, TFixedString in_title,
						   slim_int in_flag, slim_int in_charset)
{
	slim_pix style_pix;
	TPageStyle *page_style;
	slim_pix style_incl_pix;

	style_pix = TPageDepot_FindPageStyle(self, in_parent_pix,
		(in_flag & SLIM_PAGESTYLE_SRCMASK), in_identifier);
	if (style_pix) {
		page_style = TPageDepot_LockItem(self, style_pix);
		style_incl_pix = page_style->fInclusionPix;
		if (!TPageDepot_SetPageStyleParam(self, style_pix, in_identifier,
			in_url, in_media_types, in_title, in_flag)) {
			TPageDepot_UnlockItem(self, style_pix);
			return slim_pix_nil;
		}
		if (style_incl_pix != slim_pix_nil) {
			TPageDepot_StyleSheetsInclusionUnref(self, style_incl_pix);
 		}
		TPageDepot_UnlockItem(self, style_pix);
	} else {
		style_pix = TPageDepot_NewPageStyle(self, in_identifier,
			in_url, in_media_types, in_title, in_flag, in_charset);
		if (style_pix == slim_pix_nil)
			return slim_pix_nil;
	}
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	TPageDepot_InitPageStyle(self, style_pix, slim_true, slim_false);
#else /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	TPageDepot_InitPageStyle(self, style_pix, slim_true);
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	TPageDepot_ChainChildLast(self, in_parent_pix, style_pix);
	return style_pix;
}

slim_bool
TPageDepot_ComparePageStyleParam(TPageDepot *self, slim_pix in_page_style_pix, slim_opaque in_identifier,
	TURLString in_url, slim_int in_media_types, TFixedString in_title, slim_int in_flag)
{
	TPageStyle *page_style;
	slim_bool equal;

	page_style = TPageDepot_LocateItem(self, in_page_style_pix);
	equal = ((page_style->fStyleFlag & (SLIM_PAGESTYLE_SRCMASK|
		SLIM_PAGESTYLE_FLAG_ALTERNATE|SLIM_PAGESTYLE_FLAG_INBODY)) == in_flag) &&
		(page_style->fIdentifier == in_identifier) &&
		TURLString_EqualUS(page_style->fURL, in_url) &&
		(page_style->fMediaTypes == in_media_types);
	if (equal) {
		if (in_title != slim_nil)
			equal = (page_style->fTitle != slim_nil && TFixedString_EqualFS(page_style->fTitle, in_title));
		else
			equal = (page_style->fTitle == slim_nil);
	}
	TPageDepot_UnlocateItem(self, in_page_style_pix);
	return equal;
}

slim_pix
TPageDepot_FindNextPageStyle(TPageDepot *self, slim_pix in_outline_pix, slim_int in_outline_dir)
{
	slim_pix style_pix;
	TPageStyle *page_style;
	slim_int cmp;
	TPageOutline *outline;
	TGenerationPixInfo info, cur_info;

	outline = TPageDepot_PageOutline(self);
	info.fOriginPix = in_outline_pix;
	info.fDepth = TPageOutline_Generation(outline, in_outline_pix);
	info.fDir = in_outline_dir;
	cur_info.fDir = SLIM_DOWN;

	style_pix = TPageDepot_FirstChild(self, self->fPageStyleTree);
	while (style_pix != slim_pix_nil) {
		page_style = TPageDepot_LocateItem(self, style_pix);
		SLIM_ASSERT(TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED ||
					TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_LINKED);
		cur_info.fOriginPix = (slim_pix)page_style->fIdentifier;
		cur_info.fDepth = TPageOutline_Generation(outline, cur_info.fOriginPix);
		TPageDepot_UnlocateItem(self, style_pix);
		if (cur_info.fOriginPix == slim_pix_nil)
			goto next;
		cmp = TPageOutline_NodeCmp2(outline, &info, &cur_info);
		SLIM_ASSERT(cmp != SLIM_NODE_CMP_DIFFERENT_TREE);
		if (cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL)
			break;
next:
		style_pix = TPageDepot_NextItem(self, style_pix);
	}
	return style_pix;
}

void
TPageDepot_MarkPageStyleMutated(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageStyle *page_style;

	page_style = TPageDepot_LocateItem(self, in_page_style_pix);
	page_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_MUTATED;
	TPageDepot_UnlocateItem(self, in_page_style_pix);
}

void
TPageDepot_UnbindPageStyle(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageStyle *page_style;
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	slim_int dir;
	slim_pix page_style_pix;
	
	tree = &self->fTree;
	self->fFlag |= SLIM_DEPOT_HAS_SWAPPED_OUT_CSS;
	
	TDepotTreeTraverse_Initialize(&trav, in_page_style_pix, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &page_style_pix, &dir);	/* skip root */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, in_page_style_pix, SLIM_UP)) {
			break;
		}
		TDepotTreeTraverse_Next(&trav, tree, &page_style_pix, &dir);
		if (dir == SLIM_DOWN) {
			page_style = TPageDepot_LocateItem(self, page_style_pix);
			page_style->fIdentifier = (slim_opaque)slim_pix_nil;	/* outline pix */
			if (page_style->fInclusionPix != slim_pix_nil) {
				TPageDepot_StyleSheetsInclusionUnref(self, page_style->fInclusionPix);
			}
			TPageDepot_UnlocateItem(self, page_style_pix);
			TPageDepot_TidyPageStyle(self, page_style_pix);
		}
	}
	page_style = TPageDepot_LocateItem(self, in_page_style_pix);
	page_style->fIdentifier = (slim_opaque)slim_pix_nil;	/* outline pix */
	if (page_style->fInclusionPix != slim_pix_nil) {
		TPageDepot_StyleSheetsInclusionUnref(self, page_style->fInclusionPix);
	}
	TPageDepot_UnlocateItem(self, in_page_style_pix);
}

void
TPageDepot_UnchainPageStyle(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageDepot_ChainChildLast(self, self->fUnchainPageStyleTree, in_page_style_pix);
}

static slim_bool
TPageDepot_CheckIncludedCSSLoop(TPageDepot *self, slim_pix in_pix, TURLString in_url)
{
	slim_pix pix;
	TPageStyle *page_style;
	slim_bool loop;

	pix = in_pix;
	while (pix && pix != self->fPageStyleTree) {
		page_style = TPageDepot_LocateItem(self, pix);
		loop = (page_style->fURL != slim_nil && TURLString_EqualUS(page_style->fURL, in_url));
		TPageDepot_UnlocateItem(self, pix);
		if (loop)
			return slim_true;
		pix = TPageDepot_ParentItem(self, pix);
	}
	return slim_false;
}

slim_int
TPageDepot_RequestEmbeddedStyle(TPageDepot *self, slim_pix in_outline_pix,
								slim_int in_media_types, TFixedString in_title,
								slim_int in_flag, slim_pix *out_page_style_pix)
{
	TPageOutline *outline;
	slim_pix style_pix;
	slim_int charset;

	charset = TBrowserPane_OriginalCharSet(self->fPane);

	SLIM_ASSERT(charset != SLIM_CHARSET_UNCERTAIN);

	style_pix = TPageDepot_NewPageStyle(self, (slim_opaque)in_outline_pix,
		TNetDoc_BaseURL(TBrowserPane_NetDoc(self->fPane)), in_media_types, in_title, in_flag, charset);
	if (style_pix == slim_pix_nil)
		return SLIM_E_NOMEM;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	TPageDepot_InitPageStyle(self, style_pix, slim_true, slim_false);
#else /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	TPageDepot_InitPageStyle(self, style_pix, slim_true);
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

	outline = TPageDepot_PageOutline(self);
	if (in_outline_pix != slim_pix_nil && !TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
		TPageDepot_ChainChildLast(self, self->fUnchainPageStyleTree, style_pix);
	} else {
		TPageDepot_ChainChildLast(self, self->fPageStyleTree, style_pix);
	}
	if (out_page_style_pix)
		*out_page_style_pix = style_pix;
	return SLIM_E_OK;
}

slim_int
TPageDepot_RequestLinkedStyle(TPageDepot *self, slim_pix in_outline_pix, TURLString in_url,
							  slim_int in_media_types, TFixedString in_title,
							  slim_int in_flag, slim_int in_charset, slim_pix *out_page_style_pix)
{
	TPageOutline *outline;
	slim_pix style_pix;

	style_pix = TPageDepot_NewPageStyle(self,
		(slim_opaque)in_outline_pix, in_url, in_media_types, in_title, in_flag, in_charset);
	if (style_pix == slim_pix_nil)
		return SLIM_E_NOMEM;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	TPageDepot_InitPageStyle(self, style_pix, slim_true, slim_false);
#else /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	TPageDepot_InitPageStyle(self, style_pix, slim_true);
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

	outline = TPageDepot_PageOutline(self);
	if (in_outline_pix != slim_pix_nil && !TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
		TPageDepot_ChainChildLast(self, self->fUnchainPageStyleTree, style_pix);
	} else {
		TPageDepot_ChainChildLast(self, self->fPageStyleTree, style_pix);
	}
	if (out_page_style_pix)
		*out_page_style_pix = style_pix;
	return SLIM_E_OK;
}

slim_int
TPageDepot_RequestImportedStyle(TPageDepot *self, slim_int in_offset,
								slim_pix in_src_style_pix, TURLString in_url,
								slim_int in_media_types, slim_int in_flag,
								slim_pix *out_page_style_pix)
{
	TPageStyle *page_style;
	slim_pix style_pix;
	slim_int charset;

	if (TPageDepot_CheckIncludedCSSLoop(self, in_src_style_pix, in_url))
		return SLIM_E_INVAL;
	page_style = TPageDepot_LocateItem(self, in_src_style_pix);
	charset = page_style->fCharSet;
	TPageDepot_UnlocateItem(self, in_src_style_pix);
	style_pix = TPageDepot_AppendPageStyle(self, in_src_style_pix,
		(slim_opaque)in_offset, in_url, in_media_types, slim_nil /* no title */, in_flag, charset);
	if (style_pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	if (out_page_style_pix)
		*out_page_style_pix = style_pix;
	return SLIM_E_OK;
}

static void
TPageDepot_RemoveBOM(slim_char *in_s, slim_int in_len, slim_int in_chset, slim_split_ss *out_ss)
{
	slim_split_ss ss;
	slim_char *s;
	slim_int s_len;

	/*
	 * Shift_JIS doesn't include replacement character like Unicode.
	 * Then, PageDepot_MakeConvertedString() replaces BOM to ZENKAKU space in original string.
	 * So, this function removes BOM and a head of ZENKAKU space in converted string.
	 */

	s = in_s;
	s_len = in_len;
	SLIM_SPLIT_SS_SET(ss, s, s_len);
	switch (in_chset) {
	case SLIM_CHARSET_UTF_8:
		if (ss.len > 3 && ss.s[0] == 0xef && ss.s[1] == 0xbb && ss.s[2] == 0xbf) { /* U+FEFF, BOM */
			SLIM_SS_FORWARD(ss.s, ss.len, 3);
		}
		break;
	case SLIM_CHARSET_SHIFT_JIS:
		if (ss.len > 2 && ss.s[0] == 0x81 && ss.s[1] == 0x40) { /* 0x8140, ZENKAKU space in Shift_JIS */
			SLIM_SS_FORWARD(ss.s, ss.len, 2);
		}
		break;
	case SLIM_CHARSET_EUC_JP:
		/*
		 * SLIM_CONFIG_LANGSET_JAPANESE_EUC macro is defined in config file.
		 * However NetFront doesn't support this macro.
		 */
		SLIM_ASSERT(slim_false);
		break;
	default:
		break;
	}
	SLIM_SPLIT_SS_SET(*out_ss, ss.s, ss.len);
}

slim_int
TPageDepot_ParseCSSText(TPageDepot *self, slim_pix in_page_style_pix,
						slim_char *in_s, slim_int in_len,
						slim_int in_charset, slim_int in_dir)
{
	TCSSParserCookie cookie;
	TPageStyle *page_style;
	slim_int flag;

	page_style = TPageDepot_LockItem(self, in_page_style_pix);
	if (in_s) {
		flag = page_style->fStyleFlag;
		flag &= ~(SLIM_PAGESTYLE_SRCMASK|SLIM_PAGESTYLE_FLAG_PROCESSED);
		flag |= SLIM_PAGESTYLE_SRC_IMPORTED;
		cookie.fPageStylePix = in_page_style_pix;
		cookie.fBaseURL = page_style->fURL;
		cookie.fStyleSheet.s = in_s;
		cookie.fStyleSheet.len = in_len;
		cookie.fCharset = in_charset;
		cookie.fImportPageStyleFlag = flag;
		cookie.fDoImport = (in_dir == SLIM_DOWN);
		cookie.fAtMediaTypes = SLIM_FLAG_NONE;
		TCSSParser_Parse(&self->fCSSParser, &cookie);
		page_style->fAtMediaTypes |= cookie.fAtMediaTypes;
	}

	if (in_dir == SLIM_DOWN)
		page_style->fStyleState = SLIM_PAGESTYLE_STATE_WAIT_APPLY;
	else
		page_style->fStyleState = SLIM_PAGESTYLE_STATE_APPLIED;
	TPageDepot_UnlockItem(self, in_page_style_pix);
	return SLIM_E_OK;
}

static slim_int
TPageDepot_ParseEmbeddedCSS(TPageDepot *self, slim_pix in_page_style_pix, slim_int in_dir)
{
	TPageStyle *page_style;
	TPageMaker *pmaker;
	slim_int err = SLIM_E_NOTFOUND;

	pmaker = TBrowserPane_PageMaker(self->fPane);
	if (pmaker->fClass && pmaker->fClass->fRegisterStyleProc) {
		page_style = TPageDepot_LockItem(self, in_page_style_pix);
		err = (pmaker->fClass->fRegisterStyleProc)(pmaker,
			(slim_pix)page_style->fIdentifier /* outline pix */,
			in_page_style_pix, in_dir);
		TPageDepot_UnlockItem(self, in_page_style_pix);
	}
	if (err == SLIM_E_NOTFOUND) {
		/* update page style state */
		TPageDepot_ParseCSSText(self, in_page_style_pix,
			slim_nil, 0, SLIM_CHARSET_US_ASCII, in_dir);
	}
	return err;
}

enum {
	SLIM_CSS_CHARSET_BOMTYPE_32_BE = 0,
	SLIM_CSS_CHARSET_BOMTYPE_32_LE,
	SLIM_CSS_CHARSET_BOMTYPE_32_2143,
	SLIM_CSS_CHARSET_BOMTYPE_32_3412,
	SLIM_CSS_CHARSET_BOMTYPE_8,
	SLIM_CSS_CHARSET_BOMTYPE_16_BE,
	SLIM_CSS_CHARSET_BOMTYPE_16_LE,
	SLIM_CSS_CHARSET_BOMTYPE_NONE,
	SLIM_CSS_CHARSET_BOMTYPES
};

static slim_bool
PageDepot_FindBOM(slim_byte *in_bytes, slim_int in_bytes_len, slim_int *out_bom_type, slim_int *out_bom_len)
{
	slim_int i;
	struct {
		slim_int type;
		slim_int len;
		slim_byte bytes[4];
	} table[] = {
		{ SLIM_CSS_CHARSET_BOMTYPE_32_BE, 4, { 0x00, 0x00, 0xfe, 0xff }},
		{ SLIM_CSS_CHARSET_BOMTYPE_32_LE, 4, { 0xff, 0xfe, 0x00, 0x00 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_32_2143, 4, { 0x00, 0x00, 0xff, 0xfe }},
		{ SLIM_CSS_CHARSET_BOMTYPE_32_3412, 4, { 0xfe, 0xff, 0x00, 0x00 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_8, 3, { 0xef, 0xbb, 0xbf }},
		{ SLIM_CSS_CHARSET_BOMTYPE_16_BE, 2, { 0xfe, 0xff }},
		{ SLIM_CSS_CHARSET_BOMTYPE_16_LE, 2, { 0xff, 0xfe }}
	};

	SLIM_ASSERT(out_bom_type != slim_nil);
	SLIM_ASSERT(out_bom_len != slim_nil);

	for (i = 0; i < SLIM_ARRAYSIZE(table); i++) {
		if (in_bytes_len < table[i].len) {
			continue;
		}
		if (!slim_memcmp(in_bytes, table[i].bytes, table[i].len)) {
			*out_bom_type = table[i].type;
			*out_bom_len = table[i].len;
			return slim_true;
		}
	}
	return slim_false;
}

static slim_int
PageDepot_CharBytes(slim_int in_bom_type)
{
	switch (in_bom_type) {
	case SLIM_CSS_CHARSET_BOMTYPE_NONE:
	case SLIM_CSS_CHARSET_BOMTYPE_8:
		return 1;
	case SLIM_CSS_CHARSET_BOMTYPE_16_BE:
	case SLIM_CSS_CHARSET_BOMTYPE_16_LE:
		return 2;
	case SLIM_CSS_CHARSET_BOMTYPE_32_BE:
	case SLIM_CSS_CHARSET_BOMTYPE_32_LE:
	case SLIM_CSS_CHARSET_BOMTYPE_32_2143:
	case SLIM_CSS_CHARSET_BOMTYPE_32_3412:
		return 4;
	default:
		SLIM_ASSERT(slim_false);
	}
	return 1;
}

static slim_bool
PageDepot_GetCharByBOM(slim_byte *in_bytes, slim_int in_bytes_len, slim_int in_bom_type, slim_word *out_ch)
{
	slim_int len;
	SLIM_ASSERT(out_ch != slim_nil);

	len = PageDepot_CharBytes(in_bom_type);
	if (in_bytes_len < len) {
		return slim_false;
	}
	switch (in_bom_type) {
	case SLIM_CSS_CHARSET_BOMTYPE_NONE:
	case SLIM_CSS_CHARSET_BOMTYPE_8:
		*out_ch = *in_bytes;
		break;
	case SLIM_CSS_CHARSET_BOMTYPE_16_BE:
		*out_ch = SLIM_PEEK_16_BE_UA(in_bytes);
		break;
	case SLIM_CSS_CHARSET_BOMTYPE_16_LE:
		*out_ch = SLIM_PEEK_16_LE_UA(in_bytes);
		break;
	case SLIM_CSS_CHARSET_BOMTYPE_32_BE:
		*out_ch = SLIM_PEEK_32_BE_UA(in_bytes);
		break;
	case SLIM_CSS_CHARSET_BOMTYPE_32_LE:
		*out_ch = SLIM_PEEK_32_LE_UA(in_bytes);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static slim_int
PageDepot_GetCharSetByBOM(slim_int in_bom_type, slim_bool in_utf16, slim_bool in_utf32)
{
	if (in_utf16) {
		switch (in_bom_type) {
		case SLIM_CSS_CHARSET_BOMTYPE_NONE:
			return SLIM_CHARSET_UTF_16BE;
		case SLIM_CSS_CHARSET_BOMTYPE_16_BE:
			return SLIM_CHARSET_UTF_16BE;
		case SLIM_CSS_CHARSET_BOMTYPE_16_LE:
			return SLIM_CHARSET_UTF_16LE;
		default:
			return SLIM_CHARSET_UNKNOWN;
		}
	}
	if (in_utf32) {
		switch (in_bom_type) {
		case SLIM_CSS_CHARSET_BOMTYPE_NONE:
			/* return SLIM_CHARSET_UTF_32BE; */
			return SLIM_CHARSET_UNKNOWN;
		case SLIM_CSS_CHARSET_BOMTYPE_32_BE:
			/* return SLIM_CHARSET_UTF_32BE; */
			return SLIM_CHARSET_UNKNOWN;
		case SLIM_CSS_CHARSET_BOMTYPE_32_LE: 
			/* return SLIM_CHARSET_UTF_32LE; */
			return SLIM_CHARSET_UNKNOWN;
		default:
			return SLIM_CHARSET_UNKNOWN;
		}
	}
	switch (in_bom_type) {
	case SLIM_CSS_CHARSET_BOMTYPE_8:
		return SLIM_CHARSET_UTF_8;
	case SLIM_CSS_CHARSET_BOMTYPE_16_BE:
		return SLIM_CHARSET_UTF_16BE;
	case SLIM_CSS_CHARSET_BOMTYPE_16_LE:
		return SLIM_CHARSET_UTF_16LE;
	case SLIM_CSS_CHARSET_BOMTYPE_32_BE:
		/* charset = SLIM_CHARSET_UTF_32BE; */
		return SLIM_CHARSET_UNKNOWN;
	case SLIM_CSS_CHARSET_BOMTYPE_32_LE:
		/* charset = SLIM_CHARSET_UTF_32LE; */
		return SLIM_CHARSET_UNKNOWN;
	default:
		return SLIM_CHARSET_UNKNOWN;
	}
}

static slim_bool
PageDepot_FindAtCharset(slim_byte *in_bytes, slim_int in_bytes_len, slim_int in_bom_type, slim_int *out_charset_len)
{
	static const slim_byte charset_bytes[] = { /* @charset " */
		0x40, 0x63, 0x68, 0x61, 0x72, 0x73, 0x65, 0x74, 0x20, 0x22
	};
	slim_int i, charset_len, bytes_len, char_bytes;
	slim_byte *bytes;
	slim_word ch;
	slim_bool ok;

	SLIM_ASSERT(out_charset_len != slim_nil);

	charset_len = SLIM_ARRAYSIZE(charset_bytes);
	char_bytes = PageDepot_CharBytes(in_bom_type);
	bytes = in_bytes;
	bytes_len = in_bytes_len;
	*out_charset_len = 0;

	if (in_bytes_len < charset_len * char_bytes) {
		return slim_false;
	}

	for (i = 0; i < charset_len; i++) {
		ok = PageDepot_GetCharByBOM(bytes, bytes_len, in_bom_type, &ch);
		if (!ok || ch != charset_bytes[i]) {
			return slim_false;
		}
		bytes += char_bytes;
		bytes_len -= char_bytes;
	}
	*out_charset_len = charset_len * char_bytes;
	return slim_true;
}

static slim_int
PageDepot_GetCharSet(slim_byte *in_bytes, slim_int in_bytes_len, slim_int in_bom_type, slim_bool in_found_bom)
{
	slim_char charset_text[SLIM_CONFIG_CSS_MAX_CHARSET_LEN];
	slim_int i, char_bytes, bytes_len, charset;
	slim_char *bytes;
	slim_word ch;
	slim_bool found, ok;
	TCharSetInfo *charset_info;

	SLIM_ASSERT(in_bom_type >= 0 && in_bom_type < SLIM_CSS_CHARSET_BOMTYPES);
	char_bytes = PageDepot_CharBytes(in_bom_type);
	found = slim_false;
	bytes = in_bytes;
	bytes_len = in_bytes_len;

	for (i = 0; bytes_len >= char_bytes * 2; i++) {
		ok = PageDepot_GetCharByBOM(bytes, bytes_len, in_bom_type, &ch);
		if (!ok) {
			return SLIM_CHARSET_UNCERTAIN;
		}
		bytes += char_bytes;
		bytes_len -= char_bytes;
		if (ch & ~0xff || ch == 0xa || ch == 0xd) {		/* nonascii, newline, carriage return */
			return SLIM_CHARSET_UNCERTAIN;
		}
		if (ch == 0x22) {	/* " */
			ok = PageDepot_GetCharByBOM(bytes, bytes_len, in_bom_type, &ch);
			if (!ok) {
				return SLIM_CHARSET_UNCERTAIN;
			}
			bytes += char_bytes;
			bytes_len -= char_bytes;
			if (ch != 0x3b) {	/* ; */
				return SLIM_CHARSET_UNCERTAIN;
			}
			found = slim_true;
			break;
		}
		if (i < SLIM_CONFIG_CSS_MAX_CHARSET_LEN) {
			charset_text[i] = (slim_char)ch;
		}
	}
	if (!found) {
		return SLIM_CHARSET_UNCERTAIN;
	}
	if (i > SLIM_CONFIG_CSS_MAX_CHARSET_LEN) {
		return SLIM_CHARSET_UNKNOWN;
	}

	charset_info = CharSetInfo_Find(charset_text, i);
	if (charset_info != slim_nil) {
		charset = TCharSetInfo_InfoToID(charset_info);
	} else if (slim_ss_istreq_ss(charset_text, i, SLIM_T("UTF-16"), 6)) {
		if (in_found_bom) {
			charset = PageDepot_GetCharSetByBOM(in_bom_type, slim_true, slim_false);
		} else {
			charset = SLIM_CHARSET_UTF_16BE;
		}
#if 0 /* TODO: UTF-32 */
	} else if (slim_ss_istreq_ss(charset_text, i, SLIM_T("UTF-32"), 6) ||
			   slim_ss_istreq_ss(charset_text, i, SLIM_T("UTF-32BE"), 8) ||
			   slim_ss_istreq_ss(charset_text, i, SLIM_T("UTF-32LE"), 8)) {
		charset = SLIM_CHARSET_UNKNOWN;
#endif
	} else {
		charset = SLIM_CHARSET_UNKNOWN;
	}
	return charset;
}

static slim_int
PageDepot_CheckByteOrder(slim_byte *in_bytes, slim_int in_bytes_len)
{
	slim_int i;
	struct {
		slim_int type;
		slim_int len;
		slim_byte bytes[4];
	} table[] = {
		{ SLIM_CSS_CHARSET_BOMTYPE_32_BE, 4, { 0x00, 0x00, 0x00, 0x40 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_32_LE, 4, { 0x40, 0x00, 0x00, 0x00 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_32_2143, 4, { 0x00, 0x40, 0x00, 0x00 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_32_3412, 4, { 0x00, 0x00, 0x40, 0x00 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_16_BE, 2, { 0x00, 0x40 }},
		{ SLIM_CSS_CHARSET_BOMTYPE_16_LE, 2, { 0x40, 0x00 }}
	};

	SLIM_ASSERT (in_bytes != slim_nil);

	for (i = 0; i < SLIM_ARRAYSIZE(table); i++) {
		if (in_bytes_len < table[i].len) {
			continue;
		}
		if (!slim_memcmp(in_bytes, table[i].bytes, table[i].len)) {
			return table[i].type;
		}
	}
	return SLIM_CSS_CHARSET_BOMTYPE_NONE;
}

static TString
PageDepot_MakeConvertedString(TContent in_cont, slim_int in_charset, slim_int in_arc_charset)
{
	TString s = slim_nil;
	TStringFormatCookie format;
	slim_split_ss ss;
	slim_bool ok;
	slim_char *cs;

	s = String_NewSS(slim_nil, 0);
	if (s == slim_nil) {
		return slim_nil;
	}
	TString_ContinueFormat(s, &format, 0);
	cs = slim_vhandle_lock(TContent_Content(in_cont));
	SLIM_SPLIT_SS_SET(ss, cs, TContent_CurrentLength(in_cont));
	if (in_charset < 0) {
		ok = TString_FormatSS(s, &format, ss.s, ss.len);
	} else {
		ok = TString_FormatConvertedSS(s, &format, ss.s, ss.len, in_arc_charset, in_charset, slim_nil);
	}
	slim_vhandle_unlock(TContent_Content(in_cont));
	TString_EndFormat(s, &format);
	if (!ok) {
		TString_Delete(s);
		return slim_nil;
	}

	return s;
}

static slim_bool
PageDepot_BOMIsSupported(slim_int in_bom_type)
{
	switch (in_bom_type) {
	case SLIM_CSS_CHARSET_BOMTYPE_NONE:
	case SLIM_CSS_CHARSET_BOMTYPE_8:
	case SLIM_CSS_CHARSET_BOMTYPE_16_BE:
	case SLIM_CSS_CHARSET_BOMTYPE_16_LE:
		return slim_true;
	default:
		return slim_false;
	}
}

static slim_int
PageDepot_SpecifiedCharSet(TContent in_cont, slim_bool in_utf16, slim_bool in_utf32)
{
	slim_byte *bytes;
	slim_int bom_type, bytes_len, bom_len, charset_len, charset, bom_charset;
	slim_bool found_bom, found_atcharset;

	charset = SLIM_CHARSET_UNCERTAIN;
	bytes = slim_vhandle_lock(TContent_Content(in_cont));
	bytes_len = TContent_CurrentLength(in_cont);

	found_bom = PageDepot_FindBOM(bytes, bytes_len, &bom_type, &bom_len);
	if (in_utf16 || in_utf32) {
		if (found_bom) {
			charset = PageDepot_GetCharSetByBOM(bom_type, in_utf16, in_utf32);
		} else if (in_utf16) {
			charset = SLIM_CHARSET_UTF_16BE;
		} else {
			/* charset = SLIM_CHARSET_UTF_32BE */
			charset = SLIM_CHARSET_UNKNOWN;
		}
		goto exit;
	}
	if (found_bom) {
		bytes_len -= bom_len;
		bytes += bom_len;
	} else {
		bom_type = PageDepot_CheckByteOrder(bytes, bytes_len);
	}
	if (!PageDepot_BOMIsSupported(bom_type)) {
		charset = SLIM_CHARSET_UNKNOWN;
		goto exit;
	}

	found_atcharset = PageDepot_FindAtCharset(bytes, bytes_len, bom_type, &charset_len);
	bytes_len -= charset_len;
	bytes += charset_len;

	if (found_atcharset) {
		charset = PageDepot_GetCharSet(bytes, bytes_len, bom_type, found_bom);
		if (found_bom) {
			bom_charset = PageDepot_GetCharSetByBOM(bom_type, slim_false, slim_false);
			if (charset != bom_charset) {
				charset = SLIM_CHARSET_UNKNOWN;
			}
		}
	} else if (found_bom) {
		charset = PageDepot_GetCharSetByBOM(bom_type, slim_false, slim_false);
	}
exit:
	slim_vhandle_unlock(TContent_Content(in_cont));
	return charset;
}

static slim_int
PageDepot_GetHeaderCharSet(TContent in_cont, slim_bool *out_utf16, slim_bool *out_utf32)
{
	TString header;
	slim_char *s, *t;
	slim_split_ss ss[3];
	slim_int len, tlen, charset;
	TCharSetInfo *charset_info;

	SLIM_ASSERT(out_utf16 != slim_nil);
	SLIM_ASSERT(out_utf32 != slim_nil);

	charset = SLIM_CHARSET_UNCERTAIN;
	*out_utf16 = slim_false;
	*out_utf32 = slim_false;
	header = TContent_HTTPHeader(in_cont);
	if (header != slim_nil) {
		s = TString_Locate(header);
		len = slim_strlen(s);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		if (slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Type_)) {
			t = ss[1].s;
			tlen = ss[1].len;
			slim_ss_zapwhite(&t, &tlen);
			SLIM_SPLIT_SS_SET(ss[0], t, tlen);
			if (slim_splboth_char(ss, ';')) {
				while (slim_spltoken_delim(ss, SLIM_T(";"))) {
					if (slim_spltoken_delim(&ss[1], SLIM_T(" ="))) {
						if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("charset"))) {
							if (slim_spltoken_delim(&ss[1], SLIM_T(" ="))) {
								charset_info = CharSetInfo_Find(ss[2].s, ss[2].len);
								if (charset_info) {
									charset = charset_info->fBase.fID;
									break;
								} else if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("UTF-16"), 6)) {
									*out_utf16 = slim_true;
									break;
								} else if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("UTF-32"), 6) ||
										   slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("UTF-32BE"), 8) ||
										   slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("UTF-32LE"), 8)) {
									*out_utf32 = slim_true;
									charset = SLIM_CHARSET_UNKNOWN;
									break;
								} else {
									charset = SLIM_CHARSET_UNKNOWN;
								}
							}
						}
					}
				}
			}
		}
		TString_Unlocate(header);
	}

	return charset;
}

static slim_int
TPageDepot_DetermineCSSCharSet(TPageDepot *self, TContent in_cont, slim_int in_referrer_charset)
{
	slim_int charset;
	slim_bool utf16, utf32;

	charset = PageDepot_GetHeaderCharSet(in_cont, &utf16, &utf32);
	if (charset != SLIM_CHARSET_UNCERTAIN) {
		return charset;
	}
	charset = PageDepot_SpecifiedCharSet(in_cont, utf16, utf32);
	if (charset != SLIM_CHARSET_UNCERTAIN) {
		return charset;
	}
	charset = in_referrer_charset;
	if (charset != SLIM_CHARSET_UNCERTAIN) {
		return charset;
	}
	return SLIM_CHARSET_UTF_8;
}

static slim_int
TPageDepot_ParseIncludedCSS(TPageDepot *self, slim_pix in_page_style_pix, slim_int in_dir)
{
	TPageStyle *page_style;
	TPageInclusion *incl;
	TContent cont;
	TI18NConverter i18n_conv;
	TContentDeterminer determiner;
	TContentDeterminerClass *dtmnclass;
	TString str = slim_nil;
	slim_int err, chset, len, arc_charset;
	slim_char *ch;
	slim_split_ss ss;

	page_style = TPageDepot_LockItem(self, in_page_style_pix);

	incl = TPageDepot_LocateItem(self, page_style->fInclusionPix);
	cont = incl->fContent;
	SLIM_ASSERT(cont != slim_nil);
	TPageDepot_UnlocateItem(self, page_style->fInclusionPix);

	/* restrict parsing ohter than MIME type text/css for security about CSSXSS */
	if (TContent_ContentType(cont) != SLIM_MIME_TEXT_CSS) {
		page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
		err = SLIM_E_NOTFOUND;
	} else if (self->fClass->fFlag & SLIM_DEPOT_CSS_USE_DETERMINER) {
		/* avoid TContentDeterminer omit charset process in the case of unknown or not-text MIME type */
		/* Ugh!: It should be overrided at earlier time */
		TContent_SetRequestedMIMEType(cont, SLIM_MIME_TEXT_CSS);

		dtmnclass = TPageDepot_NetDoc(self)->fClass->fDeterminerClass;

		TI18NConverter_Initialize(dtmnclass->fI18NConverterClass, &i18n_conv);
		TContentDeterminer_Start(&determiner, dtmnclass, cont, slim_nil);
		TContentDeterminer_SkipMIMETypeProcess(&determiner);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_DETECTING, SLIM_INT_MAX);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_GUESSING, SLIM_INT_MAX);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS, SLIM_INT_MAX);
		str = TContent_TextContent(cont, &i18n_conv, &determiner, &len);
		TContentDeterminer_Tidy(&determiner);

		if (str != slim_nil) {
			ch = TString_Lock(str);
			chset = TI18NConverter_ConvertedCharSet(&i18n_conv);
			TPageDepot_RemoveBOM(ch, len, chset, &ss);
			err = TPageDepot_ParseCSSText(self, in_page_style_pix, ss.s, ss.len, chset, in_dir);
			TString_Unlock(str);
			TString_Delete(str);
		} else {
			page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
			err = SLIM_E_NOMEM;
		}
	} else {
		chset = TPageDepot_DetermineCSSCharSet(self, cont, page_style->fCharSet);
		SLIM_ASSERT(chset != SLIM_CHARSET_UNCERTAIN);
		if (chset == SLIM_CHARSET_UNKNOWN) {
			page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
			err = SLIM_E_NOTFOUND;
		} else {
			arc_charset = TBrowserPane_InternalCharSet(self->fPane);
			str = PageDepot_MakeConvertedString(cont, chset, arc_charset);
			if (str != slim_nil) {
				ch = TString_Lock(str);
				len = slim_strlen(ch);
				TPageDepot_RemoveBOM(ch, len, arc_charset, &ss);
				err = TPageDepot_ParseCSSText(self, in_page_style_pix, ss.s, ss.len, arc_charset, in_dir);
				TString_Unlock(str);
				TString_Delete(str);
			} else {
				page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
				err = SLIM_E_NOMEM;
			}
		}
	}
	TPageDepot_UnlockItem(self, in_page_style_pix);
	return err;
}

slim_int
TPageDepot_CheckIncludedStyleSheet(TPageDepot *self, TPageStyle *in_page_style)
{
	TPageInclusion *incl;
	slim_int err;

#ifndef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (!TPageStyle_IsSelected(in_page_style))
		return SLIM_E_NOTFOUND;
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	switch (in_page_style->fStyleState) {
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_PAGESTYLE_STATE_UNAPPLIED:
		err = SLIM_E_NOTFOUND;
		break;
	case SLIM_PAGESTYLE_STATE_WAIT_REQUEST:
		if (TPageStyle_Source(in_page_style) != SLIM_PAGESTYLE_SRC_EMBEDDED) {
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		SLIM_ASSERT(slim_false);
		in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_WAIT_IMPORT;
		/* fall through */
	case SLIM_PAGESTYLE_STATE_WAIT_IMPORT:
		if (TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED) {
			err = SLIM_E_NOTFOUND;
		} else {
			if (in_page_style->fInclusionPix == slim_pix_nil) {
				err = SLIM_E_NOTFOUND;
			} else {
				incl = TPageDepot_LocateItem(self, in_page_style->fInclusionPix);
				if (TPageInclusion_IsWaitForReply(incl)) {
					err = SLIM_E_WOULDBLOCK;
				} else if (incl->fContent == slim_nil) {
					err = SLIM_E_NOTFOUND;
				} else if (!TContent_CheckDone(incl->fContent)) {
					err = SLIM_E_WOULDBLOCK;
				} else if (TContent_Content(incl->fContent) == slim_nil) {
					err = SLIM_E_NOTFOUND;
				} else {
					err = SLIM_E_OK;
				}
				TPageDepot_UnlocateItem(self, in_page_style->fInclusionPix);
			}
			if (err == SLIM_E_NOTFOUND)
				in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
		}
		break;
	case SLIM_PAGESTYLE_STATE_WAIT_APPLY:
	case SLIM_PAGESTYLE_STATE_APPLIED:
		if (TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED
			|| in_page_style->fInclusionPix == slim_pix_nil) {
			err = SLIM_E_NOTFOUND;
		} else {
			err = SLIM_E_OK;
		}
	}
	return err;
}

static slim_int
TPageDepot_CheckPageStyleX(TPageDepot *self, TPageStyle *in_page_style)
{
	TPageInclusion *incl;
	slim_int err;

#ifndef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (!TPageStyle_IsSelected(in_page_style))
		return SLIM_E_OK;
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	switch (in_page_style->fStyleState) {
	case SLIM_PAGESTYLE_STATE_WAIT_IMPORT:
		if (TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED)
			return SLIM_E_WOULDBLOCK;
		if (in_page_style->fInclusionPix == slim_pix_nil)
			return SLIM_E_WOULDBLOCK;
		incl = TPageDepot_LocateItem(self, in_page_style->fInclusionPix);
		if (!TPageInclusion_IsWaitForReply(incl) &&
			incl->fContent != slim_nil &&
			!TContent_CheckDone(incl->fContent)) {
			err = SLIM_E_IOSLEEP;
		} else {
			err = SLIM_E_WOULDBLOCK;
		}
		TPageDepot_UnlocateItem(self, in_page_style->fInclusionPix);
		return err;
	case SLIM_PAGESTYLE_STATE_WAIT_REQUEST:
	case SLIM_PAGESTYLE_STATE_WAIT_APPLY:
		return SLIM_E_WOULDBLOCK;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_PAGESTYLE_STATE_UNAPPLIED:
	case SLIM_PAGESTYLE_STATE_APPLIED:
		return SLIM_E_OK;
	}
}

slim_int
TPageDepot_CheckPageStyle(TPageDepot *self, slim_pix in_page_style_pix)
{
	TPageStyle *page_style;
	slim_int err;

	if (self->fFlag & SLIM_DEPOT_INHIBIT_APPLYSTYLE)
		return SLIM_E_OK;
	if (in_page_style_pix == slim_pix_nil)
		return SLIM_E_OK;
	page_style = TPageDepot_LocateItem(self, in_page_style_pix);
	err = TPageDepot_CheckPageStyleX(self, page_style);
	TPageDepot_UnlocateItem(self, in_page_style_pix);
	return err;
}

slim_int
TPageDepot_CheckStyleSheets(TPageDepot *self, slim_bool in_exclude_inbody)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageStyle *page_style;
	slim_pix pix;
	slim_int dir, err;
	slim_bool no_wait = slim_true;

	if (self->fFlag & SLIM_DEPOT_INHIBIT_APPLYSTYLE)
		return SLIM_E_OK;
	tree = &self->fTree;
	TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
	for (;;) {
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
			break;
		if (dir == SLIM_DOWN)
			continue;
		page_style = TPageDepot_LocateItem(self, pix);
		if (in_exclude_inbody && TPageStyle_IsInBody(page_style)) {
			err = SLIM_E_OK;
		} else {
			err = TPageDepot_CheckPageStyleX(self, page_style);
		}
		TPageDepot_UnlocateItem(self, pix);
		if (err == SLIM_E_IOSLEEP)
			return SLIM_E_IOSLEEP;
		if (err == SLIM_E_WOULDBLOCK)
			no_wait = slim_false;
	}
	return (no_wait ? SLIM_E_OK : SLIM_E_WOULDBLOCK);
}

slim_bool
TPageDepot_CheckNextStateIsReady(TPageDepot *self, TPageStyle *in_page_style,
								 slim_int in_state)
{
#ifndef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (!TPageStyle_IsSelected(in_page_style))
		return slim_false;
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	if (in_page_style->fStyleState != in_state)
		return slim_false;
	if (in_state == SLIM_PAGESTYLE_STATE_WAIT_REQUEST &&
		TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED)
		return slim_false;

	return slim_true;
}

slim_int
TPageDepot_ReqIncludedStyleSheet(TPageDepot *self, TPageStyle *in_page_style)
{
	slim_int err;
	slim_pix incl_pix;

	if (!TPageDepot_CheckReqStyleSheet(self, in_page_style))
		return SLIM_E_NOTFOUND;

	err = TPageDepot_RequestExternalCSS(self, in_page_style->fURL, &incl_pix);
	if (err == SLIM_E_OK) {
		if (in_page_style->fInclusionPix != slim_pix_nil) {
			TPageDepot_StyleSheetsInclusionUnref(self, in_page_style->fInclusionPix);
		}
		in_page_style->fInclusionPix = incl_pix;
		TPageDepot_StyleSheetsInclusionRef(self, incl_pix);
		in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_WAIT_IMPORT;
	} else {
		if (in_page_style->fInclusionPix != slim_pix_nil) {
			TPageDepot_StyleSheetsInclusionUnref(self, in_page_style->fInclusionPix);
		}
		in_page_style->fInclusionPix = slim_pix_nil;
		in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
		if (err != SLIM_E_NOMEM)
			err = SLIM_E_NOTFOUND;
	}
	return err;
}

slim_int
TPageDepot_ImportStyleSheet(TPageDepot *self, TPageStyle *in_page_style, slim_pix in_page_style_pix)
{
	slim_int err;

#ifndef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (!TPageStyle_IsSelected(in_page_style))
		return SLIM_E_NOTFOUND;
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	switch (in_page_style->fStyleState) {
	case SLIM_PAGESTYLE_STATE_WAIT_REQUEST:
		return SLIM_E_WOULDBLOCK;
	case SLIM_PAGESTYLE_STATE_WAIT_IMPORT:
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
		if (!TPageStyle_IsSelected(in_page_style)) {
			in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
			return SLIM_E_OK;
		} else if (TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED) {
#else /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
		if (TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED) {
#endif /*CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
			err = TPageDepot_ParseEmbeddedCSS(self, in_page_style_pix, SLIM_DOWN);
		} else {
			err = TPageDepot_ParseIncludedCSS(self, in_page_style_pix, SLIM_DOWN);
		}
		return err;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_PAGESTYLE_STATE_UNAPPLIED:
	case SLIM_PAGESTYLE_STATE_WAIT_APPLY:
	case SLIM_PAGESTYLE_STATE_APPLIED:
		return SLIM_E_NOTFOUND;
	}
}

slim_int
TPageDepot_ApplyStyleSheet(TPageDepot *self, TPageStyle *in_page_style,
						   slim_pix in_page_style_pix)
{
#ifndef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
	if (!TPageStyle_IsSelected(in_page_style))
		return SLIM_E_NOTFOUND;
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
	switch (in_page_style->fStyleState) {
	case SLIM_PAGESTYLE_STATE_WAIT_REQUEST:
	case SLIM_PAGESTYLE_STATE_WAIT_IMPORT:
		return SLIM_E_WOULDBLOCK;
	case SLIM_PAGESTYLE_STATE_WAIT_APPLY:
		if (TPageStyle_HasMutated(in_page_style)) {
			/* postpone applying after restarting css parser */
			in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_APPLIED;
			return SLIM_E_NOTFOUND;
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
		} else if (!TPageStyle_IsSelected(in_page_style)) {
			in_page_style->fStyleState = SLIM_PAGESTYLE_STATE_UNAPPLIED;
			return SLIM_E_OK;
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
		} else if (TPageStyle_Source(in_page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED) {
			return TPageDepot_ParseEmbeddedCSS(self, in_page_style_pix, SLIM_UP);
		} else {
			return TPageDepot_ParseIncludedCSS(self, in_page_style_pix, SLIM_UP);
		}
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_PAGESTYLE_STATE_UNAPPLIED:
	case SLIM_PAGESTYLE_STATE_APPLIED:
		return SLIM_E_NOTFOUND;
	}
}

static slim_int
TPageDepot_ValidMediaTypes(TPageDepot *self, slim_pix in_page_style_pix, slim_int in_at_media_types)
{
	TPageStyle *page_style;
	slim_pix pix;
	slim_int media_types;

	media_types = in_at_media_types;
	pix = in_page_style_pix;
	while (pix) {
		page_style = TPageDepot_LocateItem(self, pix);
		if (page_style->fMediaTypes & SLIM_CSS_MT_ALL) {
			/* media_types = media_types; */
		} else if (media_types & SLIM_CSS_MT_ALL) {
			media_types = page_style->fMediaTypes;
		} else {
			media_types &= page_style->fMediaTypes;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_ParentItem(self, pix);
		if (pix == self->fPageStyleTree)
			break;
	}
	return media_types;
}

static void
TPageDepot_ComputeMediaTypes(TPageDepot *self, TPageStyle *in_page_style, slim_pix in_page_style_pix,
							 slim_int *inout_old_mt_info, slim_int *inout_new_mt_info)
{
	slim_int mt;

	TPageDepot_CheckIncludedStyleSheet(self, in_page_style);	/* correct inconsistent state */
	if (!TPageStyle_IsSelected(in_page_style))
		return;

	/* mediatype of this stylesheet */
	mt = TPageDepot_ValidMediaTypes(self, in_page_style_pix, SLIM_CSS_MT_ALL);
	/* mediatype of @media/@import rule */
	if (in_page_style->fStyleState == SLIM_PAGESTYLE_STATE_APPLIED)
		mt |= TPageDepot_ValidMediaTypes(self, in_page_style_pix, in_page_style->fAtMediaTypes);

	switch (TPageStyle_Source(in_page_style)) {
	case SLIM_PAGESTYLE_SRC_EMBEDDED:
		if (TBrowserPane_CSSDisables(self->fPane) & SLIM_DEPOT_DISABLE_CSS_STYLETAG)
			return;
		break;
	case SLIM_PAGESTYLE_SRC_LINKED:
		if (TBrowserPane_CSSDisables(self->fPane) & SLIM_DEPOT_DISABLE_CSS_LINK)
			return;
		break;
	case SLIM_PAGESTYLE_SRC_IMPORTED:
		if (TBrowserPane_CSSDisables(self->fPane) & SLIM_DEPOT_DISABLE_CSS_IMPORT)
			return;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	if (!TPageStyle_IsInBody(in_page_style)) {
		if (inout_new_mt_info)
			*inout_new_mt_info |= mt;
		if (inout_old_mt_info && TPageStyle_HasProcessed(in_page_style))
			*inout_old_mt_info |= mt;
	}
}

static slim_bool
TPageDepot_CheckPreferredMediaType(TPageDepot *self, slim_int *in_old_mt_info, slim_int *in_new_mt_info)
{
	TPageEditor *editor;
	slim_int old_mt, new_mt, diff, preferred_mt;

	/* Ugh!: If BODY is not checked/formatted yet, or FRAMESET, found preferred mediatype is ignored */
	if (self->fFlag & SLIM_DEPOT_ROOTELEM_LOOKEDUP)
		return slim_false;
	editor = TPageDepot_PageEditor(self);
	if (editor->fEditorFlag & SLIM_EDITOR_ROOTISPREPARED)
		return slim_false;

	old_mt = new_mt = SLIM_FLAG_NONE;
	if (in_old_mt_info)
		old_mt |= *in_old_mt_info;
	if (in_new_mt_info)
		new_mt |= *in_new_mt_info;
	diff = (new_mt & ~old_mt);

	preferred_mt = TBrowserPane_CSSPreferredMediaType(self->fPane);
	if (diff & preferred_mt) {
		self->fPane->fPanePref.fMediaTypes = preferred_mt;
		self->fPane->fPanePref.fMediaGroups = CSSParser_MediaGroups(&self->fClass->fCSSParserClass, preferred_mt);
		(*self->fPane->fClass->fSetPreferredMediaTypePagePrefProc)(self->fPane);
		TPageDepot_ResetStyleSheets(self);
		return slim_true;
	}
	return slim_false;
}

slim_int
TPageDepot_CheckAndProcessStyleSheets(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageStyle *page_style;
	slim_pix pix;
	slim_int old_mt, new_mt;
	slim_int tick, dir, err;
	slim_bool timeout, applicable, need_import, need_req, need_apply;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
#endif

	err = SLIM_E_OK;
	*out_applied = slim_false;
	tree = &self->fTree;
	timeout = slim_false;

	tick = slimGetTickCount();

compute_current:
	/* compute current mediatypes info */
	old_mt = new_mt = SLIM_FLAG_NONE;
	need_import = need_req = need_apply = slim_false;
	TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
	for (;;) {
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
			break;
		if (dir == SLIM_UP)
			continue;
		page_style = TPageDepot_LocateItem(self, pix);
		TPageDepot_ComputeMediaTypes(self, page_style, pix, &old_mt, &new_mt);
		need_import = need_import || TPageDepot_CheckImportStyleSheet(self, page_style);
		need_req = need_req || TPageDepot_CheckReqStyleSheet(self, page_style);
		need_apply = need_apply || TPageDepot_CheckApplyStyleSheet(self, page_style);
		page_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_PROCESSED;
		TPageDepot_UnlocateItem(self, pix);
	}
	if (TPageDepot_CheckPreferredMediaType(self, &old_mt, &new_mt))
		return SLIM_E_WOULDBLOCK;
	if (!need_import && !need_req && !need_apply)
		return SLIM_E_OK;

	/* import */
	if (need_import) {
		old_mt = new_mt;
		need_req = need_apply = slim_false;
		TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
		for (;;) {
			TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
			if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
				break;
			page_style = TPageDepot_LockItem(self, pix);
			if (dir == SLIM_DOWN) {
				if (TPageDepot_CheckReqStyleSheet(self, page_style)) {
					need_req = slim_true;
					err = SLIM_E_WOULDBLOCK;
				} else {
					err = TPageDepot_CheckIncludedStyleSheet(self, page_style);
					if (err != SLIM_E_WOULDBLOCK)
						err = TPageDepot_ImportStyleSheet(self, page_style, pix);
				}
				TPageDepot_ComputeMediaTypes(self, page_style, pix, &old_mt, &new_mt);
				page_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_PROCESSED;
			} else {
				need_apply = need_apply || TPageDepot_CheckApplyStyleSheet(self, page_style);
				err = SLIM_E_NOTFOUND;
			}
			TPageDepot_UnlockItem(self, pix);
			if (err == SLIM_E_OK) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
				if (in_max_stay_time == 0) {
					timeout = slim_true;
					break;
				} else if (in_max_stay_time > 0) {
					if ((loop & SLIM_TICKYIELD_MASK) == 0 &&
						in_max_stay_time <= slimGetTickCount() - tick) {
						timeout = slim_true;
						break;
					}
					loop++;
				}
#else
				if (in_max_stay_time >= 0 && in_max_stay_time <= slimGetTickCount() - tick) {
					timeout = slim_true;
					break;
				}
#endif
			} else if (err != SLIM_E_NOTFOUND && err != SLIM_E_WOULDBLOCK) {
				return err;
			}
		}
		if (TPageDepot_CheckPreferredMediaType(self, &old_mt, &new_mt))
			return SLIM_E_WOULDBLOCK;
		if (timeout)
			return SLIM_E_WOULDBLOCK;
	}

	/* request */
	if (need_req) {
		need_import = need_apply = slim_false;
		TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
		for (;;) {
			TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
			if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
				break;
			page_style = TPageDepot_LockItem(self, pix);
			if (dir == SLIM_DOWN) {
				if (TPageDepot_CheckReqStyleSheet(self, page_style)) {
					err = TPageDepot_ReqIncludedStyleSheet(self, page_style);
					if (TPageDepot_CheckIncludedStyleSheet(self, page_style) == SLIM_E_OK) {
						SLIM_ASSERT(page_style->fStyleState == SLIM_PAGESTYLE_STATE_WAIT_IMPORT);
						need_import = slim_true;
					}
				}
			} else {
				need_apply = need_apply || TPageDepot_CheckApplyStyleSheet(self, page_style);
				err = SLIM_E_NOTFOUND;
			}
			TPageDepot_UnlockItem(self, pix);
			switch (err) {
			case SLIM_E_OK:
			case SLIM_E_NOTFOUND:
			case SLIM_E_WOULDBLOCK:
				break;
			default:
				return err;
			}
		}
		if (need_import)
			goto compute_current;
	}

	/* apply */
	applicable = slim_true;
	if (need_apply) {
		old_mt = new_mt;
		TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
		for (;;) {
			TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
			if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
				break;
			page_style = TPageDepot_LockItem(self, pix);
			if (dir == SLIM_DOWN) {
				err = TPageDepot_CheckIncludedStyleSheet(self, page_style);
				if (err != SLIM_E_WOULDBLOCK)
					err = SLIM_E_NOTFOUND;
			} else if (applicable) {
				err = TPageDepot_ApplyStyleSheet(self, page_style, pix);
				if (err == SLIM_E_OK) {
					*out_applied = slim_true;
					TPageDepot_ComputeMediaTypes(self, page_style, pix, slim_nil, &new_mt);
					page_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_PROCESSED;
				}
			} else {
				err = SLIM_E_WOULDBLOCK;
			}
			TPageDepot_UnlockItem(self, pix);
			if (err == SLIM_E_OK) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
				if (in_max_stay_time == 0) {
					timeout = slim_true;
					break;
				} else if (in_max_stay_time > 0) {
					if ((loop & SLIM_TICKYIELD_MASK) == 0 &&
						in_max_stay_time <= slimGetTickCount() - tick) {
						timeout = slim_true;
						break;
					}
					loop++;
				}
#else
				if (in_max_stay_time >= 0 && in_max_stay_time <= slimGetTickCount() - tick) {
					timeout = slim_true;
					break;
				}
#endif
			} else if (err == SLIM_E_WOULDBLOCK) {
				applicable = slim_false;
			} else if (err != SLIM_E_NOTFOUND) {
				return err;
			}
		}

		if (TPageDepot_CheckPreferredMediaType(self, &old_mt, &new_mt))
			return SLIM_E_WOULDBLOCK;
		if (timeout)
			return SLIM_E_WOULDBLOCK;
	}
	return (applicable ? SLIM_E_OK : SLIM_E_WOULDBLOCK);
}

slim_int
TPageDepot_ProcessStyleSheetsX(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TPageStyle *page_style;
	slim_pix pix;
	slim_int tick, dir, err;
	slim_bool applicable, need_apply;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop;
#endif

	tree = &self->fTree;
	err = SLIM_E_OK;
	*out_applied = slim_false;
	need_apply = slim_false;

	tick = slimGetTickCount();

	/* request and import */
	applicable = slim_true;
	TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	loop = 0;
#endif
	for (;;) {
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
			break;
		if (dir == SLIM_DOWN) {
			page_style = TPageDepot_LockItem(self, pix);
			page_style->fStyleFlag |= SLIM_PAGESTYLE_FLAG_PROCESSED;
			err = TPageDepot_ReqIncludedStyleSheet(self, page_style);
			if (err != SLIM_E_NOMEM) {
				err = TPageDepot_CheckIncludedStyleSheet(self, page_style);
				if (err == SLIM_E_WOULDBLOCK) {
					applicable = slim_false;
				} else {
					err = TPageDepot_ImportStyleSheet(self, page_style, pix);
				}
			}
			TPageDepot_UnlockItem(self, pix);
		} else {
			err = SLIM_E_NOTFOUND;
			page_style = TPageDepot_LocateItem(self, pix);
			if (applicable && TPageDepot_CheckApplyStyleSheet(self, page_style))
				need_apply = slim_true;
			TPageDepot_UnlocateItem(self, pix);
		}
		switch (err) {
		case SLIM_E_OK:
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
			if (in_max_stay_time == 0) {
				return SLIM_E_WOULDBLOCK;
			} else if (in_max_stay_time > 0) {
				if ((loop & SLIM_TICKYIELD_MASK) == 0 &&
					in_max_stay_time <= slimGetTickCount() - tick)
					return SLIM_E_WOULDBLOCK;
				loop++;
			}
#else
			if (in_max_stay_time >= 0 && in_max_stay_time <= slimGetTickCount() - tick)
				return SLIM_E_WOULDBLOCK;
#endif
			break;
		case SLIM_E_NOTFOUND:
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			return err;
		}
	}

	/* apply */
	if (need_apply) {
		applicable = slim_true;
		TDepotTreeTraverse_Initialize(&trav, self->fPageStyleTree, SLIM_DOWN);
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip root */
		for (;;) {
			TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
			if (TDepotTreeTraverse_Visited(&trav, self->fPageStyleTree, SLIM_UP))
				break;
			if (dir == SLIM_DOWN) {
				page_style = TPageDepot_LocateItem(self, pix);
				err = TPageDepot_CheckIncludedStyleSheet(self, page_style);
				if (err != SLIM_E_WOULDBLOCK)
					err = SLIM_E_NOTFOUND;
				TPageDepot_UnlocateItem(self, pix);
			} else if (applicable) {
				page_style = TPageDepot_LockItem(self, pix);
				err = TPageDepot_ApplyStyleSheet(self, page_style, pix);
				TPageDepot_UnlockItem(self, pix);
			} else {
				err = SLIM_E_WOULDBLOCK;
			}
			switch (err) {
			case SLIM_E_OK:
				*out_applied = slim_true;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
				if (in_max_stay_time == 0) {
					return SLIM_E_WOULDBLOCK;
				} else if (in_max_stay_time > 0) {
					if ((loop & SLIM_TICKYIELD_MASK) == 0 &&
						in_max_stay_time <= slimGetTickCount() - tick)
						return SLIM_E_WOULDBLOCK;
					loop++;
				}
#else
				if (in_max_stay_time >= 0 && in_max_stay_time <= slimGetTickCount() - tick)
					return SLIM_E_WOULDBLOCK;
#endif
				break;
			case SLIM_E_NOTFOUND:
				break;
			case SLIM_E_WOULDBLOCK:
				applicable = slim_false;
				break;
			default:
				return err;
			}
		}
	}
	return (applicable ? SLIM_E_OK : SLIM_E_WOULDBLOCK);
}

slim_int
TPageDepot_ProcessStyleSheets(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied)
{
	slim_int preferred_mt;

	preferred_mt = TBrowserPane_CSSPreferredMediaType(self->fPane);
	if (preferred_mt != SLIM_FLAG_NONE && preferred_mt != TBrowserPane_CSSMediaTypes(self->fPane)) {
		return TPageDepot_CheckAndProcessStyleSheets(self, in_max_stay_time, out_applied);
	} else {
		return TPageDepot_ProcessStyleSheetsX(self, in_max_stay_time, out_applied);
	}
}

slim_int
TPageDepot_StyleSheetsProgress(TPageDepot *self)
{
	TPageEditor *editor;
	slim_int max_stay_time, err;
	slim_bool applied;

	if (self->fFlag & SLIM_DEPOT_INHIBIT_APPLYSTYLE)
		return SLIM_POLL_DONE;

	max_stay_time = TPageDepot_BrowserPref(self)->fContentParserMaxStayTime;	/* Ugh!: */
	SLIM_LOG_FUNCENTER(TPageEditorClass, ProcessStyleSheetsProc, self, ("max_stay=%d", max_stay_time));
	err = (*self->fClass->fProcessStyleSheetsProc)(self, max_stay_time, &applied);
	SLIM_LOG_FUNCEXIT(("ret=%d applied=%d", err, applied));
	if (err == SLIM_E_NOMEM)
		return SLIM_POLL_ERROR;

	if (applied && !(self->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE)) {
		editor = TPageDepot_PageEditor(self);
		/* if BODY is not checked/formatted yet, or FRAMESET, style recomputation is unnecessary */
		if ((self->fFlag & SLIM_DEPOT_ROOTELEM_LOOKEDUP) || 
			(editor->fEditorFlag & SLIM_EDITOR_ROOTISPREPARED)) {
			self->fDepotFlag2 |= SLIM_DEPOT_FLAG2_STYLETREE_APPENDED;
		}
	}
	if (err != SLIM_E_OK)
		return SLIM_POLL_CONTINUE;
	return SLIM_POLL_DONE;
}

#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_int
TPageDepot_ResetStyleSheetsX(TPageDepot *self, slim_bool in_keep_selected)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	slim_pix top_pix, pix;
	slim_int dir, max_stay_time;
	slim_bool applied;

	self->fInlineStyleCachingSerialNo = 0;
	self->fInlineStyleCachingOutlinePix = slim_pix_nil;
	TCSSStyleCascadeResolver_Finalize(&self->fInlineStyleResolver);

	/* any CSS lookup result pix must not be referred */
	if (!TCSSParser_Restart(&self->fCSSParser))
		return SLIM_E_NOMEM;

	TCSSStyleCascadeResolver_Initialize(&self->fInlineStyleResolver, &self->fCSSParser.fDict, slim_true);

	self->fDepotFlag2 &= ~(SLIM_DEPOT_FLAG2_STYLETREE_APPENDED|SLIM_DEPOT_FLAG2_STYLETREE_MUTATED);
	self->fFlag &= ~SLIM_DEPOT_INHIBIT_APPLYSTYLE;
	tree = &self->fTree;
	top_pix = TPageDepot_FirstChild(self, self->fPageStyleTree);
	while (top_pix != slim_pix_nil) {
		TPageDepot_InitPageStyle(self, top_pix, slim_true, in_keep_selected);
		TDepotTreeTraverse_Initialize(&trav, top_pix, SLIM_DOWN);
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip top pix */
		for (;;) {
			TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
			if (TDepotTreeTraverse_Visited(&trav, top_pix, SLIM_UP))
				break;
			if (dir == SLIM_DOWN)
				TPageDepot_InitPageStyle(self, pix, slim_false, in_keep_selected);
		}
		top_pix = TPageDepot_NextItem(self, top_pix);
	}
	max_stay_time = TPageDepot_BrowserPref(self)->fContentParserMaxStayTime;	/* Ugh!: */
	return (*self->fClass->fProcessStyleSheetsProc)(self, max_stay_time, &applied);
}
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
slim_int
TPageDepot_ResetStyleSheets(TPageDepot *self)
{
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	slim_pix top_pix, pix;
	slim_int dir, max_stay_time;
	slim_bool applied;

	self->fInlineStyleCachingSerialNo = 0;
	self->fInlineStyleCachingOutlinePix = slim_pix_nil;
	TCSSStyleCascadeResolver_Finalize(&self->fInlineStyleResolver);

	/* any CSS lookup result pix must not be referred */
	if (!TCSSParser_Restart(&self->fCSSParser))
		return SLIM_E_NOMEM;

	TCSSStyleCascadeResolver_Initialize(&self->fInlineStyleResolver, &self->fCSSParser.fDict, slim_true);

	self->fDepotFlag2 &= ~(SLIM_DEPOT_FLAG2_STYLETREE_APPENDED|SLIM_DEPOT_FLAG2_STYLETREE_MUTATED);
	self->fFlag &= ~SLIM_DEPOT_INHIBIT_APPLYSTYLE;
	tree = &self->fTree;
	top_pix = TPageDepot_FirstChild(self, self->fPageStyleTree);
	while (top_pix != slim_pix_nil) {
		TPageDepot_InitPageStyle(self, top_pix, slim_true);
		TDepotTreeTraverse_Initialize(&trav, top_pix, SLIM_DOWN);
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);	/* skip top pix */
		for (;;) {
			TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
			if (TDepotTreeTraverse_Visited(&trav, top_pix, SLIM_UP))
				break;
			if (dir == SLIM_DOWN)
				TPageDepot_InitPageStyle(self, pix, slim_false);
		}
		top_pix = TPageDepot_NextItem(self, top_pix);
	}
	max_stay_time = TPageDepot_BrowserPref(self)->fContentParserMaxStayTime;	/* Ugh!: */
	return (*self->fClass->fProcessStyleSheetsProc)(self, max_stay_time, &applied);
}
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

void
TPageDepot_UnscheduleTimer(TPageDepot *self, slim_pix in_pix)
{
	TPageTimer_Object *timer;
	if (!in_pix)
		return;

	timer = TPageDepot_LocateItem(self, in_pix);
	timer->fTimerFlag &= ~SLIM_PAGETIMER_FLAG_SCHEDULED;
	TPageDepot_UnlocateItem(self, in_pix);

	TPageDepot_UnchainItem(self, in_pix);
	TPageDepot_ChainChildLast(self, self->fPageTimerList, in_pix);	
}

slim_int
TPageDepot_ScheduleTimer(TPageDepot *self, slim_pix in_timer_pix, slim_int in_timeout)
{
	TPageTimer *timer, *t;
	slim_pix pix;
	slim_bool br;
	slim_int expire;

	TPageDepot_UnchainItem(self, in_timer_pix);
	timer = TPageDepot_LocateItem(self, in_timer_pix);
	timer->uObject.fTimerFlag |= SLIM_PAGETIMER_FLAG_SCHEDULED;
	if ((timer->uObject.fTimerFlag & SLIM_PAGETIMER_FLAG_PERIODIC) && in_timeout < 0){
		expire = slimGetTickCount() + timer->uPeriodic.fPeriod;
	}else{
		SLIM_ASSERT(in_timeout >= 0);
		expire = slimGetTickCount() + in_timeout;
	}
	timer->uObject.fExpire = expire;
	pix = TPageDepot_LastChild(self, self->fPageTimerList);
	br = slim_false;
	while (pix){
		t = TPageDepot_LocateItem(self, pix);
		if ((t->uObject.fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED)
				&& t->uObject.fExpire - timer->uObject.fExpire <= 0){
			br = slim_true;
		}
		TPageDepot_UnlocateItem(self, pix);
		if (br)
			break;
		pix = TPageDepot_PrevItem(self, pix);
	}
	TPageDepot_UnlocateItem(self, in_timer_pix);
	TPageDepot_ChainChildAfter(self, self->fPageTimerList, pix, in_timer_pix);
	return expire;
}

slim_bool
TPageDepot_IsTimerScheduled(TPageDepot *self, slim_pix in_timer_pix)
{
	TPageTimer_Object *timer;
	slim_bool b;

	SLIM_ASSERT(in_timer_pix);

	timer = TPageDepot_LocateItem(self, in_timer_pix);
	b = timer->fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED;
	TPageDepot_UnlocateItem(self, in_timer_pix);
	return b;
}

static void
TPageDepot_HandleTimer_Blink(TPageDepot *self, slim_pix in_timer_pix, TPageTimer_Blink *in_timer)
{
	slim_pix pix;
	TPageBlinker *blinker;
	TRect r, view_r;
	slim_int current_time, limit_time;
	TPageEditor *editor;
	slim_bool viewable, schedule;

	editor = TPageDepot_PageEditor(self);
	if (!TBrowserPane_EnableBlink(self->fPane)
		|| (TPageDepot_WindowFlag(self) & SLIM_BRWIN_FLAG_BATCHMODE))
		return;

	limit_time = TPageDepot_BrowserPref(self)->fBlinkLimitTime;
	current_time = slimGetTickCount();

	if (self->fFlag & SLIM_DEPOT_BLINKOFF) {
		self->fFlag &= ~SLIM_DEPOT_BLINKOFF;
	} else {
		if (self->fFlag & SLIM_DEPOT_SUSPEND_BLINK) {
			return;
		}
		self->fFlag |= SLIM_DEPOT_BLINKOFF;
	}

	viewable = TBrowserPane_WindowViewRect(self->fPane, &view_r);

	schedule = slim_false;
	pix = TPageDepot_FirstChild(self, self->fPageBlinkerList);
	while (pix != slim_pix_nil) {
		blinker = TPageDepot_LockItem(self, pix);
		if (!(blinker->fBlinkerFlag & SLIM_PAGEBLINKER_FLAG_INVAL)) {
			if (limit_time != -1 && !(blinker->fBlinkerFlag & SLIM_PAGEBLINKER_FLAG_STOP)
				&& (self->fFlag & SLIM_DEPOT_BLINKOFF) && current_time - blinker->fStopTime > 0) {
				blinker->fBlinkerFlag |= SLIM_PAGEBLINKER_FLAG_STOP;
				TPageEditor_ChangeBlinkStyle(editor, blinker->fEditorElement, SLIM_STYLE_TEXTDECOR_BLINKSTOP);
			}
			if (!(blinker->fBlinkerFlag & SLIM_PAGEBLINKER_FLAG_STOP)) {
				if (viewable) {
					r = blinker->fBoundRect;
					TRect_Offset(&r, -self->fPane->fPageLayout.fDisplayLeft, -self->fPane->fPageLayout.fDisplayTop);
					if (TRect_IntersectRect(&view_r, &r, slim_nil)) {
						schedule = slim_true;
						TBrowserPane_AWSInvalRect(self->fPane, &r);
					}
				}
			}
		}
		TPageDepot_UnlockItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	if (schedule) {
		TBrowserPane_AWSUpdatePane(self->fPane);
	}

	if (self->fFlag & SLIM_DEPOT_BLINKOFF) {
		TPageDepot_ScheduleTimer(self, in_timer_pix, TPageDepot_BrowserPref(self)->fBlinkOffPeriod);
	} else if (schedule) {
		TPageDepot_ScheduleTimer(self, in_timer_pix, TPageDepot_BrowserPref(self)->fBlinkOnPeriod);
	}
}

static void
TPageDepot_HandleTimer_Marquee(TPageDepot *self, slim_pix in_timer_pix, TPageTimer_Marquee *in_timer)
{
	slim_pix cell_pix, marquee_pix, block_pix, floatbase_pix;
	TEditorItem_Block *block, *cell;
	TEditorItem_Marquee *marquee;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TEditorStyle_InlineEx *inline_style_ex;
	TPageEditor *editor;
	TRect r, r2, view_r, clip_r, clip_r2, area_r;
	TPageEditorFocusOutlineInfo info;
	slim_bool visible, clipped, update, next_iterate, finish, schedule = slim_true;
	slim_int dx, dy, off_x, off_y, bind_type, fo_width, font_h;

	if((self->fFlag & SLIM_DEPOT_SUSPEND_MARQUEE) ||
	   in_timer->fCurrentLoop == 0){
		return;
	}
	editor = TPageDepot_PageEditor(self);

	bind_type = TPageEditor_ElementBindType(editor, in_timer->fEditorElement);
	switch (bind_type) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
		break;
	default:
		return;
	}
	cell_pix = TPageEditor_ElementBoxPix(editor, in_timer->fEditorElement);
	floatbase_pix = TPageEditor_ParentItem(editor, cell_pix);
	marquee_pix = TPageEditor_ParentItem(editor, floatbase_pix);
	block_pix = TPageEditor_ParentItem(editor, marquee_pix);
	marquee = TPageEditor_LockItem(editor, marquee_pix);
	block = TPageEditor_LockItem(editor, block_pix);

	disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, block_pix);
	visible = (disp_style_ex->fVisibility == SLIM_STYLE_ENUM_VISIBLE);
	TPageEditor_UnlocateBlockDisplayStyleEx(editor, block_pix);

	if (!TBrowserPane_EnableMarquee(self->fPane)
		|| (TPageDepot_WindowFlag(self) & SLIM_BRWIN_FLAG_BATCHMODE)) {
		schedule = slim_false;
		switch(in_timer->fCurrentDirection) {
		case SLIM_STYLE_ENUM_DOWN:
		case SLIM_STYLE_ENUM_UP:
			in_timer->fY = in_timer->fMax;
			break;
		case SLIM_STYLE_ENUM_LTR:
		case SLIM_STYLE_ENUM_RTL:
		default:
			in_timer->fX = in_timer->fMax;
			break;
		}
		goto marquee_end;
	}

	if (!visible && (self->fClass->fFlag & SLIM_DEPOT_RESET_HIDDEN_MARQUEE)) {
		schedule = slim_false;
		goto marquee_end;
	}

	next_iterate = slim_false;
	finish = slim_false;
	/* to display the content completely, marquee->fScrollAmount should be taken into account */
	switch(in_timer->fCurrentDirection) {
	case SLIM_STYLE_ENUM_UP:
		if (in_timer->fY >= in_timer->fMax)
			next_iterate = slim_true;
		in_timer->fY += marquee->fScrollAmount;
		if (in_timer->fY > in_timer->fMax)
			in_timer->fY = in_timer->fMax;
		break;
	case SLIM_STYLE_ENUM_DOWN:
		if (in_timer->fY <= in_timer->fMin)
			next_iterate = slim_true;
		in_timer->fY -= marquee->fScrollAmount;
		if (in_timer->fY < in_timer->fMin)
			in_timer->fY = in_timer->fMin;
		break;
	case SLIM_STYLE_ENUM_RTL:
		if (in_timer->fX >= in_timer->fMax)
			next_iterate = slim_true;
		in_timer->fX += marquee->fScrollAmount;
		if (in_timer->fX > in_timer->fMax)
			in_timer->fX = in_timer->fMax;
		break;
	case SLIM_STYLE_ENUM_LTR:
	default:
		if (in_timer->fX <= in_timer->fMin)
			next_iterate = slim_true;
		in_timer->fX -= marquee->fScrollAmount;
		if (in_timer->fX < in_timer->fMin)
			in_timer->fX = in_timer->fMin;
		break;
	}
	if (next_iterate) {
		if (in_timer->fCurrentLoop > 0) {
			in_timer->fCurrentLoop--;
			if (in_timer->fCurrentLoop == 0)
				finish = slim_true;
		}
		if (finish) {
			if ((self->fClass->fFlag & SLIM_DEPOT_MARQUEE_WCSS_MODE) &&
				(marquee->fScrollFlag & SLIM_EDITOR_SCROLL_WCSS_MARQUEE)) {
				in_timer->fX = 0;
				in_timer->fY = 0;
			} else {
				switch(in_timer->fCurrentDirection) {
				case SLIM_STYLE_ENUM_UP:
					in_timer->fY = in_timer->fMax;
					break;
				case SLIM_STYLE_ENUM_DOWN:
					in_timer->fY = in_timer->fMin;
					break;
				case SLIM_STYLE_ENUM_RTL:
					in_timer->fX = in_timer->fMax;
					break;
				case SLIM_STYLE_ENUM_LTR:
					in_timer->fX = in_timer->fMin;
					break;
				}
			}
		} else {
			if (marquee->fBehavior == SLIM_STYLE_ENUM_ALTERNATE) {
				if (in_timer->fCurrentDirection == SLIM_STYLE_ENUM_LTR)
					in_timer->fCurrentDirection = SLIM_STYLE_ENUM_RTL;
				else if (in_timer->fCurrentDirection == SLIM_STYLE_ENUM_RTL)
					in_timer->fCurrentDirection = SLIM_STYLE_ENUM_LTR;
				else if (in_timer->fCurrentDirection == SLIM_STYLE_ENUM_DOWN)
					in_timer->fCurrentDirection = SLIM_STYLE_ENUM_UP;
				else if (in_timer->fCurrentDirection == SLIM_STYLE_ENUM_UP)
					in_timer->fCurrentDirection = SLIM_STYLE_ENUM_DOWN;
			}
			switch(in_timer->fCurrentDirection) {
			case SLIM_STYLE_ENUM_UP:
				in_timer->fY = in_timer->fMin;
				break;
			case SLIM_STYLE_ENUM_DOWN:
				in_timer->fY = in_timer->fMax;
				break;
			case SLIM_STYLE_ENUM_RTL:
				in_timer->fX = in_timer->fMin;
				break;
			case SLIM_STYLE_ENUM_LTR:
				in_timer->fX = in_timer->fMax;
				break;
			}
		}
	}

marquee_end:
	dx = in_timer->fX - marquee->fScrollRect.fX;
	dy = in_timer->fY - marquee->fScrollRect.fY;

	TPageDepot_MoveToMarquee(self, marquee->fPageMarquee, in_timer->fX, in_timer->fY);

	TRect_SetXYWH(&r,
		marquee->fClientRect.fX - marquee->fScrollRect.fX - marquee->fUnderhangWidth,
		marquee->fClientRect.fY - marquee->fScrollRect.fY - marquee->fUnderhangHeight,
		marquee->fScrollRect.fWidth + marquee->fUnderhangWidth,
		marquee->fScrollRect.fHeight + marquee->fUnderhangHeight);
	TRect_SetRect(&r2, &r);
	TRect_Offset(&r, dx, dy);
	TRect_UnionRect(&r, &r2, &r);

	clipped = TPageEditor_TransCoordToView(editor, block_pix, &off_x, &off_y, &clip_r2);
	TRect_SetRect(&clip_r, &marquee->fClientRect);
	TRect_Offset(&clip_r, off_x, off_y);
	if (clipped) {
		TRect_IntersectRect(&clip_r, &clip_r2, &clip_r);
	}
	if (!TRect_IsEmpty(&clip_r)) {
		TRect_Offset(&r, off_x, off_y);

		/* Ugh!: temporal fix for italic font */
		cell = TPageEditor_LocateItem(editor, cell_pix);
		inline_style_ex = TPageEditor_LocateInlineStyleEx(editor, cell->fAnonInline);
		font_h = inline_style_ex->fAscent + inline_style_ex->fDescent;
		TPageEditor_UnlocateInlineStyleEx(editor, cell->fAnonInline);
		TPageEditor_UnlocateItem(editor, cell_pix);

		TPageEditor_PrepareFocusOutlineInfo(editor, slim_pix_nil, slim_false, &info);

		if (info.fFocusOutlineElementPix != slim_pix_nil
			&& TPageEditor_IsAncestorOf(editor, in_timer->fEditorElement, info.fFocusOutlineElementPix)) {
			fo_width = info.fFocusOutlineWidth;
			if (info.fFocusTargetIsAreaInstance) {
				TRect_Inset(&r, -font_h, 0);
				if (TPageDepot_FocusTargetPixOutlineRect(self, info.fFocusOutlineTargetPix, &area_r)) {
					TRect_Offset(&area_r, -editor->fPageLayout->fDisplayLeft,
						-editor->fPageLayout->fDisplayTop);
					TRect_Inset(&area_r, -fo_width, -fo_width);
					TRect_UnionRect(&r, &area_r, &r);
					TRect_Offset(&area_r, dx, dy);
					TRect_UnionRect(&r, &area_r, &r);
				}
			} else {
				TRect_Inset(&r, -SLIM_MAX(fo_width, font_h), -fo_width);
			}
		} else {
			fo_width = 0;
			TRect_Inset(&r, -font_h, 0);
		}
		if (fo_width > 0) {
			update = TRect_IntersectRect(&r, &clip_r, &r2);
			if (update) {
				TRect_Inset(&clip_r, -fo_width * 2, -fo_width * 2);
				TRect_IntersectRect(&r, &clip_r, &r);
			}
		} else {
			update = TRect_IntersectRect(&r, &clip_r, &r);
		}
		if (update) {
			TBrowserPane_AWSInvalRect(self->fPane, &r);
			TBrowserPane_AWSUpdatePane(self->fPane);
		}
	}

	if (schedule && in_timer->fCurrentLoop != 0) {
		if (TPageDepot_BrowserPref(self)->fWaitStartMarquee) {
			if (TBrowserPane_WindowViewRect(self->fPane, &view_r)) {
				TRect_SetXYWH(&r, 0, 0, block->fRect.fWidth, block->fRect.fHeight);
				TPageEditor_TransCoordToDoc(editor, block_pix, &r.fX, &r.fY);
				TRect_Offset(&r, -self->fPane->fPageLayout.fDisplayLeft, -self->fPane->fPageLayout.fDisplayTop);
				if (!TRect_IntersectRect(&view_r, &r, &r2)) {
					/* suspend marquees which are outside of content rect */
					schedule = slim_false;
				}
			} else
				schedule = slim_false;
		}
		if (schedule) {
			TPageDepot_ScheduleTimer(self, in_timer_pix, marquee->fScrollDelay);
		}
	}

	TPageEditor_UnlockItem(editor, block_pix);
	TPageEditor_UnlockItem(editor, marquee_pix);
}

static slim_int
TPageDepot_HandleTimer(TPageDepot *self, slim_pix in_timer_pix, TPageTimer *in_timer)
{
	slim_int sleep;
	sleep = SLIM_INT_MAX;

	switch (in_timer->uObject.fTimerType){
	case SLIM_PAGETIMER_TYPE_BLINK:
		TPageDepot_HandleTimer_Blink(self, in_timer_pix, &in_timer->uBlink);
		break;
#ifdef SLIM_CONFIG_USE_WML
	case SLIM_PAGETIMER_TYPE_WMLTIMER:
		if(TWMLTimer_Expire((TWMLTimer *)in_timer))
			sleep = 0;
		break;
#endif /* SLIM_CONFIG_USE_WML */
#ifdef SLIM_CONFIG_USE_SMIL
	case SLIM_PAGETIMER_TYPE_SMILTIMER:
	{
		TSMILTimer *timer = (TSMILTimer *)in_timer;
		sleep = TSMILTimer_Expire(timer);
		break;
	}
#endif
	case SLIM_PAGETIMER_TYPE_MARQUEE:
		TPageDepot_HandleTimer_Marquee(self, in_timer_pix, &in_timer->uMarquee);
		break;
	default:
		break;
	}
	return sleep;
}

slim_int
TPageDepot_TimerProgress(TPageDepot *self)
{
	TPageTimer *timer;
	slim_pix pix, next, guard;
	slim_bool expired;
	slim_int sleep, min_sleep = SLIM_INT_MAX, cur_time;

	pix = TPageDepot_FirstChild(self, self->fPageTimerList);
	if (pix == slim_pix_nil)
		return SLIM_INT_MAX;
	guard = TPageDepot_LastChild(self, self->fPageTimerList);
	cur_time = slimGetTickCount();
	for (;;) {
		timer = TPageDepot_LocateItem(self, pix);
		expired = (timer->uObject.fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED) &&
			cur_time - timer->uObject.fExpire >= 0;
		if (expired)
			timer->uObject.fTimerFlag &= ~SLIM_PAGETIMER_FLAG_SCHEDULED;
		next = TPageDepotItem_NextItem(timer);
		TPageDepot_UnlocateItem(self, pix);

		if (expired) {
			TPageDepot_UnchainItem(self, pix);
			TPageDepot_ChainChildLast(self, self->fPageTimerList, pix);
			timer = TPageDepot_LockItem(self, pix);
			SLIM_LOG_FUNCENTER(TPageDepot, HandleTimer, self, (""));
			sleep = TPageDepot_HandleTimer(self, pix, timer);
			SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
			if (min_sleep > sleep)
				min_sleep = sleep;
			TPageDepot_UnlockItem(self, pix);
		}
		if (pix == guard) {
			/* finish handle all timers */
			break;
		}
		pix = next;
	}

	pix = TPageDepot_FirstChild(self, self->fPageTimerList);
	if (pix == slim_pix_nil)
		return SLIM_INT_MAX;
	timer = TPageDepot_LocateItem(self, pix);
	if (timer->uObject.fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED) {
		sleep = timer->uObject.fExpire - slimGetTickCount();
		if (sleep < 0)
			sleep = 0;
		if (min_sleep > sleep)
			min_sleep = sleep;
	}
	TPageDepot_UnlocateItem(self, pix);
	return min_sleep;
}

slim_pix
TPageDepot_NewTimer(TPageDepot *self, slim_int in_size, slim_int in_type)
{
	slim_pix pix;
	TPageTimer_Object *timer;

	pix = TPageDepot_ZeroNewItem(self, in_size);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	timer = TPageDepot_LocateItem(self, pix);
	timer->fTimerType = in_type;
	timer->fTimerFlag = SLIM_FLAG_NONE;
	timer->fExpire = 0;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageTimerList, pix);
	return pix;
}

slim_pix
TPageDepot_FindTimer(TPageDepot *self, slim_int in_type)
{
	TPageTimer_Object *timer;
	slim_pix pix;

	pix = TPageDepot_FirstChild(self, self->fPageTimerList);
	while (pix) {
		timer = TPageDepot_LocateItem(self, pix);
		if (timer->fTimerType == in_type) {
			TPageDepot_UnlocateItem(self, pix);
			break;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	return pix;
}

slim_pix
TPageDepot_NewBlinkTimer(TPageDepot *self)
{
	slim_pix pix;
	TPageTimer_Blink *timer;

	pix = TPageDepot_NewItem(self, sizeof(TPageTimer_Blink));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	timer = TPageDepot_LocateItem(self, pix);
	timer->fTimerType = SLIM_PAGETIMER_TYPE_BLINK;
	timer->fTimerFlag = SLIM_FLAG_NONE;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageTimerList, pix);
	return pix;
}

void
TPageDepot_RestartBlinkTimer(TPageDepot *self, TRect *in_r)
{
	slim_pix pix;
	TPageBlinker *blinker;
	slim_int limit_time;
	TPageEditor *editor;
	slim_bool schedule;

	limit_time = TPageDepot_BrowserPref(self)->fBlinkLimitTime;

	schedule = slim_false;
	editor = TPageDepot_PageEditor(self);
	if(!in_r){
		schedule = slim_true;
		goto restart_timer;
	}

	pix = TPageDepot_FirstChild(self, self->fPageBlinkerList);
	while (pix) {
		blinker = TPageDepot_LocateItem(self, pix);
		if (!(blinker->fBlinkerFlag & SLIM_PAGEBLINKER_FLAG_INVAL) &&
			TRect_IntersectRect(&blinker->fBoundRect, in_r, slim_nil)) {
			schedule = slim_true;
			if (limit_time != -1 && (blinker->fBlinkerFlag & SLIM_PAGEBLINKER_FLAG_STOP)) {
				blinker->fStopTime = slimGetTickCount() + limit_time;
				blinker->fBlinkerFlag &= ~SLIM_PAGEBLINKER_FLAG_STOP;
				TPageEditor_ChangeBlinkStyle(editor, blinker->fEditorElement, SLIM_STYLE_TEXTDECOR_NONE);
			}
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}

restart_timer:
	pix = TPageDepot_FindTimer(self, SLIM_PAGETIMER_TYPE_BLINK);
	if (pix) {
		if (schedule) {
			if (!TPageDepot_IsTimerScheduled(self, pix))
				TPageDepot_ScheduleTimer(self, pix, TPageDepot_BrowserPref(self)->fBlinkOnPeriod);
		} else {
			TPageDepot_UnscheduleTimer(self, pix);
		}
	}
}

slim_pix
TPageDepot_NewBlinker(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix pix;
	TPageBlinker *blinker;
	slim_int limit_time;

	limit_time = TPageDepot_BrowserPref(self)->fBlinkLimitTime;

	pix = TPageDepot_NewItem(self, sizeof(TPageBlinker));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	blinker = TPageDepot_LocateItem(self, pix);
	blinker->fEditorElement = in_element_pix;
	TRect_SetXYWH(&blinker->fBoundRect, 0, 0, 0, 0);
	blinker->fBlinkerFlag = SLIM_FLAG_NONE;
	if (limit_time != -1)
		blinker->fBlinkerFlag |= SLIM_PAGEBLINKER_FLAG_STOP;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageBlinkerList, pix);
	return pix;
}

static slim_pix
TPageDepot_FindPageBlinker(TPageDepot *self, slim_pix in_element_pix)
{
	TPageBlinker *blinker;
	slim_pix pix;

	pix = TPageDepot_FirstChild(self, self->fPageBlinkerList);
	while(pix) {
		blinker = TPageDepot_LocateItem(self, pix);
		if (blinker->fEditorElement == in_element_pix) {
			TPageDepot_UnlocateItem(self, pix);
			return pix;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	return pix;
}

slim_pix
TPageDepot_PreparePageBlinker(TPageDepot *self, slim_pix in_element_pix)
{
	TPageBlinker *blinker;
	slim_pix pix;

	pix = TPageDepot_FindPageBlinker(self, in_element_pix);
	if (!pix) {
		pix = TPageDepot_NewBlinker(self, in_element_pix);
		if (!pix)
			return slim_pix_nil;
	}
	blinker = TPageDepot_LocateItem(self, pix);
	blinker->fBlinkerFlag &= ~SLIM_PAGEBLINKER_FLAG_INVAL;
	TPageDepot_UnlocateItem(self, pix);
	return pix;
}

void
TPageDepot_InvalPageBlinker(TPageDepot *self, slim_pix in_element_pix)
{
	TPageBlinker *blinker;
	slim_pix pix;

	pix = TPageDepot_FindPageBlinker(self, in_element_pix);
	if (!pix)
		return;
	blinker = TPageDepot_LocateItem(self, pix);
	blinker->fBlinkerFlag |= SLIM_PAGEBLINKER_FLAG_INVAL;
	TRect_SetXYWH(&blinker->fBoundRect, 0, 0, 0, 0);
	TPageDepot_UnlocateItem(self, pix);
}

void
TPageDepot_CollectBlinkerRect(TPageDepot *self)
{
	slim_pix pix, element_pix, box_pix, paragraph_pix;
	TPageBlinker *blinker;
	TPageEditor *editor;
	TEditorItem_Block *block;
	TEditorItem_Inline *inline_item;
	slim_int type_id;

	editor = TPageDepot_PageEditor(self);

	pix = TPageDepot_FirstChild(self, self->fPageBlinkerList);
	while (pix){
		blinker = TPageDepot_LockItem(self, pix);
		if (!(blinker->fBlinkerFlag & SLIM_PAGEBLINKER_FLAG_INVAL)) {
			element_pix = blinker->fEditorElement;
			box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
			if (box_pix == slim_pix_nil) {
				TRect_SetXYWH(&blinker->fBoundRect, 0, 0, 0, 0);
			} else {
				if (TPageEditor_ItemTypeID(editor, box_pix) == SLIM_EDITOR_TYPEID_INLINE){
					inline_item = TPageEditor_LocateItem(editor, box_pix);
					paragraph_pix = inline_item->fParagraphItem;
					TPageEditor_UnlocateItem(editor, box_pix);
					SLIM_ASSERT(paragraph_pix);
					box_pix = paragraph_pix;
				}
				/* If blink is inside marquee or clipped block, use top marquee/scroll pix */
				for (;;) {
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					if (box_pix == slim_pix_nil)
						break;
					type_id = TPageEditor_ItemTypeID(editor, box_pix);
					if (type_id != SLIM_EDITOR_TYPEID_MARQUEE && type_id != SLIM_EDITOR_TYPEID_SCROLL)
						continue;
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					SLIM_ASSERT(box_pix);
					block = TPageEditor_LocateItem(editor, box_pix);
					SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
					element_pix = block->fElement;
					TPageEditor_UnlocateItem(editor, box_pix);
				}
				TPageEditor_ElementBlinkerUpdateRect(editor, element_pix, &blinker->fBoundRect);
			}
		}
		TPageDepot_UnlockItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
}

slim_pix
TPageDepot_NewMarqueeTimer(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix pix;
	TPageTimer_Marquee *timer;

	pix = TPageDepot_NewItem(self, sizeof(TPageTimer_Marquee));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	timer = TPageDepot_LocateItem(self, pix);
	timer->fTimerType = SLIM_PAGETIMER_TYPE_MARQUEE;
	timer->fTimerFlag = SLIM_FLAG_NONE;
	timer->fEditorElement = in_element_pix;
	timer->fCurrentLoop = -1;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageTimerList, pix);
	return pix;
}

static void
TPageDepot_DeleteMarqueeTimer(TPageDepot *self, slim_pix in_timer_pix)
{
#ifdef SLIM_CONFIG_DEBUG
	{
		TPageTimer_Marquee *timer;
		timer = TPageDepot_LocateItem(self, in_timer_pix);
		SLIM_ASSERT(timer->fTimerType == SLIM_PAGETIMER_TYPE_MARQUEE);
		TPageDepot_UnlocateItem(self, in_timer_pix);
	}
#endif
	TPageDepot_RemoveItem(self, in_timer_pix);
}

slim_pix
TPageDepot_NewMarquee(TPageDepot *self, slim_pix in_element_pix, slim_pix in_timer_pix)
{
	slim_pix pix;
	TPageMarquee *marquee;

	pix = TPageDepot_NewItem(self, sizeof(TPageMarquee));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	marquee = TPageDepot_LocateItem(self, pix);
	marquee->fEditorElement = in_element_pix;
	marquee->fPageTimer = in_timer_pix;
	marquee->fMarqueeFlag = SLIM_FLAG_NONE;
	if (TPageDepot_BrowserPref(self)->fWaitStartMarquee)
		marquee->fMarqueeFlag |= SLIM_PAGEMARQUEE_FLAG_WAITSTART;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageMarqueeList, pix);
	return pix;
}

static slim_pix
TPageDepot_FindPageMarquee(TPageDepot *self, slim_pix in_element_pix)
{
	TPageMarquee *marquee;
	slim_pix pix;

	pix = TPageDepot_FirstChild(self, self->fPageMarqueeList);
	while(pix) {
		marquee = TPageDepot_LocateItem(self, pix);
		if (marquee->fEditorElement == in_element_pix) {
			TPageDepot_UnlocateItem(self, pix);
			return pix;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	return pix;
}

slim_pix
TPageDepot_PreparePageMarquee(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix timer_pix, page_marquee_pix;
	TPageMarquee *marquee;

	page_marquee_pix = TPageDepot_FindPageMarquee(self, in_element_pix);
	if (!page_marquee_pix) {
		timer_pix = TPageDepot_NewMarqueeTimer(self, in_element_pix);
		if (!timer_pix)
			return slim_pix_nil;
		page_marquee_pix = TPageDepot_NewMarquee(self, in_element_pix, timer_pix);
		if (!page_marquee_pix)
			return slim_pix_nil;
	}
	marquee = TPageDepot_LocateItem(self, page_marquee_pix);
	marquee->fMarqueeFlag &= ~SLIM_PAGEMARQUEE_FLAG_INVAL;
	TPageDepot_UnlocateItem(self, page_marquee_pix);
	return page_marquee_pix;
}

void
TPageDepot_InvalPageMarquee(TPageDepot *self, slim_pix in_page_marquee_pix)
{
	TPageMarquee *marquee;
	slim_pix timer_pix, signal_pix;

	marquee = TPageDepot_LocateItem(self, in_page_marquee_pix);
	marquee->fMarqueeFlag |= SLIM_PAGEMARQUEE_FLAG_INVAL;
	timer_pix = marquee->fPageTimer;
	TPageDepot_UnlocateItem(self, in_page_marquee_pix);
	TPageDepot_UnscheduleTimer(self, timer_pix);
	while((signal_pix = TPageDepot_FirstChild(self, in_page_marquee_pix)) != slim_pix_nil)
		TPageDepot_RemoveItem(self, signal_pix);
}

static void
TPageDepot_MarqueeRect(TPageDepot *self, slim_pix in_pix, TRect *out_r)
{
	slim_pix cell_pix, marquee_pix, block_pix, fb_pix;
	TPageMarquee *page_marquee;
	TPageTimer_Marquee *timer;
	TEditorItem_Block *block;
	TPageEditor *editor;
	TEditorStyle_BlockEx *style_ex;
	editor = TPageDepot_PageEditor(self);

	page_marquee = TPageDepot_LocateItem(self, in_pix);
	timer = TPageDepot_LocateItem(self, page_marquee->fPageTimer);
	cell_pix = TPageEditor_ElementBoxPix(editor, timer->fEditorElement);
	fb_pix = TPageEditor_ParentItem(editor, cell_pix);
	marquee_pix = TPageEditor_ParentItem(editor, fb_pix);
	block_pix = TPageEditor_ParentItem(editor, marquee_pix);
	block = TPageEditor_LocateItem(editor, block_pix);
	style_ex = TPageEditor_LocateBlockStyleEx(editor, block_pix);
	out_r->fX = style_ex->fBorderWidth[SLIM_STYLE_LEFT];
	out_r->fY = style_ex->fBorderWidth[SLIM_STYLE_TOP];
	out_r->fWidth = block->fStyle.fWidth + style_ex->fPadding[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_RIGHT];
	out_r->fHeight = block->fRect.fHeight - out_r->fY - style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	TPageEditor_UnlocateBlockStyleEx(editor, block_pix);
	TPageEditor_UnlocateItem(editor, block_pix);
	TPageDepot_UnlocateItem(self, page_marquee->fPageTimer);
	TPageDepot_UnlocateItem(self, in_pix);
	TPageEditor_TransCoordToDoc(editor, block_pix, &out_r->fX, &out_r->fY);
}

void
TPageDepot_StartMarquee(TPageDepot *self, slim_pix in_pix, slim_int in_reason)
{
	slim_pix cell_pix, marquee_pix, block_pix, fb_pix;
	TPageMarquee *page_marquee;
	TPageTimer_Marquee *timer;
	TEditorItem_Marquee *marquee;
	TPageEditor *editor;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	slim_int scroll_delay;
	slim_bool init_pos, set_timer = slim_true;

	editor = TPageDepot_PageEditor(self);

	page_marquee = TPageDepot_LockItem(self, in_pix);
	timer = TPageDepot_LockItem(self, page_marquee->fPageTimer);
	cell_pix = TPageEditor_ElementBoxPix(editor, timer->fEditorElement);
	fb_pix = TPageEditor_ParentItem(editor, cell_pix);
	marquee_pix = TPageEditor_ParentItem(editor, fb_pix);
	block_pix = TPageEditor_ParentItem(editor, marquee_pix);
	marquee = TPageEditor_LockItem(editor, marquee_pix);

	if (in_reason == SLIM_PAGEMARQUEE_REASON_FORMAT) {
		marquee->fScrollFlag &= ~SLIM_EDITOR_SCROLL_NEED_START_MARQUEE;
	}

	if (marquee->fLoop == 0
		|| !TBrowserPane_EnableMarquee(self->fPane)
		|| (TPageDepot_WindowFlag(self) & SLIM_BRWIN_FLAG_BATCHMODE)) {
		TPageDepot_MoveToMarquee(self, in_pix, 0, 0);	/* Ugh!: direction: rtl; */
		TPageEditor_UnlockItem(editor, marquee_pix);
		TPageDepot_UnlockItem(self, page_marquee->fPageTimer);
		TPageDepot_UnscheduleTimer(self, page_marquee->fPageTimer);
		TPageDepot_UnlockItem(self, in_pix);
		return;
	}
	if((self->fFlag & SLIM_DEPOT_SUSPEND_MARQUEE) ||
	   (timer->fCurrentLoop == 0 && in_reason == SLIM_PAGEMARQUEE_REASON_DRAW)){
		set_timer = slim_false;
		goto restart_timer;
	}
	if (page_marquee->fMarqueeFlag & SLIM_PAGEMARQUEE_FLAG_WAITSTART) {
		if (in_reason == SLIM_PAGEMARQUEE_REASON_DRAW) {
			page_marquee->fMarqueeFlag &= ~SLIM_PAGEMARQUEE_FLAG_WAITSTART;
			SLIM_ASSERT(!(timer->fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED));
		} else {
			set_timer = slim_false;
			goto restart_timer;
		}
	} else {
		if (in_reason == SLIM_PAGEMARQUEE_REASON_DRAW) {
			goto restart_timer;
		}
	}
	if ((in_reason == SLIM_PAGEMARQUEE_REASON_MOUSEDOWN) && (timer->fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED)) {
		set_timer = slim_false;
		goto restart_timer;
	}

	if (in_reason == SLIM_PAGEMARQUEE_REASON_RESUME) {
		goto restart_timer;
	}

	init_pos = !(timer->fTimerFlag & SLIM_PAGETIMER_FLAG_SCHEDULED);
	if (!init_pos && (self->fClass->fFlag & SLIM_DEPOT_RESET_HIDDEN_MARQUEE)) {
		disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, block_pix);
		if (disp_style_ex->fVisibility != SLIM_STYLE_ENUM_VISIBLE)
			init_pos = slim_true;
		TPageEditor_UnlocateBlockDisplayStyleEx(editor, block_pix);
	}

	switch(marquee->fBehavior) {
	case SLIM_STYLE_ENUM_SCROLL:
	default:
		if (marquee->fDirection == SLIM_STYLE_ENUM_DOWN ||
			marquee->fDirection == SLIM_STYLE_ENUM_UP) {
			timer->fMin = -marquee->fClientRect.fHeight;
			timer->fMax = marquee->fScrollRect.fHeight;
		} else {
			timer->fMin = -marquee->fClientRect.fWidth;
			timer->fMax = marquee->fScrollRect.fWidth;
		}
		timer->fCurrentLoop = marquee->fLoop;
		break;
	case SLIM_STYLE_ENUM_SLIDE:
		if (marquee->fDirection == SLIM_STYLE_ENUM_DOWN) {
			timer->fMin = SLIM_MIN(marquee->fScrollRect.fHeight - marquee->fClientRect.fHeight, 0);
			timer->fMax = marquee->fScrollRect.fHeight;
		} else if (marquee->fDirection == SLIM_STYLE_ENUM_UP) {
			timer->fMin = -marquee->fClientRect.fHeight;
			timer->fMax = SLIM_MAX(marquee->fScrollRect.fHeight - marquee->fClientRect.fHeight, 0);
		} else if (marquee->fDirection == SLIM_STYLE_ENUM_LTR) {
			timer->fMin = SLIM_MIN(marquee->fScrollRect.fWidth - marquee->fClientRect.fWidth, 0);
			timer->fMax = marquee->fScrollRect.fWidth;
		} else {
			timer->fMin = -marquee->fClientRect.fWidth;
			timer->fMax = SLIM_MAX(marquee->fScrollRect.fWidth - marquee->fClientRect.fWidth, 0);
		}
		timer->fCurrentLoop = marquee->fLoop;
		break;
	case SLIM_STYLE_ENUM_X_SCROLL:
		if (marquee->fDirection == SLIM_STYLE_ENUM_DOWN ||
			marquee->fDirection == SLIM_STYLE_ENUM_UP) {
			timer->fMin = 0;
			timer->fMax = (marquee->fClientRect.fHeight > marquee->fScrollRect.fHeight) ? 0 : marquee->fScrollRect.fHeight;
		} else {
			timer->fMin = 0;
			timer->fMax = (marquee->fClientRect.fWidth > marquee->fScrollRect.fWidth) ? 0 : marquee->fScrollRect.fWidth;
		}
		timer->fCurrentLoop = marquee->fLoop;
		break;
	case SLIM_STYLE_ENUM_X_SLIDE:
		if (marquee->fDirection == SLIM_STYLE_ENUM_DOWN ||
			marquee->fDirection == SLIM_STYLE_ENUM_UP) {
			timer->fMin = 0;
			timer->fMax = SLIM_MAX(marquee->fScrollRect.fHeight - marquee->fClientRect.fHeight, 0);
		} else {
			timer->fMin = 0;
			timer->fMax = SLIM_MAX(marquee->fScrollRect.fWidth - marquee->fClientRect.fWidth, 0);
		}
		timer->fCurrentLoop = marquee->fLoop;
		break;
	case SLIM_STYLE_ENUM_ALTERNATE:
		if (marquee->fDirection == SLIM_STYLE_ENUM_DOWN ||
			marquee->fDirection == SLIM_STYLE_ENUM_UP) {
			timer->fMin = SLIM_MIN(marquee->fScrollRect.fHeight - marquee->fClientRect.fHeight, 0);
			timer->fMax = SLIM_MAX(marquee->fScrollRect.fHeight - marquee->fClientRect.fHeight, 0);
		} else {
			timer->fMin = SLIM_MIN(marquee->fScrollRect.fWidth - marquee->fClientRect.fWidth, 0);
			timer->fMax = SLIM_MAX(marquee->fScrollRect.fWidth - marquee->fClientRect.fWidth, 0);
		}
		timer->fCurrentLoop = marquee->fLoop;
		break;
	}
	timer->fCurrentDirection = marquee->fDirection;

	if (timer->fCurrentDirection == SLIM_STYLE_ENUM_DOWN ||
		timer->fCurrentDirection == SLIM_STYLE_ENUM_UP) {
		timer->fX = 0;
		if (init_pos) {
			if (timer->fCurrentDirection == SLIM_STYLE_ENUM_DOWN)
				timer->fY = timer->fMax;
			else
				timer->fY = timer->fMin;

			if (marquee->fBehavior == SLIM_STYLE_ENUM_ALTERNATE){
				if (timer->fCurrentDirection == SLIM_STYLE_ENUM_DOWN)
					timer->fY += marquee->fScrollAmount;
				else
					timer->fY -= marquee->fScrollAmount;
			}
		}
	} else {
		timer->fY = 0;
		if (init_pos) {
			if (timer->fCurrentDirection == SLIM_STYLE_ENUM_LTR)
				timer->fX = timer->fMax;
			else
				timer->fX = timer->fMin;

			if (marquee->fBehavior == SLIM_STYLE_ENUM_ALTERNATE){
				if (timer->fCurrentDirection == SLIM_STYLE_ENUM_LTR)
					timer->fX += marquee->fScrollAmount;
				else
					timer->fX -= marquee->fScrollAmount;
			}
		}
	}

restart_timer:
	TPageEditor_UnlockItem(editor, marquee_pix);
	TPageDepot_UnlockItem(self, page_marquee->fPageTimer);
	scroll_delay = marquee->fScrollDelay;
	if (set_timer &&
	    !TPageDepot_IsTimerScheduled(self, page_marquee->fPageTimer)){
		TPageDepot_ScheduleTimer(self, page_marquee->fPageTimer, scroll_delay); /* Ugh!: */
	}
	TPageDepot_UnlockItem(self, in_pix);
	return;
}

static slim_bool
TPageDepot_AppendMarqueeSignal(TPageDepot *self, slim_pix in_pix, slim_pix in_target_pix)
{
	TPageMarquee_Signal *item;
	slim_pix pix;

	pix = TPageDepot_NewItem(self, sizeof(TPageMarquee_Signal));
	if (pix) {
		item = TPageDepot_LocateItem(self, pix);
		item->fEventTarget = in_target_pix;
		TPageDepot_UnlocateItem(self, pix);
		TPageDepot_ChainChildLast(self, in_pix, pix);
	}
	return pix != slim_pix_nil;
}

static slim_bool
TPageDepot_UpdateMarqueeSignal(TPageDepot *self, slim_pix in_page_marquee_pix)
{
	TPageMarquee *page_marquee;
	slim_pix element_pix;
	TTreeTraverse trav;
	slim_int flag, dir;
	slim_pix pix, event_target_pix, box_pix, para_pix, parent_scroll_pix;
	TEditorItem *item;
	TEditorItem_Inline *inline_item;
	TEditorItem_Context *ctx;
	TPageEditor *editor = TPageDepot_PageEditor(self);
	slim_bool skip_descendants;

	page_marquee = TPageDepot_LocateItem(self, in_page_marquee_pix);
	flag = page_marquee->fMarqueeFlag;
	element_pix = page_marquee->fEditorElement;
	TPageDepot_UnlocateItem(self, in_page_marquee_pix);

	if (flag & (SLIM_PAGEMARQUEE_FLAG_INVAL|SLIM_PAGEMARQUEE_FLAG_UPDATED))
		return slim_true;

	box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
	box_pix = TPageEditor_ParentItem(editor, box_pix);
	box_pix = TPageEditor_ParentItem(editor, box_pix);
	item = TPageEditor_LocateItem(editor, box_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_MARQUEE);
	parent_scroll_pix = item->uMarquee.fParentScroll;
	TPageEditor_UnlocateItem(editor, box_pix);

	TPageEditorTraverse_Initialize(&trav, element_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &editor->fTree.fBase, &pix, &dir);
	for (;;){
		if (TPageEditorTraverse_Visited(&trav, element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &editor->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LocateItem(editor, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
				box_pix = item->uElement.fBox;
				switch (item->uElement.fBindType) {
				case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
				case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
				case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
				case SLIM_EDITOR_BIND_ABSOLUTEPROG:
				case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
				case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
				case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
					inline_item = TPageEditor_LocateItem(editor, box_pix);
					SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
					para_pix = TPageEditor_ParentItem(editor, inline_item->fParagraphItem);
					TPageEditor_UnlocateItem(editor, box_pix);
					box_pix = TPageEditor_ParentItem(editor, para_pix);
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					ctx = TPageEditor_LocateItem(editor, box_pix);
					SLIM_ASSERT(ctx->fType->fID == SLIM_EDITOR_TYPEID_CONTEXT);
					if (ctx->fScrollPix == parent_scroll_pix || ctx->fScrollPix == slim_pix_nil) {
						skip_descendants = slim_true;
						event_target_pix = slim_pix_nil;
					} else {
						skip_descendants = slim_false;
						event_target_pix = item->uElement.fEventTarget;
					}
					TPageEditor_UnlocateItem(editor, box_pix);
					break;
				case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
				case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					/* fall through */
				case SLIM_EDITOR_BIND_ABSOLUTETABLE:
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					/* fall through */
				case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					box_pix = TPageEditor_ParentItem(editor, box_pix);
					ctx = TPageEditor_LocateItem(editor, box_pix);
					SLIM_ASSERT(ctx->fType->fID == SLIM_EDITOR_TYPEID_CONTEXT);
					if (ctx->fScrollPix == parent_scroll_pix || ctx->fScrollPix == slim_pix_nil) {
						skip_descendants = slim_true;
						event_target_pix = slim_pix_nil;
					} else {
						skip_descendants = slim_false;
						event_target_pix = item->uElement.fEventTarget;
					}
					TPageEditor_UnlocateItem(editor, box_pix);
					break;
				default:
					skip_descendants = slim_false;
					event_target_pix = item->uElement.fEventTarget;
					break;
				}
				TPageEditor_UnlocateItem(editor, pix);
				if (event_target_pix != slim_pix_nil) {
					if (!TPageDepot_AppendMarqueeSignal(self, in_page_marquee_pix, event_target_pix))
						return slim_false;
				}
				if (skip_descendants) {
					TTreeTraverse_SkipDescendants(&trav);
				}
			} else {
				TPageEditor_UnlocateItem(editor, pix);
			}
		}
	}
	page_marquee = TPageDepot_LocateItem(self, in_page_marquee_pix);
	page_marquee->fMarqueeFlag |= SLIM_PAGEMARQUEE_FLAG_UPDATED;
	TPageDepot_UnlocateItem(self, in_page_marquee_pix);
	return slim_true;
}

void
TPageDepot_ClearMarqueeSignal(TPageDepot *self, slim_pix in_page_marquee_pix)
{
	TPageMarquee *marquee;
	slim_pix signal_pix;

	marquee = TPageDepot_LocateItem(self, in_page_marquee_pix);
	marquee->fMarqueeFlag &= ~SLIM_PAGEMARQUEE_FLAG_UPDATED;
	TPageDepot_UnlocateItem(self, in_page_marquee_pix);
	while((signal_pix = TPageDepot_FirstChild(self, in_page_marquee_pix)) != slim_pix_nil)
		TPageDepot_RemoveItem(self, signal_pix);
}

void
TPageDepot_ClearAllMarqueeSignal(TPageDepot *self)
{
	slim_pix pix;

	pix = TPageDepot_FirstChild(self, self->fPageMarqueeList);
	while(pix) {
		TPageDepot_ClearMarqueeSignal(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
}

static void
TPageDepot_DeletePageBlinkerByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix page_blinker_pix;

	page_blinker_pix = TPageDepot_FindPageBlinker(self, in_element_pix);
	if (page_blinker_pix != slim_pix_nil)
		TPageDepot_RemoveItem(self, page_blinker_pix);
}

static void
TPageDepot_DeletePageMarqueeByElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix timer_pix, page_marquee_pix;
	TPageMarquee *page_marquee;

	page_marquee_pix = TPageDepot_FindPageMarquee(self, in_element_pix);
	if (!page_marquee_pix)
		return;
	TPageDepot_ClearMarqueeSignal(self, page_marquee_pix);
	page_marquee = TPageDepot_LocateItem(self, page_marquee_pix);
	timer_pix = page_marquee->fPageTimer;
	TPageDepot_UnlocateItem(self, page_marquee_pix);
	TPageDepot_DeleteMarqueeTimer(self, timer_pix);
	TPageDepot_RemoveItem(self, page_marquee_pix);
}

void
TPageDepot_StartAllMarquee(TPageDepot *self, slim_int in_reason, TRect *in_rect)
{
	slim_int bind_type;
	slim_pix pix, signal_pix, target_pix, element_pix, box_pix, page_marquee_pix;
	TRect r;
	TPageMarquee_Signal *sign;
	TPageEventTarget *target;
	TEditorItem_Marquee *marquee;
	TPageEditor *editor;
	TPageMarquee *page_marquee;
	slim_int flag;
	editor = TPageDepot_PageEditor(self);

	pix = TPageDepot_FirstChild(self, self->fPageMarqueeList);
	while (pix) {
		page_marquee = TPageDepot_LocateItem(self, pix);
		flag = page_marquee->fMarqueeFlag;
		TPageDepot_UnlocateItem(self, pix);
		if (flag & SLIM_PAGEMARQUEE_FLAG_INVAL)
			goto next_marquee;
		if (!TPageDepot_UpdateMarqueeSignal(self, pix))
			return;
		TPageDepot_MarqueeRect(self, pix, &r);
		if (!in_rect || TRect_IntersectRect(&r, in_rect, slim_nil)) {
			TPageDepot_StartMarquee(self, pix, in_reason);
			signal_pix = TPageDepot_FirstChild(self, pix);
			while (signal_pix) {
				sign = TPageDepot_LocateItem(self, signal_pix);
				target_pix = sign->fEventTarget;
				TPageDepot_UnlocateItem(self, signal_pix);
				target = TPageDepot_LocateItem(self, target_pix);
				element_pix = target->fEditorElement;
				TPageDepot_UnlocateItem(self, target_pix);
				bind_type = TPageEditor_ElementBindType(editor, element_pix);
				switch (bind_type) {
				case SLIM_EDITOR_BIND_MARQUEE:
				case SLIM_EDITOR_BIND_FLOATMARQUEE:
				case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
				case SLIM_EDITOR_BIND_INLINEMARQUEE:
					box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
					break;
				default:
					box_pix = slim_pix_nil;
					break;
				}
				if (box_pix == slim_pix_nil)
					goto next_signal;
				box_pix = TPageEditor_ParentItem(editor, box_pix);
				box_pix = TPageEditor_ParentItem(editor, box_pix);
				marquee = TPageEditor_LocateItem(editor, box_pix);
				SLIM_ASSERT(marquee->fType->fID == SLIM_EDITOR_TYPEID_MARQUEE);
				page_marquee_pix = marquee->fPageMarquee;
				TPageEditor_UnlocateItem(editor, box_pix);
				TPageDepot_StartMarquee(self, page_marquee_pix, in_reason);
next_signal:
				signal_pix = TPageDepot_NextItem(self, signal_pix);
			}
		}
next_marquee:
		pix = TPageDepot_NextItem(self, pix);
	}
}

void
TPageDepot_MoveToMarquee(TPageDepot *self, slim_pix in_pix, slim_int in_scroll_left, slim_int in_scroll_top)
{
	slim_pix cell_pix, marquee_pix, signal_pix, target_pix;
	TPageMarquee *page_marquee;
	TPageTimer_Marquee *timer;
	TEditorItem_Marquee *marquee;
	TPageEditor *editor;
	slim_int dx, dy;
	TPageMarquee_Signal *sign;

	if (!TPageDepot_UpdateMarqueeSignal(self, in_pix))
		return;
	editor = TPageDepot_PageEditor(self);
	page_marquee = TPageDepot_LocateItem(self, in_pix);
	timer = TPageDepot_LocateItem(self, page_marquee->fPageTimer);
	cell_pix = TPageEditor_ElementBoxPix(editor, timer->fEditorElement);
	marquee_pix = TPageEditor_ParentItem(editor, cell_pix);
	marquee_pix = TPageEditor_ParentItem(editor, marquee_pix);
	marquee = TPageEditor_LocateItem(editor, marquee_pix);
	dx = in_scroll_left - marquee->fScrollRect.fX;
	dy = in_scroll_top - marquee->fScrollRect.fY;
	marquee->fScrollRect.fX = in_scroll_left;
	marquee->fScrollRect.fY = in_scroll_top;
	TPageEditor_UnlocateItem(editor, marquee_pix);
	TPageDepot_UnlocateItem(self, page_marquee->fPageTimer);
	TPageDepot_UnlocateItem(self, in_pix);

	TPageDepot_SyncEventTargetRect(self);
	signal_pix = TPageDepot_FirstChild(self, in_pix);
	while (signal_pix) {
		sign = TPageDepot_LocateItem(self, signal_pix);
		target_pix = sign->fEventTarget;
		TPageDepot_UnlocateItem(self, signal_pix);
		TPageDepot_MoveByEventTarget(self, target_pix, -dx, -dy);
		signal_pix = TPageDepot_NextItem(self, signal_pix);
	}
}

void
TPageDepot_CalcProgressInfo(TPageDepot *self, TBrowserProgressInfo *inout_info)
{
	slim_pix pix;
	TPageInclusion *inclusion;
	slim_bool done_all, done_one;
	TURLString url;

	if ((self->fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_WAIT_RESTART)) == SLIM_FLAG_NONE) {
		/* not started = not done yet */
		inout_info->fDoneFlag &= ~SLIM_BRWINPROGINFO_INCLUDECONTENT_DONE;
		return;
	}
	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	url = TContent_URL(self->fPane->fContent);
	done_one = done_all = slim_true;
	while (pix){
		inclusion = TPageDepot_LockItem(self, pix);
		if(TPageInclusion_HasNoTotalSize(inclusion))
			goto skip;

		if(!inclusion->fContent){
			TPageInclusion_NPStream *np_incl = (TPageInclusion_NPStream *)inclusion;
			if(inclusion->fInclusionType != SLIM_PAGEINCL_TYPE_NSP_STREAM ||
			   !np_incl->fStreamContent){
				goto skip;
			}
			/* stream content */
			TBrowserWindowProgressInfo_CalcContentSpec(inout_info, TStreamContent_ContentSpec(np_incl->fStreamContent));
			done_one = TStreamContent_CheckDone(np_incl->fStreamContent);
		}else if(TURLString_EqualUS(url, TContent_URL(inclusion->fContent))){
			/* root doc */
			goto skip;
		}else{
			TBrowserWindowProgressInfo_CalcContentSpec(inout_info, TContent_ContentSpec(inclusion->fContent));
			done_one = TContent_CheckDone(inclusion->fContent);
		}
		done_all = done_all && done_one;
	skip:
		TPageDepot_UnlockItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	if (!done_all)
		inout_info->fDoneFlag &= ~SLIM_BRWINPROGINFO_INCLUDECONTENT_DONE;
}

void
TPageDepot_SetCSSStyleX(TPageDepot *self, TElementStyleInitializer *in_style_init, slim_pix in_css_pix, slim_int in_type)
{
	TCSSLookUpCookie css_cookie;
	TStyleTuple *tuple;

	if (TPageDepot_IsInvalidCSSStyle(self, in_css_pix))
		return;

	if (!TPageDepot_BeginCSSLookUpCookie(self, in_css_pix,
			ElementStyle_Init_Pseudo(in_style_init), &css_cookie))
		return;
	for (;;){
		tuple = (TStyleTuple *)TCSSLookUpCookie_LocateNextX(&css_cookie, in_type);
		if (tuple == slim_nil)
			break;
		if (tuple->uObject.fName != SLIM_STYLE_NAME_ANON){
			ElementStyle_Init_AddTuple(in_style_init, tuple, in_style_init->fStyleType);
		}
		TCSSLookUpCookie_Unlocate(&css_cookie);
	}
	TPageDepot_EndCSSLookUpCookie(self, &css_cookie);
}

SLIM_PRIVATE SLIM_ROM slim_int cSlim_CSSOriginToElementStyleOrigin[] =
{
	SLIM_STYLE_TYPE_DEFAULT,	/* <- SLIM_CSS_STYLE_TYPE_DEFAULT */
	SLIM_STYLE_TYPE_USER,		/* <- SLIM_CSS_STYLE_TYPE_USER */
	SLIM_STYLE_TYPE_AUTHOR,		/* <- SLIM_CSS_STYLE_TYPE_AUTHOR */
	SLIM_STYLE_TYPE_STYLEATTR	/* <- SLIM_CSS_STYLE_TYPE_STYLEATTR */
};

void
TPageDepot_SetCSSStyleByOrder(TPageDepot *self, TElementStyleInitializer *in_style_init, slim_pix in_css_pix, slim_int in_order1, slim_int in_order2)
{
	TCSSLookUpCookie css_cookie;
	TStyleTuple *tuple;
	slim_int type, origin;

	if (TPageDepot_IsInvalidCSSStyle(self, in_css_pix))
		return;

	if (!TPageDepot_BeginCSSLookUpCookie(self, in_css_pix,
			ElementStyle_Init_Pseudo(in_style_init), &css_cookie))
		return;
	for (;;){
		tuple = TCSSLookUpCookie_LocateNextByOrder(&css_cookie, in_order1, in_order2, &type);
		if (tuple == slim_nil)
			break;
		if (tuple->uObject.fName != SLIM_STYLE_NAME_ANON){
			SLIM_ASSERT(type >= 0 && type < SLIM_ARRAYSIZE(cSlim_CSSOriginToElementStyleOrigin));
			SLIM_ASSERT(type >= SLIM_CSS_STYLE_TYPE_DEFAULT && type <= SLIM_CSS_STYLE_TYPE_STYLEATTR);
			origin = cSlim_CSSOriginToElementStyleOrigin[type];
			ElementStyle_Init_AddTuple(in_style_init, tuple, origin);
		}
		TCSSLookUpCookie_Unlocate(&css_cookie);
	}
	TPageDepot_EndCSSLookUpCookie(self, &css_cookie);
}

slim_pix
TPageDepot_NewPageStandBy(TPageDepot *self, slim_pix in_incl_pix, slim_pix in_outline_pix)
{
	TPageStandBy *standby;
	slim_pix pix;
	TPageInclusion *inclusion;

	pix = TPageDepot_NewItem(self, sizeof(TPageStandBy));
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	standby = TPageDepot_LocateItem(self, pix);
	standby->fInclusionPix = in_incl_pix;
	standby->fOutlinePix = in_outline_pix;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fPageStandByList, pix);
	inclusion = TPageDepot_LocateItem(self, in_incl_pix);
	inclusion->fInclFlag |= SLIM_PAGEINCL_FLAG_STAND_BY;
	TPageDepot_UnlocateItem(self, in_incl_pix);
	return pix;
}

void
TPageDepot_DeletePageStandBy(TPageDepot *self, slim_pix in_page_stand_by_pix)
{
	TPageDepot_RemoveItem(self, in_page_stand_by_pix);
}

static slim_int
TPageDepot_WakeUpPageStandBy(TPageDepot *self, slim_pix in_incl_pix)
{
	slim_pix pix, next;
	slim_pix incl_pix, outline_pix;
	TPageStandBy *standby;
	slim_int err;

	pix = TPageDepot_FirstChild(self, self->fPageStandByList);
	for (; pix != slim_pix_nil; pix = next) {
		next = TPageDepot_NextItem(self, pix);
		standby = TPageDepot_LocateItem(self, pix);
		incl_pix = standby->fInclusionPix;
		outline_pix = standby->fOutlinePix;
		TPageDepot_UnlocateItem(self, pix);
		if (incl_pix == in_incl_pix) {
			TPageMaker_NotifyWakeupPageStandBy(TBrowserPane_PageMaker(self->fPane), outline_pix);
			err = TPageMaker_RequestRePagemake(TBrowserPane_PageMaker(self->fPane), outline_pix, SLIM_FLAG_NONE);
			if (err == SLIM_E_NOMEM)
				return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_OK;
}

static void
TPageDepot_InclusionObjectProgress(TPageDepot *self, slim_pix in_incl_pix, TPageInclusion_Object *in_inclusion)
{
	if (!(in_inclusion->uBase.fInclFlag & SLIM_PAGEINCL_FLAG_STAND_BY))
		return;
	if (TPageDepot_InclusionCheckDoneOrTypeAvail(self, in_incl_pix, slim_nil, slim_nil)) {
		TPageDepot_WakeUpPageStandBy(self, in_incl_pix);
		in_inclusion->uBase.fInclFlag &= ~SLIM_PAGEINCL_FLAG_STAND_BY;
	}
}

slim_int
TPageDepot_RequestObject(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len,
		slim_pix *out_pix)
{
	slim_int err, charset;
	slim_pix pix;
	TURLString url;
	TContentRequest req;

	*out_pix = slim_pix_nil;

	charset = TBrowserPane_InternalCharSet(self->fPane);
	err = slim_www_make_html_url(in_base, in_url, in_url_len, charset, &self->fPane->fClass->fBrowser->fURLSchemeInfoClass,
			self->fPane, &url, &charset);
	if(err != SLIM_E_OK)
		return err;

	err = TContentRequest_I18NInitializeUS(
			&req, &TPageDepot_Browser(self)->fContentClass,
			SLIM_CONTENT_ASBINARY|SLIM_CONTENT_CACHE_INHERIT, SLIM_CONTENT_METHOD_GET, 
			TBrowserPane_URL(self->fPane), url, charset, self->fPane->fContent);
	TURLString_Delete(url);
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return SLIM_E_NOMEM;
		return SLIM_E_INVAL;
	}

	err = TPageDepot_RequestInclusion(self, &req, SLIM_PAGEINCL_TYPE_OBJECT, SLIM_MIME_UNKNOWN, SLIM_DEPOT_REQINCL_SHARE_INCL, &pix);
	TContentRequest_Finalize(&req);

	switch (err){
	case SLIM_PAGEINCL_E_ERROR:
		return SLIM_E_NOMEM;
	case SLIM_PAGEINCL_E_INVAL:
		return SLIM_E_INVAL;
	}

	TPageDepot_ChangeInclusionTypePix(self, pix, SLIM_PAGEINCL_TYPE_OBJECT);
	*out_pix = pix;
	return SLIM_E_OK;
}

/* script engine class method */

#ifdef SLIM_CONFIG_DOM_DEBUG
void
PageDepotScriptEngine_SetDebugProc(TPageDepotScriptEngineClass *self,
	TDOMDebugPrintfProc in_printf_proc, TDOMDebugNotifyProc in_notify_proc)
{
	/* PageDepotScriptEngine_SetDebugProc is obsolete. */
	DOMBind_SetDebugProc(&self->fDOMBindClass, in_printf_proc, in_notify_proc);
}
#endif

/* depot class */

slim_bool
PageDepot_RegisterScriptEngine(TPageDepotClass *in_class, TPageDepotScriptEngineClass *in_engine,
	TNSPlugin *in_plugin)
{
	if (in_class->fScriptEngines == SLIM_DEPOT_MAX_SCRIPTENGINES)
		return slim_false;
	if (!PageDepotScriptEngine_Initialize(in_engine, in_plugin))
		return slim_false;
	in_class->fScriptEngineTable[in_class->fScriptEngines] = in_engine;
	in_class->fEnableScriptEngineTable[in_class->fScriptEngines++] = slim_true; /* default is script on */
	return slim_true;
}

void
PageDepot_EnableScriptEngine(TPageDepotClass *in_class, TPageDepotScriptEngineClass *in_engine, slim_bool in_enable)
{
	slim_int i;

	for (i = 0; i < in_class->fScriptEngines; i++) {
		if (in_class->fScriptEngineTable[i] == in_engine) {
			in_class->fEnableScriptEngineTable[i] = in_enable;
			return;
		}
	}
}

void
PageDepot_NotifyDeletePane(TPageDepotClass *in_class, TBrowserPane *in_pane, slim_bool in_delete)
{
	slim_int i;
	for (i = 0; i < in_class->fScriptEngines; i++) {
		if (in_class->fEnableScriptEngineTable[i])
			PageDepotScriptEngine_NotifyDeletePane(in_class->fScriptEngineTable[i], in_pane, in_delete);
	}
	/* check opener, cross timing between New window and Opener (source window) */
	if (in_delete) {
		TBrowserWindow *window;
		TBrowserPane *pane;
		TBrowserPaneTraverse trav;
		slim_int dir;
		
		window = in_pane->fBrowserWindow->fClass->fBrowserWindow;
		while (window) {
			pane = window->fRootPane;
			TBrowserPaneTraverse_Initialize(&trav, pane, SLIM_DOWN);
			for (;;) {
				if (TBrowserPaneTraverse_Visited(&trav, window->fRootPane, SLIM_UP))
					break;
				TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
				if (dir == SLIM_DOWN)
					if (pane->fOpener == in_pane)
						pane->fOpener = slim_nil;
			}
			window = window->fNext;
			if (window == in_pane->fBrowserWindow->fClass->fBrowserWindow)
				break;
		}
	}
}

void
PageDepot_QueryDeleteNode(TPageDepotClass *in_class, TNetDoc *in_netdoc, slim_pix in_pix, slim_bool *out_can_delete)
{
	slim_int i;

	for (i = 0; i < in_class->fScriptEngines; i++) {
		if (in_class->fEnableScriptEngineTable[i]) {
			PageDepotScriptEngine_QueryDeleteNode(in_class->fScriptEngineTable[i], in_netdoc, in_pix, out_can_delete);
			if (!*out_can_delete)
				return;
		}
	}
	*out_can_delete = slim_true;
}

void
PageDepot_NotifyMutation(TPageDepotClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_node_pix, slim_pix in_node2_pix, slim_pix in_node3_pix)
{
	slim_int i;
	TBrowserPane *pane;
	TPageDepot *depot;

	for (i = 0; i < in_class->fScriptEngines; i++) {
		if (in_class->fEnableScriptEngineTable[i]) {
			PageDepotScriptEngine_NotifyMutation(in_class->fScriptEngineTable[i], in_netdoc, in_ntfy_type, in_node_pix, in_node2_pix, in_node3_pix);
		}
	}

	if (in_ntfy_type != SLIM_DEPOT_NOTIFY_MUTATION_RESET) {
		return;
	}
	pane = TNetDoc_BrowserPane(in_netdoc);
	if (pane) {
		depot = TBrowserPane_PageDepot(pane);
		if (TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED)) {
			TPageDepot_ClearAllMarqueeSignal(depot);
		}
	}
}

#ifdef SLIM_CONFIG_DOM
slim_bool
PageDepot_SetNavigatorAttr(TPageDepotClass *in_class, slim_int in_attr, slim_opaque in_value)
{
	slim_bool result;
	slim_int i;

	result = slim_true;
	for (i = 0; i < in_class->fScriptEngines; i++) {
		if (result && in_class->fEnableScriptEngineTable[i]) {
			result = PageDepotScriptEngine_SetNavigatorAttr(in_class->fScriptEngineTable[i], in_attr, in_value);
		}
	}
	return result;
}
#endif

/* page depot */

slim_int
TPageDepot_ScriptEngineProgress(TPageDepot *self, slim_bool in_pagemake)
{
	slim_int i, min_sleep, sleep;
	TPageDepotScriptEngine *engine;

	min_sleep = SLIM_INT_MAX; /* idle */
	for (i = 0; i < self->fClass->fScriptEngines; i++){
		engine = &self->fScriptEngine[i];
		SLIM_LOG_FUNCENTER(TPageDepotScriptEngine, Progress, engine, ("pagemake=%d", in_pagemake));
		sleep = TPageDepotScriptEngine_Progress(engine, in_pagemake);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
		if (min_sleep > sleep)
			min_sleep = sleep;
	}
	return min_sleep;
}

TPageDepotScriptEngine *
TPageDepot_FindScriptEngine(TPageDepot *self, slim_int in_type, slim_bool in_create_context)
{
	slim_int i, engine;
	TNetDoc *netdoc;
	netdoc = TPageDepot_NetDoc(self);

	if(!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return slim_nil;
	/* if not execute script in this window, just return */
	if (TBrowserPane_ScriptDisables(self->fPane) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE)
		return slim_nil;
	if (self->fPane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED)
		return slim_nil;

	/* script engine, create context */
	engine = -1;
	for (i = 0; i < self->fClass->fScriptEngines; i++){
		if (self->fScriptEngine[i].fClass->fType == in_type)
			engine = i;
	}
	if ((i == self->fClass->fScriptEngines) && (i > 0))
		engine = 0;	/* return default one */
	
	if (engine >= 0) {
		/* if not enabled, just return */
		if (!self->fClass->fEnableScriptEngineTable[engine])
			return slim_nil;
		/* check context and if not created, create it. otherwise just return */
		if (in_create_context && !self->fScriptEngine[engine].fContext) {
			if (!TPageDepotScriptEngine_NewContext(&self->fScriptEngine[engine], TPageDepot_PageOutline(self),
												&netdoc->fContentParserStore,
												self->fPane)) 
				/* new context failure */
				return slim_nil;
		}
		return &self->fScriptEngine[engine];
	}
	return slim_nil;
}

void
TPageDepot_AbortScriptEngine(TPageDepot *self)
{
	slim_int i;

	for (i = 0; i < self->fClass->fScriptEngines; i++){
		TPageDepotScriptEngine_Abort(&self->fScriptEngine[i]);
	}
}

void
TPageDepot_SetReqInclContext(TPageDepot *self, TInvokerInfo *in_invoker_info)
{
	TInvokerInfo_Duplicate(&self->fInvokerInfo, in_invoker_info);
}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
/* virus check */
static slim_bool
TPageDepot_InitURLVirusChecker(TPageDepot *self, slim_int in_method)
{
	TBrowser *br;
	slim_int err;

	if(in_method == SLIM_DEPOT_RENOVATE)
		return slim_true;

	self->fURLVirusChecker = slim_nil;
	self->fVirusFlag = SLIM_FLAG_NONE;
	self->fLastDetectedVirusPix = slim_pix_nil;

	br = TPageDepot_Browser(self);
	if(!br->fVirusCheckerFactory)
		return slim_true;

	if(TBrowserPane_CanOmitVirusCheck(self->fPane)){
		return slim_true;
	}

	err = TVirusCheckerFactory_NewURLChecker(br->fVirusCheckerFactory, &self->fURLVirusChecker);
	if(err != SLIM_E_OK){
		TBrowser_PostVirusCheckError(br, SLIM_VIRUSCHK_TYPE_URL, self->fPane, slim_nil, slim_nil, err);
		self->fURLVirusChecker = slim_nil;
		return slim_true;
	}

	/* this count must be decremented on posting VirusCheckLog */
	if(!(TContent_By(self->fPane->fContent) & SLIM_CONTENT_BY_DOCWRITE)){
		TBrowserWindow_IncrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, slim_nil);
		self->fVirusFlag |= SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT;
	}
	return slim_true;
}


static void
TPageDepot_TidyVirusChecker(TPageDepot *self, slim_int in_method)
{
	self->fLastDetectedVirusPix = slim_pix_nil;

	if(in_method == SLIM_DEPOT_RENOVATE)
		return;

	if(self->fURLVirusChecker){
		TVirusChecker_Delete(&self->fURLVirusChecker->fBase);
	}

	if(self->fVirusFlag & SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT){
		TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, slim_nil);
	}
	self->fURLVirusChecker = slim_nil;
	self->fVirusFlag = SLIM_FLAG_NONE;
}


static slim_int
TPageDepot_CheckVirusURL(TPageDepot *self, TContentRequest *in_req)
{
	TBrowser *browser;
	slim_int err, charset;
	TURLString url;
	
	if(!self->fURLVirusChecker){
		self->fVirusFlag |= SLIM_DEPOT_DONE_VIRUSCHECK;
		return SLIM_E_OK;
	}
	if(self->fVirusFlag & SLIM_DEPOT_ERROR_VIRUSCHECK)
		return SLIM_E_GENERIC;

	browser = TPageDepot_Browser(self);
	url = TContentRequest_URL(in_req);
	charset = TBrowserPane_CurrentCharSet(self->fPane);
	err = TURLVirusChecker_Analyze(self->fURLVirusChecker, TURLString_Lock(url), TURLString_Length(url), charset);
	TURLString_Unlock(url);
	if(err < 0){
		TBrowser_PostVirusCheckError(browser, SLIM_VIRUSCHK_TYPE_URL, self->fPane, slim_nil, url, err);
		self->fVirusFlag |= SLIM_DEPOT_ERROR_VIRUSCHECK;
	}
	return err;
}

enum {
	SLIM_DEPOT_FOREACHVIRUS_POSTDETECTVIRUS,
	SLIM_DEPOT_FOREACHVIRUS_IGNOREVIRUS,
	SLIM_DEPOT_FOREACHVIRUS_end
};
	
struct ForeachVirusURLArg {
	slim_int fMode;
	TPageDepot *fDepot;
	union {
		struct {
			slim_int fMethod;
			TURLString fURL;
		}Ignore;
	}u;
};

static slim_int
Foreach_VirusURL(slim_pix in_pix, TPageInclusion *in_incl, slim_opaque in_arg)
{
	struct ForeachVirusURLArg *arg = (struct ForeachVirusURLArg *)in_arg;
	slim_int level;
	slim_bool ignore;

	level = TPageInclusion_VirusLevel(in_incl);
	if(level ==0 ||
	   (in_incl->fVirusFlag & SLIM_PAGEINCL_VIRUS_IGNORED)){
		return SLIM_FOREACH_E_CONTINUE;
	}

	switch(arg->fMode){
	case SLIM_DEPOT_FOREACHVIRUS_POSTDETECTVIRUS:
		if(arg->fDepot->fVirusFlag & SLIM_DEPOT_SUPPRESS_DETECTVIRUS){
			in_incl->fVirusFlag |= SLIM_PAGEINCL_POSTED_DETECTVIRUS;
		}
		if(in_incl->fVirusFlag & SLIM_PAGEINCL_POSTED_DETECTVIRUS)
			break;
		return SLIM_FOREACH_E_BREAK;
	case SLIM_DEPOT_FOREACHVIRUS_IGNOREVIRUS:
		SLIM_ASSERT(in_incl->fVirusFlag & SLIM_PAGEINCL_POSTED_DETECTVIRUS);
		ignore = slim_false;
		switch(arg->u.Ignore.fMethod){
		case SLIM_VIRUSCHK_IGNORE_ALL:
			ignore = slim_true;
			break;
		case SLIM_VIRUSCHK_IGNORE_NEXT:
			ignore = TURLString_EqualUS(in_incl->fRequestURL, arg->u.Ignore.fURL);
			break;
		default:
			ignore = (level <= arg->u.Ignore.fMethod);
			break;
		}
		if(ignore){
			TPageDepot_RestartInclusion(arg->fDepot, in_pix, in_incl, in_incl->fOpenFlag);
			in_incl->fVirusFlag |= SLIM_PAGEINCL_VIRUS_IGNORED;
		}
		break;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

slim_bool
TPageDepot_CheckAndPostDetectVirus(TPageDepot *self)
{
	struct ForeachVirusURLArg arg;
	slim_pix start, found;
	slim_bool ok;

	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED)) {
		return slim_false;
	}

	if((self->fVirusFlag & SLIM_DEPOT_ERROR_VIRUSCHECK)){
		self->fVirusFlag |= SLIM_DEPOT_DONE_VIRUSCHECK;
	}

	if(!(self->fVirusFlag & SLIM_DEPOT_HAS_VIRUS)){
		if(self->fPane->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE){
			self->fVirusFlag |= SLIM_DEPOT_DONE_VIRUSCHECK;
		}
	}

	if(self->fVirusFlag & SLIM_DEPOT_DONE_VIRUSCHECK){
		if(!(self->fVirusFlag & SLIM_DEPOT_HAS_VIRUS) &&
		   (self->fVirusFlag & SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT)){
			TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, slim_nil);
			self->fVirusFlag &= ~SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT;
		}
		return slim_true;
	}

	if((self->fVirusFlag & SLIM_DEPOT_POSTED_DETECTVIRUS) /* not yet replied */)
		return slim_true;

	if(self->fLastDetectedVirusPix){
		start = TPageDepot_NextItem(self, self->fLastDetectedVirusPix);
	}else{
		start = TPageDepot_FirstChild(self, self->fPageInclusionList);
	}

	found = slim_pix_nil;
	if(start){
		arg.fMode = SLIM_DEPOT_FOREACHVIRUS_POSTDETECTVIRUS;
		arg.fDepot = self;
		found = TPageDepot_InclusionList_Foreach(self, start, Foreach_VirusURL, (slim_opaque)&arg);
	}

	ok = slim_true;
	if(!found){
		if(self->fPane->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE){
			self->fVirusFlag |= SLIM_DEPOT_DONE_VIRUSCHECK;
		}
		self->fLastDetectedVirusPix = TPageDepot_LastChild(self, self->fPageInclusionList);
	}else{
		TPageInclusion *incl;
		incl = TPageDepot_LockItem(self, found);
		SLIM_ASSERT(TPageInclusion_VirusLevel(incl) > 0 &&
			    !(incl->fVirusFlag & SLIM_PAGEINCL_POSTED_DETECTVIRUS));
		ok = TBrowser_PostDetectVirus(TPageDepot_Browser(self), SLIM_VIRUSCHK_TYPE_URL, self->fPane,
			slim_nil, incl->fRequestURL, TPageInclusion_VirusLevel(incl));
		incl->fVirusFlag |= SLIM_PAGEINCL_POSTED_DETECTVIRUS;
		TPageDepot_UnlockItem(self, found);
		self->fLastDetectedVirusPix = found;

		self->fVirusFlag |= SLIM_DEPOT_POSTED_DETECTVIRUS; /* for waiting reply */
	}
	return ok;
}

void
TPageDepot_IgnoreVirus(TPageDepot *self, TURLString in_url, slim_int in_method)
{
	struct ForeachVirusURLArg arg;
	
	if(in_method == SLIM_BRCMD_DETECTVIRUS_QUIET){
		self->fVirusFlag |= SLIM_DEPOT_SUPPRESS_DETECTVIRUS;
		return;
	}

	/* TVirusChecker_SetIgnoreMethod(&self->fURLVirusChecker->fBase, in_method); */

	arg.fMode = SLIM_DEPOT_FOREACHVIRUS_IGNOREVIRUS;
	arg.fDepot = self;
	arg.u.Ignore.fMethod = in_method;
	arg.u.Ignore.fURL = in_url;
	
	TPageDepot_InclusionList_Foreach(self, slim_pix_nil, Foreach_VirusURL, (slim_opaque)&arg);

	if((self->fVirusFlag & SLIM_DEPOT_POSTED_VIRUSCHKLOG) &&
	   (self->fVirusFlag & SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT)){
		TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, slim_nil);
		self->fVirusFlag &= ~SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT;
	}
}

slim_bool
TPageDepot_PostVirusCheckLog(TPageDepot *self)
{
	TVirusCheckLog *log;
	TBrowser *br;
	slim_int err;
	slim_bool ok;

	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED)) {
		return slim_false;
	}

	if(!(self->fVirusFlag & SLIM_DEPOT_HAS_VIRUS) ||
	   !(self->fVirusFlag & SLIM_DEPOT_DONE_VIRUSCHECK) ||
	   (self->fVirusFlag & SLIM_DEPOT_POSTED_VIRUSCHKLOG)){
		return slim_true;
	}

	br = TPageDepot_Browser(self);
	err = TVirusChecker_NewLog(&self->fURLVirusChecker->fBase, &log);
	if(err != SLIM_E_OK){
		TBrowser_PostVirusCheckError(br, SLIM_VIRUSCHK_TYPE_URL, self->fPane, slim_nil, slim_nil, err);
		self->fVirusFlag |= SLIM_DEPOT_ERROR_VIRUSCHECK;
		ok = slim_false;
	}else if(!TBrowser_PostVirusCheckLog(br, SLIM_VIRUSCHK_TYPE_URL, self->fPane, slim_nil, log)){
		TVirusCheckLog_Delete(log);
		ok = slim_false;
	}else{
		ok = slim_true;
	}
	if(ok && (self->fVirusFlag & SLIM_DEPOT_SUPPRESS_DETECTVIRUS)){
		/* application should call IgnoreVirus (with ALL or NONE method)
		 * after checking posted log.
		 * Pane's progress must be continued.
		 */
	}else if(self->fVirusFlag & SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT){
		TBrowserWindow_DecrInclDocProgressCount(self->fPane->fBrowserWindow, self->fPane, slim_nil);
		self->fVirusFlag &= ~SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT;
	}

	self->fVirusFlag |= SLIM_DEPOT_POSTED_VIRUSCHKLOG;
	return ok;
}
#endif

void
TPageDepot_NotifyDeleteElement(TPageDepot *self, slim_pix in_element_pix)
{
	TPageDepot_DeleteEventByElement(self, in_element_pix);
	TPageDepot_DeletePageBlinkerByElement(self, in_element_pix);
	TPageDepot_DeletePageMarqueeByElement(self, in_element_pix);
}

#ifdef SLIM_CONFIG_DEBUG
static TString
TPageDepot_DebugMakeStyleInfoStringX(TPageDepot *self, slim_pix in_outline_pix)
{
	THTMLPageMaker *pm;
	THTMLBox_Element *element;
	slim_pix css_pix;
	TCSSLookUpCookie cookie;
	TString s;
	slim_char *ss;
	slim_int len;

	pm = (THTMLPageMaker *)TBrowserPane_PageMaker(self->fPane);
	element = THTMLPageMaker_LocateItem(pm, in_outline_pix);
	css_pix = element->fStyle;
	THTMLPageMaker_UnlocateItem(pm, in_outline_pix);
	if (TPageDepot_IsInvalidCSSStyle(self, css_pix)){
		SLIM_DP((" {}"));
		return slim_nil;
	}

	cookie.fVarBag = &self->fCSSParser.fDict.fVarBag;
	cookie.fEntryPix = css_pix;
	cookie.fLockedEntry = TCSSDictVarBag_LockItem(cookie.fVarBag, cookie.fEntryPix);
	SLIM_DP(("{"));
	s = TCSSDict_DebugMakeStyleEntryString(&self->fCSSParser.fDict, cookie.fLockedEntry, &len);
	if (s){
		ss = TString_Lock(s);
		SLIM_DPW(("%s", ss));
		TString_Unlock(s);
		TString_Delete(s);
	}
	SLIM_DP(("}"));
	TCSSDictVarBag_UnlockItem(cookie.fVarBag, cookie.fEntryPix);
	return slim_nil;
}

TString
TPageDepot_DebugMakeStyleInfoString(TPageDepot *self, slim_pix in_outline_pix)
{
	TOpaqueList list;
	THTMLPageMaker *pm;
	TPageOutline *po;
	slim_pix pix, list_pix;
	TOutlineItem *item;
	TString s;
	TStringFormatCookie sfc;

	if (!TOpaqueList_Initialize(&list))
		return slim_nil;

	pm = (THTMLPageMaker *)TBrowserPane_PageMaker(self->fPane);
	po = TBrowserPane_PageOutline(self->fPane);
	pix = in_outline_pix;
	while (pix){
		item = THTMLPageMaker_LockItem(pm, pix);
		if (TOutlineItem_IsHTMLElement(item)){
			if (TOpaqueList_Prepend(&list, (slim_opaque)pix) == slim_pix_nil)
				goto error_exit;
		}
		THTMLPageMaker_UnlockItem(pm, pix);
		pix = THTMLPageMaker_ParentItem(pm, pix);
	}

	list_pix = TOpaqueList_First(&list);
	while (list_pix){
		pix = (slim_pix)TOpaqueList_GetItem(&list, list_pix);
		item = THTMLPageMaker_LockItem(pm, pix);
		s = String_NewSS(slim_nil, 0);
		if (s){
			TString_ContinueFormat(s, &sfc, 0);
			TPageOutline_SerializeHTMLElement(po, item, s, &sfc, SLIM_DOWN, slim_false, slim_false);
			TString_EndFormat(s, &sfc);
			SLIM_DPW(("%s ", TString_Lock(s)));
			SLIM_D(TString_Unlock(s));
			TString_Delete(s);
		}
		TPageDepot_DebugMakeStyleInfoStringX(self, pix);
		THTMLPageMaker_UnlockItem(pm, pix);
		list_pix = TOpaqueList_Next(&list, list_pix);
	}

	list_pix = TOpaqueList_First(&list);
	while (list_pix){
		pix = (slim_pix)TOpaqueList_GetItem(&list, list_pix);
		item = THTMLPageMaker_LockItem(pm, pix);
		s = String_NewSS(slim_nil, 0);
		if (s){
			TString_ContinueFormat(s, &sfc, 0);
			TPageOutline_SerializeHTMLElement(po, item, s, &sfc, SLIM_DOWN, slim_false, slim_false);
			TString_EndFormat(s, &sfc);
			SLIM_DPW(("%s", TString_Lock(s)));
			SLIM_D(TString_Unlock(s));
			TString_Delete(s);
		}
		THTMLPageMaker_UnlockItem(pm, pix);
		list_pix = TOpaqueList_Next(&list, list_pix);
	}
	SLIM_DP((""));
error_exit:
	TOpaqueList_Finalize(&list);
	return slim_nil;
}
#endif

void
TPageDepot_StyleSheetsInclusionRef(TPageDepot *self, slim_pix in_style_incl_pix)
{
	TPageInclusion_Stylesheet *style_incl;
	
	SLIM_ASSERT(slim_pix_nil != in_style_incl_pix);
	style_incl = TPageDepot_LocateItem(self, in_style_incl_pix);
	SLIM_ASSERT(style_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_STYLESHEET);
	style_incl->fRefCount++;
	TPageDepot_UnlocateItem(self, in_style_incl_pix);
}

void
TPageDepot_StyleSheetsInclusionUnref(TPageDepot *self, slim_pix in_style_incl_pix)
{
	TPageInclusion_Stylesheet *style_incl;
	
	SLIM_ASSERT(slim_pix_nil != in_style_incl_pix);
	style_incl = TPageDepot_LocateItem(self, in_style_incl_pix);
	SLIM_ASSERT(style_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_STYLESHEET);
	style_incl->fRefCount--;
	SLIM_ASSERT(style_incl->fRefCount >= 0);
	TPageDepot_UnlocateItem(self, in_style_incl_pix);
}

void
TPageDepot_MaintainStyleSheetsInclusion(TPageDepot *self)
{
	TPageInclusion_Stylesheet *style_incl;
	slim_pix style_incl_pix, next_style_incl_pix;
	
	if (!(self->fFlag & SLIM_DEPOT_HAS_SWAPPED_OUT_CSS))
		return;
	self->fFlag &= ~SLIM_DEPOT_HAS_SWAPPED_OUT_CSS;
	style_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (slim_pix_nil != style_incl_pix) {
		next_style_incl_pix = TPageDepot_NextItem(self, style_incl_pix);
		style_incl = TPageDepot_LockItem(self, style_incl_pix);
		if (style_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_STYLESHEET &&
			style_incl->fRefCount == 0) {
			if (TURLString_IsHTTP(style_incl->fBase.fRequestURL) || TURLString_IsHTTPS(style_incl->fBase.fRequestURL)) {
				TPageDepot_TidyInclusion(self, style_incl_pix, &style_incl->fBase);
				TPageDepot_UnlockItem(self, style_incl_pix);
				TPageDepot_RemoveItem(self, style_incl_pix);
			} else {
				TPageDepot_UnlockItem(self, style_incl_pix);
			}
		} else {
			TPageDepot_UnlockItem(self, style_incl_pix);
		}
		style_incl_pix = next_style_incl_pix;
	}
}
