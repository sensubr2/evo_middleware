/*
	slim_svg_decoder.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/www/ml/svg/svgdec.h>

#ifdef SLIM_CONFIG_USE_SVG

/*
 * utilities
 */

/* ImageDecoder interfaces */

static slim_int
SVGDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	slim_int poll;
	slim_int w, h;
	slim_bool wgiven, hgiven;

	poll = slim_svg_read_document_size(in_buf, in_cur_len, in_whole_len, &w, &h, &wgiven, &hgiven);
	if (SLIM_POLL_DONE == poll) {
		if (wgiven) {
			*out_width = w;
		} else {
			*out_width = SLIM_SVG_DECODER_DEFAULT_WIDTH;
		}
		if (hgiven) {
			*out_height = h;
		} else {
			*out_height = SLIM_SVG_DECODER_DEFAULT_HEIGHT;
		}
	}

	return poll;
}


/*
 * EmptyTextDraw : a dummy textdraw implementation
 */
static TSVGTextDrawFont 
EmptyTextDraw_FindFontProc(TSVGTextDraw* base, TSVGTextDrawContext in_ctx, slim_char* in_family, TFontStyle* in_style, slim_int in_charset, slim_int *out_actual_font_size)
{
	*out_actual_font_size = 0;
	return (TSVGTextDrawFont)(!slim_nil); /* something non-nil */
}

static void 
EmptyTextDraw_ForgetFontProc(TSVGTextDraw* base, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font)
{
	/* do nothing */
}

static void
EmptyTextDraw_GetFontMetricsProc(TSVGTextDraw* base, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_int in_actual_font_size, TFontMetrics *out_metrics)
{
	out_metrics->fAscent = 0;
	out_metrics->fDescent = 0;
	out_metrics->fHeight = 0;
	out_metrics->fMaxWidth = 0;
	out_metrics->fMinWidth = 0;
}

static slim_int
EmptyTextDraw_GetTextWidthProc(TSVGTextDraw* base, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	return 0;
}

