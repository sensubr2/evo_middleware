// RaspTab.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "HarmonizerDlg.h"
#include "RaspTab.h"
#include "xconsettings.h"
#include "HarmRegistry.h"
#include "DesConfigDlg.h"
#include "KeepPaneInfo.h"
#include "RaspSimulatorMain.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define REPM_DBLCLK     WM_USER + 1
#define EVE_BTN_CLK_MSG WM_USER + 2
#define REPM_ENTERCLK   WM_USER + 10


#define ADDITIONAL_INF_STOP_AT_LAST_PACKET			0x1
#define ADDITIONAL_INF_WRITE_TICKS_TO_ELU			0x2
#define ADDITIONAL_INF_WRITE_EVENTS_TO_DEBUG_PORT	0x4

#define MULTIPLE_RECORDING_STOP_TUNER_MESSAGE	175		/* for RASPparser add1 */

// Max munber of recoding on "record all" butten
#define	MAX_NUM_OF_REC_ALL  4 

#define INVALID_FILTER								0xFFFF
/*  Artificial mask for distinguish whether we want to corrupt the packet or not*/
#define ENABLE_ECM_CORRUPTION_FLAG   0x40000000
/*  Artificial mask for distinguish whether we want to get ECM payloads from CA driver*/
#define ENABLE_ECM_ARRIVED_FLAG      0x20000000



enum __rasp_dss_events_flags
{
	F_RASP_EV_BUNDLE_BOUNDARY		= 0x00000001,
	F_RASP_EV_CONT_NOT_SCRAMBLED	= 0x00000002,
	F_RASP_EV_CONT_SCRAMBLED_EVEN	= 0x00000004,
	F_RASP_EV_CONT_SCRAMBLED_ODD	= 0x00000008,
	F_RASP_EV_TIME_CODE				= 0x00000400,
	F_RASP_EV_RTS					= 0x00000800,
	F_RASP_EV_AUX					= 0x00001000,
	F_RASP_EV_MODIFIABLE			= 0x00002000,
	F_RASP_EV_CURRENT_FIELD			= 0x00004000,
	F_RASP_EV_PACKET_REPLACEMENT	= 0x00010000,
	F_RASP_EV_FIRST_REC_PACKET		= 0x01000000,
	F_RASP_EV_INTERNAL_RASP_TICK	= 0x02000000
} RASP_DSS_EVENTS_FLAGS;


// Basic supported envet structure, Text to display and Mask 
typedef struct _supported_events
{
	char event_name[35];	// Event Name
	XULONG event_mask;		// Event MASK
}supported_events;


// DVB static Lookup table.
// This table define the supported events for DVB
// This table translate Index to Event MASK and Event Name
static supported_events s_dvb_support_evnet[] = {
	{"Payload Unit Start Indicator"		,PAYLOAD_UNIT_START_INDICATOR},
	{"Change scrambling polarity"		,CHANGES_ES_TO_EVEN_SCRAMBLED
										 + CHANGES_ES_TO_NOT_SCRAMBLED
										 + CHANGES_ES_TO_ODD_SCRAMBLED},
//	{"Entire section filter match"		,ENTIRE_SECTION_FILTER_MATCH},
	{"Discontinuity indicator"			,DISCONTINUITY_INDICATOR},
	{"Random access indicator"			,RANDOM_ACCESS_INDICATOR},
	{"ES priority indicator"			,ES_PRIORITY_INDICATOR},
	{"PCR"								,PCR_FLAG},
	{"OPCR"								,OPCR_FLAG},
	{"Splicing point flag"				,SPLICING_POINT_FLAG},
	{"Transport private data flag"		,TRANSPORT_PRIVATE_DATA_FLAG},
	{"Adaptation field extention flag"	,ADAPTATION_FIELD_EXTENSION_FLAG},
	{"First recorded packet"			,FIRST_RECORDED_PACKET},
	{"Internal rasp tick"				,INTERNAL_RASP_TICK},
	{"ECM Corruption"					,ENABLE_ECM_CORRUPTION_FLAG},
    {"ECM Arrived"					    ,ENABLE_ECM_ARRIVED_FLAG}

};

#define DVB_LOOKUP_TBL_INDEX_FIRST_REC_PACKET   10
#define DVB_LOOKUP_TBL_INDEX_INTERNAL_RASP_TICK 11
#define DVB_LOOKUP_TBL_INDEX_ECM_CORRUPTION     12
#define DVB_LOOKUP_TBL_INDEX_ECM_ARRIVED        13

#define DVB_NUMBER_OF_EVENTS		 14


// DSS static Lookup table.
// This table define the supported events for DSS
// This table translate Index to Event MASK and Event Name
static supported_events s_dss_support_evnet[] = {
	{"undle Boundary"				,F_RASP_EV_BUNDLE_BOUNDARY},
	{"Change scrambling polarity"	,F_RASP_EV_CONT_NOT_SCRAMBLED
									 + F_RASP_EV_CONT_SCRAMBLED_EVEN
									 + F_RASP_EV_CONT_SCRAMBLED_ODD},
	{"Time Code"					,F_RASP_EV_TIME_CODE	},
	{"RTS"							,F_RASP_EV_RTS},
	{"AUX"							,F_RASP_EV_AUX},
	{"Modifiable"					,F_RASP_EV_MODIFIABLE},
	{"Current field"					,F_RASP_EV_CURRENT_FIELD},
///	{"Packet replacement"			,F_RASP_EV_PACKET_REPLACEMENT},
	{"First recorded packet"		,F_RASP_EV_FIRST_REC_PACKET},
	{"Internal rasp tick"			,F_RASP_EV_INTERNAL_RASP_TICK},
	{"CWP Corruption"	            ,ENABLE_ECM_CORRUPTION_FLAG},
    {"CWP Arrived"					,ENABLE_ECM_ARRIVED_FLAG}

};

#define DSS_LOOKUP_TBL_INDEX_FIRST_REC_PACKET   7
#define DSS_LOOKUP_TBL_INDEX_INTERNAL_RASP_TICK 8
#define DSS_LOOKUP_TBL_INDEX_CWP_CORRUPTION     9
#define DSS_LOOKUP_TBL_INDEX_CWP_ARRIVED        10

#define DSS_NUMBER_OF_EVENTS		11


// we alyays fitter "First Recorded packet" and "Time Ticks"
#define DVB_INITIAL_EVENT_MASK     (FIRST_RECORDED_PACKET|INTERNAL_RASP_TICK)
#define DVB_INITIAL_PAYLOAD_MASK   (0)
#define DSS_INITIAL_EVENT_MASK     (F_RASP_EV_FIRST_REC_PACKET|F_RASP_EV_INTERNAL_RASP_TICK)
#define DSS_INITIAL_PAYLOAD_MASK   (0)


/////////////////////////////////////////////////////////////////////////////
// CRaspTab property page

IMPLEMENT_DYNCREATE(CRaspTab, CPropertyPage)

unsigned long CRaspTab::m_LastPacketID = DSS_LAST_PACKET_ID;

// BOOL CRaspTab::m_Updated = FALSE;

/****************************************************************************/
CRaspTab::CRaspTab() : CPropertyPage(CRaspTab::IDD)
{
	//{{AFX_DATA_INIT(CRaspTab)
	m_chk_pc_comp = FALSE;
	m_chk_save_ticks = FALSE;
	m_chk_debug_print_events = FALSE;
	m_StopAtLastPacket = TRUE;
	m_edit_corruptionOffset = 36;

	//}}AFX_DATA_INIT
}

/****************************************************************************/
CRaspTab::~CRaspTab()
{
}

