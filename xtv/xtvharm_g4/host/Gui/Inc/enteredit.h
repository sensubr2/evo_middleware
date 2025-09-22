#if !defined(AFX_ENTEREDIT_H__EB743F04_3D95_4020_9D21_16D994102F7B__INCLUDED_)
#define AFX_ENTEREDIT_H__EB743F04_3D95_4020_9D21_16D994102F7B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// enteredit.h : header file
//


#define UWM_EDIT_COMPLETE_MSG  _T("UWM_EDIT_COMPLETE-{165BBEA0-C1A8-11d5-A04D-006067718D04}")
/////////////////////////////////////////////////////////////////////////////
// CEnterEdit window

class CEnterEdit : public CEdit
{
// Construction
public:
	CEnterEdit();

// Attributes
public:

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEnterEdit)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CEnterEdit();

	// Generated message map functions
protected:
	//{{AFX_MSG(CEnterEdit)
	afx_msg void OnKillfocus();
	afx_msg void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg UINT OnGetDlgCode();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_ENTEREDIT_H__EB743F04_3D95_4020_9D21_16D994102F7B__INCLUDED_)
