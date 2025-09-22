#if !defined(AFX_RECORDTAB_H__06ADF0B3_FF67_47BF_8E2E_0DCFC2B63FBD__INCLUDED_)
#define AFX_RECORDTAB_H__06ADF0B3_FF67_47BF_8E2E_0DCFC2B63FBD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// RecordTab.h : header file
//

#include "ExREditCtrl.h"
#include "xtvlite.h"	// Added by ClassView
#include "GeneralTabStreamInfo.h"
/////////////////////////////////////////////////////////////////////////////
// CRecordTab dialog

#define NUM_VIDEO_PIDS_SUPPORTED	1
#define NUM_AUDIO_PIDS_SUPPORTED	8
#define NUM_DEMUXES_SUPPORTED		6
#define NUM_TUNERS_SUPPORTED		2


class CRecordTab : public CPropertyPage, public CGeneralTabStreamInfo
{
	DECLARE_DYNCREATE(CRecordTab)
// Construction
public:
	CRecordTab();
	~CRecordTab();


// Implementation
protected:
// Dialog Data
	void SaveAllControls();
	void UpdateAllControls();
	CString GetStreamFileName();
	virtual void UpdateXconnData();
	CString GetFileName();	

	void RecordInfFromFile(char *Path);
	void RecordInfToFile(char *Path);
	void RecordInfClear();
	void UpdatePlatform();
	
	//{{AFX_DATA(CRecordTab)
	enum { IDD = IDD_DIALOG_RECORD };
	CComboBox	m_StreamFName;
	CButton	m_BtnBrowse;
	CComboBox	m_FileNameCombo;
	CButton	m_Btn_XConSettings;
	CButton		m_btn_stop;
	CButton		m_btn_record;
	CButton		m_btn_divide_mid;
	int			m_radio_scrambled;
	BOOL		m_btn_append;
	BOOL	m_Simulation;
	// BOOL	m_PCECMEmulation;
	//}}AFX_DATA

	CExREditCtrl	m_VideoRecordPids	[NUM_VIDEO_PIDS_SUPPORTED];
	CExREditCtrl	m_VideoEcmPids		[NUM_VIDEO_PIDS_SUPPORTED];
	CExREditCtrl	m_AudioRecordPids	[NUM_AUDIO_PIDS_SUPPORTED];
	CExREditCtrl	m_AudioEcmPids		[NUM_AUDIO_PIDS_SUPPORTED];
	CExREditCtrl	m_PcrPid;
	CString m_ECMResultsPath;

// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CRecordTab)
	virtual BOOL OnSetActive();
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	// Generated message map functions
	//{{AFX_MSG(CRecordTab)
	virtual BOOL OnInitDialog();
	afx_msg void OnBtnOpen();
	afx_msg void OnBtnSave();
	afx_msg void OnBtnClear();
	afx_msg void OnButtonRecord();
	afx_msg void OnButtonStop();
	afx_msg void OnRadioClear();
	afx_msg void OnRadioScrambled();
	afx_msg void OnKillfocusRecordFileName();
	afx_msg void OnDropdownRecordFileName();
	afx_msg void OnButtonBrowse();
	afx_msg void OnDropdownStreamFileName();
	afx_msg void OnKillfocusStreamFileName();
	afx_msg void OnChkPcComp();
	afx_msg void OnBtnXconsettings();
	afx_msg void OnEditchangeComboRecordTuner();
	afx_msg void OnKillfocusComboRecordTuner();
	afx_msg void OnSetfocusComboRecordTuner();
	afx_msg void OnSelchangeComboRecordTuner();
	afx_msg void OnSelchangeXconnection();
	afx_msg void OnSetfocusXconnection();
	afx_msg void OnDivideMidButton();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_RECORDTAB_H__06ADF0B3_FF67_47BF_8E2E_0DCFC2B63FBD__INCLUDED_)
