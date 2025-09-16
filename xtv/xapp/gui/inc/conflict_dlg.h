#if !defined(AFX_ONFLICTDLG_H__A97C97DD_485E_4CB5_950A_0EDB2ACB4D80__INCLUDED_)
#define AFX_ONFLICTDLG_H__A97C97DD_485E_4CB5_950A_0EDB2ACB4D80__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// onflictDlg.h : header file
//

#define CONFLICT_MENU_ENTRIES 12
/////////////////////////////////////////////////////////////////////////////
// ConflictDlg dialog

enum XAPP_CONFLICT_TYPE
	{		
	//	RECORDING_CLASH,    /* Tuner+Disk booking clash of a recording */			
	//	REMINDER_CLASH,     /* Tuner+Disk booking clash of a reminder  */			
	//	TUNER_IMMEDIATE,    /* When trying to start live  */			
	//	DISK_IMMEDIATE,     /*  */			
	//	ONE_MINUTE_BEFORE  /* By notification - */			
	
	};

//JU@NDS for XTV6 : for new RCM XTV 6 RCM_MAX_JOBS is denined in rcm\plugins_repository\generic\inc\rcm_proj_defs.h

#if (defined  (XAPP_PROJECT_RCM_ON_2SR) || defined (XAPP_PROJECT_DD ) || defined (XAPP_PROJECT_USE_RCM)) && !defined (XAPP_PROJECT_XTV6)
#define RCM_MAX_JOBS 20 /* 100 */
#endif


class ConflictDlg :  public CEventDisplayPage
{
// Construction
public:

	void SetInitiatorID(XULONG ID);
	ConflictDlg(CWnd* pParent = NULL);   // standard constructor
    virtual BOOL OnInitDialog();
	void SetIsBook(bool *isBook);
	void SetConflictHandle(XRCM_CONFLICT_HANDLE ConfHandle);
	void StartQuery(XRCM_QUERY_TYPE type);
  	void SetSessionHandle(XRCM_SESSION_HANDLE session);
	void DisplayDiskInfo(void);
	void SetConfType ( XAPP_RCM_CLASH_TYPE type ) ;
	void writeQueryType(XRCM_QUERY_TYPE type);
	void SetResolvedValue(XBOOL *res);
	virtual XULONG GetMaxItems();
// Dialog Data
	//{{AFX_DATA(ConflictDlg)
	enum { IDD = IDD_CONFL_PAGE };
	CButton	m_Monitored;
	CButton	m_StaticApis;
	CButton	m_FinishTrue;
	CButton	m_FinishFalse;
	CButton	m_StaticOperations;
	CButton	m_Update;
	CButton	m_CommitIfResolved;
	CButton	m_Commit;
	CButton	m_Done;
	CButton	m_IsResolved;
	CButton	m_DeleteItem;
	CButton	m_Cancel;
	CButton	m_Advanced;
	CButton m_StdBy;// //By snigdha for MR
	CStatic m_standby;//Snigdhad:For MR
	CButton	m_Basic;
	CListCtrl	m_ConflictList;
	CString	m_ConfType;
	CString	m_QueryType;
	CString m_AdditionalInfo;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(ConflictDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(ConflictDlg)
	afx_msg void OnDeleteConflictItem();
	virtual void OnCancel();
	virtual void OnOK();
	afx_msg void OnAdvanced();
	afx_msg void OnBasic();	
	afx_msg void OnIsResolved();	
	afx_msg void OnUpdate();	
	afx_msg void OnCommit();
	afx_msg void OnCommitIfResolved();
	afx_msg void OnFinishFalse();
	afx_msg void OnFinishTrue();
	afx_msg void OnMonitored();
	afx_msg void OnStnandBy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
		
	XCATHANDLE m_CatalogHandle; //The initiator's one
    XCLIENT_ID m_ClientId; 
	XULONG	m_CatalogNumItems;
	XUSHORT m_ProgHandle[XAPP_RCM_MAX_JOBS];
	CEventData m_EventList[CONFLICT_MENU_ENTRIES];
	CListCtrl	*m_ConflictsList;

    XULONG m_ProgramInitiatorId;
    XULONG m_NumItems;//conflict items without initiator

	void DisplayTitles();
	BOOL CheckDisplay(XUSHORT index);
	void Refresh();
    XSTATUS   DisplayDataItem(XUSHORT index);
    XSTATUS   DisplayListData();
    XSTATUS   UpdateListData();
private:
	bool m_ConfExist;
    bool m_ConfInitiatorExist;
	XBOOL *m_Resolved;
	bool  *m_isBook;
	XPROGHANDLE m_Prog;
	XRCM_CONFLICT_HANDLE	m_confHandle;
	XRCM_SESSION_HANDLE		m_session;
	XRCM_QUERY_HANDLE		m_queryHandle;
	XRCM_JOB_SET            m_jobSet;
	XRCM_JOB_HANDLE			m_jobs[XAPP_RCM_MAX_JOBS];
	XAPP_RCM_CLASH_TYPE     m_Type ; 

	XAPP_RCM_CLASH_TYPE		ConfType ;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_ONFLICTDLG_H__A97C97DD_485E_4CB5_950A_0EDB2ACB4D80__INCLUDED_)
