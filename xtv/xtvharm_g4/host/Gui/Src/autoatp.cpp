// AutoATP.cpp : implementation file
//

#include "stdafx.h"
#include "harmonizer.h"
#include "AutoATP.h"
#include "fsautotst_cmn.h"
#include "FileTransfer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#define FS_TIME_OUT		15000

CFSAutoStatus FSAutoStatDlg;


/////////////////////////////////////////////////////////////////////////////
// CAutoATP property page

IMPLEMENT_DYNCREATE(CAutoATP, CPropertyPage)

CAutoATP::CAutoATP() : CPropertyPage(CAutoATP::IDD)
{
	//{{AFX_DATA_INIT(CAutoATP)
	m_cbx_stop_in_error = FALSE;
	//}}AFX_DATA_INIT
}

CAutoATP::~CAutoATP()
{
}



void CAutoATP::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAutoATP)
	DDX_Control(pDX, IDC_STATIC_FSAUTO_HELP, m_str_fsauto_help);
	DDX_Control(pDX, IDC_CLEAR_ALL_TESTS, m_btn_clear_all_tests);
	DDX_Control(pDX, IDC_SET_ALL_TESTS, m_btn_set_all_tests);
	DDX_Control(pDX, IDC_BUTTON_FSAUTO_RUN, m_btn_run);
	DDX_Check(pDX, IDC_CHECK_FS_AUTO_STOP_IN_ERROR, m_cbx_stop_in_error);
	//}}AFX_DATA_MAP
	DDX_Control(pDX, IDC_LIST6, m_ctlchecklist_tests_list);
}


BEGIN_MESSAGE_MAP(CAutoATP, CPropertyPage)
	//{{AFX_MSG_MAP(CAutoATP)
	ON_BN_CLICKED(IDC_BUTTON_FSAUTO_RUN, OnButtonFsautoRun)
	ON_BN_CLICKED(IDC_SET_ALL_TESTS, OnFsAutoSetAllTests)
	ON_BN_CLICKED(IDC_CLEAR_ALL_TESTS, OnFsAutoClearAllTests)
	ON_LBN_SELCHANGE(IDC_LIST6, OnSelchangeTestsList)
	//}}AFX_MSG_MAP
	ON_CLBN_CHKCHANGE(IDC_LIST6, OnCheckchangeTestsList1)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CAutoATP message handlers

/*============================================================================*\
  \Function : all_tests_are_selected
  \Description: Check if all the tests was detected to be auto-tested.
  \Parameters: None
  \Returns: BOOL - 
              TRUE - If all tests are selected.
			  FALSE - If not all the tests selected.
\*============================================================================*/
void CAutoATP::stoc(XUSHORT in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[1] = (XUCHAR) in & 0x000000FF;
    ret[0] = (XUCHAR) ((in) >> 8);
	memcpy (out, ret, 2);

	return;
}

/*============================================================================*\
  \Function : all_tests_are_selected
  \Description: Check if all the tests was detected to be auto-tested.
  \Parameters: None
  \Returns: BOOL - 
              TRUE - If all tests are selected.
			  FALSE - If not all the tests selected.
\*============================================================================*/
BOOL CAutoATP::all_tests_are_selected() 
{

	int num_select = 0;

	for (int i=0; i < m_ctlchecklist_tests_list.GetCount(); i++)
	{
		bool check  = m_ctlchecklist_tests_list.GetCheck(i);
		if (check == true)
			num_select++;
	}

	// If num of selected tests equal to the whole test number 
	// then all tests were selected.
	if (num_select == m_ctlchecklist_tests_list.GetCount())
		return TRUE;
	else
		return FALSE;

} /* fill_tests_in_msg_data */

/*============================================================================*\
  \Function fill_tests_in_msg_data
  \Description: Fill in the msg_data buffer all the tests needed to be tested.
  \             The message data buffer will contains the following format :
  \
  \    byte    byte   byte    . . .   byte    byte 
  \    num #0  num #2 num #4        num n*2  n*2+2            
  \   -----------------------------------------------
  \   | stop  | test | test | . . . | test | 0xFFFF |
  \   |in err |  #1  |  #2  | . . . |  #n  |end-msg |   
  \   -----------------------------------------------
  \
  \ NOTE : If in the first test we put 0xABCD, it means we are making 
  \        auto-test on ALL the File-System tests.
  \
  \Parameters: 
    _in_   item	- message item directed for the specific application.
  \Returns: 
     TRUE : If there is at least one test selected.
	 FALSE : If no test was selected.
\*============================================================================*/
bool CAutoATP::fill_tests_in_msg_data(XUCHAR	 msg_data[MSG_LEN]) 
{
	int cur_position = 0;
	bool test_selected = FALSE;

	/* First, fill the "Stop_In_Error" flag to first 2 bytes. */
	stoc(XUSHORT(m_cbx_stop_in_error), &msg_data[cur_position]);
	cur_position += 2;

	if (all_tests_are_selected())
	{
		stoc(HARM_FS_ALL_SIGN_VALUE, &msg_data[cur_position]);
		cur_position += 2;
		return TRUE;
	}

	for (int i=0;i<m_ctlchecklist_tests_list.GetCount();i++)
	{
		bool check  = m_ctlchecklist_tests_list.GetCheck(i);
		if (check == true)
		{
			int testNum = (int)m_ctlchecklist_tests_list.GetItemData(i);
			stoc(testNum, &msg_data[cur_position]);
			cur_position += 2;
			test_selected = TRUE;
		}
	}


	stoc(HARM_FS_END_OF_TESTS, &msg_data[cur_position]);
	cur_position += 2;

	return test_selected;
} /* fill_tests_in_msg_data */


