#if !defined(AFX_DELETECONFIRM_H__D0A03DBE_65F1_42FF_B560_93BD60BF8EF3__INCLUDED_)
#define AFX_DELETECONFIRM_H__D0A03DBE_65F1_42FF_B560_93BD60BF8EF3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DeleteConfirm.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDeleteConfirm dialog

class CDeleteConfirm : public CDialog
{
// Construction
public:
	CDeleteConfirm(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CDeleteConfirm)
	enum { IDD = IDD_DELETEALL };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDeleteConfirm)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDeleteConfirm)
	virtual void OnCancel();
	virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DELETECONFIRM_H__D0A03DBE_65F1_42FF_B560_93BD60BF8EF3__INCLUDED_)
