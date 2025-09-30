/*
	slim_crypt_des.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

#if (defined(SLIM_CONFIG_CRYPT_USE_DES) || defined(SLIM_CONFIG_CRYPT_USE_2KEYDES3) || defined(SLIM_CONFIG_CRYPT_USE_DES3))

/*
	Notes:
		E-Transformation in f-function is inefficient. Therefore, we perform Similar E-Transformation to Subkeys.
		The following table expresses the bit arrangement in Iteration-Loop.
				MSB                                                                                         LSB
	R, L		01 32 31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02
	Subkey(hi)	02 01 ** ** 42 41 40 39 38 37 ** ** 30 29 28 27 26 25 ** ** 18 17 16 15 14 13 ** ** 06 05 04 03
	Subkey(lo)	48 47 46 45 44 43 ** ** 36 35 34 33 32 31 ** ** 24 23 22 21 20 19 ** ** 12 11 10 09 08 07 ** **
	Sbox and P 	01 32 31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02
*/


#define SLIM_DES_RISC_OPTIMIZE
	/*	For efficient code generation of C compiler(mainly RISC).
		- Simplify index calculation of array using the pointer cast.
		- Reuse a shifted result.										*/

/*=============
	ROM Data
 =============*/

/* This table is a combination of SBOX table and transformation-P table */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_SboxAndP[8][64] = {
	{	0x00404100, 0x00000000, 0x00004000, 0x00404101, 0x00404001, 0x00004101, 0x00000001, 0x00004000,
		0x00000100, 0x00404100, 0x00404101, 0x00000100, 0x00400101, 0x00404001, 0x00400000, 0x00000001,
		0x00000101, 0x00400100, 0x00400100, 0x00004100, 0x00004100, 0x00404000, 0x00404000, 0x00400101,
		0x00004001, 0x00400001, 0x00400001, 0x00004001, 0x00000000, 0x00000101, 0x00004101, 0x00400000,
		0x00004000, 0x00404101, 0x00000001, 0x00404000, 0x00404100, 0x00400000, 0x00400000, 0x00000100,
		0x00404001, 0x00004000, 0x00004100, 0x00400001, 0x00000100, 0x00000001, 0x00400101, 0x00004101,
		0x00404101, 0x00004001, 0x00404000, 0x00400101, 0x00400001, 0x00000101, 0x00004101, 0x00404100,
		0x00000101, 0x00400100, 0x00400100, 0x00000000, 0x00004001, 0x00004100, 0x00000000, 0x00404001	},
	{	0x20042008, 0x20002000, 0x00002000, 0x00042008, 0x00040000, 0x00000008, 0x20040008, 0x20002008,
		0x20000008, 0x20042008, 0x20042000, 0x20000000, 0x20002000, 0x00040000, 0x00000008, 0x20040008,
		0x00042000, 0x00040008, 0x20002008, 0x00000000, 0x20000000, 0x00002000, 0x00042008, 0x20040000,
		0x00040008, 0x20000008, 0x00000000, 0x00042000, 0x00002008, 0x20042000, 0x20040000, 0x00002008,
		0x00000000, 0x00042008, 0x20040008, 0x00040000, 0x20002008, 0x20040000, 0x20042000, 0x00002000,
		0x20040000, 0x20002000, 0x00000008, 0x20042008, 0x00042008, 0x00000008, 0x00002000, 0x20000000,
		0x00002008, 0x20042000, 0x00040000, 0x20000008, 0x00040008, 0x20002008, 0x20000008, 0x00040008,
		0x00042000, 0x00000000, 0x20002000, 0x00002008, 0x20000000, 0x20040008, 0x20042008, 0x00042000	},
	{	0x00000082, 0x02008080, 0x00000000, 0x02008002, 0x02000080, 0x00000000, 0x00008082, 0x02000080,
		0x00008002, 0x02000002, 0x02000002, 0x00008000, 0x02008082, 0x00008002, 0x02008000, 0x00000082,
		0x02000000, 0x00000002, 0x02008080, 0x00000080, 0x00008080, 0x02008000, 0x02008002, 0x00008082,
		0x02000082, 0x00008080, 0x00008000, 0x02000082, 0x00000002, 0x02008082, 0x00000080, 0x02000000,
		0x02008080, 0x02000000, 0x00008002, 0x00000082, 0x00008000, 0x02008080, 0x02000080, 0x00000000,
		0x00000080, 0x00008002, 0x02008082, 0x02000080, 0x02000002, 0x00000080, 0x00000000, 0x02008002,
		0x02000082, 0x00008000, 0x02000000, 0x02008082, 0x00000002, 0x00008082, 0x00008080, 0x02000002,
		0x02008000, 0x02000082, 0x00000082, 0x02008000, 0x00008082, 0x00000002, 0x02008002, 0x00008080	},
	{	0x40200800, 0x40000820, 0x40000820, 0x00000020, 0x00200820, 0x40200020, 0x40200000, 0x40000800,
		0x00000000, 0x00200800, 0x00200800, 0x40200820, 0x40000020, 0x00000000, 0x00200020, 0x40200000,
		0x40000000, 0x00000800, 0x00200000, 0x40200800, 0x00000020, 0x00200000, 0x40000800, 0x00000820,
		0x40200020, 0x40000000, 0x00000820, 0x00200020, 0x00000800, 0x00200820, 0x40200820, 0x40000020,
		0x00200020, 0x40200000, 0x00200800, 0x40200820, 0x40000020, 0x00000000, 0x00000000, 0x00200800,
		0x00000820, 0x00200020, 0x40200020, 0x40000000, 0x40200800, 0x40000820, 0x40000820, 0x00000020,
		0x40200820, 0x40000020, 0x40000000, 0x00000800, 0x40200000, 0x40000800, 0x00200820, 0x40200020,
		0x40000800, 0x00000820, 0x00200000, 0x40200800, 0x00000020, 0x00200000, 0x00000800, 0x00200820	},
	{	0x00000040, 0x00820040, 0x00820000, 0x10800040, 0x00020000, 0x00000040, 0x10000000, 0x00820000,
		0x10020040, 0x00020000, 0x00800040, 0x10020040, 0x10800040, 0x10820000, 0x00020040, 0x10000000,
		0x00800000, 0x10020000, 0x10020000, 0x00000000, 0x10000040, 0x10820040, 0x10820040, 0x00800040,
		0x10820000, 0x10000040, 0x00000000, 0x10800000, 0x00820040, 0x00800000, 0x10800000, 0x00020040,
		0x00020000, 0x10800040, 0x00000040, 0x00800000, 0x10000000, 0x00820000, 0x10800040, 0x10020040,
		0x00800040, 0x10000000, 0x10820000, 0x00820040, 0x10020040, 0x00000040, 0x00800000, 0x10820000,
		0x10820040, 0x00020040, 0x10800000, 0x10820040, 0x00820000, 0x00000000, 0x10020000, 0x10800000,
		0x00020040, 0x00800040, 0x10000040, 0x00020000, 0x00000000, 0x10020000, 0x00820040, 0x10000040 },
	{	0x08000004, 0x08100000, 0x00001000, 0x08101004, 0x08100000, 0x00000004, 0x08101004, 0x00100000,
		0x08001000, 0x00101004, 0x00100000, 0x08000004, 0x00100004, 0x08001000, 0x08000000, 0x00001004,
		0x00000000, 0x00100004, 0x08001004, 0x00001000, 0x00101000, 0x08001004, 0x00000004, 0x08100004,
		0x08100004, 0x00000000, 0x00101004, 0x08101000, 0x00001004, 0x00101000, 0x08101000, 0x08000000,
		0x08001000, 0x00000004, 0x08100004, 0x00101000, 0x08101004, 0x00100000, 0x00001004, 0x08000004,
		0x00100000, 0x08001000, 0x08000000, 0x00001004, 0x08000004, 0x08101004, 0x00101000, 0x08100000,
		0x00101004, 0x08101000, 0x00000000, 0x08100004, 0x00000004, 0x00001000, 0x08100000, 0x00101004,
		0x00001000, 0x00100004, 0x08001004, 0x00000000, 0x08101000, 0x08000000, 0x00100004, 0x08001004	},
	{	0x00080000, 0x81080000, 0x81000200, 0x00000000, 0x00000200, 0x81000200, 0x80080200, 0x01080200,
		0x81080200, 0x00080000, 0x00000000, 0x81000000, 0x80000000, 0x01000000, 0x81080000, 0x80000200,
		0x01000200, 0x80080200, 0x80080000, 0x01000200, 0x81000000, 0x01080000, 0x01080200, 0x80080000,
		0x01080000, 0x00000200, 0x80000200, 0x81080200, 0x00080200, 0x80000000, 0x01000000, 0x00080200,
		0x01000000, 0x00080200, 0x00080000, 0x81000200, 0x81000200, 0x81080000, 0x81080000, 0x80000000,
		0x80080000, 0x01000000, 0x01000200, 0x00080000, 0x01080200, 0x80000200, 0x80080200, 0x01080200,
		0x80000200, 0x81000000, 0x81080200, 0x01080000, 0x00080200, 0x00000000, 0x80000000, 0x81080200,
		0x00000000, 0x80080200, 0x01080000, 0x00000200, 0x81000000, 0x01000200, 0x00000200, 0x80080000	},
	{	0x04000410, 0x00000400, 0x00010000, 0x04010410, 0x04000000, 0x04000410, 0x00000010, 0x04000000,
		0x00010010, 0x04010000, 0x04010410, 0x00010400, 0x04010400, 0x00010410, 0x00000400, 0x00000010,
		0x04010000, 0x04000010, 0x04000400, 0x00000410, 0x00010400, 0x00010010, 0x04010010, 0x04010400,
		0x00000410, 0x00000000, 0x00000000, 0x04010010, 0x04000010, 0x04000400, 0x00010410, 0x00010000,
		0x00010410, 0x00010000, 0x04010400, 0x00000400, 0x00000010, 0x04010010, 0x00000400, 0x00010410,
		0x04000400, 0x00000010, 0x04000010, 0x04010000, 0x04010010, 0x04000000, 0x00010000, 0x04000410,
		0x00000000, 0x04010410, 0x00010010, 0x04000010, 0x04010000, 0x04000400, 0x04000410, 0x00000000,
		0x04010410, 0x00010400, 0x00010400, 0x00000410, 0x00000410, 0x00010010, 0x04000000, 0x04010400	}
};

