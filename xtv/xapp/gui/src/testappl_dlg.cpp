// TestApplDlg.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "event_data.h"
#include "tuning_options.h"
#include "script_config.h"
#include "rb_osd.h"
#include "RemiderDialogPopUp.h"
#include "startscriptgen.h"
#include <fstream>

extern "C" {
#include "utilities.h"
}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


XBOOL Standby = XFALSE;

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About
/**********************************************************
***********************************************************/
class CAboutDlg : public CDialog
{
public:
	CAboutDlg () ;

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA
// Implementation
protected:
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};
/**********************************************************
***********************************************************/
CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}
/**********************************************************
***********************************************************/
void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}
/**********************************************************
***********************************************************/
BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
/**********************************************************
***********************************************************/
/////////////////////////////////////////////////////////////////////////////
// CTestApplDlg dialog
/**********************************************************
***********************************************************/
CTestApplDlg::CTestApplDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CTestApplDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CTestApplDlg)
	m_TunerConf = TRUE;
	m_DiskConf = TRUE;
	m_TunerImm = TRUE;
	m_LiveChannel = _T("");
	m_LiveTuner = _T("");
	m_RecCh1 = _T("");
	m_RecCh2 = _T("");
	m_RecCh3 = _T("");
	m_RecCh4 = _T("");
	m_Dtune_Tuner = _T("");
	m_IsRb = _T("");
	m_PlayChannel = _T("");
	m_PlayEventName = _T("");
	m_LiveEventName = _T("");
	m_freeDiskSpace = _T("");
	m_maxDiskSpace = _T("");
	m_editAnsiTime = _T("");
	m_MessageState = _T(""); 
	m_GeneralMsg = _T("");
	m_ScriptName = _T(""); 
	m_ChannelSet = _T(""); 
	m_DeleteCtlg =TRUE; 
	m_StopXpush =TRUE; 
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDI_NDS_ICON);
}
/**********************************************************
***********************************************************/
XSTATUS CTestApplDlg::Init ()	
{   
   return XSTATUS_OK ;

}
/**********************************************************
***********************************************************/
void CTestApplDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CTestApplDlg)
	DDX_Control(pDX, IDC_REMIDER, m_Reminder);
	DDX_Control(pDX, IDC_SAVE, m_SavePlayRb);
	DDX_Control(pDX, IDC_RESOLVED_DUMMY, m_ResolvedDummy);
	DDX_Control(pDX, IDC_CONF_DUMMY, m_ConfDummy);
	DDX_Control(pDX, IDC_UPDATE_DUMMY, m_UpdateDummy);
	DDX_Control(pDX, IDC_STOP_DUMMY, m_StopLiveDummy);
	DDX_Control(pDX, IDC_GET_TIME, m_GetTimeButton);
	DDX_Control(pDX, IDC_BUT_UPDATE, m_RecordUpdateButton);
	DDX_Control(pDX, IDC_UPDATE_SPACE, m_SpaceUpdateButton);
	DDX_Control(pDX, IDC_UPDATE, m_LiveUpdateButton);
	DDX_Control(pDX, IDC_BUTTON_IMM, m_ImmButton);	
	DDX_Control(pDX, IDC_STANDBY, m_StandBy);
	DDX_Text(pDX, IDC_EDIT_TIME, m_Time);
	DDX_Check(pDX, IDC_TUNER_CONF, m_TunerConf);
	DDX_Check(pDX, IDC_DISK_CONF, m_DiskConf);
	DDX_Check(pDX, IDC_TUNER_IMM, m_TunerImm);
	DDX_Text(pDX, IDC_LIVE_CHANNEL, m_LiveChannel);
	DDX_Text(pDX, IDC_LIVE_TUNER, m_LiveTuner);
	DDX_Text(pDX, IDC_REC1_CH, m_RecCh1);
	DDX_Text(pDX, IDC_REC2_CH, m_RecCh2);
	DDX_Text(pDX, IDC_REC3_CH, m_RecCh3);
	DDX_Text(pDX, IDC_REC4_CH, m_RecCh4);
	DDX_Text(pDX, IDC_DTUNE, m_Dtune_Tuner);
	DDX_Text(pDX, IDC_IS_RB, m_IsRb);
	DDX_Text(pDX, IDC_PLAY_CHANNEL, m_PlayChannel);
	DDX_Text(pDX, IDC_EVENT_NAME, m_PlayEventName);
	DDX_Text(pDX, IDC_EVENT_NAME_LIVE, m_LiveEventName);
	DDX_Text(pDX, IDC_EDIT_FREE_SPACE, m_freeDiskSpace);
	DDX_Text(pDX, IDC_EDIT_MAX_SPACE, m_maxDiskSpace);
	DDX_Text(pDX, IDC_EDIT_TIME_ANSI, m_editAnsiTime);
	DDX_Text(pDX, IDC_MESSAGE3, m_MessageState);  
	DDX_Text(pDX, IDC_GENERAL_MSG, m_GeneralMsg); 
	DDX_Text(pDX, IDC_SCRIPT_NAME, m_ScriptName); 
	DDX_Text(pDX, IDC_CHANNEL_SET, m_ChannelSet); 
	DDX_Check(pDX, IDC_DELETE_CTLG, m_DeleteCtlg); 
	DDX_Check(pDX, IDC_STOP_XPUSH, m_StopXpush); 
	DDX_Control(pDX, IDC_VIEW_SCRIPT, c_ViewScript);
	//}}AFX_DATA_MAP
}
/**********************************************************
***********************************************************/
BEGIN_MESSAGE_MAP(CTestApplDlg, CDialog)
	//{{AFX_MSG_MAP(CTestApplDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_GET_TIME, OnCurrentTime)
	ON_BN_CLICKED(IDC_UPDATE, OnUpdateLiveInfo)
	ON_BN_CLICKED(IDC_UPDATE_SPACE, OnUpdateSpace)
	ON_BN_CLICKED(IDC_BUT_UPDATE, OnUpdateRecInfo)
	ON_BN_CLICKED(IDC_BUTTON_IMM, OnButtonImm)
	ON_BN_CLICKED(IDC_STOP_DUMMY, OnStopDummy)
	ON_BN_CLICKED(IDC_UPDATE_DUMMY, OnUpdateDummy)
	ON_BN_CLICKED(IDC_RESOLVED_DUMMY, OnResolvedDummy)
	ON_BN_CLICKED(IDC_CONF_DUMMY, OnConfDummy)
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_UPDATE_PLAYBACK, OnUpdatePlayback)
	ON_BN_CLICKED(IDC_SAVE, OnSaveRbFromPlayback)
	ON_BN_CLICKED(IDC_SKY, OnSky)
	ON_BN_CLICKED(IDC_STANDBY, OnStandby)
	ON_BN_CLICKED(IDC_REMIDER, OnRemiderStart)
	ON_BN_CLICKED(IDC_BUTTON1, OnStopScript)
	ON_BN_CLICKED(IDC_START_SCRIPT, OnStartScript)
	ON_EN_CHANGE(IDC_SCRIPT_NAME, OnChangeScriptName)
	ON_EN_CHANGE(IDC_CHANNEL_SET, OnChangeChannelSet)
	ON_BN_CLICKED(IDC_DELETE_CTLG, OnDeleteCtlg)
	ON_BN_CLICKED(IDC_STOP_SCRIPT, OnStopScript)
	ON_BN_CLICKED(IDC_VIEW_SCRIPT, OnViewScript)
	ON_BN_CLICKED(IDC_STOP_XPUSH, OnStopXpush)
	ON_BN_CLICKED(IDC_USERMANUAL, OnUserManual)

	///Guy - add new message 
	ON_MESSAGE(LB_ADDSTRING2, OnAddString)	

	//AG@NDS: send message to update data in testApplDlg
	ON_MESSAGE(LB_UPDATEDATA, OnClearState)
	//IF@NDS: get debug from ip
	ON_BN_CLICKED(IDC_DEBUG_GET, GetXDebugLog)
	ON_BN_CLICKED(IDC_DEBUG_GET2, DeleteXDebugLog)

	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
