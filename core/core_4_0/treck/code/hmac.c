/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    hmac.c
*  Author              :    Chris Power
*  Originated          :    11-10-02
*
*  Description         :    This file implements the HMAC algorithm of
*                      :    RFC 2104.  This produces a 128 bit hash of an
*                      :    arbitary length message based on a secret
*                      :    authentication key
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   POWERC  $$Date:   Dec 17 2002 10:05:34  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "cmi_cmm.h"

#define HMAC_DIGEST_SIZE (16)

static void hmac_md5(UBYTE *text, USHORT text_len, UBYTE *key, USHORT key_len, caddr_t digest);

BOOLEAN CheckHMACHash(UBYTE *data, USHORT length, UBYTE *test_digest, UBYTE *p_key, UBYTE key_length);


/*******************************************************************************
 *
 *  Function Name : CheckHMACHash
 *  Description   : This function is used to compare the HMAC hash of stream of
 *                : data. 'data' is the data to hash over 'length', which is
 *                : then compared to the suggested hash 'test_digest'
 *
 *  Parameters    : UBYTE *data         - data to calculate hash over
 *                : USHORT length       - length of test data
 *                : UBYTE *test_digest  - pointer to hash to compare
 *                : UBYTE *p_key        - pointer to null terminated key string
 *                : UBYTE key_length    - length of the key
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN CheckHMACHash(UBYTE *data, USHORT length, UBYTE *test_digest, UBYTE *p_key, UBYTE key_length)
{
    char *p_digest;
    TAG digest_tag;
    BOOLEAN res = FALSE;

    if((p_key != NULL) &&
       (CMIMemoryRequest(&digest_tag, 0, HMAC_DIGEST_SIZE) == OK))
    {
        if(CMIMemoryLock(digest_tag, (void**)&p_digest) == OK)
        {
            hmac_md5(data,
                     length, 
                     (UBYTE *)p_key,
                     key_length,
                     p_digest);

            res = (0 == memcmp(test_digest, p_digest, HMAC_DIGEST_SIZE));
        }

        CMIMemoryRelease(&digest_tag);
    }

    return(res);
}

/*******************************************************************************
 *
 *  Function Name : hmac_md5
 *  Description   : This function is used to generate the HMAC hash of 'text'.
 *                : This code is taken from RFC 2104 and updated to fit into
 *                : Treck.  The HMAC algorithm is an extension of the MD5 hash.
 *
 *  Parameters    : UBYTE *text         - stream to run hash algorithm over
 *                : USHORT text_len     - length of 'text'
 *                : UBYTE *key          - pointer to authentication key
 *                : USHORT key_len      - length of authentication key
 *                : caddr_t digest      - poiunter to digest to return (16 bytes)
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
#define PAD_SIZE (65)
static void hmac_md5(UBYTE *text, USHORT text_len, UBYTE *key, USHORT key_len, caddr_t digest)
{
    ttMd5Ctx context;
    unsigned char *k_ipad;    /* inner padding -
                               * key XORd with ipad
                               */
    unsigned char *k_opad;    /* outer padding -
                               * key XORd with opad
                               */
    unsigned char tk[16];
    int i;
    
    if(((k_ipad = APIPseudoMalloc(PAD_SIZE)) != NULL) &&
       ((k_opad = APIPseudoMalloc(PAD_SIZE)) != NULL))
    {
        /* if key is longer than 64 bytes reset it to key=MD5(key) */
        if (key_len > 64)
        {
            ttMd5Ctx tctx;

            tfMd5Init(&tctx);
            tfMd5Update(&tctx, key, key_len, 0);
            tfMd5Final((unsigned char*)digest, &tctx);

            key = tk;
            key_len = 16;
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
        /*tm_bzero(k_ipad, sizeof k_ipad);
        tm_bzero(k_opad, sizeof k_opad);*/

        tm_bzero(k_ipad, PAD_SIZE);
        tm_bzero(k_opad, PAD_SIZE);
        tm_bcopy(key, k_ipad, key_len);
        tm_bcopy(key, k_opad, key_len);

        /* XOR key with ipad and opad values */
        for (i=0; i<64; i++)
        {
            k_ipad[i] ^= 0x36;
            k_opad[i] ^= 0x5c;
        }
        /*
         * perform inner MD5
         */
        tfMd5Init(&context);                    /* init context for 1st
                                                 * pass */
        tfMd5Update(&context, k_ipad, 64, 0);      /* start with inner pad */
        tfMd5Update(&context, text, text_len, 0);  /* then text of datagram */
        tfMd5Final((unsigned char*)digest, &context);                   /* finish up 1st pass */

        /*
         * perform outer MD5
         */
        tfMd5Init(&context);                    /* init context for 2nd
                                                 * pass */
        tfMd5Update(&context, k_opad, 64, 0);      /* start with outer pad */
        tfMd5Update(&context, (tt8BitPtr)digest, 16, 0);     /* then results of 1st
                                                           * hash */
        tfMd5Final((unsigned char*)digest, &context);                   /* finish up 2nd pass */

        APIPseudoFree(k_ipad);
        APIPseudoFree(k_opad);
    }
}

