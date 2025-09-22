// FSLowDialog.cpp : implementation file
//

#include "stdafx.h"
#include <process.h>
#include "Harmonizer.h"
#include "FSLowDialog.h"
#include "HDlow_test.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//#define		MAX_STRINGS		1000

/////////////////////////////////////////////////////////////////////////////
// CFSLowDialog property page

IMPLEMENT_DYNCREATE(CFSLowDialog, CPropertyPage)

CFSLowDialog::CFSLowDialog() : CPropertyPage(CFSLowDialog::IDD)
{
	//{{AFX_DATA_INIT(CFSLowDialog)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

CFSLowDialog::~CFSLowDialog()
{
}

void CFSLowDialog::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFSLowDialog)
	DDX_Control(pDX, IDC_LIST_FS_SCRIPT, m_lbx_records);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFSLowDialog, CPropertyPage)
	//{{AFX_MSG_MAP(CFSLowDialog)
	ON_BN_CLICKED(IDC_BTN_FS_SCR_OPEN, OnBtnFsScrOpen)
	ON_BN_CLICKED(IDC_BTN_EDIT_FS_SCR, OnBtnEditFsScr)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFSLowDialog message handlers

void CFSLowDialog::OnBtnFsScrOpen() 
{
	// TODO: Add your control notification handler code here
		CString pathStr;
	
	CFileDialog OpenFileDialog(TRUE,"*.hdt",NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
		OFN_FILEMUSTEXIST | OFN_EXPLORER,"Hard Disk Test (*.hdt)|*.hdt||",NULL );
	if(OpenFileDialog.DoModal()==IDCANCEL)
		return;
	pathStr=OpenFileDialog.GetPathName();
	XtvHD_LowTestPC((XUCHAR*)pathStr.GetBuffer(150),this);	
}

void CFSLowDialog::OnBtnEditFsScr() 
{
	// TODO: Add your control notification handler code here
	CString pathStr;
	
	CFileDialog OpenFileDialog(TRUE,"*.hdt",NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
		OFN_FILEMUSTEXIST | OFN_EXPLORER,"Hard Disk Test (*.hdt)|*.hdt||",NULL );
	if(OpenFileDialog.DoModal()==IDCANCEL)
		return;
	pathStr=OpenFileDialog.GetPathName();
	_spawnlp(_P_NOWAIT,"notepad","notepad",pathStr.GetBuffer(100),NULL);
}

void CFSLowDialog::AddScriptRecord(char *record)
{
	//if(m_lbx_records.GetCount()==MAX_STRINGS)
	//	m_lbx_records.ResetContent();
	m_lbx_records.AddString(record);
}

void CFSLowDialog::OnBtnClear() 
{
	// TODO: Add your control notification handler code here
	m_lbx_records.ResetContent();
	
}
