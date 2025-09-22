// ScriptDialog.cpp : implementation file
//

#include "stdafx.h"
#include <process.h>
#include "Harmonizer.h"
#include "ScriptDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define		MAX_STRINGS		100

/////////////////////////////////////////////////////////////////////////////
// CScriptDialog property page

IMPLEMENT_DYNCREATE(CScriptDialog, CPropertyPage)

CScriptDialog::CScriptDialog() : CPropertyPage(CScriptDialog::IDD)
{
	//{{AFX_DATA_INIT(CScriptDialog)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

CScriptDialog::~CScriptDialog()
{
}

void CScriptDialog::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CScriptDialog)
	DDX_Control(pDX, IDC_LIST_SCRIPT, m_lst_scriptlog);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CScriptDialog, CPropertyPage)
	//{{AFX_MSG_MAP(CScriptDialog)
	ON_BN_CLICKED(IDC_BTN_OPENSCRIPT, OnBtnOpenscript)
	ON_BN_CLICKED(IDC_BTN_EDIT_SCRIPT, OnBtnEditScript)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CScriptDialog message handlers
BOOL CScriptDialog::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	// TODO: Add extra initialization here
	if(m_lst_scriptlog.InitStorage(MAX_STRINGS,300)==LB_ERRSPACE)
		theApp.DoMessageBox("Too much items", MB_OK, 0);
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CScriptDialog::OnBtnOpenscript() 
{
	// TODO: Add your control notification handler code here
	CString pathStr;
	
	CFileDialog OpenFileDialog(TRUE,"*.hsc",NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
		OFN_FILEMUSTEXIST | OFN_EXPLORER,"Harmonizer Script Files (*.hsc)|*.hsc||",NULL );
	if(OpenFileDialog.DoModal()==IDCANCEL)
		return;
	pathStr=OpenFileDialog.GetPathName();
	m_lst_scriptlog.ResetContent();
	CommitScript(pathStr.GetBuffer(150),this);
}


void CScriptDialog::AddScriptRecord(char *record)
{
	if(m_lst_scriptlog.GetCount()==MAX_STRINGS)
		m_lst_scriptlog.ResetContent();
	m_lst_scriptlog.AddString(record);
}



void CScriptDialog::OnBtnEditScript() 
{
	// TODO: Add your control notification handler code here
	CString pathStr;
	
	CFileDialog OpenFileDialog(TRUE,"*.hsc",NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
		OFN_FILEMUSTEXIST | OFN_EXPLORER,"Harmonizer Script Files (*.hsc)|*.hsc||",NULL );
	if(OpenFileDialog.DoModal()==IDCANCEL)
		return;
	pathStr=OpenFileDialog.GetPathName();
	_spawnlp(_P_NOWAIT,"notepad","notepad",pathStr.GetBuffer(100),NULL);
	
}
