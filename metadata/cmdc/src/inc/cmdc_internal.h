#ifndef _CMDC_INTERNAL_H_
#define _CMDC_INTERNAL_H_

#include "systemstring.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_handle.h"
#include "memman_api.h"
#include "http_api.h"
#include "cmdc_api_pb.h"



#define CMDC_CONFIG_FILENAME                    "cmdc.cfg"
#define MEMORY_POOL_SECTION_NAME                "MEMORY_CONFIGURATION"
#define CMDC_RESPONSE_SECTION_NAME              "CMDC_RESPONSE"
#define CMDC_RESPONSE_HTTP_TIMEOUT_CFG_STR      "CMDC_HTTP_RESPONSE_TIMEOUT"
#define CMDC_RESPONSE_HTTP_HOST_HEADER_CFG_STR  "HTTP_HOST_ENTITY_HEADER_VALUE"
#define CMDC_TAG_PROPERTY_SECTION               "CMDC_TAG_PROP"
#define CMDC_TAG_MASK_VALUE                     "STB_PROPERTY_MASK"

#define CATALOGUE_ID_MAX_LENGTH             (11U)
#define CMDC_REGION_ID_MAX_LEN              (64U)
#define CMDC_ISO3166_COUNTRY_CODE_LEN       (3U)
#define CMDC_DEVICE_VERSION_MAX_LEN         (10U)
#define CMDC_MAX_INT                        0xFFFFFFFF
#define CMDC_MAX_URL_LEN                    (1248U)

#define CMDC_FN_ENTRY(msg)  DIAG_DECLARE_FUNCTION(msg); \
                            DIAG_LOG_FN_ENTRY(cmdcDiagSegId)
#define CMDC_FN_EXIT(msg)   DIAG_LOG_FN_EXIT(cmdcDiagSegId, (msg))
#define CMDC_FN_EXITB(msg)  DIAG_LOG_FN_EXIT(cmdcDiagSegId, ((CMDC_API_BOOLEAN_TRUE == (msg))?1U:0U))



#define CMDC_LOG_ERROR(msg) DIAG_LOG_ERROR(cmdcDiagSegId, msg)
#define CMDC_LOG_FATAL(msg) DIAG_LOG_FATAL(cmdcDiagSegId,(msg))
#define CMDC_LOG_INFO(msg)  DIAG_LOG_INFO(cmdcDiagSegId, msg)
#define CMDC_LOG_WARN(msg)  DIAG_LOG_WARN(cmdcDiagSegId, msg)
#define CMDC_LOG_MIL(msg)   DIAG_LOG_MIL(cmdcDiagSegId, msg)


/* Free the memory before setting the new value */
#define CMDC_API_SET_LOCATION_ID(__VAL__) do {if (g_cmdcContext.g_locationId){\
                                            CMDC_FREE(g_cmdcContext.g_locationId);}\
                                            g_cmdcContext.g_locationId = (__VAL__);} while(0)

#define CMDC_API_SET_DEVICE_TYPE(__VAL__) do {if (g_cmdcContext.g_deviceType){\
                                            CMDC_FREE(g_cmdcContext.g_deviceType);}\
                                            g_cmdcContext.g_deviceType = (__VAL__);} while(0)

#define CMDC_API_SET_RANDOMIZE_MIN_TIME(__VAL__) do {g_cmdcContext.g_randomizeMinTime = (__VAL__);} while(0)
#define CMDC_API_SET_RANDOMIZE_MAX_TIME(__VAL__) do {g_cmdcContext.g_randomizeMaxTime = (__VAL__);} while(0)

#define CMDC_API_SET_STB_SMARTCARD_ID(__VAL__) do {if (g_cmdcContext.g_stb_smartcardid){\
                                            CMDC_FREE(g_cmdcContext.g_stb_smartcardid);}\
                                            g_cmdcContext.g_stb_smartcardid= (__VAL__);} while(0)

#define CMDC_API_SET_STB_SERIAL_ID(__VAL__) do {if (g_cmdcContext.g_stb_id){\
                                            CMDC_FREE(g_cmdcContext.g_stb_id);}\
                                            g_cmdcContext.g_stb_id= (__VAL__);} while(0)

