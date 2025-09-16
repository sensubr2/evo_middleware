// TestAppl.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "com_port.h"
#include "notify.h"
#include "script_config.h"
#include "remiderDialogPopUp.h"
#include "startScriptgen.h"
#include <afxwin.h>
#include <time.h>
#include <fstream>
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>

#if defined (EzLogTool)
#include <conio.h>
#import "C:\Program Files\NDS\EZ-Log\EZLogAPI.tlb" no_namespace

void InitEzLogTool (); 

_EzLogAPIPtr  pEzLogAPI;
#endif //EzLogTool

/*****************************************************************************\
  \Variables
\*****************************************************************************/
int script_to_run=0;
int monitor_port=0;
char stb_name[11]="default";
char stb_log_com [6]={0};
bool auto_logs_saving=true;
bool activated_from_remote=false;
char log_folder[100]="C:\\XAPP_LOGS";
bool log_capture_started=false;
char stb_log_name[500]="No_STB_Log";
char xapp_log_name[500]="No_XApp_Log";

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	SOCKET	recv_socket=INVALID_SOCKET;
static	int		addr_len = sizeof(struct sockaddr_in);
static	struct	sockaddr_in	local_address;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEFAULT_BUFLEN 512

typedef unsigned int XRPC_STATUS;
typedef unsigned int XRMSG_STATUS;

unsigned long gui_process_handle = -1 ;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

const char* ClientName = "XTVTestApp" ;
const char* ClientDbName = "TestAppCatalog" ;


BEGIN_MESSAGE_MAP(CTestApplApp, CWinApp)
	//{{AFX_MSG_MAP(CTestApplApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

extern "C" {
	XRPC_STATUS XRPC_MODULES_Init(void);
	XRPC_STATUS XRPC_Init(void);
	XRPC_STATUS XRPC_Shut(void);
}

/* The one and only CTestApplApp object */
CTestApplApp theApp;

/*---------------------------------------------------------------------------*/
CTestApplApp::CTestApplApp()
/*!<
  \Description:  CTestApplApp construction
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XRPC_STATUS stat;
	int i ;

 	m_ClientName = ClientName ;
	m_ClientDbName = ClientDbName ;
   
	for ( i = 0; i < NUM_DESTINATIONS; i++ )
	{
		m_ConnectionPlayback[i] = XCONNECTION_INVALID ;
		m_IsRbPlaying[i] = XFALSE ;
		m_RBPlayConnection[i] = XCONNECTION_INVALID ;
		m_RbLoc[i] = NULL ;
		m_XtvService[i] = NULL ;
		m_rbEventInfo[i] = NULL ;
		m_serviceRef[i].network_id = 0 ;
		m_serviceRef[i].service_id = 0 ;
		m_serviceRef[i].transport_id = 0 ;
     	m_serviceRef[i].channel_key = 0 ;
   }
}

/*---------------------------------------------------------------------------*/
CTestApplApp::~CTestApplApp ()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CloseXapp();
	delete dlgWnd ;
}

