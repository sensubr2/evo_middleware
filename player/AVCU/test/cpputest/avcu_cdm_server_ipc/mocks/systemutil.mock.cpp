#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_tbx.h"
}

SYSTEM_STATUS SYSTEMUTIL_TBX_Init(void)
{
	return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_TBX_Term(void)
{
	return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context * context,
                                           SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                                           SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                                           SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                                           SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context context)
{
	return SYSTEMUTIL_STATUS_OK;
}
