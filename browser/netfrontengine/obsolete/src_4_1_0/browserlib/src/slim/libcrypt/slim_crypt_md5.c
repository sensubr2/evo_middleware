/*
	slim_crypt_md5.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

/* The MD5 Message-Digest Algorithm (rfc1321).	*/

#ifdef SLIM_CONFIG_CRYPT_USE_MD5

/*
	Notes:

		If SLIM_MD5_UNROLL_TRANSFORM is defined,
		transformation become about 10% faster.
		However, ROM size increases about 0.8K bytes.
*/

#ifdef SLIM_CONFIG_MORESPEED
#define SLIM_MD5_UNROLL_TRANSFORM
#endif


#define SLIM_MD5_RISC_OPTIMIZE
	/*	For efficient code generation of C compiler(mainly RISC).
		- Simplify index calculation of array using the pointer cast.
		- Reuse a shifted result.										*/

/* rfc1321 3.3 Step 3. Initialize MD Buffer : initial Hash Value */
#define SLIM_MD5_AINIT	0x67452301
#define SLIM_MD5_BINIT	0xefcdab89
#define SLIM_MD5_CINIT	0x98badcfe
#define SLIM_MD5_DINIT	0x10325476

/* rfc1321 2. Terminology and Notation : 32bit word left rotate (circularly shift) */
#define SLIM_MD5_ROTL(x,s)	(((x)<<(s))|((x)>>(32-(s))))

/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : auxiliary functions */
/* 	F : (x&y)^(~x&z) == z^(x&(y^z))	*/
/* 	G : (x&z)^(y&~z) == y^(z&(x^y))	*/
#define SLIM_MD5_F(x,y,z) ((z)^((x)&((y)^(z))))
#define SLIM_MD5_G(x,y,z) ((y)^((z)&((x)^(y))))
#define SLIM_MD5_H(x,y,z) ((x)^(y)^(z))
#define SLIM_MD5_I(x,y,z) ((y)^((x)|(~(z))))

/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : constant T[i] */
#define SLIM_MD5_T00 0xd76aa478
#define SLIM_MD5_T01 0xe8c7b756
#define SLIM_MD5_T02 0x242070db
#define SLIM_MD5_T03 0xc1bdceee
#define SLIM_MD5_T04 0xf57c0faf
#define SLIM_MD5_T05 0x4787c62a
#define SLIM_MD5_T06 0xa8304613
#define SLIM_MD5_T07 0xfd469501
#define SLIM_MD5_T08 0x698098d8
#define SLIM_MD5_T09 0x8b44f7af
#define SLIM_MD5_T10 0xffff5bb1
#define SLIM_MD5_T11 0x895cd7be
#define SLIM_MD5_T12 0x6b901122
#define SLIM_MD5_T13 0xfd987193
#define SLIM_MD5_T14 0xa679438e
#define SLIM_MD5_T15 0x49b40821
#define SLIM_MD5_T16 0xf61e2562
#define SLIM_MD5_T17 0xc040b340
#define SLIM_MD5_T18 0x265e5a51
#define SLIM_MD5_T19 0xe9b6c7aa
#define SLIM_MD5_T20 0xd62f105d
#define SLIM_MD5_T21 0x02441453
#define SLIM_MD5_T22 0xd8a1e681
#define SLIM_MD5_T23 0xe7d3fbc8
#define SLIM_MD5_T24 0x21e1cde6
#define SLIM_MD5_T25 0xc33707d6
#define SLIM_MD5_T26 0xf4d50d87
#define SLIM_MD5_T27 0x455a14ed
#define SLIM_MD5_T28 0xa9e3e905
#define SLIM_MD5_T29 0xfcefa3f8
#define SLIM_MD5_T30 0x676f02d9
#define SLIM_MD5_T31 0x8d2a4c8a
#define SLIM_MD5_T32 0xfffa3942
#define SLIM_MD5_T33 0x8771f681
#define SLIM_MD5_T34 0x6d9d6122
#define SLIM_MD5_T35 0xfde5380c
#define SLIM_MD5_T36 0xa4beea44
#define SLIM_MD5_T37 0x4bdecfa9
#define SLIM_MD5_T38 0xf6bb4b60
#define SLIM_MD5_T39 0xbebfbc70
#define SLIM_MD5_T40 0x289b7ec6
#define SLIM_MD5_T41 0xeaa127fa
#define SLIM_MD5_T42 0xd4ef3085
#define SLIM_MD5_T43 0x04881d05
#define SLIM_MD5_T44 0xd9d4d039
#define SLIM_MD5_T45 0xe6db99e5
#define SLIM_MD5_T46 0x1fa27cf8
#define SLIM_MD5_T47 0xc4ac5665
#define SLIM_MD5_T48 0xf4292244
#define SLIM_MD5_T49 0x432aff97
#define SLIM_MD5_T50 0xab9423a7
#define SLIM_MD5_T51 0xfc93a039
#define SLIM_MD5_T52 0x655b59c3
#define SLIM_MD5_T53 0x8f0ccc92
#define SLIM_MD5_T54 0xffeff47d
#define SLIM_MD5_T55 0x85845dd1
#define SLIM_MD5_T56 0x6fa87e4f
#define SLIM_MD5_T57 0xfe2ce6e0
#define SLIM_MD5_T58 0xa3014314
#define SLIM_MD5_T59 0x4e0811a1
#define SLIM_MD5_T60 0xf7537e82
#define SLIM_MD5_T61 0xbd3af235
#define SLIM_MD5_T62 0x2ad7d2bb
#define SLIM_MD5_T63 0xeb86d391


