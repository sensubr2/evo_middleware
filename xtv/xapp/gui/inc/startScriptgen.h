#if !defined(AFX_STARTSCRIPTGEN_H__11FBAE0E_3C71_4751_B188_BB4BAA8AACF5__INCLUDED_)
#define AFX_STARTSCRIPTGEN_H__11FBAE0E_3C71_4751_B188_BB4BAA8AACF5__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// startScriptgen.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// startScriptgen dialog

class startScriptgen : public CDialog
{
// Construction
public:
	startScriptgen(CWnd* pParent = NULL);   // standard constructor
	BOOL OnInitDialog();

// Dialog Data
	//{{AFX_DATA(startScriptgen)
	enum { IDD = IDD_STARTSCRIPTGEN_DIALOG };
	CString	m_DefaultSetup;
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(startScriptgen)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(startScriptgen)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STARTSCRIPTGEN_H__11FBAE0E_3C71_4751_B188_BB4BAA8AACF5__INCLUDED_)
