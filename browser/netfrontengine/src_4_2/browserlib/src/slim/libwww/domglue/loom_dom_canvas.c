/*
	loom_dom_canvas.c
	Copyright(c) 2007-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#ifdef SLIM_CONFIG_USE_WEBGL
#include <slim/webgl/webgl_peer.h>
#endif
#include <slim/private/www/canvas.h>
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_USE_CANVAS
slim_int
TDOMObj_GetDepotCanvasPix(TScriptEngine in_engine, TDOMObj self, TPageDepot **out_depot, slim_pix *out_pix)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int iftype, err;
	TDOMBind *bind;
	slim_pix entry_pix, element_pix, parent_pix;
	TDOMBindEntry *entry;
	TDOMObj parent_obj;
	TNetDoc *netdoc;
	TPageEditor *editor;
	TPageOutline *outline;
	THTMLBox *box;

	iftype = TDOMObj_GetInterface(engine_class, self);
	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		parent_obj = self;
	} else if (iftype == SLIM_DOM1_IF_CanvasRenderingContext2D) {
		/* Get parent object */
		TDOMObj_GetBindAndBindPix(engine_class, self, &bind, &entry_pix);
		entry = TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT);
		parent_obj = entry->fSimpleObj.fParent;
		TDOMBind_UnlocateEntry(bind, entry_pix);
	} else {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}

	/* Check layout done */
	err = TDOMObj_GetElementPix2(in_engine, parent_obj, &editor, &element_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	if (element_pix && TPageEditor_ElementBindType(editor, element_pix) != SLIM_EDITOR_BIND_NONE) {
		if (!TPageEditor_ElementCheckFormatDone(editor, element_pix)) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return SLIM_E_WOULDBLOCK;
		}
	}

	TDOMObj_GetNetDocPix(engine_class, parent_obj, &netdoc, &parent_pix);

	*out_depot = TNetDoc_PageDepot(netdoc);
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, parent_pix);
	SLIM_ASSERT(TOutlineItem_IsHTMLElement((TOutlineItem *)box));
	*out_pix = box->uCanvasElement.fPageCanvas;
	TPageOutline_UnlocateItem(outline, parent_pix);
	if ((*out_pix) == slim_pix_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}
#ifdef SLIM_CONFIG_USE_WEBGL
slim_int
TDOMObj_SetCanvasWebGLiD(TScriptEngine in_engine, TDOMObj self, slim_handle in_webglisntanceid)
{
	slim_int err;
	TPageDepot *out_depot;
	slim_pix out_pix;
	TWWWCanvas canvas;
	TPageCanvas *page_canvas;
	
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int iftype;
	slim_pix element_pix, parent_pix;
	TDOMObj parent_obj;
	TNetDoc *netdoc;
	TPageEditor *editor;
	TPageOutline *outline;
	THTMLBox *box;
	iTWWWCanvas *can2;	
	iftype = TDOMObj_GetInterface(engine_class, self);
	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		parent_obj = self;
	}  else {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}
	
	/* Check layout done */
	err = TDOMObj_GetElementPix2(in_engine, parent_obj, &editor, &element_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	TDOMObj_GetNetDocPix(engine_class, parent_obj, &netdoc, &parent_pix);
	
	out_depot = TNetDoc_PageDepot(netdoc);
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, parent_pix);
	SLIM_ASSERT(TOutlineItem_IsHTMLElement((TOutlineItem *)box));
	out_pix = box->uCanvasElement.fPageCanvas;
	TPageOutline_UnlocateItem(outline, parent_pix);
	if ((out_pix) == slim_pix_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}	
	page_canvas = TPageDepot_LocateItem(out_depot, out_pix);
	canvas = page_canvas->fCanvas;
	can2=TWWWCanvas_Lock(canvas);
	can2->fwebGLid=in_webglisntanceid;
	TPageDepot_UnlocateItem(out_depot, out_pix);
	TWWWCanvas_Unlock(canvas);
	if ((canvas) == slim_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}
	
	return SLIM_E_OK;
}
slim_int
TDOMObj_IsDirtyCanvas(TScriptEngine in_engine, TDOMObj self,slim_bool * out_dirty)
{
	slim_int err;
	TPageDepot *out_depot;
	//slim_pix out_pix;
	TWWWCanvas canvas;
	TPageCanvas *page_canvas;
	
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int iftype;
	slim_pix element_pix, parent_pix;
	TDOMObj parent_obj;
	TNetDoc *netdoc;
	TPageEditor *editor;
	TPageOutline *outline;
	THTMLBox *box;
	iTWWWCanvas *can2;
	slim_pix pix;
	iftype = TDOMObj_GetInterface(engine_class, self);
	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		parent_obj = self;
	}  else {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}
	
	/* Check layout done */
	err = TDOMObj_GetElementPix2(in_engine, parent_obj, &editor, &element_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	TDOMObj_GetNetDocPix(engine_class, parent_obj, &netdoc, &parent_pix);
	
	out_depot = TNetDoc_PageDepot(netdoc);
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, parent_pix);
	SLIM_ASSERT(TOutlineItem_IsHTMLElement((TOutlineItem *)box));
	pix = box->uCanvasElement.fPageCanvas;
	TPageOutline_UnlocateItem(outline, parent_pix);
	if ((pix) == slim_pix_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}	
	page_canvas = TPageDepot_LocateItem(out_depot, pix);
	canvas = page_canvas->fCanvas;
	can2=TWWWCanvas_Lock(canvas);
	
	*out_dirty=can2->fDirtyFlag;

	TPageDepot_UnlocateItem(out_depot, pix);
	TWWWCanvas_Unlock(canvas);
	if ((canvas) == slim_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}
	
	return SLIM_E_OK;
}

slim_int
TDOMObj_GetCanvasCord(TScriptEngine in_engine, TDOMObj self, slim_int* outx,slim_int* outy,slim_int* outwidth,slim_int* outheigth,TBrowserPane * outpane,slim_pix* out_pix,slim_pix* out_stylePix)
{
	slim_int err;
	TPageDepot *out_depot;
	//slim_pix out_pix;
	TWWWCanvas canvas;
	TPageCanvas *page_canvas;
	
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int iftype;
	slim_pix element_pix, parent_pix;
	TDOMObj parent_obj;
	TNetDoc *netdoc;
	TPageEditor *editor;
	TPageOutline *outline;
	THTMLBox *box;
	iTWWWCanvas *can2;	
	iftype = TDOMObj_GetInterface(engine_class, self);
	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		parent_obj = self;
	}  else {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}
	
	/* Check layout done */
	err = TDOMObj_GetElementPix2(in_engine, parent_obj, &editor, &element_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	TDOMObj_GetNetDocPix(engine_class, parent_obj, &netdoc, &parent_pix);
	
	out_depot = TNetDoc_PageDepot(netdoc);
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, parent_pix);
	SLIM_ASSERT(TOutlineItem_IsHTMLElement((TOutlineItem *)box));
	*out_stylePix=box->uCanvasElement.fStyle;
	TPageOutline_UnlocateItem(outline, parent_pix);
	if (box->uCanvasElement.fPageCanvas == slim_pix_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}	
	page_canvas = TPageDepot_LocateItem(out_depot, box->uCanvasElement.fPageCanvas);
	canvas = page_canvas->fCanvas;
	*out_pix=(slim_pix)canvas;
	can2=TWWWCanvas_Lock(canvas);
	*outpane=*can2->fPane;
	*outwidth=(slim_int)(can2->fBoundRect.fWidth);
	*outheigth=(slim_int)(can2->fBoundRect.fHeight);
	*outx=(slim_int)(can2->fBoundRect.fX);
	*outy=(slim_int)(can2->fBoundRect.fY);
	TPageDepot_UnlocateItem(out_depot, box->uCanvasElement.fPageCanvas);
	TWWWCanvas_Unlock(canvas);
	if ((canvas) == slim_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}
	
	return SLIM_E_OK;
}
#endif
slim_int
TDOMObj_GetWWWCanvas(TScriptEngine in_engine, TDOMObj self, TWWWCanvas *out_wwwcanvas)
{
	slim_int err;
	TPageDepot *depot;
	slim_pix page_canvas_pix;
	TPageCanvas *page_canvas;

	err = TDOMObj_GetDepotCanvasPix(in_engine, self, &depot, &page_canvas_pix);
	if (err != SLIM_E_OK) {
		return err;
	}

	page_canvas = TPageDepot_LocateItem(depot, page_canvas_pix);
	*out_wwwcanvas = page_canvas->fCanvas;
	TPageDepot_UnlocateItem(depot, page_canvas_pix);
	if ((*out_wwwcanvas) == slim_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

slim_int
DOMUtil_SetWebglSizeFromCanvas(TScriptEngine in_engine, TDOMObj in_obj,
								 slim_int in_default_value, slim_int in_tkid)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix, attr_pix;
	TOutlineItem *item;
	slim_int off, len, val,err;
	slim_char *s;
	
	TWWWCanvas canvas;
	iTWWWCanvas *icanvas;
#ifdef SLIM_CONFIG_USE_WEBGL
	TWEBGLinstanceID *iWebGLInstanceID=slim_nil;
#endif
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return err;
	}
	icanvas = TWWWCanvas_Lock(canvas);
#ifdef SLIM_CONFIG_USE_WEBGL
	if(icanvas->fwebGLid)
		iWebGLInstanceID = slim_handle_lock(icanvas->fwebGLid);
#endif
	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	item = TPageOutline_LocateItem(outline, tree_pix);
	attr_pix = item->uElement.fAttrPix;
	TPageOutline_UnlocateItem(outline, tree_pix);
	val = in_default_value;
	if (TPageOutline_FindAttributeByTKID(outline, attr_pix, in_tkid, SLIM_xxML_HTML, &off, &len)) {
		s = TPageOutline_LocateContentString(outline, off);
		HTMLPageMaker_GetCANVASWidthHeightValue(s, len, in_default_value, &val);
		TPageOutline_UnlocateContentString(outline);
	}
	if(in_tkid==SLIM_TKID_HTAT_width)
		icanvas->fBoundRect.fWidth=val;
	if(in_tkid==SLIM_TKID_HTAT_height)
		icanvas->fBoundRect.fHeight=val;
#ifdef SLIM_CONFIG_USE_WEBGL
	if(iWebGLInstanceID){
		if(in_tkid==SLIM_TKID_HTAT_width)
			iWebGLInstanceID->fwidth=val;
		if(in_tkid==SLIM_TKID_HTAT_height)
			iWebGLInstanceID->fheight=val;
#ifdef WEBGL_RTT
		iWebGLInstanceID->fneedResize=slim_true;
#endif
		//if(!iWebGLInstanceID->fviewportSet)
			//glViewport(0,0,iWebGLInstanceID->fwidth,iWebGLInstanceID->fheight);
	}
	if(icanvas->fwebGLid)
		slim_handle_unlock(icanvas->fwebGLid);
#endif
	TWWWCanvas_Unlock(canvas);
	return val;
}

slim_int
DOMUtil_GetCanvasWidthHeightAttr(TScriptEngine in_engine, TDOMObj in_obj,
								slim_int in_default_value, slim_int in_tkid, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix, attr_pix;
	TOutlineItem *item;
	slim_int off, len, val,err;
	slim_char *s;

	TWWWCanvas canvas;
	iTWWWCanvas *icanvas;

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return err;
	}
	icanvas = TWWWCanvas_Lock(canvas);

	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	item = TPageOutline_LocateItem(outline, tree_pix);
	attr_pix = item->uElement.fAttrPix;
	TPageOutline_UnlocateItem(outline, tree_pix);
	val = in_default_value;
	if (TPageOutline_FindAttributeByTKID(outline, attr_pix, in_tkid, SLIM_xxML_HTML, &off, &len)) {
		s = TPageOutline_LocateContentString(outline, off);
		HTMLPageMaker_GetCANVASWidthHeightValue(s, len, in_default_value, &val);
		TPageOutline_UnlocateContentString(outline);
	}

			if(in_tkid==SLIM_TKID_HTAT_width)
				icanvas->fBoundRect.fWidth=val;
			if(in_tkid==SLIM_TKID_HTAT_height)
				icanvas->fBoundRect.fHeight=val;
		
	if (!TDOMValue_SetInt(in_engine, out_val, val)) {
		SLIM_ASSERT(0); /* ugh!; nothing to do ? */
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_handle_unlock(icanvas->fwebGLid);
#endif
	TWWWCanvas_Unlock(canvas);
	return val;
}

