// RaspAutoTabDlg.cpp : implementation file
//

#include "stdafx.h"
#include "harmonizer.h"
#include "PRATabDlg.h"
#include "RaspAutoTabDlg.h" // for the doTest

#include "Mmsystem.h"
#pragma comment(lib, "Winmm.lib")

#define PRAGUI
#include "PRAmessageparser.h" // for the engine part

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


CPRATabDlg::CPRATabDlg(CWnd* pParent /*=NULL*/)
	: CPropertyPage(CPRATabDlg::IDD)
{

	//{{AFX_DATA_INIT(CRaspAutoTabDlg)
	//m_checkbox_run = FALSE;
	//m_checkbox_validate = FALSE;
	m_target_results_path = _T("a:");
	m_tests_set_name = _T("");
	m_status = _T("");
	m_target_msg = _T("");
	//}}AFX_DATA_INIT
	GetCurrentDirectory( 300,					// size of directory buffer
						(LPTSTR)app_path);      // directory buffer
	m_pToolTip = NULL;

}
CPRATabDlg::~CPRATabDlg(){
	 delete m_pToolTip;
}

void CPRATabDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPRATabDlg)
	DDX_Control(pDX, IDC_BUTTON_DEBUG_ENABLE, m_btn_dbg_enable);
	DDX_Control(pDX, IDC_BUTTON_DEBUG_DISABLE, m_btn_dbg_disable);
	DDX_Control(pDX, IDC_RICHEDIT_NEXTOP, m_crichedit_nextop);
	DDX_Control(pDX, IDC_RICHEDIT_CUROP, m_crichedit_curop);
	DDX_Control(pDX, IDC_EDIT_TARGET_RESULTS_PATH, m_cedit_target_results_path);
	DDX_Control(pDX, IDC_RICHEDIT_HELP, m_crichedit_help);
	DDX_Control(pDX, IDC_EDIT_TARGETMSG, m_cedit_target_msg);
	DDX_Control(pDX, IDC_BTN_START, m_btn_Start);
	DDX_Control(pDX, IDC_BTN_ABORT, m_btn_Abort);
	DDX_Control(pDX, IDC_BTN_FAIL, m_btn_FAIL);
	DDX_Control(pDX, IDC_BTN_OK, m_btn_OK);
	DDX_Control(pDX, IDC_BTN_CUROP_BMP, m_curOpImage);
	DDX_Control(pDX, IDC_LIST_XCONINFO, m_XConInfo_list);
	DDX_Control(pDX, IDC_COMBO_TESTSET, m_test_sets);
	DDX_Control(pDX, IDC_LIST_TESTS, m_test_list);
	DDX_Text(pDX, IDC_EDIT_TARGET_RESULTS_PATH, m_target_results_path);
	DDV_MaxChars(pDX, m_target_results_path, 39);
	DDX_CBString(pDX, IDC_COMBO_TESTSET, m_tests_set_name);
	DDV_MaxChars(pDX, m_tests_set_name, 63);
	DDX_Text(pDX, IDC_STATIC_STATUS, m_status);
	DDV_MaxChars(pDX, m_status, 40);
	DDX_Text(pDX, IDC_EDIT_TARGETMSG, m_target_msg);
	DDV_MaxChars(pDX, m_target_msg, 256);
	DDX_Text(pDX, IDC_RICHEDIT_HELP, m_richedit_help);
	DDV_MaxChars(pDX, m_richedit_help, 2000);
	DDX_Text(pDX, IDC_RICHEDIT_CUROP, m_CurOpStr);
	DDX_Text(pDX, IDC_RICHEDIT_NEXTOP, m_NextOpStr);
	DDX_Text(pDX, IDC_STATIC_NEXTOP_TIME, m_next_op_time);
	DDX_Text(pDX, IDC_STATIC_CUROP_TIME, m_cur_op_time);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CPRATabDlg, CDialog)
	//{{AFX_MSG_MAP(CPRATabDlg)
	ON_BN_CLICKED(IDC_BTN_START, OnBtnStart)
	ON_BN_CLICKED(IDC_BTN_ABORT, OnBtnAbort)
	ON_BN_CLICKED(IDC_BTN_OK, OnBtnOk)
	ON_BN_CLICKED(IDC_BTN_FAIL, OnBtnFail)
	ON_BN_CLICKED(IDC_BUTTON_SELECTALL, OnButtonSelectall)
	ON_BN_CLICKED(IDC_BUTTON_UNSELECTALL, OnButtonUnselectall)
	ON_CBN_SELCHANGE(IDC_COMBO_TESTSET, OnSelchangeComboTestset)
	ON_CBN_DROPDOWN(IDC_COMBO_TESTSET, OnDropdownComboTestset)
	ON_WM_PAINT()
	ON_NOTIFY(HDN_ITEMCLICK, IDC_LIST_TESTS, OnItemclickListTests)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_TESTS, OnItemchangedListTests)
	ON_NOTIFY(NM_CLICK, IDC_LIST_XCONINFO, OnClickListXconinfo)
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_BUTTON_DEBUG_ENABLE, OnButtonDebugEnable)
	ON_BN_CLICKED(IDC_BUTTON_DEBUG_DISABLE, OnButtonDebugDisable)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////

