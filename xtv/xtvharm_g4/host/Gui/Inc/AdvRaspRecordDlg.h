#if !defined(AFX_ADVRASPRECORDDLG_H__72DEB131_1A15_11D6_B9FF_00D0B7172C57__INCLUDED_)
#define AFX_ADVRASPRECORDDLG_H__72DEB131_1A15_11D6_B9FF_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// AdvRaspRecordDlg.h : header file
//

#include "ExREditCtrl.h"
#include "XtvLiteH.h"


struct raspRecordInf{
	unsigned long			TunerNumber;
	long					XConnection;
	PROGRAM_DESCRIPTION	pProgramDescription;
	char					FileName[200];
	unsigned long			DataPidsArray[32];
	unsigned long			DataPidsCount;
	RASP_EVENT				pids[32];
};

/////////////////////////////////////////////////////////////////////////////
// CAdvRaspRecordDlg dialog

class CAdvRaspRecordDlg : public CDialog
{
// Construction
	raspRecordInf *p_raspRecordInf;
	
	CExREditCtrl m_redit_ecma;
	CExREditCtrl m_redit_ecmv;
	CExREditCtrl m_redit_esna;
	CExREditCtrl m_redit_esnv;
	CExREditCtrl m_redit_esta;
	CExREditCtrl m_redit_estv;
	CExREditCtrl m_redit_nida;
	CExREditCtrl m_redit_nidv;
	CExREditCtrl m_redit_sida;
	CExREditCtrl m_redit_sidv;
	CExREditCtrl m_redit_tida;
	CExREditCtrl m_redit_tidv; 

public:
	CAdvRaspRecordDlg(raspRecordInf *parent_raspRecordInf,CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CAdvRaspRecordDlg)
	enum { IDD = IDD_DLG_ADV_REC_CONF };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA

	void PlayInfFromFile(char *Path);
	void PlayInfToFile(char *Path);

	
// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAdvRaspRecordDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CAdvRaspRecordDlg)
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_ADVRASPRECORDDLG_H__72DEB131_1A15_11D6_B9FF_00D0B7172C57__INCLUDED_)