/**********************************************************
***********************************************************/
/////////////////////////////////////////////////////////////////////////////
// CTestApplDlg message handlers
/**********************************************************
***********************************************************/
BOOL CTestApplDlg::OnInitDialog ()
{
	CDialog::OnInitDialog () ;
	
	CString version ;
	//script_config script ;

	/* Set the icon for this dialog.  The framework does this automatically when the application's main window is not a dialog */
	SetIcon ( m_hIcon, TRUE ) ;			/* Set big icon */
	SetIcon ( m_hIcon, FALSE ) ;		/* Set small icon */
	
	/* Add the property pages */
	theApp.SetSchedPage ( &m_SchedulePage ) ;
    theApp.SetPVRFunctions ( &m_PVRFunction ) ;

	m_EPGSheet.AddPage ( &m_SchedulePage ) ;
	m_EPGSheet.AddPage ( &m_PVRFunction ) ;
	m_EPGSheet.AddPage ( &m_CatalogDisplayPage ) ;
//JU@NDS for XTV6 : we have to change page with API 37 due to changes that were done in API 37
	//	m_EPGSheet.AddPage (&m_X37Page ) ; 
#if !defined (PROJECT_WITHOUT_XPUSH)
    m_EPGSheet.AddPage(&m_XPushPage ) ;
#endif
	m_EPGSheet.AddPage(&m_XSetupPage ) ;
  
	//theLog = &m_LogPage ;
	//notify = &m_NotifyPage ;   
    //m_EPGSheet.AddPage ( &m_LogPage ) ;
    //m_EPGSheet.AddPage ( &m_NotifyPage ) ;
	m_EPGSheet.AddPage ( &m_ScriptPage ) ;
    m_EPGSheet.Create ( this, WS_CHILD|WS_VISIBLE, 0 ) ;
    m_EPGSheet.ModifyStyleEx ( 0, WS_EX_CONTROLPARENT ) ;
    m_EPGSheet.ModifyStyle (0, WS_TABSTOP  ) ;

   /* Resize the property sheet to fit */
   CTabCtrl *tc = m_EPGSheet.GetTabControl () ;
   RECT rect ;
   this->GetWindowRect ( &rect ) ;
   this->ClientToScreen ( &rect ) ;
   m_EPGSheet.SetWindowPos ( &wndTop, rect.left, rect.top, rect.right-240/*130*/, rect.bottom-85, SWP_NOZORDER | SWP_NOACTIVATE ) ;
   tc->SetWindowPos ( &wndBottom, rect.left, rect.top-15, rect.right-250/*160*/, rect.bottom-100, SWP_NOZORDER | SWP_NOACTIVATE ) ;
   
   version.Format ( "XAPP Plus - XTV Test Application - %s  [STB-%s] - [UDP log- %d]", XAPP_VERSION, stb_name, xapp_log_port ) ;

   this->SetWindowText ( version ) ;

   m_SavePlayRb.EnableWindow ( FALSE ) ;

   m_IsRb = "N/A" ;
   m_PlayChannel = "N/A" ;
   m_PlayEventName	= "N/A" ;
   m_LiveEventName	= "N/A" ;

   m_ScriptName	= "my_script" ;
   m_ChannelSet	= "0" ;

   OnCurrentTime () ;
   is37File = false ;
 
   m_LiveTuner = "N/A" ;
   m_LiveChannel = "N/A" ;

#if defined (XTVSER_CONFIG_PROJECT_MOR)
   /*JU@NDS workaround */
 //  DefaultStartLive(66);
#endif
   OnUpdateLiveInfo () ;
   OnUpdateRecInfo () ;
   OnUpdateSpace();

   isScriptOn = false ;

   c_ViewScript.EnableWindow (FALSE);

   UpdateData ( FALSE ) ;
 	
   return TRUE ;  // return TRUE  unless you set the focus to a control
}

/**********************************************************
***********************************************************/
void CTestApplDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal() ;
	}
	else
	{
		CDialog::OnSysCommand ( nID, lParam ) ;
	}
}

/**********************************************************
***********************************************************/
// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.
/**********************************************************
***********************************************************/
void CTestApplDlg::OnPaint () 
{
	if ( IsIconic() )
	{
		CPaintDC dc ( this ) ; // device context for painting

		SendMessage ( WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0 ) ;

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics ( SM_CXICON ) ;
		int cyIcon = GetSystemMetrics ( SM_CYICON ) ;
		CRect rect;
		GetClientRect ( &rect ) ;
		int x = ( rect.Width() - cxIcon + 1 ) / 2 ;
		int y = ( rect.Height() - cyIcon + 1 ) / 2 ;

		/* Draw the icon */
		dc.DrawIcon ( x, y, m_hIcon ) ;
	}
	else
	{
		CDialog::OnPaint () ;
	}
}
/**********************************************************
***********************************************************/
// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.

/*---------------------------------------------------------------------------*/
HCURSOR CTestApplDlg::OnQueryDragIcon ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return (HCURSOR) m_hIcon ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnReconnect ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	theApp.Reconnect () ;
	
}

/*---------------------------------------------------------------------------*/
CPVRFunctions * CTestApplDlg::GetPVRFunctions ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return &m_PVRFunction ;
}

/*---------------------------------------------------------------------------*/
int CTestApplDlg::GetDestination ( void )
/*!<
  \Description: Returns the destination that the xapp is currently on 
				(according to the radio button)
  \Parameters: 			   
	  \- None
  \Returns: destination
\*---------------------------------------------------------------------------*/
{
   return 0 ;
}

/*---------------------------------------------------------------------------*/
BOOL CTestApplDlg::GetCheckTunerConflicts ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	return m_TunerConf ;
}

/*---------------------------------------------------------------------------*/
BOOL CTestApplDlg::GetCheckDiskConflicts ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	return m_DiskConf ;
}

/*---------------------------------------------------------------------------*/
BOOL CTestApplDlg::GetCheckTunerImm ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	return m_TunerImm ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnCurrentTime () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	MWARE_TIME time ;
	struct tm ansi_time;
	char local_time[10];

	status = MWARE_GetCurrentTime ( &time ) ;
	m_Time = time.time ;

	status = MWARE_ConvertMwTimeToAnsiTimeLocal(&time,&ansi_time);
	strftime(local_time, 10, "%X", &ansi_time);//display hh:mm:ss
	m_editAnsiTime = local_time;

	UpdateData ( FALSE ) ;
}


/*---------------------------------------------------------------------------*/
bool CTestApplDlg::is37FileExists ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return is37File ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::set37FileExists ( bool exists )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	is37File = exists ;
}

/*---------------------------------------------------------------------------*/
bool CTestApplDlg::isPropsFileExists ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return isPropsFile ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::setPropsFileExists ( bool exists )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	isPropsFile = exists ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::SetLiveTuner ( XULONG tuner_num )
/*!<
  \Description: Sets the live tuner field 
  \Parameters: 			   
	  \- tunerNum - the tuner num to set
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	char outStr[1] ;

	UpdateData () ;
	m_LiveTuner = itoa ( tuner_num, outStr, 10 ) ;   
	
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::SetLiveChannel ( XULONG channel_num )
/*!<
  \Description: Sets the live tuner field 
  \Parameters: 			   
	  \- channelNum - the channel num to set
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	char outStr[1] ;
	
	UpdateData() ;

	m_LiveChannel = itoa ( channel_num, outStr, 10 ) ;
	
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnUpdateLiveInfo () 
/*!<
  \Description: Updates the live information
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XULONG  tuner_num ;
	XUSHORT channel_key ;
	XSTATUS status ;
	char	out_str[6] ;

	UpdateData () ;

	status = XAPP_LIVE_GetTuner ( &tuner_num ) ;

	if ( status != XSTATUS_OK )
	{
		m_LiveTuner = "N/A" ;
	}

	else  /* tuner available */
	{
		out_str[0] = 'T' ;
		m_LiveTuner = itoa ( tuner_num, &out_str[1], 10 ) ;
		m_LiveTuner = out_str ;
	}

	status = XAPP_LIVE_GetChannel ( &channel_key ) ;

	if ( status != XSTATUS_OK )
	{
		m_LiveChannel = "N/A" ;
	}
	else
	{
		m_LiveChannel = itoa ( channel_key, out_str, 10) ;
	}
	
	UpdateData ( FALSE ) ;
}


/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnUpdateSpace () 
/*!<
  \Description: Updates the disk space information
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/

{	
	XSTATUS		status ;
	XDURATION	duration_network,duration_user ;
	char  network[10],user[10];

	
	status = XAPP_XQUOTA_GetFreeSizeInSeconds (XQUOTA_ID_USER,&duration_user);

	status = XAPP_XQUOTA_GetFreeSizeInSeconds (XQUOTA_ID_NETWORK,&duration_network);
	
	m_freeDiskSpace.Format(_T("U:%s  N:%s"), itoa((duration_user/60),user,10) ,itoa ((duration_network/60),network,10));

	status = XAPP_XQUOTA_GetMaxSizeInSeconds (XQUOTA_ID_USER,&duration_user);

	status = XAPP_XQUOTA_GetMaxSizeInSeconds (XQUOTA_ID_NETWORK,&duration_network);

	m_maxDiskSpace.Format(_T("U:%s  N:%s"), itoa((duration_user/60),user,10) ,itoa ((duration_network/60),network,10));

	UpdateData ( FALSE ) ;
}


/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnUpdateRecInfo () 
/*!<
  \Description: Updates the disk space information
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS			status ;	
	XPVR_XCON_INFO	xcon_info ;	
    XCONNECTION		active_xconn ;
    XCONNECTION		pending_xconn ; 	
	CString			str ;
	XULONG			dtune_tuner = 0;
	int				conn_id , i ;	

	UpdateData () ;

	m_RecCh1	= "N/A" ;
	m_RecCh2	= "N/A" ;
	m_RecCh3	= "N/A" ;
	m_RecCh4	= "N/A" ;
	m_Dtune_Tuner	= "N/A";

	i = 0 ;
	
	while ( (conn_id = getConId (i) ) != -1 )
	{	
		i++ ;		
	
		status = XAPP_PVR_GetXconnConnId ( (XCONNID)conn_id, &active_xconn, &pending_xconn ) ;
        
		if ( active_xconn != XCONNECTION_INVALID )
		{
			status = XAPP_PVR_GetXconnInfo ( active_xconn ,&xcon_info ) ;
			
			str = findRecChannel ( xcon_info.prog_id ) ;
			switch ( xcon_info.conn_id )
			{	

			case ( E_XCONNID_T1_RECORD ) :
				{
					m_RecCh1 = str ;
				break ;
				}
			case ( E_XCONNID_T2_RECORD ) :
				{
					m_RecCh2 = str ;
				break ;
				}
			case ( E_XCONNID_T3_RECORD ) :
				{
					m_RecCh3 = str ;
				break ;
				}
				
			case ( E_XCONNID_T4_RECORD ) :
				{
					m_RecCh4 = str ;
				break ;
				}

/*				str = findRecChannel ( xcon_info.prog_id ) ;
				if ( m_RecTuner1 == "N/A" )
				{
					m_RecCh1 = str ;
					m_RecTuner1 = "T3" ;
				}
				else 
				{
					m_RecCh2 = str ;
					m_RecTuner2 = "T3" ;
				}
				break ;				

			case (E_XCONNID_T4_RECORD ) :	
				
				str = findRecChannel ( xcon_info.prog_id ) ;
				if ( m_RecTuner1 == "N/A" )
				{
					m_RecCh1 = str ;
					m_RecTuner1 = "T4" ;
				}
				else 
				{
					m_RecCh2 = str ;
					m_RecTuner2 = "T4" ; 
				}
				break ;
*/					
			default :			
				break ;	
			}					
		}
	}
#if defined (XAPP_USE_DTUNE)
	XAPP_Dtune_GetTuner (&dtune_tuner);
	switch ( dtune_tuner )
			{	

			case 1:
				{
					m_Dtune_Tuner = "T1" ;
				break ;
				}
			case 2:
				{
					m_Dtune_Tuner = "T2" ;
				break ;
				}
			case 3:
				{
					m_Dtune_Tuner = "T3" ;
				break ;
				}
			case 4:
				{
					m_Dtune_Tuner = "T4" ;
				break ;
				}
			default:
				{
					m_Dtune_Tuner = "Snatch" ;
				}
	}
			
#endif

	UpdateData ( FALSE ) ;
}

	
/*---------------------------------------------------------------------------*/
int CTestApplDlg::getConId ( int index )
/*!<
  \Description: Gets the xconn id from xtvtypes according to the index
  \Parameters: 			 
	  \- index
  \Returns: the XCONNID of the specified index
\*---------------------------------------------------------------------------*/
{
	switch (index)
	{
	case 0:
		return E_XCONNID_T1_LIVE1;
	case 1:
		return E_XCONNID_T2_LIVE1;  
    case 2:
		return E_XCONNID_T1_RECORD;
    case 3:
		return E_XCONNID_T2_RECORD;		
	case 4:
    	return E_XCONNID_PLAY1;
	case 5:    
		return E_XCONNID_T3_LIVE1;
	case 6:    
		return E_XCONNID_T4_LIVE1;
	case 7:    
		return E_XCONNID_T1_LIVE2;
	case 8:    
		return E_XCONNID_T2_LIVE2;
	case 9:    
		return E_XCONNID_T3_LIVE2;
	case 10:    
		return E_XCONNID_T4_LIVE2;
	case 11:    
		return E_XCONNID_T3_RECORD;
	case 12:    
		return E_XCONNID_T4_RECORD;
	case 13:    
		return E_XCONNID_PLAY2;
	case 14:
		return -1;
	default:
		return E_XCONNID_UNDEF;
	}
}

	
/*---------------------------------------------------------------------------*/
CString CTestApplDlg::findRecChannel ( XPROGRAM_ID prog_id )
/*!<
  \Description: Finds the channel that the current program id is on
  \Parameters: 			 
	  \- prog_id 
  \Returns: The string representation of the channel key
\*---------------------------------------------------------------------------*/
{	
	XSTATUS		status ;
	XPROGHANDLE prog_handle ;
	XUCHAR		data_buffer [MW_MAX_EVENT_NAME] ;
	XDATA       data ;   
	CString		c_str ;
	char		str [MW_MAX_EVENT_NAME] ;
	
	data.length = MW_MAX_EVENT_NAME ;
	data.data = data_buffer ;

	status = XAPP_CTLG_FindById ( prog_id, &prog_handle ) ;

	status = XAPP_CTLG_GetPropData ( prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, &data ) ;


	if ( status != XSTATUS_OK )
		return "" ;

	/* data.data[4] is the channel key */
	c_str.Format("%s ",data.data ) ;

	return c_str;	      
}



