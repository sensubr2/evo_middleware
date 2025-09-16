#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD)&& !defined (PROJECT_WITHOUT_XPUSH)

//======================================================================
// signupCridList.h : header file
//======================================================================

#if !defined(AFX_SIGNUPCRIDLIST_H__ADA24712_DF07_44F1_997F_2814B6C7C27B__INCLUDED_)
#define AFX_SIGNUPCRIDLIST_H__ADA24712_DF07_44F1_997F_2814B6C7C27B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#define MAX_CRID_SIZE  257  //256 allowed + 1 to NULL
#define MAX_SHORT_NAME 65  //64 allowed + 1 to NULL
#define MAX_CRIDS  100
#define CRIDS_FILE_NAME "crids_list"

#include "signup_hdr_props.h"

#include "signup_add_dlg.h"
#include "color_static_st.h"
#include "hscroll_list_box.h"

//======================================================================
// cridList dialog
//======================================================================

class cridList : public CDialog
{
// Construction
public:
	cridList(CWnd* pParent = NULL);   // standard constructor
	cridList(CWnd* pParent,char *type) ;
	cridList(CWnd *pPage, hdrProps *props);
	void readCridFile();
	void displayTitles();

	CColorStaticST m_msgColor;
	CColorStaticST m_titleColor;
	CHScrollListBox m_cridList;


// Dialog Data
	//{{AFX_DATA(cridList)
	enum { IDD = IDD_CRID_LIST };
	CString m_title;
	CString m_msg;
	//}}AFX_DATA


// Overrides
	//{{AFX_VIRTUAL(cridList)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	virtual BOOL OnInitDialog();
	char *type;
	hdrProps *props;
	CTempPage *pPage;
	SignupTempAdd *addPpage;

	// Generated message map functions
	//{{AFX_MSG(cridList)
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnEdit();
	afx_msg void OnSave();
	afx_msg void OnAdd(); 
	afx_msg void OnDblclkList();
	afx_msg void OnRemove(); 
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}

#endif // !defined(AFX_SIGNUPCRIDLIST_H__ADA24712_DF07_44F1_997F_2814B6C7C27B__INCLUDED_)

#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */
