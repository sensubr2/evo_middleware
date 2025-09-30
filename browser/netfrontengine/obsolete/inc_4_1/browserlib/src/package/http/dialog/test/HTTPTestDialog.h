/*
	HTTPTestDialog.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  HTTPTestDialog.h
///
/// @brief  Interface of CHTTPTestDialog.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#ifndef SLIM_PKG_HTTPTESTDIALOG_H
#define SLIM_PKG_HTTPTESTDIALOG_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <slim/libcore.h>
#include <slim/libinet.h>

/// @note  In order to debug, we have to include the following 
///        private headers.
#include <slim/private/libcore.h>
#include <slim/private/libinet.h>

class CHTTPPref;

class CHTTPTestDialog : public CDialog
{
private:
	enum
	{
		HEAP_SIZE = 8192 * 1024,
		TIMER_ID = 1
	};

	enum
	{
		STATE_DORMANT,
		STATE_SEND_REQUEST,
		STATE_RECEIVE_HEADER,
		STATE_RECEIVE_BODY
	};

private:
	void* m_pHeap;
	CHTTPPref* m_pPref;
	TSSLClass* m_psSSLClass;
	THTTPStreamClass* m_psHTTPStreamClass;
	TDataArena* m_psDataArena;
	TURLSchemeInfoClass* m_psURLSchemeInfoClass;
	TMIMEInfoClass* m_psMIMEInfoClass;

	INT m_nState;
	THTTPStream m_sHTTPStream;

// Construction
public:
	CHTTPTestDialog(CWnd* pParent = NULL);	// standard constructor
	~CHTTPTestDialog();

// Dialog Data
	//{{AFX_DATA(CHTTPTestDialog)
	enum { IDD = IDD_HTTPTEST_DIALOG };
	CButton	m_btnRequest;
	CTreeCtrl	m_treeAuth;
	CListCtrl	m_listResponse;
	CListCtrl	m_listRequest;
	CEdit	m_editRequest;
	CStatic	m_staticRequestLine;
	CEdit	m_editMIMEType;
	CButton	m_btnAbort;
	CButton	m_btnDeleteData;
	CButton	m_btnClearData;
	CButton	m_btnAddData;
	CComboBox	m_cmbDataType;
	CButton	m_btnFile;
	CEdit	m_editPath;
	CEdit	m_editDomain;
	CEdit	m_editUserName;
	CEdit	m_editPassword;
	CEdit	m_editRealm;
	CStatic	m_staticStatusCode;
	CListCtrl	m_listData;
	CComboBox	m_cmbEncoding;
	CListCtrl	m_listRequestHeader;
	CEdit	m_editHeaderValue;
	CEdit	m_editHeaderName;
	CEdit	m_editDataValue;
	CEdit	m_editDataName;
	CEdit	m_editResponse;
	CComboBox	m_cmbURL;
	CComboBox	m_cmbMethod;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHTTPTestDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	//{{AFX_MSG(CHTTPTestDialog)
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnButtonRequest();
	afx_msg void OnDestroy();
	afx_msg void OnButtonPreferences();
	afx_msg void OnButtonAddData();
	afx_msg void OnButtonDeleteData();
	afx_msg void OnButtonClearData();
	afx_msg void OnButtonAddHeader();
	afx_msg void OnButtonDeleteHeader();
	afx_msg void OnButtonClearHeader();
	afx_msg void OnSetFocusListRequestHeader(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnButtonModifyHeader();
	afx_msg void OnSelChangeComboMethod();
	afx_msg void OnButtonAbort();
	afx_msg void OnSelChangeComboDataType();
	afx_msg void OnButtonFile();
	afx_msg void OnButtonAddAuth();
	afx_msg void OnButtonClearRequest();
	afx_msg void OnTimer(UINT nIDEvent);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	void InitSLIM();
	void FinSLIM();
	void ApplyPublicPreferences();
	void ApplyPrivatePreferences();
	void ApplyApplicationPreferences();
	void ApplyPreferences();
	slim_int GetSelectedMethod();
	void AddHeader(CListCtrl& rlistHeader, CString& rstrName, CString& rstrValue);
	TString MakeRequestHeader();
	void DumpRequestHeader();
	void DumpRequestBody();
	void DumpResponseHeader();
	void EnablePOST();
	void EnablePUT();
	void DisablePOSTPUT();
	TPostData MakePostData(slim_int sMethod);
	void FinishHTTPTransaction(slim_int sResult);
	void DumpAuthNodes(THTTPAuthCache* psAuthCache, slim_pix sPix, HTREEITEM hItem);
	void DumpAuthInfos(THTTPAuthCache* psAuthCache, slim_pix sPix, HTREEITEM hItem);
	void DumpAuthEntries(THTTPAuthCache* psAuthCache);
	void DumpAuthCache(THTTPAuthCache* psAuthCache);

private:
	static LPCTSTR GetAuthTypeName(slim_int nType);
	static LPCTSTR GetAuthTargetName(slim_int nTarget);
	static void AuthDebugNotify(THTTPAuthCache* psAuthCache);
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // #ifndef SLIM_PKG_HTTPTESTDIALOG_H
