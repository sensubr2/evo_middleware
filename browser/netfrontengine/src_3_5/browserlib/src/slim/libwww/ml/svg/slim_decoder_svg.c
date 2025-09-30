/*
	slim_decoder_svg.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/libwww.h>
#include <slim/codec/svg.h>		/* TODO: move this line into slim/libcodec.h */

/* TBrowser */
slim_pix
TBrowser_FindNSPluginClassByContent(TBrowser *self, TContent in_content, slim_pix *out_type_pix)
{
	slim_split_ss type_ss, src_ss;
	slim_pix pix;
	TURLString url;
	
	type_ss.s = MIMEInfo_IDToCS(&self->fMIMEInfoClass, TContent_ContentType(in_content));
	type_ss.len = slim_strlen(type_ss.s);
	url = TContent_URL(in_content);
	if (url) {
		src_ss.s = TURLString_Lock(url);
		src_ss.len = TURLString_Length(url);
		pix = TNSPlugin_FindClass(&self->fNSPlugin, &type_ss, &src_ss, out_type_pix);
		TURLString_Unlock(url);
	} else {
		pix = TNSPlugin_FindClass(&self->fNSPlugin, &type_ss, slim_nil, out_type_pix);
	}
	return pix; 
}

/* TImageDecoder */

#define TImageDecoder_Lock(self) slim_handle_lock((slim_handle) (self))
#define TImageDecoder_Unlock(self) slim_handle_unlock((slim_handle) (self))

void
TImageDecoder_SetUserData(TImageDecoder in_decoder, slim_opaque in_data)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	idecoder->fUserData = in_data;
	TImageDecoder_Unlock(in_decoder);
}

void
TImageDecoder_SetUserData2(TImageDecoder in_decoder, slim_opaque in_data)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	idecoder->fUserData2 = in_data;
	TImageDecoder_Unlock(in_decoder);
}

void
TImageDecoder_SetMakeURLProc(TImageDecoder in_decoder, TImageDecoder_MakeURLProc in_proc)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	idecoder->fMakeURLProc = in_proc;
	TImageDecoder_Unlock(in_decoder);
}

void
TImageDecoder_SetViewportSizeProc(TImageDecoder in_decoder, TImageDecoder_ViewportSizeProc in_proc)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	idecoder->fViewportSizeProc = in_proc;
	TImageDecoder_Unlock(in_decoder);
}

void
TImageDecoder_SetChangeImageSizeProc(TImageDecoder in_decoder, TImageDecoder_ChangeImageSizeProc in_proc)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	idecoder->fChangeImageSizeProc = in_proc;
	TImageDecoder_Unlock(in_decoder);
}

slim_opaque
TImageDecoder_UserData(TImageDecoder in_decoder)
{
	slim_opaque data;
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	data = idecoder->fUserData;
	TImageDecoder_Unlock(in_decoder);
	return data;
}

slim_opaque
TImageDecoder_UserData2(TImageDecoder in_decoder)
{
	slim_opaque data;
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	data = idecoder->fUserData2;
	TImageDecoder_Unlock(in_decoder);
	return data;
}

TFixedString
TImageDecoder_MakeURL(TImageDecoder in_decoder)
{
	iTImageDecoder *idecoder;
	TFixedString url;
	idecoder = TImageDecoder_Lock(in_decoder);
	url = (*idecoder->fMakeURLProc)(in_decoder);
	TImageDecoder_Unlock(in_decoder);
	return url;
}

void
TImageDecoder_ViewportSize(TImageDecoder in_decoder, slim_int *out_width, slim_int *out_height)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	(*idecoder->fViewportSizeProc)(in_decoder, out_width, out_height);
	TImageDecoder_Unlock(in_decoder);
}

void
TImageDecoder_ChangeImageSize(TImageDecoder in_decoder, slim_int in_width, slim_int in_height)
{
	iTImageDecoder *idecoder;
	idecoder = TImageDecoder_Lock(in_decoder);
	(*idecoder->fChangeImageSizeProc)(in_decoder, in_width, in_height);
	TImageDecoder_Unlock(in_decoder);
}

