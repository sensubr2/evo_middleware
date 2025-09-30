/*
	PrefDialog.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  PrefDialog.cpp
///
/// @brief  Implementation of CPrefDialog.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include "stdafx.h"
#include "resource.h"
#include "Pref.h"
#include "PrefDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/// @brief  Input dialog for integer preference item.
class CPrefIntegerItemDialog : public CDialog
{
// Construction
public:
	CPrefIntegerItemDialog(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CPrefIntegerItemDialog)
	enum { IDD = IDD_DIALOG_PREF_INTEGER_ITEM };
	int		m_nValue;
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPrefIntegerItemDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CPrefIntegerItemDialog)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CPrefIntegerItemDialog, CDialog)
	//{{AFX_MSG_MAP(CPrefIntegerItemDialog)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

CPrefIntegerItemDialog::CPrefIntegerItemDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CPrefIntegerItemDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CPrefIntegerItemDialog)
	m_nValue = 0;
	//}}AFX_DATA_INIT
}

void CPrefIntegerItemDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPrefIntegerItemDialog)
	DDX_Text(pDX, IDC_EDIT_VALUE, m_nValue);
	//}}AFX_DATA_MAP
}

///////////////////////////////////////////////////////////////////////////////////////////////////

/// @brief  Input dialog for enum preference item.
class CPrefEnumItemDialog : public CDialog
{
private:
	CPref::EnumInfo* m_pInfo;

// Construction
public:
	CPrefEnumItemDialog(CPref::EnumInfo* pInfo, CWnd* pParent = NULL);

// Dialog Data
	//{{AFX_DATA(CPrefEnumItemDialog)
	enum { IDD = IDD_DIALOG_PREF_ENUM_ITEM };
	CString	m_strValue;
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPrefEnumItemDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CPrefEnumItemDialog)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CPrefEnumItemDialog, CDialog)
	//{{AFX_MSG_MAP(CPrefEnumItemDialog)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

CPrefEnumItemDialog::CPrefEnumItemDialog(CPref::EnumInfo* pInfo, CWnd* pParent /*=NULL*/)
	: CDialog(CPrefEnumItemDialog::IDD, pParent)
{
	m_pInfo = pInfo;

	//{{AFX_DATA_INIT(CPrefEnumItemDialog)
	m_strValue = _T("");
	//}}AFX_DATA_INIT
}

void CPrefEnumItemDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPrefEnumItemDialog)
	DDX_LBString(pDX, IDC_LIST_VALUE, m_strValue);
	//}}AFX_DATA_MAP
}

BOOL CPrefEnumItemDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();

	CListBox* pList = (CListBox*)GetDlgItem(IDC_LIST_VALUE);
	for (int i = 0; m_pInfo[i].m_lpszString != NULL; i++)
	{
		pList->AddString(m_pInfo[i].m_lpszString);
	}

	pList->SelectString(-1, m_strValue);
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

///////////////////////////////////////////////////////////////////////////////////////////////////

/// @brief  Input dialog for flag preference item.
class CPrefFlagItemDialog : public CDialog
{
private:
	CPref::FlagInfo* m_pInfo;

// Construction
public:
	CString m_strValue;
	CPrefFlagItemDialog(CPref::FlagInfo* pInfo, CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CPrefFlagItemDialog)
	enum { IDD = IDD_DIALOG_PREF_FLAG_ITEM };
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPrefFlagItemDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CPrefFlagItemDialog)
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CPrefFlagItemDialog, CDialog)
	//{{AFX_MSG_MAP(CPrefFlagItemDialog)
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

CPrefFlagItemDialog::CPrefFlagItemDialog(CPref::FlagInfo* pInfo, CWnd* pParent /*=NULL*/)
	: CDialog(CPrefFlagItemDialog::IDD, pParent)
{
	m_pInfo = pInfo;

	//{{AFX_DATA_INIT(CPrefFlagItemDialog)
	//}}AFX_DATA_INIT
}

void CPrefFlagItemDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPrefFlagItemDialog)
	//}}AFX_DATA_MAP
}

