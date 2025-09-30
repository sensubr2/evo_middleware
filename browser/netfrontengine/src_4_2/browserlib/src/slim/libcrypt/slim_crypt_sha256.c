/*
	slim_crypt_sha256.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* Secure Hash Standard (FIPS 180-2).	*/
/* Secure Hash Algorithm, SHA-256.		*/

#include <slim/libcrypt.h>

#ifdef SLIM_CONFIG_CRYPT_USE_SHA256

#define SLIM_SHA256_RISC_OPTIMIZE
	/*	For efficient code generation of C compiler(mainly RISC).
		- Simplify index calculation of array using the pointer cast.
		- Reuse a shifted result.										*/

/* FIPS 180-2 5.3.2 : initial Hash Value */
#define SLIM_SHA256_H0INIT	0x6a09e667
#define SLIM_SHA256_H1INIT	0xbb67ae85
#define SLIM_SHA256_H2INIT	0x3c6ef372
#define SLIM_SHA256_H3INIT	0xa54ff53a
#define SLIM_SHA256_H4INIT	0x510e527f
#define SLIM_SHA256_H5INIT	0x9b05688c
#define SLIM_SHA256_H6INIT	0x1f83d9ab
#define SLIM_SHA256_H7INIT	0x5be0cd19

/* FIPS 180-2 4.2.2 : constant K(0),K(1),,,K(63) */
#define SLIM_SHA256_K00	0x428a2f98
#define SLIM_SHA256_K01	0x71374491
#define SLIM_SHA256_K02	0xb5c0fbcf
#define SLIM_SHA256_K03	0xe9b5dba5
#define SLIM_SHA256_K04	0x3956c25b
#define SLIM_SHA256_K05	0x59f111f1
#define SLIM_SHA256_K06	0x923f82a4
#define SLIM_SHA256_K07	0xab1c5ed5
#define SLIM_SHA256_K08	0xd807aa98
#define SLIM_SHA256_K09	0x12835b01
#define SLIM_SHA256_K10	0x243185be
#define SLIM_SHA256_K11	0x550c7dc3
#define SLIM_SHA256_K12	0x72be5d74
#define SLIM_SHA256_K13	0x80deb1fe
#define SLIM_SHA256_K14	0x9bdc06a7
#define SLIM_SHA256_K15	0xc19bf174
#define SLIM_SHA256_K16	0xe49b69c1
#define SLIM_SHA256_K17	0xefbe4786
#define SLIM_SHA256_K18	0x0fc19dc6
#define SLIM_SHA256_K19	0x240ca1cc
#define SLIM_SHA256_K20	0x2de92c6f
#define SLIM_SHA256_K21	0x4a7484aa
#define SLIM_SHA256_K22	0x5cb0a9dc
#define SLIM_SHA256_K23	0x76f988da
#define SLIM_SHA256_K24	0x983e5152
#define SLIM_SHA256_K25	0xa831c66d
#define SLIM_SHA256_K26	0xb00327c8
#define SLIM_SHA256_K27	0xbf597fc7
#define SLIM_SHA256_K28	0xc6e00bf3
#define SLIM_SHA256_K29	0xd5a79147
#define SLIM_SHA256_K30	0x06ca6351
#define SLIM_SHA256_K31	0x14292967
#define SLIM_SHA256_K32	0x27b70a85
#define SLIM_SHA256_K33	0x2e1b2138
#define SLIM_SHA256_K34	0x4d2c6dfc
#define SLIM_SHA256_K35	0x53380d13
#define SLIM_SHA256_K36	0x650a7354
#define SLIM_SHA256_K37	0x766a0abb
#define SLIM_SHA256_K38	0x81c2c92e
#define SLIM_SHA256_K39	0x92722c85
#define SLIM_SHA256_K40	0xa2bfe8a1
#define SLIM_SHA256_K41	0xa81a664b
#define SLIM_SHA256_K42	0xc24b8b70
#define SLIM_SHA256_K43	0xc76c51a3
#define SLIM_SHA256_K44	0xd192e819
#define SLIM_SHA256_K45	0xd6990624
#define SLIM_SHA256_K46	0xf40e3585
#define SLIM_SHA256_K47	0x106aa070
#define SLIM_SHA256_K48	0x19a4c116
#define SLIM_SHA256_K49	0x1e376c08
#define SLIM_SHA256_K50	0x2748774c
#define SLIM_SHA256_K51	0x34b0bcb5
#define SLIM_SHA256_K52	0x391c0cb3
#define SLIM_SHA256_K53	0x4ed8aa4a
#define SLIM_SHA256_K54	0x5b9cca4f
#define SLIM_SHA256_K55	0x682e6ff3
#define SLIM_SHA256_K56	0x748f82ee
#define SLIM_SHA256_K57	0x78a5636f
#define SLIM_SHA256_K58	0x84c87814
#define SLIM_SHA256_K59	0x8cc70208
#define SLIM_SHA256_K60	0x90befffa
#define SLIM_SHA256_K61	0xa4506ceb
#define SLIM_SHA256_K62	0xbef9a3f7
#define SLIM_SHA256_K63	0xc67178f2

