#if !defined(AFX_SCRIPTDIALOG_H__9F07E127_694F_11D5_B9B7_00D0B7172C57__INCLUDED_)
#define AFX_SCRIPTDIALOG_H__9F07E127_694F_11D5_B9B7_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ScriptDialog.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CScriptDialog dialog

class CScriptDialog : public CPropertyPage,public ScriptManipulating
{
	DECLARE_DYNCREATE(CScriptDialog)

// Construction
public:
	CScriptDialog();
	~CScriptDialog();

// Dialog Data
	//{{AFX_DATA(CScriptDialog)
	enum { IDD = IDD_DLG_SCRIPT };
	CListBox	m_lst_scriptlog;
	//}}AFX_DATA

	virtual void AddScriptRecord(char *record);

// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CScriptDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CScriptDialog)
	afx_msg void OnBtnOpenscript();
	virtual BOOL OnInitDialog();
	afx_msg void OnBtnEditScript();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SCRIPTDIALOG_H__9F07E127_694F_11D5_B9B7_00D0B7172C57__INCLUDED_)
