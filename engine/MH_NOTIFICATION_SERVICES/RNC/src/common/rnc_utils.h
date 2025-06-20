/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef RNC_UTILS_H_
#define RNC_UTILS_H_

#include <string.h>
#include <semaphore.h>
#include "systemtime.h"
#include "system_common.h"
#include "systemutil_ctx.h"
#include "diag_log.h"
#include <arpa/inet.h>
#include "rnc_err.h"

#define SERVER_ADDRESS_LEN (256u)
#define MSEC (1000u)
#define RNC_CFG_FILE_NAME               "rnc.cfg"
#define RNC_DEF_MAX_UDP_MESSAGE_SIZE    (0xFFFFu)
#define RNC_UTILS_KEY_LEN_MAX           (64U)
#define STB_ID_STR_LEN                  (16u)
#define FROM_STR_LEN                    (64u)
#define TO_STR_LEN                      (64u)

#define VWS_CFG_FILE_NAME               "vws.cfg"
#define RNC_DEFAULT_GW_PORT_NO          4730U

typedef enum ASN1_INPUT_TYPE_tag
{
    E_ASN1_INPUT_TYPE_UNDEF,
    E_ASN1_INPUT_TYPE_SIGNED,
    E_ASN1_INPUT_TYPE_CLEAR
}ASN1_INPUT_TYPE;

#define DEFAULT_RETRY_INTERVAL          (180U)

extern DIAG_LOG_uiSegmentId_t    g_rnc_diag_handle;
/** @cond PRIVATE_API */
struct sockaddr_storage;

/* This is used for allocating IP string. As of now only IPv4 is supported
  */
#define  IPV4_ADDRESS_STRING_LENGTH 16

#define DEFAULT_RETRY_INTERVAL_MIN    10
#define DEFAULT_RETRY_INTERVAL_MAX    180
#define DEFAULT_RETRY_INTERVAL_STEP   10

void RNC_UTILS_Init(void);
void RNC_UTILS_Term(void);

/*============================= Pack functions ==================================*/
/*===========================================================================*/
/**  @brief Convert array to unsigned long.
  *
  *  @retval    #The number of bytes been copied.
  */
/*===========================================================================*/
int RNC_UTILS_LongTo4bytes (unsigned long value, unsigned char *target);

/*===========================================================================*/
/**  @brief Convert array to unsigned short.
  *
  *  @retval    #The number of bytes been copied.
  */
/*===========================================================================*/
int RNC_UTILS_ShortTo2bytes (unsigned short value,unsigned char *target_p);

/*===========================================================================*/
/**  @brief Convert array to pointer.
  *
  *  @retval    #The number of bytes been copied.
  */
/*===========================================================================*/
int RNC_UTILS_PointerToBytes (const void* pointer,unsigned char *target);

/*=========================== Extract functions =================================*/
/*===========================================================================*/
/**  @brief Convert array to unsigned long.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
int RNC_UTILS_4BytesToLong (const unsigned char * src,unsigned long *value);

/*===========================================================================*/
/**  @brief Convert array to unsigned long.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
int RNC_UTILS_2BytesToShort (unsigned char * src,unsigned short *value);
/*===========================================================================*/
/**  @brief Convert array to pointer.
  *
  *  @retval    #The number of bytes been copied.
  */
/*===========================================================================*/
int RNC_UTILS_BytesToPointer (const unsigned char * src,void** pointer);

SYSTEM_STATUS RNC_UTILS_CheckMemoryPool(/* bool */ int is_expect_all_free );

char* RNC_UTILS_GetOnDemandServerPath(void);
void  RNC_UTILS_GetExtIntPorts(unsigned short* pExternalPort, unsigned short* pInternalPort);
int   RNC_UTILS_GetPortMappingEnable(void);
int   RNC_UTILS_GetIpAdapterEnable(void);
bool   RNC_UTILS_GetMWAdapterEnable(void);
int   RNC_UTILS_GetDvbAdapterEnable(void);
/*Get TMS hard coded PID value from config*/
uint16_t   RNC_UTILS_GetTMSPidValue(void);
/*set TMS PID value from PMT*/
void   RNC_UTILS_SetTMSPidValue(uint16_t curr_tms_pid);
/*Get TMS hard coded table ID value from config*/
uint8_t   RNC_UTILS_GetTMSTableIdValue(void);
/*Globlal filtering run time configuratoin Enable-1 Disable-0*/
bool   RNC_UTILS_GetGlobalFilteringEnable(void);
int   RNC_UTILS_GetProfileBasedFilteringEnable(void);
/*===========================================================================*/
int   RNC_UTILS_SetDeliveryChannel(bool *pEnable);
/* ===================================================
 * RNC_UTILS_GetUniqueAddressingType return:
 * 0 -- STB_ID
 * 1 -- VIEWING_CARD_ID
 * 2 -- SCMS_ID
 * 3 -- SUBSCRIBER_ID
 * 101 -- undefined type...
 ===================================================== */
int   RNC_UTILS_GetUniqueAddressingType(void);
/*=====================================================*/

uint32_t   RNC_UTILS_GetSubscriberIDValuefromConfig(void);

uint32_t   RNC_UTILS_GetSmartCardAccessEnableStatus(void);

/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: For getting TMS filtering mode */
uint32_t   RNC_UTILS_GetTMSFilteringMode(void);
/* END_IRIS_DATA_TMS_PAM */

int   RNC_UTILS_GetUseGlobalMessages(void);
int   RNC_UTILS_GetUseCpeIdFixedFormat10Digits(void);
int      RNC_UTILS_GetIsMemoryLeakAsError(void);
const char* RNC_UTILS_GetDBPath(void);
const char* RNC_UTILS_GetMsgboxImp(void);
uint32_t RNC_UTILS_GetRandom(uint32_t min, uint32_t max);
int   RNC_UTILS_IsHttpStatusCodeOK(uint32_t http_status_code);
void  RNC_UTILS_ParseParams(char** ppUrl, size_t urlStrLen, char** ppParams);

uint32_t RNC_UTILS_B2U(int cnd, uint32_t multiplier);

SYSTEM_STATUS RNC_UTILS_SetRncStat(SYSTEM_STATUS status);
SYSTEM_STATUS RNC_UTILS_SetExtRncStat(SYSTEM_STATUS status);

uint32_t RNC_UTILS_GetRandomRange4FirstCall(uint32_t def_value);
uint32_t RNC_UTILS_GetXmppRetryTimeVal(uint32_t def_value);
uint32_t RNC_UTILS_GetRetryDuration5XX(void);
uint32_t RNC_UTILS_GetXclPingTimeOut(uint32_t def_value);

uint32_t RNC_UTILS_GetOneHourDuration(uint32_t def_value);

uint32_t RNC_UTILS_GetDbAttainedHeadersMaxSize(uint32_t def_value);
uint32_t RNC_UTILS_GetDbUndeliveredMessagesMaxSize(uint32_t def_value);

uint32_t RNC_UTILS_GetConnectionTimeOut(uint32_t def_value);

SYSTEM_STATUS RNC_UTILS_GetMemPoolParams(char* name, char* pool_name, uint32_t* pool_flags, uint32_t* pool_size );
/* =====================================================
 * RNC_UTILS_GetIpProtocolVersion return
 */
#define RNC_TMS_IP_PROTOCOL_VERSION_1_0     (0u)
#define RNC_TMS_IP_PROTOCOL_VERSION_1_1     (1u)
uint32_t RNC_UTILS_GetIpProtocolVersion(uint32_t def_value);
/*====================================================*/
/*=== Memory pool functions =================================================*/
#if IS_DIAG_OUTPUT
void* dbg_RNC_UTILS_Alloc(uint32_t s, int line_num, char *file_name );
void  dbg_RNC_UTILS_CheckFreeSetNull(void **p, int line_num, char *file_name );
void* dbg_RNC_UTILS_ReAlloc(void *p, uint32_t s, int line_num, char *file_name );

#define RNC_UTILS_Alloc(X) dbg_RNC_UTILS_Alloc(X, __LINE__, __FILE__)
#define RNC_UTILS_CheckFreeSetNull(X) dbg_RNC_UTILS_CheckFreeSetNull(X, __LINE__, __FILE__)
#define RNC_UTILS_ReAlloc(X, S) dbg_RNC_UTILS_ReAlloc(X, S, __LINE__, __FILE__)
#else
void* RNC_UTILS_Alloc(uint32_t s);
void  RNC_UTILS_CheckFreeSetNull(void **p);
void* RNC_UTILS_ReAlloc(void *p, uint32_t s);
#endif
SYSTEM_STATUS __CtxFree(void *ptr);
void  __voidCtxFree(void *ptr);
void* __CtxAlloc(uint32_t s);
void* __CtxReAlloc(void *p, uint32_t s);
/*===========================================================================*/
SYSTEM_STATUS RNC_UTILS_Memory_Init(void);
SYSTEM_STATUS RNC_UTILS_Memory_Term(void);
SYSTEM_STATUS RNC_UTILS_MemoryPoolCreateP(void **pool,
                                           char *name, uint32_t flags, void *baseAddr,
                                           uint32_t initialSize, uint32_t chunkSize,
                                           uint32_t maxSize);
SYSTEM_STATUS RNC_UTILS_MemoryPoolDestroyP(void *pool);
SYSTEM_STATUS RNC_UTILS_CreateMtContext(char* name, SYSTEMUTIL_CTX_Context* context);
SYSTEM_STATUS RNC_UTILS_DestroyMtContext(SYSTEMUTIL_CTX_Context* context);
/*===========================================================================*/
#include <semaphore.h>

