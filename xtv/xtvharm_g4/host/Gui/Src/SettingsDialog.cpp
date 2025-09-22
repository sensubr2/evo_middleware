// SettingsDialog.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "SettingsDialog.h"
#include "HarmRegistry.h"
#include "engine.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSettingsDialog dialog


CSettingsDialog::CSettingsDialog(CHarmonizerDlg* pParent /*=NULL*/)
	: CDialog(CSettingsDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSettingsDialog)
	m_radio_file_trans = -1;
	m_edit_drive_num = 0;
	m_ComPortSendDelay = 0;
	//}}AFX_DATA_INIT
//	pcipAddress = (CIPAddressCtrl*)GetDlgItem(IDC_IPADDRESS);
//	pcipAddress->SetAddress(pParent->IP0,pParent->IP1,pParent->IP2,pParent->IP3);
//	m_ip_ctrl.
	mpParent=pParent;

}


void CSettingsDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSettingsDialog)
	DDX_Control(pDX, IDC_DEBUG_LEVEL, m_DebugLevel);
	DDX_Control(pDX, IDC_DEBUG_COMP, m_DebugComp);
	DDX_Control(pDX, IDC_IPADDRESS, m_ip_ctrl);
	DDX_Control(pDX, IDC_COMBO_PORTS, m_cmb_port);
	DDX_Radio(pDX, IDC_RADIO_IP, m_radio_file_trans);
	DDX_Text(pDX, IDC_EDIT_DRIVE_NUM, m_edit_drive_num);
	DDV_MinMaxInt(pDX, m_edit_drive_num, 0, 100);
	DDX_Text(pDX, IDC_EDIT_COMPORT_DELAY, m_ComPortSendDelay);
	DDV_MinMaxUInt(pDX, m_ComPortSendDelay, 0, 1000);
	//}}AFX_DATA_MAP
	pcipAddress = (CIPAddressCtrl*)GetDlgItem(IDC_IPADDRESS);
//	pcipAddress->SetAddress(mpParent->IP0,mpParent->IP1,mpParent->IP2,mpParent->IP3);
}


BEGIN_MESSAGE_MAP(CSettingsDialog, CDialog)
	//{{AFX_MSG_MAP(CSettingsDialog)
	ON_BN_CLICKED(IDC_RADIO_IP, OnRadioIp)
	ON_BN_CLICKED(IDC_RADIO_COM, OnRadioCom)
	ON_BN_CLICKED(IDC_RADIO_HI_SPEED, OnRadioHiSpeed)
	ON_BN_CLICKED(IDC_RADIO_D2D, OnRadioD2d)
	ON_BN_CLICKED(IDC_RESETREGISTRY, OnResetregistry)
	ON_BN_CLICKED(IDC_SET_DEBUG_LEVEL, OnSetDebugLevel)
	ON_BN_CLICKED(IDC_FH_TOGGLE, OnFhToggle)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSettingsDialog message handlers

void CSettingsDialog::OnOK() 
{
	// TODO: Add extra validation here
	UpdateData();
	if(m_cmb_port.GetCurSel())
	{
		m_cmb_port.GetLBText(m_cmb_port.GetCurSel(),mpParent->m_portStr);
		mpParent->m_port=mpParent->m_portStr[3]-'0';
	}
	if(!pcipAddress->IsBlank())
		pcipAddress->GetAddress(mpParent->m_gIPAddress.IP_1,mpParent->m_gIPAddress.IP_2,mpParent->m_gIPAddress.IP_3,mpParent->m_gIPAddress.IP_4);
	mpParent->m_file_transfer_pipe=(FILE_TRANSFER_PIPE)m_radio_file_trans;
	setTargetDriveNum(m_edit_drive_num);
	setComPortSendDelay(m_ComPortSendDelay);
	CDialog::OnOK();
}

