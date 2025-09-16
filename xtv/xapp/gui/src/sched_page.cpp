// SchedPage.cpp : implementation file
//
//JU@NDS for MOR
#if !defined (XTVSER_CONFIG_PROJECT_MOR) && !defined (XTVSER_CONFIG_PROJECT_DIRECTV)
#include "opentvx.h"
#endif

#include "stdafx.h"
#include "testappl.h"
#include "sched_page.h"
#include "log.h"
#include "rb_info.h"
#include "manual_recording.h"
#include "conflict_dlg.h"
#include "testappl_dlg.h"

/*Yossi : i added it here i am not sure that this is the correct place*/
/*stream type definition*/


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/* if the debug logs are no longer needed, do this */
#undef XTESTAPP_DBG
#define XTESTAPP_DBG(x)

static bool InUpdate;

enum stream_filters{
    ALL = 0,
    HD , 
    NVOD ,
    PVOD 
 } ;
/////////////////////////////////////////////////////////////////////////////
// SchedPage property page

/*---------------------------------------------------------------------------*/
/*These functions will run as a background thread and update
/*the grid while the user will be doing other stuff.
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
DWORD WINAPI SchedPage::SchedulerServicesBackGroundUpdater(LPVOID lpParam)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	SchedPage *myPage = (SchedPage*)lpParam; /* lpParam should be "this" */
	myPage->m_ChannelsUpdate = TRUE;
	XTESTAPP_DBG(("Entering UpdateChannelList"));
	myPage->UpdateChannelList();
	XTESTAPP_DBG(("Done UpdateChannelList"))
	myPage->m_ChannelsUpdate = FALSE;
	return 0;
}

/*---------------------------------------------------------------------------*/
DWORD WINAPI SchedPage::SchedulerEventsBackGroundUpdater(LPVOID lpParam)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	SchedPage *myPage = (SchedPage*)lpParam; /* lpParam should be "this" */
	myPage->m_EventsUpdate = TRUE;
	myPage->UpdateListData();
	myPage->m_EventsUpdate = FALSE;
	return 0;
}

/*---------------------------------------------------------------------------*/
DWORD WINAPI SchedPage::SchedulerEventsGUIBackGroundUpdater(LPVOID lpParam)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	SchedPage *myPage = (SchedPage*)lpParam; /* lpParam should be "this" */
	if (myPage->m_MaxActualNumber==0)
	{
		return 0;
	}
	myPage->DisplayListData();
	return 0;
}

/*---------------------------------------------------------------------------*/
IMPLEMENT_DYNCREATE(SchedPage, CPropertyPage)

/*---------------------------------------------------------------------------*/
SchedPage::SchedPage() : CEventDisplayPage/*CPropertyPage*/(SchedPage::IDD)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	int t = THREAD_MAIN;
	//{{AFX_DATA_INIT(SchedPage)
	m_UseReviewBuffer = FALSE;
	m_Message = _T("");
	m_MAX_XTV_SERVICES = 30;
	m_MAX_EVENTS_PER_XTV_SERVICE = 50;
	m_Priority = 0;
	m_channel_type_combo = -1;
	//}}AFX_DATA_INIT
	m_ServiceNumber = 0;
	m_EventsUpdate = FALSE;
	m_ChannelsUpdate = FALSE;
	m_TunedTo.network_id = 0;
	m_TunedTo.transport_id = 0;
	m_TunedTo.service_id = 0;
	for (t=THREAD_MAIN;t<THREAD_LAST;t++)
		ThreadFlags[t] = FALSE;
}

/*---------------------------------------------------------------------------*/
SchedPage::~SchedPage ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	int t ;
	for ( t = THREAD_MAIN; t < THREAD_LAST; t++ )
		ThreadFlags[t] = TRUE ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::DoDataExchange(CDataExchange* pDX)
{
   CEventDisplayPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(SchedPage)
	DDX_Control(pDX, IDC_LOAD_EVENTS, m_LoadEvents);
	DDX_Control(pDX, IDC_SAVERB, m_SaveRB);
	DDX_Control(pDX, IDC_SERVICE_LIST_PROGRESS_BAR, m_ServiceListProgress);
	DDX_Control(pDX, IDC_SVL_DATA_COMBO, m_SvlDataCombo);
	DDX_Check(pDX, IDC_USERECBUFFER, m_UseReviewBuffer);
	DDX_Text(pDX, IDC_MESSAGE, m_Message);
	DDX_Text(pDX, IDC_MAXSERV, m_MAX_XTV_SERVICES);
	DDV_MinMaxUInt(pDX, m_MAX_XTV_SERVICES, 0, 500);
	DDX_Text(pDX, IDC_MAXEVENTS, m_MAX_EVENTS_PER_XTV_SERVICE);
	DDV_MinMaxUInt(pDX, m_MAX_EVENTS_PER_XTV_SERVICE, 0, 150);
	DDX_Text(pDX, IDC_PRIORITY, m_Priority);
	DDV_MinMaxLong(pDX, m_Priority, 0, 1024);
	DDX_Control(pDX, IDC_SERVICE_SCHEDULE_PROGRESS_BAR2, m_EventListProgress);
	DDX_CBIndex(pDX, IDC_CHANNEL_TYPE_COMBO, m_channel_type_combo);
	//}}AFX_DATA_MAP
}

/*---------------------------------------------------------------------------*/
BEGIN_MESSAGE_MAP(SchedPage, CPropertyPage)
	//{{AFX_MSG_MAP(SchedPage)
	ON_CBN_SELCHANGE(IDC_SVL_DATA_COMBO, OnSelchangeSvlDataCombo)
	ON_BN_CLICKED(IDC_REMIND, OnRemind)
	ON_BN_CLICKED(IDC_RECORD, OnRecord)
	ON_BN_CLICKED(IDC_TUNE, OnTune)
	ON_BN_CLICKED(IDC_LOAD, OnLoad)
	ON_BN_CLICKED(IDC_USERECBUFFER, OnUserecbuffer)
	ON_BN_CLICKED(IDC_SAVERB, OnSaverb)
	ON_BN_CLICKED(IDC_MANUAL_REC, OnManualRecord)
	ON_BN_CLICKED(IDC_LOAD_EVENTS, OnLoadEvents)
	ON_BN_CLICKED(IDC_EPG_SERVICE, OnEpgService)
	ON_BN_CLICKED(IDC_LIVE_IAPP, OnLiveIapp)
	ON_BN_CLICKED(IDC_LIVE_STANDBY, OnLiveStandby)
	ON_BN_CLICKED(IDC_LIVE_HIDDEN, OnLiveHidden)
	ON_CBN_SELCHANGE(IDC_CHANNEL_TYPE_COMBO, OnSelchangeChannelTypeCombo)
	ON_BN_CLICKED(IDC_RECORD_PVOD, OnRecordPvod)
	//}}AFX_MSG_MAP
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

	ON_BN_CLICKED(IDC_SafeRemoveHDD, &SchedPage::OnBnClickedSaferemovehdd)
	ON_BN_CLICKED(IDC_REM_HDD_MANUALLY, &SchedPage::OnBnClickedRemHddManually)
	ON_BN_CLICKED(IDC_Insert_HDD, &SchedPage::OnBnClickedInsertHdd)
#endif
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// SchedPage message handlers

/*--------------------------------------------------------------------------------------*/
void SchedPage::OnSelchangeSvlDataCombo ( void ) 
/*!<
  \Description: When selecting a service from the SVL combo, the list of events 
				is immediatelly loaded
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{  	
	OnLoadEvents () ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::DisplayTitles ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	/* delete the content if there are any */
	m_EventListCtrl->DeleteAllItems() ;

	/* now print from scratch */
	m_EventListCtrl->InsertColumn ( 0, "Id",		LVCFMT_LEFT, 60 ) ;
	m_EventListCtrl->InsertColumn ( 1, "Name",	LVCFMT_LEFT, 60 ) ;
	m_EventListCtrl->InsertColumn ( 2, "Time",	LVCFMT_LEFT, 60 ) ;
	m_EventListCtrl->InsertColumn ( 3, "Duration",LVCFMT_LEFT, 60 ) ;
}

/*---------------------------------------------------------------------------*/
XSTATUS  SchedPage::PreUpdateAction ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS	status ;

	status = XAPP_SCHED_GetCurrentTime ( &m_time ) ; 

	return status ;
}

/*---------------------------------------------------------------------------*/
bool  SchedPage::CheckDisplay ( int index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	bool valid = false;
	XULONG channelIndex = m_SvlDataCombo.GetCurSel();
	if(channelIndex >= 0)  
	{
      valid = xtvServiceList[channelIndex].eventList[index].eventId != INVALID_XTV_EVENT_ID;
	}
	return valid;
}

