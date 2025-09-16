// startScriptgen.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "startScriptgen.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// startScriptgen dialog


startScriptgen::startScriptgen(CWnd* pParent /*=NULL*/)
	: CDialog(startScriptgen::IDD, pParent)
{
	//{{AFX_DATA_INIT(startScriptgen)
		// NOTE: the ClassWizard will add member initialization here

	//}}AFX_DATA_INIT
}


void startScriptgen::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(startScriptgen)
		// NOTE: the ClassWizard will add DDX and DDV calls here
		DDX_Text(pDX, IDC_STATIC_DEF_SETUP, m_DefaultSetup); 
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(startScriptgen, CDialog)
	//{{AFX_MSG_MAP(startScriptgen)
		// NOTE: the ClassWizard will add message map macros here
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// startScriptgen message handlers

int startScriptgen::OnInitDialog()
{
	
	CDialog::OnInitDialog();

	XSTATUS status;
	XDURATION rb_duration, sgt, egt, reminder;

    status = XAPP_SETUP_GetReviewBufferDuration(&rb_duration);
	rb_duration = rb_duration / MILLI_PER_SEC / SEC_PER_MIN ; 

   	status = XAPP_SETUP_GetStartRecordGuardTime(&sgt) ;
	sgt = sgt / MILLI_PER_SEC / SEC_PER_MIN;

	status = XAPP_SETUP_GetEndRecordGuardTime ( &egt) ;
	egt = egt / MILLI_PER_SEC / SEC_PER_MIN;

	//JU@NSD added reminder default
	status = XAPP_SETUP_GetTimeBeforeReminder ( &reminder) ;
	reminder = reminder / MILLI_PER_SEC / SEC_PER_MIN;

	m_DefaultSetup.Format(_T("RB Duration: %d min.\nStart Guard Time: %d min.\nEnd Guard Time: %d min.\nReminder: %d min.\n  "), rb_duration, sgt, egt, reminder);
	
	UpdateData(FALSE);

	return status;
	
}
