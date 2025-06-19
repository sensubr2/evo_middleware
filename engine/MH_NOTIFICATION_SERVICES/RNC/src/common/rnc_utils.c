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

#include <memory.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include "rnc_utils.h"
#define BG_TRACE false /* true */
#include "rnc_err.h"
#include "rnc_cfg.h"
#include "rnc_mt.h"

#ifdef IOS_CONFIG
#include <mach/clock_types.h>
#include <mach/mach_time.h>
#endif
#include <errno.h>
#include <string.h>
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "http_api.h"

 /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#define RNC_ILLEGAL_PORT             (0x0fff0000U)

#define RNC_MEM_POOL_NAME_LEN_MAX    (64U)
#define RNC_MEM_POOL_SIZE            (8192U)
#define RNC_MEM_POOL_FLAGS           (0U)
#define RNC_XMPP_PORT_OFFSET         (0)
#define RNC_HB_XMPP_TIMER            (0)

#define RNC_TMS_IP_PROTOCOL_VERSION_1_0_STR        "1.0"
#define RNC_TMS_IP_PROTOCOL_VERSION_1_1_STR        "1.1"
#define RNC_TMS_IP_PROTOCOL_VERSION_1_0_STR_LEN    3
#define RNC_UNIQUE_ADDRESSING_TYPE_0_STR           "STB_ID"
#define RNC_UNIQUE_ADDRESSING_TYPE_0_STR_LEN       6
#define RNC_UNIQUE_ADDRESSING_TYPE_1_STR           "VIEWING_CARD_ID"
#define RNC_UNIQUE_ADDRESSING_TYPE_1_STR_LEN       15
#define RNC_UNIQUE_ADDRESSING_TYPE_2_STR           "SCMS_ID"
#define RNC_UNIQUE_ADDRESSING_TYPE_2_STR_LEN       7
/* Subscriber_id also added as unique addressing type. */
#define RNC_UNIQUE_ADDRESSING_TYPE_3_STR           "SUBSCRIBER_ID"
#define RNC_UNIQUE_ADDRESSING_TYPE_3_STR_LEN       13
#define RNC_ON_DEMAND_SERVER_PATH_STR              "stam/path"
#define RNC_ON_DEMAND_SERVER_PATH_STR_LEN          9

static    MEMMAN_API_MemoryPoolHandle*      g_mem_pool_handle = NULL;
static  char                                g_pool_name[RNC_MEM_POOL_NAME_LEN_MAX] = { 0,};
static  char                                g_stam_name[RNC_MEM_POOL_NAME_LEN_MAX] = { 0,};

DIAG_LOG_uiSegmentId_t                      g_rnc_diag_handle = DIAG_LOG_INVALID_SEGMENTID;

static uint32_t     g_len = 0U;
static char         g_res[SERVER_ADDRESS_LEN] = { 0,};
static char         g_path[64] = "";

static int32_t      g_alloc_free_counter;
static uint32_t     g_out_of_memory;

static char         g_rv[ RNC_UTILS_KEY_LEN_MAX ] = { 0,};
uint32_t            g_rv_len = 0u;

#define NUM_PORTS   2
static uint32_t     g_port[ NUM_PORTS ] = {RNC_ILLEGAL_PORT, RNC_ILLEGAL_PORT};

static uint32_t     g_pool_size;
static uint32_t     g_pool_flags;
static char         g_g_pool_name[ RNC_UTILS_KEY_LEN_MAX ] = { 0,};

static bool         g_zombie = false;

/*===========================================================================*/
#define NUM_RESULTS (38)
#define g_result_PortMappingEnable                  g_result[0]
#define g_result_IP_AdapterEnable                   g_result[1]
#define g_result_DVB_AdapterEnable                  g_result[2]
#define g_result_UniqueAddressingType               g_result[3]
#define g_result_UseGobalMessages                   g_result[4]
#define g_result_IsMemoryLeakAsError                g_result[5]
#define g_result_RandomRange4FirstCall              g_result[6]
#define g_result_RetryDuration5XX                   g_result[7]
#define g_result_OneHourDuration                    g_result[8]
#define g_result_FREE                               g_result[9]
#define g_result_UseGlobalMessages                  g_result[10]
#define g_result_DB_AttainedHeadersMaxSize          g_result[11]
#define g_result_DB_UndeliveredMessagesMaxSize      g_result[12]
#define g_result_DVB_ProfileBasedFilteringEnable    g_result[13]
#define g_result_AllowUnsignedMessagesViaIP         g_result[14]
#define g_result_ConnectionTimeOut                  g_result[15]
#define g_result_IP_ProtocolVersion                 g_result[16]
#define g_result_CpeId4Override                     g_result[17]
#define g_result_CheckNetworkStatus                 g_result[18]
#define g_result_ForwarderEnable                    g_result[19]
#define g_result_ForwardRecipientEnable             g_result[20]
#define g_result_XclPingTimeOut                     g_result[21]
#define g_result_IPclientExpiration                 g_result[22]
#define g_result_MW_AdapterEnable                   g_result[23]
#define g_result_HttpSecurityMode                   g_result[24]
#define g_result_RegistrationRetryIntervalMin       g_result[25]
#define g_result_RegistrationRetryIntervalMax       g_result[26]
#define g_result_RegistrationRetryIntervalStep      g_result[27]
#define g_result_XmppPortOffset                     g_result[28]
#define g_result_HB_XmppTimer                       g_result[29]
#define g_result_Xmpp_RetryTimer                    g_result[30]
#define g_result_SubscriberID                       g_result[31]
#define g_result_TMSPidValue                        g_result[32]
#define g_result_TMSTableIdValue                    g_result[33]
#define g_result_GlobalFilteringEnable              g_result[34]
#define g_result_SmartCardAccessEnable              g_result[35]
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: TMS filtering mode */
#define g_result_TMSFilteringMode                   g_result[36]
/* END_IRIS_DATA_TMS_PAM */

static uint32_t                                     g_result[NUM_RESULTS] = {0x00ffffffu};
static uint32_t g_current_registration_retry_interval;
static int    utils_init_counter = 0;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
SYSTEM_STATUS __CtxFree(void *ptr);
void* __CtxAlloc(uint32_t s);
static int rncCtxPrintMsg(char *msg);
static int rncCtxPrintError(char *msg);

static uint8_t decode2ascii(const uint8_t src);
static bool IsBase64Symbol(const uint8_t src);
static SYSTEM_STATUS CheckMemoryPool(const char* title,
                                    /* MEMMAN_API_MemoryPoolHandle */ void* pool,
                                    /* DIAG_LOG_uiSegmentId_t */ unsigned int segment,
                                    /* bool */ int is_expect_all_free );
static void rnc_utils_reset(void);
static void rnc_utils_load_cfg_val(void);
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
static void rnc_utils_reset(void)
{
    int i;
    /* wichout DIAG!!! */
    g_len = 0U;
    g_path[0] = '\0';

    for( i = 0; i < NUM_PORTS; i++ )
    {
        g_port[ i ] = RNC_ILLEGAL_PORT;
    }

    for( i = 0; i < NUM_RESULTS; i++ )
    {
        g_result[ i ] = 0x00ffffffu;
    }
    g_alloc_free_counter = 0;
    g_out_of_memory = 0u;

    g_rv[ 0 ] = '\0';
    g_rv_len = 0u;

    g_pool_size = 0u;
    g_pool_flags = 0u;
    g_g_pool_name[0] = '\0';

    g_zombie = false;
}

void RNC_UTILS_Init(void)
{
    if( 0 > utils_init_counter )
    {
        return;
    }

    if( 0 == utils_init_counter )
    {
        rnc_utils_reset();
        (void)RNC_UTILS_Memory_Init();
        (void) rnc_utils_load_cfg_val();
    }
    utils_init_counter++;
}

void RNC_UTILS_Term(void)
{
    if( 1 > utils_init_counter )
    {
        return;
    }

    if( 1 == utils_init_counter )
    {
        /* wichout DIAG!!! */
        (void)RNC_UTILS_Memory_Term();
        rnc_utils_reset();
    }
    utils_init_counter--;
}

/*===========================================================================*/
/*lint -save -e818*/
int RNC_UTILS_LongTo4bytes (unsigned long value, unsigned char *target_p)
{
    unsigned char *target = target_p;

    target[0] = (unsigned char)(value>>24U);
    target[1] = (unsigned char)((value & 0xff0000U)>>16U);
    target[2] = (unsigned char)((value & 0xff00U)>>8U);
    target[3] = (unsigned char)(value & 0xffU);
    return (4);
}
/*lint -save +e818*/

/*===========================================================================*/
int RNC_UTILS_ShortTo2bytes (unsigned short value,unsigned char *target_p)
{
    unsigned char * target = target_p;

    target[0]  =(unsigned char)((value & 0xff00U)>>8U);
    target[1]  =(value & 0xffU);
    return (2);
}

/*===========================================================================*/
int RNC_UTILS_PointerToBytes (const void* pointer,unsigned char * target)
{
    size_t pointer_length = sizeof(void*);

    memcpy((void*)target,(void*)&pointer,pointer_length);
    return (int)pointer_length;
}

/*===========================================================================*/
int RNC_UTILS_4BytesToLong (const unsigned char * src,unsigned long *value)
{
    *value=(((unsigned long)(src [0]) * 0x1000000u) + ((unsigned long)(src [1]) * 0x10000u) + ((unsigned long)(src [2]) * 0x100u) + (unsigned long)(src[3]));
    return (4);
}

/*===========================================================================*/
int RNC_UTILS_2BytesToShort (unsigned char *src, unsigned short *value)
{
    *value=(((unsigned short)(src [0]) * 0x100) + (unsigned short)(src[1]));
    return (2);
}

/*===========================================================================*/
int RNC_UTILS_BytesToPointer (const unsigned char * src,void** pointer)
{
    size_t pointer_length = sizeof(void*);

    memcpy((void*)pointer,(void*)src,pointer_length);
    return (int)pointer_length;
}

SYSTEM_STATUS RNC_UTILS_CheckMemoryPool(/* bool */ int is_expect_all_free )
{
    return CheckMemoryPool( g_pool_name, g_mem_pool_handle, g_rnc_diag_handle, is_expect_all_free );
}

