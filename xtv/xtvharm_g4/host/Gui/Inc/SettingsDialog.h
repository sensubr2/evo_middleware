#if !defined(AFX_SETTINGSDIALOG_H__026656E6_451B_11D5_B9AF_00D0B7172C57__INCLUDED_)
#define AFX_SETTINGSDIALOG_H__026656E6_451B_11D5_B9AF_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SettingsDialog.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CSettingsDialog dialog
#include "HarmonizerDlg.h"

class CSettingsDialog : public CDialog
{
// Construction
public:
	CSettingsDialog(CHarmonizerDlg* pParent = NULL);   // standard constructor
	
// Dialog Data
	//{{AFX_DATA(CSettingsDialog)
	enum { IDD = IDD_DIALOG_SETTINGS };
	CComboBox	m_DebugLevel;
	CComboBox	m_DebugComp;
	CIPAddressCtrl	m_ip_ctrl;
	CComboBox	m_cmb_port;
	BOOL	m_chk_com_port;
	BOOL	m_chk_parallel_port;
	int		m_radio_file_trans;
	int		m_edit_drive_num;
	UINT	m_ComPortSendDelay;
	//}}AFX_DATA

	CHarmonizerDlg* mpParent;
	CIPAddressCtrl * pcipAddress;
// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSettingsDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CSettingsDialog)
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	afx_msg void OnRadioIp();
	afx_msg void OnRadioCom();
	afx_msg void OnRadioHiSpeed();
	afx_msg void OnRadioD2d();
	afx_msg void OnResetregistry();
	afx_msg void OnSetDebugLevel();
	afx_msg void OnFhToggle();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SETTINGSDIALOG_H__026656E6_451B_11D5_B9AF_00D0B7172C57__INCLUDED_)
