/*************************************************************************
						 SignupUpdateDlg.cpp 

implementation file of  SignupUpdateDlg.h class.
**************************************************************************/

#include "stdafx.h"
#include "testappl.h"
#include "signup_update_dlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD)&& !defined (PROJECT_WITHOUT_XPUSH)

//=============================================================================
//ctor
//=============================================================================

SignupUpdateDlg::SignupUpdateDlg (XSIGNUP_HANDLE signup_handle,hdrProps *props,XCATHANDLE cat_handle)
	: CDialog(SignupUpdateDlg::IDD)
{
	this->props = props;
	this->signup_handle = signup_handle;
	catHandle = cat_handle;
	props->readCurrVal(signup_handle,0);

}

//=============================================================================
//fill in the GUI list of fields to update
//=============================================================================

BOOL SignupUpdateDlg::OnInitDialog()
{

	CDialog::OnInitDialog();
	
	//display titles
	CComboBox *m_ComboPropertyName = (CComboBox *)GetDlgItem(IDC_PRO_NAME); 
	int propsNum = props->getPropsNum(); 

    for (int i=0; i<propsNum; i++)
	{
		//not displaying private data
		if (i!=E_XSIGNUP_PROP_PRIV_DATA_RAM && i!= E_XSIGNUP_PROP_PRIV_DATA_DISK)
		{
			int sort_i = m_ComboPropertyName->AddString(props->getPropName(i)); 
			m_ComboPropertyName->SetItemData(sort_i,i);
		}

	}

	m_ComboPropertyName->SetCurSel(0);
	OnSelchangePropertyName();

	return TRUE;  
}

//=============================================================================
//update the receiven property
//=============================================================================

void SignupUpdateDlg::UpdateProperty ( E_XSIGNUP_PROP prop_num, char *prop_value) 
{

    XSTATUS stat;
	stat = props->setCurrProp(signup_handle,prop_num,prop_value);

	//inform catalog programs which belong to signup
	if (stat==X_OK)
	{
		stat = XAPP_PUSH_PropagateProperty( catHandle,signup_handle,prop_num);
		if(stat!=X_OK)
			displayMsg("ERROR while updating catalog");
	}

	else
		displayMsg("ERROR while updating property data");

	if (stat==X_OK)
		displayMsg("data was successfully update");

}

//=============================================================================
//handle to update button
//=============================================================================

void SignupUpdateDlg::OnUpdate() 
{
	
	CComboBox *m_ComboPropertyName = (CComboBox *)GetDlgItem(IDC_PROPERTY_NAME);
	CEdit *m_EditPropertyValue = (CEdit *)GetDlgItem(IDC_PROPERTY_VALUE);
	E_XSIGNUP_PROP prop_num = m_ComboPropertyName->GetCurSel();
	E_XSIGNUP_PROP prop_num_no_sort = m_ComboPropertyName->GetItemData(prop_num);
	char prop_value[MAX_CRID_SIZE];
	m_EditPropertyValue->GetWindowText ( prop_value, MAX_CRID_SIZE );
	
	UpdateProperty ( prop_num_no_sort, prop_value );
		
}

//=============================================================================
//=============================================================================

void SignupUpdateDlg::OnOk()
{
	CDialog::OnOK();
}

//=============================================================================
//=============================================================================

void SignupUpdateDlg::OnSelchangePropertyName() 
{

  CComboBox *m_ComboPropertyName = (CComboBox *)GetDlgItem(IDC_PRO_NAME);
  E_XSIGNUP_PROP sel_prop = m_ComboPropertyName->GetCurSel();
  E_XSIGNUP_PROP prop_num;
  bool bVal;
  XSTATUS stat;

  prop_num = m_ComboPropertyName->GetItemData(sel_prop);
  
  stat = props->readCurrVal(signup_handle, prop_num);

  if (stat==X_OK)
  { 
	  if (!props->isInit(prop_num))
		  	SetDlgItemText(IDC_PROPERTY_VALUE, "Not Initialize");
	  else
	  {
			switch ( props->getPropType(prop_num) )
			{
				case E_XPROP_TYPE_STRING:
					SetDlgItemText(IDC_PROPERTY_VALUE, (const char *)props->getCurrVal(prop_num));
					displayMsg(" Insert string data type");
					return;

				case E_XPROP_TYPE_BOOLEAN:
					 bVal = (bool *)props->getCurrVal(prop_num);
					 if (bVal)
						SetDlgItemText(IDC_PROPERTY_VALUE, "XTRUE");
					 else
						 SetDlgItemText(IDC_PROPERTY_VALUE, "XFALSE");

					 displayMsg(" Insert boolean data type (0/1)");
					 return;

				case E_XPROP_TYPE_ULONG:
					displayMsg(" Insert ULONG data type");
					break;
                case E_XPROP_TYPE_UCHAR:
					displayMsg("Insert UCHAR data type");
					break;
				case E_XPROP_TYPE_CHAR:
					displayMsg(" Insert CHAR data type");
					break;
				case E_XPROP_TYPE_LONG:
					displayMsg(" Insert LONG data type");
					break;
				case E_XPROP_TYPE_USHORT:     
					displayMsg(" Insert USHORT data type");
					break;
				case E_XPROP_TYPE_SHORT:
					displayMsg(" Insert SHORT data type");
					break;
	
		    }
	        SetDlgItemInt(IDC_PROPERTY_VALUE,(unsigned long)props->getCurrVal(prop_num));
	  }
	}
	else 
		displayMsg("ERROR while reading property data");
  
}

//=============================================================================
//display thr receiven msg to GUI
//=============================================================================

void SignupUpdateDlg::displayMsg(char *msg)
{
	UpdateData(TRUE);
	m_msg = msg;
	UpdateData(FALSE);
}

void SignupUpdateDlg::OnCancel()
{
   CDialog::OnCancel();
}
//=============================================================================
//=============================================================================

void SignupUpdateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(SignupUpdateDlg)
	DDX_Text(pDX,IDC_UPDATE_MSG, m_msg);
	//}}AFX_DATA_MAP
}

//=============================================================================
//=============================================================================

BEGIN_MESSAGE_MAP(SignupUpdateDlg, CDialog)
	//{{AFX_MSG_MAP(SignupUpdateDlg)
	ON_BN_CLICKED(ID_UPDATE, OnUpdate)
	ON_BN_CLICKED(ID_OK1, OnOk)
	ON_BN_CLICKED(IDCANCEL1,OnCancel)
	ON_CBN_SELCHANGE(IDC_PRO_NAME, OnSelchangePropertyName)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

//=============================================================================
//=============================================================================

#endif  /* DirecTV */
