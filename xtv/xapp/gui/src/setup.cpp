// status.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "setup.h"
#include "log.h"

extern "C" {}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSetup dialog
const ULONG CSetup::Notifications[12] = 
{
	F_XCLIENT_MSG_GROUP_NONE,
	F_XCLIENT_MSG_GROUP_CATALOG_ADD,
	F_XCLIENT_MSG_GROUP_CATALOG_DELETE,
	F_XCLIENT_MSG_GROUP_CATALOG_UPDATE,
	F_XCLIENT_MSG_GROUP_CATALOG_RECORD,
	F_XCLIENT_MSG_GROUP_CATALOG_REMINDER,
	F_XCLIENT_MSG_GROUP_PVR_RECORD,
	F_XCLIENT_MSG_GROUP_PVR_PLAY,
	F_XCLIENT_MSG_GROUP_PVR_TUNE,
	F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED,
	F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED,
};

/*===========================================================================*/
CSetup::CSetup()
 : CPropertyPage(CSetup::IDD)
{
	//{{AFX_DATA_INIT(CSetup)
	m_ClosedCaption = FALSE;
	m_DefAverageBitrate = 0;
	m_DeletionMode = FALSE;
	m_DiskSizeLimit = 0;
	m_FavoriteAudioLanguage = _T("");
	m_FavoriteSubtitlesLanguage = _T("");
	m_GracePeriod = 0;
	m_NumOfLNBs = 0;
	m_NumOfTuners = 0;
	m_RedundantSubtitle = FALSE;
	m_ReviewBufferDuration = 0;
	m_TimeForReminder = 0;
	m_AllowedLatency = 0;
	m_Tuner1Freq = 0;
	m_Tuner2Freq = 0;
	m_Message = _T("");
	m_AppNotifications = -1;
	m_EndRecordGuardTime = 0;
	m_StartGuardTime = 0;
	//}}AFX_DATA_INIT
	m_bChanged = false ;
	m_pAudioLang = new XDATA ;
	m_pAudioLang->data = new UCHAR[LANG_LENGTH+1] ;
	m_pAudioLang->length = LANG_LENGTH ;
	m_pSubTitleLang = new XDATA ;
	m_pSubTitleLang->data = new UCHAR[LANG_LENGTH+1] ;
	m_pSubTitleLang->length = LANG_LENGTH ;
	
	m_prev_LedModeCombo = -1 ;
	m_prev_DelModeCombo = -1 ;
	m_prev_ClosedCaption = m_ClosedCaption ;
	m_prev_DefAverageBitrate = m_DefAverageBitrate ;
	m_prev_DeletionMode = m_DeletionMode ;
	m_prev_DiskSizeLimit = m_DiskSizeLimit ;
	m_prev_EndRecordGuardTime = m_EndRecordGuardTime ;
	m_prev_FavoriteAudioLanguage =  _T("") ;
	m_prev_FavoriteSubtitlesLanguage =  _T("") ;
	m_prev_GracePeriod = m_GracePeriod ;
	m_prev_NumOfLNBs = m_NumOfLNBs ;
	m_prev_NumOfTuners = m_NumOfTuners ;
	m_prev_RedundantSubtitle = m_RedundantSubtitle ;
	m_prev_ReviewBufferDuration = m_ReviewBufferDuration ;
	m_prev_StartGuardTime = m_StartGuardTime ;
	m_prev_TimeForReminder = m_TimeForReminder ;
	m_prev_AllowedLatency = m_AllowedLatency ;
	m_prev_Tuner1Freq = m_Tuner1Freq ;
	m_prev_Tuner2Freq = m_Tuner2Freq ;
	m_prev_AppNotifications = m_AppNotifications ;
}

/*===========================================================================*/
CSetup::~CSetup()
{
	delete m_pAudioLang->data;
	delete m_pAudioLang;
	delete m_pSubTitleLang->data;
	delete m_pSubTitleLang;
}

