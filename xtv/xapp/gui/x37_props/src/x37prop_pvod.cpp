// catalogitemprops.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "x37prop_pvod.h"
#include "props_parser.h"
#include "testappl_dlg.h"
#include "catalog_hdr_props.h"

#include <time.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CCatalogItemProps dialog

/*---------------------------------------------------------------------------*/
CCatalogItemProps::CCatalogItemProps(CWnd* pParent /*=NULL*/)
	: CDialog(CCatalogItemProps::IDD)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	//{{AFX_DATA_INIT(CCatalogItemProps)
	m_Value = _T("");
	m_Property_type = _T("");
	//}}AFX_DATA_INIT
}

/*---------------------------------------------------------------------------*/
CCatalogItemProps::CCatalogItemProps(XPROGHANDLE ProgHandle, CWnd* pParent /*=NULL*/)
	: CDialog(CCatalogItemProps::IDD, pParent)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_ProgHandle = ProgHandle;
	m_Changed = FALSE;
}

/*---------------------------------------------------------------------------*/
void CCatalogItemProps::DoDataExchange(CDataExchange* pDX)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CCatalogItemProps)
	DDX_Control(pDX, IDC_PROPERTY, m_PropertyList);
	DDX_Text(pDX, IDC_VALUE, m_Value);
	DDX_Text(pDX, IDC_PROP_TYPE, m_Property_type);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CCatalogItemProps, CDialog)
	//{{AFX_MSG_MAP(CCatalogItemProps)
	ON_CBN_SELCHANGE(IDC_PROPERTY, OnSelchangeProperty)
	ON_BN_CLICKED(IDC_SAVE, OnSave)
	ON_EN_CHANGE(IDC_VALUE, OnChangeValue)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/*---------------------------------------------------------------------------*/
