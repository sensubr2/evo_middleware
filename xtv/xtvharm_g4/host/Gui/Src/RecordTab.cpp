// RecordTab.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "XtvLite.h"
#include "RecordTab.h"
#include "harmregistry.h"
#include "KeepPaneInfo.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CRecordTab property page
IMPLEMENT_DYNCREATE(CRecordTab, CPropertyPage)

/*===========================================================================*/
CRecordTab::CRecordTab() : CPropertyPage(CRecordTab::IDD)
{
	//{{AFX_DATA_INIT(CRecordTab)
	m_radio_scrambled = 0;
	m_btn_append = FALSE;
	m_Simulation = FALSE;
	//m_PCECMEmulation = FALSE;
	//}}AFX_DATA_INIT
}

/*===========================================================================*/
CRecordTab::~CRecordTab()
{
}

/*===========================================================================*/
void CRecordTab::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CRecordTab)
	DDX_Control(pDX, IDC_XCONNECTION, m_XConnection);
	//DDX_Control(pDX, IDC_STREAM_FILE_NAME, m_StreamFName);
	//DDX_Control(pDX, IDC_BUTTON_BROWSE, m_BtnBrowse);
	DDX_Control(pDX, IDC_RECORD_FILE_NAME, m_FileNameCombo);
	DDX_Control(pDX, IDC_BTN_XCONSETTINGS, m_Btn_XConSettings);
	DDX_Control(pDX, IDC_BUTTON_STOP, m_btn_stop);
	DDX_Control(pDX, IDC_BUTTON_RECORD, m_btn_record);
	DDX_Control(pDX, IDC_DIVIDE_MID_BUTTON, m_btn_divide_mid);
	DDX_Radio(pDX, IDC_RADIO_CLEAR, m_radio_scrambled);
	DDX_Check(pDX, IDC_CHECK_APPEND, m_btn_append);
	//DDX_Check(pDX, IDC_CHK_PC_COMP, m_PCECMEmulation);
	DDX_Control(pDX, IDC_STREAMINFO_LIST, m_StreamInfoList);
	//DDX_Control(pDX, IDC_COMBO_RECORD_TUNER, m_TunerToUse);
	//}}AFX_DATA_MAP
}

/*===========================================================================*/
BEGIN_MESSAGE_MAP(CRecordTab, CPropertyPage)
	//{{AFX_MSG_MAP(CRecordTab)
	ON_BN_CLICKED(IDC_BTN_OPEN, OnBtnOpen)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_BN_CLICKED(IDC_BUTTON_RECORD, OnButtonRecord)
	ON_BN_CLICKED(IDC_BUTTON_STOP, OnButtonStop)
	ON_BN_CLICKED(IDC_RADIO_CLEAR, OnRadioClear)
	ON_BN_CLICKED(IDC_RADIO_SCRAMBLED, OnRadioScrambled)
	ON_CBN_KILLFOCUS(IDC_RECORD_FILE_NAME, OnKillfocusRecordFileName)
	ON_CBN_DROPDOWN(IDC_RECORD_FILE_NAME, OnDropdownRecordFileName)
	ON_BN_CLICKED(IDC_BTN_XCONSETTINGS, OnBtnXconsettings)
	ON_CBN_SELCHANGE(IDC_XCONNECTION, OnSelchangeXconnection)
	ON_CBN_SETFOCUS(IDC_XCONNECTION, OnSetfocusXconnection)
	ON_BN_CLICKED(IDC_DIVIDE_MID_BUTTON, OnDivideMidButton)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// CRecordTab message handlers
