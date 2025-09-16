#if !defined(AFX_XCLIENT_H__A31EAD6E_1169_4985_9860_AF3B5DC0D9C6__INCLUDED_)
#define AFX_XCLIENT_H__A31EAD6E_1169_4985_9860_AF3B5DC0D9C6__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// X37Apis_DD.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// X37Apis dialog

class CXClient : public CPropertyPage
{
	DECLARE_DYNCREATE(CXClient)

// Construction
public:
	CXClient();
	~CXClient();
	void CreateParamsControls ( int numParams, CString names[]);
	void DeleteParamsControls ( int numParams, int outParams);
	void CreateOutParams(int numOutParams);
	void OnSelChangeXclientProp(void);
	void CreateTypesCombo(void);
	void Add37Msg(CString msg, int status);
	void OnSelChangeRcmType(void);

// Dialog Data
	//{{AFX_DATA(CXClient)
	enum { IDD = IDD_XCLIENT };
	CComboBox	m_37_ApiCombo;
	CListCtrl	m_MsgList;
	CButton		m_Call;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CXClient)
	public:
	virtual void OnFinalRelease();
	protected:	
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	//}}AFX_VIRTUAL

// Implementation
private:
	
	CEdit *editParams[30];
	CStatic *staticParams[30];
	CEdit *outEditParams[30];
	CStatic *outStaticParams[30];
	CFont myFont;
	CString *names;

	CComboBox *propsCombo;
	bool isPropsCombo;

	CListCtrl *outList;
	bool isOutList;

	/* for rcm apis */
	CComboBox *typesCombo;
	CComboBox *queryTypesCombo;
	CComboBox *resolutionCombo;
	CComboBox *conflictCombo;

	bool isTypesCombo;
	bool isQueryTypesCombo;
	bool isResolutionCombo;
	bool isConflictCombo;
	/* end : for rcm apis*/


	/* for xsetup apis */
	CComboBox *delModeCombo;
	CComboBox *ledModeCombo;

	bool isDelModeCombo;
	bool isLedModeCombo;
	/* end : setup */

	/* for keywords apis */
	CComboBox *keywordsTblCombo;
	bool isKeywordsTblCombo;

	/* end: keywords apis */

	bool writeFromFile(char* file_name, char* name);

