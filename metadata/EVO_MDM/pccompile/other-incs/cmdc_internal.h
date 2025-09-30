#ifndef _CMDC_INTERNAL_H_
#define _CMDC_INTERNAL_H_

#include "systemstring.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_handle.h"
#include "memman_api.h"



#define CMDC_FN_ENTRY(msg)  DIAG_DECLARE_FUNCTION(msg); \
                            DIAG_LOG_FN_ENTRY(cmdcDiagSegId)
#define CMDC_FN_EXIT(msg)   DIAG_LOG_FN_EXIT(cmdcDiagSegId, msg)
#define CMDC_FN_EXITB(msg)  DIAG_LOG_FN_EXIT(cmdcDiagSegId, ((CMDC_API_BOOLEAN_TRUE == (msg))?1U:0U))



#define CMDC_LOG_ERROR(msg) DIAG_LOG_ERROR(cmdcDiagSegId, msg)
#define CMDC_LOG_FATAL(msg) DIAG_LOG_FATAL(cmdcDiagSegId,msg)
#define CMDC_LOG_INFO(msg)  DIAG_LOG_INFO(cmdcDiagSegId, msg)
#define CMDC_LOG_WARN(msg)  DIAG_LOG_WARN(cmdcDiagSegId, msg)
#define CMDC_LOG_PRINT(msg) printf("%s\n", msg)


#ifndef _DO_NOT_USE_MEMMAN_

extern MEMMAN_API_MemoryPoolHandle     *cmdcMemPoolHandle;

#define CMDC_MALLOC(size)           MEMMAN_API_AllocStaticP(cmdcMemPoolHandle, (uint32_t)(size))
#define CMDC_FREE(ptr)              (void)MEMMAN_API_FreeStaticP(cmdcMemPoolHandle, ptr)
#define CMDC_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(cmdcMemPoolHandle, ptr, newsize)

#else

#define CMDC_MALLOC(size)       malloc(size)
#define CMDC_FREE(ptr)          free(ptr)
#endif


#define CMDC_SECURITY_SCHEME_DRM	1U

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
#define CMDC_PARAM_DATATYPE_LAST            (10U)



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


#endif
