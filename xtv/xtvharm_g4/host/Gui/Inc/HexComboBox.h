#if !defined(AFX_HEXCOMBOBOX_H__DF211C4F_86A6_4976_AC7F_51016CEE2486__INCLUDED_)
#define AFX_HEXCOMBOBOX_H__DF211C4F_86A6_4976_AC7F_51016CEE2486__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// HexComboBox.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CHexComboBox window

class CHexComboBox : public CComboBox
{
// Construction
public:
	CHexComboBox();

// Attributes
public:

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHexComboBox)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	//}}AFX_VIRTUAL

// Implementation
public:
	int SetRegistryKey(CHarmRegistry::HarmRegistryKey key);
	virtual ~CHexComboBox();
	BOOL LimitText(int nMaxChars);
	int GetTextLimit(void);
    int GetBuffer(char *buffer,int maxLength);
	int SetBuffer(char *buffer,int lengthBytes);
	
	
	// Generated message map functions
protected:
	//{{AFX_MSG(CHexComboBox)
	afx_msg void OnDropdown();
	afx_msg void OnKillfocus();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()

private:
	CHarmRegistry::HarmRegistryKey m_RegistryKey;
	int m_MaxLength;

private:
	bool IsHexConvertableText(LPTSTR _text);
	char TextToVal(char c_txt);
	char ValToText(char c_val);
};	

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_HEXCOMBOBOX_H__DF211C4F_86A6_4976_AC7F_51016CEE2486__INCLUDED_)
