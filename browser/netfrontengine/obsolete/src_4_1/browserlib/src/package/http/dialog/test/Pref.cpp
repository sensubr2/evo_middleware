/*
	Pref.cpp
	Copyright(c) 1996- ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  Pref.cpp
///
/// @brief  Implementation of CPref.
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include "stdafx.h"
#include "Pref.h"

CPref::CPref(LPCTSTR lpszProfileName /*=NULL*/)
	: m_strProfileName(lpszProfileName)
{
}

CPref::CPref(CPref& rPref)
{
	m_strProfileName = rPref.GetProfileName();
}

CPref::~CPref()
{
}

HKEY CPref::OpenRegistry(INT nRW)
{
	HKEY hKey;
	CString strRegKey;

	strRegKey = GetRegKey();
	if (m_strProfileName.GetLength() > 0)
	{
		strRegKey += _T("\\");
		strRegKey += m_strProfileName;
	}
	strRegKey += _T("\\");
	strRegKey += GetPrefix();

	LONG nResult;
	if (nRW == REG_READ)
	{
		nResult = RegOpenKeyEx(
					HKEY_CURRENT_USER, (LPCTSTR)strRegKey, 0, KEY_READ, &hKey);
	}
	else
	{
		nResult = RegCreateKeyEx(
					HKEY_CURRENT_USER, (LPCTSTR)strRegKey, 0, NULL, 
					REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);
	}

	return (nResult == ERROR_SUCCESS ? hKey : NULL);
}

void CPref::LoadBooleanItem(HKEY hKey, LPCTSTR lpszName, BOOL& rValue, BOOL bDefault)
{
	DWORD dwValue;
	DWORD dwLen = sizeof(dwValue);
	DWORD dwType;
	INT nResult;

	rValue = bDefault;

	if (hKey == NULL)
	{
		return;
	}

	nResult = RegQueryValueEx(hKey, lpszName, NULL, &dwType, (LPBYTE)&dwValue, &dwLen);

	if (nResult == ERROR_SUCCESS && dwType == REG_DWORD)
	{
		if (dwValue == 0)
		{
			rValue = FALSE;
		}
		else
		{
			rValue = TRUE;
		}
	}
}

void CPref::LoadIntegerItem(HKEY hKey, LPCTSTR lpszName, INT& rValue, INT nDefault)
{
	DWORD dwValue;
	DWORD dwLen = sizeof(dwValue);
	DWORD dwType;
	INT nResult;

	rValue = nDefault;

	if (hKey == NULL)
	{
		return;
	}

	nResult = RegQueryValueEx(hKey, lpszName, NULL, &dwType, (LPBYTE)&dwValue, &dwLen);

	if (nResult == ERROR_SUCCESS && dwType == REG_DWORD)
	{
		rValue = dwValue;
	}
}

void CPref::LoadEnumItem(HKEY hKey, LPCTSTR lpszName, INT& rValue, INT nDefault, const EnumInfo* pEnumInfo)
{
	CString strBuf;
	LPTSTR lpszBuf;
	DWORD nLen = 1024;
	DWORD dwType;
	INT nResult;

	rValue = nDefault;

	if (hKey == NULL)
	{
		return;
	}

	lpszBuf = strBuf.GetBuffer(nLen);
	nResult = RegQueryValueEx(hKey, lpszName, NULL, &dwType, (LPBYTE)lpszBuf, &nLen);
	strBuf.ReleaseBuffer();

	if (nResult != ERROR_SUCCESS || dwType != REG_SZ)
	{
		return;
	}

	for (int i = 0; pEnumInfo[i].m_lpszString != NULL; i++)
	{
		if (strBuf == pEnumInfo[i].m_lpszString)
		{
			rValue = pEnumInfo[i].m_nValue;
			break;
		}
	}
}

void CPref::LoadFlagItem(HKEY hKey, LPCTSTR lpszName, UINT& rValue, UINT nDefault, const FlagInfo* pFlagInfo)
{
	CString strBuf;
	LPTSTR lpszBuf;
	DWORD nLen = 1024;
	DWORD dwType;
	INT nResult;

	rValue = nDefault;

	if (hKey == NULL)
	{
		return;
	}

	lpszBuf = strBuf.GetBuffer(nLen);
	nResult = RegQueryValueEx(hKey, lpszName, NULL, &dwType, (LPBYTE)lpszBuf, &nLen);
	strBuf.ReleaseBuffer();

	if (nResult != ERROR_SUCCESS || dwType != REG_SZ)
	{
		return;
	}

	rValue = 0;

	for (int i = 0; pFlagInfo[i].m_lpszString != NULL; i++)
	{
		if (strBuf.Find(pFlagInfo[i].m_lpszString) >= 0)
		{
			rValue |= pFlagInfo[i].m_nValue;
		}
	}
}

void CPref::LoadStringItem(HKEY hKey, LPCTSTR lpszName, CString& rValue, LPCTSTR lpszDefault)
{
	LPTSTR lpszBuf;
	DWORD nLen = 1024;
	DWORD dwType;
	INT nResult;

	if (hKey != NULL)
	{
		lpszBuf = rValue.GetBuffer(nLen);
		nResult = RegQueryValueEx(hKey, lpszName, NULL, &dwType, (LPBYTE)lpszBuf, &nLen);
		rValue.ReleaseBuffer();
	}

	if (!(hKey != NULL && nResult == ERROR_SUCCESS && dwType == REG_SZ))
	{
		rValue = lpszDefault;
	}
}

void CPref::SaveBooleanItem(HKEY hKey, LPCTSTR lpszName, const BOOL bValue)
{
	INT nValue = (bValue ? 1 : 0);

	RegSetValueEx(hKey, lpszName, 0, REG_DWORD, (BYTE*)&nValue, sizeof(nValue));
}

void CPref::SaveIntegerItem(HKEY hKey, LPCTSTR lpszName, const INT nValue)
{
	RegSetValueEx(hKey, lpszName, 0, REG_DWORD, (BYTE*)&nValue, sizeof(nValue));
}

void CPref::SaveEnumItem(HKEY hKey, LPCTSTR lpszName, const INT nValue, const EnumInfo* pEnumInfo)
{
	CString strValue;

	for (int i = 0; pEnumInfo[i].m_lpszString != NULL; i++)
	{
		if (nValue == pEnumInfo[i].m_nValue)
		{
			strValue = pEnumInfo[i].m_lpszString;
			break;
		}
	}

	RegSetValueEx(hKey, lpszName, 0, REG_SZ, (BYTE*)(LPCTSTR)strValue, strValue.GetLength() + sizeof(TCHAR));
}

void CPref::SaveFlagItem(HKEY hKey, LPCTSTR lpszName, const UINT nValue, const FlagInfo* pFlagInfo)
{
	CString strValue;

	for (int i = 0; pFlagInfo[i].m_lpszString != NULL; i++)
	{
		if ((nValue & pFlagInfo[i].m_nValue) == pFlagInfo[i].m_nValue)
		{
			strValue += pFlagInfo[i].m_lpszString;
			strValue += _T(" ");
		}
	}

	// Remove the last space if exists.
	strValue.TrimRight();

	RegSetValueEx(hKey, lpszName, 0, REG_SZ, (BYTE*)(LPCTSTR)strValue, strValue.GetLength() + sizeof(TCHAR));
}

void CPref::SaveStringItem(HKEY hKey, LPCTSTR lpszName, const CString& rValue)
{
	RegSetValueEx(hKey, lpszName, 0, REG_SZ, (BYTE*)(LPCTSTR)rValue, rValue.GetLength() + sizeof(TCHAR));
}

