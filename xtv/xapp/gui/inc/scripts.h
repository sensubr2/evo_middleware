#if !defined(AFX_SCRIPTS_H__EFB2424A_C10B_4C1E_A2C2_92061D09323D__INCLUDED_)
#define AFX_SCRIPTS_H__EFB2424A_C10B_4C1E_A2C2_92061D09323D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// scripts.h : header file
//

typedef enum _APP_SCRIPT_ID
{
    SET_SCRIPTS,   
       XTV_SANITY,
    	MDI_SANITY,
    	RB_SANITY,
    	ON_SCRIPTS,
	STRESS_SCRIPTS,
	RB_REGRESSION,
	MR_BASIC,
	PLAYBACK_BASIC,
    	NEW_SCRIPTS,
	RCM_REGRESSION,
	MDI_STRESS_SCRIPTS,
	PVR_COMPONENT_TESTING,
	FREE_SCRIPTS_SET,
	PDB_SCRIPTS_SET,
	DEMO_SCRIPT,
	SCRIPT_TEMP_1,
	SCRIPT_TEMP_2,
	SCRIPT_TEMP_3,
	SCRIPT_TEMP_4,
	SCRIPT_TEMP_5,
	SCRIPT_TEMP_6,
	SCRIPT_TEMP_7,
	SCRIPT_TEMP_8,
	SCRIPT_TEMP_9,
	SCRIPT_TEMP_10,
	Recording_Tests,
	Append_Tests

} APP_SCRIPT_ID ;

/////////////////////////////////////////////////////////////////////////////
// scripts dialog

class scripts : public CPropertyPage
{
	DECLARE_DYNCREATE(scripts)

// Construction
public:
	scripts();
	~scripts();
	virtual BOOL OnInitDialog ( void ) ;

// Dialog Data
	//{{AFX_DATA(scripts)
	enum { IDD = IDD_SCRIPTS };
	CComboBox	m_ScriptsCombo;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(scripts)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(scripts)
	afx_msg void OnRunScript();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SCRIPTS_H__EFB2424A_C10B_4C1E_A2C2_92061D09323D__INCLUDED_)
