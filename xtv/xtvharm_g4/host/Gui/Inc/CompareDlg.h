#if !defined(AFX_COMPAREDLG_H__D13491F6_4CE7_11D5_B9B0_00D0B7172C57__INCLUDED_)
#define AFX_COMPAREDLG_H__D13491F6_4CE7_11D5_B9B0_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// CompareDlg.h : header file
//
#include "CheckFilePropDlg.h"
/////////////////////////////////////////////////////////////////////////////
// CCompareDlg dialog

class CCompareDlg : public CPropertyPage
{
	DECLARE_DYNCREATE(CCompareDlg)

// Construction
public:
	CCompareDlg();
	~CCompareDlg();

// Dialog Data
	//{{AFX_DATA(CCompareDlg)
	enum { IDD = IDD_DLG_COMPARE };
	CButton	m_static_right;
	CButton	m_static_left;
	CComboBox	m_cmb_comp_style;
	CTreeCtrl	m_tree_comp_right;
	CTreeCtrl	m_tree_comp_left;
	CListBox	m_lbx_comp_right;
	CListBox	m_lbx_comp_left;
	CString	m_stat_path_left;
	CString	m_stat_path_right;
	CString	m_stat_size_left;
	CString	m_stat_size_right;
	//}}AFX_DATA
	CFileFind filesCompLeft;
	CFileFind filesCompRight;

	CImageList ilExplorer;

	HTREEITEM gLefthItem;
	HTREEITEM gRighthItem;

	CString gPathLeft;
	CString gPathRight;

	CCheckFilePropDlg chk_file_prop_dlg;

	void GetDrives();

// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CCompareDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CCompareDlg)
	afx_msg void OnSelchangedTreeLeftCompare(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelchangedTreeRightCompare(NMHDR* pNMHDR, LRESULT* pResult);
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeListLeftCompare();
	afx_msg void OnSelchangeListRightCompare();
	afx_msg void OnBtnPerform();
	afx_msg void OnSelchangeCmbCompStyle();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_COMPAREDLG_H__D13491F6_4CE7_11D5_B9B0_00D0B7172C57__INCLUDED_)
