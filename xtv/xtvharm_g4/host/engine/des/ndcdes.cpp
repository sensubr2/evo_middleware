//////////////////////// C style DES for testing
#include "des.h"
#include <string.h>

/**************************************************************************/
/* File: ndcdes.c                                                         */
/* Desc: DES Utility Routines Source Code                                 */
/*------------------------------------------------------------------------*/
/* Date        Programmer       Description                               */
/* ----        ----------       -----------                               */
/*29-Dec-1994  Yaron Sella      Original Version                          */
/*31-Jan-1995  Yaron Sella      A more efficient version                  */
/*15-Feb-1999  Victor Halperin  Change in termination block processing    */
/**************************************************************************/

#define NUMBER_OF_ROUNDS  16
#define NUM_OF_SYMM_ROUNDS 7

/**************************************************************************/
/* DES_PermutateBlock                                                     */
/**************************************************************************/

void DES_PermutateBlock (const unsigned char in[], long num_of_in_bytes,
								 const unsigned char permutation[], long num_of_out_bytes,
								 long bits_per_out_byte, unsigned char out[])
{
	long i, j, k, byte_index, bit_index, collect, perm, bit ;
	unsigned char temp[8] ;

	memcpy (temp, in, num_of_in_bytes) ;

	for (i = k = 0 ; i < num_of_out_bytes ; i++)
	{
		collect = 0 ;
		for (j = bits_per_out_byte - 1 ; j >= 0 ; j--, k++)
		{
			/* Note : bit numbering convention within a byte :                */
			/* the MSbit is number 1, the LSbit is number <bits_per_out_byte> */

			perm = permutation[k] - 1 ;
			byte_index = perm >> 3 ;
			bit_index = 7 - (perm & 0x07) ;
			bit = (temp[byte_index] >> bit_index) & 1 ;
			collect |= bit << j ;
		}
		out[i] = (unsigned char) collect ;
	}

} /* DES_PermutateBlock */

/**************************************************************************/
/* DES_InitialPermutation                                                 */
/**************************************************************************/

void DES_InitialPermutation (unsigned char block[8])
{
	long i, j ;
	unsigned char temp[8], acc, cmask ;
	static const unsigned char cmasks[8] = {0x40, 0x10, 0x04, 0x01, 0x80, 0x20, 0x08, 0x02} ;
	static const unsigned char xor_mask[8] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80} ;

	for (i = 0 ; i < 8 ; i++)
	{
		cmask = cmasks[i] ;
		for (j = 7, acc = 0 ; j >= 0 ; j--)
			if ((block[j] & cmask) != 0) acc ^= xor_mask[j] ;
		temp[i] = acc ;
	}

	memcpy (block, temp, 8) ;

} /* DES_InitialPermutation */

/**************************************************************************/
/* DES_FinalPermutation                                                   */
/**************************************************************************/

void DES_FinalPermutation (unsigned char block[8])
{
	long i, j, k ;
	unsigned char temp[8], acc, cmask ;
	static const unsigned char cmasks[8] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80} ;
	static const unsigned char xor_mask[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01} ;

	for (i = 0 ; i < 8 ; i++)
	{
		cmask = cmasks[i] ;
		for (j = k = acc = 0 ; j < 4 ; j++)
		{
			if ((block[j+4] & cmask) != 0) acc ^= xor_mask[k] ;
			k += 1 ;
			if ((block[j] & cmask) != 0) acc ^= xor_mask[k] ;
			k += 1 ;
		}
		temp[i] = acc ;
	}

	memcpy (block, temp, 8) ;

} /* DES_FinalPermutation */

/**************************************************************************/
/* DES_Expand                                                             */
/**************************************************************************/

void DES_Expand (const unsigned char block[4], unsigned char expanded_block[8])
{
	expanded_block[0] = ((block[3] << 5) | (block[0] >> 3)) & 0x3f ;
	expanded_block[1] = ((block[0] << 1) | (block[1] >> 7)) & 0x3f ;
	expanded_block[2] = ((block[0] << 5) | (block[1] >> 3)) & 0x3f ;
	expanded_block[3] = ((block[1] << 1) | (block[2] >> 7)) & 0x3f ;
	expanded_block[4] = ((block[1] << 5) | (block[2] >> 3)) & 0x3f ;
	expanded_block[5] = ((block[2] << 1) | (block[3] >> 7)) & 0x3f ;
	expanded_block[6] = ((block[2] << 5) | (block[3] >> 3)) & 0x3f ;
	expanded_block[7] = ((block[3] << 1) | (block[0] >> 7)) & 0x3f ;
} /* DES_Expand */

/**************************************************************************/
/* DES_PermP                                                              */
/**************************************************************************/

void DES_PermP (unsigned char block[4])
{
	long i, j, k ;
	unsigned char temp[4], acc ;
	static const pos[32] = {1,0,2,2,3,1,3,2,0,1,2,3,0,2,3,1,
							0,0,2,1,3,3,0,1,2,1,3,0,2,1,0,3} ;
	static const unsigned char cmasks[32] = {0x01, 0x02, 0x10, 0x08, 0x08, 0x10, 0x10, 0x80,
										 0x80, 0x02, 0x02, 0x40, 0x08, 0x40, 0x02, 0x40,
										 0x40, 0x01, 0x01, 0x04, 0x01, 0x20, 0x20, 0x80,
										 0x20, 0x08, 0x04, 0x04, 0x04, 0x20, 0x10, 0x80} ;
	static const unsigned char xor_mask[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01} ;

   for (i = k = 0 ; i < 4 ; i++)
	{
		for (j = acc = 0 ; j < 8 ; j++, k++)
			if ((block[pos[k]] & cmasks[k]) != 0) acc ^= xor_mask[j] ;
		temp[i] = acc ;
	}

	memcpy (block, temp, 4) ;

} /* DES_PermP */

/**************************************************************************/
/* DES_f                                                                  */
/**************************************************************************/

