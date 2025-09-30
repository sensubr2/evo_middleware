/*
	HTTPTest.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  HTTPTest.h
///
/// @brief  Interface of CHTTPTestApp.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#ifndef SLIM_PKG_HTTPTEST_H
#define SLIM_PKG_HTTPTEST_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
#error include 'stdafx.h' before including this file for PCH
#endif

class CHTTPTestDialog;

/// @brief  The application for HTTP test.
class CHTTPTestApp : public CWinApp
{
public:
	static CHTTPTestDialog* GetDialog();

public:
	CHTTPTestApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHTTPTestApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CHTTPTestApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // SLIM_PKG_HTTPTEST_H
