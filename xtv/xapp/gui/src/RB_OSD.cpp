// RB_OSD.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "RB_OSD.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

static bool UserSelction;

/////////////////////////////////////////////////////////////////////////////
// RB_OSD dialog


RB_OSD::RB_OSD(CWnd* pParent /*=NULL*/)
	: CDialog(RB_OSD::IDD, pParent)
{
		
	//{{AFX_DATA_INIT(RB_OSD)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void RB_OSD::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(RB_OSD)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(RB_OSD, CDialog)
	//{{AFX_MSG_MAP(RB_OSD)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// RB_OSD message handlers

void RB_OSD::OnOK() 
{
	// TODO: Add extra validation here
	UserSelction = true;
	CDialog::OnOK();
}

void RB_OSD::OnCancel() 
{
	UserSelction = false;
	// TODO: Add extra cleanup here
	CDialog::OnCancel();
}
bool RB_OSD::GetUserSelction() 
{
	return (UserSelction) ;
}
