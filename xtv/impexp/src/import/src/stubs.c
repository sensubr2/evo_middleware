
#include "impexp_common.h"
#include "impexp.h"


void sessionCallBack (_in_ IMPEXP_HANDLE handle,  
										  _in_ IMPEXP_SESSION_CALLBACK_EVENT event,
										  _in_ XSTATUS stat, 										  
										  _in_ void* tag);

void sessionCallBack (_in_ IMPEXP_HANDLE handle,  
										  _in_ IMPEXP_SESSION_CALLBACK_EVENT event,
										  _in_ XSTATUS stat, 										  
										  _in_ void* tag) 
{

	IMPEXP_HANDLE _handle ;
	IMPEXP_SESSION_CALLBACK_EVENT _event;
	XSTATUS _stat;
	void* _tag;

	_handle =  handle;
	_event = event;
	_stat = stat;
	_tag = tag;
}

PUBFUNC void IMPEXP_Test() {

IMPEXP_HANDLE handle;
IMPEXP_MD_STATE mdState;
IMPEXP_MD_INFO mdInfo;
IMPEXP_CONT_STATE contState;
IMPEXP_CONT_INFO contInfo;
XI64 contentSize;

//IMPEXP_PROGRESS_DATA progressData;

//progressData.notificationCount = 34;
//XI64SetLong(&(progressData.prevByteCount),0,20);
//progressData.prevTimeStamp = 15;
//XI64SetLong(&(progressData.currByteCount),0,3000);
//progressData.currTimeStamp = 16;

XI64SetLong(&contentSize,0,1000);

//IMPEXP_Init();
ImpexpDebug();

IMPEXP_NewProgram(1);

IMPEXP_SessionStart(61,sessionCallBack,(void*)123,&handle);
IMPEXP_MD_GetState(handle,&mdState);
IMPEXP_CONT_GetState(handle,&contState);
ImpexpDebug();

IMPEXP_MD_GetDownloadInfo(handle,&mdInfo);
IMPEXP_CONT_GetDownloadInfo(handle,&contInfo);
ImpexpDebug();

IMPEXP_MD_StartingImport(handle, contentSize);

//IMPEXP_CONT_StartingImport(handle,contImportCallback,(void*)1234,contentSize);
ImpexpDebug();

//IMPEXP_CONT_ImportProgress(handle,progressData);

IMPEXP_MD_GetState(handle,&mdState);
IMPEXP_CONT_GetState(handle,&contState);
ImpexpDebug();

IMPEXP_MD_FinishedImport(handle);
IMPEXP_CONT_FinishedImport(handle);
IMPEXP_MD_GetState(handle,&mdState);
IMPEXP_CONT_GetState(handle,&contState);
ImpexpDebug();

//IMPEXP_MD_StartPostProcessing(handle, 0);

IMPEXP_SessionEnd(handle);
ImpexpDebug();

IMPEXP_Term();

}
