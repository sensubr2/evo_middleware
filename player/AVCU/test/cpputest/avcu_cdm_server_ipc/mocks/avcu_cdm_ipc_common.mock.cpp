#include "CppUTestExt/MockSupport.h"

extern "C" {
#include "avcu_cdm_ipc_common.h"
}

SYSTEM_STATUS initCdmIpcDiagSegments(char *diagSegName)
{
	return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS termCdmIpcDiagSegments(void)
{
	return AVCU_CDM_API_STATUS_OK;
}
