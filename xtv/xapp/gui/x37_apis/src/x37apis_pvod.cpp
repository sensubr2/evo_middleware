// XClient.cpp : implementation file
//
//JU@NDS for XTV6 I added flag NOT XAPP_PROJECT_XTV6
//JU@NDS for XTV6 : we have to change page with API 37 due to changes that were done in API 37
#if defined  (XAPP_PROJECT_PVOD) && ! defined (XAPP_PROJECT_XTV6)

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "x37Apis_pvod.h"
#include "props_parser.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CXClient property page

#define IDC_PROPS_COMBO			0x10
#define IDC_TYPES_COMBO			0x11
#define IDC_QUERY_TYPES_COMBO	0x09
#define IDC_RESOLUTION_COMBO	0x08
#define IDC_CONFLICT_COMBO		0x07

#define XTESTAPP_LOG(x,y) 

static int lastParamsNum = 0;
static int lastOutParams = 0;


IMPLEMENT_DYNCREATE(CXClient, CPropertyPage)

CXClient::CXClient() : CPropertyPage(CXClient::IDD)
{
//	EnableAutomation();
//		myFont.CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 0, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,  DEFAULT_QUALITY, DEFAULT_PITCH | FF_ROMAN, "Times New Roman");
	//{{AFX_DATA_INIT(CXClient)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

CXClient::~CXClient()
{
}

void CXClient::OnFinalRelease()
{
	// When the last reference for an automation object is released
	// OnFinalRelease is called.  The base class will automatically
	// deletes the object.  Add additional cleanup required for your
	// object before calling the base class.

	CPropertyPage::OnFinalRelease();
}

void CXClient::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CXClient)
	DDX_Control(pDX, IDC_37_APIS_COMBO, m_37_ApiCombo);
	DDX_Control(pDX, IDC_MSG_LIST, m_MsgList);
	DDX_Control(pDX, IDC_BUTTON_CALL, m_Call);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CXClient, CPropertyPage)
	//{{AFX_MSG_MAP(CXClient)
	ON_BN_CLICKED(IDC_BUTTON_CALL, OnButtonCall)
	ON_BN_CLICKED(IDC_BUTTON_CLEAR, OnButtonClear)
	ON_CBN_SELCHANGE(IDC_37_APIS_COMBO, OnSelchange37ApisCombo)
	ON_CBN_SELCHANGE(IDC_PROPS_COMBO, OnSelChangeXclientProp)
	ON_CBN_SELCHANGE(IDC_TYPES_COMBO, OnSelChangeRcmType)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BEGIN_DISPATCH_MAP(CXClient, CPropertyPage)
	//{{AFX_DISPATCH_MAP(CXClient)
		// NOTE - the ClassWizard will add and remove mapping macros here.
	//}}AFX_DISPATCH_MAP
END_DISPATCH_MAP()

// Note: we add support for IID_IXClient to support typesafe binding
//  from VBA.  This IID must match the GUID that is attached to the 
//  dispinterface in the .ODL file.

// {0A529571-D119-4D9F-816D-2E921A951C86}
static const IID IID_IXClient =
{ 0xa529571, 0xd119, 0x4d9f, { 0x81, 0x6d, 0x2e, 0x92, 0x1a, 0x95, 0x1c, 0x86 } };

BEGIN_INTERFACE_MAP(CXClient, CPropertyPage)
	INTERFACE_PART(CXClient, IID_IXClient, Dispatch)
END_INTERFACE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CXClient message handlers

BOOL CXClient::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();

	/* msg list */	
	m_MsgList.InsertColumn(0, "Message",	LVCFMT_LEFT, 370);
	m_MsgList.InsertColumn(1, "Status",	LVCFMT_LEFT, 420);
	
	m_37_ApiCombo.AddString("XCATALOG_Open");
	m_37_ApiCombo.AddString("XCATALOG_Close");
	m_37_ApiCombo.AddString("XCATALOG_SetClient");
	m_37_ApiCombo.AddString("XCATALOG_GetClient");
	m_37_ApiCombo.AddString("XCATALOG_Lock");
	m_37_ApiCombo.AddString("XCATALOG_Unlock");
	m_37_ApiCombo.AddString("XCATALOG_GetNumItems");
	m_37_ApiCombo.AddString("XCATALOG_GetItem");
	m_37_ApiCombo.AddString("XCATALOG_GetIndex");
	m_37_ApiCombo.AddString("XCATALOG_AddItem");
	m_37_ApiCombo.AddString("XCATALOG_AddManualItem");
	m_37_ApiCombo.AddString("XCATALOG_AddItemFromRB");
	m_37_ApiCombo.AddString("XCATALOG_StartProcess");
	m_37_ApiCombo.AddString("XCATALOG_FinishProcess");
	m_37_ApiCombo.AddString("XCATALOG_FinishProcessAll");
    m_37_ApiCombo.AddString("XCATALOG_FreeProgramHandle");
    m_37_ApiCombo.AddString("XCATALOG_FilterSortType");
    m_37_ApiCombo.AddString("XCATALOG_FindFirstType");
    m_37_ApiCombo.AddString("XCATALOG_FindNextType");
    m_37_ApiCombo.AddString("XCATALOG_FindPrevType");
    m_37_ApiCombo.AddString("XCATALOG_SetFilterData");
    m_37_ApiCombo.AddString("XCATALOG_GetFilterData");
    m_37_ApiCombo.AddString("XCATALOG_FindById");
    m_37_ApiCombo.AddString("XCATALOG_FindByRef");
    m_37_ApiCombo.AddString("XCATALOG_FindByRefAll");
    m_37_ApiCombo.AddString("XCATALOG_FindByPropSubstring");
    m_37_ApiCombo.AddString("XCATALOG_FindRecordingByDest");
    m_37_ApiCombo.AddString("XCATALOG_GetPropertyInfo");
    m_37_ApiCombo.AddString("XCATALOG_SetPropData");
    m_37_ApiCombo.AddString("XCATALOG_SetPropString");
    m_37_ApiCombo.AddString("XCATALOG_SetPropNumber");
    m_37_ApiCombo.AddString("XCATALOG_SetPropBool");
    m_37_ApiCombo.AddString("XCATALOG_GetPropData");
    m_37_ApiCombo.AddString("XCATALOG_GetPropString");
    m_37_ApiCombo.AddString("XCATALOG_GetPropNumber");
    m_37_ApiCombo.AddString("XCATALOG_GetPropBool");
    m_37_ApiCombo.AddString("XCATALOG_IsPropInitialized");
    m_37_ApiCombo.AddString("XCATALOG_CopyProperties");
    m_37_ApiCombo.AddString("XCATALOG_CommitDeleteItem");
    m_37_ApiCombo.AddString("XCATALOG_DeleteAll");
    m_37_ApiCombo.AddString("XCATALOG_GetProgramSizeInPercentage");
    m_37_ApiCombo.AddString("XCATALOG_GetProgramSize");
    m_37_ApiCombo.AddString("XCATALOG_GetRealDuration");
    m_37_ApiCombo.AddString("XCATALOG_GetNumSamePPVItems");
    m_37_ApiCombo.AddString("XCATALOG_GetGuardTimeState");
    m_37_ApiCombo.AddString("XCATALOG_GetSubtotalSizeinKB");
    m_37_ApiCombo.AddString("XCATALOG_ApproxedFreeDisk");
    m_37_ApiCombo.AddString("XCATALOG_GetLastCopyIndex");
    m_37_ApiCombo.AddString("XCATALOG_CreateTestRecordings");
    m_37_ApiCombo.AddString("XCATALOG_SkipPointGetNum");
    m_37_ApiCombo.AddString("XCATALOG_SkipPointGet");
    m_37_ApiCombo.AddString("XCATALOG_SkipPointRemove");
    m_37_ApiCombo.AddString("XCATALOG_SkipPointAdd");
    m_37_ApiCombo.AddString("XCATALOG_SkipPointGetNext");	 
	m_37_ApiCombo.AddString("XCATALOG_SkipPointGetPrevious ");
   	m_37_ApiCombo.AddString("XRCM_FindJobs");
	m_37_ApiCombo.AddString("XRCM_GetTuneOptions");
	m_37_ApiCombo.AddString("XRCM_GetCatalogItemProgId");
 	m_37_ApiCombo.AddString("RCM_GetConflictHandle");
	m_37_ApiCombo.AddString("XRCM_GetConflictInfo");
	m_37_ApiCombo.AddString("RCM_ReleaseConflictHandle");
	m_37_ApiCombo.AddString("XRCM_IsResolved");
	m_37_ApiCombo.AddString("RCM_BeginConflictSession ");
 	m_37_ApiCombo.AddString("RCM_EndConflictSession ");
	m_37_ApiCombo.AddString("RCM_OpenQuery ");
	m_37_ApiCombo.AddString("RCM_CloseQuery ");
	m_37_ApiCombo.AddString("RCM_QueryGetNextJobs ");
 	m_37_ApiCombo.AddString("RCM_QueryGetNextSets ");
	m_37_ApiCombo.AddString("RCM_QueryGetPrevJobs ");
	m_37_ApiCombo.AddString("RCM_QueryGetPrevSets ");
	m_37_ApiCombo.AddString("RCM_QueryGetNumSets ");
 	m_37_ApiCombo.AddString("RCM_QueryGetNumJobs ");
	m_37_ApiCombo.AddString("RCM_UpdateResolution ");
	m_37_ApiCombo.AddString("RCM_ResetResolution ");
	m_37_ApiCombo.AddString("RCM_CommitResolution ");
 	m_37_ApiCombo.AddString("RCM_TestResolution ");
	m_37_ApiCombo.AddString("RCM_ResolutionIsJobCancelled ");
	m_37_ApiCombo.AddString("RCM_GetInitiatingJob ");
	m_37_ApiCombo.AddString("XSETUP_SetFavoriteAudioLanguage  ");
	m_37_ApiCombo.AddString("XSETUP_GetFavoriteAudioLanguage  ");
	m_37_ApiCombo.AddString("XSETUP_SetFavoriteSubtitleLanguage");  
	m_37_ApiCombo.AddString("XSETUP_GetFavoriteSubtitleLanguage "); 
	m_37_ApiCombo.AddString("XSETUP_SetClosedCaptions ");
	m_37_ApiCombo.AddString("XSETUP_GetClosedCaptions  ");
	m_37_ApiCombo.AddString("XSETUP_SetShowRedundantSubtitle ");
	m_37_ApiCombo.AddString("XSETUP_GetShowRedundantSubtitle  ");
	m_37_ApiCombo.AddString("XSETUP_SetTimeBeforeReminder  ");
	m_37_ApiCombo.AddString("XSETUP_GetTimeBeforeReminder  ");
	m_37_ApiCombo.AddString("XSETUP_SetDiskSizeLimit  ");
	m_37_ApiCombo.AddString("XSETUP_GetDiskSizeLimit  ");
	m_37_ApiCombo.AddString("XSETUP_SetDefaultAverageBitrate  ");
	m_37_ApiCombo.AddString("XSETUP_GetDefaultAverageBitrate  ");
	m_37_ApiCombo.AddString("XSETUP_SetAllowedLatency  ");
	m_37_ApiCombo.AddString("XSETUP_GetAllowedLatency  ");
	m_37_ApiCombo.AddString("XSETUP_SetDeletionMode  ");
	m_37_ApiCombo.AddString("XSETUP_GetDeletionMode  ");
	m_37_ApiCombo.AddString("XSETUP_SetLedMode  ");
	m_37_ApiCombo.AddString("XSETUP_GetLedMode  ");
	m_37_ApiCombo.AddString("XSETUP_GetLastPlayedProg  ");
	m_37_ApiCombo.AddString("XSETUP_SetEndRecordGuardTime  ");
	m_37_ApiCombo.AddString("XSETUP_GetEndRecordGuardTime  ");
	m_37_ApiCombo.AddString("XSETUP_SetStartRecordGuardTime "); 
	m_37_ApiCombo.AddString("XSETUP_GetStartRecordGuardTime  ");
	m_37_ApiCombo.AddString("XSETUP_SetGracePeriod  ");
	m_37_ApiCombo.AddString("XSETUP_GetGracePeriod  ");
	m_37_ApiCombo.AddString("XSETUP_SetReviewBufferDuration  ");
	m_37_ApiCombo.AddString("XSETUP_GetReviewBufferDuration  ");
	m_37_ApiCombo.AddString("XSETUP_SetNumAvailableTuners  ");
	m_37_ApiCombo.AddString("XSETUP_GetNumAvailableTuners  ");
	m_37_ApiCombo.AddString("XSETUP_SetMWConfig  ");
	m_37_ApiCombo.AddString("XSETUP_GetMWConfig  ");
	m_37_ApiCombo.AddString("XPVR_SetEnabled ");
	m_37_ApiCombo.AddString("XPVR_GetEnabled ");
	m_37_ApiCombo.AddString("XPVR_StopCurrentRecording");
	m_37_ApiCombo.AddString("XPVR_GetProgramInfo");
	m_37_ApiCombo.AddString("XPVR_GetXconnConnId");
	m_37_ApiCombo.AddString("XPVR_QueryStreamComponent");
	m_37_ApiCombo.AddString("XPVR_GetXconnInfo");
	m_37_ApiCombo.AddString("XPVR_FindXconnByDest");
	m_37_ApiCombo.AddString("XPVR_StartPlay");
	m_37_ApiCombo.AddString("XPVR_StartPlayEx");
	m_37_ApiCombo.AddString("XPVR_StopPlay");
	m_37_ApiCombo.AddString("XPVR_SetSpeed");
	m_37_ApiCombo.AddString("XPVR_GetSpeed");
	m_37_ApiCombo.AddString("XPVR_SetPosition");
	m_37_ApiCombo.AddString("XPVR_GetPosition");
	m_37_ApiCombo.AddString("XPVR_GetRecordTime");
	m_37_ApiCombo.AddString("XPVR_GetPlayInterruptionReason");
	m_37_ApiCombo.AddString("XPVR_StartLive");
	m_37_ApiCombo.AddString("XPVR_StopLiveViewing");
	m_37_ApiCombo.AddString("XPVR_StopLiveOnDestination");
	m_37_ApiCombo.AddString("XPVR_GetLiveXconnection");
	m_37_ApiCombo.AddString("XPVR_GetLiveTuner");
	m_37_ApiCombo.AddString("XPVR_GetTuningState");
	m_37_ApiCombo.AddString("XPVR_RB_StartReviewBuffer  ");
	m_37_ApiCombo.AddString("XPVR_RB_StopReviewBuffer");
	m_37_ApiCombo.AddString("XPVR_RB_GetReviewBufferInfo");
	m_37_ApiCombo.AddString("XPVR_RB_StartPlayReviewBuffer");
	m_37_ApiCombo.AddString("XPVR_IsInReviewBufferDepth");
	m_37_ApiCombo.AddString("XPVR_AddDestinationClient ");
	m_37_ApiCombo.AddString("XPVR_RemoveDestinationClient ");
	m_37_ApiCombo.AddString("XPVR_GetDestinationClients ");
	m_37_ApiCombo.AddString("XPVR_GetClientDestinations ");
	m_37_ApiCombo.AddString("XCLIENT_Add ");
	m_37_ApiCombo.AddString("XCLIENT_Delete ");
	m_37_ApiCombo.AddString("XCLIENT_FindByName ");
	m_37_ApiCombo.AddString("XCLIENT_Open ");
	m_37_ApiCombo.AddString("XCLIENT_Close ");
	m_37_ApiCombo.AddString("XCLIENT_IsOpen ");
	m_37_ApiCombo.AddString("XCLIENT_SetPropNumber ");
	m_37_ApiCombo.AddString("XCLIENT_GetPropNumber ");
	m_37_ApiCombo.AddString("XCLIENT_SetPropString ");
	m_37_ApiCombo.AddString("XCLIENT_GetPropString ");
	m_37_ApiCombo.AddString("XCLIENT_SetPropData ");
	m_37_ApiCombo.AddString("XCLIENT_GetPropData ");
	m_37_ApiCombo.AddString("XCLIENT_Lock ");
	m_37_ApiCombo.AddString("XCLIENT_Unlock"); 
	m_37_ApiCombo.AddString("XCLIENT_GetPropertyInfo  ");
	m_37_ApiCombo.AddString("XCLIENT_SendNotification ");
	m_37_ApiCombo.AddString("XQUOTA_GetMaxSizeInKB ");
	m_37_ApiCombo.AddString("XQUOTA_GetFreeSizeInKB ");
	m_37_ApiCombo.AddString("XQUOTA_GetUsedSizeInKB ");
	m_37_ApiCombo.AddString("XQUOTA_GetMaxSizeInSeconds ");
	m_37_ApiCombo.AddString("XQUOTA_GetFreeSizeInSeconds ");
	m_37_ApiCombo.AddString("XQUOTA_GetUsedSizeInSeconds ");
	m_37_ApiCombo.AddString("XKEYWORDS_Open  ");
	m_37_ApiCombo.AddString("XKEYWORDS_Close  ");
	m_37_ApiCombo.AddString("XKEYWORDS_AddKeyword  ");
	m_37_ApiCombo.AddString("XKEYWORDS_DeleteKeyword");  
	m_37_ApiCombo.AddString("XKEYWORDS_GetKeyword  ");
	m_37_ApiCombo.AddString("XKEYWORDS_SetFilterSortData ");
	m_37_ApiCombo.AddString("XKEYWORDS_FindNextInView  ");
	m_37_ApiCombo.AddString("XUTIL_DiskSizeInSeconds");
	m_37_ApiCombo.AddString("XUTIL_DiskUsedSizeInSeconds");
	m_37_ApiCombo.AddString("XUTIL_DiskFreeSizeInSeconds");
	m_37_ApiCombo.AddString("XUTIL_DiskSizeInKB  ");
	m_37_ApiCombo.AddString("XUTIL_DiskFreeSizeInKB  ");
	m_37_ApiCombo.AddString("XUTIL_DiskUsedSizeInKB  ");
	m_37_ApiCombo.AddString("XUTIL_DiskFormat ");
	m_37_ApiCombo.AddString("XUTIL_GetCaHandleByCaServiceId");
	m_37_ApiCombo.AddString("XUTIL_GetVersionString");
	m_37_ApiCombo.AddString("XUTIL_DiskCleanUp ");
	m_37_ApiCombo.AddString("XUTIL_Delay ");
	m_37_ApiCombo.AddString("XUTIL_XTV_Term ");
	m_37_ApiCombo.AddString("XCONFLICT_Check ");
	m_37_ApiCombo.AddString("XCONFLICT_Open ");
	m_37_ApiCombo.AddString("XCONFLICT_Close ");
	m_37_ApiCombo.AddString("XCONFLICT_IsResolved ");
	m_37_ApiCombo.AddString("XCONFLICT_GetCatalog ");
	m_37_ApiCombo.AddString("XCONFLICT_GetProgramId");  
	m_37_ApiCombo.AddString("XPVR_GetCurrentStream");
	m_37_ApiCombo.AddString("XPVR_GetProgramId");
	m_37_ApiCombo.AddString("XPVR_GetConnId");
	m_37_ApiCombo.AddString("XPVR_QueryMWInfo");
	m_37_ApiCombo.AddString("XPVR_ConfigLiveViewing");
	m_37_ApiCombo.AddString("XPVR_StartReviewBuffer");
	m_37_ApiCombo.AddString("XPVR_StopReviewBuffer");
	m_37_ApiCombo.AddString("XPVR_GetReviewBufferInfo");
	m_37_ApiCombo.AddString("XPVR_GetSaveRB_NumItems");
	m_37_ApiCombo.AddString("XPVR_StartPlayReviewBuffer");
	m_37_ApiCombo.AddString("XPVR_IsXconUsedByReviewBuffer");
	m_37_ApiCombo.AddString("XUTIL_Restart");

	propsCombo = NULL;
	isPropsCombo = false;

	typesCombo = NULL;
	isTypesCombo = false;

	queryTypesCombo = NULL;
	isQueryTypesCombo = false;
	
	resolutionCombo = NULL;
	isResolutionCombo = false;
	
	conflictCombo = NULL;
	isConflictCombo = false;
	
	outList = NULL;
	isOutList = false;


	/* setup */
	delModeCombo = NULL;
	ledModeCombo = NULL;

	isDelModeCombo = false;
	isLedModeCombo = false;
		
	/* keywords */
	keywordsTblCombo = NULL;
	isKeywordsTblCombo = false;

	m_Call.EnableWindow(TRUE);

	m_37_ApiCombo.SetCurSel(0);
	OnSelchange37ApisCombo();

	UpdateData(FALSE);

	return TRUE;
}

