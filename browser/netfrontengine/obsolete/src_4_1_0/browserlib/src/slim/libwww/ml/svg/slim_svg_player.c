/*
	slim_svg_player.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/www/ml/svg/svgplyr.h>
#include <slim/private/www/ml/svg/svgplyr.h>
#include <slim/private/www/ml/svg/svgimake.h>
#include <slim/private/www/ml/svg/svgdom.h>

#ifdef  SLIM_CONFIG_USE_SVG

slim_bool
SVGPlayer_Activate(TSVGPlayerClass* in_cls)
{
	slim_bool ret;

	SLIM_ASSERT(!in_cls->fActivated);

	ret = TMemQuota_Initialize(&(in_cls->fInstances), sizeof(TSVGPlayer), in_cls->fPref.fPref.fPlayerLimit);
	if (!ret) {
		return slim_false;
	}

	/*
	 * activate initialize internal classes with lazy manner.
	 * because the pref and external classes are given 
	 * after player-class initialization,
	 * and these internal classes require them for its setup.
	 */

	/* initialize depot class */
	ret = SVGResourceDepot_Initialize(&(in_cls->fDepotClass));
	if (!ret) {
		TMemQuota_Finalize(&(in_cls->fInstances));
		return slim_false;
	}

	in_cls->fDepotClass.fXMLReaderClass = in_cls->fXMLReaderClass;
	in_cls->fDepotClass.fImageDecoderClassPool = &(in_cls->fImageDecoderClasses);
	SVGResourceDepot_SetPref(&(in_cls->fDepotClass), &(in_cls->fPref));
	PageOutline_MarkupInitialize(&(in_cls->fPageOutlineClass));
	in_cls->fPageOutlineClass.fTabWidth = 1; /* replace tab with one ws */
	SVGDocument_Initialize(&(in_cls->fDepotClass.fDocumentClass), &(in_cls->fPageOutlineClass));
	SVGDocument_SetPref(&(in_cls->fDepotClass.fDocumentClass), &(in_cls->fPref));
	SVGImage_Initialize(&in_cls->fDepotClass.fImageClass, in_cls->fImageClass);

	/* initialize imake class */
	ret = SVGImageMaker_Initialize(&(in_cls->fMakerClass));
	if (!ret) {
		SVGResourceDepot_Finalize(&(in_cls->fDepotClass));
		TMemQuota_Finalize(&(in_cls->fInstances));
		return slim_false;
	}

	SVGImageMaker_SetPref(&(in_cls->fMakerClass), &(in_cls->fPref));
	SVGImageMaker_SetPixelMapClasses(&(in_cls->fMakerClass), in_cls->fPixelMapClassPool);
	SVGImageMaker_SetTextDraw(&(in_cls->fMakerClass), in_cls->fTextDraw);

	in_cls->fActivated = slim_true;

	return slim_true;
}

static void
SVGPlayer_Deactivate(TSVGPlayerClass* in_cls)
{
	SVGImageMaker_Finalize(&(in_cls->fMakerClass));
	SVGResourceDepot_Finalize(&(in_cls->fDepotClass));
	PageOutline_Finalize(&(in_cls->fPageOutlineClass));
	TMemQuota_Finalize(&(in_cls->fInstances));
}

SLIM_API TSVGPlayerClass *
SVGPlayer_ClassNew(void)
{
	TSVGPlayerClass* cls;

	cls = slim_memory_zeroalloc(sizeof(TSVGPlayerClass));
	if (!cls) {
		return slim_nil;
	}

	cls->fActivated = slim_false;
	TSVGPrefSet_Initialize(&(cls->fPref));
	ImageDecoder_PoolInitialize(&(cls->fImageDecoderClasses));

	return cls;
}

SLIM_API void
SVGPlayer_ClassDelete(TSVGPlayerClass* in_cls)
{

	if (SVGPlayer_IsActivated(in_cls)) {
		SVGPlayer_Deactivate(in_cls);
	}

	TSVGPrefSet_Finalize(&(in_cls->fPref));
	ImageDecoder_PoolFinalize(&(in_cls->fImageDecoderClasses));
	slim_memory_free((slim_handle)in_cls);
}

SLIM_API slim_bool
SVGPlayer_HasQuota(TSVGPlayerClass* in_cls)
{
	return TMemQuota_HasRoom(&(in_cls->fInstances));
}

SLIM_API slim_int
SVGPlayer_Instances(TSVGPlayerClass* in_cls)
{
	return TMemQuota_Items(&(in_cls->fInstances));
}

SLIM_API void
SVGPlayer_SetPrefSet(TSVGPlayerClass *in_cls, TSVGPrefSet *in_pref)
{
	SLIM_ASSERT(!SVGPlayer_IsActivated(in_cls));
	in_cls->fPref = *in_pref;
}

SLIM_API void
SVGPlayer_PrefSet(TSVGPlayerClass *in_cls, TSVGPrefSet *out_pref)
{
	slim_memcpy(out_pref, &(in_cls->fPref), sizeof(TSVGPrefSet));
}

SLIM_API void
SVGPlayer_SetXMLReaderClass(TSVGPlayerClass* in_cls, TTextXMLReaderClass* in_cls_given)
{
	in_cls->fXMLReaderClass = in_cls_given;
}

SLIM_API void
SVGPlayer_SetTextDraw(TSVGPlayerClass* in_cls, TSVGTextDraw* in_draw)
{
	in_cls->fTextDraw = in_draw;
}

SLIM_API void
SVGPlayer_SetWWWImageClass(TSVGPlayerClass* in_cls, TWWWImageClass *in_www_image_class)
{
	in_cls->fImageClass = in_www_image_class;
}

SLIM_API void
SVGPlayer_SetWWWPixelMapClassPool(TSVGPlayerClass* in_cls, TWWWPixelMapClassPool* in_pool)
{
	in_cls->fPixelMapClassPool = in_pool;
}

