#ifndef _EBL_JS_DEBUGGER__H__
#define _EBL_JS_DEBUGGER__H__

#include <ebl/config/eblconfig.h>

#ifdef EBL_USE_JS_DEBUGGER
#include <ebl.h>
#include <slim/slim.h>
#include <slim/libcore.h>

typedef TSpecList EBLList;
/*

typedef EBLObject hEBLJSDebuggerPanelEntry;
typedef EBLObject hEBLJSDebuggerFileEntry;
typedef EBLObject hEBLJSDebuggerErrorEntry;
/ *typedef EBLObject hEBLJSDebugger;* /*/


struct sEBLJSDebuggerPanelEntry_
{
	TBrowserWindow* fWindow;
	TURLString fURL;
	EBLList fScriptList;
	EBLList fEmbeddedList;
	EBLList fErrorList;


};
typedef struct sEBLJSDebuggerPanelEntry_ sEBLJSDebuggerPanelEntry;

struct sEBLJSDebuggerFileEntry_
{
	TPageDepot* fPageDepot;
	TURLString fSourceURL;
	slim_pix fScriptPix;
	TString fSource;
	slim_int fScriptType;

};
typedef struct sEBLJSDebuggerFileEntry_ sEBLJSDebuggerFileEntry;

struct sEBLJSDebuggerErrorEntry_
{
	TJSClass* fClass;
	sii_wchar* fMessageString;
	slim_int fMessageLen;
	TJSDebugInfo fDebugInfo;
	
};
typedef struct sEBLJSDebuggerErrorEntry_ sEBLJSDebuggerErrorEntry;

struct sEBLJSDebugger_
{

	EBLList fPanelEntriesList;

	EBL_onJSSourceFileAddType				jsdebuggeraddfileproc;
	void*									jsdebuggeraddfileproc_arg;
	
	EBL_onJSSourceFileAppendType			jsdebuggerappendsourceproc;
	void*									jsdebuggerappendsourceproc_arg;

	EBL_onJSSourceCreateTabType				jsdebuggercreatetabproc;
	void*									jsdebuggercreatetabproc_arg;

	
	EBL_onJSSourceRemoveTabType				jsdebuggerremovetabproc;
	void*									jsdebuggerremovetabproc_arg;

	EBL_onJSDebuggerErrorType				jsdebuggererrorproc;
	void*									jsdebuggererrorproc_arg;

	
};
typedef struct sEBLJSDebugger_ sEBLJSDebugger;

void EBLJSDebugger_initialize(hEBLJSDebugger* jsdebugger);
void EBLJSDebugger_finalize(hEBLJSDebugger jsdebugger);

hEBLJSDebuggerFileEntry EBLJSDebugger_findFileEntry(hEBLJSDebuggerPanelEntry in_panelentry,slim_pix in_script_pix);



void EBLJSDebugger_PanelEntry_finalize(hEBLJSDebuggerPanelEntry in_fileentry);
void EBLJSDebugger_FileEntry_finalize(hEBLJSDebuggerFileEntry in_panelentry);
void EBLJSDebugger_ErrorEntry_finalize(hEBLJSDebuggerErrorEntry in_errorentry);

/*internal callbacks to nf4*/
void EBL_onScriptFileAdd(slim_handle in_arg,TPageDepot* pane,slim_pix in_script_pix,slim_int in_scriptType,TURLString url);
void EBL_onTidyScriptsList( slim_handle in_arg,TPageDepot* in_pagedepot);
void EBL_onScriptFileSourceAppend( slim_handle in_arg,TPageDepot* in_depot,slim_pix in_script_pix,TString in_source);
void EBL_onJSScriptError(TJSClass *in_jsclass,void* in_arg, TJSDebugInfo *in_debug_info);



#endif

#endif /*_EBL_JS_DEBUGGER__H__*/
