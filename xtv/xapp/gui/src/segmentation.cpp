// Segmentation.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "segmentation.h"
//#include "notifications.h"
#include "tv_core.h"
#include "log.h"
#include <vector>

using namespace std;

//#ifdef _DEBUG
#define STUB_CONNECTION 5
#define STUB_TRIGGER 0x9958

#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
//#endif

/////////////////////////////////////////////////////////////////////////////
// Notifications function

#ifdef XAPP_PROJECT_DIRECTV__ //TODO: IF@NDS to change it back once someone want the segmention working

CSegmentation::SEGMENTS_MAP *mSegMap;
CNotifications *cNotDlg = NULL;
vector<CString> notes;

void FunctionCallCallback(XSEG_MSG_TYPE msg_type, 
							  XSEG_MSG_PAYLOAD *payload)
{
	CString sMsg, typ;
	unsigned msg = (unsigned)msg_type;
	switch(msg)
	{
	case 411:
		typ = "SetPosition";
		break;
	case 412:
		typ = "GetPosition";
		break;
	case 413:
		typ = "SetSpeed";
		break;
	case 414:
		typ = "GetSpeed";
		break;
	case 421:
		typ = "AddSegment";
		break;
	case 422:
		typ = "RemoveSegment";
		break;
	case 423:
		typ = "SetSegmentNotify";
		break;
	case 424:
		typ = "GetSegmentCount";
		break;
	case 425:
		typ = "GetNthSegment";
		break;
	case 426:
		typ = "GetSegmentInfo";
		break;
	case 431:
		typ = "ConvertPositionUnits";
		break;
	case 432:
		typ = "RegisterXconnectionCallback";
		break;
	case 433:
		typ = "RegisterContent";
		break;
	case 434:
		typ = "UnregisterContent";
		break;
	default:
		typ = "UNKNOWN";
	}
	sMsg.Format("Function XSEG_%s was called.",typ);
	notes.push_back(sMsg);
	XTESTAPP_LOG(sMsg,0);
}

void NotifyCallback(XSEG_MSG_TYPE msg_type, 
						  XSEG_MSG_PAYLOAD *payload)
{
	CString msg, typ;
	switch(msg_type)
	{
		case E_XSEG_NOTIFY_REACHED_BEGIN:
			typ = "E_XSEG_NOTIFY_REACHED_BEGIN";
			break;
		case E_XSEG_NOTIFY_REACHED_END:
			typ = "E_XSEG_NOTIFY_REACHED_END";
			break;
		case E_XSEG_NOTIFY_SPEED:
			typ = "E_XSEG_NOTIFY_SPEED";
			break;
		case E_XSEG_NOTIFY_OFFSET:
			typ = "E_XSEG_NOTIFY_OFFSET";
			break;
		case E_XSEG_NOTIFY_SEGMENT_ENTRY:
			typ = "E_XSEG_NOTIFY_SEGMENT_ENTRY";
			break;
		case E_XSEG_NOTIFY_SEGMENT_EXIT:
			typ = "E_XSEG_NOTIFY_SEGMENT_EXIT";
			break;
		default:
			typ = "UNKNOWN";
			break;
	}
	msg.Format("Handle %u was notified with ",payload->second.segment_handle);
	msg += typ;
	notes.push_back(msg);
	XTESTAPP_LOG(msg,0);
}


/////////////////////////////////////////////////////////////////////////////
// CSegmentation property page

IMPLEMENT_DYNCREATE(CSegmentation, CPropertyPage)


CSegmentation::CSegmentation() : CPropertyPage(CSegmentation::IDD)
{
   CSegmentation::CSegmentation(theApp.GetPlayBackConnection(0));
}


CSegmentation::CSegmentation(XCONNECTION con) : CPropertyPage(CSegmentation::IDD)
{
	//{{AFX_DATA_INIT(CSegmentation)
	m_Notify = FALSE;
	//}}AFX_DATA_INIT
	m_Con = con;
	m_Registered = FALSE;
	m_CallBack = (XSEG_CALLBACK)(NotifyCallback);
	m_Speed = 0L;
	cNotDlg = &m_NotifyDlg;
}

CSegmentation::~CSegmentation()
{
}

void CSegmentation::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSegmentation)
	DDX_Control(pDX, IDC_ENDIP, m_EndIP);
	DDX_Control(pDX, IDC_STARTIP, m_StartIP);
	DDX_Control(pDX, IDC_SEGMENTS_LIST, m_SegmentsList);
	DDX_Check(pDX, IDC_NOTIFYCHECK, m_Notify);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSegmentation, CPropertyPage)
	//{{AFX_MSG_MAP(CSegmentation)
	ON_BN_CLICKED(IDC_ADD, OnAdd)
	ON_BN_CLICKED(IDC_REMOVE, OnRemove)
	ON_NOTIFY(NM_DBLCLK, IDC_SEGMENTS_LIST, OnDblclkSegmentsList)
	ON_BN_CLICKED(IDC_PLAY, OnPlay)
	ON_BN_CLICKED(IDC_FF, OnFf)
	ON_BN_CLICKED(IDC_REWIND, OnRewind)
	ON_BN_CLICKED(IDC_STOP, OnStop)
	ON_BN_CLICKED(IDC_PAUSE, OnPause)
	ON_BN_CLICKED(IDC_NOTIFYCHECK, OnNotifycheck)
	ON_BN_CLICKED(IDC_CALLBACK, OnCallback)
	ON_BN_CLICKED(IDC_SHOWNOTIFICATIONS, OnShownotifications)
	ON_NOTIFY(IPN_FIELDCHANGED, IDC_ENDIP, OnFieldchangedEndip)
	ON_NOTIFY(IPN_FIELDCHANGED, IDC_STARTIP, OnFieldchangedStartip)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSegmentation message handlers

void CSegmentation::OnAdd() 
{
	// TODO: Add your control notification handler code here
	CString *str;
	m_ListIndex++;

	Register();
	if (!(mSegMap))
		return;
	
	if (!(CheckTime(m_StartTime)))
	{
		m_StartIP.SetWindowText("000.000.000.000");
		UpdateData();
		return;
	}
	if (!(CheckTime(m_EndTime)))
	{
		m_EndIP.SetWindowText("000.000.000.000");
		UpdateData();
		return;
	}

	CSegment *sgm = new CSegment(m_Content, &m_StartTime, &m_EndTime);//new CSegment(m_Con, &m_StartTime, &m_EndTime);
	if (sgm!=NULL)
	{
		sgm->SetNotifyMask((m_Notify==TRUE)?XTRUE:XFALSE);
		mSegMap->insert( SEGMENTS_MAP::value_type(sgm->GetHandle(),sgm));
	}
	str = createListString(sgm->GetHandle(),m_StartTime,m_EndTime, m_Notify);
	m_SegmentsList.InsertItem(m_ListIndex, *str, m_ListIndex);
	
	delete str;
}

void CSegmentation::OnOK() 
{
	// TODO: Add extra validation here
	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();
	/* start the playback if the notifications are OK */
	if (m_Registered == TRUE)
		OnPlay();
}

void CSegmentation::OnCancel() 
{
	// TODO: Add extra cleanup here	
	CPropertyPage::OnCancel();
}

void CSegmentation::OnRemove() 
{
	// TODO: Add your control notification handler code here
	XSEG_SEGMENT_HANDLE lHandle;

	UpdateData();

	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();

	int idx = m_SegmentsList.GetSelectionMark();
	if (idx < 0)
	{
		m_SegmentsList.SetSelectionMark(0);
		idx = 0;
		return;
	}
	parseListString(idx,lHandle, m_StartTime,m_EndTime, m_Notify);

	XTESTAPP_LOG("Removing segment. See debug for details.",0);
	//XTESTAPP_DBG(("Segment %d for handle %d is being deleted",idx,lHandle));

	m_SegmentsList.DeleteItem(m_SegmentsList.DeleteItem(idx));
	m_ListIndex--;

	m_StartTime.hours = 0;
	m_StartTime.minutes = 0;
	m_StartTime.seconds = 0;
	m_StartTime.frames = 0;

	m_EndTime.hours = 0;
	m_EndTime.minutes = 0;
	m_EndTime.seconds = 0;
	m_EndTime.frames = 0;

	m_StartIP.SetWindowText("000.000.000.000");
	m_EndIP.SetWindowText("000.000.000.000");
	
	UpdateData(FALSE);
}

void CSegmentation::OnDblclkSegmentsList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	XSEG_SEGMENT_HANDLE hndl;
	CSegment cSgmnt;
	CString stmp;

	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();

	UpdateData();
	int idx = m_SegmentsList.GetSelectionMark();
	if (idx <= 0)
	{
		m_SegmentsList.SetSelectionMark(0);
		idx = 0;
	}
	parseListString(idx, hndl, m_StartTime,m_EndTime, m_Notify);

	stmp.Format("%03hu.%03hu.%03hu.%03hu",
		m_StartTime.hours,
		m_StartTime.minutes,
		m_StartTime.seconds,
		m_StartTime.frames);		
	m_StartIP.SetWindowText(stmp);

	stmp.Format("%03hu.%03hu.%03hu.%03hu",
		m_EndTime.hours,
		m_EndTime.minutes,
		m_EndTime.seconds,
		m_EndTime.frames);		
	m_EndIP.SetWindowText(stmp);

	UpdateData(FALSE);

	*pResult = 0;
}

BOOL CSegmentation::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	CString str;
	m_ListIndex = 0;
	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();

	// TODO: Add extra initialization here
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CSegmentation::parseListString(int Item, XSEG_SEGMENT_HANDLE &hndl, TimeCode &start, TimeCode &end, BOOL &Notify)
{
	CString tmp, str = m_SegmentsList.GetItemText(Item,0);
	if (!(strlen(str)))
	{
		hndl = (XSEG_SEGMENT_HANDLE)NULL;
		start.hours = 0;
		start.minutes = 0;
		start.seconds = 0;
		start.frames = 0;

		end.hours = 0;
		end.minutes = 0;
		end.seconds = 0;
		end.frames = 0;

		Notify = FALSE;
		return;
	}

	hndl = (XSEG_SEGMENT_HANDLE)atol(str.Mid(1,5));

	tmp = str.Mid(strlen("# Start : ") + 5,strlen("00:00:00-00"));
	sscanf(tmp,"%02hu:%02hu:%02hu-%02hu",
		&start.hours,
		&start.minutes,
		&start.seconds,
		&start.frames);

	tmp = str.Mid(strlen("# Start : ") + 5 + strlen("00:00:00-00")+strlen(", End : "),11);
	sscanf(tmp,"%02hu:%02hu:%02hu-%02hu",
		&end.hours,
		&end.minutes,
		&end.seconds,
		&end.frames);

	if (str.Right(1) == "Y")
		Notify = TRUE;
	else
		Notify = FALSE;
}

CString *CSegmentation::createListString(const XSEG_SEGMENT_HANDLE &Item, const TimeCode &start, const TimeCode &end,const BOOL &Notify)
{
	CString *str = new CString();
	str->Format("#%05lu Start : %02hu:%02hu:%02hu-%02hu, End : %02hu:%02hu:%02hu-%02hu Notify : %c",
		(long)Item,
		start.hours,
		start.minutes,
		start.seconds,
		start.frames,
		end.hours,
		end.minutes,
		end.seconds,
		end.frames,
		(Notify==TRUE)?'Y':'N');
	return str;
}

void CSegmentation::ShowTimeFormatErrorBox()
{
	AfxMessageBox("The format is : \"HH.MM.SS.FF\".\n"
		"HH - 00-23\n"
		"MM,SS,FF - 00-59.");
}

BOOL CSegmentation::CheckTime(TimeCode &Time)
{

	UpdateData();
	if ((Time.hours > 23) ||
		(Time.minutes > 59) ||
		(Time.seconds > 59) ||
		(Time.seconds > 59))
	{
		ShowTimeFormatErrorBox();
		UpdateData(FALSE);
		return FALSE;
	}
	return TRUE;
}

void CSegmentation::OnPlay() 
{
	// TODO: Add your control notification handler code here
	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();
	if (m_Content)
	{
		if (XSEG_SetSpeed(/*m_Content*/m_Con,1000)==XSTATUS_OK)
			m_Speed = 1000;
	}
	XTESTAPP_LOG("Segment play",0);
//	XTESTAPP_DBG(("Segment set to speed %d",m_Speed));
}

