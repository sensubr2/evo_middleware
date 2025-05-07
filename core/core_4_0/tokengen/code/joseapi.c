
/**********************************************************************
 * *
 * * Copyright Synamedia, All rights reserved.
 * *
 * ***********************************************************************
 * *
 * *  Project Name               :  JOSE - JSON Object Signing & Encryption
 * *  Task/Module Name           :  JOSE
 * *  File Name                  :  joseapi.cpp
 * *  Author                     :  hnavilar@synamedia
 * *  Description                :  Interface for generating token and validation
 * *                                of the generated token using JOSE
 * *
 * **********************************************************************/

#include <stdio.h>
#include <string.h>
#include <sys/time.h>

#include "joseapi.h"

#include <cjose/cjose.h>
#include <cjose/error.h>
#include <jansson.h>

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "diag.h"
#include "diag_log.h"

#include "device.h"
#include "xtv1_037.h"
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */


/* API Includes*/
#include "apitype.h"
#include "apicagen.h"
#include "locator.h"

#define MAX_MSG_SIZE 1024
#define DUMMY_DEVICE_ID {"123456789876"}

// #define TOKENGEN_ENABLE_DEBUGS

#ifdef TOKENGEN_ENABLE_DEBUGS
#define TOKENGEN_LOG_INFO(fmt, ...) printf("tokengen info: " fmt, ##__VA_ARGS__)
#define TOKENGEN_LOG_ERROR(fmt, ...) printf("tokengen err: " fmt, ##__VA_ARGS__)
#else
#define TOKENGEN_LOG_INFO(fmt, ...)
#define TOKENGEN_LOG_ERROR(fmt, ...)
#endif

//----------------STATIC Defines -------------------------------

// TODO(hnavilar): Currently using Static String with base64 Encoding given
// in the example. Need to modify this to have our own KEY
static const char *f_JWK_OCT_32 = "{\"kty\":\"oct\", "
"\"k\":\"ZMpktzGq1g6_r4fKVdnx9OaYr4HjxPjIs7l7SwAsgsg\"}";

// This will be used to store the message
static char jose_message[MAX_MSG_SIZE];

//----------------Function Declarations-------------------------

// Helper Function Declarations
static inline void SetErrorNumber(cjose_errcode cjoseErr, int * joseErr) ;
static inline void GenerateMessage(void) ;


//-------------------APIs exposed--------------------------------

void JOSE_Initialize()
{
    // Not implemented
    return;
}


// TODO(hnavilar) - jid (JOSE-ID) need to be implemented for multiple
// ID implementation
bool JOSE_GenerateDefSymmitricToken(int * jid, char ** jtoken, int * jerr)
{

    cjose_err err;
    size_t key_len = 0;
    size_t message_len = 0;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    key_len = strnlen_s(f_JWK_OCT_32, (size_t)MAX_MSG_SIZE);
#else
    key_len = strlen(f_JWK_OCT_32);
#endif
    cjose_jwk_t *jwk = cjose_jwk_import(f_JWK_OCT_32, key_len, &err);

    if (!jwk)
    {
        *jerr = JOSE_JSON_ERROR;
        return false;
    }

    cjose_header_t *hdr = cjose_header_new(&err);
    if (NULL == hdr)
    {
        cjose_jwk_release(jwk);
        SetErrorNumber(err.code, jerr);
        return false;
    }

    if (!cjose_header_set(hdr, CJOSE_HDR_ALG, CJOSE_HDR_ALG_DIR, &err))
    {
        cjose_jwk_release(jwk);
        cjose_header_release(hdr);
        SetErrorNumber(err.code, jerr);
        return false;
    }

    if (!cjose_header_set(hdr, CJOSE_HDR_ENC, CJOSE_HDR_ENC_A128CBC_HS256, &err))
    {
        cjose_jwk_release(jwk);
        cjose_header_release(hdr);
        SetErrorNumber(err.code, jerr);
        return false;
    }

    // Cleanup old token, if any
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    memset_s(jose_message, MAX_MSG_SIZE, '\0', MAX_MSG_SIZE);
#else
    memset(jose_message, '\0', (size_t)MAX_MSG_SIZE);
#endif

    // Generate Message
    GenerateMessage();
    TOKENGEN_LOG_INFO("encrypt payload message %s\n", jose_message);
    // encrypt
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    message_len= strnlen_s(jose_message, (size_t)MAX_MSG_SIZE);
#else
    message_len = strlen(jose_message);
#endif
    cjose_jwe_t *jwe = cjose_jwe_encrypt(jwk, hdr, (unsigned char *)jose_message,
          message_len, &err);
    if (NULL == jwe)
    {
        cjose_jwk_release(jwk);
        cjose_header_release(hdr);
        SetErrorNumber(err.code, jerr);
        return false;
    }

    *jtoken = cjose_jwe_export(jwe, &err);
    if (NULL == *jtoken)
    {
        cjose_jwk_release(jwk);
        cjose_header_release(hdr);
        cjose_jwe_release(jwe);
        SetErrorNumber(err.code, jerr);
        return false;
    }

    // Cleanup Memory
    cjose_header_release(hdr);
    cjose_jwe_release(jwe);
    cjose_jwk_release(jwk);

    // NOTE: if we use custom mem allocator, we can use similar to below for dealloc
    // cjose_get_dealloc()(compact);
    // Since we are using standard malloc/ free, we will ignore

    return true;

}

