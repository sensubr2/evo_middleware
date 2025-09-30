/*
	codec.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_H
#define SLIM_CODEC_H

SLIM_BEGIN_C_LINKAGE

/* config */

#ifdef STB_PATCHES_EXTERNALALIGNMENT
#define SLIM_WWWPIXMAP_SCANLINEALIGN	 waveGetPixmapAlignmentPeer()
#else /* !STB_PATCHES_EXTERNALALIGNMENT */

#ifndef SLIM_WWWPIXMAP_SCANLINEALIGN
#ifdef STB_PATCHES_227
#define SLIM_WWWPIXMAP_SCANLINEALIGN	16
#else
#define SLIM_WWWPIXMAP_SCANLINEALIGN	4
#endif /* STB_PATCHES_227 */
#endif

#endif /* STB_PATCHES_EXTERNALALIGNMENT */

#ifndef SLIM_WWWPIXMAP_MASKLINEALIGN
#define SLIM_WWWPIXMAP_MASKLINEALIGN	1
#endif

#ifdef STB_EXT_PIXMAP

slim_vhandle waveExtPixmapAllocPeer(slim_int in_size, slim_int in_height, slim_int in_width);
slim_bool waveExtPixmapReallocPeer(slim_vhandle in_handle, slim_int in_size);
void waveExtPixmapFreePeer(slim_vhandle in_handle);
void* waveExtPixmapLockPeer(slim_vhandle in_handle);
void waveExtPixmapUnlockPeer(slim_vhandle in_handle);
void* waveExtPixmapLocatePeer(slim_vhandle in_handle);
void waveExtPixmapUnlocatePeer(slim_vhandle in_handle);

#ifndef SLIM_WWWPIXMAP_HANDLE_ALLOC
#define SLIM_WWWPIXMAP_HANDLE_ALLOC(in_size, in_height, in_width) (waveExtPixmapAllocPeer(in_size, in_height, in_width))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_REALLOC
#define SLIM_WWWPIXMAP_HANDLE_REALLOC(in_handle, in_size) (waveExtPixmapReallocPeer((in_handle),(in_size)))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_FREE
#define SLIM_WWWPIXMAP_HANDLE_FREE(in_handle) (waveExtPixmapFreePeer(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_LOCK
#define SLIM_WWWPIXMAP_HANDLE_LOCK(in_handle) (waveExtPixmapLockPeer(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_UNLOCK
#define SLIM_WWWPIXMAP_HANDLE_UNLOCK(in_handle) (waveExtPixmapUnlockPeer(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_LOCATE
#define SLIM_WWWPIXMAP_HANDLE_LOCATE(in_handle) (waveExtPixmapLocatePeer(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_UNLOCATE
#define SLIM_WWWPIXMAP_HANDLE_UNLOCATE(in_handle) (waveExtPixmapUnlocatePeer(in_handle))
#endif

#else /* STB_EXT_PIXMAP */

#ifndef SLIM_WWWPIXMAP_HANDLE_ALLOC
#define SLIM_WWWPIXMAP_HANDLE_ALLOC(in_size) (slim_vhandle_alloc(in_size))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_REALLOC
#define SLIM_WWWPIXMAP_HANDLE_REALLOC(in_handle, in_size) (slim_vhandle_realloc((in_handle),(in_size)))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_FREE
#define SLIM_WWWPIXMAP_HANDLE_FREE(in_handle) (slim_vhandle_free(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_LOCK
#define SLIM_WWWPIXMAP_HANDLE_LOCK(in_handle) (slim_vhandle_lock(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_UNLOCK
#define SLIM_WWWPIXMAP_HANDLE_UNLOCK(in_handle) (slim_vhandle_unlock(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_LOCATE
#define SLIM_WWWPIXMAP_HANDLE_LOCATE(in_handle) (slim_vhandle_locate(in_handle))
#endif
#ifndef SLIM_WWWPIXMAP_HANDLE_UNLOCATE
#define SLIM_WWWPIXMAP_HANDLE_UNLOCATE(in_handle) (slim_vhandle_unlocate(in_handle))
#endif
#endif /* STB_EXT_PIXMAP */

/*
 * PixelMap
 */

enum {
	SLIM_WWWPIXMAP_TYPE_UNKNOWN,
	SLIM_WWWPIXMAP_RGB32,
	SLIM_WWWPIXMAP_ARGB32,
	SLIM_WWWPIXMAP_RGB32MASK,
	SLIM_WWWPIXMAP_RGB16,    /* Native Endian */
	SLIM_WWWPIXMAP_RGB16_RE, /* Reverse Endian */
	SLIM_WWWPIXMAP_ARGB16,	/* A(trans:1) R(5) G(5) B(5) */
	SLIM_WWWPIXMAP_ARGB16_RE,
	SLIM_WWWPIXMAP_RGB16MASK,
	SLIM_WWWPIXMAP_RGB16MASK_RE,
	SLIM_WWWPIXMAP_RGAB16,	/* R(5) G(5) A(opaque:1) B(5) */
	SLIM_WWWPIXMAP_RGB12,
	SLIM_WWWPIXMAP_ARGB12,
	SLIM_WWWPIXMAP_RGB12MASK,
	SLIM_WWWPIXMAP_RGB8,
	SLIM_WWWPIXMAP_ARGB8,
	SLIM_WWWPIXMAP_RGB8MASK,
	SLIM_WWWPIXMAP_RGB8_PAL216,
	SLIM_WWWPIXMAP_ARGB8_PAL216,
	SLIM_WWWPIXMAP_RGB8MASK_PAL216,
	SLIM_WWWPIXMAP_CLUTINDEX,
	SLIM_WWWPIXMAP_INDEX8,
	SLIM_WWWPIXMAP_INDEX4,
	SLIM_WWWPIXMAP_INDEX2,
	SLIM_WWWPIXMAP_INDEX1,
	SLIM_WWWPIXMAP_SPECIAL32,
	SLIM_WWWPIXMAP_SPECIAL32MASK,
	SLIM_WWWPIXMAP_SPECIAL16,
	SLIM_WWWPIXMAP_SPECIAL16MASK,
	SLIM_WWWPIXMAP_SPECIAL8,
	SLIM_WWWPIXMAP_SPECIAL8MASK,
	SLIM_WWWPIXMAP_TYPES
};

typedef struct TWWWPixelMap_ TWWWPixelMap;

/* resize algorithm */
enum {
	SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR = 0,
	SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT,
	SLIM_WWWPIXMAP_RESIZE_AVERAGE,
	SLIM_WWWPIXMAP_RESIZE_BILINEAR,
	SLIM_WWWPIXMAP_RESIZES
};
#define SLIM_WWWPIXMAP_RESIZE_SIMPLE SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR

typedef slim_int (*WWWPixelMap_DetermineResizeAlgorithmProc)(TWWWPixelMap *in_pixmap, slim_int in_resize_width, slim_int in_resize_height);

struct TWWWPixelMapClassGlobal_ {
	WWWPixelMap_DetermineResizeAlgorithmProc fDetermineResizeAlgorithmProc;
};
typedef struct TWWWPixelMapClassGlobal_ TWWWPixelMapClassGlobal;

typedef struct TWWWPixelMapClass_ TWWWPixelMapClass;
struct TWWWPixelMapClass_ {
	slim_int fPixelMapType;
	slim_int fBytesPerPixel;
	slim_bool (*fAllocPixelsProc)(TWWWPixelMap *self);
	void (*fFreePixelsProc)(TWWWPixelMap *self);
	void (*fFillRectTranspProc)(TWWWPixelMap *self, TRect *in_r);
	void (*fFillRectProc)(TWWWPixelMap *self, TRect *in_r, TColor in_color);
	void (*fCopyAllToSameTypeProc)(TWWWPixelMap *self, TWWWPixelMap *out_pixmap);
	void (*fCopyPartialToSameTypeProc)(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap);
	slim_bool (*fResizeProc)(TWWWPixelMap *self, slim_int in_width, slim_int in_height, TRect *in_dest_r, TWWWPixelMap *out_pixmap);
	void (*fBitBltToSameTypeProc)(TWWWPixelMap *self, slim_int in_src_x, slim_int in_src_y, TWWWPixelMap *out_pixmap, TRect *in_dest_r);
	slim_bool (*fOptimizeProc)(TWWWPixelMap *self, slim_int in_to_type);
	void (*fStretchBltToSameTypeProc)(TWWWPixelMap *self, TWWWPixelMap *out_pixmap, TRect *in_dest_r, TRect *in_clip_r);
	void (*fCopyAreaProc)(TWWWPixelMap *self, TRect *in_rect, slim_int in_dx, slim_int in_dy);
};

