/*
	eblglue.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"
#include "eblglue.h"

#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
#include "eblfocushandler.h"
#include "slim/private/package/libbrow/brwlibpv.h"
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#include <slim/cehtml/cehtml.h>
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
SLIM_PRIVATE SLIM_ROM	TFontStyle cSystemFontStyle = {
	    WIRELESS_CONFIG_SYSTEM_FONT_SIZE,	/* font size*/
		0, /* FontSizeAdjust*/
		SLIM_FONT_STRETCH_NORMAL, /*FontStretch*/
		SLIM_FONT_STYLE_NORMAL, /*FontStyle */
		SLIM_FONT_VARIANT_NORMAL, /*FontVariant*/
		SLIM_FONT_WEIGHT_NORMAL /*FontWeight*/
};

static const TPaneCompoStyle cSlim_PaneCompoStyle =
{
	    0,
		SLIM_COLOR_WHITE,
		SLIM_COLOR_WHITE
};
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION  /* CE-HTML Extension */
#define CEA_ACCEPTCHARSET_STRING	SLIM_T("Accept-Charset: utf-8, *\x0D\x0A")
#endif /* CE-HTML Extension */

/*****************************************************************************
 *	Defines
 *****************************************************************************/
#define EBL_WAVEPEER_API(peerfunc) wave ## peerfunc ## Peer
#define EBL_WAVEPEER_PROC(procs_if, proc) procs_if.f ## proc

#define EBL_REPLACE_SCREEN_PROC(screen, procs_if, id, peerfunc, proc) \
	if (TScreen_ScreenProc(screen, id) == EBL_WAVEPEER_API(peerfunc)) \
	{ \
		TScreen_SetScreenProc(screen, id, EBL_WAVEPEER_PROC(procs_if, proc)); \
	}
#define EBL_REPLACE_SYSTEM_PROC(wave, procs_if, id, peerfunc, proc) \
	if (TWave_SystemProc(wave, id) == EBL_WAVEPEER_API(peerfunc)) \
	{ \
		TWave_SetSystemProc(wave, id, EBL_WAVEPEER_PROC(procs_if, proc)); \
	}

#define TWindowCompoData_HandleKeyProc(self) (self->fHandleKeyProc)
#define TWindowCompoData_HandleContextMenuProc(self) (self->fHandleContextMenuProc)
#define TWindowCompoData_NotifyUIGuidanceProc(self) (self->fNotifyUIGuidanceProc)
#define TWindowCompoData_UIEventHandler(self) (self->fUIEventHandler)

#define CURSOR0_HOTSPOT_X 3
#define CURSOR0_HOTSPOT_Y 4
#define CURSOR1_HOTSPOT_X 5
#define CURSOR1_HOTSPOT_Y 5

/*****************************************************************************
 *	ROM
 *****************************************************************************/
 
SLIM_PRIVATE SLIM_ROM slim_int cSlim_CursorPalette[] = {
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
	0xff000000, 0x00ffffff, 0x00000000, 0x00000000
#else
	0x00000000, 0xffffffff, 0xff000000, 0xff000000
#endif
};

/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_CursorShape0[] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x54, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x69, 0x50, 0x00, 0x00, 0x00,
	0x00, 0x6a, 0xa5, 0x40, 0x00, 0x00,
	0x00, 0x1a, 0xaa, 0x94, 0x00, 0x00,
	0x00, 0x1a, 0xaa, 0xa9, 0x50, 0x00,
	0x00, 0x1a, 0xaa, 0xaa, 0xa4, 0x00,
	0x00, 0x06, 0xaa, 0xaa, 0xa4, 0x00,
	0x00, 0x06, 0xaa, 0xaa, 0x90, 0x00,
	0x00, 0x06, 0xaa, 0xaa, 0x40, 0x00,
	0x00, 0x01, 0xaa, 0xa9, 0x00, 0x00,
	0x00, 0x01, 0xaa, 0xaa, 0x40, 0x00,
	0x00, 0x00, 0x6a, 0x9a, 0x90, 0x00,
	0x00, 0x00, 0x6a, 0x46, 0xa4, 0x00,
	0x00, 0x00, 0x69, 0x01, 0xa9, 0x00,
	0x00, 0x00, 0x14, 0x00, 0x6a, 0x40,
	0x00, 0x00, 0x00, 0x00, 0x1a, 0x40,
	0x00, 0x00, 0x00, 0x00, 0x05, 0x40,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* 2bpp pixel data */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_CursorShape1[] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x01, 0x40, 0x00, 0x00, 0x00, 0x00,
	0x06, 0x90, 0x00, 0x00, 0x00, 0x00,
	0x19, 0x64, 0x00, 0x55, 0x50, 0x00,
	0x19, 0x59, 0x15, 0xa9, 0xa4, 0x00,
	0x06, 0x56, 0x6a, 0x56, 0x59, 0x00,
	0x01, 0x95, 0x95, 0x95, 0x96, 0x40,
	0x00, 0x65, 0x65, 0x65, 0x56, 0x40,
	0x00, 0x19, 0x59, 0x55, 0x55, 0x90,
	0x00, 0x19, 0x55, 0x55, 0x55, 0x90,
	0x00, 0x56, 0x55, 0x55, 0x55, 0x90,
	0x01, 0xa9, 0x95, 0x55, 0x55, 0x64,
	0x06, 0x55, 0x95, 0x55, 0x55, 0x64,
	0x06, 0x55, 0x55, 0x55, 0x55, 0x64,
	0x01, 0xa9, 0x55, 0x55, 0x55, 0x64,
	0x00, 0x56, 0x95, 0x55, 0x55, 0x90,
	0x00, 0x01, 0x69, 0x55, 0x56, 0x40,
	0x00, 0x00, 0x16, 0xa5, 0x59, 0x00,
	0x00, 0x00, 0x01, 0x59, 0x64, 0x00,
	0x00, 0x00, 0x00, 0x06, 0x90, 0x00,
	0x00, 0x00, 0x00, 0x01, 0x40, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/*****************************************************************************
 *	Forward Declarations
 *****************************************************************************/
slim_int TBrowserLib_SetBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw);
slim_int TBrowserLib_RemoveBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw);

/*****************************************************************************
 *	Static Functions
 *****************************************************************************/
static slim_bool EBL_CreateMouseCursor(TWave *in_wave, TMouseCursor *out_cursor,
											slim_int in_to_type, slim_int in_width,
											slim_int in_height, void *in_bitmap,
											slim_int in_hotspot_x, slim_int in_hotspot_y)
{
	slim_byte *src, *dst, *dst_l;
	slim_int x, y, dst_rowbytes;
	TWWWPixelMap *pixmap;

	SLIM_ASSERT(in_to_type == SLIM_WWWPIXMAP_ARGB32);
	pixmap = &out_cursor->fPixelMap;
	TWWWPixelMap_Initialize(pixmap, &in_wave->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(pixmap, in_to_type);
	TWWWPixelMap_SetSize(pixmap, in_width, in_height);
	
	if (!TWWWPixelMap_AllocPixels(pixmap))
	{
		TWWWPixelMap_Finalize(pixmap);
		return slim_false;
	}

	src = in_bitmap;
	dst = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
	dst_rowbytes = SLIM_ROUNDUP_P2(in_width * sizeof(TColor), SLIM_WWWPIXMAP_SCANLINEALIGN);
	for (y = 0; y < in_height; y++)
	{
		dst_l = dst;
		for (x = 0; x < in_width; x++)
		{
			slim_int c = *src;
			switch (x & 3) {
			case 0:	c >>= 2;
			case 1:	c >>= 2;
			case 2:	c >>= 2;
			case 3:	c &= 3;
			}
			SLIM_POKE_32_NE_AL(dst_l, cSlim_CursorPalette[c]);
			if ((x & 3) == 3)
			{
				*src++;
			}
			dst_l += 4;
		}
		dst += dst_rowbytes;
	}
	TWWWPixelMap_UnlockPixel(pixmap);
	out_cursor->fHotspotX = in_hotspot_x;
	out_cursor->fHotspotY = in_hotspot_y;
	return slim_true;
}

static void EBL_waveScreenCallback(TWave *in_wave, TScreen *in_screen,
											 slim_int in_state)
{
	slim_int flag;

	if (in_state == WAVE_SCREEN_STATE_SETPROC)
	{
		flag = TScreen_Flag(in_screen);
		/* override Optional function */
		if (flag & WAVE_SCREEN_CAPS_STRETCHBLT)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_STRETCHBLT, waveStretchBltPeer);
		if (flag & WAVE_SCREEN_CAPS_DRAWLINE)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_DRAWLINE, waveDrawLinePeer);
		if (flag & WAVE_SCREEN_CAPS_FRAMERECT)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_FRAMERECT, waveFrameRectPeer);
		if (flag & WAVE_SCREEN_CAPS_FRAMEPOLYGON)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_FRAMEPOLYGON, waveFramePolygonPeer);
		if (flag & WAVE_SCREEN_CAPS_FILLPOLYGON)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_FILLPOLYGON, waveFillPolygonPeer);
		if (flag & WAVE_SCREEN_CAPS_FRAMEARC)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_FRAMEARC, waveFrameArcPeer);
		if (flag & WAVE_SCREEN_CAPS_FILLARC)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_FILLARC, waveFillArcPeer);

		if (flag & WAVE_SCREEN_CAPS_LOCKUNLOCKPIXEL)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_LOCKUNLOCKPIXEL, waveLockUnlockPixelMapPeer);
	
		if (flag & WAVE_SCREEN_CAPS_INVALRECT)
			TScreen_SetScreenProc(in_screen, WAVE_SCREEN_PROC_INVALRECT, waveInvalRectPeer);
	}
}


