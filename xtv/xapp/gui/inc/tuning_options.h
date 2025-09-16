#if !defined(AFX_TUNING_OPTIONS_H__5408E54C_F200_4018_B916_9391CF92577F__INCLUDED_)
#define AFX_TUNING_OPTIONS_H__5408E54C_F200_4018_B916_9391CF92577F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// tuning_options.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// tuning_options dialog

class tuning_options : public CDialog
{
// Construction
public:
	tuning_options ( CWnd* pParent = NULL ) ;   // standard constructor
	~tuning_options() ;

// Dialog Data
	//{{AFX_DATA(tuning_options)
	enum { IDD = IDD_TUNING_OPTIONS };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(tuning_options)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(tuning_options)
	virtual void OnOK();
	//}}AFX_MSG
	virtual BOOL OnInitDialog();
	DECLARE_MESSAGE_MAP()

private:

	CButton *m_chkChannels[1000];

#if defined XAPP_PROJECT_PVOD || defined XAPP_PROJECT_USE_RCM
	
	XRCM_TUNE_OPTIONS tuningOptions;

#endif

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TUNING_OPTIONS_H__5408E54C_F200_4018_B916_9391CF92577F__INCLUDED_)
