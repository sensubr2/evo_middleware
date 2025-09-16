// conflictdlg.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "conflict_dlg.h"
#include "testappl_dlg.h"
#include "event_data.h"
#include "event_display_page.h"

extern "C" {}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// ConflictDlg dialog

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
ConflictDlg::ConflictDlg(CWnd* pParent /*=NULL*/): CEventDisplayPage(ConflictDlg::IDD)
{
	//{{AFX_DATA_INIT(ConflictDlg)
	m_ConfType = _T("");
	//}}AFX_DATA_INIT
	m_CatalogHandle = XCATHANDLE_ILLEGAL;
    m_ClientId = XCLIENT_ILLEGAL_ID; 
	m_CatalogNumItems = CONFLICT_MENU_ENTRIES;
	m_ProgramInitiatorId = 0;
	m_NumItems = 0;
	memset(m_ProgHandle,0,CONFLICT_MENU_ENTRIES*2);
	m_Resolved = NULL;
	m_confHandle = 0;
	m_ConfExist = true;
	m_ConfInitiatorExist = true;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::DoDataExchange(CDataExchange* pDX)
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	CEventDisplayPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(ConflictDlg)
	DDX_Control(pDX, IDC_MONITORED, m_Monitored);
	DDX_Control(pDX, IDC_STATIC_APIS, m_StaticApis);
	DDX_Control(pDX, IDC_FINISH_TRUE, m_FinishTrue);
	DDX_Control(pDX, IDC_FINISH_FALSE, m_FinishFalse);
	DDX_Control(pDX, IDC_STATIC_OPERATIONS, m_StaticOperations);
	DDX_Control(pDX, IDC_UPDATE, m_Update);
	DDX_Control(pDX, IDC_COMMITIFRESOLVED, m_CommitIfResolved);
	DDX_Control(pDX, IDC_COMMIT, m_Commit);
	DDX_Control(pDX, IDOK, m_Done);
	DDX_Control(pDX, IDC_IS_RESOLVED, m_IsResolved);
	DDX_Control(pDX, IDC_DELETE_CONFLICT_ITEM, m_DeleteItem);
	DDX_Control(pDX, IDC_CANCEL, m_Cancel);
	DDX_Control(pDX, IDC_ADVANCED, m_Advanced);
	DDX_Control(pDX, IDC_BASIC, m_Basic);
	DDX_Control(pDX, IDC_CONFLICT_LIST, m_ConflictList);
	DDX_Text(pDX, IDC_TYPE, m_ConfType);
	DDX_Text(pDX, IDC_QUERY_TYPE, m_QueryType);
	DDX_Text(pDX, IDC_ADDITIONAL_INFO, m_AdditionalInfo);

	//}}AFX_DATA_MAP

	DDX_Control(pDX, IDC_StdBy, m_StdBy);
	DDX_Control(pDX, IDC_STATIC_StnBy, m_standby);
}

