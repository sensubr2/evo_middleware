// RaspAutoTabDlg.cpp : implementation file
//

#include "stdafx.h"
#include "harmonizer.h"
#include "RaspAutoTabDlg.h"
#include <fstream>
#include <iostream>

using namespace std;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CRaspAutoTabDlg dialog


CRaspAutoTabDlg::CRaspAutoTabDlg(CWnd* pParent /*=NULL*/)
	: CPropertyPage(CRaspAutoTabDlg::IDD)
{

	//{{AFX_DATA_INIT(CRaspAutoTabDlg)
	m_checkbox_run = FALSE;
	m_checkbox_validate = FALSE;
	m_target_results_path = _T("");
	m_tests_set_name = _T("");
	m_status = _T("");
	//}}AFX_DATA_INIT
	GetCurrentDirectory( 300,					// size of directory buffer
						(LPTSTR)app_path);      // directory buffer
}


void CRaspAutoTabDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CRaspAutoTabDlg)
	DDX_Control(pDX, IDC_COMBO_TESTSET, m_test_sets);
	DDX_Control(pDX, IDC_LIST_TESTS, m_test_list);
	DDX_Check(pDX, IDC_CHECK_RUN, m_checkbox_run);
	DDX_Check(pDX, IDC_CHECK_VALIDATE, m_checkbox_validate);
	DDX_Text(pDX, IDC_EDIT_TARGET_RESULTS_PATH, m_target_results_path);
	DDV_MaxChars(pDX, m_target_results_path, 39);
	DDX_CBString(pDX, IDC_COMBO_TESTSET, m_tests_set_name);
	DDV_MaxChars(pDX, m_tests_set_name, 63);
	DDX_Text(pDX, IDC_STATIC_STATUS, m_status);
	DDV_MaxChars(pDX, m_status, 40);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CRaspAutoTabDlg, CDialog)
	//{{AFX_MSG_MAP(CRaspAutoTabDlg)
	ON_BN_CLICKED(IDC_BTN_START, OnBtnStart)
	ON_BN_CLICKED(IDC_BTN_ABORT, OnBtnAbort)
	ON_BN_CLICKED(IDC_BUTTON_SELECTALL, OnButtonSelectall)
	ON_BN_CLICKED(IDC_BUTTON_UNSELECTALL, OnButtonUnselectall)
	ON_CBN_SELCHANGE(IDC_COMBO_TESTSET, OnSelchangeComboTestset)
	ON_CBN_DROPDOWN(IDC_COMBO_TESTSET, OnDropdownComboTestset)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////

// set specific bit in the mask, that corresponds to testNumber, return 0 if all ok
int doTest(unsigned int testNumber, char* mask)
{
	if(testNumber > TEST_SET_TABLE_MAXSIZE){
		return 1;
	}
	// test for specific bit in that mask 
	mask[ testNumber / (unsigned int)(sizeof(char)*8) ] |= (char)( ((char)1) << (char)(testNumber % (unsigned int)(sizeof(char)*8)) );
	
	return 0;
}

// CRaspAutoTabDlg message handlers

void CRaspAutoTabDlg::OnBtnStart() 
{
	RASP_AUTO_START_TEST_MESSAGE_struct msg;
	int res;
	int item = 0;

	UpdateData();

	msg.action = ((m_checkbox_run)?1:0) + 2*((m_checkbox_validate)?1:0); // put in the message the check boxes status
	
	strncpy(msg.path,m_target_results_path,ResultsPathLENGTH); // put in msg the target results path
	msg.path[ResultsPathLENGTH]='\0';

	strncpy(msg.testSetTableName,m_tests_set_name,TableNameLen); // put in the message the test set name chosen in the combo box
	msg.testSetTableName[TableNameLen]='\0';

	memset(msg.mask,0,TEST_SET_TABLE_MAXSIZE/8); // zero the memory
	for(item = 0; item < m_test_list.GetItemCount(); ++item)// go over all checked tests, and note that in the mask
	{
		if(BST_CHECKED == m_test_list.GetCheck(item))
		{
			doTest(item,msg.mask);
		}
	}

	res =  SendMessageToIRD(HARM_MSG_RASP_TESTS,
							MSG_LEN,
							RASP_RECORD_AUTO,
							RASP_AUTO_START_TEST_MESSAGE,
							(unsigned char *)&msg,
							0);
	if(res)
	{
		MessageBox("Execution failed!",SYSTEM,MB_ICONHAND | MB_OK);
		return;
	}
	
}

