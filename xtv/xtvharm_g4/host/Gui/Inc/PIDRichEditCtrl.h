#if !defined(AFX_PIDRICHEDITCTRL_H__A57FC36A_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
#define AFX_PIDRICHEDITCTRL_H__A57FC36A_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// PIDRichEditCtrl.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CPIDRichEditCtrl window

class CPIDRichEditCtrl : public CRichEditCtrl
{
	//HWND par_hWnd;
// Construction
public:
	CPIDRichEditCtrl();
	//void SetParCWnd(CWnd *pWnd);
// Attributes
public:

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPIDRichEditCtrl)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CPIDRichEditCtrl();

	// Generated message map functions
protected:
	//{{AFX_MSG(CPIDRichEditCtrl)
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnChange();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PIDRICHEDITCTRL_H__A57FC36A_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