/**********************************************************
***********************************************************/
BEGIN_MESSAGE_MAP(ConflictDlg, CEventDisplayPage)
	//{{AFX_MSG_MAP(ConflictDlg)
	ON_BN_CLICKED(IDC_DELETE_CONFLICT_ITEM, OnDeleteConflictItem)
	ON_BN_CLICKED(IDC_ADVANCED, OnAdvanced)
	ON_BN_CLICKED(IDC_BASIC, OnBasic)
	ON_BN_CLICKED(IDC_IS_RESOLVED, OnIsResolved)
	ON_BN_CLICKED(IDC_UPDATE, OnUpdate)
	ON_BN_CLICKED(IDC_COMMIT, OnCommit)
	ON_BN_CLICKED(IDC_COMMITIFRESOLVED, OnCommitIfResolved)
	ON_BN_CLICKED(IDC_CANCEL, OnCancel)
	ON_BN_CLICKED(IDC_FINISH_FALSE, OnFinishFalse)
	ON_BN_CLICKED(IDC_FINISH_TRUE, OnFinishTrue)
	ON_BN_CLICKED(IDC_MONITORED, OnMonitored)
	ON_BN_CLICKED(IDC_StdBy, OnStnandBy)
	
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/**********************************************************
***********************************************************/
/////////////////////////////////////////////////////////////////////////////
// ConflictDlg message handlers

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnDeleteConflictItem() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	int		cur_event ;		
	XBOOL	is_resolved ;

	cur_event = m_ConflictList.GetSelectionMark();
	
	//by Snigdha: fix for conflict when XTV doesn't send more notification E_XRCM_NOTIFY_CONFLICT_RESOLVED if user deleted event
	User_Deleted_Item (cur_event) ;
	XAPP_Debug(XSTATUS_OK,"OnDeleteConflictItem: User has selected event %d for deletion",cur_event);
	
	if(cur_event == -1)
		return ;
	
	if (m_ConflictList.GetItemText(cur_event,1)=="LIVE")		
	{
		status = XAPP_LIVE_Stop () ;
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  		status=CleanReviewBuffer();
#endif
		return ; 
	}

	/* There is nothing to do here - never deleting when having a reminder clash */
	if ( ConfType == XAPP_RCM_CLASH_TYPE_REMINDER )
	{
		return ;
	}

	status = XAPP_RCM_DeleteEvent ( cur_event, &is_resolved ) ;
	
	if ( status != XSTATUS_ERROR )
	{
		m_ConflictList.SetItemText ( cur_event, 1, "CANCELED" ) ;	
	}

	if ( is_resolved )
	{
		m_Done.EnableWindow(TRUE);
	}
	
	if(m_ConflictList.GetItemCount()>=0)
	{
		m_ConflictList.SetSelectionMark(0);
	}
}	


/*---------------------------------------------------------------------------*/
void ConflictDlg::OnCancel() 
/*!<
  \Description: In XAPP_RCM_CLASH_TYPE_RECORDING and XAPP_RCM_CLASH_TYPE_REMINDER - 
				cancel means that the user chose not to perform the booking.
				In XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE - the user chose not to tune.
				In XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE - 

  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	XBOOL	is_resolved ;
	E_XRCM_DISK_CONF_MODE conf_mode ;
	
	switch ( ConfType )
	{

	case ( XAPP_RCM_CLASH_TYPE_RECORDING ) :		
	case ( XAPP_RCM_CLASH_TYPE_REMINDER ) :
		*m_isBook = false;
		 break;

	case ( XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE ) ://AG@NDS
		
#ifdef XAPP_PROJECT_XTV6
		status = XAPP_RCM_GetDiskConflictMode ( &conf_mode ) ; 
		switch ( conf_mode )
		{
			case ( E_XRCM_DISK_CONF_MODE_SUGGESTION ) :
				//cancel in disk conflict in manual mode should stop the new recording
				StartQuery(E_XRCM_QUERY_TYPE_INITIATING_JOBS);
				status = XAPP_RCM_DeleteEvent ( 0, &is_resolved ) ;  
				status = XAPP_RCM_CommitResolution ( XFALSE, &is_resolved ) ;

				break;

			case ( E_XRCM_DISK_CONF_MODE_WARNING ) :
				//cancel in disk conflict in warning mode should delete the old recording ??
				status = XAPP_RCM_DeleteEvent ( 0, &is_resolved ) ;  
				status = XAPP_RCM_CommitResolution ( XFALSE, &is_resolved ) ;

				break;

			default:
				break;
		}

#endif //XAPP_PROJECT_XTV6
		 break;

	case ( XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ) :
		*m_isBook = false;
		 break;
	
	 case ( XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE ) :
	 
		 StartQuery(E_XRCM_QUERY_TYPE_MONITORING_MONITORED);
		 
		 status = XAPP_RCM_DeleteEvent ( 0, &is_resolved ) ;  
		 status = XAPP_RCM_CommitResolution ( XFALSE, &is_resolved ) ;//AG@NDS

		 	*m_isBook = false;
		 break;
	 }

	CDialog::OnCancel();
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnOK() 
/*!<
  \Description: connected to the DONE button
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	XBOOL	is_resolved ;

	switch(ConfType)
	{

	case(XAPP_RCM_CLASH_TYPE_REMINDER):
		*m_isBook = true;
		break;

	case ( XAPP_RCM_CLASH_TYPE_RECORDING ) :
	case ( XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ) :
	case ( XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE ) :
		status = XAPP_RCM_CommitResolution ( XFALSE, &is_resolved ) ; 
		*m_isBook = true;
		break;

	case(XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE):		
		status = XAPP_RCM_CommitResolution ( XFALSE, &is_resolved ) ; 
		break;
	}
	
	CDialog::OnOK();
}

/*---------------------------------------------------------------------------*/
BOOL ConflictDlg::OnInitDialog()
/*!<
  \Description: Initializes the conflicts dialog
  \Parameters: 			   
	  \- None
  \Returns:  
\*---------------------------------------------------------------------------*/
{ 	
	CDialog::OnInitDialog();

	XSTATUS		status ;		
	int			actual_num_jobs ;
	int			dest ; 
	int			i ;
	XBOOL		is_all ;
	XPROGRAM_ID	prog_id ;

	dest = theApp.GetAppWindow()->GetDestination() ;

	status = XAPP_GetCatalog ( &m_CatalogHandle ) ;
	status = XAPP_GetClient ( &m_ClientId ) ;
	status = XAPP_RCM_GetClashType ( &ConfType ) ; 

	m_ConflictsList = (CListCtrl*)GetDlgItem(IDC_CONFLICT_LIST) ;	
	
	DisplayTitles () ; 

	switch ( ConfType )
	{
	case (XAPP_RCM_CLASH_TYPE_RECORDING):

		m_ConfType = "Tuner Booking Clash";
		
		/* set the buttons to be visible */
		m_Basic.ModifyStyle(0, WS_VISIBLE);
		m_Advanced.ModifyStyle(0, WS_VISIBLE);
		m_DeleteItem.ModifyStyle(0, WS_VISIBLE);
		m_IsResolved.ModifyStyle(0, WS_VISIBLE);
        m_Update.ModifyStyle(0, WS_VISIBLE);
        m_CommitIfResolved.ModifyStyle(0, WS_VISIBLE);
        m_Commit.ModifyStyle(0, WS_VISIBLE);
        m_FinishTrue.ModifyStyle(0, WS_VISIBLE);
        m_FinishFalse.ModifyStyle(0, WS_VISIBLE);
        m_StaticOperations.ModifyStyle(0, WS_VISIBLE);
        m_Update.ModifyStyle(0, WS_VISIBLE);
        m_IsResolved.ModifyStyle(0, WS_VISIBLE);
        m_StaticApis.ModifyStyle(0, WS_VISIBLE);
		m_Done.EnableWindow(TRUE);
        
		StartQuery ( E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED ) ;  /* basic query */

        break; 
	
	case (XAPP_RCM_CLASH_TYPE_REMINDER):
        		
		m_ConfType = "Reminder Clash";
		StartQuery ( E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER ) ;
 		break;

	case ( XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ) :

		m_ConfType = "Tuner Immediate Clash" ;

		/* set the buttons to be visible */
		m_Basic.SetWindowText ( "AFFECTING" ) ;   /* The basic clash will be "AFFECTING" */
		m_Advanced.SetWindowText ( "DEPENDENT" ) ;  /* The advanced button will be "DEPENDENT" */

		m_Basic.ModifyStyle ( 0, WS_VISIBLE ) ;
		m_Advanced.ModifyStyle ( 0, WS_VISIBLE ) ;
		m_DeleteItem.ModifyStyle ( 0, WS_VISIBLE ) ;
		m_Monitored.ModifyStyle ( 0, WS_VISIBLE ) ;
	        m_StaticOperations.ModifyStyle(0, WS_VISIBLE);
         	m_Done.EnableWindow(TRUE);
       
		StartQuery(E_XRCM_QUERY_TYPE_MONITORING_AFFECTING);
		if(is_manual==XTRUE)
		{
			m_ConfType = "Time Based Recording Tuner Immediate Clash" ;
			m_StdBy.EnableWindow(TRUE);
		}
#ifdef XTVSER_CONFIG_PROJECT_MOR
		if(is_manual==XTRUE)
		{
			m_ConfType = "Time Based Recording Tuner Immediate Clash" ;
			m_StdBy.EnableWindow(TRUE);
		}
#endif
		break;

	case(XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE):
		
		m_ConfType = "Disk Immediate Clash";
		
		m_DeleteItem.ModifyStyle(0, WS_VISIBLE);
		m_Done.EnableWindow(TRUE);
		
		StartQuery(E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER); /*  */
		
		//DisplayDiskInfo();//AG@NDS
		
		break;

	case (XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE):

		m_ConfType = "E_XRCM_NOTIFY_CONFLICT_OPENED notification";

		/* set the buttons to be visible */
		m_Basic.SetWindowText("AFFECTING");
		m_Advanced.SetWindowText("DEPENDENT");
		
		m_Basic.ModifyStyle(0, WS_VISIBLE);
		m_Advanced.ModifyStyle(0, WS_VISIBLE);
		m_DeleteItem.ModifyStyle(0, WS_VISIBLE);
		m_Monitored.ModifyStyle(0, WS_VISIBLE);
		
	    m_StaticOperations.ModifyStyle(0, WS_VISIBLE);
     
		m_Done.EnableWindow(TRUE);
       
		StartQuery(E_XRCM_QUERY_TYPE_MONITORING_AFFECTING);
#ifdef XTVSER_CONFIG_PROJECT_MOR
		if(is_manual==XTRUE)
		{
			m_standby.EnableWindow(TRUE);
			m_ConfType = "Time Based Recording E_XRCM_NOTIFY_CONFLICT_OPENED notification" ;
			m_StdBy.EnableWindow(TRUE);
		}
#endif
		break;
	}

	Refresh () ;
	UpdateData ( FALSE ) ;

	return TRUE ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::DisplayTitles ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	m_ConflictsList->InsertColumn ( 1, "Name",		LVCFMT_LEFT, 120 ) ;
	m_ConflictsList->InsertColumn ( 2, "Start Time",LVCFMT_LEFT, 120 ) ;	
	m_ConflictsList->InsertColumn ( 3, "Duration",	LVCFMT_LEFT, 80 ) ;	
	m_ConflictsList->InsertColumn ( 0, "     Id",LVCFMT_LEFT, 70 ) ;
	m_ConflictsList->InsertColumn ( 4, "Status",	LVCFMT_LEFT, 60 ) ;	
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::Refresh ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
   XSTATUS	status ;

   status = UpdateListData () ;
   if ( status == XSTATUS_OK )
   {
	  status = DisplayListData () ;
   }
}

