#ifndef _CMDC_HEP_INTERNAL_H_
#define _CMDC_HEP_INTERNAL_H_

#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_handle.h"
#include "memman_api.h"


/* ITC event tags */
#define CMDC_HEP_ITC_HTTP_WRITE_CB                  1U

#define CMDC_HEP_ITC_HTTP_ASYNC_NOTIFICATION_CB     2U

#define CMDC_HEP_ITC_DESTROY_REQUEST_EVENT          3U

#define CMDC_HEP_MAX_SYSLOC_STRING_SIZE         128U
#define CMDC_HEP_NUM_OF_SECURITY_SCHEME        (((size_t)CMDC_HEP_SECURITY_SCHEME_LAST - (size_t)1))
#define CMDC_HEP_PURCHASE_ID_MAX_SIZE        12


#define CMDC_HEP_FreeServerLocation()       do {if (CMDC_HEP_API_GET_SERVER_LOC()){\
                                               CMDC_HEP_FREE(CMDC_HEP_API_GET_SERVER_LOC()); \
                                               CMDC_HEP_API_SET_SERVER_LOC(NULL);}} while(0)

#define CMDC_HEP_FreeHouseHoldId()          do {if (CMDC_HEP_API_GET_HOUSEHOLD_ID()){\
                                               CMDC_HEP_FREE(CMDC_HEP_API_GET_HOUSEHOLD_ID());\
                                               CMDC_HEP_API_SET_HOUSEHOLD_ID(NULL);}} while(0)

#define CMDC_HEP_FreeDeviceId()             do {if (CMDC_HEP_API_GET_DEVICE_ID()){\
                                               CMDC_HEP_FREE(CMDC_HEP_API_GET_DEVICE_ID());\
                                               CMDC_HEP_API_SET_DEVICE_ID(NULL);}} while(0)

#define CMDC_HEP_FreeDeviceIdType()          do {if (CMDC_HEP_API_GET_DEVICE_ID_TYPE()){\
                                               CMDC_HEP_FREE(CMDC_HEP_API_GET_DEVICE_ID_TYPE());\
                                               CMDC_HEP_API_SET_DEVICE_ID_TYPE(NULL);}} while(0)

#define CMDC_HEP_IsInitialized()            ((CMDC_HEP_API_GET_INIT_COUNTER() > 0U) ? true : false)

#define CMDC_HEP_IsDeviceInfoSet()          (((NULL == CMDC_HEP_API_GET_HOUSEHOLD_ID()) && \
                                               (NULL == CMDC_HEP_API_GET_DEVICE_ID())) ? false : true)
typedef enum
{
    CMDC_HEP_INIT_FAILURE_UNDEF,
    CMDC_HEP_DIAG_REGISTER_FAILURE,
    CMDC_HEP_MEMMAN_INIT_FAILURE,
    CMDC_HEP_SYSTEMSTRING_INIT_FAILURE,
    CMDC_HEP_SYSTEMLOCATOR_INIT_FAILURE,
    CMDC_HEP_MEMORYPOOL_INIT_FAILURE,
    CMDC_HEP_DATASTRUCTURE_INIT_FAILURE,
    CMDC_HEP_COMMUNICATION_INIT_FAILURE,
    CMDC_HEP_INIT_FAILURE_LAST
}CMDC_HEP_INIT_Failures_t;

typedef enum
{
    CMDC_HEP_SECURITY_SCHEME_UNDEF,
    CMDC_HEP_SECURITY_SCHEME_DRM,
    CMDC_HEP_SECURITY_SCHEME_LAST
} cmdc_hep_security_scheme_t;

typedef struct
{
    uint8_t                     *securitySchemeString;
    cmdc_hep_security_scheme_t  securityScheme;
} securitySchemeStruct;

/*!
 * @brief
 CMDC_HEP Context structure
 */
typedef struct
{
    SYSTEMUTIL_THR_Mutex_t       initMutex;         /*!< @brief Mutex - To synchronize the calls */
    DIAG_LOG_uiSegmentId_t       diagSegId;         /*!< @brief Diag segment for CMDC_HEP */
    uint32_t                     InitCounter;       /*!< @brief Init Counter */
    uint8_t                      *household_id;     /*!< @brief House Hold Id */
    uint8_t                      *device_id;        /*!< @brief Device Id */
    MEMMAN_API_MemoryPoolHandle  *memPoolHandle;    /*!< @brief Hep memory pool handle */
    SYSTEMUTIL_CTX_Context       sysUtilCtx;        /*!< @brief Hep sys util context handle */
    uint8_t                      *serverLocation;   /*!< @brief Hep Server Location */
    cmdc_hep_security_scheme_t   securityScheme;    /*!< @brief Hep Security Scheme */
    securitySchemeStruct         securitySchemeTable[CMDC_HEP_NUM_OF_SECURITY_SCHEME]; /*!< @brief Hep Security Scheme Table */
    uint8_t                      *deviceIdType;     /*!< @brief device id type */
}CMDC_HEP_API_Context_t;

