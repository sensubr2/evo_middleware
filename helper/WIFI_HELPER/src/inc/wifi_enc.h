/**
*   @file wifi_enc.h
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*/

#ifndef _WIFI_ENC_H_
#define _WIFI_ENC_H_

#include <stdio.h>
#include <string.h>
#include <net/if.h>
#include "nds/xwifi.h"


#define WIFI_AES_BLOCK_SIZE 16

/**
*   The client of the WiFi Helper function should implement the below mentioned functions.
*   These functions are used by the WiFi Helper for the cryptographic operations.
*/


/**
*   @brief This function is used by the WiFi Helper to derive the PTK (Pairwise Transient Key) from the PSK, label and data.
*          This function should generate the PTK using the SHA1 based Pseudo Random Function - as described in IEEE 802.11 (Sec 8.5.1.1)
*
*   @param[in] key - key to be used for the SHA1
*   @param[in] keyLen - length of the key buffer
*   @param[in] label - label to be used for generating the PTK 
*   @param[in] data - data to be used for generating the PTK
*   @param[in] dataLen - length of the data parameter
*   @param[out] buf - out buffer in which the PTK should be stored by this function
*   @param[in] bufLen - length of the buf parameter
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_sha1_prf(const uint8_t *key, size_t keyLen, const char *label,
         const uint8_t *data, size_t dataLen, uint8_t *buf, size_t bufLen);





/**
*   @brief This function provides SHA 256 
*/
extern int wifi_sha_256(const uint8_t *data, size_t dataLen, uint8_t *mac);
/**
*   @brief This function is used by the WiFi Helper to generac HMAC using SHA1.
*          This function should generate the HMAC using SHA1 as specified in RFC 2104
*
*   @param[in] key - key to be used for SHA1
*   @param[in] keyLen - length of the key buffer
*   @param[in] data - data to be MACed
*   @param[in] dataLen - length of the data 
*   @param[out] mac - out parameter in which the MAC has to be stored by this function
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_hmac_sha1(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
           uint8_t *mac);



/**
*   @brief This function is used by the WiFi Helper to generac HMAC using SHA256.
*          This function should generate the HMAC using SHA256 as specified in RFC 2104
*
*   @param[in] key - key to be used for SHA1
*   @param[in] keyLen - length of the key buffer
*   @param[in] data - data to be MACed
*   @param[in] dataLen - length of the data 
*   @param[out] mac - out parameter in which the MAC has to be stored by this function
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_hmac_sha256(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
           uint8_t *mac);


/**
*   @brief This function is used by the WiFi Helper to generac HMAC using MD5.
*          This function should generate the HMAC using MD5 as specified in RFC 2104
*
*   @param[in] key - key to be used for MD5
*   @param[in] keyLen - length of the key buffer
*   @param[in] data - data to be MACed
*   @param[in] dataLen - length of the data 
*   @param[out] mac - out parameter in which the MAC has to be stored by this function
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_hmac_md5(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
          uint8_t *mac);


/**
*   @brief This function is used by the Wifi Helper to decrypt the data using the RC4 skip algorithm
*          This function should decrypt the data using the key specified using the RC4 Skip algorithm
*
*   @param[in] key - key to be used for decryption
*   @param[in] keyLen - length of the key buffer
*   @param[in] skip - starting bytes to be skipped
*   @param[out] data - out pointer in which the decrypted data should be stored by this function
*   @param[in] dataLen - length of the data parameter
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_rc4_skip(const uint8_t *key, size_t keylen, size_t skip,
         uint8_t *data, size_t dataLen);


/**
*   @brief This function is used by the WiFi Helper to unwrap the AES wrapped key
*          This function should provide AES Unwrap functionality as described in RFC 3394
*   @param[in] kek - Key to be used for unwrapping
*   @param[in] n - Length of the plaintext key in 64-bit units
*   @param[in] cipher - wrapped key to be unwrapped
*   @param[out] plain - unwrapped key has to be stored in this out pointer by this function
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_aes_unwrap(const uint8_t *kek, int n, const uint8_t *cipher, uint8_t *plain);



/**
*   @brief This function is used by the WiFi Helper to generate the Pre Shared Key (PSK) using the passphrase and the SSID
*          This function should provide the functionality of password based key derivation function as described in IEEE 80.11i in H.4.2 
*
*   @param[in] passphrase - passphrase to be used for generating PSK
*   @param[in[ ssid       - SSID to be used for generating PSK
*   @param[out] pskBuf -  out buffer in which the PSK to be stored by this function
*   @param[in] pskBufLen - length of the pskBuf parameter
*   @param[in] iterations - iterations to be used for generating PSK
*   @return this function should return -1 on failure, 0 on success
*/  
extern int wifi_pbkdf2(const char *passphrase, const char *ssid, uint8_t *pskBuf, size_t pskBufLen,int iterations);

/**
*   @brief This function is used by the WiFi Helper to decrypt using AES 128 CBC mode
*          This function should provide the functionality of decrypting the data which is encrypted using AES 128 CBC mode
*   
*   @param[in] key - Key to be used for decryption
*   @param[in] iv - Initialization vector
*   @param[in][out] data - Buffer in which encrypted data is stored. Decrypted data is placed in this same buffer
*   @param[in] dataLen - length of the data buffer
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_aes_128_cbc_decrypt(const uint8_t *key,const uint8_t *iv,uint8_t *data, size_t dataLen);


/**
*   @brief This function is used by the WiFi Helper to encrypt using AES 128 CBC mode
*          This function should provide the functionality of encrypting the data using AES 128 CBC mode
*   
*   @param[in] key - Key to be used for encryption
*   @param[in] iv - Initialization vector
*   @param[in][out] data - Buffer in which plain data is stored. Encrypted data is placed in this same buffer
*   @param[in] dataLen - length of the data buffer
*   @return this function should return -1 on failure, 0 on success
*/
extern int wifi_aes_128_cbc_encrypt(const uint8_t *key,const uint8_t *iv,uint8_t *data, size_t dataLen);


#endif