BOOL CSettingsDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here
	pcipAddress->SetAddress(mpParent->m_gIPAddress.IP_1,mpParent->m_gIPAddress.IP_2,mpParent->m_gIPAddress.IP_3,mpParent->m_gIPAddress.IP_4);
	m_cmb_port.AddString("");
	HANDLE hCom;
	char comStr[5];
	for(int i=1;i<10;i++)
	{
		sprintf(comStr,"com%d",i);
		hCom = CreateFile( comStr,
                     GENERIC_READ | GENERIC_WRITE,
                     0,				/* comm devices must be opened w/exclusive-access */
                     NULL,			/* no security attributes						  */
                     OPEN_EXISTING, /* comm devices must use OPEN_EXISTING			  */
                     0,				/* not overlapped I/O							  */
                     NULL			/* hTemplate must be NULL for comm devices		  */
                     );

		if (hCom != INVALID_HANDLE_VALUE)
		{
			m_cmb_port.AddString(comStr);
			CloseHandle(hCom);
		}
	}
	m_cmb_port.SetCurSel(0);
	m_radio_file_trans=mpParent->m_file_transfer_pipe;

	m_edit_drive_num=getTargetDriveNum();
	m_ComPortSendDelay = getComPortSendDelay();

#ifndef DISK2DISK_FILE_TRANSFER
	if(mpParent->file_transfer_pipe==FILE_TRANSFER_DISK2DISK)
		m_radio_file_trans=FILE_TRANSFER_OVER_COM;
	this->GetDlgItem(IDC_RADIO_D2D)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_STAT_DRIVE_NUM)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_EDIT_DRIVE_NUM)->EnableWindow(FALSE);
#endif /* DISK2DISK_FILE_TRANSFER */

    switch(mpParent->m_file_transfer_pipe)
    {
    case FILE_TRANSFER_OVER_COM:
        OnRadioCom();
        break;
    case FILE_TRANSFER_OVER_IP:
        OnRadioIp();
        break;
    case FILE_TRANSFER_DISK2DISK:
        OnRadioD2d();
        break;
    case FILE_TRANSFER_OVER_HI_SPEED:
        OnRadioHiSpeed();
        break;

    }
/*
	if(mpParent->m_file_transfer_pipe!=FILE_TRANSFER_OVER_IP)
	{
		this->GetDlgItem(IDC_STAT_IP)->EnableWindow(FALSE);		
		pcipAddress->EnableWindow(FALSE);
	}

	if(mpParent->m_file_transfer_pipe!=FILE_TRANSFER_DISK2DISK)
	{
		this->GetDlgItem(IDC_STAT_DRIVE_NUM)->EnableWindow(FALSE);
		this->GetDlgItem(IDC_EDIT_DRIVE_NUM)->EnableWindow(FALSE);
	}

    if(mpParent->m_file_transfer_pipe!=FILE_TRANSFER_OVER_COM)
	{
		this->GetDlgItem(IDC_EDIT_COMPORT_DELAY)->EnableWindow(FALSE);
		this->GetDlgItem(IDC_STATIC_OVERCOM1)->EnableWindow(FALSE);
        this->GetDlgItem(IDC_STATIC_OVERCOM2)->EnableWindow(FALSE);
	}
*/
	UpdateData(FALSE);
	/*if(m_chk_com_port==TRUE)
		pcipAddress->EnableWindow(FALSE);
	if(m_chk_parallel_port==TRUE)
		pcipAddress->EnableWindow(FALSE);*/
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

/*void CSettingsDialog::OnChkComPort() 
{
	// TODO: Add your control notification handler code here
	UpdateData();

	if(m_chk_com_port==TRUE)
	{
		m_chk_parallel_port=FALSE;
		pcipAddress->EnableWindow(FALSE);
	}
	else
		pcipAddress->EnableWindow(TRUE);
	UpdateData(FALSE);
}

void CSettingsDialog::OnChkParallel() 
{
	// TODO: Add your control notification handler code here
	UpdateData();

	if(m_chk_parallel_port==TRUE)
	{
		m_chk_com_port=FALSE;
		pcipAddress->EnableWindow(FALSE);
	}
	else
		pcipAddress->EnableWindow(TRUE);
	UpdateData(FALSE);
}*/