/*===========================================================================*/
BOOL CRecordTab::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	int	i;
	
	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++)	{
		m_VideoRecordPids[i].SubclassDlgItem(IDC_RICHEDIT_VIDEO_0+i,this);
		m_VideoRecordPids[i].SetEventMask(ENM_CHANGE);
		m_VideoEcmPids[i].SubclassDlgItem(IDC_RICHEDIT_VECM_0 +i,this);
		m_VideoEcmPids[i].SetEventMask(ENM_CHANGE);
	}
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)	{
		m_AudioRecordPids[i].SubclassDlgItem(IDC_RICHEDIT_AUDIO_0+i,this);
		m_AudioRecordPids[i].SetEventMask(ENM_CHANGE);
		m_AudioEcmPids[i].SubclassDlgItem(IDC_RICHEDIT_AECM_0 +i,this);
		m_AudioEcmPids[i].SetEventMask(ENM_CHANGE);
	}
	m_PcrPid.SubclassDlgItem(IDC_RICHEDIT_PCR, this);
	m_PcrPid.SetEventMask(ENM_CHANGE);

	//OnChkPcComp();

	// Load icons images
	HICON hIcon;
	hIcon = AfxGetApp()->LoadIcon(IDI_ICON_RECORD);
	m_btn_record.SetIcon(hIcon);
	hIcon = AfxGetApp()->LoadIcon(IDI_ICON_STOP);
	m_btn_stop.SetIcon(hIcon);

	// Limit file name to 256 Charecters
	m_FileNameCombo.LimitText(256);

	// update control to fit DSS or DVB
	UpdatePlatform();

	/* Set the tuner/xcon selection combo box */
	Initialize();
	
	//???
	RecordInfClear();

	// update data from database to window
	UpdateAllControls();

	// update data to dialog
	//UpdateData(FALSE);

	// scrambled dialog setting
	//if(m_radio_scrambled)
	//	OnRadioScrambled();
	//else
	//	OnRadioClear();
	
	return TRUE;  
}

/*===========================================================================*/
void CRecordTab::OnBtnOpen() 
{
	CString recDataFilePath;
	
	/* Set an open file dialog */
	CFileDialog OpenFileDialog(	
		TRUE,
		"*.rec",
		NULL,
		OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT|OFN_FILEMUSTEXIST|OFN_EXPLORER,
		"Record Test Data Files (*.rec)|*.rec||",
		NULL 
	);

	if(OpenFileDialog.DoModal() == IDCANCEL)
		return;

	/* Open the dialog for getting the file path */
	recDataFilePath = OpenFileDialog.GetPathName();

	RecordInfFromFile(recDataFilePath.GetBuffer(100));
	//if(m_radio_scrambled)
	//	OnRadioScrambled();
	//else
	//	OnRadioClear();

	return;
}

/*===========================================================================*/
void CRecordTab::OnBtnSave() 
{	
	CString recDataFilePath;
	
	/* Set an open file dialog */
	CFileDialog OpenFileDialog(
		FALSE,
		"*.rec",
		NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT|OFN_FILEMUSTEXIST|OFN_EXPLORER,
		"Record Test Data Files (*.rec)|*.rec||",
		NULL 
	);
	
	if(OpenFileDialog.DoModal() == IDCANCEL)
		return;

	/* Open the dialog for getting the file path */
	recDataFilePath = OpenFileDialog.GetPathName();

	RecordInfToFile(recDataFilePath.GetBuffer(100));	

	return;
}

/*===========================================================================*/
void CRecordTab::OnBtnClear() 
{
	/* First let the user know he will loose current data */
	if(MessageBox("Clear, and loose the current data?","Unsaved Data!", MB_ICONQUESTION|MB_YESNO) == IDNO)
			return;

	TUNER_SETTINGS *ts = new TUNER_SETTINGS(GetXConnection());
	CKeepPaneInfo::SetXConSettings(GetXConnection(),ts);


	OnChangeXConnection();


	/* Clear the data */
	//RecordInfClear();

	//ClearStreamSettings();
	return;
}

/*===========================================================================*/
void CRecordTab::OnButtonRecord() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		i, offset = 0;
	XUSHORT	numPids;
	XUSHORT	tmpPid;
	XUSHORT pidType;
	XL_STREAM_CONFIG streamConfig;
	CString str;
	XULONG tuner, demux;

	TUNER_SETTINGS* ts;

	// Get Data from dialog box
	if(!UpdateData(TRUE))
		return;

	/* get the XL_STREAM_CONFIG structure for the given xconnection */
//	streamConfig = theApp.GetXConSettings(m_edit_xconnection,
//						tuner,
//						demux)->GetStructData();

//	streamConfig = CKeepPaneInfo::GetXConSettings(GetXConnection())->GetStreamConfig();
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());	
	ts->GetXConnInfo_StreamConfig(&streamConfig);

