/*
	slim_svg_glue.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libwww.h>
#include <slim/www/ml/svg/svgplyr.h>
#include <slim/www/ml/svg/svgglue.h>
#include <slim/www/ml/svg/svgbase.h>

#ifdef  SLIM_CONFIG_USE_SVG

static void     TNFSVGContentSource_Delete(TContentSource base);
static void     TNFSVGContentSource_StartRead(TContentSource base, TContentSourceInfo* out_info);
static void     TNFSVGContentSource_EndRead(TContentSource base, TContentSourceInfo* out_info);
static slim_int TNFSVGContentSource_Progress(TContentSource base);

SLIM_PRIVATE SLIM_ROM TNFSVGPref
cSlim_NFSVGPref_Default = { slim_true };

/*
 * TNFSVGContentSource
 * 
 * Note:
 *   TNFSVGContentSource doesn't call Content_Progress.
 *   So applications must call Content_Progress to retrieve contents.
 * 
 */
slim_bool
NFSVGContentSource_Initialize(TNFSVGContentSourceClass* in_cls, TContentClass *in_content_class)
{
	in_cls->fBase.fDeleteProc    = TNFSVGContentSource_Delete;
	in_cls->fBase.fStartReadProc = TNFSVGContentSource_StartRead;
	in_cls->fBase.fEndReadProc   = TNFSVGContentSource_EndRead;
	in_cls->fBase.fProgressProc  = TNFSVGContentSource_Progress;
	in_cls->fContentClass = in_content_class;
	in_cls->fNumInstances = 0;
	return slim_true;
}

void
NFSVGContentSource_Finalize(TNFSVGContentSourceClass* in_cls)
{
	SLIM_ASSERT(0 == in_cls->fNumInstances);
}

TNFSVGContentSource
NFSVGContentSource_New(TNFSVGContentSourceClass* in_cls, TContent in_content)
{
	TNFSVGContentSource self;
	iTNFSVGContentSource* iself;
	TContentDeterminerClass *tcontent_dtmnclass = TContentSpec_Class(TContent_ContentSpec(in_content))->fDeterminerClass;
	slim_bool ok;

	self = (TNFSVGContentSource)slim_handle_alloc(sizeof(iTNFSVGContentSource));
	if (!self) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	iself->fBase.fClass = (TContentSourceClass*)in_cls;
	iself->fContent = in_content;
	iself->fState = SLIM_CONTSRC_STATE_OPENED;
	iself->fOwnContent = slim_true;
	ok = TContentDeterminer_Start(&iself->fContentDeterminer, tcontent_dtmnclass, in_content, slim_nil);
	/* 
	 * Mabye I can't TContentDeterminer_SkipMIMETypeProcess(&iself->fContentDeterminer)
	 */

	slim_handle_unlock((slim_handle)self);

	if (!ok) {
		SLIM_SVG_TRACE();
		goto failure;
	}

	in_cls->fNumInstances++;
	return self;

 failure:
	slim_handle_free((slim_handle)iself);
	return slim_nil;
}

TNFSVGContentSource
NFSVGContentSource_NewMessage(TNFSVGContentSourceClass* in_cls, TSVGPlayer *in_player, TSVGMessageItem_RequestURL *in_msg)
{
	TContentRequest req;
	slim_int err;
	TContent content;
	TNFSVGContentSource new_cs;
	TContentSource ref_cs;
	TContentSourceInfo ref_csc;

	ref_cs = TSVGPlayer_ContentSource(in_player, TSVGPlayer_RequestContent(in_player, in_msg->fRequest));
	TContentSource_StartRead(ref_cs, &ref_csc);
	err = TContentRequest_I18NInitializeSS(&req, in_cls->fContentClass, SLIM_CONTENT_ASBINARY,
										   SLIM_CONTENT_METHOD_GET,
										   ref_csc.fURL, ref_csc.fURL,
										   TFixedString_Lock(in_msg->fURL), TFixedString_Length(in_msg->fURL),
										   ref_csc.fCharset,
										   slim_nil	/* NOTE: ref_cs may be not a TNFSVGContentSource.
													   Do not use TNFSVGContentSource.fContent */ );
	TFixedString_Unlock(in_msg->fURL);
	TContentSource_EndRead(ref_cs, &ref_csc);

	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	err = Content_Open(in_cls->fContentClass, &req, &content);
	TContentRequest_Finalize(&req);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	new_cs = NFSVGContentSource_New(in_cls, content);
	if (!new_cs)
		goto err_exit_1;

	return new_cs;

 err_exit_1:
	TContent_Close(content);
 err_exit:
	return slim_nil;
}

void
TNFSVGContentSource_SetOwnContent(TNFSVGContentSource self, slim_bool in_own)
{
	iTNFSVGContentSource* iself;

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	iself->fOwnContent = in_own;
	slim_handle_unlock((slim_handle)self);
}

TContent
TNFSVGContentSource_Content(TNFSVGContentSource self)
{
	TContent content;
	iTNFSVGContentSource* iself;

	iself = (iTNFSVGContentSource*)slim_handle_locate((slim_handle)self);
	content = iself->fContent;
	slim_handle_unlocate((slim_handle)self);
	
	return content;
}

SLIM_PROTECTED void
TNFSVGContentSource_CloseContent(TContentSource base)
{
	TNFSVGContentSource self = (TNFSVGContentSource) base;
	iTNFSVGContentSource* iself;

	SLIM_JP_ENTER((0));

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	SLIM_ASSERT(iself->fOwnContent);
	TContent_Close(iself->fContent);
	iself->fContent = slim_nil; /* for safe */
	iself->fOwnContent = slim_false; /* for safe */
	slim_handle_unlock((slim_handle)self);
}

SLIM_PROTECTED void
TNFSVGContentSource_ClearContent(TContentSource base)
{
	TNFSVGContentSource self = (TNFSVGContentSource) base;
	iTNFSVGContentSource* iself;

	SLIM_JP_ENTER((0));

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	SLIM_ASSERT(!iself->fOwnContent);
	iself->fContent = slim_nil; /* for safe */
	iself->fOwnContent = slim_false; /* for safe */
	slim_handle_unlock((slim_handle)self);
}

