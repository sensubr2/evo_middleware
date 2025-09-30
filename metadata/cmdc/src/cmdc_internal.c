/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <memman_api.h>
#include <memman.h>
#include <systemutil_common.h>
#include <systemutil_ctx.h>
#include <systemconfig.h>
#include <string.h>

#include "cmdc_internal.h"
#include "cmdc_clientRegistration.h"
#include "cmdc_common_struct_pb.h"

#ifndef HEADEND_METADATA_CMDC_LEGACY
#include "cmdc_api_pb.h"
#include "cmdc_rcm.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_req_perf.h"
#include "cmdc_response_pb.h"
#else
#include "cmdc_api.h"
#include "cmdc_cache.h"
#endif

/*WP1968 SKIT PDL Authentication*/
#define     NUM_OF_SECURITY_SHEME              (((size_t)CMDC_SECURITY_SCHEME_LAST - (size_t)1))
#define     CMDC_END_OF_STRING                 0xFFFF
#define     CMDC_HOST_SERVER_START_STRING      "Host: "
#define     CMDC_SERVER_LOC_START_STRING       "http://"
#define     CMDC_SERVER_LOC_START_STRING_LEN   7
#define     CMDC_HOST_SERVER_START_STRING_LEN  6

#define CMDC_SPECIAL_CHAR_ENCODING_LEN         5U


/**
 * These characters are reserved by CMDC.
 */
#define IS_CMDC_RESERVED_CHAR(ch)       (\
             ('/' == (ch)) || \
             ('|' == (ch)) || \
             (',' == (ch)) || \
             ('!' == (ch)) \
             )


/* STBS platform changes for setting CMDC server location from middlewareconfig.ini file.
 * In defines.mk of enzps1 server location is defined as PROJECT_DEFINES+=PROJECT_DEFINED_CMDC_SERVER_LOCATION=g_cmdc_server
 */

#ifdef MHDK_STBS
extern char g_cmdc_server[255];
#endif

#ifdef PROJECT_DEFINED_CMDC_SERVER_LOCATION
static uint8_t                             *f_cmdcInternalServerLocation = (uint8_t *)PROJECT_DEFINED_CMDC_SERVER_LOCATION;
#else
static uint8_t                             *f_cmdcInternalServerLocation = NULL;
#endif

/* f_cmdcInternalServerLocation will have pointer to memory in CMDC C only if it is
 * set through CMDC_API_PB_SetServerLocation().If f_cmdcInternalServerLocation is set through PROJECT_DEFINED_CMDC_SERVER_LOCATION
 * then CMDC_FREE() will result into undefined behavior.So f_isServerLocationMalloc is set to 1 if f_cmdcInternalServerLocation
 * have memory allocated in CMDC C memory pool.
 */
static uint32_t f_isServerLocationMalloc = 0U;

static uint8_t *f_region_id = NULL;
static uint8_t *f_CMDC_catalogue_id = NULL;
static uint8_t *f_stb_id = NULL;
static uint8_t *f_household_id = NULL;
static uint8_t *f_security_scheme_auth_server = NULL;
static uint8_t  f_country_code[CMDC_ISO3166_COUNTRY_CODE_LEN+1] = {0};
static uint8_t *f_dev_version = NULL;

#ifndef HEADEND_METADATA_CMDC_LEGACY
static Cmdc_DeviceInfoConfigMask f_DeviceInfoConfigMask = CMDC_DEVICE_INFO_NOT_CONFIGURED;
#endif

MEMMAN_API_MemoryPoolHandle     *cmdcMemPoolHandle;
extern DIAG_LOG_uiSegmentId_t   cmdcDiagSegId;
SYSTEMUTIL_CTX_Context          cmdcSysUtilCtx;
SYSTEMUTIL_HDL_ClientID_t       cmdcClientId;

static void* Cmdc_CtxMalloc(uint32_t size);
static SYSTEM_STATUS Cmdc_CtxFree(void *ptr);
static int Cmdc_CtxPrintMsg(char *msg);
static int Cmdc_CtxPrintError(char *msg);

#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 

static SYSTEM_STATUS CMDC_SelfInitiatedCatalogueRequest(void);
void CMDC_API_ResponseSelfInitiatedCb(CMDC_API_Notify_Response_t *response);