void CAutoATP::OnButtonFsautoRun() 
{
	XUCHAR	 msg_data[MSG_LEN];
	XULONG app_id, add1, add2, time_out;
	CString text;
	bool test_select;

	UpdateData(TRUE);

	 /* Now fill the msg_data buffer with all the tests needed to be tested. */
    test_select = fill_tests_in_msg_data(msg_data);

	// If there is no test that selected open a messagebox and return.
	if (!test_select)
	{
		MessageBox("Please make your selection !",NULL,MB_ICONHAND | MB_OK);
		return;
	}

	/* Send the updated message to the IRD. */
	/* It send to the File-System app_id with a new message type. */
	app_id = 1;
	add1 = 37;
	add2 = 0;
	time_out = (XULONG) FS_TIME_OUT;

	int res = SendMessageToIRD(app_id, MSG_LEN - 1, add1, add2, (XUCHAR*)msg_data, 0, FS_TIME_OUT);

	// Set the appropriate flag to FALSE, when starting to run.
	FSAutoStatDlg.SetTestFinishFlag(FALSE);
	FSAutoStatDlg.DoModal();

}

void CAutoATP::OnFsAutoSetAllTests() 
{
	// TODO: Add your control notification handler code here
	
	// omer
	for (int i=0;i<m_ctlchecklist_tests_list.GetCount();i++)
	{
		m_ctlchecklist_tests_list.SetCheck(i,1);	
	}


}

void CAutoATP::OnFsAutoClearAllTests() 
{
	// TODO: Add your control notification handler code here
	
	for (int i=0;i<m_ctlchecklist_tests_list.GetCount();i++)
	{
		m_ctlchecklist_tests_list.SetCheck(i,0);	
	}

}

BOOL CAutoATP::OnInitDialog() 
// NOTE : In order to add a new test to be checked automaticaly 
//        you have to do the following steps :
//		  - Add the test string to this function using the
//		    the "AddString" function.
//		  - Add the 2 other lines as made to each of tests.
//		  - Add the corresponding HELP line for the new test
//		    to the function : OnSelchangeTestsList below.
{
	CPropertyPage::OnInitDialog();
	
	int i=0;
     m_ctlchecklist_tests_list.ResetContent();
     m_ctlchecklist_tests_list.SetCheckStyle( BS_AUTOCHECKBOX );
//   m_ctlchecklist_tests_list.SetCheckStyle( BS_AUTO3STATE );
//   m_ctlchecklist_tests_list.SetCheckStyle( BS_3STATE );
     
	 // Test 200
	 i = m_ctlchecklist_tests_list.AddString(" Test 200");
	 m_ctlchecklist_tests_list.SetItemData(i,test_200);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 201
	 i = m_ctlchecklist_tests_list.AddString(" Test 201");
	 m_ctlchecklist_tests_list.SetItemData(i,test_201);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 212
	 i = m_ctlchecklist_tests_list.AddString(" Test 212");
	 m_ctlchecklist_tests_list.SetItemData(i,test_212);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 300
	 i = m_ctlchecklist_tests_list.AddString(" Test 300");
	 m_ctlchecklist_tests_list.SetItemData(i,test_300);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 301
	 i = m_ctlchecklist_tests_list.AddString(" Test 301");
	 m_ctlchecklist_tests_list.SetItemData(i,test_301);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 302
	 i = m_ctlchecklist_tests_list.AddString(" Test 302");
	 m_ctlchecklist_tests_list.SetItemData(i,test_302);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 305
	 i = m_ctlchecklist_tests_list.AddString(" Test 305");
	 m_ctlchecklist_tests_list.SetItemData(i,test_305);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );

	 // Test 600
	 i = m_ctlchecklist_tests_list.AddString(" Test 600");
	 m_ctlchecklist_tests_list.SetItemData(i,test_600);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 601
	 i = m_ctlchecklist_tests_list.AddString(" Test 601");
	 m_ctlchecklist_tests_list.SetItemData(i,test_601);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 602
	 i = m_ctlchecklist_tests_list.AddString(" Test 602");
	 m_ctlchecklist_tests_list.SetItemData(i,test_602);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 603
	 i = m_ctlchecklist_tests_list.AddString(" Test 603");
	 m_ctlchecklist_tests_list.SetItemData(i,test_603);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );

	 // Test 604
	  i = m_ctlchecklist_tests_list.AddString(" Test 604");
	 m_ctlchecklist_tests_list.SetItemData(i,test_604);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 605
	 i = m_ctlchecklist_tests_list.AddString(" Test 605");
	 m_ctlchecklist_tests_list.SetItemData(i,test_605);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
     
	 // Test 606
	 i = m_ctlchecklist_tests_list.AddString(" Test 606");
	 m_ctlchecklist_tests_list.SetItemData(i,test_606);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );

	 // Test 700
	 i = m_ctlchecklist_tests_list.AddString(" Test 700");
	 m_ctlchecklist_tests_list.SetItemData(i,test_700);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
		
	  // Test 701
	 i = m_ctlchecklist_tests_list.AddString(" Test 701");
	 m_ctlchecklist_tests_list.SetItemData(i,test_701);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );

	  // Test 702
	 i = m_ctlchecklist_tests_list.AddString(" Test 702");
	 m_ctlchecklist_tests_list.SetItemData(i,test_702);
     m_ctlchecklist_tests_list.SetCheck( 0, 0 );
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CAutoATP::OnSelchangeTestsList() 
{
	// TODO: Add your control notification handler code here
	int indx,test_num;
	CString text;

	TRACE( "CAutoATP::OnSelchangeTestsList\n" );


	indx = m_ctlchecklist_tests_list.GetCurSel();
	test_num = m_ctlchecklist_tests_list.GetItemData(indx);

     switch(test_num)
		{
           case test_200:
			   text.Format("Test 200 - Management of the FS when DATA of 2 clusters length is written to new files.\n");
               break;

		   case test_201:
			   text.Format("Test 201 - Reading the content of a 2 cluster file.\n");
               break;
           
		   case test_212:
			   text.Format("Test 212 - Creating, renaming and removing files in a complex directory complex.\n");
               break;

           case test_300:
			   text.Format("Test 300 - Management of the FS when a new MPEG file is created.\n");
               break;

           case test_301:
			   text.Format("Test 301 - Management of the FS when a new MPEG file is written.\n");
               break;

           case test_302:
			   text.Format("Test 302 - Management of the FS when an MPEG file is read.\n");
               break;

           case test_305:
			   text.Format("Test 305 - Performing management of multiple data and MPEG files.\n");
               break;

           case test_600:
			   text.Format("Test 600 - Creating and writing data file during recording of an MPEG file.\n");
               break;

           case test_601:
			   text.Format("Test 601 - Starting recording an MPEG file during the recording of another MPEG file.\n");
               break;

           case test_602:
			   text.Format("Test 602 - Different tasks are writing to different DATA files simultaneously.\n");
               break;

           case test_603:
			   text.Format("Test 603 - Writing simultaneously to 2 different MPEG files and read a DATA file.\n");
               break;

           case test_604:
			   text.Format("Test 604 - Reading an MPEG file during the recording of 2 other MPEG files.\n");
               break;

           case test_605:
			   text.Format("Test 605 - Performing several FS operations (create/write/rename/delete file), during writing to MPEG file. \n");
               break;

           case test_606:
			   text.Format("Test 606 - Performing several FS operations (create/write/rename/delete file), during reading from MPEG file.\n");
               break;

		   case test_700:
			   text.Format("Test 700 - Performing several FS API (create/write/rename/delete file).\n");
               break;
		   case test_701:
			   text.Format("Test 701 - Performing 2 tasks first read second write  (create/write/rename/delete file).\n");
			   break;
			case test_702:
			   text.Format("Test 701 - Performing 2 tasks first read second write  (create/write/rename/delete file).\n");
			   break;
		   default :
			   text.Format("DEFAULT - You have to insert help for this test !!!\n");
               break;

        }
 
	m_str_fsauto_help.SetWindowText(text);

}

void CAutoATP::OnCheckchangeTestsList1() 
{
	// TODO: Add your control notification handler code here
	TRACE( "CAutoATP::OnCheckchangeTestsList1\n" );	
}

void CAutoATP::DisplayStatus(int test_num) 
{
	char msg_print[100];
	CString text, text1;

	if (test_num != 999)
		sprintf(msg_print,"FS Automation is running test #%d",test_num);
	else
	{
		FSAutoStatDlg.m_btn_fsauto_cancel.SetWindowText("O.K.");
		sprintf(msg_print,"FS Automation is Completed !!!");
		FSAutoStatDlg.SetTestFinishFlag(TRUE);
	}

 	text.Format(msg_print);

	FSAutoStatDlg.m_str_fsauto_status_text.SetWindowText(text);

}
