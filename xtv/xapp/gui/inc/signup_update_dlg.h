

/*************************************************************
						SignupUpdateDlg.h 

implement SignupUpdateDlg dialog class.
**************************************************************/

#if (defined XAPP_PROJECT_DIRECTV  || defined XAPP_PROJECT_PVOD)&& !defined (PROJECT_WITHOUT_XPUSH)

#if !defined(AFX_SIGNUPUPDATEDLG_H__67E43F7E_F73A_4AED_8955_DAC7EA25E99A__INCLUDED_)
#define AFX_SIGNUPUPDATEDLG_H__67E43F7E_F73A_4AED_8955_DAC7EA25E99A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "xpush_page.h"	
#include "color_edit.h"
#include "color_static_st.h"


//===============================================================================
//===============================================================================

class SignupUpdateDlg : public CDialog
{

public:
	
	SignupUpdateDlg(XSIGNUP_HANDLE signup_handle,hdrProps *props,XCATHANDLE cat_handle); // link with XPush page for selected signup_handle to update

// Dialog Data
	//{{AFX_DATA(SignupUpdateDlg)
	enum { IDD = IDD_SIGNUP_UPDATE_DIALOG };
	CString m_msg;
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA

// Overrides
	//{{AFX_VIRTUAL(SignupUpdateDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
	protected:

	void UpdateProperty ( E_XSIGNUP_PROP prop_num, char *prop_value );
	void displayMsg(char *msg);
    virtual BOOL OnInitDialog();
	
	
	XSIGNUP_HANDLE signup_handle;   //handle to the selected record   
	XCATHANDLE catHandle;  //catalog handle 
	hdrProps *props;       //signup properties data

	// Generated message map functions
	//{{AFX_MSG(SignupUpdateDlg)
	afx_msg void OnUpdate();
	virtual void OnOk();
	virtual void OnCancel();
	afx_msg void OnSelchangePropertyName();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}

#endif 

#endif
