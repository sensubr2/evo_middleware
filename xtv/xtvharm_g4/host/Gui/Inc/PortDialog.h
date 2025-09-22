#if !defined(AFX_PORTDIALOG_H__A57FC36C_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
#define AFX_PORTDIALOG_H__A57FC36C_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// PortDialog.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CPortDialog dialog

class CPortDialog : public CDialog
{
	int port;
// Construction
public:
	CPortDialog(CWnd* pParent = NULL);   // standard constructor
//	int GetSelectedPort();
// Dialog Data
	//{{AFX_DATA(CPortDialog)
	enum { IDD = IDD_DIALOG_PORT };
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPortDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CPortDialog)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PORTDIALOG_H__A57FC36C_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
