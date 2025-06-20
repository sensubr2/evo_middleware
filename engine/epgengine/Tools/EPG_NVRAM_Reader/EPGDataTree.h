#if !defined(AFX_EPGDATATREE_H__D45134A7_D0AF_43B0_87AE_7D1DB2207974__INCLUDED_)
#define AFX_EPGDATATREE_H__D45134A7_D0AF_43B0_87AE_7D1DB2207974__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// EPGDataTree.h : header file
//

#import <msxml3.dll> 
using namespace MSXML2;

#include "ColumnTreeWnd.h"
/////////////////////////////////////////////////////////////////////////////
// CEPGDataTree dialog

class CEPGDataTree : public CDialog
{
// Construction
public:
	CEPGDataTree(CWnd* pParent = NULL);   // standard constructor



// Dialog Data
	//{{AFX_DATA(CEPGDataTree)
	enum { IDD = IDD_DIALOG1 };
	CTreeCtrl	m_EPGDataTree;
	CTreeCtrl	m_EPGTemplateTree;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEPGDataTree)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation

protected:

	// Generated message map functions
	//{{AFX_MSG(CEPGDataTree)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_EPGDATATREE_H__D45134A7_D0AF_43B0_87AE_7D1DB2207974__INCLUDED_)