// set specific bit in the mask, that corresponds to testNumber, return 0 if all ok
/*
int doTest(unsigned int testNumber, char* mask)
{
	if(testNumber > TEST_SET_TABLE_MAXSIZE){
		return 1;
	}
	// test for specific bit in that mask 
	mask[ testNumber / (unsigned int)(sizeof(char)*8) ] |= (char)( ((char)1) << (char)(testNumber % (unsigned int)(sizeof(char)*8)) );
	
	return 0;
}
*/
// CPRATabDlg message handlers

void CPRATabDlg::OnBtnStart() 
{
//	RASP_AUTO_START_TEST_MESSAGE_struct msg;
	int item = 0;
	char mask[PRA_TEST_SET_TABLE_MAXSIZE/8];

	UpdateData();

	memset(mask,0,PRA_TEST_SET_TABLE_MAXSIZE/8); // zero the memory
	for(item = 0; item < m_test_list.GetItemCount(); ++item)// go over all checked tests, and note that in the mask
	{
		if(BST_CHECKED == m_test_list.GetCheck(item))
		{
			doTest(item,mask);
		}
	}

	PRA_Target_Start(m_target_results_path.GetBuffer(PRAResultsPathLENGTH),
					 m_tests_set_name.GetBuffer(tableNameLen), 
					 mask);
	
}

void CPRATabDlg::OnBtnAbort() 
{
	PRA_Target_Abort();

}

void CPRATabDlg::OnBtnOk() 
{
	PRA_OK();

}
void CPRATabDlg::OnBtnFail() 
{
	PRA_FAIL();

}

void CPRATabDlg::OnButtonSelectall() 
{
	// TODO: Add your control notification handler code here
	unsigned int item;

	for(item = 0; item < m_test_list.GetItemCount(); ++item)
		m_test_list.SetCheck(item,TRUE);
	
}

void CPRATabDlg::OnButtonUnselectall() 
{
	// TODO: Add your control notification handler code here
	unsigned int item;

	for(item = 0; item < m_test_list.GetItemCount(); ++item)
		m_test_list.SetCheck(item,FALSE);
}

void CPRATabDlg::OnSelchangeComboTestset() 
{
	// TODO: Add your control notification handler code here

	LVITEM lvItem;
	int nItem = 0;
	char path[350];

	int i = m_test_sets.GetCurSel(); // this is 0 based index on the chosen test set, now load it from the file

	ifstream  f;
	char chr[100];
	int set_number = 0;

	sprintf(path,"%s\\DescriptionFolder\\PlayRecAutoTests.txt",app_path);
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
		lvItem.pszText = chr+1;
		m_test_list.InsertItem(&lvItem);

		m_test_list.SetItemText(nItem, 1, ""); // test not done yet
		nItem++;
	}
	f.close();

	this->OnPaint();
}



