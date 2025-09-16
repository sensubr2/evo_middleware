#if !defined(AFX_MYLISTCTRL_H__A6960023_93AA_499D_95F2_A8F76525DF8D__INCLUDED_)
#define AFX_MYLISTCTRL_H__A6960023_93AA_499D_95F2_A8F76525DF8D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// myListCtrl.h : header file
//


/////////////////////////////////////////////////////////////////////////////
// myListCtrl window

class myListCtrl : public CListCtrl
{
// Construction
public:
	myListCtrl();

// Attributes
public:

// Operations
public:
	void setXpushPage(void *ptr);

	 int nSortedCol; 
     BOOL bSortAscending; 
	 BOOL SortTextItems( int nCol, BOOL bAscending,int low,int high );


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(myListCtrl)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~myListCtrl();

	// Generated message map functions
protected:
	//{{AFX_MSG(myListCtrl)
		afx_msg LRESULT OnLButtonDblClk( WPARAM wparam, LPARAM lparam);
		afx_msg void OnHeaderClicked(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MYLISTCTRL_H__A6960023_93AA_499D_95F2_A8F76525DF8D__INCLUDED_)
