#include "eblwebglmanager.h"
#include "ebl/config/eblconfig.h"
#include <slim/private/www/canvas.h>

#ifdef SLIM_CONFIG_USE_WEBGL

void EBL_RegisterCB_WebGLManagerProcs(hEBL self,
								   void* in_arg,
								   EBL_WebGLMShowInstanceByPanelCBType in_showinstancebypanelproc,
								   EBL_WebGLMSetInstanceSizeByPanelCBType in_setinstancesizebypanelproc,
								   EBL_WebGLMAddInstanceCBType in_addinstanceproc,
								   EBL_WebGLMSetCurrentGLCtxCBType in_fsetcurrentglctxproc,
								   EBL_WebGLMRemoveInstanceCBType in_removeinstanceproc,
								   EBL_WebGLMCopyCBType in_CopyInstanceproc,
								   EBL_WebGLMEndCopyCBType in_endCopyInstanceproc)
{
	sEBL* ebl;
	sEBLWebGLManager* iself;
	ebl = slim_handle_lock(self);
	iself = (sEBLWebGLManager*)slim_handle_lock(ebl->fWebGLManager);
	iself->arg = in_arg;
	iself->fShowInstanceProc = in_showinstancebypanelproc;
	iself->fSetCurrentGLCtxProc = in_fsetcurrentglctxproc;
	iself->fAddInstanceProc = in_addinstanceproc;
	iself->fRemoveInstanceProc = in_removeinstanceproc;
	iself->fSetSizeInstanceProc=in_setinstancesizebypanelproc;
	iself->fCopyInstance = in_CopyInstanceproc;
	iself->fEndCopyInstance = in_endCopyInstanceproc;
	slim_handle_unlock(ebl->fWebGLManager);
	slim_handle_unlock(self);
}

void EBLWebGLManager_setUserData(hEBL self, slim_opaque data)
{
	sEBL* ebl;
	sEBLWebGLManager* iself;
	ebl = slim_handle_lock(self);
	iself = (sEBLWebGLManager*)slim_handle_lock(ebl->fWebGLManager);
	iself->fUserData = data;
	slim_handle_unlock(ebl->fWebGLManager);
	slim_handle_unlock(self);
}

slim_opaque EBLWebGLManager_getUserData(hEBL self)
{
	sEBL *ebl;
	sEBLWebGLManager* iself;
	slim_opaque ret;
	ebl = slim_handle_lock(self);
	iself = (sEBLWebGLManager*)slim_handle_lock(ebl->fWebGLManager);
	ret = (slim_opaque)iself->fUserData;
	slim_handle_unlock(ebl->fWebGLManager);
	slim_handle_unlock(self);
	
	return ret;
}

slim_int EBLWebGLManager_initialize(hEBLWebGLManager* self,hEBL in_ebl)
{
	sEBLWebGLManager* iself;
	hEBLWebGLManager ret;
	
	ret = slim_handle_zeroalloc(sizeof(sEBLWebGLManager));
	if (!ret)
		return SLIM_E_NOMEM;
	
	*self = ret;
	iself = (sEBLWebGLManager*)slim_handle_lock(ret);
	iself->hebl = in_ebl;
	slim_handle_unlock(ret);
	
	return SLIM_E_OK;
}

void EBLWebGLManager_finalize(hEBLWebGLManager self)
{
	sEBLWebGLManager* iself;
	iself = (sEBLWebGLManager*)slim_handle_lock(self);	
	slim_handle_unlock(self);
	slim_handle_free(self);
}

void EBLWebGLManagerProgress(sEBL* in_iself)
{
	sEBLWebGLManager* iwglmgr;
	hEBLWebGLManager wglmgr;
	TWEBGLinstanceID* iwebglInstance;
	slim_handle hwebglInstance;
	EBLList *hlist;
	slim_pix pix;
	sEBLPanel* ipanel;
	TPageDepot* depot;
	TWWWCanvas hcanvas;
	iTWWWCanvas* icanvas;
	TPageLayout *layout;
	TWEBGLinstanceID* iwebgl;

	EBL_WebGLMSetInstanceSizeByPanelCBType setinstancesizebypanelproc;


	/*get current panel*/
	ipanel = (sEBLPanel*)slim_handle_lock(in_iself->currentpanel);

	/*get webgl manager*/
	wglmgr = in_iself->fWebGLManager;		
	iwglmgr = slim_handle_lock(wglmgr);

	/*get list of instances*/

	if(ipanel)
	{

		hlist = &ipanel->fWebGLInstanceList;
		pix = EBLList_first(hlist);


		layout=&ipanel->bw->fRootPane->fPageLayout;

		/*loop through instances on current panel*/
		while(pix)
		{
			/*get instance*/
			EBLList_getItem(hlist,pix,&hwebglInstance);

			iwebglInstance = (TWEBGLinstanceID*)slim_handle_lock(hwebglInstance);

			/*get page depot*/
			depot = TBrowserPane_PageDepot(iwebglInstance->fBrowserPane);

			/*Get canvas*/
			/*page_canvas = (TPageCanvas*)TPageDepot_LocateItem(depot, iwebglInstance->fcanvas_pix);
			hcanvas = page_canvas->fCanvas;*/
			hcanvas=(TWWWCanvas)iwebglInstance->fcanvas_pix; 

			if(hcanvas)
			{
				icanvas=(iTWWWCanvas*)slim_handle_lock(hcanvas);

				/*calculate rectangle*/
				/*webGLWindowSetPos(
				can2->fBoundRect.fX-layout->fDisplayLeft,
					can2->fBoundRect.fY-layout->fDisplayTop,
					can2->fPixelMap.fWidth,
					can2->fPixelMap.fHeight,instance->finstanceid
					);	*/

				/*set position*/
				setinstancesizebypanelproc = iwglmgr->fSetSizeInstanceProc;
				
				if (setinstancesizebypanelproc){
					if(icanvas){
					(*setinstancesizebypanelproc)(iwglmgr->arg,hwebglInstance,
							icanvas->fBoundRect.fX-layout->fDisplayLeft,
							icanvas->fBoundRect.fY-layout->fDisplayTop,
							icanvas->fBoundRect.fWidth,
							icanvas->fBoundRect.fHeight );
					}
					iwebgl = slim_handle_lock(hwebglInstance);
					slim_handle_unlock(hwebglInstance);

					/*TPageDepot_UnlocateItem(depot, iwebglInstance->fcanvas_pix);*/
					slim_handle_unlock(hcanvas);
				}
			}
			else
			{
				/*TO_DO: if hcanvas slim_nil then use parent canvas*/
			}


			slim_handle_unlock(hwebglInstance);

			/*get next*/
			pix = EBLList_next(hlist,pix);
		}
	}

	/*unlocks*/
	slim_handle_unlock(wglmgr);
	slim_handle_unlock(in_iself->currentpanel);
	
}

void EBLWebGLManager_onJSThreadFinished(hEBLWebGLManager self,hEBL in_panel)
{
	sEBLPanel* ipanel;
	sEBLWebGLManager* iwglmgr;
	slim_pix pix;
	EBLList* wgllist;
	slim_handle instancehandle=slim_nil;
	TWEBGLinstanceID* iinstance=slim_nil;
	
	ipanel = slim_handle_lock(in_panel);
	
	wgllist = &ipanel->fWebGLInstanceList;
	
	iwglmgr = slim_handle_lock(self);
	
	pix = EBLList_first(wgllist);
	
	while(pix)
	{
		if(instancehandle)
			slim_handle_unlock(instancehandle);
		EBLList_getItem(wgllist,pix,&instancehandle);
		
		iinstance=slim_handle_lock(instancehandle);
		

			if(iwglmgr->fCopyInstance)
				iwglmgr->fCopyInstance(iinstance);
		
		pix = EBLList_next(wgllist,pix);
		
		
	}
if(iwglmgr->fEndCopyInstance && iinstance)
	iwglmgr->fEndCopyInstance();
if(instancehandle)
	slim_handle_unlock(instancehandle);
	slim_handle_unlock(self);
	slim_handle_unlock(in_panel);

}

