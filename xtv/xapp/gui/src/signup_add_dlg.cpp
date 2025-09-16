
/***************************************************************************
			SignupAddDlg.cpp : implementation file
***************************************************************************/


#include <stdlib.h>
#include <stdio.h>

#include "stdafx.h"
#include "testappl.h"
#include "signup_add_dlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)

/**************************************************************************
//							SignupAddDlg dialog
**************************************************************************/


//==========================================================================
//	CTOR
//==========================================================================

SignupAddDlg::SignupAddDlg(CWnd* pParent /*=NULL*/)
	: SignupTempAdd(SignupAddDlg::IDD)
{
	pParentPage = (CXPushPage *)pParent;

}

//==========================================================================
//called when dialog open.
//==========================================================================

BOOL SignupAddDlg::OnInitDialog()
{
	CDialog::OnInitDialog();  
	CheckRadioButton(IDC_PUSH,IDC_MANUAL,IDC_PUSH);


	m_pushColor.SetBkColor(RGB(245,222,179));
	m_pullColor.SetBkColor(RGB(245,222,179));
	m_seriesColor.SetBkColor(RGB(245,222,179));
	m_findColor.SetBkColor(RGB(245,222,179));
	m_manualColor.SetBkColor(RGB(245,222,179));

	return TRUE;  
}

//==========================================================================
// OK button handler. add selected crids to signup DB.
//==========================================================================

void SignupAddDlg::OnOK() 
{
	m_CRIDsListCtrl = (CListBox *)GetDlgItem(IDC_LIST_ALL_CRIDS);
	CListBox *m_CRIDsAdded = (CListBox *)pParentPage->GetDlgItem(IDC_ADDED_CRIDS);

	CButton *butt= (CButton *)GetDlgItem(IDOK);
	butt->EnableWindow(FALSE);
	
	
	//CString crid;
	CString crid;
	int count = m_CRIDsListCtrl->GetCount();

	for(int i=0; i<count; i++)
	{
	
		m_CRIDsListCtrl->GetText ( i, crid );

		if (AddSignup ( crid)!= X_OK)
		{
			char msg[1000];
			
			sprintf_s(msg,sizeof (msg), "ERROR while adding crid: %s to signup DB. ABORTED!", crid);
			pParentPage->displayMsg (msg);
			CDialog::OnOK();
			return;
		}
		m_CRIDsAdded->AddString ( crid );
    }

	pParentPage->displayMsg("All CRID's successfully added to signup DB..");
	CDialog::OnOK();
}

//=============================================================================
//adding signup to signup DB
//=============================================================================


XSTATUS SignupAddDlg::AddSignup ( CString Scrid)
{
    XPUSH_CRID crid; 
	XSTATUS stat;
	XSIGNUP_HANDLE signup_handle;
    
	strncpy_s ( (char*)(crid.buf),sizeof (crid.buf), Scrid,MAX_CRID_SIZE-1 ); //only 256
	crid.buf[MAX_CRID_SIZE-1] = '\0';
	
	//in signup_handle returnes unique signup id in DB 
	stat = XAPP_PUSH_Signup_Add ( &crid, &signup_handle );

	if ( stat == X_OK )
	{
		stat = SetProps ( signup_handle, ( char *)&crid.buf ); 
		if ( stat == X_OK ){
	//		stat = XSIGNUP_FinishProcess (signup_handle, XTRUE );
		}
	}
    
	// signup is already booked
    if ( stat == W_XSIGNUP_SIGNUP_EXIST )
		stat = X_OK;
	    
    return stat;
}


//=============================================================================
//=============================================================================
void SignupAddDlg::OnRegister() 
{
	
#ifdef XAPP_PROJECT_PVOD


#endif /* PVOD */
}


//=============================================================================
//=============================================================================
void SignupAddDlg::RegisterOrAdd(bool toRegister) 
{

}


//=============================================================================
//=============================================================================
XSTATUS SignupAddDlg::RegisterSignup ( CString Scrid)
{
	XSTATUS stat = XSTATUS_OK;

#ifdef XAPP_PROJECT_PVOD

   // XPUSH_CRID crid; 	
	XSIGNUP_HANDLE signup_handle;
	XPUSH_XSIGNUP_INFO info;
    
	strncpy_s ( (char*)(info.crid.buf), sizeof (info.crid.buf),Scrid,MAX_CRID_SIZE-1 ); //only 256
	info.crid.buf[MAX_CRID_SIZE-1] = '\0';
	
	//in signup_handle returnes unique signup id in DB 
	stat = XSIGNUP_RegisterPVOD ( m_signupHandle,	 &info, &signup_handle );
	//JU@NDS why don't use XAPP_PUSH_RegisterPVOD?????
  // stat= XAPP_PUSH_RegisterPVOD (&info, &signup_handle, )

	if ( stat == X_OK )
	{
		stat = SetProps ( signup_handle, ( char *)&info.crid.buf ); 
	//	if ( stat == X_OK )
	//		stat = XSIGNUP_FinishProcess ( m_signupHandle, signup_handle, XTRUE );
	}
	
    // signup is already booked
    if ( stat == W_XSIGNUP_SIGNUP_EXIST )
		stat = X_OK;   

#endif /* XAPP_PROJECT_PVOD */

	 return stat;
}

//=============================================================================
//=============================================================================