static slim_bool EBL_waveInitialize(TWave *self, slim_opaque *in_classctx,
						  slim_int in_sys_charset, slim_char *in_fontfamily,
						  TFontStyle *in_fontstyle, slim_int in_pixelmap_type,
						  slim_int in_pixelmap_type_a)
{
	slim_bool	ret = slim_false;
	slim_bool	retCursor = slim_false;
	slim_int	retGraphics = SLIM_E_GENERIC;
	slim_bool	retWnd = slim_false;
	slim_bool	retEvent = slim_false;

	slim_memset(self, 0, sizeof(TWave));
	self->fClassContexts = in_classctx;

	retCursor = TWave_Cursor_Initialize(self);
	if (retCursor)
	{

		WWWPixelMap_Initialize(&self->fWWWPixelMapClassPool);
		TResourceChain_SetPixelMapInfo(waveResourceSystemChain(),
									   &self->fWWWPixelMapClassPool,
									   in_pixelmap_type, in_pixelmap_type_a);

		/* default charset and default font style */
		retGraphics = TWave_Graphics_Initialize(self, in_sys_charset,
												in_fontfamily, in_fontstyle);
		if (SLIM_E_OK == retGraphics)
		{
			TWave_GUIStyle_Initialize(self);

			retWnd = TWave_Wnd_Initialize(self);
			if (retWnd)
			{
				retEvent = waveEventInitializePeer();
				if (retEvent)
				{
					TWave_Event_Initialize(self);

					/* clear cancel modal state */
					TWave_CancelModalState(self, slim_false, 0);
					ret = slim_true;
				}
			}
		}
	}

	/* Finalize moduls if an error occurs */
	if (!ret)
	{
		if (retCursor)
		{
			if (SLIM_E_OK == retGraphics)
			{
				if (retWnd)
				{
					TWave_Wnd_Finalize(self);
				}
				TWave_Graphics_Finalize(self);
			}
			TWave_Cursor_Finalize(self);
		}
	}

	return ret;
}

static void EBL_waveFinalize(hEBL self)
{
	sEBL	*iself = slim_handle_lock(self);
	slim_int	mode = -1;

	/* Finalize Wave Compo */
	TWave_FocusLayerCompo_UnregisterClass(&iself->fWave);
	TWave_BrowserCompo_UnregisterClass(&iself->fWave);
	TWave_WindowCompo_UnregisterClass(&iself->fWave);
	TWave_PaneCompo_UnregisterClass(&iself->fWave);
	TWave_ToolTipCompo_UnregisterClass(&iself->fWave);
	TWave_ToolBarCompo_UnregisterClass(&iself->fWave);
	TWave_TableCompo_UnregisterClass(&iself->fWave);
	TWave_MenuCompo_UnregisterClass(&iself->fWave);
	TWave_TabCompo_UnregisterClass(&iself->fWave);
#ifdef STB_PATCHES_102	/* Use pop up in EBL 3.5 */
	TWave_MenuCompo_UnregisterClass(&iself->fWave);
	TWave_TableCompo_UnregisterClass(&iself->fWave);
	TWave_ToolBarCompo_UnregisterClass(&iself->fWave);
#endif		/* end */
	TWave_DialogCompo_UnregisterClass(&iself->fWave);
	TWave_TextBoxCompo_UnregisterClass(&iself->fWave);
	TWave_ProgressCompo_UnregisterClass(&iself->fWave);
	TWave_LabelCompo_UnregisterClass(&iself->fWave);
	TWave_ChoiceCompo_UnregisterClass(&iself->fWave);
	TWave_ListCompo_UnregisterClass(&iself->fWave);
	TWave_ButtonCompo_UnregisterClass(&iself->fWave);
	TWave_StaticCompo_UnregisterClass(&iself->fWave);

	/* Finalize Wave System */
	mode = TWave_Cursor_Mode(&iself->fWave);
	if (mode == WAVE_CURSOR_MODE_WAVE || mode == WAVE_CURSOR_MODE_SYSTEM)
	{
		TWave_Cursor_UnregisterShape(&iself->fWave, 1);
		TWave_Cursor_UnregisterShape(&iself->fWave, 0);
	}

	/* detach all screens */
	TWave_Screen_Tidy(&iself->fWave);

	TWWWPixelMap_Finalize(&iself->fDefaultCursor1.fPixelMap);
	TWWWPixelMap_Finalize(&iself->fDefaultCursor0.fPixelMap);
	WWWPixelMap_Finalize(&iself->fWave.fWWWPixelMapClassPool);

	/* Wave Finalize */
	TWave_Graphics_Finalize(&iself->fWave);
	TWave_Wnd_Finalize(&iself->fWave);
	TWave_Event_Finalize(&iself->fWave);
	waveEventFinalizePeer();
	TWave_Cursor_Finalize(&iself->fWave);

	TWave_PWSInterface_Finalize(&iself->fWave, SLIM_AWS_DEVICE_DISPLAY,
								&iself->fPWSInterface, &iself->fEmbedIF);

	/* moved to EBL_finalize
	slim_lib_finalize();
	*/

	slimNetFinalizePeer();
	slimSystemFinalizePeer();
	
	slim_handle_unlock(self);
}

static slim_bool EBL_waveInitializeSystem(hEBL self)
{
	slim_bool		ret = slim_false;
	sEBL		*iself = slim_handle_lock(self);
	TScreen			*s;
	slim_bool		sw;
	slim_int		width, height;
	slim_int		cursor_mode;

	TWave_SetScreenStateCallbackProc(&iself->fWave, EBL_waveScreenCallback, WAVE_SCREEN_STATEMASK_SETPROC);
	if (iself->iIsMemmapOptional)
	{
		s = TWave_Screen_New(&iself->fWave, WAVE_SCREEN_CONTEXT_PRIMARY, WAVE_SCREEN_FLAG_NODIRTY, iself->fPixelMapType, iself->fPixelMapTypeA);
	}
	else
	{
	s = TWave_Screen_New(&iself->fWave, WAVE_SCREEN_CONTEXT_PRIMARY, 0, iself->fPixelMapType, iself->fPixelMapTypeA);
	}
	if (s != slim_nil)
	{
		/* attach screen */
		if (TScreen_Register(s))
		{
			/* setup cursor */
			s = TWave_Screen_GetPrimaryScreen(&iself->fWave);
			if (s)
			{
				if (TScreen_CursorCaps(s, &width, &height, &sw))
				{
					/* set cursor mode */
					cursor_mode = (sw) ? WAVE_CURSOR_MODE_WAVE : WAVE_CURSOR_MODE_SYSTEM;
					TWave_Cursor_SetMode(&iself->fWave, cursor_mode, 0, width, height);

					/* prepare WAVE cursor peer */
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_GETMOUSEPOS, waveGetMousePosPeer);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_GETMODIFIERS, waveGetModifiersPeer);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_CREATECURSORSHAPE, waveCreateCursorShapePeer);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_DISPOSECURSORSHAPE,	waveDisposeCursorShapePeer);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_SETCURSORSHAPE,	waveSetCursorShapePeer);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_SHOWCURSOR,	waveShowCursorPeer);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_SETCURSORPOS, waveSetCursorPosPeer);

					/* register cursor shape */
					if (cursor_mode == WAVE_CURSOR_MODE_WAVE)
					{
					     TWave_Cursor_RegisterShape(&iself->fWave, 0, iself->fCursors[0]->fHotspotX, iself->fCursors[0]->fHotspotY, 0, &iself->fCursors[0]->fPixelMap);
					     TWave_Cursor_RegisterShape(&iself->fWave, 1, iself->fCursors[1]->fHotspotX, iself->fCursors[1]->fHotspotY, 0, &iself->fCursors[1]->fPixelMap);
					     TWave_Cursor_SetShape(&iself->fWave, 0);
				}
				}
				else
				{
					/* don't use mouse cursor */
					TWave_Cursor_SetMode(&iself->fWave, WAVE_CURSOR_MODE_NONE, 0, 0, 0);
					TWave_Event_SetMouseMoveRate(&iself->fWave, -1);

					/* prepare WAVE cursor peer */
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_GETMOUSEPOS, slim_nil);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_GETMODIFIERS, slim_nil);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_CREATECURSORSHAPE, slim_nil);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_DISPOSECURSORSHAPE, slim_nil);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_SETCURSORSHAPE, slim_nil);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_SHOWCURSOR, slim_nil);
					TWave_SetSystemProc(&iself->fWave, WAVE_SYSTEM_PROC_SETCURSORPOS, slim_nil);
				}

				ret = slim_true;
			}
		}
		else
		{
			if (s)
			{
				TScreen_Delete(s);
			}
		}
	}

	return ret;
}