static void
TNFSVGContentSource_Delete(TContentSource base)
{
	TNFSVGContentSource self = (TNFSVGContentSource) base;
	iTNFSVGContentSource* iself;

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	if (iself->fOwnContent) {
		TNFSVGContentSource_CloseContent(base);
	} else {
		TNFSVGContentSource_ClearContent(base);
	}

	TContentDeterminer_Tidy(&iself->fContentDeterminer);
	((TNFSVGContentSourceClass*)iself->fBase.fClass)->fNumInstances--;
	slim_handle_unlock((slim_handle)self);
	slim_handle_free((slim_handle)self);
}

static void
TNFSVGContentSource_StartRead(TContentSource base, TContentSourceInfo* out_info)
{
	TNFSVGContentSource self = (TNFSVGContentSource) base;
	iTNFSVGContentSource* iself;
	TContent content;

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	content = iself->fContent;

	out_info->fURL = TContent_URL(content);

	if (TContent_Content(content)) {
		out_info->fHead = slim_vhandle_lock(TContent_Content(content));
		out_info->fLen = TContent_CurrentLength(content);
		out_info->fMimeType = TContent_ContentType(content);
		out_info->fCharset = TContentDeterminer_AdoptedCharSet(&iself->fContentDeterminer);
	} else {
		/* or error ? */
		out_info->fHead  = slim_nil;
		out_info->fLen   = 0;
		out_info->fMimeType = SLIM_MIME_UNCERTAIN;
		out_info->fCharset  = SLIM_CHARSET_UNCERTAIN;
	}
	out_info->fState = iself->fState;

	slim_handle_unlock((slim_handle)self);
}

static void
TNFSVGContentSource_EndRead(TContentSource base, TContentSourceInfo* out_info)
{
	TNFSVGContentSource self = (TNFSVGContentSource) base;
	iTNFSVGContentSource* iself;
	TContent content;

	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	content = iself->fContent;
	if (TContent_Content(content)) {
		slim_vhandle_unlock(TContent_Content(content));
	}
	slim_handle_unlock((slim_handle)self);
}


static slim_int
TNFSVGContentSource_Progress(TContentSource base)
{
	TNFSVGContentSource self = (TNFSVGContentSource) base;
	iTNFSVGContentSource* iself;
	TContent content;
	slim_bool done, is_err;
	slim_int err, dtmn_poll;
	
	iself = (iTNFSVGContentSource*)slim_handle_lock((slim_handle)self);
	content = iself->fContent;

	/* to prevent orignal type */
	if (TContent_IsTypeAvail(content)) {
		TContentDeterminer_SkipMIMETypeProcess(&iself->fContentDeterminer);
	}

	done = TContent_CheckDone(content);
	is_err = TContent_IsError(content);
	dtmn_poll = TContentDeterminer_Progress(&iself->fContentDeterminer);

	dtmn_poll = SLIM_POLL_FLAG(dtmn_poll);

	if (is_err || SLIM_POLL_ERROR == dtmn_poll)
		iself->fState = SLIM_CONTSRC_STATE_ERROR;
	else if (SLIM_POLL_CONTINUE == dtmn_poll || SLIM_POLL_BREAK == dtmn_poll)
		iself->fState = SLIM_CONTSRC_STATE_INSPECTING;
	else if (!done)
		iself->fState = SLIM_CONTSRC_STATE_EXPANDING;
	else
		iself->fState = SLIM_CONTSRC_STATE_DONE;

	if (is_err || SLIM_POLL_ERROR == dtmn_poll) {
		SLIM_SVG_TRACE();
		err = SLIM_E_GENERIC;
	} else if (!done)
		err = SLIM_E_IOSLEEP;
	else if (SLIM_POLL_CONTINUE == dtmn_poll || SLIM_POLL_BREAK == dtmn_poll)
		err = SLIM_E_WOULDBLOCK;
	else
		err = SLIM_E_OK;

	slim_handle_unlock((slim_handle)self);

	return err;
}

/*
 * WWWImage Initialize
 */
static void
WWWImage_SVG_InitRGB32(TWWWImageClass* in_class)
{

	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB32;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB32;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB32;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB32;
}

static void
WWWImage_SVG_InitRGB12(TWWWImageClass* in_class)
{
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB12;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB12MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB12;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB12MASK;
}

static void
WWWImage_SVG_InitRGB16(TWWWImageClass* in_class)
{
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8].fNativePixelMapType = SLIM_WWWPIXMAP_RGB16MASK;
}

static void
WWWImage_SVG_InitARGB16(TWWWImageClass* in_class)
{
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8].fNativePixelMapType = SLIM_WWWPIXMAP_ARGB16;
}

static void
WWWImage_SVG_InitSPECIAL16(TWWWImageClass* in_class)
{
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType = SLIM_WWWPIXMAP_SPECIAL16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType = SLIM_WWWPIXMAP_SPECIAL16MASK;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB8].fNativePixelMapType = SLIM_WWWPIXMAP_SPECIAL16;
	in_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB8].fNativePixelMapType = SLIM_WWWPIXMAP_SPECIAL16MASK;
}

