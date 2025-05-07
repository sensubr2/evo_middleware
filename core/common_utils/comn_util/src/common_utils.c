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
*  Project Name        :  Common Utils                                        *
*  Task/Module Name    :  Utilities file for Any components                   *
*  File Name           :  common_utils.c                                      *
*  Author              :  Anusha K                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Common utility component                            *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"
#include <string.h>
#include <stdlib.h>

#include "apitype.h"
#include "common_utils.h"
#include "device.h"
#include "xtvtypes.h"
#include "apisvm.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

extern BOOLEAN CLIENT_IsUserAgentWithSTBIdentityEnabled(void);
extern char *GetReceiverSwVersion(void);

#define VERSION_STRING_SIZE (128) /* The string returned by rcsID */
#define FIXED_USER_AGENT_STR_LENGTH (19) /*sample fixed user_agent_str:"STB/HW_9E_DB_40/SW_" */
/* Maximum number of attempts to create user agent string, this is required to avoid
   continous parsing of software version string in debug/AKP/Dev images, where software
   version string might not be in proper format (with '#', '.CTAP.') like below,
   "@@ReceiverSw@ObjectVer@21.3.6.23(SFH1)#21.3.6.23.CTAP.21.3.7.8#NARMADA@BCM7271@PRODUCT@Dec 21 2021@".
 */
#define MAX_USER_AGENT_CREATION_ATTEMPT (10)

static BOOLEAN f_is_user_agent_updated = FALSE;
static USHORT f_max_user_agent_attempts = 0;
static char f_user_agent_with_stb_identity[MAX_HTTP_USER_AGENT_LENGTH + 1U] = {0};

#if (defined _DEBUG  || defined WIN32)
#define COMN_DBG(params)
#define COMN_ERROR_DBG(params)
#else
#define COMN_DBG(params)
#define COMN_ERROR_DBG(params)
#endif

/*******************************************************************************
 *  Function Name : ConvertHexToDecArray
 *  Description   : Input is hex decimal string and output is decimal string.
 *
 *  Parameters    : [in]hex_string => This holds hex decimal string
                    [in]hex_string_len=> This holds lenght of input buffer
 *                  [in-out]dec_array => Buffer in which converted decimal number is put
                                         in as string
                    [out]dec_array_len => Output buffer length which has to be atleast 3 more than input length
 *  Returns       : STATUS  => OK      if Integer added successfully to buffer
                               ERROR   if there's a failure
                            Eg  IN:CA913F73 OUT:3398516595
 ******************************************************************************/
STATUS ConvertHexToDecArray(UBYTE *hex_string,USHORT hex_string_len,UBYTE *dec_array,USHORT dec_array_len)
{
    STATUS status = ERROR;
    /* Initializing base value to 1, i.e 16^0 */
    ULONG base = 1;
    SHORT i=0;
    ULONG dec_val = 0;
    /* input string length max can be of 8 digits,output buffer length has to be 2 digits over input string
    and 1 for NULL character so a difference of 3 has to be there between input and putput buffer length */
    if((hex_string == NULL)||(dec_array == NULL)||(hex_string_len > 8)||(dec_array_len < (hex_string_len + 3)))
    {
        return status;
    }

    for (i=hex_string_len-1; i>=0; i--)
    {
        if (hex_string[i]>='0' && hex_string[i]<='9')
        {
            dec_val += (hex_string[i] - 48)*base;
            base = base * 16;
        }
        else if (hex_string[i]>='A' && hex_string[i]<='F')
        {
            dec_val += (hex_string[i] - 55)*base;
            base = base*16;
        }
        else if (hex_string[i]>='a' && hex_string[i]<='f')
        {
            dec_val += (hex_string[i] - 87)*base;
            base = base*16;
        }
    }
    snprintf(dec_array,dec_array_len,"%lu",dec_val);

    status = OK;
    return status;
}


