#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
#include <string.h>
extern "C" {
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_tbx.h"
#include "systemutil_hash_md5.h"
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context * context,
                                           SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                                           SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                                           SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                                           SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context context)
{
	return SYSTEMUTIL_STATUS_OK;
}

static uint8_t mock_md5_hash[SYSTEMUTIL_HASH_MD5_DIGEST_SIZE];
SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Init(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Term(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_CreateContext(
        SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
        SYSTEMUTIL_CTX_Context  ctx)
{
    memset(mock_md5_hash, 0, SYSTEMUTIL_HASH_MD5_DIGEST_SIZE);
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_DestroyContext(
        SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
        SYSTEMUTIL_CTX_Context  ctx)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Final(
        SYSTEMUTIL_HASH_MD5_Context_t mdContext,
        uint8_t * digest)
{
    memcpy(digest, mock_md5_hash, SYSTEMUTIL_HASH_MD5_DIGEST_SIZE);
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Update(
        SYSTEMUTIL_HASH_MD5_Context_t mdContext,
        uint8_t * inBuf,
        uint32_t inLen)
{
    /* copy last SYSTEMUTIL_HASH_MD5_DIGEST_SIZE bytes of inBuf into mock_md5_hash */
    memcpy(mock_md5_hash, inBuf + ((inLen > SYSTEMUTIL_HASH_MD5_DIGEST_SIZE) ? inLen - SYSTEMUTIL_HASH_MD5_DIGEST_SIZE : 0), inLen > SYSTEMUTIL_HASH_MD5_DIGEST_SIZE ? SYSTEMUTIL_HASH_MD5_DIGEST_SIZE : inLen);
    return SYSTEMUTIL_STATUS_OK;
}

