#if !defined(AFX_AUTOATP_H__3FAFCC68_645E_4FCC_B486_62340C815178__INCLUDED_)
#define AFX_AUTOATP_H__3FAFCC68_645E_4FCC_B486_62340C815178__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// AutoATP.h : header file
//
#include "FSAutoStatus.h"

/////////////////////////////////////////////////////////////////////////////
// CAutoATP dialog

class CAutoATP : public CPropertyPage
{
	DECLARE_DYNCREATE(CAutoATP)

private:
    void CAutoATP::stoc(XUSHORT in, XUCHAR *out);
	BOOL all_tests_are_selected(void);
	bool fill_tests_in_msg_data(XUCHAR	 msg_data[MSG_LEN]);

// Construction
public:
	CAutoATP();
	~CAutoATP();

	void DisplayStatus(int test_num);
	
// Dialog Data
	//{{AFX_DATA(CAutoATP)
	enum { IDD = IDD_DIALOG_FS_AUTO };
	CStatic	m_str_fsauto_help;
	CButton	m_btn_clear_all_tests;
	CButton	m_btn_set_all_tests;
	CButton	m_btn_run;
	BOOL	m_cbx_set_clear_all_tests;
	BOOL	m_cbx_stop_in_error;
	//}}AFX_DATA

	CCheckListBox m_ctlchecklist_tests_list;

// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CAutoATP)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CAutoATP)
	afx_msg void OnButtonFsautoRun();
	afx_msg void OnFsAutoSetAllTests();
	afx_msg void OnFsAutoClearAllTests();
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeTestsList();
	afx_msg void OnCheckchangeTestsList1();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_AUTOATP_H__3FAFCC68_645E_4FCC_B486_62340C815178__INCLUDED_)
