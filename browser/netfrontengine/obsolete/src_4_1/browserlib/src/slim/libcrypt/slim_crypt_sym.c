/*
	slim_crypt_sym.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

/*========================
	Stream Cipher Class
 ========================*/
#ifdef SLIM_CONFIG_CRYPT_USE_STRM

/* Null */
static void
TNullCipher_Null(void)
{
}


static void
TNullCipher_Update(void *ctx, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	if (in_buf != out_buf)
		slim_memcpy(out_buf, in_buf, in_len);
}


slim_bool
TStrmCipher_Initialize(TStrmCipher *self, TSymCipherInfo *in_info)
{
	slim_int base_algo;
	
	base_algo = TSymCipherInfo_BaseAlgo(in_info);
	SLIM_ASSERT(base_algo >= SLIM_CRYPT_STRM_ALGO_NULL);
	SLIM_ASSERT(base_algo < SLIM_CRYPT_STRM_ALGOS);

	switch (base_algo) {
	case SLIM_CRYPT_STRM_ALGO_NULL:
		self->fAlgo = SLIM_CRYPT_STRM_ALGO_NULL;
		self->fCtxInitializeProc = (TStrmCipherCtxInitializeProc)TNullCipher_Null;
		self->fCtxUpdateProc = (TStrmCipherCtxUpdateProc)TNullCipher_Update;
		self->fCtxFinalizeProc = (TStrmCipherCtxFinalizeProc)TNullCipher_Null;
		break;

#ifdef SLIM_CONFIG_CRYPT_USE_RC4
	case SLIM_CRYPT_STRM_ALGO_RC4:
		self->fAlgo = SLIM_CRYPT_STRM_ALGO_RC4;
		self->fCtxInitializeProc = (TStrmCipherCtxInitializeProc)TRC4_Initialize;
		self->fCtxUpdateProc = (TStrmCipherCtxUpdateProc)TRC4_Update;
		self->fCtxFinalizeProc = (TStrmCipherCtxFinalizeProc)TRC4_Finalize;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_RC4 */

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	(*self->fCtxInitializeProc)(&self->fCtx, in_info->fKey, in_info->fKeyLen);

	return slim_true;
}


slim_int
TStrmCipher_Update(TStrmCipher *self, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	(*self->fCtxUpdateProc)(&self->fCtx, in_buf, in_len, out_buf);
	return in_len;
}


void
TStrmCipher_Finalize(TStrmCipher *self)
{
	(*self->fCtxFinalizeProc)(&self->fCtx);
}

#endif /* SLIM_CONFIG_CRYPT_USE_STRM */



/*=======================
	Block Cipher Class
 =======================*/

/*-----------------------
	Basic Block Cipher
 -----------------------*/

static slim_bool
TBlkCipherBase_Initialize(TBlkCipherBase *in_base, TSymCipherInfo *in_info)
{
	slim_int base_algo;

	base_algo = TSymCipherInfo_BaseAlgo(in_info);
	SLIM_ASSERT(base_algo >= SLIM_CRYPT_BLK_ALGO_RC2);
	SLIM_ASSERT(base_algo < SLIM_CRYPT_BLK_ALGOS);

	switch (base_algo) {
#ifdef SLIM_CONFIG_CRYPT_USE_RC2
	case SLIM_CRYPT_BLK_ALGO_RC2:
		in_base->fAlgo = SLIM_CRYPT_BLK_ALGO_RC2;
		in_base->fSetKeyProc = (TBlkCipherBaseCtxSetKeyProc)TRC2_SetKey;
		in_base->fEncryptProc = (TBlkCipherBaseCtxEncryptProc)TRC2_Encrypt;
		in_base->fDecryptProc = (TBlkCipherBaseCtxDecryptProc)TRC2_Decrypt;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_RC2 */

#ifdef SLIM_CONFIG_CRYPT_USE_DES
	case SLIM_CRYPT_BLK_ALGO_DES:
		in_base->fAlgo = SLIM_CRYPT_BLK_ALGO_DES;
		in_base->fSetKeyProc = (TBlkCipherBaseCtxSetKeyProc)TDES_SetKey;
		in_base->fEncryptProc = (TBlkCipherBaseCtxEncryptProc)TDES_Encrypt;
		in_base->fDecryptProc = (TBlkCipherBaseCtxDecryptProc)TDES_Decrypt;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_DES */

#ifdef SLIM_CONFIG_CRYPT_USE_2KEYDES3
	case SLIM_CRYPT_BLK_ALGO_2KEYDES3:
		in_base->fAlgo = SLIM_CRYPT_BLK_ALGO_2KEYDES3;
		in_base->fSetKeyProc = (TBlkCipherBaseCtxSetKeyProc)T2KeyDES3_SetKey;
		in_base->fEncryptProc = (TBlkCipherBaseCtxEncryptProc)T2KeyDES3_Encrypt;
		in_base->fDecryptProc = (TBlkCipherBaseCtxDecryptProc)T2KeyDES3_Decrypt;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_2KEYDES3 */

#ifdef SLIM_CONFIG_CRYPT_USE_DES3
	case SLIM_CRYPT_BLK_ALGO_DES3:
		in_base->fAlgo = SLIM_CRYPT_BLK_ALGO_DES3;
		in_base->fSetKeyProc = (TBlkCipherBaseCtxSetKeyProc)TDES3_SetKey;
		in_base->fEncryptProc = (TBlkCipherBaseCtxEncryptProc)TDES3_Encrypt;
		in_base->fDecryptProc = (TBlkCipherBaseCtxDecryptProc)TDES3_Decrypt;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_DES3 */

#ifdef SLIM_CONFIG_CRYPT_USE_AES
	case SLIM_CRYPT_BLK_ALGO_AES:
		in_base->fAlgo = SLIM_CRYPT_BLK_ALGO_AES;
		in_base->fSetKeyProc = (TBlkCipherBaseCtxSetKeyProc)TAES_SetKey;
		in_base->fEncryptProc = (TBlkCipherBaseCtxEncryptProc)TAES_Encrypt;
		in_base->fDecryptProc = (TBlkCipherBaseCtxDecryptProc)TAES_Decrypt;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_AES */

#ifdef SLIM_CONFIG_CRYPT_USE_CAMELLIA
	case SLIM_CRYPT_BLK_ALGO_CAMELLIA:
		in_base->fAlgo = SLIM_CRYPT_BLK_ALGO_CAMELLIA;
		in_base->fSetKeyProc = (TBlkCipherBaseCtxSetKeyProc)TCamellia_SetKey;
		in_base->fEncryptProc = (TBlkCipherBaseCtxEncryptProc)TCamellia_Encrypt;
		in_base->fDecryptProc = (TBlkCipherBaseCtxDecryptProc)TCamellia_Decrypt;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_CAMELLIA */

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	in_base->fBlkSize = in_info->fBlkSize;
	(in_base->fSetKeyProc)(&in_base->fCtx, in_info->fKey, in_info->fKeyLen);

	return slim_true;
}


static void
TBlkCipherBase_Finalize(TBlkCipherBase *base)
{
	slim_memset(&base->fCtx, 0, sizeof(TBlkCipherBaseCtx));
}


/*-----------------------------------
	Erectronic Codebook Mode (ECB)
 -----------------------------------*/
#ifdef SLIM_CONFIG_CRYPT_USE_ECB_MODE
slim_bool
TBlkCipherECB_Initialize(TBlkCipherECB *self, TSymCipherInfo *in_info)
{
	return TBlkCipherBase_Initialize(&self->fBase, in_info);
}


void
TBlkCipherECB_Encrypt(TBlkCipherECB *self, slim_byte *in_plain, slim_int in_len, slim_byte *out_cipher)
{
	slim_int i;
	slim_int blk_size;
	TBlkCipherBase *base;
	TBlkCipherBaseCtx *base_ctx;

	base = &self->fBase;
	base_ctx = &base->fCtx;
	blk_size = TBlkCipherBase_BlkSize(base);

	for (i = 0; i < in_len; i += blk_size)
		(*base->fEncryptProc)(base_ctx, &in_plain[i], &out_cipher[i]);
}


void
TBlkCipherECB_Decrypt(TBlkCipherECB *self, slim_byte *in_cipher, slim_int in_len, slim_byte *out_plain)
{
	slim_int i;
	slim_int blk_size;
	TBlkCipherBase *base;
	TBlkCipherBaseCtx *base_ctx;

	base = &self->fBase;
	base_ctx = &base->fCtx;
	blk_size = TBlkCipherBase_BlkSize(base);

	for (i = 0; i < in_len; i += blk_size)
		(*base->fDecryptProc)(base_ctx, &in_cipher[i], &out_plain[i]);
}


void
TBlkCipherECB_Finalize(TBlkCipherECB *self)
{
	TBlkCipherBase_Finalize(&self->fBase);
}

#endif /* SLIM_CONFIG_CRYPT_USE_ECB_MODE */


/*-------------------------------------
	Cipher Block Chaining Mode (CBC)
 -------------------------------------*/
#ifdef SLIM_CONFIG_CRYPT_USE_CBC_MODE

slim_bool
TBlkCipherCBC_Initialize(TBlkCipherCBC *self, TSymCipherInfo *in_info)
{
	if (!TBlkCipherBase_Initialize(&self->fBase, in_info))
		return slim_false;

	slim_memcpy(self->fIV, in_info->fIV, in_info->fBlkSize);
	slim_memcpy(self->fPrevCipherBlk, in_info->fIV, in_info->fBlkSize);
	return slim_true;
}


void
TBlkCipherCBC_Encrypt(TBlkCipherCBC *self, slim_byte *in_plain, slim_int in_len, slim_byte *out_cipher)
{
	slim_int i, len;
	slim_int blk_size;
	slim_byte *prev_cipher_blk;
	slim_byte xored_blk[SLIM_CRYPT_MAX_BLK_SIZE];

	TBlkCipherBase *base;
	TBlkCipherBaseCtx *base_ctx;

	base = &self->fBase;
	base_ctx = &base->fCtx;
	blk_size = TBlkCipherBase_BlkSize(base);
	prev_cipher_blk = self->fPrevCipherBlk;

	for (len = 0; len < in_len; len += blk_size) {
		for (i = 0; i < blk_size; ++i)
			xored_blk[i] = (slim_byte)(in_plain[i] ^ prev_cipher_blk[i]);
		(*base->fEncryptProc)(base_ctx, xored_blk, out_cipher);
		prev_cipher_blk = out_cipher;

		in_plain += blk_size;
		out_cipher += blk_size;
	}

	slim_memcpy(self->fPrevCipherBlk, prev_cipher_blk, blk_size);

	/* Ugh!: tmp buffer is not zeroized
		slim_memset(xored_blk, 0, SLIM_CRYPT_MAX_BLK_SIZE);
	*/
}


void
TBlkCipherCBC_Decrypt(TBlkCipherCBC *self, slim_byte *in_cipher, slim_int in_len, slim_byte *out_plain)
{
	slim_int i, len;
	slim_int blk_size;
	slim_byte *prev_cipher_blk;
	slim_byte save_src, xored_blk[SLIM_CRYPT_MAX_BLK_SIZE];

	TBlkCipherBase *base;
	TBlkCipherBaseCtx *base_ctx;

	base = &self->fBase;
	base_ctx = &base->fCtx;
	blk_size = TBlkCipherBase_BlkSize(base);
	prev_cipher_blk = self->fPrevCipherBlk;

	for (len = 0; len < in_len; len += blk_size) {
		(*base->fDecryptProc)(base_ctx, in_cipher, xored_blk);
		for (i = 0; i < blk_size; ++i) {
			save_src = in_cipher[i];
			out_plain[i] = (slim_byte)(xored_blk[i] ^ prev_cipher_blk[i]);
			self->fPrevCipherBlk[i] = save_src;
		}

		in_cipher += blk_size;
		out_plain += blk_size;
	}

	/* Ugh!: tmp buffer is not zeroized
		slim_memset(xored_blk, 0, SLIM_CRYPT_MAX_BLK_SIZE);
	*/
}


void
TBlkCipherCBC_Finalize(TBlkCipherCBC *self)
{
	slim_memset(self->fPrevCipherBlk, 0, SLIM_CRYPT_MAX_BLK_SIZE);
	slim_memset(self->fIV, 0, SLIM_CRYPT_MAX_BLK_SIZE);
	TBlkCipherBase_Finalize(&self->fBase);
}

#endif /* SLIM_CONFIG_CRYPT_USE_CBC_MODE */


/*-------------------------------
	Cipher-Feedback Mode (CFB)

	not implemented, yet...
 -------------------------------*/


/*-------------------------------
	Output-Feedback Mode (OFB)

	not implemented, yet...
 -------------------------------*/


/*-----------------------
	Block Cipher Class
 -----------------------*/
#ifdef SLIM_CONFIG_CRYPT_USE_BLK

slim_bool
TBlkCipher_Initialize(TBlkCipher *self, TSymCipherInfo *in_info)
{
	slim_int mode;

	mode = TSymCipherInfo_BlkMode(in_info);
	SLIM_ASSERT(mode >= SLIM_CRYPT_BLK_MODE_ECB);
	SLIM_ASSERT(mode < SLIM_CRYPT_BLK_MODES);

	switch (mode) {
#ifdef SLIM_CONFIG_CRYPT_USE_ECB_MODE
	case SLIM_CRYPT_BLK_MODE_ECB:
		self->fMode = SLIM_CRYPT_BLK_MODE_ECB;
		self->fCtxInitializeProc = 	(TBlkCipherCtxInitializeProc)TBlkCipherECB_Initialize;
		self->fCtxEncryptProc = (TBlkCipherCtxUpdateProc)TBlkCipherECB_Encrypt;
		self->fCtxDecryptProc = (TBlkCipherCtxUpdateProc)TBlkCipherECB_Decrypt;
		self->fCtxFinalizeProc = (TBlkCipherCtxFinalizeProc)TBlkCipherECB_Finalize;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_ECB_MODE */

#ifdef SLIM_CONFIG_CRYPT_USE_CBC_MODE
	case SLIM_CRYPT_BLK_MODE_CBC:
		self->fMode = SLIM_CRYPT_BLK_MODE_CBC;
		self->fCtxInitializeProc = (TBlkCipherCtxInitializeProc)TBlkCipherCBC_Initialize;
		self->fCtxEncryptProc = (TBlkCipherCtxUpdateProc)TBlkCipherCBC_Encrypt;
		self->fCtxDecryptProc = (TBlkCipherCtxUpdateProc)TBlkCipherCBC_Decrypt;
		self->fCtxFinalizeProc = (TBlkCipherCtxFinalizeProc)TBlkCipherCBC_Finalize;
		break;
#endif /* SLIM_CONFIG_CRYPT_USE_CBC_MODE */

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	self->fEncrypt = in_info->fEncrypt;
	self->fRemain = 0;
	return (*self->fCtxInitializeProc)(&self->fCtx, in_info);
}


slim_int
TBlkCipher_Update(TBlkCipher *self, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	slim_int blk_size;
	slim_int update_bytes = 0;

	blk_size = TBlkCipher_BlkSize(self);

	if (self->fRemain + in_len >= blk_size) {
		TBlkCipherCtxUpdateProc update_proc;
		slim_int blks_bytes;

		if (self->fEncrypt)
			update_proc = self->fCtxEncryptProc;
		else
			update_proc = self->fCtxDecryptProc;

		if (self->fRemain > 0) {
			slim_int space;

			space = blk_size - self->fRemain;
			slim_memcpy(&self->fRemainBuf[self->fRemain], in_buf, space);
			(*update_proc)(&self->fCtx, self->fRemainBuf, blk_size, out_buf);
			self->fRemain = 0;
			in_len -= space;
			in_buf += space;
			update_bytes += blk_size;
			out_buf += blk_size;
		}

		blks_bytes = SLIM_ROUNDDOWN(in_len, blk_size);
		if (blks_bytes > 0) {
			(*update_proc)(&self->fCtx, in_buf, blks_bytes, out_buf);
			in_len -= blks_bytes;
			in_buf += blks_bytes;
			update_bytes += blks_bytes;
		}
	}

	if (in_len > 0) {
		slim_memcpy(&self->fRemainBuf[self->fRemain], in_buf, in_len);
		self->fRemain += in_len;
	}

	return update_bytes;
}


void
TBlkCipher_Finalize(TBlkCipher *self)
{
	SLIM_ASSERT(self->fRemain == 0);
	(*self->fCtxFinalizeProc)(&self->fCtx);
}

#endif /* SLIM_CONFIG_CRYPT_USE_BLK */



/*===========================
	Symmectic Cipher Class
 ===========================*/
#ifdef SLIM_CONFIG_CRYPT_USE_SYM

/* if return slim_false,
   not supported a specified cypher algorithm */
slim_bool
TSymCipher_Initialize(TSymCipher *self, TSymCipherInfo *in_info)
{
#ifdef SLIM_CONFIG_CRYPT_USE_CUSTOM
	TSymCipherCtxProcTable *proc_table;

	proc_table = SymCipher_CustomCtxProcTable(in_info);
	if (proc_table != slim_nil) {
		self->fCtxInitializeProc = proc_table->fCtxInitializeProc;
		self->fCtxUpdateProc = proc_table->fCtxUpdateProc;
		self->fCtxFinalizeProc = proc_table->fCtxFinalizeProc;
		self->fIsStream = TSymCipherInfo_IsStream(in_info);
		return slim_true;
	}
#endif /* SLIM_CONFIG_CRYPT_USE_CUSTOM */

	if (TSymCipherInfo_IsStream(in_info)) {
		self->fCtxInitializeProc = (TSymCipherCtxInitializeProc)TStrmCipher_Initialize;
		self->fCtxUpdateProc = (TSymCipherCtxUpdateProc)TStrmCipher_Update;
		self->fCtxFinalizeProc = (TSymCipherCtxFinalizeProc)TStrmCipher_Finalize;
		self->fIsStream = slim_true;
	} else {
		self->fCtxInitializeProc = (TSymCipherCtxInitializeProc)TBlkCipher_Initialize;
		self->fCtxUpdateProc = (TSymCipherCtxUpdateProc)TBlkCipher_Update;
		self->fCtxFinalizeProc = (TSymCipherCtxFinalizeProc)TBlkCipher_Finalize;
		self->fIsStream = slim_false;
	}

	SLIM_ASSERT(self->fCtxInitializeProc != slim_nil);

	return (*self->fCtxInitializeProc)(&self->fCtx, in_info);
}


slim_int
TSymCipher_Update(TSymCipher *self, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	SLIM_ASSERT(self->fCtxUpdateProc != slim_nil);

	return (*self->fCtxUpdateProc)(&self->fCtx, in_buf, in_len, out_buf);
}


void
TSymCipher_Finalize(TSymCipher *self)
{
	SLIM_ASSERT(self->fCtxFinalizeProc != slim_nil);

	(*self->fCtxFinalizeProc)(&self->fCtx);
}

#endif /* SLIM_CONFIG_CRYPT_USE_SYM */
