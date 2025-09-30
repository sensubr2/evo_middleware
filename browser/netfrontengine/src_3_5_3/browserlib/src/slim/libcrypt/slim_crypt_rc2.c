/*
	slim_crypt_rc2.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* A Description of the RC2(r) Encryption Algorithm	*/
/* Implemented from RFC2268							*/

#include <slim/libcrypt.h>

#ifdef SLIM_CONFIG_CRYPT_USE_RC2

/* RFC2268 3. Encryption algorithm and 4. Decryption algorithm : (x rol k), (x ror k) */
/* (these macros are only for 32bits data. and note that upper 16bits become unfixed) */
#define SLIM_RC2_ROTATEL16(d,x)	(d)&=0x0000ffff; (d)<<=(x); (d)|=((d)>>16)
#define SLIM_RC2_ROTATER16(d,x)	(d)&=0x0000ffff; (d)<<=(16-(x)); (d)|=((d)>>16)

/* RFC2268 2. Key expansion : PITABLE */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_RC2_PI[256] = {
	0xd9, 0x78, 0xf9, 0xc4, 0x19, 0xdd, 0xb5, 0xed, 0x28, 0xe9, 0xfd, 0x79, 0x4a, 0xa0, 0xd8, 0x9d,
	0xc6, 0x7e, 0x37, 0x83, 0x2b, 0x76, 0x53, 0x8e, 0x62, 0x4c, 0x64, 0x88, 0x44, 0x8b, 0xfb, 0xa2,
	0x17, 0x9a, 0x59, 0xf5, 0x87, 0xb3, 0x4f, 0x13, 0x61, 0x45, 0x6d, 0x8d, 0x09, 0x81, 0x7d, 0x32,
	0xbd, 0x8f, 0x40, 0xeb, 0x86, 0xb7, 0x7b, 0x0b, 0xf0, 0x95, 0x21, 0x22, 0x5c, 0x6b, 0x4e, 0x82,
	0x54, 0xd6, 0x65, 0x93, 0xce, 0x60, 0xb2, 0x1c, 0x73, 0x56, 0xc0, 0x14, 0xa7, 0x8c, 0xf1, 0xdc,
	0x12, 0x75, 0xca, 0x1f, 0x3b, 0xbe, 0xe4, 0xd1, 0x42, 0x3d, 0xd4, 0x30, 0xa3, 0x3c, 0xb6, 0x26,
	0x6f, 0xbf, 0x0e, 0xda, 0x46, 0x69, 0x07, 0x57, 0x27, 0xf2, 0x1d, 0x9b, 0xbc, 0x94, 0x43, 0x03,
	0xf8, 0x11, 0xc7, 0xf6, 0x90, 0xef, 0x3e, 0xe7, 0x06, 0xc3, 0xd5, 0x2f, 0xc8, 0x66, 0x1e, 0xd7,
	0x08, 0xe8, 0xea, 0xde, 0x80, 0x52, 0xee, 0xf7, 0x84, 0xaa, 0x72, 0xac, 0x35, 0x4d, 0x6a, 0x2a,
	0x96, 0x1a, 0xd2, 0x71, 0x5a, 0x15, 0x49, 0x74, 0x4b, 0x9f, 0xd0, 0x5e, 0x04, 0x18, 0xa4, 0xec,
	0xc2, 0xe0, 0x41, 0x6e, 0x0f, 0x51, 0xcb, 0xcc, 0x24, 0x91, 0xaf, 0x50, 0xa1, 0xf4, 0x70, 0x39,
	0x99, 0x7c, 0x3a, 0x85, 0x23, 0xb8, 0xb4, 0x7a, 0xfc, 0x02, 0x36, 0x5b, 0x25, 0x55, 0x97, 0x31,
	0x2d, 0x5d, 0xfa, 0x98, 0xe3, 0x8a, 0x92, 0xae, 0x05, 0xdf, 0x29, 0x10, 0x67, 0x6c, 0xba, 0xc9,
	0xd3, 0x00, 0xe6, 0xcf, 0xe1, 0x9e, 0xa8, 0x2c, 0x63, 0x16, 0x01, 0x3f, 0x58, 0xe2, 0x89, 0xa9,
	0x0d, 0x38, 0x34, 0x1b, 0xab, 0x33, 0xff, 0xb0, 0xbb, 0x48, 0x0c, 0x5f, 0xb9, 0xb1, 0xcd, 0x2e,
	0xc5, 0xf3, 0xdb, 0x47, 0xe5, 0xa5, 0x9c, 0x77, 0x0a, 0xa6, 0x20, 0x68, 0xfe, 0x7f, 0xc1, 0xad
};

/* Maigc number for endian check */
SLIM_PRIVATE SLIM_ROM slim_word cSlim_RC2_Magic = 0x52433220;	/* "RC2 " */


/* API */

void
TRC2_SetKey(TRC2 *self, slim_byte *in_key, slim_int in_len)
{
	/* This implimentation can be used only on " T1(bits) == T(bytes) * 8 " */

	slim_int i, j;
	slim_word t;
	slim_byte *kbp;
	slim_half *khp;

	if (in_len <= 0) {
		/*	When key length is 0, we don't known about key in self. 
			So we only protect invalid access to in_key				*/
		return;
	}
	if (in_len > 128) {
		in_len = 128;
	}

	kbp = (slim_byte *)self->fKey;
	slim_memcpy(kbp, in_key, in_len);

	t = kbp[in_len - 1];
	for (i = in_len, j = 0; i < 128; i++, j++) {
		t = cSlim_RC2_PI[(t + kbp[j]) & 0xff];
		kbp[i] = (slim_byte)t;
	}

	t = cSlim_RC2_PI[kbp[j]];
	kbp[j] = (slim_byte)t;

	for (j--, i--; j >= 0; j--, i--) {
		t = cSlim_RC2_PI[t ^ kbp[i]];
		kbp[j] = (slim_byte)t;
	}

	/* Find out what the byte order. If little endian, do nothing */
	if (*((slim_char *)&cSlim_RC2_Magic) == SLIM_C('R')) {
		khp = self->fKey;
		for (i = 0; i < 64; i++) {
			t = khp[i];
			t <<= 8;
			khp[i] = (slim_half)(t | (t >> 16));
		}
	}
}


void
TRC2_Encrypt(TRC2 *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_int i;
	slim_word w0, w1, w2, w3;
	slim_half *khp, *thp;

	w0 = (in_blk[1] << 8) | in_blk[0];
	w1 = (in_blk[3] << 8) | in_blk[2];
	w2 = (in_blk[5] << 8) | in_blk[4];
	w3 = (in_blk[7] << 8) | in_blk[6];
	khp = thp = self->fKey;

	i = 16;
	while (i-- > 0) {
		w0 += (w1 & ~w3) + (w2 & w3) + *(thp++);
		SLIM_RC2_ROTATEL16(w0, 1);
		w1 += (w2 & ~w0) + (w3 & w0) + *(thp++);
		SLIM_RC2_ROTATEL16(w1, 2);
		w2 += (w3 & ~w1) + (w0 & w1) + *(thp++);
		SLIM_RC2_ROTATEL16(w2, 3);
		w3 += (w0 & ~w2) + (w1 & w2) + *(thp++);
		SLIM_RC2_ROTATEL16(w3, 5);
		if (i == 11 || i == 5) {
			w0 += khp[w3 & 0x3f];
			w1 += khp[w0 & 0x3f];
			w2 += khp[w1 & 0x3f];
			w3 += khp[w2 & 0x3f];
		}
	}

	out_blk[0] = (slim_byte)w0;
	out_blk[1] = (slim_byte)(w0 >> 8);
	out_blk[2] = (slim_byte)w1;
	out_blk[3] = (slim_byte)(w1 >> 8);
	out_blk[4] = (slim_byte)w2;
	out_blk[5] = (slim_byte)(w2 >> 8);
	out_blk[6] = (slim_byte)w3;
	out_blk[7] = (slim_byte)(w3 >> 8);
}


void
TRC2_Decrypt(TRC2 *self, slim_byte *in_blk, slim_byte *out_blk)
{
	slim_int i;
	slim_word w0, w1, w2, w3;
	slim_half *khp, *thp;

	w0 = (in_blk[1] << 8) | in_blk[0];
	w1 = (in_blk[3] << 8) | in_blk[2];
	w2 = (in_blk[5] << 8) | in_blk[4];
	w3 = (in_blk[7] << 8) | in_blk[6];
	khp = self->fKey;
	thp = khp + 63;

	i = 16;
	while (i-- > 0) {
		SLIM_RC2_ROTATER16(w3, 5);
		w3 -= (w0 & ~w2) + (w1 & w2) + *(thp--);
		SLIM_RC2_ROTATER16(w2, 3);
		w2 -= (w3 & ~w1) + (w0 & w1) + *(thp--);
		SLIM_RC2_ROTATER16(w1, 2);
		w1 -= (w2 & ~w0) + (w3 & w0) + *(thp--);
		SLIM_RC2_ROTATER16(w0, 1);
		w0 -= (w1 & ~w3) + (w2 & w3) + *(thp--);
		if (i == 5 || i == 11) {
			w3 -= khp[w2 & 0x3f];
			w2 -= khp[w1 & 0x3f];
			w1 -= khp[w0 & 0x3f];
			w0 -= khp[w3 & 0x3f];
		}
	}

	out_blk[0] = (slim_byte)w0;
	out_blk[1] = (slim_byte)(w0 >> 8);
	out_blk[2] = (slim_byte)w1;
	out_blk[3] = (slim_byte)(w1 >> 8);
	out_blk[4] = (slim_byte)w2;
	out_blk[5] = (slim_byte)(w2 >> 8);
	out_blk[6] = (slim_byte)w3;
	out_blk[7] = (slim_byte)(w3 >> 8);
}

#endif /* SLIM_CONFIG_CRYPT_USE_RC2 */
