#include "rcm.h"
#include "xutils.h"
#include "xca.h"
#include "pscca.h"





PUBFUNC XSTATUS SCHEDULER_Update (void){
	return 0;
}

PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(_in_ XQUOTA_ID id,
				      _out_ XULONG* pSize                                       )
{
	return 0;
	
}
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(	_in_ XQUOTA_PART_HANDLE part,
										_out_ XULONG* pSize)
{
	return 0;
}
PUBFUNC XSTATUS XQUOTA_IsRecordingAllowed (	_in_ XQUOTA_PART_HANDLE part,
											_out_ XBOOL *pIsAllowed)
{
	return 0;
}

PUBFUNC XSTATUS XQUOTA_IsPresent(_in_ XQUOTA_PART_HANDLE part, 
								_out_ XBOOL* pIs_present)
{
	return 0;
}