//	tuner = CKeepPaneInfo::GetXConSettings(GetXConnection())->DATA.tunerId;
//	tuner = GetTuner();
	tuner = ts->GetXConnInfo_Tuner();

//	demux = GetDemux();
	demux = ts->GetXConnInfo_Demux();

	/* xConnection */
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	/* isScrambled */
	ltoc(m_radio_scrambled, &msg_data[offset]);
	offset += 4;

	/* isAppend */
	ltoc(m_btn_append, &msg_data[offset]);
	offset += 4;
	
	/* tunerNumber */
	ltoc(tuner, &msg_data[offset]);
	offset += 4;

	/* demuxNumber */
	ltoc(demux, &msg_data[offset]);
	offset += 4;

	/* numPids */
	numPids = 0;
	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++)
	{
		if(tmpPid = m_VideoRecordPids[i].GetShort())
			numPids++;
	}
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)
	{
		if(tmpPid = m_AudioRecordPids[i].GetShort())
			numPids++;
	}

	// PCR Pid, PCR don't exist in DSS.
	if((streamConfig.transport != XL_TRANSPORT_DSS)&&(tmpPid = m_PcrPid.GetShort()))
		numPids++;

	// Number of PID 
	stoc((XUSHORT)numPids, &msg_data[offset]);
	offset += 2;

	/* Pid list */
	/* Video */
	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++)
	{
		if(tmpPid = m_VideoRecordPids[i].GetShort())
		{
			stoc(tmpPid, &msg_data[offset]);
			offset += 2;
			stoc(pidType = XL_PID_TYPE_VIDEO, &msg_data[offset]);
			offset += 2;
			stoc(m_VideoEcmPids[i].GetShort(), &msg_data[offset]);
			offset += 2;
		}
	}
	/* Audio */
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)
	{
		if(tmpPid = m_AudioRecordPids[i].GetShort())
		{
			stoc(tmpPid, &msg_data[offset]);
			offset += 2;
			stoc(pidType = XL_PID_TYPE_AUDIO, &msg_data[offset]);
			offset += 2;
			stoc(m_AudioEcmPids[i].GetShort(), &msg_data[offset]);
			offset += 2;
		}
	}	

	/* PCR */
	/* we're working on DVB & we have a valid PCR value ready */
	if ((streamConfig.transport != XL_TRANSPORT_DSS)&&(tmpPid = m_PcrPid.GetShort()))
	{
		/* PCR */
		stoc(m_PcrPid.GetShort(), &msg_data[offset]);
		offset += 2;
		stoc(pidType = XL_PID_TYPE_PCR, &msg_data[offset]);
		offset += 2;
		stoc((XUSHORT)0, &msg_data[offset]);
		offset += 2;
	}

	/* Stream Config */
	SetStreamData(&msg_data[offset],(XL_STREAM_CONFIG*)&streamConfig, MSG_LEN-offset);
//	offset += 24;
//	offset += 28;	/* new version, with S/R */
	offset += 32;	/* new version, with audio type */

	/* file name */
	memcpy(&msg_data[offset],GetFileName().GetBuffer(50),50);
	offset += 50;
	
	
	// SS Information
	/* we Send all keys (Base,Read,Write) because future different SS Types may
	uses these key how ever they wants */

	// SS enable
	msg_data[offset]   = (char)ts->GetXConnInfo_SS_Enable();
	offset ++;

	// SS type
	msg_data[offset]   = (char)ts->GetXConnInfo_SS_type();
	offset ++;
	
	// SS Base Key
	ts->GetXConnInfo_SS_BaseKey((char*)&msg_data[offset],GEN_TAB_SS_MAX_KEY_LEN);
	offset += GEN_TAB_SS_MAX_KEY_LEN;
	
	// SS Read Key
	ts->GetXConnInfo_SS_ReadKey((char*)&msg_data[offset],GEN_TAB_SS_MAX_KEY_LEN);
	offset += GEN_TAB_SS_MAX_KEY_LEN;
	
	// SS Write Key
	ts->GetXConnInfo_SS_WriteKey((char*)&msg_data[offset],GEN_TAB_SS_MAX_KEY_LEN);
	offset += GEN_TAB_SS_MAX_KEY_LEN;



	// Send the message
	int res = SendMessageToIRD(5, MSG_LEN, 3, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		return;
	}	
}