/* TPageDepot */
static TFixedString
TPageDepot_ImageDecoder_MakeURL(TImageDecoder in_decoder)
{
	iTImageDecoder *idecoder;
	TPageDepot *depot;
	TPageInclusion_Image *image_incl;
	slim_pix incl_pix;
	slim_char *s;
	TURLString url;
	TFixedString furl;

	idecoder = TImageDecoder_Lock(in_decoder);
	depot = (TPageDepot *) TImageDecoder_UserData(in_decoder);
	incl_pix = (slim_pix) TImageDecoder_UserData2(in_decoder);

	image_incl = TPageDepot_LockItem(depot, incl_pix);
	url = TContent_URL(image_incl->fBase.fContent);
	s = TURLString_Lock(url);
	furl = FixedString_NewCS(s);
	TURLString_Unlock(url);
	TImageDecoder_Unlock(in_decoder);
	return furl;
}

static void
TPageDepot_ImageDecoder_ViewportSize(TImageDecoder in_decoder, slim_int *out_width, slim_int *out_height)
{
	iTImageDecoder *idecoder;
	TPageDepot *depot;
	TPageLayout *layout;

	idecoder = TImageDecoder_Lock(in_decoder);
	depot = (TPageDepot *) TImageDecoder_UserData(in_decoder);
	layout = &depot->fPane->fPageLayout;
	*out_width = TPageLayout_ViewPortWidth(layout);
	*out_height = TPageLayout_ViewPortHeight(layout);
	TImageDecoder_Unlock(in_decoder);
}

static void
TPageDepot_ImageDecoder_ChangeImageSize(TImageDecoder in_decoder, slim_int in_width, slim_int in_height)
{
	iTImageDecoder *idecoder;
	TPageDepot *depot;
	TPageInclusion_Image *image_incl;
	slim_pix incl_pix;

	idecoder = TImageDecoder_Lock(in_decoder);
	depot = (TPageDepot *) TImageDecoder_UserData(in_decoder);
	incl_pix = (slim_pix) TImageDecoder_UserData2(in_decoder);

	image_incl = TPageDepot_LockItem(depot, incl_pix);
	image_incl->fWidth = in_width;
	image_incl->fHeight = in_height;
	image_incl->fLogicalWidth = in_width;
	image_incl->fLogicalHeight = in_height;
	TPageDepot_UnlockItem(depot, incl_pix);

	TImageDecoder_Unlock(in_decoder);
}

void
TPageDepot_ImageDecoder_SetUserData(TImageDecoder in_decoder, TPageDepot *in_depot, slim_pix in_pix)
{
	TImageDecoder_SetUserData(in_decoder, (slim_opaque) in_depot);
	TImageDecoder_SetUserData2(in_decoder, (slim_opaque) in_pix);
	TImageDecoder_SetMakeURLProc(in_decoder, TPageDepot_ImageDecoder_MakeURL);
	TImageDecoder_SetViewportSizeProc(in_decoder, TPageDepot_ImageDecoder_ViewportSize);
	TImageDecoder_SetChangeImageSizeProc(in_decoder, TPageDepot_ImageDecoder_ChangeImageSize);
}


#ifdef SLIM_CONFIG_USE_SVG

#define SLIM_SVG_DECODER_DP(in_arg) SLIM_DP(in_arg)

/* ImageDecoder interfaces */

static slim_int
SVGDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
				   slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	SLIM_SVG_DECODER_DP(("SVGDecoder_GetSize: in_cur_len:%d in_whole_len:%d in_output_width:%d in_output_height:%d",
						 in_cur_len, in_whole_len, in_output_width, in_output_height));

	*out_width = 100;
	*out_height = 100;

	return SLIM_POLL_DONE;
}

