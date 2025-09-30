/*
	offsc.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_OFFSCREEN_H
#define SLIM_OFFSCREEN_H

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_OFFSCREEN_REDUCE_EDGE = 0,
	SLIM_OFFSCREEN_STRETCH_EDGE
};

#define TOffScreen_Lock(self) ((iTOffScreen *)slim_handle_lock((slim_handle)self))
#define TOffScreen_Unlock(self) (slim_handle_unlock((slim_handle)self))
#define TOffScreen_Locate(self) ((iTOffScreen *)slim_handle_locate((slim_handle)self))
#define TOffScreen_Unlocate(self) (slim_handle_unlocate((slim_handle)self))

#define TOffScreenClass_DrawTextToOffScreenProc(self) (((TOffScreenClass *)self)->fDrawTextToOffScreenProc)
#define TOffScreenClass_SetDrawTextToOffScreenProc(self, proc) (((TOffScreenClass *)self)->fDrawTextToOffScreenProc = proc)

typedef struct iTOffScreen_ iTOffScreen;
typedef struct iTOffScreen_ **TOffScreen;
typedef struct TOffScreenCookie_ TOffScreenCookie;
typedef struct TOffScreenClass_ TOffScreenClass;
	
struct TOffScreenClassInterface_ {
	TOffScreen (*fNewProc)(TOffScreenClass *in_offscreen_class, slim_int in_width, slim_int in_height);
	void (*fDeleteProc)(TOffScreen self);
	void (*fFillRectProc)(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_edge);
	void (*fBitBltToPixelMapProc)(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
	void (*fBitBltFromPixelMapProc)(TOffScreen self, slim_int in_dest_x, slim_int in_dest_y, TWWWPixelMap *in_pixmap, TRect *in_src_r);
	void (*fBitBltProc)(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r);
	void (*fAlphaBlendProc)(TOffScreen self, slim_int in_src_x, slim_int in_src_y, TOffScreen out_offscreen, TRect *in_dest_r, slim_int in_alpha);
	void (*fDrawFocusOutlineProc)(TOffScreen self, TRect *in_r, TColor in_color, slim_int in_width);
	void (*fDrawBorderProc)(TOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
	void (*fDrawTextProc)(TOffScreen self, TWWWPixelMapClassPool *in_pool, TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
	void (*fDrawSymbolMarkerProc)(TOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
	void (*fClearProc)(TOffScreen self, TColor in_color);

	void (*fLockAllProc)(TOffScreen self, TOffScreenCookie *out_cookie);
	void (*fUnlockAllProc)(TOffScreen self, TOffScreenCookie *in_cookie);
	void (*fLockRectProc)(TOffScreen self, TRect *in_r, TOffScreenCookie *out_cookie);
	void (*fUnlockRectProc)(TOffScreen self, TOffScreenCookie *in_cookie);
	void *(*fGetPixelProc)(TOffScreenCookie *self, slim_int in_x, slim_int in_y);
	void *(*fGetNextLineProc)(TOffScreenCookie *self);
	void *(*fGetNextBlockProc)(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset);
	void *(*fGetPixelAndMaskProc)(TOffScreenCookie *self, slim_int in_x, slim_int in_y, void **out_mask);
	void *(*fGetNextLineAndMaskProc)(TOffScreenCookie *self, void **out_mask);
	void *(*fGetNextBlockAndMaskProc)(TOffScreenCookie *self, slim_int *out_lines, slim_int *out_offset, void **out_mask, slim_int *out_mask_offset);
};
typedef struct TOffScreenClassInterface_ TOffScreenClassInterface;

struct TOffScreenClass_ {
	slim_int fColorType;
	TOffScreenClassInterface fInterface;
	void (*fDrawTextToOffScreenProc)(TAWSPane in_pane, TWWWPixelMap *out_pixmap, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode, TRect *in_clip_r);
};

struct iTOffScreen_ {
	TOffScreenClass *fOffScreenClass;

	slim_int fVirtualWidth;
	slim_int fVirtualHeight;
	slim_int fRealWidth;
	slim_int fRealHeight;

	TRect fVirtualClipRect;
	TRect fRealClipRect;
};

struct TOffScreenCookie_ {
	iTOffScreen *fIOffScreen;
	slim_int fColorType;
	slim_int fBytesPerPixel;
	slim_int fBytesPerLine;
	slim_int fMaskBytesPerLine;
	slim_int fLinesPerBlock;
	slim_int fNextLine;
	TRect fRect;
	slim_int fLocking;					 /* currently locking block */
	slim_byte *fLocked;						  /* locking pixel */
	slim_byte *fLockedMask;
};

SLIM_END_C_LINKAGE

#endif /*SLIM_OFFSCREEN_H*/