/* FIPS 180-2 3.2 (4) : 32bit word right rotate */
#define SLIM_SHA256_ROTR(n,x)	(((x)>>(n))|((x)<<(32-(n))))

/* FIPS 180-2 4.1.2 : SHA256 functions x,y,z:32bit word */
/* 		CH  : (x&y)^(~x&z) == z^(x&(y^z))			*/
/* 		MAJ : (x&y)^(x&z)^(y&z) == (x&(y|z))|(y&z)	*/
#define SLIM_SHA256_CH(x,y,z)	((z)^((x)&((y)^(z))))
#define SLIM_SHA256_MAJ(x,y,z)	(((x)&((y)|(z)))|((y)&(z)))
#define SLIM_SHA256_US0(x)		(SLIM_SHA256_ROTR( 2,(x))^SLIM_SHA256_ROTR(13,(x))^SLIM_SHA256_ROTR(22,(x)))
#define SLIM_SHA256_US1(x)		(SLIM_SHA256_ROTR( 6,(x))^SLIM_SHA256_ROTR(11,(x))^SLIM_SHA256_ROTR(25,(x)))
#define SLIM_SHA256_LS0(x)		(SLIM_SHA256_ROTR( 7,(x))^SLIM_SHA256_ROTR(18,(x))^((x)>> 3))
#define SLIM_SHA256_LS1(x)		(SLIM_SHA256_ROTR(17,(x))^SLIM_SHA256_ROTR(19,(x))^((x)>>10))

/* FIPS 180-2 4.2.2 : constant K(0),K(1),,,K(15) */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA256_K0[16] = {
	SLIM_SHA256_K00, SLIM_SHA256_K01, SLIM_SHA256_K02, SLIM_SHA256_K03,
	SLIM_SHA256_K04, SLIM_SHA256_K05, SLIM_SHA256_K06, SLIM_SHA256_K07,
	SLIM_SHA256_K08, SLIM_SHA256_K09, SLIM_SHA256_K10, SLIM_SHA256_K11,
	SLIM_SHA256_K12, SLIM_SHA256_K13, SLIM_SHA256_K14, SLIM_SHA256_K15
};

/* FIPS 180-2 4.2.2, 6.2.2 :
	table for indexs of sigma1(W[(t+14)&0x0f])+W[(t+9)&0x0f]+sigma0(W[(t+1)&0x0f])+W[t&0x0f] and constant K(t) */