static TWavePWSContext* EBL_waveNewPWSContext(hEBL self,
												   TPWSInterface *inout_pwsif,
												   TPWSEmbedInterface *inout_embedif)
{
	TWavePWSContext *pwsctx = slim_nil;

	pwsctx = (TWavePWSContext *)slim_memory_alloc(sizeof(TWavePWSContext));
	if (pwsctx == slim_nil) {
		return slim_nil;
	}
	if (!TWavePWSContext_Initialize(pwsctx)) {
		slim_memory_free(pwsctx);
		return slim_nil;
	}
	return pwsctx;
}

static TBrowser* EBL_newBrowserProc(hEBL self)
{
	TBrowser *br = slim_nil;
	(void)self;

	br = slim_memory_alloc(sizeof(TBrowser));
	if (br != slim_nil)
	{	
		if (!TBrowser_StandardInitialize(br))
		{
			slim_memory_free(br);
		}
	}
	return br;
}

static void EBL_deleteBrowserProc(hEBL self, TBrowser *br)
{
	TBrowser_StandardFinalize(br);
	slim_memory_free(br);
}

static slim_int EBL_browserInitialize(hEBL self, TBrowserLib *in_lib,
						   TBrowser *in_browser, TAWSInterface *in_aws,
						   TAWSEmbedInterface *in_embed_aws,
						   slim_int in_pixmap_type, slim_int in_pixmap_type_a)
{
	return TBrowserLib_Initialize(in_lib, in_browser, (void *)in_aws,
								  (void *)in_embed_aws, in_pixmap_type, in_pixmap_type_a);
}

