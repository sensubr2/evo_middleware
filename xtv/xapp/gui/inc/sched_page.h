#if !defined(AFX_SCHEDPAGE_H__58B55CDE_88FC_4956_A4DC_299BB532CE3A__INCLUDED_)
#define AFX_SCHEDPAGE_H__58B55CDE_88FC_4956_A4DC_299BB532CE3A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SchedPage.h : header file
//
#include "afxwin.h"
#include "afxcmn.h"

extern "C" {
#include "xapp.h"
#include "xapp_scriptgen.h"
}

#include "event_display_page.h"
#include "conflict_dlg.h"
#include "catalog_page.h"


#define MAX_XTV_SERVICES			100/* maximum services to request for. The more the longer it takes */
#define MAX_XTV_CHANNEL_NAME		30 /* Do not change without changing RPC !!!*/
#define MAX_XTV_EVENT_NAME			30
#define MAX_EVENTS_PER_XTV_SERVICE	50
#define INVALID_XTV_EVENT_ID		0xFFFF
//#define SKY_SVL_ID					2
#define PRESENT						0
#define FOLLOWING					1

/* service structure */
typedef struct _xtv_service{
	MWARE_SERVICE_REF	serviceRef;
	XUSHORT				majorNum;
	XUSHORT				minorNum;
	XUSHORT				serviceType;
	XUCHAR				serviceName[MAX_SERVICE_NAME];
	MWARE_EVENT_INFO	eventList[MAX_EVENTS_PER_XTV_SERVICE];
} XTV_SERVICE;




/////////////////////////////////////////////////////////////////////////////
// SchedPage dialog
class CPVRFunctions;

class SchedPage : public CEventDisplayPage/*CPropertyPage*/
{
	DECLARE_DYNCREATE(SchedPage)

// Construction
public:

	SchedPage () ;
	virtual	~SchedPage () ;

	bool IsLiveViewingAtEvent ( void ) ;
	void DisplayServices ( void ) ;
	void DisplayEvents ( void ) ;
	void getServiceInfoFromList ( MWARE_SERVICE_REF * srv_ref ) ;
	void GetEventRef ( MW_EVENT_REF * event_ref ) ;
	XUSHORT GetSlectedFilter( void );

	afx_msg void OnLoad();///Guy
// Dialog Data
	//{{AFX_DATA(SchedPage)
	enum { IDD = IDD_SCHEDULE_INFO };
	CButton	m_LoadEvents;
	CButton	m_SaveRB;
	CProgressCtrl	m_ServiceListProgress;
	CComboBox	m_SvlDataCombo;
	BOOL	m_UseReviewBuffer;
	CString	m_Message;
	UINT	m_MAX_XTV_SERVICES;
	UINT	m_MAX_EVENTS_PER_XTV_SERVICE;
	long	m_Priority;
	int		m_channel_type_combo;
	//}}AFX_DATA
private:

	typedef enum _threads {
			THREAD_MAIN=0,
			THREAD_SERVICES,
			THREAD_EVENTS,
			THREAD_EVENTS_GUI,
			THREAD_LAST
	} Threads;

	BOOL ThreadFlags[THREAD_LAST] ;
	XUSHORT			numServices ;
	XTV_SERVICE		xtvServiceList[MAX_XTV_SERVICES] ;
	
	int			updateProgress ;
	int			m_ServiceNumber ;
	int			m_ZappingDelaySecs ;
	
	MWARE_SERVICE_REF m_TunedTo ;

	XSTATUS UpdateChannelList ( void ) ;
	XSTATUS UpdateChannelListGUI ( void ) ;
	XSTATUS UpdateChannelData ( XULONG channel, XULONG channelIndex ) ;
    XSTATUS UpdateChannelData ( MWARE_SERVICE_REF service_ref, XULONG channelIndex ) ;

	void GetLiveTuner ( void ) ;
	void GetTuningState ( void ) ;
	void GetCurrentStream ( void ) ;
	void updateMessage ( CString msg ) ;

	///Guy
	void SendChannelListToUDP( char * xmonitor_ip, char* msg_type ) ;
	void SendEventListToUDP( char * xmonitor_ip, int channel_index ) ;
	void OnTuneImmediate ( int cur_sel ); 

protected:
// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(SchedPage)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
	// Generated message map functions
	//{{AFX_MSG(SchedPage)
	afx_msg void OnSelchangeSvlDataCombo();
	afx_msg void OnRemind();
	afx_msg void OnRecord();
	afx_msg void OnTune();
	///Guy afx_msg void OnLoad();
	afx_msg void OnUserecbuffer();
	afx_msg void OnSaverb();
	afx_msg void OnManualRecord(); 
	afx_msg void OnLoadEvents();
	afx_msg void OnEpgService();
	afx_msg void OnLiveIapp();
	afx_msg void OnLiveStandby();
	afx_msg void OnLiveHidden();
	afx_msg void OnSelchangeChannelTypeCombo();
	afx_msg void OnRecordPvod();
	//}}AFX_MSG
    virtual BOOL OnInitDialog ( void ) ;
	virtual XSTATUS PreUpdateAction ( void ) ;
	virtual bool  CheckDisplay ( int index ) ;
	virtual void DisplayTitles ( void ) ;
	XSTATUS UpdateDataItem ( XUSHORT index ) ;
    XSTATUS DisplayDataItem ( XUSHORT index ) ;
	virtual XULONG GetMaxItems ( void ) ;
	void OnReload ( void ) ;

	DECLARE_MESSAGE_MAP()

	static DWORD WINAPI MyRBTimer ( LPVOID pThis ) ;
	static DWORD WINAPI SchedulerServicesBackGroundUpdater ( LPVOID lpParam ) ;
	static DWORD WINAPI SchedulerEventsBackGroundUpdater ( LPVOID lpParam ) ;
	static DWORD WINAPI SchedulerEventsGUIBackGroundUpdater ( LPVOID lpParam ) ;

	MWARE_TIME	m_time ;
	BOOL m_EventsUpdate ;
	BOOL m_ChannelsUpdate ;
	XULONG m_ServicesThreadID ;
	XULONG m_EventsThreadID ;
	XULONG m_EventsGUIThreadID ;
		
	friend class CPVRFunctions ;
	friend class CTestApplDlg ;

public:
	afx_msg void OnBnClickedSaferemovehdd();
	afx_msg void OnBnClickedRemHddManually();
	afx_msg void OnBnClickedInsertHdd();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SCHEDPAGE_H__58B55CDE_88FC_4956_A4DC_299BB532CE3A__INCLUDED_)
