/*
	slim_crypt_random.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

#define SLIM_CRYPT_MD5_RANDOM_BYTES	16

#ifdef SLIM_CONFIG_CRYPT_USE_PRBG

#ifdef SLIM_CONFIG_CRYPT_USE_X962

/*===================================================
	X9.62 SHA-1 Type Pseudo-Randome Byte Generator
 ===================================================*/

#define SLIM_CRYPT_RANDOM_X962ZEROS		64
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_X962Zero[SLIM_CRYPT_RANDOM_X962ZEROS] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};


/*-------------------
	Local Function
 -------------------*/

/*
	Generator Engine.

	The engine is implemented by using X9.62 PRNG algorithm (SHA-1 version).
	The engine generates a pseudo-random "integer" in the interval [1, n-1], 
	where "n" is a prime number selected at the initialization of the PRBG.
	The generated "integer" is translated a "byte-stream" and stored in the PRBG.
*/
static slim_bool
TCryptRandom_Engine(TCryptRandom *self)
{
	slim_int i;

	slim_byte tmp[80] = {0};
	slim_bool result = slim_false;

	TSHS sha;
	TBignum *state_bn = slim_nil, *prime_bn = slim_nil, *tmp_bn = slim_nil, *rem_bn = slim_nil;

	state_bn = TBignum_Malloc(32);
	if (state_bn == slim_nil)	goto err;
	prime_bn = TBignum_Malloc(32);
	if (prime_bn == slim_nil)	goto err;
	tmp_bn = TBignum_Malloc(32);
	if (tmp_bn == slim_nil)		goto err;
	rem_bn = TBignum_Malloc(32);
	if (rem_bn == slim_nil)		goto err;

	for (i = 0; i < 4; i++) {
		TSHS_Initialize(&sha);
		TSHS_Update(&sha, self->fState, self->fStateBytes);
		TSHS_Update(&sha, (slim_byte *)cSlim_X962Zero, SLIM_CRYPT_RANDOM_X962ZEROS - self->fStateBytes);
		TSHS_Finalize(&sha, &tmp[i*20]);

		if (!TBignum_FromByteArray(state_bn, self->fState, self->fStateBytes))
			goto err;
		if (!TBignum_FromByteArray(tmp_bn, &tmp[i*20], 20))
			goto err;
		TBignum_AddQ(state_bn, 1);
		TBignum_Add(state_bn, tmp_bn);
		TBignum_ModP2(state_bn, self->fStateBytes * SLIM_BIGNUM_BITS_PER_BYTE);
		if (!TBignum_ToByteArray(state_bn, self->fState, self->fStateBytes))
			goto err;
	}

	if (!TBignum_FromByteArray(prime_bn, self->fPrime, self->fPrimeBytes))
		goto err;
	if (!TBignum_FromByteArray(tmp_bn, tmp, 80))
		goto err;
	TBignum_SubQ(prime_bn, 1);
	if (TBignum_Mod(rem_bn, tmp_bn, prime_bn) != SLIM_BIGNUM_E_OK)
		goto err;
	TBignum_AddQ(rem_bn, 1);
	self->fRandomBytes = TBignum_Len(rem_bn) * 4;
	SLIM_ASSERT(self->fRandomBytes <= 64);
	if (!TBignum_ToByteArray(rem_bn, self->fRandom, self->fRandomBytes))
		goto err;
	result = slim_true;

err:
	if (state_bn)	{TBignum_FillZero(state_bn);	TBignum_Free(state_bn);}
	if (prime_bn)	{TBignum_FillZero(prime_bn);	TBignum_Free(prime_bn);}
	if (tmp_bn)		{TBignum_FillZero(tmp_bn);		TBignum_Free(tmp_bn);}
	if (rem_bn)		{TBignum_FillZero(rem_bn);		TBignum_Free(rem_bn);}
	slim_memset(tmp, 0, 80);

	return result;
}


/*---------
	 API
 ---------*/

