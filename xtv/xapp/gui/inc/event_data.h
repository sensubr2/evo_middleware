// EvenData.h: interface for the CEvenData class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_EVENTDATA_H__43495067_310D_4C7A_A22C_CD841B5CAEFF__INCLUDED_)
#define AFX_EVENTDATA_H__43495067_310D_4C7A_A22C_CD841B5CAEFF__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_NAME_SIZE  90 // should be replaced with the tv_core define
#define DURATION_UNAVAILABLE -1

extern "C" {}

#define CATALOG_MENU_ENTRIES	(999)
#define SINGLE_DECODER	0	/* Claymore only have one decoder */
#define MAX_TIME_STRING_LENGTH 30

//JU@NDS for XTV6 : in XTV 6 MILI_PER_SEC is defined in nds\include\xtvtypes.h
#ifndef XAPP_PROJECT_XTV6
#define MILI_PER_SEC 1000
#endif
#define SEC_IN_MINUTE 60
/* Playback Trick modes */
#define FILE_SPEED_NORMAL_PLAY      1000


//JU@NDS speed x2 should be as default
#define FILE_SPEED_FAST_FORWARD     2000
#define FILE_SPEED_REWIND     -2000

#define FILE_SPEED_PAUSE      0

class CEventData  
{
public:
	CEventData () ;
	virtual ~CEventData () ;
	XSTATUS UpdateFromCatalog ( XCATHANDLE cat_handle, XPROGHANDLE prog_handle ) ;
	XSTATUS UpdateLiveEvent ( XCATHANDLE cat_handle, XPROGHANDLE prog_handle ) ;	
	void GetStatus ( CString &str ) ;
	XUSHORT GetStartDay ( void ) ;
	XULONG GetStartTime ( void ) ;
	XULONG GetDuration ( void ) ;
	XUSHORT GetEventId ( void ) ;
	void GetName ( CString &str ) ;
	XPROGRAM_ID GetProgramId ( void ) ;
	void SetStartDay ( XUSHORT start_day ) ;
	void SetStartTime ( XULONG start_time ) ;
	void SetDuration ( XULONG duration ) ;
	void SetEventId ( XUSHORT event_id ) ;
	void SetName ( CString &str ) ;
  
	void GetTime ( MWARE_TIME &event_time ) ;
	void SetEventTimeToString ( CString &str ) ;
    static XSTATUS DisplayEventOnListCtrl ( CEventData &event_data, CListCtrl * event_list_ctrl, XUSHORT index ) ;
   	void SetStatus ( XULONG func_index ) ;

    XULONG		m_FuncIndex ;
    XUSHORT		m_EventStartDay ; 
    XULONG		m_EventStartTime ; 
    XULONG		m_EventDuration ; 
	XUSHORT		m_EventId ;
    char		m_EventName[XCLIENT_APP_DATA_EXTENDED_LEN+10] ;
    XPROGRAM_ID	m_ProgId ;
    MWARE_TIME	m_Time ;

protected:

};

#endif // !defined(AFX_EVENDTATA_H__43495067_310D_4C7A_A22C_CD841B5CAEFF__INCLUDED_)