BOOL CPrefFlagItemDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();

	CListBox* pList = (CListBox*)GetDlgItem(IDC_LIST_VALUE);
	for (int i = 0; m_pInfo[i].m_lpszString != NULL; i++)
	{
		int iIndex = pList->AddString(m_pInfo[i].m_lpszString);
		if (iIndex >= 0)
		{
			if (m_strValue.Find(m_pInfo[i].m_lpszString) >= 0)
			{
				pList->SetSel(iIndex);
			}
		}
	}
	pList->SetCaretIndex(0);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CPrefFlagItemDialog::OnDestroy() 
{
	CString strText;

	CDialog::OnDestroy();

	m_strValue = "";

	CListBox* pList = (CListBox*)GetDlgItem(IDC_LIST_VALUE);
	int nSelected = pList->GetSelCount();
	INT* pItemList = new INT[nSelected];
	pList->GetSelItems(nSelected, pItemList);
	for (int i = 0; i < nSelected; i++)
	{
		pList->GetText(pItemList[i], strText);
		m_strValue += strText;
		m_strValue += _T(" ");
	}
	m_strValue.TrimRight();
	delete [] pItemList;
}

///////////////////////////////////////////////////////////////////////////////////////////////////

/// @brief  Input dialog for string preference item.
class CPrefStringItemDialog : public CDialog
{
// Construction
public:
	CPrefStringItemDialog(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CPrefStringItemDialog)
	enum { IDD = IDD_DIALOG_PREF_STRING_ITEM };
	CString	m_strValue;
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPrefStringItemDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CPrefStringItemDialog)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CPrefStringItemDialog, CDialog)
	//{{AFX_MSG_MAP(CPrefStringItemDialog)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

CPrefStringItemDialog::CPrefStringItemDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CPrefStringItemDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CPrefStringItemDialog)
	m_strValue = _T("");
	//}}AFX_DATA_INIT
}

void CPrefStringItemDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPrefStringItemDialog)
	DDX_Text(pDX, IDC_EDIT_VALUE, m_strValue);
	//}}AFX_DATA_MAP
}

///////////////////////////////////////////////////////////////////////////////////////////////////

CTypedPtrMap<CMapStringToPtr, CString, CPref*> CPrefDialog::g_PrefCollection;

BEGIN_MESSAGE_MAP(CPrefDialog, CDialog)
	//{{AFX_MSG_MAP(CPrefDialog)
	ON_WM_DESTROY()
	ON_WM_TIMER()
	ON_EN_CHANGE(IDC_EDIT_FILTER, OnChangeFilterEdit)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_PREF, OnDoubleClickPrefList)
	ON_NOTIFY(NM_SETFOCUS, IDC_LIST_PREF, OnSetFocusPrefList)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CPrefDialog::RegisterPref(CPref* pPref)
{
	// This function throws CMemoryException exception if there is no 
	// sufficient memory.
	g_PrefCollection.SetAt(pPref->GetPrefix(), pPref);
}

void CPrefDialog::UnregisterPref(CPref* pPref)
{
	g_PrefCollection.RemoveKey(pPref->GetPrefix());
}

CPrefDialog::CPrefDialog(CWnd* pParent /*=NULL*/)
	: CDialog(IDD_DIALOG_PREF, pParent)
{
	//{{AFX_DATA_INIT(CPrefDialog)
	//}}AFX_DATA_INIT
}

void CPrefDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPrefDialog)
	DDX_Control(pDX, IDC_EDIT_FILTER, m_editFilter);
	DDX_Control(pDX, IDC_LIST_PREF, m_listPref);
	//}}AFX_DATA_MAP
}