/*---------------------------------------------------------------------------*/
void CTestApplDlg::SetDiskSpace(XULONG max_size,XULONG free_size) 
/*!<
  \Description: Updates the disk space information
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	char buffer[10];

	m_freeDiskSpace = itoa(free_size,buffer,10) ;
	m_maxDiskSpace = itoa(max_size,buffer,10);
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
LPARAM CTestApplDlg::OnFoundConf ( WPARAM wParam, LPARAM lParam )
/*!<
  \Description: Updates the disk space information
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return 1 ;
}


/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnButtonImm () 
/*!<
  \Description: Get here after getting notification of conflict opened
				Currently valid only for RCM projects (PVOD, DD)
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnStopDummy () 
/*!<
  \Description: Connected to a dummy button on the TestApplDlg
				Called after getting notification of END_LIVE, to stop the current live.
				After the live is stopped, disply a dialog to the user to choose what new live to tune to.
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	tuning_options * options ;
	XBOOL is_rb_pb_on=XFALSE;

	//theApp.GetAppWindow()->GetPVRFunctions()->StopLiveViewing () ;

	//status = XAPP_LIVE_Stop () ;

	//AG@NDS: if there was tuner immidiate conflict with playback of RB and the user chose
	//to cancel the live, we still keep the playback, but stop recording. no need to snatch.
	
	status = XAPP_RB_IsPlayBackActive (&is_rb_pb_on);
	if (!is_rb_pb_on)
	{
		status = XAPP_LIVE_Stop () ;
	options = new tuning_options( ) ;
	options->DoModal () ;
}
	else
	{
		status = XAPP_RB_StopReviewBuffer () ;
		status = XAPP_PVR_StopLiveOnDestination ();
	}
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnUpdateDummy () 
/*!<
  \Description: Connected to the update dummy button on the TestApplDlg
				Called after getting notification of RCM_UPDATE
				Informs the user that there was an update
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	AfxMessageBox ( "There was an UPDATE", MB_OK ) ;	
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnResolvedDummy () 
/*!<
  \Description: Connected to the resolved dummy button on the TestApplDlg
				Called after getting notification of RCM_RESOLVED
				Informs the user that the conflict was resolved
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	AfxMessageBox ( "The conflict was RESOLVED", MB_OK ) ;	
}


/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnConfDummy ( void ) 
/*!<
  \Description: Connected to the conf dummy button on the TestApplDlg
				Called after getting notification of RCM_OPENED
				Opens a conflict dialog to let the user handle the conflict
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	bool do_commit ; 

	theApp.GetCatalogPage()->OpenConflictDialog ( &do_commit ) ; 
}


/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnTimer (UINT nIDEvent) 
/*!<
  \Description: Connected to the conf dummy button on the TestApplDlg
				Called after getting notification of RCM_OPENED
				Opens a conflict dialog to let the user handle the conflict
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CDialog::OnTimer(nIDEvent ) ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::SetScriptOn ( bool is_on )  
/*!<
  \Description: 
  \Parameters: 			 
	  \- is_on
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	isScriptOn = is_on ;
}
   
/*---------------------------------------------------------------------------*/
void CTestApplDlg::GetScriptOn ( bool * is_on )  
/*!<
  \Description: 
  \Parameters: 			 
	  \- is_on
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	*is_on = isScriptOn ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnUpdatePlayback ( void ) 
/*!<
  \Description: 
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS			status ;	
	CString			str ;
	int				conn_id ;
	XPROGRAM_ID		prog_id ;
	XPROGHANDLE		prog_handle ;
	XDATA			data_val ;
    XBOOL           bool_val ;
    XUCHAR          string_val ;
	XULONG          number_val ;
	XBOOL			is_rb ;
	XUCHAR			event_name[MAX_EVENT_NAME] ; //JU@NDS fix for bug NDSqc00137683 
	XULONG			ch_key ;
	char			outStr[6] ;
	MWARE_TIME      current_time ;
	MWARE_SERVICE_REF service_ref ;
	MWARE_EVENT_INFO  event_info ;

	UpdateData () ;

	m_IsRb = "N/A" ;
	m_PlayChannel = "N/A" ;
	m_PlayEventName	= "N/A" ;
	m_LiveEventName	= "N/A" ;
	ch_key = XAPP_ILLEGAL_CHANNEL;

	m_SavePlayRb.EnableWindow(FALSE);
	
	status = XAPP_GetPlaybackInfo ( &is_rb, event_name, &ch_key ) ;
	

	if ( status != X_OK )
	{
		UpdateData ( FALSE ) ;
		return ; 
	}

	//TODO: implement this (take care of ch_key)
    //sprintf(outStr,"%d",ch_key);
	//m_PlayChannel = itoa ( ch_key, outStr, 10 ) ;
    //m_PlayChannel = outStr;

	if ( is_rb == XTRUE )
	{
		m_IsRb = "Yes" ;
		m_SavePlayRb.EnableWindow(TRUE);
		
		/* get the current event on the same channel */
		
		/*status = XAPP_SCHED_GetServiceRef ( ch_key, &service_ref ) ;

		status = XAPP_SCHED_GetCurrentTime ( &current_time ) ; 

		status = XAPP_SCHED_GetEventInfo ( &service_ref,
	    								   &current_time,
										   E_MWARE_PF_PRESENT,
										   &event_info ) ; 

		m_LiveEventName = event_info.eventName ;
		*/
	}
	else 
	{
		m_IsRb = "No" ;		
	}
	
	m_PlayEventName = event_name ;
	
	/* find the current event on the same channel */
	

	
				
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CTestApplDlg::OnSaveRbFromPlayback ( void ) 
/*!<
  \Description: 
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	XCONNECTION		active_xconn ;
    XCONNECTION		pending_xconn ; 
	XPROGHANDLE		prog_handle ;
	XPVR_XCON_INFO	xcon_info ;	

	status = XAPP_PVR_GetXconnConnId ( E_XCONNID_PLAY1, &active_xconn, &pending_xconn ) ;
        
	if ( active_xconn == XCONNECTION_INVALID )
	{
		AfxMessageBox ( "No RB item in playback", MB_OK, 0 ) ;
		return ;
	}

	status = XAPP_PVR_GetXconnInfo ( active_xconn ,&xcon_info ) ;
						
	status = XAPP_CTLG_FindById ( xcon_info.prog_id, &prog_handle ) ;

	status = XAPP_RB_SaveItem (prog_handle) ;

	if ( status != X_OK )
		AfxMessageBox ( "Error: unable to save event", MB_OK, 0 ) ;
	
}
void CTestApplDlg::Sky() 
{
	bool				ignore_osd=true ;
	XCONNECTION			live_connection;
	RB_OSD				rb_osd;
	XSTATUS				status;
	XBOOL				is_one_file;
	bool				is_rb_on;
	XUSHORT				channel_key;
	XPVR_LIVE_CONFIG	live_config;
	XUCHAR				locator_type;
	XBOOL				conflict_exists;
	XRCM_TUNE_OPTIONS	tune_options;
	XUSHORT				channel;
	
	XAPP_LIVE_GetLastChannelkey( &channel_key );
	XAPP_LIVE_GetLastLiveConfig( &live_config );

	if(channel_key == XAPP_ILLEGAL_CHANNEL )
		return;


#if defined(FOXTEL_IQ2_4SR)
	status = XAPP_LIVE_Viewing_No_RB_Stop( channel_key );
#else
	status = XAPP_RB_GetReviewBufferLocatorType (&locator_type ); 
	
	if ( locator_type == XLOCATOR_TYPE_NULL )
	{
		XAPP_RCM_TunerImmediateForViewing   ( channel_key , &conflict_exists  ) ;
	
		if(conflict_exists)
		{
			status = XAPP_RCM_GetTuneOptions ( &tune_options );

		//JU@NDS CQ
		GetChannelByXlocator (&channel, tune_options.tune_options_list[0]);
		}
		
		status = XAPP_LIVE_Start ( channel_key, XAPP_LIVE_TYPE_VIEWING ) ;
	}
	else 
	{
		status = XAPP_GetLiveConnection ( &live_connection );
	
		status = XAPP_PVR_IsInReviewBufferDepth(live_connection, &is_one_file);
	
		IsReviewBufferOn(&is_rb_on);

		if(!is_one_file || !is_rb_on )
		{
			rb_osd.DoModal();
			ignore_osd =rb_osd.GetUserSelction(); 
		}
		if(ignore_osd || is_one_file && is_rb_on )
		{
			status =XAPP_RB_CatchUpToLive ();

		}
	}
#endif
}
void CTestApplDlg::IsReviewBufferOn(bool *rb_is_on)
{	
	XDURATION			duration;
	XSTATUS				status;

	status = XAPP_SETUP_GetReviewBufferDuration ( &duration ); 

	if(duration > 0 )
		*rb_is_on = true;
	else 
		*rb_is_on = false;


}

void CTestApplDlg::OnSky() 
{

	Sky() ;

}

void CTestApplDlg::OnStandby() 
{
	XUSHORT last_channel_key;
	XUSHORT channel_key;

	if (Standby){ //we need to exit from Standby
		//JU@NDS for QC 57021
	#ifdef POWER_SAVE_SUPPORT
		XAPP_DEVICEMAN_SetClientPowerNeed(XTRUE);
	#endif
		XAPP_LIVE_GetLastChannelkey(&last_channel_key);

		if (last_channel_key != XAPP_ILLEGAL_CHANNEL){
			channel_key = (XUSHORT)last_channel_key;
			XAPP_LIVE_Viewing(channel_key);
		}
		Standby = XFALSE;
		m_StandBy.SetWindowTextA("Standby");
	}else{
		XAPP_LIVE_StandBy();
	#ifdef POWER_SAVE_SUPPORT
		XAPP_DEVICEMAN_SetClientPowerNeed(XFALSE);
	#endif
		Standby = XTRUE;
		m_StandBy.SetWindowTextA("Exit Standby");
	}
}

void CTestApplDlg::OnRemiderStart() 
{
	RemiderDialogPopUp dialog;

	dialog.DoModal();

}



void CTestApplDlg::OnStopScript() 
{

       XSTATUS status ;
	   
	status = XAPP_StopScript();
	
	switch (status) {
	case X_OK:
		XAPP_Debug (X_OK, "Generation of Script stopped" ) ;
		m_MessageState = "Generation of Script stopped";
		c_ViewScript.EnableWindow (TRUE);
		UpdateData(XFALSE);
		break;
	case X_ERROR:
		XAPP_Debug (status, "Error while stop script generation!!! script generation was not stopped! " ) ;
        m_MessageState = "Error while stop script generation!!! script generation was not stopped! ";
		c_ViewScript.EnableWindow (TRUE);
		UpdateData(XFALSE);
		break;
	case XSTATUS_IN_USE ://script not started 
		XAPP_Debug (status, "No script is been generated now!!!" ) ;
        m_MessageState = "No script is been generated now!!!";
		UpdateData(XFALSE);
		break;
	default:
		break;
	}
}

void CTestApplDlg::OnStartScript() 
{

	char script_name[16];
	int channel_set;
	XSTATUS status ;
	startScriptgen dialog;

	c_ViewScript.EnableWindow (FALSE);

	m_MessageState = "Please wait...";
	UpdateData(XFALSE);
	
    strncpy_s ( script_name,sizeof (script_name), m_ScriptName, 15 ) ;
    script_name[15] = '\0';
	channel_set = atoi (m_ChannelSet);
	status = XAPP_StartScript(script_name, channel_set, XBOOL (m_DeleteCtlg), XBOOL(m_StopXpush));
	
	switch (status) {
	case X_OK:
		XAPP_Debug (X_OK, "Generation of Script [%s] Started", script_name ) ;
		m_MessageState = "Generation of script started";
		UpdateData(XFALSE);
		//AG@NDS: raise a window to display the default setup
		dialog.DoModal ();
		break;
	case X_ERROR: //error while init script.
		XAPP_StopScript(); //for closing files
		XAPP_Debug (status, "Error while start script generation!!! script generation was not started! " ) ;
        m_MessageState = "Error while start script generation!!! script generation was not started! ";
		UpdateData(XFALSE);
		break;
	case XSTATUS_IN_USE ://script started already...
		XAPP_Debug (status, "Script generation was started already!!! Stop previous script before generating a new script!" ) ;
        m_MessageState = "Script generation was started already!!! Stop previous script before generating a new script!";
		UpdateData(XFALSE);
		break;
	default:
		break;
	}
}

void CTestApplDlg::OnViewScript() 
{
	char script_name[100]="None";
	STARTUPINFO si;
    PROCESS_INFORMATION pi;
	char command [256]={0};

	XAPP_GetScriptName (script_name);

	if (strcmp (script_name, "None") == 0)
	{
		AfxMessageBox ("There is no generated script to view");
		return;
	}
	
	GetStartupInfo(&si);
		
	sprintf_s (command, sizeof (command), "C:\\WINDOWS\\system32\\notepad.exe %s", script_name);
	
	if( !CreateProcess(	NULL, 
						command, 
						NULL,           
						NULL,           
						FALSE,          
						DETACHED_PROCESS,  
						NULL,           
						NULL,            
						&si,            
						&pi ) ) 
    {
			XAPP_Debug( XSTATUS_ERROR, "CreateProcess (open last generated script) failed (error: %d)\n", GetLastError() );
			AfxMessageBox ("Failed to open last generated script");
    }

	return;
     
}

void CTestApplDlg::OnCancel() 
{
	xapp_state= CLOSING;
	
	m_GeneralMsg = "Shutting down. Please wait...";
	UpdateData(XFALSE);

	for (int i=0; i<3; i++)//to display blinking message
	{
		Sleep (500); //to enable xapp time to send closing heartbit to xprocess
		m_GeneralMsg = " ";
		UpdateData(XFALSE);
		Sleep (500);
		m_GeneralMsg = "Shutting down. Please wait...";
		UpdateData(XFALSE);
	}

	// TODO: Add extra cleanup here
	CDialog::OnCancel();
}

void CTestApplDlg::OnChangeScriptName() 
{
	// TODO: If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialog::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.
	
	// TODO: Add your control notification handler code here
	UpdateData () ;
}

void CTestApplDlg::OnChangeChannelSet() 
{
	// TODO: If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialog::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.
	
	// TODO: Add your control notification handler code here
	UpdateData () ;
}

void CTestApplDlg::OnDeleteCtlg() 
{
	// TODO: Add your control notification handler code here
		UpdateData () ;
	
}

void CTestApplDlg::OnStopXpush() 
{
	// TODO: Add your control notification handler code here
	UpdateData () ;
	
}

void CTestApplDlg::OnUserManual() 
{

	STARTUPINFO si;
    PROCESS_INFORMATION pi;
	char command [256]={0};

	GetStartupInfo(&si);
		
	sprintf_s (command, sizeof (command), "C:\\Program Files\\Microsoft Office\\OFFICE11\\WINWORD.EXE ..\\XTU570_XAPP_User_Manual.doc");

	if( !CreateProcess(	NULL, 
						command, 
						NULL,           
						NULL,           
						FALSE,          
						DETACHED_PROCESS,  
						NULL,           
						NULL,            
						&si,            
						&pi ) ) 
    {
			XAPP_Debug( XSTATUS_ERROR, "CreateProcess (open XApp User Manual) failed (error: %d)\n", GetLastError() );
			AfxMessageBox ("Failed to open XApp User Manual");
    }

	UpdateData () ;
	
}

///Guy
LRESULT CTestApplDlg::OnAddString(WPARAM wParam, LPARAM lParam)
{
	char msg[512];
	int action; 
	char xmonitor_ip [16]={0};
	SCRIPT_REQUEST script_request [NUM_OF_SCRIPTS];
	int i;
	int x=0;
	memcpy(msg, (void*)(lParam), (int)wParam );
	msg[wParam]='\0';

	CString param[10];

	ParseMsg(msg,param,10);
	/*XAPP_Debug (XSTATUS_OK, "OnAddString: msg: %s", msg);
	for (int i=0; i<6; i++)
		XAPP_Debug (XSTATUS_OK, "OnAddString: param [%d]: %s", i, param[i]);*/

	//validate that the message was addressed to our stb
	if ((strcmp (param[0], stb_ip) != 0) ||
		(atoi (param[1]) != stb_com_port))
		return 0;

	//perfrom the requested action
	action = atoi (param[2]);
	switch (action) {
		case 1:	//scripts request
			SCRIPT_RunScriptSet (atoi(param[3]), XFALSE);
			break;
		case 2:	//close xapp
			theApp.GetAppWindow ()->OnCancel ();
			break;
		case 3:	//manual GUI request
			strcpy_s (xmonitor_ip,sizeof (xmonitor_ip), param[3]);
			if (param[4]== "a")//Load Channels
			{
				theApp.GetSchedPage()->m_MAX_XTV_SERVICES = atoi(param[5]);
				theApp.GetSchedPage()->UpdateData ( FALSE ) ;
				theApp.GetSchedPage()->OnLoad();
				theApp.GetSchedPage()->SendChannelListToUDP(xmonitor_ip, "");
			}
			else if (param[4]== "b")//Load Events
			{
				theApp.GetSchedPage()->m_MAX_EVENTS_PER_XTV_SERVICE = atoi(param[6]);
				theApp.GetSchedPage()->UpdateData ( FALSE ) ;
				theApp.GetSchedPage()->m_SvlDataCombo.SetCurSel(atoi(param[5])) ;  
				theApp.GetSchedPage()->UpdateData ( FALSE ) ;
				theApp.GetSchedPage()->OnLoadEvents();
				theApp.GetSchedPage()->SendEventListToUDP(xmonitor_ip,atoi(param[5]));
			}
			else if (param[4]== "c")//Start Live
			{
				theApp.GetSchedPage()->OnTuneImmediate(atoi(param[5]))	;
				SendUDPMsg(xmonitor_ip,"c,Started Live");

			}
			else if (param[4]== "d")//Stop Live
			{
				theApp.GetPVRFunctions ()->StopLiveViewing ();
				SendUDPMsg(xmonitor_ip,"d,Stopd Live");

			}
			else if (param[4]== "e")//Start RB
			{
				theApp.GetPVRFunctions ()->StartRB ();
				SendUDPMsg(xmonitor_ip,"e,Started RB");

			}
			else if (param[4]== "f")//Stop RB
			{
				theApp.GetPVRFunctions ()->StopRB ();
				SendUDPMsg(xmonitor_ip,"f,Stopd RB");

			}
			else if (param[4]== "g")//Set Live Speed
			{
				theApp.GetPVRFunctions ()->m_SpeedEdit = atoi(param[5]);
				theApp.GetPVRFunctions ()->OnLivespeed ();
				SendUDPMsg(xmonitor_ip,"g,Set Live Speed");

			}
			/*else if (param[4]== "h")//Record
			{
				theApp.GetSchedPage ()->m_SvlDataCombo.SetCurSel (atoi (param[5]));
				theApp.GetSchedPage ()->UpdateData ( FALSE ) ;
				theApp.GetSchedPage ()->m_EventListCtrl->SetSelectionMark (atoi (param[6]));
				SendUDPMsg(xmonitor_ip,"h,Booked Event");

			}
			else if (param[4]== "i")//Remind
			{
				SendUDPMsg(xmonitor_ip,"i,Booked Remainder");

			}*/
			else if (param[4]== "j")//Back To Live
			{
				theApp.GetPVRFunctions ()->OnBacktolive ();
				SendUDPMsg(xmonitor_ip,"j,Catched up to Live");

			}
			/*else if (param[4]== "d")//Update number of channels and events
			{
				theApp.GetSchedPage()->m_MAX_EVENTS_PER_XTV_SERVICE = atoi(param[5]);
				theApp.GetSchedPage()->m_MAX_XTV_SERVICES = atoi(param[6]);
				theApp.GetSchedPage()->UpdateData ( FALSE ) ;
	
			}*/
			break;

		case 4:	//dynamic scripts request
			for (i=0; i<NUM_OF_SCRIPTS; i++)
			{
				script_request[i].script_id=0;
				script_request[i].run_num=0;
				strcpy_s (script_request[i].test_set, sizeof (script_request[i].test_set), "");
			}
			ParseScriptRequestMsg (param[3], script_request);
			theApp.GetAppWindow()->SetScriptOn ( true ) ; //Added by Anna, to disable conf screens during run script from minitor 
			SCRIPT_RunScriptRequest (script_request);
			theApp.GetAppWindow()->SetScriptOn ( false ) ; //Added by Anna
			break;
		default:
			break;
	}

	return 0;
}


LRESULT CTestApplDlg::ParseMsg(char* cMsg , CString cParams[] ,int iParam_num)
{
	int start_loc = 0;
	int cur_param = 0;
	char *tmp_param;
		
	tmp_param = (char*)malloc(strlen(cMsg)+1);
	
	for (int x = 0  ; x <= strlen(cMsg) ; x++)
	{
		if (*(cMsg+x)==','){
			//if ((x - start_loc)> 10){//AG@NDS ???
			//	free ( (void*)tmp_param ) ;
			//	return -1;
			//}
			if ( cur_param >= iParam_num ){//AG@NDS: there are more parameters than we expected
				free ( (void*)tmp_param) ;
				return -1;
			}			
			strncpy_s(tmp_param,(x - start_loc +1), &cMsg[start_loc] , (x - start_loc));
			tmp_param[x - start_loc] = '\0';
			cParams[cur_param] = tmp_param;

			start_loc = x+1;
			cur_param++;
		}
		if (x == strlen(cMsg)){
			strncpy_s(tmp_param, (x - start_loc +1),&cMsg[start_loc] , (x - start_loc));//AG@NDS: 20 because the ip is the longest parameter for now...
			tmp_param[x - start_loc] = '\0';
			cParams[cur_param] = tmp_param;
		}
	}
	free ( (void*)tmp_param ) ;
	return 0;
}