/*---------------------------------------------------------------------------*/
BOOL CTestApplApp::InitInstance ()
/*!<
  \Description:  CTestApplApp initialization
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS			status ;
	CString			str ;
   	XSTATUS			stat ;
	CComPort		com_port ;//AG@NDS: changed for ip support
	int				i ;
	int pNumArgs=0;
	LPWSTR *lpszArgv;
	char   tmpStr[100], argStr[100];
	int num=16;
	int script_to_run=0;
	XULONG xmonitor_handle = -1 ;  
	bool com_entered = XFALSE;
	char ip[16]=LOCAL_HOST;
	int EzLog_start_port=5555;
	char log_port_name [15]="EzLogPort";
	char port_num [6]={0};
	char xapp_path [150];
	struct tm t;
	time_t ltime;
	HKEY hKey; 
	DWORD exists; 
	char key_name [25];
	char port_exist[10];
    DWORD dwSize = sizeof (port_exist) -1;
	DWORD dwVal = 1;
	char *temp_str=NULL, *save_str=NULL;
	char temp_xapp_path[150]={0};

	InitCommonControls () ;
	CWinApp::InitInstance () ;
	AfxEnableControlContainer () ;

	script_to_run=0;

	xapp_state= NONE;

	#if defined(EzLogTool)

	if(RegCreateKeyEx(HKEY_LOCAL_MACHINE,TEXT("Software\\NDS\\XAPP\\Ports"),NULL,NULL,REG_OPTION_NON_VOLATILE,KEY_ALL_ACCESS,NULL,&hKey,&exists)==ERROR_SUCCESS)
	{
		while (xapp_log_port == 0)
		{ 
			sprintf_s (log_port_name,sizeof (log_port_name), "EzLogPort%d", EzLog_start_port);
			if (RegQueryValueEx(hKey, TEXT (log_port_name), NULL, NULL, (LPBYTE)port_exist, &dwSize) != ERROR_SUCCESS)
			{
				if (RegSetValueEx (hKey, TEXT (log_port_name), NULL,REG_DWORD,(CONST BYTE*) &dwVal, sizeof(DWORD))==ERROR_SUCCESS)
			{
				xapp_log_port = EzLog_start_port;
			}
			}
			else //port already exists in the registry
			{
				EzLog_start_port++;
		}
		}
		RegCloseKey(hKey);
	}
	else
	{
		XAPP_Debug (XSTATUS_ERROR, "xapp registry was NOT created under local machine");
	}
	
		XAPP_OpenEZLogTool ();
	#else
	/* init the log tool */
	INIT_DBNLog_MESSAGES(DBNLOG_MAX_LEVEL);
	#endif //EzLogTool

	XAPP_SetCatalog ( XCATHANDLE_ILLEGAL ) ;
	XAPP_SetClient ( XCLIENT_ILLEGAL_ID ) ;
	
	//AG@NDS: Get command line arguments
	lpszArgv = CommandLineToArgvW(GetCommandLineW(),&pNumArgs);
	//Get xapp path
	wcstombs(temp_xapp_path, lpszArgv[0], 150);
	//temp_xapp_path = xapp_path;
	temp_str = strstr (temp_xapp_path, "\\");
	while (temp_str !=NULL)
	{
		save_str = temp_str;
		temp_str = strstr (temp_str+1, "\\");
	}
	strncpy_s (xapp_path, sizeof (xapp_path), temp_xapp_path, save_str - temp_xapp_path);

	if (pNumArgs >1 ) //xapp was executed from remote with input parameters
	{
		activated_from_remote=true;
		i=1; //after the executable name
		while ( i < pNumArgs)
		{
			wcstombs(argStr, lpszArgv[i], num);
			if (strcmp (argStr, "-c") == 0)//Communication Port  - serial
			{
				if (com_entered)
				{
					str.Format ( "Enter Serial Com Port OR IP address" ) ;
					AfxMessageBox ( str, MB_OK ) ;
					exit (-1) ;
				}
				else
				{
					i++;
					wcstombs(tmpStr, lpszArgv[i], num);
					m_port = atoi (tmpStr);
					com_entered = XTRUE;
				}
			}
			else if (strcmp (argStr, "-ip") == 0)//Communication ip
			{
				if (com_entered)
				{
					str.Format ( "Enter Serial Com Port OR IP address" ) ;
					AfxMessageBox ( str, MB_OK ) ;
					exit (-1) ;
				}
				else
				{
					i++;
					wcstombs(tmpStr, lpszArgv[i], num);
					strcpy_s(ip ,sizeof (ip), tmpStr);
					m_port = com_port.m_Port; //copy the constant port for Hermes STBs
					com_entered = XTRUE;
				}

			}
			else if (strcmp (argStr, "-sl") == 0)//Serial Port for STB Log
			{
				i++;
				wcstombs(tmpStr, lpszArgv[i], num);
				stb_log_port= atoi(tmpStr);
				sprintf_s (stb_log_com, sizeof (stb_log_com), "COM%s", tmpStr);

			}
			else if (strcmp (argStr, "-rs") == 0)//Run Scripts Set
			{
				i++;
				wcstombs(tmpStr, lpszArgv[i], num);
				script_to_run = atoi (tmpStr);
			}
			else if (strcmp (argStr, "-n") == 0)//STB Name
			{
				i++;
				wcstombs(tmpStr, lpszArgv[i], num);
				strncpy_s(stb_name ,sizeof (stb_name), tmpStr, 10);
			}
			else if (strcmp (argStr, "-a") == 0)//Not Automatic log saving
			{
				auto_logs_saving=false;
			}
			else if (strcmp (argStr, "-h") == 0)//help screen
			{
				str.Format		("Usage:\nxapp serial: xapp.exe -c com-port -sl serial-stb-log -rs scripts-set -n stb-name [-a]\n");
				str.AppendFormat("xapp UDP:  xapp.exe -ip stb-ip-address  -sl serial-stb-log -rs scripts-set -n stb-name [-a]\n\n");
				str.AppendFormat("-c comport\t the COM port that xapp is connect to (Harmonizer Debug borad).\n");
				str.AppendFormat("-ip stb-ip-address \t the sets the ip adderss to connect to (the STB ip).\n");
				str.AppendFormat("-sl serial-stb-log\t the debug COM port of the STB. (for auto log save) \n");
				str.AppendFormat("-rs scripts-set\t running a test set (numbers are predefined in code). \n");
				str.AppendFormat("-n stb-name\t name of the STB [max 7 char](name sent to DB, should use the NDS id of the STB).\n");
				str.AppendFormat("-a \t\t Removes the automatic log saving (to C:\XAPP_LOGS\)");
				str.AppendFormat("\n\n i.e. : xapp.exe -ip 10.63.56.97 -sl 1 -rs 1 -n 334364");
				AfxMessageBox ( str, MB_OK ) ;
				exit (-1) ;
			}
			else
			{
				str.Format ( "Wrong Usage: for full help \"xapp.exe -h\"" ) ;
				AfxMessageBox ( str, MB_OK ) ;
				exit (-1) ;
			}
			i++;
		}
		GlobalFree(lpszArgv);
		if (!com_entered)
		{
			str.Format ( "enter stb serial port (-c) or stb ip address (-ip)" ) ;
			AfxMessageBox ( str, MB_OK ) ;
			exit (-1) ;
		}
	}
	else //xapp was executed directly, get input parameters from the user
	{
		com_port.m_XappLogPort = xapp_log_port;
	com_port.DoModal () ;
		strncpy_s (stb_name,sizeof (stb_name), com_port.m_StbName, 10);
   	m_port = com_port.GetComPort () ;
		strcpy_s (ip, sizeof (ip),LOCAL_HOST);
		sprintf_s (stb_log_com, sizeof (stb_log_com), "COM%d", com_port.m_StbLogPort);
		stb_log_port = com_port.m_StbLogPort;

    	if (!com_port.isCom()) //serial port
		{
	if ( m_port <= 0 )
	{		
		AfxMessageBox ( "Illegal com port") ;
      	exit (-1) ;
	}
		} 
		else		//ip communication
		{
			strcpy_s (ip,sizeof(ip),com_port.m_IP);
			m_port = com_port.m_Port;    		
		}
		auto_logs_saving=com_port.m_AutoLogSave;
	}

	stat = XAPP_Infra_Init (ip, m_port , xapp_path) ; 
	if ( stat != XSTATUS_OK )
	{
		xapp_state= ERROR;
		if (!activated_from_remote)
			AfxMessageBox ("Init infra failed, leaving XAPP") ;
      	exit (-1) ;
	}

	#if defined(EzLogTool)
	InitEzLogTool ();
	#endif //EzLogTool

	//upadte stb log file name in the registry
	if(RegCreateKeyEx(HKEY_LOCAL_MACHINE,TEXT("Software\\NDS\\XAPP"),NULL,NULL,REG_OPTION_NON_VOLATILE,KEY_ALL_ACCESS,NULL,&hKey,&exists)==ERROR_SUCCESS)
	{
		sprintf_s (key_name, sizeof (key_name), "StbLog_%s", stb_name);
		if(RegSetValueEx(hKey,TEXT(key_name),NULL,REG_SZ,(BYTE *)stb_log_name,strlen (stb_log_name)+1)!=ERROR_SUCCESS)
		{
			XAPP_Debug (XSTATUS_OK,"Failed to write a value of %s to the key %s.", stb_log_name, key_name);
		}
		sprintf_s (key_name, sizeof (key_name), "XAppLog_%s", stb_name);
		if(RegSetValueEx(hKey,TEXT(key_name),NULL,REG_SZ,(BYTE *)xapp_log_name,strlen (xapp_log_name)+1)!=ERROR_SUCCESS)
		{
			XAPP_Debug (XSTATUS_OK,"Failed to write a value of %s to the key %s.", xapp_log_name, key_name);
		}
		RegCloseKey(hKey);
	}
	else
	{
		XAPP_Debug (XSTATUS_ERROR, "xapp registry was NOT created under local machine");
	}

	/* Process for handling notifications from the XAPP engine */
	X_NDS_OS_CreateProcess ( "GUI Notification_wait", 
							  GUI_GetNotification, 
							  X_NDS_OS_PRIORITY_71, 
							  10000, 
							  40, 
							  sizeof(XCLIENT_notifyParams), 
							  &gui_process_handle ) ;
	
	X_NDS_OS_CreateProcess ( "Monitor_listener", 
							  XAPP_XMonListener, 
							  X_NDS_OS_PRIORITY_71, 
							  10000, 
							  40, 
							  XAPP_MAX_MSG, 
							  &xmonitor_handle ) ;

 
	stat = XAPP_Init () ;
        //Moving these lines .Otherwise it causes MFC crashes when run from command prompt
        //due to GetScriptOn in GUI_GetNotification
	dlgWnd = new CTestApplDlg();
	m_pMainWnd = dlgWnd;
	status = dlgWnd->Init();
        
	if ( stat != XSTATUS_OK )
	{
		if (!activated_from_remote)
			AfxMessageBox ("Init failed, leaving XAPP") ;
      	exit (-1) ;
	}
	
	xapp_state= RUNNING;

	//XAPP_REMOTE_InitXProcessComm ();  //move to xapp_init_infra

	//if xapp got a command to run script from the command Line
	if (script_to_run >0)
	{
		SCRIPT_RunScriptSet (script_to_run, XTRUE);
	}
    
	/*dlgWnd = new CTestApplDlg();
	m_pMainWnd = dlgWnd;
	status = dlgWnd->Init();*/
       
	INT_PTR nResponse = dlgWnd->DoModal();

	if (nResponse == IDOK)
	{		
	}

	else if (nResponse == IDCANCEL)
	{
	}

	/* Since the dialog has been closed, return FALSE so that we exit the app */		
	m_ConnectionPlayback[0] = XCONNECTION_INVALID;
	return FALSE;
}


/*---------------------------------------------------------------------------*/
XCLIENT_ID CTestApplApp::GetClientId ( int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- dest
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return m_ClientId[dest] ;
}


/*---------------------------------------------------------------------------*/
XSTATUS CTestApplApp::CloseXapp ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   XSTATUS status =XSTATUS_OK;
   char log_port_name [15]="EzLogPort";
   	char port_num [6]={0};
	XBOOL is_on=XFALSE;
	HKEY hKey;

	XAPP_Debug (XSTATUS_OK, "Closing XApp...");

	//Stop script generation
	status = XAPP_SCRIPTGEN_IsActive (&is_on);
	if (is_on)
		status = XAPP_StopScript ();

	//Close RB and Playback before closing xapp
	//AG@NDS: enable to stop the RB play even if RB handle is illegal
	/*status = XAPP_RB_IsActive (&is_on);
	if (is_on)*/
		status = XAPP_RB_Stop ();

#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  	status=CleanReviewBuffer();
#endif
	status = XAPP_PLAY_IsActive (&is_on);
	if (is_on)
		status = XAPP_PLAY_Stop ();

   	status = XAPP_CloseClientAndCatalog () ;

   status = XAPP_REMOTE_CloseXProcessComm ();

   XAPP_CloseXMonitorListener ();

#if defined(EzLogTool)

   if (auto_logs_saving && log_capture_started)
   {
		pEzLogAPI->StopCapture_2();
  		//close the context
		CoUninitialize();
   }

//JU@NDS it should be last call!!! because after calling this function we stop to get log via EZlog
	status = XAPP_CloseEZLogTool();

	//Update Ports in Windows registry
	if(RegOpenKeyEx(HKEY_LOCAL_MACHINE,TEXT("Software\\NDS\\XAPP\\Ports"),NULL,KEY_ALL_ACCESS,&hKey)==ERROR_SUCCESS)
	{
		sprintf_s (log_port_name,sizeof (log_port_name), "EzLogPort%d", xapp_log_port);
		if (RegDeleteValue (hKey, TEXT(log_port_name))!=ERROR_SUCCESS)
	{
			XAPP_Debug (XSTATUS_OK,"Failed to delete the key %s.",log_port_name );
			status = XSTATUS_ERROR;
		}
		RegCloseKey(hKey);
	}
	else
	{
		XAPP_Debug (XSTATUS_OK, "Failed to open xapp registry");
			status = XSTATUS_ERROR;
		}
#endif //EzLogTool

   return status;
}


/*---------------------------------------------------------------------------*/
XSTATUS CTestApplApp::Reconnect ( void )
/*!<
  \Description: reopen the client and the catalog catalog 				
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;
	CString str;

	status = CloseXapp () ;
	
	if( ( status == XSTATUS_OK  ) || ( status == XSTATUS_OK_TUNER_CHANGED ) || ( status == XSTATUS_OK_NO_RETUNE ) )
	{ 
		status = XAPP_OpenClientAndCatalog ( (unsigned char*)XAPP_CAT_NAME,  (unsigned char*)XAPP_CLIENT_NAME) ;
	}
	else
	{		
		str.Format ( "Return status for closing client & catalog was %d.", status ) ;
		AfxMessageBox(str,MB_OK,0);
	}  
	return status ;  
}

/*---------------------------------------------------------------------------*/
XCONNECTION CTestApplApp::GetPlayBackConnection ( int destination )
/*!<
  \Description: returns the playback connection available on the given destination
				if there is no playback connection - returns XCONNECTION_INVALID
  \Parameters: 			   
	  \- dest   - the destination to get its' playback
  \Returns: the xconnection of the playback currently on the given destination
\*---------------------------------------------------------------------------*/
{
	return m_ConnectionPlayback[destination] ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetPlayBackConnection ( XCONNECTION PlayBackCon, int destination )
/*!<
  \Description: Sets the playback connection of the given destination
  \Parameters: 			   
	  \- PlayBackCon
	  \- destination
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_ConnectionPlayback[destination] = PlayBackCon ;
}

/*---------------------------------------------------------------------------*/
SchedPage * CTestApplApp::GetSchedPage ( void )
/*!<
  \Description: Returns the SchedPage associated with this testAppl 
  \Parameters: 			   
	  \- None
  \Returns: The SchedPage associated with this testAppl 
\*---------------------------------------------------------------------------*/
{
	return m_SchedPage ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetSchedPage ( SchedPage * page )
/*!<
  \Description: Sets the SchedPage to be the given one
  \Parameters: 			   
	  \- page
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_SchedPage = page ;
}

/*---------------------------------------------------------------------------*/
CPVRFunctions * CTestApplApp::GetPVRFunctions ( void )
/*!<
  \Description: Returns the PVRFunctions associated with this testAppl 
  \Parameters: 			   
	  \- None
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	return m_PvrFunctions ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetPVRFunctions ( CPVRFunctions * pvr_func )
/*!<
  \Description: Sets the PVRFunctions to be the given one
  \Parameters: 			   
	  \- pvrFunc
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_PvrFunctions = pvr_func ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetCatalogPage ( CatalogPage * cat_page )
/*!<
  \Description: Sets the CatalogPage to be the given one
  \Parameters: 			   
	  \- catPage
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_CatalogPage = cat_page ;
}

/*---------------------------------------------------------------------------*/
CatalogPage * CTestApplApp::GetCatalogPage ( void )
/*!<
  \Description: Returns the CatalogPage associated with this testAppl 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return m_CatalogPage ;
}

/*---------------------------------------------------------------------------*/
XBOOL CTestApplApp::IsRbPlaying ( int dest )
/*!<
  \Description: Determines wether there is RB playing on the gu=iven destination
  \Parameters: 			   
	  \- dest
  \Returns: XTRUE if there is RB playing on the given destination, XFALSE otherwise
\*---------------------------------------------------------------------------*/
{
   return m_IsRbPlaying[dest] ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetRbPlaying ( XBOOL isPlaying, int dest )
/*!<
  \Description: Set the IsRbPlaying field to be the given boolean value 
				on the destination
  \Parameters: 			   
	  \- dest
	  \- isPlaying
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   m_IsRbPlaying[dest] = isPlaying ;
}

/*---------------------------------------------------------------------------*/
XCONNECTION CTestApplApp::GetRbPlaybackConnection ( int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   return m_RBPlayConnection[dest] ;
 
}
 
/*---------------------------------------------------------------------------*/
void CTestApplApp::SetRbPlaybackConnection ( XCONNECTION play_con, int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   m_RBPlayConnection[dest] = play_con ;
}

/*---------------------------------------------------------------------------*/
MWARE_SERVICE_REF CTestApplApp::GetServiceRef ( int destination )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   return m_serviceRef[destination] ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetServiceRef ( MWARE_SERVICE_REF srv_ref, int destination )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   m_serviceRef[destination] = srv_ref ;
}

/*---------------------------------------------------------------------------*/
XLOCATOR * CTestApplApp::GetRbLocator ( int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   return m_RbLoc[dest] ;
}
 
/*---------------------------------------------------------------------------*/
void CTestApplApp::SetRbLocator ( XLOCATOR * event_loc, int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   m_RbLoc[dest] = event_loc ;
}

/*---------------------------------------------------------------------------*/
MWARE_EVENT_INFO * CTestApplApp::GetRbEventInfo ( int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return m_rbEventInfo[dest] ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetRbEventInfo ( MWARE_EVENT_INFO *rb_event_info, int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_rbEventInfo[dest] = rb_event_info ;
}

/*---------------------------------------------------------------------------*/
XTV_SERVICE * CTestApplApp::GetXtvService ( int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	return m_XtvService[dest] ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetXtvService ( XTV_SERVICE * srv, int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_XtvService[dest] = srv ;
}

/*---------------------------------------------------------------------------*/
XPVR_RB_HANDLE CTestApplApp::GetRbHandle ( int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   return m_RbHandle[dest] ;
}
 
/*---------------------------------------------------------------------------*/
void CTestApplApp::SetRbHandle ( XPVR_RB_HANDLE handle, int dest )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
   m_RbHandle[dest] = handle ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetImmConfHandle ( XULONG conf_handle )
/*!<
  \Description:
  \Parameters: 			   
	  \-	confHandle
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_confHandle = conf_handle ;
}

/*---------------------------------------------------------------------------*/
XULONG CTestApplApp::GetImmConfHandle ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \-	None
  \Returns: The immediate conflict handle, 
			given from the notification message of XCONFLICT_OPEN 
\*---------------------------------------------------------------------------*/
{
	return m_confHandle ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetImmConfType ( XULONG conf_type )
/*!<
  \Description: 
  \Parameters: 			   
	  \-	confType - The immediate conflict handle, to be used to save the 
			handle given from the notification message of XCONFLICT_OPEN 
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_confType = conf_type ;
}

/*---------------------------------------------------------------------------*/
XULONG CTestApplApp::GetImmConfType ( void )
/*!<
  \Description: 
  \Parameters: 			   
	  \-	None	  
  \Returns: The immediate conflict type
\*---------------------------------------------------------------------------*/
{
	return m_confType ;
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::TestApp_Assert ( bool expression, CString msg )
/*!<
  \Description: Halts the xapp if the expression's is not true
  \Parameters: 			   
	  \-	expression
	  \-	msg
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CString out_msg ;

	if ( !expression )
	{
		out_msg.Format ( "xapp is about to close due to error with: %s", msg ) ;
		AfxMessageBox ( out_msg, 0, MB_OK ) ;
		exit (-1) ;
	}
}

/*---------------------------------------------------------------------------*/
void CTestApplApp::SetMsgGroup ( int * msg_group )
/*!<
  \Description: 
  \Parameters: 			   
	  \-	msgGroup	  
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	*msg_group |= F_XCLIENT_MSG_GROUP_CATALOG_RECORD ;
	*msg_group |= F_XCLIENT_MSG_GROUP_CATALOG_REMINDER ;
	*msg_group |= F_XCLIENT_MSG_GROUP_PVR_RECORD ;
	*msg_group |= F_XCLIENT_MSG_GROUP_PVR_PLAY ;
	*msg_group |= F_XCLIENT_MSG_GROUP_PVR_TUNE ;
	*msg_group |= F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER ;
	*msg_group |= F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED ;
	*msg_group |= F_XCLIENT_MSG_GROUP_XPUSH_EVENTS ;
}


/*---------------------------------------------------------------------------*/
void GUI_GetNotification ( void * params )
/*!<
  \Description: 
  \Parameters: 			   
	  \-	msgGroup	  
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	   	
	XCLIENT_notifyParams	msg ;
	XSTATUS					status ;	
	bool					do_commit ;	
	int						i ;
	bool					script_on ;
	XRCM_TUNE_OPTIONS		tune_options ;
	CString			str ;
	
	//CString UserName = getenv ("USERNAME") ;

	while ( gui_process_handle == -1 )
	{	       
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 ) ;
	}

	/* Register callback function for notifications from the XAPP engine */
	XAPP_Register ( gui_process_handle ) ;

	while (1)
	{
		X_NDS_OS_Get_MessageEx ( gui_process_handle, &msg, sizeof(msg) ) ;
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 ) ;

		theApp.GetAppWindow()->GetScriptOn ( &script_on ) ;

		switch ( msg.reason )
		{

		case E_XPVR_NOTIFY_END_LIVE :
					
			if ( !script_on )
			{				
				theApp.GetAppWindow()->m_StopLiveDummy.PostMessage ( BM_CLICK ) ;
			}

			break;					
			
		case E_XRCM_NOTIFY_CONFLICT_OPENED : 
						
			if ( !script_on )  
			{
				XAPP_RCM_ByNotification ( msg.identifier ) ;

				/* activate OnConfDummy to open a conflict dialog */
				theApp.GetAppWindow()->m_ConfDummy.PostMessage ( BM_CLICK ) ;
			}
			
			break ; 

		case E_XRCM_NOTIFY_CONFLICT_RESOLVED :
						
			if ( !script_on )  
			{
				/* activate OnResolvedDummy */
				theApp.GetAppWindow()->m_ResolvedDummy.PostMessage( BM_CLICK ) ;
			}

			break ;
			
		case E_XRCM_NOTIFY_CONFLICT_UPDATED :
			
			if ( !script_on ) 
			{
				/* OnUpdateDummy */
				theApp.GetAppWindow()->m_UpdateDummy.PostMessage(BM_CLICK);
			}
			break ;
		case E_XCATALOG_NOTIFY_PROGRAM_REMINDER :
			
			if ( !script_on ) 
			{
				/* OnReminder */
				RemiderDialogPopUp::SetRemiderProgramID(msg.identifier);
				theApp.GetAppWindow()->m_Reminder.PostMessage(BM_CLICK);
			}
			break ;
		case SCRIPT_GENRATION_ERROR :
			
			if ( !script_on ) 
			{
				theApp.GetAppWindow()->SendMessage (LB_UPDATEDATA, 0, 0);
				str.Format ( "An error occured during script generation. Script generation was stopped!" ) ;
				AfxMessageBox ( str, MB_OK ) ;
				theApp.GetAppWindow()->c_ViewScript.EnableWindow (TRUE);

			}
			break ;
		default :
			break;
		}
	}
}

/*---------------------------------------------------------------------------*/
void XAPP_XMonListener( void * params )
/*!<
  \Description: 
  \Parameters: 			   
	  \-		  
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status = XSTATUS_OK;
	char recvbuf[512];

    struct addrinfo *result = NULL,
                    hints;
    int iResult, iSendResult;
    int recvbuflen = DEFAULT_BUFLEN;
	int addr_len_p;
	WSADATA				wsaData;	
	int mon_port=45000;
	int mode = 1; /* non zero value is non - blocking */

	recv_socket = INVALID_SOCKET;	

	iResult = WSAStartup( MAKEWORD(2,2), &wsaData );
	
	if ( iResult != NO_ERROR )
	{
		XAPP_Debug (XSTATUS_ERROR, "XAPP_XMonListener: WSAStartup failed %d", iResult);
		return; 
	}

	recv_socket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	ioctlsocket(recv_socket, FIONBIO, (u_long FAR*) &mode);

	if (recv_socket == INVALID_SOCKET ) 
	{   
		WSACleanup();
		XAPP_Debug (XSTATUS_ERROR, "XAPP_XMonListener: socket failed %d", WSAGetLastError());
		return;
	}
		
	local_address.sin_family = AF_INET;
	local_address.sin_addr.s_addr = htonl(INADDR_ANY);
	local_address.sin_port = htons(mon_port);

	do {
		status = bind(recv_socket,(struct sockaddr*)&local_address,addr_len);
		if (status != 0)
		{
			if ( GetLastError() == WSAEADDRINUSE) //port is already in use
			{
				//XAPP_Debug(XSTATUS_OK, "XAPP_XMonListener: port [%d] is inuse\n", mon_port);
				mon_port++;
				local_address.sin_port = htons(mon_port);
			}
		}
	} while (status !=0);

	monitor_port = mon_port; //update the global monitor port in order to send it to xprocess
	//XAPP_Debug(XSTATUS_OK, "XAPP_XMonListener: connected with port [%d] \n", monitor_port);

	addr_len_p = sizeof(local_address);


    // Receive forever
    do {
		//Guy - Zero recvbuf to avoid null terminate problems
		memset(recvbuf, 'z', sizeof(recvbuf));
		iResult = recvfrom(recv_socket,recvbuf,recvbuflen,0,(struct sockaddr*)&local_address,&addr_len_p);
		Sleep(30);
        if (iResult > 0) {
			//XAPP_Debug(XSTATUS_OK, "XAPP_XMonListener: Bytes received: %d\n", iResult);
			if (iResult > 6)
			{
				theApp.GetAppWindow()->SendMessage(LB_ADDSTRING2, iResult, (LPARAM)&recvbuf);
				iResult=0;
			}
			*recvbuf='0';
        }
		else if (iResult <= 0){
           	   //XAPP_Debug(XSTATUS_OK,"Connection closing...\n");
		}
        else  {
            XAPP_Debug(XSTATUS_OK,"recv failed: %d\n", WSAGetLastError());
            closesocket(recv_socket);
            WSACleanup();
            return; 
        }

    } while (1);
}
/*---------------------------------------------------------------------------*/
void SendUDPMsg(char * xmonitor_ip, char* send_buf)
/*!<
  \Description: 
  \Parameters: 			   
	  \-		  
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	int i_result;	
	int addr_len_p;
	int send_buf_len;
	int err_code;
	static	SOCKET	mon_socket=INVALID_SOCKET;
	static	struct	sockaddr_in	mon_address;//monitor that should receive the message
	char message[512];

	sprintf_s (message,sizeof (message), "%s,%d,%s", stb_ip, stb_com_port, send_buf);

	mon_socket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if (mon_socket == INVALID_SOCKET ) 
	{   
		WSACleanup();
		XAPP_Debug (XSTATUS_ERROR, "SendUDPMsg: socket failed %d", WSAGetLastError());
		return;
	}

	mon_address.sin_family = AF_INET;
	mon_address.sin_addr.s_addr = inet_addr(xmonitor_ip);
	mon_address.sin_port = htons(41500);

	addr_len_p = sizeof(mon_address);
	
	send_buf_len = strlen(message);
	i_result = sendto(mon_socket,message,send_buf_len,0,(struct sockaddr*)&mon_address,addr_len_p);

	err_code= shutdown(mon_socket, 2); //2 = Stop both reception and transmission
	if ( err_code < 0 ) 
	{   
		WSACleanup();
		XAPP_Debug(XSTATUS_ERROR, "shutdown() of mon_socket failed %d ",WSAGetLastError());
		return ;
	}

	return;
	
}

/*---------------------------------------------------------------------------*/
void XAPP_CloseXMonitorListener ()
/*!<
  \Description: 
  \Parameters: 			   
	  \-		  
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
    int err_code;

	if ( recv_socket != INVALID_SOCKET )
	{
		err_code= shutdown(recv_socket, 2); //2 = Stop both reception and transmission
	
		if ( err_code < 0 ) 
		{   
			WSACleanup();
			XAPP_Debug(XSTATUS_ERROR, "shutdown() of XMonitorListener failed %d ",WSAGetLastError());
			return ;
		}
	}

	return ;
}
#if defined (EzLogTool)
/*---------------------------------------------------------------------------*/
void InitEzLogTool ()
/*!<
  \Description: Open and Initiate EzLogTool
  \Parameters: 			   
	  \-	None	  
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	long pos=-1;
	bool stat=false;
	char log_file_name[500];
	struct tm t;
	time_t ltime;
	char time_format [20];

	if (!auto_logs_saving)
		return;

	HRESULT  hr = CoInitialize(NULL);
	if (FAILED(hr)) //ERROR: Couldn't initialize COM!
	{
		if (!activated_from_remote)
			AfxMessageBox ( "EzLogTool failed to capture XAPP and STB logs!", MB_OK ) ;
		return;
	}
	pEzLogAPI.CreateInstance("EZLogAPI.EZLogAPI");

	time( &ltime); 
    localtime_s (&t, &ltime);
	strftime(time_format, 20, "%y%m%d_%H%M%S", &t);
	sprintf_s (log_file_name, sizeof (log_file_name), "%s\\%s_%s_xapp.log",
				log_folder, stb_name, time_format);

	pos = pEzLogAPI->GetFreeSessionPos();
	if (pos>=0)//AG@NDS: should add (|| pos>7) ??
		stat = (bool) pEzLogAPI->StartCapture_2(xapp_log_port,"localhost",ProtocolType_Udp,log_file_name, true,pos);	
	
	if (stat == true)
	{
		strcpy_s (xapp_log_name, sizeof (xapp_log_name), log_file_name);
		log_capture_started=true;
	}
	
	if ((stat == false) && (!activated_from_remote))
		AfxMessageBox ( "EzLogTool failed to capture XAPP log!", MB_OK ) ;

	if (strcmp ("COM0", stb_log_com) !=0) //the user enter port for stb log
	{
		sprintf_s (log_file_name, sizeof (log_file_name), "%s\\%s_%s_stb.log",
					log_folder, stb_name, time_format);

		pos=-1;
		stat=false;
		pos = pEzLogAPI->GetFreeSessionPos();
		if (pos>=0)
			stat = pEzLogAPI->StartCapture(stb_log_com,115200,Parity_None,8,StopBits_One,log_file_name, true,pos);

		if (stat == true)
		{
			strcpy_s (stb_log_name, sizeof (stb_log_name), log_file_name);
		}
		else
		{
			if (!activated_from_remote)
			AfxMessageBox ( "EzLogTool failed to capture STB log!", MB_OK ) ;
		}
	}
	return;
}
#endif //EzLogTool


