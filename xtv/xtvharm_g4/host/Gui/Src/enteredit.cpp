// enteredit.cpp : implementation file
//

#include "stdafx.h"
#include "..\inc\harmonizer.h"
#include "..\inc\enteredit.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif



static UINT UWM_EDIT_COMPLETE = ::RegisterWindowMessage(UWM_EDIT_COMPLETE_MSG);

/////////////////////////////////////////////////////////////////////////////
// CEnterEdit

CEnterEdit::CEnterEdit()
{
}

CEnterEdit::~CEnterEdit()
{
}


BEGIN_MESSAGE_MAP(CEnterEdit, CEdit)
	//{{AFX_MSG_MAP(CEnterEdit)
	ON_CONTROL_REFLECT(EN_KILLFOCUS, OnKillfocus)
	ON_WM_CHAR()
	ON_WM_GETDLGCODE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEnterEdit message handlers

void CEnterEdit::OnKillfocus() 
{
	// TODO: Add your control notification handler code here
	// GetParent()->SendMessage(UWM_EDIT_COMPLETE, GetDlgCtrlID(), (LPARAM)this);
}

void CEnterEdit::OnChar(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	// TODO: Add your message handler code here and/or call default
	switch(nChar)
      { /* nChar */
       case VK_RETURN:
        GetParent()->SendMessage(UWM_EDIT_COMPLETE, GetDlgCtrlID(), (LPARAM)this);
        return;
      } /* nChar */
	CEdit::OnChar(nChar, nRepCnt, nFlags);
}

UINT CEnterEdit::OnGetDlgCode() 
{
	// TODO: Add your message handler code here and/or call default
	
	return CEdit::OnGetDlgCode()| DLGC_WANTALLKEYS;
}

