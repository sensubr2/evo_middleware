/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native System Util module                           *
*  File Name           :  natsystemutil.c                                     *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  System Utilities for the Native interface           *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#if ((defined FEATURE_GLOBAL_SEARCH) || (defined FEATURE_RICH_METADATA) || (defined FEATURE_METADATA_IMAGE_CACHING))
/* System common headers */
#include <string.h>
#include "type.h"

/* System common headers */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"

#include "apisvm.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_cmm.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* MDM Specific includes. */
#include "apimdm.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "com_nds.h"
#include "natutil.h"
#include "applog.h"
#include "natsystemutil.h"

/*AppEngine specific header */
#include "memcfg.h"
#include "appbase.h"
#include "cmc_util.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_NATSYSTEMUTIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*******************************************************************************/
jstring JavaStringFromSystemString(_in_ NatEnv *env,
    _in_ SYSTEMSTRING_Encoding encoding, _in_ SYSTEMSTRING_Handle data)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    UBYTE *enc_string = NULL;
    jstring jJavaString = 0;
    ULONG len = 0;
    ULONG copied_len = 0;

    if (data == SYSTEMSTRING_NULL_HANDLE)
    {
        EPGE_ERROR_DBG(("JavaStringFromSystemString: Invalid param passed."));
        return jJavaString;
    }

    sys_status = SYSTEMSTRING_GetByteLength((SYSTEMSTRING_Handle)data,
        encoding, (uint32_t *)&len);

    if ((sys_status == SYSTEMSTRING_STATUS_OK) &&
        (len > 0))
    {
        /* Allocate memory for out_buffer. */
        EPGE_DBG(("JavaStringFromSystemString: buffer_len: [%u]", len));

        /* Include NULL terminator also. */
        enc_string = (UBYTE *)APIMalloc((sizeof(UBYTE)) *(len + 1));

        if (enc_string != NULL)
        {
            sys_status = SYSTEMSTRING_GetBytes(data, encoding, len,
                (uint32_t *)&copied_len, enc_string);

            if (sys_status == SYSTEMSTRING_STATUS_OK)
            {
                enc_string[copied_len] = '\0';
                EPGE_DBG(("JavaStringFromSystemString: Converted string: [%s]",
                    enc_string));

                /* Create the java string from the extracted string. */
                jJavaString = allocateJavaStringFromUTF8ByteArray(env, enc_string);
            }
            else
            {
                EPGE_ERROR_DBG(("JavaStringFromSystemString: SYSTEMSTRING_GetBytes() failed."));
            }

            /* Free the memory allocated for out_buffer. */
            APIFree(enc_string);
            enc_string = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("JavaStringFromSystemString: APIMalloc() failed."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("JavaStringFromSystemString: SYSTEMSTRING_GetByteLength() failed."));
    }

    return jJavaString;
}

jbyteArray JavaByteArrayFromSystemString(_in_ NatEnv *env,
    _in_ SYSTEMSTRING_Encoding encoding, _in_ SYSTEMSTRING_Handle data)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    UBYTE *enc_string = NULL;
    jbyteArray jByteArray = 0;
    ULONG len = 0;
    ULONG copied_len = 0;

    if (data == SYSTEMSTRING_NULL_HANDLE)
    {
        EPGE_ERROR_DBG(("JavaByteArrayFromSystemString: Invalid param passed."));
        return jByteArray;
    }

    sys_status = SYSTEMSTRING_GetByteLength((SYSTEMSTRING_Handle)data,
        encoding, (uint32_t *)&len);

    if (sys_status == SYSTEMSTRING_STATUS_OK)
    {
        /* Allocate memory for out_buffer. */
        EPGE_DBG(("JavaByteArrayFromSystemString: buffer_len: [%u]", len));
        enc_string = (UBYTE *)APIMalloc((sizeof(UBYTE)) *(len + 1));

        sys_status = SYSTEMSTRING_GetBytes(data, encoding, len,
            (uint32_t *)&copied_len, enc_string);

        if (sys_status == SYSTEMSTRING_STATUS_OK)
        {
            enc_string[copied_len] = '\0';
            EPGE_DBG(("JavaByteArrayFromSystemString: Converted string: [%s] copied_len: [%u]",
                enc_string, copied_len));

            /* Create the java string from the extracted string. */
            jByteArray = JavaByteArrayFromCByteArray(env, enc_string);
        }
        else
        {
            EPGE_ERROR_DBG(("JavaByteArrayFromSystemString: SYSTEMSTRING_GetBytes() failed."));
        }

        /* Free the memory allocated for out_buffer. */
        APIFree(enc_string);
        enc_string = NULL;
    }
    else
    {
        EPGE_ERROR_DBG(("JavaByteArrayFromSystemString: SYSTEMSTRING_GetByteLength() failed."));
    }

    return jByteArray;
}

jstring JavaStringFromSystemLocator(_in_ NatEnv *env, _in_ SYSTEMLOCATOR_Handle sys_loc_handle,
    _in_ ULONG locator_property_id)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    UBYTE *out_buffer = NULL;
    uint32_t size_ptr = 0;
    jstring jString = 0;
    STATUS status = ERROR;

    EPGE_DBG(("JavaStringFromSystemLocator: ENTRY."));
    if ((sys_loc_handle == SYSTEMLOCATOR_NULL_HANDLE) || (sys_loc_handle == SYSTEMLOCATOR_ILLEGAL_HANDLE))
    {
        EPGE_DBG(("JavaStringFromSystemLocator: Invalid parameters passed."));
        return jString;
    }

    sys_status = SYSTEMLOCATOR_GetSize(sys_loc_handle, &size_ptr);
    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        out_buffer = (UBYTE *)APIMalloc((size_t)(size_ptr)); /* sizePtr include size of null termination */

        if (out_buffer != NULL)
        {
            status = ENGAPICmcUtilGetCByteArrayFromSysLocator(sys_loc_handle,
                    locator_property_id, size_ptr, out_buffer);
            if (status == OK)
            {
                jString = JavaStringFromCByteArray(env,(UBYTE *)out_buffer);
            }
            else
            {
                EPGE_DBG(("JavaStringFromSystemLocator: ENGAPICmcUtilGetCByteArrayFromSysLocator() failed."));
            }
        }
        APIFree(out_buffer);
    }
    else
    {
        EPGE_DBG(("JavaStringFromSystemLocator: SYSTEMLOCATOR_GetSize() failed."));
    }
    return jString;
}

 STATUS JavaStringToSystemString(_in_ NatEnv *env,
    _in_ jstring javaString, _out_ SYSTEMSTRING_Handle *string_handle)
{
    UBYTE param[URL_SIZE + PREFIX_AND_TER_LEN] = {0,};
    STATUS status = OK;
    USHORT str_len = 0;

    if ((env != NULL) &&(javaString != 0) && (string_handle != NULL))
    {
        JavaStringToUTF8ByteArray(env, javaString, param, URL_SIZE);

        /*Get the length and create systemstring*/
        APIStrLen(param, &str_len);
        status = ENGAPICmcUtilCreateSystemString(param, (UBYTE *)"eng",
            str_len, string_handle);
    }
    else
    {
        EPGE_ERROR_DBG(("JavaStringToSystemString:NULL parameter "));
    }
    return status;
}

#endif /* FEATURE_GLOBAL_SEARCH or FEATURE_RICH_METADATA or FEATURE_METADATA_IMAGE_CACHING*/