BOOL CPRATabDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here

	m_pToolTip = new CToolTipCtrl;
	if(m_pToolTip->Create(this)){
		m_pToolTip->AddTool(this, "In order to run, copy the scripts to the target (A:\\PRA), using the File Transfer tab");
		m_pToolTip->AddTool(&m_test_sets,"Choose a testSet, then you can execute tests from it");
		m_pToolTip->AddTool(&m_test_list,"Select the test for help, check the box near test's name to run it next time Start button pressed");
		m_pToolTip->AddTool(&m_curOpImage,"Icon of currently executed operation");
		m_pToolTip->AddTool(&m_cedit_target_msg,"Questions from the target");
		m_pToolTip->AddTool(&m_crichedit_help,"Help for selected test");
		m_pToolTip->AddTool(&m_cedit_target_results_path,"Files generated by tests will be placed relative to this path in the STB");
		m_pToolTip->AddTool(&m_XConInfo_list,"All currently working XConnections, click to refresh");
		m_pToolTip->AddTool(&m_btn_Start,"Press Start to execute marked tests, no effect if testSet is being executed");
		m_pToolTip->AddTool(&m_btn_Abort,"Press Abort, to abort testSet execution");
		m_pToolTip->AddTool(&m_crichedit_nextop,"Next Operation to be executed by the Target");
		m_pToolTip->AddTool(&m_crichedit_curop,"Currently executed operation by the Target");
		

		m_pToolTip->AddTool(&m_btn_dbg_disable,"Disable Updating status from the Target (for time critical scenarios)");
		m_pToolTip->AddTool(&m_btn_dbg_enable,"Enable Updating status from Target");

	}



	PRA_setGUIWindow_h(this->m_hWnd);

	m_test_list.SetExtendedStyle(LVS_EX_CHECKBOXES);

	// create 2 colums in the test control box (where i choose what tests to run)
	LVCOLUMN lvColumn;
	int nCol;

	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 80;
	lvColumn.pszText = "Test Name";
	nCol = m_test_list.InsertColumn(0, &lvColumn);	

	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 100;
	lvColumn.pszText = "Status";
	m_test_list.InsertColumn(1, &lvColumn);




	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 80;
	lvColumn.pszText = "XCon";
	m_XConInfo_list.InsertColumn(0, &lvColumn);	

	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 80;
	lvColumn.pszText = "Operation";
	m_XConInfo_list.InsertColumn(1, &lvColumn);	

	lvColumn.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH;
	lvColumn.fmt = LVCFMT_LEFT;
	lvColumn.cx = 300;
	lvColumn.pszText = "Info";
	m_XConInfo_list.InsertColumn(2, &lvColumn);	



	// setting font size for the curop
	CFont font;	
	font.CreateFont( 30, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, _T("Times New Roman") );	
	CWnd* pWnd = GetDlgItem( IDC_RICHEDIT_CUROP );	
	if( pWnd )	{		
		pWnd->SetFont( &font );		
		font.Detach();	
	}

	m_SmallImg.Create(IDB_PRAICONSSMALL, 16, 1, RGB(255, 255, 255)); 
	m_XConInfo_list.SetImageList(&m_SmallImg, LVSIL_SMALL); 

	/* Alex : this should be moved to ctor - fixing bug Aner found
	GetCurrentDirectory(300,					// size of directory buffer
					(LPTSTR)app_path);      // directory buffer
	*/

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