#define MAX_SEM_NAME_LEN sizeof("SEMFFFFFFFF")

typedef struct RNC_SEM_t_tag {
    sem_t *pSem;
    char sem_name[MAX_SEM_NAME_LEN];
} RNC_SEM_t;

#define RNC_SEM_NULL { .pSem = NULL }

SYSTEM_STATUS RNC_UTILS_CreateSem(RNC_SEM_t *sem);
SYSTEM_STATUS RNC_UTILS_DestroySem(RNC_SEM_t *sem);
SYSTEM_STATUS RNC_UTILS_LockSem(RNC_SEM_t *sem);
SYSTEM_STATUS RNC_UTILS_UnlockSem(RNC_SEM_t *sem);
bool RNC_UTILS_IsAllocSem(RNC_SEM_t *sem);
/*===========================================================================*/
int RNC_UTILS_IncrementIndex(int max_value, int current_value);
/*===========================================================================*/
int RNC_UTILS_Base64_Decode(const char *src, uint32_t len, char **res);
int RNC_UTILS_Base64_Encode(const char *src, uint32_t len, char **res);
/*===========================================================================*/
int   RNC_UTILS_AllowUnsignedMsgViaIP(void);
/*===========================================================================*/
SYSTEMTIME_TIMEDATE RNC_UTILS_UnixTime2SystemTime(time_t unix_time);
/*===========================================================================*/
uint32_t RNC_UTILS_GetCpeId4Override(void);
/*===========================================================================*/
void RNC_UTILS_ResetRegistrationRetryInterval(void);
/*===========================================================================*/
void RNC_UTILS_StepRegistrationRetryInterval(void);
/*===========================================================================*/
uint32_t RNC_UTILS_GetRegistrationRetryInterval(void);
/*===========================================================================*/
uint32_t RNC_UTILS_CRC32(char *buffer, size_t length);

/*===========================================================================*/
void RNC_OS_GetMonotonic(struct timespec *pTimeObject);
/*===========================================================================*/
int RNC_UTILS_RncEnable(void);
/*===========================================================================*/
uint32_t RNC_UTILS_GetXMPPPortOffset(void);
/*===========================================================================*/
uint32_t RNC_UTILS_GetXMPPTimer(void);
/*===========================================================================*/
int RNC_UTILS_GetCheckNetworkStatus(void);
/*===========================================================================*/
uint32_t RNC_UTILS_GetHttpSecurityMode(void);
/*===========================================================================*/
/* This is the max length for a node name which is defined in the rnc.cfg file */
#define         PUBSUB_NODE_MAX_LEN   25

typedef struct RNC_XMPP_CONFIG_tag
{
    uint16_t    connectionManagerPort;
    uint32_t    connectionManagerTimeout;
    char        *pConnectionManagerAddress;
    char        *pPassword;
    char        *pMyJid;
    char        *pMyResource;
    char        *pToJid;
    char        *pToResource;
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    char        *pPubsubJid;
    uint16_t    connectionManagerNoOfPubsubNodes;
    uint32_t    maxNoOfNodesSupported;
    char        *pPubsubNodes[PUBSUB_NODE_MAX_LEN];
#endif
} RNC_XMPP_CONFIG;
/* ===========================================================================
 * RNC_UTILS_WildcardMatch
 *
 *      input    - Input string to match
 *      pattern  - Match mask that may contain wildcards like '?' and '*'
 *                   A '?' sign matches any character, except an empty string.
 *                    A '*' sign matches any string inclusive an empty string.
 *                    When pattern is "" will return a no match
 *                    "\?" and "\*" - not supported.
 *        caseSensitive - case sensitive. If 0 characters are compared caseless.
 *
 * Return
 *         0 - no match
 *         1 - match
============================================================================== */
int RNC_UTILS_WildcardMatch(char* input, char* pattern, int caseSensitive, int info);
/*===========================================================================*/
void RNC_UTILS_SetZombie(bool bZombie);
bool RNC_UTILS_IsZombie(void);
/*===========================================================================*/
bool RNC_UTILS_GetForwarderEnable(void);
bool RNC_UTILS_GetForwardRecipientEnable(void);

SYSTEMTIME_TIMEDATE RNC_UTILS_GetIPclientExpiration(void);

int RNC_UTILS_MakeTmsEncapsulatedMsg(uint32_t destinationID, char* broadcaster, int asn1payload_size, uint8_t *asn1payload, char **message);

void RNC_UTILS_DumpBuffer(const char* name, uint8_t *buf, uint32_t bufLen);
/*===========================================================================*/
const char* RNC_UTILS_GetCertificateFileName(void);
uint32_t RNC_UTILS_GetGWServerPortno(void);

#endif /*RNC_UTILS_H_*/