void EBLWebGLManager_deleteInstance(hEBLWebGLManager self, hEBLPanel in_panel,slim_pix in_canvaspix)
{
	sEBLPanel* ipanel;
	sEBLWebGLManager* iwglmgr;
	slim_pix pix;
	EBLList* wgllist;
	slim_handle instancehandle;
	TWEBGLinstanceID* iinstance;
	
	ipanel = slim_handle_lock(in_panel);
	
	wgllist = &ipanel->fWebGLInstanceList;
	
	iwglmgr = slim_handle_lock(self);
	
	pix = EBLList_first(wgllist);
	
	while(pix)
	{
		EBLList_getItem(wgllist,pix,&instancehandle);

		iinstance=slim_handle_lock(instancehandle);

		if(iinstance->fcanvas_pix == in_canvaspix)
		{
			if(iwglmgr->fRemoveInstanceProc)
				iwglmgr->fRemoveInstanceProc(iwglmgr->arg,in_panel,instancehandle);
			iinstance->fcanvas_pix=slim_nil;
			slim_handle_unlock(instancehandle);
			slim_handle_free(instancehandle);
			EBLList_remove(wgllist,pix);
			break;
		}

		slim_handle_unlock(instancehandle);

		pix = EBLList_next(wgllist,pix);

		
	}
	slim_handle_unlock(self);
	
	slim_handle_unlock(in_panel);
	
}

void EBLWebGLManager_deleteInstances(hEBLWebGLManager self, hEBLPanel in_panel)
{
	sEBLPanel* ipanel;
	sEBLWebGLManager* iwglmgr;
	slim_pix pix;
	EBLList* wgllist;
	slim_handle instancehandle;
	slim_int len;

	ipanel = slim_handle_lock(in_panel);
	
	wgllist = &ipanel->fWebGLInstanceList;

	iwglmgr = slim_handle_lock(self);

	pix = EBLList_first(wgllist);

	while(pix)
	{
		EBLList_getItem(wgllist,pix,&instancehandle);

		iwglmgr->fRemoveInstanceProc(iwglmgr->arg,in_panel,instancehandle);

		slim_handle_free(instancehandle);
		
		EBLList_remove(wgllist,pix);

		pix = EBLList_first(wgllist);
	}

	len = EBLList_length(wgllist);

	slim_handle_unlock(self);

	slim_handle_unlock(in_panel);

}

slim_handle EBLWebGLManager_findInstance(hEBLWebGLManager self,slim_pix in_canvas_pix,TBrowserPane* in_pane)
{
	sEBLWebGLManager* iwglmgr;
	sEBL* iebl;
	hEBL ebl;
	slim_pix pix;
	slim_handle hwebglInstance;
	TWEBGLinstanceID* iwebglinstance;
	EBLList* hlist;
	hEBLPanel panel;
	sEBLPanel* ipanel;

	iwglmgr = slim_handle_lock(self);
	ebl = iwglmgr->hebl;
	iebl = (sEBL*)slim_handle_lock(ebl);

	panel = EBL_findPanelBW(ebl,in_pane->fBrowserWindow);

	/**/
	if(!panel)
		return slim_nil;

	ipanel = slim_handle_lock(panel);

	hlist = &ipanel->fWebGLInstanceList;

	pix = EBLList_first(hlist);



	/*loop through instances on current panel*/
	while(pix)
	{
		/*get instance*/
		EBLList_getItem(hlist,pix,&hwebglInstance);

		iwebglinstance = (TWEBGLinstanceID*)slim_handle_lock(hwebglInstance);

		if(iwebglinstance->fcanvas_pix==in_canvas_pix && iwebglinstance->fBrowserPane == in_pane)
		{
			slim_handle_unlock(panel);
			slim_handle_unlock(hwebglInstance);
			return hwebglInstance;

		}


		slim_handle_unlock(hwebglInstance);

		/*get next*/
		pix = EBLList_next(hlist,pix);
	}

	slim_handle_unlock(panel);

	return slim_nil;

};


#endif /*ASE_EBL_USE_MEDIAPLAYER_MANAGER*/