/*---------------------------------------------------------------------------*/
XSTATUS  ConflictDlg::UpdateListData ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	return XSTATUS_OK ;
}

/*---------------------------------------------------------------------------*/
XSTATUS ConflictDlg::DisplayListData ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  
\*---------------------------------------------------------------------------*/
{
   XSTATUS	status = XSTATUS_OK ;
   XULONG	index ;
   m_ConflictsList->DeleteAllItems () ; 
   for ( index = 0; (( index < m_NumItems ) && ( status == XSTATUS_OK )); ++index )
   {
      if ( CheckDisplay ( (XUSHORT)index) )
	  {
         status = DisplayDataItem ( (XUSHORT)index ) ; 
	  }
   }
   if ( m_ConflictsList->GetSelectionMark () == -1 )      
	    m_ConflictsList->SetSelectionMark (0) ;
   
   m_ConflictsList->SetItemState ( 0, LVIS_SELECTED, LVIS_SELECTED | LVIS_FOCUSED ) ;
   m_ConflictsList->EnsureVisible ( 0, FALSE ) ;
   return status ;
}

/*---------------------------------------------------------------------------*/
BOOL ConflictDlg::CheckDisplay ( XUSHORT index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- index
  \Returns:  
\*---------------------------------------------------------------------------*/
{
   return TRUE ;
}

/*---------------------------------------------------------------------------*/
XSTATUS   ConflictDlg::DisplayDataItem ( XUSHORT index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- index
  \Returns:  
\*---------------------------------------------------------------------------*/
{
    XSTATUS status;
	status = CEventData::DisplayEventOnListCtrl ( m_EventList[index], m_ConflictsList,index ) ;
    return status;
}


/*---------------------------------------------------------------------------*/
void ConflictDlg::SetConflictHandle ( XRCM_CONFLICT_HANDLE ConfHandle )
/*!<
  \Description: 
  \Parameters: 			   
	  \- ConfHandle
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	m_confHandle = ConfHandle ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::SetResolvedValue ( XBOOL * res )
/*!<
  \Description: 
  \Parameters: 			   
	  \- res
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	m_Resolved = res ;
}

/*---------------------------------------------------------------------------*/
XULONG ConflictDlg::GetMaxItems ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  Num Items
\*---------------------------------------------------------------------------*/
{
	return m_NumItems ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::SetInitiatorID ( XULONG ID )
/*!<
  \Description: 
  \Parameters: 			   
	  \- ID
  \Returns: None  
\*---------------------------------------------------------------------------*/
{
	m_ProgramInitiatorId = ID ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnAdvanced () 
/*!<
  \Description: in TUNER_IMMEDIATE and ONE_MINUTE_BEFORE, this button becomes 
				E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT
				In REMINDER_CLASH this button is not active at all	
  \Parameters: 	
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS			status ;
	XRCM_QUERY_TYPE query_type ; 

	switch ( ConfType )
	{	

	/* in these cases we should never get here */
	case (XAPP_RCM_CLASH_TYPE_REMINDER):
	case(XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE):
		return ; 

	case ( XAPP_RCM_CLASH_TYPE_RECORDING ) :
		query_type = E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED ;
		break;
	
	case ( XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ) :
	case ( XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE ) :
		query_type = E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT ;	
		break;
	}

	StartQuery ( query_type ) ; 
	

	Refresh () ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnBasic ()
/*!<
  \Description: This button becomes "AFFECTING" on tuner immediate clash
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	XRCM_QUERY_TYPE query_type ; 

	switch ( ConfType )
	{
		/* we should never get here if it is a reminder clash or disk immediate clash */
		case ( XAPP_RCM_CLASH_TYPE_REMINDER ) :
		case ( XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE ) :
			return ; 

		case ( XAPP_RCM_CLASH_TYPE_RECORDING ) :
			query_type = E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED  ; 
			break;

		case ( XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ) :
		case ( XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE ) :
			query_type = E_XRCM_QUERY_TYPE_MONITORING_AFFECTING ;	
			break;
	}

	StartQuery ( query_type ) ; 

	Refresh () ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnIsResolved () 
/*!<
  \Description:  
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	XBOOL	is_resolved ;

	status = XAPP_RCM_IsResolved ( &is_resolved ) ;
	
	if (is_resolved) {}
	else {}
}


/*---------------------------------------------------------------------------*/
void ConflictDlg::SetConfType ( XAPP_RCM_CLASH_TYPE type )
/*!<
  \Description: 
  \Parameters: 			   
	  \- type
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	ConfType = type ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::StartQuery ( XRCM_QUERY_TYPE type )
/*!<
  \Description: 
  \Parameters: 			   
	  \- type
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ; 
	int		actual_jobs ;
	int		i ; 

	writeQueryType ( type ) ;

	status = XAPP_RCM_StartQuery ( type, m_ProgHandle, &actual_jobs ) ; 

	for (i = 0; i < actual_jobs ; ++i)
	{		
		m_EventList[i].UpdateFromCatalog ( m_CatalogHandle, m_ProgHandle[i] ) ;		
	}	

	m_NumItems = actual_jobs ;
}


/*---------------------------------------------------------------------------*/
void ConflictDlg::SetIsBook (bool * is_book )
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	m_isBook = is_book ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::SetSessionHandle ( XRCM_SESSION_HANDLE session )
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	m_session = session ;
}


/*---------------------------------------------------------------------------*/
void ConflictDlg::OnUpdate () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	int		cur_event ;
	
	cur_event = m_ConflictList.GetSelectionMark () ;
	
	if ( cur_event == -1 )
		return ;
	
	status = XAPP_RCM_UpdateResolution ( cur_event ) ;
	
	/* set this event to be deleted */
    m_ConflictList.SetItemText(cur_event, 1, "CANCELED" ) ;	
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnCommit () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{

	XSTATUS status ;	
	XBOOL	is_resolved ;
	
	status = XAPP_RCM_CommitAnyway ( &is_resolved ) ;

}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnCommitIfResolved () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;	
	XBOOL	is_resolved ;
	
	status = XAPP_RCM_CommitIfResolved ( &is_resolved ) ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnFinishFalse ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	OnCancel () ;	
}


/*---------------------------------------------------------------------------*/
void ConflictDlg::OnFinishTrue () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	OnOK();	
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::OnMonitored () 
/*!<
  \Description: Called only in recording clash
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	StartQuery ( E_XRCM_QUERY_TYPE_MONITORING_MONITORED ) ;
		
	UpdateData ( FALSE ) ;
	
	Refresh () ;
	UpdateData ( FALSE ) ;
}

/*---------------------------------------------------------------------------*/
void ConflictDlg::writeQueryType ( XRCM_QUERY_TYPE type )
/*!<
  \Description: Writes the query type in the conflict dialog
  \Parameters: 			   
	  \- type - the type to be written
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	switch ( type )
	{

	case ( E_XRCM_QUERY_TYPE_UNDEF ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_UNDEF" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED (basic)" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED (advanced)" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET ()" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_BOOKING_ALL_SUFFICIENT_SETS ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_BOOKING_ALL_SUFFICIENT_SETS ()" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING ()" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER ()" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER (reminder)" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_MONITORING_MONITORED ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_MONITORING_MONITORED (live)" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_MONITORING_AFFECTING ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_MONITORING_AFFECTING ()" ;
		break;

	case ( E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_INITIATING_JOBS ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_INITIATING_JOBS" ;
		break ;

	case ( E_XRCM_QUERY_TYPE_LAST ) :
		m_QueryType = "E_XRCM_QUERY_TYPE_LAST" ;
		break ;
	}

	UpdateData ( FALSE ) ;		
}



/*---------------------------------------------------------------------------*/
void ConflictDlg::DisplayDiskInfo ( void )
/*!<
  \Description: Displays the disk info on the conflict dialog to the user,
				according to the additional information given in XRCM_GetConflictInfo.
				This function is only for projects that use RCM (e.g.: DD, PVOD...)
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS				status ;
	E_XRCM_DISK_CONF_MODE conf_mode ;

	//this function isn't implemented yet - Disk conflict sill isn't implemented
	
//JU@NDS for XTV6
     
#ifdef XAPP_PROJECT_XTV6
	status = XAPP_RCM_GetDiskConflictMode ( &conf_mode ) ; 
#else
	XRCM_CONFLICT_INFO	info ;	
       status = XAPP_RCM_GetConflictInfo ( &info ) ; 
	conf_mode =   info.additional_info.disk_info.mode;  
#endif

	switch ( conf_mode )
	{
	case ( E_XRCM_DISK_CONF_MODE_SUGGESTION ) :

		break;

	case ( E_XRCM_DISK_CONF_MODE_WARNING ) :

		break;

	default:
		break;

	}

	UpdateData (FALSE);
}


void ConflictDlg::OnStnandBy () 
/*!<
  \Description: Called only in recording clash
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XAPP_LIVE_StandBy();
}

