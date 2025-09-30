/*
	codec.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_H_PRIVATE
#define SLIM_CODEC_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*            */
/* www pixmap */
/*            */

/* pool */

/* TWWWPixelMap */
#define TWWWPixelMap_BytesPerPixel(self) ((self)->fPixelMapClass->fBytesPerPixel)


/* unsigned fixedpoint */
#ifndef SLIM_WWWPIXMAP_FIXEDPOINT_DENOMSHIFT
#define SLIM_WWWPIXMAP_FIXEDPOINT_DENOMSHIFT	16
#endif

typedef slim_word slim_pixmap_fixedpoint;

#define SLIM_WWWPIXMAP_FIXEDPOINT(numer,denom)	(((slim_word)(numer) << SLIM_WWWPIXMAP_FIXEDPOINT_DENOMSHIFT) / (slim_word)(denom))
#define SLIM_WWWPIXMAP_FIXEDPOINT_INT(n)			((slim_word)(n) >> SLIM_WWWPIXMAP_FIXEDPOINT_DENOMSHIFT)
#define SLIM_WWWPIXMAP_FIXEDPOINT_MUL(n1,n2)		(((slim_word)(n1) * (slim_word)(n2)) >> SLIM_WWWPIXMAP_FIXEDPOINT_DENOMSHIFT)
#define SLIM_WWWPIXMAP_FIXEDPOINT_IMUL(n,i)		((slim_word)(n) * (slim_word)(i))
#define SLIM_WWWPIXMAP_FIXEDPOINT_NUMER(n)		(n)
#define SLIM_WWWPIXMAP_FIXEDPOINT_DENOM			(1 << SLIM_WWWPIXMAP_FIXEDPOINT_DENOMSHIFT


/*           */
/* www image */
/*           */
#define SLIM_WWWIMAGE_FLAG_TERM_DATASHIFT    (0)
#define SLIM_WWWIMAGE_FLAG_TERM_SHOWLAST     (0<<0) /* Show the last frame after iterations */
#define SLIM_WWWIMAGE_FLAG_TERM_CEASEDISPLAY (1<<0) /* Cease display anything after iterations */
#define SLIM_WWWIMAGE_FLAG_TERM_SHOWFIRST    (2<<0) /* Show the first frame after iterations */
#define SLIM_WWWIMAGE_FLAG_TERM_DATAMASK     (3<<0)
#define SLIM_WWWIMAGE_FLAG_DECODED			0x00000004

#define WWWImage_NativePixelMapType(in_class, in_org_type) ((in_class)->fPixelMapTypeTo[(in_org_type)].fNativePixelMapType)

#define TWWWImage_Lock(self) ((iTWWWImage *)slim_handle_lock((slim_handle)(self)))
#define TWWWImage_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TWWWImage_Locate(self) ((iTWWWImage *)slim_handle_locate((slim_handle)(self)))
#define TWWWImage_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

SLIM_END_C_LINKAGE

#endif