/****************************************************************************/
void CRaspTab::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CRaspTab)
	DDX_Control(pDX, IDC_XCONNECTION, m_XConnection);
	DDX_Control(pDX, IDC_STATIC_PAY, m_StaticPayloadLabel);
	DDX_Control(pDX, IDC_STATIC_EV, m_StaticEvLabel);
	DDX_Control(pDX, IDC_RASP_FILE_NAME, m_StreamFileName);
	DDX_Control(pDX, IDC_EDIT_F2P_PATH, m_TargetResultsDir); // Alex: connect IDC to member
	DDX_Control(pDX, IDC_BTN_XCONSETTINGS, m_Btn_XConSettings);
	DDX_Control(pDX, IDC_CHK_SAVE_TICKS, m_PrintTicksChkBox);
	DDX_Control(pDX, IDC_STATIC_EVENTS, m_group_events);
	DDX_Control(pDX, IDC_LIST_PID, m_lbx_PidList);
	DDX_Control(pDX, IDC_BUTTON_BROWSE, m_btn_browse);
	DDX_Check(pDX, IDC_CHK_PC_COMP, m_chk_pc_comp);
	DDX_Check(pDX, IDC_CHK_SAVE_TICKS, m_chk_save_ticks);
	DDX_Check(pDX, IDC_CHK_DEBUG_PRINT_EVENTS, m_chk_debug_print_events);
	DDX_Check(pDX, IDC_CHK_PRINT_LOGS_TO_FILE, m_StopAtLastPacket);
	DDX_Control(pDX, IDC_STREAMINFO_LIST, m_StreamInfoList);
        DDX_Text(pDX, IDC_EDIT_CORRUPTION_OFFSET, m_edit_corruptionOffset);
	DDV_MinMaxLong(pDX, m_edit_corruptionOffset, 0, 188);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CRaspTab, CPropertyPage)
	//{{AFX_MSG_MAP(CRaspTab)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_BN_CLICKED(IDC_BTN_SEND, OnBtnRecord)
	ON_BN_CLICKED(IDC_CHK_PC_COMP, OnChkPcComp)
	ON_BN_CLICKED(IDC_CHK_DEBUG_PRINT_EVENTS, OnChkPrintEvents)
	ON_BN_CLICKED(IDC_BUTTON_BROWSE, OnButtonBrowse)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_PID, OnItemchangedListPid)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_PID, OnKeydownListPid)
	ON_BN_CLICKED(IDC_BTN_OPEN, OnBtnOpen)
	ON_BN_CLICKED(IDC_BTN_ADDPID, OnBtnAddpid)
	ON_BN_CLICKED(IDC_BTN_REMPID, OnBtnRempid)
	ON_BN_CLICKED(IDC_BTN_REC_ALL, OnBtnRecAll)
	ON_BN_CLICKED(IDC_BTN_STOP, OnBtnStop)
	ON_CBN_DROPDOWN(IDC_RASP_FILE_NAME, OnDropdownRaspFileName)
	ON_BN_CLICKED(IDC_BTN_XCONSETTINGS, OnBtnXconsettings)
	ON_CBN_KILLFOCUS(IDC_RASP_FILE_NAME, OnKillfocusRaspFileName)
//	ON_CBN_EDITCHANGE(IDC_XCONNECTION, OnEditchangeXconnection)
	ON_CBN_SELCHANGE(IDC_XCONNECTION, OnSelchangeXconnection)
	ON_CBN_SETFOCUS(IDC_XCONNECTION, OnSetfocusXconnection)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CRaspTab message handlers
/****************************************************************************/
BOOL CRaspTab::OnInitDialog() 
{
	int		i;
	CRect	chkRect, chkRectPayload;


	CPropertyPage::OnInitDialog();

	/* Set event check boxes positions and properties */
	chkRectPayload.left		= 167;
	chkRectPayload.right	= 182;
	chkRect.left			= 10;
	chkRect.right			= 167;
	m_Font.CreatePointFont( 80,"MS Sans Serif");

	/* Load events check boxes */
	for(i = 0; i < NUM_EVENTS; i++)	{
			chkRect.top				= 50+(i*18);
			chkRect.bottom			= 50+((1+i)*18);
			chkRectPayload.top		= 50+(i*18);
			chkRectPayload.bottom	= 50+((1+i)*18);
			m_Eevents[i].Create	("stam1", BS_AUTOCHECKBOX, chkRect, m_group_events.FromHandle(m_group_events.m_hWnd), BN_EVENTS_ID+i);
			m_Eevents[i].SetFont(&m_Font, TRUE);
			m_Payloads[i].Create("stam2",BS_AUTOCHECKBOX,chkRectPayload,m_group_events.FromHandle(m_group_events.m_hWnd),BN_PAYLOADS_ID+i);
	}

	// update control to fit DSS or DVB
	UpdatePlatform();

	for (i=0;i<PIDS_MAX;i++)
	{
		m_EventMask   [i] = 0;
		m_PayloadsMask[i] = 0;
		m_PidList	  [i] = 0;
	}

	m_chk_pc_comp				= 0;
	m_chk_save_ticks			= 0;
	m_chk_debug_print_events	= 0;
	m_StopAtLastPacket			= 0;
	
	/* Set the xconnection selection combo box */
	Initialize();
	
	m_PidToAdd.SubclassDlgItem(IDC_PID_RICHEDIT,this);
	m_PidToAdd.SetEventMask(ENM_CHANGE);

	//connect the rich edit to the var m_CorruptionDataByte
	m_CorruptionDataByte.SubclassDlgItem(IDC_EDIT_CORRUPTION_DATA_BYTE, this);
	m_CorruptionDataByte.SetEventMask(ENM_CHANGE);

	// defined the min max values for the m_CorruptionDataByte
	m_CorruptionDataByte.SetMinMaxVal(0, CExREditCtrl::DATA_BYTE_MAX_VALUE);
	
	// set default value to m_CorruptionDataByte
	m_CorruptionDataByte.SetWindowText("ff");

	// Set max number of the Pid list
	m_lbx_PidList.SetItemCount(PIDS_MAX);

	m_XConIdx = 0;

	m_WrintingFilesBaseName = "MPEGResults";

	// disable event window
	EnableEventsWindow(false);

	// update control from TS database
	UpdateAllControls();

	return TRUE;
}


/****************************************************************************/
BOOL CRaspTab::PreTranslateMessage(MSG *pMsg)
{
	if(pMsg->message==REPM_DBLCLK || pMsg->message==REPM_ENTERCLK)
	{
		
		if(pMsg->wParam==IDC_PID_RICHEDIT )
			AddPID();
	}
/*	else if(pMsg->message==EVE_BTN_CLK_MSG)
	{
		EventsButtonClicked(pMsg->wParam);
		LPRECT lpRect=new RECT;
		this->GetClientRect(lpRect);
		InvalidateRect(lpRect);
		delete lpRect;
	}*/
	return 0;
}

/****************************************************************************/
void CRaspTab::OnBtnAddpid() 
{
	AddPID();
}

/****************************************************************************/
void CRaspTab::OnBtnRempid() 
{
	RemovePID();
}

/****************************************************************************/
void CRaspTab::OnBtnOpen() 
{
	CString filePath;
	
	TUNER_SETTINGS *file_ts = new TUNER_SETTINGS;
	TUNER_SETTINGS *ts = NULL;


    //if(MessageBox( "Don't you want to save the current data?","Unsaved Data!", MB_ICONQUESTION | MB_YESNO) == IDYES)
	//	return;

	// Create "OpenFile" dialog box
	CFileDialog OpenFileDialog(
		TRUE,
		"*.rri",
		NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_FILEMUSTEXIST | OFN_EXPLORER,
		"RASP Record Information Files (*.rri)|*.rri||",
		NULL );
	
	// Open the dialog
	if(OpenFileDialog.DoModal() == IDCANCEL)
		return;
	
	// get the filename
	filePath = OpenFileDialog.GetPathName();

	CFile file(filePath.GetBuffer(100),CFile::modeReadWrite | CFile::typeBinary);
	CArchive ar(&file,CArchive::load);


	// Save old values to TS database
	SaveAllControls();

	// get info from file
	file_ts->Serialize(ar);

	// get the xConn from the file
	//ts = CKeepPaneInfo::GetXConSettings(file_ts->DATA.xCon);
	// ts = CKeepPaneInfo::GetXConSettings(file_ts->GetXConnInfo_XConn());

	CKeepPaneInfo::SetXConSettings(file_ts->GetXConnInfo_XConn(),file_ts);

	// Copy Rasp info from file into database
	//ts->SetRaspInfo(file_ts->GetRaspInfo());

	// Copy Stream Config info from file into database
	//ts->SetStreamConfig(file_ts->GetStreamConfig());

	// Copy pipe info from file into database
	//ts->DATA.xCon			= file_ts->DATA.xCon;
	//ts->DATA.decoder		= file_ts->DATA.decoder;
	//ts->DATA.demux			= file_ts->DATA.demux;
	//ts->DATA.scrambleFlag	= file_ts->DATA.scrambleFlag;
	//ts->DATA.tunerId		= file_ts->DATA.tunerId;

	// ** activate the new loaded xConn settings  **
	// Set new xConn
	//m_XConnection.SetCurSel(file_ts->DATA.xCon);
	m_XConnection.SetCurSel(file_ts->GetXConnInfo_XConn());
	OnSelchangeXconnection();

	// delete file_ts;	

	return;	
}