void CSegmentation::OnRewind() 
{
	// TODO: Add your control notification handler code here
	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();
	if (m_Content)
	{
		XSTATUS stat = XSEG_GetSpeed(/*m_Content*/m_Con,&m_Speed);
		if (stat != XSTATUS_OK)
			m_Speed = 0L;
		if (m_Speed >= 0)
		{
			if (XSEG_SetSpeed(/*m_Content*/m_Con,-500)==XSTATUS_OK)
				m_Speed = -500;
		}
		else
		{
			if (XSEG_SetSpeed(/*m_Content*/m_Con,m_Speed-500)==XSTATUS_OK)
				m_Speed -= 500;
		}
	}
	XTESTAPP_LOG("Segment rewind",0);
//	XTESTAPP_DBG(("Segment set to speed %d",m_Speed));
}

void CSegmentation::OnFf() 
{
	// TODO: Add your control notification handler code here
	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();
	if (m_Content)
	{
		if (m_Speed <= 1000)
		{
			if (XSEG_SetSpeed(/*m_Content*/m_Con,1500)==XSTATUS_OK)
				m_Speed = 1500;
		}
		else
		{
			if (XSEG_SetSpeed(/*m_Content*/m_Con,m_Speed+500)==XSTATUS_OK)
				m_Speed += 500;
		}
	}	
	XTESTAPP_LOG("Segment fast forward",0);
//	XTESTAPP_DBG(("Segment set to speed %d",m_Speed));
}

void CSegmentation::OnStop() 
{
	// TODO: Add your control notification handler code here
	m_Registered = FALSE;
	OnPause();
	XSEG_UnregisterContent(m_Content);
	m_Con=NULL;
}

void CSegmentation::OnPause() 
{
	// TODO: Add your control notification handler code here
	/* set the notifications, if not set already */
	if (m_Registered != TRUE)
		Register();
	if (m_Content)
	{
		if (XSEG_SetSpeed(/*m_Content*/m_Con,0)==XSTATUS_OK)
			m_Speed = 0;
	}
	
	XTESTAPP_LOG("Segment pause",0);
//	XTESTAPP_DBG(("Segment set to speed %d",m_Speed));
}

void CSegmentation::OnNotifycheck() 
{
	// TODO: Add your control notification handler code here
	UpdateData();	
}

void CSegmentation::Register(XCONNECTION con)
{
	XTESTAPP_LOG("Starting segmentation registrating",0);
	if (m_Registered !=TRUE)
	{
		if ((con == XCONNECTION_INVALID)&&((con=theApp.GetPlayBackConnection(0))==XCONNECTION_INVALID))
		{
			XTESTAPP_LOG("No connection available.",0);
			XTESTAPP_LOG("Segmentation registration aborted",0);
			AfxMessageBox("No connection available!",MB_OK | MB_ICONEXCLAMATION ,0);
			return;
		}

		XTESTAPP_LOG("Connection set.",0);

		m_Con = con;
		m_CallBack = NotifyCallback;

		if (XSEG_RegisterXconnectionCallback(m_Con,m_CallBack) != XSTATUS_OK)
		{
			XTESTAPP_LOG("Callback couldn't be registered.",0);
			XTESTAPP_LOG("Segmentation registration aborted",0);
			AfxMessageBox("Couldn\'t register the callback function.");
			return;
		}

		XTESTAPP_LOG("Callback function set.",0);

		if (XSEG_RegisterContent(m_Con,NULL,0,&m_Content) != XSTATUS_OK)
		{
			XTESTAPP_LOG("Content couldn't be registered.",0);
			XTESTAPP_LOG("Segmentation registration aborted",0);
			AfxMessageBox("Couldn\'t register the content.");
			return;
		}
		XTESTAPP_LOG("Content set.",0);
		XTESTAPP_LOG("Registered.",0);

		m_Registered = TRUE;
	}
	if ((!mSegMap)&&(m_Registered))
		mSegMap = new SEGMENTS_MAP;
}


//////////////////////////////////////////////////////////////////////
// CSegment Class
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
/**********************************************************
***********************************************************/
CSegment::CSegment()
{

}
/**********************************************************
***********************************************************/
CSegment::CSegment(XSEG_CONTENT_HANDLE con, TimeCode *tStart, TimeCode *tEnd)
{
	m_Seg_Info.segment_start.units = E_XPOSITION_UNIT_TYPE_TIME_CODE;
	m_Seg_Info.segment_start.position.timeCode.hours = (UCHAR)tStart->hours;
	m_Seg_Info.segment_start.position.timeCode.minutes = (UCHAR)tStart->minutes;
	m_Seg_Info.segment_start.position.timeCode.seconds = (UCHAR)tStart->seconds;
	m_Seg_Info.segment_start.position.timeCode.frames = (UCHAR)tStart->frames;

	m_Seg_Info.segment_end.units = E_XPOSITION_UNIT_TYPE_TIME_CODE;
	m_Seg_Info.segment_end.position.timeCode.hours = (UCHAR)tEnd->hours;
	m_Seg_Info.segment_end.position.timeCode.minutes = (UCHAR)tEnd->minutes;
	m_Seg_Info.segment_end.position.timeCode.seconds = (UCHAR)tEnd->seconds;
	m_Seg_Info.segment_end.position.timeCode.frames = (UCHAR)tEnd->frames;

	m_Seg_Info.notify = (XBOOL)TRUE;

	m_Seg_Info.source = 0;

	m_Seg_Info.user_data = 0L;

	m_Con = con;

	if (XSEG_AddSegment(m_Con,&m_Seg_Info,&m_Handle)!=XSTATUS_OK)
	{
		XTESTAPP_LOG("Couldn't register a segment",0);
		AfxMessageBox("Couldn\'t register the segment.");
		delete this;
	}
	else
	{
		XTESTAPP_LOG("New segment is registered",0);
	}
}
/**********************************************************
***********************************************************/
CSegment::~CSegment()
{
	XSEG_RemoveSegment(m_Handle);
}
/**********************************************************
***********************************************************/
XSEG_STATUS CSegment::SetNotifyMask(XBOOL bNotify)
{
	return XSEG_SetSegmentNotify(m_Handle,bNotify);
}
/**********************************************************
***********************************************************/
const XSEG_SEGMENT_HANDLE CSegment::GetHandle()
{
	return m_Handle;
}
/**********************************************************
***********************************************************/
TimeCode *CSegment::Start(void)
{
	TimeCode *tc = new (TimeCode);
	Refresh();
	tc->frames = (unsigned short)m_Seg_Info.segment_start.position.timeCode.frames;
	tc->hours = (unsigned short)m_Seg_Info.segment_start.position.timeCode.hours;
	tc->minutes = (unsigned short)m_Seg_Info.segment_start.position.timeCode.minutes;
	tc->seconds = (unsigned short)m_Seg_Info.segment_start.position.timeCode.seconds;
	return tc;
}
/**********************************************************
***********************************************************/
TimeCode *CSegment::End(void)
{
	TimeCode *tc = new (TimeCode);
	Refresh();
	tc->frames = (unsigned short)m_Seg_Info.segment_end.position.timeCode.frames;
	tc->hours = (unsigned short)m_Seg_Info.segment_end.position.timeCode.hours;
	tc->minutes = (unsigned short)m_Seg_Info.segment_end.position.timeCode.minutes;
	tc->seconds = (unsigned short)m_Seg_Info.segment_end.position.timeCode.seconds;
	return tc;
}
/**********************************************************
***********************************************************/
BOOL CSegment::Notify(void)
{
	Refresh();
	return ((m_Seg_Info.notify==XTRUE)?TRUE:FALSE);
}
/**********************************************************
***********************************************************/
void CSegment::Refresh(void)
{
	XSEG_GetSegmentInfo(m_Handle,&m_Seg_Info);
}
/**********************************************************
***********************************************************/
/**********************************************************
***********************************************************/
void CSegmentation::OnCallback() 
{
	// TODO: Add your control notification handler code here
	static XSEG_MSG_TYPE tp;
	XPOSITION position;
	unsigned pos;

	switch (tp)
	{
		case E_XSEG_NOTIFY_REACHED_BEGIN:
			tp = E_XSEG_NOTIFY_REACHED_END;
			AfxMessageBox("Sent begin",MB_OK,0);
			XTESTAPP_LOG("Sent begin",0);
			pos = 1;
			break;
		case E_XSEG_NOTIFY_REACHED_END:
			tp = E_XSEG_NOTIFY_SPEED;
			AfxMessageBox("Sent end",MB_OK,0);
			XTESTAPP_LOG("Sent end",0);
			pos = 2;
			break;
		case E_XSEG_NOTIFY_SPEED:
			tp = E_XSEG_NOTIFY_OFFSET;
			AfxMessageBox("Sent speed",MB_OK,0);
			XTESTAPP_LOG("Sent speed",0);
			pos = 3;
			break;
		case E_XSEG_NOTIFY_OFFSET:
			tp = E_XSEG_NOTIFY_SEGMENT_ENTRY;
			AfxMessageBox("Sent offset",MB_OK,0);
			XTESTAPP_LOG("Sent offset",0);
			pos = 4;
			break;
		case E_XSEG_NOTIFY_SEGMENT_ENTRY:
			tp = E_XSEG_NOTIFY_SEGMENT_EXIT;
			AfxMessageBox("Sent entry",MB_OK,0);
			XTESTAPP_LOG("Sent entry",0);
			pos = 5;
			break;
		case E_XSEG_NOTIFY_SEGMENT_EXIT:
			tp = E_XSEG_NOTIFY_REACHED_BEGIN;
			AfxMessageBox("Sent exit",MB_OK,0);
			XTESTAPP_LOG("Sent exit",0);
			pos = 6;
			break;
		default:
			tp = E_XSEG_NOTIFY_REACHED_BEGIN;
			AfxMessageBox("Sent exit",MB_OK,0);
			XTESTAPP_LOG("Sent exit - default",0);
			pos = 6;
	}

	XSEG_ConvertPositionUnits(STUB_TRIGGER, &position, (XPOSITION_UNIT_TYPE)pos, &position);
	
}
/**********************************************************
***********************************************************/
void CSegmentation::OnShownotifications() 
{
	// TODO: Add your control notification handler code here
	CNotifications cNotDlg(this);
	cNotDlg.DoModal(&notes);
	notes.clear();
}
/**********************************************************
***********************************************************/
void CSegmentation::OnSave() 
{
	// TODO: Add your control notification handler code here
	CFileDialog	*flDlg;
	CFileException fEx;
	if (m_Saved!=TRUE)
	{
		CFile fl;
		CString fName;
		/*
			CFileDialog(BOOL bOpenFileDialog, // TRUE for FileOpen, FALSE for FileSaveAs
		LPCTSTR lpszDefExt = NULL,
		LPCTSTR lpszFileName = NULL,
		DWORD dwFlags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
		LPCTSTR lpszFilter = NULL,
		CWnd* pParentWnd = NULL);
*/
	flDlg = new CFileDialog(
			FALSE,
			"txt",
			"Notifications",
			OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
			"*.txt",
			this
			);
		fName = flDlg->GetFileName();
		fl.Open(fName, CFile::modeWrite | CFile::typeText | CFile::modeCreate, &fEx);
		if (fEx.m_lOsError==0)
		{
			int c = m_NotList.GetItemCount();
			CString str;
			for (int i=0;i < c; i++)
			{
				str = m_NotList.GetItemText(i,0) + "\n";
				fl.Write(str,strlen(str));
			}

		}
		fl.Close();
		delete flDlg;
	}
	m_Saved = TRUE;	
//	XTESTAPP_LOG("Notifications history saved");
}
/**********************************************************
***********************************************************/
void CSegmentation::AddNotification(CString str)
{
//	m_NotList.InsertItem(m_NotList.GetItemCount(),str);
	m_SegmentsList.InsertItem(0,str);
	m_Saved = FALSE;
	UpdateData(FALSE);
}
/**********************************************************
***********************************************************/
void CSegmentation::OnFieldchangedEndip(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	CString str;
	UpdateData();
	m_EndIP.GetWindowText(str);
	sscanf(str,"%hu.%hu.%hu.%hu",&m_EndTime.hours,&m_EndTime.minutes,&m_EndTime.seconds,&m_EndTime.frames);
	UpdateData(FALSE);
	*pResult = 0;
}
/**********************************************************
***********************************************************/
void CSegmentation::OnFieldchangedStartip(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	CString str;
	UpdateData();
	m_StartIP.GetWindowText(str);
	sscanf(str,"%hu.%hu.%hu.%hu",&m_StartTime.hours,&m_StartTime.minutes,&m_StartTime.seconds,&m_StartTime.frames);
	UpdateData(FALSE);
	*pResult = 0;
}
/**********************************************************
***********************************************************/

#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */
