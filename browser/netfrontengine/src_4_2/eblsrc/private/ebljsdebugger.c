
#include "ebl.h"
#include "eblprivate.h"
#ifdef EBL_USE_JS_DEBUGGER
#include "ebljsdebugger.h"

#include "eblglue.h"

void EBLJSDebugger_initialize(hEBLJSDebugger* self)
{
	sEBLJSDebugger* iself;
	*self = slim_handle_alloc(sizeof(sEBLJSDebugger));
	iself = slim_handle_lock(*self);
	
	iself->jsdebuggeraddfileproc = slim_nil;
	iself->jsdebuggeraddfileproc_arg = slim_nil;
	iself->jsdebuggerappendsourceproc = slim_nil;
	iself->jsdebuggerappendsourceproc_arg = slim_nil;
	iself->jsdebuggerremovetabproc = slim_nil;
	iself->jsdebuggerremovetabproc_arg = slim_nil;
	iself->jsdebuggercreatetabproc = slim_nil;
	iself->jsdebuggercreatetabproc_arg = slim_nil;

	EBLList_initialize(&iself->fPanelEntriesList,sizeof(hEBLJSDebuggerPanelEntry));

	slim_handle_unlock(*self);
}


void EBLJSDebugger_finalize( hEBLJSDebugger self )
{
	hEBLJSDebuggerPanelEntry panelentry;
	sEBLJSDebugger* iself = slim_handle_lock(self);
	slim_pix pix;

	while (EBLList_isEmpty(&iself->fPanelEntriesList) == slim_false)
	{
		pix = EBLList_first(&iself->fPanelEntriesList);
		if (pix)
		{
			EBLList_getItem(&iself->fPanelEntriesList, pix, &panelentry);
			
			EBLJSDebugger_PanelEntry_finalize(panelentry);
			
			EBLList_remove(&iself->fPanelEntriesList,pix);

			pix = 0;
		}
	}

	EBLList_finalize(&iself->fPanelEntriesList);
	
	slim_handle_unlock(self);

	slim_handle_free(self);
}

void EBLJSDebugger_PanelEntry_finalize(hEBLJSDebuggerPanelEntry in_panelentry)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	hEBLJSDebuggerFileEntry fileentry;
	hEBLJSDebuggerErrorEntry errorentry;
	slim_pix pix;

	ipanelentry = slim_handle_lock(in_panelentry);
	
	while (EBLList_isEmpty(&ipanelentry->fScriptList) == slim_false)
	{
		pix = EBLList_first(&ipanelentry->fScriptList);
		if (pix)
		{
			EBLList_getItem(&ipanelentry->fScriptList, pix, &fileentry);

			EBLJSDebugger_FileEntry_finalize(fileentry);

			EBLList_remove(&ipanelentry->fScriptList,pix);
			pix = 0;
		}
	}

	while (EBLList_isEmpty(&ipanelentry->fEmbeddedList) == slim_false)
	{
		pix = EBLList_first(&ipanelentry->fEmbeddedList);
		if (pix)
		{
			EBLList_remove(&ipanelentry->fEmbeddedList,pix);
			pix = 0;
		}
	}

	
	while (EBLList_isEmpty(&ipanelentry->fErrorList) == slim_false)
	{
		pix = EBLList_first(&ipanelentry->fErrorList);
		if (pix)
		{
			EBLList_getItem(&ipanelentry->fErrorList, pix, &errorentry);
			
			EBLJSDebugger_ErrorEntry_finalize(errorentry);
			
			EBLList_remove(&ipanelentry->fErrorList,pix);
			pix = 0;
		}
	}

	EBLList_finalize(&ipanelentry->fScriptList);
	EBLList_finalize(&ipanelentry->fErrorList);
	EBLList_finalize(&ipanelentry->fEmbeddedList);

	slim_handle_unlock(in_panelentry);

	slim_handle_free(in_panelentry);

}
void EBLJSDebugger_FileEntry_finalize(hEBLJSDebuggerFileEntry in_fileentry)
{
	
	sEBLJSDebuggerFileEntry* ifileentry;
	
	ifileentry = slim_handle_lock(in_fileentry);
	
	if(ifileentry->fSource)
		TString_Delete(ifileentry->fSource);

	/*TURLString_Delete(ifileentry->fSourceURL);*/
	
	slim_handle_unlock(in_fileentry);

	slim_handle_free(in_fileentry);
	
}

