/*
	slim_npp_flashlite.c
	Copyright(c) 2005-2010 ACCESS CO., LTD.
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
/* Flash Lite 3.1 plugin */

static void FlashLite_DestroyPlayer(NPP instance);
static void FlashLite_FinalizeFrameBuffer(NPP instance);

void FlashLite_ParseParams(NPP instance, int16 argc, char* argn[], char* argv[]);
void FlashLite_SetParams(NPP instance);

void
FlashLite_SetTimer(NPP instance, slim_int in_msec)
{
	TFlashLiteClass	*flclass;

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (flclass->fCustomProgressProc) {
		APA_SetTimer(instance, in_msec, flclass->fCustomProgressProc);
	} else {
		APA_SetTimer(instance, in_msec, flNSPlugin_Progress);
	}
}

SLIM_API slim_bool
TFlashLitePlugin_GetWindowRect(NPP instance, TRect *out_rect)
{
	TBrowserPane	*pane;
	TPageEditor		*editor;
	
	pane = APA_BrowserPane(instance);
	editor = TBrowserPane_PageEditor(pane);
	if (editor->fContextRoot == slim_pix_nil) {
		return slim_false;
	}
	if (!(editor->fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE)) {
		return slim_false;
	}
	return APA_GetWindowRect(instance, out_rect);
}

static slim_bool
FlashLite_IntersectRect(NPP instance, TRect *in_rect1, TRect *in_rect2)
{
	TFlashLiteClass	*flclass;

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	if (!flclass->fPref.fEnableHiddenSWF || !TRect_IsEmpty(in_rect1)) {
		return TRect_IntersectRect(in_rect1, in_rect2, slim_nil);
	}
	return slim_true;
}

static slim_bool
FlashLite_PaneIsInFront(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
    TBrowserPane *root, *pane;
    TBrowserPaneTraverse trav;
    slim_int dir;

    if (!in_window || !in_pane)
        return slim_false;
    root = TBrowserWindow_SelectedPane(in_window);
    if (!root)
        root = TBrowserWindow_RootPane(in_window);
    if (root) {
        TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
        dir = SLIM_DOWN;
        TBrowserPaneTraverse_Next(&trav, &pane, &dir);
        while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
            if (dir == SLIM_DOWN && pane == in_pane)
                return slim_true;
            TBrowserPaneTraverse_Next(&trav, &pane, &dir);
        }
    }
    return slim_false;
}

SLIM_API slim_bool
TFlashLitePlugin_GetViewportRect(NPP instance, TRect *out_rect)
{
	TBrowser *browser;
    TBrowserPane *pane;
	TBrowserWindow *window;
    TPageLayout *layout;
    TRect pane_rect, intersect;
	slim_bool viewable = slim_true;
	TRect *area;
	TFlashLitePData *pdata;

	pdata = NPP2PData(instance);
	area = PData_Area(pdata);
	browser = APA_Browser(instance);
	pane = APA_BrowserPane(instance);
	window = TBrowserPane_BrowserWindow(pane);

	if (!FlashLite_PaneIsInFront(browser, window, pane)) {
		return slim_false;
	}

	APA_GetViewportRect(instance, out_rect);
	if (TRect_IsEmpty(out_rect)) {
		return slim_false;
	}

	if (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
		TBrowserPane	*rootpane, *parentpane;
		TBrowserWindow	*browserwindow;
		TRect parent_rect;

		browserwindow = TBrowserPane_BrowserWindow(pane);
		rootpane = TBrowserWindow_RootPane(browserwindow);

		while (1) {
			if (!FlashLite_IntersectRect(instance, area, out_rect)) {
				break;
			}

			parentpane = pane->fParent;
			layout = &parentpane->fPageLayout;

			TRect_SetXYWH(&parent_rect, layout->fDisplayLeft, layout->fDisplayTop,
			TPageLayout_ContentWidth(layout), TPageLayout_ContentHeight(layout));

			TRect_SetXYWH(&pane_rect, 0, 0, 0, 0);
			TPageLayout_ContentRect(&pane->fPageLayout, &pane_rect);
			TBrowserPane_TransCoordToParentPane(pane, &pane_rect);
			TRect_Offset(&pane_rect, parentpane->fPageLayout.fDisplayLeft, parentpane->fPageLayout.fDisplayTop);
			TRect_SetXYWH(&intersect, 0, 0, 0, 0);
			viewable = TRect_IntersectRect(&pane_rect, &parent_rect, &intersect);
			out_rect->fX += (intersect.fX - pane_rect.fX);
			out_rect->fY += (intersect.fY - pane_rect.fY);
			out_rect->fWidth = intersect.fWidth;
			out_rect->fHeight = intersect.fHeight;

			if (parentpane == rootpane)
				break;
			else
				pane = parentpane;
		}
	}
	return viewable;
}

static slim_int
FlashLite_DefaultAllocProc(slim_int size, slim_char** ptr_p)
{
	*ptr_p = NPN_MemAlloc(size);
	if (*ptr_p) {
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

static void
FlashLite_DefaultFreeProc(slim_char *ptr)
{
	NPN_MemFree(ptr);
}

static slim_int
FlashLite_CreateMemoryPool(NPP instance, slim_int* out_pool_size, slim_char** out_pool_p)
{
	TFlashLiteClass	*flclass;

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	
	if (NPP_PlayState(instance) == SLIM_FLASHLITE_STATE_CORRUPT) {
		return SLIM_E_GENERIC;
	}
	if (flclass) {
		if (flclass->fPoolSizeProc) {
			*out_pool_size = (*flclass->fPoolSizeProc)(instance);
		} else {
			*out_pool_size = SLIM_FLASHLITE_PLAYERSIZE;
		}
	}
	if (flclass) {
		if (flclass->fAllocProc) {
			return (*flclass->fAllocProc)(instance, *out_pool_size, (void **)out_pool_p);
		} else {
			return FlashLite_DefaultAllocProc(*out_pool_size, out_pool_p);
		}
	}
	return SLIM_E_GENERIC;
}

static void
FlashLite_DeleteMemoryPool(NPP instance, slim_char* in_pool_p)
{
	TFlashLiteClass	*flclass;

	flclass = (TFlashLiteClass*)APA_GetClassUserData(instance);
	if (flclass) {
		if (flclass->fFreeProc) {
			(*flclass->fFreeProc)(instance, in_pool_p);
		} else {
			FlashLite_DefaultFreeProc(in_pool_p);
		}
	}
}

static slim_bool
FlashLite_SetBuiltinImage(NPP instance, TWWWPixelMap *in_pixmap, slim_int in_icon)
{
	TFlashLiteClass	*flclass;
	TFlashLitePData	*pdata;
	TBrowserPane	*pane;
	TPageDepot*		depot;
	TWWWImage		image;
	TWWWPixelMap	*pixmap;
	slim_int		pixmap_type;
	slim_int		w, h;
	slim_bool		result;

	pdata = NPP2PData(instance);
	SLIM_ASSERT(pdata);

	/* Load icon image */
	pane = APA_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);

	if (in_icon < 0) {
		image = slim_nil;
	} else if (in_icon < SLIM_BUILTINIMAGES) {
		image = depot->fClass->fBuiltinImage[in_icon];
	} else {
		image = depot->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_LOADING];
	}
	if (!image) {
		return slim_false;
	}
	w = TWWWImage_Width(image);
	h = TWWWImage_Height(image);
	
	/* Create pixel map */
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	pixmap_type = flclass->fPixelMapType;
	pixmap = TWWWImage_LockPixelMap(image, 0);
	pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
	result = TWWWPixelMap_InitializePixelMap(in_pixmap, pixmap_type, w, h, pixmap);
	in_pixmap->fValidLines = in_pixmap->fHeight;
	TWWWImage_UnlockPixelMap(image, 0);
	pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_OPTIMIZED;
	TWWWPixelMap_LockPixel(in_pixmap, slim_nil, slim_nil);

	return result;
}

void
FlashLite_SetCorrupt(NPP instance, slim_int in_icon)
{
	TFlashLitePData	*pdata;
	slim_bool		result;
	NPWindow*		npwindow;
	TRect			rect;
	
	if (NPP_FlashObject(instance)) {
		FlashLite_DestroyPlayer(instance);
	}
	pdata = NPP2PData(instance);

	/* Free previous pixel map */
	if (PData_PixelMapInited(pdata)) {
		TWWWPixelMap_UnlockPixel(PData_PixelMap(pdata));
		TWWWPixelMap_Finalize(PData_PixelMap(pdata));
		PData_SetPixelMapInited(pdata, slim_false);
	}

	result = FlashLite_SetBuiltinImage(instance, PData_PixelMap(pdata), in_icon);
	
	/* Set state */
	PData_SetPixelMapInited(pdata, result);
	PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_CORRUPT);
	PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
	PData_SetUpdated(pdata, slim_true);

	npwindow = PData_NPWindow(pdata);
	if (npwindow) {
		/* Update window) */
		TRect_SetXYWH(&rect, 0, 0, npwindow->width, npwindow->height);
		APA_InvalRect(instance, npwindow->window, &rect);
		APA_UpdateWindow(instance, npwindow->window);
	}

}

#ifndef SLIM_CONFIG_ICON_MARGIN
#define SLIM_CONFIG_ICON_MARGIN 5
#endif

#ifdef SLIM_FLASHLITE_CONFIG_ENABLE_ICON_STRETCH
static slim_bool FlashLite_ResizePixmap(NPP instance, TWWWPixelMap* inout_pix, slim_int dst_width, slim_int dst_height);
#endif

void
FlashLite_DrawBuiltinImageRect(NPP instance, TAWSDrawContext in_dc, TWWWPixelMap* in_pixmap, TRect* in_r)
{
	TFlashLitePData		*pdata;
	NPWindow			*npwindow;
	TAWSEmbedWindow 	embedwindow;
	TColor				color;
	TRect				rect;
	slim_int			icon_margin = 0;
#ifdef SLIM_FLASHLITE_CONFIG_ENABLE_ICON_STRETCH
	TBrowserPane		*pane;
	slim_int			width;
	slim_int			height;
	TWWWPixelMap		pixmap;
	slim_bool			res = slim_false;
#endif

	pdata = NPP2PData(instance);
	if (!pdata){
		return;
	}
	npwindow = PData_NPWindow(pdata);
	if (!npwindow) {
		return;
	}
	
	embedwindow = npwindow->window;

	/* Background */
	APA_FillRect(instance, embedwindow, in_dc, in_r, NPP_BgColor(instance));

	/* Top & Left color */
	color = SLIM_COLOR_RGB(128, 128, 128);

	/* Top */
	TRect_SetXYWH(&rect, npwindow->x, npwindow->y, npwindow->width, 1);
	APA_FillRect(instance, embedwindow, in_dc, &rect, color);

	/* Left */
	TRect_SetXYWH(&rect, npwindow->x, npwindow->y, 1, npwindow->height);
	APA_FillRect(instance, embedwindow, in_dc, &rect, color);

	/* Bottom & Right color */
	color = SLIM_COLOR_RGB(192, 192, 192);

	/* Bottom */
	TRect_SetXYWH(&rect, npwindow->x + 1, npwindow->height + npwindow->y - 1, npwindow->width - 1, 1);
	APA_FillRect(instance, embedwindow, in_dc, &rect, color);

	/* Right */
	TRect_SetXYWH(&rect, npwindow->width + npwindow->x - 1, 1, 1, npwindow->height-1);
	APA_FillRect(instance, embedwindow, in_dc, &rect, color);
	
	/* Icon */
	if (in_pixmap) {
		icon_margin = SLIM_CONFIG_ICON_MARGIN;
#ifdef SLIM_FLASHLITE_CONFIG_ENABLE_ICON_STRETCH
		pane = APA_BrowserPane(instance);

		width  = TBrowserPane_MagToExternal(pane, in_pixmap->fWidth);
		height  = TBrowserPane_MagToExternal(pane, in_pixmap->fHeight);

		if (in_pixmap->fWidth != width || in_pixmap->fHeight != height) {
			res = TWWWPixelMap_InitializePixelMap(&pixmap, in_pixmap->fPixelMapType, width, height, in_pixmap);
		}

		if (res) {
			pixmap.fValidLines = pixmap.fHeight;
			TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
			TRect_SetXYWH(&rect, icon_margin, icon_margin, pixmap.fWidth, pixmap.fHeight);
			if (((rect.fHeight - in_r->fY + icon_margin) > 0) && ((rect.fWidth + icon_margin) > 0)) {
				APA_BitBlt(instance, embedwindow, in_dc, &pixmap, &rect, 0, 0);
			}
			TWWWPixelMap_UnlockPixel(&pixmap);
			TWWWPixelMap_Finalize(&pixmap);
		} else {
			TRect_SetXYWH(&rect, icon_margin, icon_margin, in_pixmap->fWidth, in_pixmap->fHeight);

			if (((rect.fHeight - in_r->fY + icon_margin) > 0) && ((rect.fWidth + icon_margin) > 0)) {
				APA_BitBlt(instance, embedwindow, in_dc, in_pixmap, &rect, 0, 0);
			}
		}
#else
		TRect_SetXYWH(&rect, icon_margin, icon_margin, in_pixmap->fWidth, in_pixmap->fHeight);

		if (((rect.fHeight - in_r->fY + icon_margin) > 0) && ((rect.fWidth + icon_margin) > 0)) {
			APA_BitBlt(instance, embedwindow, in_dc, in_pixmap, &rect, 0, 0);
		}
#endif
	}
}

slim_int
FlashLite_NotifyProc(NPP instance, slim_int in_id)
{
	TFlashLiteClass	*flclass;
	
	SLIM_ASSERT(instance);
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	if (flclass->fFlashNotifyProc) {
		return (*flclass->fFlashNotifyProc)(flclass->fUserData, instance, in_id);
	}
	return SLIM_E_OK;
}

#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
slim_int
FlashLite_BorderWidth(NPP instance)
{
	TBrowserPane	*pane;
	TPageDepot		*depot;
	slim_int		width;

	pane = APA_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	width = depot->fClass->fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC];

	return width;
}

void
FlashLite_DrawFocusOutlineProc(NPP instance, TAWSDrawContext in_dc, TRect* in_r)
{
	TFlashLiteClass	*flclass;
	TAWSEmbedWindow	window;
	slim_int		border_width;

	if (!instance) {
		SLIM_ASSERT(instance);
		return;
	}
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	if (flclass != slim_nil) {
		if (flclass->fDrawFocusOutlineProc != slim_nil){
			window = (NPP_NPWindow(instance))->window;
			border_width = FlashLite_BorderWidth(instance);
			(*flclass->fDrawFocusOutlineProc)(window, in_dc, in_r, border_width);
			NPP_SetFocusOutlineState(instance, FOCUSOUTLINE_DRAWING);
		}
	}
}

slim_bool
FlashLite_IsCurrentInstanceSelected(NPP instance)
{
	TBrowserPane		*pane;
	TPageDepot			*depot;
	TPageFocusTarget	*target;
	TNSPlugin_Instance	*ndata;
	slim_bool			res;
	slim_pix			target_pix;

	SLIM_ASSERT(instance);

	pane = APA_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	ndata = (TNSPlugin_Instance*)instance->ndata;

	res = slim_false;
	target_pix = depot->fSelectedImageEntry;
	if (target_pix) {
		target = TPageDepot_LocateItem(depot, target_pix);
		if (target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY) {
			if (target->uNPStreamEntry.fPageEmbed == ndata->fPageEmbedPix) {
				res = slim_true;
			}
		}
		TPageDepot_UnlocateItem(depot, target_pix);
	}
	return res;
}

slim_bool
FlashLite_IsDrawFocusOutline(NPP instance)
{
	TBrowserPane		*pane;
	TPageDepot			*depot;
	TPageEditor			*editor;

	SLIM_ASSERT(instance);

	pane = APA_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	editor = TPageDepot_PageEditor(depot);

	if (TPageEditor_IsSelectImageMode(editor)) {
		return FlashLite_IsCurrentInstanceSelected(instance);
	} 

	if (!NPP_IsInline(instance)) {
		return slim_false;
	} else if (NPP_FocusOutlineState(instance) == FOCUSOUTLINE_DRAWING) {
		return slim_true;
	}

	return slim_false;
}
#endif /* SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE */

static NPError
FlashLite_NewPData(NPP instance)
{
	TFlashLiteClass *flclass;
	TFlashLitePData *pdata;
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	SLIM_ASSERT(flclass != slim_nil);
	
	pdata = (TFlashLitePData *)NPN_MemAlloc(sizeof(TFlashLitePData));
	if(!pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}
	
	if (!TSpecList_Initialize(PData_StreamList(pdata), sizeof(TFlashLiteStream))) {
		goto stream_fail;
	}
	if (!TSpecList_Initialize(PData_URLInfoList(pdata), sizeof(TFlashLiteURLInfo))) {
		goto urlinfo_fail;
	}
	if (!TSpecList_Initialize(PData_URLCacheList(pdata), sizeof(TURLString))) {
		goto urlcache_fail;
	}
	if (!TSpecList_Initialize(PData_ImageList(pdata), sizeof(TFlashLiteImageRequest))) {
		goto imagelist_fail;
	}
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
	if(!TSpecList_Initialize(PData_MSOQueue(pdata), sizeof(TFlashLiteNotifyMSOInfo))){
		goto msoqueue_fail;
	}
	
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
	PData_SetMetaParamsInit(pdata, slim_false);
	PData_SetNPWindow(pdata, slim_nil);
	PData_SetMemoryPool(pdata,slim_nil);
	PData_SetMemoryPoolSize(pdata, 0);
	PData_SetFlashObject(pdata, slim_nil);
	PData_SetSWFDataSet(pdata, slim_false);
	PData_SetBgColor(pdata, SLIM_COLOR_WHITE);
	PData_SetQuality(pdata, (slim_short)flclass->fDefaultParam.fQuality);
	PData_SetLoop(pdata, (slim_short)flclass->fDefaultParam.fLoop);
	PData_ClearParsedParams(pdata);
	PData_ClearParsedAttrs(pdata);
	PData_SetPixelMapInited(pdata, slim_false);
	PData_SetLoadingPixelMapInited(pdata, slim_false);
	PData_SetSubPixelMapInited(pdata, slim_false);
	PData_SetUpdated(pdata, slim_false);
	PData_InitializeArea(pdata);
	PData_InitializeLastWindow(pdata);
	PData_SetRectChanged(pdata, slim_false);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
	PData_SetZoomFactor(pdata, 1.0);
#endif
	PData_ClearState(pdata);
	PData_SetIsInline(pdata, slim_false);
	PData_SetFrameInterval(pdata, FL_FRAME_INTERVAL_MIN);
	PData_SetScrollOutPaused(pdata,slim_false);
	PData_SetRootContent(pdata, slim_nil);
	PData_SetPageSave(pdata, slim_false);
	PData_SetNetworkMode(pdata, SLIM_FLASHLITE_NETWORKMODE_ENABLE);
	PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_NOTMADE);
	PData_SetInterrupt(pdata, 0);
	PData_SetRevertState(pdata, 0);
	PData_SetFrameBuffer(pdata, slim_nil);
	PData_SetUserData(pdata, slim_nil);
	PData_SetRootContentLoaded(pdata, slim_false);
	PData_SetImageDecoder(pdata, slim_nil);
	PData_SetDecodingImage(pdata, slim_nil);
	PData_SetCanMemState(pdata, slim_true);
	PData_SetContentVer(pdata, 0);

	PData_SetScale(pdata, FLASHLITE_PARAM_SCALE_SHOWALL);
	PData_SetAlign(pdata, FLASHLITE_PARAM_ALIGN_M);
	PData_SetOriginalWidth(pdata, 0);
	PData_SetOriginalHeight(pdata, 0);
	PData_SetBase(pdata, slim_nil);
	PData_SetScriptAccess(pdata, FLASHLITE_PARAM_SCRIPTACCESS_SAMEDOMAIN);
	PData_SetFlashVars(pdata, slim_nil);
	PData_SetSourceSWF(pdata, slim_nil);
	PData_SetObjectId(pdata, slim_nil);
	PData_SetWMode(pdata, FLASHLITE_PARAM_WMODE_OPAQUE);
	PData_SetMaxVideoFrames(pdata, 0);
	PData_SetOriginalFrameInterval(pdata, 0);

	instance->pdata = pdata;

	return NPERR_NO_ERROR;
	
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
msoqueue_fail:
	TSpecList_Finalize(PData_ImageList(pdata));
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
imagelist_fail:
	TSpecList_Finalize(PData_URLCacheList(pdata));
urlcache_fail:
	TSpecList_Finalize(PData_URLInfoList(pdata));
urlinfo_fail:
	TSpecList_Finalize(PData_StreamList(pdata));
stream_fail:
	NPN_MemFree(pdata);
	return NPERR_OUT_OF_MEMORY_ERROR;
}

static void
FlashLite_DestroyPData(NPP instance)
{
	TFlashLitePData*	pdata;

	pdata = NPP2PData(instance);
	if (!pdata) {
		return;
	}

#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
	TSpecList_Finalize(PData_MSOQueue(pdata));
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
	TSpecList_Finalize(PData_ImageList(pdata));
	TSpecList_Finalize(PData_URLCacheList(pdata));
	TSpecList_Finalize(PData_URLInfoList(pdata));
	TSpecList_Finalize(PData_StreamList(pdata));
	if(PData_SubPixelMapInited(pdata)) {
		TWWWPixelMap_UnlockPixel(PData_SubPixelMap(pdata));
		TWWWPixelMap_Finalize(PData_SubPixelMap(pdata));
	}
	if (PData_LoadingPixelMapInited(pdata)) {
		TWWWPixelMap_UnlockPixel(PData_LoadingPixelMap(pdata));
		TWWWPixelMap_Finalize(PData_LoadingPixelMap(pdata));
	}
	if (PData_MetaParamsInit(pdata)) {
		TFLMetadataParams_Finalize(PData_MetaParams(pdata));
	}
	if (PData_Base(pdata)) {
		TString_Delete(PData_Base(pdata));
	}
	if (PData_FlashVars(pdata)) {
		TString_Delete(PData_FlashVars(pdata));
	}
	if (PData_SourceSWF(pdata)) {
		TString_Delete(PData_SourceSWF(pdata));
	}
	if (PData_ObjectId(pdata)) {
		TString_Delete(PData_ObjectId(pdata));
	}
	slim_memset(pdata, 0, sizeof(TFlashLitePData));
	NPN_MemFree(pdata);
	instance->pdata = slim_nil;
}


static slim_int
FlashLite_NewPlayer(NPP instance)
{
	TFlashLitePData*	pdata;
	TFlashLiteClass*	flclass;
	TFlashObject*		object;
	slim_char*			pool;
	slim_int			pool_size;
	slim_int			mem_err;
	slim_int			state;

	SLIM_ASSERT(instance);
	pdata = NPP2PData(instance);
	SLIM_ASSERT(pdata);
	
	/* create memory pool */
	pool = slim_nil;
	state = PData_PlayState(pdata);
	if (state == SLIM_FLASHLITE_STATE_UNREADIED || state == SLIM_FLASHLITE_STATE_NOTMEMALLOC) {
		mem_err = FlashLite_CreateMemoryPool(instance, &pool_size, &pool);
	} else {
		SLIM_ASSERT(slim_false);
		return SLIM_FLASHLITE_E_NG;
	}

	/* Create Flash Player */
	if (mem_err == SLIM_FLASHLITE_E_OK) {
		flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
		object = TFlashLitePlugin_CreateFlashPlayer(instance, pool, pool_size);
		if (!object) {
			FlashLite_DeleteMemoryPool(instance, pool);
			pool = slim_nil;
			mem_err = SLIM_FLASHLITE_E_NG;
		} else {
			PData_SetPlayerID(pdata, ++(flclass->fPlayerID));
		}
	} else {
		object = slim_nil;
		pool = slim_nil;
	}

	PData_SetFlashObject(pdata, object);
	PData_SetMemoryPool(pdata, pool);
	PData_SetMemoryPoolSize(pdata, pool_size);
	PData_SetInterrupt(pdata, TFlashLitePlugin_FIGetInterruptVariable(instance));

	switch (mem_err) {
	case SLIM_FLASHLITE_E_OK:
		PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_NOTPLAYING);
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_CREATEPLAYER);
		break;
	case SLIM_FLASHLITE_E_NG:
		return SLIM_FLASHLITE_E_NG;
	case SLIM_FLASHLITE_E_IOSLEEP:
		PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_NOTMEMALLOC);
		PData_SetCanMemState(pdata, slim_false);
		APA_KillTimer(instance);
		return SLIM_FLASHLITE_E_IOSLEEP;
	case SLIM_FLASHLITE_E_WOULDBLOCK:
		PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_NOTMEMALLOC);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		return SLIM_FLASHLITE_E_WOULDBLOCK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_FLASHLITE_E_NG;
	}

	return SLIM_FLASHLITE_E_OK;
}

static void
FlashLite_DestroyPlayer(NPP instance)
{
	TFlashLitePData*	pdata;
	TFlashObject*		object;
	void*				pool;
	TSpecList			*list;
	slim_pix			pix, next_pix;
	TFlashLiteURLInfo	*url_info;
	
	SLIM_ASSERT(instance);

	pdata = NPP2PData(instance);
	if (!pdata) {
		SLIM_ASSERT(slim_false);
		return;
	}

	object = PData_FlashObject(pdata);
	if (object){
		TFlashLitePlugin_FIDestroyPlayer(instance);
		PData_SetFlashObject(pdata, slim_nil);
		PData_SetInterrupt(pdata, slim_nil);
	}

	pool = PData_MemoryPool(pdata);
	if (pool) {
		FlashLite_DeleteMemoryPool(instance, pool);
		PData_SetMemoryPool(pdata, slim_nil);
		PData_SetMemoryPoolSize(pdata, 0);
	}

	APA_KillTimer(instance);
	
	list = NPP_URLInfoList(instance);
	pix = TSpecList_First(list);
	while (pix) {
		url_info =TSpecList_LockItem(list, pix);
		if (!url_info->fStreamID) {
			if (url_info->fURLItem.uGetURLCallInfo.url) {
				NPN_MemFree((void *)url_info->fURLItem.uGetURLCallInfo.url);
			}
			if (url_info->fURLItem.uGetURLCallInfo.postData) {
				NPN_MemFree((void *)url_info->fURLItem.uGetURLCallInfo.postData);
			}
		}
		TSpecList_UnlockItem(list, pix);
		next_pix = TSpecList_Next(list, pix);
		TSpecList_Remove(list, pix);
		pix = next_pix;
	}
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
	TFlashLitePlugin_NotifyMSO_RemoveAll(instance);
#endif
}

static slim_bool
FlashLite_IsSWFValid(NPP instance, int16 argc, char* argn[], char* argv[], slim_int* out_biImage)
{
	slim_bool	result = slim_true;
	
	TBrowser		*browser;
	TBrowserPane	*pane;
		
	TURLString	content_url_s;
	TURLString	pane_url_s;
	slim_int	arch_charset;
	slim_int	cont_charset;
	slim_int	err;
	slim_int	i;
	slim_char	*url;
	TString		url_s;

	content_url_s = slim_nil;
	*out_biImage = SLIM_BUILTINIMAGE_LOADING;

	/* Check Browser preference */
	browser = APA_Browser(instance);
	pane = APA_BrowserPane(instance);
	arch_charset = APA_ArchCharSet(instance);
	cont_charset = TBrowserPane_OriginalCharSet(pane);
	
	/* Check source URL */
	pane_url_s = APA_BaseURL(instance);
	url_s = NPP_SourceSWF(instance);

	if (url_s) {
		url = TString_Lock(NPP_SourceSWF(instance));
		err = slim_www_make_html_url(pane_url_s, url, slim_strlen(url), arch_charset,
									&browser->fURLSchemeInfoClass, pane, &content_url_s, &cont_charset);
		TString_Unlock(url_s);
		if (err != SLIM_E_OK) {
			*out_biImage = SLIM_FLASHLITE_BUILTINIMAGE_URLERROR;
			result = slim_false;
			goto final;
		}
	} else {
		for (i = 0; i < argc; i++) {
			if (slim_cs_streq_cs((slim_char *)argn[i], SLIM_T("src"))) {
				if (content_url_s == slim_nil && slim_strlen((slim_char *)argv[i]) > 0) {
					err = slim_www_make_html_url(pane_url_s, (slim_char *)argv[i],
												slim_strlen((slim_char *)argv[i]), arch_charset,
												&browser->fURLSchemeInfoClass, pane, &content_url_s, &cont_charset);
					if (err != SLIM_E_OK) {
						*out_biImage = SLIM_FLASHLITE_BUILTINIMAGE_URLERROR;
						result = slim_false;
						goto final;
					}
				}
			}
		}
	}

	/* Check host & scheme */
	if (content_url_s != slim_nil) {
#ifdef SLIM_FLASHLITE_CONFIG_DISABLE_REQUEST_SCHEME_NOHTTP
		if(!TURLString_IsHTTP(content_url_s) && !TURLString_IsHTTPS(content_url_s)) {
			*out_biImage = SLIM_FLASHLITE_BUILTINIMAGE_INVALID;
			result = slim_false;	
			goto final;
		}
#endif
#ifdef SLIM_FLASHLITE_CONFIG_CHECK_OWNURL_SCHEME
		if (!TURLString_EqualHost(content_url_s, pane_url_s)) {
			if (!(TURLString_IsHTTP(content_url_s) && TURLString_IsHTTP(pane_url_s))) {
				*out_biImage = SLIM_FLASHLITE_BUILTINIMAGE_INVALID;
				result = slim_false;
				goto final;
			}
		}
#endif
	} else {
		*out_biImage = SLIM_FLASHLITE_BUILTINIMAGE_INVALID;
		result = slim_false;
		goto final;
	}

final:
	if (content_url_s) {
		TURLString_Delete(content_url_s);
	}
	return result;
}

static slim_bool
FlashLite_SetRootContent(NPP instance, slim_int *out_biImage)
{
	TBrowserPane			*pane;
	TPageDepot				*depot;
	TNSPlugin_Instance		*ndata;
	TPageEmbed				*page_embed;
	TPageInclusion_NPStream *inclusion_npstream;
	slim_pix				pix;
	slim_bool				result = slim_true;

	pane = APA_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	ndata = (TNSPlugin_Instance*)instance->ndata;

	page_embed = TPageDepot_LocateItem(depot, ndata->fPageEmbedPix);
	pix = page_embed->fNPStreamInclusionPix;
	TPageDepot_UnlocateItem(depot, ndata->fPageEmbedPix);

	if (pix) {
		inclusion_npstream = TPageDepot_LocateItem(depot, pix);
		if (!inclusion_npstream->fBase.fContent) {
			*out_biImage = SLIM_BUILTINIMAGE_CORRUPT;
			result = slim_false;
		} else {
			NPP_SetRootContent(instance, inclusion_npstream->fBase.fContent);
		}
		TPageDepot_UnlocateItem(depot, pix);
	} else {
		*out_biImage = SLIM_FLASHLITE_BUILTINIMAGE_INVALID;
		result = slim_false;
	}

	if (!NPP_RootContent(instance)) {
		return slim_false;
	}
	return result;
}

static slim_bool
FlashLite_DisplayImage(NPP instance)
{
	TBrowserPane *pane;
	TBrowserWindow *window;
	
	pane = APA_BrowserPane(instance);
	window = TBrowserPane_BrowserWindow(pane);
	/* nf34 only? shiotsuka */
	if(TBrowserWindow_ImageDisables(window)){
		return slim_false;
	}
	return slim_true;

}