SLIM_API slim_bool
SVGPlayer_RegisterImageDecoderClass(TSVGPlayerClass* in_cls, slim_int in_content_type, TImageDecoderClass *in_decoder_class)
{
	/* TODO: fix */
	slim_int err;
	err = ImageDecoder_PoolRegisterClass(&in_cls->fImageDecoderClasses, in_content_type, in_decoder_class);
	if (SLIM_E_OK != err)
		return slim_false;

	return slim_true;
}

static slim_bool
TSVGPlayer_Init(TSVGPlayer* self, TSVGPlayerClass* in_cls)
{
	slim_bool ret;

	self->fClass = in_cls;

	ret = TTree_Initialize(&(self->fAllocator));
	if (!ret) {
		return slim_false;
	}

	ret = TMessageQueue_Initialize((TMessageQueueClass*)&cSlim_SVGMessageQueueClass, &(self->fMessageQueue), &(self->fAllocator));
	if (!ret) {
		TTree_Finalize(&(self->fAllocator));
		return slim_false;
	}

	ret = TSVGResourceDepot_Initialize(&(in_cls->fDepotClass), &(self->fDepot), &(self->fAllocator), &(self->fMessageQueue));
	if (!ret) {
		TMessageQueue_Finalize(&(self->fMessageQueue));
		TTree_Finalize(&(self->fAllocator));
		return slim_false;
	}

	ret = TSVGImageMaker_Initialize(&(in_cls->fMakerClass), &(self->fMaker), &(self->fMessageQueue), &(self->fAllocator));
	if (!ret) {
		TSVGResourceDepot_Finalize(&(self->fDepot));
		TMessageQueue_Finalize(&(self->fMessageQueue));
		TTree_Finalize(&(self->fAllocator));
		return slim_false;
	}

	return slim_true;
}

static void
TSVGPlayer_Tidy(TSVGPlayer* self)
{
	TSVGImageMaker_Finalize(&(self->fMaker));
	TSVGResourceDepot_Finalize(&(self->fDepot));	
	TMessageQueue_Finalize(&(self->fMessageQueue));
	TTree_Finalize(&(self->fAllocator));
}


SLIM_API TSVGPlayer*
SVGPlayer_New(TSVGPlayerClass* in_cls)
{
	slim_bool ret;
	TSVGPlayer *self;

	if (!SVGPlayer_IsActivated(in_cls)) {
		ret = SVGPlayer_Activate(in_cls);
		if (!ret) {
			SLIM_SVG_TRACE();
			return slim_nil;
		}
	}

	SLIM_ASSERT(SVGPlayer_IsActivated(in_cls));

	self = (TSVGPlayer*)TMemQuota_Allocate(&(in_cls->fInstances));
	if (!self) {
		return slim_nil;
	}

	ret = TSVGPlayer_Init(self, in_cls);

	if (!ret) {
		TMemQuota_Free(&(in_cls->fInstances), self);
		return slim_nil;
	}

	return self;
}

SLIM_API void
TSVGPlayer_Delete(TSVGPlayer *self)
{
	TSVGPlayer_Tidy(self);
	TMemQuota_Free(&(self->fClass->fInstances), self);
}

SLIM_API void
TSVGPlayer_SetTextDrawContext(TSVGPlayer *self, TSVGTextDrawContext in_dc)
{
	TSVGImageMaker_SetTextDC(&(self->fMaker), in_dc);
}

static slim_int
SVGPlayer_NotifyDepotToMaker(TSVGResourceDepot* in_depot, TSVGImageMaker* in_maker)
{
	slim_int err;
	TMessageQueue* queue;

	err   = SLIM_E_OK;
	queue = TSVGResourceDepot_NotifyList(in_depot);

	while (SLIM_SVG_IS_E_SAFE(err) && TMessageQueue_HasMessage(queue)) {
		slim_bool bret;
		TDepotNotifyItem item;
		TSVGDocument* doc;
		TSVGImage* image;
		TRequestURLContext ctx;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
		slim_memset(&item, 0, sizeof(TDepotNotifyItem));
#endif

		TMessageQueue_Get(queue, &(item.fBase));
		switch (item.fBase.fType) {
		case SLIM_SVG_DEPOT_NOTIFY_DOCUMENT_CREATED:
			doc = TSVGResourceDepot_Document(in_depot, item.fItem);
			ctx = TSVGResourceDepot_Context(in_depot, item.fItem);
			if (ctx) {
				err = TSVGImageMaker_AppendDocument(in_maker, ctx, doc);
			} else {
				bret = TSVGImageMaker_AppendRootDocument(in_maker, doc);
				err = bret ? SLIM_E_OK : SLIM_E_NOMEM;
			}
			break;
		case SLIM_SVG_DEPOT_NOTIFY_IMAGE_DECODED:
			image = TSVGResourceDepot_Image(in_depot, item.fItem);
			ctx = TSVGResourceDepot_Context(in_depot, item.fItem);
			err = TSVGImageMaker_AppendImage(in_maker, ctx, image);
			break;
		case SLIM_SVG_DEPOT_NOTIFY_INVALID_SOURCE:
			ctx = TSVGResourceDepot_Context(in_depot, item.fItem);
			if (ctx) {
				/* if ctx is nil, that is root source. 
				 * so need no notification 
				 */
				err = TSVGImageMaker_SetRequestInvalid(in_maker, ctx);
			}
			break;
		case SLIM_SVG_DEPOT_NOTIFY_REQUEST_DONE:
			TSVGImageMaker_NotifyRespondRequest(in_maker);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TMessageQueue_TidyItem(&(in_depot->fNotifyList), &(item.fBase));
	}

	return err;
}

SLIM_API slim_int
TSVGPlayer_Progress(TSVGPlayer* self)
{
	slim_int lerr, err = SLIM_E_OK;

	lerr = TSVGResourceDepot_Progress(&(self->fDepot));
	err = slim_svg_compute_ret(err, lerr);
	if (!SLIM_SVG_IS_E_SAFE(lerr)) {
		return err;
	} 

	lerr = SVGPlayer_NotifyDepotToMaker(&(self->fDepot), &(self->fMaker));
	err = slim_svg_compute_ret(err, lerr);
	if (!SLIM_SVG_IS_E_SAFE(lerr)) {
		return err;
	} 

	lerr = TSVGImageMaker_Progress(&(self->fMaker));
	err = slim_svg_compute_ret(err, lerr);
	if (!SLIM_SVG_IS_E_SAFE(lerr)) {
		return err;
	} 

	if (TSVGImageMaker_ShouldAnimationExpired(&(self->fMaker))) {
		err = SLIM_E_WOULDBLOCK;
	}

	return err;
}

SLIM_API slim_int
TSVGPlayer_SleepTime(TSVGPlayer *self)
{
	slim_int sleep;
	sleep = TSVGImageMaker_SleepTime(&(self->fMaker));
	sleep = SLIM_MIN(sleep, TSVGResourceDepot_SleepTime(&self->fDepot));
	return sleep;
}

/**
 *
 * viewport related properties from outermost <svg> element on the root doc.
 *
 * @param out_fill slim_true if solid color is specified on viewport-fill. slim_false otherwise (including "none")
 * @param out_color viewport-fill value if it is solid color. valid only out_transparent is slim?_true
 * @param out_opacity opacity. it is normalized beween 0 to 255. valid only out_transparent is slim?_true
 */
SLIM_API void
TSVGPlayer_ViewportProperties(TSVGPlayer* self, slim_bool* out_fill, TColor* out_color, slim_int* out_opacity)
{
	TSVGDocument* doc;
	slim_int err;
	slim_pix root_incl;
	slim_bool given;

	err = SLIM_E_NOTFOUND;
	root_incl = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (root_incl) {
		doc = TSVGResourceDepot_Document(&(self->fDepot), root_incl);
		err = TSVGDocument_ViewportFill_Attr(doc, out_fill, out_color, &given);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto finish_read;
		}
		if (!given) {
			err = TSVGDocument_ViewportFill_StyleProp(doc, out_fill, out_color);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto finish_read;
			}
		}
		err = TSVGDocument_ViewportFillOpacity_Attr(doc, out_opacity, &given);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto finish_read;
		}
		if (!given) {
			err = TSVGDocument_ViewportFillOpacity_StyleProp(doc, out_opacity);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto finish_read;
			}
		}
	}

 finish_read:
	if (SLIM_E_OK != err) {
		*out_fill  = slim_false;
		*out_color = SLIM_COLOR_TRANSPARENT; /* for safe */
		*out_opacity = SLIM_SVG_OPACITY_OPAQUE;
	}

}

SLIM_API void
TSVGPlayer_SetTime(TSVGPlayer *self, slim_int in_time)
{
	TSVGImageMaker_SetCurrentTick(&(self->fMaker), in_time);
	TSVGResourceDepot_SetCurrentTick(&self->fDepot, in_time);
}

SLIM_API slim_bool
TSVGPlayer_IsRendering(TSVGPlayer *self)
{
	return TSVGImageMaker_IsInLockedState(&(self->fMaker));
}

slim_bool
TSVGPlayer_IsProgressRequired(TSVGPlayer *self)
{
	/* optional api : we have task(s) that can be processed in current time */
	return TSVGImageMaker_IsProgressRequired(&(self->fMaker));
}

/*
 * set in_specified true when "psotion-specified" conditions are met.
 * see:
 * http://www.w3.org/TR/SVG11/coords.html#ViewportSpace
 */
SLIM_API slim_int
TSVGPlayer_SetWindowSize(TSVGPlayer *self, slim_int in_width, slim_int in_height, slim_bool in_specified)
{
	slim_pix pix;
	TSVGDocument *doc;
	slim_int err;

	err = TSVGImageMaker_SetWindowSize(&(self->fMaker), in_width, in_height, in_specified);
	pix = TSVGResourceDepot_RootDocument(&self->fDepot);

	if (in_specified && pix) {
		doc = TSVGResourceDepot_Document(&self->fDepot, pix);
		TSVGImageMaker_ApplyWindowSize(&(self->fMaker), doc);
	}

	return err;
}

SLIM_API slim_int
TSVGPlayer_ImageSize(TSVGPlayer *self, slim_int *out_width, slim_bool *out_is_width_percent, slim_int *out_height, slim_bool *out_is_height_percent)
{
	slim_pix pix;
	TSVGDocument *doc;
	slim_int err;
	TFXPQuantity width, height;
	slim_fxp fxp;

	pix = TSVGResourceDepot_RootDocument(&self->fDepot);
	if (slim_pix_nil == pix)
		return SLIM_E_NOTFOUND;
	doc = TSVGResourceDepot_Document(&self->fDepot, pix);
	err = TSVGDocument_ImageSize(doc, &width, &height);

	if (SLIM_E_OK != err)
		return err;

	*out_is_width_percent = TFXPQuantity_IsPercent(&width);
	TFXPQuantity_Resolve(&width, &fxp);
	*out_width = SLIM_FXP_INT(fxp);
	*out_is_height_percent = TFXPQuantity_IsPercent(&height);
	TFXPQuantity_Resolve(&height, &fxp);
	*out_height = SLIM_FXP_INT(fxp);

	return err;
}


/* user operation */
SLIM_API slim_bool
TSVGPlayer_IsViewControllable(TSVGPlayer *self)
{
	slim_pix pix;
	TSVGDocument *doc;
	slim_int zap = SLIM_SVG_ZOOMANDPAN_UNKNOWN;
	pix = TSVGResourceDepot_RootDocument(&self->fDepot);
	if (slim_pix_nil != pix) {
		doc = TSVGResourceDepot_Document(&self->fDepot, pix);
		zap = TSVGDocument_ZoomAndPan(doc);
	}
	return SLIM_SVG_ZOOMANDPAN_MAGNIFY == zap;
}

SLIM_API slim_int
TSVGPlayer_ViewTranslate(TSVGPlayer *self, slim_int in_dx, slim_int in_dy)
{
	return TSVGImageMaker_Scroll(&(self->fMaker), in_dx, in_dy);
}

SLIM_API void
TSVGPlayer_ViewRotate(TSVGPlayer *self, slim_int in_deg, slim_int in_x, slim_int in_y)
{
	TSVGImageMaker_Rotate(&(self->fMaker), in_deg, in_x, in_y);
}


SLIM_API slim_int
TSVGPlayer_ViewScale(TSVGPlayer *self, slim_int in_scale, slim_int in_x, slim_int in_y)
{
	return TSVGImageMaker_Scale(&(self->fMaker), in_scale, in_x, in_y);
}

SLIM_API void
TSVGPlayer_ViewIdentity(TSVGPlayer *self)
{
	TSVGImageMaker_ResetView(&(self->fMaker));
}

void
TSVGPlayer_ViewSetTransform(TSVGPlayer *self, TFXPTransform* in_tm)
{
	TSVGImageMaker_SetUserTransform(&(self->fMaker), in_tm);
}

void
TSVGPlayer_ViewSetTransformFXPH(TSVGPlayer *self, slim_fxp_h in_m00, slim_fxp_h in_m01, slim_fxp_h in_m02, slim_fxp_h in_m10, slim_fxp_h in_m11, slim_fxp_h in_m12)
{
	TFXPTransform tm;

	TFXPTransform_Set(&tm, 0, 0, in_m00);
	TFXPTransform_Set(&tm, 0, 1, in_m01);
	TFXPTransform_Set(&tm, 0, 2, in_m02);
	TFXPTransform_Set(&tm, 1, 0, in_m10);
	TFXPTransform_Set(&tm, 1, 1, in_m11);
	TFXPTransform_Set(&tm, 1, 2, in_m12);
	TSVGPlayer_ViewSetTransform(self, &tm);
}

void
TSVGPlayer_ViewportTransform(TSVGPlayer* self, TFXPTransform* out_tm)
{
	TSVGImageMaker_ViewportTransform(&(self->fMaker), out_tm);	
}

slim_int
TSVGPlayer_CurrentViewBox(TSVGPlayer* self, slim_int *out_x, slim_int *out_y, slim_int *out_width, slim_int *out_height)
{
	return TSVGImageMaker_CurrentViewBox(&(self->fMaker), out_x, out_y, out_width, out_height);	
}

void
TSVGPlayer_TransformViewBox(TSVGPlayer* self, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TRect *out_rect)
{
	TSVGImageMaker_TransformViewBox(&(self->fMaker), in_x, in_y, in_width, in_height, out_rect);	
}


slim_bool
TSVGPlayer_IsZoomedIn(TSVGPlayer *self)
{
	slim_fxp scale;

	scale = TSVGImageMaker_CurrentScale(&(self->fMaker));

	return SLIM_FXP_GT(scale, cSlim_fxp_one);
}

void
TSVGPlayer_ViewportTransformFXPH(TSVGPlayer* self, slim_fxp_h* out_m00, slim_fxp_h* out_m01, slim_fxp_h* out_m02, slim_fxp_h* out_m10, slim_fxp_h* out_m11, slim_fxp_h* out_m12)
{
	TFXPTransform tm;

	TSVGPlayer_ViewportTransform(self, &tm);
	TFXPTransform_Get(&tm, 0, 0, out_m00);
	TFXPTransform_Get(&tm, 0, 1, out_m01);
	TFXPTransform_Get(&tm, 0, 2, out_m02);
	TFXPTransform_Get(&tm, 1, 0, out_m10);
	TFXPTransform_Get(&tm, 1, 1, out_m11);
	TFXPTransform_Get(&tm, 1, 2, out_m12);
}

SLIM_API void
TSVGPlayer_InvalidateArea(TSVGPlayer *self, TRect* in_rect)
{
	TSVGImageMaker_MarkAreaInvalid(&(self->fMaker), in_rect);
}

SLIM_API void
TSVGPlayer_InvalidateAreaWhole(TSVGPlayer *self)
{
	TSVGImageMaker_MarkWholeAreaInvalid(&(self->fMaker));
}

SLIM_API void
TSVGPlayer_AbortRendering(TSVGPlayer *self)
{
	TSVGImageMaker_AbortDisplay(&self->fMaker);
}

SLIM_API slim_int
TSVGPlayer_PrepareRendering(TSVGPlayer *self)
{
	return TSVGImageMaker_Validate(&self->fMaker);
}

SLIM_API void
TSVGPlayer_InvalidArea(TSVGPlayer *self, TRect *out_rect)
{
	*out_rect = *TSVGImageMaker_InvalArea(&self->fMaker);
}

SLIM_API slim_bool
TSVGPlayer_HasInvalidArea(TSVGPlayer *self)
{
	return TSVGImageMaker_HasInvalArea(&self->fMaker);
}
SLIM_API slim_int
TSVGPlayer_Render(TSVGPlayer *self, TWWWPixelMap* in_screen, TRect* in_clip, TRect* out_dirty)
{
	return TSVGImageMaker_Render(&(self->fMaker), in_screen, in_clip, out_dirty);
}

SLIM_API slim_int
TSVGPlayer_SetRootSource(TSVGPlayer *self, TContentSource in_src)
{
	slim_pix pix;
	pix = TSVGResourceDepot_SetRootSource(&(self->fDepot), in_src);
	if (slim_pix_nil == pix)
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

static void
TSVGPlayer_SetRequestedInvalid(TSVGPlayer *self, slim_svg_request in_req)
{
	TSVGImageMaker_SetRequestInvalid(&(self->fMaker), (TRequestURLContext)in_req);
	TSVGImageMaker_NotifyRespondRequest(&(self->fMaker));
}

static slim_int
TSVGPlayer_AppendRequestedSource(TSVGPlayer *self, slim_svg_request in_req, TContentSource in_src)
{
	slim_pix resource, caller;
	TSVGMessageResponse resp;
	slim_int err;

	if (in_req) {
		caller = TRequestURLContext_CallerContext((TRequestURLContext)in_req);
		if (caller && !TSVGResourceDepot_IsParental(&(self->fDepot), caller)) {
			/* TODO : post error ? */
			SLIM_SVG_TRACE();
			TSVGMessageResponse_SetRequestURL(&resp, in_req, slim_nil);
			err = TSVGPlayer_RespondMessage(self, &resp);
			SLIM_ASSERT(SLIM_E_OK == err);
			TContentSource_Delete(in_src);
			return SLIM_E_OK;
		}

		resource = TSVGResourceDepot_FindItemByRequest(&(self->fDepot), (TRequestURLContext)in_req);
		if (slim_pix_nil != resource) {
			if (TSVGPrefSet_ReplaceResource(&(self->fClass->fPref))) {
				TSVGResourceDepot_DisposeItem(&(self->fDepot), resource);
			} else {
				err = TSVGResourceDepot_NotifyRequested(&(self->fDepot), (TRequestURLContext)in_req, resource);
				if (SLIM_E_OK == err) {
					TContentSource_Delete(in_src);
					return SLIM_E_OK;
				} else if (SLIM_E_NOMEM == err) {
					SLIM_SVG_TRACE();
					return SLIM_E_NOMEM;
				}
				SLIM_ASSERT(SLIM_E_INVAL == err);	
			}
		}
	}

	resource = TSVGResourceDepot_AppendSource(&(self->fDepot), (TRequestURLContext)in_req, in_src);
	if (slim_pix_nil == resource) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

SLIM_API TContentSource
TSVGPlayer_ContentSource(TSVGPlayer *self, slim_svg_content in_content)
{
	return TSVGResourceDepot_Source(&(self->fDepot), slim_svg_content_index(in_content));
}

SLIM_API slim_svg_content
TSVGPlayer_RequestContent(TSVGPlayer *self, slim_svg_request in_req)
{
	TRequestURLContext ctx;
	slim_pix index;

	ctx    =  RequestURLContext_Entity(in_req);
	index  = TRequestURLContext_CallerContext(ctx);

	return  slim_svg_index_content(index);
}

SLIM_API slim_int
TSVGPlayer_RequestMakeURL(TSVGPlayer *self, slim_svg_request in_req, TFixedString* out_str)
{
	TRequestURLContext ctx;

	ctx = RequestURLContext_Entity(in_req);

	*out_str = TRequestURLContext_MakeHref(ctx);
	if (!*out_str) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

SLIM_API slim_int
TSVGPlayer_RequestMakeTarget(TSVGPlayer *self, slim_svg_request in_req, TFixedString* out_str)
{
	TRequestURLContext ctx;

	ctx = RequestURLContext_Entity(in_req);

	if (TRequestURLContext_HasTarget(ctx)) {
		*out_str = TRequestURLContext_MakeTarget(ctx);
		if (!*out_str) {
			return SLIM_E_NOMEM;
		} else {
			return SLIM_E_OK;
		}
	} else {
		return SLIM_E_NOTFOUND;
	}
}

SLIM_API slim_int
TSVGPlayer_RequestGetElementID(TSVGPlayer *self, slim_svg_request in_req)
{
	TRequestURLContext ctx;
	slim_svg_document doc_handle;
	slim_pix box_pix;
	slim_int tkid;
	TSVGDocument *doc;

	ctx = RequestURLContext_Entity(in_req);

	doc_handle = TRequestURLContext_CallerDocument(ctx);
	doc = SVGDocument_Entity(doc_handle);
	SLIM_ASSERT(doc);
	
	box_pix = TRequestURLContext_GetBoxPix(ctx);
	SLIM_ASSERT(box_pix);

	tkid = TSVGDocument_BoxElementID(doc, box_pix);
	return slim_svg_public_element_id(tkid);
}

TFixedString
TSVGPlayer_MakeResolvedURL(TSVGPlayer *self, slim_svg_content in_referrer, TFixedString in_url)
{
	TFixedString url;
	TContentSourceInfo info;
	TContentSource source;
	slim_char *us, *cs;

	source = TSVGPlayer_ContentSource(self, in_referrer);

	TContentSource_StartRead(source, &info);
	cs = TFixedString_Lock(info.fURL);
	us = TFixedString_Lock(in_url);
	url = slim_svg_resolve_url(cs, TFixedString_Length(info.fURL), us, TFixedString_Length(in_url));
	TFixedString_Unlock(in_url);
	TFixedString_Unlock(info.fURL);
	TContentSource_EndRead(source, &info);

	return  url;
}

SLIM_API slim_bool
TSVGPlayer_HasMessage(TSVGPlayer *self)
{
	return TMessageQueue_HasMessage(&(self->fMessageQueue));
}

SLIM_API void
TSVGPlayer_PeekMessage(TSVGPlayer *self, TSVGMessageItem* out_msg)
{
	TMessageQueue_Peek(&(self->fMessageQueue), &(out_msg->uBase));
}

SLIM_API void
TSVGPlayer_GetMessage(TSVGPlayer *self, TSVGMessageItem* out_msg)
{
	TMessageQueue_Get(&(self->fMessageQueue), &(out_msg->uBase));
}

SLIM_API void
TSVGPlayer_TidyMessage(TSVGPlayer *self, TSVGMessageItem* in_msg)
{

	TMessageQueue_TidyItem(&(self->fMessageQueue), &(in_msg->uBase));
}

SLIM_API slim_bool
TSVGPlayer_RemandMessage(TSVGPlayer *self, TSVGMessageItem* in_msg)
{
	return TMessageQueue_Remand(&(self->fMessageQueue), &(in_msg->uBase));
}

SLIM_API slim_int
TSVGPlayer_RespondMessage(TSVGPlayer* self, TSVGMessageResponse* in_resp)
{
	switch (in_resp->uBase.fType) {
	case SLIM_SVG_MESSAGE_TYPE_REQUEST_URL:
		if (in_resp->uRequestURL.fSource) {
			return TSVGPlayer_AppendRequestedSource(self, in_resp->uRequestURL.fRequest, in_resp->uRequestURL.fSource);
		} else {
			TSVGPlayer_SetRequestedInvalid(self, in_resp->uRequestURL.fRequest);
			return SLIM_E_OK;
		}
	case SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED:
		TSVGImageMaker_SetAnimationsPaused(&(self->fMaker), in_resp->uQueryAnimationsPaused.fPaused);
		return SLIM_E_OK;
	case SLIM_SVG_MESSAGE_TYPE_ALERT:
		TSVGImageMaker_NotifyAlertDone(&(self->fMaker));
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

}


/* anchor related operations */
SLIM_API slim_pix
TSVGPlayer_FindCurrentFocus(TSVGPlayer *self)
{
	return TSVGImageMaker_CurrentFocus(&self->fMaker);
}

SLIM_API void
TSVGPlayer_SetCurrentFocus(TSVGPlayer *self, slim_pix in_focus)
{
	TSVGImageMaker_SetCurrentFocus(&self->fMaker, in_focus);
}

SLIM_API slim_pix
TSVGPlayer_FindFirstFocus(TSVGPlayer *self)
{
	return TSVGImageMaker_FirstFocus(&self->fMaker);
}

SLIM_API slim_pix
TSVGPlayer_FindNextFocus(TSVGPlayer *self, slim_pix in_focus)
{
	return TSVGImageMaker_FindNextFocus(&(self->fMaker), in_focus);
}

SLIM_API slim_pix
TSVGPlayer_FindPrevFocus(TSVGPlayer *self, slim_pix in_focus)
{
	return TSVGImageMaker_FindPrevFocus(&(self->fMaker), in_focus);
}

SLIM_API slim_pix
TSVGPlayer_FindTargetFocus(TSVGPlayer *self, slim_pix in_focus, slim_int in_direction)
{
	switch (in_direction) {
	case SLIM_SVG_NAV_UP:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_up);
	case SLIM_SVG_NAV_UP_RIGHT:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_up_right);
	case SLIM_SVG_NAV_RIGHT:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_right);
	case SLIM_SVG_NAV_DOWN_RIGHT:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_down_right);
	case SLIM_SVG_NAV_DOWN:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_down);
	case SLIM_SVG_NAV_DOWN_LEFT:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_down_left);
	case SLIM_SVG_NAV_LEFT:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_left);
	case SLIM_SVG_NAV_UP_LEFT:
		return TSVGImageMaker_Find8DirFocus(&self->fMaker, in_focus, SLIM_TKID_SVGAT_nav_up_left);
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}
}

