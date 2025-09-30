#include "wifi_enc.h"
#include "wifi_handler.h"
#include <errno.h>


#ifndef WIFI_ENC_FN_STUBS
#ifdef WIFI_OPENSSL_SUPPORT

#include <openssl/opensslv.h>
#include <openssl/bn.h>
#include <openssl/err.h>
#include <openssl/des.h>
#include <openssl/aes.h>
#include <openssl/bn.h>
#include <openssl/evp.h>


#define IPAD_XOR_BYTE 0x36
#define OPAD_XOR_BYTE 0x5C


#define HASH_METHOD_MD5         1
#define HASH_METHOD_SHA1        2
#define HASH_METHOD_SHA256      3


#define MAC_LENGTH_SHA256   32
#define MAC_LENGTH_SHA1     20
#define MAC_LENGTH_MD5      16

extern int wifi_hmac(const uint8_t *key, size_t keyLen,int noOfDataElememts, const uint8_t *data[], size_t *dataLen,
          uint8_t *mac,int hashMethod);



static int openssl_hash(int hashMethod,int noOfDataElements, const uint8_t *data[],const size_t *dataLen,uint8_t *mac)
{
    EVP_MD_CTX ctx;
    const EVP_MD *md;
    int res;   
    int i;
        
    EVP_MD_CTX_init(&ctx);

    if(hashMethod == HASH_METHOD_MD5)
        md = EVP_md5();
    else if(hashMethod == HASH_METHOD_SHA1)
        md = EVP_sha1();
    else if(hashMethod == HASH_METHOD_SHA256)
        md = EVP_sha256();
    else
        return -1;

    
    do
    {
        res = EVP_DigestInit_ex(&ctx,md,NULL);
        E_CND_BREAK(!res);

        for(i = 0; i < noOfDataElements; i++)
        {
            res = EVP_DigestUpdate(&ctx,data[i],dataLen[i]);
            E_CND_BREAK(!res);
        }

        E_CND_BREAK(!res);

        res = EVP_DigestFinal(&ctx,mac,(uint32_t *)&i);
        E_CND_BREAK(!res);

        res = 1;
    }while(0);

    
    if(res)
        res = 0;
    else 
        res = -1;

    return res;
}
/**
*   @brief SHA1 based Pseudo Random Function - as described in IEEE 802.11 (Sec 8.5.1.1)
*
*/
int wifi_sha1_prf(const uint8_t *key, size_t keyLen, const char *label,
         const uint8_t *data, size_t dataLen, uint8_t *buf, size_t bufLen)
{
    int iterations;
    uint8_t *bufptr;
    uint8_t counter;
    const uint8_t *sha1Buf[3];
    size_t      sha1BufLength[3];
    uint8_t  hash[MAC_LENGTH_SHA1];
    size_t iterationLen;
    int labelLength;
   
    /*
        sha1Buf[0] should point to label
        sha1Buf[1] should point to data
        sha1Buf[2] should point to iteration counter. 

        sha1BufLength should contain the corresponding lengths
    */

    labelLength = strlen(label) + 1;
    sha1Buf[0] = (uint8_t *)label;
    sha1BufLength[0] = labelLength;

    sha1Buf[1] = data;
    sha1BufLength[1] = dataLen;

    sha1Buf[2] = &counter;
    sha1BufLength[2] = 1;
    
    counter = 0;

    /*
        PRF(K, A, B, Len)
            for i <- 0 to (Len+159)/160 do
            R <- R || H-SHA-1(K, A, B, i)
        return L(R, 0, Len)
    */
    
    iterations = ((bufLen * 8) + 159) / 160;
    
    bufptr = buf;
    for(counter = 0; counter < iterations; counter++)
    {
        iterationLen = bufLen - (counter * MAC_LENGTH_SHA1);
	
        if(iterationLen >= MAC_LENGTH_SHA1)
        {
	    if(wifi_hmac(key,keyLen,3, sha1Buf, sha1BufLength,bufptr,HASH_METHOD_SHA1))
                return -1;
	
            bufptr += MAC_LENGTH_SHA1;
        }
        else
        {
	
            if(wifi_hmac(key,keyLen,3, sha1Buf, sha1BufLength,hash,HASH_METHOD_SHA1))
                return -1;
	        memcpy(bufptr,hash,iterationLen);
            bufptr += iterationLen;
        }
    }


    return 0;
    
}

int wifi_hmac_sha1(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,uint8_t *mac)
{
    return wifi_hmac(key,keyLen,1,&data,&dataLen,mac,HASH_METHOD_SHA1);
}


int wifi_hmac_md5(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
          uint8_t *mac)
{
    return wifi_hmac(key,keyLen,1,&data,&dataLen,mac,HASH_METHOD_MD5);
}

/**
*   @brief Calculates hmac using md5 or sha1 - based on RFC 2104
*/
int wifi_hmac(const uint8_t *key, size_t keyLen,int noOfDataElememts, const uint8_t *data[], size_t *dataLen,
          uint8_t *mac,int hashMethod)
{
    uint8_t k_ipad[65];    /* inner padding - * key XORd with ipad                                      */
    uint8_t k_opad[65];    /* outer padding - * key XORd with opad */
    uint8_t tk[MAC_LENGTH_SHA1]; 
    size_t macLength;
    const uint8_t *macBuf[10];
    size_t   macBufLen[10];
    int i;
    int res;

    
    if(noOfDataElememts > 9)
        return -1;
    
    if(hashMethod == HASH_METHOD_MD5)            
        macLength = MAC_LENGTH_MD5;
    else if(hashMethod == HASH_METHOD_SHA1)
        macLength = MAC_LENGTH_SHA1;
    else if(hashMethod == HASH_METHOD_SHA256)
        macLength = MAC_LENGTH_SHA256;
    else
        return -1;
    
    /* if key is longer than 64 bytes reset it to key=MD5(key) */
    if (keyLen > 64) 
    {
        openssl_hash(hashMethod, 1, &key, &keyLen, tk);
        key = tk;

        keyLen = macLength;
    }
        
    /*
         * the HMAC_MD5 transform looks like:
         *
         * MD5(K XOR opad, MD5(K XOR ipad, text))
         *
         * where K is an n byte key
         * ipad is the byte 0x36 repeated 64 times
         * opad is the byte 0x5c repeated 64 times
         * and text is the data being protected
    */

     /* start out by storing key in pads */
    memset(k_ipad,0,sizeof(k_ipad));
    memset(k_opad,0,sizeof(k_opad));
    
    memcpy(k_ipad,key,keyLen);
    memcpy(k_opad,key,keyLen);

    /* XOR key with ipad and opad values */
    for(i = 0; i < 64; i++)
    {
        k_ipad[i] ^= IPAD_XOR_BYTE;
        k_opad[i] ^= OPAD_XOR_BYTE;
    }

   
    
    macBuf[0] = (uint8_t *)k_ipad;
    macBufLen[0] = 64;

    for(i = 1; i <= noOfDataElememts; i++)
    {
        macBuf[i] = data[i - 1];
        macBufLen[i] = dataLen[i - 1];
    }

    do
    {
        res = -1;
        /* perform inner MD5/SHA1/SHA256 */
        if(openssl_hash(hashMethod, noOfDataElememts + 1, macBuf,macBufLen,mac))
            break;

        /* perform outer MD5/SHA1 */
        macBuf[0] = k_opad;
        macBufLen[0] = 64;

        macBuf[1] = mac;
        macBufLen[1] = macLength;

        if(openssl_hash(hashMethod, 2, macBuf,macBufLen,mac))
            break;

        res = 0;
    }while(0);

   
    return res;       
}


int wifi_rc4_skip(const uint8_t *key, size_t keylen, size_t skip,uint8_t *data, size_t dataLen)
{
    int ret;
    EVP_CIPHER_CTX cipherCtx;
    uint8_t skipBuffer[16];
    int outl;
    int length;
    WIFIH_ENTER();

#ifdef OPENSSL_NO_RC4
     return -1;
#else
      
    do
    {
        ret = -1;
        
        EVP_CIPHER_CTX_init(&cipherCtx);
        ret = EVP_CIPHER_CTX_set_padding(&cipherCtx,0);
        E_CND_BREAK((!ret));

        ret = EVP_CipherInit_ex(&cipherCtx,EVP_rc4(),NULL,NULL,NULL,1);
        E_CND_BREAK((!ret));

        ret = EVP_CIPHER_CTX_set_key_length(&cipherCtx, keylen);
        E_CND_BREAK((!ret));

        ret = EVP_CipherInit_ex(&cipherCtx,NULL,NULL,key,NULL,1);
        E_CND_BREAK((!ret));

        length = skip;
        for(; skip >= sizeof(skipBuffer); skip -= length)
        {
            length = skip > sizeof(skipBuffer) ? sizeof(skipBuffer) : skip;

            ret = EVP_CipherUpdate(&cipherCtx,skipBuffer,&outl,skipBuffer,length);
            E_CND_BREAK((!ret));            
        }

        if(ret)
        {
            EVP_CipherUpdate(&cipherCtx,data,&outl,data,dataLen);
            ret = 1;
        }
        
    }while(0);

    if(ret == 1)
    {
        ret = 0;
    }
    else
    {
        ret = -1;
    }

    EVP_CIPHER_CTX_cleanup(&cipherCtx);
    WIFIH_EXIT(ret);
    return ret;
#endif /* OPENSSL_NO_RC4 */
}


/**
*
    @brief AES Unwrap function as described in RFC 3394

    
    The inputs to the unwrap process are the KEK and (n+1) 64-bit blocks
   of ciphertext consisting of previously wrapped key.  It returns n
   blocks of plaintext consisting of the n 64-bit blocks of the
   decrypted key data

   Inputs:  Ciphertext, (n+1) 64-bit values {C0, C1, ..., Cn}, and
           Key, K (the KEK).
   Outputs: Plaintext, n 64-bit values {P1, P2, ..., Pn}.

  
*/
int wifi_aes_unwrap(const uint8_t *kek, int n, const uint8_t *cipher, uint8_t *plain)
{
    uint8_t A[8];
    uint8_t B[16];
    uint8_t *R;
    int i;
    int j;
    AES_KEY *ak = NULL;
    int res;
       /*
        Initialise the variables
    */

    /* A = C[0] */
    memcpy(A,cipher,8);
    R = plain;
    memcpy(R,cipher + 8, 8 * n);

    do
    {
        res = -1;
        ak = malloc(sizeof(*ak));

        if(!ak)
            break;

        if(AES_set_decrypt_key(kek, 128, ak) < 0)
        {	    
            break;
        }

        /* 2) Compute intermediate values.
         *   For j = 5 to 0
         *     For i = n to 1
         *         B = AES-1(K, (A ^ t) | R[i]) where t = n*j+i
         *         A = MSB(64, B)
         *         R[i] = LSB(64, B)
         */

        for(j = 5; j >= 0; j--)
        {
            R = plain + (n - 1) * 8;
            for(i = n; i >= 1; i--)
            {
                memcpy(B,A,8);
                B[7] ^= n * j + i;

                memcpy(B + 8, R, 8);
                AES_decrypt(B,B,ak);

                memcpy(A,B,8);
                memcpy(R, B + 8, 8);
                R -= 8;
            }

        }


        res = 0;
        /* verify that the IV matches with the expected value.*/
        for(i = 0; i < 8; i++)
        {
            if(A[i] != 0xA6)
            {
        		WIFIH_INFO(("\nIV did not match, res = -1\n"));

                res = -1;
                break;
            }
        }

    }while(0);

    if(ak)
        free(ak);
   
    return res;
    
}

/**
*   @brief This function derives the PSK from the passphrase. This function is implemented 
*           as per the reference code given in IEEE 80.11i in H.4.2 (page 1129)
*/
static int wifi_pbkdf_F(const char *password, const uint8_t *ssid, int ssidLength, int iterations, int count, uint8_t *output)
{
    uint8_t digest[36];
    uint8_t digest1[MAC_LENGTH_SHA1];
    int res;
    int i;
    int j;
    

    
    /* U1 = PRF(P, S || int(i)) */
    memcpy(digest,ssid,ssidLength);

    digest[ssidLength] = (uint8_t) ((count >> 24) & 0xFF);
    digest[ssidLength + 1] = (uint8_t) ((count >> 16) & 0xFF);
    digest[ssidLength + 2] = (uint8_t) ((count >> 8) & 0xFF);
    digest[ssidLength + 3] = (uint8_t) ((count) & 0xFF);

    if(wifi_hmac_sha1((const uint8_t *)password,strlen(password),digest,ssidLength + 4, digest1))
    {
        WIFIH_INFO(("wifi_hmac_sha1 Failed!!"));

        return -1;
    }

    memcpy(output,digest1,MAC_LENGTH_SHA1);

    for(i = 1; i < iterations; i++)
    {
        /* Un = PRF(P, Un-1) */
        res = wifi_hmac_sha1((const uint8_t *)password,strlen(password),digest1,MAC_LENGTH_SHA1,digest);

        if(res)
        {
            WIFIH_INFO(("wifi_hmac_sha1 Failed res[%d]!!",res));
            return -1;
        }

        memcpy(digest1,digest,MAC_LENGTH_SHA1);
        for(j = 0; j < MAC_LENGTH_SHA1; j++)
            output[j] ^= digest[j];
        
    }

    return 0;
}

/**
*   @brief This function derives the PSK from the passphrase and the SSID 
*/
int wifi_pbkdf2(const char *passphrase, const char *ssid, uint8_t *pskBuf, size_t pskBufLen,int rounds)
{
    int iterations;
    int i;
    int iterationLen;
    uint8_t tempOutput[MAC_LENGTH_SHA1];
    iterations = pskBufLen / MAC_LENGTH_SHA1;


    if(pskBufLen % MAC_LENGTH_SHA1)
    {
        iterations++;
    }

    
    for(i = 0; i < iterations; i++)
    {
        iterationLen = pskBufLen - (i * MAC_LENGTH_SHA1);
        if(wifi_pbkdf_F(passphrase,(uint8_t *)ssid,strlen((char *)ssid),rounds,i + 1,tempOutput))
        {
            WIFIH_INFO(("wifi_pbkdf_F Failed iterationLen[%d]!!",iterationLen));
            return -1;
        }
        memcpy((pskBuf + (i * MAC_LENGTH_SHA1)),tempOutput,(iterationLen >= MAC_LENGTH_SHA1) ? MAC_LENGTH_SHA1 : iterationLen);
    }

    return 0;
}


int wifi_sha_256(const uint8_t *data, size_t dataLen, uint8_t *mac)
{
	const uint8_t *addr[3];
	size_t len[3];

	addr[0] = data;
	len[0] = dataLen;
   
    return openssl_hash(HASH_METHOD_SHA256,1,addr,len,mac);
}


int wifi_hmac_sha256(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
           uint8_t *mac)
{
   // hmac_sha256(key,keyLen,data,dataLen,mac);
    return wifi_hmac(key,keyLen,1,&data,&dataLen,mac,HASH_METHOD_SHA256);
    //return 0;
}



int wifi_aes_128_cbc_decrypt(const uint8_t *key,const uint8_t *iv,uint8_t *data, size_t dataLen)
{
    
    int i;
    AES_KEY *ak = NULL;
    uint8_t *currentBlock;
    uint8_t previousBlock[WIFI_AES_BLOCK_SIZE];
    uint8_t tmpBlock[WIFI_AES_BLOCK_SIZE];


    WIFIH_ENTER();
    if(dataLen % WIFI_AES_BLOCK_SIZE)
        return -1;

    
    ak = malloc(sizeof(*ak));
    if(!ak)
        return -1;
    
    if(AES_set_decrypt_key(key, WIFI_AES_BLOCK_SIZE * 8, ak) < 0)
    {  
        free(ak);
        return -1;
    }


    currentBlock = data;
    memcpy(previousBlock,iv,WIFI_AES_BLOCK_SIZE);
    
    while(currentBlock < data + dataLen)
    {
        memcpy(tmpBlock,currentBlock,WIFI_AES_BLOCK_SIZE);
        AES_decrypt(currentBlock,currentBlock,ak);
        for(i = 0; i < WIFI_AES_BLOCK_SIZE; i++)
            currentBlock[i] ^= previousBlock[i];

        /* copy the current block to the previous block */
        memcpy(previousBlock,tmpBlock,WIFI_AES_BLOCK_SIZE);

        /* go to the next block */
        currentBlock += WIFI_AES_BLOCK_SIZE;        
    }

    free(ak);

    WIFIH_EXIT_VOID();
    return 0;
}


int wifi_aes_128_cbc_encrypt(const uint8_t *key,const uint8_t *iv,uint8_t *data, size_t dataLen)
{
    //return aes_128_cbc_encrypt(key,iv,data,dataLen);
    int i;
    AES_KEY *ak = NULL;
    uint8_t *currentBlock;
    uint8_t cipherBlock[WIFI_AES_BLOCK_SIZE];



    WIFIH_ENTER();
    
    if(dataLen % WIFI_AES_BLOCK_SIZE)
        return -1;

    
    ak = malloc(sizeof(*ak));
    if(!ak)
        return -1;
    
    if(AES_set_encrypt_key(key, WIFI_AES_BLOCK_SIZE * 8, ak) < 0)
    {  
        free(ak);
        return -1;
    }


    currentBlock = data;
    memcpy(cipherBlock,iv,WIFI_AES_BLOCK_SIZE);
    
    while(currentBlock < data + dataLen)
    {
        /* XOR the current block with the previous cipher block */
        for(i = 0; i < WIFI_AES_BLOCK_SIZE; i++)
            cipherBlock[i] ^= currentBlock[i];
        
        AES_encrypt(cipherBlock,cipherBlock,ak);        

        /* copy the encrpted cipher block to the currentBlock */
        memcpy(currentBlock,cipherBlock,WIFI_AES_BLOCK_SIZE);

        /* go to the next block */
        currentBlock += WIFI_AES_BLOCK_SIZE;        
    }

    free(ak);

    WIFIH_EXIT_VOID();
    return 0;
}
#endif/* WIFI_OPENSSL_SUPPORT */
#else 
/* WIFI_ENC_FN_STUBS defined */

/**
*   @brief Stubs for Celeno Dongle since, drivers take care of these things
*/
int wifi_sha1_prf(const uint8_t *key, size_t keyLen, const char *label,
         const uint8_t *data, size_t dataLen, uint8_t *buf, size_t bufLen)
{
	return -1;
}

int wifi_hmac(const uint8_t *key, size_t keyLen,int noOfDataElememts, const uint8_t *data[], size_t *dataLen,
          uint8_t *mac,int hashMethod)
{
    return -1;
}


int wifi_hmac_sha1(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
           uint8_t *mac)
{
	return -1;
}

int wifi_hmac_md5(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
          uint8_t *mac)
{
	return -1;
}

int wifi_rc4_skip(const uint8_t *key, size_t keylen, size_t skip,
         uint8_t *data, size_t dataLen)
{
	return -1;
}


int wifi_aes_unwrap(const uint8_t *kek, int n, const uint8_t *cipher, uint8_t *plain)
{
	return -1;
}


int wifi_pbkdf2(const char *passphrase, const char *ssid, uint8_t *pskBuf, size_t pskBufLen,int iterations)
{
	return -1;
}


int wifi_hmac_sha256(const uint8_t *key, size_t keyLen, const uint8_t *data, size_t dataLen,
           uint8_t *mac)
{
    return -1;
}

int wifi_sha_256(const uint8_t *data, size_t dataLen, uint8_t *mac)
{
    return -1;
}

int wifi_aes_128_cbc_decrypt(const uint8_t *key,const uint8_t *iv,uint8_t *data, size_t dataLen)
{
    return -1;
}

int wifi_aes_128_cbc_encrypt(const uint8_t *key,const uint8_t *iv,uint8_t *data, size_t dataLen)
{
    return -1;
}

#endif