#define CMDC_API_SET_STB_VERSION(__VAL__) do {if (g_cmdcContext.g_stb_version){\
                                            CMDC_FREE(g_cmdcContext.g_stb_version);}\
                                            g_cmdcContext.g_stb_version = (__VAL__);} while(0)

#define CMDC_API_SET_STB_MODEL(__VAL__) do {if (g_cmdcContext.g_stb_model){\
                                            CMDC_FREE(g_cmdcContext.g_stb_model);}\
                                            g_cmdcContext.g_stb_model= (__VAL__);} while(0)

#define CMDC_API_GET_DEVICE_TYPE() (g_cmdcContext.g_deviceType)
#define CMDC_API_GET_LOCATION_ID() (g_cmdcContext.g_locationId)
#define CMDC_API_GET_STB_SMARTCARD_ID() (g_cmdcContext.g_stb_smartcardid)
#define CMDC_API_GET_STB_ID() (g_cmdcContext.g_stb_id)
#define CMDC_API_GET_STB_VERSION() (g_cmdcContext.g_stb_version)
#define CMDC_API_GET_STB_MODEL() (g_cmdcContext.g_stb_model)

extern MEMMAN_API_MemoryPoolHandle     *cmdcMemPoolHandle;

/*enable this to print all allocs and frees */
/*#define CMDC_MEM_DBG */
#ifdef CMDC_MEM_DBG/*Enable this macro for memory leak debugging */

void * myRealloc(char *ptr, uint32_t newsize, char *funcName, int lnNum );
void * myMalloc(uint32_t size, char *funcName, int lnNum );
void myFree(char *ptr, char *funcName, int lnNum );

#define CMDC_MALLOC(size)           myMalloc(size, __FUNCTION__, __LINE__)
#define CMDC_FREE(ptr)              myFree(ptr, __FUNCTION__,__LINE__)
#define CMDC_REALLOC(ptr, newsize)  myRealloc(ptr, newsize, __FUNCTION__, __LINE__);

#else

void * myMalloc(uint32_t size);

#define CMDC_MALLOC(size) myMalloc(size)
#define CMDC_FREE(ptr)              (void)MEMMAN_API_FreeStaticP(cmdcMemPoolHandle, (ptr))
#define CMDC_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(cmdcMemPoolHandle, (ptr), (newsize))

#endif


/*!
 * @brief
 CMDC Context structure
 */
typedef struct
{
    uint8_t                      *g_deviceType;  /*!< @brief House Hold Id */
    uint8_t                      *g_locationId;  /*!< @brief Device Id */
    uint32_t                      g_randomizeMinTime;
    uint32_t                      g_randomizeMaxTime;
    uint8_t                      *g_stb_smartcardid;
    uint8_t                      *g_stb_id;
    uint8_t                      *g_stb_version;
    uint8_t                      *g_stb_model;
}CMDC_API_Context_t;

extern CMDC_API_Context_t g_cmdcContext;

typedef struct
{
    uint32_t num_offer_ids;
    uint32_t * entitled_offer_list;
}cmdc_entitledOfferListStruct;

/*!
 * @brief
       In CMDC, Only one protocol will be used per profile,
       for content ID and content Instance ID.
       In config file, these will be defined as integer values,
       1 - TVA

       2 - HEADEND
 */
typedef enum _cmdc_ProtocolSpecificsystemLocator
{
    CMDC_PROTOCOL_NOT_DEFINED,              /*0 - UNDEFINED */
    CMDC_PROTOCOL_TVA,                      /*1 - TVA
*/
    CMDC_PROTOCOL_HEADEND_SPECIFIC ,        /*2 - HEADEND SPECIFIC */
    CMDC_PROTOCOL_DVB,                      /*3 - DVB */
    CMDC_PROTOCOL_XSI,                       /*4 - XSI */
    CMDC_PROTOCOL_CMDC                      /*5 - CMDC */
}Cmdc_ProtocolSpecificsystemLocator;



