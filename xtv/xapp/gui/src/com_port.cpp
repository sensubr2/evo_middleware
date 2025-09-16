
#include "stdafx.h"
#include "testappl.h"
#include "com_port.h"


// CComPort dialog

IMPLEMENT_DYNAMIC(CComPort, CDialog)

CComPort::CComPort(CWnd* pParent /*=NULL*/)
	: CDialog(CComPort::IDD, pParent)
	, m_StbName("default")
	, m_ComPort(1)
	, m_isCom(TRUE)
	, m_IP("0.0.0.0")
	, m_Port(20247)//STB IP recv port - constant for Hermes STBs
	, m_StbLogPort(0)
	, m_AutoLogSave (TRUE)
	, m_XappLogPort(0)
{
#ifndef _WIN32_WCE
	EnableActiveAccessibility();
#endif

	EnableAutomation();
}
BOOL CComPort::OnInitDialog() 
{
   CDialog::OnInitDialog();
   
   c_ComPort.EnableWindow (FALSE);
   c_IP.EnableWindow (TRUE);
   
   //AG@NSD: comment so only one radio button will be checked for communication
 	//SendDlgItemMessage(IDC_RADIO_COM, BM_SETCHECK ,TRUE, NULL);
	SendDlgItemMessage(IDC_AUTO_LOGS_SAVE, BM_SETCHECK, TRUE, NULL);
	//SendDlgItemMessage(IDC_RADIO_COM, BM_CLICK ,NULL, NULL);

   return TRUE;   // return TRUE unless you set the focus to a control
                  // EXCEPTION: OCX Property Pages should return FALSE
}
CComPort::~CComPort()
{
}

void CComPort::OnFinalRelease()
{
	// When the last reference for an automation object is released
	// OnFinalRelease is called.  The base class will automatically
	// deletes the object.  Add additional cleanup required for your
	// object before calling the base class.

	CDialog::OnFinalRelease();
}

void CComPort::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_STB_NAME, m_StbName);
	DDX_Text(pDX, IDC_STB_LOG_PORT, m_StbLogPort);
	DDX_Text(pDX, IDC_EDITPORT, m_ComPort);
	DDX_Control (pDX, IDC_EDITPORT, c_ComPort);
	DDV_MinMaxUInt(pDX, m_ComPort, 1, 20);
	DDX_Radio(pDX, IDC_RADIO_COM, m_isCom);
	DDX_Text(pDX, IDC_IPADDRESS, m_IP);
	DDX_Control (pDX, IDC_IPADDRESS, c_IP);
	//DDX_Text(pDX, IDC_PORT, m_Port);
	DDV_MinMaxInt(pDX, m_Port, 1, 25555);
	DDX_Check(pDX, IDC_AUTO_LOGS_SAVE, m_AutoLogSave);
	DDX_Text(pDX, IDC_XAPP_PORT, m_XappLogPort);
}


BEGIN_MESSAGE_MAP(CComPort, CDialog)
	ON_BN_CLICKED(IDOK, &CComPort::OnBnClickedOk)
	ON_BN_CLICKED(IDC_RADIO_IP, &CComPort::OnBnClickedRadioIp)
	ON_BN_CLICKED(IDC_RADIO_COM, &CComPort::OnBnClickedRadioCom)
END_MESSAGE_MAP()

BEGIN_DISPATCH_MAP(CComPort, CDialog)
END_DISPATCH_MAP()

// Note: we add support for IID_IComPort to support typesafe binding
//  from VBA.  This IID must match the GUID that is attached to the 
//  dispinterface in the .IDL file.

// {B7FE752A-E50B-4F0A-9053-6C96733B4870}
static const IID IID_IComPort =
{ 0xB7FE752A, 0xE50B, 0x4F0A, { 0x90, 0x53, 0x6C, 0x96, 0x73, 0x3B, 0x48, 0x70 } };

BEGIN_INTERFACE_MAP(CComPort, CDialog)
	INTERFACE_PART(CComPort, IID_IComPort, Dispatch)
END_INTERFACE_MAP()


// CComPort message handlers

void CComPort::OnBnClickedOk()
{
	// TODO: Add your control notification handler code here
	UpdateData();
	OnOK();
}
int CComPort::GetComPort()
{
   return m_ComPort;
}

BOOL CComPort::isCom()
{
   return m_isCom;
}
void CComPort::OnBnClickedRadioIp()
{
	// TODO: Add your control notification handler code here
	UpdateData();
	c_ComPort.EnableWindow (FALSE);
	c_IP.EnableWindow (TRUE);
}

void CComPort::OnBnClickedRadioCom()
{
	// TODO: Add your control notification handler code here
	UpdateData();
	c_ComPort.EnableWindow (TRUE);
	c_IP.EnableWindow (FALSE);
}