/*===========================================================================*/
void CSetup::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSetup)
	DDX_Control(pDX, IDC_DISCARD, m_Discard);
	DDX_Control(pDX, IDC_SAVE, m_SaveButton);
	DDX_Control(pDX, IDC_LEDMODECOMBO, m_LedModeCombo);
	DDX_Control(pDX, IDC_DELMODECOMBO, m_DelModeCombo);
	DDX_Check(pDX, IDC_CLOSEDCAPTION, m_ClosedCaption);
	DDX_Text(pDX, IDC_DEFAVERAGEBITRATE, m_DefAverageBitrate);
	DDX_Text(pDX, IDC_DISKSIZELIMIT, m_DiskSizeLimit);
	DDX_Text(pDX, IDC_FAVAULANG, m_FavoriteAudioLanguage);
	DDV_MaxChars(pDX, m_FavoriteAudioLanguage, 5);
	DDX_Text(pDX, IDC_FAVSUBLANG, m_FavoriteSubtitlesLanguage);
	DDV_MaxChars(pDX, m_FavoriteSubtitlesLanguage, 5);
	DDX_Text(pDX, IDC_GRACEPERIOD, m_GracePeriod);
	DDX_Text(pDX, IDC_NUMBEROFLNBS, m_NumOfLNBs);
	DDX_Text(pDX, IDC_NUMOFTUNERS, m_NumOfTuners);
	DDV_MinMaxUInt(pDX, m_NumOfTuners, 0, 10);
	DDX_Check(pDX, IDC_REDUNDANTSUBTITLE, m_RedundantSubtitle);
	DDX_Text(pDX, IDC_REVBUFFERDUR, m_ReviewBufferDuration);
	DDX_Text(pDX, IDC_TIMEBEFOREREMINDER, m_TimeForReminder);
	DDX_Text(pDX, IDC_ALLOWEDLATENCY, m_AllowedLatency);
	DDX_Text(pDX, IDC_TUNER1FREQ, m_Tuner1Freq);
	DDX_Text(pDX, IDC_TUNER2FREQ, m_Tuner2Freq);
	DDX_Text(pDX, IDC_MESSAGE, m_Message);
	DDX_CBIndex(pDX, IDC_APPNOTIFICATIONS, m_AppNotifications);
	DDX_Text(pDX, IDC_ENDRECORDGUARDTIME, m_EndRecordGuardTime);
	DDX_Text(pDX, IDC_STARTRECGUARDTIME, m_StartGuardTime);
	//}}AFX_DATA_MAP
}

/*===========================================================================*/
BEGIN_MESSAGE_MAP(CSetup, CDialog)
	//{{AFX_MSG_MAP(CSetup)
	ON_BN_CLICKED(IDC_DISCARD, OnDiscard)
	ON_BN_CLICKED(IDC_SAVE, OnSave)
	ON_EN_CHANGE(IDC_ALLOWEDLATENCY, OnChangeAllowedlatency)
	ON_BN_CLICKED(IDC_CLOSEDCAPTION, OnClosedcaption)
	ON_EN_CHANGE(IDC_DEFAVERAGEBITRATE, OnChangeDefaveragebitrate)
	ON_EN_CHANGE(IDC_DISKSIZELIMIT, OnChangeDisksizelimit)
	ON_EN_CHANGE(IDC_ENDRECORDGUARDTIME, OnChangeEndrecordguardtime)
	ON_EN_CHANGE(IDC_FAVAULANG, OnChangeFavaulang)
	ON_EN_CHANGE(IDC_FAVSUBLANG, OnChangeFavsublang)
	ON_EN_CHANGE(IDC_GRACEPERIOD, OnChangeGraceperiod)
	ON_EN_CHANGE(IDC_NUMBEROFLNBS, OnChangeNumberoflnbs)
	ON_EN_CHANGE(IDC_NUMOFTUNERS, OnChangeNumoftuners)
	ON_BN_CLICKED(IDC_REDUNDANTSUBTITLE, OnRedundantsubtitle)
	ON_EN_CHANGE(IDC_REVBUFFERDUR, OnChangeRevbufferdur)
	ON_EN_CHANGE(IDC_STARTRECGUARDTIME, OnChangeStartrecguardtime)
	ON_EN_CHANGE(IDC_TIMEBEFOREREMINDER, OnChangeTimebeforereminder)
	ON_EN_CHANGE(IDC_TUNER1FREQ, OnChangeTuner1freq)
	ON_EN_CHANGE(IDC_TUNER2FREQ, OnChangeTuner2freq)
	ON_CBN_EDITCHANGE(IDC_LEDMODECOMBO, OnEditchangeLedmodecombo)
	ON_CBN_EDITCHANGE(IDC_DELMODECOMBO, OnEditchangeDelmodecombo)
	ON_WM_SHOWWINDOW()
	ON_CBN_SELCHANGE(IDC_APPNOTIFICATIONS, OnSelchangeAppnotifications)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSetup message handlers


/*---------------------------------------------------------------------------*/
void CSetup::OnDiscard() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns: 
\*---------------------------------------------------------------------------*/
{	
	m_Message = "Wait while updating fields";
	UpdateData(FALSE);
	InitFields();
	m_Message = "";
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnSave()
/*!<
  \Description: Saves the setup values that have been changed by the user
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData();
	SaveFields();
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeAllowedlatency() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData();
	m_bChanged = true;
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnClosedcaption()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData();
	m_bChanged = true;
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeDefaveragebitrate() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData();
	m_bChanged = true;
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeDisksizelimit() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData(); 
	m_bChanged = true;
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeEndrecordguardtime() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeFavaulang () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData (FALSE) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeFavsublang () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeGraceperiod () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ;
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeNumberoflnbs () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{		
	UpdateData () ;  
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeNumoftuners () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData(); 
	m_bChanged = true;
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CSetup::OnRedundantsubtitle () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeRevbufferdur ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/ 
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeStartrecguardtime () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeTimebeforereminder () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeTuner1freq () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnChangeTuner2freq () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData () ; 
	m_bChanged = true ;	
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::InitFields ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS				status ;
	XLED_MODE			led_mode ;
	XDEL_MODE			del_mode ;
	XBOOL				x_bool ;
				
	UpdateData () ;
	m_Message = "" ;

	status = XSTATUS_OK ; 

	status |= XAPP_SETUP_GetAllowedLatency ( (XDURATION*) &m_AllowedLatency ) ;
   		
	m_AllowedLatency = m_AllowedLatency / 1000 ;
	m_AllowedLatency = m_prev_AllowedLatency ;
	
	status |= XAPP_SETUP_GetClosedCaptions ( &x_bool ) ;
   		
	m_ClosedCaption = ( x_bool == XTRUE ) ? TRUE : FALSE ;
	m_prev_ClosedCaption = m_ClosedCaption ;

   	status |= XAPP_SETUP_GetDefaultAverageBitrate ( &m_DefAverageBitrate ) ;
   	
	m_prev_DefAverageBitrate = m_DefAverageBitrate ;
	
	status |= XAPP_SETUP_GetDeletionMode ( &del_mode ) ;
	
	m_prev_DelModeCombo = del_mode ;
   
   	status |= XAPP_SETUP_GetDiskSizeLimit ( (XDURATION*)&m_DiskSizeLimit ) ;
   	
	m_prev_DiskSizeLimit = m_DiskSizeLimit ;

   	status |= XAPP_SETUP_GetEndRecordGuardTime ( (XDURATION*) &m_EndRecordGuardTime ) ;
	//Change GuardTime to be presented in minutes
	m_EndRecordGuardTime = m_EndRecordGuardTime / 1000 /60;
	m_prev_EndRecordGuardTime = m_EndRecordGuardTime ;
   
	status |= XAPP_SETUP_GetFavoriteAudioLanguage ( m_pAudioLang ) ;
  	
	m_pAudioLang->data[LANG_LENGTH] = 0 ;
	m_FavoriteAudioLanguage = m_pAudioLang->data ;
	m_prev_FavoriteAudioLanguage = m_FavoriteAudioLanguage ;

	status |= XAPP_SETUP_GetFavoriteSubtitleLanguage ( m_pSubTitleLang ) ;
   	
	m_pSubTitleLang->data[LANG_LENGTH] = 0 ;
	m_FavoriteSubtitlesLanguage = m_pSubTitleLang->data ;
	m_prev_FavoriteSubtitlesLanguage = m_FavoriteSubtitlesLanguage ;
	
	status |= XAPP_SETUP_GetGracePeriod ( (XDURATION*) &m_GracePeriod ) ;
   	
	m_GracePeriod = m_GracePeriod / 1000 ;
	m_prev_GracePeriod = m_GracePeriod ;

	status |= XAPP_SETUP_GetLedMode ( &led_mode ) ;
   	
	m_prev_LedModeCombo = led_mode ;
	
	status |= XAPP_SETUP_GetNumAvailableTuners ( &m_NumOfTuners ) ;  
	
	m_prev_NumOfTuners = m_NumOfTuners ;
   
	status |= XAPP_SETUP_GetReviewBufferDuration((XDURATION*)&m_ReviewBufferDuration);

	m_prev_ReviewBufferDuration = m_ReviewBufferDuration ; 
	m_ReviewBufferDuration = m_ReviewBufferDuration / 1000 / 60 ; /* seconds */ 

	status |= XAPP_SETUP_GetShowRedundantSubtitle ( &x_bool ) ;

	m_prev_ReviewBufferDuration = m_ReviewBufferDuration ;
	
	m_RedundantSubtitle = ( x_bool == XTRUE ) ? TRUE : FALSE ;

   	status |= XAPP_SETUP_GetStartRecordGuardTime((XDURATION*)&m_StartGuardTime) ;

	m_prev_StartGuardTime = m_StartGuardTime ;
	//Change GuardTime to be presented in minutes
	m_StartGuardTime = m_StartGuardTime / 1000 /60;
	m_prev_StartGuardTime = m_StartGuardTime ;
   
	status |= XAPP_SETUP_GetTimeBeforeReminder ( (XDURATION*) &m_TimeForReminder ) ;

	m_TimeForReminder = m_TimeForReminder / 1000 ; 
	m_prev_TimeForReminder = m_TimeForReminder ;
	
	m_LedModeCombo.SetCurSel ( (int)led_mode ) ;
	m_DelModeCombo.SetCurSel ( (int)del_mode ) ;
	
	m_bChanged = ( status != XSTATUS_OK ) ;
     		
	if ( m_bChanged )
	{
		AfxMessageBox ( "Load wasn't successful.", MB_OK, 0 ) ;
		m_Message = "Load wasn't successful.";
	}
	
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
BOOL CSetup::OnInitDialog ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return CPropertyPage::OnInitDialog() ;
}

/*---------------------------------------------------------------------------*/
void CSetup::SaveFields ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	int status ;
   	
	status = XSTATUS_OK ;
	
	UpdateData() ;

	m_Message = "Saving the fields" ;
	UpdateData ( FALSE ) ;
	
	XLED_MODE led_mode = (XLED_MODE) m_LedModeCombo.GetCurSel() ;
	XDEL_MODE del_mode = (XDEL_MODE) m_DelModeCombo.GetCurSel() ;

	/* save the fields only if they are changed*/
	if ( m_AllowedLatency != m_prev_AllowedLatency )
	{
		status |= XAPP_SETUP_SetAllowedLatency ( (XDURATION)m_AllowedLatency*1000 ) ;   		
		m_prev_AllowedLatency = m_AllowedLatency ;
	}

	if ( m_ClosedCaption != m_prev_ClosedCaption )
	{
		status |= XAPP_SETUP_SetClosedCaptions ( ( m_ClosedCaption == TRUE ) ? XTRUE : XFALSE ) ;   		
		m_prev_ClosedCaption = m_ClosedCaption ;
	}

	if ( m_DefAverageBitrate != m_prev_DefAverageBitrate )
	{
		status |= XAPP_SETUP_SetDefaultAverageBitrate ( m_DefAverageBitrate ) ;
   		
		m_prev_DefAverageBitrate = m_DefAverageBitrate ;
	}

	if ( del_mode != m_prev_DelModeCombo )
	{
		status |= XAPP_SETUP_SetDeletionMode ( (XDEL_MODE) del_mode ) ;
   		
		m_prev_DelModeCombo = del_mode ;
	}

	if ( m_DiskSizeLimit != m_prev_DiskSizeLimit )
	{
		status |= XAPP_SETUP_SetDiskSizeLimit ( (XDURATION) m_DiskSizeLimit * 1000 ) ;
		
		m_prev_DiskSizeLimit = m_DiskSizeLimit ;
	}
	
	if ( m_EndRecordGuardTime != m_prev_EndRecordGuardTime )
	{
		//Change GuardTime to be presented in minutes
		status |= XAPP_SETUP_SetEndRecordGuardTime ( (XDURATION) m_EndRecordGuardTime * 1000 * 60) ;
   		
		m_prev_EndRecordGuardTime = m_EndRecordGuardTime ;
	}

	if ( m_FavoriteAudioLanguage != m_prev_FavoriteAudioLanguage )
	{	
		memcpy ( (void*) m_pAudioLang->data, m_FavoriteAudioLanguage, LANG_LENGTH ) ;
		status |= XAPP_SETUP_SetFavoriteAudioLanguage ( m_pAudioLang ) ;
		
		m_prev_FavoriteAudioLanguage = m_FavoriteAudioLanguage ;
	}
	
	if ( m_FavoriteSubtitlesLanguage != m_prev_FavoriteSubtitlesLanguage )
	{
		memcpy ( (void*) m_pSubTitleLang->data, m_FavoriteSubtitlesLanguage, LANG_LENGTH ) ;
		status |= XAPP_SETUP_SetFavoriteSubtitleLanguage ( m_pSubTitleLang ) ;
	
		m_prev_FavoriteSubtitlesLanguage = m_FavoriteSubtitlesLanguage ;
	}
	
	if ( m_GracePeriod != m_prev_GracePeriod )
	{	
		status |= XAPP_SETUP_SetGracePeriod ( (XDURATION) m_GracePeriod * 1000 ) ;
		
		m_prev_GracePeriod = m_GracePeriod ;
	}
   	
	if ( led_mode != m_prev_LedModeCombo )
	{
		status |= XAPP_SETUP_SetLedMode ( led_mode ) ;
		
		m_prev_LedModeCombo = led_mode ;
	}
   
	if ( m_NumOfTuners != m_prev_NumOfTuners )
	{
		status |= XAPP_SETUP_SetNumAvailableTuners ( m_NumOfTuners ) ;
		
		m_prev_NumOfTuners = m_NumOfTuners ;
	}
	
	if ( m_ReviewBufferDuration != m_prev_ReviewBufferDuration )
	{
		status |= XAPP_SETUP_SetReviewBufferDuration ( (XDURATION) m_ReviewBufferDuration * 1000 * 60 ) ; /* seconds */
		
		m_prev_ReviewBufferDuration = m_ReviewBufferDuration ;
	}
	
	if ( m_RedundantSubtitle != m_prev_RedundantSubtitle )
	{
		status |= XAPP_SETUP_SetShowRedundantSubtitle ( (m_RedundantSubtitle == TRUE ) ? XTRUE : XFALSE ) ;
		
		m_prev_RedundantSubtitle = m_RedundantSubtitle ;
	}

	if ( m_StartGuardTime != m_prev_StartGuardTime )
	{
		//Change GuardTime to be presented in minutes.
		status |= XAPP_SETUP_SetStartRecordGuardTime ( (XDURATION) m_StartGuardTime * 60 * 1000 ) ;
		
		m_prev_StartGuardTime = m_StartGuardTime ;
	}

	if ( m_TimeForReminder != m_prev_TimeForReminder )
	{
		status |= XAPP_SETUP_SetTimeBeforeReminder ( (XDURATION)m_TimeForReminder * 1000 ) ;
		
		m_prev_TimeForReminder = m_TimeForReminder ;
	}

	m_bChanged = ( status != XSTATUS_OK ) ;

	m_Message = "" ;
	if ( m_bChanged )
	{
		AfxMessageBox ( "Save wasn't successful.", MB_OK, 0 ) ;
	}

	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnEditchangeLedmodecombo ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnEditchangeDelmodecombo ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData () ; 
	m_bChanged = true ; 
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CSetup::OnShowWindow ( BOOL bShow, UINT nStatus ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	static BOOL loaded = FALSE ;

	CDialog::OnShowWindow ( bShow, nStatus ) ;
	if ( !(loaded) )
	{
		m_Discard.PostMessage ( BM_CLICK ) ;
		loaded = TRUE ;
	}
 //JU@NDS for updating of all fields
	InitFields();
}

/*---------------------------------------------------------------------------*/
void CSetup::OnSelchangeAppnotifications () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status = XSTATUS_OK ;
   	int dest ;
	XCLIENT_ID client_id ;

	UpdateData() ;
   
	m_bChanged = true ;
	dest = theApp.GetAppWindow()->GetDestination() ;
	client_id = theApp.GetClientId ( dest ) ;
		
//	status = XAPP_CLIENT_SetPropNumber ( client_id, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, Notifications[m_AppNotifications] ) ; /* no notifies will be sent */
 
	if (status==XSTATUS_OK)
		theApp.DoMessageBox ( "Notification filter changed.", MB_OK, 0 ) ;
	else
		theApp.DoMessageBox ( "Couldn\'t change notification filter.", MB_OK, 0 ) ;
}

