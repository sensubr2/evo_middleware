#if !defined(AFX_MANUALRECORDING_H__120B5C30_18AF_4D2B_9A33_261D9F21247F__INCLUDED_)
#define AFX_MANUALRECORDING_H__120B5C30_18AF_4D2B_9A33_261D9F21247F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ManualRecording.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CManualRecording dialog

class CManualRecording : public CDialog
{
// Construction
public:
	CManualRecording(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CManualRecording)
	enum { IDD = IDD_MANUAL_RECORDING };
	CComboBox	m_StrategyCombo;
	CComboBox	m_FreqCombo;
	long	m_Duration;
	long	m_StartTime;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CManualRecording)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CManualRecording)
	virtual void OnOK();
	virtual void OnCancel();
	//}}AFX_MSG
	   
	virtual BOOL OnInitDialog();
	
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MANUALRECORDING_H__120B5C30_18AF_4D2B_9A33_261D9F21247F__INCLUDED_)
