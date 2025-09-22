#if !defined(AFX_EVENTSBUTTONS_H__B3D6C476_58B2_11D5_B9B5_00D0B7172C57__INCLUDED_)
#define AFX_EVENTSBUTTONS_H__B3D6C476_58B2_11D5_B9B5_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// EventsButtons.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CEventsButtons window

class CEventsButtons : public CButton
{
// Construction
public:
	CEventsButtons();

// Attributes
public:

	CFont *pFont;
// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEventsButtons)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CEventsButtons();

	// Generated message map functions
protected:
	//{{AFX_MSG(CEventsButtons)
	afx_msg void OnClicked();
	afx_msg void OnNcPaint();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_EVENTSBUTTONS_H__B3D6C476_58B2_11D5_B9B5_00D0B7172C57__INCLUDED_)
