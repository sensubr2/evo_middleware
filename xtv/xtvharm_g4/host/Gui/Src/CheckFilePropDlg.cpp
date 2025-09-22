// CheckFilePropDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "CheckFilePropDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define D_TIMER_UNITS_PER_SECOND		10000
#define D_JUST_TICKS					TRUE
#define D_MIN_TIME_BETWEEN_EVENT		43 //millisecs
#define D_MAX_TIME_BETWEEN_EVENT		92 //millisecs
/////////////////////////////////////////////////////////////////////////////
// CCheckFilePropDlg dialog


CCheckFilePropDlg::CCheckFilePropDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CCheckFilePropDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CCheckFilePropDlg)
	m_edit_pack_err = 0;
	m_cmb_bitrate_str = _T("");
	m_chk_just_ticks = FALSE;
	m_edit_max_time_between_events = 0;
	m_edit_min_time_between_events = 0;
	m_edit_timer_units_per_second = 0;
	//}}AFX_DATA_INIT
}


void CCheckFilePropDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CCheckFilePropDlg)
	DDX_Control(pDX, IDC_CMB_BITRATE, m_cmb_bitrate_ctrl);
	DDX_Text(pDX, IDC_EDIT_PACK_ERR, m_edit_pack_err);
	DDV_MinMaxInt(pDX, m_edit_pack_err, 0, 255);
	DDX_CBString(pDX, IDC_CMB_BITRATE, m_cmb_bitrate_str);
	DDX_Check(pDX, IDC_CHECK_JUST_TICKS, m_chk_just_ticks);
	DDX_Text(pDX, IDC_EDIT_MAX_TIME_BETWEEN_EVENTS, m_edit_max_time_between_events);
	DDX_Text(pDX, IDC_EDIT_MIN_TIME_BETWEEN_EVENTS, m_edit_min_time_between_events);
	DDX_Text(pDX, IDC_EDIT_TIMER_UNITS_PER_SEC, m_edit_timer_units_per_second);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CCheckFilePropDlg, CDialog)
	//{{AFX_MSG_MAP(CCheckFilePropDlg)
	ON_BN_CLICKED(ID_GET_FROM_IRD, OnGetFromIrd)
	ON_BN_CLICKED(ID_BTN_DEFAULT, OnBtnDefault)
	ON_BN_CLICKED(ID_GET_TIMER_FROM_IRD, OnGetTimerFromIrd)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CCheckFilePropDlg message handlers

BOOL CCheckFilePropDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here
/*	m_cmb_bitrate_str="0";
	CString str;
	m_cmb_bitrate_ctrl.ResetContent();
	for(double f=0.1;f<=11;f+=0.1)
	{
		str.Format("%.1f",f);
		m_cmb_bitrate_ctrl.AddString(str);
	}
	m_edit_pack_err=100;*/
	if(!GetPrivateProfileStruct("TICK_COMPARE","JUST_TICK",&g_justTicks,sizeof(g_justTicks),"Harmonizer.ini"))
		g_justTicks=D_JUST_TICKS;
	if(!GetPrivateProfileStruct("TICK_COMPARE","TIMER_UNITS_PER_SECOND",&g_timerUnitsPerSecond,sizeof(g_timerUnitsPerSecond),"Harmonizer.ini"))
		g_timerUnitsPerSecond=D_TIMER_UNITS_PER_SECOND;
	if(!GetPrivateProfileStruct("TICK_COMPARE","MIN_TIME_BETWEEN_EVENTS",&g_minTimeBetweenEvents,sizeof(g_minTimeBetweenEvents),"Harmonizer.ini"))
		g_minTimeBetweenEvents=D_MIN_TIME_BETWEEN_EVENT;
	if(!GetPrivateProfileStruct("TICK_COMPARE","MAX_TIME_BETWEEN_EVENTS",&g_maxTimeBetweenEvents,sizeof(g_maxTimeBetweenEvents),"Harmonizer.ini"))
		g_maxTimeBetweenEvents=D_MAX_TIME_BETWEEN_EVENT;
	
	m_chk_just_ticks = g_justTicks;
	m_edit_timer_units_per_second = (UINT)g_timerUnitsPerSecond;
	m_edit_min_time_between_events = g_minTimeBetweenEvents;
	m_edit_max_time_between_events = g_maxTimeBetweenEvents;
	UpdateData(FALSE);
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CCheckFilePropDlg::OnOK() 
{
	// TODO: Add extra validation here
	UpdateData();
	g_justTicks = m_chk_just_ticks;
	g_timerUnitsPerSecond = (unsigned long)m_edit_timer_units_per_second;
	g_minTimeBetweenEvents = m_edit_min_time_between_events;
	g_maxTimeBetweenEvents = m_edit_max_time_between_events;
	WritePrivateProfileStruct("TICK_COMPARE","JUST_TICK",&g_justTicks,sizeof(g_justTicks),"Harmonizer.ini");
	WritePrivateProfileStruct("TICK_COMPARE","TIMER_UNITS_PER_SECOND",&g_timerUnitsPerSecond,sizeof(g_timerUnitsPerSecond),"Harmonizer.ini");
	WritePrivateProfileStruct("TICK_COMPARE","MIN_TIME_BETWEEN_EVENTS",&g_minTimeBetweenEvents,sizeof(g_minTimeBetweenEvents),"Harmonizer.ini");
	WritePrivateProfileStruct("TICK_COMPARE","MAX_TIME_BETWEEN_EVENTS",&g_maxTimeBetweenEvents,sizeof(g_maxTimeBetweenEvents),"Harmonizer.ini");
	//gBitRate=atof(m_cmb_bitrate_str.GetBuffer(10));
	//g_edit_pack_err=m_edit_pack_err;

	CDialog::OnOK();
}

void CCheckFilePropDlg::OnGetFromIrd() 
{
	// TODO: Add your control notification handler code here
	unsigned char data[MSG_LEN];
	if(SendMessageToIRD( 1000, MSG_LEN-1, 10, 10, data, 1, 5000))
	{
		theApp.DoMessageBox("Can't get ticks per second from IRD, Possible causes:\n1. IRD is not connected.\n2. IRD harmonizer software doesn't support this feature.",MB_ICONHAND | MB_OK, 0);
		return;
	}
		
	g_ticksPerSecond = 0;
	for(int dw=0;dw<4;dw++)
		g_ticksPerSecond += data[dw]<<(3-dw)*8;
	//m_edit_ticks_per_second = g_ticksPerSecond;
	//UpdateData(FALSE);
	sprintf((char*)data,"IRD reports %d ticks per second.",g_ticksPerSecond);
	theApp.DoMessageBox((char*)data,MB_OK | MB_ICONINFORMATION, 0);
}

void CCheckFilePropDlg::OnBtnDefault() 
{
	// TODO: Add your control notification handler code here
	g_justTicks=D_JUST_TICKS;
	g_timerUnitsPerSecond=D_TIMER_UNITS_PER_SECOND;
	g_minTimeBetweenEvents = D_MIN_TIME_BETWEEN_EVENT;
	g_maxTimeBetweenEvents = D_MAX_TIME_BETWEEN_EVENT;
	m_chk_just_ticks = g_justTicks;
	m_edit_timer_units_per_second = (UINT)g_timerUnitsPerSecond;
	m_edit_min_time_between_events = g_minTimeBetweenEvents;
	m_edit_max_time_between_events = g_maxTimeBetweenEvents;
	
	UpdateData(FALSE);
}

void CCheckFilePropDlg::OnGetTimerFromIrd() 
{
	// TODO: Add your control notification handler code here
	unsigned char data[MSG_LEN];
	if(SendMessageToIRD( 2, MSG_LEN-1, 1000, 10, data, 1, 5000))
	{
		theApp.DoMessageBox("Can't get timer units per second from IRD, Possible causes:\n1. IRD is not connected.\n2. IRD harmonizer software doesn't support this feature.\n3. The IRD build is not RASP testing build.",MB_ICONHAND | MB_OK, 0);
		return;
	}
		
	g_timerUnitsPerSecond = 0;
	for(int dw=0;dw<4;dw++)
		g_timerUnitsPerSecond += data[dw]<<(3-dw)*8;
	m_edit_timer_units_per_second = g_timerUnitsPerSecond;
	UpdateData(FALSE);
	sprintf((char*)data,"IRD reports %d timer units per second.",g_timerUnitsPerSecond);
	theApp.DoMessageBox((char*)data,MB_OK | MB_ICONINFORMATION, 0);
}
