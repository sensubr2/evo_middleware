/*
	slim_crypt_md2.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* The MD2 Message-Digest Algorithm	*/
/* Implemented from RFC1319			*/

#include <slim/libcrypt.h>

#ifdef SLIM_CONFIG_CRYPT_USE_MD2

/* 256-byte "random" permutation constructed from the digits of pi. */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_MD2_S[256] = {
	0x29, 0x2e, 0x43, 0xc9, 0xa2, 0xd8, 0x7c, 0x01, 0x3d, 0x36, 0x54, 0xa1, 0xec, 0xf0, 0x06, 0x13,
	0x62, 0xa7, 0x05, 0xf3, 0xc0, 0xc7, 0x73, 0x8c, 0x98, 0x93, 0x2b, 0xd9, 0xbc, 0x4c, 0x82, 0xca,
	0x1e, 0x9b, 0x57, 0x3c, 0xfd, 0xd4, 0xe0, 0x16, 0x67, 0x42, 0x6f, 0x18, 0x8a, 0x17, 0xe5, 0x12,
	0xbe, 0x4e, 0xc4, 0xd6, 0xda, 0x9e, 0xde, 0x49, 0xa0, 0xfb, 0xf5, 0x8e, 0xbb, 0x2f, 0xee, 0x7a,
	0xa9, 0x68, 0x79, 0x91, 0x15, 0xb2, 0x07, 0x3f, 0x94, 0xc2, 0x10, 0x89, 0x0b, 0x22, 0x5f, 0x21,
	0x80, 0x7f, 0x5d, 0x9a, 0x5a, 0x90, 0x32, 0x27, 0x35, 0x3e, 0xcc, 0xe7, 0xbf, 0xf7, 0x97, 0x03,
	0xff, 0x19, 0x30, 0xb3, 0x48, 0xa5, 0xb5, 0xd1, 0xd7, 0x5e, 0x92, 0x2a, 0xac, 0x56, 0xaa, 0xc6,
	0x4f, 0xb8, 0x38, 0xd2, 0x96, 0xa4, 0x7d, 0xb6, 0x76, 0xfc, 0x6b, 0xe2, 0x9c, 0x74, 0x04, 0xf1,
	0x45, 0x9d, 0x70, 0x59, 0x64, 0x71, 0x87, 0x20, 0x86, 0x5b, 0xcf, 0x65, 0xe6, 0x2d, 0xa8, 0x02,
	0x1b, 0x60, 0x25, 0xad, 0xae, 0xb0, 0xb9, 0xf6, 0x1c, 0x46, 0x61, 0x69, 0x34, 0x40, 0x7e, 0x0f,
	0x55, 0x47, 0xa3, 0x23, 0xdd, 0x51, 0xaf, 0x3a, 0xc3, 0x5c, 0xf9, 0xce, 0xba, 0xc5, 0xea, 0x26,
	0x2c, 0x53, 0x0d, 0x6e, 0x85, 0x28, 0x84, 0x09, 0xd3, 0xdf, 0xcd, 0xf4, 0x41, 0x81, 0x4d, 0x52,
	0x6a, 0xdc, 0x37, 0xc8, 0x6c, 0xc1, 0xab, 0xfa, 0x24, 0xe1, 0x7b, 0x08, 0x0c, 0xbd, 0xb1, 0x4a,
	0x78, 0x88, 0x95, 0x8b, 0xe3, 0x63, 0xe8, 0x6d, 0xe9, 0xcb, 0xd5, 0xfe, 0x3b, 0x00, 0x1d, 0x39,
	0xf2, 0xef, 0xb7, 0x0e, 0x66, 0x58, 0xd0, 0xe4, 0xa6, 0x77, 0x72, 0xf8, 0xeb, 0x75, 0x4b, 0x0a,
	0x31, 0x44, 0x50, 0xb4, 0x8f, 0xed, 0x1f, 0x1a, 0xdb, 0x99, 0x8d, 0x33, 0x9f, 0x11, 0x83, 0x14
};


