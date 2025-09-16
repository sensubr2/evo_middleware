// EvenData.cpp: implementation of the CEvenData class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "testappl.h"
#include "event_data.h"

extern "C" {}

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
/**********************************************************
***********************************************************/
static char *EventStatus[] = 
{ 
   "Error     ",
   "Error     ",
   "Record    ",
   "Error     ",
   "Recording ",
   "Recording ",
   "Failed Rec",
   "Recorded ",
   "Part Rec  " ,
   "Reminder  " ,
   "Reminded  " ,
   "Reminder Show  ",
   "Live  " ,
   "Error     "
};
/**********************************************************
***********************************************************/
CEventData::CEventData()
{
	m_FuncIndex = 0;
	m_EventStartDay = 0; 
    m_EventStartTime = 0;
    m_EventDuration = 0;
    m_EventId = 0xffff;
    strcpy_s(m_EventName,sizeof (m_EventName),"");
    m_ProgId = 0;
	m_Time.milli = 0 ;
	m_Time.time = 0;

}

/**********************************************************
***********************************************************/
CEventData::~CEventData()
{

}

/**********************************************************
***********************************************************/
XSTATUS CEventData::UpdateFromCatalog ( XCATHANDLE cat_handle, XPROGHANDLE prog_handle )
{
	XSTATUS		status ;
	XDATA       data_val ; 
	XBOOL       bool_val ;
	XUCHAR      string_val ;
	XULONG      number_val ; 

	/* Get the name of the event */
	status = XAPP_CTLG_GetProperty ( prog_handle , 
									 E_XCATALOG_PROP_EVENT_NAME , 									 
									 &data_val , 
									 &bool_val, 
									 (XUCHAR*) m_EventName,
									 &number_val ) ; 
	
	/* Get the program id */
	status = XAPP_CTLG_GetProperty ( prog_handle , 
									 E_XCATALOG_PROP_PROGRAM_ID , 									 
									 &data_val , 
									 &bool_val, 
									 &string_val,
									 &m_ProgId ) ; 


	/* Get the start time */
	status = XAPP_CTLG_GetProperty ( prog_handle , 
									 E_XCATALOG_PROP_START_TIME , 									 
									 &data_val , 
									 &bool_val, 
									 &string_val,
									 &m_Time.time ) ; 

	/* 0x0A is returned for events scheduled by the XPUSH */
   	if (status == 0x0A)
	{		
		status = XSTATUS_OK;
		m_Time.time = 0;
	}

	/* Get the event status */
	status = XAPP_CTLG_GetProperty ( prog_handle , 
									 E_XCATALOG_PROP_EVENT_STATUS , 									 
									 &data_val , 
									 &bool_val, 
									 &string_val,
									 &m_FuncIndex ) ; 

	if (status == 0x0A)
	{	 
		status = XSTATUS_OK;
		m_Time.time = 0;
	}

	/* Get the event duration */
	status = XAPP_CTLG_GetProperty ( prog_handle , 
									 E_XCATALOG_PROP_DURATION , 									 
									 &data_val , 
									 &bool_val, 
									 &string_val,
									 &m_EventDuration ) ; 

	m_EventDuration = m_EventDuration / MILI_PER_SEC; /* in catalog the duration is in milliseconds */

	return status ; 
}         

/**********************************************************
***********************************************************/
void CEventData::GetStatus(CString &str)
{
	if (m_FuncIndex > 13)
		str = "";
	else
	str = EventStatus[m_FuncIndex];
}
/**********************************************************
***********************************************************/
XUSHORT CEventData::GetStartDay()
{
	return m_EventStartDay; 
}
/**********************************************************
***********************************************************/
XULONG CEventData::GetStartTime()
{
	return m_EventStartTime; 
}
/**********************************************************
***********************************************************/
XULONG CEventData::GetDuration()
{
	return m_EventDuration;
}
/**********************************************************
***********************************************************/
XUSHORT CEventData::GetEventId()
{
   return m_EventId;
}
/**********************************************************
***********************************************************/
void CEventData::GetTime(MWARE_TIME &event_time)
{
	m_Time.time = event_time.time ;
    m_Time.milli = event_time.milli;
}
/**********************************************************
***********************************************************/
void CEventData::GetName(CString &str)
{
	str = m_EventName;
}
/**********************************************************
***********************************************************/
XPROGRAM_ID CEventData::GetProgramId()
{
	return m_ProgId;
}
/**********************************************************
***********************************************************/
void CEventData::SetStartDay(XUSHORT StartDay)
{
   m_EventStartDay = StartDay;
}
/**********************************************************
***********************************************************/
void CEventData::SetStartTime(XULONG StartTime)
{
   m_EventStartTime = StartTime;
}
/**********************************************************
***********************************************************/
void CEventData::SetDuration(XULONG Duration)
{
	m_EventDuration = Duration;
}
/**********************************************************
***********************************************************/
void CEventData::SetEventId(XUSHORT EventId)
{
	m_EventId = EventId ;
}
/**********************************************************
***********************************************************/
void CEventData::SetName(CString &str)
{
	strcpy_s(m_EventName,sizeof ( m_EventName),str.GetBuffer(0));
}
/**********************************************************
***********************************************************/
void CEventData::SetStatus(XULONG funcIndex)
{
   m_FuncIndex = funcIndex;
}
/**********************************************************
***********************************************************/
void CEventData::SetEventTimeToString(CString &str)
{
    
    XSTATUS status = XSTATUS_OK;
	char time_str[MAX_TIME_STRING_LENGTH];
    struct tm ansi_time;


    status = MWARE_ConvertMwTimeToAnsiTimeLocal(&m_Time,&ansi_time);
    if(XSTATUS_OK == status)
    {
       strftime((char *)time_str, MAX_TIME_STRING_LENGTH, "%d-%m-%y %H:%M:%S", &ansi_time);
    }

	/* if the time is 0 then it is most certanly not available */
	if (m_Time.time)
		str.Format("%s",time_str);
	else
		str.Format("N/A");
}

/*---------------------------------------------------------------------------*/
XSTATUS CEventData::DisplayEventOnListCtrl(CEventData &EventData,CListCtrl *EventListCtrl,XUSHORT index)
/*!<
  \Description: Displays information in the GUI 
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
    XSTATUS status = XSTATUS_OK ;
    CString str_temp; 
	static int i;
	CString str; 

	str.Format("0x%04x", EventData.GetProgramId());
	EventListCtrl->InsertItem(index, str, index);

	/* Event name */
	EventData.GetName(str_temp);
	str.Format("%s",str_temp);
	EventListCtrl->SetItemText(index, 1, str);

	EventData.SetEventTimeToString(str);
	EventListCtrl->SetItemText(index, 2, str);

	/* Duration */
	str.Format("%d min", EventData.GetDuration()/SEC_PER_MIN);
	EventListCtrl->SetItemText(index, 3, str);

	/* Status */
	EventData.GetStatus(str_temp);
	str.Format("%s",str_temp);
	EventListCtrl->SetItemText(index, 4, str);
    return status;
}

/**********************************************************
***********************************************************/
XSTATUS CEventData::UpdateLiveEvent(XCATHANDLE cat_handle,XPROGHANDLE prog_handle)
{
   XSTATUS status;
   CString logStr;
  
   status = XAPP_CTLG_GetPropString ( prog_handle, E_XCATALOG_PROP_EVENT_NAME, (XUCHAR*)m_EventName ) ;
   
   status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &m_ProgId ) ;
         
   status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_START_TIME, &m_Time.time ) ;
      
   /* 0x0A is returned for events scheduled by the XPUSH */
   if (status == 0x0A)
   {
	   status = XSTATUS_OK;
	   m_Time.time = 0;
   }
   status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_EVENT_STATUS, &m_FuncIndex ) ;
     
   if (status == 0x0A)
   {
	   status = XSTATUS_OK;
	   m_Time.time = 0;
   }
   
   status = XAPP_CTLG_GetPropNumber ( prog_handle, E_XCATALOG_PROP_DURATION, &m_EventDuration ) ;
   
   /* display duration in seconds (convert form milli) */
   m_EventDuration = m_EventDuration / MILI_PER_SEC ; 
   
   return status ;
}         