/*!
 *@brief
 *if cookie need to be set with HTTP header,
 *here are different cookie types, which can be stored local to CMDC.
 *presently offer cookie is been stored with the CMDC
 *@note:    CMDC_COOKIE_TYPE_LAST  = 1[KlockWork]
 *needs to be updated as cookie type grows.
 */
typedef enum
{
    CMDC_COOKIE_TYPE_UNDEF = -1,
    CMDC_COOKIE_TYPE_OFFER =  0,
    CMDC_COOKIE_TYPE_LAST  =  1
}CMDC_CookieType_t;


/* WP1968 SKIT PDL authenticaton */
/* Security Schemes for authentication */
typedef enum
{
    CMDC_SECURITY_SCHEME_UNDEF,
    CMDC_SECURITY_SCHEME_DRM,
    CMDC_SECURITY_SCHEME_SRP,
    CMDC_SECURITY_SCHEME_LAST
} cmdc_security_scheme_t;

typedef enum
{
    CMDC_CLIENT_VERSION_UNDEF,
    CMDC_CLIENT_VERSION_v1,
    CMDC_CLIENT_VERSION_v2,
    CMDC_CLIENT_VERSION_LAST
} cmdc_Client_Version;


/*!< @brief Property Storage Types */
typedef uint32_t Cmdc_Param_Datatype_t;

#define CMDC_PARAM_DATATYPE_UNDEFINED       (0U)
#define CMDC_PARAM_DATATYPE_BOOL            (1U)
#define CMDC_PARAM_DATATYPE_INT             (2U)
#define CMDC_PARAM_DATATYPE_OBJECT          (3U)
#define CMDC_PARAM_DATATYPE_SYSTEMSTRING    (4U)
#define CMDC_PARAM_DATATYPE_SYSTEMLOCATOR   (5U)
#define CMDC_PARAM_DATATYPE_SYSTEMLANG      (7U)
#define CMDC_PARAM_DATATYPE_SYSTEMTIME      (8U)
#define CMDC_PARAM_DATATYPE_INT64           (9U)
#define CMDC_PARAM_DATATYPE_NO_VALUE        (10U)
#define CMDC_PARAM_DATATYPE_MULTIPLE        (11U)
#define CMDC_PARAM_DATATYPE_LAST            (12U)


#define CMDC_CONST_8_BYTES                  (8U)
#define CMDC_CONST_16_BYTES                 (16U)
#define CMDC_CONST_32_BYTES                 (32U)
#define CMDC_CONST_64_BYTES                 (64U)
#define CMDC_CONST_128_BYTES                (128U)
#define CMDC_CONST_256_BYTES                (256U)
#define CMDC_CONST_512_BYTES                (512U)
#define CMDC_CONST_768_BYTES                (768U)
#define CMDC_CONST_1024_BYTES               (1024U)


typedef enum
{
    CMDC_INIT_FAILURE_UNDEF,
    CMDC_DIAG_REGISTER_FAILURE,
    CMDC_MEMMAN_INIT_FAILURE,
    CMDC_SYSTEMSTRING_INIT_FAILURE,
    CMDC_SYSTEMLOCATOR_INIT_FAILURE,
    CMDC_MEMORYPOOL_INIT_FAILURE,
    CMDC_DATASTRUCTURE_INIT_FAILURE,
    CMDC_COMMUNICATION_INIT_FAILURE,
    CMDC_INIT_FAILURE_LAST
}CMDC_INIT_Failures_t;

typedef enum _Cmdc_CatalogueIdApiUrlFormat
{
    CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID_OLD = 0, /*only used for SKIT*/
    CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID = 1,
    CMDC_CATALOGUEID_API_URL_FORMAT_LOCATION_ID = 2,
    CMDC_CATALOGUEID_API_URL_FORMAT_REGION_ID_AND_DEVICE_TYPE = 3
}Cmdc_CatalogueIdApiUrlFormat;

typedef enum _DeviceInfoConfigMask
{
    CMDC_DEVICE_INFO_NOT_CONFIGURED                 = 0x00,
    CMDC_LOCATION_ID_CONFIGURED                     = 0x01,
    CMDC_DEVICE_TYPE_CONFIGURED                     = 0x02,
    CMDC_SMARTCARD_ID_CONFIGURED                    = 0x04,
    CMDC_STB_ID_CONFIGURED                          = 0x08,
    CMDC_STB_VERSION_CONFIGURED                     = 0x10,
    CMDC_STB_MODEL_CONFIGURED                       = 0x20
}Cmdc_DeviceInfoConfigMask;

