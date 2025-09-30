/*
	wave_cursor.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvpeer.h>

/* macro */

/* type */

/* variable */

/* function */
static slim_bool CursorStore_CursorData(TWave *in_wave, slim_int in_shape, slim_opaque *out_data);
static slim_bool CursorStore_Shape(TWave *in_wave, slim_int in_shape, TCursorShape *out_shape);

#define CursorShape_Initialize(list) 				(TSpecList_Initialize((list), sizeof(TCursorShape)))
#define CursorShape_Finalize(list)					(TSpecList_Finalize((list)))
#define CursorShape_IsEmpty(list)					(TSpecList_IsEmpty((list)))
#define CursorShape_Length(list)					(TSpecList_Length((list)))
#define CursorShape_Nth(list, n)					(TSpecList_Nth((list), (n)))
#define CursorShape_LockItem(list, pix)				((TCursorShape *)(TSpecList_LockItem((list), (pix))))
#define CursorShape_UnlockItem(list, pix)			(TSpecList_UnlockItem((list), (pix)))
#define CursorShape_LocateItem(list, pix)			((TCursorShape *)(TSpecList_LocateItem((list), (pix))))
#define CursorShape_UnlocateItem(list, pix)			(TSpecList_UnlocateItem((list), (pix)))
#define CursorShape_Prepend(list, item)				(TSpecList_Prepend((list), (item)))
#define CursorShape_InsertBefore(list, pix, item)	(TSpecList_InsertBefore((list), (pix), (item)))
#define CursorShape_Append(list, item)				(TSpecList_Append((list), (item)))
#define CursorShape_Remove(list, pix)				(TSpecList_Remove((list), (pix)))
#define CursorShape_BeginVisit(list, pix, visit)	(TSpecList_BeginVisit((list), (pix), (visit)))
#define CursorShape_EndVisit(list, visit)			(TSpecList_EndVisit((list), (visit)))
#define CursorShape_VisitAt(list, pix, visit)		((TCursorShape *)(TSpecList_VisitAt((list), (pix), (visit))))
#define CursorShape_VisitFirst(list, visit)			((TCursorShape *)(TSpecList_VisitFirst((list), (visit))))
#define CursorShape_VisitNext(list, visit)			((TCursorShape *)(TSpecList_VisitNext((list), (visit))))

slim_bool
TWave_Cursor_Initialize(TWave *in_wave)
{
	SLIM_ASSERT(in_wave != slim_nil);

	SLIM_ENTER(TWave_Cursor_Initialize);

	CursorShape_Initialize(&in_wave->fCursorShapes);
	in_wave->fCursorState.fMode = WAVE_CURSOR_MODE_NONE;
	in_wave->fCursorState.fFlag = 0;
	in_wave->fCursorState.fWidth = 0;
	in_wave->fCursorState.fHeight = 0;
	in_wave->fCursorState.fShowCount = 1;
	in_wave->fCursorState.fCurrentShape = -1;
	in_wave->fCursorState.fX = 0;
	in_wave->fCursorState.fY = 0;
	TWWWPixelMap_Initialize(&in_wave->fCursorBackPixels, &in_wave->fWWWPixelMapClassPool);
/*	TWWWPixelMap_SetType(&in_wave->fCursorBackPixels, SLIM_WWWPIXMAP_ARGB32); */
	in_wave->fCursorBackPixels.fWidth = -1;
	in_wave->fCursorDisplayed = slim_false;

	return slim_true;
}

void
TWave_Cursor_Finalize(TWave *in_wave)
{
	SLIM_ENTER(TWave_Cursor_Finalize);

	TWWWPixelMap_Finalize(&in_wave->fCursorBackPixels);
	CursorShape_Finalize(&in_wave->fCursorShapes);
}