/*===========================================================================*/
SYSTEM_STATUS CheckMemoryPool(const char* title, void* pool, unsigned int segment, int is_expect_all_free)
{
    SYSTEM_STATUS                    status  = RNC_MSG_STATUS_OK;
#if IS_DIAG_OUTPUT
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    uint32_t                        total_size;
    uint32_t                        free_size;
    uint32_t                        max_alloc_size;
    uint32_t                        curr_alloc_size;
    uint32_t                        diag_level = (uint32_t)DIAG_CMN_TRACE_INFO;
    const char*                        formALL = "Check %s MemPoll: t:%d, u:%d, f:%d, max alloc:%d, alloc-free counter:%d, out of memory count:%u";
    const char*                        formTotalAndFree = "Check %s MemPoll: t&f:%d, max alloc:%d";
    MEMMAN_API_MemoryPoolHandle*    pPool = (MEMMAN_API_MemoryPoolHandle*)pool;
    DIAG_DECLARE_FUNCTION("CheckMemoryPool");

    total_size = MEMMAN_API_GetMemorySizeP( pPool, MEMMAN_API_MemInfoPoolTotalSize );
    free_size = MEMMAN_API_GetMemorySizeP( pPool, MEMMAN_API_MemInfoPoolFreeSize );
    max_alloc_size = MEMMAN_API_GetMemorySizeP( pPool, MEMMAN_API_MemInfoMaxAllocatedSize );
    curr_alloc_size = total_size - free_size;

    if( ( max_alloc_size >= total_size ) || ( 0u != g_out_of_memory ) )
    {
        diag_level = (uint32_t)DIAG_CMN_TRACE_FATAL;
    }
    else if( ( ( 0u != curr_alloc_size ) || ( 0 != g_alloc_free_counter ) ) && ( true == is_expect_all_free ) )
    {
        diag_level = (uint32_t)DIAG_CMN_TRACE_ERROR;
    }
    else if ( ( total_size - 512u ) <= max_alloc_size )
    {
        diag_level = (uint32_t)DIAG_CMN_TRACE_WARN;
    }
    else
    {
        diag_level = (uint32_t)DIAG_CMN_TRACE_INFO;
    }
    switch( diag_level )
    {
    case DIAG_CMN_TRACE_FATAL:
        DIAG_LOG_FATAL((DIAG_LOG_uiSegmentId_t)segment, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size, g_alloc_free_counter, g_out_of_memory ) );
        status  = RNC_MSG_STATUS_FAILURE;
        break;
    case DIAG_CMN_TRACE_ERROR:
        DIAG_LOG_ERROR((DIAG_LOG_uiSegmentId_t)segment, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size, g_alloc_free_counter, g_out_of_memory ) );
        status  = RNC_MSG_STATUS_FAILURE;
        break;
    case DIAG_CMN_TRACE_WARN:
        if( ( 0 == g_alloc_free_counter ) && ( true == is_expect_all_free ) )
        {
            DIAG_LOG_WARN((DIAG_LOG_uiSegmentId_t)segment, (formTotalAndFree, title, total_size, max_alloc_size ) );
        }
        else
        {
            DIAG_LOG_WARN((DIAG_LOG_uiSegmentId_t)segment, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size, g_alloc_free_counter, g_out_of_memory ) );
        }
        break;
    case DIAG_CMN_TRACE_INFO:
    default:
        if( ( 0 == g_alloc_free_counter ) && ( true == is_expect_all_free ) )
        {
            DIAG_LOG_INFO((DIAG_LOG_uiSegmentId_t)segment, (formTotalAndFree, title, total_size, max_alloc_size ) );
        }
        else
        {
            DIAG_LOG_INFO((DIAG_LOG_uiSegmentId_t)segment, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size, g_alloc_free_counter, g_out_of_memory ) );
        }
        break;
    }
    if( ( true == is_expect_all_free ) && ( curr_alloc_size > 0 ) )
    {
        //(void)MEMMAN_API_CheckMemoryP( pPool, MEMMAN_API_MEMSTATUS_ALL );
        /*
         * add PROJECT_DEFINES+=MEMMAN_FORCE_ALLOC_DEBUG to rnc_test_server makefile
         * add TRACE_LEVEL_MEMMAN = "AFEWI" to diag.cfg
        */
    }

#endif
#endif
    return status;
}

char* RNC_UTILS_GetOnDemandServerPath()
{
    return g_res;
}

void  RNC_UTILS_GetExtIntPorts(unsigned short* pExternalPort, unsigned short* pInternalPort)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetExtIntPorts");

    *pInternalPort = (uint16_t)g_port[ 0 ];
    *pExternalPort = (uint16_t)g_port[ 1 ];

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Recommended external UDP port = %u(0x%04X), internal UDP port = %u(0x%04X)",
                                        *pExternalPort, *pExternalPort,
                                        *pInternalPort, *pInternalPort));
}

int    RNC_UTILS_GetPortMappingEnable(void)
{
    int port_enable = 0;

    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetPortMappingEnable");
    port_enable = ( ( 0u == g_result_PortMappingEnable ) ? 0 : 1 );

    return port_enable;
}

int   RNC_UTILS_GetIpAdapterEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetIpAdapterEnable");

    return g_result_IP_AdapterEnable;
}

bool   RNC_UTILS_GetMWAdapterEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetMWAdapterEnable");

    return g_result_MW_AdapterEnable;
}

int   RNC_UTILS_GetDvbAdapterEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetDvbAdapterEnable");

    return g_result_DVB_AdapterEnable;
}

bool   RNC_UTILS_GetGlobalFilteringEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetDvbAdapterEnable");

    return g_result_GlobalFilteringEnable;
}

/*Get current TMS PID, which is used for PAM filtering*/
uint16_t RNC_UTILS_GetTMSPidValue(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetTMSPidValue");

    return (uint16_t)g_result_TMSPidValue;
}

/*Store current TMS PID, which is used for PAM filtering*/
void RNC_UTILS_SetTMSPidValue(uint16_t curr_tms_pid)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_SetTMSPidValue");

    g_result_TMSPidValue = (uint32_t)curr_tms_pid;
}

uint8_t   RNC_UTILS_GetTMSTableIdValue(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetTMSTableIdValue");

    return g_result_TMSTableIdValue;
}

int   RNC_UTILS_GetProfileBasedFilteringEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetProfileBasedFilteringEnable");

    return g_result_DVB_ProfileBasedFilteringEnable;
}

int RNC_UTILS_SetDeliveryChannel(bool *pEnable)
{
    int res;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_SetDeliveryChannel");

    res = ( g_result_IP_AdapterEnable != pEnable[ RNC_CFG_DELIVERY_CHANNEL_IP ] ) ||
          ( g_result_DVB_AdapterEnable != pEnable[ RNC_CFG_DELIVERY_CHANNEL_MPEG ] );
    g_result_IP_AdapterEnable = pEnable[ RNC_CFG_DELIVERY_CHANNEL_IP ];
    g_result_DVB_AdapterEnable = pEnable[ RNC_CFG_DELIVERY_CHANNEL_MPEG ];
    DIAG_LOG_INFO(g_rnc_diag_handle, ("IP channel %sable, DVB channel %sable %s",
                                        g_result_IP_AdapterEnable?"En":"Dis",
                                        g_result_DVB_AdapterEnable?"En":"Dis",
                                        res? ". Delivery Channels status will be update!":""));
    return res;
}


int   RNC_UTILS_GetUniqueAddressingType(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetUniqueAddressingType");

    return g_result_UniqueAddressingType;
}


uint32_t   RNC_UTILS_GetSubscriberIDValuefromConfig(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetSubscriberIDValuefromConfig");

    return g_result_SubscriberID;
}

uint32_t   RNC_UTILS_GetSmartCardAccessEnableStatus(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetSmartCardAccessEnableStatus");

    return g_result_SmartCardAccessEnable;
}

/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: For retreiving TMS filtering mode */
uint32_t   RNC_UTILS_GetTMSFilteringMode(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetTMSFilteringMode");

    return g_result_TMSFilteringMode;
}
/* END_IRIS_DATA_TMS_PAM */

int   RNC_UTILS_GetUseGlobalMessages(void)
{
    int use_global_msg= 0;

    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetUseGlobalMessages");
    use_global_msg = ( ( 0u == g_result_UseGobalMessages ) ? 0 : 1 );

    return use_global_msg;
}

const char* RNC_UTILS_GetDBPath(void)
{
    const char *rv = g_path;
#if 0
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    SYSTEM_STATUS pdmFsInit = PDM_FS_STATUS_FAILURE;
    SYSTEMCONFIG_HANDLE    cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char partitionName[32];
    uint32_t numRead = sizeof(partitionName) - 1;

    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetDBPath");

    if('\0' == g_path[0])
    {
        stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);
        stat = SYSTEMCONFIG_GetStringValue(cfg_file_handle, "SETTINGS", "DB_PARTITION", &numRead, partitionName ); E_AB(stat);
        partitionName[numRead] = '\0';

        pdmFsInit = PDM_FS_Init(); stat = pdmFsInit ; E_AB(stat);
        stat = PDM_FS_GetMountPoint( (const uint8_t *) partitionName, (uint8_t *)g_path, sizeof(g_path)); E_AB(stat);
        stat = RNC_MSG_STATUS_OK;
    }

E_AB_EXIT_LABEL
    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_file_handle)
    {
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }

    if(PDM_FS_STATUS_OK == pdmFsInit)
    {
        (void)PDM_FS_Term();
    }

    if(RNC_MSG_STATUS_OK != stat)
    {
        g_path[0] = '\0';
        rv = NULL;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("DB_Path \"%s\"", rv));
#endif
    return rv;
}

const char* RNC_UTILS_GetMsgboxImp(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetMsgboxImp");

    return g_rv;
}

int   RNC_UTILS_GetUseCpeIdFixedFormat10Digits(void)
{
    int                 i;
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    uint32_t            g_pool_name_len = RNC_MEM_POOL_NAME_LEN_MAX;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetUseGlobalMessages");

    if( 0x00ffffffu == g_result_UseGlobalMessages )
    {
        stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);
        stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                            "ON_DEMAND_SERVER",
                                            "CPE_ID_FIXED_FORMAT_10_DIGITS",
                                            &g_pool_name_len,
                                            g_stam_name ); E_AB(stat);
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );

        if( IS_OK(stat) && ( 0u == g_pool_name_len ) )
        {
            g_result_UseGlobalMessages = 0u;
        }
        else
        {
            g_result_UseGlobalMessages = ( 0 == strncmp( g_stam_name, "YES", 4 ) ) ? 1 : 0;
        }
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(stat) )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error open/read \"%s\"", RNC_CFG_FILE_NAME));
    }
    i = ( ( 0u == g_result_UseGlobalMessages ) ? 0 : 1 );
    return i;
}

int      RNC_UTILS_GetIsMemoryLeakAsError(void)
{
    int is_mem_leak = 0;

    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetIsMemoryLeakAsError");
    is_mem_leak = ( ( 0u == g_result_IsMemoryLeakAsError ) ? 0 : 1 );

    return is_mem_leak;
}

uint32_t RNC_UTILS_GetRandom(uint32_t min, uint32_t max)
{
    uint32_t    k = ( ( max - min ) / (uint32_t)RAND_MAX ) + 1u;

    return ( min + ( ( ((uint32_t)rand()) * k ) % ( max - min ) ) );
}

int RNC_UTILS_IsHttpStatusCodeOK(uint32_t http_status_code)
{
    /* see http://en.wikipedia.org/wiki/List_of_HTTP_status_codes */
    return ( http_status_code < 300 );
}