#define CMDC_SECURITY_MODE_TYPE_NOT_DEFINED	0U
#define CMDC_SECURITY_MODE_TYPE_DRM_SCHEME	1U
#define CMDC_SECURITY_MODE_TYPE_URI_DRIVEN	2U


typedef union
{
    uint32_t int_mem;
    void     *ptr_mem;
}CMDC_PTR_TO_INT_CONVESION_STRUCT;


SYSTEM_STATUS Cmdc_MemoryPoolInit(void);
SYSTEM_STATUS Cmdc_MemoryPoolDestroy(void);
SYSTEM_STATUS Cmdc_DataStrucInit(void);
SYSTEM_STATUS Cmdc_DataStrucTerm(void);
SYSTEM_STATUS Cmdc_HandleInit(void);
SYSTEM_STATUS Cmdc_HandleTerm(void);
SYSTEM_STATUS Cmdc_HandleCreate(void *object, SYSTEMUTIL_HDL_Handle_t *handle);
SYSTEM_STATUS Cmdc_HandleDestroy(SYSTEMUTIL_HDL_Handle_t handle);
SYSTEM_STATUS Cmdc_ListCreate(SYSTEMUTIL_DLIST_List_t *listHdl, SYSTEMUTIL_DLIST_Count_t listSize);
SYSTEM_STATUS Cmdc_ListDestroy(SYSTEMUTIL_DLIST_List_t listHdl);
SYSTEM_STATUS Cmdc_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string);
SYSTEM_STATUS Cmdc_HandleInitFailure(CMDC_INIT_Failures_t initFailure);

/*WP1968 SKIT PDL authenticaton*/

cmdc_security_scheme_t CMDC_Get_Security_Scheme(const uint8_t *server_string);
SYSTEM_STATUS          CMDC_Update_Security_Scheme(cmdc_security_scheme_t sec_scheme);
uint8_t **             CMDC_Get_Server_Location_Tokens(const uint8_t *string, uint32_t *num_tokens,
                       uint8_t delimeter);
uint8_t *              CMDC_Get_Individual_Token(const uint8_t *string, uint8_t delimeter,uint32_t *str_index);
void                   CMDC_Reset_Host_Server_And_Security_Scheme(void);
void                   CMDC_Acquire_Security_Scheme(cmdc_security_scheme_t *value);
SYSTEM_STATUS          CMDC_GetHostServer(uint8_t **value);
void                   CMDC_Server_Location_Tokens_Free(uint8_t **serv_tokens, uint32_t num_of_tokens);
SYSTEM_STATUS          CMDC_Update_Security_Scheme(cmdc_security_scheme_t sec_scheme);
SYSTEM_STATUS          CMDC_Update_Auth_Server(const uint8_t *serv_token);
SYSTEM_STATUS          CMDC_Update_Host_Server(const uint8_t *host_string);
SYSTEM_STATUS          CMDC_SetDeviceInfo(uint32_t num_config_params,
                                          const CMDC_API_DeviceInfo_t *cmdc_device_config_params);

/*Function to check for Project*/
SYSTEM_STATUS CMDC_ReadConfigurationFile(void);
SYSTEM_STATUS CMDC_Update_SystemLocator(uint32_t cmdcSystemLocatorProtocol);

SYSTEM_STATUS Cmdc_FrameHttpHostEntityHeader(uint8_t *hostHeaderValue,
                                             HTTP_API_Slist_t **headerList);

SYSTEM_STATUS CMDC_getRegionId(uint8_t **value);
SYSTEM_STATUS CMDC_setRegionId(const uint8_t *value);
SYSTEM_STATUS CMDC_getCatalogueId(uint8_t **value);
SYSTEM_STATUS CMDC_setCatalogueId(const uint8_t *value);
void CMDC_setNetworkId(uint16_t value);
void CMDC_getNetworkId(uint16_t *value);