/*---------------------------------------------------------------------------*/
XSTATUS   SchedPage::UpdateDataItem ( XUSHORT index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{

	XSTATUS	status ;
	XULONG channel_index ; 

	channel_index = m_SvlDataCombo.GetCurSel() ;

	if ( channel_index == 0XFFFFFFFF )		
		channel_index = m_ServiceNumber ; 
	
	if( channel_index >= 0 ) 
	{
		status = XAPP_SCHED_GetEventInfo ( &xtvServiceList[channel_index].serviceRef,
	    								   &m_time,
										   E_MWARE_PF_PRESENT,
										   &xtvServiceList[channel_index].eventList[index] ) ; 

	
		/* any of the following indicate error */
		if ( (XSTATUS_OK != status)||
		     (xtvServiceList[channel_index].eventList[index].duration == 0xffffffff)||
		     (xtvServiceList[channel_index].eventList[index].duration == 0)||
		     (xtvServiceList[channel_index].eventList[index].eventId == 0)||
		     (xtvServiceList[channel_index].eventList[index].eventId == 0xFFFF) )				
		{			
			xtvServiceList[channel_index].eventList[index].eventId = INVALID_XTV_EVENT_ID;
			status = XSTATUS_ERROR;
		}

		m_time.time	= xtvServiceList[channel_index].eventList[index].startTime.time;
		m_time.milli	= 0;
		m_time.time	+= xtvServiceList[channel_index].eventList[index].duration;
	}
	return status ; 
}

/*---------------------------------------------------------------------------*/
XSTATUS   SchedPage::DisplayDataItem ( XUSHORT index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status = XSTATUS_OK ;
	char str [50] ;
	XULONG		durHour, durMin;
    
	XULONG channelIndex = m_SvlDataCombo.GetCurSel();
	if(channelIndex <0)
	{
       status = XSTATUS_ERROR; 
	}
	else
	{
		if ((signed long)xtvServiceList[channelIndex].eventList[index].duration > 0)
		{
			durHour	= xtvServiceList[channelIndex].eventList[index].duration/60/60;
			durMin	= (xtvServiceList[channelIndex].eventList[index].duration/60)%60;
		}
		else
		{
			return XSTATUS_ERROR;
		}

		/* Event Id */
		if (xtvServiceList[channelIndex].eventList[index].eventId < 0)
			return XSTATUS_ERROR;		
		sprintf_s(str, sizeof (str),"%d", xtvServiceList[channelIndex].eventList[index].eventId );
		m_EventListCtrl->InsertItem(index, (LPCSTR)TEXT(str), index);
		m_EventListCtrl->SetItemData(index, channelIndex );

		/* Event name */
		if (xtvServiceList[channelIndex].eventList[index].eventName < 0)
			return XSTATUS_ERROR;
		xtvServiceList[channelIndex].eventList[index].eventName[MAX_XTV_EVENT_NAME-1] = '\0';
		sprintf_s(str,sizeof (str), "%s", xtvServiceList[channelIndex].eventList[index].eventName );
		m_EventListCtrl->SetItemText(index, 1, str);

		/* Event Start Time */
		if (xtvServiceList[channelIndex].eventList[index].startTimeStr < 0)
			return XSTATUS_ERROR;
		sprintf_s(str, sizeof (str),"%s", xtvServiceList[channelIndex].eventList[index].startTimeStr );
		m_EventListCtrl->SetItemText(index, 2, str);

		/* Duration */
		if (durHour < 0 || durMin < 0)
			return XSTATUS_ERROR;
		sprintf_s(str ,sizeof (str), "%dh %dm", durHour, durMin );								
		m_EventListCtrl->SetItemText(index, 3, str);
	} 	
    
	return status;
}

/*---------------------------------------------------------------------------*/
XULONG SchedPage::GetMaxItems ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{   
	return m_MAX_EVENTS_PER_XTV_SERVICE ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnRemind ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	XSTATUS status ;
	XPROGHANDLE prog_handle ;
	XTIME xtime ;
	XBOOL do_commit ;
	
	int cur_sel = m_SvlDataCombo.GetCurSel() ;
	updateMessage ( "Setting a Reminder, please wait" ) ;
	xtime.time  =  xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].startTime.time ;
	xtime.milli =  xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].startTime.milli ;

	status = XAPP_CTLG_BookReminder ( xtvServiceList[cur_sel].serviceRef.channel_key,
									  &xtime,
									  &prog_handle ) ;

	do_commit = (XBOOL) theApp.GetCatalogPage()->CheckConflicts ( prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER ) ;

	status = XAPP_CTLG_FinishProcess ( prog_handle, do_commit ) ;
	updateMessage ("") ;

}

/*---------------------------------------------------------------------------*/
BOOL SchedPage::OnInitDialog ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CDialog::OnInitDialog() ;

	m_ServicesThreadID = 0 ;

	m_MAX_EVENTS_PER_XTV_SERVICE = 2 ;
	m_MAX_XTV_SERVICES = 2 ;

	/* m_EventListCtrl is inherited protected variable */
	m_EventListCtrl= (CListCtrl*)GetDlgItem ( IDC_SERVICE_SCHEDULE_LIST ) ;

	m_SvlDataCombo.SetWindowText ( "Update Schedule!" ) ;
    DisplayTitles () ;
	m_ServiceListProgress.SetRange ( 0, 1000 ) ;
	m_channel_type_combo = 0 ;

	UpdateData ( FALSE ) ;
	return TRUE ;
}