SLIM_API slim_int
TSVGPlayer_ActivateFocus(TSVGPlayer *self, slim_pix in_focus)
{
	return TSVGImageMaker_ActivateFocus(&self->fMaker, in_focus);
}

SLIM_API void
TSVGPlayer_FocusBound(TSVGPlayer *self, slim_pix in_focus, TRect *out_rect)
{
	TSVGImageMaker_FocusBound(&self->fMaker, in_focus, out_rect);
}

void
TSVGPlayer_ExtContentBound(TSVGPlayer *self, TRect *out_rect)
{
	TSVGImageMaker_ContentBound(&self->fMaker, out_rect);
}

static slim_svg_document
TSVGPlayer_CallerDocument(TSVGPlayer *self, slim_svg_request in_req)
{
	slim_pix pix;

	if (in_req) {
		return TRequestURLContext_CallerDocument(RequestURLContext_Entity(in_req));
	}

	pix = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (pix) {
		return SVGDocument_Handle(TSVGResourceDepot_Document(&(self->fDepot), pix));
	}

	return slim_nil;
}

SLIM_API slim_int
TSVGPlayer_SetURLFragment(TSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_svg_request in_req)
{
	slim_svg_document doc;

	doc = TSVGPlayer_CallerDocument(self, in_req);
	if (!doc) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	return TSVGImageMaker_SetURLFragment(&self->fMaker, SVGDocument_Entity(doc), in_s, in_len);
}

SLIM_API slim_int
TSVGPlayer_ActivateAccessKey(TSVGPlayer *self, slim_int in_key)
{
	return TSVGImageMaker_NotifyAccessKey(&(self->fMaker), (slim_char)in_key);
}

slim_int
TSVGPlayer_BeginElementById(TSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time)
{
	slim_pix pix;
	TSVGDocument *doc;

	pix = TSVGResourceDepot_RootDocument(&self->fDepot);
	if (slim_pix_nil == pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOTFOUND;
	}

	doc = TSVGResourceDepot_Document(&self->fDepot, pix);
#if 0
	return TSVGDocument_BeginElementById(doc, in_s, in_len, in_time);
#else
	return TSVGImageMaker_BeginElementById(&(self->fMaker), doc, in_s, in_len, in_time);
#endif
}

