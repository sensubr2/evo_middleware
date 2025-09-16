#if !defined(AFX_CATALOGITEMPROPS_H__801EC73C_10ED_464C_B7F9_18A465DDA201__INCLUDED_)
#define AFX_CATALOGITEMPROPS_H__801EC73C_10ED_464C_B7F9_18A465DDA201__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// catalogitemprops.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CCatalogItemProps dialog

class CCatalogItemProps : public CDialog
{
// Construction
public:
	CCatalogItemProps(CWnd* pParent = NULL); 
	CCatalogItemProps(XPROGHANDLE ProgHandle, CWnd* pParent = NULL);   // standard constructor
	BOOL OnInitDialog(void);
	bool CCatalogItemProps::writeFromFile ( CComboBox* combo, char* file_name );

// Dialog Data
	//{{AFX_DATA(CCatalogItemProps)
	enum { IDD = IDD_CTALOGITEMPROP };
	CComboBox	m_PropertyList;
	CString	m_Value;
	CString	m_Property_type;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CCatalogItemProps)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	void SaveTime(CString Val, int prop);
	CString GetTime(int prop);
	XSTATUS SaveUNum(CString Val, int prop);
	XSTATUS SaveNum(CString Val, int prop);
	XSTATUS SaveData(CString Val, int prop);
	XSTATUS SaveChar(CString Val, int prop);
	XSTATUS SaveBool(CString Val, int prop);
	XSTATUS SaveString(CString Val, int prop);
	XSTATUS SaveShort(CString Val, int prop);
	XPROGHANDLE m_ProgHandle;
	CString GetData(int prop);
	CString GetChar(int prop);
	CString GetShort(int prop);
	CString GetUShort(int prop);
	CString GetUNum(int prop);
	CString GetString(int prop);
	CString GetBool(int prop);
	CString GetNum(int prop);
	CString GetPrivateData(void);
	BOOL m_Changed;
	CString UpdateValue(int prop);
	XSTATUS SaveValue(int prop);
	E_XCATALOG_PROP GetPropCode(int prop_index);
	CString GetLocator(int prop);
   
   char* GetPropName(int prop_index);
   bool writeFromFile(char* file_name, char* name);
	// Generated message map functions
	//{{AFX_MSG(CCatalogItemProps)
	afx_msg void OnSelchangeProperty();
	afx_msg void OnSave();
	afx_msg void OnChangeValue();
	virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:

	XCATHANDLE		m_CatHandle;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CATALOGITEMPROPS_H__801EC73C_10ED_464C_B7F9_18A465DDA201__INCLUDED_)
