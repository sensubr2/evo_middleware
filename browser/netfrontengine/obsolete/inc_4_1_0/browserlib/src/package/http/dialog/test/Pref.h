/*
	Pref.h
	Copyright(c) 1996- ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  Pref.h
///
/// @brief  Implementation of CPref.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#ifndef SLIM_PKG_PREF_H
#define SLIM_PKG_PREF_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CPrefDialog;

/// @brief  Base class of browser preference.
class CPref : public CObject
{
protected:
	enum
	{
		REG_READ,
		REG_WRITE
	};

private:
	CString m_strProfileName;

public:
	struct EnumInfo
	{
		INT m_nValue;
		LPCTSTR m_lpszString;
	};

	struct FlagInfo
	{
		UINT m_nValue;
		LPCTSTR m_lpszString;
	};

public:
	CPref(LPCTSTR lpszProfileName = NULL);
	CPref(CPref& rPref);
	virtual ~CPref();
	virtual LPCTSTR GetRegKey() = 0;
	virtual LPCTSTR GetPrefix() = 0;
	virtual void SaveItems() = 0;
	virtual CPref* Clone() = 0;
	virtual void Set(CPref* pPref) = 0;
	virtual void InsertItemsToDialog(CPrefDialog* pDialog) = 0;
	virtual void ReadItemsFromDialog(CPrefDialog* pDialog) = 0;
	virtual BOOL IsRestartNeeded(CPref* pPref) const = 0;

protected:
	inline LPCTSTR GetProfileName() const { return (LPCTSTR)m_strProfileName; }
	HKEY OpenRegistry(INT nRW);
	inline CloseRegistry(HKEY hKey) { RegCloseKey(hKey); }
	static void CloseStorage();
	static void LoadBooleanItem(HKEY hKey, LPCTSTR lpszName, BOOL& rValue, BOOL bDefault);
	static void LoadIntegerItem(HKEY hKey, LPCTSTR lpszName, INT& rValue, INT nDefault);
	static void LoadEnumItem(HKEY hKey, LPCTSTR lpszName, INT& rValue, INT nDefault, const EnumInfo* pInfo);
	static void LoadFlagItem(HKEY hKey, LPCTSTR lpszName, UINT& rValue, UINT nDefault, const FlagInfo* pInfo);
	static void LoadStringItem(HKEY hKey, LPCTSTR lpszName, CString& rValue, LPCTSTR lpszDefault);
	static void SaveBooleanItem(HKEY hKey, LPCTSTR lpszName, const BOOL rValue);
	static void SaveIntegerItem(HKEY hKey, LPCTSTR lpszName, const INT rValue);
	static void SaveEnumItem(HKEY hKey, LPCTSTR lpszName, const INT rValue, const EnumInfo* pInfo);
	static void SaveFlagItem(HKEY hKey, LPCTSTR lpszName, const UINT rValue, const FlagInfo* pInfo);
	static void SaveStringItem(HKEY hKey, LPCTSTR lpszName, const CString& rValue);
};

#endif // SLIM_PKG_PREF_H