slim_int
TSVGPlayer_EndElementById(TSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time)
{
	slim_pix pix;
	TSVGDocument *doc;

	pix = TSVGResourceDepot_RootDocument(&self->fDepot);
	if (slim_pix_nil == pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOTFOUND;
	}

	doc = TSVGResourceDepot_Document(&self->fDepot, pix);
#if 0
	return TSVGDocument_BeginElementById(doc, in_s, in_len, in_time);
#else
	return TSVGImageMaker_EndElementById(&(self->fMaker), doc, in_s, in_len, in_time);
#endif
}

/* UI Event */
SLIM_API slim_int
TSVGPlayer_PostUIEvent(TSVGPlayer *self, TSVGUIEvent* in_evt)
{
	return TSVGImageMaker_PostUIEvent(&self->fMaker, in_evt);
}

SLIM_API slim_svg_content
TSVGPlayer_RootDocumentContent(TSVGPlayer *self)
{
	slim_pix pix;

	pix = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}

	return slim_svg_index_content(pix);
}

slim_int
TSVGPlayer_StartReadDocument(TSVGPlayer *self, slim_svg_content in_content, TSVGDocumentCookie* out_cookie)
{
	TSVGDocument* doc;

	doc = TSVGResourceDepot_Document(&(self->fDepot), slim_svg_content_index(in_content));
	if (!doc) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	out_cookie->fContent  = in_content;
	out_cookie->fDocument = SVGDocument_Handle(doc);
	out_cookie->fCurrent  = TSVGDocument_Root(doc);

	return SLIM_E_OK;
}

slim_int
TSVGPlayer_EndReadDocument(TSVGPlayer *self, slim_svg_content in_content, TSVGDocumentCookie* in_cookie)
{
	SLIM_ASSERT(in_cookie->fContent == in_content);
	in_cookie->fDocument = slim_nil; /* for safe */
	return SLIM_E_OK;
}

SLIM_API slim_int
TSVGPlayer_MakeDesc(TSVGPlayer *self, TString* out_desc)
{
	TSVGDocument* doc;
	slim_pix doc_pix, svg_elem;

	doc_pix = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!doc_pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	doc = TSVGResourceDepot_Document(&(self->fDepot), doc_pix);
	svg_elem = TSVGDocument_RootElement(doc);
	if (!svg_elem) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	return TSVGDocument_MakeChildDescString(doc, svg_elem, out_desc);
}

slim_int
TSVGPlayer_DocumentMakeTitle(TSVGPlayer *self, TSVGDocumentCookie* in_cookie, TString* out_title)
{
	TSVGDocument* doc;

	doc = SVGDocument_Entity(in_cookie->fDocument);
	return TSVGDocument_MakeTitle(doc, out_title);
}

SLIM_API slim_int
TSVGPlayer_MakeTitle(TSVGPlayer *self, TString* out_title)
{
	TSVGDocument* doc;
	slim_pix root_incl;

	root_incl = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!root_incl) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
	doc = TSVGResourceDepot_Document(&(self->fDepot), root_incl);

	return TSVGDocument_MakeTitle(doc, out_title);
}

static slim_int
slim_svg_heuristic_resolve_size(TFXPQuantity* in_x, slim_fxp in_base, slim_bool in_base_given, slim_fxp* out_val)
{
	if (TFXPQuantity_IsPercent(in_x)) {
		if (in_base_given) {
			TFXPQuantity_ResolveWithNorm(in_x, in_base, out_val);
			return SLIM_E_OK;
		} else {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
	} else {
		TFXPQuantity_Resolve(in_x, out_val);
		return SLIM_E_OK;
	}
}

/*
 * in_ow, in_oh : object@width, object@height on HTML
 * in_sw, in_sh : svg@width, svg@height on SVG. must not be nil.
 * in_vw, in_vh : viewBox width (3rd param), and height (4th param)
 */
slim_int
slim_svg_negotiate_screen_size(slim_fxp in_ow, slim_bool in_ow_given,
							   slim_fxp in_oh, slim_bool in_oh_given,
							   TFXPQuantity* in_sw,
							   TFXPQuantity* in_sh, 
							   slim_fxp in_vw,	slim_fxp in_vh,
							   slim_bool in_v_given,
							   slim_fxp* out_w, slim_fxp* out_h)
{
	slim_int err;
	slim_fxp  base;
	slim_bool base_given;

	SLIM_STRUCT_UNINITIALIZE(base);

	SLIM_ASSERT(!TFXPQuantity_IsNil(in_sw));
	SLIM_ASSERT(!TFXPQuantity_IsNil(in_sh));

	if (in_ow_given && in_oh_given) {
		*out_w = in_ow;
		*out_h = in_oh;
		return SLIM_E_OK;
	} else if (in_ow_given) {
		*out_w = in_ow;
		if (in_v_given && SLIM_FXP_LT(cSlim_fxp_zero, in_vw)) {
			base_given = slim_true;
			SLIM_FXP_MULDIV_SAFE(base, in_vh, in_ow, in_vw);
		} else {
			base_given = slim_false;
		}
		err = slim_svg_heuristic_resolve_size(in_sh, base, base_given, out_h);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		return err;
	} else if (in_oh_given) {
		if (in_v_given && SLIM_FXP_LT(cSlim_fxp_zero, in_vh)) {
			base_given = slim_true;
			SLIM_FXP_MULDIV_SAFE(base, in_vw, in_oh, in_vh);
		} else {
			base_given = slim_false;
		}
		err = slim_svg_heuristic_resolve_size(in_sw, base, base_given, out_w);
		*out_h = in_oh;
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		return err;
	} else {
		if (TFXPQuantity_IsPercent(in_sw)) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		if (TFXPQuantity_IsPercent(in_sh)) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		TFXPQuantity_Resolve(in_sw, out_w);
		TFXPQuantity_Resolve(in_sh, out_h);
		return SLIM_E_OK;
	}

	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}

static slim_int
TSVGPlayer_RootViewport(TSVGPlayer* self, TViewportInfo* out_viewort)
{
	TSVGDocument* doc;
	TSVGBox* box;
	slim_int err;
	slim_pix root_incl, root_elem;

	root_incl = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!root_incl) {
		return SLIM_E_INVAL;
	}

	doc = TSVGResourceDepot_Document(&(self->fDepot), root_incl);
	root_elem = TSVGDocument_RootElement(doc);
	if (!root_elem) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
	box = TSVGDocument_LockBox(doc, root_elem);
	TViewportInfo_Clear(out_viewort);
	err = TSVGDocument_GetAttrs_ViewportInfo(doc, box, out_viewort, slim_nil);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TSVGDocument_UnlockBox(doc, root_elem);

	return err;
}

/*
 * extensions
 */
slim_int
TSVGPlayer_ExtNegotiableScreenSize(TSVGPlayer* self, slim_int in_width, slim_bool in_width_given, slim_int in_height, slim_bool in_height_given, slim_int* out_width, slim_int* out_height)
{
	slim_int  err;
	slim_fxp  w, h, ow, oh;
	slim_bool viewbox_given;
	TViewportInfo viewport;

	err = TSVGPlayer_RootViewport(self, &viewport);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	SLIM_FXP_SET_INT(w, in_width);
	SLIM_FXP_SET_INT(h, in_height);
	viewbox_given = !TFXPRect_IsNil(&(viewport.fViewBox));
	err = slim_svg_negotiate_screen_size(w, in_width_given,
										 h, in_height_given,
										 &(viewport.fPort.fWidth),
										 &(viewport.fPort.fHeight),
										 viewport.fViewBox.fWidth,
										 viewport.fViewBox.fHeight,
										 viewbox_given,
										 &ow, &oh);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	*out_width  = SLIM_FXP_INT(ow);
	*out_height = SLIM_FXP_INT(oh);

	return SLIM_E_OK;
}

SLIM_API slim_int
TSVGPlayer_FitView(TSVGPlayer* self, slim_int in_align, slim_int in_meet_or_slice)
{
	TSVGDocument* doc;
	TSVGBox* box;
	slim_int err;
	slim_pix root_incl, bpix;
	TViewportInfo viewport;
	slim_pix spix;
	TSideEffectItem *item;
	TPreserveAspectRatio par;

	root_incl = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!root_incl) {
		return SLIM_E_INVAL;
	}

	doc = TSVGResourceDepot_Document(&(self->fDepot), root_incl);
	bpix = TSVGDocument_RootElement(doc);
	if (!bpix) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
	box = TSVGDocument_LockBox(doc, bpix);
	SLIM_ASSERT(TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_svg);
	TViewportInfo_Clear(&viewport);
	err = TSVGDocument_GetAttrs_ViewportInfo(doc, box, &viewport, slim_nil);
	if (SLIM_E_OK != err) {
		TSVGDocument_UnlockBox(doc, bpix);
		SLIM_SVG_TRACE();
		return err;
	}

	err = TSVGDocument_BoxNewSEItem(doc, bpix, SLIM_TKID_SVGAT_preserveAspectRatio, &spix);
	if (SLIM_E_OK != err) {
		TSVGDocument_UnlockBox(doc, bpix);
		SLIM_SVG_TRACE();
		return err;
	}

	par.fAlign = in_align;
	par.fFlag = SLIM_FLAG_NONE;
	if (in_meet_or_slice == SLIM_SVG_PAR_FIT_SLICE) {
		par.fFlag |= SLIM_SVG_PAR_SLICE;
	}

	item  = TSideEffect_LockItem(TSVGDocument_SEClass(doc), TSVGBox_SideEffect(box), spix);
	item->uValue.fCurrent.uPar = par;
	item->uValue.fOriginal.uPar = par;
	TSideEffect_UnlockItem(TSVGDocument_SEClass(doc), TSVGBox_SideEffect(box), spix);

	TSVGDocument_UnlockBox(doc, bpix);
	err = TSVGImageMaker_ApplySideEffect(&(self->fMaker), doc, bpix);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

SLIM_API slim_int
TSVGPlayer_SnapshotTime(TSVGPlayer* self, slim_int *out_time)
{
	TSVGDocument* doc;
	TSVGBox* box;
	slim_int err;
	slim_pix root_incl, root_elem;

	root_incl = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!root_incl) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	doc = TSVGResourceDepot_Document(&(self->fDepot), root_incl);
	root_elem = TSVGDocument_RootElement(doc);
	if (slim_pix_nil == root_elem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOTFOUND;
	}

	box = TSVGDocument_LockBox(doc, root_elem);
	err = TSVGDocument_GetAttrs_SnapshotTime(doc, box, out_time);
	TSVGDocument_UnlockBox(doc, root_elem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

slim_int
TSVGPlayer_SetCurrentDocTime(TSVGPlayer* self, slim_int in_time)
{
	TSVGDocument* doc;
	slim_int err;
	slim_pix root_incl;

	root_incl = TSVGResourceDepot_RootDocument(&(self->fDepot));
	if (!root_incl) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	doc = TSVGResourceDepot_Document(&(self->fDepot), root_incl);

	err = TSVGImageMaker_SetCurrentDocTime(&self->fMaker, doc, in_time);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

SLIM_API slim_int
TSVGPlayer_SetSystemLanguage(TSVGPlayer *self, slim_char *in_s, slim_int in_len)
{
	slim_int err;

	err = TSVGResourceDepot_SetSystemLanguageSS(&(self->fDepot), in_s, in_len);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

SLIM_API slim_bool
TSVGPlayer_IsTimeProcessing(TSVGPlayer *self)
{
	return TSVGImageMaker_IsTimeProcessing(&(self->fMaker));
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