#if !defined(SLIM_SHA256_RISC_OPTIMIZE)
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA256_ADDIK[48][5] = {
	{14,  9,  1,  0, SLIM_SHA256_K16}, {15, 10,  2,  1, SLIM_SHA256_K17}, { 0, 11,  3,  2, SLIM_SHA256_K18}, { 1, 12,  4,  3, SLIM_SHA256_K19},
	{ 2, 13,  5,  4, SLIM_SHA256_K20}, { 3, 14,  6,  5, SLIM_SHA256_K21}, { 4, 15,  7,  6, SLIM_SHA256_K22}, { 5,  0,  8,  7, SLIM_SHA256_K23},
	{ 6,  1,  9,  8, SLIM_SHA256_K24}, { 7,  2, 10,  9, SLIM_SHA256_K25}, { 8,  3, 11, 10, SLIM_SHA256_K26}, { 9,  4, 12, 11, SLIM_SHA256_K27},
	{10,  5, 13, 12, SLIM_SHA256_K28}, {11,  6, 14, 13, SLIM_SHA256_K29}, {12,  7, 15, 14, SLIM_SHA256_K30}, {13,  8,  0, 15, SLIM_SHA256_K31},
	{14,  9,  1,  0, SLIM_SHA256_K32}, {15, 10,  2,  1, SLIM_SHA256_K33}, { 0, 11,  3,  2, SLIM_SHA256_K34}, { 1, 12,  4,  3, SLIM_SHA256_K35},
	{ 2, 13,  5,  4, SLIM_SHA256_K36}, { 3, 14,  6,  5, SLIM_SHA256_K37}, { 4, 15,  7,  6, SLIM_SHA256_K38}, { 5,  0,  8,  7, SLIM_SHA256_K39},
	{ 6,  1,  9,  8, SLIM_SHA256_K40}, { 7,  2, 10,  9, SLIM_SHA256_K41}, { 8,  3, 11, 10, SLIM_SHA256_K42}, { 9,  4, 12, 11, SLIM_SHA256_K43},
	{10,  5, 13, 12, SLIM_SHA256_K44}, {11,  6, 14, 13, SLIM_SHA256_K45}, {12,  7, 15, 14, SLIM_SHA256_K46}, {13,  8,  0, 15, SLIM_SHA256_K47},
	{14,  9,  1,  0, SLIM_SHA256_K48}, {15, 10,  2,  1, SLIM_SHA256_K49}, { 0, 11,  3,  2, SLIM_SHA256_K50}, { 1, 12,  4,  3, SLIM_SHA256_K51},
	{ 2, 13,  5,  4, SLIM_SHA256_K52}, { 3, 14,  6,  5, SLIM_SHA256_K53}, { 4, 15,  7,  6, SLIM_SHA256_K54}, { 5,  0,  8,  7, SLIM_SHA256_K55},
	{ 6,  1,  9,  8, SLIM_SHA256_K56}, { 7,  2, 10,  9, SLIM_SHA256_K57}, { 8,  3, 11, 10, SLIM_SHA256_K58}, { 9,  4, 12, 11, SLIM_SHA256_K59},
	{10,  5, 13, 12, SLIM_SHA256_K60}, {11,  6, 14, 13, SLIM_SHA256_K61}, {12,  7, 15, 14, SLIM_SHA256_K62}, {13,  8,  0, 15, SLIM_SHA256_K63}
};
#else
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA256_ADDIK[48][5] = {
	{56, 36,  4,  0, SLIM_SHA256_K16}, {60, 40,  8,  4, SLIM_SHA256_K17}, { 0, 44, 12,  8, SLIM_SHA256_K18}, { 4, 48, 16, 12, SLIM_SHA256_K19},
	{ 8, 52, 20, 16, SLIM_SHA256_K20}, {12, 56, 24, 20, SLIM_SHA256_K21}, {16, 60, 28, 24, SLIM_SHA256_K22}, {20,  0, 32, 28, SLIM_SHA256_K23},
	{24,  4, 36, 32, SLIM_SHA256_K24}, {28,  8, 40, 36, SLIM_SHA256_K25}, {32, 12, 44, 40, SLIM_SHA256_K26}, {36, 16, 48, 44, SLIM_SHA256_K27},
	{40, 20, 52, 48, SLIM_SHA256_K28}, {44, 24, 56, 52, SLIM_SHA256_K29}, {48, 28, 60, 56, SLIM_SHA256_K30}, {52, 32,  0, 60, SLIM_SHA256_K31},
	{56, 36,  4,  0, SLIM_SHA256_K32}, {60, 40,  8,  4, SLIM_SHA256_K33}, { 0, 44, 12,  8, SLIM_SHA256_K34}, { 4, 48, 16, 12, SLIM_SHA256_K35},
	{ 8, 52, 20, 16, SLIM_SHA256_K36}, {12, 56, 24, 20, SLIM_SHA256_K37}, {16, 60, 28, 24, SLIM_SHA256_K38}, {20,  0, 32, 28, SLIM_SHA256_K39},
	{24,  4, 36, 32, SLIM_SHA256_K40}, {28,  8, 40, 36, SLIM_SHA256_K41}, {32, 12, 44, 40, SLIM_SHA256_K42}, {36, 16, 48, 44, SLIM_SHA256_K43},
	{40, 20, 52, 48, SLIM_SHA256_K44}, {44, 24, 56, 52, SLIM_SHA256_K45}, {48, 28, 60, 56, SLIM_SHA256_K46}, {52, 32,  0, 60, SLIM_SHA256_K47},
	{56, 36,  4,  0, SLIM_SHA256_K48}, {60, 40,  8,  4, SLIM_SHA256_K49}, { 0, 44, 12,  8, SLIM_SHA256_K50}, { 4, 48, 16, 12, SLIM_SHA256_K51},
	{ 8, 52, 20, 16, SLIM_SHA256_K52}, {12, 56, 24, 20, SLIM_SHA256_K53}, {16, 60, 28, 24, SLIM_SHA256_K54}, {20,  0, 32, 28, SLIM_SHA256_K55},
	{24,  4, 36, 32, SLIM_SHA256_K56}, {28,  8, 40, 36, SLIM_SHA256_K57}, {32, 12, 44, 40, SLIM_SHA256_K58}, {36, 16, 48, 44, SLIM_SHA256_K59},
	{40, 20, 52, 48, SLIM_SHA256_K60}, {44, 24, 56, 52, SLIM_SHA256_K61}, {48, 28, 60, 56, SLIM_SHA256_K62}, {52, 32,  0, 60, SLIM_SHA256_K63}
};
#endif

