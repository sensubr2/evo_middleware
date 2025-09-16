// atalogPage.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "event_display_page.h"
#include "event_data.h"
#include "catalog_page.h"
#include "x37prop_pvod.h"
#include "testappl_dlg.h"
#include "delete_confirm.h"
#include "props_parser.h"
#include "conflict_dlg.h"
#include "catalog_props_list.h"

extern "C" {}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif
static int Icons_arr[] = {
	                  IDI_REMINDER_ICON,
			          IDI_BLANK_ICON,
					  IDI_BLANK_ICON,
					  IDI_RECORD_ICON,
                      IDI_RECORD_ICON,
					  IDI_KEEP_ICON,
					  IDI_BLANK_ICON,
					  IDI_RECORD_ICON
					  };


/////////////////////////////////////////////////////////////////////////////
// CatalogPage property page
/**********************************************************
***********************************************************/
IMPLEMENT_DYNCREATE(CatalogPage, CPropertyPage)
/**********************************************************
***********************************************************/

/*---------------------------------------------------------------------------*/
CatalogPage::CatalogPage() : CEventDisplayPage(CatalogPage::IDD)
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	int	i ;

	m_pImageList = 0 ;
   
	for ( i = 0; i < NUM_DESTINATIONS; i++ )
   	{
   		m_ClientId[i] = XCLIENT_ILLEGAL_ID ; 
   	}
	m_CatalogNumItems = CATALOG_MENU_ENTRIES ;
	
	memset ( m_ProgHandle, 0, CATALOG_MENU_ENTRIES*2 ) ;

	//{{AFX_DATA_INIT(CatalogPage)
	m_Message = _T("");
	//}}AFX_DATA_INIT
}

/*---------------------------------------------------------------------------*/
CatalogPage::~CatalogPage ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	delete m_pImageList ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::DoDataExchange(CDataExchange* pDX)
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	CEventDisplayPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CatalogPage)
	DDX_Control(pDX, IDC_SORTBY, m_SortBy);
	DDX_Control(pDX, IDC_FILTERBY, m_FilterBy);
	DDX_Control(pDX, IDC_CATALOG_LIST, m_CatList);
	DDX_Text(pDX, IDC_MESSAGE, m_Message);
	DDX_Control(pDX, IDC_UPDATE_CATALOG_PROGRESS_BAR, m_EventListProgress);
	//}}AFX_DATA_MAP
}

/*---------------------------------------------------------------------------*/
void CatalogPage::GetFilterSortNumber ( _in_ int filter_index, _in_ int sort_index, 
									   _out_ XFILTER_FUNC_TYPE *filter_num, 
									   _out_ XSORT_FUNC_TYPE *sort_num  ) 
/*!<
  \Description:  
  \Parameters: 			   
	  \- 
  \Returns:  None
\*---------------------------------------------------------------------------*/
{

	CString filter_str, sort_str;
	const char *ptr_from;
	const char from_char[]="[";
	char str[10] ;
	char filter_number[5]={0};
	char sort_number[5]={0};
	int i;

	m_FilterBy.GetLBText( filter_index, filter_str );
	m_SortBy.GetLBText( sort_index, sort_str );

	ptr_from = strstr(filter_str.GetString (), from_char);
	strcpy_s (str,sizeof (str), ptr_from);
	i=0;
	while (str[i+1] != ']')
	{
		filter_number [i]=str[i+1];
		i++;
	}
	*filter_num = (XFILTER_FUNC_TYPE) atoi (filter_number);

	ptr_from = strstr(sort_str.GetString (), from_char);
	strcpy_s (str,sizeof (str), ptr_from);
	i=0;
	while (str[i+1] != ']')
	{
		sort_number [i]=str[i+1];
		i++;
	}
	*sort_num = (XSORT_FUNC_TYPE) atoi (sort_number);
	
}
/*---------------------------------------------------------------------------*/
BOOL CatalogPage::OnInitDialog ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	CDialog::OnInitDialog () ;

	char	filter[256] ;
	char	sort[256] ;
	int		index ;
	int		i ;
	PropsParser   parser ;

	index = 0 ;
	i = 0 ;

    for ( i = 0; i< NUM_DESTINATIONS; i++ )
    {
		m_ClientId[i] = theApp.GetClientId (i) ;
    }

	m_EventListCtrl = (CListCtrl*)GetDlgItem ( IDC_CATALOG_LIST ) ;
	m_comSort = (CComboBox*)GetDlgItem ( IDC_SORTBY ) ;
	m_comFilter = (CComboBox*)GetDlgItem ( IDC_FILTERBY ) ;
	DisplayTitles () ; 
	m_pImageList = new CImageList () ;
	m_pImageList->Create ( 16, 16, TRUE, 4, 4 ) ; 
	m_EventListCtrl->SetImageList ( m_pImageList, LVSIL_SMALL ) ; 
	  
	UpdateData ( FALSE ) ;

	//fill the filter combo box
	memset ( filter, 0, sizeof(filter) ) ;

    GetFilterName ( index, filter ) ;

	/* fill the sort combo box */
	index = 0 ;
	
	memset ( sort, 0, sizeof(sort) ) ;
	GetSortName ( index, sort ) ;
    
	m_comSort->SetCurSel (1) ;
	//AG@NDS: select E_XFILTER_EPG_ALL 
	//m_comFilter->SetCurSel (0) ;
	m_comFilter->SetCurSel (21) ;

	UpdateData ( FALSE ) ;

	for ( i = 0; i < MAX_PROPS_LIST; i++ )
	{
		catTitles[i] = 0 ;
	}

	m_columnsNum = 6 ; /* there are 6 initial values that are displayed */

	m_pushDisplay = false ;

	/*AG@NDS: workaround for parser issue. 
        don't generate new files until the parser will be corrected.
#ifdef XAPP_PROJECT_XTV6
	parser.writeDefineProps ( "x37props.txt", "E_XCATALOG_PROP" ) ;
#endif*/

	return TRUE ;
}

/*---------------------------------------------------------------------------*/
XSTATUS   CatalogPage::UpdateDataItem ( XUSHORT index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XCATHANDLE	cat_handle;
	XSTATUS		status ;

	/* the request is for a regular display - use xapp's catalog handle */
	if ( ! m_pushDisplay )  
	{
		XAPP_GetCatalog ( &cat_handle ) ;
	}

	else
	{
		#if !defined (PROJECT_WITHOUT_XPUSH)
		XAPP_PUSH_GetCatalog ( &cat_handle ) ;
		#endif
	}

    status = (m_ProgHandle[index])? m_EventList[index].UpdateFromCatalog ( cat_handle, m_ProgHandle[index] ) : XSTATUS_ERROR ; 

    /* status 0x0A is OK, it is caused by XPUSH. Same status means that the RPC is in Time Out situation.
	Nothing can be done for that now, courtesy of Dany K */
	if ( status == 0x0A )
		status = XSTATUS_OK ; 

	return status ;
}

/*---------------------------------------------------------------------------*/
XSTATUS   CatalogPage::DisplayDataItem ( XUSHORT index )
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS			status ;
	CTestApplApp	*pApp ;
	XDURATION		duration ;
	XULONG			icon_id ;
	CString			str ; 
	unsigned		h, m, s ;
	int				i = 0 ;

	pApp = (CTestApplApp*)AfxGetApp () ; 

	/* displays the event's information in the GUI */
	CEventData::DisplayEventOnListCtrl ( m_EventList[index],m_EventListCtrl, index ) ;

	/* display specific real duration */
	status = XAPP_CTLG_GetRealDuration ( index, &duration ) ; 
		
	duration = duration / 1000 ; /* duration in catalog is in milliseconds */
	h = duration / 3600 ;
	m = ( duration%3600 ) / 60 ;
	s = ( (duration % 3600 ) % 60 ) ;
	str.Format ( "%dh:%dm:%ds", h, m, s ) ;
	m_EventListCtrl->SetItemText ( index, 5, str ) ;

    icon_id = Icons_arr[i] ;
	i++ ;
	i = (7 == i) ? 0 : i ;
	m_pImageList->Replace ( index, pApp->LoadIcon(icon_id) ) ; 
	
    return status ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::Refresh ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS				status ; 
	XFILTER_FUNC_TYPE	filter_index, filter_num ; 
	XSORT_FUNC_TYPE		sort_index, sort_num ; 


	UpdateData () ; 

        //AG@NDS: Correct filter and sort. select by filter id and not by combobox index
	//filter = (XFILTER_FUNC_TYPE) m_FilterBy.GetCurSel () ;
	//sort =   (XSORT_FUNC_TYPE) m_SortBy.GetCurSel () ;
	filter_index =  m_FilterBy.GetCurSel () ;
	sort_index =  m_SortBy.GetCurSel () ;
	
	GetFilterSortNumber (filter_index, sort_index, &filter_num, &sort_num);
    
	status = XAPP_CTLG_SetFilterSort ( filter_num, sort_num ) ;

	m_Message = "Updating, please wait" ;
	UpdateData ( FALSE ) ;

    m_EventListCtrl->DeleteAllItems ();  	
	
	UpdateListData () ;
	DisplayListData () ;
	
	m_Message = "" ;
	UpdateData ( FALSE ) ;

}