#if !defined(SLIM_MD5_UNROLL_TRANSFORM)
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : constant T[i] (Round 1) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_T1[16] = {
	SLIM_MD5_T00, SLIM_MD5_T01, SLIM_MD5_T02, SLIM_MD5_T03,
	SLIM_MD5_T04, SLIM_MD5_T05, SLIM_MD5_T06, SLIM_MD5_T07,
	SLIM_MD5_T08, SLIM_MD5_T09, SLIM_MD5_T10, SLIM_MD5_T11,
	SLIM_MD5_T12, SLIM_MD5_T13, SLIM_MD5_T14, SLIM_MD5_T15
};
#if !defined(SLIM_MD5_RISC_OPTIMIZE)
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : table for index of X[k] and constant T[i] (Round 2) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_KT2[16][2] = {
	{ 1, SLIM_MD5_T16}, { 6, SLIM_MD5_T17}, {11, SLIM_MD5_T18}, { 0, SLIM_MD5_T19},
	{ 5, SLIM_MD5_T20}, {10, SLIM_MD5_T21}, {15, SLIM_MD5_T22}, { 4, SLIM_MD5_T23},
	{ 9, SLIM_MD5_T24}, {14, SLIM_MD5_T25}, { 3, SLIM_MD5_T26}, { 8, SLIM_MD5_T27},
	{13, SLIM_MD5_T28}, { 2, SLIM_MD5_T29}, { 7, SLIM_MD5_T30}, {12, SLIM_MD5_T31}
};
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : table for index of X[k] and constant T[i] (Round 3) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_KT3[16][2] = {
	{ 5, SLIM_MD5_T32}, { 8, SLIM_MD5_T33}, {11, SLIM_MD5_T34}, {14, SLIM_MD5_T35},
	{ 1, SLIM_MD5_T36}, { 4, SLIM_MD5_T37}, { 7, SLIM_MD5_T38}, {10, SLIM_MD5_T39},
	{13, SLIM_MD5_T40}, { 0, SLIM_MD5_T41}, { 3, SLIM_MD5_T42}, { 6, SLIM_MD5_T43},
	{ 9, SLIM_MD5_T44}, {12, SLIM_MD5_T45}, {15, SLIM_MD5_T46}, { 2, SLIM_MD5_T47}
};
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : table for index of X[k] and constant T[i] (Round 4) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_KT4[16][2] = {
	{ 0, SLIM_MD5_T48}, { 7, SLIM_MD5_T49}, {14, SLIM_MD5_T50}, { 5, SLIM_MD5_T51},
	{12, SLIM_MD5_T52}, { 3, SLIM_MD5_T53}, {10, SLIM_MD5_T54}, { 1, SLIM_MD5_T55},
	{ 8, SLIM_MD5_T56}, {15, SLIM_MD5_T57}, { 6, SLIM_MD5_T58}, {13, SLIM_MD5_T59},
	{ 4, SLIM_MD5_T60}, {11, SLIM_MD5_T61}, { 2, SLIM_MD5_T62}, { 9, SLIM_MD5_T63}
};
#else /* SLIM_MD5_RISC_OPTIMIZE */
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : table for index of X[k] and constant T[i] (Round 2) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_KT2[16][2] = {
	{ 4, SLIM_MD5_T16}, {24, SLIM_MD5_T17}, {44, SLIM_MD5_T18}, { 0, SLIM_MD5_T19},
	{20, SLIM_MD5_T20}, {40, SLIM_MD5_T21}, {60, SLIM_MD5_T22}, {16, SLIM_MD5_T23},
	{36, SLIM_MD5_T24}, {56, SLIM_MD5_T25}, {12, SLIM_MD5_T26}, {32, SLIM_MD5_T27},
	{52, SLIM_MD5_T28}, { 8, SLIM_MD5_T29}, {28, SLIM_MD5_T30}, {48, SLIM_MD5_T31}
};
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : table for index of X[k] and constant T[i] (Round 3) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_KT3[16][2] = {
	{20, SLIM_MD5_T32}, {32, SLIM_MD5_T33}, {44, SLIM_MD5_T34}, {56, SLIM_MD5_T35},
	{ 4, SLIM_MD5_T36}, {16, SLIM_MD5_T37}, {28, SLIM_MD5_T38}, {40, SLIM_MD5_T39},
	{52, SLIM_MD5_T40}, { 0, SLIM_MD5_T41}, {12, SLIM_MD5_T42}, {24, SLIM_MD5_T43},
	{36, SLIM_MD5_T44}, {48, SLIM_MD5_T45}, {60, SLIM_MD5_T46}, { 8, SLIM_MD5_T47}
};
/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : table for index of X[k] and constant T[i] (Round 4) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_KT4[16][2] = {
	{ 0, SLIM_MD5_T48}, {28, SLIM_MD5_T49}, {56, SLIM_MD5_T50}, {20, SLIM_MD5_T51},
	{48, SLIM_MD5_T52}, {12, SLIM_MD5_T53}, {40, SLIM_MD5_T54}, { 4, SLIM_MD5_T55},
	{32, SLIM_MD5_T56}, {60, SLIM_MD5_T57}, {24, SLIM_MD5_T58}, {52, SLIM_MD5_T59},
	{16, SLIM_MD5_T60}, {44, SLIM_MD5_T61}, { 8, SLIM_MD5_T62}, {36, SLIM_MD5_T63}
};
#endif /* SLIM_MD5_RISC_OPTIMIZE */
#endif /* SLIM_MD5_UNROLL_TRANSFORM */