SLIM_PRIVATE SLIM_ROM slim_word cSlim_LS[16] = {1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1};


/*==========
	Local
 ==========*/

#define SLIM_DES_ROTATEL28(d,x)	((((d)<<(x))&0x0fffffff)|(((d)>>(28-(x)))))
#define SLIM_DES_ROTATER28(d,x)	(((d)>>(x))|(((d)<<(28-(x)))&0x0fffffff))
#define SLIM_DES_ROTATEL32(d,x)	(((d)<<(x))|(((d)>>(32-(x)))))
#define SLIM_DES_ROTATER32(d,x)	(((d)>>(x))|((d)<<(32-(x))))


/* PC1 Transformation */
static void
slim_des_PC1(slim_byte *in_key, slim_word *out_key_hi, slim_word *out_key_lo)
{
	slim_word key_hi, key_lo, hi, lo, tmp;

    /* from eight bytes to two 32-bit words */
#if !defined(SLIM_DES_RISC_OPTIMIZE)
	key_hi = (((slim_word)(in_key[0])) << 24)
				| (((slim_word)(in_key[1])) << 16)
				| (((slim_word)(in_key[2])) <<  8)
				| (((slim_word)(in_key[3])) <<  0);
	key_lo = (((slim_word)(in_key[4])) << 24)
				| (((slim_word)(in_key[5])) << 16)
				| (((slim_word)(in_key[6])) <<  8)
				| (((slim_word)(in_key[7])) <<  0);
#else
	key_hi = in_key[0];
	key_hi = (key_hi << 8) | in_key[1];
	key_hi = (key_hi << 8) | in_key[2];
	key_hi = (key_hi << 8) | in_key[3];
	key_lo = in_key[4];
	key_lo = (key_lo << 8) | in_key[5];
	key_lo = (key_lo << 8) | in_key[6];
	key_lo = (key_lo << 8) | in_key[7];
#endif

	/*
		The basic logic is below.

			slim_word PC1hi[28]={28,20,12, 4,61,53,45,37,29,21,13, 5,62,54,46,38,30,22,14, 6,63,55,47,39,31,23,15, 7};
			slim_word PC1lo[28]={60,52,44,36,59,51,43,35,27,19,11, 3,58,50,42,34,26,18,10, 2,57,49,41,33,25,17, 9, 1};
			for (hi = 0, lo = 0, i = 0; i < 28; i++) {
				tmp = (PC1hi[i] < 32) ? (key_lo >> PC1hi[i]) : (key_hi >> (PC1hi[i] - 32));
				hi |= (tmp & 1) << i;
				tmp = (PC1lo[i] < 32) ? (key_lo >> PC1lo[i]) : (key_hi >> (PC1lo[i] - 32));
				lo |= (tmp & 1) << i;
			}

		The following is straightforward logic. It's more code size, but it's very fast.
	*/

	hi = (key_hi & 0x00004000);
	tmp = key_hi << 2; /* key_hi << 2 */
		hi |= tmp & (0x00000020 << 2);
	tmp <<= 2; /* key_hi << 4 */
		lo = tmp & ((0x00000400 | 0x00000008 | 0x00020000) << 4);
	tmp <<= 3; /* key_hi << 7 */
		hi |= tmp & (0x00008000 << 7);
	tmp <<= 2; /* key_hi << 9 */
		hi |= tmp & (0x00000040 << 9);
	tmp <<= 4; /* key_hi << 13 */
		lo |= tmp & ((0x00000200 | 0x00000004) << 13);
	tmp <<= 3; /* key_hi << 16 */
		hi |= tmp & (0x00000080 << 16);
	tmp <<= 6; /* key_hi << 22 */
		lo |= tmp & (0x00000002 << 22);

	tmp = key_hi >> 1; /* key_hi >> 1 */
		lo |= tmp & (0x00000010 >> 1);
	tmp >>= 1; /* key_hi >> 2 */
		hi |= tmp & (0x00800000 >> 2);
	tmp >>= 3; /* key_hi >> 5 */
		lo |= tmp & ((0x02000000 | 0x00040000 | 0x00000800) >> 5);
	tmp >>= 2; /* key_hi >> 7 */
		hi |= tmp & (0x00002000 >> 7);
	tmp >>= 2; /* key_hi >> 9 */
		hi |= tmp & (0x00400000 >> 9);
	tmp >>= 1; /* key_hi >> 10 */
		lo |= tmp & (0x00001000 >> 10);
	tmp >>= 1; /* key_hi >> 11 */
		hi |= tmp & (0x80000000 >> 11);
	tmp >>= 3; /* key_hi >> 14 */
		lo |= tmp & ((0x04000000 | 0x00080000) >> 14);
	tmp >>= 2; /* key_hi >> 16 */
		hi |= tmp & (0x00200000 >> 16);
	tmp >>= 2; /* key_hi >> 18 */
		hi |= tmp & (0x40000000 >> 18);
	tmp >>= 1; /* key_hi >> 19 */
		lo |= tmp & (0x00100000 >> 19);
	tmp >>= 4; /* key_hi >> 23 */
		lo |= tmp & (0x08000000 >> 23);
	tmp >>= 2; /* key_hi >> 25 */
		hi |= tmp & (0x20000000 >> 25);
	tmp >>= 3; /* key_hi >> 28 */
		lo |= tmp & (0x10000000 >> 28);

	tmp = key_lo << 2; /* key_lo << 2 */
		hi |= tmp & (0x00800000 << 2);
	tmp <<= 2; /* key_lo << 4 */
		hi |= tmp & (0x00004000 << 4);
	tmp <<= 2; /* key_lo << 6 */
		hi |= tmp & (0x00000020 << 6);
	tmp <<= 2; /* key_lo << 8 */
		lo |= tmp & ((0x00000400 | 0x00000008 | 0x00020000) << 8);
	tmp <<= 3; /* key_lo << 11 */
		hi |= tmp & (0x00008000 << 11);
	tmp <<= 2; /* key_lo << 13 */
		hi |= tmp & (0x00000040 << 13);
	tmp <<= 4; /* key_lo << 17 */
		lo |= tmp & ((0x00000200 | 0x00000004) << 17);
	tmp <<= 3; /* key_lo << 20 */
		hi |= tmp & (0x00000080 << 20);
	tmp <<= 6; /* key_lo << 26 */
		lo |= tmp & (0x00000002 << 26);

	tmp = key_lo >> 1; /* key_lo >> 1 */
		lo |= tmp & ((0x02000000 | 0x00040000 | 0x00000800) >> 1);
		hi |= tmp & (0x00000010 >> 1);
	tmp >>= 2; /* key_lo >> 3 */
		hi |= tmp & (0x00002000 >> 3);
	tmp >>= 2; /* key_lo >> 5 */
		hi |= tmp & (0x00400000 >> 5);
	tmp >>= 2; /* key_lo >> 7 */
		hi |= tmp & (0x80000000 >> 7);
	tmp >>= 3; /* key_lo >> 10 */
		lo |= tmp & ((0x04000000 | 0x00080000) >> 10);
		hi |= tmp & (0x00001000 >> 10);
	tmp >>= 2; /* key_lo >> 12 */
		hi |= tmp & (0x00200000 >> 12);
	tmp >>= 2; /* key_lo >> 14 */
		hi |= tmp & (0x40000000 >> 14);
	tmp >>= 5; /* key_lo >> 19 */
		lo |= tmp & (0x08000000 >> 19);
		hi |= tmp & (0x00100000 >> 19);
	tmp >>= 2; /* key_lo >> 21 */
		hi |= tmp & (0x20000000 >> 21);
	tmp >>= 7; /* key_lo >> 28 */
		hi |= tmp & (0x10000000 >> 28);

	*out_key_hi = hi;
	*out_key_lo = lo;
}


