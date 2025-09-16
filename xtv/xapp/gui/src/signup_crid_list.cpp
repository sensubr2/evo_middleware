#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD)&& !defined (PROJECT_WITHOUT_XPUSH)

/**************************************************************
		cridList.cpp : implementation file
**************************************************************/

#include "stdafx.h"
#include "testappl.h"
#include "signup_crid_list.h"
#include "edit_crids.h"
#include "add_crid.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//=====================================================================
//=====================================================================

cridList::cridList(CWnd* pParent /*=NULL*/)
	: CDialog(cridList::IDD, pParent)
{
	//{{AFX_DATA_INIT(cridList)
	//}}AFX_DATA_INIT
}


//=====================================================================
//=====================================================================

cridList::cridList(CWnd* pParent,char *type) 
: CDialog(cridList::IDD,pParent)
{
	this->type = type;
	this->props = NULL;
	this->addPpage = (SignupTempAdd *)pParent;
}

//=====================================================================
//=====================================================================

cridList::cridList(CWnd *pPag, hdrProps *props)
: CDialog(cridList::IDD,pPag)
{
	type = NULL;
	this->props = props;
	pPage = (CXPushPage *)pPag;
}

//=====================================================================
//=====================================================================

BOOL cridList::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_msgColor.SetTextColor(RGB(2,30,236));
	m_titleColor.SetTextColor(RGB(64,123,35));
	bool enable;

	//display crid list
	if(type!=NULL)
	{
		readCridFile();
		UpdateData(TRUE);
		m_title = type;
		m_msg = "Select CRID(s) to be added";
		UpdateData(FALSE);
		enable = true;
	}
	//display titles list
	else
	{
		UpdateData(TRUE);
		m_title = "Signup Properties";
		m_msg = "Select Signup properties to be displayed";
		UpdateData(FALSE);
		displayTitles();
		enable = false;
	}

	CButton *butt= (CButton *)GetDlgItem(IDC_REMOVE_BUTT);
	butt->ShowWindow(enable);
	butt= (CButton *)GetDlgItem(IDC_EDIT);
	butt->ShowWindow(enable);
	butt= (CButton *)GetDlgItem(IDC_ADD_CRIDS);
	butt->ShowWindow(enable);
	butt= (CButton *)GetDlgItem(IDC_SAVE);
	butt->ShowWindow(enable);

	return TRUE;
}

//=====================================================================
//=====================================================================

void cridList::readCridFile()
{
	char crid[MAX_CRID_SIZE];
	CListBox *listCtrl;
	FILE *idFile;

	if (( fopen_s(&idFile,CRIDS_FILE_NAME, "r"))!=0)
	{
		UpdateData(TRUE);
		m_msg = "cant open crids file"; 
		UpdateData(FALSE);
		return; 
	}

	//till EOF
	while (fgets(crid,MAX_CRID_SIZE-1,idFile)!=NULL)
		if (strstr(crid, type) != NULL) //display only crids from type "type"
		{
			sscanf (crid,"%s",crid);
			m_cridList.AddString(crid);
		}

	fclose(idFile);

}

//=====================================================================
//=====================================================================

void cridList::displayTitles()
{
	UpdateData(TRUE);

	int propsNum = props->getPropsNum();

	int j=0;
	while(j<propsNum)	
	{
		char *p = props->getPropDispName(j);
		m_cridList.AddString(p);
		j++;
	}

	//CRID and ID always selected

	m_cridList.SelItemRange(TRUE,0,1);

	UpdateData(TRUE);
}

//=====================================================================
//=====================================================================

void cridList::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(cridList)
	  DDX_Text(pDX,IDC_MSG, m_msg);
	  DDX_Text(pDX,IDC_TITLE, m_title);
	  DDX_Control(pDX, IDC_MSG, m_msgColor);
	  DDX_Control(pDX, IDC_TITLE, m_titleColor);
	  DDX_Control(pDX, IDC_LIST, m_cridList);	  
	//}}AFX_DATA_MAP
}

//=====================================================================
//=====================================================================

BEGIN_MESSAGE_MAP(cridList, CDialog)
	//{{AFX_MSG_MAP(cridList)
	ON_BN_CLICKED(IDC_EDIT, OnEdit)
	ON_BN_CLICKED(IDC_SAVE, OnSave)
	ON_BN_CLICKED(IDC_ADD_CRIDS, OnAdd) 
	ON_LBN_DBLCLK(IDC_LIST, OnDblclkList)
	ON_BN_CLICKED(IDC_REMOVE_BUTT, OnRemove)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

//=====================================================================
//=====================================================================

void cridList::OnOK() 
{
	CString choosenCrids[MAX_CRIDS];
	int choosenProps[MAX_PROPS];

	int count = m_cridList.GetCount();
	int listNum = 0;

	if(!type)
		m_cridList.SelItemRange(TRUE,0,1);
   
   //copy choosen crids/props into choosen array
	for ( int i = 0; i < count; i++ )
	{
		if (m_cridList.GetSel(i) > 0 )
		{
			if (type)
				m_cridList.GetText( i, choosenCrids[listNum]);
			else
				choosenProps[listNum] = i;

			listNum++;
		}
    }
	if (!type)
		pPage->changeDispMode(choosenProps,listNum);
	else
		addPpage->fillCrids(choosenCrids,listNum);

	CDialog::OnOK();
}

//=====================================================================
//=====================================================================

void cridList::OnCancel() 
{
	CDialog::OnCancel();
}

//=====================================================================
//=====================================================================

void cridList::OnDblclkList()
{
	OnEdit();
}

//=====================================================================
//=====================================================================

void cridList::OnEdit() 
{
	CString SelectedItem;
	editCrids Dlg;
	int count = m_cridList.GetCount();
	int i;

	for ( i = 0; i < count; i++ )
		if (m_cridList.GetSel(i) > 0 )
		{
			m_cridList.GetText( i, SelectedItem);
			break;
		}

	Dlg.m_EditField.Format("%s", SelectedItem);

	if( Dlg.DoModal() )
	{
		m_cridList.DeleteString(i);

		LPTSTR NewItem;

		NewItem = Dlg.m_EditField.GetBuffer(MAX_CRID_SIZE);
		m_cridList.InsertString(i, NewItem);
		m_cridList.SetCurSel(i);
	}
	Dlg.m_EditField.ReleaseBuffer();

}

//=====================================================================
//=====================================================================

void cridList::OnRemove() 
{
	int count = m_cridList.GetCount();

	for ( int i = 0; i < count; i++ )
		if (m_cridList.GetSel(i) > 0 )
			m_cridList.DeleteString(i);
}

//=====================================================================
//=====================================================================

void cridList::OnAdd()   
{
	CString newCrids[MAX_CRIDS];

	AddNewCrid Dlg(NULL,newCrids);
	Dlg.DoModal();

	int i=0;
	while(!newCrids[i].IsEmpty())
	{
		m_cridList.AddString(newCrids[i]);
		i++;
	}

}

//=====================================================================
//save new crids list to crids_list file
//=====================================================================

void cridList::OnSave() 
{
	char crid[MAX_CRID_SIZE];
	CListBox *listCtrl;
	FILE *idCridFile, *idTempFile;

	UpdateData(TRUE);

	if (( fopen_s(&idCridFile,CRIDS_FILE_NAME, "r"))!=0 || 
		(idTempFile = tmpfile()) == NULL )
	{
		m_msg = "failed saving crids data"; 
		return; 
	}

	//copy only crids not from type "type" to temp file
	while (fgets(crid,MAX_CRID_SIZE-1,idCridFile)!=NULL)
		if (strstr(crid, type) == NULL) 
			fputs( crid,idTempFile );

	fclose(idCridFile);

	//copy from list to temp file
	int count = m_cridList.GetCount();
	for ( int i = 0; i < count; i++ )
	{
		m_cridList.GetText( i,crid);
		fputs( crid,idTempFile );
		fputs( "\n",idTempFile );
	}
	
	if (( fopen_s(&idCridFile,CRIDS_FILE_NAME,"w"))!=0)
	{
		m_msg = "failed saving crids data"; 
		return; 
	}

	fseek( idTempFile ,0, SEEK_SET);

	//copy temp file to crid_list file
	while (fgets(crid,MAX_CRID_SIZE-1,idTempFile)!=NULL)
		fputs( crid, idCridFile);
	
	fclose(idCridFile);
	_rmtmp();

	m_msg = "Crids saved successfully";
	UpdateData(FALSE);
}

#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */
