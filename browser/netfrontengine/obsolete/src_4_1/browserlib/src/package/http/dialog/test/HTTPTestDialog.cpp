/*
	HTTPTestDialog.cpp
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  HTTPTestDialog.cpp
///
/// @brief  Implementation of CHTTPTestDialog.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include "stdafx.h"
#include "resource.h"

#include "HTTPTest.h"
#include "HTTPTestDialog.h"
#include "HTTPPref.h"
#include "PrefDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// Message Map

BEGIN_MESSAGE_MAP(CHTTPTestDialog, CDialog)
	//{{AFX_MSG_MAP(CHTTPTestDialog)
	ON_WM_DESTROY()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_TIMER()
	ON_NOTIFY(NM_SETFOCUS, IDC_LIST_REQUEST_HEADER, OnSetFocusListRequestHeader)
	ON_CBN_SELCHANGE(IDC_COMBO_METHOD, OnSelChangeComboMethod)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE, OnSelChangeComboDataType)
	ON_BN_CLICKED(IDC_BUTTON_ABORT, OnButtonAbort)
	ON_BN_CLICKED(IDC_BUTTON_REQUEST, OnButtonRequest)
	ON_BN_CLICKED(IDC_BUTTON_PREFERENCES, OnButtonPreferences)
	ON_BN_CLICKED(IDC_BUTTON_ADD_DATA, OnButtonAddData)
	ON_BN_CLICKED(IDC_BUTTON_DELETE_DATA, OnButtonDeleteData)
	ON_BN_CLICKED(IDC_BUTTON_CLEAR_DATA, OnButtonClearData)
	ON_BN_CLICKED(IDC_BUTTON_ADD_HEADER, OnButtonAddHeader)
	ON_BN_CLICKED(IDC_BUTTON_DELETE_HEADER, OnButtonDeleteHeader)
	ON_BN_CLICKED(IDC_BUTTON_CLEAR_HEADER, OnButtonClearHeader)
	ON_BN_CLICKED(IDC_BUTTON_MODIFY_HEADER, OnButtonModifyHeader)
	ON_BN_CLICKED(IDC_BUTTON_FILE, OnButtonFile)
	ON_BN_CLICKED(IDC_BUTTON_ADD_AUTH, OnButtonAddAuth)
	ON_BN_CLICKED(IDC_BUTTON_CLEAR_REQUEST, OnButtonClearRequest)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


// Private Class Methods

LPCTSTR CHTTPTestDialog::GetAuthTypeName(slim_int sType)
{
	switch (sType)
	{
	case SLIM_HTTP_AUTH_TYPE_BASIC:
		return _T("Basic");
	case SLIM_HTTP_AUTH_TYPE_DIGEST:
		return _T("Digest");
	default:
		return _T("Unknown");
	}
}

LPCTSTR CHTTPTestDialog::GetAuthTargetName(slim_int sTarget)
{
	switch (sTarget)
	{
	case SLIM_HTTP_AUTH_TARGET_PAGE:
		return _T("Page");
	case SLIM_HTTP_AUTH_TARGET_PROXY:
		return _T("Proxy");
	default:
		return _T("Unknown");
	}
}

void CHTTPTestDialog::AuthDebugNotify(THTTPAuthCache* psAuthCache)
{
	CHTTPTestApp::GetDialog()->DumpAuthCache(psAuthCache);
}


// Public Instance Methods

CHTTPTestDialog::CHTTPTestDialog(CWnd* pParent /*=NULL*/)
	: CDialog(IDD_HTTPTEST_DIALOG, pParent)
{
	//{{AFX_DATA_INIT(CHTTPTestDialog)
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	//m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	m_pHeap = new BYTE[HEAP_SIZE];
	m_pPref = new CHTTPPref();
	m_psSSLClass = new TSSLClass;
	m_psHTTPStreamClass = new THTTPStreamClass;
	m_psDataArena = new TDataArena;
	m_psURLSchemeInfoClass = new TURLSchemeInfoClass;
	m_psMIMEInfoClass = new TMIMEInfoClass;

	m_nState = STATE_DORMANT;
	m_sHTTPStream = slim_nil;

	CPrefDialog::RegisterPref(m_pPref);
}

CHTTPTestDialog::~CHTTPTestDialog()
{
	delete m_psMIMEInfoClass;
	delete m_psURLSchemeInfoClass;
	delete m_psDataArena;
	delete m_psHTTPStreamClass;
	delete m_psSSLClass;
	delete m_pPref;
	delete m_pHeap;
}


// Protected Instance Mthods

void CHTTPTestDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CHTTPTestDialog)
	DDX_Control(pDX, IDC_BUTTON_REQUEST, m_btnRequest);
	DDX_Control(pDX, IDC_TREE_AUTH, m_treeAuth);
	DDX_Control(pDX, IDC_LIST_RESPONSE, m_listResponse);
	DDX_Control(pDX, IDC_LIST_REQUEST, m_listRequest);
	DDX_Control(pDX, IDC_EDIT_REQUEST, m_editRequest);
	DDX_Control(pDX, IDC_STATIC_REQUEST_LINE, m_staticRequestLine);
	DDX_Control(pDX, IDC_EDIT_MIME_TYPE, m_editMIMEType);
	DDX_Control(pDX, IDC_BUTTON_ABORT, m_btnAbort);
	DDX_Control(pDX, IDC_BUTTON_DELETE_DATA, m_btnDeleteData);
	DDX_Control(pDX, IDC_BUTTON_CLEAR_DATA, m_btnClearData);
	DDX_Control(pDX, IDC_BUTTON_ADD_DATA, m_btnAddData);
	DDX_Control(pDX, IDC_COMBO_DATA_TYPE, m_cmbDataType);
	DDX_Control(pDX, IDC_BUTTON_FILE, m_btnFile);
	DDX_Control(pDX, IDC_EDIT_PATH, m_editPath);
	DDX_Control(pDX, IDC_EDIT_DOMAIN, m_editDomain);
	DDX_Control(pDX, IDC_EDIT_USER_NAME, m_editUserName);
	DDX_Control(pDX, IDC_EDIT_PASSWORD, m_editPassword);
	DDX_Control(pDX, IDC_EDIT_REALM, m_editRealm);
	DDX_Control(pDX, IDC_STATIC_STATUS_CODE, m_staticStatusCode);
	DDX_Control(pDX, IDC_LIST_POST_DATA, m_listData);
	DDX_Control(pDX, IDC_COMBO_ENCODING, m_cmbEncoding);
	DDX_Control(pDX, IDC_LIST_REQUEST_HEADER, m_listRequestHeader);
	DDX_Control(pDX, IDC_EDIT_HEADER_VALUE, m_editHeaderValue);
	DDX_Control(pDX, IDC_EDIT_HEADER_NAME, m_editHeaderName);
	DDX_Control(pDX, IDC_EDIT_DATA_VALUE, m_editDataValue);
	DDX_Control(pDX, IDC_EDIT_DATA_NAME, m_editDataName);
	DDX_Control(pDX, IDC_EDIT_RESPONSE, m_editResponse);
	DDX_Control(pDX, IDC_COMBO_URL, m_cmbURL);
	DDX_Control(pDX, IDC_COMBO_METHOD, m_cmbMethod);
	//}}AFX_DATA_MAP
}