/*---------------------------------------------------------------------------*/
BOOL CatalogPage::OnSetActive ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{   
	return TRUE ;
}

/*---------------------------------------------------------------------------*/
XULONG CatalogPage::GetMaxActualItems ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  curNumItems - the number of items in the catalog (with current filter)
\*---------------------------------------------------------------------------*/
{
	XSTATUS				status ;
	XFILTER_FUNC_TYPE	filter_index, filter_num ; 
	XSORT_FUNC_TYPE		sort_index, sort_num ; 
	XULONG				num_items ;
	XULONG				cur_num_items ; 
	XULONG index;					index ; 

	UpdateData () ; 

	cur_num_items = CATALOG_MENU_ENTRIES ;

	if ( ! m_pushDisplay )
	{
                //AG@NDS: Correct filter and sort. select by filter id and not combobox index
		//filter = (XFILTER_FUNC_TYPE) m_FilterBy.GetCurSel() ;
		//sort =   (XSORT_FUNC_TYPE) m_SortBy.GetCurSel() ;

		filter_index =  m_FilterBy.GetCurSel() ;
		sort_index =    m_SortBy.GetCurSel() ;
	
		GetFilterSortNumber (filter_index, sort_index, &filter_num, &sort_num);
	
		status = XAPP_CTLG_SetFilterSort ( filter_num, sort_num ) ;

		status = XAPP_CTLG_GetNumItems ( & num_items ) ;

		if ( num_items < cur_num_items ) 
		{
			cur_num_items = num_items ; 
		}

		for ( index = 0 ; index < cur_num_items ; ++index )
		{
			status = XAPP_CTLG_GetItem ( index , &(m_ProgHandle[index]) ) ;		
		}
    }

	/* displaying the push entries */
	else 
	{
#if !defined (PROJECT_WITHOUT_XPUSH)
		status = XAPP_PUSH_GetNumItems ( & num_items ) ;

		if ( num_items < cur_num_items ) 
		{
			cur_num_items = num_items ; 
		}

		for ( index = 0 ; index < cur_num_items ; ++index )
		{
			status = XAPP_PUSH_GetProgram ( index , &(m_ProgHandle[index]) ) ;		
		}
#else
	return 0 ; 
#endif
	}

	if ( status != XSTATUS_OK )
		return 0 ; 
	
	return cur_num_items ;  
}

/*---------------------------------------------------------------------------*/
XULONG CatalogPage::GetMaxItems ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{   
	XULONG cur_num ; 
	XULONG max_available  ;
	
	cur_num = GetMaxActualItems () ;  
	max_available = (cur_num >= CATALOG_MENU_ENTRIES) ?  CATALOG_MENU_ENTRIES : cur_num ;
	
	return max_available ; 
}

/*---------------------------------------------------------------------------*/
void CatalogPage::DisplaySpecificTitles ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	m_EventListCtrl->InsertColumn ( 0, "  Id",LVCFMT_LEFT, 70 ) ;
	m_EventListCtrl->InsertColumn ( 4, "Status",	LVCFMT_LEFT, 70 ) ;	
	m_EventListCtrl->InsertColumn ( 5, "Real Duration",	LVCFMT_LEFT, 70 ) ;	
}

/**********************************************************
***********************************************************/
BEGIN_MESSAGE_MAP(CatalogPage, CPropertyPage)
	//{{AFX_MSG_MAP(CatalogPage)
	ON_BN_CLICKED(IDC_REFRESH_CATALOG, OnRefreshCatalog)
	ON_BN_CLICKED(IDC_PLAYBACK_CATALOG, OnPlaybackCatalog)
	ON_BN_CLICKED(IDC_DELETE_CATALOG, OnDeleteCatalog)
	ON_BN_CLICKED(IDC_REWIND, OnRewind)
	ON_BN_CLICKED(IDC_FORWARD, OnForward)
	ON_BN_CLICKED(IDC_PAUSE, OnPause)
	ON_NOTIFY(NM_CLICK, IDC_CATALOG_LIST, OnClickCatalogList)
	ON_BN_CLICKED(IDC_PROPERTIES, OnProperties)
	ON_NOTIFY(NM_DBLCLK, IDC_CATALOG_LIST, OnDblclkCatalogList)
	ON_BN_CLICKED(IDC_STOPREC, OnStoprec)
	ON_BN_CLICKED(IDC_DELETEALL, OnDeleteall)
	ON_BN_CLICKED(IDC_RESUMERECORDING, OnResumeRecording)
	ON_BN_CLICKED(IDC_BUTTON1, OnConfigureDestClients)
	ON_BN_CLICKED(IDC_UPGRADE, OnUpgrade)
	ON_BN_CLICKED(IDC_DISPLAY_MODE, OnDisplayMode)
	ON_BN_CLICKED(IDC_DISPLAY_PUSH, OnDisplayPush)
	ON_BN_CLICKED(IDC_SAVE_PUSH_EVENT, OnSavePushEvent)
	ON_WM_PAINT()
	ON_BN_CLICKED(IDC_SAVE_PUSH, OnSavePushEvent)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/**********************************************************
***********************************************************/
/////////////////////////////////////////////////////////////////////////////
// CatalogPage message handlers

/*---------------------------------------------------------------------------*/
void CatalogPage::OnRefreshCatalog () 
/*!<
  \Description: Refreshes the catalog by re-load all the entries 
				of the catalog and display them
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	catTitles[0] = 1 ;
	m_Message  = "Please wait." ;
	UpdateData ( FALSE ) ;
	Refresh () ;
	m_Message = "" ; 
	UpdateData ( FALSE ) ;	
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnPlaybackCatalog () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{   
	XSTATUS status ;
	int cur_event = -1 ;
	XPROGRAM_ID prog_id ; 

	cur_event = m_EventListCtrl->GetSelectionMark () ;
	prog_id = m_EventList[cur_event].GetProgramId () ; 
	
	/* the selection should be between 0 and num items */
	if ( IsValidSelection(cur_event) )
	{
		status = XAPP_PLAY_Start ( prog_id, FILE_SPEED_NORMAL_PLAY, XPOSITION_OFFSET_START, 0 ) ;		
	}
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnDeleteCatalog () 
/*!<
  \Description: Delete the selected entry from the catalog
				by calling XCATALOG_CommitDeleteItem
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{   
	XSTATUS		status ;
	int			cur_event ;
	
	cur_event = m_EventListCtrl->GetSelectionMark () ;

	if ( cur_event != -1 )   
	{	
		status = XAPP_CTLG_DeleteItem ( m_ProgHandle[cur_event] ) ;		
	}
   
	if ( m_EventListCtrl->GetItemCount() > 0 )
	{	   
		m_EventListCtrl->SetSelectionMark (0) ;
	}
}

/*---------------------------------------------------------------------------*/
XSTATUS CatalogPage::PlayEvent ( XLONG speed )
/*!<
  \Description: Starts playback for the selected entry in tha catalog
  \Parameters: 			   
	  \- speed  - The speed to start the playback in
  \Returns:  status returned by XPVR_StartPlay
\*---------------------------------------------------------------------------*/
{	
	XSTATUS status ;
	int		cur_event ;
	
	cur_event = m_EventListCtrl->GetSelectionMark () ;	
	
	theApp.GetPVRFunctions()->StopLiveViewing () ;
	theApp.GetPVRFunctions()->StopPlayback () ;	
	
	_sleep (500) ;

	status = XAPP_PLAY_Start (  m_EventList[cur_event].GetProgramId() ,
								speed,
								XPOSITION_OFFSET_START,
								0 ) ; 

	return status ;
}


