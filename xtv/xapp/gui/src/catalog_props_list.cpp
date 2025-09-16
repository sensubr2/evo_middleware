// catalog_props_list.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "catalog_props_list.h"
#include "catalog_hdr_props.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// catalog_props_list dialog

/*================================================================================*/
catalog_props_list::catalog_props_list(CWnd* pParent /*=NULL*/)
	: CDialog(catalog_props_list::IDD, pParent)
{
	//{{AFX_DATA_INIT(catalog_props_list)
	m_Title = _T("");
	m_Message = _T("");
	//}}AFX_DATA_INIT
}

/*================================================================================*/
void catalog_props_list::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(catalog_props_list)
	DDX_Control(pDX, IDC_PROPS_LIST, m_PropsList);
	DDX_Text(pDX, IDC_TITLE, m_Title);
	DDX_Text(pDX, IDC_MSG, m_Message);
	//}}AFX_DATA_MAP
}

/*================================================================================*/
BEGIN_MESSAGE_MAP(catalog_props_list, CDialog)
	//{{AFX_MSG_MAP(catalog_props_list)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// catalog_props_list message handlers

/*---------------------------------------------------------------------------*/
BOOL catalog_props_list::OnInitDialog ()
/*!<
  \Description: Inits the display change properties dialog
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	CDialog::OnInitDialog () ;

	writeProps () ;
	
	UpdateData () ;
	
	m_Title = "" ;
	m_Message = "Select properties to be added" ;
	
	UpdateData (FALSE) ;
	
	return TRUE;
}


/*---------------------------------------------------------------------------*/
void catalog_props_list::OnOK () 
/*!<
  \Description: Activated when pressing the OK button. 
                Closes the dialog and sets the display mode of the 
				catalog according to the chosen properties				
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{		
	int chosenProps[300] ;
	int count ;
	int list_num ;
	int i ;
	
	count = m_PropsList.GetCount () ;
	list_num = 0 ;

	/*copy chosen props into the array */
	for ( i = 0; i < count; i++ )
	{
		if ( m_PropsList.GetSel(i) > 0 )
		{	
			m_propsList[list_num] = i ;
			list_num++ ;
		}
    }


	m_propsList[list_num] = -1 ;

	//theApp.GetCatalogPage()->changeDisplayMode(chosenProps,listNum);
	
	CDialog::OnOK () ; 
}

/*---------------------------------------------------------------------------*/
void catalog_props_list::OnCancel () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{	
	CDialog::OnCancel () ;
}


