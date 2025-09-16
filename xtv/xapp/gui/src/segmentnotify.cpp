// SegmentNotify.cpp : implementation file
//

#include "stdafx.h"
#include "TestAppl.h"
#include "SegmentNotify.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSegmentNotify dialog


CSegmentNotify::CSegmentNotify(CWnd* pParent /*=NULL*/)
	: CDialog(CSegmentNotify::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSegmentNotify)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CSegmentNotify::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSegmentNotify)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSegmentNotify, CDialog)
	//{{AFX_MSG_MAP(CSegmentNotify)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSegmentNotify message handlers

void CSegmentNotify::OnOK() 
{
	// TODO: Add extra validation here
	
	CDialog::OnOK();
}

void CSegmentNotify::OnCancel() 
{
	// TODO: Add extra cleanup here
	
	CDialog::OnCancel();
}