BOOL CHTTPTestDialog::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	m_cmbMethod.AddString(_T("GET"));
	m_cmbMethod.AddString(_T("POST"));
	m_cmbMethod.AddString(_T("PUT"));
	m_cmbMethod.AddString(_T("DELETE"));
	m_cmbMethod.SelectString(-1, _T("GET"));

	m_btnAbort.EnableWindow(FALSE);

	// Request Header List
	m_listRequestHeader.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_listRequestHeader.InsertColumn(0, _T("Name"), LVCFMT_LEFT, 100);
	m_listRequestHeader.InsertColumn(1, _T("Value"), LVCFMT_LEFT, 200);

	// POST/PUT Data List
	m_listData.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_listData.InsertColumn(0, _T("Name"), LVCFMT_LEFT, 100);
	m_listData.InsertColumn(1, _T("Value"), LVCFMT_LEFT, 200);
	m_listData.InsertColumn(2, _T("MIME Type"), LVCFMT_LEFT, 100);
	m_cmbDataType.SetCurSel(0);
	m_cmbEncoding.SetCurSel(0);
	DisablePOSTPUT();

	// Request
	m_listRequest.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_listRequest.InsertColumn(0, _T("Name"), LVCFMT_LEFT, 100);
	m_listRequest.InsertColumn(1, _T("Value"), LVCFMT_LEFT, 200);
	m_editRequest.LimitText();	// Limit = UINT_MAX

	// Response
	m_listResponse.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_listResponse.InsertColumn(0, _T("Name"), LVCFMT_LEFT, 100);
	m_listResponse.InsertColumn(1, _T("Value"), LVCFMT_LEFT, 200);
	m_editResponse.LimitText();	// Limit = UINT_MAX

	InitSLIM();

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CHTTPTestDialog::OnDestroy() 
{
	FinSLIM();

	CDialog::OnDestroy();
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.
void CHTTPTestDialog::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CHTTPTestDialog::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CHTTPTestDialog::OnButtonRequest() 
{
	slim_int sResult;

	// Clear controls in the dialog.
	m_staticRequestLine.SetWindowText(_T("Request-Line:"));
	m_listRequest.DeleteAllItems();
	m_editRequest.SetWindowText(_T(""));
	m_staticStatusCode.SetWindowText(_T("Status-Code:"));
	m_listResponse.DeleteAllItems();
	m_editResponse.SetWindowText(_T(""));

	CString strURL;
	m_cmbURL.GetWindowText(strURL);
	if (strURL.IsEmpty())
	{
		return;
	}

	/// @note  In order to simplify URL, we call URLString_MakeEscapedAbsURL
	///        instead of calling URLString_NewCS.
	TURLString sURL;
	slim_int sURLCharSet;
	sResult = URLString_MakeEscapedAbsURL(
		slim_nil, (slim_char*)(LPCTSTR)strURL, strURL.GetLength(),
		SLIM_CHARSET_SHIFT_JIS, SLIM_CHARSET_SHIFT_JIS,
		m_psURLSchemeInfoClass, &sURL, &sURLCharSet);
	if (sResult != SLIM_E_OK)
	{
		return;
	}

	// Update URL bar.
	strURL = TURLString_Lock(sURL);
	TURLString_Unlock(sURL);
	m_cmbURL.SetWindowText(strURL);

	slim_int sMethod = GetSelectedMethod();
	if (sMethod == SLIM_HTTP_METHODS)
	{
		TURLString_Delete(sURL);
		return;
	}

	m_sHTTPStream = HTTPStream_New(m_psHTTPStreamClass);
	if (m_sHTTPStream == slim_nil)
	{
		// no memory
		TURLString_Delete(sURL);
		return;
	}

	TString sHeader = MakeRequestHeader();

	sResult = THTTPStream_CreateRequest(
		m_sHTTPStream, sMethod, sURL, sHeader, slim_nil,
		(slim_int)m_pPref->m_nHTTPVersion,
		(slim_bool)m_pPref->m_bNoCache,
		(slim_bool)m_pPref->m_bUseHTTP11PipeLine,
		(slim_int)m_pPref->m_nSSLVersion);

	if (sHeader != slim_nil)
	{
		TString_Delete(sHeader);
	}

	TURLString_Delete(sURL);

	if (sResult != SLIM_E_OK)
	{
		THTTPStream_Delete(m_sHTTPStream);
		m_sHTTPStream = slim_nil;
		return;
	}

	if (sMethod == SLIM_HTTP_METHOD_POST ||
		sMethod == SLIM_HTTP_METHOD_PUT)
	{
		TPostData sPostData = MakePostData(sMethod);
		if (sPostData == slim_nil)
		{
			THTTPStream_Delete(m_sHTTPStream);
			m_sHTTPStream = slim_nil;
			return;
		}
		sResult = THTTPStream_SetPostData(m_sHTTPStream, sPostData);
		TPostData_Delete(sPostData);
		if (sResult != SLIM_E_OK)
		{
			THTTPStream_Delete(m_sHTTPStream);
			m_sHTTPStream = slim_nil;
			return;
		}
	}

	m_btnRequest.EnableWindow(FALSE);
	m_btnAbort.EnableWindow(TRUE);

	m_nState = STATE_SEND_REQUEST;

	SetTimer(TIMER_ID, 0, NULL);
}

void CHTTPTestDialog::OnButtonPreferences() 
{
	CPrefDialog dlg;
	int nResult = dlg.DoModal();
	if (nResult != IDOK)
	{
		return;
	}

	m_pPref->SaveItems();

	ApplyPreferences();
}

void CHTTPTestDialog::OnButtonAddData() 
{
	slim_int sMethod = m_cmbMethod.GetCurSel();

	CString strName;
	m_editDataName.GetWindowText(strName);
	if (sMethod == SLIM_HTTP_METHOD_POST && strName.IsEmpty())
	{
		return;
	}

	CString strValue;
	m_editDataValue.GetWindowText(strValue);
	if (strValue.IsEmpty())
	{
		return;
	}

	CString strMIMEType;
	m_editMIMEType.GetWindowText(strMIMEType);

	LVITEM item;

	item.mask = 0;
	item.iItem = 0;
	item.iSubItem = 0;
	item.state = 0;
	item.stateMask = 0;

	item.mask = LVIF_TEXT;
	item.pszText = (char*)(LPCTSTR)strName;
	int nItem = m_listData.InsertItem(&item);

	if (nItem < 0)
	{
		return;
	}

	m_listData.SetItemText(nItem, 1, strValue);
	m_listData.SetItemText(nItem, 2, strMIMEType);

	if (m_listData.GetItemCount() == 1)
	{
		m_listData.SetSelectionMark(m_listData.GetTopIndex());
	}

	if (sMethod != SLIM_HTTP_METHOD_PUT)
	{
		return;
	}

	// PUT
	AddHeader(m_listRequestHeader, CString(_T("Content-Type")), strMIMEType);
	m_btnAddData.EnableWindow(FALSE);
	m_btnDeleteData.EnableWindow(TRUE);
}

void CHTTPTestDialog::OnButtonDeleteData() 
{
	int nItem = m_listData.GetSelectionMark();
	if (nItem < 0)
	{
		return;
	}

	m_listData.DeleteItem(nItem);

	nItem = m_listData.GetTopIndex();
	if (nItem < 0)
	{
		return;
	}

	m_listData.SetSelectionMark(nItem);

	if (GetSelectedMethod() != SLIM_HTTP_METHOD_PUT)
	{
		// POST
		return;
	}

	// PUT
	m_btnAddData.EnableWindow(m_listData.GetItemCount() == 0);
}

void CHTTPTestDialog::OnButtonClearData() 
{
	m_listData.DeleteAllItems();
	m_btnAddData.EnableWindow(TRUE);
}

void CHTTPTestDialog::OnButtonAddHeader() 
{
	CString strName;
	m_editHeaderName.GetWindowText(strName);
	if (strName.IsEmpty())
	{
		return;
	}

	CString strValue;
	m_editHeaderValue.GetWindowText(strValue);
	if (strValue.IsEmpty())
	{
		return;
	}

	AddHeader(m_listRequestHeader, strName, strValue);
}

void CHTTPTestDialog::OnButtonDeleteHeader() 
{
	int nItem = m_listRequestHeader.GetSelectionMark();
	if (nItem < 0)
	{
		return;
	}

	m_listRequestHeader.DeleteItem(nItem);

	nItem = m_listRequestHeader.GetTopIndex();
	if (nItem < 0)
	{
		return;
	}

	m_listRequestHeader.SetSelectionMark(nItem);
}

void CHTTPTestDialog::OnButtonClearHeader() 
{
	m_listRequestHeader.DeleteAllItems();
}

void CHTTPTestDialog::OnSetFocusListRequestHeader(NMHDR* pNMHDR, LRESULT* pResult) 
{
	*pResult = 0;

	int nIndex = m_listRequestHeader.GetSelectionMark();
	if (nIndex < 0)
	{
		return;
	}

	CString strName = m_listRequestHeader.GetItemText(nIndex, 0);
	CString strValue = m_listRequestHeader.GetItemText(nIndex, 1);

	m_editHeaderName.SetWindowText(strName);
	m_editHeaderValue.SetWindowText(strValue);
}

void CHTTPTestDialog::OnButtonModifyHeader() 
{
	int nIndex = m_listRequestHeader.GetSelectionMark();

	CString strName, strValue;
	m_editHeaderName.GetWindowText(strName);
	m_editHeaderValue.GetWindowText(strValue);

	if (nIndex >= 0)
	{
		m_listRequestHeader.SetItemText(nIndex, 0, strName);
		m_listRequestHeader.SetItemText(nIndex, 1, strValue);
	}
	else
	{
		AddHeader(m_listRequestHeader, strName, strValue);
	}
}

void CHTTPTestDialog::OnButtonAddAuth() 
{
	CString strRealm, strDomain, strPath, strUserName, strPassword;
	m_editRealm.GetWindowText(strRealm);
	m_editDomain.GetWindowText(strDomain);
	m_editPath.GetWindowText(strPath);
	m_editUserName.GetWindowText(strUserName);
	m_editPassword.GetWindowText(strPassword);

	if (strDomain.IsEmpty())
	{
		return;
	}

	slim_split_ss challenge_ss;
	SLIM_SPLIT_SS_SET(challenge_ss, slim_nil, 0);

	slim_split_ss realm_ss;
	SLIM_SPLIT_SS_SET(realm_ss, (slim_char*)(LPCTSTR)strRealm, strRealm.GetLength());

	TString sUserName = String_NewCS((slim_char*)(LPCTSTR)strUserName);
	TString sPassword = String_NewCS((slim_char*)(LPCTSTR)strPassword);

	CString strURL = _T("http://");
	strURL += strDomain;
	strURL += strPath;
	TURLString sURL = URLString_NewCS((slim_char*)(LPCTSTR)strURL);

	HTTPStream_SetUserPassX(
		m_psHTTPStreamClass, SLIM_HTTP_AUTH_TYPE_BASIC, SLIM_HTTP_AUTH_TARGET_PAGE,
		&challenge_ss, &realm_ss, sUserName, sPassword,
		sURL, slim_nil, -1, slim_true, slim_true);

	TURLString_Delete(sURL);
	TString_Delete(sPassword);
	TString_Delete(sUserName);
}

void CHTTPTestDialog::OnSelChangeComboMethod() 
{
	switch (GetSelectedMethod())
	{
	case SLIM_HTTP_METHOD_POST:
		EnablePOST();
		break;
	case SLIM_HTTP_METHOD_PUT:
		EnablePUT();
		break;
	default:
		DisablePOSTPUT();
		break;
	}
}

void CHTTPTestDialog::OnButtonAbort() 
{
	KillTimer(TIMER_ID);
	FinishHTTPTransaction(SLIM_E_OK);
}

void CHTTPTestDialog::OnSelChangeComboDataType() 
{
	if (m_cmbDataType.GetCurSel() == 0)
	{
		// Data
		m_btnFile.EnableWindow(FALSE);
		if (GetSelectedMethod() == SLIM_HTTP_METHOD_POST)
		{
			// POST
			m_editMIMEType.EnableWindow(FALSE);
		}
		else
		{
			// PUT
			m_editMIMEType.EnableWindow(TRUE);
		}
	}
	else
	{
		// File
		m_btnFile.EnableWindow(TRUE);
		m_editMIMEType.EnableWindow(TRUE);
	}
}

void CHTTPTestDialog::OnButtonFile() 
{
	CFileDialog dlg(TRUE, NULL, NULL, OFN_NOCHANGEDIR, NULL, NULL);
	int nResult = dlg.DoModal();
	if (nResult != IDOK)
	{
		return;
	}

	CString strValue = dlg.GetPathName();
	m_editDataValue.SetWindowText(strValue);

	CString strExt = dlg.GetFileExt();
	slim_int sMIME = MIMEInfo_IDFindBySuffix(
		m_psMIMEInfoClass, (slim_char*)(LPCTSTR)strExt, strExt.GetLength());
	if (sMIME == SLIM_MIME_UNKNOWN)
	{
		// Unknown Type
	}
	else
	{
		slim_char* psMIME = MIMEInfo_IDToCS(m_psMIMEInfoClass, sMIME);
		m_editMIMEType.SetWindowText((LPCTSTR)psMIME);
	}
}

void CHTTPTestDialog::OnButtonClearRequest() 
{
	OnButtonClearHeader();
	OnButtonClearData();
}

void CHTTPTestDialog::OnTimer(UINT nIDEvent) 
{
	slim_int sResult;
	slim_int sSleep;
	slim_byte sBuf[1024];
	slim_int sLen;

	sLen = 0;

	switch (m_nState)
	{
	case STATE_SEND_REQUEST:
		sResult = THTTPStream_SendRequest(m_sHTTPStream, &sSleep);
		if (sResult == SLIM_E_OK)
		{
			DumpRequestHeader();
			DumpRequestBody();
			m_nState = STATE_RECEIVE_HEADER;
			sResult = SLIM_E_WOULDBLOCK;
		}
		break;
	case STATE_RECEIVE_HEADER:
		sResult = THTTPStream_ReceiveResponse(m_sHTTPStream, sBuf, 1024, &sLen, &sSleep);
		if (THTTPStream_IsHeaderReceived(m_sHTTPStream))
		{
			DumpResponseHeader();
			m_nState = STATE_RECEIVE_BODY;
		}
		ASSERT(sLen == 0);
		break;
	case STATE_RECEIVE_BODY:
		sResult = THTTPStream_ReceiveResponse(m_sHTTPStream, sBuf, 1024, &sLen, &sSleep);
		if (sLen > 0)
		{
			CString strResponse((LPCTSTR)sBuf, sLen);
			strResponse.Replace(_T("\n"), _T("\r\n"));
			int nCurLen = m_editResponse.GetWindowTextLength();
			m_editResponse.SetSel(nCurLen, nCurLen);
			m_editResponse.ReplaceSel(strResponse);
		}
		break;
	default:
		sResult = SLIM_E_GENERIC;
		break;
	}

	switch (sResult)
	{
	case SLIM_E_WOULDBLOCK:
		SetTimer(TIMER_ID, 0, NULL);
		break;
	case SLIM_E_IOSLEEP:
		SetTimer(TIMER_ID, sSleep, NULL);
		break;
	default:
		FinishHTTPTransaction(sResult);
		break;
	}

	CDialog::OnTimer(nIDEvent);
}


// Private Instance Methods

void CHTTPTestDialog::InitSLIM()
{
	slim_lib_initialize(m_pHeap, HEAP_SIZE);
	SSL_Initialize(m_psSSLClass, (slim_int)rand());
	HTTPStream_Initialize(m_psHTTPStreamClass);
	HTTPStream_RegisterSSLClass(m_psHTTPStreamClass, m_psSSLClass);
	TDataArena_Initialize(m_psDataArena);
	URLSchemeInfo_Initialize(m_psURLSchemeInfoClass, m_psDataArena);
	MIMEInfo_Initialize(m_psMIMEInfoClass, m_psDataArena);

	THTTPAuthCache_SetDebugProc(
		&m_psHTTPStreamClass->fAuthCache, 
		slim_nil,
		CHTTPTestDialog::AuthDebugNotify);

	ApplyPreferences();
}

void CHTTPTestDialog::FinSLIM()
{
	MIMEInfo_Finalize(m_psMIMEInfoClass);
	URLSchemeInfo_Finalize(m_psURLSchemeInfoClass);
	TDataArena_Finalize(m_psDataArena);
	HTTPStream_Finalize(m_psHTTPStreamClass);
	SSL_Finalize(m_psSSLClass);
	slim_lib_finalize();
}

void CHTTPTestDialog::ApplyPublicPreferences()
{
	// DNS Port
	HTTPStream_SetDNSPort(
		m_psHTTPStreamClass, m_pPref->m_nDNSPort);

	// DNS Server
	slim_ip_addr sPrimary, sSecondary;
	slim_bool sPrimaryAvail = slim_inet_read_netaddr(
		(slim_char*)(LPCTSTR)m_pPref->m_strDNSPrimary, 
		m_pPref->m_strDNSPrimary.GetLength(), &sPrimary);
	slim_bool sSecondaryAvail = slim_inet_read_netaddr(
		(slim_char*)(LPCTSTR)m_pPref->m_strDNSSecondary, 
		m_pPref->m_strDNSSecondary.GetLength(), &sSecondary);
	if (sPrimaryAvail || sSecondaryAvail)
	{
		HTTPStream_SetDNSServer(
			m_psHTTPStreamClass,
			sPrimaryAvail ? &sPrimary : slim_nil,
			sSecondaryAvail ? &sSecondary : slim_nil);
	}

	// Proxy
	if (m_pPref->m_bUseProxy)
	{
		TFixedString sProxyAddr = 
			FixedString_NewCS((slim_char*)(LPCTSTR)m_pPref->m_strProxyHost);
		TString sNoProxyHosts = 
			String_NewCS((slim_char*)(LPCTSTR)m_pPref->m_strNoProxyHosts);
		if (sProxyAddr != slim_nil && sNoProxyHosts != slim_nil)
		{
			HTTPStream_SetProxy(
				m_psHTTPStreamClass, 
				sProxyAddr, 
				m_pPref->m_nProxyHTTPPort,
				m_pPref->m_nProxyHTTPSPort,
				sNoProxyHosts);
			TString_Delete(sNoProxyHosts);
			TFixedString_Delete(sProxyAddr);
			HTTPStream_SetUseProxy(m_psHTTPStreamClass, slim_true);
		}
	}
	else
	{
		HTTPStream_SetUseProxy(m_psHTTPStreamClass, slim_false);
	}

	if (m_pPref->m_bUseHTTP11OverProxy)
	{
		HTTPStream_SetHTTP11OverProxy(m_psHTTPStreamClass, slim_true);
	}
	else
	{
		HTTPStream_SetHTTP11OverProxy(m_psHTTPStreamClass, slim_false);
	}

	// HTTP and HTTPS Port
	HTTPStream_SetHTTPPort(m_psHTTPStreamClass, m_pPref->m_nHTTPPort);
	HTTPStream_SetHTTPSPort(m_psHTTPStreamClass, m_pPref->m_nHTTPSPort);

	// Timeout
	HTTPStream_SetConnectTimeOut(
		m_psHTTPStreamClass, m_pPref->m_nHTTPConnectTimeout);
	HTTPStream_SetReqTimeOut(
		m_psHTTPStreamClass, m_pPref->m_nHTTPReqTimeout);
	HTTPStream_SetRspTimeOut(
		m_psHTTPStreamClass, m_pPref->m_nHTTPRspTimeout);
	HTTPStream_SetMaxKeepAliveTimeout(
		m_psHTTPStreamClass, m_pPref->m_nHTTPKeepAliveTimeout);

	// Cookie Mode
//	if (m_pPref->m_nCookieMode == CHTTPPref::CookieMode::NotifyBeforeSet)
//	{
//		/// @todo  We should ask to user.
//	}
//	else
	{
		HTTPStream_SetCookieMode(
			m_psHTTPStreamClass,
			(slim_int)m_pPref->m_nCookieMode,
			slim_nil, (slim_opaque)0);
	}

	// Max TCP Streams
	HTTPStream_SetMaxTCPStreams(
		m_psHTTPStreamClass, m_pPref->m_nMaxStreams);

	// Max Request Header/Body
	HTTPStream_SetMaxRequestHeader(
		m_psHTTPStreamClass, m_pPref->m_nMaxRequestHeader);
	HTTPStream_SetMaxRequestBody(
		m_psHTTPStreamClass, m_pPref->m_nMaxRequestBody);

	// User Agent
	TFixedString sUserAgent =
		FixedString_NewCS((slim_char*)(LPCTSTR)m_pPref->m_strUserAgent);
	if (sUserAgent != slim_nil)
	{
		HTTPStream_SetUserAgent(m_psHTTPStreamClass, sUserAgent);
		TFixedString_Delete(sUserAgent);
	}
}

/// @remark  For internal testing, we use private APIs.
///          You don't have to use these APIs in your products.
void CHTTPTestDialog::ApplyPrivatePreferences()
{
	TDNS_SetMaxRetry(
		&m_psHTTPStreamClass->fDNS, m_pPref->m_nDNSMaxRetry);
	TDNS_SetRetryInterval(
		&m_psHTTPStreamClass->fDNS, m_pPref->m_nDNSRetryInterval);
	m_psHTTPStreamClass->fDNSMaxCacheEntries = m_pPref->m_nDNSMaxCacheEntries;

	// Restriction related to size of cookie.
	THTTPCookies_SetMax(
		&m_psHTTPStreamClass->fCookie,
		m_pPref->m_nMaxTotalCookies,
		m_pPref->m_nMaxCookiesPerDomain,
		m_pPref->m_nMaxLenPerCookie);

	if (m_pPref->m_bSendProxyKeepAlive)
	{
		HTTPStream_SetSendProxyKeepAlive(m_psHTTPStreamClass, slim_true);
	}
	else
	{
		HTTPStream_SetSendProxyKeepAlive(m_psHTTPStreamClass, slim_false);
	}

	if (m_pPref->m_bSendReferer)
	{
		HTTPStream_SetSendReferer(m_psHTTPStreamClass, slim_true);
	}
	else
	{
		HTTPStream_SetSendReferer(m_psHTTPStreamClass, slim_false);
	}

	if (m_pPref->m_bSendCookie)
	{
		HTTPStream_SetSendCookie(m_psHTTPStreamClass, slim_true);
	}
	else
	{
		HTTPStream_SetSendCookie(m_psHTTPStreamClass, slim_false);
	}

	// URL
	if (m_pPref->m_bUTF8EncodedURL)
	{
		m_psURLSchemeInfoClass->fFlag |= SLIM_URLSCHEMEINFO_FLAG_USE_UTF8;
	}
	else
	{
		m_psURLSchemeInfoClass->fFlag &= ~SLIM_URLSCHEMEINFO_FLAG_USE_UTF8;
	}

	// IDN
	if (m_pPref->m_bUseIDN)
	{
		m_psURLSchemeInfoClass->fFlag |= SLIM_URLSCHEMEINFO_FLAG_USE_IDN;
	}
	else
	{
		m_psURLSchemeInfoClass->fFlag &= ~SLIM_URLSCHEMEINFO_FLAG_USE_IDN;
	}
}

void CHTTPTestDialog::ApplyApplicationPreferences()
{
	// Start URL
	m_cmbURL.SetCurSel(m_cmbURL.AddString(m_pPref->m_strStartURL));
}

void CHTTPTestDialog::ApplyPreferences()
{
	ApplyPublicPreferences();
	ApplyPrivatePreferences();
	ApplyApplicationPreferences();

	OnButtonClearRequest();
}

slim_int CHTTPTestDialog::GetSelectedMethod()
{
	CString strMethod;
	m_cmbMethod.GetLBText(m_cmbMethod.GetCurSel(), strMethod);
	if (strMethod == _T("OPTIONS"))
	{
		return SLIM_HTTP_METHOD_OPTIONS;
	}
	if (strMethod == _T("GET"))
	{
		return SLIM_HTTP_METHOD_GET;
	}
	if (strMethod == _T("HEAD"))
	{
		return SLIM_HTTP_METHOD_HEAD;
	}
	if (strMethod == _T("POST"))
	{
		return SLIM_HTTP_METHOD_POST;
	}
	if (strMethod == _T("PUT"))
	{
		return SLIM_HTTP_METHOD_PUT;
	}
	if (strMethod == _T("DELETE"))
	{
		return SLIM_HTTP_METHOD_DELETE;
	}
	if (strMethod == _T("TRACE"))
	{
		return SLIM_HTTP_METHOD_TRACE;
	}
	if (strMethod == _T("CONNECT"))
	{
		return SLIM_HTTP_METHOD_CONNECT;
	}
	return SLIM_HTTP_METHODS;	// Unknown method.
}

void CHTTPTestDialog::AddHeader(CListCtrl& rlistHeader, CString& rstrName, CString& rstrValue)
{
	LVITEM item;

	item.mask = 0;
	item.iItem = 0;
	item.iSubItem = 0;
	item.state = 0;
	item.stateMask = 0;

	item.mask = LVIF_TEXT;
	item.pszText = (char*)(LPCTSTR)rstrName;
	int nItem = rlistHeader.InsertItem(&item);

	if (nItem < 0)
	{
		return;
	}

	rlistHeader.SetItemText(nItem, 1, rstrValue);

	if (rlistHeader.GetItemCount() == 1)
	{
		rlistHeader.SetSelectionMark(rlistHeader.GetTopIndex());
	}
}

TString CHTTPTestDialog::MakeRequestHeader()
{
	int nItems = m_listRequestHeader.GetItemCount();
	if (nItems <= 0)
	{
		return slim_nil;
	}

	CString strHeader;
	for (int i = 0; i < nItems; i++)
	{
		CString strName = m_listRequestHeader.GetItemText(i, 0);
		CString strValue = m_listRequestHeader.GetItemText(i, 1);

		strHeader += strName;
		strHeader += _T(": ");
		strHeader += strValue;
		strHeader += _T("\r\n");
	}

	return String_NewCS((slim_char*)(LPCTSTR)strHeader);
}

void CHTTPTestDialog::DumpRequestHeader()
{
	/// @remark  For debugging, we call THTTPStream_Lock/Unlock
	///          which are private APIs, so don't use these APIs
	///          in your products.
	iTHTTPStream* psHTTPStream = THTTPStream_Lock(m_sHTTPStream);
	TString sHeader = psHTTPStream->fRequest;
	slim_int sHeaderLen = psHTTPStream->fRequestLen;
	THTTPStream_Unlock(m_sHTTPStream);

	if (sHeader == slim_nil || sHeaderLen <= 0)
	{
		return;
	}

	slim_char* psHeader = (slim_char*)TString_Lock(sHeader);

	slim_split_ss ss[3];
	SLIM_SPLIT_SS_SET(ss[0], psHeader, sHeaderLen);

	// Request-Line
	slim_splboth_eol(&ss[0]);
	if (ss[1].len > 0)
	{
		m_staticRequestLine.SetWindowText(
			CString((LPCTSTR)ss[1].s, ss[1].len));
	}

	// Request Headers
	while (slim_inet_split_headers(&ss[0]))
	{
		AddHeader(
			m_listRequest,
			CString((LPCTSTR)ss[2].s, ss[2].len),
			CString((LPCTSTR)ss[1].s, ss[1].len));
	}

	TString_Unlock(sHeader);
}

void CHTTPTestDialog::DumpRequestBody()
{
	/// @todo  Not implemented, yet...
}

void CHTTPTestDialog::DumpResponseHeader()
{
	slim_int sHeaderLen = THTTPStream_GetResponseHeaderLength(m_sHTTPStream);
	if (sHeaderLen <= 0)
	{
		return;
	}

	slim_vhandle sHeader = THTTPStream_GetResponseHeader(m_sHTTPStream);
	if (sHeader == slim_nil)
	{
		return;
	}

	slim_char* psHeader = (slim_char*)slim_vhandle_lock(sHeader);

	slim_split_ss ss[3];
	SLIM_SPLIT_SS_SET(ss[0], psHeader, sHeaderLen);

	// Status-Code
	slim_splboth_eol(&ss[0]);
	if (ss[1].len > 0)
	{
		m_staticStatusCode.SetWindowText(
			CString((LPCTSTR)ss[1].s, ss[1].len));
	}

	// Response Headers
	while (slim_inet_split_headers(&ss[0]))
	{
		AddHeader(
			m_listResponse,
			CString((LPCTSTR)ss[2].s, ss[2].len),
			CString((LPCTSTR)ss[1].s, ss[1].len));
	}

	slim_vhandle_unlock(sHeader);
}

void CHTTPTestDialog::EnablePOST()
{
	m_listData.EnableWindow();
	m_editDataName.EnableWindow();
	m_editDataValue.EnableWindow();
	m_cmbDataType.EnableWindow();
	if (m_cmbDataType.GetCurSel() == 0)
	{
		// Data
		m_btnFile.EnableWindow(FALSE);
		m_editMIMEType.EnableWindow(FALSE);
	}
	else
	{
		// File
		m_btnFile.EnableWindow();
		m_editMIMEType.EnableWindow();
	}
	m_btnAddData.EnableWindow();
	m_btnDeleteData.EnableWindow();
	m_btnClearData.EnableWindow();
	m_cmbEncoding.EnableWindow();
}

void CHTTPTestDialog::EnablePUT()
{
	m_listData.EnableWindow();
	m_editDataName.EnableWindow(FALSE);
	m_editDataValue.EnableWindow();
	m_cmbDataType.EnableWindow();
	m_btnFile.EnableWindow();
	m_editMIMEType.EnableWindow();
	if (m_listData.GetItemCount() == 0)
	{
		m_btnAddData.EnableWindow();
	}
	else
	{
		m_btnAddData.EnableWindow(FALSE);
	}
	m_btnDeleteData.EnableWindow();
	m_btnClearData.EnableWindow();
	m_cmbEncoding.EnableWindow(FALSE);
}

void CHTTPTestDialog::DisablePOSTPUT()
{
	m_listData.EnableWindow(FALSE);
	m_editDataName.EnableWindow(FALSE);
	m_editDataValue.EnableWindow(FALSE);
	m_cmbDataType.EnableWindow(FALSE);
	m_btnFile.EnableWindow(FALSE);
	m_editMIMEType.EnableWindow(FALSE);
	m_btnAddData.EnableWindow(FALSE);
	m_btnDeleteData.EnableWindow(FALSE);
	m_btnClearData.EnableWindow(FALSE);
	m_cmbEncoding.EnableWindow(FALSE);
}

TPostData CHTTPTestDialog::MakePostData(slim_int sMethod)
{
	slim_int sEncoding;

	if (sMethod == SLIM_HTTP_METHOD_POST)
	{
		switch (m_cmbEncoding.GetCurSel())
		{
		case 0:
			// application/x-www-form-urlencoded
			sEncoding = SLIM_CONTENT_POST_URLENCODED;
			break;
		case 1:
			// text/plain
			sEncoding = SLIM_CONTENT_POST_PLAINTEXT;
			break;
		case 2:
			// multipart/form-data
			sEncoding = SLIM_CONTENT_POST_MULTIPART;
			break;
		default:
			ASSERT(FALSE);
			return slim_nil;
		}
	}
	else
	{
		// PUT
		sEncoding = SLIM_CONTENT_POST_RAW;
	}

	TPostData sPostData = 
		PostData_New(SLIM_POSTDATA_TYPE_ONDEMAND, sEncoding);
	if (sPostData == slim_nil)
	{
		return slim_nil;
	}

	int nItems = m_listData.GetItemCount();
	if (nItems <= 0)
	{
		return sPostData;
	}

	CString strName, strValue;
	slim_int sResult = SLIM_E_OK;

	for (int i = 0; i < nItems; i++)
	{
		m_editDataName.GetWindowText(strName);
		m_editDataValue.GetWindowText(strValue);

		if (m_cmbDataType.GetCurSel() == 0)
		{
			// Data
			if (sEncoding == SLIM_CONTENT_POST_RAW)
			{
				sResult = TPostData_AppendData(
					sPostData, slim_nil, 0,
					(slim_char*)(LPCTSTR)strValue, strValue.GetLength());
			}
			else
			{
				sResult = TPostData_AppendData(
					sPostData, (slim_char*)(LPCTSTR)strName, strName.GetLength(),
					(slim_char*)(LPCTSTR)strValue, strValue.GetLength());
			}
		}
		else
		{
			// File
			CFile file(strValue, CFile::modeRead | CFile::typeBinary);
			CString strPath = file.GetFilePath();
			if (sEncoding == SLIM_CONTENT_POST_RAW)
			{
				sResult = TPostData_AppendFileData(
					sPostData, slim_nil, 0, slim_nil, 0, slim_nil, 0,
					(slim_char*)(LPCTSTR)strPath, strPath.GetLength());
			}
			else
			{
				CString strMIME;
				m_editMIMEType.GetWindowText(strMIME);

				CString strFile = file.GetFileName();

				sResult = TPostData_AppendFileData(
					sPostData, (slim_char*)(LPCTSTR)strName, strName.GetLength(),
					(slim_char*)(LPCTSTR)strFile, strFile.GetLength(),
					(slim_char*)(LPCTSTR)strMIME, strMIME.GetLength(),
					(slim_char*)(LPCTSTR)strPath, strPath.GetLength());
			}
		}

		if (sResult != SLIM_E_OK)
		{
			TPostData_Delete(sPostData);
			return slim_nil;
		}
	}

	return sPostData;
}

void CHTTPTestDialog::FinishHTTPTransaction(slim_int sResult)
{
	if (m_sHTTPStream != slim_nil)
	{
		THTTPStream_Close(m_sHTTPStream);
		THTTPStream_Delete(m_sHTTPStream);
		m_sHTTPStream = slim_nil;
	}

	m_nState = STATE_DORMANT;

	m_btnRequest.EnableWindow(TRUE);
	m_btnAbort.EnableWindow(FALSE);
}

/// @remark  For debugging, we call private APIs and use private
///          structures. You don't have to these in your products.
void CHTTPTestDialog::DumpAuthNodes(THTTPAuthCache* psAuthCache, slim_pix sPix, HTREEITEM hItem)
{
	CString strText;
	TV_INSERTSTRUCT insert;
	HTREEITEM hNode = NULL;

	TTree* psTree = &psAuthCache->fBase;
	slim_pix sNodePix = TTree_FirstChild(psTree, sPix);

	while (sNodePix != slim_pix_nil)
	{
		THTTPAuthNode* psNode = (THTTPAuthNode*)TTree_LockItem(psTree, sNodePix);
		strText.Format("Path = %s, Type = %s", 
			THTTPAuthNode_Path(psNode) ? (char*)TString_Lock(THTTPAuthNode_Path(psNode)) : _T("nil"), 
			GetAuthTypeName(THTTPAuthNode_Type(psNode)));
		if (THTTPAuthNode_Path(psNode) != slim_nil)
		{
			TString_Unlock(THTTPAuthNode_Path(psNode));
		}
		TTree_UnlockItem(psTree, sNodePix);

		insert.hParent = hItem;
		insert.hInsertAfter = hNode;
		insert.item.mask = TVIF_TEXT|TVIF_STATE;
		insert.item.state = insert.item.stateMask = TVIS_EXPANDED;
		insert.item.pszText = (char*)(LPCSTR)strText;

		hNode = m_treeAuth.InsertItem(&insert);

		sNodePix = TTree_Next(psTree, sNodePix);
	}
}

/// @remark  For debugging, we call private APIs and use private
///          structures. You don't have to these in your products.
void CHTTPTestDialog::DumpAuthInfos(THTTPAuthCache* psAuthCache, slim_pix sPix, HTREEITEM hItem)
{
	CString strText;
	TV_INSERTSTRUCT insert;
	HTREEITEM hInfo = NULL;

	TTree* psTree = &psAuthCache->fBase;
	slim_pix sInfoPix = TTree_FirstChild(psTree, sPix);

	while (sInfoPix != slim_pix_nil)
	{
		THTTPAuthInfo* psInfo = (THTTPAuthInfo*)TTree_LockItem(psTree, sInfoPix);
		strText.Format("Realm = %s, User = %s(%s), Pass = %s(%s), %s, %s",
			(char*)TString_Lock(THTTPAuthInfo_Realm(psInfo)), 
			(char*)TString_Lock(THTTPAuthInfo_User(psInfo)),
			(THTTPAuthInfo_KeepUser(psInfo)) ? _T("keep") : _T("not keep"),
			(char*)TString_Lock(THTTPAuthInfo_Pass(psInfo)),
			(THTTPAuthInfo_KeepPass(psInfo)) ? _T("keep") : _T("not keep"),
			(THTTPAuthInfo_Valid(psInfo)) ? _T("valid") : _T("invalid"),
			(THTTPAuthInfo_Authorized(psInfo)) ? _T("authorized") : _T("unauthorized"));
		TString_Unlock(THTTPAuthInfo_Pass(psInfo));
		TString_Unlock(THTTPAuthInfo_User(psInfo));
		TString_Unlock(THTTPAuthInfo_Realm(psInfo));
		TTree_UnlockItem(psTree, sInfoPix);

		insert.hParent= hItem;
		insert.hInsertAfter = hInfo;
		insert.item.mask = TVIF_TEXT|TVIF_STATE;
		insert.item.state = insert.item.stateMask = TVIS_EXPANDED;
		insert.item.pszText = (char*)(LPCSTR)strText;

		hInfo = m_treeAuth.InsertItem(&insert);

		DumpAuthNodes(psAuthCache, sInfoPix, hInfo);

		sInfoPix = TTree_Next(psTree, sInfoPix);
	}
}

/// @remark  For debugging, we call private APIs and use private
///          structures. You don't have to these in your products.
void CHTTPTestDialog::DumpAuthEntries(THTTPAuthCache* psAuthCache)
{
	CString strText;
	TV_INSERTSTRUCT insert;
	HTREEITEM hItem = NULL;

	TTree* psTree = &psAuthCache->fBase;
	slim_pix sPix = TTree_FirstChild(psTree, psAuthCache->fEntryHead);

	while (sPix != slim_pix_nil)
	{
		THTTPAuthEntry* psEntry = (THTTPAuthEntry*)TTree_LockItem(psTree, sPix);
		strText.Format("Host = %s, Port = %d, Target = %s",
			(char*)TFixedString_Lock(THTTPAuthEntry_Host(psEntry)),
			THTTPAuthEntry_Port(psEntry),
			GetAuthTargetName(THTTPAuthEntry_Target(psEntry)));
		TFixedString_Unlock(THTTPAuthEntry_Host(psEntry));
		TTree_UnlockItem(psTree, sPix);

		insert.hParent= NULL;
		insert.hInsertAfter = hItem;
		insert.item.mask = TVIF_TEXT|TVIF_STATE;
		insert.item.state = insert.item.stateMask = TVIS_BOLD|TVIS_EXPANDED;
		insert.item.pszText = (char*)(LPCSTR)strText;

		hItem = m_treeAuth.InsertItem(&insert);

		DumpAuthInfos(psAuthCache, sPix, hItem);

		sPix = TTree_Next(psTree, sPix);
	}
}

void CHTTPTestDialog::DumpAuthCache(THTTPAuthCache* psAuthCache)
{
	m_treeAuth.SetRedraw(FALSE);
	m_treeAuth.DeleteAllItems();
	DumpAuthEntries(psAuthCache);
	m_treeAuth.SetRedraw(TRUE);
}