// TODO(hnavilar) - Handle jid
// TOOD(hnavilar) - Handlle timeout error
bool JOSE_ValidateToken(int jid, char * token, bool timebound, int * jerr )
{

    cjose_err err;
    size_t key_len = 0;
    size_t token_len = 0;
    uint8_t *message = NULL;
    size_t msg_len = 0;
    int cmp = -1;


#ifdef ENABLE_SAFEC_LIB_SUPPORT
    key_len = strnlen_s(f_JWK_OCT_32, (size_t)MAX_MSG_SIZE);
#else
    key_len = strlen(f_JWK_OCT_32);
#endif

    cjose_jwk_t *jwk = cjose_jwk_import(f_JWK_OCT_32, key_len, &err);
    if (!jwk)
    {
        *jerr = JOSE_JSON_ERROR;
        return false;
    }

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    token_len = strnlen_s(token, (size_t)MAX_MSG_SIZE);
#else
    token_len = strlen(token);
#endif

    cjose_jwe_t *jwe = cjose_jwe_import(token, token_len , &err);
    if (NULL == jwe)
    {
        cjose_jwk_release(jwk);
        SetErrorNumber(err.code, jerr);
        return false;
    }

    message = cjose_jwe_decrypt(jwe, jwk, &msg_len, &err);

    TOKENGEN_LOG_INFO("decrypt message %s\n", message);

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t err_status = EINVAL;
    err_status = strncmp_s(jose_message, msg_len, (const char *)message, msg_len, &cmp);
    if (err_status != EOK)
    {
        cmp = -1; // Markit as failure
    }
#else
    cmp = strncmp(jose_message, message, strlen(jose_message)) ;
#endif
    if (cmp != 0)
    {
        // Message Not Proper
        *jerr = JOSE_INVALID_TOKEN;
        cjose_jwe_release(jwe);
        cjose_jwk_release(jwk);
        return false;
    }
    // Cleanup Token
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    memset_s(jose_message, MAX_MSG_SIZE, '\0', MAX_MSG_SIZE);
#else
    memset(jose_message,'\0', (size_t)MAX_MSG_SIZE);
#endif

    cjose_jwe_release(jwe);
    cjose_jwk_release(jwk);

    return true;

}


/************* Helper Functions *************************/

// Convert cjose error into jose-error
static inline void SetErrorNumber(cjose_errcode cjoseErr, int * joseErr)
{
    switch(cjoseErr)
    {

        case CJOSE_ERR_NONE:
            *joseErr = JOSE_OK;
            break;

        case CJOSE_ERR_INVALID_ARG:
            *joseErr = JOSE_INVALID_ARG;
            break;

        case CJOSE_ERR_INVALID_STATE:
        case CJOSE_ERR_CRYPTO:
            *joseErr = JOSE_UNKNOWN_ERROR;
            break;

        case CJOSE_ERR_NO_MEMORY:
            *joseErr = JOSE_MEM_ERROR;
            break;

    }
    return;
}

/* GET STB device id OR dummy device id (in case of failure) as string */
static size_t GetDeviceId(_out_ char* ca_chip_id)
{
    GCA_STATUS status = GCA_OK;
    CA_STB_IDENTITY_EX ca_stb_identity_ex = {{0}};
    unsigned char dummy_device_id[] = DUMMY_DEVICE_ID;
    size_t number_of_valid_bytes = 0;
    int idx = 0;

    if (ca_chip_id != NULL)
    {
        status = APICaGetCaSTBIDEx(&ca_stb_identity_ex);
        if (GCA_OK == status && (ca_stb_identity_ex.num_chip_digits > 0))
        {
            /* Each byte contains 2 hexadecimal digits */
            if( !(ca_stb_identity_ex.num_chip_digits % 2) )
            {
                number_of_valid_bytes = ca_stb_identity_ex.num_chip_digits/2;
            }
            else
            {
                number_of_valid_bytes = ((ca_stb_identity_ex.num_chip_digits)/2)+1;
            }

            /* Copy CA_STB_ID into byte array to be returned to Native layer */
            for (idx = 0; idx < number_of_valid_bytes; idx++)
            {
                sprintf(ca_chip_id + (idx * 2), "%02X", ca_stb_identity_ex.ca_chip_id[idx]);
            }

            /* append null terminator */
            ca_chip_id[number_of_valid_bytes * 2] = '\0';
        } else {
            TOKENGEN_LOG_ERROR("APICaGetCaSTBIDEx failed stats: %X\n", status);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(ca_chip_id, MAX_MSG_SIZE, dummy_device_id, sizeof(dummy_device_id));
#else
            memcpy(ca_chip_id, dummy_device_id, sizeof(dummy_device_id));
#endif
            number_of_valid_bytes = sizeof(dummy_device_id)/2;
        }
    }
    return (number_of_valid_bytes * 2) + 1;
}

static inline void GenerateMessage(void)
{
    struct timespec ts;
    size_t offset = GetDeviceId(jose_message);

    /* GetDeviceId returns length along with null terminator */
    offset--;

    /* Message is combination of DeviceID - CurrentTime */
    clock_gettime(CLOCK_MONOTONIC, &ts);
    snprintf(jose_message + offset, MAX_MSG_SIZE - offset,"-%lu.%lu",
            ts.tv_sec, ts.tv_nsec);
}
