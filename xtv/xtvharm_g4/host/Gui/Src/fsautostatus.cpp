// fsautostatus.cpp : implementation file
//

#include "stdafx.h"
#include "harmonizer.h"
#include "fsautostatus.h"
#include "xcomctrl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////


CFSAutoStatus::CFSAutoStatus(CWnd* pParent /*=NULL*/)
	: CDialog(CFSAutoStatus::IDD, pParent)
 {
	//{{AFX_DATA_INIT(CFSAutoStatus)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CFSAutoStatus::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFSAutoStatus)
	DDX_Control(pDX, IDC_STATIC_FSAUTO_STAT_TEXT, m_str_fsauto_status_text);
	DDX_Control(pDX, IDC_FSAUTO_STATUS_CANCEL, m_btn_fsauto_cancel);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFSAutoStatus, CDialog)
	//{{AFX_MSG_MAP(CFSAutoStatus)
	ON_BN_CLICKED(IDC_FSAUTO_STATUS_CANCEL, OnFsautoStatusCancel)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFSAutoStatus message handlers

void CFSAutoStatus::OnFsautoStatusCancel() 
{
	// TODO: Add your control notification handler code here
	XULONG app_id, add1, add2, time_out;
	XUCHAR	 msg_data[MSG_LEN];
	char msg_print [100];
	CString text;

	// If the FS Atomatic tests finished alraedy, cancel the DoModal()
	// and return the control to Harmonizer FLG.
	if (Tests_Finished)
	{
		CDialog::OnCancel();
		return;
	}

	/* Send a special message to the IRD to STOP the FS automatic */
	/* tests immediately. */
	app_id = HARM_MSG_CONTROL;
	add1 = HARM_STOP_FS_AUTOMATION;
	add2 = 0;
	time_out = 15000;
	msg_data[0] = 0;

	int res = SendMessageToIRD(app_id, MSG_LEN - 1, add1, add2, (XUCHAR*)msg_data, 1, time_out);
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Connection to target failed !",MB_ICONHAND | MB_OK,0);
		CDialog::OnCancel();
		return;
	}	
	


	sprintf(msg_print,"Aborting the FS Automation !");

	text.Format(msg_print);
	m_str_fsauto_status_text.SetWindowText(text);

}

void CFSAutoStatus::SetTestFinishFlag (bool flag)
{
	Tests_Finished = flag;
}
