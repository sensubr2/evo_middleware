// PlayTab.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "Xtvlite.h"
#include "PlayTab.h"
#include "HarmRegistry.h"
#include "KeepPaneInfo.h"
#include <windows.h>
#include <conio.h>
#include "harmutil.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define FROM_HDD	0
#define FROM_LIVE				1
#define LIVE_PLUS_RB			2
#undef MAX_FILE_NAME
//#define MAX_FILE_NAME		50 moved to xtvlite and renamed to TARGET_MAX_FILE_NAME
// #define RB_REC_XCON	100 should be in xtvlite.h now
#ifdef DSS_PLATFORM
#define RECORD_DEMUX			1
#else
#define RECORD_DEMUX			1
#endif
/////////////////////////////////////////////////////////////////////////////
// CPlayTab property page
IMPLEMENT_DYNCREATE(CPlayTab, CPropertyPage)

/*===========================================================================*/
CPlayTab::CPlayTab() : CPropertyPage(CPlayTab::IDD)
{
	//{{AFX_DATA_INIT(CPlayTab)
	m_edit_speed = 1000;
	m_radio_seek_mode = 0;
	m_radio_scrambled = 0;
	m_StaticInfo = _T("");
    m_radio_emm_enabled = 0;
	m_emm_xconnection = 0;
	m_radio_live = FROM_HDD;
	m_radio_live_tmp = 0;
	m_edit_position = 0;
	m_edit_elapse_btw_get_pos = 1000;
	m_btn_checkbox_flag = FALSE;
	m_fbf = FALSE;
	m_edit_returned_display_position = 0;
	m_automatic_getpos_flag = FALSE;
	m_sticky = FALSE;
	m_sticky_direction = 0;
	//}}AFX_DATA_INIT
}

/*===========================================================================*/
CPlayTab::~CPlayTab()
{
}

/*===========================================================================*/
void CPlayTab::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPlayTab)
	DDX_Control(pDX, IDC_BUTTON_PAUSE, m_btn_pause);
	DDX_Control(pDX, IDC_FILE_NAME_COMBO, m_FileNameCombo);
	DDX_Control(pDX, IDC_BTN_XCONSETTINGS, m_Btn_XConSettings);
	DDX_Control(pDX, IDC_BUTTON_STOP, m_btn_stop);
	DDX_Control(pDX, IDC_BTN_FORWARD, m_btn_forward);
	DDX_Control(pDX, IDC_BTN_BACKWARD, m_btn_backward);
	DDX_Control(pDX, IDC_BUTTON_PLAY, m_btn_play);
	DDX_Text(pDX, IDC_EDIT_SPEED, m_edit_speed);
	DDX_Radio(pDX, IDC_RADIO_SEEK, m_radio_seek_mode);
	DDX_Radio(pDX, IDC_RADIO_CLEAR, m_radio_scrambled);
	DDX_Radio(pDX, IDC_RADIO_EMM_DISABLED, m_radio_emm_enabled);
	DDX_Text(pDX, IDC_EDIT_EMM_XCONNECTION, m_emm_xconnection);
	DDX_Radio(pDX, IDC_RADIO_HDD, m_radio_live);
	DDX_Text(pDX, IDC_EDIT_POSITION, m_edit_position);
	DDX_Text(pDX, IDC_ELAPSE_BETWEEN_GET_POS, m_edit_elapse_btw_get_pos);
	DDV_MinMaxLong(pDX, m_edit_elapse_btw_get_pos, 100, 1000000000);
    DDX_Check(pDX, IDC_AUTO_GET_POSITION, m_btn_checkbox_flag);
	DDX_Control(pDX, IDC_COMBOXAD, m_DynaModeCombo);
	DDX_Check(pDX, IDC_CHECK_FBF, m_fbf);
	DDX_Control(pDX, IDC_AUTO_GET_POSITION, m_auto_get_position_chk_box_ctrl);
	DDX_Control(pDX, IDC_XCONNECTION, m_XConnection);
	DDX_Control(pDX, IDC_STREAMINFO_LIST, m_StreamInfoList);
	DDX_Text(pDX, IDC_EDIT_DISPLAY_POS, m_edit_returned_display_position);
	DDX_Check(pDX, IDC_CHECK_STICKY, m_sticky);
	//}}AFX_DATA_MAP
}

/*===========================================================================*/
BEGIN_MESSAGE_MAP(CPlayTab, CPropertyPage)
	//{{AFX_MSG_MAP(CPlayTab)
	ON_BN_CLICKED(IDC_BTN_BACKWARD, OnBtnBackward)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_BN_CLICKED(IDC_BTN_FORWARD, OnBtnForward)
	ON_BN_CLICKED(IDC_BTN_OPEN, OnBtnOpen)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	ON_BN_CLICKED(IDC_BTN_SEEK, OnBtnSeek)
	ON_BN_CLICKED(IDC_BUTTON_PLAY, OnButtonPlay)
	ON_BN_CLICKED(IDC_BUTTON_STOP, OnButtonStop)
	ON_BN_CLICKED(IDC_BUTTON_PAUSE, OnButtonPause)
	ON_BN_CLICKED(IDC_RADIO_CLEAR, OnRadioClear)
	ON_BN_CLICKED(IDC_RADIO_SCRAMBLED, OnRadioScrambled)
	ON_BN_CLICKED(IDC_RADIO_LIVE, OnRadioLive)
	ON_BN_CLICKED(IDC_RADIO_HDD, OnRadioHdd)
	ON_BN_CLICKED(IDC_RADIO_EMM_DISABLED, OnRadioEmmDisabled)
	ON_BN_CLICKED(IDC_RADIO_EMM_ENABLED, OnRadioEmmEnabled)
	ON_CBN_DROPDOWN(IDC_FILE_NAME_COMBO, OnDropdownFileNameCombo)
	ON_CBN_KILLFOCUS(IDC_FILE_NAME_COMBO, OnKillfocusFileNameCombo)
	ON_CBN_SETFOCUS(IDC_FILE_NAME_COMBO, OnSetfocusFileNameCombo)
	ON_CBN_EDITCHANGE(IDC_FILE_NAME_COMBO, OnEditchangeFileNameCombo)
	ON_BN_CLICKED(IDC_BTN_XCONSETTINGS, OnBtnXconsettings)
	ON_CBN_SELCHANGE(IDC_XCONNECTION, OnSelchangeXconnection)
	ON_CBN_SETFOCUS(IDC_XCONNECTION, OnSetfocusXconnection)
	ON_EN_CHANGE(IDC_EDIT_POSITION, OnChangeEditPosition)
	ON_BN_CLICKED(IDC_BUTTON_GET_POSITION, OnButtonGetPosition)
	ON_BN_CLICKED(IDC_AUTO_GET_POSITION, OnAutoGetPosition)
	ON_BN_CLICKED(IDC_RADIO_RB, OnRadioRb)
	ON_CBN_SELCHANGE(IDC_COMBOXAD, OnSelchangeComboxad)
	ON_BN_CLICKED(IDC_BUTTON_PAUSE, OnButtonPause)
	ON_BN_CLICKED(IDC_CHECK_FBF, OnFbf)
	ON_BN_CLICKED(IDC_CHECK_STICKY, OnSticky)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()