void    RNC_UTILS_ParseParams(char** ppUrl, size_t urlStrLen, char** ppParams)
{
    char            *p = NULL;
    size_t            len;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_ParseParams");

    E_AB_CND(NULL!=(*ppUrl));
    E_AB_CND(NULL!=(*ppParams));

    p = (char*)memchr( (*ppUrl), '?', urlStrLen );
    if( NULL != p )
    {
        len = strlen( p+1 ) + 1;
        (*ppParams) = RNC_UTILS_ReAlloc( (void*)(*ppParams), (uint32_t)(len) );
        E_AB_CND(NULL!=(*ppParams));
        strncpy( (*ppParams), p+1, len - 1 );
        (*ppParams)[ len - 1 ] = '\0';

        *p = '\0';
        len = strlen( (*ppUrl) ) + 1;
        (*ppUrl) = RNC_UTILS_ReAlloc( (void*)(*ppUrl), (uint32_t)(len) );
        E_AB_CND(NULL!=(*ppUrl));
    }
    else
    {
        if( '\0' != (*ppParams)[ 0 ] )
        {
            (*ppParams) = RNC_UTILS_ReAlloc( (void*)(*ppParams), (uint32_t)(2) );
            E_AB_CND(NULL!=(*ppParams));
            (*ppParams)[ 0 ] = '\0';
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

uint32_t RNC_UTILS_B2U(int cnd, uint32_t multiplier)
{
    return cnd ? multiplier : 0u;
}

SYSTEM_STATUS RNC_UTILS_SetRncStat(SYSTEM_STATUS status)
{
    return IS_OK( status ) ? RNC_MSG_STATUS_OK : status;
}

SYSTEM_STATUS RNC_UTILS_SetExtRncStat(SYSTEM_STATUS status)
{
    SYSTEM_STATUS s = status;
    if( RNC_COMP_ID != SYSTEM_STATUS_GET_COMP_ID( s ) )
    {
        if( IS_OK( s ) )
        {
            s = RNC_MSG_STATUS_OK;
        }
        else
        {
            s = RNC_MSG_STATUS_FAILURE;
        }
    }
    return s;
}

SYSTEM_STATUS RNC_UTILS_Memory_Init(void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_Memory_Init");
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    stat = MEMMAN_API_Init();
#else
    DIAG_LOG_INFO(g_rnc_diag_handle, ("USE_NATIVE_ALLOCATES_MEMORY"));
#endif
    return stat;
}

SYSTEM_STATUS RNC_UTILS_Memory_Term(void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_Memory_Term");
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    stat = MEMMAN_API_Term();
#else
    DIAG_LOG_INFO(g_rnc_diag_handle, ("USE_NATIVE_ALLOCATES_MEMORY"));
#endif
    return stat;
}

SYSTEM_STATUS RNC_UTILS_MemoryPoolCreateP(void **ppool,
                                           char *name, uint32_t flags, void *baseAddr,
                                           uint32_t initialSize, uint32_t chunkSize,
                                           uint32_t maxSize)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_MemoryPoolCreateP");
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    stat = MEMMAN_API_MemoryPoolCreateP( (MEMMAN_API_MemoryPoolHandle**)ppool, name, flags, baseAddr,
                                         initialSize, chunkSize, maxSize );
#endif
    return stat;
}

SYSTEM_STATUS RNC_UTILS_MemoryPoolDestroyP(void *pool)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_MemoryPoolDestroyP");
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    stat = MEMMAN_API_MemoryPoolDestroyP( (MEMMAN_API_MemoryPoolHandle*)pool );
#endif
    return stat;
}

/*===========================================================================*/
uint32_t RNC_UTILS_GetRandomRange4FirstCall(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetRandomRange4FirstCall");

    if( 0x00ffffffu == g_result_RandomRange4FirstCall )
    {
        /* def_value if USE_GLOBAL_MESSAGES not present */
        g_result_RandomRange4FirstCall = def_value;
    }

    return g_result_RandomRange4FirstCall;
}

uint32_t RNC_UTILS_GetXmppRetryTimeVal(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetXmppRetryTimeVal");

    if( 0x00ffffffu == g_result_Xmpp_RetryTimer )
    {
        /* def_value if LOGIN_RETRY_TIMER_VAL not present */
        g_result_Xmpp_RetryTimer = def_value;
    }

    return g_result_Xmpp_RetryTimer;
}

uint32_t RNC_UTILS_GetRetryDuration5XX(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetRetryDuration5XX");

     return g_result_RetryDuration5XX;
}

uint32_t RNC_UTILS_GetXclPingTimeOut(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetXclPingTimeOut");

    if( 0x00ffffffu == g_result_XclPingTimeOut )
    {
        /* def_value if USE_GLOBAL_MESSAGES not present */
        g_result_XclPingTimeOut = def_value;
    }

    return g_result_XclPingTimeOut;
}

uint32_t RNC_UTILS_GetOneHourDuration(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetOneHourDuration");

    if( 0x00ffffffu == g_result_OneHourDuration )
    {
        /* def_value if USE_GLOBAL_MESSAGES not present */
        g_result_OneHourDuration = def_value;
    }

    return g_result_OneHourDuration;
}

uint32_t RNC_UTILS_GetDbAttainedHeadersMaxSize(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetDbAttainedHeadersMaxSize");

    if( 0x00ffffffu == g_result_DB_AttainedHeadersMaxSize )
    {
        /* def_value if DB_ATTAINED_HEADERS_MAX_SIZE not present */
        g_result_DB_AttainedHeadersMaxSize = def_value;
    }

    return g_result_DB_AttainedHeadersMaxSize;
}

uint32_t RNC_UTILS_GetDbUndeliveredMessagesMaxSize(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetDbUndeliveredMessagesMaxSize");

    if( 0x00ffffffu == g_result_DB_UndeliveredMessagesMaxSize )
    {
        /* def_value if DB_UNDELIVERED_MESSAGES_MAX_SIZE not present */
        g_result_DB_UndeliveredMessagesMaxSize = def_value;
    }

    return g_result_DB_UndeliveredMessagesMaxSize;
}

uint32_t RNC_UTILS_GetConnectionTimeOut(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetCommunicationTimeOut");

    if( 0x00ffffffu == g_result_ConnectionTimeOut )
    {
        /* def_value if CONNECTION_TIMEOUT not present */
        g_result_ConnectionTimeOut = def_value;
    }

    return g_result_ConnectionTimeOut;
}


/*===========================================================================*/
SYSTEM_STATUS __CtxFree(void *ptr)
{
#if (true == BG_TRACE)
    DIAG_DECLARE_FUNCTION("__CtxFree");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("##@## free:0x%08X",ptr));
#endif

    g_alloc_free_counter--;
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    return MEMMAN_API_FreeStaticP(g_mem_pool_handle, ptr);
#else
    free( ptr );
    return RNC_MSG_STATUS_OK;
#endif
}

void  __voidCtxFree(void *ptr)
{
    if( NULL != ptr )
    {
        (void)__CtxFree( ptr );
    }
}

void* __CtxAlloc(uint32_t s)
{
    void* p;
    DIAG_DECLARE_FUNCTION("__CtxAlloc");

    if( 0U == s )
    {
        s = 4U;
    }
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    p = MEMMAN_API_CallocStaticP( g_mem_pool_handle, 1U, s );
#else
    p = calloc( 1U, s );
#endif
#if (true == BG_TRACE)
    DIAG_LOG_INFO(g_rnc_diag_handle, ("##@## alloc:0x%08X[%d bytes]",p,s));
#endif
    if( NULL != p )
    {
        g_alloc_free_counter++;
    }
    else
    {
        DIAG_LOG_FATAL(g_rnc_diag_handle, ("Out of memory!!! p:0x%08X[%d bytes]",p,s));
        g_out_of_memory++;
    }

    return p;
}

void* __CtxReAlloc(void *p, uint32_t s)
{
    void    *new = p;
    DIAG_DECLARE_FUNCTION("__CtxReAlloc");

#ifndef USE_NATIVE_ALLOCATES_MEMORY
    new = MEMMAN_API_ReallocStaticP(g_mem_pool_handle, p, s);
#else
    new = realloc( p, s );
#endif
#if (true == BG_TRACE)
    DIAG_LOG_INFO(g_rnc_diag_handle, ("##@## realloc:0x%08X -> 0x%08X[%d bytes]",p,new,s));
#endif
    if( ( NULL == p ) && ( NULL != new ) )
    {
        g_alloc_free_counter++;
    }

    if( NULL == new )
    {
        DIAG_LOG_FATAL(g_rnc_diag_handle, ("Out of memory!!! p:0x%08X[%d bytes]",new,s));
        g_out_of_memory++;
    }

    return new;
}

/*===========================================================================*/
static int rncCtxPrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("rncCtxPrintMsg");
    /* MISRA */
    msg = msg;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("%s", msg));
    return 0;
}
/*===========================================================================*/
static int rncCtxPrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("rncCtxPrintError");
    /* MISRA */
    msg = msg;
    DIAG_LOG_ERROR(g_rnc_diag_handle, ("%s", msg));
    return 0;
}
/*=== Memory pool functions =================================================*/
#if IS_DIAG_OUTPUT
void* dbg_RNC_UTILS_Alloc(uint32_t s, int line_num, char *file_name )
{
    void* p;
    DIAG_DECLARE_FUNCTION("dbg_RNC_UTILS_Alloc");

    if( 0U == s )
    {
        s = 4U;
    }
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    //p = (void*)MEMMAN_API_CallocStaticPDebug( mem_pool_handle, 1U, s, "rnc", file_name, line_num );
    p = (void*)MEMMAN_API_CallocStaticP(g_mem_pool_handle, 1U, s);
#else
    p = calloc( 1U, s );
#endif
    if( NULL != p )
    {
        g_alloc_free_counter++;
    }
    else
    {
        DIAG_LOG_FATAL(g_rnc_diag_handle, ("Out of memory!!! p:0x%08X[%d bytes]",p,s));
        g_out_of_memory++;
    }

#if (true == BG_TRACE)
    DIAG_LOG_INFO(g_rnc_diag_handle, ("##@## (%s L:%d) alloc:0x%08X[%d bytes]",file_name,line_num,p,s));
#endif
    return p;
}

void  dbg_RNC_UTILS_CheckFreeSetNull(void **p, int line_num, char *file_name )
{
#if (true == BG_TRACE)
    DIAG_DECLARE_FUNCTION("dbg_RNC_UTILS_CheckFreeSetNull");
#endif
    if( NULL != (*p) )
    {
#if (true == BG_TRACE)
        DIAG_LOG_INFO(g_rnc_diag_handle, ("##@## (%s L:%d) free (see next. line)",file_name,line_num));
#endif
        (void)__CtxFree( (*p) );
        (*p) = NULL;
    }
}

void* dbg_RNC_UTILS_ReAlloc(void *p, uint32_t s, int line_num, char *file_name )
{
    void *new = p;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_ReAlloc");

#ifndef USE_NATIVE_ALLOCATES_MEMORY
    // new = MEMMAN_API_ReallocStaticPDebug(g_mem_pool_handle, p, s,"rnc",file_name,line_num);
    new = MEMMAN_API_ReallocStaticP(g_mem_pool_handle, p, s);
#else
    new = realloc( p, s );
#endif
    if( ( NULL == p ) && ( NULL != new ) )
    {
        g_alloc_free_counter++;
    }

    if( NULL == new )
    {
        DIAG_LOG_FATAL(g_rnc_diag_handle, ("Out of memory!!! p:0x%08X[%d bytes]",new,s));
        g_out_of_memory++;
    }

#if (true == BG_TRACE)
    DIAG_LOG_INFO(g_rnc_diag_handle, ("##@## (%s L:%d) realloc:0x%08X -> 0x%08X[%d bytes]",file_name,line_num,p,new,s));
#endif
    return new;
}
#else /* IS_DIAG_OUTPUT */
void* RNC_UTILS_Alloc(uint32_t s)
{
    return __CtxAlloc( s );
}

void  RNC_UTILS_CheckFreeSetNull(void **p)
{
    if( NULL != (*p) )
    {
        (void)__CtxFree( (*p) );
        (*p) = NULL;
    }
}

void* RNC_UTILS_ReAlloc(void *p, uint32_t s)
{
    return __CtxReAlloc( p, s );
}
#endif /* IS_DIAG_OUTPUT */

/*===========================================================================*/
SYSTEM_STATUS RNC_UTILS_CreateMtContext(char* name, SYSTEMUTIL_CTX_Context* context)
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    uint32_t            pool_size = RNC_MEM_POOL_SIZE;
    uint32_t            pool_flags = RNC_MEM_POOL_FLAGS;
#endif
    static    char        segmentName[RNC_MEM_POOL_NAME_LEN_MAX];
    DIAG_DECLARE_FUNCTION("RNC_UTILS_CreateMtContext");

    /* init diag */
    stat = DIAG_LOG_Init(); E_AB(stat);
    snprintf( segmentName, RNC_MEM_POOL_NAME_LEN_MAX, "%s_%s", name, RNC_UTILS_GetForwardRecipientEnable() ? "IP_STB" : "GW" );
    stat = DIAG_LOG_RegisterTraceSegment((const char*)segmentName,
                                        (uint32_t)(strlen( segmentName )),
                                        NULL,
                                        &g_rnc_diag_handle);

#ifndef USE_NATIVE_ALLOCATES_MEMORY
    stat = MEMMAN_API_Init(); E_AB(stat);

    stat = RNC_UTILS_GetMemPoolParams( name, g_pool_name, &pool_flags, &pool_size );

    stat = MEMMAN_API_MemoryPoolCreateP( &g_mem_pool_handle,                /* Mem pool handle */
                                        g_pool_name,                        /* pool name from cfg file */
                                        pool_flags,                        /* flags */
                                        NULL,                            /* Let MemMan decide address */
                                        pool_size,                        /* size from cfg file */
                                        MEMMAN_API_MEMORY_POOL_NO_CHUNK,/* Pool is not growable */
                                        0U ); E_AB(stat);
#endif
    /* init system util library */
    stat = SYSTEMUTIL_THR_Init(); E_AB(stat);

    /* create context */
    stat = SYSTEMUTIL_CTX_ContextCreate( context,
                                        __CtxAlloc,
                                        __CtxFree,
                                        rncCtxPrintMsg,
                                        rncCtxPrintError); E_AB(stat);
    rncCtxPrintMsg("Context successful created.");

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    return stat;
}

SYSTEM_STATUS RNC_UTILS_DestroyMtContext(SYSTEMUTIL_CTX_Context* context)
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    RNC_MSG_STAT        stat_mem_check = RNC_MSG_STATUS_OK;
    int                    is_memory_leak_as_error = RNC_UTILS_GetIsMemoryLeakAsError();
    DIAG_DECLARE_FUNCTION("RNC_UTILS_DestroyMtContext");

    stat = SYSTEMUTIL_CTX_ContextDestroy( *context );
    (void)SYSTEMUTIL_THR_Term();
    (void)SYSTEMITC_API_Term();

    stat_mem_check = RNC_UTILS_CheckMemoryPool( true );
    if( is_memory_leak_as_error )
    {
        stat |= stat_mem_check;
    }
#ifndef USE_NATIVE_ALLOCATES_MEMORY
    stat |= MEMMAN_API_MemoryPoolDestroyP( g_mem_pool_handle );
    (void)MEMMAN_API_Term();
#endif
    (void)DIAG_LOG_UnregisterTraceSegment(g_rnc_diag_handle);
    g_rnc_diag_handle = DIAG_LOG_INVALID_SEGMENTID;
    (void)DIAG_LOG_Term();

    return stat;
}

SYSTEM_STATUS RNC_UTILS_CreateSem(RNC_SEM_t *sem)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    int ret = 0;
#ifdef IOS_CONFIG
    static uint32_t nextSem;

    snprintf(sem->sem_name, sizeof(sem->sem_name), "SEM%08X", ++nextSem);

    do {
        /* O_EXCL can be used only jointly with O_CREAT */
        sem->pSem = sem_open(sem->sem_name,  O_EXCL | O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO) , 0);
        /* If errno returns EEXIST, destroy the semaphore, if not this a real error */
        if (SEM_FAILED == sem->pSem) {
            if (EEXIST == errno) {
                /* Now that the semaphore has been destroyed, open it again. */
                sem->pSem = sem_open(sem->sem_name, O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO), 0);
            }
        }
        if (SEM_FAILED == sem->pSem) {
            ret = -1;
            break;
        }
    }while(0);
#else
    DIAG_DECLARE_FUNCTION("RNC_UTILS_CreateSem");
    sem->pSem = (sem_t*)RNC_UTILS_Alloc(sizeof(sem_t));
    E_SET(NULL != sem->pSem,stat,RNC_MSG_STATUS_FAILURE);
    ret = sem_init( sem->pSem, 0, 0u );
    if( -1 == ret )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("sem_init(...) return: \"%s\"(%d)", strerror(errno), errno));
        RNC_UTILS_CheckFreeSetNull( (void**)&(sem->pSem) );
        stat = RNC_MSG_STATUS_FAILURE;
        E_GO;
    }
#endif
E_EXIT:
    return stat;
}

SYSTEM_STATUS RNC_UTILS_DestroySem(RNC_SEM_t *sem)
{
#ifdef IOS_CONFIG
    int ret;

    ret = sem_close(sem->pSem);
    if (0 == ret) {
        (void)sem_unlink(sem->sem_name);
    }
    sem->pSem=NULL;
#else
    (void)sem_destroy(sem->pSem);
    RNC_UTILS_CheckFreeSetNull( (void**)&(sem->pSem) );
#endif
    return RNC_MSG_STATUS_OK;
}

SYSTEM_STATUS  RNC_UTILS_LockSem(RNC_SEM_t *sem)
{
    (void)sem_wait(sem->pSem);
    return RNC_MSG_STATUS_OK;
}

SYSTEM_STATUS  RNC_UTILS_UnlockSem(RNC_SEM_t *sem)
{
    (void)sem_post(sem->pSem);
    return RNC_MSG_STATUS_OK;
}

bool RNC_UTILS_IsAllocSem(RNC_SEM_t *sem)
{
    return NULL!=(sem->pSem);
}

/*===========================================================================*/
int RNC_UTILS_IncrementIndex(int max_value, int current_value)
{
    current_value++;
    return (current_value < max_value) ? current_value : 0;
}


/*===========================================================================*/
static uint8_t decode2ascii(const uint8_t src)
{
    if( ( src >= (uint8_t)'A' ) && ( src <= (uint8_t)'Z' ) )
    {
        return ( src - (uint8_t)'A' );
    }

    if( ( src >= (uint8_t)'a' ) && ( src <= (uint8_t)'z' ) )
    {
        return ( ( src - (uint8_t)'a' ) + 26U );
    }

    if( ( src >= (uint8_t)'0' ) && ( src <= (uint8_t)'9' ) )
    {
        return ( ( src - (uint8_t)'0' ) + 52U );
    }

    if( src == (uint8_t)'+' )
    {
        return 62U;
    }

    return 63U;
}

static bool IsBase64Symbol(const uint8_t src)
{
    return (
            ( ( src >= (uint8_t)'A' ) && ( src <= (uint8_t)'Z') ) ||
            ( ( src >= (uint8_t)'a' ) && ( src <= (uint8_t)'z' ) ) ||
            ( ( src >= (uint8_t)'0' ) && ( src <= (uint8_t)'9' ) ) ||
            ( src == (uint8_t)'+' ) ||
            ( src == (uint8_t)'/' ) ||
            ( src == (uint8_t)'=' )
        ) ? true : false;
}

int RNC_UTILS_Base64_Decode(const char *src, uint32_t len, char **res)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_Base64_Decode");
    uint32_t            actualLength = 0u;
#ifdef USE_SYSTEMSTRING_BASE64
    SYSTEM_STATUS       stat;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t            ascii_length = 0u;
    uint8_t*            buffer = NULL;

    if( 256u > len )
    {
        stat = SYSTEMSTRING_Create( (const uint8_t*)src,
                                    (uint8_t)len,
                                    SYSTEMSTRING_ENCODING_BASE64,
                                    SYSTEMLANG_ISO639_any,
                                    false,
                                    &handle );
    }
    else
    {
        stat = SYSTEMSTRING_CreateLong( (const uint8_t*)src,
                                        (uint16_t)len,
                                        SYSTEMSTRING_ENCODING_BASE64,
                                        SYSTEMLANG_ISO639_any,
                                        false,
                                        &handle );
    }
    E_AB(stat);

    stat = SYSTEMSTRING_GetByteLength(  handle,
                                        SYSTEMSTRING_ENCODING_ASCII,
                                        &ascii_length ); E_AB(stat);
    ascii_length++;
    buffer = (uint8_t*)RNC_UTILS_Alloc( ascii_length );
    E_AB_CND( NULL != buffer );

    stat = SYSTEMSTRING_GetBytes( handle,
                                  SYSTEMSTRING_ENCODING_ASCII,
                                  ascii_length,
                                  &actualLength,
                                  buffer ); E_AB(stat);
    *res = (char*)buffer;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    (void)SYSTEMSTRING_Destroy( handle );
#else
    uint32_t     i;
    uint8_t     ascii1, ascii2, ascii3, ascii4;
    uint32_t    resLen = 3u * ( len / 4u ) + 5u;
    uint8_t        *p;

    (*res) = NULL;
    actualLength = 0U;

    for( i = 0U; i < len; i++ )
    {
        E_CND(IsBase64Symbol(src[i]) == true);
    }

    p = NULL;
    p = (uint8_t*)RNC_UTILS_Alloc( resLen );
    E_CND((NULL!=p));

    for( i = 0U; i < len; i += 4U )
    {
        ascii1 = decode2ascii( (uint8_t)src[ i ] );
        ascii2 = decode2ascii( (uint8_t)src[ i + 1U ] );
        ascii3 = decode2ascii( (uint8_t)src[ i + 2U ] );
        ascii4 = decode2ascii( (uint8_t)src[ i + 3U ] );

        p[ actualLength++ ] = ( (uint8_t)( ( (uint8_t)ascii1 ) << 2U ) | (uint8_t)( ( (uint8_t)ascii2 ) >> 4U ) );
        if( ((uint8_t)src[ i + 2U ]) != ((uint8_t)'=') )
        {
            p[ actualLength++ ] = ( (uint8_t)( ( (uint8_t)(ascii2 & 0x0fU) ) << 4U ) | (uint8_t)( ( (uint8_t)ascii3 ) >> 2U ) );
        }
        if( ((uint8_t)src[ i + 3U ]) != ((uint8_t)'=') )
        {
            p[ actualLength++ ] = ( (uint8_t)( ( (uint8_t)(ascii3 & 0x03U) ) << 6U ) | ( ascii4 ) );
        }
        E_SET((resLen>actualLength), actualLength, 0);
    }
    p[ actualLength ] = 0U;
    (*res) = (char*)p;
E_EXIT:
#endif
    return (int)actualLength;
}

#ifndef USE_SYSTEMSTRING_BASE64
static char encoding_table[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H',
                                'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
                                'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X',
                                'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f',
                                'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n',
                                'o', 'p', 'q', 'r', 's', 't', 'u', 'v',
                                'w', 'x', 'y', 'z', '0', '1', '2', '3',
                                '4', '5', '6', '7', '8', '9', '+', '/'};
static int mod_table[] = {0, 2, 1};
#endif

int RNC_UTILS_Base64_Encode(const char *src, uint32_t len, char **res)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_Base64_Encode");
    uint32_t            actualLength = 0u;
#ifdef USE_SYSTEMSTRING_BASE64
    SYSTEM_STATUS       stat;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t            base64_length = 0u;
    uint8_t*            buffer = NULL;

    if( 256 > len )
    {
        stat = SYSTEMSTRING_Create( (const uint8_t*)src,
                                    (uint8_t)len,
                                    SYSTEMSTRING_ENCODING_ASCII,
                                    SYSTEMLANG_ISO639_any,
                                    false,
                                    &handle );

    }
    else
    {
        stat = SYSTEMSTRING_CreateLong( (const uint8_t*)src,
                                        (uint16_t)len,
                                        SYSTEMSTRING_ENCODING_ASCII,
                                        SYSTEMLANG_ISO639_any,
                                        false,
                                        &handle );
    }
    E_AB(stat);

    stat = SYSTEMSTRING_GetByteLength(  handle,
                                        SYSTEMSTRING_ENCODING_BASE64,
                                        &base64_length ); E_AB(stat);

    buffer = (uint8_t*)RNC_UTILS_Alloc( base64_length + 1 );
    E_AB_CND( NULL != buffer );

    stat = SYSTEMSTRING_GetBytes( handle,
                                  SYSTEMSTRING_ENCODING_BASE64,
                                  base64_length,
                                  &actualLength,
                                  buffer ); E_AB(stat);
    buffer[ actualLength ] = '\0';
    *res = (char*)buffer;
    stat = SYSTEMSTRING_Destroy( handle ); E_AB(stat);