/* Maigc number for endian check */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SHA256_Magic = 0x53484132;	/* "SHA2" */


static void
slim_sha256_byte_reverse(slim_word *inout_buf)
{
	slim_word tmp;
	slim_int i;

	/* Find out what the byte order. If big endian, do nothing */
	if (*((slim_char *)&cSlim_SHA256_Magic) != SLIM_C('S')) {
		for (i = 0; i < 64 / 4; i++) {
			tmp = inout_buf[i];
			tmp = (tmp << 16) | (tmp >> 16);
			inout_buf[i] = ((tmp & 0xff00ff00) >> 8) | ((tmp & 0x00ff00ff) << 8);
		}
	}
}

/* FIPS 180-2 6.2.2 : Hash Computing Round */
/* t= 0~15 */
#define SLIM_SHA256_R0(a,b,c,d,e,f,g,h,i)	\
	tmp=SLIM_SHA256_US1((e))+SLIM_SHA256_CH(e,f,g)+cSlim_SHA256_K0[i]+wp[(i)]; \
	(d)+=tmp+(h); \
	(h)+=tmp+SLIM_SHA256_US0((a))+SLIM_SHA256_MAJ((a),(b),(c))
/* t= 16~63 */
#if !defined(SLIM_SHA256_RISC_OPTIMIZE)
#define SLIM_SHA256_R1(a,b,c,d,e,f,g,h,i)	\
	tmp=SLIM_SHA256_LS1((*(wp+cSlim_SHA256_ADDIK[(i)][0]))) \
		+*(wp+cSlim_SHA256_ADDIK[(i)][1]) \
		+SLIM_SHA256_LS0(*(wp+cSlim_SHA256_ADDIK[(i)][2])); \
	tmp=(*(wp+cSlim_SHA256_ADDIK[(i)][3])+=tmp); \
	tmp+=SLIM_SHA256_US1((e))+SLIM_SHA256_CH(e,f,g)+cSlim_SHA256_ADDIK[(i)][4]; \
	(d)+=tmp+(h); \
	(h)+=tmp+SLIM_SHA256_US0((a))+SLIM_SHA256_MAJ((a),(b),(c))
#else
#define SLIM_SHA256_R1(a,b,c,d,e,f,g,h,i)	\
	tmp=SLIM_SHA256_LS1(*((slim_word*)((slim_byte*)wp+cSlim_SHA256_ADDIK[(i)][0]))) \
		+*((slim_word*)((slim_byte*)wp+cSlim_SHA256_ADDIK[(i)][1])) \
		+SLIM_SHA256_LS0(*((slim_word*)((slim_byte*)wp+cSlim_SHA256_ADDIK[(i)][2]))); \
	tmp=(*((slim_word*)((slim_byte*)wp+cSlim_SHA256_ADDIK[(i)][3]))+=tmp); \
	tmp+=SLIM_SHA256_US1((e))+SLIM_SHA256_CH(e,f,g)+cSlim_SHA256_ADDIK[(i)][4]; \
	(d)+=tmp+(h); \
	(h)+=tmp+SLIM_SHA256_US0((a))+SLIM_SHA256_MAJ((a),(b),(c))
#endif

