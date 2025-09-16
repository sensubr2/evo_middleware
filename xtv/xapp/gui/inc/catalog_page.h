#if !defined(AFX_ATALOGPAGE_H__235A2487_140B_44CF_8558_F7C2FCAEE09B__INCLUDED_)
#define AFX_ATALOGPAGE_H__235A2487_140B_44CF_8558_F7C2FCAEE09B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// catalog_page.h : header file
//
#include "afxcmn.h"



#define CATALOG_MENU_ENTRIES	(999)
#define SINGLE_DECODER	0	/* Claymore only have one decoder */
#define MAX_TIME_STRING_LENGTH 30

//JU@NDS for XTV6 : in XTV 6 MILI_PER_SEC is defined in nds\include\xtvtypes.h
#ifndef XAPP_PROJECT_XTV6
#define MILI_PER_SEC 1000
#endif
#define SEC_IN_MINUTE 60
/* Playback Trick modes */
#define FILE_SPEED_NORMAL_PLAY      1000

//JU@NDS speed x2 should be as default
#define FILE_SPEED_FAST_FORWARD     2000
#define FILE_SPEED_REWIND     -2000

//#define FILE_SPEED_FAST_FORWARD     3000
//#define FILE_SPEED_REWIND     -3000

#define FILE_SPEED_PAUSE      0

#ifdef XAPP_PROJECT_DD
#define NUM_DESTINATIONS 2
#else
#define NUM_DESTINATIONS 1
#endif

#define MAX_PROPS_LIST 300
/////////////////////////////////////////////////////////////////////////////
// CatalogPage dialog

class CatalogPage : public CEventDisplayPage/*CPropertyPage*/
{
	DECLARE_DYNCREATE(CatalogPage)

// Construction
public:
	CatalogPage();
	virtual ~CatalogPage();
    virtual BOOL OnSetActive();

	bool CheckConflicts ( XPROGHANDLE prog_handle, XAPP_RCM_CLASH_TYPE book_type ) ;	
	void OpenConflictDialog ( bool * do_commit ) ;
	bool ManageOneMinBefore ( XRCM_CONFLICT_HANDLE conf_handle ) ;
	bool ManageImmDisk ( XRCM_CONFLICT_HANDLE conf_handle ) ;

	bool writeFromFile(CComboBox * combo, char* file_name, char* name);

// Dialog Data
	//{{AFX_DATA(CatalogPage)
	enum { IDD = IDD_CATALOG_PAGE };
	CComboBox	m_SortBy;
	CComboBox	m_FilterBy;
	CListCtrl	m_CatList;
	CString	m_Message;
	UINT	m_StartTime;
	UINT	m_Duration;
	UINT	m_Strategy;
	UINT	m_Frequency;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CatalogPage)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL
   
// Implementation
protected:
	// Generated message map functions
	//{{AFX_MSG(CatalogPage)
	afx_msg void OnRefreshCatalog();
	afx_msg void OnPlaybackCatalog();
	afx_msg void OnDeleteCatalog();
	afx_msg void OnRewind();
	afx_msg void OnForward();
	afx_msg void OnPause();
	afx_msg void OnClickCatalogList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnProperties();
	afx_msg void OnDblclkCatalogList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnStoprec();
	afx_msg void OnDeleteall();
	afx_msg void OnResumeRecording();
	afx_msg void OnConfigureDestClients();
	afx_msg void OnUpgrade();
	afx_msg void OnDisplayMode();
	afx_msg void OnDisplayPush();
	afx_msg void OnSavePushEvent();
	//}}AFX_MSG
        
	virtual XSTATUS   UpdateDataItem(XUSHORT index);
    virtual XSTATUS   DisplayDataItem(XUSHORT index);	
    virtual BOOL OnInitDialog();
    void Refresh();
    virtual XULONG GetMaxActualItems();
    virtual XULONG GetMaxItems();
	virtual void DisplaySpecificTitles();
    bool IsValidSelection(int &CurEvent);
    XSTATUS PlayEvent(XLONG speed);
	XSTATUS SetPlaybackSpeed(int speed);
	void GetSortName(int index, char* sort);
	void GetFilterName(int index, char* filter);
	void GetFilterSortNumber ( int filter_index, int sort_index, 
									    XFILTER_FUNC_TYPE *filter_num, 
									   XSORT_FUNC_TYPE *sort_num  ) ;
	
	DECLARE_MESSAGE_MAP()
private:
	CImageList	*m_pImageList;
	CComboBox *m_comFilter, *m_comSort;
	XCLIENT_ID m_ClientId[NUM_DESTINATIONS]; 
	XULONG	m_CatalogNumItems;
	XUSHORT m_ProgHandle[CATALOG_MENU_ENTRIES];
	CEventData m_EventList[CATALOG_MENU_ENTRIES];	
	
	int catTitles[MAX_PROPS_LIST];   /* titles for catalog properties */
	int m_columnsNum;   
	bool m_pushDisplay ;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_ATALOGPAGE_H__235A2487_140B_44CF_8558_F7C2FCAEE09B__INCLUDED_)