/*---------------------------------------------------------------------------*/
void CatalogPage::OnRewind () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	int cur_event ;

	cur_event = -1 ;

	if ( IsValidSelection(cur_event) )
	{	
		status = SetPlaybackSpeed ( FILE_SPEED_REWIND ) ;
	}
}


/*---------------------------------------------------------------------------*/
void CatalogPage::OnForward () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	int cur_event ;

	cur_event = -1;

	if ( IsValidSelection(cur_event) )
	{
		status = SetPlaybackSpeed ( FILE_SPEED_FAST_FORWARD ) ;
	}	
}


/*---------------------------------------------------------------------------*/
bool CatalogPage::IsValidSelection ( int &CurEvent )
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
   	bool valid ;

	valid = false ;

   	CurEvent = m_EventListCtrl->GetSelectionMark () ;
      
	if ( (CurEvent >= 0) && (CurEvent < m_EventListCtrl->GetItemCount()) )
	{
		valid = true ;
   	}
   	return valid ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnPause () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	int cur_event ;

	cur_event = -1;

	if ( IsValidSelection(cur_event) )
	{	
		status = SetPlaybackSpeed ( FILE_SPEED_PAUSE ) ;
	}
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnClickCatalogList ( NMHDR* pNMHDR, LRESULT* pResult ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	*pResult = 0 ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnProperties () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	int curr_sel ;

	UpdateData () ;

	if ( IsValidSelection(curr_sel) )
	{
		CCatalogItemProps *cProps = new CCatalogItemProps ( m_ProgHandle[curr_sel] ) ;
		cProps->DoModal () ;
		delete cProps ;
	}
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnDblclkCatalogList ( NMHDR* pNMHDR, LRESULT* pResult ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- pNMHDR
	  \- pResult
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	OnProperties () ;
	*pResult = 0 ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnStoprec () 
/*!<
  \Description: Stops the selected item's recording if it is currently recording
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{

	XSTATUS	status ;
	int		index ;
	
	index = m_EventListCtrl->GetSelectionMark () ;
		
	status = XAPP_CTLG_StopRecording ( m_ProgHandle[index] ) ; 
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnDeleteall () 
/*!<
  \Description: Deletes all the programs in the catalog by calling XCATALOG_DeleteAll
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	
	CDeleteConfirm del ;
	del.DoModal () ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnResumeRecording () 
/*!<
  \Description: Resumes the selected program in the catalog
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{	
	XSTATUS		status ;
	int			cur_event ;  
	XBOOL		do_commit ;
	
	cur_event = m_EventListCtrl->GetSelectionMark () ;  

	if ( cur_event == -1 )
		return ; 

	status = XAPP_CTLG_ResumeRecording ( m_ProgHandle[cur_event] ) ; 

	do_commit = (XBOOL) CheckConflicts ( m_ProgHandle[cur_event], XAPP_RCM_CLASH_TYPE_RECORDING ) ;

	status = XAPP_CTLG_FinishProcess ( m_ProgHandle[cur_event], do_commit ) ;
}


/*---------------------------------------------------------------------------*/
void CatalogPage::OnConfigureDestClients () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{

}

/*---------------------------------------------------------------------------*/
void CatalogPage::GetFilterName ( int index, char* filter )
/*!<
  \Description: Gets the filter name from xtv1_037.h according to the given index
  \Parameters: 			   
	  \- index
	  \- filter
  \Returns:  None
\*---------------------------------------------------------------------------*/
{	 	
	char		  prop_name [256] ;			
	PropsParser   parser ;

#ifdef XAPP_PROJECT_XTV6
	//AG@NDS: workaround for parser issue
        // don't generate file until the parser will be corrected
	//parser.writeDefineProps ("x37filter.txt", "E_XFILTER" ) ;
	writeFromFile ( m_comFilter, "x37filter.txt", prop_name  ) ;
#else
	parser.writeProps ( "xtv1_037.h", "x37props.txt", "XFILTER_FUNC_TYPE_", "XFILTER", "E_XFILTER_LAST", "," ) ;
	writeFromFile ( m_comFilter, "x37props.txt", prop_name  ) ;
#endif
	

	UpdateData ( FALSE ) ;	
}

/*---------------------------------------------------------------------------*/
void CatalogPage::GetSortName ( int index, char* sort )
/*!<
  \Description: Gets the sort name from xtv1_037.h according to the given index
  \Parameters: 			   
	  \- index
	  \- sort
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	char		  prop_name [256] ;			
	PropsParser   parser ;

#ifdef XAPP_PROJECT_XTV6
	//XTV6:  all defines in x37_gen.h and x37_proj.h instead of xtv1_037.h
	//AG@NDS: workaround for parser issue
        // don't generate file until thwe parser will be corrected
	//parser.writeDefineProps ( "x37sort.txt", "E_XSORT" ) ;
	writeFromFile ( m_comSort, "x37sort.txt", prop_name ) ;
#else
	parser.writeProps ( "xtv1_037.h", "x37props.txt", "XSORT_FUNC_TYPE_", "XSORT", "E_XSORT_LAST", "," ) ;
	writeFromFile ( m_comSort, "x37props.txt", prop_name ) ;
#endif
	
	

	UpdateData ( FALSE ) ;
	
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnUpgrade () 
/*!<
  \Description: Upgrades the selected program in the catalog
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{	
	XSTATUS		status;
	int			cur_event ;
	XBOOL 				do_commit ;
	XAPP_RCM_CLASH_TYPE book_type ; 

	cur_event = m_EventListCtrl->GetSelectionMark();
	   
	if ( cur_event == -1 )
		return ; 

	/* this function also performs downgrade */
	status = XAPP_CTLG_UpgradeReminder ( m_ProgHandle[cur_event], &book_type ) ; 


	do_commit = (XBOOL) CheckConflicts ( m_ProgHandle[cur_event], book_type ) ;
			
	if ( !do_commit )
	{
		status = XAPP_CTLG_RollbackUpgrade ( m_ProgHandle[cur_event], book_type ) ; 
	}
		
	status = XAPP_CTLG_FinishProcess (  m_ProgHandle[cur_event], do_commit ) ; 
}

/*---------------------------------------------------------------------------*/
bool CatalogPage::CheckConflicts ( XPROGHANDLE prog_handle, XAPP_RCM_CLASH_TYPE book_type )
/*!<
  \Description: 
  \Parameters: 			   
	  \- ProgHandle
	  \- bookType
  \Returns:  
\*---------------------------------------------------------------------------*/
{	
	XSTATUS		status ; 
	XBOOL		exists = XFALSE;
	bool		do_commit ; 
	
	
	do_commit = true;
	
	if ( theApp.GetAppWindow()->GetCheckDiskConflicts() == TRUE )
      	 
		status = XAPP_RCM_DiskBooking ( prog_handle, &exists ) ;
		
	if ( exists )
	{
		AfxMessageBox ( "There is insufficient disk place to book this recording" ) ;
		//status = XAPP_RCM_ReleaseConflictHandle ();//AG@NDS: done in XAPP_RCM_DiskBooking. NOT TESTED!
		do_commit = false;
		return do_commit;
	}
		
	if ( theApp.GetAppWindow()->GetCheckTunerConflicts() == TRUE )

      	status = XAPP_RCM_TunerBooking ( prog_handle, book_type, &exists ) ;
	
	/* If there is a conflict - open a conflict dialog to let the user take care of it */
	if ( exists )
	{
		//AG@NDS: begin conflict session was moved from engine
		status = XAPP_RCM_BeginConflictSession ( ) ;	
		OpenConflictDialog ( &do_commit ) ;
	}
	
	return (do_commit ) ; 
}


/*---------------------------------------------------------------------------*/
XSTATUS CatalogPage::SetPlaybackSpeed ( int speed )
/*!<
  \Description: Sets the speed of the playback to be the given speed 
				by calling XPVR_SetSpeed
  \Parameters: 			   
	  \- speed	-	The speed to be set to the current playback
  \Returns:  the status returned by XPVR_SetSpeed
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;

	status = XAPP_PLAY_SetSpeed ( speed ) ; 

	return status ; 
}

/*---------------------------------------------------------------------------*/
bool CatalogPage::ManageOneMinBefore ( _in_ XRCM_CONFLICT_HANDLE conf_handle )
/*!<
  \Description: Manages the one minute before conflict
  \Parameters: 			   
	  \- confHandle
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	bool	do_commit ;
	
	status = XAPP_RCM_OneMinuteBefore ( conf_handle ) ;

	if (status == X_OK)
	{
		OpenConflictDialog ( &do_commit ); 	
	}
	
	return true;
}

/*---------------------------------------------------------------------------*/
bool CatalogPage::ManageImmDisk ( XRCM_CONFLICT_HANDLE conf_handle )
/*!<
  \Description: Manages the one minute before conflict
  \Parameters: 			   
	  \- confHandle
  \Returns:  
\*---------------------------------------------------------------------------*/
{

	XSTATUS status ;
	bool	do_commit ;
	
	status = XAPP_RCM_DiskImmediate ( conf_handle ) ;

	if ( status == X_OK )
	{
		OpenConflictDialog ( &do_commit ) ; 
	}
	
	return true;
}

/*---------------------------------------------------------------------------*/
bool CatalogPage::writeFromFile ( CComboBox* combo, char* file_name, char* name )
/*!<
  \Description: 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	char buffer[256] = {0} ;
	FILE *fl ;
	int ch, i ;
	
	if ( ( fopen_s(&fl, file_name, "r"))!=0 )
		return false ;

	while ( (ch = getc(fl)) != EOF )  
	{
		memset ( buffer,0,sizeof(buffer) ) ;
		if ( ch != 88 ) /* all APIs must start with 'X' (88) */
			continue ;
		i = 0;
		buffer[i] = (char)ch ;
		while ( (ch = getc(fl)) != '\n' ) 
		{	
			i++ ;
			buffer[i] = (char)ch ;					
		}
		combo->AddString(buffer) ;		
	}
	return true ;
}


/*---------------------------------------------------------------------------*/
void CatalogPage::OnDisplayMode () 
/*!<
  \Description: Changes the display mode of the catalog. Activated on pressing the 
				Display Mode button. NOT IMPLEMENTED!!!!
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{

}

/*---------------------------------------------------------------------------*/
void CatalogPage::OpenConflictDialog ( _in_out_ bool * do_commit ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	ConflictDlg ConflDlg (this) ;

	*do_commit = true ; 

	ConflDlg.SetIsBook ( do_commit ) ;

	ConflDlg.DoModal () ; 
	
	XAPP_RCM_Close () ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnDisplayPush ( void ) 
/*!<
  \Description: Displays all the PUSH events that are currently in the catalog:
				Calls on Refresh, but the catalog handle that will be used is the 
				xapp push catalog handle.
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	m_pushDisplay = true ;

	Refresh () ;

	m_pushDisplay = false ;
}

/*---------------------------------------------------------------------------*/
void CatalogPage::OnSavePushEvent ( void ) 
/*!<
  \Description: Sets a PVOD event to be saved 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	int			cur_event ;
	XBOOL		is_push ;
	
	cur_event = m_EventListCtrl->GetSelectionMark();
	   
	if ( cur_event == -1 )
		return ; 
#if !defined (PROJECT_WITHOUT_XPUSH)
	status = XAPP_PUSH_SaveEvent ( m_ProgHandle[cur_event] ) ; 
#endif
}