static void
EmptyTextDraw_DrawTextToPixelMapProc(TSVGTextDraw* base, TSVGTextDrawContext in_ctx, TWWWPixelMap *out_pixmap, TSVGTextDrawFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{

}

slim_bool
TEmptyTextDraw_Initialize(TEmptyTextDraw* self)
{
	self->fBase.fFindFontProc = EmptyTextDraw_FindFontProc;
	self->fBase.fForgetFontProc = EmptyTextDraw_ForgetFontProc;
	self->fBase.fGetTextWidthProc = EmptyTextDraw_GetTextWidthProc;
	self->fBase.fGetFontMetricsProc = EmptyTextDraw_GetFontMetricsProc;
	self->fBase.fDrawTextToPixelMapProc = EmptyTextDraw_DrawTextToPixelMapProc;

	return slim_true;
}

void
TEmptyTextDraw_Finalize(TEmptyTextDraw* self)
{
	/* do nothing */
}

/*
 * THandleContentSource extension
 */
static slim_vhandle
THandleContentSource_Content(THandleContentSource self)
{
	slim_vhandle ret;
	iTHandleContentSource* iself;

	iself = THandleContentSource_Lock(self);
	ret = iself->fContent;
	THandleContentSource_Unlock(self);

	return ret;
}

static slim_int
THandleContentSource_Length(THandleContentSource self)
{
	slim_int len;
	iTHandleContentSource* iself;

	iself = THandleContentSource_Lock(self);
	len = iself->fLen;
	THandleContentSource_Unlock(self);

	return len;
}

static void
THandleContentSource_SetLength(THandleContentSource self, slim_int in_len)
{
	iTHandleContentSource* iself;

	iself = THandleContentSource_Lock(self);
	iself->fLen = in_len;
	THandleContentSource_Unlock(self);
}

static void
THandleContentSource_SetCharset(THandleContentSource self, slim_int in_chset)
{
	iTHandleContentSource* iself;
	iself = THandleContentSource_Lock(self);
	iself->fCharset = in_chset;
	THandleContentSource_Unlock(self);
}

static slim_int
THandleContentSource_SetGuessedCharset(THandleContentSource self)
{
	slim_vhandle content;
	slim_char* s;
	slim_int len;
	slim_int chset;

	content = THandleContentSource_Content(self);
	len = THandleContentSource_Length(self);
	s = slim_vhandle_lock(content);
	chset = slim_svg_guess_charset(s, len);
	slim_vhandle_unlock(content);

	if (SLIM_CHARSET_UNKNOWN == chset) {
		return SLIM_E_NOTFOUND;
	}

	THandleContentSource_SetCharset(self, chset);

	return SLIM_E_OK;
}

static void
THandleContentSource_SetType(THandleContentSource self, slim_int in_type)
{
	iTHandleContentSource* iself;

	iself = THandleContentSource_Lock(self);
	iself->fMimeType = in_type;
	THandleContentSource_Unlock(self);
}

static void
THandleContentSource_SetState(THandleContentSource self, slim_int in_state)
{
	iTHandleContentSource* iself;

	iself = THandleContentSource_Lock(self);
	iself->fState = in_state;
	THandleContentSource_Unlock(self);
}


static slim_int
THandleContentSource_SetURLSS(THandleContentSource self, slim_char* in_s, slim_int in_len)
{
	iTHandleContentSource* iself;
	slim_int err;

	iself = THandleContentSource_Lock(self);
	iself->fURL = FixedString_NewSS(in_s, in_len);
	err = iself->fURL ? SLIM_E_OK : SLIM_E_NOMEM;
	THandleContentSource_Unlock(self);

	return err;
}

static slim_int
THandleContentSource_SetURLFS(THandleContentSource self, TFixedString in_fs)
{
	iTHandleContentSource* iself;
	slim_int err;

	iself = THandleContentSource_Lock(self);
	iself->fURL = FixedString_NewFS(in_fs);
	err = iself->fURL ? SLIM_E_OK : SLIM_E_NOMEM;
	THandleContentSource_Unlock(self);

	return err;
}

static slim_int
THandleContentSource_Update(THandleContentSource self, slim_char* in_bytes, slim_int in_bytes_len)
{
	slim_bool ok;
	slim_int len;
	slim_vhandle content;
	slim_byte* buf;

	SLIM_ASSERT(0 <= in_bytes_len);

	len = THandleContentSource_Length(self);
	if (len == in_bytes_len) {
		/* no update */
		return SLIM_E_OK;
	}

	content = THandleContentSource_Content(self);
	ok = slim_vhandle_realloc(content, in_bytes_len);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	/* TBD : copy only update part */
	buf = slim_vhandle_lock(content);
	slim_memcpy(buf, in_bytes, in_bytes_len);
	slim_vhandle_unlock(content);

	THandleContentSource_SetLength(self, in_bytes_len);

	return SLIM_E_OK;
}

#define THandleContentSource_Base(cs) ((TContentSource)(cs))
/*
 * TSVGDecoder implementation
 */

enum {
	SLIM_SVG_DECODER_STATE_READ,
	SLIM_SVG_DECODER_STATE_PROGRESS,
	SLIM_SVG_DECODER_STATE_PREPARE_RENDERING,
	SLIM_SVG_DECODER_STATE_RENDER,
	SLIM_SVG_DECODER_STATE_DONE,
	SLIM_SVG_DECODER_STATE_ERROR,
	SLIM_SVG_DECODER_STATES
};

/**
 * iTImageDecoder subclass to handle SVG as an image.
 */
struct iTSVGDecoder_ {
	iTImageDecoder fBase;
	TSVGPlayer *fSVGPlayer;
	THandleContentSource fRootSource;
	slim_int fState; /** SLIM_SVG_DECODER_STATE_* */
};
typedef struct iTSVGDecoder_  iTSVGDecoder;
typedef struct iTSVGDecoder_** TSVGDecoder;


#define TSVGDecoder_Lock(self) ((iTSVGDecoder*)slim_handle_lock((slim_handle) (self)))
#define TSVGDecoder_Unlock(self) slim_handle_unlock((slim_handle) (self))

static TImageDecoder
SVGDecoder_New(void *in_class)
{
	TImageDecoder decoder;
	iTSVGDecoder *iself;
	TSVGPlayer *player;
	TSVGDecoderClass *cls = in_class;

	decoder = (TImageDecoder) slim_handle_alloc(sizeof(iTSVGDecoder));
	if (!decoder) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	player = SVGPlayer_New(cls->fSVGPlayerClass);
	if (!player) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	iself = TSVGDecoder_Lock(decoder);
	iself->fBase.fClass = in_class;
	iself->fState = SLIM_SVG_DECODER_STATE_READ;
	iself->fSVGPlayer = player;
	iself->fRootSource = slim_nil;
	TSVGDecoder_Unlock(decoder);

	return decoder;
	
 err_exit_1:
	slim_handle_free((slim_handle) decoder);
 err_exit:
	return slim_nil;
}

static void
TSVGDecoder_Delete(TImageDecoder self)
{
	iTSVGDecoder *iself;

	iself = TSVGDecoder_Lock(self);
	TSVGPlayer_Delete(iself->fSVGPlayer);
	iself->fSVGPlayer = slim_nil; /* for safe */
	slim_memset(iself, 0, sizeof(iTSVGDecoder));
	TSVGDecoder_Unlock(self);
	slim_handle_free((slim_handle)self);
}

static slim_bool
TFixedString_SVGIsDataScheme(TFixedString self)
{
	slim_bool ok;
	slim_split_ss ss[SLIM_SVG_SPLIT_DATA_SCHEMES];

	ss[0].s   = TFixedString_Lock(self);
	ss[0].len = TFixedString_Length(self);
	ok = slim_svg_split_data_scheme_ss(ss);
	TFixedString_Unlock(self);

	return ok;
}



static slim_int
SVGDecoder_TypeFindMediaTypeSS(TSVGDecoderClass* in_class, slim_char* in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	slim_splboth_char(ss, SLIM_C(';')); /* split parameter */

	return MIMEInfo_IDFindSS(in_class->fMIMEInfoClass, ss[1].s, ss[1].len);
}


static slim_int
iTSVGDecoder_HandleRequestDataURL(iTSVGDecoder* iself, THandleContentSourceClass* in_cscls, TSVGMessageItem* in_msg)
{
	THandleContentSource cs;
	TSVGMessageResponse resp;
	slim_bool ok;
	slim_int err;
	slim_int type;
	slim_byte* buf;
	slim_int buf_len;
	slim_char* data;
	slim_int data_len;
	slim_int read;
	slim_split_ss ss[SLIM_SVG_SPLIT_DATA_SCHEMES];

	err = SLIM_E_OK;
	ss[0].s   = TFixedString_Lock(in_msg->uRequestURL.fURL);
	ss[0].len = TFixedString_Length(in_msg->uRequestURL.fURL);
	ok = slim_svg_split_data_scheme_ss(ss);
	if (!ok) {
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
		goto error_url;
	}
	
	data     = ss[SLIM_SVG_SPLIT_DATA_SCHEME_DATA].s;
	data_len = ss[SLIM_SVG_SPLIT_DATA_SCHEME_DATA].len;

	buf_len = SLIM_SVG_SIZEOF_BASE64(data_len);
	buf = slim_memory_alloc(buf_len);
	if (!buf) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto error_buf;
	}

	err = slim_svg_read_base64(data, data_len, buf, buf_len, &read);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
		goto error_buf;
	}
	
	cs = HandleContentSource_New(in_cscls);
	if (!cs) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto error_buf;
	}

	err = THandleContentSource_Update(cs, buf, read);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TContentSource_Delete(THandleContentSource_Base(cs));
		goto error_buf;
	}

	type = SVGDecoder_TypeFindMediaTypeSS((TSVGDecoderClass*)iself->fBase.fClass, ss[SLIM_SVG_SPLIT_DATA_SCHEME_MEDIATYPE].s, ss[SLIM_SVG_SPLIT_DATA_SCHEME_MEDIATYPE].len);
	THandleContentSource_SetType(cs, type);
	THandleContentSource_SetState(cs, SLIM_CONTSRC_STATE_DONE);

	err = THandleContentSource_SetURLFS(cs, in_msg->uRequestURL.fURL);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TContentSource_Delete(THandleContentSource_Base(cs));
		goto error_buf;
	}

	if (SLIM_MIME_IMAGE_SVG == type) {
		/* if data is text (i.e. svg), guess its charset */
		THandleContentSource_SetGuessedCharset(cs);
	}

	TSVGMessageResponse_SetRequestURL(&resp, in_msg->uRequestURL.fRequest, THandleContentSource_Base(cs));
	err = TSVGPlayer_RespondMessage(iself->fSVGPlayer, &resp);

 error_buf:
	slim_memory_free(buf);
 error_url:
	TFixedString_Unlock(in_msg->uRequestURL.fURL);

	return err;
}

