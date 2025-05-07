// MFCGuiDlg.cpp : implementation file
//

#include "stdafx.h"
#include "MFCGui.h"
#include "MFCGuiDlg.h"
#include <framework/inc/outBuffer.h>
#include <amsPortingLayer/inc/System.h>
#include <framework/inc/amsEvents.h>

#include "ams.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CMFCGuiDlg dialog

CMFCGuiDlg::CMFCGuiDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CMFCGuiDlg::IDD, pParent)
, channel(55)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}


BEGIN_MESSAGE_MAP(CMFCGuiDlg, CDialog)
#if defined(_DEVICE_RESOLUTION_AWARE) && !defined(WIN32_PLATFORM_WFSP)
	ON_WM_SIZE()
#endif
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDC_BUTTON1, &CMFCGuiDlg::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &CMFCGuiDlg::OnBnClickedButton2)
	//ON_BN_CLICKED(IDC_BUTTON3, &CMFCGuiDlg::OnBnClickedButton3)
	ON_BN_CLICKED(IDC_BUTTON4, &CMFCGuiDlg::OnBnClickedButton4)
	ON_BN_CLICKED(IDC_BUTTON5, &CMFCGuiDlg::OnBnClickedButton5)
END_MESSAGE_MAP()


// CMFCGuiDlg message handlers

/*extern int AMSConnect();*/
BOOL CMFCGuiDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here	
	AMSInit(this->m_hWnd,_T("mob02hp"),_T("/mvg/4yaffa/execute.php"),5);
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

#if defined(_DEVICE_RESOLUTION_AWARE) && !defined(WIN32_PLATFORM_WFSP)
void CMFCGuiDlg::OnSize(UINT /*nType*/, int /*cx*/, int /*cy*/)
{
	DRA::RelayoutDialog(
		AfxGetInstanceHandle(), 
		this->m_hWnd, 
		DRA::GetDisplayMode() != DRA::Portrait ? 
			MAKEINTRESOURCE(IDD_MFCGUI_DIALOG_WIDE) : 
			MAKEINTRESOURCE(IDD_MFCGUI_DIALOG));
}
#endif

unsigned short	transportStreamId=212,networkId=60,serviceId=92;
unsigned char         componenTag       = 1;
unsigned char         IP_SrcAddressType = 10;
unsigned char         IP_SrcAddress[6]  = {1,1,1,1,1,1} ;
unsigned char         IP_DestAddressType= 10;
unsigned char         IP_DestAddress[6] = {2,2,2,2,2,2};


void CMFCGuiDlg::OnBnClickedButton1()
{
	static int flag = 0;
	OutBufferBe b(eventBuff_);
	char len = 24;
	unsigned char source = ESG;
	
	if (0 == flag) {
		transportStreamId = 3;
		networkId         = 2;
		serviceId         = (unsigned short)channel ;
		flag++;
	}
	else {
		transportStreamId = 12;
		networkId         = 1;
		serviceId         = (unsigned short)33 ;
		flag = 0;
	}

	b.SetIdx(6);

	b << (unsigned char) PROGRAM_OPEN 
		<< len
		<< transportStreamId
		<< networkId 
		<< serviceId
		<< componenTag
		<< IP_SrcAddressType
		<< (char*)IP_SrcAddress
		<< IP_DestAddressType
		<< (char*)IP_DestAddress;

	AMS_Event(source,len,eventBuff_);
}


void CMFCGuiDlg::OnBnClickedButton2()
{
	unsigned char source = VERIFIER;
	char len = 0;
	AMS_Event(source,len,eventBuff_);
	AfxMessageBox(_T("File Sent"));
}

void CMFCGuiDlg::OnEnChangeEdit4()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialog::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CMFCGuiDlg::OnBnClickedButton3()
{
	OutBufferBe b(eventBuff_);
	unsigned char source = ESG;
	char len = 24;

	b.SetIdx(6);

	b << (unsigned char) SIGNAL_LOSS 
		<< len
		<< transportStreamId
		<< networkId 
		<< serviceId
		<< componenTag
		<< IP_SrcAddressType
		<< (char*)IP_SrcAddress
		<< IP_DestAddressType
		<< (char*)IP_DestAddress;
	
	AMS_Event(source,len,eventBuff_);
}

void CMFCGuiDlg::OnBnClickedButton4()
{
	OutBufferBe b(eventBuff_);
	unsigned char source = ESG;
	char len = 24;

	b.SetIdx(6);

	b << (unsigned char) SIGNAL_LOCK 
		<< len
		<< transportStreamId
		<< networkId 
		<< serviceId
		<< componenTag
		<< IP_SrcAddressType
		<< (char*)IP_SrcAddress
		<< IP_DestAddressType
		<< (char*)IP_DestAddress;
	
	AMS_Event(source,len,eventBuff_);
}

void CMFCGuiDlg::OnBnClickedButton5()
{
	static int i =  0;
	unsigned char source = ESG;
	char len = 2;

	OutBufferBe b(eventBuff_);

	if (i == 0)
	  b << (unsigned char) STANDBY_IN  << len;
	else
	   b << (unsigned char) STANDBY_OUT << len;

    i = 1 - i;
	
	AMS_Event(source,len,eventBuff_);
}



