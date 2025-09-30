/*
	HTTPTest.cpp
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  HTTPTest.cpp
///
/// @brief  Implementation of CHTTPTestApp.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include "stdafx.h"
#include "resource.h"

#include <slim/libcore.h>
#include <slim/private/libcore.h>
#include <slim/libinet.h>
#include <slim/private/libinet.h>

#include "HTTPTest.h"
#include "HTTPTestDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// The one and only CHTTPTestApp object.
CHTTPTestApp theApp;

// Windows Message Map
BEGIN_MESSAGE_MAP(CHTTPTestApp, CWinApp)
	//{{AFX_MSG_MAP(CHTTPTestApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

CHTTPTestApp::CHTTPTestApp()
{
}

BOOL CHTTPTestApp::InitInstance()
{
	if (!AfxSocketInit())
	{
		AfxMessageBox(IDP_SOCKETS_INIT_FAILED);
		return FALSE;
	}

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif

	WSADATA wsa;
	WSAStartup(MAKEWORD(1, 1), &wsa);

	CHTTPTestDialog dlg;
	m_pMainWnd = &dlg;
	dlg.DoModal();

	WSACleanup();

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}

CHTTPTestDialog* CHTTPTestApp::GetDialog()
{
	return (CHTTPTestDialog*)theApp.m_pMainWnd;
}