int CPrefDialog::InsertItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, LPCTSTR lpszType, LPCTSTR lpszValue)
{
	CString strName;
	strName.Format("%s.%s", lpszPrefix, lpszName);

	CString strFilterText;
	m_editFilter.GetWindowText(strFilterText);

	if (strFilterText.GetLength() > 0)
	{
		// case insensitive matching.
		CString tmpName(strName);
		tmpName.MakeLower();
		strFilterText.MakeLower();
		if (tmpName.Find(strFilterText) < 0)
		{
			return -1;
		}
	}

	LVITEM item;

	item.mask = 0;
	item.iItem = 0;
	item.iSubItem = 0;
	item.state = 0;
	item.stateMask = 0;

	item.mask = LVIF_TEXT;
	item.pszText = (char*)(LPCTSTR)strName;
	int nItem = m_listPref.InsertItem(&item);

	if (nItem < 0)
	{
		return -1;
	}

	m_listPref.SetItemText(nItem, 1, lpszType);
	m_listPref.SetItemText(nItem, 2, lpszValue);

	return nItem;
}

BOOL CPrefDialog::ReadItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, CString& strValue)
{
	CString strName;
	strName.Format("%s.%s", lpszPrefix, lpszName);

	LVFINDINFO info;

	info.flags = LVFI_STRING;
	info.psz = (LPCTSTR)strName;

	int iItem = m_listPref.FindItem(&info);

	if (iItem < 0)
	{
		return FALSE;
	}

	strValue = m_listPref.GetItemText(iItem, 2);

	return TRUE;
}

void CPrefDialog::InsertBooleanItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const BOOL bValue)
{
	LPCTSTR lpszValue = (bValue ? _T("true") : _T("false"));
	InsertItem(lpszPrefix, lpszName, _T("Boolean"), lpszValue);
}

void CPrefDialog::InsertIntegerItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const INT nValue)
{
	CString strValue;
	strValue.Format("%d", nValue);
	InsertItem(lpszPrefix, lpszName, _T("Integer"), (LPCTSTR)strValue);
}

void CPrefDialog::InsertEnumItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, 
										const INT nValue, const CPref::EnumInfo* pInfo)
{
	CString strValue;
	for (int i = 0; pInfo[i].m_lpszString != NULL; i++)
	{
		if (nValue == pInfo[i].m_nValue)
		{
			strValue = pInfo[i].m_lpszString;
			break;
		}
	}
	int nItem = InsertItem(lpszPrefix, lpszName, _T("Enum"), (LPCTSTR)strValue);
	if (nItem >= 0)
	{
		m_listPref.SetItemData(nItem, (DWORD)pInfo);
	}
}

void CPrefDialog::InsertFlagItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, 
										const UINT nValue, const CPref::FlagInfo* pInfo)
{
	CString strValue;
	for (int i = 0; pInfo[i].m_lpszString != NULL; i++)
	{
		if ((nValue & pInfo[i].m_nValue) == pInfo[i].m_nValue)
		{
			strValue += pInfo[i].m_lpszString;
			strValue += _T(" ");
		}
	}
	strValue.TrimRight();
	if (strValue.IsEmpty())
	{
		strValue = _T("\"None\"");
	}
	int nItem = InsertItem(lpszPrefix, lpszName, _T("Flag"), (LPCTSTR)strValue);
	if (nItem >= 0)
	{
		m_listPref.SetItemData(nItem, (DWORD)pInfo);
	}
}

void CPrefDialog::InsertStringItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const CString& rValue)
{
	InsertItem(lpszPrefix, lpszName, _T("String"), (LPCTSTR)rValue);
}

void CPrefDialog::ReadBooleanItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, BOOL& rValue)
{
	CString strValue;
	if (!ReadItem(lpszPrefix, lpszName, strValue))
	{
		return;
	}

	if (strValue == _T("true"))
	{
		rValue = TRUE;
	}
	else
	{
		rValue = FALSE;
	}
}

void CPrefDialog::ReadIntegerItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, INT& rValue)
{
	CString strValue;
	if (ReadItem(lpszPrefix, lpszName, strValue))
	{
		rValue = atoi((char*)(LPCTSTR)strValue);
	}
}

