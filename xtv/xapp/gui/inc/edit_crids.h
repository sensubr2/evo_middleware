
/*************************************************************************
						 editCrids.h : header file
/*************************************************************************/

#if !defined(AFX_EDITCRIDS_H__1C2D7DA9_108E_4430_AA46_F1AD0E1312CB__INCLUDED_)
#define AFX_EDITCRIDS_H__1C2D7DA9_108E_4430_AA46_F1AD0E1312CB__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

//=====================================================================
// editCrids dialog
//=====================================================================

class editCrids : public CDialog
{
// Construction
public:
	editCrids(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(editCrids)
	enum { IDD = IDD_EDIT_CRIDS };
	CString	m_EditField;
	//}}AFX_DATA


// Overrides
	//{{AFX_VIRTUAL(editCrids)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(editCrids)
	virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}

#endif // !defined(AFX_EDITCRIDS_H__1C2D7DA9_108E_4430_AA46_F1AD0E1312CB__INCLUDED_)