void EBLJSDebugger_ErrorEntry_finalize(hEBLJSDebuggerErrorEntry in_errorentry)
{
	
	sEBLJSDebuggerErrorEntry* ierrorentry;
	
	ierrorentry = slim_handle_lock(in_errorentry);
	
	slim_memory_free(ierrorentry->fMessageString);
	
	slim_handle_unlock(in_errorentry);
	
	slim_handle_free(in_errorentry);
	
}

hEBLJSDebuggerFileEntry EBLJSDebugger_findFileEntry(hEBLJSDebuggerPanelEntry in_panelentry,slim_pix in_script_pix)
{
	
	sEBLJSDebuggerPanelEntry* ipanelentry;
	slim_int i=0;
	slim_int entriescount;
	slim_pix pix;
	hEBLJSDebuggerFileEntry fileentry;
	sEBLJSDebuggerFileEntry* ifileentry;

	ipanelentry = slim_handle_lock(in_panelentry);
	
	entriescount = EBLList_length(&ipanelentry->fScriptList);
	pix = EBLList_first(&ipanelentry->fScriptList);
	
	for(i=0;i<entriescount;i++)
	{
		EBLList_getItem(&ipanelentry->fScriptList,pix,&fileentry);
		
		ifileentry = slim_handle_lock(fileentry);
		
		if(ifileentry->fScriptPix==in_script_pix)
		{
			slim_handle_unlock(fileentry);
			slim_handle_unlock(in_panelentry);
			return fileentry;
		}
		
		pix = EBLList_next(&ipanelentry->fScriptList,pix);
		
		slim_handle_unlock(fileentry);
	}
	
	slim_handle_unlock(in_panelentry);
	return slim_nil;


}

hEBLJSDebuggerPanelEntry EBLJSDebugger_findPanelEntry(hEBLJSDebugger self,TBrowserPane* in_pane)
{
	
	sEBLJSDebugger* iself;
	slim_int entriescount;
	slim_pix pix;
	sEBLJSDebuggerPanelEntry* ipanelEntry;
	slim_int i;
	hEBLJSDebuggerPanelEntry panelEntry;

	/* avoid crash when in_pane is invalid */
	if (!in_pane) {
		return slim_nil;
	}
		
	i=0;
	iself = slim_handle_lock(self);

	entriescount = EBLList_length(&iself->fPanelEntriesList);
	pix = EBLList_first(&iself->fPanelEntriesList);

	for(i=0;i<entriescount;i++)
	{
		EBLList_getItem(&iself->fPanelEntriesList,pix,&panelEntry);

		ipanelEntry = slim_handle_lock(panelEntry);

		if(ipanelEntry->fWindow==in_pane->fBrowserWindow)
		{
			slim_handle_unlock(panelEntry);
			slim_handle_unlock(self);
			return panelEntry;
		}

		pix = EBLList_next(&ipanelEntry->fScriptList,pix);

		slim_handle_unlock(panelEntry);
	}
	

	slim_handle_unlock(self);
	return slim_nil;
	
}


/*nf-ebl callbacks*/

