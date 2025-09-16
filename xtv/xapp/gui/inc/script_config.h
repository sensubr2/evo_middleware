#if !defined(AFX_SCRIPT_CONFIG_H__D19C5DA7_34E0_4550_AF96_AC5ED4899AFE__INCLUDED_)
#define AFX_SCRIPT_CONFIG_H__D19C5DA7_34E0_4550_AF96_AC5ED4899AFE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// script_config.h : header file
//


/////////////////////////////////////////////////////////////////////////////
// script_config dialog

class script_config : public CDialog
{
// Construction
public:
	script_config(CWnd* pParent = NULL);   // standard constructor
	void GetScriptOn ( bool * is_on ) ;
// Dialog Data
	//{{AFX_DATA(script_config)
	enum { IDD = IDD_SCRIPT };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(script_config)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(script_config)
	afx_msg void OnYes();
	virtual void OnOK();
	virtual void OnCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	bool m_script_on ;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SCRIPT_CONFIG_H__D19C5DA7_34E0_4550_AF96_AC5ED4899AFE__INCLUDED_)