XSTATUS SignupAddDlg::SetProps(XSIGNUP_HANDLE signup_handle, char *crid)
{
	char *fileName = getInitPropsFileName(crid);

	FILE *fp;
	XSTATUS stat;
	char line[50];
	char propVal[20];
	long propNum;
    
	
	if(( fopen_s(&fp, fileName, "r"))!=0)
		return X_ERROR; //can't open file

	while (fgets(line,20,fp)!=NULL)
	{
		sscanf (line,"%d %s",&propNum,propVal);
		stat = (pParentPage->props)->setCurrProp(signup_handle,propNum,propVal);
		if (stat!=X_OK)
			return stat;
	}
	
	fclose(fp);
	//extra initialization (can't read it fron file)
	//crid + short name
	stat = (pParentPage->props)->setCurrProp(signup_handle,E_XSIGNUP_PROP_CRID,(char *)crid);
	crid[MAX_SHORT_NAME-1] = '\0';
	stat = (pParentPage->props)->setCurrProp(signup_handle,E_XSIGNUP_PROP_SHORT_NAME,(char *)crid);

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
	stat = (pParentPage->props)->setCurrProp(signup_handle,E_XSIGNUP_PROP_BOOKING_TIME,str);

	//booking priority
	stat = (pParentPage->props)->readCurrVal(signup_handle,E_XSIGNUP_PROP_ID);
	id = (unsigned long)(pParentPage->props)->getCurrVal(E_XSIGNUP_PROP_ID);
	booking_priority = XPUSH_MIN_PRIORITY + id;
	sprintf_s(str,sizeof (str),"%ld",booking_priority);
	stat = (pParentPage->props)->setCurrProp(signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,str);  
	
	return stat;
}

//=============================================================================
//=============================================================================

char *SignupAddDlg::getInitPropsFileName(char *crid)
{	
	if (strstr ((const char *)crid, "SERIES") ) 
		return  SERIES_PROPS_FILE;

	else if (strstr ((const char *)crid, "MANUAL") )
		return MANUAL_PROPS_FILE;

	else if (strstr ((const char *)crid, "FIND") ) 
		return FIND_PROPS_FILE;

	return PUSH_PROPS_FILE;  //default
}


//==========================================================================
// REMOVE button handler. 
//==========================================================================

void SignupAddDlg::OnButtonRemove() 
{
    int nSelection;
	int Count;
	int was_deleted;
	int i;
	
	m_CRIDsListCtrl = (CListBox *)GetDlgItem(IDC_LIST_ALL_CRIDS);
	Count = m_CRIDsListCtrl->GetCount();
	was_deleted = 1;

	while ( Count > 0 && was_deleted ) // while exists selected lines
	{
		was_deleted = 0;
		for ( i = 0; i < Count; i++ )
		{
	       nSelection = m_CRIDsListCtrl->GetSel(i);
	       if ( nSelection > 0 ) // was selected
		   {
			   m_CRIDsListCtrl->DeleteString(i);
			   was_deleted = 1;
           }
		}

	    Count = m_CRIDsListCtrl->GetCount(); 
	}	
}


//==========================================================================
//==========================================================================

void SignupAddDlg::OnButtonDisplay()
{
	char *type = getCridsType();
	
	cridList list (this,type);
	list.DoModal();
}

//==========================================================================
//==========================================================================

void SignupAddDlg::OnCancel()
{
	CDialog::OnCancel();

}

//==========================================================================
//==========================================================================

void SignupAddDlg::SetSignupHandle(XSIGNUP_LIST_HANDLE handle)
{
	m_signupHandle = handle;
}

//==========================================================================
//==========================================================================

void SignupAddDlg::OnButtonInit()
{

	InitSignupCrids Dlg(NULL,pParentPage->props,getInitPropsFileName(getCridsType()));
	Dlg.DoModal();
}

//==========================================================================
//==========================================================================

void SignupAddDlg::fillCrids(CString *choosenCrids, int listNum)
{
	CListBox *ctrlList = (CListBox *)GetDlgItem(IDC_LIST_ALL_CRIDS);

	for(int i=0; i<listNum; i++)
		ctrlList->AddString(choosenCrids[i]);

}

//==========================================================================
//return the crid type as been choosen by user (radio buttens)
//==========================================================================

char *SignupAddDlg::getCridsType()
{
	switch(GetCheckedRadioButton(IDC_PUSH,IDC_MANUAL))
	{
		case IDC_PUSH:
			return "PUSH";

		case IDC_SERIES:
			return "SERIES";

		case IDC_MANUAL:
		return "MANUAL";

		case IDC_FIND:
			return "FIND";

		case IDC_PULL:
			return "starz.com";

		default:
			return "ERROR";
	}
}

//==========================================================================
//==========================================================================

SignupAddDlg::~SignupAddDlg()
{
}

//==========================================================================
//==========================================================================

void SignupAddDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(SignupAddDlg)
	DDX_Control(pDX, IDC_REGISTER, m_register);
		DDX_Control(pDX, IDC_STATIC1, m_pushColor);
		DDX_Control(pDX, IDC_STATIC2, m_pullColor);
		DDX_Control(pDX, IDC_STATIC3, m_seriesColor);	
		DDX_Control(pDX, IDC_STATIC4, m_findColor);
		DDX_Control(pDX, IDC_STATIC5, m_manualColor);
		DDX_Control(pDX, IDC_LIST_ALL_CRIDS, m_ListBox);
	//}}AFX_DATA_MAP
}

//==========================================================================
//==========================================================================

BEGIN_MESSAGE_MAP(SignupAddDlg, CDialog)
	//{{AFX_MSG_MAP(SignupAddDlg)
	ON_BN_CLICKED(IDC_BUTTON_REMOVE, OnButtonRemove)
	ON_BN_CLICKED(IDC_DISPLAY_LIST, OnButtonDisplay)
	ON_BN_CLICKED(IDC_INIT_PROPS, OnButtonInit)
	ON_BN_CLICKED(IDCANCEL, OnCancel)
	ON_WM_KEYDOWN()
	ON_BN_CLICKED(IDC_REGISTER, OnRegister)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

//==========================================================================
//==========================================================================

#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */


