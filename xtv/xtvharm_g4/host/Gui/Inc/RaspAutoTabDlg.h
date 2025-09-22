#if !defined(AFX_RASPAUTOTABDLG_H__36B7D04A_9833_423B_8D63_783525BDF455__INCLUDED_)
#define AFX_RASPAUTOTABDLG_H__36B7D04A_9833_423B_8D63_783525BDF455__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// RaspAutoTabDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CRaspAutoTabDlg dialog

#define HARM_MSG_RASP_TESTS			2
#define RASP_RECORD_AUTO			2000

#define RASP_AUTO_START_TEST_MESSAGE       2  /* this message is used to execute tests and/or validation*/
#define RASP_AUTO_STOP_MESSAGE             4  /* this message is to signalizy target to stop testing and validation */

#define TableNameLen (64)
#define ResultsPathLENGTH (40)
#define TEST_SET_TABLE_MAXSIZE (1024)	

/* structure of data in RASP_AUTO_START_TEST_MESSAGE sent from the GUI, used to start rasp test and/or validation*/
typedef struct RASP_AUTO_START_TEST_MESSAGE_struct_{
	char action; /*1 - run tests, 2 - run validation, 3 - run both*/
	char path[ResultsPathLENGTH]; /*where to put test results*/
	char testSetTableName[TableNameLen]; /*which test table to execute*/
	char mask[TEST_SET_TABLE_MAXSIZE/8]; /*mask describes which tests to process*/
}RASP_AUTO_START_TEST_MESSAGE_struct;

int doTest(unsigned int testNumber, char* mask);

class CRaspAutoTabDlg : public CPropertyPage
{

	char app_path[300]; // this will store current working directory

// Construction
public:
	CRaspAutoTabDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CRaspAutoTabDlg)
	enum { IDD = IDD_DIALOG_RASPAUTO };
	CComboBox	m_test_sets;
	CListCtrl	m_test_list;
	BOOL	m_checkbox_run;
	BOOL	m_checkbox_validate;
	CString	m_target_results_path;
	CString	m_tests_set_name;
	CString	m_status;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CRaspAutoTabDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CRaspAutoTabDlg)
	afx_msg void OnBtnStart();
	afx_msg void OnBtnAbort();
	afx_msg void OnButtonSelectall();
	afx_msg void OnButtonUnselectall();
	afx_msg void OnSelchangeComboTestset();
	virtual BOOL OnInitDialog();
	afx_msg void OnDropdownComboTestset();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_RASPAUTOTABDLG_H__36B7D04A_9833_423B_8D63_783525BDF455__INCLUDED_)
