#if !defined(AFX_FSLOWDIALOG_H__12B93797_8718_11D5_B9BE_00D0B7172C57__INCLUDED_)
#define AFX_FSLOWDIALOG_H__12B93797_8718_11D5_B9BE_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// FSLowDialog.h : header file
//

#include "HDlow_test.h"

/////////////////////////////////////////////////////////////////////////////
// CFSLowDialog dialog

class CFSLowDialog : public CPropertyPage, public GUILogClass
{
	DECLARE_DYNCREATE(CFSLowDialog)

// Construction
public:
	CFSLowDialog();
	~CFSLowDialog();

// Dialog Data
	//{{AFX_DATA(CFSLowDialog)
	enum { IDD = IDD_DIALOG_FS_LOW };
	CListBox	m_lbx_records;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CFSLowDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	virtual void AddScriptRecord(char *record);

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CFSLowDialog)
	afx_msg void OnBtnFsScrOpen();
	afx_msg void OnBtnEditFsScr();
	afx_msg void OnBtnClear();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_FSLOWDIALOG_H__12B93797_8718_11D5_B9BE_00D0B7172C57__INCLUDED_)
