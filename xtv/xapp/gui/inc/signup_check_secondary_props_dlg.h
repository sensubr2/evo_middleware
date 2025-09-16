
/*************************************************************
// SignupCheckSecondaryPropsDlg.h : header file
**************************************************************/


#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)

#if !defined(AFX_SIGNUPCHECKSECONDARYPROPSDLG_H__D77B933A_1C3A_45BA_9470_818D0C8CCDFA__INCLUDED_)
#define AFX_SIGNUPCHECKSECONDARYPROPSDLG_H__D77B933A_1C3A_45BA_9470_818D0C8CCDFA__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "xpush_page.h"

#define WM_DISPLAY (WM_USER+3)


/*************************************************************
// SignupCheckSecondaryPropsDlg dialog
**************************************************************/

class SignupCheckSecondaryPropsDlg : public CDialog
{

public:
	static DWORD WINAPI addBackGroundUpdater ( LPVOID lpParam );
        void displayProps(XSIGNUP_HANDLE *pSelHandle);
        LRESULT  displayOneIteam( WPARAM wparam, LPARAM lparam);

	void disableOkWindow ( void ) ;
 
	SignupCheckSecondaryPropsDlg(CTempPage* pParentPage, hdrProps *props);
    
// Dialog Data
	//{{AFX_DATA(SignupCheckSecondaryPropsDlg)
	enum { IDD = IDD_SIGNUP_CHECK_SECONDARY_PROP_DIALOG };
	CButton	m_ButtonOK;
	//}}AFX_DATA


// Overrides
	//{{AFX_VIRTUAL(SignupCheckSecondaryPropsDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL


// Implementation
protected:
	CTempPage* pParentPage;
	hdrProps *props;
	virtual BOOL OnInitDialog();
	int counter;
	XSTATUS stat;
	int row;



	// Generated message map functions
	//{{AFX_MSG(SignupCheckSecondaryPropsDlg)
	virtual void OnOk();
	virtual void OnCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()


};
//{{AFX_INSERT_LOCATION}}



#endif 

#endif