/*===========================================================================*/
void CRecordTab::OnButtonStop() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		offset = 0;
	
	if(!UpdateData(TRUE))
		return;

	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	int res = SendMessageToIRD(5, MSG_LEN, 4, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		return;
	}
}

/*===========================================================================*/
void CRecordTab::RecordInfClear()
{
	int i;

	// Set all Video Pids to zero
	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++)	{
		m_VideoRecordPids[i].SetTextFromLong(0);
		m_VideoEcmPids[i].SetTextFromLong(0);
	}
	
	// Set all Audio Pids to zero
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)	{
		m_AudioRecordPids[i].SetTextFromLong(0);
		m_AudioEcmPids[i].SetTextFromLong(0);
	}

	// Set all PCR Pid to zero
	m_PcrPid.SetTextFromLong(0);
	
	// Clear file name
	m_FileNameCombo.ResetContent();

	// Clear "Apend" Checkbox
	m_btn_append		= FALSE;
	
	// Set Scrambled radio button to Clear
	m_radio_scrambled = 0;
	OnRadioClear();
	
	// finally update all data to dialog box
	UpdateData(FALSE);
}

/*===========================================================================*/
void CRecordTab::RecordInfToFile(char *path)
{
	
	CFile	file(path, CFile::modeCreate | CFile::modeWrite);
	CArchive ar(&file, CArchive::store);

	TUNER_SETTINGS *ts;

	// Get all Data from window
	UpdateData();

	// save all data to database
	SaveAllControls();
	
	// Get pointer to Tuner Setting Data to the current xConn
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	ts->Serialize(ar);
	return;
}

/*===========================================================================*/
void CRecordTab::RecordInfFromFile(char *path)
{
	CFile	file(path, CFile::modeRead);
	CArchive ar(&file, CArchive::load);
	CString str;
	TUNER_SETTINGS *file_ts = new TUNER_SETTINGS();
	TUNER_SETTINGS *ts = NULL;




	// Save old values to database
	SaveAllControls();

	// get info from file
	file_ts->Serialize(ar);

	CKeepPaneInfo::SetXConSettings(file_ts->GetXConnInfo_XConn(),file_ts);

/*
	// get the xConn from the file
	ts = CKeepPaneInfo::GetXConSettings(file_ts->DATA.xCon);

	// Copy Record info from file into database
	ts->SetRecordInfo(file_ts->GetRecordInfo());

	// Copy Stream Config info from file into database
	ts->SetStreamConfig(file_ts->GetStreamConfig());

	// Copy pipe info from file into database
	ts->DATA.decoder		= file_ts->DATA.decoder;
	ts->DATA.demux			= file_ts->DATA.demux;
	ts->DATA.scrambleFlag	= file_ts->DATA.scrambleFlag;
	ts->DATA.tunerId		= file_ts->DATA.tunerId;
*/
	// ** uactivate the new loaded xConn settings  **
	// Set new xConn
//	m_XConnection.SetCurSel(file_ts->DATA.xCon);
	m_XConnection.SetCurSel(file_ts->GetXConnInfo_XConn());
	OnChangeXConnection();

	// delete file_ts;	

	return;
}

/*===========================================================================*/
void CRecordTab::OnRadioClear() 
{
	int i;
	GetDlgItem(IDC_VIDEO_ECM_LIST_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_AUDIO_ECM_LIST_GROUP)->EnableWindow(FALSE);
	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++) {
		GetDlgItem(IDC_RICHEDIT_VECM_0 +i)->EnableWindow(FALSE);
	}
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++) {
		GetDlgItem(IDC_RICHEDIT_AECM_0 +i)->EnableWindow(FALSE);
	}
}

/*===========================================================================*/
void CRecordTab::OnRadioScrambled() 
{
	int i;
	GetDlgItem(IDC_VIDEO_ECM_LIST_GROUP)->EnableWindow();
	GetDlgItem(IDC_AUDIO_ECM_LIST_GROUP)->EnableWindow();
	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++) {
		GetDlgItem(IDC_RICHEDIT_VECM_0 +i)->EnableWindow();
	}
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++) {
		GetDlgItem(IDC_RICHEDIT_AECM_0 +i)->EnableWindow();
	}
}

/*===========================================================================*/
void CRecordTab::OnKillfocusRecordFileName() 
{
	// TODO: Add your control notification handler code here
	CString str;
	m_FileNameCombo.GetWindowText(str);
	str.MakeUpper();
	m_FileNameCombo.SetWindowText(str);
	//UpdateData(FALSE);
	CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_RECORD_INTO_FILE_NAME,GetFileName());		
}

/*===========================================================================*/
void CRecordTab::OnDropdownRecordFileName() 
{
	// TODO: Add your control notification handler code here
	CString *Values;
	int size = CHarmRegistry::GetValues(CHarmRegistry::HARM_KEY_RECORD_INTO_FILE_NAME, &Values);
	m_FileNameCombo.ResetContent();
	for (int i = 0; i < size; i++)
	{
		m_FileNameCombo.AddString(Values[i]);
	}
	delete [] Values;	
}

/*===========================================================================*/
inline CString CRecordTab::GetFileName()
{
	CString str;
	m_FileNameCombo.GetWindowText(str);
	str.MakeUpper();
	return str;
}

/*===========================================================================*/
void CRecordTab::UpdatePlatform()
{
	int i;
	if (GetTransport()==XL_TRANSPORT_DSS)
	{
		GetDlgItem(IDC_VIDEO_PID_LIST_GROUP)->SetWindowText("SCID List");
		GetDlgItem(IDC_VIDEO_ECM_LIST_GROUP)->SetWindowText("CWP's");
		GetDlgItem(IDC_PCR_PID_LIST_GROUP)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_STAT_PCR)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_RICHEDIT_PCR)->ShowWindow(SW_HIDE);
		m_PcrPid.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
		for (i=0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)
		{
			m_VideoRecordPids[i].SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
			m_VideoEcmPids[i].SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
			m_AudioRecordPids[i].SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
			m_AudioEcmPids[i].SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
		}
	}
	else
	{
		GetDlgItem(IDC_VIDEO_PID_LIST_GROUP)->SetWindowText("PID List");
		GetDlgItem(IDC_VIDEO_ECM_LIST_GROUP)->SetWindowText("ECM's");
		GetDlgItem(IDC_PCR_PID_LIST_GROUP)->ShowWindow(SW_SHOW);
		GetDlgItem(IDC_STAT_PCR)->ShowWindow(SW_SHOW);
		GetDlgItem(IDC_RICHEDIT_PCR)->ShowWindow(SW_SHOW);
		m_PcrPid.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
		for (i=0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)
		{
			m_VideoRecordPids[i].SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
			m_VideoEcmPids[i].SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
			m_AudioRecordPids[i].SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
			m_AudioEcmPids[i].SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
		}
	}
	UpdateData(FALSE);
}



/*===========================================================================*/
// Update all Controls in window from database
void CRecordTab::UpdateAllControls()
{
//	CButton *btn;
	CString str;
	char fileName[MAX_FNAME_LEN] = {0};
	int i;
	TUNER_SETTINGS *ts;
	//UpdateData();

	// UpdateStreamSettings(FALSE);
	
	// get the active xConn
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());
	
	// set Scrambled/Clear Radio button
	//m_radio_scrambled = ts->DATA.scrambleFlag;
	m_radio_scrambled = ts->GetRecInfo_IsScrambled();

	// set PCR Pid
	//str.Format("%u",ts->GetRecordInfo()->PCR);
	str.Format("%u",ts->GetRecInfo_PCRPid());
	m_PcrPid.SetWindowText(str);

	// set audio pids (and audio ECM)
	for (i=0; i < NUM_AUDIO_PIDS_SUPPORTED && i < PIDS_MAX; i++)
	{
		//if (ts->GetRecordInfo()->audioPids[i] != 0)
			//str.Format("%X",ts->GetRecordInfo()->audioPids[i]);
		if (ts->GetRecInfo_AudioPids(i) != 0)
			str.Format("%X",ts->GetRecInfo_AudioPids(i));
		else
			str = "";
		m_AudioRecordPids[i].SetWindowText(str);
		
		//if (ts->GetRecordInfo()->audioEcmPids[i] != 0)
			//str.Format("%X",ts->GetRecordInfo()->audioEcmPids[i]);
		if (ts->GetRecInfo_AudioECMPids(i) != 0)
			str.Format("%X",ts->GetRecInfo_AudioECMPids(i));
		else
			str = "";
		m_AudioEcmPids[i].SetWindowText(str);
	}

	// set video pids (and video ECM)
	for (i=0; i < NUM_VIDEO_PIDS_SUPPORTED && i < PIDS_MAX; i++)
	{
		//if (ts->GetRecordInfo()->videoPids[i] != 0)
		//	str.Format("%X",ts->GetRecordInfo()->videoPids[i]);
		if (ts->GetRecInfo_VideoPids(i) != 0)
			str.Format("%X",ts->GetRecInfo_VideoPids(i));
		else
			str = "";
		
		m_VideoRecordPids[i].SetWindowText(str);

		//if (ts->GetRecordInfo()->videoEcmPids[i] != 0)
		//	str.Format("%X",ts->GetRecordInfo()->videoEcmPids[i]);
		if (ts->GetRecInfo_VideoECMPids(i) != 0)
			str.Format("%X",ts->GetRecInfo_VideoECMPids(i));
		else
			str = "";
		
		m_VideoEcmPids[i].SetWindowText(str);
	}

	// set "Append" CheckBox
	// m_btn_append = ts->GetRecordInfo()->isRecordAppend;
	m_btn_append = ts->GetRecInfo_IsAppend();


	// set file name
	//m_FileNameCombo.SetWindowText(ts->GetRecordInfo()->recFileName);
	ts->GetRecInfo_FileName(fileName,MAX_FNAME_LEN);
	m_FileNameCombo.SetWindowText(fileName);

	UpdateData(FALSE);

	if (m_radio_scrambled == 1)
		OnRadioScrambled();
	else
		OnRadioClear();

}

/*===========================================================================*/
// save all data from window into database
void CRecordTab::SaveAllControls()
{
	CString str;
	int i;
	TUNER_SETTINGS *ts;
	
	// collect all data from window
	UpdateData();
	
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());
	
	// save xConn
	// ts->DATA.xCon = GetXConnection();
	ts->SetXConnInfo_XConn((unsigned int)GetXConnection());

	// save Scrambled/Clear Radio button
	//ts->DATA.scrambleFlag = m_radio_scrambled;
	ts->SetRecInfo_IsScrambled((BOOL)m_radio_scrambled);

	
	// save PCR Pid
	m_PcrPid.GetWindowText(str);
	//ts->GetRecordInfo()->PCR = atol(str);
	ts->SetRecInfo_PCRPid(atol(str));

	
	// save all audio pids
	for (i=0; i < NUM_AUDIO_PIDS_SUPPORTED && i < PIDS_MAX; i++)
	{
		//ts->GetRecordInfo()->audioPids[i] = m_AudioRecordPids[i].GetLong();
		//ts->GetRecordInfo()->audioEcmPids[i] = m_AudioEcmPids[i].GetLong();	
		ts->SetRecInfo_AudioPids(i,m_AudioRecordPids[i].GetLong());
		ts->SetRecInfo_AudioECMPids(i,m_AudioEcmPids[i].GetLong());

	}

	// save all video pids
	for (i=0; i < NUM_VIDEO_PIDS_SUPPORTED && i < PIDS_MAX; i++)
	{
		//ts->GetRecordInfo()->videoPids[i] = m_VideoRecordPids[i].GetLong();
		//ts->GetRecordInfo()->videoEcmPids[i] = m_VideoEcmPids[i].GetLong();	
		ts->SetRecInfo_VideoPids(i,m_VideoRecordPids[i].GetLong());
		ts->SetRecInfo_VideoECMPids(i,m_VideoEcmPids[i].GetLong());
	}

	// save Append CheckBox
	//ts->GetRecordInfo()->isRecordAppend = m_btn_append;
	ts->SetRecInfo_IsAppend((BOOL)m_btn_append);

	// save file name
	m_FileNameCombo.GetWindowText(str);
	// memcpy(ts->GetRecordInfo()->recFileName, str, MAX_FNAME_LEN);
	ts->SetRecInfo_FileName(str,str.GetLength());

	//CKeepPaneInfo::SetXConSettings(GetXConnection(), ts);
}

