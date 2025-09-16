#if !defined(AFX_NOTIFY_H__C45B0F14_2F74_4065_8644_D8FA2FA2A78F__INCLUDED_)
#define AFX_NOTIFY_H__C45B0F14_2F74_4065_8644_D8FA2FA2A78F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Notify.h : header file
//

class CNotify;
/**********************************************************
***********************************************************/
extern CNotify *notify;

/*#define XTESTAPP_NOTIFY(x,y) {\
	if (notify != NULL)\
		notify->AddNotification(x,y);\
	}
*/

/////////////////////////////////////////////////////////////////////////////
// CNotify dialog

class CNotify : public CPropertyPage
{
	DECLARE_DYNCREATE(CNotify)

// Construction
public:
	CNotify();
	~CNotify();    
	void AddNotification(CString txt, int dest);
	CString * GetNotify(int dest);
// Dialog Data
	//{{AFX_DATA(CNotify)
	enum { IDD = IDD_NOTIFY };
		// NOTE - ClassWizard will add data members here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CNotify)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	vector<CString> m_Notifications[NUM_DESTINATIONS];
	vector<CString>::iterator iLastNotification[NUM_DESTINATIONS];
	CString m_NotifyText[NUM_DESTINATIONS];
	CListCtrl	m_NotifyRep[NUM_DESTINATIONS];		
    virtual BOOL OnInitDialog();
	void Refresh();

	// Generated message map functions
	//{{AFX_MSG(CNotify)
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	afx_msg void OnSave();
	afx_msg void OnClear();
	afx_msg void OnRefresh();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_NOTIFY_H__C45B0F14_2F74_4065_8644_D8FA2FA2A78F__INCLUDED_)