E_AB_EXIT_LABEL /* special macro for "no warn" */
#else
    uint32_t    i;
    uint32_t    j;

    actualLength = 4u * ( ( len + 2u ) / 3u );

    *res = NULL;
    *res = (char*)RNC_UTILS_Alloc( actualLength + 1u );
    E_SET((NULL!=res),actualLength,0u);

    for( i = 0u, j = 0u; i < len; )
    {
        uint32_t octet_a = i < len ? ((uint8_t*)src)[i++] : 0u;
        uint32_t octet_b = i < len ? ((uint8_t*)src)[i++] : 0u;
        uint32_t octet_c = i < len ? ((uint8_t*)src)[i++] : 0u;

        uint32_t triple = ( octet_a << 0x10u ) + ( octet_b << 0x08u ) + octet_c;

        (*res)[ j++ ] = encoding_table[ ( triple >> 3u * 6u ) & 0x3Fu ];
        (*res)[ j++ ] = encoding_table[ ( triple >> 2u * 6u ) & 0x3Fu ];
        (*res)[ j++ ] = encoding_table[ ( triple >> 1u * 6u ) & 0x3Fu ];
        (*res)[ j++ ] = encoding_table[ ( triple >> 0u * 6u ) & 0x3Fu ];
    }

    for( i = 0u; i < mod_table[ len % 3u ]; i++ )
    {
        (*res)[ actualLength - 1u - i ] = '=';
    }
    (*res)[ actualLength ] = '\0';
E_EXIT:
#endif
    return (int)actualLength;
}

/*===========================================================================*/
int   RNC_UTILS_AllowUnsignedMsgViaIP(void)
{
    int allow_msg_via_ip = 0;

    DIAG_DECLARE_FUNCTION("RNC_UTILS_AllowUnsignedMsgViaIP");
    allow_msg_via_ip = ( ( 0u == g_result_AllowUnsignedMessagesViaIP ) ? 0 : 1 );

    return allow_msg_via_ip;
}

SYSTEMTIME_TIMEDATE RNC_UTILS_UnixTime2SystemTime(time_t unix_time)
{
    SYSTEMTIME_TIMEDATE         timedate = SYSTEMTIME_TIMEDATE_INVALID;
    struct tm                   *pTm = NULL;
    struct tm                   Tm;
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar;
    RNC_MSG_STAT                stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_UnixTime2SystemTime");

    memset( &clockcalendar, 0, sizeof(SYSTEMTIME_CLOCK_CALENDAR) );
    if( 0u != unix_time )
    {
        pTm = gmtime_r( &unix_time, &Tm );
        E_CND(NULL!=pTm);
        clockcalendar.year =         (uint16_t)pTm->tm_year + 1900; /* ... but The number of years since 1900 */
        clockcalendar.month =        (uint8_t)pTm->tm_mon + 1; /*!< @brief The month of the year (1 = January). but tm_mon  months since January (0-11) */
        clockcalendar.day =          (uint8_t)pTm->tm_mday;
        clockcalendar.hour =         (uint8_t)pTm->tm_hour;
        clockcalendar.minute =       (uint8_t)pTm->tm_min;
        clockcalendar.second =       (uint8_t)pTm->tm_sec;

        stat = SYSTEMTIME_ConvertClockCalendarToTimeDate( &clockcalendar, &timedate );
        E(stat);
    }
E_EXIT:
    DIAG_LOG_INFO(g_rnc_diag_handle, ("%d[0x%08X] -> %04d-%02d-%02d %02d:%02d:%02d -> %d[0x%08X]",
                                        unix_time, unix_time,
                                        clockcalendar.year,
                                        clockcalendar.month,
                                        clockcalendar.day,
                                        clockcalendar.hour,
                                        clockcalendar.minute,
                                        clockcalendar.second,
                                        timedate, timedate));
    return timedate;
}

SYSTEM_STATUS RNC_UTILS_GetMemPoolParams(char* name, char* p_g_pool_name, uint32_t* pool_flags, uint32_t* pool_size )
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    uint32_t            g_pool_name_len = RNC_UTILS_KEY_LEN_MAX;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    static  char        section[RNC_UTILS_KEY_LEN_MAX];
    static  char        key[RNC_UTILS_KEY_LEN_MAX];
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetMemPoolParams");

    if( '\0' == g_g_pool_name[0] )
    {
    /* open & read cfg_file */
    stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);

    snprintf( section, RNC_UTILS_KEY_LEN_MAX, "%s_MEMMAN_SECTION", name );
    snprintf( key, RNC_UTILS_KEY_LEN_MAX, "%s_MEM_POOL_SIZE", name );
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                        section,
                                        key,
                                            &g_pool_size ); E_AB(stat);
    snprintf( key, RNC_UTILS_KEY_LEN_MAX, "%s_MEM_POOL_FLAGS", name );
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                        section,
                                        key,
                                            &g_pool_flags ); E_AB(stat);

    snprintf( p_g_pool_name, RNC_UTILS_KEY_LEN_MAX, "%s_MEM_POOL_NAME", name );
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                        section,
                                        p_g_pool_name,
                                        &g_pool_name_len,
                                            g_g_pool_name ); E_AB(stat);
    (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }

    *pool_size = g_pool_size;
    *pool_flags = g_pool_flags;
    snprintf( p_g_pool_name, RNC_UTILS_KEY_LEN_MAX, "%s", g_g_pool_name );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return stat;
}

/*===========================================================================*/
uint32_t RNC_UTILS_GetIpProtocolVersion(uint32_t def_value)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetIpProtocolVersion");

    if( 0x00ffffffu == g_result_IP_ProtocolVersion )
    {
        g_result_IP_ProtocolVersion = def_value;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC Ip Protocol version return %u", g_result_IP_ProtocolVersion ) );

    return g_result_IP_ProtocolVersion;
}

void RNC_OS_GetMonotonic(struct timespec *pTimeObject)
{
#ifndef IOS_CONFIG
    (void) clock_gettime(CLOCK_MONOTONIC, pTimeObject);
#else
    uint64_t now;
    mach_timebase_info_data_t info;

    mach_timebase_info(&info);
    now = mach_absolute_time();
    now *= (info.numer / info.denom);
    pTimeObject->tv_sec = now * 1e-9;
    pTimeObject->tv_nsec = now - ((pTimeObject->tv_sec)*1e9);
#endif
}

int RNC_UTILS_RncEnable(void)
{
    uint32_t            enable = 1;
    /* before DIAG!!! */
    SYSTEM_STATUS       status = RNC_CFG_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    status = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_CND_SILENTLY(IS_OK(status));

    status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_ENABLED",
                                        &enable ); E_CND_SILENTLY(IS_OK(status));
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );

E_EXIT:
    return enable;
}

uint32_t RNC_UTILS_GetXMPPTimer(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetXMPPTimer");

    return g_result_HB_XmppTimer;
}

uint32_t RNC_UTILS_GetXMPPPortOffset(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetXMPPPortOffset");

    return g_result_XmppPortOffset;
}

int RNC_UTILS_GetCheckNetworkStatus(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetCheckNetworkStatus");

    return g_result_CheckNetworkStatus;
}

uint32_t RNC_UTILS_GetHttpSecurityMode(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetHttpSecurityMode");

    return g_result_HttpSecurityMode;
}

uint32_t RNC_UTILS_GetRegistrationRetryInterval(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetRegistrationRetryInterval");

    return g_current_registration_retry_interval;
}

void RNC_UTILS_StepRegistrationRetryInterval(void)
{

    DIAG_DECLARE_FUNCTION("RNC_UTILS_StepRegistrationRetryInterval");

    if((g_current_registration_retry_interval + g_result_RegistrationRetryIntervalStep) <= g_result_RegistrationRetryIntervalMax)
    {
        g_current_registration_retry_interval = g_current_registration_retry_interval + g_result_RegistrationRetryIntervalStep;
    }
    else
    {
        g_current_registration_retry_interval = g_result_RegistrationRetryIntervalMax;
    }

}

void RNC_UTILS_ResetRegistrationRetryInterval(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_ResetRegistrationRetryInterval");

    g_current_registration_retry_interval = g_result_RegistrationRetryIntervalMin;
}

uint32_t RNC_UTILS_GetCpeId4Override(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetCpeId4Override");

    return g_result_CpeId4Override;
}
/*===========================================================================*/

