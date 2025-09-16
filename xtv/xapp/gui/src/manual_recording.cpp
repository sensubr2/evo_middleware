// ManualRecording.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "manual_recording.h"
#include "testappl_dlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CManualRecording dialog


CManualRecording::CManualRecording(CWnd* pParent /*=NULL*/)
	: CDialog(CManualRecording::IDD, pParent)
{
	//{{AFX_DATA_INIT(CManualRecording)
	m_Duration = 0;
	m_StartTime = 0;
	//}}AFX_DATA_INIT
}


void CManualRecording::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CManualRecording)
	DDX_Control(pDX, IDC_STRATEGY, m_StrategyCombo);
	DDX_Control(pDX, IDC_FREQUENCY, m_FreqCombo);
	DDX_Text(pDX, IDC_DURATION, m_Duration);
	DDX_Text(pDX, IDC_STARTTIMEEDIT, m_StartTime);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CManualRecording, CDialog)
	//{{AFX_MSG_MAP(CManualRecording)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CManualRecording message handlers


/*------------------------------------------------------------------------------*/
BOOL CManualRecording::OnInitDialog()
{
	CDialog::OnInitDialog () ;

	XSTATUS status;
	MWARE_TIME			current_time ;
	
	status = MWARE_GetCurrentTime ( &current_time ) ;
	m_StartTime = current_time.time ;
	//Change the defualt duration of Manual Recording to be 10 Minutes!!
	m_Duration  = 10 ;

	/* Fill the strategy combo */
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_NONE");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_RECORD");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_SOFTWARE_DOWNLOAD");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_BACKGROUND_REC");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_RESERVED_1");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_RESERVED_2");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_RESERVED_3");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_FOREGROUND_REC");		
	m_StrategyCombo.AddString("F_XBOOKING_STRATEGY_REMIND");		

	/* Fill the frequency combo */
	m_FreqCombo.AddString("E_XRECORD_MAN_FREQUENCY_ONCE");
	m_FreqCombo.AddString("E_XRECORD_MAN_FREQUENCY_DAILY");
	m_FreqCombo.AddString("E_XRECORD_MAN_FREQUENCY_WEEKLY");
	m_FreqCombo.AddString("E_XRECORD_MAN_FREQUENCY_MON_FRI");

	m_StrategyCombo.SetCurSel (1) ;
	m_FreqCombo.SetCurSel (0) ;

	UpdateData ( FALSE ) ;

	return TRUE ;
}


/*------------------------------------------------------------------------------*/
void CManualRecording::OnOK() 
{
	XSTATUS					status ;
	XPROGHANDLE				prog_handle ;
	XTIME					time ;
	MWARE_SERVICE_REF		srv_ref ;
	MW_EVENT_REF			event_ref ;
	F_XBOOKING_STRATEGY		strategy ;
	E_XRECORD_MAN_FREQUENCY frequency ;
	bool					do_finish ;
	#ifdef XTVSER_CONFIG_PROJECT_MOR
	MANUAL_RECORD_BOOKING manual_option;//snigdha
	MWARE_TIME mw_time;
	struct tm	ansi_tm ;
	ULONG ansi_time;
	#endif
	UpdateData();

	/* Get the strategy from the GUI */
	switch(m_StrategyCombo.GetCurSel())
	{
	case 0:
		strategy = F_XBOOKING_STRATEGY_NONE;		
		break;
	case 1:
		strategy = F_XBOOKING_STRATEGY_RECORD ;		
		break;
	case 2:
		strategy = F_XBOOKING_STRATEGY_SOFTWARE_DOWNLOAD;		
		break;
	case 3:
		strategy = F_XBOOKING_STRATEGY_BACKGROUND_REC;		
		break;
	case 4:
		strategy = F_XBOOKING_STRATEGY_RESERVED_1;		
		break;
	case 5:
		strategy = F_XBOOKING_STRATEGY_RESERVED_2;		
		break;
	case 6:
		strategy = F_XBOOKING_STRATEGY_RESERVED_3;		
		break;
	case 7:
		strategy = F_XBOOKING_STRATEGY_FOREGROUND_REC;		
		break;
	case 8:
		strategy = F_XBOOKING_STRATEGY_REMIND;		
		break;
	}
	
	/* Get the frequency from the GUI */
	switch(m_FreqCombo.GetCurSel())
	{	
	case 0:
		frequency = E_XRECORD_MAN_FREQUENCY_ONCE; 
		break;	
	case 1:
		frequency = E_XRECORD_MAN_FREQUENCY_DAILY; 
		break;		
	case 2:
		frequency = E_XRECORD_MAN_FREQUENCY_WEEKLY; 
		break;	
	case 3:
		frequency = E_XRECORD_MAN_FREQUENCY_MON_FRI; 
		break;	
	default:
		frequency = E_XRECORD_MAN_FREQUENCY_ONCE; 
	}

	time.milli = 0;
	time.time  = m_StartTime;
	theApp.GetSchedPage()->getServiceInfoFromList ( &srv_ref ) ;
	#ifdef XTVSER_CONFIG_PROJECT_MOR//Snigdhad:For MR on MOR
	manual_option.manual_record_start_time=m_StartTime;
	manual_option.manual_record_frequency   =frequency;
	manual_option.manual_record_duration  =	m_Duration *60*1000;
	ansi_time=(ULONG)m_StartTime;
	status=MWARE_ConvertAnsiTimetoNDStime(ansi_time, &ansi_tm);	
	if (frequency==E_XRECORD_MAN_FREQUENCY_ONCE)
	{	
		status = XAPP_CTLG_BookManual ( srv_ref.channel_key, time, strategy, frequency, m_Duration *60*1000, &prog_handle ) ;
    	/* check conflicts */
		do_finish = theApp.GetCatalogPage()->CheckConflicts ( prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING ) ;   
		status = XAPP_CTLG_FinishProcess ( prog_handle, (XBOOL) do_finish ) ;
	}
	else
		status =XAPP_CTLG_BookManuaL_Recurrence(srv_ref,&manual_option);
	#else
	status = XAPP_CTLG_BookManual ( srv_ref.channel_key, time, strategy, frequency, m_Duration *60*1000, &prog_handle ) ;
	/* check conflicts */
	do_finish = theApp.GetCatalogPage()->CheckConflicts ( prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING ) ;
	status = XAPP_CTLG_FinishProcess ( prog_handle, (XBOOL) do_finish ) ;
	#endif
	CDialog::OnOK();
}

/*------------------------------------------------------------------------------*/
void CManualRecording::OnCancel() 
{
	CDialog::OnCancel();
}