/*PC2 and Similar E Transformation */
static void
slim_des_PC2AndSimilarE(slim_word in_key_hi, slim_word in_key_lo, slim_word *out_key)
{
	/*
		The basic logic is below.

			slim_word PC2hi[24]={26,15, 8, 1,21,12,20, 2,24,16, 9, 5,18, 7,22,13, 0,25,23,27, 4,17,11,14};
			slim_word PC2lo[24]={24,27,20, 6,14,10, 3,22, 0,17, 7,12, 8,23,11, 5,16,26, 1, 9,19,25, 4,15};
			for (hi = 0, lo = 0, i = 0; i < 24; i++) {
				hi |= (((in_key_hi >> PC2hi[i]) & 1) << i);
				lo |= (((in_key_lo >> PC2lo[i]) & 1) << i);
			}
			out_key[0] = ((lo & 0x00000003) << 30) | ((lo & 0x0000003f) >>  2)
						| ((lo & 0x0003f000) >>  6) | ((hi & 0x0000003f) << 14)
						| ((hi & 0x0003f000) << 10);
			out_key[1] = ((hi & 0x00fc0000) <<  8) | ((hi & 0x00000fc0) << 12)
						| ((lo & 0x00fc0000) >>  8) | ((lo & 0x00000fc0) >>  4);

		The following is straightforward logic. It's more code size, but it's very fast.
	*/
	slim_word hi, lo, tmp;

	hi = (in_key_hi & 0x00008000);
	lo = (in_key_hi & 0x08000000) | (in_key_lo & 0x00008000);

	tmp = in_key_hi << 2; /* in_key_hi << 2 */
		hi |= tmp & ((0x00400000 | 0x02000000) << 2);
	tmp <<= 1; /* in_key_hi << 3 */
		lo |= tmp & (0x00800000 << 3);
	tmp <<= 1; /* in_key_hi << 4 */
		hi |= tmp & (0x00040000 << 4);
	tmp <<= 1; /* in_key_hi << 5 */
		lo |= tmp & (0x00010000 << 5);
	tmp <<= 2; /* in_key_hi << 7 */
		hi |= tmp & (0x00001000 << 7);
	tmp <<= 1; /* in_key_hi << 8 */
		hi |= tmp & (0x00000100 << 8);
	tmp <<= 4; /* in_key_hi << 12 */
		hi |= tmp & (0x00002000 << 12);
		lo |= tmp & (0x00020000 << 12);
	tmp <<= 1; /* in_key_hi << 13 */
		lo |= tmp & (0x00000200 << 13);
	tmp <<= 3; /* in_key_hi << 16 */
		hi |= tmp & ((0x00000002 | 0x00000080) << 16);
	tmp <<= 1; /* in_key_hi << 17 */
		lo |= tmp & ((0x00000004 | 0x00004000) << 17);
	tmp <<= 1; /* in_key_hi << 18 */
		lo |= tmp & (0x00000020 << 18);
	tmp <<= 1; /* in_key_hi << 19 */
		lo |= tmp & (0x00000800 << 19);
	tmp <<= 5; /* in_key_hi << 24 */
		lo |= tmp & (0x00000010 << 24);
	tmp <<= 2; /* in_key_hi << 26 */
		hi |= tmp & (0x00000001 << 26);

	tmp = in_key_hi >> 2; /* in_key_hi >> 2 */
		lo |= tmp & (0x00100000 >> 2);
	tmp >>= 1; /* in_key_hi >> 3 */
		hi |= tmp & (0x00200000 >> 3);
	tmp >>= 1; /* in_key_hi >> 4 */
		lo |= tmp & (0x01000000 >> 4);
	tmp >>= 8; /* in_key_hi >> 12 */
		hi |= tmp & (0x04000000 >> 12);

	tmp = in_key_lo << 2; /* in_key_lo << 2 */
		lo |= tmp & (0x00000200 << 2);
	tmp <<= 2; /* in_key_lo << 4 */
		hi |= tmp & ((0x00000020 | 0x08000000) << 4);
		lo |= tmp & (0x00000001 << 4);
	tmp <<= 2; /* in_key_lo << 6 */
		hi |= tmp & (0x01000000 << 6);
	tmp <<= 3; /* in_key_lo << 9 */
		lo |= tmp & (0x00000002 << 9);
	tmp <<= 1; /* in_key_lo << 10 */
		lo |= tmp & (0x00000010 << 10);

	tmp = in_key_lo >> 1; /* in_key_lo >> 1 */
		lo |= tmp & ((0x00000008 | 0x00000080) >> 1);
	tmp >>= 1; /* in_key_lo >> 2 */
		hi |= tmp & (0x00000100 >> 2);
	tmp >>= 1; /* in_key_lo >> 3 */
		hi |= tmp & (0x00000800 >> 3);
	tmp >>= 2; /* in_key_lo >> 5 */
		hi |= tmp & (0x00000040 >> 5);
		lo |= tmp & (0x00001000 >> 5);
	tmp >>= 1; /* in_key_lo >> 6 */
		hi |= tmp & (0x00010000 >> 6);
	tmp >>= 1; /* in_key_lo >> 7 */
		hi |= tmp & (0x00000400 >> 7);
		lo |= tmp & (0x00080000 >> 7);
	tmp >>= 5; /* in_key_lo >> 12 */
		hi |= tmp & (0x00004000 >> 12);
		lo |= tmp & ((0x00020000 | 0x02000000) >> 12);
	tmp >>= 3; /* in_key_lo >> 15 */
		hi |= tmp & (0x04000000 >> 15);
	tmp >>= 1; /* in_key_lo >> 16 */
		hi |= tmp & (0x00800000 >> 16);
	tmp >>= 3; /* in_key_lo >> 19 */
		lo |= tmp & (0x00400000 >> 19);
	tmp >>= 1; /* in_key_lo >> 20 */
		hi |= tmp & (0x00100000 >> 20);

	out_key[0] = hi;
	out_key[1] = lo;
}


/*
	Expand Key
	(1) transform native 64-bit key by PC1 
	(2) now you got 56-bit key without parity
	(3) shift the 56-bit key and transform it by PC2
	(4) transform it by similar E
	(5) store the key in array(subkeys[], here)
*/
static void
slim_des_KeyExpand(slim_byte *in_key, slim_word *out_subkey)
{
	slim_word hi, lo, tmp;
	slim_int i;

	slim_des_PC1(in_key, &hi, &lo);

	for (i = 0; i < 16; i++) {
		tmp = cSlim_LS[i];
		hi = SLIM_DES_ROTATEL28(hi, tmp);
		lo = SLIM_DES_ROTATEL28(lo, tmp);
		slim_des_PC2AndSimilarE(hi, lo, out_subkey);
		out_subkey += 2;
	}
}


/* Initial Permutation */
static void
slim_des_IP(slim_byte *in_blk, slim_word *out_hi, slim_word *out_lo)
{
	slim_word hi, lo, tmp;

	/* from eight bytes to two 32-bit words */
#if !defined(SLIM_DES_RISC_OPTIMIZE)
	hi = (((slim_word)(in_blk[0])) << 24)
			| (((slim_word)(in_blk[1])) << 16)
			| (((slim_word)(in_blk[2])) <<  8)
			| (((slim_word)(in_blk[3])) <<  0);
	lo = (((slim_word)(in_blk[4])) << 24)
			| (((slim_word)(in_blk[5])) << 16)
			| (((slim_word)(in_blk[6])) <<  8)
			| (((slim_word)(in_blk[7])) <<  0);
#else
	hi = in_blk[0];
	hi = (hi << 8) | in_blk[1];
	hi = (hi << 8) | in_blk[2];
	hi = (hi << 8) | in_blk[3];
	lo = in_blk[4];
	lo = (lo << 8) | in_blk[5];
	lo = (lo << 8) | in_blk[6];
	lo = (lo << 8) | in_blk[7];
#endif

	/* initial permutation (Richard Outerbridge's algorithm) */
	tmp = ((hi >> 4) ^ lo) & 0x0f0f0f0f;
	lo ^= tmp;
	hi ^= tmp << 4;
	tmp = ((hi >> 16) ^ lo) & 0x0000ffff;
	lo ^= tmp;
	hi ^= tmp << 16;
	tmp = ((lo >> 2) ^ hi) & 0x33333333;
	hi ^= tmp;
	lo ^= tmp << 2;
	tmp = ((lo >> 8) ^ hi) & 0x00ff00ff;
	hi ^= tmp;
	lo ^= tmp <<  8;
	tmp = ((hi >> 1) ^ lo) & 0x55555555;
	lo ^= tmp;
	hi ^= tmp << 1;

	*out_hi = SLIM_DES_ROTATER32(hi, 1);
	*out_lo = SLIM_DES_ROTATER32(lo, 1);
}


/* Inverse of Initial Permutation */
static void
slim_des_InvIP(slim_word in_hi, slim_word in_lo, slim_byte *out_blk)
{
	slim_word tmp;

	in_hi = SLIM_DES_ROTATEL32(in_hi, 1);
	in_lo = SLIM_DES_ROTATEL32(in_lo, 1);

	/* inverse of initial permutation (Richard Outerbridge's algorithm) */
	tmp = ((in_hi >> 1) ^ in_lo) & 0x55555555;
	in_lo ^= tmp;
	in_hi ^= tmp << 1;
	tmp = ((in_lo >> 8) ^ in_hi) & 0x00ff00ff;
	in_hi ^= tmp;
	in_lo ^= tmp << 8;
	tmp = ((in_lo >> 2) ^ in_hi) & 0x33333333;
	in_hi ^= tmp;
	in_lo ^= tmp << 2;
	tmp = ((in_hi >> 16) ^ in_lo) & 0x0000ffff;
	in_lo ^= tmp;
	in_hi ^= tmp << 16;
	tmp = ((in_hi >> 4) ^ in_lo) & 0x0f0f0f0f;
	in_lo ^= tmp;
	in_hi ^= tmp << 4;

	/* from two 32-bit words to eight bytes */
#if !defined(SLIM_DES_RISC_OPTIMIZE)
	out_blk[0] = (slim_byte)(in_hi >> 24);
	out_blk[1] = (slim_byte)((in_hi & 0x00ff0000) >> 16);
	out_blk[2] = (slim_byte)((in_hi & 0x0000ff00) >>  8);
	out_blk[3] = (slim_byte)((in_hi & 0x000000ff) >>  0);
	out_blk[4] = (slim_byte)(in_lo >> 24);
	out_blk[5] = (slim_byte)((in_lo & 0x00ff0000) >> 16);
	out_blk[6] = (slim_byte)((in_lo & 0x0000ff00) >>  8);
	out_blk[7] = (slim_byte)((in_lo & 0x000000ff) >>  0);
#else
	out_blk[7] = (slim_byte)in_lo;
	in_lo >>= 8;
	out_blk[6] = (slim_byte)in_lo;
	in_lo >>= 8;
	out_blk[5] = (slim_byte)in_lo;
	in_lo >>= 8;
	out_blk[4] = (slim_byte)in_lo;
	out_blk[3] = (slim_byte)in_hi;
	in_hi >>= 8;
	out_blk[2] = (slim_byte)in_hi;
	in_hi >>= 8;
	out_blk[1] = (slim_byte)in_hi;
	in_hi >>= 8;
	out_blk[0] = (slim_byte)in_hi;
#endif
}


#if !defined(SLIM_DES_RISC_OPTIMIZE)
#define SLIM_DES_ROUND_HI(l,r,k)	\
	tmp=(k)^(r); tmp=SLIM_DES_ROTATEL32(tmp,2); \
	(l)^=cSlim_SboxAndP[7][tmp&0x3f]; \
	(l)^=cSlim_SboxAndP[5][(tmp>>8)&0x3f]; \
	(l)^=cSlim_SboxAndP[3][(tmp>>16)&0x3f]; \
	(l)^=cSlim_SboxAndP[1][(tmp>>24)&0x3f]
#define SLIM_DES_ROUND_LO(l,r,k)	\
	tmp=(k)^(r); tmp>>=2; \
	(l)^=cSlim_SboxAndP[6][tmp&0x3f]; \
	(l)^=cSlim_SboxAndP[4][(tmp>>8)&0x3f]; \
	(l)^=cSlim_SboxAndP[2][(tmp>>16)&0x3f]; \
	(l)^=cSlim_SboxAndP[0][(tmp>>24)&0x3f]
#else
#define SLIM_DES_ROUND_HI(l,r,k)	\
	tmp=(k)^(r); tmp=SLIM_DES_ROTATEL32(tmp,4); \
				(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[7])+(tmp&0xfc))); \
	tmp>>=8;	(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[5])+(tmp&0xfc))); \
	tmp>>=8;	(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[3])+(tmp&0xfc))); \
	tmp>>=8;	(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[1])+(tmp&0xfc)))
