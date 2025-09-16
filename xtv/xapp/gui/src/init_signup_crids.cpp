#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD) && !defined (PROJECT_WITHOUT_XPUSH)

/****************************************************************************
          InitSignupCrids.cpp : implementation file
/****************************************************************************/

#include "stdafx.h"
#include "testappl.h"
#include "init_signup_crids.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//=============================================================================
// InitSignupCrids dialog
//=============================================================================

InitSignupCrids::InitSignupCrids(CWnd* pParent, hdrProps *props ,char *fileName)
	: CDialog(InitSignupCrids::IDD, pParent)
{
	//{{AFX_DATA_INIT(InitSignupCrids)
	m_user_msg = _T("");
	m_value = _T("");
	//}}AFX_DATA_INIT

	this->props = props;
	this->fileName = fileName;

	for (int i=0; i<MAX_PROPS; i++)
		initVal[i] = "Not Initialize";
}

//=============================================================================
//fill in the GUI list of fields to update
//=============================================================================

BOOL InitSignupCrids::OnInitDialog()
{

	CDialog::OnInitDialog();
	
	//display titles
	CComboBox *m_ComboPropertyName = (CComboBox *)GetDlgItem(IDC_NAMES); 
	int propsNum = props->getPropsNum(); 
	

    for (int i=0; i<propsNum; i++)
	{
		char *temp = props->getPropName(i);
		int sort_i = m_ComboPropertyName->AddString(temp); 
		m_ComboPropertyName->SetItemData(sort_i,i);
	}

	m_ComboPropertyName->SetCurSel(0);
	OnEditchangePName();
		
	FILE *idFile;
	char line[100], val[100];
	int index;

	if (( fopen_s(& idFile, fileName, "r"))!=0)
	{
		UpdateData(TRUE);
		m_user_msg = "cant open file"; 
		UpdateData(FALSE);
		return TRUE; 
	}

	//till EOF
	while (fgets(line,100,idFile)!=NULL)
	{
	  sscanf_s (line,"%d %s",&index,val);
      initVal[index] = val;
	}

	fclose(idFile);

	
	return TRUE;  
}


//=============================================================================
//=============================================================================

void InitSignupCrids::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(InitSignupCrids)
	DDX_Text(pDX, IDC_USER_MSG, m_user_msg);
	DDX_Text(pDX, IDC_VALUE, m_value);
	//}}AFX_DATA_MAP
}

//=============================================================================
//=============================================================================

BEGIN_MESSAGE_MAP(InitSignupCrids, CDialog)
	//{{AFX_MSG_MAP(InitSignupCrids)
	ON_BN_CLICKED(IDOKKK, OnOkkk)
	ON_BN_CLICKED(IDCANCELLL, OnCancelll)
	ON_CBN_SELCHANGE(IDC_NAMES, OnEditchangePName)
	ON_BN_CLICKED(IDCSAVE, OnCsave)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

//=============================================================================
// InitSignupCrids message handlers
//=============================================================================

void InitSignupCrids::OnOkkk() 
{
	CDialog::OnOK();	
}

//=============================================================================
//=============================================================================

void InitSignupCrids::OnCancelll() 
{
	CDialog::OnCancel();	
	
}

//=============================================================================
//=============================================================================

void InitSignupCrids::OnEditchangePName() 
{
	CComboBox *m_ComboPropertyName = (CComboBox *)GetDlgItem(IDC_NAMES);
  E_XSIGNUP_PROP sel_prop = m_ComboPropertyName->GetCurSel();
  E_XSIGNUP_PROP prop_num;

  prop_num = m_ComboPropertyName->GetItemData(sel_prop);
  
  UpdateData(true);
  m_value = initVal[prop_num];
  UpdateData(false);
	
}

//=============================================================================
//=============================================================================

void InitSignupCrids::OnCsave() 
{
	CComboBox *m_ComboPropertyName = (CComboBox *)GetDlgItem(IDC_NAMES);

	E_XSIGNUP_PROP prop_num = m_ComboPropertyName->GetCurSel();
	E_XSIGNUP_PROP prop_num_no_sort = m_ComboPropertyName->GetItemData(prop_num);
	initVal[prop_num_no_sort] = m_value;

	FILE *idFile;
	char propNo[5];

	if (( fopen_s(&idFile, fileName, "w"))!=0)
	{
		UpdateData(TRUE);
		m_user_msg = "failed saving data"; 
		UpdateData(FALSE);
	}

	for(int i=0; i<MAX_PROPS; i++)
	{
		if(initVal[i]!="Not Initialize")
		{
			 sprintf_s (propNo,sizeof (propNo),"%d",i);
			 fputs( propNo, idFile);
			 fputs( "     ", idFile);
			 fputs( initVal[i], idFile);
			 fputs( "\n", idFile);
		}
	}
	
	fclose(idFile);

	UpdateData(TRUE);
	m_user_msg = "Data successfully saved";
	UpdateData(FALSE);
	
}

#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */
