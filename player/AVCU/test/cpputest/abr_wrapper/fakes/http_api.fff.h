#ifdef __cplusplus
extern "C" {
#endif
#include "http_api.h"
#include "http_api_async.h"
#ifdef __cplusplus
}
#endif
#include "fff.h"

FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, HTTP_API_Init)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, HTTP_API_Term)
FAKE_VALUE_FUNCTION0(HTTP_API_Handle_t*, HTTP_API_SessionCreate)
FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, HTTP_API_TriggerWriteCallback, HTTP_API_Handle_t*, int)
FAKE_VOID_FUNCTION1(HTTP_API_SessionDestroy, HTTP_API_Handle_t*)
//FAKE_VALUE_FUNCTION(SYSTEM_STATUS, HTTP_API_Setopt, HTTP_API_Handle_t*, HTTP_API_Option_t, ...)
//FAKE_VALUE_FUNCTION(SYSTEM_STATUS, HTTP_API_GetInfo, HTTP_API_Handle_t*, HTTP_API_Info_t, ...)

#ifndef GENERATE_FAKES
EXTERN_C
    typedef struct HTTP_API_Setopt_Fake_ {
        DECLARE_ALL_FUNC_COMMON
        DECLARE_VALUE_FUNCTION_VARIABLES(SYSTEM_STATUS)
    } HTTP_API_Setopt_Fake;
    extern HTTP_API_Setopt_Fake HTTP_API_Setopt_fake;
    void HTTP_API_Setopt_reset_private();

    typedef struct HTTP_API_GetInfo_Fake_ {
        DECLARE_ALL_FUNC_COMMON
        DECLARE_VALUE_FUNCTION_VARIABLES(SYSTEM_STATUS)
    } HTTP_API_GetInfo_Fake;
    extern HTTP_API_GetInfo_Fake HTTP_API_GetInfo_fake;
    void HTTP_API_GetInfo_reset_private();
    
    typedef struct HTTP_API_ASYNC_Setopt_Fake_ {
        DECLARE_ALL_FUNC_COMMON
        DECLARE_VALUE_FUNCTION_VARIABLES(SYSTEM_STATUS)
    } HTTP_API_ASYNC_Setopt_Fake;
    extern HTTP_API_ASYNC_Setopt_Fake HTTP_API_ASYNC_Setopt_fake;
    void HTTP_API_ASYNC_Setopt_reset_private();
    
END_EXTERN_C
#else
EXTERN_C
    HTTP_API_Setopt_Fake HTTP_API_Setopt_fake;
    SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...) {
        FFF_REGISTER_FAKE(HTTP_API_Setopt);
        HISTORY_DROPPED(HTTP_API_Setopt);
        INCREMENT_CALL_COUNT(HTTP_API_Setopt);
        REGISTER_CALL(HTTP_API_Setopt);
        // Does not support custom_fake and does not support handling of variadic argument
        RETURN_FAKE_RESULT(HTTP_API_Setopt);
    }
    DEFINE_RESET_FUNCTION(HTTP_API_Setopt)
    
    HTTP_API_GetInfo_Fake HTTP_API_GetInfo_fake;
    SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t *handle, HTTP_API_Info_t info, ...) {
        FFF_REGISTER_FAKE(HTTP_API_GetInfo);
        HISTORY_DROPPED(HTTP_API_GetInfo);
        INCREMENT_CALL_COUNT(HTTP_API_GetInfo);
        REGISTER_CALL(HTTP_API_GetInfo);
        //Does not support custom fake and does not support handling of variadic argument
        RETURN_FAKE_RESULT(HTTP_API_GetInfo);
    }
    DEFINE_RESET_FUNCTION(HTTP_API_GetInfo)
    
     HTTP_API_ASYNC_Setopt_Fake HTTP_API_ASYNC_Setopt_fake;
     SYSTEM_STATUS HTTP_API_ASYNC_Setopt(HTTP_API_Handle_t * handle, HTTP_API_ASYNC_Option_t option, ...) {
        FFF_REGISTER_FAKE(HTTP_API_ASYNC_Setopt);
        HISTORY_DROPPED(HTTP_API_ASYNC_Setopt);
        INCREMENT_CALL_COUNT(HTTP_API_ASYNC_Setopt);
        REGISTER_CALL(HTTP_API_ASYNC_Setopt);
        // Does not support custom_fake and does not support handling of variadic argument
        RETURN_FAKE_RESULT(HTTP_API_ASYNC_Setopt);
    }
    DEFINE_RESET_FUNCTION(HTTP_API_ASYNC_Setopt)
    
END_EXTERN_C
#endif

FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, HTTP_API_ASYNC_Init)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, HTTP_API_ASYNC_Term)
FAKE_VALUE_FUNCTION2(HTTP_API_ASYNC_Handle_t*, HTTP_API_ASYNC_CreateQueue, uint32_t, uint32_t*)
FAKE_VALUE_FUNCTION1(SYSTEM_STATUS, HTTP_API_ASYNC_DestroyQueue, HTTP_API_ASYNC_Handle_t*)
FAKE_VALUE_FUNCTION1(SYSTEM_STATUS, HTTP_API_ASYNC_ResetQueue, HTTP_API_ASYNC_Handle_t*)
FAKE_VALUE_FUNCTION4(SYSTEM_STATUS, HTTP_API_ASYNC_Perform, HTTP_API_ASYNC_Handle_t*, HTTP_API_Handle_t*, HTTP_API_ASYNC_NotificationCB_t, void*)
FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, HTTP_API_ASYNC_CancelDownload, HTTP_API_ASYNC_Handle_t*, HTTP_API_Handle_t*)

