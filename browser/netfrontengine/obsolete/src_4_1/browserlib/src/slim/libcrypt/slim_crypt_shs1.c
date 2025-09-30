/*
	slim_crypt_shs1.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

/* Secure Hash Standard (FIPS 180-2).	*/
/* Secure Hash Algorithm, SHA-1.		*/

#ifdef SLIM_CONFIG_CRYPT_USE_SHA1

/*
	Notes:

		If SLIM_SHA1_UNROLL_TRANSFORM is defined,
		transformation become about 20% faster.
		However, ROM size increases about 3.5K bytes.
*/

#ifdef SLIM_CONFIG_MORESPEED
#define SLIM_SHA1_UNROLL_TRANSFORM
#endif


#define SLIM_SHA1_RISC_OPTIMIZE
	/*	For efficient code generation of C compiler(mainly RISC).
		- Simplify index calculation of array using the pointer cast.
		- Reuse a shifted result.										*/

/* FIPS 180-2 4.2.1 : constant K(0),K(1),,,K(79) */
#define SLIM_SHA1_K1	0x5a827999	/* t= 0~19 */
#define SLIM_SHA1_K2	0x6ed9eba1	/* t=20~39 */
#define SLIM_SHA1_K3	0x8f1bbcdc	/* t=40~59 */
#define SLIM_SHA1_K4	0xca62c1d6	/* t=60~79 */

/* FIPS 180-2 5.3.1 : initial Hash Value */
#define SLIM_SHA1_H0INIT	0x67452301
#define SLIM_SHA1_H1INIT	0xefcdab89
#define SLIM_SHA1_H2INIT	0x98badcfe
#define SLIM_SHA1_H3INIT	0x10325476
#define SLIM_SHA1_H4INIT	0xc3d2e1f0

/* FIPS 180-2 3.2 (5) : 32bit word left rotate */
#define SLIM_SHA1_ROTL(n,x)	(((x)<<(n))|((x)>>(32-(n))))

/* FIPS 180-2 4.1.1 : SHA1 functions x,y,z:32bit word */
/* 		CH : (x&y)^(~x&z) == z^(x&(y^z))			*/
/* 		MAJ : (x&y)^(x&z)^(y&z) == (x&(y|z))|(y&z)	*/
#define SLIM_SHA1_CH(x,y,z)		((z)^((x)&((y)^(z))))		/* t= 0~19 */
#define SLIM_SHA1_PARITY(x,y,z)	((x)^(y)^(z))		  		/* t=20~39,60~79 */
#define SLIM_SHA1_MAJ(x,y,z)	(((x)&((y)|(z)))|((y)&(z)))	/* t=40~59 */


#if !defined(SLIM_SHA1_UNROLL_TRANSFORM)
/* FIPS 180-2 6.1.3 : index table for W[(t+13)&0x0f]^W[(t+8)&0x0f]^W[(t+2)&0x0f]^W[t&0x0f] */
#if !defined(SLIM_SHA1_RISC_OPTIMIZE)
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA1_XORI[28][4] = {
	{ 1, 12,  6,  4}, { 2, 13,  7,  5}, { 3, 14,  8,  6}, { 4, 15,  9,  7}, /* t=20~39 start line is here */
	{ 5,  0, 10,  8}, { 6,  1, 11,  9}, { 7,  2, 12, 10}, { 8,  3, 13, 11}, /* t=40~59 start line is here */
	{ 9,  4, 14, 12}, {10,  5, 15, 13}, {11,  6,  0, 14}, {12,  7,  1, 15}, /* t=60~79 start line is here */
	{13,  8,  2,  0}, {14,  9,  3,  1}, {15, 10,  4,  2}, { 0, 11,  5,  3},
	{ 1, 12,  6,  4}, { 2, 13,  7,  5}, { 3, 14,  8,  6}, { 4, 15,  9,  7},
	{ 5,  0, 10,  8}, { 6,  1, 11,  9}, { 7,  2, 12, 10}, { 8,  3, 13, 11},
	{ 9,  4, 14, 12}, {10,  5, 15, 13}, {11,  6,  0, 14}, {12,  7,  1, 15}
};
#else /* SLIM_SHA1_RISC_OPTIMIZE */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA1_XORI[28][4] = {
    { 4, 48, 24, 16}, { 8, 52, 28, 20}, {12, 56, 32, 24}, {16, 60, 36, 28}, /* t=20~39 start line is here */
    {20,  0, 40, 32}, {24,  4, 44, 36}, {28,  8, 48, 40}, {32, 12, 52, 44}, /* t=40~59 start line is here */
    {36, 16, 56, 48}, {40, 20, 60, 52}, {44, 24,  0, 56}, {48, 28,  4, 60}, /* t=60~79 start line is here */
    {52, 32,  8,  0}, {56, 36, 12,  4}, {60, 40, 16,  8}, { 0, 44, 20, 12},
    { 4, 48, 24, 16}, { 8, 52, 28, 20}, {12, 56, 32, 24}, {16, 60, 36, 28},
    {20,  0, 40, 32}, {24,  4, 44, 36}, {28,  8, 48, 40}, {32, 12, 52, 44},
    {36, 16, 56, 48}, {40, 20, 60, 52}, {44, 24,  0, 56}, {48, 28,  4, 60}
};
#endif /* SLIM_SHA1_RISC_OPTIMIZE */
#endif /* SLIM_SHA1_UNROLL_TRANSFORM */

/* Maigc number for endian check */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA1_Magic = 0x53484131;	/* "SHA1" */

static void
slim_sha1_byte_reverse(slim_word *inout_buf)
{
	slim_word tmp;
	slim_int i;

	/* Find out what the byte order. If big endian, do nothing */
	if (*((slim_char *)&cSlim_SHA1_Magic) != SLIM_C('S')) {
		for (i = 0; i < 64 / 4; i++) {
			tmp = inout_buf[i];
			tmp = (tmp << 16) | (tmp >> 16);
			inout_buf[i] = ((tmp & 0xff00ff00) >> 8) | ((tmp & 0x00ff00ff) << 8);
		}
	}
}

/* FIPS 180-2 6.1.3 : Hash Computing Round */
/* t= 0~15 */
#define SLIM_SHA1_R0(a,b,c,d,e,i)	\
	(e)+= SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_CH((b),(c),(d))+*(wp+(i))+SLIM_SHA1_K1; \
	(b)=SLIM_SHA1_ROTL(30,(b))
/* t= 16~19 */
#define SLIM_SHA1_R1(a,b,c,d,e,i)	\
	tmp=*(wp+(((i)+13)&0x0f))^*(wp+(((i)+8)&0x0f))^*(wp+(((i)+2)&0x0f))^*(wp+((i)&0x0f)); \
	tmp=*(wp+((i)&0x0f))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_CH((b),(c),(d))+tmp+SLIM_SHA1_K1; \
	(b)=SLIM_SHA1_ROTL(30,(b))
#if !defined(SLIM_SHA1_UNROLL_TRANSFORM)
#if !defined(SLIM_SHA1_RISC_OPTIMIZE)
/* t= 20~39 */
#define SLIM_SHA1_R2(a,b,c,d,e,i)	\
	tmp=*(wp+cSlim_SHA1_XORI[(i)][0])^*(wp+cSlim_SHA1_XORI[(i)][1]) \
		^*(wp+cSlim_SHA1_XORI[(i)][2])^*(wp+cSlim_SHA1_XORI[(i)][3]); \
	tmp=*(wp+cSlim_SHA1_XORI[(i)][3])=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_PARITY((b),(c),(d))+tmp+SLIM_SHA1_K2; \
	(b)=SLIM_SHA1_ROTL(30,(b))
/* t= 40~59 */
#define SLIM_SHA1_R3(a,b,c,d,e,i)	\
	tmp=*(wp+cSlim_SHA1_XORI[(i)][0])^*(wp+cSlim_SHA1_XORI[(i)][1]) \
		^*(wp+cSlim_SHA1_XORI[(i)][2])^*(wp+cSlim_SHA1_XORI[(i)][3]); \
	tmp=*(wp+cSlim_SHA1_XORI[(i)][3])=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_MAJ((b),(c),(d))+tmp+SLIM_SHA1_K3; \
	(b)=SLIM_SHA1_ROTL(30,(b))