void CMDC_freeRegionId(void);
void CMDC_freeCatalogueId(void);
void CMDC_FreeOfferIdList(void);

void          CMDC_freeSecuritySchemeAndAuthServer(void);
SYSTEM_STATUS CMDC_setSecuritySchemeAndAuthServer(const uint8_t *value);
SYSTEM_STATUS CMDC_getSecuritySchemeAndAuthServer(uint8_t **value);


SYSTEM_STATUS CMDC_setStbId(const uint8_t *value);
SYSTEM_STATUS CMDC_getStbId(uint8_t **value);
void CMDC_freeStbId(void);
bool CMDC_IsClientInfoSet(void);
SYSTEM_STATUS CMDC_setHouseHoldId(const uint8_t *value);
SYSTEM_STATUS CMDC_getHouseHoldId(uint8_t **value);
void CMDC_freeHouseHoldId(void);

void CMDC_setIsVodPdlConversionNeeded(bool value);
void CMDC_getVodPdlConversionNeeded(bool *value);

void CMDC_setIsCmdcEncodingNeeded(bool value);
void CMDC_getIsCmdcEncodingNeeded(bool *value);

void CMDC_setIsCatalougeOnbootNeeded(bool value);
void CMDC_getIsCmdcCatalougeOnbootNeeded(bool *value);


void CMDC_setSystemLocatorProtocol(Cmdc_ProtocolSpecificsystemLocator value);
void CMDC_getSystemLocatorProtocol(Cmdc_ProtocolSpecificsystemLocator *value);

SYSTEM_STATUS CMDC_setCountryCode(const uint8_t *countryCode);
SYSTEM_STATUS CMDC_setVersion(const uint8_t *version);
SYSTEM_STATUS CMDC_getCountryCode(uint8_t *countryCode);
SYSTEM_STATUS CMDC_getVersion(uint8_t **version);
void CMDC_resetCountryCode(void);
void CMDC_freeDeviceVersion(void);
void            CMDC_FreeCmdcServerLocation(void);
SYSTEM_STATUS   CMDC_setCmdcServerLocation(const uint8_t *value);
bool            CMDC_IsServerLocationSet(void);
SYSTEM_STATUS CMDC_getCmdcInternalServerLocation(uint8_t **value);
void CMDC_URL_Strcat(char *requestURL, const char *appendString);

SYSTEM_STATUS CMDC_SetOfferIdList(uint32_t numOfferIds,const uint32_t *entitledOfferIdList);
SYSTEM_STATUS CMDC_GetOfferIdList(cmdc_entitledOfferListStruct *entitledOfferListStruct);


SYSTEM_STATUS CMDC_SetCookieListener(CMDC_CookieType_t cookieType,
                                            CMDC_API_OfferCookieListener offerCookieListener);
SYSTEM_STATUS CMDC_SetCookie(CMDC_CookieType_t cookieType,const uint8_t*value);
SYSTEM_STATUS CMDC_GetCookie(CMDC_CookieType_t cookieType, uint8_t**value);
SYSTEM_STATUS CMDC_ClearCookie(CMDC_CookieType_t cookieType);
void CMDC_FreeCmdcCookieList(void);

SYSTEM_STATUS CMDC_EncodeUri(const char  * raw_url,
                             char       ** p_encoded_url);

void * CMDC_IntToPtr(uint32_t inUInt);

BOOLEAN CMDC_IsDeviceConfigAvailable(Cmdc_DeviceInfoConfigMask mask_value);


/*make this as 1 to print repsonse/request exceeding 300 characters*/
#define PRINT_FULL_BUFFER 0

#if PRINT_FULL_BUFFER
void Cmdc_PrintFullBuffer(char *funcName, char *preStr, uint8_t *buffer);

#define CMDC_PRINT_FULL_BUFFER(preStr, buffer) Cmdc_PrintFullBuffer(__FUNCTION__, preStr, buffer)
#endif

#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) /*enabling it for fusion*/

/*make the value of this macro 1 to enable logs to check request, reseponse,
object creation/deletion from different components*/
#define CMDC_REQ_RESP_DBG 1
#else

#define CMDC_REQ_RESP_DBG 0

#endif

#endif