static SYSTEM_STATUS CMDC_Check_VodPdlConversionNeeded(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_ReadIsEncodingNeededFromConfig(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_Set_Default_CatalogueId(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_Set_DrmSecurity_Type_From_Config(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_Configure_CatalogueIdUrlFormat(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_Configure_Availability_status(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_Set_ProtocolSpecificSystemLocator(const SYSTEMCONFIG_HANDLE *lConfigHandle);
static SYSTEM_STATUS CMDC_Get_Resolution_From_Config(const SYSTEMCONFIG_HANDLE *lConfigHandle);
#endif
void CMDC_Set_CatalogueIdFormat(uint32_t catalogueIdApiformat);
void CMDC_Set_DrmSchemeFormat(uint32_t drmScheme);




uint32_t g_CatalogueIdUrlFormat = CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID;
uint32_t g_DrmSchemeType        = CMDC_SECURITY_MODE_TYPE_NOT_DEFINED;	

static Cmdc_ProtocolSpecificsystemLocator f_cmdcSystemLocatorProtocol = CMDC_PROTOCOL_NOT_DEFINED;
static bool f_isVodPdlConversionNeeded = false;/*TODO: change description from static to extern in response_pb_helper */
static bool f_isCmdcEncodingNeeded = false;
static bool f_isCmdccatalougeOnboot = true;

extern Cmdc_Default_Media_Resolution_t g_default_media_resolution[CMDC_API_PB_MEDIA_TYPE_LAST];

extern SYSTEMUTIL_THR_Mutex_t              g_cmdcGlobalVariableMutex;
uint8_t *g_cookie[CMDC_COOKIE_TYPE_LAST];
CMDC_API_OfferCookieListener g_offerCookieListener ;
typedef struct
{
    uint8_t                *securitySchemeString;
    cmdc_security_scheme_t securityScheme;
} securitySchemeStruct;

static securitySchemeStruct g_securitySchemeTable[NUM_OF_SECURITY_SHEME] =
{
    {
        (uint8_t*)"DRM_SCHEME",
        (cmdc_security_scheme_t)CMDC_SECURITY_SCHEME_DRM
    },
    {
        (uint8_t*)"HTTP_DIGEST_SRP_SCHEME",
        (cmdc_security_scheme_t)CMDC_SECURITY_SCHEME_SRP
    }
};

static cmdc_entitledOfferListStruct f_cmdc_entitledOfferList = {0U,NULL};

static cmdc_security_scheme_t f_cmdc_securityScheme = CMDC_SECURITY_SCHEME_UNDEF;
static uint8_t                *f_cmdc_host_server   = NULL;

#ifdef CMDC_MEM_DBG
void * myMalloc(uint32_t size, char *funcName, int lnNum )
#else
void * myMalloc(uint32_t size)
#endif
{
#ifdef CMDC_MEM_DBG
    CMDC_FN_ENTRY("");
#endif
    char *ptr = NULL;
    ptr = MEMMAN_API_AllocStaticP(cmdcMemPoolHandle, size);
    if (ptr != NULL)
    {
        (void)memset(ptr, 0, (size_t)size);
    }
#ifdef CMDC_MEM_DBG
    CMDC_LOG_INFO(("memanalysis Malloc  ptr - 0x%x  size  %d funcName - %s lnNum -%d\n", ptr, size, funcName, lnNum));
#endif
    return ptr;
}

#ifdef CMDC_MEM_DBG

void* myRealloc(char *ptr, uint32_t newsize, char *funcName, int lnNum )
{
    CMDC_FN_ENTRY("");
    char *ptrNew = MEMMAN_API_ReallocStaticP(cmdcMemPoolHandle, (ptr), (newsize));
    CMDC_LOG_INFO(("memanalysis Free  ptr - 0x%x  funcName - %s lnNum -%d\n", ptr, funcName,lnNum));
    CMDC_LOG_INFO(("memanalysis Malloc  ptr - 0x%x  size - %d funcName - %s lnNum -%d\n", ptrNew, newsize, funcName, lnNum));
    return ptrNew;
}

void myFree(char *ptr, char *funcName, int lnNum )
{
    CMDC_FN_ENTRY("");
    CMDC_LOG_INFO(("memanalysis Free  ptr - 0x%x  funcName - %s lnNum -%d\n", ptr, funcName, lnNum));
    MEMMAN_API_FreeStaticP(cmdcMemPoolHandle, (ptr));
}

#endif


static void CMDC_setSecurityScheme(cmdc_security_scheme_t value);
static SYSTEM_STATUS CMDC_SetHostServer(const uint8_t *value);


extern void CMDC_setCurrentState(CMDC_API_AvailabilityStatus_t value);
extern void CMDC_getCurrentState(CMDC_API_AvailabilityStatus_t *value);

void CMDC_setSystemLocatorProtocol(Cmdc_ProtocolSpecificsystemLocator value)
{
    CMDC_FN_ENTRY("CMDC_setSystemLocatorProtocol");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        f_cmdcSystemLocatorProtocol = value;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_getSystemLocatorProtocol(Cmdc_ProtocolSpecificsystemLocator *value)
{
    CMDC_FN_ENTRY("CMDC_getSystemLocatorProtocol");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        *value = f_cmdcSystemLocatorProtocol;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_setStbId(const uint8_t *value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_setStbId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if( NULL != f_stb_id)
        {
            CMDC_FREE(f_stb_id);
            f_stb_id = NULL;
        }

        if( value != NULL)
        {
            lLen = strlen((char *)value);
            f_stb_id = CMDC_MALLOC((lLen + 1));

            if(NULL != f_stb_id)
            {
                memset(f_stb_id, 0, (size_t)(lLen + 1));
                strncpy((char *)f_stb_id, (char *)value, lLen);
                *(f_stb_id + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed for stb id"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(lStatus);

   return lStatus;
}

SYSTEM_STATUS CMDC_getStbId(uint8_t **value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getStbId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_stb_id)
        {
            lLen = strlen((char *)f_stb_id);

            *value = CMDC_MALLOC((lLen + 1U));
            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_stb_id, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lStatus;
}

void CMDC_freeStbId(void)
{

    CMDC_FN_ENTRY("CMDC_freeStbId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(NULL != f_stb_id)
        {
            CMDC_FREE(f_stb_id);
            f_stb_id = NULL;
        }
        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);
}

bool CMDC_IsClientInfoSet(void)
{
    bool lBool = false;

    CMDC_FN_ENTRY("CMDC_IsClientInfoSet");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if ((f_stb_id != NULL) && (f_household_id != NULL))
        {
            lBool =  true;
        }
        else
        {
            lBool =  false;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lBool;
}

SYSTEM_STATUS CMDC_setHouseHoldId(const uint8_t *value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_setHouseHoldId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if( NULL != f_household_id)
        {
            CMDC_FREE(f_household_id);
            f_household_id = NULL;
        }

        if( value != NULL)
        {
            lLen = strlen((char *)value);
            f_household_id = CMDC_MALLOC((lLen + 1));

            if( NULL != f_household_id)
            {
                memset(f_household_id, 0, (size_t)(lLen + 1));
                strncpy((char *)f_household_id, (char *)value, lLen);
                f_household_id[lLen] = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}



SYSTEM_STATUS CMDC_getHouseHoldId(uint8_t **value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getHouseHoldId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_household_id)
        {
            lLen = strlen((char *)f_household_id);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_household_id, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }
        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

    return lStatus;
}

void CMDC_freeHouseHoldId(void)
{

    CMDC_FN_ENTRY("CMDC_freeHouseHoldId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(NULL != f_household_id)
        {
            CMDC_FREE(f_household_id);
            f_household_id = NULL;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

}

void CMDC_FreeCmdcServerLocation(void)
{

    CMDC_FN_ENTRY("CMDC_FreeCmdcServerLocation");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if((f_isServerLocationMalloc) && (NULL != f_cmdcInternalServerLocation))
        {
            CMDC_FREE(f_cmdcInternalServerLocation);
            f_cmdcInternalServerLocation = NULL;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_setCmdcServerLocation(const uint8_t *value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t      str_size                = 0U;

    CMDC_FN_ENTRY("CMDC_setCmdcServerLocation");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(value)
        {
            if((f_isServerLocationMalloc) && (NULL != f_cmdcInternalServerLocation))
            {
                CMDC_FREE(f_cmdcInternalServerLocation);
            }

            f_cmdcInternalServerLocation = NULL;

            str_size = strlen((char *)value);
            f_cmdcInternalServerLocation = CMDC_MALLOC((str_size + 1U));

            if(f_cmdcInternalServerLocation)
            {
                memset(f_cmdcInternalServerLocation, 0, (str_size + 1U));
                f_isServerLocationMalloc = 1U;
                strncpy((char *)f_cmdcInternalServerLocation, (char *)value, str_size);
                f_cmdcInternalServerLocation[str_size] = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_setCmdcServerLocation Invalid value"));
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;

}

#if !defined (HEADEND_METADATA_CMDC_CMC) && !defined (BSKYB_SUPPORT_HEP_WITH_OIG)
bool CMDC_IsServerLocationSet(void)
{

    bool lBool = false;

    CMDC_FN_ENTRY("CMDC_IsServerLocationSet");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_cmdcInternalServerLocation)
        {
            lBool = true;
        }
        else
        {
            lBool = false;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

    return lBool;
}
#endif

SYSTEM_STATUS CMDC_getCmdcInternalServerLocation(uint8_t **value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getCmdcInternalServerLocation");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_cmdcInternalServerLocation)
        {
            lLen = strlen((char *)f_cmdcInternalServerLocation);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_cmdcInternalServerLocation, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

    return lStatus;
}


void CMDC_setIsVodPdlConversionNeeded(bool value)
{

    CMDC_FN_ENTRY("CMDC_setIsVodPdlConversionNeeded");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        f_isVodPdlConversionNeeded = value;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_getVodPdlConversionNeeded(bool *value)
{

    CMDC_FN_ENTRY("CMDC_getVodPdlConversionNeeded");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        *value = f_isVodPdlConversionNeeded;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_setIsCmdcEncodingNeeded(bool value)
{
    CMDC_FN_ENTRY("CMDC_setIsCmdcEncodingNeeded");

    f_isCmdcEncodingNeeded = value;

    CMDC_FN_EXIT(0);
}
void CMDC_setIsCatalougeOnbootNeeded(bool value)
{
    CMDC_FN_ENTRY("CMDC_setIsCmdcEncodingNeeded");

    f_isCmdccatalougeOnboot = value;

    CMDC_FN_EXIT(0);
}

void CMDC_getIsCmdcEncodingNeeded(bool *value)
{

    CMDC_FN_ENTRY("CMDC_getIsCmdcEncodingNeeded");

    *value = f_isCmdcEncodingNeeded;

    CMDC_FN_EXIT(0);
}

void CMDC_getIsCmdcCatalougeOnbootNeeded(bool *value)
{

    CMDC_FN_ENTRY("CMDC_getIsCmdcEncodingNeeded");

    *value = f_isCmdccatalougeOnboot;

    CMDC_FN_EXIT(0);
}


void CMDC_Reset_Host_Server_And_Security_Scheme(void)
{

    CMDC_FN_ENTRY("CMDC_Reset_Host_Server_And_Security_Scheme");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        f_cmdc_securityScheme = CMDC_SECURITY_SCHEME_UNDEF;
        f_cmdc_host_server    = NULL;
	

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_Acquire_Security_Scheme(cmdc_security_scheme_t *value)
{
    CMDC_FN_ENTRY("CMDC_Acquire_Security_Scheme");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        *value = f_cmdc_securityScheme;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

}

static void CMDC_setSecurityScheme(cmdc_security_scheme_t value)
{
    CMDC_FN_ENTRY("CMDC_setSecurityScheme");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        f_cmdc_securityScheme = value;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_GetHostServer(uint8_t **value)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_GetHostServer");

    if (SYSTEMUTIL_THR_MutexLock( &g_cmdcGlobalVariableMutex ) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_cmdc_host_server)
        {
            lLen = strlen((char *)f_cmdc_host_server);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_cmdc_host_server, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

    return lStatus;
}

static SYSTEM_STATUS CMDC_SetHostServer(const uint8_t *value)
{
    SYSTEM_STATUS   lStatus =  CMDC_API_STATUS_FAILED;
    uint32_t        lStrLen = 0U;

    CMDC_FN_ENTRY("CMDC_SetHostServer");

    if (SYSTEMUTIL_THR_MutexLock( &g_cmdcGlobalVariableMutex ) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(value)
        {
            if( NULL != f_cmdc_host_server)
            {
                CMDC_FREE(f_cmdc_host_server);
                f_cmdc_host_server = NULL;
            }

            lStrLen = strlen((char *)value);

            f_cmdc_host_server = CMDC_MALLOC( (lStrLen + 1) );

            if( f_cmdc_host_server )
            {
                memset(f_cmdc_host_server, 0, (size_t)(lStrLen + 1));
                strncpy((char *)f_cmdc_host_server, (char *)value, (size_t)lStrLen);
                f_cmdc_host_server[lStrLen] = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
               CMDC_LOG_ERROR(("CMDC_MALLOC failed for f_cmdc_host_server"));
               lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock( &g_cmdcGlobalVariableMutex ) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

void CMDC_Server_Location_Tokens_Free(uint8_t **serv_tokens, uint32_t num_of_tokens)
{
    uint32_t loop_var = 0U;

    CMDC_FN_ENTRY("CMDC_Server_Location_Tokens_Free");

    if(!(serv_tokens) || !(num_of_tokens))
    {
        CMDC_LOG_ERROR(("CMDC_Server_Location_Tokens_Free  Invalid  Parameter"));
    }
    else
    {
        for(loop_var = 0U; loop_var < num_of_tokens; loop_var++ )
        {
            if(serv_tokens[loop_var])
            {
                CMDC_FREE(serv_tokens[loop_var]);
                serv_tokens[loop_var] = NULL;
            }
        }
        CMDC_FREE(serv_tokens);
        serv_tokens = NULL;
    }
    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_getRegionId(uint8_t **value)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getRegionId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_region_id)
        {
            lLen = strlen((char *)f_region_id);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_region_id, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lStatus;
}

SYSTEM_STATUS CMDC_setRegionId(const uint8_t *value)
{

    SYSTEM_STATUS   lStatus =  CMDC_API_STATUS_FAILED;
    uint32_t        lStrLen = 0U;

    CMDC_FN_ENTRY("CMDC_setRegionId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(value)
        {

            lStrLen = strlen((char *) value);

            if(lStrLen)
            {
                if(NULL != f_region_id)
                {
                    CMDC_FREE(f_region_id);
                    f_region_id = NULL;
                }

                f_region_id = CMDC_MALLOC((lStrLen + 1));

                if(f_region_id)
                {
                    memset(f_region_id, 0, (size_t)(lStrLen + 1));
                    strncpy((char *)f_region_id, (char *)value, (size_t)lStrLen);
                    f_region_id[lStrLen] = (uint8_t)'\0';
                    lStatus = CMDC_API_STATUS_OK;
                }
                else
                {
                   CMDC_LOG_ERROR(("CMDC_MALLOC failed for f_region_id"));
                   lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lStatus;
}

SYSTEM_STATUS CMDC_getCatalogueId(uint8_t **value)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getCatalogueId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_CMDC_catalogue_id)
        {
            lLen = strlen((char *)f_CMDC_catalogue_id);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_CMDC_catalogue_id, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lStatus;
}

SYSTEM_STATUS CMDC_setCatalogueId(const uint8_t *value)
{

    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lStrLen = 0U;

    CMDC_FN_ENTRY("CMDC_setCatalogueId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(value)
        {

            lStrLen = strlen((char *)value);

            if(lStrLen)
            {
                if(NULL != f_CMDC_catalogue_id)
                {
                    CMDC_FREE(f_CMDC_catalogue_id);
                    f_CMDC_catalogue_id = NULL;
                }

                f_CMDC_catalogue_id = CMDC_MALLOC((lStrLen + 1));

                if(f_CMDC_catalogue_id)
                {
                    memset(f_CMDC_catalogue_id, 0, (size_t)(lStrLen + 1));
                    strncpy((char *)f_CMDC_catalogue_id, (char *)value, (size_t)lStrLen);
                    f_CMDC_catalogue_id[lStrLen] = (uint8_t)'\0';
                    lStatus = CMDC_API_STATUS_OK;
                }
                else
                {
                   CMDC_LOG_ERROR(("CMDC_MALLOC failed for f_cmdc_host_server"));
                   lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);
   return lStatus;
}



SYSTEM_STATUS CMDC_setSecuritySchemeAndAuthServer(const uint8_t *value)
{

    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lStrLen = 0U;

    CMDC_FN_ENTRY("CMDC_setSecuritySchemeAndAuthServer");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(value)
        {

            lStrLen = strlen((char *)value);

            if(lStrLen)
            {
                if(NULL != f_security_scheme_auth_server)
                {
                    CMDC_FREE(f_security_scheme_auth_server);
                    f_security_scheme_auth_server = NULL;
                }

                f_security_scheme_auth_server = CMDC_MALLOC((lStrLen + 1));

                if(f_security_scheme_auth_server)
                {
                    memset(f_security_scheme_auth_server, 0, (size_t)(lStrLen + 1));
                    strncpy((char *)f_security_scheme_auth_server, (char *)value, (size_t)lStrLen);
                    f_security_scheme_auth_server[lStrLen] = (uint8_t)'\0';
                    lStatus = CMDC_API_STATUS_OK;
                }
                else
                {
                   CMDC_LOG_ERROR(("CMDC_MALLOC failed for f_cmdc_host_server"));
                   lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);
   return lStatus;
}


SYSTEM_STATUS CMDC_getSecuritySchemeAndAuthServer(uint8_t **value)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getSecuritySchemeAndAuthServer");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_security_scheme_auth_server)
        {
            lLen = strlen((char *)f_security_scheme_auth_server);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                memset(*value, 0U, (size_t)(lLen + 1U));
                strncpy((char *)(*value), (char *)f_security_scheme_auth_server, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lStatus;
}


void CMDC_freeSecuritySchemeAndAuthServer(void)
{
    CMDC_FN_ENTRY("CMDC_freeSecuritySchemeAndAuthServer");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_security_scheme_auth_server != NULL)
        {
            CMDC_FREE(f_security_scheme_auth_server);
            f_security_scheme_auth_server = NULL;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);
}


void CMDC_freeRegionId(void)
{
    CMDC_FN_ENTRY("CMDC_freeRegionId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_region_id != NULL)
        {
            CMDC_FREE(f_region_id);
            f_region_id = NULL;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

}

void CMDC_freeCatalogueId(void)
{
    CMDC_FN_ENTRY("CMDC_freeCatalogueId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_CMDC_catalogue_id != NULL)
        {
            CMDC_FREE(f_CMDC_catalogue_id);
            f_CMDC_catalogue_id = NULL;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_getCountryCode(uint8_t *countryCode)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_getCountryCode");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(strcmp((char *)f_country_code, ""))
        {
            strcpy((char *)countryCode, (char *)f_country_code);
            lStatus = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(lStatus);
   return lStatus;
}

SYSTEM_STATUS CMDC_setCountryCode(const uint8_t *countryCode)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_setCountryCode");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(countryCode)
        {
            strncpy((char *)f_country_code, (char *)countryCode, CMDC_ISO3166_COUNTRY_CODE_LEN);
            f_country_code[CMDC_ISO3166_COUNTRY_CODE_LEN] = '\0';
            lStatus = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(lStatus);
   return lStatus;
}

SYSTEM_STATUS CMDC_getVersion(uint8_t **value)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint32_t      lLen = 0U;

    CMDC_FN_ENTRY("CMDC_getVersion");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(f_dev_version)
        {
            lLen = strlen((char *)f_dev_version);

            *value = CMDC_MALLOC((lLen + 1U));

            if(*value)
            {
                strncpy((char *)(*value), (char *)f_dev_version, lLen);
                *(*value + lLen) = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

   return lStatus;
}

SYSTEM_STATUS CMDC_setVersion(const uint8_t *version)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t      lStrLen = 0U;

    CMDC_FN_ENTRY("CMDC_setVersion");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(version)
        {
            lStrLen = strlen((char *)version);

            if(lStrLen)
            {
                if(NULL != f_dev_version)
                {
                    CMDC_FREE(f_dev_version);
                    f_dev_version = NULL;
                }

                f_dev_version = CMDC_MALLOC((lStrLen + 1));

                if(f_dev_version)
                {
                    strncpy((char *)f_dev_version, (char *)version, (size_t)lStrLen);
                    f_dev_version[lStrLen] = (uint8_t)'\0';
                    lStatus = CMDC_API_STATUS_OK;
                }
                else
                {
                   CMDC_LOG_ERROR(("CMDC_MALLOC failed for f_dev_version"));
                   lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(lStatus);
   return lStatus;
}

void CMDC_freeDeviceVersion(void)
{
    CMDC_FN_ENTRY("CMDC_freeDeviceVersion");

    if(SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_dev_version != NULL)
        {
            CMDC_FREE(f_dev_version);
            f_dev_version = NULL;
        }
        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_resetCountryCode(void)
{
    CMDC_FN_ENTRY("CMDC_resetCountryCode");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        memset(f_country_code, 0, sizeof(f_country_code));

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void * CMDC_IntToPtr(uint32_t inUInt)
{
    CMDC_PTR_TO_INT_CONVESION_STRUCT ptrConv = { 0U };
    ptrConv.int_mem= inUInt;
    return ptrConv.ptr_mem;
}


SYSTEM_STATUS Cmdc_MemoryPoolInit(void)
{
    uint8_t                 poolName[MEMMAN_API_MAX_POOL_NAME_LEN] = "";
    uint32_t                poolNameLen = MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t                poolSize = 0U, poolFlags = 0U;
    SYSTEMCONFIG_HANDLE     configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS           status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_MemoryPoolInit");

    if (SYSTEMCONFIG_OpenFile(CMDC_CONFIG_FILENAME, &configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_FATAL(("Cannot open config file"));
    }
    else if (SYSTEMCONFIG_GetStringValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_NAME", &poolNameLen, (char *)poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_FATAL(("Cannot read pool name"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_SIZE", &poolSize) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_FATAL(("Cannot read pool size"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_FLAGS", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_FATAL(("Cannot read pool flags"));
    }
    else if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_FATAL(("Cannot close config file"));
    }
    else
    {
        status = MEMMAN_API_MemoryPoolCreateP(&cmdcMemPoolHandle,
                                              (char *)poolName,
                                              poolFlags,
                                              NULL,
                                              poolSize,
                                              MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                              0U);
        if ((status != MEMMAN_API_STATUS_OK) && (status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            status = CMDC_API_STATUS_FAILED;
        }
        else
        {
            CMDC_LOG_INFO(("Memory pool successfully initialized poolSize = %u, cmdcMemPoolHandle = %0x", poolSize, cmdcMemPoolHandle));
            status = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_MemoryPoolDestroy(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_MemoryPoolDestroy");

    if (MEMMAN_API_MemoryPoolDestroyP(cmdcMemPoolHandle) != MEMMAN_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Memory pool successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_DataStrucInit(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_DataStrucInit");

    if (SYSTEMUTIL_CTX_ContextCreate(&cmdcSysUtilCtx,
                                     Cmdc_CtxMalloc,
                                     Cmdc_CtxFree,
                                     Cmdc_CtxPrintMsg,
                                     Cmdc_CtxPrintError) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise context"));
    }
    else if (Cmdc_ClientHandleInit() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ClientHandleInit failed"));
    }
    else if (Cmdc_ClientListCreate() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ClientListInit failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Data structures successfully initialized"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_DataStrucTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_DataStrucTerm");

    if (Cmdc_ClientListDestroy() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ClientListDestroy failed"));
    }
    else if (Cmdc_ClientHandleTerm() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ClientHandleTerm failed"));
    }
    else if (SYSTEMUTIL_CTX_ContextDestroy(cmdcSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed"));
    }
    else
    {
        CMDC_freeStbId();
        CMDC_freeHouseHoldId();

        CMDC_LOG_INFO(("Data structures successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_HandleInit(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HandleInit");

    if(SYSTEMUTIL_HDL_Init() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_HDL_Init failed"));
    }
    else if(SYSTEMUTIL_HDL_CreateClient(&cmdcClientId, cmdcSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_HDL_CreateClient failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Handle successfully initialized"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_HandleTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HandleTerm");

    if(SYSTEMUTIL_HDL_DestroyClient(cmdcClientId) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_HDL_DestroyClient failed"));
    }
    else if(SYSTEMUTIL_HDL_Term() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_HDL_Term failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Handle successfully terminated"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_HandleCreate(void *object, SYSTEMUTIL_HDL_Handle_t *handle)
{
    SYSTEM_STATUS               status  = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     lHandle = SYSTEMUTIL_INVALID_HANDLE;

    CMDC_FN_ENTRY("Cmdc_HandleCreate");

    if(SYSTEMUTIL_HDL_Create(cmdcClientId, object, &lHandle) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_HDL_Create failed"));
    }
    else
    {
        *handle = lHandle;
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_HandleDestroy(SYSTEMUTIL_HDL_Handle_t handle)
{
    SYSTEM_STATUS               status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HandleDestroy");

    if(SYSTEMUTIL_HDL_Destroy(handle) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_HDL_Create failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ListCreate(SYSTEMUTIL_DLIST_List_t *listHdl, SYSTEMUTIL_DLIST_Count_t listSize)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ListCreate");

    if (SYSTEMUTIL_DLIST_Init() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Init failed"));
    }
    else if (SYSTEMUTIL_DLIST_Create(listHdl, cmdcSysUtilCtx, listSize) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ListDestroy(SYSTEMUTIL_DLIST_List_t listHdl)
{
    SYSTEM_STATUS   status      = CMDC_API_STATUS_FAILED;
    bool            listEmpty   = false;

    CMDC_FN_ENTRY("Cmdc_ListDestroy");

    if (SYSTEMUTIL_DLIST_IsEmpty(listHdl, &listEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (listEmpty == true)
        {
            if (SYSTEMUTIL_DLIST_Destroy(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
            }
            else
            {
                status = CMDC_API_STATUS_OK;
            }
        }
        else
        {
            if (SYSTEMUTIL_DLIST_DestroyNodes(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_DestroyNodes failed"));
            }
            else if (SYSTEMUTIL_DLIST_Destroy(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
            }
            else
            {
                status = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}


static void* Cmdc_CtxMalloc(uint32_t size)
{
    return CMDC_MALLOC(size);
}

static SYSTEM_STATUS Cmdc_CtxFree(void *ptr)
{
    CMDC_FREE(ptr);
    ptr = NULL;
    return CMDC_API_STATUS_OK;
}

static int Cmdc_CtxPrintMsg(char *msg)
{
    CMDC_FN_ENTRY("Cmdc_ThreadPrintMsg");

    /* Stops lint complaining about const */
    msg = msg;

    CMDC_LOG_ERROR(("%s", msg));
    CMDC_FN_EXIT(0);
    return 0;
}

static int Cmdc_CtxPrintError(char *msg)
{
    CMDC_FN_ENTRY("Cmdc_ThreadPrintError");

    /* Stops lint complaining about const */
    msg = msg;

    CMDC_LOG_ERROR(("%s", msg));
    CMDC_FN_EXIT(0);
    return 0;
}


SYSTEM_STATUS Cmdc_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string)
{
    SYSTEM_STATUS   lStatus         = CMDC_API_STATUS_FAILED;
    uint32_t        lBytelength     = 0U, lActualLength = 0U;
    uint8_t         *lStr           = NULL;

    CMDC_FN_ENTRY("Cmdc_GetStringFromHandle");

    if (SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_LOG_WARN(("SYSTEMSTRING_GetByteLength failed"));
    }
    else if ((lStr = (uint8_t*)CMDC_MALLOC(lBytelength + 1U)) == NULL)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed size = %d", (lBytelength + 1U)));
    }
    else if(0U != lBytelength)
    {
        if (SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, lBytelength, &lActualLength, lStr) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
            CMDC_FREE(lStr);
            lStr = NULL;
        }
        else
        {
            lStatus = CMDC_API_STATUS_OK;
        }
    }
    else
    {
        lStatus = CMDC_API_STATUS_OK;
    }

    if((CMDC_API_STATUS_OK == lStatus) && (NULL  != lStr))
    {
        *(lStr + lActualLength) = (uint8_t)'\0';
        *string = lStr;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_HandleInitFailure(CMDC_INIT_Failures_t initFailure)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_HandleInitFailure");

    switch (initFailure)
    {
        case CMDC_COMMUNICATION_INIT_FAILURE:
            if (Cmdc_DataStrucTerm() != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_DataStrucTerm failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_DATASTRUCTURE_INIT_FAILURE:
            if (Cmdc_MemoryPoolDestroy() != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_MemoryPoolDestroy failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_MEMORYPOOL_INIT_FAILURE:
            if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_Term failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_SYSTEMLOCATOR_INIT_FAILURE:
            if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_Term failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_SYSTEMSTRING_INIT_FAILURE:
            if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("MEMMAN_API_Term failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_MEMMAN_INIT_FAILURE:
            if (DIAG_LOG_UnregisterTraceSegment(cmdcDiagSegId) != DIAG_LOG_STATUS_SUCCESS)
            {
                CMDC_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_DIAG_REGISTER_FAILURE:
            if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
            {
                CMDC_LOG_ERROR(("DIAG_LOG_Term failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            break;

        default:
            CMDC_LOG_ERROR(("Failure condition not handled"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

cmdc_security_scheme_t CMDC_Get_Security_Scheme(const uint8_t *server_string)
{
    cmdc_security_scheme_t    sec_scheme    = CMDC_SECURITY_SCHEME_UNDEF;
    uint32_t                  uiCounter     = 0U;

    CMDC_FN_ENTRY("CMDC_Get_Security_Scheme");

    for(uiCounter = 0U; uiCounter < (uint32_t)NUM_OF_SECURITY_SHEME; ++uiCounter)
    {
        if(strstr((char *)server_string, (char *)g_securitySchemeTable[uiCounter].securitySchemeString))
        {
            sec_scheme = g_securitySchemeTable[uiCounter].securityScheme;
            CMDC_LOG_INFO(("Security Scheme is %s", g_securitySchemeTable[uiCounter].securitySchemeString));
            break;
        }
    }

    CMDC_FN_EXIT(sec_scheme);
    return sec_scheme;
}


/* If no delimeter is found the whole string will be copied */

uint8_t **CMDC_Get_Server_Location_Tokens(const uint8_t *string, uint32_t *num_tokens,
                                          uint8_t delimeter)
{
    uint32_t    loop_var         = 0U;
    uint8_t     **tokens         = NULL;
    uint32_t    str_index        = 0U;
    uint8_t     *sing_token      = NULL;
    uint32_t    relative_index   = 0U;
    uint32_t    uiSize           = 0U;

    CMDC_FN_ENTRY("CMDC_Get_Server_Location_Tokens");

    for(loop_var = 0U; str_index != (uint32_t)CMDC_END_OF_STRING; loop_var++)
    {
        uiSize = (loop_var + 1U) * sizeof(*tokens);
        tokens = (uint8_t **)CMDC_REALLOC(tokens, uiSize);
        if(!tokens )
        {
            CMDC_LOG_ERROR(("CMDC_Get_Server_Location_Tokens malloc failed"));
            break;
        }
        else if((sing_token = CMDC_Get_Individual_Token(&string[relative_index], delimeter, &str_index)) != NULL)
        {
            tokens[loop_var] = sing_token;
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_Get_Server_Location_Tokens Invalid Token"));
            break;
        }
        relative_index += str_index;
    }
    *num_tokens = loop_var;
    CMDC_FN_EXIT(tokens);
    return tokens;
}

/* Freeing the string is the responsibilty of the caller */

uint8_t *CMDC_Get_Individual_Token(const uint8_t *string, uint8_t delimeter,uint32_t *str_index)
{
    uint8_t      *str_token    = NULL;
    uint32_t     loop_var      = 0U;
    uint8_t      token_flag    = 0U;

    CMDC_FN_ENTRY("CMDC_Get_Individual_Token");

    for(loop_var = 0U; string[loop_var]; loop_var++)
    {
        if(string[loop_var] == delimeter)
        {
            token_flag = 1U;
            break;
        }
    }
    do
    {
        if(loop_var)
        {
            str_token = CMDC_MALLOC((loop_var + 1U));
            if(!str_token)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                break;
            }
            memcpy(str_token, string, (size_t)loop_var);
            str_token[loop_var] = (uint8_t)'\0';
            if(token_flag)
            {
                *str_index = loop_var + 1U;
            }
            else
            {
                *str_index = (uint32_t)CMDC_END_OF_STRING;
            }
        }
    }while(0);

    CMDC_FN_EXIT(str_token);
    return str_token;
}

SYSTEM_STATUS CMDC_Update_Auth_Server(const uint8_t    *serv_token)
{
    uint8_t          **auth_server_tokens               = NULL;
    uint32_t         num_tokens                         = 0U;
    SYSTEM_STATUS    lStatus                            = CMDC_API_STATUS_FAILED;
    uint32_t         uiSize                             = 0U;
    uint8_t          *lServerLocation                   = NULL;

    CMDC_FN_ENTRY("CMDC_Update_Auth_Server");
    auth_server_tokens = CMDC_Get_Server_Location_Tokens(serv_token, &num_tokens, (uint8_t)'=');
    if(num_tokens == 2U)
    {
        if(auth_server_tokens[1])
        {
            if(strstr((char *)auth_server_tokens[1], CMDC_SERVER_LOC_START_STRING))
            {
                    lStatus = CMDC_setCmdcServerLocation(auth_server_tokens[1]);
            }
            else
            {
                uiSize = (strlen((char *)auth_server_tokens[1]) + 8U);
                lServerLocation = CMDC_MALLOC((size_t)uiSize);
                if(lServerLocation)
                {
                    memset(lServerLocation, 0, (size_t)uiSize);
                    strncpy((char *)lServerLocation, CMDC_SERVER_LOC_START_STRING, (size_t)CMDC_SERVER_LOC_START_STRING_LEN);
                    *(lServerLocation + strlen(CMDC_SERVER_LOC_START_STRING)) = (uint8_t)'\0';
                    strcat((char *)lServerLocation, (char *)auth_server_tokens[1]);
                    lStatus = CMDC_setCmdcServerLocation(lServerLocation);
                    CMDC_FREE(lServerLocation);
                }
                else
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed for CMDC_Update_Auth_Server"));
                }
            }
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_Update_Security_Scheme Invalid Token"));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_Update_Security_Scheme expected 2 tokens for auth server"));
    }
    (void)CMDC_Server_Location_Tokens_Free(auth_server_tokens, num_tokens);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_Update_Host_Server(const uint8_t *host_string)
{
    SYSTEM_STATUS    lStatus                        = CMDC_API_STATUS_FAILED;
    uint32_t         str_size                       = 0U;
    uint32_t         size_http                      = 0U;
    uint32_t         size_temp                      = 0U;
    uint8_t *        l_host_string                  = NULL;
    int8_t *         l_next_str_val                 = NULL;
    uint8_t          *lCmdcHostServer               = NULL;

    CMDC_FN_ENTRY("CMDC_Update_Host_Server");

    str_size = (uint32_t)(strlen((char *)host_string));
    size_http = (uint32_t)(strlen(CMDC_SERVER_LOC_START_STRING));

    if(strstr((char *)host_string, CMDC_SERVER_LOC_START_STRING))
    {
        size_temp = (str_size - size_http) + 1U;
        l_host_string = CMDC_MALLOC(size_temp);
        if(l_host_string)
        {
            memset(l_host_string, 0, (size_t)size_temp);
            size_temp = size_temp - 1U;
            l_next_str_val = (int8_t *)host_string + size_http;
            strncpy((char *)l_host_string, (const char *)(l_next_str_val), (size_t)size_temp);
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        }
    }
    else
    {
        size_temp = str_size + 1U;
        l_host_string = CMDC_MALLOC(size_temp);
        if(l_host_string)
        {
            memset(l_host_string, 0, (size_t)size_temp);
            size_temp = size_temp - 1U;
            strncpy((char *)l_host_string, (const char *)host_string, (size_t)(size_temp));
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        }
    }

    if(l_host_string)
    {
        str_size = (uint32_t)(strlen((char *)l_host_string) + 7U);
        lCmdcHostServer = CMDC_MALLOC(str_size);
        if(lCmdcHostServer)
        {
            memset(lCmdcHostServer, 0, (size_t)str_size);
            strncpy((char *)lCmdcHostServer, CMDC_HOST_SERVER_START_STRING, (size_t)CMDC_HOST_SERVER_START_STRING_LEN);
            *(lCmdcHostServer + strlen(CMDC_HOST_SERVER_START_STRING)) = (uint8_t)'\0';
            strcat((char *)lCmdcHostServer, (char *)l_host_string);
            CMDC_LOG_INFO(("CMDC Host server string is %s", lCmdcHostServer));
            lStatus = CMDC_SetHostServer( lCmdcHostServer );
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        }
        CMDC_FREE(l_host_string);
        l_host_string = NULL;
        CMDC_FREE(lCmdcHostServer);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_Update_Security_Scheme(cmdc_security_scheme_t sec_scheme)
{
    SYSTEM_STATUS    lStatus                        = CMDC_API_STATUS_FAILED;
    uint8_t          **serv_tokens                  = NULL;
    uint8_t          **serv_tokens_auth             = NULL;
    uint32_t         num_tokens                     = 0U;
    uint8_t          *lServerLocation               = NULL;
    uint32_t         num_tokens_auth                = 0U;

    CMDC_FN_ENTRY("CMDC_Update_Security_Scheme");

    CMDC_setSecurityScheme(sec_scheme);

    if(CMDC_API_STATUS_OK == CMDC_getCmdcInternalServerLocation(&lServerLocation))
    {
        switch(sec_scheme)
        {
            case CMDC_SECURITY_SCHEME_DRM :
                CMDC_LOG_INFO(("DRM security Scheme"));
				serv_tokens = CMDC_Get_Server_Location_Tokens(lServerLocation, &num_tokens, (uint8_t)'?');
                if(num_tokens ==  2U)
                {
                	lStatus = CMDC_setCmdcServerLocation(serv_tokens[0]);
					lStatus = CMDC_setSecuritySchemeAndAuthServer(serv_tokens[1]);
                }
                else
                {
                    CMDC_LOG_ERROR(("CMDC_Update_Security_Scheme Token expected is 2 for CMDC_SECURITY_SCHEME_DRM"));
                }
                (void)CMDC_Server_Location_Tokens_Free(serv_tokens, num_tokens);
                break;

            case CMDC_SECURITY_SCHEME_SRP :
                serv_tokens = CMDC_Get_Server_Location_Tokens(lServerLocation,&num_tokens,(uint8_t)'?');
				
                if(num_tokens == 2U)
                {
                	if( serv_tokens[0] && serv_tokens[1])
                    {
                        lStatus = CMDC_Update_Host_Server(serv_tokens[0]);
                        if(CMDC_API_STATUS_OK == lStatus)
                        {
                            serv_tokens_auth = CMDC_Get_Server_Location_Tokens(lServerLocation,&num_tokens_auth,(uint8_t)'&');
                            if(num_tokens_auth == 2U)
                            {
                                if(serv_tokens_auth[0] && serv_tokens_auth[1])
                                {
                                    lStatus = CMDC_Update_Auth_Server(serv_tokens_auth[1]);
                                }
                                else
                                {
                                    lStatus = CMDC_API_STATUS_FAILED;
                                }
                            }
                            else
                            {
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("CMDC_Update_Host_Server failed"));
                        }
                    }
                    else
                    {
                        CMDC_LOG_ERROR(("CMDC_Update_Security_Scheme Invalid Tokens"));
                    }
                }
                else
                {
                    CMDC_LOG_ERROR(("CMDC_Update_Security_Scheme Token expected is 2 for  CMDC_SECURITY_SCHEME_SRP"));
                }
                (void)CMDC_Server_Location_Tokens_Free(serv_tokens, num_tokens);
                (void)CMDC_Server_Location_Tokens_Free(serv_tokens_auth, num_tokens_auth);
                break;

            default :
                CMDC_LOG_ERROR(("Unknown Security Scheme"));
                break;
        }

        CMDC_FREE(lServerLocation);

    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC Failed"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
static SYSTEM_STATUS CMDC_SelfInitiatedCatalogueRequest(void)
{
    SYSTEM_STATUS                       retStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Handle             request_handle ;
    CMDC_API_Config_Parameter_Name_t    configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t    configPropValue;

    CMDC_FN_ENTRY("CMDC_SelfInitiatedCatalogueRequest");

    configPropValue.reqId       =  CMDC_API_RETRIEVAL_TYPE_CATALOGUE;
    configPropValue.callback    =  CMDC_API_ResponseSelfInitiatedCb;
    configPropValue.prop_set_id = NULL;
    configPropValue.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;

    if(CMDC_RCM_Create_Request_Handle(0U, &request_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Create_RequestHandle failed"));
    }
    else if(CMDC_Configure_Request(request_handle, configPropName, &configPropValue) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Configure_Request failed"));
        CMDC_RCM_Request_Destroy(request_handle);
    }
    else if(CMDC_Perform_Request(request_handle) !=  CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_Request_Perfomer_Request_Perform failed"));
        CMDC_RCM_Request_Destroy(request_handle);
    }
    else
    {
        retStatus = CMDC_API_STATUS_OK;
        CMDC_LOG_INFO(("CMDC Self Initiated Catalogue request successfully send"));
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

/* CMDC-C is  self initiating the callback for Catalogue - which is usualy driven by Clients */

void CMDC_API_ResponseSelfInitiatedCb(CMDC_API_Notify_Response_t *response)
{
    CMDC_API_Object_Handle  catalogueIdObject = {0};
    uint32_t                numElements = 1U, numCatalogueId = 1U;
    SYSTEMSTRING_Handle     propertyValue = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 *catalogueId = NULL;

    CMDC_FN_ENTRY("CMDC_API_ResponseSelfInitiatedCb");

    response = response;

    if((response->responseType != CMDC_API_RETRIEVAL_TYPE_CATALOGUE) || (response->status != CMDC_API_STATUS_OK))
    {
        CMDC_LOG_ERROR(("Wrong retreival type and the status is wrong -> %d",response->status));
    }
    else
    {
        CMDC_LOG_INFO(("Response successfully received"));
        if(CMDC_API_Get_PropertyObject(response->response_handle,
                                       CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT,
                                       0U, &numElements, &catalogueIdObject) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT object not retreived"));
        }
        else if(CMDC_API_Create_PropertyString(catalogueIdObject,
                                               CMDC_API_PROPERTY_CATALOGUE_S_ID,
                                               0U, &numCatalogueId, &propertyValue) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_API_PROPERTY_CATALOGUE_S_ID  not retreived"));
        }
        else if(Cmdc_GetStringFromHandle(propertyValue, &catalogueId) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle for catalogue string failed"));
            SYSTEMSTRING_Destroy(propertyValue);
        }
        else
        {
            if(CMDC_setCatalogueId(catalogueId) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_setCatalogueId failed"));
            }
            else
            {
                CMDC_LOG_INFO(("Catalogue id %s is set", catalogueId));
            }
            CMDC_FREE(catalogueId);
            SYSTEMSTRING_Destroy(propertyValue);
        }
    }

    /* Destroying the request and response */
    if(CMDC_Destroy_Request(response->request_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_Destroy_Request failed"));
    }

    if(response->response_handle != 0U)
    {
        if(CMDC_ResponseMgr_Response_Destroy(response->response_handle) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ResponseMgr_Response_Destroy failed"));
        }
    }
    CMDC_FN_EXIT(0);
}


/*
 * system configuration is been read for multiple value checks
 * which are project specific configuration for [CMDC-C]
 */
typedef SYSTEM_STATUS (*read_configuration_file)(const SYSTEMCONFIG_HANDLE *lConfigHandle);


static SYSTEM_STATUS CMDC_Configure_CatalogueIdUrlFormat(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{

    CMDC_FN_ENTRY("CMDC_Configure_CatalogueIdUrlFormat");

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(*lConfigHandle,
                                                              "CATALOGUE_ID_API",
                                                              "URL_FORMAT",
                                                              &g_CatalogueIdUrlFormat))
    {

        CMDC_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue failed"));
    }

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}



static SYSTEM_STATUS CMDC_Set_DrmSecurity_Type_From_Config(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
	
		CMDC_FN_ENTRY("CMDC_Set_DrmSecurity_Type_From_Config");
	
		if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(*lConfigHandle,
																  "DRM_SECURITY_MODE",
																  "DRM_TYPE",
																  &g_DrmSchemeType))
		{
	
			CMDC_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue failed for DRM Security type "));
		}
	
		CMDC_FN_EXIT(CMDC_API_STATUS_OK);
		return CMDC_API_STATUS_OK;

}


static SYSTEM_STATUS CMDC_Set_Default_CatalogueId(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
   SYSTEM_STATUS status = CMDC_API_STATUS_OK;
   uint32_t maximum_length = CATALOGUE_ID_MAX_LENGTH;
   uint8_t temp_CMDC_catalogue_id[CATALOGUE_ID_MAX_LENGTH] = "";

   CMDC_FN_ENTRY("CMDC_set_Default_CatalogueId");

   if(SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(*lConfigHandle,
                                                           (char*)"SET_CATALOGUE_ID",
                                                           (char*)"DEFAULT_CATALOGUE_ID",
                                                           (uint32_t*)&maximum_length,
                                                           (char*)temp_CMDC_catalogue_id))

   {

        CMDC_setCatalogueId(temp_CMDC_catalogue_id);
        CMDC_LOG_INFO(("catalogue id from config file %s  is set", temp_CMDC_catalogue_id));
        status = CMDC_API_STATUS_OK;
   }
   CMDC_FN_EXIT(status);
   return status;
}

static SYSTEM_STATUS CMDC_Check_VodPdlConversionNeeded(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
    bool lIsVodPdlConversionNeeded = false;

    CMDC_FN_ENTRY("CMDC_Check_VodPdlConversionNeeded");

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(*lConfigHandle,
                                                              "SKIT_VOD_PDL_CONVERSION",
                                                              "CMDC_IS_VOD_PDL_CONVERSION_NEEDED",
                                                              &lIsVodPdlConversionNeeded))
    {
        CMDC_LOG_WARN(("SYSTEMCONFIG_GetBooleanValue failed"));
    }

    CMDC_setIsVodPdlConversionNeeded(lIsVodPdlConversionNeeded);

    CMDC_LOG_INFO(("lIsVodPdlConversionNeeded = %s", (lIsVodPdlConversionNeeded == true)? "true" : "false"));

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

static SYSTEM_STATUS CMDC_ReadIsEncodingNeededFromConfig(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{

    bool lIsCmdcEncodingNeeded = false;

    CMDC_FN_ENTRY("CMDC_ReadIsEncodingNeededFromConfig");

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(*lConfigHandle,
                                                              "CMDC_ENCODING",
                                                              "CMDC_IS_CMDC_ENCODING_NEEDED",
                                                              &lIsCmdcEncodingNeeded))
    {
        CMDC_LOG_WARN(("SYSTEMCONFIG_GetBooleanValue failed"));
    }

    CMDC_setIsCmdcEncodingNeeded(lIsCmdcEncodingNeeded);

    CMDC_LOG_INFO(("lIsCmdcEncodingNeeded = %s", (lIsCmdcEncodingNeeded == true)? "true" : "false"));

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

static SYSTEM_STATUS CMDC_ReadIsCatalouge_OnbootNeededFromConfig(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
    bool lIsCatalouge_onbootneeded = true;

    CMDC_FN_ENTRY("CMDC_ReadIsEncodingNeededFromConfig");

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(*lConfigHandle,
                                                              "CMDC_REQUEST",
                                                              "REQUEST_CATALOUGE_ONBOOT",
                                                              &lIsCatalouge_onbootneeded))
    {
        CMDC_LOG_WARN(("SYSTEMCONFIG_GetBooleanValue failed"));
    }

    CMDC_setIsCatalougeOnbootNeeded(lIsCatalouge_onbootneeded);

    CMDC_LOG_INFO(("lIsCatalouge_onbootneeded = %s", (lIsCatalouge_onbootneeded == true)? "true" : "false"));

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


static SYSTEM_STATUS CMDC_Set_ProtocolSpecificSystemLocator(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
    uint32_t temp_cmdcSystemLocatorProtocol = 0U;
    /*char *protocolStrings[] = {"", "TVA", "HEADEND_SPECIFIC", "DVB"};*/

    CMDC_FN_ENTRY("CMDC_Set_ProtocolSpecificSystemLocator");

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(*lConfigHandle,
                                                              "SET_SYSTEMLOCATOR_PROTOCOL",
                                                              "DEFAULT_SYSTEMLOCATOR_PROTOCOL",
                                                              &temp_cmdcSystemLocatorProtocol))
    {

        CMDC_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue failed"));

    }

    CMDC_setSystemLocatorProtocol((Cmdc_ProtocolSpecificsystemLocator)temp_cmdcSystemLocatorProtocol);

    CMDC_LOG_INFO(("protocol to create Content id is configured to : %u ", temp_cmdcSystemLocatorProtocol));

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;

}
/*Chain of tasks to be done via CMDC_Read_ConfigurationFile*/
static read_configuration_file f_read_configurations[] = {
                                                                                        CMDC_Configure_CatalogueIdUrlFormat,
                                                                                        CMDC_Set_Default_CatalogueId,
                                                                                        CMDC_Check_VodPdlConversionNeeded,
                                                                                        CMDC_Set_ProtocolSpecificSystemLocator,
                                                                                        CMDC_Configure_Availability_status,
                                                                                        CMDC_Get_Resolution_From_Config,
                                                                                        CMDC_ReadIsEncodingNeededFromConfig,
                                                                                        CMDC_ReadIsCatalouge_OnbootNeededFromConfig,
                                                                                        CMDC_Set_DrmSecurity_Type_From_Config,
                                                                                        NULL
                                                          };
/*Factory where all the Project configuration will be read.*/
SYSTEM_STATUS CMDC_ReadConfigurationFile(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE     lConfigHandle   = SYSTEMCONFIG_HANDLE_INVALID;
    read_configuration_file *readConfig = NULL;

    CMDC_FN_ENTRY("CMDC_Read_ConfigurationFile");

    readConfig = f_read_configurations;

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(CMDC_CONFIG_FILENAME, &lConfigHandle))
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {

        while((NULL != *readConfig))
        {
            lStatus |= (*readConfig++)(&lConfigHandle);
        }

        if(SYSTEMCONFIG_STATUS_OK != (SYSTEMCONFIG_CloseFile(lConfigHandle)))
        {
            CMDC_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS CMDC_Configure_Availability_status(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
    uint32_t lCmdcCurrentStatus = 0U;

    CMDC_FN_ENTRY("CMDC_Configure_Availability_status");

    if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(*lConfigHandle,
                                                              "CMDC_AVAILABILITY_STATUS",
                                                              "CMDC_IS_AVAILABLE",
                                                              &lCmdcCurrentStatus))
    {
        CMDC_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue failed"));
    }
    else
    {
        CMDC_setCurrentState((CMDC_API_AvailabilityStatus_t) lCmdcCurrentStatus);
    }

    CMDC_LOG_INFO(("lCmdcCurrentStatus = %s", (lCmdcCurrentStatus == CMDC_API_AVAILABLE)? "CMDC_API_AVAILABLE" : "CMDC_API_UNAVAILABLE"));

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

/*This function will only be used for the updation of SYSTEMLOCATOR for contentID and Instance ID
  in unit test cases.
  */
SYSTEM_STATUS CMDC_Update_SystemLocator(uint32_t cmdcSystemLocatorProtocol)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_OK;
    Cmdc_ProtocolSpecificsystemLocator temp_cmdcSystemLocatorProtocol = CMDC_PROTOCOL_NOT_DEFINED;

    CMDC_FN_ENTRY( "CMDC_Update_SystemLocator " );
    temp_cmdcSystemLocatorProtocol = (Cmdc_ProtocolSpecificsystemLocator)cmdcSystemLocatorProtocol;
    CMDC_setSystemLocatorProtocol(cmdcSystemLocatorProtocol);
    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

/*only for the usage of unti tests
  Catalogue id api has many formats, currently this is configured per project basis.
  This value is read from the config file.
  But to test all the formats from the config file this fucntion needs to be called from
  individual test function */
void CMDC_Set_CatalogueIdFormat(uint32_t catalogueIdApiformat)
{
    g_CatalogueIdUrlFormat = catalogueIdApiformat;
}


/*only for the usage of unit tests
  DRM Scheme have different format lilke  DRM schem ,URI Driven  , currently this is configured per project basis.
  This value is read from the config file.
  But to test all the formats from the config file this fucntion needs to be called from
  individual test function */
void CMDC_Set_DrmSchemeFormat(uint32_t drmScheme)
{
    g_DrmSchemeType = drmScheme;
}



/*These are the configuration sections for all media types that CMDC supports*/
static const uint8_t *f_cmdc_media_configure_section[CMDC_API_PB_MEDIA_TYPE_LAST] =
                                                     {
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_UNDEF",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_POSTER",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_TRAILER",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_BOX_COVER",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_THUMBNAIL",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_BARKER_CHANNEL",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_HELP_VIDEO",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_THEATRE",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_PROVIDER_LOGO",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_LOGO",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_LOGO_HEIGHLIGHTED",
                                                        (uint8_t *)"CMDC_MEDIA_DEFAULT_RESOLUTION_ARR"
                                                     };

static SYSTEM_STATUS CMDC_Get_Resolution_From_Config(const SYSTEMCONFIG_HANDLE *lConfigHandle)
{
    uint32_t l_preferredHeight = 0U;
    uint32_t l_preferredWidth = 0U;
    uint32_t uiIndex = 0U;

    CMDC_FN_ENTRY("CMDC_Get_Resolution_From_Config");

    for(uiIndex = CMDC_API_PB_MEDIA_TYPE_POSTER; uiIndex < CMDC_API_PB_MEDIA_TYPE_LAST; uiIndex++)
    {
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(*lConfigHandle,
                                              (char *)f_cmdc_media_configure_section[uiIndex],
                                              "CMDC_MEDIA_DEFAULT_HEIGHT",
                                              &l_preferredHeight))
        {
            CMDC_LOG_INFO(("SYSTEMCONFIG_GetIntegerValue failed for l_preferredHeight"));
        }
        else if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(*lConfigHandle,
                                              (char *)f_cmdc_media_configure_section[uiIndex],
                                              "CMDC_MEDIA_DEFAULT_WIDTH",
                                              &l_preferredWidth))
        {
            CMDC_LOG_INFO(("SYSTEMCONFIG_GetIntegerValue failed for l_preferredWidth"));
        }
        else
        {
            g_default_media_resolution[uiIndex].mediaHeight = l_preferredHeight;
            g_default_media_resolution[uiIndex].mediaWidth = l_preferredWidth;
        }
    }

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

#endif

#ifndef HEADEND_METADATA_CMDC_LEGACY
SYSTEM_STATUS CMDC_SetDeviceInfo(uint32_t num_config_params,
                                 const CMDC_API_DeviceInfo_t *cmdc_device_config_params)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t uiLoopCount = 0U;
    uint8_t *pCmdcLocationIdOrDeviceType = NULL;
    SYSTEMSTRING_Handle lHandle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t *pCountryCode = NULL;
    uint8_t *pVersionNo = NULL;
    uint8_t *pStrParam = NULL;
    uint8_t *stb_string_handle_info = NULL;

    CMDC_FN_ENTRY("CMDC_SetDeviceInfo");

    for(uiLoopCount = 0U; uiLoopCount < num_config_params; ++uiLoopCount)
    {
        if(cmdc_device_config_params[uiLoopCount].num_of_device_property_values)
        {
            lHandle = cmdc_device_config_params[uiLoopCount].cmdc_device_property_value.str_handles[0];

            switch(cmdc_device_config_params[uiLoopCount].cmdc_device_property_id)
            {
                case CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID:
                /* Assuming only one value*/
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &pCmdcLocationIdOrDeviceType);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for location id"));
                    }
                    else
                    {
                        CMDC_API_SET_LOCATION_ID(pCmdcLocationIdOrDeviceType);
                        f_DeviceInfoConfigMask = f_DeviceInfoConfigMask | CMDC_LOCATION_ID_CONFIGURED;
                    }
                    break;
                }
                case CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE:
                /* Assuming only one value */
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &pCmdcLocationIdOrDeviceType);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for location id"));
                    }
                    else
                    {
                        CMDC_API_SET_DEVICE_TYPE(pCmdcLocationIdOrDeviceType);
                        f_DeviceInfoConfigMask = f_DeviceInfoConfigMask | CMDC_DEVICE_TYPE_CONFIGURED;
                    }
                    break;
                }
                case CMDC_API_DEVICE_PROPERTY_I_RANDOMIZE_MIN_VALUE:
                /* Assuming only one value */
                {
                    CMDC_API_SET_RANDOMIZE_MIN_TIME(cmdc_device_config_params[uiLoopCount].cmdc_device_property_value.int_values[0]);
                    break;
                }
                case CMDC_API_DEVICE_PROPERTY_I_RANDOMIZE_MAX_VALUE:
                /* Assuming only one value */
                {
                    CMDC_API_SET_RANDOMIZE_MAX_TIME(cmdc_device_config_params[uiLoopCount].cmdc_device_property_value.int_values[0]);
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_COUNTRY_CODE:
                /* Assuming only one value */
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &pCountryCode);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for Country code"));
                    }
                    else if(strlen((char *)pCountryCode) != CMDC_ISO3166_COUNTRY_CODE_LEN)
                    {
                        CMDC_LOG_ERROR(("country code is not %d byte code", CMDC_ISO3166_COUNTRY_CODE_LEN));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        if((lStatus = CMDC_setCountryCode(pCountryCode))!= CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("CMDC_setCountryCode failed"));
                        }
                        else
                        {
                            CMDC_LOG_INFO(("country code has been set successfully"));
                        }
                        CMDC_FREE(pCountryCode);
                    }
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_VERSION_CODE:
                /* Assuming only one value */
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &pVersionNo);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for Version Number"));
                    }
                    else
                    {
                        if((lStatus = CMDC_setVersion(pVersionNo))!= CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("CMDC_setCountryCode failed"));
                        }
                        else
                        {
                            CMDC_LOG_INFO(("country code has been set successfully"));
                        }
                        CMDC_FREE(pVersionNo);
                    }
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_HOST_HTTP_HEADER:
                /* Assuming only one value */
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &pStrParam);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed to get String."));
                    }
                    else
                    {
                        if((lStatus = Cmdc_SetHttpHostEntityHeader(pStrParam))!= CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_SetHttpHostEntityHeader failed"));
                        }
                        else
                        {
                            CMDC_LOG_INFO(("Cmdc_SetHttpHostEntityHeader successfully"));
                        }
                        CMDC_FREE(pStrParam);
                    }
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_STB_SMART_CARD_ID:
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &stb_string_handle_info);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for SMARTCARDID"));
                    }
                    else
                    {
                        CMDC_API_SET_STB_SMARTCARD_ID(stb_string_handle_info);
                        f_DeviceInfoConfigMask = f_DeviceInfoConfigMask | CMDC_SMARTCARD_ID_CONFIGURED;
                    }
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_STB_ID:
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &stb_string_handle_info);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for SERIAL NUMBER"));
                    }
                    else
                    {
                        CMDC_API_SET_STB_SERIAL_ID(stb_string_handle_info);
                        f_DeviceInfoConfigMask = f_DeviceInfoConfigMask | CMDC_STB_ID_CONFIGURED;
                    }
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_STB_VERSION:
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &stb_string_handle_info);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for stbVersion"));
                    }
                    else
                    {
                        CMDC_API_SET_STB_VERSION(stb_string_handle_info);
                        f_DeviceInfoConfigMask = f_DeviceInfoConfigMask | CMDC_STB_VERSION_CONFIGURED;
                    }
                    break;
                }

                case CMDC_API_DEVICE_PROPERTY_S_STB_MODEL:
                {
                    lStatus = Cmdc_GetStringFromHandle(lHandle, &stb_string_handle_info);
                    if (CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed for STB MODEL"));
                    }
                    else
                    {
                        CMDC_API_SET_STB_MODEL(stb_string_handle_info);
                        f_DeviceInfoConfigMask = f_DeviceInfoConfigMask | CMDC_STB_MODEL_CONFIGURED;
                    }
                    break;
                }

                default:
                {
                    CMDC_LOG_ERROR(("Invalid device property"));
                    lStatus = CMDC_API_STATUS_FAILED;
                    break;
                }
            }
        }
        else
        {
            CMDC_LOG_ERROR(("Num of param value is zero"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        if(CMDC_API_STATUS_OK != lStatus)
        {
            /* Dont bother about other parameters, break right now and send NOT OK */
            CMDC_LOG_ERROR(("Some Param failed, not proceeding further"));
        }
    }

#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
    if(f_isCmdccatalougeOnboot == true)
    {
        if((CMDC_DEVICE_TYPE_CONFIGURED | CMDC_LOCATION_ID_CONFIGURED) == f_DeviceInfoConfigMask)
        {
            /*If this call fails, Default catalogueID from CMDC-C config file will be used*/
            (void)CMDC_SelfInitiatedCatalogueRequest();
        }
    }
#endif

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#endif

/*!
 * @brief
 * Given HTTP Host entity header value, this function frames the header as
 * per RFC standard i.e. Host: <hostHeaderValue>. This framed header is
 * added to linked-list of headers with HTTP component. While performing the
 * request these header-list is passed to HTTP_API_SetOpt().
 *
 * @param[in]
 * hostHeaderValue - HTTP Host entity header value
 *
 * @param[out]
 * headerList - linked-list of HTTP headers
 *
 * @retval CMDC_API_STATUS_OK - if able to create header list succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 */
SYSTEM_STATUS Cmdc_FrameHttpHostEntityHeader(uint8_t *hostHeaderValue,
                                             HTTP_API_Slist_t **headerList)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint32_t valueLen = 0U;
    uint32_t bufferLen = 0U;
    uint8_t *buffer = NULL;

    CMDC_FN_ENTRY("Cmdc_FrameHttpHostEntityHeader");

     valueLen = ((NULL == hostHeaderValue) ? 0U :
                                             strlen((const char *)hostHeaderValue));

    if(0U != valueLen)
    {
        /* extra 6bytes for "HOST:<space>" string, 1byte for NULL */
        bufferLen = (valueLen + CMDC_HOST_SERVER_START_STRING_LEN + 1U);
        buffer = (uint8_t *)CMDC_MALLOC(bufferLen);
        if(NULL != buffer)
        {
            memset((void *)buffer, 0x0, bufferLen);
            snprintf((char *)buffer, bufferLen, "%s%s", CMDC_HOST_SERVER_START_STRING, hostHeaderValue);

            /** When a valid string is passed with NULL node, this function
             * creates new linked-list and returns the address of first node.
             *
             * If a valid node is passed as input, this function adds the string
             * to end of linked-list and returns the address of first node.
             */
            *headerList = HTTP_API_SlistAppend(*headerList, (const char *)buffer);

            retStatus = ((NULL != *headerList) ? CMDC_API_STATUS_OK : CMDC_API_STATUS_FAILED);

            CMDC_FREE(buffer);
            buffer = NULL;
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

void CMDC_FreeOfferIdList(void)
{
    CMDC_FN_ENTRY("CMDC_FreeOfferIdList");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(f_cmdc_entitledOfferList.entitled_offer_list != NULL)
        {
            CMDC_FREE(f_cmdc_entitledOfferList.entitled_offer_list);
            f_cmdc_entitledOfferList.entitled_offer_list = NULL;
            f_cmdc_entitledOfferList.num_offer_ids = 0U;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_SetOfferIdList(uint32_t numOfferIds,const uint32_t *entitledOfferIdList)
{
    uint32_t sizeToAllocate = 0U;
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_SetOfferIdList");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        /*On updation of the client list, CMDC internal offer id list should be deleted and then depending on the updated list
        new allocation should be done for that many number of offer ids.*/

        if(NULL != f_cmdc_entitledOfferList.entitled_offer_list)
        {
            CMDC_FREE(f_cmdc_entitledOfferList.entitled_offer_list);
            f_cmdc_entitledOfferList.entitled_offer_list = NULL;
            f_cmdc_entitledOfferList.num_offer_ids = 0U;
        }

        sizeToAllocate = numOfferIds * sizeof(uint32_t);

        /*Need to copy into global offer id list.*/
        if(NULL != (f_cmdc_entitledOfferList.entitled_offer_list = (uint32_t*)CMDC_MALLOC((sizeToAllocate))))
        {
            memset(f_cmdc_entitledOfferList.entitled_offer_list,0,sizeToAllocate);

            f_cmdc_entitledOfferList.num_offer_ids = numOfferIds;

            memcpy(f_cmdc_entitledOfferList.entitled_offer_list,entitledOfferIdList,sizeToAllocate);

            status = CMDC_API_STATUS_OK;
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }

    }

    CMDC_FN_EXIT(status);
    return status;

}

/*!
* @brief
* This function is used to get the entitled offer list set by CMDC client.
* The entitled offer list get here is used to determine the entitlement status of a content by
* CMDC_API_Util_GetContentEntitlementStatus.
*
* @param[out]
* entitled_offer_list_struct - List of entitled offer ids set by client.
*
* @retval CMDC_API_STATUS_OK - if the list of entitled offer id's is got successfully.
* @retval CMDC_API_UTIL_STATUS_ENTITLED_OFFERS_NOT_SET - If no entitled offer id is set by client.
*/

SYSTEM_STATUS CMDC_GetOfferIdList(cmdc_entitledOfferListStruct *entitledOfferListStruct)
{
    uint32_t sizeToAllocate = 0U;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_GetOfferIdList");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if((NULL != f_cmdc_entitledOfferList.entitled_offer_list) && (NULL != entitledOfferListStruct))
        {
            sizeToAllocate = f_cmdc_entitledOfferList.num_offer_ids * sizeof(uint32_t);

            entitledOfferListStruct->entitled_offer_list = (uint32_t*)CMDC_MALLOC((sizeToAllocate));

            if(NULL != entitledOfferListStruct->entitled_offer_list)
            {
                memset(entitledOfferListStruct->entitled_offer_list,0,sizeToAllocate);
                memcpy(entitledOfferListStruct->entitled_offer_list,f_cmdc_entitledOfferList.entitled_offer_list,(sizeToAllocate));

                entitledOfferListStruct->num_offer_ids = f_cmdc_entitledOfferList.num_offer_ids;

                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
        }
        else
        {
            /*Mainly if no entitled offer id list is set by client*/
            lStatus = CMDC_API_UTIL_STATUS_ENTITLED_OFFERS_NOT_SET;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_GetCookie(CMDC_CookieType_t cookieType, uint8_t**value)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_FN_ENTRY("CMDC_GetCookie");
    if((CMDC_COOKIE_TYPE_UNDEF == cookieType) || (CMDC_COOKIE_TYPE_LAST == cookieType))
    {
        CMDC_LOG_WARN(("Cookie has not been set"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        /*Need to copy global data to value, need to clarify if cookie is ending
           up with /0 or not*/

        if(NULL != (char*)g_cookie[cookieType])
        {
            uint32_t cookie_len = strlen((char*)g_cookie[cookieType]);
            *value = (uint8_t*)CMDC_MALLOC((cookie_len + 1));
            if(NULL != *value)
            {
                memcpy(*value, g_cookie[cookieType],(cookie_len+1));
                status = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_WARN(("CMDC_MALLOC failed"));
            }
        }
        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }

    }
    CMDC_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS CMDC_SetCookie(CMDC_CookieType_t cookieType, const uint8_t*value)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_FN_ENTRY("CMDC_SetCookie");
    if((CMDC_COOKIE_TYPE_UNDEF == cookieType) || (CMDC_COOKIE_TYPE_LAST == cookieType))
    {
        /*Ideally its ok to not set cookie in http header for the making any request depends
          on the use case. */
        CMDC_LOG_ERROR(("Unsupported type of Cookie, need not to be set"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(NULL != g_cookie[cookieType] )
        {
            /*To re-write the new cookie*/
            CMDC_FREE(g_cookie[cookieType]);
            CMDC_LOG_INFO(("MemoryFreed for rewrite cookie, %d", cookieType));
        }
        /**
         * Need to copy into global cookie value.
         */
        uint32_t cookie_len = strlen((char *)value);
        if(NULL != (g_cookie[cookieType] = (uint8_t*)CMDC_MALLOC((cookie_len + 1))))
        {
            memcpy(g_cookie[cookieType],value,(cookie_len+1));
            status = CMDC_API_STATUS_OK;
        }
        else
        {
            CMDC_LOG_WARN(("CMDC_MALLOC failed"));
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }

    }
    CMDC_FN_EXIT(status);
    return status;
}
/*
 * @brief
 * To delete all cookies stored in the cookie list in CMDC RAM(local)
 */
void CMDC_FreeCmdcCookieList(void)
{
    int indx = 0;
    CMDC_FN_ENTRY("CMDC_FreeCmdcCookieList");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        for(indx = 0;indx<CMDC_COOKIE_TYPE_LAST;indx++)
        {
            if(NULL != g_cookie[indx])
            {
                CMDC_FREE(g_cookie[indx]);
                g_cookie[indx] = NULL;
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

}

SYSTEM_STATUS CMDC_SetCookieListener(CMDC_CookieType_t cookieType, CMDC_API_OfferCookieListener offerCookieListener)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_FN_ENTRY("CMDC_SetCookieListener");
    if(CMDC_COOKIE_TYPE_OFFER == cookieType)
    {
        /*Later it can be list of listener for different cookie type */
        g_offerCookieListener = offerCookieListener;
    }
    else
    {
        CMDC_LOG_WARN(("Callback has not been set for this Cookie type."));
    }
    CMDC_FN_EXIT(status);
    return status;
}

/*
 * @brief
 * To clear specific type of cookie from the cookie list stored to CMDC RAM(local)
 */
SYSTEM_STATUS CMDC_ClearCookie(CMDC_CookieType_t cookieType)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_ClearCookie");

    if((CMDC_COOKIE_TYPE_UNDEF == cookieType) || (CMDC_COOKIE_TYPE_LAST == cookieType))
    {
        CMDC_LOG_WARN(("Invalid Cookie"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if(NULL != g_cookie[cookieType])
        {
            CMDC_FREE(g_cookie[cookieType]);
            g_cookie[cookieType] = NULL;
            status = CMDC_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }
    CMDC_FN_EXIT(status);
    return status;
}

/*
 * Encode the string to be send in url
 *
 * First :
 * Encode the cmdc url part using cmdc encoding.
 * Except '~' encoding unclear for now and seems to work without encoding
 *
 * Special Character    Encoded Value
 *       ‘/’               !!2F
 *       ‘|’               !!7C
 *       ‘,’               !!2C
 *       ‘!’               !!21
 *
 * Exemple :
 *
 * crid://xxxx,imi://yy~zz|a
 * should be encoded
 * crid:!!2F!!2Fxxxx!!2Cimi:!!2F!!2Fyy~zz!!7Ca
 *
 * Second :
 * Encode with HTTP using HTTP_API_Escape()
 *
 */
SYSTEM_STATUS CMDC_EncodeUri(const char  * raw_url,
                             char       ** p_encoded_url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
    size_t raw_url_len = strlen(raw_url);
    char * string_to_cpy = NULL;
    size_t size_to_cpy = 0U;
    char * http_encoded_url = NULL;
    uint32_t i = 0U;
    bool IsCmdcEncodingNeeded = false;
    char encoded_string[CMDC_SPECIAL_CHAR_ENCODING_LEN];
#endif
    CMDC_FN_ENTRY("CMDC_EncodeUri");
    *p_encoded_url = NULL;
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
    CMDC_getIsCmdcEncodingNeeded(&IsCmdcEncodingNeeded);

    if(IsCmdcEncodingNeeded)
    {
        URLG_Url_Controller_t urlCtrl_encoded_url;

        (void)memset(&urlCtrl_encoded_url,0,sizeof(URLG_Url_Controller_t));
        if(CMDC_API_STATUS_OK != CMDC_Urlg_AllocMemory(&urlCtrl_encoded_url))
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed while allocating memory for URL"));
            return CMDC_API_STATUS_FAILED;
        }

        for(i = 0 ; i < raw_url_len ;i++)
        {
            if(IS_CMDC_RESERVED_CHAR(raw_url[i]))
            {
                (void)snprintf(encoded_string,
                               CMDC_SPECIAL_CHAR_ENCODING_LEN,
                               "!!%02X",
                               raw_url[i]);

                string_to_cpy = encoded_string;
                size_to_cpy = (CMDC_SPECIAL_CHAR_ENCODING_LEN - 1U);
            }
            else
            {
                string_to_cpy = (char *)&raw_url[i];
                size_to_cpy = 1U;
            }

            CMDC_Urlg_AppendUrlStringWithLength(&urlCtrl_encoded_url,
                                                (const uint8_t *)string_to_cpy,
                                                (uint32_t)size_to_cpy);
        }

        if(CMDC_API_STATUS_OK == lStatus)
        {
            /* Now Escape using HTTP */
            if ((http_encoded_url = HTTP_API_Escape((const char *)urlCtrl_encoded_url.url,
                                                    (int)strlen((char *)urlCtrl_encoded_url.url))) == NULL)
            {
                CMDC_LOG_ERROR(("HTTP_API_Escape failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }

            /* Now free the appended string */
            CMDC_FREE((char *)urlCtrl_encoded_url.url);
        }

        *p_encoded_url = http_encoded_url;
    }
    else
#endif
    {
        *p_encoded_url = HTTP_API_Escape((const char *)raw_url,
                                         (int)strlen((char *)raw_url));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

#if PRINT_FULL_BUFFER

#define MAX_DIAG_BUF_SIZE 250U

void Cmdc_PrintFullBuffer(char *funcName, char *preStr, uint8_t *buffer)
{
    uint32_t num_splits;
    uint32_t reminder;
    uint32_t len;

    CMDC_FN_ENTRY(funcName);

    len = strlen(buffer);
    num_splits = (len / MAX_DIAG_BUF_SIZE);
    reminder = (len % MAX_DIAG_BUF_SIZE);
    /* string is too long to go thru a single DIAG print - so split */
    if((num_splits >= 1U) && (reminder > 0U))
    {
        unsigned char str_tmp[MAX_DIAG_BUF_SIZE+1U];
        uint32_t ii;

        for(ii = 0U; ii < num_splits; ii++)
        {
            strncpy(str_tmp, (buffer + (ii * MAX_DIAG_BUF_SIZE)), MAX_DIAG_BUF_SIZE);
            str_tmp[MAX_DIAG_BUF_SIZE] = '\0';
            CMDC_LOG_MIL(("%s[%d]: %s", preStr, (ii + 1U), str_tmp));
        }
        strcpy(str_tmp, (buffer + (ii * MAX_DIAG_BUF_SIZE)));      /* the last bit */
        CMDC_LOG_MIL(("%s[%d]: %s", preStr, (ii + 1U), str_tmp));
    }
    else
    {
        CMDC_LOG_MIL(("%s: %s", preStr, buffer));
    }
}


#endif

BOOLEAN CMDC_IsDeviceConfigAvailable(Cmdc_DeviceInfoConfigMask mask_value)
{
    return ((f_DeviceInfoConfigMask & mask_value) == mask_value);
}
