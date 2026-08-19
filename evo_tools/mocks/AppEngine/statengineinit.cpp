#include "statengineinitMock.h"

#ifdef __cplusplus
extern "C" {
#endif

SESTATUS SECONFIGAPI_GetConfigParam(_in_ SE_CFG_TYPE cfg_type,
                                    _out_ void *param)
{
    return (GetInstance<AppEngine_stateengineinitMock>().
            SECONFIGAPI_GetConfigParam(cfg_type, param));
}

#ifdef __cplusplus
}
#endif
