// DeleteConfirm.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "delete_confirm.h"
#include "testappl_dlg.h"

extern "C" {}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDeleteConfirm dialog

/*================================================================================*/
CDeleteConfirm::CDeleteConfirm(CWnd* pParent /*=NULL*/)
	: CDialog(CDeleteConfirm::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDeleteConfirm)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

/*================================================================================*/
void CDeleteConfirm::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDeleteConfirm)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}

/*================================================================================*/
BEGIN_MESSAGE_MAP(CDeleteConfirm, CDialog)
	//{{AFX_MSG_MAP(CDeleteConfirm)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDeleteConfirm message handlers

/*================================================================================*/
void CDeleteConfirm::OnCancel () 
{
	CDialog::OnCancel () ;
}

/*================================================================================*/
void CDeleteConfirm::OnOK () 
{
	XSTATUS		status ;

	status = XAPP_CTLG_DeleteAll () ;
	
	CDialog::OnOK();
}
