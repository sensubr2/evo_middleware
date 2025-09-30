/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_BASE_H
#define SII_BASE_H

#ifdef SII_CONFIG_USE_CONFIG_H
#ifndef SII_CONFIG_H
#include <sii/config.h>
#endif
#endif

#ifndef SII_CCCONFIG_H
#include <sii/ccconfig.h>
#endif

#ifndef SII_VERSION_H
#include <sii/version.h>
#endif

/*                     */
/* C/C++ compatibility */
/*                     */

#ifdef __cplusplus
#define SII_BEGIN_C_LINKAGE extern "C" {
#define SII_END_C_LINKAGE   }
#else
#define SII_BEGIN_C_LINKAGE
#define SII_END_C_LINKAGE
#endif

SII_BEGIN_C_LINKAGE

/*                           */
/* basic types and constants */
/*                           */

/* null pointer */

#define sii_nil SII_CCCONFIG_NIL

/* boolean */

typedef SII_CCCONFIG_UI32 sii_bool;
#define sii_false 0
#define sii_true (!sii_false)

/* integral types */

typedef SII_CCCONFIG_UI8JUST sii_byte;

typedef SII_CCCONFIG_SI32 sii_int;
typedef SII_CCCONFIG_SI16 sii_short;
typedef SII_CCCONFIG_SI8 sii_tiny;
typedef SII_CCCONFIG_UI32 sii_word;
typedef SII_CCCONFIG_UI16 sii_half;

/* integral types for optimization */

typedef SII_CCCONFIG_UIADDR sii_addr_word;
typedef SII_CCCONFIG_UICPU sii_cpu_word;
#define SII_CPU_BITS SII_CCCONFIG_UICPU_BITS

/* character and string */

typedef sii_byte sii_char;
#define SII_T(text_literal) ((sii_char *)(text_literal))
/* DEPRECATED: just for compatibility */
#define SII_C(char_literal) (char_literal)

/* wide character */

typedef sii_half sii_wchar;   /* Ugh!: need SII_CCCONFIG_UI16JUST ? */

/* opaque type */

struct sii_opaque_ {
    sii_int fDummy;
};
typedef struct sii_opaque_ *sii_opaque;

/* fixed-point number */

typedef sii_int sii_fixed_point;
#define SII_FIXED_POINT(numer,denom)   (((numer) * 256) / (denom))
#define SII_FIXED_POINT_INT(n)         ((n) / 256)
#define SII_FIXED_POINT_FRAC(n,mag)    (((n) < 0 ? -(-(n) % 256) : (n) % 256) * (mag) / 256)
#define SII_FIXED_POINT_NUMER(n)       (n)
#define SII_FIXED_POINT_DENOM(n)       (256)
#define SII_FIXED_POINT_FLOORED_INT(n) (((n) < 0 ? ((n) - 255) : (n)) / 256)
#define SII_FIXED_POINT_FLOOR(n)       (SII_FIXED_POINT_FLOORED_INT((n)) * 256)

typedef sii_int sii_fixed_point_h;
#define SII_FIXED_POINT_H(numer,denom)   (((numer) * 65536) / (denom))
#define SII_FIXED_POINT_H_INT(n)         ((n) / 65536)
#define SII_FIXED_POINT_H_FRAC(n,mag)    (((n) < 0 ? -(-(n) % 65536) : (n) % 65536) * (mag) / 65536)
#define SII_FIXED_POINT_H_NUMER(n)       (n)
#define SII_FIXED_POINT_H_DENOM(n)       (65536)
#define SII_FIXED_POINT_H_FLOORED_INT(n) (((n) < 0 ? ((n) - 65535) : (n)) / 65536)
#define SII_FIXED_POINT_H_FLOOR(n)       (SII_FIXED_POINT_H_FLOORED_INT((n)) * 65536)

typedef sii_int sii_decimal_fixed_point;
#define SII_DECIMAL_FIXED_POINT(numer,denom)   (((numer) * 1000) / (denom))
#define SII_DECIMAL_FIXED_POINT_INT(n)         ((n) / 1000)
#define SII_DECIMAL_FIXED_POINT_FRAC(n)        ((n) < 0 ? (-(-(n) % 1000)) : ((n) % 1000))
#define SII_DECIMAL_FIXED_POINT_NUMER(n)       (n)
#define SII_DECIMAL_FIXED_POINT_DENOM(n)       (1000)
#define SII_DECIMAL_FIXED_POINT_FIGURE         (3)
#define SII_DECIMAL_FIXED_POINT_FLOORED_INT(n) (((n) < 0 ? ((n) - 999) : (n)) / 1000)
#define SII_DECIMAL_FIXED_POINT_FLOOR(n)       (SII_DECIMAL_FIXED_POINT_FLOORED_INT((n)) * 1000)

typedef sii_int sii_fixed_point_q10;
#define SII_FIXED_POINT_Q10(numer,denom)   (((numer) * 1024) / (denom))
#define SII_FIXED_POINT_Q10_INT(n)         ((n) / 1024)
#define SII_FIXED_POINT_Q10_FRAC(n,mag)    (((n) < 0 ? -(-(n) % 1024) : (n) % 1024) * (mag) / 1024)
#define SII_FIXED_POINT_Q10_NUMER(n)       (n)
#define SII_FIXED_POINT_Q10_DENOM(n)       (1024)
#define SII_FIXED_POINT_Q10_FLOORED_INT(n) (((n) < 0 ? ((n) - 1023) : (n)) / 1024)
#define SII_FIXED_POINT_Q10_FLOOR(n)       (SII_FIXED_POINT_Q10_FLOORED_INT((n)) * 1024)

/* NOTE: Maybe these floor methods should use bit-wise operations for optimization.
 *       Currently, we don't use the oprations to avoid to depend the environments
 *       which represent the negative integers by two's complement. */

/* limit */

#define SII_INT_MIN    (-2147483647-1)
#define SII_INT_MAX    2147483647
#define SII_SHORT_MIN  (-32767-1)
#define SII_SHORT_MAX  32767
#define SII_TINY_MAX   127
#define SII_TINY_MIN   (-127-1)
#define SII_WORD_MAX   0xFFFFFFFF
#define SII_UINT_MAX   SII_WORD_MAX
#define SII_HALF_MAX   0xFFFF
#define SII_USHORT_MAX SII_HALF_MAX

/* cast operator (experimental) */

#define sii_down_cast(t, v) ((t)(v))
    /* conversion from a pointer to a base class to a pointer to a derived class */
#define sii_numeric_cast(t, v) ((t)(v))
    /* conversion with numerical format change (e.g. from a double value to an int value) */
#define sii_reint_cast(t, v) ((t)(v))
    /* possibly unsafe conversion without any bit change */
#define sii_reinterpret_cast(t, v) ((t)(v))
    /* OBSOLETE; just for compatibility */
#define sii_const_cast(t, v) ((t)(v))

/* misc */

typedef void *sii_object;

#define SII_CONST SII_CCCONFIG_CONST
#define SII_ROM SII_CONST

#define SII_PRIVATE static

#define sii_sizeof(type) ((sii_int)sizeof(type))

#ifdef SII_CONFIG_DEBUG
#ifdef STB_PATCHES_ST20
#define sii_enum(ident) typedef sii_int ident; enum
#else
#define sii_enum(ident) typedef enum SII_CONCAT(ident, _) ident; enum SII_CONCAT(ident, _)
#endif /* STB_PATCHES_ST20 */
#else
#ifdef _DOXYGEN
#define sii_enum(ident) typedef enum SII_CONCAT(ident, _) ident; enum SII_CONCAT(ident, _)
#else
#define sii_enum(ident) typedef sii_int ident; enum
#endif
#endif

/*                  */
/* peeker and poker */
/*                  */
/*
    SII_PEEK_nn_en_al(addr)
    SII_POKE_nn_en_al(addr,value)

    nn ... 16 | 32
    en ... NE | RE | LE | BE
           NE: native endian  RE: reverse endian  LE: little endian  BE: big endian
    al ... AL | UA
           AL: address is assumed to be aligned at (nn / 8).
           UA: address is not assumed to be aligned at (nn / 8).
*/
#define SII_PEEK_16_NE_AL(a) ((sii_half)SII_CCCONFIG_PEEK_16_NE_AL((a)))
#define SII_PEEK_16_NE_UA(a) ((sii_half)SII_CCCONFIG_PEEK_16_NE_UA((a)))
#define SII_PEEK_16_RE_AL(a) ((sii_half)SII_CCCONFIG_PEEK_16_RE_AL((a)))
#define SII_PEEK_16_RE_UA(a) ((sii_half)SII_CCCONFIG_PEEK_16_RE_UA((a)))
#define SII_PEEK_16_LE_AL(a) ((sii_half)SII_CCCONFIG_PEEK_16_LE_AL((a)))
#define SII_PEEK_16_LE_UA(a) ((sii_half)SII_CCCONFIG_PEEK_16_LE_UA((a)))
#define SII_PEEK_16_BE_AL(a) ((sii_half)SII_CCCONFIG_PEEK_16_BE_AL((a)))
#define SII_PEEK_16_BE_UA(a) ((sii_half)SII_CCCONFIG_PEEK_16_BE_UA((a)))
#define SII_PEEK_32_NE_AL(a) ((sii_word)SII_CCCONFIG_PEEK_32_NE_AL((a)))
#define SII_PEEK_32_NE_UA(a) ((sii_word)SII_CCCONFIG_PEEK_32_NE_UA((a)))
#define SII_PEEK_32_RE_AL(a) ((sii_word)SII_CCCONFIG_PEEK_32_RE_AL((a)))
#define SII_PEEK_32_RE_UA(a) ((sii_word)SII_CCCONFIG_PEEK_32_RE_UA((a)))
#define SII_PEEK_32_LE_AL(a) ((sii_word)SII_CCCONFIG_PEEK_32_LE_AL((a)))
#define SII_PEEK_32_LE_UA(a) ((sii_word)SII_CCCONFIG_PEEK_32_LE_UA((a)))
#define SII_PEEK_32_BE_AL(a) ((sii_word)SII_CCCONFIG_PEEK_32_BE_AL((a)))
#define SII_PEEK_32_BE_UA(a) ((sii_word)SII_CCCONFIG_PEEK_32_BE_UA((a)))

#define SII_POKE_16_NE_AL(a,v) SII_CCCONFIG_POKE_16_NE_AL((a),(sii_half)(v))
#define SII_POKE_16_NE_UA(a,v) SII_CCCONFIG_POKE_16_NE_UA((a),(sii_half)(v))
#define SII_POKE_16_RE_AL(a,v) SII_CCCONFIG_POKE_16_RE_AL((a),(sii_half)(v))
#define SII_POKE_16_RE_UA(a,v) SII_CCCONFIG_POKE_16_RE_UA((a),(sii_half)(v))
#define SII_POKE_16_LE_AL(a,v) SII_CCCONFIG_POKE_16_LE_AL((a),(sii_half)(v))
#define SII_POKE_16_LE_UA(a,v) SII_CCCONFIG_POKE_16_LE_UA((a),(sii_half)(v))
#define SII_POKE_16_BE_AL(a,v) SII_CCCONFIG_POKE_16_BE_AL((a),(sii_half)(v))
#define SII_POKE_16_BE_UA(a,v) SII_CCCONFIG_POKE_16_BE_UA((a),(sii_half)(v))
#define SII_POKE_32_NE_AL(a,v) SII_CCCONFIG_POKE_32_NE_AL((a),(sii_word)(v))
#define SII_POKE_32_NE_UA(a,v) SII_CCCONFIG_POKE_32_NE_UA((a),(sii_word)(v))
#define SII_POKE_32_RE_AL(a,v) SII_CCCONFIG_POKE_32_RE_AL((a),(sii_word)(v))
#define SII_POKE_32_RE_UA(a,v) SII_CCCONFIG_POKE_32_RE_UA((a),(sii_word)(v))
#define SII_POKE_32_LE_AL(a,v) SII_CCCONFIG_POKE_32_LE_AL((a),(sii_word)(v))
#define SII_POKE_32_LE_UA(a,v) SII_CCCONFIG_POKE_32_LE_UA((a),(sii_word)(v))
#define SII_POKE_32_BE_AL(a,v) SII_CCCONFIG_POKE_32_BE_AL((a),(sii_word)(v))
#define SII_POKE_32_BE_UA(a,v) SII_CCCONFIG_POKE_32_BE_UA((a),(sii_word)(v))

/*                */
/* utility macros */
/*                */

#define SII_MIN(x, y) ((x)<(y)?(x):(y))
#define SII_MAX(x, y) ((x)>(y)?(x):(y))
#define SII_ABS(n) ((n)>0?(n):-(n))
#define SII_POSITIVE_MOD(x, y) ((sii_int)((sii_word)(x)%(sii_word)(y)))
#define SII_POSITIVE_MOD_P2(x, y) ((sii_int)((sii_word)(x)&(sii_word)((y)-1)))

#define SII_ROUNDUP(x, y) ((((sii_word)(x)+((sii_word)(y)-1))/(sii_word)(y))*(sii_word)(y))
#define SII_ROUNDUP_P2(x, y) (((sii_word)(x)+(sii_word)(y)-1)&~(sii_word)((y)-1))
#define SII_ROUNDDOWN(x, y) ((sii_word)(x)/(sii_word)(y)*(sii_word)(y))
#define SII_ROUNDDOWN_P2(x, y) ((sii_word)(x)&~(sii_word)((y)-1))

#define SII_ROUNDUP_A_P2(x, y) ((void *)(((sii_addr_word)(x)+(sii_addr_word)(y)-1)&~(sii_addr_word)((y)-1)))
#define SII_ROUNDDOWN_A_P2(x, y) ((void *)((sii_addr_word)(x)&~(sii_addr_word)((y)-1)))

#define SII_POWEROF2(n) (((sii_word)(n)&(sii_word)((n)-1)) == 0)
#define SII_ADDRESSALIGN(addr, n) (((sii_addr_word)(addr)&(sii_addr_word)((n)-1)) == 0)

#define SII_HOWMANY(x, y) (((sii_word)(x)+((sii_word)(y)-1))/(sii_word)(y))
#define SII_OFFSETOF(type, field) ((sii_int)&(((type *)0)->field))
#define SII_ARRAYSIZE(name) (sii_sizeof(name)/sii_sizeof(name[0]))

#define SII_CONCAT(a, b) a##b

#define SII_FLAG_SET(var,flag,set)     ((set) ? ((var) |= (flag)) : ((var) &= ~(flag)))
#define SII_FLAG_ISSET(var,flag)       (((var) & (flag)) != 0)

#define SII_FLAG_OP(var,flag,val)  SII_FLAG_SET((var)->fFlag,(flag),(val))
#define SII_FLAG_CK(var,flag)      SII_FLAG_ISSET((var)->fFlag,(flag))

#define SII_PTR_BYTEDIFF(p, q) ((sii_int)(((sii_byte *)(p))-((sii_byte *)(q))))
#define SII_PTR_BYTEINCR(p, d) ((void *)((sii_byte *)(p)+(d)))
#define SII_PTR_BYTEDECR(p, d) ((void *)((sii_byte *)(p)-(d)))

/*                         */
/* commonly used constants */
/*                         */

/* bitflag */

#define SII_FLAG_NONE  0 /* means no bit flag is on */

#define SII_STREAM_READ        0x00000001
#define SII_STREAM_WRITE       0x00000002
#define SII_STREAM_READWRITE   (SII_STREAM_READ|SII_STREAM_WRITE)
#define SII_STREAM_CREATE      0x00000004
#define SII_STREAM_TRUNCATE    0x00000008
#define SII_STREAM_EXCLUSIVE   0x00000010

/* error */

enum {
    SII_E_OK                       = 0,
    SII_E_GENERIC                  = -1,
    SII_E_WOULDBLOCK               = -2,
    SII_E_IOSLEEP                  = -3,
    SII_E_TIMEDOUT                 = -4,
    SII_E_NOTFOUND                 = -5,
    SII_E_NOMEM                    = -6,
    SII_E_STRPIPE                  = -7,
    SII_E_INVAL                    = -8,
    SII_E_EOF              = -9,
    SII_E_NOTSUPPORTED             = -10,
    SII_E_FOUND                    = -11,
    SII_E_EXCEPTION                = -12,
    SII_E_enum_tail                = -13
};

/* progress state flags */

enum {
    SII_IDLE,
    SII_BUSY,
    SII_QUIT
};

/* seek */

enum {
    SII_SEEK_SET,
    SII_SEEK_CUR,
    SII_SEEK_END
};

/* direction */

enum {
    SII_UP,
    SII_DOWN,
    SII_LEFT,
    SII_RIGHT,
    SII_DIRECTIONS
};

/*               */
/* memory handle */
/*               */

struct sii_handle_ {
    sii_byte *fData;
};
typedef struct sii_handle_ *sii_handle;

struct sii_vhandle_ {
    sii_byte *fData;
};
typedef struct sii_vhandle_ *sii_vhandle;

/*     */
/* pix */
/*     */

struct sii_pix_ {
    sii_int dummy;
};

typedef struct sii_pix_ *sii_pix;

#define sii_pix_nil ((sii_pix)0)

/*                    */
/* memory crisis type */
/*                    */

sii_enum(FMemoryCrisis_TYPE) {
    FMemoryCrisis_TYPE_MINOR,
    FMemoryCrisis_TYPE_NORMAL,
    FMemoryCrisis_TYPE_FATAL,
    FMemoryCrisis_TYPE_Enums
};

/*                      */
/* offset - length pair */
/*                      */

struct sii_offlen_ {
    sii_int off;
    sii_int len;
};
typedef struct sii_offlen_ sii_offlen;

/* IP address */

sii_enum(sii_ip_addr_type) {
    SII_IP_ADDR_TYPE_ANY = 0,
    SII_IP_ADDR_TYPE_V4 = 4,
    SII_IP_ADDR_TYPE_V6 = 6,
    SII_IP_ADDR_TYPE_Enums
};

#define SII_IP_ADDR_LEN_V4 4
#define SII_IP_ADDR_LEN_V6 16

struct sii_ip_addr_ {
	sii_ip_addr_type fType;
	sii_byte fAddr[16];
};
typedef struct sii_ip_addr_ sii_ip_addr;

#define sii_ip_addr_get_len(addr)	\
	(((addr).fType == SII_IP_ADDR_TYPE_V4) ? SII_IP_ADDR_LEN_V4 : \
	 (((addr).fType == SII_IP_ADDR_TYPE_V6) ? SII_IP_ADDR_LEN_V6 : 0))
#define sii_ip_addr_eq(addr1, addr2) \
	(((addr1).fType == (addr2).fType) && (sii_memcmp((addr1).fAddr, (addr2).fAddr, sii_ip_addr_get_len(addr1)) == 0))

/*              */
/* debug macros */
/*              */

#ifdef SII_CONFIG_DEBUG
#define SII_D(tokens) tokens;
#define SII_DP(arg) sii_peer_debug_printf arg
#define SII_DPW(arg) sii_peer_debug_printf_w arg
#define SII_ASSERT(test) ((test) ? (void)0 : sii_peer_debug_assert_fail(#test, __FILE__, __LINE__, 0, 0))
#define SII_ASSERT_MSG(test,msg) ((test) ? (void)0 : sii_peer_debug_assert_fail(#test, __FILE__, __LINE__, 0, (msg)))
#define SII_ASSERT_INFO(test) ((test) ? (void)0 : sii_peer_debug_assert_fail(#test, __FILE__, __LINE__, 1, 0))
#define SII_ASSERT_TYPE(var,type) SII_ASSERT_MSG(sii_sizeof(var) == sii_sizeof(type), "Type mismatch.")
#define SII_VERIFY(test) SII_ASSERT(test)
#define SII_TRACE() SII_DP(("[Trace] %s:%d", __FILE__, __LINE__))
#define SII_TRACE_IF(exp) {if (exp) { SII_TRACE(); }}
#else
#define SII_D(tokens) ((void)0);
#define SII_DP(arg) ((void)0)
#define SII_DPW(arg) ((void)0)
#define SII_ASSERT(test) ((void)0)
#define SII_ASSERT_MSG(test,msg) ((void)0)
#define SII_ASSERT_INFO(test) ((void)0)
#define SII_ASSERT_TYPE(var,type) ((void)0)
#define SII_VERIFY(test) (test)
#define SII_TRACE() ((void)0)
#define SII_TRACE_IF(exp) ((void)0)
#endif

#define SII_IF_THEN(test, then) (!(test)||(then))

/*
 * for testing flag and enum
 */
#define SII_DETECT_DUPLICATED_FLAG(flags,len,err) \
{\
    sii_word result = 0;\
    sii_int i,j;\
    err = -1;\
    for (i=0; i<(len); i++){\
        if ((flags)[i] == 0) {\
            /* FLAG_NONE */\
            continue;\
        }\
        for (j=0; j<32; j++) {\
            if ((flags)[i] & (1 << j)) {\
                if ((flags)[i] != (1 << j)) {\
                    /* is not a bit flag */\
                    err = i;\
                    break;\
                }\
                break;\
            }\
        }\
        if (err != -1) break;\
        if ((result & (flags)[i]) != 0) {\
            /* already exists */\
            err = i;\
            break;\
        }\
        result |= (flags)[i];\
    }\
}

#define SII_DETECT_DUPLICATED_ENUM(enums,len,err) \
{\
    sii_int i,j;\
    err = -1;\
    for (i=0; i<(len); i++) {\
        for (j=i+1; j<(len); j++) {\
            if ((enums)[i] == (enums)[j]) {\
                /* duplicated enum */\
                err = j;\
                break;\
            }\
        }\
        if (err != -1) break;\
    }\
}

/*                  */
/* package init/fin */
/*                  */
sii_bool sii_package_all_initialize(void);
void sii_package_all_finalize(void);

SII_END_C_LINKAGE

#ifdef SII_CONFIG_DEBUG
#ifndef SII_PEER_DEBUG_H
#include <sii/peer_debug.h>
#endif
#endif

#endif /* SII_BASE_H */