/****************************************************************************/
void CRaspTab::AddPID()
{
	long	lPID;
	char	tmpcStr[15];
	int		i = 0, numOfPIDs;
	LPTSTR	lpStr = tmpcStr;
	int		strLen = 0;;

	char	strPid[10];
	CString csPid;

	// Get the Pid (as string)
	m_PidToAdd.GetLine(0,strPid,10);

	// convert to CString
	csPid.Format(strPid);

	// reomve the last to carecters ("\r\n") from the string
	csPid = csPid.Left(csPid.GetLength() - 2);
	
	if (csPid.IsEmpty())  // check if the string is epmty
	{
		//case on pid was enter
		if (GetTransport() == XL_TRANSPORT_DSS)
			MessageBox("Please insert a SCID.",SYSTEM,MB_ICONHAND | MB_OK);
		else
			MessageBox("Please insert a PID.",SYSTEM,MB_ICONHAND | MB_OK);
		return;
	}

	// convert string(hex) to int
	sscanf(strPid ,"%x", &lPID);

	// get number of items (pids) in the list box
	numOfPIDs=m_lbx_PidList.GetItemCount();

	// run over the pid list to find if already exist.
	for(i = 0; i < numOfPIDs; i++)
	{
		if (lPID == m_PidList[i])
		{
			MessageBox("Already exists.",SYSTEM,MB_ICONHAND | MB_OK);
			return;
		}
	}

	// check if the new pid is equal to last packet id (0x1FFD or 0xFFD)
	if(lPID == m_LastPacketID)
	{
		//alreadyExist = 1;
		MessageBox("This Value is automatically set by the Harmonizer to indicate last packet in the stream.", SYSTEM, MB_ICONHAND | MB_OK);
		return;
	}

	// Check if the pid list is full
	if (numOfPIDs == PIDS_MAX)
	{
		MessageBox("The list is full.",SYSTEM,MB_ICONHAND | MB_OK);
		return;
	}

	// if not exist, add it to pid list 
	m_PidList[numOfPIDs] = lPID;
	m_lbx_PidList.InsertItem(numOfPIDs,csPid);


	// Set initial mask
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		m_EventMask[numOfPIDs] =    DSS_INITIAL_EVENT_MASK;
		m_PayloadsMask[numOfPIDs] = DSS_INITIAL_PAYLOAD_MASK;
	}
	else
	{
		m_EventMask[numOfPIDs] =	DVB_INITIAL_EVENT_MASK;
		m_PayloadsMask[numOfPIDs] = DVB_INITIAL_PAYLOAD_MASK;
	}
	
	// Set the new pid to be selected
	m_lbx_PidList.SetItemState(numOfPIDs,LVIS_SELECTED,LVIS_SELECTED);

	// clear the edit box
	m_PidToAdd.SetWindowText("");

	// if we add pid for the first time , so we enable the window
	if (numOfPIDs == 0)
	{
		EnableEventsWindow(true);
	}

	return;
}

/****************************************************************************/
void CRaspTab::RemovePID()
{

	int			i = 0;
	int			numOfPIDs;
	POSITION	pos;
	int			itemIndex;
	CString		sStr;



	// Get the position of the selected item (PID)
	pos = m_lbx_PidList.GetFirstSelectedItemPosition();

	// Check if something was selected, if not - return;
	if (pos == NULL)
	{
		return;
	}

	// Get the index of the sellected item (PID)
	itemIndex = m_lbx_PidList.GetNextSelectedItem(pos);

	// Get the text of the selected item (PID)
	sStr = m_lbx_PidList.GetItemText(itemIndex,0);
	
	// if the length is zero, it is mean that nothing was selected
	if (sStr.GetLength() == 0)
	{
		return;
	}

	// Get number of items (pids) in the list box
	numOfPIDs=m_lbx_PidList.GetItemCount();

	// Check if the list is empty
	if (numOfPIDs == 0)
	{
		return;
	}




	// run over the list and push up all other in the list
	for(i=itemIndex;i<numOfPIDs-1;i++)
	{
		m_PidList     [i] = m_PidList     [i+1];
		m_EventMask   [i] = m_EventMask   [i+1];
		m_PayloadsMask[i] = m_PayloadsMask[i+1];
		m_lbx_PidList.SetItemText(i,0,m_lbx_PidList.GetItemText(i+1,0));
	}

	// delete the last index
	m_PidList     [i] = 0;
	m_EventMask   [i] = 0;
	m_PayloadsMask[i] = 0;
	m_lbx_PidList.DeleteItem(i);

	// Set the supported event window with new mask, instead these that was delete
	SetPayloadMaskToGUI(m_PayloadsMask[itemIndex]);
	SetEventMaskToGUI  (m_EventMask   [itemIndex]);

		// Check if we are removeing the last item
	if (numOfPIDs == 1)
	{
		// Clear the event window 
		SetPayloadMaskToGUI(0);
		SetEventMaskToGUI(0);

		// disable event window
		EnableEventsWindow(false);
	}
	else
	{
		// The following line is an optional and can be remove or change

		// Set the new item (pid) to be selected (the first one)
		m_lbx_PidList.SetItemState(0,LVIS_SELECTED,LVIS_SELECTED); 
	}


}

/****************************************************************************/
void CRaspTab::OnBtnSave() 
{
	TUNER_SETTINGS *ts;
	CString filePath;
	
	// Create "open file" dialog 
	CFileDialog OpenFileDialog(
		FALSE,
		"*.rri",
		NULL,
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_FILEMUSTEXIST | OFN_EXPLORER,
		"RASP Record Information Files (*.rri)|*.rri||",
		NULL );

	// Open dialog box
	if(OpenFileDialog.DoModal() == IDCANCEL)
		return;

	// get the file path from the dialog
	filePath = OpenFileDialog.GetPathName();

	// Create the file
	CFile	file(filePath, CFile::modeCreate | CFile::modeWrite| CFile::typeBinary);
	
	CArchive ar(&file, CArchive::store);

	// save all data to database
	SaveAllControls();

	// Get pointer to Tuner Setting Data to the current xConn
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	// write to the file
	ts->Serialize(ar);
	
	
	return;
}


/****************************************************************************/
void CRaspTab::OnBtnClear() 
{

	if(MessageBox("Clear, and loose the current data?","Unsaved Data!", MB_ICONQUESTION|MB_YESNO) == IDNO)
			return;

	TUNER_SETTINGS *ts = new TUNER_SETTINGS(GetXConnection());
	CKeepPaneInfo::SetXConSettings(GetXConnection(),ts);

	OnChangeXConnection();

/*
	//XL_STREAM_CONFIG sc;
	int i=0;
	
	// First let the user know he will loose current data 
	if(MessageBox("Clear, and loose the current data?","Unsaved Data!", MB_ICONQUESTION|MB_YESNO) == IDNO)
	  		return;	


	// Reset Pid list events masks and payload mask 
	for (i=0;i<PIDS_MAX;i++)
	{
		m_EventMask   [i] = 0;
		m_PayloadsMask[i] = 0;
		m_PidList	  [i] = 0;
	}

	m_chk_pc_comp				= 0;
	m_chk_save_ticks			= 0;
	m_chk_debug_print_events	= 0;
	m_StopAtLastPacket			= 1;

	// Clear the file name
	m_StreamFileName.SetWindowText("");
	
	// reset pid list window
	m_lbx_PidList.DeleteAllItems();
	
	// disable event window
	EnableEventsWindow(false);

	// reset the window
	SetPayloadMaskToGUI(0);
	SetEventMaskToGUI(0);

	
	// finally update all data to dialog box
	UpdateData(FALSE);


	// Clear Stream Settings
	ClearStreamSettings();
*/
}

