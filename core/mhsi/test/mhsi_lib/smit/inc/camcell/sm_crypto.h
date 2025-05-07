/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_cypto.h
//	Purpose	:	arithmetic
//	History	:
//				2009-4-23 created by chufa jiang
//
---------------------------------------------------------------------------*/

#ifndef __SM_CRYPTO_H
#define __SM_CRYPTO_H


#ifdef  __cplusplus
extern "C" {
#endif


enum
{
	BLK_MODE_ECB	= 1,
	BLK_MODE_CBC	= 2,
	BLK_MODE_CTR,
}; // AES/DES/TDES Mode


#define OTP_TDES_ECB    BLK_MODE_ECB
#define OTP_TDES_CBC    BLK_MODE_CBC
#define OTP_TDES_CTR    BLK_MODE_CTR

typedef enum {
    OTP_KEY_NO_CARE = 0xFF,    /*key is already exist in register*/
	OTP_INPUT_KEY   = 0x00,		// user input key
	OTP_CSU_KEY     = 0x01,		// as well as CS Key
	OTP_LPP_KEY     = 0x02,		// for conax lpk
	OTP_SMM_KEY     = 0x03,		// smit master key
	OTP_SMM_IV      = 0x04		// smit master iv
}adesKey_t;

//+++_s20121114,Jollen
#define SM_AdesCfg          hal_ades_cfg
#define SM_AdesWriteData    hal_ades_write_data
#define SM_AdesStart        hal_ades_start
#define SM_AdesGetResult    hal_ades_get_result

#define SM_ShaReset         hal_sha_rst
#define SM_ShaProcess       hal_sha_process
#define SM_ShaGetDigest     hal_sha_get_digest
//+++_e20121114

unsigned long SM_AesEncrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
						   unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);
unsigned long SM_AesDecrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
							unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);

unsigned long SM_DesEncrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
						   unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);
unsigned long SM_DesDecrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
							unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);
unsigned long SM_TDesEncrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
							unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);
unsigned long SM_TDesDecrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
							 unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);
unsigned long SM_TDesStealingEncrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
										unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);
unsigned long SM_TDesStealingDecrypt(unsigned char i_bBlkMode, unsigned char* i_pbData, unsigned char* o_pbData, unsigned long i_dwDataLen,
									 unsigned char* i_pbKey, unsigned char* i_pbIV, adesKey_t i_bKeyType);

unsigned long SM_Sha1(unsigned char *i_pdata, unsigned long i_udatalen, unsigned char *o_pdata);

unsigned long SM_Sha256(unsigned char *i_pdata, unsigned long  i_udatalen, unsigned char *o_pdata);

unsigned long SM_OTPHmacSha1(unsigned char* i_pbData, unsigned long i_dwDataLen, unsigned char* o_pbData, unsigned long* o_pbDataLen,
                             unsigned char* i_pbKey, unsigned long i_dwKeyLen, adesKey_t i_bKeyType);

typedef struct
{
	unsigned char*		m_pbData;
	unsigned long		m_dwDataLen;
	unsigned char*		m_pbSignData;	// 签名时作为结果输出, 校验时作为输入。
	unsigned long*		m_dwSignLen;	// 注意: 此参数为指针类型。
	unsigned char*		m_pbKey;
	unsigned long		m_dwKeyLen;
	unsigned char		m_bRsaMode;
	unsigned char		m_bShaMode;
}RSA_t;

enum
{
	RSASSA_PKCS_V15 = 0x00,
	RSASSA_PSS      = 0x01,
	RSASSA_PKCS_V21 = 0x02
}; // RSA Mode
enum
{
	RSA_SHA_1  = 0x01,
	RSA_SHA_256 = 0x02
}; // SHA Mode

unsigned long SM_RSASignature(RSA_t* io_psRsaData);


typedef struct
{
	int s;              /*!<  integer sign      */
	int n;              /*!<  total # of limbs  */
	unsigned long *p;           /*!<  pointer to limbs  */
}mpi;
// RSA context structure
typedef struct
{
	int ver;                    /*!<  always 0          */
	int len;                    /*!<  size(N) in chars  */

	mpi N;                      /*!<  public modulus    */
	mpi E;                                                                                                                                                                                                                                                                                                                                                     /*!<  public exponent   */

	mpi D;                      /*!<  private exponent  */
	mpi P;                      /*!<  1st prime factor  */
	mpi Q;                      /*!<  2nd prime factor  */
	mpi DP;                     /*!<  D % (P - 1)       */
	mpi DQ;                     /*!<  D % (Q - 1)       */
	mpi QP;                     /*!<  1 / (Q % P)       */

	mpi RN;                     /*!<  cached R^2 mod N  */
	mpi RP;                     /*!<  cached R^2 mod P  */
	mpi RQ;                     /*!<  cached R^2 mod Q  */

	int padding;                /*!<  1.5 or OAEP/PSS   */
	int hash_id;                /*!<  hash identifier   */
	int (*f_rng)(void *);       /*!<  RNG function      */
	void *p_rng;                /*!<  RNG parameter     */
}rsa_context;

#ifdef  __cplusplus
extern "C" {
#endif

#endif // __SM_CRYPTO_H