static void EBL_browserFinalize(hEBL self, TBrowserLib *in_lib,
									 TBrowser *in_browser)
{
	TBrowserLib_Finalize(in_lib);
}

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
static TUIEventHandler* EBL_createUIEventHandler(hEBL self)
{
	sEBL		*iself = slim_handle_lock(self);
	TUIEventHandler *handler = slim_nil;

	handler = (TUIEventHandler *)slim_memory_alloc(sizeof(TUIEventHandler));
	if (handler)
	{
		slim_memset(handler, 0, sizeof(TUIEventHandler));
		TUIEventHandler_Initialize(handler, iself->browserLib->fBrowser);
		TUIEventHandler_RegisterDefaultDOMFilter(handler, SLIM_NF_BRUIEV_KEYDOWN, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
		TUIEventHandler_RegisterDefaultDOMFilter(handler, SLIM_NF_BRUIEV_KEYUP, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
		TUIEventHandler_RegisterDefaultDOMFilter(handler, SLIM_NF_BRUIEV_KEYCHAR, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
		TUIEventHandler_RegisterDefaultDOMFilter(handler, SLIM_NF_BRUIEV_MOUSEDOWN, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
		TUIEventHandler_RegisterDefaultDOMFilter(handler, SLIM_NF_BRUIEV_MOUSEUP, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
		TUIEventHandler_RegisterDefaultDOMFilter(handler, SLIM_NF_BRUIEV_MOUSEMOVE, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
	}
	slim_handle_unlock(self);
	return handler;
}

static void EBL_deleteUIEventHandler(TUIEventHandler *in_handler)
{
	TUIEventHandler_Finalize(in_handler);
	slim_memory_free(in_handler);
}
#endif

static void EBL_waveDeletePWSContext(hEBL self, TWavePWSContext *in_ctx,
										  TPWSInterface *inout_pwsif,
										  TPWSEmbedInterface *inout_embedif)
{
	TWavePWSContext_Finalize(in_ctx);
	slim_memory_free(in_ctx);
}

static void EBL_PLTextRestrictionTranslate(hEBL self, TAWSControl in_textbox,
										   sEBLFepParam *inout_param,
										   TString *inout_format)
{
	slim_int			rest_type;
	slim_int			pos, len;
	TAWSControlInfo		info;
	sEBL			*iself = slim_handle_lock(self);

	slim_memset(&info, 0, sizeof(TAWSControlInfo));
	TPWSControl_GetControlInfo(in_textbox, &info);
	inout_param->fMaxLength = info.fMaxLength;
	rest_type = info.fInputRestriction;

	inout_param->fFlag = SLIM_FLAG_NONE;
	inout_param->fEchoChar = 0;

	inout_param->fFlag |= EBL_E_TEXTBOX_FLAG_LIMIT_CHARS;
	if (inout_param->fMaxLength == -1 ||
		inout_param->fMaxLength > iself->fTextBoxLimitLength)
	{
		inout_param->fMaxLength = iself->fTextBoxLimitLength;
	}

	slim_handle_unlock(self);

	switch(info.fInputType)
	{
		case SLIM_PAGEINPUT_TEXT:
		{
			inout_param->fTextBoxCompoType = EBL_E_TEXTBOX_TYPE_FIELD;
			break;
		}
		case SLIM_PAGEINPUT_PASSWORD:
		{
			inout_param->fTextBoxCompoType = EBL_E_TEXTBOX_TYPE_FIELD | EBL_E_TEXTBOX_TYPE_PASSWORD;
			inout_param->fEchoChar = SLIM_C('*');
			break;
		}
		case SLIM_PAGEINPUT_TEXTAREA:
		{
			inout_param->fTextBoxCompoType = EBL_E_TEXTBOX_TYPE_AREA;
			break;
		}
		default:
		{
			SLIM_ASSERT(slim_false);
			inout_param->fTextBoxCompoType = EBL_E_TEXTBOX_TYPE_FIELD;
			break;
		}
	}

	TPWSControl_GetPosition(in_textbox, &inout_param->fTextBoxCompoRect.fX,
							&inout_param->fTextBoxCompoRect.fY);
	TPWSControl_GetGeometry(in_textbox, &inout_param->fTextBoxCompoRect.fWidth,
							&inout_param->fTextBoxCompoRect.fHeight);

	TPWSTextControl_GetSelect(in_textbox, &pos, &len);
	inout_param->fSelectedRangeStart = pos;
	inout_param->fSelectedRangeEnd = pos + len;
	inout_param->fSelectedRangeDirection = 0; /* not used */

	inout_param->fCharset = info.fCharset; 
	inout_param->fFontID = (slim_int)info.fAWSFont; 
	inout_param->fFormat = slim_nil;

	switch (rest_type)
	{
		case SLIM_AWS_INPUT_REST_NONE:
#ifdef SLIM_CONFIG_USE_HBBTV
		case SLIM_STYLE_ENUM_NONE:
#endif
		{
			inout_param->fTextBoxCompoUsage = EBL_E_TEXTBOX_USAGE_NONE;
			break;
		}
		case SLIM_AWS_INPUT_REST_NUM:
#ifdef SLIM_CONFIG_USE_HBBTV
		case SLIM_STYLE_ENUM_NUMERIC:
#endif
		{
			inout_param->fTextBoxCompoUsage = EBL_E_TEXTBOX_USAGE_NUM;
			break;
		}
		case SLIM_AWS_INPUT_REST_ZEN_KANA:
		{
			*inout_format = slim_nil;
			inout_param->fTextBoxCompoUsage = EBL_E_TEXTBOX_USAGE_ZEN_KANA;
			break;
		}
		case SLIM_AWS_INPUT_REST_HAN_KANA:
		{
			*inout_format = slim_nil;
			inout_param->fTextBoxCompoUsage = EBL_E_TEXTBOX_USAGE_HAN_KANA;
			break;
		}
		case SLIM_AWS_INPUT_REST_ALPHA:
#ifdef SLIM_CONFIG_USE_HBBTV
		case SLIM_STYLE_ENUM_ALPHA_NUMERIC:
#endif
		{
			*inout_format = slim_nil;
			inout_param->fTextBoxCompoUsage = EBL_E_TEXTBOX_USAGE_ALPHA;
			break;
		}
		default:
		{
			SLIM_ASSERT(slim_false);
			break;
		}
	}
}

static TString EBL_ConvertCRLF(slim_char *in_base, slim_int in_len,
									slim_char *in_to, slim_int in_to_len)
{
	TStringFormatCookie cookie;
	slim_split_ss ss[2];
	slim_bool split, result;
	TString ret;

	ret = String_NewSS(SLIM_T(""), in_len);
	if (ret){
		SLIM_SPLIT_SS_SET(ss[0], in_base, in_len);
		TString_StartFormat(ret, &cookie);
		result = slim_true;
		do {
			split = slim_splboth_char(ss, SLIM_C('\x0a'));
			if (!split) {
				SLIM_SPLIT_SS_SET(ss[0], ss[1].s, ss[1].len);
				split = slim_splboth_char(ss, SLIM_C('\x0d'));
			} else if (ss[1].s[ss[1].len - 1] == SLIM_C('\x0d')) {
				ss[1].len--;
			}
			result = result && TString_FormatSS(ret, &cookie, ss[1].s, ss[1].len);
			if (split) {
				result = result && TString_FormatSS(ret, &cookie, in_to, in_to_len);
			}
		} while (split && result);

		TString_EndFormat(ret, &cookie);

		if (!result) {
			TString_Delete(result);
			ret = slim_nil;
		}
	}
	return ret;
}

slim_bool EBL_PLTextResultProc(hEBL self, slim_int in_result,
								    slim_char *in_s, slim_int in_len,
									slim_opaque in_arg)
{
	TString convert, str;
	TAWSControl textbox;
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	sEBL	*iself;
#endif

	textbox = (TAWSControl)in_arg;
	if (!textbox)
	{
		return slim_false;
	}

	switch (in_result)
	{
		case EBL_E_TEXTBOX_RESULT_OK:
		{
			convert = EBL_ConvertCRLF(in_s, in_len, SLIM_T("\x0a"), 1);
			if (convert)
			{
				TPWSTextControl_SetText(textbox, convert);
				TPWSTextControl_SetSelect(textbox, 0, 0);
				TString_Delete(convert);
			}
			else
			{
				str = String_NewSS(in_s, in_len);
				if (str) {
					TPWSTextControl_SetText(textbox, str);
					TPWSTextControl_SetSelect(textbox, 0, 0);
					TString_Delete(str);
				}
			}
			TPWSControl_SetEditing(textbox, slim_false);
			break;
		}
		case EBL_E_TEXTBOX_RESULT_CANCEL:
		{
			TPWSControl_SetEditing(textbox, slim_false);
			break;
		}
		case EBL_E_TEXTBOX_RESULT_ABORT:
		{
			break;
		}

		default:
		{
			SLIM_ASSERT(slim_false);
			break;
		}
	}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	if (in_result == EBL_E_TEXTBOX_RESULT_OK ||
		in_result == EBL_E_TEXTBOX_RESULT_CANCEL)
	{
		iself = slim_handle_lock(self);
		TWave_Wnd_UpdateGuidance(&iself->fWave);
		slim_handle_unlock(self);
	}
#endif

	return slim_true;
}

static slim_bool EBL_PLTextIMEStart(hEBL self, TAWSControl in_textbox,
										 slim_char *in_string, slim_int in_length)
{

	sEBLFepParam			param;
	slim_bool				ret = slim_false;
	TString					format;
	sEBL				*iself = slim_handle_lock(self);
	EBL_onTextInputType		proc = 0;

	slim_memset(&param, 0, sizeof(sEBLFepParam));
	format = slim_nil;
	param.fTemplate = in_string;

	param.fFormInputCtrl = in_textbox;

	EBL_PLTextRestrictionTranslate(self, in_textbox, &param, &format);

	if (format)
	{
		param.fFormat = TString_Lock(format);
	}
	else
	{
		param.fFormat = slim_nil;
	}

	proc = iself->texteditorproc;
	TBrowserLib_Suspend(iself->browserLib);

	/* UI TextEditor Callback */
	if (proc)
	{
		ret = (*proc)(self, iself->callback_arg, &param);
	}
	
	if (ret == slim_false)
	{
		TBrowserLib_Resume(iself->browserLib);
	}

	if (format)
	{
		TString_Unlock(format);
	}

	slim_handle_unlock(self);
	return ret;
}

static slim_bool EBL_PLTextIMEEnterProc(TAWSControl in_textbox, slim_opaque in_arg)
{
	slim_bool	ret = slim_false;
#ifdef EBL_USE_PLATFORM_EDITOR
	hEBL	self = (hEBL)in_arg;
	TAWSControlInfo info;
	TString tmp, tmp2;

	TPWSControl_GetControlInfo(in_textbox, &info);
	if (info.fReadonly)
	{
		return slim_false;
	}

	tmp = TPWSTextControl_GetText(in_textbox);
	if (tmp)
	{
		tmp2 = EBL_ConvertCRLF(TString_Lock(tmp), TString_Length(tmp), SLIM_T("\x0d\x0a"), 2);
		TString_Unlock(tmp);
		if (tmp2)
		{
			ret = EBL_PLTextIMEStart(self, in_textbox, TString_Lock(tmp2), TString_Length(tmp2));
			TString_Unlock(tmp2);
			TString_Delete(tmp2);
		}
	}
	else
	{
		TString str = String_NewCS(SLIM_T(""));
		if (str)
		{
			ret = EBL_PLTextIMEStart(self, in_textbox, TString_Lock(str), 0);
			TString_Unlock(str);
			TString_Delete(str);
		}
	}
#endif

	return ret;
}

static slim_bool EBL_PLTextIMELeaveProc(TAWSControl in_textbox, slim_opaque in_arg)
{
	slim_bool	ret = slim_false;
/*
	hEBL	self = (hEBL)in_arg;
	sEBL	*iself = slim_handle_lock(self);
	//TFEPManager_FEPAbort(&agw->fFEPManager);
	slim_handle_unlock(self);
*/
	return ret;
}

void EBL_setPaneScrollPosProc(TAWSPane in_pane, slim_int in_which,
								   slim_int in_start, slim_int in_len,
								   slim_int in_denom)
{
	TBrowserPane	*bp;
	TBrowserWindow	*bw;
	TBrowserCompo	bc;
	TWindowCompo	wc;
	hEBL		self;
	sEBL		*iself;
	hEBLPanel		panel;


	if (in_pane)
	{
		bp = TPWSPane_GetBrowserPane(in_pane);
		bw = TBrowserPane_BrowserWindow(bp);
		wc = (TWindowCompo)TBrowserWindow_AWSWindow(bw);

		SLIM_ASSERT(wc != slim_nil);
		SLIM_ASSERT(TWnd_IsInstanceOf(wc, TWave_WindowCompo_ClassHandle(TWnd_Wave(wc))));

		bc = TWindowCompo_BrowserCompo(wc);
		if (bc != slim_nil)
		{
			SLIM_ASSERT(TWnd_IsInstanceOf(bc, TWave_BrowserCompo_ClassHandle(TWnd_Wave(bc))));
			self = (slim_handle)TBrowserCompo_GlueApp(bc);
			if (self != slim_nil)
			{
				iself = slim_handle_lock(self);

				if (iself->fScrollPositionProc)
				{
					panel = (hEBLPanel)TWindowCompo_UserData(wc);

					if (panel != slim_nil)
					{
						if (in_which & SLIM_AWS_PANE_VSCROLL)
						{
							(*iself->fScrollPositionProc)(panel, EBL_E_SCROLLTYPE_VERTICAL,
														  in_start, in_len, in_denom);
						}
						if (in_which & SLIM_AWS_PANE_HSCROLL)
						{
							(*iself->fScrollPositionProc)(panel, EBL_E_SCROLLTYPE_HORIZONTAL,
														  in_start, in_len, in_denom);
						}
					}
				}

				slim_handle_unlock(self);
			}
		}

		/* PWS set pane scrollback */
		PWSSetPaneScrollPos(in_pane, in_which, in_start, in_len, in_denom);
	}
}

void EBL_showPaneScrollProc(TAWSPane in_pane, slim_int in_which, slim_bool in_show)
{
	if (in_show == slim_false)
	{
		EBL_setPaneScrollPosProc(in_pane, in_which, -1, -1, -1);
	}

	/* PWS show pane scrollback */
	PWSShowPaneScroll(in_pane, in_which, in_show);
}

void EBL_drawFocusOutline(TGraphics *in_g, TRect *in_r, slim_int in_size,
							   TColor in_color)
{
	TRect r, rr;
	slim_int hv1, hv2;

	TRect_SetRect(&r, in_r);
	TRect_Inset(&r, -in_size, -in_size);
	hv1 = in_size / 2; hv2 = in_size - hv1;
	TRect_SetXYWH(&rr, r.fX + hv1, r.fY + hv1, r.fX + r.fWidth - hv2, r.fY + r.fHeight - hv2);

	TGraphics_SetColor(in_g, in_color);
	TGraphics_FrameRect(in_g, &r, in_size);
}

#ifdef STB_PATCHES_099
#ifdef EZB_USE_NUMPAD_ENTRY
extern EBL_CB_drawafterfocusoutline gDrawAfterFocusOutlineproc;
#endif
#endif

static void EBL_pws_draw_focus_outline(TAWSPane in_pane, TAWSDrawContext in_dc,
									   TRect *in_r, slim_int in_size)
{
	TGraphics *g = (TGraphics *)in_dc;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef SLIM_CONFIG_DEBUG
	TWnd pane = (TWnd)in_pane;
#endif
#else
	TWnd pane = (TWnd)in_pane;
#endif
	TWavePWSContext *pwsctx;
	TColor color;

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	pwsctx = TPaneCompo_WavePWSContext(in_pane);
	color = TWavePWSContext_DrawFocusOutlineColor(pwsctx);
	EBL_drawFocusOutline(g, in_r, in_size, color);
#ifdef STB_PATCHES_099
#ifdef EZB_USE_NUMPAD_ENTRY
#ifdef PLATE_HAS_POINTER_TO_TBrowserPane
    {	
	TBrowserPane *bp = TPWSPane_GetBrowserPane(in_pane);

	if (ctx->fBrowserPane)
	{
	    TBrowserWindow *bw = TBrowserPane_BrowserWindow(ctx->fBrowserPane);
	    if (bw)
	    {
		hEBLPanel panelFocused = (hEBLPanel)bw->fUserData;	
		if (panelFocused)
		{
		    sEBLPanel *ipanelFocused = slim_handle_lock(panelFocused);
		    sEBL *iebl = (sEBL *)slim_handle_lock(ipanelFocused->ebl);
	    
		    if(iebl->fDrawAfterFocusOutlineproc)
			iebl->fDrawAfterFocusOutlineproc(g);
	    
		    slim_handle_unlock(ipanelFocused->ebl);
		    slim_handle_unlock(panelFocused);
		}
	    }
	}
	TPLPlate_UnlocateContext(in_pane);
    }
#else
    if(gDrawAfterFocusOutlineproc)
	gDrawAfterFocusOutlineproc(g);
#endif /* PLATE_HAS_POINTER_TO_TBrowserPane */
#endif /* EZB_USE_NUMPAD_ENTRY */
#endif /* STB_PATCHES_099 */
}

static void EBL_pws_notify_focus_proc(TAWSWindow in_window, TAWSPane in_pane,
									  TAWSControl in_control, TAWSWindow in_blur_window,
									  TAWSPane in_blur_pane, TAWSControl in_blur_control)
{
	TWindowCompo wc;
	TBrowserCompo bc;

	wc = TAWSWindow_GetWindowCompo(in_window);
	if (wc == slim_nil) {
		return;
	}
	bc = TWindowCompo_BrowserCompo(wc);
	if (bc == slim_nil) {
		return;
	}

	/* TGlueApp_UpdateUIGuidance(app, wc); */
	WavePWS_NotifyFocus(in_window, in_pane, in_control, in_blur_window, in_blur_pane, in_blur_control);
}
#ifdef EBL_USE_DRAWATONCE
void ForceToReFlush(hEBL in_ebl)
{
	sEBL		*iself = slim_handle_lock(in_ebl);
	iself->fFlushPaint = slim_true;
	slim_handle_unlock(in_ebl);
}
#endif

/*****************************************************************************
 *	API
 *****************************************************************************/
slim_int EBL_initInstance(hEBL self, slim_int in_pixelmap_type,
							   slim_int in_pixelmap_typeA)
{
	slim_int		ret = SLIM_E_GENERIC;
	sEBL			*iself = slim_handle_lock(self);
	slim_bool		init_wave;
	slim_bool		init_fep;
	TScreen			*screen;
	TRect			geometry;
	TRect			clip;
	TPWSInterface	*pws_interface;
	slim_int		i;

#ifdef EBL_USE_SKINCONVERTER
	sEBLSkinConverter *converter;
#endif

	slim_bool		retWave = slim_false;

	iself->fPixelMapType = in_pixelmap_type;
	iself->fPixelMapTypeA = in_pixelmap_typeA;

	init_wave = slim_false;
	init_fep = slim_false;
#ifdef EBL_USE_JAVASCRIPT_EXT
	iself->fUserRegisteredExtClass = slim_false;
#endif
	/* wave initialize */
	if (EBL_waveInitialize(&iself->fWave, iself->fWaveClassContext, SLIM_CHARSET_SHIFT_JIS,
						 slim_nil, (TFontStyle*)&cSystemFontStyle,
						 iself->fPixelMapType, iself->fPixelMapTypeA))
	{	
		/* suspend start window system */
		TWave_Event_Suspend(&iself->fWave);

		/* create default mouse cursor */

		for (i = 0; i < EBL_C_MAX_MOUSECURSORS; i++)
		{
			iself->fCursors[i] = slim_nil;
		}

		EBL_CreateMouseCursor(&iself->fWave, &iself->fDefaultCursor0,
								   SLIM_WWWPIXMAP_ARGB32, 24, 24,
								   (slim_byte *)&cSlim_CursorShape0,
								   CURSOR0_HOTSPOT_X, CURSOR0_HOTSPOT_Y);

		EBL_CreateMouseCursor(&iself->fWave, &iself->fDefaultCursor1,
								   SLIM_WWWPIXMAP_ARGB32, 24, 24,
								   (slim_byte *)&cSlim_CursorShape1,
								   CURSOR1_HOTSPOT_X, CURSOR1_HOTSPOT_Y);

		iself->fCursors[0] = &iself->fDefaultCursor0;
		iself->fCursors[1] = &iself->fDefaultCursor1;

		retWave = EBL_waveInitializeSystem(self);
		if (retWave)
		{
			TWave_StaticCompo_RegisterClass(&iself->fWave);
			TWave_ButtonCompo_RegisterClass(&iself->fWave);
			TWave_ListCompo_RegisterClass(&iself->fWave);
			TWave_ChoiceCompo_RegisterClass(&iself->fWave);
			TWave_LabelCompo_RegisterClass(&iself->fWave);
			TWave_ProgressCompo_RegisterClass(&iself->fWave);
			TWave_TextBoxCompo_RegisterClass(&iself->fWave);
			TWave_TextBoxCompo_SetKeyboardProc(&iself->fWave, slim_nil);
			TWave_DialogCompo_RegisterClass(&iself->fWave);
			TWave_TabCompo_RegisterClass(&iself->fWave);
#ifdef STB_PATCHES_102	/* Use pop up in EBL 3.5 */
			TWave_MenuCompo_RegisterClass(&iself->fWave);
			TWave_TableCompo_RegisterClass(&iself->fWave);
			TWave_ToolBarCompo_RegisterClass(&iself->fWave);
#endif		/* end */
			TWave_PaneCompo_RegisterClass(&iself->fWave);
			TWave_WindowCompo_RegisterClassX(&iself->fWave, slim_false);
			TWave_ToolTipCompo_RegisterClass(&iself->fWave);

			TWave_BrowserCompo_RegisterClass(&iself->fWave);
			TWave_FocusLayerCompo_RegisterClass(&iself->fWave);

			TWave_PWSInterface_Initialize(&iself->fWave, SLIM_AWS_DEVICE_DISPLAY,
										  &iself->fPWSInterface, &iself->fEmbedIF);
			slim_memcpy(&iself->fFontDatabase, iself->fPWSInterface.fFontDatabase,
						sizeof(TFontDatabase));
			iself->fPWSInterface.fFontDatabase = &iself->fFontDatabase;

			TWave_PaneCompo_SetClassStyle(&iself->fWave,
										  (TPaneCompoStyle *)&cSlim_PaneCompoStyle);

			pws_interface = &iself->fPWSInterface;
			screen = TWave_Screen_GetPrimaryScreen(&iself->fWave);

			TScreen_Geometry(screen, &geometry);
			pws_interface->fDeviceCaps.fScreenWidth = geometry.fWidth;
			pws_interface->fDeviceCaps.fScreenHeight = geometry.fHeight;

			TScreen_ClipRect(screen, &clip);
			TRect_SetRect(&pws_interface->fDeviceCaps.fScreenAvailRect, &clip);
			
			switch (TScreen_PixelMapType(screen))
			{
				case SLIM_WWWPIXMAP_RGB8:
				case SLIM_WWWPIXMAP_ARGB8:
				case SLIM_WWWPIXMAP_RGB8MASK:
				case SLIM_WWWPIXMAP_RGB8_PAL216:
				case SLIM_WWWPIXMAP_ARGB8_PAL216:
				case SLIM_WWWPIXMAP_RGB8MASK_PAL216:
				case SLIM_WWWPIXMAP_SPECIAL8:
				case SLIM_WWWPIXMAP_SPECIAL8MASK:
				{
					pws_interface->fDeviceCaps.fColorDepth = 8;
					pws_interface->fDeviceCaps.fPixelDepth = 8;
					break;
				}
				case SLIM_WWWPIXMAP_RGB12:
				case SLIM_WWWPIXMAP_ARGB12:
				case SLIM_WWWPIXMAP_RGB12MASK:
				case SLIM_WWWPIXMAP_RGB16:
				case SLIM_WWWPIXMAP_RGB16_RE:
				case SLIM_WWWPIXMAP_ARGB16:
				case SLIM_WWWPIXMAP_ARGB16_RE:
				case SLIM_WWWPIXMAP_RGB16MASK:
				case SLIM_WWWPIXMAP_RGB16MASK_RE:
				case SLIM_WWWPIXMAP_RGAB16:
				case SLIM_WWWPIXMAP_SPECIAL16:
				case SLIM_WWWPIXMAP_SPECIAL16MASK:
				{
					pws_interface->fDeviceCaps.fColorDepth = 16;
					pws_interface->fDeviceCaps.fPixelDepth = 16;
					break;
				}
				case SLIM_WWWPIXMAP_RGB32:
				case SLIM_WWWPIXMAP_ARGB32:
				case SLIM_WWWPIXMAP_RGB32MASK:
				case SLIM_WWWPIXMAP_SPECIAL32:
				case SLIM_WWWPIXMAP_SPECIAL32MASK:
				{
					pws_interface->fDeviceCaps.fColorDepth = 32;
					pws_interface->fDeviceCaps.fPixelDepth = 32;
					break;
				}
				default:
				{
					SLIM_ASSERT(slim_false);
					break;
				}
			}

			pws_interface->fDrawFocusOutlineProc = EBL_pws_draw_focus_outline;
			pws_interface->fNotifyFocusProc = EBL_pws_notify_focus_proc;

			iself->fTextBoxLimitLength = WIRELESS_AWS_TEXTBOX_LIMIT_LENGTH;
			iself->fWavePWSContextNewProc = EBL_waveNewPWSContext;
			iself->fWavePWSContextDeleteProc = EBL_waveDeletePWSContext;

#ifdef EBL_USE_SKINCONVERTER
			converter = EBL_skinConverter_New(&iself->fWave.fWWWPixelMapClassPool,
												   iself->fPixelMapType,
												   iself->fPixelMapTypeA);
			if (converter != slim_nil)
			{
				ret = SLIM_E_OK;
				iself->fSkinConverter = converter;
			}
#else
			ret = SLIM_E_OK;
#endif
		}
	}

	slim_handle_unlock(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if ((SLIM_E_GENERIC == ret) && (retWave))
	{
		EBL_waveFinalize(self);
	}
#endif
	return ret;
}

void EBL_finalizeInstance(hEBL self)
{
#ifdef EBL_USE_SKINCONVERTER
	sEBL	*iself = slim_handle_lock(self);
	EBL_skinConverter_Delete(iself->fSkinConverter);
	slim_handle_unlock(self);
#endif

	EBL_waveFinalize(self);
}

slim_bool EBL_initSlimWave(void *in_heap, sEBLEnvironmentPrefs in_envPrefs)
{
	slim_bool	ret = slim_false;
	slim_int	init_net = SLIM_E_GENERIC;
	
	slimSystemInitializePeer();
	init_net = slimNetInitializePeer();
	if (init_net == SLIM_E_OK)
	{	
#ifdef SLIM_CONFIG_MOD_MEMORY
		TTankPeerProcs  procs;
		TTankInfo		info;
#endif
		/* initialize */
#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
		slim_lib_initialize(slim_nil, 0);
#else
		slim_lib_initialize(in_heap, in_envPrefs.heapSize);
#endif
		wave_init_global_variables();

		/* setup random seed */

		slim_set_random_seed(slimGetTickCount());

#ifdef SLIM_CONFIG_MOD_MEMORY
		/*procs = &in_info->fTankPeerProcs;*/

		procs.fTankPeerAllocProc = in_envPrefs.mallocProc;
		procs.fTankPeerRellocProc = in_envPrefs.reallocProc;
		procs.fTankPeerFreeProc = in_envPrefs.freeProc;

		if (procs.fTankPeerAllocProc && procs.fTankPeerRellocProc && procs.fTankPeerFreeProc)
		{
			slim_tank_set_peer_procs(&procs);

			info.fMaxTotalBytes = in_envPrefs.tankMemoryMaxTotalBytes;
			info.fMinSubTankBytes = in_envPrefs.tankMemoryMinSubTankBytes;
			info.fAutoExtend = in_envPrefs.tankMemoryAutoExtend;

			slim_tank_set_tank_info(&info);
		}
#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */

		ret = slim_true;
	}

	return ret;
}

TWindowCompo EBL_NewWindowCompo(hEBL self, slim_int *out_pos)
{
	TWindowCompo	wc = slim_nil;
	TBrowserWindow	*bw = slim_nil;
	TBrowserCompo	frame;
	sEBL	*iself;

	iself = slim_handle_lock(self);

	frame = iself->browserFrame;
	wc  = TBrowserCompo_NewWindow(frame, out_pos);
	if(wc)
	{
		bw = TWindowCompo_BrowserWindow(wc);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
		TWindowCompo_SetUIEventHandler(wc, iself->fUIEventHandler);
#endif

		if(SLIM_E_OK != TBrowserLib_SetBrowserWindow(iself->browserLib, bw))
		{
			slim_bool ret;
			ret = TBrowserCompo_WindowDelete(frame, wc);
			SLIM_ASSERT(ret);
			return slim_nil;
		}
	}

	slim_handle_unlock(self);

	return wc;
}

TBrowserLib* EBL_createBrowserLib(hEBL self, TRect *in_bounds, TBrowserCompo *out_frame)
{
	sEBL			*iself = slim_handle_lock(self);
	TPWSGlobalContext	*pwsctx = slim_nil;
	TPWSPrefSet			prefset;
	TBrowserCompo		bc = slim_nil;
	TPWSInterface		*pws_if;
	TPWSEmbedInterface	*embed_if;

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	TUIEventHandler		*handler = slim_nil;
#endif
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	slim_bool			init_vp = slim_false;
#endif

	/*slim_int			amount = iself->fDefaultMarqueeScrollAmount;*/
	slim_int			init_lib = SLIM_E_GENERIC;

	slim_bool			apply_skin = slim_false;
	TWnd				active_desktop;

	iself->browserLib = slim_memory_zeroalloc(sizeof(TBrowserLib));
	if(!iself->browserLib)
	{
		goto error_exit;
	}

	iself->browserLib->fBrowser = EBL_newBrowserProc(self);
	if(!iself->browserLib->fBrowser)
	{
		goto error_exit;
	}
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION  /* CE-HTML Extension : Set Accept-Charset header */
	if (iself->browserLib->fBrowser->fHTTPChannelClass.fAuxHeader) {
		TString_Delete(iself->browserLib->fBrowser->fHTTPChannelClass.fAuxHeader);
	}
	iself->browserLib->fBrowser->fHTTPChannelClass.fAuxHeader = String_NewCS(CEA_ACCEPTCHARSET_STRING);
#endif /* CE-HTML Extension */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	TBrowser_CEHTML_Initialize(iself->browserLib->fBrowser);
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

	active_desktop = TWave_ActiveDesktopWnd(&iself->fWave);
	bc  = (TBrowserCompo)TWave_BrowserCompo_New(&iself->fWave, active_desktop,
											    in_bounds,
												iself->browserLib->fBrowser);
	if(!bc)
	{
		goto error_exit;
	}

	iself->fWavePWSContext = (TWavePWSContext *)slim_memory_alloc(sizeof(TWavePWSContext));

	if (!iself->fWavePWSContext)
	{
		goto error_exit;
	}
	
	if (!TWavePWSContext_Initialize(iself->fWavePWSContext))
	{
		slim_memory_free(pwsctx);
		return slim_nil;
	}

	if (iself->fWavePWSContext == slim_nil)
	{
		goto error_exit;
	}

	TWavePWSContext_EnableEmbedFullScreenFocus(iself->fWavePWSContext, slim_true);
	TWavePWSContext_SetDrawFocusOutlineColor(iself->fWavePWSContext, SLIM_COLOR_BLACK);
	TWavePWSContext_EnableFramedFocus(iself->fWavePWSContext, slim_false);
	TWavePWSContext_SetUserData(iself->fWavePWSContext, (slim_opaque)self);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	handler = EBL_createUIEventHandler(self);
	if (handler == slim_nil)
	{
		goto error_exit;
	}
	iself->fUIEventHandler = handler;
#endif

	/*if(amount > 0)
	{
		iself->browserLib->fBrowser->fPageEditorClass.fDefaultMarqueeScrollAmount = amount;
	}*/
	pws_if = &iself->fPWSInterface;
	embed_if = &iself->fEmbedIF;

	init_lib = EBL_browserInitialize(self, iself->browserLib, iself->browserLib->fBrowser,
										  slim_nil, slim_nil,
										  iself->fPixelMapType,
										  iself->fPixelMapTypeA);

	/* Set custom focus handler */
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
	EBLUtil_FocusHandler_Initialize(&iself->browserLib->fDefaultFocusHandler,
									iself->browserLib->fBrowser, SLIM_NF_BRFOCUS_TYPE_SEARCH_2WAY);
	TFocusHandler_SetAutoClear(&iself->browserLib->fDefaultFocusHandler, slim_true);
	TFocusHandler_SetNoHScroll(&iself->browserLib->fDefaultFocusHandler, slim_true);
	TBrowserLib_SetFocusHandler(iself->browserLib,&iself->browserLib->fDefaultFocusHandler);
#endif

	if (init_lib != SLIM_E_OK)
	{
		goto error_exit;
	}
	pwsctx = slim_memory_zeroalloc(sizeof(TPWSGlobalContext));
	if (pwsctx == slim_nil)
	{
		goto error_exit;
	}
	TPWSGlobalContext_Initialize(pwsctx, iself->browserLib->fBrowser);
#ifdef STB_EXT_OFFSCREEN
	TPWSGlobalContext_SetPWSInterface(pwsctx, pws_if, embed_if, (TPWSOffScreenInterface *)&cSlim_ExtPWSOffScreenInterface);
#else
	TPWSGlobalContext_SetPWSInterface(pwsctx, pws_if, embed_if, slim_nil);
#endif
	TPWSGlobalContext_BindInterface(pwsctx);
#ifdef STB_PATCHES_163
	iself->browserLib->fBrowser->fPlateGlobalContext = pwsctx;
#endif /* STB_PATCHES_163 */
	iself->browserLib->fBrowser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY]->fSetPaneScrollPosProc
												= EBL_setPaneScrollPosProc;

	iself->browserLib->fBrowser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY]->fShowPaneScrollProc
												= EBL_showPaneScrollProc;

	TPWSGlobalContext_TextControl_SetEnterProc(pwsctx, EBL_PLTextIMEEnterProc, (slim_opaque)self);
	TPWSGlobalContext_TextControl_SetLeaveProc(pwsctx, EBL_PLTextIMELeaveProc, (slim_opaque)self);

	TPWSGlobalContext_FileSelectControl_SetEnterProc(pwsctx, WindowCompo_FileSelectControl_EnterProc, slim_nil); 
	TPWSGlobalContext_FileSelectControl_SetLeaveProc(pwsctx, WindowCompo_FileSelectControl_LeaveProc, slim_nil);
	TPWSGlobalContext_FileSelectControl_SetQueryNameProc(pwsctx, WindowCompo_FileSelectControl_QueryDisplayNameProc, slim_nil);

	TWave_PWSInterface_callback(pwsctx, slim_nil);
#ifdef EBL_USE_SKINCONVERTER
	apply_skin = EBL_skinConverter_ApplyToPlate(iself->fSkinConverter, pwsctx);
#endif

#ifdef SLIM_CONFIG_USE_PLATE_DEFAULT_SKIN
	if (!apply_skin)
	{
		TPWSGlobalContext_SetDefaultSkin(pwsctx);
	}
#endif /* SLIM_CONFIG_USE_PLATE_DEFAULT_SKIN */

	TPWSPrefSet_Initialize(&prefset);
	TPWSPrefSet_SetFocusPaneOutline(&prefset, 2, SLIM_COLOR_RED, SLIM_STYLE_ENUM_SOLID);
	TPWSPrefSet_TextControl_SetLengthLimit(&prefset, -1);
	/*TPWSPrefSet_TextControl_SetCharsLimit(&prefset, iself->fTextBoxLimitLength);*/
	TPWSGlobalContext_SetPref(pwsctx, &prefset);
	TPWSPrefSet_Finalize(&prefset);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	TBrowserLib_SetUIEventHandler(iself->browserLib, handler);
#endif

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	init_vp = TBrowserLib_InitializePlateVP(iself->browserLib);
	if (!init_vp)
	{
		goto error_exit;
	}
	TBrowser_PlateVP_SetUseSoftCursor(iself->browserLib->fBrowser, slim_false);
#endif

	TWave_Event_Resume(&iself->fWave);
	TBrowserCompo_SetGlueApp(bc, self);
	TWnd_Show(bc);

	*out_frame = bc;
	slim_handle_unlock(self);
	return iself->browserLib;

error_exit:

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	if (init_vp)
	{
		TBrowserLib_FinalizePlateVP(iself->browserLib);
	}
#endif
#endif
#endif
	if(pwsctx)
	{
		slim_memory_free(pwsctx);
	}
	if (init_lib == SLIM_E_OK)
	{
		EBL_browserFinalize(self, iself->browserLib, slim_nil);
	}

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	
	if (handler)
	{
		EBL_deleteUIEventHandler(handler);
	}
#endif

	if(bc)
	{
		TWnd_Delete(bc);
	}
	if(iself->browserLib)
	{
		slim_memory_free(iself->browserLib);
	}
	if(iself->browserLib->fBrowser)
	{
		EBL_deleteBrowserProc(self, iself->browserLib->fBrowser);
	}

	return slim_nil;
}

void EBL_deleteBrowserLib(hEBL self)
{
	TBrowserCompo			bc;
	TWindowCompo			wc;
	TBrowserWindow			*bw;
	TPWSGlobalContext		*pwsctx;
	slim_int				num;
	sEBL				*iself = slim_handle_lock(self);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	TUIEventHandler			*handler = slim_nil;
#endif

	bc = iself->browserFrame;
	num = TBrowserCompo_WindowNum(bc);
	if(num > 0)
	{
		for(; num > 0;)
		{
			num--;
			wc = TBrowserCompo_NthWindow(bc,num);
			bw = TWindowCompo_BrowserWindow(wc);
			TBrowserLib_RemoveBrowserWindow(iself->browserLib, bw);
			TBrowserCompo_WindowDelete(bc, wc);
		}
	}
	TWnd_Delete(bc);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	TBrowserLib_FinalizePlateVP(iself->browserLib);
#endif
#endif

	pwsctx = iself->browserLib->fBrowser->fPlateGlobalContext;
	EBL_browserFinalize(self, iself->browserLib, iself->browserLib->fBrowser);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	handler = iself->fUIEventHandler;
	if (handler)
	{
		EBL_deleteUIEventHandler(handler);
	}
#endif

	EBL_deleteBrowserProc(self, iself->browserLib->fBrowser);
	TPWSGlobalContext_Finalize(pwsctx);

	if (iself->fWavePWSContext)
	{
		slim_memory_free(iself->fWavePWSContext);
	}

	slim_memory_free(pwsctx);
	slim_memory_free(iself->browserLib);

	slim_handle_unlock(self);
}

void EBL_DeleteUIEventHandler(TUIEventHandler *in_handler)
{
	TUIEventHandler_Finalize(in_handler);
	slim_memory_free(in_handler);
}

static TWindowCompoData *
WindowCompoData_New(void)
{
	TWindowCompoData *self;

	self = slim_memory_alloc(sizeof(TWindowCompoData));
	if (self == slim_nil) {
		return slim_nil;
	}

	slim_memset(self, 0, sizeof(TWindowCompoData));
	self->fHandleKeyProc = slim_nil;
	self->fFilterKeyProc = slim_nil;
	self->fHandleContextMenuProc = slim_nil;
	self->fNotifyUIGuidanceProc = slim_nil;
	self->fUIEventHandler = slim_nil;

	return self;
}

static void
TWindowCompoData_Delete(slim_opaque in_data)
{
	TWindowCompoData *self = (TWindowCompoData *)in_data;

	slim_memory_free(self);
}

/*****************************************************************************
 *	TBrowserCompo + TWindowCompo API
 *****************************************************************************/
TBrowserCompo
TWindowCompo_BrowserCompo(TWindowCompo self)
{
	TWnd wnd = TWnd_Parent(self);

	return wnd;
}

void
TWindowCompo_SetUserData(TWindowCompo self, slim_opaque in_data)
{
	TWnd_SetUserData((TWnd)self, in_data);
}

void
TWindowCompo_SetHandleKeyProc(TWindowCompo self, TWindowCompo_HandleKeyProc in_proc)
{
	TWindowCompoData *data;

	data = (TWindowCompoData *)TWindowCompo_AppData(self);
	data->fHandleKeyProc = in_proc;
}

void
TWindowCompo_SetFilterKeyProc(TWindowCompo self, TWindowCompo_FilterKeyProc in_proc)
{
	TWindowCompoData *data;

	data = (TWindowCompoData *)TWindowCompo_AppData(self);
	data->fFilterKeyProc = in_proc;
}

void
TWindowCompo_SetHandleContextMenuProc(TWindowCompo self, TWindowCompo_HandleContextMenuProc in_proc)
{
	TWindowCompoData *data;

	data = (TWindowCompoData *)TWindowCompo_AppData(self);
	data->fHandleContextMenuProc = in_proc;
}

void
TWindowCompo_SetNotifyUIGuidanceProc(TWindowCompo self, TWindowCompo_NotifyUIGuidanceProc in_proc)
{
	TWindowCompoData *data;

	data = (TWindowCompoData *)TWindowCompo_AppData(self);
	data->fNotifyUIGuidanceProc = in_proc;
}

slim_opaque
TWindowCompo_UserData(TWindowCompo self)
{
	return TWnd_UserData((TWnd)self);
}

void
TWindowCompo_SetVirtualCanvasSize(TWindowCompo self, slim_int in_width, slim_int in_height)
{
	TWnd wnd = (TWnd)self;
	slim_int w, h;

	if (in_width == EBL_WINDOWCOMPO_VIRTUAL_CANVAS_OFF ||
		in_height == EBL_WINDOWCOMPO_VIRTUAL_CANVAS_OFF)
	{
		w = h = WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF;
	}
	else
	{
		SLIM_ASSERT(in_width > 0);
		SLIM_ASSERT(in_height > 0);
		w = in_width;
		h = in_height;
	}
	TWindowCompo_SetVirtualDesktopMode(wnd, w, h);
	TBrowser_WindowRenovate(TWindowCompo_Browser(wnd), TWindowCompo_BrowserWindow(wnd), SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, SLIM_FLAG_NONE);
}

void
TWindowCompo_VirtualCanvasSize(TWindowCompo self, slim_int *out_width, slim_int *out_height)
{
	slim_int w, h;

	TWindowCompo_VirtualDesktopMode((TWnd)self, &w, &h);
	if (w == WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF || h == WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF) {
		*out_width = EBL_WINDOWCOMPO_VIRTUAL_CANVAS_OFF;
		*out_height = EBL_WINDOWCOMPO_VIRTUAL_CANVAS_OFF;
	} else {
		*out_width = w;
		*out_height = h;
	}
}

static void* TWindowCompo_GlueApp(TWindowCompo self)
{
	TBrowserCompo bc = TWindowCompo_BrowserCompo(self);
	return TBrowserCompo_GlueApp(bc);
}

slim_bool TWindowCompo_SetupData(TWindowCompo self)
{
	slim_bool ret = slim_false;
	TWindowCompoData *data;
	hEBL ebl;
	sEBL *iself = slim_nil;

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	TUIEventHandler *handler;
#endif

	data = WindowCompoData_New();
	if (data != slim_nil)
	{
		ret =  slim_true;
	
		ebl = (hEBL)TWindowCompo_GlueApp(self);
		if (ebl)
		{
			iself = slim_handle_lock(ebl);
			TWindowCompo_SetAppData(self, (slim_opaque)data, TWindowCompoData_Delete);

			/* TWindowCompo_SetKeyHandler(self, EBL_windowCompoKeyPressProc,
			EBL_windowCompoKeyReleaseProc, slim_nil); */

			TWindowCompo_SetWavePWSContext(self, iself->fWavePWSContext);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
			handler = iself->fUIEventHandler;
			if (handler)
			{
				data->fUIEventHandler = handler;
			}
#endif

			slim_handle_unlock(ebl);
		}
	}

	return ret;
}

TWindowCompo TAWSWindow_GetWindowCompo(TAWSWindow in_aws_window)
{
	return (TWindowCompo)(in_aws_window);
}

slim_int TBrowserCompo_Activate(TBrowserCompo self)
{
	slim_int	ret = SLIM_E_OK;

	if (self)
	{
		TWnd_Activate(self);
	}
	else
	{
		ret = SLIM_E_GENERIC;
	}
	return ret;
}

TWindowCompo TBrowserCompo_NewWindowX(TBrowserCompo self, slim_int *out_pos,
									  TWindowCompo in_inherit,
									  slim_bool in_is_viewer)
{
	TWindowCompo wc = slim_nil;

	if (in_is_viewer) {
#ifdef SLIM_CONFIG_USE_HBBTV
	       wc = TBrowserCompo_NewViewerWindowNthNoActivate(self, -1, in_inherit);
#else
		wc = TBrowserCompo_NewViewerWindowNth(self, -1, in_inherit);
#endif /*SLIM_CONFIG_USE_HBBTV*/
	} else {
#ifdef SLIM_CONFIG_USE_HBBTV
               wc = TBrowserCompo_NewWindowNthNoActivate(self, -1, in_inherit);
#else
		wc = TBrowserCompo_NewWindowNth(self, -1, in_inherit);
#endif
	}
	if(!wc){
		return slim_nil;
	}

	if (!TWindowCompo_SetupData(wc)) {
		TBrowserCompo_WindowDelete(self, wc);
		return slim_nil;
	}

	if (out_pos != slim_nil) {
		*out_pos = TBrowserCompo_WindowPos(self, wc);
	}
	return wc;
}

slim_int
TBrowserCompo_DeleteWindow(TBrowserCompo self, TWindowCompo in_window)
{
	if (TBrowserCompo_WindowDelete(self, in_window))
		return SLIM_E_OK;
	else
		return SLIM_E_GENERIC;
}

TWindowCompo
TBrowserCompo_NthWindow(TBrowserCompo self, slim_int in_nth)
{
	return TBrowserCompo_Nth((self), in_nth);
}

TWindowCompo
TBrowserCompo_ActiveWindow(TBrowserCompo self, slim_int *out_nth)
{
	TWindowCompo active_window = slim_nil;
	slim_int nth = TBrowserCompo_Active(self, &active_window);

	if (out_nth != slim_nil) {
		*out_nth = nth;
	}
	return active_window;
}

slim_int
TBrowserCompo_Reshape(TBrowserCompo self, TRect *in_r)
{
	if ((!self) || (!in_r))
		return SLIM_E_GENERIC;
	else
	{
		TWnd_Reshape(self, in_r);
		return SLIM_E_OK;
	}
}