/****************************************************************************/
void CRaspTab::OnBtnRecord() 
{

	XUCHAR		is_Run_Rasp;

	/* Update tab data entries, and check the edit entry inputs inserted by the user
       This is call also here to check that some entries initilized by the user wuth valid data	
	*/
	if(!UpdateData(TRUE))
		return;

	// save all data from GUI to TS Database
	SaveAllControls();


	// ???  - not sure what is it for (Omer)
	is_Run_Rasp = 1;

	// perform the record on the current xConn
	RaspRecord(GetXConnection(),is_Run_Rasp);
	
}



/****************************************************************************/
void CRaspTab::OnBtnRecAll() 
{
	int i=0;
	//int current_record=0;
	int j=0;
	//CString sDesInit;
	//CFile tmp;
	TUNER_SETTINGS *ts = NULL;
	CString msg = "The Records will be on the following xConnections:\n";	// Messagebox message
	char tempStr[20];
	int recList[MAX_NUM_OF_REC_ALL];	// contain the list for recoding
	//bool		StopAtLastPacket;
	XUCHAR		is_Run_Rasp;

	// save all data from GUI to TS Database
	SaveAllControls();


	// ??? Omer - not sure what is it for
	is_Run_Rasp = 1;


	// reset Record list to -1, indicate "not to record"
	for (i=0;i<MAX_NUM_OF_REC_ALL;i++)
		recList[i] = -1;

	// Search xConns for recordings
	// *** our criteria for recodings is xConns with number of pids greater than zero **
	i=0;
	j=0;
	while ((i<MAX_XCONNECTION_COUNT) && (j<MAX_NUM_OF_REC_ALL))
	{
		// Get pointer to xConn TS database
		ts = CKeepPaneInfo::GetXConSettings(i);
		
		// if the first pid in the list is zero -> the list is empty ->not record
//		if (ts->DATA.tabsInfo.raspInfo.Pids[0] !=0)
		if (ts->GetRaspInfo_RecPids(0) !=0)
		{
			// The Pid list contain at least one pid, so we record this xConn
			recList[j] = i;
			j++;
			sprintf(tempStr,"  xConn - %d\n",i);
			msg = msg + tempStr;

		}
		i++;
	}


	// Check if we found any xConn for recording
	if (j==0)
	{
		// If no xConn for recording was found, then return with error msg
		MessageBox("No xConn with Pid to filter was found","Record sammary",MB_ICONHAND | MB_OK);
		return;
	}

	// message box with the xConn for recording
	if(MessageBox( msg,"Record sammary", MB_ICONQUESTION | MB_OKCANCEL) == IDCANCEL)
	{
		return;
	}

	// reset 'j' - reset record list counter
	j=0;

	// do the recordings
	while ((recList[j] != -1) && (j<MAX_NUM_OF_REC_ALL))
	{
		//  ** Not sure what is it for - Omer  **

		// Check if this the last rec
		if ((recList[j+1] == -1) || ((j+1) == MAX_NUM_OF_REC_ALL))
		{
			is_Run_Rasp = 0;	//its still not the last record.	
		}
		else
		{
			is_Run_Rasp = 1;	// The last record
		}

		// perform the record on each xConn
		RaspRecord(recList[j],is_Run_Rasp);

		// increase the counter
		j++;
	}
/*
	while(m_RaspRecordObjects[current_record].TunerNumber > -1 && m_RaspRecordObjects[current_record].XConnection > -1 && current_record<MAX_XCONNECTION_COUNT)
	{

		staticMultipleRaspInf.tunerNumber	=(m_RaspRecordObjects[current_record].TunerNumber);
		staticMultipleRaspInf.XConnection	=(m_RaspRecordObjects[current_record].XConnection);
		staticMultipleRaspInf.demux			=(m_RaspRecordObjects[current_record].Demux);

		 //get the XL_STREAM_CONFIG structure for the given xconnection 
		memcpy(&staticMultipleRaspInf.streamConfig,
			CKeepPaneInfo::GetXConSettings(staticMultipleRaspInf.tunerNumber)->GetStreamConfig(),
						sizeof(XL_STREAM_CONFIG));

		memcpy(staticMultipleRaspInf.EventStructure,m_RaspRecordObjects[current_record].pids,sizeof(RASP_EVENT)*32);
		memcpy(staticMultipleRaspInf.MPEGFilePath,m_RaspRecordObjects[current_record].FileName,200);
		m_WritingFilesPath=staticMultipleRaspInf.MPEGFilePath;
		m_WritingFilesPath+="tmp";
		
		if(m_chk_pc_comp==TRUE)
		{
			CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_DES_INIT, sDesInit, "NO");
			if(sDesInit == "NO")
			{
				MessageBox("Please initialize the des pc simulator first!\n(menu->DES->Configuration)",SYSTEM,MB_ICONEXCLAMATION | MB_OK);
				return;
			}
			if(tmp.Open((char*)staticMultipleRaspInf.MPEGFilePath,CFile::modeRead)==0)
			{
				MessageBox("Please insert the MPEG stream file name!",SYSTEM,MB_ICONEXCLAMATION | MB_OK);
				return;
			}
			tmp.Close();
			while(tmp.Open(m_WritingFilesPath,CFile::modeCreate)==0)
			{
				if(MessageBox( "The directory of the MPEG file is write protected.\nDo you want to choose another directory?","Write Protected!", MB_ICONQUESTION | MB_OKCANCEL) == IDCANCEL)
				{
					MessageBox("Canceled !",SYSTEM);
					return;
				}

				CFileDialog OpenFileDialog(TRUE,"*.*",m_WrintingFilesBaseName,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
					OFN_NOREADONLYRETURN | OFN_EXPLORER,"All Files (*.*)|*.*||",NULL );
				if(OpenFileDialog.DoModal()==IDCANCEL)
				{
					MessageBox("Canceled !",SYSTEM);
					return;
				}
				m_WritingFilesPath=OpenFileDialog.GetPathName();
				m_WritingFilesPath+="tmp";
			}
			
			tmp.Close();
			tmp.Remove(m_WritingFilesPath);
			m_WritingFilesPath=m_WritingFilesPath.Left(m_WritingFilesPath.GetLength()-3);
		}
		memcpy(staticMultipleRaspInf.GeneratedFilesPath,m_WritingFilesPath.GetBuffer(200),200);

		staticMultipleRaspInf.additionalInf=0;//init
		if(m_StopAtLastPacket)
			staticMultipleRaspInf.additionalInf+=ADDITIONAL_INF_STOP_AT_LAST_PACKET;
		if(m_chk_save_ticks && m_PrintTicksChkBox.IsWindowEnabled())
			staticMultipleRaspInf.additionalInf+=ADDITIONAL_INF_WRITE_TICKS_TO_ELU;
		if(m_chk_debug_print_events)
			staticMultipleRaspInf.additionalInf+=ADDITIONAL_INF_WRITE_EVENTS_TO_DEBUG_PORT;

		if(current_record+1 == MAX_XCONNECTION_COUNT)
			staticMultipleRaspInf.isRunRasp=1; //its still not the last record.
		else
			staticMultipleRaspInf.isRunRasp=0; //the last one.

		// send the message
		SendRaspMultipleTunerPIDs(&staticMultipleRaspInf,(m_chk_pc_comp)?1:0);
		current_record++;
	}
	*/	
}


/****************************************************************************/
void CRaspTab::RaspRecord(int xConn,XUCHAR is_Run_Rasp) 
{
	int							i = 0, current_record = 0;
	CString						sDesInit;
	CFile						tmp;
	static MULTIPLE_RASP_INF	staticMultipleRaspInf;
	XL_STREAM_CONFIG		    streamConfig;
	TUNER_SETTINGS				*ts;
	bool						LastPacket_flag = false;
	char fileName[MAX_FNAME_LEN];
	long	lDATA_BYTE = 0;
	XUCHAR						str_tmp[20];		// Alex: temp string
	XUCHAR *dir_start=0, *dir_mid=0, *dir_end=0;	// Alex:for parcing the str_tmp
	int dir_len=0;									// Alex:for parcing the str_tmp
	
	// get pointer to structure
	ts = CKeepPaneInfo::GetXConSettings(xConn);

	// Set Pipe setings
	staticMultipleRaspInf.tunerNumber	= ts->GetXConnInfo_Tuner();
	staticMultipleRaspInf.XConnection	= ts->GetXConnInfo_XConn();
	staticMultipleRaspInf.demux			= ts->GetXConnInfo_Demux();

	// get data byte to corrupt
	if (GetDataByte(&lDATA_BYTE) == false)  // check if the string is epmty
	{
		//the case that data byte is empty (user didn't insert it)
		MessageBox("Please insert data byte to corrupt.",SYSTEM,MB_ICONHAND | MB_OK);
		return;
	}

	// Set corruption configuration, Please note that these values are general for all PIDS 
	// thats why they are not in TUNER_SETTINGS (ts) structure
	staticMultipleRaspInf.CorruptDataByte = (XUCHAR)lDATA_BYTE;
	//get offset to corrupt directly from GUI 
	staticMultipleRaspInf.CorruptOffset   = (XUCHAR)m_edit_corruptionOffset;

	// Set stream configuration
	//streamConfig = ts->GetStreamConfig();
	ts->GetXConnInfo_StreamConfig(&streamConfig);
	/*if (streamConfig == NULL)
	{
		theApp.DoMessageBox("Please set the XConnection stream\nconfiguration settings.",MB_OK, 0);
		return;
	}*/
	memcpy(&staticMultipleRaspInf.streamConfig,&streamConfig, sizeof(XL_STREAM_CONFIG));

	// insert events to structure
	for (i=0;i<32;i++)
	{
		// Check if there is a valid pid to insert
		if (ts->GetRaspInfo_RecPids(i) != 0)
		{
			staticMultipleRaspInf.EventStructure[i].pid					= ts->GetRaspInfo_RecPids(i);
			staticMultipleRaspInf.EventStructure[i].event_descriptor	= ts->GetRaspInfo_EventsMask(i);
			staticMultipleRaspInf.EventStructure[i].packet_number		= 0;
			staticMultipleRaspInf.EventStructure[i].PCR					= ts->GetRaspInfo_PayloadsMask(i);
			staticMultipleRaspInf.EventStructure[i].reserved			= 0;
			staticMultipleRaspInf.EventStructure[i].timer				= 0;
		}
		else if ((((bool)ts->GetRaspInfo_StopAtLast()) == true) && (LastPacket_flag == false))
		{
			// do this section only once.
			LastPacket_flag = true;

			// Set to fillter last packet
			if (GetTransport() == XL_TRANSPORT_DSS)
			{
				// case of DSS
				staticMultipleRaspInf.EventStructure[i].pid					= m_LastPacketID;
				staticMultipleRaspInf.EventStructure[i].event_descriptor	= F_RASP_EV_RTS | F_RASP_EV_FIRST_REC_PACKET | F_RASP_EV_INTERNAL_RASP_TICK;
				staticMultipleRaspInf.EventStructure[i].packet_number		= 0;
				staticMultipleRaspInf.EventStructure[i].PCR					= 0;
				staticMultipleRaspInf.EventStructure[i].reserved			= 0;
				staticMultipleRaspInf.EventStructure[i].timer				= 0;
			}
			else
			{
				// case of DVB
				staticMultipleRaspInf.EventStructure[i].pid					= m_LastPacketID;
				staticMultipleRaspInf.EventStructure[i].event_descriptor	= PCR_FLAG | FIRST_RECORDED_PACKET | INTERNAL_RASP_TICK;
				staticMultipleRaspInf.EventStructure[i].packet_number		= 0;
				staticMultipleRaspInf.EventStructure[i].PCR					= 0;
				staticMultipleRaspInf.EventStructure[i].reserved			= 0;
				staticMultipleRaspInf.EventStructure[i].timer				= 0;
			}
				
		}
		else
		{
			// insert an invalid pid
			staticMultipleRaspInf.EventStructure[i].pid					= 0xFFFF;  // Invalid Pid
			staticMultipleRaspInf.EventStructure[i].event_descriptor	= 0;
			staticMultipleRaspInf.EventStructure[i].packet_number		= 0;
			staticMultipleRaspInf.EventStructure[i].PCR					= 0;
			staticMultipleRaspInf.EventStructure[i].reserved			= 0;
			staticMultipleRaspInf.EventStructure[i].timer				= 0;
		}	
	}

	// ** Rasp  Simulation  settings **  
	ts->GetRaspInfo_SimFileName(fileName,MAX_FNAME_LEN);
	memcpy(staticMultipleRaspInf.MPEGFilePath,fileName,MAX_FILENAME_SIZE);
	m_WritingFilesPath	=  staticMultipleRaspInf.MPEGFilePath;
	m_WritingFilesPath	+= "tmp";
	
	if(ts->GetRaspInfo_Simulate() == TRUE)
	{
		CString blckSize;
		BOOL reInit = FALSE;
		CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_DES_INIT,sDesInit);
		CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_DES_ENCRYPTION_BLOCK_SIZE, blckSize);
		if ((GetTransport() == XL_TRANSPORT_DSS) && (blckSize != "130"))
			reInit = TRUE;

#ifdef DES_SIMULATION		
		if ((sDesInit == "NO")||(reInit == TRUE))
		{
			/* set the encryption block size according to the selected stream info */
			CDesConfigDlg *desCfg = new CDesConfigDlg;
			CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_DES_ENCRYPTION_BLOCK_SIZE,
				(GetTransport() == XL_TRANSPORT_DSS)?"130":"188", TRUE);
		
			desCfg->SetParentDesInfPtr(&theApp.GetMainDlg()->g_des_inf);

			desCfg->Silent();

			delete desCfg;

			CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_DES_INIT,"YES", TRUE);
		}
#endif
		{
			CFileException exp;
			if(tmp.Open((char*)staticMultipleRaspInf.MPEGFilePath,CFile::modeRead, &exp)==0)
			{
				MessageBox("There was a problem opening the file.\nPlease check one of the following:\n1) The file path entered is not valid.\n2) The file is in use.\n",SYSTEM,MB_ICONEXCLAMATION | MB_OK);
				return;
			}
		}
		tmp.Close();
		while(tmp.Open(m_WritingFilesPath,CFile::modeCreate)==0)
		{
			if(MessageBox( "The directory of the MPEG file is write protected.\nDo you want to choose another directory?","Write Protected!", MB_ICONQUESTION | MB_OKCANCEL) == IDCANCEL)
			{
				MessageBox("Canceled !",SYSTEM);
				return;
			}

			CFileDialog OpenFileDialog(TRUE,"*.*",m_WrintingFilesBaseName,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
				OFN_NOREADONLYRETURN | OFN_EXPLORER,"All Files (*.*)|*.*||",NULL );
			if(OpenFileDialog.DoModal()==IDCANCEL)
			{
				MessageBox("Canceled !",SYSTEM);
				return;
			}
			m_WritingFilesPath=OpenFileDialog.GetPathName();
			m_WritingFilesPath+="tmp";
		}
		
		tmp.Close();
		tmp.Remove(m_WritingFilesPath);
		m_WritingFilesPath=m_WritingFilesPath.Left(m_WritingFilesPath.GetLength()-3);
	}// end of simulate

	memcpy(staticMultipleRaspInf.GeneratedFilesPath,m_WritingFilesPath.GetBuffer(200),200);
	
	staticMultipleRaspInf.additionalInf = 0;//init
	
	if(ts->GetRaspInfo_StopAtLast())
		staticMultipleRaspInf.additionalInf+=ADDITIONAL_INF_STOP_AT_LAST_PACKET;
	if((ts->GetRaspInfo_PrintTicks()) && (ts->GetRaspInfo_PrintToLog()))
		staticMultipleRaspInf.additionalInf+=ADDITIONAL_INF_WRITE_TICKS_TO_ELU;
	if(ts->GetRaspInfo_PrintToLog())
		staticMultipleRaspInf.additionalInf+=ADDITIONAL_INF_WRITE_EVENTS_TO_DEBUG_PORT;

	staticMultipleRaspInf.isRunRasp = 1;

	//Alex: store the directory name in staticMultipleRaspInf (later sent to STB)
	// user is expected to write dir name as "A:\dir"
	ts->GetRaspInfo_targetResultsDir((char *)str_tmp,20);
	memset(staticMultipleRaspInf.targetResultsDir,0,8);
	dir_start = (XUCHAR*)strchr((char *)str_tmp,'\\');
	
	dir_end = (XUCHAR*)strchr((char *)str_tmp,0);
	
	if(dir_start != 0 && dir_end > dir_start+1){ // now lets extract the first dir in the path (ex: A:\aaa\bbb  - extract aaa)
		dir_mid = (XUCHAR*)strchr((char *)dir_start+1,'\\');
		if(dir_mid != 0 && dir_mid < dir_end)
			dir_len = dir_mid-dir_start-1;
		else
			dir_len = dir_end-dir_start-1;
	}
	dir_len = (dir_len<0)?0:dir_len;
	dir_len = (dir_len>8)?8:dir_len;
	memcpy(staticMultipleRaspInf.targetResultsDir,dir_start+1,dir_len);

	// Alex: note that max 8 bytes are readable from targetResultsDir, or till the first 0 byte
	//	     depending what comes earlier.
	// Alex: end preparing

	// send the message
	//SendRaspMultipleTunerPIDs(&staticMultipleRaspInf,(ts->GetRaspInfo_Simulate())?1:0);		

	return;

}



/****************************************************************************/
void CRaspTab::OnChkPcComp() 
{
	// Get Data from Gui
	UpdateData();


	if(m_chk_pc_comp==1)
	{
		m_StreamFileName.EnableWindow(TRUE);
		m_TargetResultsDir.EnableWindow(FALSE); // Alex: i enable or simulation, or STB path
		m_btn_browse.EnableWindow();
	}
	else
	{
		m_StreamFileName.EnableWindow(FALSE);
		m_TargetResultsDir.EnableWindow(TRUE); // Alex: i enable or simulation, or STB path
		m_btn_browse.EnableWindow(FALSE);
	}	
}

/****************************************************************************/
void CRaspTab::OnChkPrintEvents() 
{
	UpdateData();

	if(m_chk_debug_print_events)
	{
		m_PrintTicksChkBox.EnableWindow(TRUE);
	}
	else
	{
		m_PrintTicksChkBox.EnableWindow(FALSE);
		// when we un-check the "print events to log" we also un-check "print ticks"
		m_chk_save_ticks = FALSE;
	}

	UpdateData(false);	
}


/****************************************************************************/
void CRaspTab::OnButtonBrowse() 
{
	CString pathStr;
	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_PCMPEGFILE_PATH,pathStr,"c:\\*.*");
	CFileDialog OpenFileDialog(TRUE,"*.*",pathStr,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | 
		OFN_FILEMUSTEXIST | OFN_EXPLORER,"All Files (*.*)|*.*||",NULL );
	if(OpenFileDialog.DoModal()==IDCANCEL)
		return;
	pathStr=OpenFileDialog.GetPathName();
	
	m_WrintingFilesBaseName=OpenFileDialog.GetFileName();
	
	m_StreamFileName.SetWindowText(pathStr);
	OnKillfocusRaspFileName(); /* save the new file name */
	CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_PCMPEGFILE_PATH,pathStr,TRUE);	
}

/****************************************************************************/
void CRaspTab::OnItemchangedListPid(NMHDR* pNMHDR, LRESULT* pResult) 
{

	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	POSITION	pos;

	int itemIndex =0;   // index of item (pid) in the pid list
	int itemOldState;   // old state ("focus" or "selected")
	int itemNewState;	// new state

	// get the index of the item
	itemIndex	 = (pNMListView->iItem);
	
	// Get the old state of the item
	itemOldState = (pNMListView->uOldState) & LVIS_SELECTED;
	
	// get the new state of the item
	itemNewState = (pNMListView->uNewState) & LVIS_SELECTED;

	pos = m_lbx_PidList.GetFirstSelectedItemPosition();

	// Case the item is SELECTED we restore data to members 
	if (itemNewState==LVIS_SELECTED && itemOldState == 0)
	{
		// Set GUI with data from members 
		SetPayloadMaskToGUI(m_PayloadsMask[itemIndex]);
		SetEventMaskToGUI  (m_EventMask   [itemIndex]);
		EnableEventsWindow(true);
		
	}

	// Case the item is UNSELECTED we save data to members 
	if (itemNewState == 0 && itemOldState == LVIS_SELECTED)
	{
		// restore mask from data base
		m_PayloadsMask[itemIndex] = GetPayloadMaskFromGUI();
		m_EventMask   [itemIndex] = GetEventMaskFromGUI  ();

		// Clear and disable the event window
		SetPayloadMaskToGUI(0);
		SetEventMaskToGUI  (0);
		EnableEventsWindow(false);
	}
	return;
}

/****************************************************************************/
void CRaspTab::OnKeydownListPid(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_KEYDOWN* pLVKeyDow = (LV_KEYDOWN*)pNMHDR;

	// Delete Key
	if(pLVKeyDow->wVKey==0x002e && pLVKeyDow->flags==0x00000153 && m_lbx_PidList.GetItemCount() > 0)
		RemovePID();
	*pResult = 0;
}

/****************************************************************************/
// Update all Controls in window from the Tuner Setting structure (from database)
void CRaspTab::UpdateAllControls()
{
	// static bool flag;
	int i;
	char pidStr[6];
	//CString str;
	CString btnStr;
	char fileName[MAX_FNAME_LEN] = {0};
	char pathName[MAX_F2P_NAME_LEN] = {0}; // Alex: to update the STB f2p path
	TUNER_SETTINGS *ts;
	
	// get pointer to structure
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	// Get Rasp Info
	
	//m_chk_save_ticks		 = ts->DATA.tabsInfo.raspInfo.printTicks;
	m_chk_save_ticks          = ts->GetRaspInfo_PrintTicks();
	//m_chk_debug_print_events = ts->DATA.tabsInfo.raspInfo.printToLog;
	m_chk_debug_print_events  = ts->GetRaspInfo_PrintToLog();
	//m_StopAtLastPacket		 = ts->DATA.tabsInfo.raspInfo.stopAtLast;
	m_StopAtLastPacket        = ts->GetRaspInfo_StopAtLast();
	//m_chk_pc_comp			 = ts->DATA.tabsInfo.raspInfo.simulate;
	m_chk_pc_comp             = ts->GetRaspInfo_Simulate();

	// Get events masks, paylaods masks and pid list
	for (i = 0;i < PIDS_MAX; i++)
	{
		//m_EventMask[i]  = ts->DATA.tabsInfo.raspInfo.events[i];
		m_EventMask[i]	  = ts->GetRaspInfo_EventsMask(i);
	    //m_PayloadsMask[i] = ts->DATA.tabsInfo.raspInfo.payloads[i];
	    m_PayloadsMask[i] = ts->GetRaspInfo_PayloadsMask(i);
		//m_PidList[i]	  = ts->DATA.tabsInfo.raspInfo.Pids[i];
		m_PidList[i]	  = ts->GetRaspInfo_RecPids(i);
	}

	// Get file name
	//m_StreamFileName.SetWindowText(ts->DATA.tabsInfo.raspInfo.simFile);
	ts->GetRaspInfo_SimFileName(fileName,MAX_FNAME_LEN);
	m_StreamFileName.SetWindowText(fileName);

	ts->GetRaspInfo_targetResultsDir(pathName,MAX_F2P_NAME_LEN);	//Alex: F2P path in STB	
	m_TargetResultsDir.SetWindowText(pathName);					//Alex

	// update all new data to GUI
	UpdateData(FALSE);


	// refresh Pc Compare Checkbox
	OnChkPcComp();

	// refresh Print Event Checkbox
	OnChkPrintEvents();

	// ** refresh Pidlist-Listbox form the new pid list **//

	// reset old list
	m_lbx_PidList.DeleteAllItems();
	
	// insert items
	i = 0;
	while(m_PidList[i] != 0)
	{
		sprintf(pidStr,"%x",m_PidList[i]);  // Convert to text (Hex)
		m_lbx_PidList.InsertItem(i,pidStr); // insert the item
		i++;
	}

	// Check if the list is not empty
	if (i == 0)
	{
		// Empty - disable event window
		EnableEventsWindow(false);

		// reset the window
		SetPayloadMaskToGUI(0);
		SetEventMaskToGUI(0);

	}
	else
	{
		//Not empty
		// Set the last pid to be selected
		m_lbx_PidList.SetItemState(i-1,LVIS_SELECTED,LVIS_SELECTED);
	}
	
	// up date the "Record" and "Stop" button with the currect xConn
	btnStr.Format("Record xConn %d",m_XConIdx);
	GetDlgItem(IDC_BTN_SEND)->SetWindowText(btnStr);
	btnStr.Format("Stop xConn %d",m_XConIdx);
	GetDlgItem(IDC_BTN_STOP)->SetWindowText(btnStr);
	
	return;
}


/****************************************************************************/
void CRaspTab::OnBtnStop() 
{
	//int i=0,current_record=0;
	//CFile tmp;
	static MULTIPLE_RASP_INF staticMultipleRaspInf;
	XUCHAR msg_data[MSG_LEN];
	int dw;
	TUNER_SETTINGS *ts;


	// Get pointer to Tuner Setting Data to the current xConn
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());
	
	// Insert the pipe info to the structure
	staticMultipleRaspInf.tunerNumber	= ts->GetXConnInfo_Tuner();
	staticMultipleRaspInf.XConnection	= ts->GetXConnInfo_XConn();

	// set the the data in the message buffer
	for(dw=0;dw<4;dw++)
	{
		msg_data[dw+ 0] =(XUCHAR) (staticMultipleRaspInf.tunerNumber>>(3-dw)*8)&0x000000ff;
		msg_data[dw+ 4] =(XUCHAR)(staticMultipleRaspInf.XConnection>>(3-dw)*8)&0x000000ff;
	}

	// bypass the communication dll rasp chip
	int res = SendMessageToIRD(2, MSG_LEN, MULTIPLE_RECORDING_STOP_TUNER_MESSAGE, 0, msg_data, 0);
	if(res)
	{
		MessageBox("Execution failed!",SYSTEM,MB_ICONHAND | MB_OK);
		return;
	}
}


void CRaspTab::OnKillfocusRaspFileName() 
{
	CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_RASP_STREAM_FILE_NAME,GetFileName());		
}

void CRaspTab::OnDropdownRaspFileName() 
{
	CString *Values;
	int size = CHarmRegistry::GetValues(CHarmRegistry::HARM_KEY_RASP_STREAM_FILE_NAME, &Values);
	m_StreamFileName.ResetContent();
	for (int i = 0; i < size; i++)
	{
		m_StreamFileName.AddString(Values[i]);
	}
	delete [] Values;	
}

CString CRaspTab::GetFileName()
{
	CString str;
	m_StreamFileName.GetWindowText(str);
//	memcpy(CKeepPaneInfo::GetXConSettings(GetXConnection())->GetRaspInfo()->simFile, str, str.GetLength());
	return str;
}



void CRaspTab::UpdatePlatform()
{
	int i=0;
	
	if (GetTransport()==XL_TRANSPORT_DSS)
	{
		GetDlgItem(IDC_STATIC_PID)->SetWindowText("SCID List");
		m_LastPacketID = DSS_LAST_PACKET_ID;
		m_PidToAdd.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
	}
	else
	{
		GetDlgItem(IDC_STATIC_PID)->SetWindowText("PID List");
		m_LastPacketID = NON_DSS_LAST_PACKET_ID;
		m_PidToAdd.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
	}


	// Set the Supported Event Window
	i=0;  // reset i
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		// case of DSS
		for (i=0;i<DSS_NUMBER_OF_EVENTS;i++)
		{
			m_Eevents[i].SetWindowText(s_dss_support_evnet[i].event_name);
			m_Eevents[i].ShowWindow(SW_SHOWNORMAL);
			if( (i != DSS_LOOKUP_TBL_INDEX_CWP_CORRUPTION) && (i != DSS_LOOKUP_TBL_INDEX_CWP_ARRIVED) )
			{
			m_Payloads[i].ShowWindow(SW_SHOWNORMAL);
		}
			else
			{
				m_Payloads[i].ShowWindow(SW_HIDE);
			}
		}
	}
	else
	{
		// Case of DVB
		for (i=0;i<DVB_NUMBER_OF_EVENTS;i++)
		{
			m_Eevents[i].SetWindowText(s_dvb_support_evnet[i].event_name);
			m_Eevents[i].ShowWindow(SW_SHOWNORMAL);
			if( (i != DVB_LOOKUP_TBL_INDEX_ECM_CORRUPTION) && (i != DVB_LOOKUP_TBL_INDEX_ECM_ARRIVED) )
			{
			m_Payloads[i].ShowWindow(SW_SHOWNORMAL);
		}
			else
			{
				m_Payloads[i].ShowWindow(SW_HIDE);
			}

		}
	}
	// hide the rest of the events
	while (i<NUM_EVENTS)
	{
		m_Eevents[i].ShowWindow(SW_HIDE);
		m_Payloads[i].ShowWindow(SW_HIDE);
		i++;
	}
	 
	// forces the window to redraw itself, erasing unneeded (invisible) checkboxes 
	RedrawWindow(); 
}

BOOL CRaspTab::OnSetActive() 
{

	UpdateStreamSettings(FALSE);

	// update the new info of setting (DVB or DSS) to the 
	UpdateAllControls();

	return CPropertyPage::OnSetActive();
}


// update stream settings from Dlg box or from Database
void CRaspTab::UpdateStreamSettings(BOOL dlgShow)
{
	static int mutex;
	if (mutex)
		return;
	mutex = 1;
	
	CGeneralTabStreamInfo::UpdateStreamSettings(dlgShow);
	
	
	mutex = 0;
}


/*===========================================================================*/
// save all data from window into Tuner Setting structure
// Called when we:
//  - Press the Record button
//  - Press the Record All button
//  - Press the Open button
//  - Press the Save button
//  - change xConn from the xConn settings windoew

void CRaspTab::SaveAllControls()
{
	CString str;
	int i;
	TUNER_SETTINGS *ts;
	POSITION	pos;
	int			itemIndex;
	
	// collect all data from window
	UpdateData();

	//  ** collect data from event window to member  ** //
	// Get the position of the selected item (PID)
	pos = m_lbx_PidList.GetFirstSelectedItemPosition();	

	if (pos != NULL)
	{
		// Get the index of the sellected item (PID)
		itemIndex = m_lbx_PidList.GetNextSelectedItem(pos);		

		// Collect the data form the GUI to the member list
		m_PayloadsMask[itemIndex] = GetPayloadMaskFromGUI();
		m_EventMask   [itemIndex] = GetEventMaskFromGUI  ();
	}

	// ************************************************** //

	
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());
	
	// save xConn
	// ts->DATA.xCon = GetXConnection();
	ts->SetXConnInfo_XConn((unsigned int)GetXConnection());

	// save Rasp Info
	//ts->DATA.tabsInfo.raspInfo.printTicks = m_chk_save_ticks;
	ts->SetRaspInfo_PrintTicks((BOOL)m_chk_save_ticks);
	//ts->DATA.tabsInfo.raspInfo.printToLog = m_chk_debug_print_events;
	ts->SetRaspInfo_PrintToLog((BOOL)m_chk_debug_print_events);
	//ts->DATA.tabsInfo.raspInfo.stopAtLast = m_StopAtLastPacket;
	ts->SetRaspInfo_StopAtLast((BOOL)m_StopAtLastPacket);
	//ts->DATA.tabsInfo.raspInfo.simulate	  = m_chk_pc_comp;
	ts->SetRaspInfo_Simulate((BOOL)m_chk_pc_comp);
	
	// Save events & payloads
	for (i = 0;i < PIDS_MAX; i++)
	{
		//ts->DATA.tabsInfo.raspInfo.events[i]	= m_EventMask[i];
		ts->SetRaspInfo_EventsMask(i,m_EventMask[i]);
	    //ts->DATA.tabsInfo.raspInfo.payloads[i]	= m_PayloadsMask[i];
	    ts->SetRaspInfo_PayloadsMask(i,m_PayloadsMask[i]);
		//ts->DATA.tabsInfo.raspInfo.Pids[i]		= m_PidList[i];
		ts->SetRaspInfo_RecPids(i,m_PidList[i]);
	}

	// save the file name
	m_StreamFileName.GetWindowText(str);
	//memcpy(ts->DATA.tabsInfo.raspInfo.simFile, str, str.GetLength());
	ts->SetRaspInfo_SimFileName(str,str.GetLength());

	//Alex:save f2p path
	str.Empty(); // clear the string.
	m_TargetResultsDir.GetWindowText(str);
	ts->SetRaspInfo_targetResultsDir(str,str.GetLength());

	return;
}

void CRaspTab::OnBtnXconsettings() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnButtonSettings();
	UpdateData(FALSE);
}


void CRaspTab::UpdateXconnData()
{
	UpdateData(FALSE);
}


/*void CRaspTab::OnEditchangeXconnection() 
{
	// TODO: Add your control notification handler code here
	//UpdateData();
 	SaveAllControls();			// do nothing
 	UpdateStreamSettings(FALSE);
	UpdateAllControls();
}*/

void CRaspTab::OnSelchangeXconnection() 
{
	// TODO: Add your control notification handler code here	
	m_XConIdx = GetXConnection();
	CGeneralTabStreamInfo::OnChangeXConnection();
	
}

void CRaspTab::OnSetfocusXconnection() 
{
	// TODO: Add your control notification handler code here
	CGeneralTabStreamInfo::OnSetFocusXConnection();
}



// Set event mask to GUI 
void CRaspTab::SetEventMaskToGUI(XULONG bitMask)
{
	int i=0;
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		// case of DSS
		for (i=0;i<DSS_NUMBER_OF_EVENTS;i++)
		{
			if ((bitMask & s_dss_support_evnet[i].event_mask) == s_dss_support_evnet[i].event_mask)
			{
				m_Eevents[i].SetCheck(1);	// Check
			}
			else
			{
				m_Eevents[i].SetCheck(0);	// un-Check
			}
		}
	}
	else
	{
		// Case of DVB
		for (i=0;i<DVB_NUMBER_OF_EVENTS;i++)
		{
			if ((bitMask & s_dvb_support_evnet[i].event_mask) == s_dvb_support_evnet[i].event_mask)
			{
				m_Eevents[i].SetCheck(1);	// Check
			}
			else
			{
				m_Eevents[i].SetCheck(0);	// un-Check
			}
		}
	}
}

// Get the event mask from GUI 
XULONG CRaspTab::GetEventMaskFromGUI()
{
	int i=0;
	XULONG bitMask = 0;
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		// case of DSS
		for (i=0;i<DSS_NUMBER_OF_EVENTS;i++)
		{
			if (m_Eevents[i].GetCheck())
			{
				bitMask |= s_dss_support_evnet[i].event_mask;
			}
		}
	}
	else
	{
		// Case of DVB
		for (i=0;i<DVB_NUMBER_OF_EVENTS;i++)
		{
			if (m_Eevents[i].GetCheck())
			{
				bitMask |= s_dvb_support_evnet[i].event_mask;
			}
		}
	}
	return bitMask;
}




// Set Payload mask to GUI 
void CRaspTab::SetPayloadMaskToGUI(XULONG bitMask)
{
	int i=0;
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		// case of DSS
		for (i=0;i<DSS_NUMBER_OF_EVENTS;i++)
		{
			if ((bitMask & s_dss_support_evnet[i].event_mask) == s_dss_support_evnet[i].event_mask)
			{
				m_Payloads[i].SetCheck(1);   // Check
			}
			else
			{
				m_Payloads[i].SetCheck(0);	// un-Check
			}
		}
	}
	else
	{
		// Case of DVB
		for (i=0;i<DVB_NUMBER_OF_EVENTS;i++)
		{
			if ((bitMask & s_dvb_support_evnet[i].event_mask) == s_dvb_support_evnet[i].event_mask)
			{
				m_Payloads[i].SetCheck(1);	// Check
			}
			else
			{
				m_Payloads[i].SetCheck(0);	// un-Check
			}
		}
	}
}

// Get the Payload mask from GUI 
XULONG CRaspTab::GetPayloadMaskFromGUI()
{
	int i=0;
	XULONG bitMask = 0;
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		// case of DSS
		for (i=0;i<DSS_NUMBER_OF_EVENTS;i++)
		{
			if (m_Payloads[i].GetCheck())
			{
				bitMask |= s_dss_support_evnet[i].event_mask;
			}
		}
	}
	else
	{
		// Case of DVB
		for (i=0;i<DVB_NUMBER_OF_EVENTS;i++)
		{
			if (m_Payloads[i].GetCheck())
			{
				bitMask |= s_dvb_support_evnet[i].event_mask;
			}
		}
	}
	return bitMask;
}




// enable/disable Event Window 
void CRaspTab::EnableEventsWindow(bool bEnable)
{
	int i=0;
	XULONG bitMask = 0;
	if (GetTransport() == XL_TRANSPORT_DSS)
	{
		// case of DSS
		for (i=0;i<DSS_NUMBER_OF_EVENTS;i++)
		{
			m_Eevents[i].EnableWindow(bEnable);
			m_Payloads[i].EnableWindow(bEnable);
		}

		// Always disable "Internal Rasp Ticks" and "first recoded packet"
		m_Eevents [DSS_LOOKUP_TBL_INDEX_FIRST_REC_PACKET   ].EnableWindow(false);
		m_Eevents [DSS_LOOKUP_TBL_INDEX_INTERNAL_RASP_TICK ].EnableWindow(false);
		m_Payloads[DSS_LOOKUP_TBL_INDEX_FIRST_REC_PACKET   ].EnableWindow(false);
		m_Payloads[DSS_LOOKUP_TBL_INDEX_INTERNAL_RASP_TICK ].EnableWindow(false);
	}
	else
	{
		// Case of DVB
		for (i=0;i<DVB_NUMBER_OF_EVENTS;i++)
		{
			m_Eevents[i].EnableWindow(bEnable);
			m_Payloads[i].EnableWindow(bEnable);
		}

		// Always disable "Internal Rasp Ticks" and "first recoded packet"
		m_Eevents [DVB_LOOKUP_TBL_INDEX_FIRST_REC_PACKET   ].EnableWindow(false);
		m_Eevents [DVB_LOOKUP_TBL_INDEX_INTERNAL_RASP_TICK ].EnableWindow(false);
		m_Payloads[DVB_LOOKUP_TBL_INDEX_FIRST_REC_PACKET   ].EnableWindow(false);
		m_Payloads[DVB_LOOKUP_TBL_INDEX_INTERNAL_RASP_TICK ].EnableWindow(false);

	}
	return ;
}


BOOL CRaspTab::OnKillActive() 
{
	// TODO: Add your specialized code here and/or call the base class
	
	// save all data from GUI to TS Database
	SaveAllControls();
	
	return CPropertyPage::OnKillActive();
}

bool CRaspTab::GetDataByte(long *dataByteInDecimal)
{
	char	 strDataByte[10];
	CString  csDataByte;	

	// Get the data byte to corrupt (as string)
	m_CorruptionDataByte.GetLine(0,strDataByte,10);

	// convert to CString
	csDataByte.Format(strDataByte);

	// reomve the last to carecters ("\r\n") from the string
	csDataByte = csDataByte.Left(csDataByte.GetLength() - 2);
	
	if (csDataByte.IsEmpty())  // check if the string is epmty
	{
		//case that data byte didn't enter
		return false;
	}

	// convert string(hex) to int
	sscanf(strDataByte ,"%x", dataByteInDecimal);
	return true;

}
