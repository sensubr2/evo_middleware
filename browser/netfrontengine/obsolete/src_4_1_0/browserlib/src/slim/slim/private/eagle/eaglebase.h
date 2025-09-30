/*
	eaglebase.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_EAGLE_BASE_H_PRIVATE
#define SLIM_EAGLE_BASE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_EAGLE

slim_int slim_eagle_compute_ret(slim_int in_cur_ret, slim_int in_new_ret);

/* little utility macros */
#define SLIM_CLAMP(val, min, max) SLIM_MIN((max), SLIM_MAX((min),(val)))
#define SLIM_EAGLE_OFFLEN_SET(offlen, _off, _len) {(offlen).off = (_off); (offlen).len = (_len);}

/*
 * opacity : not alpha value! 0 always means transparent
 */
#define SLIM_EAGLE_OPACITY_TRANSP (0)
#define SLIM_EAGLE_OPACITY_OPAQUE (255)

typedef slim_word slim_opacity;

/*
 *
 * fixed point number types
 *
 */

extern SLIM_ROM slim_fxp cSlim_fxp_zero;
extern SLIM_ROM slim_fxp cSlim_fxp_one;
extern SLIM_ROM slim_fxp cSlim_fxp_max;
extern SLIM_ROM slim_fxp cSlim_fxp_min;
extern SLIM_ROM slim_fxp cSlim_fxp_epsilon;
extern SLIM_ROM slim_fxp cSlim_fxp_safe_to_div;
extern SLIM_ROM slim_fxp cSlim_fxp_safe_to_square;
extern SLIM_ROM slim_fxp cSlim_fxp_safe_to_square_safe;

/* implementation */
#define slim_fxp_mul_x(ret, x, y) ((ret)->n = ((x).n*(y).n)/SLIM_FXP_PREC)
#define slim_fxp_div_x(ret, x, y) ((ret)->n = ((x).n*SLIM_FXP_PREC)/(y).n)
#define slim_fxp_muldiv_x(ret, x, y, z) ((ret)->n = ((x).n*(y).n)/(z.n))

extern SLIM_ROM slim_fxp cSlim_fxp_sqrt_table[];
extern SLIM_ROM slim_fxp cSlim_fxp_sqrt_small_limit;


/* 
 * API
 */
#define SLIM_FXP_SIZEOF(type) (sizeof(type)/sizeof(slim_fxp))

/* arithmetic */
#define SLIM_FXP_ADD(ret, x, y) ((ret).n = (x).n + (y).n)
#define SLIM_FXP_SUB(ret, x, y) ((ret).n = (x).n - (y).n)
#define SLIM_FXP_NEG(ret, x)    ((ret).n = -(x).n)
#define SLIM_FXP_ABS(ret, x) ((ret).n = SLIM_FXP_LT((x), cSlim_fxp_zero) ? -(x).n : (x).n)

#ifdef  SLIM_CONFIG_DEBUG
#define   SLIM_FXP_MUL(ret, x, y) slim_fxp_mul_check_x(&(ret), (x), (y))
#define   SLIM_FXP_DIV(ret, x, y) slim_fxp_div_check_x(&(ret), (x), (y))
#define   SLIM_FXP_MULDIV(ret, x, y, z) slim_fxp_muldiv_check_x(&(ret), (x), (y), (z))
#else   
#define   SLIM_FXP_MUL(ret, x, y) slim_fxp_mul_x(&(ret), (x),(y))
#define   SLIM_FXP_DIV(ret, x, y) slim_fxp_div_x(&(ret), (x),(y))
#define   SLIM_FXP_MULDIV(ret, x, y, z) slim_fxp_muldiv_x(&(ret), (x),(y),(z))
#endif/*SLIM_CONFIG_DEBUG*/

#define SLIM_FXP_MUL_SAFE(ret, x, y) slim_fxp_mul_safe_x(&(ret), (x), (y))
#define SLIM_FXP_DIV_SAFE(ret, x, y) slim_fxp_div_safe_x(&(ret), (x), (y))
#define SLIM_FXP_IMUL(ret, x, iy) ((ret).n = ((x).n*(iy)))
#define SLIM_FXP_IDIV(ret, x, iy) ((ret).n = ((x).n/(iy)))
#define SLIM_FXP_IMULDIV(ret, x, iy, iz) ((ret).n = (((x).n*(iy))/(iz)))
#define SLIM_FXP_MULDIV_SAFE(ret, x, y, z) slim_fxp_muldiv_safe_x(&(ret), (x), (y), (z))
#define SLIM_FXP_IMULDIV_SAFE(ret, x, iy, iz) slim_fxp_imuldiv_safe_x(&(ret), (x), (iy), (iz))
#define SLIM_FXP_SQRT(ret, x) slim_fxp_sqrt_x(&(ret), (x), cSlim_fxp_epsilon)

#ifdef SLIM_CONFIG_DEBUG
#define  SLIM_FXP_SQRT_SMALL(ret, x) silm_fxp_sqrt_small_check_x(&(ret), (x))
#else
#define  SLIM_FXP_SQRT_SMALL(ret, x) ((ret) = cSlim_fxp_sqrt_table[(x).n])
#endif

/* bit-shift */
#define SLIM_FXP_SLA(ret, x, iv) ((ret).n = (x).n << (iv))
#define SLIM_FXP_SRA(ret, x, iv) ((ret).n = (x).n >> (iv))

/* comparation */
#define SLIM_FXP_EQL(x, y) ((x).n == (y).n)
#define SLIM_FXP_EQL_ERR(x, y, e) slim_fxp_equals_err_x((x), (y), (e))
#define SLIM_FXP_EQL_INT(x, iy) ((x).n == (iy)*SLIM_FXP_PREC)
#define SLIM_FXP_GT(x, y)  ((x).n >  (y).n)
#define SLIM_FXP_GE(x, y)  ((x).n >= (y).n)
#define SLIM_FXP_LT(x, y)  ((x).n <  (y).n)
#define SLIM_FXP_LE(x, y)  ((x).n <= (y).n)
#define SLIM_FXP_GEZ(x) (0 <= (x).n) /* greater or equal to zero */
#define SLIM_FXP_LEZ(x) ((x).n <= 0) /* less or equal to zero */
#define SLIM_FXP_ABS_LT(x, r) ((-(r).n < (x).n) && ((x).n < (r).n))
#define SLIM_FXP_IS_INT(x) (0 == ((x.n) & SLIM_FXP_FRAC_MASK))

/* misc */
#define SLIM_FXP_PREC_LOG (8)
#define SLIM_ARITHMETIC_SHIFT(self, n) (((0 -(((slim_word)(self)) >> (SLIM_CONFIG_CC_UICPU_BITS - 1))) & ~(( 1 << (SLIM_CONFIG_CC_UICPU_BITS - (n))) - 1 )) | (((slim_word)(self)) >> (n)))
#define SLIM_FXP_ICEIL(self) ((self).n != SLIM_INT_MIN ? ( SLIM_ARITHMETIC_SHIFT(((self).n - 1), SLIM_FXP_PREC_LOG) + 1)  : 0xff800000)
#define SLIM_FXP_IFLOOR(self) ( SLIM_ARITHMETIC_SHIFT(((self).n), SLIM_FXP_PREC_LOG)) 
#define SLIM_FXP_FRAC(self) ((self).n)
#define SLIM_FXP_FLOOR(self, c) ((self).n = SLIM_FXP_INT(c)*SLIM_FXP_PREC)
#define SLIM_FXP_MIN(self, x, y) ((self).n = (x).n < (y).n ? (x).n : (y).n)
#define SLIM_FXP_MAX(self, x, y) ((self).n = (x).n < (y).n ? (y).n : (x).n)
#define SLIM_FXP_SAFE_TO_MUL(x, y) slim_fxp_safe_to_mul_x((x), (y))
#define SLIM_FXP_SAFE_TO_MUL_SAFE(x, y) slim_fxp_safe_to_mul_safe_x((x), (y))
#define SLIM_FXP_SAFE_TO_SQUARE(x) SLIM_FXP_SAFE_TO_MUL_SAFE((x), (x))
#define SLIM_FXP_SAFE_TO_DIV(x) SLIM_FXP_ABS_LT((x), cSlim_fxp_safe_to_div)
#define SLIM_FXP_SAFE_TO_SQRT(x) (SLIM_FXP_LE(cSlim_fxp_zero, x) && SLIM_FXP_LE(x, cSlim_fxp_safe_to_div)) /* obsolete ? */

#define SLIM_FXP_CLAMP(ret, val, min, max) ((ret).n = SLIM_CLAMP((val).n, (min).n, (max).n))

#define SLIM_FXP_NORMALIZED(x) (SLIM_FXP_LE(cSlim_fxp_zero, (x)) && SLIM_FXP_LE((x), cSlim_fxp_one))

extern SLIM_ROM slim_fxp_h cSlim_fxp_h_zero;
extern SLIM_ROM slim_fxp_h cSlim_fxp_h_one;
extern SLIM_ROM slim_fxp_h cSlim_fxp_h_max;
extern SLIM_ROM slim_fxp_h cSlim_fxp_h_epsilon;
extern SLIM_ROM slim_fxp_h cSlim_fxp_h_safe_to_div;

#define   slim_fxp_h_muldiv_x(x, a, b, c) ((x)->h = (((a).h*(b).h)/(c).h))
#define   slim_fxp_h_divmul_x(x, a, b, c) ((x)->h = (((a).h/(b).h)*(c).h))

/* for slim_double */
#define SLIM_FXP_D_PREC ((SLIM_FXP_PREC)*1.0)
#define SLIM_FXP_DOUBLE(self) ((slim_double)((self).n/SLIM_FXP_D_PREC))
#define SLIM_FXP_SET_DOUBLE(self, d) ((self).n = ((slim_int)((d)*SLIM_FXP_D_PREC)))

/* 
 * API
 */
/* arithmetic */
#define SLIM_FXP_H_ADD(ret, x, y) ((ret).h = (x).h + (y).h)
#define SLIM_FXP_H_SUB(ret, x, y) ((ret).h = (x).h - (y).h)
#define SLIM_FXP_H_NEG(ret, x)    ((ret).h = -(x).h)
#define SLIM_FXP_H_ABS(ret, x)  ((ret).h = SLIM_FXP_H_LT((x), cSlim_fxp_h_zero) ? -(x).h : (x).h)
#define SLIM_FXP_H_MUL(ret, x, y) slim_fxp_h_mul_x(&(ret), (x), (y))
#define SLIM_FXP_H_DIV(ret, x, y) slim_fxp_h_div_x(&(ret), (x), (y))
#define SLIM_FXP_H_IMUL(ret, x, iy) ((ret).h = ((x).h*(iy)))
#define SLIM_FXP_H_IDIV(ret, x, iy) ((ret).h = ((x).h/(iy)))
#define SLIM_FXP_H_MULDIV(ret, x, y, z) slim_fxp_h_muldiv_x(&(ret),(x),(y),(z))
#define SLIM_FXP_H_DIVMUL(ret, x, y, z) slim_fxp_h_divmul_x(&(ret),(x),(y),(z))

/* comparation */
#define SLIM_FXP_H_EQL(x, y) ((x).h == (y).h)
#define SLIM_FXP_H_EQL_INT(x, iy) ((x).h == (iy)*SLIM_FXP_H_PREC)
#define SLIM_FXP_H_GT(x, y)  ((x).h >  (y).h)
#define SLIM_FXP_H_GE(x, y)  ((x).h >= (y).h)
#define SLIM_FXP_H_LT(x, y)  ((x).h <  (y).h)
#define SLIM_FXP_H_LE(x, y)  ((x).h <= (y).h)
#define SLIM_FXP_H_GEZ(x) (0 <= (x).h) /* greater or equal to zero */
#define SLIM_FXP_H_ABS_LT(x, r) ((-(r).h < (x).h) && ((x).h < (r).h))

/* misc */
#define SLIM_FXP_H_INT(self) ((self).h/SLIM_FXP_H_PREC)
#define SLIM_FXP_SET_FXP_H(self, x) ((self).n = ((x).h/(SLIM_FXP_H_PREC/SLIM_FXP_PREC)))
#define SLIM_FXP_H_SAFE_TO_MUL(x) slim_fxp_h_safe_to_mul(x)
#define SLIM_FXP_H_SAFE_TO_DIV(x) SLIM_FXP_H_ABS_LT(x, cSlim_fxp_h_safe_to_div)

#define SLIM_FXP_H_CLAMP(ret, val, min, max) ((ret).h = SLIM_CLAMP((val).h, (min).h, (max).h))
#define SLIM_FXP_H_NORMALIZED(x) (SLIM_FXP_H_LE(cSlim_fxp_h_zero, (x)) && SLIM_FXP_H_LE((x), cSlim_fxp_h_one))

/* for slim_double */
#define SLIM_FXP_H_D_PREC ((SLIM_FXP_H_PREC)*1.0)
#define SLIM_FXP_H_DOUBLE(self) ((slim_double)((self).h/SLIM_FXP_H_D_PREC))
#define SLIM_FXP_H_SET_DOUBLE(self, d) ((self).h = ((slim_int)((d)*SLIM_FXP_H_D_PREC)))

/*
 * double range. precision is same : SLIM_FXP_PREC 
 */
struct slim_fxp_d_ {
	slim_int  hi; /* upper 31 bit + sign. */
	slim_word lo; /* lower 32 bit including 8bit fractional part  */
};
typedef struct slim_fxp_d_ slim_fxp_d;

extern SLIM_ROM slim_fxp_d cSlim_fxp_d_zero;
extern SLIM_ROM slim_fxp_d cSlim_fxp_d_one;
extern SLIM_ROM slim_fxp_d cSlim_fxp_d_max;
extern SLIM_ROM slim_fxp_d cSlim_fxp_d_safe;
extern SLIM_ROM slim_fxp_d cSlim_fxp_d_epsilon;
extern SLIM_ROM slim_fxp_d cSlim_fxp_d_least_bit;

/*
 * API
 */

/* convert from single precision, using sign expansion */
#define SLIM_FXP_D_SET(self, other) ((self) = (other))
#define SLIM_FXP_D_SET_INT(self, i) slim_fxp_d_set_int_x(&(self), (i))
#define SLIM_FXP_D_SET_FRAC(self, numer, denom) slim_fxp_d_set_frac_x((self), (numer), (denom))
#define SLIM_FXP_D_SET_FXP(self, fxp) {(self).lo = (slim_word)(fxp).n; (self).hi = 0 <= (fxp).n ? 0 : -1;}
#define SLIM_FXP_D_FXP(self, fxp) ((fxp).n = (slim_int)(self).lo)
/* arithmetic */
#define SLIM_FXP_D_NEG(self, x) slim_fxp_d_neg_x(&(self), (x))
#define SLIM_FXP_D_ADD(ret, x, y) slim_fxp_d_add_x(&(ret), (x), (y))
#define SLIM_FXP_D_SUB(ret, x, y) slim_fxp_d_sub_x(&(ret), (x), (y))
#define SLIM_FXP_D_MUL(ret, x, y) slim_fxp_d_mul_x(&(ret), (x), (y))
#define SLIM_FXP_D_FDIV(ret, x, fy) slim_fxp_d_div_x(&(ret), (x), (fy).n, (8))
#define SLIM_FXP_D_IMUL(ret, x, iy) slim_fxp_d_mul_int_x(&(ret), (x), (iy))
#define SLIM_FXP_D_IDIV(ret, x, iy) slim_fxp_d_div_x(&(ret), (x), (iy), (0))

/* bit-shift */
#define SLIM_FXP_D_SLA(ret, x, iy) slim_fxp_d_shift_x(&(ret), (x),  (iy))
#define SLIM_FXP_D_SRA(ret, x, iy) slim_fxp_d_shift_x(&(ret), (x), -(iy))

/* comparation */
#define SLIM_FXP_D_EQL(x, y) (((x).hi == (y).hi) && ((x).lo == (y).lo))
#define SLIM_FXP_D_GEZ(x)    (0 <= (x).hi) /* greater or equal to zero */



/*
 * tuple is a pair of number. represents a point, vector, dimension, etc.
 */