void
WWWImage_SVGInitialize(TWWWImageClass* in_class, TWWWPixelMapClassPool *in_pool, slim_int in_screen_type)
{
	WWWImage_Initialize(in_class, in_pool);
	switch (in_screen_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
		WWWImage_SVG_InitRGB32(in_class);
		break;
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGAB16:
		WWWImage_SVG_InitRGB16(in_class);
		break;
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		WWWImage_SVG_InitRGB12(in_class);
		break;
	case SLIM_WWWPIXMAP_ARGB16:
		WWWImage_SVG_InitARGB16(in_class);
		break;
	case SLIM_WWWPIXMAP_SPECIAL16:
		WWWImage_SVG_InitSPECIAL16(in_class);
		break;
	/* following is just for test... */
	case SLIM_WWWPIXMAP_RGB16MASK:
		SLIM_SVG_TRACE();
		WWWImage_SVG_InitRGB16(in_class);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

/*
 * TNFSVGPlayerClass
 */

slim_int
NFSVGPlayer_Initialize(TNFSVGPlayerClass *self,
					   TWWWPixelMapClassPool *in_www_pixel_map_class_pool,
					   TContentClass *in_content_class,
					   TSVGTextDraw* in_draw)
{
	if (!NFSVGContentSource_Initialize(&self->fNFSVGContentSourceClass, in_content_class))
		goto err_exit;
	self->fSVGPlayerClass = SVGPlayer_ClassNew();
	if (!self->fSVGPlayerClass)
		goto err_exit_cs;

	SVGPlayer_SetWWWPixelMapClassPool(self->fSVGPlayerClass, in_www_pixel_map_class_pool);
	SVGPlayer_SetTextDraw(self->fSVGPlayerClass, in_draw);
	self->fPref = cSlim_NFSVGPref_Default;
	self->fWWWPixelMapClassPool = in_www_pixel_map_class_pool;
	return SLIM_E_OK;

 err_exit_cs:
	NFSVGContentSource_Finalize(&self->fNFSVGContentSourceClass);
 err_exit:
	return SLIM_E_NOMEM;
}

void
NFSVGPlayer_Finalize(TNFSVGPlayerClass *self)
{
	NFSVGContentSource_Finalize(&self->fNFSVGContentSourceClass);
	SVGPlayer_ClassDelete(self->fSVGPlayerClass);
}


/*
 * TSVGPlayerTime
 */
void
TSVGPlayerTime_Clear(TSVGPlayerTime* self, slim_int in_tick)
{
	self->fState      = SLIM_SVG_PLAYER_TIME_RUNNING;
	self->fDurFrame   = 100;
	self->fCurrent    =   0;
	self->fLastTick   = in_tick;
}

void
TSVGPlayerTime_Pause(TSVGPlayerTime* self)
{
	self->fState = SLIM_SVG_PLAYER_TIME_PAUSED;
}

void
TSVGPlayerTime_Run(TSVGPlayerTime* self)
{
	self->fState = SLIM_SVG_PLAYER_TIME_RUNNING;
}

slim_bool
TSVGPlayerTime_IsPaused(TSVGPlayerTime* self)
{
	return (self->fState == SLIM_SVG_PLAYER_TIME_PAUSED);
}

void
TSVGPlayerTime_ToggleRun(TSVGPlayerTime* self)
{
	if (SLIM_SVG_PLAYER_TIME_RUNNING == self->fState) {
		TSVGPlayerTime_Pause(self);
	} else {
		TSVGPlayerTime_Run(self);
	}
}

void
TSVGPlayerTime_Update(TSVGPlayerTime* self, slim_int in_tick)
{
	if (SLIM_SVG_PLAYER_TIME_RUNNING == self->fState) {
		self->fCurrent += (in_tick - self->fLastTick);
	}
	self->fLastTick = in_tick;
}

void
TSVGPlayerTime_NextFrame(TSVGPlayerTime* self)
{
	self->fCurrent += self->fDurFrame;
}


/*
 * TNFSVGPlayer
 */

slim_bool
TNFSVGPlayer_Initialize(TNFSVGPlayer *self, TNFSVGPlayerClass *in_class, slim_int in_pmtype)
{
	self->fClass = in_class;
	self->fSVGPlayer = 0;
	self->fScreenType = in_pmtype;
	self->fScreenWidth = self->fScreenHeight = 0;
	TRect_SetXYWH(&(self->fScreenInvalRect), 0,0,0,0);
	self->fUsesZoomAndPan = slim_true;
	TRect_SetXYWH(&self->fClearRect, 0, 0, 0, 0);
	TWWWPixelMap_Initialize(&self->fOffScreen, in_class->fWWWPixelMapClassPool);
	self->fState = SLIM_NFSVG_STATE_NOT_OPEN;
	TMessageSlot_Set(&(self->fNotifySlot), NFSVGPlayer_SignalNotifyBase, (slim_opaque)self);
	return slim_true;
}

void
TNFSVGPlayer_Finalize(TNFSVGPlayer *self)
{
	if (TNFSVGPlayer_IsOpen(self))
		TNFSVGPlayer_Close(self);
	TWWWPixelMap_Finalize(&self->fOffScreen);
}

void
TNFSVGPlayer_GoReady(TNFSVGPlayer *self)
{
	switch (self->fState) {
	case SLIM_NFSVG_STATE_NOT_OPEN:
	case SLIM_NFSVG_STATE_ERROR:
		return;
	case SLIM_NFSVG_STATE_READY:
	case SLIM_NFSVG_STATE_PROGRESS:
	case SLIM_NFSVG_STATE_MESSAGE:
	case SLIM_NFSVG_STATE_VALIDATE:
	case SLIM_NFSVG_STATE_CLEAR:
	case SLIM_NFSVG_STATE_RENDER:
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	TSVGPlayer_AbortRendering(self->fSVGPlayer);
	self->fState = SLIM_NFSVG_STATE_READY;
}


void
TNFSVGPlayer_AddScreenInvalRect(TNFSVGPlayer* self, TRect* in_rect)
{
	TRect_UnionRect(&(self->fScreenInvalRect), in_rect, &(self->fScreenInvalRect));
}

void
TNFSVGPlayer_ClearScreenInvalRect(TNFSVGPlayer* self)
{
	TRect_SetXYWH(&(self->fScreenInvalRect), 0,0,0,0);
}

void
TNFSVGPlayer_ScreenInvalRect(TNFSVGPlayer* self, TRect* out_rect)
{
	slim_memcpy(out_rect, &(self->fScreenInvalRect), sizeof(TRect));
}


void
TNFSVGPlayer_MarkAreaInvalid(TNFSVGPlayer *self, TRect* in_rect)
{
	if (TNFSVGPlayer_IsOpen(self))
		TSVGPlayer_InvalidateArea(self->fSVGPlayer, in_rect);
}

void
TNFSVGPlayer_MarkWholeAreaInvalid(TNFSVGPlayer *self)
{
	if (TNFSVGPlayer_IsOpen(self))
		TSVGPlayer_InvalidateAreaWhole(self->fSVGPlayer);
}

void
TNFSVGPlayer_DrawFocusOutline(TNFSVGPlayer *self)
{
	TRect fbound;

	if (TNFSVGPlayer_HasFocus(self)) {
		TNFSVGPlayer_CurrentFocusBound(self, &fbound);
		TNFSVGPlayer_AddScreenInvalRect(self, &fbound);
	}
}

void
TNFSVGPlayer_WindowSize(TNFSVGPlayer *self, slim_int *out_width, slim_int *out_height)
{
	*out_width  = self->fScreenWidth;
	*out_height = self->fScreenHeight;
}

static void
TNFSVGPlayer_FreeOffScreen(TNFSVGPlayer *self)
{
	TWWWPixelMap_FreePixels(&self->fOffScreen);
	TNFSVGPlayer_ClearScreenInvalRect(self);
}

static slim_bool
TNFSVGPlayer_AllocOffScreen(TNFSVGPlayer *self, slim_int in_window_mode)
{
	slim_int w, h;
	TRect rect;

	SLIM_ASSERT(TNFSVGPlayer_IsOpen(self));

	w = self->fScreenWidth;
	h = self->fScreenHeight;

	TWWWPixelMap_SetType(&self->fOffScreen, self->fScreenType); 
	TWWWPixelMap_SetSize(&self->fOffScreen, w, h);
	if (!TWWWPixelMap_AllocPixels(&self->fOffScreen)) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	TRect_SetXYWH(&rect, 0, 0, w, h);
	TWWWPixelMap_SVGFillRect(&self->fOffScreen, &rect, SLIM_COLOR_WHITE);

	switch (in_window_mode) {
	case SLIM_NFSVG_WINDOW_FULL:
		TSVGPlayer_SetWindowSize(self->fSVGPlayer, w, h, slim_false);
		break;
	case SLIM_NFSVG_WINDOW_EMBED:
		TSVGPlayer_SetWindowSize(self->fSVGPlayer, w, h, slim_true);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TNFSVGPlayer_MarkWholeAreaInvalid(self);
	TNFSVGPlayer_AddScreenInvalRect(self, &rect);

	return slim_true;
}

slim_bool
TNFSVGPlayer_SetWindowSize(TNFSVGPlayer *self, slim_int in_width, slim_int in_height, slim_int in_window_mode)
{

	TNFSVGPlayer_FreeOffScreen(self);

	self->fScreenWidth  = in_width;
	self->fScreenHeight = in_height;
	
	if (TNFSVGPlayer_IsOpen(self)) {
		TNFSVGPlayer_GoReady(self);
		if (!TNFSVGPlayer_AllocOffScreen(self, in_window_mode)) {
			SLIM_SVG_TRACE();
			TNFSVGPlayer_Close(self);
			return slim_false;
		}
	}

	return slim_true;
}

slim_bool
TNFSVGPlayer_IsOpen(TNFSVGPlayer *self)
{
	return self->fState != SLIM_NFSVG_STATE_NOT_OPEN;
}

slim_bool
TNFSVGPlayer_Open(TNFSVGPlayer *self, TNFSVGContentSource in_root, slim_int in_window_mode)
{
	SLIM_ASSERT(!self->fSVGPlayer);
	self->fSVGPlayer = SVGPlayer_New(self->fClass->fSVGPlayerClass);
	if (!self->fSVGPlayer) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	self->fState = SLIM_NFSVG_STATE_READY;

	if (!TNFSVGPlayer_AllocOffScreen(self, in_window_mode)) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	if (SLIM_E_OK != TSVGPlayer_SetRootSource(self->fSVGPlayer, (TContentSource)in_root)) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	TSVGPlayerTime_Clear(&(self->fPlayerTime), slimGetTickCount());

	return slim_true;

 err_exit_1:
	TNFSVGPlayer_Close(self);
 err_exit:
	return slim_false;
}

void
TNFSVGPlayer_Close(TNFSVGPlayer *self)
{
	SLIM_ASSERT(self->fSVGPlayer);
	TSVGPlayer_Delete(self->fSVGPlayer);
	self->fSVGPlayer = 0;
	self->fState = SLIM_NFSVG_STATE_NOT_OPEN;
	TNFSVGPlayer_FreeOffScreen(self);
}

slim_int
TNFSVGPlayer_MakeTitle(TNFSVGPlayer *self, TString *out_str)
{
	if (TNFSVGPlayer_IsOpen(self))
		return TSVGPlayer_MakeTitle(self->fSVGPlayer, out_str);

	SLIM_SVG_TRACE();
	return SLIM_E_INVAL;
}

slim_int
TNFSVGPlayer_Charset(TNFSVGPlayer *self)
{
	TSVGPlayer *svg_player;
	slim_svg_content svg_content;
	TContentSource content_src;
	slim_int charset;

	svg_player = self->fSVGPlayer;
	svg_content = TSVGPlayer_RootDocumentContent(svg_player);
	SLIM_ASSERT(svg_content);
	content_src = TSVGPlayer_ContentSource(svg_player, svg_content);
	charset = TContentSource_Charset(content_src);

	return charset;
}

slim_int
TNFSVGPlayer_SetSystemLanguage(TNFSVGPlayer *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;

	if (!TNFSVGPlayer_IsOpen(self))
		return SLIM_E_INVAL;

	err = TSVGPlayer_SetSystemLanguage(self->fSVGPlayer, in_s, in_len);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	return SLIM_E_OK;
}

void
TNFSVGPlayer_ViewportRect(TNFSVGPlayer *self, TRect *out_rect)
{
	*out_rect = self->fViewportRect;
}

void
TNFSVGPlayer_SetViewportRect(TNFSVGPlayer *self, TRect *in_rect)
{
	TRect_SetRect(&(self->fViewportRect), in_rect);
}

/* state change */
void
TNFSVGPlayer_Pause(TNFSVGPlayer *self)
{
	TSVGPlayerTime_Pause(&(self->fPlayerTime));
}

slim_bool
TNFSVGPlayer_IsPaused(TNFSVGPlayer *self)
{
	return TSVGPlayerTime_IsPaused(&(self->fPlayerTime));
}

void
TNFSVGPlayer_NextFrame(TNFSVGPlayer *self)
{
	TSVGPlayerTime_NextFrame(&(self->fPlayerTime));
}

void
TNFSVGPlayer_Run(TNFSVGPlayer *self)
{
	TSVGPlayerTime_Run(&(self->fPlayerTime));
	TSVGPlayerTime_Update(&(self->fPlayerTime), slimGetTickCount());
}

void
TNFSVGPlayer_ToggleRun(TNFSVGPlayer *self)
{
	if (TNFSVGPlayer_IsPaused(self)){
		TNFSVGPlayer_Run(self);
	}else{
		TNFSVGPlayer_Pause(self);
	}
}

static slim_bool
TNFSVGPlayer_DoesTaskRemain(TNFSVGPlayer *self)
{
	SLIM_ASSERT(self->fSVGPlayer);

	if (TSVGPlayer_HasMessage(self->fSVGPlayer)) {
		/* need message processing */
		return slim_true;
	}

	if (TSVGPlayer_HasInvalidArea(self->fSVGPlayer)) {
		/* need rendering */
		return slim_true;
	}

	return slim_false;
}

slim_int
TNFSVGPlayer_SleepTime(TNFSVGPlayer *self)
{
	slim_int sleep, passed;
		
	if(!TNFSVGPlayer_IsOpen(self)){
		return SLIM_INT_MAX;
	}

	sleep = TSVGPlayer_SleepTime(self->fSVGPlayer);
	if (SLIM_INT_MAX == sleep) { /* engine itself requires none */

		if (TNFSVGPlayer_DoesTaskRemain(self)) {
			/* but glue layer requires ... */
			return 0;
		}

		return SLIM_INT_MAX;
	}

	passed = slimGetTickCount() - self->fPlayerTime.fLastTick;
	
	return SLIM_MAX(0, sleep - passed);
}

static void
NFSVGPlayer_RestrictScroll(slim_int in_x, slim_int in_y, TRect* in_window, TRect* in_content, slim_int* out_x, slim_int* out_y)
{
	slim_int dx, dy, content_right, window_right, content_bottom, window_bottom;

	content_right  = in_content->fX + in_content->fWidth;
	window_right   = in_window->fX + in_window->fWidth;
	content_bottom = in_content->fY + in_content->fHeight;
	window_bottom  = in_window->fY + in_window->fHeight;

	if (0 < in_x) {
		if (window_right < content_right) {
			dx = content_right - window_right;
		} else {
			dx = in_content->fX - in_window->fX;
		}
		*out_x = SLIM_MAX(0, SLIM_MIN(dx, in_x));
	} else {
		if (in_content->fX < in_window->fX) {
			dx = in_content->fX - in_window->fX;
		} else {
			dx = content_right - window_right;
		}
		*out_x = SLIM_MIN(0, SLIM_MAX(dx, in_x));
	}

	if (0 < in_y) {
		if (window_bottom < content_bottom) {
			dy = content_bottom - window_bottom;
		} else {
			dy = in_content->fY - in_window->fY;
		}
		*out_y = SLIM_MAX(0, SLIM_MIN(dy, in_y));
	} else {
		if (in_content->fY < in_window->fY) {
			dy = in_content->fY - in_window->fY;
		} else {
			dy = content_bottom - window_bottom;
		}
		*out_y = SLIM_MIN(0, SLIM_MAX(dy, in_y));
	}
	
}


void
TNFSVGPlayer_Scroll(TNFSVGPlayer *self, slim_int in_dx, slim_int in_dy)
{
	slim_int x, y;
	TRect content, viewport;

	if (!in_dx && !in_dy)
		return;
	if (!TNFSVGPlayer_IsOpen(self))
		return;
	if (TNFSVGPlayer_UsesZoomAndPan(self) && !TNFSVGPlayer_IsViewControllable(self))
		return;
	TNFSVGPlayer_GoReady(self);

	TSVGPlayer_ExtContentBound(self->fSVGPlayer, &content);
	TNFSVGPlayer_ViewportRect(self, &viewport);

	if (self->fClass->fPref.fRestrictScroll) {
		NFSVGPlayer_RestrictScroll(in_dx, in_dy, &viewport, &content, &x, &y);
	} else {
		x = in_dx;
		y = in_dy;
	}

	TSVGPlayer_ViewTranslate(self->fSVGPlayer, x, y);
	TNFSVGPlayer_MarkWholeAreaInvalid(self);
}

void
TNFSVGPlayer_ScrollToRect(TNFSVGPlayer *self, TRect *in_rect)
{
	slim_int width, height;
	slim_int dx, dy;

	TNFSVGPlayer_WindowSize(self, &width, &height);

	if (in_rect->fX < 0)
		dx = in_rect->fX;
	else if (in_rect->fX + in_rect->fWidth < width)
		dx = 0;
	else
		dx = in_rect->fX + in_rect->fWidth - width;
		
	if (in_rect->fY < 0)
		dy = in_rect->fY;
	else if (in_rect->fY + in_rect->fHeight < height)
		dy = 0;
	else
		dy = in_rect->fY + in_rect->fHeight - height;

	TNFSVGPlayer_Scroll(self, dx, dy);
}

void
TNFSVGPlayer_Rotate(TNFSVGPlayer *self, slim_int in_deg, slim_int in_x, slim_int in_y)
{
	if (!TNFSVGPlayer_IsOpen(self))
		return;
	if (TNFSVGPlayer_UsesZoomAndPan(self) && !TNFSVGPlayer_IsViewControllable(self))
		return;
	TNFSVGPlayer_GoReady(self);
	TSVGPlayer_ViewRotate(self->fSVGPlayer, in_deg, in_x, in_y);
	TNFSVGPlayer_MarkWholeAreaInvalid(self);
}

void
TNFSVGPlayer_RotateView(TNFSVGPlayer *self, slim_int in_deg)
{
	slim_int x, y;
	TNFSVGPlayer_WindowSize(self, &x, &y);
	TNFSVGPlayer_Rotate(self, in_deg, x/2, y/2);
}

void
TNFSVGPlayer_Scale(TNFSVGPlayer *self, slim_int in_scale, slim_int in_x, slim_int in_y)
{
	if (!TNFSVGPlayer_IsOpen(self))
		return;
	if (TNFSVGPlayer_UsesZoomAndPan(self) && !TNFSVGPlayer_IsViewControllable(self))
		return;
	TNFSVGPlayer_GoReady(self);
	TSVGPlayer_ViewScale(self->fSVGPlayer, in_scale, in_x, in_y);
	TNFSVGPlayer_MarkWholeAreaInvalid(self);
}

void
TNFSVGPlayer_ScaleView(TNFSVGPlayer *self, slim_int in_scale)
{
	slim_int x, y;
	TNFSVGPlayer_WindowSize(self, &x, &y);
	TNFSVGPlayer_Scale(self,in_scale, x/2, y/2);
}

void
TNFSVGPlayer_ResetView(TNFSVGPlayer *self)
{
	if (!TNFSVGPlayer_IsOpen(self))
		return;
	TNFSVGPlayer_GoReady(self);
	TSVGPlayer_ViewIdentity(self->fSVGPlayer);
	TNFSVGPlayer_MarkWholeAreaInvalid(self);
}

slim_int
TNFSVGPlayer_ActivateCurrentFocus(TNFSVGPlayer* self)
{
	slim_pix focus;
	slim_int err;
	if (!TNFSVGPlayer_IsOpen(self))
		return SLIM_E_OK;
	TNFSVGPlayer_GoReady(self);
	focus = TSVGPlayer_FindCurrentFocus(self->fSVGPlayer);
	if (slim_pix_nil == focus)
		return SLIM_E_NOTFOUND;
	err = TSVGPlayer_ActivateFocus(self->fSVGPlayer, focus);
	return err;
}

/**
 * @retval SLIM_E_OK  succeed at navigating focus.
 * @retval SLIM_E_NOTFOUND failed at navigating focus.
 */
slim_int
TNFSVGPlayer_NavigateFocus(TNFSVGPlayer *self, slim_int in_direction)
{
	slim_pix focus;
	if (!TNFSVGPlayer_IsOpen(self))
		return SLIM_E_NOTFOUND;
	TNFSVGPlayer_GoReady(self);
	
	switch (in_direction) {
	case SLIM_NFSVG_NAV_NEXT:
		focus = TSVGPlayer_FindNextFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer));
		break;
	case SLIM_NFSVG_NAV_PREV:
		focus = TSVGPlayer_FindPrevFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer));
		break;
	case SLIM_NFSVG_NAV_UP:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_UP);
		break;
	case SLIM_NFSVG_NAV_UP_RIGHT:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_UP_RIGHT);
		break;
	case SLIM_NFSVG_NAV_RIGHT:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_RIGHT);
		break;
	case SLIM_NFSVG_NAV_DOWN_RIGHT:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_DOWN_RIGHT);
		break;
	case SLIM_NFSVG_NAV_DOWN:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_DOWN);
		break;
	case SLIM_NFSVG_NAV_DOWN_LEFT:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_DOWN_LEFT);
		break;
	case SLIM_NFSVG_NAV_LEFT:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_LEFT);
		break;
	case SLIM_NFSVG_NAV_UP_LEFT:
		focus = TSVGPlayer_FindTargetFocus(self->fSVGPlayer, TSVGPlayer_FindCurrentFocus(self->fSVGPlayer), SLIM_SVG_NAV_UP_LEFT);
		break;
	default:
		SLIM_ASSERT(slim_false);
		focus = slim_pix_nil;
		break;
	}

	TSVGPlayer_SetCurrentFocus(self->fSVGPlayer, focus);
	if (slim_pix_nil == focus)
		return SLIM_E_NOTFOUND;
	TNFSVGPlayer_DrawFocusOutline(self);
	return SLIM_E_OK;
}

slim_bool
TNFSVGPlayer_HasFocus(TNFSVGPlayer* self)
{
	if (!TNFSVGPlayer_IsOpen(self)) {
		return slim_false;
	}

	return (slim_pix_nil != TSVGPlayer_FindCurrentFocus((self)->fSVGPlayer));
}

slim_int
TNFSVGPlayer_ActivateAccessKey(TNFSVGPlayer *self, slim_int in_key)
{
	if (!TNFSVGPlayer_IsOpen(self))
		return SLIM_E_OK;
	TNFSVGPlayer_GoReady(self);
	return TSVGPlayer_ActivateAccessKey(self->fSVGPlayer, in_key);
}

slim_int
TNFSVGPlayer_HandleUIEventBase(TNFSVGPlayer *base, TSVGUIEvent* in_evt)
{
	slim_int err = SLIM_E_OK;

	switch (in_evt->fType) {
	case SLIM_EVENT_KEYPRESS:
		switch(TSVGUIEvent_KeyCode(in_evt)) {
		case SLIM_VK_ENTER:
		case SLIM_VKBASE + '\r': /* TODO: Is this OK? */
			err = TNFSVGPlayer_ActivateCurrentFocus(base);
			break;
		default:
			err = TNFSVGPlayer_ActivateAccessKey(base, TSVGUIEvent_KeyCode(in_evt));
			break;
		}
		break;
	default:
		err = SLIM_E_NOTFOUND;
		break;
	}
	return err;
}

static void
NFSVGPlayer_PrintContentError(TSVGContentError *in_error)
{
#define SLIM_SVG_ID2STR(id) (id) == in_error->fType ? SLIM_T(#id) :

	SLIM_DP(("TSVGContentError: %d (%s)", in_error->fType,
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_OK)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_SAX)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_READ)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_INVALID)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_OVERFLOW)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_CONTENTSOURCE)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_IMAGEDECODE)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_GZIP)
			 SLIM_SVG_ID2STR(SLIM_SVG_CONTENT_E_ID)
			 SLIM_T("Unknown")));

#undef SLIM_SVG_ID2STR
}

void
NFSVGPlayer_SignalNotifyBase(slim_opaque in_env, TMessageItem* in_item)
{
	TSVGMessageItem* msg;

	msg  = (TSVGMessageItem*)in_item;

	switch (in_item->fType) {
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR:
		NFSVGPlayer_PrintContentError(&(msg->uNotifyContentError.fError));
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR:
		/* ToDo: make NFSVGPlayer_PrintDocumentError() */
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_PARSED:
		/* do nothing at default */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TNFSVGPlayer_SetNotifySlot(TNFSVGPlayer* self, MessageSlot_SignalProc in_proc, slim_opaque in_env)
{
	TMessageSlot_Set(&(self->fNotifySlot), in_proc, in_env);
}


static slim_int
TNFSVGPlayer_ProcessRequestURL(TNFSVGPlayer *self, TSVGMessageItem* in_msg) 
{
	slim_int err;
	TSVGPlayer* player;
	TNFSVGContentSource src;
	TSVGMessageResponse resp;

	player = self->fSVGPlayer;
	err = SLIM_E_OK;

	src = NFSVGContentSource_NewMessage(&self->fClass->fNFSVGContentSourceClass, self->fSVGPlayer, &(in_msg->uRequestURL));
	if (src) {
		TSVGMessageResponse_SetRequestURL(&resp, in_msg->uRequestURL.fRequest, (TContentSource)src);
		err = TSVGPlayer_RespondMessage(player, &resp);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		return err;
	} else {
		SLIM_SVG_TRACE();
		TSVGMessageResponse_SetRequestURL(&resp, in_msg->uRequestURL.fRequest, slim_nil);
		err = TSVGPlayer_RespondMessage(player, &resp);
		return SLIM_E_OK;
	}

}

static slim_int
TNFSVGPlayer_ProcessAnchorActivated(TNFSVGPlayer *self, TSVGMessageItem* in_msg) 
{
	slim_int err;
	TSVGPlayer* player;
	TFixedString href;
	TFixedString target;
	slim_char *url;
	slim_bool inside;

	player = self->fSVGPlayer;

	err = TSVGPlayer_RequestMakeURL(player, in_msg->uNotifyAnchorActivated.fRequest, &href);
	if (SLIM_E_OK != err) {
		if (SLIM_E_NOTFOUND == err)
			err = SLIM_E_OK;
		goto anchor_err_exit;
	}
	err = TSVGPlayer_RequestMakeTarget(player, in_msg->uNotifyAnchorActivated.fRequest, &target);
	if (SLIM_E_NOTFOUND == err) {
		err = SLIM_E_OK;
		target = slim_nil;
	} else if (SLIM_E_OK != err)
		goto anchor_err_exit_1;

	url = TFixedString_Lock(href);
	inside = SLIM_C('#') == url[0];
	if (inside) {
		TSVGPlayer_SetURLFragment(self->fSVGPlayer, url + 1, TFixedString_Length(href) - 1, in_msg->uNotifyAnchorActivated.fRequest);
	} else {
		TFixedString rus;
		rus = TSVGPlayer_MakeResolvedURL(self->fSVGPlayer, TSVGPlayer_RequestContent(self->fSVGPlayer, in_msg->uNotifyAnchorActivated.fRequest), href);
		TNFSVGPlayer_SetURL(self, rus, target);
		url = TFixedString_Locate(rus);
		SLIM_DP(("Activated Resolved URL: %s", url));
		TFixedString_Unlocate(rus);
		TFixedString_Delete(rus);
	}
	TFixedString_Unlock(href);
	if (target)
		TFixedString_Delete(target);
 anchor_err_exit_1:
	TFixedString_Delete(href);
 anchor_err_exit:
	;

	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	return err;
}

slim_int
TNFSVGPlayer_ProcessMessage(TNFSVGPlayer *self)
{
	TSVGPlayer *player = self->fSVGPlayer;
	slim_int err = SLIM_E_OK;
	slim_char *s;

	while (TSVGPlayer_HasMessage(player)) {
		TSVGMessageItem msg;
		TSVGMessageResponse resp;

		TSVGPlayer_GetMessage(player, &msg);
		switch (msg.uBase.fType) {
		case SLIM_SVG_MESSAGE_TYPE_REQUEST_URL:
			err = TNFSVGPlayer_ProcessRequestURL(self, &msg);
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_ANCHOR_ACTIVATED:
			err = TNFSVGPlayer_ProcessAnchorActivated(self, &msg);
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_UI_EVENT:
			err = TNFSVGPlayer_HandleUIEvent(self, &(msg.uNotifyUIEvent.fEvent));
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR:
			TMessageSlot_Signal(&(self->fNotifySlot), &(msg.uBase));
			if (SLIM_SVG_CONTENT_E_MISSING_REQUIRED == TSVGContentError_Type(&(msg.uNotifyContentError.fError))) {
				err = SLIM_E_INVAL;
			} else {
				err = SLIM_E_OK;
			}
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR:
			TMessageSlot_Signal(&(self->fNotifySlot), &(msg.uBase));
			err = SLIM_E_OK;
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_PARSED:
			TMessageSlot_Signal(&(self->fNotifySlot), &(msg.uBase));
			err = SLIM_E_OK;
			break;
		case SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED:
			TSVGMessageResponse_SetQueryAnimationPaused(&resp, TNFSVGPlayer_IsPaused(self));
			err = TSVGPlayer_RespondMessage(self->fSVGPlayer, &resp);
			break;
		case SLIM_SVG_MESSAGE_TYPE_PAUSE_ANIMATIONS:
			TNFSVGPlayer_Pause(self);
			break;
		case SLIM_SVG_MESSAGE_TYPE_UNPAUSE_ANIMATIONS:
			TNFSVGPlayer_Run(self);
			break;
		case SLIM_SVG_MESSAGE_TYPE_ALERT:
			s = TString_Lock(msg.uAlert.fMessage);
			SLIM_DP(("alert:%s",s));
			TString_Unlock(msg.uAlert.fMessage);
			TSVGMessageResponse_SetAlert(&resp);
			err = TSVGPlayer_RespondMessage(self->fSVGPlayer, &resp);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			SLIM_ASSERT_MSG(slim_false, "Unknown msg.fType");
			break;
		}
		TSVGPlayer_TidyMessage(player, &msg);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			break;
		}

	}

	return err;
}


static void
TNFSVGPlayer_ClearScreen(TNFSVGPlayer *self)
{
	slim_bool vp_fill;
	TColor vp_color;
	slim_int vp_opacicy;

	/*
	 * note that vp_opacity is not used currently 
	 * because we have no way to make window transparent.
	 */

	TSVGPlayer_InvalidArea(self->fSVGPlayer, &self->fClearRect);
	TSVGPlayer_ViewportProperties(self->fSVGPlayer, &vp_fill, &vp_color, &vp_opacicy);
	if (vp_fill) {
		TWWWPixelMap_SVGFillRect(&self->fOffScreen, &self->fClearRect, vp_color);
	} else {
		/* default : white */
		TWWWPixelMap_SVGFillRect(&self->fOffScreen, &self->fClearRect, SLIM_COLOR_WHITE);
	}
}

slim_int
TNFSVGPlayer_Progress(TNFSVGPlayer *self)
{
	slim_int err = SLIM_E_OK;
	TSVGPlayer *player = self->fSVGPlayer;

	do {
		switch (self->fState) {
		case SLIM_NFSVG_STATE_NOT_OPEN:
			return SLIM_E_OK;
			break;
		case SLIM_NFSVG_STATE_READY:
			TSVGPlayerTime_Update(&(self->fPlayerTime), slimGetTickCount());
			TSVGPlayer_SetTime(player, self->fPlayerTime.fCurrent);
			self->fState = SLIM_NFSVG_STATE_MESSAGE;
			break;
		case SLIM_NFSVG_STATE_MESSAGE:
			err = TNFSVGPlayer_ProcessMessage(self);
			switch (err) {
			case SLIM_E_OK:
				self->fState = SLIM_NFSVG_STATE_PROGRESS;
				break;
			case SLIM_E_WOULDBLOCK:
				break;
			case SLIM_E_INVAL:
				SLIM_SVG_TRACE();
				TNFSVGPlayer_Close(self);
				SLIM_ASSERT(SLIM_NFSVG_STATE_NOT_OPEN == self->fState);
				/* error is handled by closing */
				err = SLIM_E_OK;
				break;
			default:
				SLIM_SVG_TRACE();
				self->fState = SLIM_NFSVG_STATE_ERROR;
				break;
			}
			break;

		case SLIM_NFSVG_STATE_PROGRESS:
			err = TSVGPlayer_Progress(player);
			self->fProgressError = err;
			switch (err) {
			case SLIM_E_OK:
			case SLIM_E_IOSLEEP:
				if (TSVGPlayer_HasMessage(player))
					self->fState = SLIM_NFSVG_STATE_MESSAGE;
				else
					self->fState = SLIM_NFSVG_STATE_VALIDATE;
				break;
			case SLIM_E_WOULDBLOCK:
				break;
			default:
				SLIM_SVG_TRACE();
				self->fState = SLIM_NFSVG_STATE_ERROR;
				break;
			}
			break;

		case SLIM_NFSVG_STATE_VALIDATE:
			err = TSVGPlayer_PrepareRendering(player);
			switch (err) {
			case SLIM_E_OK:
				self->fState = SLIM_NFSVG_STATE_CLEAR;
				break;
			case SLIM_E_WOULDBLOCK:
				break;
			default:
				SLIM_SVG_TRACE();
				self->fState = SLIM_NFSVG_STATE_ERROR;
				break;
			}
			break;

		case SLIM_NFSVG_STATE_CLEAR:
			TNFSVGPlayer_ClearScreen(self);
			self->fState = SLIM_NFSVG_STATE_RENDER;
			break;
		case SLIM_NFSVG_STATE_RENDER: {
			TRect dirty;

			err = TSVGPlayer_Render(player, &(self->fOffScreen), &self->fClearRect, &dirty);
			switch (err) {
			case SLIM_E_OK:
				TNFSVGPlayer_AddScreenInvalRect(self, &self->fClearRect);
				TRect_SetXYWH(&self->fClearRect, 0, 0, 0, 0);
				self->fState = SLIM_NFSVG_STATE_READY;
				err = self->fProgressError;
				return err;
				break;
			case SLIM_E_WOULDBLOCK:
				break;
			default:
				SLIM_SVG_TRACE();
				self->fState = SLIM_NFSVG_STATE_ERROR;
				break;
			}
		} break;
		case SLIM_NFSVG_STATE_ERROR:
			SLIM_SVG_TRACE();
			err = SLIM_E_GENERIC;
			return err;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	} while (SLIM_E_OK == err);
	return err;
}

slim_int
TNFSVGPlayer_BeginElementById(TNFSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time)
{
	TSVGPlayer* player;

	player = self->fSVGPlayer;

	TSVGPlayerTime_Update(&(self->fPlayerTime), slimGetTickCount());
	TSVGPlayer_SetTime(player, self->fPlayerTime.fCurrent);

	return TSVGPlayer_BeginElementById(player, in_s, in_len, in_time);
}

slim_int
TNFSVGPlayer_EndElementById(TNFSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time)
{
	TSVGPlayer* player;

	player = self->fSVGPlayer;

	TSVGPlayerTime_Update(&(self->fPlayerTime), slimGetTickCount());
	TSVGPlayer_SetTime(player, self->fPlayerTime.fCurrent);

	return TSVGPlayer_EndElementById(player, in_s, in_len, in_time);
}

/* UI Event */

slim_int
TNFSVGPlayer_PostUIEvent(TNFSVGPlayer *self, TSVGUIEvent *in_evt)
{
	if (!TNFSVGPlayer_IsOpen(self))
		return SLIM_E_OK;
	TNFSVGPlayer_GoReady(self);
	return TSVGPlayer_PostUIEvent(self->fSVGPlayer, in_evt);
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
