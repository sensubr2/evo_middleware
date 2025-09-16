// RemiderDialogPopUp.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "RemiderDialogPopUp.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// RemiderDialogPopUp dialog


RemiderDialogPopUp::RemiderDialogPopUp(CWnd* pParent /*=NULL*/)
	: CDialog(RemiderDialogPopUp::IDD, pParent)
{
	//{{AFX_DATA_INIT(RemiderDialogPopUp)
	m_t = _T("");
	m_ReminderText = _T("");
	//}}AFX_DATA_INIT
}


void RemiderDialogPopUp::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(RemiderDialogPopUp)
	DDX_Text(pDX, ID_STATIC_REMINDER, m_ReminderText);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(RemiderDialogPopUp, CDialog)
	//{{AFX_MSG_MAP(RemiderDialogPopUp)
		// NOTE: the ClassWizard will add message map macros here
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// RemiderDialogPopUp message handlers

int RemiderDialogPopUp::OnInitDialog()
{
	
	CDialog::OnInitDialog();

	XSTATUS status;

	XUCHAR	event_name[MW_MAX_EVENT_NAME] ;

	XPROGHANDLE  prog_handle;


	status =XAPP_CTLG_FindById ( reminder_prog_id ,&prog_handle );

	status = XAPP_CTLG_GetPropString ( prog_handle,E_XCATALOG_PROP_EVENT_NAME, event_name ) ;
	
	for(int i=0; i < MW_MAX_EVENT_NAME ; i++ )
	{
		if(event_name[i] == 9 )
		{
			event_name[i] = 32;
		}
	}

	m_ReminderText.Format(_T("Event %s is about to start"),event_name);

	UpdateData(FALSE);

	return status;
	
}
void RemiderDialogPopUp::SetRemiderProgramID(XPROGRAM_ID prog_id)
{
	reminder_prog_id = prog_id;
}
    
