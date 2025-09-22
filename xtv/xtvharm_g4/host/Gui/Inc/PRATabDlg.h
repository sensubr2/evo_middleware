#if !defined(AFX_PRATABDLG_H__34389432_557D_4B09_ABA1_89FEA9B2A270__INCLUDED_)
#define AFX_PRATABDLG_H__34389432_557D_4B09_ABA1_89FEA9B2A270__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// RaspAutoTabDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CRaspAutoTabDlg dialog

#define TableNameLen (64)
#define ResultsPathLENGTH (40)
#define TEST_SET_TABLE_MAXSIZE (1024)	


class CPRATabDlg : public CPropertyPage
{

	char app_path[300]; // this will store current working directory
	CImageList m_SmallImg; // stores the small images for the XconInfo
// Construction
public:
	CPRATabDlg(CWnd* pParent = NULL);   // standard constructor
	~CPRATabDlg(); // dtor
	CToolTipCtrl* m_pToolTip;
// Dialog Data
	//{{AFX_DATA(CPRATabDlg)
	enum { IDD = IDD_DIALOG_PRA };
	CButton	m_btn_dbg_enable;
	CButton	m_btn_dbg_disable;
	CRichEditCtrl	m_crichedit_nextop;
	CRichEditCtrl	m_crichedit_curop;
	CEdit	m_cedit_target_results_path;
	CRichEditCtrl	m_crichedit_help;
	CEdit	m_cedit_target_msg;
	CButton	m_btn_Start;
	CButton	m_btn_Abort;
	CButton	m_btn_FAIL;
	CButton	m_btn_OK;
	CButton	m_curOpImage;
	CListCtrl	m_XConInfo_list;
	CComboBox	m_test_sets;
	CListCtrl	m_test_list;
	CString	m_target_results_path;
	CString	m_tests_set_name;
	CString	m_status;
	CString	m_target_msg;
	CString	m_richedit_help;
	CString	m_CurOpStr;
	CString	m_NextOpStr;
	CString	m_next_op_time;
	CString	m_cur_op_time;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPRATabDlg)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CPRATabDlg)
	afx_msg void OnBtnStart();
	afx_msg void OnBtnAbort();
	afx_msg void OnBtnOk();
	afx_msg void OnBtnFail();
	afx_msg void OnButtonSelectall();
	afx_msg void OnButtonUnselectall();
	afx_msg void OnSelchangeComboTestset();
	virtual BOOL OnInitDialog();
	afx_msg void OnDropdownComboTestset();
	afx_msg void OnPaint();
	afx_msg void OnItemclickListTests(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemchangedListTests(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnClickListXconinfo(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnButtonDebugEnable();
	afx_msg void OnButtonDebugDisable();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PRATABDLG_H__36B7D04A_9833_423B_8D63_783525BDF455__INCLUDED_)