void
TWave_Cursor_SetMode(TWave *in_wave, slim_int in_mode, slim_int in_flag, slim_int in_width, slim_int in_height)
{
	SLIM_ENTER(TWave_Cursor_SetMode);

	in_wave->fCursorState.fMode = in_mode;
	in_wave->fCursorState.fFlag = in_flag;
	in_wave->fCursorState.fWidth = in_width;
	in_wave->fCursorState.fHeight = in_height;
}

void
TWave_Cursor_SetPos(TWave *in_wave, slim_int in_x, slim_int in_y)
{
	TWnd desktop;
	TScreen *screen;

	SLIM_ENTER(TWave_Cursor_SetPos);

	/* in_x and in_y are screen coord */
	if (in_wave->fCursorState.fX == in_x && in_wave->fCursorState.fY == in_y)
		return;

	screen = TWave_Screen_GetPrimaryScreen(in_wave);
	desktop = TScreen_DesktopWnd(screen);

	switch (in_wave->fCursorState.fMode) {
	case WAVE_CURSOR_MODE_NONE:
		/* nop */
		break;
	case WAVE_CURSOR_MODE_SYSTEM:
		(*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_SETCURSORPOS))(TScreen_Context(screen), in_x, in_y);
		break;
	case WAVE_CURSOR_MODE_WAVE:
		if (in_wave->fCursorState.fShowCount > 0 && in_wave->fCursorShape.fPixelMap) {
			TRect r0, r1;
			TGraphics g;

			r0.fX = in_wave->fCursorState.fX;
			r0.fY = in_wave->fCursorState.fY;
			r0.fWidth = in_wave->fCursorState.fWidth;
			r0.fHeight = in_wave->fCursorState.fHeight;
			TRect_Offset(&r0, -in_wave->fCursorShape.fHotspotX, -in_wave->fCursorShape.fHotspotY);

			/* r0 is screen coord. now convert it to desktop coord. */
			TRect_Offset(&r0, screen->fClipRect.fX, screen->fClipRect.fY);

			TWnd_FrameRectX(desktop, &r1, desktop);
			if (TRect_IntersectRect(&r0, &r1, &r1)) {
				TRect_SetRect(&r0, &r1);
				TRect_Offset0(&r0);
				if (r0.fWidth != in_wave->fCursorState.fWidth)
					r0.fX = in_wave->fCursorState.fWidth - r0.fWidth;
				if (r0.fHeight != in_wave->fCursorState.fHeight)
					r0.fY = in_wave->fCursorState.fHeight - r0.fHeight;
				TScreen_CreateGraphics(screen, &g);
				if (in_wave->fCursorDisplayed) {
					in_wave->fCursorDisplayed = slim_false;
					TGraphics_BitBlt(&g, &r1, &in_wave->fCursorBackPixels, &r0);
				}
				TScreen_DisposeGraphics(screen, &g);
				in_wave->fCursorState.fX = in_x;
				in_wave->fCursorState.fY = in_y;
				TWave_Cursor_DrawCursor(in_wave);
				TScreen_Refresh(screen);
			} else {
				in_wave->fCursorDisplayed = slim_false;
			}
		}
		break;
	}
	in_wave->fCursorState.fX = in_x;
	in_wave->fCursorState.fY = in_y;
}

void
TWave_Cursor_DrawCursor(TWave *in_wave)
{
	SLIM_ENTER(TWave_Cursor_DrawCursor);

	if (!in_wave->fCursorDisplayed && in_wave->fCursorState.fShowCount > 0 && in_wave->fCursorShape.fPixelMap) {
		TRect r0, r1, r2;
		TGraphics g;
		TWnd desktop;
		TScreen *screen;

		screen = TWave_Screen_GetPrimaryScreen(in_wave);
		desktop = TScreen_DesktopWnd(screen);

		r0.fX = in_wave->fCursorState.fX;
		r0.fY = in_wave->fCursorState.fY;
		r0.fWidth = in_wave->fCursorState.fWidth;
		r0.fHeight = in_wave->fCursorState.fHeight;
		TRect_Offset(&r0, -in_wave->fCursorShape.fHotspotX, -in_wave->fCursorShape.fHotspotY);

		/* r0 is screen coord. now convert it to desktop coord. */
		TRect_Offset(&r0, screen->fClipRect.fX, screen->fClipRect.fY);

		/* clip by desktop window */
		TWnd_FrameRectX(desktop, &r1, desktop);
		if (TRect_IntersectRect(&r0, &r1, &r1)) {
			TRect_SetRect(&r2, &r1);
			TRect_Offset0(&r2);
			if (r2.fWidth != in_wave->fCursorState.fWidth)
				r2.fX = in_wave->fCursorState.fWidth - r2.fWidth;
			if (r2.fHeight != in_wave->fCursorState.fHeight)
				r2.fY = in_wave->fCursorState.fHeight - r2.fHeight;
			TRect_SetXYWH(&r0, r1.fX - r0.fX, r1.fY - r0.fY, r1.fWidth, r1.fHeight);

			/* draw */
			TScreen_CreateGraphics(screen, &g);

			/* save background */
			if (!in_wave->fCursorDisplayed) {
				TGraphics_GetPixels(&g, &in_wave->fCursorBackPixels, &r2, &r1);
				in_wave->fCursorDisplayed = slim_true;
			}
			/* draw cursor */
			TGraphics_BitBlt(&g, &r1, in_wave->fCursorShape.fPixelMap, &r0);

			TScreen_DisposeGraphics(screen, &g);
		}
	}
}

void
TWave_Cursor_DrawBackground(TWave *in_wave)
{
	SLIM_ENTER(TWave_Cursor_DrawBackground);

	if (in_wave->fCursorState.fMode != WAVE_CURSOR_MODE_WAVE)
		return;
	if (in_wave->fCursorState.fShowCount > 0 && in_wave->fCursorShape.fPixelMap) {
		TRect r0, r1;
		TGraphics g;
		TWnd desktop;
		TScreen *screen;

		screen = TWave_Screen_GetPrimaryScreen(in_wave);
		desktop = TScreen_DesktopWnd(screen);

		r0.fX = in_wave->fCursorState.fX;
		r0.fY = in_wave->fCursorState.fY;
		r0.fWidth = in_wave->fCursorState.fWidth;
		r0.fHeight = in_wave->fCursorState.fHeight;
		TRect_Offset(&r0, -in_wave->fCursorShape.fHotspotX, -in_wave->fCursorShape.fHotspotY);

		/* r0 is screen coord. now convert it to desktop coord. */
		TRect_Offset(&r0, screen->fClipRect.fX, screen->fClipRect.fY);

		TWnd_FrameRectX(desktop, &r1, desktop);
		if (TRect_IntersectRect(&r0, &r1, &r1)) {
			TRect_SetRect(&r0, &r1);
			TRect_Offset0(&r0);
			if (r0.fWidth != in_wave->fCursorState.fWidth)
				r0.fX = in_wave->fCursorState.fWidth - r0.fWidth;
			if (r0.fHeight != in_wave->fCursorState.fHeight)
				r0.fY = in_wave->fCursorState.fHeight - r0.fHeight;
			TScreen_CreateGraphics(screen, &g);
			if (in_wave->fCursorDisplayed)
				TGraphics_BitBlt(&g, &r1, &in_wave->fCursorBackPixels, &r0);
			TScreen_DisposeGraphics(screen, &g);
		}
		in_wave->fCursorDisplayed = slim_false;
	}
}

void
TWave_Cursor_Show(TWave *in_wave, slim_bool in_show)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWnd desktop;
#endif
	TScreen *screen;

	SLIM_ENTER(TWave_Cursor_Show);

	screen = TWave_Screen_GetPrimaryScreen(in_wave);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	desktop = TScreen_DesktopWnd(screen);
#else
	TScreen_DesktopWnd(screen);
#endif
	if (in_show) {
		if (in_wave->fCursorState.fShowCount++ == 0) {
			switch (in_wave->fCursorState.fMode) {
			case WAVE_CURSOR_MODE_NONE:
				/* nop */
				break;
			case WAVE_CURSOR_MODE_WAVE:
				TWave_Cursor_DrawCursor(in_wave);
				TScreen_Refresh(screen);
				break;
			case WAVE_CURSOR_MODE_SYSTEM:
				(*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_SHOWCURSOR))(TScreen_Context(screen), slim_true);
				break;
			}
		}
	} else {
		if (--in_wave->fCursorState.fShowCount == 0) {
			switch (in_wave->fCursorState.fMode) {
			case WAVE_CURSOR_MODE_NONE:
				/* nop */
				break;
			case WAVE_CURSOR_MODE_WAVE:
				in_wave->fCursorState.fShowCount = 1;
				TWave_Cursor_DrawBackground(in_wave);
				in_wave->fCursorState.fShowCount = 0;
				TScreen_Refresh(screen);
				break;
			case WAVE_CURSOR_MODE_SYSTEM:
				(*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_SHOWCURSOR))(TScreen_Context(screen), slim_true);
				break;
			}
		}
	}
}

slim_bool
TWave_Cursor_SetShape(TWave *in_wave, slim_int in_shape)
{
	SLIM_ENTER(TWave_Cursor_SetShape);

	if (in_wave->fCursorState.fCurrentShape != in_shape) {
		TWnd desktop;
		TScreen *screen;
		slim_opaque cobj;

		screen = TWave_Screen_GetPrimaryScreen(in_wave);
		desktop = TScreen_DesktopWnd(screen);

		in_wave->fCursorState.fCurrentShape = in_shape;
		if (CursorStore_CursorData(in_wave, in_shape, &cobj)) {
			switch (in_wave->fCursorState.fMode) {
			case WAVE_CURSOR_MODE_NONE:
				/* nop */
				break;
			case WAVE_CURSOR_MODE_WAVE:
				if (in_wave->fCursorState.fShowCount > 0) {
					TRect r0, r1;
					TGraphics g;

					r0.fX = in_wave->fCursorState.fX;
					r0.fY = in_wave->fCursorState.fY;
					r0.fWidth = in_wave->fCursorState.fWidth;
					r0.fHeight = in_wave->fCursorState.fHeight;
					TRect_Offset(&r0, -in_wave->fCursorShape.fHotspotX, -in_wave->fCursorShape.fHotspotY);

					/* r0 is screen coord. now convert it to desktop coord. */
					TRect_Offset(&r0, screen->fClipRect.fX, screen->fClipRect.fY);
					TWnd_FrameRectX(desktop, &r1, desktop);
					if (TRect_IntersectRect(&r0, &r1, &r1)) {
						if (in_wave->fCursorShape.fPixelMap
							&& in_wave->fCursorBackPixels.fWidth == in_wave->fCursorShape.fPixelMap->fWidth
							&& in_wave->fCursorBackPixels.fHeight == in_wave->fCursorShape.fPixelMap->fHeight) {
							TRect_SetRect(&r0, &r1);
							TRect_Offset0(&r0);
							if (r0.fWidth != in_wave->fCursorState.fWidth)
								r0.fX = in_wave->fCursorState.fWidth - r0.fWidth;
							if (r0.fHeight != in_wave->fCursorState.fHeight)
								r0.fY = in_wave->fCursorState.fHeight - r0.fHeight;
							TScreen_CreateGraphics(screen, &g);
							if (in_wave->fCursorDisplayed) {
								in_wave->fCursorDisplayed = slim_false;
								TGraphics_BitBlt(&g, &r1, &in_wave->fCursorBackPixels, &r0);
							}
							TScreen_DisposeGraphics(screen, &g);
							CursorStore_Shape(in_wave, in_shape, &in_wave->fCursorShape);
							TWave_Cursor_DrawCursor(in_wave);
							TScreen_Refresh(screen);
						} else {
							CursorStore_Shape(in_wave, in_shape, &in_wave->fCursorShape);
						}
					}
				}
				CursorStore_Shape(in_wave, in_shape, &in_wave->fCursorShape);
				/* prepair for backing store */
				if (in_wave->fCursorBackPixels.fWidth != in_wave->fCursorShape.fPixelMap->fWidth
					|| in_wave->fCursorBackPixels.fHeight != in_wave->fCursorShape.fPixelMap->fHeight) {
					TWWWPixelMap_Finalize(&in_wave->fCursorBackPixels);
					TWWWPixelMap_Initialize(&in_wave->fCursorBackPixels, &in_wave->fWWWPixelMapClassPool);
					TWWWPixelMap_SetType(&in_wave->fCursorBackPixels, TScreen_PixelMapType(screen));
					TWWWPixelMap_SetSize(&in_wave->fCursorBackPixels, in_wave->fCursorShape.fPixelMap->fWidth, in_wave->fCursorShape.fPixelMap->fHeight);
					TWWWPixelMap_AllocPixels(&in_wave->fCursorBackPixels);
					in_wave->fCursorState.fWidth = in_wave->fCursorShape.fPixelMap->fWidth;
					in_wave->fCursorState.fHeight = in_wave->fCursorShape.fPixelMap->fHeight;
				}
				break;
			case WAVE_CURSOR_MODE_SYSTEM:
				(*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_SETCURSORSHAPE))(TScreen_Context(screen), cobj);
				break;
			}
			return slim_true;
		}
	}
	return slim_false;
}

slim_bool
TWave_Cursor_RegisterShape(TWave *in_wave, slim_int in_shape, slim_int in_hotspot_x, slim_int in_hotspot_y, slim_int in_flag, TWWWPixelMap *in_pixmap)
{
	TCursorShape shape;
	slim_bool ret;
	TScreen *screen;

	shape.fShape = in_shape;
	shape.fHotspotX = in_hotspot_x;
	shape.fHotspotY = in_hotspot_y;
	shape.fPixelMap = in_pixmap;

	screen = TWave_Screen_GetPrimaryScreen(in_wave);

	ret = slim_false;
	switch (in_wave->fCursorState.fMode) {
	case WAVE_CURSOR_MODE_NONE:
		CursorShape_Append(&in_wave->fCursorShapes, &shape);
		ret = slim_true;
		break;
	case WAVE_CURSOR_MODE_WAVE:
		CursorShape_Append(&in_wave->fCursorShapes, &shape);
		ret = slim_true;
		break;
	case WAVE_CURSOR_MODE_SYSTEM:
		if (in_pixmap) {
			TWWWPixelMap *pixmap, tmp;
			void *bitmap, *mask;
			slim_int width, height;

			width = screen->fCursorWidth;
			height = screen->fCursorHeight;
			if (width == in_pixmap->fWidth && height == in_pixmap->fHeight) {
				pixmap = in_pixmap;
			} else {
				TWWWPixelMap_Initialize(&tmp, &in_wave->fWWWPixelMapClassPool);
				TWWWPixelMap_SetType(&tmp, in_pixmap->fPixelMapType);
				TWWWPixelMap_SetSize(&tmp, width, height);
				if (TWWWPixelMap_AllocPixels(&tmp)) {
					TRect r;

					TRect_SetXYWH(&r, 0, 0, width, height);
					TWWWPixelMap_FillRect(&tmp, &r, SLIM_COLOR_TRANSPARENT);
					if (width >= in_pixmap->fWidth && height >= in_pixmap->fHeight) {
						TRect_SetXYWH(&r, 0, 0, in_pixmap->fWidth, in_pixmap->fHeight);
						TWWWPixelMap_BitBltToSameType(in_pixmap, 0, 0, &tmp, &r);
					} else {
						in_pixmap->fValidLines = in_pixmap->fHeight;	/* Ugh! */
						TWWWPixelMap_StretchBltToSameType(in_pixmap, &tmp, &r, &r);
					}
					pixmap = &tmp;
				} else {
					TWWWPixelMap_Finalize(&tmp);
					pixmap = slim_nil;
				}
			}
			if (pixmap) {
				bitmap = TWWWPixelMap_LockPixel(pixmap, &mask, slim_nil);
				shape.fData = (*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_CREATECURSORSHAPE))(TScreen_Context(screen), bitmap, mask, width, height, in_hotspot_x, in_hotspot_y);
				TWWWPixelMap_UnlockPixel(pixmap);
				if (pixmap != in_pixmap)
					TWWWPixelMap_Finalize(&tmp);
			} else {
				shape.fData = (*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_CREATECURSORSHAPE))(TScreen_Context(screen), slim_nil, slim_nil, 0, 0, 0, 0);
			}
		} else {
			shape.fData = (*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_CREATECURSORSHAPE))(TScreen_Context(screen), slim_nil, slim_nil, 0, 0, 0, 0);
		}
		CursorShape_Append(&in_wave->fCursorShapes, &shape);
		ret = slim_true;
		break;
	}
	return ret;
}