static slim_int
iTSVGDecoder_ProcessMessage(iTSVGDecoder *iself)
{
	slim_int err;
	TSVGPlayer *player;
	TSVGDecoderClass *cls;
	TSVGMessageItem msg;
	TSVGMessageResponse resp;

	cls = (TSVGDecoderClass *) iself->fBase.fClass;
	player = iself->fSVGPlayer;
	err = SLIM_E_OK;

	while (TSVGPlayer_HasMessage(player)) {
		SLIM_ASSERT(err == SLIM_E_OK);

		TSVGPlayer_GetMessage(player, &msg);
		switch (msg.uBase.fType) {
		case SLIM_SVG_MESSAGE_TYPE_REQUEST_URL:
			if (TFixedString_SVGIsDataScheme(msg.uRequestURL.fURL)) {
				err = iTSVGDecoder_HandleRequestDataURL(iself, &(cls->fContentSourceClass), &msg);
			} else {
				TSVGMessageResponse_SetRequestURL(&resp, msg.uRequestURL.fRequest, slim_nil);
				err = TSVGPlayer_RespondMessage(player, &resp);
			}
			break;
		case SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED:
			TSVGMessageResponse_SetQueryAnimationPaused(&resp, slim_false);
			err = TSVGPlayer_RespondMessage(player, &resp);
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_ANCHOR_ACTIVATED:
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR:
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR:
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_UI_EVENT:
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_PARSED:
		case SLIM_SVG_MESSAGE_TYPE_PAUSE_ANIMATIONS:
		case SLIM_SVG_MESSAGE_TYPE_UNPAUSE_ANIMATIONS:
			break;
		default:
			SLIM_ASSERT(slim_false);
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

static slim_int
iTSVGDecoder_Read(iTSVGDecoder *iself, slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len)
{
	slim_int err;
	TSVGDecoderClass* classe;
	THandleContentSourceClass* cs_class;
	THandleContentSource cs;

	SLIM_ASSERT(0 <= in_whole_len);

	classe = (TSVGDecoderClass*)iself->fBase.fClass;
	cs_class = &(classe->fContentSourceClass);
	
	/* create source and set if not yet */
	if (!iself->fRootSource) {
		cs = HandleContentSource_New(cs_class);
		if (!cs) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}

		/* set initial property to contentsource */

		err = THandleContentSource_SetURLSS(cs, SLIM_T(""), 0);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TContentSource_Delete((TContentSource)cs);
			return SLIM_E_NOMEM;
		}

		THandleContentSource_SetType(cs, SLIM_MIME_IMAGE_SVG);
		THandleContentSource_SetState(cs, SLIM_CONTSRC_STATE_OPENED);
		err = TSVGPlayer_SetRootSource(iself->fSVGPlayer, (TContentSource)cs);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TContentSource_Delete((TContentSource)cs);
			return err;
		}

		iself->fRootSource = cs;
	}

	err = THandleContentSource_Update(iself->fRootSource, in_buf, in_cur_len);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = THandleContentSource_SetGuessedCharset(iself->fRootSource);
	if (SLIM_E_OK == err) {
		THandleContentSource_SetState(iself->fRootSource, SLIM_CONTSRC_STATE_EXPANDING);
	}

	if (in_cur_len == in_whole_len) {
		THandleContentSource_SetState(iself->fRootSource, SLIM_CONTSRC_STATE_DONE);
	}

	return SLIM_E_OK;
}

