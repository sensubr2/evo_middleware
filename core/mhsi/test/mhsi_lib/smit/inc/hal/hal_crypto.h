/*******************************************************************************
* Copyright (C), 2003-2012, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_crypto.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-07-25
* Description:  SM1670 Crypto module HAL APIs header file
* History:
*               Jollen Wang  2011-07-25  v1.0 created
*******************************************************************************/

#ifndef __HAL_CRYPTO_H
#define __HAL_CRYPTO_H

//common module header file
#include "hal_errors.h"
#include "hal_types.h"

#ifdef  __cplusplus
extern "C" {
#endif

//crypto module error code difinition
typedef enum
{
    HAL_CRYPTO_ERROR_INVALID_ARGUMENT = HAL_CRYPTO_ERROR_BASE,
    HAL_CRYPTO_ERROR_NULL_POINTER,
    HAL_CRYPTO_ERROR_INVALID_CHANNEL_ID,
    HAL_CRYPTO_ERROR_INVALID_ALGRORITHM,
    HAL_CRYPTO_ERROR_INVALID_MODE,
    HAL_CRYPTO_ERROR_INVALID_OPERATION,
    HAL_CRYPTO_ERROR_INVALID_KEYTYPE,
    HAL_CRYPTO_ERROR_TIMEOUT,
    HAL_CRYPTO_ERROR_NO_RESOURCE,
}hal_crypto_err_t;

/*******************************************************************************
*               ADES module enum/structure definition & HAL APIs
*******************************************************************************/
#define HAL_ADES_SET_PARAM(n, mod, iv, key, idata, len, odata)  \
do{                                                             \
    (n).m_mod      = (mod);                                     \
    (n).m_iv       = (iv);                                      \
    (n).m_key      = (key);                                     \
    (n).m_data     = (idata);                                   \
    (n).m_data_len = (len);                                     \
    (n).m_obuf     = (odata);                                   \
}while(0)

//ADES channel definition
typedef enum
{
    HAL_ADES_CHN_COMMON = 0x0ul,
    HAL_ADES_CHN_SECURE_B,
    HAL_ADES_CHN_SECURE_C,
}hal_ades_chn_t;

typedef enum
{
    HAL_ADES_DATA_IV = 0x0ul,
    HAL_ADES_DATA_KEY,
    HAL_ADES_DATA_DI,
}hal_ades_data_t;

//ADES mode definition
typedef enum
{
    HAL_ADES_MOD_ECB = 0x0ul,
    HAL_ADES_MOD_CBC ,
    HAL_ADES_MOD_CTR,                //only for secure channel
}hal_ades_mod_t;

//ADES algorithm definition
typedef enum
{
    HAL_ADES_ALG_AES = 0x0ul,
    HAL_ADES_ALG_TDES,
    HAL_ADES_ALG_DES,
}hal_ades_alg_t;

//ADES key source select definition
typedef enum
{
    HAL_ADES_KEY_SOURCE_1 = 0x0ul,   //对于安全通道1,表示key来自KLB/CPU; 对于安全通道2,表示来自CPU;对于普通通道无效
    HAL_ADES_KEY_SOURCE_2,           //对于安全通道1,表示key来自CACHE; 对于安全通道2,表示来自M2M;对于普通通道无效
}hal_ades_keysel_t;

//ADES function definition
typedef enum
{
    HAL_ADES_ENCRYPT = 0x0ul,
    HAL_ADES_DECRYPT,
}hal_ades_op_t;

//+++_s20120814,Jollen,Add for NDS M2M mode
typedef enum
{
    HAL_ADES_LEN_NOCARE = 0ul,
    HAL_ADES_LEN_INTEGER_MULTIPLE,   //M2M模式下输入数据为整倍数
    HAL_ADES_LEN_RESIDUE,            //M2M模式下输入数据不是整倍数
}hal_ades_len_type_t;

typedef struct
{
    hal_ades_chn_t m_chn; 
    hal_ades_alg_t m_alg; 
    hal_ades_mod_t m_mod; 
    hal_ades_op_t m_op; 
    hal_ades_keysel_t m_keysel;
    hal_ades_len_type_t m_len_type;
}hal_ades_profile_t;
//+++_e20120814

//ADES Key Type
typedef enum
{
    HAL_ADES_KEY_NO_CARE = 0x0ul,
    HAL_ADES_KEY_INPUT,             //user input key, used in common channel
    HAL_ADES_KEY_SSUK,              //SSU key to secure channel B,for hmac
}hal_ades_key_t;

typedef enum
{
    HAL_ADES_LITTLE_ENDIAN = 0x0ul,
    HAL_ADES_BIG_ENDIAN,
}hal_ades_endian_t;

typedef struct
{
    hal_ades_chn_t      m_chn;      //ades channel, inner use
    hal_ades_alg_t      m_alg;      //ades algorithm, inner use
    hal_ades_op_t       m_op;       //ades operating, inner use
    hal_ades_key_t      m_key_type; //ades key type
    hal_ades_keysel_t   m_key_sel;  //ades key sel
    hal_ades_mod_t      m_mod;      //ades mode
    hal_ades_endian_t   m_endian;
    unsigned char       *m_iv;
    unsigned char       *m_key;
    unsigned char       *m_data;
    unsigned long       m_data_len;
    unsigned char       *m_obuf;
}hal_ades_cfg_t;

int hal_ades_cfg(hal_ades_profile_t *i_profile);
int hal_ades_write_data(hal_ades_chn_t i_chn, hal_ades_data_t i_type, 
                        hal_ades_endian_t i_endian, unsigned char *i_data);
int hal_ades_start(hal_ades_chn_t i_chn);
int hal_ades_get_result(hal_ades_chn_t i_chn, hal_ades_endian_t i_endian, 
                        unsigned char *o_data, unsigned long *o_len);
int hal_ades_process(hal_ades_cfg_t *i_cfg);

int hal_aes_encrypt(hal_ades_mod_t i_mod,
                    unsigned char *i_iv, unsigned char *i_key,
                    unsigned char *i_data, unsigned long i_data_len,
                    unsigned char *o_data);
int hal_aes_decrypt(hal_ades_mod_t i_mod,
                    unsigned char *i_iv, unsigned char *i_key,
                    unsigned char *i_data, unsigned long i_data_len,
                    unsigned char *o_data);
int hal_des_encrypt(hal_ades_mod_t i_mod,
                    unsigned char *i_iv, unsigned char *i_key,
                    unsigned char *i_data, unsigned long i_data_len,
                    unsigned char *o_data);
int hal_des_decrypt(hal_ades_mod_t i_mod,
                    unsigned char *i_iv, unsigned char *i_key,
                    unsigned char *i_data, unsigned long i_data_len,
                    unsigned char *o_data);
int hal_tdes_encrypt(hal_ades_mod_t i_mod,
                     unsigned char *i_iv, unsigned char *i_key,
                     unsigned char *i_data, unsigned long i_data_len,
                     unsigned char *o_data);
int hal_tdes_decrypt(hal_ades_mod_t i_mod,
                     unsigned char *i_iv, unsigned char *i_key,
                     unsigned char *i_data, unsigned long i_data_len,
                     unsigned char *o_data);

int hal_tdes_stealing_encrypt(hal_ades_mod_t i_mod,
                              unsigned char *i_iv, unsigned char *i_key,
                              unsigned char *i_data, unsigned long i_data_len,
                              unsigned char *o_data);

int hal_tdes_stealing_decrypt(hal_ades_mod_t i_mod,
                              unsigned char *i_iv, unsigned char *i_key,
                              unsigned char *i_data, unsigned long i_data_len,
                              unsigned char *o_data);


/*******************************************************************************
*               SHA module enum/structure definition & HAL APIs
*******************************************************************************/
//SHA channel definition
typedef enum
{
	HAL_SHA_CHN_0 = 0ul,
	HAL_SHA_CHN_1,
	HAL_SHA_CHN_2, //????zlb
}hal_sha_chn_t;

//SHA algorith definition
typedef enum
{
	HAL_SHA_ALG_SHA1 = 0ul,
	HAL_SHA_ALG_SHA256,
}hal_sha_alg_t;

//SHA data input/output endian mode definition
typedef enum
{
    HAL_SHA_LITTLE_ENDIAN = 0ul,
    HAL_SHA_BIG_ENDIAN,
}hal_sha_endian_t;

typedef enum
{
    HAL_SHA_MSG_TYPE_CLR,
    HAL_SHA_MSG_TYPE_SSUK_ENCRYPTED,
}hal_sha_msg_t;

int hal_sha_rst(hal_sha_chn_t i_chn, hal_sha_alg_t i_alg, hal_sha_endian_t i_mod);
int hal_sha_process(hal_sha_chn_t i_chn, hal_sha_msg_t i_msg_type, unsigned char *i_msg, unsigned long i_len, bool_t i_last);
int hal_sha_get_digest(hal_sha_chn_t i_chn, unsigned char *o_digest);

int hal_sha1(unsigned char *i_msg, unsigned long i_len, unsigned char *o_digest);
int hal_sha256(unsigned char *i_msg, unsigned long i_len, unsigned char *o_digest);

//+++_s20120725,Jollen
int hal_sha1_ex(hal_sha_msg_t i_msg_type, unsigned char *i_msg, unsigned long i_len, 
                unsigned char *o_digest);
int hal_sha256_ex(hal_sha_msg_t i_msg_type, unsigned char *i_msg, unsigned long i_len, 
                  unsigned char *o_digest);
//+++_e20120725

int hal_hmac_sha1(unsigned char *i_msg, unsigned long i_msg_len, unsigned char *i_key, 
                  unsigned long i_key_len, unsigned char *o_digest);
int hal_hmac_sha1_ssuk(unsigned char *i_msg, unsigned long i_msg_len, unsigned char *o_digest);


/*******************************************************************************
*               RSA module enum/structure definition & HAL APIs
*******************************************************************************/
/*
#define RSA_MAX_MODULUS_LEN     256
#define RSA_MAX_EXPONENT_LEN    256

//RSA key type definition
typedef struct
{
    unsigned long m_modulus_len;                      // modulus length in byte
    unsigned char m_modulus[RSA_MAX_MODULUS_LEN];     // modules
    unsigned long m_exponent_len;                     // exponent length in byte
    unsigned char m_exponent[RSA_MAX_EXPONENT_LEN];   // exponent
}rsa_key_t;
*/

//RSA data type definition
typedef struct rsa_data
{
    unsigned long *m_buf;          //data buffer pointer
    unsigned long m_len;           //data length, unit:word
}rsa_data_t;

//APIs for RSA module
int hal_rsa_modexp(rsa_data_t *i_m, rsa_data_t *i_e, rsa_data_t *i_n, rsa_data_t *i_r,
                   rsa_data_t *o_c);

int hal_rsa_modmul(rsa_data_t *i_x, rsa_data_t *i_y, rsa_data_t *i_n, rsa_data_t *i_r,
                   rsa_data_t *o_c);

int hal_rsa_montgomery(rsa_data_t *i_x, rsa_data_t *i_y, rsa_data_t *i_n,
                       rsa_data_t *o_c);


/*******************************************************************************
*               RNG module enum/structure definition & HAL APIs
*******************************************************************************/
typedef enum
{
    HAL_RNG_MOD_PRNG = 0ul,
    HAL_RNG_MOD_TRNG,
}hal_rng_mod_t;

int hal_rng_generate(hal_rng_mod_t i_mod, unsigned long i_len, unsigned char *o_buf);


#ifdef  __cplusplus
}
#endif

#endif // __HAL_CRYPTO_H

