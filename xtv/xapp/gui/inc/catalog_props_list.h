#if !defined(AFX_CATALOG_PROPS_LIST_H__CD0B2D65_ABE9_40B4_B349_500182129EFD__INCLUDED_)
#define AFX_CATALOG_PROPS_LIST_H__CD0B2D65_ABE9_40B4_B349_500182129EFD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// catalog_props_list.h : header file
//

#include "color_static_st.h"

/////////////////////////////////////////////////////////////////////////////
// catalog_props_list dialog

class catalog_props_list : public CDialog
{
// Construction
public:
	catalog_props_list ( CWnd* pParent = NULL ) ;   // standard constructor
	void writeProps ( void ) ;
	void SetPropsList ( int * propsList ) ;

// Dialog Data
	//{{AFX_DATA(catalog_props_list)
	enum { IDD = IDD_PROPS_LIST };
	CListBox	m_PropsList;
	CString	m_Title;
	CString	m_Message;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(catalog_props_list)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	virtual BOOL OnInitDialog ( void ) ;

	// Generated message map functions
	//{{AFX_MSG(catalog_props_list)
	virtual void OnOK();
	virtual void OnCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	int * m_propsList ;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CATALOG_PROPS_LIST_H__CD0B2D65_ABE9_40B4_B349_500182129EFD__INCLUDED_)