// we should populate the combo box with the availiable test set names from the file
void CPRATabDlg::OnDropdownComboTestset() 
{
	// TODO: Add your control notification handler code here
	ifstream  f;
	char chr[100];
	char path[350];
	
	//unsigned int item;

	sprintf(path,"%s\\DescriptionFolder\\PlayRecAutoTests.txt",app_path);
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

	unsigned long Icon2IconID[] = {
		IDI_ICON_PLAYLIVE,	//PRA_Icon_StartLive,
		IDI_ICON_STOPLIVE,	//PRA_Icon_StopLive,
		IDI_ICON_RECORD,	//PRA_Icon_StartRec,
		IDI_ICON_RECORDAPP,	//PRA_Icon_StartRecApp,
		IDI_ICON_STOPREC,	//PRA_Icon_StopRec,
		IDI_ICON_PLAY,		//PRA_Icon_StartPb,
		IDI_ICON_STOPPB,	//PRA_Icon_StopPb,
		IDI_ICON_POSSTARTF,	//PRA_Icon_SetPosStartFrwd,
		IDI_ICON_POSSTARTB,	//PRA_Icon_SetPosStartBckwr,
		IDI_ICON_POSCURF,	//PRA_Icon_SetPosCurFrwd,
		IDI_ICON_POSCURB,	//PRA_Icon_SetPosCurBckwd,
		IDI_ICON_POSENDF,	//PRA_Icon_SetPosEndFrwd,
		IDI_ICON_POSENDB,	//PRA_Icon_SetPosEndBckwd,
		IDI_ICON_FORWARD,	//PRA_Icon_SetSpeedFrwd,
		IDI_ICON_PAUSE,		//PRA_Icon_SetSpeedPause
		IDI_ICON_BACKWARD,	//PRA_Icon_SetSpeedBckwd,
		IDI_ICON_DIVIDE,	//PRA_Icon_Divide,
		IDI_ICON_WAITEOFBOF,//PRA_Icon_WaitEofBof,
		IDI_ICON_BADSECTORF,//PRA_Icon_BadSectorInFile
		IDI_ICON_CUT,		//PRA_Icon_Cut
		IDI_ICON_INVALID	//PRA_Icon_Invalid
	};


void CPRATabDlg::OnPaint() 
{
	CPaintDC dc(this); // device context for painting
	CString str;	
	CString testSetSelectedName;
	int len;
	char *tablename=0;
	PRA_STAT status;
	const char *status_str=0;

	unsigned long NextOperationDelay, CurIcon;
	bool OKbtnIsEnabled;
	bool FAILbtnIsEnabled;
	XconTableRowT *XconTable=0;

	UpdateData();

	PRA_Get_engine_msg(str.GetBuffer(256));
	m_target_msg = str;

	int i = m_test_sets.GetCurSel(); // this is 0 based index on the chosen test set, now load it from the file

	if(i>=0){
		len = m_test_sets.GetLBTextLen( i );

		if(len < 64 && len >0 && LB_ERR != m_test_sets.GetLBText(i,testSetSelectedName.GetBuffer(len))){
			// now lets see what is the testset we are checking on Target
			if( PRA_ReportGetStatus(&tablename, 0, &status, &status_str)){
				// is that what is selected in the GUI ?
				if(!strcmp(tablename,testSetSelectedName.GetBuffer(0))){
					for(unsigned long j=0;j<m_test_list.GetItemCount() && PRA_ReportGetStatus(&tablename, j, &status, &status_str) ;j++){
						m_test_list.SetItemText(j, 1, status_str);
					}
				}
			}
			testSetSelectedName.ReleaseBuffer();	
		}
	}

	// now update current stb status, that is saved in the engine
	char infostrarr[10][100];
	
	PRA_Get_engine_OpInfo(	m_CurOpStr.GetBuffer(256), 
							m_NextOpStr.GetBuffer(256), 
							&NextOperationDelay,
							(PRA_Icon*)&CurIcon,
						   	&OKbtnIsEnabled,
							&FAILbtnIsEnabled,
							&XconTable,
							infostrarr
							);
	XconTable;

	m_XConInfo_list.DeleteAllItems();

//	LVFINDINFO info;
	int nIndex=0;
	char xconstr[10],opstr[20];
	LVITEM lvItem;

	for( i=0;i<10;i++){
			
		if(XconTable[i].Xcon>=0){

			sprintf(xconstr,"%lu", XconTable[i].Xcon);
			switch(XconTable[i].type){
				case 0: sprintf(opstr,"Live"); lvItem.iImage=0; break;
				case 1: sprintf(opstr,"PlayBack"); lvItem.iImage=1; break;
				case 2: sprintf(opstr,"Record"); lvItem.iImage=2; break;
				default: sprintf(opstr,"Unknown"); lvItem.iImage=3; break;
			}
			// and now add the information of that xcon
			lvItem.mask = LVIF_IMAGE | LVIF_TEXT;
			lvItem.iItem = nIndex++;
			lvItem.iSubItem = 0;
			lvItem.pszText = xconstr;
			m_XConInfo_list.InsertItem(&lvItem);

			m_XConInfo_list.SetItemText(lvItem.iItem, 1, opstr); 
			m_XConInfo_list.SetItemText(lvItem.iItem, 2, infostrarr[i]); // nothing to say yet 	
		}
	}



	m_btn_OK.EnableWindow((OKbtnIsEnabled)?TRUE:FALSE);
	m_btn_FAIL.EnableWindow((FAILbtnIsEnabled)?TRUE:FALSE);

	if(OKbtnIsEnabled || FAILbtnIsEnabled)
		m_cedit_target_msg.EnableWindow(TRUE);
	else
		m_cedit_target_msg.EnableWindow(FALSE);


	m_CurOpStr.ReleaseBuffer();	
	m_NextOpStr.ReleaseBuffer();

	if(CurIcon >= PRA_Icon_Invalid) CurIcon = PRA_Icon_Invalid;
	m_curOpImage.SetIcon( AfxGetApp()->LoadIcon(Icon2IconID[CurIcon]) ); 

	
	// add the "next op time" only if there is a next op
	/*
	if(strcmp(m_NextOpStr.GetBuffer(0),"") && NextOperationDelay !=0) {
		CString tmpstr;
		//tmpstr.Format("NextOp in %lums:%s",NextOperationDelay,m_NextOpStr);
		tmpstr.Format("NextOp:%s",m_NextOpStr);

		m_NextOpStr = tmpstr;
	}
	*/

	UpdateData(FALSE);
	
	// TODO: Add your message handler code here
	
	// Do not call CDialog::OnPaint() for painting messages
}

void CPRATabDlg::OnItemclickListTests(NMHDR* pNMHDR, LRESULT* pResult) 
{
	HD_NOTIFY *phdn = (HD_NOTIFY *) pNMHDR;
	// TODO: Add your control notification handler code here
	
	*pResult = 0;
}


// when selecting some test, i want to diplay its help file
void CPRATabDlg::OnItemchangedListTests(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	char test_name[100]; 
	char path[350];
	char buff[2000];
	ifstream  f;
	UpdateData();
	// TODO: Add your control notification handler code here
	if(pNMListView->uNewState == 3) // then we are deling with a select
	{
		m_test_list.GetItemText(pNMListView->iItem, 0, test_name, 100);
		// now open the file that has the help
		sprintf(path,"%s\\DescriptionFolder\\%s.txt",app_path,test_name);
		f.open(path);

		if(!f.is_open()){
			buff[0]=0;
			m_richedit_help = buff;
			UpdateData(FALSE);
			*pResult = 0;
			return;
		}

		f.read(buff,2000);
		buff[f.gcount()]=0;

		f.close();
		m_richedit_help = buff;
		UpdateData(FALSE);

	}

	*pResult = 0;
}

void CPRATabDlg::OnClickListXconinfo(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	PRA_GetXconStatus();
	*pResult = 0;
}

BOOL CPRATabDlg::PreTranslateMessage(MSG* pMsg) 
{
	// TODO: Add your specialized code here and/or call the base class
	if (NULL != m_pToolTip)
            m_pToolTip->RelayEvent(pMsg);
	
	return CDialog::PreTranslateMessage(pMsg);
}

// after finish using the output, please delete[] str;
// char *str;
// ulong2hms_str(5,&str);
int ulong2hms_str(unsigned long time_s, char** str){

	unsigned long h,m,s;
	*str = new char[11];
	if(*str==0)return 0;
	
	h=time_s/3600;
	time_s-=(h*3600);

	m=time_s/60;
	time_s-=(m*60);

	s=time_s;

	sprintf(*str,"%04lu:%02lu:%02lu",h,m,s);

	(*str)[10]=0;

	return 1;
}

void CPRATabDlg::OnTimer(UINT nIDEvent) 
{

	CString str;
	char* ch_str;
	unsigned long CurOpElapsedTime,NextOpDelayTime,OKButtonLeftTime;

	// TODO: Add your message handler code here and/or call default

	// handling the timer events that are set by the GUI
	if(nIDEvent >= IDT_TIMER_CUROPELAPS  &&  nIDEvent <= IDT_TIMER_OKBUTTNLEFT){
		PRA_Get_Timers_Values_sec(nIDEvent, &CurOpElapsedTime,&NextOpDelayTime,&OKButtonLeftTime);

		if(ulong2hms_str(NextOpDelayTime,&ch_str)){
			m_next_op_time.Format("%s",ch_str);
			delete[] ch_str;
		}

		if(ulong2hms_str(CurOpElapsedTime,&ch_str)){
			m_cur_op_time.Format("%s",ch_str);
			delete[] ch_str;
		}

		if(OKButtonLeftTime != 0){ 
			str.Format("OK %lu",OKButtonLeftTime);
			sndPlaySound("Windows XP Ding.wav",SND_ASYNC);	
		}else 
			str.Format("OK");

		m_btn_OK.SetWindowText(str);

		UpdateData(FALSE);

	}
	CDialog::OnTimer(nIDEvent);
}

void CPRATabDlg::OnButtonDebugEnable() 
{
	// TODO: Add your control notification handler code here
	PRA_Enable_Target_Status_Update(true);	
}

void CPRATabDlg::OnButtonDebugDisable() 
{
	PRA_Enable_Target_Status_Update(false);
	// TODO: Add your control notification handler code here
	
}