void EBL_onScriptFileAdd( slim_handle in_arg,TPageDepot* in_pagedepot,slim_pix in_script_pix,slim_int in_scriptType,TURLString in_url )
{
	hEBL ebl;
	sEBL* iebl;
	sEBLJSDebugger* idebugger;
	slim_char* url;
	slim_int entriescount;
	slim_pix pix;
	slim_int i;
	
	hEBLJSDebuggerPanelEntry panelentry;
	sEBLJSDebuggerPanelEntry* ipanelentry;
	hEBLJSDebuggerFileEntry fileentry;
	sEBLJSDebuggerFileEntry* ifileentry;
	slim_bool donotaddfile = slim_false;

	ebl = (hEBL)in_arg;
	iebl = slim_handle_lock(ebl);
	idebugger = slim_handle_lock(iebl->fJSDebugger);

	panelentry = EBLJSDebugger_findPanelEntry(iebl->fJSDebugger,in_pagedepot->fPane);

	if(!panelentry)
	{
		panelentry = slim_handle_alloc(sizeof(sEBLJSDebuggerPanelEntry));
		ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(panelentry);
		EBLList_initialize(&ipanelentry->fScriptList,sizeof(hEBLJSDebuggerFileEntry));
		EBLList_initialize(&ipanelentry->fErrorList,sizeof(hEBLJSDebuggerErrorEntry));
		EBLList_initialize(&ipanelentry->fEmbeddedList,sizeof(slim_pix));
		ipanelentry->fWindow =  in_pagedepot->fPane->fBrowserWindow;
			
		if(idebugger->jsdebuggercreatetabproc)
			idebugger->jsdebuggercreatetabproc(ebl,idebugger->jsdebuggercreatetabproc_arg,panelentry);

		EBLList_append(&idebugger->fPanelEntriesList,&panelentry);
		slim_handle_unlock(panelentry);
	}

	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(panelentry);

	/*add to suplementary embedded script pix list*/
	if(in_scriptType==SLIM_PAGESCRIPT_FLAG_EMBEDDED)
		EBLList_append(&ipanelentry->fEmbeddedList,&in_script_pix);

	/**/
	i=0;
	/*check if this embedded script was already added*/
	entriescount = EBLList_length(&ipanelentry->fScriptList);
	pix = EBLList_first(&ipanelentry->fScriptList);
	
	for(i=0;i<entriescount;i++)
	{
		EBLList_getItem(&ipanelentry->fScriptList,pix,&fileentry);
		
		ifileentry = slim_handle_lock(fileentry);
		
		if(ifileentry->fPageDepot==in_pagedepot&& ifileentry->fScriptType==SLIM_PAGESCRIPT_FLAG_EMBEDDED && in_scriptType == SLIM_PAGESCRIPT_FLAG_EMBEDDED)
		{
			donotaddfile  = slim_true;
			
			slim_handle_unlock(fileentry);
			break;
			
		}
		else if(in_scriptType==SLIM_PAGESCRIPT_FLAG_EXTERNAL && ifileentry->fPageDepot==in_pagedepot && in_script_pix==ifileentry->fScriptPix)
		{

			donotaddfile  = slim_true;
			slim_handle_unlock(fileentry);
			break;

		}
		
		pix = EBLList_next(&ipanelentry->fScriptList,pix);
		
		slim_handle_unlock(fileentry);
	}

	if(donotaddfile)
	{
		slim_handle_lock(iebl->fJSDebugger);
		slim_handle_unlock(ebl);
		return;
	}

	/*add file entry*/
	fileentry = slim_handle_alloc(sizeof(sEBLJSDebuggerFileEntry));
	ifileentry = (sEBLJSDebuggerFileEntry*)slim_handle_lock(fileentry);
	
	ifileentry->fScriptPix = in_script_pix;
	ifileentry->fScriptType = in_scriptType;
	ifileentry->fSource = NULL;
	ifileentry->fPageDepot = in_pagedepot;
	ifileentry->fSourceURL = in_url;
	ifileentry->fScriptPix = in_script_pix;

	


	EBLList_append(&ipanelentry->fScriptList,&fileentry);
	
	slim_handle_unlock(fileentry);
	slim_handle_unlock(panelentry);
		
	url = TURLString_Lock(in_url);
	
/*
	if(idebugger->jsdebuggeraddfileproc)
		idebugger->jsdebuggeraddfileproc(ebl,idebugger->jsdebuggeraddfileproc_arg,fileentry);
*/
		
	TURLString_Unlock(in_url);
		
	slim_handle_unlock(ebl);


}

/*
void EBL_onScriptFileAdd( slim_handle in_arg,TBrowserPane* pane,slim_pix in_script_pix,slim_int in_scriptType,TURLString in_url )
{
	

	hEBL ebl;
	sEBL* iebl;
	sEBLJSDebugger* idebugger;
	hEBLPanel panel;
	slim_char* url;

	hEBLJSDebuggerPanelEntry panelentry;
	sEBLJSDebuggerPanelEntry* ipanelentry;

	hEBLJSDebuggerFileEntry fileentry;
	sEBLJSDebuggerFileEntry* ifileentry;

	ebl = (hEBL)in_arg;
	iebl = slim_handle_lock(ebl);
	idebugger = slim_handle_lock(iebl->fJSDebugger);

	/ *find panel* /
	panel = EBL_findPanelBW(ebl,pane->fBrowserWindow);
	
	/ *find entry for panel* /
	panelentry = EBLJSDebugger_findPanelEntry(iebl->fJSDebugger,panel);

	/ *create new entry* /
	if(!panelentry)
	{
		panelentry = slim_handle_alloc(sizeof(sEBLJSDebuggerPanelEntry));

		ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(panelentry);
		ipanelentry->fUseEmbeddedScript = slim_false;
		EBLList_initialize(&ipanelentry->fExternalScriptList,sizeof(hEBLJSDebuggerFileEntry));
		ipanelentry->fEmbeddedScript = slim_nil;
		ipanelentry->fURL=slim_nil;
		ipanelentry->fPanel = panel;

		if(idebugger->jsdebuggercreatetabproc)
			idebugger->jsdebuggercreatetabproc(ebl,idebugger->jsdebuggercreatetabproc_arg,panelentry);


		EBLList_append(&idebugger->fPanelEntriesList,&panelentry);

		slim_handle_unlock(panelentry);
		
	}




	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(panelentry);

	/ *add file entry* /
	fileentry = slim_handle_alloc(sizeof(sEBLJSDebuggerFileEntry));
	ifileentry = (sEBLJSDebuggerFileEntry*)slim_handle_lock(fileentry);

	ifileentry->fScriptPix = in_script_pix;
	ifileentry->fScriptType = in_scriptType;
	ifileentry->fSource = NULL;



	/ *script is embedded and embedded script is hasn't been set yet* /
	if(in_scriptType == SLIM_PAGESCRIPT_FLAG_EMBEDDED && ipanelentry->fEmbeddedScript==slim_nil)
	{
		ipanelentry->fEmbeddedScript = fileentry;
		ipanelentry->fURL = slim_nil;;
	}
	/ *script is external* /
	else if(SLIM_PAGESCRIPT_FLAG_EXTERNAL)
	{
		ifileentry->fSourceURL=in_url;
		ifileentry->fScriptPix = in_script_pix;
		EBLList_append(&ipanelentry->fExternalScriptList,&fileentry);
	}
	slim_handle_unlock(fileentry);
	slim_handle_unlock(panelentry);
	/ *callback * /
	/ *TO-DO:MO, change params to filenetryhandle* /

	url = TURLString_Lock(in_url);

	if(idebugger->jsdebuggeraddfileproc)
		idebugger->jsdebuggeraddfileproc(ebl,idebugger->jsdebuggeraddfileproc_arg,panel,in_script_pix,url);

	TURLString_Unlock(in_url);
	
	slim_handle_unlock(ebl);

}*/

void EBL_onScriptFileSourceAppend( slim_handle in_arg,TPageDepot* in_pagedepot,slim_pix in_script_pix,TString in_source)
{
	
	hEBL ebl;
	sEBL* iebl;
	sEBLJSDebugger* idebugger;
	hEBLJSDebuggerFileEntry fileentry;
	sEBLJSDebuggerFileEntry* ifileentry;
	hEBLJSDebuggerPanelEntry panelentry;
	sEBLJSDebuggerPanelEntry* ipanelentry;
	slim_char* tempsrc;
	slim_int i;
	slim_int entriescount;
	slim_pix pix;
	slim_bool found = slim_false;

	/*lock ebl handle*/
	ebl = (hEBL)in_arg;
	iebl = slim_handle_lock(ebl);
	
	/*lock debugger handle*/
	idebugger = slim_handle_lock(iebl->fJSDebugger);

	panelentry = EBLJSDebugger_findPanelEntry(iebl->fJSDebugger,in_pagedepot->fPane);
	if (!panelentry){
		slim_handle_unlock(iebl->fJSDebugger);
		slim_handle_unlock(ebl);
		return;
	}
	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(panelentry);

	/*find entry for panel*/
	/**/
	i=0;
	entriescount = EBLList_length(&ipanelentry->fScriptList);
	pix = EBLList_first(&ipanelentry->fScriptList);
	
	for(i=0;i<entriescount;i++)
	{
		EBLList_getItem(&ipanelentry->fScriptList,pix,&fileentry);
		
		ifileentry = slim_handle_lock(fileentry);
		
		if(ifileentry->fPageDepot==in_pagedepot && ifileentry->fScriptPix==in_script_pix)
		{
			slim_handle_unlock(fileentry);
			found = slim_true;
			break;
		}
		
		pix = EBLList_next(&ipanelentry->fScriptList,pix);
		slim_handle_unlock(fileentry);
	}

	if(!found)
	{
		slim_handle_unlock(ebl);
		slim_handle_unlock(iebl->fJSDebugger);		
		slim_handle_unlock(panelentry);
		return;
	}

	ifileentry = slim_handle_lock(fileentry);	
	if(in_source && (ifileentry->fScriptType==SLIM_PAGESCRIPT_FLAG_EXTERNAL || ifileentry->fSource==slim_nil))
	{
		/*in_source needs to be copied*/
		tempsrc = TString_Lock(in_source);
		ifileentry->fSource = String_NewCS(tempsrc);
		TString_Unlock(in_source);
		
		/*TO-DO:MO, change params to filenetryhandle*/
	}
	
	slim_handle_unlock(fileentry);
	slim_handle_unlock(ebl);
	slim_handle_unlock(iebl->fJSDebugger);	
	slim_handle_unlock(panelentry);

	return;

/*
	if(panelentry)
	{
		if(in_scripttype==SLIM_PAGESCRIPT_FLAG_EMBEDDED)
		{
			ipanelentry = slim_handle_lock(panelentry);
				if(ipanelentry->fEmbeddedScript)
				{
					fileentry = ipanelentry->fEmbeddedScript;
				}

			slim_handle_unlock(panelentry);

		}
		else
		{
			/ *find file entry in panel entry* /
			fileentry = EBLJSDebugger_findFileEntry(panelentry,in_script_pix);
		}

		ifileentry = slim_handle_lock(fileentry);

		/ *in_source needs to be copied* /
		tempsrc = TString_Lock(in_source);
		ifileentry->fSource = String_NewCS(tempsrc);
		tempsrc = TString_Unlock(in_source);

		/ *TO-DO:MO, change params to filenetryhandle* /
		tempsrc = TString_Lock(ifileentry->fSource);

		/ *callback* /
		if(idebugger->jsdebuggerappendsourceproc)
			idebugger->jsdebuggerappendsourceproc(ebl,idebugger->jsdebuggerappendsourceproc_arg,panel,in_script_pix,tempsrc);

		TString_Unlock(ifileentry->fSource);

		/ *unlock fileentry* /
		slim_handle_unlock(fileentry);
	}

	/ *unlock debugger handle* /
	slim_handle_unlock(iebl->fJSDebugger);

	/ *unlock ebl handle* /
	slim_handle_unlock(ebl);*/
	
}