/*
	Initialization.
*/
slim_bool
TCryptRandom_Initialize(TCryptRandom *self, slim_int in_seed)
{
	TMD5 ctx;
	slim_int i, j;
	slim_int tick;
	slim_byte random[SLIM_CRYPT_MD5_RANDOM_BYTES];

	TBignum *bn = slim_nil;
	slim_bool result = slim_false;

	bn = TBignum_Malloc(20);
	if (!bn)
		goto end;

	slim_memset(self->fRandom, 0x00, 80);
	slim_set_random_seed(in_seed);

	for (i = 0; i < 64; i += SLIM_CRYPT_MD5_DIGESTSIZE) {
		/* random state */
		tick = slimGetTickCountPeer();
		for (j = 0; j < SLIM_CRYPT_MD5_RANDOM_BYTES; ++j)
			random[j] = (slim_byte)slim_random(256);	/* [0, 255] */
		TMD5_Initialize(&ctx);
		TMD5_Update(&ctx, (slim_byte *)&in_seed, sizeof(slim_int));
		TMD5_Update(&ctx, (slim_byte *)&tick, sizeof(slim_int));
		TMD5_Update(&ctx, random, SLIM_CRYPT_MD5_RANDOM_BYTES);
		TMD5_Finalize(&ctx, &self->fState[i]);

		/* prime seed */
		tick = slimGetTickCountPeer();
		random = slim_random(SLIM_INT_MAX);	/* [0, SLIM_INT_MAX) */
		TMD5_Initialize(&ctx);
		TMD5_Update(&ctx, (slim_byte *)&in_seed, sizeof(slim_int));
		TMD5_Update(&ctx, (slim_byte *)&tick, sizeof(slim_int));
		TMD5_Update(&ctx, (slim_byte *)&random, sizeof(slim_int));
		TMD5_Finalize(&ctx, &self->fPrime[i]);
	}

	/* create prime bignum */
	if (!TBignum_FromByteArray(bn, self->fPrime, 64))
		goto end;
	if (TBignum_GeneratePrime(bn) != SLIM_BIGNUM_IS_PRIME)
		goto end;
	if (!TBignum_ToByteArray(bn, self->fPrime, 64))
		goto end;

	self->fPrimeBytes  = 64;
	self->fStateBytes  = 64;
	self->fRandomBytes = 0;

	result = slim_true;

end:
	if (bn)
		TBignum_Free(bn);
	return result;
}


/*
	Finalization.

	Zeroize the object.
*/
void
TCryptRandom_Finalize(TCryptRandom *self)
{
	slim_memset(self, 0x00, sizeof(TCryptRandom));
}


/*
	Generate pseudo-random bytes.

	If no more available random bytes, the engine is called.
*/
slim_bool
TCryptRandom_GenerateBytes(TCryptRandom *self, slim_byte *out_random, slim_word in_req_bytes)
{
	slim_word bytes;

	while (in_req_bytes > 0) {
		if (self->fRandomBytes == 0)
			if (TCryptRandom_Engine(self) == slim_false)
				return slim_false;

		bytes = (in_req_bytes > self->fRandomBytes ? self->fRandomBytes : in_req_bytes);

		out_random = (slim_byte *)slim_memcpy(out_random, self->fRandom, bytes) + bytes;
		self->fRandomBytes = self->fRandomBytes - bytes;
		in_req_bytes -= bytes;
	}

	return slim_true;
}



#else /* !defined(SLIM_CONFIG_CRYPT_USE_X962) */

/*======================================
	SLIM Pseudo-Random Byte Generator
 ======================================*/

#define SLIM_CRYPT_RANDOM_BYTES_RQ 512


/*-------------------
	Local Function
 -------------------*/

static void
TCryptRandom_Kernel(slim_byte *out_output, slim_byte *in_src, slim_word in_len)
{
	TSHS md_ctx;
	TRC4 rc4_ctx;
	slim_byte *rc4_key_src;
	slim_byte *rc4_data;
	slim_byte rc4_src[SLIM_CRYPT_SHS_DIGESTSIZE];

	TSHS_Initialize(&md_ctx);
	TSHS_Update(&md_ctx, in_src, in_len);
	TSHS_Finalize(&md_ctx, rc4_src);

	rc4_key_src = rc4_src;
	rc4_data    = rc4_src + 4;

	TRC4_Initialize(&rc4_ctx, rc4_key_src, 4);	/* 4 byte = 32 bit */
	TRC4_Update(&rc4_ctx, rc4_data, 16, out_output);
	TRC4_Finalize(&rc4_ctx);
}