/*------------------------------------------------------------------*/
void CXClient::OnButtonCall() 
{	
	XSTATUS					status;	
	XCLIENT_ID				clientId, clientIds[XPVR_MAX_DESTINATION_XCLIENTS];
	CString					str, str2, str3, str4, str5, str6, str7, str8, logStr, msgStr;
	char					strVal[256], clientName[256], outStr[8], outStr2[8], outStr3[8], outStr4[8];
	int						i, dest, numDest, val, numItemsFound, numClients;
	XCLIENT_NOTIFY_TYPE		notifyType;
	XLOCATOR				xDec, dests[XPVR_MAX_DESTINATION_XCLIENTS];
	XCLIENT_PROP			prop;	
	XUCHAR					dataBuf[XCLIENT_APP_DATA_CACHED_LEN];
	XDATA					xdata, xdata2;
	XCDATA					xcdata;
	XPROP_TYPE				propType;
	XCATHANDLE				catHandle;
	XLOCATOR_EVENT			eventLoc;
	MW_EVENT_REF			eventRef;
	XTIME					xtime;	
	XBOOKING_STRATEGY		strategy;
	XBOOL					validEvent, addDeleted, removeBooked, doCommit, isOpen, on;
	XPROGHANDLE				progHandle, newProgHandle;
	XPROGHANDLE				progHandles[XCATALOG_MAX_SAME_REF_ITEMS];
	XUSHORT					channelKey, eventId, numItems;
	XULONG					index, data, numVal, items, numEntries, progSize, duration, time, value, numRecords, recSize, quotaType, fileType,  numTuners, bitrate;
	XLONG					point, speed, position;
	XUCHAR					size, lastIndex, eventPrefix[2], filePrefix[2];
	XDURATION				progDuration, offset;
	XRECORD_MAN_FREQUENCY	frequency;
	XFILTER_FUNC_TYPE		filter;
	XSORT_FUNC_TYPE			sort;
	XPROGRAM_ID				progId;
	XCATALOG_PROP			propNum;
	XEVENT_STATUS			eventStatus;
	XCATALOG_SUBSTRING_SEARCH_FLAGS	flags;
	XCATALOG_COPY_PROP_OPTIONS		options;
	XCATALOG_GUARD_TIME		gt;
	XLOCATOR				*destLoc;
	XBOOL					onlyIfResolved, isResolved, exists;
	XULONG					session;		
	XDEL_MODE				delMode;
	XLED_MODE				ledMode;
	XSTOP_MODE				stopMode;
	XPVR_ENABLED_INFO		enabledInfo;
	XPVR_PROGRAM_INFO		progInfo;
	XCONNECTION				xcon1, xcon2;
	MW_STREAM_COMPONENT_REF streamRef;
	MW_STREAM_COMPONENT_DATA streamData;
	XPVR_XCON_INFO			xconInfo;
	XCONNECTION				xcons[XPVR_MAX_DESTINATION_XCONNECTIONS];
	XRECORD_REASON			reason;
	XPVR_LIVE_CONFIG		liveConfig;
	MWARE_TIME				mwtime;
	XPVR_TUNING_STATE		tuningState;
	XPVR_RB_CONFIG			rbConfig;
	XPVR_RB_HANDLE			rbHandle;
	XPVR_RB_INFO			rbInfo;
	XUCHAR					versionString[128];
	XQUOTA_ID				xquotaId;
	XKEYWORDS_TABLE			keywordsTable;
	XKEYWORDS_HANDLE		keywordsHndl;
    XCHAR					keywordsName[32];
	XKEYWORDS_KEY			keywordsKey;
	XPOSITION_OFFSET		origin;
	XRCM_CONFLICT_HANDLE	confHandle ;
	XRCM_SESSION_HANDLE		sessionHandle ;
	XRCM_QUERY_HANDLE		queryHandle;
	XRCM_CONFLICT_INFO		confInfo;
	XRCM_JOB_SET			jobSet;
	XRCM_JOB_HANDLE			jobHandle;
	XRCM_RESOLUTION_ACTION	resAction;
	XRCM_CANCEL_INFO		cancelInfo;
	XRCM_JOB_SEARCH_DATA	searchData;
	int						paramId, maxSets, numSets, numJobs, setIndex, numJob;


	str = str2 = str3 = str4 = str5 = str6 = str7 = str8 = "";

	switch(m_37_ApiCombo.GetCurSel())
	{	
	case (CATALOG_Open):		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		if ( str == "" || str2 =="" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		strcpy(strVal, str2);

		status = XCATALOG_Open(&catHandle, (XUCHAR*)strVal);
		logStr.Format("XCATALOG_Open: cat handle [%d], cat name [%s]", catHandle, (XUCHAR*)strVal);
		XTESTAPP_LOG(logStr, status);		
		Add37Msg(logStr, status);	
		logStr.Format("%d", catHandle);
		editParams[0]->SetWindowText(logStr);
		break;

	case (CATALOG_Close):
		editParams[0]->GetWindowText(str);
		if ( str == "" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		status = XCATALOG_Close(catHandle);
		logStr.Format("XCATALOG_Close: cat handle [%d]", catHandle);
		XTESTAPP_LOG(logStr, status);		
		Add37Msg(logStr, status);
		break;

	case (CATALOG_SetClient):
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		if ( str == "" || str2 =="" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		clientId = atoi(str2);
		status = XCATALOG_SetClient(catHandle, clientId);
		logStr.Format("XCATALOG_SetClient: cat handle [%d], client id [%d]", catHandle, clientId);
		XTESTAPP_LOG(logStr, status);		
		Add37Msg(logStr, status);
		break;

	case (CATALOG_GetClient):
		editParams[0]->GetWindowText(str);
		if ( str == "" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		status = XCATALOG_GetClient(catHandle, &clientId);
		logStr.Format("XCATALOG_GetClient: cat handle [%d], client id [%d]", catHandle, clientId);
		XTESTAPP_LOG(logStr, status);		
		Add37Msg(logStr, status);
		editParams[1]->SetWindowText(itoa(clientId, outStr, 10));
		break;

	case (CATALOG_Lock):
	
		editParams[0]->GetWindowText(str);
		if ( str == "" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		status = XCATALOG_Lock(catHandle);
		logStr.Format("XCATALOG_Lock: cat handle [%d]", catHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);
		break;

	case (CATALOG_Unlock):
		editParams[0]->GetWindowText(str);
		if ( str == "" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		status = XCATALOG_Unlock(catHandle);
		logStr.Format("XCATALOG_Unlock: cat handle [%d]", catHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		break;

	case (CATALOG_GetNumItems):
		
		editParams[0]->GetWindowText(str);
		if ( str == "" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		status = XCATALOG_GetNumItems(catHandle, &numEntries);
		logStr.Format("XCATALOG_GetNumItems: cat handle [%d], num entries [%d]", catHandle, numEntries);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		

		editParams[1]->SetWindowText(itoa(numEntries, outStr, 10));
		break;

	case (CATALOG_GetItem):

		editParams[0]->GetWindowText(str);
		editParams[2]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;
		catHandle = (XCATHANDLE)atoi(str);
		index = atoi(str2);
		status = XCATALOG_GetItem(catHandle, &progHandle, index);
		logStr.Format("XCATALOG_GetItem: cat handle [%d], prog handle [%d], index [%d]", catHandle, progHandle, index);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		
		editParams[1]->SetWindowText(itoa(progHandle, outStr, 10));

		break;

	case (CATALOG_GetIndex):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		if ( str == "" || str2 == "" )
			return;
	
		catHandle = (XCATHANDLE)atoi(str);
		progHandle = (XPROGHANDLE)atoi(str2);
		status = XCATALOG_GetIndex(catHandle, progHandle, &index);
		logStr.Format("XCATALOG_GetIndex: cat handle [%d]", catHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);	
		
		if (status != XSTATUS_OK)
			break;
		else
			editParams[2]->SetWindowText(itoa(index, outStr, 10));

		break;

	case (CATALOG_AddItem):

		editParams[0]->GetWindowText(str);
		editParams[2]->GetWindowText(str2);
		editParams[3]->GetWindowText(str3);
		editParams[4]->GetWindowText(str4);
		editParams[5]->GetWindowText(str5);
		editParams[6]->GetWindowText(str6);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" || str5 == "" || str6 == "")
			return;

		catHandle = (XCATHANDLE)atoi(str);
		eventId = atoi(str2);
		channelKey = atoi(str3);
		time = atoi(str4);
		duration = atoi(str5);
		strategy = (XBOOKING_STRATEGY)atoi(str6);

		xtime.time = time;
		xtime.milli = 0;
		
		MW_EVENT_REF_WRAPPER(channelKey, 2, 0, eventId, 0, 0, xtime, &eventRef);

		status = XMW_LOCATOR_EVENT_Make(XTRUE, eventRef, &eventLoc);
		logStr.Format("XMW_LOCATOR_EVENT_Make: is event valid [XTRUE], channel key [%d], time [%d]", channelKey, xtime.time);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

        status = XCATALOG_AddItem(catHandle, &progHandle, &eventLoc, &xtime, duration, strategy);                    
		logStr.Format("XCATALOG_AddItem: catHandle [%d], prog handle [%d], channel key [%d], event id [%d], time [%d], duration [%d], strategy [%d]", catHandle, progHandle, channelKey, eventId, xtime.time, duration, strategy);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

 		editParams[1]->SetWindowText(itoa(progHandle, outStr, 10));
		break;

	case (CATALOG_AddManualItem):

		editParams[0]->GetWindowText(str);
		editParams[2]->GetWindowText(str2);
		editParams[3]->GetWindowText(str3);
		editParams[4]->GetWindowText(str4);
		editParams[5]->GetWindowText(str5);
		editParams[6]->GetWindowText(str6);
		editParams[7]->GetWindowText(str7);

		if ( str == "" || str2 == "" || str3 == "" || str4 == "" || str5 == "" || str6 == "" || str7 == "")
			return;
	
		catHandle = (XCATHANDLE)atoi(str);
		eventId = atoi(str2);
		channelKey = atoi(str3);
		time = atoi(str4);
		duration = atoi(str5);
		strategy = (XBOOKING_STRATEGY)atoi(str6);
		frequency = (XRECORD_MAN_FREQUENCY)atoi(str7);

		xtime.time = time;
		xtime.milli = 0;
		
		MW_EVENT_REF_WRAPPER(channelKey, 2, 0, eventId, 0, 0, xtime, &eventRef);

		status = XMW_LOCATOR_EVENT_Make(XTRUE, eventRef, &eventLoc);
		logStr.Format("XMW_LOCATOR_EVENT_Make: is event valid [XTRUE], channel key [%d], time [%d]", channelKey, xtime.time);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		status = XCATALOG_AddManualItem(catHandle, &progHandle,&eventLoc, &xtime, duration, strategy, frequency);
		logStr.Format("XCATALOG_AddItem: catHandle [%d], prog handle [%d], channel key [%d], event id [%d], time [%d], duration [%d], strategy [%d], frequency [%d]", catHandle, progHandle, channelKey, eventId, xtime.time, duration, strategy, frequency);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

 		editParams[1]->SetWindowText(itoa(progHandle, outStr, 10));

		break;

	case (CATALOG_AddItemFromRB):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		if ( str == "" || str2 == "" )
			return;
		
		catHandle = (XCATHANDLE)atoi(str);
		progHandle = (XPROGHANDLE)atoi(str2);

		status = XCATALOG_AddItemFromRB(catHandle, progHandle, &newProgHandle);
		logStr.Format("XCATALOG_AddItemFromRB: catHandle [%d], prog handle [%d], new prog handle [%d]", catHandle, progHandle, newProgHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		editParams[2]->SetWindowText(itoa(newProgHandle, outStr, 10));
		
		break;

	case (CATALOG_StartProcess):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		if ( str == "" || str2 == "" )
			return;
		
		catHandle = (XCATHANDLE)atoi(str);
		progHandle = (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_StartProcess(catHandle, progHandle);
		logStr.Format("XCATALOG_StartProcess: catHandle [%d], prog handle [%d]", catHandle, progHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		break;

	case (CATALOG_FinishProcess):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		doCommit		= (XBOOL)atoi(str3);

		status = XCATALOG_FinishProcess(catHandle, progHandle, doCommit);
		logStr.Format("XCATALOG_FinishProcess: cat handle [%d], prog handle [%d], do commit [%d]", catHandle, progHandle, doCommit);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		break;

	case (CATALOG_FinishProcessAll):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);		
		if ( str == "" || str2 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		doCommit		= (XBOOL)atoi(str2);

		status = XCATALOG_FinishProcessAll(catHandle, doCommit);
		logStr.Format("XCATALOG_FinishProcessAll: cat handle [%d], do commit [%d]", catHandle, doCommit);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);
		break;

	case (CATALOG_FreeProgramHandle):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);		
		if ( str == "" || str2 == "" )
			return;

		catHandle  = (XCATHANDLE)atoi(str);
		progHandle = (XPROGHANDLE)atoi(str2);
		 
		status = XCATALOG_FreeProgramHandle(catHandle, progHandle);
		logStr.Format("XCATALOG_FreeProgramHandle: cat handle [%d], prog handle [%d]", catHandle, progHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		break;

	case (CATALOG_FilterSortType):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);		
		editParams[2]->GetWindowText(str3);		
		if ( str == "" || str2 == "" || str3 == "")
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		filter		= (XFILTER_FUNC_TYPE)atoi(str2);
		sort		= (XSORT_FUNC_TYPE)atoi(str3);

		status = XCATALOG_FilterSortType(catHandle, filter, sort);
		logStr.Format("XCATALOG_FilterSortType: cat handle [%d], filter [%d], sort [%d]", catHandle, filter, sort);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		break;

	case (CATALOG_FindFirstType):
			
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);		
		
		if ( str == "" || str2 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		sort		= (XSORT_FUNC_TYPE)atoi(str2);

		status = XCATALOG_FindFirstType(catHandle, sort, &progHandle);
		logStr.Format("XCATALOG_FindFirstType: cat handle [%d], sort [%d], prog handle[%d]", catHandle, sort, progHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		

		editParams[2]->SetWindowText(itoa(progHandle, outStr, 10));		
		break;

	case (CATALOG_FindNextType):
			
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);		
		editParams[2]->GetWindowText(str3);		
		
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		sort		= (XSORT_FUNC_TYPE)atoi(str2);
		progHandle	= (XPROGHANDLE)atoi(str3);
	
		status = XCATALOG_FindNextType(catHandle, sort, progHandle, &newProgHandle);
		logStr.Format("XCATALOG_FindFirstType: cat handle [%d], sort [%d], prog handle[%d], new prog handle [%d]", catHandle, sort, progHandle, newProgHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		

		editParams[3]->SetWindowText(itoa(newProgHandle, outStr, 10));
		break;

	case (CATALOG_SetFilterData):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);		
				
		if ( str == "" || str2 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		data		= atoi(str2);

		status = XCATALOG_SetFilterData(catHandle, data);
		logStr.Format("XCATALOG_SetFilterData: cat handle [%d], data [%d]", catHandle, data);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		break;

	case (CATALOG_GetFilterData):
		
		editParams[0]->GetWindowText(str);
						
		if ( str == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		status = XCATALOG_GetFilterData(catHandle, &data);
		logStr.Format("XCATALOG_GetFilterData: cat handle [%d], data [%d]", catHandle, data);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		
		editParams[1]->SetWindowText(itoa(data, outStr, 10));
		break;

	case (CATALOG_FindById):
		
		editParams[0]->GetWindowText(str);
		editParams[2]->GetWindowText(str2);

		if ( str == "" || str2 == "")
			return;
		
		catHandle = (XCATHANDLE)atoi(str);
		progId = (XPROGRAM_ID)atoi(str2);

		status = XCATALOG_FindById(catHandle, &progHandle, progId);
		logStr.Format("XCATALOG_GetFilterData: cat handle [%d], prog handle [%d], prog id [%d]", catHandle, progHandle, progId);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		

		editParams[1]->SetWindowText(itoa(progHandle, outStr, 10));
		break;

	case (CATALOG_FindByRef):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		editParams[4]->GetWindowText(str5);


		if ( str == "" || str2 == "" || str3 == "" || str4 == "" || str5 == "")
			return;
		
		catHandle = (XCATHANDLE)atoi(str);
		progId = (XPROGRAM_ID)atoi(str2);
		eventId = atoi(str3);
		channelKey = atoi(str4);
		time = atoi(str5);

		xtime.time = time;
		xtime.milli = 0;
		
		MW_EVENT_REF_WRAPPER(channelKey, 2, 0, eventId, 0, 0, xtime, &eventRef);

		status = XMW_LOCATOR_EVENT_Make(XTRUE, eventRef, &eventLoc);
		logStr.Format("XMW_LOCATOR_EVENT_Make: is event valid [XTRUE], channel key [%d], time [%d]", channelKey, xtime.time);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		status = XCATALOG_FindByRef(catHandle, &progHandle, &eventLoc, &xtime);
		logStr.Format("XCATALOG_FindByRef: cat handle [%d], prog handle [%d], time [%d]", catHandle, progHandle, xtime.time);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		editParams[1]->SetWindowText(itoa(progHandle, outStr, 10));
		break;

	case (CATALOG_FindByRefAll):
	
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
			return;
				
		catHandle = (XCATHANDLE)atoi(str);
		
		eventId = atoi(str2);
		channelKey = atoi(str3);
		time = atoi(str4);

		xtime.time = time;
		xtime.milli = 0;
		
		MW_EVENT_REF_WRAPPER(channelKey, 2, 0, eventId, 0, 0, xtime, &eventRef);

		status = XMW_LOCATOR_EVENT_Make(XTRUE, eventRef, &eventLoc);
		logStr.Format("XMW_LOCATOR_EVENT_Make: is event valid [XTRUE], channel key [%d], time [%d]", channelKey, xtime.time);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		status = XCATALOG_FindByRefAll(catHandle,&eventLoc, &xtime, &val, progHandles);
		logStr.Format("XCATALOG_FindByRefAll: cat handle [%d], time [%d]", catHandle, xtime.time);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		editParams[5]->SetWindowText(itoa(val, outStr, 10));

		break;

	case (CATALOG_FindByPropSubstring):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		editParams[4]->GetWindowText(str5);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" || str5 == "")
			return;
		
		catHandle = (XCATHANDLE)atoi(str);
		propNum = (XCATALOG_PROP)atoi(str2);
		strcpy(strVal, str3);
		progHandle = (XPROGHANDLE)atoi(str4);
		flags = (XCATALOG_SUBSTRING_SEARCH_FLAGS)atoi(str5);

		status = XCATALOG_FindByPropSubstring(catHandle, &progHandle, propNum, (XUCHAR*)strVal, progHandle, flags);
		logStr.Format("XCATALOG_FindByPropSubstring: cat handle [%d], progHandle [%d], prop num [%d], str [%s], prog handle [%d], flags [%d]", catHandle, progHandle, propNum, strVal, progHandle, flags);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);

		editParams[1]->SetWindowText(itoa(progHandle, outStr, 10));
		break;

	case(CATALOG_FindRecordingByDest):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		
		if ( str == "" || str2 == "" )
			return;

		catHandle = (XCATHANDLE)atoi(str);

		status = XMW_LOCATOR_MakeDecoder(atoi(str2), &xDec);
		msgStr.Format("XMW_LOCATOR_MakeDecoder: dest [%d]", atoi(str));
		Add37Msg(logStr, status);
		XTESTAPP_LOG(logStr, status);

		status = XCATALOG_FindRecordingByDest(catHandle, &xDec, &val, progHandles);
        msgStr.Format("XCATALOG_FindRecordingByDest: catHandle [%d], dest [%d]", catHandle, atoi(str2));
    	Add37Msg(logStr, status);
	    XTESTAPP_LOG(logStr, status);
     
		break;


	case (CATALOG_GetPropertyInfo):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		
		if ( str == "" || str2 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		propNum = (XCATALOG_PROP)atoi(str2);

		status = XCATALOG_GetPropertyInfo(catHandle, propNum, &numItems, &propType);
		logStr.Format("XCATALOG_GetPropertyInfo: cat handle [%d], prop num [%d], num items [%d], prop type [%d]", catHandle, propNum, numItems, propType);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 

		editParams[2]->SetWindowText(itoa(numItems, outStr, 10));
		editParams[3]->SetWindowText(itoa(propType, outStr, 10));
		break;

	case (CATALOG_SetPropData):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
	//	xcdata		= (XCDATA)atoi(str4);

		status = XCATALOG_SetPropData(catHandle, progHandle, propNum, &xcdata);
        logStr.Format("XCATALOG_SetPropData: cat handle [%d], prog handle [%d], prop num [%d], xcdata [%d]", catHandle, progHandle, propNum, xcdata);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		break;

	case (CATALOG_SetPropString):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		strcpy(strVal, str4);

		status = XCATALOG_SetPropString(catHandle, progHandle, propNum, (XUCHAR*)strVal);
		logStr.Format("XCATALOG_SetPropString: cat handle [%d], prog handle [%d], prop num [%d], string [%s]", catHandle, progHandle, propNum, strVal);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		break;

	case (CATALOG_SetPropNumber):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		val			= atoi(str4);

		status = XCATALOG_SetPropNumber(catHandle, progHandle, propNum, val);
		logStr.Format("XCATALOG_SetPropNumber: cat handle [%d], prog handle [%d], prop num [%d], number [%d]", catHandle, progHandle, propNum, val);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 		

		break;

	case (CATALOG_SetPropBool):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
		editParams[3]->GetWindowText(str4);
		
		if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		val			= atoi(str4);

		status = XCATALOG_SetPropBool(catHandle, progHandle, propNum, (XBOOL)val);
		logStr.Format("XCATALOG_SetPropBool: cat handle [%d], prog handle [%d], prop num [%d], value [%d]", catHandle, progHandle, propNum, val);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		break;

	case (CATALOG_GetPropData):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
				
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		
		status = XCATALOG_GetPropData(catHandle, progHandle, propNum, &xdata);
        logStr.Format("XCATALOG_GetPropData: cat handle [%d], prog handle [%d], prop num [%d], data [%d]", catHandle, progHandle, propNum, xdata);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		
//		editParams[4]->SetWindowText(itoa(xdata, outStr, 10));		
		break;

	case (CATALOG_GetPropString):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
				
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		
		status = XCATALOG_GetPropString(catHandle, progHandle, propNum, (XUCHAR*)strVal);
		logStr.Format("XCATALOG_GetPropString: cat handle [%d], prog handle [%d], prop num [%d], string [%s]", catHandle, progHandle, propNum, strVal);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		
		editParams[4]->SetWindowText(strVal);			
		break;

	case (CATALOG_GetPropNumber):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
				
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		
		status = XCATALOG_GetPropNumber(catHandle, progHandle, propNum, &numVal);
		logStr.Format("XCATALOG_GetPropNumber: cat handle [%d], prog handle [%d], prop num [%d], value [%d]", catHandle, progHandle, propNum, numVal);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		
		editParams[4]->SetWindowText(itoa(numVal, outStr, 10));		
		break;

	case (CATALOG_GetPropBool):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
				
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);
		
		status = XCATALOG_GetPropBool(catHandle, progHandle, propNum, (XBOOL*)&val);
		logStr.Format("XCATALOG_GetPropBool: cat handle [%d], prog handle [%d], prop num [%d], value [%d]", catHandle, progHandle, propNum, val);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		
		editParams[4]->SetWindowText(itoa(val, outStr, 10));
		break;

	case (CATALOG_IsPropInitialized):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);
				
		if ( str == "" || str2 == "" || str3 == "" )
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		propNum		= (XCATALOG_PROP)atoi(str3);

		status = XCATALOG_IsPropInitialized(catHandle, progHandle, propNum, (XBOOL*)&val);
		logStr.Format("XCATALOG_IsPropInitialized: cat handle [%d], prog handle [%d], prop num [%d], is initialized [%d]", catHandle, progHandle, propNum, val);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		
		editParams[4]->SetWindowText(itoa(val, outStr, 10));
		break;

	case(CATALOG_CopyProperties):
	 //TODO
		break;

	case (CATALOG_CommitDeleteItem):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_CommitDeleteItem(catHandle, progHandle);
		logStr.Format("XCATALOG_CommitDeleteItem: cat handle [%d], prog handle [%d]", catHandle, progHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		break;

	case (CATALOG_DeleteAll):

		editParams[0]->GetWindowText(str);
		
		if ( str == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		
		status = XCATALOG_DeleteAll(catHandle);
		logStr.Format("XCATALOG_DeleteAll: cat handle [%d]", catHandle);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 
		break;

	case (CATALOG_GetProgramSizeInPercentage):
	
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_GetProgramSizeInPercentage(catHandle, progHandle, &size);
		logStr.Format("XCATALOG_GetProgramSizeInPercentage: cat handle [%d], prog handle [%d], size [%d]", catHandle, progHandle, size);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);            

		editParams[2]->SetWindowText(itoa(size, outStr, 10));
		break;

	case (CATALOG_GetProgramSize):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);

		status = XCATALOG_GetProgramSize(catHandle, progHandle, &progSize);
		logStr.Format("XCATALOG_GetProgramSize: cat handle [%d], prog handle [%d], prog size [%d]", catHandle, progHandle, progSize);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);            

		editParams[2]->SetWindowText(itoa(progSize, outStr, 10));
		break;

	case (CATALOG_GetRealDuration):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_GetRealDuration(catHandle, progHandle, &progDuration);
        logStr.Format("XCATALOG_GetRealDuration: cat handle [%d], prog handle [%d], duration [%d]", catHandle, progHandle, progDuration);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[2]->SetWindowText(itoa(progDuration, outStr, 10));
		break;

	case (CATALOG_GetNumSamePPVItems):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_GetNumSamePPVItems (catHandle, progHandle, &items);
        logStr.Format("XCATALOG_GetNumSamePPVItems : cat handle [%d], prog handle [%d], num items [%d]", catHandle, progHandle, items);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[2]->SetWindowText(itoa(items, outStr, 10));
		break;

	case (CATALOG_GetGuardTimeState):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_GetGuardTimeState (catHandle, progHandle, &gt);
        logStr.Format("XCATALOG_GetGuardTimeState : cat handle [%d], prog handle [%d], guard time [%d]", catHandle, progHandle, gt);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[2]->SetWindowText(itoa(gt, outStr, 10));
		break;

	case (CATALOG_GetSubtotalSizeinKB):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str == "" || str2 == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		progHandle		= (XPROGHANDLE)atoi(str2);
		
		status = XCATALOG_GetSubtotalSizeinKB (catHandle, progHandle, &progSize);
        logStr.Format("XCATALOG_GetSubtotalSizeinKB: cat handle [%d], prog handle [%d], size [%d]", catHandle, progHandle, progSize);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[2]->SetWindowText(itoa(progSize, outStr, 10));
		break;

	case (CATALOG_ApproxedFreeDisk):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);

		if ( str == "" || str2 == "" || str3 == "")
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		addDeleted		= (XBOOL)atoi(str2);
		removeBooked	= (XBOOL)atoi(str3);
		
		status = XCATALOG_ApproxedFreeDisk(catHandle, addDeleted, removeBooked, &progSize);
        logStr.Format("XCATALOG_ApproxedFreeDisk: cat handle [%d], add deleted [%d], remove booked [%d], size [%d]", catHandle, addDeleted, removeBooked, progSize);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[3]->SetWindowText(itoa(progSize, outStr, 10));
		break;

	case (CATALOG_GetLastCopyIndex):
		
		editParams[0]->GetWindowText(str);
	
		if ( str == "" )
			return;

		catHandle		= (XCATHANDLE)atoi(str);
		
		status = XCATALOG_GetLastCopyIndex(catHandle, &lastIndex);
        logStr.Format("XCATALOG_GetLastCopyIndex: cat handle [%d], last index [%d]", catHandle, lastIndex);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[1]->SetWindowText(itoa(lastIndex, outStr, 10));
		break;

	case(CATALOG_CreateTestRecordings):
		//TODO
		break;


	case (CATALOG_SkipPointGetNum):

		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);

		if ( str =="" || str2 == "" )
			return;

		catHandle = (XCATHANDLE)atoi(str);
		progHandle = (XPROGHANDLE)atoi(str2);

		status = XCATALOG_SkipPointGetNum(catHandle, progHandle, &numVal);            
		logStr.Format("XCATALOG_SkipPointGetNum: cat handle [%d], progHandle [%d], num skip points [%d]", catHandle, progHandle, numVal);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[2]->SetWindowText(itoa(numVal, outStr, 10));
		break;

	case (CATALOG_SkipPointGet):
				
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);

		if ( str =="" || str2 == "" || str3 == "")
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		index		= atoi(str3);

		status = XCATALOG_SkipPointGet(catHandle, progHandle, index, &progDuration);            
		logStr.Format("XCATALOG_SkipPointGet: cat handle [%d], progHandle [%d], index [%d], duration [%d]", catHandle, progHandle, index, progDuration);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  

		editParams[3]->SetWindowText(itoa(progDuration, outStr, 10));
		break;

	case (CATALOG_SkipPointRemove):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);

		if ( str =="" || str2 == "" || str3 == "")
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		index		= atoi(str3);

		status = XCATALOG_SkipPointRemove(catHandle, progHandle, index);            
		logStr.Format("XCATALOG_SkipPointRemove: cat handle [%d], progHandle [%d], index [%d]", catHandle, progHandle, index);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);  
		break;

	case (CATALOG_SkipPointAdd):
	
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);

		if ( str =="" || str2 == "" || str3 == "")
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		progDuration	= (XDURATION)atoi(str3);

		status = XCATALOG_SkipPointAdd(catHandle, progHandle, progDuration);            
		logStr.Format("XCATALOG_SkipPointAdd: cat handle [%d], progHandle [%d], duration [%d]", catHandle, progHandle, progDuration);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status);		
		break;

	case (CATALOG_SkipPointGetNext):
		
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);

		if ( str =="" || str2 == "" || str3 == "")
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		progDuration	= (XDURATION)atoi(str3);

		status = XCATALOG_SkipPointGetNext(catHandle, progHandle, progDuration, &offset, &point);            
		logStr.Format("XCATALOG_SkipPointGetNext: cat handle [%d], progHandle [%d], duration [%d], offset [%d], point index [%d]", catHandle, progHandle, progDuration, offset, point);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 

		editParams[3]->SetWindowText(itoa(offset, outStr, 10));
		editParams[4]->SetWindowText(itoa(point, outStr, 10));
		break;	 

	case (CATALOG_SkipPointGetPrevious):
	
		editParams[0]->GetWindowText(str);
		editParams[1]->GetWindowText(str2);
		editParams[2]->GetWindowText(str3);

		if ( str =="" || str2 == "" || str3 == "")
			return;

		catHandle	= (XCATHANDLE)atoi(str);
		progHandle	= (XPROGHANDLE)atoi(str2);
		progDuration	= (XDURATION)atoi(str3);

		status = XCATALOG_SkipPointGetPrevious(catHandle, progHandle, progDuration, &offset, &point);            
		logStr.Format("XCATALOG_SkipPointGetPrevious: cat handle [%d], progHandle [%d], duration [%d], offset [%d], point index [%d]", catHandle, progHandle, progDuration, offset, point);
		XTESTAPP_LOG(logStr, status);
		Add37Msg(logStr, status); 

		editParams[3]->SetWindowText(itoa(offset, outStr, 10));
		editParams[4]->SetWindowText(itoa(point, outStr, 10));		
		break;
		
	/* End Catalog APIs */

		/* Start RCM APIs */

		case (RCM_FindJobs):
			searchData.type = (XRCM_SEARCH_TYPE)typesCombo->GetCurSel();
			if (searchData.type < 1 || searchData.type > 2)
				return;
	
			editParams[1]->GetWindowText(str);

			if ( str == "" )
				return;

			jobSet.max_jobs = atoi(str);
			jobSet.actual_num_jobs = 0;
			jobSet.is_all = XFALSE;
			jobSet.p_jobs = &jobHandle;
			
			switch(searchData.type)
			{
			case E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID:

				editParams[0]->GetWindowText(str);
				searchData.info.program_id = atoi(str);
				paramId = 0;	
				break;

			case E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION:
			
				editParams[0]->GetWindowText(str);
				editParams[1]->GetWindowText(str2);

				if ( str =="" || str2 == "" )
					return;
				
				destLoc = new XLOCATOR;
				destLoc->type.decoder.tag = atoi(str);
				destLoc->type.decoder.decoder_id = atoi(str2);

				//searchData.info.destination = destLoc;
				paramId = 1;
				
				break;

			default:
				break;
			}
		
			status = XRCM_FindJobs(&searchData, &jobSet);
			msgStr.Format("XRCM_FindJobs: searchData.type [%d], progId [%d], returned [%d]", searchData.type, searchData.info.program_id, status);
			Add37Msg(msgStr, status);
	
			editParams[1+paramId]->SetWindowText(itoa(jobSet.max_jobs, outStr, 10));
			editParams[2+paramId]->SetWindowText(itoa(jobSet.actual_num_jobs, outStr, 10));
			editParams[3+paramId]->SetWindowText(itoa(jobSet.is_all, outStr, 10));

			CreateOutParams(jobSet.actual_num_jobs);
			
			for (numJob=0; numJob<jobSet.actual_num_jobs; numJob++)
			{			
				outEditParams[numJob]->SetWindowText(itoa((jobSet.p_jobs[numJob]), outStr, 10));
			}
				
			break;			

		case(RCM_GetTuneOptions):

				break;
	  
		case(RCM_GetConflictHandle):
			
			editParams[0]->GetWindowText(str);			

			if ( str == "" )
				return;

			confInfo.conflict_type = (XRCM_CONFLICT_TYPE)conflictCombo->GetCurSel();
			//confInfo.info.job_handle = atoi(str);
//			status = XRCM_GetConflictHandle(&confInfo, clientId, &confHandle, &exists );	
		
//			msgStr.Format("XRCM_GetConflictHandle: confInfo.type [%d], clientId [%d],  confHandle [%d], exists [%d], returned [%d]", confInfo.type, clientId, confHandle, exists, status);
//			Add37Msg(msgStr, status);
//			editParams[1]->SetWindowText(itoa(confHandle, outStr, 10));
//			editParams[2]->SetWindowText(itoa(exists, outStr2, 10));
			break;


		case(RCM_ReleaseConflictHandle):
			
			editParams[0]->GetWindowText(str);

			if ( str == "" )
				return;

			clientId = atoi(str);

			status = XRCM_ReleaseConflictHandle (atoi(str), clientId);
			msgStr.Format("XRCM_ReleaseConflictHandle: confHandle [%s], clientId [%d]", str, clientId);
			Add37Msg(msgStr, status);
			break;

		case(RCM_GetConflictInfo):

			break;

		case(RCM_IsResolved):

			break;
	
		case(RCM_BeginConflictSession):
				
			editParams[0]->GetWindowText(str);	
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "")
				return;

			clientId = atoi(str2);

			status = XRCM_BeginConflictSession  (atoi(str), clientId, &session);	
			msgStr.Format("XRCM_BeginConflictSession: confHandle [%s], clientId [%d, session handle [%d], returned [%d]", str, clientId, session, status);
			Add37Msg(msgStr, status);
			editParams[1]->SetWindowText(itoa(session, outStr, 10));
			break;

		case(RCM_EndConflictSession):				
		
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "")
				return;

			clientId = atoi(str2);
			
			status = XRCM_EndConflictSession  (atoi(str), clientId, atoi(str2));		
			msgStr.Format("XRCM_EndConflictSession: confHandle [%s], clientId [%d], session handle[%s], returned [%d]", str, clientId, str2, status);
			Add37Msg(msgStr, status);
			break;

		case(RCM_OpenQuery):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			
			if ( str == "" || str2 == "" || str3 == "")
				return;

			status = XRCM_OpenQuery (atoi(str), atoi(str2), (XRCM_QUERY_TYPE)queryTypesCombo->GetCurSel(), (XBOOL)atoi(str3), &queryHandle);
			msgStr.Format("XRCM_OpenQuery:conflict_handle [%s], session_handle [%s], query_type [%d], consider_resolution[%s], p_query_handle[%d] , returned [%d]",str, str2, queryTypesCombo->GetCurSel(), str3, queryHandle, status);
			Add37Msg(msgStr, status);

			editParams[3]->SetWindowText(itoa(queryHandle, outStr,10));
			break;

		case(RCM_CloseQuery ):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);

			if ( str == "" || str2 == "" || str3 == "" )
				return;

			status = XRCM_CloseQuery  (atoi(str), atoi(str2), atoi(str3));
			msgStr.Format("XRCM_CloseQuery: confHandle [%s], session handle [%s], query handle [%s] returned [%d]", str, str2, str3, status);
			Add37Msg(msgStr, status);
			break;

		case(RCM_QueryGetNextJobs):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);
		
			if ( str == "" || str2 == "" || str3 == "" || str4 )
				return;

			confHandle = atoi(str);
			sessionHandle = atoi(str2);
			queryHandle = atoi(str3);

			jobSet.actual_num_jobs =0;
			jobSet.is_all = XFALSE;
			jobSet.max_jobs = atoi(str4);
			jobSet.p_jobs = &jobHandle;
			
			status = XRCM_QueryGetNextJobs  (confHandle, sessionHandle, queryHandle, &jobSet);			
			msgStr.Format("XRCM_QueryGetNextJobs: confHandle [%d], sessionHandle [%d], queryHandle [%d], returned [%d]", confHandle, sessionHandle, queryHandle, status);
			Add37Msg(msgStr, status);

			editParams[3]->SetWindowText(itoa(jobSet.max_jobs, outStr,10));
			editParams[4]->SetWindowText(itoa(jobSet.actual_num_jobs, outStr2, 10));
			editParams[5]->SetWindowText(itoa(jobSet.is_all, outStr3, 10));

			CreateOutParams(jobSet.actual_num_jobs);

			for (numJob=0; numJob<jobSet.actual_num_jobs; numJob++)
			{
				outEditParams[numJob]->SetWindowText(itoa((jobSet.p_jobs[numJob]), outStr, 10));
			}
					
			break;
			
		case(RCM_QueryGetNextSets ):       
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);
	
			if ( str == "" || str2 == "" || str3 == "" || str4 )
				return;

			confHandle	 = atoi(str);
			sessionHandle = atoi(str2);
			queryHandle	 = atoi(str3);
			maxSets		 = atoi(str4);
	
			
			status = XRCM_QueryGetNextSets  (	confHandle, sessionHandle,
												queryHandle, maxSets, &jobSet, &numSets);
			
			editParams[4]->SetWindowText(itoa(numSets ,outStr, 10));  //numSets
			editParams[5]->SetWindowText(itoa(jobSet.max_jobs, outStr2, 10));  
			editParams[6]->SetWindowText(itoa(jobSet.actual_num_jobs, outStr3, 10));  
			editParams[7]->SetWindowText(itoa(jobSet.is_all,outStr4, 10));  

			CreateOutParams(jobSet.actual_num_jobs);

			for (numJob=0; numJob<jobSet.actual_num_jobs; numJob++)
			{
				outEditParams[numJob]->SetWindowText(itoa((jobSet.p_jobs[numJob]), outStr, 10));
			}		
			
			break;

		case(RCM_QueryGetPrevJobs ):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);

			if ( str == "" || str2 == "" || str3 == "" || str4 )
				return;
			
			confHandle	 = atoi(str);
			sessionHandle = atoi(str2);
			queryHandle	 = atoi(str3);

			jobSet.actual_num_jobs = 0;
			jobSet.is_all = XFALSE;
			jobSet.max_jobs = atoi(str4);
			jobSet.p_jobs = &jobHandle;

			status = XRCM_QueryGetPrevJobs  (confHandle, sessionHandle, queryHandle, &jobSet);
			msgStr.Format("XRCM_QueryGetPrevJobs: confHandle [%d], sessionHandle [%d], queryHandle [%d], returned [%d]", status);
			Add37Msg(msgStr, status);

			editParams[3]->SetWindowText(itoa(jobSet.max_jobs, outStr ,10));  
			editParams[4]->SetWindowText(itoa(jobSet.actual_num_jobs, outStr2 ,10));  
			editParams[5]->SetWindowText(itoa(jobSet.is_all,outStr3 ,10)); 

			CreateOutParams(jobSet.actual_num_jobs);

			for (numJob=0; numJob<jobSet.actual_num_jobs; numJob++)
			{
				outEditParams[numJob]->SetWindowText(itoa((jobSet.p_jobs[numJob]), outStr, 10));
			}
						
			break;

		case(RCM_QueryGetPrevSets):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);
	
			if ( str == "" || str2 == "" || str3 == "" || str4 )
				return;

			confHandle	 = atoi(str);
			sessionHandle = atoi(str2);
			queryHandle	 = atoi(str3);
			maxSets		 = atoi(str4);
	
			
			status = XRCM_QueryGetPrevSets  (	confHandle, sessionHandle,
												queryHandle, maxSets, &jobSet, &numSets);

			editParams[3]->SetWindowText(itoa(numSets, outStr ,10));  

			editParams[4]->SetWindowText(itoa(jobSet.max_jobs, outStr2 ,10));  
			editParams[5]->SetWindowText(itoa(jobSet.actual_num_jobs, outStr3 ,10));  
			editParams[6]->SetWindowText(itoa(jobSet.is_all,outStr4 ,10)); 

			CreateOutParams(jobSet.actual_num_jobs);

			for (numJob=0; numJob<jobSet.actual_num_jobs; numJob++)
			{
				outEditParams[numJob]->SetWindowText(itoa((jobSet.p_jobs[numJob]), outStr, 10));
			}
		
			break;	
			
		case(RCM_QueryGetNumSets):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);
	
			if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
				return;

			confHandle	 = atoi(str);
			sessionHandle = atoi(str2);
			queryHandle	 = atoi(str3);
			status = XRCM_QueryGetNumSets  (confHandle, sessionHandle, queryHandle, &numSets);
			msgStr.Format("XRCM_QueryGetNumSets: confHandle [%d], sessionHandle [%d], queryHandle [%d] , numSets [%d], returned [%d]", confHandle, sessionHandle, queryHandle, numSets, status);
			Add37Msg(msgStr, status);

			editParams[3]->SetWindowText(itoa(numSets, outStr, 10));
			break;

		case(RCM_QueryGetNumJobs):
				
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);

			if ( str == "" || str2 == "" || str3 == "" || str4 == "" )
				return;

			confHandle	  = atoi(str);
			sessionHandle = atoi(str2);
			queryHandle	  = atoi(str3);
			setIndex	  = atoi(str4);
			
			status = XRCM_QueryGetNumJobs (confHandle, sessionHandle, queryHandle, setIndex, &numJobs);
			msgStr.Format("XRCM_QueryGetNumJobs: confHandle [%d], sessionHandle [%d], queryHandle [%d], setIndex [%d], numJobs [%d], returned [%d]", confHandle, sessionHandle, queryHandle, setIndex, numJobs, status);
			Add37Msg(msgStr, status);

			editParams[4]->SetWindowText(itoa(numJobs, outStr,10));
			
			break;

		case(RCM_UpdateResolution):
		
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			editParams[3]->GetWindowText(str4);
			editParams[4]->GetWindowText(str5);
			editParams[5]->GetWindowText(str6);

			if ( str == "" || str2 == "" || str3 == "" || str4 == "" || str5 == "" || str6 == "")
				return;
		
			confHandle	  = atoi(str);
			sessionHandle = atoi(str2);
			jobHandle	  = atoi(str3);
			resAction	  = (XRCM_RESOLUTION_ACTION)resolutionCombo->GetCurSel();	
			
			cancelInfo.info_type = (XRCM_CANCEL_INFO_TYPE)atoi(str4);
			//cancelInfo.is_timeout = (XBOOL)atoi(str5);
			cancelInfo.info.reserved = atoi(str6);

			status = XRCM_UpdateResolution ( confHandle, sessionHandle, jobHandle , resAction, &cancelInfo);
			msgStr.Format("XRCM_UpdateResolution: confHandle [%d], sessionHandle [%d], jobHandle [%d] , resAction [%d], returned [%d]", confHandle, sessionHandle, jobHandle , resAction, status);
			Add37Msg(msgStr, status);

			break;

		case(RCM_ResetResolution):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "" )
				return;

			confHandle = atoi(str);
			sessionHandle = atoi(str2);

			status = XRCM_ResetResolution  (confHandle, sessionHandle);
			msgStr.Format("XRCM_ResetResolution: confHandle [%d], sessionHandle [%d], returned [%d]", confHandle, sessionHandle, status);
			Add37Msg(msgStr, status);
			break;

		case(RCM_CommitResolution ):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			
			if ( str == "" || str2 == "" || str3 == "")
				return;

			confHandle	  = atoi(str);
			sessionHandle = atoi(str2);
			onlyIfResolved = (XBOOL)atoi(str3);
			
			status = XRCM_CommitResolution  (confHandle, sessionHandle, onlyIfResolved, &isResolved);
			msgStr.Format("XRCM_CommitResolution: confHandle [%d], sessionHandle [%d], onlyIfResolved [%d], isResolved [%d], returned [%d]", confHandle, sessionHandle, onlyIfResolved, isResolved, status);
			Add37Msg(msgStr, status);
	
			editParams[3]->SetWindowText(itoa(isResolved, outStr, 10));
			break;

		case(RCM_TestResolution):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "" )
				return;
			
			confHandle	  = atoi(str);
			sessionHandle = atoi(str2);
			
			status = XRCM_TestResolution  (confHandle, sessionHandle, &isResolved);
			msgStr.Format("XRCM_TestResolution: confHandle[%d], sessionHandle [%d], isResolved [%d], returned [%d]", confHandle, sessionHandle, isResolved, status);
			Add37Msg(msgStr, status);
	
			editParams[2]->SetWindowText(itoa(isResolved, outStr,10));
		
			break;

		case(RCM_ResolutionIsJobCancelled):
			
			break;
		case(RCM_GetInitiatingJob):
			
			editParams[0]->GetWindowText(str);		

			if ( str == "" )
				return;

			confHandle	  = atoi(str);
	
			//status = XRCM_GetInitiatingJob  (confHandle ,&jobHandle);
			//msgStr.Format("XRCM_GetInitiatingJob: confHandle [%d], jobHandle [%d], returned [%d]", confHandle ,jobHandle, status);
			//Add37Msg(msgStr, status);

