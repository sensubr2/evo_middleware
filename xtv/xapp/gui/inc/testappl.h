// TestAppl.h : main header file for the TESTAPPL application
//

#if !defined(AFX_TESTAPPL_H__F3C8455A_0302_4F00_A65B_0446735BB131__INCLUDED_)
#define AFX_TESTAPPL_H__F3C8455A_0302_4F00_A65B_0446735BB131__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#pragma warning ( disable : 4005 4101 4786)

#include "resource.h"		// main symbols
#include "log.h"
#include "sched_page.h"
#include "notify.h"
extern "C" {}


#define STATUS_ERROR_MESSAGE(func) \
{\
	CString str;\
	str.Format(#func " returned status 0x%X", status);\
	AfxMessageBox(str,MB_OK,0);\
}

#define STATUS_ERROR_MESSAGE_RETURN_STAT(func,stat) \
{\
	STATUS_ERROR_MESSAGE(func);\
	return stat;\
}

#define STATUS_ERROR_MESSAGE_RETURN(func) \
{\
	STATUS_ERROR_MESSAGE(func);\
	return;\
}

#define STATUS_ERROR_MESSAGE_RETURN_STATUS(func) \
{\
	STATUS_ERROR_MESSAGE_RETURN_STAT(func,status);\
}

/* number of destinations */
#ifdef XAPP_PROJECT_DD
#define NUM_DESTINATIONS   2      
#else
#define NUM_DESTINATIONS   1
#endif

///Guy
void XAPP_XMonListener ( void * params ) ;
void SendUDPMsg(char *xmonitor_ip, char* send_buf);

void XAPP_CloseXMonitorListener (void);

void GUI_GetNotification ( void *params ) ;
void XAPP_DebugProcess ( void *msg) ;

class CTestApplDlg;
/////////////////////////////////////////////////////////////////////////////
// CTestApplApp:
// See TestAppl.cpp for the implementation of this class
//

#define PREFERENCE_FILE_NAME "XApp.pref"

class CTestApplApp : public CWinApp
{
private:
	const char* m_ClientName ;
	const char* m_ClientDbName ;
	int			m_port ;
	XULONG		m_confHandle ;
	XULONG		m_confType ;


protected:
	SchedPage		*m_SchedPage ;
	CPVRFunctions	*m_PvrFunctions ;
	CatalogPage		*m_CatalogPage ;
	XCLIENT_ID		m_ClientId[NUM_DESTINATIONS] ;
	XCONNECTION		m_ConnectionPlayback[NUM_DESTINATIONS] ;
//	XCONNECTION		m_ConnectionLive[NUM_DESTINATIONS] ;
	XCONNECTION		m_RBPlayConnection[NUM_DESTINATIONS] ;
	XBOOL			m_IsRbPlaying[NUM_DESTINATIONS] ;
	XLOCATOR		*m_RbLoc[NUM_DESTINATIONS] ;
	XTV_SERVICE		*m_XtvService[NUM_DESTINATIONS] ;
	MWARE_EVENT_INFO *m_rbEventInfo[NUM_DESTINATIONS] ;   
	XBOOL			m_ImmConflSet ;    
	XCONFLICT_TYPE	m_ImmConflType ;   
	XULONG			m_ImmConflID ;   
	CTestApplDlg	*dlgWnd ;
	MWARE_SERVICE_REF m_serviceRef[NUM_DESTINATIONS] ;
	XPVR_RB_HANDLE	m_RbHandle[NUM_DESTINATIONS] ;
	
public:
  
	CTestApplApp () ;
	int GetComPort ( void ) ;
	void SetSchedPage ( SchedPage * page ) ;
	SchedPage * GetSchedPage ( void ) ;
  	void SetPVRFunctions ( CPVRFunctions * pvrFunc ) ;
	CPVRFunctions * GetPVRFunctions ( void ) ;
	void SetCatalogPage ( CatalogPage* catPage ) ;
	CatalogPage * GetCatalogPage ( void ) ;	
	void SetMsgGroup ( int * msgGroup ) ;	
	XSTATUS CloseXapp( void ) ;
	XSTATUS Reconnect ( void ) ;
	void TestApp_Assert ( bool expression, CString msg ) ;
	void SetImmConfHandle ( XULONG confHandle ) ;
	XULONG GetImmConfHandle ( void ) ;
	void SetImmConfType ( XULONG confType ) ;
	XULONG GetImmConfType ( void ) ;

	CTestApplDlg * GetAppWindow ( void )
	{
		return dlgWnd ;
	} ;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CTestApplApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL
  	XCATHANDLE GetCatalogHandle ( int dest ) ;
        XCLIENT_ID GetClientId ( int dest ) ;
	static XSTATUS ReceiveNotification ( XCLIENT_ID client_id,XCLIENT_notifyParams *params ) ;
	virtual ~CTestApplApp () ; 
	XCONNECTION GetPlayBackConnection ( int destination ) ; 
	void SetPlayBackConnection ( XCONNECTION PlayBackCon, int destination ) ;
	XBOOL IsRbPlaying ( int destination ) ;
   	void SetRbPlaying ( XBOOL isPlaying, int destination ) ;
   	XCONNECTION GetRbPlaybackConnection ( int dest ) ;
	void SetRbPlaybackConnection ( XCONNECTION playCon, int dest ) ;
	XTV_SERVICE * GetXtvService ( int dest ) ;
	void SetXtvService ( XTV_SERVICE* srv, int dest ) ;
	MWARE_SERVICE_REF GetServiceRef ( int destination ) ;
   	void SetServiceRef ( MWARE_SERVICE_REF srvRef, int destination ) ;
   	XLOCATOR *GetRbLocator ( int dest ) ;
	void SetRbLocator ( XLOCATOR *eventLoc, int dest ) ; 
	MWARE_EVENT_INFO * GetRbEventInfo ( int dest ) ;
	void SetRbEventInfo ( MWARE_EVENT_INFO *rbEventInfo, int dest ) ;
	XPVR_RB_HANDLE GetRbHandle ( int dest ) ;
    void SetRbHandle ( XPVR_RB_HANDLE handle, int dest ) ;

// Implementation

	//{{AFX_MSG(CTestApplApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};
extern CTestApplApp theApp ;
//extern CLog * theLog ;
//extern CNotify * notify ;

/////////////////////////////////////////////////////////////////////////////
//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TESTAPPL_H__F3C8455A_0302_4F00_A65B_0446735BB131__INCLUDED_)
