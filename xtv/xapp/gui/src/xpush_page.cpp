  #if !defined (PROJECT_WITHOUT_XPUSH)


/******************************************************************************
									 XPushPage.cpp 

 implementation file of  XPushPage.h class
*******************************************************************************/

#include "stdafx.h"
#include "testappl.h"
#include "xpush_page.h"
#include "hscroll_list_box.h"
#include "catalog_hdr_props.h"
#include <shlwapi.h>

extern "C" {
#include "xapp.h"
}

//=============================================================================
// defines
//=============================================================================

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


IMPLEMENT_DYNCREATE(CXPushPage, CPropertyPage)


//=============================================================================
//CXPushPage ctor
//=============================================================================

CXPushPage::CXPushPage() : CTempPage(CXPushPage::IDD)
{
	stat = 0;
}

//=============================================================================
//called when xpush dialog is open
//=============================================================================

BOOL CXPushPage::OnInitDialog()
{

	CDialog::OnInitDialog();

	initVariables();

	displayMsg("press START to begin initialization...");

	m_CridRadio = 0;
	UpdateData(FALSE);

	m_EditTotalNum.EnableWindow(FALSE);
	m_EditPullControl.EnableWindow(FALSE);
	m_FindNumControl.EnableWindow(FALSE);
	m_EditManualControl.EnableWindow(FALSE);
	m_EditSeriesControl.EnableWindow(FALSE);
	m_EditPushControl.EnableWindow(FALSE);

	return TRUE;
}

//=============================================================================
//initialize GUI parameters
//=============================================================================

void CXPushPage::initGui()
{
	//titles to be displayed on this dialog
	fillPrimaryTitles();
	DisplayPrimaryTitles(0); 
}

//=============================================================================
//initialize GUI parameters
//=============================================================================

void CXPushPage::initVariables()
{
	//GUI variables
    UpdateData(TRUE);
	m_edit_push = 0;
	m_edit_series = 0;
	m_edit_pull = 0;
	m_edit_manual = 0;
	m_edit_find = 0;
	m_edit_total = 0;

	m_dbColor.SetBkColor(RGB(255,255,0));
	m_totalColor.SetBkColor(RGB(245,222,179));
	m_pushColor.SetBkColor(RGB(245,222,179));
	m_pullColor.SetBkColor(RGB(245,222,179));
	m_seriesColor.SetBkColor(RGB(245,222,179));
	m_findColor.SetBkColor(RGB(245,222,179));
	m_manualColor.SetBkColor(RGB(245,222,179));
	CListBox *pmyListBox = (CListBox *)GetDlgItem(IDC_ADDED_CRIDS);
	
    m_SignupListCtrl.setXpushPage(this);

	UpdateData(FALSE);

}

//=============================================================================
//fill the titles which want to display in xpushPage
//=============================================================================

void CXPushPage::fillPrimaryTitles()
{
	for (int i=0; i<MAX_TITLES; i++)
		titles[i] = -1;

	titles[0] = E_XSIGNUP_PROP_ID;   
	titles[1] = E_XSIGNUP_PROP_CRID;
	titles[2] = E_XSIGNUP_PROP_TYPE; 
	titles[3] = E_XSIGNUP_PROP_SHORT_NAME;
	titles[4] = E_XSIGNUP_PROP_START_EXT; 
	titles[5] = E_XSIGNUP_PROP_END_EXT;
	titles[6] = E_XSIGNUP_PROP_NUM_CONTENT;
	
}

//=============================================================================
//fill title names in XPush page 
//=============================================================================

void CXPushPage::DisplayPrimaryTitles(int i)
{
	char* name;

	UpdateData(TRUE);
   
    while (titles[i]!= -1 )
	{
		name = props->getPropDispName(titles[i]);
		m_SignupListCtrl.InsertColumn ( i++,name, LVCFMT_LEFT, 100 );
	}

	ListView_SetExtendedListViewStyle(m_SignupListCtrl.GetSafeHwnd(),LVS_EX_FULLROWSELECT);

	UpdateData(FALSE);
}  

//=============================================================================
//=============================================================================

XSTATUS TestApp_BestEvent ( _in_ XSIGNUP_HANDLE signup_handle,
						    _in_ XRESOLVE_INFO *info,
						    _in_ XPROGRAM_ID prog_id,
						    _in_ XBOOL *continue_array,
						    _in_ XULONG array_size,
						    _out_ XULONG *pBestEventIndex )
{
        XSTATUS stat = X_OK;
	
		if ( prog_id != XPROGRAM_ID_ILLEGAL )
		{
			*pBestEventIndex = BEST_EVENT_IS_PROGRAM_ID;
		}
		else 
		{
			*pBestEventIndex = 0;
		}
		return stat;
}
	 

//=============================================================================
//Initialization: open signup DB
//=============================================================================

void CXPushPage::InitSignup ()
{    
	stat = XAPP_PUSH_SignupOpen( (XUCHAR*)"TestApp" ) ;
	
	if ( stat != X_OK )
	{

		AfxMessageBox ( "ERROR while opening signupDB" ) ;
		return ;
	}
}

//=============================================================================
// open the add dialog
//=============================================================================

void CXPushPage::OnSignupAdd() 
{
	SignupAddDlg addDlg(this);
	addDlg.DoModal();
}

//=============================================================================
//=============================================================================

void CXPushPage::refresh(CXPushPage* lpParam)
{
	for (XULONG j=0; j<recNum; j++)
	{
		if (first)
			stat = XAPP_PUSH_FindFirst( &tempSignupHndl);
		else
			 stat = XAPP_PUSH_FindNext( tempSignupHndl, &tempSignupHndl );

	   if (stat!=X_OK)
			return;
	
		for(int i=0; titles[i]!=-1; i++)
		{
			stat = props->readCurrVal(tempSignupHndl, titles[i]);
			if (stat!=X_OK)
				return;
		}

		::SendMessage(this->m_hWnd,WM_REFRESH,0,0);
	}
}

//=============================================================================
//display and refresh one propNum in line belonging to listCtrl
//=============================================================================

void CXPushPage::displayOneIteam(CListCtrl *listCtrl, int propNum,int col,int lineNo)
{ 

	if (!props->isInit(propNum))
	{

		RefreshStringProp( listCtrl,(unsigned char *)"Not initialized", lineNo, col);
		return;
	}

	if( props->getPropType(propNum) == E_XPROP_TYPE_STRING )
		{
				RefreshStringProp( listCtrl,(unsigned char *)props->getCurrVal(propNum), lineNo, col ); 	 
		return;
	}

	switch(propNum)
	{
		case E_XSIGNUP_PROP_BOOKING_TIME :
		case E_XSIGNUP_PROP_EXPIRE_TIME:
		case E_XSIGNUP_PROP_START_EXT:
		case E_XSIGNUP_PROP_END_EXT:
		{
					RefreshTimeProp(listCtrl,(unsigned long)props->getCurrVal(propNum),lineNo,col);
				break;
		}
			default:
					RefreshNumProp( listCtrl, (unsigned long)props->getCurrVal(propNum),lineNo,col);
		}
	
}

//=============================================================================
//=============================================================================

DWORD WINAPI CXPushPage::SignupPrimaryBackGroundUpdater ( LPVOID lpParam )
{

	CXPushPage *xpushPage = (CXPushPage*)lpParam; /*lpParam should be "this" */
    
	xpushPage->refresh(xpushPage) ;

	xpushPage->threadFlag = REFRESH_THREAD_KILL;
	
	return 0;
}
  		
//============================================================================
//display the reciven msg in dialog
//=============================================================================

void CXPushPage::displayMsg(char *msg)
{
	UpdateData(TRUE);
	m_edit = msg;
	UpdateData(FALSE);
}

//=============================================================================
//=============================================================================

XSIGNUP_HANDLE *CXPushPage::FindSignupRecToUpdate (int index) 
{
	CString selected_signup;

	XSIGNUP_HANDLE *pSignup_handle = new (XSIGNUP_HANDLE);

	
	POSITION pos = m_SignupListCtrl.GetFirstSelectedItemPosition();


	for(int i=0; i<index; i++)m_SignupListCtrl.GetNextSelectedItem(pos);


	if ( pos == NULL)
	{
		if(index==0)
		{
			AfxMessageBox("No items were selected!");
		}
		 return NULL;
	}
	
	selected_signup = m_SignupListCtrl.GetItemText ( m_SignupListCtrl.GetNextSelectedItem(pos), 0 );

	XAPP_PUSH_SignupFindById ( pSignup_handle, atoi( selected_signup ) ) ;

	return pSignup_handle;
}

//=============================================================================
//=============================================================================

void CXPushPage::RefreshNumProp( CListCtrl *pList, XULONG pNum, int curr_line, unsigned long col )
{
	UpdateData(TRUE);

	CString strItem;
	LVITEM lvi;

	lvi.mask =  LVIF_IMAGE | LVIF_TEXT;
	strItem.Format(_T("%i"), pNum);
    lvi.iItem = curr_line;
	lvi.iSubItem = col;
	lvi.pszText = (LPTSTR)(LPCTSTR)(strItem);

	if ( col == 0 ) 
	{
		pList->InsertItem(&lvi);
	}
	else
	{
		pList->SetItem(&lvi);
	}

	UpdateData(FALSE);

}

//=============================================================================
//=============================================================================

void CXPushPage::RefreshStringProp( CListCtrl *pList, unsigned char pStr[CRID_BUF_SIZE], int curr_line, int col )
{
	UpdateData(TRUE);

	 CString strItem;
	 LVITEM lvi;

	 lvi.mask =  LVIF_IMAGE | LVIF_TEXT;
	 strItem.Format(_T("%s"), pStr);
	 lvi.iItem = curr_line;
	 lvi.iSubItem = col;
	 lvi.pszText = (LPTSTR)(LPCTSTR)(strItem);
	 pList->SetItem(&lvi);

	 UpdateData(FALSE);

}

//=============================================================================
//=============================================================================

void CXPushPage::RefreshTimeProp( CListCtrl *pList, XDURATION pTime, int curr_line, int prop )
{
	UpdateData(TRUE);

	CString strItem;
	LVITEM lvi;
	TDATE_GREGORIAN gtime;


    lvi.mask =  LVIF_IMAGE | LVIF_TEXT;
	lvi.iItem = curr_line;
    lvi.iSubItem = prop;


	TDATE_TIME t;
	t.milli = pTime/1000; // t.time in -> seconds
	t.time = pTime;


    XAPP_Utilities_TDATE_ToGregorian( t,&gtime );
	
	strItem.Format( "%d/%d/%d   %d:%d:%d", gtime.day, gtime.month,gtime.hours,gtime.mins,gtime.secs);

    lvi.pszText = (LPTSTR)(LPCTSTR)(strItem);
	pList->SetItem(&lvi);

	UpdateData(FALSE);

}

//=============================================================================
//=============================================================================

void CXPushPage::informSignupNum()
{
	UpdateData(TRUE);

	char crid[MAX_CRID_SIZE];
	strcpy_s(crid,sizeof (crid),(char *)props->getCurrVal(E_XSIGNUP_PROP_CRID));


	if (strstr ((const char *)crid, "SERIES") ) 
		m_edit_series ++;
	
	else if (strstr ((const char *)crid, "MANUAL") )
		 m_edit_manual ++;

	else if (strstr ((const char *)crid, "FIND") ) 
		 m_edit_find ++;

	else if (strstr ((const char *)crid, "PUSH") ) 
		 m_edit_push++;
	else
		m_edit_pull++;

	m_edit_total++;
	UpdateData(FALSE);
}

//=============================================================================
//refresh button handler
//=============================================================================

void CXPushPage::OnSignupRefresh() 
{
    static ULONG ThreadID;

	stat = XAPP_PUSH_SignupGetNumItems(&recNum);
	if (stat!=X_OK)
	{
		displayMsg("ERROR while refreshing signupDB. aborted!");
		return;
	}
	
	initVariables();

	Progress= ( CProgressCtrl* )GetDlgItem(IDC_PROGRESS1 );
	Progress->ShowWindow(SW_SHOW);
	m_SignupListCtrl.DeleteAllItems();
   
	displayMsg("Refreshing signup DB..."); 
	Progress->SetRange(1, recNum);
	readRec = 0;

	first = true;
	threadFlag = REFRESH_THREAD_ALIVE;

	if ( CreateThread ( NULL, 0, SignupPrimaryBackGroundUpdater, (LPVOID)this, 0, &ThreadID ) == NULL )
	{
		AfxMessageBox("Could not create a thread");
		return;
	}
		displayMsg("Finished to Refresh signup DB"); 

}

//=============================================================================
//display only last record which has been read by Thread
//=============================================================================

LRESULT CXPushPage::updateData(WPARAM ,LPARAM )
{

	first = false;
	
	for (int j=0; titles[j]!=-1; j++) 
		displayOneIteam(&m_SignupListCtrl,titles[j],j,readRec);		

	Progress->SetPos(readRec+1);
	readRec++;
    informSignupNum();

	if (threadFlag == REFRESH_THREAD_KILL)
	{
		if(stat!=X_OK)
			displayMsg("ERROR while refreshing signupDB. aborted!");
		else
			displayMsg("Signup DB is up to date"); 
	}

    //return control to thread
    return (LRESULT)0;
}

//=============================================================================
//=============================================================================

void CXPushPage::OnSignupDelete() 
{
    
    XSIGNUP_HANDLE *signup_handle;
	int pos=0;
	
    while (signup_handle = FindSignupRecToUpdate(pos)) //!=NULL
	{
		//stat = XSIGNUP_CommitDeleteItem(signupListHandle, *signup_handle);
		stat = XAPP_PUSH_SignupCommitDeleteItem ( *signup_handle ) ;
		
		if (stat!= X_OK) 
			displayMsg("ERROR while deletion the selected record ");
		else
			displayMsg("selected signups successfully deleted");
		
		delete signup_handle;
		pos++;
		
	}
}

//=============================================================================
//delete all button handler
//=============================================================================

void CXPushPage::OnSignupDeleteAll() 
{
	CButton *butt= (CButton *)GetDlgItem(IDC_SIGNUP_DELETE_ALL);
	butt->EnableWindow(FALSE);
	
	//stat = XSIGNUP_DeleteAll ( signupListHandle );
	stat = XAPP_PUSH_SignupDeleteAll ( );

	if (stat!= X_OK) 
			displayMsg("ERROR while deleteAll function ");
	else
		displayMsg("all signups successfully deleted");

	butt->EnableWindow(TRUE);
    
}

//=============================================================================
//update button handler
//=============================================================================

void CXPushPage::OnUpdateProp() 
{
	XSIGNUP_HANDLE *signup_handle;

	if (signup_handle = FindSignupRecToUpdate(0))
	{
		SignupUpdateDlg updateDlg ( *signup_handle,props,catHandle );
        updateDlg.DoModal();
		delete signup_handle;
	}
}

//=============================================================================
//CheckSecondaryProps button handler
//=============================================================================

void CXPushPage::OnCheckSecondaryProps() 
{
	CButton *butt= (CButton *)GetDlgItem(IDC_CHECK_SECONDARY_PROPS);
	butt->EnableWindow(FALSE);
	
	SignupCheckSecondaryPropsDlg checkProps(this,props);
	checkProps.DoModal();

	butt= (CButton *)GetDlgItem(IDC_CHECK_SECONDARY_PROPS);
	butt->EnableWindow(TRUE);

}

//=============================================================================
//Clean up button handler
//=============================================================================

void CXPushPage::OnStart() 
{

	CString text;

	//open signup DB
	InitSignup();

	//open catalog DB
	if (stat==X_OK)
		stat = XCATALOG_Open (&catHandle,(XUCHAR *)"Test App");

	if (stat!=X_OK)
		displayMsg ("ERROR while opening catalog DB");

	displayMsg("Initialize...");

	CButton *butt= (CButton *)GetDlgItem(IDC_SIGNUP_START);
	butt->EnableWindow(FALSE);
	
	//initialize
	props = new hdrProps("xsignup.h");
	initGui();
	displayMsg("please choose the required action");

	//enable buttons
	butt->ShowWindow(false);
	butt= (CButton *)GetDlgItem(IDC_SIGNUP_DELETE_ALL);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_SIGNUP_DELETE);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_SIGNUP_ADD);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_SIGNUP_REFRESH);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_UPDATE_PROP);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_CHECK_SECONDARY_PROPS);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_DISPLAY_MODE);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_SIGNUP_REGISTER);
	butt->EnableWindow(TRUE);
	butt= (CButton *)GetDlgItem(IDC_SIGNUP_UNREGISTER);
	butt->EnableWindow(TRUE);
}

//=============================================================================
//=============================================================================

void CXPushPage::OnDisplayMode()
{
	cridList list (this,props);
	list.DoModal();
}

//=============================================================================
//=============================================================================

void CXPushPage::clearAddedCrid()
{
	m_listBox.ResetContent();
}


//=============================================================================
//=============================================================================

void CXPushPage::changeDispMode(int *choosenProps,int listNum)
{
	UpdateData(TRUE);

	int nColumnCount = m_SignupListCtrl.GetHeaderCtrl()->GetItemCount();
	int i;

	// Delete all of the columns.
	for (i=0;i+2 < nColumnCount;i++)
		m_SignupListCtrl.DeleteColumn(nColumnCount-i-1);
	

	for(i=0; i<listNum; i++)
		titles[i] = choosenProps[i];

	titles[i] = -1;

	DisplayPrimaryTitles(2); 
 
	UpdateData(FALSE);

}

//=============================================================================
//dtor. close signup DB
//=============================================================================

CXPushPage::~CXPushPage()
{
	XAPP_PUSH_SignupClose () ;
}

//=============================================================================
//=============================================================================

void CXPushPage::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);

	//{{AFX_DATA_MAP(CXPushPage)
	DDX_Control(pDX, IDC_SIGNUP_UNREGISTER, m_UnRegister);
	DDX_Control(pDX, IDC_SIGNUP_REGISTER, m_Register);
	DDX_Control(pDX, IDC_EDIT_TOTAL_NUM, m_EditTotalNum);
	DDX_Control(pDX, IDC_EDIT_PULL_NUM, m_EditPullControl);
	DDX_Control(pDX, IDC_EDIT_FIND_NUM, m_FindNumControl);
	DDX_Control(pDX, IDC_EDIT_MANUAL_NUM, m_EditManualControl);
	DDX_Control(pDX, IDC_EDIT_SERIES_NUM, m_EditSeriesControl);
	DDX_Control(pDX, IDC_EDIT_PUSH_NUM, m_EditPushControl);
	    DDX_Text(pDX,IDC_EDIT_MSG, m_edit);
		DDX_Text(pDX,IDC_EDIT_PUSH_NUM, m_edit_push);
		DDX_Text(pDX,IDC_EDIT_SERIES_NUM, m_edit_series);
		DDX_Text(pDX,IDC_EDIT_PULL_NUM, m_edit_pull);
		DDX_Text(pDX,IDC_EDIT_MANUAL_NUM, m_edit_manual);
		DDX_Text(pDX,IDC_EDIT_FIND_NUM, m_edit_find);
		DDX_Text(pDX,IDC_EDIT_TOTAL_NUM, m_edit_total);
	DDX_Radio(pDX, IDC_RADIO_HD, m_CridRadio);
		DDX_Control(pDX, IDC_EDIT_MSG, m_editColor);
		DDX_Control(pDX, IDC_STATIC_TOTAL, m_totalColor);
		DDX_Control(pDX, IDC_STATIC_PUSH, m_pushColor);
		DDX_Control(pDX, IDC_STATIC_PULL, m_pullColor);
		DDX_Control(pDX, IDC_STATIC_SERIES, m_seriesColor);	
		DDX_Control(pDX, IDC_STATIC_FIND, m_findColor);
		DDX_Control(pDX, IDC_STATIC_MANUAL, m_manualColor);
		DDX_Control(pDX, IDC_STATIC_DB, m_dbColor);
		DDX_Control(pDX, IDC_STATIC_ADD, m_addColor);
		DDX_Control(pDX,IDC_ADDED_CRIDS,m_listBox);
		DDX_Control(pDX, IDC_SIGNUP_DB, m_SignupListCtrl);
	DDX_Text(pDX, IDC_OTHER_CRID, m_OtherCrid);
	//}}AFX_DATA_MAP
}

//=============================================================================
//=============================================================================

BEGIN_MESSAGE_MAP(CXPushPage, CPropertyPage)
	//{{AFX_MSG_MAP(CXPushPage)
	ON_BN_CLICKED(IDC_SIGNUP_ADD, OnSignupAdd)
	ON_BN_CLICKED(IDC_CHECK_SECONDARY_PROPS, OnCheckSecondaryProps) 
	ON_BN_CLICKED(IDC_SIGNUP_REFRESH, OnSignupRefresh)
	ON_BN_CLICKED(IDC_SIGNUP_DELETE_ALL, OnSignupDeleteAll) 
	ON_BN_CLICKED(IDC_SIGNUP_DELETE, OnSignupDelete) 
	ON_BN_CLICKED(IDC_UPDATE_PROP, OnUpdateProp)
	ON_BN_CLICKED(IDC_SIGNUP_START, OnStart) 
	ON_BN_CLICKED(IDCCLEAR, clearAddedCrid)
	ON_BN_CLICKED(IDC_DISPLAY_MODE, OnDisplayMode) 
	ON_BN_CLICKED(IDC_SIGNUP_REGISTER, OnSignupRegister)
	ON_MESSAGE( WM_REFRESH, updateData )
	ON_BN_CLICKED(IDC_SIGNUP_UNREGISTER, OnSignupUnregister)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/*---------------------------------------------------------------------------*/
void CXPushPage::OnSignupRegister()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat;
	XSIGNUP_HANDLE signup_handle;
	XPUSH_XSIGNUP_INFO info;	


	GetSelectedCrid ( &info.crid ) ;

	info.priority = 2 ; 

	stat = XAPP_PUSH_RegisterPVOD ( &info, &signup_handle );
	
	if ( stat == X_OK )
	{
		displayMsg ( "All CRID's successfully added to signup DB.." ) ;
		stat = SetProps ( signup_handle, ( char *)&info.crid.buf ) ; 
	}
	else
	{	
		displayMsg ( "Error :CRID's was not added to signup DB.." ) ;
	}
}

/*---------------------------------------------------------------------------*/
XSTATUS CXPushPage::SetProps(XSIGNUP_HANDLE signup_handle, char *crid)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{

	XSTATUS stat;
	FILE *fp;
	
	char line[50];
	char propVal[20];
	long propNum;
    
	if(( fopen_s(&fp ,"ddd", "r"))!=0)
		return X_ERROR; //can't open file

	while (fgets(line,20,fp)!=NULL)
	{
		sscanf (line,"%d %s",&propNum,propVal);
		stat = props->setCurrProp(signup_handle,propNum,propVal);
		if (stat!=X_OK)
			return stat;
	}
	
	fclose(fp);
	//extra initialization (can't read it fron file)
	//crid + short name
	stat = props->setCurrProp(signup_handle,E_XSIGNUP_PROP_CRID,(char *)crid);
	crid[MAX_SHORT_NAME-1] = '\0';
	stat = props->setCurrProp(signup_handle,E_XSIGNUP_PROP_SHORT_NAME,(char *)crid);

	MWARE_TIME currentTime;
	XTIME x_time;

	char str[20];
	unsigned long id;
	unsigned long booking_priority;

	//booking time
	/* replace the call directly to the 48 with the call to MWWrapper  */
	/* XMW_TIME_GetCurrent(&x_time);*/
	stat = MWARE_GetCurrentTime(&currentTime);
	
	x_time.time = currentTime.time;
	x_time.milli = currentTime.milli;

	sprintf_s(str,sizeof (str), "%l", x_time);
	stat = props->setCurrProp(signup_handle,E_XSIGNUP_PROP_BOOKING_TIME,str);

	//booking priority
	stat = props->readCurrVal(signup_handle,E_XSIGNUP_PROP_ID);
	id = (unsigned long)props->getCurrVal(E_XSIGNUP_PROP_ID);
	booking_priority = XPUSH_MIN_PRIORITY + id;
	sprintf_s(str,sizeof (str),"%ld",booking_priority);
	stat = props->setCurrProp(signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,str);  
	
	return stat;

}

/*---------------------------------------------------------------------------*/
void CXPushPage::OnSignupUnregister() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
   XSIGNUP_HANDLE signup_handle;
	int pos=0;
	XPUSH_CRID crid;	


	GetSelectedCrid ( &crid ) ;

	stat = XAPP_PUSH_UnRegisterPVOD ( crid ) ;
	
	if (stat!= X_OK) 
	{
			displayMsg("ERROR while deletion the selected record ");
	}
	else
	{
			displayMsg("selected signups successfully deleted");
}

}

/*---------------------------------------------------------------------------*/
void CXPushPage::GetSelectedCrid ( XPUSH_CRID * crid )  
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	UpdateData();	
		
	switch ( m_CridRadio )
	{
	
	/* HD */
	case 0:  
		strncpy_s ( (char*)(crid->buf),sizeof (crid->buf), "10001", XPUSH_CRID_BUF_SIZE-1 ) ; 
		break ;
	
	/* SD */
	case 1:
		strncpy_s ( (char*)(crid->buf),sizeof (crid->buf), "10002", XPUSH_CRID_BUF_SIZE-1 ) ; 
		break ;  
	
	/* Other */
	case 2: 
		strncpy_s ( (char*)(crid->buf), sizeof (crid->buf),m_OtherCrid, XPUSH_CRID_BUF_SIZE-1 ) ; 
		break ;
	default:
		break ;

	}
	crid->buf[MAX_CRID_SIZE-1] = '\0' ;
}

#endif