static slim_bool
FlashLite_InitializeFrameBuffer(NPP instance)
{
	TFlashLitePData		*pdata;
	TWWWPixelMap		*pixmap;
	TFlashLiteClass		*flclass;
	NPWindow			*window;
	slim_int			type;
	void				*buffer;
	unsigned short		format;
	TRect				rect;

	SLIM_ASSERT(instance);
	
	pdata = NPP2PData(instance);
	if (PData_PixelMapInited(pdata)) {
		FlashLite_FinalizeFrameBuffer(instance);
	}
	
	/* initialize pixelmap */
	pixmap = PData_PixelMap(pdata);
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	SLIM_ASSERT(flclass);
	type = flclass->fPixelMapType;
	format = flFI_GetDisplayFormat();
	switch (format) {
	case FI_DisplayFormat_RGB555_16:
		if (type != SLIM_WWWPIXMAP_ARGB16) {
			return slim_false;
		}
		break;
	case FI_DisplayFormat_RGB565_16:
		if (type != SLIM_WWWPIXMAP_RGB16) {
			return slim_false;
		}
		break;
	case FI_DisplayFormat_RGB444_16:
		if (type != SLIM_WWWPIXMAP_RGB12) {
			return slim_false;
		}
		break;
	case FI_DisplayFormat_RGB5515_16:
		if (type != SLIM_WWWPIXMAP_RGAB16) {
			return slim_false;
		}
		break;
	case FI_DisplayFormat_ARGB8888_32:
		if (type != SLIM_WWWPIXMAP_ARGB32 && type != SLIM_WWWPIXMAP_RGB32) {
			return slim_false;
		}
		break;
	case FI_DisplayFormat_RGB666_24:
	case FI_DisplayFormat_RGB666_32:
	case FI_DisplayFormat_None:
	default:
		/* Check Flash engine's pixel format! */
		SLIM_ASSERT(slim_false);
		break;
	}

	window = PData_NPWindow(pdata);
	TWWWPixelMap_Initialize(pixmap, &NPN_PixelMapClassPool(instance));
	TWWWPixelMap_SetType(pixmap, type);
	TWWWPixelMap_SetSize(pixmap, window->width-window->x, window->height-window->y);
	pixmap->fValidLines = pixmap->fHeight;
	if (!TWWWPixelMap_AllocPixels(pixmap)) {
		TWWWPixelMap_Finalize(pixmap);
		return slim_false;
	}
	TRect_SetXYWH(&rect, 0, 0, window->width, window->height);
	TWWWPixelMap_FillRect(pixmap, &rect, SLIM_COLOR_WHITE);
	buffer = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	PData_SetPixelMapInited(pdata, slim_true);
	TFlashLitePlugin_FISetFrameBuffer(instance, buffer, window);
	PData_SetFrameBuffer(pdata, buffer);
	FlashLite_NotifyProc(instance, 	SLIM_FLASHLITE_NOTIFYEX_SETFRAMEBUFFER);
	return slim_true;
}

static void
FlashLite_FinalizeFrameBuffer(NPP instance)
{
	TFlashLitePData		*pdata;
	
	pdata = NPP2PData(instance);
	if (PData_PixelMapInited(pdata)) {
		TWWWPixelMap_UnlockPixel(PData_PixelMap(pdata));
		TWWWPixelMap_Finalize(PData_PixelMap(pdata));
		PData_SetPixelMapInited(pdata, slim_false);
		PData_SetFrameBuffer(pdata, slim_nil);
	}
}

#define SLIM_FLASHLITE_VALIDITY_BUFFER_SIZE 0xFFFF /* must be 60KB-65535B */

static slim_bool
FlashLite_SetSWFDataBuffer(NPP instance, slim_byte *in_buf, slim_int in_len)
{
	slim_bool		res = slim_false;

	SLIM_ASSERT(in_len > 0);
	if (NPP_FlashObject(instance)) {
		TFlashLitePData *pdata;
		slim_byte		*vbuf;
		struct FI_SWFInfo swfinfo;
		slim_int		err;
		slim_byte		*info_buf;

		pdata = NPP2PData(instance);

		vbuf = NPN_MemAlloc(SLIM_FLASHLITE_VALIDITY_BUFFER_SIZE);
		if (vbuf != slim_nil) {
			err = flFI_CheckSWFDataBufferValidity(in_buf, in_len, vbuf, SLIM_FLASHLITE_VALIDITY_BUFFER_SIZE);
			if (err != SLIM_FLASHLITE_VALIDITY_NG && err != SLIM_FLASHLITE_VALIDITY_NOMEMORY) {
				res = (slim_bool)TFlashLitePlugin_FISetSWFDataBuffer(instance, in_buf, in_len, (slim_short)NPP_IsInline(instance));
			} else {
				SLIM_DP(("Call NotifyProc(SLIM_FLASHLITE_NOTIFYEX_INVALID_SWF"));
				FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_INVALID_SWF);
			}
			NPN_MemFree(vbuf);
		} else {
			return slim_false;
		}
		if (res) {
			PData_SetSWFDataSet(pdata, slim_true);
			info_buf = NPN_MemAlloc(SLIM_FLASHLITE_VALIDITY_BUFFER_SIZE);
			if (info_buf != slim_nil) {
				err = flFI_GetSwfInfo(in_buf, in_len, info_buf, SLIM_FLASHLITE_VALIDITY_BUFFER_SIZE, &swfinfo);
				if(err == FLASHLITE_GET_SWFINFO_OK) {
					PData_SetContentVer(pdata, swfinfo.version);
					PData_SetOriginalWidth(pdata, swfinfo.xmax - swfinfo.xmin);
					PData_SetOriginalHeight(pdata, swfinfo.ymax - swfinfo.ymin);
					TFlashLitePlugin_FISetDisplayRect(instance);
				} else {
					PData_SetContentVer(pdata, FLASHLITE_GET_SWFINFO_NG);
					PData_SetOriginalWidth(pdata, 0);
					PData_SetOriginalHeight(pdata, 0);
				}
				NPN_MemFree(info_buf);
			} else {
				return slim_false;
			}
			FlashLite_NotifyProc(instance,SLIM_FLASHLITE_NOTIFYEX_SETSWFDATABUFFER);
		}
	}
	return res;
}

static slim_bool
FlashLite_CreateInstanceNumInfo(NPP instance)
{
	TFlashLiteClass				*flclass;
	TSpecList					*list;
	slim_pix					pix;
	TFlashLiteInstanceNumInfo	*info, new_item;
	TBrowserPane				*pane;
	TBrowserWindow				*browser_window;
	slim_bool					res;

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (flclass->fInstanceMaxNum <=0) {
		return slim_false;
	}

	list = &(flclass->fInstanceList);
	pix = TSpecList_First(list);

	pane = APA_BrowserPane(instance);
	browser_window = TBrowserPane_BrowserWindow(pane);
	new_item.fBrowserWindow = browser_window;
	new_item.fInstanceNum = 1;

	while (pix != slim_pix_nil) {
		info = TSpecList_LocateItem(list, pix);
		if (info->fBrowserWindow == browser_window) {
			if (info->fInstanceNum < flclass->fInstanceMaxNum) {
				++(info->fInstanceNum);	/* create instance */
				res = slim_true;
			} else {
				res = slim_false;	/* DO NOT create instance */
			}
			TSpecList_UnlocateItem(list, pix);
			return res;
		} else {
			TSpecList_UnlocateItem(list, pix);
			pix = TSpecList_Next(list, pix);
		}
	}
	pix = TSpecList_Append(list, &new_item);
	if (pix == slim_pix_nil) {
		return slim_false;
	}

	return slim_true;
}

static void
FlashLite_DeleteInstanceNumInfo(NPP instance)
{
	TFlashLiteClass				*flclass;
	TSpecList					*list;
	slim_pix					pix;
	TFlashLiteInstanceNumInfo	*info;
	TBrowserPane				*pane;
	TBrowserWindow				*browser_window;

	pane = APA_BrowserPane(instance);
	browser_window = TBrowserPane_BrowserWindow(pane);

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (flclass->fInstanceMaxNum <=0) {
		return;
	}

	list = &(flclass->fInstanceList);
	pix = TSpecList_First(list);

	while (pix != slim_pix_nil) {
		info = TSpecList_LocateItem(list, pix);
		if (info->fBrowserWindow == browser_window) {
			--(info->fInstanceNum);	/* destroy instance */
			TSpecList_UnlocateItem(list, pix);
			if (info->fInstanceNum == 0) {
				TSpecList_Remove(list, pix);
			}
			return;
		} else {
			TSpecList_UnlocateItem(list, pix);
			pix = TSpecList_Next(list, pix);
		}
	}
}

static slim_int
FlashLite_DetermineCacheMode(NPP instance, const char *in_url)
{
	TFlashLiteClass	*flclass;
	TSpecList		*list;
	slim_pix		pix;
	TURLString		*url_s, new_url;
	TBrowserPane	*pane;
	
	list = PData_URLCacheList(NPP2PData(instance));
	pix = TSpecList_First(list);
	while (pix) {
		url_s = (TURLString *)TSpecList_LockItem(list, pix);
		if (TURLString_CompareSS(*url_s, (slim_char *)in_url, slim_strlen((slim_char *)in_url), 
			SLIM_URLSS_CMP_SCHEME | SLIM_URLSS_CMP_HOST | SLIM_URLSS_CMP_PORT | SLIM_URLSS_CMP_PATH | SLIM_URLSS_CMP_QUERY)) {
			TSpecList_UnlockItem(list, pix);
			return SLIM_CONTENT_CACHE_USEDEFAULT;
		}
		TSpecList_UnlockItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
	
	new_url = URLString_NewCS((slim_char *)in_url);
	if (new_url) {
		TSpecList_Append(list, &new_url);
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	pane = APA_BrowserPane(instance);
	if ((TBrowserPane_By(pane) & SLIM_CONTENT_BY_RELOAD) &&
		!(flclass->fPref.fCacheFlag & SLIM_FLASHLITE_CACHE_PREF_IGNORE_BY_RELOAD)) {
		return SLIM_CONTENT_CACHE_NOCACHE;
	} else {
		return SLIM_CONTENT_CACHE_USEDEFAULT;
	}
}

static void
FlashLite_FinalizeURLCache(NPP instance)
{
	TSpecList		*list;
	slim_pix		pix;
	TURLString		*url_s;
	
	list = PData_URLCacheList(NPP2PData(instance));
	pix = TSpecList_First(list);
	while (pix) {
		url_s = (TURLString *)TSpecList_LockItem(list, pix);
		TURLString_Delete(*url_s);
		TSpecList_UnlockItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
}

static void
FlashLite_ResetPData(NPP instance)
{
	TFlashLitePData	*pdata;
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
	slim_int		FocusState;
#endif
	pdata = NPP2PData(instance);
	
	PData_SetSWFDataSet(pdata, slim_false);
	PData_SetUpdated(pdata, slim_false);
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
	FocusState = PData_FocusOutlineState(pdata);
	PData_ClearState(pdata);
	PData_SetFocusOutlineState(pdata,FocusState);
#else
	PData_ClearState(pdata);
#endif
	PData_SetScrollOutPaused(pdata,slim_false);
	PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_NOTMADE);
	PData_SetInterrupt(pdata, 0);
	PData_SetRevertState(pdata, 0);
}

static slim_bool
FlashLite_ReloadSWF(NPP instance)
{
	TContent		content;
	slim_byte		*buf;
	slim_int		len;
	slim_vhandle	handle;
	slim_bool		res;

	content = NPP_RootContent(instance);
	if (!content) {
		return slim_false;
	}

	handle = TContent_Content(content);
	buf = (slim_byte *)slim_vhandle_lock(handle);
	len = TContent_CurrentLength(content);
	res = FlashLite_SetSWFDataBuffer(instance, buf, len);
	if (res) {
		PData_SetSWFDataSet(NPP2PData(instance), slim_true);
	}
	slim_vhandle_unlock(handle);
	return res;
}

static slim_bool
FlashLite_StartPlayer(NPP instance)
{
	TFlashLitePData	*pdata;
	unsigned short	res;
	TFlashLiteClass	*flclass;

	pdata = NPP2PData(instance);
	if (PData_FlashObject(pdata)) {
		flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
		if (flclass->fCustomBeforeFirstDoplayProc != slim_nil) {
			(*flclass->fCustomBeforeFirstDoplayProc)(instance);
		}
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_ENTER_DOPLAY);
		res = TFlashLitePlugin_FIDoPlay(instance, slim_false);
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_EXIT_DOPLAY);
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_DOPLAY);
		if (res & FI_FrameBufferUpdated) {
			PData_SetUpdated(pdata, slim_true);
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_PROCESSED);
			PData_SetRectChanged(pdata, slim_false);
			return slim_true;
		} else if ((res & FI_DoPlayCompositeFlagsMask) == FI_SystemInterrupt) {
			PData_SetUpdated(pdata, slim_false);
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_PROCESSING);
			return slim_true;
		}
		PData_SetUpdated(pdata, slim_false);
		PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
		return slim_true;
	}
	return slim_false;
}

static unsigned short
FlashLite_ConvertKeyCode(NPP instance, slim_int in_keycode)
{
	TFlashLiteClass*	flclass;
	slim_int			config;
	unsigned short		ret;
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	config = flclass->fPlayerConfig;
	
	switch (in_keycode) {
	case SLIM_VK_DOWN:
		if (config & PLAYERCONFIG_NAVI_MASK) {
			ret = FI_KEY_DOWN;
		} else {
			ret = FI_KEY_FORWARD;
		}
		break;
	case SLIM_VK_UP:
		if (config & PLAYERCONFIG_NAVI_MASK) {
			ret = FI_KEY_UP;
		} else {
			ret = FI_KEY_BACKWARD;
		}
		break;
	case SLIM_VK_LEFT:
		ret = FI_KEY_LEFT;
		break;
	case SLIM_VK_RIGHT:
		ret = FI_KEY_RIGHT;
		break;
	case SLIM_VK_ENTER:
		ret = FI_KEY_SELECT;
		break;
	case SLIM_VK_NUMBER_SIGN:
		ret = FI_KEY_HASH;
		break;
	case SLIM_VK_ASTERISK:
		ret = FI_KEY_ASTERISK;
		break;
	case SLIM_VK_0:
	case SLIM_VK_1:
	case SLIM_VK_2:
	case SLIM_VK_3:
	case SLIM_VK_4:
	case SLIM_VK_5:
	case SLIM_VK_6:
	case SLIM_VK_7:
	case SLIM_VK_8:
	case SLIM_VK_9:
		ret = (unsigned short)(in_keycode & ~SLIM_VKBASE);
		break;
	default:
		ret = 0;
		break;
	}
	return ret;
}

/**
 * Sets cursor shape
 *
 * @param instance Pointer to plug-in instance
 * @param in_x x-coordinate of mouse event
 * @param in_y y-coordinate of mouse event
 * @retval None
 *
 * This function gives notification of cursor shape change.
 */
static void
FlashLite_SetCursorShape(NPP instance, slim_int in_x, slim_int in_y)
{
	TFlashLiteClass	*flclass;
	slim_int hitpoint;
#if ((SLIM_VERSION_MAJOR <= 3) && (SLIM_VERSION_MINOR <= 3)) /* version is 3.3 or before */
	slim_int cursor_type;
	TBrowserPane *pane;
	TAWSPane aws_pane;
	TAWSInterface *awsif;
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	hitpoint = TFlashLitePlugin_FIDoHitTest(instance, in_x, in_y);

	switch (hitpoint) {
	case FI_NullHitPoint:
		cursor_type = flclass->fPref.fCursorShapeNull;
		break;
	case FI_ButtonHitPoint:
		cursor_type = flclass->fPref.fCursorShapeButton;
		break;
	case FI_EditTextHitPoint:
		cursor_type = flclass->fPref.fCursorShapeText;
		break;
	default: 
		SLIM_ASSERT(slim_false);
		return;
	}
	
	pane = APA_BrowserPane(instance);
	aws_pane = TBrowserPane_AWSPane(pane);
	awsif = pane->fBrowserWindow->fAWSInterface;
	
	if (awsif && awsif->fSetCursorProc) {
		(awsif->fSetCursorProc)(aws_pane, cursor_type, slim_nil);
	}
#else /* version is 3.4 or later */
	slim_int cursor_type;
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	hitpoint = TFlashLitePlugin_FIDoHitTest(instance, in_x, in_y);

	switch (hitpoint) {
	case FI_NullHitPoint:
		cursor_type = flclass->fPref.fCursorShapeNull;
		break;
	case FI_ButtonHitPoint:
		cursor_type = flclass->fPref.fCursorShapeButton;
		break;
	case FI_EditTextHitPoint:
		cursor_type = flclass->fPref.fCursorShapeText;
		break;
	default: 
		SLIM_ASSERT(slim_false);
		return;
	}
	
	APA_SetCursorShape(instance, cursor_type, slim_nil);
#endif
}

static slim_bool
FlashLite_ResizePixmap(NPP instance, TWWWPixelMap* inout_pix, slim_int dst_width, slim_int dst_height)
{
	TWWWPixelMap temp_pix;
	slim_bool res;

	if (dst_width <= 0 || dst_height <= 0) {
		return slim_false;
	}

	res = TWWWPixelMap_InitializePixelMap(&temp_pix, inout_pix->fPixelMapType, inout_pix->fWidth, inout_pix->fHeight, inout_pix);
	if (res) {
		TWWWPixelMap_UnlockPixel(inout_pix);
		TWWWPixelMap_Finalize(inout_pix);
		res = TWWWPixelMap_InitializePixelMap(inout_pix, inout_pix->fPixelMapType, dst_width, dst_height, &temp_pix);
		TWWWPixelMap_Finalize(&temp_pix);
		TWWWPixelMap_LockPixel(inout_pix, slim_nil, slim_nil);
	}
	return res;
}

slim_bool
FlashLite_RetryCreatePlayer(NPP instance)
{
	TFlashLitePData *pdata;
	TContent		content;
	TRect			r;
	NPWindow		*npwindow;
	TFlashLiteClass*	flclass;
			
	FlashLite_ResetPData(instance);
	pdata = NPP2PData(instance);

	SLIM_ASSERT(TSpecList_IsEmpty(PData_StreamList(pdata)));

	if( !APA_BrowserPane(instance)->fPageLayout.fPageEditor.fContextRoot ){
		goto set_corrupt;
	}

	if (PData_RootContentLoaded(pdata)) {
		content = PData_RootContent(pdata);
		if (content) {
			if (TContent_IsAbort(content) || TContent_IsError(content)) {
				if (TContent_CurrentLength(content) <= 0) {
					goto set_corrupt;
				}
			}
		} else {
			goto set_corrupt;
		}
	}

	switch(FlashLite_NewPlayer(instance)){
	case SLIM_FLASHLITE_E_OK:
		break;
	case SLIM_FLASHLITE_E_WOULDBLOCK:
	case SLIM_FLASHLITE_E_IOSLEEP:
		return slim_false;
	case SLIM_FLASHLITE_E_NG:
		goto set_corrupt;
	default:
		SLIM_ASSERT(slim_false);
		goto set_corrupt;
	}

	FlashLite_SetParams(instance);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
	FlashLite_SetContainerSecurityContext(instance);
#endif

	if(PData_RootContentLoaded(pdata)){
		if(!FlashLite_ReloadSWF(instance)){
			goto set_corrupt;
		}
	}
	
	if (TFlashLitePlugin_FISetDisplayRect(instance) != SLIM_FLASHLITE_SET_DISPLAYRECT_OK) {
		goto set_corrupt;
	}

	if (!FlashLite_InitializeFrameBuffer(instance)) {
		goto set_corrupt;
	}

	if (!PData_RootContentLoaded(pdata)) {
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		return slim_true;
	}

	if (!FlashLite_StartPlayer(instance)) {
		PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
		goto set_corrupt;
	}

	/* Update screen */
	if (PData_Updated(pdata)) {
		npwindow = PData_NPWindow(pdata);
		if (npwindow) {
			TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
			APA_InvalRect(instance, npwindow->window, &r);
			APA_UpdateWindow(instance, npwindow->window);
		}
	}

	FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	if (flclass->fCustomRetryCreatePlayerProc != slim_nil) {
		if (!(*flclass->fCustomRetryCreatePlayerProc)(instance)) {
			goto set_corrupt;
		}
	}

	return slim_true;

set_corrupt:
	FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);

	APA_KillTimer(instance);
	return slim_false;
}

void
FlashLite_DoPlayProc(NPP instance)
{
	TFlashLitePData	*pdata;
	TRect			rect;
	NPWindow		*npwindow;
	unsigned short	res;
	slim_short		interrupt;
	TFlashLiteClass *flclass;
	struct FI_Rect	dirty;

	SLIM_ASSERT(instance);

	pdata = NPP2PData(instance);
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (PData_FirstDoPlayState(pdata) == FIRSTDOPLAY_PROCESSED) {
		res = FI_FrameBufferUpdated;
	} else {
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_ENTER_DOPLAY);
		res = TFlashLitePlugin_FIDoPlay(instance, slim_false);
		if (PData_Interrupt(pdata)) {
			interrupt = *(PData_Interrupt(pdata));
			if(interrupt){
				PData_SetRevertState(pdata, PData_PlayState(pdata));
				PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_HALTING);
				PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_INTERRUPTED);
			}
		}
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_EXIT_DOPLAY);
	}
	
	if (res & FI_FrameBufferUpdated) {
		if (PData_FirstDoPlayState(pdata) == FIRSTDOPLAY_CALLED) {
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_PROCESSED);
			PData_SetRectChanged(pdata, slim_false);
		}
		PData_SetUpdated(pdata, slim_true);
		npwindow = PData_NPWindow(pdata);
		if (npwindow) {
			if (flFI_GetDirtyRect(NPP_FlashObject(instance), &dirty)) {
				TRect_SetXYXY(&rect, dirty.xmin, dirty.ymin, dirty.xmax + 1, dirty.ymax + 1);
				APA_InvalRect(instance, npwindow->window, &rect);
				APA_UpdateWindow(instance, npwindow->window);
			}
		}
	} else if ((res & FI_DoPlayCompositeFlagsMask) == FI_FrameBufferNotUpdated) {
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
		if (PData_FocusOutlineState(pdata) == FOCUSOUTLINE_DRAWING &&
			!FlashLite_IsDrawFocusOutline(instance))
		{
			PData_SetUpdated(pdata, slim_true);
			PData_SetFocusOutlineState(pdata, FOCUSOUTLINE_NOTDRAWING);
			npwindow = PData_NPWindow(pdata);
			if (npwindow) {
				TRect_SetXYWH(&rect, 0, 0, npwindow->width, npwindow->height);
				APA_InvalRect(instance, npwindow->window, &rect);
				APA_UpdateWindow(instance, npwindow->window);
			}
		}
#endif
	} else {
		PData_SetUpdated(pdata, slim_false);
	}

	if (flclass->fCustomAfterDoplayProc){
		(*flclass->fCustomAfterDoplayProc)(instance);
	}

	if (PData_FirstDoPlayState(pdata) == FIRSTDOPLAY_PROCESSING) {
		if (res & FI_FrameBufferUpdated) {
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_PROCESSED);
			PData_SetRectChanged(pdata, slim_false);
		} else if ((res & FI_DoPlayCompositeFlagsMask) != FI_SystemInterrupt) {
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
		}
	}
}

static void
FlashLite_StreamProgress(NPP instance)
{
	struct FI_NetworkBufferInfo *info, *next;
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix, pix2;
	slim_vhandle		handle;
	slim_byte			*buf;
	slim_int			len;

	pdata = NPP2PData(instance);
	list = PData_StreamList(pdata);
	pix = TSpecList_First(list);

	while (pix != slim_pix_nil) {
		flstream = TSpecList_LockItem(list, pix);
		if (flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_SEEK_READY) {
			info = &flstream->fBufferInfo;
			if (info->pBuffer != slim_nil && info->maxBufSize > info->dataSize) {
				len = SLIM_MIN(info->maxBufSize - info->dataSize, flstream->fContentLength - flstream->fOffset);
				if (len > 0) {
					handle = TContent_Content(flstream->fContent);
					buf = (slim_byte *)slim_vhandle_lock(handle);
					slim_memcpy(info->pBuffer + info->dataSize, buf + flstream->fOffset, len);
					info->dataSize += len;
					flstream->fOffset += len;
					slim_vhandle_unlock(handle);
				} else {
					TSpecList_UnlockItem(list, pix);
					pix = TSpecList_Next(list, pix);
					continue;
				}

				if (info->maxBufSize == info->dataSize || flstream->fOffset == flstream->fContentLength) {
					flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_DATALOADING;
					next = flFI_URLStreamDataLoaded(PData_FlashObject(pdata), flstream->fStreamID, info);
					if (flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE) {
						TSpecList_UnlockItem(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
						FlashLite_DoPlayProc(instance);
#endif
						pix2 = TSpecList_Next(list, pix);
						TSpecList_Remove(list, pix);
						pix = pix2;
						continue;
					}
					flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_SEEK_READY;
					if (next && next->pBuffer) {
						next->dataSize = 0; /* Ugh! Flash engine doesn't set */
						flstream->fBufferInfo = *next;
					} else {
						flstream->fBufferInfo.pBuffer = slim_nil;
						flstream->fBufferInfo.maxBufSize = 0;
						flstream->fBufferInfo.dataSize = 0;
					}
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
					TSpecList_UnlockItem(list, pix);
					FlashLite_DoPlayProc(instance);
					pix = TSpecList_Next(list, pix);
					continue;
#endif
				}
			}
		}
		TSpecList_UnlockItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
}

NPError
flNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TBrowserPane	*pane, *rootpane;
	TBrowserWindow	*browserwindow;
	slim_int		biImage;
	slim_int		length;
	TFlashLiteClass	*flclass;
	NPError			res;

	if (FlashLite_NewPData(instance) == NPERR_OUT_OF_MEMORY_ERROR) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (flclass->fCustomAfterInitPDataProc) {
		res = (*flclass->fCustomAfterInitPDataProc)(instance);
		if (res != NPERR_NO_ERROR) {
			FlashLite_DestroyPData(instance);
			return res;
		}
	}

	/* Parse OBJECT, EMBED, PARAM tag */
	FlashLite_ParseParams(instance, argc, argn, argv);

	/* Check inline mode before SLIM_FLASHLITE_NOTIFYEX_NPPNEW */
	pane = APA_BrowserPane(instance);
	browserwindow = TBrowserPane_BrowserWindow(pane);
	rootpane = TBrowserWindow_RootPane(browserwindow);
	if (mode != NP_FULL || pane != rootpane) {
		NPP_SetIsInline(instance, slim_true);
	} else {
		NPP_SetIsInline(instance, slim_false);
	}

	if (FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_NPPNEW) != SLIM_E_OK) {
		FlashLite_DestroyPData(instance);
		return NPERR_GENERIC_ERROR;
	}

	if (!FlashLite_IsSWFValid(instance, argc, argn, argv, &biImage)) {
		goto set_corrupt;
	}
	if (!NPP_SourceSWF(instance) && !FlashLite_SetRootContent(instance, &biImage)) {
		goto set_corrupt;
	}

	if (!NPP_SourceSWF(instance)) {
		length = TContent_ContentLength(NPP_RootContent(instance));

		if (length > 0 && length > flclass->fContentSizeLimit) {
			FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);
			FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_CONTENT_SIZE_OVER);
			SLIM_DP(("flNPP_New: Content size over --- size=%d, limit=%d", length, flclass->fContentSizeLimit));
			return NPERR_NO_ERROR;
		}
	}

	if (NPP_IsInline(instance)) {
		if (!FlashLite_DisplayImage(instance)) {
			goto set_corrupt;
		} else if (!FlashLite_CreateInstanceNumInfo(instance)) {
			biImage = SLIM_FLASHLITE_BUILTINIMAGE_MAXINSTANCE;
			goto set_corrupt;
		} 
	} else {
#ifdef SLIM_FLASHLITE_CONFIG_INTERACTIVE_ALLWAYS_ENABLE
#else
		if (!FlashLite_DisplayImage(instance)) {
			goto set_corrupt;
		}
#endif
	}

	if (TContent_CheckMultiContentClassID(pane->fContent, SLIM_MULTICONT_CLSID_PAGESAVE)) {
		NPP_SetPageSave(instance, slim_true);
		TFlashLitePlugin_SetNetworkMode(instance, SLIM_FLASHLITE_NETWORKMODE_CONFIRM);
	}

	/*SLIM_FLASHLITE_NOTIFYEX_CREATEPLAYER in FlashLite_NewPlayer()*/
	/* if Define SLIM_FLASHLITE_IOSLEEP, it create player is skip */
	if (NPP_CanMemState(instance)) {
		if (FlashLite_NewPlayer(instance) == SLIM_FLASHLITE_E_NG) {
			biImage = SLIM_BUILTINIMAGE_CORRUPT;
			goto set_corrupt;
		}
	}
	/**/

	if(FlashLite_SetBuiltinImage(instance, NPP_LoadingPixelMap(instance), SLIM_FLASHLITE_BUILTINIMAGE_LOADING)) {
		NPP_SetLoadingPixelMapInited(instance, slim_true);
	}else{
		NPP_SetLoadingPixelMapInited(instance, slim_false);
	}

	FlashLite_SetParams(instance);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
	FlashLite_SetContainerSecurityContext(instance);
#endif

	if (NPP_SourceSWF(instance)) {
		NPN_GetURLNotifyEx(instance, (const char *)TString_Lock(NPP_SourceSWF(instance)), slim_nil, slim_nil,
							slim_nil, slim_false, slim_false, slim_true);
		TString_Unlock(NPP_SourceSWF(instance));
	}

	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
	return NPERR_NO_ERROR;
	
set_corrupt:
	if ( !FlashLite_DisplayImage(instance) ) {
		biImage = SLIM_FLASHLITE_BUILTINIMAGE_NOIMAGE;
	}
	FlashLite_SetCorrupt(instance, biImage);
	return NPERR_NO_ERROR;
}

NPError
flNPP_Destroy(NPP instance, NPSavedData** save)
{
	SLIM_ASSERT(instance);

	APA_KillTimer(instance);

	FlashLite_DestroyPlayer(instance);
	FlashLite_FinalizeFrameBuffer(instance);
	FlashLite_FinalizeURLCache(instance);
	FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_NPPDESTROY);
	FlashLite_DestroyPData(instance);
	FlashLite_DeleteInstanceNumInfo(instance);

	return NPERR_NO_ERROR;
}

void
flNSPlugin_Progress(NPP instance)
{
	TFlashLitePData	*pdata;
	TContent		root;
	TRect			*area, view;
	TFlashObject	*object;
	slim_word		frames;
	slim_int		state;

	SLIM_ASSERT(instance);

	pdata = NPP2PData(instance);
	area = PData_Area(pdata);
	state = PData_PlayState(pdata);

	if (state == SLIM_FLASHLITE_STATE_INTERRUPTED ||
		state == SLIM_FLASHLITE_STATE_CORRUPT ||
		state == SLIM_FLASHLITE_STATE_PAUSED)
	{
		APA_KillTimer(instance);
		return;
	}

	if (state == SLIM_FLASHLITE_STATE_NOTMEMALLOC) {
		if (!PData_CanMemState(pdata)) {
			APA_KillTimer(instance);
			return;
		}
		FlashLite_RetryCreatePlayer(instance);
		return;
	}

	if (!FlashLite_GetWindowRect(instance, area)) {
		return;
	}

	if (state != SLIM_FLASHLITE_STATE_PLAYING &&
		state != SLIM_FLASHLITE_STATE_NOTPLAYING)
	{
		return;
	}

	if (!PData_IsSWFDataSet(pdata)) {
		root = PData_RootContent(pdata);
		if (root && (TContent_IsAbort(root) || TContent_IsError(root))) {
			if (TContent_CurrentLength(root) <= 0) {
				FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);
			}
		}
		return;
	}

	if (PData_FirstDoPlayState(pdata) == FIRSTDOPLAY_NOTREADY) {
		return;
	}

	object = NPP_FlashObject(instance);
	frames = NPP_MaxVideoFrames(instance);
	if (object && (frames & FLASHLITE_NEED_SET_MAX_VIDEO_FRAMES)) {
		NPP_SetMaxVideoFrames(instance, frames & ~FLASHLITE_NEED_SET_MAX_VIDEO_FRAMES); 
		flFI_SetMaxVideoFramesToProcess(object, NPP_MaxVideoFrames(instance)); 
	}

#ifdef SLIM_FLASHLITE_CONFIG_USE_NETFRONT_IMAGE_DECODER
	FlashLite_DecodeImageProgress(instance);
#endif

	FlashLite_StreamProgress(instance);

	/* check scroll-out*/
	FlashLite_GetViewportRect(instance, &view);
	if (!FlashLite_IntersectRect(instance, area, &view)) {
		if (state == SLIM_FLASHLITE_STATE_PLAYING) {
			TFlashLitePlugin_FIPause(instance);
			PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_PAUSED);
			PData_SetScrollOutPaused(pdata, slim_true);
			SLIM_DP(("pause: 0x%08x", instance));	/* scroll-out*/
		}
		APA_KillTimer(instance);
		return;
	}

#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
	TFlashLitePlugin_FINotifySharedObjectStatus(instance);
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/

	if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_PLAYING){
#ifdef SLIM_FLASHLITE_CONFIG_USE_FRAMEINTERVAL_MIN
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
#else
		FlashLite_SetTimer(instance, NPP_FrameInterval(instance));
#endif
	} else {
		APA_KillTimer(instance);
	}

	FlashLite_DoPlayProc(instance);
}

NPError
flNPP_SetWindow(NPP instance, NPWindow* window)
{
	TFlashLitePData*	pdata;
	TWWWPixelMap		*pixmap;
	TWWWPixelMap		*subpixmap;
	slim_bool			res;
	TRect				rect;
	TRect				*last_window;
	
	if (!instance || !window) {
		return NPERR_GENERIC_ERROR;
	}
	
	pdata = NPP2PData(instance);
	PData_SetNPWindow(pdata, window);
	last_window = PData_LastWindow(pdata);

	FlashLite_GetWindowRect(instance, PData_Area(pdata));	/*Check Area in NSPlugin_OnPaint()*/

	switch (PData_PlayState(pdata)) {
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_FINISHED:
	case SLIM_FLASHLITE_STATE_PAUSED:
	case SLIM_FLASHLITE_STATE_STOPPED:
		break;
	case SLIM_FLASHLITE_STATE_PLAYING:
		if (PData_FirstDoPlayState(pdata) == FIRSTDOPLAY_FINISHED) {
			break;
		}
		/* fall through */
	default:
		if (window->window == slim_nil || last_window->fHeight <= 0 || last_window->fWidth <= 0) {
			break;
		}
		if (window->height == (uint32)last_window->fHeight && window->width == (uint32)last_window->fWidth) {
			break;
		}
		if (PData_PixelMapInited(pdata)) {
			pixmap = PData_PixelMap(pdata);
			subpixmap = PData_SubPixelMap(pdata);
			if(!PData_SubPixelMapInited(pdata)) {
				pixmap->fValidLines = pixmap->fHeight;
				res = TWWWPixelMap_InitializePixelMap(subpixmap, pixmap->fPixelMapType, window->width, window->height, pixmap);
				if (res) {
					subpixmap->fValidLines = subpixmap->fHeight;
					PData_SetSubPixelMapInited(pdata, slim_true);
					PData_SetUpdated(pdata, slim_false);
					TWWWPixelMap_LockPixel(subpixmap, slim_nil, slim_nil);
				}
			} else if(subpixmap->fWidth != window->width || subpixmap->fHeight != window->height) {
				FlashLite_ResizePixmap(instance, subpixmap, window->width, window->height);
				subpixmap->fValidLines = subpixmap->fHeight;
			}
		}
	}

	if (!PData_FlashObject(pdata)) {
		TRect_SetXYWH(PData_LastWindow(pdata), 0, 0, window->width, window->height);
		goto fin;
	}

	if (window->window) {
		if (window->height == (uint32)last_window->fHeight && window->width == (uint32)last_window->fWidth) {
			FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
			goto fin;
		}
		if ((window->height <= 0) || (window->width <= 0)) {
			goto fin;
		}
		if (TFlashLitePlugin_FISetDisplayRect(instance) != SLIM_FLASHLITE_SET_DISPLAYRECT_OK) {
			goto fin;
		}
		TRect_SetXYWH(PData_LastWindow(pdata), 0, 0, window->width, window->height);
		if (!FlashLite_InitializeFrameBuffer(instance)) {
			return NPERR_OUT_OF_MEMORY_ERROR;
		}
		PData_SetRectChanged(pdata, slim_true);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
	} else {
		APA_KillTimer(instance);
	}

fin:
	if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_CORRUPT) {
		if (PData_Updated(pdata)) {
			if (window && (window->width > 0) && (window->height > 0)) {
				/* Update window */
				TRect_SetXYWH(&rect, 0, 0, window->width, window->height);
				APA_InvalRect(instance, window->window, &rect);
				APA_UpdateWindow(instance, window->window);
			}
		}
	}
	return NPERR_NO_ERROR;
}

NPError
flNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	TContent			content;
	slim_pix			pix;
	slim_bool			res;
	slim_int			HTTP_status;
	TURLString			url;

	*stype = NP_NORMAL;
	pdata = NPP2PData(instance);
	list = PData_StreamList(pdata);
	pix = (slim_pix)stream->notifyData;

	if (pix != 0)
	{
		SLIM_ASSERT(PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_DESTROYED);
		content = APA_StreamContent(instance, stream);
		if ((TBrowser_WindowIsContentPageSave(APA_Browser(instance), TBrowserPane_BrowserWindow(APA_BrowserPane(instance)))) &&
		   ((!(TContent_By(content) & SLIM_CONTENT_BY_USER)) && (TContent_By(content) & SLIM_CONTENT_BY_EMBED))) {
			HTTP_status = SLIM_HTTP_CODE_OK;
		} else if(TURLString_IsSameScheme(TContent_URL(content), SLIM_T("http:"), 5) ||
			TURLString_IsSameScheme(TContent_URL(content), SLIM_T("https:"), 6)){
			HTTP_status = TContent_StatusCode(content);
		} else {
			HTTP_status = SLIM_HTTP_CODE_OK;
		}

		flstream = TSpecList_LockItem(list, pix);
		if (flstream->fPlayerID != PData_PlayerID(pdata)) {
			TSpecList_UnlockItem(list, pix);
			TSpecList_Remove(list, pix);
			TContent_Abort(content);
			return NPERR_GENERIC_ERROR;
		}
		if ((FLASHLITE_HTTPStatusCheck(HTTP_status) == FLASHLITE_HTTP_STATUS_OK))
		{
			if (flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE) {
				TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, HTTP_status);
				TSpecList_UnlockItem(list, pix);
				TSpecList_Remove(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
				FlashLite_DoPlayProc(instance);
#endif
				TContent_Abort(content);
				return NPERR_GENERIC_ERROR; /* NPP_DestoryStream() is not called */
			}

			res = TFlashLitePlugin_FIURLStreamOpened(instance, flstream, TContent_OriginalLength(content));
			
			FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_ENTER_STREAM);
			if (res) {
				url = TContent_URL(content);
				flFI_URLStreamSetFinalURL(PData_FlashObject(pdata), flstream->fStreamID, (const char*)TURLString_Lock(url) , FI_UseDefault);
				TURLString_Unlock(url);
				flstream->fNPStream = stream;
				flstream->fContent = content;
				flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_CREATE;
				TSpecList_UnlockItem(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI				
				FlashLite_DoPlayProc(instance);
#endif
				return NPERR_NO_ERROR;;
			} else {
				TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, FLASHLITE_HTTP_STATUSCODE_NG);
				TSpecList_UnlockItem(list, pix);
				TSpecList_Remove(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
				FlashLite_DoPlayProc(instance);
#endif
				TContent_Abort(content);
				return NPERR_GENERIC_ERROR; /* NPP_DestoryStream() is not called */
			}
		}
		
		TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, HTTP_status);
		TSpecList_UnlockItem(list, pix);
		TSpecList_Remove(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
		FlashLite_DoPlayProc(instance);
#endif
		if (HTTP_status == SLIM_HTTP_CODE_Request_Time_out) {
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_TIMEOUT);
		} else {
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_HTTPERROR);
		}
		TContent_Abort(content);
		return NPERR_GENERIC_ERROR; /* NPP_DestoryStream() is not called */
	} else {
		if (NPP_SourceSWF(instance)) {
			TFlashLiteClass *flclass;
			slim_int length;

			flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
			content = APA_StreamContent(instance, stream);
			length = TContent_ContentLength(content);
			NPP_SetRootContent(instance, content);

			if (length > 0 && length > flclass->fContentSizeLimit) {
				FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);
				FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_CONTENT_SIZE_OVER);
				SLIM_DP(("flNPP_NewStream: Content size over --- size=%d, limit=%d", length, flclass->fContentSizeLimit));
				return NPERR_NO_ERROR;
			}
		}
		return NPERR_NO_ERROR;
	}
}

static NPError
FlashLite_DestroyURLStream(NPP instance, slim_pix pix, slim_int reason, TContent content)
{
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TFlashObject		*object;
	TSpecList			*list;

	pdata = NPP2PData(instance);

	SLIM_ASSERT(PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_DESTROYED);
	list = PData_StreamList(pdata);
	flstream = TSpecList_LockItem(list, pix);
	if (flstream->fPlayerID != PData_PlayerID(pdata)) {
		TSpecList_UnlockItem(list, pix);
		TSpecList_Remove(list, pix);
		return NPERR_NO_ERROR;
	}

	switch(reason) {
	case NPRES_DONE:
		if (flstream->fBufferInfo.pBuffer != slim_nil &&
			flstream->fBufferInfo.maxBufSize != flstream->fBufferInfo.dataSize &&
			flstream->fBufferInfo.dataSize != 0)
		{
			object = PData_FlashObject(pdata);
			if (object) {
				flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_DATALOADING;
				flFI_URLStreamDataLoaded(PData_FlashObject(pdata), flstream->fStreamID, &flstream->fBufferInfo);
				if (flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE) {
					break;
				}
			} else {
				TSpecList_UnlockItem(list, pix);
				TSpecList_Remove(list, pix);
				return NPERR_GENERIC_ERROR;
			}
		}

		if (flstream->fStreamStatus != FLASHLITE_STREAM_STATUS_COMPLETE) {
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_FULFILLED);
			if (!flstream->fHoldData) {
				TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FI_ResultOK, FLASHLITE_HTTP_STATUSCODE_OK);
			} else {
				goto exit_with_hold;
			}		
		}
		break;

	case NPRES_NETWORK_ERR:
		if (!content) {
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_HTTPERROR);
		} else if (TContent_StatusCode(content) == SLIM_HTTP_CODE_Request_Time_out) {
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_TIMEOUT);
		} else {
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_HTTPERROR);
		}
		if (!flstream->fHoldData) {
			TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, FLASHLITE_HTTP_STATUSCODE_NG);
		} else {
			goto exit_with_hold;
		}
		break;

	case NPRES_USER_BREAK:
		if (!flstream->fHoldData) {
			TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, FLASHLITE_HTTP_STATUSCODE_NG);
		} else {
			goto exit_with_hold;
		}
		break;

	default:
		break;
	}

	TSpecList_UnlockItem(list, pix);
	TSpecList_Remove(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
	FlashLite_DoPlayProc(instance);
#endif
	return NPERR_NO_ERROR;

exit_with_hold:
	flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_SEEK_READY;
	TSpecList_UnlockItem(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
	FlashLite_DoPlayProc(instance);
#endif
	return NPERR_NO_ERROR;
}

NPError
flNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TContent		content;
	slim_pix		pix;

	content = APA_StreamContent(instance, stream);
	pix = stream->notifyData;

	if (pix != 0) {
		return FlashLite_DestroyURLStream(instance, pix, reason, content);
	}
	else
	{
		TFlashLitePData	*pdata;
		TFlashLiteClass	*flclass;
		slim_int		content_type;
		slim_bool		ans = slim_true;
		TRect			r;
		NPWindow		*npwindow;
		slim_byte		*buf;
		slim_int		len;
				
		pdata = NPP2PData(instance);

		if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_CORRUPT) {
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
			/* Already set icon & status */
			return NPERR_NO_ERROR;
		}
		
		flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
		content_type = TContent_ContentType(content);

		if (!APA_BrowserPane(instance)->fPageLayout.fPageEditor.fContextRoot) {
			ans = slim_false;
		} else if (content_type != SLIM_MIME_APPLICATION_X_SHOCKWAVE_FLASH
#ifdef SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE
			&& content_type != SLIM_FLASHLITE_EX_MIMETYPE_ID
#endif
		) {
			ans = slim_false;
		} else if ((TContent_IsAbort(content) || TContent_IsError(content)) && (TContent_CurrentLength(content) <= 0)) {
			ans = slim_false;
		} else if (TContent_ContentLength(content) > 0 && TContent_ContentLength(content) > flclass->fContentSizeLimit) {
			FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_CONTENT_SIZE_OVER);
			SLIM_DP(("flNPP_DestroyStream: Content size over --- size=%d, limit=%d", TContent_ContentLength(content), flclass->fContentSizeLimit));
			ans = slim_false;
		} else if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_DESTROYED) {
			PData_SetRootContentLoaded(pdata,slim_true);
			return NPERR_NO_ERROR;
		} else {
			PData_SetRootContentLoaded(pdata,slim_true);
			if(PData_FlashObject(pdata)){
				buf = APA_LockStream(instance, stream, (void*)&len);
				if (!buf) {
					ans = slim_false;
				} else {
					ans = FlashLite_SetSWFDataBuffer(instance, buf, len);
					APA_UnlockStream(instance, stream);
				}
			}
		}
		if(PData_FlashObject(pdata)){
			if(ans) {
				ans = FlashLite_StartPlayer(instance);
			}
			if (!ans) {
				PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
				FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);
			}
		}else{
			if(PData_RootContentLoaded(pdata)){
				if(PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_CORRUPT){
					PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_NOTMEMALLOC);
				}
			}else{
				PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
				FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);
			}
		}

		/* Update screen */
		if (PData_Updated(pdata)) {
			npwindow = PData_NPWindow(pdata);
			if (npwindow) {
				TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
				APA_InvalRect(instance, npwindow->window, &r);
				APA_UpdateWindow(instance, npwindow->window);
			}
		}
	}
	return NPERR_NO_ERROR;
}

int32
flNPP_WriteReady(NPP instance, NPStream* stream)
{
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix;
	slim_int			available;

	pix = (slim_pix)stream->notifyData;

	if (pix != 0 ) {
		pdata = NPP2PData(instance);
		SLIM_ASSERT(PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_DESTROYED);
		list = PData_StreamList(pdata);
		flstream = TSpecList_LockItem(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_NOSTREAM_FLV
		if (flstream->fHoldData) {
			if (flstream->fContent && TContent_CurrentLength(flstream->fContent) < TContent_ContentLength(flstream->fContent)) {
				TSpecList_UnlockItem(list, pix);
				return 0;
			}
		}
#endif
		if (flstream->fBufferInfo.pBuffer == slim_nil) {
			available = 0;
		} else {
			available = flstream->fBufferInfo.maxBufSize - flstream->fBufferInfo.dataSize;
		}
		TSpecList_UnlockItem(list, pix);
		return available;
	} else {
		return 65536;
	}
}

int32
flNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	TFlashLitePData		*pdata;
	TFlashObject		*object;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix;
	struct FI_NetworkBufferInfo *info, *next;
	slim_int			len2;
	void				*buffer2;
	TContent			content;
	
	pdata = NPP2PData(instance);
	object = PData_FlashObject(pdata);
	list = PData_StreamList(pdata);
	pix = (slim_pix)stream->notifyData;

	if (pix != 0) {
		SLIM_ASSERT(PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_DESTROYED);
		if (len > 0) {
			flstream = TSpecList_LockItem(list, pix);
			if (flstream->fPlayerID != PData_PlayerID(pdata)) {
				TSpecList_UnlockItem(list, pix);
				return -1;
			}
			if (flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_COMPLETE) {
				TSpecList_UnlockItem(list, pix);
				return len;
			}
			info = &flstream->fBufferInfo;
			if (flstream->fOffset < offset) {
				len2 = SLIM_MIN(flstream->fBufferInfo.maxBufSize - flstream->fBufferInfo.dataSize, offset - flstream->fOffset);
				buffer2 = (char *)buffer - (offset - flstream->fOffset);
				slim_memcpy(info->pBuffer + info->dataSize, buffer2, len2);
				info->dataSize += len2;
				flstream->fOffset += len2;
				len = 0;
			} else if (flstream->fOffset == offset) {
				slim_memcpy(info->pBuffer + info->dataSize, buffer, len);
				info->dataSize += len;
				flstream->fContentLength += len;
				flstream->fOffset += len;
			} else {
				len2 = SLIM_MIN(len, offset - flstream->fOffset);
				flstream->fOffset += len2;
				TSpecList_UnlockItem(list, pix);
				return len2;
			}
			
			if (info->maxBufSize == info->dataSize) {
				flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_DATALOADING;
				if (!object) {
					TSpecList_UnlockItem(list, pix);
					return -1;
				}
				next = flFI_URLStreamDataLoaded(object, flstream->fStreamID, info);
				if (flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE) {
					/* The item will be removed NPP_DestroyStream */
					TSpecList_UnlockItem(list, pix);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
					FlashLite_DoPlayProc(instance);
#endif
					return -1;
				}
				flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_CREATE;
				if (next && next->pBuffer) {
					next->dataSize = 0; /* Ugh! Flash engine doesn't set */
					flstream->fBufferInfo = *next;

					if (flstream->fBufferInfo.maxBufSize == 0) {
						PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_FULFILLED);
						if (!flstream->fHoldData) {
							TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FI_ResultOK, FLASHLITE_HTTP_STATUSCODE_OK);
							flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_COMPLETE;
						}
					}
				} else {
					flstream->fBufferInfo.pBuffer = slim_nil;
					flstream->fBufferInfo.maxBufSize = 0;
					flstream->fBufferInfo.dataSize = 0;
				}
				content = APA_StreamContent(instance, stream);
				if (content && TContent_CheckDone(content) &&
					TContent_CurrentLength(content) == offset + len &&
					flstream->fStreamStatus != FLASHLITE_STREAM_STATUS_COMPLETE)
				{
					PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_FULFILLED);
					if (!flstream->fHoldData) {
						TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FI_ResultOK, FLASHLITE_HTTP_STATUSCODE_OK);
						flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_COMPLETE;
					}
				}
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
				TSpecList_UnlockItem(list, pix);
				FlashLite_DoPlayProc(instance);
				return len;
#endif
			}
			TSpecList_UnlockItem(list, pix);

		}
		return len;
	}
	else {
		return len;
	}
}

void
flNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
}

void
flNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
	TFlashLitePData		*pdata;
	TRect				*area, view;
	TAWSEmbedWindow		window;
	slim_bool			res;
	TFlashObject		*object;
	NPWindow			*npwindow;
	struct FI_Rect		firect;

	SLIM_ASSERT(instance);

	pdata = NPP2PData(instance);
	if (!pdata) {
		return;
	}
	if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_CORRUPT) {
		if (PData_PixelMapInited(pdata)) {
			FlashLite_DrawBuiltinImageRect(instance, in_dc, PData_PixelMap(pdata), in_r);
		} else {
			FlashLite_DrawBuiltinImageRect(instance, in_dc, slim_nil, in_r);
		}
	} else {
		area = PData_Area(pdata);
		if (!(FlashLite_GetWindowRect(instance, area)) || TRect_IsEmpty(area)) {
			return;
		}

		FlashLite_GetViewportRect(instance, &view);
		if (FlashLite_IntersectRect(instance, area, &view)) {
			if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_NOTPLAYING) {
				SLIM_DP(("start playing: 0x%08x", instance));
				PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_PLAYING);
				FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
			} else if (PData_PlayState(pdata) == SLIM_FLASHLITE_STATE_PAUSED) {
				if (PData_IsScrollOutPaused(pdata)) {
					SLIM_DP(("resume playing: 0x%08x", instance));	/* scroll-in */
					TFlashLitePlugin_FIResume(instance);
					PData_SetScrollOutPaused(pdata, slim_false);
					PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_PLAYING);
					FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
				}
			}
		}
		
		if (PData_RectChanged(pdata)) {
			switch (PData_PlayState(pdata)) {
			case SLIM_FLASHLITE_STATE_NOTPLAYING:
				break;
			case SLIM_FLASHLITE_STATE_PLAYING:
				if (PData_FirstDoPlayState(pdata) != FIRSTDOPLAY_FINISHED) {
					break;
				}
				/* fall through */
			case SLIM_FLASHLITE_STATE_FINISHED:
			case SLIM_FLASHLITE_STATE_PAUSED:
			case SLIM_FLASHLITE_STATE_STOPPED:
				npwindow = PData_NPWindow(pdata);
				object = PData_FlashObject(pdata);
				if (npwindow != slim_nil && object != slim_nil) {
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
					FlashLite_SetZoom(instance, 100);
#endif
					firect.xmin = (unsigned short)(npwindow->x);
					firect.ymin = (unsigned short)(npwindow->y);
					firect.xmax = (unsigned short)((npwindow->x)+(npwindow->width));
					firect.ymax = (unsigned short)((npwindow->y)+(npwindow->height));
					flFI_SetDirtyRect(object, &firect, 1);
					res = TFlashLitePlugin_FIDoPlay(instance, slim_true);
					if (res & FI_FrameBufferUpdated) {
						PData_SetUpdated(pdata, slim_true);
					} else {
						PData_SetUpdated(pdata, slim_false);
					}
				}
				break;
			default:
				break;
			}
		}

		window = (PData_NPWindow(pdata))->window;

		switch (PData_FirstDoPlayState(pdata)) {
		case FIRSTDOPLAY_NOTREADY:
		case FIRSTDOPLAY_CALLED:
		case FIRSTDOPLAY_PROCESSING:
			if (PData_LoadingPixelMapInited(pdata)) {
				FlashLite_DrawBuiltinImageRect(instance, in_dc, PData_LoadingPixelMap(pdata), in_r);
			} else if (PData_SubPixelMapInited(pdata)) {
				APA_BitBlt(instance, window, in_dc, PData_SubPixelMap(pdata), in_r, in_r->fX, in_r->fY);
			} else if (PData_PixelMapInited(pdata)) {
				APA_BitBlt(instance, window, in_dc, PData_PixelMap(pdata), in_r, in_r->fX, in_r->fY);
			}
			break;
		case FIRSTDOPLAY_PROCESSED:
			if(!PData_Updated(pdata) && PData_SubPixelMapInited(pdata)){
				APA_BitBlt(instance, window, in_dc, PData_SubPixelMap(pdata), in_r, in_r->fX, in_r->fY);
			}else{
				APA_BitBlt(instance, window, in_dc, PData_PixelMap(pdata), in_r, in_r->fX, in_r->fY);
				if (PData_SubPixelMapInited(pdata)) {
					TWWWPixelMap_UnlockPixel(PData_SubPixelMap(pdata));
					TWWWPixelMap_Finalize(PData_SubPixelMap(pdata));
					PData_SetSubPixelMapInited(pdata, slim_false);
				}
			}
			if (PData_LoadingPixelMapInited(pdata)) {
				TWWWPixelMap_UnlockPixel(PData_LoadingPixelMap(pdata));
				TWWWPixelMap_Finalize(PData_LoadingPixelMap(pdata));
				PData_SetLoadingPixelMapInited(pdata, slim_false);
			}
			PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_FINISHED);
			break;
		case FIRSTDOPLAY_FINISHED:
			if(!PData_Updated(pdata) && PData_SubPixelMapInited(pdata)){
				APA_BitBlt(instance, window, in_dc, PData_SubPixelMap(pdata), in_r, in_r->fX, in_r->fY);
			}else{
				APA_BitBlt(instance, window, in_dc, PData_PixelMap(pdata), in_r, in_r->fX, in_r->fY);
				if (PData_SubPixelMapInited(pdata)) {
					TWWWPixelMap_UnlockPixel(PData_SubPixelMap(pdata));
					TWWWPixelMap_Finalize(PData_SubPixelMap(pdata));
					PData_SetSubPixelMapInited(pdata, slim_false);
				}
			}
			break;		
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
	/*Draw Focus Outline*/
	if (FlashLite_IsDrawFocusOutline(instance)) {
		slim_int		border_width;
		TRect			rect;

		border_width = FlashLite_BorderWidth(instance);
		if (FlashLite_GetWindowRect(instance, &rect)) {
			rect.fX = 0;
			rect.fY = 0;
			TRect_Inset(&rect, SLIM_MIN(in_r->fWidth/2, border_width), SLIM_MIN(in_r->fHeight/2, border_width));
			FlashLite_DrawFocusOutlineProc(instance, in_dc, &rect);
		}
	}
#endif

	PData_SetUpdated(pdata, slim_false);
	PData_SetRectChanged(pdata, slim_false);
}


int16
flNPP_HandleEvent(NPP instance, void* in_event)
{
	TAWSEvent			*event;
	TFlashLitePData		*pdata;
	TRect				*area;

	if (!instance) {
		return slim_false;
	}

	event = (TAWSEvent*)in_event;
	pdata = NPP2PData(instance);
	area = PData_Area(pdata);

	switch(event->fType) {
	case SLIM_EVENT_PAINT:
		FlashLite_GetWindowRect(instance, area);
		flNSPlugin_OnPaint(instance, event->fAWSDC, &event->fRect);
		break;
#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_MOUSE
	case SLIM_EVENT_MOUSEDOWN:
	case SLIM_EVENT_MOUSEUP:
	case SLIM_EVENT_MOUSEMOVE:
		if( PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_PLAYING ){
			break;
		}
		TFlashLitePlugin_OfferMouseEvent(instance, event->fX, event->fY, event->fType);
		FlashLite_DoPlayProc(instance);
		FlashLite_SetCursorShape(instance, event->fX, event->fY);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		break;
#endif /*SLIM_FLASHLITE_CONFIG_CAPABILITIES_MOUSE*/
#ifndef SLIM_FLASHLITE_CONFIG_USE_FIOFFERKEYPRESSEVENT
	case SLIM_EVENT_KEYRELEASE:
#endif	/* SLIM_FLASHLITE_CONFIG_USE_FIOFFERKEYPRESSEVENT */
	case SLIM_EVENT_KEYPRESS:
		if( PData_PlayState(pdata) != SLIM_FLASHLITE_STATE_PLAYING ){
			break;
		}
		TFlashLitePlugin_OfferKeyEvent(instance, event->fKeyCode, event->fType);
		FlashLite_DoPlayProc(instance);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		break;
	default:
		SLIM_DP(("flNPP_HandleEvent: %d", event->fType));
		break;
	}
	return slim_true;
}

void
flNPP_URLNotify(NPP instance, const char* url, NPReason reason, void* notifyData)
{
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix;
	
	if (reason == NPRES_DONE) {
		/* NPP_NewStream will be called */
		return;
	}

	pix = (slim_pix)notifyData;
	if (pix != slim_pix_nil) {
		pdata = NPP2PData(instance);
		list = PData_StreamList(pdata);
		flstream = TSpecList_LockItem(list, pix);
		if (flstream->fPlayerID != PData_PlayerID(pdata)) {
			TSpecList_UnlockItem(list, pix);
			return;
		}
		SLIM_ASSERT(flstream->fStreamStatus == FLASHLITE_STREAM_STATUS_REQUEST);
		switch(reason) {
		case NPRES_NETWORK_ERR:
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_HTTPERROR);
			TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, FLASHLITE_HTTP_STATUSCODE_NG);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
			TSpecList_UnlockItem(list, pix);
			TSpecList_Remove(list, pix);
			FlashLite_DoPlayProc(instance);
			return;
#else
			break;
#endif
		case NPRES_USER_BREAK:
			PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_NOTMADE);
			TFlashLitePlugin_FIURLStreamClosed(instance, flstream->fStreamID, FLASHLITE_STREAM_STATUS_CODE_USER_BREAK, FLASHLITE_HTTP_STATUSCODE_NG);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DOPLAY_ASYNC_FIAPI
			TSpecList_UnlockItem(list, pix);
			TSpecList_Remove(list, pix);
			FlashLite_DoPlayProc(instance);
			return;
#else
			break;
#endif
		case NPRES_DONE:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TSpecList_UnlockItem(list, pix);
		TSpecList_Remove(list, pix);
	} else {
		FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);
	}
}

/* register class */
SLIM_API slim_bool
TFlashLiteClass_Initialize(TFlashLiteClass *in_class)
{
	slim_bool instance_list_ok;
	
	if (in_class == slim_nil) {
		return slim_false;
	}
	
	slim_memset(in_class, 0, sizeof(TFlashLiteClass));
	in_class->fPixelMapType = SLIM_WWWPIXMAP_RGB16;
	in_class->fPlayerConfig = 0x00000003;
	in_class->fInstanceMaxNum = SLIM_FLASHLITE_INSTANCE_MAXNUMBER;
	in_class->fContentSizeLimit = SLIM_FLASHLITE_CONTENT_MAXSIZE;
	in_class->fDefaultParam.fLoop = SLIM_FLASHLITE_LOOP_DEFAULT;
	in_class->fDefaultParam.fQuality = SLIM_FLASHLITE_QUALITY_DEFAULT;
	in_class->fPlayerID = 0;
	instance_list_ok = TSpecList_Initialize(&(in_class->fInstanceList), sizeof(TFlashLiteInstanceNumInfo));
	
	in_class->fPref.fAttributeFlag = SLIM_FLASHLITE_PARAM_ENABLE_DEFAULT;
	in_class->fPref.fParameterFlag = SLIM_FLASHLITE_PARAM_ENABLE_DEFAULT;
	in_class->fPref.fParamPriority = SLIM_FLASHLITE_PARAM_PRIORITY_TAIL;
	in_class->fPref.fGetUrlControl = SLIM_FLASHLITE_REQUEST_PREF_DEFAULT | SLIM_FLASHLITE_REQUEST_PREF_DISABLE_NOEVENT_INLINE;
	in_class->fPref.fUrlStreamControl = SLIM_FLASHLITE_REQUEST_PREF_DEFAULT;
	in_class->fPref.fCursorShapeNull = SLIM_FLASHLITE_CURSOR_SHAPE_NULL;
	in_class->fPref.fCursorShapeButton = SLIM_FLASHLITE_CURSOR_SHAPE_BUTTON;
	in_class->fPref.fCursorShapeText = SLIM_FLASHLITE_CURSOR_SHAPE_TEXT;
	in_class->fPref.fEnableHiddenSWF = SLIM_FLASHLITE_PREF_ENABLE_HIDDEN_SWF;
#ifdef SLIM_FLASHLITE_CONFIG_IGNORE_MUSTRELOAD
	in_class->fPref.fCacheFlag = SLIM_FLASHLITE_CACHE_PREF_IGNORE_MUSTRELOAD;
#else
	in_class->fPref.fCacheFlag = SLIM_FLASHLITE_CACHE_PREF_DEFAULT;
#endif

	return instance_list_ok;
}

SLIM_API void
TFlashLiteClass_Finalize(TFlashLiteClass *in_class)
{
	if (in_class != slim_nil) {
		TSpecList_Finalize(&(in_class->fInstanceList));
	}
}

slim_bool
TNSPlugin_InitializeFlashLiteClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	return slim_true;
}

void
TNSPlugin_FinalizeFlashLiteClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
}

SLIM_API slim_bool
TNSPlugin_RegisterFlashLiteClass(TNSPlugin *self, TFlashLiteClass *in_class)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	/* plugin_class.fFlag = SLIM_NSPLUGIN_CLSFLG_CONSUME_STREAM; */
	plugin_class.fClassInitProc = TNSPlugin_InitializeFlashLiteClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeFlashLiteClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = flNPP_New;
	plugin_class.fNPPFuncs.destroy = flNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = flNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = flNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = flNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = flNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = flNPP_WriteReady;
	plugin_class.fNPPFuncs.write = flNPP_Write;
	plugin_class.fNPPFuncs.event = flNPP_HandleEvent;
	plugin_class.fNPPFuncs.urlnotify = flNPP_URLNotify;
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
    plugin_class.fNPPFuncs.getvalue = flNPP_GetValue;
#endif

	plugin_class.fName = String_NewCS(SLIM_T("Shockwave Flash"));
	plugin_class.fDescription = String_NewCS(SLIM_T(SLIM_FLASHLITE_VERSION_STRING));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/x-shockwave-flash"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("swf")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("Flash Lite 3.1 file (*.swf)"));
	plugin_class.fClassID = String_NewCS(SLIM_T("clsid:D27CDB6E-AE6D-11cf-96B8-444553540000"));	
	plugin_class.fUserData = (slim_opaque)in_class;
	
	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName && plugin_class.fClassID) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	if (plugin_class.fClassID)
		TString_Delete(plugin_class.fClassID);
	return slim_false;
}

#ifdef SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE
SLIM_API slim_bool
TNSPlugin_RegisterFlashLiteExClass(TNSPlugin *self, TFlashLiteClass *in_class)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	/* plugin_class.fFlag = SLIM_NSPLUGIN_CLSFLG_CONSUME_STREAM; */
	plugin_class.fClassInitProc = TNSPlugin_InitializeFlashLiteClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeFlashLiteClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = flNPP_New;
	plugin_class.fNPPFuncs.destroy = flNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = flNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = flNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = flNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = flNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = flNPP_WriteReady;
	plugin_class.fNPPFuncs.write = flNPP_Write;
	plugin_class.fNPPFuncs.event = flNPP_HandleEvent;
	plugin_class.fNPPFuncs.urlnotify = flNPP_URLNotify;
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
    plugin_class.fNPPFuncs.getvalue = flNPP_GetValue;
