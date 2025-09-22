// HarmonizerDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "HarmonizerDlg.h"
#include "SettingsDialog.h"

#define PRAGUI
#include "PRAmessageparser.h"

#ifdef DISK2DISK_FILE_TRANSFER
#include "XtvOnPCFix.h"
extern "C"
{
#include "XTVFSAPI.h"
#include "transfer.h"
}
#endif /* DISK2DISK_FILE_TRANSFER */

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CHarmonizerDlg  *pCHarmonizerDlg;

static XULONG ctol(XUCHAR *arg, int length)
{
    XULONG ret_value = 0;
    XUCHAR i;

    for  ( i = 0; i < length; i++ )
		ret_value = (ret_value * 256) + (arg[i] & 0x000000ff);

    return ret_value;
}

// This CallBack function will be called by the Engine when special
// messages will be received by the Engine. Messages such as the
// current test that the IRD is running currently in the FS Automatic
// test.
void MsgCBFunc(void *IRD_msg, int msg_type)
{
    int test_num;

    switch (msg_type)
    {
        case HARM_IRD_MSG_FOR_FS_AUTO:  // Message from target for FS Auto.
        {
            test_num = (int)ctol((XUCHAR *)IRD_msg, 2);

            // Call a method in the FSAuto class to display the test
            // number on the Modal screen.
            pCHarmonizerDlg->m_dlgAutoATPTab.DisplayStatus(test_num);
            break;
        }
        default :
	        break;

    } /* End switch !!! */ 

}

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerDlg dialog

CHarmonizerDlg::CHarmonizerDlg(int sPort,IPAddress IP,FILE_TRANSFER_PIPE p_file_transfer_pipe,int target_drive_num, unsigned int com_port_delay /*char *transfer_through_com,char *transfer_through_para*/,CWnd* pParent /*=NULL*/)
	: CDialog(CHarmonizerDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CHarmonizerDlg)
    m_sbar_ip = _T("");
    m_sbar_port = _T("");
    //}}AFX_DATA_INIT

    m_hIcon = AfxGetApp()->LoadIcon(IDI_ICON_NDS);

    setFileTransferPipe(p_file_transfer_pipe);
    setTargetDriveNum(target_drive_num);
    setComPortSendDelay(com_port_delay);
    m_file_transfer_pipe=p_file_transfer_pipe;
    m_port=sPort;
    m_gIPAddress.IP_1=IP.IP_1;
    m_gIPAddress.IP_2=IP.IP_2;
    m_gIPAddress.IP_3=IP.IP_3;
    m_gIPAddress.IP_4=IP.IP_4;

    //ChangeFileTransferType(p_file_transfer_pipe);


}

void CHarmonizerDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CHarmonizerDlg)
    DDX_Control(pDX, IDC_BTN_EXIT, m_ExitBtn);
    DDX_Text(pDX, IDC_STATIC_SBAR2, m_sbar_ip);
    DDV_MaxChars(pDX, m_sbar_ip, 40);
    DDX_Text(pDX, IDC_STATIC_SBAR, m_sbar_port);
    DDV_MaxChars(pDX, m_sbar_port, 40);
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CHarmonizerDlg, CDialog)
    //{{AFX_MSG_MAP(CHarmonizerDlg)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_DESTROY()
    ON_WM_CLOSE()
    ON_COMMAND(ID_SETTINGS_SETTINGS, OnSettingsMenu_Settings)
    ON_WM_TIMER()
    ON_BN_CLICKED(IDC_BTN_EXIT, OnBtnExit)
    //	ON_COMMAND(ID_DES_CONFIGURATION, OnDesConfigurationMenu)
    ON_COMMAND(ID_HELP_ABOUT, OnHelpAbout)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerDlg message handlers

