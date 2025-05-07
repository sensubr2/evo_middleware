/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2008-2017.
//
//  File	:	sm_rsa.h
//	Purpose	:
//	History :
//				2011-06-03 created by Ray Leng.
//
---------------------------------------------------------------------------*/

#ifndef __SM_RSA_H
#define __SM_RSA_H

#ifdef  __cplusplus
extern "C" {
#endif

#define RSA_MAX_MODULUS_LEN		256
#define RSA_MAX_EXPONENT_LEN	256
#define MAX_RSA_MODULUS_BITS   2048
#define MAX_RSA_PRIME_BITS    ((MAX_RSA_MODULUS_BITS + 1) / 2) 

#define RSA_ERROR_BASE 0x00B00000

enum {
	RSA_ERROR_NULL_PARAM = RSA_ERROR_BASE,
	RSA_ERROR_RSA_MODE,
	RSA_ERROR_SHA_MODE,
	RSA_ERROR_RSA_BAD_INPUT,
	RSA_ERROR_RSA_PSS_PADDING,
	RSA_ERROR_RSA_PSS_SYN,
	RSA_ERROR_RSA_PSS_RECOVER,
	RSA_ERROR_RSA_PSS_COMP,
	RSA_ERROR_RSA_PKCS_COMP,
	RSA_ERROR_RSA_SIGNATURE_LENGTH,
	RSA_ERROR_RSA_MEMORY_LIMIT,
	RSA_ERROR_RSA_OAEP_EM,
	RSA_ERROR_MGF_LEN,
	RSA_ERROR_LENGTH,
	RSA_ERROR_SHA_OP,
	RSA_ERROR_DECODE,
	RSA_ERROR_OAEP_OPERATION_FAILED,
};

typedef enum
{
	RSA_ALG_PSS = 0ul,
	RSA_ALG_PKCS_V15,
}rsa_algorithm_t;     // RSA verify algorithm

typedef enum
{
	RSA_SHA_ALG_SHA1 = 0ul,
	RSA_SHA_ALG_SHA256,
}rsa_sha_algorithm_t; // SHA mode

typedef struct
{
	unsigned long m_dwModulusLen;	                  // modulus length in byte
	unsigned char m_arModulus[RSA_MAX_MODULUS_LEN];   // modules
	unsigned long m_dwExponentLen;	                  // exponent length in byte
	unsigned char m_arExponent[RSA_MAX_EXPONENT_LEN]; // exponent	
}rsa_key_t;	// rsa key

typedef struct
 {
    unsigned int bits;   /* If OAEP length in bits of prime */
    unsigned char modulus[RSA_MAX_MODULUS_LEN];          /* modulus */
    unsigned char publicExponent[RSA_MAX_MODULUS_LEN];   /* public exponent */
    unsigned char exponent[MAX_RSA_PRIME_BITS];          /* private exponent */
    unsigned char prime[2][RSA_MAX_MODULUS_LEN];         /* prime factors, prime[0] = p, prime[1] = q */
    unsigned char primeExponent[2][RSA_MAX_MODULUS_LEN]; /* exponents for CRT, primeExponent[0] = dp, primeExponent[1] = dq */
    unsigned char coefficient[RSA_MAX_MODULUS_LEN];      /* CRT coefficient */
} rsa_private_key_t;

//+++_s20120725,Jollen,add for encrypted message
typedef enum
{
    RSA_MSG_TYPE_CLR = 0ul,
    RSA_MSG_TYPE_ENCRYPTED,
}rsa_msg_t;
//+++_e20120725

typedef struct
{
    rsa_msg_t           m_msg_type;
	unsigned char       *m_pbData;          // message
	unsigned long       m_dwDataLen;        // message length
	unsigned char       *m_pbSignData;      // signature
	unsigned long       *m_pdwSignDataLen;  // signature length
	rsa_key_t           *m_pKey;		    // rsa key
	rsa_algorithm_t     m_rsaMode;          // RSA verify algorithm
	rsa_sha_algorithm_t m_shaMode;          // SHA mode
}rsa_t;

/****************************************************************************
//	Function:		SM_RSAInit
//	Description:	initialization of RSA driver
//	In Parameters:	none
//	Out Parameters:	none
//	Returns:		OK: success; others: failed
//	Note:       	This function should be called first to initialize
//					the RSA module
****************************************************************************/
unsigned long SM_RSAInit(void);

/****************************************************************************
//	Function:		SM_RSADecrypt
//	Description:	RSA decrypt
//	In Parameters:	i_encryptData, i_encryptDataLen, i_key
//	Out Parameters:	o_decryptData, o_decryptDataLen
//	Returns:		OK: success; others: failed
//	Note:           the decrypted data length returned is multiple of 4, may
//                  not be the exact length in byte
****************************************************************************/
int SM_RSADecrypt(unsigned char *o_decryptData, unsigned int *o_decryptDataLen,
                  unsigned char *i_encryptData, unsigned int i_encryptDataLen,
                  rsa_key_t *i_key);

/****************************************************************************
//	Function:		SM_RSAVerify
//	Description:	RSA verify
//	In Parameters:	i_rsaData
//	Out Parameters:	none
//	Returns:		OK: success; others: failed
//	Note:
****************************************************************************/
unsigned long SM_RSAVerify(rsa_t *io_rsaData);

//+++_s20130924,Jollen,add for RSAES-OAEP operation
typedef struct {
    rsa_private_key_t m_key;
    unsigned char *m_ibuf;   //input data buffer
    unsigned long  m_ilen;   //input data len
    unsigned char *m_obuf;   //output data buffer
    unsigned long *m_olen;   //output data len
}rsaes_oaep_t;

/****************************************************************************
//	Function:		SM_RSAES_OAEP_Decrypt
//	Description:	RSAES_OAEP Decrypt
//	In Parameters:	rsaes_oaep_t *i_rsa
//	Out Parameters:	none
//	Returns:		OK: success; others: failed
//	Note:           Input data and key is big endian, use SHA1 arithmetic.
****************************************************************************/
int SM_RSAES_OAEP_Decrypt(rsaes_oaep_t *i_rsa);
//+++_e20130924

#ifdef  __cplusplus
}
#endif

#endif // __SM_RSA_H
