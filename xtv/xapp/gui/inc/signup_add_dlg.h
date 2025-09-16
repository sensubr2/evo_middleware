
/****************************************************************************
// SignupAddDlg.h : header file
/****************************************************************************/

#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)

#if !defined(AFX_SIGNUPADDDLG_H__5EFC8286_AE72_4A24_BFC3_2456D0B1EEB2__INCLUDED_)
#define AFX_SIGNUPADDDLG_H__5EFC8286_AE72_4A24_BFC3_2456D0B1EEB2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


extern "C"
{
	#include "xsignup.h"
    #include "tdate.h"
}

#undef BEFORE_PSC_INTEGRATION

#define SERIES_PROPS_FILE  "series_props"
#define MANUAL_PROPS_FILE  "manual_props"
#define FIND_PROPS_FILE  "find_props"
#define PUSH_PROPS_FILE  "push_props"
#define XPUSH_MIN_PRIORITY 0x70000000

/****************************************************************************
//							SignupTempAdd 
****************************************************************************/

class SignupTempAdd : public CPropertyPage
{
	public:
		SignupTempAdd(int i) : CPropertyPage(i){};
		virtual void fillCrids(CString *choosenCrids, int listNum) = 0;
};


#include "xpush_page.h"	
#include "init_signup_crids.h"
#include "color_static_st.h"
#include "hscroll_list_box.h"

/****************************************************************************
//							SignupAddDlg dialog
****************************************************************************/

class SignupAddDlg : public SignupTempAdd
{
	// Construction
	public:
	
	SignupAddDlg(CWnd* pParent); // standard constructor
	~SignupAddDlg();
	void fillCrids(CString *choosenCrids, int listNum);
	void SetSignupHandle(XSIGNUP_LIST_HANDLE handle);

    // Dialog Data
	//{{AFX_DATA(SignupAddDlg)
	enum { IDD = IDD_SIGNUP_ADD_DIALOG };
	CButton	m_register;
	//}}AFX_DATA

	CColorStaticST m_pushColor;
	CColorStaticST m_pullColor;
	CColorStaticST m_seriesColor;	
	CColorStaticST m_findColor;
	CColorStaticST m_manualColor;
	CHScrollListBox m_ListBox;

	// Overrides
	//{{AFX_VIRTUAL(SignupAddDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	// Implementation
	protected:
	CTempPage *pParentPage;
    CListBox *m_CRIDsListCtrl;
	CStatic *msg;

	
	XSTATUS AddSignup ( CString Scrid);
	XSTATUS RegisterSignup ( CString Scrid);
	XSTATUS SetProps(XSIGNUP_HANDLE signup_handle, char *crid);
	char *getCridsType();
	virtual BOOL OnInitDialog();
	char *getInitPropsFileName(char *crid);
	void RegisterOrAdd(bool toRegister);
	

	// Generated message map functions
	//{{AFX_MSG(SignupAddDlg)
	afx_msg void OnButtonRemove();
	afx_msg void OnButtonDisplay();
	afx_msg void OnButtonInit();
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnRegister();
	//}}AFX_MSG
private:
	
	XSIGNUP_LIST_HANDLE m_signupHandle;

	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}

#endif // !defined(AFX_SIGNUPADDDLG_H__5EFC8286_AE72_4A24_BFC3_2456D0B1EEB2__INCLUDED_)

#endif
