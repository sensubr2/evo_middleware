#if !defined(AFX_SEGMENTNOTIFY_H__44719407_4B79_41B4_BF1B_61CB574F89EC__INCLUDED_)
#define AFX_SEGMENTNOTIFY_H__44719407_4B79_41B4_BF1B_61CB574F89EC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SegmentNotify.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CSegmentNotify dialog

class CSegmentNotify : public CDialog
{
// Construction
public:
	CSegmentNotify(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CSegmentNotify)
	enum { IDD = IDD_SEGMENT_NOTIFY };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSegmentNotify)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CSegmentNotify)
	virtual void OnOK();
	virtual void OnCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SEGMENTNOTIFY_H__44719407_4B79_41B4_BF1B_61CB574F89EC__INCLUDED_)
