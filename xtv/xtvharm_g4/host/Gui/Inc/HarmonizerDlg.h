// HarmonizerDlg.h : header file
//
//{{AFX_INCLUDES()
//#include "statusbar.h"
//}}AFX_INCLUDES

#if !defined(AFX_HARMONIZERDLG_H__A57FC35D_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
#define AFX_HARMONIZERDLG_H__A57FC35D_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

//#include "RaspDialog.h"
#include "FileTransfer.h"
#include "CompareDlg.h"
#include "PlayTab.h"
#include "RecordTab.h"
#include "CutTab.h"
#include "ScriptDialog.h"
#include "FSLowDialog.h"
#include "FileSystemDlg.h"
#include "RaspTab.h"
#include "RaspAutoTabDlg.h"	// Alex: Rasp Automation Tab
#include "PRATabDlg.h"	// Alex: PRA Tab
#include "AutoATP.h"
#include "xcomctrl.h"

#include "SplashingDialog.h"

#include "DesConfigDlg.h"
//#include "StatusBarCtrlHarm.h"

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerDlg dialog



class CHarmonizerDlg : public CDialog//,public FileManipulating
{
	
// Construction
public:
	int  m_port;
	char m_portStr[5];
	char m_ipStr[20];
	IPAddress m_gIPAddress;
	FILE_TRANSFER_PIPE m_file_transfer_pipe;
	int  m_port_con;
	int  m_ip_con;

	desInf g_des_inf;

	CHarmonizerDlg(int sPort,IPAddress IP,FILE_TRANSFER_PIPE p_file_transfer_pipe,int target_drive_num,unsigned int com_port_delay /*char *transfer_through_com,char *transfer_through_para*/,CWnd* pParent =NULL);	// standard constructor

	CAutoATP m_dlgAutoATPTab;
	CPRATabDlg m_dlgPRATabDlg; // Alex: The PRA Tab
	
	//CSplashingDialog splashingDlg;

//	virtual void AddFileOrDir(char *records,int sizeofrecords){};
//	virtual void NumFileAndDir(char *summary){};
//	virtual void SendServerIP(unsigned char ip_1,unsigned char ip_2,unsigned char ip_3,unsigned char ip_4);
// Implementation
private:
    void ChangeFileTransferType(FILE_TRANSFER_PIPE p_file_transfer_pipe);

protected:

// Dialog Data
	CSplashingDialog splashingDlg;
	int nSplashDlg;
	CDialog exitDlg;
	//{{AFX_DATA(CHarmonizerDlg)
	enum { IDD = IDD_HARMONIZER_DIALOG };
	CButton	m_ExitBtn;
	CString	m_sbar_ip;
	CString	m_sbar_port;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHarmonizerDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

	HICON m_hIcon;
	CPropertySheet m_dlgPropSheet;//declaration of object prop sheet.
	
	CFileTransfer m_dlgFileTransfer;
	CCompareDlg m_dlgCompare;
	CPlayTab m_dlgPlay;
	CRecordTab m_dlgRec;
	CutTab  m_dlgCut;
	CScriptDialog m_dlgScript;
	CFSLowDialog m_dlgFSLowScript;
	CFileSystemDlg m_dlgFileSystem;
	CRaspTab m_dlgRaspTab;
	CRaspAutoTabDlg m_dlgRaspAutoTabDlg; // Alex: The Rasp Automation Tab
	
//	CAutoATP m_dlgAutoATPTab;

	// Generated message map functions
	//{{AFX_MSG(CHarmonizerDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnDestroy();
	afx_msg void OnClose();
	afx_msg void OnSettingsMenu_Settings();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnBtnExit();
	afx_msg void OnDesConfigurationMenu();
	afx_msg void OnHelpAbout();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_HARMONIZERDLG_H__A57FC35D_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
