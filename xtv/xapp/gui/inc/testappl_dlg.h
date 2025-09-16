// TestApplDlg.h : header file
//
//{{AFX_INCLUDES()
//}}AFX_INCLUDES

#if !defined(AFX_TESTAPPLDLG_H__1D2B9A2D_9A1E_4BB0_9EAD_81D0B61C5A12__INCLUDED_)
#define AFX_TESTAPPLDLG_H__1D2B9A2D_9A1E_4BB0_9EAD_81D0B61C5A12__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "sched_page.h"
#include "catalog_page.h"
#include "x37apis.h"
#include "xpush_page.h"
#include "scripts.h"

#include "afxcmn.h"
#include "setup.h"
#include "log.h"
#include "pvr_functions.h"
#include "notify.h"
#include "scripts_xapp.h"


extern "C" {}

#define XAPP_VERSION  XAPP_SCRIPTGEN_VERSION

/////////////////////////////////////////////////////////////////////////////
// CTestApplDlg dialog

class CTestApplDlg : public CDialog
{
// Construction
public:
/* these friendly classes stop live view through this class */
	friend class SchedPage ;
	friend class ConflictDlg ;
	friend class CPVRFunctions ;
	friend class tuning_options ;
	   
	CTestApplDlg ( CWnd* pParent = NULL ) ;	// standard constructor
    XSTATUS Init ( void ) ;
	CPVRFunctions * GetPVRFunctions ( void ) ;

	BOOL GetCheckTunerConflicts ( void ) ;
	BOOL GetCheckDiskConflicts ( void ) ;
	BOOL GetCheckTunerImm ( void ) ;

	void SetDiskSpace ( XULONG max_size , XULONG free_size) ;	
	void SetLiveTuner ( XULONG tunerNum ) ;
	void SetLiveChannel ( XULONG channelNum ) ;

	LPARAM OnFoundConf ( WPARAM wParam, LPARAM lParam ) ;

// Dialog Data
	//{{AFX_DATA(CTestApplDlg)
	enum { IDD = IDD_TESTAPPL_DIALOG };
	CButton	m_Reminder;
	CButton	m_SavePlayRb;
	CButton	m_ResolvedDummy;
	CButton	m_ConfDummy;
	CButton	m_UpdateDummy;
	CButton	m_StopLiveDummy;
	CButton	m_GetTimeButton;
	CButton	m_RecordUpdateButton;
	CButton	m_SpaceUpdateButton;
	CButton	m_LiveUpdateButton;
	CButton	m_ImmButton;
	int		m_Time;
	BOOL	m_TunerConf;
	BOOL	m_DiskConf;
	BOOL	m_TunerImm;
	CString	m_LiveChannel;
	CString	m_LiveTuner;
	CString	m_RecCh1;
	CString	m_RecCh2;
	CString	m_RecCh3;
	CString	m_RecCh4;
	CString m_Dtune_Tuner;
	CString	m_IsRb;
	CString	m_PlayChannel;
	CString	m_PlayEventName;
	CString	m_LiveEventName;
	CString	m_freeDiskSpace;
	CString	m_maxDiskSpace;
	CString	m_editAnsiTime;
	CString	m_MessageState;   
	CString	m_GeneralMsg;
	CString	m_ScriptName;  	 
	CString	m_ChannelSet;  	
	BOOL	m_DeleteCtlg;   
	BOOL	m_StopXpush;   
	CButton	c_ViewScript;
	CButton	m_StandBy;  //JU@NDS 
	
	///Guy
	SchedPage		      m_SchedulePage ;
        //AG@NDS
        CPVRFunctions         m_PVRFunction ;
	
	//}}AFX_DATA
// Implementation

   int GetDestination ( void ) ;

   bool is37FileExists ( void ) ;
   void set37FileExists ( bool exists ) ;
   bool isPropsFileExists ( void ) ;
   void setPropsFileExists ( bool exists ) ;

   void SetScriptOn ( bool is_on ) ; 
   void GetScriptOn ( bool * is_on ) ; 
	void Sky( void ) ;
	void IsReviewBufferOn(bool *rb_is_on);

protected:
	
	int getConId ( int index ) ;
	CString findRecChannel ( XPROGRAM_ID prog_id ) ;

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CTestApplDlg)
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL
	CPropertySheet		  m_EPGSheet ;
    CPropertySheet        m_DualDecode ;
	//AG@NDS CPVRFunctions         m_PVRFunction ;
	///Guy SchedPage		      m_SchedulePage ;
	CatalogPage	          m_CatalogDisplayPage ;
//	CNotify				  m_NotifyPage ;

//JU@NDS for XTV6 : we have to change page with API 37 due to changes that were done in API 37
//	CXClient			  m_X37Page ;
#if !defined (PROJECT_WITHOUT_XPUSH)
	CXPushPage			  m_XPushPage ;
#endif
	CSetup				  m_XSetupPage ;
//	CLog				  m_LogPage ;
	scripts 			  m_ScriptPage ;
	HICON				  m_hIcon ; 

	// Generated message map functions
	//{{AFX_MSG(CTestApplDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnCurrentTime();
	afx_msg void OnUpdateLiveInfo();
	afx_msg void OnUpdateSpace();
	afx_msg void OnUpdateRecInfo();
	afx_msg void OnButtonImm();
	afx_msg void OnStopDummy();
	afx_msg void OnUpdateDummy();
	afx_msg void OnResolvedDummy();
	afx_msg void OnConfDummy();
	afx_msg void OnReconnect();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnUpdatePlayback();
	afx_msg void OnSaveRbFromPlayback();
	afx_msg void OnSky();
	afx_msg void OnStandby();
	afx_msg void OnReminder();
	afx_msg void OnRemiderStart();
	afx_msg void OnStopScript();
	afx_msg void OnStartScript();
	afx_msg void OnViewScript();
	virtual void OnCancel();
	afx_msg void OnChangeScriptName();
	afx_msg void OnChangeChannelSet();
	afx_msg void OnDeleteCtlg();
	afx_msg void OnStopXpush();
	afx_msg void OnUserManual();

	///Guy
	afx_msg void OnGetUDP(); 
	afx_msg LRESULT OnAddString(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT ParseMsg(char* cMsg , CString cParams[] ,int iParam_num);
	afx_msg void ParseScriptRequestMsg(CString cMsg , SCRIPT_REQUEST script_request[] );

    afx_msg LRESULT OnClearState(WPARAM wParam, LPARAM lParam);
    afx_msg void CTestApplDlg::DefaultStartLive(XUSHORT channel);

        afx_msg void GetXDebugLog();
	afx_msg void DeleteXDebugLog();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()

private:

   bool is37File ;
   bool isPropsFile ; 
   bool	isScriptOn ;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TESTAPPLDLG_H__1D2B9A2D_9A1E_4BB0_9EAD_81D0B61C5A12__INCLUDED_)