protected:
	// Generated message map functions
	//{{AFX_MSG(CXClient)
	afx_msg void OnButtonCall();
	afx_msg void OnSelchangeApisCombo();
	afx_msg void OnButtonClear();
	afx_msg void OnSelchangeCatalogCombo();
	afx_msg void OnSelchange37ApisCombo();
	afx_msg void OnEditchange37ApisCombo();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

	typedef enum {
	
		CATALOG_Open,
	    CATALOG_Close,
	    CATALOG_SetClient,
	    CATALOG_GetClient,
	    CATALOG_Lock,
	    CATALOG_Unlock,
	    CATALOG_GetNumItems,
	    CATALOG_GetItem,
	    CATALOG_GetIndex,
	    CATALOG_AddItem,
	    CATALOG_AddManualItem,
	    CATALOG_AddItemFromRB,
	    CATALOG_StartProcess,
	    CATALOG_FinishProcess,
	    CATALOG_FinishProcessAll,
	    CATALOG_FreeProgramHandle,
	    CATALOG_FilterSortType,
	    CATALOG_FindFirstType,
	    CATALOG_FindNextType,
	    CATALOG_FindPrevType,
	    CATALOG_SetFilterData,
	    CATALOG_GetFilterData,
	    CATALOG_FindById,
	    CATALOG_FindByRef,
	    CATALOG_FindByRefAll,
	    CATALOG_FindByPropSubstring,
	    CATALOG_FindRecordingByDest,
	    CATALOG_GetPropertyInfo,
	    CATALOG_SetPropData,
	    CATALOG_SetPropString,
	    CATALOG_SetPropNumber,
	    CATALOG_SetPropBool,
	    CATALOG_GetPropData,
	    CATALOG_GetPropString,
	    CATALOG_GetPropNumber,
	    CATALOG_GetPropBool,
	    CATALOG_IsPropInitialized,
	    CATALOG_CopyProperties,
	    CATALOG_CommitDeleteItem,
	    CATALOG_DeleteAll,
	    CATALOG_GetProgramSizeInPercentage,
	    CATALOG_GetProgramSize,
	    CATALOG_GetRealDuration,
	    CATALOG_GetNumSamePPVItems,
	    CATALOG_GetGuardTimeState,
	    CATALOG_GetSubtotalSizeinKB,
	    CATALOG_ApproxedFreeDisk,
	    CATALOG_GetLastCopyIndex,
	    CATALOG_CreateTestRecordings,
	    CATALOG_SkipPointGetNum,
	    CATALOG_SkipPointGet,
	    CATALOG_SkipPointRemove,
	    CATALOG_SkipPointAdd,
	    CATALOG_SkipPointGetNext,	 
		CATALOG_SkipPointGetPrevious ,
    	RCM_FindJobs ,
		RCM_GetTuneOptions,	 ////	
		RCM_GetConflictHandle,
		RCM_ReleaseConflictHandle,
		RCM_GetConflictInfo,  ///
		RCM_IsResolved,	 ////
		RCM_BeginConflictSession,
		RCM_EndConflictSession,
		RCM_OpenQuery,
		RCM_CloseQuery,
		RCM_QueryGetNextJobs,
		RCM_QueryGetNextSets,
		RCM_QueryGetPrevJobs,
		RCM_QueryGetPrevSets,
		RCM_QueryGetNumSets,
		RCM_QueryGetNumJobs,
		RCM_UpdateResolution,
		RCM_ResetResolution,
		RCM_CommitResolution,
		RCM_TestResolution,
		RCM_ResolutionIsJobCancelled,
		RCM_GetInitiatingJob,
		SETUP_SetFavoriteAudioLanguage  ,
		SETUP_GetFavoriteAudioLanguage  ,
		SETUP_SetFavoriteSubtitleLanguage,  
		SETUP_GetFavoriteSubtitleLanguage , 
		SETUP_SetClosedCaptions ,
		SETUP_GetClosedCaptions  ,
		SETUP_SetShowRedundantSubtitle ,
		SETUP_GetShowRedundantSubtitle  ,
		SETUP_SetTimeBeforeReminder  ,
		SETUP_GetTimeBeforeReminder  ,
		SETUP_SetDiskSizeLimit  ,
		SETUP_GetDiskSizeLimit  ,
		SETUP_SetDefaultAverageBitrate  ,
		SETUP_GetDefaultAverageBitrate  ,
		SETUP_SetAllowedLatency  ,
		SETUP_GetAllowedLatency  ,
		SETUP_SetDeletionMode  ,
		SETUP_GetDeletionMode  ,
		SETUP_SetLedMode  ,
		SETUP_GetLedMode  ,
		SETUP_GetLastPlayedProg  ,
		SETUP_SetEndRecordGuardTime  ,
		SETUP_GetEndRecordGuardTime  ,
		SETUP_SetStartRecordGuardTime , 
		SETUP_GetStartRecordGuardTime  ,
		SETUP_SetGracePeriod  ,
		SETUP_GetGracePeriod  ,
		SETUP_SetReviewBufferDuration  ,
		SETUP_GetReviewBufferDuration  ,
		SETUP_SetNumAvailableTuners  ,
		SETUP_GetNumAvailableTuners  ,
		SETUP_SetMWConfig  ,
		SETUP_GetMWConfig  ,
		PVR_SetEnabled ,
		PVR_GetEnabled ,
		PVR_StopCurrentRecording,
		PVR_GetProgramInfo,
		PVR_GetXconnConnId,
		PVR_QueryStreamComponent,
		PVR_GetXconnInfo,
		PVR_FindXconnByDest,
		PVR_StartPlay,
		PVR_StartPlayEx, ////
		PVR_StopPlay,
		PVR_SetSpeed,
		PVR_GetSpeed,
		PVR_SetPosition,
		PVR_GetPosition,
		PVR_GetRecordTime,
		PVR_GetPlayInterruptionReason,
		PVR_StartLive,
		PVR_StopLiveViewing,
		PVR_StopLiveOnDestination,
		PVR_GetLiveXconnection,
		PVR_GetLiveTuner,
		PVR_GetTuningState,
		PVR_RB_StartReviewBuffer  ,
		PVR_RB_StopReviewBuffer,
		PVR_RB_GetReviewBufferInfo,
		PVR_RB_StartPlayReviewBuffer,
		PVR_IsInReviewBufferDepth,
		PVR_AddDestinationClient ,
		PVR_RemoveDestinationClient ,
		PVR_GetDestinationClients ,
		PVR_GetClientDestinations ,
		CLIENT_Add ,
		CLIENT_Delete ,
		CLIENT_FindByName ,
		CLIENT_Open ,
		CLIENT_Close ,
		CLIENT_IsOpen ,
		CLIENT_SetPropNumber ,
		CLIENT_GetPropNumber ,
		CLIENT_SetPropString ,
		CLIENT_GetPropString ,
		CLIENT_SetPropData ,
		CLIENT_GetPropData ,
		CLIENT_Lock ,
		CLIENT_Unlock, 
		CLIENT_GetPropertyInfo  ,
		CLIENT_SendNotification ,
		QUOTA_GetMaxSizeInKB ,
		QUOTA_GetFreeSizeInKB ,
		QUOTA_GetUsedSizeInKB ,
		QUOTA_GetMaxSizeInSeconds ,
		QUOTA_GetFreeSizeInSeconds ,
		QUOTA_GetUsedSizeInSeconds ,
		KEYWORDS_Open  ,
		KEYWORDS_Close  ,
		KEYWORDS_AddKeyword  ,
		KEYWORDS_DeleteKeyword,  
		KEYWORDS_GetKeyword  ,
		KEYWORDS_SetFilterSortData ,
		KEYWORDS_FindNextInView  ,
		UTIL_DiskSizeInSeconds,
		UTIL_DiskUsedSizeInSeconds,
		UTIL_DiskFreeSizeInSeconds,
		UTIL_DiskSizeInKB  ,
		UTIL_DiskFreeSizeInKB  ,
		UTIL_DiskUsedSizeInKB  ,
		UTIL_DiskFormat ,
		UTIL_GetCaHandleByCaServiceId,
		UTIL_GetVersionString,
		UTIL_DiskCleanUp ,
		UTIL_Delay ,
		UTIL_XTV_Term ,
		CONFLICT_Check ,
		CONFLICT_Open ,
		CONFLICT_Close ,
		CONFLICT_IsResolved ,
		CONFLICT_GetCatalog ,
		CONFLICT_GetProgramId,  
		PVR_GetCurrentStream,
		PVR_GetProgramId,
		PVR_GetConnId,
		PVR_QueryMWInfo,
		PVR_ConfigLiveViewing,
		PVR_StartReviewBuffer,
		PVR_StopReviewBuffer,
		PVR_GetReviewBufferInfo,
		PVR_GetSaveRB_NumItems,
		PVR_StartPlayReviewBuffer,
		PVR_IsXconUsedByReviewBuffer,
		UTIL_Restart


} X37_APIS;

	// Generated OLE dispatch map functions
	//{{AFX_DISPATCH(CXClient)
		// NOTE - the ClassWizard will add and remove member functions here.
	//}}AFX_DISPATCH
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_XCLIENT_H__A31EAD6E_1169_4985_9860_AF3B5DC0D9C6__INCLUDED_)
