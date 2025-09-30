
#ifndef EBL_WEBGLMANAGER_H
#define EBL_WEBGLMANAGER_H


/*#include <slim/hbbtv/oipfpeer.h>*/

#include <eblprivate.h>
#ifdef SLIM_CONFIG_USE_WEBGL
typedef void (*EBL_WebGLMInitializeCBType)(void* in_arg);
typedef void (*EBL_WebGLMFinalizeCBType)(void* in_arg);
typedef void (*EBL_WebGLMShowInstanceByPanelCBType)(void* in_arg, hEBLPanel in_panel, slim_bool bShow);
typedef void (*EBL_WebGLMSetInstanceSizeByPanelCBType)(void* in_arg, slim_handle in_hwebglinstance,slim_int in_posx,slim_int in_posy,slim_int in_width,slim_int in_height);
typedef void (*EBL_WebGLMAddInstanceCBType)(void* in_arg, hEBLPanel in_panel,slim_handle inout_instance_id,slim_int in_width,slim_int in_height);
typedef void (*EBL_WebGLMSetCurrentGLCtxCBType)(TWEBGLinstanceID *inout_instance_id);
typedef void (*EBL_WebGLMRemoveInstanceCBType)(void* in_arg, hEBLPanel in_panel,slim_handle in_hwebglinstance);
typedef void (*EBL_WebGLMRemoveInstanceByPanelCBType)(void* in_arg, hEBLPanel in_panel);
typedef void (*EBL_WebGLMCopyCBType)( TWEBGLinstanceID* in_instance);
typedef void (*EBL_WebGLMEndCopyCBType)();

struct sEBLWebGLManager_
{	
	slim_handle hebl;
	void *arg;
	EBL_WebGLMShowInstanceByPanelCBType fShowInstanceProc;
	EBL_WebGLMSetInstanceSizeByPanelCBType fSetSizeInstanceProc;
	EBL_WebGLMAddInstanceCBType fAddInstanceProc;	
	EBL_WebGLMSetCurrentGLCtxCBType fSetCurrentGLCtxProc;
	EBL_WebGLMRemoveInstanceCBType fRemoveInstanceProc;
	EBL_WebGLMCopyCBType fCopyInstance;
	EBL_WebGLMEndCopyCBType fEndCopyInstance;
	slim_opaque fUserData;
};
typedef struct sEBLWebGLManager_ sEBLWebGLManager;

slim_int EBLWebGLManager_initialize(hEBLWebGLManager *self,hEBL ebl);
void EBLWebGLManager_setUserData(hEBL self, slim_opaque data);
slim_opaque EBLWebGLManager_getUserData(hEBL self);
void EBLWebGLManager_finalize(hEBLWebGLManager self);
slim_handle EBLWebGLManager_findInstance(hEBLWebGLManager self,slim_pix in_canvas_pix,TBrowserPane* in_pane);
void EBLWebGLManager_deleteInstance(hEBLWebGLManager self, hEBLPanel in_panel,slim_pix in_canvaspix);
void EBLWebGLManager_onJSThreadFinished(hEBLWebGLManager self,hEBL in_panel);
void EBLWebGLManager_deleteInstances(hEBLWebGLManager self, hEBLPanel in_panel);	 
void EBL_RegisterCB_WebGLManagerProcs(hEBL self,
								   void* in_arg,
								   EBL_WebGLMShowInstanceByPanelCBType in_showinstancebypanelproc,
								   EBL_WebGLMSetInstanceSizeByPanelCBType in_setinstancesizebypanelproc,
								   EBL_WebGLMAddInstanceCBType in_addinstanceproc,
								   EBL_WebGLMSetCurrentGLCtxCBType in_makecurrentinstanceproc,
								   EBL_WebGLMRemoveInstanceCBType in_removeinstanceproc,
								   EBL_WebGLMCopyCBType in_CopyInstanceproc,
								   EBL_WebGLMEndCopyCBType in_endCopyInstanceproc
								   );

void EBLWebGLManagerProgress(sEBL* in_iself);
#endif
#endif /*EBL_WEBGLMANAGER_H*/