typedef struct TWWWPixelMapClassPool_ TWWWPixelMapClassPool;
struct TWWWPixelMapClassPool_ {
	TWWWPixelMapClassGlobal fPixelMapClassGlobal;
	TWWWPixelMapClass fPixelMapClassARGB32;
	TWWWPixelMapClass fPixelMapClassRGB32;
	TWWWPixelMapClass fPixelMapClassRGB32MASK;
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
	TWWWPixelMapClass fPixelMapClassRGB16MASK;
	TWWWPixelMapClass fPixelMapClassRGB16MASK_RE;
	TWWWPixelMapClass fPixelMapClassARGB16;
	TWWWPixelMapClass fPixelMapClassRGB16;
	TWWWPixelMapClass fPixelMapClassRGB16_RE;
	TWWWPixelMapClass fPixelMapClassRGAB16;
	
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	TWWWPixelMapClass fPixelMapClassARGB12;
#endif

	TWWWPixelMapClass fPixelMapClassRGB12MASK;
	TWWWPixelMapClass fPixelMapClassRGB12;
#endif
#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
	TWWWPixelMapClass fPixelMapClassRGB8MASK;
	TWWWPixelMapClass fPixelMapClassRGB8;
	TWWWPixelMapClass fPixelMapClassCLUTINDEX;
	TWWWPixelMapClass fPixelMapClassINDEX8;
#endif
#ifdef SLIM_CONFIG_PIXMAP_USE_SPECIAL
	TWWWPixelMapClass fPixelMapClassSPECIAL32MASK;
	TWWWPixelMapClass fPixelMapClassSPECIAL32;
#ifdef ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
	TWWWPixelMapClass fPixelMapClassSPECIAL16MASK;
	TWWWPixelMapClass fPixelMapClassSPECIAL16;
#endif
#ifdef SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
	TWWWPixelMapClass fPixelMapClassSPECIAL8MASK;
	TWWWPixelMapClass fPixelMapClassSPECIAL8;
#endif
#endif
};

#define SLIM_WWWPIXMAP_FLAG_NODATA			(0<<0)
#define SLIM_WWWPIXMAP_FLAG_HANDLE			(1<<0)
#define SLIM_WWWPIXMAP_FLAG_STATIC			(2<<0)
#define SLIM_WWWPIXMAP_FLAG_EXTERNALIZED	(3<<0)
#define SLIM_WWWPIXMAP_FLAG_DATAMASK		(3<<0)
#define SLIM_WWWPIXMAP_FLAG_DECODED			0x00000004
#define SLIM_WWWPIXMAP_FLAG_OPTIMIZED		0x00000008
#define SLIM_WWWPIXMAP_FLAG_ALLOPAQUE		0x00000010
#define SLIM_WWWPIXMAP_FLAG_TRANSPARENT		0x00000040 /* Ugh! */

#ifdef	ASE_SLIM_CONFIG_SUPPORT_ALPHA
#define SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA   0x00000080
#endif

typedef void *(*slim_wwwpixmap_externalized_lockunlock_pixel_proc)(slim_opaque in_userdata, void **out_mask, void **out_palette, slim_bool in_lock);

struct TWWWPixelMap_ {
	TWWWPixelMapClassPool *fPixelMapClassPool;
	TWWWPixelMapClass *fPixelMapClass;
	slim_int fPixelMapType;
	slim_int fPaletteType;
	slim_int fPixelMapFlag;
	slim_int fWidth, fHeight;
	slim_int fRowBytes, fMaskRowBytes;
	slim_int fValidLines;
	slim_int fDirtyLineStart, fDirtyLines;
	slim_int fDelayTime;	/* -1 .. infinite */
	union {
		struct {
			slim_vhandle fPixel;
			slim_vhandle fMask;
			slim_vhandle fPalette;
		} Handle;
		struct {
			void *fPixel;
			void *fMask;
			void *fPalette;
		} Static;
		struct {
			slim_opaque fUserData;
			slim_wwwpixmap_externalized_lockunlock_pixel_proc fLockUnlockPixelProc;
		} Externalized;
	} u;
};

/*
 * Image
 */

enum {
	SLIM_WWWIMAGE_SRC_RGB32,
	SLIM_WWWIMAGE_SRC_ARGB32,
	SLIM_WWWIMAGE_SRC_ARGB16,
#ifdef STB_PATCHES_125
	SLIM_WWWIMAGE_SRC_ARGB4444,
#endif
#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
	SLIM_WWWIMAGE_SRC_ARGB12,
#endif

	SLIM_WWWIMAGE_SRC_RGB8,
	SLIM_WWWIMAGE_SRC_A1RGB8,
	SLIM_WWWIMAGE_SRC_A8RGB8,
	SLIM_WWWIMAGE_SRC_CLUTINDEX,
	SLIM_WWWIMAGE_SRC_TYPES
};

/* Fix the gif animated issues using only one disposal method definition,
   FIX_TICKETID_2008121910000015_ANI_GIF*/
#if defined STB_PATCHES_108 || defined STB_EXT_IMAGE_DECODE
/* leave patch 108 activated, this allows us to use these definitions */
enum {
	SLIM_IMAGE_DisposalMethodUNDEF = -1,
	SLIM_IMAGE_DisposalMethodNoVisual,
	SLIM_IMAGE_DisposalMethodKeep,
	SLIM_IMAGE_DisposalMethodBackground,
	SLIM_IMAGE_DisposalMethodPrevious,
	SLIM_IMAGE_DisposalMethodLastValue
};
#endif /* STB_PATCHES_108 || STB_EXT_IMAGE_DECODE*/


typedef struct TWWWImageClass_ TWWWImageClass;
struct TWWWImageClass_ {
	struct {
		slim_int fNativePixelMapType;
	} fPixelMapTypeTo[SLIM_WWWPIXMAP_TYPES];
	slim_int fAnimationImageMaxLoops;
	TWWWPixelMapClassPool *fPixelMapClassPool;
};

typedef struct iTWWWImage_ iTWWWImage;
struct iTWWWImage_ {
	TWWWImageClass *fClass;
	slim_int fFlag;
	slim_int fFrames;
	slim_int fLoops;	/* -2 .. no animation, -1 .. unknown, 0 .. infinite */
	slim_int fWidth, fHeight;
	slim_int fCurFrame;
	slim_int fNextFrameExpire;
	slim_int fCurLoop;
	TWWWPixelMap fPixelMap0;
	slim_vhandle fPixelMapArray;
};
typedef struct iTWWWImage_ **TWWWImage;

/*
 * Decoder
 */

typedef struct iTImageDecoder_ **TImageDecoder;

typedef struct TImageDecoderClass_ TImageDecoderClass;
struct TImageDecoderClass_ {
	/* in_output_width and in_output_height are only hints. Decoders may ignore them. */
	slim_int (*fGetSizeProc)(void *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height);
	TImageDecoder (*fNewProc)(void *in_class);
	void (*fDeleteProc)(TImageDecoder in_decoder);
	slim_int (*fProgressProc)(TImageDecoder in_decoder, TWWWImage in_image, slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len, slim_int in_output_width, slim_int in_output_height);
	slim_int (*fSetClipRectProc)(TImageDecoder in_decoder, TRect *in_clip_rect);
	void (*fTidyFrameProc)(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame);
};

/*               */
/* image decoder */
/*               */

typedef struct iTImageDecoder_ iTImageDecoder;
struct iTImageDecoder_ {
	TImageDecoderClass *fClass;
};

#define SLIM_DECODER_SIGFRAMEBITS		(1 << (SLIM_POLL_SIGSHIFT + 1))


#ifdef	SLIM_CONFIG_USE_IMAGE_ENCODER
/*
 * Encoder
*/
typedef struct iTImageEncoder_ **TImageEncoder;
typedef struct TImageEncoderClass_ TImageEncoderClass;
struct TImageEncoderClass_ {
	TImageEncoder (*fNewProc)(void *);
	void (*fDeleteProc)(TImageEncoder);
	slim_int (*fProgressProc)(TImageEncoder self, TWWWImage in_image, slim_byte *out_buf, slim_int in_max_len, slim_int *out_written_len, slim_int in_max_stay);
};
/*               */
/* image encoder */
/*               */
typedef struct iTImageEncoder_ iTImageEncoder;
struct iTImageEncoder_ {
	TImageEncoderClass	*fClass ;
} ;

#endif /* SLIM_CONFIG_USE_IMAGE_ENCODER */
SLIM_END_C_LINKAGE
#endif