slim_bool
TWave_Cursor_UnregisterShape(TWave *in_wave, slim_int in_shape)
{
	TCursorShapeVisit visit;
	TCursorShape *shape;
	slim_bool ret;
	slim_pix pix;

	pix = slim_pix_nil;
	ret = slim_false;
	if (CursorShape_BeginVisit(&in_wave->fCursorShapes, slim_pix_nil, &visit)) {
		shape = CursorShape_VisitFirst(&in_wave->fCursorShapes, &visit);
		while (shape != slim_nil) {
			if (shape->fShape == in_shape) {
				pix = visit.fIndex;
				break;
			}
			shape = CursorShape_VisitNext(&in_wave->fCursorShapes, &visit);
		}
		CursorShape_EndVisit(&in_wave->fCursorShapes, &visit);
	}

	if (pix) {
		CursorShape_Remove(&in_wave->fCursorShapes, pix);
		ret = slim_true;
	}
	return ret;
}

static slim_bool
CursorStore_CursorData(TWave *in_wave, slim_int in_shape, slim_opaque *out_data)
{
	TCursorShapeVisit visit;
	TCursorShape *shape;
	slim_bool ret;

	ret = slim_false;
	if (CursorShape_BeginVisit(&in_wave->fCursorShapes, slim_pix_nil, &visit)) {
		shape = CursorShape_VisitFirst(&in_wave->fCursorShapes, &visit);
		while (shape != slim_nil) {
			if (shape->fShape == in_shape) {
				*out_data = shape->fData;
				ret = slim_true;
				break;
			}
			shape = CursorShape_VisitNext(&in_wave->fCursorShapes, &visit);
		}
		CursorShape_EndVisit(&in_wave->fCursorShapes, &visit);
	}
	return ret;
}

static slim_bool
CursorStore_Shape(TWave *in_wave, slim_int in_shape, TCursorShape *out_shape)
{
	TCursorShapeVisit visit;
	TCursorShape *shape;
	slim_bool ret;

	ret = slim_false;
	if (CursorShape_BeginVisit(&in_wave->fCursorShapes, slim_pix_nil, &visit)) {
		shape = CursorShape_VisitFirst(&in_wave->fCursorShapes, &visit);
		while (shape != slim_nil) {
			if (shape->fShape == in_shape) {
				slim_memcpy(out_shape, shape, sizeof (*out_shape));
				ret = slim_true;
				break;
			}
			shape = CursorShape_VisitNext(&in_wave->fCursorShapes, &visit);
		}
		CursorShape_EndVisit(&in_wave->fCursorShapes, &visit);
	}
	return ret;
}