/* t= 60~79 */
#define SLIM_SHA1_R4(a,b,c,d,e,i)	\
	tmp=*(wp+cSlim_SHA1_XORI[(i)][0])^*(wp+cSlim_SHA1_XORI[(i)][1]) \
		^*(wp+cSlim_SHA1_XORI[(i)][2])^*(wp+cSlim_SHA1_XORI[(i)][3]); \
	tmp=*(wp+cSlim_SHA1_XORI[(i)][3])=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_PARITY((b),(c),(d))+tmp+SLIM_SHA1_K4; \
	(b)=SLIM_SHA1_ROTL(30, (b))
#else /* SLIM_SHA1_RISC_OPTIMIZE */
/* t= 20~39 */
#define SLIM_SHA1_R2(a,b,c,d,e,i)	\
	tmp=*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][0])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][1])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][2])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][3])); \
	tmp=*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][3]))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_PARITY((b),(c),(d))+tmp+SLIM_SHA1_K2; \
	(b)=SLIM_SHA1_ROTL(30,(b))
/* t= 40~59 */
#define SLIM_SHA1_R3(a,b,c,d,e,i)	\
	tmp=*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][0])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][1])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][2])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][3])); \
	tmp=*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][3]))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_MAJ((b),(c),(d))+tmp+SLIM_SHA1_K3; \
	(b)=SLIM_SHA1_ROTL(30,(b))
/* t= 60~79 */
#define SLIM_SHA1_R4(a,b,c,d,e,i)	\
	tmp=*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][0])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][1])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][2])) \
		^*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][3])); \
	tmp=*((slim_word*)((slim_byte*)wp+cSlim_SHA1_XORI[(i)][3]))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_PARITY((b),(c),(d))+tmp+SLIM_SHA1_K4; \
	(b)=SLIM_SHA1_ROTL(30, (b))
#endif /* SLIM_SHA1_RISC_OPTIMIZE */
#else /* SLIM_SHA1_UNROLL_TRANSFORM */
/* t= 20~39 */
#define SLIM_SHA1_R2(a,b,c,d,e,i)	\
	tmp=*(wp+(((i)+13)&0x0f))^*(wp+(((i)+8)&0x0f))^*(wp+(((i)+2)&0x0f))^*(wp+((i)&0x0f)); \
	tmp=*(wp+((i)&0x0f))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_PARITY((b),(c),(d))+tmp+SLIM_SHA1_K2; \
	(b)= SLIM_SHA1_ROTL(30,(b))
/* t= 40~59 */
#define SLIM_SHA1_R3(a,b,c,d,e,i)	\
	tmp=*(wp+(((i)+13)&0x0f))^*(wp+(((i)+8)&0x0f))^*(wp+(((i)+2)&0x0f))^*(wp+((i)&0x0f)); \
	tmp=*(wp+((i)&0x0f))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_MAJ((b),(c),(d))+tmp+SLIM_SHA1_K3; \
	(b)= SLIM_SHA1_ROTL(30,(b))
/* t= 60~79 */
#define SLIM_SHA1_R4(a,b,c,d,e,i)	\
	tmp=*(wp+(((i)+13)&0x0f))^*(wp+(((i)+8)&0x0f))^*(wp+(((i)+2)&0x0f))^*(wp+((i)&0x0f)); \
	tmp=*(wp+((i)&0x0f))=SLIM_SHA1_ROTL(1,tmp); \
	(e)+=SLIM_SHA1_ROTL(5,(a))+SLIM_SHA1_PARITY((b),(c),(d))+tmp+SLIM_SHA1_K4; \
	(b)=SLIM_SHA1_ROTL(30, (b))
#endif /* SLIM_SHA1_UNROLL_TRANSFORM */

