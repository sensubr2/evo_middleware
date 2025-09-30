/*
	slim_i18n_bidi.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_BIDI

#ifdef SLIM_CONFIG_DEBUG
/* #define SLIM_CONFIG_BIDI_DEBUG */
#endif

#ifdef SLIM_CONFIG_BIDI_DEBUG
#define SLIM_BIDI_DP(arg)	SLIM_DP(arg)
#define SLIM_BIDI_DPW(arg)	SLIM_DPW(arg)
#else
#define SLIM_BIDI_DP(arg)	((void)0)
#define SLIM_BIDI_DPW(arg)	((void)0)
#endif

#define SLIM_BIDI_MEMORY_ALLOC(size)	(slim_memory_alloc((size)))
#define SLIM_BIDI_MEMORY_FREE(ptr)		(slim_memory_free((ptr)))
#define SLIM_BIDI_HANDLE_ALLOC(size)	(slim_handle_alloc((size)))
#define SLIM_BIDI_HANDLE_FREE(hdl)		(slim_handle_free((hdl)))

#define SLIM_BIDI_ASSERT_TYPE(type)		\
	SLIM_ASSERT(						\
		(type) == SLIM_BIDI_TYPE_L   || \
		(type) == SLIM_BIDI_TYPE_R   || \
		(type) == SLIM_BIDI_TYPE_EN  || \
		(type) == SLIM_BIDI_TYPE_AN  || \
		(type) == SLIM_BIDI_TYPE_S   || \
		(type) == SLIM_BIDI_TYPE_WS  || \
		(type) == SLIM_BIDI_TYPE_ON  || \
		(type) == SLIM_BIDI_TYPE_AL  || \
		(type) == SLIM_BIDI_TYPE_ET  || \
		(type) == SLIM_BIDI_TYPE_ES  || \
		(type) == SLIM_BIDI_TYPE_CS  || \
		(type) == SLIM_BIDI_TYPE_NSM || \
		(type) == SLIM_BIDI_TYPE_LRE || \
		(type) == SLIM_BIDI_TYPE_LRO || \
		(type) == SLIM_BIDI_TYPE_RLE || \
		(type) == SLIM_BIDI_TYPE_RLO || \
		(type) == SLIM_BIDI_TYPE_PDF || \
		(type) == SLIM_BIDI_TYPE_BN  || \
		(type) == SLIM_BIDI_TYPE_B   || \
		(type) == SLIM_BIDI_TYPE_UNKNOWN)

#define SLIM_BIDI_MIN_LEVEL				0
#define SLIM_BIDI_MAX_LEVEL				64
#define SLIM_BIDI_EXPLICIT_MAX_LEVEL	61

#define SLIM_BIDI_IS_ODD(level)				((level) & 1)
#define SLIM_BIDI_EMBED_DIR(level)			(slim_byte)(SLIM_BIDI_IS_ODD(level) ? SLIM_BIDI_TYPE_R : SLIM_BIDI_TYPE_L)
#define SLIM_BIDI_LEAST_GREATER_ODD(level)	(SLIM_BIDI_IS_ODD(level) ? (level) + 2 : (level) + 1)
#define SLIM_BIDI_LEAST_GREATER_EVEN(leve)	(SLIM_BIDI_IS_ODD(level) ? (level) + 1 : (level) + 2)

struct TBiDiStateInfo_ {
	slim_byte fNextState;
	slim_byte fResolvedType;
	slim_byte fDeferredType;
	slim_byte fToBeResolved;
};
typedef struct TBiDiStateInfo_ TBiDiStateInfo;

SLIM_PRIVATE SLIM_ROM TBiDiStateInfo cSlim_BiDi_WeakInfo[SLIM_BIDI_WSTS][SLIM_BIDI_WEAK_PHASE_TYPES] = {
	/* SLIM_BIDI_WST_L */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_L,  SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_R */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_AL */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* ES  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_L_EN */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_EN_ET, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* ES  */ { SLIM_BIDI_WST_L_EN_XS, SLIM_BIDI_TYPE_ES, SLIM_BIDI_TYPE_NONE, 1 },
		/* CS  */ { SLIM_BIDI_WST_L_EN_XS, SLIM_BIDI_TYPE_CS, SLIM_BIDI_TYPE_NONE, 1 },
		/* NSM */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_L_AN */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_AN_CS, SLIM_BIDI_TYPE_CS, SLIM_BIDI_TYPE_NONE, 1 },
		/* NSM */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_R_EN */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_EN_ET, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* ES  */ { SLIM_BIDI_WST_R_EN_XS, SLIM_BIDI_TYPE_ES, SLIM_BIDI_TYPE_NONE, 1 },
		/* CS  */ { SLIM_BIDI_WST_R_EN_XS, SLIM_BIDI_TYPE_CS, SLIM_BIDI_TYPE_NONE, 1 },
		/* NSM */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_R_AN */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_AN_CS, SLIM_BIDI_TYPE_CS, SLIM_BIDI_TYPE_NONE, 1 },
		/* NSM */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_AL_XN */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN,SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* ES  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_AL_XN_CS, SLIM_BIDI_TYPE_CS, SLIM_BIDI_TYPE_NONE, 1 },
		/* NSM */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_L_N */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ {SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_R_N */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_AL_N */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* ES  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_L_ET */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_L, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_ON, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_WST_R_ET */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_EN, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_ON, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 },
		/* ES  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_WST_L_EN_ET */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_EN_ET, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_L_EN_ET, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_R_EN_ET */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_EN_ET, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 0 },
		/* NSM */ { SLIM_BIDI_WST_R_EN_ET, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 }
	},
	/* SLIM_BIDI_WST_L_EN_XS */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_L, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_ON, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_ON, 1 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 }
	},
	/* SLIM_BIDI_WST_L_AN_CS */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_L_EN, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* AN  */ { SLIM_BIDI_WST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_AN, 0 },
		/* S   */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_L_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_ON, 1 },
		/* ES  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 }
	},
	/* SLIM_BIDI_WST_R_EN_XS */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_EN, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_ON, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_ON, 1 },
		/* ES  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 }
	},
	/* SLIM_BIDI_WST_R_AN_CS */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_R_EN, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_ON, 0 },
		/* AN  */ { SLIM_BIDI_WST_R_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_AN, 0 },
		/* S   */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_R_ET, SLIM_BIDI_TYPE_ET, SLIM_BIDI_TYPE_ON, 1 },
		/* ES  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 }
	},
	/* SLIM_BIDI_WST_AL_XN_CS */
	{
		/* L   */ { SLIM_BIDI_WST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_ON, 0 },
		/* R   */ { SLIM_BIDI_WST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* EN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_AN, 0 },
		/* AN  */ { SLIM_BIDI_WST_AL_XN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_AN, 0 },
		/* S   */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_ON, 0 },
		/* WS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_ON, 0 },
		/* ON  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* AL  */ { SLIM_BIDI_WST_AL, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_ON, 0 },
		/* ET  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* ES  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* CS  */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 },
		/* NSM */ { SLIM_BIDI_WST_AL_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_ON, 0 }
	}
};

#define SLIM_BIDI_GET_WEAK_INFO(state, type)	(TBiDiStateInfo *)&cSlim_BiDi_WeakInfo[(state)][(type)]

SLIM_PRIVATE SLIM_ROM TBiDiStateInfo cSlim_BiDi_NeutralInfo[SLIM_BIDI_NSTS][SLIM_BIDI_NEUTRAL_PHASE_TYPES] = {
	/* SLIM_BIDI_NST_L */
	{
		/* L  */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R  */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN */ { SLIM_BIDI_NST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S  */ { SLIM_BIDI_NST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 1 },
		/* WS */ { SLIM_BIDI_NST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 1 },
		/* ON */ { SLIM_BIDI_NST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_NST_R */
	{
		/* L  */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R  */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S  */ { SLIM_BIDI_NST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 1 },
		/* WS */ { SLIM_BIDI_NST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 1 },
		/* ON */ { SLIM_BIDI_NST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_NST_L_AN */
	{
		/* L  */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R  */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN */ { SLIM_BIDI_NST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S  */ { SLIM_BIDI_NST_L_AN_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 1 },
		/* WS */ { SLIM_BIDI_NST_L_AN_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 1 },
		/* ON */ { SLIM_BIDI_NST_L_AN_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_NST_L_N */
	{
		/* L  */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_L, 0 },
		/* R  */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_E, 0 },
		/* EN */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_L, 0 },
		/* AN */ { SLIM_BIDI_NST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_E, 0 },
		/* S  */ { SLIM_BIDI_NST_L_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 1 },
		/* WS */ { SLIM_BIDI_NST_L_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 1 },
		/* ON */ { SLIM_BIDI_NST_L_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_NST_R_N */
	{
		/* L  */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_E, 0 },
		/* R  */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_R, 0 },
		/* EN */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_EN, SLIM_BIDI_TYPE_R, 0 },
		/* AN */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_R, 0 },
		/* S  */ { SLIM_BIDI_NST_R_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 1 },
		/* WS */ { SLIM_BIDI_NST_R_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 1 },
		/* ON */ { SLIM_BIDI_NST_R_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 1 }
	},
	/* SLIM_BIDI_NST_L_AN_N */
	{
		/* L  */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* R  */ { SLIM_BIDI_NST_R, SLIM_BIDI_TYPE_R, SLIM_BIDI_TYPE_NONE, 0 },
		/* EN */ { SLIM_BIDI_NST_L, SLIM_BIDI_TYPE_L, SLIM_BIDI_TYPE_NONE, 0 },
		/* AN */ { SLIM_BIDI_NST_L_AN, SLIM_BIDI_TYPE_AN, SLIM_BIDI_TYPE_NONE, 0 },
		/* S  */ { SLIM_BIDI_NST_L_AN_N, SLIM_BIDI_TYPE_S, SLIM_BIDI_TYPE_NONE, 1 },
		/* WS */ { SLIM_BIDI_NST_L_AN_N, SLIM_BIDI_TYPE_WS, SLIM_BIDI_TYPE_NONE, 1 },
		/* ON */ { SLIM_BIDI_NST_L_AN_N, SLIM_BIDI_TYPE_ON, SLIM_BIDI_TYPE_NONE, 1 }
	}
};

#define SLIM_BIDI_GET_NEUTRAL_INFO(state, type)	(TBiDiStateInfo *)&cSlim_BiDi_NeutralInfo[(state)][(type)]

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_BiDi_ImplicitDelta[SLIM_BIDI_IMPLICIT_PHASE_TYPES][2] = {
	/* L  */ { 0, 1 },
	/* R  */ { 1, 0 },
	/* EN */ { 2, 1 },
	/* AN */ { 2, 1 }
};

#define SLIM_BIDI_GET_IMPLICIT_DELTA(type, level)	cSlim_BiDi_ImplicitDelta[(type)][(level) & 1]

/* utility */

static slim_bool
BiDi_PrepareChars0(slim_byte *in_text, slim_int in_len, slim_int in_charset,
				   slim_int in_chars, TBiDiChar *out_bidi_char, slim_int *out_flag)
{
	slim_byte *p;
	slim_int flag;
	slim_int i, rest;
	slim_int bytes, err;
	TI18NCharLenInfo info;
	TBiDiProperty property;

	flag = SLIM_FLAG_NONE;

	TI18NCharLenInfo_Init(&info, in_charset);

	p = in_text;
	rest = in_len;

	for (i = 0; i < in_chars; i++) {
		bytes = slim_i18n_fastcharlen(p, rest, &info);
		if (bytes == 0) {
			/* invalid or unsupported character */
			return slim_false;
		}
		bytes = SLIM_ABS(bytes);

		err = slimBiDiGetPropertyPeer(p, bytes, in_charset, &property);
		if (err != SLIM_E_OK) {
			/* invalid or unsupported character */
			return slim_false;
		}

		SLIM_BIDI_ASSERT_TYPE(property.fType);

		if (property.fType == SLIM_BIDI_TYPE_UNKNOWN) {
			/*
			 * Unsupported character.
			 * We treat such a character as left-to-right character
			 * and no mirrored character.
			 */
			property.fType = SLIM_BIDI_TYPE_L;
			property.fMirror = 0;
		}

		flag |= 1 << property.fType;

		out_bidi_char[i].fPtr = p;
		out_bidi_char[i].fBytes = (slim_byte)bytes;
		out_bidi_char[i].fLevel = 0;
		out_bidi_char[i].fType = property.fType;
		out_bidi_char[i].fResolvedType = property.fType;
		out_bidi_char[i].fMirror = property.fMirror;

		SLIM_SS_FORWARD(p, rest, bytes);
		SLIM_ASSERT(rest >= 0);
	}

	SLIM_ASSERT(rest == 0);

	if (out_flag != slim_nil) {
		*out_flag |= flag;
	}

	return slim_true;
}

static slim_int
TBiDiText_GetReverseText0(TBiDiText *self, slim_byte *out_text)
{
	slim_byte *char_ptr;
	slim_int i, j, charset;
	slim_int bytes, char_bytes;
	TBiDiChar *bidi_char;

	bytes = 0;
	charset = self->fCharSet;
	bidi_char = self->fChar;
	i = self->fChars - 1;
	if (out_text == slim_nil) {
		while (i >= 0) {
			if (bidi_char[i].fMirror) {
				bytes = slimBiDiGetMirroredCharPeer(
					bidi_char[i].fPtr, bidi_char[i].fBytes, charset, slim_nil);
			} else {
				bytes = bidi_char[i].fBytes;
			}
			i--;
		}
	} else {
		while (i >= 0) {
			if (bidi_char[i].fMirror) {
				bytes += slimBiDiGetMirroredCharPeer(
					bidi_char[i].fPtr, bidi_char[i].fBytes, charset, out_text + bytes);
			} else {
				char_bytes = bidi_char[i].fBytes;
				char_ptr = bidi_char[i].fPtr;
				for (j = 0; j < char_bytes; j++) {
					out_text[bytes++] = char_ptr[j];
				}
			}
			i--;
		}
	}

	return bytes;
}

static slim_int
TBiDiLine_GetDisplayText0(TBiDiLine *self, slim_byte *out_text)
{
	slim_int i, j, index;
	slim_int chars, bytes;
	slim_int char_bytes;
	slim_int charset;
	slim_int *map;
	slim_byte *char_ptr;
	TBiDiChar *bidi_char;

	chars = self->fDisplayChars;
	bidi_char = self->fBase.fChar;
	charset = self->fBase.fCharSet;
	map = self->fDispToLogMap;

	bytes = 0;
	if (out_text == slim_nil) {
		for (i = 0; i < chars; i++) {
			index = map[i];
			SLIM_ASSERT(index >= 0);
			SLIM_ASSERT(index < self->fBase.fChars);
			if (bidi_char[index].fMirror) {
				char_bytes = slimBiDiGetMirroredCharPeer(
					bidi_char[index].fPtr, bidi_char[index].fBytes, charset, slim_nil);
			} else {
				char_bytes = bidi_char[index].fBytes;
			}
			SLIM_ASSERT(char_bytes > 0);
			bytes += char_bytes;
		}
	} else {
		for (i = 0; i < chars; i++) {
			index = map[i];
			SLIM_ASSERT(index >= 0);
			SLIM_ASSERT(index < self->fBase.fChars);
			if (bidi_char[index].fMirror) {
				bytes += slimBiDiGetMirroredCharPeer(
					bidi_char[index].fPtr, bidi_char[index].fBytes, charset, out_text + bytes);
			} else {
				char_bytes = bidi_char[index].fBytes;
				char_ptr = bidi_char[index].fPtr;
				for (j = 0; j < char_bytes; j++) {
					out_text[bytes++] = char_ptr[j];
				}
			}
		}
	}

	return bytes;
}

#ifdef SLIM_CONFIG_BIDI_PEER_CHARSET

static slim_bool
BiDi_PrepareChars1(slim_byte *in_text, slim_int in_len, slim_int in_charset,
				   slim_int in_chars, TBiDiChar *out_bidi_char, slim_int *out_flag)
{
	slim_bool result;
	slim_byte *p, *buf, *tmp;
	slim_int flag;
	slim_int i, rest, tmp_len;
	slim_int bytes, bytes2, err;
	slim_split_ss ss;
	TI18NCharLenInfo info, info2;
	TBiDiProperty property;

	flag = SLIM_FLAG_NONE;
	result = slim_false;
	SLIM_SPLIT_SS_SET(ss, in_text, in_len);

	/* We convert in_text at once in order to speed up. */
	tmp_len = CharSet_Convert(slim_nil, &ss, SLIM_CONFIG_BIDI_PEER_CHARSET, in_charset);
	if (tmp_len <= 0) {
		return slim_false;
	}
	buf = SLIM_BIDI_MEMORY_ALLOC(tmp_len);
	if (buf == slim_nil) {
		return slim_false;
	}
	tmp_len = CharSet_Convert(buf, &ss, SLIM_CONFIG_BIDI_PEER_CHARSET, in_charset);
	if (tmp_len <= 0) {
		goto end;
	}
	tmp = buf;

	TI18NCharLenInfo_Init(&info, in_charset);
	TI18NCharLenInfo_Init(&info2, SLIM_CONFIG_BIDI_PEER_CHARSET);

	p = in_text;
	rest = in_len;

	for (i = 0; i < in_chars; i++) {
		bytes = slim_i18n_fastcharlen(p, rest, &info);
		bytes2 = slim_i18n_fastcharlen(tmp, tmp_len, &info2);
		if (bytes == 0 || bytes2 == 0) {
			/* invalid or unsupported character */
			goto end;
		}
		bytes = SLIM_ABS(bytes);
		bytes2 = SLIM_ABS(bytes2);

		err = slimBiDiGetPropertyPeer(tmp, bytes2, SLIM_CONFIG_BIDI_PEER_CHARSET, &property);
		if (err != SLIM_E_OK) {
			/* invalid or unsupported character */
			goto end;
		}

		SLIM_BIDI_ASSERT_TYPE(property.fType);

		if (property.fType == SLIM_BIDI_TYPE_UNKNOWN) {
			/*
			 * Unsupported character.
			 * We treat such a character as left-to-right character
			 * and no mirrored character.
			 */
			property.fType = SLIM_BIDI_TYPE_L;
			property.fMirror = 0;
		}

		flag |= 1 << property.fType;

		out_bidi_char[i].fPtr = p;
		out_bidi_char[i].fBytes = (slim_byte)bytes;
		out_bidi_char[i].fLevel = 0;
		out_bidi_char[i].fType = property.fType;
		out_bidi_char[i].fResolvedType = property.fType;
		out_bidi_char[i].fMirror = property.fMirror;

		SLIM_SS_FORWARD(p, rest, bytes);
		SLIM_SS_FORWARD(tmp, tmp_len, bytes2);

		if (rest <= 0) {
			SLIM_ASSERT(rest >= 0);
			SLIM_ASSERT(tmp_len >= 0);
			break;
		}
	}

	if (out_flag != slim_nil) {
		*out_flag |= flag;
	}

	result = slim_true;

end:
	SLIM_BIDI_MEMORY_FREE(buf);

	return result;
}

static slim_int
TBiDiChar_Bytes1(TBiDiChar *self, slim_int in_charset)
{
	slim_int bytes, read_bytes;
	slim_byte buf1[SLIM_I18NCHAR_MAXBUFLEN];
	slim_byte buf2[SLIM_I18NCHAR_MAXBUFLEN];

	if (self->fMirror) {
		bytes = slimI18NConvertCustom(buf1, self->fPtr, self->fBytes,
			SLIM_CONFIG_BIDI_PEER_CHARSET, in_charset, &read_bytes);
		SLIM_ASSERT(bytes > 0);
		bytes = slimBiDiGetMirroredCharPeer(
			buf1, bytes, SLIM_CONFIG_BIDI_PEER_CHARSET, buf2);
		bytes = slimI18NConvertCustom(slim_nil, buf2, bytes,
			in_charset, SLIM_CONFIG_BIDI_PEER_CHARSET, &read_bytes);
	} else {
		bytes = self->fBytes;
	}

	SLIM_ASSERT(bytes > 0);

	return bytes;
}

static slim_int
TBiDiChar_Copy1(TBiDiChar *self, slim_int in_charset, slim_byte *out_text)
{
	slim_byte *ptr;
	slim_int i, bytes, read_bytes;
	slim_byte buf1[SLIM_I18NCHAR_MAXBUFLEN];
	slim_byte buf2[SLIM_I18NCHAR_MAXBUFLEN];

	if (self->fMirror) {
		bytes = slimI18NConvertCustom(buf1, self->fPtr, self->fBytes,
			SLIM_CONFIG_BIDI_PEER_CHARSET, in_charset, &read_bytes);
		SLIM_ASSERT(bytes > 0);
		bytes = slimBiDiGetMirroredCharPeer(
			buf1, bytes, SLIM_CONFIG_BIDI_PEER_CHARSET, buf2);
		bytes = slimI18NConvertCustom(out_text, buf2, bytes,
			in_charset, SLIM_CONFIG_BIDI_PEER_CHARSET, &read_bytes);
	} else {
		bytes = self->fBytes;
		ptr = self->fPtr;
		for (i = 0; i < bytes; i++) {
			out_text[i] = ptr[i];
		}
	}

	SLIM_ASSERT(bytes > 0);

	return bytes;
}

static slim_int
TBiDiText_GetReverseText1(TBiDiText *self, slim_byte *out_text)
{
	slim_int i, bytes, charset;
	TBiDiChar *bidi_char;

	bytes = 0;
	charset = self->fCharSet;
	bidi_char = self->fChar;
	i = self->fChars - 1;
	if (out_text == slim_nil) {
		while (i >= 0) {
			bytes += TBiDiChar_Bytes1(bidi_char + i, charset);
			i--;
		}
	} else {
		while (i >= 0) {
			bytes += TBiDiChar_Copy1(bidi_char + i, charset, out_text + bytes);
			i--;
		}
	}

	return bytes;
}

static slim_int
TBiDiLine_GetDisplayText1(TBiDiLine *self, slim_byte *out_text)
{
	slim_int i, index;
	slim_int chars, bytes;
	slim_int charset;
	slim_int *map;
	TBiDiChar *bidi_char;

	chars = self->fDisplayChars;
	bidi_char = self->fBase.fChar;
	charset = self->fBase.fCharSet;
	map = self->fDispToLogMap;

	bytes = 0;
	if (out_text == slim_nil) {
		for (i = 0; i < chars; i++) {
			index = map[i];
			SLIM_ASSERT(index >= 0);
			SLIM_ASSERT(index < self->fBase.fChars);
			bytes += TBiDiChar_Bytes1(bidi_char + index, charset);
		}
	} else {
		for (i = 0; i < chars; i++) {
			index = map[i];
			SLIM_ASSERT(index >= 0);
			SLIM_ASSERT(index < self->fBase.fChars);
			bytes += TBiDiChar_Copy1(bidi_char + index, charset, out_text + bytes);
		}
	}

	return bytes;
}

#endif /* SLIM_CONFIG_BIDI_PEER_CHARSET */

slim_bool
BiDi_PrepareChars(slim_byte *in_text, slim_int in_len, slim_int in_charset,
				  slim_int in_chars, TBiDiChar *out_bidi_char, slim_int *out_flag)
{
#ifdef SLIM_CONFIG_BIDI_PEER_CHARSET
	if (in_charset == SLIM_CONFIG_BIDI_PEER_CHARSET) {
		return BiDi_PrepareChars0(in_text, in_len, in_charset, in_chars, out_bidi_char, out_flag);
	} else {
		return BiDi_PrepareChars1(in_text, in_len, in_charset, in_chars, out_bidi_char, out_flag);
	}
#else
	return BiDi_PrepareChars0(in_text, in_len, in_charset, in_chars, out_bidi_char, out_flag);
#endif
}

/* BiDi Context */

static void
iTBiDiContext_Clear(iTBiDiContext *iself, slim_int in_flag)
{
	slim_int level;

	level = (in_flag & SLIM_BIDI_MASK_BASE_LEVEL);

	iself->fFlag = in_flag;
	iself->fPrevLevel = level;
	if (level == 0) {
		iself->fWeakState = SLIM_BIDI_WST_L;
		iself->fNeutralState = SLIM_BIDI_WST_L;
	} else {
		iself->fWeakState = SLIM_BIDI_WST_R;
		iself->fNeutralState = SLIM_BIDI_WST_R;
	}
	iself->fStackIndex = 0;
	iself->fOverflowIndex = 0;
	iself->fLevelStack[0] = (slim_byte)level;
	switch (in_flag & SLIM_BIDI_MASK_DIR) {
	case SLIM_BIDI_FLAG_LTR_OVERRIDE:
		iself->fOverrideStack[0] = SLIM_BIDI_OVERRIDE_L;
		break;
	case SLIM_BIDI_FLAG_RTL_OVERRIDE:
		iself->fOverrideStack[0] = SLIM_BIDI_OVERRIDE_R;
		break;
	default:
		iself->fOverrideStack[0] = SLIM_BIDI_OVERRIDE_N;
		break;
	}
}

#define TBiDiContext_Lock(self)		((iTBiDiContext *)slim_handle_lock((slim_handle)(self)))
#define TBiDiContext_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBiDiContext_Locate(self)	((iTBiDiContext *)slim_handle_locate((slim_handle)(self)))
#define TBiDiContext_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

/* BiDi Processor */

#ifdef SLIM_CONFIG_BIDI_DEBUG

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_BiDiDebugChar[SLIM_BIDI_TYPE_UNKNOWN+1] = {
	/* L   */ SLIM_T("  L"), /* R   */ SLIM_T("  R"), /* EN  */ SLIM_T(" EN"), /* AN  */ SLIM_T(" AN"),
	/* S   */ SLIM_T("  S"), /* WS  */ SLIM_T(" WS"), /* ON  */ SLIM_T(" ON"), /* AL  */ SLIM_T(" AL"),
	/* ET  */ SLIM_T(" ET"), /* ES  */ SLIM_T(" ES"), /* CS  */ SLIM_T(" CS"), /* NSM */ SLIM_T("NSM"),
	/* LRE */ SLIM_T("LRE"), /* LRO */ SLIM_T("LRO"), /* RLE */ SLIM_T("RLE"), /* RLO */ SLIM_T("RLO"),
	/* PDF */ SLIM_T("PDF"), /* BN  */ SLIM_T(" BN"), /* B   */ SLIM_T("  B"), /* UNKNOWN */ SLIM_T("???")
};

static void
iTBiDiProcessor_DebugDump(iTBiDiProcessor *iself, TBiDiText *inout_text)
{
	slim_int i, chars;
	TBiDiChar *bidi_char;

	chars = inout_text->fChars;
	bidi_char = inout_text->fChar;

	SLIM_BIDI_DPW(("BiDi Type : "));
	for (i = 0; i < chars; i++) {
		SLIM_BIDI_DPW((" %s", cSlim_BiDiDebugChar[bidi_char[i].fType]));
	}
	SLIM_BIDI_DP((""));

	SLIM_BIDI_DPW(("BiDi Level: "));
	for (i = 0; i < chars; i++) {
		SLIM_BIDI_DPW((" %3d", bidi_char[i].fLevel));
	}
	SLIM_BIDI_DP((""));

	SLIM_BIDI_DPW(("BiDi Reslv: "));
	for (i = 0; i < chars; i++) {
		SLIM_BIDI_DPW((" %s", cSlim_BiDiDebugChar[bidi_char[i].fResolvedType]));
	}
	SLIM_BIDI_DP((""));
}

#else

#define iTBiDiProcessor_DebugDump(iself, inout_text)	((void)0)

#endif /* SLIM_CONFIG_BIDI_DEBUG */

static void
iTBiDiProcessor_ResolveExplicit(iTBiDiProcessor *iself, TBiDiText *inout_text)
{
	slim_int i, chars, unresolved_chars;
	slim_int index, overflow, override;
	slim_int level, new_level, prev_level;
	slim_int type, boundary_type;
	slim_byte *level_stack, *override_stack;
	TBiDiChar *bidi_char;

	unresolved_chars = 0;

	chars = inout_text->fChars;
	bidi_char = inout_text->fChar;

	index = iself->fContext.fStackIndex;
	overflow = iself->fContext.fOverflowIndex;
	level_stack = iself->fContext.fLevelStack;
	override_stack = iself->fContext.fOverrideStack;

	SLIM_ASSERT(index >= 0);
	SLIM_ASSERT(overflow >= 0);

	level = level_stack[index];
	override = override_stack[index];
	prev_level = iself->fContext.fPrevLevel;

	for (i = 0; i < chars; i++) {
		type = bidi_char[i].fResolvedType;
		switch (type) {
		case SLIM_BIDI_TYPE_LRE:
			unresolved_chars++;
			new_level = SLIM_BIDI_LEAST_GREATER_EVEN(level);
			if (new_level <= SLIM_BIDI_EXPLICIT_MAX_LEVEL) {
				index++;
				SLIM_ASSERT(index < SLIM_BIDI_STACK_SIZE);
				level_stack[index] = (slim_byte)new_level;
				override_stack[index] = SLIM_BIDI_OVERRIDE_N;
				level = new_level;
				override = SLIM_BIDI_OVERRIDE_N;
			} else {
				overflow++;
				SLIM_ASSERT(overflow >= 0);
			}
			break;
		case SLIM_BIDI_TYPE_LRO:
			unresolved_chars++;
			new_level = SLIM_BIDI_LEAST_GREATER_EVEN(level);
			if (new_level <= SLIM_BIDI_EXPLICIT_MAX_LEVEL) {
				index++;
				SLIM_ASSERT(index < SLIM_BIDI_STACK_SIZE);
				level_stack[index] = (slim_byte)new_level;
				override_stack[index] = SLIM_BIDI_OVERRIDE_L;
				level = new_level;
				override = SLIM_BIDI_OVERRIDE_L;
			} else {
				overflow++;
				SLIM_ASSERT(overflow >= 0);
			}
			break;
		case SLIM_BIDI_TYPE_RLE:
			unresolved_chars++;
			new_level = SLIM_BIDI_LEAST_GREATER_ODD(level);
			if (new_level <= SLIM_BIDI_EXPLICIT_MAX_LEVEL) {
				index++;
				SLIM_ASSERT(index < SLIM_BIDI_STACK_SIZE);
				level_stack[index] = (slim_byte)new_level;
				override_stack[index] = SLIM_BIDI_OVERRIDE_N;
				level = new_level;
				override = SLIM_BIDI_OVERRIDE_N;
			} else {
				overflow++;
				SLIM_ASSERT(overflow >= 0);
			}
			break;
		case SLIM_BIDI_TYPE_RLO:
			unresolved_chars++;
			new_level = SLIM_BIDI_LEAST_GREATER_ODD(level);
			if (new_level <= SLIM_BIDI_EXPLICIT_MAX_LEVEL) {
				index++;
				SLIM_ASSERT(index < SLIM_BIDI_STACK_SIZE);
				level_stack[index] = (slim_byte)level;
				override_stack[index] = SLIM_BIDI_OVERRIDE_R;
				level = new_level;
				override = SLIM_BIDI_OVERRIDE_R;
			} else {
				overflow++;
				SLIM_ASSERT(overflow >= 0);
			}
			break;
		case SLIM_BIDI_TYPE_PDF:
			unresolved_chars++;
			if (overflow == 0) {
				if (index > 0) {
					index--;
					level = level_stack[index];
					override = override_stack[index];
				}
			} else {
				overflow--;
				SLIM_ASSERT(overflow >= 0);
			}
			break;
		default:
			if (unresolved_chars > 0) {
				if (type == SLIM_BIDI_TYPE_BN) {
					/* a+BN-a or a+BNa */
					unresolved_chars++;
					break;
				}

				/*
				 * [X10]
				 * Getting the previous embedding level in order to determine sor/eor type.
				 */
				if (level > prev_level) {
					boundary_type = SLIM_BIDI_EMBED_DIR(level);
				} else {
					boundary_type = SLIM_BIDI_EMBED_DIR(prev_level);
				}

				/*
				 * a++-a    aRRRa
				 * 01211 -> 01111
				 */
				do {
					SLIM_ASSERT(i - unresolved_chars >= 0);
					bidi_char[i - unresolved_chars].fLevel = (slim_byte)level;
					bidi_char[i - unresolved_chars].fResolvedType = (slim_byte)boundary_type;
					unresolved_chars--;
				} while (unresolved_chars > 0);
			}
			prev_level = level;
			bidi_char[i].fLevel = (slim_byte)level;
			switch (override) {
			case SLIM_BIDI_OVERRIDE_R:
				bidi_char[i].fResolvedType = SLIM_BIDI_TYPE_R;
				break;
			case SLIM_BIDI_OVERRIDE_L:
				bidi_char[i].fResolvedType = SLIM_BIDI_TYPE_L;
				break;
			default:
				break;
			}
			break;
		}
	}

	if (iself->fLastLine && unresolved_chars > 0) {
		/*
		 * [X10]
		 * Getting the previous embedding level in order to determine sor/eor type.
		 */
		level = (iself->fContext.fFlag & SLIM_BIDI_MASK_BASE_LEVEL);
		if (level > prev_level) {
			boundary_type = SLIM_BIDI_EMBED_DIR(level);
		} else {
			boundary_type = SLIM_BIDI_EMBED_DIR(prev_level);
		}

		/* Reset prev_level to level which is equal to the base level of the paragraph. */
		prev_level = level;

		/*
		 * a++-    aLLL
		 * 0121 -> 0000
		 */
		do {
			SLIM_ASSERT(chars - unresolved_chars >= 0);
			bidi_char[chars - unresolved_chars].fLevel = (slim_byte)level;
			bidi_char[chars - unresolved_chars].fResolvedType = (slim_byte)boundary_type;
			unresolved_chars--;
		} while (unresolved_chars > 0);
	}

	iself->fContext.fStackIndex = index;
	iself->fContext.fOverflowIndex = overflow;
	iself->fContext.fPrevLevel = prev_level;
	iself->fExplicitUnresolvedChars = unresolved_chars;
	if (unresolved_chars > 0) {
		iself->fFormattingCode = slim_true;
	}
}

static void
iTBiDiProcessor_ResolveWeak(iTBiDiProcessor *iself, TBiDiText *inout_text)
{
	slim_int i, chars;
	slim_int level, state, type;
	slim_int unresolved_chars;
	TBiDiChar *bidi_char;
	TBiDiStateInfo *info;

	unresolved_chars = 0;

	chars = inout_text->fChars - iself->fExplicitUnresolvedChars;
	bidi_char = inout_text->fChar;
	level = bidi_char[0].fLevel;
	state = iself->fContext.fWeakState;

	for (i = 0; i < chars; i++) {
		if (bidi_char[i].fType == SLIM_BIDI_TYPE_BN) {
			if (unresolved_chars > 0) {
				unresolved_chars++;
			}
			continue;
		}

		type = bidi_char[i].fResolvedType;
		SLIM_ASSERT(type < SLIM_BIDI_WEAK_PHASE_TYPES);

		info = SLIM_BIDI_GET_WEAK_INFO(state, type);

		type = info->fDeferredType;
		if (type != SLIM_BIDI_TYPE_NONE) {
			for (; unresolved_chars > 0; unresolved_chars--) {
				SLIM_ASSERT(i - unresolved_chars >= 0);
				bidi_char[i - unresolved_chars].fResolvedType = (slim_byte)type;
			}
		}

		bidi_char[i].fResolvedType = info->fResolvedType;

		if (info->fToBeResolved) {
			unresolved_chars++;
		}

		state = info->fNextState;
	}

	if (iself->fLastLine && unresolved_chars > 0) {
		type = SLIM_BIDI_EMBED_DIR(level);
		info = SLIM_BIDI_GET_WEAK_INFO(state, type);
		type = info->fDeferredType;
		if (type != SLIM_BIDI_TYPE_NONE) {
			do {
				SLIM_ASSERT(i - unresolved_chars >= 0);
				bidi_char[i - unresolved_chars].fResolvedType = (slim_byte)type;
				unresolved_chars--;
			} while (unresolved_chars > 0);
		}
	}

	iself->fContext.fWeakState = state;
	iself->fWeakUnresolvedChars = unresolved_chars + iself->fExplicitUnresolvedChars;
}

static void
iTBiDiProcessor_ResolveNeutral(iTBiDiProcessor *iself, TBiDiText *inout_text)
{
	slim_int i, chars;
	slim_int state, type, level;
	slim_int unresolved_chars;
	TBiDiChar *bidi_char;
	TBiDiStateInfo *info;

	unresolved_chars = 0;

	chars = inout_text->fChars - iself->fWeakUnresolvedChars;
	bidi_char = inout_text->fChar;
	state = iself->fContext.fNeutralState;

	for (i = 0; i < chars; i++) {
		if (bidi_char[i].fType == SLIM_BIDI_TYPE_BN) {
			if (unresolved_chars > 0) {
				unresolved_chars++;
			}
			continue;
		}

		type = bidi_char[i].fResolvedType;
		SLIM_ASSERT(type < SLIM_BIDI_NEUTRAL_PHASE_TYPES);

		info = SLIM_BIDI_GET_NEUTRAL_INFO(state, type);

		type = info->fDeferredType;
		if (type != SLIM_BIDI_TYPE_NONE) {
			if (type == SLIM_BIDI_TYPE_E) {
				type = SLIM_BIDI_EMBED_DIR(bidi_char[i - 1].fLevel);
			}
			for (; unresolved_chars > 0; unresolved_chars--) {
				SLIM_ASSERT(i - unresolved_chars >= 0);
				bidi_char[i - unresolved_chars].fResolvedType = (slim_byte)type;
			}
		}

		bidi_char[i].fResolvedType = info->fResolvedType;

		if (info->fToBeResolved) {
			unresolved_chars++;
		}

		state = info->fNextState;
	}

	if (iself->fLastLine && unresolved_chars > 0) {
		level = bidi_char[chars - 1].fLevel;
		type = SLIM_BIDI_EMBED_DIR(level);
		info = SLIM_BIDI_GET_NEUTRAL_INFO(state, type);
		type = info->fDeferredType;
		if (type != SLIM_BIDI_TYPE_NONE) {
			if (type == SLIM_BIDI_TYPE_E) {
				type = SLIM_BIDI_EMBED_DIR(level);
			}
			do {
				SLIM_ASSERT(i - unresolved_chars >= 0);
				bidi_char[i - unresolved_chars].fResolvedType = (slim_byte)type;
				unresolved_chars--;
			} while (unresolved_chars > 0);
		}
	}

	iself->fContext.fNeutralState = state;
	iself->fNeutralUnresolvedChars = unresolved_chars + iself->fWeakUnresolvedChars;
}

static void
iTBiDiProcessor_ResolveImplicit(iTBiDiProcessor *iself, TBiDiText *inout_text)
{
	slim_int i, chars, level;
	TBiDiChar *bidi_char;

	chars = inout_text->fChars - iself->fNeutralUnresolvedChars;
	bidi_char = inout_text->fChar;

	for (i = 0; i < chars; i++) {
		if (bidi_char[i].fType >= SLIM_BIDI_FORMATTING_CODES) {
			continue;
		}
		level = bidi_char[i].fLevel;
		level += SLIM_BIDI_GET_IMPLICIT_DELTA(bidi_char[i].fResolvedType, level);
		if (SLIM_BIDI_IS_ODD(level)) {
			inout_text->fFlag |= SLIM_BIDI_TEXTFLAG_ODD_LEVEL;
		} else {
			bidi_char[i].fMirror = 0;
			inout_text->fFlag |= SLIM_BIDI_TEXTFLAG_EVEN_LEVEL;
		}
		bidi_char[i].fLevel = (slim_byte)level;
	}
}

static void
iTBiDiProcessor_ResolveLevels(iTBiDiProcessor *iself, TBiDiText *inout_text)
{
	iTBiDiProcessor_ResolveExplicit(iself, inout_text);
	iTBiDiProcessor_ResolveWeak(iself, inout_text);
	iTBiDiProcessor_ResolveNeutral(iself, inout_text);
	iTBiDiProcessor_ResolveImplicit(iself, inout_text);
	iTBiDiProcessor_DebugDump(iself, inout_text);
}

#define TBiDiProcessor_Lock(self)		((iTBiDiProcessor *)slim_handle_lock((slim_handle)(self)))
#define TBiDiProcessor_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TBiDiProcessor_Locate(self)		((iTBiDiProcessor *)slim_handle_locate((slim_handle)(self)))
#define TBiDiProcessor_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

TBiDiProcessor
BiDiProcessor_New(slim_int in_flag)
{
	slim_handle obj;
	iTBiDiProcessor *iobj;

	obj = SLIM_BIDI_HANDLE_ALLOC(sizeof(iTBiDiProcessor));
	if (obj == slim_nil) {
		return slim_nil;
	}

	iobj = (iTBiDiProcessor *)slim_handle_locate(obj);
	iTBiDiContext_Clear(&iobj->fContext, in_flag);
	iobj->fLastLine = slim_false;
	iobj->fFormattingCode = slim_false;
	iobj->fExplicitUnresolvedChars = 0;
	iobj->fWeakUnresolvedChars = 0;
	iobj->fNeutralUnresolvedChars = 0;
	slim_handle_unlocate(obj);

	return (TBiDiProcessor)obj;
}

void
TBiDiProcessor_Delete(TBiDiProcessor self)
{
	SLIM_BIDI_HANDLE_FREE((slim_handle)self);
}

void
TBiDiProcessor_LoadContext(TBiDiProcessor self, TBiDiContext in_context)
{
	iTBiDiProcessor *iself;
	iTBiDiContext *icontext;

	SLIM_ASSERT(in_context != slim_nil);

	iself = TBiDiProcessor_Locate(self);
	icontext = TBiDiContext_Locate(in_context);
	slim_memcpy(&iself->fContext, icontext, sizeof(iTBiDiContext));
	TBiDiContext_Unlocate(in_context);
	TBiDiProcessor_Unlocate(self);
}

slim_int
TBiDiProcessor_SaveContext(TBiDiProcessor self, TBiDiContext *out_context)
{
	slim_bool last_line;
	iTBiDiProcessor *iself;
	TBiDiContext context;
	iTBiDiContext *icontext;

	SLIM_ASSERT(out_context != slim_nil);

	*out_context = slim_nil;

	iself = TBiDiProcessor_Locate(self);
	last_line = iself->fLastLine;
	TBiDiProcessor_Unlocate(self);

	if (last_line) {
		return SLIM_E_OK;
	}

	context = BiDiContext_New();
	if (context == slim_nil) {
		return SLIM_E_NOMEM;
	}

	iself = TBiDiProcessor_Locate(self);
	icontext = TBiDiContext_Locate(context);
	slim_memcpy(icontext, &iself->fContext, sizeof(iTBiDiContext));
	TBiDiContext_Unlocate(context);
	TBiDiProcessor_Unlocate(self);

	*out_context = context;

	return SLIM_E_OK;
}

slim_int
TBiDiProcessor_ResolveLevels(TBiDiProcessor self, TBiDiText *inout_text)
{
	slim_int unresolved_chars;
	iTBiDiProcessor *iself;

	iself = TBiDiProcessor_Locate(self);
	if ((inout_text->fFlag & SLIM_BIDI_TEXTFLAG_EOP) == SLIM_BIDI_TEXTFLAG_EOP) {
		iself->fLastLine = slim_true;
	}
	iTBiDiProcessor_ResolveLevels(iself, inout_text);
	unresolved_chars = iself->fNeutralUnresolvedChars;
	TBiDiProcessor_Unlocate(self);

	SLIM_ASSERT(unresolved_chars >= 0);
	return unresolved_chars;
}

slim_int
TBiDiProcessor_PostResolveByType(TBiDiProcessor self, slim_int in_type, TBiDiText *inout_text)
{
	slim_int i, chars;
	slim_int state, type, level;
	slim_int deferred_type, next_type;
	slim_int unresolved_chars;
	iTBiDiProcessor *iself;
	TBiDiStateInfo *info;
	TBiDiChar *bidi_char;

	iself = TBiDiProcessor_Locate(self);

	if (in_type == SLIM_BIDI_TYPE_BN) {
		unresolved_chars = iself->fNeutralUnresolvedChars;
		TBiDiProcessor_Unlocate(self);
		return unresolved_chars;
	}

	type = in_type;
	chars = inout_text->fChars;
	bidi_char = inout_text->fChar;

	/* Pn and Xn */
	level = iself->fContext.fLevelStack[iself->fContext.fStackIndex];
	switch (type) {
	case SLIM_BIDI_TYPE_LRE:
	case SLIM_BIDI_TYPE_LRO:
		level = SLIM_BIDI_LEAST_GREATER_EVEN(level);
		if (level <= SLIM_BIDI_STACK_SIZE) {
			iself->fContext.fStackIndex++;
			SLIM_ASSERT(iself->fContext.fStackIndex < SLIM_BIDI_STACK_SIZE);
			iself->fContext.fLevelStack[iself->fContext.fStackIndex] = (slim_byte)level;
		} else {
			iself->fContext.fOverflowIndex++;
		}
		iself->fFormattingCode = slim_true;
		break;
	case SLIM_BIDI_TYPE_RLE:
	case SLIM_BIDI_TYPE_RLO:
		level = SLIM_BIDI_LEAST_GREATER_ODD(level);
		if (level <= SLIM_BIDI_STACK_SIZE) {
			iself->fContext.fStackIndex++;
			SLIM_ASSERT(iself->fContext.fStackIndex < SLIM_BIDI_STACK_SIZE);
			iself->fContext.fLevelStack[iself->fContext.fStackIndex] = (slim_byte)level;
		} else {
			iself->fContext.fOverflowIndex++;
		}
		iself->fFormattingCode = slim_true;
		break;
	case SLIM_BIDI_TYPE_PDF:
		if (iself->fContext.fOverflowIndex == 0) {
			if (iself->fContext.fStackIndex != 0) {
				iself->fContext.fStackIndex--;
				SLIM_ASSERT(iself->fContext.fStackIndex >= 0);
			}
		} else {
			iself->fContext.fOverflowIndex--;
		}
		iself->fFormattingCode = slim_true;
		break;
	default:
		if (type == SLIM_BIDI_TYPE_B) {
			level = (iself->fContext.fFlag & SLIM_BIDI_MASK_BASE_LEVEL);
		}
		if (type == SLIM_BIDI_TYPE_B || iself->fFormattingCode) {
			if (level < iself->fContext.fPrevLevel) {
				level = iself->fContext.fPrevLevel;
			}
			type = SLIM_BIDI_EMBED_DIR(level);
		}
		iself->fFormattingCode = slim_false;
		break;
	}

	if (iself->fFormattingCode) {
		unresolved_chars = iself->fNeutralUnresolvedChars;
		TBiDiProcessor_Unlocate(self);
		return unresolved_chars;
	}

	/* Wn */
	unresolved_chars = iself->fWeakUnresolvedChars;
	i = chars - unresolved_chars;
	SLIM_ASSERT(i >= 0);
	state = iself->fContext.fWeakState;
	SLIM_ASSERT(type < SLIM_BIDI_WEAK_PHASE_TYPES);
	info = SLIM_BIDI_GET_WEAK_INFO(state, type);
	deferred_type = info->fDeferredType;
	if (deferred_type != SLIM_BIDI_TYPE_NONE) {
		for (; i < chars; i++) {
			bidi_char[i].fResolvedType = (slim_byte)deferred_type;
		}
		iself->fWeakUnresolvedChars = unresolved_chars = 0;
		type = deferred_type;
		next_type = info->fResolvedType;
	} else {
		type = info->fResolvedType;
		next_type = SLIM_BIDI_TYPE_NONE;
	}
	iself->fContext.fWeakState = info->fNextState;
	if (unresolved_chars > 0 || info->fToBeResolved) {
		unresolved_chars = iself->fNeutralUnresolvedChars;
		TBiDiProcessor_Unlocate(self);
		return unresolved_chars;
	}

	/* Nn and In */
	unresolved_chars = iself->fNeutralUnresolvedChars;
	if (unresolved_chars > 0) {
		i = chars - unresolved_chars;
		SLIM_ASSERT(i >= 0);
		state = iself->fContext.fNeutralState;
		SLIM_ASSERT(type < SLIM_BIDI_NEUTRAL_PHASE_TYPES);
		info = SLIM_BIDI_GET_NEUTRAL_INFO(state, type);
		deferred_type = info->fDeferredType;
		if (deferred_type != SLIM_BIDI_TYPE_NONE) {
			level = bidi_char[i].fLevel;
			if (deferred_type == SLIM_BIDI_TYPE_E) {
				deferred_type = SLIM_BIDI_EMBED_DIR(level);
			}
			level += SLIM_BIDI_GET_IMPLICIT_DELTA(type, level);
			if (SLIM_BIDI_IS_ODD(level)) {
				inout_text->fFlag |= SLIM_BIDI_TEXTFLAG_ODD_LEVEL;
			} else {
				bidi_char[i].fMirror = 0;
				inout_text->fFlag |= SLIM_BIDI_TEXTFLAG_EVEN_LEVEL;
			}
			for (; i < chars; i++) {
				bidi_char[i].fResolvedType = (slim_byte)deferred_type;
				bidi_char[i].fLevel = (slim_byte)level;
			}
			iself->fNeutralUnresolvedChars = unresolved_chars = 0;
		}
		iself->fContext.fNeutralState = info->fNextState;
	}
	if (unresolved_chars > 0 && next_type != SLIM_BIDI_TYPE_NONE) {
		i = chars - unresolved_chars;
		SLIM_ASSERT(i >= 0);
		state = iself->fContext.fNeutralState;
		SLIM_ASSERT(type < SLIM_BIDI_NEUTRAL_PHASE_TYPES);
		info = SLIM_BIDI_GET_NEUTRAL_INFO(state, next_type);
		deferred_type = info->fDeferredType;
		if (deferred_type != SLIM_BIDI_TYPE_NONE) {
			level = bidi_char[i].fLevel;
			if (deferred_type == SLIM_BIDI_TYPE_E) {
				deferred_type = SLIM_BIDI_EMBED_DIR(level);
			}
			level += SLIM_BIDI_GET_IMPLICIT_DELTA(deferred_type, level);
			if (SLIM_BIDI_IS_ODD(level)) {
				inout_text->fFlag |= SLIM_BIDI_TEXTFLAG_ODD_LEVEL;
			} else {
				bidi_char[i].fMirror = 0;
				inout_text->fFlag |= SLIM_BIDI_TEXTFLAG_EVEN_LEVEL;
			}
			for (; i < chars; i++) {
				bidi_char[i].fResolvedType = (slim_byte)deferred_type;
				bidi_char[i].fLevel = (slim_byte)level;
			}
			iself->fNeutralUnresolvedChars = unresolved_chars = 0;
		}
		iself->fContext.fNeutralState = info->fNextState;
	}

	TBiDiProcessor_Unlocate(self);

	return unresolved_chars;
}

slim_int
TBiDiProcessor_PostResolveByText(TBiDiProcessor self, slim_byte *in_text, slim_int in_len, TBiDiText *inout_text)
{
	slim_byte *text;
	slim_int bytes, len, charset;
	slim_int unresolved_chars;
	TBiDiChar bidi_char;
	iTBiDiProcessor *iself;
	TI18NCharLenInfo info;

	SLIM_ASSERT(in_text != slim_nil);
	SLIM_ASSERT(in_len > 0);

	text = in_text;
	len = in_len;
	charset = inout_text->fCharSet;

	TI18NCharLenInfo_Init(&info, charset);

	iself = TBiDiProcessor_Locate(self);
	unresolved_chars = iself->fNeutralUnresolvedChars;
	TBiDiProcessor_Unlocate(self);

	/*
	 * We process character by character.
	 */
	for (;;) {
		bytes = slim_i18n_fastcharlen(text, len, &info);
		if (bytes == 0) {
			/* invalid or unsupported character */
			return -1;
		}
		if (!BiDi_PrepareChars(text, bytes, charset, 1, &bidi_char, slim_nil)) {
			return -1;
		}
		unresolved_chars = TBiDiProcessor_PostResolveByType(self, bidi_char.fType, inout_text);
		if (unresolved_chars <= 0) {
			SLIM_ASSERT(unresolved_chars == 0);
			break;
		}
		SLIM_ASSERT(bidi_char.fBytes == bytes);
		SLIM_SS_FORWARD(text, len, bytes);
		if (len <= 0) {
			SLIM_ASSERT(len == 0);
			break;
		}
	}

	return unresolved_chars;
}

/* BiDi Text */

static void TBiDiText_Finalize(TBiDiText *self);

static slim_int
TBiDiText_Initialize(TBiDiText *self, slim_int in_charset, slim_int in_chars, slim_bool in_eop)
{
	slim_int flag;
	TBiDiChar *bidi_char;

	if (in_chars > 0) {
		flag = SLIM_BIDI_TEXTFLAG_ALLOCATED;
		bidi_char = SLIM_BIDI_MEMORY_ALLOC(sizeof(TBiDiChar) * in_chars);
		if (bidi_char == slim_nil) {
			return SLIM_E_NOMEM;
		}
	} else {
		flag = SLIM_FLAG_NONE;
		bidi_char = slim_nil;
	}

	if (in_eop) {
		self->fFlag = (flag | SLIM_BIDI_TEXTFLAG_EOP);
	} else {
		self->fFlag = flag;
	}
	self->fCharSet = in_charset;
	self->fChars = in_chars;
	self->fBytes = -1;
	self->fChar = bidi_char;

	return SLIM_E_OK;
}

static slim_int
TBiDiText_InitializeByText(TBiDiText *self, slim_byte *in_text, slim_int in_len, slim_int in_charset,
						   slim_bool in_eop)
{
	slim_int chars, result;

	if (in_text == slim_nil || in_len <= 0 || in_charset < 0) {
		return SLIM_E_INVAL;
	}

	chars = CharSet_StringChars((slim_char *)in_text, in_len, in_charset);
	if (chars <= 0) {
		return SLIM_E_INVAL;
	}

	result = TBiDiText_Initialize(self, in_charset, chars, in_eop);
	if (result != SLIM_E_OK) {
		return result;
	}

	if (!BiDi_PrepareChars(in_text, in_len, in_charset, chars, self->fChar, slim_nil)) {
		TBiDiText_Finalize(self);
		return SLIM_E_NOTSUPPORTED;
	}
	self->fBytes = in_len;

	return SLIM_E_OK;
}

static slim_int
TBiDiText_InitializeByRange(TBiDiText *self, TBiDiText *in_text, TBiDiTextRange *in_range)
{
	if (in_range == slim_nil) {
		slim_memcpy(self, in_text, sizeof(TBiDiText));
		self->fFlag = SLIM_FLAG_NONE;
		return SLIM_E_OK;
	}

	if (in_range->fStartChar < 0 || in_range->fStartByte < 0 ||
		in_range->fEndChar >= in_text->fChars || in_range->fEndByte >= in_text->fBytes ||
		in_range->fStartChar > in_range->fEndChar || in_range->fStartByte > in_range->fEndByte) {
		return SLIM_E_INVAL;
	}

	self->fFlag = SLIM_FLAG_NONE;
	self->fCharSet = in_text->fCharSet;
	self->fChars = in_range->fEndChar - in_range->fStartChar + 1;
	self->fBytes = in_range->fEndByte - in_range->fStartByte + 1;
	self->fChar = in_text->fChar + in_range->fStartChar;

	return SLIM_E_OK;
}

static void
TBiDiText_Finalize(TBiDiText *self)
{
	if ((self->fFlag & SLIM_BIDI_TEXTFLAG_ALLOCATED) != 0) {
		SLIM_BIDI_MEMORY_FREE(self->fChar);
	}
}

static slim_int
TBiDiText_PrepareReordering(TBiDiText *self, slim_int in_base_level, slim_int *out_map)
{
	slim_int i, j, k, chars;
	slim_byte base_level, level;
	TBiDiChar *bidi_char;

	SLIM_ASSERT(in_base_level == 0 || in_base_level == 1);

	chars = self->fChars;
	bidi_char = self->fChar;
	base_level = (slim_byte)in_base_level;
	level = base_level;

	for (i = j = k = 0; i < chars; i++) {
		switch (bidi_char[i].fType) {
		case SLIM_BIDI_TYPE_LRE:
		case SLIM_BIDI_TYPE_LRO:
		case SLIM_BIDI_TYPE_RLE:
		case SLIM_BIDI_TYPE_RLO:
		case SLIM_BIDI_TYPE_PDF:
		case SLIM_BIDI_TYPE_BN:
			bidi_char[i].fLevel = level;
			j++;
			break;
		case SLIM_BIDI_TYPE_B:
		case SLIM_BIDI_TYPE_S:
			for (; j > 0; j--) {
				bidi_char[i - j].fLevel = base_level;
			}
			bidi_char[i].fLevel = base_level;
			out_map[k++] = i;
			break;
		case SLIM_BIDI_TYPE_WS:
			j++;
			out_map[k++] = i;
			break;
		default:
			j = 0;
			out_map[k++] = i;
			break;
		}
		level = bidi_char[i].fLevel;
	}

	for (; j > 0; j--) {
		bidi_char[i - j].fLevel = base_level;
	}

	return k;
}

struct TBiDiReorderStack_ {
	slim_int fIndex[SLIM_BIDI_MAX_LEVEL];
	slim_byte fLevel[SLIM_BIDI_MAX_LEVEL];
};
typedef struct TBiDiReorderStack_ TBiDiReorderStack;

static slim_int
TBiDiText_Reorder(TBiDiText *self, slim_int in_base_level,
				  slim_int *out_map, slim_int *out_chars)
{
	slim_int i, j, k, chars, index;
	slim_int stack_pos, swap_tmp;
	slim_byte level, char_level, prev_level;
	TBiDiReorderStack *stack;
	TBiDiChar *bidi_char;

	SLIM_ASSERT(out_map != slim_nil);
	SLIM_ASSERT(out_chars != slim_nil);

	chars = TBiDiText_PrepareReordering(self, in_base_level, out_map);
	*out_chars = chars;
	if (chars <= 0) {
		return SLIM_E_OK;
	}

	stack = SLIM_BIDI_MEMORY_ALLOC(sizeof(TBiDiReorderStack));
	if (stack == slim_nil) {
		return SLIM_E_NOMEM;
	}

	bidi_char = self->fChar;
	stack_pos = 0;
	index = out_map[0];
	stack->fIndex[0] = 0;
	level = (slim_byte)bidi_char[index].fLevel;
	stack->fLevel[0] = level;

	for (i = 1; i < chars; i++) {
		index = out_map[i];
		char_level = bidi_char[index].fLevel;
		if (level < char_level) {
			level = char_level;
			stack_pos++;
			stack->fIndex[stack_pos] = i;
			stack->fLevel[stack_pos] = level;
		} else if (level > char_level) {
			for (;;) {
				if (stack_pos == 0) {
					if (SLIM_BIDI_IS_ODD(level - char_level)) {
						/* reverse */
						for (j = stack->fIndex[0], k = i - 1; j < k; j++, k--) {
							swap_tmp = out_map[j];
							out_map[j] = out_map[k];
							out_map[k] = swap_tmp;
						}
					}
					stack->fLevel[0] = char_level;
					level = char_level;
					break;
				} else {
					j = stack->fIndex[stack_pos];
					prev_level = stack->fLevel[stack_pos - 1];
					if (prev_level < char_level) {
						stack->fLevel[stack_pos] = char_level;
						prev_level = char_level;
					} else {
						stack_pos--;
					}
					if (SLIM_BIDI_IS_ODD(level - prev_level)) {
						/* reverse */
						for (k = i - 1; j < k; j++, k--) {
							swap_tmp = out_map[j];
							out_map[j] = out_map[k];
							out_map[k] = swap_tmp;
						}
					}
					level = prev_level;
					if (level <= char_level) {
						break;
					}
				}
			}
		}
	}

	for (; stack_pos > 0; stack_pos--) {
		/* reverse */
		if (SLIM_BIDI_IS_ODD(stack->fLevel[stack_pos] - stack->fLevel[stack_pos - 1])) {
			for (j = stack->fIndex[stack_pos], k = i - 1; j < k; j++, k--) {
				swap_tmp = out_map[j];
				out_map[j] = out_map[k];
				out_map[k] = swap_tmp;
			}
		}
	}

	if (SLIM_BIDI_IS_ODD(stack->fLevel[0])) {
		/* reverse */
		for (j = stack->fIndex[0], k = i - 1; j < k; j++, k--) {
			swap_tmp = out_map[j];
			out_map[j] = out_map[k];
			out_map[k] = swap_tmp;
		}
	}

	SLIM_BIDI_MEMORY_FREE(stack);

	return SLIM_E_OK;
}

/* BiDi Paragraph */

SLIM_API slim_int
TBiDiPara_Initialize(TBiDiPara *self, slim_byte *in_text, slim_int in_len,
					 slim_int in_charset, slim_int in_flag)
{
	slim_int result;
	TBiDiProcessor processor;

	result = TBiDiText_InitializeByText(&self->fBase, in_text, in_len, in_charset, slim_true);
	if (result != SLIM_E_OK) {
		return result;
	}

	self->fBaseLevel = (in_flag & SLIM_BIDI_MASK_BASE_LEVEL);

	processor = BiDiProcessor_New(in_flag);
	if (processor == slim_nil) {
		TBiDiText_Finalize(&self->fBase);
		return SLIM_E_NOMEM;
	}

	TBiDiProcessor_ResolveLevels(processor, &self->fBase);
	TBiDiProcessor_Delete(processor);

	return SLIM_E_OK;
}

SLIM_API void
TBiDiPara_Finalize(TBiDiPara *self)
{
	TBiDiText_Finalize(&self->fBase);
}

SLIM_API slim_int
TBiDiPara_GetLineByRange(TBiDiPara *self, TBiDiTextRange *in_range, TBiDiLine *out_line)
{
	slim_int result;

	if (out_line == slim_nil) {
		return SLIM_E_GENERIC;
	}

	result = TBiDiText_InitializeByRange(&out_line->fBase, &self->fBase, in_range);
	if (result != SLIM_E_OK) {
		return result;
	}

	out_line->fDispToLogMap = SLIM_BIDI_MEMORY_ALLOC(sizeof(slim_int) * out_line->fBase.fChars);
	if (out_line->fDispToLogMap == slim_nil) {
		TBiDiText_Finalize(&out_line->fBase);
		return SLIM_E_NOMEM;
	}

	result = TBiDiText_Reorder(&out_line->fBase, self->fBaseLevel, 
		out_line->fDispToLogMap, &out_line->fDisplayChars);
	if (result != SLIM_E_OK) {
		TBiDiLine_Finalize(out_line);
		return result;
	}

	return SLIM_E_OK;
}

/* BiDi Line */

slim_int
TBiDiLine_InitializeX(TBiDiLine *self, slim_int in_charset, slim_int in_chars, slim_bool in_eop)
{
	slim_int result;

	result = TBiDiText_Initialize(&self->fBase, in_charset, in_chars, in_eop);
	if (result != SLIM_E_OK) {
		return result;
	}

	if (in_chars > 0) {
		self->fDispToLogMap = SLIM_BIDI_MEMORY_ALLOC(sizeof(slim_int) * in_chars);
		if (self->fDispToLogMap == slim_nil) {
			TBiDiText_Finalize(&self->fBase);
			return SLIM_E_NOMEM;
		}
	} else {
		self->fDispToLogMap = slim_nil;
	}

	self->fDisplayChars = 0;

	return SLIM_E_OK;
}

slim_int
TBiDiLine_Reorder(TBiDiLine *self, slim_int in_base_level)
{
	slim_int result;

	result = TBiDiText_Reorder(
		&self->fBase, in_base_level, self->fDispToLogMap, &self->fDisplayChars);

#ifdef SLIM_CONFIG_BIDI_DEBUG
	if (result == SLIM_E_OK) {
		slim_int i, j, chars;
		chars = self->fBase.fChars;
		SLIM_BIDI_DPW(("BiDi Order: "));
		for (i = 0; i < chars; i++) {
			j = TBiDiLine_LogicalIndexToDisplayIndex(self, i);
			if (j < 0) {
				SLIM_BIDI_DPW(("   -"));
			} else {
				SLIM_BIDI_DPW((" %3d", j));
			}
		}
		SLIM_BIDI_DP((""));
	}
#endif

	return result;
}

SLIM_API void
TBiDiLine_Initialize(TBiDiLine *self)
{
	TBiDiLine_InitializeX(self, SLIM_CHARSET_UNKNOWN, 0, SLIM_FLAG_NONE);
}

SLIM_API void
TBiDiLine_Finalize(TBiDiLine *self)
{
	if (self->fDispToLogMap != slim_nil) {
		SLIM_BIDI_MEMORY_FREE(self->fDispToLogMap);
	}
	TBiDiText_Finalize(&self->fBase);
}

SLIM_API slim_int
TBiDiLine_GetDisplayText(TBiDiLine *self, slim_byte *out_text)
{
#ifdef SLIM_CONFIG_BIDI_PEER_CHARSET
	if (self->fBase.fCharSet == SLIM_CONFIG_BIDI_PEER_CHARSET) {
		return TBiDiLine_GetDisplayText0(self, out_text);
	} else {
		return TBiDiLine_GetDisplayText1(self, out_text);
	}
#else
	return TBiDiLine_GetDisplayText0(self, out_text);
#endif
}

SLIM_API slim_int
TBiDiLine_LogicalIndexToDisplayIndex(TBiDiLine *self, slim_int in_index)
{
	slim_int i, chars;
	slim_int *map;

	SLIM_ASSERT(self->fDispToLogMap != slim_nil);

	chars = self->fDisplayChars;
	map = self->fDispToLogMap;

	if (in_index < 0 || in_index >= self->fBase.fChars) {
		return -1;
	}

	for (i = 0; i < chars; i++) {
		if (map[i] == in_index) {
			return i;
		}
	}

	return -1;
}

SLIM_API slim_int
TBiDiLine_DisplayIndexToLogicalIndex(TBiDiLine *self, slim_int in_index)
{
	SLIM_ASSERT(self->fDispToLogMap != slim_nil);

	if (in_index < 0 || in_index >= self->fDisplayChars) {
		return -1;
	}

	return self->fDispToLogMap[in_index];
}

SLIM_API slim_int
slim_bidi_make_display_text(slim_byte *in_text, slim_int in_len, slim_int in_charset,
							slim_int in_flag, TString *out_text)
{
	slim_byte *buf;
	slim_int len, result;
	TString display_text;
	TBiDiPara para;
	TBiDiLine line;

	SLIM_ASSERT(out_text != slim_nil);

	*out_text = slim_nil;

	result = TBiDiPara_Initialize(&para, in_text, in_len, in_charset, in_flag);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TBiDiPara_GetLineByRange(&para, slim_nil, &line);
	if (result != SLIM_E_OK) {
		TBiDiPara_Finalize(&para);
		return result;
	}

	len = TBiDiLine_GetDisplayText(&line, slim_nil);

	display_text = String_NewSS(slim_nil, len);
	if (display_text == slim_nil) {
		result = SLIM_E_NOMEM;
	} else {
		buf = TString_Lock(display_text);
		result = TBiDiLine_GetDisplayText(&line, buf);
		SLIM_ASSERT(result >= 0);
		SLIM_ASSERT(result <= len);
		buf[result] = SLIM_C('\0');
		TString_Unlock(display_text);

		*out_text = display_text;
		result = SLIM_E_OK;
	}

	TBiDiLine_Finalize(&line);
	TBiDiPara_Finalize(&para);

	return result;
}

slim_int
slim_bidi_make_reverse_text(slim_byte *in_text, slim_int in_len, slim_int in_charset, TString *out_text)
{
	slim_byte *ptr;
	slim_int result;
	slim_int bytes;
	TBiDiText text;
	TString reverse_text;

	SLIM_ASSERT(out_text != slim_nil);

	if (out_text == slim_nil) {
		return SLIM_E_INVAL;
	}

	result = TBiDiText_InitializeByText(&text, in_text, in_len, in_charset, slim_false);
	if (result != SLIM_E_OK) {
		return result;
	}

#ifdef SLIM_CONFIG_BIDI_PEER_CHARSET
	if (in_charset == SLIM_CONFIG_BIDI_PEER_CHARSET) {
		bytes = TBiDiText_GetReverseText0(&text, slim_nil);
	} else {
		bytes = TBiDiText_GetReverseText1(&text, slim_nil);
	}
#else
	bytes = TBiDiText_GetReverseText0(&text, slim_nil);
#endif

	reverse_text = String_NewSS(slim_nil, bytes);
	if (reverse_text == slim_nil) {
		TBiDiText_Finalize(&text);
		return SLIM_E_NOMEM;
	}

	ptr = TString_Lock(reverse_text);
#ifdef SLIM_CONFIG_BIDI_PEER_CHARSET
	if (in_charset == SLIM_CONFIG_BIDI_PEER_CHARSET) {
		result = TBiDiText_GetReverseText0(&text, ptr);
	} else {
		result = TBiDiText_GetReverseText1(&text, ptr);
	}
#else
	result = TBiDiText_GetReverseText0(&text, ptr);
#endif
	SLIM_ASSERT(result >= 0);
	SLIM_ASSERT(result <= bytes);
	ptr[result] = SLIM_C('\0');
	TString_Unlock(reverse_text);

	TBiDiText_Finalize(&text);

	*out_text = reverse_text;
	return SLIM_E_OK;
}

#endif /* SLIM_CONFIG_USE_BIDI */