/* Maigc number for endian check */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_MD5_Magic = 0x4d443520;	/* "MD5 " */


static void
slim_md5_byte_reverse(slim_word *inout_buf)
{
	slim_word tmp;
	slim_int i;

	/* Find out what the byte order. If little endian, do nothing */
	if (*((slim_char *)&cSlim_MD5_Magic) == SLIM_C('M')) {
		for (i = 0; i < 64 / 4; i++) {
			tmp = inout_buf[i];
			tmp = (tmp << 16) | (tmp >> 16);
			inout_buf[i] = ((tmp & 0xff00ff00) >> 8) | ((tmp & 0x00ff00ff) << 8);
		}
	}
}

/* rfc1321 3.4 Step 4. Process Message in 16-Word Blocks : Hash Computing Round */
#if !defined(SLIM_MD5_UNROLL_TRANSFORM)
/* Round 1 */
#define SLIM_MD5_R1(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_F((b),(c),(d))+wp[(i)]+cSlim_MD5_T1[(i)]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#if !defined(SLIM_MD5_RISC_OPTIMIZE)
/* Round 2 */
#define SLIM_MD5_R2(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_G((b),(c),(d))+wp[cSlim_MD5_KT2[(i)][0]]+cSlim_MD5_KT2[(i)][1]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
/* Round 3 */
#define SLIM_MD5_R3(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_H((b),(c),(d))+wp[cSlim_MD5_KT3[(i)][0]]+cSlim_MD5_KT3[(i)][1]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
/* Round 4 */
#define SLIM_MD5_R4(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_I((b),(c),(d))+wp[cSlim_MD5_KT4[(i)][0]]+cSlim_MD5_KT4[(i)][1]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#else /* SLIM_MD5_RISC_OPTIMIZE */
/* Round 2 */
#define SLIM_MD5_R2(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_G((b),(c),(d))+*((slim_word*)((slim_byte*)wp+cSlim_MD5_KT2[(i)][0])) \
		+cSlim_MD5_KT2[(i)][1]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
/* Round 3 */
#define SLIM_MD5_R3(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_H((b),(c),(d))+*((slim_word*)((slim_byte*)wp+cSlim_MD5_KT3[(i)][0])) \
		+cSlim_MD5_KT3[(i)][1]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
/* Round 4 */
#define SLIM_MD5_R4(a,b,c,d,s,i)	\
	tmp=(a)+SLIM_MD5_I((b),(c),(d))+*((slim_word*)((slim_byte*)wp+cSlim_MD5_KT4[(i)][0])) \
		+cSlim_MD5_KT4[(i)][1]; \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#endif /* SLIM_MD5_RISC_OPTIMIZE */
#else /* SLIM_MD5_UNROLL_TRANSFORM */
#define SLIM_MD5_R1(a,b,c,d,s,i,t)	\
	tmp=(a)+SLIM_MD5_F((b),(c),(d))+wp[(i)]+(t); \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#define SLIM_MD5_R2(a,b,c,d,s,i,t)	\
	tmp=(a)+SLIM_MD5_G((b),(c),(d))+wp[(i)]+(t); \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#define SLIM_MD5_R3(a,b,c,d,s,i,t)	\
	tmp=(a)+SLIM_MD5_H((b),(c),(d))+wp[(i)]+(t); \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#define SLIM_MD5_R4(a,b,c,d,s,i,t)	\
	tmp=(a)+SLIM_MD5_I((b),(c),(d))+wp[(i)]+(t); \
	(a)=(b)+SLIM_MD5_ROTL(tmp,(s))
#endif /* SLIM_MD5_UNROLL_TRANSFORM */

static void
TMD5_Transform(TMD5 *self)
{
	slim_word *wp, a, b, c, d, tmp;
#if !defined(SLIM_MD5_UNROLL_TRANSFORM)
	slim_int i;
#endif /* SLIM_MD5_UNROLL_TRANSFORM */

	wp = self->fData;
	a = self->fDigest[0];
	b = self->fDigest[1];
	c = self->fDigest[2];
	d = self->fDigest[3];

#if !defined(SLIM_MD5_UNROLL_TRANSFORM)
	for (i = 0; i < 16; i += 4) {
		SLIM_MD5_R1(a, b, c, d,  7, i);
		SLIM_MD5_R1(d, a, b, c, 12, i+1);
		SLIM_MD5_R1(c, d, a, b, 17, i+2);
		SLIM_MD5_R1(b, c, d, a, 22, i+3);
	}
	for (i = 0; i < 16; i += 4) {
		SLIM_MD5_R2(a, b, c, d,  5, i);
		SLIM_MD5_R2(d, a, b, c,  9, i+1);
		SLIM_MD5_R2(c, d, a, b, 14, i+2);
		SLIM_MD5_R2(b, c, d, a, 20, i+3);
	}
	for (i = 0; i < 16; i += 4) {
		SLIM_MD5_R3(a, b, c, d,  4, i);
		SLIM_MD5_R3(d, a, b, c, 11, i+1);
		SLIM_MD5_R3(c, d, a, b, 16, i+2);
		SLIM_MD5_R3(b, c, d, a, 23, i+3);
	}
	for (i = 0; i < 16; i += 4) {
		SLIM_MD5_R4(a, b, c, d,  6, i);
		SLIM_MD5_R4(d, a, b, c, 10, i+1);
		SLIM_MD5_R4(c, d, a, b, 15, i+2);
		SLIM_MD5_R4(b, c, d, a, 21, i+3);
	}
#else /* SLIM_MD5_UNROLL_TRANSFORM */
    SLIM_MD5_R1(a, b, c, d,  7,  0, SLIM_MD5_T00);
    SLIM_MD5_R1(d, a, b, c, 12,  1, SLIM_MD5_T01);
    SLIM_MD5_R1(c, d, a, b, 17,  2, SLIM_MD5_T02);
    SLIM_MD5_R1(b, c, d, a, 22,  3, SLIM_MD5_T03);
    SLIM_MD5_R1(a, b, c, d,  7,  4, SLIM_MD5_T04);
    SLIM_MD5_R1(d, a, b, c, 12,  5, SLIM_MD5_T05);
    SLIM_MD5_R1(c, d, a, b, 17,  6, SLIM_MD5_T06);
    SLIM_MD5_R1(b, c, d, a, 22,  7, SLIM_MD5_T07);
    SLIM_MD5_R1(a, b, c, d,  7,  8, SLIM_MD5_T08);
    SLIM_MD5_R1(d, a, b, c, 12,  9, SLIM_MD5_T09);
    SLIM_MD5_R1(c, d, a, b, 17, 10, SLIM_MD5_T10);
    SLIM_MD5_R1(b, c, d, a, 22, 11, SLIM_MD5_T11);
    SLIM_MD5_R1(a, b, c, d,  7, 12, SLIM_MD5_T12);
    SLIM_MD5_R1(d, a, b, c, 12, 13, SLIM_MD5_T13);
    SLIM_MD5_R1(c, d, a, b, 17, 14, SLIM_MD5_T14);
    SLIM_MD5_R1(b, c, d, a, 22, 15, SLIM_MD5_T15);
    SLIM_MD5_R2(a, b, c, d,  5,  1, SLIM_MD5_T16);
    SLIM_MD5_R2(d, a, b, c,  9,  6, SLIM_MD5_T17);
    SLIM_MD5_R2(c, d, a, b, 14, 11, SLIM_MD5_T18);
    SLIM_MD5_R2(b, c, d, a, 20,  0, SLIM_MD5_T19);
    SLIM_MD5_R2(a, b, c, d,  5,  5, SLIM_MD5_T20);
    SLIM_MD5_R2(d, a, b, c,  9, 10, SLIM_MD5_T21);
    SLIM_MD5_R2(c, d, a, b, 14, 15, SLIM_MD5_T22);
    SLIM_MD5_R2(b, c, d, a, 20,  4, SLIM_MD5_T23);
    SLIM_MD5_R2(a, b, c, d,  5,  9, SLIM_MD5_T24);
    SLIM_MD5_R2(d, a, b, c,  9, 14, SLIM_MD5_T25);
    SLIM_MD5_R2(c, d, a, b, 14,  3, SLIM_MD5_T26);
    SLIM_MD5_R2(b, c, d, a, 20,  8, SLIM_MD5_T27);
    SLIM_MD5_R2(a, b, c, d,  5, 13, SLIM_MD5_T28);
    SLIM_MD5_R2(d, a, b, c,  9,  2, SLIM_MD5_T29);
    SLIM_MD5_R2(c, d, a, b, 14,  7, SLIM_MD5_T30);
    SLIM_MD5_R2(b, c, d, a, 20, 12, SLIM_MD5_T31);
    SLIM_MD5_R3(a, b, c, d,  4,  5, SLIM_MD5_T32);
    SLIM_MD5_R3(d, a, b, c, 11,  8, SLIM_MD5_T33);
    SLIM_MD5_R3(c, d, a, b, 16, 11, SLIM_MD5_T34);
    SLIM_MD5_R3(b, c, d, a, 23, 14, SLIM_MD5_T35);
    SLIM_MD5_R3(a, b, c, d,  4,  1, SLIM_MD5_T36);
    SLIM_MD5_R3(d, a, b, c, 11,  4, SLIM_MD5_T37);
    SLIM_MD5_R3(c, d, a, b, 16,  7, SLIM_MD5_T38);
    SLIM_MD5_R3(b, c, d, a, 23, 10, SLIM_MD5_T39);
    SLIM_MD5_R3(a, b, c, d,  4, 13, SLIM_MD5_T40);
    SLIM_MD5_R3(d, a, b, c, 11,  0, SLIM_MD5_T41);
    SLIM_MD5_R3(c, d, a, b, 16,  3, SLIM_MD5_T42);
    SLIM_MD5_R3(b, c, d, a, 23,  6, SLIM_MD5_T43);
    SLIM_MD5_R3(a, b, c, d,  4,  9, SLIM_MD5_T44);
    SLIM_MD5_R3(d, a, b, c, 11, 12, SLIM_MD5_T45);
    SLIM_MD5_R3(c, d, a, b, 16, 15, SLIM_MD5_T46);
    SLIM_MD5_R3(b, c, d, a, 23,  2, SLIM_MD5_T47);
    SLIM_MD5_R4(a, b, c, d,  6,  0, SLIM_MD5_T48);
    SLIM_MD5_R4(d, a, b, c, 10,  7, SLIM_MD5_T49);
    SLIM_MD5_R4(c, d, a, b, 15, 14, SLIM_MD5_T50);
    SLIM_MD5_R4(b, c, d, a, 21,  5, SLIM_MD5_T51);
    SLIM_MD5_R4(a, b, c, d,  6, 12, SLIM_MD5_T52);
    SLIM_MD5_R4(d, a, b, c, 10,  3, SLIM_MD5_T53);
    SLIM_MD5_R4(c, d, a, b, 15, 10, SLIM_MD5_T54);
    SLIM_MD5_R4(b, c, d, a, 21,  1, SLIM_MD5_T55);
    SLIM_MD5_R4(a, b, c, d,  6,  8, SLIM_MD5_T56);
    SLIM_MD5_R4(d, a, b, c, 10, 15, SLIM_MD5_T57);
    SLIM_MD5_R4(c, d, a, b, 15,  6, SLIM_MD5_T58);
    SLIM_MD5_R4(b, c, d, a, 21, 13, SLIM_MD5_T59);
    SLIM_MD5_R4(a, b, c, d,  6,  4, SLIM_MD5_T60);
    SLIM_MD5_R4(d, a, b, c, 10, 11, SLIM_MD5_T61);
    SLIM_MD5_R4(c, d, a, b, 15,  2, SLIM_MD5_T62);
    SLIM_MD5_R4(b, c, d, a, 21,  9, SLIM_MD5_T63);
#endif /* SLIM_MD5_UNROLL_TRANSFORM */

	self->fDigest[0] += a;
	self->fDigest[1] += b;
	self->fDigest[2] += c;
	self->fDigest[3] += d;
}

