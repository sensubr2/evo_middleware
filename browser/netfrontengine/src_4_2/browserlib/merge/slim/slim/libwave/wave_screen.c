/*
	wave_screen.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvpeer.h>

/* types */

/* variable */

/* macros */

#define TScreenArray_Initialize(self) (TOpaqueArray_Initialize((self)))
#define TScreenArray_Finalize(self) (TOpaqueArray_Finalize((self)))
#define TScreenArray_Length(self) (TOpaqueArray_Length((self)))
#define TScreenArray_Append(self,item) (TOpaqueArray_Append((self),(slim_opaque)(item)))
#define TScreenArray_RemoveLast(self) (TOpaqueArray_RemoveLast((self)))
#define TScreenArray_GetItem(self,index) ((void *)TOpaqueArray_GetItem((self),(index)))
#define TScreenArray_SetItem(self,index,item) (TOpaqueArray_SetItem((self),(index),(slim_opaque)(item)))

/* Offscreen Dirty Area management.
 *
 * The block at where the change has happen is marked as DIRTY.
 * Offscreen is divied to 32x32-sized block.
 */
#define MARK_DIRTY 1
#define	MARK_CLEAN 0
#define	DIRTY_BLOCK_SIZE 64

/* mark rectangle as dirty. */
static void
TScreen_MarkDirtyRect(TScreen *self, TRect *in_r)
{
	slim_char *dirty;
	slim_int *fast_mark, w, h, x, y, rowBytes;

	fast_mark = self->fDirty;
	if (fast_mark) {
		dirty = (slim_char *)(fast_mark + 1);

		rowBytes = (self->fClipRect.fWidth + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE;
		x = in_r->fX;
		y = in_r->fY;
		SLIM_ASSERT((0 <= x && x < self->fClipRect.fWidth));
		SLIM_ASSERT((0 <= y && y < self->fClipRect.fHeight));
		w = (x + in_r->fWidth + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE - x / DIRTY_BLOCK_SIZE;
		h = (y + in_r->fHeight + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE - y / DIRTY_BLOCK_SIZE;
		dirty += x / DIRTY_BLOCK_SIZE + y / DIRTY_BLOCK_SIZE * rowBytes;
		for (y = 0; y < h; y++) {
			slim_memset(dirty, MARK_DIRTY, w);
			dirty += rowBytes;
		}
		*fast_mark = MARK_DIRTY;
	} else if (TScreen_ScreenProc(self, WAVE_SCREEN_PROC_INVALRECT)) {
		slim_int n;
		TRect rr[4], *rp;
		TRegionVisit visit;

		if (self->fMaskRegion && !TRegion_IsEmpty(self->fMaskRegion)) {
			if (TRegion_BeginVisit(self->fMaskRegion, &visit)) {
				rp = TRegion_VisitFirst(self->fMaskRegion, &visit);
				while (rp != slim_nil) {
					n = TRect_SubRect(in_r, rp, rr);
					while (n-- > 0)
						(*TScreen_ScreenProc(self, WAVE_SCREEN_PROC_INVALRECT))(TScreen_Context(self), &rr[n]);
					rp = TRegion_VisitNext(self->fMaskRegion, &visit);
				}
				TRegion_EndVisit(self->fMaskRegion, &visit);
			}
		} else {
			(*TScreen_ScreenProc(self, WAVE_SCREEN_PROC_INVALRECT))(TScreen_Context(self), in_r);
		}
	}
}

#define TScreen_HasDirty(self)	(((self)->fDirty) != slim_nil)

/* fast dirty checking */
#define TScreen_IsDirty(self)	((*(self)->fDirty == MARK_DIRTY) ? slim_true : slim_false)

/* retrive dirty rectangle if there.
 * return slim_true if rectangle has retrived.
 * return slim_false if there are not dirty area
 */
static slim_bool
TScreen_FlushDirty(TScreen *self, TRect *out_r)
{
	slim_char *dirty;
	slim_int *fast_mark, x, y, rowBytes;
	TRect r;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&r, 0, sizeof(TRect));
#endif

	fast_mark = (slim_int *)self->fDirty;
	if (fast_mark == slim_nil)
		return slim_false;

	dirty = (slim_char *)(fast_mark + 1);

	r.fX = r.fY = -1;
	rowBytes = (self->fClipRect.fWidth + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE;
	for (y = 0; y < (self->fClipRect.fHeight + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE; y++) {
		for (x = 0; x < rowBytes; x++) {
			if (r.fX < 0) {
				if (*dirty == MARK_DIRTY) {
					r.fX = x;
					r.fY = y;
					r.fWidth = r.fHeight = 1;
				}
				*dirty++ = MARK_CLEAN;
			} else {
				if (*dirty == MARK_DIRTY) {
					r.fWidth++;
					*dirty++ = MARK_CLEAN;
				} else {
					*dirty++ = MARK_CLEAN;
					break;
				}
			}
		}
		if (r.fX >= 0) {
			/* Return as large rectangle as possible */
			dirty = (slim_char *)(fast_mark + 1);
			dirty += (y + 1) * rowBytes;
			for (y++; y < (self->fClipRect.fHeight + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE; y++) {
				for (x = r.fX; x < r.fX + r.fWidth; x++)
					if (dirty[x] == MARK_CLEAN)
						goto loop_end;
				r.fHeight++;
				slim_memset(&dirty[r.fX], MARK_CLEAN, r.fWidth);
				dirty += rowBytes;
			}

			break;
		}
	}
loop_end:
	if (r.fX >= 0) {
		r.fX *= DIRTY_BLOCK_SIZE;
		r.fY *= DIRTY_BLOCK_SIZE;
		r.fWidth *= DIRTY_BLOCK_SIZE;
		r.fHeight *= DIRTY_BLOCK_SIZE;
		TRect_SetRect(out_r, &r);
		TRect_SetRect(&r, &self->fClipRect);
		TRect_Offset0(&r);
		TRect_IntersectRect(&r, out_r, out_r);
		return slim_true;
	}
	*fast_mark = MARK_CLEAN;
	return slim_false;
}

static void
TScreen_ClearDirty(TScreen *self)
{
	slim_char *buf = (slim_char *)self->fDirty;
	if (buf) {
		slim_int w, h, size;

		w = (self->fClipRect.fWidth + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE;
		h = (self->fClipRect.fHeight + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE;
		size = w * h + sizeof(slim_int);
		slim_memset(buf, MARK_CLEAN, size);
	}
}

static slim_bool
TScreen_AllocDirty(TScreen *self, TRect *in_rect)
{
	slim_int w, h, size;
	slim_char *buf;
	slim_bool ret = slim_false;

	w = (in_rect->fWidth + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE;
	h = (in_rect->fHeight + DIRTY_BLOCK_SIZE - 1) / DIRTY_BLOCK_SIZE;
	size = w * h + sizeof(slim_int);
	
	buf = (slim_char *)slim_memory_alloc(size);
	if (buf) {
		slim_memset(buf, MARK_CLEAN, size);
		self->fDirty = (slim_int *)buf;
		ret = slim_true;
	}
	return ret;
}

/* screen proc */

static void
screen_proc_lock_screen(TScreenContext in_context, slim_int in_hint)
{
}

static void
screen_proc_unlock_screen(TScreenContext in_context, slim_int in_hint)
{
	TScreen *self = (TScreen *)in_context;

	if (self->fLockCount == 0 &&
			(in_hint == WAVE_LOCK_SCREEN_PAINT || in_hint == WAVE_LOCK_SCREEN_UPDATE || in_hint == WAVE_LOCK_SCREEN_PROGRESS))
		(*TScreen_ScreenProc(self, WAVE_SCREEN_PROC_REFRESH))(in_context);
}

#ifdef STB_PATCHES_137 
extern slim_bool scroll;
#endif /*STB_PATCHES_137*/
static void
screen_proc_refresh_screen(TScreenContext in_context)
{
	slim_int n;
	TRect r, rr[4], *rp;
	TRegionVisit visit;
	TScreen *self = (TScreen *)in_context;
	slim_bool use_dirty = TScreen_HasDirty(self);

	if (!use_dirty || TScreen_IsDirty(self)) {
		slim_int width, height;
		void *bitmap, *mask;
		TScreenContext context = TScreen_Context(self);
		TWWWPixelMap *pixmap = (TWWWPixelMap *)TScreen_PixelMap(self);

		if (pixmap == slim_nil)
			return;

		width = pixmap->fWidth;
		height = pixmap->fHeight;
		bitmap = TWWWPixelMap_LockPixel(pixmap, &mask, slim_nil);
		if (TWWWPixelMap_IsAllOpaque(pixmap)) {
			mask = slim_nil;
		} else if (mask == slim_nil) {
			mask = pixmap;
		}
		SLIM_LOG_FUNCENTER(WAVE, LockScreen, context, (""));
		waveLockScreenPeer(context, WAVE_LOCK_SCREEN_PAINT);
		SLIM_LOG_FUNCEXIT((""));
		if (use_dirty) {
			if (self->fMaskRegion && !TRegion_IsEmpty(self->fMaskRegion)) {
				if (TRegion_Length(self->fMaskRegion) < 2) {
					while (TScreen_FlushDirty(self, &r)) {
						if (TRegion_BeginVisit(self->fMaskRegion, &visit)) {
							rp = TRegion_VisitFirst(self->fMaskRegion, &visit);
							while (rp != slim_nil) {
								n = TRect_SubRect(&r, rp, rr);
								while (n-- > 0) {
									SLIM_LOG_FUNCENTER(WAVE, BitBlt, context, ("width=%d height=%d", width, height));
									waveBitBltPeer(context, rr[n].fX + self->fGeometry.fX, rr[n].fY + self->fGeometry.fY, bitmap, mask, width, height, &rr[n]);
									SLIM_LOG_FUNCEXIT((""));
								}
								rp = TRegion_VisitNext(self->fMaskRegion, &visit);
							}
							TRegion_EndVisit(self->fMaskRegion, &visit);
						}
					}
				} else {
					TRegion drgn;
					slim_bool ok;

					drgn = Region_New();
					if (drgn) {
						while (TScreen_FlushDirty(self, &r)) {
							ok = TRegion_AddRect(drgn, &r);
							if (!ok)
								break;
						}
						if (ok && TRegion_BeginVisit(self->fMaskRegion, &visit)) {
							rp = TRegion_VisitFirst(self->fMaskRegion, &visit);
							while (rp != slim_nil) {
								ok = TRegion_SubRect(drgn, rp);
								if (!ok)
									break;
								rp = TRegion_VisitNext(self->fMaskRegion, &visit);
							}
							TRegion_EndVisit(self->fMaskRegion, &visit);
						}
						if (ok && TRegion_BeginVisit(drgn, &visit)) {
							rp = TRegion_VisitFirst(drgn, &visit);
							while (rp != slim_nil) {
								SLIM_LOG_FUNCENTER(WAVE, BitBlt, context, ("width=%d height=%d", width, height));
								waveBitBltPeer(context, rp->fX + self->fGeometry.fX, rp->fY + self->fGeometry.fY, bitmap, mask, width, height, rp);
								SLIM_LOG_FUNCEXIT((""));
								rp = TRegion_VisitNext(drgn, &visit);
							}
							TRegion_EndVisit(drgn, &visit);
						}
						TRegion_Delete(drgn);
					}
				}
			} else {
				while (TScreen_FlushDirty(self, &r)) {
					SLIM_LOG_FUNCENTER(WAVE, BitBlt, context, ("width=%d height=%d", width, height));
					waveBitBltPeer(context, r.fX + self->fGeometry.fX, r.fY + self->fGeometry.fY, bitmap, mask, width, height, &r);
					SLIM_LOG_FUNCEXIT((""));
				}
			}
		} else if (TScreen_ScreenProc(self, WAVE_SCREEN_PROC_INVALRECT) == slim_nil) {
			TRect_SetRect(&r, &self->fClipRect);
			TRect_Offset0(&r);
			if (self->fMaskRegion && !TRegion_IsEmpty(self->fMaskRegion)) {
				if (TRegion_BeginVisit(self->fMaskRegion, &visit)) {
					rp = TRegion_VisitFirst(self->fMaskRegion, &visit);
					while (rp != slim_nil) {
						n = TRect_SubRect(&r, rp, rr);
						while (n-- > 0) {
							SLIM_LOG_FUNCENTER(WAVE, BitBlt, context, ("width=%d height=%d", width, height));
							waveBitBltPeer(context, rr[n].fX, rr[n].fY, bitmap, mask, width, height, &rr[n]);
							SLIM_LOG_FUNCEXIT((""));
						}
						rp = TRegion_VisitNext(self->fMaskRegion, &visit);
					}
					TRegion_EndVisit(self->fMaskRegion, &visit);
				}
			} else {
				SLIM_LOG_FUNCENTER(WAVE, BitBlt, context, ("width=%d height=%d", width, height));
				waveBitBltPeer(context, r.fX, r.fY, bitmap, mask, width, height, &r);
				SLIM_LOG_FUNCEXIT((""));
			}
		}
		SLIM_LOG_FUNCENTER(WAVE, UnlockScreen, context, (""));
#ifdef STB_PATCHES_137 
		if(scroll)
#endif /*STB_PATCHES_137*/
		waveUnlockScreenPeer(context, WAVE_LOCK_SCREEN_PAINT);
		SLIM_LOG_FUNCEXIT((""));
		TWWWPixelMap_UnlockPixel(pixmap);
	}
}

static void
screen_proc_draw_text(TScreenContext in_context, slim_int in_x, slim_int in_y, slim_char *in_text, slim_int in_len, TColor in_color, slim_int in_font, TRect *in_clip)
{
	void *bitmap;
	slim_int rowbytes;
	TScreen *self = (TScreen *)in_context;
	TWWWPixelMap *pixmap = TScreen_PixelMap(self);

	if (pixmap == slim_nil)
		return;
	rowbytes = pixmap->fRowBytes;
	bitmap = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
	SLIM_LOG_FUNCENTER(WAVE, ScreenProc, self, ("DrawScreenText len=%d %c", in_len, *in_text));
	(*TScreen_ScreenProc(self, WAVE_SCREEN_PROC_DRAWSCREENTEXT))(TScreen_Context(self), bitmap, rowbytes,
		in_x, in_y, in_text, in_len, in_color, in_font, in_clip);
	SLIM_LOG_FUNCEXIT((""));
	TWWWPixelMap_UnlockPixel(pixmap);
	TScreen_MarkDirtyRect(self, in_clip);
}

static void
screen_proc_get_pixels(TScreenContext in_context, slim_int in_src_x, slim_int in_src_y, void *out_bitmap, slim_int in_rowbytes, TRect *in_rect)
{
	TScreen *self = (TScreen *)in_context;
	TWWWPixelMap *pixmap = TScreen_PixelMap(self);

	if (pixmap == slim_nil)
		return;
	/* Ugh!: out_bitmap is TWWWPixelMap */
	TWWWPixelMap_BitBltToSameType(pixmap, in_src_x, in_src_y, (TWWWPixelMap *)out_bitmap, in_rect);
}

static void
screen_proc_fill_rect(TScreenContext in_context, TRect *in_rect, TColor in_color)
{
	TScreen *self = (TScreen *)in_context;
	TWWWPixelMap *pixmap = TScreen_PixelMap(self);

	if (pixmap == slim_nil)
		return;
	if (TScreen_ScreenProc(self, WAVE_SCREEN_PROC_REDUCECOLOR)) {
		in_color = (*TScreen_ScreenProc(self, WAVE_SCREEN_PROC_REDUCECOLOR))(TScreen_Context(self), in_color);
	}
	TWWWPixelMap_FillRect(pixmap, in_rect, in_color);
	TScreen_MarkDirtyRect(self, in_rect);
}

static void
screen_proc_copy_area(TScreenContext in_context, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	TRect r;
	TScreen *self = (TScreen *)in_context;
	TWWWPixelMap *pixmap = TScreen_PixelMap(self);

	if (pixmap == slim_nil)
		return;
	TRect_SetRect(&r, in_rect);
	if (in_dx < 0)
		r.fX -= in_dx;
	if (in_dy < 0)
		r.fY -= in_dy;
	r.fWidth -= in_dx > 0 ? in_dx : -in_dx;
	r.fHeight -= in_dy > 0 ? in_dy : -in_dy;
	TWWWPixelMap_CopyArea(pixmap, &r, in_dx, in_dy);
	TScreen_MarkDirtyRect(self, in_rect);
}

static void
screen_proc_bitblt(TScreenContext in_context, slim_int in_src_x, slim_int in_src_y, void *in_bitmap, void *mask, slim_int in_bitmapwidth, slim_int in_bitmapheight, TRect *in_rect)
{
	TScreen *self = (TScreen *)in_context;
	TWWWPixelMap *pixmap = TScreen_PixelMap(self);

	if (pixmap == slim_nil)
		return;
	TWWWPixelMap_BitBltToSameType(in_bitmap, in_src_x, in_src_y, pixmap, in_rect);
 	TScreen_MarkDirtyRect(self, in_rect);
}

static void *
screen_proc_lockunlock_pixel(slim_opaque in_userdata, void **out_mask, void **out_palette, slim_bool in_lock)
{
	TScreen *self;
	void *pixel, *mask, *palette;

	pixel = mask = palette = slim_nil;
	self = (TScreen *)in_userdata;

	if (TScreen_ScreenProc(self, WAVE_SCREEN_PROC_LOCKUNLOCKPIXEL))
		pixel = (*TScreen_ScreenProc(self, WAVE_SCREEN_PROC_LOCKUNLOCKPIXEL))(TScreen_Context(self), self->fScreenBuffer, &mask, &palette, in_lock);

#ifdef STB_PATCHES_178
	SLIM_ASSERT((pixel != slim_nil)||(!in_lock));
#else
	SLIM_ASSERT(pixel != slim_nil);
#endif /*STB_PATCHES_178*/
	if (in_lock) {
		if (out_mask)
			*out_mask = mask;
		if (out_palette)
			*out_palette = palette;
	}
	return pixel;
}

static slim_bool
TScreen_SetupScreenProc(TScreen *self)
{
	TWave *wave = TScreen_Wave(self);
	slim_int flag = TScreen_Flag(self);

	/* first, clear */
	slim_memset(TScreen_GraphicsPeer(self), 0, sizeof(TWaveGraphicsPeerInterface));

	if (wave->fScreenStateCallbackProc && (wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_SETPROC))
		(*(wave->fScreenStateCallbackProc))(wave, self, WAVE_SCREEN_STATE_SETPROC);

	switch (self->fType) {
	case WAVE_SCREEN_TYPE_DIRECT:
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_LOCK, waveLockScreenPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_UNLOCK, waveUnlockScreenPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_REFRESH, waveRefreshScreenPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_GETPIXELS, waveGetPixelsPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_REDUCECOLOR, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLRECT, waveFillRectPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_COPYAREA, waveCopyAreaPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_BITBLT, waveBitBltPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWTEXT, waveDrawTextPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWSCREENTEXT, slim_nil);
		/* override Optional function */
#ifdef USE_EXT_RESIZE
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_STRETCHBLT, waveStretchBltPeer);
#else
		if (!(flag & WAVE_SCREEN_CAPS_STRETCHBLT))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_STRETCHBLT, slim_nil);
#endif /*USE_EXT_RESIZE*/
		if (!(flag & WAVE_SCREEN_CAPS_DRAWLINE))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWLINE, slim_nil);
		if (!(flag & WAVE_SCREEN_CAPS_FRAMERECT))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMERECT, slim_nil);
		if (!(flag & WAVE_SCREEN_CAPS_FRAMEPOLYGON))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMEPOLYGON, slim_nil);
		if (!(flag & WAVE_SCREEN_CAPS_FILLPOLYGON))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLPOLYGON, slim_nil);
		if (!(flag & WAVE_SCREEN_CAPS_FRAMEARC))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMEARC, slim_nil);
		if (!(flag & WAVE_SCREEN_CAPS_FILLARC))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLARC, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_INVALRECT, slim_nil);
		break;
	case WAVE_SCREEN_TYPE_INDIRECT:
	case WAVE_SCREEN_TYPE_MEMMAP:
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_LOCK, screen_proc_lock_screen);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_UNLOCK, screen_proc_unlock_screen);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_REFRESH, screen_proc_refresh_screen);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_REDUCECOLOR, waveReduceColorPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_GETPIXELS, screen_proc_get_pixels);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLRECT, screen_proc_fill_rect);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_COPYAREA, screen_proc_copy_area);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_BITBLT, screen_proc_bitblt);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWTEXT, screen_proc_draw_text);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWSCREENTEXT, waveDrawScreenTextPeer);
		/* disable all optional functions */
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_STRETCHBLT, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWLINE, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMERECT, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMEPOLYGON, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLPOLYGON, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMEARC, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLARC, slim_nil);
		if (self->fType == WAVE_SCREEN_TYPE_INDIRECT || !(flag & WAVE_SCREEN_CAPS_INVALRECT))
			TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_INVALRECT, slim_nil);
		if (self->fType == WAVE_SCREEN_TYPE_MEMMAP) {
			if (!(flag & WAVE_SCREEN_CAPS_LOCKUNLOCKPIXEL))
				TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_LOCKUNLOCKPIXEL, slim_nil);
		}
		break;
	case WAVE_SCREEN_TYPE_OFFSCREEN:
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_LOCK, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_UNLOCK, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_REFRESH, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_REDUCECOLOR, waveReduceColorPeer);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_GETPIXELS, screen_proc_get_pixels);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLRECT, screen_proc_fill_rect);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_COPYAREA, screen_proc_copy_area);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_BITBLT, screen_proc_bitblt);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWTEXT, screen_proc_draw_text);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWSCREENTEXT, waveDrawScreenTextPeer);
		/* disable all optional functions */
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_STRETCHBLT, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_DRAWLINE, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMERECT, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMEPOLYGON, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLPOLYGON, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FRAMEARC, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_FILLARC, slim_nil);
		TScreen_SetScreenProc(self, WAVE_SCREEN_PROC_INVALRECT, slim_nil);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static slim_bool
