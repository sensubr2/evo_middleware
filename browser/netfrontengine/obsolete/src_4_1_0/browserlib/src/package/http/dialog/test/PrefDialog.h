/*
	PrefDialog.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  PrefDialog.h
///
/// @brief  Interface of CPrefDialog.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#ifndef SLIM_PKG_PREFDIALOG_H
#define SLIM_PKG_PREFDIALOG_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Pref.h"

class CPref;

/// @brief  Browser preference dialog class.
class CPrefDialog : public CDialog
{
private:
	enum { FILTER_TIMER_ID = 1 };

private:
	static CTypedPtrMap<CMapStringToPtr, CString, CPref*> g_PrefCollection;

private:
	CTypedPtrMap<CMapStringToPtr, CString, CPref*> m_PrefCollection;

public:
	static void RegisterPref(CPref* pPref);
	static void UnregisterPref(CPref* pPref);

// Construction
public:
	CPrefDialog(CWnd* pParent = NULL);   // standard constructor
	void InsertIntegerItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const INT nValue);
	void InsertBooleanItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const BOOL bValue);
	void InsertEnumItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const INT nValue, const CPref::EnumInfo* pInfo);
	void InsertFlagItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const UINT nValue, const CPref::FlagInfo* pInfo);
	void InsertStringItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, const CString& rValue);
	void ReadIntegerItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, INT& rValue);
	void ReadBooleanItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, BOOL& rValue);
	void ReadEnumItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, INT& rValue, const CPref::EnumInfo* pInfo);
	void ReadFlagItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, UINT& rValue, const CPref::FlagInfo* pInfo);
	void ReadStringItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, CString& rValue);

// Dialog Data
	//{{AFX_DATA(CPrefDialog)
	CEdit	m_editFilter;
	CListCtrl	m_listPref;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPrefDialog)
	public:
	virtual int DoModal();
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	protected:
	virtual void OnOK();
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CPrefDialog)
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnChangeFilterEdit();
	afx_msg void OnDoubleClickPrefList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSetFocusPrefList(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	int InsertItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, LPCTSTR lpszType, LPCTSTR lpszValue);
	BOOL ReadItem(LPCTSTR lpszPrefix, LPCTSTR lpszName, CString& strValue);
	void DoFilterPref();
	void DoModalEditDialog(int nItem);
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // SLIM_PKG_PREFDIALOG_H
