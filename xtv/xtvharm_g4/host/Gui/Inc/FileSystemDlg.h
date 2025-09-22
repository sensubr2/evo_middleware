#if !defined(AFX_FILESYSTEMDLG_H__B72F9FB6_A6C4_11D5_B9D3_00D0B7172C57__INCLUDED_)
#define AFX_FILESYSTEMDLG_H__B72F9FB6_A6C4_11D5_B9D3_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// FileSystemDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CFileSystemDlg dialog

class CFileSystemDlg : public CPropertyPage
{
	DECLARE_DYNCREATE(CFileSystemDlg)

// Construction

	char app_path[300];
public:
	CFileSystemDlg();
	~CFileSystemDlg();

// Dialog Data
	//{{AFX_DATA(CFileSystemDlg)
	enum { IDD = IDD_DLG_FILE_SYSTEM };
	CRichEditCtrl	m_redit_fs_desc;
	CStatic	m_stat_para6;
	CStatic	m_stat_para5;
	CStatic	m_stat_para4;
	CStatic	m_stat_para3;
	CStatic	m_stat_para2;
	CStatic	m_stat_para1;
	CEdit	m_edit_para5;
	CEdit	m_edit_para6;
	CEdit	m_edit_para4;
	CEdit	m_edit_para3;
	CEdit	m_edit_para2;
	CEdit	m_edit_para1;
	CButton	m_btn_perform;
	CComboBox	m_cmb_api_ctrl;
	CString	m_cmb_api_str;
	BOOL	m_chk_synchronize;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CFileSystemDlg)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CFileSystemDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnEditchangeCmbApi();
	afx_msg void OnSelchangeCmbApi();
	afx_msg void OnBtnPerform();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_FILESYSTEMDLG_H__B72F9FB6_A6C4_11D5_B9D3_00D0B7172C57__INCLUDED_)
