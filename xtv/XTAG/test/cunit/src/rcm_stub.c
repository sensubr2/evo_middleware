#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "x37_rcm.h"
PUBFUNC XSTATUS XRCM_GetConflictHandle(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XCLIENT_ID					client,
					XRCM_CONFLICT_HANDLE		*p_conflict_handle   ,
					XBOOL						*p_exists			 )
{
	return X_OK;
}

PUBFUNC XSTATUS XRCM_ReleaseConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE			param_bag)
{
	return X_OK;
}

PUBFUNC XSTATUS XRCM_CreateConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag	 )
{
	return X_OK;
}

PUBFUNC XSTATUS XRCM_SetConflictType(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XRCM_CONFLICT_TYPE			conflict_type)
{
	return X_OK;
}
PUBFUNC XSTATUS XRCM_SetProgramId(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XPROGRAM_ID					program_id)
{
	return X_OK;
}
PUBFUNC XSTATUS XRCM_SetTargetQuota(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XQUOTA_ID					quota_id)
{
	return X_OK;
}