/*---------------------------------------------------------------------------*/
void catalog_props_list::writeProps ()
/*!<
  \Description: Writes the properties in the dialog
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	m_PropsList.AddString("E_XCATALOG_PROP_PROGRAM_ID");
	m_PropsList.AddString("E_XCATALOG_PROP_LOCATOR_EVENT");
	m_PropsList.AddString("E_XCATALOG_PROP_START_TIME"); 
	m_PropsList.AddString("E_XCATALOG_PROP_DURATION"); 
	m_PropsList.AddString("E_XCATALOG_PROP_START_TIME_EXTENSION");
	m_PropsList.AddString("E_XCATALOG_PROP_END_TIME_EXTENSION");
	m_PropsList.AddString("E_XCATALOG_PROP_TEMP_REX");
	m_PropsList.AddString("E_XCATALOG_PROP_RECORD_TIME");
	m_PropsList.AddString("E_XCATALOG_PROP_DURATION_REAL"); 
	m_PropsList.AddString("E_XCATALOG_PROP_EIT_START_OFFSET");  
	m_PropsList.AddString("E_XCATALOG_PROP_EIT_END_OFFSET");
	m_PropsList.AddString("E_XCATALOG_PROP_LOCAL_START_TIME"); 
	m_PropsList.AddString("E_XCATALOG_PROP_LOCAL_RECORD_TIME"); 
	m_PropsList.AddString("E_XCATALOG_PROP_EVENT_STATUS");
	m_PropsList.AddString("E_XCATALOG_PROP_RECORD_REASON"); 
	m_PropsList.AddString("E_XCATALOG_PROP_PRIORITY"); 
	m_PropsList.AddString("E_XCATALOG_PROP_BOOKING_CLIENT_ID");
	m_PropsList.AddString("E_XCATALOG_PROP_CLIENT_BITS"); 
	m_PropsList.AddString("E_XCATALOG_PROP_PROGRAM_SIZE_KB"); 
	m_PropsList.AddString("E_XCATALOG_PROP_DISK_QUOTA_ID"); 
	m_PropsList.AddString("E_XCATALOG_PROP_COPY"); 
	m_PropsList.AddString("E_XCATALOG_PROP_COPY_INDEX");
	m_PropsList.AddString("E_XCATALOG_PROP_COPIED"); 
	m_PropsList.AddString("E_XCATALOG_PROP_VIEWED"); 
	m_PropsList.AddString("E_XCATALOG_PROP_KEEP"); 
	m_PropsList.AddString("E_XCATALOG_PROP_TAPING_ALLOWED");
	m_PropsList.AddString("E_XCATALOG_PROP_CA_VIEWED"); 
	m_PropsList.AddString("E_XCATALOG_PROP_SCHEDULE_CHANGED");
	m_PropsList.AddString("E_XCATALOG_PROP_CANCELLED"); 
	m_PropsList.AddString("E_XCATALOG_PROP_PLAYING"); 
	m_PropsList.AddString("E_XCATALOG_PROP_DISAPPEARED ");
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_RECORD"); 
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_FOREGROUND ");
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_REMIND ");
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD ");
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_LINK ");
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_RESUME ");
	m_PropsList.AddString("E_XCATALOG_PROP_EVENT_NAME ");
	m_PropsList.AddString("E_XCATALOG_PROP_EXT_EVENT_DESCR ");
	m_PropsList.AddString("E_XCATALOG_PROP_LOGICAL_CHANNEL ");
	m_PropsList.AddString("E_XCATALOG_PROP_CHANNEL_NAME ");
	m_PropsList.AddString("E_XCATALOG_PROP_SHOW_ITEM ");
	m_PropsList.AddString("E_XCATALOG_PROP_INFO_NAME ");
	m_PropsList.AddString("E_XCATALOG_PROP_LAST_POSITION"); 
	m_PropsList.AddString("E_XCATALOG_PROP_IS_EVENT_TRACKED"); 
	m_PropsList.AddString("E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE ");
	m_PropsList.AddString("E_XCATALOG_PROP_REMINDER_SHOWN ");
	m_PropsList.AddString("E_XCATALOG_PROP_IPPV ");
	m_PropsList.AddString("E_XCATALOG_PROP_OPPV ");
	m_PropsList.AddString("E_XCATALOG_PROP_CA_SERV_DATA ");
	m_PropsList.AddString("E_XCATALOG_PROP_CA_SERV_DATA_LENGTH ");
	m_PropsList.AddString("E_XCATALOG_PROP_RENTAL_PERIOD ");
	m_PropsList.AddString("E_XCATALOG_PROP_EXPIRATION_TIME ");
	m_PropsList.AddString("E_XCATALOG_PROP_PURCHASE_PACKETS ");
	m_PropsList.AddString("E_XCATALOG_PROP_PURCHASE_PACKET_VALID ");
	m_PropsList.AddString("E_XCATALOG_PROP_MULTI_PART ");
	m_PropsList.AddString("E_XCATALOG_PROP_TEMP ");
	m_PropsList.AddString("E_XCATALOG_PROP_MANUAL_RECORD ");
	m_PropsList.AddString("E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY ");
	m_PropsList.AddString("E_XCATALOG_PROP_REVIEW_BUFFER ");
	m_PropsList.AddString("E_XCATALOG_PROP_SAVE_FROM_RB ");
	m_PropsList.AddString("E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT ");
	m_PropsList.AddString("E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE ");
	m_PropsList.AddString("E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE ");
	m_PropsList.AddString("E_XCATALOG_PROP_ADDED_AS_LINKED ");
	m_PropsList.AddString("E_XCATALOG_PROP_LINK_ID ");
	m_PropsList.AddString("E_XCATALOG_PROP_REASON_TEXT"); 
	m_PropsList.AddString("E_XCATALOG_PROP_STRATEGY_SERIES ");
	m_PropsList.AddString("E_XCATALOG_PROP_PARENTAL_LOCK ");
	m_PropsList.AddString("E_XCATALOG_PROP_RADIO_SERVICE ");
	m_PropsList.AddString("E_XCATALOG_PROP_HISTORY_STATE ");
	m_PropsList.AddString("E_XCATALOG_PROP_STREAM_ENCODING_TYPE ");
	m_PropsList.AddString("E_XCATALOG_PROP_STREAM_DEFINITION_TYPE ");
	m_PropsList.AddString("E_XCATALOG_PROP_EVENT_NAME_EXTENDED ");
	m_PropsList.AddString("E_XCATALOG_PROP_CHANNEL_NAME_EXTENDED ");
	m_PropsList.AddString("E_XCATALOG_PROP_EXT_EVENT_DESCR_EXTENDED ");
	m_PropsList.AddString("E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY ");
	m_PropsList.AddString("E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY ");
	m_PropsList.AddString("E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY");
	m_PropsList.AddString("E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME");
	m_PropsList.AddString("E_XCATALOG_PROP_UCRID");    
	m_PropsList.AddString("E_XCATALOG_PROP_PLANNER_FLAGS");
	m_PropsList.AddString("E_XCATALOG_PROP_SIGNUP_HANDLE_ID");  
	m_PropsList.AddString("E_XCATALOG_PROP_SIGNUP_HANDLE_ROW"); 
	m_PropsList.AddString("E_XCATALOG_PROP_BOOKING_TYPE");     
	m_PropsList.AddString("E_XCATALOG_PROP_SCHEDULED_START_OFFSET");
	m_PropsList.AddString("E_XCATALOG_PROP_SCHEDULED_END_OFFSET");  
	m_PropsList.AddString("E_XCATALOG_PROP_IS_DELETED");           
	m_PropsList.AddString("E_XCATALOG_PROP_IS_RECORD_LED_ON");
	m_PropsList.AddString("E_XCATALOG_PROP_IS_ENABLE_GT_USE");      
	m_PropsList.AddString("E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE");
	m_PropsList.AddString("E_XCATALOG_PROP_EXPIRATION_POLICY");        
	m_PropsList.AddString("E_XCATALOG_PROP_XPUSH_BITS");               
	m_PropsList.AddString("E_XCATALOG_PROP_PVOD_EXPIRATION_TIME");
	m_PropsList.AddString("E_XCATALOG_PROP_RATING");							  
	m_PropsList.AddString("E_XCATALOG_PROP_GENRE");										  
	m_PropsList.AddString("E_XCATALOG_PROP_VIDEO_PLUS_CODE");										  
	m_PropsList.AddString("E_XCATALOG_PROP_SPECIAL_MSG");								
	m_PropsList.AddString("E_XCATALOG_PROP_SERIES_ID");						  
	m_PropsList.AddString("E_XCATALOG_PROP_PARENT_EVENT_VALID");										  		
	m_PropsList.AddString("E_XCATALOG_PROP_PARENT_CHANNEL_KEY");								  		
	m_PropsList.AddString("E_XCATALOG_PROP_BUY_WIN_START");										  		
	m_PropsList.AddString("E_XCATALOG_PROP_BUY_WIN_END");										  		
	m_PropsList.AddString("E_XCATALOG_PROP_WIN_PRICE");										  
	m_PropsList.AddString("E_XCATALOG_PROP_FECM_ID");
	m_PropsList.AddString("E_XCATALOG_PROP_FLAGS");										  
	m_PropsList.AddString("E_XCATALOG_PROP_CA_FLAGS");
	m_PropsList.AddString("E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME");
	m_PropsList.AddString("E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW");
	m_PropsList.AddString("E_XCATALOG_PROP_TRAILER_DURATION");
	m_PropsList.AddString("E_XCATALOG_PROP_XPUSH_PRIORITY");
}


/*---------------------------------------------------------------------------*/
void catalog_props_list::SetPropsList ( int * props_list )
/*!<
  \Description: Inits the display change properties dialog
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	m_propsList = props_list ;
}