BOOL CCatalogItemProps::OnInitDialog()
/*!<
  \Description: Initializes the catalog item properties dialog: writes all the	
				properties from x37_prop.h in the properties combo box
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CDialog::OnInitDialog();
	int dest;

	dest = theApp.GetAppWindow()->GetDestination();

	XAPP_GetCatalog ( &m_CatHandle ) ;

#ifdef XAPP_PROJECT_XTV6
	writeFromFile ( &m_PropertyList, "x37props.txt" ) ;
#else


	m_PropertyList.AddString("E_XCATALOG_PROP_PROGRAM_ID");
	m_PropertyList.AddString("E_XCATALOG_PROP_LOCATOR_EVENT");
	m_PropertyList.AddString("E_XCATALOG_PROP_START_TIME"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_DURATION"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_START_TIME_EXTENSION");
	m_PropertyList.AddString("E_XCATALOG_PROP_END_TIME_EXTENSION");
	m_PropertyList.AddString("E_XCATALOG_PROP_TEMP_REX");
	m_PropertyList.AddString("E_XCATALOG_PROP_RECORD_TIME");
	m_PropertyList.AddString("E_XCATALOG_PROP_DURATION_REAL"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_EIT_START_OFFSET");  
	m_PropertyList.AddString("E_XCATALOG_PROP_EIT_END_OFFSET");
	m_PropertyList.AddString("E_XCATALOG_PROP_LOCAL_START_TIME"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_LOCAL_RECORD_TIME"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_EVENT_STATUS");
	m_PropertyList.AddString("E_XCATALOG_PROP_RECORD_REASON"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_PRIORITY"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_BOOKING_CLIENT_ID");
	m_PropertyList.AddString("E_XCATALOG_PROP_CLIENT_BITS"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_PROGRAM_SIZE_KB"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_DISK_QUOTA_ID"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_COPY"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_COPY_INDEX");
	m_PropertyList.AddString("E_XCATALOG_PROP_COPIED"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_VIEWED"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_KEEP"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_TAPING_ALLOWED");
	m_PropertyList.AddString("E_XCATALOG_PROP_CA_VIEWED"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_SCHEDULE_CHANGED");
	m_PropertyList.AddString("E_XCATALOG_PROP_CANCELLED"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_PLAYING"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_DISAPPEARED ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_RECORD"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_FOREGROUND ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_REMIND ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_LINK ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_RESUME ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EVENT_NAME ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EXT_EVENT_DESCR ");
	m_PropertyList.AddString("E_XCATALOG_PROP_LOGICAL_CHANNEL ");
	m_PropertyList.AddString("E_XCATALOG_PROP_CHANNEL_NAME ");
	m_PropertyList.AddString("E_XCATALOG_PROP_SHOW_ITEM ");
	m_PropertyList.AddString("E_XCATALOG_PROP_INFO_NAME ");
	m_PropertyList.AddString("E_XCATALOG_PROP_LAST_POSITION"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_IS_EVENT_TRACKED"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE ");
	m_PropertyList.AddString("E_XCATALOG_PROP_REMINDER_SHOWN ");
	m_PropertyList.AddString("E_XCATALOG_PROP_IPPV ");
	m_PropertyList.AddString("E_XCATALOG_PROP_OPPV ");
	m_PropertyList.AddString("E_XCATALOG_PROP_CA_SERV_DATA ");
	m_PropertyList.AddString("E_XCATALOG_PROP_CA_SERV_DATA_LENGTH ");
	m_PropertyList.AddString("E_XCATALOG_PROP_RENTAL_PERIOD ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EXPIRATION_TIME ");
	m_PropertyList.AddString("E_XCATALOG_PROP_PURCHASE_PACKETS ");
	m_PropertyList.AddString("E_XCATALOG_PROP_PURCHASE_PACKET_VALID ");
	m_PropertyList.AddString("E_XCATALOG_PROP_MULTI_PART ");
	m_PropertyList.AddString("E_XCATALOG_PROP_TEMP ");
	m_PropertyList.AddString("E_XCATALOG_PROP_MANUAL_RECORD ");
	m_PropertyList.AddString("E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY ");
	m_PropertyList.AddString("E_XCATALOG_PROP_REVIEW_BUFFER ");
	m_PropertyList.AddString("E_XCATALOG_PROP_SAVE_FROM_RB ");
	m_PropertyList.AddString("E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE ");
	m_PropertyList.AddString("E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_ADDED_AS_LINKED ");
	m_PropertyList.AddString("E_XCATALOG_PROP_LINK_ID ");
	m_PropertyList.AddString("E_XCATALOG_PROP_REASON_TEXT"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_STRATEGY_SERIES ");
	m_PropertyList.AddString("E_XCATALOG_PROP_PARENTAL_LOCK ");
	m_PropertyList.AddString("E_XCATALOG_PROP_RADIO_SERVICE ");
	m_PropertyList.AddString("E_XCATALOG_PROP_HISTORY_STATE ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STREAM_ENCODING_TYPE ");
	m_PropertyList.AddString("E_XCATALOG_PROP_STREAM_DEFINITION_TYPE ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EVENT_NAME_EXTENDED ");
	m_PropertyList.AddString("E_XCATALOG_PROP_CHANNEL_NAME_EXTENDED ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EXT_EVENT_DESCR_EXTENDED ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY ");
	m_PropertyList.AddString("E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY ");
	m_PropertyList.AddString("E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY");
	m_PropertyList.AddString("E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME");
	m_PropertyList.AddString("E_XCATALOG_PROP_UCRID");
	m_PropertyList.AddString("E_XCATALOG_PROP_PLANNER_FLAGS");
	m_PropertyList.AddString("E_XCATALOG_PROP_SIGNUP_HANDLE_ID");
	m_PropertyList.AddString("E_XCATALOG_PROP_SIGNUP_HANDLE_ROW"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_BOOKING_TYPE");
	m_PropertyList.AddString("E_XCATALOG_PROP_SCHEDULED_START_OFFSET");
	m_PropertyList.AddString("E_XCATALOG_PROP_SCHEDULED_END_OFFSET");
	m_PropertyList.AddString("E_XCATALOG_PROP_IS_DELETED"); 
	m_PropertyList.AddString("E_XCATALOG_PROP_IS_RECORD_LED_ON");
	m_PropertyList.AddString("E_XCATALOG_PROP_IS_ENABLE_GT_USE");
	m_PropertyList.AddString("E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE");
	m_PropertyList.AddString("E_XCATALOG_PROP_EXPIRATION_POLICY");
	m_PropertyList.AddString("E_XCATALOG_PROP_XPUSH_BITS");
	m_PropertyList.AddString("E_XCATALOG_PROP_PVOD_EXPIRATION_TIME");
	m_PropertyList.AddString("E_XCATALOG_PROP_RATING");							  
	m_PropertyList.AddString("E_XCATALOG_PROP_GENRE");										  
	m_PropertyList.AddString("E_XCATALOG_PROP_VIDEO_PLUS_CODE");										  
	m_PropertyList.AddString("E_XCATALOG_PROP_SPECIAL_MSG");								
	m_PropertyList.AddString("E_XCATALOG_PROP_SERIES_ID");						  
	m_PropertyList.AddString("E_XCATALOG_PROP_PARENT_EVENT_VALID");										  		
	m_PropertyList.AddString("E_XCATALOG_PROP_PARENT_CHANNEL_KEY");								  		
	m_PropertyList.AddString("E_XCATALOG_PROP_BUY_WIN_START");										  		
	m_PropertyList.AddString("E_XCATALOG_PROP_BUY_WIN_END");										  		
	m_PropertyList.AddString("E_XCATALOG_PROP_WIN_PRICE");										  
	m_PropertyList.AddString("E_XCATALOG_PROP_FECM_ID");
	m_PropertyList.AddString("E_XCATALOG_PROP_FLAGS");										  
	m_PropertyList.AddString("E_XCATALOG_PROP_CA_FLAGS");
	m_PropertyList.AddString("E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME");
	m_PropertyList.AddString("E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW");
	m_PropertyList.AddString("E_XCATALOG_PROP_TRAILER_DURATION");
	m_PropertyList.AddString("E_XCATALOG_PROP_XPUSH_PRIORITY");

#endif

	UpdateData(FALSE);
	return TRUE;
}

/*---------------------------------------------------------------------------*/
bool CCatalogItemProps::writeFromFile ( CComboBox* combo, char* file_name )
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
	
	if ( ( fopen_s(&fl,file_name, "r"))!=0 )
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

/////////////////////////////////////////////////////////////////////////////
// CCatalogItemProps message handlers

/*---------------------------------------------------------------------------*/
void CCatalogItemProps::OnSelchangeProperty() 
/*!<
  \Description: Acts on selecting a propery from the combo box: loads the value of that 
				property and updates it in the value field. 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	UpdateData();
	if (m_Changed)
	{
		OnSave();
	}
	//m_Value = UpdateValue(GetPropCode(m_PropertyList.GetCurSel()));	
	m_Value = UpdateValue(m_PropertyList.GetCurSel());	
	m_Changed = FALSE;
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CCatalogItemProps::OnSave() 
/*!<
  \Description: Saves the property written in the value text field to the chosen
				property.				
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CString prop_str;
	const char *ptr_from;
	const char from_char[]="[";
	char str[10] ;
	char prop_number[5]={0};
	int i, prop_num;

	if (m_Changed)
	{
		UpdateData();
		//if (SaveValue(GetPropCode(m_PropertyList.GetCurSel()))!=XSTATUS_OK)
		m_PropertyList.GetLBText( m_PropertyList.GetCurSel(), prop_str );
		ptr_from = strstr(prop_str.GetString (), from_char);
		strcpy_s (str,sizeof (str), ptr_from);
		i=0;
		while (str[i+1] != ']')
		{
			prop_number [i]=str[i+1];
			i++;
		}
		prop_num = atoi (prop_number);

		if (SaveValue(prop_num)!=XSTATUS_OK)
			AfxMessageBox("Couldn't save property!",MB_OK,0);
		else
			m_Changed = FALSE;
	}
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveValue ( int prop )
/*!<
  \Description: Saves the value in the value field to the given catalog property
  \Parameters: 			   
	  \- prop	-	The property to be saved
  \Returns: XSTATUS_OK - if the save call returned OK, 
			XSTATUS_ERROR  - otherwise
\*---------------------------------------------------------------------------*/
{
    XPROP_TYPE		prop_type ;
	XUSHORT			num_items ;
	XSTATUS			status ;

	UpdateData () ;

	switch ( prop )
	{		
	
	/*types that are currently not supported, and cause assert*/	  
	case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
	case E_XCATALOG_PROP_LOCAL_RECORD_TIME:	
	case E_XCATALOG_PROP_MULTI_PART:
	case E_XCATALOG_PROP_REASON_TEXT:
	  return XFALSE ;
	
	/* as for boolean properties, XCATALOG_GetPropertyInfo is not working in any version before DD, get prop bool imediatelly */
	case E_XCATALOG_PROP_COPY:
	case E_XCATALOG_PROP_COPIED:
	case E_XCATALOG_PROP_VIEWED:
	case E_XCATALOG_PROP_KEEP:
	case E_XCATALOG_PROP_TAPING_ALLOWED:
	case E_XCATALOG_PROP_CA_VIEWED:
	case E_XCATALOG_PROP_SCHEDULE_CHANGED:
	case E_XCATALOG_PROP_CANCELLED:
	case E_XCATALOG_PROP_PLAYING:
	case E_XCATALOG_PROP_DISAPPEARED:
	case E_XCATALOG_PROP_STRATEGY_RECORD:
	case E_XCATALOG_PROP_STRATEGY_REMIND:
	case E_XCATALOG_PROP_STRATEGY_LINK:
	case E_XCATALOG_PROP_STRATEGY_RESUME:
	case E_XCATALOG_PROP_IPPV:
	case E_XCATALOG_PROP_OPPV:
	case E_XCATALOG_PROP_TEMP:
	case E_XCATALOG_PROP_MANUAL_RECORD:
	case E_XCATALOG_PROP_REVIEW_BUFFER:
	case E_XCATALOG_PROP_SAVE_FROM_RB:
	case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:
	case E_XCATALOG_PROP_STRATEGY_SERIES:
	case E_XCATALOG_PROP_PARENTAL_LOCK:
	case E_XCATALOG_PROP_RADIO_SERVICE:
//TODO: JU@NDS to decide about this file
	//case E_XCATALOG_PROP_PARENT_EVENT_VALID:
		return SaveBool ( m_Value, prop ) ;	
	}

	switch(prop)
	{    
		case E_XCATALOG_PROP_LOCATOR_EVENT:
		case E_XCATALOG_PROP_EXT_EVENT_DESCR:
	    case E_XCATALOG_PROP_CA_SERV_DATA:
	    case E_XCATALOG_PROP_PURCHASE_PACKETS:
			return SaveData ( m_Value, prop ) ;	
	}
	
	XAPP_CTLG_GetPropertyInfo ( prop, &num_items, &prop_type ) ;
	
	switch ( prop_type ) 
	{		
	case E_XPROP_TYPE_ULONG:
		return SaveUNum ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_LONG:
		return SaveUNum ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_USHORT:
		return SaveShort ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_SHORT:
		return SaveShort ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_UCHAR:
		return SaveChar ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_CHAR:
		return SaveChar ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_STRING:
		return SaveString ( m_Value, prop ) ;
			
	case E_XPROP_TYPE_BOOLEAN:
		return SaveBool ( m_Value, prop ) ;
	
	default:
		return XSTATUS_ERROR ;
	}	
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::UpdateValue ( int prop )
/*!<
  \Description: 
  \Parameters: 			   
	  \- prop
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	XPROP_TYPE	prop_type ;
	XUSHORT		num_items ;
	int			dest ;
	CString		logStr ;
	CString prop_str;
	const char *ptr_from;
	const char from_char[]="[";
	char str[10] ;
	char prop_number[5]={0};
	XCATALOG_PROP prop_num;
	int i;
	XDATA         * data_val;
        XBOOL         * bool_val;
        XUCHAR        * string_val;
        XULONG        * number_val;

	dest = theApp.GetAppWindow()->GetDestination();

	//AG@NDS: get property info according to property-id and not dropdown index
	m_PropertyList.GetLBText (prop, prop_str);
	ptr_from = strstr(prop_str.GetString (), from_char);
	strcpy_s (str,sizeof (str),ptr_from);
	i=0;
	while (str[i+1] != ']')
	{
		prop_number [i]=str[i+1];
		i++;
	}
	prop_num = atoi (prop_number);

	status= XAPP_CTLG_GetPropertyInfo (prop_num , &num_items , & prop_type ) ;

	switch (prop_type)
	{
		case E_XPROP_TYPE_ULONG:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_ULONG";
				return GetUNum(prop_num);
			}
		case E_XPROP_TYPE_LONG:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_LONG";
				return GetUNum(prop_num);
			}
		case E_XPROP_TYPE_USHORT:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_USHORT";
				return GetUShort(prop_num);
			}
		case E_XPROP_TYPE_SHORT:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_SHORT";
				return GetShort(prop_num);
			}
		case E_XPROP_TYPE_UCHAR:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_UCHAR";
				return GetChar(prop_num);
			}
		case E_XPROP_TYPE_CHAR:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_CHAR";
				return GetChar(prop_num);
			}
		case E_XPROP_TYPE_STRING:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_STRING";
				return GetString(prop_num);
			}
		case E_XPROP_TYPE_BOOLEAN:
			{
				m_Property_type = "Property type: E_XPROP_TYPE_BOOLEAN";
				return GetBool(prop_num);
			}
		default:
			{
				m_Property_type = "Unknown type";
				return "unknown!";
			}
	}

}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetPrivateData ( void )
/*!<
  \Description: Calls XCATALOG_GetPropData with the program handle currently 
				marked in the catalog dialog.
  \Parameters: 			   
	  \- None
  \Returns: The value returned by XCATALOG_GetPropData in a string representation
\*---------------------------------------------------------------------------*/
{
	return "";
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetNum ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropNumber with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropNumber in a string representation.
\*---------------------------------------------------------------------------*/
{
	XULONG	lval ;
	CString str ;		
	
	int status = XAPP_CTLG_GetPropNumber ( m_ProgHandle, prop, &lval ) ;
		
	str.Format ( "%ld",lval ) ;
	return str ;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetBool ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropBool with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropBool in a string representation. 
\*---------------------------------------------------------------------------*/
{
	XBOOL	bol ;
	CString str ;	
	
	int status = XAPP_CTLG_GetPropBool ( m_ProgHandle, prop, &bol ) ;
		
	if ( bol == XTRUE )
		str.Format ("XTRUE") ;
	else
		str.Format ("XFALSE") ;
	return str ;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetString ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropString with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropString in a string representation. 
\*---------------------------------------------------------------------------*/
{
	char	str[1000] ;
	CString c_str ;	
	
	int status = XAPP_CTLG_GetPropString ( m_ProgHandle, prop, (unsigned char*)&str ) ;
		
	c_str.Format ( "%s",str ) ;
	return c_str ;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetUNum ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropNumber with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropNumber in a string representation. 
\*---------------------------------------------------------------------------*/
{
	XULONG	lval ;
	CString str ;

	int status = XAPP_CTLG_GetPropNumber ( m_ProgHandle, prop, &lval ) ;
		
	str.Format ( "%lu",lval ) ;
	return str ;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetShort ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropNumber with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropNumber in a string representation. 
\*---------------------------------------------------------------------------*/
{
	XULONG  lval ;
	CString str ;	
	
	int status = XAPP_CTLG_GetPropNumber ( m_ProgHandle, prop, &lval ) ;
		
	str.Format ( "%d",(int)((short)lval) ) ;
	return str ;
}
/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetUShort ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropNumber with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropNumber in a string representation. 
\*---------------------------------------------------------------------------*/
{
	XULONG  lval ;
	CString str ;	
	
	int status = XAPP_CTLG_GetPropNumberUSHORT ( m_ProgHandle, prop, (XUSHORT*)&lval ) ;

	str.Format ( "%d",(int)((short)lval) ) ;
	return str ;
}
/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetChar ( int prop )
/*!<
  \Description: Calls XCATALOG_GetPropNumber with the given prop
  \Parameters: 			   
	  \- prop	-	The property to get its' value
  \Returns: the value returned by XCATALOG_GetPropNumber in a string representation. 
\*---------------------------------------------------------------------------*/
{
	XULONG	lval ;
	CString str ;	
	XSTATUS status ;
	
	status = XAPP_CTLG_GetPropNumberUCHAR ( m_ProgHandle, prop, (XUCHAR*)&lval ) ;
	   
	str.Format ( "%d", (int)((char)lval)) ;
	return str ;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetData ( int prop )
/*!<
  \Description: 
  \Parameters: 			   
	  \- prop - The property to get its' value
  \Returns: The data value in a string representation 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	XDATA		data ;
	XPROP_TYPE	prop_type ;
	CString		str ;	
    XUCHAR		data_buffer[256] ;

	data.length = 256 ;
	data.data = data_buffer ; 
	   	
	/* get the length of the property */
	status = XAPP_CTLG_GetPropertyInfo ( prop, &data.length, &prop_type ) ;	
		
	/* check that the length is positive, otherwise don't bother */
	if (data.length <= 0)
	{
		str = "";
		return str;
	}

	/* allocate memory according to the type of the property */
	switch(prop_type)
	{
	case E_XPROP_TYPE_ULONG:      /* unsigned long (4 bytes) */
	case E_XPROP_TYPE_LONG:       /* signed long (4 bytes) */
		//data.data = (unsigned char*)malloc((data.length*sizeof(XULONG))+1);
		break;

	case E_XPROP_TYPE_USHORT:     /* unsigned short (2 bytes) */
	case E_XPROP_TYPE_SHORT:      /* signed short (2 bytes) */
		//data.data = (unsigned char*)malloc((data.length*sizeof(XUSHORT))+1);
		break;

	case E_XPROP_TYPE_UCHAR:      /* unsigned char (1 byte) */
	case E_XPROP_TYPE_CHAR:       /* signed char (1 byte) */
	case E_XPROP_TYPE_STRING:     /* null-terminated string */
	default:
		//data.data = (unsigned char*)malloc(data.length+1);
		break;
	}

	/* get the data */
	status = XAPP_CTLG_GetPropData ( m_ProgHandle, prop, &data ) ;
	   
	if (status != XSTATUS_OK)
		return "";

	if (data.length <= 0 )
		return "";
	/* format output string according to the type of the property */
	switch(prop_type)
	{
	case E_XPROP_TYPE_ULONG:      /* unsigned long (4 bytes) */
		str.Format("%l",(unsigned long)*data.data);
		break;
	case E_XPROP_TYPE_LONG:       /* signed long (4 bytes) */
		str.Format("%u",(long)*data.data);
		break;

	case E_XPROP_TYPE_USHORT:     /* unsigned short (2 bytes) */
		str.Format("%u",(unsigned)((unsigned short)*data.data));
		break;
	case E_XPROP_TYPE_SHORT:      /* signed short (2 bytes) */
		str.Format("%d",(signed)((short)*data.data));
		break;

	case E_XPROP_TYPE_UCHAR:      /* unsigned char (1 byte) */
	case E_XPROP_TYPE_CHAR:       /* signed char (1 byte) */
		str.Format("%c",*data.data);
		break;

	case E_XPROP_TYPE_STRING:     /* null-terminated string */
	default:
		str.Format("%-*s",data.length,data.data);
	}
	//free(data.data);
	return str;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetLocator(int prop)
/*!<
  \Description: returns the event locator of the program chosen in the catalog dialog
				in a string representation
  \Parameters: 			   
	  \- prop
  \Returns: the event locator in a string representation
\*---------------------------------------------------------------------------*/
{
	CString str ;
	XSTATUS status ;
	XUCHAR	data_buffer[sizeof(XLOCATOR_EVENT)] ;
	XDATA	data ;
	int		i ;

	data.length = sizeof(XLOCATOR_EVENT) ;
	data.data = data_buffer ;
	
	status = XAPP_CTLG_GetPropData ( m_ProgHandle, prop, &data ) ;
	   
	if ( status != XSTATUS_OK )
		return "" ;
        
	int values[sizeof(XLOCATOR_EVENT)] ;

	for ( i = 0; i < data.length; i++ )
	{ 
		values[i] =  data.data[i] ; 		
	}

	str.Format ( "%02x %02x %02x %02x %02x %02x %02x", values[0], values[1], values[2], values[3], values[4], values[5], values[6] ) ;
	return str ;	      
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveBool ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropBool
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropBool
\*---------------------------------------------------------------------------*/
{
   XSTATUS status ;
   
   UpdateData();
   
   if ( (Val != "XFALSE")&&(Val != "XTRUE") )
		return XSTATUS_ERROR ;

   if ( Val == "XFALSE" )
   {	
	   status = XAPP_CTLG_SetPropBool ( m_ProgHandle, prop, XFALSE ) ;	   
   }
   else
   {
	   status = XAPP_CTLG_SetPropBool ( m_ProgHandle, prop, XTRUE ) ;	   
   }

   return status ;
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveChar ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropNumber
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropNumber
\*---------------------------------------------------------------------------*/
{
	return SaveNum ( Val, prop ) ;
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveData ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropData
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropData
\*---------------------------------------------------------------------------*/
{	
	XCDATA cdata ;	
	XSTATUS status ;
	
	UpdateData () ;
	
	cdata.length = strlen(Val) ;
	cdata.data = (unsigned char*)malloc(cdata.length) ;
	strcpy ( (char*)cdata.data,Val ) ;
	status = XAPP_CTLG_SetPropData ( m_ProgHandle, prop, &cdata ) ;
		
	free ( (void*)cdata.data ) ;

	return status ;
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveNum ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropNumber
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropNumber
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	
	return SaveUNum ( Val, prop ) ;
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveShort ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropNumber
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropNumber
\*---------------------------------------------------------------------------*/
{
	UpdateData () ;
	return SaveNum ( Val, prop ) ;
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveString ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropString
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropString
\*---------------------------------------------------------------------------*/
{	
	XSTATUS  status;
	XUCHAR * chr ;
		
	UpdateData () ;

	chr = (unsigned char*)malloc(Val.GetLength());
	strcpy ( (char*)chr, Val ) ;

	status =  XAPP_CTLG_SetPropString ( m_ProgHandle, prop, chr ) ;
	
	return status;
}

/*---------------------------------------------------------------------------*/
XSTATUS CCatalogItemProps::SaveUNum ( CString Val, int prop )
/*!<
  \Description: Saves the given value in the given property by calling XCATALOG_SetPropNumber
  \Parameters: 			   
	  \- Val	- The value to be saved
	  \- prop	- The property to save its' value
  \Returns: The status returned by XCATALOG_SetPropNumber
\*---------------------------------------------------------------------------*/
{
	XULONG l ;
	XSTATUS status ;
	
	UpdateData () ;
	
	sscanf ( Val, "%lu", &l ) ;
	status = XAPP_CTLG_SetPropNumber ( m_ProgHandle, prop, l ) ;
	
	return status ;
}

/*---------------------------------------------------------------------------*/
void CCatalogItemProps::OnChangeValue () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	m_Changed = TRUE ;
}

/*---------------------------------------------------------------------------*/
void CCatalogItemProps::OnOK () 
/*!<
  \Description: Saves the last value written in the value field and closes the dialog 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	if ( m_Changed )
		OnSave () ;

	CDialog::OnOK () ;
}

/*---------------------------------------------------------------------------*/
E_XCATALOG_PROP CCatalogItemProps::GetPropCode ( int prop_index )
/*!<
  \Description: Returns the enum property value of the given index
  \Parameters: 			   
	  \- prop_index
  \Returns:  E_XCATALOG_PROP
\*---------------------------------------------------------------------------*/
{
	return E_XCATALOG_PROP_LAST ;
}

/*---------------------------------------------------------------------------*/
CString CCatalogItemProps::GetTime ( int prop )
/*!<
  \Description: 
  \Parameters: 			   
	  \- prop
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	CString str ;
	time_t	ansi_time ;

	str = GetNum ( prop ) ;

	sscanf ( str, "%ld",&ansi_time ) ;
	
	str.Format ( "%s", ctime(&ansi_time) ) ; 
	
	return str ;
}

/*---------------------------------------------------------------------------*/
void CCatalogItemProps::SaveTime ( CString Val, int prop )
/*!<
  \Description: 
  \Parameters: 			   
	  \- Val
	  \- prop
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	SaveNum ( Val, prop ) ;
	UpdateData () ;
}


/*---------------------------------------------------------------------------*/
char* CCatalogItemProps::GetPropName ( int prop_index )
/*!<
  \Description: Returns the x37_prop.h property of the given index 
				in a string representation
  \Parameters: 			   
	  \- prop_index
  \Returns:  the property in a string representation
\*---------------------------------------------------------------------------*/
{
	return NULL ;
}


/*---------------------------------------------------------------------*\
Writes from the given txt file to the apis combo box
\*---------------------------------------------------------------------*/
bool CCatalogItemProps::writeFromFile ( char* file_name, char* name )
{
	char buffer[256] = {0};
	FILE *fl ;
	int ch, i ;
	
	if ( (fopen_s(&fl, file_name, "r"))!=0 )
		return false ;

	while ( (ch = getc(fl)) != EOF ) 
	{
		memset ( buffer, 0, sizeof(buffer) ) ;
	
		i = 0 ;
		buffer[i] = (char)ch ;
		while ( (ch = getc(fl)) != '\n' )
		{	
			i++ ;
			buffer[i] = (char)ch ;					
		}
		m_PropertyList.AddString ( buffer ) ;
	}

	return true ;
}