/*===========================================================================*/
BOOL CRecordTab::OnSetActive() 
{
	UpdateStreamSettings(FALSE);
	return CPropertyPage::OnSetActive();
}

/*===========================================================================*/
void CRecordTab::OnBtnXconsettings() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnButtonSettings();
	UpdateData(FALSE);
}



/*===========================================================================*/
inline void CRecordTab::UpdateXconnData()
{
	UpdateData(FALSE);
}

void CRecordTab::OnSelchangeXconnection() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnChangeXConnection();
	UpdateData(FALSE);
}

void CRecordTab::OnSetfocusXconnection() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnSetFocusXConnection();
}

/*===========================================================================*/
void CRecordTab::OnDivideMidButton() 
{
	XUCHAR	  msg_data[MSG_LEN];
	int	  	  offset = 0, origin =0;
	CString   RecordingDirName;
	CString   NewRecordingDirName;
	CString   NewRecordingDirNamePrefix;
	int       findRc, strLen;
	static unsigned long   newDirNameSuffix = 1;
	

	/* Update tab data entries, and check the edit entry inputs inserted by the user*/
	if(!UpdateData(TRUE))
		return;

	/* get the file name from record tab into RecordingDirName*/
	RecordingDirName = GetFileName();

	if(RecordingDirName.IsEmpty())
	{
		MessageBox("Recording File Name is empty!",NULL,MB_ICONHAND | MB_OK);
		return;
	}

	/* Since the mechanism to divide the file is using media access (NDS core) for both
	   HDI and HPK, the assumption is that file name must be stream.str*/
	findRc = RecordingDirName.Find("\\STREAM.STR");
	if (findRc == -1)
	{
		MessageBox("Recording File Name to divide must be STREAM.STR!",NULL,MB_ICONHAND | MB_OK);
		return;
	}
	/* Delete file name since when using MA API we need to send only the directory name*/
	strLen = RecordingDirName.Delete(findRc, 11);

	/* Ensure that the file path contain the root (A:\)*/
//	findRc = RecordingDirName.Find("A:\\");
//	if (findRc == -1)
//	{
//		MessageBox("Recording File path must start with root directory A:\\!",NULL,MB_ICONHAND | MB_OK);
//		return;
//	}
	
	/* if dir name is longer then 11 ( A:\ (3) + MAX DIR NAME (8) = 11) its an error*/
	strLen = RecordingDirName.GetLength();
	if (strLen > 11)
	{
		MessageBox("File directory must be shorter then 8 characters!",NULL,MB_ICONHAND | MB_OK);
		return;
	}

	/* set NewRecordingDirNamePrefix to contain the original dir name*/ 
	NewRecordingDirNamePrefix = RecordingDirName;

	/*if the prefix dir name (original recording dir name) is larger then 6 character,
	 then we will truncate the last characters (one or two) to leave place to the dyanmic suffix*/
	
	/* The case we need to cut two letters from the original dir name */
	if (strLen == 11)
	{
		strLen = NewRecordingDirNamePrefix.Delete(9, 2);
	}
	/* The case we need to cut one letters from the original dir name */
	if (strLen == 10)
	{
		strLen = NewRecordingDirNamePrefix.Delete(9, 1);
	}

	/* New recording dir name = original prefix + dyanmic suffix*/
	NewRecordingDirName.Format(("%s%d"), NewRecordingDirNamePrefix,newDirNameSuffix);
	
	/* Reset suffix to be 1 when reaches 99 otherwise increment by one*/
	if (newDirNameSuffix == 99)
	{
		newDirNameSuffix = 1;
	}
	else
	{
		newDirNameSuffix++;
	}
	
	/* offset for divide - there isn't any meaning for this offset */
	ltoc( 0, &msg_data[offset]);
	offset += 4;

	/* is divide from begin of file*/
	ltoc(origin, &msg_data[offset]);
	offset += 4;

	/* copy to msg_data buffer the base directory name*/
	memcpy(&msg_data[offset],RecordingDirName.GetBuffer(50),50);
    offset += 50;

	/* copy to msg_data buffer the new directory name to create*/
	memcpy(&msg_data[offset],NewRecordingDirName.GetBuffer(50),50);
	
	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 17, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
       /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
	
}
