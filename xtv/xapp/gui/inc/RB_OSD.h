#if !defined(AFX_RB_OSD_H__EA922A3E_21C1_44BF_8868_50426C0B5DD7__INCLUDED_)
#define AFX_RB_OSD_H__EA922A3E_21C1_44BF_8868_50426C0B5DD7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// RB_OSD.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// RB_OSD dialog

class RB_OSD : public CDialog
{
// Construction
public:
	RB_OSD(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(RB_OSD)
	enum { IDD = IDD_RB_OSD };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(RB_OSD)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
public:
		bool GetUserSelction(); 
protected:
	
	// Generated message map functions
	//{{AFX_MSG(RB_OSD)
	virtual void OnOK();
	virtual void OnCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_RB_OSD_H__EA922A3E_21C1_44BF_8868_50426C0B5DD7__INCLUDED_)
