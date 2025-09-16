#if !defined(AFX_PVRFUNCTIONS_H__C56F36F1_9856_4862_BDD4_119C0B8F23FB__INCLUDED_)
#define AFX_PVRFUNCTIONS_H__C56F36F1_9856_4862_BDD4_119C0B8F23FB__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// PVRFunctions.h : header file
//


/////////////////////////////////////////////////////////////////////////////
// CPVRFunctions dialog

class CPVRFunctions : public CPropertyPage
{
	DECLARE_DYNCREATE(CPVRFunctions)

// Construction
public:
	void StopLive(int dest);
//	XCONNECTION m_RBPlaybackConnection;
	CPVRFunctions();
	~CPVRFunctions();
	void StopLiveViewing();
	void StopRB();
	void StopPlayback();
	void StartRB();

// Dialog Data
	//{{AFX_DATA(CPVRFunctions)
	enum { IDD = IDD_PVR_FUNCTIONS };
	CButton	m_StopLiveDummy;
	CButton	m_LiveSpeed;
	int		m_SetPositionOffset;
	int		m_SetLiveSpeed;
	int		m_SetPlaySpeed;
	long	m_SetPositionMS;
	CString	m_Message;
	CString	m_MessagePlayback;
	int		m_Speed;
	int		m_SpeedEdit;
	CButton c_PlaySpeedEdit;
	CButton c_LiveSpeedEdit;
	int		m_PlaySpeedEdit;
	CButton	m_StartRB;  //JU@NDS 

	//}}AFX_DATA

private:

	void updateMessage(CString msg);
	void updateMessagePlayback(CString msg, int type);
	int GetIndexBySpeedValue(XLONG speed);

protected:

// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CPVRFunctions)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	// Generated message map functions
	//{{AFX_MSG(CPVRFunctions)
	afx_msg void OnSelchangeLiveSpeed();
	afx_msg void OnSelchangePlaySpeed();
	afx_msg void OnBookcurrent();
	afx_msg void OnFf();
	afx_msg void OnFFrb();
	afx_msg void OnRewRB();
	afx_msg void OnPlayRB();
	afx_msg void OnLivepause();
	afx_msg void OnPause();
	afx_msg void OnPlay();
	afx_msg void OnRew();
	afx_msg void OnSavefromrb();
	afx_msg void OnSetposition();
	afx_msg void OnStartrb();
	afx_msg void OnStop();
	afx_msg void OnStoplive();
	afx_msg void OnStoprb();
	afx_msg void OnBacktolive();
	afx_msg void OnLivespeed();
	afx_msg void OnStoplive2();
	afx_msg void OnChangeSpeededit();
	afx_msg void OnPlayspeed();
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	void SetSpeed(int speed, int destination);
	void SetRBSpeed(int speed, int destination);
	virtual BOOL OnInitDialog();
   friend class SchedPage;
   friend class CatalogPage;
	friend class CTestApplDlg;
   
  
public:

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PVRFUNCTIONS_H__C56F36F1_9856_4862_BDD4_119C0B8F23FB__INCLUDED_)
