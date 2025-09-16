#if !defined(AFX_RBINFO_H__B5369C0D_CD0F_4CF8_9D07_6B5786C55F30__INCLUDED_)
#define AFX_RBINFO_H__B5369C0D_CD0F_4CF8_9D07_6B5786C55F30__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// RBInfo.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CRBInfo dialog



class CRBInfo : public CDialog
{
// Construction
public:
	CRBInfo ( CWnd* pParent = NULL ) ;   // standard constructor
	CRBInfo ( SchedPage *sPage, CWnd* pParent = NULL ) ;
	~CRBInfo () ;
	BOOL OnInitDialog(void);
	//void SaveFromRB(int progIndex);
	void SaveFromRB ( XPROGHANDLE prog_handle ) ;
// Dialog Data
	//{{AFX_DATA(CRBInfo)
	enum { IDD = IDD_RB_INFO };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CRBInfo)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CRBInfo)
	afx_msg void OnSaveall();
	afx_msg void OnSavemarked();
	afx_msg void OnCancel();
	//}}AFX_MSG

private:
	CButton *m_chkEvents[1000];
	int m_NumEvents;
	//MWARE_EVENT_INFO *m_RbEvents[1000];
	
	XPROGHANDLE m_rbProgs[1000];

	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_RBINFO_H__B5369C0D_CD0F_4CF8_9D07_6B5786C55F30__INCLUDED_)


