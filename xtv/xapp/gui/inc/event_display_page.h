#ifndef __EVENT_DIPLAY_PAGE__
#define __EVENT_DIPLAY_PAGE__

#pragma once
#include "afxwin.h"
#include "afxcmn.h"

extern "C" {}

#include "event_data.h"

#define MAX_XTV_EVENT_NAME			30
#define INVALID_XTV_EVENT_ID		0xFFFF
#define MAX_EVENTS_NUMBER			30
#define MAX_TIME_STRING_LENGTH		30
#define PRESENT						0
#define FOLLOWING					1

// CSchedulePage dialog
class CEventDisplayPage : public CPropertyPage
{
	DECLARE_DYNAMIC(CEventDisplayPage)
protected:
	virtual void DoDataExchange ( CDataExchange* pDX ) ;    // DDX/DDV support	
	virtual XSTATUS   UpdateListData ( int i=0 ) ;
    virtual XSTATUS   DisplayListData ( void ) ;
    virtual XSTATUS   UpdateDataItem ( XUSHORT index ) ;
    virtual XSTATUS   DisplayDataItem ( XUSHORT index ) ;
	void SetMaxItems ( XUSHORT MaxItems ) ;
    void SetEventTimeToString ( CString &str, CEventData &event ) ;
    void DisplayTitles ( void ) ;
	virtual void DisplaySpecificTitles ( void );
    virtual XSTATUS PreUpdateAction ( void );
	virtual XSTATUS PostUpdateAction ( void ) ;
	virtual bool  CheckDisplay ( int index ) ;
	virtual XULONG GetMaxActualItems ( void ) ;
	virtual XULONG GetMaxItems ( void ) = 0 ;
	virtual BOOL OnInitDialog ( void ) ;

public:

	CEventDisplayPage ( void ) ;
	CEventDisplayPage ( XUSHORT Idd ) ;
	virtual	~CEventDisplayPage();

protected:

	void SetMaxEvents ( UINT mEvents ) ;

	XUSHORT			m_MaxNumber ;
	XUSHORT			m_MaxActualNumber ;
    CEventData		eventList[MAX_EVENTS_NUMBER] ;
	CListCtrl		*m_EventListCtrl ;
	CProgressCtrl	m_EventListProgress ;
};

#endif
