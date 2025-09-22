#if !defined(AFX_FSAUTOSTATUS_H__669B8003_4F76_4544_9FBC_A7A4E38E7FAF__INCLUDED_)
#define AFX_FSAUTOSTATUS_H__669B8003_4F76_4544_9FBC_A7A4E38E7FAF__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// fsautostatus.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CFSAutoStatus dialog



class CFSAutoStatus : public CDialog
{
// Construction

private:
	bool Tests_Finished;

public:
	CFSAutoStatus(CWnd* pParent = NULL);   // standard constructor

	void DisplayStatus(int test_num);

	void SetTestFinishFlag (bool flag);

// Dialog Data
	//{{AFX_DATA(CFSAutoStatus)
	enum { IDD = IDD_DIALOG_FS_AUTO_STATUS };
	CStatic	m_str_fsauto_status_text;
	CButton	m_btn_fsauto_cancel;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CFSAutoStatus)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CFSAutoStatus)
	afx_msg void OnFsautoStatusCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_FSAUTOSTATUS_H__669B8003_4F76_4544_9FBC_A7A4E38E7FAF__INCLUDED_)