static TImageDecoder
SVGDecoder_New(void *in_class)
{
	TImageDecoder decoder;
	TSVGDecoder *self;
	TSVGPlayer *player;
	TSVGDecoderClass *cls = in_class;

	SLIM_SVG_DECODER_DP(("SVGDecoder_New"));

	decoder = (TImageDecoder) slim_handle_alloc(sizeof(TSVGDecoder));
	if (!decoder)
		goto err_exit;

	player = SVGPlayer_New(cls->fSVGPlayerClass);
	if (!player)
		goto err_exit_1;

	self = TImageDecoder_Lock(decoder);
	self->fBase.fClass = in_class;
	self->fState = SLIM_SVG_DECODER_STATE_READ;
	self->fSVGPlayer = player;
	TImageDecoder_Unlock(decoder);
	return decoder;
	
 err_exit_1:
	slim_handle_free((slim_handle) decoder);
 err_exit:
	return slim_nil;
}

static void
TSVGDecoder_Delete(TImageDecoder in_decoder)
{
	TSVGDecoder *self;
	SLIM_SVG_DECODER_DP(("TSVGDecoder_Delete"));
	self = TImageDecoder_Lock(in_decoder);
	TSVGPlayer_Delete(self->fSVGPlayer);
	TImageDecoder_Unlock(in_decoder);
	slim_handle_free((slim_handle) in_decoder);
}

slim_int
TSVGDecoder_ProcessMessage(TSVGDecoder *self)
{
	TSVGPlayer *player = self->fSVGPlayer;
	TSVGDecoderClass *cls = (TSVGDecoderClass *) self->fBase.fClass;
	slim_int err = SLIM_E_OK;
	TSVGMessageResponse resp;

	while (TSVGPlayer_HasMessage(player)) {
		TSVGMessageItem msg;

		TSVGPlayer_GetMessage(player, &msg);
		switch (msg.uBase.fType) {
		case SLIM_SVG_MESSAGE_TYPE_REQUEST_URL: {
			TNFSVGContentSource src;
			src = NFSVGContentSource_NewMessage(&cls->fNFSVGContentSourceClass,
												self->fSVGPlayer, &msg.uRequestURL);
			if (src) {
				TSVGMessageResponse_SetRequestURL(&resp, msg.uRequestURL.fRequest, (TContentSource)src);
				err = TSVGPlayer_RespondMessage(self, &resp);
			} else {
				TSVGMessageResponse_SetRequestURL(&resp, msg.uRequestURL.fRequest, slim_nil);
				err = TSVGPlayer_RespondMessage(player, &resp);
			}
		} break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_ANCHOR_ACTIVATED:
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR:
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR:
			break;
		case SLIM_SVG_MESSAGE_TYPE_NOTIFY_UI_EVENT:
			break;
		default:
			SLIM_DP(("Unknown msg.fType : %d", msg.uBase.fType));
			break;
		}
		TSVGPlayer_TidyMessage(player, &msg);
		if (SLIM_E_OK != err)
			break;
	}
	return err;
}

static slim_int
TSVGDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
					 slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
					 slim_int in_output_width, slim_int in_output_height)
{
	TSVGDecoderClass *cls;
	TSVGDecoder *self;
	slim_int poll = SLIM_POLL_CONTINUE;
	iTWWWImage *image;
	TWWWPixelMap *pixmap;
	TRect rect;
	slim_bool ok;
	slim_int err = SLIM_E_OK;
	TSVGPlayer *player;

	SLIM_SVG_DECODER_DP(("SVGDecoder_Progress: in_cur_len:%d in_whole_len:%d in_output_width:%d in_output_height:%d",
						 in_cur_len, in_whole_len, in_output_width, in_output_height));

	self = TImageDecoder_Lock(in_decoder);
	cls = (TSVGDecoderClass *) self->fBase.fClass;
	player = self->fSVGPlayer;

	switch (self->fState) {
	case SLIM_SVG_DECODER_STATE_READ: {
		THandleContentSource src;
		iTHandleContentSource *ihcs;
		slim_char *s;
		if (in_cur_len != in_whole_len)
			break;
		src = HandleContentSource_New(&cls->fHCntSrcClass);
		if (!src)
			goto read_err_exit;

		ihcs = THandleContentSource_Lock(src);
		ok = slim_vhandle_realloc(ihcs->fContent, in_whole_len);
		THandleContentSource_Unlock(src);
		if (!ok)
			goto read_err_exit_1;

		ihcs = THandleContentSource_Lock(src);
		SLIM_ASSERT(slim_vhandle_size(ihcs->fContent) >= in_whole_len);
		s = slim_vhandle_lock(ihcs->fContent);
		slim_memcpy(s, in_buf, in_whole_len);
		slim_vhandle_unlock(ihcs->fContent);
		ihcs->fLen = in_whole_len;
		ihcs->fMimeType = SLIM_MIME_IMAGE_SVG;
		ihcs->fCharset = SLIM_CHARSET_UTF_8;
		ihcs->fURL = TImageDecoder_MakeURL(in_decoder);
		ihcs->fState = SLIM_CONTSRC_STATE_DONE;
		THandleContentSource_Unlock(src);

		err = TSVGPlayer_SetRootSource(self->fSVGPlayer, (TContentSource) src);
		if (SLIM_E_OK != err)
			goto read_err_exit_1;
			
		self->fState = SLIM_SVG_DECODER_STATE_READY;
		break;

	read_err_exit_1:
		TContentSource_Delete((TContentSource) src);
	read_err_exit:
		self->fState = SLIM_SVG_DECODER_STATE_ERROR;
		poll = SLIM_POLL_ERROR;
	} break;
	case SLIM_SVG_DECODER_STATE_READY: {
		slim_int w, h;
		TSVGPlayer_SetTextDC(player, 0); /* TODO: set */
		TImageDecoder_ViewportSize(in_decoder, &w, &h);
		TImageDecoder_ChangeImageSize(in_decoder, w, h);
		TSVGPlayer_SetWindowSize(player, w, h, slim_false);
		ok = TWWWImage_AppendFirstFrame(in_image, SLIM_WWWIMAGE_SRC_ARGB32, w, h);
		if (!ok) {
			self->fState = SLIM_SVG_DECODER_STATE_ERROR;
			poll = SLIM_POLL_ERROR;
			break;
		}
		self->fState = SLIM_SVG_DECODER_STATE_MESSAGE;
	} break;
	case SLIM_SVG_DECODER_STATE_MESSAGE:
		err = TSVGDecoder_ProcessMessage(self);
		switch (err) {
		case SLIM_E_OK:
			self->fState = SLIM_SVG_DECODER_STATE_PROGRESS;
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			self->fState = SLIM_SVG_DECODER_STATE_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_PROGRESS:
		err = TSVGPlayer_Progress(player);
		switch (err) {
		case SLIM_E_OK:
			if (TSVGPlayer_HasMessage(player))
				self->fState = SLIM_SVG_DECODER_STATE_MESSAGE;
			else
				self->fState = SLIM_SVG_DECODER_STATE_VALIDATE;
			break;
		case SLIM_E_IOSLEEP:
			self->fState = SLIM_SVG_DECODER_STATE_MESSAGE;
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			self->fState = SLIM_SVG_DECODER_STATE_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_VALIDATE:
		err = TSVGPlayer_Validate(player);
		switch (err) {
		case SLIM_E_OK:
			self->fState = SLIM_SVG_DECODER_STATE_CLEAR;
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			self->fState = SLIM_SVG_DECODER_STATE_ERROR;
			break;
		}
		break;
	case SLIM_SVG_DECODER_STATE_CLEAR:
		image = TWWWImage_Lock(in_image);
		image->fLoops = 1;

		pixmap = TWWWImage_LockPixelMap(in_image, 0);
		TRect_SetXYWH(&rect, 0, 0, image->fWidth, image->fHeight);
		TWWWPixelMap_FillRect(pixmap, &rect, SLIM_COLOR_WHITE);
		TWWWImage_UnlockPixelMap(in_image, 0);
		TWWWImage_Unlock(in_image);
		self->fState = SLIM_SVG_DECODER_STATE_RENDER;
		break;
	case SLIM_SVG_DECODER_STATE_RENDER: {
		TRect dirty;

		image = TWWWImage_Lock(in_image);
		TRect_SetXYWH(&rect, 0, 0, image->fWidth, image->fHeight);
		pixmap = TWWWImage_LockPixelMap(in_image, 0);
		err = TSVGPlayer_Render(player, pixmap, &rect, &dirty);
		if (SLIM_E_OK == err) {
			pixmap->fDelayTime = -1;
			pixmap->fValidLines = image->fHeight;
			pixmap->fDirtyLineStart = 0;
			pixmap->fDirtyLines = image->fHeight;
			pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
		}
		TWWWImage_UnlockPixelMap(in_image, 0);
		TWWWImage_Unlock(in_image);

		switch (err) {
		case SLIM_E_OK:
			self->fState = SLIM_SVG_DECODER_STATE_READY;
			poll = SLIM_DECODER_SIGFRAMEBITS | SLIM_POLL_DONEBIT;
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			self->fState = SLIM_SVG_DECODER_STATE_ERROR;
			poll = SLIM_POLL_ERROR;
			break;
		}
	} break;
	case SLIM_SVG_DECODER_STATE_ERROR:
		poll = SLIM_POLL_ERROR;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TImageDecoder_Unlock(in_decoder);
	return poll;
}

static slim_int
TSVGDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	SLIM_SVG_DECODER_DP(("TSVGDecoder_SetClipRect: in_clip_rect:%d %d %d %d",
						 in_clip_rect->fX, in_clip_rect->fY, in_clip_rect->fWidth, in_clip_rect->fHeight));
	return SLIM_E_GENERIC;
}

static void
TSVGDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	SLIM_SVG_DECODER_DP(("TSVGDecoder_TidyFrame: in_frame:%d", in_frame));
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* Initialize/Finalize */

SLIM_API slim_int
SVGDecoder_Initialize(TSVGDecoderClass *in_class, TContentClass *in_content_cls)
{
	slim_int err = SLIM_E_OK;
	in_class->fBase.fGetSizeProc = SVGDecoder_GetSize;
	in_class->fBase.fNewProc = SVGDecoder_New;
	in_class->fBase.fDeleteProc = TSVGDecoder_Delete;
	in_class->fBase.fProgressProc = TSVGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = TSVGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = TSVGDecoder_TidyFrame;
	in_class->fSVGPlayerClass = SVGPlayer_ClassNew();
	if (!in_class->fSVGPlayerClass) {
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	if (!NFSVGContentSource_Initialize(&in_class->fNFSVGContentSourceClass, in_content_cls)) {
		err = SLIM_E_NOMEM;
		goto err_exit_1;
	}
	SVGPlayer_SetContentSourceClass(in_class->fSVGPlayerClass, (TContentSourceClass *)&in_class->fNFSVGContentSourceClass);	

	err = HandleContentSource_Initialize(&in_class->fHCntSrcClass);
	if (SLIM_E_OK != err)
		goto err_exit_2;
		
	return err;

 err_exit_2:
	NFSVGContentSource_Finalize(&in_class->fNFSVGContentSourceClass);
 err_exit_1:
	SVGPlayer_ClassDelete(in_class->fSVGPlayerClass);
 err_exit:
	return err;
}

SLIM_API void
SVGDecoder_Finalize(TSVGDecoderClass *in_class)
{
	HandleContentSource_Finalize(&in_class->fHCntSrcClass);
	NFSVGContentSource_Finalize(&in_class->fNFSVGContentSourceClass);
	SVGPlayer_ClassDelete(in_class->fSVGPlayerClass);
}

#endif /* SLIM_CONFIG_USE_SVG */
