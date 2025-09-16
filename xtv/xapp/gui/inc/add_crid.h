
/*************************************************************************
// add_crid.h : header file
/*************************************************************************/


#if !defined(AFX_ADDNEWCRID_H__B425A564_15F5_4D57_BF16_9A091C6808E9__INCLUDED_)
#define AFX_ADDNEWCRID_H__B425A564_15F5_4D57_BF16_9A091C6808E9__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


//===================================================================
// AddNewCrid dialog
//===================================================================

class AddNewCrid : public CDialog
{
// Construction
public:

	AddNewCrid(CWnd* pParent = NULL,CString *newCrids = NULL);

// Dialog Data
	//{{AFX_DATA(AddNewCrid)
	enum { IDD = NEW_CRIDS };
	//}}AFX_DATA
	
	CRichEditCtrl *m_added_crids;
	CString *newCrids;

	
// Overrides
	//{{AFX_VIRTUAL(AddNewCrid)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(AddNewCrid)
		virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	virtual BOOL OnInitDialog();
};

//{{AFX_INSERT_LOCATION}}

#endif // !defined(AFX_ADDNEWCRID_H__B425A564_15F5_4D57_BF16_9A091C6808E9__INCLUDED_)
