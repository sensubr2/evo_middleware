// ProjectConfigDlg.h : header file
//

#if !defined(AFX_PROJECTCONFIGDLG_H__22B5B311_63A6_43B6_913D_50C793618DFE__INCLUDED_)
#define AFX_PROJECTCONFIGDLG_H__22B5B311_63A6_43B6_913D_50C793618DFE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// ProjectConfigDlg dialog

class ProjectConfigDlg : public CDialog
{
// Construction
public:
	ProjectConfigDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	//{{AFX_DATA(ProjectConfigDlg)
	enum { IDD = IDD_EPGNVRAMANALYSER_DIALOG };
	CEdit	m_EPGStartingOffsetEditBox;
	CEdit	m_FilePathEditBox;
	CButton	m_FileBrowseButton;
	CComboBox	m_ProjectConfigComboBox;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(ProjectConfigDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	//{{AFX_MSG(ProjectConfigDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	virtual void OnOK();
	afx_msg void NVRAM_BrowseDumpFileLocation();
	afx_msg void NVRAM_OnTextFileRadio();
	afx_msg void NVRAM_OnBinaryFileRadio();
	afx_msg void NVRAM_EpgStartingOffset();
	afx_msg void NVRAM_OnKillfocusBrowseFilePath();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PROJECTCONFIGDLG_H__22B5B311_63A6_43B6_913D_50C793618DFE__INCLUDED_)