void DES_f (const unsigned char block[4], const unsigned char keyi[8], unsigned char res[4])
{
	long i, i1, i2, j ;
	unsigned char temp[8] ;
	static const unsigned char odd_sbox[256] = {
/* sbox1	*/
 0xe0,0x00,0x40,0xf0,0xd0,0x70,0x10,0x40,0x20,0xe0,0xf0,0x20,0xb0,0xd0,0x80,0x10,
 0x30,0xa0,0xa0,0x60,0x60,0xc0,0xc0,0xb0,0x50,0x90,0x90,0x50,0x00,0x30,0x70,0x80,
 0x40,0xf0,0x10,0xc0,0xe0,0x80,0x80,0x20,0xd0,0x40,0x60,0x90,0x20,0x10,0xb0,0x70,
 0xf0,0x50,0xc0,0xb0,0x90,0x30,0x70,0xe0,0x30,0xa0,0xa0,0x00,0x50,0x60,0x00,0xd0,

/* sbox3*/
 0xa0,0xd0,0x00,0x70,0x90,0x00,0xe0,0x90,0x60,0x30,0x30,0x40,0xf0,0x60,0x50,0xa0,
 0x10,0x20,0xd0,0x80,0xc0,0x50,0x70,0xe0,0xb0,0xc0,0x40,0xb0,0x20,0xf0,0x80,0x10,
 0xd0,0x10,0x60,0xa0,0x40,0xd0,0x90,0x00,0x80,0x60,0xf0,0x90,0x30,0x80,0x00,0x70,
 0xb0,0x40,0x10,0xf0,0x20,0xe0,0xc0,0x30,0x50,0xb0,0xa0,0x50,0xe0,0x20,0x70,0xc0,

/* sbox5*/
 0x20,0xe0,0xc0,0xb0,0x40,0x20,0x10,0xc0,0x70,0x40,0xa0,0x70,0xb0,0xd0,0x60,0x10,
 0x80,0x50,0x50,0x00,0x30,0xf0,0xf0,0xa0,0xd0,0x30,0x00,0x90,0xe0,0x80,0x90,0x60,
 0x40,0xb0,0x20,0x80,0x10,0xc0,0xb0,0x70,0xa0,0x10,0xd0,0xe0,0x70,0x20,0x80,0xd0,
 0xf0,0x60,0x90,0xf0,0xc0,0x00,0x50,0x90,0x60,0xa0,0x30,0x40,0x00,0x50,0xe0,0x30,

/* sbox7*/
 0x40,0xd0,0xb0,0x00,0x20,0xb0,0xe0,0x70,0xf0,0x40,0x00,0x90,0x80,0x10,0xd0,0xa0,
 0x30,0xe0,0xc0,0x30,0x90,0x50,0x70,0xc0,0x50,0x20,0xa0,0xf0,0x60,0x80,0x10,0x60,
 0x10,0x60,0x40,0xb0,0xb0,0xd0,0xd0,0x80,0xc0,0x10,0x30,0x40,0x70,0xa0,0xe0,0x70,
 0xa0,0x90,0xf0,0x50,0x60,0x00,0x80,0xf0,0x00,0xe0,0x50,0x20,0x90,0x30,0x20,0xc0} ;

	static const unsigned char even_sbox[256] = {
/* sbox2*/
 0x0f,0x03,0x01,0x0d,0x08,0x04,0x0e,0x07,0x06,0x0f,0x0b,0x02,0x03,0x08,0x04,0x0e,
 0x09,0x0c,0x07,0x00,0x02,0x01,0x0d,0x0a,0x0c,0x06,0x00,0x09,0x05,0x0b,0x0a,0x05,
 0x00,0x0d,0x0e,0x08,0x07,0x0a,0x0b,0x01,0x0a,0x03,0x04,0x0f,0x0d,0x04,0x01,0x02,
 0x05,0x0b,0x08,0x06,0x0c,0x07,0x06,0x0c,0x09,0x00,0x03,0x05,0x02,0x0e,0x0f,0x09,

/* sbox4*/
 0x07,0x0d,0x0d,0x08,0x0e,0x0b,0x03,0x05,0x00,0x06,0x06,0x0f,0x09,0x00,0x0a,0x03,
 0x01,0x04,0x02,0x07,0x08,0x02,0x05,0x0c,0x0b,0x01,0x0c,0x0a,0x04,0x0e,0x0f,0x09,
 0x0a,0x03,0x06,0x0f,0x09,0x00,0x00,0x06,0x0c,0x0a,0x0b,0x01,0x07,0x0d,0x0d,0x08,
 0x0f,0x09,0x01,0x04,0x03,0x05,0x0e,0x0b,0x05,0x0c,0x02,0x07,0x08,0x02,0x04,0x0e,

/* sbox6*/
 0x0c,0x0a,0x01,0x0f,0x0a,0x04,0x0f,0x02,0x09,0x07,0x02,0x0c,0x06,0x09,0x08,0x05,
 0x00,0x06,0x0d,0x01,0x03,0x0d,0x04,0x0e,0x0e,0x00,0x07,0x0b,0x05,0x03,0x0b,0x08,
 0x09,0x04,0x0e,0x03,0x0f,0x02,0x05,0x0c,0x02,0x09,0x08,0x05,0x0c,0x0f,0x03,0x0a,
 0x07,0x0b,0x00,0x0e,0x04,0x01,0x0a,0x07,0x01,0x06,0x0d,0x00,0x0b,0x08,0x06,0x0d,

/* sbox8*/
 0x0d,0x01,0x02,0x0f,0x08,0x0d,0x04,0x08,0x06,0x0a,0x0f,0x03,0x0b,0x07,0x01,0x04,
 0x0a,0x0c,0x09,0x05,0x03,0x06,0x0e,0x0b,0x05,0x00,0x00,0x0e,0x0c,0x09,0x07,0x02,
 0x07,0x02,0x0b,0x01,0x04,0x0e,0x01,0x07,0x09,0x04,0x0c,0x0a,0x0e,0x08,0x02,0x0d,
 0x00,0x0f,0x06,0x0c,0x0a,0x09,0x0d,0x00,0x0f,0x03,0x03,0x05,0x05,0x06,0x08,0x0b} ;

	DES_Expand (block, temp) ;

	for (i = i1 = j = 0, i2 = 1 ; i < 4 ; i++, i1+=2, i2+=2, j+=64)
		res[i] = (odd_sbox[j + (unsigned char) (temp[i1] ^ keyi[i1])]) +
					even_sbox[j + (unsigned char) (temp[i2] ^ keyi[i2])] ;

	DES_PermP (res) ;

} /* DES_f */

/**************************************************************************/
/* DES_Encrypt - Simple 8 byte block encryption                           */
/**************************************************************************/

void DES_Encrypt (unsigned char block[8], const unsigned char key_table[144])
{
	long i, j, k ;
	unsigned char fres[4], temp ;

	DES_InitialPermutation (block) ;

	/* First (NUMBER_OF_ROUNDS - 2) rounds : */
	/* each loop contains 2 rounds           */

	for (i = k = 0 ; i < NUM_OF_SYMM_ROUNDS ; i++)
	{
		DES_f (&block[4], &key_table[k], fres) ;
		for (j = 0 ; j < 4 ; j++) block[j] ^= fres[j] ;
		k += 8 ;
		DES_f (block, &key_table[k], fres) ;
		for (j = 0 ; j < 4 ; j++) block[j+4] ^= fres[j] ;
		k += 8 ;
	}

	/* Final two rounds */

	DES_f (&block[4], &key_table[k], fres) ;
	for (j = 0 ; j < 4 ; j++) block[j] ^= fres[j] ;
	k += 8 ;
	DES_f (block, &key_table[k], fres) ;
	for (j = 0 ; j < 4 ; j++)
	{
		temp = block[j] ;
		block[j] = block[j+4] ^ fres[j] ;
		block[j+4] = temp ;
	}

	DES_FinalPermutation (block) ;

} /* DES_Encrypt */

/***************************************************************************/
/* DES_Decrypt - simple 8 byte block decryption                            */
/***************************************************************************/

void DES_Decrypt (unsigned char block[8], const unsigned char key_table[144])
{
	long i, j, k ;
	unsigned char fres[4], temp ;

	DES_InitialPermutation (block) ;

	/* First (NUMBER_OF_ROUNDS - 2) rounds : */
	/* each loop contains 2 rounds           */

	for (i = 0, k = (NUMBER_OF_ROUNDS-1)*8 ; i < NUM_OF_SYMM_ROUNDS ; i++)
	{
		DES_f (&block[4], &key_table[k], fres) ;
		for (j = 0 ; j < 4 ; j++) block[j] ^= fres[j] ;
		k -= 8 ;
		DES_f (block, &key_table[k], fres) ;
		for (j = 0 ; j < 4 ; j++) block[j+4] ^= fres[j] ;
		k -= 8 ;
	}

	/* Final two rounds */

	DES_f (&block[4], &key_table[k], fres) ;
	for (j = 0 ; j < 4 ; j++) block[j] ^= fres[j] ;
   k -= 8 ;
	DES_f (block, &key_table[k], fres) ;
   for (j = 0 ; j < 4 ; j++)
   {
		temp = block[j] ;
		block[j] = block[j+4] ^ fres[j] ;
		block[j+4] = temp ;
	}

	DES_FinalPermutation (block) ;

} /* DES_Decrypt */

/**RSUTIL_DES_Encrypt*******************************************************/
/** Include    : <ndcutil.h>                                              **/
/**                                                                       **/
/** Definition :                                                          **/
/**      void UTIL_DES_Encrypt (unsigned char block[8], const unsigned char keys_table[],     **/
/**                             bool multi)                              **/
/**                                                                       **/
/** Description:                                                          **/
/**      Encrypt an 8 byte block using the DES algorithm,                 **/
/**      optionally with multiple encipherment.                           **/
/**                                                                       **/
/** Parameters :                                                          **/
/**      IN OUT block - 8 byte block to encrypt                           **/
/**      IN keys_table - encryption table derived from the keys           **/
/**      IN multi - true if multi encryption is required                  **/
/**RE***********************************************************************/

void UTIL_DES_Encrypt (unsigned char block[8], const unsigned char keys_table[],
							  bool multi)
{
	DES_Encrypt (block, keys_table) ;
	if (multi)
	{
		DES_Decrypt (block, &keys_table[144]) ;
		DES_Encrypt (block, keys_table) ;
	}

} /* UTIL_DES_Encrypt */

/**RSUTIL_DES_Decrypt*******************************************************/
/** Include    : <ndcutil.h>                                              **/
/**                                                                       **/
/** Definition :                                                          **/
/**      void UTIL_DES_Decrypt (unsigned char block[8], const unsigned char keys_table[],     **/
/**                             bool multi)                              **/
/**                                                                       **/
/** Description:                                                          **/
/**      Encrypt an 8 byte block using the DES algorithm,                 **/
/**      optionally with multiple decipherment.                           **/
/**                                                                       **/
/** Parameters :                                                          **/
/**      IN OUT block - 8 byte block to decrypt                           **/
/**      IN keys_table - decryption table derived from the keys           **/
/**      IN multi - true if multi decryption is required                  **/
/**RE***********************************************************************/

void UTIL_DES_Decrypt (unsigned char block[8], const unsigned char keys_table[],
							  bool multi)
{
   DES_Decrypt (block, keys_table) ;
	if (multi)
   {
		DES_Encrypt (block, &keys_table[144]) ;
      DES_Decrypt (block, keys_table) ;
	}

} /* UTIL_DES_Decrypt */

/**************************************************************************/
/* DES_PC1                                                                */
/**************************************************************************/

void DES_PC1 (const unsigned char key[8], unsigned char reduced_key[7])
{
	static const unsigned char pc1tab [070] =
	  {071,061,051,041,031,021,011,001,
		072,062,052,042,032,022,012,002,
		073,063,053,043,033,023,013,003,
		074,064,054,044,
		077,067,057,047,037,027,017,007,
		076,066,056,046,036,026,016,006,
		075,065,055,045,035,025,015,005,
							 034,024,014,004};

	DES_PermutateBlock (key, 8, pc1tab, 7, 8, reduced_key) ;

} /* DES_PC1 */

/**************************************************************************/
/* DES_ShiftKey                                                           */
/**************************************************************************/

void DES_ShiftKey (unsigned char reduced_key[7], long round_index)
{
	static const unsigned char shift_left[16] = {1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};
	unsigned char i;

	for ( i = 0 ; i < shift_left[round_index] ; i++ )
	{
		unsigned char temp =                       (reduced_key[0] >> 3) & 0x10 ;
		reduced_key[0] = (reduced_key[0] << 1)   | (reduced_key[1] >> 7) ;
		reduced_key[1] = (reduced_key[1] << 1)   | (reduced_key[2] >> 7) ;
		reduced_key[2] = (reduced_key[2] << 1)   | (reduced_key[3] >> 7) ;
		reduced_key[3] = (reduced_key[3] & 0x0f) |((reduced_key[3] << 1) & 0xe0) | temp ;
		temp           = (reduced_key[3] >> 3) & 0x01 ;
		reduced_key[3] = (reduced_key[3] & 0xf0) |((reduced_key[3] << 1) & 0x0e) | (reduced_key[4] >> 7);
		reduced_key[4] = (reduced_key[4] << 1)   | (reduced_key[5] >> 7) ;
		reduced_key[5] = (reduced_key[5] << 1)   | (reduced_key[6] >> 7) ;
		reduced_key[6] = (reduced_key[6] << 1)   | temp ;
	}

} /* DES_ShiftKey */

/**************************************************************************/
/* DES_PC2                                                                */
/**************************************************************************/

void DES_PC2 (const unsigned char reduced_key[7], unsigned char res[8])
{
	static const unsigned char pc2tab [060] =
	  {016,021,013,030,001,005,
		003,034,017,006,025,012,
		027,023,014,004,032,010,
		020,007,033,024,015,002,
		051,064,037,045,057,067,
		036,050,063,055,041,060,
		054,061,047,070,042,065,
		056,052,062,044,035,040};

	DES_PermutateBlock (reduced_key, 7, pc2tab, 8, 6, res) ;

} /* DES_PC2 */

/**RSUTIL_DES_SetKey********************************************************/
/** Include    : <ndcutil.h>                                              **/
/**                                                                       **/
/** Definition :                                                          **/
/**      void UTIL_DES_SetKey (const unsigned char keys[], unsigned char keys_table[],        **/
/**                            bool multi)                               **/
/**                                                                       **/
/** Description:                                                          **/
/**      Set keys for DES encryption/decryption process.                  **/
/**                                                                       **/
/** Parameters :                                                          **/
/**      IN key - 8/16 bytes of 1/2 keys (effectively 7/14 bytes)         **/
/**      OUT keys_table - table derived from the keys                     **/
/**      IN multi - true if multi encryption/decryption is required       **/
/**RE***********************************************************************/

void UTIL_DES_SetKey (const unsigned char keys[], unsigned char keys_table[],
							 bool multi)
{
	long i ;
	unsigned char reduced_key[7] ;

	DES_PC1 (keys, reduced_key);

	for ( i = 0 ; i < NUMBER_OF_ROUNDS ; i++ )
	{
		DES_ShiftKey (reduced_key, i);
		DES_PC2 (reduced_key, keys_table + i*8);
	}

	if (multi)
	{
		DES_PC1 (&keys[8], reduced_key) ;

		for (i = 0 ; i < NUMBER_OF_ROUNDS ; i++)
		{
			DES_ShiftKey (reduced_key, i) ;
			DES_PC2 (reduced_key, &keys_table[144+i*8]) ;
		}
	}
} /* UTIL_DES_SetKey */


/**RSUTIL_DES_EncryptBlock *************************************************/
/** Include    : <ndcutil.h>                                              **/
/**                                                                       **/
/** Definition :                                                          **/
/**      void UTIL_DES_EncryptBlock (unsigned char block[], NUlong block_len,   **/
/**                                  const unsigned char keys_table[], bool multi,    **/
/**                                  bool chaining)                      **/
/**                                                                       **/
/** Description:                                                          **/
/**      Encrypt a block using the DES algorithm, optionally with         **/
/**      multiple encipherment, optionally with chaining.                 **/
/**                                                                       **/
/** Parameters :                                                          **/
/**      IN OUT block - block to encrypt                                  **/
/**      IN block_len - length of block to encrypt                        **/
/**      IN keys_table - encryption table derived from the keys           **/
/**      IN multi - true if multi encryption is required                  **/
/**      IN chaining - true if chaining is required                       **/
/**RE***********************************************************************/

void UTIL_DES_EncryptBlock (unsigned char block[], unsigned long block_len,
									 const unsigned char keys_table[], bool multi,
									 bool chaining)
{
	unsigned long i, j, k ;
	static const unsigned char fixed[8] = {0x15, 0x42, 0xa6, 0xfb, 0x09, 0x7c, 0x83, 0xed} ;
	unsigned char prev[8] ;

	if (block_len < 8) /* special treatment for small blocks */
	{
		memcpy (prev, fixed, 8) ;
		UTIL_DES_Encrypt (prev, keys_table, multi) ;
		for (i = 0 ; i < block_len ; i++) block[i] ^= prev[i] ;
	}
	else if (!chaining) /* without chaining */
	{
		/* Encrypt 8 byte chunks */

		for (i = 0 ; i <= block_len - 8 ; i+=8)
			UTIL_DES_Encrypt (&block[i], keys_table, multi) ;

		/* Encrypt last chunk (less than 8 bytes) */

		if (i < block_len)
		{
			memcpy (prev, fixed, 8) ;
			UTIL_DES_Encrypt (prev, keys_table, multi) ;
			for (j = i, k = 0 ; j < block_len ; j++, k++) block[j] ^= prev[k] ;
		}
   }
	else /* with chaining */
   {
      /* Encrypt 8 byte chunks - first chunk gets special treatment */

		for (i = 0 ; (i < block_len) && (i < 8) ; i++) block[i] ^= fixed[i] ;
		UTIL_DES_Encrypt (block, keys_table, multi) ;
		memcpy (prev, block, 8) ;
      for (i = 8 ; i <= block_len - 8 ; i+=8)
      {
			for (j = 0 ; j < 8 ; j++) block[i+j] ^= prev[j] ;
			UTIL_DES_Encrypt (&block[i], keys_table, multi) ;
			memcpy (prev, &block[i], 8) ;
		}

		/* Encrypt last chunk (less than 8 bytes) */

		if (i < block_len)
      {
//			for (j = 0 ; j < 8 ; j++) prev[j] ^= fixed[j];  non-standard?
			UTIL_DES_Encrypt (prev, keys_table, multi) ;
			for (j = i, k = 0 ; j < block_len ; j++, k++) block[j] ^= prev[k] ;
		}
	}

} /* UTIL_DES_EncryptBlock */

/**RSUTIL_DES_DecryptBlock**************************************************/
/** Include    : <ndcutil.h>                                              **/
/**                                                                       **/
/** Definition :                                                          **/
/**      unsigned long UTIL_DES_DecryptBlock (unsigned char block[], unsigned long block_len,**/
/**                                     const unsigned char keys_table[], bool multi, **/
/**                                     bool chaining)                   **/
/**                                                                       **/
/** Description:                                                          **/
/**      Decrypt a block using the DES algorithm, optionally with         **/
/**      multiple encipherment, optionally with chaining.                 **/
/**                                                                       **/
/** Parameters :                                                          **/
/**      IN OUT block - block to decrypt                                  **/
/**      IN block_len - length of block to decrypt                        **/
/**      IN keys_table - decryption table derived from the keys           **/
/**      IN multi - true if multi decryption is required                  **/
/**      IN chaining - true if chaining is required                       **/
/**RE***********************************************************************/

void UTIL_DES_DecryptBlock (unsigned char block[], unsigned long block_len,
									 const unsigned char keys_table[], bool multi,
									 bool chaining)
{
	unsigned long i, j, k ;
	static const unsigned char fixed[8] = {0x15, 0x42, 0xa6, 0xfb, 0x09, 0x7c, 0x83, 0xed} ;
	unsigned char prev[8], temp[8] ;

	if (block_len < 8) /* special treatment for small blocks */
	{
		memcpy (prev, fixed, 8) ;
		UTIL_DES_Encrypt (prev, keys_table, multi) ;
		for (i = 0 ; i < block_len ; i++) block[i] ^= prev[i] ;
	}
	else if (!chaining) /* without chaining */
	{
		/* Decrypt 8 byte chunks */

		for (i = 0 ; i <= block_len - 8 ; i+=8)
			UTIL_DES_Decrypt (&block[i], keys_table, multi) ;

		/* Decrypt last chunk (less than 8 bytes) */

		if (i < block_len)
		{
			memcpy (prev, fixed, 8) ;
			UTIL_DES_Encrypt (prev, keys_table, multi) ;
			for (j = i, k = 0 ; j < block_len ; j++, k++) block[j] ^= prev[k] ;
		}
	}
	else /* with chaining */
	{
		/* Decrypt 8 byte chunks - first chunk gets special treatment */

		memcpy (prev, block, 8) ;
		UTIL_DES_Decrypt (block, keys_table, multi) ;
		for (i = 0 ; (i < block_len) && (i < 8) ; i++) block[i] ^= fixed[i] ;
		for (i = 8 ; i <= block_len - 8 ; i+=8)
		{
			memcpy (temp, &block[i], 8) ;
			UTIL_DES_Decrypt (&block[i], keys_table, multi) ;
			for (j = 0 ; j < 8 ; j++) block[i+j] ^= prev[j] ;
			memcpy (prev, temp, 8) ;
		}

		/* Decrypt last chunk (less than 8 bytes) */

		if (i < block_len)
		{
//			for (j = 0 ; j < 8 ; j++) prev[j] ^= fixed[j];
			UTIL_DES_Encrypt (prev, keys_table, multi) ;
			for (j = i, k = 0 ; j < block_len ; j++, k++) block[j] ^= prev[k] ;
		}
	}

} /* UTIL_DES_DecryptBlock */



