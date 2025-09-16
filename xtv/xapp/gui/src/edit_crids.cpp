// editCrids.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "edit_crids.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// editCrids dialog


editCrids::editCrids(CWnd* pParent /*=NULL*/)
	: CDialog(editCrids::IDD, pParent)
{
	//{{AFX_DATA_INIT(editCrids)
	m_EditField = _T("");
	//}}AFX_DATA_INIT
}


void editCrids::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(editCrids)
	DDX_Text(pDX, IDC_CRID_TO_EDIT, m_EditField);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(editCrids, CDialog)
	//{{AFX_MSG_MAP(editCrids)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// editCrids message handlers

void editCrids::OnOK() 
{
	// TODO: Add extra validation here
	
	CDialog::OnOK();
}