void CRaspAutoTabDlg::OnBtnAbort() 
{
	// TODO: Add your control notification handler code here
/*	
	LVITEM lvItem;
	int nItem;
 
	lvItem.mask = LVIF_TEXT;
	lvItem.iItem = 0;
	lvItem.iSubItem = 0;
	lvItem.pszText = "Sandra C. Anschwitz";
	nItem = m_test_list.InsertItem(&lvItem);

	m_test_list.SetItemText(nItem, 1, ""); // test not done yet

*/
	unsigned char msg = 0; // has no meaning for now
	int res;

	res =  SendMessageToIRD(HARM_MSG_RASP_TESTS,
							MSG_LEN,
							RASP_RECORD_AUTO,
							RASP_AUTO_STOP_MESSAGE,
							(unsigned char *)&msg,
							0);
	if(res)
	{
		MessageBox("Execution failed!",SYSTEM,MB_ICONHAND | MB_OK);
		return;
	}



}

void CRaspAutoTabDlg::OnButtonSelectall() 
{
	// TODO: Add your control notification handler code here
	unsigned int item;

	for(item = 0; item < m_test_list.GetItemCount(); ++item)
		m_test_list.SetCheck(item,TRUE);
	
}

void CRaspAutoTabDlg::OnButtonUnselectall() 
{
	// TODO: Add your control notification handler code here
	unsigned int item;

	for(item = 0; item < m_test_list.GetItemCount(); ++item)
		m_test_list.SetCheck(item,FALSE);
}

void CRaspAutoTabDlg::OnSelchangeComboTestset() 
{
	// TODO: Add your control notification handler code here

	LVITEM lvItem;
	int nItem = 0;
	char path[350];

	int i = m_test_sets.GetCurSel(); // this is 0 based index on the chosen test set, now load it from the file

	ifstream  f;
	char chr[100];
	int set_number = 0;

	sprintf(path,"%s\\DescriptionFolder\\RaspAutoTests.txt",app_path);
	f.open(path);

	if(!f.is_open()){
		return;
	}

	m_test_list.DeleteAllItems();

	// find the corect test set location in file
	do{ 
		f.getline(chr,100,'\n');
		CString str(chr);

		if(f.gcount() == 0){ // error - should not happen, means file changed between events of populating test set list and this one
			f.close();
			return;
		}

		if(str[0] != '\t')	
			set_number++;
	}while(set_number <= i);

	// now read all test found under this test set

	while(1){

		f.getline(chr,100,'\n');
	
		if(f.gcount() == 0 || chr[0] != '\t'){ // no more tests to add, as the file ended (this was the last test set), or we found another test set heading that ends this one
			break;
		}

		lvItem.mask = LVIF_TEXT;
		lvItem.iItem = nItem; // number of item in the list
		lvItem.iSubItem = 0;
		lvItem.pszText = chr;
		m_test_list.InsertItem(&lvItem);

		m_test_list.SetItemText(nItem, 1, ""); // test not done yet
		nItem++;
	}
	f.close();
}



BOOL CRaspAutoTabDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here

	m_test_list.SetExtendedStyle(LVS_EX_CHECKBOXES);

	// create 2 colums in the test control box (where i choose what tests to run)
	LVCOLUMN lvColumn;
	int nCol;

	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 120;
	lvColumn.pszText = "Test Name";
	nCol = m_test_list.InsertColumn(0, &lvColumn);	

	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 100;
	lvColumn.pszText = "Status";
	m_test_list.InsertColumn(1, &lvColumn);

	/* Alex : this should be moved to ctor - fixing bug Aner found
	GetCurrentDirectory(300,					// size of directory buffer
					(LPTSTR)app_path);      // directory buffer
	*/
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

// we should populate the combo box with the availiable test set names from the file
void CRaspAutoTabDlg::OnDropdownComboTestset() 
{
	// TODO: Add your control notification handler code here
	ifstream  f;
	char chr[100];
	char path[350];
	
	//unsigned int item;

	sprintf(path,"%s\\DescriptionFolder\\RaspAutoTests.txt",app_path);
	f.open(path);

	if(!f.is_open()){
		return;
	}

	m_test_sets.ResetContent();

	// add all test set names from the file
	while(1){
		f.getline(chr,100,'\n');

		CString str(chr);
		//str.SetSysString(&chr);

		if(f.gcount() == 0)
			break;

		if(str[0] != '\t')	
			m_test_sets.AddString(str);
	}
	f.close();
}