/*---------------------------------------------------------------------------*/
XSTATUS SchedPage::UpdateChannelList ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
    MWARE_SERVICE_REF     service_ref ;
    numServices = 0 ; 
	int i = 0;

	if ( m_MAX_XTV_SERVICES > MAX_XTV_SERVICES )
	{
		m_MAX_XTV_SERVICES = MAX_XTV_SERVICES ;
	}
	
    if ( MWARE_GetFirstService ( &service_ref ) == X_OK )
    {
       while ( i < m_MAX_XTV_SERVICES )        
	   {            
           
            UpdateChannelData ( service_ref, numServices ) ;
			if ( ( numServices ) && ( service_ref.service_id == xtvServiceList[0].serviceRef.service_id ) )
			{				
				break;
			}

			if(GetSlectedFilter() & xtvServiceList[numServices].serviceType )
            {
            numServices++;
			
			}
            if (MWARE_GetNextService(&service_ref) != X_OK)
            {			
                break;
            }			
			if (ThreadFlags[THREAD_SERVICES]==TRUE)
			{				
				ThreadFlags[THREAD_SERVICES]=FALSE;
				break;
			}
			m_ServiceListProgress.SetPos ( ( 1000 / (m_MAX_XTV_SERVICES) ) * ( i ++) ) ;
        }
    }
	m_ServiceListProgress.SetPos(1000) ;
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS SchedPage::UpdateChannelData ( MWARE_SERVICE_REF service_ref, XULONG channelIndex )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
    XULONG		channel = 0 ;

		
    memset(&xtvServiceList[channelIndex].serviceRef,0,sizeof(xtvServiceList[channelIndex].serviceRef));
	memset(&xtvServiceList[channelIndex].serviceName,0,sizeof(xtvServiceList[channelIndex].serviceName));

    /* Add the service reference */
    xtvServiceList[channelIndex].serviceRef = service_ref ;
    
			/* Get service type */
			status = XAPP_SCHED_GetServiceType ( &xtvServiceList[channelIndex].serviceRef , 
			            			      &xtvServiceList[channelIndex].serviceType) ;
	
			if(GetSlectedFilter() & xtvServiceList[numServices].serviceType )
			{
 
    /* Get service name */
	status = XAPP_SCHED_GetServiceName ( &xtvServiceList[channelIndex].serviceRef , 
			            			      xtvServiceList[channelIndex].serviceName ) ;


    status = XAPP_SCHED_ServiceToChannel ( &service_ref, &channel ) ;

//JU@NDS this code isn't used in other places!!!
    xtvServiceList[channelIndex].majorNum = (USHORT) ( channel>>16 ) ;
	xtvServiceList[channelIndex].minorNum = (USHORT) ( channel&0x0000ffffUL ) ;
			}

    return XSTATUS_OK ;
}

//JU@NDS what it is for????? Nobody calls it!!!!!!!!
/*---------------------------------------------------------------------------*/
XSTATUS SchedPage::UpdateChannelData ( XULONG channel, XULONG channelIndex )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS				status ;
	
	memset(&xtvServiceList[channelIndex].serviceRef,0,sizeof(xtvServiceList[channelIndex].serviceRef));
	memset(&xtvServiceList[channelIndex].serviceName,0,sizeof(xtvServiceList[channelIndex].serviceName));

    /* Get the service reference */

	status = XAPP_SCHED_GetServiceRef ( channel, 
								        &xtvServiceList[channelIndex].serviceRef ) ;
		
	/* Get service name */
	status = XAPP_SCHED_GetServiceName ( &xtvServiceList[channelIndex].serviceRef, 
								         xtvServiceList[channelIndex].serviceName ) ;
	
	/* Get service type */
	status = XAPP_SCHED_GetServiceType ( &xtvServiceList[channelIndex].serviceRef , 
			            			      &xtvServiceList[channelIndex].serviceType ) ;

	xtvServiceList[channelIndex].majorNum = (USHORT)(channel>>16);
	xtvServiceList[channelIndex].minorNum = (USHORT)(channel&0x0000ffffUL);

	return status ;
}

/*---------------------------------------------------------------------------*/
XSTATUS SchedPage::UpdateChannelListGUI ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
    XSTATUS status = XSTATUS_OK ;

	char serviceText[100] ;
	int numPrevSercvices = m_SvlDataCombo.GetCount () ;
	int index = 0;
	int leftItems ;
	leftItems = m_SvlDataCombo.DeleteString (0) ;
		
	while ( leftItems > 0 )
	{
		leftItems = m_SvlDataCombo.DeleteString(0) ;
	}

	if ( numServices )
	{
		for ( int i = 0; i < numServices; i++ )
		{
			sprintf_s(serviceText, sizeof (serviceText),"%d  SID:0x%04X   %s",	xtvServiceList[i].majorNum,
														xtvServiceList[i].serviceRef.service_id, 
														xtvServiceList[i].serviceName );
				m_SvlDataCombo.InsertString(index, serviceText);
				m_SvlDataCombo.SetItemData(index, xtvServiceList[i].serviceRef.service_id);
				index ++;
		}

		if ( m_SvlDataCombo.GetCurSel() == -1 )
		{
			m_SvlDataCombo.SetCurSel(0) ;
			sprintf_s(serviceText, sizeof (serviceText),"%d  SID:0x%04X   %s",	xtvServiceList[0].majorNum,
														xtvServiceList[0].serviceRef.service_id, 
														xtvServiceList[0].serviceName );
			m_SvlDataCombo.SetWindowText ( serviceText ) ;
		}
		else
		{
		}
	}
	return status;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnRecord ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	XPROGHANDLE prog_handle ;
	XTIME xtime ;
	XBOOL do_commit ;
	XUSHORT service_type;
	XBOOL   is_hd = XFALSE;
	
	int cur_sel = m_SvlDataCombo.GetCurSel() ;
	updateMessage ( "Setting for Record, please wait" ) ;
	xtime.time  =  xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].startTime.time ;
	xtime.milli =  xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].startTime.milli ;
	service_type =  xtvServiceList[cur_sel].serviceType;

	//JU@NDS for MOR
#if ! defined(XTVSER_CONFIG_PROJECT_MOR) && ! defined(XTVSER_CONFIG_PROJECT_DIRECTV)
	if( service_type == HD_VIDEO_SVC || service_type == HD_NVOD_REF_SVC )
		is_hd = XTRUE;
#endif
	status = XAPP_CTLG_BookRecording ( xtvServiceList[cur_sel].serviceRef.channel_key,
									   &xtime,
									   &prog_handle,is_hd ) ;

	do_commit = (XBOOL) theApp.GetCatalogPage()->CheckConflicts ( prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING ) ;

	status = XAPP_CTLG_FinishProcess ( prog_handle, do_commit ) ;
	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnTune ( void ) 
/*!<
  \Description: Activated on pressing the Start Live button.
				In automatic mode, strats live with F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN
				action, in manual mode open a liveAction dialog to first let the user choose an action.
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	int		cur_sel	;
	XBOOL	conflict_exists=XFALSE ; 
	XUSHORT channel_key ; 
	bool	do_tune=true ;

	UpdateData () ; 
	updateMessage ( "Starting Live, please wait" ) ;

	cur_sel = m_SvlDataCombo.GetCurSel () ; 
	
	if( cur_sel == -1 )
		return ;
	
	channel_key = xtvServiceList[cur_sel].serviceRef.channel_key ; 

	status = XAPP_RCM_TunerImmediateForViewing ( channel_key, &conflict_exists ) ; 

	if ( conflict_exists )
	{
		status = XAPP_RCM_BeginConflictSession ( ) ;
		
		theApp.GetCatalogPage()->OpenConflictDialog ( &do_tune ) ; 
	}

	if ( do_tune )
	{
		status = XAPP_LIVE_Viewing ( channel_key ) ;
		
		if ( status == X_OK )
		{
			theApp.SetXtvService ( &xtvServiceList[cur_sel], 0 ) ;
		}		
	}
	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnReload ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	updateMessage ( "Loading Services, please wait" ) ;

	/* check that the update thread is finished */
	if ( ( m_ServiceListProgress.GetPos() < 1000 ) && ( m_ServicesThreadID ) )
	{
		AfxMessageBox ( "The previous update is not yet finished", 0, MB_OK ) ;
		return ;
	}
		
	SetMaxEvents ( m_MAX_EVENTS_PER_XTV_SERVICE ) ;
	
	DisplayServices () ;		
	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnLoad ( void ) 
/*!<
  \Description: Activated on clicking the load button. Loads services and their information
				from the middleware, according to the number of services in the num services field.
				Once all services are loaded to the combo box, the first one is selected by default,
				and the events of this service are being populated from the middleware.
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	updateMessage ( "Loading Services, please wait" ) ;

	/* check that the update thread is finished */
	if ( ( m_ServiceListProgress.GetPos() < 1000 ) && ( m_ServicesThreadID) )
	{
		AfxMessageBox ( "The previous update is not yet finished", 0, MB_OK ) ;
		return ;
	}
	
	SetMaxEvents ( m_MAX_EVENTS_PER_XTV_SERVICE ) ;
	
	DisplayServices() ;
  	
	OnLoadEvents () ;
	
	UpdateData ( FALSE ) ;
	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnUserecbuffer ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	UpdateData() ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnSaverb ( void ) 
