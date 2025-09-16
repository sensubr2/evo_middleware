#if !defined(AFX_EVENTGROUP_H__5B8EEF1D_3CF7_4615_887A_308C65FB314C__INCLUDED_)
#define AFX_EVENTGROUP_H__5B8EEF1D_3CF7_4615_887A_308C65FB314C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// EventGroup.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CEventGroup dialog

class CEventGroup : public CDialog
{
// Construction
public:
	CEventGroup(CWnd* pParent = NULL);   // standard constructor
	CEventGroup(XCLIENT_ID clientId, XCLIENT_PROP propNum, CWnd* pParent = NULL);
// Dialog Data
	//{{AFX_DATA(CEventGroup)
	enum { IDD = IDD_EVENT_GROUP };
	BOOL	m_All;
	BOOL	m_CatAdd;
	BOOL	m_CatDel;
	BOOL	m_CatRec;
	BOOL	m_CatRemind;
	BOOL	m_CatUpdate;
	BOOL	m_ConfOccured;
	BOOL	m_ConfRes;
	BOOL	m_None;
	BOOL	m_PvrPlay;
	BOOL	m_PvrRec;
	BOOL	m_PvrRb;
	BOOL	m_PvrTune;
	BOOL	m_RcmConfOccured;
	BOOL	m_XclientEvents;
	BOOL	m_XsetupEvents;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEventGroup)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CEventGroup)
	virtual void OnCancel();
	afx_msg void OnSetprop();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	
	XCLIENT_PROP m_propNum;
	XCLIENT_ID m_clientId;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_EVENTGROUP_H__5B8EEF1D_3CF7_4615_887A_308C65FB314C__INCLUDED_)
