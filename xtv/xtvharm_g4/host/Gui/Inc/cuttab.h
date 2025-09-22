#if !defined(AFX_CUTTAB_H__FBDCA9BB_0021_415D_A0E2_722600CA3055__INCLUDED_)
#define AFX_CUTTAB_H__FBDCA9BB_0021_415D_A0E2_722600CA3055__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// cuttab.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CutTab dialog

class CutTab : public CPropertyPage
{
	DECLARE_DYNCREATE(CutTab)

private:
	static void ltoc(XULONG in, XUCHAR *out);
	static void stoc(XUSHORT in, XUCHAR *out);

// Construction
public:
	CutTab();
	~CutTab();
    static DWORD WINAPI ThreadCutFunc(PVOID p);
	static DWORD WINAPI ThreadCutFuncSlave(PVOID p);
	static DWORD WINAPI ThreadDivideFunc(PVOID p);
	static DWORD WINAPI ThreadDivideFuncSlave(PVOID p);

// Dialog Data
	//{{AFX_DATA(CutTab)
	enum { IDD = IDD_DIALOG_CUT };
	CButton	    m_auto_check_box_control;
	CButton     m_auto_slave_check_box_control;
	CButton     m_auto_divide_check_box_control;
	CButton     m_auto_divide_slave_check_box_control;
	
	CButton		m_btn_cut;
	CButton		m_btn_cut_slave;
	CButton		m_btn_divide;
	CButton		m_btn_divide_slave;
	
	CButton		m_btn_reset;
	CButton		m_btn_duration;
	
	CString		m_edit_base_dir_name_cut;
	CString		m_edit_base_dir_name_cut_slave;
	CString		m_edit_base_dir_name_divide;
	CString		m_edit_base_dir_name_divide_slave;
	
	CString		m_edit_new_dir_name;
	CString		m_edit_new_dir_name_slave;

	CString		m_edit_base_dir_name_time_base;
	CString		m_edit_base_dir_name_duration;
	
	DWORD		m_edit_elapse_btw_cut;
	DWORD		m_edit_elapse_btw_cut_slave;
	DWORD		m_edit_elapse_btw_divide;
	DWORD		m_edit_elapse_btw_divide_slave;
	
	DWORD       m_edit_cutTimeOffset;
	DWORD       m_edit_cutSlaveTimeOffset;
	DWORD       m_edit_divideTimeOffset;
	DWORD       m_edit_divideSlaveTimeOffset;

	DWORD       m_edit_autoTimeOffsetOnce;
	DWORD       m_edit_autoSlaveTimeOffsetOnce;
	DWORD       m_edit_autoDivideTimeOffsetOnce;
	DWORD       m_edit_autoSlaveDivideTimeOffsetOnce;
	
	DWORD       m_edit_baseCutTimeOffset;
	DWORD       m_edit_baseCutSlaveTimeOffset;
	DWORD       m_edit_baseDivideTimeOffset;
	DWORD       m_edit_baseDivideSlaveTimeOffset;

	BOOL        m_btn_automatic;
	BOOL        m_btn_automatic_slave;
	BOOL        m_btn_automatic_divide;
	BOOL        m_btn_automatic_divide_slave;

	BOOL        m_automatic_cut_flag;
	BOOL        m_automatic_slave_cut_flag;
	BOOL        m_automatic_divide_flag;
	BOOL        m_automatic_slave_divide_flag;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CutTab)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	void EnableAutoDivideSlaveSection();
	void DisableAutoDivideSlaveSection();
	void EnableAutoDivideSection();
	void DisableAutoDivideSection();
	void EnableAutoCutSlaveSection();
	void DisableAutoCutSlaveSection();
	bool CheckAutoSectionInput(CString str);
	void DisableAutoCutSection();
	void EnableAutoCutSection();
	// Generated message map functions
	//{{AFX_MSG(CutTab)
	afx_msg void OnCutButton();
	afx_msg void OnDivideButton();
	afx_msg void OnCheckAutomatic();
	afx_msg void OnResetButton();
	afx_msg void OnDurationButton();
	afx_msg void OnCutButtonSlave();
	afx_msg void OnCheckAutomaticSlave();
	afx_msg void OnCheckAutomaticDivide();
	afx_msg void OnDivideButtonSlave();
	afx_msg void OnCheckAutomaticDivideSlave();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CUTTAB_H__FBDCA9BB_0021_415D_A0E2_722600CA3055__INCLUDED_)
