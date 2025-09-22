#if !defined(AFX_CHECKFILEPROPDLG_H__B6AAF486_53FE_11D5_B9B3_00D0B7172C57__INCLUDED_)
#define AFX_CHECKFILEPROPDLG_H__B6AAF486_53FE_11D5_B9B3_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// CheckFilePropDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CCheckFilePropDlg dialog

class CCheckFilePropDlg : public CDialog
{
// Construction
public:
	CCheckFilePropDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CCheckFilePropDlg)
	enum { IDD = IDD_DLG_COMP_PROP };
	CComboBox	m_cmb_bitrate_ctrl;
	int		m_edit_pack_err;
	CString	m_cmb_bitrate_str;
	BOOL	m_chk_just_ticks;
	short	m_edit_max_time_between_events;
	short	m_edit_min_time_between_events;
	UINT	m_edit_timer_units_per_second;
	//}}AFX_DATA

	double				gBitRate;
	int					g_edit_pack_err;
	unsigned long		g_ticksPerSecond;
	unsigned long		g_timerUnitsPerSecond;
	BOOL				g_justTicks;
	short		g_minTimeBetweenEvents;
	short		g_maxTimeBetweenEvents;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CCheckFilePropDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CCheckFilePropDlg)
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnGetFromIrd();
	afx_msg void OnBtnDefault();
	afx_msg void OnGetTimerFromIrd();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CHECKFILEPROPDLG_H__B6AAF486_53FE_11D5_B9B3_00D0B7172C57__INCLUDED_)