/* block transformation. update state and checksum */
static void
slim_md2_transform_block(slim_word *in_xwp)
{
	slim_word i, j, t;
	slim_byte *xbp;

	/* work=state^block (by 32bits word operation) */
	for (i = 0; i < 4; i++) {
		in_xwp[i + 8] = in_xwp[i] ^ in_xwp[i + 4];
	}

	xbp = (slim_byte *)in_xwp;

	/* update checksum */
	t = xbp[48 + 15];
	for (i = 0; i < 16; i++) {
		t ^= xbp[i + 16];
		t = cSlim_MD2_S[t];
		t ^= xbp[i + 48];
		xbp[i + 48] = (slim_byte)t;
	}

	/* update state (18 rounds) */
	/* 17 rounds are given to state, block and state^block. last round is given only to state */
	t = 0;
	for (i = 0; i < 17; i++) {
		for (j = 0; j < 48; j++) {
			t = cSlim_MD2_S[t];
			t ^= xbp[j];
			xbp[j] = (slim_byte)t;
		}
		t += i;
		t &= 0xff;
	}
	for (j = 0; j < 16; j++) {
		t = cSlim_MD2_S[t];
		t ^= xbp[j];
		xbp[j] = (slim_byte)t;
	}
}

/* checksum transformation. update state */
static void
slim_md2_transform_checksum(slim_word *in_xwp)
{
	slim_word i, j, t;
	slim_byte *xbp;

	/* block=checksum and work=state^block (by 32bits word operation) */
	for (i = 0; i < 4; i++) {
		t = in_xwp[i + 12];
		in_xwp[i + 4] = t;
		in_xwp[i + 8] = in_xwp[i] ^ t;
	}

	xbp = (slim_byte *)in_xwp;

	/* update state (18 rounds) */
	/* 17 rounds are given to state, block and state^block. last round is given only to state */
	t = 0;
	for (i = 0; i < 17; i++) {
		for (j = 0; j < 48; j++) {
			t = cSlim_MD2_S[t];
			t ^= xbp[j];
			xbp[j] = (slim_byte)t;
		}
		t += i;
		t &= 0xff;
	}
	for (j = 0; j < 16; j++) {
		t = cSlim_MD2_S[t];
		t ^= xbp[j];
		xbp[j] = (slim_byte)t;
	}
}

/* API */

void
TMD2_Initialize(TMD2 *self)
{
	slim_word *xwp;

	xwp = self->fXW;
	slim_memset(xwp +  0, 0, 16); /* state */
	slim_memset(xwp + 12, 0, 16); /* checksum */
	self->fCount = 0;
}


void
TMD2_Update(TMD2 *self, slim_byte *in_buf, slim_word in_len)
{
	slim_word *xwp;
	slim_word offset, padd_len;

	xwp = self->fXW;

	/* Update number of bytes mod 16 */
	offset = self->fCount;
	self->fCount = (offset + in_len) & 0x0f;

	/* test whether the sum of the length of a cached block and that of a currently given block exceeds 16bytes */
	if (offset + in_len >= 16) {
		/* copy some first bytes of in_buf into block, so that block might have 16bytes data exactly */
		padd_len = 16 - offset;
		slim_memcpy((slim_byte *)xwp + 16 + offset, in_buf, padd_len);
		slim_md2_transform_block(xwp);
		in_buf += padd_len;
		in_len -= padd_len;

		/* Process data in 16bytes chunks */
		while (in_len >= 16) {
			slim_memcpy((slim_byte *)xwp + 16, in_buf, 16);
			slim_md2_transform_block(xwp);
			in_buf += 16;
			in_len -= 16;
		}
		slim_memcpy((slim_byte *)xwp + 16, in_buf, in_len);
	} else {
		/* Since the sum does not reach 16bytes, no transform is needed */
		slim_memcpy((slim_byte *)xwp + 16 + offset, in_buf, in_len);
	}
}

void
TMD2_Finalize(TMD2 *self, slim_byte *out_digest)
{
	slim_word *xwp;
	slim_word offset, padd_len;

	xwp = self->fXW;

	/* Append padding bytes */
	offset = self->fCount;
	padd_len = 16 - offset;
	slim_memset((slim_byte *)xwp + 16 + offset, padd_len, padd_len);

	slim_md2_transform_block(xwp);

	/* Extend with checksum */
	slim_md2_transform_checksum(xwp);

	/* set digest */
	if (out_digest != slim_nil) {
		slim_memcpy(out_digest, xwp, 16);
	}

	/* Zeroize sensitive information */
	slim_memset(self, 0, sizeof(TMD2));
}

#endif /* SLIM_CONFIG_CRYPT_USE_MD2 */