static void
TCryptRandom_Update(TCryptRandom *self, slim_byte *in_src, slim_word in_len)
{
	slim_byte digest[16];
	slim_word i, j;

	TCryptRandom_Kernel(digest, in_src, in_len);

	for (j = 0, i = 16; i > 0; i--) {
		j += self->fState[i-1] + digest[i-1];
		self->fState[i-1] = (slim_byte)j;
		j >>= 8;
	}

	if (self->fBytesNeeded < in_len)
		self->fBytesNeeded = 0;
	else
		self->fBytesNeeded -= in_len;
}


/*
	Set seed and update state
*/
static void
TCryptRandom_SetRandomSeed(TCryptRandom *self, slim_int in_seed)
{
	TMD5 ctx;
	slim_int i;
	slim_int tick;
	slim_byte random[SLIM_CRYPT_MD5_RANDOM_BYTES];
	slim_byte seed[SLIM_CRYPT_MD5_DIGESTSIZE];

	self->fOutputAvailable = 0;
	self->fBytesNeeded = SLIM_CRYPT_RANDOM_BYTES_RQ;

	slim_set_random_seed(in_seed);

	while (self->fBytesNeeded) {
		tick = slimGetTickCountPeer();
		for (i = 0; i < SLIM_CRYPT_MD5_RANDOM_BYTES; ++i)
			random[i] = (slim_byte)slim_random(256);	/* [0, 256] */
		TMD5_Initialize(&ctx);
		TMD5_Update(&ctx, (slim_byte *)&in_seed, sizeof(slim_int));
		TMD5_Update(&ctx, (slim_byte *)&tick, sizeof(slim_int));
		TMD5_Update(&ctx, random, SLIM_CRYPT_MD5_RANDOM_BYTES);
		TMD5_Finalize(&ctx, seed);
		TCryptRandom_Update(self, seed, SLIM_CRYPT_MD5_DIGESTSIZE);
	}
}



/*---------
	 API
 ---------*/

slim_bool
TCryptRandom_Initialize(TCryptRandom *self, slim_int in_seed)
{
	slim_memset(self, 0, sizeof(TCryptRandom));
	TCryptRandom_SetRandomSeed(self, in_seed);
	self->fBytesNeeded = SLIM_CRYPT_RANDOM_BYTES_RQ;
	return slim_true;
}


void
TCryptRandom_Finalize(TCryptRandom *self)
{
    slim_memset((slim_byte*)self, 0, sizeof(TCryptRandom));
}


slim_bool
TCryptRandom_GenerateBytes(TCryptRandom *self, slim_byte *out_random, slim_word in_len)
{
	slim_int i;
	slim_word avail;

	if (self->fBytesNeeded >= SLIM_CRYPT_RANDOM_BYTES_RQ) {
		slim_int seed;
		seed = slim_random(256) * slimGetTickCountPeer();
		TCryptRandom_SetRandomSeed(self, seed);
	}

	avail = self->fOutputAvailable;

	while (avail < in_len) {
		slim_memcpy(out_random, &self->fOutput[16-avail], avail);
		in_len -= avail;
		out_random += avail;
		self->fBytesNeeded += avail;

		TCryptRandom_Kernel(self->fOutput, self->fState, 16);
		avail = 16;

		for (i = 16; i > 0; i--)
			if (self->fState[i-1]++)
				break;
	}

	slim_memcpy(out_random, &self->fOutput[16-avail], in_len);
	self->fBytesNeeded += in_len;
	self->fOutputAvailable = avail - in_len;

	return slim_true;
}

#endif /* SLIM_CONFIG_CRYPT_USE_X962 */

#endif /* SLIM_CONFIG_CRYPT_USE_PRBG */
