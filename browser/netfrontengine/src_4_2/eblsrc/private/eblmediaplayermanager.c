#include "eblmediaplayermanager.h"
#include "ebl/config/eblconfig.h"
#include "eblprivate.h"

#ifdef EBL_USE_MEDIAPLAYER_MANAGER
void EBL_RegisterCB_MPManagerProcs(hEBL self,
					  void* in_arg,
					  EBL_MPMInitializeCBType in_initializeproc,
					  EBL_MPMFinalizeCBType in_finalizeproc,
					  EBL_MPMShowInstanceByPanelCBType in_showinstancebypanelproc,
					  EBL_MPMHideInstanceByPanelCBType in_hideinstancebypanelproc,
					  EBL_MPMAddInstanceCBType in_addinstanceproc,
					  EBL_MPMRemoveInstanceCBType in_removeinstanceproc,
					  EBL_MPMRemoveInstanceByPanelCBType in_removeinstancebypanelproc)
{
	sEBL* ebl;
	sEBLMediaPlayerManager* iself;
	ebl = slim_handle_lock(self);
	iself = (sEBLMediaPlayerManager*)slim_handle_lock(ebl->fMediaPlayerManager);
	iself->arg = in_arg;
	iself->fInitializeProc = in_initializeproc;
	iself->fFinalizeProc = in_finalizeproc;
	iself->fShowInstanceProc = in_showinstancebypanelproc;
	iself->fHideInstanceProc = in_hideinstancebypanelproc;
	iself->fAddInstanceProc = in_addinstanceproc;
	iself->fRemoveInstanceProc = in_removeinstanceproc;
	iself->fRemoveInstanceByPanelProc = in_removeinstancebypanelproc;
	if (iself->fInitializeProc)
		(*iself->fInitializeProc)(in_arg);
	slim_handle_unlock(ebl->fMediaPlayerManager);
	slim_handle_unlock(self);
}

slim_int EBLMediaPlayerManager_initialize(hEBLMediaPlayerManager* self)
{
	sEBLMediaPlayerManager* iself;
	hEBLMediaPlayerManager ret;
	
	ret = slim_handle_zeroalloc(sizeof(sEBLMediaPlayerManager));
	if (!ret)
		return SLIM_E_NOMEM;
	
	*self = ret;
	iself = (sEBLMediaPlayerManager*)slim_handle_lock(ret);
	slim_handle_unlock(ret);

	return SLIM_E_OK;
}

void EBLMediaPlayerManager_finalize(hEBLMediaPlayerManager self)
{
	sEBLMediaPlayerManager* iself;
	iself = (sEBLMediaPlayerManager*)slim_handle_lock(self);	
	slim_handle_unlock(self);
	slim_handle_free(self);
}

#endif /*EBL_USE_MEDIAPLAYER_MANAGER*/
