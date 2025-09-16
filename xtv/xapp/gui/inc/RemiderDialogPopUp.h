#if !defined(AFX_REMIDERDIALOGPOPUP_H__CC2C3028_5F4D_413B_AA18_EF4DEABF7A00__INCLUDED_)
#define AFX_REMIDERDIALOGPOPUP_H__CC2C3028_5F4D_413B_AA18_EF4DEABF7A00__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// RemiderDialogPopUp.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// RemiderDialogPopUp dialog


class RemiderDialogPopUp : public CDialog
{
// Construction
public:
	RemiderDialogPopUp(CWnd* pParent = NULL);   // standard constructor
	static void SetRemiderProgramID(XPROGRAM_ID prog_id);
// Dialog Data
	//{{AFX_DATA(RemiderDialogPopUp)
	enum { IDD = IDD_REMINDER_POP_UP };
	CString	m_t;
	CString	m_ReminderText;
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(RemiderDialogPopUp)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	virtual BOOL OnInitDialog();
	// Generated message map functions
	//{{AFX_MSG(RemiderDialogPopUp)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

static XPROGRAM_ID reminder_prog_id;

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_REMIDERDIALOGPOPUP_H__CC2C3028_5F4D_413B_AA18_EF4DEABF7A00__INCLUDED_)
