// Harmonizer.h : main header file for the HARMONIZER application
//

#if !defined(AFX_HARMONIZER_H__A57FC35B_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
#define AFX_HARMONIZER_H__A57FC35B_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#pragma warning( disable : 4786 4800)
// 4786 Disable warning messages for the debug info identifiers lengths
// 4800 Disable warning related to the templates performance issues
#include "StdAfx.h"

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols
#include "raspldi.h"
#include "HarmRegistry.h"

//#include "xtt367.h"
#include "xconsettings.h" /* we're holding here the collection of settings for an XConnection */
#include <map>            /* as a map with an unsigned key (the XConnection id) */
using namespace std;
#define CPPUser
#include "engine.h"
#include "HarmVer.h"
/*
Define constants
*/

#define NUM_EVENTS			(17)
#define NUM_OF_TUNERS		(10)
#define NUM_OF_DEMUXES		(6)
#define NUM_OF_DECODERS     (2)
#define MAX_XCONNECTION_COUNT (NUM_OF_TUNERS * NUM_OF_DEMUXES * NUM_OF_DECODERS)
#define FREE_TUNER			0xffff

class CHarmonizerApp;
class CHarmonizerDlg;

extern CHarmonizerApp theApp;
#define HARM_MSG_DATA_LEN		256U

//char *GetGUIVersion();
//char *GetGUISystem();

/////////////////////////////////////////////////////////////////////////////
// CHarmonizerApp:
// See Harmonizer.cpp for the implementation of this class
//

class CHarmonizerApp : public CWinApp
{
public:
	CHarmonizerDlg * GetMainDlg();
	char* GetGUIVersion();
	char* GetGUISystem();

//	CXConSettings* GetXConSettings(unsigned int xCon, unsigned int tuner = -1, unsigned int demux = -1);
	CHarmonizerApp();
	virtual ~CHarmonizerApp();


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHarmonizerApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CHarmonizerApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
protected:
	CHarmonizerDlg *m_Dlg;
	typedef map<unsigned, CXConSettings*> XConSetMap;
	XConSetMap xConMap;


};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_HARMONIZER_H__A57FC35B_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