void CTestApplDlg::ParseScriptRequestMsg(CString msg, SCRIPT_REQUEST script_request[]) 
{

	int start_loc = 0;
	int cur_param = 0;
	char *tmp_param;
	int i=0;
	//char * cMsg = msg.GetBuffer ();
	char *save_testset;
	char * cMsg;
    char * path = msg.GetBuffer (); 
	FILE  * fl ;
	char ch;

//JU@NDS for bug CQ 57611 
	if ( (fopen_s (&fl, path, "r") ) != 0){
			XAPP_Debug (X_ERROR,"Failed to open %s!!!!!!",path);
			return;
	}
	XAPP_Debug (X_OK,"Open %s!",path);

    getc(fl);// for setting of fl->_cnt

	cMsg=(char*)malloc((fl->_cnt+1)*sizeof(char)+1);
    rewind(fl);
	i=0;
	while ((ch =getc(fl)) != EOF)
	{
		*(cMsg+i) = ch;  //to check size of file
		i++;
	}
   *(cMsg+i)='\0';

   //fread((char*)cMsg, i, 1, fl);
		

//	tmp_param = (char*)malloc(strlen (cMsg)+1);
//	save_testset = (char*)malloc(strlen (cMsg)+1);
	tmp_param = (char*)malloc(sizeof(char)*8); //JU@NSD We assume that MAX number of script 4 digits and MAX number of running 8 digits
	save_testset = (char*)malloc(sizeof(char)*TEST_SET_LENGTH);
     
	i=0;
	while (i<= strlen (cMsg))
	{
		if (*(cMsg+i)=='[')
		{
			i++;
			start_loc = i;
			while (*(cMsg+i)!=']')
				i++;
			continue;
		}
		if (*(cMsg+i)==']')
		{
			strncpy_s(save_testset,(i - start_loc +1), &cMsg[start_loc] , (i - start_loc));
			save_testset[i - start_loc] = '\0';

			i++;
			start_loc = i;
			continue;
		}
		if (*(cMsg+i)=='X')
		{
			strncpy_s(tmp_param,(i - start_loc +1), &cMsg[start_loc] , (i - start_loc));
			tmp_param[i - start_loc] = '\0';
			script_request[cur_param].script_id= atoi (tmp_param);

			i++;
			start_loc = i;
			continue;
		}
		if (*(cMsg+i)==';')
		{
			strncpy_s(tmp_param,(i - start_loc +1), &cMsg[start_loc] , (i - start_loc));
			tmp_param[i - start_loc] = '\0';
			script_request[cur_param].run_num = atoi (tmp_param);
			strcpy_s (script_request[cur_param].test_set, sizeof (script_request[cur_param].test_set), save_testset);

			i++;
			start_loc = i;
			cur_param++;
			continue;
		}
		i++;
	}

	free ( (void*)tmp_param ) ;
	free ( (void*)save_testset ) ;
	free ( (void*)cMsg);

  if ( fclose (fl) != 0 ){
			XAPP_Debug (X_ERROR,"Failed to close %s!!!!!!", path);
			return;
		}

  if (remove (path) != 0){
	  	XAPP_Debug (X_ERROR,"Failed to remove %s!!!!!!", path);
			return;
		}
  
  XAPP_Debug(X_OK, "XAPP is going to run:");

  for (i=0; script_request[i].script_id>0; i++){
		XAPP_Debug(X_OK, "Set test: %s, script id %d X %d times", script_request[i].test_set,script_request[i].script_id, script_request[i].run_num );
	}
}

LRESULT CTestApplDlg::OnClearState(WPARAM wParam, LPARAM lParam)
{
	m_MessageState = "";
	UpdateData (XFALSE);
	return 0;
}


#if defined (XTVSER_CONFIG_PROJECT_MOR)
void CTestApplDlg::DefaultStartLive(XUSHORT channel)
{
	XSTATUS status = XSTATUS_OK;
	/*JU@NDS workaround  to start Live on channel without events + RB
	It gives SI table and event information. Still under investigation */
	XAPP_Debug ( status, "Start Workaround:  start live with RB on channel %d  ", channel) ;
	status = MWARE_Init ();
	status = XAPP_LIVE_Viewing (channel);
	status = XAPP_RB_Start();
	status = MWARE_Close(); 
	XAPP_Delay (60000);
    XAPP_Debug ( status, "End Workaround:  start live with RB on channel %d  ", channel) ;

//To init again after getting all tables!!
	status = MWARE_Init ();
}
#endif
void CTestApplDlg::GetXDebugLog () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
//	AfxMessageBox ( "Send the log to the default host", MB_OK, 0 ) ;
	/* XAPP_Download_D2D_Files(""); */
}




void CTestApplDlg::DeleteXDebugLog()
{
//	if(AfxMessageBox ( "Are you sure you want to Delete all D2D files ?", MB_YESNO, 0) )
//	{	
/*XAPP_Delete_D2D_Files();*/
//	}
	
		
}
