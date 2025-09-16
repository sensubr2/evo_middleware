// Test_connectionDlg.cpp : implementation file
//

#include "xtvtypes.h"
#include "NDScomglue.h"

#include "stdafx.h"
#include "Test_connection.h"
#include "Test_connectionDlg.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


// CTest_connectionDlg dialog




CTest_connectionDlg::CTest_connectionDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CTest_connectionDlg::IDD, pParent)
	, m_ComPort(1)
	, m_isCom(TRUE)
	, m_IP("0.0.0.0")
	, m_Port(20247)//STB IP recv port - constant for Hermes STBs
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CTest_connectionDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDITPORT, m_ComPort);
	DDX_Control (pDX, IDC_EDITPORT, c_ComPort);
	DDV_MinMaxUInt(pDX, m_ComPort, 1, 20);
	DDX_Radio(pDX, IDC_RADIO_COM, m_isCom);
	DDX_Text(pDX, IDC_IPADDRESS, m_IP);
	DDX_Control (pDX, IDC_IPADDRESS, c_IP);
	DDV_MinMaxInt(pDX, m_Port, 1, 25555);
	DDX_Text(pDX, IDC_EDIT1, m_Port);
	DDX_Control (pDX, IDC_EDIT1, c_IpPort);
	DDX_Text(pDX, IDC_TEXT, m_StrToSend);
}

BEGIN_MESSAGE_MAP(CTest_connectionDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(ID_SEND, &CTest_connectionDlg::OnBnClickedSend)
	ON_BN_CLICKED(IDC_RADIO_COM, &CTest_connectionDlg::OnBnClickedRadioCom)
	ON_BN_CLICKED(IDC_RADIO_IP, &CTest_connectionDlg::OnBnClickedRadioIp)
	ON_EN_CHANGE(IDC_EDITPORT, &CTest_connectionDlg::OnEnChangeEditport)
END_MESSAGE_MAP()


// CTest_connectionDlg message handlers

BOOL CTest_connectionDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CTest_connectionDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CTest_connectionDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}



// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CTest_connectionDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CTest_connectionDlg::OnBnClickedSend()
{
	int length;
	length = m_StrToSend.GetLength();

//	NDSCOM_Init(m_ComPort);
	//NDSCOM_SendMsg((XUCHAR*)m_StrToSend, length);
}

int CTest_connectionDlg::GetComPort()
{
   return m_ComPort;
}

BOOL CTest_connectionDlg::isCom()
{
   return m_isCom;
}


void CTest_connectionDlg::OnBnClickedRadioCom()
{
	UpdateData();
	c_ComPort.EnableWindow (TRUE);
	c_IP.EnableWindow (FALSE);
	c_IpPort.EnableWindow (FALSE);
}

void CTest_connectionDlg::OnBnClickedRadioIp()
{
	UpdateData();
	c_ComPort.EnableWindow (FALSE);
	c_IP.EnableWindow (TRUE);
	c_IpPort.EnableWindow (TRUE);
}

void CTest_connectionDlg::OnEnChangeEditport()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialog::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}
