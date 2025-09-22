// EventsButtons.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "EventsButtons.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define EVE_BTN_CLK_MSG WM_USER + 2
/////////////////////////////////////////////////////////////////////////////
// CEventsButtons

CEventsButtons::CEventsButtons()
{
	pFont=new CFont;
	pFont->CreatePointFont( 80,"MS Sans Serif");
}

CEventsButtons::~CEventsButtons()
{
	delete pFont;
}


BEGIN_MESSAGE_MAP(CEventsButtons, CButton)
	//{{AFX_MSG_MAP(CEventsButtons)
	ON_CONTROL_REFLECT(BN_CLICKED, OnClicked)
	ON_WM_NCPAINT()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEventsButtons message handlers

void CEventsButtons::OnClicked() 
{
	// TODO: Add your control notification handler code here
	char MyText[50];
	this->GetWindowText(MyText,50);
	PostMessage(EVE_BTN_CLK_MSG,(unsigned int)MyText,NULL);
}



void CEventsButtons::OnNcPaint() 
{
	// TODO: Add your message handler code here
	//CFont *pFont;
//	pFont=new CFont;
//	pFont->CreatePointFont( 80,"MS Sans Serif");
	//pFont->CreateFont( 13,5,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,NULL);
	this->SetFont(pFont);
//	delete pFont;
	// Do not call CButton::OnNcPaint() for painting messages
}

