#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)

// add_crid.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "xpush_page.h"
#include "add_crid.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//=============================================================
// AddNewCrid dialog
//=============================================================

AddNewCrid::AddNewCrid(CWnd* pParent,CString *newCrids)
	:CDialog(AddNewCrid::IDD, pParent)
{
	//{{AFX_DATA_INIT(AddNewCrid)
	//}}AFX_DATA_INIT
	 AfxInitRichEdit();
	 this->newCrids = newCrids;
}

//=============================================================
//=============================================================

BOOL AddNewCrid::OnInitDialog()
{
	
	CDialog::OnInitDialog();

	m_added_crids = (CRichEditCtrl *)GetDlgItem(IDC_RICHEDIT_NEW_CRIDS);

	return TRUE;
}

//=============================================================
//=============================================================

void AddNewCrid::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(AddNewCrid)
	//}}AFX_DATA_MAP
}

//=============================================================
//=============================================================

BEGIN_MESSAGE_MAP(AddNewCrid, CDialog)
	//{{AFX_MSG_MAP(AddNewCrid)
		ON_BN_CLICKED(IDC_OK_NEW_CRIDS, OnOK)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

//=============================================================
//=============================================================

void AddNewCrid::OnOK() 
{
	int i,nLineCount = m_added_crids->GetLineCount();
    char strText[MAX_CRID_SIZE];

    for (i=0;i < nLineCount;i++)
    {
	  int len = m_added_crids->LineLength(i);
	  if (len>MAX_CRID_SIZE-1)
		  len = MAX_CRID_SIZE-1;

	  m_added_crids->GetLine(i, strText,MAX_CRID_SIZE-1 );
	  strText[len] = 0;     
	  newCrids[i] = strText;
	}

	CDialog::OnOK();
}

#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */
