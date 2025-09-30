/*
	wvpeer.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WAVE_PEER_H
#define SLIM_WAVE_PEER_H

#ifndef SLIM_BASE_H
#include <slim/basis/base.h>
#endif
#include <slim/libwave.h>

SLIM_BEGIN_C_LINKAGE

struct TGraphicsCaps_ {
	slim_int fFlag;
	slim_int fWidth;
	slim_int fHeight;
	slim_int fBytesPerPixel;
	slim_int fScanLineAlign;
	slim_int fRowBytes;
	void *fBuffer;
	slim_int fCursorWidth;
	slim_int fCursorHeight;
};
typedef struct TGraphicsCaps_ TGraphicsCaps;

slim_bool waveEventInitializePeer(void);
void waveEventFinalizePeer(void);
slim_bool waveGraphicsInitializePeer(TScreenContext in_screen);
void waveGraphicsFinalizePeer(TScreenContext in_screen);

void waveGetGraphicsCapsPeer(TScreenContext in_screen, TGraphicsCaps *out_caps);

/* wave event */
slim_int waveGetNextEventPeer(TEvent *out_event, slim_int in_sleep_msec);

/* cursor functions */
void waveGetMousePosPeer(TScreenContext in_screen, slim_int *out_x, slim_int *out_y);
slim_int waveGetModifiersPeer(TScreenContext in_screen);

slim_opaque waveCreateCursorShapePeer(TScreenContext in_screen, void *in_bitmap, void *in_mask, slim_int in_width, slim_int in_height, slim_int in_hotspot_x, slim_int in_hotspot_y);
void waveDisposeCursorShapePeer(TScreenContext in_screen, slim_opaque in_cursor);
void waveSetCursorShapePeer(TScreenContext in_screen, slim_opaque in_cursor);
void waveShowCursorPeer(TScreenContext in_screen, slim_bool in_show);
void waveSetCursorPosPeer(TScreenContext in_screen, slim_int in_x, slim_int in_y);

/* wave graphics */
void waveLockScreenPeer(TScreenContext in_screen, slim_int in_hint);
void waveUnlockScreenPeer(TScreenContext in_screen, slim_int in_hint);
void waveRefreshScreenPeer(TScreenContext in_screen);
#if (defined STB_PATCHES_WIDGET) || (defined SLIM_CONFIG_USE_PREMULT_COLOR)
void waveCleanBuffer(TScreenContext in_context, TRect *in_rect);
#endif /* STB_PATCHES_WIDGET || SLIM_CONFIG_USE_PREMULT_COLOR */
#ifdef STB_PATCHES_WIDGET
void waveDrawBorder(TScreenContext in_context, TRect *in_rect, TColor in_color);
#endif /* STB_PATCHES_WIDGET */
void *waveLockUnlockPixelMapPeer(TScreenContext in_screen, void *in_screen_buffer, void **out_mask, void **out_palette, slim_bool in_lock);

void waveGetPixelsPeer(TScreenContext in_screen, slim_int in_src_x, slim_int in_src_y, void *out_bitmap, slim_int in_rowbytes, TRect *in_rect);
TColor waveReduceColorPeer(TScreenContext in_screen, TColor in_color);

/* Primary Draw Routine */
void waveFillRectPeer(TScreenContext in_screen, TRect *in_rect, TColor in_color);
void waveCopyAreaPeer(TScreenContext in_screen, TRect *in_rect, slim_int in_dx, slim_int in_dy);
void waveBitBltPeer(TScreenContext in_screen, slim_int in_src_x, slim_int in_src_y, void *in_bitmap, void *in_mask, slim_int in_bitmapwidth, slim_int in_bitmapheight, TRect *in_rect);
void waveDrawTextPeer(TScreenContext in_screen, slim_int in_x, slim_int in_y, slim_char *in_text, slim_int in_len, TColor in_color, slim_int in_font, TRect *in_clip);
void waveDrawScreenTextPeer(TScreenContext in_screen, void *out_bitmap, slim_int in_rowbytes, slim_int in_x, slim_int in_y, slim_char *in_text, slim_int in_len, TColor in_color, slim_int in_font, TRect *in_clip);

/* Optional Draw Routine */
void waveStretchBltPeer(TScreenContext in_screen, TRect *in_rect, void *in_bitmap, void *in_mask, slim_int in_bitmapwidth, slim_int in_bitmapheight, TRect *in_clip);
void waveFrameRectPeer(TScreenContext in_screen, TRect *in_rect, TRect *in_clip, TColor in_color, slim_int in_thick);
void waveDrawLinePeer(TScreenContext in_screen, slim_int in_x1, slim_int in_y1, slim_int in_x2, slim_int in_y2, TRect *in_clip, TColor in_color);
void waveFramePolygonPeer(TScreenContext in_screen, slim_int in_count, slim_int *in_points, slim_int in_rule, TRect *in_clip, TColor in_color, slim_int in_xoff, slim_int in_yoff);
void waveFillPolygonPeer(TScreenContext in_screen, slim_int in_count, slim_int *in_points, TRect *in_clip, TColor in_color, slim_int in_xoff, slim_int in_yoff);
void waveFrameArcPeer(TScreenContext in_screen, TRect *in_rect, slim_int in_angle_from, slim_int in_angle_relative, TRect *in_clip, TColor in_color);
void waveFillArcPeer(TScreenContext in_screen, TRect *in_rect, slim_int in_angle_from, slim_int in_angle_relative, TRect *in_clip, TColor in_color);
void waveInvalRectPeer(TScreenContext in_screen, TRect *in_r);

#ifdef STB_EXT_PWS_BLENDING
void waveBitBltPixmap2Screen(void *in_bitmap, slim_int in_bitmapwidth, slim_int in_bitmapheight, slim_int in_src_x, slim_int in_src_y, TRect *in_dest, slim_int in_alpha);
#endif /* STB_EXT_PWS_BLENDING */

#ifdef STB_EXT_TILE_BLIT
void waveBitBltTilePeer(TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
#endif /* STB_EXT_TILE_BLIT */

/* font */
slim_int waveFindFontPeer(TScreenContext in_screen, slim_char *in_fontfamily, TFontStyle *in_style, slim_int in_charset);

/* ASE 2007/07/11 - Andre */
void waveForgetFontPeer(slim_int in_font);

void waveGetFontInfoPeer(TScreenContext in_screen, slim_int in_font, TFontMetrics *out_metrics);
slim_int waveGetTextWidthPeer(TScreenContext in_screen, slim_char *in_text, slim_int in_len, slim_int in_font);

SLIM_END_C_LINKAGE

#endif
