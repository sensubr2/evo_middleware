/*
	slim_encoder_libpng.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* key */
/* libpng-encoder */

#include <slim/libcodec.h>

#ifdef	SLIM_CONFIG_USE_PNG_ENCODER

#include <ext/libpng/png.h>
/* New libpng already includes the setjmp.h header */
/*#include <setjmp.h>*/

#define	GetBits(x,b,l)	(( (x) >> ((b)+1-(l)) ) & ( ~((~0)<<(l)) ))

/*#define	ScaleBit_2to8(x)	(floor( ((x) * MAXOUTSAMPLE * 2 + MAXINSAMPLE)/(2*MAXINSAMPLE) ))*/


#define	ScaleBit_2to8(x)	((slim_byte)( ((x) * 255 * 2 + 3)/(2*3) ))
#define	ScaleBit_3to8(x)	((slim_byte)( ((x) * 255 * 2 + 7)/(2*7) ))
#define	ScaleBit_4to8(x)	((slim_byte)( ((x) * 255 * 2 + 15)/(2*15) ))
#define	ScaleBit_5to8(x)	((slim_byte)( ((x) * 255 * 2 + 31)/(2*31) ))
#define	ScaleBit_6to8(x)	((slim_byte)( ((x) * 255 * 2 + 63)/(2*63) ))

#define	MakeWord(x,y)	(((x)<<8)|(y))


struct TPNGImageEncoder_ {
	iTImageEncoder		fBase ;			/* base-class									*/
	slim_int			fStat ;			/* sequence statistic flag						*/
	slim_vhandle		fBptr ;			/* encoded-data buffer							*/
	slim_int			fBlen ;			/* encoded-data length							*/
	slim_int			fBsize ;		/* encode buffer size							*/
	png_structp			fPngPtr;		/* libpng structure								*/
	png_infop			fInfoPtr;		/* libpng info structure						*/
	slim_int			fEncodedLine ;	/* encoded-line count							*/
	slim_int			fRequestLine ;	/* requested-line per progress					*/
	slim_byte**			fImage ;		/* libpng-image buffer							*/
	slim_int			fImageLine ;	/* available line for libpng-image buffer		*/
	slim_int			fWidth ;		/* image width									*/
	slim_int			fHeight ;		/* image height									*/
	slim_int			fColorType ;	/* color type for LIBPNG						*/
	slim_int			fDepth ;		/* color depth for LIBPNG						*/

	jmp_buf				fJmpbuf ;		/* error info for setjmp/longjmp				*/ 
};

typedef	struct TPNGImageEncoder_	TPNGImageEncoder ;


/* encode sequence statistic flag */
enum {
	SLIM_PNG_STAT_NONE,
	SLIM_PNG_STAT_INIT,
	SLIM_PNG_STAT_HEAD,
	SLIM_PNG_STAT_BODY,
	SLIM_PNG_STAT_FIN,
	SLIM_PNG_STAT_DONE
} ;

#define	RESIZE_STEP			16				/* block-size for realloc(encode)				*/
#define	MAX_ENCODE_PIXELS	(128*128)		/* pixels for one encode(-1 for all pixels)		*/


#ifdef	SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
#define	MaskValue(x)	((slim_byte)(255-(x)))
#else
#define	MaskValue(x)	((slim_byte)(x))
#endif

