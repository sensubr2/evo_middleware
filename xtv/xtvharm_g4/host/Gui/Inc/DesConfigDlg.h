#if !defined(AFX_DESCONFIGDLG_H__F38D3A43_B2CD_11D6_BA20_00D0B7172C57__INCLUDED_)
#define AFX_DESCONFIGDLG_H__F38D3A43_B2CD_11D6_BA20_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DesConfigDlg.h : header file
//
#include "PCDesTest.h"

typedef enum des_init_state
{
	DES_NOT_INITIALIZED			=1,
	DES_INITIALIZED				=2,
	DES_WRONG_INITIALIZATION	=4
}DES_INIT_STATE;

struct desInf
{
	BOOL isActivate;
	char baseKey[4];
	char lastReadKey[8];
	char lastWriteKey[8];
	int	 isDesInit;	
	char c_des_encryption_block_size[20];
};


/////////////////////////////////////////////////////////////////////////////
// CDesConfigDlg dialog

class CDesConfigDlg : public CDialog
{
// Construction

	desInf *parent_des_inf;
public:
	CDesConfigDlg(CWnd* pParent = NULL);   // standard constructor

	void SetParentDesInfPtr(desInf *_parent_des_inf);
	void Silent();

// Dialog Data
	//{{AFX_DATA(CDesConfigDlg)
	enum { IDD = IDD_DLG_DES_CONF };
	CButton	m_button_init_des;
	CButton	m_stat_des_init_grp;
	CStatic	m_stat_des_init;
	CEdit	m_edit_des_blk_size;
	CButton	m_btn_activate;
	CComboBox	m_cmb_write_key;
	CComboBox	m_cmb_read_key;
	CComboBox	m_cmb_base_key;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDesConfigDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	int IsBaseKeyExist(char *_baseKey);
	int IsRWKeyExist(char *_rwKey);
	void AddBaseKey(char *_baseKey);
	void AddRWKey(char *_rwKey);
	BOOL SetKeyAsStr(char *inKey,char *outStr,int key_size);
	BOOL GetKeyFromStr(char *outKey,char *inStr,int key_size);
	BOOL UpdateRWCmb(char *_baseKey);

	// Generated message map functions
	//{{AFX_MSG(CDesConfigDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeCmbDesBaseKey();
	virtual void OnCancel();
	virtual void OnOK();
	afx_msg void OnButtonInitDes();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DESCONFIGDLG_H__F38D3A43_B2CD_11D6_BA20_00D0B7172C57__INCLUDED_)
