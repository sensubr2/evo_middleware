/**************************************************************************
					SignupCheckSecondaryPropsDlg.cpp 

implementation file of SignupCheckSecondaryPropsDlg class
**************************************************************************/


#include "stdafx.h"
#include "testappl.h"
#include "signup_check_secondary_props_dlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)


//=========================================================================
//ctor
//=========================================================================

SignupCheckSecondaryPropsDlg::SignupCheckSecondaryPropsDlg(	CTempPage* pParentPage,hdrProps *props)
	: CDialog(SignupCheckSecondaryPropsDlg::IDD, pParentPage)
{
	this->pParentPage = pParentPage;
	this->props = props;
}

//=========================================================================
//=========================================================================

BOOL SignupCheckSecondaryPropsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	CListCtrl* m_CheckSecondaryListCtrl = ( CListCtrl* )GetDlgItem(IDC_SIGNUP_DB);
	int propsNum = props->getPropsNum(); 

	int j=0;
    for (int i=0; i<propsNum; i++)
	{
		if (i!=E_XSIGNUP_PROP_PRIV_DATA_RAM && i!= E_XSIGNUP_PROP_PRIV_DATA_DISK)
		{
			m_CheckSecondaryListCtrl->InsertColumn ( j,props->getPropDispName(i), LVCFMT_LEFT, 90 );
			j++;
		}
	}

	static ULONG ThreadID;
	if ( CreateThread ( NULL,0, addBackGroundUpdater, (LPVOID)this, 0, &ThreadID ) == NULL )
	{
		AfxMessageBox("Could not create a thread");
		return XTRUE;
	}
UpdateData();
	return XTRUE;
}

//=========================================================================
//=========================================================================

DWORD WINAPI SignupCheckSecondaryPropsDlg::addBackGroundUpdater ( LPVOID lpParam )
{
	SignupCheckSecondaryPropsDlg *pPage = (SignupCheckSecondaryPropsDlg *)lpParam;
		
	XSIGNUP_HANDLE *signup_handle;
	CButton *butt;
	
//	butt->EnableWindow(FALSE);
	pPage->row=0;

	while ((signup_handle = (pPage->pParentPage)->FindSignupRecToUpdate(pPage->row)) !=NULL)
	{
		pPage->displayProps(signup_handle);
		delete signup_handle;
		pPage->row++;
	}
//	UpdateData();
//	m_ButtonOK.Enabale = 1;
//	butt= (CButton *)GetDlgItem(ID_OK2);
//	butt->EnableWindow(TRUE);

//	disableOkWindow () ;
	return 0;

}

//=========================================================================
//=========================================================================

void SignupCheckSecondaryPropsDlg::displayProps(XSIGNUP_HANDLE *pSelHandle)
{
	int propsNum = props->getPropsNum(); 

	counter = 0;
    for (int i=0; i<propsNum; i++)
	{
		if (i!=E_XSIGNUP_PROP_PRIV_DATA_RAM && i!= E_XSIGNUP_PROP_PRIV_DATA_DISK)
		{
			stat = props->readCurrVal(*pSelHandle,i);
			::SendMessage(this->m_hWnd, WM_DISPLAY , 0 , 0 );
			counter++;
		}
	}
		
}

//=========================================================================
//=========================================================================

LRESULT  SignupCheckSecondaryPropsDlg::displayOneIteam( WPARAM wparam, LPARAM lparam)
{
	CListCtrl *m_CheckSecondaryListCtrl = (CListCtrl *)GetDlgItem( IDC_SIGNUP_DB );

	if (stat !=X_OK)
	{
			pParentPage->displayMsg("ERROR while reading signup properties"); 
		    CDialog::OnOK();
	}
			
	pParentPage->displayOneIteam(m_CheckSecondaryListCtrl,counter,counter ,row);

        return (LRESULT)0;
}

//=========================================================================
//=========================================================================

void SignupCheckSecondaryPropsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(SignupCheckSecondaryPropsDlg)
	DDX_Control(pDX, ID_OK2, m_ButtonOK);
	//}}AFX_DATA_MAP
}

//=========================================================================
//=========================================================================

void SignupCheckSecondaryPropsDlg::OnOk()
{
	CDialog::OnOK();
}

//=========================================================================
//=========================================================================

void SignupCheckSecondaryPropsDlg::OnCancel()
{
	CDialog::OnCancel();
}
//=========================================================================
//=========================================================================

BEGIN_MESSAGE_MAP(SignupCheckSecondaryPropsDlg, CDialog)
	//{{AFX_MSG_MAP(SignupCheckSecondaryPropsDlg)
		ON_MESSAGE( WM_DISPLAY, displayOneIteam )
		ON_BN_CLICKED(ID_OK2, OnOK)
		ON_BN_CLICKED(IDCANCEL2, OnCancel)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void SignupCheckSecondaryPropsDlg::disableOkWindow ( void )
{
	CButton * butt ;
	
	butt= (CButton *)GetDlgItem(ID_OK2);
	butt->EnableWindow(TRUE);	
}

#endif
