#if !defined(AFX_LOG_H__2C6AC5B1_80FA_47EB_A8F6_A3C578FD4C90__INCLUDED_)
#define AFX_LOG_H__2C6AC5B1_80FA_47EB_A8F6_A3C578FD4C90__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Log.h : header file
//
#include <vector>
using namespace std;
/////////////////////////////////////////////////////////////////////////////
// CLog dialog
/**********************************************************
***********************************************************/
class CLog;
/**********************************************************
***********************************************************/
extern CLog *theLog;
/**********************************************************
***********************************************************/
//#define XAPP_FUNC_LOG(x) theLog->AddFuncToLog(x)

/*#define XTESTAPP_LOG(x,y) {\
	if (theLog != NULL)\
		theLog->AddToLog(x,y);\
	}
	*/
#ifdef _DEBUG
#define XTESTAPP_DBG(x) \
{ \
	CString str; \
	str.Format##x;\
	XTESTAPP_LOG(str); \
}
#else
#define XTESTAPP_DBG(x)
#endif
/**********************************************************
***********************************************************/
class CLog : public CPropertyPage{
// Construction
public:
	void AddToLog(CString txt);
	void AddToLog(CString txt, ULONG status);
	CString * GetLog();
	CLog();   // standard constructor
	~CLog();

// Dialog Data
	//{{AFX_DATA(CLog)
	enum { IDD = IDD_LOG };
	CButton	m_Refresh;
	CListCtrl	m_LogRep;
	CString	m_EditBoxText;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CLog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	vector<CString> m_Messages;
	vector<CString>::iterator iLastMessage;

	vector<CString> m_Statuses;
	vector<CString>::iterator iLastStatus;

	vector<CString> m_Dates;
	vector<CString>::iterator iLastDate;


	CString m_LogText;
    virtual BOOL OnInitDialog();
	// Generated message map functions
	//{{AFX_MSG(CLog)
	afx_msg void OnRefresh();
	afx_msg void OnSave();
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	afx_msg void OnButtonclear();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_LOG_H__2C6AC5B1_80FA_47EB_A8F6_A3C578FD4C90__INCLUDED_)