#define SLIM_DES_ROUND_LO(l,r,k)	\
	tmp=(k)^(r); \
				(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[6])+(tmp&0xfc))); \
	tmp>>=8;	(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[4])+(tmp&0xfc))); \
	tmp>>=8;	(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[2])+(tmp&0xfc))); \
	tmp>>=8;	(l)^=*((slim_word *)((slim_byte *)(cSlim_SboxAndP[0])+(tmp&0xfc)))
#endif


static void
slim_des_Iterate(slim_word *in_subkey, slim_word in_l, slim_word in_r, slim_word *out_l, slim_word *out_r)
{
	slim_word tmp, *skp;

	/* Hasing by Sbox table and transform by P */
	/* NOTICE THAT TWO TABLES ARE COMBINED! */

	/* iteration loop */
	skp = in_subkey;
	while (skp < in_subkey + 32) {
		SLIM_DES_ROUND_HI(in_l, in_r, *(skp++));
		SLIM_DES_ROUND_LO(in_l, in_r, *(skp++));
		SLIM_DES_ROUND_HI(in_r, in_l, *(skp++));
		SLIM_DES_ROUND_LO(in_r, in_l, *(skp++));
	}
	*out_l = in_l;
	*out_r = in_r;
}


static void
slim_des_InvIterate(slim_word *in_subkey, slim_word in_l, slim_word in_r, slim_word *out_l, slim_word *out_r)
{
	slim_word tmp, *skp;

	/* Hasing by Sbox table and transform by P */
	/* NOTICE THAT TWO TABLES ARE COMBINED! */
	/* Notice that subkeys are used in the reverse way of TDESSubKeys_Iterate(), for decoding */

	skp = in_subkey + 32;
	while (skp > in_subkey) {
		SLIM_DES_ROUND_LO(in_l, in_r, *(--skp));
		SLIM_DES_ROUND_HI(in_l, in_r, *(--skp));
		SLIM_DES_ROUND_LO(in_r, in_l, *(--skp));
		SLIM_DES_ROUND_HI(in_r, in_l, *(--skp));
	}
	*out_l = in_l;
	*out_r = in_r;
}

