// PIDRichEditCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "PIDRichEditCtrl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#define REPM_DBLCLK WM_USER + 1
/////////////////////////////////////////////////////////////////////////////
// CPIDRichEditCtrl

CPIDRichEditCtrl::CPIDRichEditCtrl()
{
}

CPIDRichEditCtrl::~CPIDRichEditCtrl()
{
}

/*void CPIDRichEditCtrl::SetParCWnd(CWnd *pWnd)
{
	SetParent(pWnd);
}
*/

BEGIN_MESSAGE_MAP(CPIDRichEditCtrl, CRichEditCtrl)
	//{{AFX_MSG_MAP(CPIDRichEditCtrl)
	ON_WM_LBUTTONDBLCLK()
	ON_CONTROL_REFLECT(EN_CHANGE, OnChange)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPIDRichEditCtrl message handlers

void CPIDRichEditCtrl::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	PostMessage(/*this->GetParent()->GetSafeHwnd(),*/REPM_DBLCLK,NULL,NULL);
	CRichEditCtrl::OnLButtonDblClk(nFlags, point);
}

void CPIDRichEditCtrl::OnChange() 
{
	// TODO: If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CRichEditCtrl::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.
	
	// TODO: Add your control notification handler code here
	char lpszBuffer[10];
	long startc,endc,lPID;
	GetSel(startc,endc);
	if (startc==0)
	{
		EmptyUndoBuffer();
		return;
	}
	GetLine( 0, lpszBuffer ) ;
	sscanf(lpszBuffer ,"%xl",&lPID);
	if(lPID>=0x2000)
		Undo();
	else
	{
		char c=lpszBuffer[startc-1];
		if (c<'0')
			Undo();
		else if ( '9'<c && c<'A' )
			Undo();
		else if ('F'<c && c<'a')
			Undo();
		else if ( 'f'<c)
			Undo();
	}
	EmptyUndoBuffer();
}