//			editParams[1]->SetWindowText(itoa(jobHandle, outStr,10));
			break;

	/* end XRCM APIs */

	/* start XSETUP APIs */

		case(SETUP_SetFavoriteAudioLanguage):

			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "")
				return;

			memset(&xdata, 0, sizeof(XDATA));

			strcpy((char*)xdata.data, str);
			xdata.length = atoi(str2);

			status =  XSETUP_SetFavoriteAudioLanguage(&xdata);
			msgStr.Format("XSETUP_SetFavoriteAudioLanguage: data [%d], length [%d], returned [%d]", xdata.data ,xdata.length, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText((char*)xdata.data);
			editParams[1]->SetWindowText(itoa(xdata.length, outStr,10));
			break;

		case(SETUP_GetFavoriteAudioLanguage):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "")
				return;

			memset(&xdata, 0, sizeof(XDATA));

			strcpy((char*)xdata.data, str);
			xdata.length = atoi(str2);

			status = XSETUP_GetFavoriteAudioLanguage(&xdata);
			msgStr.Format("XSETUP_GetFavoriteAudioLanguage: data [%d], length [%d], returned [%d]", xdata.data ,xdata.length, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText((char*)xdata.data);
			editParams[1]->SetWindowText(itoa(xdata.length, outStr,10));
			
			break;

		case(SETUP_SetFavoriteSubtitleLanguage):
			
	
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "")
				return;

			memset(&xdata, 0, sizeof(XDATA));
			strcpy((char*)xdata.data, str);
			xdata.length = atoi(str2);

			status = XSETUP_SetFavoriteSubtitleLanguage(&xdata);
			msgStr.Format("XSETUP_SetFavoriteSubtitleLanguage: data [%d], length [%d], returned [%d]", xdata.data ,xdata.length, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			editParams[0]->SetWindowText((char*)xdata.data);
			editParams[1]->SetWindowText(itoa(xdata.length, outStr,10));

			break;

		case(SETUP_GetFavoriteSubtitleLanguage):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "")
				return;

			memset(&xdata, 0, sizeof(XDATA));

			strcpy((char*)xdata.data, str);
			xdata.length = atoi(str2);

			status = XSETUP_GetFavoriteSubtitleLanguage(&xdata);
			msgStr.Format("XSETUP_GetFavoriteSubtitleLanguage: data [%d], length [%d], returned [%d]", xdata.data ,xdata.length, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
						
			editParams[0]->SetWindowText((char*)xdata.data);
			editParams[1]->SetWindowText(itoa(xdata.length, outStr,10));

			break;

		case(SETUP_SetClosedCaptions):
		
			editParams[0]->GetWindowText(str);
			
			if ( str == "")
				return;
			
			on = (XBOOL)atoi(str);

			status = XSETUP_SetClosedCaptions(on);
			msgStr.Format("XSETUP_SetClosedCaptions: on [%d], returned [%d]", on, status);
			Add37Msg(msgStr, status);
						
			break;

		case(SETUP_GetClosedCaptions):
			
			status = XSETUP_GetClosedCaptions(&on);
			msgStr.Format("XSETUP_GetClosedCaptions: on [%d], returned [%d]", on, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(on, outStr,10));
			break;

		case(SETUP_SetShowRedundantSubtitle ):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			on = (XBOOL)atoi(str);

			status = XSETUP_SetShowRedundantSubtitle(on);
			msgStr.Format("XSETUP_SetShowRedundantSubtitle: show [%d], returned [%d]", on, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetShowRedundantSubtitle):

			status = XSETUP_GetShowRedundantSubtitle(&on);
			msgStr.Format("XSETUP_GetShowRedundantSubtitle: show [%d], returned [%d]", on, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(on, outStr,10));
			break;

		case(SETUP_SetTimeBeforeReminder):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);
			status = XSETUP_SetTimeBeforeReminder(duration);
			msgStr.Format("XSETUP_SetTimeBeforeReminder: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetTimeBeforeReminder):
			
			status = XSETUP_GetTimeBeforeReminder((long*)&duration);
			msgStr.Format("XSETUP_GetTimeBeforeReminder: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));
			break;

		case(SETUP_SetDiskSizeLimit):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);
			status = XSETUP_SetDiskSizeLimit(duration);
			msgStr.Format("XSETUP_SetDiskSizeLimit: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

		case(SETUP_GetDiskSizeLimit):
			
			status = XSETUP_GetDiskSizeLimit((long*)&duration);
			msgStr.Format("XSETUP_GetDiskSizeLimit: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));
			break;

		case(SETUP_SetDefaultAverageBitrate):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			bitrate = (XULONG)atoi(str);
			status = XSETUP_SetDiskSizeLimit(bitrate);
			msgStr.Format("XSETUP_SetDiskSizeLimit: bitrate [%d], returned [%d]", bitrate, status);
			XTESTAPP_LOG(logStr, status);

			Add37Msg(msgStr, status);
			break;

		case(SETUP_GetDefaultAverageBitrate):
			
			status = XSETUP_GetDefaultAverageBitrate(&bitrate);
			msgStr.Format("XSETUP_GetDefaultAverageBitrate: bitrate [%d], returned [%d]", bitrate, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(bitrate, outStr,10));
			break;

		case(SETUP_SetAllowedLatency):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);

			status = XSETUP_SetAllowedLatency(duration);
			msgStr.Format("XSETUP_SetAllowedLatency: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetAllowedLatency):
			
			status = XSETUP_GetAllowedLatency((long*)&duration);
			msgStr.Format("XSETUP_GetAllowedLatency: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));
			break;

		case(SETUP_SetDeletionMode):
			
			status = XSETUP_SetDeletionMode((XDEL_MODE)delModeCombo->GetCurSel());
			msgStr.Format("XSETUP_SetDeletionMode: mode [%d], returned [%d]", delModeCombo->GetCurSel(), status);
			Add37Msg(msgStr, status);			
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetDeletionMode):
			
			status = XSETUP_GetDeletionMode(&delMode);
			msgStr.Format("XSETUP_GetDeletionMode: mode [%d], returned [%d]", delMode, status);
			Add37Msg(msgStr, status);		
			XTESTAPP_LOG(logStr, status);

			delModeCombo->SetCurSel(delMode);

			break;

		case(SETUP_SetLedMode):
			
			status = XSETUP_SetLedMode((XLED_MODE)ledModeCombo->GetCurSel());
			msgStr.Format("XSETUP_SetLedMode: mode [%d], returned [%d]", ledModeCombo->GetCurSel(), status);
			Add37Msg(msgStr, status);			
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetLedMode):
			
			status = XSETUP_GetLedMode(&ledMode);
			msgStr.Format("XSETUP_GetLedMode: mode [%d], returned [%d]", ledMode, status);
			Add37Msg(msgStr, status);		
			XTESTAPP_LOG(logStr, status);

			ledModeCombo->SetCurSel(ledMode);
			break;

		case(SETUP_GetLastPlayedProg):
			
			status = XSETUP_GetLastPlayedProg(&progId);
			msgStr.Format("XSETUP_GetLastPlayedProg: prog id [%d], returned [%d]", progId, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(progId, outStr,10));
			break;

		case(SETUP_SetEndRecordGuardTime):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);
			status = XSETUP_SetEndRecordGuardTime(duration);
			msgStr.Format("XSETUP_SetEndRecordGuardTime: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetEndRecordGuardTime):
			
			status = XSETUP_GetEndRecordGuardTime((long*)&duration);
			msgStr.Format("XSETUP_GetEndRecordGuardTime: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));

			break;

		case(SETUP_SetStartRecordGuardTime):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);
			status = XSETUP_SetStartRecordGuardTime(duration);
			msgStr.Format("XSETUP_SetStartRecordGuardTime: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetStartRecordGuardTime):
					
			status = XSETUP_GetStartRecordGuardTime((long*)&duration);
			msgStr.Format("XSETUP_GetStartRecordGuardTime: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));
			break;

		case(SETUP_SetGracePeriod):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);
			status = XSETUP_SetGracePeriod(duration);
			msgStr.Format("XSETUP_SetGracePeriod: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetGracePeriod):
			
			status = XSETUP_GetGracePeriod((long*)&duration);
			msgStr.Format("XSETUP_GetGracePeriod: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));
			break;

		case(SETUP_SetReviewBufferDuration):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			duration = (XBOOL)atoi(str);
			status = XSETUP_SetReviewBufferDuration(duration);
			msgStr.Format("XSETUP_SetReviewBufferDuration: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetReviewBufferDuration):
					
			status = XSETUP_GetReviewBufferDuration((long*)&duration);
			msgStr.Format("XSETUP_GetReviewBufferDuration: duration [%d], returned [%d]", duration, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(duration, outStr,10));
			break;

		case(SETUP_SetNumAvailableTuners):
			
			editParams[0]->GetWindowText(str);			
			if ( str == "")
				return;
			
			numTuners = (XBOOL)atoi(str);
			status = XSETUP_SetNumAvailableTuners(numTuners);
			msgStr.Format("XSETUP_SetNumAvailableTuners: numTuners [%d], returned [%d]", numTuners, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;

		case(SETUP_GetNumAvailableTuners):
			
			status = XSETUP_GetNumAvailableTuners(&numTuners);
			msgStr.Format("XSETUP_GetNumAvailableTuners: numTuners [%d], returned [%d]", numTuners, status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(numTuners, outStr,10));
			break;

	
		/* end: XSETUP APIs */

		/* start: XPVR APIs  */
		
		case(PVR_GetCurrentStream):

			break;

		case(PVR_StopCurrentRecording):

	editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			status = XPVR_StopCurrentRecording(atoi(str));
			msgStr.Format("XPVR_StopCurrentRecording: prog id [%d], returned [%d]", atoi(str), status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

		case(PVR_GetProgramId):

			break;

	
		case(PVR_GetConnId):

			break;

		case(PVR_GetXconnConnId):
	                editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			status = XPVR_GetXconnConnId((XCONNID)atoi(str), &xcon1, &xcon2 );
			msgStr.Format("XPVR_GetXconnConnId: conn id [%d], active xcon [%d], pending xcon [%d], returned [%d]", atoi(str), xcon1 , xcon2 ,status);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[1]->SetWindowText(itoa(xcon1, outStr, 10));
			editParams[2]->SetWindowText(itoa(xcon2, outStr, 10));			
			break;

		case(PVR_QueryMWInfo):
			break;

		case(PVR_QueryStreamComponent):

			break;

	

		case(PVR_StartPlay):
	editParams[0]->GetWindowText(str);	
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);	
			editParams[3]->GetWindowText(str4);
			editParams[4]->GetWindowText(str5);	
			editParams[5]->GetWindowText(str6);

			if ( str == "" || str2 == "" || str3 == "" || str4 == "" || str5 == "" || str6 == "")
				return;

			progId = (XPROGRAM_ID)atoi(str);

			status = XMW_LOCATOR_MakeDecoder(atoi(str2), &xDec);
			msgStr.Format("XMW_LOCATOR_MakeDecoder: dest [%d]", atoi(str));
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);

			speed    = atoi(str3);
			origin   = (XPOSITION_OFFSET)atoi(str4);
			position = atoi(str5);
			stopMode = (XSTOP_MODE)atoi(str6);

			status = XPVR_StartPlay(progId, &xDec, speed, origin, position, stopMode, &xcon1);
            msgStr.Format("XPVR_StartPlay: prog id [%d], dest [%d], speed [%d], origin [%d], position [%d], stopMode [%d], playHandle [%d]", progId, atoi(str2), speed, origin, position, stopMode, xcon1);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

			
		case(PVR_StartPlayEx):

			break;


		case(PVR_StopPlay):

	editParams[0]->GetWindowText(str);	
			editParams[1]->GetWindowText(str2);
			
			if ( str == "" || str2 == "" )
				return;

			xcon1 = atoi(str);
			stopMode = (XSTOP_MODE)atoi(str2);

			status = XPVR_StopPlay(xcon1, stopMode);
			msgStr.Format("XPVR_StopPlay: play handle [%d], stop mode [%d]",xcon1, stopMode);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

		case(PVR_SetSpeed):

	editParams[0]->GetWindowText(str);	
			editParams[1]->GetWindowText(str2);
			
			if ( str == "" || str2 == "" )
				return;

			xcon1 = atoi(str);
			speed = atoi(str2);

			status = XPVR_SetSpeed(xcon1, speed);
			msgStr.Format("XPVR_SetSpeed: play handle [%d], speed [%d]",xcon1, speed);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

		case(PVR_GetSpeed):

			editParams[0]->GetWindowText(str);	
						
			if ( str == "" )
				return;

			xcon1 = atoi(str);
			
			status = XPVR_GetSpeed(xcon1, &speed);
			msgStr.Format("XPVR_GetSpeed: play handle [%d], speed [%d]",xcon1, speed);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[1]->SetWindowText(itoa(speed, outStr, 10));
			break;

		case(PVR_SetPosition):

			editParams[0]->GetWindowText(str);	
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			
			if ( str == "" || str2 == "" || str3 == "")
				return;

			xcon1 = atoi(str);
			origin = (XPOSITION_OFFSET)atoi(str2);
			position = atoi(str3);

			status = XPVR_SetPosition(xcon1, origin, position);
			msgStr.Format("XSetPosition: play handle [%d], origin [%d], position [%d]",xcon1, origin, position);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

		case(PVR_GetPosition):
		
			editParams[0]->GetWindowText(str);	
	
			if ( str == "" )
				return;

			xcon1 = atoi(str);
			
			status = XPVR_GetPosition(xcon1, &position);
			msgStr.Format("XPVR_GetPosition: play handle [%d], position [%d]",xcon1, position);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[1]->SetWindowText(itoa(position, outStr, 10));

			break;

		case(PVR_GetPlayInterruptionReason):

			editParams[0]->GetWindowText(str);	
	
			if ( str == "" )
				return;

			xcon1 = atoi(str);
			
			status = XPVR_GetPlayInterruptionReason(xcon1, &reason);
			msgStr.Format("XPVR_GetPlayInterruptionReason: play handle [%d], last reason [%d]",xcon1, reason);
			Add37Msg(logStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[1]->SetWindowText(itoa(reason, outStr, 10));
			break;

		case(PVR_ConfigLiveViewing):
			break;

		case(PVR_StopLiveViewing):
	
			editParams[0]->GetWindowText(str);	
	
			if ( str == "" )
				return;

			xcon1 = atoi(str);
			
			status = XPVR_StopLiveViewing(xcon1);
			msgStr.Format("XPVR_StopLiveViewing: play handle [%d]",xcon1);
			Add37Msg(logStr, status);	
			XTESTAPP_LOG(logStr, status);
			break;
	
		case(PVR_GetLiveXconnection):
				
			editParams[0]->GetWindowText(str);	
			if ( str == "" )
				return;

			status = XMW_LOCATOR_MakeDecoder(atoi(str), &xDec);
			msgStr.Format("XMW_LOCATOR_MakeDecoder: dest [%d]", atoi(str));
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			status = XPVR_GetLiveXconnection(&xDec, &xcon1);
			msgStr.Format("XPVR_GetLiveXconnection: dest [%d], xcon [%d]",atoi(str), xcon1);
			Add37Msg(logStr, status);	
			XTESTAPP_LOG(logStr, status);

			editParams[1]->SetWindowText(itoa(xcon1, outStr, 10));
			break;

		case(PVR_GetLiveTuner):
			
			editParams[0]->GetWindowText(str);	
			if ( str == "" )
				return;

			status = XMW_LOCATOR_MakeDecoder(atoi(str), &xDec);
			msgStr.Format("XMW_LOCATOR_MakeDecoder: dest [%d]", atoi(str));
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			status = XPVR_GetLiveTuner(&xDec, &numVal);
			msgStr.Format("XPVR_GetLiveTuner: dest [%d], tuner num [%d]",atoi(str), numVal);
			Add37Msg(logStr, status);	
			XTESTAPP_LOG(logStr, status);

			editParams[1]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(PVR_GetTuningState):

			status = XPVR_GetTuningState(&tuningState, (long*) &duration);
			msgStr.Format("XPVR_GetTuningState: tuning state [%d], duration [%d]", tuningState, duration);
			Add37Msg(logStr, status);	
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(tuningState, outStr, 10));
			editParams[1]->SetWindowText(itoa(duration, outStr, 10));
			break;

		case(PVR_StartReviewBuffer):
			break;


		case(PVR_StopReviewBuffer):
			break;
		case(PVR_GetReviewBufferInfo):
			break;
		case(PVR_GetSaveRB_NumItems):
			break;
		case(PVR_StartPlayReviewBuffer):
			break;

		case(PVR_IsInReviewBufferDepth):

			editParams[0]->GetWindowText(str);						
			if ( str == "" )
				return;

			xcon1 = atoi(str);

			status = XPVR_IsInReviewBufferDepth(xcon1, &on);
			msgStr.Format("XPVR_IsInReviewBufferDepth: xcon [%d], is in rb depth [%d]", xcon1, on);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[1]->SetWindowText(itoa(on, outStr, 10));
					break;

		case(PVR_IsXconUsedByReviewBuffer):
                
                    	editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xcon1 = atoi(str);

			status = XPVR_IsXconUsedByReviewBuffer(xcon1, &on);
			msgStr.Format("XPVR_IsXconUsedByReviewBuffer(): xcon [%d], is used [%d]", xcon1, on);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			break;



			/* end: XPVR APIs */
			/* start: XCLIENT APIs */
	
		case(CLIENT_Add):	
			strcpy(clientName, str);
			status = XCLIENT_Add((XUCHAR*)clientName, &clientId);
			editParams[1]->SetWindowText(itoa(clientId, outStr,10));
			logStr.Format("XCLIENT_Add: client name [%s], client id [%d]", str, clientId);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);		
			break;
						
		case(CLIENT_Delete):				
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			
			clientId = atoi(str);
			status = XCLIENT_Delete(clientId);
			logStr.Format("XCLIENT_Delete: client id [%d]", clientId);	
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_FindByName):

			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			strcpy(clientName, str);
			status = XCLIENT_FindByName((XUCHAR*)clientName ,&clientId);
			editParams[1]->SetWindowText(itoa(clientId, outStr,10));
			logStr.Format("XCLIENT_FindByName: client name [%s], client id [%d]", str, clientId);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_Open):

			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			editParams[2]->GetWindowText(str3);
			if ( str == "" || str2 == "" || str3 == "")
				return;
			clientId = atoi(str);
			notifyType = (XCLIENT_NOTIFY_TYPE)atoi(str2);
			status = XCLIENT_Open(clientId, notifyType,NULL);
			logStr.Format("XCLIENT_Open: client id [%d], type [%d], func [%d]", clientId, notifyType, NULL );
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);		
			break;

		case(CLIENT_Close):
			
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			clientId = atoi(str);
			status = XCLIENT_Close(clientId);
			logStr.Format("XCLIENT_Close: client id [%d]", clientId);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_IsOpen):

			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			clientId = atoi(str);
			status = XCLIENT_IsOpen( clientId, &isOpen);
			if (isOpen)
				editParams[1]->SetWindowText("XTRUE");
			else
				editParams[1]->SetWindowText("XFALSE");			
			logStr.Format("XCLIENT_IsOpen: client id [%d], is open [%d]", clientId, isOpen);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_SetPropNumber):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			if (str == "" || str2 == "" )
				return;
			clientId = atoi(str);
			val = atoi(str2);
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
			status = XCLIENT_SetPropNumber(clientId, prop, val);
			logStr.Format("XCLIENT_SetPropNumber: client id [%d], prop [%d], value [%d]", clientId, prop, val);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);		
			break;

		case(CLIENT_GetPropNumber):
			
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			clientId = atoi(str);
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
			status = XCLIENT_GetPropNumber(clientId, prop,&value);
			editParams[1]->SetWindowText(itoa(value, outStr, 10));
			logStr.Format("XCLIENT_GetPropNumber: client id [%d], prop [%d], value [%d]", clientId, prop, value);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_SetPropString):

			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			if ( str == "" || str2 == "")
				return;
			clientId = atoi(str);
			strcpy(strVal, str2);
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
			status = XCLIENT_SetPropString( clientId, prop, (XUCHAR*)strVal);
			logStr.Format("XCLIENT_SetPropString: client id [%d], prop [%d], value [%s]", clientId, prop, strVal);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_GetPropString):
	
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			clientId = atoi(str);
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
			status = XCLIENT_GetPropString( clientId, prop, (XUCHAR*)strVal);
			editParams[1]->SetWindowText(strVal);
			logStr.Format("XCLIENT_GetPropString: client id [%d], prop [%d], value [%s]", clientId, prop, strVal);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_SetPropData):
		
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			if ( str == "" || str2 == "" )
				return;
			clientId = atoi(str);
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
		
			xcdata.length = sizeof(dataBuf);
			xcdata.data = dataBuf;
			strcpy((char*)dataBuf,str2);  
			
			status = XCLIENT_SetPropData( clientId, prop, &xcdata);
			logStr.Format("XCLIENT_SetPropData: client id [%d], prop [%d], data length [%d], xdata [%s]", clientId, prop, xcdata.length, xcdata.data);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_GetPropData):
		
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;
			clientId = atoi(str);
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
	
			xdata.length = XCLIENT_APP_DATA_CACHED_LEN;
			xdata.data = dataBuf;
	
			status = XCLIENT_GetPropData(clientId, prop, &xdata);
	
			editParams[1]->SetWindowText(itoa(xdata.length, outStr, 10));
			editParams[2]->SetWindowText((char*)xdata.data);
	
			logStr.Format("XCLIENT_GetPropData(): client id:[%d], prop [%d], data length [%d], data [%s]",clientId, prop, xdata.length, xdata.data);
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;

		case(CLIENT_Lock):
		
			status = XCLIENT_Lock();
			logStr.Format("XCLIENT_Lock");
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);
			break;
	    
		case(CLIENT_Unlock):
			
			status = XCLIENT_Unlock();
			logStr.Format("XCLIENT_Unlock");
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);			
			break;

		case(CLIENT_GetPropertyInfo):
		
			prop = (XCLIENT_PROP)propsCombo->GetCurSel();
			status = XCLIENT_GetPropertyInfo (prop, &numItems , &propType );
			logStr.Format("XCLIENT_GetPropertyInfo: prop [%d], num items [%d], prop type [%d]", prop, numItems , propType );
			XTESTAPP_LOG(logStr, status);
			Add37Msg(logStr, status);

			editParams[0]->SetWindowText(itoa(numItems, outStr, 10));
			editParams[1]->SetWindowText(itoa(propType, outStr2, 10));
			break;

		/* XQUOTA */
		case(QUOTA_GetMaxSizeInKB):
		
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xquotaId = (XQUOTA_ID)atoi(str);

			status = XQUOTA_GetMaxSizeInKB(xquotaId, &numVal);
			msgStr.Format("XQUOTA_GetMaxSizeInKB: xquotaId [%d], size [%d]",xquotaId, numVal);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(QUOTA_GetFreeSizeInKB):
		
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xquotaId = (XQUOTA_ID)atoi(str);

			status = XQUOTA_GetFreeSizeInKB(xquotaId, &numVal);
			msgStr.Format("XQUOTA_GetFreeSizeInKB: xquotaId [%d], size [%d]",xquotaId, numVal);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(QUOTA_GetUsedSizeInKB):
	
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xquotaId = (XQUOTA_ID)atoi(str);

			status = XQUOTA_GetUsedSizeInKB(xquotaId, &numVal);
			msgStr.Format("XQUOTA_GetUsedSizeInKB: xquotaId [%d], size [%d]",xquotaId, numVal);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(QUOTA_GetMaxSizeInSeconds):
		
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xquotaId = (XQUOTA_ID)atoi(str);

			status = XQUOTA_GetMaxSizeInSeconds(xquotaId, &progDuration);
			msgStr.Format("XQUOTA_GetMaxSizeInSeconds: xquotaId [%d], duration [%d]",xquotaId, progDuration);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(progDuration, outStr, 10));
			break;

		case(QUOTA_GetFreeSizeInSeconds):
		
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xquotaId = (XQUOTA_ID)atoi(str);

			status = XQUOTA_GetFreeSizeInSeconds(xquotaId, &progDuration);
			msgStr.Format("XQUOTA_GetFreeSizeInSeconds: xquotaId [%d], duration [%d]",xquotaId, progDuration);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(progDuration, outStr, 10));
			break;

		case(QUOTA_GetUsedSizeInSeconds):
	
			editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			xquotaId = (XQUOTA_ID)atoi(str);

			status = XQUOTA_GetUsedSizeInSeconds(xquotaId, &progDuration);
			msgStr.Format("XQUOTA_GetUsedSizeInSeconds: xquotaId [%d], duration [%d]",xquotaId, progDuration);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa(progDuration, outStr, 10));

			break;
		
			/*XKEYWORDS*/
		
		case(KEYWORDS_Open):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			
			if ( str == "" || str2 == "" )
				return;

			keywordsTable = (XKEYWORDS_TABLE)keywordsTblCombo->GetCurSel();
			
			keywordsHndl = (void*)atoi(str);
			strcpy((char*)keywordsName, str2);

			status =  XKEYWORDS_Open ( keywordsTable, &keywordsHndl, keywordsName);
			msgStr.Format("XKEYWORDS_Open : keywordsTable [%d], keywordsHndl [%d], keywordsName [%d]",keywordsTable, keywordsHndl, keywordsName);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);

			editParams[0]->SetWindowText(itoa((int)keywordsHndl, outStr, 10));
			break;

		case(KEYWORDS_Close):
			
			editParams[0]->GetWindowText(str);
			
			if ( str == "" )
				return;
				
			keywordsHndl = (void*)atoi(str);

			status = XKEYWORDS_Close(keywordsHndl);	
			msgStr.Format("XKEYWORDS_Close: keywordsHndl [%d]", keywordsHndl);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			break;

		case(KEYWORDS_AddKeyword):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			
			if ( str == "" || str2 == "" )
				return;

			keywordsHndl = (void*)atoi(str);
			/* TODO::: 
			status = KEYWORDS_AddKeyword();
			*/

			break;

		case(KEYWORDS_DeleteKeyword):
			
			editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);
			
			if ( str == "" || str2 == "" )
				return;

			keywordsHndl = (void*)atoi(str);
			/* TODO::
			keywordsKey  = (XKEYWORDS_KEY)atoi(str2);

			status = XKEYWORDS_DeleteKeyword(keywordsHndl, &keywordsKey);
			msgStr.Format("XKEYWORDS_DeleteKeyword: keywordsHndl [%d], keywordsKey [%d] ", keywordsHndl, keywordsKey);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			break;
			*/
		case(KEYWORDS_GetKeyword):
			/* TODO:: */
			break;
		
		case(KEYWORDS_SetFilterSortData):
			/* TODO:: */
			break;
			
		case(KEYWORDS_FindNextInView):
			/* TODO:: */
			break;

			/* XUTIL */

		case(UTIL_DiskSizeInSeconds):

			status = XUTIL_DiskSizeInSeconds( (long*) &duration);
			msgStr.Format("XUTIL_DiskSizeInSeconds: duration [%d]", duration);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText(itoa(duration, outStr, 10));
			break;

		case(UTIL_DiskUsedSizeInSeconds):

			status = XUTIL_DiskUsedSizeInSeconds( (long*) &duration);
			msgStr.Format("XUTIL_DiskUsedSizeInSeconds: duration [%d]", duration);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText(itoa(duration, outStr, 10));
			break;

		case(UTIL_DiskFreeSizeInSeconds):
							
			status = XUTIL_DiskSizeInKB(&duration);
			msgStr.Format("XUTIL_DiskSizeInKB: duration [%d]", duration);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText(itoa(duration, outStr, 10));
			break;

		case(UTIL_DiskSizeInKB):
			
			status = XUTIL_DiskSizeInKB(&numVal);
			msgStr.Format("XUTIL_DiskSizeInKB: size [%d]", numVal);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(UTIL_DiskFreeSizeInKB):
			
			status = XUTIL_DiskFreeSizeInKB(&numVal);
			msgStr.Format("XUTIL_DiskFreeSizeInKB: size [%d]", numVal);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(UTIL_DiskUsedSizeInKB):
		
			status = XUTIL_DiskUsedSizeInKB(&numVal);
			msgStr.Format("XUTIL_DiskUsedSizeInKB: size [%d]", numVal);
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText(itoa(numVal, outStr, 10));
			break;

		case(UTIL_DiskFormat):
			
			status = XUTIL_DiskFormat();
			msgStr.Format("XUTIL_DiskFormat");
			Add37Msg(msgStr, status);	
			XTESTAPP_LOG(logStr, status);
			break;
		case(UTIL_DiskCleanUp):
				status = XUTIL_DiskCleanUp();
			msgStr.Format("XUTIL_DiskCleanUp");
			Add37Msg(msgStr, status);	
			XTESTAPP_LOG(logStr, status);
			break;
		case(UTIL_Delay):
				editParams[0]->GetWindowText(str);
			if ( str == "" )
				return;

			value = atoi(str);

			status = XUTIL_Delay(value);
			msgStr.Format("XUTIL_Delay, value [%d]", value);
			Add37Msg(msgStr, status);	
			XTESTAPP_LOG(logStr, status);
			break;

		case (UTIL_GetCaHandleByCaServiceId):
                 	editParams[0]->GetWindowText(str);
			editParams[1]->GetWindowText(str2);

			if ( str == "" || str2 == "" )
				return;

			memset(&xdata, 0, sizeof(XDATA));

			strcpy((char*)xdata.data, str);
			xdata.length = atoi(str2);

			status = XUTIL_GetCaHandleByCaServiceId(xdata, &xdata2);
			msgStr.Format("XUTIL_GetCaHandleByCaServiceId, caServiceId [%s], length [%d], ca handle [%s], length [%d]", xdata.data, xdata.length, xdata2.data, xdata2.length);
			Add37Msg(msgStr, status);	
			XTESTAPP_LOG(logStr, status);
			break;

		case(UTIL_GetVersionString):

			

			status = XUTIL_GetVersionString(versionString);
			msgStr.Format("XUTIL_GetVersionString: version_string [%s]", versionString);
			Add37Msg(msgStr, status);	
			XTESTAPP_LOG(logStr, status);
			
			editParams[0]->SetWindowText((char*)versionString);
			
			break;
	
		/* XCONFLICT*/
		case(CONFLICT_Check):
			
			break;

		case(CONFLICT_Open):
			
			break;

		case(CONFLICT_Close):
		
			break;

		case(CONFLICT_IsResolved):
			
			break;

		case(CONFLICT_GetCatalog):
			
			break;

		case(CONFLICT_GetProgramId):
			
			break;

		case(UTIL_Restart):
			
			status = XUTIL_Restart();
			msgStr.Format("XUTIL_Restart");
			Add37Msg(msgStr, status);
			XTESTAPP_LOG(logStr, status);
			break;
	
		default:
			break;
	}
}

/*------------------------------------------------------------------------------------*/
void CXClient::OnSelchangeApisCombo() 
{
}

/*---------------------------------------------------------------------------*/
void CXClient::CreateParamsControls ( int numParams, CString names[])
{
	lastParamsNum = numParams;
	
	for ( int i = 0; i< numParams; i++)
	{		
		editParams[i] = new CEdit();
		staticParams[i] = new CStatic();

		staticParams[i]->Create(names[i], WS_CHILD | WS_VISIBLE  , CRect(320,70+20*i,500,85+20*i), this , 0x11+2*i);
		editParams[i]->Create( WS_CHILD | WS_VISIBLE |WS_BORDER , CRect(520,70+20*i,640,85+20*i) , this, 0x12+2*i );	

		staticParams[i]->SetFont(&myFont);
		editParams[i]->SetFont(&myFont);
	}
}


/*---------------------------------------------------------------------------*/
void CXClient::CreateOutParams(int numOutParams)
{		
	if (isOutList)
	{
		isOutList = false;
		delete outList;
	}

	outList = new CListCtrl();
	outList->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL , CRect(320,140,500,200), this , NULL);
	outList->InsertColumn(0, "client Ids", LVCFMT_LEFT,100);
	//outList->InsertColumn(1, "dest", LVCFMT_LEFT, 120);
	isOutList = true;
}