void CSettingsDialog::OnRadioIp() 
{
	// TODO: Add your control notification handler code here
    // Enable Over IP
	pcipAddress->EnableWindow();
	this->GetDlgItem(IDC_STAT_IP)->EnableWindow();		

    // Disable D2D
	this->GetDlgItem(IDC_STAT_DRIVE_NUM)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_EDIT_DRIVE_NUM)->EnableWindow(FALSE);

    // Disable Over Com port
    this->GetDlgItem(IDC_EDIT_COMPORT_DELAY)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_STATIC_OVERCOM1)->EnableWindow(FALSE);
    this->GetDlgItem(IDC_STATIC_OVERCOM2)->EnableWindow(FALSE);
}

void CSettingsDialog::OnRadioCom() 
{
	// TODO: Add your control notification handler code here
    
    // Disable Over IP
	pcipAddress->EnableWindow(FALSE);	
	this->GetDlgItem(IDC_STAT_IP)->EnableWindow(FALSE);		

    // Disable D2D
	this->GetDlgItem(IDC_STAT_DRIVE_NUM)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_EDIT_DRIVE_NUM)->EnableWindow(FALSE);

    // Enable Over Com port
    this->GetDlgItem(IDC_EDIT_COMPORT_DELAY)->EnableWindow(TRUE);
	this->GetDlgItem(IDC_STATIC_OVERCOM1)->EnableWindow(TRUE);
    this->GetDlgItem(IDC_STATIC_OVERCOM2)->EnableWindow(TRUE);
}

void CSettingsDialog::OnRadioHiSpeed() 
{
	// TODO: Add your control notification handler code here
    // Disable Over IP
	pcipAddress->EnableWindow(FALSE);	
	this->GetDlgItem(IDC_STAT_IP)->EnableWindow(FALSE);		

    // Disable D2D
	this->GetDlgItem(IDC_STAT_DRIVE_NUM)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_EDIT_DRIVE_NUM)->EnableWindow(FALSE);

    // Disable Over Com port
    this->GetDlgItem(IDC_EDIT_COMPORT_DELAY)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_STATIC_OVERCOM1)->EnableWindow(FALSE);
    this->GetDlgItem(IDC_STATIC_OVERCOM2)->EnableWindow(FALSE);
}

void CSettingsDialog::OnRadioD2d() 
{
	// TODO: Add your control notification handler code here
	 // Disable Over IP
	pcipAddress->EnableWindow(FALSE);	
	this->GetDlgItem(IDC_STAT_IP)->EnableWindow(FALSE);		

    // Disable D2D
	this->GetDlgItem(IDC_STAT_DRIVE_NUM)->EnableWindow(TRUE);
	this->GetDlgItem(IDC_EDIT_DRIVE_NUM)->EnableWindow(TRUE);

    // Disable Over Com port
    this->GetDlgItem(IDC_EDIT_COMPORT_DELAY)->EnableWindow(FALSE);
	this->GetDlgItem(IDC_STATIC_OVERCOM1)->EnableWindow(FALSE);
    this->GetDlgItem(IDC_STATIC_OVERCOM2)->EnableWindow(FALSE);
}

void CSettingsDialog::OnResetregistry() 
{
	// TODO: Add your control notification handler code here
	CHarmRegistry::Reset();
}

void CSettingsDialog::OnSetDebugLevel() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	XULONG debug_level = m_DebugLevel.GetCurSel();
	XHARM_DBG_COMP  debug_comp  = (XHARM_DBG_COMP) (m_DebugComp.GetCurSel());
	SetDebugLevel(debug_comp, debug_level);	
}

void CSettingsDialog::OnFhToggle() 
{
	static fh_on = 0;
	fh_on ^= 1;
	SetDebugLevel((XHARM_DBG_COMP)-1, 0);	
	
}