STATUS CommonUtilGetHttpUserAgentHeader(UBYTE *user_agent, USHORT length)
{
    STATUS        stat = ERROR;
    UBYTE         sw_version_str[MAX_HTTP_USER_AGENT_LENGTH] = {0};
    UBYTE         temp_str[VERSION_STRING_SIZE] = {0};
    char*         token_ptr = NULL;
    char*         p2str = NULL;
    STB_IDENTITY  identity = {0};
#ifdef SAFEC_LIB_SUPPORT
    errno_t       safec_status = EOK;
    rsize_t       temp_str_max = VERSION_STRING_SIZE;
    size_t        last_dot = 0;
#endif

    do
    {
        if(user_agent == NULL || length < MAX_HTTP_USER_AGENT_LENGTH)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader null param"));
            break;
        }

        if(f_is_user_agent_updated == TRUE)
        {
            stat = OK;
            snprintf(user_agent, MAX_HTTP_USER_AGENT_LENGTH, "%s", f_user_agent_with_stb_identity);
            COMN_DBG(("CommonUtilGetHttpUserAgentHeader reuse cached value user_agent_str[%s]",user_agent));
            break;
        }

        f_max_user_agent_attempts++;
        /* send default value in case of failure to parse the version string */
        snprintf(&f_user_agent_with_stb_identity , MAX_HTTP_USER_AGENT_LENGTH, HTTP_USER_AGENT_DEFAULT_VALUE);
        snprintf(user_agent, MAX_HTTP_USER_AGENT_LENGTH, "%s", f_user_agent_with_stb_identity);

        if((CLIENT_IsUserAgentWithSTBIdentityEnabled() == FALSE) ||
            (f_max_user_agent_attempts > MAX_USER_AGENT_CREATION_ATTEMPT))
        {
            stat = OK;
            f_is_user_agent_updated = TRUE;
            COMN_DBG(("CommonUtilGetHttpUserAgentHeader set default value user_agent_str[%s]",user_agent));
            break;
        }

        p2str = GetReceiverSwVersion();
        if( p2str == NULL )
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed in GetReceiverSwVersion"));
            break;
        }

#ifdef SAFEC_LIB_SUPPORT
        safec_status = strncpy_s((char *)&temp_str, (rsize_t)VERSION_STRING_SIZE, (const char *)p2str, (rsize_t)(VERSION_STRING_SIZE -1));
        if (safec_status != EOK)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed in strncpy_s"));
            break;
        }

        p2str = NULL;
        /* "@@ReceiverSw@ObjectVer@21.3.6.23(SFH1)#21.3.6.23.CTAP.21.3.7.8#NARMADA@BCM7271@PRODUCT@Dec 21 2021@"*/
        token_ptr = strtok_s((char *)&temp_str, &temp_str_max, (const char *)"@", &p2str);
        if (token_ptr == NULL)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed to get 1st token"));
            break;
        }

        token_ptr = strtok_s(NULL, &temp_str_max, (const char *)"@", &p2str);
        if (token_ptr == NULL)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed to get 2nd token"));
            break;
        }

        token_ptr = strtok_s(NULL, &temp_str_max, (const char *)"@", &p2str);
        if (token_ptr == NULL)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed to get 3rd token"));
            break;
        }

        p2str = NULL;
        temp_str_max = VERSION_STRING_SIZE;
        /* input sample - "21.3.6.23(SFH1)#21.3.6.23.CTAP.21.3.7.8#NARMADA" */
        token_ptr = strtok_s(token_ptr, &temp_str_max, (const char *)"#", &p2str);
        if (token_ptr == NULL)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed to get 4th token"));
            break;
        }

        token_ptr = strtok_s(NULL, &temp_str_max, (const char *)"#", &p2str);
        if (token_ptr == NULL)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed to get 5th token"));
            break;
        }

        p2str = NULL;
        temp_str_max = VERSION_STRING_SIZE;
        /* input sample - "21.3.6.23.CTAP.21.3.7.8" */
        token_ptr = strtok_s(token_ptr, &temp_str_max, (const char *)"C", &p2str);
        if (token_ptr == NULL)
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed to get 6th token"));
            break;
        }
        /* input sameple - "21.3.6.23."*/
        strncpy_s ((char*)&sw_version_str, (rsize_t)MAX_HTTP_USER_AGENT_LENGTH, (const char*) token_ptr, (rsize_t)(MAX_HTTP_USER_AGENT_LENGTH - FIXED_USER_AGENT_STR_LENGTH) );

        /* remove the last dot character */
        last_dot = strnlen_s((char *)&sw_version_str, (size_t)MAX_HTTP_USER_AGENT_LENGTH);
        if (last_dot > 0)
        {
            sw_version_str[(last_dot-1)] = '\0';
        }
#endif /* SAFEC_LIB_SUPPORT */

        if( OK != APIEnquireSTBIdentity(&identity))
        {
            COMN_ERROR_DBG(("CommonUtilGetHttpUserAgentHeader failed in APIEnquireSTBIdentity"));
            break;
        }

        /* TO DO - useragent format as configurable per project */
        snprintf(&f_user_agent_with_stb_identity, MAX_HTTP_USER_AGENT_LENGTH, "STB/HW_%.2X_%.2X_%.2X/SW_%s",
            identity.manufacturer_id, identity.hardware_id,
            identity.model_id, sw_version_str);
        snprintf(user_agent, MAX_HTTP_USER_AGENT_LENGTH, "%s", f_user_agent_with_stb_identity);

        COMN_DBG(("CommonUtilGetHttpUserAgentHeader final user_agent_str[%s]",user_agent));

        f_is_user_agent_updated = TRUE;
        stat = OK;
    } while(0);
    return stat;
}

