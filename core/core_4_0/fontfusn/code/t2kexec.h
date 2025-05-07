/*
 * T2KEXEC.H
 * Copyright (C) 1989-1998 all rights reserved by Type Solutions, Inc. Plaistow, NH, USA.
 * Author: Sampo Kaasila
 *
 * This software is the property of Type Solutions, Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and ownership of the software or intellectual property
 * therewithin is hereby transferred.
 *
 * This information in this software is subject to change without notice
 */
#ifndef __T2K_EXEC__
#define __T2K_EXEC__
#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#ifdef ENABLE_T2KE

#define T2KE_MAX_STACK 1024
#define T2KE_MAX_PROPERTIES 32
/* Fix later */
#define T2KE_MAX_AXES 16

typedef struct {
	/* private */
	tsiMemObject *mem;
	
	InputStream *in;
	void *sfnt;
	
	/* Begin T2KE Virtual machine state */
	F16Dot16 gStackValues[ T2KE_MAX_STACK ];
	uint32 gNumStackValues;
	F16Dot16 x, y;
	tsiColorDescriptor	color;
	
	F16Dot16 properties[ T2KE_MAX_PROPERTIES ];
	
	/* A level one function is a glyph function*/
	/* A level two function is a global function shared by all glyphs */
	/* A level three function is a local function */
	uint32 *funcs2, numFuncs2; /* These are the level 2 functions */
	uint16 index;
	int32 numAxes;
	F16Dot16 granularity[T2KE_MAX_AXES];
	F16Dot16 defaultCoordinate[T2KE_MAX_AXES];
	F16Dot16 currentCoordinate[T2KE_MAX_AXES];

	GlyphClass *glyph;
	/* End T2KE Virtual machine state */
	
	/* public */
	int32 NumCharStrings;
	int32 upem;
	int32 maxPointCount;
	int32 ascent, descent, lineGap;
	int32 advanceWidthMax;
	F16Dot16 italicAngle;
} T2KEClass;

T2KEClass *tsi_NewT2KEClass( void *sfnt, InputStream *in, int32 fontNum );
void tsi_DeleteT2KEClass( T2KEClass *t );

GlyphClass *tsi_T2KEGetGlyphByIndex( T2KEClass *t, uint16 index, uint16 *aWidth, uint16 *aHeight );


F16Dot16 *tsi_T2KEGetARGB( void *T2KE, F16Dot16 x, F16Dot16 y, uint32 index );


#ifdef ENABLE_WRITE

long Write_GlobalFuncsT2KE( OutputStream *out );
long Write_GlyphClassT2KE( GlyphClass *glyph, OutputStream *out );


#endif /* ENABLE_WRITE */

/* FOR T2KE PRIVATE USE */
#define subr1Bias 86
#define subr2Bias 86
#define subr3Bias 86


#define T2KE_PROP_HINTS_DISABLED	0



/* 0-63 are instructions */

#define T2KE_NOP				0		/* stack: ... -> stack: ... 									ClearsStack?No	*/
#define T2KE_DrawContour 		1		/* stack: [x,y,onCurveBit]*numPoints -> stack: 					ClearsStack?Yes */
#define T2KE_MoveTo				2		/* stack ...,x,y -> stack:...									ClearsStack?No	*/

/* free: 3,4,5,6 */

/* T2K_ADD_AXES: granularity = g == 0 ? 0x1000 : g; numAxes++; */
#define T2KE_ADD_AXES			7		/* stack: ...,g, defaultValue -> ... 							ClearsStack?No */
#define T2KE_READ_COORD			8		/* stack: ...,N -> C,... 										ClearsStack?No */

#define T2KE_DBLOCK				9		/* stack: ...,N -> ... 											ClearsStack?No */
#define T2KE_RDATA				10		/* stack: ...,N -> ...,DATA[N]									ClearsStack?No */
#define T2KE_PointRead			11		/* stack: (numPoints-1) -> stack: [x,y,onCurveBit]*numPoints 	ClearsStack?No */
										/* Consumes additional bytes from the instruction stream */
	
#define T2KE_RETURN				12		/* stack: ...,loopAgain -> ...									ClearsStack?No */								
#define T2KE_IFELSE				13		/* stack: ...A,B,C -> ...,(C?A:B)								ClearsStack?No */								
#define	T2KE_RPROP				14 		/* stack: ...,N -> ...,Property[N]								ClearsStack?No */
#define	T2KE_WPROP				15 		/* stack: ...,N, value -> ...									ClearsStack?No */

#define T2KE_SetARGB			16		/* consumes 4 additional bytes, the stack is unaffected 		ClearsStack?No */
#define T2KE_SetRGB				17		/* consumes 3 additional bytes, the stack is unaffected			ClearsStack?No */
#define T2KE_SetCTYPE			18		/* stack: ...,n -> stack: ... 									ClearsStack?No */
#define T2KE_SetPTYPE_CTR		19		/* stack: ...,n -> stack: ... 									ClearsStack?No */
#define T2KE_SetPTYPE_EM		20		/* stack: ...,n -> stack: ... 									ClearsStack?No */

#define	T2KE_POP				21		/* stack: ...,a -> ...											ClearsStack?No */
#define	T2KE_DUP				22		/* stack: ...,a -> ...,a,a										ClearsStack?No */
#define	T2KE_ROT				23 		/* stack: ...a,b,c -> ...,b,c,a									ClearsStack?No */
#define	T2KE_SWAP				24 		/* stack: ...a,b -> ...,a,b										ClearsStack?No */

#define T2KE_AREG 				25		/* stack: ...,N -> ... 											ClearsStack?No */
#define	T2KE_RREG				26 		/* stack: ...,N -> ...,R[N]										ClearsStack?No */
#define	T2KE_WREG				27 		/* stack: ...,N, value -> ...									ClearsStack?No */
/* A level one function is a glyph function*/
/* A level two function is a global function shared by all glyphs */
/* A level three function is a local function */
#define T2KE_CALL1				28		/* stack: ...,fnum -> stack: ...								ClearsStack?No */
#define T2KE_CALL2				29		/* stack: ...,fnum -> stack: ...								ClearsStack?No */
#define T2KE_CALL3				30		/* stack: ...,fnum -> stack: ...								ClearsStack?No */
#define T2KE_FDEFS				31		/* stack: len1,.., lenN -> stack: 								ClearsStack?Yes */
										
#define T2KE_ADD				32		/* stack: ...,a,b -> stack: ...	,(a+b)							ClearsStack?No */
#define T2KE_SUB				33		/* stack: ...,a,b -> stack: ...	,(a-b)							ClearsStack?No */
#define T2KE_MUL				34		/* stack: ...,a,b -> stack: ...	,(a*b)							ClearsStack?No */
#define T2KE_DIV				35		/* stack: ...,a,b -> stack: ...	,(a/b)							ClearsStack?No */
#define T2KE_AND				36		/* stack: ...,a,b -> stack: ...	,(a&&b)							ClearsStack?No */
#define T2KE_OR					37		/* stack: ...,a,b -> stack: ...	,(a||b)							ClearsStack?No */
#define T2KE_NOT				38		/* stack: ...,a   -> stack: ...	,(!a)							ClearsStack?No */
#define T2KE_GT					39		/* stack: ...,a,b -> stack: ...	,(a>b)							ClearsStack?No */
#define T2KE_GTEQ				40		/* stack: ...,a,b -> stack: ...	,(a>=b)							ClearsStack?No */
#define T2KE_EQ					41		/* stack: ...,a,b -> stack: ...	,(a==b)							ClearsStack?No */
#define T2KE_NEQ				42		/* stack: ...,a,b -> stack: ...	,(a!=b)							ClearsStack?No */
#define T2KE_LT					43		/* stack: ...,a,b -> stack: ...	,(a<b)							ClearsStack?No */
#define T2KE_LTEQ				44		/* stack: ...,a,b -> stack: ...	,(a<=b)							ClearsStack?No */
#define T2KE_BOR				45		/* stack: ...,a,b -> stack: ...	,(a|b)							ClearsStack?No */
#define T2KE_BAND				46		/* stack: ...,a,b -> stack: ...	,(a&b)							ClearsStack?No */
#define T2KE_BSHIFT				47		/* stack: ...,a,b -> stack: ...	,(b >= 0 ? a >> b : a << b) 	ClearsStack?No */ /* a is treated as an unsigned */
#define T2KE_BNOT				48		/* stack: ...,a   -> stack: ...	,~a								ClearsStack?No */
										
/* 64-255 are data operands */


#endif /* ENABLE_T2KE */

#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* __T2K_EXEC__ */

