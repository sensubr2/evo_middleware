#include "pbag.h"
#include "dtune.h"

PUBFUNC XSTATUS PSC_RCM_CreateRecordJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
	return X_OK;
}

PUBFUNC XSTATUS PSC_RCM_FindRecordJobByProgId( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
	return X_OK;
}

PUBFUNC XSTATUS PSC_RCM_DestroyJob( _in_ PSC_RCM_JOB_HANDLE job_handle)
{
	return X_OK;
}

PUBFUNC XSTATUS XRCM_GetRecordJobByProgId(XPROGRAM_ID		prog_id,
					  XRCM_JOB_HANDLE	*p_job_handle	/* \XRPC OUT  */ ){
	return 0;
}
PUBFUNC XSTATUS PSC_RCM_ReleaseDisk ( _in_ PSC_RCM_JOB_HANDLE job_handle)
{
  return 0;
}