void EBL_onTidyScriptsList( slim_handle in_arg,TPageDepot* in_pagedepot)
{

	hEBL ebl;
	sEBL* iebl;
	sEBLJSDebugger* idebugger;
	hEBLJSDebuggerPanelEntry panelentry;
	sEBLJSDebuggerPanelEntry *ipanelentry;
	slim_pix pix;
	
	ebl = (hEBL)in_arg;
	iebl = slim_handle_lock(ebl);

	if(iebl->fEBLState==EBL_E_STATE_STOPPING)
	{
		slim_handle_unlock(ebl);
		return;
	}
	idebugger = slim_handle_lock(iebl->fJSDebugger);
	pix = EBLList_first(&idebugger->fPanelEntriesList);

	while (pix)
	{
		EBLList_getItem(&idebugger->fPanelEntriesList, pix, &panelentry);
		ipanelentry = slim_handle_lock(panelentry);
		if(ipanelentry->fWindow==in_pagedepot->fPane->fBrowserWindow)
		{
			slim_handle_unlock(panelentry);

			if(idebugger->jsdebuggerremovetabproc)
				idebugger->jsdebuggerremovetabproc(ebl,idebugger->jsdebuggererrorproc_arg,panelentry);

			EBLJSDebugger_PanelEntry_finalize(panelentry);
			EBLList_remove(&idebugger->fPanelEntriesList,pix);

			break;
		}
		slim_handle_unlock(panelentry);

		pix = EBLList_next(&idebugger->fPanelEntriesList,pix);
	}

	slim_handle_unlock(iebl->fJSDebugger);
	slim_handle_unlock(ebl);
}

void EBL_onJSScriptError(TJSClass *in_jsclass,void* in_arg, TJSDebugInfo *in_debug_info)
{
	hEBL ebl;
	sEBL* iebl;
	sEBLJSDebugger* idebugger;
	hEBLJSDebuggerErrorEntry errorentry;
	sEBLJSDebuggerErrorEntry* ierrorentry;
	hEBLJSDebuggerPanelEntry panelentry = slim_nil;
	sEBLJSDebuggerPanelEntry* ipanelentry;

	ebl = in_jsclass->fDebugProcArg;
	iebl = slim_handle_lock(ebl);
	
	idebugger = slim_handle_lock(iebl->fJSDebugger);

	errorentry = slim_handle_alloc(sizeof(sEBLJSDebuggerErrorEntry));

	ierrorentry = (sEBLJSDebuggerErrorEntry*)slim_handle_lock(errorentry);
	ierrorentry->fDebugInfo = (*in_debug_info);
	ierrorentry->fClass=in_jsclass;

	/*copy error msg*/
	ierrorentry->fMessageString= slim_memory_alloc(sizeof(sii_wchar)*ierrorentry->fDebugInfo.fMessageLen);
	ierrorentry->fMessageLen = ierrorentry->fDebugInfo.fMessageLen;
	slim_memcpy(ierrorentry->fMessageString,ierrorentry->fDebugInfo.fMessage,ierrorentry->fMessageLen*sizeof(sii_wchar));

	
	
	slim_handle_unlock(errorentry);

	if (in_debug_info->fPane) {
		panelentry = EBLJSDebugger_findPanelEntry(iebl->fJSDebugger,(TBrowserPane*)in_debug_info->fPane);
	}

	if(!panelentry)
	{
		EBLJSDebugger_ErrorEntry_finalize(errorentry);
		slim_handle_unlock(iebl->fJSDebugger);
		slim_handle_unlock(ebl);
		return;
	}
	else
	{
		ipanelentry = slim_handle_lock(panelentry);
		EBLList_append(&ipanelentry->fErrorList,&errorentry);
		slim_handle_unlock(panelentry);
	}

	if(idebugger->jsdebuggererrorproc)
		idebugger->jsdebuggererrorproc(ebl,idebugger->jsdebuggererrorproc_arg,errorentry);

		

	slim_handle_unlock(iebl->fJSDebugger);
	slim_handle_unlock(ebl);

}
#endif