/////////////////////////////////////////////////////////////////////////////
// CPlayTab message handlers
/*===========================================================================*/
BOOL CPlayTab::OnInitDialog() 
{
//	int i;
	CString str;
	if (CPropertyPage::OnInitDialog() == FALSE)
		return FALSE;
	
	m_VideoPlayPid.SubclassDlgItem(IDC_RICHEDIT_ESPV,this);
	m_VideoPlayPid.SetEventMask(ENM_CHANGE);
	m_VideoEcmPid.SubclassDlgItem(IDC_RICHEDIT_ECMV,this);
	m_VideoEcmPid.SetEventMask(ENM_CHANGE);
	m_AudioPlayPid.SubclassDlgItem(IDC_RICHEDIT_ESPA,this);
	m_AudioPlayPid.SetEventMask(ENM_CHANGE);
	m_AudioEcmPid.SubclassDlgItem(IDC_RICHEDIT_ECMA,this);
	m_AudioEcmPid.SetEventMask(ENM_CHANGE);
	m_PcrPid.SubclassDlgItem(IDC_RICHEDIT_PCR,this);
	m_PcrPid.SetEventMask(ENM_CHANGE);
    m_EmmPid.SubclassDlgItem(IDC_RICHEDIT_EMM,this);
	m_EmmPid.SetEventMask(ENM_CHANGE);

	HICON hIcon;
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_PLAY);
	m_btn_play.SetIcon(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_BACKWARD);
	m_btn_backward.SetIcon(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_FORWARD);
	m_btn_forward.SetIcon(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_STOP);
	m_btn_stop.SetIcon(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_PAUSE);
	m_btn_pause.SetIcon(hIcon);

	GetDlgItem(IDC_EMM_FRAME)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_EMM_FRAME2)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_STATIC_EMM_PID)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_RICHEDIT_EMM)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_EDIT_EMM_XCONNECTION)->ShowWindow(SW_HIDE);

	// update control to fit DSS or DVB
	UpdatePlatform();

	/* Set the tuner/xconnection selection combo box */
	Initialize();

	/* Set the decoder selection combo box */
	/*for( i = 0; i < NUM_PLAY_DECODERS_SUPPORTED; i++)
	{
		str.Format("%d", i);
		m_DecoderToUse.InsertString(i, str );
	}
	m_DecoderToUse.SetCurSel(0);
	*/

	// Clear all members
	PlayInfClear();
	//UpdateData(FALSE);

	//m_radio_scrambled = 0;
	//OnRadioClear();

	//m_radio_live = FROM_HDD;
	//OnRadioHdd();
 
	//m_radio_emm_enabled = 0;
    //OnRadioEmmDisabled();

	//UpdateData(FALSE);
	
	// update control from database
	UpdateAllControls();
	
	return TRUE;
}

/*===========================================================================*/
void CPlayTab::OnBtnClear() 
{
	if(MessageBox("Clear, and loose the current data?","Unsaved Data!", MB_ICONQUESTION|MB_YESNO) == IDNO)
			return;

	TUNER_SETTINGS *ts = new TUNER_SETTINGS(GetXConnection());
	CKeepPaneInfo::SetXConSettings(GetXConnection(),ts);

	OnChangeXConnection();

/*
	// First let the user know he will loose current data 
	if(MessageBox("Clear, and loose the current data?","Unsaved Data!", MB_ICONQUESTION|MB_YESNO) == IDNO)
			return;


	// Clear the data 
	PlayInfClear();

	// BUG: do not clear info from Stream Settings window
//	UpdateStreamSettings(FALSE);

	// Clear Stream Settings
	ClearStreamSettings();
*/
	return;
}

/*===========================================================================*/
void CPlayTab::OnBtnOpen() 
{
	CString recDataFilePath;
	
	/* Set an open file dialog */
	CFileDialog OpenFileDialog(	
		TRUE,
		"*.rec",
		NULL,
		OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT|OFN_FILEMUSTEXIST|OFN_EXPLORER,
		"Playback Test Data Files (*.ply)|*.ply||",
		NULL 
	);

	if(OpenFileDialog.DoModal() == IDCANCEL)
		return;

	/* Open the dialog for getting the file path */
	recDataFilePath = OpenFileDialog.GetPathName();

	PlayInfFromFile(recDataFilePath.GetBuffer(100));
	UpdatePlatform();

	return;
}

/*===========================================================================*/
void CPlayTab::OnBtnSave() 
{
	CString recDataFilePath;
	
	/* Set an open file dialog */
	CFileDialog OpenFileDialog(
		FALSE,
		"*.ply",
		NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT|OFN_FILEMUSTEXIST|OFN_EXPLORER,
		"Playback Test Data Files (*.ply)|*.ply||",
		NULL 
	);
	
	if(OpenFileDialog.DoModal() == IDCANCEL)
		return;

	/* Open the dialog for getting the file path */
	recDataFilePath = OpenFileDialog.GetPathName();

	PlayInfToFile(recDataFilePath.GetBuffer(100));	

	return;
}

/*===========================================================================*/
void CPlayTab::OnBtnForward() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		offset = 0;

	if(!UpdateData(TRUE))
		return;

	if (m_edit_speed && m_edit_speed!=1)
	{
		m_fbf = FALSE;
		m_sticky = FALSE;
		//m_sticky_direction = 0;
		UpdateData(FALSE);
	}
	ltoc(m_edit_speed, &msg_data[offset]);
	offset += 4;
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;
	int res = SendMessageToIRD(5, MSG_LEN, 8, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
			theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
			return;
	}	
	if (m_sticky)
		m_sticky_direction = 1;
}

/*===========================================================================*/
void CPlayTab::OnBtnBackward() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		offset = 0;
	signed long backwardspeed = 0;

	if(!UpdateData(TRUE))
		return;

	if (m_edit_speed!=1)
	{
		m_fbf = FALSE;
		m_sticky = FALSE;
		UpdateData(FALSE);
	}

	backwardspeed = (m_edit_speed * (-1) );

	ltoc(backwardspeed, &msg_data[offset]);
	offset += 4;
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	int res = SendMessageToIRD(5, MSG_LEN, 8, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		return;
	}	
	if (m_sticky)
		m_sticky_direction = -1;
}

/*===========================================================================*/
void CPlayTab::OnBtnSeek() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		offset = 0;
	
	if(!UpdateData(TRUE))
		return;
	
	ltoc(m_edit_position, &msg_data[offset]);
	offset += 4;
	ltoc(m_radio_seek_mode, &msg_data[offset]);
	offset += 4;
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	int res = SendMessageToIRD(5, MSG_LEN, 7, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		return;
	}
}

/*===========================================================================*/
void CPlayTab::OnButtonPlay() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		offset = 0, res;
	
	XUSHORT numPids;
	XUSHORT pidType;
	XUSHORT	tmpPid;
	CString str;
	XULONG tuner, demux, decoder;
	XL_STREAM_CONFIG streamConfig;

	TUNER_SETTINGS* ts;

	if(!UpdateData(TRUE))
		return;
	if(!GetXConnection())
	    {
		    theApp.DoMessageBox("No-no-no.. Get a configuration first, wouldn't you\nClue: Open button up left", MB_ICONHAND | MB_OK, 0);
		    return;
	    }	
/* get the XL_STREAM_CONFIG structure for the given xconnection */
	// streamConfig = CKeepPaneInfo::GetXConSettings(GetXConnection())->GetStreamConfig();
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	// Get the tuner for the current xConn
	// tuner = GetTuner();
	tuner = ts->GetXConnInfo_Tuner();
	
	// Get the demux for the current xConn
	// demux = GetDemux();
	demux = ts->GetXConnInfo_Demux();

	// Get the Decoder for the current xConn
	//decoder  =  GetDecoder();
	decoder  = ts->GetXConnInfo_Decoder();

	
	ts->GetXConnInfo_StreamConfig(&streamConfig);
	

	/* xConnection */
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	/* isScrambled */
	ltoc(m_radio_scrambled, &msg_data[offset]);
	offset += 4;

	/* demux */
	ltoc(demux, &msg_data[offset]);
	offset += 4;

	/* decoder */
	ltoc(decoder, &msg_data[offset]);
	offset += 4;

	/* numPids */
	// Culculate sum of pids
	numPids = 0;
	if(tmpPid = m_VideoPlayPid.GetShort())
		numPids++;
	if(tmpPid = m_AudioPlayPid.GetShort())
		numPids++;
	
// PCR Pid, PCR don't exist in DSS.
	if((streamConfig.transport != XL_TRANSPORT_DSS)&&(tmpPid = m_PcrPid.GetShort()))
		numPids++;


	stoc((XUSHORT)numPids, &msg_data[offset]);
	offset += 2;

	/* Pid list */	
	/* Video */
	if(tmpPid = m_VideoPlayPid.GetShort())
	{
		stoc(tmpPid, &msg_data[offset]);
		offset += 2;
		stoc(pidType = XL_PID_TYPE_VIDEO, &msg_data[offset]);
		offset += 2;
		stoc(m_VideoEcmPid.GetShort(), &msg_data[offset]);
		offset += 2;
	}
	/* Audio */
	if(tmpPid = m_AudioPlayPid.GetShort())
	{
		stoc(tmpPid, &msg_data[offset]);
		offset += 2;
		stoc(pidType = XL_PID_TYPE_AUDIO, &msg_data[offset]);
		offset += 2;
		stoc(m_AudioEcmPid.GetShort(), &msg_data[offset]);
		offset += 2;
	}	
	/* PCR */
	if (streamConfig.transport != XL_TRANSPORT_DSS)
	{
		if(tmpPid = m_PcrPid.GetShort())
		{
			stoc(m_PcrPid.GetShort()/*tmpPid*/, &msg_data[offset]);
			offset += 2;
			stoc(pidType = XL_PID_TYPE_PCR, &msg_data[offset]);
			offset += 2;
			stoc(0, &msg_data[offset]);
			offset += 2;
		}
	}

	/* Stream Config */
	SetStreamData(msg_data+offset, (XL_STREAM_CONFIG*)&streamConfig, MSG_LEN-offset);
//	offset += 24;
//	offset += 28;	/* new version, with S/R */
	offset += STREAM_CONFIG_SIZE;	/* new version, with audio type */


	if(m_radio_live == FROM_HDD)
	{
		/* filename */
		memcpy(&msg_data[offset],GetFileName().GetBuffer(TARGET_MAX_FILE_NAME),TARGET_MAX_FILE_NAME);
		if (strncmp( (const char *)&msg_data[offset], "PLO:L", 5)!=0)
			m_radio_live_tmp = m_radio_live; // unstore
		offset += TARGET_MAX_FILE_NAME;
	}
	else
	{
		/* tuner */
		ltoc(tuner, &msg_data[offset]);
		offset += 4;
	}
	
	
	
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


	// Send the Message
	ltoc(m_edit_speed, &msg_data[offset]);
	offset += 4;
	ltoc(m_radio_seek_mode, &msg_data[offset]);
	offset += 4;
	ltoc(m_edit_position, &msg_data[offset]);
	offset += 4;
	res = SendMessageToIRD(5, MSG_LEN, (m_radio_live)?9:5, 0, msg_data, 1);

	if(!msg_data[0]|| res) 
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		//return;
	}	
  
    /* Start EMM reception */
    if((m_radio_emm_enabled == 1) && (m_radio_live)) /* enabled */
    {
        /* xConnection */
        offset = 0;
	    ltoc(m_emm_xconnection, &msg_data[offset]);
	    offset += 4;

        /* EMM pid */
		stoc(m_EmmPid.GetShort(), &msg_data[offset]);
		offset += 2;

   		res = SendMessageToIRD(5, MSG_LEN, 11, 0, msg_data, 1);
    	if(!msg_data[0] || res)
	    {
		    theApp.DoMessageBox("Start EMM Reception Failed!", MB_ICONHAND | MB_OK, 0);
		    return;
	    }	
    }
	if (m_radio_live==LIVE_PLUS_RB)
	{ //start rec
		offset = 0;		
		memset(&msg_data, 0, MSG_LEN); //safeplay
		ltoc(RB_REC_XCON, &msg_data[offset]);
		offset += 4;
		ltoc(m_radio_scrambled, &msg_data[offset]);
		offset += 4;
		/* isAppend */
		ltoc(0, &msg_data[offset]);
		offset += 4;
	
		/* tunerNumber */
		ltoc(tuner, &msg_data[offset]);
		offset += 4;

	/* demuxNumber */
		ltoc(RECORD_DEMUX, &msg_data[offset]);
		offset += 4;

	/* numPids */
	numPids = 0;
	// Calculate sum of pids
	if(tmpPid = m_VideoPlayPid.GetShort())
		numPids++;
	if(tmpPid = m_AudioPlayPid.GetShort())
		numPids++; // no multiple as in record?
/*	for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++)
	{
		if(tmpPid = m_VideoRecordPids[i].GetShort())
			numPids++;
	}
	for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)
	{
		if(tmpPid = m_AudioRecordPids[i].GetShort())
			numPids++;
	}
*/
	// PCR Pid, PCR don't exist in DSS.
	if((streamConfig.transport != XL_TRANSPORT_DSS)&&(tmpPid = m_PcrPid.GetShort()))
		numPids++;

	// Number of PID 
	stoc((XUSHORT)numPids, &msg_data[offset]);
	offset += 2;

	/* Pid list */
		/* Video */
	if(tmpPid = m_VideoPlayPid.GetShort())
	{
		stoc(tmpPid, &msg_data[offset]);
		offset += 2;
		stoc(pidType = XL_PID_TYPE_VIDEO, &msg_data[offset]);
		offset += 2;
		stoc(m_VideoEcmPid.GetShort(), &msg_data[offset]);
		offset += 2;
	}
	/* Audio */
	if(tmpPid = m_AudioPlayPid.GetShort())
	{
		stoc(tmpPid, &msg_data[offset]);
		offset += 2;
		stoc(pidType = XL_PID_TYPE_AUDIO, &msg_data[offset]);
		offset += 2;
		stoc(m_AudioEcmPid.GetShort(), &msg_data[offset]);
		offset += 2;
	}	
	/* PCR */
	if (streamConfig.transport != XL_TRANSPORT_DSS)
	{
		if(tmpPid = m_PcrPid.GetShort())
		{
			stoc(m_PcrPid.GetShort()/*tmpPid*/, &msg_data[offset]);
			offset += 2;
			stoc(pidType = XL_PID_TYPE_PCR, &msg_data[offset]);
			offset += 2;
			stoc(0, &msg_data[offset]);
			offset += 2;
		}
	}


	/*for(i = 0; i < NUM_VIDEO_PIDS_SUPPORTED; i++)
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
	}*/
	/* Audio */
	/*for(i = 0; i < NUM_AUDIO_PIDS_SUPPORTED; i++)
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
	}	*/
		/* Stream Config */
	SetStreamData(msg_data+offset, (XL_STREAM_CONFIG*)&streamConfig, MSG_LEN-offset);
	offset += 32;	/* new version, with audio type */
	/*memcpy(&msg_data[offset],GetFileName().GetBuffer(50),50);*/
	//if (!msg_data[offset])
	{ // we have no name in the tab, let's use hc
		memcpy(&msg_data[offset], "RB1\\STREAM.STR", 14);
		msg_data[offset+14] = 0;
	}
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


	// Demux injection data.
	//SetDemuxInjectData(&msg_data[offset], &demuxInjInfo, MSG_LEN-offset);
	//offset += sizeof(XL_DEMUX_INJECT_INFO);
	// Send the message
	int res = SendMessageToIRD(5, MSG_LEN, 3, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Start record failed!",MB_ICONHAND | MB_OK,0);
		//return;
	}

	}
	m_radio_live = m_radio_live_tmp; //restore
	UpdateData(FALSE);
}

/*===========================================================================*/
void CPlayTab::OnButtonStop() 
{
	XUCHAR	msg_data[MSG_LEN];
	int		offset = 0, res;
	
	if(!UpdateData(TRUE))
		return;

    /* Stop EMM reception */
    if((m_radio_emm_enabled == 1) && (m_radio_live)) /* enabled */
    {
        /* xConnection */
	    ltoc(m_emm_xconnection, &msg_data[offset]);
	    offset += 4;

   		res = SendMessageToIRD(5, MSG_LEN, 12, 0, msg_data, 1);
    	if(!msg_data[0] || res)
	    {
		    MessageBox("Stop EMM Reception Failed!",NULL,MB_ICONHAND | MB_OK);
		    return;
	    }	
    }

	if (m_radio_live == LIVE_PLUS_RB)
	{ // stop rec
		offset = 0; //set xCon
		ltoc(RB_REC_XCON, &msg_data[offset]);
		offset += 4;
		res = SendMessageToIRD(5, MSG_LEN, 4, 0, msg_data, 1);
		if(!msg_data[0] || res)
		{
			theApp.DoMessageBox("Stop record failed!",MB_ICONHAND | MB_OK,0);
			//return;
		}
	}
    offset = 0;
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	if(m_radio_live == FROM_HDD)
	{
		res = SendMessageToIRD(5, MSG_LEN, 6, 0, msg_data, 1);
	}
	else if (m_radio_live)
	{
		res = SendMessageToIRD(5, MSG_LEN, 10, 0, msg_data, 1);
	}
	
	if(!msg_data[0] || res)
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		//return;
	}

	m_fbf = FALSE;
	m_sticky = FALSE;
	m_sticky_direction = 0;
}

/*===========================================================================*/
void CPlayTab::PlayInfClear()
{
	//m_VideoPlayPid.SetTextFromLong(0);
	//m_VideoEcmPid.SetTextFromLong(0);
	//m_AudioPlayPid.SetTextFromLong(0);
	//m_AudioEcmPid.SetTextFromLong(0);
	//m_PcrPid.SetTextFromLong(0);
	//m_EmmPid.SetTextFromLong(0);

	m_VideoPlayPid.SetWindowText("0");
	m_VideoEcmPid.SetWindowText("0");
	m_AudioPlayPid.SetWindowText("0");
	m_AudioEcmPid.SetWindowText("0");
	m_PcrPid.SetWindowText("0");
	m_EmmPid.SetWindowText("0");

	m_emm_xconnection =0;
	m_FileNameCombo.SetWindowText("");
	m_edit_position = 0;
	m_edit_returned_display_position = 0;
	m_edit_speed = 1000;
	m_radio_scrambled = 0;
	m_radio_live = FROM_HDD;
    m_radio_emm_enabled = 0;
	
	
	// update all new data to window
	UpdateData(FALSE);

	OnRadioClear();
	OnRadioHdd();  
    OnRadioEmmDisabled();
}

/*===========================================================================*/
void CPlayTab::PlayInfToFile(char *path)
{
	CFile	file(path, CFile::modeCreate | CFile::modeWrite);
	CArchive ar(&file, CArchive::store);
	TUNER_SETTINGS *ts;

	CString str;

	// Get all Data from window
	UpdateData();

	// save all data to database
	SaveAllControls();

	// Get pointer to Tuner Setting Data to the current xConn
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	// Get pointer to Playback Tuner Setting 
/*	tsp = ts->GetPlayInfo();

	// update data from the window to Playback Setting structure
	tsp->audioEcmPid = m_AudioEcmPid.GetLong();
	tsp->videoEcmPid = m_VideoEcmPid.GetLong();
	tsp->audioPid = m_AudioPlayPid.GetLong();
	tsp->videoPid = m_VideoPlayPid.GetLong();
//	m_DecoderToUse.GetWindowText(str);
	strncpy(tsp->playbackFile, GetFileName(), MAX_FNAME_LEN);
//	tsp->decoder = atoi(str);
	tsp->speed = m_edit_speed;
	tsp->seekMode = m_radio_seek_mode;
	tsp->position = m_edit_position;
	tsp->PCR = m_PcrPid.GetLong();
	tsp->isLive = m_radio_live;
	ts->DATA.scrambleFlag = m_radio_scrambled;
	if (m_radio_live == FROM_HDD) 
	{
		ts->DATA.tunerId	= -1;
		strncpy(ts->DATA.fName,GetFileName(), MAX_FNAME_LEN);
	}
*/
	ts->Serialize(ar);
	
	return;
}

/*===========================================================================*/
void CPlayTab::PlayInfFromFile(char *path)
{
	//CString str;
	CFile	file(path,CFile::modeRead);
	CArchive ar(&file,CArchive::load);
	
	TUNER_SETTINGS *file_ts = new TUNER_SETTINGS;
	TUNER_SETTINGS *ts = NULL;

	
	//XL_STREAM_CONFIG *pFileStreamConfig = NULL;
	//const XL_STREAM_CONFIG *pStreamConfig = NULL;

	// Save old values to database
	SaveAllControls();

	// get info from file
	file_ts->Serialize(ar);

	CKeepPaneInfo::SetXConSettings(file_ts->GetXConnInfo_XConn(),file_ts);
	
/*
	// get the xConn from the file
	ts = CKeepPaneInfo::GetXConSettings(file_ts->DATA.xCon);


	// Copy play info from file into database
	ts->SetPlayInfo(file_ts->GetPlayInfo());
	
	// Copy Stream Config info from file into database
	ts->SetStreamConfig(file_ts->GetStreamConfig());

	// Copy pipe info from file into database
	ts->DATA.xCon			= file_ts->DATA.xCon;
	ts->DATA.decoder		= file_ts->DATA.decoder;
	ts->DATA.demux			= file_ts->DATA.demux;
	ts->DATA.scrambleFlag	= file_ts->DATA.scrambleFlag;
	ts->DATA.tunerId		= file_ts->DATA.tunerId;
*/	
	// ** activate the new loaded xConn settings  **
	// Set new xConn
//	m_XConnection.SetCurSel(file_ts->DATA.xCon);
	m_XConnection.SetCurSel(file_ts->GetXConnInfo_XConn());
	OnChangeXConnection();

	// delete file_ts;	

	/* old */
/*
	{	TUNER_SETTINGS *temp_ts = CKeepPaneInfo::GetXConSettings(file_ts->DATA.xCon);
		delete temp_ts;
		CKeepPaneInfo::SetXConSettings(ts->DATA.xCon,ts);
	}
	
	str.Format("%d",ts->DATA.xCon);
	m_XConnection.SetWindowText(str);
	
	tsp = ts->GetPlayInfo();

	str.Format("%02X",tsp->audioEcmPid);
	m_AudioEcmPid.SetWindowText(str);

	str.Format("%02X",tsp->videoEcmPid);
	m_VideoEcmPid.SetWindowText(str);

	str.Format("%02X",tsp->audioPid);
	m_AudioPlayPid.SetWindowText(str);

	str.Format("%02X",tsp->videoPid);
	m_VideoPlayPid.SetWindowText(str);


//	str.Format("%d",tsp->decoder);
//	m_DecoderToUse.SetCurSel(m_DecoderToUse.FindString(0,str));

	memcpy(tsp->playbackFile, GetFileName(), GetFileName().GetLength());
	
	m_edit_speed = tsp->speed;
	
	m_radio_seek_mode = tsp->seekMode;
	
	m_edit_position = tsp->position;
	
	str.Format("%02X",tsp->PCR);
	m_PcrPid.SetWindowText(str);
	
	m_radio_live = tsp->isLive;
	
	m_radio_scrambled = ts->DATA.scrambleFlag;
	
	if (!tsp->isLive)
	{
		ts->DATA.tunerId	= -1;
		m_FileNameCombo.SetWindowText(ts->DATA.fName);
	}
	
	UpdateData(FALSE);
	UpdatePlatform();

	if (tsp->isLive == FROM_LIVE)
	{
		OnRadioLive();
	}
	else
	{
		OnRadioHdd();
	}

	if (ts->DATA.scrambleFlag == TRUE)
	{
		OnRadioScrambled();
	}
	else
	{
		OnRadioClear();
	}

	UpdateData(FALSE);*/
	return;	
}

/*===========================================================================*/
void CPlayTab::OnRadioClear() 
{
	GetDlgItem(IDC_STAT_ECMS_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_RICHEDIT_ECMA)->EnableWindow(FALSE);
	GetDlgItem(IDC_RICHEDIT_ECMV)->EnableWindow(FALSE);
}

/*===========================================================================*/
void CPlayTab::OnRadioScrambled() 
{
	GetDlgItem(IDC_STAT_ECMS_GROUP)->EnableWindow();
	GetDlgItem(IDC_RICHEDIT_ECMA)->EnableWindow();
	GetDlgItem(IDC_RICHEDIT_ECMV)->EnableWindow();
}

/*===========================================================================*/
void CPlayTab::OnRadioHdd() 
{
	m_radio_live_tmp = m_radio_live; // store to use later if PLO played
	UpdateData();
	/* save the live settings */
//	m_radio_live = FROM_HDD;		
//	SaveAllControls();				// TODO: Delete
	//m_radio_live = FROM_HDD;		// TODO: Delete
	/* reset the screen */

	
	//** enable all necessary windows **
	// File name
	m_FileNameCombo.EnableWindow(TRUE);

	// Pause button
	m_btn_pause.EnableWindow(TRUE);
	
	// set Speed
	GetDlgItem(IDC_STATIC_SPEED_GROUP)->EnableWindow();
	GetDlgItem(IDC_BTN_BACKWARD)->EnableWindow();
	GetDlgItem(IDC_EDIT_SPEED)->EnableWindow();
	GetDlgItem(IDC_BTN_FORWARD)->EnableWindow();
	
	// Set Position
	GetDlgItem(IDC_STATIC_POSITION_GROUP)->EnableWindow();
	GetDlgItem(IDC_STATIC_SEEK_GROUP)->EnableWindow();
	GetDlgItem(IDC_RADIO_SEEK)->EnableWindow();
	GetDlgItem(IDC_RADIO_SEEK2)->EnableWindow();
	GetDlgItem(IDC_RADIO_SEEK3)->EnableWindow();
	GetDlgItem(IDC_STATIC_POSITION)->EnableWindow();
	GetDlgItem(IDC_EDIT_POSITION)->EnableWindow();
	GetDlgItem(IDC_BTN_SEEK)->EnableWindow();	
	GetDlgItem(IDC_CHECK_FBF)->EnableWindow();
	GetDlgItem(IDC_CHECK_STICKY)->EnableWindow();
	// ** disable all necessary windows **
	// Emm
	GetDlgItem(IDC_RADIO_EMM_ENABLED)->EnableWindow(FALSE);    
	GetDlgItem(IDC_RADIO_EMM_DISABLED)->EnableWindow(FALSE);    
	GetDlgItem(IDC_EDIT_EMM_XCONNECTION)->EnableWindow(FALSE);
	GetDlgItem(IDC_RICHEDIT_EMM)->EnableWindow(FALSE);
	GetDlgItem(IDC_STATIC_EMM_PID)->EnableWindow(FALSE);
	GetDlgItem(IDC_STATIC_EMM_XCON)->EnableWindow(FALSE);
	GetDlgItem(IDC_EMM_FRAME)->EnableWindow(FALSE);
	GetDlgItem(IDC_EMM_FRAME2)->EnableWindow(FALSE);
	
	//UpdateData(FALSE);
	//OnSelchangeXconnection();
}

/*===========================================================================*/
void CPlayTab::OnRadioLive() 
{

	UpdateData();
	/* save the playback settings */
//	m_radio_live = FROM_LIVE;
//	SaveAllControls();
	//m_radio_live = FROM_LIVE;
	/* reset the screen */
//	SaveAllControls();

	// ** disable all necessary windows **
	// File name
	m_FileNameCombo.EnableWindow(FALSE);
	
	// Pause button
	m_btn_pause.EnableWindow(FALSE);

	// Set Speed
	GetDlgItem(IDC_STATIC_SPEED_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_BACKWARD)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_SPEED)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_FORWARD)->EnableWindow(FALSE);

	// Set Position
	GetDlgItem(IDC_STATIC_POSITION_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_STATIC_SEEK_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_RADIO_SEEK)->EnableWindow(FALSE);
	GetDlgItem(IDC_RADIO_SEEK2)->EnableWindow(FALSE);
	GetDlgItem(IDC_RADIO_SEEK3)->EnableWindow(FALSE);
	GetDlgItem(IDC_STATIC_POSITION)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_POSITION)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_SEEK)->EnableWindow(FALSE);	
	GetDlgItem(IDC_CHECK_FBF)->EnableWindow(FALSE);
	GetDlgItem(IDC_CHECK_STICKY)->EnableWindow(FALSE);

	//** enable all necessary windows **
	// Emm
	GetDlgItem(IDC_RADIO_EMM_ENABLED)->EnableWindow();
	GetDlgItem(IDC_RADIO_EMM_DISABLED)->EnableWindow();
	GetDlgItem(IDC_EDIT_EMM_XCONNECTION)->EnableWindow();
	GetDlgItem(IDC_RICHEDIT_EMM)->EnableWindow();
	GetDlgItem(IDC_STATIC_EMM_PID)->EnableWindow();
	GetDlgItem(IDC_STATIC_EMM_XCON)->EnableWindow();
	GetDlgItem(IDC_EMM_FRAME)->EnableWindow();
	GetDlgItem(IDC_EMM_FRAME2)->EnableWindow();

	if (m_radio_emm_enabled == 0)
	{
		OnRadioEmmDisabled();
	}
	else
	{
		OnRadioEmmEnabled();
	}
	
	//UpdateData(FALSE);
	//OnSelchangeXconnection();
	m_radio_live_tmp = m_radio_live;
}

/*===========================================================================*/
void CPlayTab::OnRadioEmmDisabled() 
{
	//UpdateData();
	
	GetDlgItem(IDC_EMM_FRAME)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_EMM_FRAME2)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_STATIC_EMM_PID)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_STATIC_EMM_XCON)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_RICHEDIT_EMM)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_EDIT_EMM_XCONNECTION)->ShowWindow(SW_HIDE);
	//UpdateData(FALSE);
}

/*===========================================================================*/
void CPlayTab::OnRadioEmmEnabled() 
{
	//UpdateData();
	
	GetDlgItem(IDC_EMM_FRAME)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_EMM_FRAME2)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_STATIC_EMM_PID)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_RICHEDIT_EMM)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_STATIC_EMM_XCON)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_EDIT_EMM_XCONNECTION)->ShowWindow(SW_SHOW);
	//UpdateData(FALSE);
}

/*===========================================================================*/
void CPlayTab::OnDropdownFileNameCombo() 
{
	// TODO: Add your control notification handler code here
	CString *Values;
	int size = CHarmRegistry::GetValues(CHarmRegistry::HARM_KEY_PLAY_FILE_NAME, &Values);
	m_FileNameCombo.ResetContent();
	for (int i = 0; i < size; i++)
	{
		m_FileNameCombo.AddString(Values[i]);
	}
	delete [] Values;
}

/*===========================================================================*/
void CPlayTab::OnKillfocusFileNameCombo() 
{
	// TODO: Add your control notification handler code here
	CString str;
	UpdateData();
	m_FileNameCombo.GetWindowText(str);
	str.MakeUpper();
	m_FileNameCombo.SetWindowText(str);
	//UpdateData(FALSE);
	CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_PLAY_FILE_NAME,GetFileName());	
	//UpdatePlatform();
	//SaveAllControls();
}

/*===========================================================================*/
inline CString CPlayTab::GetFileName()
{
	CString str;
	m_FileNameCombo.GetWindowText(str);
	str.MakeUpper();
	return str;
}

/*===========================================================================*/
void CPlayTab::UpdatePlatform()
{
	UpdateData();

	//UpdateAllControls();

	switch(GetTransport())
	{
//	if (==XL_TRANSPORT_DSS)
//	{
	case XL_TRANSPORT_DSS:
//		GetDlgItem(IDC_DVB_GRUOP)->ShowWindow(SW_HIDE);
//		GetDlgItem(IDC_DSS_GRUOP)->ShowWindow(SW_SHOW);
		GetDlgItem(IDC_STAT_PIDS_GROUP)->SetWindowText("SCID's");
		GetDlgItem(IDC_STATIC_PCR_PID_GROUP)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_STATIC_PCR)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_RICHEDIT_PCR)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_STAT_ECMS_GROUP)->SetWindowText("CWP's");
		m_VideoPlayPid.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
		m_VideoEcmPid.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
		m_AudioEcmPid.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
		m_AudioPlayPid.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
		m_PcrPid.SetMinMaxVal(0, CExREditCtrl::DSS_MAX_VALUE);
        GetDlgItem(IDC_EMM_FRAME)->SetWindowText("CAPs");
        GetDlgItem(IDC_EMM_FRAME2)->SetWindowText("CAPs");
        GetDlgItem(IDC_STATIC_EMM_PID)->SetWindowText("SCID");
		break;
	case XL_TRANSPORT_ATSC:
	case XL_TRANSPORT_MPEG2:
	case XL_TRANSPORT_LAST:
	default:
//		GetDlgItem(IDC_DVB_GRUOP)->ShowWindow(SW_SHOW);
//		GetDlgItem(IDC_DSS_GRUOP)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_STAT_PIDS_GROUP)->SetWindowText("PID's");
		GetDlgItem(IDC_STATIC_PCR_PID_GROUP)->ShowWindow(SW_SHOW);
		GetDlgItem(IDC_STATIC_PCR)->ShowWindow(SW_SHOW);
		GetDlgItem(IDC_RICHEDIT_PCR)->ShowWindow(SW_SHOW);
		GetDlgItem(IDC_STAT_ECMS_GROUP)->SetWindowText("ECM's");
		m_VideoPlayPid.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
		m_VideoEcmPid.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
		m_AudioEcmPid.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
		m_AudioPlayPid.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
		m_PcrPid.SetMinMaxVal(0, CExREditCtrl::NON_DSS_MAX_VALUE);
        GetDlgItem(IDC_EMM_FRAME)->SetWindowText("EMMs");
        GetDlgItem(IDC_EMM_FRAME2)->SetWindowText("EMMs");
        GetDlgItem(IDC_STATIC_EMM_PID)->SetWindowText("PID");
		break;
	}
	//UpdateData(FALSE);
}

/*===========================================================================*/
/*
inline int CPlayTab::GetTuner()
{
	CString str;
	UpdateData();
	if (m_radio_live == 0)
	{
		m_FileNameCombo.GetWindowText(str);
		return -1;
	}
	else
	{
		m_TunerToUse.GetWindowText(str);
		return atoi(str);
	}
}
*/
/*===========================================================================*/
BOOL CPlayTab::OnSetActive() 
{
	// TODO: Add your specialized code here and/or call the base class
	UpdateStreamSettings(FALSE);
	return CPropertyPage::OnSetActive();
}

/*===========================================================================*/
// Update all Controls in window from the Tuner Setting structure (from database)
void CPlayTab::UpdateAllControls()
{
	//CButton *btn;
	CString str;
	char fileName[MAX_FNAME_LEN] = {0};
	TUNER_SETTINGS *ts;
	
	// get all data from the window into members
	//UpdateData();

	// get pointer to structure
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());
	
	// if not exist, reset all values
/*	if (!settings)
	{
		// * OMER * Never Reach here  
		m_VideoPlayPid.SetTextFromLong(0);
		m_VideoEcmPid.SetTextFromLong(0);
		m_AudioPlayPid.SetTextFromLong(0);
		m_AudioEcmPid.SetTextFromLong(0);
		m_PcrPid.SetTextFromLong(0);
		m_FileNameCombo.SetWindowText("");
		m_edit_position = 0;
		m_edit_speed = 0;
//		m_DecoderToUse.SetCurSel(0);
		m_radio_scrambled = 0;
		m_radio_live = FROM_HDD;

		// update window with the new values
		UpdateData(FALSE);
		OnRadioClear();
		OnRadioHdd();

		UpdateStreamSettings(FALSE);
		UpdateData(FALSE);
		return;
	}
*/

	// Set file name
	//m_FileNameCombo.SetWindowText(settings->GetPlayInfo()->playbackFile);
	ts->GetPlayInfo_FileName(fileName,MAX_FNAME_LEN);
	m_FileNameCombo.SetWindowText(fileName);
	
	// Set all Pids
	//str.Format("%x",settings->GetPlayInfo()->audioEcmPid);
	str.Format("%x",ts->GetPlayInfo_AudioECMPid());
	m_AudioEcmPid.SetWindowText(str);

	//str.Format("%x",settings->GetPlayInfo()->videoEcmPid);
	str.Format("%x",ts->GetPlayInfo_VideoECMPid());
	m_VideoEcmPid.SetWindowText(str);

	//str.Format("%x",settings->GetPlayInfo()->audioPid);
	str.Format("%x",ts->GetPlayInfo_AudioPid());
	m_AudioPlayPid.SetWindowText(str);

	//str.Format("%x",settings->GetPlayInfo()->videoPid);
	str.Format("%x",ts->GetPlayInfo_VideoPid());
	m_VideoPlayPid.SetWindowText(str);

	//str.Format("%x",settings->GetPlayInfo()->PCR);
	str.Format("%x",ts->GetPlayInfo_PCRPid());
	m_PcrPid.SetWindowText(str);
	
	// Set EMM and xCon (of Emm)
	//str.Format("%x",settings->GetPlayInfo()->EMMPid);
	str.Format("%x",ts->GetPlayInfo_EMMPid());	
	m_EmmPid.SetWindowText(str);
	
	//m_emm_xconnection = settings->GetPlayInfo()->EMMXcon;
	m_emm_xconnection = ts->GetPlayInfo_EMMXconn();
	
	// Get Emm radio button and disable/enable window
	//m_radio_emm_enabled = settings->GetPlayInfo()->EmmEnabled;
	m_radio_emm_enabled = ts->GetPlayInfo_IsEMMEnabled();


	// Seek Edit box
	//m_edit_position = settings->GetPlayInfo()->position;
	m_edit_position =  ts->GetPlayInfo_Position();
	
	// Speed Edit box
	//m_edit_speed = settings->GetPlayInfo()->speed;
	m_edit_speed = ts->GetPlayInfo_Speed(); 

	// set Seek Mode Radio button
	//m_radio_seek_mode = settings->GetPlayInfo()->seekMode;
	m_radio_seek_mode = ts->GetPlayInfo_SeekMode();
	
	// Live/HDD Radio button
	//m_radio_live = settings->GetPlayInfo()->isLive;
	m_radio_live = ts->GetPlayInfo_IsLive();
	
	// Scrambled/Clear Radio button
	//m_radio_scrambled = settings->DATA.scrambleFlag;
	m_radio_scrambled = ts->GetPlayInfo_IsScrambled();

	// Update window with new data
	UpdateData(FALSE);
	

	//* refresh all radio buttons *

	// Enable/Disable emm reception on live
	if (m_radio_emm_enabled)
		OnRadioEmmEnabled();
	else
		OnRadioEmmDisabled();

	// Live/HDD radio button
	if (m_radio_live == FROM_LIVE)
		OnRadioLive();
	else if (m_radio_live == FROM_HDD)
		OnRadioHdd();
	else
		OnRadioRb();
	
	// Scrambled/Clear Radio button
	if (m_radio_scrambled)
		OnRadioScrambled();
	else
		OnRadioClear();

	
	



}

/*===========================================================================*/
// save all window control to database (Tuner Structure)

void CPlayTab::SaveAllControls()
{

	CString str;
	TUNER_SETTINGS *ts;
	
	// collect all data from window
	UpdateData();

	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	// save the xcon
	ts->SetXConnInfo_XConn((unsigned int)GetXConnection());

	//ts->GetPlayInfo()->audioEcmPid = m_AudioEcmPid.GetLong();
	ts->SetPlayInfo_AudioECMPid(m_AudioEcmPid.GetLong());

	//ts->GetPlayInfo()->videoEcmPid = m_VideoEcmPid.GetLong();
	ts->SetPlayInfo_VideoECMPid(m_VideoEcmPid.GetLong());
	
	//ts->GetPlayInfo()->audioPid = m_AudioPlayPid.GetLong();
	ts->SetPlayInfo_AudioPid(m_AudioPlayPid.GetLong());
	
	//ts->GetPlayInfo()->videoPid = m_VideoPlayPid.GetLong();
	ts->SetPlayInfo_VideoPid(m_VideoPlayPid.GetLong());
	
	//ts->GetPlayInfo()->PCR = m_PcrPid.GetLong();
	ts->SetPlayInfo_PCRPid(m_PcrPid.GetLong());
	
	//ts->GetPlayInfo()->position = m_edit_position;
	ts->SetPlayInfo_Position(m_edit_position);
	
	//ts->GetPlayInfo()->seekMode = m_radio_seek_mode;
	ts->SetPlayInfo_SeekMode(m_radio_seek_mode);
	
	//ts->GetPlayInfo()->isLive = m_radio_live;
	ts->SetPlayInfo_IsLive(m_radio_live);
	
	//ts->DATA.scrambleFlag = m_radio_scrambled;
	ts->SetPlayInfo_IsScrambled(m_radio_scrambled);
	
	//ts->GetPlayInfo()->speed = m_edit_speed;
	ts->SetPlayInfo_Speed(m_edit_speed);
	
	//ts->GetPlayInfo()->EMMPid = m_EmmPid.GetLong(); 
	ts->SetPlayInfo_EMMPid(m_EmmPid.GetLong());

	//ts->GetPlayInfo()->EMMXcon = m_emm_xconnection;
	ts->SetPlayInfo_EMMXconn(m_emm_xconnection);

	//ts->GetPlayInfo()->EmmEnabled = m_radio_emm_enabled;
	ts->SetPlayInfo_IsEMMEnabled(m_radio_emm_enabled);

	m_FileNameCombo.GetWindowText(str);

	//memcpy(ts->GetPlayInfo()->playbackFile, str, MAX_FNAME_LEN);
	ts->SetPlayInfo_FileName(str,str.GetLength());

	//CKeepPaneInfo::SetXConSettings(GetXConnection(), ts);
}


/*===========================================================================*/
void CPlayTab::OnSetfocusFileNameCombo() 
{
	// TODO: Add your control notification handler code here
	//SaveAllControls();
}

/*===========================================================================*/
void CPlayTab::OnEditchangeFileNameCombo() 
{
	// TODO: Add your control notification handler code here
	//UpdatePlatform();
	//SaveAllControls();
}

/*===========================================================================*/
void CPlayTab::OnBtnXconsettings() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnButtonSettings();
	UpdateData(FALSE);
}

/*===========================================================================*/
/*void CPlayTab::OnEditchangeComboPlayTuner() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnChangeTuner();
	UpdateData(FALSE);
}*/

/*===========================================================================*/
/*void CPlayTab::OnKillfocusComboPlayTuner() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnKillFocusTuner();
	UpdateData(FALSE);
}*/

/*===========================================================================*/
/*void CPlayTab::OnSelchangeComboPlayTuner() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnChangeTuner();
	UpdateData(FALSE);
}*/

/*===========================================================================*/
/*void CPlayTab::OnSetfocusComboPlayTuner() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CGeneralTabStreamInfo::OnSetFocusTuner();
	UpdateData(FALSE);
}*/

/*===========================================================================*/
void CPlayTab::UpdateXconnData()
{
	UpdateData(FALSE);
}

/*===========================================================================*/
void CPlayTab::OnButtonPause()
{
	if(!UpdateData(TRUE))
		return;
	/* set pause speed to 0 */
	m_edit_speed = 0;

/* ILYA come here!

	1) stop live
	2) start playback of the file being recorded (on same xCon for usability) - with speed 0
	3) set position to 0 backward
	
and then, we gotta do the same for the rewind button	*/

	/* now behave as if the speed was set to 0 by the user */
	if (m_radio_live==LIVE_PLUS_RB)
	{
		m_radio_live = FROM_LIVE;
		UpdateData(FALSE);
		OnButtonStop();
	//
		m_radio_live = FROM_HDD;
		m_edit_position = 0;
		m_radio_seek_mode = 0;
		UpdateData(FALSE);
		OnRadioHdd();
		//m_FileNameCombo.SetWindowText("PLO:RB1.PLS");
		m_FileNameCombo.SetWindowText("RB1\\STREAM.STR");
		OnButtonPlay();
		m_edit_speed = 1000;
		UpdateData(FALSE);

	}
	else {
		m_edit_speed = 0;
		UpdateData(FALSE);
		OnBtnForward();
		}
}

void CPlayTab::OnSelchangeXconnection() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	OnChangeXConnection();
	UpdateData(FALSE);
}	
/*===========================================================================*/
void CPlayTab::OnSetfocusXconnection() 
{
	// TODO: Add your control notification handler code here
	//UpdateData();
	CGeneralTabStreamInfo::OnSetFocusXConnection();
}
/*===========================================================================*/
void CPlayTab::OnChangeEditPosition() 
{
	// TODO: If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CPropertyPage::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.
	
	// TODO: Add your control notification handler code here
	
}
/*===========================================================================*/
void CPlayTab::OnButtonGetPosition() 
{
	XUCHAR	msg_data[MSG_LEN];
	char    buff[20];
	int		offset = 0;
    long    retPosition;

	if(!UpdateData(TRUE))
		return;

    /* Get Xconnection*/
	ltoc(GetXConnection(), &msg_data[offset]);
	offset += 4;

	int res = SendMessageToIRD(5, MSG_LEN, 18 /*PLAYRECORD_GET_POSITION*/, 0, msg_data, 1);
	retPosition= ctol(&msg_data[0],4 /* long*/);
	
	if( (retPosition == 0xFFFFFFFF) || res)
	{
		theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
		return;
	}
	
	/* Get the return value from Target and set it to get position entry */
    m_edit_returned_display_position = retPosition;
	_itoa(m_edit_returned_display_position,buff,10);
	GetDlgItem(IDC_EDIT_DISPLAY_POS)->SetWindowText(buff);

}
/*===========================================================================*/
void CPlayTab::OnAutoGetPosition() 
{
    DWORD   dwThreadId, dwThrdParam = 1; 
    HANDLE  hThread; 

	/* Update tab data entries, and check the edit entry inputs inserted by the user*/
	if(!UpdateData(TRUE))
	{
		m_auto_get_position_chk_box_ctrl.SetCheck(false);
		return;
	}

	/* The check box is checked and we start the automatic get position thread*/
	if (m_btn_checkbox_flag == TRUE)
	{

		/*initialized flags, Disable entries and create the thread*/
		m_automatic_getpos_flag = true;
		DisableAutoGetPositionSection();

		/* Create the thread that will operate the auto getposition job*/
		hThread = CreateThread( 
			NULL,                        // no security attributes 
			0,                           // use default stack size  
			CPlayTab::ThreadGetPositionFunc,      // thread function 
			this,                        // argument to thread function 
			0,                           // use default creation flags 
			&dwThreadId);                // returns the thread identifier 

		// Check the return value for success. 
		if (hThread == NULL) 
		{
			MessageBox("Thread Execution failed!",NULL,MB_ICONHAND | MB_OK);
			return;
		}
		else 
		{
		  _getch();
		  CloseHandle( hThread );
		}
	}
	/* The check box is unchecked and we stop the get position task*/
	else
	{
		m_automatic_getpos_flag = false;
		EnableAutoGetPositionSection();
	}
}
/*===========================================================================*/
DWORD CPlayTab::ThreadGetPositionFunc( PVOID p ) 
{
	XUCHAR	  msg_data[MSG_LEN];
	char    buff[20];
	int		  offset = 0;
    CPlayTab  *pPlayTab = (CPlayTab *)p;
    long    retPosition;


    while(pPlayTab->m_automatic_getpos_flag)
	{
		/* at the begin of the loop the offset in msg_data buffer should always be 0 */
	    offset = 0;

	    /* Get xcon on it ask get position operation*/
   	    pPlayTab->ltoc((pPlayTab->GetXConnection()), &msg_data[offset]);
	
		/*sleep the time elapse according to user input*/
		Sleep(pPlayTab->m_edit_elapse_btw_get_pos);

		int res = SendMessageToIRD(5, MSG_LEN, 18 /*PLAYRECORD_GET_POSITION_AUTO*/, 0, msg_data, 1);

    	retPosition= ctol(&msg_data[0],4 /* long*/);

		if( (retPosition == 0xFFFFFFFF) || res)
		{
            /* if the request fails at the target side we inform the user and return to initial state*/
			pPlayTab->MessageBox("Execution failed at TARGET side!",NULL,MB_ICONHAND | MB_OK);
			pPlayTab->m_auto_get_position_chk_box_ctrl.SetCheck(false);
			pPlayTab->m_automatic_getpos_flag = false;
			pPlayTab->EnableAutoGetPositionSection();
			return 0;
		}
	
		/* Get the return value from Target and set it to get position entry */
		pPlayTab->m_edit_returned_display_position = retPosition;
		_itoa(pPlayTab->m_edit_returned_display_position,buff,10);
		pPlayTab->GetDlgItem(IDC_EDIT_DISPLAY_POS)->SetWindowText(buff);
	}

	return 0;
}

DWORD CPlayTab::ThreadFbFSticky( PVOID p ) 
{
	XUCHAR	  msg_data[MSG_LEN];
	char    buff[20];
	int		  offset = 0;
    CPlayTab  *pPlayTab = (CPlayTab *)p;
    long    retPosition;


    while(pPlayTab->m_fbf && pPlayTab->m_sticky && 
			pPlayTab->m_edit_speed==1 )
	{
		/* at the begin of the loop the offset in msg_data buffer should always be 0 */
	    offset = 0;
		pPlayTab->ltoc(pPlayTab->m_edit_speed * pPlayTab->m_sticky_direction, &msg_data[offset]);
		offset += 4;
		pPlayTab->ltoc(pPlayTab->GetXConnection(), &msg_data[offset]);
		offset += 4;
		if (pPlayTab->m_sticky_direction)
		{
			int res = SendMessageToIRD(5, MSG_LEN, 8, 0, msg_data, 1);
			if(!msg_data[0] || res)
			{
				pPlayTab->m_sticky = 0;
				pPlayTab->UpdateData(FALSE);
				pPlayTab->m_sticky_direction = 0;
				theApp.DoMessageBox("Execution failed!",MB_ICONHAND | MB_OK,0);
				return 0;
			}
		}
		else
			Sleep(500);

	}

	return 0;
}


void CPlayTab::OnRadioRb() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	//m_radio_live = LIVE_PLUS_RB;
	// ilya: get the filename before disabling window
	// default name for RN if not set?
	m_FileNameCombo.SetWindowText("RB1\\STREAM.STR");
	m_FileNameCombo.EnableWindow(FALSE);
	
	// Pause button
	m_btn_pause.EnableWindow(TRUE);

	// Set Speed
	GetDlgItem(IDC_STATIC_SPEED_GROUP)->EnableWindow(TRUE);
	GetDlgItem(IDC_BTN_BACKWARD)->EnableWindow(TRUE);
	GetDlgItem(IDC_EDIT_SPEED)->EnableWindow(TRUE);
	GetDlgItem(IDC_BTN_FORWARD)->EnableWindow(FALSE);

	// Set Position
	GetDlgItem(IDC_STATIC_POSITION_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_STATIC_SEEK_GROUP)->EnableWindow(FALSE);
	GetDlgItem(IDC_RADIO_SEEK)->EnableWindow(FALSE);
	GetDlgItem(IDC_RADIO_SEEK2)->EnableWindow(FALSE);
	GetDlgItem(IDC_RADIO_SEEK3)->EnableWindow(FALSE);
	GetDlgItem(IDC_STATIC_POSITION)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_POSITION)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_SEEK)->EnableWindow(FALSE);	


	//** enable all necessary windows **
	// Emm
	GetDlgItem(IDC_RADIO_EMM_ENABLED)->EnableWindow();
	GetDlgItem(IDC_RADIO_EMM_DISABLED)->EnableWindow();
	GetDlgItem(IDC_EDIT_EMM_XCONNECTION)->EnableWindow();
	GetDlgItem(IDC_RICHEDIT_EMM)->EnableWindow();
	GetDlgItem(IDC_STATIC_EMM_PID)->EnableWindow();
	GetDlgItem(IDC_STATIC_EMM_XCON)->EnableWindow();
	GetDlgItem(IDC_EMM_FRAME)->EnableWindow();
	GetDlgItem(IDC_EMM_FRAME2)->EnableWindow();

	if (m_radio_emm_enabled == 0)
	{
		OnRadioEmmDisabled();
	}
	else
	{
		OnRadioEmmEnabled();
	}
	/**/
	//UpdateData(FALSE);
	//OnSelchangeXconnection();
	m_radio_live_tmp = m_radio_live;
}
//#ifdef DSS_PLATFORM
void CPlayTab::OnSelchangeComboxad() 
{
	int sel = 0;
	// TODO: Add your control notification handler code here
	//UpdateData();
	sel = m_DynaModeCombo.GetCurSel();
	// todo - reorg this, this is ugly
#ifdef DSS_PLATFORM
	SetDebugLevel((XHARM_DBG_COMP)-1, sel + 1); //OnChangeXConnection();
#endif
	//UpdateData(FALSE);
		
}
//#endif

/*-------------------------------------------------------------*/
void CPlayTab::DisableAutoGetPositionSection()
{
	GetDlgItem(IDC_ELAPSE_BETWEEN_GET_POS)->EnableWindow(FALSE);
}
/*-------------------------------------------------------------*/

void CPlayTab::EnableAutoGetPositionSection()
{
	GetDlgItem(IDC_ELAPSE_BETWEEN_GET_POS)->EnableWindow(true);
}
/*-------------------------------------------------------------*/

XULONG CPlayTab::ctol(XUCHAR *arg, int length)
{
    XULONG ret_value = 0;
    XUCHAR i;

    for  ( i = 0; i < length; i++ )
		ret_value = (ret_value * 256) + (arg[i] & 0x000000ff);

    return ret_value;
}
/*-------------------------------------------------------------*/


void CPlayTab::OnFbf() 
{
	UpdateData(TRUE);
	if (!m_fbf||m_edit_speed)
	{
		m_fbf = FALSE;
		m_sticky = FALSE;
		UpdateData(FALSE);
	}
	m_edit_speed = 1;
	UpdateData(FALSE);
}

void CPlayTab::OnSticky() 
{
	// TODO: Add your control notification handler code here

    DWORD   dwThreadId, dwThrdParam = 1; 
    static HANDLE  hThread; 
	UpdateData(TRUE);
	if (!m_fbf)
	{
		m_sticky = FALSE;
		UpdateData(FALSE);
		return;
	}

	if (m_sticky)
	{
		/* Create the thread that will operate the auto getposition job*/
		hThread = CreateThread( 
			NULL,                        // no security attributes 
			0,                           // use default stack size  
			CPlayTab::ThreadFbFSticky,      // thread function 
			this,                        // argument to thread function 
			0,                           // use default creation flags 
			&dwThreadId);                // returns the thread identifier 

		// Check the return value for success. 
		if (hThread == NULL) 
		{
			MessageBox("Thread Execution failed!",NULL,MB_ICONHAND | MB_OK);
			return;
		}
		/*else 
		{
		  _getch();
		  CloseHandle( hThread );
		}*/
	}

	else
	{ 
		m_sticky_direction = 0; 
		CloseHandle( hThread );
	}
}
