#ifndef EBL_MEDIAPLAYERMANAGER_H
#define EBL_MEDIAPLAYERMANAGER_H

/*#include <slim/hbbtv/oipfpeer.h>*/
#include <ebl.h>

typedef void (*EBL_MPMInitializeCBType)(void* in_arg);
typedef void (*EBL_MPMFinalizeCBType)(void* in_arg);
typedef void (*EBL_MPMHideInstanceByPanelCBType)(void* in_arg, hEBLPanel in_panel);
typedef void (*EBL_MPMShowInstanceByPanelCBType)(void* in_arg, hEBLPanel in_panel);
typedef void (*EBL_MPMAddInstanceCBType)(void* in_arg, hEBLPanel in_panel, TOIPFInstanceID *inout_instance_id);
typedef void (*EBL_MPMRemoveInstanceCBType)(void* in_arg, hEBLPanel in_panel, TOIPFInstanceID *inout_instance_id);
typedef void (*EBL_MPMRemoveInstanceByPanelCBType)(void* in_arg, hEBLPanel in_panel);

struct sEBLMediaPlayerManager_
{	
	void *arg;
	EBL_MPMInitializeCBType fInitializeProc;
	EBL_MPMFinalizeCBType fFinalizeProc;
	EBL_MPMShowInstanceByPanelCBType fShowInstanceProc;
	EBL_MPMHideInstanceByPanelCBType fHideInstanceProc;
	EBL_MPMAddInstanceCBType fAddInstanceProc;	
	EBL_MPMRemoveInstanceCBType fRemoveInstanceProc;
	EBL_MPMRemoveInstanceByPanelCBType fRemoveInstanceByPanelProc;
};
typedef struct sEBLMediaPlayerManager_ sEBLMediaPlayerManager;

#ifdef EBL_USE_MEDIAPLAYER_MANAGER
slim_int EBLMediaPlayerManager_initialize(hEBLMediaPlayerManager *self);
void EBLMediaPlayerManager_finalize(hEBLMediaPlayerManager self);	 
#endif /*EBL_USE_MEDIAPLAYER_MANAGER*/

void EBL_RegisterCB_MPManagerProcs(hEBL self,
							void* in_arg,
							EBL_MPMInitializeCBType in_initializeproc,
							EBL_MPMFinalizeCBType in_finalizeproc,
							EBL_MPMShowInstanceByPanelCBType in_showinstancebypanelproc,
							EBL_MPMHideInstanceByPanelCBType in_hideinstancebypanelproc,
							EBL_MPMAddInstanceCBType in_addinstanceproc,
							EBL_MPMRemoveInstanceCBType in_removeinstanceproc,
							EBL_MPMRemoveInstanceByPanelCBType in_removeinstancebypanelproc);

#endif /*EBL_MEDIAPLAYERMANAGER_H*/