#define BUFFER_LEN_MAX  256
/*===========================================================================*/
static const unsigned int crc_c[256] =
{
    0x00000000, 0x04c11db7, 0x09823b6e, 0x0d4326d9, 0x130476dc, 0x17c56b6b, 0x1a864db2, 0x1e475005,
    0x2608edb8, 0x22c9f00f, 0x2f8ad6d6, 0x2b4bcb61, 0x350c9b64, 0x31cd86d3, 0x3c8ea00a, 0x384fbdbd,
    0x4c11db70, 0x48d0c6c7, 0x4593e01e, 0x4152fda9, 0x5f15adac, 0x5bd4b01b, 0x569796c2, 0x52568b75,
    0x6a1936c8, 0x6ed82b7f, 0x639b0da6, 0x675a1011, 0x791d4014, 0x7ddc5da3, 0x709f7b7a, 0x745e66cd,
    0x9823b6e0, 0x9ce2ab57, 0x91a18d8e, 0x95609039, 0x8b27c03c, 0x8fe6dd8b, 0x82a5fb52, 0x8664e6e5,
    0xbe2b5b58, 0xbaea46ef, 0xb7a96036, 0xb3687d81, 0xad2f2d84, 0xa9ee3033, 0xa4ad16ea, 0xa06c0b5d,
    0xd4326d90, 0xd0f37027, 0xddb056fe, 0xd9714b49, 0xc7361b4c, 0xc3f706fb, 0xceb42022, 0xca753d95,
    0xf23a8028, 0xf6fb9d9f, 0xfbb8bb46, 0xff79a6f1, 0xe13ef6f4, 0xe5ffeb43, 0xe8bccd9a, 0xec7dd02d,
    0x34867077, 0x30476dc0, 0x3d044b19, 0x39c556ae, 0x278206ab, 0x23431b1c, 0x2e003dc5, 0x2ac12072,
    0x128e9dcf, 0x164f8078, 0x1b0ca6a1, 0x1fcdbb16, 0x018aeb13, 0x054bf6a4, 0x0808d07d, 0x0cc9cdca,
    0x7897ab07, 0x7c56b6b0, 0x71159069, 0x75d48dde, 0x6b93dddb, 0x6f52c06c, 0x6211e6b5, 0x66d0fb02,
    0x5e9f46bf, 0x5a5e5b08, 0x571d7dd1, 0x53dc6066, 0x4d9b3063, 0x495a2dd4, 0x44190b0d, 0x40d816ba,
    0xaca5c697, 0xa864db20, 0xa527fdf9, 0xa1e6e04e, 0xbfa1b04b, 0xbb60adfc, 0xb6238b25, 0xb2e29692,
    0x8aad2b2f, 0x8e6c3698, 0x832f1041, 0x87ee0df6, 0x99a95df3, 0x9d684044, 0x902b669d, 0x94ea7b2a,
    0xe0b41de7, 0xe4750050, 0xe9362689, 0xedf73b3e, 0xf3b06b3b, 0xf771768c, 0xfa325055, 0xfef34de2,
    0xc6bcf05f, 0xc27dede8, 0xcf3ecb31, 0xcbffd686, 0xd5b88683, 0xd1799b34, 0xdc3abded, 0xd8fba05a,
    0x690ce0ee, 0x6dcdfd59, 0x608edb80, 0x644fc637, 0x7a089632, 0x7ec98b85, 0x738aad5c, 0x774bb0eb,
    0x4f040d56, 0x4bc510e1, 0x46863638, 0x42472b8f, 0x5c007b8a, 0x58c1663d, 0x558240e4, 0x51435d53,
    0x251d3b9e, 0x21dc2629, 0x2c9f00f0, 0x285e1d47, 0x36194d42, 0x32d850f5, 0x3f9b762c, 0x3b5a6b9b,
    0x0315d626, 0x07d4cb91, 0x0a97ed48, 0x0e56f0ff, 0x1011a0fa, 0x14d0bd4d, 0x19939b94, 0x1d528623,
    0xf12f560e, 0xf5ee4bb9, 0xf8ad6d60, 0xfc6c70d7, 0xe22b20d2, 0xe6ea3d65, 0xeba91bbc, 0xef68060b,
    0xd727bbb6, 0xd3e6a601, 0xdea580d8, 0xda649d6f, 0xc423cd6a, 0xc0e2d0dd, 0xcda1f604, 0xc960ebb3,
    0xbd3e8d7e, 0xb9ff90c9, 0xb4bcb610, 0xb07daba7, 0xae3afba2, 0xaafbe615, 0xa7b8c0cc, 0xa379dd7b,
    0x9b3660c6, 0x9ff77d71, 0x92b45ba8, 0x9675461f, 0x8832161a, 0x8cf30bad, 0x81b02d74, 0x857130c3,
    0x5d8a9099, 0x594b8d2e, 0x5408abf7, 0x50c9b640, 0x4e8ee645, 0x4a4ffbf2, 0x470cdd2b, 0x43cdc09c,
    0x7b827d21, 0x7f436096, 0x7200464f, 0x76c15bf8, 0x68860bfd, 0x6c47164a, 0x61043093, 0x65c52d24,
    0x119b4be9, 0x155a565e, 0x18197087, 0x1cd86d30, 0x029f3d35, 0x065e2082, 0x0b1d065b, 0x0fdc1bec,
    0x3793a651, 0x3352bbe6, 0x3e119d3f, 0x3ad08088, 0x2497d08d, 0x2056cd3a, 0x2d15ebe3, 0x29d4f654,
    0xc5a92679, 0xc1683bce, 0xcc2b1d17, 0xc8ea00a0, 0xd6ad50a5, 0xd26c4d12, 0xdf2f6bcb, 0xdbee767c,
    0xe3a1cbc1, 0xe760d676, 0xea23f0af, 0xeee2ed18, 0xf0a5bd1d, 0xf464a0aa, 0xf9278673, 0xfde69bc4,
    0x89b8fd09, 0x8d79e0be, 0x803ac667, 0x84fbdbd0, 0x9abc8bd5, 0x9e7d9662, 0x933eb0bb, 0x97ffad0c,
    0xafb010b1, 0xab710d06, 0xa6322bdf, 0xa2f33668, 0xbcb4666d, 0xb8757bda, 0xb5365d03, 0xb1f740b4
};

uint32_t RNC_UTILS_CRC32(char *buffer, size_t length)
{
    size_t      i;
    uint32_t    crc32 = 0xffffffff;
    uint8_t     element;
    uint8_t     t;

    for( i = 0; i < length; i++ )
    {
        element = (uint8_t)buffer[ i ];
        /* Compute the index into the precomputed CRC table. */
        t = ( ( crc32 >> 24 ) ^ element ) & 0xffu;
        /* Slide the register a full byte to the left. */
        crc32 <<= 8;
        /* XOR the register value with the appropriate precomputed table value. */
        crc32 ^= crc_c[ t ];
    }
    /* XOR the final register value. */
    crc32 ^= 0x00000000;
    return crc32;
}

/* ===========================================================================
 * RNC_UTILS_WildcardMatch
 *
 *      input    - Input string to match
 *      pattern  - Match mask that may contain wildcards like "?" and "*"
 *                   A ? sign matches any character, except an empty string.
 *                    A * sign matches any string inclusive an empty string.
 *                    When pattern is "" will return a no match
 *                    "\?" and "\*" - not supported.
 *        caseSensitive - case sensitive. If 0 characters are compared caseless.
 *
 * Return
 *         0 - no match
 *         1 - match
============================================================================== */
int RNC_UTILS_WildcardMatch(char* input, char* pattern, int caseSensitive, int info)
{
    int i = 0;
    int    z = 0;
    int ret = 0;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_WildcardMatch");

    if( pattern[0] == '\0' )
    {
        ret = 0; /* Func. return a no match when pattern is "" */
        E_GO;
    }

    for( i = 0; pattern[i] != '\0'; i++ )
    {
        char c_pattern = caseSensitive ? pattern[i] : toupper(pattern[i]);
        char c_input = caseSensitive ? input[i] : toupper(input[i]);
        /* special cases */
        if( c_pattern == '?' )
        {
            if( '\0' == c_input )
            {
                /* "kuku" != "kuku?" */
                ret = 0;
                E_GO;
            }
            continue;  /* '?' replaces a character, no need to check if there is a match */
        }
        else if( c_pattern == '*' )
        {
            if( '\0' == pattern[ i + 1 ] )
            {
                /* End of pattern, return true */
                ret = 1;
                E_GO;
            }
            /* Pattern has matched up until now, but now need to check the rest of the pattern.
                Checking for the match of pattern starting after the '*' If the match isn't found,
               shift input by 1 and check again. If no match is found then pattern doesn't exist. */
            for( z = i; input[z] != '\0'; z++ )
            {
                if( RNC_UTILS_WildcardMatch( input + z, pattern + i + 1, caseSensitive, 0 ) == 1 )
                {
                    /* Pattern found, return true */
                    ret = 1;
                    E_GO;
                }
            }
            /* If this line was hit the pattern after '*' couldn't be found anywhere. */
            ret = 0;
            E_GO;
        }
        else if( c_pattern != c_input )
        {
            ret = 0; /* Didn't match input */
            E_GO;
        }
        else
        {
            /* regular case, Misra */
        }
        /* Characters matched, keep continuing */
    }
    if( input[ i ] == '\0' )
    {
        /* To hit here the current pattern must contain no * and must have all characters matching */
        ret = 1;
    }
    else
    {
        /* Pattern has ended but still some left, meaning no match */
        ret = 0;
    }

E_EXIT:
    if( info )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("input:\"%s\" %s= pattern:\"%s\"", input, ret?"=":"!", pattern));
    }
    return ret;
}
/*===========================================================================*/
void RNC_UTILS_SetZombie(bool bZombie)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_SetZombie");
    if( g_zombie != bZombie )
    {
        if( bZombie )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Set Zombie RNC mode!"));
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Reset Zombie RNC mode!"));
        }
        g_zombie = bZombie;
    }
};

bool RNC_UTILS_IsZombie(void)
{
    return g_zombie;
}
/*===========================================================================*/
bool RNC_UTILS_GetForwarderEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetForwarderEnable");
    return g_result_ForwarderEnable;
}

bool RNC_UTILS_GetForwardRecipientEnable(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetForwardRecipientEnable");
    return g_result_ForwardRecipientEnable;
}

SYSTEMTIME_TIMEDATE RNC_UTILS_GetIPclientExpiration(void)
{
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetIPclientExpiration");
    return (SYSTEMTIME_TIMEDATE)g_result_IPclientExpiration;
}

int RNC_UTILS_MakeTmsEncapsulatedMsg(uint32_t destinationID, char* broadcaster, int asn1payload_size, uint8_t *asn1payload, char **message)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    int                maxlen = 0;
    int                reslen = 0;
    char            *base64buf = NULL;
    char            *msg = NULL;
    char            strDestinationID[ STB_ID_STR_LEN ];
    static char        *format = "<message from=\"tms.pubsub.%s\" to=\"%s@stbs.%s/%s\">"
                                 "<event xmlns=\"http://jabber.org/protocol/pubsub#event\"><items><item>"
                                   "<tms:tms xmlns:tms=\"http://tms.cisco.com/1.1\">%s</tms:tms>"
                                   "</item></items></event></message>";
    DIAG_DECLARE_FUNCTION("RNC_UTILS_MakeTmsEncapsulatedMsg");

    reslen = RNC_UTILS_Base64_Encode( (const char*)asn1payload, (uint32_t)asn1payload_size, &base64buf );
    E_SET(0!=reslen,status,RNC_MSG_STATUS_FAILURE);

    (void)snprintf( strDestinationID, STB_ID_STR_LEN - 1,
                    ( 0 == RNC_UTILS_GetUseCpeIdFixedFormat10Digits() ) ? "%u" : "%010u", (uint32_t)destinationID );

    maxlen = strlen(format) - 5 * strlen("%s") +
             2 * strlen( broadcaster ) +
             2 * strlen( strDestinationID ) +
             reslen +
             1;
    msg = RNC_UTILS_Alloc( maxlen );
    E_SET(NULL!=msg,status,RNC_MSG_STATUS_FAILURE);

    reslen = snprintf( msg, maxlen, format,
                        broadcaster,
                        strDestinationID,
                        broadcaster,
                        strDestinationID,
                        base64buf );
    E_SET(reslen<maxlen,status,RNC_MSG_STATUS_FAILURE);

E_EXIT:
    RNC_UTILS_CheckFreeSetNull( (void**)&base64buf );
    if( !IS_OK(status) )
    {
        reslen = 0;
        RNC_UTILS_CheckFreeSetNull( (void**)&msg );
    }
    (*message) = msg;
    return reslen;
}

void RNC_UTILS_DumpBuffer(const char* name, uint8_t *buf, uint32_t bufLen)
{
    uint32_t     i = 0;
    uint32_t    n = 0;
    static char line[64];
    static char printable[64];
    static char byte[16];
    bool        big_msg_print = false;
    DIAG_DECLARE_FUNCTION("###_Dump");

    memset(line, 0, sizeof(line));
    big_msg_print = ( bufLen > 512u );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("====================================================="));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("\"%s\":%u bytes, big_msg_print:%s", name, bufLen, big_msg_print?"true":"false"));

    for( i = 0U; i < bufLen; i++ )
    {
        n = i % 10u;
        if( 0u == n )
        {
            snprintf(byte, sizeof(byte), "%5u). ", i);
            strcat(line, byte);
        }
        snprintf(byte, sizeof(byte), "%02X ", buf[i]);
        strcat(line, byte);
        snprintf(byte, sizeof(byte), "%c", isprint(buf[i]) ? buf[i] : '.' );
        strcat(printable, byte);
        if( ( n == 9u ) || ( i == bufLen-1 ) )
        {
            if( n < 9u )
            {
                for( ; n < 9u; n++ )
                {
                    strcat(line, "   ");
                }
            }
            DIAG_LOG_INFO(g_rnc_diag_handle, ("%s  %s", line, printable));
            memset(line, 0, sizeof(line));
            memset(printable, 0, sizeof(printable));
            if( big_msg_print && ( i >= 128u ) )
            {
                i = ( ( bufLen - 128u ) / 10u ) * 10u - 1u;
                DIAG_LOG_INFO(g_rnc_diag_handle, ("..."));
                big_msg_print = false;

            }
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("====================================================="));
}
/*===========================================================================*/
#define DEF_ROOT_PATH "/NDS/config/"
const char* RNC_UTILS_GetCertificateFileName(void)
{
    static char         fs_root[256] = "";
    SYSTEM_STATUS        stat = RNC_MSG_STATUS_OK;
    SYSTEMCONFIG_HANDLE    cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char                res[64];
    uint32_t            len = sizeof(res) - 1;
    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetCertificateFileName");

    if( '\0' == fs_root[0] )
    {
        stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E(stat);
        stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                            "XMPP",
                                            "CERT_FILE",
                                            &len,
                                            res ); E(stat);
        res[ len ] = '\0';
        if( '/' == res[ 0 ] )
        {
            snprintf( fs_root, sizeof(fs_root), "%s", res );
        }
        else
        {
            snprintf( fs_root, sizeof(fs_root), "%s/%s", DEF_ROOT_PATH, res );
        }
    }