TDOMString
DOMUtil_ColorToString(TScriptEngine in_engine, TColor in_color)
{
	TStringFormatCookie cookie;
	TString str;
	TDOMString result;
	slim_int alpha;
	slim_decimal_fixed_point alpha_fp;
	slim_int str_len;

	str = String_NewSS(slim_nil, 0);
	if (str == slim_nil) {
		return slim_nil;
	}

	TString_ContinueFormat(str, &cookie, 0);
	if (SLIM_COLOR_PEEK_ALPHA(in_color) == SLIM_COLOR_ALPHA_OPAQUE) {
		if (!TString_FormatChar(str, &cookie, SLIM_C('#'))) {
			goto cleanup;
		}
		if (!TString_FormatIntX(str, &cookie, SLIM_COLOR_PEEK_RED(in_color), 16, SLIM_C('0'), 2, slim_false)) {
			goto cleanup;
		}
		if (!TString_FormatIntX(str, &cookie, SLIM_COLOR_PEEK_GREEN(in_color), 16, SLIM_C('0'), 2, slim_false)) {
			goto cleanup;
		}
		if (!TString_FormatIntX(str, &cookie, SLIM_COLOR_PEEK_BLUE(in_color), 16, SLIM_C('0'), 2, slim_false)) {
			goto cleanup;
		}
	} else {
		alpha = SLIM_COLOR_PEEK_OPAQUE(in_color);
		alpha_fp = SLIM_DECIMAL_FIXED_POINT(alpha, 255);
		if (!TString_FormatCS(str, &cookie, SLIM_T("rgba("))) {
			goto cleanup;
		}
		if (!TString_FormatInt(str, &cookie, SLIM_COLOR_PEEK_RED(in_color))) {
			goto cleanup;
		}
		if (!TString_FormatChar(str, &cookie, SLIM_C(','))) {
			goto cleanup;
		}
		if (!TString_FormatInt(str, &cookie, SLIM_COLOR_PEEK_GREEN(in_color))) {
			goto cleanup;
		}
		if (!TString_FormatChar(str, &cookie, SLIM_C(','))) {
			goto cleanup;
		}
		if (!TString_FormatInt(str, &cookie, SLIM_COLOR_PEEK_BLUE(in_color))) {
			goto cleanup;
		}
		if (!TString_FormatChar(str, &cookie, SLIM_C(','))) {
			goto cleanup;
		}
		if (!TString_FormatIntX(str, &cookie, SLIM_DECIMAL_FIXED_POINT_INT(alpha_fp), 10, SLIM_C('0'), 1, slim_false)) {
			goto cleanup;
		}
		if (!TString_FormatChar(str, &cookie, SLIM_C('.'))) {
			goto cleanup;
		}
		if (!TString_FormatIntX(str, &cookie, (SLIM_DECIMAL_FIXED_POINT_FRAC(alpha_fp) + 5) / 10, 10, SLIM_C('0'), 2, slim_false)) {
			goto cleanup;
		}
		if (!TString_FormatChar(str, &cookie, SLIM_C(')'))) {
			goto cleanup;
		}
	}
	str_len = TString_EndFormat(str, &cookie);

	result = DOMString_NewSS(TString_Lock(str), str_len);
	TString_Unlock(str);
	TString_Delete(str);

	return result;
cleanup:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return slim_nil;
}

slim_int
DOMUtil_GetDrawImageRects(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs *in_argv, slim_int *out_args_len,
						  slim_double *out_sx, slim_double *out_sy, slim_double *out_sw, slim_double *out_sh,
						  slim_double *out_dx, slim_double *out_dy, slim_double *out_dw, slim_double *out_dh, slim_bool *out_finite)
{
	slim_bool finite;

	/* check arguments length */
	*out_args_len = TDOMArgs_Length(in_argv);
	if (*out_args_len >= SLIM_TOKEN_DOM1M_drawImage->fArgs) {
		*out_args_len = SLIM_TOKEN_DOM1M_drawImage->fArgs;
	} else if (*out_args_len >= 5) {
		*out_args_len = 5;
	} else if (*out_args_len >= 3) {
		*out_args_len = 3;
	}

	*out_sx = *out_sy = *out_sw = *out_sh = *out_dx = *out_dy = *out_dw = *out_dh = JS_DBL(0);
	if (out_finite) {
		*out_finite = slim_true;
	}

	if (*out_args_len == SLIM_TOKEN_DOM1M_drawImage->fArgs) {
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, out_sx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, out_sy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, out_sw, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, out_sh, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, out_dx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 6, out_dy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 7, out_dw, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 8, out_dh, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
	} else {
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, out_dx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, out_dy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return SLIM_E_NOTFOUND;
		}
		if (!finite && out_finite) {
			*out_finite = slim_false;
			return SLIM_E_OK;
		}
		if (*out_args_len == 5) {
			if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, out_dw, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return SLIM_E_NOTFOUND;
			}
			if (!finite && out_finite) {
				*out_finite = slim_false;
				return SLIM_E_OK;
			}
			if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, out_dh, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return SLIM_E_NOTFOUND;
			}
			if (!finite && out_finite) {
				*out_finite = slim_false;
				return SLIM_E_OK;
			}
		}
	}

	return SLIM_E_OK;
}

slim_bool
DOMUtil_GetWWWCanvasInfo(TScriptEngine in_engine, TDOMObj in_canvas_obj, TWWWCanvas *out_wwwcanvas, slim_double *out_width, slim_double *out_height)
{
	TPageDepot *depot;
	slim_pix pagecanvas_pix;
	slim_int err;
	TPageCanvas *pagecanvas;

	err = TDOMObj_GetDepotCanvasPix(in_engine, in_canvas_obj, &depot, &pagecanvas_pix);
	if (err != SLIM_E_OK) {
		return slim_false;
	}
	
	pagecanvas = TPageDepot_LocateItem(depot, pagecanvas_pix);
	*out_wwwcanvas = pagecanvas->fCanvas;
	*out_width = pagecanvas->fWidth;
	*out_height = pagecanvas->fHeight;
	TPageDepot_UnlocateItem(depot, pagecanvas_pix);
	if ((*out_wwwcanvas) == slim_nil) {
		TScriptEngine_SetTypeError(in_engine);
		return slim_false;
	}

	return slim_true;
}

slim_int
DOMUtil_GetWWWImageInfo(TScriptEngineClass *in_engine_class, TDOMObj in_image_obj, TWWWImage *out_wwwimage, slim_double *out_width, slim_double *out_height)
{
	TNetDoc *netdoc;
	TPageDepot *depot;
	slim_pix tree_pix, page_image_pix, page_incl_pix;
	TPageOutline *outline;
	THTMLBox *box;
	TPageInclusion_Image *incl;
	slim_int flag = SLIM_FLAG_NONE;
	TBrowserWindow *window;
	
	if (!TDOMObj_GetNetDocPix(in_engine_class, in_image_obj, &netdoc, &tree_pix)) {
		/* image not complete */
		return SLIM_E_GENERIC;
	}

	depot = TNetDoc_PageDepot(netdoc);
	window = TPageDepot_BrowserWindow(depot);
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, tree_pix);
	page_image_pix = box->uImageElement.fPageImage;
	TPageOutline_UnlocateItem(outline, tree_pix);
	if (page_image_pix == slim_pix_nil) {
		/* image not complete */
		return SLIM_E_GENERIC;
	}
	
	incl = slim_nil;
	page_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
	if (page_incl_pix != slim_pix_nil) {
		incl = TPageDepot_LocateItem(depot, page_incl_pix);
		flag = incl->fFlag;
		*out_wwwimage = incl->fImage;
		*out_width = (slim_double)(incl->fLogicalWidth);
		*out_height = (slim_double)(incl->fLogicalHeight);
		TPageDepot_UnlocateItem(depot, page_incl_pix);
	}

	if (TBrowserWindow_ImageDisables(window) & SLIM_DEPOT_DISABLE_IMAGE_NORMAL) {
		/* normal image disabled */
		return SLIM_E_GENERIC;
	}
	if (flag & (SLIM_IMAGEINC_FORBID_PIRACY|SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE)) {
		/* invalid image */
		return SLIM_E_INVAL;
	}
	if (flag & SLIM_IMAGEINC_WAITDECODE) {
		/* just start decoding */
		incl = TPageDepot_LocateItem(depot, page_incl_pix);
		incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
		TPageDepot_UnlocateItem(depot, page_incl_pix);
		return SLIM_E_WOULDBLOCK;
	}

	if (TWWWImage_DecodedFrames(*out_wwwimage) < 1) {
		if(TWWWImage_Frames(*out_wwwimage) == 0 && incl != slim_nil && incl->fState == SLIM_IMAGEINC_NEEDOPEN && incl->fBase.fContent == slim_nil) {
			/* cannot create content of image, DO NOT return SLIM_E_WOULDBLOCK to advoid infinite loop */
			return SLIM_E_INVAL;
		}
		return SLIM_E_WOULDBLOCK;
	}

	return SLIM_E_OK;
}

TDOMObj
TDOMBind_CreateCanvasGradientObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_opaque in_userdata, TDOMValue *out_val)
{
	TDOMBind *bind;
	TDOMBindEntry dummy;
	TDOMObj obj;

	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (bind == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}

	dummy.fBase.fType = SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT;
	dummy.fBase.fFlag = SLIM_DOM_READWRITE;
	dummy.fBase.fObj = TDOMObj_Nil;
	dummy.fCanvasGradientObj.fUserData = in_userdata;

	obj = TDOMBind_CreateBind(bind, in_engine, &dummy, in_window_pix,
							  sizeof(TDOMBindCanvasGradientObjEntry), SLIM_DOM1_IF_CanvasGradient, out_val);
	
	return obj;
}
#ifdef SLIM_CONFIG_USE_WEBGL
TDOMObj
TDOMBind_CreateTypedArraysObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_handle in_userdata, TDOMValue *out_val,slim_int in_interface)
{
	TDOMBind *bind;
	TDOMBindEntry dummy;
	TDOMObj obj;
	
	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (bind == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	
	dummy.fBase.fType = SLIM_DOM_BIND_TYPE_TYPEDARRAYS_OBJECT;
	dummy.fBase.fFlag = SLIM_DOM_READWRITE;
	dummy.fBase.fObj = TDOMObj_Nil;
	dummy.fTypedArraysObj.fUserData = in_userdata;
	
	obj = TDOMBind_CreateBind(bind, in_engine, &dummy, in_window_pix,
		sizeof(TDOMBindTypedArraysObjEntry), in_interface, out_val);
	
	return obj;
}
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
TDOMObj
TDOMBind_CreateWebGLObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_handle in_userdata, TDOMValue *out_val,slim_int in_interface,slim_bool in_memory)
{
	TDOMBind *bind;
	TDOMBindEntry dummy;
	TDOMObj obj;
	
	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (bind == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	
	dummy.fBase.fType = SLIM_DOM_BIND_TYPE_WEBGL_OBJECT;
	dummy.fBase.fFlag = SLIM_DOM_READWRITE;
	dummy.fBase.fObj = TDOMObj_Nil;
	dummy.fWebGLObj.fUserData = in_userdata;
	dummy.fWebGLObj.fifType = in_interface;
	dummy.fWebGLObj.fownMemory = in_memory;
	
	obj = TDOMBind_CreateBind(bind, in_engine, &dummy, in_window_pix,
		sizeof(TDOMBindWebGLObjEntry), in_interface, out_val);
	
	return obj;
}
#endif

void
TDOMBindCanvasGradientObjEntry_Delete(TDOMBindCanvasGradientObjEntry *self, TDOMBind *in_bind)
{
	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);

	TCanvasGradient_Delete((TCanvasGradient) self->fUserData);
}
#endif /* SLIM_CONFIG_USE_CANVAS */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