struct TFXPTuple_ {
	slim_fxp fX;
	slim_fxp fY;
};
typedef struct TFXPTuple_ TFXPTuple;

extern SLIM_ROM TFXPTuple cSlim_fxp_tuple_zero;
extern SLIM_ROM TFXPTuple cSlim_fxp_tuple_invalid;

/*
 * API 
 */
/* setter */
#define TFXPTuple_Set(self, x, y) {(self)->fX = (x); (self)->fY = (y);}
#define TFXPTuple_SetInt(self, ix, iy) { SLIM_FXP_SET_INT((self)->fX, (ix)); SLIM_FXP_SET_INT((self)->fY, (iy)); }
#define TFXPTuple_SetFrac(self, nx, dx, ny, dy) { SLIM_FXP_SET_FRAC((self)->fX, (nx), (dx)); SLIM_FXP_SET_FRAC((self)->fY, (ny), (dy)); }
#define TFXPTuple_SetTuple(self, in_src) {(self)->fX = (in_src)->fX; (self)->fY = (in_src)->fY;}
#define TFXPTuple_Clear(self) TFXPTuple_SetInt((self), 0, 0)

/* query */
#define TFXPTuple_Equals(self, other) (SLIM_FXP_EQL((self)->fX, (other)->fX) && SLIM_FXP_EQL((self)->fY, (other)->fY))
#define TFXPTuple_EqualsInt(self, ix, iy) (SLIM_FXP_EQL_INT((self)->fX, (ix)) && SLIM_FXP_EQL_INT((self)->fY, (iy)))
#define TFXPTuple_IsSafeToSquare(self) (SLIM_FXP_SAFE_TO_SQUARE((self)->fX) && SLIM_FXP_SAFE_TO_SQUARE((self)->fY))

/*
 * polygon vertex.
 */
struct TFXPVertex_ {
	TFXPTuple fPosition;
	TFXPTuple fNormal;
};
typedef struct TFXPVertex_ TFXPVertex;

#define TFXPVertex_Equals(self, other) \
        (TFXPTuple_Equals(&((self)->fPosition), &((other)->fPosition)) && \
		 TFXPTuple_Equals(&((self)->fNormal),   &((other)->fNormal)))


struct TFXPRect_ {
	slim_fxp fX;
	slim_fxp fY;
	slim_fxp fWidth;
	slim_fxp fHeight;
};
typedef struct TFXPRect_ TFXPRect;

#define TFXPRect_Copy(self, other) slim_memcpy((self), (other), sizeof(TFXPRect))


/*
 * tuple/vertex transformation.
 */
struct TFXPTransform_ {
	slim_fxp_h fValues[6];
};
typedef struct TFXPTransform_ TFXPTransform;

/* implementation */
#define TFXPTransform_SetX_Direct(self, i, j, x) ((self)->fValues[(i)*3+(j)] = (x))
#define TFXPTransform_GetX_Direct(self, i, j, x) ((*x) = (self)->fValues[(i)*3+(j)])
#define TFXPTransform_SetFXPX_Direct(self, i, j, x) SLIM_FXP_H_SET_FXP((self)->fValues[(i)*3+(j)], (x))
#define TFXPTransform_GetFXPX_Direct(self, i, j, x) SLIM_FXP_SET_FXP_H(*(x), (self)->fValues[(i)*3+(j)])
#define TFXPTransform_SetIntX_Direct(self, i, j, x) SLIM_FXP_H_SET_INT((self)->fValues[(i)*3+(j)], (x))

/*
 * API
 */
#define TFXPTransform_Clear(self) slim_memset((self), 0, sizeof(TFXPTransform))

#ifdef SLIM_CONFIG_DEBUG
#define TFXPTransform_Set(self, i, j, x) TFXPTransform_SetX_Checked((self), (i), (j), (x))
#define TFXPTransform_Get(self, i, j, x) TFXPTransform_GetX_Checked((self), (i), (j), (x))
#define TFXPTransform_SetFXP(self, i, j, x) TFXPTransform_SetFXPX_Checked((self), (i), (j), (x))
#define TFXPTransform_GetFXP(self, i, j, x) TFXPTransform_GetFXPX_Checked((self), (i), (j), (x))
#define TFXPTransform_SetInt(self, i, j, x) TFXPTransform_SetIntX_Checked((self), (i), (j), (x))
#else
#define TFXPTransform_Set(self, i, j, x) TFXPTransform_SetX_Direct((self), (i), (j), (x))
#define TFXPTransform_Get(self, i, j, x) TFXPTransform_GetX_Direct((self), (i), (j), (x))
#define TFXPTransform_SetFXP(self, i, j, x) TFXPTransform_SetFXPX_Direct((self), (i), (j), (x))
#define TFXPTransform_GetFXP(self, i, j, x) TFXPTransform_GetFXPX_Direct((self), (i), (j), (x))
#define TFXPTransform_SetInt(self, i, j, x) TFXPTransform_SetIntX_Direct((self), (i), (j), (x))
#endif

#define TFXPTransform_MapTuples(self, in_t, out_t, in_len) TFXPTransform_MapTuplesX((self), (in_t), (out_t), (in_len), slim_false)
#define TFXPTransform_MapTuplesSafe(self, in_t, out_t, in_len) TFXPTransform_MapTuplesX((self), (in_t), (out_t), (in_len), slim_true)
#define  TFXPTransform_InvertVector(self, in_t, out_t, len) TFXPTransform_InvertTuplesX((self), (in_t), (out_t), (len), slim_false)
#define  TFXPTransform_InvertPoint(self, in_t, out_t, len) TFXPTransform_InvertTuplesX((self), (in_t), (out_t), (len), slim_true)

/*
 *
 * path data structures, factory, iterator
 *
 */

enum {
	 SLIM_FXP_CODE_PATH_M = 0,
	 SLIM_FXP_CODE_PATH_Z,
	 SLIM_FXP_CODE_PATH_L,
	 SLIM_FXP_CODE_PATH_H,
	 SLIM_FXP_CODE_PATH_V,
	 SLIM_FXP_CODE_PATH_C,
	 SLIM_FXP_CODE_PATH_S,
	 SLIM_FXP_CODE_PATH_Q,
	 SLIM_FXP_CODE_PATH_T,
	 SLIM_FXP_CODE_PATH_A,
	 SLIM_FXP_CODE_TRFM_MATRIX,
	 SLIM_FXP_CODE_TRFM_TRANSLATE,
	 SLIM_FXP_CODE_TRFM_SCALE,
	 SLIM_FXP_CODE_TRFM_ROTATE,
	 SLIM_FXP_CODE_TRFM_SKEWX,
	 SLIM_FXP_CODE_TRFM_SKEWY,
	 SLIM_FXP_CODE_VERT,
	 SLIM_FXP_CODE_LENGTH,
	 SLIM_FXP_CODE_ARRAY,
	 SLIM_FXP_CODES
};


#define SLIM_FXP_CODE_FLAG_RELATIVE  0x0001 /* absolute (uppercases in code syntax) */
#define SLIM_FXP_CODE_FLAG_PERCENT_X  0x0002 /* "%" value */
#define SLIM_FXP_CODE_FLAG_PERCENT_Y  0x0004 /* "%" value */
#define SLIM_FXP_CODE_FLAG_PERCENT   (SLIM_FXP_CODE_FLAG_PERCENT_X|SLIM_FXP_CODE_FLAG_PERCENT_Y)
#define SLIM_FXP_CODE_FLAG_PERCENT_CIRCLE 0x0008

struct TFXPCodeClass_ {
	TLinearArray fItemArray;
	TLinearArray fParamArray;
	slim_int fItemArrayFreeList;
	slim_int fParamArrayFreeList;
};
typedef struct TFXPCodeClass_ TFXPCodeClass;

struct TFXPCode_ {
	slim_offlen fItemRange; /* range  in TFXPCodeClass::fItemArray */
};
typedef struct TFXPCode_ TFXPCode;

struct TFXPCodeItem_ {
	slim_half   fType;   /* SLIM_FXP_CODE_TYPE_* */
	slim_half   fFlag;   /* SLIM_FXP_CODE_FLAG_* */
	slim_int    fOffset; /* offset in TFXPCodeClass::fParamArray. */
	slim_int    fLength; /* length in TFXPCodeClass::fParamArray. */
};
typedef struct TFXPCodeItem_ TFXPCodeItem;

struct TFXPCodeSavePoint_ {
	slim_int fItemLength;
	slim_int fParamLength;
};
typedef struct TFXPCodeSavePoint_ TFXPCodeSavePoint;

struct TFXPCodeFreeBlock_ {
	slim_int fNext;
	slim_int fLen;
};
typedef struct TFXPCodeFreeBlock_ TFXPCodeFreeBlock;

/* API */
#define    TFXPCode_IsEmpty(code) ((code)->fItemRange.len <= 0)
#define    TFXPCode_SetEmpty(code) {(code)->fItemRange.len = -1; (code)->fItemRange.off = 0;}
#define    TFXPCode_Items(code) ((code)->fItemRange.len)

#ifndef SLIM_CONFIG_DEBUG
#define FXPCode_DebugPrint(cls,code) (slim_true)
#define FXPCode_DebugSize(cls) (0)
#endif

struct TFXPCodeBuilder_ {
	TFXPCodeClass* fCodeClass;
	slim_int       fItemOffset;
	TFXPCode*      fTarget;
	slim_bool      fError;
};
typedef struct TFXPCodeBuilder_ TFXPCodeBuilder;

/* API */
#define TFXPCodeBuilder_CodeClass(self) ((self)->fCodeClass)
#define TFXPCodeBuilder_Target(self) ((self)->fTarget)
#define TFXPCodeBuilder_HasError(self) ((self)->fError)
#define TFXPCodeBuilder_SetError(self) ((self)->fError = slim_true)

struct TFXPCodeParamAppend_ {
	slim_fxp* fHead;
	slim_int  fLength;
	slim_int  fWritten;
	slim_int  fReserved;
};
typedef struct TFXPCodeParamAppend_ TFXPCodeParamAppend;

#define TFXPCodeBuilder_AllocParamsX_Direct(self, append, len, buf) \
      { \
        *(buf) = (append)->fHead + ((append)->fLength + (append)->fWritten); \
        (append)->fWritten += (len); \
      }

#ifdef SLIM_CONFIG_DEBUG
#define TFXPCodeBuilder_AllocParams(self, append, len, buf) TFXPCodeBuilder_AllocParamsX_Checked((self), (append), (len), (buf))
#else
#define TFXPCodeBuilder_AllocParams(self, append, len, buf) TFXPCodeBuilder_AllocParamsX_Direct((self), (append), (len), (buf))
#endif

struct TFXPCodeIterator_ {
	TFXPCodeClass* fCodeClass;
	TFXPCode*      fCode;
	TFXPCodeItem*  fItemHead;
	slim_fxp*      fParamHead;
	slim_int       fItemIndex;
};
typedef struct TFXPCodeIterator_ TFXPCodeIterator;

/* impl */
#define TFXPCodeIterator_Item(self) (&((self)->fItemHead[(self)->fItemIndex]))

/* API */
#define TFXPCodeIterator_ItemType(self) (TFXPCodeIterator_Item(self)->fType)
#define TFXPCodeIterator_ItemFlag(self) (TFXPCodeIterator_Item(self)->fFlag)
#define TFXPCodeIterator_IsItemRelative(self) (TFXPCodeIterator_ItemFlag(self) & SLIM_FXP_CODE_FLAG_RELATIVE)
#define TFXPCodeIterator_ParamLength(self) (TFXPCodeIterator_Item(self)->fLength)
#define TFXPCodeIterator_Param(self) (&((self)->fParamHead[TFXPCodeIterator_Item(self)->fOffset]))

/*
 * build transform from code.
 * NOTE: 
 *   encapsulate transfrom accumulation 
 *   for future improvement of accuracy. you should not violate API protocol.
 */
struct TTransformBuilder_ {
	TFXPTransform* fTarget;
};
typedef struct TTransformBuilder_ TTransformBuilder;

#endif /*SLIM_CONFIG_USE_EAGLE*/

SLIM_END_C_LINKAGE

#endif/*SLIM_EAGLE_BASE_H_PRIVATE*/

