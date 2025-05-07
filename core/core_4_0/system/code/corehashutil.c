/*********************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA .Without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : System
*  File Name        : corehashutil.c
*  Author           : vinita Kumari
*
*  Description      : This file will be used to call open ssl HASH Algorithums
*
**********************************************************************************
*/

#include <stdint.h>
#include <stdio.h>
#include <openssl/sha.h>


/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apihash.h"
#include "apixdbg.h"

/*Intermodule Include*/
#include "coredbg.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#define MILLISECOND_PER_SECOND                  1000
#define SECOND_PER_MINUTE                       60


static uint32_t           f_stbidSHA256hashkey = 0U;


STATUS APIGetRandTimeBasedOnSTBIDsha256HashKey(CA_STB_IDENTITY_EX  *ca_stb_identity_ex ,uint32_t  duration,uint32_t *rand)
{
    STATUS                                  status = HASHIG_INVALID_PARAM;
#ifdef ENABLE_SSL
    SHA256_CTX                              sha256Context ={0};
    unsigned char                           digest[SHA256_DIGEST_LENGTH] = {'\0'};

/* initialising random value with ZERO */
    if(rand !=NULL)
    {
        *rand = 0;
    }

    if((ca_stb_identity_ex != NULL)&&(duration !=0)&&(ca_stb_identity_ex->ca_stb_id !=NULL)&& (ca_stb_identity_ex->num_stb_digits != 0))
    {
        status = HASHIG_STATUS_OK;
        /* For one given Input (which is STB ID) SHA256 Algorithum will always generate the same hash Key, Hence no need to call SHA API's
        * again ,if hash value is already updated */
        if (0U == f_stbidSHA256hashkey )
        {
            CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"APIGetRandTimeBasedOnSTBIDsha256HashKey","stringlen %u caSTBId = %s",
            ca_stb_identity_ex->num_stb_digits,
            ca_stb_identity_ex->ca_stb_id));
            if (!SHA256_Init(&sha256Context))
            {
                CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"APIGetRandTimeBasedOnSTBIDsha256HashKey","Failed to SHA256_Init"));
            }
            else if (!SHA256_Update(&sha256Context,ca_stb_identity_ex->ca_stb_id,(size_t)ca_stb_identity_ex->num_stb_digits))
            {
                CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"APIGetRandTimeBasedOnSTBIDsha256HashKey","Failed to SHA256_Update"));
            }
            else if (!SHA256_Final(digest,&sha256Context))
            {
                CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"APIGetRandTimeBasedOnSTBIDsha256HashKey","Failed to SHA256_Final"));
            }
            else
            {
                /* Max uint32 value is stored in the variable , hence 4 Byte of  Message is copied from  Message Digest*/
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
                memcpy_s((void *)&f_stbidSHA256hashkey, sizeof(uint32_t),(const void *)digest, sizeof(uint32_t));
#else
                memcpy((void *)&f_stbidSHA256hashkey,(const void *)digest, sizeof(uint32_t));
#endif
            }
        }
        if(HASHIG_STATUS_OK == status && f_stbidSHA256hashkey !=0)
        {
            *rand = f_stbidSHA256hashkey % (duration * MILLISECOND_PER_SECOND);
        }
        else
        {
            status = HASHIG_STATUS_NOT_OK;
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"APIGetRandTimeBasedOnSTBIDsha256HashKey","rand %u status %d",*rand,status));
#else
    if(rand !=NULL)
    {
        *rand = 0;
        status = HASHIG_STATUS_OK;
    }

#endif
    return status ;
}


