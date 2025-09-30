/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    the SSM Shared Planner interface

 */

#include <errno.h>

#include <pthread.h>
#include <upnp.h>
#include <string.h>
#include "system_common.h"
#include "memman_api.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemconfig.h"

#include "ssm_upnp_common.h"
#include "ssm_upnp_debug_private.h"
#include "ssm_upnp_pthread_private.h"
#include "ssm_upnp_dlist_private.h"
#include "ssm_upnp_private.h"
#include "ssm_upnp_device_private.h"
#include "ssm_upnp_client_private.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/* ######################### GLOBAL DECLARATION ############################################### */
#define SSM_UPNP_EVENT_STOP                  (1U)
#define SSM_UPNP_PAYLOAD_WORD_ALIGNED        (4U)
#define SSM_UPNP_HDL_INVALID (0x7FFFFFFF)
#define SSM_UPNP_LISTENER_HDL_INVALID (0xFFFFFFFFU)
#define SSM_UPNP_MAC_ADDRESS_INVALID  "000000000000"

#define SSM_UPNP_DEVICE_X_NDS_HW_VERSION_LEN      20U
#define SSM_UPNP_DEVICE_X_NDS_SERIAL_NUMBER_LEN   20U
#define SSM_UPNP_DEVICE_X_NDS_SW_VERSION_LEN      100U /* 100 chars needed to store full lenght of the generated version string */
#define SSM_UPNP_DEVICE_X_NDS_SW_UPDATE_DATE_LEN  20U

#ifdef SSM_COMPONENT_TEST
#define SSM_PRIVATE
#else
#define SSM_PRIVATE static
#endif

/* @brief defines the ssm upnp diag name */
#define SSM_UPNP_DIAG_NAME    "SSM_UPNP"
/* @brief defines the ssm upnp diag name */
#define SSM_UPNP_EXTRA_DIAG_NAME    "SSM_UPNP_EXTRA"
/* @brief Global SSM_UPNP memory pool handle pointer */
MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_MemoryPoolHandle = NULL;
/* @brief Global SSM_UPNP_XML memory pool handle pointer */
MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_XML_MemoryPoolHandle = NULL;
/* @brief Global SSM_UPNP_DOWNLOAD memory pool handle pointer */
MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle = NULL;

/** @brief Network IP address the device and control points can use*/
char g_SSM_UPNP_hostIP[SSM_UPNP_IP_ADDR_LEN] = "000.000.000.000";

/** @brief Network Interface name the device and control points can use*/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
static char f_SSM_UPNP_interfaceName[MAX_INTERFACE_NAME_LENGTH]={'\0'};
#endif

char g_SSM_UPNP_MacAddr[SSM_UPNP_MAC_ADDR_LEN] = SSM_UPNP_MAC_ADDRESS_INVALID;

SSM_UPNP_STATUS g_SSM_UPNP_Status = SSM_UPNP_STATUS_UNDEF;
SSM_UPNP_MacAddress g_mac_address = {0U,0U,0U,0U,0U,0U};

/** @brief Mutex used to protect initialisation */
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
extern SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_mutex;
#else
SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
#endif

/* ######################### GLOBAL DECLARATION ############################################### */

/** @brief Sample UPNP client information*/
extern SSM_UPNP_Client *g_SSM_UPNP_client;

extern uint32_t g_max_client_count;

/** @brief NDS device model description*/
uint8_t g_UPnP_Device_ModelDesc[SSM_UPNP_DEVICE_MODEL_DESC_LEN] = "";

/** @brief NDS device model number */
uint8_t g_UPnP_Device_ModelNum[SSM_UPNP_DEVICE_MODEL_NUMBER_LEN] = "";

/** @brief NDS device feature list */
uint8_t g_UPnP_Device_X_NDS_STBFeatureList[SSM_UPNP_DEVICE_X_NDS_STB_FEATURE_LIST_LEN] = "";

/** @brief NDS device smart card id */
uint8_t g_UPnP_Device_X_NDS_SC_ID[SSM_UPNP_DEVICE_X_NDS_SC_ID_LEN] = "";

/** @brief NDS device friendly name*/
uint8_t g_UPnP_Device_FriendlyName[SSM_UPNP_DEVICE_FRIENDLYNAME_LEN] = "";

/** @brief NDS device manufacturer*/
uint8_t g_UPnP_Device_Manufacturer[SSM_UPNP_DEVICE_MANUFACTURER_LEN] = "";

/** @brief NDS device model name*/
uint8_t g_UPnP_Device_ModelName[SSM_UPNP_DEVICE_MODEL_NAME_LEN] = "";

/** @brief NDS device port number*/
uint8_t g_UPnP_Device_X_NDS_PortNumber[SSM_UPNP_DEVICE_X_NDS_PORTNUMBER_LEN] = "";

/** @brief NDS device Identifier. */
uint8_t g_UPnP_Device_X_NDS_Device_Identifier[SSM_UPNP_DEVICE_X_NDS_DEVICE_IDENTIFIER_LEN] = "";

/** @brief NDS Model Number. */
uint8_t g_UPnP_Device_X_NDS_ModelNum[SSM_UPNP_DEVICE_X_NDS_MODELNUM_LEN] = "";

/** @brief NDS Household Token. */
uint8_t g_UPnP_Device_X_NDS_Household_Token[SSM_UPNP_DEVICE_X_NDS_HOUSEHOLD_TOKEN_LEN] = "";

/** @brief X_NDS_* values */
uint8_t g_UPnP_Device_X_NDS_HW_Version[SSM_UPNP_DEVICE_X_NDS_HW_VERSION_LEN] = "";
uint8_t g_UPnP_Device_X_NDS_Serial_Number[SSM_UPNP_DEVICE_X_NDS_SERIAL_NUMBER_LEN] = "";
uint8_t g_UPnP_Device_X_NDS_Chip_ID[SSM_UPNP_X_NDS_CHIP_ID_LEN] = "";
uint8_t g_UPnP_Device_X_NDS_SW_Version[SSM_UPNP_DEVICE_X_NDS_SW_VERSION_LEN] = "";
uint8_t g_UPnP_Device_X_NDS_SW_Update_Date[SSM_UPNP_DEVICE_X_NDS_SW_UPDATE_DATE_LEN] = "";
uint8_t g_UPnP_Device_X_NDS_Configuration_Manifest[SSM_UPNP_DEVICE_DESC_URL_MAXLEN] = "";
uint8_t  g_UPnP_Device_X_Cisco_DeviceID[SSM_UPNP_DEVICE_X_CISCO_DEVICE_ID_LEN]="";
uint8_t  g_UPnP_Device_VideoscapeURL[SSM_UPNP_DEVICE_VIDEOSCAPE_URL_LEN]="";

/** @brief NDS Household ID. */
uint8_t g_UPnP_Device_X_NDS_HouseholdId[SSM_UPNP_DEVICE_X_NDS_HOUSEHOLD_ID_LEN] = "";

uint8_t* g_UPnP_Device_Property_Strings[SSM_UPNP_DevicePropertyType_LastValue] =
{   NULL,  /* undef value */
    g_UPnP_Device_X_Cisco_DeviceID,
    g_UPnP_Device_VideoscapeURL,
    g_UPnP_Device_ModelDesc,
    g_UPnP_Device_ModelName,
    g_UPnP_Device_ModelNum,
    g_UPnP_Device_FriendlyName,
    g_UPnP_Device_Manufacturer,
    g_UPnP_Device_X_NDS_HW_Version,
    g_UPnP_Device_X_NDS_Serial_Number,
    g_UPnP_Device_X_NDS_Chip_ID,
    g_UPnP_Device_X_NDS_SW_Version,
    g_UPnP_Device_X_NDS_SW_Update_Date,
    g_UPnP_Device_X_NDS_Configuration_Manifest,
    g_UPnP_Device_X_NDS_PortNumber,
    g_UPnP_Device_X_NDS_Device_Identifier,
    g_UPnP_Device_X_NDS_ModelNum,
    g_UPnP_Device_X_NDS_Household_Token,
    g_UPnP_Device_X_NDS_STBFeatureList,
    g_UPnP_Device_X_NDS_SC_ID,
    g_UPnP_Device_X_NDS_HouseholdId
};

uint32_t g_UPnP_Device_Property_StringsLen[SSM_UPNP_DevicePropertyType_LastValue] =
{   0U,  /* undef value */
    SSM_UPNP_DEVICE_X_CISCO_DEVICE_ID_LEN,
    SSM_UPNP_DEVICE_VIDEOSCAPE_URL_LEN,
    SSM_UPNP_DEVICE_MODEL_DESC_LEN,
    SSM_UPNP_DEVICE_MODEL_NAME_LEN,
    SSM_UPNP_DEVICE_MODEL_NUMBER_LEN,
    SSM_UPNP_DEVICE_FRIENDLYNAME_LEN,
    SSM_UPNP_DEVICE_MANUFACTURER_LEN,
    SSM_UPNP_DEVICE_X_NDS_HW_VERSION_LEN,
    SSM_UPNP_DEVICE_X_NDS_SERIAL_NUMBER_LEN,
    SSM_UPNP_X_NDS_CHIP_ID_LEN,
    SSM_UPNP_DEVICE_X_NDS_SW_VERSION_LEN,
    SSM_UPNP_DEVICE_X_NDS_SW_UPDATE_DATE_LEN,
    SSM_UPNP_DEVICE_DESC_URL_MAXLEN,
    SSM_UPNP_DEVICE_X_NDS_PORTNUMBER_LEN,
    SSM_UPNP_DEVICE_X_NDS_DEVICE_IDENTIFIER_LEN,
    SSM_UPNP_DEVICE_X_NDS_MODELNUM_LEN,
    SSM_UPNP_DEVICE_X_NDS_HOUSEHOLD_TOKEN_LEN,
    SSM_UPNP_DEVICE_X_NDS_STB_FEATURE_LIST_LEN,
    SSM_UPNP_DEVICE_X_NDS_SC_ID_LEN,
    SSM_UPNP_DEVICE_X_NDS_HOUSEHOLD_ID_LEN
};

char* g_UPnP_Device_Property_StringsKey[SSM_UPNP_DevicePropertyType_LastValue] =
{   NULL,  /* undef value */
    "X_Cisco_DeviceID",
    "VideoscapeURL",
    "modelDescription",
    "modelName",
    "modelNumber",
    "friendlyName",
    "manufacturer",
    ":X_NDS_HW_Version",
    ":X_NDS_Serial_Number",
    ":X_NDS_ChipID",
    ":X_NDS_SW_Version",
    ":X_NDS_SW_Update_Date",
    ":X_NDS_Configuration_Manifest",
    ":X_NDS_PortNumber",
    ":X_NDS_Device_Identifier",
    ":X_NDS_ModelNum",
    ":X_NDS_HouseholdToken",
    ":X_NDS_STBFeatureList",
    ":X_NDS_SC_ID",
    ":X_NDS_HouseholdId"
};

