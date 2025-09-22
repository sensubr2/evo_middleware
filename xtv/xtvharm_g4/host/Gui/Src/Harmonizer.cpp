// Harmonizer.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "HarmVer.h"
#include "HarmonizerDlg.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#define BUILD_DATE __DATE__" " __TIME__
static const char *_ver_version_str = "@(#)XAppLow GUI: "HARM_VERSION" $Date: 8/24/05 9:30p $";

/****************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerApp

BEGIN_MESSAGE_MAP(CHarmonizerApp, CWinApp)
	//{{AFX_MSG_MAP(CHarmonizerApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerApp construction

CHarmonizerApp::CHarmonizerApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

CHarmonizerApp::~CHarmonizerApp()
{
	XConSetMap::iterator i = xConMap.begin();
	while(i!=xConMap.end())
	{
		CXConSettings *set = (*i).second;
		delete set;
		i++;
	}
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CHarmonizerApp object

CHarmonizerApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerApp initialization

BOOL CHarmonizerApp::InitInstance()
{
	AfxEnableControlContainer();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif
	AfxInitRichEdit( );
	int port;

	//this->SetDialogBkColor(RGB(192,192,192));

	CString sComPort;
	CString sFilePipe;
	CString sFileDrive;
	CString sComPortDelay;
	CString sIPaddress;
	int tar_drive_num;
	int com_port_delay;

	char *s;

	FILE_TRANSFER_PIPE file_transfer_pipe;
	IPAddress restoreIP;

	/*SWaksman 2/9/03*/
	/* PYastrebenetsky 1/10/05 */
	/* forget the DES initialization */
	CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_DES_INIT,"NO",TRUE);

	/*if(!GetPrivateProfileStruct("IPaddress","IP",&restoreIP,sizeof(restoreIP),"Harmonizer.ini"))
		restoreIP.IP_1=restoreIP.IP_2=restoreIP.IP_3=restoreIP.IP_4=0;*/
	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_COMPORT_IP, sIPaddress, "0.0.0.0");
	s = sIPaddress.GetBuffer(sIPaddress.GetLength()); 
	restoreIP.IP_1=atoi(s);
	restoreIP.IP_2=atoi(&s[1]);
	restoreIP.IP_3=atoi(&s[2]);
	restoreIP.IP_4=atoi(&s[3]);
	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_COMPORT_PORT, sComPort, "com1");

	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_PIPE,sFilePipe,"FILE_TRANSFER_OVER_COM");

	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_FILE_TRANSFER_DRIVE_NUM,sFileDrive,"1");

	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_COM_PORT_DELAY,sComPortDelay,"100");

	if(sFilePipe == "FILE_TRANSFER_OVER_IP" && restoreIP.IP_1)
		file_transfer_pipe=FILE_TRANSFER_OVER_IP;
	else if(sFilePipe == "FILE_TRANSFER_OVER_COM")
		file_transfer_pipe=FILE_TRANSFER_OVER_COM;
	else if(sFilePipe == "FILE_TRANSFER_OVER_HI_SPEED")
		file_transfer_pipe=FILE_TRANSFER_OVER_HI_SPEED;
	else /*if(sFilePipe == "FILE_TRANSFER_DISK2DISK")*/
		file_transfer_pipe=FILE_TRANSFER_DISK2DISK;

	tar_drive_num=atoi(sFileDrive);
	com_port_delay=atoi(sComPortDelay);

	port=atoi(((const char *)sComPort) + 3); /* first three characters are "com", then the port number */
	m_Dlg = new CHarmonizerDlg(port,restoreIP,file_transfer_pipe,tar_drive_num,com_port_delay/*transfer_through_com,transfer_through_para*/);

	m_pMainWnd = m_Dlg;
	this->m_pszAppName = SYSTEM;

	int nResponse = m_Dlg->DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	delete m_Dlg;
	return FALSE;
}

/*
CXConSettings* CHarmonizerApp::GetXConSettings(unsigned int xCon, unsigned int tuner, unsigned int demux)
{
	CXConSettings* xconSet;
	if (xConMap.find(xCon) == xConMap.end()) // the connection hasn't been used yet
	{
		xconSet = new CXConSettings(xCon, tuner, demux);
		xConMap[xCon]  = xconSet;
	}
	else
	{
		xconSet= xConMap[xCon];
		if (tuner != -1)
			xconSet->SetTuner(tuner);
		if (demux != -1)
			xconSet->SetDemux(demux);
	}
	return xconSet;
}
*/

char * CHarmonizerApp::GetGUIVersion()
{
	return HARM_VERSION;
}

char * CHarmonizerApp::GetGUISystem()
{
	return SYSTEM;
}

CHarmonizerDlg * CHarmonizerApp::GetMainDlg()
{
	return m_Dlg;
}
