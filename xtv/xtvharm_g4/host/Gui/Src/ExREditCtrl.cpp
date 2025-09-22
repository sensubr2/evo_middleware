// ExREditCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "ExREditCtrl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define REPM_DBLCLK WM_USER + 1
#define REPM_ENTERCLK WM_USER + 10
/////////////////////////////////////////////////////////////////////////////
// CExREditCtrl

CExREditCtrl::CExREditCtrl()
{
	minVal=0;
	maxVal=0x1FFF;
}

CExREditCtrl::~CExREditCtrl()
{
}


BEGIN_MESSAGE_MAP(CExREditCtrl, CRichEditCtrl)
	//{{AFX_MSG_MAP(CExREditCtrl)
	ON_CONTROL_REFLECT(EN_CHANGE, OnChange)
	ON_WM_LBUTTONDBLCLK()
	ON_WM_KEYUP()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CExREditCtrl message handlers

void CExREditCtrl::OnChange() 
{
	char	line[10], str[10],buff[10];
	long	startChar, endChar, val = minVal-1;
	int		i = 0;

	memset(str,  0, 10);
	memset(buff, 0, 10);

	GetSel(startChar, endChar);
	if (startChar == 0)	{
		EmptyUndoBuffer();
		return;
	}

	GetLine( 0, line, 10);
	sprintf(buff, line);
	sscanf (buff, "%x", &val);
	sprintf(str,  "%x", val);
	
	if(val < minVal || val > maxVal || (val == minVal-1 && buff[0] != 13) )
		Undo();
	else
		while(buff[i] != 13)
			if(buff[i] != str[i++])
				Undo();

	EmptyUndoBuffer();
}

void CExREditCtrl::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	int nID;
	nID=this->GetDlgCtrlID();
	PostMessage(REPM_DBLCLK,nID,NULL);
	CRichEditCtrl::OnLButtonDblClk(nFlags, point);
}

void CExREditCtrl::SetTextFromLong(long val)
{
	char str[10];

	if(val == 0)
		sprintf(str,"");
	else
		sprintf(str,"%X",val);
	this->SetWindowText(str);
}

long CExREditCtrl::GetLong()
{
	long ret;
	char str[10];

	this->GetWindowText(str,10);
	if(ret = strlen(str))
		sscanf(str,"%x",&ret);
	
	return ret;
}

short CExREditCtrl::GetShort()
{
	short	ret;
	char	str[10];

	this->GetWindowText(str, 10);
	if(ret = strlen(str))
		sscanf(str,"%x",&ret);

	return ret;
}

void CExREditCtrl::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	// TODO: Add your message handler code here and/or call default
	int nID;
	nID=this->GetDlgCtrlID();
	
	if(nChar==0x0000000d && /*nFlags==0x0000c01c*/((nFlags&0x0000c000)==0x0000c000)) //enter code
		PostMessage(REPM_ENTERCLK,nID,NULL);
	CRichEditCtrl::OnKeyUp(nChar, nRepCnt, nFlags);
}