BOOL CHarmonizerDlg::OnInitDialog()
{
        CMenu* pSysMenu;
        CWnd * pDlgItem;
    CRect rcSheet, rcCtrl;

    CDialog::OnInitDialog();

	
	// Alex : create the event that signals that ok button pressed
	PRA_init();

    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    //CMenu* pSysMenu = GetSystemMenu(FALSE);
    

    /* start the splashing screen */
    splashingDlg.SetVerString(theApp.GetGUIVersion());
    splashingDlg.SetSystemString(theApp.GetGUISystem());
    splashingDlg.Create(IDD_DIALOG_SPLASHING);

    // Load Main menu
    pSysMenu=new CMenu;
    pSysMenu->LoadMenu(IDR_MENU_HARMONIZER);
    SetMenu(pSysMenu);	

    // Load Icon
    SetIcon(m_hIcon, TRUE);			// Set big icon




	
    CHarmonizerDlg::GetClientRect(&rcSheet);
	

    // Get Status bar objects
    pDlgItem = GetDlgItem(IDC_STATIC_SBAR);
    pDlgItem->GetClientRect(&rcCtrl);
    int y =  rcSheet.bottom - rcCtrl.bottom-8;
    int x =  rcSheet.left - rcCtrl.left+8;
    int cy = rcCtrl.bottom; 
    int cx = rcCtrl.right; 
    pDlgItem->SetWindowPos(&wndTop,x,y,cx,cy,SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);

    pDlgItem = GetDlgItem(IDC_STATIC_SBAR2);
    pDlgItem->GetClientRect(&rcCtrl);
    x = x+cx+8;
    cy = rcCtrl.bottom; 
    pDlgItem->SetWindowPos(&wndTop,x,y,rcCtrl.right,cy,SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);

    pDlgItem = GetDlgItem(IDC_BTN_EXIT);
    pDlgItem->GetClientRect(&rcCtrl);
    cy = rcCtrl.bottom; 
    cx = rcCtrl.right;
    pDlgItem->GetWindowRect(&rcCtrl);
    pDlgItem->SetWindowPos(&wndTop,rcCtrl.left,y,rcCtrl.right,cy,SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);





    m_dlgPropSheet.AddPage(&m_dlgFileTransfer);
    m_dlgPropSheet.AddPage(&m_dlgCompare);
    m_dlgPropSheet.AddPage(&m_dlgFileSystem);
    m_dlgPropSheet.AddPage(&m_dlgAutoATPTab);
    m_dlgPropSheet.AddPage(&m_dlgRaspTab);
	m_dlgPropSheet.AddPage(&m_dlgRaspAutoTabDlg); //Alex:This is to insert the RASP Automation Tab into Harmonizer
	m_dlgPropSheet.AddPage(&m_dlgPRATabDlg); //Alex:This is to insert the PRA Tab into Harmonizer
    m_dlgPropSheet.AddPage(&m_dlgPlay);
    m_dlgPropSheet.AddPage(&m_dlgRec);
#ifdef GUI_CUT_DIVIDE_TAB
	m_dlgPropSheet.AddPage(&m_dlgCut);
#endif /* GUI_CUT_DIVIDE_TAB */

#ifdef GUI_SCRIPT_TAB
	m_dlgPropSheet.AddPage(&m_dlgScript);
#endif /* GUI_SCRIPT_TAB */

	m_dlgPropSheet.EnableStackedTabs(FALSE); // Alex : if there are more tabs than the width of the GUI then create a scroll

	m_dlgPropSheet.Create(this, WS_CHILD | WS_VISIBLE, 0);
	m_dlgPropSheet.ModifyStyleEx (0, WS_EX_CONTROLPARENT);
	m_dlgPropSheet.ModifyStyle( 0, WS_TABSTOP );
	m_dlgPropSheet.SetWindowPos(&wndBottom , rcSheet.left, rcSheet.top, rcSheet.right, rcSheet.bottom, 
		SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);

	
        // Initialize Processes and Serial Communication (Engine.dll)
	sprintf(m_portStr,"com%d",m_port);
	m_port_con=0;

	if(InitProcesses(/*(m_file_transfer_pipe==FILE_TRANSFER_OVER_IP)?0:*/m_port, MsgCBFunc) )
	{
		
		m_sbar_port=" Unable to set port ";
	}
	else
	{
		m_port_con=1;
		m_sbar_port="  Connected through ";
	}
	m_sbar_port+=m_portStr;
	
	sprintf(m_ipStr,"%d.%d.%d.%d",m_gIPAddress.IP_1,m_gIPAddress.IP_2,m_gIPAddress.IP_3,m_gIPAddress.IP_4);

	UpdateData(FALSE);

	SetTimer(1, 2000, NULL);
	Sleep(2000);

        ChangeFileTransferType(m_file_transfer_pipe);
	
	/* stop the splashing screen */
	splashingDlg.DestroyWindow();
	delete pSysMenu;


	g_des_inf.isDesInit=DES_NOT_INITIALIZED;
	g_des_inf.isActivate=FALSE;

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CHarmonizerDlg::OnSysCommand(UINT nID, LPARAM lParam)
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

void CHarmonizerDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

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

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CHarmonizerDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CHarmonizerDlg::OnDestroy() 
{
    CDialog::OnDestroy();

    // TODO: Add your message handler code here
    exitDlg.Create(IDD_DIALOG_EXIT);
    ExitAll();
    exitDlg.DestroyWindow();	
}

void CHarmonizerDlg::OnClose() 
{
	// TODO: Add your message handler code here and/or call default
	if(MessageBox( "Are you sure you want to exit?", SYSTEM, MB_ICONQUESTION | MB_YESNO) == IDYES)
	{
#ifdef DISK2DISK_FILE_TRANSFER
		XtvDiskOnPCFix("a:\\");
#endif /* DISK2DISK_FILE_TRANSFER */
		CDialog::OnClose();
	}
}

void CHarmonizerDlg::OnSettingsMenu_Settings() 
{
    // TODO: Add your command handler code here
    IPAddress tmpIP;
    int portSuc=0;
    int       tmpPort=m_port;
    memcpy(&tmpIP,&m_gIPAddress,sizeof(IPAddress));

    CSettingsDialog setDlg(this);
    if(setDlg.DoModal()==IDOK)
    {
        if(m_file_transfer_pipe==FILE_TRANSFER_OVER_COM)
        {
            
                if(!m_port_con)
                    portSuc=InitProcesses(m_port, MsgCBFunc);
                else
                    portSuc=ChangePort(m_port);

                sprintf(m_portStr,"com%d",m_port);
                if(portSuc)
                { 
                    // Fail
                    m_port_con=0;
                    m_sbar_port=" Unable to set port ";
                }
                else
                { 
                    // OK
                    CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_COMPORT_PORT,m_portStr,TRUE);
                    m_port_con=1;
                    m_sbar_port="  Connected through ";
                }
                m_sbar_port+=m_portStr;
            
        }
		
        else if(m_file_transfer_pipe == FILE_TRANSFER_OVER_IP)
        {
            CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_PIPE,"FILE_TRANSFER_OVER_IP",TRUE);
            sprintf(m_ipStr,"%d.%d.%d.%d",m_gIPAddress.IP_1,m_gIPAddress.IP_2,m_gIPAddress.IP_3,m_gIPAddress.IP_4);
            /* indicate using IP and not com port */
            // ????? m_port = 0;
            if(SetIPAddress(m_gIPAddress))
            {
                CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_IP, m_ipStr, TRUE);
                m_sbar_ip="  File Transfer through ";
                m_sbar_port="  Connected through ";
            }
            else
            {
                m_sbar_ip=" Unable to set IP ";
                m_sbar_port=" Unable to set IP ";
            }
			
            if(!m_port_con)
            {
                portSuc=InitProcesses(m_port, MsgCBFunc);

                if(!portSuc)
                {
                    /*WritePrivateProfileStruct("IPaddress","IP",&m_gIPAddress,sizeof(m_gIPAddress),"Harmonizer.ini");*/
					//CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_DES_INIT,"NO",TRUE);
					CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_COMPORT_IP, m_ipStr);
					
                    m_port_con=1;
                }
                else
                {
                    m_port_con=0;
                }
            }

            m_sbar_ip+=   m_ipStr;
            m_sbar_port+= m_ipStr;
            UpdateData(FALSE);
        } 
		else ChangeFileTransferType(m_file_transfer_pipe); //ilya
		
    }/* if(setDlg.DoModal()==IDOK) */
	
}


void CHarmonizerDlg::OnTimer(UINT nIDEvent) 
{
	// TODO: Add your message handler code here and/or call default
//	m_sbar_port_ctrl.FlashWindow(TRUE);
	static int port_message_index=0,ip_message_index=0;
	static char line_port[40],line_ip[40];
	if(!m_port_con && port_message_index<5)
		{
			strcpy(line_port,m_sbar_port.GetBuffer(40));
			m_sbar_port.Empty();
			UpdateData(FALSE);
		}
	if(!m_ip_con && ip_message_index<5)
	{
		strcpy(line_ip,m_sbar_ip.GetBuffer(40));
		m_sbar_ip.Empty();
		UpdateData(FALSE);
	}
	if((!m_port_con && port_message_index<5) || (!m_ip_con && ip_message_index<5))
		Sleep(200);
	if(!m_port_con)
	{
		if(port_message_index<5)
		{
			m_sbar_port=line_port;
			UpdateData(FALSE);
			port_message_index++;
		}
	}
	else
		port_message_index=0;
	if(!m_ip_con)
	{
		if(ip_message_index<5)
		{
			m_sbar_ip=line_ip;
			UpdateData(FALSE);
			ip_message_index++;
		}
	}
	else
		ip_message_index=0;
	CDialog::OnTimer(nIDEvent);
}

void CHarmonizerDlg::OnBtnExit() 
{
	// TODO: Add your control notification handler code here
	if(MessageBox( "Are you sure you want to exit?",SYSTEM, MB_ICONQUESTION | MB_YESNO) == IDYES)
	{
#ifdef DISK2DISK_FILE_TRANSFER
		XtvDiskOnPCFix("a:\\");
#endif /* DISK2DISK_FILE_TRANSFER */
		CDialog::OnOK();
	}
}


void CHarmonizerDlg::OnHelpAbout() 
{
	// TODO: Add your command handler code here
	splashingDlg.DoModal();

}
	

void CHarmonizerDlg::ChangeFileTransferType(FILE_TRANSFER_PIPE p_file_transfer_pipe)
	{
    void* Param = NULL;
    FILE_SYSTEM_TYPE FS_Type = FT_NONE;
	char sNum[5];


    switch (p_file_transfer_pipe)
		{
        case FILE_TRANSFER_OVER_IP:
        
       	    sprintf(m_ipStr,"%d.%d.%d.%d",m_gIPAddress.IP_1,m_gIPAddress.IP_2,m_gIPAddress.IP_3,m_gIPAddress.IP_4);

    	    if(SetIPAddress(m_gIPAddress))
	    {
                // Set Registry
			    CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_IP, m_ipStr, TRUE);
			    m_ip_con=1;
			    m_dlgFileTransfer.IsIPConnected=1;
			    m_sbar_ip="  Connected through ";
	    }
	    else
            {
			    m_ip_con=0;
			    LPRECT lpRect=new RECT;
			    GetClientRect(lpRect);
			    InvalidateRect(lpRect);
			    delete lpRect;
			    m_dlgFileTransfer.IsIPConnected=0;
			    m_sbar_ip=" Unable to set IP ";
            }/*ILYA wiped it out for ever and ever amen*/
	    m_sbar_ip=m_ipStr;
	    UpdateData(FALSE);

            // Set parameters
            FS_Type = FT_OVER_IP_XTVFS;
            Param = NULL;
            break;



        case FILE_TRANSFER_OVER_HI_SPEED:
            // Set Registry
            CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_PIPE,"FILE_TRANSFER_OVER_HI_SPEED",TRUE);
        
            // Set Status Bar text
	    m_sbar_ip="  File transferring over high speed connection";
	    UpdateData(FALSE);

            // Set parameters
            FS_Type = FT_OVER_HI_SPEED_XTVFS;
            Param = NULL;
            break;

        case FILE_TRANSFER_OVER_COM:
            // Set Registry
	    itoa(getComPortSendDelay(),sNum,10);
            CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_COM_PORT_DELAY,sNum,TRUE);
            CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_PIPE,"FILE_TRANSFER_OVER_COM",TRUE);

            // Set Status Bar text
            m_sbar_ip="  File transferring over com port";
            UpdateData(FALSE);

            // Set parameters
            FS_Type = FT_OVER_COM_XTVFS;
            Param = (void*)getComPortSendDelay();
            break;

        case FILE_TRANSFER_DISK2DISK:
            // Set Registry
            itoa(getTargetDriveNum(),sNum,10);
            CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_DRIVE_NUM,sNum,TRUE);
            CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_PIPE,"FILE_TRANSFER_DISK2DISK",TRUE);


            // Set Status Bar text
            m_sbar_ip="  File transferring disk to disk";
            UpdateData(FALSE);

            // Set parameters
            FS_Type = FT_LOCAL_XTVFS;
            Param = (void*)getTargetDriveNum();

            break;

        default:
            FS_Type = FT_NONE;
            Param = NULL;

}

    // Keep old setting 
    setFileTransferPipe(p_file_transfer_pipe);
    
    // New setting
    m_dlgFileTransfer.ChangeHFSExplorerType_target(FS_Type,Param);
}