static void
TSHA256_Transform(TSHA256 *self)
{
	slim_word *wp, a, b, c, d, e, f, g, h, tmp;
	slim_int i;

	wp = self->fData;
	a = self->fDigest[0];
	b = self->fDigest[1];
	c = self->fDigest[2];
	d = self->fDigest[3];
	e = self->fDigest[4];
	f = self->fDigest[5];
	g = self->fDigest[6];
	h = self->fDigest[7];

	for (i = 0; i < 16; i += 8) {
		SLIM_SHA256_R0(a, b, c, d, e, f, g, h, i);
		SLIM_SHA256_R0(h, a, b, c, d, e, f, g, i+1);
		SLIM_SHA256_R0(g, h, a, b, c, d, e, f, i+2);
		SLIM_SHA256_R0(f, g, h, a, b, c, d, e, i+3);
		SLIM_SHA256_R0(e, f, g, h, a, b, c, d, i+4);
		SLIM_SHA256_R0(d, e, f, g, h, a, b, c, i+5);
		SLIM_SHA256_R0(c, d, e, f, g, h, a, b, i+6);
		SLIM_SHA256_R0(b, c, d, e, f, g, h, a, i+7);
	}
	for (i = 16 - 16; i < 64 - 16; i += 8) {
		SLIM_SHA256_R1(a, b, c, d, e, f, g, h, i);
		SLIM_SHA256_R1(h, a, b, c, d, e, f, g, i+1);
		SLIM_SHA256_R1(g, h, a, b, c, d, e, f, i+2);
		SLIM_SHA256_R1(f, g, h, a, b, c, d, e, i+3);
		SLIM_SHA256_R1(e, f, g, h, a, b, c, d, i+4);
		SLIM_SHA256_R1(d, e, f, g, h, a, b, c, i+5);
		SLIM_SHA256_R1(c, d, e, f, g, h, a, b, i+6);
		SLIM_SHA256_R1(b, c, d, e, f, g, h, a, i+7);
	}

	self->fDigest[0] += a;
	self->fDigest[1] += b;
	self->fDigest[2] += c;
	self->fDigest[3] += d;
	self->fDigest[4] += e;
	self->fDigest[5] += f;
	self->fDigest[6] += g;
	self->fDigest[7] += h;
}

/* API */
void
TSHA256_Initialize(TSHA256 *self)
{
	/* initialize Hash Value */
	self->fDigest[0] = SLIM_SHA256_H0INIT;
	self->fDigest[1] = SLIM_SHA256_H1INIT;
	self->fDigest[2] = SLIM_SHA256_H2INIT;
	self->fDigest[3] = SLIM_SHA256_H3INIT;
	self->fDigest[4] = SLIM_SHA256_H4INIT;
	self->fDigest[5] = SLIM_SHA256_H5INIT;
	self->fDigest[6] = SLIM_SHA256_H6INIT;
	self->fDigest[7] = SLIM_SHA256_H7INIT;

	/* initialize byte count */
	self->fCountHi = 0;
	self->fCountLo = 0;
}

/* update SHA256 according to data block(512bits= 64bytes), following code assumes buffer size is multiple */
void
TSHA256_Update(TSHA256 *self, slim_byte *in_buf, slim_word in_len)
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
		slim_sha256_byte_reverse(self->fData);
		TSHA256_Transform(self);
		in_buf += padd_len;
		in_len -= padd_len;

		/* Process data in 64bytes chunks */
		while (in_len >= 64) {
			slim_memcpy(self->fData, in_buf, 64);
			slim_sha256_byte_reverse(self->fData);
			TSHA256_Transform(self);
			in_buf += 64;
			in_len -= 64;
		}
		slim_memcpy(self->fData, in_buf, in_len);
	} else {
		/* Since the sum does not reach 64 bytes, no transform is needed */
		slim_memcpy((slim_byte*)self->fData + offset, in_buf, in_len);
	}
}

/* SHA256 process unit is 1 block (=512bits=64bytes), so message should be padded.
   FIPS 180-2 5.1 describes this method.
   1. add one bit "1".
   2. add some "0" bits, until 8bytes(64bits) remains in block.
   3. set message bit counts at last 8bytes.
   Be careful when last block length > 512bits - 64bits, in this case, another block should be added. */
void
TSHA256_Finalize(TSHA256 *self, slim_byte *out_digest)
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
		slim_sha256_byte_reverse(self->fData);
		TSHA256_Transform(self);
		/* clear last block */
		slim_memset(self->fData, 0, 56); /* no byte reverse is needed */
	} else {
		/* easy case */
		slim_memset((slim_byte *)self->fData + offset, 0, 56 - offset);
		slim_sha256_byte_reverse(self->fData); /* excessive two words */
	}

	/* add message bit length */
	self->fData[14] = (self->fCountHi << 3) | (self->fCountLo >> 29);
	self->fData[15] = self->fCountLo << 3;

	TSHA256_Transform(self);

	/* set digest */
	if (out_digest != slim_nil) {
#if !defined(SLIM_SHA256_RISC_OPTIMIZE)
		for (i = 0; i < 8; i++) {
			tmp = self->fDigest[i];
			out_digest[i * 4 + 3] = (slim_byte)tmp;
			out_digest[i * 4 + 2] = (slim_byte)(tmp >>  8);
			out_digest[i * 4 + 1] = (slim_byte)(tmp >> 16);
			out_digest[i * 4] = (slim_byte)(tmp >> 24);
		}
#else
		for (i = 0; i < 8; i++) {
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
	slim_memset(self, 0, sizeof(TSHA256));
}

#endif /* SLIM_CONFIG_CRYPT_USE_SHA256 */