static void
TSHS_Transform(TSHS *self)
{
	/* The used method is "FIPS 180-2 6.1.3 Alternate Method for Computing a SHA-1 Message Digest" */
	/* Because the main purposes want to eliminate that 320bytes stack is used */

	slim_word *wp, a, b, c, d, e, tmp;
#if !defined(SLIM_SHA1_UNROLL_TRANSFORM)
	slim_int i;
#endif

	wp = self->fData;
	a = self->fDigest[0];
	b = self->fDigest[1];
	c = self->fDigest[2];
	d = self->fDigest[3];
	e = self->fDigest[4];

#if !defined(SLIM_SHA1_UNROLL_TRANSFORM)
	for (i = 0; i < 15; i += 5) {
		SLIM_SHA1_R0(a, b, c, d, e, i);
		SLIM_SHA1_R0(e, a, b, c, d, i+1);
		SLIM_SHA1_R0(d, e, a, b, c, i+2);
		SLIM_SHA1_R0(c, d, e, a, b, i+3);
		SLIM_SHA1_R0(b, c, d, e, a, i+4);
	}
	SLIM_SHA1_R0(a, b, c, d, e, 15);
	SLIM_SHA1_R1(e, a, b, c, d, 16);
	SLIM_SHA1_R1(d, e, a, b, c, 17);
	SLIM_SHA1_R1(c, d, e, a, b, 18);
	SLIM_SHA1_R1(b, c, d, e, a, 19);
	for (i = 0; i < 20; i += 5) {
		SLIM_SHA1_R2(a, b, c, d, e, i);
		SLIM_SHA1_R2(e, a, b, c, d, i+1);
		SLIM_SHA1_R2(d, e, a, b, c, i+2);
		SLIM_SHA1_R2(c, d, e, a, b, i+3);
		SLIM_SHA1_R2(b, c, d, e, a, i+4);
	}
	for (i = 4; i < 20 + 4; i += 5) {
		SLIM_SHA1_R3(a, b, c, d, e, i);
		SLIM_SHA1_R3(e, a, b, c, d, i+1);
		SLIM_SHA1_R3(d, e, a, b, c, i+2);
		SLIM_SHA1_R3(c, d, e, a, b, i+3);
		SLIM_SHA1_R3(b, c, d, e, a, i+4);
	}
	for (i = 8; i < 20 + 8; i += 5) {
		SLIM_SHA1_R4(a, b, c, d, e, i);
		SLIM_SHA1_R4(e, a, b, c, d, i+1);
		SLIM_SHA1_R4(d, e, a, b, c, i+2);
		SLIM_SHA1_R4(c, d, e, a, b, i+3);
		SLIM_SHA1_R4(b, c, d, e, a, i+4);
	}
#else /* SLIM_SHA1_UNROLL_TRANSFORM */
	SLIM_SHA1_R0(a, b, c, d, e,  0);
	SLIM_SHA1_R0(e, a, b, c, d,  1);
	SLIM_SHA1_R0(d, e, a, b, c,  2);
	SLIM_SHA1_R0(c, d, e, a, b,  3);
	SLIM_SHA1_R0(b, c, d, e, a,  4);
	SLIM_SHA1_R0(a, b, c, d, e,  5);
	SLIM_SHA1_R0(e, a, b, c, d,  6);
	SLIM_SHA1_R0(d, e, a, b, c,  7);
	SLIM_SHA1_R0(c, d, e, a, b,  8);
	SLIM_SHA1_R0(b, c, d, e, a,  9);
	SLIM_SHA1_R0(a, b, c, d, e, 10);
	SLIM_SHA1_R0(e, a, b, c, d, 11);
	SLIM_SHA1_R0(d, e, a, b, c, 12);
	SLIM_SHA1_R0(c, d, e, a, b, 13);
	SLIM_SHA1_R0(b, c, d, e, a, 14);
	SLIM_SHA1_R0(a, b, c, d, e, 15);
	SLIM_SHA1_R1(e, a, b, c, d, 16);
	SLIM_SHA1_R1(d, e, a, b, c, 17);
	SLIM_SHA1_R1(c, d, e, a, b, 18);
	SLIM_SHA1_R1(b, c, d, e, a, 19);
	SLIM_SHA1_R2(a, b, c, d, e, 20);
	SLIM_SHA1_R2(e, a, b, c, d, 21);
	SLIM_SHA1_R2(d, e, a, b, c, 22);
	SLIM_SHA1_R2(c, d, e, a, b, 23);
	SLIM_SHA1_R2(b, c, d, e, a, 24);
	SLIM_SHA1_R2(a, b, c, d, e, 25);
	SLIM_SHA1_R2(e, a, b, c, d, 26);
	SLIM_SHA1_R2(d, e, a, b, c, 27);
	SLIM_SHA1_R2(c, d, e, a, b, 28);
	SLIM_SHA1_R2(b, c, d, e, a, 29);
	SLIM_SHA1_R2(a, b, c, d, e, 30);
	SLIM_SHA1_R2(e, a, b, c, d, 31);
	SLIM_SHA1_R2(d, e, a, b, c, 32);
	SLIM_SHA1_R2(c, d, e, a, b, 33);
	SLIM_SHA1_R2(b, c, d, e, a, 34);
	SLIM_SHA1_R2(a, b, c, d, e, 35);
	SLIM_SHA1_R2(e, a, b, c, d, 36);
	SLIM_SHA1_R2(d, e, a, b, c, 37);
	SLIM_SHA1_R2(c, d, e, a, b, 38);
	SLIM_SHA1_R2(b, c, d, e, a, 39);
	SLIM_SHA1_R3(a, b, c, d, e, 40);
	SLIM_SHA1_R3(e, a, b, c, d, 41);
	SLIM_SHA1_R3(d, e, a, b, c, 42);
	SLIM_SHA1_R3(c, d, e, a, b, 43);
	SLIM_SHA1_R3(b, c, d, e, a, 44);
	SLIM_SHA1_R3(a, b, c, d, e, 45);
	SLIM_SHA1_R3(e, a, b, c, d, 46);
	SLIM_SHA1_R3(d, e, a, b, c, 47);
	SLIM_SHA1_R3(c, d, e, a, b, 48);
	SLIM_SHA1_R3(b, c, d, e, a, 49);
	SLIM_SHA1_R3(a, b, c, d, e, 50);
	SLIM_SHA1_R3(e, a, b, c, d, 51);
	SLIM_SHA1_R3(d, e, a, b, c, 52);
	SLIM_SHA1_R3(c, d, e, a, b, 53);
	SLIM_SHA1_R3(b, c, d, e, a, 54);
	SLIM_SHA1_R3(a, b, c, d, e, 55);
	SLIM_SHA1_R3(e, a, b, c, d, 56);
	SLIM_SHA1_R3(d, e, a, b, c, 57);
	SLIM_SHA1_R3(c, d, e, a, b, 58);
	SLIM_SHA1_R3(b, c, d, e, a, 59);
	SLIM_SHA1_R4(a, b, c, d, e, 60);
	SLIM_SHA1_R4(e, a, b, c, d, 61);
	SLIM_SHA1_R4(d, e, a, b, c, 62);
	SLIM_SHA1_R4(c, d, e, a, b, 63);
	SLIM_SHA1_R4(b, c, d, e, a, 64);
	SLIM_SHA1_R4(a, b, c, d, e, 65);
	SLIM_SHA1_R4(e, a, b, c, d, 66);
	SLIM_SHA1_R4(d, e, a, b, c, 67);
	SLIM_SHA1_R4(c, d, e, a, b, 68);
	SLIM_SHA1_R4(b, c, d, e, a, 69);
	SLIM_SHA1_R4(a, b, c, d, e, 70);
	SLIM_SHA1_R4(e, a, b, c, d, 71);
	SLIM_SHA1_R4(d, e, a, b, c, 72);
	SLIM_SHA1_R4(c, d, e, a, b, 73);
	SLIM_SHA1_R4(b, c, d, e, a, 74);
	SLIM_SHA1_R4(a, b, c, d, e, 75);
	SLIM_SHA1_R4(e, a, b, c, d, 76);
	SLIM_SHA1_R4(d, e, a, b, c, 77);
	SLIM_SHA1_R4(c, d, e, a, b, 78);
	SLIM_SHA1_R4(b, c, d, e, a, 79);
#endif /* SLIM_SHA1_UNROLL_TRANSFORM */

	self->fDigest[0] += a;
	self->fDigest[1] += b;
	self->fDigest[2] += c;
	self->fDigest[3] += d;
	self->fDigest[4] += e;
}

/* API */
void
TSHS_Initialize(TSHS *self)
{
	/* initialize Hash Value */
	self->fDigest[0] = SLIM_SHA1_H0INIT;
	self->fDigest[1] = SLIM_SHA1_H1INIT;
	self->fDigest[2] = SLIM_SHA1_H2INIT;
	self->fDigest[3] = SLIM_SHA1_H3INIT;
	self->fDigest[4] = SLIM_SHA1_H4INIT;

	/* initialize byte count */
	self->fCountHi = 0;
	self->fCountLo = 0;
}

/* update SHA1 according to data block(512bits= 64bytes), following code assumes buffer size is multiple */
void
TSHS_Update(TSHS *self, slim_byte *in_buf, slim_word in_len)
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
		slim_sha1_byte_reverse(self->fData);
		TSHS_Transform(self);
		in_buf += padd_len;
		in_len -= padd_len;

		/* Process data in 64bytes chunks */
		while (in_len >= 64) {
			slim_memcpy(self->fData, in_buf, 64);
			slim_sha1_byte_reverse(self->fData);
			TSHS_Transform(self);
			in_buf += 64;
			in_len -= 64;
		}
		slim_memcpy(self->fData, in_buf, in_len);
	} else {
		/* Since the sum does not reach 64 bytes, no transform is needed */
		slim_memcpy((slim_byte*)self->fData + offset, in_buf, in_len);
	}
}

/* SHA1 process unit is 1 block (=512bits=64bytes), so message should be padded.
   FIPS 180-2 5.1 describes this method.
   1. add one bit "1".
   2. add some "0" bits, until 8bytes(64bits) remains in block.
   3. set message bit counts at last 8bytes.
   Be careful when last block length > 512bits - 64bits, in this case, another block should be added. */
void
TSHS_Finalize(TSHS *self, slim_byte *out_digest)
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
		slim_sha1_byte_reverse(self->fData);
		TSHS_Transform(self);
		/* clear last block */
		slim_memset(self->fData, 0, 56); /* no byte reverse is needed */
	} else {
		/* easy case */
		slim_memset((slim_byte *)self->fData + offset, 0, 56 - offset);
		slim_sha1_byte_reverse(self->fData); /* excessive two words */
	}

	/* add message bit length */
	self->fData[14] = (self->fCountHi << 3) | (self->fCountLo >> 29);
	self->fData[15] = self->fCountLo << 3;

	TSHS_Transform(self);

	/* set digest */
	if (out_digest != slim_nil) {
#if !defined(SLIM_SHA1_RISC_OPTIMIZE)
		for (i = 0; i < 5; i++) {
			tmp = self->fDigest[i];
			out_digest[i * 4 + 3] = (slim_byte)tmp;
			out_digest[i * 4 + 2] = (slim_byte)(tmp >>  8);
			out_digest[i * 4 + 1] = (slim_byte)(tmp >> 16);
			out_digest[i * 4] = (slim_byte)(tmp >> 24);
		}
#else
		for (i = 0; i < 5; i++) {
			tmp = self->fDigest[i];
			out_digest[i * 4 + 3] = (slim_byte)tmp;
			tmp >>= 8;
			out_digest[i * 4 + 2] = (slim_byte)tmp;
			tmp >>= 8;
			out_digest[i * 4 + 1] = (slim_byte)tmp;
			tmp >>= 8;
			out_digest[i * 4] = (slim_byte)tmp;
		}
#endif
	}

	/* Zeroize sensitive information */
	slim_memset(self, 0, sizeof(TSHS));
}

#endif /* SLIM_CONFIG_CRYPT_USE_SHA1 */