E_EXIT:
    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_file_handle)
    {
        (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );
    }

    if( !IS_OK(stat) )
    {
        snprintf( fs_root, sizeof(fs_root), "%s/cacert.pem", DEF_ROOT_PATH );
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Certificate path \"%s\"", fs_root));
    return fs_root;
}

uint32_t RNC_UTILS_GetGWServerPortno(void)
{
    RNC_MSG_STAT         stat = RNC_MSG_STATUS_OK;
    SYSTEMCONFIG_HANDLE  cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t             port_no = RNC_DEFAULT_GW_PORT_NO; /* Intialize with the default port number in case reading from config file fails */

    DIAG_DECLARE_FUNCTION("RNC_UTILS_GetGWServerPortno");

    stat = SYSTEMCONFIG_OpenFile( VWS_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                         "vwsc_XMPP_credentials_function_configuration",
                                         "XMPP_credentials_function_portnum",
                                         &port_no );
    if( !IS_OK(stat) )
    {
        port_no = RNC_DEFAULT_GW_PORT_NO; /* Set to default value */
    }
    (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return port_no;
}

static void rnc_utils_load_cfg_val(void)
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            g_pool_name_len = RNC_MEM_POOL_NAME_LEN_MAX;
    const char          *keyword[ NUM_PORTS ] = {"INTERNAL_PORT","EXTERNAL_PORT"};
    static char         res[RNC_MEM_POOL_NAME_LEN_MAX] = {0,};
    static uint32_t     len = 0U;
    int                 no_of_port = 0;
    int                 safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION("rnc_utils_load_cfg_val");

    stat = SYSTEMCONFIG_OpenFile( RNC_CFG_FILE_NAME, &cfg_file_handle ); E_AB(stat);

    /* RNC_UTILS_GetIPclientExpiration */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "IP_CLIENT_FORWARD_EXPIRATION_SEC",
                                            &g_result_IPclientExpiration );
    if( !IS_OK(stat) )
    {
        g_result_IPclientExpiration = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_IPclientExpiration   %d", g_result_IPclientExpiration));


    /* RNC_UTILS_GetForwardRecipientEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_SRC_FORWARD_RECIPIENT_ENABLED",
                                            &g_result_ForwardRecipientEnable );
    if( !IS_OK(stat) )
    {
        g_result_ForwardRecipientEnable = 0u;
    }
    else
    {
        g_result_ForwardRecipientEnable = ( ( 0u == g_result_ForwardRecipientEnable ) ? 0 : 1 );
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_ForwardRecipientEnable   %d", g_result_ForwardRecipientEnable));

    /* RNC_UTILS_GetForwarderEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_SRC_FORWARDER_ENABLED",
                                            &g_result_ForwarderEnable );
    if( !IS_OK(stat) )
    {
        g_result_ForwarderEnable = 0u;
    }
    else
    {
        g_result_ForwarderEnable = ( ( 0u == g_result_ForwarderEnable ) ? 0 : 1 );
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_ForwarderEnable   %d", g_result_ForwarderEnable));

    /* RNC_UTILS_GetCpeId4Override */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TEST_OPTIONS",
                                            "CPE_ID_OVERRIDE",
                                            &g_result_CpeId4Override );
    if( !IS_OK(stat) )
    {
        g_result_CpeId4Override = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_CpeId4Override   %d", g_result_CpeId4Override));

    /* RNC_UTILS_ReadRegistrationRetryConfiguration */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "EVO_SETTINGS",
                                            "REG_RETRY_INTRVL_MIN",
                                            &g_result_RegistrationRetryIntervalMin );
    if(!(IS_OK(stat)))
    {
        g_result_RegistrationRetryIntervalMin   = DEFAULT_RETRY_INTERVAL_MIN;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Retry interval Min   %d", g_result_RegistrationRetryIntervalMin));

    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "EVO_SETTINGS",
                                            "REG_RETRY_INTRVL_MAX",
                                            &g_result_RegistrationRetryIntervalMax );
    if(!(IS_OK(stat)))
    {
        g_result_RegistrationRetryIntervalMax   = DEFAULT_RETRY_INTERVAL_MAX;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Retry interval MAX   %d", g_result_RegistrationRetryIntervalMax));

    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "EVO_SETTINGS",
                                            "REG_RETRY_INTRVL_STEP",
                                            &g_result_RegistrationRetryIntervalStep);
    if(!(IS_OK(stat)))
    {
        g_result_RegistrationRetryIntervalStep   = DEFAULT_RETRY_INTERVAL_STEP;
    }
    g_current_registration_retry_interval = g_result_RegistrationRetryIntervalMin;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Retry interval Step  %d", g_result_RegistrationRetryIntervalStep));

    /* RNC_UTILS_GetHttpSecurityMode */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "HTTP_SECURITY_MODE",
                                            &g_result_HttpSecurityMode );
    if( IS_OK(stat) )
    {
        if (!((g_result_HttpSecurityMode > HTTP_API_SECURITY_MODE_NONE) &&
              (g_result_HttpSecurityMode < HTTP_API_SECURITY_MODE_LAST)))
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Invalid HTTP Security mode set"));
            g_result_HttpSecurityMode = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading HTTP_SECURITY_MODE"));
        g_result_HttpSecurityMode = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_HttpSecurityMode  %d", g_result_HttpSecurityMode));

    /* RNC_UTILS_GetCheckNetworkStatus */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "CHECK_NETWORK_STATUS",
                                            &g_result_CheckNetworkStatus );
    if( IS_OK(stat) )
    {
        g_result_CheckNetworkStatus = ( ( 0u == g_result_CheckNetworkStatus ) ? 0 : 1 );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading CHECK_NETWORK_STATUS "));
        g_result_CheckNetworkStatus = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_CheckNetworkStatus  %d", g_result_CheckNetworkStatus));

    /* RNC_UTILS_GetXMPPPortOffset */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "XMPP_PORT_OFFSET",
                                            &g_result_XmppPortOffset );
    if(!(IS_OK(stat)))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("RNC XMPP Port Offset Failed status :: %d", stat ) );
        /* On Failure assigning default Value*/
        g_result_XmppPortOffset = RNC_XMPP_PORT_OFFSET;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_XmppPortOffset  %d", g_result_XmppPortOffset));

    /* RNC_UTILS_GetXMPPTimer */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "HEARTBEAT_TIMER",
                                            &g_result_HB_XmppTimer );
    if(!(IS_OK(stat)))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Reading RNC_UTILS_GetXMPPTimer :: stat :: %d", stat ) );
        g_result_HB_XmppTimer = RNC_HB_XMPP_TIMER;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_HB_XmppTimer  %d", g_result_HB_XmppTimer));

    /* RNC_UTILS_GetIpProtocolVersion */
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                            "SETTINGS",
                                            "TMS_IP_PROTOCOL_VERSION",
                                            &g_pool_name_len,
                                            g_pool_name );
    if( IS_OK(stat) && ( 0u == g_pool_name_len ) )
    {
        g_result_IP_ProtocolVersion = 0x00ffffffu;
    }
    else
    {
        if(ERR_IS_OK(strncmp_s((char *)g_pool_name, RNC_MEM_POOL_NAME_LEN_MAX, RNC_TMS_IP_PROTOCOL_VERSION_1_0_STR, RNC_TMS_IP_PROTOCOL_VERSION_1_0_STR_LEN, &safec_ret_status)) && !(safec_ret_status))
        {
            g_result_IP_ProtocolVersion = RNC_TMS_IP_PROTOCOL_VERSION_1_0;
        }
        else if(ERR_IS_OK(strncmp_s((char *)g_pool_name, RNC_MEM_POOL_NAME_LEN_MAX, RNC_TMS_IP_PROTOCOL_VERSION_1_1_STR, RNC_TMS_IP_PROTOCOL_VERSION_1_0_STR_LEN, &safec_ret_status)) && !(safec_ret_status))
        {
            g_result_IP_ProtocolVersion = RNC_TMS_IP_PROTOCOL_VERSION_1_1;
        }
        else
        {
            g_result_IP_ProtocolVersion = 0x00ffffffu;
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC Ip Protocol version return %u", g_result_IP_ProtocolVersion ) );

    /* RNC_UTILS_AllowUnsignedMsgViaIP */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "ON_DEMAND_SERVER",
                                            "ALLOW_UNSIGNED_TMS_MSG",
                                            &g_result_AllowUnsignedMessagesViaIP );
    if( !IS_OK(stat) )
    {
        /* false if ALLOW_UNSIGNED_TMS_MSG not present */
        g_result_AllowUnsignedMessagesViaIP = 0x00000000u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_AllowUnsignedMessagesViaIP %u", g_result_AllowUnsignedMessagesViaIP ) );

    /* RNC_UTILS_GetConnectionTimeOut */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "ON_DEMAND_SERVER",
                                            "CONNECTION_TIMEOUT",
                                            &g_result_ConnectionTimeOut );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if CONNECTION_TIMEOUT not present */
        g_result_ConnectionTimeOut = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_ConnectionTimeOut %u", g_result_ConnectionTimeOut ) );

    /* RNC_UTILS_GetDbUndeliveredMessagesMaxSize */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "DB_UNDELIVERED_MESSAGES_MAX_SIZE",
                                            &g_result_DB_UndeliveredMessagesMaxSize );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if DB_UNDELIVERED_MESSAGES_MAX_SIZE not present */
        g_result_DB_UndeliveredMessagesMaxSize = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_DB_UndeliveredMessagesMaxSize %u", g_result_DB_UndeliveredMessagesMaxSize ) );

    /* RNC_UTILS_GetDbAttainedHeadersMaxSize */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "DB_ATTAINED_HEADERS_MAX_SIZE",
                                            &g_result_DB_AttainedHeadersMaxSize );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if DB_ATTAINED_HEADERS_MAX_SIZE not present */
        g_result_DB_AttainedHeadersMaxSize = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_DB_AttainedHeadersMaxSize %u", g_result_DB_AttainedHeadersMaxSize ) );

    /* RNC_UTILS_GetOneHourDuration */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TEST_OPTIONS",
                                            "ONE_HOUR_DURATION_SEC",
                                            &g_result_OneHourDuration );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if ONE_HOUR_DURATION_SEC not present */
        g_result_OneHourDuration = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_OneHourDuration %u", g_result_OneHourDuration ) );

    /* RNC_UTILS_GetXclPingTimeOut */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TEST_OPTIONS",
                                            "XCL_PING_TIMEOUT_SEC",
                                            &g_result_XclPingTimeOut );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if XCL_PING_TIMEOUT_SEC not present */
        g_result_XclPingTimeOut = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_XclPingTimeOut %u", g_result_XclPingTimeOut ) );

    /* RNC_UTILS_GetRetryDuration5XX */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "ON_DEMAND_SERVER",
                                            "HTTP_FAILURE_RETRY_TIMEOUT_SEC",
                                            &g_result_RetryDuration5XX );
    if( !IS_OK(stat) )
    {
        g_result_RetryDuration5XX = (3u*60u);
        DIAG_LOG_WARN(g_rnc_diag_handle, ("default value %u Sec", g_result_RetryDuration5XX));
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_RetryDuration5XX %u", g_result_RetryDuration5XX ) );

    /* RNC_UTILS_GetXmppRetryTimeVal */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "EVO_SETTINGS",
                                            "LOGIN_RETRY_TIMER_VAL",
                                            &g_result_Xmpp_RetryTimer );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if LOGIN_RETRY_TIMER_VAL not present */
        g_result_Xmpp_RetryTimer = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_Xmpp_RetryTimer %u", g_result_Xmpp_RetryTimer ) );

    /* RNC_UTILS_GetRandomRange4FirstCall */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TEST_OPTIONS",
                                            "RANDOM_RANGE_4_FIRST_CALL_SEC",
                                            &g_result_RandomRange4FirstCall );
    if( !IS_OK(stat) )
    {
        /* 0x00ffffffu if USE_GLOBAL_MESSAGES not present */
        g_result_RandomRange4FirstCall = 0x00ffffffu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_RandomRange4FirstCall %u", g_result_RandomRange4FirstCall ) );

    /* RNC_UTILS_GetIsMemoryLeakAsError */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TEST_OPTIONS",
                                            "IF_MEMORY_LEAK_AS_ERROR",
                                            &g_result_IsMemoryLeakAsError );
    if( !IS_OK(stat) )
    {
        g_result_IsMemoryLeakAsError = 0;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_IsMemoryLeakAsError %u", g_result_IsMemoryLeakAsError ) );

    /*RNC_UTILS_GetUseGlobalMessages */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "ON_DEMAND_SERVER",
                                            "RETRIEVE_GLOBAL_MESSAGES",
                                            &g_result_UseGobalMessages );
    if( !IS_OK(stat) )
    {
        /* false if RETRIEVE_GLOBAL_MESSAGES not present */
        g_result_UseGobalMessages = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_UseGobalMessages %u", g_result_UseGobalMessages ) );

    /* RNC_UTILS_GetUniqueAddressingType */
    len = SERVER_ADDRESS_LEN;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                            "SETTINGS",
                                            "UNIQUE_ADDRESSING_ID_TYPE",
                                            &len, res );
    g_result_UniqueAddressingType = 101; /* illegal type ... */
    if( IS_OK(stat) )
    {
        if( 0u == len )
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Undefined addressing type"));
        }
        else
        {
            if(ERR_IS_OK(strncmp_s((char *)res, RNC_MEM_POOL_NAME_LEN_MAX, RNC_UNIQUE_ADDRESSING_TYPE_0_STR, RNC_UNIQUE_ADDRESSING_TYPE_0_STR_LEN, &safec_ret_status)) && !(safec_ret_status))
            {
                g_result_UniqueAddressingType = 0;
            }
            else if(ERR_IS_OK(strncmp_s((char *)res, RNC_MEM_POOL_NAME_LEN_MAX, RNC_UNIQUE_ADDRESSING_TYPE_1_STR, RNC_UNIQUE_ADDRESSING_TYPE_1_STR_LEN, &safec_ret_status)) && !(safec_ret_status))
            {
                g_result_UniqueAddressingType = 1;
            }
            else if(ERR_IS_OK(strncmp_s((char *)res, RNC_MEM_POOL_NAME_LEN_MAX, RNC_UNIQUE_ADDRESSING_TYPE_2_STR, RNC_UNIQUE_ADDRESSING_TYPE_2_STR_LEN, &safec_ret_status)) && !(safec_ret_status))
            {
                g_result_UniqueAddressingType = 2;
            }
            /*Verify Subscriber ID for unique identifier for EVO/IVP*/
            else if(ERR_IS_OK(strncmp_s((char *)res, RNC_MEM_POOL_NAME_LEN_MAX, RNC_UNIQUE_ADDRESSING_TYPE_3_STR, RNC_UNIQUE_ADDRESSING_TYPE_3_STR_LEN, &safec_ret_status)) && !(safec_ret_status))
            {
                g_result_UniqueAddressingType = 3;
            }
            else
            {
                DIAG_LOG_WARN(g_rnc_diag_handle, ("Unknown addressing type \"%s\"", res));
            }
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_UniqueAddressingType %u", g_result_UniqueAddressingType ) );

    /* RNC_UTILS_GetSubscriberIDValuefromConfig */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "SUBSCRIBER_ID_VALUE",
                                            &g_result_SubscriberID );
    if( !IS_OK(stat) )
    {
        /* set as false in case of subscriber_id not there in config. */
        g_result_SubscriberID = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_SubscriberID %u", g_result_SubscriberID ) );

    /* RNC_UTILS_GetSmartCardAccessEnableStatus */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "SMART_CARD_ACCESS_ENABLE",
                                            &g_result_SmartCardAccessEnable );
    if( !IS_OK(stat) )
    {
        g_result_SmartCardAccessEnable = 0;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_SmartCardAccessEnable %u", g_result_SmartCardAccessEnable ) );

    /* RNC_UTILS_GetProfileBasedFilteringEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "DVB_ADAPTER",
                                            "PROFILE_BASED_FILTERING_ENABLED",
                                            &g_result_DVB_ProfileBasedFilteringEnable );
    if( IS_OK(stat) )
    {
        g_result_DVB_ProfileBasedFilteringEnable = ( ( 0u == g_result_DVB_ProfileBasedFilteringEnable ) ? 0 : 1 );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading PROFILE_BASED_FILTERING_ENABLED"));
        g_result_DVB_ProfileBasedFilteringEnable = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_DVB_ProfileBasedFilteringEnable %u", g_result_DVB_ProfileBasedFilteringEnable ) );

    /* RNC_UTILS_GetGlobalFilteringEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_GLOBAL_FILTERING_ENABLED",
                                            &g_result_GlobalFilteringEnable );
    if( IS_OK(stat) )
    {
        g_result_GlobalFilteringEnable = ( ( 0u == g_result_GlobalFilteringEnable ) ? 0 : 1 );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading RNC_GLOBAL_FILTERING_ENABLED"));
        g_result_GlobalFilteringEnable = 0u;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_GlobalFilteringEnable %u", g_result_GlobalFilteringEnable ) );


    /* RNC_UTILS_GetTMSPidValue */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TMS_CONFIGURATION",
                                            "TMS_PID_VALUE",
                                            &g_result_TMSPidValue);
    if( !IS_OK(stat) )
    {
        /* set as invalid in case of tms_pid_value  not there in config. */
        g_result_TMSPidValue = 0xFFFFu;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_TMSPidValue %u", g_result_TMSPidValue ) );

    /* RNC_UTILS_GetTMSTableIdValue */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TMS_CONFIGURATION",
                                            "TMS_TABLE_ID_VALUE",
                                            &g_result_TMSTableIdValue);
    if( !IS_OK(stat) )
    {
        /* set as invalid in case of tms_table_id_value  not there in config. */
        g_result_TMSTableIdValue = 0xFFu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_TMSTableIdValue %u", g_result_TMSTableIdValue ) );

/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: For getting TMS configuration and filtering mode from config file */
    /* RNC_UTILS_GetTMSFilteringMode */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "TMS_CONFIGURATION",
                                            "TMS_FILTERING_MODE",
                                            &g_result_TMSFilteringMode );
    if( !IS_OK(stat) )
    {
        g_result_TMSFilteringMode = 0;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_TMSSmartCardFilteringEnable %u", g_result_TMSFilteringMode ) );
/* END_IRIS_DATA_TMS_PAM */

    /* RNC_UTILS_GetDvbAdapterEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_SRC_ADAPTER_DVB_ENABLED",
                                            &g_result_DVB_AdapterEnable );
    if( IS_OK(stat) )
    {
        g_result_DVB_AdapterEnable = ( ( 0u == g_result_DVB_AdapterEnable ) ? 0 : 1 );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading RNC_SRC_ADAPTER_DVB_ENABLED"));
        g_result_DVB_AdapterEnable = 0u;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_DVB_AdapterEnable %u", g_result_DVB_AdapterEnable ) );

    /* RNC_UTILS_GetMWAdapterEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_SRC_ADAPTER_MW_ENABLED",
                                            &g_result_MW_AdapterEnable );
    if( IS_OK(stat) )
    {
        g_result_MW_AdapterEnable = ( ( 0u == g_result_MW_AdapterEnable ) ? 0 : 1 );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading RNC_SRC_ADAPTER_MW_ENABLED"));
        g_result_MW_AdapterEnable = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_MW_AdapterEnable %u", g_result_MW_AdapterEnable ) );

    /* RNC_UTILS_GetIpAdapterEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "SETTINGS",
                                            "RNC_SRC_ADAPTER_IP_ENABLED",
                                            &g_result_IP_AdapterEnable );
    if( IS_OK(stat) )
    {
        g_result_IP_AdapterEnable = ( ( 0u == g_result_IP_AdapterEnable ) ? 0 : 1 );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading RNC_SRC_ADAPTER_IP_ENABLED"));
        g_result_IP_AdapterEnable = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_IP_AdapterEnable %u", g_result_IP_AdapterEnable ) );

    /*RNC_UTILS_GetPortMappingEnable */
    stat = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                            "UDP_ADAPTER",
                                            "PORT_MAPPING_ENABLED",
                                            &g_result_PortMappingEnable );
    if( !IS_OK(stat) )
    {
        /* true if PORT_MAPPING_ENABLED not present */
        g_result_PortMappingEnable = 0x00000001u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_result_PortMappingEnable %u", g_result_PortMappingEnable ) );

    /* RNC_UTILS_GetExtIntPorts */
    for( no_of_port = 0; no_of_port < NUM_PORTS; no_of_port++ )
    {
        stat |= SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                    "UDP_ADAPTER",
                                                    keyword[ no_of_port ],
                                                    &g_port[ no_of_port ] );
    }
    if( !IS_OK(stat) )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error reading UDP_ADAPTER"));
        g_port[ 0 ] = 0x0000BABAu;
        g_port[ 1 ] = 0x0000DEDAu;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Recommended external UDP port = %u(0x%04X), internal UDP port = %u(0x%04X)",
                                        g_port[ 0 ], g_port[ 0 ],
                                        g_port[ 1 ], g_port[ 1 ]));

    /* RNC_UTILS_GetOnDemandServerPath */
    strncpy_s((char *)g_res, SERVER_ADDRESS_LEN, RNC_ON_DEMAND_SERVER_PATH_STR, RNC_ON_DEMAND_SERVER_PATH_STR_LEN);
    g_res[ SERVER_ADDRESS_LEN - 1 ] = '\0';
    g_len = SERVER_ADDRESS_LEN;
    stat = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                                            "ON_DEMAND_SERVER",
                                            "URL_PATH",
                                            &g_len, g_res);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ON_DEMAND_SERVER - URL_PATH [%s]", g_res ) );

    /* RNC_UTILS_GetMsgboxImp */
    g_rv_len = RNC_UTILS_KEY_LEN_MAX;
    stat = SYSTEMCONFIG_GetStringValue(cfg_file_handle, "SETTINGS", "MSGBOX_IMP", &g_rv_len, g_rv );
    if( !IS_OK(stat) )
    {
        g_rv_len = 0u;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("SETTINGS - MSGBOX_IMP [%d][%s]", g_rv_len, g_rv ) );

    (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