static slim_int
TWWWImage_SVGSetup(TWWWImage self, slim_int in_width, slim_int in_height)
{
	slim_bool ok;
	iTWWWImage* iself;

	iself = TWWWImage_Lock(self);
	iself->fLoops = 1;
	TWWWImage_Unlock(self);

	ok = TWWWImage_AppendFirstFrame(self, SLIM_WWWIMAGE_SRC_ARGB32, in_width, in_height);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}


static slim_int
iTSVGDecoder_Start(iTSVGDecoder *iself, TWWWImage in_image, slim_int in_width, slim_int in_height)
{
	TSVGDecoderClass* classe;
	TSVGPlayer* player;
	slim_int err;

	player = iself->fSVGPlayer;
	classe = (TSVGDecoderClass*)iself->fBase.fClass;
	TSVGPlayer_SetTextDrawContext(player, classe->fTextDrawContext);
	err = TSVGPlayer_SetWindowSize(player, in_width, in_height, slim_false);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	err = TWWWImage_SVGSetup(in_image, in_width, in_height);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
iTSVGDecoder_PlayerProgress(iTSVGDecoder *iself)
{
	slim_int err;
	TSVGPlayer* player;
	slim_int time;

	player = iself->fSVGPlayer;

	/* we should consume all messages before Progress() */
	if (TSVGPlayer_HasMessage(player)) {
		err = iTSVGDecoder_ProcessMessage(iself);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
	}

	err = TSVGPlayer_SnapshotTime(player, &time);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	if (SLIM_E_OK == err && time > 0) {
		err = TSVGPlayer_SetCurrentDocTime(player, time);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	}

	err = TSVGPlayer_Progress(player);
	if (SLIM_E_OK == err && TSVGPlayer_HasMessage(player)) {
		err = SLIM_E_WOULDBLOCK; /* need more PlayerProgress() */
	}

	/* TODO: care other wouldblock cases */

	return err;
}

static slim_int
iTSVGDecoder_PlayerPrepareRendering(iTSVGDecoder *iself, TWWWImage in_image)
{
	slim_int err;
	TRect rect;
	TWWWPixelMap* frame;

	err = TSVGPlayer_PrepareRendering(iself->fSVGPlayer);
	if (SLIM_E_OK == err) {
		/*
		 * clear whole pixelmap :
		 * we do not need to refer inval region because
		 * we render only once anyway.
		 */
		frame = TWWWImage_LockPixelMap(in_image, 0);
		TRect_SetXYWH(&rect, 0, 0, frame->fWidth, frame->fHeight);
		TWWWPixelMap_FillRect(frame, &rect, SLIM_COLOR_WHITE);
		TWWWImage_UnlockPixelMap(in_image, 0);
	}

	return err;
}

static slim_int
iTSVGDecoder_PlayerRender(iTSVGDecoder *iself, TWWWImage in_image)
{
	slim_int err;
	TWWWPixelMap* frame;
	TRect rect, dirty;

	frame = TWWWImage_LockPixelMap(in_image, 0);
	TRect_SetXYWH(&rect, 0, 0, frame->fWidth, frame->fHeight);
	err = TSVGPlayer_Render(iself->fSVGPlayer, frame, &rect, &dirty);
	if (SLIM_E_OK == err) {
		/* mark rendered */
		frame->fDelayTime = -1;
		frame->fValidLines = frame->fHeight;
		frame->fDirtyLineStart = 0;
		frame->fDirtyLines = frame->fHeight;
		frame->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	}
	TWWWImage_UnlockPixelMap(in_image, 0);

	return err;
}

static slim_int
TSVGDecoder_Progress(TImageDecoder self, TWWWImage in_image, slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height)
{
	iTSVGDecoder *iself;
	slim_int poll, err;
	slim_int width, height;

	err = SLIM_E_OK;
	poll = SLIM_POLL_CONTINUE;
	iself = TSVGDecoder_Lock(self);

	width = (0 <= in_output_width) ? in_output_width : SLIM_SVG_DECODER_DEFAULT_WIDTH;
	height = (0 <= in_output_height) ? in_output_height : SLIM_SVG_DECODER_DEFAULT_HEIGHT;

	switch (iself->fState) {
	case SLIM_SVG_DECODER_STATE_READ:
		err = iTSVGDecoder_Read(iself, in_buf, in_cur_len, in_whole_len);
		switch (err) {
		case SLIM_E_OK:
			err = iTSVGDecoder_Start(iself, in_image, width, height);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				iself->fState = SLIM_SVG_DECODER_STATE_ERROR;
				break;
			}

			/* go PROGRESS state after creating content-source */
			iself->fState = SLIM_SVG_DECODER_STATE_PROGRESS;
			break;
		default:
			SLIM_SVG_TRACE();
			iself->fState = SLIM_SVG_DECODER_STATE_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_PROGRESS:
		err = iTSVGDecoder_PlayerProgress(iself);
		switch (err) {
		case SLIM_E_OK:
			iself->fState = SLIM_SVG_DECODER_STATE_PREPARE_RENDERING;
			break;
		case SLIM_E_IOSLEEP:
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			SLIM_SVG_TRACE();
			iself->fState = SLIM_SVG_DECODER_STATE_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_PREPARE_RENDERING:
		err = iTSVGDecoder_PlayerPrepareRendering(iself, in_image);
		switch (err) {
		case SLIM_E_OK:
			iself->fState = SLIM_SVG_DECODER_STATE_RENDER;
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			SLIM_SVG_TRACE();
			iself->fState = SLIM_SVG_DECODER_STATE_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_RENDER:
		err = iTSVGDecoder_PlayerRender(iself, in_image);
		switch (err) {
		case SLIM_E_OK:
			iself->fState = SLIM_SVG_DECODER_STATE_DONE;
			poll = SLIM_DECODER_SIGFRAMEBITS | SLIM_POLL_DONEBIT;
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			SLIM_SVG_TRACE();
			iself->fState = SLIM_SVG_DECODER_STATE_ERROR;
			poll = SLIM_POLL_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_DONE:
		/* once a frame is rendered, decoder does nothing */
		poll = SLIM_DECODER_SIGFRAMEBITS | SLIM_POLL_DONEBIT;
		break;
	case SLIM_SVG_DECODER_STATE_ERROR:
		poll = SLIM_POLL_ERROR;
		break;
	default:
		SLIM_ASSERT(slim_false);
		poll = SLIM_POLL_ERROR;
		break;
	}
	TSVGDecoder_Unlock(self);

	return poll;
}

static slim_int
TSVGDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	/* do nothing ... */
	return SLIM_E_OK;
}

static void
TSVGDecoder_TidyFrame(TImageDecoder self, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* Initialize/Finalize */

SLIM_API slim_int
SVGDecoder_Initialize(TSVGDecoderClass *in_class)
{
	slim_int err;

	slim_memset(in_class, 0, sizeof(TSVGDecoderClass));

	err = SLIM_E_OK;
	in_class->fBase.fGetSizeProc = SVGDecoder_GetSize;
	in_class->fBase.fNewProc = SVGDecoder_New;
	in_class->fBase.fDeleteProc = TSVGDecoder_Delete;
	in_class->fBase.fProgressProc = TSVGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = TSVGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = TSVGDecoder_TidyFrame;

	err = HandleContentSource_Initialize(&(in_class->fContentSourceClass));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_contentsource;
	}

	in_class->fSVGPlayerClass = SVGPlayer_ClassNew();
	if (!in_class->fSVGPlayerClass) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_classnew;
	}

	TEmptyTextDraw_Initialize(&(in_class->fTextDraw));
	SVGPlayer_SetTextDraw(in_class->fSVGPlayerClass, &(in_class->fTextDraw.fBase));

	return SLIM_E_OK;

 err_classnew:
	HandleContentSource_Finalize(&(in_class->fContentSourceClass));
 err_contentsource:
	return err;
}

SLIM_API void
SVGDecoder_Finalize(TSVGDecoderClass *in_class)
{
	SVGPlayer_ClassDelete(in_class->fSVGPlayerClass);
	TEmptyTextDraw_Finalize(&(in_class->fTextDraw));
	HandleContentSource_Finalize(&in_class->fContentSourceClass);
}

/*
 * for test...
 */
TSVGPlayer*
TSVGDecoder_SVGPlayer(TImageDecoder self)
{
	iTSVGDecoder* iself;
	TSVGPlayer* player;

	iself = TSVGDecoder_Lock(self);
	player = iself->fSVGPlayer;
	TSVGDecoder_Unlock(self);

	return player;
}

#endif /* SLIM_CONFIG_USE_SVG */