void CPrefDialog::ReadEnumItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, 
									  INT& rValue, const CPref::EnumInfo* pInfo)
{
	CString strValue;
	if (!ReadItem(lpszPrefix, lpszName, strValue))
	{
		return;
	}

	for (int i = 0; pInfo[i].m_lpszString != NULL; i++)
	{
		if (strValue == pInfo[i].m_lpszString)
		{
			rValue = pInfo[i].m_nValue;
			break;
		}
	}
}

void CPrefDialog::ReadFlagItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, 
									  UINT& rValue, const CPref::FlagInfo* pInfo)
{
	CString strValue;
	if (!ReadItem(lpszPrefix, lpszName, strValue))
	{
		return;
	}

	rValue = 0;

	for (int i = 0; pInfo[i].m_lpszString != NULL; i++)
	{
		if (strValue.Find(pInfo[i].m_lpszString) >= 0)
		{
			rValue |= pInfo[i].m_nValue;
		}
	}
}

void CPrefDialog::ReadStringItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, CString& rValue)
{
	ReadItem(lpszPrefix, lpszName, rValue);
}

void CPrefDialog::DoFilterPref()
{
	POSITION pos;
	CString strKey;
	CPref* pPref;

	pos = m_PrefCollection.GetStartPosition();
	while (pos != NULL)
	{
		m_PrefCollection.GetNextAssoc(pos, strKey, pPref);
		pPref->ReadItemsFromDialog(this);
	}

	m_listPref.DeleteAllItems();

	pos = m_PrefCollection.GetStartPosition();
	while (pos != NULL)
	{
		m_PrefCollection.GetNextAssoc(pos, strKey, pPref);
		pPref->InsertItemsToDialog(this);
	}
}