/* ############################### LOCAL VARIABLE DECLARATIONS ################################ */

/** @brief Thread object for thread generation and management*/
 static char f_SSM_UPNP_Invalid_IP[SSM_UPNP_IP_ADDR_LEN] = "000.000.000.000";

 /** @Number of clients registed on shared planner*/
static uint32_t f_SSM_UPNP_InitCount = 0U;

 /* @brief SSM UPNP DOWNLOAD context */
SYSTEMUTIL_CTX_Context g_SSM_UPNP_download_ctx;

 /* @brief SSM UPNP XML context */
SYSTEMUTIL_CTX_Context g_SSM_UPNP_xml_ctx;

/* @brief SSM UPNP context */
SYSTEMUTIL_CTX_Context g_SSM_UPNP_ctx;

/* ######################### LOCAL FUNCTIONS ################################################## */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_DOWNLOAD_SystemUtil_FreeStaticP(void *ptr);
static void* SSM_UPNP_DOWNLOAD_SystemUtil_AllocStaticP(uint32_t size);
SSM_PRIVATE int SSM_UPNP_DOWNLOAD_SystemUtil_PrintMsg(const char *msg);
SSM_PRIVATE int SSM_UPNP_DOWNLOAD_SystemUtil_PrintError(const char *msg);

SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_XML_SystemUtil_FreeStaticP(void *ptr);
static void* SSM_UPNP_XML_SystemUtil_AllocStaticP(uint32_t size);
SSM_PRIVATE int SSM_UPNP_XML_SystemUtil_PrintMsg(const char *msg);
SSM_PRIVATE int SSM_UPNP_XML_SystemUtil_PrintError(const char *msg);

SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_SystemUtil_FreeStaticP(void *ptr);
static void* SSM_UPNP_SystemUtil_AllocStaticP(uint32_t size);
SSM_PRIVATE int SSM_UPNP_SystemUtil_PrintMsg(const char *msg);
SSM_PRIVATE int SSM_UPNP_SystemUtil_PrintError(const char *msg);

/*
 data used to init and term common things in a loop
*/
typedef struct SSM_UPNP_Init_Common_Control_Tag
{
    char*                        config_name_key;
    char*                        config_size_key;
    char*                        config_flags_key;
    MEMMAN_API_MemoryPoolHandle  **pool_handle;
    SYSTEMUTIL_CTX_Context       *context;
    SYSTEMUTIL_CTX_FreeMemFunc   freefunc;
    SYSTEMUTIL_CTX_AllocMemFunc  allocfunc;
    SYSTEMUTIL_CTX_PrintMsgFunc  msgfunc;
    SYSTEMUTIL_CTX_PrintErrFunc  errfunc;
}SSM_UPNP_Init_Common_Control;

#define SSM_UPNP_NUM_POOLS   3

static SSM_UPNP_Init_Common_Control f_SSM_UPNP_Init_Pools_Context[SSM_UPNP_NUM_POOLS] =
{
  { SSM_UPNP_XML_MEMORY_POOL_SECTION_POOL_NAME_KEY,
    SSM_UPNP_XML_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
    SSM_UPNP_XML_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
    &gpSSM_UPNP_XML_MemoryPoolHandle,
    &g_SSM_UPNP_xml_ctx,
    (SYSTEMUTIL_CTX_FreeMemFunc)SSM_UPNP_XML_SystemUtil_FreeStaticP,
    (SYSTEMUTIL_CTX_AllocMemFunc)SSM_UPNP_XML_SystemUtil_AllocStaticP,
    (SYSTEMUTIL_CTX_PrintMsgFunc)SSM_UPNP_XML_SystemUtil_PrintMsg,
    (SYSTEMUTIL_CTX_PrintErrFunc)SSM_UPNP_XML_SystemUtil_PrintError,
  },
  { SSM_UPNP_DOWNLOAD_MEMORY_POOL_SECTION_POOL_NAME_KEY,
    SSM_UPNP_DOWNLOAD_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
    SSM_UPNP_DOWNLOAD_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
    &gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle,
    &g_SSM_UPNP_download_ctx,
    (SYSTEMUTIL_CTX_FreeMemFunc)SSM_UPNP_DOWNLOAD_SystemUtil_FreeStaticP,
    (SYSTEMUTIL_CTX_AllocMemFunc)SSM_UPNP_DOWNLOAD_SystemUtil_AllocStaticP,
    (SYSTEMUTIL_CTX_PrintMsgFunc)SSM_UPNP_DOWNLOAD_SystemUtil_PrintMsg,
    (SYSTEMUTIL_CTX_PrintErrFunc)SSM_UPNP_DOWNLOAD_SystemUtil_PrintError
  },
  { SSM_UPNP_MEMORY_POOL_SECTION_POOL_NAME_KEY,
    SSM_UPNP_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
    SSM_UPNP_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
    &gpSSM_UPNP_MemoryPoolHandle,
    &g_SSM_UPNP_ctx,
    (SYSTEMUTIL_CTX_FreeMemFunc)SSM_UPNP_SystemUtil_FreeStaticP,
    (SYSTEMUTIL_CTX_AllocMemFunc)SSM_UPNP_SystemUtil_AllocStaticP,
    (SYSTEMUTIL_CTX_PrintMsgFunc)SSM_UPNP_SystemUtil_PrintMsg,
    (SYSTEMUTIL_CTX_PrintErrFunc)SSM_UPNP_SystemUtil_PrintError
  }
};

#define SSM_MEMORY_PROFILING 0 /* set to a granularity value eg 0x1000 */
#if SSM_MEMORY_PROFILING
/*
   to cut down the output when profiling and not slow things up
   f_*_count is the number alloc/free
   f_*_free  is the amount free when last message output
   allocs increment by 0x10000, frees increment by 1
   the granularity value should be chosen  to give useful info but not much of it
*/
    #define SSM_MEMORY_MIN_COUNT 40
    static int f_download_count;
    static int f_download_free;
    static int f_download_min;
    static int f_xml_count;
    static int f_xml_free;
    static int f_xml_min;
    static int f_main_count;
    static int f_main_free;
    static int f_main_min;
    #define SSM_MEMORY_MONITOR(count,free,handle,incr,minfree)  \
    {\
        int counts = (*(count)>>16)+(*(count)&0xffff);\
        int next = MEMMAN_API_GetMemorySizeP(handle,MEMMAN_API_MemInfoPoolFreeSize);\
        if( *(minfree) > next )\
        {\
            *(minfree) = next;\
        }\
        if( counts > SSM_MEMORY_MIN_COUNT )\
        {\
            int delta = next-*(free);\
            if( (delta > SSM_MEMORY_PROFILING) || (delta < -SSM_MEMORY_PROFILING) )\
            {\
                SSM_UPNP_DBG_INFO(("%d allocs %d frees - delta %d free %d headroom %d",\
                                        *(count)>>16,*(count)&0xffff,delta,next,*(minfree)));\
                *(free) = next;\
                *(count) = -incr;\
            }\
        }\
        *(count) += incr;\
    }
#else
    #define SSM_MEMORY_MONITOR(count,free,handle,incr,minfree)
#endif

/** @brief converts the current character(s) to an UTF-8 character 
    @param[in] ss current char(s) to be converted to int
    @param[out] len length in chars of converted UTF-8 chars
    @return UTF-8 char as int 
    @return -1 if char(s) are invalid
*/
static int SSM_UPNP_UTF8ToInt( const char *ss, int *len )
{
    int retval;
    unsigned char *s = ( unsigned char * )ss;
    uint32_t c = *s;

    if( c <= 127U ) 
    {            
        /* If c<=127, c is just the character. */
        *len = 1U;
        retval = c;
    } 
    else if( (strlen(ss) > 1U) &&( c & 0xE0U ) == 0xC0 && ( ((uint32_t)s[1U]) & 0xc0U ) == 0x80 ) 
    {  
        /* A sequence of 110xxxxx and 10xxxxxx? */
        *len = 2U;
        retval =  ( ( ( c & 0x1fU ) << 6U ) | ( ((uint32_t)s[1U]) & 0x3fU ) );
    } 
    else if( (strlen(ss) > 2U) && ( c & 0xF0U ) == 0xE0 && ( ((uint32_t)s[1U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[2U]) & 0xc0U ) == 0x80 ) 
    {   
        /* A sequence of 1110xxxx,10xxxxxx and 10xxxxxx ? */
        *len = 3U;
        retval = ( ( ( c & 0xfU ) << 12U ) | ( ( ((uint32_t)s[1U]) & 0x3fU ) << 6U ) |
                 ( ((uint32_t)s[2U]) & 0x3fU ) );
    } 
    else if( (strlen(ss) > 3U) && ( c & 0xf8U ) == 0xf0 && ( ((uint32_t)s[1U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[2U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[3U]) & 0xc0U ) == 0x80 ) 
    {    
        /* A sequence of 11110xxx,10xxxxxx,10xxxxxx and 10xxxxxx ? */
        *len = 4U;
        retval = ( ( ( c & 0x7U ) << 18U ) | ( ( ((uint32_t)s[1U]) & 0x3fU ) << 12U ) |
                 ( ( ((uint32_t)s[2]) & 0x3fU ) << 6U ) | ( ((uint32_t)s[3U]) & 0x3fU ) );
    } 
    else if( (strlen(ss) > 4U) && ( c & 0xfcU ) == 0xf8 && (((uint32_t) s[1U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[2U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[3U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[4U]) & 0xc0U ) == 0x80 ) 
    { 
        /* A sequence of 111110xx,10xxxxxx,10xxxxxx,10xxxxxx,10xxxxxx ? */
        *len = 5U;
        retval = ( ( ( c & 0x3U ) << 24U ) | ( ( ((uint32_t)s[1U]) & 0x3fU ) << 18U ) |
                 ( ( ((uint32_t)s[2U]) & 0x3fU ) << 12U ) | ( ( ((uint32_t)s[3U]) & 0x3fU ) << 6U ) |
                 ( ((uint32_t)s[4U]) & 0x3fU ) );
    } 
    else if( (strlen(ss) > 5U) && ( c & 0xfeU ) == 0xfc && ( ((uint32_t)s[1U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[2U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[3U]) & 0xc0U ) == 0x80 && ( ((uint32_t)s[4U]) & 0xc0U ) == 0x80 && (((uint32_t)s[5U]) & 0xc0U ) == 0x80 ) 
    {  
        /* A sequence of 1111110x,10xxxxxx,10xxxxxx,10xxxxxx,10xxxxxx and 10xxxxxx ? */
        *len = 6U;
        retval = ( ( ( c & 0x1U ) << 30U ) | ( ( ((uint32_t)s[1U]) & 0x3fU ) << 24U ) |
                 ( ( ((uint32_t)s[2U]) & 0x3fU ) << 18U ) | ( ( ((uint32_t)s[3U]) & 0x3fU ) << 12U ) |
                 ( ( ((uint32_t)s[4U]) & 0x3fU ) << 6U ) | ( ((uint32_t)s[5U]) & 0x3fU ) );
    } 
    else
    {
        /* Error, no valid case detected*/
        retval = -1;
    }
    
    return retval;
}

/** @brief checks if the string is an valid UTF-8 string
    @param[in] str string to be checked on UTF-8 compliance
    @return true valid string
    @return false invalid string
*/
static bool SSM_UPNP_IsValidUTF8String(const char* str)
{
   int i;
   int len = strlen(str);
   bool valid = true;
   int utf8len;
   int utf8char;
   
   SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_IsValidUTF8String");

   /* start at the beginning of the string */
   i = 0;
   while(i<len)
   {
      utf8char = SSM_UPNP_UTF8ToInt(&str[i],&utf8len);
      if (utf8char == -1)
      {
          SSM_UPNP_DBG_WARN(("string not utf-8 at position %d, string at i ='%s'",i,&str[i]));
          valid = false;
          break;
      }
      /* progress the amount of bytes in the string that make up the detected utf-8 char*/
      i += utf8len;
   }
   return valid;
}


/** @brief Append the source string to destination string.*/
void SSM_UPNP_StringCat(char * str_dst, const char * str_src, size_t str_dest_max_len)
{
    size_t n = 0U;

    SSM_UPNP_EXTRA_DBG_FN_ENTRY("SSM_UPNP_StringCat");

    /* Check whether there is enough space for the string to be appended. */
    if (strlen(str_src) > ((str_dest_max_len - strlen(str_dst)) - 1U))
    {
        SSM_UPNP_EXTRA_DBG_WARN(("Memory overflow when concatenating %dbytes to buffer with free size %dbytes.", strlen(str_src), (str_dest_max_len - strlen(str_dst) - 1U)));
        n = (str_dest_max_len - strlen(str_dst)) - 1U;
    }
    else
    {
       n = strlen(str_src);
    }

    (void)strncat(str_dst, str_src, n);

    SSM_UPNP_EXTRA_DBG_FN_EXIT(0);
}

/** @brief Copy source string to target string.*/
void SSM_UPNP_StringCopy(char * str_dst,
                           const char * str_src,
                           size_t n)

{
    SSM_UPNP_EXTRA_DBG_FN_ENTRY("SSM_UPNP_StringCopy");

    (void)strncpy(str_dst, str_src, n);

    str_dst[n] = '\0';/* Add a terminator anyway. */

    SSM_UPNP_EXTRA_DBG_FN_EXIT(0);
}

/** @brief Copy source string to target string, deallocs and allocs dest.*/
bool SSM_UPNP_StringCopyAndAlloc(char ** str_dst,
                                 const char * str_src,
                                 size_t n)
{
   bool return_value = false;

   SSM_UPNP_EXTRA_DBG_FN_ENTRY("SSM_UPNP_StringCopyAndAlloc");

   if (*str_dst != NULL)
   {
       /*Free the data */
       (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle,*str_dst);
   }

   /* allocate the space needed */
   *str_dst =  MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U,  n+1U);
   if (*str_dst == NULL)
   {
       SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed for copying string '%s'",str_src));
   }
   else
   {
      /* copy the data */
      SSM_UPNP_StringCopy(*str_dst, str_src, n);
      return_value = true;
   }

   return return_value;
}

/** @brief This function returns an SSM pool name and its size
  * @param[out] name SSM_UPNP pool name read from the config file (can be NULL)
  * @param[in] name_key Memory pool name key in config file
  * @param[in] size_key Memory pool size key in config file
  * @param[in] flags_key Memory pool flags key in config file
  * @param[in] maxNameLength maximum length for the SSM pool name
  * @param[out] size SSM pool size in byte
  * @param[out] flags Memory pool flags
  * @return SSM_API_STATUS_OK or SSM_UPNP_STATUS_ERROR
  */
SYSTEM_STATUS SSM_UPNP_ReadMemoryPoolConfiguration(const char *filename,
                                              char *name,
                                              const char* name_key,
                                              const char* size_key,
                                              const char* flags_key,
                                              uint32_t maxNameLength,
                                              uint32_t* size,
                                              uint32_t* flags)
{
    SYSTEM_STATUS       status = SSM_UPNP_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle;
    bool                configFileOpened = false;
    char                poolName[SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t            poolNameLen = SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ReadMemoryPoolConfiguration");

    /* try to open the config file */
    if (SYSTEMCONFIG_OpenFile(filename, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("unable to open config file."));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        configFileOpened = true;
        SSM_UPNP_DBG_INFO(("config file opened!"));

        if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                        SSM_MEMORY_POOL_SECTION_NAME,
                                        name_key,
                                        &poolNameLen,
                                        poolName)
                                        != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read the pool name from the config file."));
            status = SSM_UPNP_STATUS_ERROR;
        }
        /* store the name in the returned string */
        else if ((name != NULL) && (maxNameLength > poolNameLen))
        {
            /* The 3rd parameter is supposed to be the max lengh of "name",
             * which is defined by the caller of this interface. Be careful it
             * CAN vary. */
            SSM_UPNP_StringCopy(name, poolName, (size_t)SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH);

            if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             SSM_MEMORY_POOL_SECTION_NAME,
                                             size_key,
                                             size)
                                             != SYSTEMCONFIG_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("unable to read the pool size from the config file."));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                SSM_UPNP_DBG_INFO(("Pool name: %s", poolName));
                SSM_UPNP_DBG_INFO(("Pool size: %lu", *size));

                if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                 SSM_MEMORY_POOL_SECTION_NAME,
                                                 flags_key,
                                                 flags)
                                                 != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the pool flags from the config file."));
                    status = SSM_UPNP_STATUS_ERROR;
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Pool flags: %lu", *flags));
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("unable to return the pool name"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }

    /* Close the file if succesfully opened */
    if (configFileOpened == true)
    {
        if (SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to close config file"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/* ######################### SSM UPNP API FUNCTIONS ##################################### */
/** @brief SSM initialises UPNP library.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_UPNP_INIT_ERROR
    @pre    None
    @post SSM UPNP interface initialised.

    Initialise SSM UPNP interface.

    Reasons for failure:

    -# Failure to initialise DIAG API.
    -# Failure to initialise MEMMAN API.
    -# Failure to allocate SYSTEMUTIL resources.
    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure current *.cfg files are present for each component.

   This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_Init(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_UPNP_INIT_ERROR;
    SYSTEM_STATUS thread_status = SSM_UPNP_STATUS_OK;
#ifdef ENABLE_LP64_SUPPORT
    size_t poolSize = 0U;
    size_t memory_size = 0U;
#else
    uint32_t poolSize = 0U;
    uint32_t memory_size = 0U;
#endif
    char     poolName[SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t poolFlags = 0U;

    int      pool_ind = SSM_UPNP_NUM_POOLS+1;  /* error condition */

    DIAG_DECLARE_FUNCTION("SSM_UPNP_Init");
    if (f_SSM_UPNP_InitCount == 0U)
    {
        /* not protected by the Mutex, since we want the ENTRY to be printed outside the MUTEX */
        (void)SSM_UPNP_DiagInit();
    }
    DIAG_LOG_FN_ENTRY(g_DiagSsmUpnpSegId);

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* Check if we are already initialised */
        if (f_SSM_UPNP_InitCount == 0U)
        {
            if (UpnpInitializeStack() != UPNP_E_SUCCESS)
            {
                SSM_UPNP_DBG_FATAL(("UPnPInitializeStack failed"));
            }
            else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
            {
                SSM_UPNP_DBG_FATAL(("MEMMAN_API_Init failed"));
            }
            else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Init())
            {
                SSM_UPNP_DBG_FATAL(("SYSTEMUTIL XML library initialisation failure"));
            }
            else
            {
                pool_ind = 0;
                while( pool_ind < SSM_UPNP_NUM_POOLS )
                {
                    if (SSM_UPNP_ReadMemoryPoolConfiguration(SSM_UPNP_CONFIG_FILENAME, poolName,
                                                        f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key,
                                                        f_SSM_UPNP_Init_Pools_Context[pool_ind].config_size_key,
                                                        f_SSM_UPNP_Init_Pools_Context[pool_ind].config_flags_key,
                                                        SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH,
                                                        &poolSize,
                                                        &poolFlags) != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_FATAL(("SSM_UPNP_ReadMemoryPoolConfiguration %s failed",
                                                    f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key));
                        pool_ind = SSM_UPNP_NUM_POOLS;
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                                                   f_SSM_UPNP_Init_Pools_Context[pool_ind].context,
                                                   f_SSM_UPNP_Init_Pools_Context[pool_ind].allocfunc,
                                                   f_SSM_UPNP_Init_Pools_Context[pool_ind].freefunc,
                                                   f_SSM_UPNP_Init_Pools_Context[pool_ind].msgfunc,
                                                   f_SSM_UPNP_Init_Pools_Context[pool_ind].errfunc))
                    {
                        SSM_UPNP_DBG_FATAL(("Failed to create SYSTEMUTIL UPNP context - %s",
                                                    f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key));
                        pool_ind = SSM_UPNP_NUM_POOLS;
                    }
                    else if ( pool_ind != (SSM_UPNP_NUM_POOLS-1) ) /* main pool has further processing */
                    {
                        if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(f_SSM_UPNP_Init_Pools_Context[pool_ind].pool_handle,
                                                                                 poolName,
                                                                                 poolFlags,
                                                                                 NULL,
                                                                                 poolSize,
                                                                                 (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                                                 0U))
                        {
                            SSM_UPNP_DBG_FATAL(("SSM UPNP XML Memory pool %S creation failed",
                                                        f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key));
                            status = SSM_UPNP_STATUS_UPNP_MALLOC_ERROR;
                            pool_ind = SSM_UPNP_NUM_POOLS;
                        }
                    }
                    else{ /* no else */ }
                    pool_ind++;
                }
            }
            if( pool_ind == SSM_UPNP_NUM_POOLS ) /* no errs so far */
            {
                /* Calculate how much memory we need */
                /* There will be some overhead needed for thread stack allocation, service description URLs etc. */

                /* Client allocations... */
                memory_size += SSM_UPNP_Client_GetMemoryRequirements();

                /* Device allocations... */
                memory_size += SSM_UPNP_Device_GetMemoryRequirements();

                /* Device manager allocations... */
                memory_size += SSM_UPNP_DM_GetMemoryRequirements();

                SSM_UPNP_DBG_INFO(("Calculated memory size %d : Config file memory size %d",memory_size, poolSize));

                poolSize += memory_size;


                /* Create the SSM UPNP memory pool */
                if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&gpSSM_UPNP_MemoryPoolHandle,
                                                                              poolName,
                                                                              poolFlags,
                                                                              NULL,
                                                                              poolSize,
                                                                              (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                                              0U))
                {
                    SSM_UPNP_DBG_FATAL(("Memory pool creation failed"));
                    status = SSM_UPNP_STATUS_UPNP_MALLOC_ERROR;
                }
                else if (SYSTEMALARM_Init() != SYSTEMALARM_STATUS_OK)
                {
                    SSM_UPNP_DBG_FATAL(("SYSTEMALARM_Init() Failed"));
                }
                else if(SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
                {
                    SSM_UPNP_DBG_FATAL(("Failed to initialise system string library"));
                }
                /* Create the systemitc queue */
                else if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
                {
                    SSM_UPNP_DBG_FATAL(("Failed to call SYSTEMITC_API_Init"));
                }
                else if (SYSTEMUTIL_DLIST_Init()!= SYSTEMUTIL_STATUS_OK)
                {
                    SSM_UPNP_DBG_FATAL(("SYSTEMUTIL DLIST library initialisation failed"));
                }
                else
                {
                    if (SSM_UPNP_STATUS_OK != SSM_UPNP_Device_Init())
                    {
                        SSM_UPNP_DBG_FATAL(("Failed to initialise UPnP device"));
                    }
                    else if (SSM_UPNP_STATUS_OK != SSM_UPNP_ClientInit())
                    {
                        SSM_UPNP_DBG_FATAL(("Failed to initialise UPnP client"));
                        (void)SSM_UPNP_Device_Term();
                    }
                    else
                    {
                        /* Increase number of the UPnP clients */
                        f_SSM_UPNP_InitCount++;
                        status = SSM_UPNP_STATUS_OK;
                        SSM_UPNP_DBG_INFO(("SSM UPNP interface initialised successfully"));
                    }
                }

            }
        }
        else
        {
            /* Increase number of UPnP clients */
            f_SSM_UPNP_InitCount++;
            SSM_UPNP_DBG_INFO(("SSM UPNP interface already initialised"));
            status = SSM_UPNP_STATUS_OK;
        }

        /* Clean up the resources if we failed to initialise successfully */
        if (status != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Error occurred in initialising SSM UPNP interface"));

             /* Destroy SYSTEMUTIL DLIST context and terminate the library */
            (void)SYSTEMUTIL_CTX_ContextDestroy(g_SSM_UPNP_ctx);
            (void)SYSTEMUTIL_DLIST_Term();

             /*Terminate systemalarm, xml interface*/
            (void)SYSTEMITC_API_Term();
            (void)SYSTEMSTRING_Term();
            (void)SYSTEMALARM_Term;
            (void)SYSTEMUTIL_CTX_ContextDestroy(g_SSM_UPNP_xml_ctx);
            (void)SYSTEMUTIL_CTX_ContextDestroy(g_SSM_UPNP_download_ctx);
            (void)SYSTEMUTIL_XML_Term();
            (void)UpnpTerminateStack();

            /*Free SSM UPNP memory pool*/
            if (gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle != NULL)
            {
                (void)MEMMAN_API_MemoryPoolDestroyP(gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle);
                gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle = NULL;
            }
            if (gpSSM_UPNP_XML_MemoryPoolHandle != NULL)
            {
                (void)MEMMAN_API_MemoryPoolDestroyP(gpSSM_UPNP_XML_MemoryPoolHandle);
                gpSSM_UPNP_XML_MemoryPoolHandle = NULL;
            }
            if (gpSSM_UPNP_MemoryPoolHandle != NULL)
            {
                (void)MEMMAN_API_MemoryPoolDestroyP(gpSSM_UPNP_MemoryPoolHandle);
                gpSSM_UPNP_MemoryPoolHandle = NULL;
            }
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }
#if SSM_MEMORY_PROFILING
    /* initial values */
    f_main_free     = MEMMAN_API_GetMemorySizeP(gpSSM_UPNP_MemoryPoolHandle,
                                                MEMMAN_API_MemInfoPoolFreeSize);
    f_xml_free      = MEMMAN_API_GetMemorySizeP(gpSSM_UPNP_XML_MemoryPoolHandle,
                                                MEMMAN_API_MemInfoPoolFreeSize);
    f_download_free = MEMMAN_API_GetMemorySizeP(gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle,
                                                MEMMAN_API_MemInfoPoolFreeSize);
    f_download_count = 0;
    f_xml_count = 0;
    f_main_count = 0;
    f_download_min = f_download_free;
    f_xml_min = f_xml_free;
    f_main_min = f_main_free;
#endif
    thread_status = thread_status;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/**@brief Terminate UPNP library.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_UPNP_TERM_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post SSM UPNP interface terminated.

   Terminates UPNP.

   Reasons for failure:

    -# Failed to cleanup SYSTEMUTIL resources.
    -# Failed to close IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP has been initialised.

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Term(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    int l_upnp_status = UPNP_E_SUCCESS;
    uint32_t i = 0U;
    SSM_UPNP_ClientEvent_Payload payload;
#ifdef SSM_COMPONENT_TEST
    uint32_t poolfree;
    uint32_t poolsize;
#endif
    int pool_ind;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Term");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if(f_SSM_UPNP_InitCount == 0U)
        {
            SSM_UPNP_DBG_INFO(("SSM UPnP interface already terminated"));
        }
        else
        {
            if(f_SSM_UPNP_InitCount == 1U)
            {
                if(gpSSM_UPNP_MemoryPoolHandle !=NULL)
                {
                    /* First, ensure we are stopped */
                    payload.post_on_completion = true;
                    (void)SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UPNP_STOP);

                    /*Destroy device*/
                    if (g_SSM_UPNP_device_list != NULL)
                    {
                        if (SSM_UPNP_Device_Remove(SSM_UPNP_DEVICE_HDL_INVALID, true) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("SSM_UPNP_Device_Remove() failed"));
                        }
                    }

                    /* Terminate SSM UPNP client interface*/
                    if (SSM_UPNP_ClientTerm() != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_WARN(("Failed to terminate client"));
                    }

                    SSM_UPNP_DBG_INFO(("UPNP library successfully terminated!"));

                    /*Invalidate MAC address */
                    SSM_UPNP_StringCopy(g_SSM_UPNP_MacAddr, SSM_UPNP_MAC_ADDRESS_INVALID, (size_t)SSM_UPNP_MAC_ADDR_LEN - 1U);

                    for(i = 0U; i < SSM_UPNP_MAC_ADDRESS_LEN; i++)
                    {
                        g_mac_address[i] = 0U;
                    }

                    /* Terminate xml library */
                    if (SYSTEMUTIL_XML_Term() != SYSTEMUTIL_STATUS_OK)
                    {
                        SSM_UPNP_DBG_WARN(("SYSTEMUTIL XML library termination failed"));
                    }
                    /* Terminate SSM UPNP device interface*/
                    if (SSM_UPNP_Device_Term() != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_WARN(("Failed to terminate device"));
                    }

                    /* Terminate systemalarm */
                    if (SYSTEMALARM_Term() != SYSTEMALARM_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("SYSTEMALARM_Term() failed"));
                    }

                    if(SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to terminate system string library"));
                    }

                    SSM_UPNP_DBG_INFO(("Destroy memory pool and contexts..."));

                    pool_ind = 0;
                    while( pool_ind < SSM_UPNP_NUM_POOLS )
                    {
                        if (SYSTEMUTIL_CTX_ContextDestroy(*f_SSM_UPNP_Init_Pools_Context[pool_ind].context) != SYSTEMUTIL_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to destroy systemutil context - %s",
                                                        f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key));
                        }
#ifdef SSM_COMPONENT_TEST
                        /* Check that all allocations have been freed, and flag a warning if not */
                        poolfree = MEMMAN_API_GetMemorySizeP(*f_SSM_UPNP_Init_Pools_Context[pool_ind].pool_handle, MEMMAN_API_MemInfoPoolFreeSize);
                        poolsize = MEMMAN_API_GetMemorySizeP(*f_SSM_UPNP_Init_Pools_Context[pool_ind].pool_handle,MEMMAN_API_MemInfoPoolTotalSize);
                        if (poolfree != poolsize)
                        {
                            SSM_UPNP_DBG_WARN(("%u bytes leaked in %s (poolfree:%d poolsize:%d)",
                                                   (poolsize - poolfree),f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key, poolfree,poolsize));
                        }
#endif
                        if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(*f_SSM_UPNP_Init_Pools_Context[pool_ind].pool_handle))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to destroy %s",f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                        else
                        {
                            *f_SSM_UPNP_Init_Pools_Context[pool_ind].pool_handle = NULL;
                            SSM_UPNP_DBG_INFO(("%s destroyed!",f_SSM_UPNP_Init_Pools_Context[pool_ind].config_name_key));
                        }
                        pool_ind++;
                    }
                    if (SYSTEMUTIL_DLIST_Term() != SYSTEMUTIL_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_DLIST_Term() failed"));
                    }
                    if (status == SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_INFO(("SSM UPNP Terminated!"));
                        f_SSM_UPNP_InitCount--;
                    }

                    SSM_UPNP_DBG_INFO(("Destroy ITC..."));
                    (void)SYSTEMITC_API_Term();
                }
                if (UpnpTerminateStack() != UPNP_E_SUCCESS)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to terminate UPnP Stack"));
                }
            }
            else
            {
                f_SSM_UPNP_InitCount--;
                SSM_UPNP_DBG_INFO(("SSM UPNP interface usage reference count=%d", f_SSM_UPNP_InitCount));
                status = SSM_UPNP_STATUS_OK;
            }
        }

        l_upnp_status = l_upnp_status;

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Failed to lock mutex"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/** @brief Set the network address the device and control points can use
    @param[in] ip_addr  IP address to be used
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post Network address initialised and used by UPnP

    Sets the network address to be used by UPnP interface.

    Reasons for failure:

    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP interface has been initialised.

    This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_SetNetworkAddress(const char* ip_addr)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetNetworkAddress");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Set the network IP address*/
        SSM_UPNP_StringCopy(g_SSM_UPNP_hostIP, ip_addr, (size_t)SSM_UPNP_IP_ADDR_LEN - 1U);
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("SSM_UPNP_SetNetworkAddress: network IP is %s", g_SSM_UPNP_hostIP));
		
        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}



/** @brief Set the interface name  the device and control points can use
    @param[in] interface name to be used
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post Network name initialised and used by UPnP

    Sets the interface name  to be used by UPnP interface.

    Reasons for failure:

    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP interface has been initialised.

    This is a non-blocking method.

*/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
SYSTEM_STATUS SSM_UPNP_SetPreferedInterfaceName(const char* interface_name, size_t interfaceNameSize)                          
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetPreferedInterfaceName");
	
    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Set the network IP address*/
        SSM_UPNP_StringCopy(f_SSM_UPNP_interfaceName, interface_name, interfaceNameSize );
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("SSM_UPNP_SetPreferedInterfaceName Interface Name  is %s", f_SSM_UPNP_interfaceName));

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}
#endif

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
void SSM_GetPreferredInterfaceName(char * preferrred_Interface_name)
{
    if(strlen(f_SSM_UPNP_interfaceName) != 0)
    {
        if(preferrred_Interface_name !=NULL)
        {
            strncpy(preferrred_Interface_name, f_SSM_UPNP_interfaceName, sizeof(f_SSM_UPNP_interfaceName) );
        }
    }
}
#endif

SYSTEM_STATUS SSM_UPNP_GetNetworkAddress (char *ip_address)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_GetNetworkAddress");

    if (ip_address != NULL)
    {
        /*fail save: initialise the network IP address*/
        SSM_UPNP_StringCopy(ip_address, "", (size_t)SSM_UPNP_IP_ADDR_LEN - 1U);

        /* Lock mutex */
        if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            /*Set the network IP address*/

            if (SSM_UPNP_CLIENT_IsUPnPRunning() == true)
	        {
                SSM_UPNP_StringCopy(ip_address, g_SSM_UPNP_hostIP, (size_t)SSM_UPNP_IP_ADDR_LEN - 1U);

                status = SSM_UPNP_STATUS_OK;
            }
            SSM_UPNP_DBG_INFO(("SSM_UPNP_GetNetworkAddress: network IP is %s (empty equals stack not running)", ip_address));

            /* Unlock mutex */
            if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
            }
        }
    }
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Set the MAC address, which will be used to construct upnp device uuid
    @param[in] mac_address  MAC address
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post MAC address initialised

    Reasons for failure:

    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP interface has been initialised.

    This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_SetMacAddress( SSM_UPNP_MacAddress mac_address )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetMacAddress");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Cache the MAC address*/
        memcpy(g_mac_address, mac_address, sizeof(SSM_UPNP_MacAddress));

        SSM_UPNP_DBG_INFO(("SSM UPnP MAC address %02x:%02x:%02x:%02x:%02x:%02x",
                                  g_mac_address[0],
                                  g_mac_address[1],
                                  g_mac_address[2],
                                  g_mac_address[3],
                                  g_mac_address[4],
                                  g_mac_address[5]));

        (void)snprintf(g_SSM_UPNP_MacAddr, SSM_UPNP_MAC_ADDR_LEN, "%02x%02x%02x%02x%02x%02x",
                       mac_address[0],
                       mac_address[1],
                       mac_address[2],
                       mac_address[3],
                       mac_address[4],
                       mac_address[5]);

        SSM_UPNP_DBG_INFO(("MAC address in ASCII is %s", g_SSM_UPNP_MacAddr));

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    mac_address = mac_address;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Set the property of the device with a given value
    These properties will be put in the device description.
    These properties needs to be UTF-8 compliant.
    @param[in] property Property type
    @param[in] value Property value
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post Property value set
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType property, SYSTEMSTRING_Handle string_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetDeviceProperty");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if( (property <= SSM_UPNP_DevicePropertyType_Undef ) || (property >= SSM_UPNP_DevicePropertyType_LastValue) )
        {
            SSM_UPNP_DBG_WARN(("Property type %d, invalid", property));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            uint8_t * buffer = g_UPnP_Device_Property_Strings[property];
            uint32_t bufferLength = g_UPnP_Device_Property_StringsLen[property];
            uint32_t actualLength = 0U;

            /* retrieval of content of system string does not check on UTF-8 compliance */
            if (SYSTEMSTRING_GetBytes(string_handle,
                                      SYSTEMSTRING_ENCODING_UNCHANGED,
                                      bufferLength - 1U,  /* -1U to allow room for string termination in the buffer */
                                      &actualLength,
                                      buffer) != SYSTEMSTRING_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Property type %d, SYSTEMSTRING_GetBytes failed ",property));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                buffer[actualLength] = 0U;  /* Terminate the string */
                
                /* check if the accepted string is UTF8 compliant*/
                if(SSM_UPNP_IsValidUTF8String((const char*)buffer) == false)
                {
                    SSM_UPNP_DBG_WARN(("Property type %d, Value %s, Value not compliant",property,buffer));
                    buffer[0U] = 0U;   /* reset the property, so that it will not be framed in the device description */
                    status = SSM_UPNP_STATUS_ERROR;
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Property type %d, Value %s, is set", property, buffer));
                    status = SSM_UPNP_STATUS_OK;
                }
            }
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Set properties for a device.
    This should be done for properties which will be directly set to UPNP stack.
    These properties should be set before calling SSM_UPNP_Start().
    @param[in] property Property type, valid property types:
         #SSM_UPNP_DevicePropertyType_ClientFilters
         #SSM_UPNP_DevicePropertyType_ServerHeader
    @param[in] num_params Number of string handles
    @param[in] param Array of string handles
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised.
    @post Set property value.
    Reasons for failure:
     -# Invalid parameters
     This is a non-blocking method.
 */
SYSTEM_STATUS SSM_UPNP_SetDeviceMultipleProperty(SSM_UPNP_DevicePropertyType property,
                                               uint16_t num_params,
                                               SYSTEMSTRING_Handle *param )
{
    SSM_UPNP_DeviceEvent_Payload payload;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetDeviceMultipleProperty");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* First, ensure we are stopped */
        payload.post_on_completion = true;
        payload.payload_data.upnp_string_property.property = property;
        payload.payload_data.upnp_string_property.num_params = num_params;
        payload.payload_data.upnp_string_property.param = param;
        status = SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_SET_DEVICE_STRING_PROPERTY);

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Set a property for client interface.
    @param[in] property Property type to set
    @param[in] num_params Number of string handles associated with property
    @param[in] string_handle Array of string handles
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @retval #SSM_UPNP_STATUS_BAD_PARAMETER_WARNING
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetClientStringProperty(SSM_UPNP_ClientPropertyType property,
                                               uint16_t num_params,
                                               SYSTEMSTRING_Handle *param )
{
    SSM_UPNP_ClientEvent_Payload payload;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetClientStringProperty");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* First, ensure we are stopped */
        payload.post_on_completion = true;
        payload.event_data.upnp_string_property.property = property;
        payload.event_data.upnp_string_property.num_params = num_params;
        payload.event_data.upnp_string_property.param = param;
        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_SET_CLIENT_STRING_PROPERTY);

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Set a client language property. This should be done for all the properties of supported client property types before calling #SSM_UPNP_Start.
    @param[in] property Property type to set
        valid property types
             SSM_UPNP_ClientPropertyType_AcceptLanguage
    @param[in] num_params Number of language parameters for property
    @param[in] param Array of parameters

    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @retval #SSM_UPNP_STATUS_BAD_PARAMETER_WARNING
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetClientLangProperty(SSM_UPNP_ClientPropertyType property,
                                             uint16_t num_params,
                                             SYSTEMLANG_ISO639 *param )
{
    SSM_UPNP_ClientEvent_Payload payload;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_SetClientLangProperty");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* First, ensure we are stopped */
        payload.post_on_completion = true;
        payload.event_data.upnp_language_property.property = property;
        payload.event_data.upnp_language_property.num_params = num_params;
        payload.event_data.upnp_language_property.param = param;
        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_SET_CLIENT_LANG_PROPERTY);


        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Start UPNP library
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised and network address has been set
    @post UPNP library is started
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Start(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload client_payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Start");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Check if SSM UPNP has been initialised*/
        if (f_SSM_UPNP_InitCount > 0U)
        {
            /*If so, check whether network IP address is set*/
            if (strcmp(g_SSM_UPNP_hostIP, f_SSM_UPNP_Invalid_IP) != 0 )
            {
                /* The Client Thread will start the device so that the order is assured */
                client_payload.post_on_completion = true;
                status = SSM_UPNP_PostMsgToClientQueue(&client_payload, SSM_UPNP_CLIENT_EVENT_UPNP_START);

                if (status != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to start SSM UPNP interface"));
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_UPNP_NETWORK_UNAVAILABLE_ERROR;
                SSM_UPNP_DBG_ERROR(("Network is unavailable"));
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("SSM UPNP is not initialised"));
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Failed to lock mutex"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Stop UPNP library
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPNP library is started
    @post UPNP library is stopped
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Stop(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload client_payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Stop");

    /* The Client Thread will stop the device so that the order is assured */
    client_payload.post_on_completion = false;
    status = SSM_UPNP_PostMsgToClientQueue(&client_payload, SSM_UPNP_CLIENT_EVENT_UPNP_STOP);

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Enable UPNP
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPnP library has been started, all required devices and clients added.
    @post All servers and clients are enabled and functional.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Enable( void )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload client_payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Enable");

    /* The client will call the device to ensure order */
    client_payload.post_on_completion = false;
    status = SSM_UPNP_PostMsgToClientQueue(&client_payload, SSM_UPNP_CLIENT_EVENT_UPNP_ENABLE);

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Disable UPNP
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPNP is enabled
    @post UPNP is disabled
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Disable( void )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload client_payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Disable");

    /* The Client Thread will start the device so that the order is assured */
    client_payload.post_on_completion = false;
    status = SSM_UPNP_PostMsgToClientQueue(&client_payload, SSM_UPNP_CLIENT_EVENT_UPNP_DISABLE);

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Advertise UPNP
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPnP library has been started, all required devices and clients added.
    @post All servers and clients are enabled and functional.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Advertise( void )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload client_payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Advertise");

    /* The client will call the device to advertise */
    client_payload.post_on_completion = false;
    status = SSM_UPNP_PostMsgToClientQueue(&client_payload, SSM_UPNP_CLIENT_EVENT_UPNP_ADVERTISE);

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/** @brief Initialise diagnostics for the ssm server
  */
SYSTEM_STATUS SSM_UPNP_DiagInit(void)
{
    SYSTEM_STATUS           status = SSM_UPNP_STATUS_OK;
    DIAG_LOG_uiSegmentId_t  ssm_Upnp_DiagSegId = 0U;
    DIAG_LOG_uiSegmentId_t  ssm_Upnp_ExtraDiagSegId = 0U;

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        status = SSM_UPNP_STATUS_FATAL_INIT_FAILURE;
    }
    else
    {
        status = DIAG_LOG_RegisterTraceSegment(SSM_UPNP_DIAG_NAME,
                                               (uint32_t)strlen(SSM_UPNP_DIAG_NAME),
                                               NULL,
                                               &ssm_Upnp_DiagSegId);

        if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
           (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
           (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
           (status == DIAG_LOG_STATUS_SUCCESS))
        {
            SSM_UPNP_SetUpnpDiagSegId(ssm_Upnp_DiagSegId);

            status = DIAG_LOG_RegisterTraceSegment(SSM_UPNP_EXTRA_DIAG_NAME,
                                                   (uint32_t)strlen(SSM_UPNP_EXTRA_DIAG_NAME),
                                                   NULL,
                                                   &ssm_Upnp_ExtraDiagSegId);

            if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
               (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
               (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
               (status == DIAG_LOG_STATUS_SUCCESS))
            {
                SSM_UPNP_SetUpnpDiagExtraSegId(ssm_Upnp_ExtraDiagSegId);
                status = SSM_UPNP_STATUS_OK;
            }
            else
            {
                status = SSM_UPNP_STATUS_FATAL_INIT_FAILURE;
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_FATAL_INIT_FAILURE;
        }
    }
    return status;
}

/**@brief Registers a listener for UPnP Start / Stop events
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @param[in] callback Pointer to function called when UPnP is started / stopped.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post UPnP Start / Stop Listener registered.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_RegisterUPnPListener(
                                                    SSM_UPNP_ListenerHdl *listener_handle,
                                                    SSM_UPNP_StartStopCallback_t callback )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RegisterUPnPListener");

    if ((callback == NULL) || (listener_handle == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        payload.post_on_completion = true;

        payload.event_data.listener_add.callback_tag.callback = callback;
        payload.event_data.listener_add.listener_handle = listener_handle;
        payload.event_data.listener_add.listener_ex = false;
        payload.event_data.listener_add.upnp_status = (SSM_UPNP_STATUS)SSM_UPNP_STATUS_STARTED;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_ADD);

        if (status != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to register UPnP listener"));
        }
        else
        {
            payload.post_on_completion = false;
            payload.event_data.listener_update.listener_handle = *listener_handle;
            payload.event_data.listener_update.upnp_status = g_SSM_UPNP_Status;
            status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_UPDATE);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Registers a listener for UPnP status events
   @param[in] upnp_status Client registers interested UPnP status event
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @param[in] callback Pointer to function called when UPnP status changed, registered with SSM_UPNP_RegisterUPnPListenerEx.
   @param[in] user_tag User data to be returned back with listener callback
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post UPnP Status Listener registered.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS upnp_status,
                                                      SSM_UPNP_ListenerHdl *listener_handle,
                                                      SSM_UPNP_StatusCallback_t callback,
                                                      SSM_UPNP_UserTag user_tag)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RegisterUPnPListenerEx");

    if ((callback == NULL) || (listener_handle == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        payload.post_on_completion = true;

        payload.event_data.listener_add.callback_tag.callback_ex = callback;
        payload.event_data.listener_add.user_tag = user_tag;
        payload.event_data.listener_add.listener_handle = listener_handle;
        payload.event_data.listener_add.listener_ex = true;
        payload.event_data.listener_add.upnp_status = upnp_status;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_ADD);

        if (status != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to register UPnP listener"));
        }
        else
        {
            payload.post_on_completion = false;
            payload.event_data.listener_update.listener_handle = *listener_handle;
            payload.event_data.listener_update.upnp_status = g_SSM_UPNP_Status;
            status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_UPDATE);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Un-Register a listener for UPnP Start / Stop events
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP interface has been initialised.
   @post UPnP Start / Stop listener un-registered.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_UnRegisterUPnPListener( SSM_UPNP_ListenerHdl listener_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_UnRegisterUPnPListener");

    payload.post_on_completion = true;
    payload.event_data.listener_handle = listener_handle;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_DEL);

    /*Can not find the UPnP listener*/
    if (status != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Invalid listener handle %d", listener_handle));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

 /** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_DOWNLOAD_SystemUtil_FreeStaticP(void *ptr)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_DOWNLOAD_SystemUtil_FreeStaticP");
    SSM_MEMORY_MONITOR(&f_download_count,&f_download_free,gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle,1,&f_download_min)
    return MEMMAN_API_FreeStaticP(gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle, ptr);
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SSM_UPNP_DOWNLOAD_SystemUtil_AllocStaticP(uint32_t size)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_DOWNLOAD_SystemUtil_AllocStaticP");
    SSM_MEMORY_MONITOR(&f_download_count,&f_download_free,gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle,0x10000,&f_download_min)
    return MEMMAN_API_CallocStaticP(gpSSM_UPNP_DOWNLOAD_MemoryPoolHandle, 1U, size);
}

/** @brief This function prints a message.
  * This is a NON-BLOCKING method.
  */
SSM_PRIVATE int SSM_UPNP_DOWNLOAD_SystemUtil_PrintMsg(const char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_DOWNLOAD_SystemUtil_PrintMsg"));
    SSM_UPNP_DBG_INFO(("%s",msg));
    SSM_UPNP_DBG_FN_EXIT(NULL);
    return 0;
}

/** @brief This function prints an error message.
  * This is a NON-BLOCKING method.
  */
SSM_PRIVATE int SSM_UPNP_DOWNLOAD_SystemUtil_PrintError(const char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_DOWNLOAD_SystemUtil_PrintError"));
    SSM_UPNP_DBG_INFO(("%s", msg));
    SSM_UPNP_DBG_FN_EXIT(NULL);
    return 0;
}

 /** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_XML_SystemUtil_FreeStaticP(void *ptr)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_XML_SystemUtil_FreeStaticP");
    SSM_MEMORY_MONITOR(&f_xml_count,&f_xml_free,gpSSM_UPNP_XML_MemoryPoolHandle,1,&f_xml_min)
    return MEMMAN_API_FreeStaticP(gpSSM_UPNP_XML_MemoryPoolHandle, ptr);
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SSM_UPNP_XML_SystemUtil_AllocStaticP(uint32_t size)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_XML_SystemUtil_AllocStaticP");
    SSM_MEMORY_MONITOR(&f_xml_count,&f_xml_free,gpSSM_UPNP_XML_MemoryPoolHandle,0x10000,&f_xml_min)
    return MEMMAN_API_CallocStaticP(gpSSM_UPNP_XML_MemoryPoolHandle, 1U, size);
}

/** @brief This function prints a message.
  * This is a NON-BLOCKING method.
  */
SSM_PRIVATE int SSM_UPNP_XML_SystemUtil_PrintMsg(const char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_XML_SystemUtil_PrintMsg"));

    SSM_UPNP_DBG_INFO(("%s",msg));

    SSM_UPNP_DBG_FN_EXIT(NULL);

    return 0;
}

/** @brief This function prints an error message.
  * This is a NON-BLOCKING method.
  */
SSM_PRIVATE int SSM_UPNP_XML_SystemUtil_PrintError(const char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_XML_SystemUtil_PrintError"));

    SSM_UPNP_DBG_INFO(("%s", msg));

    SSM_UPNP_DBG_FN_EXIT(NULL);

    return 0;
}

/** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_SystemUtil_FreeStaticP(void *ptr)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_SystemUtil_FreeStaticP");
    SSM_MEMORY_MONITOR(&f_main_count,&f_main_free,gpSSM_UPNP_MemoryPoolHandle,1,&f_main_min)
    return MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, ptr);
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SSM_UPNP_SystemUtil_AllocStaticP(uint32_t size)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_SystemUtil_AllocStaticP");
    SSM_MEMORY_MONITOR(&f_main_count,&f_main_free,gpSSM_UPNP_MemoryPoolHandle,0x10000,&f_main_min)
    return MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1, size);
}

/** @brief This function prints a message.
  * This is a NON-BLOCKING method.
  */
SSM_PRIVATE int SSM_UPNP_SystemUtil_PrintMsg(const char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_SystemUtil_PrintMsg"));

    SSM_UPNP_DBG_INFO(("%s",msg));

    SSM_UPNP_DBG_FN_EXIT(NULL);

    return 0;
}

/** @brief This function prints an error message.
  * This is a NON-BLOCKING method.
  */
SSM_PRIVATE int SSM_UPNP_SystemUtil_PrintError(const char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_SystemUtil_PrintError"));

    SSM_UPNP_DBG_INFO(("%s", msg));

    SSM_UPNP_DBG_FN_EXIT(NULL);

    return 0;
}


/**@brief Append new node to the list
   @param[in] list List to be added on
   @param[in] data Node data
*/
SYSTEM_STATUS SSM_UPNP_DlistNodeAppend(SYSTEMUTIL_DLIST_List_t list, void *data)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DlistNodeAppend");

    /*Create new node*/
    if (SYSTEMUTIL_DLIST_NodeCreate(&node,
                                    g_SSM_UPNP_ctx,
                                    data) == SYSTEMUTIL_STATUS_OK)
    {
        /*Append new node*/
        if (SYSTEMUTIL_DLIST_Append(list, node) == SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_OK;
            SSM_UPNP_DBG_INFO(("Successfully appended new node to the list"));
        }
        else
        {
            bool is_full;
            (void)SYSTEMUTIL_DLIST_IsFull(list, &is_full);
            (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
            SSM_UPNP_DBG_ERROR(("Failed to append new node list is %s",(true == is_full) ? "full" : "not full"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Remove an specific node from the list
   @param[in] list List to be removed from
   @param[in] data_node Node to be deleted
*/
SYSTEM_STATUS SSM_UPNP_DestroyListNode(SSM_UPNP_DListNode *list_node_data)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DestroyListNode");


    /* Free node data */
    switch(list_node_data->node_type)
    {
        case SSM_UPNP_ListNodeTypeAction:
            SSM_UPNP_DBG_INFO(("Freeing the action data"));
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, (SSM_UPNP_Service_Action *)list_node_data->node_data);
            break;
        case SSM_UPNP_ListNodeTypeStateVar:
        {
            SSM_UPNP_StateVar_Info *state_var_info = (SSM_UPNP_StateVar_Info *)list_node_data->node_data;

            SSM_UPNP_DBG_INFO(("Freeing the state variable data"));

            /* Free state variable value */
            if (state_var_info->VariableStrVal != NULL)
            {
                if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, state_var_info->VariableStrVal) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error in freeing string memory"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }
            if (state_var_info->state_var_xml != NULL)
            {
                SYSTEMUTIL_XML_Document_free(state_var_info->state_var_xml);
                state_var_info->state_var_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

            }
            if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, state_var_info) != MEMMAN_API_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error occurred while freeing state variable xml document"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        } break;
        case SSM_UPNP_ListNodeTypeService:
        {
            SSM_UPNP_Service *p_service = (SSM_UPNP_Service *)list_node_data->node_data;

            status = SSM_UPNP_DestroyList(p_service->action_list);
            status = SSM_UPNP_DestroyList(p_service->state_var_list);

            if (NULL != p_service->ControlURL)
            {
                if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_service->ControlURL) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error occurred while freeing service ControlURL"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }

            if (NULL != p_service->EventURL)
            {
                if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_service->EventURL) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error occurred while freeing service EventURL"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }

            if (NULL != p_service->subscription)
            {
                if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_service->subscription) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error occurred while freeing service subscription"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }

            if (NULL != p_service->service_description)
            {
                SSM_UPNP_DBG_INFO(("Free service description XML"));
                status = SSM_UPNP_FreeXML(g_SSM_UPNP_xml_info, p_service->service_description);
            }

            if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_service) != MEMMAN_API_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error occurred while freeing service node"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        } break;

        case SSM_UPNP_ListNodeTypeDevice :
        {
            SSM_UPNP_Device *p_device = (SSM_UPNP_Device *)list_node_data->node_data;

            /*Cancel device advertisement alarm*/
            if (p_device->deviceAdv_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                SSM_UPNP_DBG_INFO(("Cancel system alarm for device advertisement message"));
                if (SYSTEMALARM_Cancel(p_device->deviceAdv_alarm_handle) != SYSTEMALARM_STATUS_OK)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Fail to cancel alarm for device advertisement, alarm handle: %d", p_device->deviceAdv_alarm_handle));
                }
            }

            /*Free device description xml*/
            if (p_device->device_description != NULL)
            {
                SSM_UPNP_DBG_INFO(("Free device description XML"));
                (void)SYSTEMUTIL_XML_Document_free(p_device->device_description);
                p_device->device_description = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

            }

            /*Destroy device*/
            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroyList(p_device->service_list)))
            {
                SSM_UPNP_DBG_ERROR(("Error destroying service list"));
                status = SSM_UPNP_STATUS_ERROR;
            }

            if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_device) != MEMMAN_API_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error occurred while freeing device node"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        } break;

        case SSM_UPNP_ListNodeTypeXML :
        {
            SSM_UPNP_ClientXMLInfo * p_xml = (SSM_UPNP_ClientXMLInfo *)list_node_data->node_data;

            (void)SYSTEMUTIL_XML_Document_free(p_xml->xml);

            p_xml->xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

            if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_xml) != MEMMAN_API_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error occurred while freeing xml node"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        } break;

        case SSM_UPNP_ListNodeTypeDeviceProperty:
        {
            SSM_UPNP_Device_Property *property_data = (SSM_UPNP_Device_Property *)list_node_data->node_data;
            SSM_UPNP_DBG_INFO(("Freeing the device property data"));

            /*Free stbCapability data*/
            if (property_data->property == SSM_UPNP_Device_PropertyType_StbCapability)
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Destroy(property_data->data_tag.string_handle)))
                {
                    SSM_UPNP_DBG_ERROR(("Error destroying device property list"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
                else
                {
                    property_data->data_tag.string_handle = SYSTEMSTRING_NULL_HANDLE;

                    if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, property_data) != MEMMAN_API_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Error occurred while freeing property node"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
            }
        } break;

        case SSM_UPNP_ListNodeTypeClientDeviceProperty:
        {
            SSM_UPNP_Client_Device_Property *node_data = (SSM_UPNP_Client_Device_Property *)list_node_data->node_data;
            SSM_UPNP_DBG_INFO(("Freeing device property data on SSM UPNP Client"));
            
            /*Free property data*/
            if (node_data != NULL)
            {
                if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, node_data) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error occurred while freeing property node"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }

        } break;
        default:
            SSM_UPNP_DBG_WARN(("Unknown data type %x", list_node_data->node_type));
            status = SSM_UPNP_STATUS_ERROR;
            break;
    }

    /* Free the node itself */
    if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node_data) != MEMMAN_API_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Error occurred while freeing the list data node"));
        status = SSM_UPNP_STATUS_ERROR;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ActionByName(const void *data, const void *key)
{
    int32_t ret = -1;
    char * data_val = NULL;
    SSM_UPNP_Service_Action *action_data = (SSM_UPNP_Service_Action *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ActionByName");

    data_val = action_data->ActionName;

    if (data_val != NULL)
    {
        if (strcmp(data_val, (char *)key) == 0)
        {
            ret = 0;
            SSM_UPNP_DBG_INFO(("Found %s node in list", data_val));
        }
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_StateVarByName(const void *data, const void *key)
{
    int32_t ret = -1;
    char * data_val = NULL;
    SSM_UPNP_StateVar_Info *state_var_data = (SSM_UPNP_StateVar_Info *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_StateVarByName");

    data_val = state_var_data->VariableName;

    if (data_val != NULL)
    {
        if (strcmp(data_val, (char *)key) == 0)
        {
            ret = 0;
            SSM_UPNP_DBG_INFO(("Found %s node in list", data_val));
        }
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceById(const void *data, const void *key)
{
    int32_t ret = -1;
    char * data_val = NULL;
    SSM_UPNP_Service * service = (SSM_UPNP_Service *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ServiceById");

    data_val = service->ServiceId;

    if (data_val != NULL)
    {
        if (strcmp(data_val, (char *)key) == 0)
        {
            ret = 0;
            SSM_UPNP_DBG_INFO(("Found %s node in list", data_val));
        }
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceByHandle(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_Service * service = (SSM_UPNP_Service *)(((const SSM_UPNP_DListNode *)data)->node_data);
    uint32_t service_handle;

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ServiceByHandle");

    service_handle =  *(uint32_t*)key;

    if (service->service_handle == service_handle )
    {
        ret = 0;
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceByType(const void *data, const void *key)
{
    int32_t ret = -1;
    char * data_val = NULL;
    SSM_UPNP_Service * service = (SSM_UPNP_Service *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ServiceByType");

    data_val = service->ServiceType;

    if (data_val != NULL)
    {
        if (strcmp(data_val, (char *)key) == 0)
        {
            ret = 0;
            SSM_UPNP_DBG_INFO(("Found %s node in list", data_val));
        }
    }
    return ret;
}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceByTypeandID(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_Service * service = (SSM_UPNP_Service *)(((const SSM_UPNP_DListNode *)data)->node_data);
    SSM_UPNP_ServiceKey * servicekey = (SSM_UPNP_ServiceKey *)key;

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ServiceByType");

    if( (service->ServiceType != NULL) && (service->ServiceId) )
    {
        if (strcmp(service->ServiceType, servicekey->ServiceType) == 0)
        {
            if (strcmp(service->ServiceId, servicekey->ServiceId) == 0)
            {
                ret = 0;
                SSM_UPNP_DBG_INFO(("Found service type %s id %s in list", service->ServiceType,service->ServiceId));
            }
        }
    }
    return ret;
}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceBySubscriptionAlarm(const void *data, const void *key)
{
    int32_t ret = -1;
    SYSTEMALARM_ALARM_HANDLE handle = SYSTEMALARM_HANDLE_ILLEGAL;
    SSM_UPNP_Service * service = (SSM_UPNP_Service *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ServiceBySubscriptionAlarm");

    if (service->subscription != NULL)
    {
        handle = service->subscription->alarm_handle;
    }

    if (handle == (SYSTEMALARM_ALARM_HANDLE)SSM_UPNP_PTR_TO_INT((void*)key))
    {
        ret = 0;
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceBySubscriptionSID(const void *data, const void *key)
{
    int32_t ret = -1;
    char * data_val = NULL;
    SSM_UPNP_Service * service = (SSM_UPNP_Service *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_ServiceBySubscriptionSID");

    if (service->subscription != NULL)
    {
        data_val = service->subscription->SID;
    }

    if (data_val != NULL)
    {
        if (strcmp(data_val, (char *)key) == 0)
        {
            ret = 0;
            SSM_UPNP_DBG_INFO(("Found %s node in list", data_val));
        }
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByServiceHandle(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_Device * p_device = (SSM_UPNP_Device *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_DeviceByServiceHandle");

    if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != SYSTEMUTIL_DLIST_Find(p_device->service_list, key, SSM_UPNP_FindListNode_ServiceByHandle))
    {
        ret = 0;
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByHandle(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_Device * device = (SSM_UPNP_Device *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_DeviceByHandle");


    if (device->device_handle == (SSM_UPNP_DeviceHdl)SSM_UPNP_PTR_TO_INT((void*)key))
    {
        ret = 0;
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByUDN(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_Device * device = (SSM_UPNP_Device *)(((const SSM_UPNP_DListNode *)data)->node_data);

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_DeviceByUDN");

    if (strcmp(device->UDN, (char *)key) == 0)
    {
        ret = 0;
        SSM_UPNP_DBG_INFO(("Found %s node in list", device->UDN));
    }

    return ret;

}

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByDiscoveryMsg(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_Device * device = (SSM_UPNP_Device *)(((const SSM_UPNP_DListNode *)data)->node_data);
    SSM_UPNP_Client_Discovery *discovery_msg = (SSM_UPNP_Client_Discovery *) key;

    DIAG_DECLARE_FUNCTION("SSM_UPNP_FindListNode_DeviceByDiscoveryMsg");

    if (strcmp(device->UDN, discovery_msg->DeviceId) == 0)
    {
        if (strcmp(device->device_type, discovery_msg->DeviceType) == 0)
        {
            ret = 0;
            SSM_UPNP_DBG_INFO(("Found %s node (%s type) in list", device->UDN,device->device_type));
        }
    }
    return ret;
}

SYSTEM_STATUS SSM_UPNP_CreateListNode(uint32_t node_size, SSM_UPNP_ListNodeType node_type, SSM_UPNP_DListNode ** p_node)
{
    void * p_data = NULL;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_CreateListNode");

    *p_node = NULL;
    /* Create the node associated with data */
    p_data = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1, node_size);
    if(p_data == NULL)
    {
        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for state variable data"));
    }
    else
    {
        *p_node = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1, sizeof(SSM_UPNP_DListNode));

        if(*p_node == NULL)
        {
            SSM_UPNP_DBG_ERROR(("Failed to allocate memory for list node"));
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
            /* Now form the dlist node */
            (*p_node)->node_data = p_data;
            (*p_node)->node_type = node_type;

            if (SSM_UPNP_ListNodeTypeService == node_type)
            {
                SSM_UPNP_Service * p_service = (SSM_UPNP_Service *) p_data;
                /*Initialise stuff here */
                p_service->action_list = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                p_service->state_var_list = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                p_service->ControlURL = NULL;
                p_service->EventURL = NULL;
                p_service->service_description = NULL;
                p_service->subscription = NULL;
                p_service->subscription_count = 0U;
                p_service->service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
            }
            else if (SSM_UPNP_ListNodeTypeDevice == node_type)
            {
                SSM_UPNP_Device * p_device = (SSM_UPNP_Device *) p_data;

                p_device->deviceAdv_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                p_device->service_count = 0U;
                p_device->device_description = NULL;
            }
            else
            { /* no else */
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (NULL != p_data)
        {
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_data);
        }
        if (NULL != *p_node)
        {
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, *p_node);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS SSM_UPNP_CreateSemControlledMemory(MEMMAN_API_MemoryPoolHandle *pool,
                                                 uint32_t size,
                                                 uint32_t num,
                                                 SSM_UPNP_SemControlledMem * p_mem)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_CreateSemControlledMemory");

    if (NULL == (p_mem->memory = (uint8_t *)MEMMAN_API_CallocStaticP(pool, num, size)))
    {
        SSM_UPNP_DBG_ERROR(("Failed to allocate memory"));
    }
    else if (NULL == (p_mem->unit_used = (bool *)MEMMAN_API_CallocStaticP(pool, num, sizeof(bool))))
    {
        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for unit_used"));
    }
    else if(-1 == sem_init(&p_mem->access_sem, 0, (unsigned)num))
    {
        SSM_UPNP_DBG_ERROR(("Counting Semaphore creation failed"));
    }
    else if(-1 == sem_init(&p_mem->access_struct_sem, 0, 1U))
    {
        SSM_UPNP_DBG_ERROR(("Struct access Semaphore creation failed"));
    }
    else
    {
        p_mem->unit_size = size;
        p_mem->num_units = num;
        p_mem->is_disable_in_progress = false;
        for (i = 0U; i < p_mem->num_units; i++)
        {
            p_mem->unit_used[i] = false;
        }

        status = SSM_UPNP_STATUS_OK;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}
/** @endcond */

SYSTEM_STATUS SSM_UPNP_DestroySemControlledMemory(MEMMAN_API_MemoryPoolHandle *pool, SSM_UPNP_SemControlledMem * p_mem)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DestroySemControlledMemory");

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(pool, p_mem->memory)))
    {
        SSM_UPNP_DBG_ERROR(("Failed to free memory"));
        status = SSM_UPNP_STATUS_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(pool, p_mem->unit_used)))
    {
        SSM_UPNP_DBG_ERROR(("Failed to free memory for unit_used"));
        status = SSM_UPNP_STATUS_ERROR;
    }

    if(-1 == sem_destroy(&p_mem->access_sem))
    {
        SSM_UPNP_DBG_FATAL(("Counting Semaphore destruction failed"));
        status = SSM_UPNP_STATUS_ERROR;
    }
    if(-1 == sem_destroy(&p_mem->access_struct_sem))
     {
         SSM_UPNP_DBG_FATAL(("Struct access Semaphore destruction failed"));
         status = SSM_UPNP_STATUS_ERROR;
     }

    p_mem->memory = NULL;
    p_mem->unit_used = NULL;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Allocate memory only if semaphore wait is successful, thus limiting
 * number of Device messages to MAX_CONCURRENT_CLIENT_MSG */
void* SSM_UPNP_GetSemControlledMem (SSM_UPNP_SemControlledMem * p_mem)
{
    void *item = NULL;
    uint32_t i;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_GetSemControlledMem");

    if (NULL != p_mem->memory)
    {
        /* Limit the allocation to sizeof (SSM_UPNP_ClientEventData) * MAX_CONCURRENT_CLIENT_MSG */
        if(sem_wait(&p_mem->access_sem) == -1)
        {
            SSM_UPNP_DBG_ERROR(("Couldn't get counting memory semaphore. errno %d", SSM_UPNP_GETERRNO() ));
        }
        else
        {
            if(sem_wait(&p_mem->access_struct_sem) == -1)
            {
                 SSM_UPNP_DBG_ERROR(("Couldn't get struct access memory semaphore. errno %d", SSM_UPNP_GETERRNO() ));
            }
            else
            {
                for( i = 0U; i < p_mem->num_units; i++)
                {
                    if (true != p_mem->unit_used[i])
                    {
                        p_mem->unit_used[i] = true;
                        item = &p_mem->memory[i*p_mem->unit_size];
                        break;
                    }
                }
            }
            (void)sem_post(&p_mem->access_struct_sem);

            if (NULL == item)
            {
                SSM_UPNP_DBG_ERROR(("Couldn't allocate memory"));
            }
        }
    }

    return item;
}

/**@brief Free and post semaphore */
SYSTEM_STATUS SSM_UPNP_FreeSemControlledMem (SSM_UPNP_SemControlledMem * p_mem, void *item)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint8_t *mem = (uint8_t *) item;
    uint32_t i;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_FreeSemControlledMem");

    if (NULL != item)
    {
        if(sem_wait(&p_mem->access_struct_sem) == -1)
        {
             SSM_UPNP_DBG_ERROR(("Couldn't get struct access memory semaphore. errno %d", SSM_UPNP_GETERRNO() ));
        }
        else
        {
            for (i=0U; i<p_mem->num_units; i++)
            {
                if (mem == &p_mem->memory[i*p_mem->unit_size])
                {
                    p_mem->unit_used[i] = false;
                    break;
                }
            }
         }
         /* unlock struct manipulation */
        (void)sem_post(&p_mem->access_struct_sem);
        /* unlock the memory unit */
        (void)sem_post(&p_mem->access_sem);
    }

    return status;
}

/* Functions to get/check init state
   Access must be protected using g_SSM_UPNP_mutex

 */
bool SSM_UPNP_STATE_get_state(uint32_t const * state,  const uint32_t flag_to_check)
{
    bool ret = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_STATE_get_state");

    if (((*state) & flag_to_check) != 0U)
    {
        ret = true;
    }
    SSM_UPNP_DBG_FN_EXIT(ret);
    return ret;
}
void SSM_UPNP_STATE_set_state(uint32_t * state,  const uint32_t flag_to_check)
{
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_STATE_set_state");

    (*state) |= flag_to_check;
    SSM_UPNP_DBG_INFO(("New state 0x%x", (*state)));
    SSM_UPNP_DBG_FN_EXIT(true);
}
void SSM_UPNP_STATE_clear_state(uint32_t * state,  const uint32_t flag_to_check)
{
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_STATE_clear_state");

    (*state) &= ~flag_to_check;

    SSM_UPNP_DBG_INFO(("New state 0x%x", (*state)));
    SSM_UPNP_DBG_FN_EXIT(true);
}

SYSTEM_EXCEPTION_Type SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(int upnp_error)
{
    SYSTEM_EXCEPTION_Type exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    switch(upnp_error)
    {
    case UPNP_E_SUCCESS:
        exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
        break;
    case UPNP_E_INVALID_DESC:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DESC;
        break;
    case UPNP_E_INVALID_URL:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_URL;
        break;
    case UPNP_E_INVALID_SID:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SID;
        break;
    case UPNP_E_INVALID_DEVICE:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DEVICE;
        break;
    case UPNP_E_INVALID_SERVICE:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SERVICE;
        break;
    case UPNP_E_BAD_RESPONSE:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_BAD_RESPONSE;
        break;
    case UPNP_E_BAD_HTTPMSG:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_BAD_HTTPMSG;
        break;
    case UPNP_E_INVALID_INTERFACE:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INTERFACE;
        break;
    case UPNP_E_NETWORK_ERROR:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_NETWORK_ERROR;
        break;
    case UPNP_E_TIMEDOUT:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT;
        break;
    case UPNP_E_CANCELED:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_CANCELED;
        break;
    case UPNP_E_EVENT_PROTOCOL:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_EVENT_PROTOCOL;
        break;
    case UPNP_E_SUBSCRIBE_UNACCEPTED:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_SUBSCRIBE_UNACCEPTED;
        break;
    case UPNP_E_UNSUBSCRIBE_UNACCEPTED:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_UNSUBSCRIBE_UNACCEPTED;
        break;
    case UPNP_E_NOTIFY_UNACCEPTED:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_NOTIFY_UNACCEPTED;
        break;
    case UPNP_SOAP_E_INVALID_ACTION:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_401_INVALID_ACTION;
        break;
    case UPNP_SOAP_E_INVALID_ARGS:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_402_INVALID_ARGS;
        break;
    case UPNP_SOAP_E_OUT_OF_SYNC:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_403_OUT_OF_SYNC;
        break;
    case UPNP_SOAP_E_INVALID_VAR:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_404_INVALID_VAR;
        break;
    case UPNP_SOAP_E_ACTION_FAILED:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_501_ACTION_FAILED;
        break;
    default:
        exception = SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR;
        break;
    }
    return exception;
}


/**@brief Checks if the UDN is a local UDN running on the box (including checking of the GW or IPClient side)
   Note: the implementation of this function is the counter part of SSM_UPNP_PRIV_CreateUDN() in ssm_upnp_device.
   @param[in] UUID the UDN to check
   @retval false UDN is not of a device running on (this) side of the box
   @retval true UDN  is running on (this) side of the box
*/
bool SSM_UPNP_PRIV_IsLocalDevice(const char* UUID)
{
    bool retval = false;
    char profileC[3];
    char profile;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_PRIV_IsLocalDevice");

    profile = SSM_UPNP_PRIV_GetNDSProfile();
    snprintf(profileC,3,"%02X",profile);
    profileC[2] = '\0';

    /* check that the GW or IPClient identification is correct */
    /* 6th char (in octet) is the identification  ==> e.g. 16 & 17 byte in the UUID string */
    /* example of an UUID where BB is the GW or IPClient identification */
    /* uuid:A0A1A2A3-A4BB-C1C2-C3C4-MMMMMMMMMMM */
    if (strlen(UUID) > 17)
    {
        SSM_UPNP_DBG_INFO(("Checking UUID ='%s' profileC %s", UUID, profileC));
                
        if ((UUID[16] == profileC[0]) && (UUID[17] == profileC[1]))
        {
             /* check if the UUID contains the mac address as string */
            if(strstr(UUID, g_SSM_UPNP_MacAddr) != NULL)
            {
                SSM_UPNP_DBG_INFO(("Checking UUID ='%s' == local UUID", UUID));
                retval = true;
            }
        }
    }
    return retval;
}

void SSM_UPNP_PRIV_UpdateDisableInProgress(SSM_UPNP_SemControlledMem *p_mem, bool disable_progress)
{
    DIAG_DECLARE_FUNCTION("SSM_UPNP_PRIV_UpdateDisableInProgress");

    if(sem_wait(&p_mem->access_struct_sem) == -1)
    {
         SSM_UPNP_DBG_ERROR(("Couldn't get struct access memory semaphore. errno %d", SSM_UPNP_GETERRNO()));
    }
    else
    {
        p_mem->is_disable_in_progress = disable_progress;
        (void)sem_post(&p_mem->access_struct_sem);
    }
    SSM_UPNP_DBG_INFO(("disable_progress[%u] updated", disable_progress));
}

bool SSM_UPNP_PRIV_IsDisableInProgress(SSM_UPNP_SemControlledMem *p_mem)
{
    bool disable_progress = false;

    DIAG_DECLARE_FUNCTION("SSM_UPNP_PRIV_IsDisableInProgress");

    if(sem_wait(&p_mem->access_struct_sem) == -1)
    {
         SSM_UPNP_DBG_ERROR(("Couldn't get struct access memory semaphore. errno %d", SSM_UPNP_GETERRNO()));
    }
    else
    {
        if (true == p_mem->is_disable_in_progress)
        {
            disable_progress = true;
        }
        (void)sem_post(&p_mem->access_struct_sem);
    }
    SSM_UPNP_DBG_INFO(("disable_progress[%u]", disable_progress));
    return disable_progress;
}