/*!<
  \Description: Activated on clicking the SFRB button. Loads the RB Info dialog
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ; 
	CRBInfo		rb_info ;
	XBOOL		is_rb ;

	status = XAPP_RB_IsActive ( &is_rb ) ; 
	
	if ( !is_rb )
	{
		AfxMessageBox ( "there is no RB", MB_OK ) ;
		return ;
	}

	updateMessage ( "SFRB, please wait" ) ;
    rb_info.DoModal () ;
	
	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::GetEventRef ( MW_EVENT_REF * event_ref )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	XSTATUS status ;
	XTIME   xtime ;
	int		cur_sel ;
	MWARE_SERVICE_REF serviceRef;

	serviceRef.channel_key = 0;
	serviceRef.network_id = 0;
	serviceRef.service_id = 0;
	serviceRef.transport_id = 0;

	
	cur_sel = m_SvlDataCombo.GetCurSel () ;
	
	xtime.milli = 0 ;
	xtime.time = 0 ;

	if ( cur_sel == -1 )
	{		
		status = MW_EVENT_REF_WRAPPER (serviceRef, xtime, 0, event_ref ) ;
		return;
	}

    status = MW_EVENT_REF_WRAPPER ( xtvServiceList[cur_sel].serviceRef,  xtime, (XULONG)xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].eventId, event_ref ) ; 
}

/*---------------------------------------------------------------------------*/
bool SchedPage::IsLiveViewingAtEvent()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{

   XSTATUS				status;
   MWARE_TIME			currentTime; 
   MWARE_EVENT_INFO		eventInfo;
   MWARE_SERVICE_REF	srvRefToRecord;
   MWARE_SERVICE_REF*	srvRef;
   int					dest;
   int					cur_sel;
   int					eventToRec;
   
   cur_sel= m_SvlDataCombo.GetCurSel(); 
   if (cur_sel == -1)	
   {
      return FALSE;
   }

   dest = theApp.GetAppWindow()->GetDestination();

   srvRef = new MWARE_SERVICE_REF;
   *srvRef = theApp.GetServiceRef(dest); /* currently tuned to */
   
   /* Check if the service id of the event to be recorded is different than the one tuned to*/
   if( xtvServiceList[cur_sel].serviceRef.service_id != srvRef->service_id)
   {
      return FALSE;
   }
     
   MWARE_GetCurrentTime	(&currentTime);    
   srvRefToRecord.network_id   = xtvServiceList[cur_sel].serviceRef.network_id ;
   srvRefToRecord.service_id   = xtvServiceList[cur_sel].serviceRef.service_id;
   srvRefToRecord.transport_id = xtvServiceList[cur_sel].serviceRef.transport_id;
   srvRefToRecord.channel_key  = xtvServiceList[cur_sel].serviceRef.channel_key;

   status =	MWARE_GetEventInfo ( &srvRefToRecord, &currentTime,E_MWARE_PF_PRESENT, &eventInfo);   

   eventToRec = m_EventListCtrl->GetSelectionMark();
   
   /* check if end time(start+duration) is earlier the current time) */
	//   if ((eventInfo.startTime.time + eventInfo.duration) < currentTime.time)
   if (xtvServiceList[cur_sel].eventList[eventToRec].eventId != eventInfo.eventId)
   {
      return FALSE;
   }

   return TRUE;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnManualRecord() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CManualRecording man_rec ;

	UpdateData () ;

	if ( m_SvlDataCombo.GetCurSel() < 0 )
	{
		AfxMessageBox ( "You must select a service first", MB_OK ) ;
		return ;
	}

	updateMessage ( "Manual Recording, please wait" ) ;
	
	man_rec.DoModal () ;
	
	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::DisplayServices(void)
{	
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
	UpdateChannelList();
	
	UpdateData();
	XULONG channelIndex = m_SvlDataCombo.GetCurSel();
	SetMaxEvents(m_MAX_EVENTS_PER_XTV_SERVICE);
	UpdateChannelListGUI();
	UpdateData(FALSE);

	/* display the services to the user */
	m_SvlDataCombo.SetCurSel(0);
	
	UpdateData(FALSE);
}


/*---------------------------------------------------------------------------*/
void SchedPage::DisplayEvents(void)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateListData();
	DisplayListData();
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnLoadEvents() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData();
	updateMessage("Loading events, please wait");	
	DisplayEvents();
	UpdateData(FALSE);	
	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnEpgService ( void ) 
/*!<
  \Description: Tunes to EPG transponder, 
				currently with strategy F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE
				and priority E_XPRIORITY_IDLE
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	XBOOL       conflict_exists ;
	bool		do_tune = true ; 
	
	#ifdef XAPP_FOXTEL
	AfxMessageBox ( "EpgService button is not implemented for Foxtel" ) ;
	#else
	status = XAPP_RCM_TunerImmediateForEPG ( &conflict_exists ) ; 

	if ( conflict_exists )
	{
		status = XAPP_RCM_BeginConflictSession ( ) ;
		
		theApp.GetCatalogPage()->OpenConflictDialog ( &do_tune ) ;
	}

	if ( do_tune )
	{
		status = XAPP_LIVE_EPG () ;
	}
	#endif //XAPP_FOXTEL
}


/*---------------------------------------------------------------------------*/
void SchedPage::updateMessage(CString msg)
/*!<
  \Description: Sets the information string to be the given one, and displays 
				it in the Schedule Information tab
  \Parameters: 			   
	  \- msg		- the message to be set 		
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_Message = msg;
	UpdateData(XFALSE);
}

/*---------------------------------------------------------------------------*/
void SchedPage::getServiceInfoFromList(MWARE_SERVICE_REF * srvRef)
/*!<
  \Description: Returns the selected service info from the list shown in 
				the schedule info page, according to the current selection
  \Parameters: 			   
	  \- srvRef
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	int cur_sel;

	 cur_sel = m_SvlDataCombo.GetCurSel(); 
	 if (cur_sel< 0 ) /* no event is selected */
		return;
	
	 memcpy(srvRef, &xtvServiceList[cur_sel].serviceRef, sizeof(MWARE_SERVICE_REF));
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnLiveIapp ( void ) 
/*!<
  \Description: Not impleneted!!!
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	AfxMessageBox ( "Not implemented!!", MB_OK ) ;

	XSTATUS status ;
	int		cur_sel	;
	XBOOL	conflict_exists ; 
	XUSHORT channel_key ; 
	bool	do_tune ;

	UpdateData () ; 

	cur_sel = m_SvlDataCombo.GetCurSel () ; 
	
	if( cur_sel == -1 )
		return ;
	
	channel_key = xtvServiceList[cur_sel].serviceRef.channel_key ; 

	status = XAPP_RCM_TunerImmediateForViewing ( channel_key, &conflict_exists ) ; 

	if ( conflict_exists )
	{
		status = XAPP_RCM_BeginConflictSession ( ) ;
		
		theApp.GetCatalogPage()->OpenConflictDialog ( &do_tune ) ; 
	}

	if ( do_tune )
	{
		status = XAPP_LIVE_Iapp ( channel_key ) ;
		
		if ( status == X_OK )
		{
			theApp.SetXtvService ( &xtvServiceList[cur_sel], 0 ) ;
		}		
	}	
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnLiveStandby ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None 
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XAPP_LIVE_StandBy () ;
}

/*---------------------------------------------------------------------------*/
void SchedPage::OnLiveHidden ( void ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XAPP_LIVE_HiddenScreen () ;	
}
/*---------------------------------------------------------------------------*/
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/

void SchedPage::OnSelchangeChannelTypeCombo() 
{
	// TODO: Add your control notification handler code here
	
}
/*---------------------------------------------------------------------------*/
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/

XUSHORT SchedPage::GetSlectedFilter() 
{
	UpdateData();
	//JU@NDS for MOR
#if ! defined(XTVSER_CONFIG_PROJECT_MOR) && ! defined(XTVSER_CONFIG_PROJECT_DIRECTV)

	/* Service Types NDS Defined*/
	
	switch(m_channel_type_combo)
	{
		case ALL:
			return SVC_TYPE_ALL;
		case HD:
			return HD_VIDEO_SVC;
		case NVOD:
			return NVOD_REF_SVC | NVOD_TIME_SHIFTED_SVC |HD_NVOD_REF_SVC |HD_NVOD_TIME_SHIFTED_SVC   ;
		case PVOD:
			return NVOD_REF_SVC | HD_NVOD_REF_SVC ;
		default: 
			return 0;
	}
#else
	switch(m_channel_type_combo)
	{
	//JU@NDS for MOR: the closed types aren't supported by MOR
		case ALL:
			//return SRVC_TYPE_NDS_ALL_TYPES;
			return 52609;
		case HD:
		//	return HD_VIDEO_SVC;
		case NVOD:
		//	return NVOD_REF_SVC | NVOD_TIME_SHIFTED_SVC |HD_NVOD_REF_SVC |HD_NVOD_TIME_SHIFTED_SVC   ;
		case PVOD:
		//	return NVOD_REF_SVC | HD_NVOD_REF_SVC ;
		default: 
			return 0;
	}
#endif

}



void SchedPage::OnRecordPvod() 
{
	XSTATUS status ;
	XPROGHANDLE prog_handle ;
	XTIME xtime ;
	XBOOL do_commit ;

	int cur_sel = m_SvlDataCombo.GetCurSel() ;

	xtime.time  =  xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].startTime.time ;
	xtime.milli =  xtvServiceList[cur_sel].eventList[m_EventListCtrl->GetSelectionMark()].startTime.milli ;

	status = XAPP_CTLG_BookPVOD ( xtvServiceList[cur_sel].serviceRef.channel_key,
									   &xtime,
									   &prog_handle ) ;

	do_commit = (XBOOL) theApp.GetCatalogPage()->CheckConflicts ( prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING ) ;

	status = XAPP_CTLG_FinishProcess ( prog_handle, do_commit ) ;
	
}


///Guy
void SchedPage::SendChannelListToUDP ( char *xmonitor_ip, char* msg_type )
{
    //XSTATUS status = XSTATUS_OK ;

	char serviceEntry[100] ;
	char serviceText[512]="a," ;//message start with action 'a' = Load channels
	//int numPrevSercvices = m_SvlDataCombo.GetCount () ;
	//int index = 0;
	int cur_luc = 2;//after action

	if ( numServices )
	{
		for ( int i = 0; i < numServices; i++ )
		{
			sprintf_s(serviceEntry,sizeof (serviceEntry), "%d  SID:0x%04X   %s,",	xtvServiceList[i].majorNum,
														xtvServiceList[i].serviceRef.service_id, 
														xtvServiceList[i].serviceName );
			strcpy(&serviceText[cur_luc],serviceEntry);	
			serviceText[cur_luc]='\n';
			cur_luc+=strlen(serviceEntry);
		}		
		//strcnpy(serviceText,serviceEntry)
		SendUDPMsg(xmonitor_ip, serviceText);
	}	
}

void SchedPage::SendEventListToUDP ( char *xmonitor_ip, int channel_index )
{

	char EventEntry[100] ;
	char EventText[512]="b," ;//message start with action 'b' = Load events
	int cur_luc = 2;//after action
	XULONG durHour, durMin;
	char duration_str[10];


	if ( m_MAX_EVENTS_PER_XTV_SERVICE )
	{
		for ( int i = 0; i < m_MAX_EVENTS_PER_XTV_SERVICE; i++ )
		{
			durHour	= xtvServiceList[channel_index].eventList[i].duration/60/60;
			durMin	= (xtvServiceList[channel_index].eventList[i].duration/60)%60;
			sprintf_s(duration_str ,sizeof (duration_str), "%dh %dm", durHour, durMin );

			sprintf_s (EventEntry,sizeof (EventEntry), "%-7d%-15s%-21s%-8d,"	, xtvServiceList[channel_index].eventList[i].eventId
														, xtvServiceList[channel_index].eventList[i].eventName
														, xtvServiceList[channel_index].eventList[i].startTimeStr
														, duration_str);
														
			strcpy(&EventText[cur_luc],EventEntry);	
			EventText[cur_luc]='\n';
			cur_luc+=strlen(EventEntry);
		}		
		SendUDPMsg(xmonitor_ip, EventText);
	}	
}

void SchedPage::OnTuneImmediate ( int cur_sel ) 
/*!<
  \Description: Activated on pressing the Start Live button.
				In automatic mode, strats live with F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN
				action, in manual mode open a liveAction dialog to first let the user choose an action.
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	//int		cur_sel	;
	XBOOL	conflict_exists=XFALSE ; 
	XUSHORT channel_key ; 
	bool	do_tune=true ;

	UpdateData () ; 

	//cur_sel = m_SvlDataCombo.GetCurSel () ; 
	
	if( cur_sel == -1 )
		return ;
	
	channel_key = xtvServiceList[cur_sel].serviceRef.channel_key ; 

	status = XAPP_RCM_TunerImmediateForViewing ( channel_key, &conflict_exists ) ; 

	if ( conflict_exists )
	{
		status = XAPP_RCM_BeginConflictSession ( ) ;
		
		theApp.GetCatalogPage()->OpenConflictDialog ( &do_tune ) ; 
	}

	if ( do_tune )
	{
		status = XAPP_LIVE_Viewing ( channel_key ) ;
		
		if ( status == X_OK )
		{
			theApp.SetXtvService ( &xtvServiceList[cur_sel], 0 ) ;
		}		
	}
}
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

void SchedPage::OnBnClickedSaferemovehdd()
{
	XSTATUS status = XSTATUS_OK ;
	status=XAPP_StopPVR_BeforeSafeRemove ( ) ;
	status=XAPP_HDD_SafeRemove();
	if (status ==XSTATUS_OK)
	{
	XAPP_Debug ( status, "It is safe to remove the Device [%d]",status) ; 
	AfxMessageBox ( "It is safe to remove the Device!", 0, 0 ) ;
	}
	else
	{
	XAPP_Debug ( status, "It is not safe to remove the Device [%d]",status) ; 
	AfxMessageBox ( "It is not safe to remove the Device!", 0, 0 ) ;
}
}



void SchedPage::OnBnClickedRemHddManually()
{
	XINIT_PVR_STATUS pvrstatus;
	int response;
	XSTATUS status;
	XBOOL is_gen_on;
	
	pvrstatus=XAPP_Simulate_HDD_Disconnect ( ) ;
	switch(pvrstatus)
	{
	case E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED:
	XAPP_Debug ( XSTATUS_OK, "Unsafe removal of external HDD ..Need to reboot  [%d]",pvrstatus) ; 
	response=AfxMessageBox ( "Unsafe removal of external HDD ..Need to reboot  !", 0, 0 ) ;
	status=XAPP_SCRIPTGEN_IsActive ( &is_gen_on ) ;
	if(!is_gen_on)
		{
	if(response==IDOK )
	XAPP_RebootBox();
		}
	break;
//TO DO :TO handle other states:
	default:
	break;
}
}

void SchedPage::OnBnClickedInsertHdd()
{
	XINIT_PVR_STATUS pvrstatus;
	int response;
	pvrstatus=XAPP_Simulate_HDD_Connect( ) ;
	XBOOL is_gen_on;
	XSTATUS status;
	
	switch(pvrstatus)
	{
	case E_XINIT_PVR_STATUS_DISABLED:
	XAPP_Debug ( XSTATUS_OK, "Second time Insertion ...Rebooting the box  [%d]",pvrstatus) ; 
	response=AfxMessageBox ( "Second time Insertion ...Rebooting the box!", 0, 0 ) ;
	status=XAPP_SCRIPTGEN_IsActive ( &is_gen_on ) ;
	if(!is_gen_on)
		{
	if(response==IDOK )
	XAPP_RebootBox();
		}
	break;

	//TO DO :TO handle other states:
	default:
	break;
}
}
#endif