#endif /* defined(SLIM_CONFIG_CRYPT_USE_DES) || defined(SLIM_CONFIG_CRYPT_USE_2KEYDES3) || defined(SLIM_CONFIG_CRYPT_USE_DES3) */


/*=========
	 API
 =========*/

#ifdef SLIM_CONFIG_CRYPT_USE_DES
/*--------
	DES
 --------*/

void
TDES_SetKey(TDES *self, slim_byte *in_key, slim_int in_len)
{
	SLIM_ASSERT(in_len == 8);

	slim_des_KeyExpand(in_key, self->fSubKey);
}

void
TDES_Encrypt(TDES *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_word l, r;

	slim_des_IP(in_blk, &l, &r);
	slim_des_Iterate(self->fSubKey, l, r, &l, &r);
	slim_des_InvIP(r, l, out_blk);
}


void
TDES_Decrypt(TDES *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_word l, r;

	slim_des_IP(in_blk, &l, &r);
	slim_des_InvIterate(self->fSubKey, l, r, &l, &r);
	slim_des_InvIP(r, l, out_blk);
}

#endif /* SLIM_CONIFG_CRYPT_USE_DES */


#ifdef SLIM_CONFIG_CRYPT_USE_2KEYDES3
/*---------------------
	2 Key Triple DES
 ---------------------*/

void
T2KeyDES3_SetKey(T2KeyDES3 *self, slim_byte *in_key, slim_int in_len)
{
	SLIM_ASSERT(in_len == 16);

	slim_des_KeyExpand(in_key     , self->fSubKey[0]);
	slim_des_KeyExpand(in_key +  8, self->fSubKey[1]);
}

void
T2KeyDES3_Encrypt(T2KeyDES3 *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_word l, r;

	slim_des_IP(in_blk, &l, &r);
	slim_des_Iterate(self->fSubKey[0], l, r, &l, &r);
	slim_des_InvIterate(self->fSubKey[1], r, l, &l, &r);
	slim_des_Iterate(self->fSubKey[0], r, l, &l, &r);
	slim_des_InvIP(r, l, out_blk);
}

void
T2KeyDES3_Decrypt(T2KeyDES3 *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_word l, r;

	slim_des_IP(in_blk, &l, &r);
	slim_des_InvIterate(self->fSubKey[0], l, r, &l, &r);
	slim_des_Iterate(self->fSubKey[1], r, l, &l, &r);
	slim_des_InvIterate(self->fSubKey[0], r, l, &l, &r);
	slim_des_InvIP(r, l, out_blk);
}

#endif /* SLIM_CONFIG_CRYPT_USE_2KEYDES3 */


#ifdef SLIM_CONFIG_CRYPT_USE_DES3
/*---------------------
	3 Key Triple DES
 ---------------------*/

void
TDES3_SetKey(TDES3 *self, slim_byte *in_key, slim_int in_len)
{
	SLIM_ASSERT(in_len == 24);

	slim_des_KeyExpand(in_key     , self->fSubKey[0]);
	slim_des_KeyExpand(in_key +  8, self->fSubKey[1]);
	slim_des_KeyExpand(in_key + 16, self->fSubKey[2]);
}

void
TDES3_Encrypt(TDES3 *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_word l, r;

	slim_des_IP(in_blk, &l, &r);
	slim_des_Iterate(self->fSubKey[0], l, r, &l, &r);
	slim_des_InvIterate(self->fSubKey[1], r, l, &l, &r);
	slim_des_Iterate(self->fSubKey[2], r, l, &l, &r);
	slim_des_InvIP(r, l, out_blk);
}

void
TDES3_Decrypt(TDES3 *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_word l, r;

	slim_des_IP(in_blk, &l, &r);
	slim_des_InvIterate(self->fSubKey[2], l, r, &l, &r);
	slim_des_Iterate(self->fSubKey[1], r, l, &l, &r);
	slim_des_InvIterate(self->fSubKey[0], r, l, &l, &r);
	slim_des_InvIP(r, l, out_blk);
}

#endif /* SLIM_CONFIG_CRYPT_USE_DES3 */