static slim_int
TPNGImageEncoder_ConvARGB32(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
															TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +3       +2       +1       +0  */
	/*  COLOR    : AAAAAAAA:RRRRRRRR:GGGGGGGG:BBBBBBBB	*/
	slim_int	i, j ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			out_dest[i][j*4+0] = in_src[j*4+2] ;				/* R		*/
			out_dest[i][j*4+1] = in_src[j*4+1] ;				/* G		*/
			out_dest[i][j*4+2] = in_src[j*4+0] ;				/* B		*/
			out_dest[i][j*4+3] = MaskValue(in_src[j*4+3]) ;		/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB16MASK(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +1       +0	*/
	/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+1],in_src[j*2+0]) ;
			out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
			out_dest[i][j*4+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
			out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
			out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
		in_mask += in_pmap->fMaskRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB16MASK_RE(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +0       +1	*/
	/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+0],in_src[j*2+1]) ;
			out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
			out_dest[i][j*4+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
			out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
			out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
		in_mask += in_pmap->fMaskRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvARGB16(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +1       +0	*/
	/*  COLOR    : ARRRRRGG:GGGBBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+1],in_src[j*2+0]) ;
			out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,14,5)) ;	/* R		*/
			out_dest[i][j*4+1] = ScaleBit_5to8(GetBits(var,9,5)) ;	/* G		*/
			out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
			out_dest[i][j*4+3] = (slim_byte)((var&0x8000)?0:0xff) ;	/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGAB16(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +1       +0	*/
	/*  COLOR    : RRRRRGGG:GGABBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+1],in_src[j*2+0]) ;
			out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
			out_dest[i][j*4+1] = ScaleBit_5to8(GetBits(var,10,5)) ;	/* G		*/
			out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
			out_dest[i][j*4+3] = (slim_byte)((var&0x0020)?0xff:0) ;	/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB12MASK(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +1       +0	*/
	/*  COLOR    : XXXXRRRR:GGGGBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+1],in_src[j*2+0]) ;
			out_dest[i][j*4+0] = ScaleBit_4to8(GetBits(var,11,4)) ;	/* R		*/
			out_dest[i][j*4+1] = ScaleBit_4to8(GetBits(var,7,4)) ;	/* G		*/
			out_dest[i][j*4+2] = ScaleBit_4to8(GetBits(var,3,4)) ;	/* B		*/
			out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
		in_mask += in_pmap->fMaskRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB8MASK(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +0	*/
	/*  COLOR    : RRRGGGBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = in_src[j] ;
			out_dest[i][j*4+0] = ScaleBit_3to8(GetBits(var,7,3)) ;	/* R		*/
			out_dest[i][j*4+1] = ScaleBit_3to8(GetBits(var,4,3)) ;	/* G		*/
			out_dest[i][j*4+2] = ScaleBit_2to8(GetBits(var,1,2)) ;	/* B		*/
			out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
		}
		in_src += in_pmap->fRowBytes ;
		in_mask += in_pmap->fMaskRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB32(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +3       +2       +1       +0  */
	/*  COLOR    : XXXXXXXX:RRRRRRRR:GGGGGGGG:BBBBBBBB	*/
	slim_int	i, j ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			out_dest[i][j*3+0] = in_src[j*4+2] ;	/* R	*/
			out_dest[i][j*3+1] = in_src[j*4+1] ;	/* G	*/
			out_dest[i][j*3+2] = in_src[j*4+0] ;	/* B	*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB16(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +1       +0	*/
	/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+1],in_src[j*2+0]) ;
			out_dest[i][j*3+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
			out_dest[i][j*3+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
			out_dest[i][j*3+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB16_RE(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* pin_lt )
{
	/* SRC-IMAGE :       +0       +1	*/
	/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+0],in_src[j*2+1]) ;
			out_dest[i][j*3+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
			out_dest[i][j*3+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
			out_dest[i][j*3+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB12(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +1       +0	*/
	/*  COLOR    : XXXXRRRR:GGGGBBBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = MakeWord(in_src[j*2+1],in_src[j*2+0]) ;
			out_dest[i][j*3+0] = ScaleBit_4to8(GetBits(var,11,4)) ;	/* R		*/
			out_dest[i][j*3+1] = ScaleBit_4to8(GetBits(var,7,4)) ;	/* G		*/
			out_dest[i][j*3+2] = ScaleBit_4to8(GetBits(var,3,4)) ;	/* B		*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}


static slim_int
TPNGImageEncoder_ConvRGB8(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +0	*/
	/*  COLOR    : RRRGGGBB	*/
	slim_int	i, j ;
	slim_int	var ;
	for ( i=0 ; i < in_height ; i++ ) {
		for ( j=0 ; j < in_width ; j++ ) {
			var = in_src[j] ;
			out_dest[i][j*3+0] = ScaleBit_3to8(GetBits(var,7,3)) ;	/* R		*/
			out_dest[i][j*3+1] = ScaleBit_3to8(GetBits(var,4,3)) ;	/* G		*/
			out_dest[i][j*3+2] = ScaleBit_2to8(GetBits(var,1,2)) ;	/* B		*/
		}
		in_src += in_pmap->fRowBytes ;
	}
	return i ;
}



static slim_int
TPNGImageEncoder_ConvINDEX8(TPNGImageEncoder* self, slim_byte** out_dest, slim_byte* in_src, slim_int in_width, slim_int in_height,
														TWWWPixelMap* in_pmap, slim_byte* in_mask, slim_byte* in_plt )
{
	/* SRC-IMAGE :       +0	*/
	/*  COLOR    : IIIIIIII	*/
	slim_int	i, j ;
	slim_int	var ;

	switch (in_pmap->fPaletteType) {
	 case SLIM_WWWPIXMAP_ARGB32:
		/* PALETTE   :       +3       +2       +1       +0  */
		/*  COLOR    : AAAAAAAA:RRRRRRRR:GGGGGGGG:BBBBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				out_dest[i][j*4+0] = in_plt[in_src[j]*4+2] ;			/* R	*/
				out_dest[i][j*4+1] = in_plt[in_src[j]*4+1] ;			/* G	*/
				out_dest[i][j*4+2] = in_plt[in_src[j]*4+0] ;			/* B	*/
				out_dest[i][j*4+3] = in_plt[in_src[j]*4+3] ;			/* Alpha*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB16MASK:
		/* PALETTE   :       +1       +0	*/
		/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+1],in_plt[in_src[j]*2+0]) ;
				out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
				out_dest[i][j*4+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
				out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
				out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
			}
			in_src += in_pmap->fRowBytes ;
			in_mask += in_pmap->fMaskRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB16MASK_RE:
		/* PALETTE   :       +0       +1	*/
		/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+0],in_plt[in_src[j]*2+1]) ;
				out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
				out_dest[i][j*4+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
				out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
				out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
			}
			in_src += in_pmap->fRowBytes ;
			in_mask += in_pmap->fMaskRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_ARGB16:
		/* PALETTE   :       +1       +0	*/
		/*  COLOR    : ARRRRRGG:GGGBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+1],in_plt[in_src[j]*2+0]) ;
				out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,14,5)) ;	/* R		*/
				out_dest[i][j*4+1] = ScaleBit_5to8(GetBits(var,9,5)) ;	/* G		*/
				out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
				out_dest[i][j*4+3] = (slim_byte)((var&0x8000)?0:0xff) ;	/* Alpha	*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGAB16:
		/* PALETTE   :       +1       +0	*/
		/*  COLOR    : RRRRRGGG:GGABBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+1],in_plt[in_src[j]*2+0]) ;
				out_dest[i][j*4+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
				out_dest[i][j*4+1] = ScaleBit_5to8(GetBits(var,10,5)) ;	/* G		*/
				out_dest[i][j*4+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
				out_dest[i][j*4+3] = (slim_byte)((var&0x0020)?0xff:0) ;	/* Alpha	*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB12MASK:
		/* PALETTE   :       +1       +0	*/
		/*  COLOR    : XXXXRRRR:GGGGBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+1],in_plt[in_src[j]*2+0]) ;
				out_dest[i][j*4+0] = ScaleBit_4to8(GetBits(var,11,4)) ;	/* R		*/
				out_dest[i][j*4+1] = ScaleBit_4to8(GetBits(var,7,4)) ;	/* G		*/
				out_dest[i][j*4+2] = ScaleBit_4to8(GetBits(var,3,4)) ;	/* B		*/
				out_dest[i][j*4+3] = MaskValue(in_mask[j]) ;			/* Alpha	*/
			}
			in_src += in_pmap->fRowBytes ;
			in_mask += in_pmap->fMaskRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB32:
		/* PALETTE   :       +3       +2       +1       +0  */
		/*  COLOR    : XXXXXXXX:RRRRRRRR:GGGGGGGG:BBBBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				out_dest[i][j*3+0] = in_plt[in_src[j]*4+2] ;			/* R	*/
				out_dest[i][j*3+1] = in_plt[in_src[j]*4+1] ;			/* G	*/
				out_dest[i][j*3+2] = in_plt[in_src[j]*4+0] ;			/* B	*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB16:
		/* PALETTE   :       +1       +0	*/
		/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+1],in_plt[in_src[j]*2+0]) ;
				out_dest[i][j*3+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
				out_dest[i][j*3+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
				out_dest[i][j*3+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB16_RE:
		/* PALETTE   :       +0       +1	*/
		/*  COLOR    : RRRRRGGG:GGGBBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+0],in_plt[in_src[j]*2+1]) ;
				out_dest[i][j*3+0] = ScaleBit_5to8(GetBits(var,15,5)) ;	/* R		*/
				out_dest[i][j*3+1] = ScaleBit_6to8(GetBits(var,10,6)) ;	/* G		*/
				out_dest[i][j*3+2] = ScaleBit_5to8(GetBits(var,4,5)) ;	/* B		*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 case SLIM_WWWPIXMAP_RGB12:
		/* PALETTE   :       +1       +0	*/
		/*  COLOR    : XXXXRRRR:GGGGBBBB	*/
		for ( i=0 ; i < in_height ; i++ ) {
			for ( j=0 ; j < in_width ; j++ ) {
				var = MakeWord(in_plt[in_src[j]*2+1],in_plt[in_src[j]*2+0]) ;
				out_dest[i][j*3+0] = ScaleBit_4to8(GetBits(var,11,4)) ;	/* R		*/
				out_dest[i][j*3+1] = ScaleBit_4to8(GetBits(var,7,4)) ;	/* G		*/
				out_dest[i][j*3+2] = ScaleBit_4to8(GetBits(var,3,4)) ;	/* B		*/
			}
			in_src += in_pmap->fRowBytes ;
		}
		break ;

	 default:
		SLIM_ASSERT(slim_false) ;
		i = -1 ;
		break ;
	}

	return i ;
}


/*
***************************************************
*
* convert from TWWWImage(PIXMAP) to LIBPNG(RGBA)
*
***************************************************
*/

static slim_int
TPNGImageEncoder_Conv(TPNGImageEncoder* self,TWWWImage in_image)
{
	slim_int		line ;
	TWWWPixelMap*	pmap ;
	void*			mask ;
	void*			plt ;
	slim_byte*		pixel ;
	slim_int		pixel_byte ;
	/* get encode-line */
	line = (self->fHeight - self->fEncodedLine) ;
	if ( line > self->fRequestLine ) {
		line = self->fRequestLine ;
	}

	/* get pixel-bytes */
	switch (self->fColorType) {
	 case	PNG_COLOR_TYPE_RGB:
		pixel_byte = 3 ;
		break ;

	 case	PNG_COLOR_TYPE_RGBA:
		pixel_byte = 4 ;
		break ;

	 default:
		SLIM_ASSERT(slim_false) ;
		return -1 ;
	}

	/* get buffer for PNG(ROWS) */
	self->fImage = slim_memory_zeroalloc(sizeof(slim_byte*) * line) ;
	if ( !self->fImage ) {
		return -1 ;
	}

	/* get buffer for PNG(COLUMNS) */
	for ( self->fImageLine=0 ; self->fImageLine<line ; self->fImageLine++ ) {
		self->fImage[self->fImageLine] = slim_memory_alloc(pixel_byte * self->fWidth);
		if ( !self->fImage[self->fImageLine] ) {
			return -1 ;
		}
	}

	/* lock a pixmap */
	pmap = TWWWImage_LockPixelMap(in_image,0) ;
	pixel = (slim_byte*)TWWWPixelMap_LockPixel(pmap, &mask, &plt) ;

	/* modify buffer-address for pixel/mask */
	pixel += pmap->fRowBytes * self->fEncodedLine ;
	if ( mask ) {
		mask = (void*)(	(slim_byte*)mask + (pmap->fMaskRowBytes * self->fEncodedLine) ) ;
	}

	/* convert PIXMAP->PNG */
	switch (pmap->fPixelMapType) {
	 case SLIM_WWWPIXMAP_ARGB32:
		line = TPNGImageEncoder_ConvARGB32(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB16MASK:
		line = TPNGImageEncoder_ConvRGB16MASK(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB16MASK_RE:
		line = TPNGImageEncoder_ConvRGB16MASK_RE(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_ARGB16:
		line = TPNGImageEncoder_ConvARGB16(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGAB16:
		line = TPNGImageEncoder_ConvRGAB16(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB12MASK:
		line = TPNGImageEncoder_ConvRGB12MASK(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB8MASK:
		line = TPNGImageEncoder_ConvRGB8MASK(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB32:
		line = TPNGImageEncoder_ConvRGB32(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB16:
		line = TPNGImageEncoder_ConvRGB16(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB16_RE:
		line = TPNGImageEncoder_ConvRGB16_RE(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB12:
		line = TPNGImageEncoder_ConvRGB12(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_RGB8:
		line = TPNGImageEncoder_ConvRGB8(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 case SLIM_WWWPIXMAP_INDEX8:
		line = TPNGImageEncoder_ConvINDEX8(self,self->fImage,pixel,self->fWidth,self->fImageLine,pmap,mask,plt) ;
		break ;

	 default:
		SLIM_ASSERT(slim_false) ;
		line = -1 ;
		break ;
	}

	TWWWPixelMap_UnlockPixel(pmap) ;
	TWWWImage_UnlockPixelMap(in_image,0) ;

	return line ;
}

/*
***************************************************
*
* free buffer for LIBPNG(RGBx)
*
***************************************************
*/
static void
TPNGImageEncoder_DisposeConv(TPNGImageEncoder* self)
{
	slim_int		i ;
	if ( self->fImage ) {
		for (i=0;i<self->fImageLine ; i++) {
			slim_memory_free(self->fImage[i]) ;
		}
		slim_memory_free(self->fImage) ;
		self->fImage = slim_nil ;
	}
}


/*
***************************************************
*
* get LIBPNG-info from PIXMAP
*
***************************************************
*/
static	slim_bool
TPNGImageEncoder_PrepareEncode(TPNGImageEncoder* self,TWWWImage in_image)
{
	slim_int		clr ;
	TWWWPixelMap*	pmap ;
	slim_bool		ret ;
	/* lock a pixmap */
	pmap = TWWWImage_LockPixelMap(in_image,0) ;

	/* Check image width/height */
	if ( (pmap->fWidth <= 0 ) || (pmap->fHeight <= 0 ) ) {
		TWWWImage_UnlockPixelMap(in_image,0) ;
		return slim_false ;
	}

	/* get COLOR-TYPE for LIBPNG */
	ret = slim_true ;
	clr = 0 ;
	switch (pmap->fPixelMapType) {
	 case SLIM_WWWPIXMAP_ARGB32:
	 case SLIM_WWWPIXMAP_RGB16MASK:
	 case SLIM_WWWPIXMAP_RGB16MASK_RE:
	 case SLIM_WWWPIXMAP_ARGB16:
	 case SLIM_WWWPIXMAP_RGAB16:
	 case SLIM_WWWPIXMAP_RGB12MASK:
	 case SLIM_WWWPIXMAP_RGB8MASK:
		clr = PNG_COLOR_TYPE_RGBA ;
		break ;

	 case SLIM_WWWPIXMAP_RGB32:
	 case SLIM_WWWPIXMAP_RGB16:
	 case SLIM_WWWPIXMAP_RGB16_RE:
	 case SLIM_WWWPIXMAP_RGB12:
	 case SLIM_WWWPIXMAP_RGB8:
		clr = PNG_COLOR_TYPE_RGB ;
		break ;

	 case SLIM_WWWPIXMAP_INDEX8:
		/* if COLOR==INDEX8, check plaette-type */
		switch (pmap->fPaletteType) {
		 case SLIM_WWWPIXMAP_ARGB32:
		 case SLIM_WWWPIXMAP_RGB16MASK:
		 case SLIM_WWWPIXMAP_RGB16MASK_RE:
		 case SLIM_WWWPIXMAP_ARGB16:
		 case SLIM_WWWPIXMAP_RGAB16:
		 case SLIM_WWWPIXMAP_RGB12MASK:
			clr = PNG_COLOR_TYPE_RGBA ;
			break ;

		 case SLIM_WWWPIXMAP_RGB32:
		 case SLIM_WWWPIXMAP_RGB16:
		 case SLIM_WWWPIXMAP_RGB16_RE:
		 case SLIM_WWWPIXMAP_RGB12:
			clr = PNG_COLOR_TYPE_RGB ;
			break ;

		 default:
			SLIM_ASSERT(slim_false) ;
			ret = slim_false ;
			break ;
		}
		break ;

	 case SLIM_WWWPIXMAP_SPECIAL32:
	 case SLIM_WWWPIXMAP_SPECIAL32MASK:
	 case SLIM_WWWPIXMAP_SPECIAL16:
	 case SLIM_WWWPIXMAP_SPECIAL16MASK:
	 case SLIM_WWWPIXMAP_SPECIAL8:
	 case SLIM_WWWPIXMAP_SPECIAL8MASK:
	 default:
		SLIM_ASSERT(slim_false) ;
		ret = slim_false ;
		break ;
	}
	self->fColorType = clr ;
	self->fDepth = 8 ;

	/* get image width/height */
	self->fWidth = pmap->fWidth ;
	self->fHeight = pmap->fHeight ;

	TWWWImage_UnlockPixelMap(in_image,0) ;

	return ret ;
}


/*
**************************************************
*
* callback for encoded
*
**************************************************
*/
static void
PNGImageEncoder_Write(png_structp in_png_ptr, png_bytep in_data, png_size_t in_length)
{
	slim_int			b_size ;
	slim_byte*			b_ptr ;
	TPNGImageEncoder*	self = (TPNGImageEncoder*)png_get_io_ptr(in_png_ptr) ;

	/* if length==0, none op. */
	if ( !self->fBptr || (in_length==0) ) {
		return;
	}

	b_size = self->fBsize;
	/* check buffer-size */
	if ( !b_size || (b_size < (slim_int)(self->fBlen + in_length )) ) {
		/* if not enough, expand buffer-size */
		b_size = ((self->fBlen+in_length)/RESIZE_STEP+1)*RESIZE_STEP ;
		if ( slim_vhandle_realloc( self->fBptr, b_size ) == slim_false ) {
			png_error(in_png_ptr,(png_const_charp)(SLIM_T(""))) ;
			return ;
		}
		self->fBsize = b_size ; /* slim_vhandle_size(self->b_ptr) */ ;
	}

	/* append data to buffer */
	b_ptr = (slim_byte*)slim_vhandle_lock(self->fBptr) ;
	slim_memcpy(&(b_ptr[self->fBlen]),in_data,in_length) ;

	slim_vhandle_unlock(self->fBptr) ;
	self->fBlen += in_length ;
}


/*
**************************************************
*
* callback for flush
*
**************************************************
*/
static	void
PNGImageEncoder_Flush(png_structp in_png_ptr)
{
	/*TPNGImageEncoder*	self = (TPNGImageEncoder*)png_get_io_ptr(png_ptr); */
}


/*
**************************************************
*
* callback for ROW-COUNT
*
**************************************************
*/
static void
PNGImageEncoder_RowCallback(png_structp in_png_ptr, png_uint_32 in_row, int in_pass)
{
}


static void
PNGImageEncoder_Error(png_structp in_png_ptr, png_const_charp in_message)
{
	TPNGImageEncoder*	self = (TPNGImageEncoder*)png_get_io_ptr(in_png_ptr) ;
	longjmp(self->fJmpbuf, 1);
}

static void
PNGImageEncoder_Warnning(png_structp in_png_ptr, png_const_charp in_message)
{
	SLIM_DP(("PNG Warning : %s", in_message));
}



/*
*******************************************************************************
**
**	PNGImageEncoder_New
**
*******************************************************************************
*/
static TImageEncoder
PNGImageEncoder_New(void *in_class)
{
	slim_handle			h;
	TPNGImageEncoder	*self;

	h = slim_handle_alloc(sizeof(TPNGImageEncoder)) ;
	if (h == slim_nil) {
		return slim_nil ;
	}
	self = slim_handle_lock(h) ;

	self->fBase.fClass = in_class;
	self->fStat = SLIM_PNG_STAT_NONE ;			/* sequence statistic flag					*/
	self->fBptr = slim_nil ;					/* encoded-data buffer						*/
	self->fBlen = 0 ;							/* encoded-data length						*/
	self->fBsize = 0 ;							/* encode buffer size						*/
	self->fPngPtr = slim_nil ;					/* libpng structure							*/
	self->fInfoPtr = slim_nil ;					/* libpng info structure					*/
	self->fEncodedLine = 0 ;					/* encoded-line count						*/
	self->fRequestLine = 0 ;					/* requested-line per progress				*/
	self->fImage = slim_nil ;					/* libpng-image buffer						*/
	self->fImageLine = 0 ;						/* available line for libpng-image buffer	*/
	self->fWidth = 0 ;							/* image width								*/
	self->fHeight = 0 ;							/* image height								*/
	self->fColorType = PNG_COLOR_TYPE_RGB ;		/* color type for LIBPNG					*/
	self->fDepth = 0 ;							/* color depth for LIBPNG					*/

	slim_handle_unlock(h) ;
	return (TImageEncoder)h ;
}

static void
TPNGImageEncoder_Delete(TImageEncoder in_encoder)
{
	TPNGImageEncoder	*self;
	self = slim_handle_lock((slim_handle)in_encoder);

	/* free temporary buffer for encode */
	TPNGImageEncoder_DisposeConv(self) ;

	/* free libpng-buffer */
	if ( self->fPngPtr ) {
		png_destroy_write_struct(&self->fPngPtr, self->fPngPtr ? &self->fInfoPtr : (png_infopp)slim_nil) ;
	}

	/* free encoded-buffer */
	if ( self->fBptr ) {
		slim_vhandle_free(self->fBptr) ;
	}

	slim_handle_unlock((slim_handle)in_encoder);
	slim_handle_free((slim_handle)in_encoder);

}


/*
***********************************************************************************************
**
**	name		TPNGImageEncoder_ProgressOne
**
**	function	TPNGImageEncoder_ProgressOne(
**						TPNGImageEncoder* self			object
**						TWWWImage in_image				target image
**						slim_int in_size				max encode size
**						slim_int in_max_stay			stay time
**					)
**
**	return
**						SLIM_POLL_DONE            normal end
**						SLIM_POLL_ERROR            error end
**
************************************************************************************************
*/
static slim_int
TPNGImageEncoder_ProgressOne(TPNGImageEncoder* self, TWWWImage in_image, slim_int in_size, slim_int in_max_stay)
{
	slim_int			limittime ;
	slim_int			ret = SLIM_POLL_DONE ;

	limittime = slimGetTickCount() + in_max_stay ;

	/* regist error-handler for setjmp/longjmp */
	if (setjmp(self->fJmpbuf)) {
		/* If LIBPNG throw ERROR... */
		TPNGImageEncoder_DisposeConv(self) ;
		return SLIM_POLL_ERROR ;
	}

	for (;;) {
		/* sequence statistics */
		switch (self->fStat) {
		 /* init */
		 case	SLIM_PNG_STAT_NONE:
			self->fPngPtr = png_create_write_struct(PNG_LIBPNG_VER_STRING, slim_nil, slim_nil, slim_nil);
			if (self->fPngPtr == slim_nil) {
				ret = SLIM_POLL_ERROR ;
			}
			else {
				self->fInfoPtr = png_create_info_struct(self->fPngPtr);
				if (self->fInfoPtr == slim_nil) {
					png_destroy_write_struct(&self->fPngPtr, (png_infopp)slim_nil);
					self->fPngPtr = slim_nil ;
					ret = SLIM_POLL_ERROR ;
				}
				else {
					self->fStat = SLIM_PNG_STAT_INIT ;
				}
			}
			break ;

		 /* setup */
		 case	SLIM_PNG_STAT_INIT:
			if ( TPNGImageEncoder_PrepareEncode(self,in_image) == slim_false ) {
				ret = SLIM_POLL_ERROR ;
				break ;
			}
			/* regist error-handler */
			png_set_error_fn(self->fPngPtr, (png_voidp)self, PNGImageEncoder_Error, PNGImageEncoder_Warnning) ;
			/* regist callback for encode */
			png_set_write_fn(self->fPngPtr, self,PNGImageEncoder_Write,PNGImageEncoder_Flush);
			png_set_write_status_fn(self->fPngPtr, PNGImageEncoder_RowCallback);
			/* setup compression-flags */
			png_set_filter(self->fPngPtr, 0, PNG_ALL_FILTERS);
			png_set_compression_level(self->fPngPtr, Z_BEST_SPEED);
			/* setup image-info */
			png_set_IHDR(self->fPngPtr, self->fInfoPtr, self->fWidth, self->fHeight, self->fDepth, self->fColorType,
				PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
			self->fStat = SLIM_PNG_STAT_HEAD ;
			/* setup encode-lines for one progress */
			if ( MAX_ENCODE_PIXELS < 0 ) {
				self->fRequestLine = self->fHeight ;
			}
			else {
				self->fRequestLine = (MAX_ENCODE_PIXELS / self->fWidth) + 1 ;
				if ( self->fRequestLine > self->fHeight ) {
					self->fRequestLine = self->fHeight ;
				}
			}
			break ;
	
		 /* write header */
		 case	SLIM_PNG_STAT_HEAD:
			png_write_info(self->fPngPtr, self->fInfoPtr);
			png_write_flush(self->fPngPtr);
			self->fStat = SLIM_PNG_STAT_BODY ;
			break ;

		 /* write compressed image(ENCODE) */
		 case	SLIM_PNG_STAT_BODY:
			/* convert image */
			if ( TPNGImageEncoder_Conv(self,in_image) < 0 ) {
				TPNGImageEncoder_DisposeConv(self) ;
				ret = SLIM_POLL_ERROR ;
				break ;
			}
			if ( self->fImageLine == self->fHeight ) {
				/* encode for all-images */
				png_write_image(self->fPngPtr, self->fImage);
			}
			else {
				/* encode for partial-image */
				png_write_rows(self->fPngPtr, self->fImage, self->fImageLine);
			}
			png_write_flush(self->fPngPtr);
			self->fEncodedLine += self->fImageLine ;
			TPNGImageEncoder_DisposeConv(self) ;
			/* check whether all-image is encoded */
			if ( self->fEncodedLine >= self->fHeight ) {
				self->fStat = SLIM_PNG_STAT_FIN ;
			}
			break ;
		
		 /* finish */
		 case	SLIM_PNG_STAT_FIN:
			png_write_end(self->fPngPtr, self->fInfoPtr);
			TPNGImageEncoder_DisposeConv(self) ;
			png_destroy_write_struct(&self->fPngPtr, &self->fInfoPtr);
			self->fStat = SLIM_PNG_STAT_DONE ;
			break ;

		 /* done */
		 case	SLIM_PNG_STAT_DONE:
			break ;

		 default:
			SLIM_ASSERT(slim_false) ;
			break ;
		}

		/* sequence is end														*/
		/* error is occured														*/
		/* maxstay is over														*/
		/* encoded-size is exceeded user-buffer									*/
		/* If above, loop is end												*/
		if ( (self->fStat == SLIM_PNG_STAT_DONE) || (ret == SLIM_POLL_ERROR) ||
					(in_max_stay >= 0 && slimGetTickCount() - limittime > 0) || (self->fBlen >= in_size) ) {
			break ;
		}
	}

	return ret ;
}

/*
***********************************************************************************************
**
**	name		TPNGImageEncoder_Progress
**
**	function	TPNGImageEncoder_Progress(
**						TImageEncoder in_encoder		object
**						TWWWImage in_image				target image
**						slim_byte *out_buf				encoded data buffer
**						slim_int in_max_len				data buffer size
**						slim_int *out_written_len		encoded data length
**						slim_int in_max_stay			stay time
**					)
**
**	return
**				SLIM_POLL_DONE			normal end
**				SLIM_POLL_ERROR			error end
**				SLIM_POLL_CONTINUE		continue (data remained)
**
************************************************************************************************
*/
static slim_int
TPNGImageEncoder_Progress(TImageEncoder in_encoder, TWWWImage in_image, 
				slim_byte *out_buf, slim_int in_max_len, slim_int *out_written_len, slim_int in_max_stay)
{
	slim_int			ret ;
	TPNGImageEncoder	*self;


	SLIM_ASSERT( out_buf && out_written_len ) ;
	/* If output-buffer-size is 0, it's error */
	if ( in_max_len <= 0 ) {
		return SLIM_POLL_ERROR ;
	}

	self = slim_handle_lock((slim_handle)in_encoder);

	/* encoded-buffer is empty, alloc new buffer */
	if ( !self->fBptr ) {
		self->fBptr = slim_vhandle_alloc(1) ;
		if ( !self->fBptr ) {
			slim_handle_unlock((slim_handle)in_encoder);
			return SLIM_POLL_ERROR ;
		}
		self->fBlen = 0 ; /* encoded buffer-length */
		self->fBsize = slim_vhandle_size(self->fBptr) ; /* buffer size */
	}

	ret = SLIM_POLL_DONE ;
	if ( (self->fStat != SLIM_PNG_STAT_DONE) && (self->fBlen < in_max_len)  ) {
		/* encode op. */
		ret = TPNGImageEncoder_ProgressOne(self,in_image,in_max_len,in_max_stay) ;
	}

	/* If available data, data-copy */
	if ( (ret!=SLIM_POLL_ERROR) && (self->fBlen > 0) ) {
		slim_byte*	b_ptr ;
		slim_int	b_size ;
		b_ptr = (slim_byte*)slim_vhandle_lock(self->fBptr) ;
		b_size = SLIM_MIN(self->fBlen,in_max_len) ;
		slim_memcpy(out_buf,b_ptr,b_size) ;
		*out_written_len = b_size ;
		self->fBlen -= b_size ;
		slim_memmove(b_ptr,&b_ptr[b_size],self->fBlen) ;
		slim_vhandle_unlock(self->fBptr) ;
		if ( self->fBlen ) {
			if ( slim_vhandle_realloc(self->fBptr,self->fBlen) == slim_false ) {
				ret = SLIM_POLL_ERROR ;
			}
			else {
				self->fBsize = self->fBlen ;
			}
		}
		else {
			slim_vhandle_free(self->fBptr) ;
			self->fBptr = slim_nil ;
			self->fBsize = 0 ;
		}
	}

	if ( (ret == SLIM_POLL_DONE) && ((self->fStat != SLIM_PNG_STAT_DONE) || (self->fBlen > 0)) ) {
		ret = SLIM_POLL_CONTINUE ;
	}

	slim_handle_unlock((slim_handle)in_encoder);

	return ret ;

}


SLIM_API void
LIBPNGEncoder_Initialize(TLIBPNGEncoderClass *in_class)
{
	in_class->fBase.fNewProc = PNGImageEncoder_New;
	in_class->fBase.fDeleteProc = TPNGImageEncoder_Delete;
	in_class->fBase.fProgressProc = TPNGImageEncoder_Progress;
}


SLIM_API void
LIBPNGEncoder_Finalize(TLIBPNGEncoderClass *in_class)
{
}

#endif /* SLIM_CONFIG_USE_PNG_ENCODER */
