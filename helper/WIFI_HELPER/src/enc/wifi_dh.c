#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include "wifi_dh.h"
#include "wifi_handler.h"

#ifdef WIFI_OPENSSL_SUPPORT
#include <openssl/opensslv.h>
#include <openssl/bn.h>
#endif

static const uint8_t dhG5Prime[192] = {
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xC9, 0x0F, 0xDA, 0xA2, 0x21, 0x68, 0xC2, 0x34,
	0xC4, 0xC6, 0x62, 0x8B, 0x80, 0xDC, 0x1C, 0xD1,
	0x29, 0x02, 0x4E, 0x08, 0x8A, 0x67, 0xCC, 0x74,
	0x02, 0x0B, 0xBE, 0xA6, 0x3B, 0x13, 0x9B, 0x22,
	0x51, 0x4A, 0x08, 0x79, 0x8E, 0x34, 0x04, 0xDD,
	0xEF, 0x95, 0x19, 0xB3, 0xCD, 0x3A, 0x43, 0x1B,
	0x30, 0x2B, 0x0A, 0x6D, 0xF2, 0x5F, 0x14, 0x37,
	0x4F, 0xE1, 0x35, 0x6D, 0x6D, 0x51, 0xC2, 0x45,
	0xE4, 0x85, 0xB5, 0x76, 0x62, 0x5E, 0x7E, 0xC6,
	0xF4, 0x4C, 0x42, 0xE9, 0xA6, 0x37, 0xED, 0x6B,
	0x0B, 0xFF, 0x5C, 0xB6, 0xF4, 0x06, 0xB7, 0xED,
	0xEE, 0x38, 0x6B, 0xFB, 0x5A, 0x89, 0x9F, 0xA5,
	0xAE, 0x9F, 0x24, 0x11, 0x7C, 0x4B, 0x1F, 0xE6,
	0x49, 0x28, 0x66, 0x51, 0xEC, 0xE4, 0x5B, 0x3D,
	0xC2, 0x00, 0x7C, 0xB8, 0xA1, 0x63, 0xBF, 0x05,
	0x98, 0xDA, 0x48, 0x36, 0x1C, 0x55, 0xD3, 0x9A,
	0x69, 0x16, 0x3F, 0xA8, 0xFD, 0x24, 0xCF, 0x5F,
	0x83, 0x65, 0x5D, 0x23, 0xDC, 0xA3, 0xAD, 0x96,
	0x1C, 0x62, 0xF3, 0x56, 0x20, 0x85, 0x52, 0xBB,
	0x9E, 0xD5, 0x29, 0x07, 0x70, 0x96, 0x96, 0x6D,
	0x67, 0x0C, 0x35, 0x4E, 0x4A, 0xBC, 0x98, 0x04,
	0xF1, 0x74, 0x6C, 0x08, 0xCA, 0x23, 0x73, 0x27,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};


static const uint8_t dhG5Generator[1] = {0x02};

/**
*   @brief This function generates the Private key, which has to be used in the function wifi_dh_generate_dh_key
*          to get the Diffie Hellman Key
*
*   @param[out] privateKey - Diffie Hellman Key will be stored in this variable. The caller has to allocate memory for this parameter
*   @return returns 0 on success, -1 on failure
*/
int wifi_dh_generate_private_key(WifiDHData *privateKey)
{
   return wifi_get_dev_urandom(privateKey->data, privateKey->length);
}



#ifndef WIFI_ENC_FN_STUBS
/**
*   @brief This function generates the Diffie Helman Key from the private key, generator and prime and stores in the out parameter dhKey.
*          This function uses the libcrypto (openssl) library to generate the dh key
*
*   @param[in] privateKey - The private key which we will be used as the power
*   @param[in] generator - The generator which will be used as the base
*   @param[in] prime    - the prime which will be used as the modulus
*   @param[out] dhKey   - The generated dh key will be stored in this parameter. The caller has to allocate memory for this before calling
*   @return returns 0 on success, -1 on failure
*/
#ifdef WIFI_OPENSSL_SUPPORT
int wifi_dh_generate_dh_key(int group, WifiDHData *privateKey,WifiDHData *generator,WifiDHData *dhKey)
{   
    int res;
    BN_CTX *bnCtx = NULL;
    BIGNUM *bnBase = NULL;
    BIGNUM *bnPower = NULL;
    BIGNUM *bnModulus = NULL;
    BIGNUM *bnDHKey = NULL;
    WifiDHData prime;
   
    do
    { 
        res = -1;
        if(group != 5)
            break;
        
        prime.data = (uint8_t *)dhG5Prime;
        prime.length = WIFI_WPS_DH_G5_LENGTH;
        
        /* get the big number context */
        bnCtx = BN_CTX_new();
        E_CND_BREAK((!bnCtx));

        bnBase = BN_bin2bn(generator->data,generator->length,NULL);
        E_CND_BREAK((!bnBase));

        bnPower = BN_bin2bn(privateKey->data,privateKey->length,NULL);
        E_CND_BREAK((!bnPower));

        bnModulus = BN_bin2bn(prime.data,prime.length,NULL);
        E_CND_BREAK((!bnModulus));

        bnDHKey = BN_new();
        E_CND_BREAK((!bnDHKey));

        res = BN_mod_exp(bnDHKey,bnBase,bnPower,bnModulus,bnCtx);
        E_CND_BREAK((res == -1));

        dhKey->length = BN_bn2bin(bnDHKey,dhKey->data);        
        res = 0;
        
    }while(0);


    if(bnCtx)
        BN_CTX_free(bnCtx);

    if(bnBase)
        BN_free(bnBase);

    if(bnPower)
        BN_free(bnPower);

    if(bnDHKey)
        BN_free(bnDHKey);
    
    return res;
    
}
#endif

#else /* WIFI_ENC_FN_STUBS */
int wifi_dh_generate_dh_key(int group, WifiDHData *privateKey,WifiDHData *generator,WifiDHData *dhKey)
{
	return -1;
}
#endif





