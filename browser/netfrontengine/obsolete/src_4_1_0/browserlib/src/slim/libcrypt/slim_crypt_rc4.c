/*
	slim_crypt_rc4.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

/* A Stream Cipher Encryption Algorithm "Arcfour"		*/
/* (INTERNET-DRAFT <draft-kaukonen-cipher-arcfour-03>)	*/

#ifdef SLIM_CONFIG_CRYPT_USE_RC4

/*========
	API
 ========*/

/* INTERNET-DRAFT <draft-kaukonen-cipher-arcfour-03> 3.1 Key Setup */
void
TRC4_Initialize(TRC4 *self, slim_byte *in_source, slim_int in_len)
{
	slim_int i, j, k, a, b;
	slim_byte *sp;

	sp = self->fSbox;
	for (i = 0; i < 256; i++) {
		sp[i] = (slim_byte)i;
	}
	self->fI = 0;
	self->fJ = 0;

	if (in_len > 0) {
		for (i = 0, j = 0, k = 0; i < 256; i++) {
			a = sp[i];
			j += a + in_source[k];
			j &= 0xff;
			b = sp[j];
			sp[i] = (slim_byte)b;
			sp[j] = (slim_byte)a;
			if (++k >= in_len) {
				k = 0;
			}
		}
	} else {
		/*	When key length is 0, we don't known about data in Sbox. 
			So we only protect invalid access to in_source.			*/
	}
}


/* INTERNET-DRAFT <draft-kaukonen-cipher-arcfour-03> 3.2 Stream Generation */
void
TRC4_Update(TRC4 *self, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	slim_int i, j, a, b;
	slim_byte *sp;

	i = self->fI;
	j = self->fJ;
	sp = self->fSbox;
	while (in_len-- > 0) {
		i++;
		i &= 0xff;
		a = sp[i];
		j += a;
		j &= 0xff;
		b = sp[j];
		sp[i] = (slim_byte)b;
		sp[j] = (slim_byte)a;
		*out_buf++ = (slim_byte)(*in_buf++ ^ sp[(a + b) & 0xff]);
	}
	self->fI = i;
	self->fJ = j;
}


void
TRC4_Finalize(TRC4 *self)
{
	/* Zeroize sensitive information */
	slim_memset(self, 0, sizeof(TRC4));
}

#endif /* SLIM_CONFIG_CRYPT_USE_RC4 */