/*---------------------------------------------------------------------------*/
void CXClient::DeleteParamsControls ( int numParams, int outParams)
{
	for ( int i = 0; i< numParams; i++)
	{		
		delete editParams[i] ;
		delete staticParams[i];
	}
	for ( i = 0; i< outParams; i++)
	{		
		delete outEditParams[i] ;
		delete outStaticParams[i];
	}
	lastOutParams = 0;
	lastParamsNum = 0;

	if (isOutList)
	{
		isOutList = false;
		delete outList;
	}
}


/*---------------------------------------------------------------------------*/
void CXClient::OnSelChangeXclientProp(void)
{

}

/*---------------------------------------------------------------------------*/
void CXClient::CreateTypesCombo(void)
{

	propsCombo = new CComboBox();
	propsCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_PROPS_COMBO);
	propsCombo->SetFont(&myFont);
	propsCombo->SetDroppedWidth(450);
			
	propsCombo->AddString("E_XCLIENT_PROP_ID");
	propsCombo->AddString("E_XCLIENT_PROP_NAME");
	propsCombo->AddString("E_XCLIENT_PROP_MAX_PRIORITY");
	propsCombo->AddString("E_XCLIENT_PROP_MIN_PRIORITY");
	propsCombo->AddString("E_XCLIENT_PROP_BOOKING_PRIORITY");
	propsCombo->AddString("E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS");
	propsCombo->AddString("E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS");
	propsCombo->AddString("E_XCLIENT_PROP_VERSION");
	propsCombo->AddString("E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION");			
	propsCombo->AddString("E_XCLIENT_PROP_RESERVED_1");
	propsCombo->AddString("E_XCLIENT_PROP_RESERVED_2");
	propsCombo->AddString("E_XCLIENT_PROP_RESERVED_3");
	propsCombo->AddString("E_XCLIENT_PROP_RESERVED_4");
	propsCombo->AddString("E_XCLIENT_PROP_APP_DATA_CACHED");
	propsCombo->AddString("E_XCLIENT_PROP_RESERVED_5");	
	propsCombo->AddString("E_XCLIENT_PROP_APP_DATA_EXTENDED");

	isPropsCombo = true;		
	propsCombo->SetCurSel(1);
	OnSelChangeXclientProp();

}

