// SplashingDialog.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "SplashingDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSplashingDialog dialog


CSplashingDialog::CSplashingDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CSplashingDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSplashingDialog)
	//}}AFX_DATA_INIT

	sprintf(m_ver_str,"Version:");
	sprintf(m_sys_str,"System:");
}


void CSplashingDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSplashingDialog)
	DDX_Control(pDX, IDC_REDIT_VER, m_redit_ver);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSplashingDialog, CDialog)
	//{{AFX_MSG_MAP(CSplashingDialog)
	ON_WM_PAINT()
	ON_BN_CLICKED(IDC_BUTTON_CLOSE, OnButtonClose)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSplashingDialog message handlers

BOOL CSplashingDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();

	CHARFORMAT cf;

	CString SplashText = "no version";

	SplashText = m_ver_str;
	SplashText += "\n";
	SplashText += m_sys_str;

	m_redit_ver.SetSel(0, -1);
	m_redit_ver.GetSelectionCharFormat(cf);
	
	cf.yHeight		+= 40;
	cf.dwEffects	= CFE_BOLD;
	//cf.crTextColor	= RGB(255, 255, 255);
	sprintf(cf.szFaceName,"Arial");

	m_redit_ver.SetSelectionCharFormat(cf);
	//m_redit_ver.SetBackgroundColor(FALSE,RGB(0, 0, 245));
	m_redit_ver.SetBackgroundColor(FALSE,RGB(0xff,0xff,0xff)); //White
	m_redit_ver.SetWindowText(SplashText.GetBuffer(100));	
	
	static BOOL isFirst=TRUE;
	
	if(isFirst==FALSE)
		GetDlgItem(IDC_BUTTON_CLOSE)->ShowWindow(SW_SHOWNORMAL   );
	isFirst=FALSE;

	return TRUE;
}

void CSplashingDialog::SetVerString(char *_ver_string)
{
	strcpy(m_ver_str,_ver_string);
}

void CSplashingDialog::SetSystemString(char *_ver_string)
{
	strcpy(m_sys_str,_ver_string);
}

void CSplashingDialog::OnPaint() 
{
	CPaintDC pDC(this); // device context for painting
	
	CBitmap bmp;
	if (bmp.LoadBitmap(IDB_BITMAP_SPLASHING))
	{
		// Get the size of the bitmap
		BITMAP bmpInfo;
		bmp.GetBitmap(&bmpInfo);

		// Create an in-memory DC compatible with the
		// display DC we're using to paint
		CDC dcMemory;
		dcMemory.CreateCompatibleDC(&pDC);

		// Select the bitmap into the in-memory DC
		CBitmap* pOldBitmap = dcMemory.SelectObject(&bmp);

		// Find a centerpoint for the bitmap in the client area
//		CRect rect;
//		GetClientRect(&rect);
//	  
//		int nX = rect.left + (rect.Width() - bmpInfo.bmWidth) / 2;
//		int nY = rect.top;
//
//		this->SetWindowPos(&wndTop,nX,nY,bmpInfo.bmWidth,bmpInfo.bmHeight,SWP_NOMOVE);

		// Copy the bits from the in-memory DC into the on-
		// screen DC to actually do the painting. Use the centerpoint
		// we computed for the target offset.
		pDC.BitBlt(0,0/*nX, nY*/, bmpInfo.bmWidth, bmpInfo.bmHeight, &dcMemory, 
												 0, 0, SRCCOPY);

		dcMemory.SelectObject(pOldBitmap);
	}
	else
		TRACE0("ERROR: Where's IDB_BITMAP1?\n");
}

void CSplashingDialog::OnButtonClose() 
{
	// TODO: Add your control notification handler code here
	this->OnOK();	
}


