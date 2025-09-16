#if !defined(AFX_QUOTA_H__481167D7_D70C_4D13_8D61_28C423B9C90A__INCLUDED_)
#define AFX_QUOTA_H__481167D7_D70C_4D13_8D61_28C423B9C90A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Quota.h : header file

//

/////////////////////////////////////////////////////////////////////////////
// CQuota dialog

class CQuota : public CPropertyPage
{
	DECLARE_DYNCREATE(CQuota)

// Construction
public:
	CQuota();
	~CQuota();

// Dialog Data
	//{{AFX_DATA(CQuota)
	enum { IDD = IDD_XQUOTA_PAGE };
		// NOTE - ClassWizard will add data members here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CQuota)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CQuota)
	afx_msg void OnTimer(UINT nIDEvent);
	//}}AFX_MSG

    CListCtrl	*m_RecordingList;
    virtual BOOL OnInitDialog();
    virtual XULONG GetMaxActualItems();
    void DisplayTitles();
	DECLARE_MESSAGE_MAP()

private:
    XCATHANDLE m_CatalogHandle;
    /*CQuotaItem m_QuotaItemList[CATALOG_MENU_ENTRIES];*/
    XUSHORT m_ProgHandle[2];

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_QUOTA_H__481167D7_D70C_4D13_8D61_28C423B9C90A__INCLUDED_)