typedef union
{
    uint32_t                        int_mem;
    void                            *ptr_mem;
}CMDC_HEP_PTR_TO_INT_CONVESION_STRUCT;

extern CMDC_HEP_API_Context_t g_hepContext;

#define CMDC_HEP_FN_ENTRY(msg)  DIAG_DECLARE_FUNCTION(msg); \
                                DIAG_LOG_FN_ENTRY(CMDC_HEP_API_GET_DIAG_SEG_ID())
#define CMDC_HEP_FN_EXIT(msg)   DIAG_LOG_FN_EXIT(CMDC_HEP_API_GET_DIAG_SEG_ID(), (msg))
#define CMDC_HEP_FN_EXITB(msg)  DIAG_LOG_FN_EXIT(CMDC_HEP_API_GET_DIAG_SEG_ID(), ((CMDC_HEP_API_BOOLEAN_TRUE == (msg))?1U:0U))

#define CMDC_HEP_LOG_ERROR(msg) do { DIAG_LOG_ERROR(g_hepContext.diagSegId, msg) ;}while(0)
#define CMDC_HEP_LOG_FATAL(msg) do { DIAG_LOG_FATAL(g_hepContext.diagSegId,msg) ;}while(0)
#define CMDC_HEP_LOG_INFO(msg)  do { DIAG_LOG_INFO(g_hepContext.diagSegId, msg) ;}while(0)
#define CMDC_HEP_LOG_WARN(msg)  do { DIAG_LOG_WARN(g_hepContext.diagSegId, msg) ;}while(0)
#define CMDC_HEP_LOG_MIL(msg)   do { DIAG_LOG_MIL(g_hepContext.diagSegId, msg) ;}while(0)



/*enable this to print all allocs and frees */
/*#define CMDC_HEP_MEM_DBG*/

#ifdef CMDC_HEP_MEM_DBG/*Enable this macro for memory leak debugging */

void * myHepRealloc(char *ptr, uint32_t newsize, char *funcName, int lnNum );
void * myHepMalloc(uint32_t size, char *funcName, int lnNum );
void myHepFree(char *ptr, char *funcName, int lnNum );

#define CMDC_HEP_MALLOC(size)           myHepMalloc(size, __FUNCTION__, __LINE__)
#define CMDC_HEP_FREE(ptr)              myHepFree(ptr, __FUNCTION__,__LINE__)
#define CMDC_HEP_REALLOC(ptr, newsize)  myHepRealloc(ptr, newsize, __FUNCTION__, __LINE__)

#else

/* Memory defines. */
#define CMDC_HEP_MALLOC(size)           MEMMAN_API_AllocStaticP(CMDC_HEP_API_GET_MEM_POOL_HNDL(), (uint32_t)(size))
#define CMDC_HEP_FREE(ptr)              (void)MEMMAN_API_FreeStaticP(CMDC_HEP_API_GET_MEM_POOL_HNDL(), (ptr))
#define CMDC_HEP_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(CMDC_HEP_API_GET_MEM_POOL_HNDL(), (ptr), (newsize))



#endif

/* To get the values */
#define CMDC_HEP_API_GET_INIT_MUTEX()               (g_hepContext.initMutex)
#define CMDC_HEP_API_GET_DIAG_SEG_ID()              (g_hepContext.diagSegId)
#define CMDC_HEP_API_GET_INIT_COUNTER()             (g_hepContext.InitCounter)
#define CMDC_HEP_API_GET_HOUSEHOLD_ID()             (g_hepContext.household_id)
#define CMDC_HEP_API_GET_DEVICE_ID()                (g_hepContext.device_id)
#define CMDC_HEP_API_GET_MEM_POOL_HNDL()            (g_hepContext.memPoolHandle)
#define CMDC_HEP_API_GET_SYS_UTIL_CNTX()            (g_hepContext.sysUtilCtx)
#define CMDC_HEP_API_GET_SERVER_LOC()               (g_hepContext.serverLocation)
#define CMDC_HEP_API_GET_SECURITY_SCHEME()          (g_hepContext.securityScheme)
#define CMDC_HEP_API_GET_SECURITY_SCHEME_TABLE()    (g_hepContext.securitySchemeTable)
#define CMDC_HEP_API_GET_DEVICE_ID_TYPE()           (g_hepContext.deviceIdType)

#define CMDC_HEP_API_INCREMENT_INIT_COUNTER()         (CMDC_HEP_API_GET_INIT_COUNTER() = CMDC_HEP_API_GET_INIT_COUNTER() + 1U)
#define CMDC_HEP_API_DECREMENT_INIT_COUNTER()         (CMDC_HEP_API_GET_INIT_COUNTER() = CMDC_HEP_API_GET_INIT_COUNTER() - 1U)

/* To set the values */
#define CMDC_HEP_API_SET_SERVER_LOC(__VAL__)        (g_hepContext.serverLocation = (__VAL__))
#define CMDC_HEP_API_SET_HOUSEHOLD_ID(__VAL__)      (g_hepContext.household_id = (__VAL__))
#define CMDC_HEP_API_SET_DEVICE_ID(__VAL__)         (g_hepContext.device_id = (__VAL__))
#define CMDC_HEP_API_SET_SECURITY_SCHEME(__VAL__)   (g_hepContext.securityScheme = (__VAL__))
#define CMDC_HEP_API_SET_DEVICE_ID_TYPE(__VAL__)    (g_hepContext.deviceIdType = (__VAL__))

/*!< @brief Property Storage Types */
typedef uint32_t Cmdc_Hep_Param_Datatype_t;

#define CMDC_HEP_PARAM_DATATYPE_UNDEFINED       (0U)
#define CMDC_HEP_PARAM_DATATYPE_BOOL            (1U)
#define CMDC_HEP_PARAM_DATATYPE_INT             (2U)
#define CMDC_HEP_PARAM_DATATYPE_OBJECT          (3U)
#define CMDC_HEP_PARAM_DATATYPE_SYSTEMSTRING    (4U)
#define CMDC_HEP_PARAM_DATATYPE_SYSTEMLOCATOR   (5U)
#define CMDC_HEP_PARAM_DATATYPE_SYSTEMLANG      (7U)
#define CMDC_HEP_PARAM_DATATYPE_SYSTEMTIME      (8U)
#define CMDC_HEP_PARAM_DATATYPE_INT64           (9U)
#define CMDC_HEP_PARAM_DATATYPE_NO_VALUE        (10U)
#define CMDC_HEP_PARAM_DATATYPE_MULTIPLE        (11U)
#define CMDC_HEP_PARAM_DATATYPE_LAST            (12U)

SYSTEM_STATUS CMDC_HEP_HandleInit(void);
SYSTEM_STATUS CMDC_HEP_HandleTerm(void);
SYSTEM_STATUS CMDC_HEP_ListCreate(SYSTEMUTIL_DLIST_List_t *listHdl, SYSTEMUTIL_DLIST_Count_t listSize);
SYSTEM_STATUS CMDC_HEP_ListDestroy(SYSTEMUTIL_DLIST_List_t listHdl);
SYSTEM_STATUS CMDC_HEP_HandleCreate(void *object, SYSTEMUTIL_HDL_Handle_t *handle);
SYSTEM_STATUS CMDC_HEP_HandleDestroy(SYSTEMUTIL_HDL_Handle_t handle);

SYSTEM_STATUS CMDC_HEP_MemoryPoolInit(void);
SYSTEM_STATUS CMDC_HEP_MemoryPoolDestroy(void);

SYSTEM_STATUS CMDC_HEP_DataStrucInit(void);
SYSTEM_STATUS CMDC_HEP_DataStrucTerm(void);

SYSTEM_STATUS CMDC_HEP_HandleInitFailure(CMDC_HEP_INIT_Failures_t initFailure);
SYSTEM_STATUS CMDC_HEP_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string);
SYSTEM_STATUS CMDC_HEP_Update_Security_Scheme_And_Server_Location(cmdc_hep_security_scheme_t sec_scheme,const uint8_t *string);
cmdc_hep_security_scheme_t CMDC_HEP_Get_Security_Scheme(const uint8_t *server_string);
SYSTEM_STATUS CMDC_HEP_GetSysLocString(SYSTEMLOCATOR_Handle sysLocHandle,
                                  SYSTEMLOCATOR_Propid property_id,
                                  uint8_t *string,
                                  uint32_t strSize);

void CMDC_HEP_Reset_Security_Scheme(void);

SYSTEM_STATUS CMDC_HEP_PostEventToRespThread(uint32_t event, void * payload, uint16_t payload_size);

SYSTEM_STATUS CMDC_HEP_Init(void);

SYSTEM_STATUS CMDC_HEP_GetStringFromDeviceIdType(uint32_t deviceIdType, uint8_t **string);

uint32_t      CMDC_HEP_PtrToInt(void *inPtr);
void          *CMDC_HEP_IntToPtr(uint32_t inUInt);


#endif

