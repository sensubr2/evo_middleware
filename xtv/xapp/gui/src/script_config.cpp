// script_config.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "script_config.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// script_config dialog

script_config::script_config(CWnd* pParent /*=NULL*/)
	: CDialog(script_config::IDD, pParent)
{
	//{{AFX_DATA_INIT(script_config)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void script_config::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(script_config)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(script_config, CDialog)
	//{{AFX_MSG_MAP(script_config)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// script_config message handlers

void script_config::OnOK() 
{
	// TODO: Add extra validation here

	theApp.GetAppWindow()->SetScriptOn ( true ) ; 
	m_script_on = true ;
	CDialog::OnOK();
}

void script_config::OnCancel() 
{
	// TODO: Add extra cleanup here
	theApp.GetAppWindow()->SetScriptOn ( false ) ; 
	m_script_on = false ;
	CDialog::OnCancel();
}

void script_config::GetScriptOn ( bool * is_on ) 
{
	*is_on = m_script_on ;
}
