#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)

//======================================================================
// InitSignupCrids.h : header file
//======================================================================

#if !defined(AFX_INITSIGNUPCRIDS_H__8B6A794D_8292_42D2_B697_FAEA3C8F4AFE__INCLUDED_)
#define AFX_INITSIGNUPCRIDS_H__8B6A794D_8292_42D2_B697_FAEA3C8F4AFE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#include "signup_hdr_props.h"

//======================================================================
// InitSignupCrids dialog
//======================================================================

class InitSignupCrids : public CDialog
{
// Construction
public:

	InitSignupCrids(CWnd* pParent, hdrProps *props ,char *fileName);   // standard constructor

// Dialog Data
	//{{AFX_DATA(InitSignupCrids)
	enum { IDD = IDD_INIT_SIGNUP_CRIDS };
	CString	m_user_msg;
	CString	m_value;
	//}}AFX_DATA
	hdrProps *props;
	char *fileName;
	CString initVal[MAX_PROPS];

// Overrides
	//{{AFX_VIRTUAL(InitSignupCrids)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	virtual BOOL OnInitDialog();
	// Generated message map functions
	//{{AFX_MSG(InitSignupCrids)
	afx_msg void OnOkkk();
	afx_msg void OnCancelll();
	afx_msg void OnEditchangePName();
	afx_msg void OnCsave();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}

#endif // !defined(AFX_INITSIGNUPCRIDS_H__8B6A794D_8292_42D2_B697_FAEA3C8F4AFE__INCLUDED_)


#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */ 