/*---------------------------------------------------------------------------*/
void CXClient::OnButtonClear() 
{
	m_MsgList.DeleteAllItems();
   	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CXClient::Add37Msg(CString msg, int status)
{
	char statStr[32];
	static int messages = 0;
	m_MsgList.InsertItem(0, msg,0);					
	m_MsgList.SetItemText(0, 0, msg);
	itoa(status, statStr, 10);
	m_MsgList.SetItemText(0, 1, statStr);
	messages++;

}

/*---------------------------------------------------------------------------*/
void CXClient::OnSelchangeCatalogCombo() 
{
}


/*---------------------------------------------------------------------*\
Writes from the given txt file to the apis combo box
\*---------------------------------------------------------------------*/
bool CXClient::writeFromFile(char* file_name, char* name)
{
	char buffer[256] = {0};
	FILE *fl;
	int ch, i;
	
	if ((fl = fopen(file_name, "r"))==NULL)
		return false;

	//ch = getc(fl);

	while ( (ch = getc(fl)) != EOF) 
	{
		memset(buffer,0,sizeof(buffer));
		if (ch != 88) /* all APIs must start with 'X' (88) */
			continue;
		i = 0;
		buffer[i] = (char)ch;
		while ((ch = getc(fl)) != '\n')
		{	
			i++;
			buffer[i] = (char)ch;					
		}
		m_37_ApiCombo.AddString(buffer);		
	}

	return true;
}


/*-------------------------------------------------*/
void CXClient::OnSelchange37ApisCombo() 
{
	XSTATUS status;
	CString logStr;

	if (isPropsCombo)
	{
		isPropsCombo = false;
		delete propsCombo ;
	}

	if (isTypesCombo)
	{
		isTypesCombo = false;
		delete typesCombo ;
	}
	if(isQueryTypesCombo)
	{
		isQueryTypesCombo = false;
		delete queryTypesCombo;
	}
	if(isResolutionCombo)
	{
		isResolutionCombo = false;
		delete resolutionCombo;
	}
	if (isConflictCombo)
	{
		isConflictCombo = false;
		delete conflictCombo;
	}		
	
	/* setup */
	if (isDelModeCombo)
	{
		isDelModeCombo = false;
		delete delModeCombo ;
	}
	
	if (isLedModeCombo)
	{
		isLedModeCombo = false;
		delete ledModeCombo ;
	}

	/* keywords */
	if (isKeywordsTblCombo)
	{
		isKeywordsTblCombo = false;
		delete keywordsTblCombo;
	}

	DeleteParamsControls(lastParamsNum, lastOutParams);
//	m_ApisCombo.SetCurSel(-1);

	m_Call.EnableWindow(TRUE);

	switch(m_37_ApiCombo.GetCurSel())
	{	
	case (CATALOG_Open):
		names = new CString[2];
		names[0] = "catalog hanlde (in out)";
		names[1] = "catalog name (in)";
		CreateParamsControls (2, names);
		break;
	case (CATALOG_Close):
		names = new CString[1];
		names[0] = "catalog hanlde (in)";
		CreateParamsControls (1, names);
		break;
	case (CATALOG_SetClient):
		names = new CString[2];
		names[0] = "catalog hanlde (in)";
		names[1] = "client id (in)";
		CreateParamsControls (2, names);
		break;
	case (CATALOG_GetClient):
		names = new CString[2];
		names[0] = "catalog hanlde (in)";
		names[1] = "client id (out)";
		CreateParamsControls (2, names);
		break;
	case (CATALOG_Lock):
		names = new CString[1];
		names[0] = "catalog hanlde (in)";
		CreateParamsControls (1, names);
		break;
	case (CATALOG_Unlock):
		names = new CString[1];
		names[0] = "catalog hanlde (in)";
		CreateParamsControls (1, names);
		break;
	case (CATALOG_GetNumItems):
		names = new CString[2];
		names[0] = "catalog hanlde (in)";
		names[1] = "num items (out)";
		CreateParamsControls (2, names);
		break;
	case (CATALOG_GetItem):
		names = new CString[3];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (out)";
		names[2] = "index (in)";
		CreateParamsControls (3, names);
		break;
	case (CATALOG_GetIndex):
		names = new CString[3];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (in)";
		names[2] = "index (out)";
		CreateParamsControls (3, names);
		break;
	case (CATALOG_AddItem):
		names = new CString[7];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (out)";
		names[2] = "event id (in)";
		names[3] = "channel key (in)";
		names[4] = "time (in)";
		names[5] = "duration (in)";
		names[6] = "booking strategy (in)";

		CreateParamsControls (7, names);
		break;

	case (CATALOG_AddManualItem):
		names = new CString[8];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (out)";
		names[2] = "event id (in)";
		names[3] = "channel key (in)";
		names[4] = "time (in)";
		names[5] = "duration (in)";
		names[6] = "booking strategy (in)";
		names[7] = "frequency (in)";
		CreateParamsControls (8, names);
		break;

	case (CATALOG_AddItemFromRB):
		names = new CString[3];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (in)";
		names[2] = "new prog handle (out)";		
		CreateParamsControls (3, names);
		break;

	case (CATALOG_StartProcess):
		names = new CString[2];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (in)";		
		CreateParamsControls (2, names);
		break;

	case (CATALOG_FinishProcess):
		names = new CString[3];
		names[0] = "catalog hanlde (in)";
		names[1] = "prog handle (in)";
		names[2] = "do commit (in)";
		CreateParamsControls (3, names);				
		break;

	case (CATALOG_FinishProcessAll):
		names = new CString[2];
		names[0] = "catalog hanlde (in)";		
		names[1] = "do commnit (in)";
		CreateParamsControls (2, names);				
		break;

	case (CATALOG_FreeProgramHandle):
		names = new CString[2];
		names[0] = "catalog hanlde (in)";		
		names[1] = "prog handle(in)";
		CreateParamsControls (2, names);						
		break;

	case (CATALOG_FilterSortType):
		names = new CString[3];
		names[0] = "catalog hanlde (in)";		
		names[1] = "filter type (in)";
		names[2] = "sort type (in)";
		CreateParamsControls (3, names);						
		break;
		
	case (CATALOG_FindFirstType):
		names = new CString[3];
		names[0] = "catalog hanlde (in)";		
		names[1] = "sort type (in)";
		names[2] = "prog handle (out)";
		CreateParamsControls (3, names);
		break;

	case (CATALOG_FindNextType):

		names = new CString[4];
		names[0] = "catalog hanlde (in)";		
		names[1] = "sort type (in)";
		names[2] = "old prog handle(in)";
		names[3] = "new prog handle (out)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_SetFilterData):
		names = new CString[2];
		names[0] = "catalog handle (in)";		
		names[1] = "data (in)";
		CreateParamsControls (2, names);
		break;

	case (CATALOG_GetFilterData):
		names = new CString[2];
		names[0] = "catalog handle (in)";		
		names[1] = "data (out)";
		CreateParamsControls (2, names);
		break;

	case (CATALOG_FindById):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (out)";
		names[2] = "prog id (in)";
		CreateParamsControls (3, names);
		break;

	case (CATALOG_FindByRef):
		names = new CString[5];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (out)";
		names[2] = "channel key (in)";
		names[3] = "event id (in)";
		names[4] = "time (in)";
		CreateParamsControls (5, names);
		break;

	case (CATALOG_FindByRefAll):
		names = new CString[5];
		names[0] = "catalog handle (in)";		
		names[1] = "channel key (in)";
		names[2] = "event id (in)";
		names[3] = "time (in)";
		names[4] = "num found (out)";
		CreateParamsControls (5, names);
		break;

	case (CATALOG_FindByPropSubstring):

		names = new CString[5];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (out)";
		names[2] = "sub string (in)";
		names[3] = "prev prog handle (in)";
		names[4] = "substring search flags (in)";
		CreateParamsControls (5, names);		
		break;

	case(CATALOG_FindRecordingByDest):

		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "dest (in)";
		names[2] = "num found (out)";
		CreateParamsControls (3, names);
		break;


	case (CATALOG_GetPropertyInfo):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prop num (in)";
		names[2] = "num items (out)";
		names[3] = "prop type (out)";
		CreateParamsControls (4, names);											
		break;

	case (CATALOG_SetPropData):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "data (in)";
		CreateParamsControls (4, names);
		m_Call.EnableWindow(FALSE);
		break;

	case (CATALOG_SetPropString):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "str (in)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_SetPropNumber):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "value (in)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_SetPropBool):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "value (in)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_GetPropData):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "data (out)";
		CreateParamsControls (4, names);
		m_Call.EnableWindow(FALSE);
		break;

	case (CATALOG_GetPropString):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "string (out)";
		CreateParamsControls (4, names);		
		break;

	case (CATALOG_GetPropNumber):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "value (out)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_GetPropBool):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "value (out)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_IsPropInitialized):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "prop num (in)";
		names[3] = "is initialized (out)";
		CreateParamsControls (4, names);
		break;

	case (CATALOG_CommitDeleteItem):
		names = new CString[2];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		CreateParamsControls (2, names);
		break;

	case (CATALOG_DeleteAll):
		names = new CString[1];
		names[0] = "catalog handle (in)";				
		CreateParamsControls (1, names);
		break;

	case (CATALOG_GetProgramSizeInPercentage):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "size (out)";
		CreateParamsControls (3, names);
		break;

	case (CATALOG_GetProgramSize):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "size (out)";
		CreateParamsControls (3, names);
		break;

	case (CATALOG_GetRealDuration):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "duration (out)";
		CreateParamsControls (3, names);
		break;

	case (CATALOG_GetNumSamePPVItems):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "num items (out)";
		CreateParamsControls (3, names);	
		break;

	case (CATALOG_GetGuardTimeState):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "guard time (out)";
		CreateParamsControls (3, names);		
		break;

	case (CATALOG_GetSubtotalSizeinKB):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "capacity (out)";
		CreateParamsControls (3, names);	
		break;

	case (CATALOG_ApproxedFreeDisk):
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "add deleted (in)";
		names[2] = "remove booked (in)";
		names[3] = "size (out)";
		CreateParamsControls (4, names);	
		break;

	case (CATALOG_GetLastCopyIndex):
		names = new CString[2];
		names[0] = "catalog handle (in)";		
		names[1] = "last index (in)";
		CreateParamsControls (2, names);	
		break;
	
	case (CATALOG_SkipPointGetNum):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "num points (out)";		
		CreateParamsControls (3, names);
		break;

	case (CATALOG_SkipPointGet):
		
		names = new CString[4];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "index (in)";		
		names[3] = "duration (out)";		
		CreateParamsControls (4, names);
		break;

	case (CATALOG_SkipPointRemove):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "index (in)";		
		CreateParamsControls (3, names);
		break;

	case (CATALOG_SkipPointAdd):
		names = new CString[3];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "duration (in)";		
		CreateParamsControls (3, names);
		break;

	case (CATALOG_SkipPointGetNext):
		names = new CString[5];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "current duration (in)";		
		names[3] = "offset duration (out)";		
		names[4] = "index (out)";		
		CreateParamsControls (5, names);
		break;	 

	case (CATALOG_SkipPointGetPrevious):
		names = new CString[5];
		names[0] = "catalog handle (in)";		
		names[1] = "prog handle (in)";
		names[2] = "current duration (in)";		
		names[3] = "offset duration (out)";		
		names[4] = "index (out)";		
		CreateParamsControls (5, names);	
		break;
		
		/* End Catalog APIs */

			/* Start RCM APIs */

		case (RCM_FindJobs):
			typesCombo = new CComboBox();
			typesCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_TYPES_COMBO);
			typesCombo->SetFont(&myFont);
			typesCombo->SetDroppedWidth(450);
			typesCombo->AddString("E_XRCM_SEARCH_TYPE_UNDEF");
			typesCombo->AddString("E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID");
			typesCombo->AddString("E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION");
			typesCombo->AddString("E_XRCM_SEARCH_TYPE_LAST");
			isTypesCombo = true;		
			typesCombo->SetCurSel(1);
			OnSelChangeRcmType();
			break;

		case(RCM_GetTuneOptions):

				break;
			  
		case(RCM_GetConflictHandle):
			names = new CString[3];
			names[0] = "job handle (in)";
			names[1] = "conflict handle (out)";
			names[2] = "exists (out)";

			CreateParamsControls ( 3, names);

			conflictCombo = new CComboBox();		
			conflictCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_CONFLICT_COMBO);
			conflictCombo->SetFont(&myFont);
			conflictCombo->SetDroppedWidth(500);
			conflictCombo->AddString("E_XRCM_TYPE_UNDEF");
			conflictCombo->AddString("E_XRCM_TYPE_TUNER_IMMEDIATE");
			conflictCombo->AddString("E_XRCM_TYPE_TUNER_BOOKING");
			conflictCombo->AddString("E_XRCM_TYPE_DISK_IMMEDIATE");
			conflictCombo->AddString("E_XRCM_TYPE_DISK_BOOKING");
			conflictCombo->AddString("E_XRCM_TYPE_TUNER_BOOKING_HIGHER_PRIORITY");
			conflictCombo->AddString("E_XRCM_TYPE_LAST");
			isConflictCombo = true;
			break;

	
		case(RCM_ReleaseConflictHandle):
			names = new CString[1];
			names[0] = "conflict handle (in)";
			CreateParamsControls ( 1, names);				
			break;
				
		case(RCM_GetConflictInfo):

			break;

		case(RCM_IsResolved):

			break;
	
		case(RCM_BeginConflictSession):
			names = new CString[2];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (out)";
			CreateParamsControls ( 2, names);
			break;

		case(RCM_EndConflictSession):				
			names = new CString[2];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			CreateParamsControls (2, names);	
			break;

		case(RCM_OpenQuery):
			
			names = new CString[4];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "consider resolution (in)";
			names[3] = "query handle (out)";
			
			CreateParamsControls (4, names);
			
  			queryTypesCombo = new CComboBox();
			queryTypesCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_QUERY_TYPES_COMBO);
			queryTypesCombo->SetFont(&myFont);
			queryTypesCombo->SetDroppedWidth(500);
			queryTypesCombo->AddString("E_XRCM_SEARCH_TYPE_UNDEF");
			queryTypesCombo->AddString("E_XRCM_QUERY_TYPE_BOOKING_TUNER_BASIC");
			queryTypesCombo->AddString("E_XRCM_QUERY_TYPE_BOOKING_TUNER_ADVANCED");
  			queryTypesCombo->AddString("E_XRCM_QUERY_TYPE_DYNAMIC_DISK");
			queryTypesCombo->AddString("E_XRCM_QUERY_TYPE_REMINDER");
			queryTypesCombo->AddString("E_XRCM_SEARCH_TYPE_LAST");
			isQueryTypesCombo = true;
			break;

		case(RCM_CloseQuery ):
			
			names = new CString[3];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";		
			CreateParamsControls (3, names);
			break;

		case(RCM_QueryGetNextJobs):
			
			names = new CString[6];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";
			names[3] = "max jobs (in)";
			names[4] = "actual num jobs (out)";
			names[5] = "is all (out)";
			CreateParamsControls (6, names);
			break;
			
		case(RCM_QueryGetNextSets ):       
			
			names = new CString[8];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";
			names[3] = "max sets (in)";
			names[4] = "num sets (out)";
			names[5] = "max jobs (in)";
			names[6] = "actual num jobs (out)";
			names[7] = "is all (out)";
			CreateParamsControls (8, names);
			m_Call.EnableWindow(FALSE);
			break;

		case(RCM_QueryGetPrevJobs ):
			
			names = new CString[6];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";
			names[3] = "max jobs (in)";
			names[4] = "actual num jobs (out)";
			names[5] = "is all (out)";
			CreateParamsControls (6, names);
			break;

		case(RCM_QueryGetPrevSets):
			
			names = new CString[8];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";
			names[3] = "max sets (in)";
			names[4] = "num sets (out)";
			names[5] = "max jobs (in)";
			names[6] = "actual num jobs";
			names[7] = "is all (out)";
			CreateParamsControls (8, names);
			m_Call.EnableWindow(FALSE);
			break;	
			
		case(RCM_QueryGetNumSets):
			
			names = new CString[4];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";
			names[3] = "num sets (out)";	
			CreateParamsControls (4, names);
			break;

		case(RCM_QueryGetNumJobs):
				
			names = new CString[5];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "query handle (in)";
			names[3] = "set index (in)";
			names[4] = "num jobs (out)";
			CreateParamsControls (5, names);
			break;

		case(RCM_UpdateResolution):
	
			names = new CString[6];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "job handle (in)";			
			names[3] = "cancel info type(in)";
			names[4] = "is timeout(in)";
			names[5] = "reserved(in)";
			
			CreateParamsControls (6, names);

			resolutionCombo = new CComboBox();
			resolutionCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_RESOLUTION_COMBO);
			resolutionCombo->SetFont(&myFont);
			resolutionCombo->SetDroppedWidth(500);
			resolutionCombo->AddString("E_XRCM_RES_ACTION_UNDEF");
			resolutionCombo->AddString("E_XRCM_RES_ACTION_CANCEL");
			resolutionCombo->AddString("E_XRCM_RES_ACTION_RESTORE");
			resolutionCombo->AddString("E_XRCM_RES_ACTION_LAST");
			isResolutionCombo = true;
			break;

		case(RCM_ResetResolution):
			
			names = new CString[2];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			CreateParamsControls (2, names);
			break;

		case(RCM_CommitResolution ):
			names = new CString[4];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "only if resolved (in)";
			names[3] = "is resolved (out)";		
			CreateParamsControls (4, names);
			break;

		case(RCM_TestResolution):
			names = new CString[6];
			names[0] = "conflict handle (in)";
			names[1] = "session handle (in)";
			names[2] = "is resolved (out)";
			CreateParamsControls (3, names);
			m_Call.EnableWindow(FALSE);
			break;

		case(RCM_ResolutionIsJobCancelled):
			
			break;
		case(RCM_GetInitiatingJob):
			names = new CString[2];
			names[0] = "conflict handle (in)";
			names[1] = "job handle (out)";
			CreateParamsControls (2, names);
			break;

	/* end XRCM APIs */


	/* start XSETUP APIs */

		case(SETUP_SetFavoriteAudioLanguage):
		
			names = new CString[2];
			names[0] = "data (in out)";
			names[1] = "length (in out)";
			CreateParamsControls (2, names);
			break;

		case(SETUP_GetFavoriteAudioLanguage):
			
			names = new CString[2];
			names[0] = "data (in out)";
			names[1] = "length (in out)";
			CreateParamsControls (2, names);
			break;

		case(SETUP_SetFavoriteSubtitleLanguage):
			
			names = new CString[2];
			names[0] = "data (in out)";
			names[1] = "length (in out)";
			CreateParamsControls (2, names);
			break;

		case(SETUP_GetFavoriteSubtitleLanguage):
			
			names = new CString[2];
			names[0] = "data (in out)";
			names[1] = "length (in out)";
			CreateParamsControls (2, names);
			break;

		case(SETUP_SetClosedCaptions):
		
			names = new CString[1];
			names[0] = "on (BOOL) (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetClosedCaptions):
				
			names = new CString[1];
			names[0] = "on (BOOL) (out)";			
			CreateParamsControls (1, names);
			break;
			
		case(SETUP_SetShowRedundantSubtitle ):
							
			names = new CString[1];
			names[0] = "show (BOOL) (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetShowRedundantSubtitle):
				
			names = new CString[1];
			names[0] = "show (BOOL) (out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetTimeBeforeReminder):
					
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetTimeBeforeReminder):
					
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;
			
		case(SETUP_SetDiskSizeLimit):
			
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetDiskSizeLimit):
						
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;
			
		case(SETUP_SetDefaultAverageBitrate):
			
			names = new CString[1];
			names[0] = "bitrate (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetDefaultAverageBitrate):
			
			names = new CString[1];
			names[0] = "bitrate(out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetAllowedLatency):
		
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;
			
		case(SETUP_GetAllowedLatency):
			
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetDeletionMode):
			
			delModeCombo = new CComboBox();
			delModeCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_TYPES_COMBO);
			delModeCombo->SetFont(&myFont);
			delModeCombo->SetDroppedWidth(450);
			delModeCombo->AddString("E_XDEL_MODE_AUTO");
			delModeCombo->AddString("E_XDEL_MODE_WARN");
			delModeCombo->AddString("E_XDEL_MODE_MANUAL");			
			isDelModeCombo = true;		
			delModeCombo->SetCurSel(0);			
			break;

		case(SETUP_GetDeletionMode):
			
			delModeCombo = new CComboBox();
			delModeCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_TYPES_COMBO);
			delModeCombo->SetFont(&myFont);
			delModeCombo->SetDroppedWidth(450);
			delModeCombo->AddString("E_XDEL_MODE_AUTO");
			delModeCombo->AddString("E_XDEL_MODE_WARN");
			delModeCombo->AddString("E_XDEL_MODE_MANUAL");			
			isDelModeCombo = true;		
//			delModeCombo->SetCurSel(0);			
			break;

		case(SETUP_SetLedMode):
			
			ledModeCombo = new CComboBox();
			ledModeCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_TYPES_COMBO);
			ledModeCombo->SetFont(&myFont);
			ledModeCombo->SetDroppedWidth(450);
			ledModeCombo->AddString("E_XLED_MODE_OFF");
			ledModeCombo->AddString("E_XLED_MODE_NORMAL");
			ledModeCombo->AddString("E_XLED_MODE_DEMO");			
			isLedModeCombo = true;		
			ledModeCombo->SetCurSel(0);		
			break;

		case(SETUP_GetLedMode):
			
			ledModeCombo = new CComboBox();
			ledModeCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_TYPES_COMBO);
			ledModeCombo->SetFont(&myFont);
			ledModeCombo->SetDroppedWidth(450);
			ledModeCombo->AddString("E_XLED_MODE_OFF");
			ledModeCombo->AddString("E_XLED_MODE_NORMAL");
			ledModeCombo->AddString("E_XLED_MODE_DEMO");			
			isLedModeCombo = true;		
			break;

		case(SETUP_GetLastPlayedProg):
			
			names = new CString[1];
			names[0] = "prog id (out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetEndRecordGuardTime):
			
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetEndRecordGuardTime):
			
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetStartRecordGuardTime):
			
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetStartRecordGuardTime):
					
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;
					
		case(SETUP_SetGracePeriod):
			
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetGracePeriod):
			
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetReviewBufferDuration):
			
			names = new CString[1];
			names[0] = "duration (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetReviewBufferDuration):
					
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_SetNumAvailableTuners):
			
			names = new CString[1];
			names[0] = "num tuners (in)";			
			CreateParamsControls (1, names);
			break;

		case(SETUP_GetNumAvailableTuners):
			names = new CString[1];
			names[0] = "num tuners (out)";			
			CreateParamsControls (1, names);
			break;	
			
	
		/* end: XSETUP APIs */

		/* start: XPVR APIs  */
		
	
	
	

			/* end: XPVR APIs */
			/* start: XCLIENT APIs */
	
		case(CLIENT_Add):
	
			names = new CString[2];
			names[0] = "client name (in)";
			names[1] = "client id (out)";
			CreateParamsControls (2, names);
			break;
						
		case(CLIENT_Delete):				
			names = new CString[1];					
			names[0] = "client id (in)";			
			CreateParamsControls (1, names);
			break;

		case(CLIENT_FindByName):

			names = new CString[2];
			names[0] = "client name (in)";
			names[1] = "client id (out)";
			CreateParamsControls (2, names);
			break;

		case(CLIENT_Open):

			names = new CString[3];
			names[0] = "client id (in)";
			names[1] = "notify type (in)";
			names[2] = "notify function (in)";
			CreateParamsControls (3, names);
			break;

		case(CLIENT_Close):
			names = new CString[1];		
			names[0] = "client id (in)";
			CreateParamsControls (1, names);
			break;

		case(CLIENT_IsOpen):

			names = new CString[2];
			names[0] = "client id (in)";
			names[1] = "is open (out)";
			CreateParamsControls (2, names);
			break;

		case(CLIENT_SetPropNumber):
			
			names = new CString[2];
			names[0] = "client id (in)";
			names[1] = "value (in)";	
			CreateParamsControls (2, names);
			CreateTypesCombo();
			break;

		case(CLIENT_GetPropNumber):
			names = new CString[2];
			names[0] = "client id (in)";	
			names[1] = "value (out)";
			CreateParamsControls (2, names);
			CreateTypesCombo();	
			break;

		case(CLIENT_SetPropString):

			names = new CString[2];
			names[0] = "client id (in)";
			names[1] = "value (in)";
			CreateParamsControls (2, names);
			CreateTypesCombo();
			break;

		case(CLIENT_GetPropString):
	
			names = new CString[2];
			names[0] = "client id (in)";		
			names[1] = "value (out)";
			CreateParamsControls (2, names);
			CreateTypesCombo();
			break;

		case(CLIENT_SetPropData):
				
			names = new CString[2];
			names[0] = "client id (in)";
			names[1] = "data (in)";
			CreateParamsControls (2, names);
			CreateTypesCombo();
			break;

		case(CLIENT_GetPropData):
		
			names = new CString[3];
			names[0] = "client id (in)";
			names[1] = "data length (out)";
			names[2] = "data (out)";
			CreateParamsControls (3, names);
			CreateTypesCombo();
			break;

		case(CLIENT_Lock):
			/* NO PARAMETERS!!! */
			break;
	    
		case(CLIENT_Unlock):
			/* NO PARAMETERS!!! */
			break;

		case(CLIENT_GetPropertyInfo):
			names = new CString[2];
			names[0] = "num items (out)";
			names[1] = "prop type (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;

		/* XQUOTA */
		case(QUOTA_GetMaxSizeInKB):
			
			names = new CString[2];
			names[0] = "quota id (in)";
			names[1] = "size (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;

		case(QUOTA_GetFreeSizeInKB):
			
			names = new CString[2];
			names[0] = "quota id (in)";
			names[1] = "size (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;

		case(QUOTA_GetUsedSizeInKB):
	
			names = new CString[2];
			names[0] = "quota id (in)";
			names[1] = "size (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;

		case(QUOTA_GetMaxSizeInSeconds):
				
			names = new CString[2];
			names[0] = "quota id (in)";
			names[1] = "duration (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;

		case(QUOTA_GetFreeSizeInSeconds):
			
			names = new CString[2];
			names[0] = "quota id (in)";
			names[1] = "duration (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;

		case(QUOTA_GetUsedSizeInSeconds):

			names = new CString[2];
			names[0] = "quota id (in)";
			names[1] = "duration (out)";
			CreateTypesCombo();
			CreateParamsControls (2, names);
			break;
		
			
			/*XKEYWORDS*/
		
		case(KEYWORDS_Open):
			
			names = new CString[2];			
			names[0] = "keywords handle (in out)";			
			names[1] = "keywords name (in)";		
			CreateParamsControls (2, names);

			keywordsTblCombo = new CComboBox();
			
			keywordsTblCombo->Create(WS_CHILD|WS_VISIBLE|WS_BORDER|CBS_DROPDOWNLIST|WS_VSCROLL , CRect(320,40,670,140), this , IDC_TYPES_COMBO);
			keywordsTblCombo->SetFont(&myFont);
			keywordsTblCombo->SetDroppedWidth(450);
			keywordsTblCombo->AddString("E_XRCM_SEARCH_TYPE_UNDEF");
			keywordsTblCombo->AddString("E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID");
			keywordsTblCombo->AddString("E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION");
			keywordsTblCombo->AddString("E_XRCM_SEARCH_TYPE_LAST");
			isKeywordsTblCombo = true;		
			keywordsTblCombo->SetCurSel(1);
			
			break;

		case(KEYWORDS_Close):
			
			names = new CString[1];
			names[0] = "keywords_handle (in)";					
			CreateParamsControls (1, names);
			break;

		case(KEYWORDS_AddKeyword):
			// with union
			break;

		case(KEYWORDS_DeleteKeyword):
			
			names = new CString[2];
			names[0] = "keywords_handle (in)";					
			names[1] = "keywords key (out)";					
			CreateParamsControls (2, names);
			break;

		case(KEYWORDS_GetKeyword):
			//with union
			break;

		case(KEYWORDS_SetFilterSortData):
				//with union
			break;
			
		case(KEYWORDS_FindNextInView):
				//with union
			break;

			/* XUTIL */
		
		case(UTIL_DiskSizeInSeconds):
			
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(UTIL_DiskUsedSizeInSeconds):

			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(UTIL_DiskFreeSizeInSeconds):
							
			names = new CString[1];
			names[0] = "duration (out)";			
			CreateParamsControls (1, names);
			break;

		case(UTIL_DiskSizeInKB):
			
			names = new CString[1];
			names[0] = "size (out)";			
			CreateParamsControls (1, names);
			break;

		case(UTIL_DiskFreeSizeInKB):
			
			names = new CString[1];
			names[0] = "size (out)";			
			CreateParamsControls (1, names);
			break;

		case(UTIL_DiskUsedSizeInKB):
		
			names = new CString[1];
			names[0] = "size (out)";			
			CreateParamsControls (1, names);
			break;

		case(UTIL_DiskFormat):
		/* no parameters!!! */
			break;

		case(UTIL_DiskCleanUp):
				/* no parameters!!! */
			break;
		case(UTIL_Delay):
                    	names = new CString[1];
			names[0] = "value (in)";			
			CreateParamsControls (1, names);
			
			break;
	
		case (UTIL_GetCaHandleByCaServiceId):
                	names = new CString[4];
			names[0] = "caServiceId:data (in)";			
			names[1] = "caServiceId:length (in)";			
			names[2] = "pCaHandle:data (out)";			
			names[3] = "pCaHandle:length (out)";			
			CreateParamsControls (4, names);
			break;

		case(UTIL_GetVersionString):

			names = new CString[1];
			names[0] = "version string (out)";			
			CreateParamsControls (1, names);
			break;

			/* XCONFLICT*/
		case(CONFLICT_Check):
			
			break;
		case(CONFLICT_Open):
			
			break;
		case(CONFLICT_Close):
		
			break;
		case(CONFLICT_IsResolved):
			
			break;
		case(CONFLICT_GetCatalog):
			
			break;
		case(CONFLICT_GetProgramId):
			
			break;
	

	/* start: XPVR APIs  */
		
		case(PVR_GetCurrentStream):

			break;

		case(PVR_StopCurrentRecording):

			break;

		case(PVR_GetProgramId):

			break;

	
		case(PVR_GetConnId):

			break;

		case(PVR_GetXconnConnId):

			break;

		case(PVR_QueryMWInfo):
			break;

		case(PVR_QueryStreamComponent):

			break;

	
		case(PVR_StartPlay):

			break;
				
		case(PVR_StartPlayEx):

			break;

		case(PVR_StopPlay):
	names = new CString[2];
			names[0] = "play_handle (in)";
			names[1] = "stop mode (in)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_SetSpeed):

			names = new CString[2];
			names[0] = "play_handle (in)";
			names[1] = "speed (in)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_GetSpeed):
	names = new CString[2];
			names[0] = "play_handle (in)";
			names[1] = "stop mode (out)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_SetPosition):
	names = new CString[3];
			names[0] = "play_handle (in)";
			names[1] = "origin (in)";			
			names[2] = "position_in_ms (in)";			
			CreateParamsControls (3, names);

			break;

		case(PVR_GetPosition):
	names = new CString[2];
			names[0] = "play_handle (in)";
			names[1] = "position (out)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_GetPlayInterruptionReason):
	names = new CString[2];
			names[0] = "play xcon (in)";
			names[1] = " Last reason(out)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_ConfigLiveViewing):
			break;

		case(PVR_StopLiveViewing):
	names = new CString[1];
			names[0] = "live xcon (in)";			
			CreateParamsControls (1, names);
			break;

		case(PVR_GetLiveXconnection):
		
			names = new CString[2];
			names[0] = "dest (in)";
			names[1] = "live xcon (out)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_GetLiveTuner):
	names = new CString[2];
			names[0] = "dest (in)";
			names[1] = "tuner num (out)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_GetTuningState):
	
			names = new CString[2];
			names[0] = "tuning state (out)";
			names[1] = "duration(out)";			
			CreateParamsControls (2, names);
			break;

		case(PVR_StartReviewBuffer):
			break;


		case(PVR_StopReviewBuffer):
			break;

		case(PVR_GetReviewBufferInfo):
			break;

		case(PVR_GetSaveRB_NumItems):
			break;

		case(PVR_StartPlayReviewBuffer):
			break;

		case(PVR_IsInReviewBufferDepth):
			names = new CString[2];
			names[0] = "RB handle (in)";	
			names[1] = "Info (out)";
			CreateParamsControls (2, names);
			break;

		case(PVR_IsXconUsedByReviewBuffer):
                      	names = new CString[2];
			names[0] = "xconnection (in)";
			names[1] = "is used (out)";
			CreateParamsControls (2, names);
			break;



			/* end: XPVR APIs */


		case(UTIL_Restart):
		       /* no parameters!!! */
			break;
	
	}
}


/*---------------------------------------------------------------------------*/
void CXClient::OnSelChangeRcmType()
{	
	DeleteParamsControls(lastParamsNum, lastOutParams);

	int curSel = typesCombo->GetCurSel();
	switch(curSel)
	{
	case E_XRCM_SEARCH_TYPE_UNDEF:
		break;
	case E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID:

		names = new CString[4];
		names[0] = "program id (in)";
		names[1] = "max jobs (in)";
		names[2] = "actual num jobs (out)";
		names[3] = "is all (out)";

		CreateParamsControls(4, names);
		break;

	case E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION:

		names = new CString[5];
		names[0] = "tag (in)";
		names[1] = "decoder id (in)";
		names[2] = "max jobs (in)";
		names[3] = "actual num jobs (out) ";
		names[4] = "is all (out)";

		CreateParamsControls ( 5, names);

		break;
	case E_XRCM_SEARCH_TYPE_LAST:
		break;
	default:
		break;
	}
}


#endif 