BOOL CPrefDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();

	m_listPref.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	m_listPref.InsertColumn(0, _T("Name"), LVCFMT_LEFT, 150);
	m_listPref.InsertColumn(1, _T("Type"), LVCFMT_LEFT, 80);
	m_listPref.InsertColumn(2, _T("Value"), LVCFMT_LEFT, 200);

	POSITION pos = m_PrefCollection.GetStartPosition();
	while (pos != NULL)
	{
		CString strKey;
		CPref* pPref;
		m_PrefCollection.GetNextAssoc(pos, strKey, pPref);
		pPref->InsertItemsToDialog(this);
	}

	int nItem = m_listPref.GetTopIndex();
	if (nItem >= 0)
	{
		m_listPref.SetItemState(nItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
	}

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CPrefDialog::OnDestroy() 
{
	POSITION pos;
	CString strKey;
	CPref* pPref;

	pos = m_PrefCollection.GetStartPosition();
	while (pos != NULL)
	{
		m_PrefCollection.GetNextAssoc(pos, strKey, pPref);
		pPref->ReadItemsFromDialog(this);
	}

	CDialog::OnDestroy();
}

int CPrefDialog::DoModal() 
{
	POSITION pos;
	CString strKey;
	CPref* pPref;
	CPref* pNewPref;

	pos = g_PrefCollection.GetStartPosition();
	while (pos != NULL)
	{
		g_PrefCollection.GetNextAssoc(pos, strKey, pPref);
		pNewPref = pPref->Clone();
		m_PrefCollection.SetAt(strKey, pNewPref);
	}

	int nResult = CDialog::DoModal();

	BOOL bNeedRestart = FALSE;

	pos = m_PrefCollection.GetStartPosition();
	while (pos != NULL)
	{
		m_PrefCollection.GetNextAssoc(pos, strKey, pNewPref);
		if (nResult == IDOK && g_PrefCollection.Lookup(strKey, pPref))
		{
			bNeedRestart = bNeedRestart || pPref->IsRestartNeeded(pNewPref);
			pPref->Set(pNewPref);
			pPref->SaveItems();
		}
		delete pNewPref;
	}
	m_PrefCollection.RemoveAll();

	return nResult;
}

/// @note  To get VK_ENTER, we have to override CDialog::OnOK().
///        If you don't override it, VK_ENTER is handled by the dialog
///        so you never get VK_ENTER.
void CPrefDialog::OnOK()
{
	CWnd* wnd = GetFocus();

	if (wnd->m_hWnd == m_listPref.m_hWnd)
	{
		// ENTER on the pref list
		DoModalEditDialog(m_listPref.GetSelectionMark());
		return;
	}

	if (wnd->m_hWnd == m_editFilter.m_hWnd)
	{
		// ENTER on the filter edit box
		DoFilterPref();
		KillTimer(FILTER_TIMER_ID);
		return;
	}

	CDialog::OnOK();
}

void CPrefDialog::OnChangeFilterEdit() 
{
	KillTimer(FILTER_TIMER_ID);
	SetTimer(FILTER_TIMER_ID, 1000, NULL);
}

void CPrefDialog::OnTimer(UINT nIDEvent) 
{
	DoFilterPref();

	CDialog::OnTimer(nIDEvent);

	// It's one shut timer.
	KillTimer(nIDEvent);
}

void CPrefDialog::DoModalEditDialog(int nItem)
{
	CString strType;
	CString strValue;
	strType = m_listPref.GetItemText(nItem, 1);

	if (strType.CompareNoCase(_T("boolean")) == 0)
	{
		strValue = m_listPref.GetItemText(nItem, 2);
		if (strValue.CompareNoCase(_T("true")) == 0)
		{
			m_listPref.SetItemText(nItem, 2, _T("false"));
		}
		else
		{
			m_listPref.SetItemText(nItem, 2, _T("true"));
		}
	}
	else if (strType.CompareNoCase(_T("integer")) == 0)
	{
		CPrefIntegerItemDialog dlg;
		strValue = m_listPref.GetItemText(nItem, 2);
		dlg.m_nValue = atoi((char*)(LPCTSTR)strValue);
		if (dlg.DoModal() == IDOK)
		{
			strValue.Format("%d", dlg.m_nValue);
			m_listPref.SetItemText(nItem, 2, strValue);
		}
	}
	else if (strType.CompareNoCase(_T("enum")) == 0)
	{
		CPref::EnumInfo* pInfo = (CPref::EnumInfo*)m_listPref.GetItemData(nItem);
		CPrefEnumItemDialog dlg(pInfo);
		dlg.m_strValue = m_listPref.GetItemText(nItem, 2);
		if (dlg.DoModal() == IDOK)
		{
			m_listPref.SetItemText(nItem, 2, dlg.m_strValue);
		}
	}
	else if (strType.CompareNoCase(_T("flag")) == 0)
	{
		CPref::FlagInfo* pInfo = (CPref::FlagInfo*)m_listPref.GetItemData(nItem);
		CPrefFlagItemDialog dlg(pInfo);
		dlg.m_strValue = m_listPref.GetItemText(nItem, 2);
		if (dlg.DoModal() == IDOK)
		{
			m_listPref.SetItemText(nItem, 2, dlg.m_strValue);
		}
	}
	else if (strType.CompareNoCase(_T("string")) == 0)
	{
		CPrefStringItemDialog dlg;
		dlg.m_strValue = m_listPref.GetItemText(nItem, 2);
		if (dlg.DoModal() == IDOK)
		{
			m_listPref.SetItemText(nItem, 2, dlg.m_strValue);
		}
	}
	else if (strType.CompareNoCase(_T("file")) == 0)
	{
	}
}

void CPrefDialog::OnDoubleClickPrefList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LPNMITEMACTIVATE pActivate = (LPNMITEMACTIVATE)pNMHDR;

	DoModalEditDialog(pActivate->iItem);

	pResult = 0;
}

void CPrefDialog::OnSetFocusPrefList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	*pResult = 0;

	if (m_listPref.GetSelectionMark() >= 0)
	{
		return;
	}

	int nItem = m_listPref.GetTopIndex();
	if (nItem < 0)
	{
		return;
	}

	m_listPref.SetItemState(nItem, LVIS_FOCUSED | LVIS_SELECTED, LVIS_FOCUSED | LVIS_SELECTED);
}
