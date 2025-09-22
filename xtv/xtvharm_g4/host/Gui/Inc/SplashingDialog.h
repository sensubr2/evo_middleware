#if !defined(AFX_SPLASHINGDIALOG_H__3054EFD6_9FFC_11D5_B9C7_00D0B7172C57__INCLUDED_)
#define AFX_SPLASHINGDIALOG_H__3054EFD6_9FFC_11D5_B9C7_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SplashingDialog.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CSplashingDialog dialog

class CSplashingDialog : public CDialog
{
// Construction
	char app_path[300];
public:
	CSplashingDialog(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CSplashingDialog)
	enum { IDD = IDD_DIALOG_SPLASHING };
	CRichEditCtrl	m_redit_ver;
	//}}AFX_DATA

	CBitmap m_bitmap;

	void SetVerString(char *_ver_string);
	void SetSystemString(char *_ver_string);

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSplashingDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CSplashingDialog)
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg void OnButtonClose();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
private:
	char m_ver_str[100];
	char m_sys_str[100];
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SPLASHINGDIALOG_H__3054EFD6_9FFC_11D5_B9C7_00D0B7172C57__INCLUDED_)