/* API */
void
TMD5_Initialize(TMD5 *self)
{
	/* initialize Hash Value */
	self->fDigest[0] = SLIM_MD5_AINIT;
	self->fDigest[1] = SLIM_MD5_BINIT;
	self->fDigest[2] = SLIM_MD5_CINIT;
	self->fDigest[3] = SLIM_MD5_DINIT;

	/* initialize byte count */
	self->fCountHi = 0;
	self->fCountLo = 0;
}

/* update MD5 according to data block(512bits= 64bytes), following code assumes buffer size is multiple */
void
TMD5_Update(TMD5 *self, slim_byte *in_buf, slim_word in_len)
{
	slim_word offset, padd_len;

	/* calculate the beginning index of self->fData in which we must concatenate the input bytes, in_buf.
	   This operation must be done before the following bytecount update of self->fCount */
	offset = self->fCountLo & 0x3f;

	/* Update byte count */
	if (self->fCountLo + in_len < self->fCountLo) {
		self->fCountHi++;	/* Carry from low to high byte count */
	}
	self->fCountLo += in_len;

	/* test whether the sum of the length of a cached data and that of a currently given data exceeds 64bytes */
	if (offset + in_len >= 64) {
		/* copy some first bytes of in_buf into self->fData
		   so that self->fData might have 64bytes data exactly */
		padd_len = 64 - offset;
		slim_memcpy((slim_byte*)self->fData + offset, in_buf, padd_len);
		slim_md5_byte_reverse(self->fData);
		TMD5_Transform(self);
		in_buf += padd_len;
		in_len -= padd_len;

		/* Process data in 64bytes chunks */
		while (in_len >= 64) {
			slim_memcpy(self->fData, in_buf, 64);
			slim_md5_byte_reverse(self->fData);
			TMD5_Transform(self);
			in_buf += 64;
			in_len -= 64;
		}
		slim_memcpy(self->fData, in_buf, in_len);
	} else {
		/* Since the sum does not reach 64 bytes, no transform is needed */
		slim_memcpy((slim_byte*)self->fData + offset, in_buf, in_len);
	}
}

/* MD5 process unit is 1 block (=512bits=64bytes), so message should be padded.
   rfc1321 3.1 Step 1. and 3.2 Step 2. describes this method.
   1. add one bit "1".
   2. add some "0" bits, until 8bytes(64bits) remains in block.
   3. set message bit counts at last 8bytes.
   Be careful when last block length > 512bits - 64bits, in this case, another block should be added. */
void
TMD5_Finalize(TMD5 *self, slim_byte *out_digest)
{
	slim_word offset, tmp;
	slim_int i;

	/* modulo of 512bist=64bytes */
	offset = self->fCountLo & 0x3f;

	/* first, add 0x80 = 1000 0000 */
	*((slim_byte *)self->fData + (offset++)) = 0x80;

	/* add padding until 56bytes */
	if (offset > 56) {
		/* in case, another block will be added */
		slim_memset((slim_byte *)self->fData + offset, 0, 64 - offset);
		slim_md5_byte_reverse(self->fData);
		TMD5_Transform(self);
		/* clear last block */
		slim_memset(self->fData, 0, 56); /* no byte reverse is needed */
	} else {
		/* easy case */
		slim_memset((slim_byte *)self->fData + offset, 0, 56 - offset);
		slim_md5_byte_reverse(self->fData); /* excessive two words */
	}

	/* add message bit length, low-order word first */
	self->fData[14] = self->fCountLo << 3;
	self->fData[15] = (self->fCountHi << 3) | (self->fCountLo >> 29);

	TMD5_Transform(self);

	/* set digest */
	if (out_digest != slim_nil) {
		/*  begin with the low-order byte of fDigest[0],
			end with the high-order byte of fDigest[3]. */
#if !defined(SLIM_MD5_RISC_OPTIMIZE)
		for (i = 0; i < 4; i++) {
			tmp = self->fDigest[i];
			out_digest[i * 4] = (slim_byte)tmp;
			out_digest[i * 4 + 1] = (slim_byte)(tmp >>  8);
			out_digest[i * 4 + 2] = (slim_byte)(tmp >> 16);
			out_digest[i * 4 + 3] = (slim_byte)(tmp >> 24);
		}
#else
		for (i = 0; i < 4; i++) {
			tmp = self->fDigest[i];
			out_digest[i * 4] = (slim_byte)tmp;
			tmp >>= 8;
			out_digest[i * 4 + 1] = (slim_byte)tmp;
			tmp >>= 8;
			out_digest[i * 4 + 2] = (slim_byte)tmp;
			tmp >>= 8;
			out_digest[i * 4 + 3] = (slim_byte)tmp;
		}
#endif
	}

	/* Zeroize sensitive information */
	slim_memset(self, 0, sizeof(TMD5));
}

#endif /* SLIM_CONFIG_CRYPT_USE_MD5 */