#endif

	plugin_class.fName = String_NewCS(SLIM_T("Flash Lite 3.1 Plugin"));
	plugin_class.fDescription = String_NewCS(SLIM_T("Flash Lite description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T(SLIM_FLASHLITE_EX_MIMETYPE_MIME));
	plugin_class.fSuffixes = String_NewCS(SLIM_T(SLIM_FLASHLITE_EX_MIMETYPE_SUFFIX)); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("Flash Lite 3.1 file (*.swf)"));
	plugin_class.fClassID = String_NewCS(SLIM_T("clsid:D27CDB6E-AE6D-11cf-96B8-444553540000"));	
	plugin_class.fUserData = (slim_opaque)in_class;
	
	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName && plugin_class.fClassID) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	if (plugin_class.fClassID)
		TString_Delete(plugin_class.fClassID);
	return slim_false;
}
#endif /* SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE */

void
TFlashLitePlugin_DestroyPlayer(NPP instance)
{
	FlashLite_DestroyPlayer(instance);
}

slim_bool
TFlashLitePlugin_RestorePlayer(NPP instance)
{
	TFlashLitePData *pdata;
	TContent		content;
	TRect			r;
	NPWindow		*npwindow;
			
	FlashLite_ResetPData(instance);
	pdata = NPP2PData(instance);

	SLIM_ASSERT(TSpecList_IsEmpty(PData_StreamList(pdata)));

	if( !APA_BrowserPane(instance)->fPageLayout.fPageEditor.fContextRoot ){
		goto set_corrupt;
	}

	if (PData_RootContentLoaded(pdata)) {
		content = PData_RootContent(pdata);
		if (content) {
			if (TContent_IsAbort(content) || TContent_IsError(content)) {
				if (TContent_CurrentLength(content) <= 0) {
					goto set_corrupt;
				}
			}
		} else {
			goto set_corrupt;
		}
	}

	switch(FlashLite_NewPlayer(instance)){
	case SLIM_FLASHLITE_E_OK:
		break;
	case SLIM_FLASHLITE_E_WOULDBLOCK:
		PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_NOTMEMALLOC);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		return slim_true;
	case SLIM_FLASHLITE_E_IOSLEEP:
		PData_SetCanMemState(pdata, slim_false);
		PData_SetPlayState(pdata, SLIM_FLASHLITE_STATE_NOTMEMALLOC);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		return slim_true;
	case SLIM_FLASHLITE_E_NG:
		goto set_corrupt;
	default:
		SLIM_ASSERT(slim_false);
		goto set_corrupt;
	}

	if (PData_RootContentLoaded(pdata)) {
		if (!FlashLite_ReloadSWF(instance)) {
			goto set_corrupt;
		}
	}

	FlashLite_SetParams(instance);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
	FlashLite_SetContainerSecurityContext(instance);
#endif
	
	if (TFlashLitePlugin_FISetDisplayRect(instance) != SLIM_FLASHLITE_SET_DISPLAYRECT_OK) {
		goto set_corrupt;
	}

	if (!FlashLite_InitializeFrameBuffer(instance)) {
		goto set_corrupt;
	}

	if (!PData_RootContentLoaded(pdata)) {
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		return slim_true;
	}

	if (!FlashLite_StartPlayer(instance)) {
		PData_SetFirstDoPlayState(pdata, FIRSTDOPLAY_CALLED);
		goto set_corrupt;
	}

	/* Update screen */
	if (PData_Updated(pdata)) {
		npwindow = PData_NPWindow(pdata);
		if (npwindow) {
			TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
			APA_InvalRect(instance, npwindow->window, &r);
			APA_UpdateWindow(instance, npwindow->window);
		}
	}

	FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
	return slim_true;

set_corrupt:
	FlashLite_SetCorrupt(instance, SLIM_BUILTINIMAGE_CORRUPT);

	APA_KillTimer(instance);
	return slim_false;
}

slim_short*
TFlashLitePlugin_FIGetInterruptVariable(NPP instance)
{
	TFlashObject* object;
	slim_short* interrupt = 0;
	
	object = NPP_FlashObject(instance);
	if (object) {
		interrupt = (slim_short*)flFI_GetInterruptVariable(object);
	}
	return interrupt;
}

static slim_char *
FlashLite_MakeUTF8URL(TURLString in_url)
{
	slim_int		to_charset, from_charset;
	slim_split_ss	ss;
	slim_int		dst_len;
	slim_char		*buf;

	from_charset = SLIM_FLASHLITE_ARCH_CHARSET;
	to_charset   = SLIM_CHARSET_UTF_8;
	
	SLIM_SPLIT_SS_SET(ss, TURLString_Lock(in_url), TURLString_Length(in_url));
	dst_len = CharSet_Convert(slim_nil, &ss, to_charset, from_charset);
	buf = NPN_MemAlloc(dst_len + 1);
	if (!buf) {
		TURLString_Unlock(in_url);
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf, &ss, to_charset, from_charset);
		buf[dst_len] = 0;
	} else {
		buf[0] = 0;
	}
	TURLString_Unlock(in_url);
	return buf;
}

static TURLString
FlashLite_MakeAbsolutePath(NPP instance, slim_char *in_str)
{
	TBrowser		*browser;
	TBrowserPane	*pane;
	slim_int		to_charset, from_charset;
	TURLString		baseurl_s;
	TURLString		url_s;
	slim_split_ss	ss;
	slim_int		dst_len;
	slim_char		*buf;
	slim_int		err;

	browser = APA_Browser(instance);
	pane = APA_BrowserPane(instance);
	baseurl_s = APA_BaseURL(instance);
	from_charset = TBrowserPane_OriginalCharSet(pane);
	to_charset   = SLIM_CHARSET_UTF_8;
	
	SLIM_SPLIT_SS_SET(ss, in_str, slim_strlen(in_str));
	dst_len = CharSet_Convert(slim_nil, &ss, to_charset, from_charset);
	buf = NPN_MemAlloc(dst_len + 1);
	if (!buf) {
		return 0;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf, &ss, to_charset, from_charset);
		buf[dst_len] = 0;
	} else {
		buf[0] = 0;
	}

	err = slim_www_make_html_url_nocdata(baseurl_s, buf, dst_len, 
										to_charset, to_charset,
										&browser->fURLSchemeInfoClass, &url_s, slim_nil);
	NPN_MemFree(buf);

	if (err != SLIM_E_OK){
		return 0;
	}
	return url_s;
}

unsigned short
TFlashLitePlugin_FISetSWFDataBuffer(NPP instance,
	void* swfBuffer,
    slim_int bufferLength,
    slim_short inlineContent)
{
	TFlashObject *object;
	TFlashLitePData *pdata;
	TFLMetadataParams *fFLmd;
#ifdef SLIM_FLASHLITE_CONFIG_BGALPHA_SETFIRST
	TString *BgAlpha;
	slim_char *BgAlpha_str;
	slim_int BgAlpha_len;
	slim_int BgAlpha_i = 255;
#endif
	slim_int err;
	unsigned short res = 0;

	SLIM_ASSERT(instance);

	pdata = NPP2PData(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		TURLString url = TContent_URL(PData_RootContent(pdata));
		res = flFI_SetSWFDataBuffer(object,
								(const char*)TURLString_Lock(url),
								(unsigned char*)swfBuffer,
								(unsigned long)bufferLength,
								(unsigned short)inlineContent,
								(unsigned short)1,
								FI_UseDefault);
		TURLString_Unlock(url);

		if (res) {
			if (PData_Base(pdata)) {
				slim_bool is_swf_dir;

				is_swf_dir = !slim_strcmp(TString_Lock(PData_Base(pdata)), SLIM_T("."));
				TString_Unlock(PData_Base(pdata));
			
				if (is_swf_dir) {
					slim_char *base = FlashLite_MakeUTF8URL(url);
					if (base) {
						flFI_SetBaseURL(object, (const char *)base);
						NPN_MemFree(base);
					}
				} else {
					TString		base;
					TURLString	abs_path;

					base = PData_Base(pdata);
					abs_path = FlashLite_MakeAbsolutePath(instance, TString_Lock(base));
					TString_Unlock(base);
					if (abs_path) {
						flFI_SetBaseURL(object, (const char *)TURLString_Lock(abs_path));
						TURLString_Unlock(abs_path);
						TURLString_Delete(abs_path);
					}
				}
			} else {
				TBrowserPane *pane;
				TURLString base;
				
				pane = APA_BrowserPane(instance);
				if (pane) {
					base = TBrowserPane_URL(pane);
					if (base) {
						flFI_SetBaseURL(object, (const char *)TURLString_Lock(base));
						TURLString_Unlock(base);
					}
				}
			}
		}
	}

	fFLmd = PData_MetaParams(pdata);
	if (PData_MetaParamsInit(pdata)) {
		TFLMetadataParams_Finalize(fFLmd);
		PData_SetMetaParamsInit(pdata,slim_false);
	}
	
	err = TFLMetadataParams_Initialize(fFLmd,(void*)swfBuffer,(slim_int)bufferLength);
	if (err != slim_false) {
		PData_SetMetaParamsInit(pdata,slim_true);
	}
	/* setbgalpha */
#ifdef SLIM_FLASHLITE_CONFIG_BGALPHA_SETFIRST
	if (PData_MetaParamsInit(pdata)) {
		BgAlpha = TFlashLitePlugin_GetMetaParams(instance,SLIM_FLMETADATA_ELEMID_bgalpha,0);
		if(BgAlpha) {
			BgAlpha_len = TString_Length(*BgAlpha);
			BgAlpha_str = TString_Lock(*BgAlpha);
			BgAlpha_i = slim_ss_atoi(BgAlpha_str,BgAlpha_len,slim_nil,slim_nil);
			TString_Unlock(BgAlpha);
			if(BgAlpha_i < 256 && BgAlpha_i >= 0) {
				TFlashLitePlugin_SetBgAlpha(instance,(unsigned short)BgAlpha_i,1);
			}
		}
	}
#endif
	return res;
}

short
TFlashLitePlugin_FISetDisplayRect(NPP instance)
{
	TFlashLiteClass *flclass;
	TFlashObject *object;
	struct FI_Rect rect;
	short res = 0;
	NPWindow *window;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (!object) {
		return -1;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	window = NPP_NPWindow(instance);
	if (window != slim_nil) {
		rect.xmin = (unsigned short)(window->x);
		rect.ymin = (unsigned short)(window->y);
		rect.xmax = (unsigned short)((window->x)+(window->width));
		rect.ymax = (unsigned short)((window->y)+(window->height));
	} else {
		return -1;
	}
	res = flFI_SetDisplayRect(object, &rect);
	return res;
}	

unsigned short
TFlashLitePlugin_FISetFrameBuffer(NPP instance, void* bufferPtr, NPWindow* window)
{
	TFlashObject* object;
	TFlashLitePData *pdata;
	unsigned short res = 0;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		pdata = NPP2PData(instance);
		res = flFI_SetFrameBuffer(object,
							(void*)bufferPtr,
							(unsigned short)(window->width),
							(unsigned short)(window->height),
							(unsigned short)PData_PixelMap(pdata)->fRowBytes);
	}
	return res;
}

unsigned short
TFlashLitePlugin_FIDoPlay(NPP instance, slim_bool forceRender)
{
	TFlashObject *object;
	unsigned short res;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	res = FI_FrameBufferNotUpdated;
	if (object) {
		res = flFI_DoPlay(object, (unsigned short)forceRender);
	}
	return res;
}

void
TFlashLitePlugin_FINotifyDeviceSoundStatus(NPP instance, unsigned short in_status)
{
	TFlashObject	*object;

	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if(object)
	{
		flFI_NotifyDeviceSoundStatus(object, in_status);
	}

}

void
TFlashLitePlugin_OfferKeyEvent(NPP instance, slim_int in_KeyCode, slim_int in_event_type)
{
	TFlashObject	*object;
	struct FI_KeyId	keyId;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		keyId.keyName = slim_nil;
		keyId.keyCode = FlashLite_ConvertKeyCode(instance, in_KeyCode);
		if (keyId.keyCode != 0) {
#ifdef SLIM_FLASHLITE_CONFIG_USE_FIOFFERKEYPRESSEVENT
			if (in_event_type == SLIM_EVENT_KEYPRESS) {
				SLIM_DP(("0x%02x pressed", keyId.keyCode));
				flFI_OfferKeyPressEvent(object, &keyId);
			}
#else
			if (in_event_type == SLIM_EVENT_KEYPRESS) {
				SLIM_DP(("0x%02x pressed", keyId.keyCode));
				flFI_OfferKeyEvent(object, &keyId, FI_EventKeyDown);
				flFI_OfferKeyEvent(object, &keyId, FI_EventKey);
			} else if (in_event_type == SLIM_EVENT_KEYRELEASE) {
				SLIM_DP(("0x%02x released", keyId.keyCode));
				flFI_OfferKeyEvent(object, &keyId, FI_EventKeyUp);
			}
#endif
		}
	}
}

#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_MOUSE
void
TFlashLitePlugin_OfferMouseEvent(NPP instance, slim_int in_pointx, slim_int in_pointy, slim_int in_event_type)
{
	TFlashObject	*object;
	unsigned short	mouseEvent;

	SLIM_ASSERT(instance);
	object = NPP_FlashObject(instance);
	if (!object) {
		return;
	}
	
	switch (in_event_type) {
	case SLIM_EVENT_MOUSEDOWN:
		mouseEvent = FI_EventMouseDown;
		break;
	case SLIM_EVENT_MOUSEUP:
		mouseEvent = FI_EventMouseUp;
		break;
	case SLIM_EVENT_MOUSEMOVE:
		mouseEvent = FI_EventMouseMove;
		break;
	default:
		return;
	}
	
	flFI_OfferMouseEvent(object, (unsigned short)in_pointx, (unsigned short)in_pointy, (unsigned short)mouseEvent);
}

unsigned short
TFlashLitePlugin_FIDoHitTest(NPP instance, slim_int in_pointx, slim_int in_pointy)
{
	TFlashObject	*object;
	unsigned short	res = 0;
	
	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		res = flFI_DoHitTest(object, (unsigned short)in_pointx, (unsigned short)in_pointy);
	}
	return res;
}
#endif /*SLIM_FLASHLITE_CONFIG_CAPABILITIES_MOUSE*/

void
TFlashLitePlugin_FISetLooping(NPP instance, slim_bool loop)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		flFI_SetLooping(object, (short)loop);
	}
}

void
TFlashLitePlugin_FISetBackgroundColor(NPP instance, TColor bgcolor)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		flFI_SetBackgroundColor(object,
					(short)SLIM_COLOR_PEEK_RED(bgcolor),
					(short)SLIM_COLOR_PEEK_GREEN(bgcolor),
					(short)SLIM_COLOR_PEEK_BLUE(bgcolor));
	}
}

void
TFlashLitePlugin_FISetQuality(NPP instance, slim_short quality)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		flFI_SetQuality(object, (short)quality);
	}
}

short
TFlashLitePlugin_FIGetQuality(NPP instance)
{
	TFlashObject *object;
	short quality = SLIM_FLASHLITE_QUALITY_UNKNOWN;

	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object)
	{
		quality = flFI_GetQuality(object);
		switch(quality){
			case FI_QualityLow:
				break;
			case FI_QualityMedium:
				break;
			case FI_QualityHigh:
				break;
			default:
				quality = SLIM_FLASHLITE_QUALITY_UNKNOWN;
		}	
	}
	return quality;
}

void
TFlashLitePlugin_FIPause(NPP instance)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		flFI_Pause(object);
	}
}

void
TFlashLitePlugin_FISetBackgroundAlpha(NPP instance, unsigned short bgalpha, unsigned short blendWithBg)
{
	TFlashObject *object;
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		flFI_SetBackgroundAlpha(object, bgalpha, blendWithBg);
	}
}

void
TFlashLitePlugin_FIResume(NPP instance)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object){
		flFI_Resume(object);
	}
}

void
TFlashLitePlugin_FIStop(NPP instance)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		flFI_Stop(object);
	}
}

unsigned short
TFlashLitePlugin_FIIsPlaying(NPP instance)
{
	TFlashObject	*object;
	unsigned short	res = 0;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		flFI_IsPlaying(object); /* dummy call for workaround */
		res = flFI_IsPlaying(object);
	}
	return res;
}

unsigned short
TFlashLitePlugin_FIFrameNumber(NPP instance)
{
	TFlashObject	*object;
	unsigned short	res = 0;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		res = flFI_FrameNumber(object);
	}
	return res;
}

unsigned short
TFlashLitePlugin_FINumberOfFrames(NPP instance)
{
	TFlashObject	*object;
	unsigned short	res = 0;
	
	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);
	if (object) {
		res = flFI_NumberOfFrames(object);
	}
	return res;	
}

slim_bool
TFlashLitePlugin_FIURLStreamOpened(NPP instance, TFlashLiteStream *flstream, slim_int length)
{
	TFlashObject		*object;
	TFlashLitePData		*pdata;
	struct FI_NetworkBufferInfo *bufferInfo;
	struct FI_URLStreamHeaderInfo headerInfo;
	short errorCode = 0;
	char *headerNames[1] = { (char*)SLIM_T("Content-Length") };
	char *headerValues[1];
	TStringFormatCookie format;
	TString	num = slim_nil;

	pdata = NPP2PData(instance);
	object = PData_FlashObject(pdata);
	if (!object) {
		return slim_false;
	}
	
	if (length > 0) {
		num = String_NewSS(slim_nil, 0);
		TString_StartFormat(num, &format);
		if (!TString_FormatInt(num, &format, length)) {
			TString_EndFormat(num, &format);
			TString_Delete(num);
			return slim_false;	
		}
		TString_EndFormat(num, &format);
		headerValues[0] = (char*)TString_Lock(num);

		headerInfo.numHeaders = 1;
		headerInfo.headerNames = headerNames;
		headerInfo.headerValues = headerValues;
	} else {
		headerInfo.numHeaders = 0;
		headerInfo.headerNames = slim_nil;
		headerInfo.headerValues = slim_nil;
	}

	bufferInfo = flFI_URLStreamOpened(object, flstream->fStreamID, &headerInfo, &errorCode);

	if (num) {
		TString_Unlock(num);
		TString_Delete(num);
	}
	if (errorCode <= 0) {
		return slim_false;
	}
	
	flstream->fBufferInfo = *bufferInfo;
	flstream->fHoldData = (bufferInfo->streamMediaType == FI_StreamMediaType_FLV);
	return slim_true;
}

void
TFlashLitePlugin_FIURLStreamClosed(NPP instance, unsigned short streamId, unsigned short status, unsigned int http_status)
{
	TFlashObject *object;
	
	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		switch (status) {
		case FI_ResultOK:
			flFI_URLStreamClosed(object, streamId, FI_ResultOK, http_status);
			break;
		case FLASHLITE_STREAM_STATUS_CODE_USER_BREAK:
			flFI_URLStreamClosed(object, streamId, FI_ResultOK, http_status);	/* To avoid FI_RootMovieUnloadedError, set FI_ResultOK temporarily. */
			break;
		case FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR:
		default:	/*other status codes */
			flFI_URLStreamClosed(object, streamId, FI_ResultError, http_status);
			SLIM_DP(("Call fFlashNotifyProc(SLIM_FLASHLITE_NOTIFYEX_STREAM_NETWORK_ERROR)"));
			FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_STREAM_NETWORK_ERROR);
			break;
		}
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_EXIT_STREAM);
	}
}

TFlashObject*
TFlashLitePlugin_CreateFlashPlayer(NPP instance, void* memoryPool, slim_int size)
{
	TFlashObject	*object;
	TFlashLiteClass	*flclass;
	
	SLIM_ASSERT(instance);
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	object = flFI_CreatePlayer(memoryPool, (unsigned long)size, (struct SI_HostObject*)instance,
							flclass->fSI_Fncs, (unsigned long)flclass->fPlayerConfig);

	if (object) {
		flFI_SetNativeCodePage(object, SLIM_FLASHLITE_NATIVE_CODEPAGE);

		if (flclass->fImageFormatNum > 0 && flclass->fImageFormatInfo) {
			flFI_SetupDeviceImage(object, (unsigned short)flclass->fImageFormatNum, flclass->fImageFormatInfo);
		}
		if (flclass->fVideoFormatNum > 0 && flclass->fVideoFormatInfo) {
			flFI_SetupDeviceVideo(object, (unsigned short)flclass->fVideoFormatNum, flclass->fVideoFormatInfo);
		}
		if (flclass->fSoundFormatNum > 0 && flclass->fSoundFormatInfo) {
			flFI_SetupDeviceSound(object, (unsigned short)flclass->fSoundFormatNum, flclass->fSoundFormatInfo, 
								(unsigned short)flclass->fDeviceSoundCaching);
		}
		if (flclass->fStreamSetupInfo.numFormats > 0) {
			flFI_SetupStreamSound(object, &flclass->fStreamSoundInfo, &flclass->fStreamSetupInfo);
		}
		flFI_SetMaxVideoFramesToProcess(object, SLIM_FLASHLITE_MAX_VIDEO_FRAMES_DEFAULT);
	}
	return object;
}


void
TFlashLitePlugin_FIDestroyPlayer(NPP instance)
{
	TFlashObject *object;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_DESTROYPLAYER);
		flFI_DestroyPlayer(object);
	}
}

#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
slim_bool
TFlashLitePlugin_NotifyMSO_Append(NPP instance, unsigned long in_requestid, unsigned long in_datasize, short in_status)
{
	TSpecList		*list;
	TFlashLiteNotifyMSOInfo	item;
	slim_pix pix;

	SLIM_ASSERT(instance);

	item.fRequestId = in_requestid;
	item.fDataSize = in_datasize;
	item.fStatus = in_status;
	list = NPP_MSOQueue(instance);
	pix = TSpecList_Append(list, &item);
	if (pix == slim_pix_nil) {
		return slim_false;
	}
	return slim_true;
}

void
TFlashLitePlugin_NotifyMSO_Remove(NPP instance, unsigned long in_requestid)
{
	TSpecList		*list;
	slim_pix		pix;
	TFlashLiteNotifyMSOInfo	item;

	SLIM_ASSERT(instance);

	list = NPP_MSOQueue(instance);
	pix = TSpecList_First(list);
	while(pix){
		TSpecList_GetItem(list, pix, &item);
		if(item.fRequestId == in_requestid){
			TSpecList_Remove(list, pix);
			pix = TSpecList_First(list);
		}
		else{
			pix = TSpecList_Next(list, pix);
		}
	}
}

void
TFlashLitePlugin_NotifyMSO_RemoveAll(NPP instance)
{
	TSpecList		*list;
	slim_pix		pix;

	SLIM_ASSERT(instance);

	list = NPP_MSOQueue(instance);

	while((pix = TSpecList_First(list)) != slim_pix_nil) {
		TSpecList_Remove(list, pix);
	}
}

void
TFlashLitePlugin_FINotifySharedObjectStatus(NPP instance)
{
	TSpecList		*list;
	slim_pix		pix;
	TFlashLiteNotifyMSOInfo	item;
	TFlashObject	*obj;

	SLIM_ASSERT(instance);

	obj = (instance) ? NPP_FlashObject(instance): slim_nil;
	if(!obj){
		return;
	}
	list = NPP_MSOQueue(instance);
	while((pix = TSpecList_First(list)) != slim_pix_nil){
		TSpecList_GetItem(list, pix, &item);
		flFI_NotifySharedObjectStatus(obj, item.fRequestId, item.fDataSize, item.fStatus);
		TSpecList_Remove(list, pix);
	}
}
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/

struct FI_DecodeImageInfo*
TFlashLitePlugin_FIGetDecodeImageBuffer(NPP instance, unsigned long pImageId, const struct FI_ImageInfo* pImageInfo)
{
	TFlashObject *object;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		return flFI_GetDecodeImageBuffer(object, pImageId, pImageInfo);
	}
	return slim_nil;
}

short
TFlashLitePlugin_FINotifyImageDecodeStatus(NPP instance, unsigned long pImageId, short error)
{
	TFlashObject *object;
	short res = 0;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		res = flFI_NotifyImageDecodeStatus(object, pImageId, error);
	}
	return res;
}

void
TFlashLitePlugin_FISetScriptAccess(NPP instance, slim_int in_value)
{
	TFlashObject *object;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		flFI_SetScriptAccess(object, in_value);
	}
}

void
TFlashLitePlugin_FISetFlashVars(NPP instance, TString in_str)
{
	TFlashObject *object;
	slim_char *vars;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object && in_str) {
		vars = TString_Lock(in_str);
		flFI_SetFlashVars(object, (char *)vars, 0);
		TString_Unlock(in_str);
	}
}

slim_int
TFlashLitePlugin_FIGetBackgroundColor(NPP instance, TColor *color)
{
	TFlashObject	*object;
	struct FI_Color	fi_color;

	SLIM_ASSERT(instance);
	object = NPP_FlashObject(instance);
	if (!object) {
		return 0;
	}
	if (flFI_GetBackgroundColor(object, &fi_color)) {
		*color = SLIM_COLOR_RGB(fi_color.red, fi_color.green, fi_color.blue);
		return 1;
	}
	return 0;
}

void
TFlashLitePlugin_FISetScaleMode(NPP instance, slim_int mode)
{
	TFlashObject	*object;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		switch (mode) {
		case FLASHLITE_PARAM_SCALE_SHOWALL:
		case FLASHLITE_PARAM_SCALE_NOBORDER:
		case FLASHLITE_PARAM_SCALE_EXACTFIT:
		case FLASHLITE_PARAM_SCALE_NOSCALE:
			flFI_SetScaleMode(object, mode);
		default:
			break;
		}
	}
}

void
TFlashLitePlugin_FISetAlignMode(NPP instance, slim_int mode)
{
	TFlashObject	*object;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);
	if (object) {
		flFI_SetAlignMode(object, mode);
	}
}

/*==== Plug-in Extensions ===================================================*/

static slim_int
TPageDepot_InitRequestForGetPostURL(TPageDepot *self, slim_char *in_url, slim_char *in_target,
									slim_int in_method, TContentRequest *out_req,
									slim_int in_cache_mode, slim_bool in_user_action, slim_bool in_no_embed)
{
	TURLString pane_url;
	slim_int req_flag;

	pane_url = TBrowserPane_URL(self->fPane);

	if (in_no_embed) {
		req_flag = SLIM_CONTENT_ASBINARY;
	} else {
		req_flag = SLIM_CONTENT_ASBINARY | SLIM_CONTENT_BY_EMBED;
	}
	if (in_user_action) {
		req_flag |= SLIM_CONTENT_BY_USER;
	}
	if (in_cache_mode) {
		req_flag |= in_cache_mode;
	}
	if(in_target){
		req_flag |= SLIM_CONTENT_CACHE_USEDEFAULT;
	}
	
	return TContentRequest_I18NInitializeSS(out_req, &TPageDepot_Browser(self)->fContentClass,
		req_flag, in_method, pane_url,
		pane_url, in_url, slim_strlen(in_url), SLIM_CHARSET_US_ASCII, self->fPane->fContent);
}

static slim_bool
TContentRequest_AddFormatedHTTPHeader(TContentRequest *self, slim_char *additional_header)
{
	TStringFormatCookie format;
	slim_bool ret;

	if (!self->fHTTPHeader) {
		self->fHTTPHeader = String_NewSS(slim_nil, 0);
		if(!self->fHTTPHeader) {
			return slim_false;
		}
	}
	TString_StartFormat(self->fHTTPHeader, &format);
	ret = TString_FormatCS(self->fHTTPHeader, &format, additional_header);
	TString_EndFormat(self->fHTTPHeader, &format);
	return ret;
}

static slim_int
TPageDepot_GetPostURL(TPageDepot *self, TNSPlugin_Instance *in_instance, TContentRequest *in_req, slim_char *in_target, void *in_arg)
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
#ifdef SLIM_FLASHLITE_CONFIG_URLNOTIFY
	incl->fStreamFlag |= SLIM_NPSTREAMINC_FLAG_URLNOTIFY;
#endif
	incl->fNotifyData = in_arg;
	TPageDepot_UnlocateItem(self, pix);
	return SLIM_E_OK;
}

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

/* Customized core routine */
NPError
NPN_GetURLNotifyEx(NPP instance, const char* url, const char* in_target, void* notifyData, 
					slim_char *user_agent, slim_bool force_refresh, slim_bool user_action, slim_bool no_embed)
{
	TFlashLiteClass	*flclass;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot *depot;
	TContentRequest req;
	slim_int err;
	slim_char *target;
	slim_int cache_mode;
	
	target = (in_target == NULL) ? slim_nil : (slim_char *)in_target;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	SLIM_DP(("NPN_PostURLNotify url = %s, target = %s", url, target));
	
	if (force_refresh && !(flclass->fPref.fCacheFlag & SLIM_FLASHLITE_CACHE_PREF_IGNORE_MUSTRELOAD)) {
		cache_mode = SLIM_CONTENT_CACHE_NOCACHE;
	} else {
		cache_mode = FlashLite_DetermineCacheMode(instance, url);
	} 

	err = TPageDepot_InitRequestForGetPostURL(depot, (slim_char *)url, target, SLIM_CONTENT_METHOD_GET, &req, cache_mode, user_action, no_embed);
	if(err == SLIM_E_OK){
		if (user_agent) {
			if (!TContentRequest_AddHTTPHeaderByID(&req, SLIM_HTTPHDR_USER_AGENT, user_agent, slim_strlen(user_agent))) {
				TContentRequest_Finalize(&req);
				return NPERR_OUT_OF_MEMORY_ERROR;
			}
		}
		err = TPageDepot_GetPostURL(depot, plugin_instance, &req, target, notifyData);
		TContentRequest_Finalize(&req);
	}
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return NPERR_OUT_OF_MEMORY_ERROR;
		return NPERR_GENERIC_ERROR;
	}
	return NPERR_NO_ERROR;
}

/* Customized core routine */
NPError
NPN_PostURLNotifyEx(NPP instance, const char* url, const char* in_target, uint32 len,
					const char* buf, NPBool file, void* notifyData,
					slim_char *user_agent, slim_bool force_refresh, slim_char *additional_header, slim_bool user_action)
{
	TNSPlugin_Instance *plugin_instance;
	TPageDepot *depot;
	TContentRequest req;
	slim_int err;
	slim_char *target;
	slim_int cache_mode;
	
	if (file) {
		/* Ugh!: not yet */
		SLIM_ASSERT(slim_false);
		return NPERR_GENERIC_ERROR;
	}

	target = (in_target == NULL) ? slim_nil : (slim_char *)in_target;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	cache_mode = SLIM_CONTENT_CACHE_USEDEFAULT;

	SLIM_DP(("NPN_PostURLNotify url = %s, target = %s", url, target));
	err = TPageDepot_InitRequestForGetPostURL(depot, (slim_char *)url, target, SLIM_CONTENT_METHOD_POST, &req, cache_mode, user_action, slim_false);
	if(err == SLIM_E_OK){
		if (additional_header) {
			if (!TContentRequest_AddFormatedHTTPHeader(&req, additional_header)) {
				goto mem_error;
			}
		}
		if (user_agent) {
			if (!TContentRequest_AddHTTPHeaderByID(&req, SLIM_HTTPHDR_USER_AGENT, user_agent, slim_strlen(user_agent))) {
				goto mem_error;
			}
		}
		/* just here differs from NPN_PostURL */
		err = TContentRequest_AddHTTPHeaderAndSetPostData(&req, (slim_char*)buf, len);
		if(err == SLIM_E_OK)
			err = TPageDepot_GetPostURL(depot, plugin_instance, &req, target, notifyData);
		TContentRequest_Finalize(&req);
	}
	if(err != SLIM_E_OK){
		if(err == SLIM_E_NOMEM)
			return NPERR_OUT_OF_MEMORY_ERROR;
		return NPERR_GENERIC_ERROR;
	}
	return NPERR_NO_ERROR;

mem_error:
	TContentRequest_Finalize(&req);
	return NPERR_OUT_OF_MEMORY_ERROR;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif/*SLIM_CONFIG_USE_FLASHLITE*/