TScreen_AllocPixels(TScreen *self, TRect *in_clip)
{
	TRect r;
	TWWWPixelMap *pixmap;

	/* normalize clip rect */
	TRect_SetRect(&r, in_clip);
	if (!TRect_IntersectRect(&self->fGeometry, &r, &r))
		TRect_SetRect(&r, &self->fGeometry);

	pixmap = slim_memory_alloc(sizeof(TWWWPixelMap));
	if (pixmap == slim_nil)
		return slim_false;

	TWWWPixelMap_Initialize(pixmap, &self->fWave->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(pixmap, self->fPixelMapType);
	TWWWPixelMap_SetSize(pixmap, r.fWidth, r.fHeight);
	if (!TWWWPixelMap_AllocPixels(pixmap)) {
		slim_memory_free(pixmap);
		return slim_false;
	}
	TRect_SetRect(&self->fClipRect, &r);
	TRect_Offset0(&r);
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	TWWWPixelMap_FillRectTransp(pixmap, &r);
#else
	TWWWPixelMap_FillRect(pixmap, &r, SLIM_COLOR_WHITE);
#endif
	self->fPixelMap = pixmap;
	return slim_true;
}

static slim_bool
TScreen_SetStaticPixels(TScreen *self, TRect *in_clip)
{
	TRect r;
	TWWWPixelMap *pixmap;

	/* normalize clip rect */
	TRect_SetRect(&r, in_clip);
	if (!TRect_IntersectRect(&self->fGeometry, &r, &r))
		TRect_SetRect(&r, &self->fGeometry);

	pixmap = slim_memory_alloc(sizeof(TWWWPixelMap));
	if (pixmap == slim_nil)
		return slim_false;

	TWWWPixelMap_Initialize(pixmap, &self->fWave->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(pixmap, self->fPixelMapType);
	TWWWPixelMap_SetSize(pixmap, r.fWidth, r.fHeight);
	/* set the frame buffer's rowbytes to this screen */
	pixmap->fRowBytes = self->fScreenRowBytes;
	if (TScreen_ScreenProc(self, WAVE_SCREEN_PROC_LOCKUNLOCKPIXEL)) {
		TWWWPixelMap_SetExternalizedPixels(pixmap, (slim_opaque)self, screen_proc_lockunlock_pixel);
	} else {
		TWWWPixelMap_SetStaticPixels(pixmap, self->fScreenBuffer, slim_nil, slim_nil);
	}
	TRect_SetRect(&self->fClipRect, &r);
	TRect_Offset0(&r);
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
	TWWWPixelMap_FillRectTransp(pixmap, &r);
#else
	TWWWPixelMap_FillRect(pixmap, &r, SLIM_COLOR_WHITE);
#endif
	self->fPixelMap = pixmap;
	return slim_true;
}

static void
TScreen_FreePixels(TScreen *self)
{
	if (self->fPixelMap != slim_nil) {
		TWWWPixelMap_Finalize(self->fPixelMap);
		slim_memory_free(self->fPixelMap);
	}
	self->fPixelMap = slim_nil;

	if (self->fDirty != slim_nil)
		slim_memory_free(self->fDirty);
	self->fDirty = slim_nil;
}

/* function */

void
TWave_Screen_Initialize(TWave *in_wave)
{
	SLIM_ENTER(TWave_Screen_Initialize);

	TScreenArray_Initialize(&in_wave->fScreens);

	in_wave->fScreenStateCallbackProc = slim_nil;
	in_wave->fScreenStateCallbackMask = WAVE_SCREEN_STATEMASK_NONE;
}

void
TWave_Screen_Tidy(TWave *in_wave)
{
	slim_int len;

	SLIM_ENTER(TWave_Screen_Tidy);

	len = TScreenArray_Length(&in_wave->fScreens);
	while (len > 0) {
		TScreen *cur = (TScreen *)TScreenArray_GetItem(&in_wave->fScreens, len - 1);
		if (cur)
			TScreen_Delete(cur);
		TScreenArray_RemoveLast(&in_wave->fScreens);
		len--;
	}
}

void
TWave_Screen_Finalize(TWave *in_wave)
{
	SLIM_ENTER(TWave_Screen_Finalize);

	SLIM_ASSERT(TScreenArray_Length(&in_wave->fScreens) == 0);
	TScreenArray_Finalize(&in_wave->fScreens);
}

void
TWave_Screen_SetDefaultFontStyle(struct TWave_ *in_wave, slim_int in_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle)
{
	slim_int i, len;

	SLIM_ENTER(TWave_Screen_SetDefaultFontStyle);

	len = TScreenArray_Length(&in_wave->fScreens);
	for (i = 0; i < len; i++) {
		TFont font;
		TScreen *screen = TScreenArray_GetItem(&in_wave->fScreens, i);

		font = (*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_FINDFONT))(TScreen_Context(screen), in_fontfamily, in_fontstyle, in_charset);
		TScreen_SetFont(screen, font);
	}
}

slim_bool
TScreen_Register(TScreen *self)
{
	TWnd wnd;
	TWave *wave;
	TFont font;
	TScreen *s;

	SLIM_ENTER(TScreen_Register);

	wave = self->fWave;
	s = TWave_Screen_GetScreen(wave, TScreen_Context(self));
	if (s) {
		SLIM_ASSERT_MSG(slim_false, "TScreen_Register(): Duplicated registration is not allowed.");
		return slim_false;
	}

	wnd = TWave_DesktopWnd_New(wave, self);
	if (wnd == slim_nil)
		return slim_false;

	self->fScreenNum = TScreenArray_Length(&wave->fScreens);
	if (self->fScreenNum == 0)
		wave->fPrimaryScreen = self;

	if (wave->fFontFamily) {
		slim_char *font_family = TString_Lock(wave->fFontFamily);
		font = (*TWave_SystemProc(wave, WAVE_SYSTEM_PROC_FINDFONT))(TScreen_Context(self), font_family, &wave->fFontStyle, wave->fCharset);
		TString_Unlock(wave->fFontFamily);
		TScreen_SetFont(self, font);
	}
	TScreenArray_Append(&wave->fScreens, (slim_opaque)self);

	if (wave->fScreenStateCallbackProc && (wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_REGISTER))
		(*(wave->fScreenStateCallbackProc))(wave, self, WAVE_SCREEN_STATE_REGISTER);

	return slim_true;
}

slim_bool
TScreen_Unregister(TScreen *self)
{
	TWave *wave;
	slim_int i, len;
	slim_bool done = slim_false;

	SLIM_ENTER(TScreen_Unregister);

	wave = self->fWave;
	len = TScreenArray_Length(&wave->fScreens);
	for (i = 0; i < len; i++) {
		if (TScreenArray_GetItem(&wave->fScreens, i) == (slim_opaque)self) {
			for (i++; i < len; i++)
				TScreenArray_SetItem(&wave->fScreens, i, TScreenArray_GetItem(&wave->fScreens, i - 1));
			TScreenArray_RemoveLast(&wave->fScreens);
			done = slim_true;
		}
	}
	if (done) {
		if (wave->fScreenStateCallbackProc && (wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_UNREGISTER))
			(*(wave->fScreenStateCallbackProc))(wave, self, WAVE_SCREEN_STATE_UNREGISTER);

		TWave_DesktopWnd_Remove(wave, TScreen_DesktopWnd(self));
	}
	return done;
}

TScreen *
TWave_Screen_GetScreen(TWave *in_wave, TScreenContext in_context)
{
	TScreen *s;
	slim_int i, len;

	SLIM_ENTER(TWave_Screen_GetScreen);

	len = TScreenArray_Length(&in_wave->fScreens);
	for (i = 0; i < len; i++) {
		s = TScreenArray_GetItem(&in_wave->fScreens, i);
		if (TScreen_Context(s) == in_context)
			return s;
	}
	return slim_nil;
}

TScreen *
TWave_Screen_GetPrimaryScreen(TWave *in_wave)
{
	SLIM_ENTER(TWave_Screen_GetPrimaryScreen);

	return in_wave->fPrimaryScreen;
}

TWnd
TWave_Screen_DesktopWnd(TWave *in_wave, TScreenContext in_context)
{
	TScreen *s;
	TWnd desktop;

	SLIM_ENTER(TWave_Screen_DesktopWnd);

	s = TWave_Screen_GetScreen(in_wave, in_context);
	desktop = (s != slim_nil) ? TScreen_DesktopWnd(s) : slim_nil;
	return desktop;
}

TScreen *
TWave_Screen_New(TWave *in_wave, slim_opaque in_context, slim_int in_flag, slim_int in_pixmaptype, slim_int in_pixmaptype_a)
{
	slim_int type;
	TScreen *pScreen;
	TGraphicsCaps caps;

	SLIM_ENTER(TWave_Screen_New);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	type = WAVE_SCREEN_TYPE_ANON;
#endif
	pScreen = slim_memory_alloc(sizeof(TScreen));
	if (pScreen == slim_nil)
		return slim_nil;

	slim_memset(pScreen, 0, sizeof(TScreen));
	pScreen->fWave = in_wave;
	pScreen->fContext = in_context;

	if (!waveGraphicsInitializePeer(pScreen->fContext))
		goto error_exit_free;
	waveGetGraphicsCapsPeer(pScreen->fContext, &caps);
	TRect_SetXYWH(&pScreen->fGeometry, 0, 0, caps.fWidth, caps.fHeight);
	TRect_SetRect(&pScreen->fClipRect, &pScreen->fGeometry);

	pScreen->fFlag = caps.fFlag & WAVE_SCREEN_CAPS_MASK;
	pScreen->fFlag |= (in_flag & WAVE_SCREEN_FLAG_MASK);
	if ((pScreen->fFlag & (WAVE_SCREEN_CAPS_DIRECTSCREEN | WAVE_SCREEN_CAPS_INDIRECTSCREEN)) == 0)
		goto error_exit;
	if ((pScreen->fFlag & (WAVE_SCREEN_CAPS_DIRECTHAL | WAVE_SCREEN_CAPS_DIRECTSCREEN)) == WAVE_SCREEN_CAPS_DIRECTHAL)
		pScreen->fFlag &= ~WAVE_SCREEN_CAPS_DIRECTHAL;
	if ((pScreen->fFlag & (WAVE_SCREEN_CAPS_MEMMAP | WAVE_SCREEN_CAPS_INDIRECTSCREEN)) == WAVE_SCREEN_CAPS_INDIRECTSCREEN)
		pScreen->fFlag &= ~WAVE_SCREEN_CAPS_MEMMAP;

	pScreen->fType = WAVE_SCREEN_TYPE_ANON;
	if (pScreen->fFlag & WAVE_SCREEN_CAPS_DIRECTHAL) {
		/* use Hardware acceleration of the screen preferentially. */
		if (pScreen->fFlag & WAVE_SCREEN_CAPS_DIRECTSCREEN)
			type = WAVE_SCREEN_TYPE_DIRECT;
		else if (pScreen->fFlag & WAVE_SCREEN_CAPS_INDIRECTSCREEN)
			type = (pScreen->fFlag & WAVE_SCREEN_CAPS_MEMMAP) ? WAVE_SCREEN_TYPE_MEMMAP : WAVE_SCREEN_TYPE_INDIRECT;
		else
			SLIM_ASSERT(slim_false);
	} else {
		if (pScreen->fFlag & WAVE_SCREEN_CAPS_INDIRECTSCREEN)
			type = (pScreen->fFlag & WAVE_SCREEN_CAPS_MEMMAP) ? WAVE_SCREEN_TYPE_MEMMAP : WAVE_SCREEN_TYPE_INDIRECT;
		else if (pScreen->fFlag & WAVE_SCREEN_CAPS_DIRECTSCREEN)
			type = WAVE_SCREEN_TYPE_DIRECT;
		else
			SLIM_ASSERT(slim_false);
	}
	pScreen->fPixelMapType = in_pixmaptype; /* (type == WAVE_SCREEN_TYPE_INDIRECT) ? in_pixmaptype : in_pixmaptype_a; */
	pScreen->fPixelMapTypeA = in_pixmaptype_a;
	pScreen->fBytesPerPixel = caps.fBytesPerPixel;
	pScreen->fScanLineAlign = caps.fScanLineAlign;
	pScreen->fRowBytes = SLIM_ROUNDUP_P2(pScreen->fGeometry.fWidth * pScreen->fBytesPerPixel, pScreen->fScanLineAlign);
	pScreen->fCursorWidth = caps.fCursorWidth;
	pScreen->fCursorHeight = caps.fCursorHeight;
	pScreen->fLockCount = 0;
	pScreen->fPixelMap = slim_nil;
	pScreen->fDirty = slim_nil;
	pScreen->fScreenRowBytes = pScreen->fRowBytes;
	pScreen->fScreenBuffer = slim_nil;
	if (type == WAVE_SCREEN_TYPE_MEMMAP) {
		SLIM_ASSERT(caps.fBuffer != slim_nil);
		SLIM_ASSERT(caps.fRowBytes >= pScreen->fRowBytes);
		pScreen->fScreenBuffer = caps.fBuffer;
		pScreen->fScreenRowBytes = caps.fRowBytes;
	}
	pScreen->fDesktopWnd = slim_nil;
	pScreen->fMaskRegion = slim_nil;

	if (!TScreen_SetType(pScreen, type))
		goto error_exit;

	if (in_wave->fScreenStateCallbackProc && (in_wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_NEW))
		(*(in_wave->fScreenStateCallbackProc))(in_wave, pScreen, WAVE_SCREEN_STATE_NEW);

	return pScreen;

error_exit:
	waveGraphicsFinalizePeer(pScreen->fContext);
error_exit_free:
	slim_memory_free(pScreen);
	return slim_nil;
}

static void
TScreen_DeleteX(TScreen *self)
{
	TScreen_FreePixels(self);
	if (self->fMaskRegion) {
		TRegion_Delete(self->fMaskRegion);
		self->fMaskRegion = slim_nil;
	}
	if (self->fType != WAVE_SCREEN_TYPE_OFFSCREEN)
		waveGraphicsFinalizePeer(self->fContext);
	if (self->fDesktopWnd)
		TWnd_Delete(self->fDesktopWnd);
	slim_memory_free(self);
}

void
TScreen_Delete(TScreen *self)
{
	TWave *wave = TScreen_Wave(self);

	SLIM_ENTER(TScreen_Delete);

	if (wave->fScreenStateCallbackProc && (wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_DELETE))
			(*(wave->fScreenStateCallbackProc))(wave, self, WAVE_SCREEN_STATE_DELETE);

	TScreen_DeleteX(self);
}

slim_bool
TScreen_SetType(TScreen *self, slim_int in_type)
{
	slim_int flag, prev_type;

	SLIM_ENTER(TScreen_SetType);

	if (self->fType == in_type)
		return slim_true;

	flag = TScreen_Flag(self);
	switch (in_type) {
	case WAVE_SCREEN_TYPE_DIRECT:
		if (!(flag & WAVE_SCREEN_CAPS_DIRECTSCREEN))
			return slim_false;
		if (self->fType == WAVE_SCREEN_TYPE_OFFSCREEN)
			return slim_false;
		break;
	case WAVE_SCREEN_TYPE_INDIRECT:
		if (!(flag & WAVE_SCREEN_CAPS_INDIRECTSCREEN))
			return slim_false;
		if (self->fType == WAVE_SCREEN_TYPE_OFFSCREEN)
			return slim_false;
		break;
	case WAVE_SCREEN_TYPE_MEMMAP:
		if (!(flag & WAVE_SCREEN_CAPS_MEMMAP))
			return slim_false;
		if (!(flag & WAVE_SCREEN_CAPS_INDIRECTSCREEN))
			return slim_false;
		if (self->fType == WAVE_SCREEN_TYPE_OFFSCREEN)
			return slim_false;
		break;
	case WAVE_SCREEN_TYPE_OFFSCREEN:
		if (!(flag & WAVE_SCREEN_CAPS_INDIRECTSCREEN))
			return slim_false;
		if (self->fType != WAVE_SCREEN_TYPE_ANON)
			return slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	prev_type = self->fType;
	self->fType = in_type;
	if (!TScreen_SetupScreenProc(self))
		goto error_exit;

	TScreen_FreePixels(self);

	switch (in_type) {
	case WAVE_SCREEN_TYPE_DIRECT:
		break;
	case WAVE_SCREEN_TYPE_INDIRECT:
	case WAVE_SCREEN_TYPE_OFFSCREEN:
		if (!(flag & WAVE_SCREEN_FLAG_NOALLOC)) {
			if (!TScreen_AllocPixels(self, &self->fGeometry))
				goto error_exit;
			if (in_type == WAVE_SCREEN_TYPE_INDIRECT && !(flag & WAVE_SCREEN_FLAG_NODIRTY)) {
				if (!TScreen_AllocDirty(self, &self->fGeometry)) {
					TScreen_FreePixels(self);
					goto error_exit;
				}
			}
		}
		break;
	case WAVE_SCREEN_TYPE_MEMMAP:
		if (!TScreen_SetStaticPixels(self, &self->fGeometry))
			goto error_exit;
		if (!(flag & WAVE_SCREEN_FLAG_NODIRTY)) {
			if (!TScreen_AllocDirty(self, &self->fGeometry)) {
				TScreen_FreePixels(self);
				goto error_exit;
			}
		}
		break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	default:
		SLIM_ASSERT(slim_false);
		goto error_exit;
#endif
	}
	if (in_type == WAVE_SCREEN_TYPE_INDIRECT) {
		self->fMaskRegion = Region_New();
	} else {
		if (self->fMaskRegion)
			TRegion_Delete(self->fMaskRegion);
		self->fMaskRegion = slim_nil;
	}

	return slim_true;

error_exit:
	self->fType = prev_type;
	return slim_false;
}

slim_bool
TScreen_SetClipRect(TScreen *self, TRect *in_clip, slim_bool in_inval)
{
	TRect r;
	TWnd desktop = slim_nil;
	slim_int type;
	slim_bool done = slim_true;

	type = TScreen_Type(self);
	desktop = TScreen_DesktopWnd(self);

	if (TRect_IsEmpty(in_clip)) {
		/* reduce screen to psuedo screen */
		TScreen_FreePixels(self);
		TRect_SetRect(&self->fClipRect, in_clip);
		return slim_true;
	}
	TRect_SetRect(&r, in_clip);
	if (!TRect_IntersectRect(&self->fGeometry, &r, &r))
		return slim_false;

	TRect_SetXYWH(&r, r.fX + r.fWidth - in_clip->fWidth, r.fY + r.fHeight - in_clip->fHeight, in_clip->fWidth, in_clip->fHeight);

	switch (type) {
	case WAVE_SCREEN_TYPE_DIRECT:
	case WAVE_SCREEN_TYPE_MEMMAP:
		TRect_SetRect(&self->fClipRect, &r);
		goto done;
		break;
	case WAVE_SCREEN_TYPE_INDIRECT:
	case WAVE_SCREEN_TYPE_OFFSCREEN:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (self->fClipRect.fWidth == r.fWidth && self->fClipRect.fHeight == r.fHeight)
		goto done;

	/* free offscreen memory & dirty buffer */
	TScreen_FreePixels(self);
	/* allocate new buffer */
	if (TScreen_AllocPixels(self, &r)) {
		if (type == WAVE_SCREEN_TYPE_INDIRECT && !(TScreen_Flag(self) & WAVE_SCREEN_FLAG_NODIRTY)) {
			if (!TScreen_AllocDirty(self, &r)) {
				TScreen_FreePixels(self);
				done = slim_false;
			}
		}
	} else {
		done = slim_false;
	}
done:
	if (done) {
		TScreen_ClearDirty(self);
		if (desktop && in_inval) {
			TWnd_FrameRectX(desktop, &r, desktop);
			TWnd_InvalRectX(desktop, &r);
		}
	} else {
		TRect_SetXYWH(&self->fClipRect, 0, 0, 0, 0);
	}
	return done;
}

TScreen *
TScreen_Offscreen_New(TScreen *self, slim_int in_flag, TRect *in_rect)
{
	TScreen *pScreen;
	TWave *wave = TScreen_Wave(self);

	SLIM_ENTER(TScreen_Offscreen_New);

	pScreen = slim_memory_alloc(sizeof(TScreen));
	if (pScreen == slim_nil)
		return slim_nil;

	slim_memset(pScreen, 0, sizeof(TScreen));
	pScreen->fWave = wave;
	pScreen->fContext = TScreen_Context(self);
	pScreen->fType = WAVE_SCREEN_TYPE_ANON;

	if (in_rect) {
		TRect_SetRect(&pScreen->fGeometry, in_rect);
		TRect_SetRect(&pScreen->fClipRect, in_rect);
	} else {
		TScreen_Geometry(self, &pScreen->fGeometry);
		TScreen_Geometry(self, &pScreen->fClipRect);
	}

	pScreen->fFlag = TScreen_Flag(self) & WAVE_SCREEN_CAPS_MASK;
	pScreen->fFlag |= (in_flag & WAVE_SCREEN_FLAG_MASK);
	pScreen->fPixelMapType = TScreen_PixelMapTypeA(self);
	pScreen->fPixelMapTypeA = SLIM_WWWPIXMAP_TYPE_UNKNOWN;
	pScreen->fBytesPerPixel = TScreen_BytesPerPixel(self);
	pScreen->fScanLineAlign = TScreen_ScanLineAlign(self);
	pScreen->fRowBytes = SLIM_ROUNDUP_P2(pScreen->fGeometry.fWidth * pScreen->fBytesPerPixel, pScreen->fScanLineAlign);
	pScreen->fLockCount = 0;
	pScreen->fPixelMap = slim_nil;
	pScreen->fDirty = slim_nil;
	pScreen->fDesktopWnd = slim_nil;

	if (wave->fScreenStateCallbackProc && (wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_OFFSCREEN_NEW))
		(*(wave->fScreenStateCallbackProc))(wave, pScreen, WAVE_SCREEN_STATE_OFFSCREEN_NEW);

	if (!TScreen_SetType(pScreen, WAVE_SCREEN_TYPE_OFFSCREEN))
		goto error_exit;

	return pScreen;

error_exit:
	slim_memory_free(pScreen);
	return slim_nil;
}

void
TScreen_Offscreen_Delete(TScreen *self)
{
	TWave *wave = TScreen_Wave(self);

	SLIM_ENTER(TScreen_Offscreen_Delete);

	if (wave->fScreenStateCallbackProc && (wave->fScreenStateCallbackMask & WAVE_SCREEN_STATEMASK_OFFSCREEN_DELETE))
		(*(wave->fScreenStateCallbackProc))(wave, self, WAVE_SCREEN_STATE_OFFSCREEN_DELETE);

	TScreen_DeleteX(self);
}

void
TScreen_Refresh(TScreen *self)
{
	TGraphics g;

	SLIM_ENTER(TWave_Screen_Refresh);

	TGraphics_Initialize(&g);
	g.fScreen = self;
	TGraphics_Refresh(&g);
}

void
TScreen_Lock(TScreen *self, slim_int in_hint)
{
	TGraphics g;

	SLIM_ENTER(TWave_Screen_Lock);

	TGraphics_Initialize(&g);
	g.fScreen = self;
	TGraphics_Lock(&g, in_hint);
}

void
TScreen_Unlock(TScreen *self, slim_int in_hint)
{
	TGraphics g;

	SLIM_ENTER(TWave_Screen_Unlock);

	TGraphics_Initialize(&g);
	g.fScreen = self;
	TGraphics_Unlock(&g, in_hint);
}

void
TScreen_CreateGraphics(TScreen *self, TGraphics *out_g)
{
	TRect r;
	TWnd desktop;
	TWave *wave;

	SLIM_ENTER(TScreen_CreateGraphics);

	wave = self->fWave;
	TGraphics_Initialize(out_g);
	out_g->fScreen = self;
	out_g->fFont = TScreen_Font(self);
	out_g->fCharset = wave->fCharset;
	out_g->fColor = SLIM_COLOR_BLACK;
	out_g->fFontMetrics.fHeight = -1;
	desktop = TScreen_DesktopWnd(self);
	if (desktop != slim_nil)
		TWnd_FrameLocX(desktop, &out_g->fXOrigin, &out_g->fYOrigin, desktop);
	else
		out_g->fXOrigin = out_g->fYOrigin = 0;
	SLIM_FROM_PUSH(SLIM_WAVE_FROM_GRAPHICS);
	out_g->fVisibleRegion = Region_New();
		/* ignore an error(but, AddRect isn't done in the case). */
	SLIM_FROM_POP();
	if (desktop != slim_nil)
		TWnd_FrameRectX(desktop, &r, desktop);
	else
		TRect_SetRect(&r, &self->fGeometry);
	if (out_g->fVisibleRegion) {
		if (!TRegion_AddRect(out_g->fVisibleRegion, &r)) {
			TRegion_Delete(out_g->fVisibleRegion);
			out_g->fVisibleRegion = slim_nil;
		}
	}
	TRect_SetRect(&out_g->fClipRect, &r);
}

void
TScreen_DisposeGraphics(TScreen *self, TGraphics *in_g)
{
	SLIM_ENTER(TScreen_DisposeGraphics);

	if (in_g->fVisibleRegion != slim_nil) {
		TRegion_Delete(in_g->fVisibleRegion);
	}
}

slim_bool
TScreen_CursorCaps(TScreen *self, slim_int *out_width, slim_int *out_height, slim_bool *out_sw)
{
	SLIM_ENTER(TScreen_CursorCaps);

	if (out_width != slim_nil && out_height != slim_nil && out_sw != slim_nil) {
		*out_width = *out_height = 0;
		*out_sw = slim_false;
		if (self->fFlag & WAVE_SCREEN_CAPS_SUPPORT_CURSOR) {
			*out_width = self->fCursorWidth;
			*out_height = self->fCursorHeight;
			*out_sw = (self->fFlag & WAVE_SCREEN_CAPS_SYSTEM_CURSOR) ? slim_false : slim_true;
			return slim_true;
		}
	}
	return slim_false;
}

slim_bool
TScreen_MaskRect(TScreen *self, TRect *in_r)
{
	TRect r;

	if (self->fMaskRegion == slim_nil)
		return slim_true;

	if (!TRect_IntersectRect(&self->fGeometry, in_r, &r))
		return slim_true;

	return TRegion_AddRect(self->fMaskRegion, &r);
}

slim_bool
TScreen_UnmaskRect(TScreen *self, TRect *in_r)
{
	TRect r;

	if (self->fMaskRegion == slim_nil)
		return slim_true;

	if (!TRect_IntersectRect(&self->fGeometry, in_r, &r))
		return slim_true;

	return TRegion_SubRect(self->fMaskRegion, &r);
}

slim_bool
TScreen_MaskRegion(TScreen *self, TRegion in_rgn)
{
	slim_bool ok;
	TRect r, *rp;
	TRegionVisit visit;

	if (self->fMaskRegion == slim_nil)
		return slim_true;

	ok = slim_true;
	if (TRegion_BeginVisit(in_rgn, &visit)) {
		rp = TRegion_VisitFirst(in_rgn, &visit);
		while (ok && rp != slim_nil) {
			if (TRect_IntersectRect(&self->fGeometry, rp, &r)) {
				if (!TRegion_AddRect(self->fMaskRegion, &r))
					ok = slim_false;
			}
			rp = TRegion_VisitNext(in_rgn, &visit);
		}
		TRegion_EndVisit(in_rgn, &visit);
	}
	return ok;
}

slim_bool
TScreen_UnmaskRegion(TScreen *self, TRegion in_rgn)
{
	slim_bool ok;
	TRect r, *rp;
	TRegionVisit visit;

	if (self->fMaskRegion == slim_nil)
		return slim_true;

	ok = slim_true;
	if (TRegion_BeginVisit(in_rgn, &visit)) {
		rp = TRegion_VisitFirst(in_rgn, &visit);
		while (ok && rp != slim_nil) {
			if (TRect_IntersectRect(&self->fGeometry, rp, &r)) {
				if (!TRegion_SubRect(self->fMaskRegion, &r))
					ok = slim_false;
			}
			rp = TRegion_VisitNext(in_rgn, &visit);
		}
		TRegion_EndVisit(in_rgn, &visit);
	}
	return ok;
}

