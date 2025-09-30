#include <stdbool.h>
#include "system_common.h"
#include "vws_json.h"
#include "vws_mem.h"
#include "vws_ref_error.h"
#include <string.h>
#include <time.h>
#include <type.h>
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#define VWS_JSON_BUFFER_HEADROOM   1024u

static UBYTE utf8_special_char[256] =
{
    /*      0 1 2 3  4 5 6 7  8 9 A B  C D E F */
    /* 0 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 1 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 2 */ 0,1,0,0, 0,0,0,1, 1,1,1,0, 0,1,1,0,
    /* 3 */ 1,1,1,1, 1,1,1,1, 1,1,0,0, 0,0,0,0,

    /* 4 */ 0,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1,
    /* 5 */ 1,1,1,1, 1,1,1,1, 1,1,1,0, 0,0,0,1,
    /* 6 */ 0,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1,
    /* 7 */ 1,1,1,1, 1,1,1,1, 1,1,1,0, 0,0,1,0,

    /* 8 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 9 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* A */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* B */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,

    /* C */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* D */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* E */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* F */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0
};

SYSTEM_STATUS VWS_JSON_Flush_Buffer(VWS_JSON_Context_t *json, bool complete)
{
    if (json->respCb && json->buffer && json->offset)
    {
        json->respCb(json->userData, json->http_status,
                     complete ? json->size + json->offset : 0,
                     "application/json",
                     complete,
                     json->additional_header,
                     json->buffer,
                     json->offset,
                     false);
    }

    json->size += json->offset;
    json->offset = 0; /** reset buffer */

    return VWS_STATUS_OK;
}
inline SYSTEM_STATUS VWS_JSON_Prepare_Buffer(VWS_JSON_Context_t *json)
{
    if (json->offset + VWS_JSON_BUFFER_HEADROOM > json->bufSize)
    {
        VWS_JSON_Flush_Buffer(json, false);
    }
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_StartObject(VWS_JSON_Context_t *json)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    json->buffer[json->offset++] = '{';
    json->depth++;
    json->firstItem = true;

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_EndObject(VWS_JSON_Context_t *json)
{
    if (json->depth > 0) json->depth--;
    json->buffer[json->offset++] = '}';
    json->buffer[json->offset] = '\0';
    json->firstItem = false;

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_URI_Encode(char * str_Src,uint32_t src_max_len, char * str_encoded)
{
    char dec2hex[16 + 1] = "0123456789ABCDEF";
    unsigned char * pSrc = NULL;
    unsigned char * str_end = NULL;
    uint32_t src_len = 0;
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;


    if(str_Src == NULL || str_encoded == NULL)
    {
        return VWS_STATUS_INVALID_PARAMETER;
    }

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
    src_len = strnlen_s(str_Src,src_max_len);
#else
    src_max_len = src_max_len;
    src_len = strlen(str_Src);
#endif
    if(src_len <= 0)
    {
        return VWS_STATUS_INVALID_PARAMETER;
    }
    pSrc = str_Src;
    str_end = pSrc + src_len;

    for (; pSrc < str_end; ++pSrc)
    {
        if (utf8_special_char[*pSrc])
        {
            *str_encoded++ = *pSrc;
        }
        else
        {
            /* escape this char*/
            *str_encoded++ = '%';
            *str_encoded++ = dec2hex[*pSrc >> 4];
            *str_encoded++ = dec2hex[*pSrc & 0x0F];
        }
    }
    return ret_status;
}

